// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace bb
{
constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

inline float clampf (float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float midiToHz (float n) { return 440.0f * std::exp2 ((n - 69.0f) * (1.0f / 12.0f)); }
inline float dbToGain (float db) { return db <= -47.9f ? 0.0f : std::pow (10.0f, db * 0.05f); }

inline float polyBlep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

inline float wrap01 (float p) { return p - std::floor (p); }

// fast sine via table, phase in cycles
struct SineTable
{
    static constexpr int N = 4096;
    float t[N + 1];
    SineTable() { for (int i = 0; i <= N; ++i) t[i] = std::sin (kTwoPi * (float) i / N); }
    static const SineTable& get() { static SineTable s; return s; }
};
inline float fastSin (float phaseCycles)
{
    const auto& s = SineTable::get();
    float p = wrap01 (phaseCycles) * SineTable::N;
    int i = (int) p;
    float f = p - (float) i;
    return s.t[i] + f * (s.t[i + 1] - s.t[i]);
}

inline float fastTanh (float x)
{
    x = clampf (x, -3.0f, 3.0f);
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

struct Rng
{
    uint32_t s = 0x12345678u;
    explicit Rng (uint32_t seed = 0x12345678u) : s (seed ? seed : 1u) {}
    uint32_t nextU() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float next01() { return (float) (nextU() >> 8) * (1.0f / 16777216.0f); }
    float bipolar() { return next01() * 2.0f - 1.0f; }
};

inline float hermite (const float* d, int len, double pos)
{
    int i = (int) pos;
    float f = (float) (pos - i);
    auto at = [&] (int k) { k = k < 0 ? 0 : (k >= len ? len - 1 : k); return d[k]; };
    float xm1 = at (i - 1), x0 = at (i), x1 = at (i + 1), x2 = at (i + 2);
    float c = (x1 - xm1) * 0.5f;
    float v = x0 - x1;
    float w = c + v;
    float a = w + v + (x2 - x0) * 0.5f;
    float b = w + a;
    return ((a * f - b) * f + c) * f + x0;
}

// one-pole TPT highpass
struct OnePoleHP
{
    float s = 0.0f, G = 0.0f;
    void setCutoff (float hz, float sr) { float g = std::tan (kPi * clampf (hz, 5.0f, sr * 0.45f) / sr); G = g / (1.0f + g); }
    float process (float x) { float v = (x - s) * G; float lp = v + s; s = lp + v; return x - lp; }
    void reset() { s = 0.0f; }
};
struct OnePoleLP
{
    float s = 0.0f, G = 0.0f;
    void setCutoff (float hz, float sr) { float g = std::tan (kPi * clampf (hz, 5.0f, sr * 0.45f) / sr); G = g / (1.0f + g); }
    float process (float x) { float v = (x - s) * G; float lp = v + s; s = lp + v; return lp; }
    void reset() { s = 0.0f; }
};
} // namespace bb
