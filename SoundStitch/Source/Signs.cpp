// V13: the top bar's arrows, undo and redo (his pick: 271's light). Hovered, a light runs through the line itself; clicked, it runs through once in purple and the sign gives way. Nothing glows behind it.
#include "NightIcons.h"
#include "Ui.h"
#include "WordLight.h"
#include "SignPen.h"

namespace ss::ui::nightui
{
namespace
{
struct Spot { float x, y, s; };                   // a place on the sign, and how far along it is: 0 the tail, 1 the tip
using Line = std::vector<Spot>;
constexpr float pi = juce::MathConstants<float>::pi;
float mix (float a, float b, float u) { return a + (b - a) * u; }
float bump (float x, float w) { return std::exp (-(x * x) / (w * w)); }
Line straight (float x0, float y0, float s0, float x1, float y1, float s1) { Line l; for (int i = 0; i <= 14; ++i) { const float u = (float) i / 14.0f; l.push_back ({ mix (x0, x1, u), mix (y0, y1, u), mix (s0, s1, u) }); } return l; }
// all of them as if they pointed to the right
std::vector<Line> arrows() { std::vector<Line> v; for (int i = 0; i < 3; ++i) { const float x = 8.0f * (float) (i - 1) + 2.8f, s0 = (float) i / 3.0f, s1 = (float) (i + 1) / 3.0f; for (float k : { -1.0f, 1.0f }) v.push_back (straight (x - 5.6f, k * 9.0f, s0, x, 0.0f, s1)); } return v; }
// undo and redo (350: big tip, short tail)
std::vector<Line> turned()
{
    std::vector<Line> v; v.push_back (straight (3.0f, -11.0f, 0.55f, 12.0f, -2.0f, 1.0f)); v.push_back (straight (3.0f, 7.0f, 0.55f, 12.0f, -2.0f, 1.0f));
    Line l = straight (11.0f, -2.0f, 0.98f, -5.0f, -2.0f, 0.5f); for (int i = 1; i <= 20; ++i) { const float u = (float) i / 20.0f, a = mix (-90.0f, 20.0f, u) * pi / 180.0f; l.push_back ({ -(5.0f + 6.5f * std::cos (a)), 4.5f + 6.5f * std::sin (a), mix (0.5f, 0.0f, u) }); } v.push_back (l); return v;
}
}
void drawSign (juce::Graphics& g, juce::Point<float> at, bool undoing, int dir, float scale, float hover, double tHover, double tClick, float alpha)
{
    static const auto a = arrows(), u = turned(); const auto& sign = undoing ? u : a; const float run = (float) std::fmod (tHover / 1.15, 1.0) * 1.7f - 0.35f, c = tClick >= 0.0 && tClick < 0.45 ? (float) (tClick / 0.45) * 1.7f - 0.35f : 9.0f;
    const float purple = tClick >= 0.0 && tClick < 3.0 ? std::exp ((float) -tClick / 0.35f) : 0.0f, off = tClick >= 0.0 && tClick < 0.28 ? 3.0f * std::sin (pi * (float) tClick / 0.28f) : 0.0f; const auto ink = juce::Colours::white.interpolatedWith (menuLit (soundColours().c), purple), ground = page();
    struct Bit { juce::Line<float> l; float b; }; std::vector<Bit> bits; auto place = [&] (const Spot& q) { return juce::Point<float> (at.x + (float) dir * (q.x + off) * scale, at.y + q.y * scale); };
    for (auto& l : sign) for (size_t i = 1; i < l.size(); ++i) { const float s = (l[i - 1].s + l[i].s) * 0.5f, b = (mix (0.60f * (0.55f + 0.45f * s), 0.40f + 0.62f * bump (s - run, 0.24f), hover) + 0.8f * bump (s - c, 0.22f)) * alpha; bits.push_back ({ { place (l[i - 1]), place (l[i]) }, juce::jlimit (0.0f, 1.0f, b) }); }
    std::stable_sort (bits.begin(), bits.end(), [] (const Bit& x, const Bit& y) { return x.b < y.b; });   // the dark parts first, so the bright ones lie on top
    for (auto& b : bits) { juce::Path p; p.startNewSubPath (b.l.getStart()); p.lineTo (b.l.getEnd()); g.setColour (ground.interpolatedWith (ink, b.b)); g.strokePath (p, juce::PathStrokeType ((undoing ? 2.0f : 1.7f) * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
}
// Prev and Next (372): the light runs through the letters, the word slides a little that way and gets a little bigger; clicked, it runs through once in purple
void drawStepWord (juce::Graphics& g, juce::Point<float> at, const juce::String& word, juce::Font font, int dir, float hover, double tHover, double tClick)
{
    juce::GlyphArrangement ga; ga.addLineOfText (font, word, 0.0f, 0.0f); const auto bb = ga.getBoundingBox (0, -1, true); const float size = font.getHeight(), w = bb.getWidth(), h = juce::jlimit (0.0f, 1.0f, hover); ga.moveRangeOfGlyphs (0, -1, -bb.getCentreX(), size * 0.36f); juce::Path p; ga.createPath (p);
    const float run = (float) std::fmod (tHover / 1.25, 1.0) * 1.8f - 0.4f, c = tClick >= 0.0 && tClick < 0.45 ? (float) (tClick / 0.45) * 1.7f - 0.35f : 9.0f, purple = tClick >= 0.0 && tClick < 5.0 ? std::exp ((float) -tClick / 0.38f) : 0.0f; auto knock = [tClick] (float len) { return tClick >= 0.0 && tClick < len ? std::sin (pi * (float) tClick / len) : 0.0f; };
    const auto ink = juce::Colours::white.interpolatedWith (menuLit (soundColours().c), juce::jmin (1.0f, purple * 1.2f)), ground = page(); juce::Graphics::ScopedSaveState keep (g);
    g.addTransform (juce::AffineTransform::scale (1.0f + 0.13f * h + 0.05f * knock (0.25f)).translated (at.x + (float) dir * size * (0.33f * h + 0.28f * knock (0.28f)), at.y));
    auto col = [&] (float u) { return ground.interpolatedWith (ink, juce::jlimit (0.0f, 1.0f, mix (0.56f, 0.54f + 0.60f * bump (u - run, 0.28f), h) + 0.8f * bump (u - c, 0.24f))); };
    juce::ColourGradient grad (col (0.0f), (float) -dir * w * 0.5f, 0.0f, col (1.0f), (float) dir * w * 0.5f, 0.0f, false); for (int i = 1; i < 24; ++i) grad.addColour (i / 24.0, col ((float) i / 24.0f)); g.setGradientFill (grad); g.fillPath (p);
}
}
// ---- V15: the same for every word that can be clicked ----
namespace ss::ui
{
static double wordClock() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
void WordLight::hover (bool o) { if (o == over) return; over = o; if (o) since = wordClock(); }
void WordLight::press() { click = wordClock(); }
bool WordLight::step (double dt)
{
    const float to = over ? 1.0f : 0.0f; on += (to - on) * (float) (1.0 - std::exp (-dt * 11.0)); if (std::abs (to - on) < 0.01f) on = to; if (click >= 0.0 && wordClock() - click > 1.6) click = -1.0;
    return over || on > 0.0f || click >= 0.0;
}
int wordSide (const juce::Component& c, float x)
{
    const juce::Component* top = &c; while (top->getParentComponent() != nullptr) top = top->getParentComponent(); return top->getLocalPoint (&c, juce::Point<float> (x, 0.0f)).x < (float) top->getWidth() * 0.5f ? -1 : 1;
}
void drawLitWord (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& word, const juce::Font& font, juce::Justification j, juce::Colour rest, juce::Colour click, int side, const WordLight& l)
{
    if (word.isEmpty()) return; if (l.quiet()) { g.setColour (rest); g.setFont (font); g.drawText (word, area, j, false); return; }
    const double now = wordClock(); drawLitWordAt (g, area, word, font, j, rest, click, side, l.on, now - l.since, l.click < 0.0 ? 99.0 : now - l.click);
}
void drawLitWordAt (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& word, const juce::Font& font, juce::Justification j, juce::Colour rest, juce::Colour click, int side, float on, double sinceOver, double tClick)
{
    const float size = font.getHeight(), h = on * on * (3.0f - 2.0f * on), dir = (float) side; static constexpr float pi = juce::MathConstants<float>::pi; auto bump = [] (float x, float w) { return std::exp (-(x * x) / (w * w)); };
    juce::GlyphArrangement ga; ga.addLineOfText (font, word, 0.0f, 0.0f); const float w = juce::GlyphArrangement::getStringWidth (font, word), up = size * 0.36f, base = area.getCentreY() - size * 0.5f + font.getAscent();
    const float cx = j.testFlags (juce::Justification::horizontallyCentred) ? area.getCentreX() : j.testFlags (juce::Justification::right) ? area.getRight() - w * 0.5f : area.getX() + w * 0.5f; ga.moveRangeOfGlyphs (0, -1, -w * 0.5f, up); juce::Path p; ga.createPath (p);
    const float run = (float) std::fmod (juce::jmax (0.0, sinceOver) / 1.25, 1.0) * 1.8f - 0.4f, c = tClick < 0.45 ? (float) (tClick / 0.45) * 1.7f - 0.35f : 9.0f, tint = tClick < 5.0 ? std::exp ((float) -tClick / 0.38f) : 0.0f; auto knock = [tClick] (float len) { return tClick < len ? std::sin (pi * (float) tClick / len) : 0.0f; };
    const float grow = juce::jmin (0.13f, 9.0f / juce::jmax (20.0f, w)) * h + 0.05f * knock (0.25f);   // (a long word grows less, so it stays clear of what is beside it)
    juce::Graphics::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale (1.0f + grow).translated (cx + dir * juce::jmin (size, 18.0f) * (0.33f * h + 0.28f * knock (0.28f)), base - up));
    const auto light = juce::Colours::white, warm = rest.interpolatedWith (light.withAlpha (juce::jmax (rest.getFloatAlpha(), 0.80f)), 0.30f * h); auto col = [&] (float u) { return warm.interpolatedWith (light, juce::jlimit (0.0f, 1.0f, 1.05f * h * bump (u - run, 0.28f))).interpolatedWith (click, juce::jlimit (0.0f, 1.0f, juce::jmax (1.1f * bump (u - c, 0.24f), 0.95f * tint))); };
    juce::ColourGradient grad (col (0.0f), -dir * w * 0.5f, 0.0f, col (1.0f), dir * w * 0.5f, 0.0f, false); for (int i = 1; i < 24; ++i) grad.addColour (i / 24.0, col ((float) i / 24.0f)); g.setGradientFill (grad); g.fillPath (p);
}
double sinceOver (const WordLight& l) { return l.since < 0.0 ? 99.0 : wordClock() - l.since; }
double sinceClick (const WordLight& l) { return l.click < 0.0 ? 99.0 : wordClock() - l.click; }
void drawEditSign (juce::Graphics& g, int which, juce::Point<float> c, float size, juce::Colour ink, juce::Colour part, float act)
{
    using juce::Path; const float s = size / 20.0f, u = 1.0f - juce::jlimit (0.0f, 1.0f, act), e = 1.0f - u * u * u; constexpr float pi = juce::MathConstants<float>::pi; Path q, p; auto at = [&] (float x, float y) { return juce::Point<float> (c.x + x * s, c.y + y * s); }; auto ln = [&] (Path& z, float x0, float y0, float x1, float y1) { z.startNewSubPath (at (x0, y0)); z.lineTo (at (x1, y1)); };
    auto wave = [&] (Path& z, float x0, float x1, float y0, float per, float turn, auto high) { const int n = juce::jmax (12, (int) (std::abs (x1 - x0) * 5.0f)); for (int i = 0; i <= n; ++i) { const float v = (float) i / (float) n, x = x0 + (x1 - x0) * v; const auto pnt = at (x, y0 - high (v) * std::sin (2.0f * pi * (x - x0) / per + turn)); i ? z.lineTo (pnt) : z.startNewSubPath (pnt); } }; auto even = [] (float h) { return [h] (float) { return h; }; };
    switch (which)
    {
        case 0: wave (q, -10, -4.4f, 4.4f, 3.73f, 0, even (4.6f)); wave (q, 4.4f, 10, 4.4f, 3.73f, pi, even (4.6f)); wave (p, -3.4f, 3.4f, 4.4f - 8.6f * e, 4.53f, 0, even (4.6f)); break;                 // the piece is lifted out
        case 1: wave (q, -8.4f, 8.4f, 4.6f, 5.6f, 0, even (3.4f)); wave (p, -8.4f, 8.4f, 4.6f - 8.6f * e, 5.6f, 0, even (3.4f)); break;                                                                       // a second one comes off it
        case 2: wave (q, -10, -4.4f, 4.8f, 3.73f, 0, even (4.4f)); wave (q, 4.4f, 10, 4.8f, 3.73f, pi, even (4.4f)); wave (p, -3.4f, 3.4f, -7.0f + 11.8f * e, 4.53f, 0, even (4.4f)); if (act > 0.9f) { ln (q, 0, -10, 0, -3); ln (q, -2.8f, -5.8f, 0, -3); q.lineTo (at (2.8f, -5.8f)); } break;   // the piece drops in
        case 3: { auto hit = [] (float v) { return 8.4f * std::exp (-2.6f * v); }; wave (q, -10, -1.2f, 0, 3.5f, 0, hit); wave (p, -10 + 11.6f * e, -1.2f + 11.6f * e, 0, 3.5f, 0, hit); break; }                          // the same one again, beside it
        case 4: wave (q, -10, -5, 0, 3.33f, 0, even (5.6f)); wave (q, 5, 10, 0, 3.33f, pi, even (5.6f)); if (act < 0.98f) wave (p, -3.6f, 3.6f, 0, 4.8f, 0, even (5.6f * (1.0f - e))); else { ln (p, -2.8f, -2.8f, 2.8f, 2.8f); ln (p, 2.8f, -2.8f, -2.8f, 2.8f); } break;   // the piece goes
        case 5: wave (q, -10, -4.6f, 0, 3.6f, 0, even (6.2f)); wave (q, 4.6f, 10, 0, 3.6f, pi, even (6.2f)); wave (p, -4.6f, 4.6f, 0, 4.6f, 0, even (6.2f * (1.0f - e))); break;                                          // the middle falls silent
        // V17 (1585): Reverse, Select all, Zoom in, Show all, The seam
        case 8: wave (q, -10, 10, 2.5f, 4.0f, 0, [e] (float v) { const float a = std::exp (-2.6f * v), b = std::exp (-2.6f * (1.0f - v)); return 7.0f * (a + (b - a) * e); }); ln (p, 8 - 14 * e, -8.4f, 8, -8.4f); ln (p, 11 - 14 * e, -11, 8 - 14 * e, -8.4f); p.lineTo (at (11 - 14 * e, -5.8f)); break;   // it turns round
        case 9: { wave (p, -7, 7, 0, 4.66f, 0, even (5.0f)); const float w = 5 + 6 * e, h = 4 + 6 * e; for (float x : { -1.0f, 1.0f }) for (float y : { -1.0f, 1.0f }) { q.startNewSubPath (at ((w - 4) * x, h * y)); q.lineTo (at (w * x, h * y)); q.lineTo (at (w * x, (h - 4) * y)); } break; }   // four corners open round it
        case 10: { const float h = 4 + 5 * e, w = 3 + 4 * e; wave (p, -w, w, 0, w, 0, even (h * 0.8f)); ln (q, -w - 2.6f, -9, -w - 2.6f, 9); ln (q, w + 2.6f, -9, w + 2.6f, 9); break; }                                                       // it grows between its two edges
        case 11: { const float w = 6 - 1.6f * e, x = 7 + 3 * e; wave (p, -w, w, 0, w * 0.5f, 0, [] (float v) { return 6.4f * std::exp (-1.8f * v); }); ln (q, -x + 2.8f, -3, -x, 0); q.lineTo (at (-x + 2.8f, 3)); ln (q, x - 2.8f, -3, x, 0); q.lineTo (at (x - 2.8f, 3)); break; }   // it steps back, all of it is there
        case 13: wave (q, -10, 10, 0, 5.0f, 0, [e] (float v) { return 5.6f * (1.0f - 0.72f * e) * std::exp (-1.2f * v); }); { const float w = 3.2f + 1.6f * e; ln (p, -w, -w, w, w); ln (p, -w, w, w, -w); } break;   // V20: Delete sound
        case 12: { const float x = 3.4f * (1.0f - e); wave (q, -10 - x, -1.6f - x, 0, 2.8f, 0, [] (float v) { return 3.0f + 3.6f * v; }); wave (q, 1.6f + x, 10 + x, 0, 8.4f, 0, even (5.6f)); ln (p, 0, -9, 0, 9); break; }                            // two sounds meet at a line
        default: { const float m = which == 6 ? 1.0f : -1.0f; wave (q, -10 * m, 10 * m, 0, 5.0f * m, 0, [e] (float v) { return 7.6f * (1.0f + (std::pow (v, 1.15f) - 1.0f) * e); }); ln (p, -10 * m, -10 + 8 * e, 10 * m, -10); break; }                 // it leans down on one side
    }
    const juce::PathStrokeType pen (1.6f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); g.setColour (ink); g.strokePath (q, pen); g.setColour (part); g.strokePath (p, pen);
}
WordLights::WordLights (juce::Component& c, int words) : owner (c), v ((size_t) juce::jmax (1, words)) { owner.setPaintingIsUnclipped (true); }
const WordLight& WordLights::operator[] (int i) const { static const WordLight none; return juce::isPositiveAndBelow (i, (int) v.size()) ? v[(size_t) i] : none; }
void WordLights::run() { if (! isTimerRunning()) { last = wordClock(); startTimerHz (60); } }
void WordLights::over (int which) { if (which >= (int) v.size()) v.resize ((size_t) which + 1); for (int i = 0; i < (int) v.size(); ++i) v[(size_t) i].hover (i == which); run(); }
void WordLights::press (int which) { if (which < 0) return; if (which >= (int) v.size()) v.resize ((size_t) which + 1); v[(size_t) which].press(); run(); }
bool WordLights::move (double dt)
{
    bool busy = false; for (auto& l : v) busy = l.step (dt) || busy; const auto r = area != nullptr ? area() : owner.getLocalBounds(); if (auto* p = owner.getParentComponent(); p != nullptr && ! owner.isTransformed()) p->repaint (r.expanded (16, 5) + owner.getPosition()); else owner.repaint (r.expanded (16, 5)); return busy;
}
void WordLights::timerCallback() { const double now = wordClock(), dt = juce::jlimit (0.0, 0.1, now - last); last = now; if (! owner.isShowing()) { for (auto& l : v) { l.hover (false); l.on = 0.0f; l.click = -1.0; } stopTimer(); return; } if (! move (dt)) stopTimer(); }
}
// ---- V15: the signs over the words that are a choice (26 Dec): Poly, Mono, Legato, Auto tuning, As loaded, Soft clip, Normalize, Leave as is, Glide, MPE, Pitch bend, Ring A x B, AM, A x |B| ----
namespace ss::ui
{
namespace
{
using namespace sign;
void voiceSign (const Pen& p, int i)   // 851 (a light runs through all three), Mono one line with the same light, Legato runs by like notes (860), slowly, with two lights in it: 1018
{
    const d al[] { 1, .75, .5 }, lp = p.t < 0 ? 0 : fr (p.t / 1.3);
    if (i < 2) { const int n = i == 0 ? 3 : 1; for (int k = 0; k < n; ++k) { const d y = i == 0 ? -8 + 8 * k : 0; if (p.t < 0) { p.bar (-20, y - 2.3, 40, 4.6, al[k]); continue; } p.bar (-20, y - 2.3, 40, 4.6, .34); juce::ColourGradient z (p.col (0), p.at (-20, 0), p.col (0), p.at (20, 0), false); for (int q = 0; q <= 24; ++q) z.addColour (q / 24.0, p.col (gau (q / 24.0 - lp * 1.6 + .2 + .12 * k, .20))); p.g.setGradientFill (z); const P a = p.at (-20, y - 2.3); p.g.fillRoundedRectangle (a.x, a.y, (float) (40 * p.s), (float) (4.6 * p.s), (float) (2.3 * p.s)); } return; }
    // Legato (his screenshot, 26 Dec, 21:30): a block, up, flat, down; standing still and chosen too, so nobody takes it for Glide or Pitch bend. Under the mouse it runs by from there
    const d lp2 = p.t < 0 ? 0 : fr (p.t / 1.3), sh = 8.0 + (p.t < 0 ? 0 : p.t / 2.6 * 40); auto f = [=] (d x) { const d v = fr ((x + sh + 20) / 40) * 40 - 20; return v < -3 ? 7.0 : v < 1.6 ? 7 - 14 * sm ((v + 3) / 4.6) : v < 14.4 ? -7.0 : v < 19 ? -7 + 14 * sm ((v - 14.4) / 4.6) : 7.0; };
    juce::Graphics::ScopedSaveState keep (p.g); p.g.reduceClipRegion (R (p.at (-20.5, -13), p.at (20.5, 13)).toNearestInt()); if (p.t < 0) { p.fn (-21, 21, f, 4.4, .95); return; } p.fn (-21, 21, f, 4.4, .50); p.lit (-21, 21, f, 4.4, 1, lp2 * 1.6 - .2, .20); p.lit (-21, 21, f, 4.4, 1, fr (lp2 + .5) * 1.6 - .2, .12);
}
void forkSign (const Pen& p)   // 811
{
    const d sh = p.t < 0 ? 0 : 1.5 * std::exp (-p.t / 1.1) * std::sin (TAU * 9 * p.t); juce::Path q; q.startNewSubPath (p.at (-5.5 - sh, -12)); q.lineTo (p.at (-5.5, -1)); q.quadraticTo (p.at (-5.5, 4), p.at (0, 4)); q.quadraticTo (p.at (5.5, 4), p.at (5.5, -1)); q.lineTo (p.at (5.5 + sh, -12)); p.stroke (q, 3.2, .95); p.line ({ { 0, 4 }, { 0, 12 } }, 3.2, .95);
    for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 2; ++k) { const d v = p.t < 0 ? (k ? .22 : .42) : std::exp (-p.t / 1.6) * (.35 + .65 * (.5 + .5 * std::sin (TAU * (1.6 * p.t - .22 * k)))) + (1 - std::exp (-p.t / 1.6)) * (k ? .22 : .42), m = s < 0 ? PI : 0; p.ring (s * 6, -7, 6.5 + 4.5 * k, 2, v, m - .75, m + .75); }
}
void loadedSign (const Pen& p)   // 987: it lands and bounces
{
    const d q = p.t < 0 ? 9 : fr (p.t / 1.9) * 1.9, y = p.t < 0 ? 2 : q < .38 ? mix (-16, 2, (q / .38) * (q / .38)) : 2 - 7 * std::abs (std::sin (PI * (q - .38) / .34)) * std::exp (-(q - .38) / .28); auto own = [] (d x) { const d u = cl ((x + 20) / 40); return std::exp (-1.7 * u) * std::sin (TAU * 2.35 * std::pow (u, .88)); };
    p.line ({ { -18, 11.5f }, { 18, 11.5f } }, 2.4, .8); p.look (-17, 17, y, [&] (d x) { return 11.5 * own (x * 1.17); }, 1, 1.9);
}
void levelSign (const Pen& p, int i)   // 966: one large wave, the ceiling comes down on it, or it grows up to it. Leave as is: 1087 and 1081 together
{
    const d a = p.act (.02, .60); auto both = [&] (d y, d w, d al) { p.line ({ pt (-20, -y), pt (20, -y) }, w, al); p.line ({ pt (-20, y), pt (20, y) }, w, al); };
    if (i == 0) { const d r = mix (14, 8.4, a); both (r, 2, .75); p.look (-20, 20, 0, [&] (d x) { return r * .95 * std::tanh (15 * std::sin (TAU * (x + 20) / 40) / r * 1.2); }, 1, 1.9); }
    else if (i == 1) { both (11.5, 1.6, .5 + .4 * p.bell (.55, .15)); const d A = mix (2.4, 11.4, a); p.look (-20, 20, 0, [&] (d x) { return A * std::sin (TAU * (x + 20) / 40); }, 1, 1.9); }
    else   // Leave as is (1087 with the light of 1081): the two lines fade away, the wave stays, light runs along it
    {
        const d T = p.t < 0 ? 0 : p.t, q = std::fmod (T, 4.6), lines = p.t < 0 ? 0 : T < 4.2 ? 1 - sm (cl ((q - .15) / .55)) : mx (1 - sm (cl ((q - .15) / .55)), sm (cl ((q - 4.2) / .35))), out = 11.5 + 4 * (1 - lines); auto w = [] (d x) { return -11.0 * std::sin (TAU * (x + 20) / 40); };
        if (p.t < 0) { p.look (-20, 20, 0, [&] (d x) { return -w (x); }, 1, 1.9); for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 5; ++k) p.line ({ pt (-19 + 8.6 * k, s * 12.5), pt (-15.6 + 8.6 * k, s * 12.5) }, 1.6, .35); return; }
        const d dim = 1 - .42 * sm (cl ((T - .35) / .4)); p.look (-20, 20, 0, [&] (d x) { return -w (x); }, dim, 1.9); if (lines > .01) { p.line ({ pt (-20, -out), pt (20, -out) }, 1.8, .8 * lines); p.line ({ pt (-20, out), pt (20, out) }, 1.8, .8 * lines); }
        if (T > .45) p.lit (-20, 20, w, 2.6, 1, fr ((T - .45) / 1.5) * 1.5 - .2, .13);
    }
}
void glideSign (const Pen& p)   // 1031: two lines slide
{
    const d T = p.t < 0 ? 0 : p.t, in = p.t < 0 ? 0 : mn (1, T * 5); for (int i = 0; i < 2; ++i) { const d o = 5.0 * i - 2.5, sway = 3.4 * std::sin (TAU * (T / 1.3 - .14 * i)) * in; p.fn (-19, 19, [=] (d x) { const d v = (x - sway) * .85; return (v < -7 ? 8.0 : v > 7 ? -8.0 : 8 - 16 * sm ((v + 7) / 14)) * .86 + o; }, 3.0, i ? .60 : .95); }
}
void bendSign (const Pen& p, bool each)   // MPE: 1011, thin lines that come together and cross; Pitch bend: 831
{
    if (! each) { const d one = p.t < 0 ? .8 : std::sin (TAU * p.t / 1.7 + .9); p.fn (-19, 19, [=] (d x) { return 6 - 13 * one * std::exp (-std::pow ((x - 3) / 9, 2.0)); }, 3.2, .95); return; }
    const d go = p.t < 0 ? 1 : sm (cl (p.t / .5)); for (int n = 0; n < 5; ++n) { const d own = p.t < 0 ? std::sin (n * 2.4 + .8) : std::sin (TAU * (p.t / (1.5 + .23 * n) + .17 * n) + .8), y0 = -10 + 5 * n, y1 = (n % 2 ? 1 : -1) * (10 - 4.4 * n) * .9 + 1.6 * own; p.fn (-20, 20, [=] (d x) { const d u = (x + 20) / 40; return mix (y0, mix (y0, y1, go), sm (cl ((u - .22) / .62))); }, 1.35, .95 - .06 * n); }
}
void ringSign (const Pen& p, int i)   // 1009: what comes out, as rounded bars from the middle; A x |B|: what would go down is turned up, its shadow stays below
{
    const d T = p.t < 0 ? .12 : .12 + p.t / 2.4; for (int k = 0; k < 8; ++k)
    {
        const d u = (k + .5) / 8, b = std::sin (TAU * (u - T)), e = i == 0 ? b : i == 1 ? .56 + .44 * b : std::abs (b), h = mx (.10, std::abs (e)), x = -20 + 40 * u;
        if (i == 0) p.bar (x - 1.6, e > 0 ? -11 * h : -1.6, 3.2, 11 * h + 1.6, .95, 1.6); else if (i == 1) p.bar (x - 1.6, -10.5 * h, 3.2, 21 * h, .95, 1.6); else { p.bar (x - 1.6, -11 * h, 3.2, 11 * h + 1.6, .95, 1.6); p.bar (x - 1.6, 2.6, 3.2, 7 * h, .26, 1.6); }
    }
    if (i != 1) p.line ({ pt (-21, 0), pt (21, 0) }, 1.2, .4);
}
void tailSign (const Pen& p, int i)   // 1063: a note is let go, its echoes stop at a cliff (Cut off) or run down a slope (Fade out)
{
    const bool on = p.t >= 0; const d q = on ? fr (p.t / 1.9) * 1.9 : 9, run = on ? mix (-20, 20, cl (q / .95)) : 20, gone = on ? 1 - sm (cl ((q - 1.55) / .3)) : 1, cut = 2; auto up = [] (d x) { return x < -14 ? 20 * sm ((x + 20) / 6) : 20.0; };
    if (i == 1) { if (run > -19.4) p.look (-20, run, 10, [&] (d x) { return x < -14 ? up (x) : 20 * std::exp (-(x + 14) / 11.5); }, gone); return; }
    if (run > -19.4) p.look (-20, mn (run, cut), 10, [&] (d x) { return up (x) - (x > -14 ? .22 * (x + 14) : 0); }, gone); if (run > cut) p.line ({ pt (cut, -6.5), pt (cut, 10) }, 1.8, gone); p.line ({ pt (cut, 10), pt (20, 10) }, 1.6, .45);
}
}
void drawFolderSign (juce::Graphics& g, juce::Point<float> centre, float scale, juce::Colour ink, double t)
{
    const Pen p { g, centre, scale, ink, ink, t }; const bool on = t >= 0; const d O = on ? sm (cl (t / .30)) : 0, up = on ? std::abs (std::sin (PI * fr (t / .8))) : 0;
    if (O > .02) { const d al = .85 * cl ((.35 + .65 * (1 - up)) * O); g.setGradientFill (juce::ColourGradient (p.col (al), p.at (0, 5), p.col (0), p.at (0, -24), false)); juce::Path b; b.startNewSubPath (p.at (-12, 6)); b.lineTo (p.at (-12 - 6 * O, -24)); b.lineTo (p.at (12 + 6 * O, -24)); b.lineTo (p.at (12, 6)); b.closeSubPath(); g.fillPath (b); }
    auto arrow = [&] (d y, d size) { p.line ({ pt (0, y - 10 * size), pt (0, y) }, 2.2); p.line ({ pt (-4.2 * size, y - 4.2 * size), pt (0, y), pt (4.2 * size, y - 4.2 * size) }, 2.2); };
    if (on) arrow (3 - 9 * up, 1); juce::Path back; back.startNewSubPath (p.at (13, 9)); back.lineTo (p.at (-13, 9)); back.quadraticTo (p.at (-15, 9), p.at (-15, 7)); back.lineTo (p.at (-15, -9)); back.quadraticTo (p.at (-15, -11), p.at (-13, -11)); back.lineTo (p.at (-5, -11)); back.lineTo (p.at (-2, -7.5)); back.lineTo (p.at (13, -7.5)); back.quadraticTo (p.at (15, -7.5), p.at (15, -5.5)); back.lineTo (p.at (15, 7)); back.quadraticTo (p.at (15, 9), p.at (13, 9)); p.stroke (back, 2, 1);
    if (O > .02) { const d a = O * 5.5; juce::Path f; f.startNewSubPath (p.at (-15, 8.6)); f.lineTo (p.at (-12 + a * .6, -2.6 + a * .7)); f.lineTo (p.at (18.5 + a * .5, -2.6 + a * .7)); f.lineTo (p.at (15, 8.6)); f.closeSubPath(); g.setColour (page()); g.fillPath (f); p.stroke (f, 2, 1); } else arrow (4.4, .82);
}
void drawChoiceSign (juce::Graphics& g, ChoiceSign w, juce::Point<float> centre, float scale, juce::Colour ink, juce::Colour warm, double t)
{
    const Pen p { g, centre, scale, ink, warm, t }; const int k = (int) w; if (k <= 2) voiceSign (p, k); else if (w == ChoiceSign::fork) forkSign (p); else if (w == ChoiceSign::asLoaded) loadedSign (p); else if (k <= (int) ChoiceSign::asIs) levelSign (p, k - (int) ChoiceSign::softClip); else if (w == ChoiceSign::glide) glideSign (p); else if (w == ChoiceSign::mpe || w == ChoiceSign::bend) bendSign (p, w == ChoiceSign::mpe); else if (k >= (int) ChoiceSign::tailCut) tailSign (p, k - (int) ChoiceSign::tailCut); else ringSign (p, k - (int) ChoiceSign::ring);
}
void drawSignWord (juce::Graphics& g, ChoiceSign w, juce::Rectangle<float> cell, const juce::String& word, float size, juce::Colour rest, juce::Colour lit, int side, const WordLight& l, float larger)
{
    const float o = l.on * l.on * (3.0f - 2.0f * l.on); const auto ink = rest.interpolatedWith (rest.getSaturation() > 0.15f ? rest.brighter (0.25f) : paper().withAlpha (0.95f), o);
    drawChoiceSign (g, w, { cell.getCentreX(), cell.getY() + signAt }, 0.98f * size / 18.0f * larger * (1.0f + 0.07f * o), ink, lit, l.over ? sinceOver (l) : -1.0); const auto f = body (size, true); drawLitWord (g, onLine (cell, f, cell.getBottom() - signFoot), word, f, juce::Justification::centred, rest, lit, side, l);   // V20: all of them on one line
}
}
