// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "Widgets.h"
#include <deque>

namespace bbui
{
// Prophet VS / Wavestation-style vector joystick. A=left, B=top, C=right, D=bottom.
class VectorPad : public juce::Component
{
public:
    explicit VectorPad (UiContext& c);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void tick(); // called by editor timer

    static void weights (float x, float y, float w[4]); // equal-power mix weights

private:
    juce::Rectangle<float> padArea() const;
    juce::Point<float> toScreen (float x, float y) const;
    juce::Point<float> fromScreen (juce::Point<float> p) const;
    float paramValue (int idx) const;
    void setParam (int idx, float realValue);
    void showLearnMenu();

    UiContext& ctx;
    std::deque<juce::Point<float>> trail;
    float liveX = 0.0f, liveY = 0.0f;
    int dragging = -1; // -1 none, 0 joystick, 1..5 vector env point
    juce::Point<float> envGrabOffset;
};
} // namespace bbui
