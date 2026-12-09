// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace bb;

static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& s : paramSpecs())
    {
        const juce::ParameterID pid { juce::String (s.id), 1 };
        switch (s.kind)
        {
            case Kind::Float:
            {
                juce::NormalisableRange<float> range (s.min, s.max);
                if (s.skewCentre > 0.0f && s.skewCentre > s.min && s.skewCentre < s.max) range.setSkewForCentre (s.skewCentre);
                layout.add (std::make_unique<juce::AudioParameterFloat> (pid, juce::String (s.name), range, s.def,
                                juce::AudioParameterFloatAttributes().withLabel (juce::String (s.unit))));
                break;
            }
            case Kind::Int:
                layout.add (std::make_unique<juce::AudioParameterInt> (pid, juce::String (s.name), (int) s.min, (int) s.max, (int) s.def,
                                juce::AudioParameterIntAttributes().withLabel (juce::String (s.unit))));
                break;
            case Kind::Choice:
            {
                juce::StringArray ch;
                for (auto& c : s.choices) ch.add (juce::String (c));
                layout.add (std::make_unique<juce::AudioParameterChoice> (pid, juce::String (s.name), ch, (int) s.def));
                break;
            }
            case Kind::Bool:
                layout.add (std::make_unique<juce::AudioParameterBool> (pid, juce::String (s.name), s.def > 0.5f));
                break;
        }
    }
    return layout;
}

BlackbirdProcessor::BlackbirdProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BlackbirdState", createLayout())
{
    const auto& specs = paramSpecs();
    for (auto& s : specs)
    {
        params.push_back (dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (juce::String (s.id))));
        raw.push_back (apvts.getRawParameterValue (juce::String (s.id)));
        jassert (params.back() != nullptr && raw.back() != nullptr);
    }
    values.resize (specs.size());
    events.reserve (1024);
    for (auto& c : ccToParam) c.store (-1);
    for (auto& s : samplePtrs) s.store (nullptr);
    formatManager.registerBasicFormats();
    loadMidiMap();
    refreshPresetList();
    startTimer (250);
}

BlackbirdProcessor::~BlackbirdProcessor()
{
    stopTimer();
    if (midiMapDirty.load()) saveMidiMap();
}

bool BlackbirdProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void BlackbirdProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.prepare (sampleRate, samplesPerBlock);
    monoTmp.setSize (2, juce::jmax (1, samplesPerBlock));
    keyboardState.reset();
}

void BlackbirdProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    events.clear();
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const auto* d = msg.getRawData();
        if (msg.getRawDataSize() < 1) continue;
        if (msg.isController())
        {
            const int cc = msg.getControllerNumber();
            const int learning = learnParam.load();
            if (learning >= 0)
            {
                for (auto& c : ccToParam) if (c.load() == learning) c.store (-1);
                ccToParam[(size_t) cc].store (learning);
                learnParam.store (-1);
                midiMapDirty.store (true);
            }
            const int target = ccToParam[(size_t) cc].load();
            if (target >= 0 && target < (int) params.size())
                params[(size_t) target]->setValueNotifyingHost ((float) msg.getControllerValue() / 127.0f);
        }
        if (events.size() < events.capacity())
        {
            bb::MidiEvent e;
            e.pos = juce::jlimit (0, juce::jmax (0, n - 1), meta.samplePosition);
            e.status = d[0];
            e.d1 = msg.getRawDataSize() > 1 ? d[1] : 0;
            e.d2 = msg.getRawDataSize() > 2 ? d[2] : 0;
            events.push_back (e);
        }
    }

    for (size_t i = 0; i < values.size(); ++i) values[i] = raw[i]->load (std::memory_order_relaxed);

    HostInfo host;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) host.bpm = *bpm;
            if (auto ppq = pos->getPpqPosition()) { host.ppq = *ppq; host.hasPpq = true; }
            host.playing = pos->getIsPlaying();
        }
    }

    const SampleData* smp[kNumElements];
    for (int e = 0; e < kNumElements; ++e) smp[e] = samplePtrs[(size_t) e].load();

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R != nullptr)
        synth.process (L, R, n, values.data(), smp, events.data(), (int) events.size(), host);
    else
    {
        // mono output: render stereo into a temp then sum
        if (monoTmp.getNumSamples() < n) monoTmp.setSize (2, n, false, false, true);
        synth.process (monoTmp.getWritePointer (0), monoTmp.getWritePointer (1), n, values.data(), smp, events.data(), (int) events.size(), host);
        for (int i = 0; i < n; ++i) L[i] = 0.5f * (monoTmp.getSample (0, i) + monoTmp.getSample (1, i));
    }
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
    midi.clear();
}

