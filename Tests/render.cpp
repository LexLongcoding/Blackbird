// Offline test renderer for the Blackbird DSP core (no JUCE)
#include "../Source/core/Synth.h"
#include <cstdio>
#include <algorithm>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <vector>
#include <string>
#include <cmath>
#include <chrono>
using namespace bb;

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    int n = (int) L.size(); int dataBytes = n * 4;
    auto w32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + dataBytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    w32 (16); w16 (1); w16 (2); w32 (sr); w32 (sr * 4); w16 (4); w16 (16);
    std::fwrite ("data", 1, 4, f); w32 (dataBytes);
    for (int i = 0; i < n; ++i)
    {
        int16_t a = (int16_t) std::lround (clampf (L[i], -1, 1) * 32767), b = (int16_t) std::lround (clampf (R[i], -1, 1) * 32767);
        std::fwrite (&a, 2, 1, f); std::fwrite (&b, 2, 1, f);
    }
    std::fclose (f);
}

struct Note { double t; int note; double dur; };

static std::vector<float> defaults()
{
    std::vector<float> p (P_NUM_PARAMS);
    for (int i = 0; i < P_NUM_PARAMS; ++i) p[(size_t) i] = paramSpecs()[(size_t) i].def;
    return p;
}

static void render (const std::string& name, std::vector<float> p, const std::vector<Note>& notes, double seconds,
                    const SampleData* smp = nullptr, std::vector<std::pair<double, std::pair<int,float>>> automation = {})
{
    const int sr = 48000, block = 256;
    Synth s; s.prepare (sr, block);
    int total = (int) (seconds * sr);
    std::vector<float> L ((size_t) total), R ((size_t) total);
    const SampleData* samples[4] = { smp, smp, smp, smp };
    std::vector<MidiEvent> evs;
    auto t0 = std::chrono::steady_clock::now();
    for (int pos = 0; pos < total; pos += block)
    {
        int n = std::min (block, total - pos);
        evs.clear();
        for (auto& nt : notes)
        {
            int on = (int) (nt.t * sr), off = (int) ((nt.t + nt.dur) * sr);
            if (on >= pos && on < pos + n) evs.push_back ({ on - pos, 0x90, (uint8_t) nt.note, 100 });
            if (off >= pos && off < pos + n) evs.push_back ({ off - pos, 0x80, (uint8_t) nt.note, 0 });
        }
        std::sort (evs.begin(), evs.end(), [] (auto& a, auto& b) { return a.pos < b.pos; });
        for (auto& a : automation) if (a.first * sr >= pos && a.first * sr < pos + n) p[(size_t) a.second.first] = a.second.second;
        HostInfo h;
        s.process (L.data() + pos, R.data() + pos, n, p.data(), samples, evs.data(), (int) evs.size(), h);
    }
    double cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    float peak = 0; double rms = 0; int nans = 0;
    for (int i = 0; i < total; ++i)
    {
        if (! std::isfinite (L[(size_t) i]) || ! std::isfinite (R[(size_t) i])) ++nans;
        peak = std::max (peak, std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i])));
        rms += L[(size_t) i] * L[(size_t) i];
    }
    rms = std::sqrt (rms / total);
    std::printf ("%-22s peak %.3f  rms %.4f  nans %d  realtime x%.1f\n", name.c_str(), peak, rms, nans, seconds / cpu);
    writeWav ("render_" + name + ".wav", L, R, sr);
}

int main()
{
    std::vector<Note> chord = { { 0.1, 48, 3.0 }, { 0.1, 55, 3.0 }, { 0.1, 60, 3.0 }, { 0.1, 64, 3.0 } };
    auto solo = [] (int engine) {
        auto p = defaults();
        for (int e = 0; e < 4; ++e) p[(size_t) ep (e, E_ENGINE)] = (float) engine;
        p[P_REV_ON] = 0; p[P_DLY_ON] = 0; p[P_CHO_MIX] = 0;
        return p;
    };
    const char* names[] = { "supersaw", "vaclassic", "fm", "wavetable", "vocal", "sample" };
    // synth sample: decaying bell-ish tone at C4
    SampleData sd; sd.sampleRate = 44100; sd.name = "test";
    for (int i = 0; i < 44100 * 2; ++i) { double t = i / 44100.0; sd.left.push_back ((float) (0.6 * std::sin (2 * M_PI * 261.63 * t) * std::exp (-t * 1.5) + 0.2 * std::sin (2 * M_PI * 523.25 * t))); }
    for (int e = 0; e < ENG_COUNT; ++e) render (names[e], solo (e), chord, 5.0, &sd);

    // default patch (4 different engines, centre vector, FX on)
    render ("default_patch", defaults(), chord, 7.0, &sd);

    // vector envelope looping + all engines
    auto p = defaults(); p[P_VENV_ON] = 1; p[P_VENV_LOOP] = 2; for (int i = 0; i < 4; ++i) p[(size_t) (P_VENV_T1 + i)] = 0.8f;
    render ("vector_env", p, { { 0.1, 52, 6.0 }, { 0.1, 59, 6.0 }, { 0.1, 64, 6.0 } }, 9.0, &sd);

    // arp + mono
    p = defaults(); p[P_ARP_ON] = 1; p[P_ARP_OCT] = 2; p[P_AATT] = 0.002f; p[P_AREL] = 0.2f;
    render ("arp", p, { { 0.1, 60, 3.0 }, { 0.1, 63, 3.0 }, { 0.1, 67, 3.0 } }, 4.5, &sd);
    p = defaults(); p[P_MONO] = 1; p[P_GLIDE] = 0.15f; p[P_AATT] = 0.01f;
    render ("mono_glide", p, { { 0.1, 48, 0.6 }, { 0.5, 55, 0.6 }, { 0.9, 60, 0.6 }, { 1.6, 43, 1.0 } }, 4.0, &sd);

    // analog delay self-oscillation + time change (tape pitch glide)
    p = defaults(); p[P_DLY_FB] = 1.1f; p[P_DLY_MIX] = 0.6f; p[P_DLY_SYNC] = 0; p[P_DLY_MS] = 300; p[P_AREL] = 0.1f; p[P_AATT] = 0.0f;
    render ("delay_selfosc", p, { { 0.1, 60, 0.15 } }, 8.0, &sd, { { 3.0, { P_DLY_MS, 120.0f } }, { 5.0, { P_DLY_MS, 700.0f } } });

    // stress: 16 voices all supersaw w/ unison-ish
    p = solo (ENG_SUPERSAW); p[P_REV_ON] = 1; p[P_DLY_ON] = 1; p[P_CHO_MIX] = 0.5f;
    std::vector<Note> big; for (int i = 0; i < 16; ++i) big.push_back ({ 0.05, 36 + i * 3, 4.0 });
    render ("stress16", p, big, 5.0, &sd);
    // high resonance + drive on all filter types
    for (int ft = 0; ft < 4; ++ft)
    {
        p = defaults(); p[P_FLT_TYPE] = (float) ft; p[P_RESO] = 1.0f; p[P_FLT_DRIVE] = 1.0f; p[P_FLT_ENV] = 1.0f; p[P_FATT] = 0.0f; p[P_FDEC] = 1.5f; p[P_FSUS] = 0.0f;
        render ("filter" + std::to_string (ft), p, { { 0.1, 36, 2.0 }, { 0.1, 48, 2.0 } }, 3.0, &sd);
    }
    return 0;
}
