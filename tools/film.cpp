/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* The teaser, filmed by the plugin itself: 16 bars at 128 BPM (30 seconds), the panel played as a player would - a
 * drone out of the dark, the kick, the slap, ratchets and odds, the BBD delay singing, a breakdown, the drop with the
 * drive torn open - every frame of the panel drawn as the plugin draws it (the light changing with the music), and
 * its sound. tools/edit_teaser.py cuts it.
 *   Hd0815Film OUTDIR [scale]     -> OUTDIR/f00000.jpg ..., OUTDIR/audio.wav, OUTDIR/meters.csv */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ui/Art.h"
#include <cmath>

using namespace pk;

namespace
{
constexpr double BPM = 128.0, FPS = 30.0, SR = 48000.0;
constexpr int BARS = 16;
constexpr int SPF = (int)(SR / FPS);

float sstep(float a, float b, float x)
{
    float t = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}
float swell(float t, float from, float to)
{
    float u = t < 0.6f ? sstep(0.0f, 0.6f, t) : 1.0f - sstep(0.6f, 1.0f, t);
    return from + (to - from) * u;
}
Pattern make(std::initializer_list<std::pair<int, const char *>> tracks)
{
    Pattern p;
    for (auto &t : tracks)
        p.setTrack(t.first, t.second);
    return p;
}
void writeWav(const juce::File &f, const juce::AudioBuffer<float> &b)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os(new juce::FileOutputStream(f));
    auto opts = juce::AudioFormatWriterOptions{}.withSampleRate(SR).withNumChannels(2).withBitsPerSample(24);
    auto w = wav.createWriterFor(os, opts);
    w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples());
}
} // namespace

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "film");
    const float scale = argc > 2 ? (float)std::atof(argv[2]) : 3.0f;
    out.createDirectory();

    Hd0815Processor proc;
    proc.setPlayConfigDetails(0, 2, SR, SPF);
    proc.prepareToPlay(SR, SPF);
    auto set = [&](int p, float v) { proc.param(p)->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, v)); };
    auto setStep = [&](int p, int s) { set(p, valueOf(p, s)); };
    auto V = [](int v, int k) { return vp(v, k); };

    /* ---- the patterns (slots 48.., out of the way of the factory ones) */
    const char *K = "x...x...x...x...", *HH = "x.x.x.x.x.x.x.x.";
    enum { P_DRONE, P_KICK, P_GROOVE, P_RAT, P_DUB, P_BREAK, P_RISE, P_DROP, P_DROP2, P_END, NP };
    const int B = 48;
    auto put = [&](int i, const Pattern &p) { proc.setPattern(B + i, p); };
    put(P_DRONE, make({{3, "....x.......x..."}}));
    put(P_KICK, make({{0, K}, {3, "..x...x...x...x."}}));
    put(P_GROOVE, make({{0, K}, {1, "..x..x....x..x.x"}, {2, "....x.......x..."}, {3, HH}}));
    put(P_RAT, make({{0, K}, {1, "..x..x....x..x.x"}, {2, "....x...4...x.35"}, {3, "x2x.x3x.x2x?x4x?"}}));
    put(P_DUB, make({{0, K}, {1, "..x....x..x....."}, {2, "....x.......x..."}, {3, "x?x?x?x?x?x?x?x?"}}));
    put(P_BREAK, make({{1, "x..............."}, {2, "....x.......x..."}, {3, "x.x?x.x?x.x?x.x?"}}));
    put(P_RISE, make({{1, "x...x...x...x..."}, {2, "x.x.x.x.x2x2x3x5"}, {3, "x2x2x2x2x3x3x4x5"}}));
    put(P_DROP, make({{0, "x...x...x...x.xx"}, {1, "..x..x..x..x..x."}, {2, "....x..2....x..x"}, {3, "x2x.x3x.x2x.x4x."}}));
    put(P_DROP2, make({{0, "x..xx...x..xx.x."}, {1, "x.xx.x.xx.x.xx.x"}, {2, "....x..3....x.55"}, {3, "x3x2x3x2x4x2x3x5"}}));
    put(P_END, make({{0, "x..............."}, {1, "x..............."}}));
    {
        /* the polymeter in the groove: the toms' row runs 12 steps, the hats ping-pong */
        Pattern p = proc.patternCopy(B + P_GROOVE);
        p.t[1].last = 12;
        p.t[3].dir = DIR_PP;
        put(P_GROOVE, p);
    }
    const int PAT[BARS] = {P_DRONE, P_DRONE, P_KICK, P_KICK, P_GROOVE, P_GROOVE, P_RAT, P_RAT,
                           P_DUB, P_DUB, P_BREAK, P_RISE, P_DROP, P_DROP2, P_DROP2, P_END};

    /* ---- the sound: THUNDER, made darker and bigger */
    proc.setCurrentProgram(0);
    set(P_TEMPO, bpmToValue((float)BPM));
    set(P_PATTERN, valueOf(P_PATTERN, B + PAT[0]));
    set(P_VOLUME, 0.74f);
    set(P_CO_AMOUNT, 0.35f);
    set(P_CO_GAIN, 0.18f);
    set(P_CO_THRESH, 0.55f);
    set(P_DLY_SYNC, 1.0f);
    set(P_DLY_TIME, 0.75f);          /* 3/8 */
    set(P_DLY_FB, 0.45f);
    /* voice 1: the fold kick (noise transient) */
    setStep(V(0, VK_ALGO), 0), setStep(V(0, VK_MODE), 1), setStep(V(0, VK_VCF), 0);
    set(V(0, VK_TUNE), 0.28f), set(V(0, VK_DECAY), 0.42f), set(V(0, VK_P1), 0.6f), set(V(0, VK_P2), 0.22f);
    set(V(0, VK_CUTOFF), 0.82f), set(V(0, VK_DRIVE), 0.3f), set(V(0, VK_SEND), 0.0f), set(V(0, VK_LEVEL), 0.86f);
    /* voice 2: the complex drum - first a drone (DECAY full, the LFO on PARAM 2), then low toms */
    setStep(V(1, VK_ALGO), 2), setStep(V(1, VK_MODE), 0), setStep(V(1, VK_VCF), 0);
    set(V(1, VK_TUNE), 0.18f), set(V(1, VK_DECAY), 1.0f), set(V(1, VK_P1), 0.2f), set(V(1, VK_P2), 0.3f);
    set(V(1, VK_CUTOFF), 0.25f), set(V(1, VK_DRIVE), 0.35f), set(V(1, VK_SEND), 0.25f), set(V(1, VK_LEVEL), 0.6f);
    setStep(V(1, VK_MODDST), 4), setStep(V(1, VK_MODAMT), 5);
    set(P_LFO_SYNC, 1.0f), set(P_LFO_RATE, 0.32f), setStep(P_LFO_WAVE, 2);
    /* voice 3: the slap */
    setStep(V(2, VK_ALGO), 1), setStep(V(2, VK_MODE), 1), setStep(V(2, VK_VCF), 1);
    set(V(2, VK_TUNE), 0.55f), set(V(2, VK_DECAY), 0.32f), set(V(2, VK_P1), 0.45f), set(V(2, VK_P2), 0.5f);
    set(V(2, VK_CUTOFF), 0.78f), set(V(2, VK_DRIVE), 0.25f), set(V(2, VK_SEND), 0.15f), set(V(2, VK_LEVEL), 0.72f);
    /* voice 4: the noise hat */
    setStep(V(3, VK_ALGO), 0), setStep(V(3, VK_MODE), 0), setStep(V(3, VK_VCF), 2);
    set(V(3, VK_TUNE), 0.62f), set(V(3, VK_DECAY), 0.16f), set(V(3, VK_P1), 0.0f), set(V(3, VK_P2), 0.35f);
    set(V(3, VK_CUTOFF), 0.66f), set(V(3, VK_DRIVE), 0.1f), set(V(3, VK_SEND), 0.05f), set(V(3, VK_LEVEL), 0.42f);
    proc.uiScaleSet = true;

    art::setHQ(true);
    art::setLight(art::scene(4));                      /* NIGHT: out of the dark */
    std::unique_ptr<juce::AudioProcessorEditor> ed(proc.createEditor());
    auto &panel = dynamic_cast<Hd0815Editor *>(ed.get())->getPanel();
    art::setLight(art::scene(4));
    panel.lightChanged(true);
    int lightNow = 4;
    auto light = [&](int s) {
        if (s == lightNow)
            return;
        lightNow = s;
        art::setLight(art::scene(s));
        panel.lightChanged(true);
    };
    int fnLit = hdui::Panel::F_NONE;
    auto fn = [&](int want) {
        if (fnLit == want)
            return;
        if (fnLit != hdui::Panel::F_NONE)
            panel.fnClicked(fnLit);                    /* the lit one off */
        if (want != hdui::Panel::F_NONE)
            panel.fnClicked(want);
        fnLit = want;
    };

    const int frames = (int)std::lround(BARS * 4.0 * 60.0 / BPM * FPS);
    juce::AudioBuffer<float> all(2, frames * SPF), blk(2, SPF);
    juce::FileOutputStream meters(out.getChildFile("meters.csv"));
    meters.setPosition(0);
    meters.truncate();
    meters << "frame,beat,v1,v2,v3,v4,gr\n";
    juce::JPEGImageFormat jpg;
    jpg.setQuality(0.92f);
    const int IW = (int)std::lround(hdui::Panel::W * scale), IH = (int)std::lround(hdui::Panel::H * scale);

    proc.setInternalPlay(true);
    for (int f = 0; f < frames; f++) {
        const double beat = f * BPM / 60.0 / FPS;
        const int bar = juce::jlimit(0, BARS - 1, (int)(beat / 4.0));
        const float t = (float)(beat / 4.0 - bar);
        set(P_PATTERN, valueOf(P_PATTERN, B + (t > 0.1f ? PAT[juce::jmin(BARS - 1, bar + 1)] : PAT[bar])));

        switch (bar) {
        case 0: set(V(1, VK_CUTOFF), 0.22f + 0.25f * t); set(V(3, VK_CUTOFF), 0.66f); break;
        case 1: set(V(1, VK_CUTOFF), 0.47f + 0.2f * t); set(V(1, VK_P1), swell(t, 0.2f, 0.7f)); break;
        case 2:
            light(0);
            set(V(1, VK_DECAY), 1.0f);
            set(V(0, VK_P2), 0.22f + 0.4f * sstep(0.0f, 1.0f, t));
            break;
        case 3: set(V(0, VK_P2), swell(t, 0.62f, 0.3f)); set(V(1, VK_LEVEL), 0.6f - 0.3f * t); break;
        case 4:
            /* the drone becomes the toms */
            set(V(1, VK_DECAY), 0.3f), set(V(1, VK_TUNE), 0.3f), set(V(1, VK_CUTOFF), 0.6f), set(V(1, VK_LEVEL), 0.62f);
            setStep(V(1, VK_MODDST), 0);
            set(V(2, VK_P2), swell(t, 0.5f, 0.85f));
            break;
        case 5: set(V(1, VK_P2), swell(t, 0.3f, 0.75f)); setStep(V(2, VK_MODE), t > 0.5f ? 2 : 1); break;
        case 6: fn(hdui::Panel::F_RATCHET); set(V(3, VK_CUTOFF), 0.66f - 0.25f * t); break;
        case 7: fn(hdui::Panel::F_ODDS1); set(V(3, VK_P2), swell(t, 0.35f, 0.85f)); break;
        case 8:
            /* dub: the BBD delay on the slap, its feedback rising */
            fn(hdui::Panel::F_NONE);
            set(V(2, VK_SEND), 0.15f + 0.6f * sstep(0.0f, 0.5f, t));
            set(P_DLY_FB, 0.45f + 0.3f * t);
            break;
        case 9: set(P_DLY_FB, 0.75f + 0.15f * t); set(V(1, VK_SEND), 0.5f); break;
        case 10:
            /* the breakdown: the kick out, the delay singing, the metal */
            light(2);
            set(P_DLY_FB, 0.92f);
            setStep(V(3, VK_ALGO), 1), setStep(V(3, VK_MODE), 1);
            set(V(3, VK_DECAY), 0.5f), set(V(3, VK_CUTOFF), 0.35f), set(V(3, VK_LEVEL), 0.36f), set(V(3, VK_SEND), 0.45f);
            set(V(1, VK_TUNE), 0.22f + 0.15f * t);
            break;
        case 11:
            /* the rise: the slap's ratchets faster, the filter opening, the delay time sweeping */
            set(P_DLY_TIME, 0.75f - 0.55f * t);
            set(V(2, VK_CUTOFF), 0.6f + 0.35f * t);
            set(V(3, VK_P1), t);
            set(P_DLY_FB, 0.92f - 0.4f * sstep(0.8f, 1.0f, t));
            break;
        case 12:
            /* THE DROP: the stage light, the drive torn open, the compressor pumping */
            light(3);
            setStep(V(3, VK_ALGO), 0), setStep(V(3, VK_MODE), 1);
            set(V(3, VK_DECAY), 0.18f), set(V(3, VK_CUTOFF), 0.6f), set(V(3, VK_LEVEL), 0.4f), set(V(3, VK_SEND), 0.05f), set(V(3, VK_P1), 0.0f);
            set(P_DLY_TIME, 0.75f), set(P_DLY_FB, 0.4f);
            set(V(2, VK_SEND), 0.2f);
            set(V(0, VK_DRIVE), 0.75f), set(V(0, VK_DECAY), 0.55f), set(V(0, VK_P1), 0.75f);
            set(V(1, VK_DRIVE), 0.7f);
            set(P_CO_AMOUNT, 0.6f), set(P_CO_GAIN, 0.3f), set(P_CO_THRESH, 0.4f);
            break;
        case 13: set(V(0, VK_P2), swell(t, 0.25f, 0.8f)); set(V(1, VK_P2), swell(t, 0.4f, 0.9f)); break;
        case 14: set(V(2, VK_TUNE), swell(t, 0.55f, 0.8f)); set(V(0, VK_CUTOFF), swell(t, 0.82f, 0.4f)); break;
        case 15:
            set(V(0, VK_DECAY), 0.85f);
            set(V(1, VK_DECAY), 0.8f);
            set(V(2, VK_SEND), 0.6f), set(P_DLY_FB, 0.7f);
            break;
        default: break;
        }

        blk.clear();
        juce::MidiBuffer m;
        proc.processBlock(blk, m);
        for (int c = 0; c < 2; c++)
            all.copyFrom(c, f * SPF, blk, c, 0, SPF);

        panel.poll();
        juce::Image img(juce::Image::RGB, IW, IH, true);
        {
            juce::Graphics g(img);
            g.addTransform(juce::AffineTransform::scale(scale));
            panel.paintEntireComponent(g, true);
        }
        juce::File jf = out.getChildFile(juce::String::formatted("f%05d.jpg", f));
        jf.deleteFile();
        {
            juce::FileOutputStream os(jf);
            jpg.writeImageToStream(img, os);
        }
        meters << f << "," << juce::String(beat, 4);
        for (int i = 0; i < NVOICE; i++)
            meters << "," << juce::String(proc.meter[i].load(), 4);
        meters << "," << juce::String(proc.reduction.load(), 3) << "\n";
        if (f % 90 == 0)
            std::printf("frame %d / %d (bar %d)\n", f, frames, bar), std::fflush(stdout);
    }
    meters.flush();
    writeWav(out.getChildFile("audio.wav"), all);
    std::printf("%d frames, %.1f s\n", frames, frames / FPS);
    return 0;
}