// ============================== MIDI learn ==============================
int BlackbirdProcessor::getCCForParam (int paramIndex) const
{
    for (int cc = 0; cc < 128; ++cc) if (ccToParam[(size_t) cc].load() == paramIndex) return cc;
    return -1;
}

void BlackbirdProcessor::clearMidiMapping (int paramIndex)
{
    for (auto& c : ccToParam) if (c.load() == paramIndex) c.store (-1);
    midiMapDirty.store (true);
}

void BlackbirdProcessor::clearAllMidiMappings()
{
    for (auto& c : ccToParam) c.store (-1);
    midiMapDirty.store (true);
}

juce::File BlackbirdProcessor::getSettingsFolder() const
{
    auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Blackbird");
    f.createDirectory();
    return f;
}

void BlackbirdProcessor::loadMidiMap()
{
    auto file = getSettingsFolder().getChildFile ("MidiMap.xml");
    if (auto xml = juce::parseXML (file))
    {
        for (auto* e : xml->getChildIterator())
        {
            int cc = e->getIntAttribute ("cc", -1);
            int idx = findParam (e->getStringAttribute ("param").toStdString());
            if (cc >= 0 && cc < 128 && idx >= 0) ccToParam[(size_t) cc].store (idx);
        }
    }
}

void BlackbirdProcessor::saveMidiMap()
{
    juce::XmlElement xml ("BlackbirdMidiMap");
    const auto& specs = paramSpecs();
    for (int cc = 0; cc < 128; ++cc)
    {
        int idx = ccToParam[(size_t) cc].load();
        if (idx < 0) continue;
        auto* e = xml.createNewChildElement ("Map");
        e->setAttribute ("cc", cc);
        e->setAttribute ("param", juce::String (specs[(size_t) idx].id));
    }
    xml.writeTo (getSettingsFolder().getChildFile ("MidiMap.xml"));
}

void BlackbirdProcessor::timerCallback()
{
    if (midiMapDirty.exchange (false)) saveMidiMap();
    if (hostProgramDirty.exchange (false)) updateHostDisplay (ChangeDetails().withProgramChanged (true));
    if (presetUiDirty.exchange (false) && onPresetChanged) onPresetChanged();
    const auto now = juce::Time::getMillisecondCounter();
    retired.erase (std::remove_if (retired.begin(), retired.end(), [now] (const Retired& r) { return now - r.when > 2000; }),
                   retired.end());
}

// ============================== Samples ==============================
bool BlackbirdProcessor::loadSample (int element, const juce::File& file)
{
    if (element < 0 || element >= kNumElements) return false;
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr) return false;
    const auto maxLen = (juce::int64) (reader->sampleRate * 120.0);
    const int len = (int) juce::jmin (reader->lengthInSamples, maxLen);
    if (len < 16) return false;
    juce::AudioBuffer<float> buf ((int) juce::jmin (2u, reader->numChannels), len);
    reader->read (&buf, 0, len, 0, true, buf.getNumChannels() > 1);

    auto sd = std::make_shared<SampleData>();
    sd->sampleRate = reader->sampleRate;
    sd->name = file.getFileNameWithoutExtension().toStdString();
    sd->path = file.getFullPathName().toStdString();
    float peak = buf.getMagnitude (0, len);
    float norm = peak > 1.0e-4f ? 0.9f / peak : 1.0f;
    sd->left.assign (buf.getReadPointer (0), buf.getReadPointer (0) + len);
    for (auto& v : sd->left) v *= norm;
    if (buf.getNumChannels() > 1)
    {
        sd->right.assign (buf.getReadPointer (1), buf.getReadPointer (1) + len);
        for (auto& v : sd->right) v *= norm;
    }
    bb::SamplePtr ptr = sd;
    samplePtrs[(size_t) element].store (ptr.get());
    if (samples[(size_t) element]) retired.push_back ({ samples[(size_t) element], juce::Time::getMillisecondCounter() });
    samples[(size_t) element] = ptr;
    return true;
}

