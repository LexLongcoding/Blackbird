// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "FactoryPresets.h"
#include "core/Params.h"

namespace bb
{
namespace
{
using V = std::vector<std::pair<std::string, float>>;

// element field helper: el('a', "p1", 0.5f)
std::pair<std::string, float> el (char e, const char* field, float v) { return { std::string (1, e) + "_" + field, v }; }

void add (V& v, std::initializer_list<std::pair<std::string, float>> items) { v.insert (v.end(), items.begin(), items.end()); }

// common pad-friendly envelope + FX baseline
V padBase()
{
    return { { "aAtt", 1.2f }, { "aDec", 2.0f }, { "aSus", 0.9f }, { "aRel", 4.0f },
             { "fAtt", 1.5f }, { "fDec", 3.0f }, { "fSus", 0.5f }, { "fRel", 4.0f },
             { "fltEnv", 0.2f }, { "velSens", 0.35f },
             { "choMix", 0.4f }, { "dlyMix", 0.16f }, { "revMix", 0.38f }, { "revSize", 0.8f }, { "revMod", 0.5f } };
}

// ----------------------------------------------------------------------------------------------
// Genre bank helpers (Synthwave, Retrowave, House, Trance, Techno, Dubstep, Drum & Bass, Witch House).
// None of the genre presets use the Sample engine, so every one works straight away.

// Wavetable bank values for P1 (centre of each of the 8 banks)
constexpr float WT_ANALOG = 0.0625f, WT_RESO = 0.1875f, WT_DRAWBAR = 0.3125f, WT_VOX = 0.4375f,
                WT_BELL = 0.5625f, WT_PWM = 0.6875f, WT_GLASS = 0.8125f, WT_SYNC = 0.9375f;
// FM ratio values for P1 (centre of each of the 16 ratio steps)
constexpr float R_05 = 0.03125f, R_1 = 0.09375f, R_15 = 0.15625f, R_2 = 0.21875f, R_3 = 0.34375f,
                R_35 = 0.40625f, R_4 = 0.46875f, R_5 = 0.53125f, R_7 = 0.65625f, R_13 = 0.90625f, R_SQ2 = 0.96875f;
// LFO shapes
constexpr float SINE = 0, TRI = 1, SAW = 2, SQR = 3, SH = 4, DRIFT = 5;

V cat (std::initializer_list<V> parts)
{
    V out;
    for (auto& part : parts) out.insert (out.end(), part.begin(), part.end());
    return out;
}

// one element: engine, its four macros and its level
V E (char e, int engine, float p1, float p2, float p3, float p4, float level = 1.0f)
{
    return { el (e, "engine", (float) engine), el (e, "p1", p1), el (e, "p2", p2), el (e, "p3", p3), el (e, "p4", p4),
             el (e, "level", level) };
}

// every genre preset starts from silence on all four elements, vector centred, no modulation,
// so only the elements a preset names are heard
V clean()
{
    return { el ('a', "level", 0.0f), el ('b', "level", 0.0f), el ('c', "level", 0.0f), el ('d', "level", 0.0f),
             { "vecX", 0.0f }, { "vecY", 0.0f }, { "l1Amt", 0.0f }, { "l2Amt", 0.0f } };
}

V bassBase()
{
    return cat ({ clean(), V { { "mono", 1 }, { "legato", 1 }, { "glide", 0.0f }, { "velSens", 0.25f },
        { "aAtt", 0.002f }, { "aDec", 0.4f }, { "aSus", 1.0f }, { "aRel", 0.1f },
        { "fltType", FT_LP24 }, { "fltKey", 0.35f }, { "fltVel", 0.15f }, { "fltEnv", 0.3f },
        { "fAtt", 0.0f }, { "fDec", 0.3f }, { "fSus", 0.3f }, { "fRel", 0.2f },
        { "choMix", 0.0f }, { "dlyOn", 0 }, { "revMix", 0.04f }, { "revSize", 0.3f },
        { "mwDest", MW_CUTOFF }, { "mwAmt", 0.35f } } });
}

V leadBase()
{
    return cat ({ clean(), V { { "mono", 1 }, { "legato", 1 }, { "glide", 0.04f }, { "velSens", 0.3f },
        { "aAtt", 0.004f }, { "aDec", 1.0f }, { "aSus", 0.85f }, { "aRel", 0.3f },
        { "fltEnv", 0.2f }, { "fAtt", 0.0f }, { "fDec", 0.8f }, { "fSus", 0.5f }, { "fRel", 0.4f },
        { "choMix", 0.25f }, { "dlyMix", 0.22f }, { "dlyTime", 3 }, { "dlyFb", 0.35f },
        { "revMix", 0.22f }, { "revSize", 0.6f },
        { "l1Dest", LD_PITCH }, { "l1Shape", SINE }, { "l1Rate", 5.5f }, { "mwDest", MW_LFO1 }, { "mwAmt", 0.3f } } });
}

V stabBase()
{
    return cat ({ clean(), V { { "velSens", 0.5f },
        { "aAtt", 0.001f }, { "aDec", 0.45f }, { "aSus", 0.0f }, { "aRel", 0.3f },
        { "fltEnv", 0.45f }, { "fAtt", 0.0f }, { "fDec", 0.35f }, { "fSus", 0.05f }, { "fRel", 0.3f },
        { "choMix", 0.3f }, { "dlyMix", 0.15f }, { "dlyTime", 3 }, { "dlyFb", 0.3f },
        { "revMix", 0.25f }, { "revSize", 0.55f }, { "mwDest", MW_CUTOFF }, { "mwAmt", 0.3f } } });
}

V pluckBase()
{
    return cat ({ stabBase(), V { { "aDec", 0.7f }, { "aRel", 0.45f }, { "fDec", 0.25f }, { "fltEnv", 0.55f } } });
}

V keysBase()
{
    return cat ({ clean(), V { { "velSens", 0.7f },
        { "aAtt", 0.002f }, { "aDec", 2.5f }, { "aSus", 0.35f }, { "aRel", 0.8f },
        { "fltEnv", 0.15f }, { "fDec", 1.5f }, { "fSus", 0.4f },
        { "choMix", 0.3f }, { "dlyMix", 0.15f }, { "dlyTime", 3 }, { "revMix", 0.25f }, { "revSize", 0.6f },
        { "mwDest", MW_LFO1 }, { "mwAmt", 0.2f }, { "l1Dest", LD_PITCH }, { "l1Rate", 5.0f } } });
}

V chordBase()
{
    return cat ({ clean(), V { { "velSens", 0.45f },
        { "aAtt", 0.01f }, { "aDec", 1.0f }, { "aSus", 0.8f }, { "aRel", 0.5f },
        { "fltEnv", 0.25f }, { "fAtt", 0.05f }, { "fDec", 0.8f }, { "fSus", 0.45f }, { "fRel", 0.5f },
        { "choMix", 0.4f }, { "dlyMix", 0.15f }, { "dlyTime", 3 }, { "revMix", 0.3f }, { "revSize", 0.65f },
        { "mwDest", MW_CUTOFF }, { "mwAmt", 0.35f } } });
}

V genrePad()
{
    return cat ({ clean(), padBase(), V { { "mwDest", MW_CUTOFF }, { "mwAmt", 0.3f } } });
}

V arpBase()
{
    return cat ({ pluckBase(), V { { "arpOn", 1 }, { "arpMode", AM_UP }, { "arpRate", 3 }, { "arpOct", 2 }, { "arpGate", 0.5f } } });
}

// LFO shortcuts
V lfo1 (float shape, int dest, float rate, float amt) { return { { "l1Shape", shape }, { "l1Dest", (float) dest }, { "l1Rate", rate }, { "l1Amt", amt } }; }
V lfo2 (float shape, int dest, float rate, float amt) { return { { "l2Shape", shape }, { "l2Dest", (float) dest }, { "l2Rate", rate }, { "l2Amt", amt } }; }
// tempo sync: the LFO follows the DAW tempo at this note value (its Rate is kept for when Sync is switched off)
V sync1 (int div) { return { { "l1Sync", 1 }, { "l1Div", (float) div } }; }
V sync2 (int div) { return { { "l2Sync", 1 }, { "l2Div", (float) div } }; }

// FM ratios used only by the Dreamscapes bank
constexpr float R_25 = 0.28125f, R_6 = 0.59375f, R_9 = 0.78125f, R_11 = 0.84375f;

// 1.4 "Dreamscapes" bank: a vector envelope through 5 points (x, y pairs)
V venv (int loop, float t1, float t2, float t3, float t4, std::initializer_list<float> xy)
{
    V v { { "venvOn", 1 }, { "venvLoop", (float) loop }, { "venvT1", t1 }, { "venvT2", t2 }, { "venvT3", t3 }, { "venvT4", t4 } };
    static const char* xs[] = { "venvX0", "venvX1", "venvX2", "venvX3", "venvX4" };
    static const char* ys[] = { "venvY0", "venvY1", "venvY2", "venvY3", "venvY4" };
    int i = 0;
    auto it = xy.begin();
    for (; i < 5 && it != xy.end(); ++i) { v.push_back ({ xs[i], *it++ }); v.push_back ({ ys[i], *it++ }); }
    return v;
}

// --- bases --------------------------------------------------------------------------------------
// bases for the 1.4 Dreamscapes bank (airy, dreamy, dark and lush pads, keys, basses and leads)
V dreamPadBase()
{
    return cat ({ clean(), V { { "aAtt", 1.6f }, { "aDec", 2.0f }, { "aSus", 0.9f }, { "aRel", 4.5f },
        { "fAtt", 1.8f }, { "fDec", 3.0f }, { "fSus", 0.5f }, { "fRel", 4.0f }, { "fltEnv", 0.15f }, { "fltKey", 0.4f },
        { "velSens", 0.3f }, { "choMix", 0.45f }, { "choRate", 0.3f }, { "choDepth", 0.55f },
        { "dlyMix", 0.16f }, { "dlyTime", 5 }, { "dlyFb", 0.45f }, { "dlyTone", -0.4f },
        { "revMix", 0.42f }, { "revSize", 0.88f }, { "revMod", 0.6f }, { "revDamp", 0.5f }, { "revPre", 30.0f },
        { "mwDest", MW_CUTOFF }, { "mwAmt", 0.35f } } });
}
V dreamKeysBase()
{
    return cat ({ clean(), V { { "velSens", 0.65f },
        { "aAtt", 0.003f }, { "aDec", 2.8f }, { "aSus", 0.3f }, { "aRel", 1.2f },
        { "fltEnv", 0.2f }, { "fAtt", 0.0f }, { "fDec", 1.6f }, { "fSus", 0.35f }, { "fRel", 1.0f }, { "fltVel", 0.4f },
        { "choMix", 0.35f }, { "dlyMix", 0.18f }, { "dlyTime", 3 }, { "dlyFb", 0.38f }, { "dlyTone", -0.3f },
        { "revMix", 0.32f }, { "revSize", 0.72f }, { "revMod", 0.5f },
        { "mwDest", MW_LFO1 }, { "mwAmt", 0.25f }, { "l1Dest", LD_PITCH }, { "l1Rate", 5.0f } } });
}
V dreamBassBase()
{
    return cat ({ clean(), V { { "mono", 1 }, { "legato", 1 }, { "glide", 0.0f }, { "velSens", 0.3f },
        { "aAtt", 0.003f }, { "aDec", 0.5f }, { "aSus", 1.0f }, { "aRel", 0.18f },
        { "fltType", FT_LP24 }, { "fltKey", 0.35f }, { "fltVel", 0.2f }, { "fltEnv", 0.3f },
        { "fAtt", 0.0f }, { "fDec", 0.35f }, { "fSus", 0.3f }, { "fRel", 0.25f },
        { "choMix", 0.0f }, { "dlyOn", 0 }, { "revMix", 0.06f }, { "revSize", 0.45f },
        { "mwDest", MW_CUTOFF }, { "mwAmt", 0.35f } } });
}
V dreamLeadBase()
{
    return cat ({ clean(), V { { "mono", 1 }, { "legato", 1 }, { "glide", 0.06f }, { "velSens", 0.3f },
        { "aAtt", 0.01f }, { "aDec", 1.0f }, { "aSus", 0.85f }, { "aRel", 0.5f },
        { "fltEnv", 0.2f }, { "fAtt", 0.0f }, { "fDec", 0.8f }, { "fSus", 0.5f }, { "fRel", 0.5f },
        { "choMix", 0.3f }, { "dlyMix", 0.25f }, { "dlyTime", 3 }, { "dlyFb", 0.4f }, { "dlyTone", -0.3f },
        { "revMix", 0.3f }, { "revSize", 0.75f }, { "revMod", 0.5f },
        { "l1Dest", LD_PITCH }, { "l1Shape", SINE }, { "l1Rate", 5.2f }, { "mwDest", MW_LFO1 }, { "mwAmt", 0.3f } } });
}

std::vector<FactoryPreset> build()
{
    std::vector<FactoryPreset> p;

    { V v = padBase();
      add (v, { el ('a', "engine", ENG_SUPERSAW), el ('a', "p1", 0.45f), el ('a', "p2", 0.55f), el ('a', "p3", 0.8f),
                el ('b', "engine", ENG_WAVETABLE), el ('b', "p1", 0.05f), el ('b', "p2", 0.3f), el ('b', "p4", 0.5f),
                el ('c', "engine", ENG_VOCAL), el ('c', "p1", 0.25f), el ('c', "p3", 0.15f), el ('c', "p4", 0.6f),
                el ('d', "engine", ENG_WAVETABLE), el ('d', "p1", 0.8f), el ('d', "p2", 0.4f), el ('d', "p4", 0.4f),
                { "cutoff", 2800.0f }, { "reso", 0.2f }, { "fltEnv", 0.25f },
                { "venvOn", 1 }, { "venvLoop", 2 }, { "venvT1", 3.0f }, { "venvT2", 4.0f }, { "venvT3", 3.0f }, { "venvT4", 5.0f },
                { "venvX0", -0.6f }, { "venvY0", 0.0f }, { "venvX1", 0.0f }, { "venvY1", 0.6f }, { "venvX2", 0.6f }, { "venvY2", 0.0f },
                { "venvX3", 0.0f }, { "venvY3", -0.6f }, { "venvX4", 0.0f }, { "venvY4", 0.0f },
                { "l2Shape", 5 }, { "l2Dest", LD_VECX }, { "l2Rate", 0.08f }, { "l2Amt", 0.25f } });
      p.push_back ({ "Blackbird Pad", "Pad", v }); }

    { V v = padBase();
      add (v, { el ('a', "engine", ENG_SUPERSAW), el ('a', "p1", 0.5f), el ('a', "p2", 0.7f), el ('a', "p3", 0.9f),
                el ('b', "engine", ENG_VACLASSIC), el ('b', "p1", 0.0f), el ('b', "p4", 0.6f),
                el ('c', "engine", ENG_SUPERSAW), el ('c', "coarse", 12), el ('c', "p1", 0.3f), el ('c', "level", 0.5f),
                el ('d', "engine", ENG_VACLASSIC), el ('d', "p1", 0.4f), el ('d', "coarse", -12), el ('d', "level", 0.6f),
                { "vecX", -0.55f }, { "vecY", 0.1f }, { "cutoff", 5200.0f }, { "reso", 0.1f },
                { "aAtt", 0.6f }, { "aRel", 2.5f }, { "choMix", 0.6f }, { "revMix", 0.3f },
                { "l1Dest", LD_PITCH }, { "l1Rate", 5.2f }, { "l1Amt", 0.12f } });
      p.push_back ({ "JP Supersaw Strings", "Pad", v }); }

    { V v = padBase();
      add (v, { el ('a', "engine", ENG_VOCAL), el ('a', "p1", 0.0f), el ('a', "p4", 0.8f), el ('a', "p3", 0.1f),
                el ('b', "engine", ENG_VOCAL), el ('b', "p1", 0.75f), el ('b', "p4", 0.7f), el ('b', "p2", 0.6f),
                el ('c', "engine", ENG_WAVETABLE), el ('c', "p1", 0.8f), el ('c', "p2", 0.5f), el ('c', "p4", 0.6f), el ('c', "coarse", 12), el ('c', "level", 0.5f),
                el ('d', "engine", ENG_FM), el ('d', "p1", 0.95f), el ('d', "p2", 0.25f), el ('d', "level", 0.45f),
                { "cutoff", 7000.0f }, { "reso", 0.05f }, { "revMix", 0.5f }, { "revSize", 0.9f }, { "aAtt", 1.8f }, { "aRel", 5.0f },
                { "l2Shape", 5 }, { "l2Dest", LD_VECY }, { "l2Rate", 0.1f }, { "l2Amt", 0.45f } });
      p.push_back ({ "Choir of Glass", "Pad", v }); }

    { V v = padBase();
      add (v, { el ('a', "engine", ENG_VOCAL), el ('a', "p1", 0.4f), el ('a', "p3", 0.45f), el ('a', "p4", 0.5f),
                el ('b', "engine", ENG_SUPERSAW), el ('b', "p1", 0.3f), el ('b', "level", 0.5f),
                el ('c', "engine", ENG_VOCAL), el ('c', "p1", 0.9f), el ('c', "p3", 0.3f), el ('c', "p4", 0.7f),
                el ('d', "engine", ENG_WAVETABLE), el ('d', "p1", 0.4f), el ('d', "p2", 0.5f),
                { "vecX", 0.0f }, { "vecY", 0.0f }, { "cutoff", 4200.0f },
                { "l1Shape", 1 }, { "l1Dest", LD_P2 }, { "l1Rate", 0.12f }, { "l1Amt", 0.5f },
                { "l2Shape", 0 }, { "l2Dest", LD_VECX }, { "l2Rate", 0.06f }, { "l2Amt", 0.7f } });
      p.push_back ({ "Breathing Vox", "Pad", v }); }

    { V v = padBase();
      add (v, { el ('a', "engine", ENG_VACLASSIC), el ('a', "p1", 0.0f), el ('a', "p4", 0.7f),
                el ('b', "engine", ENG_VACLASSIC), el ('b', "p1", 0.45f), el ('b', "p2", 0.3f), el ('b', "p4", 0.5f),
                el ('c', "engine", ENG_SUPERSAW), el ('c', "p1", 0.25f),
                el ('d', "engine", ENG_VACLASSIC), el ('d', "p1", 0.0f), el ('d', "coarse", -12), el ('d', "p3", 0.4f),
                { "cutoff", 1400.0f }, { "reso", 0.25f }, { "fltEnv", 0.5f }, { "fAtt", 0.7f }, { "fDec", 2.5f }, { "fSus", 0.45f },
                { "aAtt", 0.35f }, { "aRel", 1.8f }, { "fltDrive", 0.35f } });
      p.push_back ({ "Analog Brass Pad", "Pad", v }); }

    { V v = padBase();
      add (v, { el ('a', "engine", ENG_WAVETABLE), el ('a', "p1", 0.15f), el ('a', "p2", 0.0f),
                el ('b', "engine", ENG_WAVETABLE), el ('b', "p1", 0.55f), el ('b', "p2", 0.5f),
                el ('c', "engine", ENG_SUPERSAW), el ('c', "p1", 0.4f),
                el ('d', "engine", ENG_VOCAL), el ('d', "p1", 0.5f), el ('d', "p4", 0.6f),
                { "venvOn", 1 }, { "venvLoop", 1 }, { "venvT1", 1.5f }, { "venvT2", 1.5f }, { "venvT3", 1.5f }, { "venvT4", 1.5f },
                { "cutoff", 5000.0f }, { "dlyMix", 0.25f }, { "dlyTime", 5 } });
      p.push_back ({ "Wave Sequence Dawn", "Vector", v }); }

    { V v = padBase();
      add (v, { el ('a', "engine", ENG_WAVETABLE), el ('a', "p1", 0.55f), el ('a', "p2", 0.2f),
                el ('b', "engine", ENG_WAVETABLE), el ('b', "p1", 0.95f), el ('b', "p2", 0.4f),
                el ('c', "engine", ENG_WAVETABLE), el ('c', "p1", 0.3f), el ('c', "p2", 0.7f),
                el ('d', "engine", ENG_WAVETABLE), el ('d', "p1", 0.7f), el ('d', "p2", 0.3f),
                { "vecX", 0.0f }, { "vecY", 0.5f }, { "cutoff", 6500.0f }, { "reso", 0.1f },
                { "l1Shape", 1 }, { "l1Dest", LD_P2 }, { "l1Rate", 0.2f }, { "l1Amt", 0.3f }, { "mwDest", MW_VECY }, { "mwAmt", 0.5f } });
      p.push_back ({ "VS Digital Pad", "Vector", v }); }

    { V v = padBase();
      add (v, { el ('a', "engine", ENG_FM), el ('a', "p1", 0.45f), el ('a', "p2", 0.35f), el ('a', "p4", 0.6f),
                el ('a', "dec", 2.5f), el ('a', "sus", 0.25f),
                el ('b', "engine", ENG_SUPERSAW), el ('b', "p1", 0.3f), el ('b', "att", 1.5f),
                el ('c', "engine", ENG_FM), el ('c', "p1", 0.2f), el ('c', "p2", 0.2f), el ('c', "coarse", 12),
                el ('d', "engine", ENG_WAVETABLE), el ('d', "p1", 0.8f), el ('d', "p2", 0.6f),
                { "venvOn", 1 }, { "venvLoop", 0 }, { "venvX0", -1.0f }, { "venvY0", 0.0f }, { "venvX1", -0.5f }, { "venvY1", 0.3f },
                { "venvX2", 0.0f }, { "venvY2", 0.4f }, { "venvX3", 0.3f }, { "venvY3", 0.0f }, { "venvX4", 0.0f }, { "venvY4", 0.0f },
                { "venvT1", 0.6f }, { "venvT2", 1.5f }, { "venvT3", 2.5f }, { "venvT4", 4.0f },
                { "aAtt", 0.005f }, { "aDec", 3.0f }, { "aSus", 0.7f }, { "aRel", 3.5f }, { "cutoff", 9000.0f } });
      p.push_back ({ "SY Bell Pad", "Vector", v }); }

    { V v = padBase();
      add (v, { el ('a', "engine", ENG_SUPERSAW), el ('a', "p1", 0.2f), el ('a', "fine", -8.0f),
                el ('b', "engine", ENG_WAVETABLE), el ('b', "p1", 0.4f), el ('b', "p2", 0.6f), el ('b', "fine", 6.0f),
                el ('c', "engine", ENG_VOCAL), el ('c', "p1", 0.6f), el ('c', "p4", 0.9f),
                el ('d', "engine", ENG_WAVETABLE), el ('d', "p1", 0.85f), el ('d', "p2", 0.2f), el ('d', "coarse", 7),
                { "l1Shape", 5 }, { "l1Dest", LD_VECX }, { "l1Rate", 0.07f }, { "l1Amt", 0.65f },
                { "l2Shape", 5 }, { "l2Dest", LD_VECY }, { "l2Rate", 0.05f }, { "l2Amt", 0.65f },
                { "aAtt", 2.5f }, { "aRel", 6.0f }, { "revMix", 0.45f }, { "revSize", 0.92f }, { "cutoff", 3800.0f } });
      p.push_back ({ "Wavestation Drift", "Texture", v }); }

    { V v = padBase();
      add (v, { el ('a', "engine", ENG_VACLASSIC), el ('a', "p1", 0.6f), el ('a', "p4", 0.8f),
                el ('b', "engine", ENG_WAVETABLE), el ('b', "p1", 0.2f), el ('b', "p2", 0.8f),
                el ('c', "engine", ENG_VOCAL), el ('c', "p1", 1.0f), el ('c', "p3", 0.6f),
                el ('d', "engine", ENG_SUPERSAW), el ('d', "coarse", -12), el ('d', "p1", 0.6f),
                { "cutoff", 900.0f }, { "reso", 0.35f }, { "fltEnv", 0.1f },
                { "dlyMix", 0.3f }, { "dlyFb", 0.7f }, { "dlyWow", 0.5f }, { "dlyTone", -0.5f }, { "dlyTime", 6 },
                { "revMix", 0.55f }, { "revSize", 1.0f }, { "aAtt", 3.0f }, { "aRel", 7.0f },
                { "l2Shape", 5 }, { "l2Dest", LD_CUTOFF }, { "l2Rate", 0.09f }, { "l2Amt", 0.35f } });
      p.push_back ({ "Dark Matter", "Texture", v }); }

    { V v = padBase();
      add (v, { el ('a', "engine", ENG_WAVETABLE), el ('a', "p1", 0.8f), el ('a', "p4", 0.4f),
                el ('b', "engine", ENG_VOCAL), el ('b', "p1", 0.3f), el ('b', "p4", 0.5f),
                el ('c', "engine", ENG_SUPERSAW), el ('c', "p1", 0.3f),
                el ('d', "engine", ENG_SAMPLE), el ('d', "p1", 0.0f), el ('d', "p2", 0.25f), el ('d', "p3", 0.85f), el ('d', "p4", 0.5f),
                { "vecX", 0.0f }, { "vecY", -0.5f }, { "cutoff", 6000.0f },
                { "l2Shape", 0 }, { "l2Dest", LD_VECY }, { "l2Rate", 0.08f }, { "l2Amt", 0.4f } });
      p.push_back ({ "Sample Morph (load D)", "Vector", v }); }

    { V v = padBase();
      add (v, { el ('a', "engine", ENG_SUPERSAW), el ('a', "p1", 0.25f),
                el ('b', "engine", ENG_SUPERSAW), el ('b', "p1", 0.45f), el ('b', "coarse", 12), el ('b', "level", 0.5f),
                { "vecX", -0.6f }, { "vecY", 0.4f }, { "cutoff", 1800.0f }, { "reso", 0.3f }, { "fltEnv", 0.35f },
                { "fAtt", 4.0f }, { "fDec", 6.0f }, { "fSus", 0.8f }, { "aAtt", 4.0f }, { "aRel", 8.0f },
                { "dlyMix", 0.35f }, { "dlyFb", 1.02f }, { "dlyWow", 0.35f }, { "dlyDrive", 0.6f }, { "dlyTime", 7 },
                { "revMix", 0.5f }, { "revSize", 0.95f } });
      p.push_back ({ "Self-Osc Space", "Texture", v }); }

    { V v;
      add (v, { el ('a', "engine", ENG_FM), el ('a', "p1", 0.1f), el ('a', "p2", 0.35f), el ('a', "p4", 0.5f),
                el ('a', "dec", 1.8f), el ('a', "sus", 0.35f),
                el ('b', "engine", ENG_FM), el ('b', "p1", 0.3f), el ('b', "p2", 0.15f), el ('b', "dec", 1.2f), el ('b', "sus", 0.2f),
                el ('c', "engine", ENG_WAVETABLE), el ('c', "p1", 0.25f), el ('c', "p2", 0.3f),
                el ('d', "engine", ENG_VACLASSIC), el ('d', "p1", 0.75f),
                { "vecX", -0.5f }, { "vecY", 0.3f }, { "cutoff", 7000.0f }, { "fltEnv", 0.0f },
                { "aAtt", 0.003f }, { "aDec", 2.5f }, { "aSus", 0.4f }, { "aRel", 1.2f }, { "velSens", 0.7f },
                { "choMix", 0.3f }, { "dlyMix", 0.28f }, { "dlyFb", 0.55f }, { "dlyWow", 0.4f }, { "dlyDrive", 0.5f }, { "revMix", 0.25f } });
      p.push_back ({ "Tape Echo Keys", "Keys", v }); }

    { V v;
      add (v, { el ('a', "engine", ENG_SUPERSAW), el ('a', "p1", 0.55f), el ('a', "p2", 0.8f), el ('a', "p3", 0.6f),
                el ('b', "engine", ENG_VACLASSIC), el ('b', "p1", 0.4f),
                { "vecX", -0.8f }, { "mono", 1 }, { "legato", 1 }, { "glide", 0.06f },
                { "cutoff", 9000.0f }, { "reso", 0.15f }, { "fltEnv", 0.15f }, { "fDec", 0.6f }, { "fSus", 0.6f },
                { "aAtt", 0.005f }, { "aDec", 0.8f }, { "aSus", 0.85f }, { "aRel", 0.4f },
                { "choMix", 0.3f }, { "dlyMix", 0.25f }, { "dlyTime", 3 }, { "dlyFb", 0.35f }, { "revMix", 0.22f },
                { "l1Dest", LD_PITCH }, { "l1Rate", 5.5f }, { "l1Amt", 0.0f }, { "mwDest", MW_LFO1 }, { "mwAmt", 0.25f } });
      p.push_back ({ "JP Trance Lead", "Lead", v }); }

    { V v;
      add (v, { el ('a', "engine", ENG_VACLASSIC), el ('a', "p1", 0.0f), el ('a', "p3", 0.6f),
                el ('b', "engine", ENG_VACLASSIC), el ('b', "p1", 0.5f), el ('b', "p2", 0.2f),
                { "vecX", -0.7f }, { "mono", 1 }, { "legato", 1 }, { "glide", 0.08f },
                { "cutoff", 380.0f }, { "reso", 0.35f }, { "fltEnv", 0.6f }, { "fAtt", 0.0f }, { "fDec", 0.35f }, { "fSus", 0.1f }, { "fRel", 0.3f },
                { "fltDrive", 0.5f }, { "fltKey", 0.3f },
                { "aAtt", 0.002f }, { "aDec", 0.5f }, { "aSus", 0.8f }, { "aRel", 0.15f },
                { "choMix", 0.0f }, { "dlyOn", 0 }, { "revMix", 0.08f } });
      p.push_back ({ "Glide Bass", "Bass", v }); }

    { V v;
      add (v, { el ('a', "engine", ENG_FM), el ('a', "p1", 0.4f), el ('a', "p2", 0.3f), el ('a', "p4", 0.7f),
                el ('b', "engine", ENG_WAVETABLE), el ('b', "p1", 0.8f), el ('b', "p2", 0.7f),
                el ('c', "engine", ENG_SUPERSAW), el ('c', "p1", 0.2f),
                { "vecX", -0.3f }, { "vecY", 0.3f }, { "arpOn", 1 }, { "arpMode", AM_UPDOWN }, { "arpRate", 3 }, { "arpOct", 2 }, { "arpGate", 0.45f },
                { "cutoff", 6000.0f }, { "aAtt", 0.002f }, { "aDec", 0.4f }, { "aSus", 0.3f }, { "aRel", 0.35f },
                { "dlyMix", 0.3f }, { "dlyTime", 3 }, { "dlyFb", 0.5f }, { "revMix", 0.3f },
                { "l2Shape", 1 }, { "l2Dest", LD_VECX }, { "l2Rate", 0.15f }, { "l2Amt", 0.5f } });
      p.push_back ({ "Crystal Arp", "Arp", v }); }

    const size_t kGenreStart = p.size();

    // =========================================================================================
    // 1.2 genre expansion: 10 more in every category, voiced for synthwave, retrowave, house,
    // trance, techno, dubstep, drum & bass and witch house. No preset here needs a sample.
    // =========================================================================================

    // ------------------------------------------------------------------------------- Bass
    // Classic Reese: two saws a few cents apart beating against each other, plus a sub.
    { V v = cat ({ bassBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.35f, 1.0f), E ('b', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.6f),
                   V { el ('b', "fine", -14.0f), { "cutoff", 900.0f }, { "reso", 0.15f }, { "fltDrive", 0.4f }, { "fltEnv", 0.1f },
                       { "aRel", 0.18f }, { "glide", 0.03f } },
                   lfo2 (DRIFT, LD_CUTOFF, 0.25f, 0.12f) });
      p.push_back ({ "Classic Reese", "Bass", v }); }

