// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "Params.h"
#include "DspUtil.h"
#include <vector>
#include <algorithm>

namespace bb
{
class Arpeggiator
{
public:
    struct Note { int note; float vel; };

    Arpeggiator() { held.reserve (128); base.reserve (128); pat.reserve (512); }

    void reset() { held.clear(); physical = 0; stepIdx = -1; dir = 1; counter = 0.0; offCounter = -1.0; current = -1; }

    void keyDown (int note, float vel, bool hold)
    {
        if (hold && physical == 0) held.clear();
        ++physical;
        for (auto& h : held) if (h.note == note) { h.vel = vel; return; }
        if (held.empty()) startPending = true;
        held.push_back ({ note, vel });
    }
    void keyUp (int note, bool hold)
    {
        physical = std::max (0, physical - 1);
        if (! hold) removeNote (note);
    }
    void holdReleased (const bool* keysDown)
    {
        held.erase (std::remove_if (held.begin(), held.end(), [&] (const Note& n) { return ! keysDown[n.note]; }), held.end());
    }
    void setHeld (const std::vector<Note>& notes) { held = notes; physical = (int) notes.size(); startPending = ! held.empty(); }
    bool hasNotes() const { return ! held.empty(); }
    int currentNote() const { return current; }

    // Advance by n samples. emit(note, vel, on)
    template <typename Emit>
    void tick (int n, double sr, double bpm, bool hostSync, double ppqStart, const float* p, Emit&& emit)
    {
        static const double rateBeats[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
        int rateIdx = (int) p[P_ARP_RATE];
        rateIdx = rateIdx < 0 ? 0 : (rateIdx > 5 ? 5 : rateIdx);
        const double beats = rateBeats[rateIdx];
        const double stepSamples = std::max (32.0, 60.0 / std::max (20.0, bpm) * beats * sr);
        const float gate = p[P_ARP_GATE];

        if (offCounter >= 0.0)
        {
            offCounter -= n;
            if (offCounter < 0.0 && current >= 0) { emit (current, 0.0f, false); current = -1; }
        }
        if (held.empty())
        {
            if (current >= 0) { emit (current, 0.0f, false); current = -1; }
            stepIdx = -1; startPending = false;
            return;
        }

        bool trigger = false;
        if (hostSync)
        {
            double ppqEnd = ppqStart + (double) n / sr * bpm / 60.0;
            if (std::floor (ppqEnd / beats) > std::floor (ppqStart / beats)) trigger = true;
            if (startPending && ! trigger) { trigger = true; }
            startPending = false;
        }
        else
        {
            if (startPending) { counter = 0.0; startPending = false; }
            counter -= n;
            if (counter <= 0.0) { trigger = true; counter += stepSamples; if (counter <= 0.0) counter = stepSamples; }
        }
        if (! trigger) return;

        if (current >= 0) { emit (current, 0.0f, false); current = -1; }
        Note nn = nextNote (p);
        current = nn.note;
        emit (nn.note, nn.vel, true);
        offCounter = stepSamples * gate;
    }

private:
    void removeNote (int note)
    {
        held.erase (std::remove_if (held.begin(), held.end(), [&] (const Note& n) { return n.note == note; }), held.end());
    }

    Note nextNote (const float* p)
    {
        int mode = (int) p[P_ARP_MODE];
        int octs = std::max (1, std::min (4, (int) std::lround (p[P_ARP_OCT])));
        base = held;
        if (mode != AM_ORDER) std::sort (base.begin(), base.end(), [] (const Note& a, const Note& b) { return a.note < b.note; });
        pat.clear();
        for (int o = 0; o < octs; ++o)
            for (auto& b : base)
                if (b.note + 12 * o <= 127) pat.push_back ({ b.note + 12 * o, b.vel });
        const int N = (int) pat.size();
        if (N == 0) return { 60, 0.8f };
        switch (mode)
        {
            case AM_DOWN: stepIdx = (stepIdx <= 0 || stepIdx > N - 1) ? N - 1 : stepIdx - 1; break;
            case AM_UPDOWN:
                if (N == 1) { stepIdx = 0; break; }
                if (stepIdx < 0 || stepIdx >= N) { stepIdx = 0; dir = 1; break; }
                stepIdx += dir;
                if (stepIdx >= N) { stepIdx = N - 2; dir = -1; }
                else if (stepIdx < 0) { stepIdx = 1; dir = 1; }
                break;
            case AM_RANDOM: stepIdx = (int) (rng.next01() * N) % N; break;
            default: stepIdx = (stepIdx + 1) % N; if (stepIdx < 0) stepIdx = 0; break;
        }
        return pat[(size_t) stepIdx];
    }

    std::vector<Note> held, base, pat;
    int physical = 0, stepIdx = -1, dir = 1, current = -1;
    double counter = 0.0, offCounter = -1.0;
    bool startPending = false;
    Rng rng { 0xA5A5F00Du };
};
} // namespace bb
