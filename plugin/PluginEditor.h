// EPINOX VOID FX - interface (segue docs/mockup-void-fx.png). Tudo desenhado em 1440 x 810 e escalado por inteiro.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <functional>
#include <memory>
#include <vector>

#include "PluginProcessor.h"

class VoidEditor;

namespace vui {

using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

inline constexpr int kBaseW = 1440, kBaseH = 810;

class VoidLook final : public juce::LookAndFeel_V4 {
public:
    VoidLook();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox(juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getTextButtonFont(juce::TextButton&, int h) override;
    juce::Font getLabelFont(juce::Label&) override;
    void drawPopupMenuBackground(juce::Graphics&, int w, int h) override;
};

juce::Font uiFont(float size, bool bold = false, float kerning = 0.0f);

// Knob do mockup: arco verde neon com brilho, disco escuro, nome e valor embaixo (duplo clique no valor = digitar)
class Knob final : public juce::Component {
public:
    Knob(VoidProcessor& p, int paramIndex, const juce::String& label, const juce::String& tip, bool big = false);
    void resized() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    int paramIndex() const { return pid; }
    juce::Slider slider;
    juce::Label value;
    bool dimmed = false;
private:
    VoidProcessor& proc;
    int pid;
    juce::String name;
    bool large;
    std::unique_ptr<SliderAtt> att;
    void refreshValue();
};

// botao ligado a um parametro booleano (texto, ou icone de liga/desliga quando o texto e vazio)
class Toggle final : public juce::TextButton {
public:
    Toggle(VoidProcessor& p, int paramIndex, const juce::String& label, const juce::String& tip, int icon = -1);
    int paramIndex() const { return pid; }
    int iconId = -1;   // icone dos botoes rapidos (GRAVITY, FREEZE...)
private:
    std::unique_ptr<ButtonAtt> att;
    int pid;
};

class Choice final : public juce::ComboBox {
public:
    Choice(VoidProcessor& p, int paramIndex, const juce::String& tip);
    int paramIndex() const { return pid; }
private:
    std::unique_ptr<ComboAtt> att;
    int pid;
};

// ------------------------------------------------------------------ SPACE ENGINE (lista dos 7 modos)
class SpaceList final : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit SpaceList(VoidProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override { hover = -1; repaint(); }
    std::function<void()> onOpenDetails;
    int shown = -1;
private:
    VoidProcessor& proc;
    int hover = -1;
    int rowAt(float y) const;
};

// ------------------------------------------------------------------ VOID SPACE VISUALIZER (buraco negro)
class BlackHole final : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit BlackHole(VoidProcessor& p);
    void paint(juce::Graphics&) override;
    void tick(double dt);   // chamado pelo timer da interface
    std::function<void()> onExpand;
    void mouseDown(const juce::MouseEvent&) override;
private:
    VoidProcessor& proc;
    struct Star { float x, y, b; };
    struct Dust { float ang, rad, spd, size, life, z; };
    std::vector<Star> stars;
    std::vector<Dust> dust;
    juce::Random rng{20260101};
    double t = 0.0, spin = 0.0;
    float energy = 0.0f, frozen = 0.0f, shimmer = 0.0f, tex = 0.0f, duck = 0.0f, lfo = 0.0f;
    juce::Rectangle<float> expandBox() const;
};

// ------------------------------------------------------------------ curva do DUCKING (ataque / release) + reducao ao vivo
class DuckCurve final : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit DuckCurve(VoidProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void push(float grDb);
private:
    VoidProcessor& proc;
    std::array<float, 96> hist{};
    int w = 0;
};

// ------------------------------------------------------------------ EQUALIZER: grafico interativo (a curva e a resposta real)
class EqGraph final : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit EqGraph(VoidProcessor& p);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMove(const juce::MouseEvent&) override;
private:
    VoidProcessor& proc;
    int drag = -1, hover = -1;
    float xForHz(float hz) const;
    float hzForX(float x) const;
    float yForDb(float db) const;
    float dbForY(float y) const;
    juce::Point<float> nodePos(int i) const;
    int nodeAt(juce::Point<float> p) const;
    void setParam(int pid, float v);
    std::array<bool, 9> gesture{};
};

