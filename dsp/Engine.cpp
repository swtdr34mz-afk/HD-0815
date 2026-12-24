/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
#include "Engine.h"
#include <cstring>

namespace pk
{
const float SPEED[NSPEED] = {0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 1.0f, 4.0f / 3.0f, 2.0f, 3.0f, 4.0f};
const char *const SPEED_NAME[NSPEED] = {"/4", "/3", "/2", "3/4", "x1", "4/3", "x2", "x3", "x4"};
const char *const DIR_NAME[NDIR] = {"FWD", "BWD", "PING-PONG", "RND"};
const char *const ODDS_NAME[NODDS] = {"ALL", "1/2", "1/3", "1/4", "1/8", "2/3", "3/4", "4/5", "7/8",
                                      "10%", "25%", "50%", "90%"};
const char *const GROOVE_NAME[NGROOVE] = {"OFF", "A", "B", "C", "RND"};

void Pattern::setTrack(int track, const char *txt)
{
    for (int i = 0; i < NSTEP; ++i)
        s[track][i] = Step();
    int i = 0;
    for (; txt[i] && i < NSTEP; ++i) {
        Step &st = s[track][i];
        char c = txt[i];
        if (c == 'x')
            st.on = true;
        else if (c >= '2' && c <= '5')
            st.on = true, st.rat = (uint8_t)(c - '0');
        else if (c == '?')
            st.on = true, st.odds = 11;
        else if (c == 'h')
            st.on = true, st.odds = 1;
        else if (c == 'q')
            st.on = true, st.odds = 3;
    }
    t[track].last = (uint8_t)(i > 0 ? i : 16);
}

namespace
{
inline float hash01(long long k, int tr, uint32_t seed)
{
    uint64_t x = ((uint64_t)k * 0x9E3779B97F4A7C15u) ^ ((uint64_t)(tr + 1) * 0xC2B2AE3D27D4EB4Fu) ^ (uint64_t)seed;
    x ^= x >> 31;
    x *= (uint64_t)0xBF58476D1CE4E5B9u;
    x ^= x >> 27;
    x *= (uint64_t)0x94D049BB133111EBu;
    x ^= x >> 31;
    return (float)(x >> 40) * (1.0f / 16777216.0f);
}
template <typename T> inline T clampT(T v, T a, T b) { return v < a ? a : (v > b ? b : v); }
inline long long posModL(long long a, long long m)
{
    long long r = a % m;
    return r < 0 ? r + m : r;
}
constexpr double SIXTEENTH = 0.25;
/* the odds a/b: played on a of every b passes */
const int ODDS_A[9] = {1, 1, 1, 1, 1, 2, 3, 4, 7}, ODDS_B[9] = {1, 2, 3, 4, 8, 3, 4, 5, 8};
const float PROB[4] = {0.10f, 0.25f, 0.50f, 0.90f};
} // namespace

int trackIndex(const Track &t, long long j, long long cycle, int track)
{
    const int len = std::max(1, (int)t.last);
    switch (t.dir) {
    case DIR_BWD: return len - 1 - (int)posModL(j, len);
    case DIR_PP: {
        if (len < 2)
            return 0;
        long long P = 2 * len - 2, k = posModL(j, P);
        return (int)(k < len ? k : P - k);
    }
    case DIR_RND: return (int)(hash01(j + cycle * 4099, track, 0x7A11u) * (float)len) % len;
    default: return (int)posModL(j, len);
    }
}

/* the grooves: a level for each step - small pushes and pulls, as a drummer's */
float grooveVel(int g, long long j, int track)
{
    static const float G[3][16] = {
        {1.00f, 0.78f, 0.88f, 0.74f, 0.96f, 0.80f, 0.90f, 0.72f, 1.00f, 0.78f, 0.88f, 0.76f, 0.94f, 0.80f, 0.92f, 0.70f},
        {1.00f, 0.70f, 0.82f, 0.92f, 0.76f, 0.70f, 0.95f, 0.74f, 1.00f, 0.72f, 0.80f, 0.94f, 0.74f, 0.72f, 0.97f, 0.78f},
        {0.92f, 0.82f, 1.00f, 0.80f, 0.90f, 0.84f, 1.00f, 0.78f, 0.92f, 0.82f, 1.00f, 0.80f, 0.88f, 0.86f, 1.00f, 0.82f},
    };
    if (g == GR_OFF)
        return 1.0f;
    if (g == GR_RND)
        return 0.72f + 0.28f * hash01(j, track, 0x6A00u);
    return G[g - 1][posModL(j, 16)];
}

Engine::Engine()
{
    for (auto &s : stepNow)
        s.store(-1);
    for (auto &m : meter)
        m.store(0.0f);
    for (auto &c : trigs)
        c.store(0);
}

void Engine::prepare(float sampleRate)
{
    sr = sampleRate;
    for (int p = 0; p < NPARAM; ++p)
        par[p] = paramDef(p).def;
    reset();
}

void Engine::reset()
{
    for (int v = 0; v < NVOICE; ++v)
        voice[v].prepare(v, sr, 0x1001u * (uint32_t)(v + 1));
    lfo.prepare(sr);
    lfo.reset();
    bbd.prepare(sr);
    comp.prepare(sr);
    dc.set(sr);
    dc.reset();
    std::memset(lockNow, 0, sizeof lockNow);
    wasPlaying = false;
    nev = 0;
    for (auto &l : lvl)
        l = 0.0f;
    gainSm = par[P_VOLUME] * par[P_VOLUME] * 2.0f;
}

/* a voice's knobs now: the step's lock or the panel, then the LFO if it is assigned there */
void Engine::knobs(int v, float lfoV, Knobs &k)
{
    const int dst = stepOf(vp(v, VK_MODDST), par[vp(v, VK_MODDST)]);
    const float depth = (float)stepOf(vp(v, VK_MODAMT), par[vp(v, VK_MODAMT)]) * 0.1f * par[P_MODLVL];
    for (int i = 0; i < NKNOB; ++i) {
        float x = lockNow[v][i] ? Step::dec(lockNow[v][i]) : par[vp(v, KNOB0 + i)];
        if (dst == i + 1)
            x = clampf(x + lfoV * depth, 0.0f, 1.0f);
        if (i == VK_CUTOFF - KNOB0 && live.cutoffShift != 0.0f)
            x = clampf(x + live.cutoffShift, 0.0f, 1.0f);
        k.k[i] = x;
        shown[v][i] = x;
    }
}

/* the switches (they are not locked: they belong to the kit) */
void Engine::switches()
{
    for (int v = 0; v < NVOICE; ++v)
        voice[v].setSwitches(stepOf(vp(v, VK_ALGO), par[vp(v, VK_ALGO)]), stepOf(vp(v, VK_MODE), par[vp(v, VK_MODE)]),
                             stepOf(vp(v, VK_VCF), par[vp(v, VK_VCF)]));
}

void Engine::play(int v, Hit h)
{
    if (v < 0 || v >= NVOICE || ((live.mute >> v) & 1u))
        return;
    Knobs k;
    switches();
    knobs(v, lfoNow.load(std::memory_order_relaxed), k);
    voice[v].trigger(h, k);
    trigs[v].fetch_add(1, std::memory_order_relaxed);
}

void Engine::collect(const Pattern &pat, long long sFrom, long long sTo, double ppq0, double spb, bool locksOnly)
{
    const double from = ppq0 + (double)sFrom * spb, to = ppq0 + (double)sTo * spb;
    const double Mb = std::max(1, (int)pat.master) * SIXTEENTH;
    long long c0 = (long long)std::floor(from / Mb) - 1, c1 = (long long)std::floor(to / Mb) + 1;
    for (int tr = 0; tr < NVOICE; ++tr) {
        const Track &tk = pat.t[tr];
        const double d = SIXTEENTH / SPEED[clampT((int)tk.speed, 0, NSPEED - 1)];
        const long long per = (long long)std::ceil(Mb / d - 1e-9);
        const double late = (double)tk.shuffle / 15.0 * 0.5 * d;
        for (long long c = c0; c <= c1; ++c) {
            const double cs = (double)c * Mb;
            long long j0 = std::max(0LL, (long long)std::floor((from - cs) / d) - 2);
            long long j1 = std::min(per - 1, (long long)std::floor((to - cs) / d) + 1);
            for (long long j = j0; j <= j1; ++j) {
                const int idx = trackIndex(tk, j, c, tr);
                const Step &st = pat.s[tr][idx];
                double base = cs + (double)j * d;
                if (j & 1)
                    base += late;
                long long at = (long long)std::ceil((base - ppq0) / spb - 1e-6);
                bool fire = st.on && !locksOnly;
                if (fire && st.odds >= 1 && st.odds <= 8) {
                    long long pass = (c * per + j) / std::max(1, (int)tk.last);
                    fire = posModL(pass, ODDS_B[st.odds]) < ODDS_A[st.odds];
                } else if (fire && st.odds >= 9)
                    fire = hash01(c * per + j, tr, 0x0DD5u) < PROB[st.odds - 9];
                const float gv = grooveVel(tk.groove, j, tr);
                /* the step itself: its locks take hold (even resting: recorded movements play on), and its hit */
                if (at >= sFrom && at < sTo && nev < MAXEV)
                    ev[nev++] = Ev{(int)at, (uint8_t)tr, fire, gv, &st};
                if (!fire)
                    continue;
                const int r = clampT((int)st.rat, 1, 5);
                for (int k = 1; k < r; ++k) {
                    double tt = base + (double)k * d / (double)r;
                    long long a2 = (long long)std::ceil((tt - ppq0) / spb - 1e-6);
                    if (a2 >= sFrom && a2 < sTo && nev < MAXEV)
                        ev[nev++] = Ev{(int)a2, (uint8_t)tr, true, gv * 0.85f, nullptr};
                }
            }
        }
    }
}

int leadStep(const Pattern &p, int tr, int at, long long *jOut)
{
    const Track &tk = p.t[tr];
    const int per = (int)std::lround(1.0 / SPEED[clampT((int)tk.speed, 0, NSPEED - 1)]), u = at % std::max(1, (int)p.master);
    if (u % std::max(1, per) != 0)
        return -1;
    const long long j = u / std::max(1, per);
    if (jOut)
        *jOut = j;
    return trackIndex(tk, j, 0, tr);
}

int leadLength(const Pattern &p)
{
    for (int t = 0; t < NVOICE; ++t) {
        const double per = 1.0 / SPEED[clampT((int)p.t[t].speed, 0, NSPEED - 1)];
        bool any = false;
        for (auto &x : p.s[t])
            any = any || x.on;
        if (any && (per < 0.999 || std::fabs(per - std::round(per)) > 1e-6 || p.t[t].dir == DIR_RND))
            return 0;
    }
    return swtd::leadRound(16, std::max(1, (int)p.master));
}

bool Engine::hostHit(int v, int pattern, double beats)
{
    if (v < 0 || v >= NVOICE || pattern < 0 || pattern >= NPATTERN)
        return false;
    const Pattern &p = patterns[pattern];
    const int all = std::max(16, leadLength(p));
    const int at = grid.place(pattern, all, beats, [&](int k) { const int i = leadStep(p, v, k); return i >= 0 && p.s[v][i].on; });
    if (at < 0)
        return false;
    active = pattern;
    const Track &tk = p.t[v];
    long long j = 0;
    const Step &st = p.s[v][leadStep(p, v, at, &j)];
    const long k16 = swtd::LeadGrid::sixteenth(beats);
    const double d = SIXTEENTH / SPEED[clampT((int)tk.speed, 0, NSPEED - 1)], Mb = std::max(1, (int)p.master) * SIXTEENTH;
    const long long per = (long long)std::ceil(Mb / d - 1e-9);
    const long long c = (long long)std::floor((double)(k16 - grid.shift[pattern & 15]) * SIXTEENTH / Mb + 1e-9);
    if (st.odds >= 1 && st.odds <= 8) {
        if (posModL((c * per + j) / std::max(1, (int)tk.last), ODDS_B[st.odds]) >= ODDS_A[st.odds])
            return true;
    } else if (st.odds >= 9 && hash01(c * per + j, v, 0x0DD5u) >= PROB[st.odds - 9])
        return true;
    const double base = (double)k16 * SIXTEENTH + ((j & 1) ? (double)tk.shuffle / 15.0 * 0.5 * d : 0.0);
    const float gv = grooveVel(tk.groove, j, v);
    const int r = clampT((int)st.rat, 1, 5);
    for (int k = 0; k < r; ++k)
        due.push(base + (double)k * d / (double)r, v, {k == 0 ? &st : nullptr, k == 0 ? gv : gv * 0.85f});
    return true;
}

void Engine::sequence(long long sFrom, long long sTo, double ppq0, double spb)
{
    const Pattern &cur = patterns[active];
    const double mb = std::max(1, (int)cur.master) * SIXTEENTH, from = ppq0 + (double)sFrom * spb;
    const double B = std::ceil(from / mb - 1e-9) * mb;
    const long long sB = (long long)std::ceil((B - ppq0) / spb - 1e-6);
    const bool chain = live.chainLen > 1;
    int want = chain ? live.chain[(chainPos + 1) % live.chainLen] : stepOf(P_PATTERN, par[P_PATTERN]);
    bool boundary = sB >= sFrom && sB < sTo && std::fabs(B - lastSwitch) > 1e-9 && B > 0.0;
    if (boundary) {
        lastSwitch = B;
        if (chain || want != active) {
            collect(cur, sFrom, sB, ppq0, spb);
            if (chain)
                chainPos = (chainPos + 1) % live.chainLen;
            active = clampT(want, 0, NPATTERN - 1);
            collect(patterns[active], sB, sTo, ppq0, spb);
            return;
        }
    }
    collect(cur, sFrom, sTo, ppq0, spb);
}

void Engine::process(float *L, float *R, int n, const Transport &t, float *const *voiceOut)
{
    nev = 0;
    const bool running = t.playing && t.bpm > 1.0;
    const double spb = t.bpm / 60.0 / sr;
    if (running) {
        if (!wasPlaying) {
            owed = 0;
            chainPos = 0;
            if (!led)                /* (led: the first note has said which) */
                active = live.chainLen > 1 ? clampT(live.chain[0], 0, NPATTERN - 1) : stepOf(P_PATTERN, par[P_PATTERN]);
            lastSwitch = std::floor(t.ppq / SIXTEENTH + 1e-9) * SIXTEENTH;
        }
        /* led: a rest's locks take hold as ever, the hits are the host's */
        const double ppq = led ? t.ppq - grid.shift[active & 15] * SIXTEENTH : t.ppq;
        if (led) {
            collect(patterns[active], -owed, n, ppq, spb, true);
            due.take(t.ppq + n * spb - 1.0e-9, [&](double at, int v, const Due &h) {
                if (nev < MAXEV)
                    ev[nev++] = Ev{(int)clampT((long long)std::ceil((at - t.ppq) / spb - 1e-6), 0LL, (long long)n - 1), (uint8_t)v, true, h.vel, h.step};
            }, 2.0);
        } else
            sequence(-owed, n, t.ppq, spb);
        owed = 0;
        const Pattern &pat = patterns[active];
        const double Mb = std::max(1, (int)pat.master) * SIXTEENTH;
        const long long c = (long long)std::floor(ppq / Mb + 1e-9);
        const double u = ppq - (double)c * Mb;
        for (int tr = 0; tr < NVOICE; ++tr) {
            const double d = SIXTEENTH / SPEED[clampT((int)pat.t[tr].speed, 0, NSPEED - 1)];
            stepNow[tr].store(trackIndex(pat.t[tr], (long long)std::floor(u / d + 1e-9), c, tr));
        }
    } else if (!t.playing) {
        owed = 0;
        for (auto &s : stepNow)
            s.store(-1);
        if (wasPlaying)
            std::memset(lockNow, 0, sizeof lockNow);    /* stopped: the panel's knobs again */
    }
    if (!t.playing || !led)
        due.clear();
    wasPlaying = t.playing;

    for (int i = 1; i < nev; ++i) {
        Ev e = ev[i];
        int j = i - 1;
        while (j >= 0 && ev[j].at > e.at) {
            ev[j + 1] = ev[j];
            --j;
        }
        ev[j + 1] = e;
    }

    switches();
    /* the master section's settings for the block */
    const int wave = stepOf(P_LFO_WAVE, par[P_LFO_WAVE]);
    const bool lfoSync = par[P_LFO_SYNC] >= 0.5f && running;
    const float lfoHz = 0.1f * std::pow(200.0f, par[P_LFO_RATE]);
    const float ratio = lfoSyncRatio(par[P_LFO_RATE]);
    float dlyS = par[P_DLY_SYNC] >= 0.5f && t.bpm > 1.0 ? (float)(delaySyncBeats(par[P_DLY_TIME]) * 60.0 / t.bpm)
                                                         : 0.02f * std::pow(60.0f, par[P_DLY_TIME]);
    bbd.set(dlyS, par[P_DLY_FB]);
    comp.set(par[P_CO_THRESH], par[P_CO_RELEASE], par[P_CO_AMOUNT], par[P_CO_GAIN]);
    const float gt = par[P_VOLUME] * par[P_VOLUME] * 2.0f;

    int e = 0;
    float lfoV = 0.0f;
    Knobs kn[NVOICE];
    for (int s = 0; s < n; ++s) {
        lfoV = lfoSync ? lfo.atPhase(wave, (t.ppq + (double)s * spb) * ratio) : lfo.tickFree(wave, lfoHz);
        /* the knobs every 16 samples (and at an event): smooth enough, and cheap */
        if ((s & 15) == 0)
            for (int v = 0; v < NVOICE; ++v)
                knobs(v, lfoV, kn[v]);
        while (e < nev && ev[e].at <= s) {
            const Ev &x = ev[e++];
            if (x.step)
                std::memcpy(lockNow[x.voice], x.step->lock, NKNOB);
            knobs(x.voice, lfoV, kn[x.voice]);
            if (x.trig && !((live.mute >> x.voice) & 1u)) {
                Hit h;
                h.vel = x.vel;
                voice[x.voice].trigger(h, kn[x.voice]);
                trigs[x.voice].fetch_add(1, std::memory_order_relaxed);
                if (log)
                    log->push_back({logPos + s, (int)x.voice, x.vel});
            }
        }
        float sum = 0.0f, send = 0.0f;
        for (int v = 0; v < NVOICE; ++v) {
            float o, sd;
            voice[v].tick(kn[v], o, sd);
            if ((live.mute >> v) & 1u)
                o = sd = 0.0f;
            if (voiceOut && voiceOut[v])
                voiceOut[v][s] = o;
            if (!((splitMask >> v) & 1u))         /* (SPLIT: a voice on its own output leaves the mix, its send too) */
                sum += o * 0.42f;
            else
                sd = 0.0f;
            send += sd * 0.42f;
            float a = std::fabs(o);
            lvl[v] = a > lvl[v] ? a : lvl[v] * 0.9997f;
        }
        /* the BBD's return joins the voices before the compressor (it is on the bus, as on the hardware) */
        sum += bbd.tick(send) * 0.9f;
        float y = dc.tick(comp.tick(sum));
        gainSm += (gt - gainSm) * 0.002f;
        y *= gainSm;
        float a = std::fabs(y);
        y = a > 0.7f ? std::copysign(0.7f + 0.3f * std::tanh((a - 0.7f) / 0.3f), y) : y;
        L[s] = y;
        if (R)
            R[s] = y;
    }
    lfoNow.store(lfoV);
    for (int v = 0; v < NVOICE; ++v)
        meter[v].store(lvl[v]);
    reduction.store(comp.reductionDb());
    logPos += n;
}
} // namespace pk
