// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "DspUtil.h"

namespace bb
{
// Analog-style ADSR: overshooting attack, exponential decay/release.
class ADSR
{
public:
    enum Stage { Idle, Attack, Decay, Sustain, Release };

    void setSampleRate (float sr) { sampleRate = sr; dirty = true; }
    void set (float a, float d, float s, float r)
    {
        if (a != at || d != dt || s != su || r != rt) { at = a; dt = d; su = s; rt = r; dirty = true; }
    }
    void noteOn (bool retriggerFromZero = false)
    {
        if (retriggerFromZero) value = 0.0f;
        stage = Attack;
    }
    void noteOff() { if (stage != Idle) stage = Release; }
    void kill() { stage = Idle; value = 0.0f; }
    bool isActive() const { return stage != Idle; }
    bool isReleasing() const { return stage == Release; }
    Stage getStage() const { return stage; }
    float getValue() const { return value; }

    float process()
    {
        if (dirty) recalc();
        switch (stage)
        {
            case Idle: return 0.0f;
            case Attack:
                if (aCoef <= 0.0f) value = 1.0f;
                else value = aBase + value * aCoef;
                if (value >= 1.0f) { value = 1.0f; stage = Decay; }
                break;
            case Decay:
                value = su + (value - su) * dCoef;
                if (std::abs (value - su) < 1e-5f) { value = su; stage = Sustain; }
                break;
            case Sustain:
                value = su;
                break;
            case Release:
                value *= rCoef;
                if (value < 1e-5f) { value = 0.0f; stage = Idle; }
                break;
        }
        return value;
    }

private:
    void recalc()
    {
        dirty = false;
        const float overshoot = 0.3f;
        if (at < 0.0005f) { aCoef = 0.0f; aBase = 1.0f; }
        else
        {
            aCoef = std::exp (-std::log ((1.0f + overshoot) / overshoot) / (at * sampleRate));
            aBase = (1.0f + overshoot) * (1.0f - aCoef);
        }
        dCoef = dt < 0.0005f ? 0.0f : std::exp (-4.6f / (dt * sampleRate));
        rCoef = rt < 0.0005f ? 0.0f : std::exp (-6.9f / (rt * sampleRate));
    }

    Stage stage = Idle;
    float value = 0.0f, sampleRate = 48000.0f;
    float at = 0.01f, dt = 0.1f, su = 1.0f, rt = 0.1f;
    float aCoef = 0.0f, aBase = 1.0f, dCoef = 0.0f, rCoef = 0.0f;
    bool dirty = true;
};

// Prophet VS-style 5-point vector envelope (control rate)
class VectorEnvelope
{
public:
    void trigger() { seg = 0; segPos = 0.0f; dir = 1; loopWrap = false; }

    // pts: 5 x/y points, times: 4 segment times, loopMode 0 off, 1 loop (P1..P4), 2 back&forth
    void advance (float dtSec, const float* px, const float* py, const float* times, int loopMode, float& outX, float& outY)
    {
        if (seg >= 0 && seg < 4)
        {
            int idx = dir > 0 ? seg : 3 - seg;  // which segment (forward index)
            float T = std::max (0.005f, times[idx]);
            segPos += dtSec / T;
            while (segPos >= 1.0f)
            {
                segPos -= 1.0f;
                ++seg;
                if (seg >= 4)
                {
                    if (loopMode == 0) { seg = 4; segPos = 0.0f; break; }
                    if (loopMode == 1) { seg = 0; dir = 1; loopWrap = true; }
                    else { seg = 0; dir = -dir; }
                }
                idx = dir > 0 ? seg : 3 - seg;
                T = std::max (0.005f, times[idx]);
            }
        }
        if (seg >= 4) { outX = px[4]; outY = py[4]; return; }
        int a, b;
        if (dir > 0) { a = seg; b = seg + 1; if (loopWrap && seg == 0) { a = 4; b = 1; } }
        else { a = 4 - seg; b = 3 - seg; }
        float t = segPos;
        outX = px[a] + (px[b] - px[a]) * t;
        outY = py[a] + (py[b] - py[a]) * t;
    }

private:
    int seg = 0, dir = 1;
    float segPos = 0.0f;
    bool loopWrap = false;
public:
    void reset() { seg = 0; segPos = 0.0f; dir = 1; loopWrap = false; }
};
} // namespace bb
