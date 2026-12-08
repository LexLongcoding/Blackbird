// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"
#include "ui/VectorPad.h"
#include "ui/ElementPanel.h"

// Fixed-size layout (kBaseW x kBaseH) scaled uniformly to the window.
class BlackbirdRoot : public juce::Component
{
public:
    static constexpr int kBaseW = 1440, kBaseH = 990;
    explicit BlackbirdRoot (BlackbirdProcessor& p);
    ~BlackbirdRoot() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void tick();

private:
    using Knob = bbui::Knob;
    std::unique_ptr<Knob> knob (int idx, const juce::String& label, juce::Colour c);
    void showPresetMenu();
    void savePreset();
    void stepPreset (int delta);

    BlackbirdProcessor& proc;
    bbui::UiContext ctx;

    // top bar
    juce::Rectangle<int> presetScreen, wordmarkArea, voiceLedArea, meterArea;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" }, learnButton { "LEARN" };
    bbui::LearnToggle mono;
    std::unique_ptr<Knob> master;

    // middle
    std::unique_ptr<bbui::ElementPanel> elements[4];
    bbui::VectorPad pad;
    bbui::Section vecSection { "Vector", bbui::col::gold };
    bbui::LearnToggle venvOn;
    bbui::LearnCombo venvLoop;
    std::unique_ptr<Knob> venvT[4];

    // bottom row 1
    bbui::Section filterSection { "Filter  /  JP-style multimode", bbui::col::amber };
    bbui::LearnCombo fltType;
    std::unique_ptr<Knob> cutoff, reso, drive, fenvAmt, fkey, fvel, fA, fD, fS, fR;
    bbui::Section ampSection { "Amp  /  Voice", bbui::col::gold };
    std::unique_ptr<Knob> aA, aD, aS, aR, vel, glide, pbRange;
    bbui::LearnToggle legato;
    bbui::Section lfoSection { "LFO", bbui::col::violet };
    bbui::LearnCombo l1Shape, l1Dest, l2Shape, l2Dest;
    bbui::LearnToggle l1Sync, l2Sync;
    bbui::LearnCombo l1Div, l2Div;
    std::unique_ptr<Knob> l1Rate, l1Amt, l2Rate, l2Amt;
    bbui::Section arpSection { "Arpeggiator", bbui::col::red };
    bbui::LearnToggle arpOn, arpHold;
    bbui::LearnCombo arpMode, arpRate;
    std::unique_ptr<Knob> arpOct, arpGate, arpBpm;

    // bottom row 2: FX
    bbui::Section choSection { "Chorus", bbui::col::magenta };
    bbui::LearnToggle choOn;
    std::unique_ptr<Knob> choMix, choRate, choDepth;
    bbui::Section dlySection { "Analog Delay", bbui::col::orange };
    bbui::LearnToggle dlyOn, dlySync;
    bbui::LearnCombo dlyMode, dlyTime;
    std::unique_ptr<Knob> dlyMs, dlyFb, dlyTone, dlyDrive, dlyWow, dlyMix;
    bbui::Section revSection { "Reverb", bbui::col::cyan };
    bbui::LearnToggle revOn;
    std::unique_ptr<Knob> revSize, revDamp, revPre, revMod, revWidth, revMix;
    bbui::Section wheelSection { "Mod Wheel", bbui::col::green };
    bbui::LearnCombo mwDest;
    std::unique_ptr<Knob> mwAmt;

    std::unique_ptr<bbui::InfoStrip> choInfo, dlyInfo, revInfo;
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::AlertWindow> saveDialog;
    float meterLevel = 0.0f;
};

class BlackbirdEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BlackbirdEditor (BlackbirdProcessor&);
    ~BlackbirdEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (bbui::col::enclosure); }
    void resized() override;

private:
    void timerCallback() override { root.tick(); }
    bbui::BlackbirdLookAndFeel lnf;
    BlackbirdProcessor& proc;
    BlackbirdRoot root;
    juce::TooltipWindow tooltips { this, 600 };
};
