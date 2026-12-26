// EPINOX VOID FX - validacao automatica do plugin (nao faz parte do plugin). Roda o processador de verdade com um host falso:
// som identico ao nucleo testado, parametros, estado, presets de fabrica e do usuario, A/B, latencia, cauda, mono,
// sidechain, MIDI do FREEZE, TAIL BYPASS e a interface (controles dentro da janela e sem sobreposicao, painel avancado).
// Uso: VoidPluginCheck                              -> verificacoes (codigo != 0 se algo falhar)
//      VoidPluginCheck --snapshot <pasta> [escala]  -> grava PNGs da interface
#include <juce_audio_utils/juce_audio_utils.h>

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic ignored "-Wfloat-equal"
#endif

#include <cstdio>
#include <random>
#include <set>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

#include "PluginEditor.h"
#include "PluginProcessor.h"

using namespace vfx;

static int g_checks = 0, g_fail = 0;
#define EXPECT(cond, ...)                                                                                     \
    do {                                                                                                      \
        ++g_checks;                                                                                           \
        if (!(cond)) {                                                                                        \
            ++g_fail;                                                                                         \
            std::printf("FALHOU linha %d: %s  %s\n", __LINE__, #cond, juce::String(__VA_ARGS__).toRawUTF8()); \
        }                                                                                                     \
    } while (0)

struct FakeHost final : juce::AudioPlayHead {
    double bpm = 120.0, ppq = 0.0;
    bool playing = false;
    juce::Optional<PositionInfo> getPosition() const override {
        PositionInfo p;
        p.setBpm(bpm);
        p.setPpqPosition(ppq);
        p.setIsPlaying(playing);
        p.setTimeSignature(TimeSignature{4, 4});
        return p;
    }
};

static void finishAB(VoidProcessor& p) { for (int i = 0; i < 20 && p.abTransitionStep(); ++i) {} }

static void pump(int ms) {
    struct Stopper final : juce::Timer {
        void timerCallback() override {
            stopTimer();
            juce::MessageManager::getInstance()->stopDispatchLoop();
        }
    } stopper;
    stopper.startTimer(ms);
    juce::MessageManager::getInstance()->runDispatchLoop();
}

static std::vector<float> noise(size_t n, uint32_t seed, float amp = 0.25f) {
    std::mt19937 g(seed);
    std::uniform_real_distribution<float> d(-amp, amp);
    std::vector<float> v(n);
    for (auto& x : v) x = d(g);
    return v;
}

struct Rendered { std::vector<float> l, r; };

// passa o sinal (ruido no primeiro segundo, depois silencio) pelo processador
static Rendered renderProc(VoidProcessor& p, double sr, int block, double sec, int inCh = 2, int outCh = 2, bool prepare = true,
                           const std::vector<std::pair<double, int>>* notes = nullptr, bool bypassed = false, double burstSec = 1.0,
                           const std::vector<float>* side = nullptr) {
    if (prepare) {
        p.setPlayConfigDetails(inCh, outCh, sr, block);
        p.prepareToPlay(sr, block);
    }
    const long total = long(sec * sr);
    const auto inL = noise(size_t(total), 11), inR = noise(size_t(total), 12);
    Rendered o;
    o.l.resize(size_t(total));
    o.r.resize(size_t(total));
    const int chans = std::max(inCh + (side ? 2 : 0), outCh);
    juce::AudioBuffer<float> buf(chans, block);
    long done = 0;
    while (done < total) {
        const int n = int(std::min<long>(block, total - done));
        juce::AudioBuffer<float> view(buf.getArrayOfWritePointers(), chans, n);
        view.clear();
        for (int i = 0; i < n; ++i) {
            const bool on = double(done + i) < burstSec * sr;
            view.setSample(0, i, on ? inL[size_t(done + i)] : 0.0f);
            if (inCh > 1) view.setSample(1, i, on ? inR[size_t(done + i)] : 0.0f);
            if (side) {
                view.setSample(inCh, i, (*side)[size_t(done + i)]);
                view.setSample(inCh + 1, i, (*side)[size_t(done + i)]);
            }
        }
        juce::MidiBuffer mb;
        if (notes)
            for (auto& [t, note] : *notes) {
                const long at = long(t * sr);
                if (at >= done && at < done + n) mb.addEvent(note > 0 ? juce::MidiMessage::noteOn(1, note, juce::uint8(100)) : juce::MidiMessage::noteOff(1, -note), int(at - done));
            }
        if (bypassed) p.processBlockBypassed(view, mb);
        else p.processBlock(view, mb);
        for (int i = 0; i < n; ++i) {
            o.l[size_t(done + i)] = view.getSample(0, i);
            o.r[size_t(done + i)] = view.getSample(outCh > 1 ? 1 : 0, i);
        }
        done += n;
    }
    return o;
}

static Rendered renderCore(const ParamValues& pv, double sr, int block, double sec) {
    auto e = std::make_unique<Engine>();
    e->prepare(sr, block);
    e->params = pv;
    const long total = long(sec * sr);
    const auto inL = noise(size_t(total), 11), inR = noise(size_t(total), 12);
    Rendered o;
    o.l.resize(size_t(total));
    o.r.resize(size_t(total));
    for (long i = 0; i < total; ++i) {
        const bool on = double(i) < sr;
        o.l[size_t(i)] = on ? inL[size_t(i)] : 0.0f;
        o.r[size_t(i)] = on ? inR[size_t(i)] : 0.0f;
    }
    Transport tr;
    tr.bpm = 120.0;
    long done = 0;
    while (done < total) {
        const int n = int(std::min<long>(block, total - done));
        e->process(o.l.data() + done, o.r.data() + done, n, nullptr, 0, tr);
        done += n;
    }
    return o;
}

static ParamValues procValues(VoidProcessor& p) { return p.currentValues(); }

static double rmsOf(const std::vector<float>& v, size_t a, size_t b) {
    double acc = 0;
    for (size_t i = a; i < b && i < v.size(); ++i) acc += double(v[i]) * v[i];
    return std::sqrt(acc / double(std::max<size_t>(1, b - a)));
}
static double maxDiff(const Rendered& a, const Rendered& b) {
    double d = 0;
    for (size_t i = 0; i < std::min(a.l.size(), b.l.size()); ++i) d = std::max(d, double(std::max(std::abs(a.l[i] - b.l[i]), std::abs(a.r[i] - b.r[i]))));
    return d;
}

// controles visiveis do editor (filhos diretos da raiz, menos o painel avancado)
static juce::Array<juce::Component*> mainControls(VoidEditor& ed) {
    juce::Array<juce::Component*> out;
    auto& root = ed.rootComponent();
    for (auto* c : root.getChildren())
        if (c->isVisible() && dynamic_cast<vui::Advanced*>(c) == nullptr) out.add(c);
    return out;
}
static int countProblems(const juce::Array<juce::Component*>& ctrls, juce::Rectangle<int> area, juce::Component& space, const juce::String& where) {
    int bad = 0;
    for (auto* c : ctrls) {
        const auto b = space.getLocalArea(c->getParentComponent(), c->getBounds());
        if (!area.contains(b)) { ++bad; std::printf("   fora (%s): %s %s\n", where.toRawUTF8(), typeid(*c).name(), b.toString().toRawUTF8()); }
    }
    for (int i = 0; i < ctrls.size(); ++i)
        for (int j = i + 1; j < ctrls.size(); ++j) {
            const auto a = space.getLocalArea(ctrls[i]->getParentComponent(), ctrls[i]->getBounds());
            const auto b = space.getLocalArea(ctrls[j]->getParentComponent(), ctrls[j]->getBounds());
            if (!a.getIntersection(b).isEmpty()) {
                ++bad;
                std::printf("   sobreposto (%s): %s %s x %s %s\n", where.toRawUTF8(), typeid(*ctrls[i]).name(), a.toString().toRawUTF8(), typeid(*ctrls[j]).name(),
                            b.toString().toRawUTF8());
            }
        }
    return bad;
}

static void writePng(VoidEditor& ed, const juce::File& dir, const juce::String& nm, float scale) {
    const auto img = ed.createComponentSnapshot(ed.getLocalBounds(), true, scale);
    juce::PNGImageFormat png;
    auto f = dir.getChildFile(juce::String("EPINOX-VOID-FX-v") + JucePlugin_VersionString + "-" + nm + ".png");
    f.deleteFile();
    juce::FileOutputStream os(f);
    png.writeImageToStream(img, os);
    std::printf("imagem: %s\n", f.getFullPathName().toRawUTF8());
}

static int snapshots(const juce::File& dir, float scale) {
    dir.createDirectory();
    VoidProcessor p;
    p.loadFactoryPreset(findPreset("Lunar Space"));
    renderProc(p, 48000.0, 512, 1.5, 2, 2, true, nullptr, false, 1.5);
    std::unique_ptr<juce::AudioProcessorEditor> edp(p.createEditor());
    auto* ed = dynamic_cast<VoidEditor*>(edp.get());
    edp->setSize(vui::kBaseW, vui::kBaseH);
    for (int i = 0; i < 90; ++i) { renderProc(p, 48000.0, 512, 0.033, 2, 2, false, nullptr, false, 1.0); ed->tickForTest(1.0 / 30.0); }
    writePng(*ed, dir, "main", scale);
    static const char* tabs[11] = {"space", "freeze", "shimmer", "ducking", "eq", "modulation", "texture", "reverse", "analog", "stereo", "io"};
    for (int t = 0; t < 11; ++t) {
        ed->openAdvanced(t);
        ed->tickForTest(1.0 / 30.0);
        writePng(*ed, dir, juce::String("adv-") + tabs[t], scale);
    }
    ed->closeAdvanced();
    // outros modos: o visualizador muda com o SPACE ENGINE e o FREEZE
    for (const char* nm : {"Event Horizon", "Frozen Universe", "Warm Space"}) {
        p.loadFactoryPreset(findPreset(nm));
        if (juce::String(nm) == "Frozen Universe") p.setParamPlain(P::freeze, 1.0f);
        renderProc(p, 48000.0, 512, 1.0, 2, 2, false, nullptr, false, 1.0);
        for (int i = 0; i < 30; ++i) { renderProc(p, 48000.0, 512, 0.033, 2, 2, false, nullptr, false, 1.0); ed->tickForTest(1.0 / 30.0); }
        writePng(*ed, dir, juce::String(nm).replaceCharacter(' ', '-').toLowerCase(), scale);
    }
    return 0;
}

#if JUCE_WINDOWS
static LONG WINAPI reportCrash(EXCEPTION_POINTERS* e) {
    std::printf("CRASH: excecao 0x%08lX no endereco %p\n", (unsigned long) e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress);
    std::fflush(stdout);
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
#if JUCE_WINDOWS
    SetUnhandledExceptionFilter(reportCrash);
#endif
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc >= 3 && juce::String(argv[1]) == "--snapshot")
        return snapshots(juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]), argc >= 4 ? juce::jlimit(1.0f, 3.0f, float(std::atof(argv[3]))) : 1.0f);

    // ---------------- 1. tipo de plugin
    {
        std::printf("[secao 1] tipo de plugin\n");
        VoidProcessor p;
        EXPECT(JucePlugin_IsSynth == 0, "precisa ser efeito");
        EXPECT(p.acceptsMidi() && !p.producesMidi() && !p.isMidiEffect(), "MIDI in (FREEZE), sem MIDI out");
        EXPECT(p.getMainBusNumInputChannels() == 2 && p.getMainBusNumOutputChannels() == 2, "entrada e saida estereo");
        EXPECT(p.getBusCount(true) == 2 && !p.getBus(true, 1)->isEnabled(), "sidechain opcional (desligado por padrao)");
        EXPECT(p.getLatencySamples() == 0, "latencia 0 no padrao");
        EXPECT(p.getName() == "EPINOX VOID FX", "nome");
        EXPECT(p.getNumPrograms() == kNumFactoryPresets, "programas = presets de fabrica");
        EXPECT(juce::String(JucePlugin_VersionString) == "1.0.0", juce::String("versao ") + JucePlugin_VersionString);
        EXPECT(p.getPresetName() == "Epinox Default", "abre no Epinox Default");
        juce::AudioProcessor::BusesLayout mono;
        mono.inputBuses.add(juce::AudioChannelSet::mono());
        mono.inputBuses.add(juce::AudioChannelSet::disabled());
        mono.outputBuses.add(juce::AudioChannelSet::stereo());
        EXPECT(p.checkBusesLayoutSupported(mono), "mono -> estereo");
        mono.outputBuses.getReference(0) = juce::AudioChannelSet::mono();
        EXPECT(p.checkBusesLayoutSupported(mono), "mono -> mono");
        juce::AudioProcessor::BusesLayout bad;
        bad.inputBuses.add(juce::AudioChannelSet::create5point1());
        bad.inputBuses.add(juce::AudioChannelSet::disabled());
        bad.outputBuses.add(juce::AudioChannelSet::create5point1());
        EXPECT(!p.checkBusesLayoutSupported(bad), "5.1 recusado (nao e multicanal)");
    }
    // ---------------- 2. parametros iguais a tabela do nucleo
    {
        std::printf("[secao 2] parametros\n");
        VoidProcessor p;
        EXPECT(p.getParameters().size() == kNumParams, juce::String(p.getParameters().size()) + " parametros");
        p.resetToDefault();
        int bad = 0;
        ParamValues def;
        const ParamValues first = presetValues(0);
        for (int i = 0; i < kNumParams; ++i) {
            auto* prm = p.param(i);
            if (prm == nullptr || prm->getParameterID() != juce::String(paramId(i).s)) { ++bad; continue; }
            if (std::abs(procValues(p)[i] - first[i]) > 1e-4f * std::max(1.0f, std::abs(first[i]))) { ++bad; std::printf("   %s %g x %g\n", paramId(i).s, double(procValues(p)[i]), double(first[i])); }
        }
        EXPECT(bad == 0, juce::String(bad) + " parametros diferentes do Epinox Default");
        EXPECT(p.param(P::decay)->getCurrentValueAsText() == "2.50 s", "texto do DECAY: " + p.param(P::decay)->getCurrentValueAsText());
        EXPECT(p.param(P::mix)->getCurrentValueAsText() == "25%", "texto do MIX: " + p.param(P::mix)->getCurrentValueAsText());
    }
    // ---------------- 3. som do plugin = nucleo, amostra a amostra
    {
        std::printf("[secao 3] som do plugin identico ao nucleo\n");
        int bad = 0;
        for (int i = 0; i < kNumFactoryPresets; ++i) {
            VoidProcessor p;
            p.loadFactoryPreset(i);
            auto a = renderProc(p, 48000.0, 512, 2.0);
            auto b = renderCore(procValues(p), 48000.0, 512, 2.0);
            const double d = maxDiff(a, b);
            if (d > 1e-6) { ++bad; std::printf("   preset %s difere (%g)\n", kFactoryPresets[i].name, d); }
        }
        EXPECT(bad == 0, juce::String(bad) + " presets com som diferente do nucleo");
        for (double sr : {44100.0, 96000.0})
            for (int block : {64, 1024}) {
                VoidProcessor p;
                p.loadFactoryPreset(findPreset("Lunar Space"));
                auto a = renderProc(p, sr, block, 2.0);
                auto b = renderCore(procValues(p), sr, 512, 2.0);
                EXPECT(maxDiff(a, b) <= 1e-6, "taxa " + juce::String(sr) + " bloco " + juce::String(block) + ": " + juce::String(maxDiff(a, b)));
            }
    }
    // ---------------- 4. estado salvo e restaurado (projeto), A/B
    {
        std::printf("[secao 4] estado e A/B\n");
        VoidProcessor p;
        p.loadFactoryPreset(findPreset("Event Horizon"));
        p.setParamPlain(P::decay, 13.3f);
        p.setParamPlain(P::eqMid, -4.5f);
        p.setParamPlain(P::freezeMode, 2.0f);
        p.switchAB(1);
        finishAB(p);
        p.setParamPlain(P::mix, 0.77f);
        juce::MemoryBlock mb;
        p.getStateInformation(mb);
        VoidProcessor q;
        q.setStateInformation(mb.getData(), int(mb.getSize()));
        int bad = 0;
        for (int i = 0; i < kNumParams; ++i) if (std::abs(procValues(p)[i] - procValues(q)[i]) > 1e-5f) ++bad;
        EXPECT(bad == 0, juce::String(bad) + " parametros diferentes depois de restaurar");
        EXPECT(q.abSlot() == 1, "slot ativo restaurado");
        q.switchAB(0);
        finishAB(q);
        EXPECT(std::abs(procValues(q)[P::decay] - 13.3f) < 1e-3f && std::abs(procValues(q)[P::eqMid] + 4.5f) < 1e-3f, "slot A guardado no projeto");
        EXPECT(std::abs(procValues(q)[P::mix] - 0.77f) > 0.01f, "A e B independentes");
        q.copyAB(0, 1);
        q.switchAB(1);
        finishAB(q);
        EXPECT(std::abs(procValues(q)[P::decay] - 13.3f) < 1e-3f, "copiar A para B");
        // transicao suave: no meio o valor esta entre os dois
        VoidProcessor t;
        t.setParamPlain(P::mix, 0.2f);
        t.switchAB(1);
        finishAB(t);
        t.setParamPlain(P::mix, 0.8f);
        t.switchAB(0);
        for (int i = 0; i < 4; ++i) t.abTransitionStep();
        const float mid = procValues(t)[P::mix];
        EXPECT(mid > 0.25f && mid < 0.75f, "A/B com transicao suave (" + juce::String(mid) + ")");
        finishAB(t);
        EXPECT(std::abs(procValues(t)[P::mix] - 0.2f) < 1e-4f, "A/B termina no valor do slot");
    }
    // ---------------- 5. presets do usuario
    {
        std::printf("[secao 5] presets\n");
        VoidProcessor p;
        int bad = 0;
        for (int i = 0; i < kNumFactoryPresets; ++i) {
            p.loadFactoryPreset(i);
            const auto pv = presetValues(i);
            for (int k = 0; k < kNumParams; ++k) if (std::abs(procValues(p)[k] - pv[k]) > 1e-4f * std::max(1.0f, std::abs(pv[k]))) { ++bad; break; }
            if (p.getPresetName() != kFactoryPresets[i].name) ++bad;
        }
        EXPECT(bad == 0, "presets de fabrica carregam todos os valores");
        const juce::String nm = "EPINOX VOID Check";
        p.loadFactoryPreset(findPreset("Lunar Space"));
        p.setParamPlain(P::size, 0.33f);
        juce::String err;
        EXPECT(p.saveUserPreset(nm, err), "salvar: " + err);
        EXPECT(VoidProcessor::userPresetDirectory().getChildFile(nm + ".epxvoid").existsAsFile(), "arquivo do preset");
        p.loadFactoryPreset(0);
        EXPECT(p.loadUserPreset(VoidProcessor::userPresetDirectory().getChildFile(nm + ".epxvoid")), "carregar");
        EXPECT(std::abs(procValues(p)[P::size] - 0.33f) < 1e-4f && p.getPresetName() == nm, "valores e nome do preset do usuario");
        EXPECT(p.duplicatePreset(err), "duplicar: " + err);
        EXPECT(p.getPresetName() == nm + " copy", "nome da copia: " + p.getPresetName());
        EXPECT(p.renameUserPreset(nm + " R", err), "renomear: " + err);
        EXPECT(!VoidProcessor::userPresetDirectory().getChildFile(nm + " copy.epxvoid").exists() &&
                   VoidProcessor::userPresetDirectory().getChildFile(nm + " R.epxvoid").existsAsFile(), "renomear troca o arquivo");
        const auto exp = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("EPINOX VOID Export.epxvoid");
        EXPECT(p.exportPreset(exp), "exportar");
        EXPECT(p.deleteCurrentUserPreset(err), "apagar: " + err);
        EXPECT(!VoidProcessor::userPresetDirectory().getChildFile(nm + " R.epxvoid").exists(), "apagado");
        EXPECT(p.importPreset(exp, err), "importar: " + err);
        EXPECT(std::abs(procValues(p)[P::size] - 0.33f) < 1e-4f, "importado com os valores");
        EXPECT(p.deleteCurrentUserPreset(err), "apagar o importado");
        exp.deleteFile();
        VoidProcessor::userPresetDirectory().getChildFile(nm + ".epxvoid").deleteFile();
        p.loadFactoryPreset(3);
        EXPECT(!p.deleteCurrentUserPreset(err), "preset de fabrica nao apaga");
        const bool fav = p.isFavourite(kFactoryPresets[3].name);
        p.toggleFavourite(kFactoryPresets[3].name);
        VoidProcessor q;
        EXPECT(q.isFavourite(kFactoryPresets[3].name) != fav, "favorito gravado");
        q.toggleFavourite(kFactoryPresets[3].name);
        p.loadFactoryPreset(kNumFactoryPresets - 1);
        p.stepPreset(1);
        EXPECT(p.getPresetName() == kFactoryPresets[0].name || p.currentUserPresetPath().isNotEmpty(), "proximo depois do ultimo");
        p.loadFactoryPreset(0);
        p.stepPreset(-1);
        EXPECT(p.getPresetName() != kFactoryPresets[0].name, "anterior do primeiro");
    }
    // ---------------- 6. latencia, cauda, FREEZE por MIDI, TAIL BYPASS, sidechain, mono
    {
        std::printf("[secao 6] latencia, cauda, MIDI, bypass, sidechain, mono\n");
        VoidProcessor p;
        p.setPlayConfigDetails(2, 2, 48000.0, 512);
        p.prepareToPlay(48000.0, 512);
        p.setParamPlain(P::space, float(spReverse));
        p.setParamPlain(P::rvLookahead, 1.0f);
        p.setParamPlain(P::rvTime, 250.0f);
        p.refreshLatency();
        EXPECT(p.getLatencySamples() == 12000, "latencia do LOOKAHEAD REVERSE = " + juce::String(p.getLatencySamples()));
        p.setParamPlain(P::rvLookahead, 0.0f);
        p.refreshLatency();
        EXPECT(p.getLatencySamples() == 0, "latencia volta a 0");
        p.resetToDefault();
        EXPECT(p.getTailLengthSeconds() > 3.0 && p.getTailLengthSeconds() < 10.0, "cauda declarada " + juce::String(p.getTailLengthSeconds()));
        p.setParamPlain(P::freeze, 1.0f);
        EXPECT(std::isinf(p.getTailLengthSeconds()), "cauda infinita no FREEZE");
        p.setParamPlain(P::freeze, 0.0f);
        // FREEZE por nota MIDI: segura a cauda enquanto a nota esta presa
        {
            VoidProcessor m;
            m.setParamPlain(P::mixMode, 1.0f);
            m.setParamPlain(P::decay, 0.6f);
            m.setParamPlain(P::freezeFade, 0.05f);
            std::vector<std::pair<double, int>> notes = {{0.9, 60}};
            auto r = renderProc(m, 48000.0, 512, 4.0, 2, 2, true, &notes);
            EXPECT(rmsOf(r.l, size_t(3.0 * 48000), size_t(4.0 * 48000)) > 1e-3, "nota MIDI congela a cauda");
            VoidProcessor n;
            n.setParamPlain(P::mixMode, 1.0f);
            n.setParamPlain(P::decay, 0.6f);
            auto r2 = renderProc(n, 48000.0, 512, 4.0);
            EXPECT(rmsOf(r2.l, size_t(3.0 * 48000), size_t(4.0 * 48000)) < 1e-4, "sem nota a cauda acaba");
        }
        // TAIL BYPASS: desligado no host, a cauda termina; sem TAIL BYPASS o audio passa direto
        {
            VoidProcessor b;
            b.setParamPlain(P::tailBypass, 1.0f);
            b.setParamPlain(P::mix, 0.5f);
            auto a = renderProc(b, 48000.0, 512, 1.0);
            auto r = renderProc(b, 48000.0, 512, 1.0, 2, 2, false, nullptr, true, 0.0);
            EXPECT(rmsOf(r.l, 0, 24000) > 1e-4, "TAIL BYPASS: cauda continua com o plugin desligado");
            VoidProcessor c;
            auto r2 = renderProc(c, 48000.0, 512, 0.5, 2, 2, true, nullptr, true, 0.5);
            const auto in = noise(24000, 11);
            double d = 0;
            for (size_t i = 0; i < 24000; ++i) d = std::max(d, double(std::abs(r2.l[i] - in[i])));
            EXPECT(d < 1e-6, "bypass comum passa o audio intacto (" + juce::String(d) + ")");
            (void) a;
        }
        // DUCKING EXTERNAL pelo sidechain
        {
            auto make = [](bool duckOn) {
                auto pr = std::make_unique<VoidProcessor>();
                juce::AudioProcessor::BusesLayout l;
                l.inputBuses.add(juce::AudioChannelSet::stereo());
                l.inputBuses.add(juce::AudioChannelSet::stereo());
                l.outputBuses.add(juce::AudioChannelSet::stereo());
                pr->setBusesLayout(l);
                pr->setParamPlain(P::mixMode, 1.0f);
                pr->setParamPlain(P::decay, 3.0f);
                pr->setParamPlain(P::dkOn, duckOn ? 1.0f : 0.0f);
                pr->setParamPlain(P::dkMode, 1.0f);
                pr->setParamPlain(P::dkAmount, 0.6f);
                return pr;
            };
            const auto side = noise(size_t(3 * 48000), 99, 0.5f);
            auto a = make(false), b = make(true);
            a->prepareToPlay(48000.0, 512);
            b->prepareToPlay(48000.0, 512);
            auto ra = renderProc(*a, 48000.0, 512, 3.0, 2, 2, false, nullptr, false, 3.0, &side);
            auto rb = renderProc(*b, 48000.0, 512, 3.0, 2, 2, false, nullptr, false, 3.0, &side);
            const double red = 20.0 * std::log10(rmsOf(ra.l, 48000, 144000) / (rmsOf(rb.l, 48000, 144000) + 1e-12));
            EXPECT(b->sidechainConnected(), "sidechain conectado");
            EXPECT(red > 6.0, "DUCKING EXTERNAL reduz o WET pelo sidechain (" + juce::String(red, 1) + " dB)");
        }
        // mono -> mono e mono -> estereo
        {
            VoidProcessor m;
            juce::AudioProcessor::BusesLayout l;
            l.inputBuses.add(juce::AudioChannelSet::mono());
            l.inputBuses.add(juce::AudioChannelSet::disabled());
            l.outputBuses.add(juce::AudioChannelSet::mono());
            EXPECT(m.setBusesLayout(l), "layout mono");
            m.prepareToPlay(48000.0, 512);
            auto r = renderProc(m, 48000.0, 512, 2.0, 1, 1, false);
            bool finite = true;
            for (float v : r.l) finite = finite && std::isfinite(v);
            EXPECT(finite && rmsOf(r.l, 50000, 90000) > 1e-4, "mono -> mono tem cauda");
            VoidProcessor s;
            juce::AudioProcessor::BusesLayout l2;
            l2.inputBuses.add(juce::AudioChannelSet::mono());
            l2.inputBuses.add(juce::AudioChannelSet::disabled());
            l2.outputBuses.add(juce::AudioChannelSet::stereo());
            EXPECT(s.setBusesLayout(l2), "layout mono -> estereo");
            s.setParamPlain(P::mixMode, 1.0f);
            s.prepareToPlay(48000.0, 512);
            auto r2 = renderProc(s, 48000.0, 512, 2.0, 1, 2, false);
            double diff = 0;
            for (size_t i = 0; i < r2.l.size(); ++i) diff += std::abs(r2.l[i] - r2.r[i]);
            EXPECT(diff > 1.0, "mono -> estereo: cauda estereo (L diferente de R)");
        }
        // CLEAR TAIL pelo processador
        {
            VoidProcessor c;
            c.setParamPlain(P::mixMode, 1.0f);
            c.setParamPlain(P::space, float(spInfinite));
            c.setParamPlain(P::decay, 10.0f);
            renderProc(c, 48000.0, 512, 1.0);
            c.clearTail();
            auto r = renderProc(c, 48000.0, 512, 0.5, 2, 2, false, nullptr, false, 0.0);
            EXPECT(rmsOf(r.l, 4800, 24000) < 1e-6, "CLEAR TAIL limpa a cauda");
        }
    }
    // ---------------- 7. interface
    {
        std::printf("[secao 7] interface\n");
        VoidProcessor p;
        p.loadFactoryPreset(findPreset("Lunar Space"));
        renderProc(p, 48000.0, 512, 1.0);
        std::unique_ptr<juce::AudioProcessorEditor> edp(p.createEditor());
        auto* ed = dynamic_cast<VoidEditor*>(edp.get());
        EXPECT(ed != nullptr, "editor");
        EXPECT(edp->getWidth() == juce::roundToInt(float(vui::kBaseW) * p.uiScale()), "tamanho inicial (o tamanho escolhido fica lembrado)");
        edp->setSize(vui::kBaseW, vui::kBaseH);
        for (int i = 0; i < 20; ++i) ed->tickForTest(1.0 / 30.0);
        const auto area = juce::Rectangle<int>(0, 0, vui::kBaseW, vui::kBaseH);
        EXPECT(countProblems(mainControls(*ed), area, ed->rootComponent(), "principal") == 0, "tela principal sem controles fora ou sobrepostos");
        int knobs = 0;
        for (auto* c : mainControls(*ed)) knobs += dynamic_cast<vui::Knob*>(c) != nullptr;
        EXPECT(knobs == 20, juce::String(knobs) + " knobs na tela principal (mockup: 20)");
        // painel avancado: todas as abas, todos os parametros alcancaveis
        std::set<int> reach;
        for (auto* c : mainControls(*ed)) {
            if (auto* k = dynamic_cast<vui::Knob*>(c)) reach.insert(k->paramIndex());
            if (auto* t = dynamic_cast<vui::Toggle*>(c)) reach.insert(t->paramIndex());
            if (auto* ch = dynamic_cast<vui::Choice*>(c)) reach.insert(ch->paramIndex());
        }
        reach.insert(P::space);     // lista SPACE ENGINE
        reach.insert(P::shPitch);   // menu de semitons
        reach.insert(P::eqLow); reach.insert(P::eqMid); reach.insert(P::eqHigh); reach.insert(P::eqLowCut); reach.insert(P::eqHighCut);   // grafico do EQ
        reach.insert(P::mdShape);   // clique na forma do LFO
        for (int t = 0; t < 11; ++t) {
            ed->openAdvanced(t);
            EXPECT(ed->advancedTab() == t, "abre a aba " + juce::String(t));
            juce::Array<juce::Component*> items;
            juce::Component* advComp = nullptr;
            for (auto* c : ed->rootComponent().getChildren()) if (dynamic_cast<vui::Advanced*>(c)) advComp = c;
            if (advComp == nullptr) { EXPECT(false, "painel avancado"); break; }
            for (auto* c : advComp->getChildren())
                if (c->isVisible() && dynamic_cast<juce::Label*>(c) == nullptr) {
                    items.add(c);
                    const int pid = c->getProperties().getWithDefault("pid", -1);
                    if (pid >= 0) reach.insert(pid);
                }
            EXPECT(countProblems(items, advComp->getLocalBounds(), *advComp, "aba " + juce::String(t)) == 0, "aba avancada " + juce::String(t) + " sem sobreposicao");
            ed->tickForTest(1.0 / 30.0);
        }
        ed->closeAdvanced();
        EXPECT(ed->advancedTab() == -1, "fecha o painel avancado");
        int missing = 0;
        for (int i = 0; i < kNumParams; ++i)
            if (!reach.count(i)) { ++missing; std::printf("   sem controle: %s\n", paramId(i).s); }
        EXPECT(missing == 0, juce::String(missing) + " parametros sem controle na interface");
        // trocar de modo pela lista e mudar parametros com a interface aberta
        for (int m = 0; m < kNumSpaces; ++m) {
            p.setParamPlain(P::space, float(m));
            renderProc(p, 48000.0, 512, 0.1, 2, 2, false);
            ed->tickForTest(1.0 / 30.0);
        }
        for (int w : {720, 1008, 1440, 2160}) {
            edp->setSize(w, w * vui::kBaseH / vui::kBaseW);
            pump(20);
            EXPECT(edp->getWidth() == w, "redimensionar " + juce::String(w));
        }
        // o tamanho fica lembrado
        p.setUiScale(0.9f);
        VoidProcessor q;
        EXPECT(std::abs(q.uiScale() - 0.9f) < 1e-3f, "tamanho da janela lembrado");
        q.setUiScale(0.8f);
    }

#if JUCE_WINDOWS
    // ---------------- 8. janela de verdade no Windows: renderizador por software
    {
        std::printf("[secao 8] janela de verdade no Windows: renderizador por software\n");
        VoidProcessor p;
        std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
        ed->addToDesktop(juce::ComponentPeer::windowHasTitleBar);
        ed->setVisible(true);
        pump(300);
        auto* peer = ed->getPeer();
        EXPECT(peer != nullptr, "janela nao abriu");
        if (peer != nullptr) {
            const auto name = peer->getAvailableRenderingEngines()[peer->getCurrentRenderingEngine()];
            std::printf("renderizador da janela: %s\n", name.toRawUTF8());
            EXPECT(name == "Software Renderer", "renderizador errado: " + name);
        }
        ed->removeFromDesktop();
    }
#endif

    std::printf("%d verificacoes, %d falhas\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
