#include "../Source/core/Synth.h"
#include "../Source/FactoryPresets.h"
#include <cstdio>
#include <algorithm>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <cmath>
using namespace bb;
int main()
{
    const int sr = 48000, block = 512;
    int bad = 0;
    for (auto& fp : factoryPresets())
    {
        std::vector<float> p (P_NUM_PARAMS);
        for (int i = 0; i < P_NUM_PARAMS; ++i) p[(size_t) i] = paramSpecs()[(size_t) i].def;
        for (auto& kv : fp.values)
        {
            int idx = findParam (kv.first);
            if (idx < 0) { std::printf ("  !! unknown id %s in %s\n", kv.first.c_str(), fp.name.c_str()); ++bad; continue; }
            auto& s = paramSpecs()[(size_t) idx];
            if (kv.second < s.min || kv.second > s.max) { std::printf ("  !! %s out of range in %s\n", kv.first.c_str(), fp.name.c_str()); ++bad; }
            p[(size_t) idx] = kv.second;
        }
        // only presets that say so in their name ("load D") may rely on a sample
        if (fp.name.find ("(load") == std::string::npos)
            for (int e = 0; e < kNumElements; ++e)
                if ((int) p[(size_t) ep (e, E_ENGINE)] == ENG_SAMPLE && p[(size_t) ep (e, E_LEVEL)] > 0.0f)
                { std::printf ("  !! %s needs a sample on element %c\n", fp.name.c_str(), 'A' + e); ++bad; }
        Synth syn; syn.prepare (sr, block);
        SampleData sd; sd.sampleRate = 44100;
        for (int i = 0; i < 88200; ++i) sd.left.push_back (0.5f * std::sin (2 * M_PI * 261.63 * i / 44100.0) * (1.0f + 0.3f * std::sin (i * 0.0003)));
        const SampleData* smp[4] = { &sd, &sd, &sd, &sd };
        int total = sr * 8; std::vector<float> L (block), R (block);
        float peak = 0; double rms = 0; int nan = 0;
        for (int pos = 0; pos < total; pos += block)
        {
            MidiEvent ev[4]; int ne = 0;
            if (pos == 0) { ev[ne++] = { 100, 0x90, 48, 100 }; ev[ne++] = { 100, 0x90, 55, 100 }; ev[ne++] = { 100, 0x90, 63, 100 }; }
            if (pos == sr * 5 / block * block) { ev[ne++] = { 0, 0x80, 48, 0 }; ev[ne++] = { 0, 0x80, 55, 0 }; ev[ne++] = { 0, 0x80, 63, 0 }; }
            HostInfo h;
            syn.process (L.data(), R.data(), block, p.data(), smp, ev, ne, h);
            for (int i = 0; i < block; ++i) { if (! std::isfinite (L[i])) ++nan; peak = std::max (peak, std::abs (L[i])); rms += L[i] * L[i]; }
        }
        rms = std::sqrt (rms / total);
        std::printf ("%-30s %-8s peak %.3f rms %.4f %s\n", fp.name.c_str(), fp.category.c_str(), peak, rms, nan ? "NAN!" : "");
        if (nan || rms < 0.005 || peak > 0.999f) { std::printf ("  !! level check failed\n"); ++bad; }
    }
    std::printf ("%d problems\n", bad);
    return bad == 0 ? 0 : 1;
}
