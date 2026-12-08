// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Synth.h"

namespace bb
{
// ============================== Voice ==============================
void Voice::prepare (float sampleRate, int index)
{
    sr = sampleRate;
    for (int e = 0; e < kNumElements; ++e) el[e].prepare (sr, (uint32_t) (index * 7919 + e * 104729 + 1));
    amp.setSampleRate (sr);
    fenv.setSampleRate (sr);
    kill();
}

void Voice::kill()
{
    amp.kill(); fenv.kill();
    for (auto& e : el) e.env.kill();
    gate = false; note = -1; sustained = false;
    fL.reset(); fR.reset();
}

void Voice::noteOn (int n, float vel, bool fresh, float glideFrom, const float* p)
{
    note = n;
    velocity = vel;
    targetNote = (float) n;
    curNote = (p[P_GLIDE] > 0.001f && glideFrom >= 0.0f) ? glideFrom : (float) n;
    gate = true;
    sustained = false;
    if (fresh)
    {
        for (int e = 0; e < kNumElements; ++e) el[e].start ((int) p[ep (e, E_ENGINE)]);
        fL.reset(); fR.reset();
        firstChunk = true;
    }
    for (auto& e : el) e.env.noteOn (fresh);
    amp.noteOn (fresh);
    fenv.noteOn (fresh);
    venv.trigger();
}

void Voice::legatoTo (int n, float vel)
{
    (void) vel; note = n; targetNote = (float) n; gate = true;
}

void Voice::noteOff()
{
    gate = false;
    amp.noteOff(); fenv.noteOff();
    for (auto& e : el) e.env.noteOff();
}

void Voice::render (float* L, float* R, int n, const float* p, const ModFrame& m, float bend,
                    const SampleData* const* samples)
{
    // envelopes params
    amp.set (p[P_AATT], p[P_ADEC], p[P_ASUS], p[P_AREL]);
    fenv.set (p[P_FATT], p[P_FDEC], p[P_FSUS], p[P_FREL]);
    for (int e = 0; e < kNumElements; ++e)
        el[e].env.set (p[ep (e, E_ATT)], p[ep (e, E_DEC)], p[ep (e, E_SUS)], p[ep (e, E_REL)]);

    // glide
    const float glide = p[P_GLIDE];
    if (glide > 0.001f) curNote += (targetNote - curNote) * (1.0f - std::exp (-3.0f * (float) n / (glide * sr)));
    else curNote = targetNote;
    const float pitch = curNote + bend + m.pitchSemis;

    // vector position: joystick + vector envelope + modulation
    float vx = p[P_VEC_X] + m.vecX, vy = p[P_VEC_Y] + m.vecY;
    if (p[P_VENV_ON] > 0.5f)
    {
        float ex, ey;
        venv.advance ((float) n / sr, &p[P_VENV_X0], &p[P_VENV_Y0], &p[P_VENV_T1], (int) p[P_VENV_LOOP], ex, ey);
        vx += ex; vy += ey;
    }
    vx = clampf (vx, -1.0f, 1.0f); vy = clampf (vy, -1.0f, 1.0f);
    vecDispX = vx; vecDispY = vy;
    // Diamond: A=left, B=top, C=right, D=bottom. Rotate into unit square and use equal-power bilinear weights.
    float a = clampf ((vx + vy + 1.0f) * 0.5f, 0.0f, 1.0f);
    float b = clampf ((vx - vy + 1.0f) * 0.5f, 0.0f, 1.0f);
    float w[kNumElements] = { std::sqrt ((1 - a) * (1 - b)), std::sqrt (a * (1 - b)), std::sqrt (a * b), std::sqrt ((1 - a) * b) };
    if (firstChunk) { for (int e = 0; e < kNumElements; ++e) prevW[e] = w[e]; firstChunk = false; }

    // filter
    const float fenvStart = fenv.getValue();
    float oct = std::log2 (std::max (20.0f, p[P_CUTOFF]))
                + p[P_FLT_ENV] * fenvStart * 7.0f
                + p[P_FLT_KEY] * (pitch - 60.0f) / 12.0f
                + p[P_FLT_VEL] * (velocity - 0.6f) * 3.0f
                + m.cutoffOct;
    const int ftype = (int) p[P_FLT_TYPE];
    const float cutoff = std::exp2 (clampf (oct, 4.0f, 14.5f));
    fL.setParams (ftype, cutoff, p[P_RESO], p[P_FLT_DRIVE], sr);
    fR.setParams (ftype, cutoff, p[P_RESO], p[P_FLT_DRIVE], sr);

    float mixL[kChunk] {}, mixR[kChunk] {};
    for (int e = 0; e < kNumElements; ++e)
    {
        const float lvl = p[ep (e, E_LEVEL)];
        const float wMax = std::max (w[e], prevW[e]) * lvl;
        if (wMax < 1e-4f || ! el[e].env.isActive())
        {
            for (int s = 0; s < n; ++s) el[e].env.process();
            continue;
        }
        ElementCtx c;
        c.sr = sr;
        c.engine = (int) p[ep (e, E_ENGINE)];
        c.freq = midiToHz (pitch + p[ep (e, E_COARSE)] + p[ep (e, E_FINE)] * 0.01f);
        c.p[0] = p[ep (e, E_P1)];
        c.p[1] = clampf (p[ep (e, E_P2)] + m.p2, 0.0f, 1.0f);
        c.p[2] = p[ep (e, E_P3)];
        c.p[3] = p[ep (e, E_P4)];
        c.sample = samples ? samples[e] : nullptr;
        el[e].render (tmpL, tmpR, n, c);
        const float pan = clampf (p[ep (e, E_PAN)], -1.0f, 1.0f);
        const float gl = std::sqrt (0.5f * (1.0f - pan)) * 1.41421f, gr = std::sqrt (0.5f * (1.0f + pan)) * 1.41421f;
        const float w0 = prevW[e] * lvl, dw = (w[e] - prevW[e]) * lvl / (float) n;
        for (int s = 0; s < n; ++s)
        {
            float g = el[e].env.process() * (w0 + dw * (float) s);
            mixL[s] += tmpL[s] * g * gl;
            mixR[s] += tmpR[s] * g * gr;
        }
    }
    for (int e = 0; e < kNumElements; ++e) prevW[e] = w[e];

    const float velGain = 1.0f - p[P_VEL_SENS] * (1.0f - velocity);
    const float trem = 1.0f - m.ampDepth * (0.5f + 0.5f * m.ampLfo);
    const float vpan = clampf (m.pan, -1.0f, 1.0f);
    const float pl = std::min (1.0f, 1.0f - vpan), pr = std::min (1.0f, 1.0f + vpan);
    for (int s = 0; s < n; ++s)
    {
        fenv.process();
        float g = amp.process() * velGain * trem;
        L[s] += fL.process (mixL[s]) * g * pl;
        R[s] += fR.process (mixR[s]) * g * pr;
    }
    if (! amp.isActive()) { note = -1; gate = false; }
}

// ============================== Synth ==============================
Synth::Synth() { monoStack.reserve (128); }

void Synth::prepare (double sampleRate, int)
{
    sr = (float) sampleRate;
    for (int i = 0; i < kMaxVoices; ++i) voices[(size_t) i].prepare (sr, i);
    chorus.prepare (sr);
    delay.prepare (sr);
    reverb.prepare (sr);
    (void) Wavetables::get(); // build tables up front
    reset();
}

void Synth::reset()
{
    for (auto& v : voices) v.kill();
    arp.reset();
    monoStack.clear();
    for (int i = 0; i < 128; ++i) keysDown[i] = false;
    sustain = false;
    chorus.reset(); delay.reset(); reverb.reset();
}

void Synth::allNotesOff()
{
    for (auto& v : voices) if (v.isActive()) v.noteOff();
    monoStack.clear();
    arp.reset();
    for (int i = 0; i < 128; ++i) keysDown[i] = false;
}

void Synth::voiceOn (int note, float vel, const float* p)
{
    const bool mono = p[P_MONO] > 0.5f;
    if (mono)
    {
        auto& v = voices[0];
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        monoStack.push_back (note);
        if (v.isActive() && v.isGateOn() && p[P_LEGATO] > 0.5f)
            v.legatoTo (note, vel);
        else
            v.noteOn (note, vel, ! v.isActive(), v.isActive() ? lastNote : (p[P_GLIDE] > 0.001f ? lastNote : -1.0f), p);
        v.age = ++ageCounter;
        lastNote = (float) note;
        return;
    }
    // poly: reuse the voice already playing this note, else a free one, else steal
    Voice* target = nullptr;
    for (auto& v : voices) if (v.isActive() && v.note == note) { target = &v; break; }
    if (! target) for (auto& v : voices) if (! v.isActive()) { target = &v; break; }
    if (! target)
    {
        float best = 2.0f;
        for (auto& v : voices) if (v.isReleasing() && v.level() < best) { best = v.level(); target = &v; }
    }
    if (! target)
    {
        uint64_t oldest = UINT64_MAX;
        for (auto& v : voices) if (v.age < oldest) { oldest = v.age; target = &v; }
    }
    const bool fresh = ! target->isActive();
    target->noteOn (note, vel, fresh, p[P_GLIDE] > 0.001f ? lastNote : -1.0f, p);
    target->age = ++ageCounter;
    lastNote = (float) note;
}

void Synth::voiceOff (int note, const float* p)
{
    const bool mono = p[P_MONO] > 0.5f;
    if (mono)
    {
        auto& v = voices[0];
        bool wasTop = ! monoStack.empty() && monoStack.back() == note;
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        if (! wasTop) return;
        if (! monoStack.empty())
        {
            int prev = monoStack.back();
            if (p[P_LEGATO] > 0.5f) v.legatoTo (prev, keyVel[prev]);
            else v.noteOn (prev, keyVel[prev], false, lastNote, p);
            lastNote = (float) prev;
        }
        else if (sustain) v.sustained = true;
        else v.noteOff();
        return;
    }
    for (auto& v : voices)
        if (v.isActive() && v.note == note && v.isGateOn())
        {
            if (sustain) v.sustained = true;
            else v.noteOff();
        }
}

void Synth::keyOn (int note, float vel, const float* p)
{
    keysDown[note] = true; keyVel[note] = vel;
    if (p[P_ARP_ON] > 0.5f) arp.keyDown (note, vel, p[P_ARP_HOLD] > 0.5f);
    else voiceOn (note, vel, p);
}

void Synth::keyOff (int note, const float* p)
{
    keysDown[note] = false;
    if (p[P_ARP_ON] > 0.5f) arp.keyUp (note, p[P_ARP_HOLD] > 0.5f);
    else voiceOff (note, p);
}

void Synth::handleMidi (const MidiEvent& e, const float* p)
{
    const int type = e.status & 0xF0;
    if (type == 0x90 && e.d2 > 0) keyOn (e.d1 & 127, (float) e.d2 / 127.0f, p);
    else if (type == 0x80 || (type == 0x90 && e.d2 == 0)) keyOff (e.d1 & 127, p);
    else if (type == 0xB0)
    {
        if (e.d1 == 1) modWheel = (float) e.d2 / 127.0f;
        else if (e.d1 == 64)
        {
            bool on = e.d2 >= 64;
            if (sustain && ! on)
                for (auto& v : voices) if (v.sustained) { v.sustained = false; v.noteOff(); }
            sustain = on;
        }
        else if (e.d1 == 123 || e.d1 == 120) allNotesOff();
    }
    else if (type == 0xE0)
    {
        int v = ((int) e.d2 << 7) | e.d1;
        bendNorm = ((float) v - 8192.0f) / 8192.0f;
    }
}

// lockedPhase >= 0: a tempo-synced LFO following the host's song position, so it lands on the beat
float Synth::lfoValue (int i, int shape, float rate, int n, double lockedPhase)
{
    bool wrapped = false;
    if (lockedPhase >= 0.0)
    {
        const float next = (float) lockedPhase;
        wrapped = next < lfoPh[i];
        lfoPh[i] = next;
    }
    else
    {
        lfoPh[i] += rate * (float) n / sr;
        if (lfoPh[i] >= 1.0f) { lfoPh[i] -= std::floor (lfoPh[i]); wrapped = true; }
    }
    float ph = lfoPh[i];
    switch (shape)
    {
        case 0: return fastSin (ph);
        case 1: return 1.0f - 4.0f * std::abs (ph - 0.5f);
        case 2: return 1.0f - 2.0f * ph;
        case 3: return ph < 0.5f ? 1.0f : -1.0f;
        case 4: if (wrapped) lfoSH[i] = rng.bipolar(); return lfoSH[i];
        default: // Drift: smoothed random walk, great for slow pad movement
            if (wrapped) lfoDriftT[i] = rng.bipolar();
            lfoDrift[i] += (lfoDriftT[i] - lfoDrift[i]) * std::min (1.0f, rate * (float) n / sr * 3.0f);
            return lfoDrift[i];
    }
}

void Synth::process (float* L, float* R, int n, const float* p, const SampleData* const* samples,
                     const MidiEvent* events, int numEvents, const HostInfo& host)
{
    for (int i = 0; i < n; ++i) L[i] = R[i] = 0.0f;

    // mode switches
    const bool arpOn = p[P_ARP_ON] > 0.5f;
    const bool mono = p[P_MONO] > 0.5f;
    const bool hold = p[P_ARP_HOLD] > 0.5f;
    if (mono != prevMono)
    {
        for (auto& v : voices) if (v.isActive()) v.noteOff();
        monoStack.clear();
        prevMono = mono;
    }
    if (arpOn != prevArpOn)
    {
        if (arpOn)
        {
            for (auto& v : voices) if (v.isGateOn()) v.noteOff();
            monoStack.clear();
            std::vector<Arpeggiator::Note> held;
            for (int k = 0; k < 128; ++k) if (keysDown[k]) held.push_back ({ k, keyVel[k] });
            arp.reset();
            arp.setHeld (held);
        }
        else
        {
            if (arp.currentNote() >= 0) voiceOff (arp.currentNote(), p);
            arp.reset();
            for (int k = 0; k < 128; ++k) if (keysDown[k]) voiceOn (k, keyVel[k], p);
        }
        prevArpOn = arpOn;
    }
    if (prevHold && ! hold && arpOn) arp.holdReleased (keysDown);
    prevHold = hold;

    bendSemis = bendNorm * p[P_PB_RANGE];
    const double bpm = host.bpm > 0.0 ? host.bpm : (double) p[P_ARP_BPM];
    const bool hostSync = host.playing && host.hasPpq && host.bpm > 0.0;
    dispBpm.store ((float) bpm);
    dispHostTempo.store (host.bpm > 0.0);
    double ppq = host.ppq;

    int ev = 0;
    for (int start = 0; start < n; start += Voice::kChunk)
    {
        const int len = std::min (Voice::kChunk, n - start);
        while (ev < numEvents && events[ev].pos < start + len) handleMidi (events[ev++], p);

        if (arpOn)
        {
            arp.tick (len, sr, bpm, hostSync, ppq, p, [&] (int note, float vel, bool on) {
                if (on) voiceOn (note, vel, p); else voiceOff (note, p);
            });
        }
        ppq += (double) len / sr * bpm / 60.0;

        // modulation frame
        ModFrame m;
        // LFO rate: free in Hz, or synced to a note value at the DAW tempo (Arp Tempo in standalone).
        // While the host plays, a synced LFO follows the song position so it stays locked to the bar.
        auto lfo = [&] (int i, int shapeP, int rateP, int syncP, int divP) {
            if (p[syncP] < 0.5f) return lfoValue (i, (int) p[shapeP], p[rateP], len, -1.0);
            const double beats = lfoDivBeats ((int) p[divP]);
            const double phase = hostSync ? ppq / beats - std::floor (ppq / beats) : -1.0;
            return lfoValue (i, (int) p[shapeP], (float) (bpm / 60.0 / beats), len, phase);
        };
        float l1 = lfo (0, P_L1_SHAPE, P_L1_RATE, P_L1_SYNC, P_L1_DIV);
        float l2 = lfo (1, P_L2_SHAPE, P_L2_RATE, P_L2_SYNC, P_L2_DIV);
        const int mwDest = (int) p[P_MW_DEST];
        const float wheel = modWheel * p[P_MW_AMT];
        float a1 = p[P_L1_AMT], a2 = p[P_L2_AMT];
        if (mwDest == MW_LFO1) a1 = std::min (1.0f, a1 + wheel);
        auto route = [&] (int dest, float lfo, float amt) {
            switch (dest)
            {
                case LD_PITCH: m.pitchSemis += lfo * amt * amt * 12.0f; break;
                case LD_CUTOFF: m.cutoffOct += lfo * amt * 4.0f; break;
                case LD_VECX: m.vecX += lfo * amt; break;
                case LD_VECY: m.vecY += lfo * amt; break;
                case LD_P2: m.p2 += lfo * amt * 0.5f; break;
                case LD_AMP: m.ampDepth = std::max (m.ampDepth, amt); m.ampLfo = lfo; break;
                case LD_PAN: m.pan += lfo * amt; break;
                default: break;
            }
        };
        route ((int) p[P_L1_DEST], l1, a1);
        route ((int) p[P_L2_DEST], l2, a2);
        if (mwDest == MW_VECX) m.vecX += wheel * 2.0f;
        else if (mwDest == MW_VECY) m.vecY += wheel * 2.0f;
        else if (mwDest == MW_CUTOFF) m.cutoffOct += wheel * 4.0f;

        for (auto& v : voices)
            if (v.isActive()) v.render (L + start, R + start, len, p, m, bendSemis, samples);
    }

    // voices sum -> headroom
    for (int i = 0; i < n; ++i) { L[i] *= 0.45f; R[i] *= 0.45f; }

    // FX: chorus -> analog delay -> reverb
    chorus.process (L, R, n, p[P_CHO_ON] > 0.5f, p[P_CHO_MIX], p[P_CHO_RATE], p[P_CHO_DEPTH]);
    if (p[P_DLY_ON] > 0.5f)
    {
        static const float beats[] = { 0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 4.0f };
        int ti = std::max (0, std::min (7, (int) p[P_DLY_TIME]));
        float t = p[P_DLY_SYNC] > 0.5f ? beats[ti] * 60.0f / (float) bpm : p[P_DLY_MS] * 0.001f;
        delay.process (L, R, n, (int) p[P_DLY_MODE], t, p[P_DLY_FB], p[P_DLY_TONE], p[P_DLY_DRIVE], p[P_DLY_WOW], p[P_DLY_MIX]);
    }
    if (p[P_REV_ON] > 0.5f)
        reverb.process (L, R, n, p[P_REV_SIZE], p[P_REV_DAMP], p[P_REV_PREDELAY], p[P_REV_MOD], p[P_REV_WIDTH], p[P_REV_MIX]);

    // master + soft safety clip
    const float target = dbToGain (p[P_MASTER]);
    float peak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        masterSmoothed += (target - masterSmoothed) * 0.002f;
        float l = L[i] * masterSmoothed, r = R[i] * masterSmoothed;
        auto soft = [] (float x) {
            float ax = std::abs (x);
            if (ax <= 0.85f) return x;
            float y = 0.85f + 0.15f * fastTanh ((ax - 0.85f) / 0.15f);
            return x < 0 ? -y : y;
        };
        L[i] = soft (l); R[i] = soft (r);
        peak = std::max (peak, std::max (std::abs (L[i]), std::abs (R[i])));
    }

    int count = 0; float vx = 0, vy = 0; uint64_t newest = 0;
    for (auto& v : voices)
        if (v.isActive()) { ++count; if (v.age >= newest) { newest = v.age; vx = v.vecDispX; vy = v.vecDispY; } }
    dispVoices.store (count);
    if (count > 0) { dispVecX.store (vx); dispVecY.store (vy); }
    else { dispVecX.store (p[P_VEC_X]); dispVecY.store (p[P_VEC_Y]); }
    dispArpNote.store (arp.currentNote());
    dispLevel.store (peak);
}
} // namespace bb
