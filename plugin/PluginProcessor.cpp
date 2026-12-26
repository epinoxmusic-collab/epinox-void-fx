#include "PluginProcessor.h"

#include "PluginEditor.h"

using namespace vfx;

namespace {
juce::StringArray splitChoices(const char* s) { return juce::StringArray::fromTokens(juce::String(s), "|", ""); }

juce::String valueText(const ParamSpec& s, float v) {
    const juce::String u = s.unit;
    if (u == "%") {
        if (s.max > 1.01f) return juce::String(juce::roundToInt(v * 100.0f)) + "%";   // WIDTH 0-200%
        return juce::String(juce::roundToInt(v * 100.0f)) + "%";
    }
    if (u == "s") return v < 1.0f ? juce::String(juce::roundToInt(v * 1000.0f)) + " ms" : juce::String(v, v < 10.0f ? 2 : 1) + " s";
    if (u == "Hz") return v >= 1000.0f ? juce::String(v / 1000.0f, 1) + " kHz" : juce::String(v, v < 1.0f ? 2 : (v < 10.0f ? 2 : 0)) + " Hz";
    if (u == "dB") return (v > 0.0f ? "+" : "") + juce::String(v, 1) + " dB";
    if (u == "st") return (v > 0 ? "+" : "") + juce::String(juce::roundToInt(v)) + " st";
    if (u == "ms") return juce::String(v, v < 10.0f ? 1 : 0) + " ms";
    if (u == "x") return juce::String(v, 2) + "x";
    if (s.min < 0.0f && s.max <= 1.0f) return (v > 0 ? "+" : "") + juce::String(juce::roundToInt(v * 100.0f));
    if (s.type == PType::Int) return juce::String(juce::roundToInt(v));
    return juce::String(v, 2);
}
}  // namespace

juce::AudioProcessorValueTreeState::ParameterLayout VoidProcessor::createLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < kNumParams; ++i) {
        const auto& s = spec(i);
        const juce::ParameterID pid{paramId(i).s, 1};
        const ParamSpec sc = s;
        switch (s.type) {
            case PType::Float: {
                juce::NormalisableRange<float> r(s.min, s.max);
                if (s.skewCentre > s.min && s.skewCentre < s.max) r.setSkewForCentre(s.skewCentre);
                layout.add(std::make_unique<juce::AudioParameterFloat>(
                    pid, s.name, r, s.def,
                    juce::AudioParameterFloatAttributes().withLabel(s.unit).withStringFromValueFunction([sc](float v, int) { return valueText(sc, v); })));
                break;
            }
            case PType::Int:
                layout.add(std::make_unique<juce::AudioParameterInt>(
                    pid, s.name, int(s.min), int(s.max), int(s.def),
                    juce::AudioParameterIntAttributes().withStringFromValueFunction([sc](int v, int) { return valueText(sc, float(v)); })));
                break;
            case PType::Bool: layout.add(std::make_unique<juce::AudioParameterBool>(pid, s.name, s.def > 0.5f)); break;
            case PType::Choice: layout.add(std::make_unique<juce::AudioParameterChoice>(pid, s.name, splitChoices(s.choices), int(s.def))); break;
        }
    }
    return layout;
}

VoidProcessor::VoidProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                         .withInput("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts(*this, nullptr, "VOIDFX", createLayout()) {
    for (int i = 0; i < kNumParams; ++i) {
        const juce::String id = paramId(i).s;
        params[size_t(i)] = apvts.getParameter(id);
        raw[size_t(i)] = apvts.getRawParameterValue(id);
        jassert(params[size_t(i)] != nullptr && raw[size_t(i)] != nullptr);
    }
    midiEvents.reserve(2048);
    sideL.assign(8192, 0.0f);
    sideR.assign(8192, 0.0f);
    monoR.assign(8192, 0.0f);
    engine.prepare(48000.0, 512);
    loadSettings();
    loadFactoryPreset(0);
    abState[0] = snapshotState();
    abState[1] = snapshotState();
    housekeeping.owner = this;
    housekeeping.startTimer(250);
}

VoidProcessor::~VoidProcessor() {
    stopTimer();
    housekeeping.stopTimer();
}

