#include "MutateLights.h"
#include "MutateArt.h"

namespace triad::mutate
{
using namespace art;
namespace { const char* const names[] { "Flying lights", "Sparks", "Fireworks", "Branches", "Stardust", "Pixels", "Cells", "Underglow", "Flying lights with underglow", "Branches of light", "Dividing lights", "Embers", "Orbit", "Constellation", "Glimmer", "Underline", "Reading line", "Line around", "Two lines", "Opening line", "Bars that glow", "Breathing bars", "Light from the left", "Backlit bars", "Wave of light", "A glow under each", "Silk", "Glimmer with underglow", "Corners", "Dust behind the bars", "Eclipse", "Rays behind the bars", "Twinkles", "Aurora", "Echoes", "Rays with dust", "Sparkles", "Dust from the numbers", "Comets", "Light trails", "Through the names" }; }
bool standsBehindTheBox (int l) { return l == roundOnce || l == barGlow || l == breathing || l == halo || l == cornersLit || l == barDust || l == eclipse || l == rays || l == twinkles || l == aurora || l == echoes || l == raysAndDust; }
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
    std::map<int, int> order, slot; for (const auto& q : s.goals) if (! order.count (q.band)) { const int m = (int) order.size(); order[q.band] = m; } int n = 0;
    for (auto& q : s.goals)
    {
        const int b = order[q.band], i = slot[q.band]++;
        switch (kind)
        {
 case fireworks: q.when = 1.02 + .14 * b + .07 * i; break; case branches: q.when = .92 + .05 * n; break;
 case stardust: q.when = .98 + .05 * n; break;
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
    const auto edges = [&] (float al) { const float h = r.getHeight() * eased (a, 0, .30); for (float x : { r.getX(), r.getRight() }) { Path p; p.startNewSubPath (x, r.getY()); p.lineTo (x, r.getY() + h); neon (g, p, k, al * l, 1.4f * K); } };
    switch (kind)
    {
        case flying: break;
        case sparks: wash (true, .22f); break;
        case fireworks: wash (false, .26f); break;
        case cells: { Path p = ringPart (r, 9 * K, .0f, eased (a, 0, .7)); neon (g, p, k, .55f * l, 1.3f * K); wash (true, .08f); break; }
        case branches: edges (.8f); wash (true, .10f); break;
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
        case fireworks: { fillRow (g, r, k, .10f * l, K); letters (g, q, whiter (k, .3f), l); for (int i = 0; i < 16; ++i) { const double at = rnd (n, i, 5) * 1.3, e = (a - at) / .34; if (e < 0 || e > 1) continue; twinkle (g, { r.getX() + r.getWidth() * rnd (n, i, 6), r.getY() + r.getHeight() * rnd (n, i, 7) }, (3 + 4 * rnd (n, i, 8)) * K, k, std::sin (pi * (float) e)); } break; }   // glitter
        case branches: { const float u = eased (a, 0, .45); neon (g, ringPart (r, c, 0, u), k, .9f * l, 1.5f * K); if (u < 1) dot (g, ring (r, c, u), 3 * K, white_, 1); fillRow (g, r, k, .13f * l * u, K); letters (g, q, whiter (k, .3f), l * u); break; }   // the branch goes on round it
        case stardust: { for (int i = 0; i < 44; ++i) { const float tw = .5f + .5f * std::sin ((float) a * (5 + 5 * rnd (n, i, 1)) + 6 * rnd (n, i, 2)); const P y = ring (r, c, ((float) i + .6f * rnd (n, i, 3)) / 44) + P (rnd (n, i, 4) - .5f, rnd (n, i, 5) - .5f) * (3 + 9 * (float) a) * K; if (i % 7 == 0) twinkle (g, y, 5 * K, k, l * tw); else dot (g, y, (.8f + .9f * rnd (n, i, 6)) * K, i % 3 ? whiter (k, .35f) : white_, l * (.35f + .65f * tw)); } letters (g, q, whiter (k, .45f), l); break; }   // its outline is made of dust that drifts off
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
    
    if (kind == fireworks) { int i = 0; for (const auto& one_ : per) { const int band = one_.first; const auto& all = one_.second; const C k = triad::ui::bandColour (band); const auto* b = [&] () -> const Area* { for (const auto& q : s.bands) if (q.band == band) return &q; return nullptr; }(); if (b == nullptr) continue; const double from = .04 + .14 * i, at = from + .46; const P top (b->r.getCentreX(), b->r.getY() - 78 * K); const auto up = [&] (float u) { return bent (me, { (me.x + top.x) * .5f, me.y - 14 * K }, top, u); };
          if (t > from && t < at) for (int j = 12; j >= 0; --j) { const float u = unit ((t - from) / .46 - j * .02), e = 1 - (1 - u) * (1 - u); if (u <= 0) continue; if (j == 0) softLight (g, up (e), 15 * K, k, .7f); dot (g, up (e), (3.6f - .22f * (float) j) * K, j ? whiter (k, .2f) : white_, j ? .5f - .035f * (float) j : 1); }
          if (const double a = t - at; a > 0 && a < 1.5) { softLight (g, top, 90 * K, whiter (k, .3f), .7f * (float) std::exp (-a * 9)); for (int j = 0; j < 54; ++j) { const float w = tau * ((float) j + rnd (band, j, 1)) / 54, v = (150 + 190 * rnd (band, j, 2)) * K, life = .8f + .6f * rnd (band, j, 3); const auto pos = [&] (double q) { const float h = (float) ((1 - std::exp (-3.4 * q)) / 3.4); return top + P (std::cos (w) * v * h, std::sin (w) * v * h + 70 * K * (float) (q * q)); }; if (a > life) continue; const float al = (float) (1 - a / life); Path tail; tail.startNewSubPath (pos (juce::jmax (0.0, a - .09))); tail.lineTo (pos (a)); g.setColour ((j % 4 ? k : white_).withAlpha (al)); g.strokePath (tail, St (1.9f * K, St::curved, St::rounded)); }
              for (const auto* q : all) for (int j = 0; j < 6; ++j) { const float e = (float) ((a - .03 * j) / (q->when - at)); if (e <= 0 || e >= 1) continue; const P z (q->r.getX() + q->r.getWidth() * (.1f + .16f * (float) j), q->r.getCentreY()); twinkle (g, bent (top, { (top.x + z.x) * .5f + (rnd (j, 4) - .5f) * 90 * K, top.y + 10 * K }, z, e * e), 5.5f * K, k, 1); } } ++i; } }
    if (kind == branches) { const float gone = (float) (1 - eased (t, 1.6, 2.4)); if (gone > .01f) { float mx = 0; for (const auto& q : s.goals) mx += aim (q).x; mx /= (float) s.goals.size(); const float hy = s.goals.front().r.getY() - me.y; const P fork ((me.x + 2 * mx) / 3, me.y + hy * .55f); const auto line = [&] (P a, P b, P c, float q, C k, float w) { if (q < .01f) return a; Path p; p.startNewSubPath (a); for (int i = 1; i <= 26; ++i) p.lineTo (bent (a, b, c, q * (float) i / 26)); neon (g, p, k, .9f * gone, w * K); return bent (a, b, c, q); };
          const float q1 = eased (t, .04, .34), q2 = eased (t, .30, .64); const P tip = line (me.translated (0, 8 * K), { me.x - 30 * K, me.y + hy * .32f }, fork, q1, white_, 2.2f); if (q2 <= 0) dot (g, tip, 5 * K, white_, gone); else { dot (g, fork, 4 * K, white_, gone); for (const auto& one_ : per) { const int band = one_.first; const auto& all = one_.second; const C k = triad::ui::bandColour (band); const P head (all[0]->r.getX() + 2 * K, all[0]->r.getY() - 34 * K), z = line (fork, { fork.x + (head.x - fork.x) * .25f, me.y + hy * .82f }, head, q2, k, 2.0f); if (q2 < 1) dot (g, z, 4.6f * K, white_, gone); else { dot (g, head, 3.6f * K, whiter (k, .4f), gone); for (const auto* q : all) { const P e = ring (q->r.reduced (2 * K, 3 * K), 8 * K, 0); line (head, { q->r.getX() - 14 * K, (head.y + e.y) * .5f }, e, eased (t, .62, q->when), k, 1.7f); } } } } } }
    
    if (kind == cells)   // one cell, one for each band, one for each plug-in
    {
        const auto cell = [&] (P z, float r, C k, float al) { softLight (g, z, r * 1.9f, k, .35f * al); g.setColour (k.withAlpha (.24f * al)); g.fillEllipse (R (2 * r, 2 * r).withCentre (z)); g.setColour (whiter (k, .25f).withAlpha (al)); g.drawEllipse (R (2 * r, 2 * r).withCentre (z), 1.7f * K); dot (g, z, r * .32f, white_, al); };
        const auto pairs = [&] (P from, const std::vector<std::pair<P, C>>& to_, float u, float r0, float r1) { for (const auto& [z, k] : to_) { const P y = from + (z - from) * u; const float apart = y.getDistanceFrom (from), r = r0 + (r1 - r0) * u; if (apart > 1 && apart < 2.6f * r) { const float neck = r * (1 - apart / (2.6f * r)); P n ((y - from).y, -(y - from).x); n = n / juce::jmax (.01f, n.getDistanceFromOrigin()) * neck; Path p; p.startNewSubPath (from + n); p.lineTo (y + n); p.lineTo (y - n); p.lineTo (from - n); p.closeSubPath(); g.setColour (k.withAlpha (.30f)); g.fillPath (p); } cell (y, r, lamp.interpolatedWith (k, u), 1); } };
        float mx = 0; for (const auto& q : s.goals) mx += aim (q).x; mx /= (float) s.goals.size(); const float hy = s.goals.front().r.getY() - me.y; const P one ((me.x + mx) * .5f, me.y + hy * .42f); const float a = eased (t, .02, .32), b = eased (t, .32, .66), c = eased (t, .66, 1.0); std::vector<std::pair<P, C>> heads; for (const auto& [band, all] : per) heads.push_back ({ P (aim (*all[0]).x, all[0]->r.getY() - 44 * K), triad::ui::bandColour (band) });
        if (b <= 0) cell (bent (me, { me.x - 10 * K, one.y }, one, a), (6 + 12 * a) * K, lamp, 1); else if (c <= 0) pairs (one, heads, b, 18 * K, 14 * K); else { int i = 0; for (const auto& one_ : per) { const int band = one_.first; const auto& all = one_.second; std::vector<std::pair<P, C>> ends; for (const auto* q : all) if (t < q->when) ends.push_back ({ aim (*q), triad::ui::bandColour (band) }); pairs (heads[(size_t) i].first, ends, (float) unit (c), 14 * K, 10 * K); ++i; } }
    }
    int n = 0; for (const auto& q : s.goals)
    {
        ++n; const P to_ = aim (q); const C k = triad::ui::bandColour (q.band); const double u = (t - .10) / (q.when - .10);
        if (kind == flying || kind == sparks) { if (u > 0 && u < 1.1) for (int i = 13; i >= 0; --i) { const float e = smooth ((float) (u - i * .022)), al = (i ? .32f * (1 - (float) i / 14) : 1.0f) * unit ((1.1 - u) * 7); const P z = way (s, me, to_, e); const C o = kind == flying ? lamp : lamp.interpolatedWith (k, smooth ((e - .25f) * 1.6f)); if (i == 0) softLight (g, z, 18 * K, o, .55f * al); dot (g, z, 5.4f * (1 - .06f * (float) i) * K, i ? o : kind == flying ? white_ : whiter (o, .55f), al); }
            if (kind == sparks) for (int i = 0; i < 16; ++i) { const double born = .12 + (q.when - .12) * i / 16; const float a = (float) (t - born), life = .45f + .25f * rnd (n, i, 1); if (a < 0 || a > life) continue; const P z = way (s, me, to_, smooth ((float) ((born - .10) / (q.when - .10)))) + P ((rnd (n, i, 2) - .5f) * 60 * a, 70 * a * a + (rnd (n, i, 3) - .6f) * 40 * a) * K; dot (g, z, 1.5f * K, whiter (k, .5f), 1 - a / life); } }
        
        if (kind == stardust) for (int j = 0; j < 44; ++j) { const double from = .02 + .30 * rnd (n, j, 7), e = (t - from) / (q.when + .10 * rnd (n, j, 8) - from); if (e <= 0 || t > q.when) continue; const float x = smooth ((float) e); const P end_ = ring (q.r.reduced (2 * K, 3 * K), 8 * K, ((float) j + .6f * rnd (n, j, 3)) / 44), mid_ ((me.x + to_.x) * .5f + (rnd (n, j, 9) - .35f) * 330 * K, (me.y + to_.y) * .5f + (rnd (n, j, 10) - .5f) * 210 * K); const P z = bent (me, mid_, end_, x) + P (std::sin ((float) t * 9 + (float) j), std::cos ((float) t * 8 + (float) j)) * (5 * (1 - x) * K); const float tw = .55f + .45f * std::sin ((float) t * 14 + (float) j * 2); if (j % 7 == 0) twinkle (g, z, 5.5f * K, k, tw); else dot (g, z, (.9f + .9f * rnd (n, j, 6)) * K, j % 3 ? lamp.interpolatedWith (whiter (k, .35f), x) : white_, tw); }
        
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
        q.when = kind == underglow ? .16 + .07 * b : kind == embers ? .20 + .08 * b : kind == glimmer ? .14 + .16 * b + .10 * i : kind == softBranches ? 1.02 + .05 * n : kind == dividing ? .98 + .04 * n : kind == orbit ? .60 + .07 * n : kind == constellation ? .92 + .06 * n : .62 + .08 * n; ++n;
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
void sprinkled (G& g, P z, C k, double a, int seed, int many, float speed, float fall, double life, float K) { if (a < 0) return; for (int i = 0; i < many; ++i) { const double e = a / (life * (.6 + .4 * rnd (seed, i, 1))); if (e > 1) continue; const float w = tau * ((float) i + rnd (seed, i, 2)) / (float) many, v = speed * (.45f + .55f * rnd (seed, i, 3)) * K, u = (float) a, drag = (1 - std::exp (-4 * u)) / 4; dot (g, z + P (std::cos (w) * v * drag * 1.4f, std::sin (w) * v * drag + fall * K * u * u), (1.7f - 1.1f * (float) e) * K, rnd (seed, i, 4) > .5f ? juce::Colours::white : whiter (k, .3f), (float) (1 - e)); } }
void laterLights (G& g, const Scene& s, int kind, double t)
{
    if (kind < underglow) { flyingLights (g, s, kind, t); return; } if (t < 0 || t > 6 || s.goals.empty()) return; const float K = s.k; const P me = s.me; const C white_ = juce::Colours::white, lamp = s.lamp; G::ScopedSaveState keep (g); g.reduceClipRegion (s.room.toNearestInt());
    const auto column = [&] (const Area& b) { return ! b.box.isEmpty() ? b.box.reduced (2 * K, 1.5f * K) : ! b.floor.isEmpty() ? b.floor : R (b.r.getX() - 4 * K, b.r.getY() - 34 * K, b.r.getWidth() + 8 * K, 146 * K); }; const auto row = [&] (const Goal& q) { return q.r.reduced (2 * K, 3 * K); };
    std::map<int, std::vector<const Goal*>> per; for (const auto& q : s.goals) per[q.band].push_back (&q);
    // ---- under the bands
    for (const auto& b : s.bands) if (b.when < 1.0e5) { const double a = t - b.when; if (a < 0) continue; const C k = triad::ui::bandColour (b.band);
        if (kind == underglow) floorGlow (g, column (b), k, inOut (a, .45, 1.0, 1.3) * (1 + .10f * std::sin ((float) a * 5)), K); if (kind == glowLights) floorGlow (g, column (b), k, inOut (a, .22, .5, 1.3), K); if (kind == embers) floorGlow (g, column (b), k, .55f * inOut (a, .3, 1.1, 1.0), K);
        if (kind == embers) { const R c = column (b); for (int j = 0; j < 46; ++j) { const double born = b.when + 1.25 * rnd (b.band, j, 1), life = 1.0 + .7 * rnd (b.band, j, 2), e = (t - born) / life; if (e <= 0 || e >= 1) continue; const float x = c.getX() + c.getWidth() * (.05f + .90f * rnd (b.band, j, 3)) + 7 * K * std::sin ((float) t * (3 + 2 * rnd (b.band, j, 4)) + (float) j), y = c.getBottom() - (float) e * c.getHeight() * (.55f + .40f * rnd (b.band, j, 5)); const float al = (float) (juce::jmin (1.0, e * 7) * (1 - e)) * (.65f + .35f * std::sin ((float) t * 13 + (float) j * 2)); dot (g, { x, y }, (.9f + 1.0f * rnd (b.band, j, 6)) * K, j % 4 ? whiter (k, .35f) : white_, 1.25f * al); } } }
    // ---- one way that becomes many
    if (kind == softBranches || kind == dividing || kind == constellation)
    {
        float mx = 0; for (const auto& q : s.goals) mx += aim (q).x; mx /= (float) s.goals.size(); const float hy = s.goals.front().r.getY() - me.y; const P one ((1.15f * me.x + mx) / 2.15f, me.y + hy * .42f);
        if (kind == constellation)   // stars with a fine line from one to the next, and round the plug-in
        {
            for (const auto& one_ : per) { const int band = one_.first; const auto& all = one_.second; const C k = triad::ui::bandColour (band); std::vector<P> v { me.translated (0, 9 * K) }; const P e = row (*all[0]).getTopLeft(); for (int i = 1; i <= 4; ++i) { const float u = (float) i / 5; v.push_back (me + (e - me) * u + P ((rnd (band, i, 1) - .5f) * 120, (rnd (band, i, 2) - .5f) * 74) * K); } for (const auto* q : all) { const R r = row (*q); for (const P z : { r.getTopLeft(), r.getTopRight(), r.getBottomRight(), r.getBottomLeft() }) v.push_back (z); v.push_back (r.getTopLeft()); }
                const auto when = [&] (int i) { return i <= 4 ? .06 + .15 * i : all[0]->when + .11 * (i - 5); }; const float last_ = (float) when ((int) v.size() - 1); for (int i = 0; i + 1 < (int) v.size(); ++i) { const float u = eased (t, when (i), when (i + 1)), gone = 1 - (i < 4 ? eased (t, when (i + 1) + .45, when (i + 1) + 1.1) : eased (t, last_ + .8, last_ + 1.7)); if (u <= 0 || gone < .01f || (i >= 5 && (i - 4) % 5 == 0)) continue; g.setColour (lamp.interpolatedWith (k, juce::jmin (1.0f, (float) i / 4)).withAlpha (.55f * gone)); g.drawLine ({ v[(size_t) i], v[(size_t) i] + (v[(size_t) i + 1] - v[(size_t) i]) * u }, .9f * K); }
                for (int i = 1; i < (int) v.size(); ++i) { const double a = t - when (i); const float gone = 1 - (i <= 4 ? eased (a, .55, 1.2) : eased (t, last_ + .9, last_ + 1.8)); if (a < 0 || gone < .01f) continue; twinkle (g, v[(size_t) i], (i <= 4 ? 4.6f : 3.6f) * K * (1 + .9f * (float) std::exp (-a * 6)), k, gone * (.75f + .25f * std::sin ((float) t * 7 + (float) i * 2))); } }
        }
        else
        {
            // Ways: from, over, to, start, end. The light goes along them; behind it they fade.
            struct Way { P a, b, c; double from, to; C k; }; std::vector<Way> ways { { me.translated (0, 6 * K), { me.x - 16 * K, me.y + hy * .27f }, one, .03, .34, lamp } }; const double mid1 = .64;
            for (const auto& one_ : per) { const int band = one_.first; const auto& all = one_.second; const C k = triad::ui::bandColour (band); const P head (all[0]->r.getX() + all[0]->r.getWidth() * .34f, all[0]->r.getY() - 58 * K), b1 (one.x + (head.x - one.x) * .55f, one.y + (head.y - one.y) * .48f); ways.push_back ({ one, b1, head, .34, mid1, k }); for (const auto* q : all) { const P e = kind == softBranches ? P (q->r.getX() + 4 * K, q->r.getCentreY()) : aim (*q); const P d_ = head - b1; const float far_ = d_.getDistanceFromOrigin(); ways.push_back ({ head, head + d_ * (juce::jmin (far_, .62f * head.getDistanceFrom (e)) / juce::jmax (1.0f, far_)), e, mid1, q->when, k }); } }
            int w = 0; for (const auto& y : ways) { ++w; const float u = unit ((t - y.from) / (y.to - y.from)), e = y.from < .1 ? u * u * (2 - u) : u; if (t < y.from) continue;
                if (kind == softBranches) { const float len = y.a.getDistanceFrom (y.c); const int m = juce::jmax (4, (int) (len / (6.5f * K))); for (int i = 0; i < m; ++i) { const float x = (float) i / (float) m; if (x > e) break; const double passed = y.from + (y.to - y.from) * x, age = t - passed; const float al = (float) std::exp (-age * 1.55); if (al < .03f) continue; const P z = bent (y.a, y.b, y.c, x) + P (std::sin (x * 19 + (float) w), std::cos (x * 17 + (float) w * 2)) * (1.3f * K); dot (g, z, (1.0f + .9f * al) * K, whiter (y.k, .55f * al), al); if (i % 9 == 4) { const float out_ = eased (age, .05, .40); const P no = P (std::cos ((float) i * 2.4f), std::sin ((float) i * 2.4f)) * (17 * K * out_); for (int j = 1; j <= 3; ++j) dot (g, z + no * ((float) j / 3), .9f * K, whiter (y.k, .3f), .75f * al * out_); dot (g, z + no, 1.7f * K, y.k, al * out_); } } }
                if (u < 1) { if (kind == dividing) for (int i = 12; i >= 1; --i) { const float x = e - (float) i * .03f; if (x > 0) dot (g, bent (y.a, y.b, y.c, x), 4.6f * (1 - .065f * (float) i) * K, y.k, .34f * (1 - (float) i / 13)); } const P z = bent (y.a, y.b, y.c, e); softLight (g, z, 14 * K, y.k, .50f); dot (g, z, (kind == dividing ? (w == 1 ? 6.0f : 4.8f) : 3.2f) * K, white_, 1); }
                if (kind == dividing && w <= 1 + (int) per.size()) { const double a = t - y.to; sprinkled (g, y.c, y.k, a, w, 12, 110, 60, .55, K); if (a > 0 && a < .4) { const float q = (float) (a / .4); g.setColour (whiter (y.k, .3f).withAlpha (.7f * (1 - q))); g.drawEllipse (R (2 * (6 + 20 * q) * K, 2 * (6 + 20 * q) * K).withCentre (y.c), 1.2f * K); } } }
        }
    }
    // ---- to each plug-in, and there
    int n = 0; for (const auto& q : s.goals)
    {
        ++n; const R r = row (q); const float c = 8 * K; const P to_ = aim (q); const C k = triad::ui::bandColour (q.band); const double u = (t - .10) / (q.when - .10), a = t - q.when; const float l = a < 0 ? 0 : (float) std::exp (-a * 1.35), in = eased (a, 0, .25);
        const auto frame = [&] (float al) { if (al > .02f) ink::drawFrame (g, r, k.withAlpha (juce::jmin (1.0f, al)), c, 1.7f * K); };
        switch (kind)
        {
            case underglow: letters (g, q, whiter (k, .35f), .85f * inOut (a, .45, .8, 1.2)); break;
            case glowLights: if (u > 0 && u < 1.1) for (int i = 13; i >= 0; --i) { const float e = smooth ((float) (u - i * .022)), al = (i ? .32f * (1 - (float) i / 14) : 1.0f) * unit ((1.1 - u) * 7); const P z = way (s, me, to_, e); const C o = lamp.interpolatedWith (k, smooth ((e - .25f) * 1.6f)); if (i == 0) softLight (g, z, 15 * K, o, .5f * al); dot (g, z, 5.0f * (1 - .06f * (float) i) * K, i ? o : white_, al); } frame (l); letters (g, q, whiter (k, .4f), l); break;
            case softBranches: { const float on_ = eased (a, 0, .55); for (int i = 0; i < 64; ++i) { const float x = (float) i / 64, d_ = x < .5f ? x * 2 : (1 - x) * 2; if (d_ > on_) continue; const float tw = .7f + .3f * std::sin ((float) t * 6 + (float) i); dot (g, ring (r, c, x), 1.15f * K, i % 5 ? whiter (k, .25f) : white_, l * tw); } letters (g, q, whiter (k, .35f), l * in); break; }
            case dividing: frame (l); sprinkled (g, to_, k, a, n + 20, 14, 130, 80, .8, K); letters (g, q, whiter (k, .4f), l); break;
            case embers: letters (g, q, whiter (k, .35f), .9f * inOut (a - .15, .5, .7, 1.2)); break;
            case orbit:   // three small lights go round it, closer each time, and sink into it
                for (int j = 0; j < 3; ++j) { const auto round = [&] (double q_) { const float x = (float) juce::jlimit (0.0, 1.0, q_ / 1.45), near_ = 1 - .94f * x * x, w = (float) q_ * 7.2f + tau * (float) j / 3 + pi; return std::pair<P, float> { r.getCentre() + P (std::cos (w) * (r.getWidth() * .5f + 9 * K) * near_, std::sin (w) * (r.getHeight() * .5f + 8 * K) * near_), std::sin (w) }; };
                    if (u > 0 && a < 0) { const P e0 = round (0).first; for (int i = 9; i >= 0; --i) { const float e = smooth ((float) (u - i * .024 - j * .05)); if (e <= 0) continue; dot (g, way (s, me, e0, e), (3.4f - .22f * (float) i) * K, i ? lamp.interpolatedWith (k, e) : white_, i ? .36f * (1 - (float) i / 10) : 1); } }
                    if (a >= 0 && a < 1.5) for (int i = 14; i >= 0; --i) { const double q_ = a - i * .018; if (q_ < 0) continue; const auto [z, deep] = round (q_); const float al = (i ? .40f * (1 - (float) i / 15) : 1.0f) * (deep < 0 ? .45f : 1) * (1 - eased (a, 1.2, 1.5)); if (i == 0) softLight (g, z, 11 * K, k, .5f * al); dot (g, z, (3.2f - .14f * (float) i) * K, i ? k : white_, al); } }
                letters (g, q, whiter (k, .4f), eased (a, .1, 1.3) * (1 - eased (a, 1.6, 2.6))); break;
            case constellation: letters (g, q, whiter (k, .35f), l * eased (a, .2, .7)); break;
            case glimmer:
                for (int j = 0; j < 2; ++j) { const double b = (a - .62 * j) / .60; if (b <= 0 || b >= 1.25) continue; const float x = -.15f + 1.3f * (float) b, al = j ? .55f : 1.0f; lettersSwept (g, q, k, x, .16f, 1.3f * al); const float mx = r.getX() + r.getWidth() * x; juce::ColourGradient z (k.withAlpha (0.0f), mx - 60 * K, 0, k.withAlpha (0.0f), mx + 34 * K, 0, false); z.addColour (.64, whiter (k, .6f).withAlpha (.9f * al)); G::ScopedSaveState o (g); g.reduceClipRegion (r.expanded (1).toNearestInt()); g.setGradientFill (z); g.drawRoundedRectangle (r, c, 1.4f * K); }
                if (const double b = a - .56; b > 0 && b < .6) twinkle (g, { r.getRight() - 5 * K, r.getY() + 1 * K }, 8 * K * std::sin (pi * (float) (b / .6)), k, 1); letters (g, q, k, .7f * eased (a, .1, .7) * (1 - eased (a, 1.3, 2.2))); break;
            default: break;
        }
    }
}
float easeOut (double x) { const float u = unit (x); return 1 - (1 - u) * (1 - u); }
double lineAt (const Scene& s, float x) { return .12 + (x - s.room.getX()) / juce::jmax (1.0f, s.room.getWidth()) * 1.25; }
void thread (G& g, float x0, float x1, float y, C k, float tail, float al, float K, float w = 1.5f) { if (std::abs (x1 - x0) < .5f || al < .01f) return; juce::ColourGradient z (k.withAlpha (juce::jmin (1.0f, tail * al)), x0, 0, whiter (k, .55f).withAlpha (juce::jmin (1.0f, al)), x1, 0, false); g.setGradientFill (z); g.fillRect (juce::jmin (x0, x1), y - w * .5f * K, std::abs (x1 - x0), w * K); }
const juce::Image& pill (int w, int h, int len) { static std::map<std::tuple<int, int, int>, juce::Image> all; auto& im = all[{ w, h, len }]; if (! im.isValid()) { im = juce::Image (juce::Image::ARGB, w * 2, h * 2, true, juce::SoftwareImageType()); G g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.setColour (juce::Colours::white); g.fillRoundedRectangle (12, (float) h * .5f - 1, (float) len, 2, 1); } return im; }
void planQuiet (Scene& s, int kind)
{
    if (kind < underline) { planLater (s, kind); return; } if (kind == glimmerGlow) { planLater (s, glimmer); return; }
    std::map<int, int> order, slot; for (const auto& q : s.goals) if (! order.count (q.band)) { const int m = (int) order.size(); order[q.band] = m; } const int bands = (int) order.size();
    for (auto& q : s.goals) { const int b = bands - 1 - order[q.band], i = slot[q.band]++; q.when = kind == breathing ? .12 : kind == glowWave ? lineAt (s, q.r.getX()) + .20 * i : kind == barGlow || kind == silk || kind == ownFloor || kind == halo ? .12 + .20 * b + .14 * i : .12 + .15 * b + .11 * i; }
    for (auto& b : s.bands) { b.when = 1.0e6; for (const auto& q : s.goals) if (q.band == b.band) b.when = juce::jmin (b.when, q.when); }
}
void behindBar (G& g, R r, C k, float al, float K) { if (al < .005f) return; static std::map<std::pair<int, int>, juce::Image> made; const int iw = juce::roundToInt (r.getWidth() * 2), ih = juce::roundToInt (r.getHeight() * 2); auto& im = made[{ iw, ih }]; if (! im.isValid()) { im = juce::Image (juce::Image::ARGB, iw, ih, true, juce::SoftwareImageType()); const juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly); juce::Random rr (5); for (int x = 0; x < iw; ++x) for (int y = 0; y < ih; ++y) { const float u = ((float) x / (float) iw - .40f) / .40f, v = ((float) y / (float) ih - .5f) / .75f, e = std::exp (-.9f * u * u - .8f * v * v); d.setPixelColour (x, y, juce::Colours::white.withAlpha ((juce::uint8) juce::jlimit (0.0f, 255.0f, e * 250.0f + (rr.nextFloat() - .5f) * 9))); } }
    G::ScopedSaveState o (g); Path p; p.addRoundedRectangle (r, 8 * K); g.reduceClipRegion (p); g.setColour (k.withAlpha (juce::jmin (1.0f, al))); g.drawImage (im, r, juce::RectanglePlacement::stretchToFit, true); }
void quietLights (G& g, const Scene& s, int kind, double t)
{
    if (kind < underline) { laterLights (g, s, kind, t); return; } if (t < 0 || t > 6 || s.goals.empty()) return; const float K = s.k; const C white_ = juce::Colours::white; G::ScopedSaveState keep (g); g.reduceClipRegion (s.room.toNearestInt());
    if (kind == glimmerGlow) { for (const auto& b : s.bands) if (b.when < 1.0e5 && t > b.when) floorGlow (g, ! b.floor.isEmpty() ? b.floor : R (b.r.getX() - 4 * K, b.r.getY() - 34 * K, b.r.getWidth() + 8 * K, 146 * K), triad::ui::bandColour (b.band), .62f * inOut (t - b.when, .5, .8, 1.3), K); laterLights (g, s, glimmer, t); return; }
    int n = 0; for (const auto& q : s.goals)
    {
        ++n; const double a = t - q.when; if (a < 0 && kind != glowWave) continue; const R r = q.r.reduced (2 * K, 3 * K); const float c = 8 * K, x0 = r.getX() + 7 * K, x1 = r.getRight() - 7 * K, y = r.getBottom(), w = x1 - x0; const C k = triad::ui::bandColour (q.band), soft_ = whiter (k, .35f); const float gone = 1 - eased (a, 1.05, 2.1);
        const auto fill = [&] (float al) { fillRow (g, r, k, al, K * 1.3f); }; const auto clip = [&] { Path p; p.addRoundedRectangle (r, c); g.reduceClipRegion (p); };
        switch (kind)
        {
            case underline: { const float e = easeOut (a / .60); thread (g, x0, x0 + w * e, y, k, .55f, gone, K); if (a < .62) lettersSwept (g, q, k, e, .20f, 1.1f); letters (g, q, soft_, .75f * eased (a, .25, .7) * gone); break; }
            case reading: { const float e = unit (a / .85), x = r.getX() + r.getWidth() * smooth (e); if (e < 1) { const float al = std::sin (pi * juce::jlimit (.04f, .96f, e)); G::ScopedSaveState o (g); clip(); g.setGradientFill (juce::ColourGradient (k.withAlpha (0.0f), x - 46 * K, 0, k.withAlpha (.26f * al), x, 0, false)); g.fillRect (x - 46 * K, r.getY(), 46 * K, r.getHeight()); g.setColour (whiter (k, .6f).withAlpha (al)); g.fillRect (x - .7f * K, r.getY() + 3 * K, 1.4f * K, r.getHeight() - 6 * K); } if (e < 1) lettersSwept (g, q, k, smooth (e), .16f, 1.2f); letters (g, q, soft_, .7f * eased (a, .4, .95) * gone); break; }
            case roundOnce: { const float head = smooth (unit (a / 1.25)) * 1.02f, al = 1 - eased (a, 1.12, 1.45); for (int i = 0; i < 40; ++i) { const float u1 = head - .30f * (float) i / 40, u0 = head - .30f * (float) (i + 1) / 40; if (u1 <= 0) break; const float f = 1 - (float) i / 40; g.setColour (k.interpolatedWith (white_, f * f * .75f).withAlpha (f * f * al)); g.drawLine ({ ring (r, c, juce::jmax (0.0f, u0)), ring (r, c, u1) }, (.7f + 1.0f * f) * K); } g.setColour (k.withAlpha (.35f * eased (a, .9, 1.2) * (1 - eased (a, 1.3, 2.2)))); g.drawRoundedRectangle (r, c, 1.0f * K); letters (g, q, soft_, .75f * eased (a, .3, .9) * (1 - eased (a, 1.3, 2.2))); break; }
            case twoLines: { const float e = easeOut (a / .75); thread (g, x0, x0 + w * e, y, k, .25f, gone, K, 1.3f); thread (g, x1, x1 - w * e, r.getY(), k, .25f, gone, K, 1.3f); letters (g, q, soft_, .8f * eased (a, .2, .7) * gone); break; }
            case openLine: { const float e = easeOut (a / .65), m = (x0 + x1) * .5f; thread (g, m, m - w * .5f * e, y, k, .75f, gone, K); thread (g, m, m + w * .5f * e, y, k, .75f, gone, K); letters (g, q, soft_, .8f * eased (a, .1, .7) * gone); break; }
            case barGlow: { const float e = inOut (a, .55, .45, 1.1); behindBar (g, r, k, .32f * e, K); letters (g, q, soft_, .8f * e); break; }
            case breathing: { const float e = a < 2.4 ? (float) (.5 - .5 * std::cos (tau * a / 1.2)) : 0.0f; fill ((a < 1.2 ? .20f : .12f) * e); g.setColour (k.withAlpha (.30f * e)); g.drawRoundedRectangle (r, c, 1.0f * K); letters (g, q, soft_, .85f * e); break; }
            case edgeLight: { const float e = inOut (a, .35, .55, 1.1), into = r.getWidth() * (.25f + .45f * eased (a, 0, .9)); { G::ScopedSaveState o (g); clip(); g.setGradientFill (juce::ColourGradient (k.withAlpha (.36f * e), r.getX(), 0, k.withAlpha (0.0f), r.getX() + into, 0, false)); g.fillRect (r); } g.setColour (whiter (k, .5f).withAlpha (e)); const float h = (r.getHeight() - 8 * K) * eased (a, 0, .3); g.fillRoundedRectangle (r.getX() - .4f * K, r.getCentreY() - h * .5f, 2.0f * K, h, 1.0f * K); letters (g, q, soft_, .75f * e); break; }
            case halo: { const float e = inOut (a, .50, .45, 1.2); for (int i = 0; i < 11; ++i) { g.setColour (k.withAlpha (.24f * e * std::exp (-(float) i * .34f))); g.drawRoundedRectangle (r.expanded ((float) i * 1.0f * K), c + (float) i * K, 1.5f * K); } g.setColour (whiter (k, .25f).withAlpha (.55f * e)); g.drawRoundedRectangle (r, c, .9f * K); letters (g, q, soft_, .6f * e); break; }
            case glowWave: { const float x = s.room.getX() - 130 * K + (s.room.getWidth() + 260 * K) * (float) ((t - .05 - (q.when - lineAt (s, q.r.getX()))) / 1.7), wide = 105 * K; if (x + 3 * wide < r.getX() || x - 3 * wide > r.getRight()) break; const auto at_ = [&] (float z) { const float u = (z - x) / wide; return std::exp (-u * u); }; juce::ColourGradient z (k.withAlpha (.34f * at_ (r.getX())), r.getX(), 0, k.withAlpha (.34f * at_ (r.getRight())), r.getRight(), 0, false); for (int i = 1; i < 10; ++i) { const float u = (float) i / 10; z.addColour (u, k.withAlpha (.34f * at_ (r.getX() + r.getWidth() * u))); } g.setGradientFill (z); g.fillRoundedRectangle (r, c); if (q.text.isValid()) { const auto& im = inkedLetters (q, [&] (float u) { return soft_.withAlpha (juce::jlimit (0.0f, 1.0f, at_ (q.r.getX() + q.r.getWidth() * u))).getPixelARGB(); }, 0, 1); g.setOpacity (1.0f); g.drawImage (im, q.r, juce::RectanglePlacement::stretchToFit); } break; }
            case ownFloor: { const float e = inOut (a, .45, .55, 1.2); floorGlow (g, r.expanded (0, 1 * K), k, 1.0f * e, K * .55f); letters (g, q, soft_, .75f * e); break; }
            case silk: { const float x = r.getX() + r.getWidth() * (-.45f + 1.9f * (float) (a / 1.7)), wide = r.getWidth() * .42f; if (a < 1.8) { G::ScopedSaveState o (g); clip(); juce::ColourGradient z (k.withAlpha (0.0f), x - wide, r.getBottom(), k.withAlpha (0.0f), x + wide, r.getY(), false); for (int i = 1; i < 8; ++i) { const float u = (float) i / 8; z.addColour (u, k.interpolatedWith (white_, .15f).withAlpha (.30f * std::pow (std::sin (pi * u), 2.0f))); } g.setGradientFill (z); g.fillRect (r); lettersSwept (g, q, k, -.45f + 1.9f * (float) (a / 1.7), .40f, .9f); } break; }
            case cornersLit: { const float e = inOut (a, .30, .75, 1.0); ink::drawFrame (g, r, k.withAlpha (.75f * e), c, 1.5f * K); const P at_[] { r.getTopLeft(), r.getTopRight(), r.getBottomRight(), r.getBottomLeft() }; for (int i = 0; i < 4; ++i) if (const double b = (a - .10 - .16 * i) / .50; b > 0 && b < 1) twinkle (g, at_[i] + (r.getCentre() - at_[i]) * (.012f), 7.5f * K * std::sin (pi * (float) b), k, std::sin (pi * (float) b)); letters (g, q, soft_, .65f * e); break; }
            case barDust: { const float e = inOut (a, .5, .6, 1.2); behindBar (g, r, k, .17f * e, K); for (int i = 0; i < 26; ++i) { const double born = .9 * rnd (n, i, 1), life = .9 + .6 * rnd (n, i, 2), b = (a - born) / life; if (b <= 0 || b >= 1) continue; const bool up = rnd (n, i, 3) > .42f; const float bx = r.getX() + r.getWidth() * (.03f + .94f * rnd (n, i, 4)) + 4 * K * std::sin ((float) t * 3 + (float) i), by = up ? r.getY() - 13 * K * (float) b : r.getBottom() + 11 * K * (float) b; dot (g, { bx, by }, (.75f + .7f * rnd (n, i, 5)) * K, i % 4 ? soft_ : white_, std::sin (pi * (float) b) * (.6f + .4f * std::sin ((float) t * 10 + (float) i))); } letters (g, q, soft_, .75f * e); break; }
            default: break;
        }
    }
}// Light of a strength given for each point (from the area's top left, in the window's points): color where it is faint, nearly white where it is strong.
template <typename F> void light (G& g, R area, C k, float white_, const F& how, float scale = 1.0f)
{
    const int w = juce::roundToInt (area.getWidth() * scale), h = juce::roundToInt (area.getHeight() * scale); if (w < 2 || h < 2) return; juce::Image im (juce::Image::ARGB, w, h, true, juce::SoftwareImageType()); { const juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly); const float r0 = k.getFloatRed(), g0 = k.getFloatGreen(), b0 = k.getFloatBlue();
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const float v = how (((float) x + .5f) / scale, ((float) y + .5f) / scale); if (v < .003f) continue; const auto noise = (float) (((juce::uint32) (x * 1973 + y * 9277) * 2654435761u) >> 24) / 255.0f - .5f; const float a = juce::jlimit (0.0f, 1.0f, v + noise * .010f), to = white_ * juce::jlimit (0.0f, 1.0f, v * v * 1.5f); const auto put = [&] (float c) { return (juce::uint8) juce::jlimit (0.0f, 255.0f, (c + (1 - c) * to) * a * 255.0f + .5f); }; reinterpret_cast<juce::PixelARGB*> (d.getPixelPointer (x, y))->setARGB ((juce::uint8) (a * 255.0f + .5f), put (r0), put (g0), put (b0)); } }
    g.setOpacity (1.0f); g.drawImage (im, area, juce::RectanglePlacement::stretchToFit);
}
float bell (float x) { return std::exp (-x * x); }
float edgeOf (float x, float s) { return .5f * (1 + std::erf (x / (s * 1.4142f))); }   // a straight edge, blurred
float slow (double a, double in, double stay, double out) { const auto s = [] (float x) { return x * x * x * (x * (6 * x - 15) + 10); }; return s (unit (a / in)) * (1 - s (unit ((a - in - stay) / out))); }
// Only round the bar: what comes out of it comes from behind.
void roundIt (G& g, R r, float c, float m) { Path p; p.addRectangle (r.expanded (m)); p.addRoundedRectangle (r, c); p.setUsingNonZeroWinding (false); g.reduceClipRegion (p); }
void star (G& g, P z, float r, C k, float al) { if (al < .01f || r < .15f) return; softLight (g, z, 1.7f * r, k, .30f * al); twinkle (g, z, r, whiter (k, .65f), al); }
void fineLights (G& g, const Scene& s, int kind, double t)
{
    if (t < 0 || t > 6) return; const float K = s.k; G::ScopedSaveState keep (g); g.reduceClipRegion (s.room.toNearestInt());
    int n = 0; for (const auto& q : s.goals)
    {
        ++n; const double a = t - q.when; if (a < 0) continue; const R r = q.r.reduced (2 * K, 3 * K); const float c = 8 * K, w = r.getWidth(), h = r.getHeight(), top = r.getY(); const C k = triad::ui::bandColour (q.band), soft_ = whiter (k, .55f); const float e = slow (a, .75, .55, 1.35);
        // The beams stand behind the bar and lean outwards from its middle; they turn very slowly.
        const auto beams = [&] (float strength, float reach) { const float m = 26 * K; const R wide_ = r.expanded (10 * K, m); G::ScopedSaveState o (g); roundIt (g, r, c, m + 14 * K); const float turn = (float) t * .22f + 1.7f * (float) n; light (g, wide_, k, .75f, [=] (float x, float y) { const float X = x - 10 * K, Y = y - m, d_ = Y < 0 ? -Y : Y > h ? (Y - h) * 1.5f : 0.0f, u = (X / w - .5f) / (1 + d_ / (44 * K)); const float side = X < 0 ? -X : X > w ? X - w : 0.0f; if (std::abs (u) > .60f) return 0.0f; const float p = .5f + .5f * std::sin (u * 23 + turn), p2 = .5f + .5f * std::sin (u * 41 - turn * 1.6f + 1), ray = p * p * p * .72f + p2 * p2 * p2 * p2 * .42f; return e * strength * (ray * std::exp (-d_ / (reach * K)) + .10f * std::exp (-d_ / (3.0f * K))) * bell (u / .36f) * std::exp (-side / (2.2f * K)) * (d_ <= 0 ? .25f : 1.0f); }); };
        const auto dust = [&] (int many, float up, float al_) { G::ScopedSaveState o (g); roundIt (g, r, c, 40 * K); for (int i = 0; i < many; ++i) { const double born = 1.2 * rnd (n, i, 1), life = 1.1 + .7 * rnd (n, i, 2), b = (a - born) / life; if (b <= 0 || b >= 1) continue; const float x = r.getX() + w * (.05f + .90f * rnd (n, i, 4)) + 3 * K * std::sin ((float) t * 1.7f + (float) i), y = top + 2 * K - up * K * (.5f + .5f * rnd (n, i, 6)) * (float) b; dot (g, { x, y }, (.55f + .55f * rnd (n, i, 5)) * K, i % 3 ? soft_ : whiter (k, .85f), al_ * std::sin (pi * (float) b) * (.55f + .45f * std::sin ((float) t * 7 + (float) i))); } };
        switch (kind)
        {
            case eclipse:   // the light is behind the bar: one sees it only round its edge
            {
                const float e = slow (a, .85, .30, 1.35), m = 22 * K; const R wide_ = r.expanded (m); { G::ScopedSaveState o (g); Path p; p.addRectangle (wide_.expanded (2)); p.addRoundedRectangle (r, c); p.setUsingNonZeroWinding (false); g.reduceClipRegion (p); const float drift = .36f + .22f * unit (a / 2.6); constexpr float fine_ = 1.0f; const auto edge_ = [&] (float length, float sg) { std::vector<float> v ((size_t) juce::roundToInt ((length + 2 * m) * fine_) + 1); for (size_t i = 0; i < v.size(); ++i) { const float z = ((float) i + .5f) / fine_ - m; v[i] = edgeOf (z, sg) - edgeOf (z - length, sg); } return v; };   // (once for each column and each row, not for every point)
                  const auto x1 = edge_ (w, 1.7f * K), y1 = edge_ (h, 1.7f * K), x2 = edge_ (w, 6.5f * K), y2 = edge_ (h, 6.5f * K); light (g, wide_, k, .80f, [&] (float x, float y) { const auto i = (size_t) (x * fine_), j = (size_t) (y * fine_); const float side = .42f + .58f * bell (((x - m) / w - drift) / .42f); return e * side * (.95f * x1[i] * y1[j] + .55f * x2[i] * y2[j]); }, fine_); }
                letters (g, q, soft_, .45f * e); break;
            }
            case rays: beams (.62f, 11); letters (g, q, soft_, .45f * e); break;
            case twinkles:   // small stars just outside the edge, each once
            {
                { G::ScopedSaveState o (g); roundIt (g, r, c, 30 * K); for (int i = 0; i < 17; ++i) { const double born = 1.5 * rnd (n, i, 1), life = .55 + .45 * rnd (n, i, 2), b = (a - born) / life; if (b <= 0 || b >= 1) continue; const bool up = rnd (n, i, 3) > .30f; const float x = r.getX() + w * (.03f + .94f * rnd (n, i, 4)), y = up ? top - (1 + 8 * rnd (n, i, 5)) * K : r.getBottom() + (1 + 4 * rnd (n, i, 5)) * K, v = std::sin (pi * (float) b); star (g, { x, y - 2 * K * (float) b }, (2.0f + 2.8f * rnd (n, i, 6)) * K * (.4f + .6f * v), k, v); } }
                letters (g, q, soft_, .40f * e); break;
            }
            case aurora:   // a curtain of light stands on the upper edge and sways
            {
                const float m = 30 * K; { G::ScopedSaveState o (g); roundIt (g, r, c, m); const float z = (float) t, f = 2.3f * (float) n; light (g, { r.getX(), top - m, w, m + 2 * K }, k, .55f, [=] (float x, float y) { const float X = x / K, d_ = juce::jmax (0.0f, m - y) / K, u = x / w - .5f; const float fold = .5f + .28f * std::sin (X * .046f + z * .9f + f) + .22f * std::sin (X * .097f - z * 1.3f + f), fine_ = .70f + .18f * std::sin (X * .47f + 3 * std::sin (X * .05f + z * .7f)) + .12f * std::sin (X * .83f - 2.4f * std::sin (X * .031f - z * .5f)); return e * .50f * fold * fine_ * std::exp (-d_ / (3.5f + 9.5f * fold)) * bell (u / .36f); }); }
                letters (g, q, soft_, .45f * e); break;
            }
            case echoes:   // its own outline leaves it, twice, thinner and thinner
            {
                { G::ScopedSaveState o (g); roundIt (g, r, c, 30 * K); for (int j = 0; j < 3; ++j) { const double b = (a - .34 * j) / 1.45; if (b <= 0 || b >= 1) continue; const float d_ = 12 * K * easeOut (b), v = std::pow (1 - (float) b, 1.7f); g.setColour (whiter (k, .45f).withAlpha (.75f * v)); g.drawRoundedRectangle (r.expanded (d_), c + d_ * .8f, (.35f + .75f * v) * K); } }
                letters (g, q, soft_, .45f * e); break;
            }
            case raysAndDust: beams (.46f, 12); dust (24, 24, .95f); letters (g, q, soft_, .45f * e); break;
            default: break;
        }
    }
}
// ---- 0.31.0: the whole box of a band, its number, and the five new ones ----
R boxOf (const Area& b, float K) { return ! b.box.isEmpty() ? b.box : ! b.floor.isEmpty() ? b.floor : b.r.expanded (4 * K); }
void boxLights (G& g, const Scene& s, int kind, double t)
{
    if (t < 0 || t > 6) return; const float K = s.k; G::ScopedSaveState keep (g); g.reduceClipRegion (s.room.toNearestInt()); int n = 0;
    for (const auto& b : s.bands)
    {
        ++n; const double a = t - b.when; if (a < 0 || b.when > 1.0e5) continue; const R r = boxOf (b, K); const float c = 12 * K, w = r.getWidth(), h = r.getHeight(), e = slow (a, .70, .60, 1.35); const C k = triad::ui::bandColour (b.band), white_ = juce::Colours::white; const float fine_ = K < .6f ? 1.0f : .5f;
        const auto dust = [&] (int many, float up, float al_) { for (int i = 0; i < many; ++i) { const double born = 1.3 * rnd (n, i, 1), life = 1.1 + .8 * rnd (n, i, 2), q = (a - born) / life; if (q <= 0 || q >= 1) continue; const float x = r.getX() + w * (.03f + .94f * rnd (n, i, 4)) + 4 * K * std::sin ((float) t * 1.7f + (float) i), y = r.getY() + h * (.12f + .88f * rnd (n, i, 6)) - up * K * (float) q; dot (g, { x, y }, (.65f + .75f * rnd (n, i, 5)) * K, i % 3 ? whiter (k, .45f) : white_, al_ * std::sin (pi * (float) q)); } };
        // The rays come from under the box, fan out through it and stand out over its edges; they turn very slowly.
        const auto beams = [&] (float strength) { const float m = 24 * K; const float turn = (float) t * .22f + 1.7f * (float) n; light (g, r.expanded (m), k, .70f, [=] (float x, float y) { const float X = x - m, Y = y - m, dx = X - w * .5f, dy = h * 1.35f - Y, u = dx / juce::jmax (1.0f, dy), away = std::hypot (juce::jmax (0.0f, -X, X - w), juce::jmax (0.0f, -Y, Y - h)) / K;
            const float p = .5f + .5f * std::sin (u * 21 + turn), p2 = .5f + .5f * std::sin (u * 37 - turn * 1.6f + 1), ray = p * p * p * .72f + p2 * p2 * p2 * p2 * .42f, side = bell (u / .78f); if (away > 0) return e * strength * (ray * 1.15f * std::exp (-away / 10) + .16f * std::exp (-away / 2.6f)) * side; const float high = juce::jlimit (0.0f, 1.0f, 1 - Y / h); return e * strength * (ray * (.30f + .24f * high) + .035f) * side; }, fine_); };
        const auto outline = [&] (float al, float th) { if (al < .01f) return; g.setColour (whiter (k, .25f).withAlpha (juce::jmin (1.0f, al))); g.drawRoundedRectangle (r.reduced (1.5f * K), c, th * K); };
        switch (kind)
        {
            case rays: beams (.95f); break;
            case raysAndDust: beams (.72f); dust (54, 46, .95f); break;
            case barGlow: { const float q = inOut (a, .55, .45, 1.1); behindBar (g, r, k, .38f * q, K); outline (.30f * q, 1.0f); break; }
            case breathing: { const float q = a < 2.4 ? (float) (.5 - .5 * std::cos (tau * a / 1.2)) : 0.0f; g.setColour (k.withAlpha ((a < 1.2 ? .17f : .10f) * q)); g.fillRoundedRectangle (r.reduced (1.5f * K), c); outline (.45f * q, 1.2f); break; }
            case halo: { const float q = inOut (a, .50, .45, 1.2); for (int i = 0; i < 13; ++i) { g.setColour (k.withAlpha (.26f * q * std::exp (-(float) i * .30f))); g.drawRoundedRectangle (r.reduced (1.5f * K).expanded ((float) i * 1.1f * K), c + (float) i * K, 1.6f * K); } outline (.70f * q, 1.1f); behindBar (g, r, k, .10f * q, K); break; }
            case roundOnce: { const R z = r.reduced (1.5f * K); const float head = smooth (unit (a / 1.35)) * 1.02f, al = 1 - eased (a, 1.22, 1.65); for (int i = 0; i < 60; ++i) { const float u1 = head - .26f * (float) i / 60, u0 = head - .26f * (float) (i + 1) / 60; if (u1 <= 0) break; const float f = 1 - (float) i / 60; const juce::Line<float> l { ring (z, c, juce::jmax (0.0f, u0)), ring (z, c, u1) }; g.setColour (k.withAlpha (.22f * f * al)); g.drawLine (l, 6 * K); g.setColour (k.interpolatedWith (white_, f * f * .75f).withAlpha (f * f * al)); g.drawLine (l, (.9f + 1.2f * f) * K); } if (al > .01f && a < 1.4) softLight (g, ring (z, c, juce::jmin (1.0f, head)), 22 * K, k, .8f * al); outline (.40f * eased (a, .9, 1.3) * (1 - eased (a, 1.6, 2.6)), 1.0f); break; }
            case cornersLit: { const float q = inOut (a, .30, .80, 1.1); const R z = r.reduced (1.5f * K); for (int i = 3; i > 0; --i) ink::drawFrame (g, z, k.withAlpha (.12f * q), 24 * K, (2.0f + 3.4f * (float) i) * K); ink::drawFrame (g, z, whiter (k, .45f).withAlpha (q), 24 * K, 2.2f * K); const P at_[] { z.getTopLeft(), z.getTopRight(), z.getBottomRight(), z.getBottomLeft() }; for (int i = 0; i < 4; ++i) if (const double v = (a - .06 - .13 * i) / .60; v > 0 && v < 1) { softLight (g, at_[i], 46 * K, k, .45f * std::sin (pi * (float) v)); star (g, at_[i] + (z.getCentre() - at_[i]) * .012f, 12 * K * std::sin (pi * (float) v), k, std::sin (pi * (float) v)); } break; }
            case barDust: { const float q = inOut (a, .5, .6, 1.2); behindBar (g, r, k, .15f * q, K); dust (76, 34, .95f); break; }
            case eclipse:   // the light is behind the box: one sees it only round its edge
            {
                const float q = slow (a, .85, .30, 1.35), m = 26 * K; const R wide_ = r.expanded (m); G::ScopedSaveState o (g); Path p; p.addRectangle (wide_.expanded (2)); p.addRoundedRectangle (r.reduced (1.5f * K), c); p.setUsingNonZeroWinding (false); g.reduceClipRegion (p); const float drift = .36f + .22f * unit (a / 2.6), step = 1 / fine_; const auto edge_ = [&] (float length, float sg) { std::vector<float> v ((size_t) juce::roundToInt ((length + 2 * m) * fine_) + 2); for (size_t i = 0; i < v.size(); ++i) { const float x = ((float) i + .5f) * step - m; v[i] = edgeOf (x, sg) * (1 - edgeOf (x - length, sg)); } return v; };
                const auto x1 = edge_ (w, 1.9f * K), y1 = edge_ (h, 1.9f * K), x2 = edge_ (w, 8 * K), y2 = edge_ (h, 8 * K); light (g, wide_, k, .80f, [&] (float x, float y) { const auto i = (size_t) (x * fine_), j = (size_t) (y * fine_); const float side = .42f + .58f * bell (((x - m) / w - drift) / .42f); return q * side * (.95f * x1[i] * y1[j] + .55f * x2[i] * y2[j]); }, fine_); break;
            }
            case twinkles: for (int i = 0; i < 52; ++i) { const double born = 1.7 * rnd (n, i, 1), life = .55 + .5 * rnd (n, i, 2), q = (a - born) / life; if (q <= 0 || q >= 1) continue; const float v = std::sin (pi * (float) q); star (g, { r.getX() + w * (.02f + .96f * rnd (n, i, 4)), r.getY() + h * (.03f + .94f * rnd (n, i, 5)) - 3 * K * (float) q }, (2.2f + 3.6f * rnd (n, i, 6)) * K * v, k, .9f * v); } break;
            case aurora:   // a curtain of light hangs through the box and sways
            {
                const float z = (float) t, f = 2.3f * (float) n; light (g, r, k, .50f, [=] (float x, float y) { const float X = x / K * .55f, u = x / w - .5f, down_ = y / h; const float fold = .5f + .28f * std::sin (X * .046f + z * .9f + f) + .22f * std::sin (X * .097f - z * 1.3f + f), thread_ = .70f + .18f * std::sin (X * .47f + 3 * std::sin (X * .05f + z * .7f)) + .12f * std::sin (X * .83f - 2.4f * z); return e * .46f * std::pow (juce::jmax (0.0f, fold), 1.4f) * thread_ * bell (u / .52f) * juce::jmin (1.0f, down_ * 9) * std::exp (-down_ * (1.3f + 1.6f * (1 - fold))); }, fine_); break;
            }
            case echoes: for (int j = 0; j < 3; ++j) { const double q = (a - .34 * j) / 1.45; if (q <= 0 || q >= 1) continue; const float d_ = 16 * K * easeOut (q), v = std::pow (1 - (float) q, 1.7f); g.setColour (whiter (k, .45f).withAlpha (.80f * v)); g.drawRoundedRectangle (r.reduced (1.5f * K).expanded (d_), c + d_ * .8f, (.5f + 1.0f * v) * K); } break;
            default: break;
        }
    }
    // What changed in it: its letters light up, as they did.
    for (const auto& q : s.goals) { const double a = t - q.when; if (a > 0) letters (g, q, whiter (triad::ui::bandColour (q.band), .55f), .75f * slow (a, .35, .55, 1.3)); }
}
// The large number of every band that changed ("I love ... where it lights up all the numbers").
void numbersLit (G& g, const Scene& s, int kind, double t)
{
    const float K = s.k; for (const auto& b : s.bands) { const double a = t - b.when; if (a < 0 || b.when > 1.0e5 || b.number == nullptr || b.number->r.isEmpty()) continue; const float l = eased (a, 0, .09) * (float) std::exp (-1.55 * juce::jmax (0.0, a - .09)); if (l < .01f) continue; const C k = triad::ui::bandColour (b.band); const P z = b.number->r.getCentre(); softLight (g, z, (kind == flying ? 48.0f : 62.0f) * K, k, .60f * l); letters (g, *b.number, whiter (k, .70f), l); }
}
P faderAt (const Goal& q, double a) { const double v = triad::stitch::Motor::place (q.from, q.to, a); return { q.line.getX() + q.line.getWidth() * (float) juce::jlimit (0.0, 1.0, v), q.line.getCentreY() }; }
void newLights (G& g, const Scene& s, int kind, double t)
{
    if (t < 0 || t > 6) return; const float K = s.k; G::ScopedSaveState keep (g); g.reduceClipRegion (s.room.toNearestInt());
    for (const auto& b : s.bands)
    {
        const double a = t - b.when; if (a < 0 || b.when > 1.0e5 || b.number == nullptr) continue; const C k = triad::ui::bandColour (b.band); const R o = b.number->r;
        if (kind == sparkles) for (int i = 0; i < 34; ++i) { const float w = rnd (b.band, i, 1) * tau, sp = 45 + 150 * rnd (b.band, i, 2), life = .55f + .6f * rnd (b.band, i, 3), u = (float) a - .10f * rnd (b.band, i, 5); if (u < 0 || u > life) continue; const float away = sp * (1 - std::exp (-2.6f * u)) / 1.3f * K, al = 1 - u / life; star (g, o.getCentre() + P (std::cos (w) * away, std::sin (w) * away + 40 * K * u * u), (1.6f + 3.6f * rnd (b.band, i, 4)) * K, k, al * (.55f + .45f * std::sin (u * 34 + (float) i))); }
        if (kind == dustOut && b.number->text.isValid())
        {
            const juce::Image::BitmapData px (b.number->text, juce::Image::BitmapData::readOnly); int got = 0; for (int i = 0; i < 2600 && got < 190; ++i)   // grains that start in the number itself
            { const float x = rnd (b.band, i, 11), y = rnd (b.band, i, 12); if (px.getPixelColour (juce::jmin (px.width - 1, (int) (x * (float) px.width)), juce::jmin (px.height - 1, (int) (y * (float) px.height))).getAlpha() < 110) continue; ++got; const float life = 1.0f + 1.1f * rnd (b.band, i, 14), u = (float) a - .16f * rnd (b.band, i, 13); if (u < 0 || u > life) continue; const float h = easeOut (u / life), wob = rnd (b.band, i, 17) * tau; dot (g, { o.getX() + x * o.getWidth() + ((-14 + 80 * rnd (b.band, i, 16)) * h + 7 * std::sin (wob + u * 3.4f) * h) * K, o.getY() + y * o.getHeight() - (26 + 60 * rnd (b.band, i, 15)) * h * K }, (.7f + 1.1f * rnd (b.band, i, 18)) * (1 - .4f * u / life) * K, whiter (k, .40f), .95f * (1 - u / life)); }
        }
    }
    int n = 0; for (const auto& q : s.goals)
    {
        ++n; const double a = t - q.when; const C k = triad::ui::bandColour (q.band); const bool ran = std::abs (q.to - q.from) > .004f; const float fade = a < 0 ? 0.0f : eased (a, 0, .12) * (float) std::exp (-1.6 * a); const P cap = faderAt (q, juce::jmax (0.0, a));
        if (kind != throughNames && a > 0) { letters (g, q, whiter (k, .55f), .85f * fade); softLight (g, q.dot, 20 * K, k, .75f * fade); }
        if (kind == sparkles && a > 0) for (int i = 0; i < 24; ++i) { const float born = ran ? .42f * (float) i / 24 : .05f * rnd (n, i, 6), life = .40f + .5f * rnd (n, i, 1), w = -pi * .5f + 1.9f * (rnd (n, i, 2) - .5f), sp = (30 + 85 * rnd (n, i, 3)) * K, u = (float) a - born; if (u < 0 || u > life) continue; const P z = ran ? faderAt (q, born) : q.dot; star (g, { z.x + sp * std::cos (w) * u, z.y + sp * std::sin (w) * u + 95 * K * u * u }, (1.3f + 2.4f * rnd (n, i, 4)) * K, k, (1 - u / life) * (.6f + .4f * std::sin (u * 40 + (float) i))); }
        if (kind == dustOut && a > 0) for (int i = 0; i < 46; ++i) { const float born = .45f * rnd (n, i, 1), life = .8f + .9f * rnd (n, i, 2), u = (float) a - born, spread = 6 * (rnd (n, i, 6) - .5f) * K, wob = rnd (n, i, 7) * tau; if (u < 0 || u > life) continue; const P z = ran ? faderAt (q, born) : q.dot; const float h = easeOut (u / life); dot (g, { z.x + spread + ((-8 + 34 * rnd (n, i, 4)) * h + 4 * std::sin (wob + u * 4) * h) * K, z.y + spread * .5f - (14 + 34 * rnd (n, i, 3)) * h * K }, (.6f + rnd (n, i, 5)) * K, whiter (k, .35f), .85f * (1 - u / life)); }
        if (kind == comets)
        {
            const float go = (float) ((a + .42) / .42); const P m ((s.me.x + q.dot.x) * .5f + 90 * K * (float) (n % 3 - 1), juce::jmin (s.me.y + 90 * K, q.dot.y - 160 * K)); if (go > 0 && go < 1.35f) for (int i = 0; i < 26; ++i) { const float u = smooth (go) - .018f * (float) i, w = 1 - (float) i / 26; if (u < 0 || (go > 1 && u > .999f)) continue; const P z = bent (s.me, m, q.dot, u); if (i == 0) softLight (g, z, 18 * K, k, .9f); dot (g, z, (.7f + 2.5f * w) * K, whiter (k, .2f + .6f * w), .9f * w * w); }
            if (a > 0) for (int i = 0; i < 16; ++i) { const float w = rnd (n, i, 1) * tau, sp = (40 + 80 * rnd (n, i, 2)) * K, life = .3f + .4f * rnd (n, i, 3); if (a < life) star (g, q.dot + P (std::cos (w), std::sin (w)) * (sp * (float) a), (1.2f + 2.2f * rnd (n, i, 4)) * K, k, 1 - (float) a / life); }
        }
        if (kind == trails && a > 0 && a < 1.7)
        {
            const float al = 1 - (float) (a / 1.7); const P f (q.line.getX() + q.line.getWidth() * q.from, cap.y); softLight (g, cap, 22 * K, k, .8f * al); if (! ran) continue; const bool right = q.to > q.from; const R path = R::leftTopRightBottom (juce::jmin (f.x, cap.x), cap.y - 4 * K, juce::jmax (f.x, cap.x), cap.y + 4 * K); if (path.getWidth() < 1) continue;
            g.setGradientFill (juce::ColourGradient (k.withAlpha (right ? 0.0f : .42f * al), path.getX(), 0, k.withAlpha (right ? .42f * al : 0.0f), path.getRight(), 0, false)); g.fillRoundedRectangle (path.expanded (0, 5 * K), 9 * K); g.setGradientFill (juce::ColourGradient (whiter (k, right ? .1f : .7f).withAlpha ((right ? .10f : .95f) * al), path.getX(), 0, whiter (k, right ? .7f : .1f).withAlpha ((right ? .95f : .10f) * al), path.getRight(), 0, false)); g.fillRoundedRectangle (path.reduced (0, 1.6f * K), 2.4f * K);
        }
        if (kind == throughNames && a > 0 && a < 2.2)
        {
            softLight (g, q.dot, 20 * K, k, .75f * fade); const float e = (float) (a / .80); if (e < 1.3f) { lettersSwept (g, q, k, .06f + .80f * e, .20f, 1.0f); softLight (g, { q.r.getX() + q.r.getWidth() * (.04f + .76f * e), q.r.getY() + q.r.getHeight() * .30f }, 26 * K, k, .45f * std::sin (pi * juce::jlimit (0.0f, 1.0f, e / 1.3f))); }
            if (e < 1) { const float al = std::sin (pi * e), x = q.line.getX() + q.line.getWidth() * e; star (g, { x, q.line.getCentreY() }, 7 * K, k, al); for (int i = 1; i < 22; ++i) if (const float z = x - 4 * K * (float) i; z > q.line.getX()) dot (g, { z, q.line.getCentreY() }, 2.3f * (1 - (float) i / 22) * K, whiter (k, .5f), al * (1 - (float) i / 22)); }
            letters (g, q, whiter (k, .4f), .55f * eased (a, .3, .9) * (1 - eased (a, 1.2, 2.2)));
        }
    }
}
void planNew (Scene& s, int kind)
{
    std::map<int, int> order, slot; for (const auto& q : s.goals) if (! order.count (q.band)) { const int m = (int) order.size(); order[q.band] = m; } int n = 0;
    for (auto& q : s.goals) { const int b = order[q.band], i = slot[q.band]++; q.when = kind == comets ? .46 + .085 * n : kind == trails ? .10 + .10 * b + .06 * i : kind == throughNames ? .10 + .12 * b + .15 * i : .10 + .15 * b + .09 * i; ++n; }
    for (auto& b : s.bands) { b.when = 1.0e6; for (const auto& q : s.goals) if (q.band == b.band) b.when = juce::jmin (b.when, q.when); }
}
}
void plan (Scene& s, int light)
{
    if (light >= sparkles) { planNew (s, light); return; } if (light < eclipse) { planQuiet (s, light); return; } planQuiet (s, barGlow); for (auto& q : s.goals) q.when = .12 + (q.when - .12) * .85; for (auto& b : s.bands) if (b.when < 1.0e5) b.when = .12 + (b.when - .12) * .85;
}
void draw (G& g, const Scene& s, int light, double t)
{
    if (light < 0) return; if (standsBehindTheBox (light)) boxLights (g, s, light, t); else if (light >= sparkles) newLights (g, s, light, t); else if (light < eclipse) quietLights (g, s, light, t); else fineLights (g, s, light, t); numbersLit (g, s, light, t);
}
namespace
{
const juce::Image& numeral (int n, float high) { static std::map<std::pair<int, int>, juce::Image> all; auto& im = all[{ n, juce::roundToInt (high) }]; if (! im.isValid()) { const int h = juce::roundToInt (high); im = juce::Image (juce::Image::ARGB, h * 2, h * 2, true, juce::SoftwareImageType()); G g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.setColour (juce::Colours::white); g.setFont (stitch::light (high)); g.drawText (S (n), R (0, 0, high, high), juce::Justification::centredLeft, false); } return im; }
}
// The bands as they look, small: two of them, each with its number, one plug-in in the first and two in the second.
void miniature (G& g, R c, int kind, double t, C lamp)
{
    g.setColour (C (0xff0a0a0d)); g.fillRoundedRectangle (c, 7); Scene s; s.k = .34f; s.lamp = lamp; s.me = { c.getRight() - 11, c.getY() + 8 }; s.room = c; const float w = std::floor ((c.getWidth() - 20) / 2), top = c.getY() + 13, foot_ = c.getBottom() - 5; const bool corners_ = stitch::bandCornersOn().load (std::memory_order_relaxed);
    static constexpr float was[] { .82f, .30f, .74f }, goes[] { .38f, .80f, .28f }; int all = 0; for (int j = 0; j < 2; ++j)
    {
        const float x = std::floor (c.getX() + 7 + (float) j * (w + 6)); Area b; b.band = j; b.box = b.floor = { x, top, w, foot_ - top }; b.r = { x + 1, top + 18, w - 2, foot_ - top - 19 }; b.number = std::make_shared<Goal>(); b.number->band = j; b.number->r = { x + 4, top + 1, 18, 18 }; b.number->text = numeral (j + 1, 18);
        for (int m = 0; m <= j; ++m, ++all) { const int len = 17 + 6 * ((j + m) % 2); Goal q; q.band = j; q.r = { x + 2, std::floor (top + 20 + 14 * (float) m), w - 4, 13 }; q.text = pill ((int) w - 4, 13, len); q.dot = { x + 7, q.r.getY() + 5.5f }; q.line = { x + 5, q.r.getBottom() - 2, w - 10, 1 }; q.from = was[all]; q.to = goes[all]; s.goals.push_back (std::move (q)); } s.bands.push_back (std::move (b));
    }
    if (kind >= 0) plan (s, kind);
    for (const auto& b : s.bands) { const C k = triad::ui::bandColour (b.band); if (corners_) ink::drawFrame (g, b.box.reduced (.5f), k.withAlpha (.70f), 6, .9f); g.setFont (stitch::light (18.0f)); g.setColour (k); g.drawText (S (b.band + 1), b.number->r, juce::Justification::centredLeft, false); }
    for (const auto& q : s.goals) { const C k = triad::ui::bandColour (q.band); g.setColour (k); g.fillEllipse (R (3.0f, 3.0f).withCentre (q.dot)); g.setColour (W (.55f)); g.fillRoundedRectangle (q.r.getX() + 12, q.dot.y - 1, (float) (17 + 6 * ((int) (q.r.getY()) % 2)), 2, 1); const float x = faderAt (q, kind < 0 ? 9.0 : juce::jmax (0.0, t - q.when)).x; g.setColour (W (.12f)); g.fillRect (q.line); g.setColour (k); g.fillRect (q.line.withRight (x)); g.setColour (W (.80f)); g.fillRect (R (2.4f, 3.4f).withCentre ({ x, q.line.getCentreY() })); }
    dot (g, s.me, 2.0f, W (1), .85f); if (kind < 0) return; draw (g, s, kind, t);
}
double lasts (const Scene& s, int light) { return light == noLight ? 0.0 : last (s) + (light == glowWave ? 2.4 : 3.6); }
juce::Image lettersOf (juce::Component& window, juce::Rectangle<int> row)
{
    auto im = window.createComponentSnapshot (row, true, 2.0f).convertedToFormat (juce::Image::ARGB); const juce::Image::BitmapData px (im, juce::Image::BitmapData::readWrite);
    for (int y = 0; y < im.getHeight(); ++y) for (int x = 0; x < im.getWidth(); ++x) { const auto c = px.getPixelColour (x, y); px.setPixelColour (x, y, juce::Colours::white.withAlpha (juce::jlimit (0.0f, 1.0f, (c.getBrightness() - .30f) * 1.9f))); } return im;
}
// ---- Which one, in the settings ------------------------------------------------------------------------------------------------------
namespace { constexpr float cw = 150, ch = 112, gap = 10, edge = 22, head = 50; constexpr int rows = (LightChooser::count + LightChooser::columns - 1) / LightChooser::columns; constexpr float tall = (float) rows * ch + (float) (rows - 1) * gap; }
LightChooser::LightChooser() { setWantsKeyboardFocus (true); setVisible (false); }
float LightChooser::seen() const { return juce::jmin (tall, 420.0f, juce::jmax (ch, (float) getHeight() - head - edge - 40)); }
R LightChooser::box() const { return getLocalBounds().toFloat().withSizeKeepingCentre (2 * edge + columns * cw + (columns - 1) * gap, head + seen() + edge); }
R LightChooser::view() const { const R b = box(); return { b.getX() + 6, b.getY() + head, b.getWidth() - 12, seen() + edge - 1 }; }
R LightChooser::rail() const { const R b = box(); return { b.getRight() - 11, b.getY() + head, 3, seen() }; }
R LightChooser::cell (int i) const { const R b = box(); return { b.getX() + edge + (float) (i % columns) * (cw + gap), b.getY() + head - rolling.at + (float) (i / columns) * (ch + gap), cw, ch }; }
int LightChooser::at (P p) const { if (view().contains (p)) for (int i = 0; i < count; ++i) if (cell (i).expanded (gap * .5f).contains (p)) return i; return -1; }
void LightChooser::resized() { rolling.size (tall, seen()); }
void LightChooser::reveal (int i) { const float y = (float) (i / columns) * (ch + gap); rolling.show (y - 4, y + ch + 4, seen()); }
void LightChooser::open (int light) { chosen = juce::jlimit (0, count - 1, light + 1); hot = -1; closing = dragging = false; in = 0; now = last = seconds(); bright.fill (0); rolling = {}; rolling.size (tall, seen()); reveal (chosen); rolling.at = rolling.to; setVisible (true); toFront (true); if (isShowing()) grabKeyboardFocus(); repaint(); }
void LightChooser::close() { closing = true; }
void LightChooser::step (double)
{
    if (! isVisible()) return; const double t = seconds(), dt = juce::jlimit (0.0, .1, t - last); if (! closing && in >= 1 && rolling.at == rolling.to && dt < 1.0 / 45) return;   // (thirty pictures a second are enough for so many at once)
    last = now = t; in = juce::jlimit (0.0f, 1.0f, in + (float) dt * (closing ? -6.0f : 5.0f)); if (closing && in <= 0) { setVisible (false); if (auto* p = getParentComponent(); p != nullptr && p->isShowing()) p->grabKeyboardFocus(); return; } for (int i = 0; i < count; ++i) go (bright[(size_t) i], i == hot || i == chosen ? 1.0f : 0.0f, .25f, dt); rolling.step (dt); repaint();
}
void LightChooser::mouseMove (const juce::MouseEvent& e) { hot = at (e.position); setMouseCursor (hot >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void LightChooser::mouseExit (const juce::MouseEvent&) { hot = -1; }
void LightChooser::mouseDown (const juce::MouseEvent& e) { if (rolling.rolls() && rail().expanded (8, 4).contains (e.position)) { dragging = true; mouseDrag (e); } }
void LightChooser::mouseDrag (const juce::MouseEvent& e) { if (dragging) rolling.dragTo (e.position.y, rail()); }
void LightChooser::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { rolling.wheel (w); mouseMove (e); }
void LightChooser::mouseUp (const juce::MouseEvent& e) { if (std::exchange (dragging, false)) return; const int i = at (e.position); if (i >= 0) { chosen = i; if (onChoose) onChoose (i - 1); } else if (! box().contains (e.position)) close(); }
bool LightChooser::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey || k == juce::KeyPress::returnKey) { close(); return true; } return false; }
void LightChooser::paint (G& g)
{
    const float a = in * in * (3 - 2 * in); if (a < .01f) return; const C lamp = lampNow(); g.setColour (juce::Colours::black.withAlpha (.55f * a)); g.fillAll(); G::ScopedSaveState o (g); g.addTransform (juce::AffineTransform::translation (0, 8 * (1 - a))); if (a < .99f) g.beginTransparencyLayer (a); const R b = box();
    g.setColour (juce::Colours::black); g.fillRoundedRectangle (b, 14); g.setColour (W (.13f)); g.drawRoundedRectangle (b.reduced (.5f), 14, 1); g.setFont (stitch::light (19.0f)); g.setColour (W (.95f)); g.drawText ("Lights when mutating", R (b.getX() + edge + 2, b.getY() + 12, 300, 28), juce::Justification::centredLeft, false);
    { G::ScopedSaveState z (g); const R v = view(); constexpr float k = cw / 125; g.reduceClipRegion (v.toNearestInt());
    for (int i = 0; i < count; ++i)
    {
        const R c = cell (i); if (! c.intersects (v)) continue; const float q = bright[(size_t) i]; g.setColour (C (0xff0c0c0f).interpolatedWith (C (0xff18181e), q)); g.fillRoundedRectangle (c, 9); { G::ScopedSaveState y (g); g.addTransform (juce::AffineTransform::scale (k).translated (c.getX(), c.getY())); miniature (g, { 0, 0, 125, (ch - 24) / k }, i - 1, std::fmod (now + .37 * i, 3.4) - .15, lamp); }
        const auto name = lightName (i - 1).replace ("Flying lights with underglow", "Flying + underglow").replace ("Glimmer with underglow", "Glimmer + underglow"); g.setFont (stitch::body (12.5f, true)); g.setColour (i == chosen ? lamp : W (.55f + .40f * q)); g.drawText (name, R (c.getX(), c.getBottom() - 22, c.getWidth(), 18), juce::Justification::centred, false); if (i == chosen) ink::drawFrame (g, c.reduced (1), lamp, 10, 2.0f);
    } }
    rolling.draw (g, view(), rail(), lamp);
    if (a < .99f) g.endTransparencyLayer();
}
}
