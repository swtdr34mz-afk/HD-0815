/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
#include "Params.h"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pk
{
const char *const VOICE_NAME[NVOICE] = {"THUNDER", "RUMBLE", "CRACK", "HISS"};
const int VOICE_NOTE[NVOICE] = {36, 37, 38, 39};
const int VOICE_GM[NVOICE] = {36, 38, 42, 46};
const char *const KNOB_NAME[NKNOB] = {"PITCH", "DECAY", "SHAPE A", "SHAPE B", "TONE", "DIRT", "ECHO", "LEVEL"};
const char *const LFO_WAVE_NAME[7] = {"SINE", "RAMP", "TRI", "PULSE", "2xDECAY", "SAW", "RANDOM"};

/* the engines: voice 1 the kicks, 2 drums/toms/synth, 3 snares/claps/toms, 4 noise, hats, metal */
const char *const ALGO_NAME[NVOICE][3] = {
    {"FOLDER", "WAVES", "BOOM"},
    {"FOLDER", "WAVES", "FM"},
    {"SNAP", "SLAP", "STRING"},
    {"HISS", "METAL", "TAPE"},
};
const char *const MODE_NAME[NVOICE][3][3] = {
    {{"CLEAN", "NOISE", "PULSE"}, {"TABLE 1", "TABLE 2", "TABLE 3"}, {"PURE", "FM", "GROWL"}},
    {{"CLEAN", "NOISE", "PULSE"}, {"TABLE 1", "TABLE 2", "TABLE 3"}, {"SINE", "TRI", "SQUARE"}},
    {{"BRIGHT", "DARK", "METAL"}, {"SLAP x2", "SLAP x3", "SLAP x4"}, {"FM TOM", "PLUCK", "NOISE PLUCK"}},
    {{"WHITE", "PULSE STACK", "ROOM"}, {"RING", "FM BELL", "CLUSTER"}, {"SET 1", "SET 2", "SET 3"}},
};
const char *const P1_NAME[NVOICE][3] = {
    {"PITCH ENV", "PITCH ENV", "PITCH ENV"},
    {"PITCH ENV", "PITCH ENV", "PITCH ENV"},
    {"NOISE DECAY", "SPREAD", "FM / DAMP"},
    {"ATTACK", "INHARM", "START"},
};
const char *const P2_NAME[NVOICE][3] = {
    {"FOLD", "SURF", "TONE"},
    {"FOLD", "SURF", "MOD FREQ"},
    {"TONE", "COLOR", "BODY"},
    {"RESONANCE", "BRIGHT", "CRUNCH"},
};

namespace
{
const char *const C_ALGO[] = {"1", "2", "3"};
const char *const C_FLAV[] = {"A", "B", "C"};
const char *const C_VCF[] = {"LP", "BP", "HP"};

struct Table {
    ParamDef d[NPARAM];
    Table()
    {
        static const char *const vid[NVK] = {"algo", "mode", "vcf", "tune", "decay", "p1", "p2", "cutoff",
                                             "drive", "send", "level", "moddst", "modamt"};
        static const char *const vnm[NVK] = {"Engine", "Flavor", "Filter", "Pitch", "Decay", "Shape A", "Shape B",
                                             "Tone", "Dirt", "Echo", "Level", "Wobble To", "Wobble Depth"};
        static const char *const vlb[NVK] = {"ENGINE", "FLAVOR", "FILTER", "PITCH", "DECAY", "SHAPE A", "SHAPE B",
                                             "TONE", "DIRT", "ECHO", "LEVEL", "WOBBLE TO", "WOBBLE DEPTH"};
        /* the starting kit: a kick, a low drum, a snare, a hat */
        static const float tune[NVOICE] = {0.30f, 0.45f, 0.50f, 0.60f};
        static const float dec[NVOICE] = {0.45f, 0.35f, 0.35f, 0.25f};
        static const float cut[NVOICE] = {0.85f, 0.85f, 0.90f, 0.60f};   /* (the hats' HP: low is open) */
        static const float vcf[NVOICE] = {0.0f, 0.0f, 0.0f, 1.0f};   /* the hats through the HP */
        for (int v = 0; v < NVOICE; ++v)
            for (int k = 0; k < NVK; ++k) {
                ParamDef &p = d[vp(v, k)];
                std::snprintf(p.id, sizeof p.id, "v%d_%s", v + 1, vid[k]);
                static const char *const LN[NVOICE] = {"Thunder", "Rumble", "Crack", "Hiss"};
                std::snprintf(p.name, sizeof p.name, "%d %s %s", v + 1, LN[v], vnm[k]);
                std::snprintf(p.label, sizeof p.label, "%s", vlb[k]);
                p.kind = K_PCT, p.steps = 0, p.choices = nullptr, p.def = 0.5f;
                switch (k) {
                case VK_ALGO: p.kind = K_CHOICE, p.steps = 3, p.choices = C_ALGO, p.def = 0.0f; break;
                case VK_MODE: p.kind = K_CHOICE, p.steps = 3, p.choices = C_FLAV, p.def = 0.0f; break;
                case VK_VCF: p.kind = K_CHOICE, p.steps = 3, p.choices = C_VCF, p.def = vcf[v]; break;
                case VK_TUNE: p.kind = K_TUNE, p.def = tune[v]; break;
                case VK_DECAY: p.def = dec[v]; break;
                case VK_P1: p.def = v == 3 ? 0.0f : 0.45f; break;
                case VK_P2: p.def = 0.25f; break;
                case VK_CUTOFF: p.def = cut[v]; break;
                case VK_DRIVE: p.def = 0.15f; break;
                case VK_SEND: p.def = 0.0f; break;
                case VK_LEVEL: p.def = 0.75f; break;
                case VK_MODDST: p.kind = K_DEST, p.steps = 1 + NKNOB, p.def = 0.0f; break;
                case VK_MODAMT: p.kind = K_MODPCT, p.steps = 9, p.def = 0.0f; break;
                default: break;
                }
            }
        auto m = [&](int i, const char *id, const char *nm, const char *lb, float def, Kind kd, int st = 0,
                     const char *const *ch = nullptr) {
            ParamDef &p = d[i];
            std::snprintf(p.id, sizeof p.id, "%s", id);
            std::snprintf(p.name, sizeof p.name, "%s", nm);
            std::snprintf(p.label, sizeof p.label, "%s", lb);
            p.def = def, p.kind = kd, p.steps = st, p.choices = ch;
        };
        m(P_DLY_TIME, "dly_time", "Echo Time", "TIME", 0.45f, K_MS);
        m(P_DLY_FB, "dly_fb", "Echo Repeats", "REPEATS", 0.35f, K_PCT);
        m(P_DLY_SYNC, "dly_sync", "Echo Sync", "SYNC", 0.0f, K_ONOFF, 2);
        m(P_LFO_RATE, "lfo_rate", "Wobble Rate", "RATE", 0.40f, K_HZ);
        m(P_LFO_WAVE, "lfo_wave", "Wobble Shape", "SHAPE", 0.0f, K_CHOICE, 7, LFO_WAVE_NAME);
        m(P_LFO_SYNC, "lfo_sync", "Wobble Sync", "SYNC", 0.0f, K_ONOFF, 2);
        m(P_MODLVL, "modlvl", "Wobble Depth", "DEPTH", 1.0f, K_PCT);
        m(P_CO_THRESH, "co_thresh", "Squash Threshold", "THRESH", 0.70f, K_PCT);
        m(P_CO_RELEASE, "co_release", "Squash Release", "RELEASE", 0.40f, K_PCT);
        m(P_CO_AMOUNT, "co_amount", "Squash Amount", "AMOUNT", 0.0f, K_PCT);
        m(P_CO_GAIN, "co_gain", "Squash Makeup", "MAKEUP", 0.0f, K_PCT);
        m(P_VOLUME, "volume", "Master Volume", "VOLUME", 0.7071f, K_DB);
        m(P_TEMPO, "tempo", "Tempo (internal)", "TEMPO", (125.0f - 20.0f) / 400.0f, K_BPM);
        m(P_PATTERN, "pattern", "Pattern", "PATTERN", 0.0f, K_PATTERN, NPATTERN);
    }
};
const Table &table()
{
    static const Table t;
    return t;
}
} // namespace

const ParamDef &paramDef(int p) { return table().d[p]; }

void paramText(int p, float v, char *out, int n)
{
    const ParamDef &d = paramDef(p);
    switch (d.kind) {
    case K_PCT: std::snprintf(out, (size_t)n, "%d", (int)std::lround(v * 100.0f)); break;
    case K_TUNE: std::snprintf(out, (size_t)n, "%d", (int)std::lround(v * 100.0f)); break;
    case K_ONOFF: std::snprintf(out, (size_t)n, "%s", v >= 0.5f ? "ON" : "OFF"); break;
    case K_CHOICE: {
        int s = stepOf(p, v);
        if (p < P_VOICES_END) {
            int voice = p / NVK, k = p % NVK;
            if (k == VK_ALGO) {
                std::snprintf(out, (size_t)n, "%s", ALGO_NAME[voice][s]);
                break;
            }
        }
        std::snprintf(out, (size_t)n, "%s", d.choices[s]);
        break;
    }
    case K_DEST: {
        int s = stepOf(p, v);
        std::snprintf(out, (size_t)n, "%s", s == 0 ? "OFF" : KNOB_NAME[s - 1]);
        break;
    }
    case K_MODPCT: std::snprintf(out, (size_t)n, "%d%%", stepOf(p, v) * 10); break;
    case K_BPM: std::snprintf(out, (size_t)n, "%.1f BPM", bpmOf(v)); break;
    case K_PATTERN: {
        int i = stepOf(p, v);
        std::snprintf(out, (size_t)n, "%c%02d", 'A' + i / 16, i % 16 + 1);
        break;
    }
    case K_HZ: std::snprintf(out, (size_t)n, "%.2f Hz", 0.1 * std::pow(200.0, (double)v)); break;
    case K_MS: std::snprintf(out, (size_t)n, "%d ms", (int)std::lround(20.0 * std::pow(60.0, (double)v))); break;
    case K_DB: {
        float g = v * v * 2.0f;
        if (g < 1e-4f)
            std::snprintf(out, (size_t)n, "-inf dB");
        else
            std::snprintf(out, (size_t)n, "%+.1f dB", 20.0f * std::log10(g));
        break;
    }
    }
}
} // namespace pk
