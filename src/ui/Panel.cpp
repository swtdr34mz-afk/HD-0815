/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
#include "Panel.h"
#include "Render.h"
#include "Art.h"
#include "BinaryData.h"
#include <cmath>
#include <map>
#include <tuple>

using namespace pk;
using dfui::renderKnob;
using dfui::renderKey;
using dfui::renderRectButton;
using dfui::shadowMargin;

namespace hdui
{
juce::Font font(float size, bool bold)
{
    static juce::Typeface::Ptr semi = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
    static juce::Typeface::Ptr bld = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize);
    return juce::Font(juce::FontOptions(bold ? bld : semi).withHeight(size));
}

namespace
{
const juce::Colour INK(0xff161616);           /* the print: black on the light coat */
const juce::Colour INK_SOFT(0xff4a4844);      /* the second legends */
const juce::Colour COAT(0xffc9c6bf);          /* (the coat under the switches: their reflection) */
const juce::Colour LED_RED(0xffff2a14), LED_AMBER(0xffffa11c);
constexpr float KNOB_ARC = 2.618f;            /* +-150 degrees */

/* the layout (panel units) */
constexpr float TOP = 34.0f, HEAD_H = 26.0f;
constexpr float VX0 = 44.0f, VW = 212.0f;     /* the four voices */
constexpr float MX0 = 44.0f + 4.0f * 212.0f + 12.0f, MX1 = 1374.0f;   /* the master section */
constexpr float SECT_BOTTOM = 488.0f;
constexpr float SW_Y = 156.0f;                /* the switches */
constexpr float KROW[4] = {236.0f, 310.0f, 384.0f, 458.0f - 6.0f};
constexpr float VKD = 40.0f;                  /* the voice knobs */
constexpr float SEQ_Y0 = 548.0f, SEQ_DY = 60.0f;
constexpr float STEP_X0 = 350.0f, STEP_DX = 56.0f;
constexpr float TAP_X = 1262.0f;
constexpr float FN_X[4] = {78.0f, 138.0f, 198.0f, 258.0f};

float seqY(int r) { return SEQ_Y0 + SEQ_DY * (float)r; }
float stepX(int s) { return STEP_X0 + STEP_DX * (float)s + (s >= 8 ? 6.0f : 0.0f); }
float vLeft(int v) { return VX0 + VW * (float)v; }
float vKnobX(int v, int col) { return vLeft(v) + (col == 0 ? 62.0f : 150.0f); }
float mCol(float c) { return MX0 + (MX1 - MX0) / 6.0f * (c + 0.5f); }
float physScale(juce::Graphics &g) { return g.getInternalContext().getPhysicalPixelScaleFactor(); }

void text(juce::Graphics &g, const juce::String &s, float cx, float cy, float size, juce::Colour c, bool bold = true, float w = 160.0f)
{
    /* (printed larger than set: the small print most, so it reads on a 1080p screen too; squeezed a little, never
       cut, where the place is narrow) */
    size = size < 10.0f ? juce::jmin(12.5f, size * 1.4f) : size < 13.0f ? size * 1.2f : size;
    g.setColour(c);
    auto f = font(size, bold);
    const float tw = juce::GlyphArrangement::getStringWidth(f, s);
    if (tw > w - 4.0f && tw > 0.0f) f = f.withHorizontalScale(juce::jmax(0.7f, (w - 4.0f) / tw));
    g.setFont(f);
    g.drawText(s, juce::Rectangle<float>(cx - w * 0.5f, cy - size, w, size * 2.0f), juce::Justification::centred, false);
}

/* the voice knobs' places: TUNE DECAY / PARAM 1 PARAM 2 / CUTOFF DRIVE / FX SEND LEVEL */
const int KCOL[NKNOB] = {0, 1, 0, 1, 0, 1, 0, 1}, KROWI[NKNOB] = {0, 0, 1, 1, 2, 2, 3, 3};

/* the master's controls */
enum MKind { M_KNOB, M_BIG, M_STEP, M_SWITCH };
struct MCtl {
    int param;
    float col, y;
    MKind kind;
    const char *label;
};
constexpr float MROW_A = 136.0f, MROW_B = 298.0f, MROW_C = 428.0f;
const MCtl MCTL[] = {
    {P_TEMPO, 0.5f, MROW_A, M_BIG, "TEMPO"},      {P_VOLUME, 4.5f, MROW_A, M_BIG, "VOLUME"},
    {P_DLY_TIME, 0, MROW_B, M_KNOB, "TIME"},      {P_DLY_FB, 1, MROW_B, M_KNOB, "FEEDBACK"},
    {P_DLY_SYNC, 2, MROW_B, M_SWITCH, "SYNC"},    {P_LFO_RATE, 3, MROW_B, M_KNOB, "RATE"},
    {P_LFO_WAVE, 4, MROW_B, M_STEP, "WAVE"},      {P_MODLVL, 5, MROW_B, M_KNOB, "MOD LVL"},
    {P_CO_THRESH, 0, MROW_C, M_KNOB, "THRESHOLD"}, {P_CO_RELEASE, 1, MROW_C, M_KNOB, "RELEASE"},
    {P_CO_AMOUNT, 2, MROW_C, M_KNOB, "COMP"},     {P_CO_GAIN, 3, MROW_C, M_KNOB, "GAIN"},
    {P_LFO_SYNC, 5, MROW_C, M_SWITCH, "LFO SYNC"},
};

/* the function buttons: the grid at the left, rows 1..3 (row 0: the transport keys) */
struct FnDef {
    int fn;
    const char *label, *shiftLabel;
    int col, row;
};
const FnDef FNS[] = {
    {Panel::F_LAST, "LAST", "MASTER", 0, 1},   {Panel::F_SPEED, "SPEED", "", 1, 1},
    {Panel::F_SHUFFLE, "SHUFFLE", "", 2, 1},   {Panel::F_GROOVE, "GROOVE", "", 3, 1},
    {Panel::F_DIR, "PLAY MODE", "", 0, 2},     {Panel::F_RATCHET, "RATCHET", "", 1, 2},
    {Panel::F_ODDS1, "ODDS 1", "", 2, 2},      {Panel::F_ODDS2, "ODDS 2", "", 3, 2},
    {Panel::F_PROB, "PROB", "", 0, 3},         {Panel::F_CLEAR, "CLEAR", "ALL", 1, 3},
    {Panel::F_MOD, "MOD", "", 2, 3},           {Panel::F_PATTERN, "PATTERN", "CHAIN CLR", 3, 3},
};
const char *const FN_NAME[Panel::NFN] = {"", "LAST", "SPED", "SHUF", "GROV", "DIR", "RAT", "OD 1", "OD 2", "PROB", "CLR", "MOD", "PAT"};
} // namespace

/* ========================================================================================= Knob === */
struct Panel::Knob : juce::Component
{
    juce::RangedAudioParameter *param;
    std::unique_ptr<juce::ParameterAttachment> att;
    float d;
    dfui::KnobStyle style;
    uint32_t seed;
    art::Tone tone = art::BLACK;
    int steps = 0;
    float value = 0.0f, dragStart = 0.0f, shownV = 0.0f;
    int dragY = 0;
    bool shownOnce = false;
    /* a voice knob: its voice and knob (else -1) - the lock and the record go through these */
    int voice = -1, knob = -1;
    std::function<float()> lockGet;                  /* the lock being edited: its value, or -1 */
    std::function<void(float)> lockSet, recorded, toAll;

