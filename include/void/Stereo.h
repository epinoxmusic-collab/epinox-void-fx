// EPINOX VOID FX - STEREO SPACE ENGINE (no WET): WIDTH 0-200% (M/S), SPREAD (descorrelacao por allpass),
// MID/SIDE BALANCE, ROTATION, CROSSFEED, BALANCE e LOW FREQUENCY WIDTH (graves mais centrais).
// Nao usa so inversao de fase e nao e binaural/multicanal.
#pragma once

#include <array>

#include "Dsp.h"

namespace vfx {

struct StereoControls { float width = 1, spread = 0.5f, midSide = 0, rotation = 0, crossfeed = 0, balance = 0, lowWidth = 1, lowFreq = 150; };

struct StereoSpace {
    float sr = 48000.0f;
    OnePole lowSide;
    std::array<float, 2> apState{};
    float apG = 0.0f;
    void prepare(float rate) { sr = rate; reset(); }
    void reset() { lowSide.reset(); apState = {0, 0}; }
    void setup(const StereoControls& c) { lowSide.setCutoffFast(c.lowFreq, sr); apG = 0.6f * c.spread; }
    void process(float& l, float& r, const StereoControls& c) {
        // SPREAD: allpass de 1a ordem com sinais opostos em L e R (fase diferente sem mudar o espectro)
        if (apG > 0.0f) {
            const float yl = -apG * l + apState[0];
            apState[0] = flushDenormal(l + apG * yl);
            const float yr = apG * r + apState[1];
            apState[1] = flushDenormal(r - apG * yr);
            l = 0.5f * (l + yl);
            r = 0.5f * (r + yr);
            l *= 1.41f;
            r *= 1.41f;
        }
        float m = 0.5f * (l + r), s = 0.5f * (l - r);
        // LOW FREQUENCY WIDTH: a parte grave do lado e reduzida
        const float sLow = lowSide.lp(s);
        s = (s - sLow) + sLow * c.lowWidth;
        s *= c.width;
        // MID/SIDE BALANCE
        m *= (c.midSide > 0.0f ? 1.0f - c.midSide : 1.0f);
        s *= (c.midSide < 0.0f ? 1.0f + c.midSide : 1.0f);
        l = m + s;
        r = m - s;
        // ROTATION (+-45 graus)
        if (c.rotation != 0.0f) {
            const float a = c.rotation * 0.25f * kPiF, cs = std::cos(a), sn = std::sin(a);
            const float l2 = l * cs - r * sn, r2 = l * sn + r * cs;
            l = l2;
            r = r2;
        }
        // CROSSFEED
        if (c.crossfeed > 0.0f) {
            const float k = 0.5f * c.crossfeed;
            const float l2 = l * (1.0f - k) + r * k, r2 = r * (1.0f - k) + l * k;
            l = l2;
            r = r2;
        }
        // BALANCE
        if (c.balance > 0.0f) l *= 1.0f - c.balance;
        if (c.balance < 0.0f) r *= 1.0f + c.balance;
    }
};

}  // namespace vfx
