/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KONSEQUENT 73) */
#include "Art.h"
#include "BinaryData.h"
#include <cmath>
#include <map>
#include <vector>

using juce::Colour;
using juce::Image;

namespace {
constexpr float PI = 3.14159265f;
constexpr float LIGHT = -2.36f;          /* the light's direction (radians, 0 = up, clockwise): the top left */

struct Rng {
    juce::uint32 s;
    explicit Rng(juce::uint32 seed) : s(seed | 1u) {}
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) / 16777216.0f; }   /* 0..1 */
    float bi() { return next() * 2.0f - 1.0f; }
};

inline juce::uint8 clamp8(float v) { return (juce::uint8)juce::jlimit(0, 255, (int)std::lround(v)); }

/* a brushed metal field: v(x, y) = base + streaks along the brushing + grain; dir 0 horizontal, 1 vertical */
void brushed(Image &img, std::function<float(float, float)> base, float streak, float grain, int dir, juce::uint32 seed)
{
    const int w = img.getWidth(), h = img.getHeight();
    Image::BitmapData bd(img, Image::BitmapData::writeOnly);
    Rng rng(seed);
    const int lines = dir == 0 ? h : w, len = dir == 0 ? w : h;
    std::vector<float> n((size_t)len + 64), sm((size_t)len);
    for (int L = 0; L < lines; L++) {
        float row = rng.bi() * 0.8f;
        for (auto &v : n) v = rng.bi();
        float acc = 0; const int box = 48;        /* (long streaks: the noise blurred along the brushing) */
        for (int i = 0; i < box; i++) acc += n[(size_t)i];
        for (int i = 0; i < len; i++) { sm[(size_t)i] = acc / (float)box; acc += n[(size_t)(i + box)] - n[(size_t)i]; }
        for (int i = 0; i < len; i++) {
            int x = dir == 0 ? i : L, y = dir == 0 ? L : i;
            float v = base((float)x / (float)w, (float)y / (float)h) + row * streak + sm[(size_t)i] * streak * 3.0f + rng.bi() * grain;
            bd.setPixelColour(x, y, Colour(clamp8(v), clamp8(v + 0.6f), clamp8(v + 1.6f)));
        }
    }
}
} // namespace

