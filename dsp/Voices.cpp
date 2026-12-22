/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
#include "Voices.h"
#include <cstring>
#include <vector>

namespace pk
{
namespace
{
/* ---- the wavetables: 3 tables of 8 frames, each in 3 versions (64 / 16 / 4 harmonics: no aliasing up high) ---- */
constexpr int WT_N = 2048, WT_FR = 8, WT_MIP = 3;
float g_wt[3][WT_FR][WT_MIP][WT_N];
/* the hat "samples": three sets, one second each at 48 kHz, synthesized here */
constexpr int SMP_N = 48000;
constexpr float SMP_SR = 48000.0f;
float g_smp[3][SMP_N];
bool g_ready = false;

inline float hashf(uint32_t a, uint32_t b)
{
    uint32_t x = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u;
    x ^= x >> 15;
    x *= 0x2C1B3C6Du;
    x ^= x >> 12;
    x *= 0x297A2D39u;
    x ^= x >> 15;
    return (float)(x >> 8) * (1.0f / 16777216.0f);
}

void makeFrame(int t, int fr, int mip, float *out)
{
    static const int HMAX[WT_MIP] = {64, 16, 4};
    const int H = HMAX[mip];
    std::vector<double> y((size_t)WT_N, 0.0);
    for (int h = 1; h <= H; ++h) {
        double a = 0.0, phase = 0.0;
        const double x = (double)fr / (WT_FR - 1);
        if (t == 0) {
            /* TABLE 1: a sine that grows its harmonics, toward a hollow square at the end */
            double w = std::min(1.0, std::max(0.0, x * 9.0 - (h - 1) * 0.6));
            double sq = (h & 1) ? 1.0 : 0.25 + 0.75 * (1.0 - x);
            a = h == 1 ? 1.0 : w * sq / h;
        } else if (t == 1) {
            /* TABLE 2: a formant moving up through the harmonics (a throat, opening) */
            double c = 1.5 + x * 14.0, wd = 1.2 + x * 1.5;
            a = 0.6 / h + std::exp(-(h - c) * (h - c) / (2.0 * wd * wd));
            if (h == 1)
                a += 0.8;
        } else {
            /* TABLE 3: digital - spiky spectra, different in each frame */
            a = (h == 1 ? 1.0 : 0.0) + hashf((uint32_t)(fr * 131 + 7), (uint32_t)h) * (0.25 + x) / std::sqrt((double)h);
            phase = hashf((uint32_t)(fr * 17 + 3), (uint32_t)(h * 5)) * 6.2831853;
        }
        if (a == 0.0)
            continue;
        for (int i = 0; i < WT_N; ++i)
            y[(size_t)i] += a * std::sin(6.283185307 * h * i / WT_N + phase);
    }
    double pk = 1e-9;
    for (double s : y)
        pk = std::max(pk, std::fabs(s));
    for (int i = 0; i < WT_N; ++i)
        out[i] = (float)(y[(size_t)i] / pk);
}

void makeSamples()
{
    for (int s = 0; s < 3; ++s) {
        Rng r(0xA11CEu + (uint32_t)s * 77u);
        float *o = g_smp[s];
        /* the metal: six squares (fixed, inharmonic), a noise floor; each set its own colour and length */
        static const float F[3][6] = {{317.f, 427.f, 553.f, 709.f, 863.f, 1093.f},
                                      {241.f, 389.f, 467.f, 613.f, 797.f, 1201.f},
                                      {587.f, 845.f, 1013.f, 1297.f, 1511.f, 1873.f}};
        static const float TAU_[3] = {0.18f, 0.55f, 0.30f};
        double ph[6] = {};
        Svf bp, hp;
        bp.set(s == 1 ? 6500.0f : 9000.0f, 0.9f, SMP_SR);
        hp.set(s == 2 ? 5000.0f : 7000.0f, 0.7f, SMP_SR);
        float hold = 0.0f;
        for (int i = 0; i < SMP_N; ++i) {
            float m = 0.0f;
            for (int k = 0; k < 6; ++k) {
                ph[k] += F[s][k] / SMP_SR;
                if (ph[k] >= 1.0)
                    ph[k] -= 1.0;
                m += ph[k] < 0.5 ? 1.0f : -1.0f;
            }
            float x = m * (s == 1 ? 0.12f : 0.18f) + r.bi() * (s == 1 ? 0.6f : 0.35f);
            bp.tick(x);
            hp.tick(bp.bp * 1.5f + x * 0.4f);
            float y = hp.hp;
            if (s == 2) {
                /* SET 3: lo-fi - 12 kHz and 5 bits */
                if (i % 4 == 0)
                    hold = std::round(y * 16.0f) / 16.0f;
                y = hold;
            }
            float t = (float)i / SMP_SR;
            float env = std::exp(-t / TAU_[s]) * std::min(1.0f, t * 3000.0f);
            o[i] = y * env;
        }
        float pk = 1e-9f;
        for (int i = 0; i < SMP_N; ++i)
            pk = std::max(pk, std::fabs(o[i]));
        for (int i = 0; i < SMP_N; ++i)
            o[i] *= 0.95f / pk;
    }
}

inline float wtRead(int t, float pos, float phase, int mip)
{
    float fp = clampf(pos, 0.0f, 1.0f) * (WT_FR - 1);
    int f0 = (int)fp;
    int f1 = std::min(f0 + 1, WT_FR - 1);
    float ff = fp - (float)f0;
    float x = phase * WT_N;
    int i0 = (int)x & (WT_N - 1);
    int i1 = (i0 + 1) & (WT_N - 1);
    float fx = x - std::floor(x);
    const float *a = g_wt[t][f0][mip], *b = g_wt[t][f1][mip];
    float sa = a[i0] + (a[i1] - a[i0]) * fx;
    float sb = b[i0] + (b[i1] - b[i0]) * fx;
    return sa + (sb - sa) * ff;
}

/* the wavefolder: sine folding (smooth, rich, the Buchla way) */
inline float fold(float x, float amount) { return std::sin(x * (1.0f + 7.0f * amount * std::sqrt(amount)) * (PI * 0.5f)); }

inline float wrap(float p) { return p - std::floor(p); }
/* a square with band-limited edges (naive ones fold their overtones back down, off the pitch) */
inline float square(float p, float dt)
{
    dt = clampf(dt, 1e-6f, 0.45f);
    return (p < 0.5f ? 1.0f : -1.0f) + BlepSquare::blep(p, dt) - BlepSquare::blep(wrap(p + 0.5f), dt);
}
inline float triOf(float p) { return 4.0f * std::fabs(p - 0.5f) - 1.0f; }
} // namespace

void prepareTables()
{
    if (g_ready)
        return;
    for (int t = 0; t < 3; ++t)
        for (int f = 0; f < WT_FR; ++f)
            for (int m = 0; m < WT_MIP; ++m)
                makeFrame(t, f, m, g_wt[t][f][m]);
    makeSamples();
    g_ready = true;
}

void Voice::prepare(int index, float sampleRate, uint32_t seed)
{
    v = index;
    sr = sampleRate;
    isr = 1.0f / sr;
    rng = Rng(seed);
    prepareTables();
    reset();
}

void Voice::reset()
{
    amp = Env();
    pitch = Env();
    noiseEnv = Env();
    trans = Env();
    ph = ph2 = ph3 = 0;
    for (auto &m : mph)
        m = 0;
    hd1.reset();
    hd2.reset();
    slapLeft = slapCtr = 0;
    slapEnvV = 0;
    res.reset();
    nf.reset();
    emph.reset();
    lp1.reset();
    hp1.reset();
    std::memset(ks, 0, sizeof ks);
    std::memset(ap, 0, sizeof ap);
    ksW = 0;
    ksLp = 0;
    ksExcite = 0;
    sPos = 1e9;
    vcfL.reset();
    drv.reset();
    pre.reset();
    dc.set(sr);
    dc.reset();
    cutSm = -1.0f; drvSm = -1.0f; lvSm = -1.0f;
}

void Voice::setSwitches(int a, int m, int f)
{
    algo = a, mode = m, vcf = f;
}

float Voice::freqOf(float tune) const
{
    static const float LO[NVOICE] = {20.0f, 30.0f, 60.0f, 0.4f}, HI[NVOICE] = {220.0f, 900.0f, 1400.0f, 2.5f};
    return expMap(tune, LO[v], HI[v]);
}

float Voice::decayOf(float d) const
{
    static const float LO[NVOICE] = {0.03f, 0.02f, 0.02f, 0.006f}, HI[NVOICE] = {3.0f, 2.5f, 2.0f, 1.4f};
    return expMap(d / DRONE_AT, LO[v], HI[v]);
}

void Voice::trigger(const Hit &h, const Knobs &kn)
{
    vel = clampf(h.vel, 0.0f, 1.0f);
    amp.trigger(decayOf(kn.decay()), sr, 1.0f, v == 3 && algo == 0 ? 0.0003f + kn.p1() * kn.p1() * 0.05f : 0.0004f);
    pitch.trigger(v == 0 ? 0.035f : (v == 1 ? 0.022f : 0.012f), sr, 1.0f, 0.00005f);
    trans.trigger(0.004f, sr, 1.0f, 0.00002f);
    transKind = (float)((algo == 0 && v < 2) ? mode : 0);
    noiseEnv.trigger(expMap(kn.p1(), 0.01f, 0.6f), sr, 1.0f, 0.0001f);
    /* the oscillators start at their zero crossing: the attack is the same every time (as the hardware's) */
    if (!drone)
        ph = ph2 = ph3 = 0.0f;
    if (v == 2 && algo == 1) {
        slapLeft = mode + 2;      /* x2 / x3 / x4 */
        slapCtr = 0;
        slapGap = (int)(expMap(kn.p1(), 0.004f, 0.035f) * sr);
    }
    if (v == 2 && algo == 2 && mode > 0)
        ksExcite = 1.0f;          /* the pluck: a burst of noise into the string */
    if (v == 3 && algo == 2)
        sPos = (double)(kn.p1() * kn.p1() * 0.6f) * SMP_N;
}

/* the transient of the fold drums: a burst of noise, or one pulse */
float Voice::transient()
{
    if (transKind < 0.5f)
        return 0.0f;
    float e = trans.tick();
    if (transKind < 1.5f)
        return rng.bi() * e * 0.9f;
    return (e > 0.4f ? 1.0f : -0.6f) * e;
}

float Voice::foldDrum(const Knobs &kn, float f)
{
    float pe = pitch.tick();
    float fr = f * (1.0f + 10.0f * kn.p1() * kn.p1() * pe);
    ph = wrap(ph + fr * isr);
    float s = std::sin(TAU * ph);
    /* the folding follows the envelope a little: bright at the hit, rounder as it dies */
    float a = drone ? 1.0f : 0.55f + 0.45f * amp.v;
    return fold(s * a, kn.p2()) + transient() * 0.5f;
}

float Voice::wavetableDrum(const Knobs &kn, float f)
{
    float pe = pitch.tick();
    float fr = f * (1.0f + 10.0f * kn.p1() * kn.p1() * pe);
    ph = wrap(ph + fr * isr);
    int mip = fr < sr / 128.0f ? 0 : (fr < sr / 32.0f ? 1 : 2);
    /* SURF: the frame, and the hit sweeps it a little further */
    float pos = kn.p2() + 0.25f * pe * (1.0f - kn.p2());
    return wtRead(mode, pos, ph, mip);
}

float Voice::resonantBd(const Knobs &kn, float f)
{
    float pe = pitch.tick();
    float fr = f * (1.0f + 6.0f * kn.p1() * kn.p1() * pe);
    float fm = 0.0f;
    if (mode == 1) {
        /* FM: a sine at 1.5 times, its index dying with the hit */
        ph2 = wrap(ph2 + fr * 1.5f * isr);
        fm = std::sin(TAU * ph2) * (0.15f + 1.2f * pe) * 0.4f;
    }
    ph = wrap(ph + fr * isr);
    float body = std::sin(TAU * ph + fm * TAU * 0.25f);
    /* the strike: a click into a resonator tuned to the drum - TONE how much of it */
    float ex = trans.tick() * (kn.p2() * 2.0f);
    if (mode == 2)
        ex += rng.bi() * 0.25f * (0.3f + kn.p2());
    res.set(fr * 2.0f, 6.0f, sr);
    res.tick(ex);
    float y = body + res.bp * 0.8f;
    if (mode == 2)
        y = std::tanh(y * (1.5f + 2.0f * kn.p2()));
    return y;
}

float Voice::complexDrum(const Knobs &kn, float f)
{
    float pe = pitch.tick();
    float fr = f * (1.0f + 8.0f * kn.p1() * kn.p1() * pe);
    float ratio = expMap(kn.p2(), 0.25f, 8.0f);
    ph2 = wrap(ph2 + fr * ratio * isr);
    float mod = std::sin(TAU * ph2);
    float idx = drone ? 0.6f : 0.15f + 0.9f * amp.v;
    ph = wrap(ph + fr * isr);
    float p = wrap(ph + mod * idx * 0.35f);
    float y;
    if (mode == 0)
        y = std::sin(TAU * p);
    else if (mode == 1)
        y = triOf(p);
    else {
        /* a square, softened (it is FM'd: polyBLEP would not hold) */
        y = std::tanh(std::sin(TAU * p) * 5.0f);
    }
    return y;
}

float Voice::resonantSnare(const Knobs &kn, float f)
{
    float pe = pitch.tick();
    float fr = f * (1.0f + 0.8f * pe);
    ph = wrap(ph + fr * isr);
    ph2 = wrap(ph2 + fr * 1.59f * isr);
    float body = std::sin(TAU * ph) * 0.7f + std::sin(TAU * ph2) * 0.35f;
    float n;
    if (mode == 2) {
        /* METAL: the snares are a ring of squares */
        ph3 = wrap(ph3 + fr * 3.17f * isr);
        float a = square(ph3, fr * 3.17f * isr), b = square(wrap(ph * 5.43f), fr * 5.43f * isr);
        n = a * b * 0.6f + rng.bi() * 0.4f;
    } else
        n = rng.bi();
    float tone = kn.p2();
    nf.set(mode == 1 ? 2500.0f + 2500.0f * tone : 3000.0f + 6000.0f * tone, 0.8f, sr);
    nf.tick(n);
    float noise = (mode == 1 ? nf.lp : nf.hp + nf.bp * 0.5f) * noiseEnv.tick();
    /* TONE: from the shell to the wires */
    return body * (1.0f - 0.6f * tone) + noise * (0.5f + 0.9f * tone);
}

float Voice::slap(const Knobs &kn, float f)
{
    /* the bursts: each a short noise hit, slapGap apart; then the tail (the amp envelope) */
    float burst = 0.0f;
    if (slapLeft > 0) {
        if (slapCtr-- <= 0) {
            slapEnvV = 1.0f;
            slapC = decayCoef(0.0035f, sr);
            slapCtr = slapGap;
            --slapLeft;
        }
    }
    burst = slapEnvV;
    slapEnvV *= slapC;
    float n = rng.bi();
    /* COLOR: the band the noise rings in, the tune moving it */
    nf.set(clampf(f * 1.2f * expMap(kn.p2(), 0.5f, 6.0f), 200.0f, 14000.0f), 1.6f, sr);
    nf.tick(n);
    float tail = amp.v;
    return nf.bp * (burst * 2.2f + (slapLeft > 0 ? 0.0f : 1.1f)) * 2.0f + nf.hp * 0.25f * tail;
}

float Voice::stringTom(const Knobs &kn, float f)
{
    if (mode == 0) {
        /* FM TOM: a sine, its pitch falling a little, FM'd by its own octave (P1 how much) */
        float pe = pitch.tick();
        float fr = f * (1.0f + 1.5f * pe);
        ph2 = wrap(ph2 + fr * (1.0f + kn.p2() * 2.0f) * isr);
        ph = wrap(ph + fr * isr);
        float idx = kn.p1() * (drone ? 0.8f : (0.2f + amp.v));
        return std::sin(TAU * ph + std::sin(TAU * ph2) * idx * 3.0f);
    }
    /* PLUCK / NOISE PLUCK: Karplus-Strong; DECAY its sustain (fully right: it keeps ringing), P1 the damping,
     * P2 BODY how bright the excitation is */
    float period = clampf(sr / std::max(20.0f, f), 2.0f, (float)(KS - 2));
    float rp = (float)ksW - period;
    while (rp < 0.0f)
        rp += (float)KS;
    int i0 = (int)rp;
    float fr = rp - (float)i0;
    float d = ks[i0 % KS] + (ks[(i0 + 1) % KS] - ks[i0 % KS]) * fr;
    float damp = 0.15f + 0.8f * (1.0f - kn.p1());
    ksLp += (d - ksLp) * damp;
    float fb = drone ? 0.9995f : std::exp(-period / (decayOf(kn.decay()) * sr) * 2.0f);
    float ex = 0.0f;
    if (ksExcite > 0.001f) {
        float nz = rng.bi();
        lp1.setLp(expMap(kn.p2(), 400.0f, 16000.0f), sr);
        ex = lp1.lp(nz) * ksExcite;
        ksExcite *= decayCoef(period * isr * 0.7f, sr);
    }
    if (mode == 2)
        ex += rng.bi() * 0.04f * (drone ? 1.0f : amp.v);
    if (drone)
        ex += rng.bi() * 0.002f;
    float y = ksLp * fb + ex;
    ks[ksW] = std::tanh(y);
    ksW = (ksW + 1) % KS;
    return d * 3.5f;
}

float Voice::noiseHat(const Knobs &kn)
{
    const float mult = freqOf(kn.tune());
    float x;
    if (mode == 1) {
        /* PULSE STACK: six squares, the classic metal ratios */
        static const float F[6] = {205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f};
        float q[4];
        for (float &o : q) {
            o = 0.0f;
            for (int k = 0; k < 6; ++k) {
                const float dt = F[k] * mult * 2.0f * isr * 0.25f;
                mph[k] = wrap(mph[k] + dt);
                o += square(mph[k], dt);
            }
        }
        const float a = hd2.tick(q[0], q[1]), b = hd2.tick(q[2], q[3]);
        x = hd1.tick(a, b) * 0.22f;
    } else
        x = rng.bi();
    /* RESONANCE: a peak the tune moves */
    emph.set(clampf(5000.0f * mult, 1500.0f, 16000.0f), 0.7f + kn.p2() * 9.0f, sr);
    emph.tick(x);
    float y = x * (1.0f - kn.p2() * 0.6f) + emph.bp * (0.3f + kn.p2() * 1.2f);
    if (mode == 2) {
        /* ROOM: four allpasses (a small, hard room) */
        static const int L[4] = {347, 541, 787, 1129};
        for (int k = 0; k < 4; ++k) {
            int len = std::min((int)(L[k] * sr / 48000.0f), AP - 1);
            int r = (apW[k] - len + AP) % AP;
            float dl = ap[k][r];
            float w = y + dl * 0.6f;
            ap[k][apW[k]] = w;
            apW[k] = (apW[k] + 1) % AP;
            y = dl - w * 0.6f;
        }
    }
    return y;
}

float Voice::metal(const Knobs &kn)
{
    const float mult = freqOf(kn.tune());
    const float inh = kn.p1();
    float y;
    if (mode == 0) {
        /* RING: two pairs of squares, ring modulated */
        static const float F[4] = {311.0f, 457.0f, 523.0f, 797.0f};
        float q[4];
        for (float &o : q) {
            float s[4];
            for (int k = 0; k < 4; ++k) {
                const float dt = F[k] * mult * (1.0f + inh * 0.37f * (float)k) * isr * 0.25f;
                mph[k] = wrap(mph[k] + dt);
                s[k] = square(mph[k], dt);
            }
            o = (s[0] * s[1] + s[2] * s[3]) * 0.5f;
        }
        const float a = hd2.tick(q[0], q[1]), b = hd2.tick(q[2], q[3]);
        y = hd1.tick(a, b);
    } else if (mode == 1) {
        /* FM BELL: a carrier, a modulator at an odd ratio (INHARM) */
        float fc = 620.0f * mult;
        mph[1] = wrap(mph[1] + fc * (1.41f + inh * 2.3f) * isr);
        mph[0] = wrap(mph[0] + fc * isr);
        float idx = drone ? 1.5f : 0.4f + 2.5f * amp.v;
        y = std::sin(TAU * mph[0] + std::sin(TAU * mph[1]) * idx);
    } else {
        /* CLUSTER: six sines spread apart */
        y = 0.0f;
        for (int k = 0; k < 6; ++k) {
            float fk = 900.0f * mult * (1.0f + (float)k * (0.21f + inh * 0.6f) + (float)(k * k) * 0.031f);
            mph[k] = wrap(mph[k] + fk * isr);
            y += std::sin(TAU * mph[k]);
        }
        y *= 0.3f;
    }
    /* BRIGHT: the lows taken out */
    hp1.setLp(expMap(kn.p2(), 150.0f, 6000.0f), sr);
    return hp1.hp(y) * (1.0f + kn.p2());
}

float Voice::sampleHats(const Knobs &kn)
{
    if (sPos >= SMP_N - 1) {
        if (!drone)
            return 0.0f;
        sPos = (double)(kn.p1() * kn.p1() * 0.6f) * SMP_N;   /* droning: the sample loops from its start point */
    }
    const float *s = g_smp[mode];
    float y = s[(int)sPos] * 1.6f;                 /* drop-sample: pitched down, it crunches */
    sPos += (double)(freqOf(kn.tune()) * SMP_SR / sr);
    /* CRUNCH: fewer samples and fewer bits */
    float c = kn.p2();
    if (c > 0.01f) {
        float hold = 1.0f + c * c * 24.0f;
        if ((crushCtr += 1.0f) >= hold) {
            crushCtr -= hold;
            float q = expMap(1.0f - c, 4.0f, 2048.0f);
            crushHold = std::round(y * q) / q;
        }
        y = crushHold;
    }
    return y;
}

float Voice::engine(const Knobs &kn)
{
    const float f = freqOf(kn.tune());
    switch (v) {
    case 0:
        return algo == 0 ? foldDrum(kn, f) : (algo == 1 ? wavetableDrum(kn, f) : resonantBd(kn, f));
    case 1:
        return algo == 0 ? foldDrum(kn, f) : (algo == 1 ? wavetableDrum(kn, f) : complexDrum(kn, f));
    case 2:
        return algo == 0 ? resonantSnare(kn, f) : (algo == 1 ? slap(kn, f) : stringTom(kn, f));
    default:
        return algo == 0 ? noiseHat(kn) : (algo == 1 ? metal(kn) : sampleHats(kn));
    }
}

void Voice::tick(const Knobs &kn, float &out, float &send)
{
    drone = kn.decay() >= DRONE_AT;
    if (!drone)
        amp.setTau(decayOf(kn.decay()), sr);
    float x = engine(kn);
    /* the Karplus-Strong string and the slap's bursts make their own envelope; the rest the amp envelope's */
    float e = drone ? 1.0f : amp.tick();
    if (v == 2 && algo == 2 && mode > 0)
        e = drone ? 1.0f : std::min(1.0f, e * 1.5f + 0.0f);
    if (v == 2 && algo == 1 && !drone)
        e = std::max(e * 0.8f, slapEnvV);
    x *= e;

    /* the filter: an analog-style SVF, a little driven at its input, its cutoff smoothed (no zipper) */
    float cTarget = expMap(kn.cutoff(), 30.0f, 18000.0f);
    if (cutSm < 0.0f)
        cutSm = cTarget;
    cutSm += (cTarget - cutSm) * 0.004f;
    vcfL.set(cutSm, vcf == VCF_BP ? 1.6f : 1.1f, sr);
    vcfL.tick(pre.tick(x * 0.9f) * 1.1f);
    float y = vcf == VCF_LP ? vcfL.lp : (vcf == VCF_BP ? vcfL.bp * 1.6f : vcfL.hp);

    /* the drive: DRIVE is dry/wet and gain at once */
    if (drvSm < 0.0f) { drvSm = kn.drive(); lvSm = kn.level(); }
    drvSm += (kn.drive() - drvSm) * 0.004f;
    float d = drvSm;
    if (d > 0.001f) {
        float g = 1.0f + 30.0f * d * std::sqrt(d);
        float w = drv.tick(y * g + 0.15f * d) - std::tanh(0.15f * d);
        w *= 1.0f / (0.6f + 0.4f * std::sqrt(g));
        y += (w * 1.3f - y) * d;
    }
    y = dc.tick(y);
    lvSm += (kn.level() - lvSm) * 0.004f;
    float lv = lvSm;
    out = y * lv * lv * 1.2f * (0.35f + 0.65f * vel);
    send = out * kn.send();
}
} // namespace pk