    Knob(juce::RangedAudioParameter *p, float cx, float cy, float dia, dfui::KnobStyle st, uint32_t sd, int nSteps = 0)
        : param(p), d(dia), style(st), seed(sd), steps(nSteps)
    {
        float m = shadowMargin(d);
        setBounds(juce::Rectangle<float>(cx - d * 0.5f - m, cy - d * 0.5f - m, d + 2 * m, d + 2 * m).getSmallestIntegerContainer());
        att = std::make_unique<juce::ParameterAttachment>(*param, [this](float v) {
            value = param->convertTo0to1(v);
            refresh();
        });
        att->sendInitialUpdate();
    }
    /* -1: not locking; -2: locking, this knob not locked yet (its panel value shown); else the lock's value */
    float locked() const { return lockGet ? lockGet() : -1.0f; }
    bool locking() const { return locked() != -1.0f; }
    void refresh()
    {
        float l = locked();
        float s = l >= 0.0f ? l : value;
        if (std::fabs(s - shownV) > 1e-4f || !shownOnce) {
            shownOnce = true;
            shownV = s;
            repaint();
        }
    }
    float pos() const
    {
        if (steps > 1)
            return (float)juce::jlimit(0, steps - 1, (int)std::lround(shownV * (float)(steps - 1))) / (float)(steps - 1);
        return shownV;
    }
    /* (the knob's body is rendered into the panel, with its shadow: here only the line printed on its top) */
    juce::Rectangle<float> square() const { return juce::Rectangle<float>(d / 0.84f, d / 0.84f).withCentre(getLocalBounds().toFloat().getCentre()); }
    void paint(juce::Graphics &g) override
    {
        art::knobPointer(g, square(), pos(), KNOB_ARC / juce::MathConstants<float>::pi, tone);
        if (locking()) {
            /* locking: a red ring round the knob's foot */
            auto c = getLocalBounds().toFloat().getCentre();
            g.setColour(LED_RED.withAlpha(0.8f));
            g.drawEllipse(juce::Rectangle<float>(d + 9.0f, d + 9.0f).withCentre(c), 1.8f);
        }
    }
    bool hitTest(int x, int y) override
    {
        return getLocalBounds().toFloat().getCentre().getDistanceFrom({(float)x, (float)y}) < d * 0.58f;
    }
    void set(float v)
    {
        v = juce::jlimit(0.0f, 1.0f, v);
        if (locking() && lockSet) {
            lockSet(v);
            refresh();
            return;
        }
        att->setValueAsPartOfGesture(param->convertFrom0to1(v));
        if (recorded)
            recorded(v);
        if (toAll)
            toAll(v);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) {
            if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
                if (auto *ctx = ed->getHostContext())
                    if (auto menu = ctx->getContextMenuForParameter(param))
                        menu->showNativeMenu(ed->getMouseXYRelative());
            return;
        }
        float l = locked();
        dragStart = l >= 0.0f ? l : value;
        dragY = e.getScreenY();
        att->beginGesture();
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu())
            return;
        float range = e.mods.isShiftDown() ? 900.0f : 220.0f;
        set(dragStart + (float)(dragY - e.getScreenY()) / range);
    }
    void mouseUp(const juce::MouseEvent &e) override
    {
        if (!e.mods.isPopupMenu())
            att->endGesture();
    }
    void mouseDoubleClick(const juce::MouseEvent &e) override
    {
        if (!e.mods.isPopupMenu() && !locking())
            att->setValueAsCompleteGesture(param->convertFrom0to1(param->getDefaultValue()));
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        float stepSize = steps > 1 ? 1.0f / (float)(steps - 1) : 0.05f;
        float base = locked() >= 0.0f ? locked() : value;
        float v = base + (w.deltaY > 0 ? stepSize : -stepSize) * (steps > 1 ? 1.0f : std::fabs(w.deltaY) * 4.0f);
        att->beginGesture();
        set(v);
        att->endGesture();
    }
};

/* ======================================================================================= Switch === */
struct Panel::Switch : juce::Component
{
    juce::RangedAudioParameter *param;
    std::unique_ptr<juce::ParameterAttachment> att;
    int n, pos = 0;
    uint32_t seed;
    bool inv = false;                              /* an ON / OFF switch: up is ON */
    static constexpr float SIZE = 1.2f;
    Switch(juce::RangedAudioParameter *p, int positions, float cx, float cy, uint32_t sd) : param(p), n(positions), seed(sd)
    {
        setBounds(juce::Rectangle<float>(cx - 24.0f, cy - 32.0f, 48.0f, 64.0f).getSmallestIntegerContainer());
        att = std::make_unique<juce::ParameterAttachment>(*param, [this](float v) {
            pos = juce::jlimit(0, n - 1, (int)std::lround(param->convertTo0to1(v) * (float)(n - 1)));
            if (inv)
                pos = n - 1 - pos;
            repaint();
        });
        att->sendInitialUpdate();
    }
    void paint(juce::Graphics &g) override
    {
        /* the traced chrome switch: washer, hex nut, threaded bushing, the lever thrown, its shadow in the lamp's light */
        art::toggleTraced(g, getLocalBounds().toFloat().getCentre(), SIZE, pos, n, (int)(seed % 3u), false);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) {
            if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
                if (auto *ctx = ed->getHostContext())
                    if (auto menu = ctx->getContextMenuForParameter(param))
                        menu->showNativeMenu(ed->getMouseXYRelative());
            return;
        }
        float y = e.position.y / (float)getHeight();
        int want = n == 3 ? (y < 0.38f ? 0 : (y > 0.62f ? 2 : 1)) : (y < 0.5f ? 0 : 1);
        if (want == pos && n == 2)
            want = 1 - pos;
        if (inv)
            want = n - 1 - want;
        att->setValueAsCompleteGesture(param->convertFrom0to1((float)want / (float)(n - 1)));
    }
};

/* ====================================================================================== Buttons === */
struct Panel::Btn : juce::Component
{
    float w = 30.0f, h = 20.0f;
    uint32_t seed;
    std::function<float()> lit;
    std::function<void()> onDown;
    juce::Image cache;
    float cacheLit = -1.0f, cacheScale = 0.0f, litNow = 0.0f;
    Btn(float cx, float cy, uint32_t sd) : seed(sd)
    {
        float m = shadowMargin(h) + h * 0.35f;
        setBounds(juce::Rectangle<float>(cx - w * 0.5f - m, cy - h * 0.5f - m, w + 2 * m, h + 2 * m).getSmallestIntegerContainer());
    }
    bool down = false;
    void paint(juce::Graphics &g) override
    {
        /* a dark square plastic button in its opening (rendered, its use, its shadow), its LED */
        auto cap = juce::Rectangle<float>(w, h).withCentre(getLocalBounds().toFloat().getCentre());
        art::buttonBody(g, cap, true, down, (int)(seed % 1000000u));
        art::led(g, {cap.getCentreX(), cap.getY() + 5.5f + (down ? 0.5f : 0.0f)}, 2.4f, litNow);
    }
    bool hitTest(int x, int y) override
    {
        auto c = getLocalBounds().toFloat().getCentre();
        return std::fabs((float)x - c.x) < w * 0.65f && std::fabs((float)y - c.y) < h * 0.8f;
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu())
            return;
        down = true;
        repaint();
        if (onDown)
            onDown();
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        down = false;
        repaint();
    }
    void update()
    {
        float l = lit ? lit() : 0.0f;
        if (std::fabs(l - litNow) > 0.05f) {
            litNow = l;
            repaint();
        }
    }
};

/* ========================================================================================= Keys === */
struct Panel::Key : juce::Component
{
    float w, h;
    uint32_t seed;
    bool dark;
    std::function<float()> lit;
    std::function<void()> onDown, onDouble;
    juce::Image cache, cacheDown;
    float cacheScale = 0.0f, litNow = 0.0f;
    bool down = false;
    Key(float cx, float cy, float kw, float kh, bool isDark, uint32_t sd) : w(kw), h(kh), seed(sd), dark(isDark)
    {
        float m = shadowMargin(h);
        setBounds(juce::Rectangle<float>(cx - w * 0.5f - m, cy - h * 0.5f - m, w + 2 * m, h + 2 * m).getSmallestIntegerContainer());
    }
    void paint(juce::Graphics &g) override
    {
        /* a square plastic key in its opening (rendered: its own shade and use, its traced shadow), its LED */
        auto cap = juce::Rectangle<float>(w, h).withCentre(getLocalBounds().toFloat().getCentre());
        art::buttonBody(g, cap, dark, down, (int)(seed % 1000000u));
        art::led(g, {cap.getCentreX(), cap.getY() + 7.0f + (down ? 0.6f : 0.0f)}, 3.0f, litNow);
    }
    bool hitTest(int x, int y) override
    {
        auto c = getLocalBounds().toFloat().getCentre();
        return std::fabs((float)x - c.x) < w * 0.55f && std::fabs((float)y - c.y) < h * 0.55f;
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu())
            return;
        down = true;
        repaint();
        if (e.getNumberOfClicks() >= 2 && onDouble)
            onDouble();
        else if (onDown)
            onDown();
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        down = false;
        repaint();
    }
    void update()
    {
        float l = lit ? lit() : 0.0f;
        if (std::fabs(l - litNow) > 0.03f) {
            litNow = l;
            repaint();
        }
    }
};

/* ========================================================================================== LEDs === */
struct Panel::Led : juce::Component
{
    std::function<float()> level;
    float shown = 0.0f;
    Led(float cx, float cy) { setBounds((int)(cx - 10), (int)(cy - 10), 20, 20); }
    void paint(juce::Graphics &g) override { art::led(g, getLocalBounds().toFloat().getCentre(), 3.8f, shown); }
    void update()
    {
        float l = level ? juce::jlimit(0.0f, 1.0f, level()) : 0.0f;
        if (std::fabs(l - shown) > 0.03f) {
            shown = l;
            repaint();
        }
    }
};

