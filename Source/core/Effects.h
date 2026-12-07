// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "DspUtil.h"
#include "Params.h"
#include <vector>

namespace bb
{
// Simple fractional delay line
struct DelayLine
{
    std::vector<float> buf;
    int w = 0, mask = 0;
    void init (int minSize)
    {
        int n = 1; while (n < minSize) n <<= 1;
        buf.assign ((size_t) n, 0.0f); mask = n - 1; w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    // d = delay in samples (>= 1)
    float readLinear (float d) const
    {
        float rp = (float) w - d;
        int i = (int) std::floor (rp);
        float f = rp - (float) i;
        float a = buf[(size_t) (i & mask)], b = buf[(size_t) ((i + 1) & mask)];
        return a + f * (b - a);
    }
    float readHermite (float d) const
    {
        float rp = (float) w - d;
        int i = (int) std::floor (rp);
        float f = rp - (float) i;
        float xm1 = buf[(size_t) ((i - 1) & mask)], x0 = buf[(size_t) (i & mask)];
        float x1 = buf[(size_t) ((i + 1) & mask)], x2 = buf[(size_t) ((i + 2) & mask)];
        float c = (x1 - xm1) * 0.5f, v = x0 - x1, ww = c + v, a = ww + v + (x2 - x0) * 0.5f, b = ww + a;
        return ((a * f - b) * f + c) * f + x0;
    }
};

// JP-8000 flavoured stereo chorus
class Chorus
{
public:
    void prepare (float sr_)
    {
        sr = sr_; l.init ((int) (sr * 0.05f)); r.init ((int) (sr * 0.05f)); ph = 0.0f;
        onCoef = 1.0f - std::exp (-1.0f / (0.015f * sr)); // ~15 ms fade so the switch never clicks
    }
    void reset() { l.clear(); r.clear(); }
    void process (float* L, float* R, int n, bool on, float mixIn, float rate, float depth)
    {
        const float onTarget = on ? 1.0f : 0.0f;
        if (onGain < 0.0001f && ! on) { onGain = 0.0f; return; } // fully off: bypass
        if (mixIn <= 0.0001f) { onGain = onTarget; return; }
        const float inc = rate / sr;
        const float base = 0.0075f * sr, dep = depth * 0.0045f * sr;
        for (int s = 0; s < n; ++s)
        {
            onGain += (onTarget - onGain) * onCoef;
            const float mix = mixIn * onGain;
            ph += inc; if (ph >= 1.0f) ph -= 1.0f;
            float m = 1.0f - 4.0f * std::abs (ph - 0.5f); // triangle like the JP
            float inL = L[s], inR = R[s];
            l.push (inL); r.push (inR);
            float wl = l.readLinear (base + dep * m);
            float wr = r.readLinear (base - dep * m + dep);
            L[s] = inL + (wl - inL * 0.0f) * mix * 0.9f;
            R[s] = inR + wr * mix * 0.9f;
            L[s] *= 1.0f / (1.0f + 0.35f * mix); R[s] *= 1.0f / (1.0f + 0.35f * mix);
        }
    }
private:
    float sr = 48000.0f, ph = 0.0f, onGain = 1.0f, onCoef = 0.001f;
    DelayLine l, r;
};

// Tape/BBD-modelled delay inspired by Warps Parasites' orange (analog) delay mode:
// filtered + softly saturated feedback, a little hiss, tape-speed style pitch glide when the time changes,
// darker repeats at longer times, wow & flutter, and feedback that can self-oscillate without exploding.
class AnalogDelay
{
public:
    void prepare (float sr_)
    {
        sr = sr_;
        l.init ((int) (sr * 2.6f)); r.init ((int) (sr * 2.6f));
        curDelay = 0.375f * sr; lpL.reset(); lpR.reset(); hpL.reset(); hpR.reset();
    }
    void reset() { l.clear(); r.clear(); lpL.reset(); lpR.reset(); hpL.reset(); hpR.reset(); }

