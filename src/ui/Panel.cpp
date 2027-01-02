/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815) */
#include "Panel.h"
#include "../SwtdGesture.h"
#include "Render.h"
#include "Art.h"
#include "../../common/SwtdToggle.h"
#include "BinaryData.h"
#include <cmath>
#include <map>
#include <tuple>
#include "../../common/SwtdPicture.h"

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

/* the layout (panel units): a long low desk - the column on the right (clock, echo, wobble, squash, out), four lanes - one a
 * voice, from its name, engine and switches over its eight knobs to its sixteen backlit steps and its tap key - and
 * the bar at the bottom (transport, the functions, the name) */
constexpr float FX0 = 40.0f, FX1 = 1360.0f;     /* the face's working width */
constexpr float COL_X0 = 1372.0f, COL_X1 = 1640.0f;  /* the column on the right: clock, echo, wobble, squash, out */
constexpr float LANE_Y0 = 40.0f, LANE_DY = 164.0f, LANE_H = 150.0f;
constexpr float BAR_Y0 = 696.0f, BAR_Y1 = 810.0f;
constexpr float VKD = 36.0f;                    /* the lanes' knobs */
constexpr float LKX[4] = {350.0f, 410.0f, 470.0f, 530.0f}, LKY[2] = {46.0f, 116.0f};
constexpr float SW_X[3] = {98.0f, 168.0f, 238.0f}, SW_DY = 110.0f, SW_SIZE = 0.85f;
constexpr float STEP_X0 = 606.0f, STEP_DX = 42.0f, STEP_W = 34.0f, STEP_H = 46.0f, STEP_DY = 74.0f;
constexpr float TAP_X = 1318.0f;
constexpr float FN_X0 = 344.0f, FN_DX = 72.0f, FN_Y = 758.0f;
constexpr float TK_X[4] = {84.0f, 144.0f, 204.0f, 264.0f};

float laneY(int r) { return LANE_Y0 + LANE_DY * (float)r; }
float seqY(int r) { return laneY(r) + STEP_DY; }
float stepX(int s) { return STEP_X0 + STEP_DX * (float)s + (s >= 8 ? 12.0f : 0.0f); }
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

/* the deck's controls */
enum MKind { M_KNOB, M_BIG, M_STEP, M_SWITCH };
struct MCtl {
    int param;
    float x, y;
    MKind kind;
    const char *label;
};
const MCtl MCTL[] = {
    {P_TEMPO, 1432, 124, M_BIG, "TEMPO"},
    {P_DLY_TIME, 1424, 300, M_KNOB, "TIME"},      {P_DLY_FB, 1498, 300, M_KNOB, "REPEATS"},
    {P_DLY_SYNC, 1572, 298, M_SWITCH, "SYNC"},
    {P_LFO_RATE, 1408, 468, M_KNOB, "RATE"},      {P_LFO_WAVE, 1474, 468, M_STEP, "SHAPE"},
    {P_MODLVL, 1542, 468, M_KNOB, "DEPTH"},       {P_LFO_SYNC, 1594, 466, M_SWITCH, "SYNC"},
    {P_CO_THRESH, 1414, 628, M_KNOB, "THRESH"},   {P_CO_RELEASE, 1478, 628, M_KNOB, "RELEASE"},
    {P_CO_AMOUNT, 1542, 628, M_KNOB, "AMOUNT"},   {P_CO_GAIN, 1606, 628, M_KNOB, "MAKEUP"},
    {P_VOLUME, 1440, 766, M_BIG, "VOLUME"},
};
/* the column's groups: name, its box */
struct Group {
    const char *name;
    float x0, x1, y0, y1;
};
const Group GROUPS[] = {{"CLOCK", COL_X0, COL_X1, 40, 190},   {"BUCKET ECHO", COL_X0, COL_X1, 204, 354},
                        {"WOBBLE", COL_X0, COL_X1, 368, 518}, {"SQUASH", COL_X0, COL_X1, 532, 682},
                        {"OUT", COL_X0, COL_X1, 696, 810}};

