# EPINOX VOID FX — arquitetura (v1.0.0)

Advanced Atmospheric Reverb da EPINOX MUSIC. Slogan: **Beyond the Space**. Efeito de áudio (não é instrumento): VST3, AU e CLAP, Windows e Mac, entrada e saída estéreo (aceita entrada mono), barramento opcional de sidechain e entrada MIDI (só para o FREEZE por nota).
Especificação do dono: `docs/PROJETO-VOID-FX.txt`. Mockup obrigatório: `docs/mockup-void-fx.png`.
Tudo o que está aqui existe no código; o que ficou de fora está listado no fim (seção 23).

## 1. Arquitetura técnica
- **Núcleo** em `include/void/` (namespace `vfx`): C++20 padrão, header-only, sem JUCE, sem alocação, sem trava e sem arquivo na thread de áudio. Todo o som sai daqui.
- **Plugin** em `plugin/` (JUCE 8): parâmetros da DAW criados da tabela do núcleo (`Params.h`), estado, presets, A/B, MIDI, sidechain, latência, interface.
- **Validador** `plugin/PluginCheck.cpp`: host falso que confere o som do plugin = núcleo amostra a amostra, estado, presets, interface sem sobreposição, Windows com janela por software.
- **Testes do núcleo** `tests/CoreTests.cpp` (ctest).
- Taxa de controle: um "passo de controle" a cada 16 amostras do relógio absoluto. Coeficientes, LFOs e suavizações só no passo de controle, então o som é o mesmo com qualquer tamanho de bloco.

## 2. Pastas e arquivos
```
include/void/   Dsp.h (blocos), Params.h (tabela única), Modes.h (perfis dos 7 Space Engines),
                Fdn.h (rede de reverberação), PitchShift.h, Texture.h (grãos), Reverse.h,
                Dynamics.h (ducking, proteção), Eq.h, Color.h (Analog Color), Stereo.h,
                Modulation.h (Space Modulation), Engine.h (liga tudo), Presets.h (gerado)
plugin/         PluginProcessor.*, PluginEditor.*, EpinoxBrand.h, PluginCheck.cpp
tests/          CoreTests.cpp
tools/          gen_presets.py, calibrate_levels.cpp, clap_check.cpp, make_installer_art.py
installer/      windows/EpinoxVoidFx.iss, macos/build-pkg.sh, branding/
cmake/          EpinoxSoftwareRenderer.cmake (Windows: janela por software)
docs/           ARQUITETURA.md, PROJETO-VOID-FX.txt, mockup-void-fx.png
```
A estrutura modular da seção 27 da especificação virou estes arquivos: cada "Engine" é uma struct dentro do arquivo do seu assunto (ex.: `GravityEngine` = função `gravityProfile()` em `Modes.h` + uso no `Fdn`), sem classes vazias.

## 3. Fluxo de processamento (por amostra, com coeficientes no passo de controle)
```
entrada -> INPUT GAIN -> divide DRY / WET
WET: [EQ PRE] -> PRE-DELAY -> EARLY REFLECTIONS ----------------------------+
                         \-> difusão de entrada -> ATTACK/bloom -> FDN ----+--> mistura ER/LATE
           FDN (por linha): leitura modulada -> allpass interno (difusão) -> decaimento em 2 bandas
                            (DAMPING) -> [saturação ANALOG] -> matriz Hadamard -> volta
           injeções na FDN: SHIMMER (pitch na realimentação), FREEZE (ganho 1 + governador de energia)
        -> SHIMMER (camada) -> TEXTURE (grãos da cauda) -> REVERSE (modo REVERSE)
        -> ANALOG COLOR -> STEREO SPACE -> [EQ POST] -> DUCKING -> SPACE MODULATION (nível/pan)
DRY/WET (equal power ou linear, INSERT/SEND, KILL DRY, solos) -> OUTPUT GAIN -> PROTEÇÃO -> medidores
```
Diferenças do roteiro sugerido (seção 28), com motivo:
- Gravity, Density, Diffusion e Damping não são etapas em série: mudam a própria FDN (comprimentos, ganhos, allpass interno, filtros). Assim o Gravity muda o comportamento e não só o volume.
- Freeze e Shimmer atuam **dentro** da realimentação (pedido da seção 28).
- O EQ do wet fica depois do estéreo e antes do ducking, para o ducking reagir ao som que você ouve.

