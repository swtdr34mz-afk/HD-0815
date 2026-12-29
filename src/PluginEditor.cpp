/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
#include "PluginEditor.h"
#include "WindowSize.h"
#include "Presets.h"

namespace hdui
{
namespace
{
const juce::Colour YELLOW(0xffd8d4cc), AMBER(0xffff4a2a);
}

juce::Rectangle<float> Bar::box(int b) const
{
    static const float X[NB][2] = {{14, 40}, {60, 40}, {110, 262}, {382, 70}, {700, 104}, {812, 44}, {866, 32}, {960, 32}, {1060, 112}, {1286, 46}, {1340, 46}, {1180, 64}, {466, 72}, {544, 72}};
    return {X[b][0], 7.0f, X[b][1], (float)H - 14.0f};
}

void Bar::timerCallback()
{
    int n = proc.getCurrentProgram();
    auto t = juce::String(n + 1).paddedLeft('0', 2) + "  " + proc.getProgramName(n) + (proc.kitEdited() ? "  *" : "");
    if (t != shown || seenVersion != proc.history.version) {
        seenVersion = proc.history.version;
        shown = t;
        repaint();
    }
}

void Bar::paint(juce::Graphics &g)
{
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2a2723), 0, 0, juce::Colour(0xff171513), 0, (float)H, false));
    g.fillAll();
    g.setColour(juce::Colour(0xff080706));
    g.fillRect(0.0f, (float)H - 2.0f, (float)getWidth(), 2.0f);
    auto mouse = getMouseXYRelative().toFloat();
    for (int b = 0; b < NB; ++b) {
        auto r = box(b);
        bool over = isMouseOver() && r.contains(mouse);
        if (b == B_LAMP) {
            /* the lamp's field: the panel seen from above, the lamp's dot (drag it), its shadow side */
            const auto &L = art::light();
            float u = lampMoving ? lampPreview.x : L.u, v = lampMoving ? lampPreview.y : L.v;
            g.setColour(juce::Colour(0xff0d0e10));
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(juce::Colour(over ? 0xff5a5650 : 0xff34322e));
            g.drawRoundedRectangle(r.reduced(0.5f), 4.0f, 1.0f);
            auto c = r.getCentre();
            const float R = r.getHeight() * 0.42f;
            auto mini = juce::Rectangle<float>(R * 1.3f, R * 0.75f).withCentre(c);
            g.setColour(juce::Colour(0x70000000));
            g.fillRect(mini.translated(-u * 3.0f, -v * 3.0f));
            g.setColour(juce::Colour(0xffcbc8c0));
            g.fillRect(mini);
            auto lp = c + juce::Point<float>(u * r.getWidth() * 0.42f, v * R);
            juce::Colour lc = L.warm >= 0 ? juce::Colours::white.interpolatedWith(juce::Colour(0xffffb060), L.warm)
                                          : juce::Colours::white.interpolatedWith(juce::Colour(0xff8cc4ff), -L.warm);
            g.setGradientFill(juce::ColourGradient(lc.withAlpha(0.6f), lp.x, lp.y, lc.withAlpha(0.0f), lp.x + 9.0f, lp.y, true));
            g.fillEllipse(lp.x - 9.0f, lp.y - 9.0f, 18.0f, 18.0f);
            g.setColour(lc);
            g.fillEllipse(lp.x - 2.6f, lp.y - 2.6f, 5.2f, 5.2f);
            continue;
        }
        if (b == B_WARM || b == B_HARD) {
            /* a small knob: COLOUR (warm left, cool right), SHADOW (soft left, hard right) */
            auto c = r.getCentre();
            const float R = r.getWidth() * 0.5f - 2.0f;
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff4a4845), c.x - R, c.y - R, juce::Colour(0xff17161a), c.x + R, c.y + R, false));
            g.fillEllipse(r.reduced(2.0f));
            g.setColour(juce::Colour(over ? 0xff8a847a : 0xff0a0a0b));
            g.drawEllipse(r.reduced(2.0f), 1.2f);
            const float a = (knobValue(b) * 2.0f - 1.0f) * 2.4f;
            g.setColour(juce::Colour(0xffeae2d2));
            g.drawLine(c.x + std::sin(a) * R * 0.25f, c.y - std::cos(a) * R * 0.25f, c.x + std::sin(a) * R * 0.85f, c.y - std::cos(a) * R * 0.85f, 2.0f);
            continue;
        }
        if (b == B_KIT) {
            /* the kit: an LED window; a click lists them all */
            g.setColour(juce::Colour(0xff0b0806));
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(juce::Colour(over ? 0xff6a5a40 : 0xff3c3428));
            g.drawRoundedRectangle(r.reduced(0.5f), 4.0f, 1.2f);
            g.setColour(AMBER);
            g.setFont(font(19.0f, true));
            g.drawFittedText(shown, r.reduced(14, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
            g.setColour(AMBER.darker(0.5f));
            g.setFont(font(15.0f, true));
            g.drawText(juce::String::fromUTF8("\xe2\x96\xbe"), r.removeFromRight(28.0f), juce::Justification::centred);
            continue;
        }
        g.setGradientFill(juce::ColourGradient(juce::Colour(over ? 0xff4a4640 : 0xff3a3732), r.getX(), r.getY(),
                                               juce::Colour(over ? 0xff34312c : 0xff272521), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, 5.0f);
        g.setColour(juce::Colour(0x30ffffff));
        g.drawHorizontalLine((int)r.getY() + 1, r.getX() + 4, r.getRight() - 4);
        g.setColour(juce::Colour(0xff0c0b0a));
        g.drawRoundedRectangle(r, 5.0f, 1.2f);
        g.setColour(juce::Colour(0xffeae2d2));
        g.setFont(font(17.0f, true));
        if ((b == B_UNDO && !proc.history.canUndo()) || (b == B_REDO && !proc.history.canRedo()))
            g.setColour(juce::Colour(0xff7a746a));
        juce::String t = b == B_PREV ? juce::String::fromUTF8("\xe2\x97\x80") : b == B_NEXT ? juce::String::fromUTF8("\xe2\x96\xb6")
                         : b == B_SAVE ? "SAVE" : b == B_UNDO ? "UNDO" : b == B_REDO ? "REDO" : b == B_SMALLER ? "A-" : b == B_BIGGER ? "A+"
                         : b == B_SCENE ? juce::String(art::sceneName(art::light().scene)) + (art::light().custom ? " *" : "")
                         : b == B_SETUP ? (proc.dawMode.load() || proc.beat.load() ? juce::String("DAW") : juce::String("SETUP"))
                         : (art::isHQ() ? "GFX: HQ" : "GFX: SQ");
        g.drawFittedText(t, r.toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }
    g.setColour(YELLOW);
    g.setFont(font(15.0f, true));
    g.drawText("LIGHT", juce::Rectangle<float>(648, 0, 50, (float)H), juce::Justification::centredLeft);
    g.drawText("SIZE", juce::Rectangle<float>(1246, 0, 36, (float)H), juce::Justification::centredRight);
    g.setColour(juce::Colour(0xff8f8676));
    g.setFont(font(12.5f, true));
    g.drawText("COLOUR", juce::Rectangle<float>(900, 0, 56, (float)H), juce::Justification::centredLeft);
    g.drawText("SHADOW", juce::Rectangle<float>(994, 0, 60, (float)H), juce::Justification::centredLeft);
}

void Bar::kitMenu()
{
    juce::PopupMenu m;
    int cur = proc.getCurrentProgram();
    m.addSectionHeader("FACTORY KITS");
    for (int i = 0; i < pk::NFACTORY_KITS; ++i)
        m.addItem(1 + i, juce::String(i + 1).paddedLeft('0', 2) + "  " + pk::FACTORY_KITS[i].name, true, cur == i);
    m.addSeparator();
    m.addSectionHeader("YOUR KITS");
    if (proc.userKits.empty())
        m.addItem(-1, "(none yet: SAVE makes one)", false);
    for (int i = 0; i < (int)proc.userKits.size(); ++i) {
        int n = pk::NFACTORY_KITS + i;
        m.addItem(1 + n, juce::String(n + 1).paddedLeft('0', 2) + "  " + proc.userKits[(size_t)i].name, true, cur == n);
    }
    m.addSeparator();
    m.addItem(10000, "Open the kits folder");
    m.addItem(10001, "Read the kits folder again");
    juce::Component::SafePointer<Bar> sp(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(box(B_KIT).toNearestInt())),
                    [this, sp](int r) {
                        if (sp == nullptr) return;   /* (the window was closed while the menu was open) */
                        if (r == 10000) {
                            auto f = Hd0815Processor::kitFolder();
                            f.createDirectory();
                            f.startAsProcess();
                        } else if (r == 10001)
                            proc.loadUserKits();
                        else if (r >= 1)
                            proc.setCurrentProgram(r - 1);
                        timerCallback();
                    });
}

void Bar::saveDialog()
{
    dialog = std::make_unique<juce::AlertWindow>("SAVE KIT", "The sound of all four voices (switches, knobs, LFO assignments), as your own kit:", juce::MessageBoxIconType::NoIcon);
    juce::String suggest = proc.getProgramName(proc.getCurrentProgram());
    dialog->addTextEditor("name", suggest.startsWith("MY ") ? suggest : "MY " + suggest, "Name");
    dialog->addButton("SAVE", 1, juce::KeyPress(juce::KeyPress::returnKey));
    dialog->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    juce::Component::SafePointer<Bar> sp(this);
    dialog->enterModalState(true, juce::ModalCallbackFunction::create([this, sp](int r) {
        if (sp == nullptr) return;                   /* (the window was closed while the dialog was open) */
        if (r == 1 && dialog) {
            auto name = dialog->getTextEditorContents("name");
            if (proc.saveKit(name) < 0)
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "SAVE KIT",
                                                       "Could not write into " + Hd0815Processor::kitFolder().getFullPathName());
        }
        timerCallback();
    }), false);
}

