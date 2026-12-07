// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "VectorPad.h"

namespace bbui
{
VectorPad::VectorPad (UiContext& c) : ctx (c) {}

void VectorPad::weights (float x, float y, float w[4])
{
    float a = juce::jlimit (0.0f, 1.0f, (x + y + 1.0f) * 0.5f);
    float b = juce::jlimit (0.0f, 1.0f, (x - y + 1.0f) * 0.5f);
    w[0] = std::sqrt ((1 - a) * (1 - b)); w[1] = std::sqrt (a * (1 - b));
    w[2] = std::sqrt (a * b);             w[3] = std::sqrt ((1 - a) * b);
}

juce::Rectangle<float> VectorPad::padArea() const
{
    auto r = getLocalBounds().toFloat().reduced (6.0f);
    float s = juce::jmin (r.getWidth(), r.getHeight());
    return r.withSizeKeepingCentre (s, s);
}

juce::Point<float> VectorPad::toScreen (float x, float y) const
{
    auto r = padArea().reduced (22.0f);
    return { r.getCentreX() + x * r.getWidth() * 0.5f, r.getCentreY() - y * r.getHeight() * 0.5f };
}

juce::Point<float> VectorPad::fromScreen (juce::Point<float> p) const
{
    auto r = padArea().reduced (22.0f);
    return { juce::jlimit (-1.0f, 1.0f, (p.x - r.getCentreX()) / (r.getWidth() * 0.5f)),
             juce::jlimit (-1.0f, 1.0f, -(p.y - r.getCentreY()) / (r.getHeight() * 0.5f)) };
}

float VectorPad::paramValue (int idx) const
{
    auto* p = ctx.proc.param (idx);
    return p->convertFrom0to1 (p->getValue());
}

void VectorPad::setParam (int idx, float v)
{
    auto* p = ctx.proc.param (idx);
    p->setValueNotifyingHost (p->convertTo0to1 (v));
}

void VectorPad::tick()
{
    liveX = ctx.proc.synth.dispVecX.load();
    liveY = ctx.proc.synth.dispVecY.load();
    trail.push_back ({ liveX, liveY });
    while (trail.size() > 48) trail.pop_front();
    repaint();
}

void VectorPad::paint (juce::Graphics& g)
{
    auto area = padArea();
    drawScreen (g, area, 8.0f);
    auto inner = area.reduced (22.0f);

    // grid
    g.setColour (col::screenEdge.withAlpha (0.35f));
    for (int i = 1; i < 8; ++i)
    {
        float t = (float) i / 8.0f;
        g.drawVerticalLine ((int) (inner.getX() + inner.getWidth() * t), inner.getY(), inner.getBottom());
        g.drawHorizontalLine ((int) (inner.getY() + inner.getHeight() * t), inner.getX(), inner.getRight());
    }

    // diamond
    const juce::Point<float> corners[4] = { toScreen (-1, 0), toScreen (0, 1), toScreen (1, 0), toScreen (0, -1) };
    juce::Path dia;
    dia.startNewSubPath (corners[0]);
    for (int i = 1; i < 4; ++i) dia.lineTo (corners[i]);
    dia.closeSubPath();
    g.setColour (col::cyan.withAlpha (0.05f));
    g.fillPath (dia);
    g.setColour (col::cyan.withAlpha (0.35f));
    g.strokePath (dia, juce::PathStrokeType (1.2f));
    g.setColour (col::cyan.withAlpha (0.12f));
    g.drawLine ({ corners[0], corners[2] }, 1.0f);
    g.drawLine ({ corners[1], corners[3] }, 1.0f);

    // live mix weights
    float w[4];
    weights (liveX, liveY, w);
    static const char* letters[] = { "A", "B", "C", "D" };
    for (int i = 0; i < 4; ++i)
    {
        auto c = col::element (i);
        float pw = w[i] * w[i]; // power share
        auto cp = corners[i];
        g.setColour (c.withAlpha (0.10f + 0.5f * pw));
        g.fillEllipse (juce::Rectangle<float> (22.0f + 40.0f * pw, 22.0f + 40.0f * pw).withCentre (cp));
        drawLed (g, juce::Rectangle<float> (9.0f, 9.0f).withCentre (cp), c, 0.3f + 0.7f * pw);
        auto lr = juce::Rectangle<float> (40.0f, 16.0f).withCentre (cp + juce::Point<float> (i == 0 ? -1.0f : (i == 2 ? 1.0f : 0.0f),
                                                                                          i == 1 ? -1.0f : (i == 3 ? 1.0f : 0.0f)) * 15.0f);
        drawGlowText (g, letters[i], lr, c, juce::Justification::centred, uiFont (14.0f, true));
    }

    // vector envelope path
    const bool venvOn = paramValue (bb::P_VENV_ON) > 0.5f;
    const float jx = paramValue (bb::P_VEC_X), jy = paramValue (bb::P_VEC_Y);
    if (venvOn)
    {
        juce::Path ep;
        for (int i = 0; i < 5; ++i)
        {
            auto pt = toScreen (juce::jlimit (-1.0f, 1.0f, jx + paramValue (bb::P_VENV_X0 + i)),
                                juce::jlimit (-1.0f, 1.0f, jy + paramValue (bb::P_VENV_Y0 + i)));
            if (i == 0) ep.startNewSubPath (pt); else ep.lineTo (pt);
        }
        juce::Path dashed;
        const float dashes[] = { 4.0f, 4.0f };
        juce::PathStrokeType (1.2f).createDashedStroke (dashed, ep, dashes, 2);
        g.setColour (col::gold.withAlpha (0.6f));
        g.fillPath (dashed);
        for (int i = 0; i < 5; ++i)
        {
            auto pt = toScreen (juce::jlimit (-1.0f, 1.0f, jx + paramValue (bb::P_VENV_X0 + i)),
                                juce::jlimit (-1.0f, 1.0f, jy + paramValue (bb::P_VENV_Y0 + i)));
            auto r = juce::Rectangle<float> (15.0f, 15.0f).withCentre (pt);
            g.setColour (col::screenTop);
            g.fillEllipse (r);
            g.setColour (dragging == i + 1 ? col::text : col::gold);
            g.drawEllipse (r, 1.3f);
            g.setFont (uiFont (9.5f, true));
            g.drawText (juce::String (i), r, juce::Justification::centred, false);
        }
    }

    // light trail (river-reflection colours = live element mix)
    for (size_t i = 1; i < trail.size(); ++i)
    {
        float tw[4];
        weights (trail[i].x, trail[i].y, tw);
        juce::Colour c = col::element (0).withAlpha (1.0f);
        float r_ = 0, g_ = 0, b_ = 0, sum = 0;
        for (int k = 0; k < 4; ++k)
        {
            float p = tw[k] * tw[k];
            auto ck = col::element (k);
            r_ += ck.getFloatRed() * p; g_ += ck.getFloatGreen() * p; b_ += ck.getFloatBlue() * p; sum += p;
        }
        if (sum > 0) c = juce::Colour::fromFloatRGBA (r_ / sum, g_ / sum, b_ / sum, 1.0f);
        float a = (float) i / (float) trail.size();
        g.setColour (c.withAlpha (a * 0.7f));
        g.drawLine ({ toScreen (trail[i - 1].x, trail[i - 1].y), toScreen (trail[i].x, trail[i].y) }, 1.0f + 2.5f * a);
    }

    // joystick handle (crosshair ring)
    auto jp = toScreen (jx, jy);
    g.setColour (col::text.withAlpha (0.35f));
    g.drawEllipse (juce::Rectangle<float> (26.0f, 26.0f).withCentre (jp), 1.0f);
    g.drawLine (jp.x - 18.0f, jp.y, jp.x - 8.0f, jp.y, 1.0f);
    g.drawLine (jp.x + 8.0f, jp.y, jp.x + 18.0f, jp.y, 1.0f);
    g.drawLine (jp.x, jp.y - 18.0f, jp.x, jp.y - 8.0f, 1.0f);
    g.drawLine (jp.x, jp.y + 8.0f, jp.x, jp.y + 18.0f, 1.0f);

    // cursor: glowing diamond reticle at the live vector position
    auto lp = toScreen (liveX, liveY);
    float lvl = juce::jlimit (0.0f, 1.0f, ctx.proc.synth.dispLevel.load() * 2.5f);
    float mixR = 0, mixG = 0, mixB = 0;
    for (int k = 0; k < 4; ++k)
    {
        float pk = w[k] * w[k]; auto ck = col::element (k);
        mixR += ck.getFloatRed() * pk; mixG += ck.getFloatGreen() * pk; mixB += ck.getFloatBlue() * pk;
    }
    auto mixC = juce::Colour::fromFloatRGBA (mixR, mixG, mixB, 1.0f).withMultipliedSaturation (1.2f).withMultipliedBrightness (1.15f);
    float rad = 9.0f + 3.0f * lvl;
    juce::ColourGradient glow (mixC.withAlpha (0.55f), lp.x, lp.y, mixC.withAlpha (0.0f), lp.x + rad * 3.2f, lp.y, true);
    g.setGradientFill (glow);
    g.fillEllipse (juce::Rectangle<float> (rad * 6.4f, rad * 6.4f).withCentre (lp));
    juce::Path dm;
    dm.startNewSubPath (lp.x - rad, lp.y); dm.lineTo (lp.x, lp.y - rad); dm.lineTo (lp.x + rad, lp.y); dm.lineTo (lp.x, lp.y + rad); dm.closeSubPath();
    g.setColour (mixC.withAlpha (0.25f));
    g.fillPath (dm);
    g.setColour (mixC);
    g.strokePath (dm, juce::PathStrokeType (2.0f));
    g.setColour (juce::Colours::white);
    g.fillEllipse (juce::Rectangle<float> (4.5f, 4.5f).withCentre (lp));

    // readout
    g.setColour (col::cyan.withAlpha (0.75f));
    g.setFont (screenFont (10.5f));
    auto rr = area.reduced (8.0f, 5.0f);
    g.drawText ("X " + juce::String (liveX, 2) + "  Y " + juce::String (liveY, 2), rr, juce::Justification::topLeft, false);
    juce::String mix;
    for (int i = 0; i < 4; ++i) mix << letters[i] << juce::String (juce::roundToInt (w[i] * w[i] * 100.0f)).paddedLeft ('0', 2) << " ";
    g.drawText (mix.trim(), rr, juce::Justification::bottomLeft, false);
    if (venvOn) { g.setColour (col::gold.withAlpha (0.8f)); g.drawText ("VECTOR ENV", rr, juce::Justification::topRight, false); }
}

void VectorPad::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showLearnMenu(); return; }
    if (ctx.learnMode) { showLearnMenu(); return; }
    dragging = 0;
    if (paramValue (bb::P_VENV_ON) > 0.5f)
    {
        const float jx = paramValue (bb::P_VEC_X), jy = paramValue (bb::P_VEC_Y);
        for (int i = 4; i >= 0; --i)
        {
            auto pt = toScreen (juce::jlimit (-1.0f, 1.0f, jx + paramValue (bb::P_VENV_X0 + i)),
                                juce::jlimit (-1.0f, 1.0f, jy + paramValue (bb::P_VENV_Y0 + i)));
            if (pt.getDistanceFrom (e.position) < 10.0f) { dragging = i + 1; break; }
        }
    }
    if (dragging == 0)
    {
        ctx.proc.param (bb::P_VEC_X)->beginChangeGesture();
        ctx.proc.param (bb::P_VEC_Y)->beginChangeGesture();
    }
    else
    {
        ctx.proc.param (bb::P_VENV_X0 + dragging - 1)->beginChangeGesture();
        ctx.proc.param (bb::P_VENV_Y0 + dragging - 1)->beginChangeGesture();
    }
    mouseDrag (e);
}