## 4. Reverb Core Engine
- **Early reflections**: linha de taps por canal (até 24 taps), padrão por ROOM SHAPE (Hall, Room, Chamber, Plate, Cathedral, Open Space), escalado por SIZE e DISTANCE; ganho 1/sqrt(n) para o DENSITY não mudar o volume; taps entram e saem com rampa.
- **Difusão de entrada**: 4 allpass em série por canal (6 no BLACK HOLE), coeficiente 0..0,75 pelo DIFFUSION, comprimentos diferentes em L e R (descorrelação).
- **Late reverb**: FDN de 8 (ECO) ou 16 linhas (HIGH/ULTRA) com matriz Hadamard normalizada (preserva energia).
- **Interpolação**: Hermite de 4 pontos nas linhas moduladas (sem cliques).
- **Decaimento**: ganho por linha calculado pelo RT60, g = 10^(−3·d/(RT60·fs)).
- **Damping em 2 bandas**: filtro de 1 polo por linha que dá um RT60 menor nos agudos (razão pelo DAMPING e pelo modo).
- **Proteção**: denormais zerados, NaN/inf zerados, governador de energia nos modos sem perda.
- **Tamanho das linhas**: todas reservadas no prepare para até 192 kHz; SIZE e DENSITY só movem a leitura, com rampa.

## 5. Topologia da FDN
- N = 8 ou 16 linhas.
- Entrada: L e R distribuídos com sinais alternados para as linhas pares e ímpares (vetores ortogonais).
- Saída: L = soma das linhas com padrão de sinais A, R = padrão B (ortogonal), normalizada por 1/sqrt(N).
- Comprimentos: números mutuamente primos entre 0,6× e 1,0× do tamanho base (de 8 ms a 190 ms × SIZE). O GRAVITY concentra os comprimentos perto da média e o ROOM SHAPE muda a distribuição.
- Allpass dentro de cada linha (3 a 17 ms) com coeficiente da difusão de realimentação (modo + DIFFUSION).
- Modulação: cada linha tem fase e velocidade próprias (razões irracionais). O BLACK HOLE soma ruído suave. A profundidade vem do MODULATION, do modo e do GRAVITY.

## 6. Os sete Space Engines (topologias diferentes, não só nomes)
| Modo | Linhas / comprimentos | Difusão | Damping | Modulação | Particularidade |
|---|---|---|---|---|---|
| DARK SPACE | longas, espalhadas | alta | agudos morrem bem mais rápido (corte 1,6 kHz), graves 15% mais longos | lenta | estéreo profundo |
| INFINITE | longas | alta | suave | média | RT60 ×6 e governador de energia: a cauda pode sustentar sem crescer |
| SHIMMER | médias | alta | claro | média | pitch +12 dentro da realimentação mesmo com o painel SHIMMER desligado |
| BLACK HOLE | muito longas, concentradas | extrema (6 + 2 allpass) | médio | complexa (senos + ruído) | ATTACK/bloom e GRAVITY ×2, expansão temporal |
| CINEMATIC | grandes halls | média no começo | claro | baixa | reflexões iniciais fortes e definidas (transiente), estéreo largo |
| REVERSE | médias | média | médio | baixa | cauda tocada ao contrário em segmentos (seção 13) |
| ANALOG | médias, padrão plate/chamber | alta e rápida | quente (corte 4 kHz) | wow/flutter | saturação suave dentro da realimentação |
Os perfis ficam em `Modes.h`. A troca de modo ou de QUALITY muda a topologia: o WET desce em 40 ms, a rede é limpa e o WET volta em 80 ms (sem estalo). Os demais parâmetros deslizam suavemente (comprimentos das linhas com rampa, ganhos por passo de controle).

