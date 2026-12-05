/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (UNFASSBAR M) */
/* The skins: Classic Blue (the original coat) and five more. Each is drawn in code behind the real controls, so it is
 * sharp at every window size and nothing in it lies where a knob is not. */
#pragma once
#include <juce_graphics/juce_graphics.h>
#include <cmath>

namespace um_skin {

enum { CLASSIC, ORANGE_TIGER, HOLO_ZEBRA, PINK, NEON, MATTE, COUNT };

struct Skin {
    const char *name;
    juce::uint32 base, ink, accent;       /* the ground, the print and frames, the M */
    juce::uint32 glowA, glowB;            /* traces and knob rings (0: none) */
};

inline const Skin &get(int i)
{
    static const Skin s[COUNT] = {
        { "Classic Blue", 0xff2a5f9e, 0xfff1f3f7, 0xffe8392a, 0, 0 },
        { "Orange Tiger", 0xff8e1c0c, 0xffffe9d6, 0xffffffff, 0xffff9a3c, 0xffff5a28 },
        { "Holo Zebra",   0xff17171f, 0xfff4f4ff, 0xffffffff, 0xff7dffd0, 0xffd58cff },
        { "Pink",         0xffc22478, 0xffffe3f6, 0xffffc4ee, 0xffff9be6, 0xffd9a0ff },
        { "Neon",         0xff0d1236, 0xffcdf8ff, 0xff4ef2ff, 0xff35e8ff, 0xffc94bff },
        { "Matte Black",  0xff161618, 0xffd9d9dc, 0xffffffff, 0, 0 },
    };
    return s[juce::jlimit(0, (int)COUNT - 1, i)];
}

/* the glow's colour at a place across the panel */
inline juce::Colour glow(int id, float x, float W)
{
    if (id == HOLO_ZEBRA) return juce::Colour::fromHSV(std::fmod(x / W * 2.2f + 0.05f, 1.0f), 0.5f, 1.0f, 1.0f);
    return juce::Colour(get(id).glowA).interpolatedWith(juce::Colour(get(id).glowB), juce::jlimit(0.0f, 1.0f, x / W));
}

/* a lit line: a soft halo, then its bright core */
inline void glowStroke(juce::Graphics &g, const juce::Path &p, juce::Colour c)
{
    const auto round = juce::PathStrokeType::rounded;
    g.setColour(c.withAlpha(0.10f)); g.strokePath(p, juce::PathStrokeType(13.0f, juce::PathStrokeType::curved, round));
    g.setColour(c.withAlpha(0.24f)); g.strokePath(p, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, round));
    g.setColour(c.interpolatedWith(juce::Colours::white, 0.35f)); g.strokePath(p, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, round));
}

