#pragma once
// 989 to 1000 (31 December 2026, 01:58): how the new band section lights up when it mutates, after 987 ("where it lights up all the numbers") and 988: "new versions where it like sparkles out, or like the dust comes out of it when you press mutate"; "when some are locked", "when only the chorus or the shaper box
// changes, or only the Valhalla changes". 980's look (no frame); Mute, Solo, then the lock. Every light: first all of it changes; then band 1 is locked, and only the Chorus and the Valhalla change. 999 and 1000: 987 and 988 with one plug-in at a time.
#include "Mock80.h"
namespace mock81
{
using namespace mock80; using Look = mock80::Look; using Slot = mock80::Slot; using Style = mock80::Style; using Step = mock80::Step;
struct Change { int band = 1, slot = 0; double at = 0; float from = 0, to = 0; };
struct Press { double t = 0; std::vector<Change> c; };
constexpr float pi2 = 6.2831853f; inline const P helix { 892, 28 };
inline float out (float u) { u = juce::jlimit (0.0f, 1.0f, u); return 1 - std::pow (1 - u, 3.0f); }
inline C pale (C c, float a, float white = .45f) { return c.interpolatedWith (juce::Colours::white, white).withAlpha (juce::jlimit (0.0f, 1.0f, a)); }
inline void grain (G& g, P p, float r, C c) { g.setColour (c); g.fillEllipse (R (r * 2, r * 2).withCentre (p)); }
inline void star (G& g, P p, float r, C c, float a, float turn = 0) { if (a < .01f) return; st::drawGlow (g, p, r * 1.7f, c, .5f * a); Path q; for (int i = 0; i < 8; ++i) { const float w = turn + pi2 * (float) i / 8, d = i % 2 ? r * .22f : r; const P z (p.x + d * std::sin (w), p.y - d * std::cos (w)); i == 0 ? q.startNewSubPath (z) : q.lineTo (z); } q.closeSubPath(); g.setColour (pale (c, a, .75f)); g.fillPath (q); }
inline const std::vector<P>& numeral (int n)   // points inside a band's large number, from its top left
{
    static std::map<int, std::vector<P>> kept; auto& v = kept[n]; if (v.empty()) { juce::GlyphArrangement a; a.addFittedText (st::light (62.0f), S (n), 0, 0, 60, 60, J::centredLeft, 1); Path p; a.createPath (p); juce::Random r (n * 7 + 1); for (int k = 0; k < 40000 && v.size() < 190; ++k) { const P q (r.nextFloat() * 60, r.nextFloat() * 60); if (p.contains (q)) v.push_back (q); } } return v;
}
inline float colX (int band) { return 24 + 320.0f * (float) (band - 1); }
inline P numberAt (int band) { return { colX (band) + 4, 445 }; }
inline P capAt (const Slot& s, float v) { return { s.line.getX() + s.line.getWidth() * v, s.line.getCentreY() }; }
// When each of them comes, by the light.
inline double when (int light, const Change& c, int order, juce::Random& r)
{
    const double b = c.band - 1, s = c.slot; switch (light)
    {
        case 990: return .14 * b + .10 * s; case 991: return .42 + .085 * order; case 992: return .10 * b + .06 * s; case 993: return .12 * b + .15 * s; case 994: return .34 + .55 * r.nextDouble(); case 995: return .13 + .115 * s + .07 * b;
        case 996: case 1000: return .10 * (3 - s) + .05 * b; case 997: return .30 * b + .26 * c.from; case 998: return .11 * order; default: return .16 * b + .09 * s;
    }
}
inline void under (int light, G& g, Look& n, const Press& p, double t)
{
    const float e = (float) (t - p.t); if (e < 0 || e > 3) return; std::set<int> bands; for (const auto& c : p.c) bands.insert (c.band);
    if (light == 996 || light == 1000) for (int b : bands) { const float u = (e - .05f * (float) (b - 1)) / .62f; if (u < 0 || u > 1.25f) continue; const C k = n.b[(size_t) b].c; const float y = 700 - 262 * u, a = .34f * std::sin (juce::jlimit (0.0f, 1.0f, u / 1.25f) * 3.14159f); juce::ColourGradient q (k.withAlpha (0.0f), 0, y - 26, k.withAlpha (0.0f), 0, y + 74, false); q.addColour (.28, k.withAlpha (a)); juce::ignoreUnused (q); const float x0 = colX (b) - 8, x1 = x0 + cw + 4; for (int side = 0; side < 13; ++side) { const float in = 4.0f * (float) side, f = side == 12 ? 1.0f : ease ((float) (side + 1) / 13); juce::ColourGradient v (k.withAlpha (0.0f), 0, y - 26, k.withAlpha (0.0f), 0, y + 74, false); v.addColour (.28, k.withAlpha (a * f)); g.setGradientFill (v); if (side == 12) g.fillRect (R::leftTopRightBottom (x0 + in, y - 26, x1 - in, y + 74)); else { g.fillRect (R (x0 + in, y - 26, 4, 100)); g.fillRect (R (x1 - in - 4, y - 26, 4, 100)); } } }
    if (light == 997) { const float x = -120 + 1240 * e / 1.05f; for (int b : bands) { const C k = n.b[(size_t) b].c; G::ScopedSaveState o (g); g.reduceClipRegion (R (colX (b) - 8, 430, 320, 270).toNearestInt()); for (int q = 0; q < 54; ++q) { const float f = std::sin (3.14159f * ((float) q + .5f) / 54); juce::ColourGradient v (k.withAlpha (0.0f), x - 130, 0, k.withAlpha (0.0f), x + 34, 0, false); v.addColour (.80, k.withAlpha (.40f * std::pow (f, .7f))); g.setGradientFill (v); g.fillRect (R (x - 130, 430 + 5 * (float) q, 164, 5)); } } }
    if (light == 995) for (int b : bands) { const C k = n.b[(size_t) b].c; const P o = numberAt (b).translated (17, 31); G::ScopedSaveState z (g); g.reduceClipRegion (R (colX (b) - 6, 416, cw + 6, 284).toNearestInt()); for (int q = 0; q < 3; ++q) { const float u = e - .07f * (float) (b - 1) - .16f * (float) q; if (u < 0) continue; const float r = 18 + 360 * u, a = juce::jmax (0.0f, 1 - u / .95f) * (1 - .25f * (float) q); g.setColour (k.withAlpha (.10f * a)); g.drawEllipse (R (r * 2, r * 2).withCentre (o), 26); g.setColour (pale (k, .55f * a, .3f)); g.drawEllipse (R (r * 2, r * 2).withCentre (o), 1.8f); } }
}
inline void over (int light, G& g, Look& n, const Press& p, double t)
{
    const float whole = (float) (t - p.t); if (whole < -.01f || whole > 3.2f) return; std::map<int, double> first; for (const auto& c : p.c) { const auto i = first.find (c.band); if (i == first.end() || c.at < i->second) first[c.band] = c.at; }
    // From the numbers.
    for (const auto& [b, at] : first)
    {
        const float e = (float) (t - at); if (e < 0) continue; const C k = n.b[(size_t) b].c; const P o = numberAt (b); juce::Random r (b * 31 + (int) (p.t * 10));
        if (light == 989) for (int q = 0; q < 34; ++q) { const float w = r.nextFloat() * pi2, sp = 45 + 150 * r.nextFloat(), life = .55f + .6f * r.nextFloat(), size = 1.6f + 3.6f * r.nextFloat(), late = .10f * r.nextFloat(); const float u = e - late; if (u < 0 || u > life) continue; const float d = sp * (1 - std::exp (-2.6f * u)) / 1.3f, a = 1 - u / life; star (g, { o.x + 18 + d * std::cos (w), o.y + 31 + d * std::sin (w) + 40 * u * u }, size, k, a * (.55f + .45f * std::sin (u * 34 + (float) q)), u * 2); }
        if (light == 990) { const auto& all = numeral (b); for (size_t q = 0; q < all.size(); ++q) { const float late = .16f * r.nextFloat(), life = 1.0f + 1.1f * r.nextFloat(), up = 26 + 60 * r.nextFloat(), side = -14 + 80 * r.nextFloat(), size = .7f + 1.1f * r.nextFloat(), wob = r.nextFloat() * pi2, u = e - late; if (u < 0 || u > life) continue; const float h = out (u / life); grain (g, { o.x + all[q].x + side * h + 7 * std::sin (wob + u * 3.4f) * h, o.y - 1 + all[q].y - up * h }, size * (1 - .4f * u / life), pale (k, .95f * (1 - u / life), .4f)); } }
    }
    int order = 0; for (const auto& c : p.c)
    {
        auto& b = n.b[(size_t) c.band]; auto& s = b.fx[(size_t) c.slot]; const C k = b.c; const float e = (float) (t - c.at); juce::Random r (c.band * 97 + c.slot * 13 + (int) (p.t * 10)); const int mine = order++; const float now = c.from + (c.to - c.from) * out (e / .55f); const P cap = capAt (s, juce::jlimit (0.0f, 1.0f, now)); const auto place = [&] (float at) { return capAt (s, c.from + (c.to - c.from) * out (at / .55f)); };
        if (light == 989 && e >= 0) for (int q = 0; q < 24; ++q) { const float born = .42f * (float) q / 24, life = .40f + .5f * r.nextFloat(), w = -1.5708f + 1.9f * (r.nextFloat() - .5f), sp = 30 + 85 * r.nextFloat(), size = 1.3f + 2.4f * r.nextFloat(), u = e - born; if (u < 0 || u > life) continue; const P z = place (born); star (g, { z.x + sp * std::cos (w) * u, z.y + sp * std::sin (w) * u + 95 * u * u }, size, k, (1 - u / life) * (.6f + .4f * std::sin (u * 40 + (float) q)), u * 3); }
        if (light == 990 && e >= 0) for (int q = 0; q < 46; ++q) { const float born = .45f * r.nextFloat(), life = .8f + .9f * r.nextFloat(), up = 14 + 34 * r.nextFloat(), side = -8 + 34 * r.nextFloat(), size = .6f + 1.0f * r.nextFloat(), wob = r.nextFloat() * pi2, spread = 6 * (r.nextFloat() - .5f), u = e - born; if (u < 0 || u > life) continue; const P z = place (born); const float h = out (u / life); grain (g, { z.x + spread + side * h + 4 * std::sin (wob + u * 4) * h, z.y + spread * .5f - up * h }, size, pale (k, .85f * (1 - u / life), .35f)); }
        if (light == 991)
        {
            const float go = (float) (t - (c.at - .42)) / .42f; const P a = helix, z = s.lead; const P m ((a.x + z.x) * .5f + 90 * (float) (mine % 3 - 1), juce::jmin (a.y + 90.0f, z.y - 160)); const auto along = [&] (float u) { return a * ((1 - u) * (1 - u)) + m * (2 * u * (1 - u)) + z * (u * u); };
            if (go > 0 && go < 1.35f) for (int q = 0; q < 26; ++q) { const float u = go * go * (3 - 2 * juce::jmin (1.0f, go)) - .018f * (float) q; if (u < 0 || u > 1) continue; const float w = 1 - (float) q / 26; grain (g, along (u), .7f + 2.5f * w, pale (k, .9f * w * w, .2f + .6f * w)); if (q == 0) st::drawGlow (g, along (u), 16, k, .9f); }
            if (e >= 0) for (int q = 0; q < 16; ++q) { const float w = r.nextFloat() * pi2, sp = 40 + 80 * r.nextFloat(), life = .3f + .4f * r.nextFloat(), size = 1.2f + 2.2f * r.nextFloat(); if (e > life) continue; star (g, { z.x + sp * std::cos (w) * e, z.y + sp * std::sin (w) * e }, size, k, 1 - e / life, e * 4); }
        }
        if (light == 992 && e >= 0 && e < 1.7f) { const float a = 1 - e / 1.7f; const P f = capAt (s, c.from); const R path = R::leftTopRightBottom (juce::jmin (f.x, cap.x), cap.y - 4, juce::jmax (f.x, cap.x), cap.y + 4); const bool right = c.to > c.from; juce::ColourGradient q (pale (k, right ? .10f * a : .95f * a, right ? .1f : .7f), path.getX(), 0, pale (k, right ? .95f * a : .10f * a, right ? .7f : .1f), path.getRight(), 0, false); g.setGradientFill (q); g.fillRoundedRectangle (path.reduced (0, 1.6f), 2.4f); g.setGradientFill (juce::ColourGradient (k.withAlpha (right ? 0.0f : .42f * a), path.getX(), 0, k.withAlpha (right ? .42f * a : 0.0f), path.getRight(), 0, false)); g.fillRoundedRectangle (path.expanded (0, 5), 9); st::drawGlow (g, cap, 20, k, .8f * a); }
        if (light == 993 && e >= 0 && e < 1.15f) { const auto f = st::light (18.0f); const float nx = s.row.getX() + 6 + (s.own ? 50.0f : 20.0f), wd = wideOf (f, s.name), y = s.row.getY() + 10, x = nx - 30 + (wd + 90) * e / .75f; { G::ScopedSaveState o (g); g.reduceClipRegion (R (x - 58, y - 14, 58, 28).toNearestInt()); say (g, s.name, nx, y, f, k.interpolatedWith (juce::Colours::white, .15f), J::centredLeft, 260); } if (x > nx - 10 && x < nx + wd + 30) { st::drawGlow (g, { x - 26, y }, 30, k, .75f); } const float lx = s.line.getX() + (s.line.getWidth()) * e / .75f; if (e < .75f) { const float a = std::sin (3.14159f * e / .75f); star (g, { lx, s.line.getCentreY() }, 7, k, a, 0); for (int q = 1; q < 22; ++q) if (lx - 4.0f * (float) q > s.line.getX()) grain (g, { lx - 4.0f * (float) q, s.line.getCentreY() }, 2.3f * (1 - (float) q / 22), pale (k, a * (1 - (float) q / 22), .5f)); } }
        if (light == 994)
        {
            const float go = (float) (t - (c.at - .34)) / .34f; const P z = capAt (s, c.from); if (go > 0 && go < 1) { const float y = 414 + (z.y - 414) * go * go; for (int q = 0; q < 16; ++q) { const float w = 1 - (float) q / 16; grain (g, { z.x + 1.6f * (float) q * .4f, y - 4.5f * (float) q * (.3f + go) }, .6f + 1.8f * w, pale (k, .9f * w * w, .3f + .5f * w)); } star (g, { z.x, y }, 6, k, 1, go * 3); }
            if (e >= 0 && e < .7f) { const float a = 1 - e / .7f; g.setColour (pale (k, .55f * a, .4f)); g.drawEllipse (R (60 * out (e / .7f), 16 * out (e / .7f)).withCentre (z), 1.5f); for (int q = 0; q < 12; ++q) { const float w = -3.14f * r.nextFloat(), sp = 40 + 80 * r.nextFloat(); star (g, { z.x + sp * std::cos (w) * e, z.y + sp * std::sin (w) * e + 130 * e * e }, 1.2f + 1.8f * r.nextFloat(), k, a, e * 3); } }
        }
        if (light == 995 && e >= 0 && e < .6f) star (g, cap, 7 * (1 - e / .6f) + 2, k, 1 - e / .6f, e * 2);
        if (light == 997 && e >= 0 && e < .9f) for (int q = 0; q < 14; ++q) { const float life = .4f + .5f * r.nextFloat(), dx = 60 * r.nextFloat(), dy = 26 * (r.nextFloat() - .5f); if (e > life) continue; star (g, { cap.x + dx * out (e / life), cap.y - 8 + dy }, 1.5f + 2.6f * r.nextFloat(), k, (1 - e / life) * (.5f + .5f * std::sin (e * 38 + (float) q * 2)), e); }
    }
    if (light == 996) for (const auto& [b, at] : first) { juce::Random r (b * 41 + (int) (p.t * 10)); const C k = n.b[(size_t) b].c; for (int q = 0; q < 120; ++q) { const float x = colX (b) + 290 * r.nextFloat(), born = .62f * r.nextFloat(), life = .6f + .9f * r.nextFloat(), up = 22 + 60 * r.nextFloat(), size = .7f + 1.3f * r.nextFloat(), wob = r.nextFloat() * pi2, u = whole - .05f * (float) (b - 1) - born; if (u < 0 || u > life) continue; grain (g, { x + 7 * std::sin (wob + 3 * u), 700 - 262 * born / .62f - up * out (u / life) }, size, pale (k, .9f * (1 - u / life), .4f)); } }
    if (light == 998 && ! p.c.empty())
    {
        // From star to star, through everything that changed.
        std::vector<P> v; std::vector<C> k; int was = -1; for (const auto& c : p.c) { auto& b = n.b[(size_t) c.band]; if (c.band != was) { v.push_back (numberAt (c.band).translated (17, 30)); k.push_back (b.c); was = c.band; } v.push_back (capAt (b.fx[(size_t) c.slot], juce::jlimit (0.0f, 1.0f, c.from + (c.to - c.from) * out ((float) (t - c.at) / .55f)))); k.push_back (b.c); }
        const float each = .085f, fade = juce::jlimit (0.0f, 1.0f, (2.3f - whole) / .8f); for (size_t i = 0; i < v.size(); ++i) { const float e = whole - each * (float) i; if (e < 0) continue; if (i + 1 < v.size()) { const P z = v[i] + (v[i + 1] - v[i]) * juce::jmin (1.0f, e / each); g.setGradientFill (juce::ColourGradient (pale (k[i], .75f * fade, .35f), v[i], pale (k[i + 1], .75f * fade, .35f), v[i + 1], false)); g.drawLine ({ v[i], z }, 1.2f); g.setGradientFill (juce::ColourGradient (k[i].withAlpha (.20f * fade), v[i], k[i + 1].withAlpha (.20f * fade), v[i + 1], false)); g.drawLine ({ v[i], z }, 6.0f); } star (g, v[i], 5 + 6 * juce::jmax (0.0f, 1 - e / .4f), k[i], fade * (.75f + .25f * std::sin (e * 9 + (float) i)), .3f * e); }
    }
}
inline void films (const juce::File& dir, const S& only)
{
    lockLast = true; mock57::Host h; h.bands (3); h.put (0, 0, "Compressor"); h.put (0, 1, "Saturation"); h.put (1, 0, "Distortion"); h.put (1, 1, "Chorus"); h.put (2, 0, "Hyper / Dimension"); h.put (2, 1, "Reverb"); mock57::pump (300); for (int i = 0; i < 40; ++i) { h.beat.play (h.p, 1 / 30.0); mock57::pump (12); }
    const auto fresh = [&] { Look n; n.b = { { "Pre", "", "", {}, .72f, 1, st::quiet (.80f), 0 }, { "Band 1", "0 Hz", "250 Hz", { { "Pro-C 2", "FabFilter" }, { "Decapitator", "Soundtoys", false, .62f } }, .72f, 1, {}, 1 }, { "Band 2", "250 Hz", "2.5 kHz", { { "RC-20 Retro Color", "XLN Audio", false, .46f, true }, { "Chorus", "Thomas Ross", true, .37f }, { "ShaperBox 3", "Cableguys" } }, .72f, .85f, {}, 2 }, { "Band 3", "2.5 kHz", "24 kHz", { { "ValhallaVintageVerb", "Valhalla DSP", false, .34f }, { "Delay", "Thomas Ross", true, .70f } }, .72f, 1, {}, 3 }, { "Post", "", "", {}, .72f, 1, st::quiet (.80f), 0 } }; for (int i = 0; i < 3; ++i) n.b[(size_t) i + 1].c = triad::ui::bandColour (i); return n; };
    const float dt = 1 / 30.0f; const Style z { dots, none, false };
    for (int k = 989; k <= 1000; ++k)
    {
        const S name (k); if (! (only.isEmpty() || only.contains (name))) continue; Look n = fresh(); juce::Random r (k * 3 + 1); const bool single = k >= 999; const int light = k == 999 ? 987 : k; double end = 7.6; std::vector<Press> p; std::vector<Step> way; const P away (560, 696);
        const auto press = [&] (double t, std::vector<std::pair<int, int>> who, std::vector<float> to) { Press q; q.t = t; int o = 0; for (const auto& [b, s] : who) { Change c; c.band = b; c.slot = s; c.to = to[(size_t) o]; float from = n.b[(size_t) b].fx[(size_t) s].mix; for (const auto& e : p) for (const auto& d : e.c) if (d.band == b && d.slot == s) from = d.to; c.from = from; c.at = t + when (light, c, o++, r); q.c.push_back (c); } p.push_back (std::move (q)); };
        const std::vector<std::pair<int, int>> everything { { 1, 0 }, { 1, 1 }, { 2, 0 }, { 2, 1 }, { 2, 2 }, { 3, 0 }, { 3, 1 } }; double lockedAt = 99;
        if (single) { press (1.2, { { 2, 1 } }, { .82f }); press (3.4, { { 2, 2 } }, { .30f }); press (5.6, { { 3, 0 } }, { .78f }); way = { { .4, .9, [] { return helix; } } }; end = 7.9; }
        else { press (1.2, everything, { .72f, .22f, .66f, .84f, .48f, .74f, .26f }); lockedAt = 3.95; press (5.1, { { 2, 1 }, { 3, 0 } }, { .28f, .30f }); way = { { .4, .9, [] { return helix; } }, { 3.2, 3.8, [&n] { return n.b[1].lockAt.getCentre(); } }, { 4.2, 4.8, [] { return helix; } } }; }
        n.mouse = away; P from = away; size_t done = 0; Mp4 film (dir.getChildFile (name + ".mp4"), 1000, 700, 1.5f);
        for (int f = 0; f < juce::roundToInt (end * 30); ++f)
        {
            const double t = f * (double) dt; n.t += dt; for (size_t q = 0; q < way.size(); ++q) if (t >= way[q].from) { if (q >= done) { from = n.mouse; done = q + 1; } if (q + 1 == done) n.mouse = from + (way[q].at() - from) * ease ((float) ((t - way[q].from) / (way[q].to - way[q].from))); } n.b[1].locked = t >= lockedAt;
            h.beat.play (h.p, dt); const auto m = h.p.takeMeters(); mock57::pump (5); const auto place = [] (float v) { return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (v, -60.0f) + 60) / 66); };
            for (int i = 1; i < 4; ++i) { auto& b = n.b[(size_t) i]; const float to = place (m.bands[(size_t) i - 1]); b.level = juce::jmax (to, b.level - dt * .75f); if (b.level >= b.hold) { b.hold = b.level; b.held = .7f; } else if ((b.held -= dt) < 0) b.hold = juce::jmax (b.level, b.hold - dt * .5f); b.flash = juce::jmax (0.0f, b.flash - dt * 1.25f); for (auto& s : b.fx) { s.flash = juce::jmax (0.0f, s.flash - dt * 1.45f); s.hover = juce::jlimit (0.0f, 1.0f, s.hover + (s.row.contains (n.mouse) ? 1.0f : -1.0f) * dt * 6); } }
            for (const auto& q : p) for (const auto& c : q.c) { auto& s = n.b[(size_t) c.band].fx[(size_t) c.slot]; if (t >= c.at) { s.mix = c.from + (c.to - c.from) * out ((float) (t - c.at) / .55f); if (t < c.at + dt * 1.5) { s.flash = 1; n.b[(size_t) c.band].flash = 1; } } }
            for (int i = 1; i < 4; ++i) for (auto& s : n.b[(size_t) i].fx) s.now = s.lfo ? juce::jlimit (0.0f, 1.0f, s.mix + .22f * (float) std::sin (n.t * 2.6 + i)) : s.mix; const auto db = [] (float v) { return juce::jmax (-60.0f, juce::Decibels::gainToDecibels (v, -60.0f)); }; if (f % 6 == 0) { n.in = db (m.input); n.out = db (m.output); }
            film.add ([&] (G& g) { g.fillAll (juce::Colours::black); h.e->paintEntireComponent (g, false); g.setColour (juce::Colours::black); g.fillRect (R (0, 409, 1000, 291)); for (const auto& q : p) under (light, g, n, q, t); paint (g, n, z); for (const auto& q : p) over (light, g, n, q, t); cursor (g, n.mouse); });
        }
        std::cout << "  " << name << std::endl;
    }
}
}
