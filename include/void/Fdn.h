// EPINOX VOID FX - REVERB CORE ENGINE.
// Pre-delay -> reflexoes iniciais (taps) + difusao de entrada (allpass) -> bloom (ATTACK) -> FDN de 8/16 linhas com
// matriz Hadamard (preserva energia), leitura modulada com interpolacao Hermite, allpass dentro de cada linha,
// decaimento em 2 bandas pelo RT60, saturacao suave (ANALOG), FREEZE (ganho 1 + governador de energia) e
// SHIMMER dentro da realimentacao (rotacao da projecao estereo: troca parte do sinal pela versao transposta,
// sem criar energia). Toda memoria e reservada no prepare().
#pragma once

#include <array>
#include <vector>

#include "Dsp.h"
#include "PitchShift.h"

namespace vfx {

inline constexpr int kMaxLines = 16;
inline constexpr int kMaxErTaps = 24;

// valores calculados no passo de controle (pelo Engine) e lidos pelo processamento por amostra
struct ReverbControls {
    int lines = 16;
    float predelaySamples = 0;
    // reflexoes iniciais
    int erTaps = 12;                      // taps ativos (o ultimo entra com rampa por erFrac)
    float erFrac = 1.0f;
    std::array<float, kMaxErTaps> erTimeL{}, erTimeR{}, erGain{};
    float erLevel = 0.5f, erLp = 0.5f;    // erLp = coeficiente de 1 polo (distancia)
    // difusao
    int inputStages = 4;
    float inputG = 0.6f;
    std::array<float, 6> inputDelay{};    // amostras (L; R usa x1.11)
    float bloomG = 0.0f;
    std::array<float, 2> bloomDelay{};
    float loopG = 0.5f;
    int loopStages = 1;
    // FDN
    std::array<float, kMaxLines> len{}, loopApLen{}, gLo{}, gHi{};
    float dampCoef = 0.3f;                // 1 polo da divisao de bandas
    float modDepth = 0.0f;                // amostras
    std::array<float, kMaxLines> modInc{};// radianos por amostra
    float modNoise = 0.0f;
    float loopDrive = 0.0f;
    float lateLevel = 1.0f;
    float inputGain = 1.0f;               // FREEZE: isolamento da entrada
    float freeze = 0.0f;                  // 0..1 (com fade)
    bool governor = false;                // governador de energia (FREEZE, INFINITE, SHIMMER)
    float governorRef = 0.0f;             // energia alvo (FREEZE) ou 0 = so teto absoluto
    // SHIMMER dentro do laco
    float shimRot = 0.0f;                 // 0..0.6
    float shimLayer = 0.0f;               // nivel da camada shimmer na saida
    float shimPitchA = 12.0f, shimPitchB = 12.0f, shimBlend = 0.0f, shimGrainS = 0.08f;
    float shimHpCoef = 0.02f, shimLpCoef = 0.7f;
    int shimGrains = 2;
    float decorrelate = 0.0f;
};

struct ReverbCore {
    float sr = 48000.0f;
    std::vector<float> mem;
    DelayLine pre[2], er[2];
    std::array<std::array<Allpass, 6>, 2> inAp;
    std::array<std::array<Allpass, 2>, 2> bloomAp;
    std::array<DelayLine, kMaxLines> line;
    std::array<std::array<Allpass, 2>, kMaxLines> loopAp;
    std::array<float, kMaxLines> lpState{}, fb{}, curLen{}, modC{}, modS{}, noisePrev{}, noiseNext{};
    std::array<OnePole, 2> erTone;
    std::array<PitchShifter, 4> shim;     // A/B para L e R
    std::array<OnePole, 2> shimHp, shimLp;
    double noiseT = 0.0;
    int tickCounter = 0;
    float energy = 0.0f, energyAcc = 0.0f;
    int energyN = 0;
    float govGain = 1.0f;
    float shimInE = 0.0f, shimOutE = 0.0f;
    float shimOutL = 0.0f, shimOutR = 0.0f;
    bool firstTick = true;