/* ======================================================================================= Display === */
/* four red seven-segment digits behind smoked glass: the tempo, or what the last touch set */
struct Panel::Display : juce::Component
{
    juce::String shown;
    juce::Image glass;
    float glassScale = 0.0f;
    explicit Display(juce::Rectangle<int> r) { setBounds(r); }
    static uint8_t segOf(juce::juce_wchar ch)
    {
        switch (juce::CharacterFunctions::toUpperCase(ch)) {
        case '0': case 'O': return 0x3f;
        case '1': case 'I': return 0x06;
        case '2': case 'Z': return 0x5b;
        case '3': return 0x4f;
        case '4': return 0x66;
        case '5': case 'S': return 0x6d;
        case '6': return 0x7d;
        case '7': return 0x07;
        case '8': return 0x7f;
        case '9': return 0x6f;
        case 'A': return 0x77;
        case 'B': return 0x7c;
        case 'C': return 0x39;
        case 'D': return 0x5e;
        case 'E': return 0x79;
        case 'F': return 0x71;
        case 'G': return 0x3d;
        case 'H': return 0x76;
        case 'J': return 0x1e;
        case 'K': return 0x75;
        case 'L': return 0x38;
        case 'M': return 0x37;
        case 'N': return 0x54;
        case 'P': return 0x73;
        case 'Q': return 0x67;
        case 'R': return 0x50;
        case 'T': return 0x78;
        case 'U': case 'V': case 'W': return 0x3e;
        case 'X': return 0x76;
        case 'Y': return 0x6e;
        case '-': return 0x40;
        case '_': return 0x08;
        case '=': return 0x48;
        case '/': return 0x52;
        default: return 0;
        }
    }
    static void digit(juce::Graphics &g, juce::Rectangle<float> r, uint8_t m, bool dp)
    {
        const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight(), t = w * 0.17f, sk = w * 0.12f;
        auto seg = [&](int i, float x0, float y0, float x1, float y1) {
            bool on = (m >> i) & 1;
            juce::Path p;
            bool hor = std::fabs(y1 - y0) < 0.5f;
            float s0 = sk * (1.0f - (y0 - y) / h), s1 = sk * (1.0f - (y1 - y) / h);
            if (hor) {
                p.startNewSubPath(x0 + s0 + t * 0.6f, y0);
                p.lineTo(x0 + s0 + t, y0 - t * 0.5f);
                p.lineTo(x1 + s1 - t, y1 - t * 0.5f);
                p.lineTo(x1 + s1 - t * 0.6f, y1);
                p.lineTo(x1 + s1 - t, y1 + t * 0.5f);
                p.lineTo(x0 + s0 + t, y0 + t * 0.5f);
            } else {
                p.startNewSubPath(x0 + s0, y0 + t * 0.6f);
                p.lineTo(x0 + s0 + t * 0.5f, y0 + t);
                p.lineTo(x1 + s1 + t * 0.5f, y1 - t);
                p.lineTo(x1 + s1, y1 - t * 0.6f);
                p.lineTo(x1 + s1 - t * 0.5f, y1 - t);
                p.lineTo(x0 + s0 - t * 0.5f, y0 + t);
            }
            p.closeSubPath();
            if (on) {
                g.setColour(LED_RED.withAlpha(0.25f));
                g.strokePath(p, juce::PathStrokeType(2.2f));
                g.setColour(LED_RED);
                g.fillPath(p);
            } else {
                g.setColour(juce::Colour(0xff2a0c08));
                g.fillPath(p);
            }
        };
        float my = y + h * 0.5f;
        seg(0, x, y, x + w, y);
        seg(1, x + w, y, x + w, my);
        seg(2, x + w, my, x + w, y + h);
        seg(3, x, y + h, x + w, y + h);
        seg(4, x, my, x, y + h);
        seg(5, x, y, x, my);
        seg(6, x, my, x + w, my);
        g.setColour(dp ? LED_RED : juce::Colour(0xff2a0c08));
        g.fillEllipse(x + w + t * 0.6f, y + h - t * 0.6f, t * 1.1f, t * 1.1f);
    }
    void paint(juce::Graphics &g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff0b0907));
        g.fillRoundedRectangle(b, 3.0f);
        auto win = b.reduced(3.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1c1210), win.getX(), win.getY(), juce::Colour(0xff0a0605), win.getX(), win.getBottom(), false));
        g.fillRoundedRectangle(win, 2.0f);
        /* the text, its dots folded into the digit before them */
        juce::String s;
        bool dots[8] = {};
        for (int i = 0; i < shown.length(); ++i) {
            if (shown[i] == '.' && s.isNotEmpty())
                dots[s.length() - 1] = true;
            else
                s += shown[i];
        }
        s = s.substring(0, 4);
        const int pad = 4 - s.length();
        const float dw = (win.getWidth() - 24.0f) / 4.0f;
        for (int i = 0; i < 4; ++i) {
            int k = i - pad;
            auto r = juce::Rectangle<float>(win.getX() + 12.0f + (float)i * dw + 2.0f, win.getY() + 8.0f, dw - 9.0f, win.getHeight() - 16.0f);
            digit(g, r, k >= 0 ? segOf(s[k]) : 0, k >= 0 && dots[k]);
        }
        float sc = physScale(g);
        if (glass.isNull() || std::fabs(sc - glassScale) > 0.01f) {
            glass = dfui::renderGlass(win.getWidth(), win.getHeight(), sc, 815u);
            glassScale = sc;
        }
        g.drawImage(glass, win);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.drawLine(win.getX() + 2.0f, win.getY() + 0.8f, win.getRight() - 2.0f, win.getY() + 0.8f, 0.8f);
    }
    void show(const juce::String &s)
    {
        if (s != shown) {
            shown = s;
            repaint();
        }
    }
};

/* ======================================================================================= Readout === */
/* a small amber matrix window over each voice: its engine (ALGO and MODE), and what PARAM 1 / 2 do there */
struct Panel::Readout : juce::Component
{
    Hd0815Processor &proc;
    int v;
    juce::String l1, l2;
    juce::Image glass;
    float glassScale = 0.0f;
    Readout(Hd0815Processor &p, int voice, juce::Rectangle<int> r) : proc(p), v(voice) { setBounds(r); }
    void update()
    {
        int a = stepOf(vp(v, VK_ALGO), proc.param(vp(v, VK_ALGO))->getValue());
        int m = stepOf(vp(v, VK_MODE), proc.param(vp(v, VK_MODE))->getValue());
        juce::String n1 = juce::String(a + 1) + "." + juce::String(m + 1) + " " + ALGO_NAME[v][a] + " / " + MODE_NAME[v][a][m];
        juce::String n2 = juce::String("P1 ") + P1_NAME[v][a] + "   P2 " + P2_NAME[v][a];
        if (n1 != l1 || n2 != l2) {
            l1 = n1;
            l2 = n2;
            repaint();
        }
    }
    void paint(juce::Graphics &g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff0b0907));
        g.fillRoundedRectangle(b, 3.0f);
        auto win = b.reduced(2.5f);
        g.setColour(juce::Colour(0xff120c08));
        g.fillRoundedRectangle(win, 2.0f);
        g.setColour(LED_AMBER.withAlpha(0.18f));
        g.setFont(font(12.6f, true));
        g.drawFittedText(l1, win.reduced(7.0f, 2.0f).removeFromTop(win.getHeight() * 0.5f).toNearestInt().translated(0, 1), juce::Justification::centredLeft, 1, 0.7f);
        g.setColour(LED_AMBER);
        g.drawFittedText(l1, win.reduced(7.0f, 2.0f).removeFromTop(win.getHeight() * 0.5f).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        g.setColour(LED_AMBER.withMultipliedBrightness(0.75f));
        g.setFont(font(11.2f, true));
        g.drawFittedText(l2, win.reduced(7.0f, 2.0f).removeFromBottom(win.getHeight() * 0.5f).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        float sc = physScale(g);
        if (glass.isNull() || std::fabs(sc - glassScale) > 0.01f) {
            glass = dfui::renderGlass(win.getWidth(), win.getHeight(), sc, 4100u + (uint32_t)v * 17u);
            glassScale = sc;
        }
        g.drawImage(glass, win);
    }
};

