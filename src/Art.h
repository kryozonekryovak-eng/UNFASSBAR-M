/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (UNFASSBAR M) */
/* The panel's materials, drawn once and kept as images at the resolution the screen needs: the lacquer (lime, with
 * metallic flake in it; its fine orange peel lit pixel by pixel by a desk lamp over the top right - its reflection
 * shows only where the coat is smoother, fingerprints show in it as oil does, dust lies on it), the black knobs
 * (each a shade different), the rubber buttons with the red lamp under them, the VFD's glass, the rack ears' slots
 * and screws, the jacks. */
#pragma once
#include <juce_graphics/juce_graphics.h>
#include <vector>
#include <atomic>

namespace um_art {

struct Print { juce::Point<float> at; float size, angle; juce::uint32 seed; };     /* a fingerprint */
struct Light { float lx, ly, lz, vx, vy, vz; };          /* the lamp and the eye, in panel units (z: above it) */
extern const Light LAMP;

/* the lacquer (with its dust, under every control); flake: how much metal is in it */
juce::Image paint(int w, int h, float scale, juce::Colour base, juce::uint32 seed, Light light,
                  const std::vector<juce::Rectangle<float>> &wear, const std::vector<Print> &prints,
                  const std::atomic<bool> *abort = nullptr, float grain = 1.0f, float flake = 0.0f,
                  juce::Rectangle<float> part = {});
void releaseCaches();

void screw(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed, bool black = true);
void recess(juce::Graphics &g, juce::Rectangle<float> r, float corner, float depth);
void jack(juce::Graphics &g, juce::Point<float> c, float r);
void led(juce::Graphics &g, juce::Point<float> c, float r, juce::Colour col, float on);
/* a scratch: through the coat to the metal (bright, its edges dark); from a, its way and length; deep 0..1 */
void scratch(juce::Graphics &g, juce::Point<float> a, float angle, float length, float bend, float deep, juce::uint32 seed);
/* a chipped corner: the paint gone, the aluminium under it (corner: 0 TL 1 TR 2 BL 3 BR) */
void chip(juce::Graphics &g, juce::Rectangle<float> r, int corner, juce::uint32 seed);
/* a scratch in glass: only where it catches the light */
void glassScratch(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, float bend, juce::uint32 seed);
juce::Image knob(float diameter, juce::uint32 seed, float scale);
/* a knob as a solid body, lit pixel by pixel (seen a little from the front: its side wall shows), its base centred
   in a (d + KNOB3D_PAD) square image. type 0: black knurled body, brushed aluminium cap; 1: the wavetable knob's black ring
   (flat top, the dial sits on it); 2: the red dial. Its pointer is drawn on top: knobLift() says how far up its top
   (top = true) or its body's top shows. */
juce::Image knob3d(float diameter, juce::uint32 seed, float scale, int type);
float knobLift(float diameter, int type, bool top);
constexpr float KNOB3D_PAD = 64.0f;       /* a black knob (its line drawn as it turns) */
void powerButton(juce::Graphics &g, juce::Rectangle<float> r);
void rubberButton(juce::Graphics &g, juce::Point<float> c, float r, float lit, bool down, juce::uint32 seed);
void vfdGlass(juce::Graphics &g, juce::Rectangle<float> r);
/* the wavetable knob's inner dial: red plastic, a dimple in its skirt, the lamp in it (its line drawn as it turns) */
juce::Image innerKnob(float diameter, juce::uint32 seed, float scale);
/* one of the panel's keys: a small rounded-square cap of dark grey plastic in its collar (lit: its LED beside it) */
void key(juce::Graphics &g, juce::Rectangle<float> r, bool down, juce::uint32 seed);
void rackSlot(juce::Graphics &g, juce::Rectangle<float> r);
void rackScrew(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed);

/* the fader palette (as on SCHULTZ and JD-NEIN): a slider cap lit by the lamp (52 x 44 units, its centre at 26, 20;
   cx, cy: where it stands), its slot, a section's printed band */
juce::Image cap(juce::uint32 seed, float scale, float cx, float cy);
constexpr float CAP_W = 52, CAP_H = 44, CAP_CX = 26, CAP_CY = 20;
void sliderSlot(juce::Graphics &g, juce::Rectangle<float> r);
void stripe(juce::Graphics &g, juce::Rectangle<float> r, juce::Colour c, juce::uint32 seed);

} // namespace um_art
