// EPINOX VOID FX - motor completo (nucleo, sem JUCE). O plugin so copia os parametros e chama process().
// Ordem: INPUT -> DRY/WET -> [EQ PRE] -> REVERB CORE (pre-delay, ER, difusao, bloom, FDN com GRAVITY, FREEZE, SHIMMER)
// -> camada SHIMMER -> TEXTURE -> REVERSE -> ANALOG COLOR -> STEREO -> [EQ POST] -> DUCKING -> SPACE MODULATION (nivel/pan)
// -> MIX -> OUTPUT -> protecao -> medidores.
#pragma once

#include <array>
#include <atomic>
#include <limits>
#include <memory>
#include <vector>

#include "Color.h"
#include "Dynamics.h"
#include "Eq.h"
#include "Fdn.h"
#include "Modes.h"
#include "Modulation.h"
#include "Params.h"
#include "PitchShift.h"
#include "Reverse.h"
#include "Stereo.h"
#include "Texture.h"

namespace vfx {

struct MidiEvent { int offset; uint8_t status, d1, d2; };
struct Transport { double bpm = 120.0; bool playing = false; double ppq = 0.0; };

// medidores e estado para a interface (so atomicos; a interface nunca toca no audio)
struct VisData {
    std::atomic<float> inPeak{0}, outPeakL{0}, outPeakR{0}, wetRms{0}, tailEnergy{0}, duckDb{0}, freeze{0}, shimmer{0}, lfo{0}, texture{0};
    std::atomic<int> grains{0};
    std::atomic<bool> clipped{false};
};

inline constexpr int kControlRate = 16;

class Engine {
public:
    ParamValues params;
    VisData vis;
    bool bypassTail = false;   // TAIL BYPASS: o host desligou o plugin, a cauda continua sem entrada nova

    void prepare(double sampleRate, int /*maxBlock*/) {
        sr = float(sampleRate);
        reverb.prepare(sr);
        texture.prepare(sr);
        reverse.prepare(sr);
        ducker.prepare(sr);
        color.prepare(sr);
        stereo.prepare(sr);
        protect.prepare(sr);
        dryDelay[0].resize(size_t(nextPow2(int(4.2f * sr))), 0.0f);
        dryDelay[1].resize(dryDelay[0].size(), 0.0f);
        reset();
    }

    void reset() {
        reverb.reset();
        texture.reset();
        reverse.reset();
        ducker.reset();
        color.reset();
        stereo.reset();
        eqPre.reset();
        eqPost.reset();
        for (auto& d : dryDelay) std::fill(d.begin(), d.end(), 0.0f);
        dryW = 0;
        clock = 0;
        tickPos = 0;
        midiFreeze = false;
        midiNotes = 0;
        freezeAmt = 0.0f;
        frozenRef = 0.0f;
        clearState = 0;
        topoFade = 1.0f;
        topoPending = false;
        lastTopo = -1;
        first = true;
        lastSegIdx = -1;
        for (auto& f : fades) f = 0.0f;
    }

    // CLEAR TAIL (pode ser chamado de qualquer thread)
    void requestClearTail() { clearRequest.store(true); }

    // latencia que o plugin declara: so o LOOKAHEAD REVERSE (modo REVERSE)
    static int latencyFor(const ParamValues& p, double sampleRate) {
        if (p.i(P::space) != spReverse || !p.b(P::rvLookahead)) return 0;
        return int(std::lround(double(p[P::rvTime]) * 0.001 * sampleRate));
    }
    int latencySamples() const { return latencyFor(params, double(sr)); }
    // duracao da cauda para o host (infinita no FREEZE e no INFINITE)
    static double tailSecondsFor(const ParamValues& p) {
        const auto& sp = spaceProfile(p.i(P::space));
        if (p.b(P::freeze) || sp.energyGovernor) return std::numeric_limits<double>::infinity();
        const float g = p.b(P::gravityOn) ? p[P::gravity] : 0.0f;
        const auto gf = gravityFx(sp, g);
        double t = double(p[P::decay] * sp.rtMul * gf.rtMul) * 1.5 + double(p[P::predelay]) * 0.001 + 0.5;
        if (p.i(P::space) == spReverse) t += 2.0 * double(p[P::rvTime]) * 0.001 + 4.0;
        return t;
    }
    double tailSeconds() const { return tailSecondsFor(params); }
    int activeGrains() const { return texture.active; }