## 7. Gravity Engine
Botão GRAVITY liga/desliga e knob GRAVITY 0–100%; cada modo tem sua curva de resposta (`Modes.h`). O valor g mexe ao mesmo tempo em:
- **Feedback**: RT60 × (1 + k·g).
- **Distribuição dos delays**: comprimentos vão para perto da média e o tamanho cresce até 25%, ou seja, energia mais concentrada e espaço maior.
- **Difusão e densidade**: sobem.
- **Modulação**: mais profunda.
- **Damping**: cauda mais escura e profunda.
- **Descorrelação estéreo**: maior.
- **Envelope temporal**: bloom; a cauda demora mais para chegar ao máximo.

Com o GRAVITY desligado, g = 0 (a reverb padrão do modo). O feedback continua estável porque o ganho de cada linha é sempre < 1 fora do FREEZE e do INFINITE.

## 8. Freeze Engine
- **Comandos**: botão FREEZE (latch), automação, nota MIDI (MOMENTARY = enquanto a nota está apertada, LATCH = cada nota liga/desliga).
- **Fade**: FREEZE FADE de 10 ms a 10 s, na entrada e na saída do congelamento.
- **INPUT ISOLATION**: o som novo não entra no que está congelado.
- **Ao ligar**: o ganho das linhas vai a 1 e o damping some. Um governador de energia guarda a energia do momento e não deixa passar dela (nem crescer).
- **Modos**:
  - STATIC: modulação mínima.
  - EVOLVING: modulação interna pelo FREEZE MOD.
  - HARMONIC: a cauda congelada fica parada (como STATIC) e ganha uma camada harmônica (+12 e +7) tirada dela; não realimenta o pitch, então não drena nem cresce.
  - GRANULAR: a cauda congelada alimenta o TEXTURE, que também congela.
- **CLEAR TAIL**: zera a cauda em 30 ms (sem clique).

## 9. Shimmer Engine
- **Controles principais**: PITCH (−24 a +24 st, atalhos −24, −12, −7, −5, +5, +7, +12, +19, +24), AMOUNT (envio para o pitch), TONE (corte do caminho), MIX (camada shimmer no wet).
- **Dentro da reverb**: o sinal transposto volta para a FDN (SHIMMER FEEDBACK, limitado a 0,6) e as oitavas se acumulam. Um passa-altas e um passa-baixas no caminho, mais o governador de energia, impedem acúmulo de agudos e de energia.
- **Avançado**: DUAL PITCH (segundo intervalo + BLEND), PITCH GRAIN (20–200 ms), HARMONIC DRIFT, LOW CUT, HIGH CUT, STEREO SPREAD.
- **Modos**: Single (só o PITCH), Ascending, Descending, Dual Octave, Fifth Harmony, Harmonic Cloud, Ethereal, Dark Shimmer. Cada modo define os dois intervalos, o drift e o tom.

## 10. Pitch shifting
Delay modulado com 2 grãos (ECO e HIGH) ou 4 grãos (ULTRA) sobrepostos e janela Hann, que leem o mesmo buffer com velocidade (1 − razão); os grãos se cruzam sem clique. Sem latência. Os testes conferem que mais de 70% da energia sai a menos de 1 semitom do alvo (+12, −12, +7, +19) e que sobra menos de 5% do tom original. Como todo pitch shifter granular sem latência, os grãos criam bandas laterais leves (parte do caráter do shimmer).

## 11. Ducking Engine
- **Fontes**: INTERNAL (a entrada, antes da reverb), EXTERNAL (sidechain da DAW; sem sidechain conectado, usa a entrada) e SYNC (curva no tempo do BPM: 1/16 a 1 compasso, formato pelo CURVE).
- **Detector**: PEAK ou RMS, com filtro passa-altas (DETECTOR FILTER).
- **Controles**: THRESHOLD, RATIO, KNEE, ATTACK (0,1–200 ms), HOLD, RELEASE (10–5000 ms). AMOUNT é a redução máxima (até 40 dB).
- **Onde atua**: só no WET; o DRY passa intacto.
- **Interface**: curva de attack/release e a redução real ao vivo.

