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

    // loudness balancing across the bank (measured offline)
    const std::pair<const char*, float> master[] = {
        { "Choir of Glass", -2.5f }, { "SY Bell Pad", -2.5f }, { "Dark Matter", -9.0f }, { "VS Digital Pad", -7.0f },
        { "Tape Echo Keys", 0.0f }, { "Crystal Arp", 0.0f }, { "JP Trance Lead", -1.5f }, { "Glide Bass", -1.0f } };
    for (auto& fp : p)
        for (auto& m : master)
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
