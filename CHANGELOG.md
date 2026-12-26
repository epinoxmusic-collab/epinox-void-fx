# CHANGELOG — EPINOX VOID FX

## 1.0.0 — primeira versão (as 10 fases da especificação)

### Som (núcleo `include/void/`, sem JUCE)
- **Reverb Core**: pre-delay (ms ou sincronizado), reflexões iniciais (6 formatos de sala), difusão de entrada, bloom (ATTACK), FDN de 8 linhas (ECO) ou 16 (HIGH/ULTRA) com matriz Hadamard, allpass dentro das linhas, decaimento em 2 bandas pelo RT60, modulação por linha, DISTANCE, EARLY/LATE.
- **7 Space Engines** com topologias diferentes: DARK SPACE, INFINITE (RT60 ×6 + governador de energia), SHIMMER (oitava interna), BLACK HOLE (difusão extrema, modulação com ruído), CINEMATIC, REVERSE, ANALOG (saturação no laço). Troca de modo sem estalo.
- **GRAVITY**: mexe ao mesmo tempo em feedback, concentração e tamanho das linhas, difusão, densidade, modulação, damping, descorrelação e bloom (curva própria por modo).
- **FREEZE**: STATIC, EVOLVING, HARMONIC (camada +12/+7 sobre a cauda parada), GRANULAR (congela a textura); fade, INPUT ISOLATION, nota MIDI (MOMENTARY/LATCH), CLEAR TAIL em 30 ms.
- **SHIMMER**: −24 a +24 st, AMOUNT, TONE, MIX, 8 modos, segundo intervalo + BLEND, FEEDBACK (≤ 0,6), GRAIN, DRIFT, LOW/HIGH CUT, SPREAD.
- **DUCKING** só no wet: INTERNAL, EXTERNAL (sidechain), SYNC (BPM); PEAK/RMS, filtro do detector, THRESHOLD, RATIO, KNEE, ATTACK, HOLD, RELEASE, AMOUNT até 40 dB.
- **EQUALIZER** do wet: LOW CUT e HIGH CUT (12 ou 24 dB/oct), LOW, MID (com Q), HIGH, PRE ou POST. A curva da interface é a resposta real.
- **SPACE MODULATION**: Slow Orbit, Deep Motion, Pulsating Space, Drift, Chaos, Stereo Orbit; 6 formas, RATE livre ou sincronizado, destino AUTO ou um dos 8 alvos.
- **TEXTURE** granular da cauda: 7 modos, até 16/32/64 grãos, GRAIN, SPREAD, DENSITY, PITCH, aleatoriedades, POSITION, REVERSE, FEEDBACK, GRAIN FREEZE, 4 envelopes.
- **REVERSE** (modo REVERSE): segmentos em ms ou sincronizados ao transporte, FADE IN/OUT, CURVE, AMOUNT, FEEDBACK, MIX e LOOKAHEAD REVERSE (latência declarada ao host).
- **ANALOG COLOR**: Clean, Warm, Tape, Tube, Dark Analog, Soft Saturation, com oversampling 2x (HIGH/ULTRA), DRIVE, WARMTH, TONE, MIX e compensação.
- **STEREO SPACE**: WIDTH 0–200%, SPREAD, MID/SIDE, ROTATION, CROSSFEED, BALANCE, LOW WIDTH.
- **Mix e I/O**: INSERT/SEND, Equal Power/Linear, KILL DRY, WET SOLO, DRY SOLO, INPUT, OUTPUT, proteção −0,3 dBFS, SOFT CLIP, LIMITER, TAIL BYPASS.

### Plugin e interface
- Efeito estéreo (aceita mono), sidechain opcional, MIDI para o FREEZE; VST3, AU e CLAP.
- Interface fiel ao mockup: cabeçalho ATMOSPHERIC REVERB ENGINE / logo EPINOX original + VOID FX / BEYOND THE SPACE; SPACE ENGINE, DECAY & SIZE, visualizador do buraco negro, botões rápidos, knobs, SHIMMER, DUCKING com curva, EQUALIZER interativo, MODULATION, TEXTURE, OUTPUT com medidor, A/B, barra de presets.
- Painel avançado (ícone do visualizador ou seta do SPACE ENGINE) com todos os parâmetros em 11 abas.
- A/B com troca suave (~300 ms) e cópia; tamanho da janela 60–100% lembrado.
- Presets: 57 de fábrica (Epinox Default + 7 famílias × 8, com o Lunar Space do mockup), favoritos, busca, SAVE / SAVE AS, DUPLICATE, RENAME, DELETE, RESET, IMPORT, EXPORT (`.epxvoid`).
- Níveis dos presets calibrados para volume unitário (ruído rosa −18 dBFS).
- Instaladores com a marca EPINOX: `EPINOX-VOID-FX-v1.0.0-Windows-Setup.exe` e `EPINOX-VOID-FX-v1.0.0-Mac.pkg`.

### Testes feitos (Linux)
- Núcleo: 8022 verificações (RT60 × DECAY, modos diferentes, GRAVITY ≠ DECAY, FREEZE 60 s estável nos 4 modos, CLEAR TAIL, pitch, ducking nas 3 fontes, EQ medido = curva, texture, reverse, cor, estéreo, modulação, blocos de qualquer tamanho, 44,1–192 kHz, NaN, 3 min de estresse, 57 presets, CPU ≈ 6,5% de um núcleo em ULTRA com tudo ligado).
- Plugin: 95 verificações (som = núcleo amostra a amostra nos 57 presets, estado, A/B, presets do usuário, latência, cauda, MIDI, TAIL BYPASS, sidechain, mono, interface sem sobreposição, todos os parâmetros com controle).
- CLAP: verificador próprio (0 falhas). pluginval nível 5 no VST3 (Linux): SUCCESS.

### Não testado
- Audição musical dos presets e do som em geral (só o Giliard pode julgar).
- Ableton Live e outras DAWs de verdade, no Windows e no Mac.
- Mac real (o CI compila, valida e roda auval, mas não abre numa DAW).
- Sidechain e nota MIDI do FREEZE dentro de uma DAW de verdade.

### Ficou de fora (decisão técnica)
- Forma "Custom" do LFO (precisaria de um editor de curva; não entra botão sem função).
- Binaural/multicanal (a especificação pede para não anunciar).
