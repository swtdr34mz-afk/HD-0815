/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
#include "PluginProcessor.h"
#include "SwtdLink.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "SwtdFolder.h"

using namespace pk;

namespace
{
constexpr int NKITPARAM = NVOICE * NVK;      /* a kit: the four voices (their switches, knobs, LFO assignment) */

juce::String textOf(int p, float v)
{
    char b[48];
    paramText(p, v, b, (int)sizeof b);
    return b;
}

/* a pattern into a stream and back (the project's state, version 1) */
void writePat(juce::OutputStream &o, const Pattern &p)
{
    o.writeByte((char)p.master);
    o.writeString(p.name);
    for (int t = 0; t < NVOICE; ++t) {
        o.writeByte((char)p.t[t].last);
        o.writeByte((char)p.t[t].speed);
        o.writeByte((char)p.t[t].dir);
        o.writeByte((char)p.t[t].shuffle);
        o.writeByte((char)p.t[t].groove);
        for (int s = 0; s < NSTEP; ++s) {
            const Step &st = p.s[t][s];
            o.writeByte((char)(st.on ? 1 : 0));
            o.writeByte((char)st.rat);
            o.writeByte((char)st.odds);
            o.write(st.lock, NKNOB);
        }
    }
}

void readPat(juce::InputStream &in, Pattern &p)
{
    p.clear();
    p.master = (uint8_t)juce::jlimit(1, 64, (int)(uint8_t)in.readByte());
    in.readString().copyToUTF8(p.name, sizeof(p.name));
    for (int t = 0; t < NVOICE; ++t) {
        p.t[t].last = (uint8_t)juce::jlimit(1, NSTEP, (int)(uint8_t)in.readByte());
        p.t[t].speed = (uint8_t)juce::jlimit(0, NSPEED - 1, (int)(uint8_t)in.readByte());
        p.t[t].dir = (uint8_t)juce::jlimit(0, NDIR - 1, (int)(uint8_t)in.readByte());
        p.t[t].shuffle = (uint8_t)juce::jlimit(0, 15, (int)(uint8_t)in.readByte());
        p.t[t].groove = (uint8_t)juce::jlimit(0, NGROOVE - 1, (int)(uint8_t)in.readByte());
        for (int s = 0; s < NSTEP; ++s) {
            Step &st = p.s[t][s];
            st.on = in.readByte() != 0;
            st.rat = (uint8_t)juce::jlimit(1, 5, (int)(uint8_t)in.readByte());
            st.odds = (uint8_t)juce::jlimit(0, NODDS - 1, (int)(uint8_t)in.readByte());
            in.read(st.lock, NKNOB);
        }
    }
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Hd0815Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int p = 0; p < NPARAM; ++p) {
        const ParamDef &d = paramDef(p);
        juce::ParameterID id{d.id, 1};
        if (d.kind == K_ONOFF) {
            layout.add(std::make_unique<juce::AudioParameterBool>(id, d.name, d.def >= 0.5f));
        } else if (d.steps > 1 && d.kind != K_PATTERN) {
            juce::StringArray c;
            for (int i = 0; i < d.steps; ++i)
                c.add(textOf(p, valueOf(p, i)));
            if (p < P_VOICES_END && p % NVK == VK_ALGO)
                for (int i = 0; i < 3; ++i)
                    c.set(i, juce::String(i + 1) + " " + ALGO_NAME[p / NVK][i]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d.name, c, stepOf(p, d.def)));
        } else if (d.kind == K_PATTERN) {
            layout.add(std::make_unique<juce::AudioParameterInt>(id, d.name, 0, NPATTERN - 1, 0,
                juce::AudioParameterIntAttributes().withStringFromValueFunction([](int v, int) {
                    return juce::String::charToString((juce::juce_wchar)('A' + v / 16)) + juce::String(v % 16 + 1).paddedLeft('0', 2);
                })));
        } else {
            layout.add(std::make_unique<juce::AudioParameterFloat>(id, d.name, juce::NormalisableRange<float>(0.0f, 1.0f),
                d.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction([p](float v, int) { return textOf(p, v); })));
        }
    }
    return layout;
}

juce::AudioProcessor::BusesProperties Hd0815Processor::buses()
{
    auto b = BusesProperties().withOutput("Main", juce::AudioChannelSet::stereo(), true);
    for (int v = 0; v < NVOICE; ++v)
        b = b.withOutput("Voice " + juce::String(v + 1), juce::AudioChannelSet::stereo(), false);
    return b;
}