    void prepare(float rate) {
        sr = rate;
        const int preN = nextPow2(int(2.6f * rate));
        const int erN = nextPow2(int(0.6f * rate));
        const int apN = nextPow2(int(0.07f * rate) + 8);
        const int bloomN = nextPow2(int(0.2f * rate) + 8);
        const int lineN = nextPow2(int(0.75f * rate) + 64);
        const int loopApN = nextPow2(int(0.04f * rate) + 8);
        const size_t total = size_t(2 * preN + 2 * erN + 12 * apN + 4 * bloomN + kMaxLines * lineN + 2 * kMaxLines * loopApN);
        mem.assign(total, 0.0f);
        float* p = mem.data();
        auto take = [&](int n) { float* q = p; p += n; return q; };
        for (int c = 0; c < 2; ++c) { pre[c].attach(take(preN), preN); er[c].attach(take(erN), erN); }
        for (auto& ch : inAp) for (auto& a : ch) a.d.attach(take(apN), apN);
        for (auto& ch : bloomAp) for (auto& a : ch) a.d.attach(take(bloomN), bloomN);
        for (auto& l : line) l.attach(take(lineN), lineN);
        for (auto& l : loopAp) for (auto& a : l) a.d.attach(take(loopApN), loopApN);
        for (auto& s : shim) s.prepare(rate);
        reset();
    }

    void reset() {
        std::fill(mem.begin(), mem.end(), 0.0f);
        lpState.fill(0.0f);
        fb.fill(0.0f);
        curLen.fill(0.0f);
        for (int i = 0; i < kMaxLines; ++i) {
            const float ph = 0.73f * float(i) + 0.31f;
            modC[size_t(i)] = std::cos(ph);
            modS[size_t(i)] = std::sin(ph);
        }
        noisePrev.fill(0.0f);
        noiseNext.fill(0.0f);
        for (auto& f : erTone) f.reset();
        for (auto& s : shim) s.reset();
        for (auto& f : shimHp) f.reset();
        for (auto& f : shimLp) f.reset();
        noiseT = 0.0;
        energy = energyAcc = 0.0f;
        energyN = 0;
        govGain = 1.0f;
        shimInE = shimOutE = 0.0f;
        shimOutL = shimOutR = 0.0f;
        firstTick = true;
    }

    // CLEAR TAIL: zera toda a memoria (chamado depois do fade de 30 ms)
    void clearTail() { reset(); }

    // chamado a cada passo de controle (16 amostras), antes das amostras do passo
    void controlTick(const ReverbControls& c) {
        // comprimentos: rampa (sem saltos) -> deslizam como fita quando SIZE/DENSITY mudam
        const float slew = firstTick ? 1.0f : 0.012f;
        for (int i = 0; i < c.lines; ++i) curLen[size_t(i)] += (c.len[size_t(i)] - curLen[size_t(i)]) * slew;
        firstTick = false;
        // ruido suave da modulacao (BLACK HOLE): novo alvo a cada passo, interpolado nas amostras
        noiseT += 16.0 / double(sr) * 0.7;
        for (int i = 0; i < c.lines; ++i) {
            noisePrev[size_t(i)] = noiseNext[size_t(i)];
            noiseNext[size_t(i)] = valueNoise(noiseT * (1.0 + 0.13 * i), 1000u + uint32_t(i) * 17u);
        }
        // renormaliza os osciladores de quadratura
        for (int i = 0; i < kMaxLines; ++i) {
            const float m = 1.0f / std::sqrt(modC[size_t(i)] * modC[size_t(i)] + modS[size_t(i)] * modS[size_t(i)] + 1e-12f);
            modC[size_t(i)] *= m;
            modS[size_t(i)] *= m;
        }
        // energia da rede e governador
        // energia media da rede: 16 amostras sao ruidosas, entao suaviza em ~80 ms
        if (energyN > 0) {
            const float e = energyAcc / float(energyN);
            const float k = std::min(1.0f, float(energyN) / (0.08f * sr));
            energy = energy <= 0.0f ? e : energy + (e - energy) * k;
            energy = flushDenormal(energy);
        }
        energyAcc = 0.0f;
        energyN = 0;
        if (c.governor) {
            const float ceiling = 2.0f;   // teto absoluto (~ +3 dB RMS por linha): nunca cresce sem limite
            float target = c.governorRef > 0.0f ? std::min(c.governorRef, ceiling) : ceiling;
            float want = 1.0f;
            float hiClamp = 1.0f;
            if (c.governorRef > 0.0f) {
                // FREEZE: controle proporcional nos dois sentidos -> a energia fica no nivel do momento do congelamento
                // (compensa as perdas da interpolacao, da modulacao e do pitch do HARMONIC FREEZE)
                if (energy > 1e-9f) want = std::sqrt(target / energy);
                hiClamp = 1.004f;
            } else if (energy > target * 1.02f) {
                want = std::sqrt(target / energy);
            }
            govGain += (clampv(want, 0.95f, hiClamp) - govGain) * 0.5f;
        } else {
            govGain += (1.0f - govGain) * 0.2f;
        }
        // shimmer
        shim[0].set(c.shimPitchA, c.shimGrainS, c.shimGrains);
        shim[1].set(c.shimPitchA, c.shimGrainS * 1.07f, c.shimGrains);
        shim[2].set(c.shimPitchB, c.shimGrainS * 0.93f, c.shimGrains);
        shim[3].set(c.shimPitchB, c.shimGrainS * 1.13f, c.shimGrains);
        for (auto& f : shimHp) f.g = c.shimHpCoef;
        for (auto& f : shimLp) f.g = c.shimLpCoef;
        for (auto& f : erTone) f.g = c.erLp;
        ++tickCounter;
    }

