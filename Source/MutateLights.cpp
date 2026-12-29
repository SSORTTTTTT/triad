#include "MutateLights.h"
#include "MutateArt.h"

namespace triad::mutate
{
using namespace art;
namespace { const char* const names[] { "Flying lights", "Sparks", "Shooting stars", "Stardust", "Fireflies", "Pixels", "Cells", "Underglow", "Flying lights with underglow", "Embers", "Constellation", "Glimmer", "Streaks", "Underline", "Reading line", "Line around", "Line to the knob", "Opening line", "Light from the left", "Backlit bars", "Wave of light" }; }
juce::String lightName (int i) { return i >= 0 && i < numLights ? S (names[i]) : S ("Off"); }
int lightNamed (const juce::String& n) { if (n == "Off") return noLight; for (int i = 0; i < numLights; ++i) if (n == names[i]) return i; return stockLight; }
double first (const Scene& s) { double t = 1.0e6; for (const auto& q : s.goals) t = juce::jmin (t, q.when); return t; }
double last (const Scene& s) { double t = 0; for (const auto& q : s.goals) t = juce::jmax (t, q.when); return t; }
namespace
{
float rnd (int a, int b = 0, int c = 0) { auto h = (juce::uint32) a * 73856093u ^ (juce::uint32) (b + 7) * 19349663u ^ (juce::uint32) (c + 3) * 83492791u; h ^= h >> 13; h *= 1274126177u; h ^= h >> 16; return (float) (h & 0xffffff) / 16777216.0f; }
C whiter (C k, float much) { return k.interpolatedWith (juce::Colours::white, much); }
float unit (double x) { return (float) juce::jlimit (0.0, 1.0, x); }
P aim (const Goal& q) { return q.r.getCentre().translated (-q.r.getWidth() * .18f, 0); }
P way (const Scene& s, P a, P b, float u) { return bent (a, { (a.x + b.x) * .5f + 60 * s.k, a.y + (b.y - a.y) * .38f }, b, u); }
P ring (R r, float c, float u)
{
    u -= std::floor (u); const float w = r.getWidth() - 2 * c, h = r.getHeight() - 2 * c, q = pi * c * .5f, all = 2 * (w + h) + 4 * q; float d_ = u * all; const auto corner = [&] (P m, float from) { const float a = from + d_ / c; return m + P (std::cos (a) * c, std::sin (a) * c); };
    if (d_ < h * .5f) return { r.getX(), r.getCentreY() - d_ }; d_ -= h * .5f; if (d_ < q) return corner (r.getTopLeft() + P (c, c), pi); d_ -= q; if (d_ < w) return { r.getX() + c + d_, r.getY() }; d_ -= w; if (d_ < q) return corner (r.getTopRight() + P (-c, c), -pi * .5f); d_ -= q;
    if (d_ < h) return { r.getRight(), r.getY() + c + d_ }; d_ -= h; if (d_ < q) return corner (r.getBottomRight() + P (-c, -c), 0); d_ -= q; if (d_ < w) return { r.getRight() - c - d_, r.getBottom() }; d_ -= w; if (d_ < q) return corner (r.getBottomLeft() + P (c, -c), pi * .5f); d_ -= q; return { r.getX(), r.getBottom() - c - d_ };
}
Path ringPart (R r, float c, float from, float to) { Path p; const int n = juce::jmax (2, (int) (std::abs (to - from) * 90)); for (int i = 0; i <= n; ++i) { const P z = ring (r, c, from + (to - from) * (float) i / (float) n); if (i) p.lineTo (z); else p.startNewSubPath (z); } return p; }
void softLight (G& g, P z, float r, C k, float al) { if (al < .01f) return; g.setGradientFill (juce::ColourGradient (k.withAlpha (juce::jmin (1.0f, al)), z, k.withAlpha (0.0f), z.translated (r, 0), true)); g.fillEllipse (R (2 * r, 2 * r).withCentre (z)); }
void twinkle (G& g, P z, float r, C k, float al) { if (al < .02f || r < .2f) return; Path p; for (int i = 0; i < 8; ++i) { const float a = tau * (float) i / 8, q = i % 2 ? r * .20f : r; const P y = z + P (std::cos (a) * q, std::sin (a) * q); if (i) p.lineTo (y); else p.startNewSubPath (y); } p.closeSubPath(); softLight (g, z, r * 1.1f, k, .35f * al); g.setColour (whiter (k, .55f).withAlpha (juce::jmin (1.0f, al))); g.fillPath (p); }
void neon (G& g, const Path& p, C k, float al, float w) { if (al < .01f) return; g.setColour (k.withAlpha (juce::jmin (1.0f, .14f * al))); g.strokePath (p, St (w * 5, St::curved, St::rounded)); g.setColour (k.withAlpha (juce::jmin (1.0f, .30f * al))); g.strokePath (p, St (w * 2.6f, St::curved, St::rounded)); g.setColour (whiter (k, .35f).withAlpha (juce::jmin (1.0f, al))); g.strokePath (p, St (w, St::curved, St::rounded)); }
// The letters of a row in a colour. (Pixel by pixel into a picture: drawing a colour through a mask took thirty times as long.)
const juce::Image& inkedLetters (const Goal& q, const std::function<juce::PixelARGB (float)>& inkAt, float from, float to_)
{
    if (! q.made.isValid()) q.made = juce::Image (juce::Image::ARGB, q.text.getWidth(), q.text.getHeight(), true, juce::SoftwareImageType()); const int w = q.text.getWidth(), h = q.text.getHeight(), a = juce::jlimit (0, w, (int) std::floor (from * (float) w)), b = juce::jlimit (a, w, (int) std::ceil (to_ * (float) w)); if (b <= a) return q.made; const juce::Image::BitmapData in (q.text, juce::Image::BitmapData::readOnly), out (q.made, a, 0, b - a, h, juce::Image::BitmapData::writeOnly);
    std::vector<juce::PixelARGB> row ((size_t) (b - a)); for (int x = a; x < b; ++x) row[(size_t) (x - a)] = inkAt (((float) x + .5f) / (float) w); for (int y = 0; y < h; ++y) for (int x = a; x < b; ++x) { auto c = row[(size_t) (x - a)]; c.multiplyAlpha ((int) reinterpret_cast<const juce::PixelARGB*> (in.getPixelPointer (x, y))->getAlpha()); *reinterpret_cast<juce::PixelARGB*> (out.getPixelPointer (x - a, y)) = c; } return q.made;
}
void letters (G& g, const Goal& q, C k, float al)
{
    if (al < .02f || ! q.text.isValid()) return; const auto one = k.withAlpha (1.0f); if (! q.lit.isValid() || q.litWith != one) { const auto c = one.getPixelARGB(); q.lit = inkedLetters (q, [c] (float) { return c; }, 0, 1).createCopy(); q.litWith = one; }
    g.setOpacity (juce::jmin (1.0f, al)); g.drawImage (q.lit, (int) q.r.getX(), (int) q.r.getY(), (int) q.r.getWidth(), (int) q.r.getHeight(), 0, 0, q.lit.getWidth(), q.lit.getHeight()); g.setOpacity (1.0f);
}
void fillRow (G& g, R r, C k, float al, float k_) { if (al < .005f) return; g.setColour (k.withAlpha (juce::jmin (1.0f, al))); g.fillRoundedRectangle (r, 6 * k_); }
void planFlying (Scene& s, int kind)
{
    int n = 0;
    for (auto& q : s.goals)
    {
                switch (kind)
        {
            case stars: q.when = .50 + .11 * n; break;
 case stardust: q.when = .98 + .05 * n; break; case fireflies: q.when = 1.05 + .06 * n; break;
 case pixels: q.when = .72 + .08 * n; break; case cells: q.when = 1.0 + .04 * n; break;
            default: q.when = .62 + .08 * n;
        }
        ++n;
    }
    for (auto& b : s.bands) { b.when = 1.0e6; for (const auto& q : s.goals) if (q.band == b.band) b.when = juce::jmin (b.when, q.when); }
}
void bandLight (G& g, const Scene& s, int kind, const Area& b, double t)
{
    const double a = t - b.when; if (a < 0 || b.when > 1.0e5) return; const float l = (float) std::exp (-a * 1.3), in = eased (a, 0, .22); if (l < .02f) return; const C k = triad::ui::bandColour (b.band); const R r = b.r; const float K = s.k;
    const auto wash = [&] (bool fromTop, float al) { g.setGradientFill (juce::ColourGradient (k.withAlpha (al * l * in), 0, fromTop ? r.getY() : r.getBottom(), k.withAlpha (0.0f), 0, fromTop ? r.getBottom() : r.getY(), false)); g.fillRoundedRectangle (r, 9 * K); };
    switch (kind)
    {
        case flying: break;
        case sparks: case stars: wash (true, .22f); break;
        case cells: { Path p = ringPart (r, 9 * K, .0f, eased (a, 0, .7)); neon (g, p, k, .55f * l, 1.3f * K); wash (true, .08f); break; }
        case stardust: break;   // (23:28: "it doesn't need that backlighting")
        default: softLight (g, r.getCentre(), r.getWidth() * .62f * (.7f + .3f * in), k, .22f * l * in); break;
    }
}
void landed (G& g, const Scene& s, int kind, const Goal& q, int n, double t)
{
    const double a = t - q.when; if (a < 0) return; const float K = s.k, l = (float) std::exp (-a * 1.45), c = 8 * K; if (l < .02f) return; const C band = triad::ui::bandColour (q.band), k = band, white_ = juce::Colours::white; const R r = q.r.reduced (2 * K, 3 * K); const P z = aim (q);
    const auto frame = [&] (C ink_, float al, float w = 1.8f) { if (al > .02f) ink::drawFrame (g, r, ink_.withAlpha (juce::jmin (1.0f, al)), c, w * K); };
    const auto sprinkle = [&] (int many, float speed, float fall, double life, C one) { for (int i = 0; i < many; ++i) { const double e = a / (life * (.6 + .4 * rnd (n, i, 1))); if (e > 1) continue; const float w = tau * ((float) i + rnd (n, i, 2)) / (float) many, v = speed * (.45f + .55f * rnd (n, i, 3)) * K, u = (float) a; const float drag = (1 - std::exp (-4 * u)) / 4; const P y = z + P (std::cos (w) * v * drag * 1.5f, std::sin (w) * v * drag * .8f + fall * K * u * u); dot (g, y, (2.1f - 1.4f * (float) e) * K, rnd (n, i, 4) > .5f ? white_ : whiter (one, .3f), (float) (1 - e)); } };
    switch (kind)
    {
        case flying: fillRow (g, r, s.lamp, .16f * l, K); frame (s.lamp, l); break;                                                                                          // as it is: a frame round it
        case sparks: { fillRow (g, r, k, .20f * l, K); frame (k, l); letters (g, q, whiter (k, .5f), l); const float e = 1 - std::pow (1 - unit (a / .55), 2.0f); if (e < 1) { g.setColour (k.withAlpha (.8f * (1 - e))); g.drawEllipse (R (66 * e * K, 28 * e * K).withCentre (z), (1.6f * (1 - e) + .3f) * K); } sprinkle (26, 170, 95, .95, k); break; }
        case stars: { const float hot = (float) std::exp (-a * 5); fillRow (g, r, white_, .50f * hot, K); fillRow (g, r, k, .17f * l, K); letters (g, q, k.interpolatedWith (white_, hot), 1.2f * l); sprinkle (9, 120, 120, .7, k); break; }                                             // white hot, and it cools into the band's color
        case stardust: { for (int i = 0; i < 44; ++i) { const float tw = .5f + .5f * std::sin ((float) a * (5 + 5 * rnd (n, i, 1)) + 6 * rnd (n, i, 2)); const P y = ring (r, c, ((float) i + .6f * rnd (n, i, 3)) / 44) + P (rnd (n, i, 4) - .5f, rnd (n, i, 5) - .5f) * (3 + 9 * (float) a) * K; if (i % 7 == 0) twinkle (g, y, 5 * K, k, l * tw); else dot (g, y, (.8f + .9f * rnd (n, i, 6)) * K, i % 3 ? whiter (k, .35f) : white_, l * (.35f + .65f * tw)); } letters (g, q, whiter (k, .45f), l); break; }   // its outline is made of dust that drifts off
        case fireflies: { const float breathes = .5f + .5f * std::sin ((float) a * 7 - 1.5f); fillRow (g, r, k, (.05f + .15f * breathes) * l, K); letters (g, q, whiter (k, .3f), (.35f + .65f * breathes) * l); break; }                                                                        // it breathes (the fireflies stay on its edge)
        case pixels: { const float side = 8.5f * K; const int cols = (int) (r.getWidth() / side), rows_ = juce::jmax (1, (int) (r.getHeight() / side)); for (int x = 0; x < cols; ++x) for (int y = 0; y < rows_; ++y) { const double at = .30 * (1 - (double) x / cols) + .05 * rnd (n, x, y), off = .75 + .95 * rnd (n, x * 31 + 5, y + 40); const float al = eased (a, at, at + .05) * (1 - eased (a, off, off + .12)); if (al < .02f) continue; g.setColour ((rnd (n, x, y + 9) > .8f ? whiter (k, .5f) : k).withAlpha (al * (.20f + .32f * rnd (n, x + 3, y)))); g.fillRect (r.getX() + (float) x * side + .8f * K, r.getY() + (float) y * side + (r.getHeight() - (float) rows_ * side) * .5f + .8f * K, side - 1.6f * K, side - 1.6f * K); } letters (g, q, white_, .9f * l); break; }                                                                     // built of tiles that go out one by one
        case cells: { const float u = eased (a, 0, .42); const P from = z; const float r0 = 10 * K; const R now (from.x - r0 + (r.getX() - from.x + r0) * u, from.y - r0 + (r.getY() - from.y + r0) * u, 0, 0); const R box = R::leftTopRightBottom (now.getX(), now.getY(), from.x + r0 + (r.getRight() - from.x - r0) * u, from.y + r0 + (r.getBottom() - from.y - r0) * u); const float cc = juce::jmin (box.getHeight() * .5f, r0 + (c - r0) * u); g.setColour (k.withAlpha (.20f * l)); g.fillRoundedRectangle (box, cc); g.setColour (whiter (k, .2f).withAlpha (l)); g.drawRoundedRectangle (box, cc, 1.8f * K);
                       for (int d_ : { -1, 1 }) { const P y (from.x + (r.getCentreX() - from.x) * u + (float) d_ * (r.getWidth() * .5f - 9 * K) * eased (a, .25, .75), from.y + (r.getCentreY() - from.y) * u); softLight (g, y, 9 * K, k, .6f * l); dot (g, y, 3 * K, white_, l); } letters (g, q, whiter (k, .4f), l * u); break; }                                                                                      // the cell's skin grows into its frame
        default: break;
    }
}
void flyingLights (G& g, const Scene& s, int kind, double t)
{
    if (t < 0 || t > 6 || s.goals.empty()) return; const float K = s.k; const P me = s.me; const C white_ = juce::Colours::white, lamp = s.lamp; G::ScopedSaveState keep (g); g.reduceClipRegion (s.room.toNearestInt());
    for (const auto& b : s.bands) bandLight (g, s, kind, b, t); std::map<int, std::vector<const Goal*>> per; for (const auto& q : s.goals) per[q.band].push_back (&q);
    
    
    
    
    if (kind == cells)   // one cell, one for each band, one for each plug-in
    {
        const auto cell = [&] (P z, float r, C k, float al) { softLight (g, z, r * 1.9f, k, .35f * al); g.setColour (k.withAlpha (.24f * al)); g.fillEllipse (R (2 * r, 2 * r).withCentre (z)); g.setColour (whiter (k, .25f).withAlpha (al)); g.drawEllipse (R (2 * r, 2 * r).withCentre (z), 1.7f * K); dot (g, z, r * .32f, white_, al); };
        const auto pairs = [&] (P from, const std::vector<std::pair<P, C>>& to_, float u, float r0, float r1) { for (const auto& [z, k] : to_) { const P y = from + (z - from) * u; const float apart = y.getDistanceFrom (from), r = r0 + (r1 - r0) * u; if (apart > 1 && apart < 2.6f * r) { const float neck = r * (1 - apart / (2.6f * r)); P n ((y - from).y, -(y - from).x); n = n / juce::jmax (.01f, n.getDistanceFromOrigin()) * neck; Path p; p.startNewSubPath (from + n); p.lineTo (y + n); p.lineTo (y - n); p.lineTo (from - n); p.closeSubPath(); g.setColour (k.withAlpha (.30f)); g.fillPath (p); } cell (y, r, lamp.interpolatedWith (k, u), 1); } };
        float mx = 0; for (const auto& q : s.goals) mx += aim (q).x; mx /= (float) s.goals.size(); const float hy = s.goals.front().r.getY() - me.y; const P one ((me.x + mx) * .5f, me.y + hy * .42f); const float a = eased (t, .02, .32), b = eased (t, .32, .66), c = eased (t, .66, 1.0); std::vector<std::pair<P, C>> heads; for (const auto& [band, all] : per) heads.push_back ({ P (aim (*all[0]).x, all[0]->r.getY() - 44 * K), triad::ui::bandColour (band) });
        if (b <= 0) cell (bent (me, { me.x - 10 * K, one.y }, one, a), (6 + 12 * a) * K, lamp, 1); else if (c <= 0) pairs (one, heads, b, 18 * K, 14 * K); else { int i = 0; for (const auto& [band, all] : per) { std::vector<std::pair<P, C>> ends; for (const auto* q : all) if (t < q->when) ends.push_back ({ aim (*q), triad::ui::bandColour (band) }); pairs (heads[(size_t) i].first, ends, (float) unit (c), 14 * K, 10 * K); ++i; } }
    }
    int n = 0; for (const auto& q : s.goals)
    {
        ++n; const P to_ = aim (q); const C k = triad::ui::bandColour (q.band); const double u = (t - .10) / (q.when - .10);
        if (kind == flying || kind == sparks) { if (u > 0 && u < 1.1) for (int i = 13; i >= 0; --i) { const float e = smooth ((float) (u - i * .022)), al = (i ? .32f * (1 - (float) i / 14) : 1.0f) * unit ((1.1 - u) * 7); const P z = way (s, me, to_, e); const C o = kind == flying ? lamp : lamp.interpolatedWith (k, smooth ((e - .25f) * 1.6f)); if (i == 0) softLight (g, z, 18 * K, o, .55f * al); dot (g, z, 5.4f * (1 - .06f * (float) i) * K, i ? o : kind == flying ? white_ : whiter (o, .55f), al); }
            if (kind == sparks) for (int i = 0; i < 16; ++i) { const double born = .12 + (q.when - .12) * i / 16; const float a = (float) (t - born), life = .45f + .25f * rnd (n, i, 1); if (a < 0 || a > life) continue; const P z = way (s, me, to_, smooth ((float) ((born - .10) / (q.when - .10)))) + P ((rnd (n, i, 2) - .5f) * 60 * a, 70 * a * a + (rnd (n, i, 3) - .6f) * 40 * a) * K; dot (g, z, 1.5f * K, whiter (k, .5f), 1 - a / life); } }
        if (kind == stars) { if (u > 0 && u < 1.25) { const auto at_ = [&] (float e) { return bent (me, { to_.x + (me.x - to_.x) * .35f, me.y + 10 * K }, to_, e * e * (1.7f - .7f * e)); }; const float e1 = unit (u), e0 = unit (u - .34); for (int i = 0; i < 22; ++i) { const float a = e0 + (e1 - e0) * (float) i / 22, b = e0 + (e1 - e0) * (float) (i + 1) / 22, w = (float) (i + 1) / 22; Path p; p.startNewSubPath (at_ (a)); p.lineTo (at_ (b)); g.setColour (k.interpolatedWith (white_, w * w).withAlpha (w * w)); g.strokePath (p, St ((.5f + 2.9f * w) * K, St::curved, St::butt)); } if (u < 1) twinkle (g, at_ (e1), 12 * K, k, 1); } }
        
        if (kind == stardust) for (int j = 0; j < 44; ++j) { const double from = .02 + .30 * rnd (n, j, 7), e = (t - from) / (q.when + .10 * rnd (n, j, 8) - from); if (e <= 0 || t > q.when) continue; const float x = smooth ((float) e); const P end_ = ring (q.r.reduced (2 * K, 3 * K), 8 * K, ((float) j + .6f * rnd (n, j, 3)) / 44), mid_ ((me.x + to_.x) * .5f + (rnd (n, j, 9) - .35f) * 330 * K, (me.y + to_.y) * .5f + (rnd (n, j, 10) - .5f) * 210 * K); const P z = bent (me, mid_, end_, x) + P (std::sin ((float) t * 9 + (float) j), std::cos ((float) t * 8 + (float) j)) * (5 * (1 - x) * K); const float tw = .55f + .45f * std::sin ((float) t * 14 + (float) j * 2); if (j % 7 == 0) twinkle (g, z, 5.5f * K, k, tw); else dot (g, z, (.9f + .9f * rnd (n, j, 6)) * K, j % 3 ? lamp.interpolatedWith (whiter (k, .35f), x) : white_, tw); }
        if (kind == fireflies) for (int j = 0; j < 9; ++j) { const double from = .04 + .22 * rnd (n, j, 1), e = (t - from) / (q.when - from); if (e <= 0 || t > q.when + 2.4) continue; const float x = smooth ((float) e), off = (1 - x) * 46 * K, w1 = 2.3f + 2 * rnd (n, j, 2), w2 = 2.9f + 2 * rnd (n, j, 3), ph = 9 * rnd (n, j, 4); const P end_ = ring (q.r.reduced (2 * K, 3 * K), 8 * K, (float) j / 9 + (float) juce::jmax (0.0, t - q.when) * .07f), line_ = me + (end_ - me) * x; const P z = line_ + P (std::sin ((float) t * w1 * 2 + ph) * off + std::sin (pi * x) * (rnd (n, j, 5) - .5f) * 190 * K, std::cos ((float) t * w2 * 2 + ph) * off + std::sin (pi * x) * (rnd (n, j, 6) - .5f) * 110 * K); const float bl = .30f + .70f * std::pow (.5f + .5f * std::sin ((float) t * (6 + 4 * rnd (n, j, 7)) + ph), 2.0f), al = bl * (1 - eased (t, q.when + 1.2, q.when + 2.3)); const C o = lamp.interpolatedWith (k, x); softLight (g, z, 11 * K, o, .75f * al); dot (g, z, 2.2f * K, whiter (o, .6f), al); }
        if (kind == pixels) for (int j = 0; j < 30; ++j) { const double lands = q.when + .30 * (float) j / 30, from = .04 + .30 * rnd (n, j, 1) + .02 * n, e = (t - from) / (lands - from); if (e <= 0 || e >= 1) continue; const float x = (float) (e * e * (3 - 2 * e)); const P end_ (q.r.getRight() - q.r.getWidth() * ((float) j + .5f) / 30, q.r.getY() + q.r.getHeight() * (.2f + .6f * rnd (n, j, 2))); P z = way (s, me, end_, x) + P ((rnd (n, j, 3) - .5f) * 90, (rnd (n, j, 4) - .5f) * 90) * (std::sin (pi * x) * K); const float grid = 4.5f * K; z = { std::round (z.x / grid) * grid, std::round (z.y / grid) * grid }; const float size = (5 + 3 * rnd (n, j, 5)) * K; g.setColour ((j % 5 ? lamp.interpolatedWith (k, x) : white_).withAlpha (.95f)); g.fillRect (R (size, size).withCentre (z)); }
        landed (g, s, kind, q, n, t);
    }
}
void planLater (Scene& s, int kind)
{
    if (kind < underglow) { planFlying (s, kind); return; } std::map<int, int> order; for (const auto& q : s.goals) if (! order.count (q.band)) { const int m = (int) order.size(); order[q.band] = m; } const int bands = (int) order.size(); std::map<int, int> slot; int n = 0;
    for (auto& q : s.goals)
    {
        const int b = bands - 1 - order[q.band], i = slot[q.band]++;   // (the band next to the icon first)
        q.when = kind == underglow ? .16 + .07 * b : kind == embers ? .20 + .08 * b : kind == glimmer ? .14 + .16 * b + .10 * i : kind == constellation ? .92 + .06 * n : kind == streaks ? .50 + .10 * n : .62 + .08 * n; ++n;
    }
    for (auto& b : s.bands) { b.when = 1.0e6; for (const auto& q : s.goals) if (q.band == b.band) b.when = juce::jmin (b.when, q.when); }
}
float inOut (double a, double in, double stay, double out) { return eased (a, 0, in) * (1 - eased (a, in + stay, in + stay + out)); }
void floorGlow (G& g, R c, C k, float al, float K)
{
    if (al < .01f) return; const float y = c.getBottom(), w = c.getWidth(), h = c.getHeight(); G::ScopedSaveState o (g); g.reduceClipRegion (c.expanded (0, 9 * K).toNearestInt());
    // (worked out point by point, once for a size: no stripes)
    static std::map<std::pair<int, int>, juce::Image> made; const int iw = juce::roundToInt (w * 2), ih = juce::roundToInt (h * 2); auto& im = made[{ iw, ih }]; if (! im.isValid()) { im = juce::Image (juce::Image::ARGB, iw, ih, true, juce::SoftwareImageType()); const juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly); juce::Random rr (3);
        for (int x = 0; x < iw; ++x) { const float u = ((float) x + .5f) / (float) iw, side = std::pow (std::sin (pi * u), 1.15f), tall = (.46f + .34f * side) * (float) ih; for (int py = 0; py < ih; ++py) { const float up = juce::jmax (0.0f, 1 - ((float) (ih - py) - .5f) / tall), v = side * std::pow (up, 1.7f); d.setPixelColour (x, py, juce::Colours::white.withAlpha ((juce::uint8) juce::jlimit (0.0f, 255.0f, v * 255.0f + rr.nextFloat() - .5f))); } } }
    g.setColour (k.withAlpha (juce::jmin (1.0f, .46f * al))); g.drawImage (im, c, juce::RectanglePlacement::stretchToFit, true);
    juce::ColourGradient line (k.withAlpha (0.0f), c.getX(), 0, k.withAlpha (0.0f), c.getRight(), 0, false); line.addColour (.5, whiter (k, .45f).withAlpha (juce::jmin (1.0f, .95f * al))); line.addColour (.2, k.withAlpha (juce::jmin (1.0f, .45f * al))); line.addColour (.8, k.withAlpha (juce::jmin (1.0f, .45f * al))); g.setGradientFill (line); g.fillRect (c.getX(), y - .8f * K, w, 1.6f * K);
    const int m = juce::jmax (2, juce::roundToInt (9 * K)); for (int i = 0; i < m; ++i) { const float f = 1 - ((float) i + .5f) / (float) m; juce::ColourGradient z (k.withAlpha (0.0f), c.getX() + w * .10f, 0, k.withAlpha (0.0f), c.getRight() - w * .10f, 0, false); z.addColour (.5, k.withAlpha (.24f * al * f * f)); g.setGradientFill (z); g.fillRect (c.getX(), y + (float) i, w, 1.0f); }
}
void lettersSwept (G& g, const Goal& q, C k, float at, float wide, float al)   // a light goes over them
{
    if (al < .02f || ! q.text.isValid()) return; const float a = at - wide, b = at + wide * .7f, from = juce::jlimit (0.0f, 1.0f, a), to_ = juce::jlimit (0.0f, 1.0f, b); if (to_ - from < .002f) return; const auto top = juce::Colours::white.withAlpha (juce::jmin (1.0f, al)), none = k.withAlpha (0.0f);
    const auto& im = inkedLetters (q, [&] (float u) { const float x = juce::jlimit (0.0f, 1.0f, (u - a) / (b - a)); return none.interpolatedWith (top, x < .6f ? x / .6f : (1 - x) / .4f).getPixelARGB(); }, from, to_); const int w = im.getWidth(), x0 = (int) std::floor (from * (float) w), x1 = juce::jmin (w, (int) std::ceil (to_ * (float) w)); if (x1 <= x0) return;
    G::ScopedSaveState s (g); const R room (q.r.getX() + q.r.getWidth() * (float) x0 / (float) w, q.r.getY(), q.r.getWidth() * (float) (x1 - x0) / (float) w, q.r.getHeight()); g.drawImage (im.getClippedImage ({ x0, 0, x1 - x0, im.getHeight() }), room, juce::RectanglePlacement::stretchToFit);
}
void laterLights (G& g, const Scene& s, int kind, double t)
{
    if (kind < underglow) { flyingLights (g, s, kind, t); return; } if (t < 0 || t > 6 || s.goals.empty()) return; const float K = s.k; const P me = s.me; const C white_ = juce::Colours::white, lamp = s.lamp; G::ScopedSaveState keep (g); g.reduceClipRegion (s.room.toNearestInt());
    const auto column = [&] (const Area& b) { return ! b.floor.isEmpty() ? b.floor : R (b.r.getX() - 4 * K, b.r.getY() - 34 * K, b.r.getWidth() + 8 * K, 146 * K); }; const auto row = [&] (const Goal& q) { return q.r.reduced (2 * K, 3 * K); };
    std::map<int, std::vector<const Goal*>> per; for (const auto& q : s.goals) per[q.band].push_back (&q);
    // ---- under the bands
    for (const auto& b : s.bands) if (b.when < 1.0e5) { const double a = t - b.when; if (a < 0) continue; const C k = triad::ui::bandColour (b.band);
        if (kind == underglow) floorGlow (g, column (b), k, inOut (a, .45, 1.0, 1.3) * (1 + .10f * std::sin ((float) a * 5)), K); if (kind == glowLights) floorGlow (g, column (b), k, inOut (a, .22, .5, 1.3), K); if (kind == embers) floorGlow (g, column (b), k, .55f * inOut (a, .3, 1.1, 1.0), K);
        if (kind == embers) { const R c = column (b); for (int j = 0; j < 46; ++j) { const double born = b.when + 1.25 * rnd (b.band, j, 1), life = 1.0 + .7 * rnd (b.band, j, 2), e = (t - born) / life; if (e <= 0 || e >= 1) continue; const float x = c.getX() + c.getWidth() * (.05f + .90f * rnd (b.band, j, 3)) + 7 * K * std::sin ((float) t * (3 + 2 * rnd (b.band, j, 4)) + (float) j), y = c.getBottom() - (float) e * c.getHeight() * (.55f + .40f * rnd (b.band, j, 5)); const float al = (float) (juce::jmin (1.0, e * 7) * (1 - e)) * (.65f + .35f * std::sin ((float) t * 13 + (float) j * 2)); dot (g, { x, y }, (.9f + 1.0f * rnd (b.band, j, 6)) * K, j % 4 ? whiter (k, .35f) : white_, 1.25f * al); } } }
    // ---- one way that becomes many
    if (kind == constellation)
            {
            for (const auto& one : per) { const int band = one.first; const auto& all = one.second; const C k = triad::ui::bandColour (band); std::vector<P> v { me.translated (0, 9 * K) }; const P e = row (*all[0]).getTopLeft(); for (int i = 1; i <= 4; ++i) { const float u = (float) i / 5; v.push_back (me + (e - me) * u + P ((rnd (band, i, 1) - .5f) * 120, (rnd (band, i, 2) - .5f) * 74) * K); } for (const auto* q : all) { const R r = row (*q); for (const P z : { r.getTopLeft(), r.getTopRight(), r.getBottomRight(), r.getBottomLeft() }) v.push_back (z); v.push_back (r.getTopLeft()); }
                const auto when = [&] (int i) { return i <= 4 ? .06 + .15 * i : all[0]->when + .11 * (i - 5); }; const float last_ = (float) when ((int) v.size() - 1); for (int i = 0; i + 1 < (int) v.size(); ++i) { const float u = eased (t, when (i), when (i + 1)), gone = 1 - (i < 4 ? eased (t, when (i + 1) + .45, when (i + 1) + 1.1) : eased (t, last_ + .8, last_ + 1.7)); if (u <= 0 || gone < .01f || (i >= 5 && (i - 4) % 5 == 0)) continue; g.setColour (lamp.interpolatedWith (k, juce::jmin (1.0f, (float) i / 4)).withAlpha (.55f * gone)); g.drawLine ({ v[(size_t) i], v[(size_t) i] + (v[(size_t) i + 1] - v[(size_t) i]) * u }, .9f * K); }
                for (int i = 1; i < (int) v.size(); ++i) { const double a = t - when (i); const float gone = 1 - (i <= 4 ? eased (a, .55, 1.2) : eased (t, last_ + .9, last_ + 1.8)); if (a < 0 || gone < .01f) continue; twinkle (g, v[(size_t) i], (i <= 4 ? 4.6f : 3.6f) * K * (1 + .9f * (float) std::exp (-a * 6)), k, gone * (.75f + .25f * std::sin ((float) t * 7 + (float) i * 2))); } }
        }
    // ---- to each plug-in, and there
    int n = 0; for (const auto& q : s.goals)
    {
        ++n; const R r = row (q); const float c = 8 * K; const P to_ = aim (q); const C k = triad::ui::bandColour (q.band); const double u = (t - .10) / (q.when - .10), a = t - q.when; const float l = a < 0 ? 0 : (float) std::exp (-a * 1.35);
        const auto frame = [&] (float al) { if (al > .02f) ink::drawFrame (g, r, k.withAlpha (juce::jmin (1.0f, al)), c, 1.7f * K); };
        switch (kind)
        {
            case underglow: letters (g, q, whiter (k, .35f), .85f * inOut (a, .45, .8, 1.2)); break;
            case glowLights: if (u > 0 && u < 1.1) for (int i = 13; i >= 0; --i) { const float e = smooth ((float) (u - i * .022)), al = (i ? .32f * (1 - (float) i / 14) : 1.0f) * unit ((1.1 - u) * 7); const P z = way (s, me, to_, e); const C o = lamp.interpolatedWith (k, smooth ((e - .25f) * 1.6f)); if (i == 0) softLight (g, z, 15 * K, o, .5f * al); dot (g, z, 5.0f * (1 - .06f * (float) i) * K, i ? o : white_, al); } frame (l); letters (g, q, whiter (k, .4f), l); break;
            case embers: letters (g, q, whiter (k, .35f), .9f * inOut (a - .15, .5, .7, 1.2)); break;
            case constellation: letters (g, q, whiter (k, .35f), l * eased (a, .2, .7)); break;
            case glimmer:
                for (int j = 0; j < 2; ++j) { const double b = (a - .62 * j) / .60; if (b <= 0 || b >= 1.25) continue; const float x = -.15f + 1.3f * (float) b, al = j ? .55f : 1.0f; lettersSwept (g, q, k, x, .16f, 1.3f * al); const float mx = r.getX() + r.getWidth() * x; juce::ColourGradient z (k.withAlpha (0.0f), mx - 60 * K, 0, k.withAlpha (0.0f), mx + 34 * K, 0, false); z.addColour (.64, whiter (k, .6f).withAlpha (.9f * al)); G::ScopedSaveState o (g); g.reduceClipRegion (r.expanded (1).toNearestInt()); g.setGradientFill (z); g.drawRoundedRectangle (r, c, 1.4f * K); }
                if (const double b = a - .56; b > 0 && b < .6) twinkle (g, { r.getRight() - 5 * K, r.getY() + 1 * K }, 8 * K * std::sin (pi * (float) (b / .6)), k, 1); letters (g, q, k, .7f * eased (a, .1, .7) * (1 - eased (a, 1.3, 2.2))); break;
            case streaks:   // it lands at the left of the name and runs on under it
            {
                const P e0 (r.getX() + 8 * K, r.getBottom() - 1 * K); const float under = r.getWidth() - 16 * K; const double start = .10 + .05 * n, run_ = .42; const auto at_ = [&] (double q_) { if (q_ < q.when) { const float e = unit ((q_ - start) / (q.when - start)); return bent (me, { e0.x + (me.x - e0.x) * .10f, me.y + (e0.y - me.y) * .42f }, e0, e * e * (1.6f - .6f * e)); } const float e = unit ((q_ - q.when) / run_); return e0 + P (under * (1 - (1 - e) * (1 - e)), 0); };
                if (t > start && a < run_ + .30) { const float gone = 1 - eased (a, run_, run_ + .28); P was = at_ (t); for (int i = 1; i <= 26; ++i) { const double q_ = t - i * .0085; if (q_ < start) break; const P z = at_ (q_); const float w = 1 - (float) i / 27; g.setColour (k.interpolatedWith (white_, w * w).withAlpha (w * w * gone)); g.drawLine ({ was, z }, (.4f + 2.0f * w) * K); was = z; } dot (g, at_ (t), 2.3f * K, white_, gone); softLight (g, at_ (t), 10 * K, k, .45f * gone); }
                if (a > 0) { const float to2 = unit (a / run_), far_ = under * (1 - (1 - to2) * (1 - to2)); juce::ColourGradient z (k.withAlpha (.95f * l), e0.x, 0, k.withAlpha (.55f * l), e0.x + juce::jmax (1.0f, far_), 0, false); g.setGradientFill (z); g.fillRect (e0.x, e0.y - .7f * K, far_, 1.5f * K); if (a < .7) lettersSwept (g, q, k, (float) (a / .5), .20f, 1.2f); letters (g, q, whiter (k, .3f), .8f * eased (a, .15, .5) * l * 1.3f); } break;
            }
            default: break;
        }
    }
}
float easeOut (double x) { const float u = unit (x); return 1 - (1 - u) * (1 - u); }
double lineAt (const Scene& s, float x) { return .12 + (x - s.room.getX()) / juce::jmax (1.0f, s.room.getWidth()) * 1.25; }
void thread (G& g, float x0, float x1, float y, C k, float tail, float al, float K, float w = 1.5f) { if (std::abs (x1 - x0) < .5f || al < .01f) return; juce::ColourGradient z (k.withAlpha (juce::jmin (1.0f, tail * al)), x0, 0, whiter (k, .55f).withAlpha (juce::jmin (1.0f, al)), x1, 0, false); g.setGradientFill (z); g.fillRect (juce::jmin (x0, x1), y - w * .5f * K, std::abs (x1 - x0), w * K); }
const juce::Image& pill (int w, int h, int len) { static std::map<std::tuple<int, int, int>, juce::Image> all; auto& im = all[{ w, h, len }]; if (! im.isValid()) { im = juce::Image (juce::Image::ARGB, w * 2, h * 2, true, juce::SoftwareImageType()); G g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.setColour (juce::Colours::white); g.fillRoundedRectangle (12, (float) h * .5f - 1, (float) len, 2, 1); } return im; }
}
void plan (Scene& s, int kind)
{
    if (kind < underline) { planLater (s, kind); return; } 
    std::map<int, int> order, slot; for (const auto& q : s.goals) if (! order.count (q.band)) { const int m = (int) order.size(); order[q.band] = m; } const int bands = (int) order.size();
    for (auto& q : s.goals) { const int b = bands - 1 - order[q.band], i = slot[q.band]++; q.when = kind == glowWave ? lineAt (s, q.r.getX()) + .20 * i : kind == halo ? .12 + .20 * b + .14 * i : .12 + .15 * b + .11 * i; }
    for (auto& b : s.bands) { b.when = 1.0e6; for (const auto& q : s.goals) if (q.band == b.band) b.when = juce::jmin (b.when, q.when); }
}
void draw (G& g, const Scene& s, int kind, double t)
{
    if (kind < underline) { laterLights (g, s, kind, t); return; } if (t < 0 || t > 6 || s.goals.empty()) return; const float K = s.k; const C white_ = juce::Colours::white; G::ScopedSaveState keep (g); g.reduceClipRegion (s.room.toNearestInt());
    for (const auto& q : s.goals)
    {
        const double a = t - q.when; if (a < 0 && kind != glowWave) continue; const R r = q.r.reduced (2 * K, 3 * K); const float c = 8 * K, x0 = r.getX() + 7 * K, x1 = r.getRight() - 7 * K, y = r.getBottom(), w = x1 - x0; const C k = triad::ui::bandColour (q.band), soft_ = whiter (k, .35f); const float gone = 1 - eased (a, 1.05, 2.1);
        const auto clip = [&] { Path p; p.addRoundedRectangle (r, c); g.reduceClipRegion (p); };
        switch (kind)
        {
            case underline: { const float e = easeOut (a / .60); thread (g, x0, x0 + w * e, y, k, .55f, gone, K); if (a < .62) lettersSwept (g, q, k, e, .20f, 1.1f); letters (g, q, soft_, .75f * eased (a, .25, .7) * gone); break; }
            case reading: { const float e = unit (a / .85), x = r.getX() + r.getWidth() * smooth (e); if (e < 1) { const float al = std::sin (pi * juce::jlimit (.04f, .96f, e)); G::ScopedSaveState o (g); clip(); g.setGradientFill (juce::ColourGradient (k.withAlpha (0.0f), x - 46 * K, 0, k.withAlpha (.26f * al), x, 0, false)); g.fillRect (x - 46 * K, r.getY(), 46 * K, r.getHeight()); g.setColour (whiter (k, .6f).withAlpha (al)); g.fillRect (x - .7f * K, r.getY() + 3 * K, 1.4f * K, r.getHeight() - 6 * K); } if (e < 1) lettersSwept (g, q, k, smooth (e), .16f, 1.2f); letters (g, q, soft_, .7f * eased (a, .4, .95) * gone); break; }
            case roundOnce: { const float head = smooth (unit (a / 1.25)) * 1.02f, al = 1 - eased (a, 1.12, 1.45); for (int i = 0; i < 40; ++i) { const float u1 = head - .30f * (float) i / 40, u0 = head - .30f * (float) (i + 1) / 40; if (u1 <= 0) break; const float f = 1 - (float) i / 40; g.setColour (k.interpolatedWith (white_, f * f * .75f).withAlpha (f * f * al)); g.drawLine ({ ring (r, c, juce::jmax (0.0f, u0)), ring (r, c, u1) }, (.7f + 1.0f * f) * K); } g.setColour (k.withAlpha (.35f * eased (a, .9, 1.2) * (1 - eased (a, 1.3, 2.2)))); g.drawRoundedRectangle (r, c, 1.0f * K); letters (g, q, soft_, .75f * eased (a, .3, .9) * (1 - eased (a, 1.3, 2.2))); break; }
            case toKnob: { const P knob (q.r.getX() + q.r.getWidth() * .873f, q.r.getCentreY()); const float end_ = knob.x, e = easeOut (a / .55), round = smooth (unit ((a - .48) / .55)); thread (g, x0, x0 + (end_ - x0) * e, y, k, .45f, gone, K); if (a < .6) lettersSwept (g, q, k, e * .87f, .18f, 1.0f); if (round > 0) { const float rr = 9.6f * K; Path arc; arc.addCentredArc (knob.x, knob.y, rr, rr, 0, pi, pi + tau * round, true); g.setColour (k.withAlpha (.28f * gone)); g.strokePath (arc, St (4 * K, St::curved, St::rounded)); g.setColour (whiter (k, .5f).withAlpha (gone)); g.strokePath (arc, St (1.5f * K, St::curved, St::rounded)); softLight (g, knob, 17 * K, k, .30f * round * gone); } letters (g, q, soft_, .7f * eased (a, .35, .9) * gone); break; }
            case openLine: { const float e = easeOut (a / .65), m = (x0 + x1) * .5f; thread (g, m, m - w * .5f * e, y, k, .75f, gone, K); thread (g, m, m + w * .5f * e, y, k, .75f, gone, K); letters (g, q, soft_, .8f * eased (a, .1, .7) * gone); break; }
            case edgeLight: { const float e = inOut (a, .35, .55, 1.1), into = r.getWidth() * (.25f + .45f * eased (a, 0, .9)); { G::ScopedSaveState o (g); clip(); g.setGradientFill (juce::ColourGradient (k.withAlpha (.36f * e), r.getX(), 0, k.withAlpha (0.0f), r.getX() + into, 0, false)); g.fillRect (r); } g.setColour (whiter (k, .5f).withAlpha (e)); const float h = (r.getHeight() - 8 * K) * eased (a, 0, .3); g.fillRoundedRectangle (r.getX() - .4f * K, r.getCentreY() - h * .5f, 2.0f * K, h, 1.0f * K); letters (g, q, soft_, .75f * e); break; }
            case halo: { const float e = inOut (a, .50, .45, 1.2); for (int i = 0; i < 11; ++i) { g.setColour (k.withAlpha (.24f * e * std::exp (-(float) i * .34f))); g.drawRoundedRectangle (r.expanded ((float) i * 1.0f * K), c + (float) i * K, 1.5f * K); } g.setColour (whiter (k, .25f).withAlpha (.55f * e)); g.drawRoundedRectangle (r, c, .9f * K); letters (g, q, soft_, .6f * e); break; }
            case glowWave: { const float x = s.room.getX() - 130 * K + (s.room.getWidth() + 260 * K) * (float) ((t - .05 - (q.when - lineAt (s, q.r.getX()))) / 1.7), wide = 105 * K; if (x + 3 * wide < r.getX() || x - 3 * wide > r.getRight()) break; const auto at_ = [&] (float z) { const float u = (z - x) / wide; return std::exp (-u * u); }; juce::ColourGradient z (k.withAlpha (.34f * at_ (r.getX())), r.getX(), 0, k.withAlpha (.34f * at_ (r.getRight())), r.getRight(), 0, false); for (int i = 1; i < 10; ++i) { const float u = (float) i / 10; z.addColour (u, k.withAlpha (.34f * at_ (r.getX() + r.getWidth() * u))); } g.setGradientFill (z); g.fillRoundedRectangle (r, c); if (q.text.isValid()) { const auto& im = inkedLetters (q, [&] (float u) { return soft_.withAlpha (juce::jlimit (0.0f, 1.0f, at_ (q.r.getX() + q.r.getWidth() * u))).getPixelARGB(); }, 0, 1); g.setOpacity (1.0f); g.drawImage (im, q.r, juce::RectanglePlacement::stretchToFit); } break; }
            default: break;
        }
    }
}
void miniature (G& g, R c, int kind, double t, C lamp)
{
    g.setColour (C (0xff0d0d11)); g.fillRoundedRectangle (c, 7); Scene s; s.k = .34f; s.lamp = lamp; s.me = { c.getRight() - 11, c.getY() + 9 }; s.room = c; const float w = std::floor ((c.getWidth() - 20) / 2); const bool floor_ = kind == underglow || kind == glowLights || kind == embers;
    for (int j = 0; j < 2; ++j) { const float x = std::floor (c.getX() + 7 + (float) j * (w + 6)); for (int m = 0; m <= j; ++m) { const int len = 17 + 6 * ((j + m) % 2); const R row (x, std::floor (c.getBottom()) - (floor_ ? 34 : 29) + 12 * (float) m, w, 11); g.setColour (W (.05f)); g.fillRoundedRectangle (row.reduced (1), 3); g.setColour (triad::ui::bandColour (j).withAlpha (.9f)); g.fillEllipse (R (3.4f, 3.4f).withCentre ({ x + 6, row.getCentreY() })); g.setColour (W (.45f)); g.fillRoundedRectangle (x + 12, row.getCentreY() - 1, (float) len, 2, 1); s.goals.push_back ({ row, j, 0, pill ((int) w, 11, len) }); } s.bands.push_back ({ { x - 2, c.getBottom() - (floor_ ? 42.0f : 31.0f), w + 4, 29 }, j, 0 }); }
    dot (g, s.me, 2.0f, W (1), .85f); if (kind < 0) return; plan (s, kind); draw (g, s, kind, t);
}
double lasts (const Scene& s, int light) { return light == noLight ? 0.0 : last (s) + (light == glowWave ? 2.4 : 3.6); }
juce::Image lettersOf (juce::Component& window, juce::Rectangle<int> row)
{
    auto im = window.createComponentSnapshot (row, true, 2.0f).convertedToFormat (juce::Image::ARGB); const juce::Image::BitmapData px (im, juce::Image::BitmapData::readWrite);
    for (int y = 0; y < im.getHeight(); ++y) for (int x = 0; x < im.getWidth(); ++x) { const auto c = px.getPixelColour (x, y); px.setPixelColour (x, y, juce::Colours::white.withAlpha (juce::jlimit (0.0f, 1.0f, (c.getBrightness() - .30f) * 1.9f))); } return im;
}
// ---- Which one, in the settings ------------------------------------------------------------------------------------------------------
namespace { constexpr float cw = 146, ch = 112, gap = 8, edge = 18, head = 46; }
LightChooser::LightChooser() { setWantsKeyboardFocus (true); setVisible (false); }
R LightChooser::box() const { constexpr int rows = (count + columns - 1) / columns; return getLocalBounds().toFloat().withSizeKeepingCentre (2 * edge + columns * cw + (columns - 1) * gap, head + (float) rows * ch + (float) (rows - 1) * gap + edge); }
R LightChooser::cell (int i) const { const R b = box(); return { b.getX() + edge + (float) (i % columns) * (cw + gap), b.getY() + head + (float) (i / columns) * (ch + gap), cw, ch }; }
int LightChooser::at (P p) const { for (int i = 0; i < count; ++i) if (cell (i).expanded (gap * .5f).contains (p)) return i; return -1; }
void LightChooser::open (int light) { chosen = juce::jlimit (0, count - 1, light + 1); hot = -1; closing = false; in = 0; now = last = seconds(); bright.fill (0); setVisible (true); toFront (true); if (isShowing()) grabKeyboardFocus(); repaint(); }
void LightChooser::close() { closing = true; }
void LightChooser::step (double)
{
    if (! isVisible()) return; const double t = seconds(), dt = juce::jlimit (0.0, .1, t - last); if (! closing && in >= 1 && dt < 1.0 / 45) return;   // (thirty pictures a second are enough for so many at once)
    last = now = t; in = juce::jlimit (0.0f, 1.0f, in + (float) dt * (closing ? -6.0f : 5.0f)); if (closing && in <= 0) { setVisible (false); if (auto* p = getParentComponent(); p != nullptr && p->isShowing()) p->grabKeyboardFocus(); return; } for (int i = 0; i < count; ++i) go (bright[(size_t) i], i == hot || i == chosen ? 1.0f : 0.0f, .25f, dt); repaint();
}
void LightChooser::mouseMove (const juce::MouseEvent& e) { hot = at (e.position); setMouseCursor (hot >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void LightChooser::mouseExit (const juce::MouseEvent&) { hot = -1; }
void LightChooser::mouseUp (const juce::MouseEvent& e) { const int i = at (e.position); if (i >= 0) { chosen = i; if (onChoose) onChoose (i - 1); } else if (! box().contains (e.position)) close(); }
bool LightChooser::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey || k == juce::KeyPress::returnKey) { close(); return true; } return false; }
void LightChooser::paint (G& g)
{
    const float a = in * in * (3 - 2 * in); if (a < .01f) return; const C lamp = lampNow(); g.setColour (juce::Colours::black.withAlpha (.55f * a)); g.fillAll(); G::ScopedSaveState o (g); g.addTransform (juce::AffineTransform::translation (0, 8 * (1 - a))); if (a < .99f) g.beginTransparencyLayer (a); const R b = box();
    g.setColour (juce::Colours::black); g.fillRoundedRectangle (b, 14); g.setColour (W (.13f)); g.drawRoundedRectangle (b.reduced (.5f), 14, 1); g.setFont (stitch::light (19.0f)); g.setColour (W (.95f)); g.drawText ("Lights when mutating", R (b.getX() + edge + 4, b.getY() + 10, 300, 28), juce::Justification::centredLeft, false);
    for (int i = 0; i < count; ++i)
    {
        const R c = cell (i); const float q = bright[(size_t) i]; g.setColour (C (0xff0c0c0f).interpolatedWith (C (0xff18181e), q)); g.fillRoundedRectangle (c, 9); miniature (g, c.withTrimmedBottom (24), i - 1, std::fmod (now + .37 * i, 3.4) - .15, lamp);
        g.setFont (stitch::body (juce::GlyphArrangement::getStringWidth (stitch::body (12.0f, true), lightName (i - 1)) > cw - 8 ? 10.4f : 12.0f, true)); g.setColour (i == chosen ? lamp : W (.55f + .40f * q)); g.drawText (lightName (i - 1), R (c.getX(), c.getBottom() - 23, c.getWidth(), 18), juce::Justification::centred, false); if (i == chosen) ink::drawFrame (g, c.reduced (1), lamp, 10, 2.0f);
    }
    if (a < .99f) g.endTransparencyLayer();
}
}
