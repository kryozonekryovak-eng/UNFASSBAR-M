/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (UNFASSBAR M) */
#include "Art.h"
#include <cmath>
#include <map>
#include <thread>

using juce::Colour;
using juce::Image;

namespace {
constexpr float PI = 3.14159265f;

inline juce::uint32 hash2(int x, int y, juce::uint32 seed)
{
    juce::uint32 h = (juce::uint32)x * 374761393u + (juce::uint32)y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
inline float hf(juce::uint32 h) { return (float)(h & 0xffffff) / 16777216.0f; }
float vnoise(float x, float y, juce::uint32 seed)
{
    int xi = (int)std::floor(x), yi = (int)std::floor(y);
    float fx = x - (float)xi, fy = y - (float)yi;
    fx = fx * fx * (3.0f - 2.0f * fx); fy = fy * fy * (3.0f - 2.0f * fy);
    float a = hf(hash2(xi, yi, seed)), b = hf(hash2(xi + 1, yi, seed)), c = hf(hash2(xi, yi + 1, seed)), d = hf(hash2(xi + 1, yi + 1, seed));
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
inline float smooth(float a, float b, float x) { float t = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline juce::uint8 c8(float v) { return (juce::uint8)juce::jlimit(0, 255, (int)std::lround(v)); }

struct Rng {
    juce::uint32 s;
    explicit Rng(juce::uint32 seed) : s(seed | 1u) {}
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) / 16777216.0f; }
    float bi() { return next() * 2.0f - 1.0f; }
};

std::map<juce::uint64, Image> &cache() { static std::map<juce::uint64, Image> c; return c; }
} // namespace

namespace um_art {

void releaseCaches() { cache().clear(); }

/* -------------------------------------------------------------------------------- the coat --- */
/* the lamp: over the panel's top right, a little in front of it; the eye: in front of the middle */
const Light LAMP = { 2380.0f, -120.0f, 820.0f, 1500.0f, 520.0f, 3000.0f };

namespace {
struct V3 { float x, y, z; };
inline V3 norm3(V3 a) { float l = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); return { a.x / l, a.y / l, a.z / l }; }
inline float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

/* the coat's height at a point (units): orange peel in three sizes - the finest only shows close up */
inline float peel(float fx, float fy, juce::uint32 seed)
{
    return 0.55f * vnoise(fx * 1.3f, fy * 1.3f, seed) + 0.3f * vnoise(fx * 3.1f, fy * 3.1f, seed + 11)
         + 0.15f * vnoise(fx * 7.3f, fy * 7.3f, seed + 17);
}
}

Image paint(int w, int h, float scale, Colour base, juce::uint32 seed, Light L,
            const std::vector<juce::Rectangle<float>> &wear, const std::vector<Print> &prints, const std::atomic<bool> *abort,
            float grain, float flake, juce::Rectangle<float> part)
{
    /* (part: only that piece of the w x h coat, at this scale - the same grain, oil and dust as the whole has there) */
    const float px0 = part.isEmpty() ? 0.0f : part.getX(), py0 = part.isEmpty() ? 0.0f : part.getY();
    const int fullW = w, fullH = h;
    if (!part.isEmpty()) { w = (int)std::ceil(part.getWidth()); h = (int)std::ceil(part.getHeight()); }
    const int W = (int)std::lround((float)w * scale), H = (int)std::lround((float)h * scale);
    Image img(Image::RGB, W, H, false);
    const float br = base.getFloatRed() * 255, bg = base.getFloatGreen() * 255, bb = base.getFloatBlue() * 255;
    const V3 lampP = { L.lx, L.ly, L.lz }, eyeP = { L.vx, L.vy, L.vz };
    const float lampD0 = std::sqrt(L.lz * L.lz);
    /* the rows in bands, one band per core */
    int threads = juce::jlimit(1, 16, (int)std::thread::hardware_concurrency());
    std::vector<std::vector<juce::PixelRGB>> out((size_t)threads);
    auto band = [&](int t) {
        int y0 = H * t / threads, y1 = H * (t + 1) / threads;
        auto &px = out[(size_t)t];
        px.resize((size_t)W * (size_t)(y1 - y0));
        const float e = 0.5f / scale;                      /* (the step for the slope: half a pixel) */
        for (int y = y0; y < y1; y++) {
            if (abort && abort->load()) return;
            for (int x = 0; x < W; x++) {
                float fx = px0 + ((float)x + 0.5f) / scale, fy = py0 + ((float)y + 0.5f) / scale;
                /* how much hands polished it here (the grain flattened, a little gloss) */
                float pol = 0;
                for (auto &r : wear) {
                    if (fx < r.getX() - 40 || fx > r.getRight() + 40 || fy < r.getY() - 40 || fy > r.getBottom() + 40) continue;
                    float dx = std::max({ r.getX() - fx, 0.0f, fx - r.getRight() }), dy = std::max({ r.getY() - fy, 0.0f, fy - r.getBottom() });
                    pol = std::max(pol, 1.0f - smooth(0.0f, 40.0f, std::sqrt(dx * dx + dy * dy)));
                }
                if (pol > 0) pol *= 0.5f * vnoise(fx * 0.05f, fy * 0.05f, seed + 5) + 0.25f * vnoise(fx * 0.2f, fy * 0.2f, seed + 6);
                float amp = 0.055f * grain * (1.0f - 0.65f * pol);
                float h0 = peel(fx, fy, seed);
                float hx = (peel(fx + e, fy, seed) - h0) / e, hy = (peel(fx, fy + e, seed) - h0) / e;
                V3 n = norm3({ -hx * amp, -hy * amp, 1.0f });
                /* the coat's gloss: smoother in places (the lamp's reflection shows only there), oil where fingers were */
                /* (the noise turned against the grid, three sizes: no blocks, no edges - a coat is smoother here and there) */
                float gu = fx * 0.8f + fy * 0.6f, gv = -fx * 0.6f + fy * 0.8f;
                float gloss = 0.5f * vnoise(gu * 0.012f, gv * 0.017f, seed + 21) + 0.3f * vnoise(gu * 0.031f + 7.3f, gv * 0.029f, seed + 22)
                            + 0.2f * vnoise(gu * 0.083f, gv * 0.077f + 3.1f, seed + 23);
                gloss = 0.3f + 0.6f * smooth(0.25f, 0.8f, gloss) + 0.5f * pol;
                float oil = 0, dark = 0;
                for (auto &pr : prints) {
                    float dx = fx - pr.at.x, dy = fy - pr.at.y;
                    if (dx * dx + dy * dy > pr.size * pr.size * 2.2f) continue;
                    float ca = std::cos(pr.angle), sa = std::sin(pr.angle);
                    float u = (dx * ca + dy * sa) / pr.size, v = (-dx * sa + dy * ca) / (pr.size * 1.3f);
                    float rr = u * u + v * v;
                    if (rr > 1.2f) continue;
                    float m = (1.0f - smooth(0.55f, 1.15f, rr)) * (0.6f + 0.4f * vnoise(fx * 0.4f, fy * 0.4f, pr.seed));
                    float rad = std::sqrt(u * u + v * v * 0.8f) * pr.size;
                    float ridge = 0.5f + 0.5f * std::sin(rad * 12.0f + 1.2f * vnoise(fx * 0.6f, fy * 0.6f, pr.seed + 1) + std::atan2(v, u) * 0.3f);
                    oil = std::max(oil, m * ridge);
                    dark = std::max(dark, m * 0.03f);
                }
                /* the light */
                V3 p = { fx, fy, 0 };
                V3 toL = { lampP.x - p.x, lampP.y - p.y, lampP.z };
                float dist = std::sqrt(dot3(toL, toL));
                V3 l = { toL.x / dist, toL.y / dist, toL.z / dist };
                V3 v = norm3({ eyeP.x - p.x, eyeP.y - p.y, eyeP.z });
                V3 hv = norm3({ l.x + v.x, l.y + v.y, l.z + v.z });
                float att = (lampD0 * lampD0) / (dist * dist) * 0.65f + 0.35f;    /* (and the room's light) */
                float diff = std::max(0.0f, dot3(n, l));
                float nh = std::max(0.0f, dot3(n, hv));
                float shin = 18.0f + 90.0f * gloss + 300.0f * oil;
                float spec = (0.03f + 0.13f * gloss * gloss + 0.5f * oil) * std::pow(nh, shin) * att + 0.05f * std::pow(nh, 7.0f) * att;
                float slow = (vnoise(fx * 0.006f, fy * 0.006f, seed + 3) - 0.5f) * 0.05f;
                float k = (0.6f + 0.5f * diff * att) * (1.0f + slow - dark) + (h0 - 0.5f) * 0.04f;
                /* the metallic flake in the lacquer: each speck tilted its own way, a few catch the lamp */
                if (flake > 0.0f) {
                    int cx = (int)std::floor(fx * 1.6f), cy = (int)std::floor(fy * 1.6f);
                    juce::uint32 hh = hash2(cx, cy, seed + 77);
                    float tx = (hf(hh) - 0.5f) * 0.9f, ty = (hf(hh * 2654435761u) - 0.5f) * 0.9f;
                    V3 nf = norm3({ n.x + tx, n.y + ty, n.z });
                    float fl = std::max(0.0f, dot3(nf, hv));
                    spec += flake * (0.25f + 0.75f * gloss) * std::pow(fl, 90.0f) * att * 0.9f;
                    k += flake * (hf(hh * 7u) - 0.5f) * 0.05f;
                }
                float s255 = spec * 255.0f;
                px[(size_t)(y - y0) * (size_t)W + (size_t)x] = juce::PixelRGB();
                auto &q = px[(size_t)(y - y0) * (size_t)W + (size_t)x];
                q.setARGB(255, c8(br * k + s255), c8(bg * k + s255 * 0.96f), c8(bb * k + s255 * 0.88f));   /* (a warm lamp) */
            }
        }
    };
    std::vector<std::thread> pool;
    for (int t = 1; t < threads; t++) pool.emplace_back(band, t);
    band(0);
    for (auto &th : pool) th.join();
    if (abort && abort->load()) return {};
    {
        juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
        for (int t = 0; t < threads; t++) {
            int y0 = H * t / threads, y1 = H * (t + 1) / threads;
            for (int y = y0; y < y1; y++)
                for (int x = 0; x < W; x++) {
                    auto &q = out[(size_t)t][(size_t)(y - y0) * (size_t)W + (size_t)x];
                    bd.setPixelColour(x, y, Colour(q.getRed(), q.getGreen(), q.getBlue()));
                }
        }
    }
    /* dust: specks, lint, a hair or two; brighter where the lamp catches them; under the controls (drawn later) */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::translation(-px0, -py0).scaled(scale));
        Rng r(seed * 31u + 7u);
        int n = fullW * fullH / 4800;
        for (int k = 0; k < n; k++) {
            float x = r.next() * (float)fullW, y = r.next() * (float)fullH, s = 0.2f + r.next() * r.next() * 1.0f;
            float d2 = (x - L.lx) * (x - L.lx) + (y - L.ly) * (y - L.ly);
            float lit = 0.5f + 0.5f * std::exp(-d2 / (900.0f * 900.0f));
            g.setColour(Colour::greyLevel(0.55f + 0.35f * r.next()).withAlpha((0.08f + 0.2f * r.next()) * lit + 0.03f));
            g.fillEllipse(x, y, s, s * (0.7f + 0.5f * r.next()));
        }
        for (int k = 0; k < n / 40; k++) {
            float x = r.next() * (float)fullW, y = r.next() * (float)fullH, a = r.next() * 2 * PI, len = 3.0f + r.next() * 9.0f;
            juce::Path p;
            p.startNewSubPath(x, y);
            p.quadraticTo(x + std::cos(a) * len * 0.5f + r.bi() * 2, y + std::sin(a) * len * 0.5f + r.bi() * 2,
                          x + std::cos(a + r.bi() * 0.6f) * len, y + std::sin(a + r.bi() * 0.6f) * len);
            g.setColour(Colour::greyLevel(0.7f).withAlpha(0.14f + 0.14f * r.next()));
            g.strokePath(p, juce::PathStrokeType(0.18f + 0.15f * r.next()));
        }
    }
    return img;
}

