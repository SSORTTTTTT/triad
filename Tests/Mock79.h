#pragma once
// 970 to 979 (31 December 2026, 00:26): ten more after 968, "Large and light", "but no light"; with plug-ins of other companies in the bands ("it's not going to look good without the icons"); "instead of it being a knob that moves around for the modulation, it'll just be like that slider";
// the band's mix stays a knob. "Thin frame looks all right. Corners looks all right as well."
#include "Mock78.h"
namespace mock79
{
using namespace mock78;
struct Slot { S name, maker, icon; bool own; float mix; bool lfo; float now = 0; bool on = true; };
struct Col { S name, from, to; std::vector<Slot> fx; float vol, mix; C c; float level = 0, hold = 0, held = 0; };
struct Look { std::vector<Col> b; double t = 0; float in = 0, out = 0; float hover = 0; R line; P dot; bool seen = false; };   // hover: the mouse is on band 1's second effect; line, dot: where that one has them
inline Band as (const Col& c) { Band b; b.name = c.name; b.from = c.from; b.to = c.to; b.vol = c.vol; b.mix = c.mix; b.c = c.c; b.level = c.level; b.hold = c.hold; return b; }
inline void top (G& g, const Look& n, float y = 430) { Now q; q.in = n.in; q.out = n.out; q.b.resize (1); topRow (g, q, y, 3, n.b[0].c); }
inline void foot (G& g, const Col& c, float x, float y, float wide = 196) { const auto b = as (c); volume (g, b, x, y, wide); mixKnob (g, b, x + wide + 38, y - 6); }
inline void dotAt (G& g, P c, C k, bool on, float r = 3.4f) { if (on) { g.setColour (k); g.fillEllipse (R (r * 2, r * 2).withCentre (c)); } else { g.setColour (w_ (.36f)); g.drawEllipse (R (r * 2 - 1, r * 2 - 1).withCentre (c), 1.2f); } }
inline S dash (const Col& b) { return b.from + S::fromUTF8 (" \xe2\x80\x93 ") + b.to; }
// The words of a band: Mute, Solo, the menu, the lock, from the left or (right > 0) from the right.
inline void wordsLeft (G& g, const Col& b, int i, float x, float y, float a = .52f) { const auto f = st::body (13.0f, true); x = say (g, "Mute", x, y, f, w_ (a)) + 16; x = say (g, "Solo", x, y, f, w_ (a)) + 16; say (g, S::fromUTF8 ("\xc2\xb7\xc2\xb7\xc2\xb7"), x, y, f, w_ (a)); lock (g, { x + 34, y - 2 }, as (b), i, .46f); }
inline void numeral (G& g, const Col& b, int i, float x, float y) { g.setFont (st::light (66.0f)); g.setColour (b.c); g.drawText (S (i + 1), R (x, y, 60, 62), J::centredLeft, false); say (g, dash (b), x + 50, y + 20, st::light (15.5f), w_ (.80f)); wordsLeft (g, b, i, x + 50, y + 43); }
// A row's right end: how much, the wave where something moves it (quiet under the mouse where nothing does), the grip under the mouse.
inline void end (G& g, const Look& n, const Slot& s, C c, float right, float y, bool hot, float size = 16) { const float q = hot ? n.hover : 0; const float shift = 22 * q; say (g, pc (s.now), right - shift, y, st::light (size), s.on ? c.brighter (.2f) : c, J::centredRight); if (s.lfo) lfoSign (g, { right - shift - 56, y }, c); else if (q > .02f) lfoSign (g, { right - shift - 56, y }, w_ (.36f * q)); if (q > .02f) st::drawGrip (g, { right - 7, y }, w_ (.55f * q)); }
inline void thin (G& g, R m, float v, C c, float h = 1.6f) { g.setColour (st::paper().withAlpha (.10f)); g.fillRect (m.withHeight (h)); g.setColour (c); g.fillRect (m.withHeight (h).withWidth (m.getWidth() * v)); }
struct Rows { float x, y, w, pitch, size = 18, line = 15; int lead = 1; float indent = 20; };   // lead: 0 nothing, 1 the dot, 2 the icon of its kind, 3 its number, 4 a bar that goes up and down, 5 icons where there are some, else its first letter
enum Line { plain_, handle, filled, cap, none_ };
inline void rows (G& g, Look& n, const Col& b, int i, const Rows& r, Line line, bool maker = false, bool hair = true)
{
    juce::ignoreUnused (hair); const int count = (int) b.fx.size(); for (int k = 0; k <= count; ++k)
    {
        const float y = r.y + r.pitch * (float) k; if (k == count) { if (count < 3) plus (g, { r.x + (r.lead == 0 ? 6.0f : 7.0f), y + (maker ? 2.0f : 0.0f) }, 6.5f, w_ (.6f)); break; }
        const auto& s = b.fx[(size_t) k]; const bool hot = i == 0 && k == 1; const C c = s.on ? b.c : w_ (.30f); const float nx = r.x + (r.lead == 0 ? 0 : r.indent), ny = maker ? y - 6 : y; const R m (r.x, y + r.line, r.w, 1.6f);
        if (line == filled) { const R z (r.x - 4, y - 15, r.w + 8, 30); g.setColour (st::paper().withAlpha (.045f)); g.fillRoundedRectangle (z, 7); { G::ScopedSaveState o (g); Path p; p.addRoundedRectangle (z, 7); g.reduceClipRegion (p); const R f = z.withWidth (z.getWidth() * s.now); g.setGradientFill (juce::ColourGradient (c.withAlpha (s.on ? .16f : .07f), f.getX(), 0, c.withAlpha (s.on ? .34f : .10f), f.getRight(), 0, false)); g.fillRect (f); g.setColour (c); g.fillRect (R (f.getRight() - 2, z.getY(), 2, z.getHeight())); } }
        if (r.lead == 1) dotAt (g, { r.x + 4, ny }, b.c, s.on); if (r.lead == 2) icon (g, s.icon, { r.x + 10, y }, 21, c); if (r.lead == 3) say (g, S (k + 1), r.x, y, st::light (r.size), s.on ? b.c : w_ (.35f));
        if (r.lead == 4) { const R z (r.x, y - 13, 4, 26); g.setColour (st::paper().withAlpha (.12f)); g.fillRoundedRectangle (z, 2); g.setColour (c); g.fillRoundedRectangle (z.withTop (z.getBottom() - 26 * s.now), 2); g.setColour (juce::Colours::white.withAlpha (s.on ? .95f : .4f)); g.fillRoundedRectangle (R (r.x - 2, z.getBottom() - 26 * s.now - 1, 8, 2), 1); }
        if (r.lead == 5) { if (s.own) icon (g, s.name, { r.x + 10, y }, 21, c); else { const R z = R (20, 20).withCentre ({ r.x + 10, y }); g.setColour (c.withAlpha (.75f)); g.drawRoundedRectangle (z, 6, 1.2f); say (g, s.name.substring (0, 1), r.x + 10, y, st::body (12.0f, true), c, J::centred, 20); } }
        const bool right = line != none_ || true; const float room = r.w - (nx - r.x) - 92; say (g, s.name, nx, ny, st::light (r.size), w_ (s.on ? 1.0f : .42f), J::centredLeft, room); if (maker) say (g, s.maker, nx + 1, y + 10, st::body (11.0f, true), w_ (s.on ? .42f : .26f)); if (right) end (g, n, s, c, r.x + r.w, ny, hot, r.size - 2);
        if (line == plain_) thin (g, m, s.now, c);
        if (line == handle)
        {
            thin (g, m, s.now, c); if (s.lfo) { const float a = juce::jmax (0.0f, s.mix - .26f), z = juce::jmin (1.0f, s.mix + .26f); g.setColour (c.withAlpha (.30f)); g.fillRoundedRectangle (R (m.getX() + m.getWidth() * a, m.getY() - 1.6f, m.getWidth() * (z - a), 4.8f), 2.4f); g.setColour (c); g.fillRect (m.withWidth (m.getWidth() * s.now)); }
            g.setColour (s.on ? juce::Colours::white : w_ (.45f)); g.fillEllipse (R (9, 9).withCentre ({ m.getX() + m.getWidth() * s.now, m.getCentreY() }));
        }
        if (line == cap) { thin (g, m, s.now, c); G::ScopedSaveState o (g); if (! s.on) g.setOpacity (.5f); st::drawFaderCap (g, { m.getX() + 9 + (m.getWidth() - 18) * s.now, m.getCentreY() }, .52f, 0); }
        if (hot) { n.line = line == filled ? R (r.x - 4, y - 15, r.w + 8, 30) : r.lead == 4 ? R (r.x, y - 13, 4, 26) : m; n.dot = { r.x + (r.lead == 0 ? 20.0f : r.lead == 1 ? 4.0f : r.lead == 3 ? 5.0f : r.lead == 4 ? 2.0f : 10.0f), ny }; n.seen = true; }
    }
}
// 970: as 968 without its light: large numbers, light words, a dot for on and off, the line is the mix.
inline void m970 (G& g, Look& n) { top (g, n); for (int i = 0; i < 3; ++i) { auto& b = n.b[(size_t) i]; const float x = cx (i) + 4; numeral (g, b, i, x, 446); rows (g, n, b, i, { x, 527, cw - 18, 34 }, plain_); foot (g, b, x + 4, 655); } }
// 971: with the corners.
inline void m971 (G& g, Look& n)
{
    top (g, n, 428); for (int i = 0; i < 3; ++i) { auto& b = n.b[(size_t) i]; const R r (cx (i) + 1, 449, cw - 2, 234); ink::drawFrame (g, r, b.c.withAlpha (.80f), 22, 2.0f); const float x = r.getX() + 18; numeral (g, b, i, x, 453); rows (g, n, b, i, { x, 532, cw - 38, 32 }, plain_); foot (g, b, x + 2, 654, 176); }
}
// 972: with the thin frame; the band's name in its line.
inline void m972 (G& g, Look& n)
{
    top (g, n, 430); for (int i = 0; i < 3; ++i)
    {
        auto& b = n.b[(size_t) i]; const R r (cx (i), 470, cw, 212); g.setColour (b.c.withAlpha (.45f)); g.drawRoundedRectangle (r.reduced (.5f), 13, 1.1f); const auto big = st::light (27.0f); const float nw = wideOf (big, b.name); const auto f = st::light (15.0f); const float rw = wideOf (f, dash (b)); g.setColour (juce::Colours::black); g.fillRect (R (r.getX() + 13, r.getY() - 4, nw + rw + 34, 8)); const float wr = r.getRight() - 16; g.fillRect (R (wr - 26, r.getY() - 4, 34, 8));
        say (g, b.name, r.getX() + 21, r.getY() - 3, big, b.c); say (g, dash (b), r.getX() + 21 + nw + 12, r.getY() - 1, f, w_ (.72f)); say (g, S::fromUTF8 ("\xc2\xb7\xc2\xb7\xc2\xb7"), wr, r.getY() - 1, st::body (14.0f, true), w_ (.66f), J::centredRight);
        rows (g, n, b, i, { r.getX() + 20, 505, cw - 40, 34 }, plain_); const float y = 648; volume (g, as (b), r.getX() + 20, y + 8, 120); st::drawKnob (g, { r.getX() + 168, y + 2 }, 11, b.mix, b.c, 0); say (g, "Mix", r.getX() + 187, y - 7, st::body (12.5f, true), b.c); say (g, pc (b.mix), r.getX() + 187, y + 10, st::body (12.5f, true), w_ (.88f)); say (g, "Mute", r.getRight() - 18, y - 8, st::body (13.0f, true), w_ (.58f), J::centredRight); say (g, "Solo", r.getRight() - 18, y + 12, st::body (13.0f, true), w_ (.58f), J::centredRight); lock (g, { r.getRight() - 62, y + 1 }, as (b), i, .44f);
    }
}
// 973: the line has a handle; where something moves it, one sees how far it goes.
inline void m973 (G& g, Look& n) { top (g, n); for (int i = 0; i < 3; ++i) { auto& b = n.b[(size_t) i]; const float x = cx (i) + 4; numeral (g, b, i, x, 446); rows (g, n, b, i, { x, 527, cw - 18, 35 }, handle); foot (g, b, x + 4, 655); } }
// 974: the whole row is the slider.
inline void m974 (G& g, Look& n) { top (g, n); for (int i = 0; i < 3; ++i) { auto& b = n.b[(size_t) i]; const float x = cx (i) + 4; numeral (g, b, i, x, 444); rows (g, n, b, i, { x + 8, 526, cw - 32, 35 }, filled); foot (g, b, x + 4, 655); } }
// 975: every plug-in gets the icon of its kind: what distorts has the Distortion's, what is a reverb the Reverb's.
inline void m975 (G& g, Look& n) { top (g, n); for (int i = 0; i < 3; ++i) { auto& b = n.b[(size_t) i]; const float x = cx (i) + 4; numeral (g, b, i, x, 446); rows (g, n, b, i, { x, 527, cw - 18, 34, 18, 15, 2, 34 }, plain_); foot (g, b, x + 4, 655); } }
// 976: under its name who made it.
inline void m976 (G& g, Look& n) { top (g, n, 428); for (int i = 0; i < 3; ++i) { auto& b = n.b[(size_t) i]; const float x = cx (i) + 4; numeral (g, b, i, x, 438); rows (g, n, b, i, { x, 522, cw - 18, 40, 18, 19, 1, 18 }, plain_, true); foot (g, b, x + 4, 662); } }
// 977: "Band 1" in large light words, its plug-ins numbered, a fine line between the bands.
inline void m977 (G& g, Look& n)
{
    top (g, n); for (int i = 0; i < 3; ++i)
    {
        auto& b = n.b[(size_t) i]; const float x = cx (i) + 4 + 8 * (float) (i - 1); if (i > 0) { g.setColour (st::paper().withAlpha (.13f)); g.fillRect (R (x - 21, 456, 1, 222)); } say (g, b.name, x, 470, st::light (32.0f), b.c); say (g, dash (b), x + cw - 18, 462, st::light (15.0f), w_ (.80f), J::centredRight); const auto f = st::body (13.0f, true); const float r = x + cw - 18; say (g, S::fromUTF8 ("\xc2\xb7\xc2\xb7\xc2\xb7"), r, 483, f, w_ (.52f), J::centredRight); say (g, "Solo", r - 25, 483, f, w_ (.52f), J::centredRight); say (g, "Mute", r - 65, 483, f, w_ (.52f), J::centredRight); lock (g, { r - 110, 481 }, as (b), i, .46f);
        rows (g, n, b, i, { x, 527, cw - 18, 34, 18, 15, 3, 24 }, plain_); foot (g, b, x + 4, 655);
    }
}
// 978: the mix stands upright in front of each name and goes up and down.
inline void m978 (G& g, Look& n) { top (g, n); for (int i = 0; i < 3; ++i) { auto& b = n.b[(size_t) i]; const float x = cx (i) + 4; numeral (g, b, i, x, 446); rows (g, n, b, i, { x + 2, 528, cw - 20, 34, 19, 15, 4, 18 }, none_); foot (g, b, x + 4, 655); } }
// 979: a small motorized fader on every line, like the volume's.
inline void m979 (G& g, Look& n) { top (g, n); for (int i = 0; i < 3; ++i) { auto& b = n.b[(size_t) i]; const float x = cx (i) + 4; numeral (g, b, i, x, 444); rows (g, n, b, i, { x, 522, cw - 18, 37, 18, 17, 1, 18 }, cap); foot (g, b, x + 4, 658); } }

inline void films (const juce::File& dir, const S& only)
{
    mock57::Host h; h.bands (3); h.put (0, 0, "Compressor"); h.put (0, 1, "Saturation"); h.put (1, 0, "Distortion"); h.put (1, 1, "Chorus"); h.put (2, 0, "Hyper / Dimension"); h.put (2, 1, "Reverb"); mock57::pump (300); for (int i = 0; i < 40; ++i) { h.beat.play (h.p, 1 / 30.0); mock57::pump (12); }
    Look n; n.b = { { "Band 1", "0 Hz", "250 Hz", { { "Pro-C 2", "FabFilter", "Compressor", false, 1.0f, false }, { "Decapitator", "Soundtoys", "Saturation", false, .62f, false } }, .72f, 1.0f, {} }, { "Band 2", "250 Hz", "2.5 kHz", { { "RC-20 Retro Color", "XLN Audio", "Distortion", false, .46f, true }, { "Chorus", "Thomas Ross", "Chorus", true, .37f, false }, { "ShaperBox 3", "Cableguys", "Triad Time", false, 1.0f, false } }, .72f, .85f, {} }, { "Band 3", "2.5 kHz", "24 kHz", { { "ValhallaVintageVerb", "Valhalla DSP", "Reverb", false, .34f, true }, { "Delay", "Thomas Ross", "Delay", true, .70f, false } }, .72f, 1.0f, {} } };
    for (int i = 0; i < 3; ++i) n.b[(size_t) i].c = triad::ui::bandColour (i); using Draw = void (*) (G&, Look&); static const Draw all[] { m970, m971, m972, m973, m974, m975, m976, m977, m978, m979 }; const float dt = 1 / 30.0f; const bool stills = only.contains ("stills");
    const auto step = [&] { n.t += dt; h.beat.play (h.p, dt); const auto m = h.p.takeMeters(); mock57::pump (5); const auto place = [] (float v) { return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (v, -60.0f) + 60) / 66); }; for (int i = 0; i < 3; ++i) { auto& b = n.b[(size_t) i]; const float to = place (m.bands[(size_t) i]); b.level = juce::jmax (to, b.level - dt * .75f); if (b.level >= b.hold) { b.hold = b.level; b.held = .7f; } else if ((b.held -= dt) < 0) b.hold = juce::jmax (b.level, b.hold - dt * .5f); for (auto& x : b.fx) x.now = x.lfo ? juce::jlimit (0.0f, 1.0f, x.mix + .26f * (float) std::sin (n.t * 2.6 + i)) : x.mix; } const auto db = [] (float v) { return juce::jmax (-60.0f, juce::Decibels::gainToDecibels (v, -60.0f)); }; if (juce::roundToInt (n.t * 30) % 6 == 0) { n.in = db (m.input); n.out = db (m.output); } };
    P mouse; const auto draw = [&] (G& g, int k, bool hand) { g.fillAll (juce::Colours::black); h.e->paintEntireComponent (g, false); g.setColour (juce::Colours::black); g.fillRect (R (0, 409, 1000, 291)); all[k] (g, n); if (hand) cursor (g, mouse); };
    for (int i = 0; i < 24; ++i) step();
    for (int k = 0; k < 10; ++k)
    {
        const S name (970 + k); if (! (only.isEmpty() || only == "stills" || only.contains (name))) continue; auto& s = n.b[0].fx[1]; s.mix = s.now = .62f; s.on = true; n.hover = 0;
        { juce::Image im (juce::Image::RGB, 2000, 1400, true, juce::SoftwareImageType()); { G g (im); g.addTransform (juce::AffineTransform::scale (2)); draw (g, k, false); } mock57::Film::savePng (im, dir.getChildFile (name + ".png")); } if (stills) continue;
        // The mouse comes to Decapitator, pulls its mix down and up again, switches it off and on.
        Mp4 film (dir.getChildFile (name + ".mp4"), 1000, 700, 1.5f); const P away (470, 690); const bool up = k == 8;
        for (int f = 0; f < 246; ++f)
        {
            const float t = (float) f * dt; const auto part = [&] (float a, float z) { return ease ((t - a) / (z - a)); }; const float down = part (2.2f, 3.0f) * (1 - part (3.4f, 4.2f)); s.mix = .62f - .36f * down; const R l = n.line; const P on = up ? P (l.getCentreX(), l.getBottom() - l.getHeight() * s.mix) : P (l.getX() + l.getWidth() * s.mix, l.getCentreY());
            mouse = away + (on - away) * part (.9f, 1.8f); if (t > 4.6f) mouse = on + (n.dot - on) * part (4.6f, 5.0f); if (t > 6.7f) mouse = n.dot + (away - n.dot) * part (6.7f, 7.4f); s.on = ! (t > 5.3f && t < 6.4f); n.hover = juce::jlimit (0.0f, 1.0f, n.hover + (t > 1.6f && t < 6.9f ? 1.0f : -1.0f) * dt * 7); step(); film.add ([&] (G& g) { draw (g, k, true); });
        }
        std::cout << "  " << name << std::endl;
    }
}
}