/* the function buttons along the bottom bar */
struct FnDef {
    int fn;
    const char *label, *shiftLabel;
};
const FnDef FNS[] = {
    {Panel::F_LAST, "LENGTH", "MASTER"}, {Panel::F_SPEED, "RATE", ""},      {Panel::F_SHUFFLE, "SWING", ""},
    {Panel::F_GROOVE, "GROOVE", ""},     {Panel::F_DIR, "DIRECTION", ""},   {Panel::F_RATCHET, "REPEAT", ""},
    {Panel::F_ODDS1, "1 IN N", ""},      {Panel::F_ODDS2, "N IN M", ""},    {Panel::F_PROB, "CHANCE", ""},
    {Panel::F_CLEAR, "CLEAR", "ALL"},    {Panel::F_MOD, "WOBBLE", ""},      {Panel::F_PATTERN, "PATTERN", "CHAIN CLR"},
};
const char *const FN_NAME[Panel::NFN] = {"", "LEN", "RATE", "SWNG", "GROV", "DIR", "REP", "1-N", "N-M", "CHNC", "CLR", "WOB", "PAT"};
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
        if (e.mods.isPopupMenu() || locking())
            return;
        att->setValueAsCompleteGesture(param->convertFrom0to1(param->getDefaultValue()));
        dragStart = param->getDefaultValue();       /* (a drag right after it goes on from the default, it does not jump back) */
        dragY = e.getScreenY();
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        float stepSize = steps > 1 ? 1.0f / (float)(steps - 1) : 0.05f;
        float base = locked() >= 0.0f ? locked() : value;
        float v = base + ((swtd::wheelSteps(this, w) * stepSize)) * (steps > 1 ? 1.0f : std::fabs(w.deltaY) * 4.0f);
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
    float size = 1.0f;                             /* (1: its washer 20 units wide) */
    Switch(juce::RangedAudioParameter *p, int positions, float cx, float cy, uint32_t sd) : param(p), n(positions), seed(sd)
    {
        setBounds(juce::Rectangle<float>(cx - 26.0f, cy - 32.0f, 52.0f, 64.0f).getSmallestIntegerContainer());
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
        float lx, ly, lz;
        art::lightVector(lx, ly, lz);                                              /* (the scene's lamp: the shadow falls away from it) */
        toggles->load(BinaryData::toggledark_png, BinaryData::toggledark_pngSize);
        toggles->draw(g, getLocalBounds().toFloat().getCentre(), size, swtd::ToggleSheet::way(pos, n, true), (int)(seed % 4u), lx > 0.1f, ly > 0.1f);
    }
    bool hitTest(int x, int) override { return x >= 2 && x < getWidth() - 2; }     /* (its shadow is no switch) */
    juce::SharedResourcePointer<swtd::ToggleSheet> toggles;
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

/* a Prophet-6 key drawn from its cache: unlit and fully lit are rendered once per scale and state (pressed or
   not), the LED's level is the lit image's opacity - no rendering while the sequencer runs, the GUI stays light */
static void drawP6(juce::Graphics &g, juce::Image (&img)[2][2], float &cacheScale, float w, float h, uint32_t seed, juce::Colour c,
                   bool grey, bool down, float lit, juce::Point<float> centre)
{
    const float sc = juce::jlimit(1.0f, 4.0f, std::round(physScale(g) * 2.0f) / 2.0f);
    if (std::fabs(sc - cacheScale) > 0.01f) {
        for (auto &d : img)
            for (auto &i : d)
                i = {};
        cacheScale = sc;
    }
    const int dn = down ? 1 : 0;
    for (int l = 0; l < 2; ++l)
        if (img[dn][l].isNull())
            img[dn][l] = dfui::renderP6Key(w, h, seed, sc, c, (float)l, (float)dn, grey);
    const auto r = juce::Rectangle<float>((float)img[dn][0].getWidth() / sc, (float)img[dn][0].getHeight() / sc).withCentre(centre);
    lit = juce::jlimit(0.0f, 1.0f, lit);
    if (lit < 0.995f)
        g.drawImage(img[dn][0], r);
    if (lit > 0.005f) {
        g.setOpacity(lit);
        g.drawImage(img[dn][1], r);
        g.setOpacity(1.0f);
    }
}

