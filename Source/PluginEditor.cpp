// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"

using namespace bbui;
using namespace bb;

std::unique_ptr<bbui::Knob> BlackbirdRoot::knob (int idx, const juce::String& label, juce::Colour c)
{
    auto k = std::make_unique<Knob> (ctx, idx, label, c);
    addAndMakeVisible (*k);
    return k;
}

BlackbirdRoot::BlackbirdRoot (BlackbirdProcessor& p)
    : proc (p), ctx (p),
      mono (ctx, P_MONO, "Mono", col::amber),
      pad (ctx),
      venvOn (ctx, P_VENV_ON, "Vector Env", col::gold),
      venvLoop (ctx, P_VENV_LOOP, col::gold),
      fltType (ctx, P_FLT_TYPE, col::amber),
      legato (ctx, P_LEGATO, "Legato", col::gold),
      l1Shape (ctx, P_L1_SHAPE, col::violet), l1Dest (ctx, P_L1_DEST, col::violet),
      l2Shape (ctx, P_L2_SHAPE, col::violet), l2Dest (ctx, P_L2_DEST, col::violet),
      l1Sync (ctx, P_L1_SYNC, "Sync", col::violet), l2Sync (ctx, P_L2_SYNC, "Sync", col::violet),
      l1Div (ctx, P_L1_DIV, col::violet), l2Div (ctx, P_L2_DIV, col::violet),
      arpOn (ctx, P_ARP_ON, "On", col::red), arpHold (ctx, P_ARP_HOLD, "Hold", col::red),
      arpMode (ctx, P_ARP_MODE, col::red), arpRate (ctx, P_ARP_RATE, col::red),
      choOn (ctx, P_CHO_ON, "On", col::magenta),
      dlyOn (ctx, P_DLY_ON, "On", col::orange), dlySync (ctx, P_DLY_SYNC, "Sync", col::orange),
      dlyMode (ctx, P_DLY_MODE, col::orange), dlyTime (ctx, P_DLY_TIME, col::orange),
      revOn (ctx, P_REV_ON, "On", col::cyan),
      mwDest (ctx, P_MW_DEST, col::green),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    // sections go in first so they sit behind their controls
    for (auto* s : { &vecSection, &filterSection, &ampSection, &lfoSection, &arpSection,
                     &choSection, &dlySection, &revSection, &wheelSection })
        addAndMakeVisible (*s);

    // ---- top bar
    for (auto* b : { &prevButton, &nextButton, &saveButton, &learnButton }) addAndMakeVisible (*b);
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (1); };
    saveButton.onClick = [this] { savePreset(); };
    learnButton.setClickingTogglesState (true);
    learnButton.setColour (juce::TextButton::textColourOnId, col::magenta);
    learnButton.setTooltip ("MIDI learn mode: click any control, then move a knob on your controller. "
                            "You can also right-click any control.");
    learnButton.onClick = [this] {
        ctx.learnMode = learnButton.getToggleState();
        if (! ctx.learnMode) proc.cancelMidiLearn();
        repaint();
    };
    addAndMakeVisible (mono);
    master = knob (P_MASTER, "Master", col::cyan);

    // ---- elements + vector
    for (int e = 0; e < 4; ++e)
    {
        elements[e] = std::make_unique<ElementPanel> (ctx, e);
        addAndMakeVisible (*elements[e]);
    }
    addAndMakeVisible (pad);
    addAndMakeVisible (venvOn);
    addAndMakeVisible (venvLoop);
    for (int i = 0; i < 4; ++i) venvT[i] = knob (P_VENV_T1 + i, "Time " + juce::String (i + 1), col::gold);

    // ---- filter
    addAndMakeVisible (fltType);
    cutoff = knob (P_CUTOFF, "Cutoff", col::amber);
    reso = knob (P_RESO, "Reso", col::amber);
    drive = knob (P_FLT_DRIVE, "Drive", col::amber);
    fenvAmt = knob (P_FLT_ENV, "Env Amt", col::amber);
    fkey = knob (P_FLT_KEY, "Key Trk", col::amber);
    fvel = knob (P_FLT_VEL, "Velocity", col::amber);
    fA = knob (P_FATT, "Attack", col::amber);
    fD = knob (P_FDEC, "Decay", col::amber);
    fS = knob (P_FSUS, "Sustain", col::amber);
    fR = knob (P_FREL, "Release", col::amber);

    // ---- amp / voice
    aA = knob (P_AATT, "Attack", col::gold);
    aD = knob (P_ADEC, "Decay", col::gold);
    aS = knob (P_ASUS, "Sustain", col::gold);
    aR = knob (P_AREL, "Release", col::gold);
    vel = knob (P_VEL_SENS, "Velocity", col::gold);
    glide = knob (P_GLIDE, "Glide", col::gold);
    pbRange = knob (P_PB_RANGE, "Bend", col::gold);
    addAndMakeVisible (legato);

    // ---- LFOs
    for (auto* c : { &l1Shape, &l1Dest, &l2Shape, &l2Dest }) addAndMakeVisible (*c);
    l1Rate = knob (P_L1_RATE, "Rate", col::violet);
    l1Amt = knob (P_L1_AMT, "Amount", col::violet);
    l2Rate = knob (P_L2_RATE, "Rate", col::violet);
    l2Amt = knob (P_L2_AMT, "Amount", col::violet);
    for (auto* c : std::initializer_list<juce::Component*> { &l1Sync, &l2Sync, &l1Div, &l2Div }) addAndMakeVisible (*c);
    for (auto* t : { &l1Sync, &l2Sync })
    {
        t->getProperties().set ("pill", true);
        t->setTooltip ("SYNC on: the LFO follows the DAW tempo (or the Arp Tempo in standalone) and locks to the bar while the "
                       "DAW plays; pick a note value from the menu.\nSYNC off: the free Rate knob sets the speed in Hz.");
    }
    for (auto* d : { &l1Div, &l2Div }) d->setTooltip ("Tempo-synced LFO rate: one LFO cycle per note value.");

    // ---- arp
    for (auto* c : std::initializer_list<juce::Component*> { &arpOn, &arpHold, &arpMode, &arpRate }) addAndMakeVisible (*c);
    arpOct = knob (P_ARP_OCT, "Octaves", col::red);
    arpGate = knob (P_ARP_GATE, "Gate", col::red);
    arpBpm = knob (P_ARP_BPM, "Tempo", col::red);
    arpBpm->slider.setTooltip ("Internal tempo, used when the host isn't sending one (standalone).");

    // ---- FX
    addAndMakeVisible (choOn);
    choMix = knob (P_CHO_MIX, "Mix", col::magenta);
    choRate = knob (P_CHO_RATE, "Rate", col::magenta);
    choDepth = knob (P_CHO_DEPTH, "Depth", col::magenta);

    for (auto* c : std::initializer_list<juce::Component*> { &dlyOn, &dlySync, &dlyMode, &dlyTime }) addAndMakeVisible (*c);
    dlyMs = knob (P_DLY_MS, "Time", col::orange);
    dlySync.getProperties().set ("pill", true);
    dlySync.setTooltip ("SYNC on: delay time follows the DAW tempo (or the Arp Tempo in standalone) using the note-value menu.\n"
                        "SYNC off: free Time knob in ms. Sweep it while notes ring for tape-speed pitch warping.");
    dlyMs->slider.setTooltip ("Free delay time. Turning it while repeats ring glides the tape speed and bends their pitch.");
    dlyTime.setTooltip ("Tempo-synced delay time (note value).");
    dlyFb = knob (P_DLY_FB, "Feedback", col::orange);
    dlyFb->formatter = [] (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + "%" + (v > 1.0f ? " SELF" : ""); };
    dlyTone = knob (P_DLY_TONE, "Tone", col::orange);
    dlyTone->formatter = [] (float v) {
        if (std::abs (v) < 0.03f) return juce::String ("Flat");
        return (v < 0 ? "Dark " : "Thin ") + juce::String (juce::roundToInt (std::abs (v) * 100.0f));
    };
    dlyDrive = knob (P_DLY_DRIVE, "Drive", col::orange);
    dlyWow = knob (P_DLY_WOW, "Wow", col::orange);
    dlyMix = knob (P_DLY_MIX, "Mix", col::orange);

    addAndMakeVisible (revOn);
    revSize = knob (P_REV_SIZE, "Size", col::cyan);
    revDamp = knob (P_REV_DAMP, "Damp", col::cyan);
    revPre = knob (P_REV_PREDELAY, "Pre-Dly", col::cyan);
    revMod = knob (P_REV_MOD, "Mod", col::cyan);
    revWidth = knob (P_REV_WIDTH, "Width", col::cyan);
    revMix = knob (P_REV_MIX, "Mix", col::cyan);

    addAndMakeVisible (mwDest);
    mwAmt = knob (P_MW_AMT, "Amount", col::green);

    choInfo = std::make_unique<InfoStrip> (col::magenta, [] { return juce::String ("JP-STYLE ENSEMBLE"); });
    dlyInfo = std::make_unique<InfoStrip> (col::orange, [this] {
        auto* sync = proc.param (P_DLY_SYNC);
        auto* fb = proc.param (P_DLY_FB);
        juce::String t = sync->getValue() > 0.5f
            ? proc.param (P_DLY_TIME)->getCurrentValueAsText() + " @ " + juce::String (proc.synth.dispBpm.load(), 1)
                  + (proc.synth.dispHostTempo.load() ? " BPM DAW" : " BPM INT")
            : "FREE " + juce::String (juce::roundToInt (proc.param (P_DLY_MS)->convertFrom0to1 (proc.param (P_DLY_MS)->getValue()))) + " ms";
        return proc.param (P_DLY_MODE)->getCurrentValueAsText().toUpperCase() + "   " + t
               + (fb->convertFrom0to1 (fb->getValue()) > 1.0f ? "   SELF-OSC" : "")
               + "   tape-speed glide / filtered + saturated repeats";
    });
    revInfo = std::make_unique<InfoStrip> (col::cyan, [this] {
        auto* sz = proc.param (P_REV_SIZE);
        float v = sz->convertFrom0to1 (sz->getValue());
        return "MODULATED FDN   DECAY ~" + juce::String (0.5f + v * v * 16.0f, 1) + " s";
    });
    for (auto* i : { choInfo.get(), dlyInfo.get(), revInfo.get() }) addAndMakeVisible (*i);

    keyboard.setKeyWidth (22.0f);
    keyboard.setLowestVisibleKey (36);
    keyboard.setWantsKeyboardFocus (false);
    addAndMakeVisible (keyboard);

    proc.onPresetChanged = [this] { repaint(); };
    setSize (kBaseW, kBaseH);
}

