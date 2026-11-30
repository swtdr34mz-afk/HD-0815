/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HD-0815, after SUPER GEMEIN) */
/* The panel's materials, rendered at the screen's own pixel density (SUPER GEMEIN's way): the powder coat on the
 * steel with its fine orange-peel, the coat thicker and thinner in patches, the lamp's fall-off and its broken
 * reflection, a few years of use; the knobs and the square buttons rendered pixel by pixel as the solid things they
 * are, each its own (its plastic, its use: polish, grime, a thumb's shine, now and then a print), their shadow traced
 * in the lamp's light; the chrome bat toggles traced in light. The light: a lamp to move, its colour, its hardness,
 * five scenes. HQ: every part its own and finest; SQ: lighter, for slower computers. */
#pragma once
#include <juce_graphics/juce_graphics.h>
#include <vector>

namespace art {

enum Tone { WHITE, CYAN, DARK, BLACK };

/* the coat's colour (the toggles mirror it) */
void setCoat(juce::Colour c);
juce::Colour coat();

void coatFace(juce::Graphics &g, juce::Rectangle<float> r, float sc);
void coatPatches(juce::Graphics &g, juce::Rectangle<float> r);
void lampFalloff(juce::Graphics &g, juce::Rectangle<float> r);
void lampReflection(juce::Graphics &g, juce::Rectangle<float> r, float px);
void wear(juce::Graphics &g, juce::Rectangle<float> r, float px, const std::vector<juce::Point<float>> &played,
          const std::vector<juce::Rectangle<float>> &keepOut);
void panelEdge(juce::Graphics &g, juce::Rectangle<float> r);
void releaseRendered();

void setHQ(bool hq);
bool isHQ();
struct Light { float u = -0.36f, v = -0.45f, warm = 0.08f, hard = 0.55f, room = 1.0f, vignette = 0.0f; int scene = 0; bool custom = false; };
void setLight(const Light &l);
const Light &light();
void lightVector(float &x, float &y, float &z);
Light scene(int i);
const char *sceneName(int i);
constexpr int NSCENES = 5;

/* a knob (r: its square, the knob 0.84 of it): its body with its shadow; its pointer (pos 0..1 over +-sweep pi) */
void knobBody(juce::Graphics &g, juce::Rectangle<float> r, int seed, Tone tone);
void knobPointer(juce::Graphics &g, juce::Rectangle<float> r, float pos, float sweep, Tone tone);
void faderCapBody(juce::Graphics &g, juce::Rectangle<float> cap, int seed, float height, Tone tone);
/* a square plastic button in its opening, with its shadow (r: the cap) */
void buttonBody(juce::Graphics &g, juce::Rectangle<float> r, bool dark, bool down, int seed);
void led(juce::Graphics &g, juce::Point<float> c, float r, float on);

/* a bat toggle traced in light: c its centre, size its scale (1: 40 x 54 units), position 0 the lever up */
void toggleTraced(juce::Graphics &g, juce::Point<float> c, float size, int position, int positions, int variant, bool horizontal);
void releaseToggles();

} // namespace art