/* ----------------------------------------------------------------------- hardware details --- */
void screw(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed, bool black)
{
    Rng rn(seed);
    g.setColour(Colour(0x90000000)); g.fillEllipse(c.x - r - 0.6f, c.y - r + 0.9f, r * 2 + 1.2f, r * 2 + 1.2f);
    juce::ColourGradient body(Colour(black ? 0xff4a4b4e : 0xffc9cbcd), c.x + r * 0.5f, c.y - r * 0.6f,
                              Colour(black ? 0xff0c0c0d : 0xff4a4c50), c.x - r * 0.6f, c.y + r * 0.8f, true);
    g.setGradientFill(body); g.fillEllipse(c.x - r, c.y - r, r * 2, r * 2);
    g.setColour(Colour(0x60000000)); g.drawEllipse(c.x - r, c.y - r, r * 2, r * 2, 0.6f);
    float a = rn.next() * PI;
    for (int k = 0; k < 2; k++) {
        float aa = a + (float)k * PI * 0.5f, sx = std::cos(aa) * r * 0.62f, sy = std::sin(aa) * r * 0.62f;
        g.setColour(Colour(0xe0050506)); g.drawLine(c.x - sx, c.y - sy, c.x + sx, c.y + sy, r * 0.28f);
        g.setColour(Colour(black ? 0x30ffffff : 0x40ffffff)); g.drawLine(c.x - sx + 0.3f, c.y - sy + 0.4f, c.x + sx + 0.3f, c.y + sy + 0.4f, r * 0.08f);
    }
    /* the lamp on its dome, a little; a scratch now and then */
    g.setColour(Colour(0x38fff6e8)); g.fillEllipse(c.x + r * 0.1f, c.y - r * 0.75f, r * 0.6f, r * 0.35f);
    if (rn.next() > 0.5f) {
        g.setColour(Colour(0x30ffffff));
        float a2 = rn.next() * 2 * PI;
        g.drawLine(c.x + std::cos(a2) * r * 0.3f, c.y + std::sin(a2) * r * 0.3f, c.x + std::cos(a2) * r * 0.9f, c.y + std::sin(a2) * r * 0.9f, 0.3f);
    }
}

void recess(juce::Graphics &g, juce::Rectangle<float> r, float corner, float depth)
{
    for (int i = 0; i < 6; i++) {
        float t = (float)i / 5.0f;
        g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.16f * (1.0f - t)));
        g.drawRoundedRectangle(r.expanded(depth * t * 0.6f).translated(0, -depth * 0.25f * (1 - t)), corner + depth * t * 0.5f, 1.0f);
    }
    g.setColour(Colour(0x22ffffff));
    g.drawLine(r.getX() + corner, r.getBottom() + 0.8f, r.getRight() - corner, r.getBottom() + 0.8f, 0.8f);
}

void jack(juce::Graphics &g, juce::Point<float> c, float r)
{
    juce::ColourGradient nut(Colour(0xffe2e3e5), c.x + r * 0.4f, c.y - r * 0.6f, Colour(0xff55575b), c.x - r * 0.5f, c.y + r * 0.7f, true);
    g.setColour(Colour(0x80000000)); g.fillEllipse(c.x - r - 1.5f, c.y - r + 2.0f, r * 2 + 3, r * 2 + 3);
    juce::Path hex;
    for (int i = 0; i < 6; i++) {
        float a = PI / 6 + (float)i * PI / 3;
        juce::Point<float> p(c.x + std::cos(a) * r, c.y + std::sin(a) * r);
        if (i == 0) hex.startNewSubPath(p); else hex.lineTo(p);
    }
    hex.closeSubPath();
    g.setGradientFill(nut); g.fillPath(hex);
    g.setColour(Colour(0x60000000)); g.strokePath(hex, juce::PathStrokeType(0.6f));
    /* the chrome sleeve, the hole */
    float s = r * 0.72f;
    juce::ColourGradient sl(Colour(0xfff2f2f3), c.x + s * 0.5f, c.y - s * 0.5f, Colour(0xff6a6c70), c.x - s * 0.6f, c.y + s * 0.6f, true);
    g.setGradientFill(sl); g.fillEllipse(c.x - s, c.y - s, s * 2, s * 2);
    float h = r * 0.46f;
    g.setColour(Colour(0xff0b0b0c)); g.fillEllipse(c.x - h, c.y - h, h * 2, h * 2);
    g.setColour(Colour(0x30ffffff)); g.drawEllipse(c.x - h, c.y - h, h * 2, h * 2, 0.6f);
}

