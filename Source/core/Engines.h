// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "DspUtil.h"
#include "Envelope.h"
#include "Filter.h"
#include "Params.h"
#include "SampleData.h"
#include "Wavetables.h"

namespace bb
{
struct ElementCtx
{
    float sr = 48000.0f;
    float freq = 440.0f;    // element frequency in Hz
    float p[4] {};          // engine macros P1..P4 (0..1)
    int engine = 0;
    const SampleData* sample = nullptr;
};

// One vector element: a switchable synthesis engine.
class Element
{
public:
    ADSR env;

    void prepare (float sr, uint32_t seed)
    {
        sampleRate = sr;
        env.setSampleRate (sr);
        rng = Rng (seed * 2654435761u + 17u);
    }

    void start (int engine)
    {
        initEngine (engine);
        // JP-8000 style: free-running random phases for supersaw so every note sounds alive.
        for (int i = 0; i < 7; ++i) ph[i] = rng.next01();
        subPh = 0.0f;
        fmCar = fmMod = 0.0f; fmPrev = 0.0f; bite = 1.0f;
        smpPos = -1.0; smpDir = 1;
        for (auto& f : fmt) f.reset();
        for (auto& f : fmtR) f.reset();
        hpL.reset(); hpR.reset();
    }

    void render (float* L, float* R, int n, const ElementCtx& c)
    {
        if (c.engine != engine) initEngine (c.engine);
        switch (engine)
        {
            case ENG_SUPERSAW:  renderSupersaw (L, R, n, c); break;
            case ENG_VACLASSIC: renderVA (L, R, n, c); break;
            case ENG_FM:        renderFM (L, R, n, c); break;
            case ENG_WAVETABLE: renderWT (L, R, n, c); break;
            case ENG_VOCAL:     renderVocal (L, R, n, c); break;
            default:            renderSample (L, R, n, c); break;
        }
    }

private:
    void initEngine (int e)
    {
        engine = e;
        for (int i = 0; i < 7; ++i) ph[i] = rng.next01();
        for (int i = 0; i < 3; ++i) drift[i] = 0.0f;
        smpPos = -1.0;
    }

    // ---------------- JP-8000 style supersaw (after Adam Szabo's analysis) ----------------
    static float detuneCurve (float x)
    {
        static const double c[12] = { 10028.7312891634, -50818.8652045924, 111363.4808729368, -138150.6761080548,
                                      106649.6679158292, -53046.9642751875, 17019.9518580080, -3425.0836591318,
                                      404.2703938388, -24.1878824391, 0.6717417634, 0.0030115596 };
        double y = c[0];
        for (int i = 1; i < 12; ++i) y = y * x + c[i];
        return (float) y;
    }

    void renderSupersaw (float* L, float* R, int n, const ElementCtx& c)
    {
        static const float offs[7] = { -0.11002313f, -0.06288439f, -0.01952356f, 0.0f, 0.01991221f, 0.06216538f, 0.10745242f };
        static const float spreadPos[7] = { -1.0f, 0.66f, -0.33f, 0.0f, 0.33f, -0.66f, 1.0f };
        const float det = clampf (detuneCurve (clampf (c.p[0], 0.0f, 1.0f)), 0.0f, 1.0f);
        const float mix = c.p[1];
        const float gC = -0.55366f * mix + 0.99785f;
        const float gS = -0.73764f * mix * mix + 1.2841f * mix + 0.044372f;
        float inc[7], gl[7], gr[7];
        for (int i = 0; i < 7; ++i)
        {
            inc[i] = std::min (0.45f, c.freq * (1.0f + offs[i] * det) / c.sr);
            float pos = spreadPos[i] * c.p[2];
            float g = (i == 3 ? gC : gS) * 0.75f;
            gl[i] = g * std::sqrt (0.5f * (1.0f - pos));
            gr[i] = g * std::sqrt (0.5f * (1.0f + pos));
        }
        const float subInc = inc[3] * 0.5f;
        const float subG = c.p[3] * 0.45f;
        hpL.setCutoff (c.freq, c.sr); hpR.G = hpL.G;
        for (int s = 0; s < n; ++s)
        {
            float l = 0.0f, r = 0.0f;
            for (int i = 0; i < 7; ++i)
            {
                float p = ph[i] += inc[i];
                if (p >= 1.0f) { p -= 1.0f; ph[i] = p; }
                float v = 2.0f * p - 1.0f - polyBlep (p, inc[i]);
                l += v * gl[i]; r += v * gr[i];
            }
            l = hpL.process (l); r = hpR.process (r);
            if (subG > 0.0f)
            {
                subPh += subInc; if (subPh >= 1.0f) subPh -= 1.0f;
                float sq = (subPh < 0.5f ? 1.0f : -1.0f) + polyBlep (subPh, subInc) - polyBlep (wrap01 (subPh + 0.5f), subInc);
                l += sq * subG; r += sq * subG;
            }
            L[s] = l; R[s] = r;
        }
    }

