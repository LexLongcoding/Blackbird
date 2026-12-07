// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <JuceHeader.h>

namespace bbui
{
// Palette pulled from the night-skyline photo: black enclosure, navy "night" screens,
// and the tower lights (cyan crown, magenta/rainbow pyramid, green crown, amber windows, red bridge lights).
namespace col
{
    const juce::Colour enclosure  { 0xff050506 };
    const juce::Colour panel      { 0xff0b0c11 };
    const juce::Colour panelHi    { 0xff12141b };
    const juce::Colour panelEdge  { 0xff1d212c };
    const juce::Colour text       { 0xffd9e1ee };
    const juce::Colour textDim    { 0xff7d879a };
    const juce::Colour screenTop  { 0xff040820 };
    const juce::Colour screenBot  { 0xff0b1440 };
    const juce::Colour screenEdge { 0xff1a2a6a };
    const juce::Colour cyan       { 0xff2ad6ff };
    const juce::Colour magenta    { 0xffff4fa6 };
    const juce::Colour amber      { 0xffffb648 };
    const juce::Colour green      { 0xff3df28f };
    const juce::Colour violet     { 0xff8f6dff };
    const juce::Colour red        { 0xffff4a3c };
    const juce::Colour orange     { 0xffff8a24 };
    const juce::Colour gold       { 0xffffd97e };
    const juce::Colour knobBody   { 0xff16181f };

    inline juce::Colour element (int i)
    {
        static const juce::Colour c[4] = { cyan, magenta, amber, green };
        return c[i & 3];
    }
}

juce::Font uiFont (float height, bool bold = false);
juce::Font screenFont (float height);

void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, juce::Colour accent);
void drawScreen (juce::Graphics& g, juce::Rectangle<float> r, float corner = 4.0f);
void drawLed (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float brightness);
void drawGlowText (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Colour c,
                   juce::Justification j, const juce::Font& f);
void drawReflectionStrip (juce::Graphics& g, juce::Rectangle<float> r); // river-reflection colour streaks

class BlackbirdLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BlackbirdLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle,
                           float endAngle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    juce::Font getPopupMenuFont() override;
};
} // namespace bbui