void led(juce::Graphics &g, juce::Point<float> c, float r, Colour col, float on)
{
    on = juce::jlimit(0.0f, 1.0f, on);
    if (on > 0.02f) {
        juce::ColourGradient glow(col.withAlpha(0.55f * on), c.x, c.y, col.withAlpha(0.0f), c.x + r * 4.5f, c.y, true);
        g.setGradientFill(glow); g.fillEllipse(c.x - r * 4.5f, c.y - r * 4.5f, r * 9, r * 9);
    }
    g.setColour(Colour(0xc0000000)); g.fillEllipse(c.x - r - 0.8f, c.y - r - 0.6f, r * 2 + 1.6f, r * 2 + 1.6f);
    Colour off = col.withMultipliedBrightness(0.28f).withMultipliedSaturation(0.7f);
    Colour lit = off.interpolatedWith(col.brighter(0.25f), on);
    juce::ColourGradient body(lit.brighter(0.3f), c.x + r * 0.3f, c.y - r * 0.4f, lit.darker(0.5f), c.x - r * 0.5f, c.y + r * 0.7f, true);
    g.setGradientFill(body); g.fillEllipse(c.x - r, c.y - r, r * 2, r * 2);
    g.setColour(Colour(0x90ffffff).withAlpha(0.35f + 0.4f * on));
    g.fillEllipse(c.x + r * 0.05f, c.y - r * 0.62f, r * 0.55f, r * 0.4f);
}

void scratch(juce::Graphics &g, juce::Point<float> a, float angle, float length, float bend, float deep, juce::uint32 seed)
{
    Rng rn(seed);
    /* the line: never quite straight - it skips where the tool lifted, it wavers */
    const int N = std::max(8, (int)(length / 1.5f));
    std::vector<juce::Point<float>> pts;
    float ca = std::cos(angle), sa = std::sin(angle);
    for (int i = 0; i <= N; i++) {
        float t = (float)i / (float)N;
        float off = bend * 4.0f * t * (1 - t) * length * 0.15f + 0.35f * vnoise(t * 9.0f, 0.5f, seed) - 0.17f;
        pts.push_back({ a.x + ca * t * length - sa * off, a.y + sa * t * length + ca * off });
    }
    for (int pass = 0; pass < 3; pass++)
        for (int i = 0; i < N; i++) {
            float t = (float)i / (float)N;
            /* deepest in its middle, fading at both ends; gaps where it skipped */
            float w = std::sin(t * PI);
            w = std::pow(w, 0.6f) * (0.35f + 0.65f * vnoise(t * 6.0f, 1.5f, seed + 7));
            if (vnoise(t * 14.0f, 3.0f, seed + 9) < 0.22f) continue;
            float d = deep * w;
            if (d < 0.03f) continue;
            if (pass == 0) { g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.35f * d)); g.drawLine(pts[(size_t)i].x - 0.4f, pts[(size_t)i].y + 0.6f, pts[(size_t)i + 1].x - 0.4f, pts[(size_t)i + 1].y + 0.6f, 0.4f + 1.1f * d); }
            else if (pass == 1) { g.setColour(Colour(0xff9da1a7).withAlpha(0.25f + 0.6f * d)); g.drawLine(juce::Line<float>(pts[(size_t)i], pts[(size_t)i + 1]), 0.25f + 0.7f * d); }
            else if (d > 0.4f && rn.next() > 0.35f) { g.setColour(Colour(0xfff4f2ee).withAlpha(0.25f * d)); g.drawLine(juce::Line<float>(pts[(size_t)i], pts[(size_t)i + 1]), 0.2f); }
        }
    /* a few hairlines beside it (the same knock) */
    for (int k = 0; k < 2; k++) {
        float t0 = 0.2f + 0.5f * rn.next(), off = (rn.next() > 0.5f ? 1.0f : -1.0f) * (1.5f + rn.next() * 2.0f);
        juce::Point<float> p0(a.x + ca * t0 * length - sa * off, a.y + sa * t0 * length + ca * off);
        float l2 = length * (0.1f + 0.2f * rn.next());
        g.setColour(Colour(0xff9da1a7).withAlpha(0.15f + 0.15f * deep));
        g.drawLine(p0.x, p0.y, p0.x + ca * l2, p0.y + sa * l2, 0.2f);
    }
}

void chip(juce::Graphics &g, juce::Rectangle<float> r, int corner, juce::uint32 seed)
{
    /* the outline: from the corner, a ragged edge (paint flakes off in bites) */
    float cx = corner & 1 ? r.getRight() : r.getX(), cy = corner & 2 ? r.getBottom() : r.getY();
    float sx = corner & 1 ? -1.0f : 1.0f, sy = corner & 2 ? -1.0f : 1.0f;
    juce::Path p;
    p.startNewSubPath(cx, cy);
    const int N = 48;
    for (int i = 0; i <= N; i++) {
        float a = (float)i / (float)N * PI * 0.5f;
        /* (big, soft bites, a little jagged only at their rims) */
        float rr = (0.6f + 0.4f * vnoise((float)i * 0.12f, 0.3f, seed)) * (0.93f + 0.07f * vnoise((float)i * 0.9f, 2.1f, seed + 3));
        p.lineTo(cx + sx * std::cos(a) * r.getWidth() * rr, cy + sy * std::sin(a) * r.getHeight() * rr);
    }
    p.closeSubPath();
    juce::Graphics::ScopedSaveState clipToPanel(g);
    g.reduceClipRegion(r.toNearestInt());
    /* the paint's broken edge: raised, light on the lamp side; under it the bare metal, brushed and dull */
    g.setColour(Colour(0x70000000)); g.strokePath(p, juce::PathStrokeType(1.6f));
    juce::Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(p);
    juce::ColourGradient al(Colour(0xffa9acb0), r.getRight(), r.getY(), Colour(0xff5d6064), r.getX(), r.getBottom(), false);
    g.setGradientFill(al); g.fillRect(r.expanded(2));
    Rng rn(seed);
    for (int k = 0; k < 60; k++) {
        float y = r.getY() + rn.next() * r.getHeight();
        g.setColour(rn.next() > 0.5f ? Colour(0x22ffffff) : Colour(0x20000000));
        g.drawLine(r.getX(), y, r.getRight(), y + rn.bi() * 0.8f, 0.3f);
    }
    /* grime worked into it, a little oxidised */
    for (int k = 0; k < 30; k++) {
        float x = r.getX() + rn.next() * r.getWidth(), y = r.getY() + rn.next() * r.getHeight(), s = 0.5f + rn.next() * 2.5f;
        g.setColour(Colour(0xff2b2a27).withAlpha(0.15f + 0.25f * rn.next())); g.fillEllipse(x, y, s, s * 0.7f);
    }
    g.setColour(Colour(0x60e8e6e0)); g.strokePath(p, juce::PathStrokeType(0.6f), juce::AffineTransform::translation(0.5f, -0.6f));
}

void glassScratch(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, float bend, juce::uint32 seed)
{
    const int N = 60;
    juce::Point<float> n(-(b.y - a.y), b.x - a.x);
    float len = n.getDistanceFromOrigin();
    n = n / len;
    for (int i = 0; i < N; i++) {
        float t0 = (float)i / N, t1 = (float)(i + 1) / N;
        auto at = [&](float t) { float o = bend * 4.0f * t * (1 - t) * len * 0.1f + 0.3f * (vnoise(t * 11.0f, 0.2f, seed) - 0.5f); return a + (b - a) * t + n * o; };
        /* glass shows a scratch only where it throws the light back: brighter in a stretch, all but gone elsewhere */
        float catchL = std::pow(std::max(0.0f, std::sin((t0 * 1.6f + 0.15f) * PI)), 3.0f) * (0.5f + 0.5f * vnoise(t0 * 8.0f, 1.0f, seed + 2));
        if (vnoise(t0 * 18.0f, 4.0f, seed + 5) < 0.18f) continue;
        g.setColour(Colour(0xffeef4ff).withAlpha(0.05f + 0.5f * catchL));
        g.drawLine(juce::Line<float>(at(t0), at(t1)), 0.35f + 0.25f * catchL);
        if (catchL > 0.5f) { g.setColour(Colour(0xffeef4ff).withAlpha(0.08f * catchL)); g.drawLine(juce::Line<float>(at(t0), at(t1)), 2.2f); }
    }
}