// ------------------------------------------------------------------ MODULATION: forma do LFO (clique troca a forma) e rastro ao vivo
class LfoShape final : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit LfoShape(VoidProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
private:
    VoidProcessor& proc;
};
class LfoTrace final : public juce::Component {
public:
    explicit LfoTrace(VoidProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void push(float v);
private:
    VoidProcessor& proc;
    std::array<float, 160> hist{};
    int w = 0;
};

// ------------------------------------------------------------------ TEXTURE: particulas ao vivo
class GrainView final : public juce::Component {
public:
    explicit GrainView(VoidProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void tick(double dt);
private:
    VoidProcessor& proc;
    struct G { float x, y, vx, vy, life, size; };
    std::vector<G> g;
    juce::Random rng{777};
    double t = 0.0;
};

// ------------------------------------------------------------------ OUTPUT: medidor L/R em segmentos
class Meter final : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit Meter(VoidProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void tick();
private:
    VoidProcessor& proc;
    float l = 0, r = 0, holdDb = -60.0f;
    int holdFrames = 0;
};

// ------------------------------------------------------------------ painel avancado (todas as secoes, aberto pelo icone do visualizador)
class Advanced final : public juce::Component {
public:
    explicit Advanced(VoidProcessor& p);
    void paint(juce::Graphics&) override;
    void resized() override;
    void showTab(int t);
    int tab() const { return current; }
    std::function<void()> onClose;
    void refreshDim();
private:
    VoidProcessor& proc;
    struct Tab { juce::String name; std::vector<int> params; };
    std::vector<Tab> tabs;
    juce::OwnedArray<juce::TextButton> tabButtons;
    juce::OwnedArray<juce::Component> items;   // controles da aba atual
    juce::OwnedArray<juce::Label> labels;
    juce::TextButton close{"X"}, clear{"CLEAR TAIL"};
    int current = 0;
};

struct Root final : juce::Component {
    VoidEditor* ed = nullptr;
    void paint(juce::Graphics& g) override;
};

}  // namespace vui

class VoidEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit VoidEditor(VoidProcessor&);
    ~VoidEditor() override;
    void resized() override;
    void paintRoot(juce::Graphics& g);
    // validador: abre o painel avancado em uma aba e desenha
    void openAdvanced(int tab);
    void closeAdvanced();
    int advancedTab() const { return adv.isVisible() ? adv.tab() : -1; }
    juce::Component& rootComponent() { return root; }
    void tickForTest(double dt) { tickAll(dt); }
    void presetMenuForTest() { showPresetMenu(); }

private:
    void timerCallback() override;
    void tickAll(double dt);
    void showPresetMenu();
    void layout();
    void refreshPresetLabel();
    void setSize(float scale);
    void textPrompt(const juce::String& title, const juce::String& initial, std::function<void(const juce::String&)> done);
    void showMessage(const juce::String& title, const juce::String& msg);

    VoidProcessor& proc;
    vui::VoidLook look;
    vui::Root root;
    juce::Image logo;
    juce::TooltipWindow tips{this, 600};
    // esquerda
    vui::SpaceList spaces;
    std::unique_ptr<vui::Knob> kSize, kDecay, kPre;
    // centro
    vui::BlackHole hole;
    juce::OwnedArray<vui::Toggle> quick;
    std::unique_ptr<vui::Knob> kGravity, kDensity, kDiffusion, kMod, kMix;
    // direita
    std::unique_ptr<vui::Toggle> shOn, dkOn, eqOn, mdOn, txOn;
    std::unique_ptr<juce::ComboBox> shPitch;
    std::unique_ptr<vui::Choice> mdMode, txMode;
    std::unique_ptr<vui::Knob> kShAmt, kShTone, kShMix, kDkAmt, kDkAtt, kDkRel, kRate, kDepth, kTxAmt, kTxGrain, kTxSpread, kOut;
    vui::DuckCurve duck;
    vui::EqGraph eq;
    vui::LfoShape lfoShape;
    vui::LfoTrace lfoTrace;
    vui::GrainView grains;
    vui::Meter meter;
    // rodape
    juce::TextButton abA{"A"}, abB{"B"}, abCopy{"A>B"}, prev{"<"}, next{">"}, presetName, save, dup, del, clearTail{"CLEAR TAIL"}, sizeBtn;
    juce::Label cpuLabel;
    std::shared_ptr<juce::FileChooser> chooser;
    vui::Advanced adv;
    juce::String lastPreset;
    double lastTick = 0.0;
    int frame = 0;
    float sizes[5] = {0.6f, 0.7f, 0.8f, 0.9f, 1.0f};

    friend struct vui::Root;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoidEditor)
};
