// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
// Blackbird - parameter table (single source of truth, no JUCE dependency)
#pragma once
#include <string>
#include <vector>

namespace bb
{
enum class Kind { Float, Int, Choice, Bool };

struct ParamSpec
{
    std::string id;
    std::string name;
    float min, max, def;
    Kind kind;
    float skewCentre;               // 0 = linear, otherwise value at knob centre
    std::vector<std::string> choices;
    std::string unit;
};

constexpr int kNumElements = 4;

enum ElemField
{
    E_ENGINE, E_LEVEL, E_COARSE, E_FINE, E_PAN,
    E_P1, E_P2, E_P3, E_P4,
    E_ATT, E_DEC, E_SUS, E_REL,
    E_COUNT
};

enum EngineType { ENG_SUPERSAW, ENG_VACLASSIC, ENG_FM, ENG_WAVETABLE, ENG_VOCAL, ENG_SAMPLE, ENG_COUNT };

enum ParamId
{
    // global / voice
    P_MASTER, P_MONO, P_LEGATO, P_GLIDE, P_PB_RANGE, P_MW_DEST, P_MW_AMT, P_VEL_SENS,
    // vector
    P_VEC_X, P_VEC_Y, P_VENV_ON, P_VENV_LOOP,
    P_VENV_X0, P_VENV_X1, P_VENV_X2, P_VENV_X3, P_VENV_X4,
    P_VENV_Y0, P_VENV_Y1, P_VENV_Y2, P_VENV_Y3, P_VENV_Y4,
    P_VENV_T1, P_VENV_T2, P_VENV_T3, P_VENV_T4,
    // elements
    P_ELEM_BASE,
    P_FLT_TYPE = P_ELEM_BASE + kNumElements * E_COUNT,
    P_CUTOFF, P_RESO, P_FLT_DRIVE, P_FLT_ENV, P_FLT_KEY, P_FLT_VEL,
    P_FATT, P_FDEC, P_FSUS, P_FREL,
    // amp
    P_AATT, P_ADEC, P_ASUS, P_AREL,
    // LFOs
    P_L1_RATE, P_L1_SHAPE, P_L1_DEST, P_L1_AMT,
    P_L2_RATE, P_L2_SHAPE, P_L2_DEST, P_L2_AMT,
    // arp
    P_ARP_ON, P_ARP_MODE, P_ARP_RATE, P_ARP_OCT, P_ARP_GATE, P_ARP_HOLD, P_ARP_BPM,
    // fx
    P_CHO_MIX, P_CHO_RATE, P_CHO_DEPTH,
    P_DLY_ON, P_DLY_MODE, P_DLY_SYNC, P_DLY_TIME, P_DLY_MS, P_DLY_FB, P_DLY_TONE, P_DLY_DRIVE, P_DLY_WOW, P_DLY_MIX,
    P_REV_ON, P_REV_SIZE, P_REV_DAMP, P_REV_PREDELAY, P_REV_MOD, P_REV_WIDTH, P_REV_MIX,
    // added in 1.1 (appended so existing parameter indices and host automation stay put)
    P_CHO_ON,
    // added in 1.3: tempo sync for the LFOs (appended for the same reason)
    P_L1_SYNC, P_L1_DIV, P_L2_SYNC, P_L2_DIV,
    P_NUM_PARAMS
};

constexpr int ep (int element, int field) { return P_ELEM_BASE + element * E_COUNT + field; }

enum LfoDest { LD_PITCH, LD_CUTOFF, LD_VECX, LD_VECY, LD_P2, LD_AMP, LD_PAN, LD_COUNT };
enum MwDest { MW_OFF, MW_VECX, MW_VECY, MW_CUTOFF, MW_LFO1 };
enum FilterType { FT_LP24, FT_LP12, FT_BP, FT_HP };
enum ArpMode { AM_UP, AM_DOWN, AM_UPDOWN, AM_RANDOM, AM_ORDER };
enum DelayMode { DM_ANALOG, DM_ANALOG_PINGPONG, DM_DIGITAL };
// LFO sync note values (D = dotted, T = triplet), the same set and order as BasslineYF21
enum LfoDiv { LDV_4BAR, LDV_2BAR, LDV_1BAR, LDV_2, LDV_4D, LDV_4, LDV_4T, LDV_8D, LDV_8, LDV_8T, LDV_16D, LDV_16, LDV_16T, LDV_32, LDV_COUNT };

const std::vector<ParamSpec>& paramSpecs();
int findParam (const std::string& id); // -1 if not found

// Engine info for UI labels
const char* engineName (int engine);
const char* engineParamLabel (int engine, int p);       // p = 0..3
std::string engineParamText (int engine, int p, float v); // display text
const char* wavetableBankName (int bank);
int wavetableBankFromParam (float v);
float fmRatioFromParam (float v);
double lfoDivBeats (int div);                         // length of one LFO cycle in quarter notes
} // namespace bb