    // Neuro Reese: harder drive and resonance, a slow filter sweep and an FM edge you can bring in with the wheel.
    { V v = cat ({ bassBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.4f, 1.0f), E ('b', ENG_SUPERSAW, 0.18f, 0.6f, 0.2f, 0.0f, 0.6f),
                   E ('c', ENG_FM, R_2, 0.35f, 0.7f, 0.0f, 0.35f),
                   V { el ('b', "fine", 9.0f), { "cutoff", 650.0f }, { "reso", 0.35f }, { "fltDrive", 0.8f }, { "fltEnv", 0.15f },
                       { "aRel", 0.15f }, { "glide", 0.05f }, { "mwDest", MW_CUTOFF }, { "mwAmt", 0.5f } },
                   lfo1 (SINE, LD_CUTOFF, 0.35f, 0.3f), lfo2 (DRIFT, LD_P2, 0.4f, 0.4f) });
      p.push_back ({ "Neuro Reese", "Bass", v }); }

    // Liquid Reese: rounder and darker (LP12), gentle detune, for rolling liquid DnB.
    { V v = cat ({ bassBase(), E ('a', ENG_SUPERSAW, 0.2f, 0.45f, 0.1f, 0.5f), E ('b', ENG_VACLASSIC, 0.15f, 0.5f, 0.3f, 0.7f, 0.7f),
                   V { { "fltType", FT_LP12 }, { "cutoff", 520.0f }, { "reso", 0.1f }, { "fltDrive", 0.25f }, { "fltEnv", 0.2f },
                       { "fDec", 0.5f }, { "fSus", 0.4f }, { "aRel", 0.2f }, { "glide", 0.06f } },
                   lfo2 (SINE, LD_CUTOFF, 0.18f, 0.15f) });
      p.push_back ({ "Liquid Reese", "Bass", v }); }

