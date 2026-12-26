// EPINOX VOID FX - REVERSE ENGINE (modo REVERSE).
// REAL-TIME REVERSE: grava a cauda de um segmento e toca o segmento anterior de tras para frente, com envelope
// crescente (FADE IN / CURVE / AMOUNT), FADE OUT, crossfade de 5 ms entre segmentos e FEEDBACK. Nao le o futuro.
// LOOKAHEAD REVERSE: o Engine atrasa o som direto pelo REVERSE TIME e declara essa latencia ao host.
#pragma once

#include <vector>

#include "Dsp.h"

namespace vfx {

struct ReverseControls {
    int segSamples = 24000;       // comprimento do segmento atual (definido no inicio de cada segmento)
    float amount = 1, fadeIn = 0.8f, fadeOut = 0.05f, curve = 0.5f, feedback = 0, mix = 1;
};

struct ReverseEngine {
    static constexpr float kMaxSeconds = 4.0f;
    std::vector<float> buf[2][2];   // [metade][canal]
    int maxLen = 0;
    int cur = 0;                    // metade sendo gravada
    int pos = 0;                    // posicao dentro do segmento atual
    int len = 24000, prevLen = 0;   // comprimento do segmento atual / do anterior (o que toca)
    float lastL = 0, lastR = 0;
    float sr = 48000.0f;
    bool pendingBoundary = false;

    void prepare(float rate) {
        sr = rate;
        maxLen = int(kMaxSeconds * rate) + 16;
        for (auto& h : buf) for (auto& c : h) c.assign(size_t(maxLen), 0.0f);
        reset();
    }
    void reset() {
        for (auto& h : buf) for (auto& c : h) std::fill(c.begin(), c.end(), 0.0f);
        cur = 0; pos = 0; prevLen = 0; lastL = lastR = 0; pendingBoundary = false;
        len = std::min(len, maxLen);
    }
    // o Engine pede um novo segmento (transporte da DAW ou fim do segmento livre)
    void boundary() { pendingBoundary = true; }

    float envelope(float x, const ReverseControls& c) const {
        // x = 0..1 dentro do segmento tocado (ja invertido: o fim da cauda vem primeiro)
        const float p = 0.4f + 2.6f * c.curve;                      // expoente: suave -> agressivo
        const float rise = c.fadeIn > 0.001f ? clampv(x / c.fadeIn, 0.0f, 1.0f) : 1.0f;
        float e = (1.0f - c.amount) + c.amount * std::pow(rise, p);
        if (c.fadeOut > 0.001f && x > 1.0f - c.fadeOut) e *= clampv((1.0f - x) / c.fadeOut, 0.0f, 1.0f);
        return e;
    }

    // um sample: grava (L,R) e devolve o reverso misturado pelo MIX; freeRun = segmentos de comprimento fixo
    void process(float& l, float& r, const ReverseControls& c, bool freeRun) {
        if (pendingBoundary || (freeRun && pos >= len) || pos >= maxLen) {
            pendingBoundary = false;
            prevLen = std::min(pos, maxLen);
            cur ^= 1;
            pos = 0;
            len = clampv(c.segSamples, 64, maxLen);
        }
        // toca a metade anterior de tras para frente
        float yl = 0.0f, yr = 0.0f;
        if (prevLen > 0 && pos < prevLen) {
            const int idx = prevLen - 1 - pos;
            const int other = cur ^ 1;
            const float x = float(pos) / float(prevLen);
            float e = envelope(x, c);
            const int xf = std::max(1, int(0.005f * sr));
            if (pos < xf) e *= float(pos) / float(xf);                 // crossfade de entrada
            if (prevLen - pos < xf) e *= float(prevLen - pos) / float(xf);
            yl = buf[other][0][size_t(idx)] * e;
            yr = buf[other][1][size_t(idx)] * e;
        }
        // grava a metade atual (com feedback do reverso)
        if (pos < maxLen) {
            buf[cur][0][size_t(pos)] = flushDenormal(l + lastL * c.feedback);
            buf[cur][1][size_t(pos)] = flushDenormal(r + lastR * c.feedback);
        }
        ++pos;
        lastL = yl;
        lastR = yr;
        l = l * (1.0f - c.mix) + yl * c.mix * 1.4f;   // 1.4: o envelope crescente tira energia media
        r = r * (1.0f - c.mix) + yr * c.mix * 1.4f;
    }
};

}  // namespace vfx
