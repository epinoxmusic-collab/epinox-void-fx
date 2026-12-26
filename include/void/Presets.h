// GERADO por tools/gen_presets.py - nao editar a mao.
#pragma once

#include <string_view>

#include "Params.h"

namespace vfx {

inline constexpr int kNumFamilies = 8;
inline constexpr const char* kFamilyNames[kNumFamilies] = {"EPINOX", "VOID DARK", "VOID INFINITE", "VOID SHIMMER", "VOID BLACK HOLE", "VOID CINEMATIC", "VOID REVERSE", "VOID ANALOG"};

struct PresetValue { const char* id; float v; };
struct FactoryPreset { const char* name; int family; const char* tags; const PresetValue* values; int numValues; };

inline constexpr PresetValue kPV0[] = {{"space", 6.0f}, {"size", 0.4f}, {"decay", 2.5f}, {"predelay", 20.0f}, {"gravity", 0.0f}, {"density", 0.6f}, {"diffusion", 0.7f}, {"modulation", 0.1f}, {"mix", 0.25f}, {"out_gain", -0.27f}};
inline constexpr PresetValue kPV1[] = {{"space", 0.0f}, {"eq_on", 1.0f}, {"eq_highcut", 9000.0f}, {"damping", 0.6f}, {"md_mode", 0.0f}, {"md_rate", 0.12f}, {"md_depth", 0.3f}, {"size", 0.75f}, {"decay", 6.5f}, {"predelay", 30.0f}, {"density", 0.7f}, {"diffusion", 0.75f}, {"modulation", 0.2f}, {"mix", 0.35f}, {"gravity_on", 1.0f}, {"gravity", 0.35f}, {"out_gain", -0.38f}};
inline constexpr PresetValue kPV2[] = {{"space", 0.0f}, {"eq_on", 1.0f}, {"eq_highcut", 6000.0f}, {"damping", 0.8f}, {"md_mode", 0.0f}, {"md_rate", 0.12f}, {"md_depth", 0.3f}, {"size", 0.9f}, {"decay", 11.0f}, {"predelay", 40.0f}, {"density", 0.8f}, {"diffusion", 0.85f}, {"modulation", 0.25f}, {"mix", 0.4f}, {"gravity_on", 1.0f}, {"gravity", 0.55f}, {"out_gain", -0.97f}};
inline constexpr PresetValue kPV3[] = {{"space", 0.0f}, {"eq_on", 1.0f}, {"eq_highcut", 9000.0f}, {"damping", 0.6f}, {"md_mode", 0.0f}, {"md_rate", 0.12f}, {"md_depth", 0.3f}, {"size", 0.6f}, {"decay", 4.2f}, {"predelay", 45.0f}, {"density", 0.55f}, {"diffusion", 0.7f}, {"modulation", 0.15f}, {"mix", 0.3f}, {"dk_on", 1.0f}, {"dk_amount", 0.45f}, {"dk_release", 380.0f}, {"out_gain", 0.99f}};
inline constexpr PresetValue kPV4[] = {{"space", 0.0f}, {"eq_on", 1.0f}, {"eq_highcut", 9000.0f}, {"damping", 0.6f}, {"md_mode", 0.0f}, {"md_rate", 0.12f}, {"md_depth", 0.3f}, {"size", 0.7f}, {"decay", 5.5f}, {"predelay", 25.0f}, {"density", 0.6f}, {"diffusion", 0.6f}, {"modulation", 0.35f}, {"mix", 0.35f}, {"sh_on", 1.0f}, {"sh_mode", 7.0f}, {"sh_pitch", -12.0f}, {"sh_amount", 0.35f}, {"sh_mix", 0.25f}, {"sh_tone", 0.35f}, {"out_gain", -0.07f}};
inline constexpr PresetValue kPV5[] = {{"space", 0.0f}, {"eq_on", 1.0f}, {"eq_highcut", 9000.0f}, {"damping", 0.6f}, {"md_mode", 1.0f}, {"md_rate", 0.12f}, {"md_depth", 0.45f}, {"size", 0.85f}, {"decay", 9.0f}, {"predelay", 60.0f}, {"density", 0.75f}, {"diffusion", 0.8f}, {"modulation", 0.3f}, {"mix", 0.42f}, {"eq_low", 2.0f}, {"eq_high", -3.0f}, {"out_gain", -1.36f}};
inline constexpr PresetValue kPV6[] = {{"space", 0.0f}, {"eq_on", 1.0f}, {"eq_highcut", 9000.0f}, {"damping", 0.6f}, {"md_mode", 0.0f}, {"md_rate", 0.12f}, {"md_depth", 0.3f}, {"size", 1.0f}, {"decay", 16.0f}, {"predelay", 80.0f}, {"density", 0.65f}, {"diffusion", 0.9f}, {"modulation", 0.2f}, {"mix", 0.45f}, {"gravity_on", 1.0f}, {"gravity", 0.4f}, {"er_level", 0.2f}, {"distance", 0.7f}, {"out_gain", -1.3f}};
inline constexpr PresetValue kPV7[] = {{"space", 0.0f}, {"eq_on", 1.0f}, {"eq_highcut", 9000.0f}, {"damping", 0.6f}, {"md_mode", 0.0f}, {"md_rate", 0.12f}, {"md_depth", 0.3f}, {"size", 0.8f}, {"decay", 7.0f}, {"predelay", 20.0f}, {"density", 0.85f}, {"diffusion", 0.7f}, {"modulation", 0.25f}, {"mix", 0.38f}, {"tx_on", 1.0f}, {"tx_mode", 5.0f}, {"tx_amount", 0.4f}, {"tx_grain", 260.0f}, {"tx_spread", 0.7f}, {"out_gain", -0.66f}};
inline constexpr PresetValue kPV8[] = {{"space", 0.0f}, {"eq_on", 1.0f}, {"eq_highcut", 9000.0f}, {"damping", 0.6f}, {"md_mode", 3.0f}, {"md_rate", 0.12f}, {"md_depth", 0.5f}, {"size", 0.95f}, {"decay", 13.0f}, {"predelay", 120.0f}, {"density", 0.6f}, {"diffusion", 0.85f}, {"modulation", 0.4f}, {"mix", 0.45f}, {"st_width", 1.4f}, {"out_gain", -2.01f}};
inline constexpr PresetValue kPV9[] = {{"space", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 90.0f}, {"md_mode", 0.0f}, {"md_rate", 0.08f}, {"md_depth", 0.35f}, {"size", 0.85f}, {"decay", 8.0f}, {"predelay", 30.0f}, {"density", 0.65f}, {"diffusion", 0.8f}, {"modulation", 0.2f}, {"mix", 0.4f}, {"out_gain", -0.89f}};
inline constexpr PresetValue kPV10[] = {{"space", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 90.0f}, {"md_mode", 0.0f}, {"md_rate", 0.08f}, {"md_depth", 0.35f}, {"size", 0.75f}, {"decay", 12.0f}, {"predelay", 20.0f}, {"density", 0.6f}, {"diffusion", 0.75f}, {"modulation", 0.3f}, {"mix", 0.38f}, {"sh_on", 1.0f}, {"sh_pitch", 12.0f}, {"sh_amount", 0.25f}, {"sh_mix", 0.2f}, {"out_gain", -0.95f}};
inline constexpr PresetValue kPV11[] = {{"space", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 90.0f}, {"md_mode", 0.0f}, {"md_rate", 0.08f}, {"md_depth", 0.35f}, {"size", 1.0f}, {"decay", 20.0f}, {"predelay", 50.0f}, {"density", 0.7f}, {"diffusion", 0.9f}, {"modulation", 0.25f}, {"mix", 0.45f}, {"gravity_on", 1.0f}, {"gravity", 0.3f}, {"st_width", 1.3f}, {"out_gain", -2.33f}};
inline constexpr PresetValue kPV12[] = {{"space", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 90.0f}, {"md_mode", 0.0f}, {"md_rate", 0.08f}, {"md_depth", 0.35f}, {"size", 0.9f}, {"decay", 15.0f}, {"predelay", 40.0f}, {"density", 0.75f}, {"diffusion", 0.85f}, {"modulation", 0.2f}, {"mix", 0.45f}, {"freeze_mode", 1.0f}, {"freeze_fade", 1.5f}, {"freeze_mod", 0.5f}, {"tx_on", 1.0f}, {"tx_mode", 2.0f}, {"tx_amount", 0.3f}, {"out_gain", -1.62f}};
inline constexpr PresetValue kPV13[] = {{"space", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 90.0f}, {"md_mode", 3.0f}, {"md_rate", 0.08f}, {"md_depth", 0.45f}, {"size", 0.95f}, {"decay", 30.0f}, {"predelay", 90.0f}, {"density", 0.6f}, {"diffusion", 0.85f}, {"modulation", 0.35f}, {"mix", 0.42f}, {"damping", 0.55f}, {"out_gain", -1.33f}};
inline constexpr PresetValue kPV14[] = {{"space", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 90.0f}, {"md_mode", 0.0f}, {"md_rate", 0.08f}, {"md_depth", 0.35f}, {"size", 0.7f}, {"decay", 9.0f}, {"predelay", 60.0f}, {"density", 0.55f}, {"diffusion", 0.7f}, {"modulation", 0.2f}, {"mix", 0.35f}, {"dk_on", 1.0f}, {"dk_amount", 0.5f}, {"dk_release", 500.0f}, {"out_gain", 1.36f}};
inline constexpr PresetValue kPV15[] = {{"space", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 90.0f}, {"md_mode", 5.0f}, {"md_rate", 0.12f}, {"md_depth", 0.6f}, {"size", 0.85f}, {"decay", 14.0f}, {"predelay", 35.0f}, {"density", 0.65f}, {"diffusion", 0.8f}, {"modulation", 0.3f}, {"mix", 0.42f}, {"st_width", 1.5f}, {"out_gain", -3.22f}};
inline constexpr PresetValue kPV16[] = {{"space", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 90.0f}, {"md_mode", 0.0f}, {"md_rate", 0.08f}, {"md_depth", 0.35f}, {"size", 0.8f}, {"decay", 10.0f}, {"predelay", 25.0f}, {"density", 0.7f}, {"diffusion", 0.8f}, {"modulation", 0.25f}, {"mix", 0.38f}, {"an_on", 1.0f}, {"an_mode", 1.0f}, {"an_drive", 0.2f}, {"an_warmth", 0.6f}, {"out_gain", -1.12f}};
inline constexpr PresetValue kPV17[] = {{"space", 2.0f}, {"sh_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 150.0f}, {"eq_highcut", 16000.0f}, {"md_rate", 0.15f}, {"md_depth", 0.3f}, {"size", 0.75f}, {"decay", 6.0f}, {"predelay", 30.0f}, {"density", 0.6f}, {"diffusion", 0.8f}, {"modulation", 0.2f}, {"mix", 0.38f}, {"sh_pitch", 12.0f}, {"sh_amount", 0.35f}, {"sh_tone", 0.6f}, {"sh_mix", 0.28f}, {"out_gain", 0.41f}};
inline constexpr PresetValue kPV18[] = {{"space", 2.0f}, {"sh_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 150.0f}, {"eq_highcut", 16000.0f}, {"md_rate", 0.15f}, {"md_depth", 0.3f}, {"size", 0.85f}, {"decay", 8.5f}, {"predelay", 40.0f}, {"density", 0.65f}, {"diffusion", 0.85f}, {"modulation", 0.25f}, {"mix", 0.42f}, {"attack", 0.5f}, {"sh_mode", 1.0f}, {"sh_pitch", 12.0f}, {"sh_amount", 0.4f}, {"sh_mix", 0.3f}, {"out_gain", 0.21f}};
inline constexpr PresetValue kPV19[] = {{"space", 2.0f}, {"sh_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 150.0f}, {"eq_highcut", 16000.0f}, {"md_rate", 0.15f}, {"md_depth", 0.3f}, {"size", 0.7f}, {"decay", 5.0f}, {"predelay", 50.0f}, {"density", 0.55f}, {"diffusion", 0.75f}, {"modulation", 0.15f}, {"mix", 0.32f}, {"sh_mode", 6.0f}, {"sh_pitch", 12.0f}, {"sh_amount", 0.3f}, {"sh_tone", 0.75f}, {"sh_mix", 0.25f}, {"dk_on", 1.0f}, {"dk_amount", 0.4f}, {"out_gain", 1.13f}};
inline constexpr PresetValue kPV20[] = {{"space", 2.0f}, {"sh_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 150.0f}, {"eq_highcut", 16000.0f}, {"md_rate", 0.15f}, {"md_depth", 0.3f}, {"size", 0.9f}, {"decay", 10.0f}, {"predelay", 35.0f}, {"density", 0.7f}, {"diffusion", 0.9f}, {"modulation", 0.3f}, {"mix", 0.42f}, {"sh_mode", 6.0f}, {"sh_pitch", 19.0f}, {"sh_amount", 0.3f}, {"sh_mix", 0.22f}, {"tx_on", 1.0f}, {"tx_mode", 6.0f}, {"tx_amount", 0.25f}, {"out_gain", -0.01f}};
inline constexpr PresetValue kPV21[] = {{"space", 2.0f}, {"sh_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 150.0f}, {"eq_highcut", 16000.0f}, {"md_rate", 0.15f}, {"md_depth", 0.3f}, {"size", 0.8f}, {"decay", 7.0f}, {"predelay", 25.0f}, {"density", 0.6f}, {"diffusion", 0.8f}, {"modulation", 0.2f}, {"mix", 0.38f}, {"sh_mode", 4.0f}, {"sh_pitch", 12.0f}, {"sh_amount", 0.35f}, {"sh_mix", 0.3f}, {"out_gain", 0.3f}};
inline constexpr PresetValue kPV22[] = {{"space", 2.0f}, {"sh_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 150.0f}, {"eq_highcut", 16000.0f}, {"md_rate", 0.15f}, {"md_depth", 0.3f}, {"size", 0.65f}, {"decay", 4.5f}, {"predelay", 20.0f}, {"density", 0.55f}, {"diffusion", 0.7f}, {"modulation", 0.15f}, {"mix", 0.3f}, {"sh_mode", 1.0f}, {"sh_pitch", 12.0f}, {"sh_amount", 0.45f}, {"sh_feedback", 0.35f}, {"sh_mix", 0.3f}, {"out_gain", 0.39f}};
inline constexpr PresetValue kPV23[] = {{"space", 2.0f}, {"sh_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 150.0f}, {"eq_highcut", 16000.0f}, {"md_rate", 0.15f}, {"md_depth", 0.3f}, {"size", 1.0f}, {"decay", 14.0f}, {"predelay", 60.0f}, {"density", 0.65f}, {"diffusion", 0.9f}, {"modulation", 0.3f}, {"mix", 0.45f}, {"sh_mode", 3.0f}, {"sh_pitch", 12.0f}, {"sh_amount", 0.3f}, {"sh_mix", 0.25f}, {"st_width", 1.4f}, {"gravity_on", 1.0f}, {"gravity", 0.3f}, {"out_gain", -1.36f}};
inline constexpr PresetValue kPV24[] = {{"space", 2.0f}, {"sh_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 150.0f}, {"eq_highcut", 16000.0f}, {"md_rate", 0.15f}, {"md_depth", 0.3f}, {"size", 0.8f}, {"decay", 9.0f}, {"predelay", 30.0f}, {"density", 0.65f}, {"diffusion", 0.85f}, {"modulation", 0.25f}, {"mix", 0.4f}, {"sh_mode", 5.0f}, {"sh_pitch", 12.0f}, {"sh_amount", 0.35f}, {"sh_drift", 0.5f}, {"sh_mix", 0.3f}, {"out_gain", 0.0f}};
inline constexpr PresetValue kPV25[] = {{"space", 3.0f}, {"gravity_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 60.0f}, {"md_mode", 1.0f}, {"md_rate", 0.1f}, {"md_depth", 0.4f}, {"size", 0.85f}, {"decay", 9.0f}, {"predelay", 40.0f}, {"gravity", 0.6f}, {"density", 0.8f}, {"diffusion", 0.9f}, {"modulation", 0.3f}, {"mix", 0.42f}, {"out_gain", -0.64f}};
inline constexpr PresetValue kPV26[] = {{"space", 3.0f}, {"gravity_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 60.0f}, {"md_mode", 1.0f}, {"md_rate", 0.1f}, {"md_depth", 0.4f}, {"size", 0.7f}, {"decay", 6.0f}, {"predelay", 25.0f}, {"gravity", 0.45f}, {"density", 0.75f}, {"diffusion", 0.85f}, {"modulation", 0.25f}, {"mix", 0.38f}, {"st_width", 0.8f}, {"out_gain", 0.16f}};
inline constexpr PresetValue kPV27[] = {{"space", 3.0f}, {"gravity_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 60.0f}, {"md_mode", 1.0f}, {"md_rate", 0.1f}, {"md_depth", 0.4f}, {"size", 0.6f}, {"decay", 4.0f}, {"predelay", 10.0f}, {"gravity", 0.85f}, {"density", 0.9f}, {"diffusion", 0.8f}, {"modulation", 0.2f}, {"mix", 0.35f}, {"dk_on", 1.0f}, {"dk_amount", 0.6f}, {"dk_release", 250.0f}, {"out_gain", 1.38f}};
inline constexpr PresetValue kPV28[] = {{"space", 3.0f}, {"gravity_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 60.0f}, {"md_mode", 1.0f}, {"md_rate", 0.1f}, {"md_depth", 0.4f}, {"size", 0.95f}, {"decay", 14.0f}, {"predelay", 70.0f}, {"gravity", 0.7f}, {"density", 0.75f}, {"diffusion", 0.9f}, {"modulation", 0.35f}, {"mix", 0.45f}, {"sh_on", 1.0f}, {"sh_pitch", -12.0f}, {"sh_mode", 7.0f}, {"sh_amount", 0.25f}, {"sh_mix", 0.2f}, {"out_gain", -0.84f}};
inline constexpr PresetValue kPV29[] = {{"space", 3.0f}, {"gravity_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 60.0f}, {"md_mode", 1.0f}, {"md_rate", 0.1f}, {"md_depth", 0.4f}, {"size", 1.0f}, {"decay", 18.0f}, {"predelay", 90.0f}, {"gravity", 0.8f}, {"density", 0.85f}, {"diffusion", 0.95f}, {"modulation", 0.3f}, {"mix", 0.45f}, {"damping", 0.75f}, {"eq_highcut", 8000.0f}, {"out_gain", -0.91f}};
inline constexpr PresetValue kPV30[] = {{"space", 3.0f}, {"gravity_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 60.0f}, {"md_mode", 1.0f}, {"md_rate", 0.1f}, {"md_depth", 0.4f}, {"size", 0.8f}, {"decay", 10.0f}, {"predelay", 30.0f}, {"gravity", 0.65f}, {"density", 0.8f}, {"diffusion", 0.85f}, {"modulation", 0.25f}, {"mix", 0.42f}, {"tx_on", 1.0f}, {"tx_mode", 5.0f}, {"tx_amount", 0.35f}, {"tx_grain", 300.0f}, {"out_gain", -0.88f}};
inline constexpr PresetValue kPV31[] = {{"space", 3.0f}, {"gravity_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 60.0f}, {"md_mode", 1.0f}, {"md_rate", 0.1f}, {"md_depth", 0.4f}, {"size", 0.9f}, {"decay", 12.0f}, {"predelay", 50.0f}, {"gravity", 1.0f}, {"density", 0.9f}, {"diffusion", 0.9f}, {"modulation", 0.3f}, {"mix", 0.42f}, {"out_gain", -0.96f}};
inline constexpr PresetValue kPV32[] = {{"space", 3.0f}, {"gravity_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 60.0f}, {"md_mode", 4.0f}, {"md_rate", 0.1f}, {"md_depth", 0.5f}, {"size", 0.85f}, {"decay", 11.0f}, {"predelay", 45.0f}, {"gravity", 0.55f}, {"density", 0.7f}, {"diffusion", 0.85f}, {"modulation", 0.45f}, {"mix", 0.42f}, {"tx_on", 1.0f}, {"tx_mode", 1.0f}, {"tx_amount", 0.3f}, {"out_gain", -1.14f}};
inline constexpr PresetValue kPV33[] = {{"space", 0.0f}, {"size", 0.82f}, {"decay", 7.8f}, {"predelay", 24.0f}, {"gravity_on", 1.0f}, {"gravity", 0.68f}, {"density", 0.56f}, {"diffusion", 0.78f}, {"modulation", 0.24f}, {"mix", 0.42f}, {"sh_on", 1.0f}, {"sh_pitch", 12.0f}, {"sh_amount", 0.36f}, {"sh_tone", 0.68f}, {"sh_mix", 0.28f}, {"dk_on", 1.0f}, {"dk_amount", 0.62f}, {"dk_attack", 10.0f}, {"dk_release", 320.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 120.0f}, {"eq_low", -2.0f}, {"eq_mid", -3.5f}, {"eq_high", 4.0f}, {"eq_highcut", 16000.0f}, {"md_on", 1.0f}, {"md_mode", 0.0f}, {"md_rate", 0.18f}, {"md_depth", 0.48f}, {"tx_on", 1.0f}, {"tx_mode", 0.0f}, {"tx_amount", 0.32f}, {"tx_grain", 420.0f}, {"tx_spread", 0.76f}, {"out_gain", 2.04f}};
inline constexpr PresetValue kPV34[] = {{"space", 4.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 80.0f}, {"room_shape", 0.0f}, {"er_level", 0.6f}, {"md_rate", 0.15f}, {"md_depth", 0.25f}, {"size", 0.85f}, {"decay", 6.0f}, {"predelay", 40.0f}, {"density", 0.6f}, {"diffusion", 0.75f}, {"modulation", 0.15f}, {"mix", 0.38f}, {"st_width", 1.3f}, {"out_gain", -0.83f}};
inline constexpr PresetValue kPV35[] = {{"space", 4.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 80.0f}, {"room_shape", 0.0f}, {"er_level", 0.6f}, {"md_rate", 0.15f}, {"md_depth", 0.25f}, {"size", 0.9f}, {"decay", 7.5f}, {"predelay", 30.0f}, {"density", 0.7f}, {"diffusion", 0.8f}, {"modulation", 0.2f}, {"mix", 0.4f}, {"gravity_on", 1.0f}, {"gravity", 0.3f}, {"out_gain", -0.54f}};
inline constexpr PresetValue kPV36[] = {{"space", 4.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 80.0f}, {"room_shape", 0.0f}, {"er_level", 0.6f}, {"md_rate", 0.15f}, {"md_depth", 0.25f}, {"size", 1.0f}, {"decay", 12.0f}, {"predelay", 80.0f}, {"density", 0.65f}, {"diffusion", 0.85f}, {"modulation", 0.25f}, {"mix", 0.45f}, {"sh_on", 1.0f}, {"sh_pitch", 12.0f}, {"sh_amount", 0.2f}, {"sh_mix", 0.18f}, {"distance", 0.6f}, {"out_gain", -0.48f}};
inline constexpr PresetValue kPV37[] = {{"space", 4.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 80.0f}, {"room_shape", 4.0f}, {"er_level", 0.6f}, {"md_rate", 0.15f}, {"md_depth", 0.25f}, {"size", 0.8f}, {"decay", 5.0f}, {"predelay", 35.0f}, {"density", 0.6f}, {"diffusion", 0.75f}, {"modulation", 0.15f}, {"mix", 0.33f}, {"dk_on", 1.0f}, {"dk_amount", 0.35f}, {"out_gain", 1.17f}};
inline constexpr PresetValue kPV38[] = {{"space", 4.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 80.0f}, {"room_shape", 0.0f}, {"er_level", 0.6f}, {"md_rate", 0.15f}, {"md_depth", 0.4f}, {"size", 0.95f}, {"decay", 10.0f}, {"predelay", 50.0f}, {"density", 0.7f}, {"diffusion", 0.85f}, {"modulation", 0.25f}, {"mix", 0.42f}, {"md_mode", 5.0f}, {"out_gain", -0.9f}};
inline constexpr PresetValue kPV39[] = {{"space", 4.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 80.0f}, {"room_shape", 4.0f}, {"er_level", 0.6f}, {"md_rate", 0.15f}, {"md_depth", 0.25f}, {"size", 1.0f}, {"decay", 9.0f}, {"predelay", 60.0f}, {"density", 0.75f}, {"diffusion", 0.8f}, {"modulation", 0.2f}, {"mix", 0.42f}, {"damping", 0.4f}, {"out_gain", -0.32f}};
inline constexpr PresetValue kPV40[] = {{"space", 4.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 80.0f}, {"room_shape", 0.0f}, {"er_level", 0.6f}, {"md_rate", 0.15f}, {"md_depth", 0.25f}, {"size", 0.85f}, {"decay", 7.0f}, {"predelay", 30.0f}, {"density", 0.6f}, {"diffusion", 0.8f}, {"modulation", 0.2f}, {"mix", 0.38f}, {"sh_on", 1.0f}, {"sh_mode", 1.0f}, {"sh_pitch", 12.0f}, {"sh_amount", 0.3f}, {"sh_mix", 0.25f}, {"attack", 0.35f}, {"out_gain", -0.33f}};
inline constexpr PresetValue kPV41[] = {{"space", 5.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 120.0f}, {"rv_sync", 1.0f}, {"md_depth", 0.2f}, {"size", 0.7f}, {"decay", 4.0f}, {"predelay", 10.0f}, {"density", 0.65f}, {"diffusion", 0.75f}, {"modulation", 0.15f}, {"mix", 0.4f}, {"rv_div", 6.0f}, {"gravity_on", 1.0f}, {"gravity", 0.4f}, {"out_gain", 1.15f}};
inline constexpr PresetValue kPV42[] = {{"space", 5.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 120.0f}, {"rv_sync", 1.0f}, {"md_depth", 0.2f}, {"size", 0.6f}, {"decay", 3.0f}, {"predelay", 0.0f}, {"density", 0.6f}, {"diffusion", 0.7f}, {"modulation", 0.1f}, {"mix", 0.38f}, {"rv_div", 9.0f}, {"rv_fadein", 0.9f}, {"out_gain", 1.34f}};
inline constexpr PresetValue kPV43[] = {{"space", 5.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 120.0f}, {"rv_sync", 1.0f}, {"md_depth", 0.2f}, {"size", 0.85f}, {"decay", 6.0f}, {"predelay", 20.0f}, {"density", 0.65f}, {"diffusion", 0.85f}, {"modulation", 0.2f}, {"mix", 0.42f}, {"rv_div", 10.0f}, {"rv_curve", 0.7f}, {"out_gain", 1.81f}};
inline constexpr PresetValue kPV44[] = {{"space", 5.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 120.0f}, {"rv_sync", 1.0f}, {"md_depth", 0.2f}, {"size", 0.9f}, {"decay", 8.0f}, {"predelay", 30.0f}, {"density", 0.7f}, {"diffusion", 0.85f}, {"modulation", 0.25f}, {"mix", 0.45f}, {"rv_div", 10.0f}, {"rv_feedback", 0.3f}, {"sh_on", 1.0f}, {"sh_pitch", 12.0f}, {"sh_amount", 0.2f}, {"sh_mix", 0.15f}, {"out_gain", 1.96f}};
inline constexpr PresetValue kPV45[] = {{"space", 5.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 120.0f}, {"rv_sync", 1.0f}, {"md_depth", 0.2f}, {"size", 0.75f}, {"decay", 5.0f}, {"predelay", 15.0f}, {"density", 0.75f}, {"diffusion", 0.8f}, {"modulation", 0.15f}, {"mix", 0.4f}, {"rv_div", 6.0f}, {"damping", 0.7f}, {"eq_highcut", 8000.0f}, {"out_gain", 1.12f}};
inline constexpr PresetValue kPV46[] = {{"space", 5.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 120.0f}, {"rv_sync", 1.0f}, {"md_depth", 0.2f}, {"size", 0.8f}, {"decay", 5.5f}, {"predelay", 10.0f}, {"density", 0.65f}, {"diffusion", 0.8f}, {"modulation", 0.2f}, {"mix", 0.42f}, {"rv_div", 9.0f}, {"rv_curve", 0.85f}, {"rv_fadein", 1.0f}, {"out_gain", 1.78f}};
inline constexpr PresetValue kPV47[] = {{"space", 5.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 120.0f}, {"rv_sync", 1.0f}, {"md_depth", 0.4f}, {"size", 0.65f}, {"decay", 3.5f}, {"predelay", 5.0f}, {"density", 0.6f}, {"diffusion", 0.7f}, {"modulation", 0.3f}, {"mix", 0.38f}, {"rv_div", 3.0f}, {"md_mode", 2.0f}, {"md_sync", 1.0f}, {"md_div", 2.0f}, {"out_gain", 1.24f}};
inline constexpr PresetValue kPV48[] = {{"space", 5.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 120.0f}, {"rv_sync", 1.0f}, {"md_depth", 0.2f}, {"size", 0.8f}, {"decay", 6.5f}, {"predelay", 25.0f}, {"density", 0.6f}, {"diffusion", 0.8f}, {"modulation", 0.2f}, {"mix", 0.42f}, {"rv_div", 10.0f}, {"tx_on", 1.0f}, {"tx_mode", 3.0f}, {"tx_amount", 0.25f}, {"out_gain", 1.72f}};
inline constexpr PresetValue kPV49[] = {{"space", 6.0f}, {"an_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 70.0f}, {"md_rate", 0.25f}, {"md_depth", 0.25f}, {"size", 0.55f}, {"decay", 3.0f}, {"predelay", 20.0f}, {"density", 0.6f}, {"diffusion", 0.7f}, {"modulation", 0.15f}, {"mix", 0.3f}, {"an_mode", 1.0f}, {"an_drive", 0.25f}, {"an_warmth", 0.65f}, {"out_gain", 0.37f}};
inline constexpr PresetValue kPV50[] = {{"space", 6.0f}, {"an_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 70.0f}, {"md_rate", 0.25f}, {"md_depth", 0.25f}, {"size", 0.5f}, {"decay", 2.4f}, {"predelay", 30.0f}, {"density", 0.65f}, {"diffusion", 0.75f}, {"modulation", 0.2f}, {"mix", 0.28f}, {"an_mode", 3.0f}, {"an_drive", 0.3f}, {"an_warmth", 0.55f}, {"out_gain", 0.37f}};
inline constexpr PresetValue kPV51[] = {{"space", 6.0f}, {"an_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 70.0f}, {"md_rate", 0.25f}, {"md_depth", 0.25f}, {"room_shape", 0.0f}, {"size", 0.7f}, {"decay", 3.8f}, {"predelay", 25.0f}, {"density", 0.65f}, {"diffusion", 0.7f}, {"modulation", 0.15f}, {"mix", 0.3f}, {"an_mode", 2.0f}, {"an_drive", 0.3f}, {"an_warmth", 0.6f}, {"er_level", 0.6f}, {"out_gain", 0.3f}};
inline constexpr PresetValue kPV52[] = {{"space", 6.0f}, {"an_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 70.0f}, {"md_rate", 0.25f}, {"md_depth", 0.35f}, {"size", 0.75f}, {"decay", 5.5f}, {"predelay", 35.0f}, {"density", 0.6f}, {"diffusion", 0.8f}, {"modulation", 0.25f}, {"mix", 0.38f}, {"an_mode", 5.0f}, {"an_drive", 0.25f}, {"md_mode", 3.0f}, {"out_gain", 0.13f}};
inline constexpr PresetValue kPV53[] = {{"space", 6.0f}, {"an_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 70.0f}, {"md_rate", 0.25f}, {"md_depth", 0.5f}, {"size", 0.65f}, {"decay", 4.5f}, {"predelay", 40.0f}, {"density", 0.55f}, {"diffusion", 0.75f}, {"modulation", 0.4f}, {"mix", 0.38f}, {"an_mode", 2.0f}, {"an_drive", 0.45f}, {"an_warmth", 0.7f}, {"md_mode", 3.0f}, {"out_gain", 0.28f}};
inline constexpr PresetValue kPV54[] = {{"space", 6.0f}, {"an_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 70.0f}, {"md_rate", 0.25f}, {"md_depth", 0.25f}, {"size", 0.8f}, {"decay", 6.0f}, {"predelay", 30.0f}, {"density", 0.65f}, {"diffusion", 0.8f}, {"modulation", 0.2f}, {"mix", 0.38f}, {"an_mode", 1.0f}, {"an_drive", 0.2f}, {"an_warmth", 0.7f}, {"st_width", 1.25f}, {"out_gain", 0.02f}};
inline constexpr PresetValue kPV55[] = {{"space", 6.0f}, {"an_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 70.0f}, {"md_rate", 0.25f}, {"md_depth", 0.25f}, {"room_shape", 3.0f}, {"size", 0.5f}, {"decay", 2.8f}, {"predelay", 15.0f}, {"density", 0.7f}, {"diffusion", 0.8f}, {"modulation", 0.15f}, {"mix", 0.3f}, {"an_mode", 5.0f}, {"an_drive", 0.2f}, {"an_warmth", 0.6f}, {"out_gain", -0.16f}};
inline constexpr PresetValue kPV56[] = {{"space", 6.0f}, {"an_on", 1.0f}, {"eq_on", 1.0f}, {"eq_lowcut", 70.0f}, {"md_rate", 0.25f}, {"md_depth", 0.25f}, {"size", 0.7f}, {"decay", 5.0f}, {"predelay", 25.0f}, {"density", 0.7f}, {"diffusion", 0.75f}, {"modulation", 0.2f}, {"mix", 0.36f}, {"an_mode", 4.0f}, {"an_drive", 0.35f}, {"an_warmth", 0.75f}, {"damping", 0.65f}, {"out_gain", 0.04f}};

inline constexpr int kNumFactoryPresets = 57;
inline constexpr FactoryPreset kFactoryPresets[kNumFactoryPresets] = {
    {"Epinox Default", 0, "Default,Ambient", kPV0, 10},
    {"Dark Horizon", 1, "Dark,Pad,Ambient", kPV1, 17},
    {"Black Atmosphere", 1, "Dark,Ambient", kPV2, 17},
    {"Midnight Space", 1, "Dark,Vocal", kPV3, 18},
    {"Shadow Frequency", 1, "Dark,Lead,Experimental", kPV4, 21},
    {"Deep Eclipse", 1, "Dark,Pad", kPV5, 17},
    {"Silent Universe", 1, "Dark,Ambient", kPV6, 19},
    {"Dark Matter", 1, "Dark,Granular,Experimental", kPV7, 20},
    {"Lost in Space", 1, "Dark,Ambient,Pad", kPV8, 16},
    {"Endless Space", 2, "Infinite,Ambient,Pad", kPV9, 14},
    {"Eternal Frequency", 2, "Infinite,Pad,Lead", kPV10, 18},
    {"Infinite Horizon", 2, "Infinite,Ambient", kPV11, 17},
    {"Frozen Universe", 2, "Infinite,Experimental,Ambient", kPV12, 20},
    {"Beyond Time", 2, "Infinite,Ambient", kPV13, 15},
    {"Endless Emotion", 2, "Infinite,Vocal,Pad", kPV14, 17},
    {"Eternal Orbit", 2, "Infinite,Ambient,Experimental", kPV15, 15},
    {"Infinite Soul", 2, "Infinite,Pad", kPV16, 18},
    {"Lunar Light", 3, "Shimmer,Pad,Ambient", kPV17, 19},
    {"Celestial Bloom", 3, "Shimmer,Pad", kPV18, 20},
    {"Angelic Frequency", 3, "Shimmer,Vocal,Lead", kPV19, 22},
    {"Ethereal Soul", 3, "Shimmer,Ambient", kPV20, 22},
    {"Cosmic Harmony", 3, "Shimmer,Pad", kPV21, 19},
    {"Ascending Light", 3, "Shimmer,Lead,Pluck", kPV22, 20},
    {"Beyond the Stars", 3, "Shimmer,Ambient", kPV23, 22},
    {"Harmonic Heaven", 3, "Shimmer,Pad,Brass", kPV24, 20},
    {"Event Horizon", 4, "Black Hole,Ambient", kPV25, 16},
    {"Singular Space", 4, "Black Hole,Experimental", kPV26, 17},
    {"Gravity Collapse", 4, "Black Hole,Drums,Experimental", kPV27, 19},
    {"Beyond Gravity", 4, "Black Hole,Ambient,Pad", kPV28, 21},
    {"Cosmic Abyss", 4, "Black Hole,Dark", kPV29, 18},
    {"Dark Singularity", 4, "Black Hole,Dark,Granular", kPV30, 20},
    {"Infinite Mass", 4, "Black Hole,Pad", kPV31, 16},
    {"Lost Dimension", 4, "Black Hole,Experimental", kPV32, 19},
    {"Lunar Space", 5, "Cinematic,Ambient,Pad", kPV33, 35},
    {"Cinematic Horizon", 5, "Cinematic,Pad,Brass", kPV34, 16},
    {"Epic Atmosphere", 5, "Cinematic,Brass,Drums", kPV35, 17},
    {"Beyond the Earth", 5, "Cinematic,Ambient", kPV36, 20},
    {"Celestial Hall", 5, "Cinematic,Vocal", kPV37, 17},
    {"Infinite Cinema", 5, "Cinematic,Pad", kPV38, 16},
    {"Cosmic Cathedral", 5, "Cinematic,Ambient", kPV39, 16},
    {"Ascension Space", 5, "Cinematic,Lead,Shimmer", kPV40, 21},
    {"Reverse Gravity", 6, "Reverse,Experimental", kPV41, 16},
    {"Time Reversal", 6, "Reverse,Vocal", kPV42, 15},
    {"Before the Silence", 6, "Reverse,Ambient", kPV43, 15},
    {"Backward Universe", 6, "Reverse,Experimental,Pad", kPV44, 19},
    {"Reverse Eclipse", 6, "Reverse,Dark", kPV45, 16},
    {"Rising Atmosphere", 6, "Reverse,Ambient,Drums", kPV46, 16},
    {"Temporal Shift", 6, "Reverse,Experimental", kPV47, 17},
    {"Reversed Emotion", 6, "Reverse,Vocal,Pad", kPV48, 17},
    {"Warm Space", 7, "Analog,Ambient", kPV49, 17},
    {"Analog Soul", 7, "Analog,Vocal", kPV50, 17},
    {"Vintage Hall", 7, "Analog,Drums", kPV51, 19},
    {"Organic Atmosphere", 7, "Analog,Pad,Ambient", kPV52, 17},
    {"Tape Dreams", 7, "Analog,Experimental", kPV53, 18},
    {"Warm Horizon", 7, "Analog,Pad", kPV54, 18},
    {"Velvet Space", 7, "Analog,Vocal,Lead", kPV55, 18},
    {"Analog Depth", 7, "Analog,Dark", kPV56, 18},
};

inline ParamValues presetValues(int index) {
    ParamValues pv;
    if (index < 0 || index >= kNumFactoryPresets) return pv;
    const auto& fp = kFactoryPresets[index];
    for (int k = 0; k < fp.numValues; ++k) {
        const int id = findParam(fp.values[k].id);
        if (id >= 0) pv[id] = clampToSpec(id, fp.values[k].v);
    }
    return pv;
}
inline int findPreset(std::string_view name) {
    for (int i = 0; i < kNumFactoryPresets; ++i)
        if (name == kFactoryPresets[i].name) return i;
    return -1;
}

}  // namespace vfx