/* ------------------------------------------------------------------------------------- knobs --- */
Image knob(float d, juce::uint32 seed, float scale)
{
    /* a studio knob: a black skirt, finely knurled, a polished chamfer, the cap of brushed aluminium (its brushing in
       rings, as turned on a lathe; the lamp's highlight a soft band across it). No two alike: the brushing's angle,
       the metal's tone, a hairline scratch on some, a speck of dust in the knurl of others. */
    juce::uint64 key = (8ull << 60) ^ ((juce::uint64)(int)(scale * 4) << 52) ^ ((juce::uint64)(int)(d * 10) << 32) ^ seed;
    auto it = cache().find(key);
    if (it != cache().end()) return it->second;
    Rng rn(seed);
    float size = d + 30.0f;
    Image img(Image::ARGB, (int)(size * scale), (int)(size * scale), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(scale));
    const float c = size * 0.5f, R = d * 0.5f;
    /* the shadow on the panel: soft, thrown down and to the left (the lamp is top right) */
    for (int i = 0; i < 10; i++) {
        float t = (float)i / 9.0f;
        g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.11f * (1 - t)));
        float rr = R + 1.0f + t * 11.0f;
        g.fillEllipse(c - rr - 3.5f, c - rr + 5.0f, rr * 2, rr * 2);
    }
    /* the skirt: satin black, the knurl's ridges catching the light on the lamp's side */
    juce::ColourGradient side(Colour(0xff3d3f44), c + R * 0.6f, c - R * 0.75f, Colour(0xff060607), c - R * 0.6f, c + R * 0.85f, true);
    g.setGradientFill(side); g.fillEllipse(c - R, c - R, R * 2, R * 2);
    const int ridges = juce::jmax(40, (int)(d * 1.25f));
    for (int k = 0; k < ridges; k++) {
        float a = (float)k / (float)ridges * 2 * PI;
        float lit = juce::jmax(0.0f, std::cos(a - 0.75f));
        g.setColour(Colour::greyLevel(0.08f + 0.5f * lit * lit).withAlpha(0.75f));
        g.drawLine(c + std::sin(a) * R * 0.80f, c - std::cos(a) * R * 0.80f, c + std::sin(a) * R * 0.985f, c - std::cos(a) * R * 0.985f, 0.7f);
    }
    g.setColour(Colour(0x70000000)); g.drawEllipse(c - R, c - R, R * 2, R * 2, 0.9f);
    /* the chamfer: a bright polished ring between skirt and cap */
    const float T = R * 0.74f;
    {
        juce::ColourGradient ch(Colour(0xfff2f2f0), c + T * 0.7f, c - T * 0.7f, Colour(0xff2b2c2f), c - T * 0.7f, c + T * 0.7f, false);
        ch.addColour(0.45, Colour(0xff8e9094));
        g.setGradientFill(ch); g.fillEllipse(c - T - 2.6f, c - T - 2.6f, (T + 2.6f) * 2, (T + 2.6f) * 2);
    }
    /* the cap: aluminium, a little darker or brighter knob to knob */
    float tone = 0.86f + 0.16f * rn.next();
    juce::ColourGradient cap(Colour(0xffd9dbde).withMultipliedBrightness(tone), c + T * 0.5f, c - T * 0.6f, Colour(0xff7d8085).withMultipliedBrightness(tone), c - T * 0.6f, c + T * 0.7f, true);
    g.setGradientFill(cap); g.fillEllipse(c - T, c - T, T * 2, T * 2);
    {
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path clip; clip.addEllipse(c - T, c - T, T * 2, T * 2);
        g.reduceClipRegion(clip);
        /* the brushing: fine rings, each a shade lighter or darker */
        for (float rr = 1.0f; rr < T; rr += 0.55f) {
            float v = rn.next();
            g.setColour((v > 0.5f ? Colour(0xffffffff) : Colour(0xff000000)).withAlpha(0.035f + 0.05f * std::abs(v - 0.5f)));
            g.drawEllipse(c - rr, c - rr, rr * 2, rr * 2, 0.45f);
        }
        /* the lamp: a soft bright band through the middle, along the brushing's direction - an anisotropic shine */
        float ang = 0.78f + (rn.next() - 0.5f) * 0.25f;
        for (int k = 0; k < 2; k++) {
            float a2 = ang + (float)k * PI;
            juce::Path wedge;
            wedge.startNewSubPath(c, c);
            wedge.lineTo(c + std::sin(a2 - 0.32f) * T * 1.2f, c - std::cos(a2 - 0.32f) * T * 1.2f);
            wedge.lineTo(c + std::sin(a2 + 0.32f) * T * 1.2f, c - std::cos(a2 + 0.32f) * T * 1.2f);
            wedge.closeSubPath();
            juce::ColourGradient sh(Colour(0xffffffff).withAlpha(k == 0 ? 0.34f : 0.14f), c, c,
                                    Colour(0x00ffffff), c + std::sin(a2) * T, c - std::cos(a2) * T, true);
            g.setGradientFill(sh); g.fillPath(wedge);
        }
        /* a hairline scratch on some caps */
        if (rn.next() > 0.6f) {
            float a = rn.next() * 2 * PI, r0 = T * (0.2f + 0.4f * rn.next());
            g.setColour(Colour(0x50ffffff));
            g.drawLine(c + std::cos(a) * r0, c + std::sin(a) * r0, c + std::cos(a + 0.4f) * (r0 + T * 0.3f), c + std::sin(a + 0.4f) * (r0 + T * 0.3f), 0.35f);
        }
    }
    g.setColour(Colour(0x55000000)); g.drawEllipse(c - T, c - T, T * 2, T * 2, 0.7f);
    /* a speck of dust in the knurl */
    if (rn.next() > 0.5f) {
        float a = rn.next() * 2 * PI;
        g.setColour(Colour(0xa0d6d0c4)); g.fillEllipse(c + std::cos(a) * R * 0.9f, c + std::sin(a) * R * 0.9f, 1.1f, 0.8f);
    }
    cache()[key] = img;
    return img;
}

void powerButton(juce::Graphics &g, juce::Rectangle<float> r)
{
    recess(g, r.expanded(3.0f), 4.0f, 3.5f);
    g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(r.expanded(3.0f), 4.0f);
    juce::ColourGradient body(Colour(0xff2a2b2e), r.getRight(), r.getY(), Colour(0xff0b0b0c), r.getX(), r.getBottom(), false);
    g.setGradientFill(body); g.fillRoundedRectangle(r, 3.0f);
    auto in = r.reduced(r.getWidth() * 0.12f);
    juce::ColourGradient dish(Colour(0xff0e0e0f), in.getX(), in.getY(), Colour(0xff222326), in.getX(), in.getBottom(), false);
    g.setGradientFill(dish); g.fillRoundedRectangle(in, 2.0f);
    g.setColour(Colour(0x30ffffff)); g.drawLine(r.getX() + 3, r.getY() + 1, r.getRight() - 3, r.getY() + 1, 0.8f);
}


/* the Supernova's buttons: a round rubber cap in a dark collar, a red lamp under it (lit, the whole cap glows) */
void rubberButton(juce::Graphics &g, juce::Point<float> c, float r, float lit, bool down, juce::uint32 seed)
{
    Rng rn(seed);
    lit = juce::jlimit(0.0f, 1.0f, lit);
    /* the glow on the panel round it */
    if (lit > 0.02f) {
        juce::ColourGradient halo(Colour(0xffff2a12).withAlpha(0.32f * lit), c.x, c.y, Colour(0x00ff2a12), c.x + r * 2.6f, c.y, true);
        g.setGradientFill(halo); g.fillEllipse(c.x - r * 2.6f, c.y - r * 2.6f, r * 5.2f, r * 5.2f);
    }
    /* the collar (a hole in the panel, its edge), the cap's shadow */
    g.setColour(Colour(0x50000000)); g.fillEllipse(c.x - r - 2.4f, c.y - r + 1.2f, r * 2 + 4.8f, r * 2 + 4.8f);
    g.setColour(Colour(0xff0c0c0d)); g.fillEllipse(c.x - r - 1.6f, c.y - r - 1.6f, r * 2 + 3.2f, r * 2 + 3.2f);
    g.setColour(Colour(0x28ffffff)); g.drawEllipse(c.x - r - 1.8f, c.y - r - 1.4f, r * 2 + 3.6f, r * 2 + 3.6f, 0.6f);
    float dr = down ? r * 0.93f : r;
    float cy = c.y + (down ? 0.6f : 0.0f);
    /* the rubber: dark grey, matte; lit, red light through it - brightest in the middle */
    float tone = 0.92f + 0.14f * rn.next();
    Colour off1 = Colour(0xff4b4d52).withMultipliedBrightness(tone), off2 = Colour(0xff17181a);
    Colour on1 = Colour(0xffff5a3a), on2 = Colour(0xffa3150c);
    Colour c1 = off1.interpolatedWith(on1, lit), c2 = off2.interpolatedWith(on2, lit);
    juce::ColourGradient body(c1, c.x + dr * 0.35f, cy - dr * 0.45f, c2, c.x - dr * 0.6f, cy + dr * 0.85f, true);
    g.setGradientFill(body); g.fillEllipse(c.x - dr, cy - dr, dr * 2, dr * 2);
    if (lit > 0.02f) {
        juce::ColourGradient core(Colour(0xffffd2b0).withAlpha(0.55f * lit), c.x, cy, Colour(0x00ff6040), c.x + dr * 0.75f, cy, true);
        g.setGradientFill(core); g.fillEllipse(c.x - dr * 0.75f, cy - dr * 0.75f, dr * 1.5f, dr * 1.5f);
    }
    /* the rim a little darker; the lamp in its top right, soft (rubber) */
    g.setColour(Colour(0x40000000)); g.drawEllipse(c.x - dr + 0.4f, cy - dr + 0.4f, dr * 2 - 0.8f, dr * 2 - 0.8f, 1.0f);
    g.setColour(Colour(0xfffff4e6).withAlpha(0.10f + 0.07f * rn.next() + 0.1f * lit));
    g.fillEllipse(c.x - dr * 0.05f, cy - dr * 0.78f, dr * 0.72f, dr * 0.42f);
    /* worn shine on some (the ones pressed most), a speck of dust on others */
    if (rn.next() > 0.6f) { g.setColour(Colour(0x18ffffff)); g.fillEllipse(c.x - dr * 0.4f, cy - dr * 0.3f, dr * 0.8f, dr * 0.6f); }
    if (rn.next() > 0.7f) {
        float a = rn.next() * 6.28f, d = rn.next() * dr * 0.7f;
        g.setColour(Colour(0x70d8d4cc)); g.fillEllipse(c.x + std::cos(a) * d, cy + std::sin(a) * d, 0.9f, 0.7f);
    }
}

