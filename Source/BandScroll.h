#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Stitch/StitchBridge.h"

// The bar under the bands when there are more than fit (0.29.0; Thomas: "it just looks a little drab"). It is still the window's own scroll bar, only drawn otherwise: a fine line with a piece
// for each column in its band's colour, and what one sees of them lit. When a band is added the light draws in from the whole width, it glides with the swipe, and it glows a little while it moves.
class BandScroll final : public juce::LookAndFeel_V4
{
public:
    struct Column { float from, to; juce::Colour colour; };   // of the row's whole width: 0 to 1
    std::function<std::vector<Column>()> columns;
    // Every frame: where it is on its way to.
    void follow (juce::ScrollBar& bar, double dt)
    {
        const auto all = bar.getRangeLimit(), now = bar.getCurrentRange(); const bool there = bar.isVisible() && all.getLength() > 0.0;
        if (! there) { left = 0.0f; right = 1.0f; shown = glow = hot = 0.0f; return; }
        const auto to = [dt] (float& v, float goal, double speed) { const float d = goal - v; if (std::abs (d) < 0.0004f) { v = goal; return false; } v += d * (float) (1.0 - std::exp (-dt * speed)); return true; };
        const float a = (float) (now.getStart() / all.getLength()), b = (float) (now.getEnd() / all.getLength()), was = left + right; const double speed = bar.isMouseButtonDown() ? 45.0 : 14.0;
        bool moves = to (left, a, speed); moves = to (right, b, speed) || moves; const float ran = dt > 0.0 ? std::abs (left + right - was) / (float) dt : 0.0f;
        moves = to (glow, juce::jmin (1.0f, ran * 1.6f), ran * 1.6f > glow ? 20.0 : 3.5) || moves; moves = to (hot, bar.isMouseOverOrDragging() ? 1.0f : 0.0f, 13.0) || moves; moves = to (shown, 1.0f, 7.0) || moves; if (moves) bar.repaint();
    }
    void drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height, bool, int, int, bool, bool) override
    {
        const auto r = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (1.0f, 0.0f); const float cy = r.getCentreY(), high = 2.0f + 2.2f * hot; const auto each = columns ? columns() : std::vector<Column>();
        const auto piece = [&] (const Column& c, float from, float to, float h, juce::Colour ink) { const float a = r.getX() + r.getWidth() * juce::jmax (c.from, from) + (from <= c.from ? 2.0f : 0.0f), b = r.getX() + r.getWidth() * juce::jmin (c.to, to) - (to >= c.to ? 2.0f : 0.0f); if (b - a < 0.5f) return; g.setColour (ink); g.fillRoundedRectangle (a, cy - h * 0.5f, b - a, h, juce::jmin (h, b - a) * 0.5f); };
        for (const auto& c : each) piece (c, 0.0f, 1.0f, high, c.colour.withMultipliedAlpha ((0.24f + 0.10f * hot) * shown));
        for (const auto& c : each) for (int k = 2; k > 0; --k) piece (c, left, right, high + 2.4f * (float) k, c.colour.withMultipliedAlpha ((0.05f + 0.16f * glow + 0.05f * hot) * shown));
        for (const auto& c : each) piece (c, left, right, high + 0.6f, c.colour.brighter (0.12f + 0.35f * glow).withMultipliedAlpha ((0.88f + 0.12f * juce::jmax (hot, glow)) * shown));
    }
    float getLeft() const { return left; } float getRight() const { return right; }   // (tests)
private:
    float left = 0.0f, right = 1.0f, glow = 0.0f, hot = 0.0f, shown = 0.0f;
};
