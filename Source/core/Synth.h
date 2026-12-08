// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "Engines.h"
#include "Effects.h"
#include "Arpeggiator.h"
#include <atomic>
#include <array>

namespace bb
{
struct MidiEvent
{
    int pos;
    uint8_t status, d1, d2;
};

struct HostInfo
{
    double bpm = 0.0;     // <= 0 means unknown -> use internal tempo
    bool playing = false;
    double ppq = 0.0;
    bool hasPpq = false;
};

// Per-chunk modulation snapshot shared by all voices
struct ModFrame
{
    float pitchSemis = 0.0f, cutoffOct = 0.0f, vecX = 0.0f, vecY = 0.0f, p2 = 0.0f, ampDepth = 0.0f, ampLfo = 0.0f, pan = 0.0f;
};

class Voice
{
public:
    static constexpr int kChunk = 16;

    void prepare (float sr, int index);
    void noteOn (int note, float vel, bool retrigger, float glideFromNote, const float* p);
    void legatoTo (int note, float vel);
    void noteOff();
    void kill();
    bool isActive() const { return amp.isActive(); }
    bool isGateOn() const { return gate; }
    bool isReleasing() const { return amp.isReleasing(); }
    float level() const { return amp.getValue(); }

    void render (float* L, float* R, int n, const float* p, const ModFrame& m, float bendSemis,
                 const SampleData* const* samples);

    int note = -1;
    uint64_t age = 0;
    bool sustained = false;
    float vecDispX = 0.0f, vecDispY = 0.0f;

private:
    float sr = 48000.0f;
    bool gate = false;
    float velocity = 0.8f;
    float curNote = 60.0f, targetNote = 60.0f;
    Element el[kNumElements];
    ADSR amp, fenv;
    VectorEnvelope venv;
    VoiceFilter fL, fR;
    float prevW[kNumElements] {};
    bool firstChunk = true;
    float tmpL[kChunk], tmpR[kChunk];
};

class Synth
{
public:
    static constexpr int kMaxVoices = 16;

    Synth();
    void prepare (double sampleRate, int maxBlock);
    void reset();

    // p: P_NUM_PARAMS real-valued parameters; samples: one per element (may be null)
    void process (float* L, float* R, int n, const float* p, const SampleData* const* samples,
                  const MidiEvent* events, int numEvents, const HostInfo& host);

    void allNotesOff();

    // UI feedback
    std::atomic<float> dispVecX { 0.0f }, dispVecY { 0.0f };
    std::atomic<int> dispVoices { 0 };
    std::atomic<int> dispArpNote { -1 };
    std::atomic<float> dispLevel { 0.0f };
    std::atomic<float> dispBpm { 120.0f };       // tempo the delay / arp are following
    std::atomic<bool> dispHostTempo { false };   // true = DAW tempo, false = internal Arp Tempo

private:
    void handleMidi (const MidiEvent& e, const float* p);
    void keyOn (int note, float vel, const float* p);
    void keyOff (int note, const float* p);
    void voiceOn (int note, float vel, const float* p);
    void voiceOff (int note, const float* p);
    float lfoValue (int idx, int shape, float rate, int n, double lockedPhase);

    float sr = 48000.0f;
    std::array<Voice, kMaxVoices> voices;
    uint64_t ageCounter = 0;
    float lastNote = 60.0f;
    bool keysDown[128] {};
    float keyVel[128] {};
    std::vector<int> monoStack;
    bool sustain = false;
    float modWheel = 0.0f, bendSemis = 0.0f, bendNorm = 0.0f;
    bool prevArpOn = false, prevMono = false, prevHold = false;
    double ppqAccum = 0.0;
    Arpeggiator arp;
    float lfoPh[2] { 0.0f, 0.0f }, lfoSH[2] { 0.0f, 0.0f }, lfoDrift[2] { 0.0f, 0.0f }, lfoDriftT[2] { 0.0f, 0.0f };
    Rng rng { 0xC0FFEEu };
    Chorus chorus;
    AnalogDelay delay;
    Reverb reverb;
    float masterSmoothed = 0.5f;
};
} // namespace bb