/* the VFD: its glass (smoked, a band of the room in it) */
void vfdGlass(juce::Graphics &g, juce::Rectangle<float> r)
{
    juce::Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(r.toNearestInt());
    juce::Path band;
    float x0 = r.getX() + r.getWidth() * 0.58f;
    band.startNewSubPath(x0, r.getY());
    band.lineTo(x0 + r.getWidth() * 0.22f, r.getY());
    band.lineTo(x0 + r.getWidth() * 0.02f, r.getBottom());
    band.lineTo(x0 - r.getWidth() * 0.2f, r.getBottom());
    band.closeSubPath();
    juce::ColourGradient fade(Colour(0x12ffffff), x0, r.getY(), Colour(0x00ffffff), x0 - r.getWidth() * 0.1f, r.getBottom(), false);
    g.setGradientFill(fade); g.fillPath(band);
    juce::ColourGradient top(Colour(0x14ffffff), r.getX(), r.getY(), Colour(0x00ffffff), r.getX(), r.getY() + r.getHeight() * 0.35f, false);
    g.setGradientFill(top); g.fillRect(r.withHeight(r.getHeight() * 0.35f));
    Rng rn(0x0F0Du);
    for (int k = 0; k < 40; k++) {
        float x = r.getX() + rn.next() * r.getWidth(), y = r.getY() + rn.next() * r.getHeight();
        g.setColour(Colour(0xffffffff).withAlpha(0.03f + 0.06f * rn.next()));
        g.fillEllipse(x, y, 0.5f + rn.next(), 0.5f + rn.next() * 0.6f);
    }
}

/* a rack ear's slot: through the panel (the dark behind it), its edge catching the light */
void rackSlot(juce::Graphics &g, juce::Rectangle<float> r)
{
    float rad = r.getHeight() * 0.5f;
    g.setColour(Colour(0x40ffffff)); g.drawRoundedRectangle(r.translated(0.6f, 1.0f), rad, 1.0f);
    g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(r, rad);
    juce::ColourGradient in(Colour(0xff000000), r.getX(), r.getY(), Colour(0xff1a1b1d), r.getX(), r.getBottom(), false);
    g.setGradientFill(in); g.fillRoundedRectangle(r.reduced(1.5f), rad - 1.5f);
    g.setColour(Colour(0x90000000)); g.drawRoundedRectangle(r, rad, 1.2f);
}

/* a rack screw with its nylon washer, in a slot */
void rackScrew(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed)
{
    g.setColour(Colour(0x60000000)); g.fillEllipse(c.x - r * 1.35f - 1.0f, c.y - r * 1.35f + 2.0f, r * 2.7f + 2.0f, r * 2.7f + 2.0f);
    juce::ColourGradient w(Colour(0xffe9e6dc), c.x + r, c.y - r, Colour(0xff9c978a), c.x - r, c.y + r, false);
    g.setGradientFill(w); g.fillEllipse(c.x - r * 1.35f, c.y - r * 1.35f, r * 2.7f, r * 2.7f);
    screw(g, c, r, seed, false);
}