void Bar::mouseDown(const juce::MouseEvent &e)
{
    int b = -1;
    for (int i = 0; i < NB; ++i)
        if (box(i).contains(e.position))
            b = i;
    int n = proc.getNumPrograms();
    switch (b) {
    case B_PREV: proc.setCurrentProgram((proc.getCurrentProgram() + n - 1) % n); break;
    case B_NEXT: proc.setCurrentProgram((proc.getCurrentProgram() + 1) % n); break;
    case B_KIT: kitMenu(); break;
    case B_SAVE: saveDialog(); break;
    case B_UNDO: proc.history.undo(); break;
    case B_REDO: proc.history.redo(); break;
    case B_SCENE: {
        auto l = art::scene((art::light().scene + 1) % art::NSCENES);
        applyLight(l, true);
        break;
    }
    case B_SETUP: {   /* the drum update's settings: MODE, OUTS, the MIDI map (each kept with the project) */
        juce::PopupMenu m;
        m.addSectionHeader("MODE");
        m.addItem(1, "DAWLESS - the sequencer plays", true, !proc.dawMode.load() && !proc.beat.load());
        m.addItem(2, "DAW - the DAW plays the voices by notes", true, proc.dawMode.load());
        if (proc.beat.load()) m.addItem(9, "BEAT - D4WN leads this machine", false, true);
        m.addSectionHeader("OUTS");
        m.addItem(3, "MIX - every voice in the main output", true, !proc.splitOuts.load());
        m.addItem(4, "SPLIT - a voice with its own output only there", true, proc.splitOuts.load());
        m.addSectionHeader("MIDI NOTES");
        m.addItem(5, "General MIDI (kick 36, snare 38, hats 42 / 46)", true, proc.gmMap.load());
        m.addItem(6, "Old map (36 - 39)", true, !proc.gmMap.load());
        juce::Component::SafePointer<Bar> self(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(box(B_SETUP).toNearestInt())), [self](int r) {
            if (self == nullptr || r <= 0) return;
            auto &p = self->proc;
            if (r <= 2) { p.dawMode = r == 2; p.beat = false; } else if (r <= 4) p.splitOuts = r == 4; else p.gmMap = r == 5;
            self->repaint();
        });
        break;
    }
    case B_HQ: {
        bool hq = !art::isHQ();
        art::setHQ(hq);
        Hd0815Processor::remember({{"hq", hq ? 1.0 : 0.0}});
        if (onLight)
            onLight(true);
        break;
    }
    case B_LAMP:
    case B_WARM:
    case B_HARD:
        dragging = b;
        dragStart = knobValue(b);
        if (b == B_LAMP)
            mouseDrag(e);
        break;
    case B_SMALLER: if (onSize) onSize(-0.1f); break;
    case B_BIGGER: if (onSize) onSize(0.1f); break;
    default: break;
    }
    timerCallback();
    repaint();
}