namespace ks_art {

Image panel(int w, int h)
{
    Image img(Image::RGB, (int)(w * SCALE), (int)(h * SCALE), false);
    brushed(img, [](float x, float y) {
        float v = 36.0f - 12.0f * y;                                        /* lit from above */
        float dx = (x - 0.38f) / 0.55f, dy = y / 0.42f;
        v += 7.0f * std::exp(-(dx * dx + dy * dy));                         /* the light's pool */
        float ex = std::min(x, 1.0f - x) * 14.0f, ey = std::min(y, 1.0f - y) * 9.0f;
        v *= 0.82f + 0.18f * std::min(1.0f, std::min(ex, ey));              /* darker to the edges */
        return v;
    }, 0.55f, 0.9f, 0, 0xA51Au);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    g.setColour(Colour(0x40ffffff)); g.drawHorizontalLine(0, 0, (float)w);          /* the face's front edge */
    g.setColour(Colour(0x18ffffff)); g.drawHorizontalLine(1, 0, (float)w);
    g.setColour(Colour(0x80000000)); g.drawHorizontalLine(h - 1, 0, (float)w);
    return img;
}

Image sidePlate(int w, int h, bool right)
{
    Image img(Image::RGB, (int)(w * SCALE), (int)(h * SCALE), false);
    brushed(img, [right](float x, float) {
        float t = right ? 1.0f - x : x;                                     /* 0 at the outside */
        return 14.0f + 26.0f * std::pow(std::sin(t * PI * 0.92f), 1.6f) - (t > 0.93f ? 10.0f : 0.0f);
    }, 0.7f, 1.0f, 1, right ? 0xBEEFu : 0xF00Du);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    float in = right ? 0.5f : (float)w - 0.5f, out = right ? (float)w - 0.5f : 0.5f;
    g.setColour(Colour(0x55ffffff)); g.drawVerticalLine((int)(right ? 1 : w - 2), 0, (float)h);   /* the chamfer */
    g.setColour(Colour(0xcc000000)); g.drawLine(in, 0, in, (float)h, 1.0f);
    g.setColour(Colour(0x30ffffff)); g.drawLine(out, 0, out, (float)h, 1.0f);
    g.setColour(Colour(0x50ffffff)); g.drawHorizontalLine(0, 0, (float)w);
    return img;
}


Image woodCheek(int w, int h, bool right)
{
    Image img(Image::RGB, (int)(w * SCALE), (int)(h * SCALE), false);
    const int W = img.getWidth(), H = img.getHeight();
    Image::BitmapData bd(img, Image::BitmapData::writeOnly);
    Rng rng(right ? 0x5EEDu : 0xC0DEu);
    /* the grain: lines running down, each wandering a little, wider and narrower bands of early and late wood */
    std::vector<float> phase((size_t)W), freq((size_t)W);
    for (int x = 0; x < W; x++) { phase[(size_t)x] = rng.next() * 6.28f; freq[(size_t)x] = 0.002f + rng.next() * 0.004f; }
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            float fx = (float)x / (float)W;
            float wander = 9.0f * std::sin((float)y * 0.0035f + fx * 3.0f) + 4.0f * std::sin((float)y * 0.011f + 1.7f);
            float u = ((float)x + wander) * 0.55f;
            float ring = 0.5f + 0.5f * std::sin(u + 2.3f * std::sin(u * 0.21f));
            ring = std::pow(ring, 3.0f);
            float fine = rng.bi() * 0.06f + 0.05f * std::sin((float)y * freq[(size_t)x] * 40.0f + phase[(size_t)x]);
            /* the round edge: lit on the outside face, darker into the inner edge */
            float t = right ? 1.0f - fx : fx;                       /* 0 at the outside */
            float shade = 0.62f + 0.38f * std::sin(std::min(1.0f, t * 1.1f) * PI * 0.9f);
            if (t > 0.9f) shade *= 0.55f;                             /* (the edge against the panel, in shadow) */
            float ly = 1.0f - 0.25f * (float)y / (float)H;            /* (lit from above) */
            float r = (92.0f - 40.0f * ring + 30.0f * fine) * shade * ly;
            float g = (56.0f - 27.0f * ring + 18.0f * fine) * shade * ly;
            float b = (34.0f - 18.0f * ring + 10.0f * fine) * shade * ly;
            bd.setPixelColour(x, y, Colour(clamp8(r), clamp8(g), clamp8(b)));
        }
    }
    return img;
}

/* the drawn images kept: plain pointers, freed by releaseCaches when the last editor closes (never function statics,
 * which would be freed while the host unloads the DLL; see ks_ui::UiResources) */
static std::map<long, Image> *knobCache = nullptr;
static Image *faderImg = nullptr;
void releaseCaches()
{
    delete knobCache; knobCache = nullptr;
    delete faderImg; faderImg = nullptr;
}