/* ------------------------------------------------------------------- the fader palette (as on SCHULTZ, JD-NEIN) --- */
Image cap(juce::uint32 seed, float scale, float px0, float py0)
{
    juce::uint64 key = (9ull << 60) ^ ((juce::uint64)(int)(scale * 4) << 48) ^ seed;
    auto &cc = cache();
    if (auto it = cc.find(key); it != cc.end()) return it->second;
    Rng rn(seed);
    const int IW = (int)std::ceil(CAP_W * scale), IH = (int)std::ceil(CAP_H * scale);
    Image img(Image::ARGB, IW, IH, true);
    /* the shadow on the panel: soft, away from the lamp */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));
        for (int i = 0; i < 10; i++) {
            float t = (float)i / 9.0f;
            g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.085f * (1.0f - t)));
            g.fillRoundedRectangle(juce::Rectangle<float>(CAP_CX - 19.0f - 2.5f, CAP_CY - 10.0f + 4.5f, 38.0f, 25.0f).expanded(t * 5.0f), 3.0f + t * 4.0f);
        }
        g.setColour(Colour(0x90000000));
        g.fillRoundedRectangle(juce::Rectangle<float>(CAP_CX - 19.0f - 0.5f, CAP_CY - 10.5f + 2.0f, 38.0f, 25.0f), 3.0f);
    }
    /* the lamp seen from the cap's place, the eye (px0, py0: where it stands, in the panel's units) */
    const Light LAMP = um_art::LAMP;
    V3 l = norm3({ LAMP.lx - px0, LAMP.ly - py0, LAMP.lz });
    V3 eye = norm3({ LAMP.vx - px0, LAMP.vy - py0, LAMP.vz });
    V3 hv = norm3({ l.x + eye.x, l.y + eye.y, l.z + eye.z });
    const float tilt = rn.bi() * 0.012f, ca = std::cos(tilt), sa = std::sin(tilt);
    const float tint = rn.bi() * 0.018f, wear = rn.next(), polish = 0.3f + 0.5f * rn.next();
    const float A = 19.0f, B = 10.5f, R = 3.0f, FRONT = 4.6f;    /* half width, half depth of the top, its corner; the front face */
    const juce::uint32 ns = seed * 7u + 3u;
    /* the rounded box's signed distance (negative inside) */
    auto sdBox = [](float x, float y, float a, float b, float r) {
        float qx = std::abs(x) - a + r, qy = std::abs(y) - b + r;
        float ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
        return std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - r;
    };
    auto height = [&](float x, float y) {
        float d = sdBox(x, y, A, B, R);
        float dy = y / B;
        float z = 4.0f + 0.85f * dy * dy;                                       /* the dish: lower in the middle */
        float ady = std::abs(dy);
        if (ady > 0.42f && ady < 0.93f) {                                       /* the grip: ridges across */
            float ph = (ady - 0.42f) / 0.51f * 3.0f;
            float r0 = std::sin(ph * PI);
            z += 0.16f * r0 * r0 * smooth(0.0f, 1.2f, -d);
        }
        if (-d < 1.6f) { float t = 1.6f - std::max(0.0f, -d); z -= t * t * 0.55f; }   /* the rounded edge */
        z += 0.015f * vnoise(x * 6.0f, y * 6.0f, ns);                          /* (moulded: never perfectly smooth) */
        return z;
    };
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
    const int SS = 2;                                                           /* (2 x 2 samples a pixel) */
    for (int yy = 0; yy < IH; yy++)
        for (int xx = 0; xx < IW; xx++) {
            float cr = 0, cg = 0, cb = 0, ca2 = 0;
            for (int sy = 0; sy < SS; sy++)
                for (int sx = 0; sx < SS; sx++) {
                    float ux = ((float)xx + ((float)sx + 0.5f) / SS) / scale - CAP_CX, uy = ((float)yy + ((float)sy + 0.5f) / SS) / scale - CAP_CY;
                    float x = ux * ca + uy * sa, y = -ux * sa + uy * ca;       /* (how it sits: a hair askew) */
                    float r, g2, b2;
                    float dTop = sdBox(x, y, A, B, R);
                    if (dTop <= 0) {
                        const float e = 0.08f;
                        float h0 = height(x, y);
                        V3 n = norm3({ -(height(x + e, y) - h0) / e, -(height(x, y + e) - h0) / e, 1.0f });
                        float alb = 0.15f + tint;
                        bool line = std::abs(y) < 0.8f && std::abs(x) < A - 2.2f;
                        float gl = polish * (1.0f - smooth(0.0f, 0.8f, std::abs(y) / B));   /* (thumbs polish the middle) */
                        if (line) {
                            /* the paint: thinner in the middle where thumbs pass, here and there a little gone */
                            float thin = wear * (1.0f - smooth(2.0f, 9.0f, std::abs(x))) * smooth(0.55f, 0.85f, vnoise(x * 0.7f, 0.5f, ns + 9));
                            alb = (0.82f - 0.1f * vnoise(x * 3.0f, y * 3.0f, ns + 2)) * (1.0f - 0.6f * thin) + (0.15f + tint) * 0.6f * thin;
                        }
                        float diff = std::max(0.0f, dot3(n, l));
                        float nh = std::max(0.0f, dot3(n, hv));
                        float fres = std::pow(1.0f - std::max(0.0f, dot3(n, eye)), 4.0f);
                        float bevel = 1.0f - smooth(0.0f, 1.6f, -dTop);                 /* (the rounded edge: catches the lamp) */
                        float spec = (0.22f + 0.4f * gl) * std::pow(nh, 22.0f + 70.0f * gl) + 0.06f * std::pow(nh, 5.0f) + 0.12f * fres
                                   + 0.55f * bevel * std::pow(nh, 14.0f);
                        if (line) spec *= 0.5f;
                        float lv = alb * (0.38f + 0.85f * diff);
                        r = lv + spec; g2 = lv + spec * 0.97f; b2 = lv * 1.04f + spec * 0.9f;
                    } else if (std::abs(x) < A && y > 0 && y < B + FRONT && sdBox(x, y - FRONT * 0.5f, A, B + FRONT * 0.5f, 2.0f) <= 0) {
                        /* the front face: facing the eye and down - in its own shadow, a sheen along it */
                        V3 n = norm3({ 0.0f, 0.85f, 0.5f });
                        float t = (y - B) / FRONT;
                        float diff = std::max(0.0f, dot3(n, l));
                        float side = std::abs(x) > A - 2.0f ? (std::abs(x) - (A - 2.0f)) / 2.0f : 0.0f;
                        float lv = (0.12f + tint) * (0.32f + 0.6f * diff) * (1.0f - 0.35f * t) * (1.0f - 0.4f * side);
                        float spec = 0.05f * (1.0f - t) + 0.08f * std::pow(std::max(0.0f, dot3(n, hv)), 8.0f);
                        r = lv + spec; g2 = lv + spec; b2 = lv * 1.04f + spec * 0.92f;
                    } else continue;
                    cr += r; cg += g2; cb += b2; ca2 += 1.0f;
                }
            if (ca2 <= 0) continue;
            float a = ca2 / (float)(SS * SS);
            Colour c = Colour::fromFloatRGBA(juce::jlimit(0.0f, 1.0f, cr / ca2), juce::jlimit(0.0f, 1.0f, cg / ca2), juce::jlimit(0.0f, 1.0f, cb / ca2), 1.0f);
            Colour under = bd.getPixelColour(xx, yy);
            bd.setPixelColour(xx, yy, under.interpolatedWith(c, a).withAlpha(juce::jmax(under.getFloatAlpha(), a)));
        }
    /* a speck of dust on some caps */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));
        if (rn.next() > 0.45f) {
            float x = CAP_CX + rn.bi() * 14.0f, y = CAP_CY + rn.bi() * 7.0f;
            g.setColour(Colour(0x70c8c8c4)); g.fillEllipse(x, y, 0.35f + rn.next() * 0.4f, 0.3f + rn.next() * 0.3f);
        }
    }
    cc[key] = img;
    return img;
}

void sliderSlot(juce::Graphics &g, juce::Rectangle<float> r)
{
    g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(r, r.getWidth() * 0.5f);
    g.setColour(Colour(0x60000000)); g.drawRoundedRectangle(r.expanded(0.8f), r.getWidth() * 0.5f, 1.2f);
    g.setColour(Colour(0x1effffff)); g.drawLine(r.getRight() + 0.9f, r.getY() + 3, r.getRight() + 0.9f, r.getBottom() - 3, 0.6f);
}

void stripe(juce::Graphics &g, juce::Rectangle<float> r, Colour c, juce::uint32 seed)
{
    Rng rn(seed);
    g.setColour(c.withAlpha(0.92f)); g.fillRect(r);
    juce::ColourGradient sh(Colour(0x18ffffff), r.getX(), r.getY(), Colour(0x14000000), r.getX(), r.getBottom(), false);
    g.setGradientFill(sh); g.fillRect(r);
    /* the print worn: little gaps and scuffs where the coat shows through */
    for (int k = 0; k < (int)(r.getWidth() / 9.0f); k++) {
        float x = r.getX() + rn.next() * r.getWidth(), y = r.getY() + rn.next() * r.getHeight();
        g.setColour(Colour(0xff2b2c2f).withAlpha(0.25f + 0.4f * rn.next()));
        g.fillEllipse(x, y, 0.5f + rn.next() * 1.6f, 0.4f + rn.next() * 0.8f);
    }
}

/* ------------------------------------------------------------------ the wavetable knob's red dial --- */
Image innerKnob(float d, juce::uint32 seed, float scale)
{
    juce::uint64 key = (7ull << 60) ^ ((juce::uint64)(int)(scale * 4) << 52) ^ ((juce::uint64)(int)(d * 10) << 32) ^ seed;
    auto it = cache().find(key);
    if (it != cache().end()) return it->second;
    Rng rn(seed);
    float size = d + 20.0f;
    Image img(Image::ARGB, (int)(size * scale), (int)(size * scale), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(scale));
    float c = size * 0.5f, R = d * 0.5f;
    /* its shadow on the black ring under it */
    for (int i = 0; i < 6; i++) {
        float t = (float)i / 5.0f;
        g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.16f * (1 - t)));
        float rr = R + 1.0f + t * 6.0f;
        g.fillEllipse(c - rr - 1.5f, c - rr + 2.5f, rr * 2, rr * 2);
    }
    /* the skirt: red, fluted; the top a little domed, the lamp in it (a bit worn shiny on one side) */
    float tone = 0.92f + 0.12f * rn.next();
    juce::ColourGradient side(Colour(0xffd8291c).withMultipliedBrightness(tone), c + R * 0.5f, c - R * 0.7f, Colour(0xff4a0805), c - R * 0.7f, c + R * 0.8f, true);
    g.setGradientFill(side); g.fillEllipse(c - R, c - R, R * 2, R * 2);
    for (int k = 0; k < 36; k++) {
        float a = (float)k / 36.0f * 2 * PI;
        float lit = 0.5f + 0.5f * std::cos(a - 0.7f);
        g.setColour(Colour(0xff2a0402).withAlpha(0.35f + 0.25f * (1.0f - lit)));
        g.drawLine(c + std::sin(a) * R * 0.84f, c - std::cos(a) * R * 0.84f, c + std::sin(a) * R * 0.99f, c - std::cos(a) * R * 0.99f, 1.1f);
    }
    float T = R * 0.78f;
    juce::ColourGradient top(Colour(0xffe8402f).withMultipliedBrightness(tone), c + T * 0.45f, c - T * 0.6f, Colour(0xff7a0f08), c - T * 0.6f, c + T * 0.8f, true);
    g.setGradientFill(top); g.fillEllipse(c - T, c - T, T * 2, T * 2);
    g.setColour(Colour(0x50000000)); g.drawEllipse(c - T, c - T, T * 2, T * 2, 0.8f);
    juce::ColourGradient sheen(Colour(0x55fff3e8), c + T * 0.3f, c - T * 0.5f, Colour(0x00fff3e8), c + T * 0.3f + T * 0.6f, c - T * 0.5f, true);
    g.setGradientFill(sheen); g.fillEllipse(c - T, c - T, T * 2, T * 2);
    for (int k = 0; k < 5; k++) {
        if (rn.next() < 0.35f) continue;
        juce::Path arc;
        float a0 = -0.1f + (float)k * 0.22f;
        arc.addCentredArc(c, c, T * 0.95f, T * 0.95f, 0, a0, a0 + 0.14f, true);
        g.setColour(Colour(0xfffff0e0).withAlpha(0.25f + 0.3f * rn.next()));
        g.strokePath(arc, juce::PathStrokeType(1.1f));
    }
    /* a speck of dust in the flutes */
    if (rn.next() > 0.4f) {
        float a = rn.next() * 6.28f;
        g.setColour(Colour(0x90d9d2c4)); g.fillEllipse(c + std::cos(a) * R * 0.9f, c + std::sin(a) * R * 0.9f, 1.1f, 0.8f);
    }
    cache()[key] = img;
    return img;
}