    // ---------------- VA classic: saw / pulse / triangle + sub + dual ----------------
    static float blepSaw (float p, float dt) { return 2.0f * p - 1.0f - polyBlep (p, dt); }

    float vaOsc (float& phase, float inc, float shape, float pw)
    {
        float p = phase += inc;
        if (p >= 1.0f) { p -= 1.0f; phase = p; }
        float saw = blepSaw (p, inc);
        float pulse = saw - blepSaw (wrap01 (p + pw), inc);
        float tri = 1.0f - 4.0f * std::abs (p - 0.5f);
        if (shape < 0.5f) { float t = shape * 2.0f; return saw * (1.0f - t) + pulse * t; }
        float t = (shape - 0.5f) * 2.0f;
        return pulse * (1.0f - t) + tri * t;
    }

    void renderVA (float* L, float* R, int n, const ElementCtx& c)
    {
        const float inc = std::min (0.45f, c.freq / c.sr);
        const float dual = c.p[3];
        const float inc2 = std::min (0.45f, inc * std::exp2 ((dual * 25.0f) / 1200.0f));
        const float pw = 0.5f - 0.46f * c.p[1];
        const float subG = c.p[2] * 0.5f;
        hpL.setCutoff (12.0f, c.sr); hpR.G = hpL.G;
        for (int s = 0; s < n; ++s)
        {
            float a = vaOsc (ph[0], inc, c.p[0], pw) * 0.5f;
            float l = a, r = a;
            if (dual > 0.001f)
            {
                float b = vaOsc (ph[1], inc2, c.p[0], pw) * 0.5f;
                l = a * 0.85f + b * 0.35f; r = a * 0.35f + b * 0.85f;
            }
            if (subG > 0.0f)
            {
                subPh += inc * 0.5f; if (subPh >= 1.0f) subPh -= 1.0f;
                float sq = (subPh < 0.5f ? 1.0f : -1.0f) + polyBlep (subPh, inc * 0.5f) - polyBlep (wrap01 (subPh + 0.5f), inc * 0.5f);
                l += sq * subG; r += sq * subG;
            }
            L[s] = hpL.process (l); R[s] = hpR.process (r);
        }
    }

    // ---------------- 2-op FM with feedback and attack "bite" (SY/TG flavoured) ----------------
    void renderFM (float* L, float* R, int n, const ElementCtx& c)
    {
        const float ratio = fmRatioFromParam (c.p[0]);
        const float incC = c.freq / c.sr;
        const float incM = incC * ratio;
        const float baseIdx = c.p[1] * c.p[1] * 1.6f;
        const float fb = c.p[2] * 0.35f;
        const float biteAmt = c.p[3] * 2.5f;
        const float biteCoef = std::exp (-1.0f / (0.18f * c.sr));
        // tame index at high pitches to limit aliasing
        const float hiTame = clampf (1.0f - (c.freq * ratio - 3000.0f) / 9000.0f, 0.15f, 1.0f);
        for (int s = 0; s < n; ++s)
        {
            fmMod += incM; if (fmMod >= 1.0f) fmMod -= 1.0f;
            fmCar += incC; if (fmCar >= 1.0f) fmCar -= 1.0f;
            float m = fastSin (fmMod + fb * fmPrev);
            fmPrev = 0.5f * (m + fmPrev);
            float idx = (baseIdx + biteAmt * bite) * hiTame;
            bite *= biteCoef;
            float v = fastSin (fmCar + idx * m) * 0.42f;
            L[s] = v; R[s] = v;
        }
    }

    // ---------------- Wavetable (8 morphing banks) ----------------
    static inline float readTable (const float* t, float phase)
    {
        float p = phase * WavetableBank::kSize;
        int i = (int) p; float f = p - (float) i;
        return t[i] + f * (t[i + 1] - t[i]);
    }