juce::String Bar::tipAt(juce::Point<int> pt) const
{
    return box(B_UNDO).contains(pt.toFloat()) ? "BAR UNDO" : box(B_REDO).contains(pt.toFloat()) ? "BAR REDO" : "";
}

float Bar::knobValue(int b) const
{
    const auto &L = art::light();
    return b == B_HARD ? L.hard : 0.5f - 0.5f * L.warm;
}

void Bar::applyLight(const art::Light &l, bool render)
{
    art::setLight(l);
    Hd0815Processor::remember({{"lightScene", (double)l.scene}, {"lampU", (double)l.u}, {"lampV", (double)l.v},
                               {"lightWarm", (double)l.warm}, {"lightHard", (double)l.hard}, {"lightCustom", l.custom ? 1.0 : 0.0}});
    if (onLight)
        onLight(render);
    repaint();
}

void Bar::restoreLight()
{
    art::setHQ(Hd0815Processor::setting("hq", 1.0) > 0.5);
    auto l = art::scene((int)Hd0815Processor::setting("lightScene", 0));
    l.u = (float)Hd0815Processor::setting("lampU", l.u);
    l.v = (float)Hd0815Processor::setting("lampV", l.v);
    l.warm = (float)Hd0815Processor::setting("lightWarm", l.warm);
    l.hard = (float)Hd0815Processor::setting("lightHard", l.hard);
    l.custom = Hd0815Processor::setting("lightCustom", 0.0) > 0.5;
    art::setLight(l);
}