/* --------------------------------------------------------------------------------- the keys --- */

void key(juce::Graphics &g, juce::Rectangle<float> r, bool down, juce::uint32 seed)
{
    Rng rn(seed);

    const Colour graphite(0xff29272d);
    const Colour silver(0xffaeb4c0);
    const Colour cyan(0xff48dcff);
    const Colour purple(0xffb85cff);

    recess(g, r.expanded(4.0f), 5.0f, 4.0f);

    g.setColour(Colour(0xff08090c));
    g.fillRoundedRectangle(r.expanded(3.0f), 5.0f);

    juce::ColourGradient frame(
        silver, r.getX(), r.getY(),
        Colour(0xff34343c), r.getRight(), r.getBottom(), false);
    frame.addColour(0.48, Colour(0xff737984));
    g.setGradientFill(frame);
    g.fillRoundedRectangle(r.expanded(1.5f), 4.5f);

    auto b = down ? r.reduced(1.2f).translated(0.0f, 0.8f) : r;
    float tone = 0.94f + 0.10f * rn.next();

    juce::ColourGradient body(
        Colour(0xff41414a).withMultipliedBrightness(tone),
        b.getRight(), b.getY(),
        Colour(0xff101116), b.getX(), b.getBottom(), false);
    body.addColour(0.48, graphite);
    g.setGradientFill(body);
    g.fillRoundedRectangle(b, 4.0f);

    auto top = b.reduced(b.getWidth() * 0.1f, b.getHeight() * 0.12f);

    juce::ColourGradient dish(
        Colour(0xff353841).withMultipliedBrightness(tone),
        top.getX(), top.getY(),
        Colour(0xff171a22),
        top.getX(), top.getBottom(), false);
    dish.addColour(0.45, Colour(0xff292d36));
    g.setGradientFill(dish);
    g.fillRoundedRectangle(top, 3.0f);

    g.setColour(cyan.withAlpha(0.36f));
    g.drawLine(b.getX() + 4.0f, b.getY() + 1.0f,
               b.getCentreX(), b.getY() + 1.0f, 0.8f);

    g.setColour(purple.withAlpha(0.30f));
    g.drawLine(b.getCentreX(), b.getY() + 1.0f,
               b.getRight() - 4.0f, b.getY() + 1.0f, 0.8f);

    g.setColour(Colour(0x40ffffff));
    g.drawLine(b.getX() + 4.0f, b.getBottom() - 1.0f,
               b.getRight() - 4.0f, b.getBottom() - 1.0f, 0.7f);

    g.setColour(Colour(0x60000000));
    g.drawRoundedRectangle(b, 4.0f, 0.8f);

    g.setColour(Colour(0xfffff4e6).withAlpha(0.07f + 0.04f * rn.next()));
    g.fillRoundedRectangle(
        top.withHeight(top.getHeight() * 0.35f).translated(0.0f, 1.0f), 2.0f);

    if (rn.next() > 0.55f)
    {
        g.setColour(Colour(0x12ffffff));
        g.fillEllipse(top.reduced(top.getWidth() * 0.2f, top.getHeight() * 0.25f));
    }

    if (rn.next() > 0.65f)
    {
        g.setColour(Colour(0x80d8d4cc));
        g.fillEllipse(
            top.getX() + rn.next() * top.getWidth(),
            top.getY() + rn.next() * top.getHeight(),
            0.9f, 0.7f);
    }
}

}


/* ------------------------------------------------------------------------ knobs as solid bodies --- */
namespace {
constexpr float VIEWK = 0.30f;                 /* how far a height shows upwards on the screen (seen from the front) */
struct KGeo { float R, H, Hb, Rc, cham, edge, kd; int ridges; };
KGeo kgeo(float d, int type)
{
    KGeo g;
    g.R = d * 0.5f;
    g.H = type == 2 ? d * 0.30f : d * 0.40f;   /* (the cap's top) */
    g.Hb = type == 0 ? g.H * 0.82f : g.H;       /* (the black body's top) */
    g.Rc = type == 0 ? g.R * 0.70f : 0.0f;
    g.cham = g.R * 0.05f;
    g.edge = g.R * (type == 2 ? 0.16f : 0.07f);
    g.kd = g.R * (type == 2 ? 0.028f : 0.022f);
    g.ridges = juce::jmax(36, (int)(d * (type == 2 ? 0.55f : 0.9f)));
    return g;
}
/* the body's height at a point of its base plane (and which part it is: 0 skirt, 1 chamfer, 2 cap) */
inline float kheight(const KGeo &g, int type, float x, float y, int *part)
{
    float d = std::sqrt(x * x + y * y);
    float th = std::atan2(y, x);
    float rb = g.R - g.kd * (0.5f + 0.5f * std::cos((float)g.ridges * th));
    if (d >= rb) { *part = 0; return -1.0f; }
    if (type == 0 && d < g.Rc + g.cham) {
        if (d < g.Rc) { *part = 2; float t = d / g.Rc; return g.H - g.H * 0.025f * (1.0f - t * t); }   /* (a shallow dish) */
        *part = 1;
        float t = (d - g.Rc) / g.cham;
        return g.H - (g.H - g.Hb) * t;
    }
    *part = 0;
    float top = type == 2 ? g.Hb * (1.0f + 0.05f * (1.0f - (d / g.R) * (d / g.R))) : g.Hb;   /* (the dial a little domed) */
    float e0 = rb - g.edge;
    if (d <= e0) return top;
    float t = (d - e0) / g.edge;                /* the rounded edge, then straight down */
    return top * std::sqrt(juce::jmax(0.0f, 1.0f - t * t * t * t));
}
struct V3f { float x, y, z; };
inline V3f nrm(V3f a) { float l = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); return { a.x / l, a.y / l, a.z / l }; }
inline float dt3(V3f a, V3f b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
/* the room the metal reflects: a softbox (the lamp) top right, a window band to the left, the ceiling dim, the
   desk and the panel below dark blue-grey */
inline float envLight(V3f r, float *warm)
{
    const V3f lamp = nrm({ 0.55f, -0.62f, 0.72f }), win = nrm({ -0.75f, -0.35f, 0.45f });
    float a = juce::jmax(0.0f, dt3(r, lamp)), b = juce::jmax(0.0f, dt3(r, win));
    float sky = r.z > 0 ? 0.10f + 0.16f * r.z : 0.03f + 0.03f * (1.0f + r.z);
    *warm = std::pow(a, 40.0f);
    return sky + 3.2f * std::pow(a, 40.0f) + 0.6f * std::pow(b, 18.0f) + 0.25f * std::pow(a, 6.0f);
}
}

float knobLift(float d, int type, bool top) { auto g = kgeo(d, type); return (top ? g.H : g.Hb) * VIEWK; }