    float wtSample (const WavetableBank& b, int mip, int f0, int f1, float ff, float phase, float warp)
    {
        if (warp > 0.001f)
        {
            float w = 0.5f - warp * 0.45f;
            phase = phase < w ? phase * 0.5f / w : 0.5f + (phase - w) * 0.5f / (1.0f - w);
        }
        float a = readTable (b.frame (mip, f0), phase);
        float bb_ = readTable (b.frame (mip, f1), phase);
        return a + ff * (bb_ - a);
    }

    void renderWT (float* L, float* R, int n, const ElementCtx& c)
    {
        const auto& bank = Wavetables::get().bank (wavetableBankFromParam (c.p[0]));
        const float pos = clampf (c.p[1], 0.0f, 1.0f) * (WavetableBank::kFrames - 1);
        const int f0 = std::min ((int) pos, WavetableBank::kFrames - 1);
        const int f1 = std::min (f0 + 1, WavetableBank::kFrames - 1);
        const float ff = pos - (float) f0;
        const float warp = c.p[2];
        const float uni = c.p[3];
        const float spreadRatio = std::exp2 ((uni * 18.0f) / 1200.0f);
        int mip = Wavetables::mipFor (c.freq * spreadRatio * (1.0f + warp * 2.0f), c.sr);
        const float inc = c.freq / c.sr;
        for (int s = 0; s < n; ++s)
        {
            ph[0] += inc; if (ph[0] >= 1.0f) ph[0] -= 1.0f;
            float v = wtSample (bank, mip, f0, f1, ff, ph[0], warp) * 1.1f;
            float l = v, r = v;
            if (uni > 0.001f)
            {
                ph[1] += inc * spreadRatio; if (ph[1] >= 1.0f) ph[1] -= 1.0f;
                ph[2] += inc / spreadRatio; if (ph[2] >= 1.0f) ph[2] -= 1.0f;
                float a = wtSample (bank, mip, f0, f1, ff, ph[1], warp) * 0.8f * uni;
                float b = wtSample (bank, mip, f0, f1, ff, ph[2], warp) * 0.8f * uni;
                l = v * 0.8f + a; r = v * 0.8f + b;
            }
            L[s] = l; R[s] = r;
        }
    }

    // ---------------- Vocal: glottal ensemble through morphing formant bank ----------------
    void renderVocal (float* L, float* R, int n, const ElementCtx& c)
    {
        static const float tf[5][4] = { { 800, 1150, 2800, 3500 }, { 400, 1600, 2700, 3300 }, { 350, 1700, 2700, 3700 },
                                        { 450, 800, 2830, 3500 }, { 325, 700, 2530, 3500 } };
        static const float tb[5][4] = { { 80, 90, 120, 130 }, { 60, 80, 120, 150 }, { 50, 100, 120, 150 },
                                        { 70, 80, 100, 130 }, { 50, 60, 170, 180 } };
        static const float tg[5][4] = { { 0, -4, -20, -36 }, { 0, -24, -30, -35 }, { 0, -20, -30, -36 },
                                        { 0, -9, -16, -28 }, { 0, -12, -30, -40 } };
        float x = clampf (c.p[0], 0.0f, 1.0f) * 4.0f;
        int vi = std::min (3, (int) x); float vf = x - (float) vi;
        float shift = 0.7f * std::exp2 (c.p[1]);
        float gains[4];
        for (int k = 0; k < 4; ++k)
        {
            float F = (tf[vi][k] + (tf[vi + 1][k] - tf[vi][k]) * vf) * shift;
            float B = (tb[vi][k] + (tb[vi + 1][k] - tb[vi][k]) * vf) * (0.8f + 0.4f * shift);
            float G = tg[vi][k] + (tg[vi + 1][k] - tg[vi][k]) * vf;
            gains[k] = std::pow (10.0f, (G * 0.8f) / 20.0f);
            fmt[k].set (F, F / B, c.sr);
            fmtR[k].a1 = fmt[k].a1; fmtR[k].a2 = fmt[k].a2; fmtR[k].a3 = fmt[k].a3; fmtR[k].k = fmt[k].k;
        }
        const float ens = c.p[3];
        const float breath = c.p[2];
        // slow random drift per ensemble voice
        for (int i = 0; i < 3; ++i) drift[i] += (rng.bipolar() * 0.5f - drift[i]) * 0.002f * (float) n;
        float incs[3];
        for (int i = 0; i < 3; ++i)
        {
            float cents = (i == 0 ? 0.0f : (i == 1 ? -1.0f : 1.0f)) * ens * 22.0f + drift[i] * (4.0f + 10.0f * ens);
            incs[i] = std::min (0.45f, c.freq * std::exp2 (cents / 1200.0f) / c.sr);
        }
        glotLP.setCutoff (std::min (6000.0f, 2200.0f + c.freq * 4.0f), c.sr);
        glotLPR.G = glotLP.G;
        for (int s = 0; s < n; ++s)
        {
            float src[3];
            for (int i = 0; i < 3; ++i)
            {
                float p = ph[i] += incs[i];
                if (p >= 1.0f) { p -= 1.0f; ph[i] = p; }
                src[i] = -blepSaw (p, incs[i]);
            }
            float noise = rng.bipolar();
            float l = src[0], r = src[0];
            if (ens > 0.001f) { l = (src[0] + src[1] * ens) * 0.8f; r = (src[0] + src[2] * ens) * 0.8f; }
            float asp = noise * breath * 0.9f;
            l = glotLP.process (l * (1.0f - 0.5f * breath)) + asp;
            r = glotLPR.process (r * (1.0f - 0.5f * breath)) + asp;
            float ol = 0.0f, orr = 0.0f;
            for (int k = 0; k < 4; ++k) { ol += fmt[k].process (l) * gains[k]; orr += fmtR[k].process (r) * gains[k]; }
            L[s] = ol * 2.0f; R[s] = orr * 2.0f;
        }
    }

