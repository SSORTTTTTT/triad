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
std::vector<Line> turned()
{
    auto b = [] (float a, float c, float d, float e, float v) { const float w = 1.0f - v; return w * w * w * a + 3.0f * w * w * v * c + 3.0f * w * v * v * d + v * v * v * e; };
    std::vector<Line> v; Line l; for (int i = 0; i <= 44; ++i) { const float u = (float) i / 44.0f; l.push_back ({ -b (14.0f, 15.5f, 3.0f, -14.0f, u), b (12.5f, -1.5f, -5.5f, -5.5f, u), u * 0.86f }); } v.push_back (l);
    for (float k : { -1.0f, 1.0f }) v.push_back (straight (14.0f - 5.6f, -5.5f + k * 7.0f, 0.86f, 14.0f, -5.5f, 1.0f)); return v;
}
}
void drawSign (juce::Graphics& g, juce::Point<float> at, bool undoing, int dir, float scale, float hover, double tHover, double tClick, float alpha)
{
    static const auto a = arrows(), u = turned(); const auto& sign = undoing ? u : a; const float run = (float) std::fmod (tHover / 1.15, 1.0) * 1.7f - 0.35f, c = tClick >= 0.0 && tClick < 0.45 ? (float) (tClick / 0.45) * 1.7f - 0.35f : 9.0f;
    const float purple = tClick >= 0.0 && tClick < 3.0 ? std::exp ((float) -tClick / 0.35f) : 0.0f, off = tClick >= 0.0 && tClick < 0.28 ? 3.0f * std::sin (pi * (float) tClick / 0.28f) : 0.0f; const auto ink = juce::Colours::white.interpolatedWith (menuLit (soundColours().c), purple), ground = page();
    struct Bit { juce::Line<float> l; float b; }; std::vector<Bit> bits; auto place = [&] (const Spot& q) { return juce::Point<float> (at.x + (float) dir * (q.x + off) * scale, at.y + q.y * scale); };
    for (auto& l : sign) for (size_t i = 1; i < l.size(); ++i) { const float s = (l[i - 1].s + l[i].s) * 0.5f, b = (mix (0.58f * (undoing ? 1.0f : 0.55f + 0.55f * s), 0.42f + 0.60f * bump (s - run, 0.24f), hover) + 0.8f * bump (s - c, 0.22f)) * alpha; bits.push_back ({ { place (l[i - 1]), place (l[i]) }, juce::jlimit (0.0f, 1.0f, b) }); }
    std::stable_sort (bits.begin(), bits.end(), [] (const Bit& x, const Bit& y) { return x.b < y.b; });   // the dark parts first, so the bright ones lie on top
    for (auto& b : bits) { juce::Path p; p.startNewSubPath (b.l.getStart()); p.lineTo (b.l.getEnd()); g.setColour (ground.interpolatedWith (ink, b.b)); g.strokePath (p, juce::PathStrokeType (1.7f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
}
}
