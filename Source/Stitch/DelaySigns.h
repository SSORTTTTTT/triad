#pragma once
#include "StitchBridge.h"
// The Delay's small pictures out of squares (Sound Stitch V20, 31 December 2026), as they stand in SoundStitch/Source/Panels.cpp; that file is a whole page of Sound Stitch and is not in Triad, so these six are written out here.
namespace triad::stitch::squares
{
inline void drawPageSign (juce::Graphics& g, juce::Rectangle<float> r, int i, juce::Colour ink, double t)
{
    const float cy = r.getCentreY(), x = r.getX() + 2.0f; const auto rnd = [] (int n) { const double q = std::sin (n * 12.9898 + 4.1) * 43758.5453; return (float) (q - std::floor (q)); };
    if (i == 0)   // Echo (1872): one after the other the bars bloop up, to the right, and blink away to the right
    {
        const float u = 2.9f, a[] { 1.0f, .76f, .56f, .40f }; static const int cols[] { 2, 2, 1, 1 }, high[] { 8, 6, 4, 2 }, from[] { 0, 3, 6, 8 }; const int f = t < 0 ? -1 : (int) (std::fmod (t, 2.75) * 12.0);
        for (int k = 0; k < 4; ++k)
        {
            const int on = f < 0 ? 9 : f - 2 * k; if (on < 0) continue; const int rows = on == 0 ? 2 : on == 1 ? juce::jmax (2, high[k] - 2) : high[k], late = f < 0 ? -1 : on - 20; if (late > 5) continue; float al = juce::jmin (1.0f, a[k] + (f >= 0 && on == 2 ? 0.25f : 0.0f)), dx = 0.3f; if (late >= 0) { dx += (float) (late / 2) * u; al *= late % 2 ? 0.22f : 1.0f - 0.16f * (float) late; }
            g.setColour (ink.withMultipliedAlpha (al)); for (int c = 0; c < cols[k]; ++c) for (int q = 0; q < rows; ++q) g.fillRect (x + dx + (float) (from[k] + c) * u, cy + ((float) q - 0.5f * (float) rows) * u + 0.3f, 2.35f, 2.35f);
        }
        return;
    }
    const float T = t < 0 ? 0.0f : (float) std::fmod (t, 3600.0); const double tau = juce::MathConstants<double>::twoPi;
    // Sound (1867): a worn wave loads, block by block, and turns into a field of squares that two waves run through; and back
    const float u = 2.0f; const int f = t < 0 ? 0 : (int) (T * 12.0f); const float Q = (float) f / 12.0f, c = std::fmod (Q, 5.0f); const float e = t < 0 ? 0.0f : c < 1.4f ? 0.0f : c < 2.4f ? c - 1.4f : c < 4.0f ? 1.0f : 5.0f - c;
    std::vector<juce::Point<float>> w; { int before = 0; for (int i = 0; i < 11; ++i) { const int j = juce::roundToInt (-4.4f * std::sin ((float) tau * (float) i / 10.0f)); for (int k = juce::jmin (j, i ? before : j); k <= juce::jmax (j, i ? before : j); ++k) w.push_back ({ x + 2.2f + (float) i * u, cy + (float) k * u }); before = j; } }
    const float tear = t < 0 ? 2.0f : std::fmod (Q * 9.0f, 13.0f) - 6.0f; const auto sq = [&] (float X, float Y, float d, float al) { if (al < 0.02f || d < 0.2f) return; g.setColour (ink.withMultipliedAlpha (juce::jmin (1.0f, al))); g.fillRect (X - d * 0.5f, Y - d * 0.5f, d, d); };
    const auto worn = [&] (juce::Point<float> q, float much, float al) { const float dx = std::abs ((q.y - cy) / u - tear) < 1.2f ? 1.6f * u * much : 0.0f; sq (q.x - 1.4f * u + dx, q.y, u, 0.24f * al * much); sq (q.x + 1.4f * u + dx, q.y, u, 0.38f * al * much); sq (q.x + dx, q.y, u, al); };
    const auto field = [&] (int i, int j, float& X, float& Y, float& d, float& al) { const float q = juce::jlimit (0.0f, 1.0f, 0.5f + 0.34f * std::sin (1.15f * (float) i - 4.2f * Q) + 0.34f * std::sin (1.25f * (float) j + 0.55f * (float) i + 3.0f * Q)); X = x + 1.8f + 4.1f * (float) i; Y = cy - 10.2f + 4.1f * (float) j; d = 0.8f + 3.0f * q; al = 0.25f + 0.75f * q; };
    const auto shows = [&] (float X, float Y) { const int i = juce::jlimit (0, 6, (int) ((X - x) / 4.1f)), j = juce::jlimit (0, 5, (int) ((Y - cy + 12.2f) / 4.1f)); return rnd (i * 13 + j * 29 + 5) < e; };
    for (auto& q : w) if (! shows (q.x, q.y)) worn (q, 1.0f, 1.0f); for (int i = 0; i < 7; ++i) for (int j = 0; j < 6; ++j) { float X, Y, d, al; field (i, j, X, Y, d, al); if (shows (X, Y)) { const float fresh = juce::jlimit (0.0f, 1.0f, (e - rnd (i * 13 + j * 29 + 5)) * 6.0f); sq (X, Y, e < 1.0f && fresh < 1.0f ? 3.9f : d, e < 1.0f && fresh < 1.0f ? 1.0f : al); } }
}
inline void drawPitchSign (juce::Graphics& g, juce::Rectangle<float> r, float on, float far, juce::Colour rest, juce::Colour lit, double t)
{
    const auto c = r.getCentre(); constexpr int many = 7; const float s = 5.5f, dx = 7.4f, q = juce::jlimit (0.0f, 1.0f, on), slope = -5.6f * q * (far < 0 ? -1.0f : 1.0f) * std::pow (juce::jmin (1.0f, std::abs (far)), 0.72f); const int at = t < 0 ? -1 : (int) std::fmod (t * 10.0, 16.0);
    for (int i = 0; i < many; ++i)
    {
        const float k = (float) i - 3.0f, base = 1.0f - 0.115f * (float) i; const int gone = at - i; float al = base * (t < 0 ? 1.0f : 0.70f), white = 0.0f; if (t >= 0) { if (gone == 0) { al = 1.0f; white = 0.6f; } else if (gone == 1) { al = juce::jmax (al, 0.85f); white = 0.2f; } else if (gone >= 5 && gone <= 8) al *= gone % 2 ? 0.18f : 0.55f; }   // (it lights up, then it blinks away)
        g.setColour (rest.interpolatedWith (lit, q).interpolatedWith (juce::Colours::white, white * q).withMultipliedAlpha (al)); g.fillRect (c.x + k * dx - s * 0.5f, c.y + std::round (k * slope * 2.0f) * 0.5f - s * 0.5f, s, s);
    }
}
inline void drawDirtSign (juce::Graphics& g, juce::Rectangle<float> r, int k, juce::Colour ink, double)
{
    const auto c = r.getCentre(); const float tau = juce::MathConstants<float>::twoPi; const auto rnd = [] (int n) { const double q = std::sin (n * 12.9898 + 4.1) * 43758.5453; return (float) (q - std::floor (q)); };
    const float u = 2.5f; const int n = 14; int before = 0; const auto px = [&] (int i, int j, float al) { g.setColour (ink.withMultipliedAlpha (al)); g.fillRect (c.x + ((float) i - 7.0f) * u, c.y + ((float) j - 0.5f) * u, u * 0.94f, u * 0.94f); };
    for (int i = 0; i < n; ++i) { const float s = std::sin (tau * ((float) i + 0.5f) / (float) n); int j = juce::roundToInt (-4.0f * s); if (k == 2) j = s > 0 ? -4 : 4; if (k == 1) j += juce::roundToInt (2.6f * (rnd (i * 3 + 1) - 0.5f)); if (k == 2) { for (int q = 0; q <= 4; ++q) px (i, s > 0 ? -q : q, q == 4 ? 1.0f : 0.34f); } else { for (int q = juce::jmin (j, i && k == 0 ? before : j); q <= juce::jmax (j, i && k == 0 ? before : j); ++q) px (i, q, 1.0f); if (k == 1) { px (i, j + (rnd (i + 60) > 0.5f ? 1 : -1), 0.75f); if (rnd (i * 5) > 0.45f) px (i, j + (rnd (i + 90) > 0.5f ? 3 : -3), 0.45f); } } before = j; }
}
inline void drawPlaceSign (juce::Graphics& g, juce::Rectangle<float> r, int k, juce::Colour ink, double)
{
    const auto c = r.getCentre(); const float h[] { 20, 14, 9 }; const auto grains = [&] (float x, float y, float z) { static const float d[][3] { { -3.4f, -3.2f, 2.8f }, { 2.6f, -3.8f, 2.1f }, { -0.4f, 1.0f, 3.2f }, { 4.0f, 2.4f, 2.0f }, { -4.2f, 3.9f, 2.0f } }; for (auto& q : d) g.fillRect (x + q[0] * z - q[2] * 0.5f, y + q[1] * z - q[2] * 0.5f, q[2], q[2]); };
    if (k == 0) { g.setColour (ink); grains (c.x - 15.0f, c.y, 1.15f); for (int i = 0; i < 3; ++i) { g.setColour (ink.withMultipliedAlpha (1.0f - 0.26f * (float) i)); g.fillRoundedRectangle (c.x - 2.0f + 8.0f * (float) i, c.y - h[i] * 0.5f, 4.0f, h[i], 2.0f); } return; }
    for (int i = 0; i < 3; ++i) { const float x = c.x - 17.0f + 15.0f * (float) i; g.setColour (ink.withMultipliedAlpha (1.0f - 0.24f * (float) i)); g.fillRoundedRectangle (x, c.y - h[i] * 0.5f, 4.0f, h[i], 2.0f); static const float d[][2] { { 7.2f, -5.0f }, { 8.6f, 1.0f }, { 6.8f, 5.6f }, { 10.2f, -2.2f } }; for (int q = 0; q < 4; ++q) g.fillRect (x + d[q][0] - 1.1f, c.y + d[q][1] * h[i] / 16.0f - 1.1f, 2.2f, 2.2f); }
}
inline void pixelNumber (juce::Graphics& g, int k, juce::Point<float> centre, float u) { static const char* const d[] { "010110010010111", "111001111100111", "111001011001111" }; for (int i = 0; i < 15; ++i) if (d[juce::jlimit (0, 2, k)][i] == '1') g.fillRect (centre.x + ((float) (i % 3) - 1.5f) * u, centre.y + ((float) (i / 3) - 2.5f) * u, u * 0.96f, u * 0.96f); }
inline void drawTapeHead (juce::Graphics& g, juce::Rectangle<float> r, int k, bool on, bool over, juce::Colour colour, float hit, double T)
{
    // 1868: a reel as an old game draws it, out of squares; it turns in steps while it is on; its number before it
    const auto lit = colour.brighter (0.4f), W = paper(); const float cy = r.getCentreY(), R = r.getRight(), tau = juce::MathConstants<float>::twoPi, cx = R - 32.0f, u = 3.5f, a = on ? (float) std::floor (std::fmod (T * 0.75, 1.0) * 24.0) / 24.0f * tau : 0.35f; constexpr int size = 6; const float out = (float) size + 0.35f; juce::Point<int> holes[3]; for (int q = 0; q < 3; ++q) { const float b = a + tau * (float) q / 3.0f; holes[q] = { juce::roundToInt (3.5f * std::cos (b)), juce::roundToInt (3.5f * std::sin (b)) }; }
    for (int i = -size; i <= size; ++i) for (int j = -size; j <= size; ++j)
    {
        const float q = std::sqrt ((float) (i * i + j * j)); if (q > out || (i == 0 && j == 0)) continue; bool open = false; for (auto& h : holes) open = open || (std::abs (i - h.x) <= 1 && std::abs (j - h.y) <= 1); if (open) continue; const bool rim = q > out - 1.15f;
        g.setColour (on ? (rim ? lit : colour.interpolatedWith (lit, 0.25f)).interpolatedWith (juce::Colours::white, (rim ? 0.85f : 0.45f) * hit).withMultipliedAlpha (rim ? 1.0f : 0.66f + 0.34f * hit) : W.withAlpha ((rim ? 0.36f : 0.12f) + (over ? 0.20f : 0.0f))); g.fillRect (cx + ((float) i - 0.5f) * u, cy + ((float) j - 0.5f) * u, u * 0.93f, u * 0.93f);
    }
    g.setColour (on ? juce::Colours::white.withAlpha (0.80f + 0.20f * hit) : W.withAlpha (over ? 0.62f : 0.36f)); pixelNumber (g, k, { R - 71.0f, cy }, 5.0f);
}
}
