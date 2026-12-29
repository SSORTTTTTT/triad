#pragma once
// 934 to 943 (30 December 2026, 02:12): "something coming out of the bars ... kind of like how dust behind the bars", "rays of light coming out", "this twinkle, the sparkle stuff", "subtle". And every light so far, close by, one after the other, the ones he kept and the
// ones he turned down, so that he can choose from them. No small pictures on top any more.
#include "Mock72.h"
namespace mock73
{
using namespace mock72;
enum Out { rays = 70, risingLines, twinkles, sparkleTrail, fineSparks, aurora, comesBack, echoes, mist, raysAndDust, endOfOut };
inline const char* const outNames[] { "Rays behind the bars", "Lines of light", "Twinkles", "Sparkle trail", "Fine sparks", "Aurora", "Dust that comes back", "Echoes", "Mist", "Rays with dust" };
inline void plan73 (Scene69& s, int kind) { if (kind < rays) plan72 (s, kind); else plan72 (s, glass); }
// Only round the bar: what comes out of it comes from behind.
inline void roundIt (G& g, R r, float c, float m) { Path p; p.addRectangle (r.expanded (m)); p.addRoundedRectangle (r, c); p.setUsingNonZeroWinding (false); g.reduceClipRegion (p); }
inline void star (G& g, P z, float r, C k, float al) { if (al < .01f || r < .15f) return; soft69 (g, z, 1.7f * r, k, .30f * al); twinkle (g, z, r, whiter (k, .65f), al); }
inline void lights73 (G& g, const Scene69& s, int kind, double t)
{
    if (kind < rays) { lights72 (g, s, kind, t); return; } if (t < 0 || t > 6) return; const float K = s.k; G::ScopedSaveState keep (g); g.reduceClipRegion (s.room.toNearestInt());
    int n = 0; for (const auto& q : s.goals)
    {
        ++n; const double a = t - q.when; if (a < 0) continue; const R r = q.r.reduced (2 * K, 3 * K); const float c = 8 * K, w = r.getWidth(), h = r.getHeight(), top = r.getY(); const C k = triad::ui::bandColour (q.band), soft_ = whiter (k, .55f); const float e = slow (a, .75, .55, 1.35);
        // The beams stand behind the bar and lean outwards from its middle; they turn very slowly.
        const auto beams = [&] (float strength, float reach) { const float m = 26 * K; const R wide_ = r.expanded (10 * K, m); G::ScopedSaveState o (g); roundIt (g, r, c, m + 14 * K); const float turn = (float) t * .22f + 1.7f * (float) n; light (g, wide_, k, .75f, [=] (float x, float y) { const float X = x - 10 * K, Y = y - m, d_ = Y < 0 ? -Y : Y > h ? (Y - h) * 1.5f : 0.0f, u = (X / w - .5f) / (1 + d_ / (44 * K)); const float side = X < 0 ? -X : X > w ? X - w : 0.0f; if (std::abs (u) > .60f) return 0.0f; const float p = .5f + .5f * std::sin (u * 23 + turn), p2 = .5f + .5f * std::sin (u * 41 - turn * 1.6f + 1), ray = p * p * p * .72f + p2 * p2 * p2 * p2 * .42f; return e * strength * (ray * std::exp (-d_ / (reach * K)) + .10f * std::exp (-d_ / (3.0f * K))) * bell (u / .36f) * std::exp (-side / (2.2f * K)) * (d_ <= 0 ? .25f : 1.0f); }); };
        const auto dust = [&] (int many, float up, float al_) { G::ScopedSaveState o (g); roundIt (g, r, c, 40 * K); for (int i = 0; i < many; ++i) { const double born = 1.2 * rnd (n, i, 1), life = 1.1 + .7 * rnd (n, i, 2), b = (a - born) / life; if (b <= 0 || b >= 1) continue; const float x = r.getX() + w * (.05f + .90f * rnd (n, i, 4)) + 3 * K * std::sin ((float) t * 1.7f + (float) i), y = top + 2 * K - up * K * (.5f + .5f * rnd (n, i, 6)) * (float) b; dot67 (g, { x, y }, (.55f + .55f * rnd (n, i, 5)) * K, i % 3 ? soft_ : whiter (k, .85f), al_ * std::sin (pi * (float) b) * (.55f + .45f * std::sin ((float) t * 7 + (float) i))); } };
        switch (kind)
        {
            case rays: beams (.62f, 11); hairline (g, r, k, .5f, .36f, .60f * e, K, true); letters (g, q, soft_, .45f * e); break;
            case risingLines:   // hair-thin, one after the other, out of the upper edge
            {
                G::ScopedSaveState o (g); { G::ScopedSaveState o2 (g); roundIt (g, r, c, 40 * K); for (int i = 0; i < 34; ++i) { const double born = 1.35 * rnd (n, i, 1), life = .75 + .55 * rnd (n, i, 2), b = (a - born) / life; if (b <= 0 || b >= 1) continue; const float x = r.getX() + w * (.05f + .90f * ((float) i + rnd (n, i, 3)) / 34), long_ = (7 + 13 * rnd (n, i, 4)) * K, foot = top + 2 * K - 7 * K * easeOut (b), al = std::sin (pi * (float) b) * (.45f + .45f * rnd (n, i, 5)); juce::ColourGradient z (whiter (k, .6f).withAlpha (al), x, foot, k.withAlpha (0.0f), x, foot - long_, false); g.setGradientFill (z); g.fillRect (R (x - .4f * K, foot - long_, .8f * K, long_)); } }
                hairline (g, r, k, .5f, .40f, .55f * e, K, true); letters (g, q, soft_, .45f * e); break;
            }
            case twinkles:   // small stars just outside the edge, each once
            {
                { G::ScopedSaveState o (g); roundIt (g, r, c, 30 * K); for (int i = 0; i < 17; ++i) { const double born = 1.5 * rnd (n, i, 1), life = .55 + .45 * rnd (n, i, 2), b = (a - born) / life; if (b <= 0 || b >= 1) continue; const bool up = rnd (n, i, 3) > .30f; const float x = r.getX() + w * (.03f + .94f * rnd (n, i, 4)), y = up ? top - (1 + 8 * rnd (n, i, 5)) * K : r.getBottom() + (1 + 4 * rnd (n, i, 5)) * K, v = std::sin (pi * (float) b); star (g, { x, y - 2 * K * (float) b }, (2.0f + 2.8f * rnd (n, i, 6)) * K * (.4f + .6f * v), k, v); } }
                hairline (g, r, k, .5f, .45f, .35f * e, K, true); letters (g, q, soft_, .40f * e); break;
            }
            case sparkleTrail:   // a point of light runs along the edge; what it leaves behind rises, sparkles and is gone
            {
                const float u = smooth (unit (a / 1.45)), go = 1 - unit ((a - 1.35) / .30), x0 = r.getX() + 7 * K, run = w - 14 * K; { G::ScopedSaveState o (g); roundIt (g, r, c, 40 * K); for (int i = 0; i < 44; ++i) { const float at = ((float) i + rnd (n, i, 1)) / 44; double lo = 0, hi = 1.45; for (int it = 0; it < 14; ++it) { const double m = (lo + hi) / 2; (smooth (unit (m / 1.45)) < at ? lo : hi) = m; } const double life = .55 + .75 * rnd (n, i, 2), b = (a - lo) / life; if (b <= 0 || b >= 1) continue; const P z (x0 + run * at + 5 * K * (rnd (n, i, 3) - .5f) * (float) b, top - (13 * rnd (n, i, 4) * easeOut (b)) * K); const float v = (1 - (float) b) * (.55f + .45f * std::sin ((float) t * 21 + 2.1f * (float) i)); if (i % 4 == 0) star (g, z, 3.4f * K * (1 - .6f * (float) b), k, v); else dot67 (g, z, (.5f + .5f * rnd (n, i, 5)) * K, i % 3 ? soft_ : juce::Colours::white, v); } }
                hairline (g, r, k, u, .12f, .95f * go, K, true); if (go > .02f) { const P z (x0 + run * u, top); soft69 (g, z, 9 * K, whiter (k, .4f), .55f * go); dot67 (g, z, 1.5f * K, juce::Colours::white, go); } if (u < 1) lettersSwept (g, q, k, u, .16f, .9f); letters (g, q, soft_, .40f * e); break;
            }
            case fineSparks:   // as from a fine grinder, very small
            {
                { G::ScopedSaveState o (g); roundIt (g, r, c, 46 * K); for (int i = 0; i < 46; ++i) { const double born = .05 + 1.3 * i / 46, life = .30 + .42 * rnd (n, i, 2), b = a - born; if (b <= 0 || b >= life) continue; const float from = r.getX() + w * (.06f + .88f * smooth (unit (born / 1.35))), vx = (rnd (n, i, 3) - .35f) * 44 * K, vy = -(26 + 44 * rnd (n, i, 4)) * K; const auto at = [&] (double x) { const float y = (float) juce::jmax (0.0, x); return P (from + vx * y, top + vy * y + 72 * K * y * y); }; const float left = 1 - (float) (b / life); g.setColour (whiter (k, .35f + .6f * left).withAlpha (left)); const P p0 = at (b - .045), p1 = at (b); g.drawLine ({ p0, p1 }, .85f * K); } }
                { const float u = smooth (unit (a / 1.35)), go = 1 - unit ((a - 1.2) / .35); hairline (g, r, k, .06f + .88f * u, .10f, .85f * go, K, true); } letters (g, q, soft_, .45f * e); break;
            }
            case aurora:   // a curtain of light stands on the upper edge and sways
            {
                const float m = 30 * K; { G::ScopedSaveState o (g); roundIt (g, r, c, m); const float z = (float) t, f = 2.3f * (float) n; light (g, { r.getX(), top - m, w, m + 2 * K }, k, .55f, [=] (float x, float y) { const float X = x / K, d_ = juce::jmax (0.0f, m - y) / K, u = x / w - .5f; const float fold = .5f + .28f * std::sin (X * .046f + z * .9f + f) + .22f * std::sin (X * .097f - z * 1.3f + f), fine_ = .70f + .18f * std::sin (X * .47f + 3 * std::sin (X * .05f + z * .7f)) + .12f * std::sin (X * .83f - 2.4f * std::sin (X * .031f - z * .5f)); return e * .50f * fold * fine_ * std::exp (-d_ / (3.5f + 9.5f * fold)) * bell (u / .36f); }); }
                hairline (g, r, k, .5f, .36f, .55f * e, K, true); letters (g, q, soft_, .45f * e); break;
            }
            case comesBack:   // it leaves the bar in little arcs and falls back into it; the edge lights where it lands
            {
                { G::ScopedSaveState o (g); roundIt (g, r, c, 40 * K); for (int i = 0; i < 30; ++i) { const double born = .9 * rnd (n, i, 1), life = 1.0 + .6 * rnd (n, i, 2), b = (a - born) / life; if (b <= 0) continue; const float x0 = r.getX() + w * (.06f + .82f * rnd (n, i, 3)), far = (8 + 22 * rnd (n, i, 4)) * K, up = (6 + 13 * rnd (n, i, 5)) * K; if (b < 1) for (int j = 4; j >= 0; --j) { const float v = juce::jmax (0.0f, (float) b - .022f * (float) j); dot67 (g, { x0 + far * v, top - up * 4 * v * (1 - v) }, (.95f - .12f * (float) j) * K, j ? soft_ : whiter (k, .9f), (j ? .30f - .05f * (float) j : .9f) * juce::jmin (1.0f, 6 * (float) b)); } }
                }
                for (int i = 0; i < 30; ++i) { const double lands = .9 * rnd (n, i, 1) + 1.0 + .6 * rnd (n, i, 2), b = a - lands; if (b <= 0 || b > .7) continue; const float x = r.getX() + w * (.06f + .82f * rnd (n, i, 3)) + (8 + 22 * rnd (n, i, 4)) * K, v = (float) std::exp (-b * 5); juce::ColourGradient z (k.withAlpha (0.0f), x - 9 * K, 0, k.withAlpha (0.0f), x + 9 * K, 0, false); z.addColour (.5, whiter (k, .7f).withAlpha (.9f * v)); g.setGradientFill (z); g.fillRect (R (18 * K, .9f * K).withCentre ({ x, top })); } letters (g, q, soft_, .45f * e); break;
            }
            case echoes:   // its own outline leaves it, twice, thinner and thinner
            {
                { G::ScopedSaveState o (g); roundIt (g, r, c, 30 * K); for (int j = 0; j < 3; ++j) { const double b = (a - .34 * j) / 1.45; if (b <= 0 || b >= 1) continue; const float d_ = 12 * K * easeOut (b), v = std::pow (1 - (float) b, 1.7f); g.setColour (whiter (k, .45f).withAlpha (.75f * v)); g.drawRoundedRectangle (r.expanded (d_), c + d_ * .8f, (.35f + .75f * v) * K); } }
                hairline (g, r, k, .5f, .40f, .50f * e, K, true); letters (g, q, soft_, .45f * e); break;
            }
            case mist:   // light as fine as breath rises from behind it
            {
                const float m = 30 * K; { G::ScopedSaveState o (g); roundIt (g, r, c, m); const float z = (float) t, f = 3.1f * (float) n; light (g, { r.getX(), top - m, w, m + 2 * K }, k, .25f, [=] (float x, float y) { const float X = x / K, d_ = juce::jmax (0.0f, m - y) / K, u = x / w - .5f, Y = d_ - 9 * z; const float a1 = std::sin (X * .060f + 1.4f * std::sin (Y * .11f + f) + f), a2 = std::sin (X * .113f - Y * .14f + 1.1f * std::sin (X * .031f + z * .5f)), v = .5f + .25f * a1 + .25f * a2; return e * .34f * v * v * std::exp (-d_ * d_ / 260) * bell (u / .38f); }); }
                hairline (g, r, k, .5f, .36f, .35f * e, K, true); letters (g, q, soft_, .45f * e); break;
            }
            case raysAndDust: beams (.46f, 12); dust (24, 24, .95f); hairline (g, r, k, .5f, .36f, .50f * e, K, true); letters (g, q, soft_, .45f * e); break;
            default: break;
        }
    }
}
inline int number73 (int kind) { return kind < glass ? numberOf (kind) : kind < rays ? 929 + kind - glass : 934 + kind - rays; }
inline S name73 (int kind) { return kind < glass ? nameOf (kind) : kind < rays ? S (fineNames[kind - glass]) : S (outNames[kind - rays]); }
// One film of each: once in the whole window, once close by. Nothing on top.
inline void films73 (const juce::File& dir, Home67& home, const S& only)
{
    for (int kind = rays; kind < endOfOut; ++kind)
    {
        const int number = number73 (kind); if (only.isNotEmpty() && ! only.contains (S (number))) continue; filmDither = "bayer:bayer_scale=4"; Stage69 s (home); s.kind = kind; s.show = lights73; s.times = plan73; s.view = s.view.withTop (0); s.e.getMutateIcon().setVisible (false); for (auto& l : s.lock) l.setVisible (false); Film m (dir, S (number) + " " + name73 (kind), s.view, 900, { 700, 420 }); s.attach (m); const R full = s.view; const float asp = full.getHeight() / full.getWidth(); const R close_ (0, full.getBottom() - 520 * asp - 6, 520, 520 * asp); m.over = [&] (G& g, d t) { s.draw (g, t); };
        const auto look = [&] (R r) { m.view = r; m.k = (float) m.w / r.getWidth(); }; m.hold (.30); m.to (s.me.translated (3, 5), .5); m.hold (.2); s.tap (m, [&] { s.go (m); }); m.hold (2.7);
        for (int i = 1; i <= 9; ++i) { const float u = smooth ((float) i / 9); look ({ full.getX() + (close_.getX() - full.getX()) * u, full.getY() + (close_.getY() - full.getY()) * u, full.getWidth() + (close_.getWidth() - full.getWidth()) * u, full.getHeight() + (close_.getHeight() - full.getHeight()) * u }); m.frame(); }
        m.hold (.25); s.go (m); m.hold (3.1); look (full); m.hold (.05);
    }
}
// Every light so far, close by: "all:" and which (kinds are the numbers 873 and up).
inline void every73 (const juce::File& dir, Home67& home, const S& only)
{
    std::vector<int> kinds; for (int i = 0; i < 20; ++i) kinds.push_back (i); for (int i = underglow; i < endOfNew; ++i) kinds.push_back (i); for (int i = underline; i < endOfQuiet; ++i) kinds.push_back (i); for (int i = glass; i < endOfFine; ++i) kinds.push_back (i);
    for (int kind : kinds)
    {
        const int number = number73 (kind); if (only.isNotEmpty() && ! only.contains (S (number))) continue; filmDither = "bayer:bayer_scale=4"; Stage69 s (home); s.kind = kind; s.show = lights73; s.times = plan73; s.view = s.view.withTop (0); s.e.getMutateIcon().setVisible (false); for (auto& l : s.lock) l.setVisible (false); const R full = s.view; const R close_ (0, full.getBottom() - 330, 720, 324); Film m (dir, S (number) + " " + name73 (kind), close_, 900, { 700, 380 }); s.attach (m); m.over = [&] (G& g, d t) { s.draw (g, t); }; m.hold (.15); s.go (m); m.hold (3.1);
    }
}
inline void gifs (const juce::File& dir, const S& only) { Home67 home; if (only.startsWith ("all")) every73 (dir, home, only.fromFirstOccurrenceOf ("all", false, false).trimCharactersAtStart (":")); else films73 (dir, home, only); }
}