## 12. Granular Texture Engine
- **Fonte**: anel de 4 s com a cauda da reverb.
- **Grãos**: até 16 (ECO), 32 (HIGH) ou 64 (ULTRA), pré-alocados.
- **Controles**: AMOUNT, GRAIN (5–1000 ms), SPREAD (tempo e estéreo), DENSITY, PITCH, PITCH RAND, POSITION, POS RAND, REVERSE, FEEDBACK (≤ 0,7, com passa-altas), GRAIN FREEZE e envelope do grão (Hann, Tukey, Triangle, Decay).
- **Modos**: Granular Cloud, Cosmic Dust, Frozen Particles, Reverse Cloud, Harmonic Dust, Dark Matter, Ethereal Space. Cada um com assinatura própria de tamanho, densidade, pitch, reverse e filtro.
- **Origem do código**: adaptado do PARTICLE ENGINE do EPINOX ATMOS. O código do TEXTURE FX e do RISE FX não está nesta conta, então não foi reaproveitado.

## 13. Reverse Engine (modo REVERSE)
- **REAL-TIME REVERSE**: a cauda dos últimos REVERSE TIME é gravada e tocada de trás para frente no segmento seguinte, sem latência e sem "ler o futuro".
- **Segmentos**: em ms ou sincronizados (1/16 a 2 compassos, tercinas e pontuados). Com a DAW tocando, os limites seguem a posição do transporte, e mudanças de BPM valem a partir do próximo segmento.
- **Controles**: FADE IN, FADE OUT, ENVELOPE CURVE, AMOUNT (força do envelope crescente), FEEDBACK (o reverso volta para o buffer) e MIX (reverso × cauda normal). Os segmentos se cruzam em 5 ms.
- **LOOKAHEAD REVERSE**: atrasa o som direto pelo REVERSE TIME (em ms) e declara essa latência ao host, para o crescimento do reverso chegar junto com a nota.

## 14. Controle de feedback
- **Ganho das linhas**: < 1 calculado pelo RT60 (no máximo 120 s, ou ×6 no INFINITE).
- **Matriz**: Hadamard ortonormal, que não cria energia.
- **Shimmer**: limitado a 0,6, com filtros no caminho; a parte que volta para a rede é reajustada ao nível do que saiu (médias de 200 ms, ganho 0,5–2).
- **Texture**: feedback ≤ 0,7.
- **Governador de energia**: no FREEZE, no INFINITE e com SHIMMER FEEDBACK. Mede a energia da rede a cada passo de controle e reduz o ganho se ela passar da referência.
- **Saturação**: soft no ANALOG.
- **Saída**: proteção em −0,3 dBFS.
- **Testes**: 3 minutos de ruído com o máximo de tudo.

## 15. Latência
- **0 amostras** em todos os modos, exceto o LOOKAHEAD REVERSE.
- **LOOKAHEAD REVERSE**: latência = REVERSE TIME. O som direto é atrasado junto, e o plugin informa a latência à DAW.
- **Duração da cauda**: informada ao host (DECAY × 1,5 + PRE-DELAY; no FREEZE/INFINITE, "infinita").

## 16. Visualizador central (VOID SPACE)
- **Desenho**: buraco negro vetorial (disco de acreção com ~900 partículas em duas metades, órbitas pontilhadas inclinadas, braço de nebulosa, anel de fótons com lente, horizonte de eventos, reflexo com anéis e ponto de luz). Desenhado direto na janela (sem imagem intermediária), o que funciona com o renderizador por software do Windows.
- **Atualização**: timer da interface (30 Hz). Lê só valores atômicos gravados pelo áudio (nível do WET, redução do ducking, estado do freeze, nível do shimmer, textura ligada, valor do LFO). Com o painel avançado aberto, o visualizador para (economiza CPU).
- **Reação**:
  - nível do WET: brilho de tudo;
  - GRAVITY: velocidade da órbita e partículas espiralando para dentro;
  - FREEZE: órbitas quase param, cor gelo e a palavra FROZEN;
  - SHIMMER: faíscas subindo;
  - TEXTURE: partículas maiores e mais densas;
  - DUCKING: o brilho cai enquanto reduz;
  - MODULATION (LFO): o anel e o centro oscilam.