Hd0815Processor::Hd0815Processor()
    : AudioProcessor(buses()), apvts(*this, nullptr, "HD0815", createLayout()), engine(std::make_unique<Engine>())
{
    for (int p = 0; p < NPARAM; ++p)
        params[p] = apvts.getParameter(paramDef(p).id);
    params[P_TEMPO]->addListener(&tempoTouch);
    for (int v = 0; v < NVOICE; ++v) {
        stepNow[v].store(-1);
        meter[v].store(0.0f);
        trigs[v].store(0);
        for (int k = 0; k < NKNOB; ++k)
            knobShown[v][k].store(0.0f);
    }
    engine->prepare(48000.0f);
    loadFactoryPatterns(engine->patterns);
    loadUserKits();
    setCurrentProgram(0);
}

/* ------------------------------------------------------------------------------------------ the kits */
int Hd0815Processor::getNumPrograms() { return NFACTORY_KITS + (int)userKits.size(); }

std::vector<float> Hd0815Processor::kitOf(int index) const
{
    std::vector<float> v((size_t)NKITPARAM);
    if (index >= NFACTORY_KITS && index - NFACTORY_KITS < (int)userKits.size())
        v = userKits[(size_t)(index - NFACTORY_KITS)].v;
    else {
        std::vector<float> all((size_t)NPARAM);
        for (int p = 0; p < NPARAM; ++p)
            all[(size_t)p] = paramDef(p).def;
        applyKit(FACTORY_KITS[juce::jlimit(0, NFACTORY_KITS - 1, index)], all.data());
        std::copy(all.begin(), all.begin() + NKITPARAM, v.begin());
    }
    v.resize((size_t)NKITPARAM, 0.0f);
    return v;
}

void Hd0815Processor::setCurrentProgram(int index)
{
    if (index < 0 || index >= getNumPrograms())
        return;
    if (juce::MessageManager::existsAndIsCurrentThread())
        beforeKit();
    currentKit = index;
    kitLoaded = kitOf(index);
    for (int p = 0; p < NKITPARAM; ++p)
        params[p]->setValueNotifyingHost(kitLoaded[(size_t)p]);
}

const juce::String Hd0815Processor::getProgramName(int index)
{
    if (index >= 0 && index < NFACTORY_KITS)
        return FACTORY_KITS[index].name;
    if (index >= NFACTORY_KITS && index - NFACTORY_KITS < (int)userKits.size())
        return userKits[(size_t)(index - NFACTORY_KITS)].name;
    return {};
}

bool Hd0815Processor::kitEdited()
{
    if ((int)kitLoaded.size() != NKITPARAM)
        return false;
    for (int p = 0; p < NKITPARAM; ++p)
        if (std::fabs(params[p]->getValue() - kitLoaded[(size_t)p]) > 0.002f)
            return true;
    return false;
}

juce::File Hd0815Processor::kitFolder()
{
    return swtd::folder::of("HD-0815").getChildFile("Kits");
}

static juce::File settingsFile()
{
    return swtd::folder::of("HD-0815").getChildFile("settings.xml");
}

double Hd0815Processor::setting(const char *name, double def)
{
    if (auto xml = juce::XmlDocument::parse(settingsFile()))
        return xml->getDoubleAttribute(name, def);
    return def;
}

