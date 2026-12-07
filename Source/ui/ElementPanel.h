// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "Widgets.h"

namespace bbui
{
// One vector element (A-D): engine dropdown, engine macros, tuning, level/pan and its own envelope.
class ElementPanel : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    ElementPanel (UiContext& c, int element);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh(); // poll engine changes / sample name (editor timer)

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragHover = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragHover = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override;

private:
    void loadFile (const juce::File& f);
    void chooseFile();
    void updateEngineLabels();

    UiContext& ctx;
    const int element;
    const juce::Colour accent;
    LearnCombo engine;
    juce::TextButton loadButton { "LOAD" }, clearButton { "X" };
    std::unique_ptr<Knob> macros[4];
    Knob level, pan, coarse, fine, att, dec, sus, rel;
    int lastEngine = -1;
    juce::String sampleName;
    bool dragHover = false;
    std::unique_ptr<juce::FileChooser> chooser;
};
} // namespace bbui