void VectorPad::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    auto v = fromScreen (e.position);
    if (dragging == 0) { setParam (bb::P_VEC_X, v.x); setParam (bb::P_VEC_Y, v.y); }
    else
    {
        const float jx = paramValue (bb::P_VEC_X), jy = paramValue (bb::P_VEC_Y);
        setParam (bb::P_VENV_X0 + dragging - 1, juce::jlimit (-1.0f, 1.0f, v.x - jx));
        setParam (bb::P_VENV_Y0 + dragging - 1, juce::jlimit (-1.0f, 1.0f, v.y - jy));
    }
    repaint();
}

void VectorPad::mouseUp (const juce::MouseEvent&)
{
    if (dragging == 0)
    {
        ctx.proc.param (bb::P_VEC_X)->endChangeGesture();
        ctx.proc.param (bb::P_VEC_Y)->endChangeGesture();
    }
    else if (dragging > 0)
    {
        ctx.proc.param (bb::P_VENV_X0 + dragging - 1)->endChangeGesture();
        ctx.proc.param (bb::P_VENV_Y0 + dragging - 1)->endChangeGesture();
    }
    dragging = -1;
}

void VectorPad::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || ctx.learnMode) return;
    setParam (bb::P_VEC_X, 0.0f);
    setParam (bb::P_VEC_Y, 0.0f);
}