void Hd0815Processor::remember(const std::vector<std::pair<const char *, double>> &values)
{
    juce::XmlElement xml("HD0815_SETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile()))
        xml = *old;
    for (auto &v : values)
        xml.setAttribute(v.first, v.second);
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}

void Hd0815Processor::loadUserKits()
{
    userKits.clear();
    auto files = kitFolder().findChildFiles(juce::File::findFiles, false, "*.hdkit");
    files.sort();
    for (auto &f : files) {
        std::unique_ptr<juce::XmlElement> x(juce::XmlDocument::parse(f));
        if (!x || !x->hasTagName("HD0815_KIT"))
            continue;
        UserKit k;
        k.name = x->getStringAttribute("name", f.getFileNameWithoutExtension());
        k.v.resize((size_t)NKITPARAM);
        for (int p = 0; p < NKITPARAM; ++p)
            k.v[(size_t)p] = (float)juce::jlimit(0.0, 1.0, x->getDoubleAttribute(paramDef(p).id, paramDef(p).def));
        userKits.push_back(std::move(k));
    }
}

int Hd0815Processor::saveKit(const juce::String &name)
{
    auto n = name.trim().isEmpty() ? juce::String("MY KIT") : name.trim().substring(0, 24);
    juce::XmlElement x("HD0815_KIT");
    x.setAttribute("name", n);
    for (int p = 0; p < NKITPARAM; ++p)
        x.setAttribute(paramDef(p).id, (double)params[p]->getValue());
    auto dir = kitFolder();
    if (!dir.createDirectory())
        return -1;
    auto f = dir.getChildFile(juce::File::createLegalFileName(n) + ".hdkit");
    if (!x.writeTo(f))
        return -1;
    loadUserKits();
    for (int i = 0; i < (int)userKits.size(); ++i)
        if (userKits[(size_t)i].name == n) {
            currentKit = NFACTORY_KITS + i;
            kitLoaded = userKits[(size_t)i].v;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return NFACTORY_KITS + i;
        }
    return -1;
}

/* ------------------------------------------------------------------------------- the chain, recording */
void Hd0815Processor::chainAppend(int pattern)
{
    beforeChain();
    const juce::SpinLock::ScopedLockType l(patLock);
    if ((int)chain.size() < 16)
        chain.push_back(juce::jlimit(0, NPATTERN - 1, pattern));
}

void Hd0815Processor::chainClear()
{
    beforeChain();
    const juce::SpinLock::ScopedLockType l(patLock);
    chain.clear();
}

std::vector<int> Hd0815Processor::chainCopy() const
{
    const juce::SpinLock::ScopedLockType l(patLock);
    return chain;
}

void Hd0815Processor::recordKnob(int voice, int knob, float v)
{
    const int s = stepNow[juce::jlimit(0, NVOICE - 1, voice)].load();
    if (s < 0 || s >= NSTEP || knob < 0 || knob >= NKNOB)
        return;
    const juce::SpinLock::ScopedLockType l(patLock);
    engine->patterns[patternNow.load()].s[voice][s].lock[knob] = Step::enc(v);
}

/* a hit recorded (the sequencer running): on the step nearest to it, of the track as it plays now */
void Hd0815Processor::recordHit(int voice, double ppq)
{
    Pattern &pat = engine->patterns[engine->activePattern()];
    const Track &tk = pat.t[voice];
    const double Mb = std::max(1, (int)pat.master) * 0.25;
    const double d = 0.25 / SPEED[juce::jlimit(0, NSPEED - 1, (int)tk.speed)];
    const long long c = (long long)std::floor(ppq / Mb);
    long long j = (long long)std::floor((ppq - (double)c * Mb) / d + 0.5);
    const long long per = (long long)std::ceil(Mb / d - 1e-9);
    const bool next = j >= per;
    Step &st = pat.s[voice][trackIndex(tk, next ? 0 : j, next ? c + 1 : c, voice)];
    st.on = true;
}

bool Hd0815Processor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    auto o = layouts.getMainOutputChannelSet();
    if (o != juce::AudioChannelSet::stereo() && o != juce::AudioChannelSet::mono())
        return false;
    for (int b = 1; b < layouts.outputBuses.size(); ++b) {
        auto s = layouts.outputBuses[b];
        if (!s.isDisabled() && s != juce::AudioChannelSet::stereo() && s != juce::AudioChannelSet::mono())
            return false;
    }
    return layouts.inputBuses.isEmpty();
}

void Hd0815Processor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const juce::SpinLock::ScopedLockType l(patLock);
    engine->prepare((float)sampleRate);          /* (the patterns stay) */
    for (auto &b : voiceBuf)
        b.assign((size_t)juce::jmax(512, samplesPerBlock), 0.0f);
    internalPpq = 0.0;
}

Pattern Hd0815Processor::patternCopy(int i) const
{
    const juce::SpinLock::ScopedLockType l(patLock);
    return engine->patterns[juce::jlimit(0, NPATTERN - 1, i)];
}

void Hd0815Processor::beforePattern(int i, const char *what)
{
    history.before("pattern " + juce::String(i), what, [this, i]() -> swtd::History::Restore {
        return [this, i, p = std::make_shared<Pattern>(patternCopy(i))] {
            const juce::SpinLock::ScopedLockType l(patLock);
            engine->patterns[i] = *p;
        };
    });
}

void Hd0815Processor::beforeRecording()
{
    history.close();
    history.before("recording", "RECORDING", [this]() -> swtd::History::Restore {
        auto all = std::make_shared<std::vector<Pattern>>();
        for (int i = 0; i < NPATTERN; ++i) all->push_back(patternCopy(i));
        return [this, all] {
            const juce::SpinLock::ScopedLockType l(patLock);
            for (int i = 0; i < NPATTERN; ++i) engine->patterns[i] = (*all)[(size_t)i];
        };
    });
    history.close();
}

