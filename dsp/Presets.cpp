/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
#include "Presets.h"
#include <cstdio>
#include <cstring>

namespace pk
{
/* each voice: ALGO, MODE, VCF, TUNE, DECAY, P1, P2, CUTOFF, DRIVE, SEND, LEVEL, MODDST (0 off, 1..8), MODAMT (0..8) */
const Kit FACTORY_KITS[] = {
    {"THUNDER", {{0, 1, 0, .30f, .48f, .55f, .30f, .80f, .35f, .00f, .80f, 0, 0},
                 {1, 0, 0, .42f, .32f, .40f, .35f, .70f, .20f, .10f, .62f, 4, 3},
                 {0, 0, 0, .52f, .30f, .40f, .55f, .85f, .25f, .25f, .66f, 0, 0},
                 {0, 0, 2, .55f, .18f, .05f, .30f, .45f, .10f, .05f, .55f, 2, 2}}},
    {"BUNKER", {{2, 2, 0, .26f, .55f, .60f, .55f, .70f, .60f, .00f, .78f, 0, 0},
                {2, 2, 1, .50f, .28f, .35f, .62f, .55f, .40f, .30f, .55f, 4, 4},
                {1, 1, 1, .45f, .30f, .45f, .50f, .70f, .30f, .40f, .60f, 0, 0},
                {1, 0, 2, .55f, .25f, .40f, .55f, .50f, .25f, .20f, .50f, 3, 3}}},
    {"GLASS", {{1, 0, 0, .34f, .40f, .45f, .25f, .85f, .10f, .00f, .78f, 4, 2},
               {1, 1, 0, .58f, .30f, .30f, .45f, .80f, .10f, .35f, .55f, 4, 6},
               {2, 1, 0, .55f, .55f, .30f, .70f, .90f, .05f, .40f, .60f, 0, 0},
               {1, 1, 2, .62f, .35f, .55f, .50f, .40f, .05f, .30f, .45f, 3, 4}}},
    {"RUST", {{0, 2, 0, .28f, .50f, .65f, .65f, .65f, .55f, .00f, .76f, 4, 2},
              {0, 1, 0, .45f, .25f, .45f, .55f, .60f, .45f, .15f, .58f, 0, 0},
              {0, 2, 1, .48f, .30f, .35f, .50f, .65f, .40f, .20f, .62f, 0, 0},
              {2, 2, 2, .45f, .30f, .10f, .55f, .30f, .30f, .00f, .55f, 0, 0}}},
    {"DRONE FIELD", {{0, 0, 0, .25f, 1.0f, .00f, .45f, .55f, .25f, .20f, .55f, 4, 4},
                     {2, 0, 0, .40f, 1.0f, .00f, .30f, .45f, .20f, .30f, .40f, 4, 6},
                     {2, 1, 0, .50f, .60f, .40f, .60f, .70f, .10f, .40f, .55f, 0, 0},
                     {0, 2, 2, .60f, .20f, .00f, .30f, .50f, .05f, .30f, .45f, 0, 0}}},
};
const int NFACTORY_KITS = (int)(sizeof FACTORY_KITS / sizeof FACTORY_KITS[0]);

void applyKit(const Kit &k, float *par)
{
    for (int v = 0; v < NVOICE; ++v)
        for (int i = 0; i < NVK; ++i) {
            const int p = vp(v, i);
            const int st = paramDef(p).steps;
            par[p] = st > 1 ? valueOf(p, (int)(k.v[v][i] + 0.5f)) : k.v[v][i];
        }
}

namespace
{
struct PatDef {
    const char *name;
    const char *tr[NVOICE];
    uint8_t shuffle;
    uint8_t groove;
};
const PatDef PATS[] = {
    {"STORM", {"x...x...x...x...", "..x...x..x....x.", "....x.......x...", "x.x.x.x.x.x.x.x."}, 0, GR_A},
    {"HAMMER", {"x..x..x...x..x..", "....x.......x..x", "....x..2....x...", "..x...x...x...x."}, 3, GR_B},
    {"RAIN", {"x.......x.......", "..h...x...h...x.", "....x.......x.?.", "x3x.x.x3x.x.x.x?"}, 5, GR_RND},
    {"POLY", {"x..x..x..x..x.", "x....x....", "....x...", "x.xx.x.xx.x."}, 0, GR_C},
};
} // namespace

void loadFactoryPatterns(Pattern *p)
{
    for (int i = 0; i < NPATTERN; ++i)
        p[i].clear();
    int n = (int)(sizeof PATS / sizeof PATS[0]);
    for (int i = 0; i < n; ++i) {
        Pattern &q = p[i];
        for (int t = 0; t < NVOICE; ++t) {
            q.setTrack(t, PATS[i].tr[t]);
            q.t[t].shuffle = PATS[i].shuffle;
            q.t[t].groove = PATS[i].groove;
        }
        std::snprintf(q.name, sizeof q.name, "%s", PATS[i].name);
    }
    /* HAMMER: the hats twice as fast, a lock opening the filter on two steps */
    p[1].t[3].speed = 6;
    p[1].s[3][6].lock[4] = Step::enc(0.15f);
    p[1].s[3][14].lock[1] = Step::enc(0.45f);
    /* RAIN: the kick's tune walking down over the bar (recorded motion) */
    for (int s = 0; s < NSTEP; ++s)
        p[2].s[0][s].lock[0] = Step::enc(0.34f - 0.01f * (float)s);
    p[2].t[3].dir = DIR_PP;
}
} // namespace pk