void BlackbirdProcessor::clearSample (int element)
{
    samplePtrs[(size_t) element].store (nullptr);
    if (samples[(size_t) element]) retired.push_back ({ samples[(size_t) element], juce::Time::getMillisecondCounter() });
    samples[(size_t) element].reset();
}

juce::String BlackbirdProcessor::getSampleName (int element) const
{
    auto& s = samples[(size_t) element];
    return s ? juce::String (s->name) : juce::String();
}

// ============================== State ==============================
juce::ValueTree BlackbirdProcessor::buildStateTree()
{
    auto state = apvts.copyState();
    auto smp = juce::ValueTree ("SAMPLES");
    for (int e = 0; e < kNumElements; ++e)
        smp.setProperty ("s" + juce::String (e), samples[(size_t) e] ? juce::String (samples[(size_t) e]->path) : juce::String(), nullptr);
    state.removeChild (state.getChildWithName ("SAMPLES"), nullptr);
    state.appendChild (smp, nullptr);
    state.setProperty ("presetName", currentPresetName, nullptr);
    state.setProperty ("program", currentProgram.load(), nullptr);
    return state;
}

void BlackbirdProcessor::restoreFromTree (const juce::ValueTree& tree, bool includeSamples)
{
    std::map<juce::String, float> vals;
    for (auto child : tree)
        if (child.hasType ("PARAM")) vals[child["id"].toString()] = (float) child["value"];
    applyValues (vals, true);
    if (includeSamples)
    {
        auto smp = tree.getChildWithName ("SAMPLES");
        for (int e = 0; e < kNumElements; ++e)
        {
            juce::String path = smp.isValid() ? smp["s" + juce::String (e)].toString() : juce::String();
            if (path.isNotEmpty() && juce::File (path).existsAsFile()) loadSample (e, juce::File (path));
        }
    }
}

void BlackbirdProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = buildStateTree().createXml()) copyXmlToBinary (*xml, destData);
}

void BlackbirdProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    auto tree = juce::ValueTree::fromXml (*xml);
    if (! tree.hasType (apvts.state.getType())) return;
    auto smp = tree.getChildWithName ("SAMPLES").createCopy();
    currentPresetName = tree.getProperty ("presetName", "Init").toString();
    currentPresetIndex = findPresetIndex (currentPresetName);

    // The patch saved in the project wins. Bring the host's program into line with it: the saved program,
    // or for projects saved before this was stored, the factory preset with the saved name.
    int program = (int) tree.getProperty ("program", -1);
    if (currentPresetIndex >= 0 && presetList[(size_t) currentPresetIndex].factory)
        program = presetList[(size_t) currentPresetIndex].factoryIndex;
    if (program >= 0 && program < (int) factoryPresets().size()) currentProgram.store (program);
    restoredAtMs.store (juce::jmax (1u, juce::Time::getMillisecondCounter()));
    hostProgramDirty.store (true);
    presetUiDirty.store (true);
    auto paramsOnly = tree.createCopy();
    paramsOnly.removeChild (paramsOnly.getChildWithName ("SAMPLES"), nullptr);
    apvts.replaceState (paramsOnly);
    for (int e = 0; e < kNumElements; ++e)
    {
        juce::String path = smp.isValid() ? smp["s" + juce::String (e)].toString() : juce::String();
        if (path.isNotEmpty() && juce::File (path).existsAsFile()) loadSample (e, juce::File (path));
    }
}

// ============================== Presets ==============================
juce::File BlackbirdProcessor::getUserPresetFolder() const
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Blackbird").getChildFile ("Presets");
    f.createDirectory();
    return f;
}

void BlackbirdProcessor::refreshPresetList()
{
    presetList.clear();
    const auto& fp = factoryPresets();
    for (int i = 0; i < (int) fp.size(); ++i)
        presetList.push_back ({ juce::String (fp[(size_t) i].name), juce::String (fp[(size_t) i].category), true, i, {} });
    auto files = getUserPresetFolder().findChildFiles (juce::File::findFiles, false, "*.bbpreset");
    files.sort();
    for (auto& f : files) presetList.push_back ({ f.getFileNameWithoutExtension(), "User", false, -1, f });
}