    void process (float* L, float* R, int n, int mode, float timeSec, float fb, float tone, float drive, float wow, float mix)
    {
        const bool analog = mode != DM_DIGITAL;
        const float target = clampf (timeSec, 0.005f, 2.5f) * sr;
        // tape-speed slew: time changes glide (with pitch shift) like changing a tape transport's speed
        const float slew = 1.0f - std::exp (-1.0f / ((analog ? 0.25f : 0.05f) * sr));
        // bandwidth falls as delay grows (slower "tape", longer bucket chain)
        float lpHz = analog ? clampf (11000.0f * std::sqrt (0.25f * sr / std::max (curDelay, 1.0f)), 1600.0f, 14000.0f) : 18000.0f;
        float hpHz = analog ? 90.0f : 20.0f;
        if (tone < 0.0f) lpHz *= std::exp2 (tone * 2.8f); else hpHz *= std::exp2 (tone * 3.2f);
        lpL.setCutoff (lpHz, sr); lpR.G = lpL.G;
        hpL.setCutoff (hpHz, sr); hpR.G = hpL.G;
        const float k = 0.6f + drive * 2.2f;
        const float hiss = analog ? 0.00025f * (0.5f + drive) : 0.0f;
        const float wowInc = 0.55f / sr, flutInc = 5.7f / sr;
        const float wowDepth = analog ? wow * 0.0035f * sr : 0.0f;
        const float flutDepth = analog ? wow * 0.00025f * sr : 0.0f;
        for (int s = 0; s < n; ++s)
        {
            curDelay += (target - curDelay) * slew;
            wowPh += wowInc; if (wowPh >= 1.0f) wowPh -= 1.0f;
            flPh += flutInc; if (flPh >= 1.0f) flPh -= 1.0f;
            drift += (rng.bipolar() - drift) * 0.00005f;
            float mod = fastSin (wowPh) * wowDepth + fastSin (flPh) * flutDepth + drift * wowDepth * 0.8f;
            float dL = clampf (curDelay + mod, 2.0f, (float) l.mask - 4.0f);
            float dR = clampf (curDelay + mod * (mode == DM_ANALOG ? -0.7f : 1.0f) + (mode == DM_ANALOG ? 0.0f : 0.0f), 2.0f, (float) r.mask - 4.0f);
            float wl = l.readHermite (dL);
            float wr = r.readHermite (dR);
            float fl = hpL.process (lpL.process (wl)) * fb;
            float fr = hpR.process (lpR.process (wr)) * fb;
            if (analog) { fl = fastTanh (fl * k) / k; fr = fastTanh (fr * k) / k; }
            else { fl = clampf (fl, -1.5f, 1.5f); fr = clampf (fr, -1.5f, 1.5f); }
            float inL = L[s], inR = R[s];
            float nz = rng.bipolar() * hiss;
            if (mode == DM_ANALOG_PINGPONG)
            {
                l.push ((inL + inR) * 0.5f + fr + nz);
                r.push (fl + nz);
            }
            else
            {
                l.push (inL + fl + nz);
                r.push (inR + fr + nz);
            }
            L[s] = inL + wl * mix;
            R[s] = inR + wr * mix;
        }
    }
private:
    float sr = 48000.0f, curDelay = 18000.0f, wowPh = 0.0f, flPh = 0.3f, drift = 0.0f;
    DelayLine l, r;
    OnePoleLP lpL, lpR;
    OnePoleHP hpL, hpR;
    Rng rng { 0xBEEF1234u };
};

// 8-line modulated FDN reverb voiced for long, smooth pad tails
class Reverb
{
public:
    void prepare (float sr_)
    {
        sr = sr_;
        static const float lenMs[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f };
        for (int i = 0; i < 8; ++i)
        {
            lens[i] = lenMs[i] * 0.001f * sr;
            lines[i].init ((int) (lens[i] + 64));
            modPh[i] = (float) i / 8.0f;
            modInc[i] = (0.11f + 0.07f * (float) i) / sr;
            damp[i].reset();
        }
        static const float apMs[4] = { 4.7f, 3.6f, 12.7f, 9.3f };
        for (int i = 0; i < 4; ++i)
        {
            apLen[i] = apMs[i] * 0.001f * sr;
            apL[i].init ((int) apLen[i] + 8); apR[i].init ((int) apLen[i] + 8);
        }
        pre.init ((int) (0.3f * sr));
        preR.init ((int) (0.3f * sr));
        hp.reset(); hpR.reset();
    }
    void reset()
    {
        for (auto& d : lines) d.clear();
        for (int i = 0; i < 4; ++i) { apL[i].clear(); apR[i].clear(); }
        pre.clear(); preR.clear();
    }

