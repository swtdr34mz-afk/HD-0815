/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
/* The window: the bar on top (the kit: back / next, its name - a click lists them all -, SAVE, the size A- / A+) and
 * the panel (ui/Panel.h) under it, scaled to the window's width; the window keeps its shape. Its size is kept with the
 * project, and a new instance opens at the size last used. The section zoom: a click on a section's name (a magnifier
 * shows under the mouse) brings it up as large as the window allows, sharp and playable; the X, ESC or a click beside
 * it goes back. */
#pragma once
#include "TipsText.h"
#include "ManualText.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "SectionZoom.h"
#include "ui/Panel.h"
#include "ui/Art.h"
#include "../common/SwtdPicture.h"

namespace hdui
{
class Bar : public juce::Component, private juce::Timer
{
public:
    static constexpr int H = 46;
    explicit Bar(Hd0815Processor &p) : proc(p)
    {
        timerCallback();
        startTimerHz(8);
    }
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseMove(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    std::function<void(float)> onSize;           /* A- / A+ */
    std::function<void(bool)> onLight;           /* the light changed (true: the panel made again) */
    /* the light as it was left (the settings), set before the panel is drawn */
    static void restoreLight();
    juce::String tipAt(juce::Point<int> pt) const;
    void openKitMenu() { kitMenu(); }             /* (for the tests) */
    void openSaveDialog() { saveDialog(); }

private:
    enum { B_PREV, B_NEXT, B_KIT, B_SAVE, B_SCENE, B_LAMP, B_WARM, B_HARD, B_HQ, B_SMALLER, B_BIGGER, B_SETUP, B_UNDO, B_REDO, NB };
    int dragging = -1;
    float dragStart = 0.0f;
    juce::Point<float> lampPreview;
    bool lampMoving = false;
    void applyLight(const art::Light &l, bool render);
    float knobValue(int b) const;
    juce::Rectangle<float> box(int b) const;
    void timerCallback() override;
    void kitMenu();
    void saveDialog();
    Hd0815Processor &proc;
    juce::String shown;
    int seenVersion = -1;
    std::unique_ptr<juce::AlertWindow> dialog;
};
} // namespace hdui

class Hd0815Editor : public juce::AudioProcessorEditor
{
public:
    explicit Hd0815Editor(Hd0815Processor &);
    ~Hd0815Editor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0d0c0a)); }
    void resized() override;
    bool keyPressed(const juce::KeyPress &k) override { return proc.history.key(k); }
    hdui::Panel &getPanel() { return panel; }
    hdui::Bar &getBar() { return bar; }
    szoom::Driver &getZoom() { return *zoom; }

private:
    Hd0815Processor &proc;
    hdui::Bar bar{proc};
    juce::Component holder;                       /* (the panel's place, under the bar: the zoom works in it) */
    hdui::Panel panel;
    std::unique_ptr<szoom::Driver> zoom;
    bool sized = false;
private:
/* tooltips (the control under the mouse: its name and the manual's line) and the ? button (SwtdHelp.h) */
    swtd::Tips tips { this, "hd-0815", kTips };
    swtd::HelpButton help { "hd-0815" };
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
};