void Hd0815Processor::beforeChain()
{
    history.before("chain", "CHAIN", [this]() -> swtd::History::Restore {
        return [this, c = chainCopy()] { const juce::SpinLock::ScopedLockType l(patLock); chain = c; };
    });
}

void Hd0815Processor::beforeKit()
{
    history.before("kit", "KIT", [this]() -> swtd::History::Restore {
        std::vector<float> v;
        for (int p = 0; p < NKITPARAM; ++p) v.push_back(params[p]->getValue());
        return [this, v, k = currentKit.load(), base = kitLoaded] {
            currentKit = k;
            kitLoaded = base;
            for (int p = 0; p < NKITPARAM; ++p)
                if (params[p]->getValue() != v[(size_t)p]) {
                    swtd::gestureBegin(params[p]);
                    params[p]->setValueNotifyingHost(v[(size_t)p]);
                    swtd::gestureEnd(params[p]);
                }
        };
    });
}

void Hd0815Processor::setPattern(int i, const Pattern &p)
{
    i = juce::jlimit(0, NPATTERN - 1, i);
    { const Pattern now = patternCopy(i); if (std::memcmp(&now, &p, sizeof(Pattern)) == 0) return; }
    beforePattern(i, "STEPS");
    const juce::SpinLock::ScopedLockType l(patLock);
    engine->patterns[juce::jlimit(0, NPATTERN - 1, i)] = p;
}

void Hd0815Processor::hit(int voice, float vel)
{
    int a, n, b, m;
    hitFifo.prepareToWrite(1, a, n, b, m);
    if (n > 0) {
        hits[(size_t)a] = {voice, vel};
        hitFifo.finishedWrite(1);
    }
}

/* SWTD Link, for a host that leads: every pattern in use (the first 16) and the chain as the song */
void Hd0815Processor::writeLink(juce::XmlElement &xml) const
{
    using namespace swtd::link;
    std::vector<swtd::link::Pattern> ps;
    std::vector<Part> parts;
    const auto ch = chainCopy();
    const bool song = ch.size() > 1;
    const int cur = stepOf(P_PATTERN, params[P_PATTERN]->getValue());
    auto fit = [this](int i) { return i < 16 ? leadLength(patternCopy(i)) : 0; };
    auto nameOf = [](int i) { return juce::String::charToString((juce::juce_wchar)('A' + i / 16)) + juce::String(i % 16 + 1); };
    bool fits = true;
    if (song)
        for (int i : ch) {
            const int len = i < 16 ? (int)patternCopy(i).master : 0;
            fits = fits && fit(i) > 0 && len % 16 == 0;
            Part q;
            q.name = nameOf(i); q.pattern = i; q.bars = juce::jmax(1, len / 16);
            parts.push_back(q);
        }
    else
        fits = fit(cur) > 0;
    if (!fits) { whole(xml, false); return; }            /* (a speed or a direction no grid can show: it plays itself) */
    auto add = [&](int i) {
        const pk::Pattern p = patternCopy(i);
        swtd::link::Pattern q;
        q.n = i; q.length = leadLength(p);
        q.name = juce::String(p.name).trim();
        if (q.name.isEmpty()) q.name = nameOf(i);
        for (int t = 0; t < NVOICE; ++t) {
            Row w;
            w.note = noteOf(t);
            for (int s = 0; s < q.length; ++s) {
                const int k = leadStep(p, t, s);
                w.steps.push_back(k >= 0 && p.s[t][k].on ? 100 : 0);
                w.chance.push_back(100);
            }
            q.rows.push_back(w);
        }
        if (!p.empty() || i == cur) ps.push_back(q);
    };
    if (cur < 16 && fit(cur) > 0) add(cur);
    for (int i = 0; i < 16; ++i)
        if (i != cur && fit(i) > 0) add(i);
    whole(xml, true, ps, parts);
    std::vector<int> none;
    for (int i = 0; i < 16; ++i) if (fit(i) == 0) none.push_back(i);       /* (no grid can show it: a host must not write over it) */
    swtd::link::taken(xml, none);
}

/* SWTD Link: a voice of one of the patterns as the host has it now, or a pattern copied with everything in it (audio
   thread, under the lock). A track has 16 steps: where the host's grid shows one several times, the place that changed
   counts, and the others follow it */
