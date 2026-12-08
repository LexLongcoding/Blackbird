// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Params.h"
#include <cmath>
#include <cstdio>
#include <unordered_map>

namespace bb
{
static const char* kEngineNames[ENG_COUNT] = { "Supersaw", "VA Classic", "FM", "Wavetable", "Vocal", "Sample" };

static const char* kEngineLabels[ENG_COUNT][4] = {
    { "Detune", "Mix", "Spread", "Sub" },
    { "Shape", "PW", "Sub", "Dual" },
    { "Ratio", "Index", "Feedback", "Bite" },
    { "Bank", "Position", "Warp", "Unison" },
    { "Vowel", "Formant", "Breath", "Ensemble" },
    { "Start", "Loop St", "Loop End", "Mode" },
};

static const char* kBankNames[] = { "Analog Morph", "Reso Sweep", "Drawbars", "Vox Formant",
                                    "Digital Bell", "PWM", "Glass", "Sync Sweep" };
constexpr int kNumBanks = 8;

static const float kFmRatios[] = { 0.5f, 1.0f, 1.5f, 2.0f, 2.5f, 3.0f, 3.5f, 4.0f,
                                   5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 11.0f, 13.0f, 1.414f };
constexpr int kNumRatios = 16;

const char* engineName (int e) { return (e >= 0 && e < ENG_COUNT) ? kEngineNames[e] : "?"; }
const char* engineParamLabel (int e, int p) { return (e >= 0 && e < ENG_COUNT && p >= 0 && p < 4) ? kEngineLabels[e][p] : ""; }
const char* wavetableBankName (int b) { return (b >= 0 && b < kNumBanks) ? kBankNames[b] : "?"; }
int wavetableBankFromParam (float v) { int b = (int) (v * kNumBanks); return b < 0 ? 0 : (b >= kNumBanks ? kNumBanks - 1 : b); }
static const double kLfoDivBeats[LDV_COUNT] = { 16.0, 8.0, 4.0, 2.0, 1.5, 1.0, 2.0 / 3.0, 0.75, 0.5, 1.0 / 3.0, 0.375, 0.25,
                                                 1.0 / 6.0, 0.125 };
double lfoDivBeats (int div) { return kLfoDivBeats[div < 0 ? 0 : (div >= LDV_COUNT ? LDV_COUNT - 1 : div)]; }

float fmRatioFromParam (float v)
{
    int i = (int) (v * kNumRatios);
    i = i < 0 ? 0 : (i >= kNumRatios ? kNumRatios - 1 : i);
    return kFmRatios[i];
}

std::string engineParamText (int e, int p, float v)
{
    char buf[64];
    static const char* vowels = "AEIOU";
    if (e == ENG_WAVETABLE && p == 0) return wavetableBankName (wavetableBankFromParam (v));
    if (e == ENG_FM && p == 0) { std::snprintf (buf, sizeof buf, "x%.2f", fmRatioFromParam (v)); return buf; }
    if (e == ENG_VOCAL && p == 0)
    {
        float x = v * 4.0f; int i = (int) std::floor (x); if (i > 3) i = 3; float f = x - i;
        if (f < 0.15f) { std::snprintf (buf, sizeof buf, "%c", vowels[i]); }
        else if (f > 0.85f) { std::snprintf (buf, sizeof buf, "%c", vowels[i + 1]); }
        else { std::snprintf (buf, sizeof buf, "%c>%c", vowels[i], vowels[i + 1]); }
        return buf;
    }
    if (e == ENG_VOCAL && p == 1) { std::snprintf (buf, sizeof buf, "x%.2f", 0.7f * std::pow (2.0f, v)); return buf; }
    if (e == ENG_SAMPLE && p == 3) return v < 0.33f ? "One-shot" : (v < 0.66f ? "Loop" : "PingPong");
    if (e == ENG_VACLASSIC && p == 0) return v < 0.25f ? "Saw" : (v < 0.5f ? "Saw>Pls" : (v < 0.75f ? "Pls>Tri" : "Tri"));
    std::snprintf (buf, sizeof buf, "%d%%", (int) std::lround (v * 100.0f));
    return buf;
}

static std::vector<ParamSpec> build()
{
    std::vector<ParamSpec> s (P_NUM_PARAMS);
    auto F = [&] (int i, const char* id, const char* name, float mn, float mx, float df, float skew = 0.0f, const char* unit = "")
    { s[i] = { id, name, mn, mx, df, Kind::Float, skew, {}, unit }; };
    auto I = [&] (int i, const char* id, const char* name, float mn, float mx, float df, const char* unit = "")
    { s[i] = { id, name, mn, mx, df, Kind::Int, 0.0f, {}, unit }; };
    auto C = [&] (int i, const char* id, const char* name, std::vector<std::string> ch, int df)
    { s[i] = { id, name, 0.0f, (float) (ch.size() - 1), (float) df, Kind::Choice, 0.0f, ch, "" }; };
    auto B = [&] (int i, const char* id, const char* name, bool df)
    { s[i] = { id, name, 0.0f, 1.0f, df ? 1.0f : 0.0f, Kind::Bool, 0.0f, {}, "" }; };

    F (P_MASTER, "master", "Master", -48.0f, 6.0f, -6.0f, 0.0f, "dB");
    B (P_MONO, "mono", "Mono", false);
    B (P_LEGATO, "legato", "Legato", true);
    F (P_GLIDE, "glide", "Glide", 0.0f, 3.0f, 0.0f, 0.4f, "s");
    I (P_PB_RANGE, "pbRange", "Bend Range", 0, 24, 2, "st");
    C (P_MW_DEST, "mwDest", "Wheel Dest", { "Off", "Vector X", "Vector Y", "Cutoff", "LFO1 Depth" }, 4);
    F (P_MW_AMT, "mwAmt", "Wheel Amount", 0.0f, 1.0f, 0.5f);
    F (P_VEL_SENS, "velSens", "Velocity", 0.0f, 1.0f, 0.5f);

    F (P_VEC_X, "vecX", "Vector X", -1.0f, 1.0f, 0.0f);
    F (P_VEC_Y, "vecY", "Vector Y", -1.0f, 1.0f, 0.0f);
    B (P_VENV_ON, "venvOn", "Vector Env", false);
    C (P_VENV_LOOP, "venvLoop", "VEnv Loop", { "Off", "Loop", "Back+Forth" }, 0);
    static const char* xid[] = { "venvX0", "venvX1", "venvX2", "venvX3", "venvX4" };
    static const char* yid[] = { "venvY0", "venvY1", "venvY2", "venvY3", "venvY4" };
    static const char* xnm[] = { "VEnv X0", "VEnv X1", "VEnv X2", "VEnv X3", "VEnv X4" };
    static const char* ynm[] = { "VEnv Y0", "VEnv Y1", "VEnv Y2", "VEnv Y3", "VEnv Y4" };
    // default path: A -> B -> C -> D -> centre
    const float dx[] = { -1.0f, 0.0f, 1.0f, 0.0f, 0.0f };
    const float dy[] = { 0.0f, 1.0f, 0.0f, -1.0f, 0.0f };
    for (int i = 0; i < 5; ++i)
    {
        F (P_VENV_X0 + i, xid[i], xnm[i], -1.0f, 1.0f, dx[i]);
        F (P_VENV_Y0 + i, yid[i], ynm[i], -1.0f, 1.0f, dy[i]);
    }
    static const char* tid[] = { "venvT1", "venvT2", "venvT3", "venvT4" };
    static const char* tnm[] = { "VEnv T1", "VEnv T2", "VEnv T3", "VEnv T4" };
    for (int i = 0; i < 4; ++i) F (P_VENV_T1 + i, tid[i], tnm[i], 0.01f, 20.0f, 2.0f, 2.0f, "s");

    static const char* L[] = { "A", "B", "C", "D" };
    static const char* l[] = { "a", "b", "c", "d" };
    const int defEngine[] = { ENG_SUPERSAW, ENG_WAVETABLE, ENG_FM, ENG_VOCAL };
    std::vector<std::string> engines (kEngineNames, kEngineNames + ENG_COUNT);
    static std::string ids[kNumElements][E_COUNT], names[kNumElements][E_COUNT];
    const char* fid[] = { "engine", "level", "coarse", "fine", "pan", "p1", "p2", "p3", "p4", "att", "dec", "sus", "rel" };
    const char* fnm[] = { "Engine", "Level", "Coarse", "Fine", "Pan", "P1", "P2", "P3", "P4", "Attack", "Decay", "Sustain", "Release" };
    for (int e = 0; e < kNumElements; ++e)
    {
        for (int f = 0; f < E_COUNT; ++f)
        {
            ids[e][f] = std::string (l[e]) + "_" + fid[f];
            names[e][f] = std::string ("Elem ") + L[e] + " " + fnm[f];
        }
        auto id = [&] (int f) { return ids[e][f].c_str(); };
        auto nm = [&] (int f) { return names[e][f].c_str(); };
        C (ep (e, E_ENGINE), id (E_ENGINE), nm (E_ENGINE), engines, defEngine[e]);
        F (ep (e, E_LEVEL), id (E_LEVEL), nm (E_LEVEL), 0.0f, 1.0f, 0.8f);
        I (ep (e, E_COARSE), id (E_COARSE), nm (E_COARSE), -24, 24, 0, "st");
        F (ep (e, E_FINE), id (E_FINE), nm (E_FINE), -100.0f, 100.0f, 0.0f, 0.0f, "ct");
        F (ep (e, E_PAN), id (E_PAN), nm (E_PAN), -1.0f, 1.0f, 0.0f);
        F (ep (e, E_P1), id (E_P1), nm (E_P1), 0.0f, 1.0f, 0.5f);
        F (ep (e, E_P2), id (E_P2), nm (E_P2), 0.0f, 1.0f, 0.5f);
        F (ep (e, E_P3), id (E_P3), nm (E_P3), 0.0f, 1.0f, 0.3f);
        F (ep (e, E_P4), id (E_P4), nm (E_P4), 0.0f, 1.0f, 0.0f);
        F (ep (e, E_ATT), id (E_ATT), nm (E_ATT), 0.0f, 20.0f, 0.0f, 1.0f, "s");
        F (ep (e, E_DEC), id (E_DEC), nm (E_DEC), 0.0f, 20.0f, 1.0f, 1.0f, "s");
        F (ep (e, E_SUS), id (E_SUS), nm (E_SUS), 0.0f, 1.0f, 1.0f);
        F (ep (e, E_REL), id (E_REL), nm (E_REL), 0.0f, 20.0f, 8.0f, 1.0f, "s");
    }

    C (P_FLT_TYPE, "fltType", "Filter Type", { "LP24", "LP12", "BP", "HP" }, 0);
    F (P_CUTOFF, "cutoff", "Cutoff", 20.0f, 20000.0f, 6000.0f, 1000.0f, "Hz");
    F (P_RESO, "reso", "Resonance", 0.0f, 1.0f, 0.15f);
    F (P_FLT_DRIVE, "fltDrive", "Drive", 0.0f, 1.0f, 0.1f);
    F (P_FLT_ENV, "fltEnv", "Env Amount", -1.0f, 1.0f, 0.2f);
    F (P_FLT_KEY, "fltKey", "Key Track", 0.0f, 1.0f, 0.5f);
    F (P_FLT_VEL, "fltVel", "Filter Velocity", 0.0f, 1.0f, 0.2f);
    F (P_FATT, "fAtt", "Filter Attack", 0.0f, 20.0f, 0.5f, 1.0f, "s");
    F (P_FDEC, "fDec", "Filter Decay", 0.0f, 20.0f, 2.0f, 1.0f, "s");
    F (P_FSUS, "fSus", "Filter Sustain", 0.0f, 1.0f, 0.4f);
    F (P_FREL, "fRel", "Filter Release", 0.0f, 20.0f, 3.0f, 1.0f, "s");

    F (P_AATT, "aAtt", "Amp Attack", 0.0f, 20.0f, 0.4f, 1.0f, "s");
    F (P_ADEC, "aDec", "Amp Decay", 0.0f, 20.0f, 1.5f, 1.0f, "s");
    F (P_ASUS, "aSus", "Amp Sustain", 0.0f, 1.0f, 0.85f);
    F (P_AREL, "aRel", "Amp Release", 0.0f, 20.0f, 2.5f, 1.0f, "s");

    std::vector<std::string> shapes { "Sine", "Triangle", "Saw", "Square", "S&H", "Drift" };
    std::vector<std::string> dests { "Pitch", "Cutoff", "Vector X", "Vector Y", "Elem P2", "Amp", "Pan" };
    F (P_L1_RATE, "l1Rate", "LFO1 Rate", 0.01f, 20.0f, 5.0f, 1.5f, "Hz");
    C (P_L1_SHAPE, "l1Shape", "LFO1 Shape", shapes, 0);
    C (P_L1_DEST, "l1Dest", "LFO1 Dest", dests, LD_PITCH);
    F (P_L1_AMT, "l1Amt", "LFO1 Amount", 0.0f, 1.0f, 0.0f);
    F (P_L2_RATE, "l2Rate", "LFO2 Rate", 0.01f, 20.0f, 0.15f, 1.5f, "Hz");
    C (P_L2_SHAPE, "l2Shape", "LFO2 Shape", shapes, 1);
    C (P_L2_DEST, "l2Dest", "LFO2 Dest", dests, LD_VECX);
    F (P_L2_AMT, "l2Amt", "LFO2 Amount", 0.0f, 1.0f, 0.0f);

    B (P_ARP_ON, "arpOn", "Arp On", false);
    C (P_ARP_MODE, "arpMode", "Arp Mode", { "Up", "Down", "Up/Down", "Random", "As Played" }, 0);
    C (P_ARP_RATE, "arpRate", "Arp Rate", { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 3);
    I (P_ARP_OCT, "arpOct", "Arp Octaves", 1, 4, 1);
    F (P_ARP_GATE, "arpGate", "Arp Gate", 0.05f, 1.0f, 0.6f);
    B (P_ARP_HOLD, "arpHold", "Arp Hold", false);
    F (P_ARP_BPM, "arpBpm", "Arp Tempo", 40.0f, 240.0f, 120.0f, 0.0f, "bpm");

    F (P_CHO_MIX, "choMix", "Chorus Mix", 0.0f, 1.0f, 0.35f);
    F (P_CHO_RATE, "choRate", "Chorus Rate", 0.05f, 5.0f, 0.4f, 1.0f, "Hz");
    F (P_CHO_DEPTH, "choDepth", "Chorus Depth", 0.0f, 1.0f, 0.5f);
    B (P_DLY_ON, "dlyOn", "Delay On", true);
    C (P_DLY_MODE, "dlyMode", "Delay Mode", { "Analog", "Analog Ping-Pong", "Digital" }, 0);
    B (P_DLY_SYNC, "dlySync", "Delay Sync", true);
    C (P_DLY_TIME, "dlyTime", "Delay Sync Time", { "1/16", "1/8T", "1/8", "1/8D", "1/4", "1/4D", "1/2", "1 bar" }, 3);
    F (P_DLY_MS, "dlyMs", "Delay Time", 10.0f, 2000.0f, 375.0f, 300.0f, "ms");
    F (P_DLY_FB, "dlyFb", "Delay Feedback", 0.0f, 1.1f, 0.45f);
    F (P_DLY_TONE, "dlyTone", "Delay Tone", -1.0f, 1.0f, -0.2f);
    F (P_DLY_DRIVE, "dlyDrive", "Delay Drive", 0.0f, 1.0f, 0.3f);
    F (P_DLY_WOW, "dlyWow", "Delay Wow", 0.0f, 1.0f, 0.2f);
    F (P_DLY_MIX, "dlyMix", "Delay Mix", 0.0f, 1.0f, 0.2f);
    B (P_REV_ON, "revOn", "Reverb On", true);
    F (P_REV_SIZE, "revSize", "Reverb Size", 0.0f, 1.0f, 0.7f);
    F (P_REV_DAMP, "revDamp", "Reverb Damp", 0.0f, 1.0f, 0.45f);
    F (P_REV_PREDELAY, "revPre", "Reverb Pre-Delay", 0.0f, 250.0f, 20.0f, 0.0f, "ms");
    F (P_REV_MOD, "revMod", "Reverb Mod", 0.0f, 1.0f, 0.4f);
    F (P_REV_WIDTH, "revWidth", "Reverb Width", 0.0f, 1.0f, 1.0f);
    F (P_REV_MIX, "revMix", "Reverb Mix", 0.0f, 1.0f, 0.3f);
    // default on, so sessions and presets saved before this switch existed sound the same
    B (P_CHO_ON, "choOn", "Chorus On", true);
    // LFO tempo sync (off by default, so older sessions and presets run free as before)
    std::vector<std::string> divs { "4 bars", "2 bars", "1 bar", "1/2", "1/4D", "1/4", "1/4T", "1/8D", "1/8", "1/8T", "1/16D",
                                    "1/16", "1/16T", "1/32" };
    B (P_L1_SYNC, "l1Sync", "LFO1 Sync", false);
    C (P_L1_DIV, "l1Div", "LFO1 Sync Rate", divs, LDV_4);
    B (P_L2_SYNC, "l2Sync", "LFO2 Sync", false);
    C (P_L2_DIV, "l2Div", "LFO2 Sync Rate", divs, LDV_4);
    return s;
}

const std::vector<ParamSpec>& paramSpecs()
{
    static const std::vector<ParamSpec> specs = build();
    return specs;
}

int findParam (const std::string& id)
{
    static const std::unordered_map<std::string, int> map = [] {
        std::unordered_map<std::string, int> m;
        const auto& s = paramSpecs();
        for (int i = 0; i < (int) s.size(); ++i) m[s[i].id] = i;
        return m;
    }();
    auto it = map.find (id);
    return it == map.end() ? -1 : it->second;
}
} // namespace bb
