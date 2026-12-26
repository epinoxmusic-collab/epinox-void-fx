// EPINOX VOID FX - DUCKING ENGINE (so no WET) e protecao de saida.
#pragma once

#include "Dsp.h"

namespace vfx {

struct DuckControls {
    float amount = 0.5f, attackMs = 10, releaseMs = 300, holdMs = 20, threshDb = -36, ratio = 8, kneeDb = 6;
    bool rms = false;
    float hpfHz = 20;
};

// detector (pico ou RMS) -> curva de compressao com joelho -> limite de reducao pelo AMOUNT (ate 40 dB)
struct Ducker {
    float sr = 48000.0f;
    float env = 0.0f, rmsAcc = 0.0f, gr = 0.0f;   // gr em dB (positivo = reducao)
    int holdLeft = 0;
    OnePole hp;
    void prepare(float rate) { sr = rate; reset(); }
    void reset() { env = rmsAcc = gr = 0.0f; holdLeft = 0; hp.reset(); }
    // key = sinal de detecao (mono); devolve o ganho linear a aplicar no WET
    float process(float key, const DuckControls& c) {
        hp.setCutoffFast(c.hpfHz, sr);
        const float k = c.hpfHz > 21.0f ? hp.hp(key) : key;
        float lvl;
        if (c.rms) {
            const float a = std::exp(-1.0f / (0.010f * sr));
            rmsAcc = a * rmsAcc + (1.0f - a) * k * k;
            lvl = std::sqrt(rmsAcc);
        } else {
            lvl = std::fabs(k);
        }
        const float db = gainToDb(lvl + 1e-9f);
        // curva estatica com joelho
        const float over = db - c.threshDb;
        float target;
        const float slope = 1.0f - 1.0f / std::max(1.0f, c.ratio);
        if (c.kneeDb > 0.0f && std::fabs(over) <= c.kneeDb * 0.5f) target = slope * (over + c.kneeDb * 0.5f) * (over + c.kneeDb * 0.5f) / (2.0f * c.kneeDb);
        else target = over > 0.0f ? slope * over : 0.0f;
        target = std::min(target, 40.0f * c.amount);
        // attack / hold / release
        const float at = std::exp(-1.0f / (std::max(0.0001f, c.attackMs * 0.001f) * sr));
        const float rt = std::exp(-1.0f / (std::max(0.001f, c.releaseMs * 0.001f) * sr));
        if (target > gr) { gr = target + at * (gr - target); holdLeft = int(c.holdMs * 0.001f * sr); }
        else if (holdLeft > 0) --holdLeft;
        else gr = target + rt * (gr - target);
        gr = flushDenormal(gr);
        return dbToGain(-gr);
    }
};

// SYNC: curva de reducao no tempo do BPM (fase 0..1 dentro da divisao); CURVE = formato
inline float syncDuckGain(double phase, float amount, float curve) {
    const float ph = float(phase - std::floor(phase));
    // ataque instantaneo no inicio da divisao, volta com curva exponencial
    const float p = 0.5f + 3.0f * curve;
    const float rec = std::pow(ph, 1.0f / p);
    const float depthDb = 40.0f * amount;
    return dbToGain(-depthDb * (1.0f - rec));
}

// protecao de saida: teto suave em -0,3 dBFS (so atua perto do teto), soft clip e limitador opcionais
struct OutputProtect {
    float sr = 48000.0f, limGain = 1.0f;
    void prepare(float rate) { sr = rate; limGain = 1.0f; }
    float protect(float x) const {
        const float c = 0.966f;   // -0,3 dBFS
        const float a = std::fabs(x);
        if (a <= 0.8f) return x;
        const float y = 0.8f + (c - 0.8f) * fastTanh((a - 0.8f) / (c - 0.8f));
        return x < 0.0f ? -y : y;
    }
    static float softClip(float x) { return fastTanh(x); }
    // limitador de pico (sem latencia): ataque rapido, release 80 ms
    void limiterTick(float peak) {
        const float ceiling = 0.89f;   // -1 dBFS
        const float want = peak > ceiling ? ceiling / peak : 1.0f;
        if (want < limGain) limGain = want;
        else limGain += (1.0f - limGain) * (1.0f - std::exp(-1.0f / (0.08f * sr)));
    }
};

}  // namespace vfx
