// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Theme.h"

namespace bbui
{
juce::Font uiFont (float h, bool bold)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}

juce::Font screenFont (float h)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, juce::Font::plain));
}

void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, juce::Colour accent)
{
    juce::ColourGradient bg (col::panelHi, r.getX(), r.getY(), col::panel, r.getX(), r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    if (title.isNotEmpty())
    {
        auto head = r.removeFromTop (22.0f).reduced (10.0f, 0.0f);
        // accent tick + glow
        auto tick = head.removeFromLeft (3.0f).withSizeKeepingCentre (3.0f, 11.0f);
        g.setColour (accent.withAlpha (0.25f));
        g.fillRoundedRectangle (tick.expanded (2.0f), 2.0f);
        g.setColour (accent);
        g.fillRoundedRectangle (tick, 1.5f);
        head.removeFromLeft (7.0f);
        g.setColour (col::text.withAlpha (0.85f));
        g.setFont (uiFont (11.5f, true));
        g.drawText (title.toUpperCase(), head, juce::Justification::centredLeft, false);
    }
}

void drawScreen (juce::Graphics& g, juce::Rectangle<float> r, float corner)
{
    juce::ColourGradient bg (col::screenTop, r.getX(), r.getY(), col::screenBot, r.getX(), r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, corner);
    // subtle scanlines
    g.setColour (juce::Colours::white.withAlpha (0.018f));
    for (float y = r.getY() + 2.0f; y < r.getBottom(); y += 3.0f) g.drawHorizontalLine ((int) y, r.getX() + 2.0f, r.getRight() - 2.0f);
    g.setColour (col::screenEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (r.expanded (1.0f), corner + 1.0f, 1.0f);
}

void drawLed (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float b)
{
    b = juce::jlimit (0.0f, 1.0f, b);
    if (b > 0.02f)
    {
        juce::ColourGradient glow (c.withAlpha (0.55f * b), r.getCentreX(), r.getCentreY(),
                                   c.withAlpha (0.0f), r.getCentreX() + r.getWidth() * 1.4f, r.getCentreY(), true);
        g.setGradientFill (glow);
        g.fillEllipse (r.expanded (r.getWidth() * 1.2f));
    }
    g.setColour (juce::Colour (0xff0d0e12));
    g.fillEllipse (r);
    g.setColour (c.withMultipliedBrightness (0.25f + 0.75f * b).withAlpha (0.35f + 0.65f * b));
    g.fillEllipse (r.reduced (1.0f));
    g.setColour (juce::Colours::white.withAlpha (0.35f * b));
    g.fillEllipse (r.reduced (r.getWidth() * 0.32f).translated (-r.getWidth() * 0.08f, -r.getHeight() * 0.08f));
}

void drawGlowText (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Colour c,
                   juce::Justification j, const juce::Font& f)
{
    g.setFont (f);
    g.setColour (c.withAlpha (0.22f));
    g.drawText (t, r.translated (0.0f, 0.6f), j, false);
    g.drawText (t, r.translated (0.6f, 0.0f), j, false);
    g.drawText (t, r.translated (-0.6f, 0.0f), j, false);
    g.setColour (c);
    g.drawText (t, r, j, false);
}

void drawReflectionStrip (juce::Graphics& g, juce::Rectangle<float> r)
{
    // vertical light streaks like the city reflected on the river
    static const juce::Colour cs[] = { col::amber, col::magenta, col::cyan, col::gold, col::red, col::green,
                                       col::amber, col::violet, col::cyan, col::orange, col::magenta, col::amber };
    juce::Random rnd (1984);
    float x = r.getX();
    int i = 0;
    while (x < r.getRight())
    {
        float w = 2.0f + rnd.nextFloat() * 9.0f;
        auto c = cs[(i++) % 12];
        float a = 0.25f + rnd.nextFloat() * 0.6f;
        juce::ColourGradient gr (c.withAlpha (a), x, r.getY(), c.withAlpha (0.0f), x, r.getBottom(), false);
        g.setGradientFill (gr);
        g.fillRect (juce::Rectangle<float> (x, r.getY(), w, r.getHeight() * (0.5f + 0.5f * rnd.nextFloat())));
        x += w + rnd.nextFloat() * 6.0f;
    }
}

// ===================================================================
BlackbirdLookAndFeel::BlackbirdLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, col::enclosure);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff070a1c));
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::cyan.withAlpha (0.22f));
    setColour (juce::PopupMenu::highlightedTextColourId, col::cyan);
    setColour (juce::PopupMenu::headerTextColourId, col::magenta);
    setColour (juce::ComboBox::textColourId, col::cyan);
    setColour (juce::ComboBox::arrowColourId, col::cyan);
    setColour (juce::ComboBox::backgroundColourId, col::screenTop);
    setColour (juce::ComboBox::outlineColourId, col::screenEdge);
    setColour (juce::TextButton::textColourOffId, col::text);
    setColour (juce::TextButton::textColourOnId, col::cyan);
    setColour (juce::TextButton::buttonColourId, col::panelHi);
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::TextEditor::backgroundColourId, col::screenTop);
    setColour (juce::TextEditor::textColourId, col::cyan);
    setColour (juce::TextEditor::outlineColourId, col::screenEdge);
    setColour (juce::TextEditor::focusedOutlineColourId, col::cyan);
    setColour (juce::AlertWindow::backgroundColourId, col::panel);
    setColour (juce::AlertWindow::textColourId, col::text);
    setColour (juce::AlertWindow::outlineColourId, col::panelEdge);
    setColour (juce::Slider::rotarySliderFillColourId, col::cyan);
    setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xff15171e));
    setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff050506));
    setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff2a2e3a));
    setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, col::cyan.withAlpha (0.25f));
    setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, col::cyan.withAlpha (0.65f));
    setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::black.withAlpha (0.4f));
    setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, col::panelHi);
    setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, col::cyan);
}

void BlackbirdLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                             float a0, float a1, juce::Slider& s)
{
    auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
    auto r = bounds.withSizeKeepingCentre (size, size);
    auto c = r.getCentre();
    float radius = size * 0.5f;
    float ang = a0 + pos * (a1 - a0);
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    float angFrom = bipolar ? (a0 + a1) * 0.5f : a0;

    // track
    juce::Path track;
    track.addCentredArc (c.x, c.y, radius - 2.0f, radius - 2.0f, 0.0f, a0, a1, true);
    g.setColour (juce::Colour (0xff1c1f29));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // value arc with glow
    juce::Path arc;
    arc.addCentredArc (c.x, c.y, radius - 2.0f, radius - 2.0f, 0.0f, juce::jmin (angFrom, ang), juce::jmax (angFrom, ang), true);
    g.setColour (accent.withAlpha (0.18f));
    g.strokePath (arc, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent);
    g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // body
    auto body = r.reduced (size * 0.17f);
    juce::ColourGradient bg (juce::Colour (0xff2a2d37), body.getX(), body.getY(), juce::Colour (0xff0a0b0f),
                             body.getRight(), body.getBottom(), false);
    g.setGradientFill (bg);
    g.fillEllipse (body);
    g.setColour (juce::Colours::black);
    g.drawEllipse (body, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawEllipse (body.reduced (1.5f), 1.0f);

    // pointer
    float pr = body.getWidth() * 0.5f;
    juce::Point<float> p1 (c.x + std::sin (ang) * pr * 0.25f, c.y - std::cos (ang) * pr * 0.25f);
    juce::Point<float> p2 (c.x + std::sin (ang) * pr * 0.82f, c.y - std::cos (ang) * pr * 0.82f);
    g.setColour (accent.withAlpha (0.35f));
    g.drawLine ({ p1, p2 }, 4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.drawLine ({ p1, p2 }, 1.8f);
}

void BlackbirdLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h);
    drawScreen (g, r, 3.0f);
    auto accent = box.findColour (juce::ComboBox::arrowColourId);
    juce::Path tri;
    float ax = (float) w - 11.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (accent.withAlpha (box.isEnabled() ? 0.9f : 0.3f));
    g.fillPath (tri);
}

juce::Font BlackbirdLookAndFeel::getComboBoxFont (juce::ComboBox& b)
{
    return screenFont (juce::jmin (14.0f, (float) b.getHeight() * 0.58f));
}

void BlackbirdLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (4, 0, box.getWidth() - 20, box.getHeight());
    label.setFont (getComboBoxFont (box));
    label.setColour (juce::Label::textColourId, box.findColour (juce::ComboBox::textColourId));
}

void BlackbirdLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat();
    auto accent = b.findColour (juce::ToggleButton::tickColourId);
    const bool on = b.getToggleState();
    if (b.getProperties()["pill"])
    {
        // framed push-button look (used for the delay SYNC switch)
        auto f = r.reduced (0.5f);
        juce::ColourGradient bg (juce::Colour (0xff1a1d26), f.getX(), f.getY(), juce::Colour (0xff0d0f14), f.getX(), f.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (f, 4.0f);
        if (on) { g.setColour (accent.withAlpha (0.2f)); g.fillRoundedRectangle (f, 4.0f); }
        g.setColour (on ? accent : (highlighted ? col::panelEdge.brighter (0.6f) : col::panelEdge.brighter (0.2f)));
        g.drawRoundedRectangle (f, 4.0f, 1.0f);
        auto inner = f.reduced (6.0f, 0.0f);
        drawLed (g, inner.removeFromLeft (9.0f).withSizeKeepingCentre (9.0f, 9.0f), accent, on ? 1.0f : 0.0f);
        g.setColour (on ? col::text : (highlighted ? col::text.withAlpha (0.8f) : col::textDim));
        g.setFont (uiFont (10.5f, true));
        g.drawText (b.getButtonText().toUpperCase(), inner, juce::Justification::centred, false);
        return;
    }
    auto led = r.removeFromLeft (r.getHeight()).withSizeKeepingCentre (11.0f, 11.0f);
    drawLed (g, led, accent, on ? 1.0f : 0.0f);
    g.setColour (on ? col::text : (highlighted ? col::text.withAlpha (0.8f) : col::textDim));
    g.setFont (uiFont (11.0f, true));
    g.drawText (b.getButtonText().toUpperCase(), r.reduced (2.0f, 0.0f), juce::Justification::centredLeft, false);
}

void BlackbirdLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    auto accent = b.findColour (juce::TextButton::textColourOnId);
    juce::ColourGradient bg (juce::Colour (0xff1a1d26), r.getX(), r.getY(), juce::Colour (0xff0d0f14), r.getX(), r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, 3.0f);
    if (b.getToggleState())
    {
        g.setColour (accent.withAlpha (0.18f));
        g.fillRoundedRectangle (r, 3.0f);
    }
    g.setColour (b.getToggleState() ? accent : (highlighted ? col::panelEdge.brighter (0.6f) : col::panelEdge.brighter (0.2f)));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    if (down) { g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillRoundedRectangle (r, 3.0f); }
}

juce::Font BlackbirdLookAndFeel::getTextButtonFont (juce::TextButton&, int h) { return uiFont (juce::jmin (12.0f, (float) h * 0.55f), true); }

void BlackbirdLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
    g.setColour (col::screenEdge);
    g.drawRect (0, 0, w, h, 1);
}

juce::Font BlackbirdLookAndFeel::getPopupMenuFont() { return uiFont (14.0f); }
} // namespace bbui
