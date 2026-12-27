#pragma once
// Mock-ups for v27 (27 December, 22:05: "build everything else"): the drop-down menus that are left ("just looks really ugly"): Route to 545 to 547, an effect's types 548 and 549, note values
// 550 and 551, Triad Time's patterns 552 and 553. What they list, the curves and the waves are the plug-in's own: the types' pictures are measured from the effect itself.
#include "Mock42.h"
#include "../Source/TimePresets.h"
#include "../Source/Stitch/StitchFx.h"
#include <numeric>
namespace mock45
{
using namespace mock42; using J_ = juce::Justification;
inline C ink (float a) { return triad::stitch::quiet (a); }
inline C lit() { return stitch::menuLit (stitch::accent()).brighter (0.1f); }
inline float wide (const S& t, float size, bool thin = false) { return textWidth (t, thin ? stitch::light (size) : stitch::body (size, true)); }
// a sheet as the preset menu is: dark, round, a shadow, the page behind it dimmed
inline void sheet (G& g, R r) { juce::DropShadow (juce::Colours::black.withAlpha (0.75f), 34, { 0, 12 }).drawForRectangle (g, r.toNearestInt()); g.setColour (stitch::menuBack()); g.fillRoundedRectangle (r, 14.0f); }
inline void wave (G& g, P c, C col) { Path p; for (int i = 0; i <= 24; ++i) { const float u = (float) i / 24.0f; const P q (c.x - 9 + 18 * u, c.y - 4.5f * std::sin (u * 12.566f)); if (i) p.lineTo (q); else p.startNewSubPath (q); } g.setColour (col); g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
struct Knob { S name, value; float at; bool on; };
struct Part { S name, type; std::vector<Knob> knobs; };
inline S clean (S s) { for (int k = 0; k < 3; ++k) s = s.trim(); return s.substring (0, 1).toUpperCase() + s.substring (1); }
inline S brief (const S& s) { return s.startsWith ("Sweep") ? S ("Sweep") : s.startsWith ("Widen") ? S ("Widen") : s.startsWith ("Low cut") ? S ("Low cut") : s.startsWith ("High cut") ? S ("High cut") : s; }
// What an LFO of this band can be sent to, as Triad lists it.
inline std::vector<Part> parts (TriadProcessor& p, int band)
{
    std::vector<Part> all; Part own { "Band " + S (band + 1), {}, {} }; const auto linked = [&] (const TriadProcessor::Destination& d) { for (int r = 0; r < p.getRouteCount (band); ++r) { const auto q = p.getRouteInfo (band, r); if (! q.muted && q.destination == d) return true; } return false; };
    for (const auto& [d, name] : p.getDestinations (band)) if (d.kind != TriadProcessor::Destination::slotMix) own.knobs.push_back ({ clean (name.replace ("Band ", {}).replace ("band ", {})), {}, 0.7f, linked (d) }); std::swap (own.knobs[0], own.knobs[1]); all.push_back (own);
    for (int s = 0; s < p.getSlotCount (band); ++s) if (auto* f = dynamic_cast<StitchFx*> (p.getHostedEffect (band, s))) { Part q { f->type(), f->type(), {} }; for (const auto& [d, name] : p.getEffectParameters (band, s)) { if (! f->face().knobUsed (d.parameter) || f->face().knobName (d.parameter).trim().isEmpty()) continue; const float v = f->knob (d.parameter).getValue(); q.knobs.push_back ({ f->face().knobName (d.parameter), f->face().knobText (d.parameter, v), v, linked (d) }); } all.push_back (q); }
    return all;
}
inline void learn (G& g, float x, float y) { stitch::drawKnob (g, { x + 9, y }, 8.0f, 0.3f, ink (0.8f), 0); say (g, "Learn", x + 26, y, 15, ink (.9f)); say (g, "turn a knob yourself", x + 26 + wide ("Learn", 15) + 12, y, 13, ink (.42f)); }
inline void icon (G& g, P c, const S& type, C col, float size = 22.0f) { if (type.isNotEmpty()) triad::live::drawFxIcon (g, R (size, size).withCentre (c), type, col); else { Path m; for (int i = 0; i <= 30; ++i) { const float u = (float) i / 30.0f; const P q (c.x - 11 + 22 * u, c.y + 7 - 14 * std::exp (-std::pow ((u - .5f) / .2f, 2.0f))); if (i) m.lineTo (q); else m.startNewSubPath (q); } g.setColour (col); g.strokePath (m, juce::PathStrokeType (1.6f)); } }
// ---- Route to -----------------------------------------------------------------------------------------------------------------------------
inline juce::Rectangle<int> routeColumns (G& g, const std::vector<Part>& all, C band, P at)
{
    constexpr float row = 31, col = 148; size_t most = 0; for (const auto& q : all) most = juce::jmax (most, q.knobs.size()); const R r (at.x, at.y, 34 + col * (float) all.size() + 6, 116 + row * (float) most + 40); sheet (g, r);
    say (g, "Route to", r.getX() + 30, r.getY() + 34, 21, W (.95f), J_::centredLeft, true); say (g, "LFO 1", r.getRight() - 28, r.getY() + 34, 14, band, J_::centredRight);
    for (size_t i = 0; i < all.size(); ++i)
    {
        const float x = r.getX() + 30 + col * (float) i; icon (g, { x + 11, r.getY() + 80 }, all[i].type, i == 0 ? band : ink (.75f)); say (g, all[i].name, x + 30, r.getY() + 80, 15, i == 0 ? band : W (.95f));
        for (size_t k = 0; k < all[i].knobs.size(); ++k) { const auto& q = all[i].knobs[k]; const float y = r.getY() + 116 + row * (float) k; const bool over = i == 2 && k == 0; const float e = say (g, brief (q.name), x, y, 15, q.on ? band : over ? lit() : ink (.72f)); if (q.on) wave (g, { e + 17, y }, band); if (over) pointer (g, { x + 40, y + 5 }); }
    }
    learn (g, r.getX() + 30, r.getBottom() - 28); return r.toNearestInt();
}
inline juce::Rectangle<int> routeKnobs (G& g, const std::vector<Part>& all, C band, P at)
{
    constexpr float row = 78, step = 70; const R r (at.x, at.y, 648, 64 + row * (float) all.size() + 50); sheet (g, r); say (g, "Route to", r.getX() + 30, r.getY() + 34, 21, W (.95f), J_::centredLeft, true); say (g, "LFO 1", r.getRight() - 28, r.getY() + 34, 14, band, J_::centredRight);
    for (size_t i = 0; i < all.size(); ++i)
    {
        const float y = r.getY() + 92 + row * (float) i; icon (g, { r.getX() + 41, y + 6 }, all[i].type, i == 0 ? band : ink (.75f)); say (g, all[i].name, r.getX() + 62, y + 6, 15, i == 0 ? band : W (.95f)); float x = r.getX() + 206;
        for (size_t k = 0; k < all[i].knobs.size() && x < r.getRight() - 30; ++k, x += step)
        {
            const auto& q = all[i].knobs[k]; const bool over = i == 2 && k == 0; if (i == 0 && k == 0) stitch::drawFaderLine (g, { x - 22, y - 6, 44, 0 }, .7f, q.on ? band : ink (.7f), 0, .7f); else if (i == 0 && k > 1) { const auto mound = [&] (float from, float to, C c, float w) { Path m; for (int s_ = 0; s_ <= 30; ++s_) { const float u = from + (to - from) * (float) s_ / 30.0f; const P z (x - 17 + 34 * u, y + 4 - 16 * std::exp (-std::pow ((u - .5f) / .2f, 2.0f))); if (s_) m.lineTo (z); else m.startNewSubPath (z); } g.setColour (c); g.strokePath (m, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
                const auto arrow_ = [&] (float ax, float way) { Path q_; q_.startNewSubPath (ax - 3 * way, y - 3); q_.lineTo (ax + 2 * way, y); q_.lineTo (ax - 3 * way, y + 3); g.setColour (ink (.8f)); g.strokePath (q_, juce::PathStrokeType (1.4f)); }; const C dim = ink (.28f), full = ink (.8f);
                if (k <= 3) mound (0, 1, full, 1.5f); else { mound (0, 1, dim, 1.5f); if (k == 4) mound (0, .5f, full, 1.7f); else mound (.5f, 1, full, 1.7f); } if (k == 2) { arrow_ (x - 19, -1); arrow_ (x + 19, 1); } if (k == 3) { arrow_ (x - 21, 1); arrow_ (x + 21, -1); } }
            else stitch::drawKnob (g, { x, y - 6 }, 14.0f, q.at, q.on ? band : over ? lit() : ink (.55f), over ? 1.0f : 0.0f);
            say (g, brief (q.name), x, y + 22, 12, q.on ? band : over ? lit() : ink (.62f), J_::centred); if (over) pointer (g, { x + 5, y });
        }
    }
    learn (g, r.getX() + 30, r.getBottom() - 28); return r.toNearestInt();
}
inline juce::Rectangle<int> routePanes (G& g, const std::vector<Part>& all, C band, P at)
{
    constexpr float row = 42, left = 206; const size_t in = 2; const int rows = juce::jmax ((int) all.size(), (int) all[in].knobs.size()); const R r (at.x, at.y, 560, 66 + row * (float) rows + 50); sheet (g, r);
    say (g, "Route to", r.getX() + 30, r.getY() + 34, 21, W (.95f), J_::centredLeft, true); say (g, "LFO 1", r.getRight() - 28, r.getY() + 34, 14, band, J_::centredRight);
    for (size_t i = 0; i < all.size(); ++i) { const float y = r.getY() + 88 + row * (float) i; const C c = i == in ? lit() : i == 0 ? band : ink (.72f); icon (g, { r.getX() + 41, y }, all[i].type, c); say (g, all[i].name, r.getX() + 62, y, 15, c); bool on = false; for (const auto& q : all[i].knobs) on = on || q.on; if (on) wave (g, { r.getX() + left - 24, y }, band); }
    for (size_t k = 0; k < all[in].knobs.size(); ++k) { const auto& q = all[in].knobs[k]; const float y = r.getY() + 88 + row * (float) k; const bool over = k == 0; stitch::drawKnob (g, { r.getX() + left + 32, y }, 10.0f, q.at, over ? lit() : ink (.55f), 0); say (g, q.name, r.getX() + left + 58, y, 15, over ? lit() : W (.85f)); say (g, q.value, r.getRight() - 28, y, 13, ink (.42f), J_::centredRight); if (over) pointer (g, { r.getX() + left + 92, y + 4 }); }
    learn (g, r.getX() + 30, r.getBottom() - 28); return r.toNearestInt();
}
// ---- an effect's types: what each does, measured from the effect ---------------------------------------------------------------------------
struct Type { S name, group; std::vector<float> line; };
inline std::vector<Type> types (const S& effect)
{
    std::vector<Type> all; auto face = triad::live::Face::make (effect); const auto modes = face->modes(); constexpr int n = 8192; constexpr double rate = 48000.0;
    for (const auto& [group, list] : face->modeGroups()) for (int m : list)
    {
        StitchFx fx (effect); fx.setPlayConfigDetails (2, 2, rate, n); fx.prepareToPlay (rate, n); fx.chooseMode (m); const auto set = [&] (const S& name, float v) { for (int k = 0; k < fx.numKnobs(); ++k) if (fx.face().fixedName (k) == name) fx.moveKnob (k, v); }; Type t { modes[m], group, {} }; juce::AudioBuffer<float> b (2, n); juce::MidiBuffer none;
        if (effect == "Filter")
        {
            set ("Resonance", .45f); set ("Res", .45f); set ("Drive", 0.0f); set ("Mix", 1.0f); for (int k = 0; k < fx.numKnobs(); ++k) if (fx.face().fixedName (k) == "Cutoff") fx.moveKnob (k, fx.face().normalise (k, 900.0f)); b.clear(); fx.processBlock (b, none); fx.processBlock (b, none); b.clear(); b.setSample (0, 0, .5f); b.setSample (1, 0, .5f); fx.processBlock (b, none);
            for (int i = 0; i < 72; ++i) { const double f = 30.0 * std::pow (600.0, i / 71.0), w = juce::MathConstants<double>::twoPi * f / rate; double re = 0, im = 0; for (int k = 0; k < n; ++k) { const double v = b.getSample (0, k); re += v * std::cos (w * k); im -= v * std::sin (w * k); } const double db = 20.0 * std::log10 (2.0 * std::sqrt (re * re + im * im) + 1.0e-6); t.line.push_back ((float) juce::jlimit (0.0, 1.0, (db + 30.0) / 48.0)); }
        }
        else
        {
            set ("Drive", .62f); set ("Mix", 1.0f); set ("Tone", 1.0f); constexpr int period = 480; for (int go = 0; go < 4; ++go) { for (int i = 0; i < n; ++i) { const float v = .55f * std::sin (juce::MathConstants<float>::twoPi * (float) ((go * n + i) % period) / (float) period); b.setSample (0, i, v); b.setSample (1, i, v); } fx.processBlock (b, none); }
            const int end = 4 * n / period * period, first = 3 * n, at = end - 2 * period - first; float top = 1.0e-4f; for (int i = 0; i < 2 * period; ++i) top = juce::jmax (top, std::abs (b.getSample (0, at + i))); for (int i = 0; i < 2 * period; i += 4) t.line.push_back (.5f + .5f * b.getSample (0, at + i) / top);
        }
        all.push_back (std::move (t));
    }
    return all;
}
inline void picture (G& g, R r, const std::vector<float>& v, C c, bool filled) { Path p; for (size_t i = 0; i < v.size(); ++i) { const P q (r.getX() + r.getWidth() * (float) i / (float) (v.size() - 1), r.getBottom() - r.getHeight() * v[i]); if (i) p.lineTo (q); else p.startNewSubPath (q); } if (filled) { Path f (p); f.lineTo (r.getBottomRight()); f.lineTo (r.getBottomLeft()); f.closeSubPath(); g.setGradientFill ({ c.withAlpha (.20f), 0, r.getY(), c.withAlpha (0.0f), 0, r.getBottom(), false }); g.fillPath (f); } g.setColour (c); g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
inline std::vector<std::pair<S, std::vector<const Type*>>> grouped (const std::vector<Type>& all) { std::vector<std::pair<S, std::vector<const Type*>>> o; for (const auto& t : all) { if (o.empty() || o.back().first != t.group) o.push_back ({ t.group, {} }); o.back().second.push_back (&t); } return o; }
inline juce::Rectangle<int> typeSheet (G& g, const S& effect, const std::vector<Type>& all, const S& now, P at, bool pictures)
{
    const auto gr = grouped (all); const bool heads = gr.size() > 1; size_t in = 0; for (size_t i = 0; i < gr.size(); ++i) for (auto* t : gr[i].second) if (t->name == now) in = i; const auto& list = gr[in].second;
    const int across = pictures ? (heads ? 5 : 4) : (heads ? 3 : 2); const float w = pictures ? 118.0f : 158.0f, h = pictures ? 80.0f : 32.0f, side = heads ? 172.0f : 0.0f; const int rows = ((int) list.size() + across - 1) / across; const float inside = juce::jmax (h * (float) rows, heads ? 36.0f * (float) gr.size() : 0.0f);
    const R r (at.x, at.y, 40 + side + w * (float) across, 70 + inside + 16); sheet (g, r); icon (g, { r.getX() + 41, r.getY() + 34 }, effect, lit()); say (g, effect, r.getX() + 62, r.getY() + 34, 21, W (.95f), J_::centredLeft, true);
    if (heads) for (size_t i = 0; i < gr.size(); ++i) { const float y = r.getY() + 88 + 36.0f * (float) i; say (g, gr[i].first, r.getX() + 30, y, 15, i == in ? lit() : ink (.72f)); say (g, S ((int) gr[i].second.size()), r.getX() + side - 12, y, 12, ink (.32f), J_::centredRight); }
    for (size_t i = 0; i < list.size(); ++i)
    {
        const bool on = list[i]->name == now; const C c = on ? lit() : ink (.8f);
        if (! pictures) { say (g, list[i]->name, r.getX() + 30 + side + w * (float) ((int) i / rows), r.getY() + 88 + h * (float) ((int) i % rows), 15, c); continue; }
        const R cell (r.getX() + 20 + side + w * (float) ((int) i % across), r.getY() + 70 + h * (float) ((int) i / across), w, h); if (on) { g.setColour (lit().withAlpha (.07f)); g.fillRoundedRectangle (cell.reduced (3), 9); }
        picture (g, { cell.getX() + 16, cell.getY() + 13, w - 32, 34 }, list[i]->line, on ? c : ink (.62f), effect == "Filter"); g.setFont (stitch::body (12.5f, true)); g.setColour (c); g.drawFittedText (list[i]->name, cell.withTop (cell.getBottom() - 26).withHeight (18).reduced (4, 0).toNearestInt(), J_::centred, 1, .75f);
    }
    return r.toNearestInt();
}
// ---- note values --------------------------------------------------------------------------------------------------------------------------
inline double beats (const S& n) { const double top = n.upToFirstOccurrenceOf ("/", false, false).getDoubleValue(), low = n.fromFirstOccurrenceOf ("/", false, false).getDoubleValue(); double b = low > 0 ? 4.0 * top / low : 4.0 * n.getDoubleValue(); if (n.containsIgnoreCase ("dot")) b *= 1.5; if (n.containsIgnoreCase ("trip")) b *= 2.0 / 3.0; return b; }
inline juce::Rectangle<int> noteTable (G& g, const juce::StringArray& names, P at)
{
    juce::StringArray plain; for (const auto& n : names) if (! n.containsIgnoreCase ("dot") && ! n.containsIgnoreCase ("trip")) plain.add (n); std::sort (plain.begin(), plain.end(), [] (const S& a, const S& b) { return beats (a) > beats (b); }); constexpr float row = 33; const R r (at.x, at.y, 404, 96 + row * (float) plain.size() + 48); sheet (g, r);
    say (g, "Time", r.getX() + 30, r.getY() + 34, 21, W (.95f), J_::centredLeft, true); static const char* const heads[] { "Straight", "Dotted", "Triplet" }; for (int c = 0; c < 3; ++c) say (g, heads[c], r.getX() + 80 + 122 * (float) c, r.getY() + 74, 12, ink (.42f), J_::centred);
    for (int i = 0; i < plain.size(); ++i) for (int c = 0; c < 3; ++c) { S n; for (const auto& q : names) if (q.startsWith (plain[i]) && (c == 0 ? q == plain[i] : q.containsIgnoreCase (c == 1 ? "dot" : "trip")) && q.upToFirstOccurrenceOf (" ", false, false) == plain[i]) n = q; const bool on = c == 1 && plain[i] == "1/8"; if (n.isNotEmpty()) say (g, plain[i], r.getX() + 80 + 122 * (float) c, r.getY() + 104 + row * (float) i, 16, on ? lit() : ink (.82f), J_::centred); else say (g, "-", r.getX() + 80 + 122 * (float) c, r.getY() + 104 + row * (float) i, 14, ink (.15f), J_::centred); }
    say (g, "By hand", r.getX() + 30, r.getBottom() - 28, 15, ink (.6f)); say (g, "375 ms at 120 BPM", r.getRight() - 28, r.getBottom() - 28, 13, ink (.42f), J_::centredRight); return r.toNearestInt();
}
inline juce::Rectangle<int> noteBars (G& g, juce::StringArray names, P at)
{
    std::sort (names.begin(), names.end(), [] (const S& a, const S& b) { return beats (a) > beats (b); }); constexpr float row = 24; const R r (at.x, at.y, 404, 64 + row * (float) names.size() + 52); sheet (g, r); say (g, "Time", r.getX() + 30, r.getY() + 34, 21, W (.95f), J_::centredLeft, true); const double most = std::log2 (beats (names[0]) / beats (names[names.size() - 1]));
    for (int i = 0; i < names.size(); ++i) { const float y = r.getY() + 74 + row * (float) i; const bool on = names[i].startsWith ("1/8 dot"); const C c = on ? lit() : ink (.8f); say (g, names[i], r.getX() + 30, y, 14.5f, c); const float len = 16 + 218 * (float) (std::log2 (beats (names[i]) / beats (names[names.size() - 1])) / most); g.setColour (on ? lit() : ink (.32f)); g.fillRoundedRectangle (r.getX() + 142, y - 2, len, 4, 2); }
    say (g, "By hand", r.getX() + 30, r.getBottom() - 26, 15, ink (.6f)); return r.toNearestInt();
}
// ---- Triad Time's patterns ----------------------------------------------------------------------------------------------------------------
inline void shape (G& g, R r, const triad::mod::Shape& s, C c) { Path p; for (size_t i = 0; i < s.size(); ++i) { const auto at = [&] (float x, float y) { return P (r.getX() + r.getWidth() * x, r.getBottom() - r.getHeight() * y); }; if (i == 0) { p.startNewSubPath (at (s[0].x, s[0].y)); continue; } for (int k = 1; k <= 10; ++k) { const float x = s[i - 1].x + (s[i].x - s[i - 1].x) * (float) k / 10.0f; p.lineTo (at (x, k == 10 ? s[i].y : triad::mod::evaluate (s, juce::jmin (x, .9999f)))); } } g.setColour (c); g.strokePath (p, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
inline void heart (G& g, P c, C col) { Path p; p.startNewSubPath (c.x, c.y + 5); p.cubicTo (c.x - 9, c.y - 1, c.x - 5, c.y - 7, c.x, c.y - 2.5f); p.cubicTo (c.x + 5, c.y - 7, c.x + 9, c.y - 1, c.x, c.y + 5); g.setColour (col); g.fillPath (p); }
inline juce::Rectangle<int> patternTiles (G& g, const std::vector<triad::mod::Shape>& s, C line, P at)
{
    const float w = 150, h = 92; const R r (at.x, at.y, 40 + w * 4, 60 + h * 3 + 12); sheet (g, r); say (g, "Patterns", r.getX() + 30, r.getY() + 34, 21, W (.95f), J_::centredLeft, true); say (g, "Your DAW can switch them", r.getRight() - 28, r.getY() + 34, 13, ink (.42f), J_::centredRight);
    for (int i = 0; i < 12; ++i) { const R c (r.getX() + 20 + w * (float) (i % 4), r.getY() + 62 + h * (float) (i / 4), w, h); const bool on = i == 1; if (on) { g.setColour (line.withAlpha (.07f)); g.fillRoundedRectangle (c.reduced (4), 9); } shape (g, { c.getX() + 14, c.getY() + 14, w - 28, 40 }, s[(size_t) i], on ? line : ink (.62f)); say (g, S (i + 1), c.getX() + 14, c.getBottom() - 19, 14, on ? line : ink (.7f)); if (i == 1 || i == 6) heart (g, { c.getRight() - 20, c.getBottom() - 19 }, on ? line : ink (.5f)); }
    return r.toNearestInt();
}
inline juce::Rectangle<int> patternList (G& g, const std::vector<triad::mod::Shape>& s, C line, P at)
{
    const float row = 38; const R r (at.x, at.y, 420, 60 + row * 6 + 14); sheet (g, r); say (g, "Patterns", r.getX() + 30, r.getY() + 34, 21, W (.95f), J_::centredLeft, true);
    for (int i = 0; i < 12; ++i) { const float x = r.getX() + 30 + 186 * (float) (i / 6), y = r.getY() + 80 + row * (float) (i % 6); const bool on = i == 1; say (g, S (i + 1), x + 16, y, 15, on ? line : ink (.8f), J_::centredRight); shape (g, { x + 34, y - 11, 104, 22 }, s[(size_t) i], on ? line : ink (.6f)); if (i == 1 || i == 6) heart (g, { x + 156, y }, on ? line : ink (.5f)); }
    return r.toNearestInt();
}
inline void make (const juce::File& dir, const juce::Image& page, TriadProcessor& p, int band, C bandColour)
{
    // Each on the window it opens over, cut to what matters.
    const auto on = [&] (const S& name, std::function<juce::Rectangle<int> (G&)> draw)
    {
        const float scale = 2.0f; juce::Image im (juce::Image::RGB, 2200, 1800, true); juce::Rectangle<int> r; { G g (im); g.addTransform (juce::AffineTransform::scale (scale)); g.fillAll (juce::Colours::black); g.drawImage (page, R (1000.0f, 700.0f)); g.setColour (juce::Colours::black.withAlpha (.62f)); g.fillAll(); r = draw (g).expanded (24); }
        const auto cut = im.getClippedImage ((r * 2).getIntersection (im.getBounds())); juce::Image out (juce::Image::RGB, cut.getWidth(), cut.getHeight() + 84, true); { G g (out); g.fillAll (juce::Colours::black); g.drawImageAt (cut, 0, 84); g.addTransform (juce::AffineTransform::scale (scale)); say (g, name.replace ("a  ", "  ").replace ("b  ", "  "), 26, 22, 21, W (.95f)); } png (out, dir.getChildFile (name.upToFirstOccurrenceOf (" ", false, false) + ".png"));
    };
    const auto all = parts (p, band); const P at (60, 90); on ("545  Columns", [&] (G& g) { return routeColumns (g, all, bandColour, at); }); on ("546  Knobs", [&] (G& g) { return routeKnobs (g, all, bandColour, at); }); on ("547  Like the preset menu", [&] (G& g) { return routePanes (g, all, bandColour, at); });
    const auto filter = types ("Filter"), dist = types ("Distortion"); std::cout << filter.size() << " filters, " << dist.size() << " distortions" << std::endl;
    on ("548a  Types as words", [&] (G& g) { return typeSheet (g, "Filter", filter, "Low 24", at, false); }); on ("548b  Types as words", [&] (G& g) { return typeSheet (g, "Distortion", dist, "Tube", at, false); }); on ("549a  Types as pictures", [&] (G& g) { return typeSheet (g, "Filter", filter, "Low 24", at, true); }); on ("549b  Types as pictures", [&] (G& g) { return typeSheet (g, "Distortion", dist, "Tube", at, true); });
    const auto notes = triad::live::Face::noteNames(); std::cout << notes.joinIntoString (", ") << std::endl; on ("550  Notes as a table", [&] (G& g) { return noteTable (g, notes, at); }); on ("551  Notes by length", [&] (G& g) { return noteBars (g, notes, at); });
    std::vector<triad::mod::Shape> s; const auto folder = triad::timePresets::presetsIn (3); for (int i = 0; i < 12; ++i) s.push_back (triad::timePresets::shape (folder[(size_t) (i * 9)])); const C line = triad::ui::currentLook().time; on ("552  Patterns as pictures", [&] (G& g) { return patternTiles (g, s, line, at); }); on ("553  Patterns in two columns", [&] (G& g) { return patternList (g, s, line, at); });
}
}
