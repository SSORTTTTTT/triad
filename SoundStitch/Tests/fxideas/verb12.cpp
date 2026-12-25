// Reverb for V12: between "plate shimmers after the hit" and "scattered drops become rain". Six ways, each following the Mix knob.
#include "kit.h"
namespace fxi
{
namespace
{
struct Drop { d x, y, t, life, size, on; };
std::vector<Drop> drops;
// drops on a sheet (-1..1 both ways): a light mix lands one on every beat, turned up more and more fall in between, and ring longer
void land (int most, d lifeLo, d lifeHi)
{
    drops.clear(); const d gold = 0.61803398875; const int R = 2; const d count = 4 + (most - 4) * pow (a, 1.4), life = mix (lifeLo, lifeHi, a);
    for (int i = 0; i < most; ++i)
    {
        const d on = cl (count - i); if (on <= 0) break;
        const d ph = i < 4 ? i / 4.0 : fr (i * gold + .11), s = R * p * 1.0 + ph; const int round = (int) floor (s) % R; const d t = fr (s);
        if (t > life) continue;
        drops.push_back ({ -.92 + 1.84 * fr (hs (i * 3 + 7) + round * .37 + i * .013), -.9 + 1.8 * fr (hs (i * 5 + 11) + round * .53), t / life, life, i < 4 ? 1.0 : mix (.75, .5, a) * (.7 + .6 * hs (i + 3)), on });
    }
}
// how far the sheet is pushed at a place, and how much is going on there
d fresh = 0;   // ...of drops that have only just landed: that is where it turns white
d push (d x, d y, d& stir)
{
    d h = 0; stir = 0; fresh = 0; const d calm = mix (1, .62, a);
    for (const auto& q : drops)
    {
        const d r = sqrt (pow (x - q.x, 2) + .55 * pow (y - q.y, 2)), front = 1.15 * pow (q.t, .8) * (.55 + .45 * q.size), w = .13 + .16 * q.t;
        const d e = q.on * q.size * pow (1 - q.t, 1.3) * (exp (-pow ((r - front) / w, 2)) + (r < front ? .3 * a * exp (-1.4 * (front - r)) : 0));
        if (e < .004) continue;
        h += e * sin (TAU * 4.2 * (r - front)); stir += e; fresh += e * exp (-q.t * q.life * 9);
    }
    stir = 1 - exp (-1.25 * stir); fresh = cl (fresh * 1.5 - .25); return h * calm;
}
inline P place (d x, d v, d lift) { const d w = 72 + 34 * v; return pt (x * w, -43 + 88 * pow (v, 1.25) - lift * (5.5 + 6 * v)); }   // the sheet lying in the room
void impacts (d big)
{
    for (const auto& q : drops)
    {
        const d k = exp (-q.t * q.life * 13) * q.on; if (k < .05) continue;
        const d v = (q.y + 1) / 2; const P o = place (q.x, v, 0); const d s = (.5 + .6 * v) * big * (.6 + .4 * q.size);
        hal (o.x, o.y, 12 * s, k * .55, 1); ov (o.x, o.y, 2.4 * s * k + .3, 1.3 * s * k + .2, k, 1.8, 1);
    }
}
void plate (int rows, int cols, bool both)
{
    std::vector<P> at ((size_t) (rows * cols)); std::vector<d> st (at.size()), nw (at.size());
    for (int j = 0; j < rows; ++j) for (int i = 0; i < cols; ++i) { const d v = (d) j / (rows - 1), x = -1 + 2.0 * i / (cols - 1); d e; const d h = push (x, v * 2 - 1, e); at[(size_t) (j * cols + i)] = place (x, v, h); st[(size_t) (j * cols + i)] = e; nw[(size_t) (j * cols + i)] = fresh; }
    // each line in one stroke, its light running along it
    auto stroke = [&] (int first, int step, int count, bool across, d depth0, d depth1)
    {
        juce::Path q; const P z0 = at[(size_t) first], z1 = at[(size_t) (first + step * (count - 1))]; juce::ColourGradient g (C (0, 0), z0, C (0, 0), z1, false); g.clearColours();
        for (int k = 0; k < count; ++k)
        {
            const auto m = (size_t) (first + step * k); k ? q.lineTo (at[m]) : q.startNewSubPath (at[m]);
            const d u = (d) k / (count - 1), e = st[m], f = nw[m]; if (across && k % 2 && k + 1 < count) continue;
            g.addColour (cl (u), col.interpolatedWith (juce::Colours::white, (float) cl (f * 1.1)).withAlpha ((float) cl ((.17 + .8 * pow (mx (e, f), .8)) * (.55 + .45 * mix (depth0, depth1, u)))));
        }
        G->setGradientFill (g); G->strokePath (q, juce::PathStrokeType (1.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    for (int j = 0; j < rows; ++j) { const d v = (d) j / (rows - 1); stroke (j * cols, 1, cols, true, v, v); }
    if (both) for (int i = 0; i < cols; i += 5) stroke (i, cols, rows, false, 0, 1);
}
void rings (d soft)
{
    for (const auto& q : drops)
        for (int r = 0; r < 3; ++r)
        {
            const d g = q.t - r * .13; if (g <= 0) continue; const d v = (q.y + 1) / 2, dep = .5 + .55 * v; const P o = place (q.x, v, 0);
            ov (o.x, o.y, (2 + 36 * pow (g, .8)) * dep * q.size, (1 + 15 * pow (g, .8)) * dep * q.size, soft * q.on * pow (1 - q.t, 1.2) * (r == 0 ? 1 : r == 1 ? .6 : .35), 1.3, r == 0 && q.t < .12);
        }
}
}
void verb (int k)
{
    switch (k)
    {
        case 0: land (26, .55, 1.0); plate (13, 90, false); impacts (1); break;                                   // drops on a plate of lines
        case 1: land (26, .55, 1.0); plate (15, 76, true); impacts (1); break;                                    // a net
        case 2:                                                                                                    // a field of dots
            land (24, .55, 1.0);
            for (int j = 0; j < 17; ++j) for (int i = 0; i < 43; ++i) { const d v = j / 16.0, x = -1 + 2 * (i + (j % 2) * .5) / 42.5; d e; const d h = push (x, v * 2 - 1, e); const P o = place (x, v, h); dt (o.x, o.y, (.45 + .35 * v) + 1.25 * e * (.6 + .4 * v), .2 + .75 * pow (e, .8)); if (fresh > .05) dt (o.x, o.y, .5 + 1.2 * fresh, fresh, 1); }
            impacts (.9); break;
        case 3: { land (34, .5, .9); auto all = drops; for (auto& q : drops) q.size *= .7; const d keep = a; plate (12, 70, false); juce::ignoreUnused (keep); rings (.95); impacts (.8); break; }   // rings over a shimmering plate
        case 4:                                                                                                    // one big hit, and the drops it throws land after it
        {
            drops.clear(); const d t = F (2), T = mix (.5, 1, a); if (t < T) drops.push_back ({ 0, .05, t / T, T, 1.7, 1 });
            const d count = 8 + 60 * pow (a, 1.1);
            for (int i = 0; i < 68; ++i) { const d on = cl (count - i); if (on <= 0) break; const d r = .25 + .85 * sqrt (hs (i + 5)), th = TAU * fr (i * .61803 + .2), land_ = .06 + .62 * pow (r, 1.2) + .1 * hs (i + 9), life = .34; const d u = fr (t - land_ + 1); if (u < life) drops.push_back ({ cl (r * cos (th) * 1.05, -.98, .98), cl (r * sin (th), -.95, .95), u / life, life, .6 + .3 * hs (i + 2), on * (1 - .35 * r) }); }
            plate (13, 84, false); impacts (1); break;
        }
        default:                                                                                                   // rings that break up into glitter
            land (30, .6, 1.0);
            for (size_t n = 0; n < drops.size(); ++n)
            {
                const auto& q = drops[n]; const d v = (q.y + 1) / 2, dep = .5 + .55 * v; const P o = place (q.x, v, 0); const int m = 46;
                for (int r = 0; r < 2; ++r) { const d g = q.t - r * .16; if (g <= 0) continue; const d R = (2 + 44 * pow (g, .8)) * dep * q.size;
                    for (int i = 0; i < m; ++i) { const d z = hs (i * 7.1 + n * 3.3 + r), wob = 1 + (z - .5) * .5 * g, th = TAU * (i + z * g) / m, tw = .5 + .5 * sin (TAU * (6 * p * 2 + z * 9)); dt (o.x + R * wob * cos (th), o.y + .42 * R * wob * sin (th), .55 + .45 * tw * (1 - g), q.on * pow (1 - q.t, 1.1) * mix (1, .15 + .95 * tw, cl (g * 2.2)) * (r ? .55 : 1), tw > .9); } }
            }
            impacts (1); break;
    }
}
}
int verbMock (const juce::String& outDir)
{
    using namespace fxi; using namespace ss::ui; juce::ScopedJuceInitialiser_GUI gui; nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4); col = juce::Colour (0xffb466e0).brighter (0.12f);
    const auto W = juce::Colours::white; const int nf = 200, w = 1200, h = 1010; juce::File dir (outDir); dir.createDirectory();
    const char* nm[] { "Drops on a plate", "Drops on a net", "Drops on a field of dots", "Rings over a shimmering plate", "One hit throws the drops", "Rings break into glitter" };
    for (int f = 0; f < nf; ++f)
    {
        juce::Image im (juce::Image::RGB, w, h, true); juce::Graphics g (im); G = &g; g.fillAll (juce::Colours::black);
        const d u = (d) f / nf; a = sm (cl (1.08 * (.5 - .5 * cos (TAU * u)))) * .94 + .06; p = fr (2 * u);
        for (int i = 0; i < 6; ++i)
        {
            const juce::Rectangle<float> c (10.0f + (i % 2) * 595, 10.0f + (i / 2) * 333, 585, 325); g.setColour (juce::Colour (0xff08080a)); g.fillRoundedRectangle (c, 14);
            { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (c.withHeight (286).toNearestInt()); g.addTransform (juce::AffineTransform::scale (2.5f).translated (c.getCentreX(), c.getY() + 146)); verb (i); }
            g.setColour (W.withAlpha (.9f)); g.setFont (body (16.0f, true)); g.drawText (juce::String (i + 1) + "   " + nm[i], c.withTop (c.getBottom() - 38).reduced (18, 0), juce::Justification::centredLeft);
            g.setColour (col.brighter (.3f)); g.drawText ("Mix " + juce::String (juce::roundToInt ((a - .06) / .94 * 100)) + "%", c.withTop (c.getBottom() - 38).reduced (18, 0), juce::Justification::centredRight);
        }
        auto fi = dir.getChildFile ("v_" + juce::String (f).paddedLeft ('0', 4) + ".png"); fi.deleteFile(); juce::FileOutputStream o (fi); juce::PNGImageFormat png; png.writeImageToStream (im, o);
    }
    return 0;
}