BlackbirdRoot::~BlackbirdRoot() { proc.onPresetChanged = nullptr; }

void BlackbirdRoot::resized()
{
    // ---- top bar
    wordmarkArea = { 20, 8, 290, 56 };
    presetScreen = { 340, 13, 440, 44 };
    prevButton.setBounds (790, 17, 30, 36);
    nextButton.setBounds (824, 17, 30, 36);
    saveButton.setBounds (862, 17, 58, 36);
    learnButton.setBounds (928, 17, 66, 36);
    voiceLedArea = { 1012, 20, 210, 30 };
    mono.setBounds (1232, 22, 78, 26);
    master->setBounds (1312, 4, 62, 64);
    meterArea = { 1384, 12, 40, 48 };

    // ---- middle: A/B left, vector centre, C/D right
    elements[0]->setBounds (16, 80, 440, 196);
    elements[1]->setBounds (16, 284, 440, 196);
    elements[2]->setBounds (984, 80, 440, 196);
    elements[3]->setBounds (984, 284, 440, 196);
    vecSection.setBounds (466, 80, 508, 400);
    {
        auto r = vecSection.getBounds().reduced (8, 0).withTrimmedTop (22);
        pad.setBounds (r.removeFromTop (306));
        auto row = r.reduced (0, 2);
        auto left = row.removeFromLeft (128);
        venvOn.setBounds (left.removeFromTop (26).reduced (4, 2));
        left.removeFromTop (6);
        venvLoop.setBounds (left.removeFromTop (24).reduced (4, 0));
        layoutRow (row, { venvT[0].get(), venvT[1].get(), venvT[2].get(), venvT[3].get() });
    }

    // ---- row 1
    auto twoRows = [] (juce::Rectangle<int> c, std::initializer_list<juce::Component*> r1, std::initializer_list<juce::Component*> r2) {
        auto top = c.removeFromTop (c.getHeight() / 2);
        layoutRow (top, r1);
        layoutRow (c, r2);
    };
    auto headerRight = [] (const Section& s, int w, int offset = 0) {
        return juce::Rectangle<int> (s.getRight() - 10 - w - offset, s.getY() + 3, w, 18);
    };

    filterSection.setBounds (16, 490, 440, 200);
    fltType.setBounds (headerRight (filterSection, 84));
    twoRows (filterSection.getBounds().reduced (8, 0).withTrimmedTop (24).withTrimmedBottom (4),
             { cutoff.get(), reso.get(), drive.get(), fenvAmt.get(), fkey.get(), fvel.get() },
             { fA.get(), fD.get(), fS.get(), fR.get(), nullptr, nullptr });

    ampSection.setBounds (466, 490, 320, 200);
    {
        auto c = ampSection.getBounds().reduced (8, 0).withTrimmedTop (24).withTrimmedBottom (4);
        auto top = c.removeFromTop (c.getHeight() / 2);
        layoutRow (top, { aA.get(), aD.get(), aS.get(), aR.get() });
        auto l = c.removeFromRight (76);
        legato.setBounds (l.withSizeKeepingCentre (76, 24));
        layoutRow (c, { vel.get(), glide.get(), pbRange.get() });
    }

    lfoSection.setBounds (796, 490, 330, 200);
    {
        auto c = lfoSection.getBounds().reduced (8, 0).withTrimmedTop (24).withTrimmedBottom (4);
        auto r1 = c.removeFromTop (c.getHeight() / 2), r2 = c;
        auto place = [] (juce::Rectangle<int> r, juce::ComboBox& shape, juce::ComboBox& dest, juce::Button& sync,
                         juce::ComboBox& div, Knob& rate, Knob& amt) {
            auto left = r.removeFromLeft (150).reduced (18, 0);
            auto stack = left.withSizeKeepingCentre (left.getWidth(), 52);
            shape.setBounds (stack.removeFromTop (23));
            stack.removeFromTop (6);
            dest.setBounds (stack.removeFromTop (23));
            layoutRow (r, { &rate, &amt });
            // rate column: SYNC button on top, then either the note-value menu (synced) or the free Rate knob
            auto rateCol = rate.getBounds();
            sync.setBounds (rateCol.removeFromTop (18).withSizeKeepingCentre (58, 17));
            rate.setBounds (rateCol);
            div.setBounds (rateCol.withTrimmedBottom (12).withSizeKeepingCentre (76, 24));
        };
        place (r1, l1Shape, l1Dest, l1Sync, l1Div, *l1Rate, *l1Amt);
        place (r2, l2Shape, l2Dest, l2Sync, l2Div, *l2Rate, *l2Amt);
    }

    arpSection.setBounds (1136, 490, 288, 200);
    arpOn.setBounds (headerRight (arpSection, 52));
    {
        auto c = arpSection.getBounds().reduced (8, 0).withTrimmedTop (24).withTrimmedBottom (4);
        auto top = c.removeFromTop (c.getHeight() / 2).reduced (6, 0);
        auto stack = top.removeFromLeft (150).withSizeKeepingCentre (150, 52);
        arpMode.setBounds (stack.removeFromTop (23));
        stack.removeFromTop (6);
        arpRate.setBounds (stack.removeFromTop (23));
        arpHold.setBounds (top.withSizeKeepingCentre (80, 24).translated (10, 0));
        layoutRow (c, { arpOct.get(), arpGate.get(), arpBpm.get() });
    }

    // ---- row 2: FX
    choSection.setBounds (16, 700, 250, 200);
    choOn.setBounds (headerRight (choSection, 52));
    {
        auto c = choSection.getBounds().reduced (8, 0).withTrimmedTop (30).withTrimmedBottom (40);
        layoutRow (c, { choMix.get(), choRate.get(), choDepth.get() });
    }
    dlySection.setBounds (276, 700, 560, 200);
    dlyOn.setBounds (headerRight (dlySection, 52));
    dlyMode.setBounds (headerRight (dlySection, 150, 62));
    {
        auto c = dlySection.getBounds().reduced (8, 0).withTrimmedTop (30).withTrimmedBottom (40);
        layoutRow (c, { dlyMs.get(), dlyFb.get(), dlyTone.get(), dlyDrive.get(), dlyWow.get(), dlyMix.get() });
        // time column: SYNC button on top, then either the note-value menu (synced) or the free Time knob
        auto timeCol = dlyMs->getBounds();
        dlySync.setBounds (timeCol.removeFromTop (22).withSizeKeepingCentre (66, 20));
        timeCol.removeFromTop (2);
        dlyMs->setBounds (timeCol);
        dlyTime.setBounds (timeCol.withTrimmedBottom (16).withSizeKeepingCentre (78, 26));
    }
    revSection.setBounds (846, 700, 430, 200);
    revOn.setBounds (headerRight (revSection, 52));
    {
        auto c = revSection.getBounds().reduced (8, 0).withTrimmedTop (30).withTrimmedBottom (40);
        layoutRow (c, { revSize.get(), revDamp.get(), revPre.get(), revMod.get(), revWidth.get(), revMix.get() });
    }
    wheelSection.setBounds (1286, 700, 138, 200);
    {
        auto c = wheelSection.getBounds().reduced (10, 0).withTrimmedTop (30).withTrimmedBottom (8);
        mwDest.setBounds (c.removeFromTop (24));
        c.removeFromTop (6);
        mwAmt->setBounds (c.withSizeKeepingCentre (80, juce::jmin (110, c.getHeight())));
    }

    auto strip = [] (const Section& sec) { return sec.getBounds().removeFromBottom (36).reduced (14, 6); };
    choInfo->setBounds (strip (choSection));
    dlyInfo->setBounds (strip (dlySection));
    revInfo->setBounds (strip (revSection));

    keyboard.setBounds (16, 910, 1408, 70);
}