    // uma amostra; inL/inR = sinal do caminho WET; saidas: early, late e camada shimmer
    void process(float inL, float inR, const ReverbControls& c, int sampleInTick, float& erL, float& erR, float& lateL, float& lateR,
                 float& shL, float& shR) {
        const int N = c.lines;
        // ---------------- pre-delay
        pre[0].push(inL);
        pre[1].push(inR);
        const float pdl = c.predelaySamples < 1.0f ? 0.0f : c.predelaySamples;
        const float xl = pdl < 1.0f ? inL : pre[0].tapf(pdl);
        const float xr = pdl < 1.0f ? inR : pre[1].tapf(pdl);
        // ---------------- reflexoes iniciais
        er[0].push(xl);
        er[1].push(xr);
        float el = 0.0f, eR = 0.0f, norm = 0.0f;
        for (int k = 0; k < c.erTaps; ++k) {
            const float g = c.erGain[size_t(k)] * (k == c.erTaps - 1 ? c.erFrac : 1.0f);
            const float s = (k & 1) ? -1.0f : 1.0f;
            el += er[0].tapf(c.erTimeL[size_t(k)]) * g;
            eR += er[1].tapf(c.erTimeR[size_t(k)]) * g * s;
            norm += g * g;
        }
        norm = norm > 1e-6f ? 1.0f / std::sqrt(norm) : 0.0f;
        erL = erTone[0].lp(el * norm) * c.erLevel;
        erR = erTone[1].lp(eR * norm) * c.erLevel;
        // ---------------- difusao de entrada (L e R com comprimentos diferentes)
        float dl = xl * c.inputGain, dr = xr * c.inputGain;
        for (int k = 0; k < c.inputStages; ++k) {
            inAp[0][size_t(k)].delay = c.inputDelay[size_t(k)];
            inAp[1][size_t(k)].delay = c.inputDelay[size_t(k)] * 1.11f;
            inAp[0][size_t(k)].g = c.inputG;
            inAp[1][size_t(k)].g = c.inputG;
            dl = inAp[0][size_t(k)].process(dl);
            dr = inAp[1][size_t(k)].process(dr);
        }
        // ---------------- bloom (ATTACK / GRAVITY): espalha o ataque da cauda no tempo
        if (c.bloomG > 0.001f) {
            for (int k = 0; k < 2; ++k) {
                bloomAp[0][size_t(k)].delay = c.bloomDelay[size_t(k)];
                bloomAp[1][size_t(k)].delay = c.bloomDelay[size_t(k)] * 1.07f;
                bloomAp[0][size_t(k)].g = c.bloomG;
                bloomAp[1][size_t(k)].g = c.bloomG;
                dl = bloomAp[0][size_t(k)].process(dl);
                dr = bloomAp[1][size_t(k)].process(dr);
            }
        }
        // ---------------- FDN
        const float fInterp = float(sampleInTick) / 16.0f;
        std::array<float, kMaxLines> out{};
        float eAcc = 0.0f;
        for (int i = 0; i < N; ++i) {
            // modulacao: senoide de quadratura + ruido suave
            const float cs = modC[size_t(i)], sn = modS[size_t(i)];
            const float inc = c.modInc[size_t(i)];
            modC[size_t(i)] = cs - inc * sn;
            modS[size_t(i)] = sn + inc * cs;
            const float nz = noisePrev[size_t(i)] + (noiseNext[size_t(i)] - noisePrev[size_t(i)]) * fInterp;
            const float m = sn * (1.0f - c.modNoise) + nz * c.modNoise;
            const float d = clampv(curLen[size_t(i)] + m * c.modDepth, 4.0f, float(line[size_t(i)].size - 8));
            float y = line[size_t(i)].tapf(d);
            // allpass dentro da linha (difusao de realimentacao)
            for (int k = 0; k < c.loopStages; ++k) {
                auto& ap = loopAp[size_t(i)][size_t(k)];
                ap.delay = c.loopApLen[size_t(i)] * (k == 0 ? 1.0f : 0.61f);
                ap.g = c.loopG;
                y = ap.process(y);
            }
            // decaimento em 2 bandas: graves com gLo, agudos com gHi
            lpState[size_t(i)] = flushDenormal(lpState[size_t(i)] + c.dampCoef * (y - lpState[size_t(i)]));
            const float lo = lpState[size_t(i)], hi = y - lo;
            float z = (lo * c.gLo[size_t(i)] + hi * c.gHi[size_t(i)]) * govGain;
            if (c.loopDrive > 0.0f) {
                const float k = 1.0f + 3.0f * c.loopDrive;
                z = fastTanh(z * k) / k;
            }
            out[size_t(i)] = z;
            eAcc += y * y;
        }
        energyAcc += eAcc / float(N);
        ++energyN;
        // saida estereo (padroes ortogonais) antes da matriz
        float ol = 0.0f, orr = 0.0f;
        for (int i = 0; i < N; ++i) {
            const float y = out[size_t(i)];
            if (i < N / 2) ol += (i & 1) ? -y : y;
            else orr += (i & 1) ? -y : y;
        }
        const float on = 1.0f / std::sqrt(float(N / 2));
        ol *= on;
        orr *= on;
        // decorrelacao extra (GRAVITY): mistura cruzada com sinal invertido aumenta a diferenca L/R
        if (c.decorrelate > 0.0f) {
            const float a = c.decorrelate * 0.35f;
            const float l2 = ol - a * orr, r2 = orr - a * ol;
            ol = l2;
            orr = r2;
        }
        lateL = ol * c.lateLevel;
        lateR = orr * c.lateLevel;
        // ---------------- SHIMMER: projecao estereo -> pitch -> volta para a rede (rotacao, sem criar energia)
        shL = shR = 0.0f;
        if (c.shimRot > 0.0f || c.shimLayer > 0.0f) {
            const float pa = shim[0].process(ol), pb = shim[1].process(orr);
            float sl = pa, srr = pb;
            if (c.shimBlend > 0.0f) {
                const float qa = shim[2].process(ol), qb = shim[3].process(orr);
                sl = pa * (1.0f - c.shimBlend) + qa * c.shimBlend;
                srr = pb * (1.0f - c.shimBlend) + qb * c.shimBlend;
            }
            sl = shimLp[0].lp(shimHp[0].hp(sl));
            srr = shimLp[1].lp(shimHp[1].hp(srr));
            shimOutL = sl;
            shimOutR = srr;
            shL = sl * c.shimLayer;
            shR = srr * c.shimLayer;
            if (c.shimRot > 0.0f) {
                // o pitch e os filtros perdem energia; a parte que volta para a rede e reajustada ao nivel do que saiu
                // (medias de ~200 ms, ganho 0,5..2) para a rotacao nao drenar nem inflar a cauda
                const float k = 1.0f / (0.2f * sr);
                shimInE = flushDenormal(shimInE + (ol * ol + orr * orr - shimInE) * k);
                shimOutE = flushDenormal(shimOutE + (sl * sl + srr * srr - shimOutE) * k);
                const float comp = shimOutE > 1e-12f ? clampv(std::sqrt(shimInE / shimOutE), 0.5f, 2.0f) : 1.0f;
                // troca a componente (ol, orr) da rede por (sl, srr) na proporcao shimRot
                const float a = c.shimRot;
                const float dL = (sl * comp - ol) * a * on, dR = (srr * comp - orr) * a * on;
                for (int i = 0; i < N; ++i) {
                    if (i < N / 2) out[size_t(i)] += ((i & 1) ? -dL : dL);
                    else out[size_t(i)] += ((i & 1) ? -dR : dR);
                }
            }
        }
        // ---------------- matriz e escrita (entrada distribuida com sinais alternados)
        hadamard(out.data(), N);
        const float inNorm = 1.0f / std::sqrt(float(N / 2));
        for (int i = 0; i < N; ++i) {
            const float src = (i & 1) ? dr : dl;
            const float s = ((i >> 1) & 1) ? -1.0f : 1.0f;
            const float v = out[size_t(i)] + src * s * inNorm;   // c.inputGain ja aplica o INPUT ISOLATION do FREEZE
            line[size_t(i)].push(std::isfinite(v) ? flushDenormal(v) : 0.0f);
        }
    }
};

}  // namespace vfx
