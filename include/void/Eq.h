// EPINOX VOID FX - EQUALIZER ENGINE do WET: LOW CUT, LOW (shelf), MID (pico), HIGH (shelf), HIGH CUT.
// A mesma funcao calcula os coeficientes do audio e a curva da interface: o grafico e a resposta real.
#pragma once

#include <array>
#include <complex>

#include "Dsp.h"
#include "Params.h"

namespace vfx {

struct EqSettings {
    float lowCut = 20, low = 0, lowFreq = 200, mid = 0, midFreq = 1500, midQ = 0.8f, high = 0, highFreq = 6000, highCut = 20000;
    bool steep = false;   // 24 dB/oct nos cortes
};
inline EqSettings eqFromParams(const ParamValues& p) {
    EqSettings e;
    e.lowCut = p[P::eqLowCut]; e.low = p[P::eqLow]; e.lowFreq = p[P::eqLowFreq];
    e.mid = p[P::eqMid]; e.midFreq = p[P::eqMidFreq]; e.midQ = p[P::eqMidQ];
    e.high = p[P::eqHigh]; e.highFreq = p[P::eqHighFreq]; e.highCut = p[P::eqHighCut];
    e.steep = p.i(P::eqSlope) == 1;
    return e;
}

struct BiquadCoefs { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
inline BiquadCoefs hpCoefs(float hz, float q, float sr) {
    const float w = kTwoPiF * clampv(hz, 5.0f, 0.45f * sr) / sr, c = std::cos(w), al = std::sin(w) / (2.0f * q);
    const float a0 = 1.0f + al;
    return {(1.0f + c) * 0.5f / a0, -(1.0f + c) / a0, (1.0f + c) * 0.5f / a0, -2.0f * c / a0, (1.0f - al) / a0};
}
inline BiquadCoefs lpCoefs(float hz, float q, float sr) {
    const float w = kTwoPiF * clampv(hz, 5.0f, 0.45f * sr) / sr, c = std::cos(w), al = std::sin(w) / (2.0f * q);
    const float a0 = 1.0f + al;
    return {(1.0f - c) * 0.5f / a0, (1.0f - c) / a0, (1.0f - c) * 0.5f / a0, -2.0f * c / a0, (1.0f - al) / a0};
}
inline BiquadCoefs fromBiquad(const Biquad& b) { return {b.b0, b.b1, b.b2, b.a1, b.a2}; }
inline void setBiquad(Biquad& b, const BiquadCoefs& c) { b.b0 = c.b0; b.b1 = c.b1; b.b2 = c.b2; b.a1 = c.a1; b.a2 = c.a2; }

// todos os estagios na ordem do audio
struct EqDesign {
    std::array<BiquadCoefs, 7> st{};
    int n = 0;
};
inline EqDesign designEq(const EqSettings& e, float sr) {
    EqDesign d;
    // 24 dB/oct = 2 secoes Butterworth (Q 0.541 e 1.307); 12 dB/oct = 1 secao (Q 0.707)
    if (e.lowCut > 20.5f) {
        if (e.steep) { d.st[size_t(d.n++)] = hpCoefs(e.lowCut, 0.5412f, sr); d.st[size_t(d.n++)] = hpCoefs(e.lowCut, 1.3066f, sr); }
        else d.st[size_t(d.n++)] = hpCoefs(e.lowCut, 0.7071f, sr);
    }
    Biquad tmp;
    tmp.setLowShelf(e.lowFreq, e.low, sr); d.st[size_t(d.n++)] = fromBiquad(tmp);
    tmp.setPeak(e.midFreq, e.midQ, e.mid, sr); d.st[size_t(d.n++)] = fromBiquad(tmp);
    tmp.setHighShelf(e.highFreq, e.high, sr); d.st[size_t(d.n++)] = fromBiquad(tmp);
    if (e.highCut < std::min(19999.0f, 0.45f * sr)) {
        if (e.steep) { d.st[size_t(d.n++)] = lpCoefs(e.highCut, 0.5412f, sr); d.st[size_t(d.n++)] = lpCoefs(e.highCut, 1.3066f, sr); }
        else d.st[size_t(d.n++)] = lpCoefs(e.highCut, 0.7071f, sr);
    }
    return d;
}
// resposta (dB) em hz: usada pela curva da interface e pelos testes
inline float eqMagnitudeDb(const EqDesign& d, float hz, float sr) {
    const std::complex<double> z1 = std::polar(1.0, -2.0 * kPi * double(hz) / double(sr));
    const std::complex<double> z2 = z1 * z1;
    std::complex<double> h(1.0, 0.0);
    for (int i = 0; i < d.n; ++i) {
        const auto& c = d.st[size_t(i)];
        h *= (double(c.b0) + double(c.b1) * z1 + double(c.b2) * z2) / (1.0 + double(c.a1) * z1 + double(c.a2) * z2);
    }
    return float(20.0 * std::log10(std::abs(h) + 1e-12));
}

struct WetEq {
    std::array<std::array<Biquad, 7>, 2> st;
    int n = 0;
    void apply(const EqDesign& d) {
        if (d.n != n) for (auto& ch : st) for (auto& b : ch) b.reset();
        n = d.n;
        for (auto& ch : st) for (int i = 0; i < n; ++i) setBiquad(ch[size_t(i)], d.st[size_t(i)]);
    }
    void reset() { for (auto& ch : st) for (auto& b : ch) b.reset(); }
    void process(float& l, float& r) {
        for (int i = 0; i < n; ++i) { l = st[0][size_t(i)].process(l); r = st[1][size_t(i)].process(r); }
    }
};

}  // namespace vfx