    // Synthwave: punchy saw + sub for 16th-note rolling outrun basslines.
    { V v = cat ({ bassBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.5f, 0.3f),
                   V { { "cutoff", 480.0f }, { "reso", 0.25f }, { "fltEnv", 0.5f }, { "fDec", 0.18f }, { "fSus", 0.15f },
                       { "fltDrive", 0.3f }, { "aDec", 0.35f }, { "aSus", 0.7f }, { "aRel", 0.08f }, { "legato", 0 } } });
      p.push_back ({ "Outrun Rolling Bass", "Bass", v }); }

    // House: the classic organ bass (drawbar wavetable + sine), short and round.
    { V v = cat ({ bassBase(), E ('a', ENG_WAVETABLE, WT_DRAWBAR, 0.25f, 0.0f, 0.0f), E ('b', ENG_FM, R_1, 0.0f, 0.0f, 0.0f, 0.6f),
                   V { { "cutoff", 2400.0f }, { "reso", 0.05f }, { "fltEnv", 0.2f }, { "fDec", 0.2f }, { "fSus", 0.2f },
                       { "aDec", 0.3f }, { "aSus", 0.45f }, { "aRel", 0.1f }, { "legato", 0 } } });
      p.push_back ({ "Organ House Bass", "Bass", v }); }

    // Acid: 303-style squelch. Resonant LP24, snappy filter envelope, slide on overlapping notes.
    { V v = cat ({ bassBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.0f),
                   V { { "cutoff", 320.0f }, { "reso", 0.78f }, { "fltEnv", 0.6f }, { "fDec", 0.22f }, { "fSus", 0.0f },
                       { "fltDrive", 0.55f }, { "fltVel", 0.5f }, { "velSens", 0.4f }, { "glide", 0.06f },
                       { "aDec", 0.5f }, { "aSus", 0.8f }, { "aRel", 0.06f }, { "dlyOn", 1 }, { "dlyMix", 0.12f }, { "dlyTime", 3 },
                       { "dlyFb", 0.3f }, { "mwAmt", 0.5f } } });
      p.push_back ({ "Acid 303 Bass", "Bass", v }); }

    // Psytrance: very short, tight notes for the rolling 1/16 off-beat bass.
    { V v = cat ({ bassBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.6f, 0.0f), E ('b', ENG_FM, R_1, 0.3f, 0.2f, 0.4f, 0.4f),
                   V { { "cutoff", 600.0f }, { "reso", 0.2f }, { "fltEnv", 0.55f }, { "fDec", 0.09f }, { "fSus", 0.0f },
                       { "fltDrive", 0.35f }, { "aDec", 0.12f }, { "aSus", 0.35f }, { "aRel", 0.04f }, { "legato", 0 } } });
      p.push_back ({ "Psy Rolling Bass", "Bass", v }); }

    // Dubstep: tempo-synced 1/4-note wobble. The mod wheel adds more wobble depth.
    { V v = cat ({ bassBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.5f, 0.8f), E ('b', ENG_SUPERSAW, 0.25f, 0.6f, 0.3f, 0.0f, 0.6f),
                   V { { "cutoff", 300.0f }, { "reso", 0.45f }, { "fltEnv", 0.0f }, { "fltDrive", 0.65f }, { "fltKey", 0.2f },
                       { "aRel", 0.12f }, { "glide", 0.05f }, { "mwDest", MW_LFO1 }, { "mwAmt", 0.4f } },
                   lfo1 (SINE, LD_CUTOFF, 2.333f, 0.55f), sync1 (LDV_4) });
      p.push_back ({ "Wobble Bass", "Bass", v }); }

    // Dubstep: talking "yoi" growl - a formant voice whose formants an LFO pushes around, over a saw body.
    { V v = cat ({ bassBase(), E ('a', ENG_VOCAL, 0.55f, 0.35f, 0.0f, 0.4f), E ('b', ENG_VACLASSIC, 0.0f, 0.5f, 0.5f, 0.6f, 0.55f),
                   V { { "cutoff", 1500.0f }, { "reso", 0.3f }, { "fltEnv", 0.0f }, { "fltDrive", 0.7f },
                       { "aRel", 0.12f }, { "glide", 0.05f }, { "mwDest", MW_LFO1 }, { "mwAmt", 0.4f } },
                   lfo1 (TRI, LD_P2, 4.667f, 0.7f), lfo2 (SINE, LD_CUTOFF, 4.667f, 0.25f), sync1 (LDV_8), sync2 (LDV_8) });
      p.push_back ({ "Yoi Growl Bass", "Bass", v }); }

    // Witch house: long, slowed 808-style sub with a slow slide between notes.
    { V v = cat ({ bassBase(), E ('a', ENG_FM, R_1, 0.0f, 0.0f, 0.0f), E ('b', ENG_VACLASSIC, 1.0f, 0.5f, 0.0f, 0.0f, 0.35f),
                   V { { "cutoff", 900.0f }, { "reso", 0.05f }, { "fltEnv", 0.1f }, { "fltDrive", 0.45f },
                       { "aDec", 2.5f }, { "aSus", 0.25f }, { "aRel", 0.9f }, { "glide", 0.18f }, { "revMix", 0.12f }, { "revSize", 0.8f } } });
      p.push_back ({ "Drag 808 Sub", "Bass", v }); }

    // ------------------------------------------------------------------------------- Lead
    // Synthwave: hard-sync wavetable sweeping under an LFO, chorus and dotted-eighth delay.
    { V v = cat ({ leadBase(), E ('a', ENG_WAVETABLE, WT_SYNC, 0.35f, 0.0f, 0.3f), E ('b', ENG_VACLASSIC, 0.5f, 0.3f, 0.0f, 0.4f, 0.5f),
                   V { { "cutoff", 7000.0f }, { "reso", 0.1f }, { "choMix", 0.45f }, { "dlyMix", 0.28f }, { "glide", 0.05f } },
                   lfo2 (TRI, LD_P2, 0.35f, 0.5f) });
      p.push_back ({ "Sunset Sync Lead", "Lead", v }); }

    // Retrowave / darksynth: gritty detuned saws, driven filter.
    { V v = cat ({ leadBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.3f, 0.9f), E ('b', ENG_SUPERSAW, 0.3f, 0.5f, 0.5f, 0.0f, 0.5f),
                   V { { "cutoff", 2600.0f }, { "reso", 0.3f }, { "fltDrive", 0.75f }, { "fltEnv", 0.3f }, { "choMix", 0.15f },
                       { "dlyMix", 0.2f }, { "revMix", 0.2f } } });
      p.push_back ({ "Darksynth Saw Lead", "Lead", v }); }

    // Trance: the big poly supersaw lead.
    { V v = cat ({ leadBase(), E ('a', ENG_SUPERSAW, 0.62f, 0.8f, 0.9f, 0.2f), E ('b', ENG_SUPERSAW, 0.4f, 0.6f, 0.8f, 0.0f, 0.5f),
                   V { el ('b', "coarse", 12), { "mono", 0 }, { "glide", 0.0f }, { "cutoff", 8000.0f }, { "reso", 0.1f },
                       { "aRel", 0.45f }, { "choMix", 0.35f }, { "dlyMix", 0.3f }, { "revMix", 0.35f }, { "revSize", 0.8f } } });
      p.push_back ({ "Uplifting Supersaw Lead", "Lead", v }); }

    // Goa / psytrance: squelchy FM lead with feedback and a resonant filter.
    { V v = cat ({ leadBase(), E ('a', ENG_FM, R_2, 0.55f, 0.55f, 0.5f), E ('b', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.0f, 0.4f),
                   V { { "cutoff", 1800.0f }, { "reso", 0.6f }, { "fltEnv", 0.5f }, { "fDec", 0.3f }, { "fSus", 0.3f },
                       { "glide", 0.08f }, { "dlyTime", 1 }, { "dlyMix", 0.25f } },
                   lfo2 (TRI, LD_CUTOFF, 0.2f, 0.3f) });
      p.push_back ({ "Goa FM Lead", "Lead", v }); }

    // Techno / rave: the Hoover. Detuned pulse stacks with a long glide.
    { V v = cat ({ leadBase(), E ('a', ENG_VACLASSIC, 0.5f, 0.6f, 0.4f, 1.0f), E ('b', ENG_SUPERSAW, 0.7f, 0.7f, 0.9f, 0.0f, 0.7f),
                   V { el ('b', "coarse", -12), { "glide", 0.25f }, { "legato", 0 }, { "cutoff", 3500.0f }, { "reso", 0.15f },
                       { "choMix", 0.8f }, { "choDepth", 0.8f }, { "dlyMix", 0.15f }, { "revMix", 0.25f } },
                   lfo2 (SINE, LD_P2, 0.6f, 0.4f) });
      p.push_back ({ "Rave Hoover", "Lead", v }); }

    // Techno: driven, resonant acid lead with a slow filter drift.
    { V v = cat ({ leadBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.3f),
                   V { { "cutoff", 900.0f }, { "reso", 0.7f }, { "fltEnv", 0.55f }, { "fDec", 0.25f }, { "fSus", 0.2f },
                       { "fltDrive", 0.6f }, { "glide", 0.05f }, { "choMix", 0.0f }, { "dlyTime", 3 }, { "dlyMix", 0.25f }, { "dlyFb", 0.45f } },
                   lfo2 (DRIFT, LD_CUTOFF, 0.3f, 0.35f) });
      p.push_back ({ "Peak Time Acid Lead", "Lead", v }); }

    // Dubstep / dub: the dub siren - triangle LFO on pitch into a long, feedbacking delay.
    { V v = cat ({ leadBase(), E ('a', ENG_VACLASSIC, 0.5f, 0.0f, 0.0f, 0.0f),
                   V { { "cutoff", 4000.0f }, { "reso", 0.2f }, { "fltEnv", 0.0f }, { "glide", 0.0f }, { "mwDest", MW_OFF },
                       { "dlyTime", 5 }, { "dlyMix", 0.4f }, { "dlyFb", 0.7f }, { "dlyWow", 0.35f }, { "revMix", 0.3f } },
                   lfo1 (TRI, LD_PITCH, 2.5f, 0.75f) });
      p.push_back ({ "Dub Siren", "Lead", v }); }

    // Melodic dubstep: wide supersaw lead with a slow glide.
    { V v = cat ({ leadBase(), E ('a', ENG_SUPERSAW, 0.5f, 0.7f, 0.8f, 0.3f), E ('b', ENG_WAVETABLE, WT_GLASS, 0.5f, 0.0f, 0.5f, 0.45f),
                   V { el ('b', "coarse", 12), { "glide", 0.09f }, { "cutoff", 6500.0f }, { "reso", 0.1f }, { "choMix", 0.35f },
                       { "dlyMix", 0.3f }, { "dlyTime", 4 }, { "revMix", 0.35f }, { "revSize", 0.8f } } });
      p.push_back ({ "Melodic Dubstep Lead", "Lead", v }); }

    // Drum & bass / jump up: screeching FM lead, S&H on the FM index.
    { V v = cat ({ leadBase(), E ('a', ENG_FM, R_35, 0.6f, 0.6f, 0.4f), E ('b', ENG_VACLASSIC, 0.5f, 0.7f, 0.0f, 0.8f, 0.5f),
                   V { { "fltType", FT_BP }, { "cutoff", 1800.0f }, { "reso", 0.45f }, { "fltEnv", 0.2f }, { "fltDrive", 0.6f },
                       { "glide", 0.03f }, { "choMix", 0.0f }, { "dlyMix", 0.15f }, { "revMix", 0.15f } },
                   lfo2 (SH, LD_P2, 5.8f, 0.5f), sync2 (LDV_8) });
      p.push_back ({ "Jump Up Screech", "Lead", v }); }

    // Witch house: slowed, detuned, drifting lead with a long glide and a dark, washy tail.
    { V v = cat ({ leadBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.8f), E ('b', ENG_VOCAL, 0.85f, 0.2f, 0.25f, 0.6f, 0.5f),
                   V { { "fltType", FT_LP12 }, { "cutoff", 1600.0f }, { "reso", 0.15f }, { "glide", 0.3f }, { "aAtt", 0.05f },
                       { "aRel", 1.2f }, { "dlyTime", 4 }, { "dlyMix", 0.35f }, { "dlyFb", 0.55f }, { "dlyTone", -0.6f }, { "dlyWow", 0.6f },
                       { "revMix", 0.45f }, { "revSize", 0.95f } },
                   lfo1 (DRIFT, LD_PITCH, 0.6f, 0.12f) });
      p.push_back ({ "Slowed Ghost Lead", "Lead", v }); }

    // ------------------------------------------------------------------------------- Pad
    // Synthwave: Juno-style PWM pad with a slow LFO on pulse width and heavy chorus.
    { V v = cat ({ genrePad(), E ('a', ENG_VACLASSIC, 0.5f, 0.4f, 0.3f, 0.5f), E ('b', ENG_WAVETABLE, WT_PWM, 0.5f, 0.0f, 0.4f, 0.6f),
                   V { { "cutoff", 3200.0f }, { "reso", 0.15f }, { "aAtt", 0.6f }, { "aRel", 2.5f }, { "choMix", 0.75f }, { "choDepth", 0.65f } },
                   lfo1 (TRI, LD_P2, 0.5f, 0.6f) });
      p.push_back ({ "Night Drive Juno Pad", "Pad", v }); }

    // Synthwave: string machine through worn tape - slow attack, a hint of pitch drift.
    { V v = cat ({ genrePad(), E ('a', ENG_SUPERSAW, 0.3f, 0.6f, 0.7f, 0.0f), E ('b', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.7f, 0.6f),
                   V { el ('b', "coarse", 12), { "cutoff", 2600.0f }, { "aAtt", 0.9f }, { "choMix", 0.7f }, { "dlyMix", 0.12f } },
                   lfo1 (DRIFT, LD_PITCH, 0.4f, 0.07f) });
      p.push_back ({ "VHS String Machine", "Pad", v }); }

    // Retrowave: haunting choir over a PWM bed.
    { V v = cat ({ genrePad(), E ('a', ENG_VOCAL, 0.15f, 0.4f, 0.12f, 0.8f), E ('b', ENG_VOCAL, 0.8f, 0.35f, 0.1f, 0.7f, 0.6f),
                   E ('c', ENG_WAVETABLE, WT_PWM, 0.4f, 0.0f, 0.5f, 0.4f),
                   V { el ('c', "coarse", -12), { "cutoff", 4500.0f }, { "revMix", 0.5f }, { "revSize", 0.9f } },
                   lfo2 (DRIFT, LD_VECX, 0.08f, 0.5f) });
      p.push_back ({ "Midnight Choir", "Pad", v }); }

    // Retrowave: glassy wavetable + supersaw, dark delay like rain on neon.
    { V v = cat ({ genrePad(), E ('a', ENG_WAVETABLE, WT_GLASS, 0.3f, 0.1f, 0.5f), E ('b', ENG_SUPERSAW, 0.35f, 0.5f, 0.8f, 0.0f, 0.55f),
                   V { { "cutoff", 3600.0f }, { "dlyTime", 5 }, { "dlyMix", 0.3f }, { "dlyFb", 0.55f }, { "dlyTone", -0.5f } },
                   lfo1 (DRIFT, LD_P2, 0.1f, 0.4f) });
      p.push_back ({ "Rainy Neon Pad", "Pad", v }); }

    // House: French/filter house chords - sustained saws under a slow filter sweep.
    { V v = cat ({ genrePad(), E ('a', ENG_SUPERSAW, 0.35f, 0.6f, 0.6f, 0.0f), E ('b', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.6f, 0.6f),
                   V { { "cutoff", 1200.0f }, { "reso", 0.35f }, { "fltEnv", 0.0f }, { "aAtt", 0.15f }, { "aRel", 1.0f },
                       { "choMix", 0.45f }, { "revMix", 0.2f } },
                   lfo2 (SINE, LD_CUTOFF, 0.06f, 0.45f) });
      p.push_back ({ "French Filter Pad", "Pad", v }); }

    // Trance: euphoric breakdown pad - stacked supersaws with a vocal "ah".
    { V v = cat ({ genrePad(), E ('a', ENG_SUPERSAW, 0.55f, 0.75f, 0.9f, 0.0f), E ('b', ENG_SUPERSAW, 0.4f, 0.6f, 0.9f, 0.0f, 0.5f),
                   E ('c', ENG_VOCAL, 0.0f, 0.5f, 0.1f, 0.7f, 0.45f),
                   V { el ('b', "coarse", 12), { "cutoff", 5000.0f }, { "aAtt", 1.0f }, { "aRel", 3.5f }, { "revMix", 0.45f } } });
      p.push_back ({ "Euphoric Trance Pad", "Pad", v }); }

    // Trance: gated pad - a tempo-synced amp LFO chops it into 1/16 notes.
    { V v = cat ({ genrePad(), E ('a', ENG_SUPERSAW, 0.45f, 0.7f, 0.8f, 0.0f), E ('b', ENG_WAVETABLE, WT_ANALOG, 0.3f, 0.0f, 0.4f, 0.5f),
                   V { { "cutoff", 6000.0f }, { "aAtt", 0.05f }, { "aRel", 1.0f }, { "dlyMix", 0.12f }, { "revMix", 0.3f } },
                   lfo1 (SINE, LD_AMP, 9.2f, 0.9f), sync1 (LDV_16) });
      p.push_back ({ "Trance Gate Pad", "Pad", v }); }

    // Techno: Detroit strings - bright saw ensemble, moderate attack.
    { V v = cat ({ genrePad(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.8f), E ('b', ENG_SUPERSAW, 0.3f, 0.55f, 0.7f, 0.0f, 0.6f),
                   V { el ('a', "coarse", 12), { "cutoff", 4200.0f }, { "aAtt", 0.4f }, { "aRel", 1.6f }, { "choMix", 0.6f } } });
      p.push_back ({ "Detroit Strings", "Pad", v }); }

    // Dubstep: melodic dubstep pad with a sidechain-style pump (saw LFO on amp, synced to 1/4 notes).
    { V v = cat ({ genrePad(), E ('a', ENG_SUPERSAW, 0.5f, 0.7f, 0.9f, 0.2f), E ('b', ENG_WAVETABLE, WT_GLASS, 0.5f, 0.0f, 0.6f, 0.45f),
                   V { { "cutoff", 5500.0f }, { "aAtt", 0.1f }, { "aRel", 1.5f }, { "revMix", 0.35f } },
                   lfo1 (SAW, LD_AMP, 2.333f, 0.85f), sync1 (LDV_4) });
      p.push_back ({ "Pumping Dubstep Pad", "Pad", v }); }

    // Drum & bass: liquid pad - warm wavetable and soft vocal, long reverb.
    { V v = cat ({ genrePad(), E ('a', ENG_WAVETABLE, WT_ANALOG, 0.2f, 0.0f, 0.5f), E ('b', ENG_VOCAL, 0.7f, 0.4f, 0.15f, 0.8f, 0.5f),
                   E ('c', ENG_FM, R_2, 0.15f, 0.0f, 0.0f, 0.3f),
                   V { el ('c', "coarse", 12), { "cutoff", 3000.0f }, { "aAtt", 1.4f }, { "aRel", 4.5f }, { "revMix", 0.5f }, { "revSize", 0.92f } },
                   lfo2 (DRIFT, LD_VECY, 0.07f, 0.5f) });
      p.push_back ({ "Liquid DnB Pad", "Pad", v }); }

    // ------------------------------------------------------------------------------- Keys
    // Synthwave: DX-style electric piano - FM tine with bite plus a high ratio "bark".
    { V v = cat ({ keysBase(), E ('a', ENG_FM, R_1, 0.4f, 0.0f, 0.6f), E ('b', ENG_FM, R_13, 0.15f, 0.0f, 0.8f, 0.25f),
                   V { el ('b', "dec", 0.4f), el ('b', "sus", 0.0f), { "cutoff", 9000.0f }, { "fltEnv", 0.0f }, { "choMix", 0.45f } } });
      p.push_back ({ "DX Electric Piano", "Keys", v }); }

    // Synthwave: glassy FM bells for 80s ballads.
    { V v = cat ({ keysBase(), E ('a', ENG_FM, R_35, 0.35f, 0.0f, 0.7f), E ('b', ENG_FM, R_1, 0.2f, 0.0f, 0.3f, 0.6f),
                   V { el ('a', "dec", 1.5f), el ('a', "sus", 0.0f), { "aDec", 3.5f }, { "aSus", 0.2f }, { "aRel", 2.0f },
                       { "cutoff", 10000.0f }, { "fltEnv", 0.0f }, { "dlyMix", 0.22f }, { "revMix", 0.35f } } });
      p.push_back ({ "Miami Bell Keys", "Keys", v }); }

    // Retrowave: wobbly VHS keys - drifting pitch and a wow-heavy delay.
    { V v = cat ({ keysBase(), E ('a', ENG_VACLASSIC, 1.0f, 0.5f, 0.0f, 0.0f), E ('b', ENG_FM, R_2, 0.25f, 0.0f, 0.4f, 0.5f),
                   V { { "cutoff", 4000.0f }, { "dlyMix", 0.3f }, { "dlyFb", 0.5f }, { "dlyWow", 0.7f }, { "dlyTone", -0.4f } },
                   lfo2 (DRIFT, LD_PITCH, 0.8f, 0.1f) });
      p.push_back ({ "Tape Warp Keys", "Keys", v }); }

    // House: the 90s deep house chord - short, resonant, filtered saws. Play minor 7ths.
    { V v = cat ({ stabBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.7f), E ('b', ENG_VACLASSIC, 0.5f, 0.3f, 0.0f, 0.0f, 0.5f),
                   V { { "cutoff", 700.0f }, { "reso", 0.4f }, { "fltEnv", 0.45f }, { "fDec", 0.3f }, { "aDec", 0.6f },
                       { "aSus", 0.1f }, { "dlyMix", 0.2f }, { "revMix", 0.2f } } });
      p.push_back ({ "Deep House Chord", "Keys", v }); }

    // House: punchy drawbar organ stab.
    { V v = cat ({ stabBase(), E ('a', ENG_WAVETABLE, WT_DRAWBAR, 0.7f, 0.0f, 0.2f), E ('b', ENG_FM, R_2, 0.1f, 0.0f, 0.5f, 0.4f),
                   V { { "cutoff", 7000.0f }, { "fltEnv", 0.1f }, { "aDec", 0.35f }, { "aSus", 0.15f }, { "choMix", 0.4f } } });
      p.push_back ({ "Organ Stab", "Keys", v }); }

    // House: bright FM "piano house" keys for vamping chords.
    { V v = cat ({ keysBase(), E ('a', ENG_FM, R_1, 0.5f, 0.1f, 0.8f), E ('b', ENG_FM, R_3, 0.2f, 0.0f, 0.6f, 0.4f),
                   E ('c', ENG_VACLASSIC, 1.0f, 0.5f, 0.0f, 0.0f, 0.3f),
                   V { el ('b', "dec", 0.6f), el ('b', "sus", 0.1f), { "aDec", 1.5f }, { "aSus", 0.2f }, { "aRel", 0.4f },
                       { "cutoff", 9000.0f }, { "fltEnv", 0.0f }, { "choMix", 0.2f } } });
      p.push_back ({ "Piano House Keys", "Keys", v }); }

    // Techno: dub techno chord - dark resonant stab into a long, filtered echo.
    { V v = cat ({ stabBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.6f), E ('b', ENG_WAVETABLE, WT_ANALOG, 0.4f, 0.0f, 0.3f, 0.5f),
                   V { { "cutoff", 650.0f }, { "reso", 0.45f }, { "fltEnv", 0.4f }, { "fDec", 0.25f }, { "aDec", 0.4f },
                       { "dlyTime", 3 }, { "dlyMix", 0.42f }, { "dlyFb", 0.72f }, { "dlyTone", -0.6f }, { "dlyWow", 0.3f },
                       { "revMix", 0.4f }, { "revSize", 0.85f } },
                   lfo2 (DRIFT, LD_CUTOFF, 0.15f, 0.25f) });
      p.push_back ({ "Dub Techno Chord", "Keys", v }); }

    // Drum & bass / jungle: rave chord stab - detuned saws plus FM for the old-school hit.
    { V v = cat ({ stabBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 1.0f), E ('b', ENG_FM, R_2, 0.3f, 0.3f, 0.15f, 0.45f),
                   E ('c', ENG_SUPERSAW, 0.4f, 0.6f, 0.7f, 0.0f, 0.6f),
                   V { { "cutoff", 1800.0f }, { "reso", 0.3f }, { "fltEnv", 0.4f }, { "aDec", 0.6f }, { "aSus", 0.2f }, { "revMix", 0.3f } } });
      p.push_back ({ "Rave Chord Stab", "Keys", v }); }

    // Drum & bass: atmospheric FM bells with a long tail (think mid-90s atmospheric DnB).
    { V v = cat ({ keysBase(), E ('a', ENG_FM, R_SQ2, 0.25f, 0.0f, 0.5f), E ('b', ENG_WAVETABLE, WT_BELL, 0.5f, 0.0f, 0.4f, 0.5f),
                   V { { "aDec", 4.0f }, { "aSus", 0.2f }, { "aRel", 3.0f }, { "cutoff", 7000.0f }, { "fltEnv", 0.0f },
                       { "dlyTime", 5 }, { "dlyMix", 0.3f }, { "dlyFb", 0.5f }, { "revMix", 0.5f }, { "revSize", 0.95f } } });
      p.push_back ({ "Atmospheric Bells", "Keys", v }); }

    // Witch house: funeral organ - drawbars and triangle, slow swirl, cathedral reverb.
    { V v = cat ({ keysBase(), E ('a', ENG_WAVETABLE, WT_DRAWBAR, 0.45f, 0.0f, 0.3f), E ('b', ENG_VACLASSIC, 1.0f, 0.5f, 0.3f, 0.5f, 0.5f),
                   V { el ('b', "coarse", -12), { "aAtt", 0.08f }, { "aDec", 1.0f }, { "aSus", 0.9f }, { "aRel", 2.5f },
                       { "cutoff", 2400.0f }, { "fltEnv", 0.0f }, { "choMix", 0.6f }, { "choRate", 0.2f },
                       { "revMix", 0.55f }, { "revSize", 0.97f } },
                   lfo2 (DRIFT, LD_PITCH, 0.3f, 0.06f) });
      p.push_back ({ "Funeral Organ", "Keys", v }); }

    // ------------------------------------------------------------------------------- Arp
    // Synthwave: chrome 16ths - bright saw pluck with dotted-eighth delay.
    { V v = cat ({ arpBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.5f), E ('b', ENG_VACLASSIC, 0.5f, 0.4f, 0.0f, 0.0f, 0.4f),
                   V { { "cutoff", 1400.0f }, { "reso", 0.3f }, { "fltEnv", 0.55f }, { "dlyMix", 0.3f }, { "dlyFb", 0.45f } } });
      p.push_back ({ "Chrome Arp", "Arp", v }); }

    // Retrowave: up/down PWM sequence with ping-pong echo.
    { V v = cat ({ arpBase(), E ('a', ENG_WAVETABLE, WT_PWM, 0.6f, 0.0f, 0.3f), E ('b', ENG_VACLASSIC, 0.5f, 0.6f, 0.4f, 0.0f, 0.5f),
                   V { { "arpMode", AM_UPDOWN }, { "arpOct", 1 }, { "cutoff", 1800.0f }, { "reso", 0.35f },
                       { "dlyMode", DM_ANALOG_PINGPONG }, { "dlyMix", 0.3f }, { "dlyFb", 0.5f } },
                   lfo2 (TRI, LD_P2, 0.25f, 0.5f) });
      p.push_back ({ "Grid Runner Arp", "Arp", v }); }

    // Trance: hands-up supersaw arp across three octaves.
    { V v = cat ({ arpBase(), E ('a', ENG_SUPERSAW, 0.45f, 0.7f, 0.8f, 0.0f),
                   V { { "arpMode", AM_UPDOWN }, { "arpOct", 3 }, { "cutoff", 2500.0f }, { "fltEnv", 0.5f },
                       { "dlyMix", 0.25f }, { "revMix", 0.3f } } });
      p.push_back ({ "Hands Up Arp", "Arp", v }); }

    // Trance: the classic short supersaw pluck, 1/16s.
    { V v = cat ({ arpBase(), E ('a', ENG_SUPERSAW, 0.4f, 0.65f, 0.9f, 0.0f), E ('b', ENG_FM, R_2, 0.2f, 0.0f, 0.6f, 0.35f),
                   V { el ('b', "coarse", 12), { "arpOct", 1 }, { "arpGate", 0.35f }, { "cutoff", 1600.0f }, { "fltEnv", 0.65f },
                       { "fDec", 0.18f }, { "aDec", 0.4f }, { "dlyMix", 0.3f }, { "dlyFb", 0.45f }, { "revMix", 0.35f } } });
      p.push_back ({ "Trance Pluck Arp", "Arp", v }); }

    // Techno: random-order warehouse sequence, resonant, with a drifting filter.
    { V v = cat ({ arpBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.3f, 0.0f),
                   V { { "arpMode", AM_RANDOM }, { "arpOct", 2 }, { "cutoff", 700.0f }, { "reso", 0.6f }, { "fltEnv", 0.5f },
                       { "fltDrive", 0.5f }, { "choMix", 0.0f }, { "dlyMix", 0.2f } },
                   lfo2 (DRIFT, LD_CUTOFF, 0.2f, 0.4f) });
      p.push_back ({ "Warehouse Arp", "Arp", v }); }

    // Techno: minimal blips - very short FM pings, 1/16 triplets.
    { V v = cat ({ arpBase(), E ('a', ENG_FM, R_3, 0.3f, 0.0f, 0.7f),
                   V { { "arpRate", 4 }, { "arpOct", 2 }, { "arpGate", 0.3f }, { "aDec", 0.18f }, { "aRel", 0.1f },
                       { "cutoff", 8000.0f }, { "fltEnv", 0.0f }, { "choMix", 0.0f }, { "dlyMix", 0.3f }, { "dlyTime", 2 }, { "dlyFb", 0.4f } } });
      p.push_back ({ "Minimal Blip Arp", "Arp", v }); }

    // House: deep house pluck - soft triangle + FM, 1/8 notes.
    { V v = cat ({ arpBase(), E ('a', ENG_VACLASSIC, 0.9f, 0.5f, 0.0f, 0.0f), E ('b', ENG_FM, R_1, 0.3f, 0.0f, 0.5f, 0.5f),
                   V { { "arpRate", 1 }, { "arpMode", AM_ORDER }, { "arpOct", 1 }, { "cutoff", 2500.0f }, { "fltEnv", 0.3f },
                       { "dlyMix", 0.25f }, { "revMix", 0.3f } } });
      p.push_back ({ "Deep House Pluck Arp", "Arp", v }); }

    // Drum & bass: liquid roller - glassy wavetable 1/16 arp for 174 BPM.
    { V v = cat ({ arpBase(), E ('a', ENG_WAVETABLE, WT_GLASS, 0.4f, 0.0f, 0.4f), E ('b', ENG_FM, R_4, 0.15f, 0.0f, 0.5f, 0.4f),
                   V { { "arpMode", AM_UPDOWN }, { "arpOct", 2 }, { "cutoff", 4000.0f }, { "fltEnv", 0.3f },
                       { "dlyTime", 3 }, { "dlyMix", 0.3f }, { "revMix", 0.4f }, { "revSize", 0.85f } } });
      p.push_back ({ "Liquid Roller Arp", "Arp", v }); }

    // Dubstep: laser arp - a saw LFO on pitch, synced to the 1/8 arp, zaps each note.
    { V v = cat ({ arpBase(), E ('a', ENG_VACLASSIC, 0.5f, 0.6f, 0.0f, 0.5f),
                   V { { "arpRate", 1 }, { "arpOct", 2 }, { "cutoff", 3500.0f }, { "reso", 0.3f }, { "aDec", 0.3f },
                       { "choMix", 0.0f }, { "dlyMix", 0.25f } },
                   lfo1 (SAW, LD_PITCH, 9.333f, 0.5f), sync1 (LDV_8) });
      p.push_back ({ "Laser Zap Arp", "Arp", v }); }

    // Witch house: slow descending 1/8 arp of ghostly voice + bell into a huge space.
    { V v = cat ({ arpBase(), E ('a', ENG_VOCAL, 0.9f, 0.3f, 0.3f, 0.6f), E ('b', ENG_FM, R_SQ2, 0.2f, 0.0f, 0.4f, 0.4f),
                   V { { "arpMode", AM_DOWN }, { "arpRate", 1 }, { "arpOct", 2 }, { "arpGate", 0.7f }, { "aDec", 1.2f },
                       { "aRel", 1.0f }, { "cutoff", 2500.0f }, { "dlyMode", DM_ANALOG_PINGPONG }, { "dlyTime", 4 }, { "dlyMix", 0.35f },
                       { "dlyFb", 0.55f }, { "dlyTone", -0.5f }, { "revMix", 0.55f }, { "revSize", 0.97f } } });
      p.push_back ({ "Witching Hour Arp", "Arp", v }); }

    // ------------------------------------------------------------------------------- Vector
    // Synthwave: looping wave sequence - the vector envelope steps saw > pulse > glass > choir.
    { V v = cat ({ genrePad(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.6f), E ('b', ENG_VACLASSIC, 0.5f, 0.5f, 0.0f, 0.4f),
                   E ('c', ENG_WAVETABLE, WT_GLASS, 0.5f, 0.0f, 0.4f), E ('d', ENG_VOCAL, 0.2f, 0.4f, 0.1f, 0.7f),
                   V { { "aAtt", 0.2f }, { "aRel", 2.0f }, { "cutoff", 3500.0f }, { "choMix", 0.55f },
                       { "venvOn", 1 }, { "venvLoop", 1 }, { "venvT1", 0.45f }, { "venvT2", 0.45f }, { "venvT3", 0.45f }, { "venvT4", 0.45f },
                       { "venvX0", -1.0f }, { "venvY0", 0.0f }, { "venvX1", 0.0f }, { "venvY1", 1.0f }, { "venvX2", 1.0f }, { "venvY2", 0.0f },
                       { "venvX3", 0.0f }, { "venvY3", -1.0f }, { "venvX4", -1.0f }, { "venvY4", 0.0f } } });
      p.push_back ({ "Outrun Wave Sequence", "Vector", v }); }

    // Synthwave: neon vector pad - the mod wheel sweeps from warm saws to glass.
    { V v = cat ({ genrePad(), E ('a', ENG_SUPERSAW, 0.3f, 0.5f, 0.7f, 0.0f), E ('b', ENG_WAVETABLE, WT_PWM, 0.5f, 0.0f, 0.4f),
                   E ('c', ENG_WAVETABLE, WT_GLASS, 0.6f, 0.1f, 0.5f), E ('d', ENG_VACLASSIC, 1.0f, 0.5f, 0.4f, 0.4f),
                   V { { "vecX", -0.6f }, { "cutoff", 4000.0f }, { "mwDest", MW_VECX }, { "mwAmt", 0.6f }, { "choMix", 0.6f } },
                   lfo2 (DRIFT, LD_VECY, 0.1f, 0.4f) });
      p.push_back ({ "Neon Vector Pad", "Vector", v }); }

    // Retrowave: brass on one side, choir on the other; the vector envelope swells from brass into voices.
    { V v = cat ({ genrePad(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.3f, 0.7f), E ('b', ENG_SUPERSAW, 0.35f, 0.6f, 0.6f, 0.0f),
                   E ('c', ENG_VOCAL, 0.0f, 0.4f, 0.1f, 0.8f), E ('d', ENG_VOCAL, 0.75f, 0.4f, 0.1f, 0.8f),
                   V { { "aAtt", 0.15f }, { "aRel", 2.0f }, { "cutoff", 2200.0f }, { "fltEnv", 0.4f }, { "fAtt", 0.3f }, { "fltDrive", 0.3f },
                       { "venvOn", 1 }, { "venvLoop", 0 }, { "venvT1", 0.6f }, { "venvT2", 1.5f }, { "venvT3", 2.0f }, { "venvT4", 3.0f },
                       { "venvX0", -1.0f }, { "venvY0", 0.0f }, { "venvX1", -0.5f }, { "venvY1", 0.5f }, { "venvX2", 0.3f }, { "venvY2", 0.2f },
                       { "venvX3", 0.6f }, { "venvY3", -0.3f }, { "venvX4", 0.4f }, { "venvY4", -0.2f } } });
      p.push_back ({ "Cyber Vector Brass", "Vector", v }); }

    // House: vocal-chop style morph - the vector loops between four vowels.
    { V v = cat ({ chordBase(), E ('a', ENG_VOCAL, 0.0f, 0.5f, 0.1f, 0.5f), E ('b', ENG_VOCAL, 0.25f, 0.5f, 0.1f, 0.5f),
                   E ('c', ENG_VOCAL, 0.5f, 0.5f, 0.1f, 0.5f), E ('d', ENG_VOCAL, 1.0f, 0.5f, 0.1f, 0.5f),
                   V { { "aDec", 0.6f }, { "aSus", 0.5f }, { "aRel", 0.4f }, { "cutoff", 6000.0f }, { "fltEnv", 0.0f },
                       { "venvOn", 1 }, { "venvLoop", 2 }, { "venvT1", 0.23f }, { "venvT2", 0.23f }, { "venvT3", 0.23f }, { "venvT4", 0.23f },
                       { "venvX0", -1.0f }, { "venvY0", 0.0f }, { "venvX1", 0.0f }, { "venvY1", 1.0f }, { "venvX2", 1.0f }, { "venvY2", 0.0f },
                       { "venvX3", 0.0f }, { "venvY3", -1.0f }, { "venvX4", -1.0f }, { "venvY4", 0.0f },
                       { "dlyTime", 3 }, { "dlyMix", 0.2f } } });
      p.push_back ({ "House Vox Morph", "Vector", v }); }

    // Trance: a one-shot vector sweep from supersaws through glass and bells on every chord.
    { V v = cat ({ genrePad(), E ('a', ENG_SUPERSAW, 0.55f, 0.75f, 0.9f, 0.0f), E ('b', ENG_WAVETABLE, WT_GLASS, 0.5f, 0.2f, 0.6f),
                   E ('c', ENG_FM, R_35, 0.25f, 0.0f, 0.5f), E ('d', ENG_VOCAL, 0.1f, 0.5f, 0.1f, 0.7f),
                   V { el ('c', "coarse", 12), { "aAtt", 0.4f }, { "aRel", 3.0f }, { "cutoff", 6000.0f },
                       { "venvOn", 1 }, { "venvLoop", 0 }, { "venvT1", 2.0f }, { "venvT2", 2.0f }, { "venvT3", 3.0f }, { "venvT4", 4.0f },
                       { "venvX0", -1.0f }, { "venvY0", 0.0f }, { "venvX1", -0.2f }, { "venvY1", 0.8f }, { "venvX2", 0.7f }, { "venvY2", 0.2f },
                       { "venvX3", 0.2f }, { "venvY3", -0.6f }, { "venvX4", -0.3f }, { "venvY4", 0.0f } } });
      p.push_back ({ "Trance Vector Sweep", "Vector", v }); }

    // Techno: rhythmic vector sequence - a fast looping path turns one held chord into a pattern.
    { V v = cat ({ chordBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.3f, 0.0f), E ('b', ENG_FM, R_3, 0.45f, 0.4f, 0.0f),
                   E ('c', ENG_WAVETABLE, WT_RESO, 0.6f, 0.2f, 0.0f), E ('d', ENG_VACLASSIC, 0.5f, 0.8f, 0.0f, 0.0f),
                   V { { "cutoff", 1600.0f }, { "reso", 0.4f }, { "fltDrive", 0.5f }, { "fltEnv", 0.2f }, { "choMix", 0.0f },
                       { "venvOn", 1 }, { "venvLoop", 1 }, { "venvT1", 0.125f }, { "venvT2", 0.125f }, { "venvT3", 0.125f }, { "venvT4", 0.125f },
                       { "venvX0", -1.0f }, { "venvY0", 0.0f }, { "venvX1", 1.0f }, { "venvY1", 0.0f }, { "venvX2", 0.0f }, { "venvY2", 1.0f },
                       { "venvX3", 0.0f }, { "venvY3", -1.0f }, { "venvX4", -1.0f }, { "venvY4", 0.0f },
                       { "dlyTime", 3 }, { "dlyMix", 0.25f }, { "dlyFb", 0.45f } } });
      p.push_back ({ "Techno Vector Sequence", "Vector", v }); }

    // Dubstep: formant wobble - an LFO swings the vector between "oh" and "ee" voices over a growl.
    { V v = cat ({ bassBase(), E ('a', ENG_VOCAL, 0.75f, 0.3f, 0.0f, 0.4f), E ('b', ENG_VACLASSIC, 0.0f, 0.5f, 0.5f, 0.7f),
                   E ('c', ENG_VOCAL, 0.45f, 0.5f, 0.0f, 0.4f), E ('d', ENG_FM, R_1, 0.5f, 0.6f, 0.0f),
                   V { { "cutoff", 1800.0f }, { "reso", 0.3f }, { "fltEnv", 0.0f }, { "fltDrive", 0.7f }, { "glide", 0.05f },
                       { "mwDest", MW_LFO1 }, { "mwAmt", 0.4f } },
                   lfo1 (SINE, LD_VECX, 2.333f, 0.8f), lfo2 (SINE, LD_CUTOFF, 4.667f, 0.2f), sync1 (LDV_4), sync2 (LDV_8) });
      p.push_back ({ "Formant Wobble Vector", "Vector", v }); }

    // Drum & bass: neuro morph - a slow LFO drags the vector from Reese to FM metal and back.
    { V v = cat ({ bassBase(), E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.4f, 1.0f), E ('b', ENG_FM, R_2, 0.5f, 0.75f, 0.0f, 0.6f),
                   E ('c', ENG_WAVETABLE, WT_SYNC, 0.5f, 0.3f, 0.4f, 0.6f), E ('d', ENG_SUPERSAW, 0.3f, 0.6f, 0.2f, 0.4f),
                   V { el ('a', "fine", -10.0f), el ('d', "fine", 10.0f), { "cutoff", 1100.0f }, { "reso", 0.3f }, { "fltDrive", 0.75f },
                       { "fltEnv", 0.1f }, { "glide", 0.04f }, { "mwDest", MW_VECY }, { "mwAmt", 0.5f } },
                   lfo1 (TRI, LD_VECX, 0.6f, 0.8f), lfo2 (TRI, LD_P2, 1.45f, 0.4f) });
      p.push_back ({ "Neuro Vector Morph", "Vector", v }); }

    // Witch house: a coven of voices - four detuned choirs drifting around the diamond.
    { V v = cat ({ genrePad(), E ('a', ENG_VOCAL, 0.75f, 0.2f, 0.2f, 0.9f), E ('b', ENG_VOCAL, 1.0f, 0.15f, 0.25f, 0.8f),
                   E ('c', ENG_VOCAL, 0.5f, 0.25f, 0.2f, 0.9f), E ('d', ENG_SUPERSAW, 0.2f, 0.5f, 0.6f, 0.0f, 0.5f),
                   V { el ('a', "coarse", -12), el ('d', "coarse", -12), { "cutoff", 2200.0f }, { "aAtt", 1.8f }, { "aRel", 6.0f },
                       { "dlyMix", 0.25f }, { "dlyFb", 0.6f }, { "dlyTone", -0.7f }, { "dlyTime", 6 },
                       { "revMix", 0.6f }, { "revSize", 1.0f } },
                   lfo1 (DRIFT, LD_VECX, 0.07f, 0.8f), lfo2 (DRIFT, LD_VECY, 0.05f, 0.8f) });
      p.push_back ({ "Coven Choir", "Vector", v }); }

    // Witch house: hex drift - back-and-forth vector envelope between dark FM, choir, drone saw and glass.
    { V v = cat ({ genrePad(), E ('a', ENG_FM, R_SQ2, 0.3f, 0.2f, 0.0f), E ('b', ENG_VOCAL, 0.9f, 0.2f, 0.35f, 0.7f),
                   E ('c', ENG_SUPERSAW, 0.25f, 0.5f, 0.8f, 0.3f), E ('d', ENG_WAVETABLE, WT_GLASS, 0.7f, 0.3f, 0.5f),
                   V { el ('c', "coarse", -12), { "cutoff", 2000.0f }, { "reso", 0.25f }, { "aAtt", 2.0f }, { "aRel", 6.0f },
                       { "venvOn", 1 }, { "venvLoop", 2 }, { "venvT1", 3.0f }, { "venvT2", 4.0f }, { "venvT3", 3.0f }, { "venvT4", 5.0f },
                       { "venvX0", -0.8f }, { "venvY0", 0.0f }, { "venvX1", 0.0f }, { "venvY1", 0.8f }, { "venvX2", 0.8f }, { "venvY2", 0.0f },
                       { "venvX3", 0.0f }, { "venvY3", -0.8f }, { "venvX4", 0.0f }, { "venvY4", 0.0f },
                       { "dlyMix", 0.3f }, { "dlyFb", 0.65f }, { "dlyTone", -0.6f }, { "dlyWow", 0.5f }, { "revMix", 0.55f }, { "revSize", 0.98f } },
                   lfo1 (DRIFT, LD_PITCH, 0.25f, 0.08f) });
      p.push_back ({ "Hex Vector Drift", "Vector", v }); }

    // ------------------------------------------------------------------------------- Texture
    // Retrowave: dystopian drone - low saws, dark self-feeding delay and a slow filter tide.
    { V v = cat ({ genrePad(), E ('a', ENG_SUPERSAW, 0.4f, 0.6f, 0.8f, 0.4f), E ('b', ENG_VACLASSIC, 0.5f, 0.6f, 0.0f, 0.8f, 0.6f),
                   V { el ('a', "coarse", -12), { "cutoff", 700.0f }, { "reso", 0.4f }, { "fltDrive", 0.4f }, { "aAtt", 3.0f }, { "aRel", 7.0f },
                       { "dlyTime", 6 }, { "dlyMix", 0.35f }, { "dlyFb", 0.85f }, { "dlyTone", -0.6f }, { "dlyWow", 0.4f },
                       { "revMix", 0.5f }, { "revSize", 0.95f } },
                   lfo2 (SINE, LD_CUTOFF, 0.05f, 0.5f) });
      p.push_back ({ "Dystopia Drone", "Texture", v }); }

    // Techno: Berlin drone - resonant wavetable hum, S&H filter movement, warehouse reverb.
    { V v = cat ({ genrePad(), E ('a', ENG_WAVETABLE, WT_RESO, 0.4f, 0.2f, 0.4f), E ('b', ENG_FM, R_05, 0.4f, 0.5f, 0.0f, 0.5f),
                   V { { "cutoff", 900.0f }, { "reso", 0.55f }, { "fltDrive", 0.5f }, { "aAtt", 2.0f }, { "aRel", 5.0f }, { "choMix", 0.0f },
                       { "revMix", 0.45f }, { "revSize", 0.9f }, { "revDamp", 0.7f } },
                   lfo1 (SH, LD_CUTOFF, 0.5f, 0.3f), lfo2 (DRIFT, LD_P2, 0.1f, 0.5f) });
      p.push_back ({ "Berlin Drone", "Texture", v }); }

    // Techno: rumble - a low triangle through a big, dark, damped reverb. Hold low notes under the kick.
    { V v = cat ({ genrePad(), E ('a', ENG_VACLASSIC, 1.0f, 0.5f, 0.5f, 0.0f), E ('b', ENG_FM, R_1, 0.2f, 0.0f, 0.0f, 0.5f),
                   V { { "cutoff", 300.0f }, { "reso", 0.2f }, { "fltDrive", 0.6f }, { "fltEnv", 0.0f }, { "aAtt", 0.01f }, { "aRel", 2.0f },
                       { "choMix", 0.0f }, { "dlyOn", 0 }, { "revMix", 0.6f }, { "revSize", 0.85f }, { "revDamp", 0.9f }, { "revPre", 0.0f } },
                   lfo2 (SINE, LD_CUTOFF, 0.12f, 0.25f) });
      p.push_back ({ "Rumble Sub", "Texture", v }); }

    // Synthwave: neon rain - random filter blips on a glassy tone through ping-pong echoes.
    { V v = cat ({ genrePad(), E ('a', ENG_WAVETABLE, WT_GLASS, 0.6f, 0.0f, 0.4f), E ('b', ENG_FM, R_7, 0.2f, 0.0f, 0.5f, 0.4f),
                   V { { "fltType", FT_BP }, { "cutoff", 2000.0f }, { "reso", 0.55f }, { "fltEnv", 0.0f },
                       { "dlyMode", DM_ANALOG_PINGPONG }, { "dlyTime", 2 }, { "dlyMix", 0.4f }, { "dlyFb", 0.6f } },
                   lfo1 (SH, LD_CUTOFF, 6.0f, 0.6f) });
      p.push_back ({ "Neon Rain FX", "Texture", v }); }

    // House: filter sweep riser - a 16-second triangle LFO slowly opens and closes the filter over bright supersaws.
    { V v = cat ({ genrePad(), E ('a', ENG_SUPERSAW, 0.6f, 0.8f, 0.9f, 0.0f), E ('b', ENG_VOCAL, 0.5f, 0.5f, 0.6f, 0.6f, 0.4f),
                   V { { "cutoff", 1200.0f }, { "reso", 0.4f }, { "fltEnv", 0.0f }, { "aAtt", 0.5f }, { "aRel", 2.0f } },
                   lfo2 (TRI, LD_CUTOFF, 0.0625f, 0.6f) });
      p.push_back ({ "Filter Sweep Riser", "Texture", v }); }

    // Trance: shimmering breakdown air - high glass and vocal breath with lots of space.
    { V v = cat ({ genrePad(), E ('a', ENG_WAVETABLE, WT_GLASS, 0.8f, 0.2f, 0.7f), E ('b', ENG_VOCAL, 0.4f, 0.8f, 0.7f, 0.8f, 0.5f),
                   V { el ('a', "coarse", 12), { "cutoff", 7000.0f }, { "aAtt", 3.0f }, { "aRel", 6.0f },
                       { "dlyMix", 0.3f }, { "dlyFb", 0.6f }, { "revMix", 0.6f }, { "revSize", 1.0f } },
                   lfo1 (DRIFT, LD_P2, 0.2f, 0.5f) });
      p.push_back ({ "Breakdown Shimmer", "Texture", v }); }

    // Dubstep: tearout screech FX - S&H on the FM index through a resonant band-pass.
    { V v = cat ({ genrePad(), E ('a', ENG_FM, R_35, 0.6f, 0.8f, 0.0f), E ('b', ENG_VACLASSIC, 0.5f, 0.8f, 0.0f, 1.0f, 0.5f),
                   V { { "fltType", FT_BP }, { "cutoff", 1500.0f }, { "reso", 0.6f }, { "fltDrive", 0.8f }, { "fltEnv", 0.0f },
                       { "aAtt", 0.01f }, { "aRel", 0.8f }, { "choMix", 0.0f }, { "dlyMix", 0.2f } },
                   lfo1 (SH, LD_P2, 9.333f, 0.6f), lfo2 (SH, LD_CUTOFF, 4.667f, 0.4f), sync1 (LDV_16), sync2 (LDV_8) });
      p.push_back ({ "Tearout Screech FX", "Texture", v }); }

    // Drum & bass: jungle atmosphere - a breathy vocal wash with dub echoes.
    { V v = cat ({ genrePad(), E ('a', ENG_VOCAL, 0.3f, 0.4f, 0.55f, 0.8f), E ('b', ENG_WAVETABLE, WT_VOX, 0.5f, 0.0f, 0.5f, 0.5f),
                   V { { "cutoff", 2800.0f }, { "aAtt", 2.0f }, { "aRel", 5.0f }, { "dlyTime", 5 }, { "dlyMix", 0.35f }, { "dlyFb", 0.65f },
                       { "dlyTone", -0.4f }, { "dlyWow", 0.45f }, { "revMix", 0.5f } },
                   lfo2 (DRIFT, LD_P2, 0.15f, 0.6f) });
      p.push_back ({ "Jungle Atmosphere", "Texture", v }); }

    // Witch house: haunted music box - small FM bells, warped tape echo and drifting pitch.
    { V v = cat ({ keysBase(), E ('a', ENG_FM, R_4, 0.4f, 0.0f, 0.6f), E ('b', ENG_FM, R_7, 0.2f, 0.0f, 0.4f, 0.5f),
                   V { el ('a', "coarse", 12), el ('b', "coarse", 12), { "aDec", 3.5f }, { "aSus", 0.1f }, { "aRel", 1.5f }, { "cutoff", 6000.0f },
                       { "fltEnv", 0.0f }, { "dlyTime", 4 }, { "dlyMix", 0.35f }, { "dlyFb", 0.55f }, { "dlyWow", 0.8f }, { "dlyTone", -0.5f },
                       { "revMix", 0.55f }, { "revSize", 0.95f }, { "mwDest", MW_OFF } },
                   lfo1 (DRIFT, LD_PITCH, 0.5f, 0.12f) });
      p.push_back ({ "Haunted Music Box", "Texture", v }); }

    // Witch house: occult drone - an octave-down choir and saws, delay just past self-oscillation.
    { V v = cat ({ genrePad(), E ('a', ENG_VOCAL, 1.0f, 0.1f, 0.3f, 0.9f), E ('b', ENG_SUPERSAW, 0.35f, 0.6f, 0.7f, 0.5f, 0.6f),
                   E ('c', ENG_WAVETABLE, WT_VOX, 0.3f, 0.2f, 0.6f, 0.5f),
                   V { el ('a', "coarse", -12), el ('b', "coarse", -12), { "cutoff", 1100.0f }, { "reso", 0.35f }, { "aAtt", 3.0f },
                       { "aRel", 8.0f }, { "dlyTime", 7 }, { "dlyMix", 0.3f }, { "dlyFb", 1.0f }, { "dlyDrive", 0.6f }, { "dlyTone", -0.7f },
                       { "revMix", 0.6f }, { "revSize", 1.0f } },
                   lfo2 (DRIFT, LD_CUTOFF, 0.06f, 0.4f) });
      p.push_back ({ "Occult Drone", "Texture", v }); }

    // Genre presets that use only element A, or only A and B, centre the vector on those elements so they
    // play at full weight (and the pad shows where the sound is). Presets that move the vector are left alone.
    for (size_t i = kGenreStart; i < p.size(); ++i)
    {
        auto& vals = p[i].values;
        auto get = [&] (const std::string& id, float def) {
            float v = def;
            for (auto& kv : vals) if (kv.first == id) v = kv.second;
            return v;
        };
        auto movesVector = [&] (const char* dest, const char* amt) {
            const float d = get (dest, -1.0f);
            return (d == LD_VECX || d == LD_VECY) && get (amt, 0.0f) > 0.0f;
        };
        if (get ("venvOn", 0) > 0.5f || movesVector ("l1Dest", "l1Amt") || movesVector ("l2Dest", "l2Amt")) continue;
        const int mw = (int) get ("mwDest", MW_LFO1);
        if (mw == MW_VECX || mw == MW_VECY) continue;
        const bool a = get ("a_level", 0) > 0, b = get ("b_level", 0) > 0, c = get ("c_level", 0) > 0, d = get ("d_level", 0) > 0;
        if (c || d || ! a) continue;
        vals.push_back ({ "vecX", b ? -0.5f : -1.0f });
        vals.push_back ({ "vecY", b ? 0.5f : 0.0f });
    }

    // 1.4 Dreamscapes bank: 50 airy, dreamy, dark and lush pads, keys, basses and leads. They come after the vector
    // centring above on purpose: they were voiced and level-matched with the vector exactly where they set it.
    // ------------------------------------------------------------- Dreamscapes (1.4): Pad
    // Airy: glass wavetable and an "oo" choir drifting across the vector, octave-up supersaw shimmer.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_WAVETABLE, WT_GLASS, 0.35f, 0.1f, 0.6f), E ('b', ENG_VOCAL, 0.75f, 0.45f, 0.2f, 0.85f, 0.8f),
        E ('c', ENG_SUPERSAW, 0.3f, 0.5f, 0.9f, 0.0f, 0.45f), E ('d', ENG_WAVETABLE, WT_PWM, 0.4f, 0.0f, 0.5f, 0.7f),
        V { el ('c', "coarse", 12), el ('d', "coarse", -12), { "cutoff", 5200.0f }, { "reso", 0.12f },
            { "aAtt", 2.2f }, { "aRel", 6.0f }, { "revMix", 0.52f }, { "revSize", 0.95f }, { "revPre", 60.0f } },
        lfo1 (DRIFT, LD_VECX, 0.07f, 0.55f), lfo2 (DRIFT, LD_VECY, 0.05f, 0.5f) });
      p.push_back ({ "Glass Cathedral", "Pad", v }); }
    // Dark + lush: detuned saws and a PWM bed under a closed, slowly breathing low-pass.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_SUPERSAW, 0.4f, 0.65f, 0.85f, 0.3f), E ('b', ENG_VACLASSIC, 0.5f, 0.35f, 0.3f, 0.7f, 0.7f),
        V { { "cutoff", 1300.0f }, { "reso", 0.22f }, { "fltEnv", 0.25f }, { "fltDrive", 0.2f },
            { "choMix", 0.6f }, { "revDamp", 0.7f } },
        lfo1 (TRI, LD_P2, 0.25f, 0.5f), lfo2 (SINE, LD_CUTOFF, 0.05f, 0.3f) });
      p.push_back ({ "Velvet Dusk", "Pad", v }); }
    // Dreamy: a slow looping vector journey through four different timbres.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_WAVETABLE, WT_ANALOG, 0.3f, 0.0f, 0.6f), E ('b', ENG_WAVETABLE, WT_VOX, 0.5f, 0.2f, 0.6f),
        E ('c', ENG_VOCAL, 0.5f, 0.5f, 0.3f, 0.8f), E ('d', ENG_FM, R_2, 0.2f, 0.1f, 0.0f, 0.8f),
        V { el ('d', "coarse", 12), { "cutoff", 3800.0f }, { "reso", 0.15f }, { "aAtt", 2.0f }, { "aRel", 6.0f } },
        venv (2, 4.0f, 5.0f, 4.0f, 6.0f, { -0.8f, 0.0f, 0.0f, 0.8f, 0.8f, 0.0f, 0.0f, -0.8f, -0.3f, 0.3f }),
        lfo2 (DRIFT, LD_CUTOFF, 0.1f, 0.2f) });
      p.push_back ({ "Nebula Drift", "Pad", v }); }
    // Airy + cold: inharmonic FM (root-2 ratio) shimmer over glass, long dark tail.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_WAVETABLE, WT_GLASS, 0.6f, 0.2f, 0.5f), E ('b', ENG_FM, R_SQ2, 0.18f, 0.0f, 0.1f, 0.55f),
        E ('c', ENG_VACLASSIC, 1.0f, 0.5f, 0.0f, 0.5f, 0.5f),
        V { el ('b', "coarse", 12), el ('c', "coarse", -12), { "fltType", FT_LP12 }, { "cutoff", 6500.0f }, { "reso", 0.1f },
            { "aAtt", 2.5f }, { "aRel", 7.0f }, { "revMix", 0.55f }, { "revSize", 0.97f }, { "revDamp", 0.3f } },
        lfo1 (DRIFT, LD_P2, 0.12f, 0.4f) });
      p.push_back ({ "Frozen Lake", "Pad", v }); }
    // Dark: a sub-heavy saw drone pad under a low resonant filter that drifts on its own.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_SUPERSAW, 0.35f, 0.6f, 0.7f, 0.6f), E ('b', ENG_VACLASSIC, 0.0f, 0.5f, 0.6f, 0.8f, 0.7f),
        V { el ('b', "coarse", -12), { "cutoff", 520.0f }, { "reso", 0.35f }, { "fltDrive", 0.3f }, { "fltEnv", 0.1f },
            { "aAtt", 2.5f }, { "aRel", 6.0f }, { "revDamp", 0.8f }, { "dlyTone", -0.7f } },
        lfo1 (DRIFT, LD_CUTOFF, 0.15f, 0.35f) });
      p.push_back ({ "Deep Abyss", "Pad", v }); }
    // Airy: breathy female-style "ah" and "ee" voices, open filter, lots of air.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_VOCAL, 0.0f, 0.6f, 0.55f, 0.8f), E ('b', ENG_VOCAL, 0.5f, 0.65f, 0.5f, 0.8f, 0.8f),
        E ('c', ENG_WAVETABLE, WT_GLASS, 0.2f, 0.0f, 0.4f, 0.35f),
        V { el ('c', "coarse", 12), { "cutoff", 9000.0f }, { "reso", 0.05f }, { "aAtt", 1.8f },
            { "revMix", 0.5f }, { "revSize", 0.93f } },
        lfo2 (DRIFT, LD_VECX, 0.09f, 0.6f) });
      p.push_back ({ "Angel Breath", "Pad", v }); }
    // Lush: classic string-ensemble with a slow bow and heavy chorus.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_SUPERSAW, 0.3f, 0.7f, 0.8f, 0.0f), E ('b', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.8f, 0.6f),
        V { el ('b', "coarse", 12), { "cutoff", 3200.0f }, { "reso", 0.1f }, { "aAtt", 1.1f }, { "aRel", 3.5f },
            { "choMix", 0.75f }, { "choDepth", 0.7f } },
        lfo1 (DRIFT, LD_PITCH, 0.3f, 0.05f) });
      p.push_back ({ "Moonlit Strings", "Pad", v }); }
    // Dreamy: PWM and bell tables swapped by a slow vector LFO into a wide ping-pong delay.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_WAVETABLE, WT_PWM, 0.5f, 0.1f, 0.6f), E ('c', ENG_WAVETABLE, WT_BELL, 0.3f, 0.2f, 0.5f, 0.6f),
        V { el ('c', "coarse", 12), { "cutoff", 4200.0f }, { "dlyMode", DM_ANALOG_PINGPONG }, { "dlyTime", 5 },
            { "dlyMix", 0.28f }, { "dlyFb", 0.55f }, { "dlyWow", 0.35f } },
        lfo2 (SINE, LD_VECX, 0.06f, 0.9f) });
      p.push_back ({ "Lucid Dream", "Pad", v }); }
    // Dark: low "oo"/"oh" choir with the formants pushed down. Haunted, slow.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_VOCAL, 1.0f, 0.15f, 0.12f, 0.9f), E ('b', ENG_VOCAL, 0.75f, 0.2f, 0.1f, 0.85f, 0.8f),
        E ('c', ENG_VACLASSIC, 1.0f, 0.5f, 0.5f, 0.0f, 0.4f),
        V { el ('c', "coarse", -12), { "cutoff", 2200.0f }, { "reso", 0.1f }, { "aAtt", 2.2f }, { "aRel", 6.0f },
            { "revDamp", 0.75f }, { "revMix", 0.5f } },
        lfo2 (DRIFT, LD_VECX, 0.06f, 0.5f) });
      p.push_back ({ "Black Velvet Choir", "Pad", v }); }
    // Airy: a high-passed supersaw veil with an FM shimmer an octave up.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_SUPERSAW, 0.5f, 0.75f, 1.0f, 0.0f), E ('b', ENG_FM, R_3, 0.2f, 0.05f, 0.0f, 0.45f),
        V { el ('b', "coarse", 12), { "fltType", FT_HP }, { "cutoff", 380.0f }, { "reso", 0.1f }, { "fltEnv", 0.0f },
            { "aAtt", 2.0f }, { "revMix", 0.5f }, { "revSize", 0.94f }, { "revDamp", 0.25f } },
        lfo1 (DRIFT, LD_PITCH, 0.2f, 0.04f) });
      p.push_back ({ "Aurora Veil", "Pad", v }); }
    // Dark + dreamy: resonant wavetable heard from underwater - a slow sine sweeps the cutoff.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_WAVETABLE, WT_RESO, 0.4f, 0.2f, 0.6f), E ('b', ENG_SUPERSAW, 0.3f, 0.5f, 0.7f, 0.3f, 0.6f),
        V { { "cutoff", 700.0f }, { "reso", 0.45f }, { "fltEnv", 0.0f }, { "revMod", 0.9f }, { "revDamp", 0.7f },
            { "dlyTone", -0.7f }, { "dlyWow", 0.5f } },
        lfo1 (SINE, LD_CUTOFF, 0.08f, 0.45f), lfo2 (DRIFT, LD_P2, 0.1f, 0.4f) });
      p.push_back ({ "Submerged", "Pad", v }); }
    // Lush + warm: soft analog wavetable with a triangle body, gentle and wide.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_WAVETABLE, WT_ANALOG, 0.2f, 0.0f, 0.7f), E ('b', ENG_VACLASSIC, 0.85f, 0.5f, 0.3f, 0.6f, 0.7f),
        V { { "cutoff", 2600.0f }, { "reso", 0.1f }, { "choMix", 0.65f }, { "aAtt", 1.3f } },
        lfo2 (DRIFT, LD_P2, 0.08f, 0.35f) });
      p.push_back ({ "Silk Horizon", "Pad", v }); }
    // Dreamy: the vector envelope fades a warm pad into a bed of high FM bells and back.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_SUPERSAW, 0.35f, 0.6f, 0.8f, 0.0f), E ('b', ENG_FM, R_35, 0.3f, 0.0f, 0.3f),
        E ('c', ENG_FM, R_7, 0.2f, 0.0f, 0.2f, 0.8f), E ('d', ENG_WAVETABLE, WT_GLASS, 0.5f, 0.0f, 0.5f),
        V { el ('b', "coarse", 12), el ('c', "coarse", 24), { "cutoff", 6000.0f }, { "aAtt", 1.5f }, { "aRel", 6.0f },
            { "dlyMode", DM_ANALOG_PINGPONG }, { "dlyMix", 0.25f }, { "dlyFb", 0.55f } },
        venv (1, 5.0f, 4.0f, 5.0f, 4.0f, { -0.9f, 0.0f, 0.0f, 0.7f, 0.6f, 0.0f, 0.0f, -0.5f, -0.9f, 0.0f }) });
      p.push_back ({ "Starfall Shimmer", "Pad", v }); }
    // Dark: hollow band-passed drone - sub-octave FM and a triangle, very slow.
    { V v = cat ({ dreamPadBase(),
        E ('a', ENG_VACLASSIC, 1.0f, 0.5f, 0.4f, 0.6f), E ('b', ENG_FM, R_05, 0.35f, 0.2f, 0.2f, 0.7f),
        E ('c', ENG_WAVETABLE, WT_VOX, 0.7f, 0.3f, 0.5f, 0.5f),
        V { { "fltType", FT_BP }, { "cutoff", 750.0f }, { "reso", 0.35f }, { "fltEnv", 0.1f }, { "aAtt", 3.0f },
            { "aRel", 7.0f }, { "revDamp", 0.8f }, { "revMix", 0.5f } },
        lfo1 (DRIFT, LD_CUTOFF, 0.12f, 0.35f), lfo2 (DRIFT, LD_VECX, 0.05f, 0.6f) });
      p.push_back ({ "Hollow Earth", "Pad", v }); }
    // ------------------------------------------------------------- Dreamscapes (1.4): Keys
    // Dreamy: FM electric piano with soft tine, chorus and a wobbly tape echo.
    { V v = cat ({ dreamKeysBase(),
        E ('a', ENG_FM, R_1, 0.32f, 0.0f, 0.45f), E ('b', ENG_FM, R_13, 0.1f, 0.0f, 0.6f, 0.18f),
        V { el ('b', "dec", 0.35f), el ('b', "sus", 0.0f), { "cutoff", 5000.0f }, { "fltEnv", 0.1f },
            { "choMix", 0.55f }, { "dlyMix", 0.25f }, { "dlyWow", 0.45f }, { "dlyTone", -0.5f } },
        lfo2 (DRIFT, LD_PITCH, 0.5f, 0.04f) });
      p.push_back ({ "Dream Rhodes", "Keys", v }); }
    // Airy: soft FM bells that ring into a big, bright room.
    { V v = cat ({ dreamKeysBase(),
        E ('a', ENG_FM, R_35, 0.28f, 0.0f, 0.6f), E ('b', ENG_WAVETABLE, WT_BELL, 0.3f, 0.0f, 0.3f, 0.55f),
        V { el ('a', "dec", 2.0f), el ('a', "sus", 0.0f), { "aDec", 4.0f }, { "aSus", 0.15f }, { "aRel", 2.5f },
            { "cutoff", 9000.0f }, { "fltEnv", 0.0f }, { "dlyMix", 0.24f }, { "dlyTime", 4 }, { "revMix", 0.45f }, { "revSize", 0.88f } } });
      p.push_back ({ "Lullaby Bells", "Keys", v }); }
    // Dark: muted felt piano - soft attack, short decay, closed filter.
    { V v = cat ({ dreamKeysBase(),
        E ('a', ENG_VACLASSIC, 1.0f, 0.5f, 0.2f, 0.0f), E ('b', ENG_FM, R_1, 0.25f, 0.0f, 0.3f, 0.7f),
        E ('c', ENG_FM, R_4, 0.1f, 0.0f, 0.0f, 0.2f),
        V { el ('c', "dec", 0.25f), el ('c', "sus", 0.0f), { "aAtt", 0.006f }, { "aDec", 1.8f }, { "aSus", 0.1f }, { "aRel", 0.9f },
            { "cutoff", 1500.0f }, { "fltEnv", 0.25f }, { "fDec", 0.5f }, { "fSus", 0.1f }, { "choMix", 0.2f },
            { "revDamp", 0.75f }, { "dlyMix", 0.12f } } });
      p.push_back ({ "Dark Felt Piano", "Keys", v }); }
    // Airy: glass harp - glass wavetable and a 4:1 FM chime.
    { V v = cat ({ dreamKeysBase(),
        E ('a', ENG_WAVETABLE, WT_GLASS, 0.55f, 0.1f, 0.3f), E ('b', ENG_FM, R_4, 0.22f, 0.0f, 0.5f, 0.45f),
        V { el ('b', "dec", 0.9f), el ('b', "sus", 0.0f), { "aDec", 3.5f }, { "aSus", 0.2f }, { "aRel", 2.2f },
            { "cutoff", 8000.0f }, { "dlyMode", DM_ANALOG_PINGPONG }, { "dlyMix", 0.22f }, { "revMix", 0.42f } } });
      p.push_back ({ "Glass Harp", "Keys", v }); }
    // Dark + lush: Wurli-style reedy keys, filtered and slowly drifting.
    { V v = cat ({ dreamKeysBase(),
        E ('a', ENG_VACLASSIC, 0.5f, 0.35f, 0.0f, 0.0f), E ('b', ENG_FM, R_1, 0.45f, 0.15f, 0.6f, 0.6f),
        V { { "cutoff", 2200.0f }, { "reso", 0.15f }, { "fltEnv", 0.3f }, { "fDec", 0.7f }, { "fSus", 0.25f },
            { "choMix", 0.45f }, { "dlyTone", -0.5f } },
        lfo2 (SINE, LD_AMP, 4.5f, 0.15f) });
      p.push_back ({ "Midnight Wurli", "Keys", v }); }
    // Airy: celesta an octave up - pure, sparkly, short.
    { V v = cat ({ dreamKeysBase(),
        E ('a', ENG_FM, R_7, 0.18f, 0.0f, 0.5f), E ('b', ENG_FM, R_3, 0.15f, 0.0f, 0.3f, 0.7f),
        V { el ('a', "coarse", 12), el ('b', "coarse", 12), el ('a', "dec", 0.6f), el ('a', "sus", 0.0f),
            { "aDec", 2.2f }, { "aSus", 0.0f }, { "aRel", 1.6f }, { "cutoff", 11000.0f }, { "fltEnv", 0.0f },
            { "dlyMix", 0.22f }, { "revMix", 0.4f } } });
      p.push_back ({ "Celestial Celesta", "Keys", v }); }
    // Dreamy: hazy keys through worn tape - pitch drift and a very wobbly delay.
    { V v = cat ({ dreamKeysBase(),
        E ('a', ENG_VACLASSIC, 0.85f, 0.5f, 0.2f, 0.4f), E ('b', ENG_SUPERSAW, 0.2f, 0.4f, 0.6f, 0.0f, 0.4f),
        V { { "cutoff", 2800.0f }, { "aSus", 0.4f }, { "dlyMix", 0.32f }, { "dlyFb", 0.5f }, { "dlyWow", 0.85f },
            { "dlyTone", -0.6f }, { "choMix", 0.5f } },
        lfo2 (DRIFT, LD_PITCH, 0.7f, 0.12f) });
      p.push_back ({ "Hazy Tape Keys", "Keys", v }); }
    // Dark: drawbar organ in a cold stone room with a slow rotary-ish shimmer.
    { V v = cat ({ dreamKeysBase(),
        E ('a', ENG_WAVETABLE, WT_DRAWBAR, 0.35f, 0.0f, 0.3f), E ('b', ENG_WAVETABLE, WT_DRAWBAR, 0.7f, 0.0f, 0.3f, 0.5f),
        V { el ('b', "coarse", -12), { "aAtt", 0.01f }, { "aDec", 1.0f }, { "aSus", 1.0f }, { "aRel", 0.6f },
            { "cutoff", 2400.0f }, { "fltEnv", 0.0f }, { "choMix", 0.6f }, { "choRate", 1.2f }, { "revDamp", 0.7f }, { "revMix", 0.4f } },
        lfo2 (SINE, LD_PAN, 1.1f, 0.35f) });
      p.push_back ({ "Shadow Organ", "Keys", v }); }
    // Dark + dreamy: resonant FM keys sinking under a slowly sweeping low-pass.
    { V v = cat ({ dreamKeysBase(),
        E ('a', ENG_FM, R_2, 0.4f, 0.1f, 0.5f), E ('b', ENG_VACLASSIC, 1.0f, 0.5f, 0.0f, 0.0f, 0.5f),
        V { { "cutoff", 900.0f }, { "reso", 0.45f }, { "fltEnv", 0.35f }, { "aSus", 0.35f }, { "revMod", 0.9f },
            { "dlyTone", -0.7f }, { "dlyMix", 0.25f } },
        lfo2 (SINE, LD_CUTOFF, 0.15f, 0.3f) });
      p.push_back ({ "Underwater Keys", "Keys", v }); }
    // Airy: soft mallets with a breath of vocal noise on the attack.
    { V v = cat ({ dreamKeysBase(),
        E ('a', ENG_FM, R_4, 0.3f, 0.0f, 0.4f), E ('b', ENG_VOCAL, 0.5f, 0.6f, 0.7f, 0.5f, 0.35f),
        E ('c', ENG_FM, R_1, 0.0f, 0.0f, 0.0f, 0.6f),
        V { el ('a', "dec", 0.5f), el ('a', "sus", 0.0f), el ('b', "dec", 0.3f), el ('b', "sus", 0.0f),
            { "aDec", 2.0f }, { "aSus", 0.0f }, { "aRel", 1.5f }, { "cutoff", 7000.0f }, { "dlyTime", 4 }, { "revMix", 0.42f } } });
      p.push_back ({ "Ether Mallets", "Keys", v }); }
    // Lush: warm poly keys - a held chord blooms with supersaw and filter movement.
    { V v = cat ({ dreamKeysBase(),
        E ('a', ENG_SUPERSAW, 0.3f, 0.6f, 0.7f, 0.0f), E ('b', ENG_VACLASSIC, 0.5f, 0.4f, 0.3f, 0.6f, 0.6f),
        V { { "aDec", 2.0f }, { "aSus", 0.55f }, { "aRel", 1.4f }, { "cutoff", 1700.0f }, { "reso", 0.2f },
            { "fltEnv", 0.4f }, { "fDec", 1.2f }, { "choMix", 0.6f } },
        lfo1 (TRI, LD_P2, 0.4f, 0.0f), lfo2 (TRI, LD_P2, 0.35f, 0.4f) });
      p.push_back ({ "Velvet Poly Keys", "Keys", v }); }
    // Airy + dark: music box an octave up with a long, haunted tail.
    { V v = cat ({ dreamKeysBase(),
        E ('a', ENG_FM, R_5, 0.22f, 0.0f, 0.5f), E ('b', ENG_FM, R_1, 0.05f, 0.0f, 0.0f, 0.7f),
        V { el ('a', "coarse", 12), el ('b', "coarse", 12), el ('a', "dec", 0.4f), el ('a', "sus", 0.0f),
            { "aDec", 1.5f }, { "aSus", 0.0f }, { "aRel", 1.8f }, { "cutoff", 7000.0f }, { "fltEnv", 0.0f },
            { "dlyMode", DM_ANALOG_PINGPONG }, { "dlyTime", 4 }, { "dlyMix", 0.3f }, { "dlyFb", 0.5f }, { "dlyWow", 0.4f },
            { "revMix", 0.5f }, { "revSize", 0.92f } },
        lfo2 (DRIFT, LD_PITCH, 0.4f, 0.05f) });
      p.push_back ({ "Frosted Music Box", "Keys", v }); }
    // ------------------------------------------------------------- Dreamscapes (1.4): Bass
    // Dark: deep, round sine sub with a hint of triangle for small speakers.
    { V v = cat ({ dreamBassBase(),
        E ('a', ENG_FM, R_1, 0.0f, 0.0f, 0.0f), E ('b', ENG_VACLASSIC, 1.0f, 0.5f, 0.0f, 0.0f, 0.35f),
        V { el ('b', "coarse", 12), { "cutoff", 700.0f }, { "reso", 0.05f }, { "fltEnv", 0.1f }, { "fltDrive", 0.25f },
            { "aRel", 0.25f }, { "glide", 0.04f } } });
      p.push_back ({ "Deep Velvet Sub", "Bass", v }); }
    // Dark: slow-moving Reese - two detuned saws drifting against each other.
    { V v = cat ({ dreamBassBase(),
        E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.5f, 0.0f), E ('b', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.0f),
        V { el ('a', "fine", -14.0f), el ('b', "fine", 14.0f), el ('a', "pan", -0.3f), el ('b', "pan", 0.3f),
            { "cutoff", 650.0f }, { "reso", 0.2f }, { "fltDrive", 0.45f }, { "fltEnv", 0.15f }, { "glide", 0.05f } },
        lfo2 (DRIFT, LD_CUTOFF, 0.25f, 0.25f) });
      p.push_back ({ "Dark Matter Reese", "Bass", v }); }
    // Dreamy: classic warm ladder bass with soft glide.
    { V v = cat ({ dreamBassBase(),
        E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.5f, 0.3f),
        V { { "cutoff", 420.0f }, { "reso", 0.35f }, { "fltEnv", 0.45f }, { "fDec", 0.45f }, { "fSus", 0.25f },
            { "fltDrive", 0.3f }, { "glide", 0.09f }, { "revMix", 0.1f } } });
      p.push_back ({ "Dreamy Ladder Bass", "Bass", v }); }
    // Dark: short pluck bass with a dark tail, for slow nocturnal grooves.
    { V v = cat ({ dreamBassBase(),
        E ('a', ENG_VACLASSIC, 0.3f, 0.5f, 0.4f, 0.0f), E ('b', ENG_FM, R_1, 0.2f, 0.0f, 0.3f, 0.5f),
        V { { "cutoff", 300.0f }, { "reso", 0.3f }, { "fltEnv", 0.55f }, { "fDec", 0.22f }, { "fSus", 0.0f },
            { "aDec", 0.6f }, { "aSus", 0.55f }, { "aRel", 0.25f }, { "legato", 0 }, { "fltDrive", 0.3f }, { "revMix", 0.1f } } });
      p.push_back ({ "Midnight Pluck Bass", "Bass", v }); }
    // Lush: wide supersaw bass with a solid sub underneath.
    { V v = cat ({ dreamBassBase(),
        E ('a', ENG_SUPERSAW, 0.25f, 0.55f, 0.6f, 0.7f), E ('b', ENG_FM, R_1, 0.0f, 0.0f, 0.0f, 0.5f),
        V { el ('b', "coarse", -12), { "cutoff", 900.0f }, { "reso", 0.15f }, { "fltEnv", 0.3f }, { "fltDrive", 0.3f },
            { "choMix", 0.25f }, { "glide", 0.05f } } });
      p.push_back ({ "Lush Analog Bass", "Bass", v }); }
    // Dark: long, swelling drone bass with a slow filter bloom. Hold notes.
    { V v = cat ({ dreamBassBase(),
        E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.8f, 0.6f), E ('b', ENG_WAVETABLE, WT_RESO, 0.3f, 0.2f, 0.3f, 0.5f),
        V { { "aAtt", 0.08f }, { "aRel", 1.5f }, { "cutoff", 350.0f }, { "reso", 0.3f }, { "fltEnv", 0.35f },
            { "fAtt", 0.8f }, { "fDec", 2.0f }, { "fSus", 0.4f }, { "fltDrive", 0.4f }, { "revMix", 0.15f }, { "revSize", 0.8f },
            { "glide", 0.15f } },
        lfo2 (DRIFT, LD_CUTOFF, 0.2f, 0.2f) });
      p.push_back ({ "Abyss Drone Bass", "Bass", v }); }
    // Dark: smoky FM bass - a touch of bite, soft body.
    { V v = cat ({ dreamBassBase(),
        E ('a', ENG_FM, R_1, 0.35f, 0.15f, 0.3f), E ('b', ENG_FM, R_05, 0.0f, 0.0f, 0.0f, 0.5f),
        V { { "cutoff", 1500.0f }, { "reso", 0.05f }, { "fltEnv", 0.2f }, { "fDec", 0.3f }, { "aDec", 0.8f }, { "aSus", 0.6f } } });
      p.push_back ({ "Smoky FM Bass", "Bass", v }); }
    // Lush: warm tape-saturated bass, triangle and saw mixed and driven.
    { V v = cat ({ dreamBassBase(),
        E ('a', ENG_VACLASSIC, 0.65f, 0.5f, 0.5f, 0.2f), E ('b', ENG_VACLASSIC, 0.0f, 0.5f, 0.0f, 0.0f, 0.35f),
        V { { "cutoff", 800.0f }, { "reso", 0.12f }, { "fltDrive", 0.6f }, { "fltEnv", 0.25f }, { "glide", 0.03f } },
        lfo1 (DRIFT, LD_PITCH, 0.5f, 0.03f) });
      p.push_back ({ "Warm Tape Bass", "Bass", v }); }
    // Dark: slow half-note wobble, deep and moody rather than aggressive. Mod wheel adds depth.
    { V v = cat ({ dreamBassBase(),
        E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.6f, 0.5f), E ('b', ENG_VOCAL, 0.9f, 0.2f, 0.0f, 0.4f, 0.4f),
        V { { "cutoff", 280.0f }, { "reso", 0.4f }, { "fltEnv", 0.0f }, { "fltDrive", 0.5f }, { "fltKey", 0.2f },
            { "mwDest", MW_LFO1 }, { "mwAmt", 0.4f } },
        lfo1 (SINE, LD_CUTOFF, 1.0f, 0.45f), sync1 (LDV_2) });
      p.push_back ({ "Shadow Wobble", "Bass", v }); }
    // Dreamy: soft sync wavetable bass, position moved by the filter-like LFO.
    { V v = cat ({ dreamBassBase(),
        E ('a', ENG_WAVETABLE, WT_SYNC, 0.2f, 0.0f, 0.2f), E ('b', ENG_FM, R_1, 0.0f, 0.0f, 0.0f, 0.5f),
        V { el ('b', "coarse", -12), { "cutoff", 1100.0f }, { "reso", 0.15f }, { "fltEnv", 0.3f }, { "glide", 0.06f } },
        lfo2 (TRI, LD_P2, 0.3f, 0.25f) });
      p.push_back ({ "Velvet Sync Bass", "Bass", v }); }
    // Dark: narrow pulse bass with a slow-moving pulse width.
    { V v = cat ({ dreamBassBase(),
        E ('a', ENG_VACLASSIC, 0.5f, 0.25f, 0.6f, 0.0f),
        V { { "cutoff", 600.0f }, { "reso", 0.25f }, { "fltEnv", 0.35f }, { "fDec", 0.3f }, { "fltDrive", 0.35f } },
        lfo1 (TRI, LD_P2, 0.4f, 0.4f) });
      p.push_back ({ "Nocturne Pulse Bass", "Bass", v }); }
    // Dark + airy: a ghostly "oo" voice over a sub, for slow, haunted tracks.
    { V v = cat ({ dreamBassBase(),
        E ('a', ENG_VOCAL, 1.0f, 0.25f, 0.2f, 0.5f), E ('b', ENG_FM, R_1, 0.0f, 0.0f, 0.0f, 0.7f),
        V { el ('b', "coarse", -12), { "cutoff", 1400.0f }, { "reso", 0.1f }, { "fltEnv", 0.1f }, { "glide", 0.12f },
            { "aAtt", 0.02f }, { "aRel", 0.4f }, { "revMix", 0.15f }, { "revSize", 0.7f } } });
      p.push_back ({ "Ghost Vox Bass", "Bass", v }); }
    // ------------------------------------------------------------- Dreamscapes (1.4): Lead
    // Airy: breathy whistle - triangle plus a vocal breath, delayed vibrato via the mod wheel.
    { V v = cat ({ dreamLeadBase(),
        E ('a', ENG_VACLASSIC, 1.0f, 0.5f, 0.0f, 0.0f), E ('b', ENG_VOCAL, 0.6f, 0.7f, 0.85f, 0.2f, 0.35f),
        V { el ('a', "coarse", 12), { "fltType", FT_LP12 }, { "cutoff", 7000.0f }, { "fltEnv", 0.0f }, { "aAtt", 0.04f },
            { "glide", 0.08f }, { "dlyTime", 4 }, { "revMix", 0.4f }, { "revSize", 0.85f } },
        lfo1 (SINE, LD_PITCH, 5.0f, 0.1f) });
      p.push_back ({ "Airy Whistle", "Lead", v }); }
    // Dreamy: sync wavetable lead, its position drifting.
    { V v = cat ({ dreamLeadBase(),
        E ('a', ENG_WAVETABLE, WT_SYNC, 0.3f, 0.0f, 0.4f), E ('b', ENG_VACLASSIC, 1.0f, 0.5f, 0.0f, 0.0f, 0.4f),
        V { el ('b', "coarse", -12), { "cutoff", 4500.0f }, { "reso", 0.1f }, { "choMix", 0.45f }, { "dlyMode", DM_ANALOG_PINGPONG },
            { "dlyMix", 0.3f }, { "dlyFb", 0.5f } },
        lfo2 (DRIFT, LD_P2, 0.3f, 0.45f) });
      p.push_back ({ "Dream Sync Lead", "Lead", v }); }
    // Dark: dual saw lead behind a closed, driven filter.
    { V v = cat ({ dreamLeadBase(),
        E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.3f, 0.7f),
        V { { "cutoff", 1500.0f }, { "reso", 0.3f }, { "fltEnv", 0.35f }, { "fltDrive", 0.5f }, { "choMix", 0.15f },
            { "dlyTone", -0.6f }, { "revDamp", 0.7f } } });
      p.push_back ({ "Dark Saw Lead", "Lead", v }); }
    // Lush: big poly supersaw lead with a long tail.
    { V v = cat ({ dreamLeadBase(),
        E ('a', ENG_SUPERSAW, 0.5f, 0.75f, 0.9f, 0.1f), E ('b', ENG_SUPERSAW, 0.35f, 0.6f, 0.8f, 0.0f, 0.4f),
        V { el ('b', "coarse", 12), { "mono", 0 }, { "glide", 0.0f }, { "cutoff", 5500.0f }, { "reso", 0.1f }, { "aRel", 0.8f },
            { "choMix", 0.45f }, { "dlyMix", 0.3f }, { "revMix", 0.4f }, { "revSize", 0.85f } } });
      p.push_back ({ "Lush Supersaw Lead", "Lead", v }); }
    // Airy + dreamy: a vocal lead that slides from "ah" to "oh" as you hold it.
    { V v = cat ({ dreamLeadBase(),
        E ('a', ENG_VOCAL, 0.0f, 0.55f, 0.3f, 0.5f), E ('c', ENG_VOCAL, 0.75f, 0.45f, 0.3f, 0.5f),
        V { { "cutoff", 6000.0f }, { "fltEnv", 0.0f }, { "glide", 0.12f }, { "aAtt", 0.05f }, { "dlyTime", 4 },
            { "revMix", 0.42f }, { "revSize", 0.9f } },
        venv (0, 1.5f, 1.5f, 1.0f, 1.0f, { -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f }),
        lfo1 (SINE, LD_PITCH, 5.0f, 0.08f) });
      p.push_back ({ "Ethereal Vox Lead", "Lead", v }); }
    // Dark + dreamy: hollow square lead with glide and a long dark echo.
    { V v = cat ({ dreamLeadBase(),
        E ('a', ENG_VACLASSIC, 0.5f, 0.5f, 0.3f, 0.0f),
        V { { "cutoff", 2200.0f }, { "reso", 0.15f }, { "fltEnv", 0.2f }, { "glide", 0.1f }, { "dlyTime", 5 },
            { "dlyMix", 0.32f }, { "dlyFb", 0.55f }, { "dlyTone", -0.6f }, { "dlyWow", 0.4f } } });
      p.push_back ({ "Nightfall Square", "Lead", v }); }
    // Airy: glass flute - glass wavetable, breath noise, gentle attack.
    { V v = cat ({ dreamLeadBase(),
        E ('a', ENG_WAVETABLE, WT_GLASS, 0.2f, 0.0f, 0.0f), E ('b', ENG_VOCAL, 0.6f, 0.75f, 0.9f, 0.0f, 0.3f),
        E ('c', ENG_FM, R_1, 0.0f, 0.0f, 0.0f, 0.5f),
        V { { "fltType", FT_LP12 }, { "cutoff", 5000.0f }, { "fltEnv", 0.1f }, { "aAtt", 0.06f }, { "glide", 0.05f },
            { "revMix", 0.38f } },
        lfo1 (SINE, LD_PITCH, 4.8f, 0.07f) });
      p.push_back ({ "Glass Flute", "Lead", v }); }
    // Dreamy: theremin-like - pure tone, long glide, wide vibrato on the mod wheel.
    { V v = cat ({ dreamLeadBase(),
        E ('a', ENG_FM, R_1, 0.05f, 0.0f, 0.0f), E ('b', ENG_VACLASSIC, 1.0f, 0.5f, 0.0f, 0.0f, 0.3f),
        V { { "cutoff", 4000.0f }, { "fltEnv", 0.0f }, { "glide", 0.35f }, { "legato", 0 }, { "aAtt", 0.08f },
            { "aRel", 0.7f }, { "mwAmt", 0.6f }, { "dlyTime", 4 }, { "dlyMix", 0.28f }, { "revMix", 0.42f } },
        lfo1 (SINE, LD_PITCH, 6.0f, 0.15f) });
      p.push_back ({ "Phantom Theremin", "Lead", v }); }
    // Lush: soft FM lead with chorus and ping-pong.
    { V v = cat ({ dreamLeadBase(),
        E ('a', ENG_FM, R_2, 0.3f, 0.1f, 0.2f), E ('b', ENG_FM, R_1, 0.15f, 0.0f, 0.0f, 0.6f),
        V { el ('b', "fine", 7.0f), { "cutoff", 4500.0f }, { "fltEnv", 0.15f }, { "choMix", 0.5f },
            { "dlyMode", DM_ANALOG_PINGPONG }, { "dlyMix", 0.3f } } });
      p.push_back ({ "Lucid FM Lead", "Lead", v }); }
    // Dark + lush: warm mono saw with sub, LP12, smooth glide.
    { V v = cat ({ dreamLeadBase(),
        E ('a', ENG_VACLASSIC, 0.0f, 0.5f, 0.6f, 0.5f),
        V { { "fltType", FT_LP12 }, { "cutoff", 1800.0f }, { "reso", 0.2f }, { "fltEnv", 0.3f }, { "glide", 0.09f },
            { "fltDrive", 0.3f }, { "choMix", 0.35f } } });
      p.push_back ({ "Velvet Mono Lead", "Lead", v }); }
    // Airy + lush: supersaw lead with a bell attack an octave up.
    { V v = cat ({ dreamLeadBase(),
        E ('a', ENG_SUPERSAW, 0.4f, 0.65f, 0.8f, 0.0f), E ('b', ENG_FM, R_3, 0.3f, 0.0f, 0.4f, 0.5f),
        V { el ('b', "coarse", 12), el ('b', "dec", 0.5f), el ('b', "sus", 0.15f), { "cutoff", 6500.0f },
            { "dlyMode", DM_ANALOG_PINGPONG }, { "dlyMix", 0.3f }, { "revMix", 0.4f }, { "revSize", 0.85f } } });
      p.push_back ({ "Starlight Lead", "Lead", v }); }
    // Dark: brooding hoover-style lead, an octave-down supersaw and long glide.
    { V v = cat ({ dreamLeadBase(),
        E ('a', ENG_VACLASSIC, 0.5f, 0.6f, 0.4f, 1.0f), E ('b', ENG_SUPERSAW, 0.6f, 0.6f, 0.9f, 0.0f, 0.6f),
        V { el ('b', "coarse", -12), { "glide", 0.2f }, { "legato", 0 }, { "cutoff", 1800.0f }, { "reso", 0.15f },
            { "choMix", 0.7f }, { "choDepth", 0.8f }, { "dlyTone", -0.6f }, { "revDamp", 0.75f } },
        lfo2 (SINE, LD_P2, 0.5f, 0.4f) });
      p.push_back ({ "Shadow Hoover Lead", "Lead", v }); }

    // loudness balancing across the bank (measured offline)
    const std::pair<const char*, float> master[] = {
        { "Choir of Glass", -2.5f }, { "SY Bell Pad", -2.5f }, { "Dark Matter", -9.0f }, { "VS Digital Pad", -7.0f },
        { "Tape Echo Keys", 0.0f }, { "Crystal Arp", 0.0f }, { "JP Trance Lead", -1.5f }, { "Glide Bass", -1.0f } };
    for (auto& fp : p)
        for (auto& m : master)
            if (fp.name == m.first) fp.values.push_back ({ "master", m.second });
    // genre bank: Master per preset from Tests/loudness.cpp, which plays each one in its role
    // (bass line, melody, stabs or held chord) and matches it to the original bank's median loudness
    const std::pair<const char*, float> genreMaster[] = {
          { "Classic Reese", -0.5f },
          { "Neuro Reese", 2.0f },
          { "Liquid Reese", -2.0f },
          { "Outrun Rolling Bass", 1.0f },
          { "Organ House Bass", 2.0f },
          { "Acid 303 Bass", 1.5f },
          { "Psy Rolling Bass", 6.0f },
          { "Wobble Bass", 2.5f },
          { "Yoi Growl Bass", 1.0f },
          { "Drag 808 Sub", 2.5f },
          { "Sunset Sync Lead", -2.5f },
          { "Darksynth Saw Lead", -1.5f },
          { "Uplifting Supersaw Lead", -2.5f },
          { "Goa FM Lead", 1.0f },
          { "Rave Hoover", -2.5f },
          { "Peak Time Acid Lead", -1.5f },
          { "Dub Siren", -6.0f },
          { "Melodic Dubstep Lead", -2.0f },
          { "Jump Up Screech", 0.0f },
          { "Slowed Ghost Lead", -1.0f },
          { "Night Drive Juno Pad", -9.0f },
          { "VHS String Machine", -6.0f },
          { "Midnight Choir", -3.0f },
          { "Rainy Neon Pad", -5.5f },
          { "French Filter Pad", -4.0f },
          { "Euphoric Trance Pad", -4.5f },
          { "Trance Gate Pad", -2.5f },
          { "Detroit Strings", -5.0f },
          { "Pumping Dubstep Pad", -3.0f },
          { "Liquid DnB Pad", -10.0f },
          { "DX Electric Piano", 4.0f },
          { "Miami Bell Keys", -1.0f },
          { "Tape Warp Keys", -2.0f },
          { "Deep House Chord", 4.5f },
          { "Organ Stab", 3.5f },
          { "Piano House Keys", 6.0f },
          { "Dub Techno Chord", 6.0f },
          { "Rave Chord Stab", 6.0f },
          { "Atmospheric Bells", -5.0f },
          { "Funeral Organ", -6.5f },
          { "Chrome Arp", 4.0f },
          { "Grid Runner Arp", 2.0f },
          { "Hands Up Arp", -0.5f },
          { "Trance Pluck Arp", 4.0f },
          { "Warehouse Arp", 0.5f },
          { "Minimal Blip Arp", 4.5f },
          { "Deep House Pluck Arp", 6.0f },
          { "Liquid Roller Arp", 4.5f },
          { "Laser Zap Arp", 5.5f },
          { "Witching Hour Arp", -0.5f },
          { "Outrun Wave Sequence", -5.5f },
          { "Neon Vector Pad", -8.0f },
          { "Cyber Vector Brass", -7.0f },
          { "House Vox Morph", -0.5f },
          { "Trance Vector Sweep", -7.0f },
          { "Techno Vector Sequence", -6.5f },
          { "Formant Wobble Vector", 0.5f },
          { "Neuro Vector Morph", 0.0f },
          { "Coven Choir", -12.0f },
          { "Hex Vector Drift", -10.0f },
          { "Dystopia Drone", -6.5f },
          { "Berlin Drone", -5.0f },
          { "Rumble Sub", -5.5f },
          { "Neon Rain FX", 3.0f },
          { "Filter Sweep Riser", -4.0f },
          { "Breakdown Shimmer", 0.5f },
          { "Tearout Screech FX", -6.0f },
          { "Jungle Atmosphere", -7.0f },
          { "Haunted Music Box", 4.0f },
          { "Occult Drone", -3.5f },
          { "Glass Cathedral", -5.0f },
          { "Velvet Dusk", -5.5f },
          { "Nebula Drift", -10.0f },
          { "Frozen Lake", -2.0f },
          { "Deep Abyss", -3.0f },
          { "Angel Breath", -2.5f },
          { "Moonlit Strings", -4.0f },
          { "Lucid Dream", -3.0f },
          { "Black Velvet Choir", -6.5f },
          { "Aurora Veil", -2.0f },
          { "Submerged", -2.5f },
          { "Silk Horizon", -8.5f },
          { "Starfall Shimmer", -7.0f },
          { "Hollow Earth", 5.5f },
          { "Dream Rhodes", 4.0f },
          { "Lullaby Bells", 1.5f },
          { "Dark Felt Piano", 2.0f },
          { "Glass Harp", 5.0f },
          { "Midnight Wurli", -0.5f },
          { "Celestial Celesta", 4.5f },
          { "Hazy Tape Keys", 4.5f },
          { "Shadow Organ", -1.0f },
          { "Underwater Keys", 2.0f },
          { "Ether Mallets", 4.0f },
          { "Velvet Poly Keys", -0.5f },
          { "Frosted Music Box", 4.5f },
          { "Deep Velvet Sub", 3.5f },
          { "Dark Matter Reese", 1.0f },
          { "Dreamy Ladder Bass", 4.0f },
          { "Midnight Pluck Bass", 4.5f },
          { "Lush Analog Bass", 2.0f },
          { "Abyss Drone Bass", 1.0f },
          { "Smoky FM Bass", 5.5f },
          { "Warm Tape Bass", 2.5f },
          { "Shadow Wobble", 4.0f },
          { "Velvet Sync Bass", 3.5f },
          { "Nocturne Pulse Bass", 0.0f },
          { "Ghost Vox Bass", 5.5f },
          { "Airy Whistle", 2.0f },
          { "Dream Sync Lead", 0.0f },
          { "Dark Saw Lead", 1.5f },
          { "Lush Supersaw Lead", 0.0f },
          { "Ethereal Vox Lead", -1.0f },
          { "Nightfall Square", 0.5f },
          { "Glass Flute", 1.0f },
          { "Phantom Theremin", 4.5f },
          { "Lucid FM Lead", 1.5f },
          { "Velvet Mono Lead", -1.5f },
          { "Starlight Lead", 1.5f },
          { "Shadow Hoover Lead", 0.5f } };
    for (auto& fp : p)
        for (auto& m : genreMaster)
            if (fp.name == m.first) fp.values.push_back ({ "master", m.second });
    return p;
}
} // namespace

const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> presets = build();
    return presets;
}
} // namespace bb
