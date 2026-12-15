/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KONSEQUENT 73) */
#include "Art.h"
#include "BinaryData.h"
#include <cmath>
#include <map>
#include <vector>
#include <thread>
#include <functional>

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
/* rows of an image, shared out over the cores (joined before it returns: nothing left running) */
void parallelRows(int H, const std::function<void(int, int)> &band)
{
    int n = juce::jlimit(1, 16, (int)std::thread::hardware_concurrency());
    std::vector<std::thread> pool;
    for (int t = 1; t < n; t++) pool.emplace_back(band, H * t / n, H * (t + 1) / n);
    band(0, H / n);
    for (auto &th : pool) th.join();
}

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
    /* the face: dark grey metal with a fine horizontal grinding, as on the hardware. One lamp hangs above the front,
       a little to the left; the grinding spreads its reflection into a soft vertical sheen (anisotropic, Ward), the
       rest of the face falls off gently away from it. Drawn once, on all cores. */
    const int W = (int)std::lround((float)w * SCALE), H = (int)std::lround((float)h * SCALE);
    Image img(Image::RGB, W, H, false);
    const juce::uint32 seed = 0x5B37u;
    const float lx = (float)w * 0.33f, ly = -120.0f, lz = 1100.0f, vx = (float)w * 0.5f, vy = (float)h * 0.55f, vz = 2600.0f;
    auto streak = [seed](float fx, float fy) {
        return 0.45f * vnoise(fx * 0.004f + 13.0f, fy * 2.2f, seed) + 0.3f * vnoise(fx * 0.014f, fy * 5.3f, seed + 1)
             + 0.25f * vnoise(fx * 0.06f, fy * 11.0f, seed + 2);
    };
    std::vector<juce::PixelARGB> px((size_t)W * (size_t)H);
    parallelRows(H, [&](int y0, int y1) {
        for (int y = y0; y < y1; y++)
            for (int x = 0; x < W; x++) {
                float fx = ((float)x + 0.5f) / SCALE, fy = ((float)y + 0.5f) / SCALE;
                float s0 = streak(fx, fy), e = 0.25f, sy = (streak(fx, fy + e) - s0) / e;
                float nx = 0, ny = -sy * 0.05f, nz = 1; float nl0 = std::sqrt(ny * ny + 1); ny /= nl0; nz /= nl0;
                float Lx = lx - fx, Ly = ly - fy, Lz = lz, dist = std::sqrt(Lx * Lx + Ly * Ly + Lz * Lz);
                Lx /= dist; Ly /= dist; Lz /= dist;
                float Ex = vx - fx, Ey = vy - fy, Ez = vz, el = std::sqrt(Ex * Ex + Ey * Ey + Ez * Ez);
                Ex /= el; Ey /= el; Ez /= el;
                float Hx = Lx + Ex, Hy = Ly + Ey, Hz = Lz + Ez, hl = std::sqrt(Hx * Hx + Hy * Hy + Hz * Hz);
                Hx /= hl; Hy /= hl; Hz /= hl;
                float nl = std::max(0.0f, nx * Lx + ny * Ly + nz * Lz), nv = std::max(0.05f, nx * Ex + ny * Ey + nz * Ez);
                float hn = std::max(0.05f, nx * Hx + ny * Hy + nz * Hz), ht = Hx, hb = (Hy * nz - Hz * ny);
                float aT = 0.03f + 0.02f * s0, aB = 0.30f + 0.1f * (s0 - 0.5f);
                float ward = std::exp(-((ht / aT) * (ht / aT) + (hb / aB) * (hb / aB)) / (hn * hn)) / (4.0f * PI * aT * aB * std::sqrt(std::max(1e-3f, nl * nv)));
                float att = (lz * lz) / (dist * dist) * 0.7f + 0.3f;
                float spec = 0.05f * ward * nl * att;
                spec *= juce::jlimit(0.2f, 1.6f, 0.45f + 1.8f * (s0 - 0.35f) + 0.5f * (vnoise(fx * 0.02f, fy * 0.9f, seed + 9) - 0.5f));
                spec = 0.55f * spec / (1.0f + 0.9f * spec);
                float slow = (vnoise(fx * 0.004f, fy * 0.004f, seed + 3) - 0.5f) * 0.05f;
                float ex = std::min(fx, (float)w - fx) / 40.0f, ey = std::min(fy, (float)h - fy) / 30.0f;
                float edge = 0.86f + 0.14f * std::min(1.0f, std::min(ex, ey));
                float k = (0.93f + 0.18f * (s0 - 0.5f) + slow) * (0.6f + 0.4f * nl * att) * edge;
                float s255 = spec * 255.0f;
                px[(size_t)y * (size_t)W + (size_t)x] = juce::PixelARGB(255, clamp8(43.0f * k + s255), clamp8(44.0f * k + s255), clamp8(47.0f * k + s255 * 1.02f));
            }
    });
    {
        Image::BitmapData bd(img, Image::BitmapData::writeOnly);
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                auto &q = px[(size_t)y * (size_t)W + (size_t)x];
                bd.setPixelColour(x, y, Colour(q.getRed(), q.getGreen(), q.getBlue()));
            }
    }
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