/* the ground of a skin (not Classic): W x H panel units at scale s; part: only that area (the section zoom) */
inline juce::Image coat(int id, float W, float H, float s, juce::Rectangle<float> part = {})
{
    using juce::Colour;
    if (part.isEmpty()) part = { 0, 0, W, H };
    juce::Image im(juce::Image::ARGB, juce::jmax(1, (int)std::lround(part.getWidth() * s)),
                   juce::jmax(1, (int)std::lround(part.getHeight() * s)), true, juce::SoftwareImageType());
    juce::Graphics g(im);
    g.addTransform(juce::AffineTransform::translation(-part.getX(), -part.getY()).scaled(s));
    const auto &k = get(id);
    g.fillAll(Colour(k.base));
    juce::Random rnd(0x51A1 + id);

    auto wash = [&](juce::ColourGradient gr) { g.setGradientFill(gr); g.fillRect(0.0f, 0.0f, W, H); };
    if (id == ORANGE_TIGER) {
        juce::ColourGradient gr(Colour(0xff5c0f10), 0, 0, Colour(0xff6a1208), W, H, false);
        gr.addColour(0.45, Colour(0xffe8600c)); gr.addColour(0.7, Colour(0xffb52f0a));
        wash(gr);
    } else if (id == PINK) {
        juce::ColourGradient gr(Colour(0xffd62a6c), 0, 0, Colour(0xffb0186a), W, 0, false);
        gr.addColour(0.45, Colour(0xffcf2c8e));
        wash(gr);
        wash(juce::ColourGradient(Colour(0x00a64ad0), 0, H * 0.35f, Colour(0xd09a52d8), 0, H, false));
    } else if (id == NEON) {
        wash(juce::ColourGradient(Colour(0xff111a48), W * 0.3f, 0, Colour(0xff0a0b26), W, H, true));
    }

    if (id == ORANGE_TIGER || id == HOLO_ZEBRA) {
        /* the stripes: slanted, wavy, tapering to points */
        juce::Path stripes;
        for (float x0 = -500.0f; x0 < W + 200.0f; x0 += 135.0f) {
            for (float y0 = -150.0f - rnd.nextFloat() * 200.0f; y0 < H;) {
                const float len = 380.0f + rnd.nextFloat() * 520.0f, wide = 34.0f + rnd.nextFloat() * 36.0f, ph = rnd.nextFloat() * 6.28f;
                const int n = 24;
                juce::Array<juce::Point<float>> a, b;
                for (int i = 0; i <= n; i++) {
                    const float t = (float)i / n, y = y0 + len * t;
                    const float x = x0 + (H - y) * 0.42f + 22.0f * std::sin(t * 7.0f + ph);
                    const float w = wide * std::sin(t * 3.14159f) * (0.8f + 0.25f * std::sin(t * 13.0f + ph));
                    a.add({ x - w * 0.5f, y }); b.add({ x + w * 0.5f, y });
                }
                stripes.startNewSubPath(a[0]);
                for (int i = 1; i <= n; i++) stripes.lineTo(a[i]);
                for (int i = n; i >= 0; i--) stripes.lineTo(b[i]);
                stripes.closeSubPath();
                y0 += len + 30.0f + rnd.nextFloat() * 90.0f;
            }
        }
        if (id == ORANGE_TIGER) { g.setColour(Colour(0xc8300612)); g.fillPath(stripes); }
        else {
            juce::ColourGradient rb(Colour(0xff5a3f8c), 0, 0, Colour(0xff5a3f8c), 900.0f, 500.0f, false);
            rb.addColour(0.2, Colour(0xff2f6f8a)); rb.addColour(0.4, Colour(0xff3f8a55));
            rb.addColour(0.6, Colour(0xff9a8a30)); rb.addColour(0.8, Colour(0xff9a4a62));
            juce::FillType fill(rb);
            g.setFillType(fill); g.fillPath(stripes);
        }
    }

    /* the finish: a fine fleck (the same grain in a zoomed part) */
    for (int i = 0; i < 26000; i++) {
        const float x = rnd.nextFloat() * W, y = rnd.nextFloat() * H;
        const bool light = rnd.nextBool();
        const float a = rnd.nextFloat() * (id == MATTE ? 0.07f : 0.12f);
        if (!part.contains(x, y)) continue;
        g.setColour((light ? juce::Colours::white : juce::Colours::black).withAlpha(a));
        g.fillRect(x, y, 1.6f, 1.6f);
    }

    if (k.glowA != 0) {
        /* circuit traces: bundles that run, turn 45 degrees and end in a solder ring. {x, y, dx1, slant, dx2} */
        const float runs[][5] = {
            { 540, 22, 120, 66, 150 },   { 900, 30, 120, 60, 420 },  { 1560, 24, 200, 0, 0 },   { 1680, 100, 90, -60, 90 },
            { 40, 134, 150, 14, 330 },   { 640, 112, 200, 36, 260 }, { 1180, 96, 160, -44, 190 }, { 60, 644, 420, 20, 300 },
            { 1020, 662, 260, -22, 420 }, { 1900, 645, 200, 18, 330 }, { 120, 1196, 300, 20, 380 }, { 1180, 1192, 260, 24, 420 },
            { 2060, 1198, 180, 0, 160 }, { 2420, 40, 60, 70, 40 }
        };
        for (auto &r : runs)
            for (int j = 0; j < 3; j++) {
                const float o = (float)j * 11.0f, x = r[0] + o * 1.5f, y = r[1] + o, slant = r[3];
                juce::Path p;
                p.startNewSubPath(x, y);
                p.lineTo(x + r[2], y);
                p.lineTo(x + r[2] + std::abs(slant), y + slant);
                p.lineTo(x + r[2] + std::abs(slant) + r[4], y + slant);
                const auto c = glow(id, x + r[2], W);
                glowStroke(g, p, c);
                const auto e = p.getCurrentPosition();
                juce::Path ring; ring.addEllipse(e.x - 1.0f, e.y - 4.5f, 9.0f, 9.0f);
                glowStroke(g, ring, c);
            }
    }
    return im;
}

} // namespace um_skin
