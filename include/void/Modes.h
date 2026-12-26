// EPINOX VOID FX - perfis dos 7 SPACE ENGINES e curvas do GRAVITY ENGINE.
// Cada modo muda a topologia de verdade: tamanho e espalhamento das linhas, difusao de entrada e interna,
// damping em 2 bandas, modulacao, reflexoes iniciais, saturacao interna e o shimmer interno.
#pragma once

#include "Params.h"

namespace vfx {

struct SpaceProfile {
    // linhas da FDN
    float baseMs;           // comprimento medio (SIZE = 100%)
    float spread;           // 0 = todas iguais, 1 = de 0.45x a 1.55x do medio
    float minScale;         // SIZE = 0% (fracao do baseMs)
    // difusao
    int inputStages;        // allpass de entrada (4 ou 6)
    float inputDiffMax;     // coeficiente com DIFFUSION = 100%
    float loopDiffMax;      // allpass dentro de cada linha
    int loopStages;         // 1 ou 2 allpass por linha
    // decaimento
    float rtMul;            // RT60 efetivo = DECAY * rtMul
    float hfRatioMin;       // razao RT agudos/graves com DAMPING = 100%
    float hfRatioMax;       // com DAMPING = 0%
    float xoverHz;          // frequencia de divisao das 2 bandas
    float lfRatio;          // > 1: graves duram mais (DARK)
    // modulacao interna
    float modDepthMs;       // profundidade com MODULATION = 100%
    float modRateHz;        // velocidade media
    float modNoise;         // 0..1 parte em ruido suave (BLACK HOLE)
    // reflexoes iniciais
    float erGain;           // multiplica ER LEVEL
    float erSpreadMs;       // distribuicao dos taps com SIZE = 100%
    // estereo
    float width;            // largura natural da cauda
    // carater
    float loopDrive;        // saturacao suave dentro da realimentacao (ANALOG)
    float innerShimmer;     // shimmer +12 interno (SHIMMER)
    float bloom;            // ATTACK extra (envelope temporal)
    bool energyGovernor;    // INFINITE: a cauda pode sustentar sem crescer
    // GRAVITY (curva de resposta do modo)
    float gFeedback, gConcentrate, gDiffusion, gDensity, gModulation, gDamping, gDecorrelate, gBloom;
    float gravityCurve;     // expoente: < 1 reage cedo, > 1 reage tarde
};

inline const SpaceProfile& spaceProfile(int mode) {
    static const SpaceProfile k[kNumSpaces] = {
        // DARK SPACE: denso, escuro, graves longos, modulacao lenta
        {120.f, 0.75f, 0.18f, 4, 0.72f, 0.55f, 1, 1.0f, 0.18f, 0.55f, 1600.f, 1.15f, 0.9f, 0.22f, 0.10f, 0.7f, 70.f, 1.15f,
         0.0f, 0.0f, 0.10f, false, 0.55f, 0.55f, 0.20f, 0.25f, 0.6f, 0.45f, 0.30f, 0.35f, 1.0f},
        // INFINITE: linhas longas, caudas enormes com governador de energia
        {150.f, 0.70f, 0.25f, 4, 0.70f, 0.60f, 1, 6.0f, 0.45f, 0.85f, 3500.f, 1.0f, 1.2f, 0.28f, 0.25f, 0.4f, 90.f, 1.1f,
         0.0f, 0.0f, 0.15f, true, 1.0f, 0.40f, 0.20f, 0.20f, 0.8f, 0.25f, 0.25f, 0.30f, 0.8f},
        // SHIMMER: claro, difuso, oitava interna na realimentacao
        {105.f, 0.70f, 0.20f, 4, 0.72f, 0.55f, 1, 1.3f, 0.45f, 0.90f, 5000.f, 1.0f, 0.8f, 0.30f, 0.15f, 0.6f, 60.f, 1.2f,
         0.0f, 0.22f, 0.10f, false, 0.50f, 0.40f, 0.25f, 0.20f, 0.6f, 0.20f, 0.35f, 0.40f, 1.0f},
        // BLACK HOLE: difusao extrema, linhas longas e concentradas, modulacao complexa, bloom
        {175.f, 0.45f, 0.30f, 6, 0.75f, 0.70f, 2, 1.6f, 0.30f, 0.75f, 2500.f, 1.05f, 2.2f, 0.17f, 0.70f, 0.4f, 140.f, 1.25f,
         0.0f, 0.0f, 0.45f, false, 1.40f, 0.80f, 0.30f, 0.40f, 1.4f, 0.55f, 0.60f, 0.80f, 0.7f},
        // CINEMATIC: grandes halls, reflexoes iniciais definidas, cauda larga e clara
        {135.f, 0.85f, 0.22f, 4, 0.62f, 0.45f, 1, 1.0f, 0.40f, 0.85f, 6000.f, 1.0f, 0.6f, 0.20f, 0.05f, 1.4f, 120.f, 1.3f,
         0.0f, 0.0f, 0.0f, false, 0.45f, 0.30f, 0.15f, 0.20f, 0.5f, 0.20f, 0.35f, 0.20f, 1.2f},
        // REVERSE: medio, a cauda vai para o motor reverso
        {95.f, 0.70f, 0.20f, 4, 0.68f, 0.50f, 1, 1.0f, 0.35f, 0.80f, 4000.f, 1.0f, 0.6f, 0.25f, 0.10f, 0.5f, 50.f, 1.1f,
         0.0f, 0.0f, 0.0f, false, 0.40f, 0.35f, 0.20f, 0.20f, 0.5f, 0.30f, 0.25f, 0.30f, 1.0f},
        // ANALOG: plate/chamber, difusao rapida, quente, wow/flutter e saturacao suave no laco
        {75.f, 0.60f, 0.16f, 4, 0.74f, 0.62f, 1, 1.0f, 0.30f, 0.70f, 4000.f, 1.0f, 0.7f, 0.65f, 0.25f, 0.9f, 35.f, 1.0f,
         0.35f, 0.0f, 0.0f, false, 0.35f, 0.30f, 0.15f, 0.20f, 0.5f, 0.35f, 0.20f, 0.15f, 1.0f},
    };
    return k[mode < 0 ? 0 : (mode >= kNumSpaces ? kNumSpaces - 1 : mode)];
}

// Valores efetivos do GRAVITY ENGINE para o modo (g = 0..1 depois da curva).
struct GravityFx {
    float rtMul = 1, concentrate = 0, diffusionAdd = 0, densityAdd = 0, modMul = 1, hfMul = 1, decorrelate = 0, bloom = 0, expand = 1;
};
inline GravityFx gravityFx(const SpaceProfile& sp, float gravity) {
    GravityFx f;
    const float g = gravity <= 0.0f ? 0.0f : std::pow(gravity < 1.0f ? gravity : 1.0f, sp.gravityCurve);
    f.rtMul = 1.0f + sp.gFeedback * g;
    f.concentrate = sp.gConcentrate * g;
    f.diffusionAdd = sp.gDiffusion * g;
    f.densityAdd = sp.gDensity * g;
    f.modMul = 1.0f + sp.gModulation * g;
    f.hfMul = 1.0f - sp.gDamping * g * 0.8f;
    f.decorrelate = sp.gDecorrelate * g;
    f.bloom = sp.gBloom * g;
    f.expand = 1.0f + 0.25f * g;
    return f;
}

// padroes de reflexoes iniciais por ROOM SHAPE (tempo relativo 0..1 e ganho) - 24 taps
struct ErPattern { float t[24]; float g[24]; };
inline const ErPattern& erPattern(int shape) {
    static const ErPattern k[6] = {
        // Hall: espalhado, decai devagar
        {{0.03f, 0.07f, 0.10f, 0.14f, 0.17f, 0.21f, 0.25f, 0.28f, 0.33f, 0.37f, 0.41f, 0.45f, 0.50f, 0.54f, 0.58f, 0.63f, 0.67f, 0.72f, 0.76f, 0.81f, 0.85f, 0.90f, 0.95f, 1.0f},
         {0.90f, 0.80f, 0.85f, 0.70f, 0.75f, 0.65f, 0.62f, 0.60f, 0.55f, 0.52f, 0.50f, 0.46f, 0.44f, 0.40f, 0.38f, 0.35f, 0.33f, 0.30f, 0.28f, 0.25f, 0.23f, 0.20f, 0.18f, 0.15f}},
        // Room: curto e denso
        {{0.02f, 0.04f, 0.06f, 0.08f, 0.10f, 0.12f, 0.14f, 0.16f, 0.19f, 0.21f, 0.24f, 0.26f, 0.29f, 0.32f, 0.35f, 0.38f, 0.41f, 0.44f, 0.47f, 0.50f, 0.53f, 0.56f, 0.59f, 0.62f},
         {1.00f, 0.90f, 0.85f, 0.80f, 0.70f, 0.66f, 0.60f, 0.55f, 0.50f, 0.46f, 0.42f, 0.38f, 0.34f, 0.31f, 0.28f, 0.25f, 0.22f, 0.20f, 0.18f, 0.16f, 0.14f, 0.12f, 0.10f, 0.09f}},
        // Chamber: agrupado
        {{0.05f, 0.06f, 0.08f, 0.15f, 0.16f, 0.18f, 0.27f, 0.28f, 0.30f, 0.38f, 0.40f, 0.42f, 0.50f, 0.52f, 0.55f, 0.62f, 0.64f, 0.67f, 0.74f, 0.77f, 0.80f, 0.86f, 0.90f, 0.94f},
         {0.85f, 0.80f, 0.75f, 0.72f, 0.70f, 0.66f, 0.60f, 0.58f, 0.55f, 0.50f, 0.48f, 0.45f, 0.40f, 0.38f, 0.35f, 0.32f, 0.30f, 0.27f, 0.24f, 0.22f, 0.20f, 0.17f, 0.15f, 0.13f}},
        // Plate: muito denso logo no comeco
        {{0.01f, 0.02f, 0.03f, 0.04f, 0.05f, 0.06f, 0.07f, 0.08f, 0.09f, 0.10f, 0.12f, 0.14f, 0.16f, 0.18f, 0.20f, 0.23f, 0.26f, 0.29f, 0.32f, 0.36f, 0.40f, 0.44f, 0.48f, 0.52f},
         {0.70f, 0.70f, 0.68f, 0.66f, 0.64f, 0.62f, 0.60f, 0.58f, 0.56f, 0.54f, 0.50f, 0.46f, 0.42f, 0.38f, 0.34f, 0.30f, 0.27f, 0.24f, 0.21f, 0.18f, 0.16f, 0.14f, 0.12f, 0.10f}},
        // Cathedral: poucas e distantes, depois um aglomerado
        {{0.08f, 0.15f, 0.22f, 0.30f, 0.36f, 0.42f, 0.47f, 0.52f, 0.56f, 0.60f, 0.63f, 0.66f, 0.69f, 0.72f, 0.75f, 0.78f, 0.81f, 0.84f, 0.87f, 0.90f, 0.92f, 0.95f, 0.97f, 1.0f},
         {0.95f, 0.90f, 0.85f, 0.80f, 0.70f, 0.66f, 0.62f, 0.60f, 0.58f, 0.55f, 0.52f, 0.50f, 0.48f, 0.45f, 0.42f, 0.40f, 0.37f, 0.35f, 0.32f, 0.30f, 0.27f, 0.25f, 0.22f, 0.20f}},
        // Open Space: esparso
        {{0.10f, 0.22f, 0.31f, 0.45f, 0.52f, 0.66f, 0.74f, 0.88f, 1.00f, 0.15f, 0.27f, 0.38f, 0.49f, 0.58f, 0.70f, 0.80f, 0.92f, 0.97f, 0.40f, 0.62f, 0.84f, 0.35f, 0.56f, 0.77f},
         {0.80f, 0.60f, 0.55f, 0.45f, 0.42f, 0.35f, 0.30f, 0.25f, 0.20f, 0.50f, 0.45f, 0.40f, 0.35f, 0.30f, 0.26f, 0.22f, 0.18f, 0.15f, 0.20f, 0.16f, 0.12f, 0.14f, 0.11f, 0.09f}},
    };
    return k[shape < 0 ? 0 : (shape > 5 ? 5 : shape)];
}

}  // namespace vfx