- **Ícone de expandir** (canto superior direito): abre os ajustes avançados.

## 17. Parâmetros
Lista completa e única em `include/void/Params.h` (IDs estáveis; a DAW mostra nome e unidade). Principais faixas:
- **Reverb**: SIZE 0–100%, DECAY 0,1–120 s, PRE-DELAY 0–500 ms (ou sincronizado: 1/64 a 1/2, tercinas, pontuados), GRAVITY, DENSITY, DIFFUSION, MODULATION, MIX 0–100%.
- **Shimmer**: PITCH −24 a +24 st.
- **Ducking**: ATTACK 0,1–200 ms, RELEASE 10–5000 ms.
- **EQ**: LOW CUT 20–2000 Hz, LOW/MID/HIGH ±18 dB, HIGH CUT 1–20 kHz.
- **Modulação**: RATE 0,01–20 Hz.
- **Texture**: GRAIN 5–1000 ms.
- **Estéreo**: WIDTH 0–200%.
- **Ganhos**: INPUT ±24 dB, OUTPUT −24 a +12 dB.

## 18. CPU
- Coeficientes só no passo de controle, Hadamard rápida (N·log N), EQ/ANALOG/REVERSE/SHIMMER desligados não processam (entram e saem com rampa), grãos limitados pela qualidade. O TEXTURE desligado só grava o buffer (para entrar sem buraco).
- Medido nos testes (CPU de cada modo em ULTRA com tudo ligado). A interface mostra a CPU no rodapé.
- A qualidade nunca muda sozinha durante a reprodução.

## 19. Dependências
- **Bibliotecas**: JUCE 8.0.12 e clap-juce-extensions (MIT), com versão fixa, baixados pelo CMake.
- **Compilação**: CMake 3.22+, C++20.
- **Instaladores**: Inno Setup 6 (Windows), pkgbuild/productbuild (Mac).
- **Serviços**: nenhum serviço externo.

## 20. Plano incremental
- As 10 fases da especificação entram na **v1.0.0**. O núcleo é validado antes da interface, e a interface antes dos presets.
- O registro fica no `CHANGELOG.md`.

## 21. Compilação
```
cmake -S . -B build && cmake --build build --config Release --target EpinoxVoidFx_VST3 VoidPluginCheck
cmake -S . -B build-core -DVOID_BUILD_PLUGIN=OFF && cmake --build build-core && ctest --test-dir build-core
```
O CI (GitHub Actions) gera:
- `EPINOX-VOID-FX-v<versão>-Windows-Setup.exe` (VST3 + CLAP);
- `EPINOX-VOID-FX-v<versão>-Mac.pkg` (VST3 + AU + CLAP, universal).

## 22. Testes
- **Reverb**: resposta ao impulso, RT60 medido × DECAY (vários modos e taxas), densidade de ecos, difusão, espectro da cauda por modo, modos diferentes entre si, Gravity diferente de Decay.
- **Freeze**: 60 s estável, sem crescer, isolamento da entrada, fade, CLEAR TAIL.
- **Shimmer**: precisão do pitch, feedback estável.
- **Ducking**: interno, externo e sync; só no wet.
- **EQ**: curva desenhada = resposta medida.
- **Texture e Reverse**: grãos, limites e determinismo; envelope crescente, sync e lookahead.
- **Mix e estéreo**: mix 0% = entrada bit a bit, SEND = só wet, mono, largura.
- **Estabilidade e robustez**: 3 minutos de ruído, silêncio longo (denormais), NaN na entrada, taxas de 44,1 a 192 kHz, qualquer tamanho de bloco.
- **Presets e CPU**: todos os presets, CPU.
- **Plugin**: som = núcleo, estado, presets, A/B, latência, sidechain, MIDI, interface.

## 23. Critérios de aceitação e o que ficou de fora
Os critérios da seção 33 da especificação são conferidos pelos testes acima. Ficou de fora, por decisão técnica (registrada no CHANGELOG):
- forma "Custom" do LFO;
- binaural/multicanal (a especificação pede para não anunciar);
- validação musical por audição, testes nas DAWs e no Mac real (só o Giliard pode fazer).
