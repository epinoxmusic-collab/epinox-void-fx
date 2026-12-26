// EPINOX VOID FX - GRANULAR TEXTURE ENGINE: transforma a cauda da reverb em particulas.
// Adaptado do PARTICLE ENGINE do EPINOX ATMOS. Buffer circular de 4 s, graos pre-alocados (16/32/64 pela qualidade),
// envelope por grao, pitch, reverso, espalhamento estereo, feedback controlado (<= 0.7 com passa-altas) e FREEZE.
#pragma once

#include <array>
#include <vector>

#include "Dsp.h"

namespace vfx {

enum TextureMode : int { txCloud = 0, txCosmicDust, txFrozen, txReverseCloud, txHarmonicDust, txDarkMatter, txEthereal };
enum GrainEnv : int { geHann = 0, geTukey, geTriangle, geDecay };

inline float grainWindow(int shape, float t) {   // t 0..1
    switch (shape) {
        case geTukey: { const float a = 0.25f; if (t < a) return 0.5f - 0.5f * std::cos(kPiF * t / a); if (t > 1.0f - a) return 0.5f - 0.5f * std::cos(kPiF * (1.0f - t) / a); return 1.0f; }
        case geTriangle: return 1.0f - std::fabs(2.0f * t - 1.0f);
        case geDecay: return std::min(1.0f, t * 40.0f) * std::exp(-4.0f * t);
        default: return 0.5f - 0.5f * std::cos(kTwoPiF * t);
    }
}
inline int qualityGrains(int q) { return q <= 0 ? 16 : (q == 1 ? 32 : 64); }

struct TextureControls {
    int mode = txCloud, env = geHann, maxGrains = 32;
    float amount = 0.3f, grainMs = 120, spread = 0.5f, density = 0.5f, pitch = 0, pitchRand = 0, pos = 0.3f, posRand = 0.3f, reverse = 0, feedback = 0;
    bool freeze = false;
};

struct TextureEngine {
    static constexpr int kMax = 64;
    struct Grain { bool active = false; double pos = 0, inc = 1; float t = 0, dt = 0, gl = 1, gr = 1; };
    std::vector<float> bufL, bufR;
    int size = 0, w = 0;
    std::array<Grain, kMax> g{};
    int active = 0;
    double spawnAcc = 0.0, t = 0.0;
    Rng rng{4242};
    std::array<Svf, 2> colour;
    std::array<OnePole, 2> fbHp;
    float fbL = 0, fbR = 0, sr = 48000.0f;

    void prepare(float rate) {
        sr = rate;
        size = nextPow2(int(4.2f * rate));
        bufL.assign(size_t(size), 0.0f);
        bufR.assign(size_t(size), 0.0f);
        reset();
    }
    void reset() {
        std::fill(bufL.begin(), bufL.end(), 0.0f);
        std::fill(bufR.begin(), bufR.end(), 0.0f);
        for (auto& x : g) x.active = false;
        active = 0; spawnAcc = 0; t = 0; fbL = fbR = 0; w = 0;
        rng.setSeed(4242);
        for (auto& f : colour) f.reset();
        for (auto& f : fbHp) f.reset();
    }

    // assinatura de cada modo: tamanho x, densidade (graos/s), altura base, variacao, reverso, filtro (Hz, Q, tipo 0 LP/1 HP/2 BP), distancia (s)
    struct Sig { float sizeMul, dens, pitchSt, pitchRand, reverse, filtHz, filtQ; int filtType; float delayS; };
    static Sig sig(int m) {
        switch (m) {
            case txCosmicDust: return {0.25f, 70, 12, 0.30f, 0.15f, 11000, 0.6f, 1, 0.3f};   // pequenas, esparsas, agudas
            case txFrozen: return {1.8f, 30, 0, 0.02f, 0.3f, 6000, 0.6f, 0, 1.2f};          // sustentadas
            case txReverseCloud: return {1.4f, 22, 0, 0.05f, 1.0f, 7000, 0.6f, 0, 1.5f};
            case txHarmonicDust: return {0.5f, 55, 12, 0.0f, 0.0f, 9000, 0.6f, 0, 0.4f};
            case txDarkMatter: return {1.1f, 48, -12, 0.12f, 0.2f, 800, 0.8f, 0, 0.6f};      // densas e escuras
            case txEthereal: return {2.6f, 16, 7, 0.08f, 0.15f, 3000, 1.2f, 2, 1.0f};       // suaves, atmosfericas
            default: return {2.2f, 18, 0, 0.05f, 0.1f, 4000, 0.6f, 0, 0.8f};                // Granular Cloud: nuvens suaves
        }
    }