bool VoidProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto out = layouts.getMainOutputChannelSet();
    const auto in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    if (in != juce::AudioChannelSet::stereo() && in != juce::AudioChannelSet::mono()) return false;
    if (in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::mono()) return false;
    // sidechain do DUCKING (EXTERNAL): desligado, mono ou estereo
    if (layouts.inputBuses.size() > 1) {
        const auto sc = layouts.getChannelSet(true, 1);
        if (!(sc.isDisabled() || sc == juce::AudioChannelSet::mono() || sc == juce::AudioChannelSet::stereo())) return false;
    }
    return true;
}

void VoidProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    engine.prepare(sampleRate, std::max(samplesPerBlock, 32));
    const size_t need = size_t(std::max(samplesPerBlock, 8192));
    if (sideL.size() < need) { sideL.assign(need, 0.0f); sideR.assign(need, 0.0f); }
    if (monoR.size() < need) monoR.assign(need, 0.0f);
    refreshLatency();
}

ParamValues VoidProcessor::currentValues() const {
    ParamValues pv;
    for (int i = 0; i < kNumParams; ++i) pv[i] = raw[size_t(i)]->load(std::memory_order_relaxed);
    return pv;
}

double VoidProcessor::getTailLengthSeconds() const {
    const double t = Engine::tailSecondsFor(currentValues());
    return std::isinf(t) ? std::numeric_limits<double>::infinity() : t;
}

void VoidProcessor::refreshLatency() {
    const int lat = Engine::latencyFor(currentValues(), getSampleRate() > 0 ? getSampleRate() : 48000.0);
    if (lat != declaredLatency.load()) {
        declaredLatency.store(lat);
        setLatencySamples(lat);
    }
}

void VoidProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) { runEngine(buffer, midi, false); }

void VoidProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    // TAIL BYPASS: com o plugin desligado no host a cauda termina naturalmente (o dry passa sem efeito)
    if (raw[size_t(P::tailBypass)]->load() > 0.5f) { runEngine(buffer, midi, true); return; }
    AudioProcessor::processBlockBypassed(buffer, midi);
}

void VoidProcessor::runEngine(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, bool tailOnly) {
    juce::ScopedNoDenormals noDenormals;
    const auto t0 = juce::Time::getHighResolutionTicks();
    const int n = buffer.getNumSamples();
    if (n <= 0) return;

    // sidechain (bus 1): copia antes de processar
    const float* scL = nullptr;
    const float* scR = nullptr;
    bool scOn = false;
    if (getBusCount(true) > 1 && getBus(true, 1) != nullptr && getBus(true, 1)->isEnabled() && n <= int(sideL.size())) {
        // alguns hosts declaram o barramento mas nao mandam os canais: confere indice e ponteiro antes de copiar
        const int c0 = getChannelIndexInProcessBlockBuffer(true, 1, 0);
        const int nsc = getBus(true, 1)->getNumberOfChannels();
        const float* s0 = c0 >= 0 && c0 < buffer.getNumChannels() ? buffer.getReadPointer(c0) : nullptr;
        const float* s1 = nsc > 1 && c0 + 1 < buffer.getNumChannels() ? buffer.getReadPointer(c0 + 1) : s0;
        if (s0 != nullptr && s1 != nullptr) {
            std::copy(s0, s0 + n, sideL.begin());
            std::copy(s1, s1 + n, sideR.begin());
            scL = sideL.data();
            scR = sideR.data();
            scOn = true;
        }
    }
    scConnected.store(scOn, std::memory_order_relaxed);
    midiEvents.clear();
    for (const auto meta : midi) {
        if (midiEvents.size() >= midiEvents.capacity()) break;   // nunca aloca na thread de audio
        const auto* d = meta.data;
        if (meta.numBytes < 1 || meta.numBytes > 3) continue;
        midiEvents.push_back({juce::jlimit(0, n - 1, meta.samplePosition), d[0], meta.numBytes > 1 ? d[1] : uint8_t(0),
                              meta.numBytes > 2 ? d[2] : uint8_t(0)});
    }
    midi.clear();
    for (int i = 0; i < kNumParams; ++i) engine.params[i] = raw[size_t(i)]->load(std::memory_order_relaxed);
    engine.bypassTail = tailOnly;

    Transport tr;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm()) tr.bpm = *b;
            if (auto p = pos->getPpqPosition()) tr.ppq = *p;
            tr.playing = pos->getIsPlaying();
        }

    auto main = getBusBuffer(buffer, false, 0);
    const int inCh = getMainBusNumInputChannels();
    float* l = main.getWritePointer(0);
    float* r = nullptr;
    if (main.getNumChannels() > 1) {
        r = main.getWritePointer(1);
        if (inCh < 2) std::copy(l, l + n, r);   // mono -> estereo
    } else if (n <= int(monoR.size())) {
        std::copy(l, l + n, monoR.begin());
        r = monoR.data();
    }
    if (r != nullptr) {
        engine.process(l, r, n, midiEvents.data(), int(midiEvents.size()), tr, scL, scR);
        if (main.getNumChannels() == 1)
            for (int k = 0; k < n; ++k) l[k] = 0.5f * (l[k] + r[k]);
    }
    for (int c = main.getNumChannels(); c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, n);
    const double used = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0);
    const double avail = double(n) / std::max(1.0, getSampleRate());
    const float load = float(used / std::max(1.0e-9, avail));
    cpu.store(cpu.load(std::memory_order_relaxed) * 0.95f + load * 0.05f, std::memory_order_relaxed);
}

