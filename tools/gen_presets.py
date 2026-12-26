#!/usr/bin/env python3
"""EPINOX VOID FX - gera include/void/Presets.h.

Edite este arquivo e rode:  python3 tools/gen_presets.py
Cada preset guarda so o que difere do padrao; o resto vem da tabela de parametros (Params.h).
O nivel de saida de cada preset vem de tools/preset_levels.txt (gravado por tools/calibrate_levels.cpp).
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "include", "void", "Presets.h")
LEVELS = os.path.join(ROOT, "tools", "preset_levels.txt")

FAMILIES = ["EPINOX", "VOID DARK", "VOID INFINITE", "VOID SHIMMER", "VOID BLACK HOLE", "VOID CINEMATIC", "VOID REVERSE", "VOID ANALOG"]
SPACE = {"DARK": 0, "INFINITE": 1, "SHIMMER": 2, "BLACK HOLE": 3, "CINEMATIC": 4, "REVERSE": 5, "ANALOG": 6}

# valores em unidades do usuario: % -> 0..1, s, ms, Hz, dB, semitons; escolhas pelo indice
presets = []


def add(name, fam, tags, base=None, **kv):
    merged = dict(base or {})
    merged.update(kv)
    presets.append((name, FAMILIES.index(fam), tags, merged))


# ------------------------------------------------------------------ EPINOX
add("Epinox Default", "EPINOX", "Default,Ambient",
    space=SPACE["ANALOG"], size=0.40, decay=2.5, predelay=20, gravity=0, density=0.60, diffusion=0.70, modulation=0.10, mix=0.25)

# ------------------------------------------------------------------ VOID DARK
DARK = dict(space=SPACE["DARK"], eq_on=1, eq_highcut=9000, damping=0.6, md_mode=0, md_rate=0.12, md_depth=0.3)
add("Dark Horizon", "VOID DARK", "Dark,Pad,Ambient", DARK, size=0.75, decay=6.5, predelay=30, density=0.7, diffusion=0.75, modulation=0.2, mix=0.35, gravity_on=1, gravity=0.35)
add("Black Atmosphere", "VOID DARK", "Dark,Ambient", {**DARK, "eq_highcut": 6000}, size=0.9, decay=11.0, predelay=40, density=0.8, diffusion=0.85, modulation=0.25, mix=0.4, gravity_on=1, gravity=0.55, damping=0.8)
add("Midnight Space", "VOID DARK", "Dark,Vocal", DARK, size=0.6, decay=4.2, predelay=45, density=0.55, diffusion=0.7, modulation=0.15, mix=0.3, dk_on=1, dk_amount=0.45, dk_release=380)
add("Shadow Frequency", "VOID DARK", "Dark,Lead,Experimental", DARK, size=0.7, decay=5.5, predelay=25, density=0.6, diffusion=0.6, modulation=0.35, mix=0.35, sh_on=1, sh_mode=7, sh_pitch=-12, sh_amount=0.35, sh_mix=0.25, sh_tone=0.35)
add("Deep Eclipse", "VOID DARK", "Dark,Pad", DARK, size=0.85, decay=9.0, predelay=60, density=0.75, diffusion=0.8, modulation=0.3, mix=0.42, md_mode=1, md_depth=0.45, eq_low=2, eq_high=-3)
add("Silent Universe", "VOID DARK", "Dark,Ambient", DARK, size=1.0, decay=16.0, predelay=80, density=0.65, diffusion=0.9, modulation=0.2, mix=0.45, gravity_on=1, gravity=0.4, er_level=0.2, distance=0.7)
add("Dark Matter", "VOID DARK", "Dark,Granular,Experimental", DARK, size=0.8, decay=7.0, predelay=20, density=0.85, diffusion=0.7, modulation=0.25, mix=0.38, tx_on=1, tx_mode=5, tx_amount=0.4, tx_grain=260, tx_spread=0.7)
add("Lost in Space", "VOID DARK", "Dark,Ambient,Pad", DARK, size=0.95, decay=13.0, predelay=120, density=0.6, diffusion=0.85, modulation=0.4, mix=0.45, md_mode=3, md_depth=0.5, st_width=1.4)

# ------------------------------------------------------------------ VOID INFINITE
INF = dict(space=SPACE["INFINITE"], eq_on=1, eq_lowcut=90, md_mode=0, md_rate=0.08, md_depth=0.35)
add("Endless Space", "VOID INFINITE", "Infinite,Ambient,Pad", INF, size=0.85, decay=8.0, predelay=30, density=0.65, diffusion=0.8, modulation=0.2, mix=0.4)
add("Eternal Frequency", "VOID INFINITE", "Infinite,Pad,Lead", INF, size=0.75, decay=12.0, predelay=20, density=0.6, diffusion=0.75, modulation=0.3, mix=0.38, sh_on=1, sh_pitch=12, sh_amount=0.25, sh_mix=0.2)
add("Infinite Horizon", "VOID INFINITE", "Infinite,Ambient", INF, size=1.0, decay=20.0, predelay=50, density=0.7, diffusion=0.9, modulation=0.25, mix=0.45, gravity_on=1, gravity=0.3, st_width=1.3)
add("Frozen Universe", "VOID INFINITE", "Infinite,Experimental,Ambient", INF, size=0.9, decay=15.0, predelay=40, density=0.75, diffusion=0.85, modulation=0.2, mix=0.45, freeze_mode=1, freeze_fade=1.5, freeze_mod=0.5, tx_on=1, tx_mode=2, tx_amount=0.3)
add("Beyond Time", "VOID INFINITE", "Infinite,Ambient", INF, size=0.95, decay=30.0, predelay=90, density=0.6, diffusion=0.85, modulation=0.35, mix=0.42, md_mode=3, md_depth=0.45, damping=0.55)
add("Endless Emotion", "VOID INFINITE", "Infinite,Vocal,Pad", INF, size=0.7, decay=9.0, predelay=60, density=0.55, diffusion=0.7, modulation=0.2, mix=0.35, dk_on=1, dk_amount=0.5, dk_release=500)
add("Eternal Orbit", "VOID INFINITE", "Infinite,Ambient,Experimental", INF, size=0.85, decay=14.0, predelay=35, density=0.65, diffusion=0.8, modulation=0.3, mix=0.42, md_mode=5, md_rate=0.12, md_depth=0.6, st_width=1.5)
add("Infinite Soul", "VOID INFINITE", "Infinite,Pad", INF, size=0.8, decay=10.0, predelay=25, density=0.7, diffusion=0.8, modulation=0.25, mix=0.38, an_on=1, an_mode=1, an_drive=0.2, an_warmth=0.6)

# ------------------------------------------------------------------ VOID SHIMMER
SH = dict(space=SPACE["SHIMMER"], sh_on=1, eq_on=1, eq_lowcut=150, eq_highcut=16000, md_rate=0.15, md_depth=0.3)
add("Lunar Light", "VOID SHIMMER", "Shimmer,Pad,Ambient", SH, size=0.75, decay=6.0, predelay=30, density=0.6, diffusion=0.8, modulation=0.2, mix=0.38, sh_pitch=12, sh_amount=0.35, sh_tone=0.6, sh_mix=0.28)
add("Celestial Bloom", "VOID SHIMMER", "Shimmer,Pad", SH, size=0.85, decay=8.5, predelay=40, density=0.65, diffusion=0.85, modulation=0.25, mix=0.42, attack=0.5, sh_mode=1, sh_pitch=12, sh_amount=0.4, sh_mix=0.3)
add("Angelic Frequency", "VOID SHIMMER", "Shimmer,Vocal,Lead", SH, size=0.7, decay=5.0, predelay=50, density=0.55, diffusion=0.75, modulation=0.15, mix=0.32, sh_mode=6, sh_pitch=12, sh_amount=0.3, sh_tone=0.75, sh_mix=0.25, dk_on=1, dk_amount=0.4)
add("Ethereal Soul", "VOID SHIMMER", "Shimmer,Ambient", SH, size=0.9, decay=10.0, predelay=35, density=0.7, diffusion=0.9, modulation=0.3, mix=0.42, sh_mode=6, sh_pitch=19, sh_amount=0.3, sh_mix=0.22, tx_on=1, tx_mode=6, tx_amount=0.25)
add("Cosmic Harmony", "VOID SHIMMER", "Shimmer,Pad", SH, size=0.8, decay=7.0, predelay=25, density=0.6, diffusion=0.8, modulation=0.2, mix=0.38, sh_mode=4, sh_pitch=12, sh_amount=0.35, sh_mix=0.3)
add("Ascending Light", "VOID SHIMMER", "Shimmer,Lead,Pluck", SH, size=0.65, decay=4.5, predelay=20, density=0.55, diffusion=0.7, modulation=0.15, mix=0.3, sh_mode=1, sh_pitch=12, sh_amount=0.45, sh_feedback=0.35, sh_mix=0.3)
add("Beyond the Stars", "VOID SHIMMER", "Shimmer,Ambient", SH, size=1.0, decay=14.0, predelay=60, density=0.65, diffusion=0.9, modulation=0.3, mix=0.45, sh_mode=3, sh_pitch=12, sh_amount=0.3, sh_mix=0.25, st_width=1.4, gravity_on=1, gravity=0.3)
add("Harmonic Heaven", "VOID SHIMMER", "Shimmer,Pad,Brass", SH, size=0.8, decay=9.0, predelay=30, density=0.65, diffusion=0.85, modulation=0.25, mix=0.4, sh_mode=5, sh_pitch=12, sh_amount=0.35, sh_drift=0.5, sh_mix=0.3)

# ------------------------------------------------------------------ VOID BLACK HOLE
BH = dict(space=SPACE["BLACK HOLE"], gravity_on=1, eq_on=1, eq_lowcut=60, md_mode=1, md_rate=0.1, md_depth=0.4)
add("Event Horizon", "VOID BLACK HOLE", "Black Hole,Ambient", BH, size=0.85, decay=9.0, predelay=40, gravity=0.6, density=0.8, diffusion=0.9, modulation=0.3, mix=0.42)
add("Singular Space", "VOID BLACK HOLE", "Black Hole,Experimental", BH, size=0.7, decay=6.0, predelay=25, gravity=0.45, density=0.75, diffusion=0.85, modulation=0.25, mix=0.38, st_width=0.8)
add("Gravity Collapse", "VOID BLACK HOLE", "Black Hole,Drums,Experimental", BH, size=0.6, decay=4.0, predelay=10, gravity=0.85, density=0.9, diffusion=0.8, modulation=0.2, mix=0.35, dk_on=1, dk_amount=0.6, dk_release=250)
add("Beyond Gravity", "VOID BLACK HOLE", "Black Hole,Ambient,Pad", BH, size=0.95, decay=14.0, predelay=70, gravity=0.7, density=0.75, diffusion=0.9, modulation=0.35, mix=0.45, sh_on=1, sh_pitch=-12, sh_mode=7, sh_amount=0.25, sh_mix=0.2)
add("Cosmic Abyss", "VOID BLACK HOLE", "Black Hole,Dark", BH, size=1.0, decay=18.0, predelay=90, gravity=0.8, density=0.85, diffusion=0.95, modulation=0.3, mix=0.45, damping=0.75, eq_highcut=8000)
add("Dark Singularity", "VOID BLACK HOLE", "Black Hole,Dark,Granular", BH, size=0.8, decay=10.0, predelay=30, gravity=0.65, density=0.8, diffusion=0.85, modulation=0.25, mix=0.42, tx_on=1, tx_mode=5, tx_amount=0.35, tx_grain=300)
add("Infinite Mass", "VOID BLACK HOLE", "Black Hole,Pad", BH, size=0.9, decay=12.0, predelay=50, gravity=1.0, density=0.9, diffusion=0.9, modulation=0.3, mix=0.42)
add("Lost Dimension", "VOID BLACK HOLE", "Black Hole,Experimental", BH, size=0.85, decay=11.0, predelay=45, gravity=0.55, density=0.7, diffusion=0.85, modulation=0.45, mix=0.42, md_mode=4, md_depth=0.5, tx_on=1, tx_mode=1, tx_amount=0.3)

# ------------------------------------------------------------------ VOID CINEMATIC
CIN = dict(space=SPACE["CINEMATIC"], eq_on=1, eq_lowcut=80, room_shape=0, er_level=0.6, md_rate=0.15, md_depth=0.25)
add("Lunar Space", "VOID CINEMATIC", "Cinematic,Ambient,Pad",
    space=SPACE["DARK"], size=0.82, decay=7.8, predelay=24, gravity_on=1, gravity=0.68, density=0.56, diffusion=0.78, modulation=0.24, mix=0.42,
    sh_on=1, sh_pitch=12, sh_amount=0.36, sh_tone=0.68, sh_mix=0.28,
    dk_on=1, dk_amount=0.62, dk_attack=10, dk_release=320,
    eq_on=1, eq_lowcut=120, eq_low=-2, eq_mid=-3.5, eq_high=4, eq_highcut=16000,
    md_on=1, md_mode=0, md_rate=0.18, md_depth=0.48,
    tx_on=1, tx_mode=0, tx_amount=0.32, tx_grain=420, tx_spread=0.76)
add("Cinematic Horizon", "VOID CINEMATIC", "Cinematic,Pad,Brass", CIN, size=0.85, decay=6.0, predelay=40, density=0.6, diffusion=0.75, modulation=0.15, mix=0.38, st_width=1.3)
add("Epic Atmosphere", "VOID CINEMATIC", "Cinematic,Brass,Drums", CIN, size=0.9, decay=7.5, predelay=30, density=0.7, diffusion=0.8, modulation=0.2, mix=0.4, gravity_on=1, gravity=0.3)
add("Beyond the Earth", "VOID CINEMATIC", "Cinematic,Ambient", CIN, size=1.0, decay=12.0, predelay=80, density=0.65, diffusion=0.85, modulation=0.25, mix=0.45, sh_on=1, sh_pitch=12, sh_amount=0.2, sh_mix=0.18, distance=0.6)
add("Celestial Hall", "VOID CINEMATIC", "Cinematic,Vocal", {**CIN, "room_shape": 4}, size=0.8, decay=5.0, predelay=35, density=0.6, diffusion=0.75, modulation=0.15, mix=0.33, dk_on=1, dk_amount=0.35)
add("Infinite Cinema", "VOID CINEMATIC", "Cinematic,Pad", CIN, size=0.95, decay=10.0, predelay=50, density=0.7, diffusion=0.85, modulation=0.25, mix=0.42, md_mode=5, md_depth=0.4)
add("Cosmic Cathedral", "VOID CINEMATIC", "Cinematic,Ambient", {**CIN, "room_shape": 4}, size=1.0, decay=9.0, predelay=60, density=0.75, diffusion=0.8, modulation=0.2, mix=0.42, damping=0.4)
add("Ascension Space", "VOID CINEMATIC", "Cinematic,Lead,Shimmer", CIN, size=0.85, decay=7.0, predelay=30, density=0.6, diffusion=0.8, modulation=0.2, mix=0.38, sh_on=1, sh_mode=1, sh_pitch=12, sh_amount=0.3, sh_mix=0.25, attack=0.35)

# ------------------------------------------------------------------ VOID REVERSE
REV = dict(space=SPACE["REVERSE"], eq_on=1, eq_lowcut=120, rv_sync=1, md_depth=0.2)
add("Reverse Gravity", "VOID REVERSE", "Reverse,Experimental", REV, size=0.7, decay=4.0, predelay=10, density=0.65, diffusion=0.75, modulation=0.15, mix=0.4, rv_div=6, gravity_on=1, gravity=0.4)
add("Time Reversal", "VOID REVERSE", "Reverse,Vocal", REV, size=0.6, decay=3.0, predelay=0, density=0.6, diffusion=0.7, modulation=0.1, mix=0.38, rv_div=9, rv_fadein=0.9)
add("Before the Silence", "VOID REVERSE", "Reverse,Ambient", REV, size=0.85, decay=6.0, predelay=20, density=0.65, diffusion=0.85, modulation=0.2, mix=0.42, rv_div=10, rv_curve=0.7)
add("Backward Universe", "VOID REVERSE", "Reverse,Experimental,Pad", REV, size=0.9, decay=8.0, predelay=30, density=0.7, diffusion=0.85, modulation=0.25, mix=0.45, rv_div=10, rv_feedback=0.3, sh_on=1, sh_pitch=12, sh_amount=0.2, sh_mix=0.15)
add("Reverse Eclipse", "VOID REVERSE", "Reverse,Dark", REV, size=0.75, decay=5.0, predelay=15, density=0.75, diffusion=0.8, modulation=0.15, mix=0.4, rv_div=6, damping=0.7, eq_highcut=8000)
add("Rising Atmosphere", "VOID REVERSE", "Reverse,Ambient,Drums", REV, size=0.8, decay=5.5, predelay=10, density=0.65, diffusion=0.8, modulation=0.2, mix=0.42, rv_div=9, rv_curve=0.85, rv_fadein=1.0)
add("Temporal Shift", "VOID REVERSE", "Reverse,Experimental", REV, size=0.65, decay=3.5, predelay=5, density=0.6, diffusion=0.7, modulation=0.3, mix=0.38, rv_div=3, md_mode=2, md_depth=0.4, md_sync=1, md_div=2)
add("Reversed Emotion", "VOID REVERSE", "Reverse,Vocal,Pad", REV, size=0.8, decay=6.5, predelay=25, density=0.6, diffusion=0.8, modulation=0.2, mix=0.42, rv_div=10, tx_on=1, tx_mode=3, tx_amount=0.25)

# ------------------------------------------------------------------ VOID ANALOG
AN = dict(space=SPACE["ANALOG"], an_on=1, eq_on=1, eq_lowcut=70, md_rate=0.25, md_depth=0.25)
add("Warm Space", "VOID ANALOG", "Analog,Ambient", AN, size=0.55, decay=3.0, predelay=20, density=0.6, diffusion=0.7, modulation=0.15, mix=0.3, an_mode=1, an_drive=0.25, an_warmth=0.65)
add("Analog Soul", "VOID ANALOG", "Analog,Vocal", AN, size=0.5, decay=2.4, predelay=30, density=0.65, diffusion=0.75, modulation=0.2, mix=0.28, an_mode=3, an_drive=0.3, an_warmth=0.55)
add("Vintage Hall", "VOID ANALOG", "Analog,Drums", {**AN, "room_shape": 0}, size=0.7, decay=3.8, predelay=25, density=0.65, diffusion=0.7, modulation=0.15, mix=0.3, an_mode=2, an_drive=0.3, an_warmth=0.6, er_level=0.6)
add("Organic Atmosphere", "VOID ANALOG", "Analog,Pad,Ambient", AN, size=0.75, decay=5.5, predelay=35, density=0.6, diffusion=0.8, modulation=0.25, mix=0.38, an_mode=5, an_drive=0.25, md_mode=3, md_depth=0.35)
add("Tape Dreams", "VOID ANALOG", "Analog,Experimental", AN, size=0.65, decay=4.5, predelay=40, density=0.55, diffusion=0.75, modulation=0.4, mix=0.38, an_mode=2, an_drive=0.45, an_warmth=0.7, md_mode=3, md_depth=0.5)
add("Warm Horizon", "VOID ANALOG", "Analog,Pad", AN, size=0.8, decay=6.0, predelay=30, density=0.65, diffusion=0.8, modulation=0.2, mix=0.38, an_mode=1, an_drive=0.2, an_warmth=0.7, st_width=1.25)
add("Velvet Space", "VOID ANALOG", "Analog,Vocal,Lead", {**AN, "room_shape": 3}, size=0.5, decay=2.8, predelay=15, density=0.7, diffusion=0.8, modulation=0.15, mix=0.3, an_mode=5, an_drive=0.2, an_warmth=0.6)
add("Analog Depth", "VOID ANALOG", "Analog,Dark", AN, size=0.7, decay=5.0, predelay=25, density=0.7, diffusion=0.75, modulation=0.2, mix=0.36, an_mode=4, an_drive=0.35, an_warmth=0.75, damping=0.65)


def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def main():
    levels = {}
    if os.path.exists(LEVELS):
        with open(LEVELS) as f:
            for line in f:
                line = line.strip()
                if not line or line.startswith('#') or '=' not in line:
                    continue
                k, v = line.rsplit('=', 1)
                levels[k.strip()] = float(v)
    names = [p[0] for p in presets]
    assert len(names) == len(set(names)), "nome repetido"
    lines = []
    lines.append("// GERADO por tools/gen_presets.py - nao editar a mao.")
    lines.append("#pragma once")
    lines.append("")
    lines.append("#include <string_view>")
    lines.append("")
    lines.append('#include "Params.h"')
    lines.append("")
    lines.append("namespace vfx {")
    lines.append("")
    lines.append(f"inline constexpr int kNumFamilies = {len(FAMILIES)};")
    lines.append("inline constexpr const char* kFamilyNames[kNumFamilies] = {" + ", ".join(cstr(f) for f in FAMILIES) + "};")
    lines.append("")
    lines.append("struct PresetValue { const char* id; float v; };")
    lines.append("struct FactoryPreset { const char* name; int family; const char* tags; const PresetValue* values; int numValues; };")
    lines.append("")
    final = []
    for name, fam, tags, kv in presets:
        kv = dict(kv)
        # OUTPUT (nivel calibrado): limitado ao alcance do parametro
        if name in levels:
            kv["out_gain"] = round(max(-24.0, min(12.0, kv.get("out_gain", 0.0) + levels[name])), 2)
        final.append((name, fam, tags, kv))
    for i, (name, fam, tags, kv) in enumerate(final):
        vals = ", ".join("{%s, %sf}" % (cstr(k), repr(float(v))) for k, v in kv.items())
        lines.append(f"inline constexpr PresetValue kPV{i}[] = {{{vals}}};")
    lines.append("")
    lines.append(f"inline constexpr int kNumFactoryPresets = {len(presets)};")
    lines.append("inline constexpr FactoryPreset kFactoryPresets[kNumFactoryPresets] = {")
    for i, (name, fam, tags, kv) in enumerate(final):
        lines.append(f"    {{{cstr(name)}, {fam}, {cstr(tags)}, kPV{i}, {len(kv)}}},")
    lines.append("};")
    lines.append("")
    lines.append("inline ParamValues presetValues(int index) {")
    lines.append("    ParamValues pv;")
    lines.append("    if (index < 0 || index >= kNumFactoryPresets) return pv;")
    lines.append("    const auto& fp = kFactoryPresets[index];")
    lines.append("    for (int k = 0; k < fp.numValues; ++k) {")
    lines.append("        const int id = findParam(fp.values[k].id);")
    lines.append("        if (id >= 0) pv[id] = clampToSpec(id, fp.values[k].v);")
    lines.append("    }")
    lines.append("    return pv;")
    lines.append("}")
    lines.append("inline int findPreset(std::string_view name) {")
    lines.append("    for (int i = 0; i < kNumFactoryPresets; ++i)")
    lines.append("        if (name == kFactoryPresets[i].name) return i;")
    lines.append("    return -1;")
    lines.append("}")
    lines.append("")
    lines.append("}  // namespace vfx")
    lines.append("")
    with open(OUT, "w") as f:
        f.write("\n".join(lines))
    # cada id usado existe em Params.h
    params_src = open(os.path.join(ROOT, "include", "void", "Params.h")).read()
    for name, fam, tags, kv in presets:
        for k in kv:
            assert f'"{k}"' in params_src, f"{name}: parametro desconhecido {k}"
    print(f"{len(presets)} presets -> {os.path.relpath(OUT, ROOT)}")


if __name__ == "__main__":
    main()
