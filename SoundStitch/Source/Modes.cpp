#include "Modes.h"
#include "Effects.h"
#include "Filters.h"
#include "FxLive.h"
#include "FxArt.h"
#include "Tones.h"
#include "MultiLanesArt.h"
#include <map>
namespace ss::ui
{
namespace
{
using G = juce::Graphics; using R = juce::Rectangle<float>; using P = juce::Point<float>; using C = juce::Colour; using S = juce::String; using St = juce::PathStrokeType; using d = double;
constexpr float pi = juce::MathConstants<float>::pi, pi2 = 2.0f * pi;
float ease (d t, d a, d b) { const d q = juce::jlimit (0.0, 1.0, (t - a) / (b - a)); return (float) (q * q * (3 - 2 * q)); }
float out (d t, d a, d b) { const d q = juce::jlimit (0.0, 1.0, (t - a) / (b - a)); return (float) (1 - std::pow (1 - q, 3)); }
float sn (d x) { return (float) std::sin (x); }
float wide (const juce::Font& f, const S& s) { return juce::GlyphArrangement::getStringWidth (f, s); }
void put (G& g, const S& s, P c, const juce::Font& f, C col) { if (col.getAlpha() < 2) return; g.setFont (f); g.setColour (col); g.drawText (s, R (wide (f, s) + 10.0f, f.getHeight() * 2.0f).withCentre (c), juce::Justification::centred, false); }
d seconds() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
C lowC() { return C (0xff7a86f2); } C highC() { return C (0xfff07fb0); }

// ---- the EQ: Stereo, Mid and Side as slices of a fan (1544) ----
float spectrum (float a, d t) { return .42f + .30f * std::abs (sn (a * 5.3 + t * 1.9)) + .24f * std::abs (sn (a * 11 - t * 2.6)) * (.45f + .55f * (float) std::exp (-std::fmod (t, .6) / .2)); }
void eqSlices (G& g, R b, int mode, C lit, d t)
{
    const P o (b.getCentreX(), b.getBottom() - b.getHeight() * .08f); const float h = b.getHeight() * .86f; constexpr int n = 9; const C W = paper();
    for (int i = 0; i < n; ++i)
    {
        const float a = -1.0f + 2.0f * (float) i / (float) (n - 1), in = 1 - ease (std::abs (a * .94f), .20, .42), on = mode == 0 ? 1.0f : mode == 1 ? in : 1 - in, an = a * pi * .40f, w = pi * .040f, r = h * (on > .5f ? .46f + .54f * spectrum (a, t) : .42f);
        juce::Path p; p.addPieSegment (R (2 * r, 2 * r).withCentre (o), an - w, an + w, .20f * h / r);
        g.setGradientFill (juce::ColourGradient (W.withAlpha (.05f).interpolatedWith (lit.withAlpha (.25f), on), o, W.withAlpha (.14f).interpolatedWith (lit, on), o.translated (r * std::sin (an), -r * std::cos (an)), false)); g.fillPath (p);
    }
}
// ---- the Splitter: calm dark hills, a light runs along their edge (1572) ----
void splitHills (G& g, R b, int bands, C lit, d t)
{
    const float at = -.2f + 1.4f * (float) std::fmod (t / 2.4, 1.0), soft = bands == 2 ? .12f : .10f, foot = b.getBottom();
    for (int k = 0; k < bands; ++k)
    {
        const C c = k == 0 ? lowC() : k == bands - 1 ? highC() : lit; const float from = (float) k / (float) bands, to = (float) (k + 1) / (float) bands; juce::Path p;
        for (int i = 0; i <= 160; ++i) { const float u = -.02f + 1.04f * (float) i / 160, up = k == 0 ? 1.0f : ease (u, from - soft, from + soft), dn = k == bands - 1 ? 1.0f : 1 - ease (u, to - soft, to + soft); const P z (b.getX() + b.getWidth() * u, foot - b.getHeight() * .72f * up * dn); i ? p.lineTo (z) : p.startNewSubPath (z); }
        const float near = std::exp (-std::pow ((at - .5f * (from + to)) / .24f, 2.0f)); { auto f = p; f.lineTo (b.getRight() + 6, foot + 2); f.lineTo (b.getX() - 6, foot + 2); f.closeSubPath(); g.setGradientFill (juce::ColourGradient (c.withAlpha (.16f + .26f * near), 0, b.getY() + b.getHeight() * .18f, c.withAlpha (.03f), 0, foot, false)); g.fillPath (f); }
        const float w = juce::jlimit (1.2f, 2.0f, b.getHeight() * .018f); g.setColour (c.withAlpha (.72f)); g.strokePath (p, St (w, St::curved));
        juce::ColourGradient z (juce::Colours::transparentWhite, b.getX(), 0, juce::Colours::transparentWhite, b.getRight(), 0, false); for (int i = 0; i <= 28; ++i) { const float u = (float) i / 28; z.addColour (u, c.interpolatedWith (juce::Colours::white, .75f).withAlpha (std::exp (-std::pow ((u - at) / .09f, 2.0f)))); }
        G::ScopedSaveState keep (g); g.reduceClipRegion (b.withTrimmedBottom (4).toNearestInt()); g.setGradientFill (z); g.strokePath (p, St (w * 1.4f, St::curved));
    }
}
d loudAt (d t) { const d q = std::fmod (t, .6); return juce::jlimit (0.0, 1.0, (.80 * std::exp (-q / .11) + .2 * std::exp (-q / .45)) * (1 - std::exp (-q / .004))); }
}
// ---- the corner box ----
void drawCorners (G& g, R r, C c, float len, float w)
{
    if (c.getAlpha() < 2 || r.isEmpty()) return; const float k = w * 1.2f; juce::Path p; for (const int x : { 0, 1 }) for (const int y : { 0, 1 }) { const float X = x ? r.getRight() : r.getX(), Y = y ? r.getBottom() : r.getY(), dx = x ? -1.0f : 1.0f, dy = y ? -1.0f : 1.0f; p.startNewSubPath (X + len * dx, Y); p.lineTo (X + k * dx, Y); p.quadraticTo (X, Y, X, Y + k * dy); p.lineTo (X, Y + len * dy); }
    g.setColour (c); g.strokePath (p, St (w, St::curved, St::rounded));
}
R cornersFor (float w, float h, P c) { return R (w + h * .60f + 6.0f, h * 1.44f).withCentre (c); }

// ---- the signs of the three sounds ----
void drawSoundSign (G& g, P c, float k, int which, C ink, d t)
{
    std::vector<juce::Path> parts; auto part = [&] (float a, float b, auto high) { juce::Path p; const int n = juce::jmax (30, (int) (150 * (b - a))); for (int i = 0; i <= n; ++i) { const float v = (float) i / (float) n; const P z (c.x + k * (-23 + 46 * (a + (b - a) * v)), c.y - k * 12 * high (v)); i ? p.lineTo (z) : p.startNewSubPath (z); } parts.push_back (p); };
    auto kick = [] (float turns, float fall) { return [=] (float v) { return std::exp (-fall * v) * std::sin (pi2 * turns * std::pow (v, .74f)); }; }; auto grow = [] (float turns) { return [=] (float v) { return (.16f + .72f * ease (v, -.05, .42)) * (1 - .50f * ease (v, .55, 1.0)) * std::sin (pi2 * turns * v); }; };
    if (which == 0) part (0, 1, kick (4.6f, 3.6f)); else if (which == 1) { part (0, .36f, [] (float v) { return -.52f * ease (v, -.02, .30) * std::exp (-2.6f * (1 - v)) * std::sin (pi2 * 2.5f * std::pow (1 - v, .95f)); }); part (.36f, 1, grow (3.5f)); } else { part (0, .32f, kick (2.6f, 2.0f)); part (.36f, 1, grow (4.0f)); }
    const float at = (float) std::fmod (t / 1.9, 1.0) * 1.6f - .3f; juce::ColourGradient z (ink.withMultipliedAlpha (.62f), c.x - 23 * k, 0, ink.withMultipliedAlpha (.62f), c.x + 23 * k, 0, false); for (int i = 1; i < 24; ++i) { const float u = (float) i / 24, l = std::exp (-std::pow ((u - at) / .17f, 2.0f)); z.addColour (u, ink.interpolatedWith (juce::Colours::white, .55f * l).withMultipliedAlpha (.62f + .38f * l)); }
    g.setGradientFill (z); for (auto& p : parts) g.strokePath (p, St (1.9f * k, St::curved, St::rounded)); if (which == 2) { g.setColour (paper().withAlpha (.9f)); g.fillRect (R (1.5f * k, 25 * k).withCentre ({ c.x + k * (-23 + 46 * .34f), c.y })); }
}
void SoundSign::paint (G& g) { drawSoundSign (g, getLocalBounds().toFloat().getCentre(), 1.0f, which, colour, seconds()); }

// ---- one mode as a small picture ----
bool hasModePictures (const S& type)
{
    if (type == "EQ" || type == "Multiband" || type.startsWith ("Splitter")) return true; if (type == "Utility" || type == "Waveshaper") return false; const auto e = createEffect (type); return e != nullptr && e->modes.size() > 1 && fxart::isLive (*e);
}
void drawModePicture (G& g, R b, const S& type, int mode, C c, d t)
{
    G::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (b, 7.0f); g.reduceClipRegion (clip); g.setColour (display()); g.fillRect (b);
    if (type == "EQ") { eqSlices (g, b, mode, menuLit (c), t); return; } if (type.startsWith ("Splitter")) { splitHills (g, b, mode + 2, menuLit (c), t); return; }
    if (type == "Multiband")   // its three lanes, all of them in this mode
    {
        const float gap = 4.0f, h = (b.getHeight() - 2.0f * gap) / 3.0f; for (int k = 0; k < 3; ++k)
        {
            const d every = k == 0 ? .3 : .6, fall = k == 0 ? .05 : k == 1 ? .14 : .24, most = k == 0 ? .42 : k == 1 ? .62 : .80; fxart::Live l; l.T = 5.0 + t; l.light = 1.1; l.hits = 6 + (int) (t / every); for (int i = 131; i >= 0; --i) { const d since = std::fmod (t + 6.0 - i / 60.0 + .07 * k, every); l.past.push_back ((float) multilanes::heightOf (juce::Decibels::gainToDecibels (most * std::exp (-since / fall) * (1.0 - std::exp (-since / .004)) + .006, -100.0))); }
            for (int i = 0; i < 4; ++i) l.age[i] = std::fmod (t + .07 * k, every) + i * every; l.level = l.past.back(); multilanes::Look q; q.mode = mode; multilanes::drawLane (g, { b.getX(), b.getY() + (float) k * (h + gap), b.getWidth(), h }, c.brighter (.12f), l, q);
        }
        return;
    }
    auto e = createEffect (type); if (e == nullptr || ! juce::isPositiveAndBelow (mode, e->modes.size())) return; e->typeChosen (mode); fxart::Live l; l.v = fxart::liveValues (*e); l.mode = mode; l.T = 5.0 + t; const d q = std::fmod (t, .6); for (int i = 0; i < 4; ++i) l.age[i] = q + i * .6; l.hits = 6 + (int) (t / .6); l.level = loudAt (t); l.way = fxart::distortionWay (mode);
    if (type == "Compressor" || type == "Clipper" || type == "Filter") for (int i = 129; i >= 0; --i) l.past.push_back ((float) loudAt (t + 6.0 - i / 60.0));
    if (type == "Filter")
    {
        static std::map<int, std::vector<float>> kept; auto& k = kept[mode]; if (k.empty()) k = filters::isDiffuser (mode) ? filters::diffuserHill (e->p (0), e->p (1), e->p (FilterEffect::shape), e->p (FilterEffect::wet), 301) : filters::response (mode, e->p (0), e->p (1), e->p (FilterEffect::shape), e->p (FilterEffect::wet), 301);   // (measured once)
        if (k.empty()) return; if (! filters::isDiffuser (mode))   // small: its line, clear and white, and under it the sound it lets through (his note of 29 Dec; Triad draws them the same way)
        {
            const int n = (int) k.size(); float most = .05f; for (float v : k) most = juce::jmax (most, v); const float foot = b.getBottom(), high = b.getHeight() * .80f; auto y = [&] (float v) { return foot - high * std::pow (juce::jlimit (0.0f, 1.0f, v / most), .62f) - 2.0f; }; const C ink = menuLit (c);
            juce::Path line, lit; lit.startNewSubPath (b.getX(), foot + 2.0f); for (int i = 0; i < n; ++i) { const float u = (float) i / (float) (n - 1), x = b.getX() + b.getWidth() * u, v = y (k[(size_t) i]); i ? line.lineTo (x, v) : line.startNewSubPath (x, v); const float loud = (float) ((1.0 - .35 * u) * std::exp (-q / (.52 - .36 * u))) * (.80f + .20f * sn (u * 23.0 + t * 5.0)); lit.lineTo (x, foot + 2.0f - (foot - v) * (.25f + .70f * loud)); }
            lit.lineTo (b.getRight(), foot + 2.0f); lit.closeSubPath(); g.setGradientFill (juce::ColourGradient (ink.withAlpha (.85f), 0, b.getY() + b.getHeight() * .2f, ink.withAlpha (.25f), 0, foot, false)); g.fillPath (lit); g.setColour (paper().withAlpha (.95f)); g.strokePath (line, St (1.7f, St::curved, St::rounded)); return;
        } for (int i = 0; i < Tones::count; ++i) { const d u = std::log10 (Tones::hertz (i) / 20.0) / 3.0, w = i / 7.0; l.tones.push_back (.62 * (1 - .35 * w) * juce::jlimit (0.0, 1.0, (d) k[(size_t) (u * (d) (k.size() - 1))]) * std::exp (-q / (.52 - .36 * w))); } l.rush = t * 1.4;
    }
    fxart::drawLive (g, b, type, c, l);
}

void CrossButton::paintButton (G& g, bool over, bool) { const P c = getLocalBounds().toFloat().getCentre(); g.setColour (paper().withAlpha (over ? 1.0f : .7f)); for (float k : { -1.0f, 1.0f }) g.drawLine (c.x - 5, c.y - 5 * k, c.x + 5, c.y + 5 * k, 1.9f); }
// ---- the line ----
ModeLine::ModeLine() { setPaintingIsUnclipped (false); }
int ModeLine::turned (d v) const { const int n = juce::jmax (1, names.size()); return ((juce::roundToInt (v) % n) + n) % n; }
d ModeLine::nearest (d v) const { const d n = juce::jmax (1, names.size()); return names.size() == 2 ? v : v - n * std::round (v / n); }
float ModeLine::big (int i) const { return wide (light (large), nameOf (i)) > (float) getWidth() - (slim ? 110.0f : 200.0f) ? lower : large; }
float ModeLine::step() const { const int n = names.size(), c = chosen(); if (n == 0) return 1; const float mine = wide (light (big (c)), nameOf (c)); float s = (float) getWidth() * (slim ? .30f : .31f); for (int k : { -1, 1 }) s = juce::jmax (s, mine * .5f + (slim ? 14.0f : 26.0f) + .5f * wide (light (little), names[(c + k + n) % n])); return s; }
void ModeLine::set (const juce::StringArray& n, int c) { c = juce::jlimit (0, juce::jmax (0, n.size() - 1), c); if (n != names) { names = n; at = target = c; stopTimer(); } else if (turned (target) != c) { target += n.size() == 2 ? c - turned (target) : nearest (c - target); wake(); } repaint(); }
void ModeLine::turn (int way) { const int n = names.size(); if (n < 2) return; if (n == 2 && ! juce::isPositiveAndBelow (chosen() + way, 2)) return; target += way; wake(); if (onChoose) onChoose (turned (target)); }
void ModeLine::wake() { last = seconds(); startTimerHz (60); }
void ModeLine::timerCallback() { const d now = seconds(), dt = juce::jlimit (0.0, .05, now - last); last = now; at += (target - at) * (1.0 - std::exp (-dt * 13.0)); if (std::abs (target - at) < .002) { at = target = turned (target); stopTimer(); } repaint(); }
void ModeLine::paint (G& g)
{
    const int n = names.size(); if (n == 0) return; const float half = (float) getWidth() * .5f, y = (float) getHeight() * .5f, edge = half - (slim ? 18.0f : 26.0f); const C W = paper(), lit = menuLit (colour);
    for (int i = 0; i < n; ++i)
    {
        const d v = nearest (i - at); if (std::abs (v) > 1.95) continue; const float near = std::exp (-(float) (v * v) * 2.4f), size = little + (big (i) - little) * near; const auto f = light (size); const auto& name = nameOf (i); const float w = wide (f, name), x = half + (float) v * step(), in = juce::jlimit (0.0f, 1.0f, (edge - std::abs (x - half) + w * .5f) / juce::jmax (1.0f, w)), o = over == i && near < .5f ? .40f : 0.0f; if (in < .02f) continue;
        G::ScopedSaveState keep (g); g.reduceClipRegion (R (half - edge, 0, 2 * edge, 2 * y).toNearestInt()); put (g, name, { x, y }, f, W.withAlpha (.5f + o).interpolatedWith (lit, juce::jlimit (0.0f, 1.0f, near * 1.25f - .2f)).withMultipliedAlpha (in > .98f ? 1.0f : in * in * in));
    }
    if (n > 1) for (int k : { -1, 1 }) { const bool end = n == 2 && ! juce::isPositiveAndBelow (chosen() + k, 2); const float f = (float) k, aw = slim ? 2.6f : 3.4f, ah = slim ? 5.4f : 7.0f, x = half + (half - (slim ? 6.0f : 8.0f)) * f; juce::Path p; p.startNewSubPath (x - aw * f, y - ah); p.lineTo (x + aw * f, y); p.lineTo (x - aw * f, y + ah); g.setColour (W.withAlpha (end ? .18f : over == -2 - (k > 0) ? 1.0f : .7f)); g.strokePath (p, St (slim ? over == -2 - (k > 0) ? 2.2f : 1.7f : 2.0f, St::curved, St::rounded)); }
}
int ModeLine::under (P p) const   // which name is there; -2 and -3: the arrows; -1: nothing
{
    const int n = names.size(); const float half = (float) getWidth() * .5f; if (n < 2) return n == 1 && std::abs (p.x - half) < 60.0f ? 0 : -1; const float a = slim ? 18.0f : 24.0f; if (p.x < a) return -2; if (p.x > 2.0f * half - a) return -3; const int r = juce::roundToInt ((p.x - half) / step()); if (n == 2 && ! juce::isPositiveAndBelow (chosen() + r, 2)) return -1; const int i = turned (target + r); return std::abs (p.x - half - (float) r * step()) < .5f * wide (light (r == 0 ? big (i) : little), r == 0 ? nameOf (i) : names[i]) + (slim ? 6.0f : 12.0f) ? i : -1;
}
void ModeLine::mouseMove (const juce::MouseEvent& e) { const int o = under (e.position); if (o != over) { over = o; repaint(); } setMouseCursor (o == -1 || (o == chosen() && onAll == nullptr) ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor); }
void ModeLine::mouseExit (const juce::MouseEvent&) { over = -1; repaint(); }
void ModeLine::mouseUp (const juce::MouseEvent& e) { if (! wasClick (e)) return; const int o = under (e.position); if (o == -1) return; if (o < -1) turn (o == -2 ? -1 : 1); else if (o == chosen()) { if (onAll) onAll(); } else { target += names.size() == 2 ? o - turned (target) : nearest (o - target); wake(); if (onChoose) onChoose (o); } }
void ModeLine::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { const float v = std::abs (w.deltaY) > std::abs (w.deltaX) ? -w.deltaY : w.deltaX; if (w.isInertial) return; rolled += v; if (std::abs (rolled) > .09f) { turn (rolled > 0 ? 1 : -1); rolled = 0; } }
P ModeLine::spotForTests (int what) const { const float half = (float) getWidth() * .5f, y = (float) getHeight() * .5f; return what == -1 ? P (8, y) : what == 1 ? P (2 * half - 8, y) : what == 0 ? P (half, y) : P (half + (what > 0 ? step() : -step()), y); }

// ---- all of them ----
ModeSheet::ModeSheet() { setVisible (false); setWantsKeyboardFocus (true); setTitle ("Modes"); }
int ModeSheet::numItems() const { return groups.empty() ? 0 : (int) groups[(size_t) group].items.size(); }
ModeSheet::Grid ModeSheet::grid() const
{
    int n = 0; for (auto& q : groups) n = juce::jmax (n, (int) q.items.size()); Grid k = n <= 3 ? Grid { juce::jmax (1, n), 214, 148, 186, 104, 15.5f } : n <= 5 ? Grid { n, 196, 138, 170, 95, 15.0f } : n <= 6 ? Grid { 3, 196, 138, 170, 95, 15.0f } : n <= 16 ? Grid { 4, 178, 122, 148, 83, 14.5f } : Grid { 6, 152, 103, 126, 68, 13.0f };
    const float rows = (float) ((n + k.cols - 1) / k.cols), need = rows * k.ch + (groups.size() > 1 ? 76.0f : 34.0f), room = line.getY() - 16.0f; if (need > room && room > 100.0f) { const float s = juce::jmax (.6f, (room - (need - rows * k.ch)) / (rows * k.ch)); k.cw *= s; k.ch *= s; k.pw *= s; k.ph *= s; k.fs = juce::jmax (11.5f, k.fs * s); } return k;
}
R ModeSheet::box() const
{
    const auto k = grid(); int n = 0; for (auto& q : groups) n = juce::jmax (n, (int) q.items.size()); const bool many = groups.size() > 1; const float rows = (float) ((n + k.cols - 1) / k.cols); R b (k.cw * (float) k.cols + 40.0f, rows * k.ch + (many ? 76.0f : 34.0f));
    if (many) { const auto f = light (18.0f); float all = 40; for (auto& q : groups) all += wide (f, q.name) + 32.0f; b.setWidth (juce::jmax (b.getWidth(), all)); } b = b.withCentre ({ line.getCentreX(), 0 }).withBottomY (line.getY() - 8.0f); if (b.getRight() > (float) getWidth() - 16) b.setX ((float) getWidth() - 16 - b.getWidth()); if (b.getX() < 16) b.setX (16); if (b.getY() < 6) b.setY (6); return b;
}
R ModeSheet::cell (int i) const { const auto b = box(); const auto k = grid(); const float left = b.getX() + .5f * (b.getWidth() - k.cw * (float) k.cols); return { left + k.cw * (float) (i % k.cols), b.getY() + (groups.size() > 1 ? 62.0f : 20.0f) + k.ch * (float) (i / k.cols), k.cw, k.ch }; }
R ModeSheet::groupAt (int i) const { const auto b = box(); const auto f = light (18.0f); float all = -32; for (auto& q : groups) all += wide (f, q.name) + 32.0f; float x = b.getCentreX() - all * .5f; for (int k = 0; k < i; ++k) x += wide (f, groups[(size_t) k].name) + 32.0f; return { x, b.getY() + 18.0f, wide (f, groups[(size_t) i].name), 30.0f }; }
void ModeSheet::show (int g) { group = juce::jlimit (0, juce::jmax (0, (int) groups.size() - 1), g); over = -1; next = 0; t = juce::jmin (t, .10); pictures.assign ((size_t) numItems(), {}); glow.assign ((size_t) numItems(), 0.0f); drawSome (12.0); repaint(); }
void ModeSheet::open (const S& ty, std::vector<Group> g, int c, C col, R l)
{
    type = ty; groups = std::move (g); chosen = c; colour = col; line = l; closing = false; t = gone = clock = longest = 0; overGroup = -1; int first = 0; for (int i = 0; i < (int) groups.size(); ++i) for (auto& q : groups[(size_t) i].items) if (q.mode == c) first = i;
    setVisible (true); toFront (false); show (first); last = seconds(); startTimerHz (60); if (isShowing()) grabKeyboardFocus();
}
void ModeSheet::close() { if (! isVisible() || closing) return; closing = true; last = seconds(); startTimerHz (60); }
void ModeSheet::drawSome (d budget)   // as many small pictures as there is time for in one frame; the rest have their turn in the next one
{
    const int n = numItems(); if (n == 0) return; const auto k = grid(); const d from = juce::Time::getMillisecondCounterHiRes(); const int w = juce::jmax (8, juce::roundToInt (k.pw * sharp)), h = juce::jmax (8, juce::roundToInt (k.ph * sharp));
    for (int i = 0; i < n; ++i) { auto& im = pictures[(size_t) next]; if (im.getWidth() != w || im.getHeight() != h) im = juce::Image (juce::Image::ARGB, w, h, true); else im.clear (im.getBounds()); { G g (im); g.addTransform (juce::AffineTransform::scale ((float) w / k.pw, (float) h / k.ph)); drawModePicture (g, R (0, 0, k.pw, k.ph), type, groups[(size_t) group].items[(size_t) next].mode, colour, clock); } next = (next + 1) % n; if (juce::Time::getMillisecondCounterHiRes() - from > budget) break; }
    longest = juce::jmax (longest, juce::Time::getMillisecondCounterHiRes() - from);
}
void ModeSheet::timerCallback()
{
    const d now = seconds(), dt = juce::jlimit (0.0, .05, now - last); last = now; t += dt; clock += dt; if (closing) { gone += dt / .16; if (gone >= 1) { stopTimer(); setVisible (false); closing = false; pictures.clear(); if (onGone) onGone(); return; } } else if (! isShowing()) { stopTimer(); setVisible (false); return; }
    for (int i = 0; i < (int) glow.size(); ++i) { auto& v = glow[(size_t) i]; v += ((i == over ? 1.0f : 0.0f) - v) * (float) (1 - std::exp (-dt * 16)); } if (! closing) drawSome (7.0); repaint (box().expanded (12).getSmallestIntegerContainer()); if (t < .3 || closing) repaint();
}
void ModeSheet::settleForTests() { t = 1; next = 0; clock = 1.3; drawSome (1.0e6); for (int i = 0; i < (int) glow.size(); ++i) glow[(size_t) i] = i == over ? 1.0f : 0.0f; repaint(); }
void ModeSheet::paint (G& g)
{
    sharp = juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); const float op = out (t, 0, .20) * (1 - ease (gone, 0, 1)); if (op < .01f) return; const auto b = box(); const auto k = grid(); const C W = paper(), lit = menuLit (colour);
    g.setColour (juce::Colours::black.withAlpha (.60f * op)); g.fillRect (getLocalBounds().toFloat().withBottom (line.getY() - 4.0f)); g.setColour (juce::Colours::black.withAlpha (op)); g.fillRoundedRectangle (b, 18.0f);
    if (groups.size() > 1) for (int i = 0; i < (int) groups.size(); ++i) put (g, groups[(size_t) i].name, groupAt (i).getCentre(), light (18.0f), (i == group ? lit : W.withAlpha (i == overGroup ? .9f : .52f)).withMultipliedAlpha (op));
    for (int i = 0; i < numItems(); ++i)
    {
        const float a = op * juce::jlimit (0.0f, 1.0f, (float) ((t - .03 - .010 * juce::jmin (i, 16)) / .20)); if (a <= .01f) continue; const auto c = cell (i); const auto& it = groups[(size_t) group].items[(size_t) i]; const bool on = it.mode == chosen; const float o = glow[(size_t) i]; const R pc = R (k.pw, k.ph).withCentre ({ c.getCentreX(), c.getY() + 6 + k.ph * .5f });
        if (const auto& im = pictures[(size_t) i]; im.isValid()) { G::ScopedSaveState keep (g); g.setOpacity (a * (on ? 1.0f : .74f + .26f * o)); g.setImageResamplingQuality (G::highResamplingQuality); g.drawImage (im, pc.withSizeKeepingCentre (pc.getWidth() * (1 + .05f * o), pc.getHeight() * (1 + .05f * o))); }
        put (g, it.name, { c.getCentreX(), c.getY() + 6 + k.ph + k.fs * 1.05f + 2 * o }, body (k.fs, true), (on ? lit : W.withAlpha (.68f + .32f * o)).withMultipliedAlpha (a));
    }
}
int ModeSheet::itemAt (P p) const { for (int i = 0; i < numItems(); ++i) if (cell (i).contains (p)) return i; return -1; }
int ModeSheet::groupUnder (P p) const { if (groups.size() > 1) for (int i = 0; i < (int) groups.size(); ++i) if (groupAt (i).expanded (14, 8).contains (p)) return i; return -1; }
void ModeSheet::mouseMove (const juce::MouseEvent& e) { over = itemAt (e.position); overGroup = groupUnder (e.position); setMouseCursor (over >= 0 || overGroup >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void ModeSheet::mouseExit (const juce::MouseEvent&) { over = overGroup = -1; }
void ModeSheet::mouseUp (const juce::MouseEvent& e) { if (closing || ! wasClick (e)) return; if (const int q = groupUnder (e.position); q >= 0) { if (q != group) show (q); return; } if (const int i = itemAt (e.position); i >= 0) { chosen = groups[(size_t) group].items[(size_t) i].mode; const auto pick = onPick; const int m = chosen; close(); if (pick) pick (m); return; } if (! box().contains (e.position)) close(); }
bool ModeSheet::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey) { close(); return true; } return false; }