void BlackbirdRoot::paint (juce::Graphics& g)
{
    g.fillAll (col::enclosure);

    // top bar
    auto bar = juce::Rectangle<float> (0.0f, 0.0f, (float) getWidth(), 70.0f);
    juce::ColourGradient tg (juce::Colour (0xff0b0c12), 0.0f, 0.0f, col::enclosure, 0.0f, 70.0f, false);
    g.setGradientFill (tg);
    g.fillRect (bar);
    drawReflectionStrip (g, { 0.0f, 66.0f, (float) getWidth(), 6.0f });

    // wordmark (text only)
    {
        auto r = wordmarkArea.toFloat();
        auto f = juce::Font (juce::FontOptions (30.0f, juce::Font::bold).withKerningFactor (0.32f));
        auto top = r.removeFromTop (36.0f);
        g.setFont (f);
        g.setColour (col::cyan.withAlpha (0.18f));
        for (auto o : { juce::Point<float> (0.0f, 1.5f), juce::Point<float> (1.5f, 0.0f), juce::Point<float> (-1.5f, 0.0f) })
            g.drawText ("BLACKBIRD", top.translated (o.x, o.y), juce::Justification::bottomLeft, false);
        juce::ColourGradient wg (col::cyan, top.getX(), top.getY(), col::magenta, top.getRight(), top.getBottom(), false);
        g.setGradientFill (wg);
        g.drawText ("BLACKBIRD", top, juce::Justification::bottomLeft, false);
        g.setColour (col::textDim);
        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold).withKerningFactor (0.45f)));
        g.drawText ("VECTOR SYNTHESIZER", r.withTrimmedTop (2.0f), juce::Justification::topLeft, false);
    }

    // preset screen
    {
        auto r = presetScreen.toFloat();
        drawScreen (g, r, 4.0f);
        auto in = r.reduced (10.0f, 4.0f);
        const int idx = proc.getCurrentPresetIndex();
        juce::String cat = idx >= 0 && idx < (int) proc.getPresetList().size() ? proc.getPresetList()[(size_t) idx].category : juce::String ("Init");
        g.setColour (col::magenta.withAlpha (0.85f));
        g.setFont (screenFont (10.5f));
        g.drawText (cat.toUpperCase() + (idx >= 0 ? "  " + juce::String (idx + 1).paddedLeft ('0', 3) : juce::String()),
                    in.removeFromTop (13.0f), juce::Justification::topLeft, false);
        const int learning = proc.getLearningParam();
        if (learning >= 0)
        {
            float pulse = 0.6f + 0.4f * std::sin ((float) juce::Time::getMillisecondCounter() * 0.01f);
            drawGlowText (g, "LEARN > move a controller: " + juce::String (paramSpecs()[(size_t) learning].name),
                          in, col::magenta.withAlpha (pulse), juce::Justification::centredLeft, screenFont (14.0f));
        }
        else
            drawGlowText (g, proc.getCurrentPresetName(), in, col::cyan, juce::Justification::centredLeft, screenFont (19.0f));
        g.setColour (col::textDim);
        g.setFont (uiFont (9.5f));
        g.drawText ("click to browse", r.reduced (8.0f, 4.0f), juce::Justification::bottomRight, false);
    }

    // voice LEDs (amber like lit windows)
    {
        auto r = voiceLedArea.toFloat();
        g.setColour (col::textDim);
        g.setFont (uiFont (9.5f, true));
        g.drawText ("VOICES", r.removeFromTop (11.0f), juce::Justification::topLeft, false);
        const int active = proc.synth.dispVoices.load();
        const float w = r.getWidth() / 16.0f;
        for (int i = 0; i < 16; ++i)
            drawLed (g, juce::Rectangle<float> (r.getX() + i * w + (w - 8.0f) * 0.5f, r.getY() + 5.0f, 8.0f, 8.0f),
                     col::amber, i < active ? 1.0f : 0.0f);
    }

    // output meter
    {
        auto r = meterArea.toFloat();
        const int segs = 12;
        const float h = r.getHeight() / segs;
        for (int i = 0; i < segs; ++i)
        {
            float thr = (float) (i + 1) / segs;
            auto c = i >= 10 ? col::red : (i >= 8 ? col::amber : col::green);
            auto seg = juce::Rectangle<float> (r.getX(), r.getBottom() - (i + 1) * h + 1.0f, r.getWidth(), h - 2.0f);
            g.setColour (c.withAlpha (meterLevel >= thr ? 0.95f : 0.12f));
            g.fillRoundedRectangle (seg, 1.0f);
        }
    }

}

