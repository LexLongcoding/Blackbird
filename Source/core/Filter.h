// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "DspUtil.h"
#include "Params.h"

namespace bb
{
// JP-8000-inspired multimode: TPT 4-pole ladder for LP24, TPT SVF for LP12/BP/HP.
class VoiceFilter
{
public:
    void reset() { for (auto& s : st) s = 0.0f; ic1 = ic2 = 0.0f; }

    void setParams (int type_, float cutoffHz, float reso, float drive_, float sr)
    {
        type = type_;
        float fc = clampf (cutoffHz, 16.0f, sr * 0.45f);
        g = std::tan (kPi * fc / sr);
        reso = clampf (reso, 0.0f, 1.0f);
        if (type == FT_LP24)
        {
            k = reso * 3.95f;
            G = g / (1.0f + g);
            beta = 1.0f / (1.0f + g);
            comp = 1.0f + 0.6f * k;
        }
        else
        {
            kS = 2.0f - 1.97f * reso;
            a1 = 1.0f / (1.0f + g * (g + kS));
            a2 = g * a1;
            a3 = g * a2;
        }
        drive = 1.0f + drive_ * 4.0f;
        driveComp = 1.0f / (0.7f + 0.3f * drive);
    }

    float process (float x)
    {
        x *= drive;
        if (type == FT_LP24)
        {
            float G2 = G * G, G3 = G2 * G, G4 = G3 * G;
            float S = G3 * beta * st[0] + G2 * beta * st[1] + G * beta * st[2] + beta * st[3];
            float u = x * comp;
            float y4 = (G4 * u + S) / (1.0f + k * G4);
            float in = fastTanh (u - k * y4);
            float y = in;
            for (int i = 0; i < 4; ++i)
            {
                float v = (y - st[i]) * G;
                float out = v + st[i];
                st[i] = out + v;
                y = out;
            }
            return y * driveComp;
        }
        float v0 = fastTanh (x * 0.7f) * 1.4286f;
        float v3 = v0 - ic2;
        float v1 = a1 * ic1 + a2 * v3;
        float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        float out;
        if (type == FT_LP12) out = v2;
        else if (type == FT_BP) out = v1 * std::sqrt (kS);
        else out = v0 - kS * v1 - v2;
        return out * driveComp;
    }

private:
    int type = FT_LP24;
    float g = 0.1f, G = 0.1f, beta = 1.0f, k = 0.0f, comp = 1.0f;
    float kS = 2.0f, a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
    float st[4] {}, ic1 = 0.0f, ic2 = 0.0f;
    float drive = 1.0f, driveComp = 1.0f;
};

// TPT SVF bandpass used by the vocal formant engine
struct FormantBP
{
    float a1 = 1, a2 = 0, a3 = 0, k = 1, ic1 = 0, ic2 = 0;
    void set (float hz, float q, float sr)
    {
        float g = std::tan (kPi * clampf (hz, 30.0f, sr * 0.45f) / sr);
        k = 1.0f / std::max (0.5f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    float process (float v0)
    {
        float v3 = v0 - ic2;
        float v1 = a1 * ic1 + a2 * v3;
        float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return v1 * k; // unity peak gain
    }
    void reset() { ic1 = ic2 = 0.0f; }
};
} // namespace bb
