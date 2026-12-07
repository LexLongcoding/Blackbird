// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Wavetables.h"
#include "DspUtil.h"
#include <complex>
#include <vector>
#include <cmath>

namespace bb
{
using cd = std::complex<double>;

static void fft (std::vector<cd>& a, bool inverse)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        double ang = 2.0 * 3.14159265358979323846 / (double) len * (inverse ? 1.0 : -1.0);
        cd wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            cd w (1.0);
            for (size_t j = 0; j < len / 2; ++j)
            {
                cd u = a[i + j], v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wl;
            }
        }
    }
    if (inverse) for (auto& x : a) x /= (double) n;
}

static constexpr int kH = 512; // harmonics kept

// Fill spec[1..512] (complex harmonic coefficients, sine-phase = imag) for bank b at morph pos.
static void spectrumFromTime (const std::vector<double>& wave, std::vector<cd>& spec)
{
    std::vector<cd> a (wave.size());
    for (size_t i = 0; i < wave.size(); ++i) a[i] = wave[i];
    fft (a, false);
    for (int h = 1; h <= kH; ++h) spec[(size_t) h] = a[(size_t) h];
}

static void sineSeries (const std::vector<double>& amp, std::vector<cd>& spec)
{
    // waveform = sum amp[h] * sin(2 pi h t); FFT of sin gives -i*N/2 at bin h
    for (int h = 1; h <= kH; ++h) spec[(size_t) h] = cd (0.0, -amp[(size_t) h] * 2048.0);
}

static void vowelFormants (double pos, double F[4], double BW[4], double G[4])
{
    static const double tf[5][4] = { { 800, 1150, 2800, 3500 }, { 400, 1600, 2700, 3300 }, { 350, 1700, 2700, 3700 },
                                     { 450, 800, 2830, 3500 }, { 325, 700, 2530, 3500 } };
    static const double tb[5][4] = { { 80, 90, 120, 130 }, { 60, 80, 120, 150 }, { 50, 100, 120, 150 },
                                     { 70, 80, 100, 130 }, { 50, 60, 170, 180 } };
    static const double tg[5][4] = { { 0, -4, -20, -36 }, { 0, -24, -30, -35 }, { 0, -20, -30, -36 },
                                     { 0, -9, -16, -28 }, { 0, -12, -30, -40 } };
    double x = pos * 4.0; int i = (int) std::floor (x); if (i > 3) i = 3; if (i < 0) i = 0; double f = x - i;
    for (int k = 0; k < 4; ++k)
    {
        F[k] = tf[i][k] + (tf[i + 1][k] - tf[i][k]) * f;
        BW[k] = tb[i][k] + (tb[i + 1][k] - tb[i][k]) * f;
        G[k] = std::pow (10.0, (tg[i][k] + (tg[i + 1][k] - tg[i][k]) * f) / 20.0);
    }
}

