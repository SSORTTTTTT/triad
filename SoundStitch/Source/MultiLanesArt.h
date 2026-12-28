#pragma once
#include "MultiLanes.h"
// The Multiband's lanes, drawn (0.28.0; his picks 722 to 726): Clean, Punchy and Glue are the Compressor's own pictures, OTT is its new one (725);
// Gentle is OTT's, calmer: it draws what Gentle does, about half as much. Shared with Sound Stitch, as MultiLanes.h. Include Sound Stitch's FxLive.h before it.
namespace multilanes
{
inline double heightOf (double db) { return juce::jlimit (0.0, 1.0, (db + 54.0) / 54.0); }   // -54 dB: nothing, 0 dB: as high as the lane
struct Look { int mode = clean; Knobs knobs; double hold = -19.0, lift = -32.0, gain = 0.0; };   // gain: the lane's own GAIN, dB

// OTT: what is too loud is pushed down from outside, what is too quiet is lifted from inside, so everything ends up between the two lines
inline void drawOtt (juce::Graphics& g, juce::Rectangle<float> box, juce::Colour c, const std::vector<float>& past, const Look& q)
{
    juce::Graphics::ScopedSaveState keep (g); { juce::Path clip; clip.addRoundedRectangle (box, 14.0f); g.reduceClipRegion (clip); }
    const float half = box.getHeight() * 0.5f, cy = box.getCentreY(), hold = half * 0.93f * (float) heightOf (q.hold), lift = half * 0.93f * (float) heightOf (juce::jmin (q.lift, q.hold)); const int n = juce::jmax (40, juce::roundToInt (box.getWidth() / 4.3f)); const float step = box.getWidth() / (float) n;
    const auto bar = [&] (float x, float from, float to, juce::Colour ink, float w) { g.setColour (ink); if (from <= 0.0f) { g.fillRoundedRectangle (x - w * 0.5f, cy - to, w, juce::jmax (1.0f, 2.0f * to), w * 0.5f); return; } g.fillRoundedRectangle (x - w * 0.5f, cy - to, w, to - from, w * 0.5f); g.fillRoundedRectangle (x - w * 0.5f, cy + from, w, to - from, w * 0.5f); };
    if (past.size() > 1) for (int i = 0; i <= n; ++i)
    {
        const double h = past[(size_t) ((double) (past.size() - 1) * i / n)], db = h * 54.0 - 54.0; const float x = box.getX() + step * (float) i; if (h <= 0.004) { bar (x, 0, 0.6f, c.withAlpha (0.45f), 1.4f); continue; }
        const float in = half * 0.93f * (float) h, out = half * 0.93f * (float) heightOf (held (q.mode, q.knobs, db, q.hold, q.lift));
        if (in > out + 1.0f) bar (x, out + 1.0f, in, c.withAlpha (0.24f), 1.5f); bar (x, 0, juce::jmin (in, out), c.withAlpha (0.92f), 2.0f); if (out > in + 0.5f) bar (x, in, out, c.brighter (0.9f).withAlpha (0.95f), 2.0f);
    }
    for (float s : { -1.0f, 1.0f })
    {
        const float y = cy + s * hold, e = cy + s * half; g.setGradientFill (juce::ColourGradient (c.withAlpha (0.42f), 0, y, c.withAlpha (0.08f), 0, e, false)); g.fillRect (juce::Rectangle<float> (box.getX(), juce::jmin (y, e), box.getWidth(), std::abs (e - y))); g.setColour (juce::Colours::white.withAlpha (0.95f)); g.fillRect (juce::Rectangle<float> (box.getX(), y - 0.8f, box.getWidth(), 1.6f));
        juce::Path line, dots; line.startNewSubPath (box.getX(), cy + s * lift); line.lineTo (box.getRight(), cy + s * lift); const float gaps[] { 0.01f, 6.0f }; juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createDashedStroke (dots, line, gaps, 2); g.setColour (juce::Colours::white.withAlpha (0.8f)); g.fillPath (dots);
    }
}
// One lane. l.past: heightOf (how loud this lane was, in dB), sixty times a second, the newest last; l.age, l.hits, l.T, l.light as in every picture of FxLive.h
inline void drawLane (juce::Graphics& g, juce::Rectangle<float> box, juce::Colour c, ss::ui::fxart::Live l, const Look& q)
{
    if (lifts (q.mode)) { drawOtt (g, box, c, l.past, q); return; }
    const double ratio = juce::jmin (20.0, 1.0 / (1.0 - share (q.mode, q.knobs)));
    l.mode = q.mode; l.v = { juce::jlimit (0.0, 1.0, (64.0 * heightOf (q.hold) - 9.0) / 52.0), std::sqrt ((ratio - 1.0) / 19.0), juce::jlimit (0.0, 1.0, (q.gain + makeUp (q.mode, q.knobs)) / 24.0) };   // (as liveValues has them for the Compressor: its plates stand on the HOLD line)
    for (auto& h : l.past) h = std::pow (h, 1.0f / 0.9f); if (l.past.size() < 2) l.past.assign (132, 0.0f); ss::ui::fxart::drawLive (g, box, "Compressor", c, l);
}
}