    void process (float* L, float* R, int n, float size, float dampAmt, float preMs, float mod, float width, float mix)
    {
        if (mix <= 0.0001f) return;
        const float rt60 = 0.5f + size * size * 16.0f;
        float g[8];
        for (int i = 0; i < 8; ++i) g[i] = std::pow (10.0f, -3.0f * lens[i] / (rt60 * sr));
        const float dampHz = 18000.0f * std::exp2 (-dampAmt * 5.0f);
        for (int i = 0; i < 8; ++i) damp[i].setCutoff (dampHz, sr);
        hp.setCutoff (110.0f, sr); hpR.G = hp.G;
        const float preS = std::max (1.0f, preMs * 0.001f * sr);
        const float modDepth = mod * 0.0006f * sr;
        for (int s = 0; s < n; ++s)
        {
            pre.push (L[s]); preR.push (R[s]);
            float il = hp.process (pre.readLinear (preS));
            float ir = hpR.process (preR.readLinear (preS));
            for (int a = 0; a < 4; ++a)
            {
                il = allpass (apL[a], apLen[a], il, 0.62f);
                ir = allpass (apR[a], apLen[a], ir, 0.62f);
            }
            float x[8];
            for (int i = 0; i < 8; ++i)
            {
                modPh[i] += modInc[i]; if (modPh[i] >= 1.0f) modPh[i] -= 1.0f;
                float d = lens[i] + fastSin (modPh[i]) * modDepth;
                x[i] = damp[i].process (lines[i].readLinear (d)) * g[i];
            }
            float outL = x[0] + x[2] + x[4] + x[6];
            float outR = x[1] + x[3] + x[5] + x[7];
            hadamard8 (x);
            for (int i = 0; i < 8; ++i) lines[i].push (x[i] + ((i & 1) ? ir : il) * 0.5f);
            float mid = (outL + outR) * 0.5f, side = (outL - outR) * 0.5f * width;
            float wl = (mid + side) * 0.6f, wr = (mid - side) * 0.6f;
            L[s] = L[s] * (1.0f - 0.35f * mix) + wl * mix;
            R[s] = R[s] * (1.0f - 0.35f * mix) + wr * mix;
        }
    }
private:
    static float allpass (DelayLine& d, float len, float x, float gg)
    {
        float del = d.readLinear (len);
        float v = x + gg * del;
        d.push (v);
        return del - gg * v;
    }
    static void hadamard8 (float* x)
    {
        for (int h = 1; h < 8; h <<= 1)
            for (int i = 0; i < 8; i += h * 2)
                for (int j = i; j < i + h; ++j) { float a = x[j], b = x[j + h]; x[j] = a + b; x[j + h] = a - b; }
        const float sc = 0.35355339f;
        for (int i = 0; i < 8; ++i) x[i] *= sc;
    }

    float sr = 48000.0f;
    DelayLine lines[8], apL[4], apR[4], pre, preR;
    float lens[8] {}, apLen[4] {}, modPh[8] {}, modInc[8] {};
    OnePoleLP damp[8];
    OnePoleHP hp, hpR;
};
} // namespace bb
