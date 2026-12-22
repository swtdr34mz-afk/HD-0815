/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* The engine's tests: every engine sounds, stays finite and bounded, and goes quiet again; the drone sounds without a
 * hit; the sequencer's ratchets, odds, probabilities, locks, speeds and pattern changes do what they say; extreme
 * settings (everything up, the delay running away) stay bounded; sample rates 44.1 .. 192 kHz. */
#include "Engine.h"
#include <cmath>
#include <string>
#include <algorithm>
#include "Presets.h"
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

using namespace pk;
static int fails = 0;
#define CHECK(c, ...)                                                                                                  \
    do {                                                                                                               \
        if (!(c)) {                                                                                                    \
            ++fails;                                                                                                   \
            std::printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                           \
            std::printf(__VA_ARGS__);                                                                                  \
            std::printf("\n");                                                                                         \
        }                                                                                                              \
    } while (0)

struct Stats {
    float peak = 0, rms = 0;
    bool finite = true;
};
static Stats run(Engine &e, double sec, float sr, Transport t = Transport(), std::vector<float> *keep = nullptr)
{
    Stats st;
    int n = (int)(sec * sr);
    std::vector<float> b(256);
    double sum = 0;
    for (int i = 0; i < n; i += 256) {
        int m = std::min(256, n - i);
        e.process(b.data(), nullptr, m, t);
        if (t.playing)
            t.ppq += m * t.bpm / 60.0 / sr;
        for (int k = 0; k < m; ++k) {
            float x = b[(size_t)k];
            if (!std::isfinite(x))
                st.finite = false;
            st.peak = std::max(st.peak, std::fabs(x));
            sum += (double)x * x;
            if (keep)
                keep->push_back(x);
        }
    }
    st.rms = (float)std::sqrt(sum / std::max(1, n));
    return st;
}
static void sw(Engine &e, int v, int a, int m)
{
    e.setParam(vp(v, VK_ALGO), valueOf(vp(v, VK_ALGO), a));
    e.setParam(vp(v, VK_MODE), valueOf(vp(v, VK_MODE), m));
}
/* the hits of a voice in sec seconds of playing */
static int countHits(Engine &e, int voice, double sec, float sr, Transport t)
{
    uint32_t a = e.trigs[voice].load();
    run(e, sec, sr, t);
    return (int)(e.trigs[voice].load() - a);
}

/* the level at one frequency, over 65536 samples */
static double levelAt(const float *x, double hz, double sr)
{
    double re = 0, im = 0;
    for (int i = 0; i < 65536; ++i) {
        double w = 0.5 - 0.5 * std::cos(6.283185307 * i / 65536.0), a = 6.283185307 * hz * i / sr;
        re += w * x[i] * std::cos(a);
        im += w * x[i] * std::sin(a);
    }
    return std::sqrt(re * re + im * im);
}

