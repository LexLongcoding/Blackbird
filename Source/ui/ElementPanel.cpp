// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "ElementPanel.h"

namespace bbui
{
using namespace bb;

ElementPanel::ElementPanel (UiContext& c, int e)
    : ctx (c), element (e), accent (col::element (e)),
      engine (c, ep (e, E_ENGINE), col::element (e)),
      level (c, ep (e, E_LEVEL), "Level", col::element (e)),
      pan (c, ep (e, E_PAN), "Pan", col::element (e)),
      coarse (c, ep (e, E_COARSE), "Coarse", col::element (e)),
      fine (c, ep (e, E_FINE), "Fine", col::element (e)),
      att (c, ep (e, E_ATT), "Attack", col::element (e)),
      dec (c, ep (e, E_DEC), "Decay", col::element (e)),
      sus (c, ep (e, E_SUS), "Sustain", col::element (e)),
      rel (c, ep (e, E_REL), "Release", col::element (e))
{
    addAndMakeVisible (engine);
    for (int i = 0; i < 4; ++i)
    {
        macros[i] = std::make_unique<Knob> (c, ep (e, E_P1 + i), "P" + juce::String (i + 1), accent);
        addAndMakeVisible (*macros[i]);
    }
    for (auto* k : { &level, &pan, &coarse, &fine, &att, &dec, &sus, &rel }) addAndMakeVisible (*k);
    pan.formatter = [] (float v) {
        if (std::abs (v) < 0.01f) return juce::String ("C");
        return (v < 0 ? "L" : "R") + juce::String (juce::roundToInt (std::abs (v) * 100.0f));
    };

    loadButton.setColour (juce::TextButton::textColourOnId, accent);
    loadButton.setTooltip ("Load a sample (wav/aiff/flac). You can also drag a file onto this panel.");
    loadButton.onClick = [this] { chooseFile(); };
    clearButton.onClick = [this] { ctx.proc.clearSample (element); refresh(); };
    addChildComponent (loadButton);
    addChildComponent (clearButton);
    refresh();
}

void ElementPanel::updateEngineLabels()
{
    for (int i = 0; i < 4; ++i)
    {
        macros[i]->setLabel (engineParamLabel (lastEngine, i));
        const int eng = lastEngine;
        macros[i]->formatter = [eng, i] (float v) { return juce::String (engineParamText (eng, i, v)); };
    }
    const bool isSample = lastEngine == ENG_SAMPLE;
    loadButton.setVisible (isSample);
    clearButton.setVisible (isSample && sampleName.isNotEmpty());
    repaint();
}

void ElementPanel::refresh()
{
    auto* p = ctx.proc.param (ep (element, E_ENGINE));
    const int eng = juce::roundToInt (p->convertFrom0to1 (p->getValue()));
    auto name = ctx.proc.getSampleName (element);
    if (eng != lastEngine || name != sampleName)
    {
        lastEngine = eng;
        sampleName = name;
        updateEngineLabels();
    }
    // keep learn overlays alive
    if (ctx.learnMode || ctx.proc.getLearningParam() >= 0) repaint();
}

void ElementPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawPanel (g, r, {}, accent);
    // letter badge
    auto head = r.removeFromTop (34.0f).reduced (10.0f, 6.0f);
    auto badge = head.removeFromLeft (24.0f);
    g.setColour (accent.withAlpha (0.15f));
    g.fillRoundedRectangle (badge, 4.0f);
    g.setColour (accent);
    g.drawRoundedRectangle (badge, 4.0f, 1.2f);
    static const char* letters[] = { "A", "B", "C", "D" };
    drawGlowText (g, letters[element], badge, accent, juce::Justification::centred, uiFont (15.0f, true));

    // sample name screen
    if (lastEngine == ENG_SAMPLE)
    {
        auto sr = juce::Rectangle<float> ((float) loadButton.getRight() + 6.0f, head.getY(),
                                          r.getRight() - 10.0f - (float) loadButton.getRight() - 6.0f - (clearButton.isVisible() ? 26.0f : 0.0f),
                                          head.getHeight());
        drawScreen (g, sr, 3.0f);
        g.setColour (sampleName.isEmpty() ? col::textDim : accent);
        g.setFont (screenFont (11.5f));
        g.drawText (sampleName.isEmpty() ? juce::String ("drop a sample here") : sampleName, sr.reduced (6.0f, 0.0f),
                    juce::Justification::centredLeft, true);
    }

    // row captions
    auto body = getLocalBounds().withTrimmedTop (36).reduced (8, 4);
    g.setColour (col::panelEdge);
    g.drawHorizontalLine (body.getY() + body.getHeight() / 2, (float) body.getX() + 4.0f, (float) body.getRight() - 4.0f);

    if (dragHover)
    {
        g.setColour (accent.withAlpha (0.12f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (2.0f), 6.0f);
        g.setColour (accent);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (2.0f), 6.0f, 2.0f);
    }
}

void ElementPanel::resized()
{
    auto r = getLocalBounds();
    auto head = r.removeFromTop (34).reduced (10, 6);
    head.removeFromLeft (30);
    engine.setBounds (head.removeFromLeft (150));
    head.removeFromLeft (6);
    loadButton.setBounds (head.removeFromLeft (48));
    clearButton.setBounds (head.removeFromRight (22));

    auto body = r.reduced (8, 4);
    auto row1 = body.removeFromTop (body.getHeight() / 2).reduced (0, 2);
    auto row2 = body.reduced (0, 2);
    layoutRow (row1, { macros[0].get(), macros[1].get(), macros[2].get(), macros[3].get(), &level, &pan });
    layoutRow (row2, { &coarse, &fine, &att, &dec, &sus, &rel });
}

bool ElementPanel::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (ctx.proc.formatManager.findFormatForFileExtension (juce::File (f).getFileExtension()) != nullptr) return true;
    return false;
}

void ElementPanel::filesDropped (const juce::StringArray& files, int, int)
{
    dragHover = false;
    if (! files.isEmpty()) loadFile (juce::File (files[0]));
    repaint();
}

void ElementPanel::loadFile (const juce::File& f)
{
    if (ctx.proc.loadSample (element, f))
    {
        // switch this element to the Sample engine automatically
        auto* p = ctx.proc.param (ep (element, E_ENGINE));
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) ENG_SAMPLE));
        p->endChangeGesture();
    }
    refresh();
}

void ElementPanel::chooseFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Load sample for element " + juce::String::charToString ((juce::juce_wchar) ('A' + element)),
                                                   juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                   ctx.proc.formatManager.getWildcardForAllFormats());
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc) {
                              auto f = fc.getResult();
                              if (f.existsAsFile()) loadFile (f);
                          });
}
} // namespace bbui
