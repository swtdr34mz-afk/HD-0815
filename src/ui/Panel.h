/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* The panel: the Perkons' layout with its colours turned round - a light grey powder coat with black print, dark
 * anodized cheeks. Four voices side by side (each: its output LED, a readout of its engine, ALGO / MODE / VCF switches,
 * eight knobs), the master section at the right (TEMPO, the display, VOLUME; the BBD delay, the LFO, the compressor),
 * and the sequencer under them: four rows of 16 step keys, one row per voice, a tap key at each row's end; the
 * transport and the function buttons at the left. The static parts are one picture, made again only when the size
 * changes; the parts that move are their own components above it.
 *
 * Playing it: a step key sets / clears its step. A double click on a step: its LOCK - the voice's knobs then write
 * into that step (it blinks; a click on it again, or on any key, ends it). The function buttons light and change what
 * the step keys do: LAST (a row's last step; SHIFT + LAST: the master length), SPEED (steps 1..9: /4 .. x4), SHUFFLE
 * (steps 1..16), GROOVE (steps 12..16: OFF A B C RND), DIR (steps 1..4), RATCHET / ODDS 1 / ODDS 2 / PROB (a click on a
 * step steps its value), CLEAR (a step, a row with its tap key; SHIFT + CLEAR: the whole pattern), MOD (steps 1..8 the
 * LFO's destination in that voice, 9..16 its depth), PATTERN (the 64 slots; SHIFT + a slot: added to the chain;
 * SHIFT + PATTERN: the chain cleared). The tap keys play their voice (REC: recorded); SHIFT + tap key: mute. REC while
 * playing also records knob movements into the steps. SHIFT + a voice knob: the same knob on all four voices. PLAY
 * starts / stops (SHIFT + PLAY: follow the host or not), RESET back to the start (SHIFT + RESET: tap tempo). A right
 * click on any knob or switch opens the host's menu for it (MIDI learn, automation); it never changes a value. */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../PluginProcessor.h"
#include "../SectionZoom.h"

namespace hdui
{
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1680, H = 850;
    explicit Panel(Hd0815Processor &);
    ~Panel() override;
    void paint(juce::Graphics &) override;
    void poll();
    void paintOverChildren(juce::Graphics &) override;
    void lightChanged(bool render);   /* (render: the lamp's place or hardness changed - the face made again) */
    std::vector<szoom::Section> zoomSections() const;
    szoom::Sharp sharp;

    struct Knob;
    struct Switch;
    struct Btn;
    struct Key;
    struct Led;
    struct Display;
    struct Readout;
    /* (the tooltips: a knob's or switch's parameter, or null) */
    static juce::AudioProcessorParameter *paramOf(juce::Component &);

    enum Fn { F_NONE, F_LAST, F_SPEED, F_SHUFFLE, F_GROOVE, F_DIR, F_RATCHET, F_ODDS1, F_ODDS2, F_PROB, F_CLEAR, F_MOD,
              F_PATTERN, NFN };
    int function() const { return fn; }
    /* (for the snapshot tool) */
    void stepClicked(int row, int step) { stepPressed(row, step); }
    void stepDoubleClicked(int row, int step) { stepDouble(row, step); }
    void fnClicked(int f) { fnPressed(f); }
    void setShift(bool s) { shift = s; }
    int lockVoice() const { return lockV; }

private:
    Hd0815Processor &proc;
    juce::Image bg;
    float bgScale = 0.0f;
    std::vector<std::unique_ptr<juce::Component>> parts;
    swtd::stems::Key stems{proc, proc};
    std::unique_ptr<swtd::drag::Key> dragWav, dragMidi;   /* the pattern dragged out into the DAW */
    std::vector<Knob *> knobs;
    std::vector<Switch *> switches;
    std::vector<Btn *> buttons;
    std::vector<Key *> steps;            /* 4 x 16, row by row */
    std::vector<Key *> taps;             /* the tap keys */
    std::vector<Key *> transport;        /* SHIFT, PLAY, REC, RESET */
    std::vector<Led *> leds;
    std::vector<Readout *> readouts;
    Display *display = nullptr;

    int fn = F_NONE;
    bool shift = false, masterLast = false;
    int lockV = -1, lockS = -1;          /* the step whose locks the knobs write */
    juce::String msg;
    juce::uint32 msgUntil = 0, lastTrig[pk::NVOICE] = {}, flashUntil[pk::NVOICE] = {};
    std::vector<double> tapTimes;
    pk::Pattern snap;

    int shownPattern() const;
    void setPatternParam(int n);
    void editPattern(const std::function<void(pk::Pattern &)> &f);
    void say(const juce::String &s, int ms = 1100);
    void tapTempo();
    void fnPressed(int f);
    void stepPressed(int row, int step);
    void stepDouble(int row, int step);
    void tapPressed(int row);
    float stepLit(int row, int step) const;
    /* the knobs' lock (the step being locked): its value for voice v's knob k, or -1 */
    float lockValue(int v, int k) const;
    void writeLock(int v, int k, float val);

    void build();
    void paintFace(juce::Graphics &g, float density);
    void timerCallback() override { poll(); }

    template <typename T, typename... A> T *add(A &&...a)
    {
        auto p = std::make_unique<T>(std::forward<A>(a)...);
        T *raw = p.get();
        addAndMakeVisible(*raw);
        parts.push_back(std::move(p));
        return raw;
    }
};

juce::Font font(float size, bool bold = false);
} // namespace hdui
