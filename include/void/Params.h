// EPINOX VOID FX - tabela unica de parametros (nucleo, sem JUCE).
// O plugin cria os parametros da DAW a partir desta tabela; o motor le os valores por indice; os presets usam os IDs.
// Os IDs sao estaveis: nunca renomear nem reaproveitar um ID; parametro novo vai no fim e tem padrao neutro.
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace vfx {

enum class PType : uint8_t { Float, Int, Bool, Choice };

struct ParamSpec {
    const char* id;
    const char* name;
    PType type;
    float min, max, def;
    float skewCentre;        // Float: valor no meio do knob (0 = linear)
    const char* unit;        // "s", "Hz", "dB", "%", "st", "ms", "x", ""
    const char* choices;     // Choice: opcoes separadas por '|'
};

// ------------------------------------------------------------------ listas de opcoes
// ordem do mockup (SPACE ENGINE)
inline constexpr const char* kSpaces = "DARK SPACE|INFINITE|SHIMMER|BLACK HOLE|CINEMATIC|REVERSE|ANALOG";
inline constexpr int kNumSpaces = 7;
enum Space : int { spDark = 0, spInfinite, spShimmer, spBlackHole, spCinematic, spReverse, spAnalog };
inline constexpr const char* kSyncDivs = "1/64|1/32|1/32T|1/16|1/16T|1/16D|1/8|1/8T|1/8D|1/4|1/4T|1/4D|1/2|1/2T|1/2D|1 Bar";
inline constexpr int kNumSyncDivs = 16;
inline constexpr const char* kRoomShapes = "Hall|Room|Chamber|Plate|Cathedral|Open Space";
inline constexpr const char* kQualities = "ECO|HIGH|ULTRA";
inline constexpr const char* kFreezeModes = "STATIC|EVOLVING|HARMONIC|GRANULAR";
inline constexpr const char* kFreezeTrig = "MOMENTARY|LATCH";
inline constexpr const char* kShimmerModes = "Single|Ascending|Descending|Dual Octave|Fifth Harmony|Harmonic Cloud|Ethereal|Dark Shimmer";
inline constexpr const char* kDuckModes = "INTERNAL|EXTERNAL|SYNC";
inline constexpr const char* kDuckDetect = "PEAK|RMS";
inline constexpr const char* kDuckRates = "1/16|1/8|1/4|1/2|1 Bar";
inline constexpr const char* kEqSlopes = "12 dB/oct|24 dB/oct";
inline constexpr const char* kEqPos = "POST|PRE";
inline constexpr const char* kModModes = "Slow Orbit|Deep Motion|Pulsating Space|Drift|Chaos|Stereo Orbit";
inline constexpr const char* kModShapes = "Sine|Triangle|Saw|Random|Sample & Hold|Smooth Random";
inline constexpr const char* kModTargets = "AUTO|Delay Length|Diffusion|Density|Gravity|Stereo Width|Shimmer Pitch|Filter Cutoff|Texture Amount";
inline constexpr const char* kModDivs = "1/16|1/8|1/4|1/2|1 Bar|2 Bars|4 Bars|8 Bars";
inline constexpr const char* kTextureModes = "Granular Cloud|Cosmic Dust|Frozen Particles|Reverse Cloud|Harmonic Dust|Dark Matter|Ethereal Space";
inline constexpr const char* kGrainEnvs = "Hann|Tukey|Triangle|Decay";
inline constexpr const char* kReverseDivs = "1/16|1/16T|1/16D|1/8|1/8T|1/8D|1/4|1/4T|1/4D|1/2|1 Bar|2 Bars";
inline constexpr int kNumReverseDivs = 12;
inline constexpr const char* kColorModes = "Clean|Warm|Tape|Tube|Dark Analog|Soft Saturation";
inline constexpr const char* kMixModes = "INSERT|SEND";
inline constexpr const char* kMixLaws = "Equal Power|Linear";

// atalhos de intervalo do SHIMMER (menu do mockup)
inline constexpr int kShimmerSteps[9] = {-24, -12, -7, -5, 5, 7, 12, 19, 24};

namespace P {
enum : int {
    // SPACE ENGINE / DECAY & SIZE / principais
    space = 0, size, decay, predelay, pdSync, pdDiv, gravityOn, gravity, density, diffusion, modulation, mix,
    // avancado da reverb
    erLevel, lateLevel, distance, roomShape, attack, damping, quality,
    // FREEZE
    freeze, freezeMode, freezeFade, freezeIso, freezeMod, freezeMidi, freezeTrig,
    // SHIMMER
    shOn, shPitch, shAmount, shTone, shMix, shMode, shPitch2, shBlend, shFeedback, shGrain, shDrift, shLowCut, shHighCut, shSpread,
    // DUCKING
    dkOn, dkAmount, dkAttack, dkRelease, dkMode, dkThresh, dkHold, dkRatio, dkKnee, dkDetect, dkHpf, dkRate, dkCurve,
    // EQUALIZER (wet)
    eqOn, eqLowCut, eqLow, eqLowFreq, eqMid, eqMidFreq, eqMidQ, eqHigh, eqHighFreq, eqHighCut, eqSlope, eqPos,
    // MODULATION
    mdOn, mdMode, mdShape, mdRate, mdDepth, mdSync, mdDiv, mdTarget,
    // TEXTURE
    txOn, txMode, txAmount, txGrain, txSpread, txDensity, txPitch, txPitchRand, txPos, txPosRand, txReverse, txFeedback, txFreeze, txEnv,
    // REVERSE
    rvTime, rvSync, rvDiv, rvAmount, rvFadeIn, rvFadeOut, rvCurve, rvFeedback, rvMix, rvLookahead,
    // ANALOG COLOR
    anOn, anMode, anDrive, anWarmth, anTone, anMix, anComp,
    // STEREO SPACE
    stWidth, stSpread, stMidSide, stRotation, stCrossfeed, stBalance, stLowWidth, stLowFreq,
    // MIX / INPUT & OUTPUT
    mixMode, mixLaw, killDry, wetSolo, drySolo, inGain, outGain, protect, softClip, limiter, tailBypass,
    numParams
};
}  // namespace P

inline constexpr int kNumParams = P::numParams;

#define F(id, nm, mn, mx, df, sk, un) ParamSpec{id, nm, PType::Float, mn, mx, df, sk, un, ""}
#define I(id, nm, mn, mx, df, un) ParamSpec{id, nm, PType::Int, mn, mx, df, 0.0f, un, ""}
#define B(id, nm, df) ParamSpec{id, nm, PType::Bool, 0.0f, 1.0f, df, 0.0f, "", ""}
#define C(id, nm, ch, n, df) ParamSpec{id, nm, PType::Choice, 0.0f, float(n - 1), df, 0.0f, "", ch}

inline constexpr std::array<ParamSpec, kNumParams> kSpecs{{
    C("space", "Space Engine", kSpaces, kNumSpaces, 6),
    F("size", "Size", 0, 1, 0.4f, 0, "%"), F("decay", "Decay", 0.1f, 120, 2.5f, 4, "s"), F("predelay", "Pre-Delay", 0, 500, 20, 80, "ms"),
    B("pd_sync", "Pre-Delay Sync", 0), C("pd_div", "Pre-Delay Division", kSyncDivs, kNumSyncDivs, 3),
    B("gravity_on", "Gravity On", 0), F("gravity", "Gravity", 0, 1, 0, 0, "%"),
    F("density", "Density", 0, 1, 0.6f, 0, "%"), F("diffusion", "Diffusion", 0, 1, 0.7f, 0, "%"),
    F("modulation", "Modulation", 0, 1, 0.1f, 0, "%"), F("mix", "Mix", 0, 1, 0.25f, 0, "%"),
    F("er_level", "Early Reflections", 0, 1, 0.5f, 0, "%"), F("late_level", "Late Reflections", 0, 1, 1.0f, 0, "%"),
    F("distance", "Distance", 0, 1, 0.3f, 0, "%"), C("room_shape", "Room Shape", kRoomShapes, 6, 0),
    F("attack", "Attack", 0, 1, 0, 0, "%"), F("damping", "Damping", 0, 1, 0.5f, 0, "%"), C("quality", "Quality", kQualities, 3, 1),
    // FREEZE
    B("freeze", "Freeze", 0), C("freeze_mode", "Freeze Mode", kFreezeModes, 4, 0), F("freeze_fade", "Freeze Fade", 0.01f, 10, 0.5f, 1, "s"),
    B("freeze_iso", "Input Isolation", 1), F("freeze_mod", "Freeze Modulation", 0, 1, 0.3f, 0, "%"), B("freeze_midi", "Freeze MIDI Trigger", 1),
    C("freeze_trig", "Freeze MIDI Mode", kFreezeTrig, 2, 0),
    // SHIMMER
    B("sh_on", "Shimmer On", 0), I("sh_pitch", "Shimmer Pitch", -24, 24, 12, "st"), F("sh_amount", "Shimmer Amount", 0, 1, 0.3f, 0, "%"),
    F("sh_tone", "Shimmer Tone", 0, 1, 0.5f, 0, "%"), F("sh_mix", "Shimmer Mix", 0, 1, 0.3f, 0, "%"), C("sh_mode", "Shimmer Mode", kShimmerModes, 8, 0),
    I("sh_pitch2", "Shimmer Pitch 2", -24, 24, 19, "st"), F("sh_blend", "Pitch Blend", 0, 1, 0, 0, "%"), F("sh_feedback", "Shimmer Feedback", 0, 0.6f, 0.25f, 0, "x"),
    F("sh_grain", "Pitch Grain Size", 20, 200, 80, 70, "ms"), F("sh_drift", "Harmonic Drift", 0, 1, 0.1f, 0, "%"),
    F("sh_lowcut", "Shimmer Low Cut", 20, 2000, 300, 300, "Hz"), F("sh_highcut", "Shimmer High Cut", 1000, 20000, 12000, 6000, "Hz"),
    F("sh_spread", "Shimmer Spread", 0, 1, 0.5f, 0, "%"),
    // DUCKING
    B("dk_on", "Ducking On", 0), F("dk_amount", "Ducking Amount", 0, 1, 0.5f, 0, "%"), F("dk_attack", "Ducking Attack", 0.1f, 200, 10, 20, "ms"),
    F("dk_release", "Ducking Release", 10, 5000, 300, 400, "ms"), C("dk_mode", "Ducking Source", kDuckModes, 3, 0),
    F("dk_thresh", "Ducking Threshold", -60, 0, -36, 0, "dB"), F("dk_hold", "Ducking Hold", 0, 500, 20, 0, "ms"),
    F("dk_ratio", "Ducking Ratio", 1, 20, 8, 4, "x"), F("dk_knee", "Ducking Knee", 0, 24, 6, 0, "dB"), C("dk_detect", "Ducking Detector", kDuckDetect, 2, 0),
    F("dk_hpf", "Detector Filter", 20, 1000, 20, 120, "Hz"), C("dk_rate", "Ducking Sync Rate", kDuckRates, 5, 2), F("dk_curve", "Ducking Curve", 0, 1, 0.5f, 0, "%"),
    // EQUALIZER
    B("eq_on", "EQ On", 1), F("eq_lowcut", "Low Cut", 20, 2000, 20, 200, "Hz"), F("eq_low", "Low", -18, 18, 0, 0, "dB"),
    F("eq_lowfreq", "Low Frequency", 40, 1000, 200, 200, "Hz"), F("eq_mid", "Mid", -18, 18, 0, 0, "dB"), F("eq_midfreq", "Mid Frequency", 200, 8000, 1500, 1200, "Hz"),
    F("eq_midq", "Mid Q", 0.2f, 6, 0.8f, 1, ""), F("eq_high", "High", -18, 18, 0, 0, "dB"), F("eq_highfreq", "High Frequency", 1000, 16000, 6000, 5000, "Hz"),
    F("eq_highcut", "High Cut", 1000, 20000, 20000, 6000, "Hz"), C("eq_slope", "Filter Slope", kEqSlopes, 2, 0), C("eq_pos", "EQ Position", kEqPos, 2, 0),
    // MODULATION
    B("md_on", "Modulation On", 1), C("md_mode", "Modulation Mode", kModModes, 6, 0), C("md_shape", "Modulation Shape", kModShapes, 6, 0),
    F("md_rate", "Modulation Rate", 0.01f, 20, 0.18f, 1, "Hz"), F("md_depth", "Modulation Depth", 0, 1, 0.3f, 0, "%"), B("md_sync", "Modulation Sync", 0),
    C("md_div", "Modulation Division", kModDivs, 8, 4), C("md_target", "Modulation Target", kModTargets, 9, 0),
    // TEXTURE
    B("tx_on", "Texture On", 0), C("tx_mode", "Texture Mode", kTextureModes, 7, 0), F("tx_amount", "Texture Amount", 0, 1, 0.3f, 0, "%"),
    F("tx_grain", "Grain Size", 5, 1000, 120, 150, "ms"), F("tx_spread", "Texture Spread", 0, 1, 0.5f, 0, "%"), F("tx_density", "Grain Density", 0, 1, 0.5f, 0, "%"),
    I("tx_pitch", "Grain Pitch", -24, 24, 0, "st"), F("tx_pitchrand", "Pitch Randomization", 0, 1, 0, 0, "%"), F("tx_pos", "Grain Position", 0, 1, 0.3f, 0, "%"),
    F("tx_posrand", "Position Randomization", 0, 1, 0.3f, 0, "%"), F("tx_reverse", "Reverse Probability", 0, 1, 0, 0, "%"),
    F("tx_feedback", "Grain Feedback", 0, 0.7f, 0, 0, "x"), B("tx_freeze", "Grain Freeze", 0), C("tx_env", "Grain Envelope", kGrainEnvs, 4, 0),
    // REVERSE
    F("rv_time", "Reverse Time", 20, 4000, 500, 500, "ms"), B("rv_sync", "Reverse Sync", 1), C("rv_div", "Reverse Division", kReverseDivs, kNumReverseDivs, 6),
    F("rv_amount", "Reverse Amount", 0, 1, 1, 0, "%"), F("rv_fadein", "Reverse Fade In", 0, 1, 0.8f, 0, "%"), F("rv_fadeout", "Reverse Fade Out", 0, 1, 0.05f, 0, "%"),
    F("rv_curve", "Reverse Curve", 0, 1, 0.5f, 0, "%"), F("rv_feedback", "Reverse Feedback", 0, 0.9f, 0, 0, "x"), F("rv_mix", "Reverse Mix", 0, 1, 1, 0, "%"),
    B("rv_lookahead", "Lookahead Reverse", 0),
    // ANALOG COLOR
    B("an_on", "Analog Color On", 0), C("an_mode", "Analog Color Mode", kColorModes, 6, 1), F("an_drive", "Color Drive", 0, 1, 0.3f, 0, "%"),
    F("an_warmth", "Color Warmth", 0, 1, 0.5f, 0, "%"), F("an_tone", "Color Tone", 0, 1, 0.5f, 0, "%"), F("an_mix", "Color Mix", 0, 1, 1, 0, "%"),
    B("an_comp", "Output Compensation", 1),
    // STEREO SPACE
    F("st_width", "Stereo Width", 0, 2, 1, 0, "%"), F("st_spread", "Stereo Spread", 0, 1, 0.5f, 0, "%"), F("st_ms", "Mid/Side Balance", -1, 1, 0, 0, ""),
    F("st_rotation", "Stereo Rotation", -1, 1, 0, 0, ""), F("st_crossfeed", "Crossfeed", 0, 1, 0, 0, "%"), F("st_balance", "Left/Right Balance", -1, 1, 0, 0, ""),
    F("st_lowwidth", "Low Frequency Width", 0, 1, 1, 0, "%"), F("st_lowfreq", "Low Width Frequency", 20, 500, 150, 120, "Hz"),
    // MIX / IO
    C("mix_mode", "Mix Mode", kMixModes, 2, 0), C("mix_law", "Mix Law", kMixLaws, 2, 0), B("kill_dry", "Kill Dry", 0), B("wet_solo", "Wet Solo", 0),
    B("dry_solo", "Dry Solo", 0), F("in_gain", "Input", -24, 24, 0, 0, "dB"), F("out_gain", "Output", -24, 12, 0, 0, "dB"), B("protect", "Output Protection", 1),
    B("soft_clip", "Soft Clip", 0), B("limiter", "Limiter", 0), B("tail_bypass", "Tail Bypass", 0),
}};
#undef F
#undef I
#undef B
#undef C

inline const ParamSpec& spec(int i) { return kSpecs[size_t(i)]; }
struct ParamIdBuf { char s[32]; };
inline ParamIdBuf paramId(int i) {
    ParamIdBuf b{};
    std::strncpy(b.s, kSpecs[size_t(i)].id, sizeof(b.s) - 1);
    return b;
}
inline int findParam(std::string_view id) {
    for (int i = 0; i < kNumParams; ++i)
        if (id == kSpecs[size_t(i)].id) return i;
    return -1;
}

// numero de opcoes de um Choice
inline int choiceCount(int i) { return int(spec(i).max) + 1; }

struct ParamValues {
    std::array<float, kNumParams> v{};
    ParamValues() { reset(); }
    void reset() { for (int i = 0; i < kNumParams; ++i) v[size_t(i)] = spec(i).def; }
    float operator[](int i) const { return v[size_t(i)]; }
    float& operator[](int i) { return v[size_t(i)]; }
    int i(int p) const { return int(std::lround(v[size_t(p)])); }
    bool b(int p) const { return v[size_t(p)] > 0.5f; }
};

inline float clampToSpec(int i, float x) {
    const auto& s = spec(i);
    if (!(x == x)) return s.def;
    if (x < s.min) x = s.min;
    if (x > s.max) x = s.max;
    if (s.type != PType::Float) x = std::round(x);
    return x;
}

// divisoes ritmicas em batidas (semínimas)
inline double syncDivBeats(int idx) {
    static const double t[kNumSyncDivs] = {1.0 / 16, 1.0 / 8, 1.0 / 12, 1.0 / 4, 1.0 / 6, 3.0 / 8, 0.5, 1.0 / 3, 0.75, 1.0, 2.0 / 3, 1.5, 2.0, 4.0 / 3, 3.0, 4.0};
    return t[idx < 0 ? 0 : (idx >= kNumSyncDivs ? kNumSyncDivs - 1 : idx)];
}
inline double reverseDivBeats(int idx) {
    static const double t[kNumReverseDivs] = {0.25, 1.0 / 6, 0.375, 0.5, 1.0 / 3, 0.75, 1.0, 2.0 / 3, 1.5, 2.0, 4.0, 8.0};
    return t[idx < 0 ? 0 : (idx >= kNumReverseDivs ? kNumReverseDivs - 1 : idx)];
}
inline double modDivBeats(int idx) {
    static const double t[8] = {0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0, 32.0};
    return t[idx < 0 ? 0 : (idx > 7 ? 7 : idx)];
}
inline double duckDivBeats(int idx) {
    static const double t[5] = {0.25, 0.5, 1.0, 2.0, 4.0};
    return t[idx < 0 ? 0 : (idx > 4 ? 4 : idx)];
}

}  // namespace vfx