void Bar::mouseDrag(const juce::MouseEvent &e)
{
    if (dragging == B_LAMP) {
        /* the lamp: anywhere over the panel (shown here at once, the panel made again when let go) */
        auto r = box(B_LAMP);
        lampPreview = {juce::jlimit(-1.0f, 1.0f, (e.position.x - r.getCentreX()) / (r.getWidth() * 0.42f)),
                       juce::jlimit(-1.0f, 1.0f, (e.position.y - r.getCentreY()) / (r.getHeight() * 0.42f))};
        lampMoving = true;
        repaint();
    } else if (dragging == B_WARM || dragging == B_HARD) {
        float v = juce::jlimit(0.0f, 1.0f, dragStart - (float)e.getDistanceFromDragStartY() / 120.0f + (float)e.getDistanceFromDragStartX() / 120.0f);
        auto l = art::light();
        if (dragging == B_HARD)
            l.hard = v;
        else
            l.warm = 1.0f - 2.0f * v;
        l.custom = true;
        /* (the colour at once; the shadow's hardness when let go: it is rendered) */
        if (dragging == B_WARM)
            applyLight(l, false);
        else {
            art::setLight(l);
            repaint();
        }
    }
}

void Bar::mouseUp(const juce::MouseEvent &)
{
    if (dragging == B_LAMP && lampMoving) {
        lampMoving = false;
        auto l = art::light();
        l.u = lampPreview.x;
        l.v = lampPreview.y;
        l.custom = true;
        applyLight(l, true);
    } else if (dragging == B_HARD)
        applyLight(art::light(), true);
    dragging = -1;
}

void Bar::mouseDoubleClick(const juce::MouseEvent &e)
{
    /* a double click on the light's controls: back to the scene's own */
    for (int b : {(int)B_LAMP, (int)B_WARM, (int)B_HARD})
        if (box(b).contains(e.position)) {
            dragging = -1;
            lampMoving = false;
            applyLight(art::scene(art::light().scene), true);
        }
}
} // namespace hdui

