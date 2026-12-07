// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <vector>
#include <memory>
#include <algorithm>

namespace bb
{
// Band-limited morphing wavetable banks (built once at startup).
class WavetableBank
{
public:
    static constexpr int kFrames = 32;
    static constexpr int kSize = 1024;   // samples per cycle
    static constexpr int kMips = 10;     // mip m keeps harmonics <= 512 >> m
    static constexpr int kNumBanks = 8;

    // returns pointer to kSize floats (plus 1 guard sample)
    const float* frame (int mip, int f) const { return data.data() + ((size_t) mip * kFrames + f) * (kSize + 1); }

    std::vector<float> data;
};

class Wavetables
{
public:
    static const Wavetables& get();
    const WavetableBank& bank (int b) const { return banks[(size_t) b]; }

    // pick mip so harmonics stay under nyquist; f0 in Hz
    static int mipFor (float f0, float sr)
    {
        float maxH = (sr * 0.5f) / std::max (1.0f, f0);
        int m = 0;
        int h = 512;
        while (h > maxH && m < WavetableBank::kMips - 1) { h >>= 1; ++m; }
        return m;
    }

private:
    Wavetables();
    std::vector<WavetableBank> banks;
};
} // namespace bb