/* =========================================================================================== Panel === */
Panel::Panel(Hd0815Processor &p) : proc(p)
{
    setSize(W, H);
    build();
    /* WAV / MIDI under the compressor: pressed they render the pattern, dragged it goes into the DAW (swtd-drag/) */
    auto make = [this](swtd::drag::Take &t) { return proc.dragTake(t); };
    dragWav = std::make_unique<swtd::drag::Key>(swtd::drag::Key::WAV, "HD-0815", make);
    dragMidi = std::make_unique<swtd::drag::Key>(swtd::drag::Key::MIDI, "HD-0815", make);
    for (auto *k : {dragWav.get(), dragMidi.get()}) {
        k->body = juce::Colour(0xff3b3b3d);
        k->text = juce::Colour(0xffeceae4);
        k->lit = juce::Colour(0xffff4a36);
        k->fontFn = [](float h) { return font(h, true); };
        addAndMakeVisible(*k);
    }
    dragWav->setBounds(1112, 462, 76, 26);
    dragMidi->setBounds(1196, 462, 76, 26);
    snap = proc.patternCopy(shownPattern());
    poll();
    startTimerHz(30);
}

Panel::~Panel() { stopTimer(); }

int Panel::shownPattern() const { return proc.patternNow.load(); }

void Panel::setPatternParam(int n)
{
    auto *p = proc.param(P_PATTERN);
    p->beginChangeGesture();
    p->setValueNotifyingHost(valueOf(P_PATTERN, juce::jlimit(0, NPATTERN - 1, n)));
    p->endChangeGesture();
    if (!proc.playing())
        proc.patternNow.store(juce::jlimit(0, NPATTERN - 1, n));   /* (stopped: it is the one shown at once) */
}

void Panel::editPattern(const std::function<void(Pattern &)> &f)
{
    int i = shownPattern();
    Pattern pt = proc.patternCopy(i);
    f(pt);
    proc.setPattern(i, pt);
    snap = pt;
}

void Panel::say(const juce::String &s, int ms)
{
    msg = s;
    msgUntil = juce::Time::getMillisecondCounter() + (juce::uint32)ms;
    if (display)
        display->show(s);
}

void Panel::tapTempo()
{
    double now = juce::Time::getMillisecondCounterHiRes();
    if (!tapTimes.empty() && now - tapTimes.back() > 2000.0)
        tapTimes.clear();
    tapTimes.push_back(now);
    if (tapTimes.size() > 5)
        tapTimes.erase(tapTimes.begin());
    if (tapTimes.size() >= 2) {
        double bpm = juce::jlimit(20.0, 420.0, 60000.0 * (double)(tapTimes.size() - 1) / (tapTimes.back() - tapTimes.front()));
        auto *t = proc.param(P_TEMPO);
        t->beginChangeGesture();
        t->setValueNotifyingHost(bpmToValue((float)bpm));
        t->endChangeGesture();
        say(juce::String((int)std::lround(bpm)));
    } else
        say("TAP", 900);
}

float Panel::lockValue(int v, int k) const
{
    if (v != lockV || lockS < 0)
        return -1.0f;
    uint8_t l = snap.s[v][lockS].lock[k];
    return l ? Step::dec(l) : -2.0f;      /* -2: locking, this knob not locked yet (the panel's value shown) */
}

void Panel::writeLock(int v, int k, float val)
{
    if (v != lockV || lockS < 0)
        return;
    const int s = lockS;
    editPattern([&](Pattern &p) { p.s[v][s].lock[k] = Step::enc(val); });
    say(juce::String(KNOB_NAME[k]).substring(0, 4), 600);
}

void Panel::fnPressed(int f)
{
    const bool sh = shift;
    shift = false;
    lockV = lockS = -1;
    if (f == F_CLEAR && sh) {
        editPattern([](Pattern &p) {
            char keep[20];
            std::memcpy(keep, p.name, sizeof keep);
            p.clear();
            std::memcpy(p.name, keep, sizeof keep);
        });
        say("CLR.A");
        fn = F_NONE;
        return;
    }
    if (f == F_PATTERN && sh) {
        proc.chainClear();
        say("CH.0");
        fn = F_PATTERN;
        return;
    }
    if (f == F_LAST)
        masterLast = sh;
    fn = fn == f && !(f == F_LAST && sh) ? F_NONE : f;
    if (fn != F_NONE)
        say(f == F_LAST && masterLast ? "MAST" : FN_NAME[fn], 800);
}

static juce::String two(int v) { return juce::String(v).paddedLeft('0', 2); }

void Panel::stepPressed(int r, int s)
{
    const bool sh = shift;
    if (lockV >= 0) {
        /* any key ends the locking (the step locked itself: only that) */
        bool same = r == lockV && s == lockS;
        lockV = lockS = -1;
        say("DONE", 500);
        if (same)
            return;
    }
    switch (fn) {
    case F_NONE:
        editPattern([&](Pattern &p) { p.s[r][s].on = !p.s[r][s].on; });
        break;
    case F_LAST:
        if (masterLast) {
            int m = r * 16 + s + 1;
            editPattern([&](Pattern &p) { p.master = (uint8_t)m; });
            say("M." + two(m));
        } else {
            editPattern([&](Pattern &p) { p.t[r].last = (uint8_t)(s + 1); });
            say("L." + two(s + 1));
        }
        break;
    case F_SPEED:
        if (s < NSPEED) {
            editPattern([&](Pattern &p) { p.t[r].speed = (uint8_t)s; });
            say(SPEED_NAME[s]);
        }
        break;
    case F_SHUFFLE:
        editPattern([&](Pattern &p) { p.t[r].shuffle = (uint8_t)s; });
        say("SH." + two(s));
        break;
    case F_GROOVE:
        if (s >= 11) {
            editPattern([&](Pattern &p) { p.t[r].groove = (uint8_t)(s - 11); });
            say(GROOVE_NAME[s - 11]);
        }
        break;
    case F_DIR:
        if (s < NDIR) {
            editPattern([&](Pattern &p) { p.t[r].dir = (uint8_t)s; });
            say(s == 0 ? "FWD" : s == 1 ? "BWD" : s == 2 ? "PP" : "RND");
        }
        break;
    case F_RATCHET:
        editPattern([&](Pattern &p) {
            Step &st = p.s[r][s];
            st.on = true;
            st.rat = (uint8_t)(sh ? (st.rat > 1 ? st.rat - 1 : 5) : (st.rat % 5 + 1));
        });
        say("X " + juce::String(snap.s[r][s].rat));
        break;
    case F_ODDS1:
    case F_ODDS2:
    case F_PROB: {
        /* each button its four values (and none), in turn: ODDS 1 1..4, ODDS 2 5..8, PROB 9..12 */
        const int base = fn == F_ODDS1 ? 1 : fn == F_ODDS2 ? 5 : 9;
        editPattern([&](Pattern &p) {
            Step &st = p.s[r][s];
            st.on = true;
            int k = st.odds >= base && st.odds < base + 4 ? st.odds - base + 1 : 0;
            k = (k + 1) % 5;
            st.odds = (uint8_t)(k == 0 ? 0 : base + k - 1);
        });
        const int o = snap.s[r][s].odds;
        say(o == 0 ? juce::String("ALL") : juce::String(ODDS_NAME[o]).replace("%", "").replace("/", "-"));
        break;
    }
    case F_CLEAR:
        editPattern([&](Pattern &p) { p.s[r][s] = Step(); });
        say("CLR");
        break;
    case F_MOD: {
        const int pd = vp(r, VK_MODDST), pa = vp(r, VK_MODAMT);
        auto setP = [&](int p, int st) {
            auto *pr = proc.param(p);
            pr->beginChangeGesture();
            pr->setValueNotifyingHost(valueOf(p, st));
            pr->endChangeGesture();
        };
        if (s < 8) {
            int cur = stepOf(pd, proc.param(pd)->getValue());
            setP(pd, cur == s + 1 ? 0 : s + 1);
            if (cur != s + 1 && stepOf(pa, proc.param(pa)->getValue()) == 0)
                setP(pa, 3);
            say(cur == s + 1 ? juce::String("OFF") : juce::String(KNOB_NAME[s]).substring(0, 4));
        } else {
            setP(pa, s - 7);
            say(juce::String((s - 7) * 10) + "P");
        }
        break;
    }
    case F_PATTERN: {
        int n = r * 16 + s;
        if (sh) {
            proc.chainAppend(n);
            say("CH." + juce::String((int)proc.chainCopy().size()));
        } else {
            setPatternParam(n);
            say(juce::String::charToString((juce::juce_wchar)('A' + r)) + two(s + 1));
        }
        break;
    }
    default:
        break;
    }
    shift = false;
}

void Panel::stepDouble(int r, int s)
{
    if (fn != F_NONE)
        return stepPressed(r, s);
    /* the first click set or cleared the step: a double click leaves it on, and locks it */
    editPattern([&](Pattern &p) { p.s[r][s].on = true; });
    lockV = r;
    lockS = s;
    say("LO." + two(s + 1), 1500);
}