/* the Moog cap, in two parts: the body (glossy fluted phenolic over a flared skirt, a pre-rendered top view in
   res/moogcap*.png, three castings for the small knobs and one for the big) turns with the value; the spun aluminium
   top keeps its light where it is, as real spun metal does. Both are drawn once per size and kept. */
static Image capSprite(int i)
{
    static const char *const data[] = { BinaryData::moogcap0_png, BinaryData::moogcap1_png, BinaryData::moogcap2_png, BinaryData::moogcap3_png };
    static const int sizes[] = { BinaryData::moogcap0_pngSize, BinaryData::moogcap1_pngSize, BinaryData::moogcap2_pngSize, BinaryData::moogcap3_pngSize };
    return juce::ImageFileFormat::loadFrom(data[i], (size_t)sizes[i]);
}

Image knob(float d, juce::uint32 variant)          /* the body: centred, d * KNOB_OUT across */
{
    if (knobCache == nullptr) knobCache = new std::map<long, Image>();
    auto &cache = *knobCache;
    const int cast = d > 60.0f ? 3 : (int)(variant % 3u);
    long ck = (long)std::lround(d * 10.0f) * 100L + cast;
    if (auto it = cache.find(ck); it != cache.end()) return it->second;
    float size = d * KNOB_OUT;
    int px = (int)std::ceil(size * SCALE);
    Image img(Image::ARGB, px, px, true);
    {
        juce::Graphics g(img);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(capSprite(cast), juce::Rectangle<float>(0, 0, (float)px, (float)px));
    }
    cache[ck] = img;
    return img;
}

