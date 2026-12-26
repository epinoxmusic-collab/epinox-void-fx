// EPINOX VOID FX - SPACE MODULATION ENGINE: LFO (formas, RATE, DEPTH, sync) e os modos de movimento.
#pragma once

#include "Dsp.h"

namespace vfx {

enum ModMode : int { mmSlowOrbit = 0, mmDeepMotion, mmPulsating, mmDrift, mmChaos, mmStereoOrbit };
enum ModShape : int { msSine = 0, msTriangle, msSaw, msRandom, msSampleHold, msSmoothRandom };
enum ModTarget : int { mtAuto = 0, mtDelayLength, mtDiffusion, mtDensity, mtGravity, mtWidth, mtShimmerPitch, mtFilterCutoff, mtTexture };

// valor da forma em fase (ciclos, continuo); seed para as formas aleatorias. Saida -1..1
inline float modShapeValue(int shape, double phase, uint32_t seed) {
    const double fl = std::floor(phase);
    const float f = float(phase - fl);
    switch (shape) {
        case msTriangle: return 1.0f - 4.0f * std::fabs(f - 0.5f);
        case msSaw: return 2.0f * f - 1.0f;
        case msRandom: return hashBi(uint32_t(int64_t(std::floor(phase * 8.0))), seed + 31u);   // ruido em degraus rapidos (8 por ciclo)
        case msSampleHold: return hashBi(uint32_t(int64_t(fl)), seed + 77u);
        case msSmoothRandom: return valueNoise(phase, seed + 9u);
        default: return std::sin(kTwoPiF * f);
    }
}

// destinos efetivos de cada modo de movimento (pesos 0..1) e o comportamento estereo
struct ModRecipe { float delay, diffusion, density, gravity, width, pitch, cutoff, texture, wetTremolo, autopan, rotate; };
inline ModRecipe modRecipe(int mode) {
    switch (mode) {
        case mmDeepMotion: return {1.0f, 0.2f, 0.0f, 0.2f, 0.0f, 0.0f, 0.6f, 0.0f, 0.0f, 0.0f, 0.0f};
        case mmPulsating: return {0.1f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.3f, 0.7f, 0.0f, 0.0f};
        case mmDrift: return {0.6f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.4f, 0.0f, 0.0f, 0.0f, 0.0f};
        case mmChaos: return {0.4f, 0.8f, 0.8f, 0.0f, 0.3f, 0.0f, 0.0f, 0.7f, 0.0f, 0.0f, 0.0f};
        case mmStereoOrbit: return {0.2f, 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f, 0.0f};
        default: return {0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f};   // Slow Orbit: rotacao lenta + linhas
    }
}
inline ModRecipe singleTarget(int target) {
    ModRecipe r{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    switch (target) {
        case mtDelayLength: r.delay = 1; break;
        case mtDiffusion: r.diffusion = 1; break;
        case mtDensity: r.density = 1; break;
        case mtGravity: r.gravity = 1; break;
        case mtWidth: r.width = 1; break;
        case mtShimmerPitch: r.pitch = 1; break;
        case mtFilterCutoff: r.cutoff = 1; break;
        case mtTexture: r.texture = 1; break;
        default: break;
    }
    return r;
}

}  // namespace vfx