    // ---------------- Sample playback with crossfaded loop / ping-pong ----------------
    void renderSample (float* L, float* R, int n, const ElementCtx& c)
    {
        const SampleData* sd = c.sample;
        const int len = sd ? sd->length() : 0;
        if (len < 16) { for (int s = 0; s < n; ++s) L[s] = R[s] = 0.0f; return; }
        const float* dl = sd->left.data();
        const float* dr = sd->right.empty() ? dl : sd->right.data();
        const int mode = c.p[3] < 0.33f ? 0 : (c.p[3] < 0.66f ? 1 : 2);
        double ls = (double) c.p[1] * (len - 4);
        double le = (double) c.p[2] * (len - 4);
        if (le < ls + 64.0) le = std::min ((double) len - 4, ls + 64.0);
        if (le <= ls) { ls = 0.0; le = len - 4; }
        const double loopLen = le - ls;
        const double xf = std::min (2048.0, loopLen * 0.25);
        const double rate = (double) c.freq / 261.6255653 * (sd->sampleRate / (double) c.sr);
        if (smpPos < 0.0 || smpPos >= len)
        {
            smpPos = (double) c.p[0] * (len - 4);
            smpDir = 1;
            if (mode != 0 && smpPos >= le) smpPos = ls;
        }
        for (int s = 0; s < n; ++s)
        {
            if (mode == 0 && smpPos >= len - 2) { L[s] = R[s] = 0.0f; continue; }
            float l = hermite (dl, len, smpPos), r = hermite (dr, len, smpPos);
            if (mode == 1 && smpPos > le - xf)
            {
                double other = smpPos - loopLen;
                float t = (float) ((smpPos - (le - xf)) / xf);
                l = l * (1.0f - t) + hermite (dl, len, other) * t;
                r = r * (1.0f - t) + hermite (dr, len, other) * t;
            }
            L[s] = l; R[s] = r;
            smpPos += rate * smpDir;
            if (mode == 1 && smpPos >= le) smpPos -= loopLen;
            else if (mode == 2)
            {
                if (smpDir > 0 && smpPos >= le) { smpPos = le - (smpPos - le); smpDir = -1; }
                else if (smpDir < 0 && smpPos <= ls) { smpPos = ls + (ls - smpPos); smpDir = 1; }
            }
        }
    }

    float sampleRate = 48000.0f;
    int engine = -1;
    Rng rng;
    float ph[7] {};
    float subPh = 0.0f;
    float fmCar = 0.0f, fmMod = 0.0f, fmPrev = 0.0f, bite = 1.0f;
    float drift[3] {};
    FormantBP fmt[4], fmtR[4];
    OnePoleLP glotLP, glotLPR;
    OnePoleHP hpL, hpR;
    double smpPos = -1.0;
    int smpDir = 1;
};
} // namespace bb