Image knob(float d, juce::uint32 variant)
{
    if (knobCache == nullptr) knobCache = new std::map<long, Image>();
    auto &cache = *knobCache;
    int key = (int)std::lround(d * 10.0f);
    long ck = (long)key * 100000L + (long)(variant % 99991u);
    if (auto it = cache.find(ck); it != cache.end()) return it->second;
    /* each knob its own: the cap's brightness and warmth a hair different, its grain and its wedges, a worn ridge or
       two on the skirt, scuffs, now and then a fingerprint, a few specks of dust */
    Rng rv(variant * 2654435761u + 0x51EDu);
    const float bright = 1.0f + rv.bi() * 0.045f, warm = rv.bi() * 0.025f, wedge = rv.bi() * 0.10f;
    float size = d + 26.0f;
    Image img(Image::ARGB, (int)(size * SCALE), (int)(size * SCALE), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    float cx = size * 0.5f, cy = size * 0.5f - 2.0f, R = d * 0.5f;
    juce::Path disc; disc.addEllipse(cx - R, cy - R, d, d);
    /* the shadow on the panel */
    juce::DropShadow(Colour(0xb0000000), 9, { 0, 5 }).drawForPath(g, disc);
    juce::DropShadow(Colour(0x90000000), 3, { 0, 2 }).drawForPath(g, disc);
    /* the Moog cap: a pre-rendered glossy fluted phenolic body with a spun aluminium top (res/moogcap*.png), three
       castings for the small knobs, one for the big; each knob its own tint and a few specks of dust */
    static const struct { const char *data; int size; } caps[] = {
        { BinaryData::moogcap0_png, BinaryData::moogcap0_pngSize }, { BinaryData::moogcap1_png, BinaryData::moogcap1_pngSize },
        { BinaryData::moogcap2_png, BinaryData::moogcap2_pngSize }, { BinaryData::moogcap3_png, BinaryData::moogcap3_pngSize } };
    const auto &c = caps[d > 60.0f ? 3 : (int)(variant % 3u)];
    Image sprite = juce::ImageCache::getFromMemory(c.data, c.size);
    g.drawImage(sprite, juce::Rectangle<float>(cx - R * 1.14f, cy - R * 1.14f, d * 1.14f, d * 1.14f));
    for (int i = 0, n = (int)(rv.next() * 3.0f); i < n; i++) {
        float ang = rv.next() * 2.0f * PI, rr = R * (0.72f + 0.2f * rv.next());
        g.setColour(Colour(0x40d8d4cc));
        g.fillEllipse(cx + std::sin(ang) * rr, cy - std::cos(ang) * rr, 0.9f, 0.9f);
    }
    (void)warm; (void)wedge; (void)bright;
    cache[ck] = img;
    return img;
}


/* the life on a panel that gets played: dust (single specks, a few lint fibres, more of it toward the bottom and the
 * corners), grease smudges with the ridges of a fingerprint, fine scratches; transparent, laid over everything */
Image grime(int w, int h, float scale, juce::uint32 seed)
{
    Image img(Image::ARGB, (int)((float)w * scale), (int)((float)h * scale), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(scale));
    Rng r(seed);
    const float W = (float)w, H = (float)h;
    /* smudges: never round, a streak of overlapping traces, a wipe's faint arcs, now and then a print */
    for (int i = 0, n = 7 + (int)(r.next() * 5.0f); i < n; i++) {
        float x = r.next() * W, y = H * (0.12f + 0.84f * r.next()), len = 30.0f + r.next() * 80.0f, rot = r.bi() * 1.4f;
        juce::Graphics::ScopedSaveState ss(g);
        g.addTransform(juce::AffineTransform::rotation(rot, x, y));
        for (int b = 0, nb = 5 + (int)(r.next() * 6.0f); b < nb; b++) {
            float bx = x + (r.next() - 0.5f) * len, by = y + r.bi() * len * 0.12f;
            float rx = 6.0f + r.next() * len * 0.35f, ry = rx * (0.3f + 0.4f * r.next());
            juce::ColourGradient sm(Colour(0x0cffffff), bx, by, Colour(0x00ffffff), bx + rx, by, true);
            g.setGradientFill(sm); g.fillEllipse(bx - rx, by - ry, 2 * rx, 2 * ry);
        }
        if (r.next() < 0.5f) {                                     /* a cloth's wipe: faint parallel arcs */
            for (int a = 0; a < 7; a++) {
                juce::Path arc;
                float rr = len * (0.6f + 0.05f * (float)a);
                arc.addCentredArc(x, y + rr * 0.9f, rr, rr * 0.9f, 0.0f, -0.5f, 0.5f, true);
                g.setColour(Colour(0xffffffff).withAlpha(0.012f + 0.01f * r.next()));
                g.strokePath(arc, juce::PathStrokeType(0.5f + r.next()));
            }
        }
        if (r.next() < 0.55f) {                                    /* a print */
            float fw = 7.0f + r.next() * 5.0f, cx = x + r.bi() * len * 0.3f, cy = y + r.bi() * 4.0f;
            juce::ColourGradient pg(Colour(0x0affffff), cx, cy, Colour(0x00ffffff), cx + fw * 1.4f, cy, true);
            g.setGradientFill(pg); g.fillEllipse(cx - fw * 1.2f, cy - fw * 1.6f, fw * 2.4f, fw * 3.2f);
            g.setColour(Colour(0x09ffffff));
            for (float q = 1.0f; q < fw; q += 0.8f) {
                juce::Path ridge;
                ridge.addCentredArc(cx, cy, q, q * 1.35f, 0.0f, -2.6f + r.bi() * 0.2f, 2.6f + r.bi() * 0.2f, true);
                g.strokePath(ridge, juce::PathStrokeType(0.28f));
            }
        }
    }
    /* scratches */
    for (int i = 0, n = 26 + (int)(r.next() * 14.0f); i < n; i++) {
        float x = r.next() * W, y = r.next() * H, len = 6.0f + r.next() * r.next() * 70.0f, a = r.bi() * 0.6f + (r.next() < 0.5f ? 0.0f : 1.57f);
        float x2 = x + std::cos(a) * len, y2 = y + std::sin(a) * len;
        g.setColour(Colour(0xffffffff).withAlpha(0.035f + 0.07f * r.next()));
        g.drawLine(x, y, x2, y2, 0.35f);
        g.setColour(Colour(0xff000000).withAlpha(0.05f));
        g.drawLine(x, y + 0.5f, x2, y2 + 0.5f, 0.3f);
    }
    /* dust: specks, denser toward the bottom and the corners */
    int n = (int)(W * H / 700.0f);
    for (int i = 0; i < n; i++) {
        float x = r.next() * W, y = r.next() * H;
        float ex = std::min(x, W - x) / (W * 0.5f), ey = y / H;
        float keep = 0.35f + 0.45f * ey + 0.35f * (1.0f - ex);
        if (r.next() > keep) continue;
        float sz = 0.18f + r.next() * r.next() * 0.9f;
        g.setColour(Colour(0xffdcd9d0).withAlpha(0.10f + 0.32f * r.next()));
        g.fillEllipse(x - sz, y - sz, 2 * sz, 2 * sz);
    }
    for (int i = 0, m = (int)(W * H / 60000.0f); i < m; i++) {    /* lint */
        float x = r.next() * W, y = H * (0.3f + 0.7f * r.next()), len = 3.0f + r.next() * 9.0f, a = r.next() * 6.28f;
        juce::Path p;
        p.startNewSubPath(x, y);
        p.quadraticTo(x + std::cos(a) * len * 0.5f + r.bi() * 3.0f, y + std::sin(a) * len * 0.5f + r.bi() * 3.0f, x + std::cos(a) * len, y + std::sin(a) * len);
        g.setColour(Colour(0xffd8d4ca).withAlpha(0.12f + 0.12f * r.next()));
        g.strokePath(p, juce::PathStrokeType(0.3f));
    }
    return img;
}

Image faderCap()
{
    if (faderImg != nullptr) return *faderImg;
    faderImg = new Image([] {
        Image im(Image::ARGB, (int)(32 * SCALE), (int)(26 * SCALE), true);
        juce::Graphics g(im);
        g.addTransform(juce::AffineTransform::scale(SCALE));
        juce::Rectangle<float> c(4, 4, 24, 14);
        juce::Path p; p.addRoundedRectangle(c, 2.0f);
        juce::DropShadow(Colour(0xc0000000), 5, { 0, 4 }).drawForPath(g, p);
        juce::ColourGradient body(Colour(0xff3c3d41), 0, c.getY(), Colour(0xff111214), 0, c.getBottom(), false);
        body.addColour(0.45, Colour(0xff222326));
        g.setGradientFill(body); g.fillPath(p);
        g.setColour(Colour(0x70ffffff)); g.drawLine(c.getX() + 1.5f, c.getY() + 0.6f, c.getRight() - 1.5f, c.getY() + 0.6f, 0.8f);
        juce::ColourGradient gl(Colour(0x30ffffff), 0, c.getY(), Colour(0x00ffffff), 0, c.getCentreY(), false);
        g.setGradientFill(gl); g.fillRoundedRectangle(c.withHeight(7).reduced(1, 0.5f), 1.5f);
        g.setColour(Colour(0xff050505)); g.drawRoundedRectangle(c, 2.0f, 0.8f);
        g.setColour(Colour(0xff000000)); g.fillRect(c.getX() + 1.5f, c.getCentreY() - 0.2f, c.getWidth() - 3.0f, 2.2f);
        g.setColour(Colour(0xfff4f4f4)); g.fillRect(c.getX() + 1.5f, c.getCentreY() - 1.2f, c.getWidth() - 3.0f, 1.6f);
        return im;
    }());
    return *faderImg;
}

void screw(juce::Graphics &g, juce::Point<float> c, float r, float angle)
{
    juce::Rectangle<float> e(c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour(Colour(0xa0000000)); g.fillEllipse(e.expanded(1.2f).translated(0, 0.8f));
    juce::ColourGradient m(Colour(0xffb9bcbf), e.getX() + r * 0.5f, e.getY() + r * 0.4f, Colour(0xff2a2b2e), e.getRight(), e.getBottom(), true);
    g.setGradientFill(m); g.fillEllipse(e);
    g.setColour(Colour(0xff0b0b0c)); g.drawEllipse(e, 0.7f);
    for (float a : { angle, angle + PI * 0.5f }) {
        float dx = std::cos(a) * r * 0.62f, dy = std::sin(a) * r * 0.62f;
        g.setColour(Colour(0xff111112)); g.drawLine(c.x - dx, c.y - dy, c.x + dx, c.y + dy, r * 0.32f);
        g.setColour(Colour(0x40ffffff)); g.drawLine(c.x - dx, c.y - dy + 0.5f, c.x + dx, c.y + dy + 0.5f, 0.4f);
    }
}

void bezel(juce::Graphics &g, juce::Rectangle<float> r)
{
    auto o = r.expanded(3.0f);
    g.setColour(Colour(0x50ffffff)); g.fillRoundedRectangle(o.translated(0, 1.0f), 6.0f);   /* the lip catching the light */
    juce::ColourGradient rec(Colour(0xff000000), 0, o.getY(), Colour(0xff1a1b1e), 0, o.getBottom(), false);
    g.setGradientFill(rec); g.fillRoundedRectangle(o, 6.0f);
    juce::ColourGradient gl(Colour(0xff040506), r.getX(), r.getY(), Colour(0xff0d1013), r.getRight(), r.getBottom(), false);
    g.setGradientFill(gl); g.fillRoundedRectangle(r, 4.0f);
    g.setColour(Colour(0xff000000)); g.drawRoundedRectangle(r, 4.0f, 1.2f);
}

void glass(juce::Graphics &g, juce::Rectangle<float> r)
{
    juce::Graphics::ScopedSaveState ss(g);
    juce::Path clip; clip.addRoundedRectangle(r, 4.0f);
    g.reduceClipRegion(clip);
    juce::Path refl;
    refl.startNewSubPath(r.getX(), r.getY());
    refl.lineTo(r.getX() + r.getWidth() * 0.62f, r.getY());
    refl.lineTo(r.getX() + r.getWidth() * 0.38f, r.getBottom());
    refl.lineTo(r.getX(), r.getBottom());
    refl.closeSubPath();
    juce::ColourGradient rg(Colour(0x14ffffff), r.getX(), r.getY(), Colour(0x02ffffff), r.getX() + r.getWidth() * 0.5f, r.getBottom(), false);
    g.setGradientFill(rg); g.fillPath(refl);
    g.setColour(Colour(0x0affffff));
    for (float y = r.getY() + 1.0f; y < r.getBottom(); y += 2.0f) g.drawHorizontalLine((int)y, r.getX(), r.getRight());   /* (the pixel rows) */
    g.setColour(Colour(0x22ffffff)); g.drawHorizontalLine((int)r.getY() + 1, r.getX() + 4, r.getRight() - 4);
}

void glowText(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, Colour c, juce::Justification j, float glow)
{
    if (glow > 0.0f) {
        g.setColour(c.withAlpha(0.10f * glow));
        for (auto o : { juce::Point<float>(-1.2f, 0), { 1.2f, 0 }, { 0, -1.2f }, { 0, 1.2f }, { -0.8f, -0.8f }, { 0.8f, 0.8f } })
            g.drawText(t, r.translated(o.x, o.y), j, false);
    }
    g.setColour(c);
    g.drawText(t, r, j, false);
}

} // namespace ks_art
