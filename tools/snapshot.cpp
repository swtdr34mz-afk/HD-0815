/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* A picture of the editor (a PNG), without a window: for checking the panel's drawing - and the plugin's basics on
 * the way: it plays, its state (patterns, locks, chain) is saved and loaded again, the panel's keys do what they
 * should, CC 74 leaves the CUTOFF knob where it is.
 *   Hd0815Shot out.png [scale] */
#include "../common/tools/link_test.h"
#include "../common/tools/undo_test.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ui/Render.h"
#include "ui/Art.h"

#if JUCE_LINUX
#include <dlfcn.h>
#endif

using namespace pk;

/* SWTD Link: led by a host = alone; UNDO | REDO */
static int linkTest()
{
    auto make = [](int blk) -> std::unique_ptr<juce::AudioProcessor> {
        auto p = std::make_unique<Hd0815Processor>();
        p->setPlayConfigDetails(0, p->getTotalNumOutputChannels(), 48000.0, blk);
        p->prepareToPlay(48000.0, blk);
        p->param(P_PATTERN)->setValueNotifyingHost(0.0f);
        pk::Pattern a;
        for (int s = 0; s < 16; s += 4) a.s[0][s].on = true;
        a.s[0][10].on = true; a.s[0][10].rat = 3;
        a.s[0][6].lock[VK_CUTOFF - KNOB0] = 40;                      /* a rest with a lock: a recorded movement */
        a.s[1][4].on = a.s[1][12].on = a.s[1][13].on = true; a.s[1][12].odds = 2; a.s[1][13].odds = 11;
        a.t[1].shuffle = 9; a.s[1][13].lock[0] = 200;
        a.t[2].last = 6; a.t[2].dir = DIR_PP; a.s[2][0].on = a.s[2][3].on = true; a.t[2].groove = GR_B;
        a.t[3].speed = 2; a.s[3][1].on = a.s[3][6].on = true; a.s[3][6].rat = 4; a.t[3].shuffle = 15;       /* half speed */
        p->setPattern(0, a);
        return p;
    };
    linktest::Machine m{make, [](juce::AudioProcessor &p, int i) { return static_cast<Hd0815Processor &>(p).trigs[i].load(); }, NVOICE, "BEAT"};
    int fails = linktest::run(m);
    auto ap = make(512);
    auto &p = static_cast<Hd0815Processor &>(*ap);
    fails += undotest::run(p.history, p, [&](int s) { auto x = p.patternCopy(2); x.s[0][s].on = !x.s[0][s].on; p.setPattern(2, x); },
                           [&](int s) { return p.patternCopy(2).s[0][s].on; });
    return fails;
}