void BlackbirdProcessor::applyValues (const std::map<juce::String, float>& vals, bool resetOthersToDefault)
{
    const auto& specs = paramSpecs();
    for (size_t i = 0; i < specs.size(); ++i)
    {
        auto it = vals.find (juce::String (specs[i].id));
        if (it == vals.end() && ! resetOthersToDefault) continue;
        float v = it != vals.end() ? it->second : specs[i].def;
        auto* p = params[i];
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        p->endChangeGesture();
    }
}

int BlackbirdProcessor::findPresetIndex (const juce::String& name) const
{
    for (int i = 0; i < (int) presetList.size(); ++i)
        if (presetList[(size_t) i].name == name) return i;
    return -1;
}

void BlackbirdProcessor::presetChanged()
{
    // the UI hook repaints, so call it directly only on the message thread (hosts may change programs elsewhere)
    if (juce::MessageManager::existsAndIsCurrentThread()) { if (onPresetChanged) onPresetChanged(); }
    else presetUiDirty.store (true);
}

void BlackbirdProcessor::loadPreset (int index, bool fromHost)
{
    if (index < 0 || index >= (int) presetList.size()) return;
    const auto& e = presetList[(size_t) index];
    if (e.factory)
    {
        std::map<juce::String, float> vals;
        for (auto& kv : factoryPresets()[(size_t) e.factoryIndex].values) vals[juce::String (kv.first)] = kv.second;
        applyValues (vals, true);
    }
    else
    {
        auto xml = juce::parseXML (e.file);
        if (xml == nullptr) return;
        restoreFromTree (juce::ValueTree::fromXml (*xml), true);
    }
    currentPresetIndex = index;
    currentPresetName = e.name;
    if (e.factory) currentProgram.store (e.factoryIndex);
    if (! fromHost) hostProgramDirty.store (true);   // picked in the UI: move the host's preset box too
    presetChanged();
}

void BlackbirdProcessor::loadInit()
{
    applyValues ({}, true);
    currentPresetIndex = -1;
    currentPresetName = "Init";
    presetChanged();
}

bool BlackbirdProcessor::saveUserPreset (const juce::String& name)
{
    auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    currentPresetName = clean;
    auto file = getUserPresetFolder().getChildFile (clean + ".bbpreset");
    auto xml = buildStateTree().createXml();
    if (xml == nullptr || ! xml->writeTo (file)) return false;
    refreshPresetList();
    for (int i = 0; i < (int) presetList.size(); ++i)
        if (! presetList[(size_t) i].factory && presetList[(size_t) i].file == file) currentPresetIndex = i;
    presetChanged();
    return true;
}

int BlackbirdProcessor::getNumPrograms() { return juce::jmax (1, (int) factoryPresets().size()); }

void BlackbirdProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= (int) factoryPresets().size()) return;

    // The host echoing the program it already has (after we told it, on transport stop / loop restart, or
    // when it restores the project) must not reload anything: that would replace a user preset or unsaved
    // tweaks.
    if (index == currentProgram.load()) return;

    // Right after a project is restored, a different program from the host is its stale copy (projects
    // saved before the two were linked): keep the restored patch and move the host's box to it instead.
    const auto restored = restoredAtMs.load();
    if (restored != 0 && juce::Time::getMillisecondCounter() - restored < 2000)
    {
        hostProgramDirty.store (true);
        return;
    }

    for (int i = 0; i < (int) presetList.size(); ++i)
        if (presetList[(size_t) i].factory && presetList[(size_t) i].factoryIndex == index) { loadPreset (i, true); return; }
}

const juce::String BlackbirdProcessor::getProgramName (int index)
{
    const auto& fp = factoryPresets();
    return (index >= 0 && index < (int) fp.size()) ? juce::String (fp[(size_t) index].name) : juce::String ("Init");
}

juce::AudioProcessorEditor* BlackbirdProcessor::createEditor() { return new BlackbirdEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BlackbirdProcessor(); }
