// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <JuceHeader.h>
#include "Theme.h"
#include "../PluginProcessor.h"

namespace bbui
{
// Shared UI state: processor + global "learn mode" (click a control to arm it).
struct UiContext
{
    BlackbirdProcessor& proc;
    bool learnMode = false;
    explicit UiContext (BlackbirdProcessor& p) : proc (p) {}
};

// Right-click menu + learn-mode click handling for any control bound to a parameter.
struct MidiLearnable
{
    MidiLearnable (UiContext& c, int idx) : ctx (c), paramIndex (idx) {}
    virtual ~MidiLearnable() = default;
    // returns true if the mouse event was consumed
    bool handleLearnMouse (const juce::MouseEvent& e, juce::Component* owner);
    void paintLearnOverlay (juce::Graphics& g, juce::Rectangle<float> r);
    UiContext& ctx;
    int paramIndex;
};

class LearnSlider : public juce::Slider, public MidiLearnable
{
public:
    LearnSlider (UiContext& c, int idx) : MidiLearnable (c, idx) {}
    void mouseDown (const juce::MouseEvent& e) override { if (! handleLearnMouse (e, this)) juce::Slider::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && ! ctx.learnMode) juce::Slider::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && ! ctx.learnMode) juce::Slider::mouseUp (e); }
};

// Rotary knob with name/value label and MIDI learn.
class Knob : public juce::Component
{
public:
    Knob (UiContext& c, int paramIndex, const juce::String& label, juce::Colour accent);
    void resized() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void setLabel (const juce::String& l) { label = l; repaint(); }
    void setAccent (juce::Colour c) { slider.setColour (juce::Slider::rotarySliderFillColourId, c); repaint(); }
    std::function<juce::String (float)> formatter; // value text
    LearnSlider slider;
private:
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    juce::String label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    UiContext& ctx;
    int index;
};

class LearnToggle : public juce::ToggleButton, public MidiLearnable
{
public:
    LearnToggle (UiContext& c, int paramIndex, const juce::String& text, juce::Colour accent);
    void mouseDown (const juce::MouseEvent& e) override { if (! handleLearnMouse (e, this)) juce::ToggleButton::mouseDown (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && ! ctx.learnMode) juce::ToggleButton::mouseUp (e); }
    void paintOverChildren (juce::Graphics& g) override { paintLearnOverlay (g, getLocalBounds().toFloat()); }
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

class LearnCombo : public juce::ComboBox, public MidiLearnable
{
public:
    LearnCombo (UiContext& c, int paramIndex, juce::Colour accent);
    void mouseDown (const juce::MouseEvent& e) override { if (! handleLearnMouse (e, this)) juce::ComboBox::mouseDown (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && ! ctx.learnMode) juce::ComboBox::mouseUp (e); }
    void paintOverChildren (juce::Graphics& g) override { paintLearnOverlay (g, getLocalBounds().toFloat()); }
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

// Panel with title + accent; children are laid out by the owner.
class Section : public juce::Component
{
public:
    Section (const juce::String& t, juce::Colour a) : title (t), accent (a) { setInterceptsMouseClicks (false, true); }
    void paint (juce::Graphics& g) override { drawPanel (g, getLocalBounds().toFloat(), title, accent); }
    juce::Rectangle<int> content() const { return getLocalBounds().reduced (8, 0).withTrimmedTop (24).withTrimmedBottom (6); }
    juce::String title;
    juce::Colour accent;
};

// Small LCD status strip
class InfoStrip : public juce::Component
{
public:
    InfoStrip (juce::Colour c, std::function<juce::String()> fn) : colour (c), textFn (std::move (fn)) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        drawScreen (g, r, 3.0f);
        g.setColour (colour);
        g.setFont (screenFont (11.0f));
        g.drawText (textFn ? textFn() : juce::String(), r.reduced (8.0f, 0.0f), juce::Justification::centredLeft, true);
    }
private:
    juce::Colour colour;
    std::function<juce::String()> textFn;
};

// Lay components left to right, equally spaced, inside r.
void layoutRow (juce::Rectangle<int> r, std::initializer_list<juce::Component*> comps);

// Default value formatter derived from the parameter spec.
std::function<juce::String (float)> defaultFormatter (int paramIndex);
} // namespace bbui
