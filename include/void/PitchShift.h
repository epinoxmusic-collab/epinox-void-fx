// EPINOX VOID FX - pitch shifter em tempo real (linha de atraso com graos sobrepostos e janela Hann).
// Sem latencia declarada: os graos leem o passado do proprio buffer. 2 graos (ECO/HIGH) ou 4 (ULTRA).
#pragma once

#include <vector>

#include "Dsp.h"

namespace vfx {

struct PitchShifter {
    std::vector<float> buf;
    int size = 0, w = 0;
    float sr = 48000.0f;
    int grains = 2;
    double phase = 0.0;        // 0..1 dentro do grao
    float grainS = 0.08f;      // tamanho do grao em segundos
    float ratio = 2.0f;        // 2 = +12 st

    void prepare(float rate) {
        sr = rate;
        size = nextPow2(int(0.5f * rate) + 8);
        buf.assign(size_t(size), 0.0f);
        reset();
    }
    void reset() { std::fill(buf.begin(), buf.end(), 0.0f); w = 0; phase = 0.0; }
    void set(float semitones, float grainSeconds, int numGrains) {
        ratio = std::exp2(semitones / 12.0f);
        grainS = clampv(grainSeconds, 0.02f, 0.2f);
        grains = numGrains >= 4 ? 4 : 2;
    }
    float read(double d) const {
        // d = atraso em amostras (>= 1), interpolacao linear (graos longos: suficiente e barato)
        const double p = double(w) - d;
        const double fl = std::floor(p);
        const int i0 = int(fl);
        const float f = float(p - fl);
        const float a = buf[size_t(i0 & (size - 1))], b = buf[size_t((i0 + 1) & (size - 1))];
        return a + f * (b - a);
    }
    float process(float x) {
        buf[size_t(w)] = x;
        w = (w + 1) & (size - 1);
        // a cabeca de leitura anda a (1 - ratio) por amostra: atraso cresce (ratio < 1) ou encolhe (ratio > 1)
        const double len = double(grainS) * sr;
        phase += double(1.0f - ratio) / len;
        phase -= std::floor(phase);
        float y = 0.0f;
        const float norm = grains == 4 ? 0.5f : 1.0f;   // soma das janelas Hann = 1 (2 graos) ou 2 (4 graos)
        for (int k = 0; k < grains; ++k) {
            double ph = phase + double(k) / double(grains);
            ph -= std::floor(ph);
            const double d = 2.0 + ph * len;
            const float win = 0.5f - 0.5f * std::cos(kTwoPiF * float(ph));
            y += read(d) * win;
        }
        return flushDenormal(y * norm);
    }
};

}  // namespace vfx