    // processa no lugar (estereo). sideL/sideR = sidechain externo (opcional)
    void process(float* l, float* r, int n, const MidiEvent* ev, int nev, const Transport& tr, const float* sideL = nullptr, const float* sideR = nullptr) {
        if (clearRequest.exchange(false)) clearState = std::max(1, int(0.03f * sr));
        int done = 0, e = 0;
        float inPk = 0.0f, pkL = 0.0f, pkR = 0.0f;
        double wetAcc = 0.0;
        while (done < n) {
            while (e < nev && ev[e].offset <= done) handleMidi(ev[e++]);
            if (tickPos == 0) controlTick(tr, done);
            int m = std::min(n - done, kControlRate - tickPos);
            if (e < nev) m = std::min(m, std::max(1, ev[e].offset - done));
            for (int i = 0; i < m; ++i) {
                const int k = done + i;
                float il = l[k], ir = r[k];
                if (!std::isfinite(il)) il = 0.0f;
                if (!std::isfinite(ir)) ir = 0.0f;
                il *= inGain;
                ir *= inGain;
                inPk = std::max(inPk, std::max(std::fabs(il), std::fabs(ir)));
                // ---------------- DRY (com atraso do LOOKAHEAD REVERSE)
                float dl = il, dr = ir;
                if (lookahead > 0) {
                    const int sz = int(dryDelay[0].size());
                    dryDelay[0][size_t(dryW)] = il;
                    dryDelay[1][size_t(dryW)] = ir;
                    const int rd = (dryW - lookahead + sz) & (sz - 1);
                    dl = dryDelay[0][size_t(rd)];
                    dr = dryDelay[1][size_t(rd)];
                    dryW = (dryW + 1) & (sz - 1);
                }
                // ---------------- WET
                float wl = bypassTail ? 0.0f : il, wr = bypassTail ? 0.0f : ir;
                if (eqIsPre && eqFade > 0.0f) {
                    float el = wl, er = wr;
                    eqPre.process(el, er);
                    wl = wl + (el - wl) * eqFade;
                    wr = wr + (er - wr) * eqFade;
                }
                float erL, erR, lateL, lateR, shL, shR;
                reverb.process(wl, wr, rc, tickPos + i, erL, erR, lateL, lateR, shL, shR);
                // SHIMMER SPREAD: largura so da camada shimmer (0 = mono, 50% = como sai, 100% = 2x)
                const float shM = 0.5f * (shL + shR), shS = 0.5f * (shL - shR) * shSpreadV;
                float yl = erL + lateL + shM + shS, yr = erR + lateR + shM - shS;
                scratchL[size_t(i)] = yl;
                scratchR[size_t(i)] = yr;
                dryL[size_t(i)] = dl;
                dryR[size_t(i)] = dr;
                keyBuf[size_t(i)] = duckMode == 1 && sideL ? 0.5f * (sideL[k] + (sideR ? sideR[k] : sideL[k])) : 0.5f * (il + ir);
            }
            // ---------------- TEXTURE (graos da cauda), em bloco do passo
            if (txFade > 0.0f || tc.freeze) {
                std::array<float, kControlRate> tl{}, tr2{};
                texture.process(scratchL.data(), scratchR.data(), tl.data(), tr2.data(), m, tc, txFade);
                for (int i = 0; i < m; ++i) { scratchL[size_t(i)] += tl[size_t(i)]; scratchR[size_t(i)] += tr2[size_t(i)]; }
            } else {
                // mantem o buffer da textura atualizado (entra sem buraco quando ligar)
                std::array<float, kControlRate> tl{}, tr2{};
                texture.process(scratchL.data(), scratchR.data(), tl.data(), tr2.data(), m, tc, 0.0f);
            }
            for (int i = 0; i < m; ++i) {
                const int k = done + i;
                float yl = scratchL[size_t(i)], yr = scratchR[size_t(i)];
                // ---------------- REVERSE (modo REVERSE)
                if (revFade > 0.0f) {
                    float a = yl, b = yr;
                    reverse.process(a, b, rvc, revFreeRun);
                    yl = yl + (a - yl) * revFade;
                    yr = yr + (b - yr) * revFade;
                }
                // ---------------- ANALOG COLOR
                if (colorFade > 0.0f) {
                    const float a = color.processCh(0, yl, cc), b = color.processCh(1, yr, cc);
                    yl = yl + (a - yl) * colorFade;
                    yr = yr + (b - yr) * colorFade;
                }
                // ---------------- STEREO SPACE
                stereo.process(yl, yr, stc);
                // ---------------- EQ POST
                if (!eqIsPre && eqFade > 0.0f) {
                    float el = yl, er = yr;
                    eqPost.process(el, er);
                    yl = yl + (el - yl) * eqFade;
                    yr = yr + (er - yr) * eqFade;
                }
                // ---------------- DUCKING (so o WET)
                float dg = 1.0f;
                if (duckMode == 2) {
                    const double ph = (syncBeats + double(i) * beatsPerSample) / duckDivBeatsV;
                    dg = syncDuckGain(ph, dkc.amount, params[P::dkCurve]);
                    ducker.gr = -gainToDb(dg);
                } else {
                    dg = ducker.process(keyBuf[size_t(i)], dkc);
                }
                dg = 1.0f + (dg - 1.0f) * dkFade;
                // ---------------- SPACE MODULATION no nivel e no pan do WET
                yl *= dg * wetModGain * panL * topoFade * clearGain;
                yr *= dg * wetModGain * panR * topoFade * clearGain;
                if (!std::isfinite(yl)) yl = 0.0f;
                if (!std::isfinite(yr)) yr = 0.0f;
                wetAcc += double(yl) * yl + double(yr) * yr;
                // ---------------- MIX
                float ol = dryL[size_t(i)] * dryG + yl * wetG;
                float orr = dryR[size_t(i)] * dryG + yr * wetG;
                // ---------------- OUTPUT
                ol *= outGain;
                orr *= outGain;
                if (softClip) { ol = OutputProtect::softClip(ol); orr = OutputProtect::softClip(orr); }
                if (useLimiter) {
                    protect.limiterTick(std::max(std::fabs(ol), std::fabs(orr)));
                    ol *= protect.limGain;
                    orr *= protect.limGain;
                }
                if (doProtect) { ol = protect.protect(ol); orr = protect.protect(orr); }
                if (std::fabs(ol) >= 1.0f || std::fabs(orr) >= 1.0f) vis.clipped.store(true, std::memory_order_relaxed);
                pkL = std::max(pkL, std::fabs(ol));
                pkR = std::max(pkR, std::fabs(orr));
                l[k] = ol;
                r[k] = orr;
                ++clock;
                if (clearState > 0) {
                    clearGain = float(clearState) / (0.03f * sr);
                    if (--clearState == 0) { reverb.clearTail(); texture.reset(); reverse.reset(); clearGain = 1.0f; frozenRef = 0.0f; }
                }
            }
            done += m;
            tickPos = (tickPos + m) % kControlRate;
        }
        // medidores
        auto peakFall = [](std::atomic<float>& a, float v) { const float o = a.load(std::memory_order_relaxed); a.store(std::max(v, o * 0.92f), std::memory_order_relaxed); };
        peakFall(vis.inPeak, inPk);
        peakFall(vis.outPeakL, pkL);
        peakFall(vis.outPeakR, pkR);
        const float wr = n > 0 ? float(std::sqrt(wetAcc / double(2 * n))) : 0.0f;
        vis.wetRms.store(0.8f * vis.wetRms.load(std::memory_order_relaxed) + 0.2f * wr, std::memory_order_relaxed);
        vis.tailEnergy.store(reverb.energy, std::memory_order_relaxed);
        vis.duckDb.store(dkFade > 0.0f ? ducker.gr * dkFade : 0.0f, std::memory_order_relaxed);
        vis.freeze.store(freezeAmt, std::memory_order_relaxed);
        vis.shimmer.store(shimVis, std::memory_order_relaxed);
        vis.lfo.store(lfoValue, std::memory_order_relaxed);
        vis.texture.store(txFade, std::memory_order_relaxed);
        vis.grains.store(texture.active, std::memory_order_relaxed);
    }

private:
    float sr = 48000.0f;
    ReverbCore reverb;
    ReverbControls rc;
    TextureEngine texture;
    TextureControls tc;
    ReverseEngine reverse;
    ReverseControls rvc;
    Ducker ducker;
    DuckControls dkc;
    AnalogColor color;
    ColorControls cc;
    StereoSpace stereo;
    StereoControls stc;
    WetEq eqPre, eqPost;
    OutputProtect protect;
    std::array<std::vector<float>, 2> dryDelay;
    int dryW = 0, lookahead = 0;
    std::array<float, kControlRate> scratchL{}, scratchR{}, dryL{}, dryR{}, keyBuf{};
    int64_t clock = 0;
    int tickPos = 0;
    bool first = true;
    // estado de controle
    bool midiFreeze = false;
    int midiNotes = 0;
    float freezeAmt = 0.0f, frozenRef = 0.0f;
    std::atomic<bool> clearRequest{false};
    int clearState = 0;
    float clearGain = 1.0f;
    // transicoes suaves dos modulos
    enum { fShimmer = 0, fDuck, fTexture, fEq, fColor, fReverse, fGravity, fCount };
    std::array<float, fCount> fades{};
    float txFade = 0, dkFade = 0, eqFade = 0, colorFade = 0, revFade = 0;
    bool eqIsPre = false, revFreeRun = true, softClip = false, useLimiter = false, doProtect = true;
    int duckMode = 0;
    double syncBeats = 0.0, beatsPerSample = 0.0, duckDivBeatsV = 1.0;
    float inGain = 1, outGain = 1, dryG = 1, wetG = 0, wetModGain = 1, panL = 1, panR = 1;
    float lfoValue = 0.0f, shimVis = 0.0f, shSpreadV = 1.0f;
    float shimRotS = 0.0f, shimLayerS = 0.0f;
    // troca de topologia (modo, qualidade): o wet desce em 40 ms, troca e volta em 80 ms
    float topoFade = 1.0f;
    bool topoPending = false;
    int lastTopo = -1, pendingTopo = -1;
    int64_t lastSegIdx = -1;