/* the window closed while the kit menu or the SAVE dialog is open (as a DAW does it): nothing touches it afterwards */
static int windowTest()
{
    int fails = 0;
#if JUCE_LINUX
    /* (xvfb has no window manager: an X error about that must not end the test, as it does not end a DAW) */
    using Handler = int (*)(void *, void *);
    if (void *x11 = dlopen("libX11.so.6", RTLD_LAZY))
        if (auto set = (Handler(*)(Handler))dlsym(x11, "XSetErrorHandler"))
            set([](void *, void *) { return 0; });
#endif
    if (juce::Desktop::getInstance().getDisplays().getPrimaryDisplay() != nullptr)
        for (float x : {0.0f, 1.0f}) {
            Hd0815Processor pp;
            auto e2 = std::make_unique<Hd0815Editor>(pp);
            e2->addToDesktop(juce::ComponentPeer::windowHasTitleBar | juce::ComponentPeer::windowAppearsOnTaskbar);
            e2->setVisible(true);
            auto *mm = juce::MessageManager::getInstance();
            mm->runDispatchLoopUntil(200);
            const int before = juce::ModalComponentManager::getInstance()->getNumModalComponents();
            if (x < 0.5f) e2->getBar().openKitMenu(); else e2->getBar().openSaveDialog();
            const bool opened = juce::ModalComponentManager::getInstance()->getNumModalComponents() > before;
            e2.reset();
            mm->runDispatchLoopUntil(400);
            const bool shut = juce::ModalComponentManager::getInstance()->getNumModalComponents() == before;
            std::printf("closed with the %s open: %s\n", x < 0.5f ? "kit menu" : "SAVE dialog", opened && shut ? "ok" : "FAIL");
            if (!opened || !shut) fails++;
        }
    return fails;
}

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (std::getenv("LINKTEST") != nullptr)
        return linkTest() + windowTest();
    juce::String out = argc > 1 ? argv[1] : "shot.png";
    float scale = argc > 2 ? (float)std::atof(argv[2]) : 1.0f;
    if (argc > 3) {
        /* a light scene (0..4) and HQ / SQ for the picture (the settings the editor reads) */
        auto l = art::scene(std::atoi(argv[3]));
        Hd0815Processor::remember({{"lightScene", (double)l.scene}, {"lampU", (double)l.u}, {"lampV", (double)l.v}, {"lightWarm", (double)l.warm},
                                   {"lightHard", (double)l.hard}, {"lightCustom", 0.0}, {"hq", argc > 4 ? std::atof(argv[4]) : 1.0}});
    }
    int fails = 0;
    auto check = [&](bool ok, const char *what) {
        if (!ok) {
            fails++;
            std::printf("FAIL: %s\n", what);
        }
    };

    Hd0815Processor proc;
    proc.setPlayConfigDetails(0, 2, 48000.0, 512);
    proc.prepareToPlay(48000.0, 512);
    proc.setInternalPlay(true);
    juce::AudioBuffer<float> buf(2, 512);
    float peak = 0.0f;
    const float cut0 = proc.param(vp(0, VK_CUTOFF))->getValue();
    for (int b = 0; b < 300; b++) {
        juce::MidiBuffer m;
        if (b == 3)
            m.addEvent(juce::MidiMessage::noteOn(10, 36, (juce::uint8)120), 7);
        if (b == 5)
            m.addEvent(juce::MidiMessage::controllerEvent(1, 74, 10), 0);
        buf.clear();
        proc.processBlock(buf, m);
        peak = juce::jmax(peak, buf.getMagnitude(0, 512));
    }
    std::printf("processed: peak %.3f\n", peak);
    check(peak > 0.05f && peak <= 1.0f, "it plays, bounded");
    check(std::fabs(proc.param(vp(0, VK_CUTOFF))->getValue() - cut0) < 1e-6f, "CC 74 leaves the CUTOFF knob alone");

    {
        /* the state: a pattern with a lock, ratchets, odds, the chain - saved, loaded into a second plugin */
        Hd0815Processor a;
        auto p = a.patternCopy(17);
        p.s[2][5].on = true;
        p.s[2][5].rat = 3;
        p.s[2][5].odds = 6;
        p.s[2][5].lock[4] = Step::enc(0.25f);
        p.t[2].dir = DIR_PP;
        p.t[2].groove = GR_B;
        p.master = 32;
        a.setPattern(17, p);
        a.chainAppend(17);
        a.chainAppend(2);
        a.param(vp(1, VK_ALGO))->setValueNotifyingHost(1.0f);
        juce::MemoryBlock mb;
        a.getStateInformation(mb);
        Hd0815Processor b;
        b.setStateInformation(mb.getData(), (int)mb.getSize());
        auto q = b.patternCopy(17);
        auto ch = b.chainCopy();
        bool ok = q.s[2][5].rat == 3 && q.s[2][5].odds == 6 && std::fabs(Step::dec(q.s[2][5].lock[4]) - 0.25f) < 0.01f
                  && q.t[2].dir == DIR_PP && q.t[2].groove == GR_B && q.master == 32 && ch.size() == 2 && ch[1] == 2
                  && b.param(vp(1, VK_ALGO))->getValue() > 0.99f && std::strcmp(b.patternCopy(0).name, "STORM") == 0;
        std::printf("state test: %s (%d bytes)\n", ok ? "passed" : "FAILED", (int)mb.getSize());
        check(ok, "state saved and loaded");
    }

    {
        /* the pattern dragged out: audio exactly a pass long, not silent; its notes; the files read back */
        Hd0815Processor d;
        d.setPlayConfigDetails(0, 2, 48000.0, 512);
        d.prepareToPlay(48000.0, 512);
        swtd::drag::Take t;
        bool ok = d.dragTake(t);
        float pk = t.audio.getMagnitude(0, t.audio.getNumSamples());
        const double want = t.beats * 60.0 / t.bpm * 48000.0;
        auto wav = juce::File("/tmp/pk-drag.wav"), mid = juce::File("/tmp/pk-drag.mid");
        bool files = swtd::drag::writeWav(wav, t) && swtd::drag::writeMidi(mid, t);
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> rd(fm.createReaderFor(wav));
        juce::MidiFile mf;
        juce::FileInputStream mi(mid);
        int ons = 0;
        if (mf.readFrom(mi) && mf.getNumTracks() == 2)
            for (auto *ev : *mf.getTrack(1))
                ons += ev->message.isNoteOn();
        std::printf("drag test: %s, %.2f beats at %.0f bpm, peak %.2f, %d notes (%d in the file)\n", t.name.toRawUTF8(),
                    t.beats, t.bpm, pk, (int)t.notes.size(), ons);
        check(ok && files && rd && rd->lengthInSamples == t.audio.getNumSamples() && pk > 0.05f && !t.notes.empty()
                  && ons == (int)t.notes.size() && std::abs(t.audio.getNumSamples() - want) <= 1.0,
              "the pattern dragged out: a pass of audio and its notes");
    }

    /* the panel, used as a player would */
    Hd0815Processor q;
    q.setPlayConfigDetails(0, 2, 48000.0, 512);
    q.prepareToPlay(48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> qe(q.createEditor());
    auto &ed = dynamic_cast<Hd0815Editor &>(*qe);
    auto &panel = ed.getPanel();
    panel.poll();
    const bool was = q.patternCopy(0).s[1][3].on;
    panel.stepClicked(1, 3);
    check(q.patternCopy(0).s[1][3].on != was, "a step key sets a step");
    panel.fnClicked(hdui::Panel::F_LAST);
    panel.stepClicked(1, 11);
    check(q.patternCopy(0).t[1].last == 12, "LAST + step 12");
    panel.fnClicked(hdui::Panel::F_LAST);
    panel.fnClicked(hdui::Panel::F_SPEED);
    panel.stepClicked(3, 6);
    check(q.patternCopy(0).t[3].speed == 6, "SPEED + step 7: x2");
    panel.fnClicked(hdui::Panel::F_SPEED);
    panel.fnClicked(hdui::Panel::F_RATCHET);
    panel.stepClicked(0, 2);
    panel.stepClicked(0, 2);
    check(q.patternCopy(0).s[0][2].rat == 3, "RATCHET twice: x3");
    panel.fnClicked(hdui::Panel::F_RATCHET);
    panel.fnClicked(hdui::Panel::F_PROB);
    panel.stepClicked(0, 2);
    panel.stepClicked(0, 2);
    panel.stepClicked(0, 2);
    check(q.patternCopy(0).s[0][2].odds == 11, "PROB three times: 50 %");
    panel.fnClicked(hdui::Panel::F_PROB);
    panel.fnClicked(hdui::Panel::F_MOD);
    panel.stepClicked(2, 4);
    panel.stepClicked(2, 13);
    check(stepOf(vp(2, VK_MODDST), q.param(vp(2, VK_MODDST))->getValue()) == 5, "MOD + step 5: CUTOFF");
    check(stepOf(vp(2, VK_MODAMT), q.param(vp(2, VK_MODAMT))->getValue()) == 6, "MOD + step 14: 60 %");
    panel.fnClicked(hdui::Panel::F_MOD);
    panel.stepDoubleClicked(2, 8);
    check(panel.lockVoice() == 2 && q.patternCopy(0).s[2][8].on, "a double click: the step locked");
    panel.stepClicked(2, 8);
    check(panel.lockVoice() < 0, "a click on it again ends the lock");
    panel.fnClicked(hdui::Panel::F_PATTERN);
    panel.setShift(true);
    panel.stepClicked(0, 3);
    check(q.chainCopy().size() == 1 && q.chainCopy()[0] == 3, "SHIFT + a pattern slot: chained");
    panel.fnClicked(hdui::Panel::F_PATTERN);
    panel.poll();

    /* the picture */
    q.setInternalPlay(true);
    for (int b = 0; b < 40; b++) {
        juce::MidiBuffer m;
        buf.clear();
        q.processBlock(buf, m);
    }
    panel.poll();
    ed.setSize(hdui::Panel::W, hdui::Panel::H + hdui::Bar::H);
    const float s0 = (float)ed.getWidth() / (float)hdui::Panel::W;
    const int w = (int)std::lround(hdui::Panel::W * scale), h = (int)std::lround((hdui::Panel::H + hdui::Bar::H) * scale);
    juce::Image img(juce::Image::RGB, w, h, true);
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale / s0));
        ed.paintEntireComponent(g, true);
    }
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
    f.deleteFile();
    juce::FileOutputStream os(f);
    juce::PNGImageFormat().writeImageToStream(img, os);
    std::printf("%s: %dx%d, %d UI fails\n", out.toRawUTF8(), w, h, fails);
    return fails ? 1 : 0;
}
