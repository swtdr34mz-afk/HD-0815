/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* HD-0815 as a plugin (VST3, AU on the Mac, LV2 on Linux) and a standalone app: the engine (dsp/Engine.h), its
 * parameters for the host, the 64 patterns (with their locks) and the chain saved with the project. MIDI in: notes
 * 36..39 play voices 1..4 (velocity: their level); CC 74 moves every CUTOFF around its knob. The sequencer runs on the
 * host's transport; with the host stopped (and in the standalone app) on its own clock, from the panel's PLAY.
 * Outputs: the main mix, and each voice on its own (four more outputs, off until the host turns them on). */
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "Engine.h"
#include "SwtdDrag.h"
#include "SwtdLink.h"
#include "../common/SwtdUndo.h"
#include "../common/SwtdStems.h"

class Hd0815Processor : public juce::AudioProcessor, public swtd::stems::Host
{
public:
    /* STEMS: every track as its own WAV, and the mix (common/SwtdStems.h) */
    swtd::stems::Job stemJob() override;
    void stemSetup(juce::AudioProcessor &copy, bool split) override;
    Hd0815Processor();
    ~Hd0815Processor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "HD-0815"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    /* the kits (the DAW's programs): the factory ones, then the user's own (Documents/HD-0815/Kits) */
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentKit.load(); }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}
    struct UserKit {
        juce::String name;
        std::vector<float> v;
    };
    std::vector<UserKit> userKits;
    static juce::File kitFolder();
    /* the plugin's own settings, the same for every instance (Documents/HD-0815/settings.xml): the light, HQ / SQ */
    static double setting(const char *name, double def);
    static void remember(const std::vector<std::pair<const char *, double>> &values);
    void loadUserKits();
    int saveKit(const juce::String &name);
    bool kitEdited();
    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }

    /* the panel's own transport and tap keys */
    void setInternalPlay(bool on) { internalPlay.store(on); }
    bool internalPlaying() const { return internalPlay.load(); }
    void resetClock() { resetReq.store(true); }
    void hit(int voice, float vel);
    bool playing() const { return internalPlay.load() || hostPlaying.load(); }

    /* the panel's state (kept while it is closed) */
    std::atomic<float> uiScale{0.75f};
    std::atomic<bool> uiScaleSet{false};
    std::atomic<bool> recording{false}, followHost{true};
    /* the drum update: OUTS (MIX: every voice in the main mix, the own outputs silent; SPLIT: a voice with its own
       output only there), the MIDI map (GM, or the old 36..39), DAWLESS (the sequencer plays) or DAW (it stays quiet,
       the DAW plays the voices by notes) */
    std::atomic<bool> splitOuts{false}, gmMap{true}, dawMode{false};
    std::atomic<bool> beat{false};              /* D4WN's BEAT leads: it says when, this machine adds the steps' details (SWTD Link) */

    /* UNDO | REDO: every change of a pattern, the chain or the kit (message thread) */
    swtd::History history;
    void beforePattern(int i, const char *what);
    void beforeRecording();     /* what gets played in, whatever pattern the chain is on: one step back */
    void beforeChain();
    void beforeKit();
    int noteOf(int v) const { return gmMap.load() ? pk::VOICE_GM[v] : pk::VOICE_NOTE[v]; }
    std::atomic<uint32_t> muteMask{0};
    std::atomic<juce::uint32> midiSeen{0};
    /* the chain: patterns played one after the other */
    void chainAppend(int pattern);
    void chainClear();
    std::vector<int> chainCopy() const;
    /* a knob turned while REC runs: written as a lock into the step its voice is on */
    void recordKnob(int voice, int knob, float v);

    /* what the panel shows */
    std::atomic<int> stepNow[pk::NVOICE];
    std::atomic<int> patternNow{0};
    std::atomic<float> meter[pk::NVOICE];
    std::atomic<uint32_t> trigs[pk::NVOICE];
    std::atomic<float> knobShown[pk::NVOICE][pk::NKNOB];
    std::atomic<float> reduction{0.0f}, lfoNow{0.0f};
    std::atomic<bool> hostPlaying{false};

    /* the pattern chosen, rendered offline (with the knobs as they are, at the tempo) for dragging into the DAW:
     * its audio and its notes (swtd-drag/). On the message thread. */
    bool dragTake(swtd::drag::Take &t);
    std::atomic<double> lastBpm{125.0};

    /* the patterns: read and written under the lock (the panel edits them, the audio thread plays them) */
    pk::Pattern patternCopy(int i) const;
    void setPattern(int i, const pk::Pattern &p);

private:
    std::unique_ptr<pk::Engine> engine;
    std::atomic<int> currentKit{0};
    std::vector<float> kitLoaded;
    std::vector<float> kitOf(int index) const;
    juce::RangedAudioParameter *params[pk::NPARAM] = {};
    std::atomic<bool> internalPlay{false}, resetReq{false};
    /* its own tempo while the DAW stands still, once the panel's TEMPO or TAP was used (only the panel opens a gesture) */
    std::atomic<bool> ownTempo{false};
    struct TempoTouch : juce::AudioProcessorParameter::Listener {
        std::atomic<bool> &own;
        explicit TempoTouch(std::atomic<bool> &o) : own(o) {}
        void parameterValueChanged(int, float) override {}
        void parameterGestureChanged(int, bool on) override { if (on) own.store(true); }
    } tempoTouch{ownTempo};
    double internalPpq = 0.0;
    bool engineWasInternal = false;
    std::vector<int> chain;
    double blockPpq = 0.0, blockBpm = 120.0;
    std::vector<float> voiceBuf[pk::NVOICE];
    mutable juce::SpinLock patLock;

    struct KeyHit {
        int voice;
        float vel;
    };
    juce::AbstractFifo hitFifo{64};
    int quietFor = 0;   /* samples of silence so far: after 3 s the engine rests */
    std::array<KeyHit, 64> hits;

    void handleMidi(const juce::MidiMessage &m);
    bool hostMessage(const juce::MidiMessage &m);
    void writeLink(juce::XmlElement &xml) const;
    swtd::link::LateMidi waiting;                    /* (notes that came while the panel was writing a pattern) */
    void recordHit(int voice, double ppq);
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static BusesProperties buses();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Hd0815Processor)
};