void VectorPad::showLearnMenu()
{
    auto& proc = ctx.proc;
    juce::PopupMenu m;
    m.addSectionHeader ("Vector Joystick");
    int ccx = proc.getCCForParam (bb::P_VEC_X), ccy = proc.getCCForParam (bb::P_VEC_Y);
    m.addItem (1, "MIDI Learn X" + (ccx >= 0 ? " (CC " + juce::String (ccx) + ")" : juce::String()));
    m.addItem (2, "MIDI Learn Y" + (ccy >= 0 ? " (CC " + juce::String (ccy) + ")" : juce::String()));
    m.addItem (3, "Clear MIDI X", ccx >= 0);
    m.addItem (4, "Clear MIDI Y", ccy >= 0);
    m.addSeparator();
    m.addItem (5, "Centre joystick");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r) {
        auto& pr = ctx.proc;
        if (r == 1) pr.startMidiLearn (bb::P_VEC_X);
        else if (r == 2) pr.startMidiLearn (bb::P_VEC_Y);
        else if (r == 3) pr.clearMidiMapping (bb::P_VEC_X);
        else if (r == 4) pr.clearMidiMapping (bb::P_VEC_Y);
        else if (r == 5) { setParam (bb::P_VEC_X, 0.0f); setParam (bb::P_VEC_Y, 0.0f); }
    });
}
} // namespace bbui