int main()
{
    /* PULSE STACK: the squares' overtones above half the rate do not fold back between the partials (naive: -14 .. -21 dB) */
    {
        auto e = std::make_unique<Engine>();
        e->prepare(48000.0f);
        sw(*e, 3, 0, 1);
        for (int o = 0; o < NVOICE; ++o)
            e->setParam(vp(o, VK_LEVEL), o == 3 ? 0.5f : 0.0f);
        const float K[6] = {0.75f, 1.0f, 0.0f, 0.5f, 1.0f, 0.0f};
        for (int i = 0; i < 6; ++i)
            e->setParam(vp(3, KNOB0) + i, K[i]);
        e->setParam(P_VOLUME, 0.4f);
        std::vector<float> L(48000 + 65536);
        e->process(L.data(), nullptr, (int)L.size(), Transport());
        const double main = levelAt(L.data() + 48000, 7589.4, 48000.0);
        for (double hz : {8351.8, 8724.6, 10052.5, 13288.3}) {
            double db = 20.0 * std::log10(levelAt(L.data() + 48000, hz, 48000.0) / main + 1e-12);
            CHECK(db < -40.0, "PULSE STACK: a folded overtone at %.0f Hz (%.1f dB)", hz, db);
        }
    }

    /* every engine at 48 kHz: sounds, bounded, dies away */
    for (float sr : {44100.0f, 48000.0f, 96000.0f, 192000.0f})
        for (int v = 0; v < NVOICE; ++v)
            for (int a = 0; a < 3; ++a)
                for (int m = 0; m < 3; ++m) {
                    auto e = std::make_unique<Engine>();
                    e->prepare(sr);
                    sw(*e, v, a, m);
                    for (int o = 0; o < NVOICE; ++o)
                        e->setParam(vp(o, VK_LEVEL), o == v ? 0.8f : 0.0f);
                    e->play(v, Hit());
                    Stats s = run(*e, 0.4, sr);
                    CHECK(s.finite, "V%d %s/%s at %g: not finite", v + 1, ALGO_NAME[v][a], MODE_NAME[v][a][m], sr);
                    CHECK(s.peak > 0.02f, "V%d %s/%s at %g: silent (peak %g)", v + 1, ALGO_NAME[v][a],
                          MODE_NAME[v][a][m], sr, s.peak);
                    CHECK(s.peak <= 1.0f, "V%d %s/%s: peak %g", v + 1, ALGO_NAME[v][a], MODE_NAME[v][a][m], s.peak);
                    Stats tail = run(*e, 4.0, sr);
                    Stats end = run(*e, 0.5, sr);
                    (void)tail;
                    CHECK(end.peak < 0.003f, "V%d %s/%s at %g: does not die away (%g)", v + 1, ALGO_NAME[v][a],
                          MODE_NAME[v][a][m], sr, end.peak);
                }

    /* everything up: drive, filter resonance (BP), the LFO at full depth, the delay running away */
    for (int v = 0; v < NVOICE; ++v)
        for (int a = 0; a < 3; ++a) {
            auto e = std::make_unique<Engine>();
            e->prepare(48000.0f);
            for (int o = 0; o < NVOICE; ++o) {
                sw(*e, o, a, 2);
                for (int k = KNOB0; k < KNOB0 + NKNOB; ++k)
                    e->setParam(vp(o, k), 1.0f);
                e->setParam(vp(o, VK_DECAY), 0.9f);
                e->setParam(vp(o, VK_VCF), 0.5f);
                e->setParam(vp(o, VK_MODDST), valueOf(vp(o, VK_MODDST), 5));
                e->setParam(vp(o, VK_MODAMT), 1.0f);
            }
            e->setParam(P_DLY_FB, 1.0f);
            e->setParam(P_CO_AMOUNT, 1.0f);
            e->setParam(P_CO_GAIN, 1.0f);
            e->setParam(P_VOLUME, 1.0f);
            Transport t;
            t.playing = true;
            e->patterns[0].setTrack(0, "x3x5x.x.x.x2x.x.");
            e->patterns[0].setTrack(1, "xxxxxxxxxxxxxxxx");
            e->patterns[0].setTrack(2, "x.x.x.x.x.x.x.x.");
            e->patterns[0].setTrack(3, "5555555555555555");
            Stats s = run(*e, 8.0, 48000.0f, t);
            CHECK(s.finite && s.peak <= 1.0f, "extreme algo %d: finite %d peak %g", a + 1, s.finite, s.peak);
        }

    /* the drone: DECAY full sounds without a hit, for every engine */
    for (int v = 0; v < NVOICE; ++v)
        for (int a = 0; a < 3; ++a) {
            auto e = std::make_unique<Engine>();
            e->prepare(48000.0f);
            sw(*e, v, a, 0);
            for (int o = 0; o < NVOICE; ++o)
                e->setParam(vp(o, VK_LEVEL), o == v ? 0.8f : 0.0f);
            e->setParam(vp(v, VK_DECAY), 1.0f);
            run(*e, 0.5, 48000.0f);
            Stats s = run(*e, 1.0, 48000.0f);
            CHECK(s.finite && s.rms > 0.005f, "V%d %s: no drone (rms %g)", v + 1, ALGO_NAME[v][a], s.rms);
        }

    /* the sequencer: a track of four hits a bar, two bars: 8 hits; ratchets x3 on one: 10; 1/2 odds: half */
    {
        Transport t;
        t.playing = true;
        t.bpm = 120.0;
        auto mk = [&](const char *trk) {
            auto e = std::make_unique<Engine>();
            e->prepare(48000.0f);
            e->setParam(vp(0, VK_DECAY), 0.05f);
            e->patterns[0].setTrack(0, trk);
            return e;
        };
        auto e1 = mk("x...x...x...x...");
        int h = countHits(*e1, 0, 4.0, 48000.0f, t);
        CHECK(h == 8, "four on the floor: %d hits in two bars", h);
        auto e2 = mk("x...x...3...x...");
        h = countHits(*e2, 0, 4.0, 48000.0f, t);
        CHECK(h == 12, "a x3 ratchet: %d hits (12)", h);
        auto e3 = mk("h...............");
        h = countHits(*e3, 0, 8.0, 48000.0f, t);
        CHECK(h == 2, "1/2 odds, four bars: %d hits (2)", h);
        auto e4 = mk("x...............");
        e4->patterns[0].t[0].last = 4;
        e4->patterns[0].t[0].speed = 2;     /* /2: a step is an eighth */
        h = countHits(*e4, 0, 4.0, 48000.0f, t);
        CHECK(h == 4, "/2 speed, LAST 4: %d hits (4)", h);
        auto e5 = mk("?...?...?...?...");
        h = countHits(*e5, 0, 32.0, 48000.0f, t);
        CHECK(h > 20 && h < 44, "50 %%: %d of 64", h);
    }

    /* a lock: the step's TUNE while it plays, the panel's again after */
    {
        auto e = std::make_unique<Engine>();
        e->prepare(48000.0f);
        e->patterns[0].setTrack(0, "x.......x.......");
        e->patterns[0].s[0][0].lock[0] = Step::enc(0.9f);
        Transport t;
        t.playing = true;
        t.bpm = 120.0;
        run(*e, 0.1, 48000.0f, t);
        CHECK(std::fabs(e->knobNow(0, 0) - 0.9f) < 0.01f, "lock held: %g", e->knobNow(0, 0));
        t.ppq = 2.0;
        run(*e, 0.1, 48000.0f, t);
        CHECK(std::fabs(e->knobNow(0, 0) - paramDef(vp(0, VK_TUNE)).def) < 0.01f, "lock let go: %g", e->knobNow(0, 0));
    }

    /* a pattern change: at the end of the master length, not before */
    {
        auto e = std::make_unique<Engine>();
        e->prepare(48000.0f);
        e->patterns[0].setTrack(0, "x...............");
        e->patterns[1].setTrack(0, "x...x...x...x...");
        Transport t;
        t.playing = true;
        t.bpm = 120.0;
        run(*e, 1.0, 48000.0f, t);
        e->setParam(P_PATTERN, valueOf(P_PATTERN, 1));
        t.ppq = 2.0;
        run(*e, 0.5, 48000.0f, t);
        CHECK(e->activePattern() == 0, "changed before the bar's end");
        t.ppq = 3.9;
        run(*e, 0.2, 48000.0f, t);
        CHECK(e->activePattern() == 1, "not changed at the bar's end");
    }

    /* the factory kits with the factory patterns: bounded */
    for (int k = 0; k < NFACTORY_KITS; ++k) {
        auto e = std::make_unique<Engine>();
        e->prepare(48000.0f);
        loadFactoryPatterns(e->patterns);
        float par[NPARAM];
        for (int p = 0; p < NPARAM; ++p)
            par[p] = e->param(p);
        applyKit(FACTORY_KITS[k], par);
        for (int p = 0; p < NPARAM; ++p)
            e->setParam(p, par[p]);
        e->setParam(P_PATTERN, valueOf(P_PATTERN, k % 4));
        Transport t;
        t.playing = true;
        Stats s = run(*e, 6.0, 48000.0f, t);
        CHECK(s.finite && s.peak <= 1.0f && s.rms > 0.01f, "kit %s: finite %d peak %g rms %g", FACTORY_KITS[k].name,
              s.finite, s.peak, s.rms);
    }

    /* the parameter texts */
    char buf[48];
    for (int p = 0; p < NPARAM; ++p) {
        paramText(p, 0.0f, buf, sizeof buf);
        paramText(p, 1.0f, buf, sizeof buf);
        CHECK(paramDef(p).id[0] != 0, "param %d without an id", p);
        for (int q = 0; q < p; ++q)
            CHECK(std::strcmp(paramDef(p).id, paramDef(q).id) != 0, "duplicate id %s", paramDef(p).id);
    }

    /* clicks: every knob jumped while drums ring (each one up and down from its default). Measured as the hiss
       of the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's usual (the
       brighter of before and after, or a quarter of the loudest window before or after) - a click stands out */
    {
        std::vector<float> cl(8000), cr(8000);
        float worst = 0.0f;
        std::string worstWhat;
        for (int p = 0; p < NPARAM; ++p) {
            if (paramDef(p).steps != 0)
                continue;
            for (int dir = 0; dir < 2; ++dir) {
                const float def = paramDef(p).def, to = dir ? (def > 0.5f ? 0.0f : 1.0f) : (def > 0.5f ? 0.2f : 0.8f);
                auto en = std::make_unique<Engine>();
                en->prepare(48000.0f);
                Transport tr;
                int at = 0;
                auto go = [&](int n) { for (int k = 0; k < n; k += 64) { int m = std::min(64, n - k); en->process(cl.data() + at, cr.data() + at, m, tr); at += m; } };
                go(1000);
                at = 0;
                (en->play(0, Hit()), en->play(3, Hit()));
                go(3008);
                at = 0;
                go(1792);
                en->setParam(p, to);
                go(4800);
                const int W = 64;
                auto hf = [&](int w) { double s = 0; for (int i = std::max(2, w * W); i < (w + 1) * W; ++i) { float a = cl[i] - 2 * cl[i - 1] + cl[i - 2], b = cr[i] - 2 * cr[i - 1] + cr[i - 2]; s += a * a + b * b; } return s; };
                std::vector<double> bef, aft;
                for (int q = 0; q < 28; ++q) bef.push_back(hf(q));
                double burst = 0;
                for (int q = 28; q < 40; ++q) burst = std::max(burst, hf(q));
                for (int q = 50; q < 88; ++q) aft.push_back(hf(q));
                std::sort(bef.begin(), bef.end());
                std::sort(aft.begin(), aft.end());
                double usual = std::max({bef[bef.size() / 2], aft[aft.size() / 2], bef.back() / 4, aft.back() / 4}) + 1e-9;
                float ratio = (float)(burst / usual);
                bool finite = true;
                for (int i = 0; i < 6592; ++i) finite = finite && std::isfinite(cl[i]) && std::isfinite(cr[i]);
                CHECK(finite, "click test: %s gives NaN", paramDef(p).name);
                if (ratio > worst) { worst = ratio; worstWhat = paramDef(p).name; worstWhat += dir ? " (all the way)" : ""; }
            }
        }
        std::printf("clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat.c_str(), worst);
        CHECK(worst < 25.0f, "a click: %s, %.1f x the sound's usual hiss", worstWhat.c_str(), worst);
    }
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