    static float lineRatio(int i) {   // distribuicao fixa e irregular dos comprimentos (-1..1)
        static const float r[kMaxLines] = {-0.93f, 0.71f, -0.52f, 0.88f, -0.21f, 0.37f, -0.74f, 0.12f, 0.56f, -0.38f, 0.97f, -0.65f, 0.27f, -0.08f, 0.79f, -0.86f};
        return r[i];
    }
    static float modRatio(int i) {
        static const float r[kMaxLines] = {0.63f, 1.17f, 0.89f, 1.41f, 0.71f, 1.03f, 1.29f, 0.77f, 0.94f, 1.33f, 0.68f, 1.11f, 0.83f, 1.37f, 0.59f, 1.23f};
        return r[i];
    }
    static float roomScale(int shape) { static const float s[6] = {1.0f, 0.55f, 0.72f, 0.48f, 1.35f, 1.2f}; return s[shape < 0 ? 0 : (shape > 5 ? 5 : shape)]; }
    static float roomSpread(int shape) { static const float s[6] = {1.0f, 0.8f, 0.9f, 0.6f, 1.1f, 1.25f}; return s[shape < 0 ? 0 : (shape > 5 ? 5 : shape)]; }
    static float onePoleCoef(float hz, float rate) { const float w = std::tan(kPiF * clampv(hz, 5.0f, 0.45f * rate) / rate); return w / (1.0f + w); }

