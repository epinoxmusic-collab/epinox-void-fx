# EPINOX VOID FX — instruções do repositório
- Efeito de áudio VST3/AU/CLAP (`IS_SYNTH FALSE`, estéreo, sidechain opcional, MIDI só para o FREEZE). Núcleo em `include/void/`: C++20 padrão, sem JUCE, sem alocação, sem trava e sem arquivo na thread de áudio. JUCE só em `plugin/`.
- O som do plugin tem de ser idêntico ao do núcleo (o `VoidPluginCheck` compara amostra a amostra).
- Tabela única de parâmetros: `include/void/Params.h`. IDs estáveis: nunca renomear nem reaproveitar; parâmetro novo vai no fim do grupo e tem padrão neutro.
- Antes de commitar: `cmake -S . -B build-core -DVOID_BUILD_PLUGIN=OFF && cmake --build build-core && ctest --test-dir build-core`.
  Com o plugin: rodar também o `VoidPluginCheck` (Linux: `xvfb-run`) e o `VoidClapCheck`.
- Presets: editar `tools/gen_presets.py` e rodar `python3 tools/gen_presets.py` (não editar `Presets.h` à mão). Nível: `tools/calibrate_levels.cpp` grava `tools/preset_levels.txt` (volume unitário com ruído rosa).
- REGRA PERMANENTE: toda entrega tem build e instalador para Windows e Mac (CI) e o número da versão no CHANGELOG, no commit, no nome dos arquivos e no resumo. Versão em um lugar só: `project(... VERSION x.y.z)` no `CMakeLists.txt`.
- Destaque para a marca EPINOX (logo original, sem redesenhar) na interface e nos instaladores.
- Não implementar botões sem função nem recursos fictícios.
- Windows: a janela é desenhada por software (`cmake/EpinoxSoftwareRenderer.cmake`). Não remover: o Direct2D derruba o Ableton com driver de vídeo antigo.
- Compatibilidade: Ableton Live 10.1+, Windows 10 1607+, macOS 10.13+ (Intel) / 11+ (Apple Silicon).
- VOID FX transforma áudio (reverb atmosférica). Não confundir com o ATMOS (instrumento que gera atmosferas).
- Decisões de produto são do dono (Giliard). Registrar mudanças no `CHANGELOG.md` e dizer sempre o que não foi testado.