void VoidProcessor::setParamPlain(int index, float v) {
    auto* p = params[size_t(index)];
    const float n = p->convertTo0to1(clampToSpec(index, v));
    if (std::abs(p->getValue() - n) > 1.0e-7f) p->setValueNotifyingHost(n);
}

const juce::String VoidProcessor::getProgramName(int index) {
    return index >= 0 && index < kNumFactoryPresets ? juce::String(kFactoryPresets[index].name) : juce::String();
}

// ------------------------------------------------------------------ estado
juce::ValueTree VoidProcessor::snapshotState() {
    auto st = apvts.copyState();
    for (int i = st.getNumChildren(); --i >= 0;)
        if (!st.getChild(i).hasType("PARAM")) st.removeChild(i, nullptr);
    st.setProperty("presetName", presetName, nullptr);
    return st;
}

void VoidProcessor::applyState(const juce::ValueTree& st, bool smooth) {
    std::array<float, kNumParams> target{};
    ParamValues def;   // valores nao listados voltam ao padrao
    for (int i = 0; i < kNumParams; ++i) target[size_t(i)] = def[i];
    for (int c = 0; c < st.getNumChildren(); ++c) {
        const auto ch = st.getChild(c);
        if (!ch.hasType("PARAM")) continue;
        const int idx = findParam(ch.getProperty("id").toString().toStdString());
        if (idx >= 0) target[size_t(idx)] = clampToSpec(idx, float(ch.getProperty("value")));
    }
    if (st.hasProperty("presetName")) presetName = st.getProperty("presetName").toString();
    if (!smooth) {
        stopTimer();
        morphSteps = 0;
        for (int i = 0; i < kNumParams; ++i) setParamPlain(i, target[size_t(i)]);
        refreshLatency();
        return;
    }
    for (int i = 0; i < kNumParams; ++i) {
        morphFrom[size_t(i)] = params[size_t(i)]->convertFrom0to1(params[size_t(i)]->getValue());
        morphTo[size_t(i)] = target[size_t(i)];
    }
    morphStep = 0;
    morphSteps = 9;   // ~300 ms a 30 Hz
    startTimerHz(30);
}

void VoidProcessor::timerCallback() { abTransitionStep(); }

bool VoidProcessor::abTransitionStep() {
    if (morphSteps <= 0) { stopTimer(); return false; }
    ++morphStep;
    const float t = float(morphStep) / float(morphSteps);
    for (int i = 0; i < kNumParams; ++i) {
        const auto& s = spec(i);
        float v;
        if (s.type == PType::Float) v = morphFrom[size_t(i)] + (morphTo[size_t(i)] - morphFrom[size_t(i)]) * t;
        else v = t >= 0.5f ? morphTo[size_t(i)] : morphFrom[size_t(i)];
        setParamPlain(i, v);
    }
    if (morphStep >= morphSteps) { morphSteps = 0; stopTimer(); refreshLatency(); }
    return morphSteps > 0;
}

void VoidProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto st = snapshotState();
    st.setProperty("pluginVersion", JucePlugin_VersionString, nullptr);
    st.setProperty("abActive", activeAB, nullptr);
    st.setProperty("userPreset", userPresetPath, nullptr);
    st.setProperty("factory", currentFactory, nullptr);
    st.setProperty("advanced", advancedOpen, nullptr);
    juce::ValueTree other("AB_OTHER");
    other.appendChild(abState[size_t(1 - activeAB)].createCopy(), nullptr);
    st.appendChild(other, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary(*xml, destData);
}

void VoidProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (!xml) return;
    const auto st = juce::ValueTree::fromXml(*xml);
    if (!st.hasType(apvts.state.getType())) return;
    applyState(st, false);
    activeAB = juce::jlimit(0, 1, int(st.getProperty("abActive", 0)));
    userPresetPath = st.getProperty("userPreset", "").toString();
    currentFactory = juce::jlimit(0, kNumFactoryPresets - 1, int(st.getProperty("factory", 0)));
    advancedOpen = bool(st.getProperty("advanced", false));
    abState[size_t(activeAB)] = snapshotState();
    const auto other = st.getChildWithName("AB_OTHER");
    abState[size_t(1 - activeAB)] = other.isValid() && other.getNumChildren() > 0 ? other.getChild(0).createCopy() : snapshotState();
}

// ------------------------------------------------------------------ presets
void VoidProcessor::loadFactoryPreset(int index) {
    if (index < 0 || index >= kNumFactoryPresets) return;
    const ParamValues pv = presetValues(index);
    stopTimer();
    morphSteps = 0;
    for (int i = 0; i < kNumParams; ++i) setParamPlain(i, pv[i]);
    presetName = kFactoryPresets[index].name;
    currentFactory = index;
    userPresetPath.clear();
    refreshLatency();
}

void VoidProcessor::resetToDefault() { loadFactoryPreset(0); }

juce::File VoidProcessor::userPresetDirectory() {
    auto base = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
#if JUCE_MAC
    base = base.getChildFile("Application Support");
#endif
    return base.getChildFile("EPINOX MUSIC").getChildFile("VOID FX").getChildFile("Presets");
}

juce::Array<juce::File> VoidProcessor::userPresetFiles() const {
    auto files = userPresetDirectory().findChildFiles(juce::File::findFiles, false, "*.epxvoid");
    files.sort();
    return files;
}

bool VoidProcessor::exportPreset(const juce::File& f) {
    auto st = snapshotState();
    juce::ValueTree root("EPINOX_VOIDFX_PRESET");
    root.setProperty("version", 1, nullptr);
    root.setProperty("pluginVersion", JucePlugin_VersionString, nullptr);
    root.setProperty("name", f.getFileNameWithoutExtension(), nullptr);
    root.appendChild(st, nullptr);
    if (auto xml = root.createXml()) return xml->writeTo(f);
    return false;
}

bool VoidProcessor::saveUserPreset(const juce::String& name, juce::String& error) {
    const auto clean = juce::File::createLegalFileName(name.trim());
    if (clean.isEmpty()) { error = "Nome vazio"; return false; }
    const auto dir = userPresetDirectory();
    if (!dir.createDirectory()) { error = "Nao foi possivel criar " + dir.getFullPathName(); return false; }
    const auto f = dir.getChildFile(clean + ".epxvoid");
    const auto keep = presetName;
    presetName = clean;
    if (!exportPreset(f)) { presetName = keep; error = "Nao foi possivel gravar " + f.getFullPathName(); return false; }
    userPresetPath = f.getFullPathName();
    return true;
}

bool VoidProcessor::duplicatePreset(juce::String& error) {
    juce::String base = presetName + " copy";
    juce::String name = base;
    for (int k = 2; userPresetDirectory().getChildFile(juce::File::createLegalFileName(name) + ".epxvoid").exists(); ++k) name = base + " " + juce::String(k);
    return saveUserPreset(name, error);
}

bool VoidProcessor::renameUserPreset(const juce::String& newName, juce::String& error) {
    if (userPresetPath.isEmpty()) { error = "Presets de fabrica nao podem ser renomeados (use SAVE AS)"; return false; }
    const juce::File old(userPresetPath);
    const auto clean = juce::File::createLegalFileName(newName.trim());
    if (clean.isEmpty()) { error = "Nome vazio"; return false; }
    const auto dst = userPresetDirectory().getChildFile(clean + ".epxvoid");
    if (dst.exists() && dst != old) { error = "Ja existe um preset com esse nome"; return false; }
    presetName = clean;
    if (!exportPreset(dst)) { error = "Nao foi possivel gravar " + dst.getFullPathName(); return false; }
    if (dst != old) old.deleteFile();
    if (favs.contains(old.getFileNameWithoutExtension())) { favs.removeString(old.getFileNameWithoutExtension()); favs.add(clean); saveSettings(); }
    userPresetPath = dst.getFullPathName();
    return true;
}

