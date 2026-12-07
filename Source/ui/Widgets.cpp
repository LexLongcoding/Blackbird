// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Widgets.h"

namespace bbui
{
bool MidiLearnable::handleLearnMouse (const juce::MouseEvent& e, juce::Component* owner)
{
    auto& proc = ctx.proc;
    if (ctx.learnMode && ! e.mods.isPopupMenu())
    {
        proc.startMidiLearn (paramIndex);
        if (owner) owner->repaint();
        return true;
    }
    if (! e.mods.isPopupMenu()) return false;

    const int cc = proc.getCCForParam (paramIndex);
    const bool learning = proc.getLearningParam() == paramIndex;
    juce::PopupMenu m;
    m.addSectionHeader (juce::String (bb::paramSpecs()[(size_t) paramIndex].name));
    if (learning) m.addItem (2, "Cancel MIDI Learn");
    else m.addItem (1, "MIDI Learn");
    m.addItem (3, cc >= 0 ? "Clear MIDI (CC " + juce::String (cc) + ")" : juce::String ("Clear MIDI"), cc >= 0);
    m.addSeparator();
    m.addItem (4, "Reset to default");
    juce::Component::SafePointer<juce::Component> safe (owner);
    auto* pctx = &ctx;
    const int idx = paramIndex;
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (owner), [safe, pctx, idx] (int r) {
        auto& pr = pctx->proc;
        if (r == 1) pr.startMidiLearn (idx);
        else if (r == 2) pr.cancelMidiLearn();
        else if (r == 3) pr.clearMidiMapping (idx);
        else if (r == 4)
        {
            if (auto* p = pr.param (idx))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (p->getDefaultValue());
                p->endChangeGesture();
            }
        }
        if (safe != nullptr) safe->repaint();
    });
    return true;
}

void MidiLearnable::paintLearnOverlay (juce::Graphics& g, juce::Rectangle<float> r)
{
    auto& proc = ctx.proc;
    const bool learning = proc.getLearningParam() == paramIndex;
    if (learning)
    {
        float pulse = 0.5f + 0.5f * std::sin ((float) juce::Time::getMillisecondCounter() * 0.012f);
        g.setColour (col::magenta.withAlpha (0.35f + 0.6f * pulse));
        g.drawRoundedRectangle (r.reduced (1.0f), 4.0f, 2.0f);
    }
    if (ctx.learnMode)
    {
        const int cc = proc.getCCForParam (paramIndex);
        if (! learning)
        {
            g.setColour (col::magenta.withAlpha (0.25f));
            g.drawRoundedRectangle (r.reduced (1.0f), 4.0f, 1.0f);
        }
        if (cc >= 0)
        {
            auto badge = juce::Rectangle<float> (r.getRight() - 34.0f, r.getY() + 1.0f, 33.0f, 13.0f);
            g.setColour (col::magenta.withAlpha (0.9f));
            g.fillRoundedRectangle (badge, 3.0f);
            g.setColour (juce::Colours::black);
            g.setFont (uiFont (9.5f, true));
            g.drawText ("CC" + juce::String (cc), badge, juce::Justification::centred, false);
        }
    }
}

// ===================================================================
Knob::Knob (UiContext& c, int paramIndex, const juce::String& l, juce::Colour accent)
    : slider (c, paramIndex), label (l), ctx (c), index (paramIndex)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setMouseDragSensitivity (220);
    slider.setVelocityBasedMode (false);
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);
    const auto& spec = bb::paramSpecs()[(size_t) paramIndex];
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (c.proc.apvts, juce::String (spec.id), slider);
    slider.setDoubleClickReturnValue (true, spec.def);
    slider.onValueChange = [this] { repaint(); };
    formatter = defaultFormatter (paramIndex);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (16);
    slider.setBounds (r);
}

void Knob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().removeFromBottom (16.0f);
    const bool active = slider.isMouseOverOrDragging();
    if (active && formatter)
    {
        g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
        g.setFont (screenFont (11.0f));
        g.drawText (formatter ((float) slider.getValue()), r, juce::Justification::centred, false);
    }
    else
    {
        g.setColour (col::textDim);
        g.setFont (uiFont (10.5f, true));
        g.drawText (label.toUpperCase(), r, juce::Justification::centred, false);
    }
}

void Knob::paintOverChildren (juce::Graphics& g) { slider.paintLearnOverlay (g, getLocalBounds().toFloat()); }

// ===================================================================
LearnToggle::LearnToggle (UiContext& c, int paramIndex, const juce::String& text, juce::Colour accent)
    : MidiLearnable (c, paramIndex)
{
    setButtonText (text);
    setColour (juce::ToggleButton::tickColourId, accent);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        c.proc.apvts, juce::String (bb::paramSpecs()[(size_t) paramIndex].id), *this);
}

LearnCombo::LearnCombo (UiContext& c, int paramIndex, juce::Colour accent) : MidiLearnable (c, paramIndex)
{
    const auto& spec = bb::paramSpecs()[(size_t) paramIndex];
    int id = 1;
    for (auto& ch : spec.choices) addItem (juce::String (ch), id++);
    setColour (juce::ComboBox::textColourId, accent);
    setColour (juce::ComboBox::arrowColourId, accent);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (c.proc.apvts, juce::String (spec.id), *this);
}

void layoutRow (juce::Rectangle<int> r, std::initializer_list<juce::Component*> comps)
{
    const int n = (int) comps.size();
    if (n == 0) return;
    const int w = r.getWidth() / n;
    int i = 0;
    for (auto* c : comps)
    {
        if (c != nullptr) c->setBounds (r.getX() + i * w, r.getY(), w, r.getHeight());
        ++i;
    }
}

std::function<juce::String (float)> defaultFormatter (int paramIndex)
{
    const auto spec = bb::paramSpecs()[(size_t) paramIndex];
    return [spec] (float v) -> juce::String {
        if (spec.kind == bb::Kind::Choice)
        {
            int i = juce::jlimit (0, (int) spec.choices.size() - 1, (int) std::lround (v));
            return juce::String (spec.choices[(size_t) i]);
        }
        const juce::String u = juce::String (spec.unit);
        if (u == "Hz") return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz" : juce::String (v, v < 10.0f ? 2 : 0) + " Hz";
        if (u == "s") return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s";
        if (u == "ms") return juce::String (juce::roundToInt (v)) + " ms";
        if (u == "dB") return v <= -47.9f ? juce::String ("-inf dB") : juce::String (v, 1) + " dB";
        if (u == "st") return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " st";
        if (u == "ct") return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " ct";
        if (u == "bpm") return juce::String (juce::roundToInt (v)) + " bpm";
        if (spec.kind == bb::Kind::Int) return juce::String (juce::roundToInt (v));
        if (spec.min < 0.0f) return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v * 100.0f)) + "%";
        return juce::String (juce::roundToInt ((v - spec.min) / (spec.max - spec.min) * 100.0f)) + "%";
    };
}
} // namespace bbui