static void generate (int bank, double pos, std::vector<cd>& spec)
{
    const int NT = 4096;
    std::vector<double> amp ((size_t) kH + 1, 0.0);
    std::vector<double> w ((size_t) NT, 0.0);
    auto saw = [] (double t) { return 2.0 * (t - std::floor (t)) - 1.0; };
    switch (bank)
    {
        case 0: // Analog Morph: sine > tri > saw > square > narrow pulse
        {
            double s = pos * 4.0; int i = (int) std::floor (s); if (i > 3) i = 3; double f = s - i;
            auto shape = [&] (int k, double t) -> double {
                switch (k)
                {
                    case 0: return std::sin (2 * 3.14159265358979 * t);
                    case 1: return t < 0.5 ? 4 * t - 1 : 3 - 4 * t;
                    case 2: return saw (t + 0.5);
                    case 3: return t < 0.5 ? 1.0 : -1.0;
                    default: return t < 0.12 ? 1.0 : -0.3;
                }
            };
            for (int n = 0; n < NT; ++n) { double t = (double) n / NT; w[(size_t) n] = shape (i, t) * (1 - f) + shape (i + 1, t) * f; }
            spectrumFromTime (w, spec);
            return;
        }
        case 1: // Reso Sweep: resonant lowpass sweeping through a saw
        {
            double hc = 1.5 * std::pow (2.0, pos * 5.5);
            for (int h = 1; h <= kH; ++h)
            {
                double lp = 1.0 / (1.0 + std::pow (h / hc, 4.0));
                double pk = 1.0 + 5.0 * std::exp (-std::pow ((h - hc) / (0.18 * hc + 0.8), 2.0));
                amp[(size_t) h] = ((h & 1) ? 1.0 : -1.0) / h * lp * pk;
            }
            sineSeries (amp, spec);
            return;
        }
        case 2: // Drawbars
        {
            static const int bars[] = { 1, 2, 3, 4, 6, 8, 10, 12, 16 };
            static const double taper[] = { 1.0, 0.8, 0.6, 0.7, 0.5, 0.5, 0.35, 0.3, 0.3 };
            for (int k = 0; k < 9; ++k)
            {
                double lvl = clampf ((float) (pos * 9.0 - k + 1.0), 0.0f, 1.0f);
                if (k == 0) lvl = 1.0;
                amp[(size_t) bars[k]] += lvl * taper[k];
            }
            sineSeries (amp, spec);
            return;
        }
        case 3: // Vox formant spectra (A>E>I>O>U at 110 Hz)
        {
            double F[4], BW[4], G[4];
            vowelFormants (pos, F, BW, G);
            const double f0 = 110.0;
            for (int h = 1; h <= kH; ++h)
            {
                double fr = h * f0;
                double env = 0.0;
                for (int k = 0; k < 4; ++k) env += G[k] / (1.0 + std::pow ((fr - F[k]) / (BW[k] * 1.5), 2.0));
                amp[(size_t) h] = env / std::sqrt ((double) h) * (fr < 6000 ? 1.0 : 0.0);
            }
            sineSeries (amp, spec);
            return;
        }
        case 4: // Digital Bell: shifting sparse digital spectra
        {
            for (int h = 1; h <= kH; ++h)
            {
                double c = 0.5 + 0.5 * std::cos (h * (0.6 + pos * 2.9) + h * h * 0.031);
                amp[(size_t) h] = std::exp (-(h - 1) / (3.0 + pos * 45.0)) * c * c * c;
            }
            amp[1] = std::max (amp[1], 0.6);
            sineSeries (amp, spec);
            return;
        }
        case 5: // PWM
        {
            double pw = 0.5 - pos * 0.47;
            for (int n = 0; n < NT; ++n) { double t = (double) n / NT; w[(size_t) n] = t < pw ? 1.0 : -1.0; }
            spectrumFromTime (w, spec);
            return;
        }
        case 6: // Glass: band of upper partials moving up
        {
            double hc = 3.0 + pos * 36.0;
            for (int h = 1; h <= kH; ++h)
            {
                double band = std::exp (-std::pow ((h - hc) / (2.0 + hc * 0.25), 2.0));
                double oddEven = (h & 1) ? 1.0 : (0.3 + 0.7 * pos);
                amp[(size_t) h] = band * oddEven / std::sqrt ((double) h);
            }
            amp[1] += 0.5;
            sineSeries (amp, spec);
            return;
        }
        default: // 7 Sync Sweep
        {
            double ratio = 1.0 + pos * 7.0;
            for (int n = 0; n < NT; ++n)
            {
                double t = (double) n / NT;
                w[(size_t) n] = saw (t * ratio) * (1.0 - 0.3 * t);
            }
            spectrumFromTime (w, spec);
            return;
        }
    }
}

const Wavetables& Wavetables::get()
{
    static Wavetables w;
    return w;
}

Wavetables::Wavetables()
{
    using WB = WavetableBank;
    banks.resize (WB::kNumBanks);
    std::vector<cd> spec ((size_t) kH + 1);
    std::vector<cd> buf ((size_t) WB::kSize);
    for (int b = 0; b < WB::kNumBanks; ++b)
    {
        auto& bank = banks[(size_t) b];
        bank.data.assign ((size_t) WB::kMips * WB::kFrames * (WB::kSize + 1), 0.0f);
        for (int f = 0; f < WB::kFrames; ++f)
        {
            double pos = (double) f / (WB::kFrames - 1);
            for (auto& c : spec) c = 0.0;
            generate (b, pos, spec);
            double norm = 1.0;
            for (int m = 0; m < WB::kMips; ++m)
            {
                int limit = kH >> m;
                for (auto& c : buf) c = 0.0;
                for (int h = 1; h <= limit; ++h)
                {
                    buf[(size_t) h] = spec[(size_t) h];
                    buf[(size_t) (WB::kSize - h)] = std::conj (spec[(size_t) h]);
                }
                fft (buf, true);
                if (m == 0)
                {
                    double peak = 1e-9;
                    for (auto& c : buf) peak = std::max (peak, std::abs (c.real()));
                    norm = 0.95 / peak;
                }
                float* dst = bank.data.data() + ((size_t) m * WB::kFrames + f) * (WB::kSize + 1);
                for (int i = 0; i < WB::kSize; ++i) dst[i] = (float) (buf[(size_t) i].real() * norm);
                dst[WB::kSize] = dst[0];
            }
        }
    }
}
} // namespace bb