// ---- the menu of an effect (1604, 1606) ----
void drawRings (G& g, P c, bool mono, float apart, C ink)
{
    if (mono) { g.setColour (ink); g.drawEllipse (R (20, 20).withCentre (c), 1.8f); return; } for (int k : { -1, 1 }) { g.setColour (ink.withMultipliedAlpha (k < 0 ? 1.0f : .62f)); g.drawEllipse (R (20, 20).withCentre (c.translated ((float) k * apart, 0)), 1.8f); }
}
void drawRowSign (G& g, int w, P c, float k, C ink, C part)   // rows, as the effects stand on the page. 26 x 20
{
    juce::Graphics::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale (k, k, c.x, c.y)); const C dim = ink.withMultipliedAlpha (.42f); auto at = [&] (float x, float y) { return P (c.x + x, c.y + y); };
    auto bar = [&] (P m, float l, C col) { g.setColour (col); g.fillRoundedRectangle (R (l, 3.4f).withCentre (m), 1.7f); }; auto line = [&] (P a, P b, C col) { g.setColour (col); g.drawLine ({ a, b }, 1.7f); };
    auto tip = [&] (P q, P dir, C col, float s) { const P n (-dir.y, dir.x); juce::Path p; p.startNewSubPath (q - dir * s + n * s); p.lineTo (q); p.lineTo (q - dir * s - n * s); g.setColour (col); g.strokePath (p, St (1.7f, St::mitered, St::rounded)); };
    if (w == signReplace) { bar (at (-3, -6), 18, dim); bar (at (-3, 6), 18, part); juce::Path p; p.startNewSubPath (at (9, -6)); p.cubicTo (at (15, -5), at (15, 5), at (10, 6)); g.setColour (ink); g.strokePath (p, St (1.7f, St::curved, St::rounded)); tip (at (9.2f, 6), { -1, .05f }, ink, 3.6f); }
    else if (w == signDuplicate) { bar (at (0, -4.5f), 24, ink); bar (at (0, 4.5f), 24, part); }
    else if (w == signCopy) { juce::Path back; back.addRoundedRectangle (R (15, 13).withCentre (at (-3.5f, -3)), 3); { juce::Graphics::ScopedSaveState in (g); juce::Path hole; hole.setUsingNonZeroWinding (false); hole.addRectangle (R (60, 60).withCentre (c)); hole.addRoundedRectangle (R (17.6f, 15.6f).withCentre (at (3.5f, 3)), 4); g.reduceClipRegion (hole); g.setColour (dim); g.strokePath (back, St (1.6f)); } g.setColour (part); g.drawRoundedRectangle (R (15, 13).withCentre (at (3.5f, 3)), 3, 1.6f); }
    else if (w == signCopyTo) { g.setColour (dim); g.drawRoundedRectangle (R (13, 13).withCentre (at (-6.5f, 0)), 3, 1.6f); line (at (3.5f, 0), at (12.5f, 0), part); tip (at (13, 0), { 1, 0 }, part, 4.0f); }
    else if (w == signPaste) { line (at (0, -10), at (0, 2), part); tip (at (0, 2.5f), { 0, 1 }, part, 4.0f); bar (at (0, 9), 24, ink); }
    else if (w == signUp || w == signDown) { const float s = w == signUp ? 1.0f : -1.0f; bar (at (-5, -7 * s), 16, part); bar (at (-5, 0), 16, dim); bar (at (-5, 7 * s), 16, dim); line (at (10, 8 * s), at (10, -7 * s), ink); tip (at (10, -8 * s), { 0, -s }, ink, 3.8f); }
    else if (w == signRemove) { bar (at (-10.5f, 0), 7, ink); bar (at (10.5f, 0), 7, ink); line (at (-4, -4), at (4, 4), part); line (at (4, -4), at (-4, 4), part); }
    else { juce::Path p; p.addCentredArc (c.x, c.y + .5f, 8.5f, 8.5f, 0, -.9f, 4.6f, true); g.setColour (part); g.strokePath (p, St (1.8f, St::curved, St::rounded)); tip (at (8.5f * std::sin (-.9f) - .3f, .5f - 8.5f * std::cos (.9f) - .2f), { -.62f, .78f }, part, 4.2f); for (float y : { -2.6f, 3.0f }) bar (at (0, y), 7, dim); }
}
std::vector<RowMenu::Item> RowMenu::from (const juce::PopupMenu& m)
{
    std::vector<Item> v; for (juce::PopupMenu::MenuItemIterator it (m); it.next();)
    {
        const auto& q = it.getItem(); if (q.isSeparator || q.isSectionHeader || (q.text.isEmpty() && q.itemID == 0)) continue; Item e; e.id = q.itemID; e.full = q.text; e.on = q.isEnabled;
        if (q.subMenu != nullptr) { const bool all = q.text == "Replace"; e.sign = all ? signReplace : signCopyTo; e.word = q.text; e.on = true; for (juce::PopupMenu::MenuItemIterator k (*q.subMenu); k.next();) if (const auto& z = k.getItem(); z.itemID > 0) { Item f; f.id = z.itemID; f.word = f.full = z.text; f.on = z.isEnabled; if (! all) f.colour = z.itemID == 50 ? soundColours().a : z.itemID == 51 ? soundColours().b : soundColours().c; e.more.push_back (std::move (f)); } if (all) std::sort (e.more.begin(), e.more.end(), [] (const Item& a, const Item& b) { return a.id < b.id; }); }
        else { static const struct { int id, sign; const char* word; } known[] { { 1, signDuplicate, "Duplicate" }, { 2, signUp, "Move up" }, { 3, signDown, "Move down" }, { 4, signRemove, "Remove" }, { 5, signCopy, "Copy" }, { 6, signPaste, "Paste" }, { 7, signReset, "Reset all" } }; e.word = q.text; for (auto& k : known) if (k.id == q.itemID) { e.sign = k.sign; e.word = k.word; } }
        v.push_back (std::move (e));
    }
    static const int order[] { signCopy, signCopyTo, signPaste, signDuplicate, signReplace, signUp, signDown, signRemove, signReset }; auto place = [] (const Item& e) { int i = 0; for (; i < 9 && order[i] != e.sign; ++i) {} return i; }; std::stable_sort (v.begin(), v.end(), [&] (const Item& a, const Item& b) { return place (a) < place (b); }); return v;
}
void RowMenu::open (std::vector<Item> i, P mouse, C col, std::function<void (int)> pick) { if (i.empty()) return; at = mouse; colour = col; onPick = std::move (pick); closing = false; t = gone = 0; setVisible (true); toFront (false); go (std::move (i), 0); turned = 1; last = seconds(); startTimerHz (60); if (isShowing()) grabKeyboardFocus(); }
void RowMenu::go (std::vector<Item> i, int l) { items = std::move (i); depth = l; over = -1; glow.assign (items.size(), 0.0f); turned = 0; setMouseCursor (juce::MouseCursor::NormalCursor); repaint(); }
void RowMenu::close() { if (! isVisible() || closing) return; closing = true; last = seconds(); startTimerHz (60); }
R RowMenu::box() const
{
    const int n = (int) items.size(); const float w = depth == 1 ? 470.0f : depth == 2 ? 24.0f + 172.0f * (float) n : 24.0f + 74.5f * (float) n, h = depth == 1 ? 28.0f + 66.0f * (float) ((n + 4) / 5) : depth == 2 ? 62.0f : 84.0f;
    const float x = juce::jlimit (12.0f, juce::jmax (12.0f, (float) getWidth() - 12 - w), at.x - 60.0f); float y = at.y - h - 8.0f; if (y < 6) y = juce::jmin (at.y + 24.0f, (float) getHeight() - 6 - h); return { x, juce::jmax (4.0f, y), w, h };
}
R RowMenu::cell (int i) const { const auto b = box(); if (depth == 1) return R (b.getX() + 18 + 86.8f * (float) (i % 5), b.getY() + 14 + 66.0f * (float) (i / 5), 86.8f, 66.0f); const float w = depth == 2 ? 172.0f : 74.5f; return { b.getX() + 12 + w * (float) i, b.getY() + 6, w, b.getHeight() - 12 }; }
int RowMenu::itemAt (P p) const { if (closing) return -1; for (int i = 0; i < (int) items.size(); ++i) if (cell (i).contains (p)) return items[(size_t) i].on ? i : -2; return box().contains (p) ? -2 : -1; }
void RowMenu::timerCallback()
{
    const d now = seconds(), dt = juce::jlimit (0.0, .05, now - last); last = now; t += dt; turned = juce::jmin (1.0, turned + dt / .16); if (closing) { gone += dt / .13; if (gone >= 1) { stopTimer(); setVisible (false); closing = false; return; } } else if (! isShowing()) { stopTimer(); setVisible (false); return; }
    bool busy = closing || t < .4 || turned < 1; for (int i = 0; i < (int) glow.size(); ++i) { auto& v = glow[(size_t) i]; const float to = i == over ? 1.0f : 0.0f; if (std::abs (to - v) > .004f) { v += (to - v) * (float) (1 - std::exp (-dt * 18)); busy = true; } else v = to; } repaint(); if (! busy) stopTimer();
}
void RowMenu::paint (G& g)
{
    const float a = out (t, 0, .16) * (1.0f - (float) juce::jlimit (0.0, 1.0, gone)), in = (float) turned; if (a < .01f) return; const auto b = box(); { juce::Path p; p.addRoundedRectangle (b, 16); juce::DropShadow (juce::Colours::black.withAlpha (a), 30, {}).drawForPath (g, p); g.setColour (juce::Colours::black.withAlpha (a)); g.fillPath (p); }
    const C W = paper(), lit = menuLit (colour); for (int i = 0; i < (int) items.size(); ++i)
    {
        const auto& q = items[(size_t) i]; const auto r = cell (i); const float h = glow[(size_t) i], v = a * in * out (t, .012 * juce::jmin (i, 9), .012 * juce::jmin (i, 9) + .18);
        if (depth == 0) { const P c (r.getCentreX(), r.getY() + 26); drawRowSign (g, q.sign, c, 1.05f + .13f * h, W.withAlpha ((q.on ? .84f + .16f * h : .28f) * v), (q.on ? lit : W.withAlpha (.28f)).withMultipliedAlpha (v)); put (g, q.word, c.translated (0, 26), body (12.0f), (q.on ? W.withAlpha (.66f).interpolatedWith (lit, h) : W.withAlpha (.28f)).withMultipliedAlpha (v)); }
        else if (depth == 1) { const P c = r.getCentre(); const C ink = W.withAlpha (.72f).interpolatedWith (lit, h).withMultipliedAlpha (v); const float z = 25.0f + 5.0f * h; fxart::drawIcon (g, R (z, z).withCentre (c.translated (0, -10)), q.word, ink); put (g, q.word.replace (" / Dimension", " / Dim."), c.translated (0, 17), body (11.5f + h), W.withAlpha (.62f).interpolatedWith (lit, h).withMultipliedAlpha (v)); }
        else { const C own = menuLit (q.colour).withMultipliedAlpha (v * (q.on ? .86f + .14f * h : .3f)); const auto f = body (15.0f + h); const float w = wide (f, q.word) + 34; drawSoundSign (g, { r.getCentreX() - w * .5f + 12, r.getCentreY() }, .55f, q.id - 50, own, t); put (g, q.word, { r.getCentreX() + 17, r.getCentreY() }, f, own); }
    }
}
void RowMenu::mouseMove (const juce::MouseEvent& e) { const int o = itemAt (e.position); setMouseCursor (o >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); if (o != over) { over = o; last = seconds(); startTimerHz (60); } }
void RowMenu::mouseExit (const juce::MouseEvent&) { over = -1; last = seconds(); startTimerHz (60); }
void RowMenu::mouseUp (const juce::MouseEvent& e)
{
    if (closing || ! wasClick (e)) return; const int i = itemAt (e.position); if (i == -2) return; if (i < 0) { close(); return; } const Item q = items[(size_t) i];
    if (! q.more.empty()) { go (q.more, q.sign == signReplace ? 1 : 2); last = seconds(); startTimerHz (60); return; } const auto pick = onPick; close(); if (pick) pick (q.id);
}
bool RowMenu::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey) { close(); return true; } return false; }
}
