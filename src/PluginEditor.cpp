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
    static const float X[NB][2] = {{14, 40}, {60, 40}, {110, 430}, {552, 90}, {1286, 46}, {1340, 46}};
    return {X[b][0], 7.0f, X[b][1], (float)H - 14.0f};
}

void Bar::timerCallback()
{
    int n = proc.getCurrentProgram();
    auto t = juce::String(n + 1).paddedLeft('0', 2) + "  " + proc.getProgramName(n) + (proc.kitEdited() ? "  *" : "");
    if (t != shown) {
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
        juce::String t = b == B_PREV ? juce::String::fromUTF8("\xe2\x97\x80") : b == B_NEXT ? juce::String::fromUTF8("\xe2\x96\xb6")
                         : b == B_SAVE ? "SAVE" : b == B_SMALLER ? "A-" : "A+";
        g.drawFittedText(t, r.toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }
    g.setColour(YELLOW);
    g.setFont(font(15.0f, true));
    g.drawText("KIT", juce::Rectangle<float>(660, 0, 50, (float)H), juce::Justification::centredLeft);
    g.drawText("SIZE", juce::Rectangle<float>(1210, 0, 66, (float)H), juce::Justification::centredRight);
    g.setColour(juce::Colour(0xff8f8676));
    g.setFont(font(13.0f, false));
    g.drawText("click a section's name to zoom in", juce::Rectangle<float>(760, 0, 400, (float)H), juce::Justification::centredLeft);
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
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(box(B_KIT).toNearestInt())),
                    [this](int r) {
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
    dialog->enterModalState(true, juce::ModalCallbackFunction::create([this](int r) {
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
    case B_SMALLER: if (onSize) onSize(-0.1f); break;
    case B_BIGGER: if (onSize) onSize(0.1f); break;
    default: break;
    }
    timerCallback();
    repaint();
}
} // namespace hdui

Hd0815Editor::Hd0815Editor(Hd0815Processor &p) : AudioProcessorEditor(p), proc(p), panel(p)
{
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
}

Hd0815Editor::~Hd0815Editor()
{
    /* (the size, once more on closing: the next instance opens as large as this one was left) */
    winsize::remember((double)proc.uiScale.load());
}

void Hd0815Editor::resized()
{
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