Image knobTop(float d, juce::uint32 variant)       /* the aluminium top: centred, d * KNOB_TOP across */
{
    if (knobCache == nullptr) knobCache = new std::map<long, Image>();
    auto &cache = *knobCache;
    long ck = -((long)std::lround(d * 10.0f) * 1000L + (long)(variant % 7u) + 1);
    if (auto it = cache.find(ck); it != cache.end()) return it->second;
    Rng rv(variant * 2654435761u + 0x7A11u);
    const float tint = rv.bi() * 0.03f, turn = rv.bi() * 0.12f;
    const int px = (int)std::ceil(d * KNOB_TOP * SCALE);
    const float c = (float)px * 0.5f, R = c - 0.5f;
    Image img(Image::ARGB, px, px, true);
    std::vector<float> ring((size_t)px + 2);
    for (auto &v : ring) v = rv.bi();
    for (size_t i = 1; i + 1 < ring.size(); i++) ring[i] = (ring[i - 1] + ring[i] * 2 + ring[i + 1]) * 0.25f;
    {
        Image::BitmapData bd(img, Image::BitmapData::writeOnly);
        for (int y = 0; y < px; y++)
            for (int x = 0; x < px; x++) {
                float dx = (float)x + 0.5f - c, dy = (float)y + 0.5f - c, r = std::sqrt(dx * dx + dy * dy);
                if (r > R + 0.5f) continue;
                float a = juce::jlimit(0.0f, 1.0f, R + 0.5f - r);
                float phi = std::atan2(dx, -dy) - LIGHT - turn;
                /* spun metal: the lamp comes back as two bright wedges, the concentric grain all round */
                float w = std::pow(std::abs(std::cos(phi)), 5.0f), w2 = std::pow(std::abs(std::sin(phi)), 14.0f);
                float v = 168.0f + 72.0f * w + 18.0f * w2 + 5.0f * ring[(size_t)std::min((int)r, px)] - 16.0f * (r / R) * (r / R);
                /* the turned edge: a narrow bevel, bright toward the lamp, dark away from it */
                float bev = juce::jlimit(0.0f, 1.0f, (r - (R - 2.2f * SCALE)) / (2.2f * SCALE));
                float side = std::cos(std::atan2(dx, -dy) - LIGHT);
                v = v * (1.0f - bev) + (120.0f + 110.0f * std::max(0.0f, side)) * bev;
                bd.setPixelColour(x, y, Colour(clamp8(v * (1.0f + tint)), clamp8(v), clamp8(v * (1.0f - tint) + 3.0f)).withAlpha(a));
            }
    }
    juce::Graphics g(img);
    for (int i = 0, n = (int)(rv.next() * 3.0f); i < n; i++) {    /* a speck or two of dust */
        float ang = rv.next() * 2.0f * PI, rr = R * 0.9f * rv.next();
        g.setColour(Colour(0x30383430));
        g.fillEllipse(c + std::sin(ang) * rr, c - std::cos(ang) * rr, 1.2f, 1.2f);
    }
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
    /* scratches */
    for (int i = 0, n = 10 + (int)(r.next() * 6.0f); i < n; i++) {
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
    /* the room in the glass: the ceiling lamp as a soft, blurred oval toward the top left (no hard edges), a broad
       faint brightening across the upper part, the bezel's shadow along the bottom; the pixel rows faintly */
    juce::Graphics::ScopedSaveState ss(g);
    juce::Path clip; clip.addRoundedRectangle(r, 4.0f);
    g.reduceClipRegion(clip);
    juce::ColourGradient top(Colour(0x12ffffff), r.getX(), r.getY(), Colour(0x00ffffff), r.getX(), r.getY() + r.getHeight() * 0.6f, false);
    g.setGradientFill(top); g.fillRect(r);
    float lw = juce::jmax(60.0f, r.getWidth() * 0.34f), lh = juce::jmax(18.0f, r.getHeight() * 0.55f);
    float lx = r.getX() + r.getWidth() * 0.3f, ly = r.getY() + r.getHeight() * 0.12f;
    {   /* (a round soft spot, squashed into an oval: its rim fades to nothing everywhere) */
        juce::Graphics::ScopedSaveState s2(g);
        g.addTransform(juce::AffineTransform::scale(1.0f, lh / lw, lx, ly));
        juce::ColourGradient lamp(Colour(0x3cffffff), lx, ly, Colour(0x00ffffff), lx + lw * 0.5f, ly, true);
        lamp.addColour(0.35, Colour(0x22ffffff));
        lamp.addColour(0.7, Colour(0x0affffff));
        g.setGradientFill(lamp);
        g.fillEllipse(lx - lw * 0.5f, ly - lw * 0.5f, lw, lw);
    }
    juce::ColourGradient sh(Colour(0x00000000), r.getX(), r.getBottom() - 10.0f, Colour(0x40000000), r.getX(), r.getBottom(), false);
    g.setGradientFill(sh); g.fillRect(r.withTop(r.getBottom() - 10.0f));
    g.setColour(Colour(0x07ffffff));
    for (float y = r.getY() + 1.0f; y < r.getBottom(); y += 2.0f) g.drawHorizontalLine((int)y, r.getX(), r.getRight());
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