bool Hd0815Processor::hostMessage(const juce::MidiMessage &m)
{
    int pn = 0, note = 0, len = 0;
    juce::uint8 vel[64], prob[64];
    const int kind = swtd::link::readHost(m, pn, note, len, vel, prob, 64);
    if (kind == 0) return false;
    if (kind == 3) { engine->patterns[note] = engine->patterns[pn]; return true; }
    pk::Pattern &p = engine->patterns[pn];
    const pk::Pattern was = p;
    for (int t = 0; t < NVOICE; ++t)
        if (noteOf(t) == note)
            for (int i = 0; i < len; ++i) {
                const int k = leadStep(was, t, i);
                if (k >= 0 && was.s[t][k].on != (vel[i] > 0)) p.s[t][k].on = vel[i] > 0;
            }
    return true;
}

void Hd0815Processor::handleMidi(const juce::MidiMessage &m)
{
    if (m.isSysEx()) { hostMessage(m); return; }
    if (engine->led && m.isNoteOn())
        for (int v = 0; v < NVOICE; ++v)
            if (m.getNoteNumber() == noteOf(v) && engine->hostHit(v, m.getChannel() - 1, blockPpq))
                return;
    if (m.isController() && m.getControllerNumber() == 74) {
        /* CC 74: every CUTOFF moved around its knob (64: where the knobs are) - the knobs stay free */
        engine->live.cutoffShift = ((float)m.getControllerValue() - 64.0f) / 127.0f;
        return;
    }
    if (!m.isNoteOn())
        return;
    for (int v = 0; v < NVOICE; ++v)
        if (m.getNoteNumber() == noteOf(v)) {
            Hit h;
            h.vel = (float)m.getVelocity() / 127.0f;
            engine->play(v, h);
            midiSeen = juce::Time::getMillisecondCounter() + 120;
            if (recording.load() && engine->stepNow[v].load() >= 0)
                recordHit(v, blockPpq);
        }
}

bool Hd0815Processor::dragTake(swtd::drag::Take &t)
{
    /* the tempo: the host's (as last seen) - or the knob's in the standalone app */
    double bpm = lastBpm.load();
    if (bpm < 20.0 || bpm > 420.0)
        bpm = bpmOf(params[P_TEMPO]->getValue());
    const int pat = stepOf(P_PATTERN, params[P_PATTERN]->getValue());
    const Pattern pc = patternCopy(pat);
    auto e = std::make_unique<Engine>();
    t.sampleRate = getSampleRate() > 8000.0 ? getSampleRate() : 48000.0;
    e->prepare((float)t.sampleRate);
    for (int p = 0; p < NPARAM; ++p)
        e->setParam(p, params[p]->getValue());
    e->patterns[pat] = pc;
    e->live.mute = muteMask.load();
    t.bpm = bpm;
    /* one pass: the master length (in sixteenths) - after it every track starts again */
    t.beats = std::max(1, (int)pc.master) * 0.25;
    t.name = juce::String(pc.name).trim();
    if (t.name.isEmpty())
        t.name = "Pattern " + juce::String(pat + 1);
    t.channel = 10;
    std::vector<Engine::Logged> hits;
    e->log = &hits;
    Transport tr;
    tr.playing = true;
    tr.bpm = bpm;
    const double spb = bpm / 60.0 / t.sampleRate;
    swtd::drag::renderLoop(t, [&](float *L, float *R, int n) {
        e->process(L, R, n, tr);
        tr.ppq += n * spb;
    });
    /* the notes of the pass kept (the second) */
    const long long len = t.audio.getNumSamples();
    for (const auto &h : hits) {
        if (h.at < len || h.at >= 2 * len || h.voice < 0 || h.voice >= NVOICE)
            continue;
        swtd::drag::Note n;
        n.beat = (double)(h.at - len) * spb;
        n.note = noteOf(h.voice);
        n.vel = juce::jlimit(1, 127, (int)std::lround(h.vel * 127.0f));
        n.len = 0.0625;
        t.notes.push_back(n);
    }
    return true;
}