Hd0815Editor::Hd0815Editor(Hd0815Processor &p) : AudioProcessorEditor(p), proc(p), panel((hdui::Bar::restoreLight(), p))
{
    setWantsKeyboardFocus(true);
    bar.onLight = [this](bool render) { panel.lightChanged(render); };
    addAndMakeVisible(bar);
    addAndMakeVisible(holder);
    holder.addAndMakeVisible(panel);
    zoom = std::make_unique<szoom::Driver>(holder, panel, (float)hdui::Panel::W, (float)hdui::Panel::H, juce::Colour(0xffe8e4dc),
                                           juce::Colour(0xff141414), &panel.sharp);
    zoom->setSections(panel.zoomSections());
    const double W = hdui::Panel::W, H = hdui::Panel::H + hdui::Bar::H;
    /* as large as fits the screen at most */
    auto area = juce::Rectangle<int>(0, 0, 1920, 1080);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        area = d->userArea;
    double fit = juce::jlimit(0.4, 2.0, juce::jmin((area.getWidth() - 40) / W, (area.getHeight() - 90) / H));
    /* the size it was left at - read before the limits below resize the empty window; a new instance: the size last
     * used anywhere */
    const double kept = (double)proc.uiScale.load();
    const bool keptSet = proc.uiScaleSet.load();
    setResizable(true, true);
    setResizeLimits((int)(W * 0.4), (int)(H * 0.4), (int)(W * fit), (int)(H * fit));
    if (auto *c = getConstrainer())
        c->setFixedAspectRatio(W / H);
    double s = keptSet ? kept : winsize::last(juce::jmin(fit, 0.9));
    s = juce::jlimit(0.4, fit, s);
    bar.onSize = [this, fit](float d) {
        double sc = juce::jlimit(0.4, fit, (double)getWidth() / hdui::Panel::W + d);
        setSize((int)std::lround(hdui::Panel::W * sc), (int)std::lround((hdui::Panel::H + hdui::Bar::H) * sc));
    };
    sized = true;
    setSize((int)std::lround(W * s), (int)std::lround(H * s));
    help.withManual(kManual, juce::String::fromUTF8("HD-0815"));
    addAndMakeVisible(help);
    help.place(0.86f, -(hdui::Bar::H * 0.5f / (float)hdui::Panel::W), 26.0f / (float)hdui::Panel::W);
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        swtd::Found f;
        if (&c == &bar) { f.label = bar.tipAt(pt); return f; }
        for (auto *k = &c; k != nullptr && k != this; k = k->getParentComponent()) {
            if (dynamic_cast<hdui::Panel *>(k->getParentComponent()) == nullptr) continue;
            if (auto *p = hdui::Panel::paramOf(*k)) { f.param = p; f.label = k->getName(); break; }
            if (k->getName().isNotEmpty()) { f.label = k->getName(); break; }
        }
        return f;
    });
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on, HiDPI included */
}

Hd0815Editor::~Hd0815Editor()
{
    /* (the size, once more on closing: the next instance opens as large as this one was left) */
    winsize::remember((double)proc.uiScale.load());
}

void Hd0815Editor::resized()
{
    help.place(0.86f, -(hdui::Bar::H * 0.5f / (float)hdui::Panel::W), 26.0f / (float)hdui::Panel::W);
    float s = (float)getWidth() / (float)hdui::Panel::W;
    int barH = (int)std::lround(hdui::Bar::H * s);
    bar.setTransform(juce::AffineTransform::scale(s));
    bar.setBounds(0, 0, hdui::Panel::W, hdui::Bar::H);
    holder.setBounds(0, barH, getWidth(), juce::jmax(1, getHeight() - barH));
    panel.setBounds(0, 0, hdui::Panel::W, hdui::Panel::H);
    if (zoom)
        zoom->resized();
    if (!sized)
        return;
    proc.uiScale = s;
    proc.uiScaleSet = true;
    winsize::remember((double)s);
}

juce::AudioProcessorEditor *Hd0815Processor::createEditor() { return new Hd0815Editor(*this); }
