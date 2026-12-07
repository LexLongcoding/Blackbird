// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <JuceHeader.h>
#include <map>
#include "core/Synth.h"
#include "core/Params.h"
#include "FactoryPresets.h"

class BlackbirdProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    BlackbirdProcessor();
    ~BlackbirdProcessor() override;

    // AudioProcessor
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Blackbird"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 20.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    bb::Synth synth;
    juce::MidiKeyboardState keyboardState; // on-screen keyboard (standalone)

    juce::RangedAudioParameter* param (int index) const { return params[(size_t) index]; }

    // ---------- MIDI learn ----------
    void startMidiLearn (int paramIndex) { learnParam.store (paramIndex); }
    void cancelMidiLearn() { learnParam.store (-1); }
    int getLearningParam() const { return learnParam.load(); }
    int getCCForParam (int paramIndex) const;
    void clearMidiMapping (int paramIndex);
    void clearAllMidiMappings();

    // ---------- Samples ----------
    bool loadSample (int element, const juce::File& file); // message thread
    void clearSample (int element);
    juce::String getSampleName (int element) const;
    bb::SamplePtr getSample (int element) const { return samples[(size_t) element]; }

    // ---------- Presets ----------
    struct PresetEntry { juce::String name, category; bool factory; int factoryIndex; juce::File file; };
    void refreshPresetList();
    const std::vector<PresetEntry>& getPresetList() const { return presetList; }
    void loadPresetAt (int index);
    void loadInit();
    bool saveUserPreset (const juce::String& name);
    juce::File getUserPresetFolder() const;
    juce::String getCurrentPresetName() const { return currentPresetName; }
    int getCurrentPresetIndex() const { return currentPresetIndex; }
    std::function<void()> onPresetChanged; // UI hook (message thread)

    juce::AudioFormatManager formatManager;

private:
    void timerCallback() override;
    void applyValues (const std::map<juce::String, float>& values, bool resetOthersToDefault);
    juce::ValueTree buildStateTree();
    void restoreFromTree (const juce::ValueTree& tree, bool includeSamples);
    void loadMidiMap();
    void saveMidiMap();
    juce::File getSettingsFolder() const;

    std::vector<juce::RangedAudioParameter*> params;
    std::vector<std::atomic<float>*> raw;
    std::vector<float> values;
    std::vector<bb::MidiEvent> events;
    juce::AudioBuffer<float> monoTmp;

    std::array<std::atomic<int>, 128> ccToParam;
    std::atomic<int> learnParam { -1 };
    std::atomic<bool> midiMapDirty { false };

    std::array<bb::SamplePtr, bb::kNumElements> samples;
    std::array<std::atomic<const bb::SampleData*>, bb::kNumElements> samplePtrs;
    struct Retired { bb::SamplePtr ptr; juce::uint32 when; };
    std::vector<Retired> retired;

    std::vector<PresetEntry> presetList;
    juce::String currentPresetName { "Init" };
    int currentPresetIndex = -1;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlackbirdProcessor)
};