void Hd0815Processor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    Engine &e = *engine;
    for (int p = 0; p < NPARAM; ++p)
        e.setParam(p, params[p]->getValue());

    Transport t;
    double bpm = bpmOf(params[P_TEMPO]->getValue());
    bool hostPlay = false;
    double hostPpq = 0.0;
    if (auto *ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            hostPlay = pos->getIsPlaying();
            if (auto b = pos->getBpm())   /* playing with the host: always its tempo; else ours, once it was tapped or turned */
                if (wrapperType != wrapperType_Standalone && ((hostPlay && followHost.load()) || !ownTempo.load()))
                    bpm = *b;
            if (auto q = pos->getPpqPosition())
                hostPpq = *q;
        }
    const bool dawPlays = hostPlay;
    if (wrapperType == wrapperType_Standalone || !followHost.load())
        hostPlay = false;
    const bool standalone = wrapperType == wrapperType_Standalone;
    e.led = beat.load() && dawPlays && !standalone;   /* (linked and the DAW stands: PLAY plays the own pattern, to try things) */
    if (e.led)
        hostPlay = true;
    else if (beat.load())
        hostPlay = false;
    if (dawMode.load()) {                        /* (DAW: the sequencer quiet, the notes play the voices) */
        hostPlay = false;
        internalPlay.store(false);
    }
    if (resetReq.exchange(false))
        internalPpq = 0.0;
    if (hostPlay) {
        t.playing = true;
        t.ppq = hostPpq;
        internalPlay.store(false);
    } else if (internalPlay.load()) {
        if (!engineWasInternal)
            internalPpq = 0.0;
        t.playing = true;
        t.ppq = internalPpq;
    }
    engineWasInternal = !hostPlay && internalPlay.load();
    t.bpm = bpm;
    blockBpm = bpm;
    lastBpm.store(bpm);
    hostPlaying.store(hostPlay);

    e.live.mute = muteMask.load();
    auto *mainL = buffer.getWritePointer(0);
    auto *mainR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    /* the voices' own outputs: into the scratch buffers, copied to their buses after */
    const bool outs = getBusCount(false) > 1 && n <= (int)voiceBuf[0].size();
    /* OUTS: MIX - every voice in the main mix, the own outputs silent (a host that sums them, like Logic's collapsed
       multi-output channel, would play them twice); SPLIT - a voice whose output is on goes there only */
    unsigned split = 0;
    if (splitOuts.load())
        for (int v = 0; v < NVOICE && v + 1 < getBusCount(false); ++v)
            if (getBus(false, v + 1)->isEnabled()) split |= 1u << v;
    e.splitMask = outs ? split : 0u;
    float *vo[NVOICE] = {};
    if (outs)
        for (int v = 0; v < NVOICE; ++v)
            vo[v] = voiceBuf[v].data();
    const double spb = t.bpm / 60.0 / getSampleRate();
    /* nothing plays and everything has rung out: silence, the engine rests until something comes */
    if (t.playing || !midi.isEmpty() || hitFifo.getNumReady() > 0)
        quietFor = 0;
    if (quietFor > (int)(3.0 * getSampleRate())) {
        buffer.clear();
        for (int v = 0; v < NVOICE; ++v) {
            stepNow[v].store(-1);
            meter[v].store(0.0f);
            for (int k = 0; k < NKNOB; ++k)
                knobShown[v][k].store(e.knobNow(v, k));
        }
        return;
    }
    const juce::SpinLock::ScopedTryLockType lock(patLock);
    if (!lock.isLocked()) {
        /* the panel is writing a pattern this instant: its steps and notes come with the next block */
        waiting.keep(midi, n, t.ppq);
        if (t.playing)
            e.owed += n;
        Transport idle;
        idle.playing = t.playing;
        idle.bpm = 0.0;
        e.process(mainL, mainR, n, idle, outs ? vo : nullptr);
    } else {
        {
            const int cl = juce::jmin(16, (int)chain.size());
            e.live.chainLen = cl;
            for (int i = 0; i < cl; ++i)
                e.live.chain[i] = chain[(size_t)i];
        }
        blockPpq = t.ppq;
        {
            int a, cnt, b, m2;
            hitFifo.prepareToRead(hitFifo.getNumReady(), a, cnt, b, m2);
            auto playKey = [&](const KeyHit &k) {
                Hit h;
                h.vel = k.vel;
                e.play(k.voice, h);
                if (recording.load() && t.playing)
                    recordHit(k.voice, t.ppq);
            };
            for (int i = 0; i < cnt; ++i)
                playKey(hits[(size_t)(a + i)]);
            for (int i = 0; i < m2; ++i)
                playKey(hits[(size_t)(b + i)]);
            hitFifo.finishedRead(cnt + m2);
        }
        int at = 0;
        auto run = [&](int from, int to) {
            Transport seg = t;
            seg.ppq = t.ppq + from * spb;
            float *off[NVOICE] = {};
            for (int v = 0; v < NVOICE; ++v)
                off[v] = vo[v] ? vo[v] + from : nullptr;
            e.process(mainL + from, mainR ? mainR + from : nullptr, to - from, seg, outs ? off : nullptr);
        };
        waiting.give(spb, [this](const juce::MidiMessage &m, double beats) { blockPpq = beats; handleMidi(m); });
        for (const auto meta : midi) {
            int pos = juce::jlimit(0, n, meta.samplePosition);
            if (pos > at) {
                run(at, pos);
                at = pos;
            }
            blockPpq = t.ppq + at * spb;
            handleMidi(meta.getMessage());
        }
        if (at < n)
            run(at, n);
    }
    if (t.playing && !hostPlay)
        internalPpq += n * spb;
    {
        float pk = buffer.getMagnitude(0, n);
        if (outs)
            for (int v = 0; v < NVOICE; ++v)
                pk = juce::jmax(pk, juce::FloatVectorOperations::findMaximum(vo[v], n), -juce::FloatVectorOperations::findMinimum(vo[v], n));
        quietFor = pk < 1.0e-5f ? juce::jmin(quietFor + n, 1 << 29) : 0;   /* (-100 dBFS) */
    }
    /* the voices' buses (each mono voice on both sides), the rest silent */
    for (int bus = 1; bus < getBusCount(false); ++bus) {
        auto ab = getBusBuffer(buffer, false, bus);
        for (int c = 0; c < ab.getNumChannels(); ++c) {
            if (outs && bus - 1 < NVOICE && ((split >> (bus - 1)) & 1u))
                ab.copyFrom(c, 0, vo[bus - 1], n);
            else
                ab.clear(c, 0, n);
        }
    }
    for (int v = 0; v < NVOICE; ++v) {
        stepNow[v].store(t.playing ? e.stepNow[v].load() : -1);
        meter[v].store(e.meter[v].load());
        trigs[v].store(e.trigs[v].load());
        for (int k = 0; k < NKNOB; ++k)
            knobShown[v][k].store(e.knobNow(v, k));
    }
    patternNow.store(e.activePattern());
    reduction.store(e.reduction.load());
    lfoNow.store(e.lfoNow.load());
}

