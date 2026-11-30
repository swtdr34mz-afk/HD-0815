/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* A pattern, as the Perkons keeps one: four tracks of 16 steps. Each step on or off, its ratchets (x1..x5), its odds
 * (1/2 1/3 1/4 1/8 2/3 3/4 4/5 7/8 of the passes) or its probability (10 / 25 / 50 / 90 %) - one or the other -, and
 * its parameter locks (any of the voice's eight knobs, held for that step; recorded knob movements land here too).
 * Each track: its last step (LAST), its speed (the master clock divided or multiplied), its play mode (forward,
 * backward, ping-pong, random), its shuffle (0..15) and its groove (A, B, C, RND: small level changes). The master
 * length (1..64 sixteenths): after it every track starts again, and the next pattern of a chain comes. */
#pragma once
#include <cstdint>
#include "Params.h"

namespace pk
{
constexpr int NSTEP = 16;
enum Dir : uint8_t { DIR_FWD, DIR_BWD, DIR_PP, DIR_RND, NDIR };
constexpr int NSPEED = 9, SPEED_ONE = 4;
extern const float SPEED[NSPEED];                /* 1/4 1/3 1/2 3/4 1 4/3 2 3 4 */
extern const char *const SPEED_NAME[NSPEED];
extern const char *const DIR_NAME[NDIR];
constexpr int NODDS = 13;                        /* 0 always; 1..8 the odds; 9..12 the probabilities */
extern const char *const ODDS_NAME[NODDS];
enum Groove : uint8_t { GR_OFF, GR_A, GR_B, GR_C, GR_RND, NGROOVE };
extern const char *const GROOVE_NAME[NGROOVE];

struct Step {
    bool on = false;
    uint8_t rat = 1;               /* the ratchets, 1..5 */
    uint8_t odds = 0;              /* 0..12 */
    uint8_t lock[NKNOB] = {};      /* 0: not locked; 1..255: the knob at (x - 1) / 254 */
    bool hasLock() const
    {
        for (uint8_t l : lock)
            if (l)
                return true;
        return false;
    }
    static uint8_t enc(float v)
    {
        v = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
        return (uint8_t)(1 + (int)(v * 254.0f + 0.5f));
    }
    static float dec(uint8_t x) { return (float)(x - 1) / 254.0f; }
};

struct Track {
    uint8_t last = 16;             /* 1..16 */
    uint8_t speed = SPEED_ONE;
    uint8_t dir = DIR_FWD;
    uint8_t shuffle = 0;           /* 0..15 */
    uint8_t groove = GR_OFF;
};

struct Pattern {
    Step s[NVOICE][NSTEP];
    Track t[NVOICE];
    uint8_t master = 16;           /* 1..64 sixteenths */
    char name[20] = {};
    Pattern() { clear(); }
    void clear()
    {
        for (auto &tr : s)
            for (auto &x : tr)
                x = Step();
        for (auto &tr : t)
            tr = Track();
        master = 16;
        name[0] = 0;
    }
    bool empty() const
    {
        for (auto &tr : s)
            for (auto &x : tr)
                if (x.on)
                    return false;
        return true;
    }
    /* a track as text: '.' rest, 'x' a hit, '2'..'5' ratchets, '?' 50 %, 'h' 1/2 of the passes, 'q' 1/4; its
     * length (LAST) the text's */
    void setTrack(int track, const char *txt);
};
} // namespace pk
