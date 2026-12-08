/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* The parameters, as on the Perkons HD-01's panel: four voices, each with the same layout - the three switches
 * (ALGO 1..3, MODE 1..3, VCF LP/BP/HP), the eight knobs (TUNE, DECAY, PARAM 1, PARAM 2, CUTOFF, DRIVE, FX SEND,
 * LEVEL) and its LFO assignment (one of the eight knobs, depth 0..80 %); the master section (the BBD delay's time and
 * feedback, the LFO - rate, waveform, sync, MOD LVL -, the compressor - threshold, release, amount, gain - and the
 * volume), and the sequencer's tempo and pattern. Values are 0..1 as the host sees them. */
#pragma once
#include <cstdint>

namespace pk
{
constexpr int NVOICE = 4;

/* a voice's parameters, in this order in each voice's block */
enum VKey {
    VK_ALGO, VK_MODE, VK_VCF,
    VK_TUNE, VK_DECAY, VK_P1, VK_P2, VK_CUTOFF, VK_DRIVE, VK_SEND, VK_LEVEL,   /* the eight knobs */
    VK_MODDST, VK_MODAMT,                                                     /* the LFO's assignment */
    NVK
};
constexpr int KNOB0 = VK_TUNE, NKNOB = 8;        /* the knobs: the ones a step can lock and the LFO can move */
enum Vcf { VCF_LP, VCF_BP, VCF_HP };

/* the parameter of voice v */
constexpr int vp(int v, int k) { return v * NVK + k; }

enum Param {
    P_VOICES_END = NVOICE * NVK,
    /* the BBD delay */
    P_DLY_TIME = P_VOICES_END, P_DLY_FB, P_DLY_SYNC,
    /* the LFO */
    P_LFO_RATE, P_LFO_WAVE, P_LFO_SYNC, P_MODLVL,
    /* the compressor */
    P_CO_THRESH, P_CO_RELEASE, P_CO_AMOUNT, P_CO_GAIN,
    P_VOLUME,
    /* the sequencer */
    P_TEMPO, P_PATTERN,
    NPARAM
};

enum Kind : uint8_t { K_PCT, K_CHOICE, K_ONOFF, K_BPM, K_PATTERN, K_DB, K_HZ, K_MS, K_DEST, K_MODPCT, K_TUNE };

struct ParamDef {
    char id[24];          /* the host's id (stable: saved projects) */
    char name[40];        /* the host's name */
    char label[16];       /* the panel's legend */
    float def;            /* 0..1 */
    Kind kind;
    int steps;            /* choices / switches: the number of values; 0 continuous */
    const char *const *choices;
};

/* the table, built once (four voice blocks alike) */
const ParamDef &paramDef(int p);
extern const char *const VOICE_NAME[NVOICE];
extern const int VOICE_GM[NVOICE];     /* the General MIDI drum notes (kick, snare, closed hat, open hat) */
extern const char *const ALGO_NAME[NVOICE][3];       /* what each voice's ALGO switch picks */
extern const char *const MODE_NAME[NVOICE][3][3];    /* and each MODE under it */
extern const char *const P1_NAME[NVOICE][3];         /* what PARAM 1 / PARAM 2 do there */
extern const char *const P2_NAME[NVOICE][3];
extern const char *const KNOB_NAME[NKNOB];
extern const char *const LFO_WAVE_NAME[7];
extern const int VOICE_NOTE[NVOICE];                 /* MIDI notes 36..39 */
constexpr int NBANK = 4, NPATTERN = 64;              /* 64 patterns, as on the hardware */

void paramText(int p, float v, char *out, int n);
inline int stepsOf(int p) { return paramDef(p).steps; }
inline int stepOf(int p, float v)
{
    int s = stepsOf(p);
    int i = (int)(v * (float)(s - 1) + 0.5f);
    return i < 0 ? 0 : (i > s - 1 ? s - 1 : i);
}
inline float valueOf(int p, int step)
{
    int s = stepsOf(p);
    return s > 1 ? (float)step / (float)(s - 1) : 0.0f;
}
/* the tempo: 20 .. 420 BPM, as on the hardware */
inline float bpmOf(float v) { return 20.0f + 400.0f * v; }
inline float bpmToValue(float b) { return (b - 20.0f) / 400.0f; }
} // namespace pk