void Panel::tapPressed(int r)
{
    if (shift) {
        shift = false;
        proc.muteMask = proc.muteMask.load() ^ (1u << r);
        say((proc.muteMask.load() >> r) & 1u ? "MUTE" : "ON");
        return;
    }
    if (fn == F_CLEAR) {
        editPattern([&](Pattern &p) {
            for (auto &st : p.s[r])
                st = Step();
        });
        say("CLR." + juce::String(r + 1));
        return;
    }
    proc.hit(r, 1.0f);
}

float Panel::stepLit(int r, int s) const
{
    const auto now = juce::Time::getMillisecondCounter();
    const bool blink = (now / 180) % 2 == 0;
    const Step &st = snap.s[r][s];
    const Track &tk = snap.t[r];
    const int at = proc.stepNow[r].load();
    switch (fn) {
    case F_LAST:
        if (masterLast)
            return r * 16 + s + 1 == snap.master ? 1.0f : (r * 16 + s + 1 < snap.master ? 0.25f : 0.0f);
        return s + 1 == tk.last ? 1.0f : (s < tk.last ? 0.25f : 0.0f);
    case F_SPEED: return s == tk.speed ? 1.0f : (s < NSPEED ? 0.12f : 0.0f);
    case F_SHUFFLE: return s == tk.shuffle ? 1.0f : (s < tk.shuffle ? 0.2f : 0.0f);
    case F_GROOVE: return s >= 11 ? (s - 11 == tk.groove ? 1.0f : 0.12f) : 0.0f;
    case F_DIR: return s < NDIR ? (s == tk.dir ? 1.0f : 0.12f) : 0.0f;
    case F_RATCHET: return st.on ? (st.rat > 1 ? 1.0f : 0.3f) : 0.0f;
    case F_ODDS1: return st.on ? (st.odds >= 1 && st.odds <= 4 ? 1.0f : 0.3f) : 0.0f;
    case F_ODDS2: return st.on ? (st.odds >= 5 && st.odds <= 8 ? 1.0f : 0.3f) : 0.0f;
    case F_PROB: return st.on ? (st.odds >= 9 ? 1.0f : 0.3f) : 0.0f;
    case F_MOD: {
        int d = stepOf(vp(r, VK_MODDST), proc.param(vp(r, VK_MODDST))->getValue());
        int a = stepOf(vp(r, VK_MODAMT), proc.param(vp(r, VK_MODAMT))->getValue());
        if (s < 8)
            return d == s + 1 ? 1.0f : 0.0f;
        return d > 0 && s - 7 <= a ? (s - 7 == a ? 1.0f : 0.3f) : 0.0f;
    }
    case F_PATTERN: {
        int n = r * 16 + s;
        if (n == proc.patternNow.load())
            return 1.0f;
        if (n == stepOf(P_PATTERN, proc.param(P_PATTERN)->getValue()))
            return blink ? 1.0f : 0.2f;
        for (int c : proc.chainCopy())
            if (c == n)
                return 0.55f;
        return 0.0f;
    }
    default: break;
    }
    if (r == lockV && s == lockS)
        return blink ? 1.0f : 0.1f;
    float l = st.on ? (st.hasLock() ? 0.85f : 0.72f) : 0.0f;
    if (s >= tk.last)
        l *= 0.35f;
    if (at == s)
        l = st.on ? 1.0f : 0.4f;
    return l;
}

void Panel::build()
{
    uint32_t seed = 101u;
    auto next = [&] { return seed = seed * 1664525u + 1013904223u; };
    /* the four voices */
    for (int v = 0; v < NVOICE; ++v) {
        const float x0 = vLeft(v);
        auto *led = add<Led>(x0 + VW - 22.0f, TOP + HEAD_H * 0.5f);
        led->level = [this, v] {
            if (juce::Time::getMillisecondCounter() < flashUntil[v])
                return 1.0f;
            return std::pow(juce::jlimit(0.0f, 1.0f, proc.meter[v].load() * 2.2f), 0.6f);
        };
        leds.push_back(led);
        readouts.push_back(add<Readout>(proc, v, juce::Rectangle<int>((int)x0 + 10, (int)(TOP + HEAD_H + 8.0f), (int)VW - 20, 38)));
        static const int SWK[3] = {VK_ALGO, VK_MODE, VK_VCF};
        for (int i = 0; i < 3; ++i) {
            float cx = x0 + 34.0f + 68.0f * (float)i + dfui::jitter(next(), 3) * 0.4f;
            switches.push_back(add<Switch>(proc.param(vp(v, SWK[i])), 3, cx, SW_Y, seed));
        }
        for (int k = 0; k < NKNOB; ++k) {
            float cx = vKnobX(v, KCOL[k]) + dfui::jitter(next(), 3) * 0.4f;
            float cy = KROW[KROWI[k]] + 2.0f + dfui::jitter(seed, 4) * 0.4f;
            auto *kn = add<Knob>(proc.param(vp(v, KNOB0 + k)), cx, cy, VKD, dfui::KS_BLACK_POINTER, seed);
            kn->voice = v;
            kn->knob = k;
            kn->lockGet = [this, v, k] { return lockValue(v, k); };
            /* (locking a knob not locked yet: its first turn writes the lock, from the panel's value) */
            kn->lockSet = [this, v, k](float val) { writeLock(v, k, val); };
            kn->recorded = [this, v, k](float val) {
                if (proc.recording.load() && proc.playing())
                    proc.recordKnob(v, k, val);
            };
            kn->toAll = [this, v, k](float val) {
                if (!shift)
                    return;
                for (int o = 0; o < NVOICE; ++o)
                    if (o != v)
                        proc.param(vp(o, KNOB0 + k))->setValueNotifyingHost(val);
            };
            knobs.push_back(kn);
        }
    }
    /* the master */
    for (const auto &c : MCTL) {
        float cx = (c.kind == M_BIG ? mCol(c.col) : mCol(c.col)) + dfui::jitter(next(), 3) * 0.4f;
        auto *prm = proc.param(c.param);
        if (c.kind == M_SWITCH) {
            auto *sw = add<Switch>(prm, 2, cx, c.y + 2.0f, seed);
            sw->inv = true;
            sw->att->sendInitialUpdate();
            switches.push_back(sw);
        }
        else if (c.kind == M_BIG)
        {
            auto *big = add<Knob>(prm, cx, c.y + 6.0f, 66.0f, dfui::KS_WHITE_ROUND, seed);
            big->tone = art::WHITE;
            knobs.push_back(big);
        }
        else if (c.kind == M_STEP)
            knobs.push_back(add<Knob>(prm, cx, c.y + 2.0f, VKD, dfui::KS_BLACK_POINTER, seed, paramDef(c.param).steps));
        else
            knobs.push_back(add<Knob>(prm, cx, c.y + 2.0f, VKD, dfui::KS_BLACK_POINTER, seed));
    }
    {
        auto *gr = add<Led>(mCol(4), MROW_C + 2.0f);
        gr->level = [this] { return proc.reduction.load() / 6.0f; };
        leds.push_back(gr);
        const float lfoMid = (mCol(3) + mCol(5)) * 0.5f;
        auto *lf = add<Led>((mCol(3) + mCol(4)) * 0.5f, MROW_B - 36.0f);
        (void)lfoMid;
        lf->level = [this] { return 0.5f + 0.5f * proc.lfoNow.load(); };
        leds.push_back(lf);
    }
    display = add<Display>(juce::Rectangle<int>((int)(mCol(2.5f) - 70.0f), (int)(MROW_A - 22.0f), 140, 56));

    /* the transport keys */
    static const char *const TK[4] = {"SHIFT", "PLAY", "REC", "RESET"};
    for (int i = 0; i < 4; ++i) {
        auto *k = add<Key>(FN_X[i], seqY(0), 46.0f, 42.0f, false, 500u + (uint32_t)i * 7u);
        transport.push_back(k);
        juce::String name = TK[i];
        if (i == 0) {
            k->lit = [this] { return shift ? 1.0f : 0.0f; };
            k->onDown = [this] { shift = !shift; };
        } else if (i == 1) {
            k->lit = [this] {
                if (!proc.playing())
                    return 0.0f;
                int s = proc.stepNow[0].load();
                return s >= 0 && s % 4 == 0 ? 1.0f : 0.55f;
            };
            k->onDown = [this] {
                if (shift) {
                    shift = false;
                    proc.followHost = !proc.followHost.load();
                    say(proc.followHost.load() ? "HOST" : "FREE");
                    return;
                }
                proc.setInternalPlay(!proc.internalPlaying());
            };
        } else if (i == 2) {
            k->lit = [this] { return proc.recording.load() ? 1.0f : 0.0f; };
            k->onDown = [this] { proc.recording = !proc.recording.load(); };
        } else {
            k->lit = [] { return 0.0f; };
            k->onDown = [this] {
                if (shift) {
                    tapTempo();
                    return;
                }
                proc.resetClock();
                say("RST", 500);
            };
        }
    }
    /* the function buttons */
    for (const auto &f : FNS) {
        auto *b = add<Btn>(FN_X[f.col], seqY(f.row) + 4.0f, next());
        int fid = f.fn;
        b->lit = [this, fid] { return fn == fid ? 1.0f : 0.0f; };
        b->onDown = [this, fid] { fnPressed(fid); };
        buttons.push_back(b);
    }
    /* the steps: four rows of 16, light and dark keys in fours; the tap keys */
    for (int r = 0; r < NVOICE; ++r) {
        for (int s = 0; s < NSTEP; ++s) {
            bool dark = (s / 4) % 2 == 1;
            auto *k = add<Key>(stepX(s), seqY(r), 42.0f, 40.0f, dark, 600u + (uint32_t)(r * 16 + s) * 13u);
            k->lit = [this, r, s] { return stepLit(r, s); };
            k->onDown = [this, r, s] { stepPressed(r, s); };
            k->onDouble = [this, r, s] { stepDouble(r, s); };
            steps.push_back(k);
        }
        auto *t = add<Key>(TAP_X, seqY(r), 56.0f, 42.0f, true, 900u + (uint32_t)r * 29u);
        t->lit = [this, r] {
            auto now = juce::Time::getMillisecondCounter();
            if ((proc.muteMask.load() >> r) & 1u)
                return (now / 400) % 2 == 0 ? 0.35f : 0.0f;
            return now < flashUntil[r] ? 1.0f : 0.0f;
        };
        t->onDown = [this, r] { tapPressed(r); };
        taps.push_back(t);
    }
}

