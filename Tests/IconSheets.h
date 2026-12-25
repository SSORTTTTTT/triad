#pragma once
// Films of the moving icons for Thomas to pick from (25 Dec 2026: "10 of each of the check marks ... 20 dice looks"), drawn
// by MovingIcons.cpp itself: numbered, on Triad's page, at rest and then as if the mouse came over.
#include "../Source/MovingIcons.h"
#include "../Source/Stitch/StitchBridge.h"

namespace iconsheets
{
using namespace triad::moving;
constexpr int width = 1080;
const juce::Colour violet { 0xff8b63e8 }, orange { 0xffe9794f }, yes { 0xff62cf72 }, no { 0xffe8594f };
inline juce::Colour quiet (float a) { return stitch::page().interpolatedWith (stitch::paper(), a); }
inline void label (juce::Graphics& g, int number, const juce::String& name, juce::Rectangle<float> r)
{
    g.setColour (quiet (0.95f)); g.setFont (stitch::body (30.0f, true)); g.drawText (juce::String (number), r.removeFromTop (34.0f), juce::Justification::centred, false);
    g.setColour (quiet (0.5f)); g.setFont (stitch::body (19.0f)); g.drawText (name, r.removeFromTop (26.0f), juce::Justification::centred, false);
}
struct Sheet { const char* name; int height; double seconds; std::function<void (juce::Graphics&, double)> draw; };
inline std::vector<Sheet> sheets()
{
    auto rolls = std::make_shared<std::vector<DiceRoll>>();
    for (int i = 0; i < numDice; ++i) rolls->emplace_back (1 + (i * 2 + 4) % 6, 100 + i);
    auto done = std::make_shared<int> (-1);
    const auto dice = [rolls, done] (juce::Graphics& g, double t)
    {
        const double every = 2.4, start = 0.6;
        for (int i = 0; i < numDice; ++i)
        {
            const double mine = start + 0.05 * (i % 4) + 0.09 * (i / 4);
            const int turn = (int) std::floor ((t - mine) / every);
            const double since = t - mine - turn * every;
            if (turn >= 0 && turn * numDice + i > -1 && since < 1.0 / 59.0) (*rolls)[(size_t) i].roll (t);
            const float lit = turn < 0 ? 0.0f : (float) juce::jlimit (0.0, 1.0, juce::jmin (since / 0.12, (1.5 - since) / 0.25));
            const float x = 270.0f * (float) (i % 4), y = 24.0f + 262.0f * (float) (i / 4);
            drawDice (g, juce::Rectangle<float> (122.0f, 122.0f).withCentre ({ x + 116.0f, y + 92.0f }), i, (*rolls)[(size_t) i], t, violet, orange, lit);
            drawDice (g, juce::Rectangle<float> (44.0f, 44.0f).withCentre ({ x + 222.0f, y + 128.0f }), i, (*rolls)[(size_t) i], t, violet, orange, lit);
            label (g, i + 1, diceName (i), { x, y + 176.0f, 270.0f, 60.0f });
        }
        juce::ignoreUnused (done);
    };
    const auto marks = [] (juce::Graphics& g, double t)
    {
        const double loop = std::fmod (t, 3.0), since = loop - 0.6;
        const bool on = since >= 0.0 && since < 1.7;
        const float lit = (float) juce::jlimit (0.0, 1.0, juce::jmin (since / 0.12, (1.9 - since) / 0.2));
        for (int i = 0; i < numMarks * 2; ++i)
        {
            const bool like = i < numMarks;
            const int style = i % numMarks;
            const float x = 216.0f * (float) (i % 5), y = 30.0f + 300.0f * (float) (i / 5) + (like ? 0.0f : 34.0f);
            drawMark (g, juce::Rectangle<float> (128.0f, 128.0f).withCentre ({ x + 108.0f, y + 90.0f }), like, style, on ? since : -1.0, like ? yes : no, lit);
            label (g, style + 1, markName (style, like), { x, y + 186.0f, 216.0f, 60.0f });
        }
    };
    const auto mixes = [] (juce::Graphics& g, double t)
    {
        const double loop = std::fmod (t, 4.4), since = loop - 0.6;
        const bool on = since >= 0.0 && since < 3.2;
        const float lit = (float) juce::jlimit (0.0, 1.0, juce::jmin (since / 0.12, (3.4 - since) / 0.2));
        for (int i = 0; i < numMixes; ++i)
        {
            const float x = 540.0f * (float) (i % 2), y = 24.0f + 270.0f * (float) (i / 2);
            drawMix (g, juce::Rectangle<float> (232.0f, 145.0f).withCentre ({ x + 220.0f, y + 96.0f }), i, on ? since : -1.0, violet, orange, lit);
            drawMix (g, juce::Rectangle<float> (74.0f, 46.0f).withCentre ({ x + 430.0f, y + 130.0f }), i, on ? since : -1.0, violet, orange, lit);
            label (g, i + 1, mixName (i), { x, y + 184.0f, 440.0f, 60.0f });
        }
    };
    return { { "dice", 1350, 7.8, dice }, { "marks", 1320, 6.0, marks }, { "mix", 1110, 8.8, mixes } };
}
inline juce::Image frame (const Sheet& s, double t)
{
    juce::Image im (juce::Image::ARGB, width, s.height, true);
    juce::Graphics g (im);
    g.fillAll (stitch::page());
    s.draw (g, t);
    return im;
}
}