/* ====================================================================================== Buttons === */
juce::AudioProcessorParameter *Panel::paramOf(juce::Component &c)
{
    if (auto *k = dynamic_cast<Knob *>(&c))
        return k->param;
    if (auto *w = dynamic_cast<Switch *>(&c))
        return w->param;
    return nullptr;
}

struct Panel::Btn : juce::Component
{
    float w = 46.0f, h = 38.0f;
    uint32_t seed;
    std::function<float()> lit;
    std::function<void()> onDown;
    juce::Image img[2][2];                          /* [down][lit]: rendered once per scale, the LED blended between them */
    float cacheScale = 0.0f, litNow = 0.0f;
    Btn(float cx, float cy, uint32_t sd) : seed(sd)
    {
        float m = shadowMargin(h);
        setBounds(juce::Rectangle<float>(cx - w * 0.5f - m, cy - h * 0.5f - m, w + 2 * m, h + 2 * m).getSmallestIntegerContainer());
    }
    bool down = false;
    void paint(juce::Graphics &g) override
    {
        /* the same Prophet-6 key as the steps: one family of keys over the whole face */
        drawP6(g, img, cacheScale, w, h, seed, juce::Colour(0xffff3a1e), false, down, litNow, getLocalBounds().toFloat().getCentre());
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
        if (std::fabs(l - litNow) > 0.02f || (l == 0.0f && litNow != 0.0f)) {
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
    float cacheScale = 0.0f, litNow = 0.0f;
    bool down = false;
    bool glass = false;                            /* a backlit key: frosted acrylic, its LED's light through it */
    juce::Colour glassColour{0xffff3a1e};
    juce::Image glassImg[2][2];                     /* [down][lit]: rendered once per scale, the LED blended between them */
    float glassScale = 0.0f;
    bool grey = false;                             /* (glass) the light grey Prophet-6 program key */
    Key(float cx, float cy, float kw, float kh, bool isDark, uint32_t sd) : w(kw), h(kh), seed(sd), dark(isDark)
    {
        float m = shadowMargin(h);
        setBounds(juce::Rectangle<float>(cx - w * 0.5f - m, cy - h * 0.5f - m, w + 2 * m, h + 2 * m).getSmallestIntegerContainer());
    }
    void paint(juce::Graphics &g) override
    {
        if (glass) {
            drawP6(g, glassImg, glassScale, w, h, seed, glassColour, grey, down, litNow, getLocalBounds().toFloat().getCentre());
            return;
        }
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
        if (std::fabs(l - litNow) > 0.02f || (l == 0.0f && litNow != 0.0f)) {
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
        juce::String n1 = juce::String(a + 1) + juce::String::charToString((juce::juce_wchar)('A' + m)) + "  " + ALGO_NAME[v][a] + " / " + MODE_NAME[v][a][m];
        juce::String n2 = juce::String("A: ") + P1_NAME[v][a] + "   B: " + P2_NAME[v][a];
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
    /* WAV / MIDI beside the volume: pressed they render the pattern, dragged it goes into the DAW (swtd-drag/) */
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
    dragWav->setBounds(1530, 706, 84, 25);
    dragMidi->setBounds(1530, 736, 84, 25);
    /* STEMS: every voice as its own WAV (common/SwtdStems.h) */
    stems.body = dragWav->body;
    stems.text = dragWav->text;
    stems.lit = dragWav->lit;
    stems.fontFn = dragWav->fontFn;
    stems.setBounds(1530, 766, 84, 25);
    addAndMakeVisible(stems);
    snap = proc.patternCopy(shownPattern());
    poll();
    startTimerHz(30);
}

Panel::~Panel() { stopTimer(); }

int Panel::shownPattern() const { return proc.patternNow.load(); }

void Panel::setPatternParam(int n)
{
    auto *p = proc.param(P_PATTERN);
    swtd::gestureBegin(p);
    p->setValueNotifyingHost(valueOf(P_PATTERN, juce::jlimit(0, NPATTERN - 1, n)));
    swtd::gestureEnd(p);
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
        swtd::gestureBegin(t);
        t->setValueNotifyingHost(bpmToValue((float)bpm));
        swtd::gestureEnd(t);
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
            swtd::gestureBegin(pr);
            pr->setValueNotifyingHost(valueOf(p, st));
            swtd::gestureEnd(pr);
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
    /* the four lanes */
    for (int v = 0; v < NVOICE; ++v) {
        const float y0 = laneY(v);
        auto *led = add<Led>(286.0f, y0 + 19.0f);
        led->level = [this, v] {
            if (juce::Time::getMillisecondCounter() < flashUntil[v])
                return 1.0f;
            return std::pow(juce::jlimit(0.0f, 1.0f, proc.meter[v].load() * 2.2f), 0.6f);
        };
        leds.push_back(led);
        readouts.push_back(add<Readout>(proc, v, juce::Rectangle<int>(52, (int)(y0 + 34.0f), 254, 36)));
        static const int SWK[3] = {VK_ALGO, VK_MODE, VK_VCF};
        for (int i = 0; i < 3; ++i) {
            float cx = SW_X[i] + dfui::jitter(next(), 3) * 0.4f;
            auto *sw = add<Switch>(proc.param(vp(v, SWK[i])), 3, cx, y0 + SW_DY, seed);
            sw->setName(i == 0 ? "ENGINE" : i == 1 ? "FLAVOR" : "FILTER");
            sw->size = SW_SIZE;
            switches.push_back(sw);
        }
        for (int k = 0; k < NKNOB; ++k) {
            float cx = LKX[k % 4] + dfui::jitter(next(), 3) * 0.4f;
            float cy = y0 + LKY[k / 4] + dfui::jitter(seed, 4) * 0.4f;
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
    /* the deck */
    for (const auto &c : MCTL) {
        float cx = c.x + dfui::jitter(next(), 3) * 0.4f;
        auto *prm = proc.param(c.param);
        juce::Component *made = nullptr;
        if (c.kind == M_SWITCH) {
            auto *sw = add<Switch>(prm, 2, cx, c.y + 2.0f, seed);
            sw->inv = true;
            sw->att->sendInitialUpdate();
            switches.push_back(sw);
            made = sw;
        } else if (c.kind == M_BIG) {
            auto *big = add<Knob>(prm, cx, c.y, 62.0f, dfui::KS_WHITE_ROUND, seed);
            big->tone = art::WHITE;
            knobs.push_back(big);
            made = big;
        } else if (c.kind == M_STEP)
            knobs.push_back(add<Knob>(prm, cx, c.y, 38.0f, dfui::KS_BLACK_POINTER, seed, paramDef(c.param).steps));
        else
            knobs.push_back(add<Knob>(prm, cx, c.y, 38.0f, dfui::KS_BLACK_POINTER, seed));
        (made != nullptr ? made : (juce::Component *)knobs.back())->setName(c.label);
    }
    {
        auto *gr = add<Led>(1622.0f, 552.0f);
        gr->level = [this] { return proc.reduction.load() / 6.0f; };
        leds.push_back(gr);
        auto *lf = add<Led>(1622.0f, 388.0f);
        lf->level = [this] { return 0.5f + 0.5f * proc.lfoNow.load(); };
        leds.push_back(lf);
    }
    display = add<Display>(juce::Rectangle<int>(1484, 100, 140, 56));

    /* the transport keys */
    for (int i = 0; i < 4; ++i) {
        auto *k = add<Key>(TK_X[i], FN_Y, 50.0f, 40.0f, false, 500u + (uint32_t)i * 7u);
        k->glass = true;
        k->grey = true;
        transport.push_back(k);
        k->setName(i == 0 ? "SHIFT" : i == 1 ? "PLAY" : i == 2 ? "REC" : "RESET");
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
            k->onDown = [this] { if (!proc.recording.load()) proc.beforeRecording(); proc.recording = !proc.recording.load(); };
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
    /* the function buttons along the bar */
    for (int j = 0; j < (int)(sizeof FNS / sizeof FNS[0]); ++j) {
        auto *b = add<Btn>(FN_X0 + FN_DX * (float)j, FN_Y, next());
        int fid = FNS[j].fn;
        b->lit = [this, fid] { return fn == fid ? 1.0f : 0.0f; };
        b->onDown = [this, fid] { fnPressed(fid); };
        b->setName(FNS[j].label);
        buttons.push_back(b);
    }
    /* the steps: Prophet-6 keys with their LEDs, sixteen to a lane; the grey tap keys */
    for (int r = 0; r < NVOICE; ++r) {
        for (int s = 0; s < NSTEP; ++s) {
            auto *k = add<Key>(stepX(s), seqY(r), STEP_W, STEP_H, true, 600u + (uint32_t)(r * 16 + s) * 13u);
            k->glass = true;
            k->lit = [this, r, s] { return stepLit(r, s); };
            k->onDown = [this, r, s] { stepPressed(r, s); };
            k->onDouble = [this, r, s] { stepDouble(r, s); };
            steps.push_back(k);
        }
        auto *t = add<Key>(TAP_X, seqY(r), 50.0f, STEP_H, true, 900u + (uint32_t)r * 29u);
        t->setName("TAP");
        t->glass = true;
        t->glassColour = juce::Colour(0xffffa11c);
        t->grey = true;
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
    /* (RATE, DIRECTION, GROOVE, WOBBLE: the step under the mouse shows in the display what it would choose) */
    juce::String hint;
    if (fn == F_SPEED || fn == F_DIR || fn == F_GROOVE || fn == F_MOD) {
        const auto mp = getMouseXYRelative();
        for (int i = 0; i < (int)steps.size(); ++i)
            if (steps[(size_t)i]->getBounds().contains(mp)) {
                const int s = i % NSTEP;
                if (fn == F_SPEED && s < NSPEED)
                    hint = SPEED_NAME[s];
                else if (fn == F_DIR && s < NDIR)
                    hint = s == 0 ? "FWD" : s == 1 ? "BWD" : s == 2 ? "PP" : "RND";
                else if (fn == F_GROOVE && s >= 11)
                    hint = GROOVE_NAME[s - 11];
                else if (fn == F_MOD)
                    hint = s < 8 ? juce::String(KNOB_NAME[s]).substring(0, 4) : juce::String((s - 7) * 10) + "P";
                break;
            }
    }
    if (hint.isNotEmpty())
        display->show(hint);
    else if (now > msgUntil) {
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
        auto tick = [&](float cx, float cy, float d, int n = 11) {
            const float r0 = d * 0.5f + 3.5f;
            for (int t = 0; t < n; ++t) {
                float a = ((float)t / (float)(n - 1) * 2.0f - 1.0f) * KNOB_ARC;
                float r1 = r0 + ((t == 0 || t == n / 2 || t == n - 1) ? 4.0f : 2.4f);
                g.drawLine(cx + std::sin(a) * r0, cy - std::cos(a) * r0, cx + std::sin(a) * r1, cy - std::cos(a) * r1, 0.9f);
            }
        };
        /* the deck: each group a fine frame, its name set into the top line */
        for (const auto &gr : GROUPS) {
            auto r = juce::Rectangle<float>(gr.x0, gr.y0, gr.x1 - gr.x0, gr.y1 - gr.y0);
            const float tw = juce::GlyphArrangement::getStringWidth(font(13.2f, true), gr.name) * 0.5f + 10.0f;
            const float mid = r.getCentreX();
            g.setColour(INK);
            juce::Path fr;
            fr.startNewSubPath(mid - tw, r.getY());
            fr.lineTo(r.getX() + 5.0f, r.getY());
            fr.quadraticTo(r.getX(), r.getY(), r.getX(), r.getY() + 5.0f);
            fr.lineTo(r.getX(), r.getBottom() - 5.0f);
            fr.quadraticTo(r.getX(), r.getBottom(), r.getX() + 5.0f, r.getBottom());
            fr.lineTo(r.getRight() - 5.0f, r.getBottom());
            fr.quadraticTo(r.getRight(), r.getBottom(), r.getRight(), r.getBottom() - 5.0f);
            fr.lineTo(r.getRight(), r.getY() + 5.0f);
            fr.quadraticTo(r.getRight(), r.getY(), r.getRight() - 5.0f, r.getY());
            fr.lineTo(mid + tw, r.getY());
            g.strokePath(fr, juce::PathStrokeType(1.2f));
            text(g, gr.name, mid, r.getY() + 0.5f, 11.0f, INK, true, tw * 2.0f + 20.0f);
        }
        text(g, "VALUE", 1554.0f, 84.0f, 10.0f, INK, true, 100.0f);
        text(g, "WAV / MIDI: DRAG", 1572.0f, 798.0f, 7.0f, INK_SOFT, true, 100.0f);
        for (const auto &c : MCTL) {
            const float cx = c.x, cy = c.y;
            if (c.kind == M_SWITCH) {
                text(g, c.label, cx, cy - 44.0f, 10.0f, INK, true, 70.0f);
                text(g, "ON", cx + 25.0f, cy - 12.0f, 8.5f, INK, true, 26.0f);
                text(g, "OFF", cx + 27.0f, cy + 22.0f, 8.5f, INK, true, 30.0f);
                continue;
            }
            const float d = c.kind == M_BIG ? 62.0f : 38.0f;
            text(g, c.label, cx, cy - d * 0.5f - (c.kind == M_STEP ? 26.0f : 16.0f), c.kind == M_BIG ? 12.0f : 10.0f, INK, true, 80.0f);
            if (c.kind == M_STEP) {
                /* the seven shapes, drawn round the knob */
                for (int i = 0; i < 7; ++i) {
                    float a = ((float)i / 6.0f * 2.0f - 1.0f) * KNOB_ARC;
                    float px = cx + std::sin(a) * (d * 0.5f + 11.0f), py = cy - std::cos(a) * (d * 0.5f + 11.0f);
                    juce::Path pth;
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
                            pth.startNewSubPath(xx, yy);
                        else
                            pth.lineTo(xx, yy);
                    }
                    g.strokePath(pth, juce::PathStrokeType(0.9f));
                }
                continue;
            }
            tick(cx, cy, d);
        }
        text(g, "GR", 1606.0f, 552.0f, 8.0f, INK, true, 24.0f);

        /* the lanes: a fine frame each, the lane's name on a black tab with its number, the switches' names and
           positions, the knobs' names and scales; the step numbers over the first lane */
        static const char *const SWN[3] = {"ENGINE", "FLAVOR", "FILTER"};
        for (int v = 0; v < NVOICE; ++v) {
            const float y0 = laneY(v);
            g.setColour(INK);
            g.drawRoundedRectangle(FX0 + 6.0f, y0, FX1 - FX0 - 12.0f, LANE_H, 6.0f, 1.2f);
            auto tab = juce::Rectangle<float>(52.0f, y0 + 8.0f, 216.0f, 22.0f);
            g.fillRoundedRectangle(tab, 4.0f);
            g.setColour(juce::Colour(0xffff3a1e));
            g.fillRoundedRectangle(tab.withWidth(26.0f), 4.0f);
            g.fillRect(tab.withWidth(26.0f).withTrimmedLeft(20.0f));
            text(g, juce::String(v + 1), tab.getX() + 13.0f, tab.getCentreY() + 1.0f, 15.0f, juce::Colours::white, true, 26.0f);
            text(g, VOICE_NAME[v], tab.getX() + 26.0f + 70.0f, tab.getCentreY() + 1.0f, 15.0f, COAT.brighter(0.25f), true, 140.0f);
            for (int i = 0; i < 3; ++i) {
                const float cx = SW_X[i], cy = y0 + SW_DY;
                text(g, SWN[i], cx + 10.0f, cy - 30.0f, 9.0f, INK, true, 66.0f);
                const char *pos[3] = {"1", "2", "3"};
                if (i == 1)
                    pos[0] = "A", pos[1] = "B", pos[2] = "C";
                if (i == 2)
                    pos[0] = "LP", pos[1] = "BP", pos[2] = "HP";
                text(g, pos[0], cx + 24.0f, cy - 11.0f, 8.5f, INK, true, 22.0f);
                text(g, pos[1], cx + 24.0f, cy + 3.0f, 8.5f, INK, true, 22.0f);
                text(g, pos[2], cx + 24.0f, cy + 17.0f, 8.5f, INK, true, 22.0f);
            }
            g.drawLine(318.0f, y0 + 12.0f, 318.0f, y0 + LANE_H - 12.0f, 0.9f);
            g.drawLine(574.0f, y0 + 12.0f, 574.0f, y0 + LANE_H - 12.0f, 0.9f);
            for (int k = 0; k < NKNOB; ++k) {
                const float cx = LKX[k % 4], cy = y0 + LKY[k / 4];
                text(g, KNOB_NAME[k], cx, cy - 31.0f, 9.0f, INK, true, 60.0f);
                tick(cx, cy, VKD);
            }
            text(g, "TAP", TAP_X, y0 + 26.0f, 9.0f, INK, true, 50.0f);
            /* under the steps, as on the drum machines of old: a black line for each beat, a fine tick under
               every step, the beat's number under its first step */
            {
                const float by = seqY(v) + STEP_H * 0.5f + 9.0f;
                for (int b = 0; b < 4; ++b) {
                    const float bx0 = stepX(b * 4) - STEP_W * 0.5f, bx1 = stepX(b * 4 + 3) + STEP_W * 0.5f;
                    g.setColour(INK);
                    g.fillRect(bx0, by + 2.0f, bx1 - bx0, 1.6f);
                    text(g, juce::String(b + 1), bx0 + 6.0f, by + 16.0f, 8.0f, INK, true, 14.0f);
                }
                g.setColour(INK);
                for (int s = 0; s < NSTEP; ++s) {
                    const float tx = stepX(s);
                    g.drawLine(tx, by + 8.0f, tx, by + (s % 4 == 0 ? 14.0f : 11.0f), 0.9f);
                }
            }
        }
        for (int s = 0; s < NSTEP; ++s)
            text(g, juce::String(s + 1), stepX(s), laneY(0) + 26.0f, 9.0f, INK, true, 30.0f);
        /* the bar: transport, the functions, the name */
        g.setColour(INK);
        g.drawRoundedRectangle(FX0 + 6.0f, BAR_Y0, FX1 - FX0 - 12.0f, BAR_Y1 - BAR_Y0, 6.0f, 1.2f);
        static const char *const TK[4] = {"SHIFT", "PLAY", "REC", "RESET"};
        for (int i = 0; i < 4; ++i)
            text(g, TK[i], TK_X[i], FN_Y - 36.0f, 9.5f, INK, true, 58.0f);
        text(g, "HOST", TK_X[1], FN_Y + 34.0f, 7.0f, INK_SOFT, true, 58.0f);
        text(g, "TAP TEMPO", TK_X[3], FN_Y + 34.0f, 7.0f, INK_SOFT, true, 60.0f);
        g.drawLine(304.0f, BAR_Y0 + 12.0f, 304.0f, BAR_Y1 - 12.0f, 0.9f);
        for (int j = 0; j < (int)(sizeof FNS / sizeof FNS[0]); ++j) {
            const float cx = FN_X0 + FN_DX * (float)j;
            text(g, FNS[j].label, cx, FN_Y - 34.0f, 9.0f, INK, true, FN_DX - 2.0f);
            if (FNS[j].shiftLabel[0])
                text(g, FNS[j].shiftLabel, cx, FN_Y + 33.0f, 7.0f, INK_SOFT, true, FN_DX - 2.0f);
        }
        g.drawLine(1196.0f, BAR_Y0 + 12.0f, 1196.0f, BAR_Y1 - 12.0f, 0.9f);
        {
            g.setFont(font(34.0f, true));
            juce::String a = "HD-0815";
            float wa = juce::GlyphArrangement::getStringWidth(g.getCurrentFont(), a);
            float x = 0.5f * (1196.0f + FX1 - 6.0f) - wa * 0.5f;   /* (in the middle of its segment) */
            g.setColour(INK);
            g.drawText(a, juce::Rectangle<float>(x, BAR_Y0 + 18.0f, wa + 4.0f, 40.0f), juce::Justification::centredLeft, false);
            text(g, "swtdr34mz - DRUM & DRONE", 0.5f * (1196.0f + FX1 - 6.0f), BAR_Y1 - 32.0f, 7.5f, INK_SOFT, true, 140.0f);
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
        bg = swtd::picture(juce::Image::RGB, juce::jmax(1, (int)std::ceil(W * full)), juce::jmax(1, (int)std::ceil(H * full)), false);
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
            glow(k->getBounds().toFloat().getCentre().translated(0.0f, -0.472f * (k->h * 0.5f - 2.6f)), k->litNow);
        for (auto *k : taps)
            glow(k->getBounds().toFloat().getCentre().translated(0.0f, -0.472f * (k->h * 0.5f - 2.6f)), k->litNow);
        for (auto *k : transport)
            glow(k->getBounds().toFloat().getCentre().translated(0.0f, -0.472f * (k->h * 0.5f - 2.6f)), k->litNow);
        for (auto *b : buttons)
            glow(b->getBounds().toFloat().getCentre().translated(0.0f, -0.472f * (b->h * 0.5f - 2.6f)), b->litNow);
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
    for (const auto &gr : GROUPS) {
        auto area = juce::Rectangle<float>(gr.x0 - 4.0f, gr.y0, gr.x1 - gr.x0 + 8.0f, gr.y1 - gr.y0 + 4.0f);
        auto tab = szoom::tabFor(gr.name, font(13.2f, true), gr.x0, gr.y0 - 8.0f, 16.0f, juce::Justification::horizontallyCentred,
                                 gr.x1 - gr.x0);
        v.push_back({area, tab});
    }
    for (int i = 0; i < NVOICE; ++i) {
        const float y0 = laneY(i);
        auto area = juce::Rectangle<float>(FX0 + 2.0f, y0 - 4.0f, FX1 - FX0 - 4.0f, LANE_H + 8.0f);
        auto tab = szoom::tabFor(VOICE_NAME[i], font(15.0f, true), 78.0f, y0 + 9.0f, 20.0f, juce::Justification::horizontallyCentred, 140.0f);
        v.push_back({area, tab});
    }
    return v;
}
} // namespace hdui