void Panel::poll()
{
    snap = proc.patternCopy(shownPattern());
    const auto now = juce::Time::getMillisecondCounter();
    for (int v = 0; v < NVOICE; ++v) {
        auto t = proc.trigs[v].load();
        if (t != lastTrig[v]) {
            lastTrig[v] = t;
            flashUntil[v] = now + 70;
        }
    }
    for (auto *b : buttons)
        b->update();
    for (auto *k : steps)
        k->update();
    for (auto *k : taps)
        k->update();
    for (auto *k : transport)
        k->update();
    for (auto *l : leds)
        l->update();
    for (auto *r : readouts)
        r->update();
    for (auto *k : knobs)
        if (k->voice >= 0)
            k->refresh();
    if (now > msgUntil) {
        if (lockV >= 0)
            display->show("LO." + two(lockS + 1));
        else if (fn == F_PATTERN) {
            int n = proc.patternNow.load();
            display->show(juce::String::charToString((juce::juce_wchar)('A' + n / 16)) + two(n % 16 + 1));
        } else
            display->show(juce::String((int)std::lround(bpmOf(proc.param(P_TEMPO)->getValue()))));
    }
}

/* the cheeks: dark anodized aluminium, bead-blasted, the outer edge rounded over, two screws each */
static void cheeks(juce::Graphics &g, float W, float H)
{
    for (int side = 0; side < 2; ++side) {
        const float x0 = side ? W - dfui::WOOD : 0.0f;
        auto r = juce::Rectangle<float>(x0, 0.0f, dfui::WOOD, H);
        juce::ColourGradient cg(juce::Colour(0xff2b2d31), r.getX(), 0, juce::Colour(0xff141518), r.getRight(), 0, false);
        if (side)
            cg = juce::ColourGradient(juce::Colour(0xff141518), r.getX(), 0, juce::Colour(0xff26282c), r.getRight(), 0, false);
        cg.addColour(side ? 0.75 : 0.25, juce::Colour(0xff222428));
        g.setGradientFill(cg);
        g.fillRect(r);
        /* the bead-blast: fine specks, light and dark */
        juce::Random rnd(77 + side);
        for (int i = 0; i < (int)(H * 2.2f); ++i) {
            float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = rnd.nextFloat() * H;
            g.setColour((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha(0.04f + 0.05f * rnd.nextFloat()));
            g.fillRect(x, y, 0.7f, 0.7f);
        }
        /* the lamp along the rounded outer edge, the seam against the coat */
        const float ox = side ? r.getRight() - 3.0f : r.getX() + 1.0f;
        g.setColour(juce::Colours::white.withAlpha(side ? 0.06f : 0.16f));
        g.fillRect(ox, 0.0f, 2.0f, H);
        const float sx = side ? r.getX() : r.getRight() - 1.4f;
        g.setColour(juce::Colour(0xff050506));
        g.fillRect(sx, 0.0f, 1.4f, H);
        /* two screws: a countersunk head, its cross, a glint */
        for (float y : {H * 0.12f, H * 0.88f}) {
            auto c = juce::Point<float>(r.getCentreX(), y);
            g.setColour(juce::Colour(0xff050506));
            g.fillEllipse(juce::Rectangle<float>(11.0f, 11.0f).withCentre(c.translated(0.4f, 0.6f)));
            juce::ColourGradient sg(juce::Colour(0xff8d9096), c.x - 3.0f, c.y - 3.0f, juce::Colour(0xff2a2c30), c.x + 4.0f, c.y + 4.0f, false);
            g.setGradientFill(sg);
            g.fillEllipse(juce::Rectangle<float>(9.6f, 9.6f).withCentre(c));
            const float a = 0.4f + 0.9f * (float)side + y * 0.001f;
            g.setColour(juce::Colour(0xff101114));
            for (float k : {0.0f, 1.5708f}) {
                auto d = juce::Point<float>(std::cos(a + k), std::sin(a + k)) * 3.6f;
                g.drawLine({c - d, c + d}, 1.3f);
            }
            g.setColour(juce::Colours::white.withAlpha(0.35f));
            g.fillEllipse(juce::Rectangle<float>(2.2f, 1.4f).withCentre(c.translated(-2.2f, -2.4f)));
        }
    }
}

void Panel::paintFace(juce::Graphics &g, float density)
{
    const float px = 1.0f / juce::jmax(0.5f, density);      /* (one screen pixel, in panel units) */
    const auto face = juce::Rectangle<float>(dfui::WOOD, 0.0f, (float)W - 2.0f * dfui::WOOD, (float)H);
    /* the light grey powder coat on the steel: its colour, thicker and thinner in soft patches, the print on it, the
     * coat's fine orange-peel over all of it (the print under its clear top), the lamp's fall-off */
    g.setColour(art::coat());
    g.fillRect(face);
    art::coatPatches(g, face);
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(face.toNearestInt());
        g.setColour(INK);
        /* the voices: a black band with each one's name (white: the colours turned round), the frames */
        for (int v = 0; v < NVOICE; ++v) {
            const float x0 = vLeft(v) + 4.0f, w = VW - 8.0f;
            g.setColour(INK);
            g.fillRoundedRectangle(x0, TOP, w, HEAD_H, 3.0f);
            text(g, "VOICE " + juce::String(v + 1), x0 + w * 0.5f - 10.0f, TOP + HEAD_H * 0.5f + 1.0f, 15.0f, COAT.brighter(0.25f), true, w);
            g.setColour(INK);
            g.drawRoundedRectangle(x0, TOP, w, SECT_BOTTOM - TOP, 4.0f, 1.4f);
            /* the switches' legends and positions */
            static const char *const SWN[3] = {"ALGO", "MODE", "VCF"};
            for (int i = 0; i < 3; ++i) {
                float cx = vLeft(v) + 34.0f + 68.0f * (float)i;
                text(g, SWN[i], cx, SW_Y - 40.0f, 12.0f, INK, true, 60.0f);
                const char *pos[3] = {"1", "2", "3"};
                if (i == 2)
                    pos[0] = "LP", pos[1] = "BP", pos[2] = "HP";
                text(g, pos[0], cx + 27.0f, SW_Y - 14.0f, 10.5f, INK, true, 22.0f);
                text(g, pos[1], cx + 27.0f, SW_Y + 4.0f, 10.5f, INK, true, 22.0f);
                text(g, pos[2], cx + 27.0f, SW_Y + 22.0f, 10.5f, INK, true, 22.0f);
            }
            g.drawLine(x0 + 8.0f, SW_Y + 40.0f, x0 + w - 8.0f, SW_Y + 40.0f, 1.0f);
            /* the knobs' legends and scales */
            for (int k = 0; k < NKNOB; ++k) {
                float cx = vKnobX(v, KCOL[k]), cy = KROW[KROWI[k]] + 2.0f;
                text(g, KNOB_NAME[k], cx, cy - 38.0f, 12.0f, INK, true, 96.0f);
                float r0 = VKD * 0.5f + 3.5f;
                for (int t = 0; t <= 10; ++t) {
                    float a = ((float)t / 10.0f * 2.0f - 1.0f) * KNOB_ARC;
                    float r1 = r0 + ((t == 0 || t == 5 || t == 10) ? 4.0f : 2.4f);
                    g.drawLine(cx + std::sin(a) * r0, cy - std::cos(a) * r0, cx + std::sin(a) * r1, cy - std::cos(a) * r1, 0.9f);
                }
            }
        }
        /* the master: its band, its groups */
        {
            const float x0 = MX0 + 4.0f, w = MX1 - MX0 - 8.0f;
            g.setColour(INK);
            g.fillRoundedRectangle(x0, TOP, w, HEAD_H, 3.0f);
            text(g, "MASTER", x0 + w * 0.5f, TOP + HEAD_H * 0.5f + 1.0f, 15.0f, COAT.brighter(0.25f), true, w);
            g.drawRoundedRectangle(x0, TOP, w, SECT_BOTTOM - TOP, 4.0f, 1.4f);
            auto group = [&](float c0, float c1, float y, const char *name) {
                /* a thin line over the group, broken where its name is printed */
                float gx0 = mCol(c0) - 34.0f, gx1 = mCol(c1) + 34.0f, gy = y - 66.0f, mid = (gx0 + gx1) * 0.5f;
                float tw = juce::GlyphArrangement::getStringWidth(font(11.0f, true), name) * 0.5f + 9.0f;
                g.setColour(INK);
                g.drawLine(gx0, gy, mid - tw, gy, 1.0f);
                g.drawLine(mid + tw, gy, gx1, gy, 1.0f);
                text(g, name, mid, gy + 0.5f, 11.0f, INK_SOFT, true, tw * 2.0f + 10.0f);
            };
            group(0, 2, MROW_B, "BBD DELAY");
            group(3, 5, MROW_B, "LFO");
            group(0, 4, MROW_C, "COMPRESSOR");
            text(g, "VALUE", mCol(2.5f), MROW_A - 34.0f, 12.0f, INK, true, 100.0f);
            for (const auto &c : MCTL) {
                const float cx = mCol(c.col), cy = c.y + (c.kind == M_BIG ? 6.0f : 2.0f);
                if (c.kind == M_SWITCH) {
                    text(g, c.label, cx, cy - 40.0f, 12.0f, INK, true, 80.0f);
                    text(g, "ON", cx + 26.0f, cy - 12.0f, 10.0f, INK, true, 24.0f);
                    text(g, "OFF", cx + 28.0f, cy + 22.0f, 10.0f, INK, true, 28.0f);
                    continue;
                }
                const float d = c.kind == M_BIG ? 66.0f : VKD;
                text(g, c.label, cx, cy - d * 0.5f - (c.kind == M_STEP ? 30.0f : c.kind == M_BIG ? 20.0f : 18.0f), c.kind == M_BIG ? 13.0f : 12.0f, INK, true, 96.0f);
                if (c.kind == M_STEP) {
                    /* the seven waveforms, drawn round the knob */
                    for (int i = 0; i < 7; ++i) {
                        float a = ((float)i / 6.0f * 2.0f - 1.0f) * KNOB_ARC;
                        float px = cx + std::sin(a) * (d * 0.5f + 11.0f), py = cy - std::cos(a) * (d * 0.5f + 11.0f);
                        juce::Path p;
                        for (int k = 0; k <= 16; ++k) {
                            float u = (float)k / 16.0f, y;
                            switch (i) {
                            case 0: y = std::sin(u * 6.2832f); break;
                            case 1: y = 2.0f * u - 1.0f; break;
                            case 2: y = 1.0f - 4.0f * std::fabs(u - 0.5f); break;
                            case 3: y = u < 0.5f ? 1.0f : -1.0f; break;
                            case 4: { float q = u < 0.5f ? u * 2.0f : u * 2.0f - 1.0f; y = 2.0f * std::exp(-q * 4.0f) - 1.0f; break; }
                            case 5: y = 1.0f - 2.0f * u; break;
                            default: y = (k / 4) % 2 ? 0.6f : -0.4f + 0.3f * (float)((k / 4) % 3 - 1); break;
                            }
                            float xx = px - 5.0f + 10.0f * u, yy = py - y * 3.2f;
                            if (k == 0)
                                p.startNewSubPath(xx, yy);
                            else
                                p.lineTo(xx, yy);
                        }
                        g.strokePath(p, juce::PathStrokeType(0.9f));
                    }
                    continue;
                }
                float r0 = d * 0.5f + 3.5f;
                for (int t = 0; t <= 10; ++t) {
                    float a = ((float)t / 10.0f * 2.0f - 1.0f) * KNOB_ARC;
                    float r1 = r0 + ((t == 0 || t == 5 || t == 10) ? 4.5f : 2.6f);
                    g.drawLine(cx + std::sin(a) * r0, cy - std::cos(a) * r0, cx + std::sin(a) * r1, cy - std::cos(a) * r1, 0.9f);
                }
            }
            text(g, "GR", mCol(4), MROW_C - 22.0f, 12.0f, INK, true, 40.0f);
        }

        /* the sequencer: a black band, the step numbers, the second legends */
        const float sx0 = STEP_X0 - 44.0f, sx1 = TAP_X + 40.0f;
        g.setColour(INK);
        g.fillRoundedRectangle(sx0, SEQ_Y0 - 50.0f, sx1 - sx0, 20.0f, 3.0f);
        for (int s = 0; s < NSTEP; ++s)
            text(g, juce::String(s + 1), stepX(s), SEQ_Y0 - 40.0f + 1.0f, 12.0f, COAT.brighter(0.25f), true, 30.0f);
        text(g, "TAP", TAP_X, SEQ_Y0 - 40.0f + 1.0f, 12.0f, COAT.brighter(0.25f), true, 50.0f);
        for (int r = 0; r < NVOICE; ++r)
            text(g, juce::String(r + 1), STEP_X0 - 32.0f, seqY(r), 15.0f, INK, true, 24.0f);
        g.drawRoundedRectangle(sx0, SEQ_Y0 - 50.0f, sx1 - sx0, seqY(3) - SEQ_Y0 + 82.0f, 4.0f, 1.4f);
        /* under the rows: what the steps do under SPEED, PLAY MODE / GROOVE and MOD */
        const float ly = seqY(3) + 34.0f;
        auto legendRow = [&](float y, const char *title, std::function<juce::String(int)> f) {
            text(g, title, STEP_X0 - 4.0f - 60.0f, y, 10.5f, INK, true, 110.0f);
            for (int s = 0; s < NSTEP; ++s) {
                auto t = f(s);
                if (t.isNotEmpty())
                    text(g, t, stepX(s), y, 10.5f, INK_SOFT, true, STEP_DX);
            }
        };
        legendRow(ly + 10.0f, "SPEED", [](int s) { return s < NSPEED ? juce::String(SPEED_NAME[s]) : juce::String(); });
        legendRow(ly + 24.0f, "MODE / GROOVE", [](int s) {
            static const char *const D[4] = {"FWD", "BWD", "P-P", "RND"};
            return s < 4 ? juce::String(D[s]) : s >= 11 ? juce::String(GROOVE_NAME[s - 11]) : juce::String();
        });
        legendRow(ly + 38.0f, "MOD", [](int s) {
            static const char *const K[8] = {"TUNE", "DEC", "P1", "P2", "CUT", "DRV", "SEND", "LVL"};
            return s < 8 ? juce::String(K[s]) : juce::String((s - 7) * 10) + "%";
        });

        /* the transport and function grid */
        for (int i = 0; i < 4; ++i) {
            static const char *const TK[4] = {"SHIFT", "PLAY", "REC", "RESET"};
            text(g, TK[i], FN_X[i], seqY(0) - 32.0f, 11.0f, INK, true, 60.0f);
        }
        text(g, "HOST", FN_X[1], seqY(0) + 31.0f, 9.0f, INK_SOFT, true, 60.0f);
        text(g, "TAP TEMPO", FN_X[3], seqY(0) + 31.0f, 9.0f, INK_SOFT, true, 60.0f);
        for (const auto &f : FNS) {
            float cx = FN_X[f.col], cy = seqY(f.row) + 4.0f;
            text(g, f.label, cx, cy - 21.0f, 10.5f, INK, true, 62.0f);
            if (f.shiftLabel[0])
                text(g, f.shiftLabel, cx, cy + 21.0f, 8.6f, INK_SOFT, true, 62.0f);
        }
        g.drawRoundedRectangle(46.0f, SEQ_Y0 - 50.0f, 244.0f, seqY(3) - SEQ_Y0 + 82.0f, 4.0f, 1.4f);

        /* the maker and the name */
        text(g, "swtdr34mz", 120.0f, H - 34.0f, 14.0f, INK, true, 200.0f);
        text(g, "DRUM AND DRONE SYNTHESIZER", 150.0f, H - 18.0f, 8.4f, INK_SOFT, true, 260.0f);
        {
            g.setFont(font(36.0f, true));
            juce::String a = "HD-0815";
            float wa = juce::GlyphArrangement::getStringWidth(g.getCurrentFont(), a);
            float x = 1362.0f - wa, y = H - 56.0f;
            g.setColour(INK);
            g.drawText(a, juce::Rectangle<float>(x, y, wa + 4.0f, 40.0f), juce::Justification::centredLeft, false);
            g.drawLine(x, H - 14.0f, 1362.0f, H - 14.0f, 1.4f);
        }
    
    }
    art::coatFace(g, face, density);
    art::lampFalloff(g, face);
    /* the lamp's reflection in the coat, the years of use (never on the controls), the folded edge */
    {
        std::vector<juce::Point<float>> played;
        std::vector<juce::Rectangle<float>> keep;
        for (auto *k : knobs) {
            if (k->voice >= 0 && (k->knob == 0 || k->knob == 4) || k->tone == art::WHITE)
                played.push_back(k->getBounds().toFloat().getCentre());
        }
        for (auto &pt : parts)
            keep.push_back(pt->getBounds().toFloat().reduced(4.0f));
        art::lampReflection(g, face, px);
        art::wear(g, face, px, played, keep);
        art::panelEdge(g, face);
    }
    cheeks(g, (float)W, (float)H);
    /* the knobs' bodies, rendered with their shadows (their pointers are drawn by the knobs) */
    for (auto *k : knobs)
        art::knobBody(g, k->square().translated((float)k->getX(), (float)k->getY()), (int)(k->seed % 100000u), k->tone);
}