    // grava o sinal de entrada (a cauda) e soma as particulas em outL/outR (ja com AMOUNT)
    void process(const float* inL, const float* inR, float* outL, float* outR, int n, const TextureControls& c, float fade) {
        const Sig s = sig(c.mode);
        const bool frozen = c.freeze;                    // GRAIN FREEZE: o buffer para de gravar
        const bool closePos = frozen || c.mode == txFrozen;   // FROZEN PARTICLES: graos longos perto do mesmo ponto
        for (int ch = 0; ch < 2; ++ch) colour[size_t(ch)].set(s.filtHz * (ch ? 1.03f : 1.0f), s.filtQ, sr);
        for (auto& f : fbHp) f.setCutoff(120.0f, sr);
        const float fb = clampv(c.feedback, 0.0f, 0.7f);
        const float dens = s.dens * (0.15f + 1.7f * c.density);
        const float sizeS = clampv(c.grainMs * s.sizeMul, 5.0f, 2000.0f) * 0.001f;
        const int cap = std::min(kMax, c.maxGrains);
        const int env = c.mode == txCosmicDust ? geDecay : c.env;
        for (int i = 0; i < n; ++i) {
            t += 1.0 / double(sr);
            if (!frozen) {
                bufL[size_t(w)] = inL[i] + fbHp[0].hp(fbL) * fb;
                bufR[size_t(w)] = inR[i] + fbHp[1].hp(fbR) * fb;
                w = (w + 1) & (size - 1);
            }
            float yl = 0, yr = 0;
            if (fade > 0.0f) {
                spawnAcc += double(dens) / double(sr);
                while (spawnAcc >= 1.0) {
                    spawnAcc -= 1.0;
                    if (active >= cap) break;
                    for (auto& x : g) {
                        if (x.active) continue;
                        const float base = s.delayS * (0.3f + 1.4f * c.pos);
                        const float back = closePos ? base * 0.3f + c.posRand * 0.9f * rng.uni() + sizeS : base + c.posRand * 2.2f * rng.uni() + sizeS;
                        const double start = double(w) - double(std::min(back, 3.9f) * sr);
                        float st = s.pitchSt + c.pitch + rng.bi() * (s.pitchRand + c.pitchRand) * 12.0f;
                        if (c.mode == txHarmonicDust) { static constexpr float kH[4] = {0, 7, 12, 19}; st = c.pitch + kH[rng.next() % 4u]; }
                        const bool rev = rng.uni() < std::max(s.reverse, c.reverse);
                        x.inc = std::exp2(double(st) / 12.0) * (rev ? -1.0 : 1.0);
                        x.pos = rev ? start + double(sizeS * sr) * std::fabs(x.inc) : start;
                        x.t = 0.0f;
                        x.dt = 1.0f / (sizeS * (0.8f + 0.4f * rng.uni()) * sr);
                        const float pan = rng.bi() * c.spread;
                        const float a = (pan + 1.0f) * 0.25f * kPiF;
                        x.gl = std::cos(a) * 1.41421356f;
                        x.gr = std::sin(a) * 1.41421356f;
                        x.active = true;
                        ++active;
                        break;
                    }
                }
                for (auto& x : g) {
                    if (!x.active) continue;
                    const float win = grainWindow(env, x.t);
                    const double p = x.pos;
                    const double fl = std::floor(p);
                    const int i0 = int(fl);
                    const float fr = float(p - fl);
                    const int a0 = i0 & (size - 1), a1 = (i0 + 1) & (size - 1);
                    yl += (bufL[size_t(a0)] + fr * (bufL[size_t(a1)] - bufL[size_t(a0)])) * win * x.gl;
                    yr += (bufR[size_t(a0)] + fr * (bufR[size_t(a1)] - bufR[size_t(a0)])) * win * x.gr;
                    x.pos += x.inc;
                    x.t += x.dt;
                    if (x.t >= 1.0f) { x.active = false; --active; }
                }
                const float norm = 1.0f / std::sqrt(std::max(1.0f, dens * sizeS));
                yl *= norm;
                yr *= norm;
                if (s.filtType == 1) { yl = colour[0].hp(yl); yr = colour[1].hp(yr); }
                else if (s.filtType == 2) { yl = colour[0].bpNorm(yl) * 1.6f; yr = colour[1].bpNorm(yr) * 1.6f; }
                else { yl = colour[0].lp(yl); yr = colour[1].lp(yr); }
                yl = 0.9f * fastTanh(yl / 0.9f);
                yr = 0.9f * fastTanh(yr / 0.9f);
            } else if (active > 0) {
                for (auto& x : g) x.active = false;
                active = 0;
            }
            fbL = flushDenormal(yl);
            fbR = flushDenormal(yr);
            const float g2 = c.amount * fade;
            outL[i] += yl * g2;
            outR[i] += yr * g2;
        }
    }
};

}  // namespace vfx