Image knob3d(float d, juce::uint32 seed, float scale, int type)
{
    juce::uint64 key = (9ull << 60) ^ ((juce::uint64)type << 56) ^ ((juce::uint64)(int)(scale * 4) << 48) ^ ((juce::uint64)(int)(d * 10) << 32) ^ seed;
    auto it = cache().find(key);
    if (it != cache().end()) return it->second;
    Rng rn(seed);
    const KGeo g = kgeo(d, type);
    const float S = d + ::um_art::KNOB3D_PAD;;
    const int N = (int)std::ceil(S * scale);
    Image img(Image::ARGB, N, N, true);
    /* no two alike: the metal's tone, its brushing, the plastic's age, where the dust lies */
    const float tone = 0.9f + 0.14f * rn.next(), plastic = 0.85f + 0.3f * rn.next(), aniso = 0.8f + 0.4f * rn.next();
    const juce::uint32 dseed = seed * 2654435761u + 17u;
    const V3f L = nrm({ 0.55f, -0.62f, 0.72f }), V = nrm({ 0.0f, VIEWK, 1.0f });
    const float Hmax = g.H * (type == 2 ? 1.06f : 1.0f);
    const int steps = 64;
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
    for (int iy = 0; iy < N; iy++)
        for (int ix = 0; ix < N; ix++) {
            float cr = 0, cg = 0, cb = 0, cov = 0, sh = 0;
            for (int sy = 0; sy < 2; sy++)
                for (int sx = 0; sx < 2; sx++) {
                    float u = ((float)ix + 0.25f + 0.5f * (float)sx) / scale - S * 0.5f;
                    float v = ((float)iy + 0.25f + 0.5f * (float)sy) / scale - S * 0.5f;
                    /* the view ray: down through the heights until it meets the body */
                    int part = 0;
                    float hitz = -1.0f;
                    float zprev = Hmax;
                    for (int k = 0; k <= steps; k++) {
                        float z = Hmax * (1.0f - (float)k / steps);
                        int pp;
                        float h = kheight(g, type, u, v + z * VIEWK, &pp);
                        if (h >= z) {
                            float lo = z, hi = zprev;   /* (refined between the last step and this one) */
                            for (int b = 0; b < 6; b++) {
                                float m = 0.5f * (lo + hi);
                                int p2;
                                if (kheight(g, type, u, v + m * VIEWK, &p2) >= m) lo = m; else hi = m;
                            }
                            hitz = lo;
                            kheight(g, type, u, v + lo * VIEWK, &part);
                            break;
                        }
                        zprev = z;
                    }
                    if (hitz < 0) {
                        /* the panel round it: the knob's soft shadow (thrown down left) and the tight one at its foot */
                        float dx = u + g.R * 0.07f, dy = v - g.R * 0.10f;
                        float ds = std::sqrt(dx * dx + dy * dy) / g.R;
                        float soft = 0.42f * (1.0f - smooth(0.8f, 1.0f + 22.0f / g.R, ds));
                        float dc = std::sqrt(u * u + v * v) / g.R;
                        float contact = 0.55f * (1.0f - smooth(0.97f, 1.12f, dc));
                        sh += juce::jmax(soft, contact);
                        continue;
                    }
                    float x = u, y = v + hitz * VIEWK;
                    /* the normal, from the heights round the point (the walls come out level: they face sideways) */
                    const float e = 0.12f;
                    int q;
                    float hx1 = kheight(g, type, x + e, y, &q), hx0 = kheight(g, type, x - e, y, &q);
                    float hy1 = kheight(g, type, x, y + e, &q), hy0 = kheight(g, type, x, y - e, &q);
                    float dr = std::sqrt(x * x + y * y) + 1e-4f;
                    V3f n;
                    if (hx1 < 0 || hx0 < 0 || hy1 < 0 || hy0 < 0 || std::abs(hx1 - hx0) > g.H * 0.5f || std::abs(hy1 - hy0) > g.H * 0.5f) {
                        /* (on the wall: outwards, the knurl's ridges turning it) */
                        float th = std::atan2(y, x);
                        float rip = std::sin((float)g.ridges * th) * 0.55f;
                        V3f radial = { x / dr, y / dr, 0 }, tang = { -y / dr, x / dr, 0 };
                        n = nrm({ radial.x + tang.x * rip, radial.y + tang.y * rip, 0.08f });
                    } else n = nrm({ -(hx1 - hx0) / (2 * e), -(hy1 - hy0) / (2 * e), 1.0f });
                    V3f hv = nrm({ L.x + V.x, L.y + V.y, L.z + V.z });
                    float nl = juce::jmax(0.0f, dt3(n, L)), nh = juce::jmax(0.0f, dt3(n, hv)), nv = juce::jmax(0.0f, dt3(n, V));
                    float dn = dt3(V, n);
                    V3f r = { 2 * dn * n.x - V.x, 2 * dn * n.y - V.y, 2 * dn * n.z - V.z };
                    float warm;
                    float env = envLight(r, &warm);
                    float fres = 0.04f + 0.96f * std::pow(1.0f - nv, 5.0f);
                    /* the foot of the wall in the body's own shadow */
                    float ao = 0.45f + 0.55f * smooth(0.0f, g.Hb * 0.45f, hitz);
                    float R_ = 0, G_ = 0, B_ = 0;
                    if (type == 0 && part == 2) {
                        /* brushed aluminium, turned on a lathe: fine rings, and its shine smeared across them - the
                           room seen through a normal swept along the radius (the lamp becomes a bow tie of light) */
                        float ring = vnoise(dr * 6.0f, 0.5f, dseed) * 0.45f + vnoise(dr * 23.0f, 1.5f, dseed + 3) * 0.35f + vnoise(dr * 71.0f, 2.5f, dseed + 5) * 0.2f;
                        float alb = (0.46f + 0.22f * (ring - 0.5f)) * tone;
                        V3f b = { x / dr, y / dr, 0 };
                        float acc = 0, wsum = 0;
                        for (int k = -4; k <= 4; k++) {
                            float tl = (float)k * aniso * 0.32f, w = std::exp(-(float)(k * k) / 8.0f);
                            V3f n2 = nrm({ n.x + b.x * tl, n.y + b.y * tl, n.z });
                            float d2 = dt3(V, n2);
                            V3f r2 = { 2 * d2 * n2.x - V.x, 2 * d2 * n2.y - V.y, 2 * d2 * n2.z - V.z };
                            float wm;
                            acc += envLight(r2, &wm) * w; wsum += w;
                        }
                        float shine = acc / wsum;
                        float c = alb * (0.07f + 0.22f * nl) + alb * 0.95f * shine + 0.15f * fres * env;
                        R_ = c * 0.99f; G_ = c * 1.0f; B_ = c * 1.04f;
                        /* the dish's rim a little darker (dust and use) */
                        float rim = smooth(0.82f, 1.0f, dr / g.Rc);
                        R_ *= 1.0f - 0.18f * rim; G_ *= 1.0f - 0.18f * rim; B_ *= 1.0f - 0.18f * rim;
                    } else if (type == 0 && part == 1) {
                        /* the chamfer: polished, a mirror of the room */
                        float c = 0.06f * nl + 0.95f * env * 0.75f + 0.5f * std::pow(nh, 220.0f);
                        R_ = c; G_ = c; B_ = c * 1.02f;
                    } else if (type == 2) {
                        /* red plastic, glossy */
                        float base = (0.18f + 0.7f * nl) * plastic;
                        float sp = 0.7f * std::pow(nh, 90.0f) + 0.12f * fres * env + 0.05f * env;
                        R_ = 0.62f * base + sp; G_ = 0.045f * base + sp * 0.95f; B_ = 0.035f * base + sp * 0.9f;
                    } else {
                        /* black plastic, satin; the top a little rubbed shiny, the knurl dull */
                        bool wall = n.z < 0.6f;
                        float base = 0.016f * plastic * (0.3f + 0.7f * nl);
                        float sp = (wall ? 0.09f : 0.16f) * std::pow(nh, wall ? 18.0f : 44.0f) + (wall ? 0.018f : 0.03f) * env + 0.09f * fres * env;
                        R_ = base + sp; G_ = base + sp; B_ = base * 1.05f + sp * 1.02f;
                    }
                    R_ *= ao; G_ *= ao; B_ *= ao;
                    if (warm > 0) { R_ += warm * 0.04f; B_ -= warm * 0.02f; }   /* (a warm lamp) */
                    /* dust on the flat parts */
                    if (n.z > 0.9f) {
                        juce::uint32 hh = hash2((int)std::floor(x * 2.2f), (int)std::floor(y * 2.2f), dseed);
                        if (hf(hh) > 0.997f) { R_ += 0.14f; G_ += 0.13f; B_ += 0.12f; }
                    }
                    cr += std::pow(juce::jlimit(0.0f, 1.0f, R_), 1.0f / 2.2f);
                    cg += std::pow(juce::jlimit(0.0f, 1.0f, G_), 1.0f / 2.2f);
                    cb += std::pow(juce::jlimit(0.0f, 1.0f, B_), 1.0f / 2.2f);
                    cov += 1.0f;
                }
            float a = (cov + sh) / 4.0f;
            if (a <= 0.0f) continue;
            /* (premultiplied: the body's colour, the shadow black) */
            bd.setPixelColour(ix, iy, Colour::fromFloatRGBA(cov > 0 ? cr / (cov + sh) : 0, cov > 0 ? cg / (cov + sh) : 0, cov > 0 ? cb / (cov + sh) : 0, juce::jmin(1.0f, a)));
        }
    cache()[key] = img;
    return img;
}

} // namespace um_art
