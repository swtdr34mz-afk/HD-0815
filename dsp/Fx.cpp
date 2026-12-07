/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
#include "Fx.h"

namespace pk
{
void Bbd::prepare(float sampleRate)
{
    sr = sampleRate;
    buf.assign((size_t)(sr * 2.5f) + 4, 0.0f);
    reset();
}

void Bbd::reset()
{
    std::fill(buf.begin(), buf.end(), 0.0f);
    w = 0;
    tSm = tTarget;
    inLp.reset();
    fbLp.reset();
    outLp.reset();
    fbHp.reset();
    sat.reset();
    wow = 0.0f;
}

void Bbd::set(float seconds, float feedback)
{
    tTarget = clampf(seconds, 0.005f, 2.3f);
    fb = clampf(feedback, 0.0f, 1.0f);
}

/* A bucket brigade: the longer the delay, the slower its clock, the darker it is. Time changes glide (and bend the
 * pitch, as turning the knob on the hardware does). Its feedback saturates: at the top it runs away, but stays
 * bounded. */
float Bbd::tick(float in)
{
    tSm += (tTarget - tSm) * 0.00025f;
    const float bw = clampf(9000.0f * std::pow(0.05f / std::max(0.05f, tSm), 0.55f), 1800.0f, 9000.0f);
    inLp.setLp(bw, sr);
    fbLp.setLp(bw * 0.8f, sr);
    outLp.setLp(bw, sr);
    fbHp.setLp(60.0f, sr);
    /* the wow: a slow wander, a little clock noise */
    wow += (rng.bi() * 0.5f - wow) * 0.00015f;
    float dS = (tSm * (1.0f + wow * 0.004f)) * sr;
    float rp = (float)w - dS;
    const int N = (int)buf.size();
    while (rp < 0.0f)
        rp += (float)N;
    int i0 = (int)rp;
    float fr = rp - (float)i0;
    int i1 = (i0 + 1) % N;
    i0 %= N;
    float d = buf[(size_t)i0] + (buf[(size_t)i1] - buf[(size_t)i0]) * fr;
    float fbk = fbLp.lp(d);
    fbk = fbHp.hp(fbk);
    float g = fb * 1.08f;                               /* a little over 1 at the top: it sings */
    float x = inLp.lp(in) + sat.tick(fbk * g * 1.2f) / 1.2f;
    buf[(size_t)w] = x + rng.bi() * 1e-5f;
    w = (w + 1) % N;
    return outLp.lp(d);
}

float Lfo::shape(int wave, float p)
{
    switch (wave) {
    case 0: return std::sin(TAU * p);
    case 1: return 2.0f * p - 1.0f;                                         /* RAMP: up */
    case 2: return 4.0f * std::fabs(p - 0.5f) - 1.0f;                        /* TRI */
    case 3: return p < 0.5f ? 1.0f : -1.0f;                                  /* PULSE */
    case 4: {                                                                /* two decays a cycle */
        float q = p < 0.5f ? p * 2.0f : p * 2.0f - 1.0f;
        return 2.0f * std::exp(-q * 5.0f) - 1.0f;
    }
    case 5: return 1.0f - 2.0f * p;                                         /* SAW: down */
    default: return held;                                                    /* RANDOM: stepped */
    }
}

float Lfo::tickFree(int wave, float hz)
{
    ph += (double)hz / sr;
    if (ph >= 1.0) {
        ph -= std::floor(ph);
        held = rng.bi();
    }
    return shape(wave, (float)ph);
}

float Lfo::atPhase(int wave, double phase)
{
    double p = phase - std::floor(phase);
    if (p < lastPh)
        held = rng.bi();
    lastPh = p;
    ph = p;
    return shape(wave, (float)p);
}

float lfoSyncRatio(float k)
{
    static const float R[7] = {0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f};
    int i = (int)(clampf(k, 0.0f, 1.0f) * 6.0f + 0.5f);
    return R[i];
}

float delaySyncBeats(float k)
{
    /* 1/32, 1/16T, 1/16, 1/8T, 1/16D, 1/8, 1/4T, 1/8D, 1/4, 1/2 */
    static const float B[10] = {0.125f, 1.0f / 6.0f, 0.25f, 1.0f / 3.0f, 0.375f, 0.5f, 2.0f / 3.0f, 0.75f, 1.0f, 2.0f};
    int i = (int)(clampf(k, 0.0f, 1.0f) * 9.0f + 0.5f);
    return B[i];
}

void Compressor::prepare(float sampleRate)
{
    sr = sampleRate;
    att = decayCoef(0.003f, sr);
    reset();
}

void Compressor::reset()
{
    env = -120.0f;
    grDb = 0.0f;
    lastRel = -1.0f;
}

void Compressor::set(float threshold, float release, float amount, float gain)
{
    thr = -36.0f + 36.0f * threshold;                     /* -36 .. 0 dB */
    if (release != lastRel) {
        rel = decayCoef(expMap(release, 0.03f, 1.2f), sr);
        lastRel = release;
    }
    ratio = 1.0f + 15.0f * amount * amount;               /* COMP: how hard (1 .. 16), and how much of it */
    mix = std::min(1.0f, amount * 3.0f);
    makeup = std::pow(10.0f, 24.0f * gain / 20.0f);       /* GAIN: 0 .. +24 dB */
}

float Compressor::tick(float x)
{
    float db = 20.0f * std::log10(std::fabs(x) + 1e-9f);
    env = db + (env - db) * (db > env ? att : rel);
    const float knee = 8.0f;
    float over = env - thr, gr = 0.0f;
    if (over > knee * 0.5f)
        gr = over * (1.0f - 1.0f / ratio);
    else if (over > -knee * 0.5f) {
        float u = over + knee * 0.5f;
        gr = (1.0f - 1.0f / ratio) * u * u / (2.0f * knee);
    }
    grDb = gr * mix;
    mixSm += (mix - mixSm) * 0.002f;
    makeupSm += (makeup - makeupSm) * 0.002f;          /* (glided: no click when GAIN jumps) */
    float g = std::pow(10.0f, -gr / 20.0f);
    float y = x + (x * g - x) * mixSm;
    return y * makeupSm;
}
} // namespace pk