void Hd0815Processor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    juce::MemoryOutputStream pats;
    pats.writeInt(1);
    {
        const juce::SpinLock::ScopedLockType l(patLock);
        int cnt = 0;
        for (int i = 0; i < NPATTERN; ++i)
            cnt += engine->patterns[i].empty() && engine->patterns[i].name[0] == 0 ? 0 : 1;
        pats.writeInt(cnt);
        for (int i = 0; i < NPATTERN; ++i)
            if (!(engine->patterns[i].empty() && engine->patterns[i].name[0] == 0)) {
                pats.writeShort((short)i);
                writePat(pats, engine->patterns[i]);
            }
    }
    xml->setAttribute("patterns", pats.getMemoryBlock().toBase64Encoding());
    juce::StringArray ch;
    for (int p : chainCopy())
        ch.add(juce::String(p));
    xml->setAttribute("chain", ch.joinIntoString(","));
    xml->setAttribute("mutes", (int)muteMask.load());
    xml->setAttribute("kit", currentKit.load());
    xml->setAttribute("outs", splitOuts.load() ? "SPLIT" : "MIX");
    xml->setAttribute("midimap", gmMap.load() ? "GM" : "OLD");
    xml->setAttribute("mode", beat.load() ? "BEAT" : dawMode.load() ? "DAW" : "DAWLESS");
    xml->setAttribute("uiScale", (double)uiScale.load());
    xml->setAttribute("ownTempo", ownTempo.load());
    xml->setAttribute("uiScaleSet", uiScaleSet.load());
    {                                            /* SWTD Link: D4WN reads the voices and their knobs from here */
        static const char *const words[] = {"v1","v2","v3","v4"};
        std::vector<swtd::link::Voice> vs;
        for (int i = 0; i < NVOICE; ++i) {
            swtd::link::Voice v;
            v.name = VOICE_NAME[i];
            v.note = noteOf(i);
            v.params = swtd::link::knobs(*this, juce::StringArray::fromTokens(words[i], " ", ""));
            vs.push_back(v);
        }
        swtd::link::write(*xml, vs, "mode", "BEAT");
        writeLink(*xml);
    }
    copyXmlToBinary(*xml, destData);
}