    void handleMidi(const MidiEvent& e) {
        const int type = e.status & 0xF0;
        if (!params.b(P::freezeMidi)) return;
        const bool on = type == 0x90 && e.d2 > 0, off = type == 0x80 || (type == 0x90 && e.d2 == 0);
        if (params.i(P::freezeTrig) == 0) {   // MOMENTARY
            if (on) ++midiNotes;
            if (off && midiNotes > 0) --midiNotes;
            midiFreeze = midiNotes > 0;
        } else if (on) midiFreeze = !midiFreeze;   // LATCH
        if (type == 0xB0 && (e.d1 == 120 || e.d1 == 123)) { midiNotes = 0; midiFreeze = false; }
    }

    float fadeTo(float cur, bool on, float seconds) const {
        const float step = float(kControlRate) / (std::max(0.005f, seconds) * sr);
        return on ? std::min(1.0f, cur + step) : std::max(0.0f, cur - step);
    }

    void controlTick(const Transport& tr, int offsetInBlock) {
        const ParamValues& p = params;
        const int mode = p.i(P::space);
        const auto& sp = spaceProfile(mode);
        const int q = p.i(P::quality);
        const double tSec = double(clock) / double(sr);
        const double bpm = clampv(tr.bpm > 1.0 ? tr.bpm : 120.0, 20.0, 400.0);
        beatsPerSample = bpm / 60.0 / double(sr);
        const double beatsNow = tr.playing ? tr.ppq + double(offsetInBlock) * beatsPerSample : tSec * bpm / 60.0;
        syncBeats = beatsNow;
        // ---------------- topologia (modo, qualidade): troca com o wet em silencio
        const int topo = mode * 4 + q;
        if (lastTopo < 0) { lastTopo = topo; applyTopology(sp, q); }
        if (topo != lastTopo && !topoPending) { topoPending = true; pendingTopo = topo; }
        if (topoPending) {
            topoFade = std::max(0.0f, topoFade - float(kControlRate) / (0.04f * sr));
            if (topoFade <= 0.0f) { lastTopo = pendingTopo; topoPending = false; applyTopology(sp, q); }
        } else topoFade = std::min(1.0f, topoFade + float(kControlRate) / (0.08f * sr));
        // ---------------- SPACE MODULATION (LFO)
        const bool mdOn = p.b(P::mdOn);
        const double rate = p.b(P::mdSync) ? (bpm / 60.0) / modDivBeats(p.i(P::mdDiv)) : double(p[P::mdRate]);
        const double phase = p.b(P::mdSync) ? beatsNow / modDivBeats(p.i(P::mdDiv)) : tSec * rate;
        const float depth = mdOn ? p[P::mdDepth] : 0.0f;
        const int mmode = p.i(P::mdMode);
        float v = modShapeValue(p.i(P::mdShape), phase, 5150u);
        float vq = modShapeValue(p.i(P::mdShape), phase + 0.25, 5150u);   // quadratura (orbitas)
        lfoValue = v * depth;
        const ModRecipe rec = p.i(P::mdTarget) == mtAuto ? modRecipe(mmode) : singleTarget(p.i(P::mdTarget));
        // ---------------- FREEZE
        const bool frz = p.b(P::freeze) || midiFreeze;
        freezeAmt = fadeTo(freezeAmt, frz, p[P::freezeFade]);
        const int fmode = p.i(P::freezeMode);
        // ---------------- GRAVITY
        fades[fGravity] = fadeTo(fades[fGravity], p.b(P::gravityOn), 0.15f);
        const float gravity = clampv(p[P::gravity] * fades[fGravity] + 0.3f * v * rec.gravity * depth, 0.0f, 1.0f);
        const GravityFx gf = gravityFx(sp, gravity);
        // ---------------- valores efetivos
        const float size = p[P::size];
        const float density = clampv(p[P::density] + gf.densityAdd + 0.3f * v * rec.density * depth, 0.0f, 1.0f);
        const float diffusion = clampv(p[P::diffusion] + gf.diffusionAdd + 0.3f * v * rec.diffusion * depth, 0.0f, 1.0f);
        const int shape = p.i(P::roomShape);
        const float rt = std::max(0.05f, p[P::decay] * sp.rtMul * gf.rtMul);
        const float hfRatio = clampv((sp.hfRatioMax + (sp.hfRatioMin - sp.hfRatioMax) * p[P::damping]) * gf.hfMul, 0.04f, 1.0f);
        rc.lines = q == 0 ? 8 : kMaxLines;
        const float lenMod = 1.0f + 0.012f * v * rec.delay * depth;
        const float baseMs = sp.baseMs * (sp.minScale + (1.0f - sp.minScale) * size) * gf.expand * roomScale(shape) * (1.25f - 0.5f * density) * lenMod;
        const float spread = sp.spread * roomSpread(shape) * (1.0f - gf.concentrate);
        const float fz = freezeAmt;
        for (int i = 0; i < kMaxLines; ++i) {
            const float ms = baseMs * (1.0f + 0.55f * spread * lineRatio(i));
            const float len = std::max(8.0f, ms * 0.001f * sr);
            rc.len[size_t(i)] = len;
            const float gLo = std::pow(10.0f, -3.0f * len / (rt * sp.lfRatio * sr));
            const float gHi = std::pow(10.0f, -3.0f * len / (rt * hfRatio * sr));
            rc.gLo[size_t(i)] = std::min(gLo, 0.99995f) * (1.0f - fz) + fz;
            rc.gHi[size_t(i)] = std::min(gHi, 0.99995f) * (1.0f - fz) + fz;
            rc.loopApLen[size_t(i)] = (3.0f + 14.0f * (0.5f + 0.5f * lineRatio((i + 5) % kMaxLines))) * (0.6f + 0.4f * size) * 0.001f * sr;
            rc.modInc[size_t(i)] = kTwoPiF * sp.modRateHz * modRatio(i) * (fmode == 1 && fz > 0.5f ? 0.5f : 1.0f) / sr;
        }
        const float xover = sp.xoverHz * std::exp2(0.8f * v * rec.cutoff * depth);
        rc.dampCoef = onePoleCoef(xover, sr) * (1.0f - fz) + 0.0f * fz;
        float modMs = 0.04f + sp.modDepthMs * p[P::modulation] * gf.modMul + 0.6f * std::fabs(v) * rec.delay * depth;
        if (fz > 0.0f) {
            const float fm = fmode == 0 ? 0.1f : (fmode == 1 ? 0.3f + 1.7f * p[P::freezeMod] : 0.5f);
            modMs = modMs * (1.0f - fz) + modMs * fm * fz;
        }
        rc.modDepth = modMs * 0.001f * sr;
        rc.modNoise = sp.modNoise;
        rc.loopG = sp.loopDiffMax * (0.25f + 0.75f * diffusion);
        rc.inputG = sp.inputDiffMax * diffusion;
        static const float apMs[6] = {4.77f, 3.59f, 12.73f, 9.31f, 7.11f, 15.4f};
        for (int k = 0; k < 6; ++k) rc.inputDelay[size_t(k)] = apMs[k] * (0.5f + 0.7f * size) * 0.001f * sr;
        rc.bloomG = clampv(p[P::attack] * 0.7f + sp.bloom + gf.bloom, 0.0f, 0.75f);
        rc.bloomDelay = {31.0f * (0.5f + size) * 0.001f * sr, 53.0f * (0.5f + size) * 0.001f * sr};
        rc.loopDrive = sp.loopDrive;
        rc.decorrelate = gf.decorrelate;
        rc.lateLevel = p[P::lateLevel];
        rc.inputGain = 1.0f - fz * (p.b(P::freezeIso) ? 1.0f : 0.0f);
        // ---------------- reflexoes iniciais
        const ErPattern& pat = erPattern(shape);
        const float erCount = 6.0f + 18.0f * density;
        rc.erTaps = clampv(int(std::ceil(erCount)), 1, kMaxErTaps);
        rc.erFrac = clampv(erCount - float(rc.erTaps - 1), 0.0f, 1.0f);
        const float dist = p[P::distance];
        const float erSpan = sp.erSpreadMs * (0.3f + 0.7f * size) * roomScale(shape);
        for (int k = 0; k < kMaxErTaps; ++k) {
            const float t = (pat.t[k] * erSpan + dist * 20.0f) * 0.001f * sr;
            rc.erTimeL[size_t(k)] = std::max(2.0f, t);
            rc.erTimeR[size_t(k)] = std::max(2.0f, t * 1.06f + 0.0007f * sr);
            rc.erGain[size_t(k)] = pat.g[k];
        }
        rc.erLevel = p[P::erLevel] * sp.erGain * (1.0f - 0.5f * dist) * (1.0f - fz);
        rc.erLp = onePoleCoef(18000.0f * std::exp2(-2.6f * dist), sr);
        // ---------------- pre-delay
        float pdMs = p.b(P::pdSync) ? float(syncDivBeats(p.i(P::pdDiv)) * 60000.0 / bpm) : p[P::predelay];
        pdMs += dist * 15.0f;
        rc.predelaySamples = clampv(pdMs, 0.0f, 2500.0f) * 0.001f * sr;
        // ---------------- SHIMMER
        fades[fShimmer] = fadeTo(fades[fShimmer], p.b(P::shOn), 0.12f);
        const float shF = fades[fShimmer];
        const int P0 = p.i(P::shPitch);
        int pa = P0, pb = p.i(P::shPitch2);
        float blend = p[P::shBlend], drift = p[P::shDrift], tone = p[P::shTone];
        switch (p.i(P::shMode)) {
            case 1: pa = P0; pb = P0 + 12; blend = 0.3f; break;                               // Ascending
            case 2: pa = -std::abs(P0); pb = -std::abs(P0) - 12; blend = 0.3f; break;         // Descending
            case 3: pa = P0; pb = -P0; blend = 0.5f; break;                                   // Dual Octave
            case 4: pa = P0; pb = P0 - 5; blend = 0.5f; break;                                // Fifth Harmony (+12 -> +7)
            case 5: pa = P0; pb = P0 + 7; blend = 0.5f; drift = std::max(drift, 0.5f); break; // Harmonic Cloud
            case 6: pa = P0; pb = P0 + 12; blend = 0.35f; tone = std::min(1.0f, tone * 1.3f); break;   // Ethereal
            case 7: pa = -std::abs(P0); pb = P0; blend = 0.3f; tone *= 0.5f; break;           // Dark Shimmer
            default: break;
        }
        pa = clampv(pa, -24, 24);
        pb = clampv(pb, -24, 24);
        const float dn = drift * 0.35f * valueNoise(tSec * 0.4, 777u) + 0.5f * v * rec.pitch * depth;
        float rot = p[P::shFeedback] * p[P::shAmount] * shF;
        float layer = p[P::shAmount] * p[P::shMix] * 1.6f * shF;
        float pitchA = float(pa) + dn, pitchB = float(pb) - dn;
        if (mode == spShimmer) {   // o SHIMMER ENGINE tem a oitava interna mesmo com o painel desligado
            const float inner = sp.innerShimmer * (1.0f - 0.5f * shF);
            if (shF < 0.5f) { pitchA = 12.0f + dn; pitchB = 12.0f - dn; blend = 0.0f; }
            rot = std::max(rot, inner);
        }
        if (fz > 0.0f && fmode == 2) {   // HARMONIC FREEZE: a cauda congelada fica parada e ganha uma camada harmonica (+12/+7)
            layer = std::max(layer, 0.45f * fz);
            if (shF < 0.5f && mode != spShimmer) { pitchA = 12.0f + dn; pitchB = 7.0f - dn; blend = 0.4f; }
        }
        shimRotS += (std::min(rot, 0.6f) - shimRotS) * 0.25f;
        shimLayerS += (layer - shimLayerS) * 0.25f;
        rc.shimRot = shimRotS < 1e-4f ? 0.0f : shimRotS;
        rc.shimLayer = shimLayerS < 1e-4f ? 0.0f : shimLayerS;
        rc.shimPitchA = pitchA;
        rc.shimPitchB = pitchB;
        rc.shimBlend = clampv(blend, 0.0f, 1.0f);
        rc.shimGrainS = p[P::shGrain] * 0.001f;
        rc.shimGrains = q == 2 ? 4 : 2;
        rc.shimHpCoef = onePoleCoef(p[P::shLowCut], sr);
        rc.shimLpCoef = onePoleCoef(std::min(p[P::shHighCut], 1500.0f * std::exp2(3.4f * tone)), sr);
        shimVis = std::max(rc.shimRot, rc.shimLayer);
        shSpreadV = 2.0f * p[P::shSpread];
        // governador de energia
        rc.governor = fz > 0.001f || sp.energyGovernor || rc.shimRot > 0.0f || sp.loopDrive > 0.0f;
        if (fz >= 0.999f) { if (frozenRef <= 0.0f) frozenRef = std::max(1e-6f, reverb.energy); }
        else if (fz <= 0.0f) frozenRef = 0.0f;
        rc.governorRef = fz >= 0.999f ? frozenRef : 0.0f;
        rc.freeze = fz;
        reverb.controlTick(rc);
        // ---------------- TEXTURE
        fades[fTexture] = fadeTo(fades[fTexture], p.b(P::txOn) || (fz > 0.5f && fmode == 3), 0.15f);
        txFade = fades[fTexture];
        tc.mode = p.i(P::txMode);
        tc.env = p.i(P::txEnv);
        tc.maxGrains = qualityGrains(q);
        tc.amount = clampv(p[P::txAmount] * (1.0f + 0.5f * v * rec.texture * depth), 0.0f, 1.0f) * 1.4f;
        if (fz > 0.5f && fmode == 3 && !p.b(P::txOn)) tc.amount = 0.6f;
        tc.grainMs = p[P::txGrain];
        tc.spread = p[P::txSpread];
        tc.density = p[P::txDensity];
        tc.pitch = float(p.i(P::txPitch));
        tc.pitchRand = p[P::txPitchRand];
        tc.pos = p[P::txPos];
        tc.posRand = p[P::txPosRand];
        tc.reverse = p[P::txReverse];
        tc.feedback = p[P::txFeedback];
        tc.freeze = p.b(P::txFreeze) || (fz > 0.5f && fmode == 3);
        // ---------------- REVERSE
        fades[fReverse] = fadeTo(fades[fReverse], mode == spReverse, 0.08f);
        revFade = fades[fReverse];
        const double segBeats = reverseDivBeats(p.i(P::rvDiv));
        const int segSamples = p.b(P::rvSync) ? int(segBeats * 60.0 / bpm * double(sr)) : int(p[P::rvTime] * 0.001f * sr);
        rvc.segSamples = clampv(segSamples, 64, int(ReverseEngine::kMaxSeconds * sr));
        rvc.amount = p[P::rvAmount];
        rvc.fadeIn = p[P::rvFadeIn];
        rvc.fadeOut = p[P::rvFadeOut];
        rvc.curve = p[P::rvCurve];
        rvc.feedback = p[P::rvFeedback];
        rvc.mix = p[P::rvMix];
        revFreeRun = !(p.b(P::rvSync) && tr.playing);
        if (!revFreeRun) {   // limites dos segmentos presos a posicao da DAW
            const int64_t idx = int64_t(std::floor(beatsNow / segBeats));
            if (idx != lastSegIdx) { if (lastSegIdx >= 0) reverse.boundary(); lastSegIdx = idx; }
        } else lastSegIdx = -1;
        lookahead = (mode == spReverse && p.b(P::rvLookahead)) ? clampv(int(p[P::rvTime] * 0.001f * sr), 0, int(dryDelay[0].size()) - 1) : 0;
        // ---------------- ANALOG COLOR
        fades[fColor] = fadeTo(fades[fColor], p.b(P::anOn), 0.05f);
        colorFade = fades[fColor];
        cc.mode = p.i(P::anMode);
        cc.drive = p[P::anDrive];
        cc.warmth = p[P::anWarmth];
        cc.tone = p[P::anTone];
        cc.mix = p[P::anMix];
        cc.comp = p.b(P::anComp);
        cc.oversample = q >= 1;
        if (colorFade > 0.0f) color.setup(cc);
        // ---------------- STEREO
        stc.width = clampv(p[P::stWidth] * sp.width * (1.0f + 0.5f * v * rec.width * depth), 0.0f, 2.6f);
        stc.spread = p[P::stSpread];
        stc.midSide = p[P::stMidSide];
        stc.rotation = clampv(p[P::stRotation] + vq * rec.rotate * depth, -1.0f, 1.0f);
        stc.crossfeed = p[P::stCrossfeed];
        stc.balance = p[P::stBalance];
        stc.lowWidth = p[P::stLowWidth];
        stc.lowFreq = p[P::stLowFreq];
        stereo.setup(stc);
        // auto-pan (STEREO ORBIT) e tremolo (PULSATING SPACE)
        const float pan = v * rec.autopan * depth;
        panL = std::sqrt(clampv(1.0f - pan, 0.0f, 2.0f) * 0.5f) * 1.41421356f;
        panR = std::sqrt(clampv(1.0f + pan, 0.0f, 2.0f) * 0.5f) * 1.41421356f;
        wetModGain = 1.0f - rec.wetTremolo * depth * (0.5f + 0.5f * v);
        // ---------------- EQ
        fades[fEq] = fadeTo(fades[fEq], p.b(P::eqOn), 0.03f);
        eqFade = fades[fEq];
        eqIsPre = p.i(P::eqPos) == 1;
        if (eqFade > 0.0f) {
            const EqDesign d = designEq(eqFromParams(p), sr);
            (eqIsPre ? eqPre : eqPost).apply(d);
        }
        // ---------------- DUCKING
        fades[fDuck] = fadeTo(fades[fDuck], p.b(P::dkOn), 0.05f);
        dkFade = fades[fDuck];
        duckMode = p.i(P::dkMode);
        duckDivBeatsV = duckDivBeats(p.i(P::dkRate));
        dkc.amount = p[P::dkAmount];
        dkc.attackMs = p[P::dkAttack];
        dkc.releaseMs = p[P::dkRelease];
        dkc.holdMs = p[P::dkHold];
        dkc.threshDb = p[P::dkThresh];
        dkc.ratio = p[P::dkRatio];
        dkc.kneeDb = p[P::dkKnee];
        dkc.rms = p.i(P::dkDetect) == 1;
        dkc.hpfHz = p[P::dkHpf];
        // ---------------- MIX / IO
        const float mix = p[P::mix];
        float dg, wg;
        if (p.i(P::mixLaw) == 0) { dg = std::cos(mix * 0.5f * kPiF); wg = std::sin(mix * 0.5f * kPiF); }
        else { dg = 1.0f - mix; wg = mix; }
        if (mix <= 0.0f) { dg = 1.0f; wg = 0.0f; }
        if (p.i(P::mixMode) == 1) { dg = 0.0f; wg = 1.0f; }   // SEND: so wet
        if (p.b(P::killDry)) dg = 0.0f;
        if (p.b(P::wetSolo)) { dg = 0.0f; wg = 1.0f; }
        if (p.b(P::drySolo)) { dg = 1.0f; wg = 0.0f; }
        if (bypassTail) { dg = 1.0f; }
        if (first) { dryG = dg; wetG = wg; }
        else { dryG += (dg - dryG) * 0.3f; wetG += (wg - wetG) * 0.3f; if (std::fabs(dryG - dg) < 1e-6f) dryG = dg; if (std::fabs(wetG - wg) < 1e-6f) wetG = wg; }
        const float ig = dbToGain(p[P::inGain]), og = dbToGain(p[P::outGain]);
        if (first) { inGain = ig; outGain = og; }
        else { inGain += (ig - inGain) * 0.3f; outGain += (og - outGain) * 0.3f; if (std::fabs(inGain - ig) < 1e-7f) inGain = ig; if (std::fabs(outGain - og) < 1e-7f) outGain = og; }
        softClip = p.b(P::softClip);
        useLimiter = p.b(P::limiter);
        doProtect = p.b(P::protect);
        first = false;
    }

    void applyTopology(const SpaceProfile& sp, int q) {
        rc.inputStages = sp.inputStages;
        rc.loopStages = (q == 2 || sp.loopStages > 1) ? std::max(1, sp.loopStages) : 1;
        // ULTRA: mais um allpass por linha (mais densidade) nos modos de 1 estagio
        if (q == 2 && sp.loopStages == 1) rc.loopStages = 2;
        reverb.reset();
        frozenRef = 0.0f;
    }
};

}  // namespace vfx
