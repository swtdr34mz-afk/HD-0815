/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* A voice, as on the Perkons: a digital sound engine (three algorithms, three modes each - which ones depends on the
 * voice), then the "analog" multimode filter (LP/BP/HP, a little resonance and saturation, as an analog filter
 * driven hard), then the overdrive (DRIVE is its dry/wet: fully left bypassed, fully right all of it through the
 * drive at its hardest), then LEVEL. DECAY fully right: the voice drones (it sounds without being triggered). The
 * eight knobs come in per sample as they are now (the panel's, a step's lock, the LFO on top). No JUCE. */
#pragma once
#include "Dsp.h"
#include "Params.h"

namespace pk
{
using namespace df;

struct Hit {
    float vel = 1.0f;      /* 0..1: MIDI velocity, the groove */
};

/* the knobs of a voice, 0..1, in VKey order from KNOB0 */
struct Knobs {
    float k[NKNOB];
    float tune() const { return k[0]; }
    float decay() const { return k[1]; }
    float p1() const { return k[2]; }
    float p2() const { return k[3]; }
    float cutoff() const { return k[4]; }
    float drive() const { return k[5]; }
    float send() const { return k[6]; }
    float level() const { return k[7]; }
};

constexpr float DRONE_AT = 0.97f;       /* DECAY above this: the drone */

class Voice
{
public:
    void prepare(int index, float sampleRate, uint32_t seed);
    void reset();
    void setSwitches(int algo, int mode, int vcf);
    void trigger(const Hit &h, const Knobs &kn);
    /* one sample: the voice's output (after LEVEL) and what it sends to the FX */
    void tick(const Knobs &kn, float &out, float &send);
    bool droning() const { return drone; }

private:
    int v = 0, algo = 0, mode = 0, vcf = 0;
    float sr = 48000.0f, isr = 1.0f / 48000.0f;
    bool drone = false;
    float vel = 1.0f;
    Rng rng;

    /* the envelopes: amplitude, pitch, and the short ones (transients, noise, the slap's bursts) */
    Env amp, pitch, noiseEnv, trans;
    float ph = 0, ph2 = 0, ph3 = 0;      /* oscillator phases */
    float mph[6] = {};                   /* the metal's six oscillators */
    HalfDown hd1, hd2;                   /* (they run 4 times oversampled) */
    float transKind = 0;                 /* the transient: 0 none, 1 noise, 2 pulse */
    int slapLeft = 0, slapCtr = 0, slapGap = 0;
    float slapEnvV = 0, slapC = 0;
    /* the resonators and noise colouring */
    Svf res, nf, emph;
    OnePole lp1, hp1;
    /* Karplus-Strong */
    static constexpr int KS = 4096;
    float ks[KS] = {};
    int ksW = 0;
    float ksLp = 0;
    float ksExcite = 0;
    /* the room (four allpasses) */
    static constexpr int AP = 8192;       /* (the longest, 1129 at 48 kHz, up to 348 kHz: 2048 was too short from 96 kHz on) */
    float ap[4][AP] = {};
    int apW[4] = {};
    /* the sample hats' playhead */
    double sPos = 0;
    float crushHold = 0, crushCtr = 0;
    /* the filter and the drive */
    Svf vcfL;
    AdaaTanh drv, pre;
    DcBlock dc;
    float cutSm = -1.0f, drvSm = -1.0f, lvSm = -1.0f;   /* (DIRT and LEVEL glided: no click when they jump) */

    float freqOf(float tune) const;
    float decayOf(float decay) const;
    float engine(const Knobs &kn);
    float foldDrum(const Knobs &kn, float f);
    float wavetableDrum(const Knobs &kn, float f);
    float resonantBd(const Knobs &kn, float f);
    float complexDrum(const Knobs &kn, float f);
    float resonantSnare(const Knobs &kn, float f);
    float slap(const Knobs &kn, float f);
    float stringTom(const Knobs &kn, float f);
    float noiseHat(const Knobs &kn);
    float metal(const Knobs &kn);
    float sampleHats(const Knobs &kn);
    float transient();
};

/* the wavetables and the hat "samples": made once (no recordings of anyone's machine) */
void prepareTables();
} // namespace pk
