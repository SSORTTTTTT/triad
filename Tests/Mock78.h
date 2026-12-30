#pragma once
// 960 to 969 (30 December 2026, 23:38): everything under the display ("from where it says like pre-post band live, all that stuff, band one") "looks a little drab. Maybe it's just the way the text looks ... maybe it's the font"; "do like 10 different mockups";
// "Give about half of them some kind of bordering, and then give half of them a bit more of an abstraction, like different menus from other plugins that I said I liked". The same buttons and functions as now. 960 to 964: borders. 965 to 969: freer.
#include "Mock77.h"
#include "../Source/TriadSigns.h"
namespace mock78
{
using namespace mock77; namespace ink = triad::ink;
struct Fx { S name; float mix; bool lfo = false, on = true; float now = 0; };
struct Band { S name, from, to; std::vector<Fx> fx; float vol, mix; C c; float level = 0, hold = 0, held = 0; float x = 0; };
struct Now { std::vector<Band> b; double t = 0; float in = 0, out = 0; };
using J = juce::Justification;
inline C w_ (float a) { return st::quiet (a); }
inline float wideOf (const juce::Font& f, const S& s) { return juce::GlyphArrangement::getStringWidth (f, s); }
inline float say (G& g, const S& s, float x, float y, const juce::Font& f, C c, J j = J::centredLeft, float room = 260) { g.setFont (f); g.setColour (c); const R r = j == J::centredLeft ? R (x, y - 14, room, 28) : j == J::centredRight ? R (x - room, y - 14, room, 28) : R (x - room / 2, y - 14, room, 28); g.drawText (s, r, j, true); return x + juce::jmin (room, wideOf (f, s)); }
inline void icon (G& g, const S& type, P c, float size, C k) { ink::effectIcon() (g, R (size, size).withCentre (c), type, k); }
inline void lfoSign (G& g, P c, C k, float s = 1) { triad::ui::IconButton::drawIcon (g, triad::ui::IconButton::Icon::lfo, R (14 * s, 9 * s).withCentre (c), k); }
inline void lock (G& g, P c, const Band& b, int i, float size = .5f) { triad::signs::drawSign (g, triad::signs::Sign::lock, c, size, st::paper().withAlpha (.42f), b.c, i, false, -1.0); }
inline void plus (G& g, P c, float arm, C k, float th = 1.4f) { g.setColour (k); g.fillRoundedRectangle (R (arm * 2, th).withCentre (c), th / 2); g.fillRoundedRectangle (R (th, arm * 2).withCentre (c), th / 2); }
inline void arc (G& g, P c, float r, float from, float to, C k, float th) { Path p; p.addCentredArc (c.x, c.y, r, r, 0, from, to, true); g.setColour (k); g.strokePath (p, St (th, St::curved, St::rounded)); }
inline constexpr float a0 = -juce::MathConstants<float>::pi * .75f, a1 = juce::MathConstants<float>::pi * .75f;
inline void ring (G& g, P c, float r, float v, C k, float th, bool on = true) { arc (g, c, r, a0, a1, w_ (.13f), th); if (v > .004f) { if (on) { arc (g, c, r, a0, a0 + (a1 - a0) * v, k.withAlpha (.16f), th * 2.8f); } arc (g, c, r, a0, a0 + (a1 - a0) * v, on ? k : w_ (.30f), th); } }
inline S pc (float v) { return S (juce::roundToInt (v * 100)) + "%"; }
inline void shade (G& g, R r, C top, C bottom, float round) { g.setGradientFill (juce::ColourGradient (top, 0, r.getY(), bottom, 0, r.getBottom(), false)); g.fillRoundedRectangle (r, round); }
// The row over the bands: Pre, Post, + Band, Live; In, Out, Lat, CPU. style 0: words, 1: each in a thin pill, 2: in one bar, 3: large and light.
inline void topRow (G& g, const Now& n, float y, int style, C lamp)
{
    const auto f = style == 3 ? st::light (17.0f) : st::body (13.0f, true), small = st::body (12.0f, true); const S left[] { "Pre", "Post", "+ Band", "Live" }; float x = style == 3 ? 28.0f : 40.0f; juce::ignoreUnused (lamp);
    if (style == 2) { const R bar (24, y - 17, 952, 34); g.setColour (C (0xff0d0d10)); g.fillRoundedRectangle (bar, 10); g.setColour (st::paper().withAlpha (.10f)); g.drawRoundedRectangle (bar.reduced (.5f), 10, 1); }
    for (int i = 0; i < 4; ++i)
    {
        const float wd = wideOf (f, left[i]); if (style == 1) { const R p (x - 14, y - 13, wd + 28, 26); g.setColour (st::paper().withAlpha (.20f)); g.drawRoundedRectangle (p.reduced (.5f), 13, 1); } say (g, left[i], x, y, f, w_ (style == 3 ? .72f : .74f)); x += wd + (style == 1 ? 40.0f : style == 3 ? 34.0f : 38.0f);
        if (style == 2 && i < 3) { g.setColour (st::paper().withAlpha (.10f)); g.fillRect (x - 20, y - 8, 1.0f, 16.0f); }
    }
    const std::pair<S, S> right[] { { "In", S (n.in, 1) }, { "Out", S (n.out, 1) }, { "Lat", "1.3 ms" }, { "CPU", "3%" } }; float r = 962 - (style == 2 ? 4.0f : 0.0f);
    for (int i = 4; --i >= 0;) { const auto v = style == 3 ? st::light (17.0f) : st::body (13.0f, true); say (g, right[i].second, r, y, v, w_ (.92f), J::centredRight); r -= i == 0 || i == 1 ? 32.0f : i == 2 ? 44.0f : 22.0f; r -= 6; say (g, right[i].first, r, y, small, w_ (.42f), J::centredRight); r -= wideOf (small, right[i].first) + 28; }
}
// Volume and mix at the foot, as they are now; frames and lights go round them.
inline void volume (G& g, const Band& b, float x, float y, float wide, bool word = true, float cap = .8f)
{
    if (word) { say (g, "Volume", x, y - 18, st::body (12.0f, true), w_ (.55f)); say (g, "0.0 dB", x + wide, y - 18, st::body (12.0f, true), w_ (.85f), J::centredRight); } st::drawFaderLine (g, R (x, y - 1.5f, wide, 3), b.vol, b.c, 0, cap); st::drawFaderCap (g, { x + wide * b.vol, y }, cap, 0);
    const R m (x, y + 14, wide, 2); g.setColour (st::paper().withAlpha (.07f)); g.fillRoundedRectangle (m, 1); g.setColour (b.c.withAlpha (.62f)); g.fillRoundedRectangle (m.withWidth (wide * b.level), 1); g.setColour (b.c.brighter (.3f)); g.fillRect (x + wide * b.hold - .75f, y + 13, 1.5f, 4.0f);
}
inline void mixKnob (G& g, const Band& b, float x, float y) { st::drawKnob (g, { x, y }, 11, b.mix, b.c, 0); say (g, "Mix", x + 22, y - 9, st::body (13.0f, true), b.c); say (g, pc (b.mix), x + 22, y + 9, st::body (13.0f, true), w_ (.88f)); }
inline void words (G& g, const Band& b, int i, float right, float y, bool withLock = true) { const auto f = st::body (13.0f, true); say (g, S::fromUTF8 ("\xc2\xb7\xc2\xb7\xc2\xb7"), right, y, f, w_ (.60f), J::centredRight); say (g, "Solo", right - 26, y, f, w_ (.66f), J::centredRight); say (g, "Mute", right - 66, y, f, w_ (.66f), J::centredRight); if (withLock) lock (g, { right - 110, y - 1 }, b, i); }
inline S range (const Band& b) { return b.from + S::fromUTF8 (" \xe2\x80\x93 ") + b.to; }
inline void rowRight (G& g, const Band& b, const Fx& f, float right, float y) { const float k = f.on ? 1.0f : .45f; st::drawGrip (g, { right - 8, y }, w_ (.36f)); st::drawKnob (g, { right - 34, y }, 9.5f, f.now, f.on ? b.c : w_ (.4f), 0); say (g, pc (f.now), right - 50, y, st::body (12.0f, true), w_ (.70f * k), J::centredRight); lfoSign (g, { right - 98, y }, f.lfo ? b.c : w_ (.26f)); }
inline float cx (int i) { return 24.0f + 320.0f * (float) i; } inline constexpr float cw = 312;

// ---- 960: a thin frame round each band; its name and its buttons stand in the frame's line.
inline void m960 (G& g, Now& n)
{
    topRow (g, n, 433, 1, n.b[0].c);
    for (int i = 0; i < 3; ++i)
    {
        auto& b = n.b[(size_t) i]; const R r (cx (i), 474, cw, 206); shade (g, r, b.c.withAlpha (.055f), b.c.withAlpha (.0f), 13); g.setColour (b.c.withAlpha (.42f)); g.drawRoundedRectangle (r.reduced (.5f), 13, 1.1f); const auto big = st::light (20.0f), f = st::body (12.5f, true);
        const float nw = wideOf (big, b.name), rw = wideOf (f, range (b)); g.setColour (juce::Colours::black); g.fillRect (R (r.getX() + 16, r.getY() - 3, nw + rw + 32, 6)); const float wr = r.getRight() - 16; g.fillRect (R (wr - 134, r.getY() - 3, 142, 6)); say (g, b.name, r.getX() + 24, r.getY() - 1, big, b.c); say (g, range (b), r.getX() + 24 + nw + 12, r.getY(), f, w_ (.50f)); words (g, b, i, wr, r.getY() - 1);
        for (size_t k = 0; k < b.fx.size(); ++k) { const auto& x = b.fx[k]; const float y = r.getY() + 36 + 33 * (float) k; triad::ui::drawOnLight (g, { r.getX() + 20, y }, b.c, x.on); icon (g, x.name, { r.getX() + 46, y }, 19, x.on ? b.c : w_ (.35f)); say (g, x.name, r.getX() + 64, y, st::body (14.5f, true), w_ (x.on ? .95f : .45f)); rowRight (g, b, x, r.getRight() - 10, y); }
        if (b.fx.size() < 3) plus (g, { r.getCentreX(), r.getY() + 36 + 33 * (float) b.fx.size() }, 6, w_ (.5f)); g.setColour (b.c.withAlpha (.18f)); g.fillRect (r.getX() + 16, r.getBottom() - 72, cw - 32, 1.0f); volume (g, b, r.getX() + 20, r.getBottom() - 28, 176); mixKnob (g, b, r.getX() + 234, r.getBottom() - 34);
    }
}
// ---- 961: Triad's own four corners round every band; they light up with its sound.
inline void m961 (G& g, Now& n)
{
    topRow (g, n, 431, 0, n.b[0].c);
    for (int i = 0; i < 3; ++i)
    {
        auto& b = n.b[(size_t) i]; const R r (cx (i) + 2, 454, cw - 4, 226); const float lit = juce::jlimit (0.0f, 1.0f, (b.level - .35f) * 1.7f); ink::drawFrame (g, r, b.c.withAlpha (.20f + .16f * lit), 26, 5.0f); ink::drawFrame (g, r, b.c.interpolatedWith (juce::Colours::white, .25f * lit).withAlpha (.62f + .38f * lit), 26, 2.0f);
        const float nx = say (g, b.name, r.getX() + 20, r.getY() + 25, st::light (23.0f), b.c); say (g, range (b), r.getX() + 21, r.getY() + 46, st::body (12.0f, true), w_ (.46f)); juce::ignoreUnused (nx); words (g, b, i, r.getRight() - 18, r.getY() + 26);
        for (size_t k = 0; k < b.fx.size(); ++k) { const auto& x = b.fx[k]; const float y = r.getY() + 76 + 30 * (float) k; icon (g, x.name, { r.getX() + 30, y }, 20, x.on ? b.c : w_ (.30f)); say (g, x.name, r.getX() + 52, y, st::light (16.0f), w_ (x.on ? .98f : .42f)); rowRight (g, b, x, r.getRight() - 14, y); }
        if (b.fx.size() < 3) plus (g, { r.getX() + 30, r.getY() + 76 + 30 * (float) b.fx.size() }, 6, w_ (.5f)); volume (g, b, r.getX() + 22, r.getBottom() - 33, 172); mixKnob (g, b, r.getX() + 236, r.getBottom() - 39);
    }
}
// ---- 962: the frame has the shape of the band in the display: low, middle, high.
inline float response (int i, float u) { const auto up = [] (float z) { return 1 / (1 + std::exp (-z)); }; return (i > 0 ? up ((u - .16f) * 24) : 1.0f) * (i < 2 ? up ((.84f - u) * 24) : 1.0f); }
inline void m962 (G& g, Now& n)
{
    topRow (g, n, 429, 0, n.b[0].c);
    for (int i = 0; i < 3; ++i)
    {
        auto& b = n.b[(size_t) i]; const R r (cx (i), 450, cw, 230); Path top; const float hill = 52; for (int k = 0; k <= 80; ++k) { const float u = (float) k / 80, y = r.getY() + (1 - response (i, u)) * hill; k == 0 ? top.startNewSubPath (r.getX() + (i == 0 ? 12.0f : 0.0f), y) : top.lineTo (r.getX() + juce::jlimit (i == 0 ? 12.0f : 0.0f, i == 2 ? cw - 12 : cw, u * cw), y); }
        Path all (top); if (i == 2) all.quadraticTo (r.getRight(), r.getY(), r.getRight(), r.getY() + 12); all.lineTo (r.getRight(), r.getBottom() - 12); all.quadraticTo (r.getRight(), r.getBottom(), r.getRight() - 12, r.getBottom()); all.lineTo (r.getX() + 12, r.getBottom()); all.quadraticTo (r.getX(), r.getBottom(), r.getX(), r.getBottom() - 12); if (i == 0) { all.lineTo (r.getX(), r.getY() + 12); all.quadraticTo (r.getX(), r.getY(), r.getX() + 12, r.getY()); } all.closeSubPath();
        g.setGradientFill (juce::ColourGradient (b.c.withAlpha (.20f + .10f * b.level), 0, r.getY(), b.c.withAlpha (.025f), 0, r.getY() + 170, false)); g.fillPath (all); g.setGradientFill (juce::ColourGradient (b.c.withAlpha (.85f), 0, r.getY(), b.c.withAlpha (.14f), 0, r.getY() + 130, false)); g.strokePath (all, St (1.3f));
        const float mid = r.getCentreX() + (i == 0 ? -22.0f : i == 2 ? 22.0f : 0.0f); const auto big = st::light (21.0f); const auto f = st::body (12.0f, true); const float both = wideOf (big, b.name) + 12 + wideOf (f, range (b)); say (g, b.name, mid - both / 2, r.getY() + 21, big, b.c.brighter (.15f)); say (g, range (b), mid + both / 2, r.getY() + 22, f, w_ (.62f), J::centredRight);
        for (size_t k = 0; k < b.fx.size(); ++k) { const auto& x = b.fx[k]; const float y = r.getY() + 62 + 31 * (float) k; triad::ui::drawOnLight (g, { r.getX() + 20, y }, b.c, x.on); icon (g, x.name, { r.getX() + 46, y }, 19, x.on ? b.c : w_ (.35f)); say (g, x.name, r.getX() + 64, y, st::body (14.5f, true), w_ (x.on ? .95f : .45f)); rowRight (g, b, x, r.getRight() - 10, y); }
        if (b.fx.size() < 3) plus (g, { r.getCentreX(), r.getY() + 62 + 31 * (float) b.fx.size() }, 6, w_ (.5f));
        volume (g, b, r.getX() + 18, r.getBottom() - 30, 126); st::drawKnob (g, { r.getX() + 172, r.getBottom() - 34 }, 11, b.mix, b.c, 0); say (g, pc (b.mix), r.getX() + 190, r.getBottom() - 34, st::body (12.5f, true), w_ (.85f)); const float yy = r.getBottom() - 34; say (g, S::fromUTF8 ("\xc2\xb7\xc2\xb7\xc2\xb7"), r.getRight() - 14, yy, f, w_ (.6f), J::centredRight); say (g, "S", r.getRight() - 38, yy, st::body (13.0f, true), w_ (.68f), J::centredRight); say (g, "M", r.getRight() - 56, yy, st::body (13.0f, true), w_ (.68f), J::centredRight); lock (g, { r.getRight() - 81, yy - 1 }, b, i, .44f);
    }
}
// ---- 963: panes of dark glass, lit from the display above them; every effect on its own strip.
inline void m963 (G& g, Now& n)
{
    topRow (g, n, 432, 2, n.b[0].c);
    for (int i = 0; i < 3; ++i)
    {
        auto& b = n.b[(size_t) i]; const R r (cx (i), 458, cw, 222); g.setColour (C (0xff0b0b0e)); g.fillRoundedRectangle (r, 14); { G::ScopedSaveState z (g); Path p; p.addRoundedRectangle (r, 14); g.reduceClipRegion (p); g.setGradientFill (juce::ColourGradient (b.c.withAlpha (.17f + .17f * b.level), r.getCentreX(), r.getY() - 20, b.c.withAlpha (.0f), r.getCentreX(), r.getY() + 112, true)); g.fillRect (r); }
        g.setGradientFill (juce::ColourGradient (st::paper().withAlpha (.24f), 0, r.getY(), st::paper().withAlpha (.06f), 0, r.getY() + 90, false)); g.drawRoundedRectangle (r.reduced (.5f), 14, 1); const float nx = say (g, b.name, r.getX() + 16, r.getY() + 23, st::light (20.0f), b.c.brighter (.1f)); say (g, range (b), nx + 10, r.getY() + 24, st::body (12.0f, true), w_ (.52f)); words (g, b, i, r.getRight() - 14, r.getY() + 23);
        for (int k = 0; k < 3; ++k)
        {
            const R s (r.getX() + 9, r.getY() + 42 + 36 * (float) k, cw - 18, 32); if (k >= (int) b.fx.size()) { if (k == (int) b.fx.size()) { g.setColour (st::paper().withAlpha (.10f)); Path o; o.addRoundedRectangle (s.reduced (.5f), 9); const float d[] { 4, 5 }; St (1).createDashedStroke (o, o, d, 2); g.fillPath (o); plus (g, s.getCentre(), 5.5f, w_ (.45f)); } continue; } const auto& x = b.fx[(size_t) k];
            g.setColour (st::paper().withAlpha (.055f)); g.fillRoundedRectangle (s, 9); if (x.on) { G::ScopedSaveState z (g); Path p; p.addRoundedRectangle (s, 9); g.reduceClipRegion (p); g.setGradientFill (juce::ColourGradient (b.c.withAlpha (.20f), s.getX(), 0, b.c.withAlpha (.0f), s.getX() + 110, 0, false)); g.fillRect (s); }
            const float y = s.getCentreY(); icon (g, x.name, { s.getX() + 21, y }, 19, x.on ? b.c.brighter (.15f) : w_ (.32f)); say (g, x.name, s.getX() + 42, y, st::body (14.0f, true), w_ (x.on ? .95f : .42f)); rowRight (g, b, x, s.getRight() - 5, y);
        }
        volume (g, b, r.getX() + 18, r.getBottom() - 27, 186); mixKnob (g, b, r.getX() + 238, r.getBottom() - 31);
    }
}
// ---- 964: one frame round all of it, ruled like a mixing desk's sheet.
inline void m964 (G& g, Now& n)
{
    const R all (24, 416, 952, 264); const auto rule = st::paper().withAlpha (.13f); topRow (g, n, 434, 0, n.b[0].c); const float col = 952 / 3.0f;
    for (int i = 0; i < 3; ++i)
    {
        auto& b = n.b[(size_t) i]; const float x0 = 24 + col * (float) i; g.setGradientFill (juce::ColourGradient (b.c.withAlpha (.24f), x0, 0, b.c.withAlpha (.07f), x0 + col, 0, false)); g.fillRect (R (x0, 452, col, 36)); g.setGradientFill (juce::ColourGradient (b.c.withAlpha (.02f + .16f * b.level), 0, 680, b.c.withAlpha (.0f), 0, 612, false)); g.fillRect (R (x0, 612, col, 68)); const float nx = say (g, b.name, x0 + 16, 470, st::light (20.0f), b.c.brighter (.2f)); say (g, range (b), nx + 10, 471, st::body (12.0f, true), w_ (.62f)); words (g, b, i, x0 + col - 14, 470);
        for (int k = 0; k < 3; ++k) { const float y = 488 + 41.3f * ((float) k + .5f); if (k > 0) { g.setColour (rule); g.fillRect (x0, y - 20.6f, col, 1.0f); } if (k >= (int) b.fx.size()) { if (k == (int) b.fx.size()) plus (g, { x0 + col / 2, y }, 6, w_ (.45f)); continue; } const auto& x = b.fx[(size_t) k]; triad::ui::drawOnLight (g, { x0 + 20, y }, b.c, x.on); icon (g, x.name, { x0 + 47, y }, 20, x.on ? b.c : w_ (.35f)); say (g, x.name, x0 + 66, y, st::body (14.5f, true), w_ (x.on ? .95f : .45f)); rowRight (g, b, x, x0 + col - 8, y); }
        volume (g, b, x0 + 18, 652, 182); mixKnob (g, b, x0 + 238, 646); if (i > 0) { g.setColour (rule); g.fillRect (x0, 452.0f, 1.0f, 228.0f); }
    }
    g.setColour (rule); for (float y : { 452.0f, 488.0f, 612.0f }) g.fillRect (24.0f, y, 952.0f, 1.0f); Path hole; hole.addRectangle (all.expanded (3)); hole.addRoundedRectangle (all, 13); hole.setUsingNonZeroWinding (false); g.setColour (juce::Colours::black); g.fillPath (hole); g.setColour (st::paper().withAlpha (.22f)); g.drawRoundedRectangle (all.reduced (.5f), 13, 1);
}
// ---- 965: the effects as tiles, their icons large (ShaperBox shows its shapers so).
inline void m965 (G& g, Now& n)
{
    topRow (g, n, 431, 0, n.b[0].c);
    for (int i = 0; i < 3; ++i)
    {
        auto& b = n.b[(size_t) i]; const float x0 = cx (i); const float nx = say (g, b.name, x0 + 6, 470, st::light (22.0f), b.c); say (g, range (b), nx + 12, 471, st::body (12.0f, true), w_ (.48f)); words (g, b, i, x0 + cw - 8, 470); const float tw = 72, gap = 7;
        for (int k = 0; k < 4; ++k)
        {
            const R t (x0 + 2 + (float) k * (tw + gap), 494, tw, 104); if (k >= (int) b.fx.size()) { if (k == (int) b.fx.size()) { Path o; o.addRoundedRectangle (t.reduced (.5f), 11); const float d[] { 4, 5 }; St (1).createDashedStroke (o, o, d, 2); g.setColour (st::paper().withAlpha (.17f)); g.fillPath (o); plus (g, t.getCentre(), 8, w_ (.5f)); } continue; }
            const auto& x = b.fx[(size_t) k]; const C c = x.on ? b.c : w_ (.32f); g.setColour (C (0xff0c0c0f)); g.fillRoundedRectangle (t, 11); { G::ScopedSaveState z (g); Path p; p.addRoundedRectangle (t, 11); g.reduceClipRegion (p); g.setGradientFill (juce::ColourGradient (c.withAlpha (x.on ? .26f + .20f * b.level : .05f), t.getCentreX(), t.getY() + 36, c.withAlpha (.0f), t.getCentreX(), t.getY() + 92, true)); g.fillRect (t); }
            icon (g, x.name, { t.getCentreX(), t.getY() + 36 }, 36, x.on ? c.brighter (.2f) : c); auto f = st::body (12.0f, true); const S nm = x.name.replace ("Dimension", "Dim"); say (g, nm, t.getCentreX(), t.getY() + 71, f, w_ (x.on ? .92f : .42f), J::centred, tw); if (x.lfo) lfoSign (g, { t.getRight() - 14, t.getY() + 11 }, c.brighter (.2f), .85f);
            const R m (t.getX() + 10, t.getBottom() - 14, tw - 20, 3); g.setColour (st::paper().withAlpha (.12f)); g.fillRoundedRectangle (m, 1.5f); g.setColour (c); g.fillRoundedRectangle (m.withWidth (m.getWidth() * x.now), 1.5f); g.setColour (juce::Colours::white.withAlpha (.95f)); g.fillEllipse (R (7, 7).withCentre ({ m.getX() + m.getWidth() * x.now, m.getCentreY() }));
        }
        volume (g, b, x0 + 8, 650, 186); mixKnob (g, b, x0 + 238, 644);
    }
}
// ---- 966: one large dial for each band (as Kickstart has it): round it the mix, in it its sound; the effects beside it.
inline void m966 (G& g, Now& n)
{
    topRow (g, n, 431, 0, n.b[0].c);
    for (int i = 0; i < 3; ++i)
    {
        auto& b = n.b[(size_t) i]; const float x0 = cx (i); const P c (x0 + 60, 520); const float r = 47; st::drawGlow (g, c, r * (.75f + .45f * b.level), b.c, .20f + .34f * b.level); for (int k = 3; --k >= 0;) { const float q = r * (.55f + .14f * (float) k), on = juce::jlimit (0.0f, 1.0f, (b.level - .30f - .15f * (float) k) * 5); g.setColour (b.c.withAlpha (.07f + .50f * on)); g.drawEllipse (R (q * 2, q * 2).withCentre (c), 1.6f); } g.setColour (juce::Colours::black.withAlpha (.45f)); g.fillEllipse (R (48, 48).withCentre (c)); ring (g, c, r, b.mix, b.c, 4.0f); say (g, pc (b.mix), c.x, c.y - 4, st::light (18.0f), w_ (.97f), J::centred, 60); say (g, "Mix", c.x, c.y + 11, st::body (10.5f, true), w_ (.5f), J::centred, 60);
        const float lx = x0 + 126; say (g, b.name, lx, 470, st::light (22.0f), b.c); words (g, b, i, x0 + cw - 8, 470, false); { const float q = say (g, range (b), lx + 1, 491, st::body (12.0f, true), w_ (.48f)); lock (g, { q + 16, 490 }, b, i, .44f); }
        for (size_t k = 0; k < b.fx.size(); ++k) { const auto& x = b.fx[k]; const float y = 517 + 28 * (float) k; const C z = x.on ? b.c : w_ (.32f); icon (g, x.name, { lx + 9, y }, 19, z); say (g, x.name, lx + 28, y, st::body (14.0f, true), w_ (x.on ? .94f : .42f)); const P q (x0 + cw - 16, y); ring (g, q, 8, x.now, z, 2.2f, x.on); if (x.lfo) lfoSign (g, { q.x - 24, y }, z); }
        if (b.fx.size() < 3) plus (g, { lx + 9, 517 + 28 * (float) b.fx.size() }, 5.5f, w_ (.5f)); volume (g, b, x0 + 14, 650, 286);
    }
}
// ---- 967: the sound's way: it comes in at the left, splits into the bands, runs through their effects and comes together again (Matrix's icon, Infiltrator's lanes).
inline void m967 (G& g, Now& n)
{
    topRow (g, n, 427, 0, n.b[0].c); const float top = 450, h = 76, xs = 196, xe = 692; const P in (30, top + h * 1.5f), out (752, top + h * 1.5f); const double run = n.t;
    for (int i = 0; i < 3; ++i)
    {
        auto& b = n.b[(size_t) i]; const float y = top + h * ((float) i + .5f), th = 5 + 15 * b.level; const auto ribbon = [&] (P a, P z, float ta, float tz, float alpha) { Path p; const float m = (a.x + z.x) / 2; p.startNewSubPath (a.x, a.y - ta / 2); p.cubicTo (m, a.y - ta / 2, m, z.y - tz / 2, z.x, z.y - tz / 2); p.lineTo (z.x, z.y + tz / 2); p.cubicTo (m, z.y + tz / 2, m, a.y + ta / 2, a.x, a.y + ta / 2); p.closeSubPath(); g.setColour (b.c.withAlpha (alpha)); g.fillPath (p); };
        const auto big = st::light (20.0f); const float nw = wideOf (big, b.name), end = 105 + juce::jmax (nw + 26, wideOf (st::body (11.5f, true), range (b))) + 8, off = ((float) i - 1) * 5; ribbon (in.translated (0, off), { 88, y }, 5, th, .46f);
        const auto fade = [&] (float x0, float x1, float from, float to, float high) { g.setGradientFill (juce::ColourGradient (b.c.withAlpha (from), x0, 0, b.c.withAlpha (to), x1, 0, false)); g.fillRect (R (x0, y - high / 2, x1 - x0, high)); };
        fade (88, 104, .46f, 0, th); fade (end, end + 50, 0, .17f, th); g.setColour (b.c.withAlpha (.17f)); g.fillRect (R (end + 50, y - th / 2, xe - end - 50, th)); fade (end, end + 50, 0, .6f, 1.4f); g.setColour (b.c.withAlpha (.6f)); g.fillRect (R (end + 50, y - .7f, xe - end - 50, 1.4f));
        { Path p; const P a (xe, y), z = out.translated (0, off); const float m = (a.x + z.x) / 2; p.startNewSubPath (a.x, a.y - th / 2); p.cubicTo (m, a.y - th / 2, m, z.y - 2.5f, z.x, z.y - 2.5f); p.lineTo (z.x, z.y + 2.5f); p.cubicTo (m, z.y + 2.5f, m, a.y + th / 2, a.x, a.y + th / 2); p.closeSubPath(); g.setGradientFill (juce::ColourGradient (b.c.withAlpha (.17f), a.x, 0, b.c.withAlpha (.55f), z.x, 0, false)); g.fillPath (p); }
        for (int k = 0; k < 3; ++k) { const float u = (float) std::fmod (run * .22 + k / 3.0 + i * .13, 1.0), x = end + 10 + (xe - end - 10) * u; st::drawGlow (g, { x, y }, 13, b.c, (.15f + .6f * b.level) * (float) std::sin (u * 3.14159)); }
        say (g, b.name, 105, y - 7, big, b.c.brighter (.15f)); say (g, range (b), 106, y + 12, st::body (11.5f, true), w_ (.55f)); lock (g, { 105 + nw + 15, y - 8 }, b, i, .42f);
        for (int k = 0; k <= (int) b.fx.size(); ++k)
        {
            const P c (xs + 62 + 128 * (float) k, y - 6); if (k == (int) b.fx.size()) { g.setColour (juce::Colours::black); g.fillEllipse (R (26, 26).withCentre ({ c.x - 14, y })); g.setColour (w_ (.30f)); g.drawEllipse (R (25, 25).withCentre ({ c.x - 14, y }), 1); plus (g, { c.x - 14, y }, 5, w_ (.65f)); continue; } const auto& x = b.fx[(size_t) k]; const C z = x.on ? b.c : w_ (.35f); const R t = R (44, 44).withCentre (c); g.setColour (C (0xff0c0c0f)); g.fillRoundedRectangle (t, 12); g.setColour (z.withAlpha (.13f)); g.fillRoundedRectangle (t, 12); g.setColour (z.withAlpha (x.on ? .75f : .35f)); g.drawRoundedRectangle (t.reduced (.6f), 12, 1.2f); icon (g, x.name, { c.x, c.y - 3 }, 24, x.on ? z.brighter (.2f) : z);
            const R m (t.getX() + 8, t.getBottom() - 8, 28, 2.4f); g.setColour (st::paper().withAlpha (.16f)); g.fillRoundedRectangle (m, 1.2f); g.setColour (x.on ? juce::Colours::white.withAlpha (.92f) : z); g.fillRoundedRectangle (m.withWidth (28 * x.now), 1.2f); const auto f = st::body (12.0f, true); const float tw = wideOf (f, x.name); g.setColour (juce::Colours::black.withAlpha (.8f)); g.fillRoundedRectangle (R (tw + 8, 15).withCentre ({ c.x, y + 26 }), 5); say (g, x.name, c.x, y + 26, f, w_ (x.on ? .92f : .45f), J::centred, 130); if (x.lfo) lfoSign (g, { t.getRight() + 13, y - 18 }, z);
        }
        const auto f = st::body (12.5f, true); say (g, "M", 779, y - 15, f, w_ (.66f), J::centred, 20); say (g, "S", 779, y + 3, f, w_ (.66f), J::centred, 20); say (g, S::fromUTF8 ("\xc2\xb7\xc2\xb7\xc2\xb7"), 779, y + 18, f, w_ (.6f), J::centred, 20); volume (g, b, 802, y + 2, 104); st::drawKnob (g, { 940, y - 5 }, 11, b.mix, b.c, 0); say (g, pc (b.mix), 940, y + 16, st::body (12.0f, true), w_ (.85f), J::centred, 50);
    }
}
// ---- 968: large light words and the light of each band from below; how much of an effect one hears is the line under it.
inline void m968 (G& g, Now& n)
{
    for (int i = 0; i < 3; ++i) { auto& b = n.b[(size_t) i]; const float x0 = cx (i); G::ScopedSaveState z (g); g.reduceClipRegion (R (0, 412, 1000, 288).toNearestInt()); g.addTransform (juce::AffineTransform::scale (1, .62f, x0 + cw / 2, 700)); const P c (x0 + cw / 2, 712); const float r = 235; juce::ColourGradient q (b.c.withAlpha (.10f + .46f * b.level), c.x, c.y, b.c.withAlpha (.0f), c.x + r, c.y, true); q.addColour (.45, b.c.withAlpha (.04f + .17f * b.level)); g.setGradientFill (q); g.fillEllipse (R (r * 2, r * 2).withCentre (c)); }
    topRow (g, n, 430, 3, n.b[0].c);
    for (int i = 0; i < 3; ++i)
    {
        auto& b = n.b[(size_t) i]; const float x0 = cx (i) + 4; g.setFont (st::light (66.0f)); g.setColour (b.c); g.drawText (S (i + 1), R (x0, 446, 60, 62), J::centredLeft, false); say (g, b.from + S::fromUTF8 (" \xe2\x80\x93 ") + b.to, x0 + 50, 466, st::light (15.5f), w_ (.80f)); const auto f = st::body (13.0f, true); float x = x0 + 50; x = say (g, "Mute", x, 489, f, w_ (.52f)) + 16; x = say (g, "Solo", x, 489, f, w_ (.52f)) + 16; say (g, S::fromUTF8 ("\xc2\xb7\xc2\xb7\xc2\xb7"), x, 489, f, w_ (.52f)); lock (g, { x + 34, 487 }, b, i);
        for (size_t k = 0; k < b.fx.size(); ++k) { const auto& e = b.fx[k]; const float y = 527 + 34 * (float) k, wd = cw - 18; const C c = e.on ? b.c : w_ (.30f); icon (g, e.name, { x0 + 11, y }, 21, c); say (g, e.name, x0 + 34, y, st::light (18.0f), w_ (e.on ? 1.0f : .42f)); say (g, pc (e.now), x0 + wd, y, st::light (16.0f), e.on ? c.brighter (.2f) : c, J::centredRight); if (e.lfo) lfoSign (g, { x0 + wd - 58, y }, c); const R m (x0, y + 15, wd, 1.6f); g.setColour (st::paper().withAlpha (.10f)); g.fillRect (m); g.setColour (c); g.fillRect (m.withWidth (wd * e.now)); }
        if (b.fx.size() < 3) plus (g, { x0 + 11, 527 + 34 * (float) b.fx.size() }, 7, w_ (.6f)); volume (g, b, x0 + 4, 655, 196); mixKnob (g, b, x0 + 238, 649);
    }
}
// ---- 969: every effect is its own knob: the ring is how much of it one hears, the icon says what it is.
inline void m969 (G& g, Now& n)
{
    topRow (g, n, 431, 0, n.b[0].c);
    for (int i = 0; i < 3; ++i)
    {
        auto& b = n.b[(size_t) i]; const float x0 = cx (i); const float nx = say (g, b.name, x0 + 6, 470, st::light (22.0f), b.c); say (g, range (b), nx + 12, 471, st::body (12.0f, true), w_ (.48f)); words (g, b, i, x0 + cw - 8, 470); const int many = (int) b.fx.size() + 1; const float step = many > 3 ? 78.0f : 92.0f;
        for (int k = 0; k < many; ++k)
        {
            const P c (x0 + 40 + step * (float) k, 533); const float r = 28; if (k == many - 1) { Path o; o.addEllipse (R (r * 2 - 6, r * 2 - 6).withCentre (c)); const float d[] { 3.5f, 5 }; St (1.1f).createDashedStroke (o, o, d, 2); g.setColour (st::paper().withAlpha (.24f)); g.fillPath (o); plus (g, c, 7, w_ (.55f)); continue; }
            const auto& x = b.fx[(size_t) k]; const C z = x.on ? b.c : w_ (.32f); if (x.on) st::drawGlow (g, c, r * 1.1f, b.c, .14f + .26f * b.level * x.now); g.setGradientFill (juce::ColourGradient (C (0xff1a1a1f), c.x, c.y - r, C (0xff08080a), c.x, c.y + r, false)); g.fillEllipse (R (r * 1.64f, r * 1.64f).withCentre (c)); ring (g, c, r, x.now, z, 3.2f, x.on); const float a = a0 + (a1 - a0) * x.now; g.setColour (juce::Colours::white.withAlpha (x.on ? .95f : .4f)); g.fillEllipse (R (6.4f, 6.4f).withCentre (c.getPointOnCircumference (r, a))); icon (g, x.name, c, 25, x.on ? z.brighter (.25f) : z);
            say (g, pc (x.now), c.x, c.y + 27, st::body (10.5f, true), w_ (x.on ? .62f : .34f), J::centred, 60); auto f = st::body (12.5f, true); const S nm = wideOf (f, x.name) > step - 4 ? x.name.upToFirstOccurrenceOf (" ", false, false) : x.name; say (g, nm, c.x, c.y + 46, f, w_ (x.on ? .93f : .42f), J::centred, step); if (x.lfo) lfoSign (g, { c.x + r + 4, c.y - r + 4 }, z.brighter (.2f), .85f);
        }
        volume (g, b, x0 + 8, 650, 186); mixKnob (g, b, x0 + 238, 644);
    }
}
inline void films (const juce::File& dir, const S& only)
{
    mock57::Host h; h.bands (3); h.put (0, 0, "Compressor"); h.put (0, 1, "Saturation"); h.put (1, 0, "Distortion"); h.put (1, 1, "Chorus"); h.put (1, 2, "Triad Time"); h.put (2, 0, "Hyper / Dimension"); h.put (2, 1, "Delay"); mock57::pump (300); for (int i = 0; i < 40; ++i) { h.beat.play (h.p, 1 / 30.0); mock57::pump (12); }
    Now n; n.b = { { "Band 1", "0 Hz", "250 Hz", { { "Compressor", 1.0f }, { "Saturation", .62f } }, .72f, 1.0f, {} }, { "Band 2", "250 Hz", "2.5 kHz", { { "Distortion", .46f, true }, { "Chorus", .37f }, { "Triad Time", 1.0f } }, .72f, .85f, {} }, { "Band 3", "2.5 kHz", "24 kHz", { { "Hyper / Dimension", .70f }, { "Delay", .34f, true } }, .72f, 1.0f, {} } };
    for (int i = 0; i < 3; ++i) n.b[(size_t) i].c = triad::ui::bandColour (i); using Draw = void (*) (G&, Now&); static const Draw all[] { m960, m961, m962, m963, m964, m965, m966, m967, m968, m969 }; const float dt = 1 / 30.0f; const bool stills = only.contains ("stills");
    const auto step = [&] { n.t += dt; h.beat.play (h.p, dt); const auto m = h.p.takeMeters(); mock57::pump (5); const auto place = [] (float v) { return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (v, -60.0f) + 60) / 66); }; for (int i = 0; i < 3; ++i) { auto& b = n.b[(size_t) i]; const float to = place (m.bands[(size_t) i]); b.level = juce::jmax (to, b.level - dt * .75f); if (b.level >= b.hold) { b.hold = b.level; b.held = .7f; } else if ((b.held -= dt) < 0) b.hold = juce::jmax (b.level, b.hold - dt * .5f); for (auto& x : b.fx) x.now = x.lfo ? juce::jlimit (0.0f, 1.0f, x.mix + .26f * (float) std::sin (n.t * 2.6 + i)) : x.mix; } const auto db = [] (float v) { return juce::jmax (-60.0f, juce::Decibels::gainToDecibels (v, -60.0f)); }; if (juce::roundToInt (n.t * 30) % 6 == 0) { n.in = db (m.input); n.out = db (m.output); } };
    const auto draw = [&] (G& g, int k) { g.fillAll (juce::Colours::black); h.e->paintEntireComponent (g, false); g.setColour (juce::Colours::black); g.fillRect (R (0, 409, 1000, 291)); all[k] (g, n); };
    for (int i = 0; i < 24; ++i) step();
    for (int k = 0; k < 10; ++k)
    {
        const S name (960 + k); if (! (only.isEmpty() || only == "stills" || only.contains (name))) continue; { juce::Image im (juce::Image::RGB, 2000, 1400, true, juce::SoftwareImageType()); { G g (im); g.addTransform (juce::AffineTransform::scale (2)); draw (g, k); } mock57::Film::savePng (im, dir.getChildFile (name + ".png")); } if (stills) continue;
        Mp4 film (dir.getChildFile (name + ".mp4"), 1000, 700, 1.5f); for (int f = 0; f < 200; ++f) { step(); n.b[0].fx[1].on = f < 95 || f > 150; film.add ([&] (G& g) { draw (g, k); }); } std::cout << "  " << name << std::endl;
    }
}
}
