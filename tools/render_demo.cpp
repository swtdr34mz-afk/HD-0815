/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* The demo, without a host: every voice's 3 x 3 engines one after the other, a drone, then each factory kit with a
 * factory pattern - into a WAV file (48 kHz, 24 bit). Prints where each part starts.
 *   render_demo out.wav [engines|grooves|all] */
#include "Engine.h"
#include "Presets.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

using namespace pk;

static void writeWav(const char *path, const std::vector<float> &x, int sr)
{
    FILE *f = std::fopen(path, "wb");
    if (!f) { std::perror(path); std::exit(1); }
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    uint32_t frames = (uint32_t)x.size(), bytes = frames * 2 * 3;
    std::fwrite("RIFF", 1, 4, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f);
    u32(16); u16(1); u16(2); u32((uint32_t)sr); u32((uint32_t)sr * 6); u16(6); u16(24);
    std::fwrite("data", 1, 4, f); u32(bytes);
    for (float v : x)
        for (int ch = 0; ch < 2; ++ch) {
            float c = v > 0.999f ? 0.999f : (v < -0.999f ? -0.999f : v);
            int32_t s = (int32_t)(c * 8388607.0f);
            unsigned char b[3] = {(unsigned char)(s & 255), (unsigned char)((s >> 8) & 255), (unsigned char)((s >> 16) & 255)};
            std::fwrite(b, 1, 3, f);
        }
    std::fclose(f);
}

int main(int argc, char **argv)
{
    const char *out = argc > 1 ? argv[1] : "demo.wav";
    const char *what = argc > 2 ? argv[2] : "all";
    const int sr = 48000;
    auto e = std::make_unique<Engine>();
    e->prepare((float)sr);
    loadFactoryPatterns(e->patterns);
    std::vector<float> L;
    auto run = [&](double seconds, Transport t) {
        int n = (int)(seconds * sr);
        size_t at = L.size();
        L.resize(at + (size_t)n);
        for (int i = 0; i < n; i += 256) {
            int m = std::min(256, n - i);
            e->process(L.data() + at + i, nullptr, m, t);
            if (t.playing)
                t.ppq += m * t.bpm / 60.0 / sr;
        }
    };
    auto setSw = [&](int v, int algo, int mode) {
        e->setParam(vp(v, VK_ALGO), valueOf(vp(v, VK_ALGO), algo));
        e->setParam(vp(v, VK_MODE), valueOf(vp(v, VK_MODE), mode));
    };
    if (std::strcmp(what, "grooves") != 0) {
        for (int v = 0; v < NVOICE; ++v)
            for (int a = 0; a < 3; ++a)
                for (int m = 0; m < 3; ++m) {
                    std::printf("%6.2f s  V%d %s / %s\n", (double)L.size() / sr, v + 1, ALGO_NAME[v][a], MODE_NAME[v][a][m]);
                    setSw(v, a, m);
                    run(0.01, Transport());
                    for (int k = 0; k < 2; ++k) {
                        e->play(v, Hit());
                        run(0.42, Transport());
                    }
                }
        /* a drone: voice 1 fold drum, DECAY full, the LFO on its PARAM 2 */
        std::printf("%6.2f s  drone (V1 DECAY full, LFO -> PARAM 2)\n", (double)L.size() / sr);
        e->reset();
        setSw(0, 0, 0);
        e->setParam(vp(0, VK_DECAY), 1.0f);
        e->setParam(vp(0, VK_TUNE), 0.35f);
        e->setParam(vp(0, VK_MODDST), valueOf(vp(0, VK_MODDST), 4));
        e->setParam(vp(0, VK_MODAMT), valueOf(vp(0, VK_MODAMT), 6));
        e->setParam(P_LFO_RATE, 0.25f);
        run(4.0, Transport());
        e->prepare((float)sr);
        loadFactoryPatterns(e->patterns);
    }
    if (std::strcmp(what, "engines") != 0) {
        Transport t;
        t.playing = true;
        t.bpm = 128.0;
        float par[NPARAM];
        for (int k = 0; k < NFACTORY_KITS; ++k) {
            int pat = k % 4;
            std::printf("%6.2f s  kit %s, pattern %s\n", (double)L.size() / sr, FACTORY_KITS[k].name, e->patterns[pat].name);
            for (int p = 0; p < NPARAM; ++p)
                par[p] = e->param(p);
            applyKit(FACTORY_KITS[k], par);
            for (int p = 0; p < NPARAM; ++p)
                e->setParam(p, par[p]);
            e->setParam(P_PATTERN, valueOf(P_PATTERN, pat));
            e->setParam(P_DLY_SYNC, 1.0f);
            e->setParam(P_DLY_TIME, 0.75f);
            e->setParam(P_CO_AMOUNT, 0.45f);
            e->setParam(P_CO_GAIN, 0.2f);
            e->reset();
            t.ppq = 0.0;
            run(4 * 4 * 60.0 / t.bpm, t);
        }
    }
    float pk = 0.0f;
    for (float v : L)
        pk = std::max(pk, std::fabs(v));
    std::printf("%.2f s, peak %.3f\n", (double)L.size() / sr, pk);
    writeWav(out, L, sr);
    return 0;
}
