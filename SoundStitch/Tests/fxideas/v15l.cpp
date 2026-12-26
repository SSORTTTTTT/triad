// V15 mockups, fifth round (26 Dec, 20:40): the Stitch sign from 950 with a zap and the colour of the combined sound, in ten shapes and two ways to colour it; Glide as one or two lines that wobble (after 829);
// what happens to the echoes when a note is let go (Cut and Play out), with other words
#include "v15pen.h"
#include "../../Source/WordLight.h"
namespace v15
{
using juce::Graphics;
void waveLook (Graphics&, std::vector<P>, float base, juce::Colour, d w, d light, bool middle);
namespace
{
const juce::Colour dark (0xff070708); d sq (d x) { return x * x; }
void stroke (Graphics& g, const juce::Path& p, d w, juce::Colour c) { g.setColour (c); g.strokePath (p, juce::PathStrokeType ((float) w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
d tri (d x) { x = fr (x + .25); return x < .5 ? 4 * x - 1 : 3 - 4 * x; }
const char* const shapeNames[] { "The wave of 950", "A kick into an 808", "One large swing each", "Pointed", "Pressed flat, like a loud 808", "A saw into a sine", "Swells up, rings out", "Mirrored, like a whole sound", "Crackle into a sub", "Hills" };
// a shape, -1..0 the front, 0..1 the back; they meet at the same height
d shape (int k, d x)
{
    const bool L = x < 0; const d u = L ? x + 1 : x;
    switch (k)
    {
        case 1: { const d e = L ? 1 - .10 * u : .80 * exp (-1.35 * x); return L ? e * sin (TAU * 1.95 * pow (mx (0, u), .80)) : e * sin (TAU * 1.05 * x + TAU * 1.95); }
        case 2: return L ? (1 - .12 * u) * sin (TAU * 3.0 * pow (mx (0, u), .62)) : .92 * exp (-.55 * x) * sin (TAU * .98 * x);
        case 3: return L ? .98 * sin (TAU * u) : .78 * sin (TAU * x) * (1 - .15 * x);
        case 4: return L ? (1 - .12 * u) * tri (2.5 * u) : (.86 - .5 * x) * tri (1.5 * x + .5);
        case 5: return L ? .92 * std::tanh (3.4 * sin (TAU * 2 * u)) : (.86 - .42 * x) * std::tanh (2.6 * sin (TAU * 1.5 * x));
        case 6: return L ? (.95 - .1 * u) * (u >= 1 ? 0 : (1 - 2 * fr (3 * u + .5)) * sm (mn (1, (1 - u) * 9)) ) : .80 * exp (-.8 * x) * sin (TAU * 1.5 * x);
        case 7: return L ? pow (mx (0, u), 1.3) * sin (TAU * 4 * u) : exp (-2.0 * x) * sin (TAU * 2.5 * x);
        case 8: return L ? mx (.05, (.45 + .55 * exp (-5 * u)) * (.62 + .38 * abs (sin (PI * 4.5 * u + .8)))) + .06 : .422 * exp (-1.6 * x) * (.72 + .28 * abs (cos (PI * 2.4 * x))) + .04;
        case 9: return L ? (1 - .45 * u) * sin (TAU * 7 * u) * (.55 + .45 * sin (TAU * 2.3 * u + 1.1)) * sm (mn (1, (1 - u) * 14)) : .88 * exp (-.45 * x) * sin (TAU * 1.0 * x);
        default: return L ? (1 - .25 * u) * abs (sin (PI * 3 * u)) : (.66 - .40 * x) * abs (sin (PI * 2 * x));
    }
}
}
// mode 0: red and blue come together, the dot zaps, the ripple turns them purple, five seconds, back. mode 1: white, the spark throws red and blue over them, slowly they turn purple
void zapSign (Graphics& g, P c, d s, int k, d t, int mode)
{
    const auto red = v12::lit (v12::cA), blue = v12::lit (v12::cB), both = v12::lit (v12::cC), pale = juce::Colours::white.withAlpha (.88f); const d touch = .85, hold = mode ? 7.3 : 6.3, per = hold + .9, q = fr (t / per) * per, W = 30, H = 15; const bool mirrored = k == 8;
    const d away = sm (cl ((q - hold) / .55)), come = q < .25 ? 0 : sq (cl ((q - .25) / (touch - .25))), gap = q < touch ? 11 * (1 - come) : 11 * away - 1.6 * exp (-(q - touch) / .10) * sin (TAU * 3.2 * (q - touch)), T = q - touch, front = T < 0 ? 0 : T * 1.75, slow = mode ? sm (cl ((T - .9) / 1.7)) : 1; const d ySeam = mirrored ? 0 : shape (k, .0001); const P seam = c + pt (0, -H * ySeam * s);
    auto top = [&] (int side, d sign) { std::vector<P> v; for (int i = 0; i <= 110; ++i) { const d u = i / 110.0, x = side * mx (u, .0001), kick = T > 0 ? 1 + .70 * exp (-sq ((u - front) / .16)) * exp (-T * 1.5) : 1; v.push_back (c + pt ((x * W + side * gap) * s, -sign * H * shape (k, x) * kick * s)); } if (side < 0) std::reverse (v.begin(), v.end()); return v; };
    auto put = [&] (int side, juce::Colour own) { waveLook (g, top (side, 1), c.y, own, 1.8 * s, 1, true); if (mirrored) waveLook (g, top (side, -1), c.y, own, 1.8 * s, 1, false); };
    for (int side = -1; side <= 1; side += 2)
    {
        const auto sound = side < 0 ? red : blue, before = mode ? pale : sound, after = mode ? sound.interpolatedWith (both, (float) slow) : both; const auto a1 = after.interpolatedWith (before, (float) away);
        if (T < 0) { put (side, before); continue; } if (front >= 1.05) { put (side, a1); continue; }
        const int edge = juce::roundToInt (c.x + (float) (side * front * (W + 1) * s)), far = (int) (side * 200); { juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (juce::Rectangle<int>::leftTopRightBottom (juce::jmin (edge, (int) c.x + far), (int) c.y - 200, juce::jmax (edge, (int) c.x + far), (int) c.y + 200)); put (side, before); } { juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (juce::Rectangle<int>::leftTopRightBottom (juce::jmin (edge, (int) c.x), (int) c.y - 200, juce::jmax (edge, (int) c.x), (int) c.y + 200)); put (side, a1); }
        { const d x = side * mn (1, front), al = exp (-T * 2.2); const P e = c + pt (x * W * s, -H * shape (k, x + side * .0001) * (1 + .7 * exp (-T * 1.5)) * s); if (front < 1) { juce::ColourGradient z (juce::Colours::white.withAlpha ((float) (.75 * al)), e, juce::Colours::white.withAlpha (0.0f), e + pt (6.5 * s, 0), true); g.setGradientFill (z); g.fillEllipse (R ((float) (13 * s), (float) (13 * s)).withCentre (e)); } }   // the light rides on the ripple
    }
    // the dot of light: it comes up while they come together, the zap, and it goes out
    const d r = T < 0 ? 2.6 * come : 2.6 * exp (-T / .22) + 3.4 * exp (-sq ((T - .03) / .07)); if (r > .15 && away <= 0) { juce::ColourGradient z (juce::Colours::white.withAlpha ((float) cl (.45 * r / 4)), seam, juce::Colours::white.withAlpha (0.0f), seam + pt (r * 2.0 * s, 0), true); g.setGradientFill (z); g.fillEllipse (R ((float) (4 * r * s), (float) (4 * r * s)).withCentre (seam)); g.setColour (juce::Colours::white); g.fillEllipse (R ((float) (1.9 * mn (r, 4) * s), (float) (1.9 * mn (r, 4) * s)).withCentre (seam)); }
    if (T > 0 && T < .20) for (int i = 0; i < 5; ++i) { const int seed = (int) floor (q * 25) * 9 + i * 17; const d an = TAU * i / 5 + 1.0 * (hs (seed) - .5), len = (6 + 9 * hs (seed + 3)) * (1 - .5 * T / .20); juce::Path p; for (int j = 0; j <= 4; ++j) { const d v = j / 4.0, off = j == 0 || j == 4 ? 0 : 3.4 * (hs (seed + j * 5) - .5); const P e = seam + pt ((cos (an) * len * v - sin (an) * off) * s, (sin (an) * len * v + cos (an) * off) * s); j ? p.lineTo (e) : p.startNewSubPath (e); } stroke (g, p, .75 * s, juce::Colours::white.withAlpha ((float) (.9 * (1 - T / .26)))); }   // the little lightning
    if (mode && T > 0 && T < .85) for (int i = 0; i < 22; ++i) { const bool l = i % 2 == 0; const d life = .45 + .40 * hs (i), v = T / life; if (v >= 1) continue; const d an = (l ? PI : 0) + 1.25 * (hs (i + 40) - .5) * 2, sp = (15 + 24 * hs (i + 80)) * (1 - .45 * v) * v; const P e = seam + pt (cos (an) * sp * s, (sin (an) * sp + 9 * v * v) * s); juce::Path p; p.startNewSubPath (e); p.lineTo (e - pt (cos (an) * 3.0 * (1 - v) * s, sin (an) * 3.0 * (1 - v) * s)); stroke (g, p, 1.5 * s, juce::Colours::white.interpolatedWith (l ? red : blue, (float) mn (1, v * 2.2)).withAlpha ((float) (1 - v))); }
}
void zapTile (Graphics& g, R b, int k, d t, int mode)
{
    g.setColour (dark); g.fillRoundedRectangle (b, 10); juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (b.toNearestInt()); const float cy = b.getCentreY(); zapSign (g, { b.getX() + 122, cy }, 2.15, k, t, mode); v12::word (g, "Stitch", R (b.getX() + 236, cy - 24, 110, 48), v12::bf (27), v12::W (.92)); zapSign (g, { b.getRight() - 58, cy }, .82, k, t, mode);
}
const char* zapName (int k) { return shapeNames[k - 1]; }
// ---- Glide after 829: fewer lines, more wobble ----
const char* const glide2Names[] { "829, three lines slide", "The same with two lines", "One line, it bends and wobbles", "One line shoots up and swings out", "Two lines, one after the other", "One line, the wobble runs along it" };
void glide2 (const Pen& p, int k)   // 2 to 6
{
    const d T = p.t < 0 ? 0 : p.t, in = p.t < 0 ? 0 : mn (1, T * 5); auto S = [] (d x) { return x < -7 ? 8.0 : x > 7 ? -8.0 : 8 - 16 * sm ((x + 7) / 14); };
    auto line = [&] (d o, d sway, d bend, d w, d al) { p.fn (-19, 19, [=] (d x) { const d mid = 1 - sq (x / 19); return S ((x - sway) * .85) * .86 + o + bend * mid; }, w, al); };
    switch (k)
    {
        case 2: for (int i = 0; i < 2; ++i) line (5.0 * i - 2.5, 3.4 * sin (TAU * (T / 1.3 - .14 * i)) * in, 0, 3.0, i ? .60 : .95); break;
        case 3: line (0, 5.0 * sin (TAU * T / 1.5) * in, 2.6 * sin (TAU * T / .75 + .6) * in, 3.6, .95); break;
        case 4: { const d q = p.t < 0 ? 9 : fr (T / 2.0) * 2.0, go = p.t < 0 ? 1 : q < 1.7 ? 1 - exp (-5.0 * q) * cos (TAU * 2.0 * q) : 1 - sm ((q - 1.7) / .3); p.fn (-19, 19, [=] (d x) { const d u = cl ((x + 7) / 14); return x < -7 ? 8.0 : 8 - 16 * sm (u) * go; }, 3.6, .95); break; }
        case 5: for (int i = 0; i < 2; ++i) { const d q = T - .22 * i; line (5.0 * i - 2.5, 5.0 * sin (TAU * q / 1.5) * in, 1.8 * sin (TAU * q / .75) * in, 3.0, i ? .60 : .95); } break;
        default: p.fn (-19, 19, [=] (d x) { return S (x * .85) * .86 + 3.0 * in * sin (TAU * (x / 17 - T / .85)) * (.35 + .65 * (1 - sq (x / 19))); }, 3.6, .95); break;
    }
}
const char* glide2Name (int k) { return glide2Names[k - 1]; }
// ---- the note is let go: the echoes stop with it, or ring on ----
const char* const tailWords[][2] { { "Cut", "Ring out" }, { "Hard stop", "Let it ring" }, { "Cut off", "Fade out" }, { "Stop", "Echo on" }, { "Dry end", "Long tail" }, { "Tight", "Open" }, { "Cut tail", "Keep tail" }, { "Stop", "Ring on" }, { "Snap shut", "Drift off" }, { "Lights out", "Afterglow" } };
const char* const tailNames[] { "A wave, chopped or ringing out", "Hits, a wall or echoes", "A hill, a cliff or a slope", "One wave, its copies behind it", "Bars, all gone or getting smaller", "A bracket shuts on it, or stays open", "The line cuts the tail, or lets it past", "Rings that stop at a wall, or run on", "Dots end at a wall, or drift off", "The light goes out, or glows on" };
const char* tailWord (int k, int i) { return tailWords[k - 1][i]; } const char* tailName (int k) { return tailNames[k - 1]; }
void tail (const Pen& p, int k, int i)
{
    const bool on = p.t >= 0; const d per = 1.9, q = on ? fr (p.t / per) * per : 9, cut = 2.0; auto look = [&] (d x0, d x1, d y0, auto f, d al = 1.0, d w = 1.8, d light = 1.0) { if (x1 - x0 < .3) return; std::vector<P> v; for (int j = 0; j <= 90; ++j) { const d x = mix (x0, x1, j / 90.0); v.push_back (p.at (x, y0 - f (x))); } waveLook (p.g, v, p.at (0, y0).y, p.col (al), w * p.s, light, true); };
    auto ring = [] (d x) { const d u = (x + 20) / 40; return 11.5 * exp (-2.1 * u) * sin (TAU * 3.4 * u); }; const d run = on ? mix (-20, 20, cl (q / .95)) : 20, gone = on ? 1 - sm (cl ((q - 1.55) / .3)) : 1, chop = on ? sm (cl ((q - .35) / .09)) : 1;   // chop: the moment it is cut
    auto wall = [&] (d x, d al = .95) { const d y = mix (-26, -12, chop); p.line ({ pt (x, y), pt (x, y + 24) }, 2.4, al * mn (1, chop * 2)); };
    switch (k)
    {
        case 1: if (i == 0) { look (-20, mn (run, cut), 0, ring, gone); wall (cut + 2); } else look (-20, run, 0, ring, gone, 1.8, 1); break;
        case 2: { auto hit = [&] (d x, d h, d al) { p.bar (x - 1.7, -h, 3.4, 2 * h, al, 1.7); }; if (i == 0) { hit (-16, 11, 1); hit (-9, 8, .9 * (on ? cl ((q - .15) / .08) : 1)); p.bar (-1, -12, 3, 24, .95 * chop, 1); for (int j = 0; j < 3; ++j) hit (7 + 6 * j, 6 - 1.6 * j, on ? .20 * (1 - chop) + .10 : .10); } else for (int j = 0; j < 6; ++j) { const d at0 = .15 * j, a = on ? cl ((q - at0) / .08) * gone : 1; hit (-16 + 6.6 * j, 11 * pow (.72, j), a * (1 - .13 * j)); } break; }
        case 3: { auto up = [] (d x) { return x < -14 ? 20 * sm ((x + 20) / 6) : 20.0; }; if (i == 0) { look (-20, mn (run, cut), 10, [&] (d x) { return up (x) - (x > -14 ? .22 * (x + 14) : 0); }, gone); if (! on || run > cut) p.line ({ pt (cut, -6.5), pt (cut, 10) }, 1.8, chop * gone); p.line ({ pt (cut, 10), pt (20, 10) }, 1.6, .45); } else look (-20, run, 10, [&] (d x) { return x < -14 ? up (x) : 20 * exp (-(x + 14) / 11.5); }, gone); break; }
        case 4: { auto one = [] (d x, d x0, d a) { const d u = (x - x0) / 13; return u < 0 || u > 1 ? 0.0 : a * sin (TAU * u) * sin (PI * u); }; if (i == 0) { look (-19, -6, 0, [&] (d x) { return one (x, -19, 14); }); p.line ({ pt (-3, -11), pt (-3, 11) }, 2.4, .95 * chop); for (int j = 1; j < 3; ++j) look (-19 + 12.5 * j, -6 + 12.5 * j, 0, [&] (d x) { return one (x, -19 + 12.5 * j, 14 - 4 * j); }, on ? .30 * (1 - chop) + .13 : .13); } else for (int j = 0; j < 3; ++j) look (-19 + 12.5 * j, -6 + 12.5 * j, 0, [&] (d x) { return one (x, -19 + 12.5 * j, 14 - 4 * j); }, (on ? sm (cl ((q - .28 * j) / .2)) * gone : 1) * (1 - .22 * j)); break; }
        case 5: for (int j = 0; j < 9; ++j) { const d x = -19 + 4.55 * j, h = 22 * exp (-.20 * j); if (i == 0) { const bool keep = j < 5; const d a = keep ? 1 : on ? 1 - chop : 0; p.bar (x, 11 - (keep ? 22 * exp (-.07 * j) : h), 3, keep ? 22 * exp (-.07 * j) : h, .95 * a, 1.5); p.bar (x, 9.4, 3, 1.6, keep ? 0 : .35 * (1 - a), .8); } else { const d a = on ? cl ((q - .10 * j) / .12) : 1; p.bar (x, 11 - h * a, 3, h * a, (1 - .06 * j) * gone, 1.5); } } break;
        case 6: { auto snd = [] (d x) { return 8.0 * exp (-.030 * (x + 20)) * sin (TAU * (x + 14) / 11); }; const d shut = i == 0 ? (on ? mix (22, 4, sm (cl ((q - .30) / .14))) : 4) : 0; auto br = [&] (d x, d dir, d al) { p.line ({ pt (x + 4 * dir, -12), pt (x, -12), pt (x, 12), pt (x + 4 * dir, 12) }, 2.4, al); }; br (-18, 1, .95); if (i == 0) { look (-14, mn (shut - 3.5, 1), 0, snd); br (shut, -1, on ? cl ((q - .22) / .1) : .95); } else look (-14, mn (20, on ? mix (-14, 20, cl (q / .9)) : 20), 0, [&] (d x) { return snd (x) * exp (-.02 * (x + 14)); }, gone); break; }
        case 7: { const d x = on ? (i == 0 ? cut : cut) : cut; if (i == 0) { look (-20, x, 0, ring); look (x, 20, 0, ring, on ? 1 - .82 * chop : .18, 1.6, .5); p.line ({ pt (x, mix (-24, -13, chop)), pt (x, mix (2, 13, chop)) }, 2.6, chop); p.dot (x, -13, 2.6, chop); } else { look (-20, 20, 0, ring); p.line ({ pt (x, -13), pt (x, -9.5) }, 2.6, .8); p.line ({ pt (x, 9.5), pt (x, 13) }, 2.6, .8); if (on) { const d w = mix (-20, 20, fr (p.t / 1.3)); p.dot (w, -ring (w), 2.9, 1); } } break; }
        case 8: { const d g1 = on ? fr (p.t / 1.5) : .62; for (int j = 0; j < 4; ++j) { const d r0 = i == 0 ? 5 * (j + 1) : 5 * (j + 1), v = on ? cl ((g1 * 6 - j) / .9) : 1, al = i == 0 ? (j < 2 ? .95 - .15 * j : 0) : (1 - .20 * j); if (al > 0) p.ring (-14, 0, 4 + r0 * 1.15 + (i == 1 && on ? 1.2 * sin (TAU * (p.t / .9 - .2 * j)) : 0), 2.4, al * v, -.85, .85); } p.dot (-14, 0, 3.4); if (i == 0) p.line ({ pt (4.5, -12), pt (4.5, 12) }, 2.8, .95 * (on ? .55 + .45 * cl (g1 * 4) : 1)); break; }
        case 9: { const int n = i == 0 ? 5 : 9; for (int j = 0; j < n; ++j) { const d u = on ? fr (p.t / 1.7 + j / (d) n) : (j + .5) / n, x = i == 0 ? -19 + 19 * u : -19 + 38 * u, w = (x + 19) / 38, y = 7.5 * exp (-1.1 * w) * sin (TAU * 1.6 * w); p.dot (x, -y, i == 0 ? 2.7 : 2.8 * (1 - .62 * u), i == 0 ? mn (1, mn (u * 6, (1 - u) * 8)) : (1 - .75 * u) * mn (1, u * 8)); } if (i == 0) p.line ({ pt (4, -12), pt (4, 12) }, 2.6, .95); break; }
        default: { const d l = i == 0 ? (on ? (q < .45 ? 1 : 0) : 0) : (on ? exp (-mx (0, q - .3) / .55) : .7); if (l > .01) { juce::ColourGradient z (p.col (.85 * l), p.at (0, 0), p.col (0), p.at (17, 0), true); p.g.setGradientFill (z); p.g.fillEllipse (R (p.at (-17, -17), p.at (17, 17)).getIntersection (R (p.at (-20, -13), p.at (20, 13)))); } p.ring (0, 0, 6.5, 2.4, .95); if (l > .01) p.dot (0, 0, 4.6, .95 * l); if (i == 0) p.line ({ pt (-8.5, 8.5), pt (8.5, -8.5) }, 2.6, on ? 1 - l : 1); else for (int j = 0; j < 8; ++j) { const d a = TAU * j / 8; p.line ({ pt (9.5 * cos (a), 9.5 * sin (a)), pt ((9.5 + 3.0 * (.4 + .6 * l)) * cos (a), (9.5 + 3.0 * (.4 + .6 * l)) * sin (a)) }, 2, .25 + .7 * l); } break; }
    }
}
// ---- Leave as is: nothing is done to the sound (instead of the arrow out of the box) ----
const char* const leaveWords[] { "Leave as is", "Leave as is", "Leave as is", "Keep as is", "Untouched", "Leave as is", "No change", "Leave as is", "Raw", "Original", "As it is" };
const char* const leaveNames[] { "961, the arrow out of the box", "The wave alone, light runs along it", "The wave, and a tick", "In and out, the same", "A real hit, nothing on it", "The wave under a lock", "The wave equals the wave", "The ceilings fade, the wave stays", "Mirrored, like in the editor", "Framed like a picture", "It goes through, nothing happens" };
const char* leaveWord (int k) { return leaveWords[k - 1]; } const char* leaveName (int k) { return leaveNames[k - 1]; }
void leave (const Pen& p, int k)   // 2 to 11
{
    const bool on = p.t >= 0; const d T = on ? p.t : 0; auto look = [&] (d x0, d x1, d y0, auto f, d al = 1.0, d w = 1.9, d light = 1.0, bool mid = true) { std::vector<P> v; for (int j = 0; j <= 90; ++j) { const d x = mix (x0, x1, j / 90.0); v.push_back (p.at (x, y0 - f (x))); } waveLook (p.g, v, p.at (0, y0).y, p.col (al), w * p.s, light, mid); };
    auto big = [] (d x) { return 11.0 * sin (TAU * (x + 20) / 40); }; auto hit = [] (d x) { const d u = cl ((x + 20) / 40); return 12.5 * exp (-1.7 * u) * sin (TAU * 2.6 * pow (u, .85)); }; const d run = on ? fr (T / 1.5) * 1.5 - .2 : -9;
    auto lightOn = [&] (auto f, d w = 2.6) { if (on) p.lit (-20, 20, [&] (d x) { return -f (x); }, w, 1, run, .13); };
    switch (k)
    {
        case 2: look (-20, 20, 0, big, on ? .55 : 1); lightOn (big); break;
        case 3: { look (-20, 8, 0, [&] (d x) { return 9.5 * sin (TAU * (x + 20) / 28); }); const d u = on ? cl ((fr (T / 2.0) * 2.0 - .1) / .45) : 1; juce::Path q; q.startNewSubPath (p.at (10, 1)); if (u < .35) q.lineTo (p.at (10 + 3.2 * u / .35, 1 + 3.6 * u / .35)); else { q.lineTo (p.at (13.2, 4.6)); const d v = (u - .35) / .65; q.lineTo (p.at (13.2 + 7.2 * v, 4.6 - 10 * v)); } p.stroke (q, 2.8, u > .02 ? 1 : 0); break; }
        case 4: { auto small = [] (d x0) { return [x0] (d x) { return 7.5 * sin (TAU * (x - x0) / 14); }; }; look (-20, -6, 0, small (-20), 1, 1.8); look (6, 20, 0, small (6), 1, 1.8); const d m = on ? 1.6 * sin (TAU * T / 1.1) : 0; p.line ({ pt (-3.4 + m, 0), pt (2.6 + m, 0) }, 2); p.tip (3.2 + m, 0, 0, 3.4, 2); break; }
        case 5: look (-20, 20, 0, hit, on ? .60 : 1); lightOn (hit); break;
        case 6: { look (-20, 9, 0, [&] (d x) { return 9.5 * sin (TAU * (x + 20) / 29); }); const d up = on ? 3.4 * mx (0, 1 - sm (cl ((fr (T / 2.2) * 2.2 - .1) / .28))) : 0; juce::Path b; b.addRoundedRectangle (R (p.at (10.4, -.4), p.at (20.6, 8.4)), (float) (1.6 * p.s)); p.g.setColour (p.col (.95)); p.g.fillPath (b); juce::Path z; z.startNewSubPath (p.at (12.6, -.4)); z.lineTo (p.at (12.6, -3.4 - up)); z.cubicTo (p.at (12.6, -8.6 - up), p.at (18.4, -8.6 - up), p.at (18.4, -3.4 - up)); z.lineTo (p.at (18.4, -.4 - up)); p.stroke (z, 2, .95); break; }
        case 7: { auto small = [&] (d x0, d late) { const d k1 = 1 + .22 * (on ? sin (TAU * (T / 1.2 - late)) : 0); return [x0, k1] (d x) { return 7.5 * k1 * sin (TAU * (x - x0) / 13); }; }; look (-20, -7, 0, small (-20, 0), 1, 1.8); look (7, 20, 0, small (7, 0), 1, 1.8); p.line ({ pt (-3.6, -2.6), pt (3.6, -2.6) }, 2.2); p.line ({ pt (-3.6, 2.6), pt (3.6, 2.6) }, 2.2); break; }
        case 8: { const d q = on ? fr (T / 2.0) * 2.0 : 9, a = on ? 1 - sm (cl ((q - .15) / .5)) : .0, away = 4 * (1 - a); look (-20, 20, 0, big); for (int s = -1; s <= 1; s += 2) { const d y = s * (11.5 + away); if (on) p.line ({ pt (-20, y), pt (20, y) }, 1.8, .8 * a); else for (int j = 0; j < 5; ++j) p.line ({ pt (-19 + 8.6 * j, s * 12.5), pt (-15.6 + 8.6 * j, s * 12.5) }, 1.6, .35); } break; }
        case 9: { auto e = [&] (d x) { const d u = cl ((x + 20) / 40), m = on ? .10 * sin (TAU * (1.6 * u - T / 1.1)) : 0; return 11.5 * mx (.06, exp (-2.0 * u) * (.70 + .30 * abs (cos (PI * 4 * u))) * (1 + m)); }; look (-20, 20, 0, e, 1, 1.8, 1, true); look (-20, 20, 0, [&] (d x) { return -e (x); }, 1, 1.8, 1, false); break; }
        case 10: { look (-14, 14, 0, [&] (d x) { return 7.8 * sin (TAU * (x + 14) / 28); }); const d o = on ? 2.4 * exp (-fr (T / 1.8) * 1.8 / .28) : 0; for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) p.line ({ pt (a * (13 + o), b * (12 + o)), pt (a * (19 + o), b * (12 + o)), pt (a * (19 + o), b * (6 + o)) }, 2.2); break; }
        default: { const d m = on ? -T / 1.6 : 0; auto w = [m] (d x) { return 8.8 * sin (TAU * ((x + 20) / 26 + m)); }; look (-20, 20, 0, w); for (int a = -1; a <= 1; a += 2) { p.line ({ pt (0, a * 13), pt (0, a * 10.2) }, 2.6, .95); } p.line ({ pt (0, -9), pt (0, 9) }, 1.2, .35); break; }
    }
}
}
