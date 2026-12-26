// V13: the top bar's arrows, undo and redo (his pick: 271's light). Hovered, a light runs through the line itself; clicked, it runs through once in purple and the sign gives way. Nothing glows behind it.
#include "NightIcons.h"
#include "Ui.h"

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
