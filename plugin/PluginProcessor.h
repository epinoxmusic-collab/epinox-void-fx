// EPINOX VOID FX - processador do plugin (camada JUCE). O som vem do nucleo `vfx::Engine` (include/void).
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>
#include <vector>

#include "void/Engine.h"
#include "void/Presets.h"

class VoidProcessor final : public juce::AudioProcessor, private juce::Timer {
public:
    VoidProcessor();
    ~VoidProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "EPINOX VOID FX"; }
    bool acceptsMidi() const override { return true; }   // FREEZE MIDI TRIGGER
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override { return vfx::kNumFactoryPresets; }
    int getCurrentProgram() override { return currentFactory; }
    void setCurrentProgram(int index) override { loadFactoryPreset(index); }
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ---------------------------------------------------------------- parametros
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::RangedAudioParameter* param(int index) const { return params[size_t(index)]; }
    float plain(int index) const { return raw[size_t(index)]->load(std::memory_order_relaxed); }
    vfx::ParamValues currentValues() const;
    void setParamPlain(int index, float plain);   // da thread da interface, com aviso ao host

    // ---------------------------------------------------------------- presets
    void loadFactoryPreset(int index);
    void resetToDefault();
    juce::String getPresetName() const { return presetName; }
    int currentFactoryIndex() const { return userPresetPath.isEmpty() ? currentFactory : -1; }
    static juce::File userPresetDirectory();
    juce::Array<juce::File> userPresetFiles() const;
    bool saveUserPreset(const juce::String& name, juce::String& error);   // SAVE / SAVE AS
    bool duplicatePreset(juce::String& error);
    bool renameUserPreset(const juce::String& newName, juce::String& error);
    bool deleteCurrentUserPreset(juce::String& error);
    bool loadUserPreset(const juce::File& f);
    bool importPreset(const juce::File& f, juce::String& error);
    bool exportPreset(const juce::File& f);
    juce::String currentUserPresetPath() const { return userPresetPath; }
    bool isFavourite(const juce::String& name) const { return favs.contains(name); }
    void toggleFavourite(const juce::String& name);
    void stepPreset(int delta);   // anterior / proximo (fabrica + usuario)

    // ---------------------------------------------------------------- A/B
    int abSlot() const { return activeAB; }
    void switchAB(int slot);   // guarda o estado atual no slot ativo e vai para o outro (transicao suave)
    void copyAB(int from, int to);
    bool abTransitionStep();   // um passo da transicao suave (o timer chama; o validador tambem)

    // ---------------------------------------------------------------- comandos e visualizacao
    void clearTail() { engine.requestClearTail(); }
    const vfx::VisData& vis() const { return engine.vis; }
    float cpuLoad() const { return cpu.load(std::memory_order_relaxed); }
    bool sidechainConnected() const { return scConnected.load(std::memory_order_relaxed); }
    float uiScale() const { return uiScaleValue; }
    void setUiScale(float s);
    bool advancedOpen = false;   // painel avancado aberto (lembrado enquanto o plugin existe)

    // para o validador: o mesmo nucleo que toca
    vfx::Engine& coreEngine() { return engine; }
    void refreshLatency();

private:
    void timerCallback() override;
    juce::ValueTree snapshotState();
    void applyState(const juce::ValueTree& st, bool smooth);
    void loadSettings();
    void saveSettings() const;
    void runEngine(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, bool tailOnly);

    struct Housekeeping final : juce::Timer {
        VoidProcessor* owner = nullptr;
        void timerCallback() override { owner->refreshLatency(); }
    } housekeeping;

    vfx::Engine engine;
    std::array<juce::RangedAudioParameter*, vfx::kNumParams> params{};
    std::array<std::atomic<float>*, vfx::kNumParams> raw{};
    std::vector<vfx::MidiEvent> midiEvents;
    std::atomic<float> cpu{0.0f};
    std::atomic<bool> scConnected{false};
    std::vector<float> sideL, sideR, monoR;
    juce::String presetName{"Epinox Default"};
    juce::String userPresetPath;
    int currentFactory = 0;
    juce::StringArray favs;
    float uiScaleValue = 0.8f;
    std::atomic<int> declaredLatency{0};

    // A/B e transicao suave (~300 ms)
    std::array<juce::ValueTree, 2> abState;
    int activeAB = 0;
    std::array<float, vfx::kNumParams> morphFrom{}, morphTo{};
    int morphStep = 0, morphSteps = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoidProcessor)
};
