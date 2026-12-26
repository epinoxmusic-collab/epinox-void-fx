// EPINOX VOID FX - ANALOG COLOR ENGINE (no WET): Clean, Warm, Tape, Tube, Dark Analog, Soft Saturation.
// Saturacao com oversampling 2x (HIGH/ULTRA), WARMTH (prateleira de graves + suaviza agudos), TONE (inclinacao),
// MIX e compensacao de saida. Clean = sem saturacao.
#pragma once

#include <array>

#include "Dsp.h"

namespace vfx {

enum ColorMode : int { cmClean = 0, cmWarm, cmTape, cmTube, cmDarkAnalog, cmSoft };

struct ColorControls { int mode = cmWarm; float drive = 0.3f, warmth = 0.5f, tone = 0.5f, mix = 1.0f; bool comp = true; bool oversample = true; };

inline float colorShape(int mode, float x) {
    switch (mode) {
        case cmClean: return x;
        case cmTape: { const float y = fastTanh(x * 0.9f) / 0.9f; return y - 0.04f * y * y * y; }
        case cmTube: return x >= 0.0f ? fastTanh(x) : 1.35f * fastTanh(x / 1.35f);   // assimetrico (2o harmonico); o passa-altas tira o DC
        case cmDarkAnalog: return fastTanh(x * 1.2f) / 1.2f;
        case cmSoft: return x / (1.0f + std::fabs(x));
        default: return fastTanh(x);   // Warm
    }
}

struct AnalogColor {
    float sr = 48000.0f;
    std::array<HalfBand2x, 2> up, down;
    std::array<Biquad, 2> warmLow, warmHigh, tilt;
    std::array<OnePole, 2> dc;
    void prepare(float rate) { sr = rate; reset(); }
    void reset() {
        for (auto& f : up) f.reset();
        for (auto& f : down) f.reset();
        for (auto& f : warmLow) f.reset();
        for (auto& f : warmHigh) f.reset();
        for (auto& f : tilt) f.reset();
        for (auto& f : dc) f.reset();
    }
    void setup(const ColorControls& c) {
        const float wl = (c.warmth - 0.5f) * 6.0f + (c.mode == cmDarkAnalog ? 1.5f : 0.0f);
        const float wh = -c.warmth * 6.0f - (c.mode == cmDarkAnalog ? 4.0f : 0.0f) - (c.mode == cmTape ? 1.5f : 0.0f);
        const float tl = (c.tone - 0.5f) * 8.0f;
        for (int ch = 0; ch < 2; ++ch) {
            warmLow[size_t(ch)].setLowShelf(220.0f, wl, sr);
            warmHigh[size_t(ch)].setHighShelf(7000.0f, wh, sr);
            tilt[size_t(ch)].setHighShelf(1800.0f, tl, sr);
            dc[size_t(ch)].setCutoff(12.0f, sr);
        }
    }
    float processCh(int ch, float x, const ColorControls& c) {
        const float d = 1.0f + 7.0f * c.drive;
        const float comp = c.comp ? 1.0f / colorShapeGain(c.mode, d) : 1.0f;
        float y;
        if (c.mode == cmClean) y = x;
        else if (c.oversample) {
            // 2x: zero-stuffing (x2 de ganho), filtro, nao linearidade, filtro e decimacao
            const float a = up[size_t(ch)].process(x * 2.0f);
            const float b = up[size_t(ch)].process(0.0f);
            const float sa = colorShape(c.mode, a * d), sb = colorShape(c.mode, b * d);
            down[size_t(ch)].process(sa);
            y = down[size_t(ch)].process(sb);
        } else y = colorShape(c.mode, x * d);
        y = dc[size_t(ch)].hp(y) * comp;
        y = warmLow[size_t(ch)].process(y);
        y = warmHigh[size_t(ch)].process(y);
        y = tilt[size_t(ch)].process(y);
        return x * (1.0f - c.mix) + y * c.mix;
    }
    // ganho aproximado de pequeno sinal da curva com drive d (para a compensacao de saida)
    static float colorShapeGain(int mode, float d) {
        if (mode == cmClean) return 1.0f;
        const float probe = 0.25f;
        return std::max(0.2f, std::fabs(colorShape(mode, probe * d)) / probe);
    }
};

}  // namespace vfx
