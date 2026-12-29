#pragma once
// 896 to 908 (29 December 2026, 23:26 and 23:28): thirteen new lights, closer to the ones he kept (Flying lights, Sparks, Shooting stars, Stardust without its backlight, Fireflies, Pixels, Cells): fine and small, no bursts, no neon, nothing large
// behind them. One is his: "the bottom of all the stuff glows underneath it, each of the band areas ... a subtle glowing under it". On top of each film the seven he kept, small and moving.
#include "Mock69.h"
namespace mock70
{
using namespace mock69;
enum New { underglow = 20, glowLights, softBranches, dividing, embers, dissolve, orbit, smallStars, constellation, glimmer, swarm, pixelTrail, streaks, endOfNew };
inline const char* const newNames[] { "Underglow", "Flying lights with underglow", "Branches of light", "Dividing lights", "Embers", "Letters to dust", "Orbit", "Small stars", "Constellation", "Glimmer", "Swarm", "Pixel trail", "Streaks" };
inline void plan70 (Scene69& s, int kind)
{
    if (kind < underglow) { plan (s, kind); return; } std::map<int, int> order; for (const auto& q : s.goals) if (! order.count (q.band)) { const int m = (int) order.size(); order[q.band] = m; } const int bands = (int) order.size(); std::map<int, int> slot; int n = 0;
    for (auto& q : s.goals)
    {
        const int b = bands - 1 - order[q.band], i = slot[q.band]++;   // (the band next to the icon first)
        q.when = kind == underglow ? .16 + .07 * b : kind == embers ? .20 + .08 * b : kind == glimmer ? .14 + .16 * b + .10 * i : kind == softBranches ? 1.02 + .05 * n : kind == dividing ? .98 + .04 * n : kind == dissolve ? .84 : kind == orbit ? .60 + .07 * n : kind == smallStars ? .52 + .09 * n : kind == constellation ? .92 + .06 * n : kind == swarm ? .92 + .06 * n : kind == streaks ? .50 + .10 * n : .62 + .08 * n; ++n;
    }
    for (auto& b : s.bands) { b.when = 1.0e6; for (const auto& q : s.goals) if (q.band == b.band) b.when = juce::jmin (b.when, q.when); }
}
inline float inOut (double a, double in, double stay, double out) { return at61 (a, 0, in) * (1 - at61 (a, in + stay, in + stay + out)); }
// Light from under a band's area: it stands on a thin line of light, as a filter's curve does in its picture.
inline void floorGlow (G& g, R c, C k, float al, float K)
{
    if (al < .01f) return; const float y = c.getBottom(), w = c.getWidth(), h = c.getHeight(); G::ScopedSaveState o (g); g.reduceClipRegion (c.expanded (0, 9 * K).toNearestInt());
    // (worked out point by point, once for a size: no stripes)
    static std::map<std::pair<int, int>, juce::Image> made; const int iw = juce::roundToInt (w * 2), ih = juce::roundToInt (h * 2); auto& im = made[{ iw, ih }]; if (! im.isValid()) { im = juce::Image (juce::Image::ARGB, iw, ih, true, juce::SoftwareImageType()); const juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly); juce::Random rr (3);
        for (int x = 0; x < iw; ++x) { const float u = ((float) x + .5f) / (float) iw, side = std::pow (std::sin (pi * u), 1.15f), tall = (.46f + .34f * side) * (float) ih; for (int py = 0; py < ih; ++py) { const float up = juce::jmax (0.0f, 1 - ((float) (ih - py) - .5f) / tall), v = side * std::pow (up, 1.7f); d.setPixelColour (x, py, juce::Colours::white.withAlpha ((juce::uint8) juce::jlimit (0.0f, 255.0f, v * 255.0f + rr.nextFloat() - .5f))); } } }
    g.setColour (k.withAlpha (juce::jmin (1.0f, .46f * al))); g.drawImage (im, c, juce::RectanglePlacement::stretchToFit, true);
    juce::ColourGradient line (k.withAlpha (0.0f), c.getX(), 0, k.withAlpha (0.0f), c.getRight(), 0, false); line.addColour (.5, whiter (k, .45f).withAlpha (juce::jmin (1.0f, .95f * al))); line.addColour (.2, k.withAlpha (juce::jmin (1.0f, .45f * al))); line.addColour (.8, k.withAlpha (juce::jmin (1.0f, .45f * al))); g.setGradientFill (line); g.fillRect (c.getX(), y - .8f * K, w, 1.6f * K);
    const int m = juce::jmax (2, juce::roundToInt (9 * K)); for (int i = 0; i < m; ++i) { const float f = 1 - ((float) i + .5f) / (float) m; juce::ColourGradient z (k.withAlpha (0.0f), c.getX() + w * .10f, 0, k.withAlpha (0.0f), c.getRight() - w * .10f, 0, false); z.addColour (.5, k.withAlpha (.24f * al * f * f)); g.setGradientFill (z); g.fillRect (c.getX(), y + (float) i, w, 1.0f); }
}
// Its letters, with a light that goes over them from left to right.
inline void lettersSwept (G& g, const Goal69& q, C k, float at, float wide, float al) { if (al < .02f || ! q.text.isValid()) return; const float x = q.r.getX() + q.r.getWidth() * at, w = q.r.getWidth() * wide; juce::ColourGradient z (k.withAlpha (0.0f), x - w, q.r.getY(), k.withAlpha (0.0f), x + w * .7f, q.r.getY() + 6, false); z.addColour (.6, juce::Colours::white.withAlpha (juce::jmin (1.0f, al))); g.setGradientFill (z); g.drawImage (q.text, (int) q.r.getX(), (int) q.r.getY(), (int) q.r.getWidth(), (int) q.r.getHeight(), 0, 0, q.text.getWidth(), q.text.getHeight(), true); }
inline void sprinkle70 (G& g, P z, C k, double a, int seed, int many, float speed, float fall, double life, float K) { if (a < 0) return; for (int i = 0; i < many; ++i) { const double e = a / (life * (.6 + .4 * rnd (seed, i, 1))); if (e > 1) continue; const float w = tau * ((float) i + rnd (seed, i, 2)) / (float) many, v = speed * (.45f + .55f * rnd (seed, i, 3)) * K, u = (float) a, drag = (1 - std::exp (-4 * u)) / 4; dot67 (g, z + P (std::cos (w) * v * drag * 1.4f, std::sin (w) * v * drag + fall * K * u * u), (1.7f - 1.1f * (float) e) * K, rnd (seed, i, 4) > .5f ? juce::Colours::white : whiter (k, .3f), (float) (1 - e)); } }
// The letters of a row as points of light (0..1 across and down the row).
inline const std::vector<P>& grains (const juce::Image& im, int many)
{
    static std::map<const void*, std::vector<P>> all; auto& v = all[im.getPixelData().get()]; if (! v.empty() || ! im.isValid()) return v; const juce::Image::BitmapData d (im, juce::Image::BitmapData::readOnly); std::vector<P> on_; for (int y = 0; y < d.height; ++y) for (int x = 0; x < d.width; ++x) if (d.getPixelColour (x, y).getFloatAlpha() > .5f) on_.push_back ({ ((float) x + .5f) / (float) d.width, ((float) y + .5f) / (float) d.height });
    for (int i = 0; i < many && ! on_.empty(); ++i) v.push_back (on_[(size_t) (rnd (i, 77) * (float) (on_.size() - 1))]); if (v.empty()) v.push_back ({ .5f, .5f }); std::sort (v.begin(), v.end(), [] (P a, P b) { return a.x < b.x; }); return v;
}
inline void lights70 (G& g, const Scene69& s, int kind, double t)
{
    if (kind < underglow) { lights69 (g, s, kind, t); return; } if (t < 0 || t > 6 || s.goals.empty()) return; const float K = s.k; const P me = s.me; const C white_ = juce::Colours::white, lamp = s.lamp; G::ScopedSaveState keep (g); g.reduceClipRegion (s.room.toNearestInt());
    const auto column = [&] (const Band69& b) { return R (b.r.getX() - 4 * K, b.r.getY() - 34 * K, b.r.getWidth() + 8 * K, 146 * K); }; const auto row = [&] (const Goal69& q) { return q.r.reduced (2 * K, 3 * K); };
    std::map<int, std::vector<const Goal69*>> per; for (const auto& q : s.goals) per[q.band].push_back (&q);
    // ---- under the bands
    for (const auto& b : s.bands) if (b.when < 1.0e5) { const double a = t - b.when; if (a < 0) continue; const C k = triad::ui::bandColour (b.band);
        if (kind == underglow) floorGlow (g, column (b), k, inOut (a, .45, 1.0, 1.3) * (1 + .10f * std::sin ((float) a * 5)), K); if (kind == glowLights) floorGlow (g, column (b), k, inOut (a, .22, .5, 1.3), K); if (kind == embers) floorGlow (g, column (b), k, .55f * inOut (a, .3, 1.1, 1.0), K);
        if (kind == embers) { const R c = column (b); for (int j = 0; j < 46; ++j) { const double born = b.when + 1.25 * rnd (b.band, j, 1), life = 1.0 + .7 * rnd (b.band, j, 2), e = (t - born) / life; if (e <= 0 || e >= 1) continue; const float x = c.getX() + c.getWidth() * (.05f + .90f * rnd (b.band, j, 3)) + 7 * K * std::sin ((float) t * (3 + 2 * rnd (b.band, j, 4)) + (float) j), y = c.getBottom() - (float) e * c.getHeight() * (.55f + .40f * rnd (b.band, j, 5)); const float al = (float) (juce::jmin (1.0, e * 7) * (1 - e)) * (.65f + .35f * std::sin ((float) t * 13 + (float) j * 2)); dot67 (g, { x, y }, (.9f + 1.0f * rnd (b.band, j, 6)) * K, j % 4 ? whiter (k, .35f) : white_, 1.25f * al); } } }
    // ---- one way that becomes many
    if (kind == softBranches || kind == dividing || kind == constellation)
    {
        float mx = 0; for (const auto& q : s.goals) mx += aim69 (q).x; mx /= (float) s.goals.size(); const float hy = s.goals.front().r.getY() - me.y; const P one ((1.15f * me.x + mx) / 2.15f, me.y + hy * .42f);
        if (kind == constellation)   // stars with a fine line from one to the next, and round the plug-in
        {
            for (const auto& [band, all] : per) { const C k = triad::ui::bandColour (band); std::vector<P> v { me.translated (0, 9 * K) }; const P e = row (*all[0]).getTopLeft(); for (int i = 1; i <= 4; ++i) { const float u = (float) i / 5; v.push_back (me + (e - me) * u + P ((rnd (band, i, 1) - .5f) * 120, (rnd (band, i, 2) - .5f) * 74) * K); } for (const auto* q : all) { const R r = row (*q); for (const P z : { r.getTopLeft(), r.getTopRight(), r.getBottomRight(), r.getBottomLeft() }) v.push_back (z); v.push_back (r.getTopLeft()); }
                const auto when = [&] (int i) { return i <= 4 ? .06 + .15 * i : all[0]->when + .11 * (i - 5); }; const float last_ = (float) when ((int) v.size() - 1); for (int i = 0; i + 1 < (int) v.size(); ++i) { const float u = at61 (t, when (i), when (i + 1)), gone = 1 - (i < 4 ? at61 (t, when (i + 1) + .45, when (i + 1) + 1.1) : at61 (t, last_ + .8, last_ + 1.7)); if (u <= 0 || gone < .01f || (i >= 5 && (i - 4) % 5 == 0)) continue; g.setColour (lamp.interpolatedWith (k, juce::jmin (1.0f, (float) i / 4)).withAlpha (.55f * gone)); g.drawLine ({ v[(size_t) i], v[(size_t) i] + (v[(size_t) i + 1] - v[(size_t) i]) * u }, .9f * K); }
                for (int i = 1; i < (int) v.size(); ++i) { const double a = t - when (i); const float gone = 1 - (i <= 4 ? at61 (a, .55, 1.2) : at61 (t, last_ + .9, last_ + 1.8)); if (a < 0 || gone < .01f) continue; twinkle (g, v[(size_t) i], (i <= 4 ? 4.6f : 3.6f) * K * (1 + .9f * (float) std::exp (-a * 6)), k, gone * (.75f + .25f * std::sin ((float) t * 7 + (float) i * 2))); } }
        }
        else
        {
            // Ways: from, over, to, start, end. The light goes along them; behind it they fade.
            struct Way { P a, b, c; double from, to; C k; }; std::vector<Way> ways { { me.translated (0, 6 * K), { me.x - 16 * K, me.y + hy * .27f }, one, .03, .34, lamp } }; const double mid1 = .64;
            for (const auto& [band, all] : per) { const C k = triad::ui::bandColour (band); const P head (all[0]->r.getX() + all[0]->r.getWidth() * .34f, all[0]->r.getY() - 58 * K), b1 (one.x + (head.x - one.x) * .55f, one.y + (head.y - one.y) * .48f); ways.push_back ({ one, b1, head, .34, mid1, k }); for (const auto* q : all) { const P e = kind == softBranches ? P (q->r.getX() + 4 * K, q->r.getCentreY()) : aim69 (*q); const P d_ = head - b1; const float far_ = d_.getDistanceFromOrigin(); ways.push_back ({ head, head + d_ * (juce::jmin (far_, .62f * head.getDistanceFrom (e)) / juce::jmax (1.0f, far_)), e, mid1, q->when, k }); } }
            int w = 0; for (const auto& y : ways) { ++w; const float u = unit ((t - y.from) / (y.to - y.from)), e = y.from < .1 ? u * u * (2 - u) : u; if (t < y.from) continue;
                if (kind == softBranches) { const float len = y.a.getDistanceFrom (y.c); const int m = juce::jmax (4, (int) (len / (6.5f * K))); for (int i = 0; i < m; ++i) { const float x = (float) i / (float) m; if (x > e) break; const double passed = y.from + (y.to - y.from) * x, age = t - passed; const float al = (float) std::exp (-age * 1.55); if (al < .03f) continue; const P z = bent (y.a, y.b, y.c, x) + P (std::sin (x * 19 + (float) w), std::cos (x * 17 + (float) w * 2)) * (1.3f * K); dot67 (g, z, (1.0f + .9f * al) * K, whiter (y.k, .55f * al), al); if (i % 9 == 4) { const float out_ = at61 (age, .05, .40); const P no = P (std::cos ((float) i * 2.4f), std::sin ((float) i * 2.4f)) * (17 * K * out_); for (int j = 1; j <= 3; ++j) dot67 (g, z + no * ((float) j / 3), .9f * K, whiter (y.k, .3f), .75f * al * out_); dot67 (g, z + no, 1.7f * K, y.k, al * out_); } } }
                if (u < 1) { if (kind == dividing) for (int i = 12; i >= 1; --i) { const float x = e - (float) i * .03f; if (x > 0) dot67 (g, bent (y.a, y.b, y.c, x), 4.6f * (1 - .065f * (float) i) * K, y.k, .34f * (1 - (float) i / 13)); } const P z = bent (y.a, y.b, y.c, e); soft69 (g, z, 14 * K, y.k, .50f); dot67 (g, z, (kind == dividing ? (w == 1 ? 6.0f : 4.8f) : 3.2f) * K, white_, 1); }
                if (kind == dividing && w <= 1 + (int) per.size()) { const double a = t - y.to; sprinkle70 (g, y.c, y.k, a, w, 12, 110, 60, .55, K); if (a > 0 && a < .4) { const float q = (float) (a / .4); g.setColour (whiter (y.k, .3f).withAlpha (.7f * (1 - q))); g.drawEllipse (R (2 * (6 + 20 * q) * K, 2 * (6 + 20 * q) * K).withCentre (y.c), 1.2f * K); } } }
        }
    }
    // ---- to each plug-in, and there
    int n = 0; for (const auto& q : s.goals)
    {
        ++n; const R r = row (q); const float c = 8 * K; const P to_ = aim69 (q); const C k = triad::ui::bandColour (q.band); const double u = (t - .10) / (q.when - .10), a = t - q.when; const float l = a < 0 ? 0 : (float) std::exp (-a * 1.35), in = at61 (a, 0, .25);
        const auto frame = [&] (float al) { if (al > .02f) ink::drawFrame (g, r, k.withAlpha (juce::jmin (1.0f, al)), c, 1.7f * K); };
        switch (kind)
        {
            case underglow: letters (g, q, whiter (k, .35f), .85f * inOut (a, .45, .8, 1.2)); break;
            case glowLights: if (u > 0 && u < 1.1) for (int i = 13; i >= 0; --i) { const float e = smooth ((float) (u - i * .022)), al = (i ? .32f * (1 - (float) i / 14) : 1.0f) * unit ((1.1 - u) * 7); const P z = way (s, me, to_, e); const C o = lamp.interpolatedWith (k, smooth ((e - .25f) * 1.6f)); if (i == 0) soft69 (g, z, 15 * K, o, .5f * al); dot67 (g, z, 5.0f * (1 - .06f * (float) i) * K, i ? o : white_, al); } frame (l); letters (g, q, whiter (k, .4f), l); break;
            case softBranches: { const float on_ = at61 (a, 0, .55); for (int i = 0; i < 64; ++i) { const float x = (float) i / 64, d_ = x < .5f ? x * 2 : (1 - x) * 2; if (d_ > on_) continue; const float tw = .7f + .3f * std::sin ((float) t * 6 + (float) i); dot67 (g, ring (r, c, x), 1.15f * K, i % 5 ? whiter (k, .25f) : white_, l * tw); } letters (g, q, whiter (k, .35f), l * in); break; }
            case dividing: frame (l); sprinkle70 (g, to_, k, a, n + 20, 14, 130, 80, .8, K); letters (g, q, whiter (k, .4f), l); break;
            case embers: letters (g, q, whiter (k, .35f), .9f * inOut (a - .15, .5, .7, 1.2)); break;
            case dissolve:   // the old name goes to dust, and the dust becomes the new one
            {
                const double load_ = q.when; const float cover = at61 (t, .02, .22) * (1 - at61 (t, load_ + .42, load_ + .70)); if (cover > .01f) { g.setColour (C (0xff030304).withAlpha (cover)); g.fillRect (q.r); } constexpr int many = 230; const auto& from = grains (q.before, many); const auto& to2 = grains (q.text.isValid() ? q.text : q.before, many);
                for (int i = 0; i < many; ++i) { const P p0 = from[(size_t) i % from.size()], p1 = to2[(size_t) i % to2.size()]; const P a0 (q.r.getX() + p0.x * q.r.getWidth(), q.r.getY() + p0.y * q.r.getHeight()), a1 (q.r.getX() + p1.x * q.r.getWidth(), q.r.getY() + p1.y * q.r.getHeight()); const double s0 = .06 + .22 * p0.x + .06 * rnd (n, i, 1), s1 = load_ + .12 + .28 * p1.x + .08 * rnd (n, i, 2); const float x = smooth ((float) unit ((t - s0) / (s1 - s0))), far_ = std::sin (pi * x); const P z = a0 + (a1 - a0) * x + P ((rnd (n, i, 3) - .5f) * 64 + 13 * std::sin ((float) t * 4 + (float) i), (rnd (n, i, 4) - .62f) * 74 + 9 * std::cos ((float) t * 4.6f + (float) i)) * (far_ * K); const float al = at61 (t, .02, .12) * (1 - at61 (t, s1 + .10, s1 + .45)) * (.55f + .45f * std::sin ((float) t * 11 + (float) i * 1.7f)); dot67 (g, z, (.65f + .55f * rnd (n, i, 5)) * K, i % 3 ? whiter (k, .45f) : white_, 1.2f * al); }
                letters (g, q, whiter (k, .45f), at61 (t, load_ + .42, load_ + .70) * (float) std::exp (-juce::jmax (0.0, t - load_ - .7) * 1.4)); break;
            }
            case orbit:   // three small lights go round it, closer each time, and sink into it
                for (int j = 0; j < 3; ++j) { const auto round = [&] (double q_) { const float x = (float) juce::jlimit (0.0, 1.0, q_ / 1.45), near_ = 1 - .94f * x * x, w = (float) q_ * 7.2f + tau * (float) j / 3 + pi; return std::pair<P, float> { r.getCentre() + P (std::cos (w) * (r.getWidth() * .5f + 9 * K) * near_, std::sin (w) * (r.getHeight() * .5f + 8 * K) * near_), std::sin (w) }; };
                    if (u > 0 && a < 0) { const P e0 = round (0).first; for (int i = 9; i >= 0; --i) { const float e = smooth ((float) (u - i * .024 - j * .05)); if (e <= 0) continue; dot67 (g, way (s, me, e0, e), (3.4f - .22f * (float) i) * K, i ? lamp.interpolatedWith (k, e) : white_, i ? .36f * (1 - (float) i / 10) : 1); } }
                    if (a >= 0 && a < 1.5) for (int i = 14; i >= 0; --i) { const double q_ = a - i * .018; if (q_ < 0) continue; const auto [z, deep] = round (q_); const float al = (i ? .40f * (1 - (float) i / 15) : 1.0f) * (deep < 0 ? .45f : 1) * (1 - at61 (a, 1.2, 1.5)); if (i == 0) soft69 (g, z, 11 * K, k, .5f * al); dot67 (g, z, (3.2f - .14f * (float) i) * K, i ? k : white_, al); } }
                letters (g, q, whiter (k, .4f), at61 (a, .1, 1.3) * (1 - at61 (a, 1.6, 2.6))); break;
            case smallStars:
                for (int j = 0; j < 5; ++j) { const double lands = q.when + .085 * j + .05 * rnd (n, j, 1), from = lands - .44; const P e0 (r.getX() + r.getWidth() * (.06f + .88f * rnd (n, j, 2)), r.getY() + r.getHeight() * (.25f + .5f * rnd (n, j, 3))); const auto at_ = [&] (float e) { return bent (me, { e0.x + (me.x - e0.x) * (.30f + .22f * rnd (n, j, 4)), me.y + (14 + 40 * rnd (n, j, 5)) * K }, e0, e * e * (1.7f - .7f * e)); };
                    if (const double x = (t - from) / .44; x > 0 && x < 1.25) { const float e1 = unit (x), e2 = unit (x - .26); for (int i = 0; i < 16; ++i) { const float w = (float) (i + 1) / 16; Path p; p.startNewSubPath (at_ (e2 + (e1 - e2) * (float) i / 16)); p.lineTo (at_ (e2 + (e1 - e2) * w)); g.setColour (k.interpolatedWith (white_, w * w).withAlpha (w * w * .9f)); g.strokePath (p, St ((.3f + 1.3f * w) * K, St::curved, St::butt)); } if (x < 1) dot67 (g, at_ (e1), 1.7f * K, white_, 1); }
                    if (const double b = t - lands; b > 0 && b < .8) twinkle (g, e0, (6.5f - 3 * (float) b) * K, k, (float) (1 - b / .8)); }
                frame (.85f * l * in); letters (g, q, whiter (k, .4f), l * in); break;
            case constellation: letters (g, q, whiter (k, .35f), l * at61 (a, .2, .7)); break;
            case glimmer:
                for (int j = 0; j < 2; ++j) { const double b = (a - .62 * j) / .60; if (b <= 0 || b >= 1.25) continue; const float x = -.15f + 1.3f * (float) b, al = j ? .55f : 1.0f; lettersSwept (g, q, k, x, .16f, 1.3f * al); const float mx = r.getX() + r.getWidth() * x; juce::ColourGradient z (k.withAlpha (0.0f), mx - 60 * K, 0, k.withAlpha (0.0f), mx + 34 * K, 0, false); z.addColour (.64, whiter (k, .6f).withAlpha (.9f * al)); G::ScopedSaveState o (g); g.reduceClipRegion (r.expanded (1).toNearestInt()); g.setGradientFill (z); g.drawRoundedRectangle (r, c, 1.4f * K); }
                if (const double b = a - .56; b > 0 && b < .6) twinkle (g, { r.getRight() - 5 * K, r.getY() + 1 * K }, 8 * K * std::sin (pi * (float) (b / .6)), k, 1); letters (g, q, k, .7f * at61 (a, .1, .7) * (1 - at61 (a, 1.3, 2.2))); break;
            case swarm:   // they fly as one, part over the bands, and run into the name from the left
                for (int j = 0; j < 40; ++j) { const double from = .02 + .16 * rnd (n, j, 1), lands = q.when + .34 * (double) j / 40, x = (t - from) / (lands - from); if (x <= 0 || t > lands + .45) continue; const float e = smooth ((float) x); const P e0 (r.getX() + r.getWidth() * (.05f + .62f * (float) j / 40), r.getCentreY() + (rnd (n, j, 2) - .5f) * 8 * K); const P over_ ((me.x + to_.x) * .5f + 70 * K * std::sin ((float) q.band * 2 + 1), me.y + (to_.y - me.y) * .40f); const float loose = 24 * K * std::sin (pi * juce::jmin (1.0f, e)) + 5 * K * (1 - e), w = (float) t * 5.2f + e * 5 + 6.28f * rnd (n, j, 3); const P z = bent (me, over_, e0, e) + P (std::cos (w), std::sin (w * 1.13f)) * (loose * (.25f + .75f * rnd (n, j, 4))); const float al = x < 1 ? .95f : 1 - unit ((t - lands) / .45); dot67 (g, z, (1.1f + .8f * rnd (n, j, 5)) * K, lamp.interpolatedWith (k, e).interpolatedWith (white_, j % 4 ? .25f : .8f), al); }
                letters (g, q, whiter (k, .4f), at61 (a, 0, .4) * (float) std::exp (-juce::jmax (0.0, a - .5) * 1.3)); frame (.7f * at61 (a, .2, .5) * (float) std::exp (-juce::jmax (0.0, a - .5) * 1.5)); break;
            case pixelTrail:
            {
                if (u > 0 && u < 1.0) { const P z = way (s, me, to_, smooth ((float) u)); soft69 (g, z, 14 * K, lamp.interpolatedWith (k, (float) u), .5f); g.setColour (white_); g.fillRect (R (7 * K, 7 * K).withCentre (z)); } const float cell_ = 6 * K;
                for (int i = 0; i < 44; ++i) { const double born = .12 + (q.when - .14) * i / 44, b = t - born, life = .34 + .42 * rnd (n, i, 1); if (b < 0 || b > life) continue; P z = way (s, me, to_, smooth ((float) ((born - .10) / (q.when - .10)))) + P ((rnd (n, i, 2) - .5f) * 17, (rnd (n, i, 3) - .5f) * 17 + 22 * (float) (b * b)) * K; z = { std::round (z.x / cell_) * cell_, std::round (z.y / cell_) * cell_ }; const float step_ = std::ceil ((float) (1 - b / life) * 4) / 4, size = (rnd (n, i, 4) > .6f ? 5.0f : 3.4f) * K; g.setColour (lamp.interpolatedWith (k, (float) i / 44).interpolatedWith (white_, rnd (n, i, 5) > .8f ? .6f : 0.0f).withAlpha (.85f * step_)); g.fillRect (R (size, size).withCentre (z)); }
                if (a >= 0 && a < 2.4) { const int m = 76; for (int i = 0; i < m; ++i) { const double off = .55 + 1.35 * rnd (n, i, 8), on_ = .30 * rnd (n, i, 9); if (a < on_ || a > off) continue; const P z = ring (r, 1.0f, (float) i / m); g.setColour ((i % 6 ? k : white_).withAlpha (.35f + .60f * rnd (n, i, 10))); g.fillRect (R (3.4f * K, 3.4f * K).withCentre (z)); } } letters (g, q, whiter (k, .4f), l * in); break;
            }
            case streaks:   // it lands at the left of the name and runs on under it
            {
                const P e0 (r.getX() + 8 * K, r.getBottom() - 1 * K); const float under = r.getWidth() - 16 * K; const double start = .10 + .05 * n, run_ = .42; const auto at_ = [&] (double q_) { if (q_ < q.when) { const float e = unit ((q_ - start) / (q.when - start)); return bent (me, { e0.x + (me.x - e0.x) * .10f, me.y + (e0.y - me.y) * .42f }, e0, e * e * (1.6f - .6f * e)); } const float e = unit ((q_ - q.when) / run_); return e0 + P (under * (1 - (1 - e) * (1 - e)), 0); };
                if (t > start && a < run_ + .30) { const float gone = 1 - at61 (a, run_, run_ + .28); P was = at_ (t); for (int i = 1; i <= 26; ++i) { const double q_ = t - i * .0085; if (q_ < start) break; const P z = at_ (q_); const float w = 1 - (float) i / 27; g.setColour (k.interpolatedWith (white_, w * w).withAlpha (w * w * gone)); g.drawLine ({ was, z }, (.4f + 2.0f * w) * K); was = z; } dot67 (g, at_ (t), 2.3f * K, white_, gone); soft69 (g, at_ (t), 10 * K, k, .45f * gone); }
                if (a > 0) { const float to2 = unit (a / run_), far_ = under * (1 - (1 - to2) * (1 - to2)); juce::ColourGradient z (k.withAlpha (.95f * l), e0.x, 0, k.withAlpha (.55f * l), e0.x + juce::jmax (1.0f, far_), 0, false); g.setGradientFill (z); g.fillRect (e0.x, e0.y - .7f * K, far_, 1.5f * K); if (a < .7) lettersSwept (g, q, k, (float) (a / .5), .20f, 1.2f); letters (g, q, whiter (k, .3f), .8f * at61 (a, .15, .5) * l * 1.3f); } break;
            }
            default: break;
        }
    }
}
// ---- The films: on top the seven he kept, under them a new one --------------------------------------------------------------------
inline const std::vector<int>& kept70() { static const std::vector<int> v { flying, sparks, stars, stardust, fireflies, pixels, cells }; return v; }
inline void miniature (G& g, R c, int kind, double t, C lamp)
{
    g.setColour (C (0xff0d0d11)); g.fillRoundedRectangle (c, 7); Scene69 s; s.k = .34f; s.lamp = lamp; s.me = { c.getRight() - 11, c.getY() + 10 }; s.room = c; const float w = (c.getWidth() - 20) / 2;
    for (int j = 0; j < 2; ++j) { const float x = c.getX() + 7 + (float) j * (w + 6); for (int m = 0; m <= j; ++m) { const R row (x, c.getBottom() - 30 + 13 * (float) m, w, 12); g.setColour (W (.05f)); g.fillRoundedRectangle (row.reduced (1), 3); g.setColour (triad::ui::bandColour (j).withAlpha (.9f)); g.fillEllipse (R (3.4f, 3.4f).withCentre ({ x + 6, row.getCentreY() })); g.setColour (W (.45f)); g.fillRoundedRectangle (x + 12, row.getCentreY() - 1, 17 + 6 * (float) ((j + m) % 2), 2, 1); s.goals.push_back ({ row, j, 0, {}, {} }); } s.bands.push_back ({ { x - 2, c.getBottom() - 32, w + 4, 30 }, j, 0 }); }
    dot67 (g, s.me, 2.0f, W (1), .85f); plan (s, kind); lights69 (g, s, kind, t);
}
inline void films (const juce::File& dir, Home67& home, const S& only)
{
    for (int f = 0; f < 14; ++f)
    {
        const bool again = f == 13; const int number = again ? 881 : 896 + f, kind = again ? (int) stardust : underglow + f; const S name = again ? S ("Stardust without the backlight") : S (newNames[f]); if (only.isNotEmpty() && ! only.contains (S (number))) continue;
        Stage69 s (home); s.kind = kind; s.show = lights70; s.times = plan70; const R was = s.view; s.view = was.withTop (-142); const auto lit = s.extra; Film m (dir, S (number) + " " + name, s.view, 900, { 700, 420 }); s.attach (m);
        m.over = [&] (G& g, d t)
        {
            s.draw (g, t); const R head (s.view.getX(), s.view.getY(), s.view.getWidth(), -s.view.getY() - 1); g.setColour (juce::Colours::black); g.fillRect (head); const float w = (head.getWidth() - 36 - 6 * 8) / 7; const int many = (int) kept70().size();
            for (int i = 0; i < many; ++i) { const R c (head.getX() + 18 + (float) i * (w + 8), head.getY() + 10, w, 76); { G::ScopedSaveState o (g); miniature (g, c, kept70()[(size_t) i], std::fmod (t + .43 * i, 3.0) - .1, s.lamp); } g.setFont (stitch::body (11.5f, true)); g.setColour (W (.62f)); g.drawText (S (873 + kept70()[(size_t) i]) + " " + kindNames[kept70()[(size_t) i]], c.withY (c.getBottom() + 3).withHeight (16), juce::Justification::centred, false); }
            g.setColour (W (.14f)); g.fillRect (head.getX(), head.getBottom() - 30, head.getWidth(), 1.0f); g.setFont (stitch::body (13.0f, true)); g.setColour (W (.55f)); g.drawText ("Kept", R (head.getX() + 18, head.getBottom() - 27, 60, 24), juce::Justification::centredLeft, false); g.setColour (s.lamp); g.drawText ((again ? S ("Kept, changed: ") : S ("New: ")) + S (number) + " " + name, R (head.getRight() - 460, head.getBottom() - 27, 442, 24), juce::Justification::centredRight, false);
        };
        m.hold (.35); m.to (s.me.translated (3, 5), .55); m.hold (.25); s.tap (m, [&] { s.go (m); }); m.hold (juce::jmax (2.4, mock69::last (s.scene) - mock69::first (s.scene) + 2.1)); s.tap (m, [&] { s.go (m); }); m.hold (juce::jmax (2.6, mock69::last (s.scene) - mock69::first (s.scene) + 2.3));
    }
}
inline void gifs (const juce::File& dir, const S& only) { filmDither = "none"; Home67 home; films (dir, home, only); }
}