void BlackbirdRoot::tick()
{
    for (auto& e : elements) e->refresh();
    pad.tick();
    const bool sync = proc.param (P_DLY_SYNC)->getValue() > 0.5f;
    dlyTime.setVisible (sync);
    dlyMs->setVisible (! sync);
    const bool s1 = proc.param (P_L1_SYNC)->getValue() > 0.5f, s2 = proc.param (P_L2_SYNC)->getValue() > 0.5f;
    l1Div.setVisible (s1);
    l1Rate->setVisible (! s1);
    l2Div.setVisible (s2);
    l2Rate->setVisible (! s2);
    float lvl = proc.synth.dispLevel.load();
    meterLevel = juce::jmax (lvl, meterLevel * 0.88f);
    repaint (voiceLedArea.expanded (10));
    repaint (meterArea.expanded (4));
    repaint (presetScreen);
    dlyInfo->repaint();
    revInfo->repaint();
    if (ctx.learnMode || proc.getLearningParam() >= 0) repaint();
    if (learnButton.getToggleState() != ctx.learnMode) learnButton.setToggleState (ctx.learnMode, juce::dontSendNotification);
}

void BlackbirdRoot::stepPreset (int delta)
{
    const int n = (int) proc.getPresetList().size();
    if (n == 0) return;
    int idx = proc.getCurrentPresetIndex();
    idx = idx < 0 ? (delta > 0 ? 0 : n - 1) : (idx + delta + n) % n;
    proc.loadPresetAt (idx);
}