void Panel::paint(juce::Graphics &g)
{
    /* the face at the screen's own pixel density (sharp at any window size), kept until the size or the light
     * changes; under the section zoom the whole panel at its size without the zoom, the section sharp on top */
    const float density = physScale(g);
    const float full = juce::jlimit(0.5f, 3.0f, sharp.fullCapped(density, (float)W, (float)H, 6.0f));
    if (bg.isNull() || (!sharp.moving && std::fabs(full - bgScale) > 0.01f)) {
        bgScale = full;
        bg = juce::Image(juce::Image::RGB, juce::jmax(1, (int)std::ceil(W * full)), juce::jmax(1, (int)std::ceil(H * full)), false);
        juce::Graphics bgG(bg);
        bgG.addTransform(juce::AffineTransform::scale(full));
        paintFace(bgG, full);
    }
    g.drawImage(bg, getLocalBounds().toFloat());
    sharp.draw(g, density, bgScale, [this](juce::Graphics &zg, float zd) {
        juce::Graphics::ScopedSaveState ss(zg);
        zg.reduceClipRegion(sharp.r.expanded(4.0f).getSmallestIntegerContainer());
        paintFace(zg, juce::jmin(zd, 6.0f));
    });
}

/* the light changed: the face (and, rendered in it, the knobs, keys and switches) made again */
void Panel::lightChanged(bool render)
{
    if (render) {
        art::releaseRendered();
        art::releaseToggles();
        bg = juce::Image();
        bgScale = 0.0f;
    }
    repaint();
}

