/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* The master section: the BBD delay (the voices' FX sends go into it - TIME and FEEDBACK; dark, a little wobbly,
 * self-oscillating at the top as a bucket brigade does), the LFO (seven waveforms, free 0.1..20 Hz or on the clock),
 * and the bus compressor (all four voices summed into it: THRESHOLD, RELEASE, COMP - how hard -, GAIN). */
#pragma once
#include <vector>
#include "Dsp.h"

namespace pk
{
using namespace df;

class Bbd
{
public:
    void prepare(float sampleRate);
    void reset();
    /* the time in seconds, feedback 0..1 */
    void set(float seconds, float feedback);
    float tick(float in);

private:
    float sr = 48000.0f;
    std::vector<float> buf;
    int w = 0;
    float tSm = 0.3f, tTarget = 0.3f, fb = 0.3f, wow = 0.0f;
    OnePole inLp, fbLp, outLp;
    OnePole fbHp;
    AdaaTanh sat;
    Rng rng{0xBBDu};
};

class Lfo
{
public:
    void prepare(float sampleRate) { sr = sampleRate; }
    void reset() { ph = 0, held = 0, lastPh = 0; }
    /* free: hz; synced: the phase from the clock (beats * ratio) */
    float tickFree(int wave, float hz);
    float atPhase(int wave, double phase);

private:
    float sr = 48000.0f;
    double ph = 0, lastPh = 0;
    float held = 0;
    Rng rng{0x1F0u};
    float shape(int wave, float p);
};
/* the sync ratios the RATE knob steps through: /8 /4 /2 1 x2 x4 x8 (cycles per quarter note) */
float lfoSyncRatio(float rateKnob);
/* the delay's synced divisions (in quarter notes) */
float delaySyncBeats(float timeKnob);

class Compressor
{
public:
    void prepare(float sampleRate);
    void reset();
    void set(float threshold, float release, float amount, float gain);
    float tick(float x);
    float reductionDb() const { return grDb; }

private:
    float sr = 48000.0f, env = -120.0f, grDb = 0.0f;
    float thr = -12.0f, ratio = 1.0f, att = 0.0f, rel = 0.0f, makeup = 1.0f, mix = 0.0f, mixSm = 0.0f, makeupSm = 1.0f;
    float lastRel = -1.0f;
};
} // namespace pk
