// Triad's signs over the words one chooses between (0.26.0; Thomas's picks of 27 December 2026 out of the mock-ups 291 to 384), drawn with Sound Stitch's pen, as its own are
// (drawChoiceSign in SoundStitch/Source/Signs.cpp). Each stands in a box 40 wide and 26 high; under the mouse it does what it stands for.
#include "SignPen.h"
#include "../TriadSigns.h"
#include "../UiCommon.h"

namespace triad::signs
{
namespace
{
using namespace ss::ui::sign;
using C = juce::Colour; using G = juce::Graphics; using Path = juce::Path; using Grad = juce::ColourGradient;
Pen with (const Pen& p, C c) { return Pen { p.g, p.c, p.s, c, p.warm, p.t }; }
C bandInk (int i) { return triad::ui::bandColour (i); }
d wave (d u, int times, d late = 0) { return std::sin (TAU * (u * times - late)); }
d back (d u, int times) { return .5 - .5 * std::cos (TAU * u * times); }                       // 0, up to 1 and back
d hitAt (d u, d when, d len) { const d q = fr (u - when); return q < len ? 1 - q / len : 0; }   // 1 at the moment, then down
void fill (const Pen& p, const Path& o, C c, d a = 1) { p.g.setColour (c.withMultipliedAlpha ((float) cl (a))); p.g.fillPath (o); }
void trace (const Pen& p, const Path& o, C c, d w, d a = 1) { p.g.setColour (c.withMultipliedAlpha ((float) cl (a))); p.g.strokePath (o, juce::PathStrokeType ((float) (w * p.s), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
void pour (const Pen& p, const Path& o, C c, d top, d a, d base, d b) { p.g.setGradientFill (Grad (c.withMultipliedAlpha ((float) cl (a)), 0, p.at (0, top).y, c.withMultipliedAlpha ((float) cl (b)), 0, p.at (0, base).y, false)); p.g.fillPath (o); }
void ball (const Pen& p, d x, d y, d r, C c, d a = 1) { p.g.setColour (c.withMultipliedAlpha ((float) cl (a))); p.g.fillEllipse (R ((float) (2 * r * p.s), (float) (2 * r * p.s)).withCentre (p.at (x, y))); }
void block (const Pen& p, d x, d y, d w, d h, C c, d a, d r) { p.g.setColour (c.withMultipliedAlpha ((float) cl (a))); const auto z = p.at (x, y); p.g.fillRoundedRectangle (z.x, z.y, (float) (w * p.s), (float) (h * p.s), (float) (r * p.s)); }
Path shape (const Pen& p, std::initializer_list<P> q) { Path o; bool on = false; for (auto z : q) { const auto y = p.at (z.x, z.y); if (on) o.lineTo (y); else o.startNewSubPath (y); on = true; } o.closeSubPath(); return o; }
template <class F> Path line (const Pen& p, d a, d b, F f, int n = 90) { Path o; for (int i = 0; i <= n; ++i) { const d x = mix (a, b, (d) i / n); const auto z = p.at (x, f (x)); if (i) o.lineTo (z); else o.startNewSubPath (z); } return o; }
template <class F> Path under (const Pen& p, d a, d b, d base, F f) { auto o = line (p, a, b, [&] (d x) { return base - mx (0.0, f (x)); }); o.lineTo (p.at (b, base)); o.lineTo (p.at (a, base)); o.closeSubPath(); return o; }
Path hill (const Pen& p, d x, d base, d w, d h, bool close) { auto o = line (p, x - w, x + w, [&] (d q) { return base - h * std::pow (std::cos (cl ((q - x) / w, -1, 1) * PI / 2), 1.35); }, 60); if (close) o.closeSubPath(); return o; }
void clipTo (G& g, P a, P b) { g.reduceClipRegion (R (a, b).toNearestInt()); }
// A sound across the frequencies: loud lows, quieter highs (up is positive).
d sound (d x, d u) { return (15 * gau (x + 11, 7) + 11 * gau (x - 1, 6) + 7 * gau (x - 12, 7)) * (1 + .10 * std::sin (x * .55 - TAU * u * 2)) + 1.6 * std::sin (x * 1.1 + TAU * u) + 3; }
constexpr d W0 = -19.5, W1 = 19.5;
// Which part of it is the band's, softly cut: the first, the middle, and the last for band 3 and every later one, which its colour tells apart (Thomas: "in the respective order
// and shape for which ever band its on"; "for all the later bands make it have that last line like band 3"). Pre and Post: all of it.
constexpr d third = (W1 - W0) / 3;
d ofBand (d x, int b) { if (b < 0) return 1; b = juce::jmin (b, 2); const d a = W0 + third * b, e = a + third, soft = 3.4; return (b == 0 ? 1 : sm (cl ((x - a + soft) / (2 * soft)))) * (b == 2 ? 1 : 1 - sm (cl ((x - e + soft) / (2 * soft)))); }
Grad allBands (const Pen& p, float a) { Grad z (bandInk (0).withMultipliedAlpha (a), p.at (-16, 0), bandInk (2).withMultipliedAlpha (a), p.at (16, 0), false); z.addColour (.5, bandInk (1).withMultipliedAlpha (a)); return z; }
void hits (const Pen& p, d u, bool still, bool every)   // 307, 311: what comes in, a dot over each that starts the LFO
{
    const int n = every ? 4 : 3; const d at_[] { -19, -9, every ? 1.0 : 9.0, 11 };
    for (int i = 0; i < n; ++i)
    {
        const bool starts = every || i == 2; const d x0 = at_[i], len = i == n - 1 ? 20 - x0 : 9.2, hit = still ? 0 : hitAt (u * 2, (x0 + 19) / 40, .4); fill (p, under (p, x0, x0 + len, 11.5, [&] (d x) { return 15.5 * std::exp (-(x - x0) / 3.6); }), p.ink, starts ? .70 + .3 * hit : .30);
        if (starts) ball (p, x0 + .8, -9.2, 2.8 + 1.2 * hit, p.warm, .85 + .15 * hit);
    }
    p.line ({ pt (-19, 11.5), pt (20, 11.5) }, 1.8, .6);
}
void wall (const Pen& p, d x) { p.line ({ pt (x, -12.5), pt (x, 12) }, 1.6, .85); }
// How a sign stands when nothing is over it (a place in its round of four seconds).
d rest (Sign s, bool on)
{
    switch (s) { case Sign::audio: return .30; case Sign::song: return .26; case Sign::pull: case Sign::lid: return 0; case Sign::routeTo: return .35; case Sign::learn: return .15; case Sign::invert: return on ? .5 : 0; case Sign::lock: return on ? .75 : .25; case Sign::snap: return .30; case Sign::twice: case Sign::half: return .60; case Sign::hard: case Sign::mix: case Sign::soft: return 0; default: return .30; }
}
}
void drawSign (G& g, Sign s, P centre, float size, C ink, C lamp, int band, bool on, double t)
{
    const bool still = t < 0; const d u = fr (rest (s, on) + (still ? 0 : t / 4)); const Pen p { g, centre, size, ink, lamp, 1 }; const auto warm = with (p, lamp);
    const auto go = [&] { return sm (cl ((u - .20) / .28)) * (1 - sm (cl ((u - .84) / .14))); };
    switch (s)
    {
        case Sign::song:   // 293: its clips, and the line that runs over them
        {
            static constexpr d clips[][3] { { -19, 14, -11 }, { -2, 21, -11 }, { -13, 20, -3 }, { -19, 9, 5 }, { -7, 17, 5 } }; const d head = mix (-19, 19, u);
            for (auto& b : clips) block (p, b[0], b[2], b[1], 6.2, ink, .42 + .5 * cl ((head - b[0]) / 2) * cl ((b[0] + b[1] - head) / 2), 1.8);
            warm.line ({ pt (head, -13), pt (head, 13) }, 2.2, cl (u / .05) * cl ((1 - u) / .05)); break;
        }
        case Sign::audio:   // 298: a sound comes in
        {
            const d q = fr (u * 2), a = sm (cl ((q - .12) / .10)) * (1 - sm (cl ((q - .55) / .30))); static constexpr d h[] { 7, 14, 23, 16, 21, 12, 6 };
            for (int i = 0; i < 7; ++i) { const d z = mix (3.6, h[i] * (1 + .18 * std::sin (q * 40 + i * 2.1)), a); block (p, -19.8 + 6.0 * i, -z / 2, 3.6, z, ink.interpolatedWith (lamp, (float) a), .45 + .55 * a, 1.8); } break;
        }
        case Sign::pull:   // 577
        {
            const d y1 = -8.1 * (still ? 1 : 1 - .89 * back (u, 2)); const P a[] { pt (-17, 8), pt (-5, y1), pt (6, 7), pt (17, -6) }; p.line ({ a[0], a[1], a[2], a[3] }, 2, .95); for (int i = 0; i < 4; ++i) ball (p, a[i].x, a[i].y, i == 1 ? 3.5 : 2.3, i == 1 ? lamp : ink); break;
        }
        case Sign::lid:   // 577
        {
            const d o = still ? 0 : std::pow (back (u, 2), 1.5); p.line ({ pt (-6.2, -6), pt (-5.2, 9), pt (5.2, 9), pt (6.2, -6) }, 1.9, .95); for (int q : { -1, 1 }) p.line ({ pt (2.0 * q, -2), pt (1.8 * q, 5) }, 1.4, .55);
            const d th = -.5 * o; const auto lifted = [&] (d x, d y) { const d X = x + 8, Y = y + 6 - 2.5 * o; return pt (-8 + X * std::cos (th) - Y * std::sin (th), -6 + X * std::sin (th) + Y * std::cos (th)); }; warm.line ({ lifted (-8.4, -6.4), lifted (8.4, -6.4) }, 1.9); warm.line ({ lifted (-3, -6.6), lifted (-2.4, -9.4), lifted (2.4, -9.4), lifted (3, -6.6) }, 1.5); break;
        }
        case Sign::thisBand: case Sign::fullSound:   // 302, 306
        {
            const auto f = [&] (d x) { return sound (x, u); }; const auto o = under (p, W0, W1, 11.5, f), l = line (p, W0, W1, [&] (d x) { return 11.5 - mx (0.0, f (x)); });
            if (s == Sign::fullSound) { g.setGradientFill (allBands (p, .62f * ink.getFloatAlpha())); g.fillPath (o); trace (p, l, ink, 1.9, .95); break; }
            const d a = band < 0 ? W0 : W0 + third * juce::jmin (band, 2), e = band < 0 ? W1 : a + third; fill (p, o, ink, .10); trace (p, l, ink, 1.7, .35);
            { G::ScopedSaveState keep (g); clipTo (g, p.at (a, -13), p.at (e, 12)); fill (p, o, band < 0 ? lamp : bandInk (band), .80 * ink.getFloatAlpha()); trace (p, l, ink, 1.9, .95); } wall (p, a); wall (p, e); break;
        }
        case Sign::spectrum:   // 356, at the band's place and in its colour
            fill (p, under (p, W0, W1, 11.5, [&] (d x) { return sound (x, u) * ofBand (x, band); }), band < 0 ? lamp : bandInk (band), .92 * ink.getFloatAlpha()); p.line ({ pt (W0, 12), pt (W1, 12) }, 2.0, .7); break;
        case Sign::fullSpectrum:   // 360
            g.setGradientFill (allBands (p, .92f * ink.getFloatAlpha())); g.fillPath (under (p, W0, W1, 11.5, [&] (d x) { return sound (x, u); })); p.line ({ pt (W0, 12), pt (W1, 12) }, 2.0, .7); break;
        case Sign::everyHit: hits (p, u, still, true); break;      // 307
        case Sign::afterPause: hits (p, u, still, false); break;   // 311
        case Sign::routeTo:   // 318: a third line is drawn, and arrives
        {
            const d q = fr (u * 2), to = sm (cl (q / .5)), gone = 1 - sm (cl ((q - .88) / .12));
            for (int i = 0; i < 3; ++i) { const d y = (i - 1) * 9.0; const auto f = [=] (d x) { return y * sm ((x + 12) / 20); }; const bool fresh = i == 2; p.fn (-13, 9, f, 1.9, fresh ? .20 : .85); if (fresh && to > .02) warm.fn (-13, mix (-13, 9, to), f, 2.4, gone); p.ring (14, y, 3.4, 2.0, fresh ? .3 : .9); if (fresh) warm.ring (14, y, 3.4, 2.4, gone * sm (cl ((to - .8) / .2))); }
            ball (p, -15.5, 0, 4.0, ink); break;
        }
        case Sign::learn:   // 322: it looks for the knob that turns
        {
            const d c = std::pow (back (u, 2), .7), a = PI * .75 + 1.5 * PI * (.5 + .42 * wave (u, 1)), w = mix (17, 11.5, c), h = mix (12.4, 10.5, c); p.ring (0, 0, 5.8, 2.2, .95); warm.line ({ pt (.9 * std::cos (a), .9 * std::sin (a)), pt (3.6 * std::cos (a), 3.6 * std::sin (a)) }, 2.6, 1);
            for (int x : { -1, 1 }) for (int y : { -1, 1 }) p.line ({ pt (x * (w - 5), y * h), pt (x * w, y * h), pt (x * w, y * (h - 5)) }, 2.2, .95); break;
        }
        case Sign::invert:   // 323
        {
            const d v = std::cos (TAU * u), z = std::copysign (std::pow (std::abs (v), .35), v); p.look (-19, 19, 0, [&] (d x) { return 11 * z * std::sin (TAU * (x + 19) / 38) * (x < 0 ? 1.0 : .55); }, 1, 2.1); break;
        }
        case Sign::lock:   // 327: open while it is off
        {
            const d open = 4.2 * std::pow (cl (wave (u, 1)), .6); G::ScopedSaveState keep (g); Path body; const auto a = p.at (-9, -.5); body.addRoundedRectangle (a.x, a.y, (float) (18 * p.s), (float) (13 * p.s), (float) (3.2 * p.s)); const auto hole = p.at (0, 5.4); body.addEllipse (R ((float) (4.2 * p.s), (float) (4.2 * p.s)).withCentre (hole)); body.setUsingNonZeroWinding (false); fill (p, body, ink, .95);
            Path bow; bow.startNewSubPath (p.at (-5.6, -1.4)); bow.lineTo (p.at (-5.6, -5.5 - open)); for (int i = 0; i <= 24; ++i) { const d q = PI + PI * i / 24; bow.lineTo (p.at (5.6 * std::cos (q), -5.5 - open + 5.6 * std::sin (q))); } bow.lineTo (p.at (5.6, -1.4 - open)); trace (p, bow, ink, 2.6, .95); break;
        }
        case Sign::snap:   // 366: the point drops onto the corner
        {
            p.line ({ pt (-18, 10), pt (-6, 10), pt (-6, 0), pt (6, 0), pt (6, -10), pt (18, -10) }, 2.8, .95); const d q = u * 2; const int i = (int) q; const d v = q - i, y = v < .35 ? 3.6 * std::pow (1 - v / .35, 2.0) : 0; ball (p, i % 2 ? 6 : -6, (i % 2 ? -10 : 0) - y, 4.0, lamp); break;
        }
        case Sign::twice: { const d a = go(); p.look (-19, 19, 0, [&] (d x) { return 10.5 * std::sin (TAU * (x + 19) / 38 * mix (1, 2, a)); }, 1, 2.1); break; }   // 367
        case Sign::half: { const d a = go(); p.look (-19, 0, 0, [&] (d x) { return 10.5 * std::sin (TAU * (x + 19) / 19); }, 1, 2.1); p.fn (0, 19, [&] (d x) { return -10.5 * std::sin (TAU * (x + 19) / 19); }, 2.1, .16 + .64 * (1 - a)); break; }   // 371
        case Sign::hard: case Sign::mix: case Sign::soft:   // 377
        {
            const d h = 21 * (1 + .06 * wave (u, 2)); Path o; if (s == Sign::hard) o = shape (p, { pt (-16, 11), pt (0, 11 - h), pt (16, 11) }); else if (s == Sign::soft) o = hill (p, 0, 11, 16, h, true); else { o = line (p, -16, 4, [&] (d x) { return 11 - h * std::pow ((x + 16) / 20, 1.9); }); o.lineTo (p.at (13, 11)); o.closeSubPath(); }
            pour (p, o, ink, 11 - h, 1, 11, .25); break;
        }
        case Sign::save:   // as Sound Stitch's: it rises a little and slides down onto a line (891)
        {
            const d q = still ? -1 : t, y = q < 0 || q > .62 ? 0 : q < .22 ? -4.5 * std::sin (q / .22 * PI / 2) : -4.5 * std::cos ((q - .22) / .40 * PI / 2); stitch::drawIcon (g, R ((float) (25 * p.s), (float) (25 * p.s)).withCentre (p.at (0, -1 + y)), stitch::Icon::save, ink); if (! still) { const d w = 12 * sm (cl (t / .3)); p.line ({ pt (-w, 13), pt (w, 13) }, 1.8, 1); } break;
        }
        case Sign::play:   // 379: the Matrix's ribbons, the one it plays lit; band 3 and every later one: the last, in its own colour
            for (int i = 0; i < 3; ++i)
            {
                const bool lit = band == -1 || (band >= 0 && juce::jmin (band, 2) == i); const C c = lit ? bandInk (band >= 0 ? band : i).withMultipliedAlpha (ink.getFloatAlpha()) : ink; const d y = (i - 1) * 9.0, at_ = still ? 9 : fr (u * 2 - i / 3.0) * 1.5 - .25; Path o; const int n = 48;
                const auto mid = [&] (d x) { return y * sm ((x + 14) / 26); }; const auto half_ = [] (d x) { return 3.6 * sm ((x + 18) / 30) + .45; };
                for (int k = 0; k <= n; ++k) { const d x = mix (-18, 18, (d) k / n); const P z = p.at (x, mid (x) - half_ (x)); if (k) o.lineTo (z); else o.startNewSubPath (z); } for (int k = n; k >= 0; --k) { const d x = mix (-18, 18, (d) k / n); o.lineTo (p.at (x, mid (x) + half_ (x))); } o.closeSubPath();
                Grad z (c, p.at (-18, 0), c, p.at (18, 0), false); z.clearColours(); for (int k = 0; k <= 14; ++k) { const d q = k / 14.0; z.addColour (q, c.withMultipliedAlpha ((float) cl (lit ? .60 * (.25 + .75 * q) + (still ? .32 * q : .55 * gau (q - at_, .16)) : .05 + .15 * q))); } g.setGradientFill (z); g.fillPath (o);
            }
            break;
        case Sign::link:   // 382: a light runs from one to the other and back
        {
            const auto f = [] (d) { return 0.0; }; p.fn (-9, 9, f, 2.4, .5); if (on || ! still) warm.lit (-9, 9, f, 3.4, 1, still ? .5 : back (u, 2) * 1.2 - .1, still ? .45 : .2); p.ring (-14, 0, 5.2, 2.5); p.ring (14, 0, 5.2, 2.5); break;
        }
        case Sign::none: break;
    }
}
}
