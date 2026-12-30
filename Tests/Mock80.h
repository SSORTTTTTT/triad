#pragma once
// 980 to 986 (31 December 2026, 01:36): the final mixture. The large number (970), who made it under every name and his own effects with their icon (976), a small fader on every line ("so that it's actually easier to click"), the ghost of how far something moves it (973, "really sick"),
// lock, Mute, Solo and the menu larger and to the right, the LFO's button only under the mouse, "that's where you click on the LFO". With the four corners, with the thin frame. 986: Pre and Post stand left and right of the bands, one scrolls there or presses the word.
// 987, 988 (01:38, "just make a couple"): how it lights up when it mutates.
#include "Mock79.h"
namespace mock80
{
using namespace mock78;
struct Slot { S name, maker; bool own = false; float mix = 1; bool lfo = false; float now = 1; bool on = true; float hover = 0, waveHover = 0, flash = 0; R row, line, wave; P lead; };
struct Col { S title, from, to; std::vector<Slot> fx; float vol = .72f, mix = 1; C c; int number = 0; float level = 0, hold = 0, held = 0, flash = 0, hover = 0; bool locked = false; R lockAt; };
inline bool lockLast = false;   // (from 989 on: Mute, Solo, the lock, the menu)   // number 0: Pre or Post
enum Lead { dots, inPlace, numbers }; enum Edge { none, corners, cornersUnderMouse, frame, frameLine };
struct Style { Lead lead = inPlace; Edge edge = none; bool signs = false; };
struct Look { std::vector<Col> b; double t = 0; float in = 0, out = 0; P mouse { -99, -99 }; float scroll = 0; int lit = -1; bool wave = false; };
inline Band as (const Col& c) { Band b; b.name = c.title; b.from = c.from; b.to = c.to; b.vol = c.vol; b.mix = c.mix; b.c = c.c; b.level = c.level; b.hold = c.hold; return b; }
// A button one can hit: a soft pill, its word or sign.
inline void pill (G& g, R r, P m, const S& word, int sign, const Col& c, int i)
{
    const bool over = r.contains (m); g.setColour (st::paper().withAlpha (over ? .15f : .065f)); g.fillRoundedRectangle (r, r.getHeight() * .32f); const C k = w_ (over ? 1.0f : .78f); const P o = r.getCentre();
    if (sign == 0) { say (g, word, o.x, o.y - .5f, st::body (15.0f, true), k, J::centred, r.getWidth()); return; }
    if (sign == 1) { triad::signs::drawSign (g, triad::signs::Sign::lock, { o.x, o.y - 1 }, .56f, c.locked ? c.c.brighter (.2f) : k, c.c, i, c.locked, -1.0); return; }
    if (sign == 2) { g.setColour (k); for (int q = -1; q < 2; ++q) g.fillEllipse (R (4, 4).withCentre ({ o.x + 7.5f * (float) q, o.y })); return; }
    if (sign == 3) { Path p; p.startNewSubPath (o.x - 9, o.y - 3); p.lineTo (o.x - 5, o.y - 3); p.lineTo (o.x, o.y - 7); p.lineTo (o.x, o.y + 7); p.lineTo (o.x - 5, o.y + 3); p.lineTo (o.x - 9, o.y + 3); p.closeSubPath(); g.setColour (k); g.fillPath (p); Path x; x.startNewSubPath (o.x + 4, o.y - 3.5f); x.lineTo (o.x + 11, o.y + 3.5f); x.startNewSubPath (o.x + 11, o.y - 3.5f); x.lineTo (o.x + 4, o.y + 3.5f); g.strokePath (x, St (1.8f, St::curved, St::rounded)); return; }   // Mute
    { Path p; p.addCentredArc (o.x, o.y + 1, 8, 8, 0, -1.65f, 1.65f, true); g.setColour (k); g.strokePath (p, St (1.9f, St::curved, St::rounded)); for (float s : { -1.0f, 1.0f }) g.fillRoundedRectangle (R (4.4f, 8.5f).withCentre ({ o.x + 8 * s, o.y + 4 }), 1.8f); }   // Solo: headphones
}
inline void buttons (G& g, Col& c, int i, float right, float y, P m, bool signs, float h = 27, bool tight = false)
{
    const float gap = tight ? 3.0f : 5.0f, small = tight ? 28.0f : 31.0f; float x = right; const auto put = [&] (float w, const S& t, int sign) { x -= w; pill (g, R (x, y - h / 2, w, h), m, t, sign, c, i); x -= gap; }; put (small, {}, 2); if (lockLast) { put (small, {}, 1); c.lockAt = R (x + gap, y - h / 2, small, h); } if (signs) { put (small + 3, {}, 4); put (small + 3, {}, 3); } else { put (50, "Solo", 0); put (52, "Mute", 0); } if (! lockLast) put (small, {}, 1);
}
inline void lead (G& g, Slot& s, const Style& z, C c, C band, float x, float y, int k, float& nx)
{
    // The switch: a dot; for his own effects their icon, in its place or after it; or the number.
    const P o (x + 11, y); s.lead = o; if (z.lead == numbers) { say (g, S (k + 1), x, y, st::light (19.0f), s.on ? band : w_ (.35f)); s.lead = { x + 5, y }; nx = x + 24; if (s.own) { icon (g, s.name, { x + 34, y }, 21, c); nx = x + 54; } return; }
    if (z.lead == dots) { mock79::dotAt (g, { x + 4, y }, band, s.on, 3.8f); s.lead = { x + 4, y }; nx = x + 20; if (s.own) { icon (g, s.name, { x + 30, y }, 21, c); nx = x + 50; } return; }
    if (s.own) icon (g, s.name, o, 23, c); else mock79::dotAt (g, o, band, s.on, 4.0f); nx = x + 32;
}
inline void row (G& g, Look& n, Col& b, Slot& s, const Style& z, float x, float y, float w, int k)
{
    const C c = s.on ? b.c : w_ (.30f); s.row = R (x - 6, y - 18, w + 12, 39); s.line = R (x + 7, y + 17, w - 14, 1.8f); float nx = x; const float q = s.hover, yy = y - 1; if (q > .01f) { g.setColour (st::paper().withAlpha (.035f * q)); g.fillRoundedRectangle (s.row.reduced (0, 1), 8); }
    if (s.flash > .01f) st::drawGlow (g, { z.lead == dots ? s.own ? x + 26 : x + 4 : x + 11, yy }, 22, b.c, .8f * s.flash); lead (g, s, z, c.interpolatedWith (juce::Colours::white, .6f * s.flash), b.c, x, yy, k, nx);
    // The name, who made it; under the mouse the LFO's button and the grip come in from the right.
    const float right = x + w, moved = 58 * ease (q), room = right - 48 - moved - nx; say (g, s.name, nx, y - 7, st::light (18.0f), w_ (s.on ? 1.0f : .42f), J::centredLeft, room); say (g, s.maker, nx + 1, y + 7.5f, st::body (11.0f, true), w_ (s.on ? .46f : .26f), J::centredLeft, room);
    say (g, pc (s.now), right - moved, y - 6, st::light (16.5f), s.on ? c.brighter (.2f) : c, J::centredRight, 60);
    if (q > .02f) { G::ScopedSaveState o (g); g.setOpacity (1); s.wave = R (32, 26).withCentre ({ right - 34 + 18 * (1 - ease (q)), y - 6 }); const bool over = s.wave.contains (n.mouse); g.setColour ((s.lfo ? b.c : st::paper()).withAlpha ((over ? .30f : .12f) * q)); g.fillRoundedRectangle (s.wave, 8); lfoSign (g, s.wave.getCentre(), (s.lfo ? b.c.brighter (over ? .4f : .1f) : w_ (over ? .95f : .62f)).withMultipliedAlpha (q), 1.25f); st::drawGrip (g, { right - 6, y - 6 }, w_ (.55f * q)); } else s.wave = {};
    // Its line: how far something moves it, how much one hears now, the small fader.
    const R m = s.line; g.setColour (st::paper().withAlpha (.11f)); g.fillRoundedRectangle (m, .9f); if (s.lfo) { const float a = juce::jmax (0.0f, s.mix - .26f), e = juce::jmin (1.0f, s.mix + .26f); g.setColour (c.withAlpha (s.on ? .30f : .16f)); g.fillRoundedRectangle (R (m.getX() + m.getWidth() * a, m.getCentreY() - 3.2f, m.getWidth() * (e - a), 6.4f), 3.2f); }
    g.setColour (c.interpolatedWith (juce::Colours::white, .7f * s.flash)); g.fillRoundedRectangle (m.withWidth (m.getWidth() * s.now), .9f); { G::ScopedSaveState o (g); if (! s.on) g.setOpacity (.55f); st::drawFaderCap (g, { m.getX() + m.getWidth() * s.now, m.getCentreY() }, .55f, .16f * q); }
}
inline void foot (G& g, const Col& c, float x, float y, float w) { const auto b = as (c); volume (g, b, x + 6, y, w - 112); mixKnob (g, b, x + w - 66, y - 6); }
inline void band (G& g, Look& n, Col& b, int i, const Style& z, float x0)
{
    const bool framed = z.edge != none; const float x = x0 + (framed ? 16.0f : 4.0f), w = cw - (framed ? 32.0f : 14.0f); const R r (x0, z.edge == frameLine ? 466.0f : 446.0f, cw, z.edge == frameLine ? 222.0f : 242.0f); const float head = 472;
    if (z.edge == corners) ink::drawFrame (g, r.reduced (1), b.c.withAlpha (.80f), 20, 2.0f); if (z.edge == cornersUnderMouse) ink::drawFrame (g, r.reduced (1).expanded (3 * (1 - b.hover)), b.c.withAlpha (.16f + .74f * b.hover), 20, 2.0f); if (z.edge == frame) { g.setColour (b.c.withAlpha (.42f)); g.drawRoundedRectangle (r.reduced (.6f), 14, 1.2f); }
    const float glow = b.flash; if (glow > .01f) st::drawGlow (g, { x + 20, head + 4 }, 60, b.c, .7f * glow); const C big = b.c.interpolatedWith (juce::Colours::white, .75f * glow);
    if (z.edge == frameLine)
    {
        g.setColour (b.c.withAlpha (.42f)); g.drawRoundedRectangle (r.reduced (.6f), 14, 1.2f); const auto f = st::light (14.5f); const float rw = wideOf (f, b.number > 0 ? b.from + S::fromUTF8 (" \xe2\x80\x93 ") + b.to : b.from); g.setColour (juce::Colours::black); g.fillRect (R (r.getX() + 13, r.getY() - 5, 48 + rw, 10)); g.fillRect (R (r.getRight() - 150, r.getY() - 5, 138, 10));
        g.setFont (st::light (50.0f)); g.setColour (big); g.drawText (S (b.number), R (r.getX() + 19, r.getY() - 27, 50, 50), J::centredLeft, false); say (g, b.from + S::fromUTF8 (" \xe2\x80\x93 ") + b.to, r.getX() + 52, r.getY() - 1, f, w_ (.86f)); buttons (g, b, i, r.getRight() - 16, r.getY() - 1, n.mouse, true, 26, true);
    }
    else if (b.number > 0) { g.setFont (st::light (62.0f)); g.setColour (big); g.drawText (S (b.number), R (x, head - 27, 60, 60), J::centredLeft, false); say (g, b.from + S::fromUTF8 (" \xe2\x80\x93 ") + b.to, x + 48, head - 10, st::light (16.0f), w_ (.84f)); buttons (g, b, i, x + w, head + 15, n.mouse, z.signs); }
    else { say (g, b.title, x, head + 2, st::light (40.0f), b.c); say (g, b.from, x + w, head - 10, st::light (16.0f), w_ (.80f), J::centredRight); const float y = head + 15; pill (g, R (x + w - 31, y - 13.5f, 31, 27), n.mouse, {}, 2, b, 0); pill (g, R (x + w - 67, y - 13.5f, 31, 27), n.mouse, {}, 1, b, 0); }
    const float first = z.edge == frameLine ? 510.0f : 523.0f, pitch = 40; const int count = (int) b.fx.size(); for (int k = 0; k < count; ++k) row (g, n, b, b.fx[(size_t) k], z, x, first + pitch * (float) k, w, k); if (count < 3) plus (g, { x + (z.lead == dots ? 4.0f : z.lead == numbers ? 5.0f : 11.0f), first + pitch * (float) count - 3 }, 7, w_ (.6f)); if (b.number > 0) foot (g, b, x, 661, w);
}
inline void paint (G& g, Look& n, const Style& z)
{
    { Now q; q.in = n.in; q.out = n.out; q.b.resize (1); topRow (g, q, 428, 3, n.b[1].c); if (n.lit >= 0) { const auto f = st::light (17.0f); const float x = n.lit == 0 ? 28.0f : 28 + wideOf (f, "Pre") + 34, wd = wideOf (f, n.lit == 0 ? "Pre" : "Post"); g.setColour (juce::Colours::black); g.fillRect (R (x - 3, 416, wd + 6, 24)); say (g, n.lit == 0 ? "Pre" : "Post", x, 428, f, st::accent().brighter (.2f)); } }
    G::ScopedSaveState o (g); const bool still = std::abs (n.scroll) < .001f; g.reduceClipRegion ((still ? R (0, 409, 1000, 291) : R (18, 441, 964, 259)).toNearestInt()); for (int k = 0; k < (int) n.b.size(); ++k) { const float x = 24 + 320.0f * ((float) (k - 1) - n.scroll); if (x > -330 && x < 1010 && ! (still && (x < 0 || x > 960))) band (g, n, n.b[(size_t) k], k - 1, z, x); }
    // Where one is: Pre, the bands, Post.
    if (n.wave) { const R rail (420, 693, 160, 2); g.setColour (st::paper().withAlpha (.12f)); g.fillRoundedRectangle (rail, 1); g.setColour (st::paper().withAlpha (.75f)); g.fillRoundedRectangle (R (rail.getX() + rail.getWidth() * (n.scroll + 1) / 5, 692.5f, rail.getWidth() * .6f, 3), 1.5f); }
}
struct Step { double from, to; std::function<P()> at; };
inline void films (const juce::File& dir, const S& only)
{
    mock57::Host h; h.bands (3); h.put (0, 0, "Compressor"); h.put (0, 1, "Saturation"); h.put (1, 0, "Distortion"); h.put (1, 1, "Chorus"); h.put (2, 0, "Hyper / Dimension"); h.put (2, 1, "Reverb"); mock57::pump (300); for (int i = 0; i < 40; ++i) { h.beat.play (h.p, 1 / 30.0); mock57::pump (12); }
    const auto fresh = [&] { Look n; n.b = { { "Pre", "Before the bands", "", { { "Pro-Q 3", "FabFilter" }, { "Utility", "Thomas Ross", true } }, .72f, 1, st::quiet (.80f), 0 }, { "Band 1", "0 Hz", "250 Hz", { { "Pro-C 2", "FabFilter" }, { "Decapitator", "Soundtoys", false, .62f } }, .72f, 1, {}, 1 }, { "Band 2", "250 Hz", "2.5 kHz", { { "RC-20 Retro Color", "XLN Audio", false, .46f, true }, { "Chorus", "Thomas Ross", true, .37f }, { "ShaperBox 3", "Cableguys" } }, .72f, .85f, {}, 2 }, { "Band 3", "2.5 kHz", "24 kHz", { { "ValhallaVintageVerb", "Valhalla DSP", false, .40f, true }, { "Delay", "Thomas Ross", true, .70f } }, .72f, 1, {}, 3 }, { "Post", "After the bands", "", { { "Reverb", "Thomas Ross", true, .24f }, { "Pro-L 2", "FabFilter" } }, .72f, 1, st::quiet (.80f), 0 } }; for (int i = 0; i < 3; ++i) n.b[(size_t) i + 1].c = triad::ui::bandColour (i); return n; };
    Look n = fresh(); const float dt = 1 / 30.0f; const bool stills = only.contains ("stills"); double clock = 0;
    const auto step = [&] { n.t += dt; clock += dt; h.beat.play (h.p, dt); const auto m = h.p.takeMeters(); mock57::pump (5); const auto place = [] (float v) { return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (v, -60.0f) + 60) / 66); }; const auto near_ = [dt] (float& v, bool on, float speed) { v = juce::jlimit (0.0f, 1.0f, v + (on ? 1.0f : -1.0f) * dt * speed); };
        for (int i = 0; i < (int) n.b.size(); ++i) { auto& b = n.b[(size_t) i]; if (b.number > 0) { const float to = place (m.bands[(size_t) b.number - 1]); b.level = juce::jmax (to, b.level - dt * .75f); if (b.level >= b.hold) { b.hold = b.level; b.held = .7f; } else if ((b.held -= dt) < 0) b.hold = juce::jmax (b.level, b.hold - dt * .5f); } const float x = 24 + 320.0f * ((float) (i - 1) - n.scroll); near_ (b.hover, R (x, 446, cw, 242).contains (n.mouse), 6); b.flash = juce::jmax (0.0f, b.flash - dt * 1.7f); for (auto& s : b.fx) { near_ (s.hover, s.row.contains (n.mouse), 6); s.flash = juce::jmax (0.0f, s.flash - dt * 1.7f); const float want = s.lfo ? juce::jlimit (0.0f, 1.0f, s.mix + .26f * (float) std::sin (n.t * 2.6 + i)) : s.mix; s.now = want; } }
        const auto db = [] (float v) { return juce::jmax (-60.0f, juce::Decibels::gainToDecibels (v, -60.0f)); }; if (juce::roundToInt (n.t * 30) % 6 == 0) { n.in = db (m.input); n.out = db (m.output); } };
    const auto draw = [&] (G& g, const Style& z, bool hand) { g.fillAll (juce::Colours::black); h.e->paintEntireComponent (g, false); g.setColour (juce::Colours::black); g.fillRect (R (0, 409, 1000, 291)); paint (g, n, z); if (hand) cursor (g, n.mouse); };
    static const Style styles[] { { dots, none, false }, { inPlace, corners, false }, { numbers, corners, false }, { inPlace, cornersUnderMouse, true }, { inPlace, frame, false }, { inPlace, frameLine, true }, { inPlace, corners, false }, { inPlace, corners, false }, { inPlace, corners, false } };
    for (int k = 0; k < 9; ++k)
    {
        const S name (980 + k); if (! (only.isEmpty() || only == "stills" || only.contains (name))) continue; n = fresh(); const auto z = styles[k]; n.wave = k == 6; for (int i = 0; i < 20; ++i) step(); { juce::Image im (juce::Image::RGB, 2000, 1400, true, juce::SoftwareImageType()); { G g (im); g.addTransform (juce::AffineTransform::scale (2)); if (k < 6) { n.mouse = { 780, 562 }; n.b[3].fx[1].hover = 1; n.b[3].hover = 1; } draw (g, z, false); if (k < 6) draw (g, z, false); } mock57::Film::savePng (im, dir.getChildFile (name + ".png")); } if (stills) continue; n = fresh(); n.wave = k == 6; for (int i = 0; i < 12; ++i) step();
        Mp4 film (dir.getChildFile (name + ".mp4"), 1000, 700, 1.5f); const P away (505, 694); n.mouse = away; std::vector<Step> way; double all = 9.0; auto& mine = n.b[1].fx[1]; auto& his = n.b[2].fx[0]; const auto cap = [] (Slot& s) { return P (s.line.getX() + s.line.getWidth() * s.mix, s.line.getCentreY()); };
        if (k < 6) { way = { { .7, 1.4, [&] { return cap (mine); } }, { 3.2, 3.7, [&] { return mine.wave.isEmpty() ? P (mine.row.getRight() - 40, mine.row.getCentreY() - 6) : mine.wave.getCentre(); } }, { 4.4, 5.1, [&] { return his.wave.isEmpty() ? P (his.row.getRight() - 40, his.row.getCentreY() - 6) : his.wave.getCentre(); } }, { 5.9, 6.4, [&] { return his.lead.translated (3, 2); } }, { 7.7, 8.4, [&] { return away; } } }; }
        else if (k == 6) { way = { { .6, 1.1, [] { return P (40, 430); } }, { 3.0, 3.5, [] { return P (97, 430); } }, { 5.6, 6.2, [] { return P (560, 560); } } }; all = 9.0; }
        else { way = { { .5, 1.1, [] { return P (892, 28); } } }; all = 5.6; }
        P from = away; size_t done = 0; juce::Random r (980 + k); std::vector<std::array<float, 2>> jump; for (auto& b : n.b) for (auto& s : b.fx) jump.push_back ({ s.mix, juce::jlimit (.08f, 1.0f, .15f + .8f * r.nextFloat()) }); const double hit = 1.5;
        for (int f = 0; f < juce::roundToInt (all * 30); ++f)
        {
            const double t = f * (double) dt; for (size_t q = 0; q < way.size(); ++q) if (t >= way[q].from) { if (q >= done) { from = n.mouse; done = q + 1; } if (q + 1 == done) { const float u = ease ((float) ((t - way[q].from) / (way[q].to - way[q].from))); n.mouse = from + (way[q].at() - from) * u; } }
            const auto part = [&] (double a, double e) { return ease ((float) ((t - a) / (e - a))); };
            if (k < 6) { const float down = part (1.6, 2.2) * (1 - part (2.4, 3.0)); mine.mix = .62f - .34f * down; if (t > 1.5 && t < 3.1) n.mouse = cap (mine); his.on = ! (t > 6.6 && t < 7.4); }
            if (k == 6) { n.scroll = -part (1.3, 2.0) + 2 * part (3.7, 4.5) - 1 * part (6.4, 7.6); n.lit = t > 1.2 && t < 3.6 ? 0 : t >= 3.6 && t < 6.5 ? 1 : -1; }
            if (k >= 7)
            {
                // 987: every fader runs to its new place, one after the other from left to right, its icon and the band's number flare. 988: a wave of light goes through the rows from below; what it passes jumps.
                int q = 0; for (int i = 0; i < (int) n.b.size(); ++i) { auto& b = n.b[(size_t) i]; for (int s = 0; s < (int) b.fx.size(); ++s, ++q) { const double at = k == 7 ? hit + .16 * (i - 1) + .09 * s : hit + .10 * (3 - s) + .05 * (i - 1); auto& e = b.fx[(size_t) s]; const auto& j = jump[(size_t) q]; const float u = juce::jlimit (0.0f, 1.0f, (float) ((t - at) / .55)), go = 1 - std::pow (1 - u, 3.0f); e.mix = j[0] + (j[1] - j[0]) * go; if (t >= at && t < at + dt * 1.5) e.flash = 1; } const double at = k == 7 ? hit + .16 * (i - 1) : hit + .42 + .05 * (i - 1); if (b.number > 0 && t >= at && t < at + dt * 1.5) b.flash = 1; }
            }
            step(); film.add ([&] (G& g) { draw (g, z, true); if (k == 8 && t > hit - .05) { G::ScopedSaveState o (g); g.reduceClipRegion (R (0, 441, 1000, 259).toNearestInt()); for (int i = 1; i < 4; ++i) { const float u = (float) ((t - hit - .05 * (i - 1)) / .62); if (u < 0 || u > 1.25f) continue; const float y = 700 - 262 * u, a = .34f * (float) std::sin (juce::jlimit (0.0f, 1.0f, u / 1.25f) * 3.14159f), x = 24 + 320.0f * (float) (i - 1); juce::ColourGradient q (n.b[(size_t) i].c.withAlpha (0.0f), 0, y - 26, n.b[(size_t) i].c.withAlpha (0.0f), 0, y + 74, false); q.addColour (.28, n.b[(size_t) i].c.withAlpha (a)); g.setGradientFill (q); g.fillRect (R (x + 2, y - 26, cw - 4, 100)); } } });
        }
        std::cout << "  " << name << std::endl;
    }
}
}
