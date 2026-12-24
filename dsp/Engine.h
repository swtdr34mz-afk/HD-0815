/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* The engine, without JUCE: the four voices, the LFO on top of their knobs, the BBD delay on their sends, the bus
 * compressor, and the sequencer - on the host's clock (its position in quarter notes, its tempo), sample-accurate. At
 * each step a track's locks take hold (or let go); a new pattern starts at the end of the master length; a chain
 * plays its patterns one after the other. */
#pragma once
#include <atomic>
#include <vector>
#include "Voices.h"
#include "Pattern.h"
#include "../common/SwtdLead.h"
#include "Fx.h"

namespace pk
{
struct Live {
    uint32_t mute = 0;          /* voices silenced */
    int chain[16] = {};         /* a chain of patterns (chainLen > 1: played in turn) */
    int chainLen = 0;
    float cutoffShift = 0.0f;   /* MIDI CC 74: moves every voice's CUTOFF around its knob (-0.5..0.5), never sets it */
};

struct Transport {
    bool playing = false;
    double ppq = 0.0;
    double bpm = 125.0;
};

class Engine
{
public:
    Engine();
    void prepare(float sampleRate);
    void reset();
    void setParam(int p, float v) { par[p] = v; }
    float param(int p) const { return par[p]; }

    /* a voice played now (MIDI, a tap key) */
    void play(int v, Hit h);
    /* n samples into L/R (the same: the Perkons is mono) and, if given, each voice's own output */
    /* A HOST LEADS (D4WN's BEAT, SWTD Link): it says with a note when a step of a pattern plays; the ratchets, odds, locks,
       shuffle and groove come from here. beats: the note's place in the song. false: the pattern has no hit there */
    int owed = 0;                         /* samples the last blocks left out (a pattern was being written): their steps come now */
    bool led = false;
    bool hostHit(int voice, int pattern, double beats);
    void process(float *L, float *R, int n, const Transport &t, float *const *voiceOut = nullptr);
    unsigned splitMask = 0;               /* OUTS SPLIT: the voices on their own output, out of the main mix */

    Pattern patterns[NPATTERN];
    std::atomic<int> stepNow[NVOICE];
    std::atomic<float> meter[NVOICE];
    std::atomic<float> lfoNow{0.0f};
    std::atomic<float> reduction{0.0f};
    /* how often each voice was triggered (the panel's trigger LEDs flash on a change; the tests count) */
    std::atomic<uint32_t> trigs[NVOICE];
    int activePattern() const { return active; }
    Live live;
    /* the knob a voice plays with now (its lock or the panel's, the LFO on it): for the panel's rings */
    float knobNow(int voice, int knob) const { return shown[voice][knob]; }
    /* the sequencer's triggers, written down (for the pattern dragged out as MIDI): when (samples since the log was
     * set), which voice, how hard. Null: nothing written. */
    struct Logged {
        long long at;
        int voice;
        float vel;
    };
    std::vector<Logged> *log = nullptr;
    long long logPos = 0;

private:
    float sr = 48000.0f;
    float par[NPARAM] = {};
    Voice voice[NVOICE];
    Lfo lfo;
    Bbd bbd;
    Compressor comp;
    DcBlock dc;
    float gainSm = 0.0f;
    float lvl[NVOICE] = {};
    float shown[NVOICE][NKNOB] = {};
    /* each voice's locks of the step it is on (0: none) */
    uint8_t lockNow[NVOICE][NKNOB] = {};

    struct Ev {
        int at;
        uint8_t voice;
        bool trig;
        float vel;
        const Step *step;     /* the step reached (its locks), or null for a ratchet's repeat */
    };
    static constexpr int MAXEV = 512;
    Ev ev[MAXEV];
    int nev = 0;
    struct Due { const Step *step; float vel; };
    swtd::LeadGrid grid;
    swtd::LeadQueue<Due> due;
    int active = 0, chainPos = 0;
    bool wasPlaying = false;
    double lastSwitch = -1.0, ppqNow = 0.0;
    bool sync = false;
    double spbNow = 0.0;

    void collect(const Pattern &pat, long long sFrom, long long sTo, double ppq0, double spb, bool locksOnly = false);
    void sequence(long long sFrom, long long sTo, double ppq0, double spb);
    void knobs(int v, float lfoV, Knobs &k);
    void switches();
};

int trackIndex(const Track &t, long long j, long long cycle, int track);
/* for a host that shows a pattern as a grid of sixteenths: how many until everything is round, in whole bars (0: longer than
 * 64, or a track that no grid can show - its speed, its direction random), and the step a track is on at one of them (-1:
 * between two steps). j: the track's own count since its last start */
int leadLength(const Pattern &p);
int leadStep(const Pattern &p, int track, int at, long long *j = nullptr);
float grooveVel(int groove, long long j, int track);
} // namespace pk