void BlackbirdRoot::showPresetMenu()
{
    proc.refreshPresetList();
    const auto& list = proc.getPresetList();
    juce::PopupMenu m;
    m.addItem (1, "Init");
    m.addSeparator();
    std::map<juce::String, juce::PopupMenu> cats;
    juce::StringArray order;
    for (int i = 0; i < (int) list.size(); ++i)
    {
        const auto& e = list[(size_t) i];
        if (! order.contains (e.category)) order.add (e.category);
        cats[e.category].addItem (1000 + i, e.name, true, i == proc.getCurrentPresetIndex());
    }
    for (auto& c : order) m.addSubMenu (c, cats[c]);
    m.addSeparator();
    m.addItem (2, "Save preset...");
    m.addItem (3, "Open presets folder");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (presetScreen)), [this] (int r) {
        if (r == 1) proc.loadInit();
        else if (r == 2) savePreset();
        else if (r == 3) proc.getUserPresetFolder().startAsProcess();
        else if (r >= 1000) proc.loadPresetAt (r - 1000);
        repaint();
    });
}

void BlackbirdRoot::savePreset()
{
    saveDialog = std::make_unique<juce::AlertWindow> ("Save Preset", "Name your preset:", juce::MessageBoxIconType::NoIcon, this);
    saveDialog->addTextEditor ("name", proc.getCurrentPresetName() == "Init" ? juce::String ("My Pad") : proc.getCurrentPresetName());
    saveDialog->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    saveDialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    saveDialog->enterModalState (true, juce::ModalCallbackFunction::create ([this] (int result) {
        if (result == 1 && saveDialog != nullptr)
        {
            auto name = saveDialog->getTextEditorContents ("name");
            if (! proc.saveUserPreset (name))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Save Preset", "Couldn't save that preset.");
        }
        saveDialog.reset();
        repaint();
    }), false);
}

// ===================================================================
void BlackbirdRoot::mouseDown (const juce::MouseEvent& e)
{
    if (presetScreen.contains (e.getPosition())) showPresetMenu();
}

BlackbirdEditor::BlackbirdEditor (BlackbirdProcessor& p) : AudioProcessorEditor (p), proc (p), root (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (root);
    setResizable (true, true);
    setResizeLimits (BlackbirdRoot::kBaseW / 2, BlackbirdRoot::kBaseH / 2, BlackbirdRoot::kBaseW * 3 / 2, BlackbirdRoot::kBaseH * 3 / 2);
    getConstrainer()->setFixedAspectRatio ((double) BlackbirdRoot::kBaseW / (double) BlackbirdRoot::kBaseH);
    setSize (BlackbirdRoot::kBaseW * 4 / 5, BlackbirdRoot::kBaseH * 4 / 5);
    startTimerHz (30);
}

BlackbirdEditor::~BlackbirdEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BlackbirdEditor::resized()
{
    const float s = (float) getWidth() / (float) BlackbirdRoot::kBaseW;
    root.setTransform (juce::AffineTransform::scale (s));
    root.setBounds (0, 0, BlackbirdRoot::kBaseW, BlackbirdRoot::kBaseH);
}
