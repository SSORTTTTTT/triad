// V13, next round (26 Dec, 01:48): no arrows, the words Prev and Next beside the preset's name. Hovered they slide a little that way, get a little bigger and light up; twenty kinds of light. 371 to 390
#include "v12.h"
namespace v12
{
namespace
{
d easeO (d x) { x = cl (x); return 1 - pow (1 - x, 3); } d bump (d x, d w) { return exp (-(x * x) / (w * w)); } d kick (d t, d len) { return t < 0 || t > 5 ? 0 : exp (-t / len); } d knock (d t, d len) { return t < 0 || t > len ? 0 : sin (PI * t / len); }
const juce::Colour ground (0xff050506); constexpr d REST = .56;
juce::Colour ink (d b, juce::Colour c = juce::Colours::white) { return ground.interpolatedWith (c, (float) cl (b)); }
struct Now { int no; d dir, hov, th, tc, t; d on () const { return hov; } };   // dir: -1 Prev, 1 Next; th: since the mouse came; tc: since the click
struct Text { std::vector<juce::Path> l; std::vector<d> x; juce::Path all; d w = 0; };
Text made (const char* what, float size, d spread = 0)   // its letters, round the middle; spread: more room between them
{
    Text o; juce::GlyphArrangement ga; ga.addLineOfText (bf (size, true), what, 0, 0); const auto bb = ga.getBoundingBox (0, -1, true); const int n = ga.getNumGlyphs();
    for (int i = 0; i < n; ++i) { juce::Path q; ga.getGlyph (i).createPath (q); q.applyTransform (juce::AffineTransform::translation ((float) (-bb.getCentreX() + (i - (n - 1) / 2.0) * spread), size * .36f)); o.all.addPath (q); o.x.push_back (q.getBounds().getCentreX()); o.l.push_back (q); } o.w = bb.getWidth() + (n - 1) * spread; return o;
}
template <class F> void across (juce::Graphics& g, const juce::Path& p, d w, d dir, F f) { juce::ColourGradient c (f (0.0), (float) (-dir * w / 2), 0, f (1.0), (float) (dir * w / 2), 0, false); for (int i = 1; i < 24; ++i) c.addColour (i / 24.0, f (i / 24.0)); g.setGradientFill (c); g.fillPath (p); }   // u: 0 where it comes from, 1 where it goes
template <class F> void down (juce::Graphics& g, const juce::Path& p, d h, F f) { juce::ColourGradient c (f (0.0), 0, (float) (-h / 2), f (1.0), 0, (float) (h / 2), false); for (int i = 1; i < 24; ++i) c.addColour (i / 24.0, f (i / 24.0)); g.setGradientFill (c); g.fillPath (p); }
void halo (juce::Graphics& g, const juce::Path& p, juce::Colour c, int r, d al) { if (al > .02) juce::DropShadow (c.withAlpha ((float) cl (al)), r, {}).drawForPath (g, p); }
const char* const names[] { "Turns white", "Light runs through it", "Turns purple", "Letter by letter", "Brightest where it goes", "Neon, purple light round it", "Soft white light round it", "Brushed metal, a light on it", "Chrome", "Prev red, Next blue", "Outline, then filled", "Fills up from below", "Light from above", "Breathes", "Leaves a trail", "Letters move apart", "Comes on like a tube", "Glowing embers", "Red, purple, blue flow through", "Only the edges light up" };
void draw (juce::Graphics& g, const char* what, P at, float size, const Now& n)
{
    const d h = n.hov, run = fr (n.th / 1.25) * 1.8 - .4, cs = n.tc < .45 ? n.tc / .45 * 1.7 - .35 : 9, pur = kick (n.tc, .38), H = size * .95; const auto L = lit (cC), whitePur = juce::Colours::white.interpolatedWith (L, (float) cl (pur * 1.2)); const auto tx = made (what, size, n.no == 16 ? 3.4 * h : 0); const auto& p = tx.all;
    juce::Graphics::ScopedSaveState ks (g); const d k = 1 + .13 * h + .05 * knock (n.tc, .25); g.addTransform (juce::AffineTransform::scale ((float) k).translated ((float) (at.x + n.dir * (7 * h + 6 * knock (n.tc, .28))), at.y));
    auto plain = [&] (d b, juce::Colour c) { g.setColour (ink (b, c)); g.fillPath (p); }; auto toward = [&] (juce::Colour c, d much) { return whitePur.interpolatedWith (c, (float) cl (much)); };
    switch (n.no)
    {
        case 1: plain (mix (REST, 1, h), whitePur); break;
        case 2: across (g, p, tx.w, n.dir, [&] (d u) { return ink (mix (REST, .54 + .60 * bump (u - run, .28), h) + .8 * bump (u - cs, .24), whitePur); }); break;
        case 3: plain (mix (REST, 1, h), toward (L, h)); break;
        case 4: for (size_t i = 0; i < tx.l.size(); ++i) { const d o = n.dir > 0 ? (d) i : (d) (tx.l.size() - 1 - i), a = h * sm (cl ((n.th - .075 * o) / .16)), pop = knock (n.th - .075 * o, .26); juce::Path q (tx.l[i]); q.applyTransform (juce::AffineTransform::translation (0, (float) (-2.2 * pop * h))); g.setColour (ink (mix (REST, 1, a), whitePur)); g.fillPath (q); } break;
        case 5: across (g, p, tx.w, n.dir, [&] (d u) { return ink (mix (REST, .40 + .66 * pow (u, 1.2), h), toward (L, h * u * .55)); }); break;
        case 6: halo (g, p, L, 16, .85 * h); halo (g, p, L, 6, .8 * h); plain (mix (REST, 1, h), toward (L, .18 * h)); break;
        case 7: halo (g, p, juce::Colours::white, 18, .42 * h); halo (g, p, juce::Colours::white, 7, .35 * h); plain (mix (REST, 1, h), whitePur); break;
        case 8: { auto metal = [&] (d v) { return .42 + .40 * (1 - v) + .16 * bump (v - .30, .10) - .10 * bump (v - .62, .12); }; down (g, p, H, [&] (d v) { return ink (metal (v) * mix (.92, 1.12, h), whitePur); }); { juce::Graphics::ScopedSaveState cc (g); g.reduceClipRegion (p); for (int i = 0; i < (int) (H * 1.6); ++i) { const float y = (float) (-H / 2 + i * .62); g.setColour ((hs (i * 3.7) > .5 ? juce::Colours::white : juce::Colours::black).withAlpha ((float) (.03 + .11 * hs (i * 7.1)))); g.fillRect (R ((float) (-tx.w / 2 - 2), y, (float) tx.w + 4, .4f)); } }
                  across (g, p, tx.w, n.dir, [&] (d u) { return whitePur.withAlpha ((float) cl (.95 * h * bump (u - run - .02, .17) + .9 * bump (u - cs, .2) + .35 * pur)); }); break; }
        case 9: down (g, p, H * .82, [&] (d v) { const d s = v < .50 ? mix (.98, .72, v / .50) : v < .60 ? mix (.72, .36, (v - .50) / .10) : mix (.36, .82, (v - .60) / .40); return ink (s * mix (.80, 1.05, h), whitePur); }); across (g, p, tx.w, n.dir, [&] (d u) { return whitePur.withAlpha ((float) cl (.9 * h * bump (u - run, .15) + .9 * bump (u - cs, .2))); }); break;
        case 10: plain (mix (REST, 1, h), toward (lit (n.dir < 0 ? cA : cB), h)); break;
        case 11: g.setColour (ink (mix (.66, 1, h), whitePur)); g.strokePath (p, juce::PathStrokeType ((float) mix (.95, .25, h))); across (g, p, tx.w, n.dir, [&] (d u) { const d a = sm (cl ((h * 1.5 - u) / .4)); return whitePur.withAlpha ((float) a); }); break;
        case 12: { const d level = easeO (n.th / .45) * h, wave_ = .035 * sin (n.t * 7); down (g, p, H * .86, [&] (d v) { const d a = sm (cl ((v - (1 - level * 1.15) + wave_) / .12)); return ink (mix (REST * (1 - .25 * h), 1, a), toward (L, a * (1 - v) * .0 + a * .30)); }); break; }
        case 13: { if (h > .02) { juce::Graphics::ScopedSaveState cc (g); g.addTransform (juce::AffineTransform::scale (1, .16f, 0, (float) (H * .62))); const float r = (float) (tx.w * .78); juce::ColourGradient c (L.withAlpha ((float) (.38 * h)), 0, (float) (H * .62), L.withAlpha (0.0f), r, (float) (H * .62), true); g.setGradientFill (c); g.fillEllipse (R (2 * r, 2 * r).withCentre (pt (0, H * .62))); } down (g, p, H * .86, [&] (d v) { return ink (mix (REST, 1.05 - .72 * pow (v, 1.2), h), toward (L, h * v * .8)); }); break; }
        case 14: { const d b = .5 - .5 * cos (TAU * n.th / 1.3); plain (mix (REST, .72 + .28 * b, h), toward (L, h * (1 - b) * .9)); break; }
        case 15: for (int i = 5; i >= 1; --i) { juce::Path q (p); q.applyTransform (juce::AffineTransform::translation ((float) (-n.dir * 4.6 * i * h), 0)); g.setColour (L.withAlpha ((float) (.34 * h * pow (.68, i - 1)))); g.fillPath (q); } plain (mix (REST, 1, h), whitePur); break;
        case 16: plain (mix (REST, 1, h), whitePur); break;
        case 17: { const d x = n.th; const d f = h < .02 ? 0 : x < .06 ? 1 : x < .13 ? .15 : x < .19 ? .9 : x < .30 ? .10 : x < .34 ? .75 : x < .40 ? .35 : 1; halo (g, p, juce::Colour (0xffe9e2ff), 12, .45 * h * f); plain (mix (REST * (h > .3 ? .7 : 1), 1, h * f), whitePur); break; }
        case 18: { const juce::Colour e1 (0xffff5a3c), e2 (0xffffc27a); for (size_t i = 0; i < tx.l.size(); ++i) { const d w = .5 + .5 * sin (n.t * 5.1 + i * 2.1) * sin (n.t * 3.3 + i * .9); auto q = tx.l[i]; down (g, q, H * .86, [&] (d v) { return ink (mix (REST, .78 + .22 * w, h), toward (e2.interpolatedWith (e1, (float) cl (v * 1.1 + .35 * (1 - w))), h)); }); } break; }
        case 19: across (g, p, tx.w, n.dir, [&] (d u) { const d q = fr (u * .55 - n.th * .38); const auto a = lit (cA), b = L, c = lit (cB); const auto col_ = q < 1 / 3.0 ? a.interpolatedWith (b, (float) (q * 3)) : q < 2 / 3.0 ? b.interpolatedWith (c, (float) (q * 3 - 1)) : c.interpolatedWith (a, (float) (q * 3 - 2)); return ink (mix (REST, 1, h), toward (col_, h)); }); break;
        case 20: { g.setColour (ink (mix (REST, .20, h), whitePur)); g.fillPath (p); if (h > .02 || pur > .02) { juce::Path o; juce::PathStrokeType (1.15f).createStrokedPath (o, p); across (g, o, tx.w, n.dir, [&] (d u) { return whitePur.withAlpha ((float) cl (h * (.45 + .6 * bump (u - run, .24)) + pur * .6)); }); } break; }
        default: break;
    }
}
}
int words14 (const juce::File& out, const juce::String& what)   // words|film or still time|scale
{
    const auto args = juce::StringArray::fromTokens (what, "|", ""); const bool film = args[1] == "film"; const int fps = 25, cw = 474, chh = 112, W0 = 2 * cw + 20, H0 = 10 * chh + 22; const d len = 6.4; const d sc = args.size() > 2 ? args[2].getDoubleValue() : 1;
    struct Go { bool right; d in, click, out_; }; const Go first { true, .7, 2.05, 2.8 }, second { false, 3.4, 4.75, 5.5 }; Frames f { out.getChildFile ("words") }; f.dir.deleteRecursively();
    for (int m = 0; m < (film ? (int) (len * fps) : 1); ++m)
    {
        const d t = film ? m / (d) fps : args[1].getDoubleValue(); auto im = canvas (W0, H0, sc); juce::Graphics g (im); if (sc > 1) g.addTransform (juce::AffineTransform::scale ((float) sc)); g.fillAll (ground);
        for (int i = 0; i < 20; ++i)
        {
            const d x0 = 18 + (i % 2) * cw, y0 = 10 + (i / 2) * chh, y = y0 + 66, c = x0 + 222, xl = c - 145, xr = c + 145; word (g, juce::String (371 + i), R ((float) x0, (float) y0 + 2, 44, 22), bf (14, true), W (.95)); word (g, names[i], R ((float) x0 + 40, (float) y0 + 2, 300, 22), bf (14), W (.5));
            for (auto& q : { first, second }) { const d hov = sm (cl ((t - q.in) / .20)) * (1 - sm (cl ((t - q.out_) / .26))), tc = t >= q.click ? t - q.click : 99; draw (g, q.right ? "Next" : "Prev", pt (q.right ? xr : xl, y), 21.0f, { i + 1, q.right ? 1.0 : -1.0, hov, mx (0, t - q.in), tc, t }); }
            const bool later = t >= second.click; const d u = later ? t - second.click : t - first.click, dir = later ? -1 : 1, e = easeO (u / .42); const char* was = later ? "Soft Punch" : "Init"; const char* is = later ? "Init" : "Soft Punch"; const auto fnt = bf (26, true); auto name = [&] (const char* s, d x, d al) { word (g, s, R ((float) (c - 120 + x), (float) y - 22, 240, 40), fnt, W (.96 * al), M); };
            if (u < 0) name (was, 0, 1); else { name (was, -dir * 40 * e, 1 - sm (cl (u / .15))); name (is, dir * 40 * (1 - e), sm (cl ((u - .13) / .2))); }
            const d pos = later ? 1 - easeO ((t - second.click) / .4) : easeO ((t - first.click) / .4); for (int k = 0; k < 5; ++k) { g.setColour (W (.22)); g.fillEllipse (R (4.6f, 4.6f).withCentre (pt (c + (k - 2) * 14, y + 29))); } g.setColour (lit (cC)); g.fillRoundedRectangle (R ((float) (9 + 7 * sin (PI * fr (mn (.999, pos)))), 5.2f).withCentre (pt (c + (pos - 2) * 14, y + 29)), 2.6f);
            d cx = c, cy = 44; auto go = [&] (d a0, d b0, d x, d yy) { const d v = sm (cl ((t - a0) / (b0 - a0))); cx = mix (cx, x, v); cy = mix (cy, yy, v); }; go (.25, .7, xr + 16, 14); go (2.9, 3.4, xl + 10, 14); go (5.6, 6.1, c, 44); cursor (g, cx, y + cy, 1.0);
        }
        if (film) f.add (im); else savePng (im, out.getChildFile ("words.png"));
    }
    return 0;
}
}