bool VoidProcessor::deleteCurrentUserPreset(juce::String& error) {
    if (userPresetPath.isEmpty()) { error = "Presets de fabrica nao podem ser apagados"; return false; }
    const juce::File f(userPresetPath);
    if (!f.existsAsFile() || !f.isAChildOf(userPresetDirectory()) || !f.deleteFile()) { error = "Nao foi possivel apagar"; return false; }
    userPresetPath.clear();
    return true;
}

bool VoidProcessor::loadUserPreset(const juce::File& f) {
    std::unique_ptr<juce::XmlElement> xml(juce::XmlDocument::parse(f));
    if (!xml || !xml->hasTagName("EPINOX_VOIDFX_PRESET")) return false;
    const auto root = juce::ValueTree::fromXml(*xml);
    const auto st = root.getChildWithName(apvts.state.getType());
    if (!st.isValid()) return false;
    applyState(st, false);
    presetName = f.getFileNameWithoutExtension();
    userPresetPath = f.getFullPathName();
    return true;
}

bool VoidProcessor::importPreset(const juce::File& f, juce::String& error) {
    std::unique_ptr<juce::XmlElement> xml(juce::XmlDocument::parse(f));
    if (!xml || !xml->hasTagName("EPINOX_VOIDFX_PRESET")) { error = "Arquivo nao e um preset do VOID FX"; return false; }
    const auto dir = userPresetDirectory();
    if (!dir.createDirectory()) { error = "Nao foi possivel criar " + dir.getFullPathName(); return false; }
    auto dst = dir.getChildFile(f.getFileName());
    if (dst != f) {
        if (dst.exists()) dst = dst.getNonexistentSibling(true);
        if (!f.copyFileTo(dst)) { error = "Nao foi possivel copiar"; return false; }
    }
    return loadUserPreset(dst);
}

void VoidProcessor::stepPreset(int delta) {
    const auto users = userPresetFiles();
    const int total = kNumFactoryPresets + users.size();
    int cur = currentFactory;
    if (userPresetPath.isNotEmpty())
        for (int i = 0; i < users.size(); ++i) if (users[i].getFullPathName() == userPresetPath) cur = kNumFactoryPresets + i;
    const int next = ((cur + delta) % total + total) % total;
    if (next < kNumFactoryPresets) loadFactoryPreset(next);
    else loadUserPreset(users[next - kNumFactoryPresets]);
}

void VoidProcessor::loadSettings() {
    const auto dir = userPresetDirectory().getParentDirectory();
    const auto f = dir.getChildFile("favourites.txt");
    favs.clear();
    if (f.existsAsFile()) favs.addLines(f.loadFileAsString());
    favs.removeEmptyStrings();
    const auto s = dir.getChildFile("settings.txt");
    if (s.existsAsFile()) uiScaleValue = juce::jlimit(0.5f, 1.5f, s.loadFileAsString().trim().getFloatValue());
    if (uiScaleValue < 0.5f) uiScaleValue = 0.8f;
}
void VoidProcessor::saveSettings() const {
    const auto dir = userPresetDirectory().getParentDirectory();
    dir.createDirectory();
    dir.getChildFile("favourites.txt").replaceWithText(favs.joinIntoString("\n"));
    dir.getChildFile("settings.txt").replaceWithText(juce::String(uiScaleValue, 3));
}
void VoidProcessor::toggleFavourite(const juce::String& name) {
    if (favs.contains(name)) favs.removeString(name);
    else favs.add(name);
    saveSettings();
}
void VoidProcessor::setUiScale(float sc) {
    sc = juce::jlimit(0.5f, 1.5f, sc);
    if (std::abs(sc - uiScaleValue) < 1.0e-4f) return;
    uiScaleValue = sc;
    saveSettings();
}

// ------------------------------------------------------------------ A/B
void VoidProcessor::switchAB(int slot) {
    slot = juce::jlimit(0, 1, slot);
    if (slot == activeAB) return;
    abState[size_t(activeAB)] = snapshotState();
    activeAB = slot;
    applyState(abState[size_t(slot)], true);
}
void VoidProcessor::copyAB(int from, int to) {
    from = juce::jlimit(0, 1, from);
    to = juce::jlimit(0, 1, to);
    if (from == to) return;
    if (from == activeAB) abState[size_t(from)] = snapshotState();
    abState[size_t(to)] = abState[size_t(from)].createCopy();
    if (to == activeAB) applyState(abState[size_t(to)], true);
}

juce::AudioProcessorEditor* VoidProcessor::createEditor() { return new VoidEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VoidProcessor(); }
