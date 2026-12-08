// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Loudness calibration for the factory presets.
// Plays every preset the way it is meant to be played (bass lines for basses, melodies for leads,
// stabs for keys, held chords for pads, arps and textures), measures K-weighted loudness
// (ITU-R BS.1770 pre-filter, ungated) with Master at 0 dB, and prints the Master setting that brings
// each preset to the bank's reference loudness.
//
//   c++ -std=c++17 -O2 Tests/loudness.cpp Source/FactoryPresets.cpp Source/core/*.cpp -o loudness && ./loudness
#include "../Source/core/Synth.h"
#include "../Source/FactoryPresets.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
using namespace bb;

namespace
{
struct Biquad
{
    double b0, b1, b2, a1, a2, z1 = 0, z2 = 0;
    float process (float x)
    {
        double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
};

// BS.1770 K-weighting at 48 kHz
Biquad shelf() { return { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 }; }
Biquad rlb()   { return { 1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621 }; }

enum Role { BASS, LEAD, STAB, HOLD };

Role roleFor (const FactoryPreset& fp, const std::vector<float>& p)
{
    const bool mono = p[P_MONO] > 0.5f;
    if (fp.category == "Bass" || (mono && fp.category == "Vector")) return BASS;
    if (fp.category == "Lead") return LEAD;
    if (fp.category == "Keys") return STAB;
    return HOLD;
}

struct Note { double on, off; int key; };

std::vector<Note> pattern (Role r)
{
    std::vector<Note> n;
    switch (r)
    {
        case BASS:
        {
            const int k[] = { 36, 36, 39, 41, 36, 43, 41, 39 };
            for (int i = 0; i < 16; ++i) n.push_back ({ 0.25 * i, 0.25 * i + 0.2, k[i % 8] });
            break;
        }
        case LEAD:
        {
            const int k[] = { 72, 74, 75, 79, 77, 75, 74, 70 };
            for (int i = 0; i < 8; ++i) n.push_back ({ 0.5 * i, 0.5 * i + 0.45, k[i] });
            break;
        }
        case STAB:
            for (int i = 0; i < 4; ++i)
                for (int k : { 60, 63, 67, 70 }) n.push_back ({ 1.0 * i, 1.0 * i + 0.4, k });
            break;
        case HOLD:
            for (int k : { 48, 55, 63 }) n.push_back ({ 0.0, 4.0, k });
            break;
    }
    return n;
}

struct Result { double lufs; float peak; };

Result measure (const FactoryPreset& fp, float masterDb)
{
    const int sr = 48000, block = 256;
    std::vector<float> p (P_NUM_PARAMS);
    for (int i = 0; i < P_NUM_PARAMS; ++i) p[(size_t) i] = paramSpecs()[(size_t) i].def;
    for (auto& kv : fp.values) { int idx = findParam (kv.first); if (idx >= 0) p[(size_t) idx] = kv.second; }
    p[P_MASTER] = masterDb;

    Synth syn; syn.prepare (sr, block);
    const SampleData* smp[4] = { nullptr, nullptr, nullptr, nullptr }; // the genre bank must not need samples
    const auto notes = pattern (roleFor (fp, p));
    const int total = sr * 5;
    std::vector<float> L (block), R (block);
    Biquad sL = shelf(), sR = shelf(), hL = rlb(), hR = rlb();
    double sum = 0; long count = 0; float peak = 0;
    for (int pos = 0; pos < total; pos += block)
    {
        std::vector<MidiEvent> ev;
        for (auto& nt : notes)
        {
            int on = (int) (nt.on * sr), off = (int) (nt.off * sr);
            if (on >= pos && on < pos + block) ev.push_back ({ on - pos, 0x90, (uint8_t) nt.key, 100 });
            if (off >= pos && off < pos + block) ev.push_back ({ off - pos, 0x80, (uint8_t) nt.key, 0 });
        }
        std::stable_sort (ev.begin(), ev.end(), [] (const MidiEvent& a, const MidiEvent& b) { return a.pos < b.pos; });
        HostInfo h;
        syn.process (L.data(), R.data(), block, p.data(), smp, ev.data(), (int) ev.size(), h);
        for (int i = 0; i < block; ++i)
        {
            peak = std::max (peak, std::max (std::abs (L[i]), std::abs (R[i])));
            float l = hL.process (sL.process (L[i])), r = hR.process (sR.process (R[i]));
            if (pos >= sr / 2 && pos < sr * 4) { sum += (double) l * l + (double) r * r; ++count; }
        }
    }
    return { -0.691 + 10.0 * std::log10 (sum / std::max (1L, count) + 1e-20), peak };
}
} // namespace

int main (int argc, char** argv)
{
    // the reference is the median loudness of the original 1.x bank at its own Master settings
    const bool table = argc > 1 && std::string (argv[1]) == "table";
    const auto& bank = factoryPresets();
    std::vector<double> ref;
    for (size_t i = 0; i < 16 && i < bank.size(); ++i)
    {
        float m = paramSpecs()[P_MASTER].def;
        for (auto& kv : bank[i].values) if (kv.first == "master") m = kv.second;
        ref.push_back (measure (bank[i], m).lufs);
    }
    std::vector<double> sorted = ref;
    std::sort (sorted.begin(), sorted.end());
    const double target = sorted[sorted.size() / 2];
    if (! table) std::printf ("reference loudness %.1f LUFS (median of the original bank)\n", target);

    for (size_t i = 16; i < bank.size(); ++i)
    {
        const auto& fp = bank[i];
        auto r0 = measure (fp, 0.0f);
        float m = (float) (target - r0.lufs);
        // keep peaks clear of the soft clipper (it starts at 0.85)
        const float peakAt = r0.peak * std::pow (10.0f, m / 20.0f);
        if (peakAt > 0.8f) m -= 20.0f * std::log10 (peakAt / 0.8f);
        m = std::round (std::max (-48.0f, std::min (6.0f, m)) * 2.0f) / 2.0f;
        auto r1 = measure (fp, m);
        if (table) std::printf ("        { \"%s\", %.1ff },\n", fp.name.c_str(), m);
        else std::printf ("%-30s %-8s master %+5.1f dB -> %6.1f LUFS  peak %.2f\n", fp.name.c_str(), fp.category.c_str(), m, r1.lufs, r1.peak);
    }
    return 0;
}
