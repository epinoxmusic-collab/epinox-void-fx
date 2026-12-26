# EPINOX VOID FX — Atmospheric Reverb Engine

**Beyond the Space.** Efeito de reverberação atmosférica da **EPINOX MUSIC**: sete Space Engines, Gravity, Freeze,
Shimmer, Ducking, EQ do wet, modulação espacial, texturas granulares, reverse, cor analógica e controle estéreo.

- Formatos: VST3 e CLAP (Windows); VST3, Audio Unit e CLAP (Mac, universal Intel + Apple Silicon).
- Efeito estéreo (aceita mono), sidechain opcional para o DUCKING EXTERNAL, nota MIDI congela (FREEZE).
- Compatibilidade: Ableton Live 10.1+, Windows 10 1607+, macOS 10.13+ (Intel) / 11+ (Apple Silicon).

## Instalar
Baixe o instalador da versão em **Actions** (ou em **Releases**, quando houver tag):
- Windows: `EPINOX-VOID-FX-v<versão>-Windows-Setup.exe`
- Mac: `EPINOX-VOID-FX-v<versão>-Mac.pkg`

No Ableton: Preferências > Plug-ins > Rescan. O plugin aparece em VST3 > EPINOX MUSIC (efeito de áudio).

## Tela
- **SPACE ENGINE**: DARK SPACE, INFINITE, SHIMMER, BLACK HOLE, CINEMATIC, REVERSE, ANALOG (cada um é uma topologia diferente). A seta abre os ajustes do espaço.
- **DECAY & SIZE**: SIZE, DECAY, PRE-DELAY.
- **VOID SPACE**: o buraco negro reage à cauda. O ícone no canto abre os **ajustes avançados** (SPACE, FREEZE, SHIMMER, DUCKING, EQ, MODULATION, TEXTURE, REVERSE, ANALOG, STEREO, I/O).
- **Botões rápidos**: GRAVITY, FREEZE, DUCKING, SHIMMER, TEXTURE.
- **Knobs**: GRAVITY, DENSITY, DIFFUSION, MODULATION, MIX.
- **SHIMMER**, **DUCKING** (com a curva), **EQUALIZER** (gráfico interativo: arraste os pontos), **MODULATION**, **TEXTURE**, **OUTPUT**.
- **Rodapé**: A/B (troca suave e cópia), presets (famílias, favoritos, busca, salvar, duplicar, renomear, apagar, importar, exportar), CLEAR TAIL, tamanho da janela.

## Compilar
```
cmake -S . -B build-core -DVOID_BUILD_PLUGIN=OFF && cmake --build build-core && ctest --test-dir build-core
cmake -S . -B build && cmake --build build --config Release --target EpinoxVoidFx_VST3 EpinoxVoidFx_CLAP VoidPluginCheck
```
Presets: edite `tools/gen_presets.py` e rode `python3 tools/gen_presets.py`. Níveis: `tools/calibrate_levels.cpp`.
Arquitetura: `docs/ARQUITETURA.md`. Especificação: `docs/PROJETO-VOID-FX.txt`. Mockup: `docs/mockup-void-fx.png`.