/* over everything: the light's colour (a pool round the lamp), the room's dark, the corners; in a dim room the
 * LEDs' glow on the coat */
void Panel::paintOverChildren(juce::Graphics &g)
{
    const auto &L = art::light();
    const auto r = juce::Rectangle<float>(0, 0, (float)W, (float)H);
    const float m = juce::jmin(1.0f, std::hypot(L.u, L.v));
    const juce::Point<float> pool(r.getCentreX() + L.u * (float)W * 0.42f, r.getCentreY() + L.v * (float)H * 0.55f);
    if (std::abs(L.warm) > 0.01f) {
        juce::Colour tc = L.warm > 0 ? juce::Colour(0xffff9440) : juce::Colour(0xff4f98ff);
        float a = std::abs(L.warm);
        juce::ColourGradient cg(tc.withAlpha(0.16f * a), pool.x, pool.y, tc.withAlpha(0.05f * a), pool.x + (float)W * 0.9f, pool.y, true);
        g.setGradientFill(cg);
        g.fillRect(r);
    }
    if (L.room < 0.999f) {
        float d = 1.0f - L.room;
        juce::ColourGradient dg(juce::Colour(0xff0a0806).withAlpha(d * 0.28f), pool.x, pool.y, juce::Colour(0xff0a0806).withAlpha(d * 0.92f),
                                pool.x + (float)W * (0.55f + 0.3f * (1.0f - m)), pool.y, true);
        g.setGradientFill(dg);
        g.fillRect(r);
    }
    if (L.vignette > 0.001f) {
        juce::ColourGradient vg(juce::Colour(0x00000000), r.getCentreX(), r.getCentreY(), juce::Colour(0xff000000).withAlpha(L.vignette * 0.55f),
                                r.getCentreX() + (float)W * 0.62f, r.getCentreY(), true);
        vg.addColour(0.55, juce::Colour(0x00000000));
        g.setGradientFill(vg);
        g.fillRect(r);
    }
    const float dark = 1.0f - L.room;
    if (dark > 0.05f) {
        auto glow = [&](juce::Point<float> p, float lvl) {
            if (lvl < 0.05f)
                return;
            float rad = 7.0f + 16.0f * dark;
            juce::ColourGradient gg(juce::Colour(0xffff3a1e).withAlpha(juce::jmin(1.0f, 0.5f * lvl * dark)), p.x, p.y, juce::Colour(0x00ff3a1e), p.x + rad, p.y, true);
            g.setGradientFill(gg);
            g.fillEllipse(p.x - rad, p.y - rad, 2 * rad, 2 * rad);
        };
        for (auto *k : steps)
            glow(k->getBounds().toFloat().getCentre().translated(0.0f, -k->h * 0.5f + 7.0f), k->litNow);
        for (auto *k : taps)
            glow(k->getBounds().toFloat().getCentre().translated(0.0f, -k->h * 0.5f + 7.0f), k->litNow);
        for (auto *k : transport)
            glow(k->getBounds().toFloat().getCentre().translated(0.0f, -k->h * 0.5f + 7.0f), k->litNow);
        for (auto *b : buttons)
            glow(b->getBounds().toFloat().getCentre().translated(0.0f, -b->h * 0.5f + 5.5f), b->litNow);
        for (auto *l : leds)
            glow(l->getBounds().toFloat().getCentre(), l->shown);
        if (display) {
            auto db = display->getBounds().toFloat();
            juce::ColourGradient wg(juce::Colour(0xffff4a2a).withAlpha(0.14f * dark), db.getCentreX(), db.getCentreY(), juce::Colour(0x00ff4a2a),
                                    db.getCentreX() + db.getWidth() * 0.8f, db.getCentreY(), true);
            g.setGradientFill(wg);
            g.fillRect(db.expanded(90.0f));
        }
    }
}

std::vector<szoom::Section> Panel::zoomSections() const
{
    std::vector<szoom::Section> v;
    for (int i = 0; i < NVOICE; ++i) {
        const float x0 = vLeft(i) + 4.0f, w = VW - 8.0f;
        auto area = juce::Rectangle<float>(x0, TOP, w, SECT_BOTTOM - TOP);
        auto tab = szoom::tabFor("VOICE " + juce::String(i + 1), font(15.0f, true), x0, TOP + 4.0f, 18.0f,
                                 juce::Justification::horizontallyCentred, w - 20.0f);
        v.push_back({area, tab});
    }
    {
        const float x0 = MX0 + 4.0f, w = MX1 - MX0 - 8.0f;
        auto area = juce::Rectangle<float>(x0, TOP, w, SECT_BOTTOM - TOP);
        auto tab = szoom::tabFor("MASTER", font(15.0f, true), x0, TOP + 4.0f, 18.0f, juce::Justification::horizontallyCentred, w);
        v.push_back({area, tab});
    }
    return v;
}
} // namespace hdui