void Hd0815Processor::setStateInformation(const void *data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (!xml || !xml->hasTagName(apvts.state.getType()))
        return;
    juce::MemoryBlock mb;
    if (mb.fromBase64Encoding(xml->getStringAttribute("patterns"))) {
        juce::MemoryInputStream in(mb, false);
        if (in.readInt() == 1) {
            std::vector<Pattern> ps((size_t)NPATTERN);
            int cnt = juce::jlimit(0, NPATTERN, in.readInt());
            bool ok = true;
            for (int k = 0; k < cnt && ok; ++k) {
                int i = (int)in.readShort();
                if (i < 0 || i >= NPATTERN || in.isExhausted())
                    ok = false;
                else
                    readPat(in, ps[(size_t)i]);
            }
            if (ok) {
                const juce::SpinLock::ScopedLockType l(patLock);
                for (int i = 0; i < NPATTERN; ++i)
                    engine->patterns[i] = ps[(size_t)i];
            }
        }
    }
    {
        juce::StringArray ch;
        ch.addTokens(xml->getStringAttribute("chain"), ",", "");
        ch.removeEmptyStrings();
        const juce::SpinLock::ScopedLockType l(patLock);
        chain.clear();
        for (auto &s : ch)
            if ((int)chain.size() < 16)
                chain.push_back(juce::jlimit(0, NPATTERN - 1, s.getIntValue()));
    }
    muteMask = (uint32_t)xml->getIntAttribute("mutes", 0) & 15u;
    ownTempo = xml->getBoolAttribute("ownTempo", false);
    xml->removeAttribute("ownTempo");
    if (xml->hasAttribute("uiScale")) {
        uiScale = (float)xml->getDoubleAttribute("uiScale", 0.75);
        uiScaleSet = xml->getBoolAttribute("uiScaleSet", false);
    }
    int kit = xml->getIntAttribute("kit", 0);
    splitOuts = xml->getStringAttribute("outs", "MIX") == "SPLIT";
    gmMap = xml->getStringAttribute("midimap", "OLD") == "GM";   /* (a project from before keeps the old map) */
    dawMode = xml->getStringAttribute("mode", "DAWLESS") == "DAW";
    beat = xml->getStringAttribute("mode") == "BEAT";
    if (juce::MessageManager::existsAndIsCurrentThread())
        history.clear();
    for (auto *a : {"outs", "midimap", "mode"})
        xml->removeAttribute(a);
    for (auto *a : {"patterns", "chain", "mutes", "uiScale", "uiScaleSet", "kit"})
        xml->removeAttribute(a);
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
    /* every parameter set to the value the project saved (also a switch the host left between its positions) */
    for (int p = 0; p < NPARAM; ++p) {
        auto node = apvts.state.getChildWithProperty("id", juce::String(paramDef(p).id));
        if (node.isValid() && node.hasProperty("value")) {
            float v = params[p]->convertTo0to1((float)(double)node.getProperty("value"));
            if (std::fabs(params[p]->getValue() - v) > 1e-6f)
                params[p]->setValueNotifyingHost(v);
        }
    }
    currentKit = juce::jlimit(0, juce::jmax(0, getNumPrograms() - 1), kit);
    kitLoaded = kitOf(currentKit.load());
}

/* ---------------------------------------------------------------------------------------- the stems --- */
swtd::stems::Job Hd0815Processor::stemJob()
{
    double bpm = lastBpm.load();
    if (bpm < 20.0 || bpm > 400.0) bpm = bpmOf(params[P_TEMPO]->getValue());
    swtd::stems::Job j;
    j.product = "HD-0815";
    j.bpm = bpm;
    const auto ch = chainCopy();
    j.song = ch.size() > 1;
    if (j.song) {
        j.beats = 0.0;
        for (int p : ch) j.beats += juce::jmax(1, (int)patternCopy(p).master) * 0.25;
        j.name = "Chain";
    } else {
        const int pat = stepOf(P_PATTERN, params[P_PATTERN]->getValue());
        const Pattern pc = patternCopy(pat);
        j.beats = juce::jmax(1, (int)pc.master) * 0.25;
        j.name = juce::String(pc.name).trim();
        if (j.name.isEmpty()) j.name = "Pattern " + juce::String(pat + 1);
    }
    return j;
}

void Hd0815Processor::stemSetup(juce::AudioProcessor &copy, bool split)
{
    auto &c = static_cast<Hd0815Processor &>(copy);
    c.followHost = true;
    c.beat = false;
    c.dawMode = false;
    c.splitOuts = split;
    c.muteMask = muteMask.load();
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new Hd0815Processor(); }
