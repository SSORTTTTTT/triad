#pragma once
#include "StitchWidgets.h"
#include "WasClick.h"

namespace triad::stitch
{
// The types' names on the top line, over the middle of the picture (0.27.0, his pick 580: "It's like framing a picture"): the chosen one large, those beside it small, and they
// turn from one to the next. The arrows, the names beside it and the wheel turn it; a click on the chosen one shows them all.
class TurningNames final : public juce::Component, private juce::Timer
{
public:
    explicit TurningNames (const juce::String& hint = "Another type") { setHint (*this, hint); }
    ~TurningNames() override { stopTimer(); }
    std::function<void (int)> onChoose; std::function<void()> onAll; juce::Colour colour;
    // How large the chosen name is, how large where it is long, and those beside it. slim (0.28.0, 714 and 739): fine arrows, the names nearer.
    void setSizes (float chosenOne, float longOne, float beside, bool slim_) { large = chosenOne; lower = longOne; little = beside; slim = slim_; repaint(); }
    // None of them is chosen (714: a wave of one's own; the Multiband: each lane its own): this stands in the middle, quietly, and the arrows go to the first and to the last, or on from the one that was chosen last.
    void rest (const juce::StringArray& n, const juce::String& title, int from = -1) { if (resting && names == n && idle == title && lastOne == from) return; names = n; idle = title; lastOne = from; resting = true; leaving = -1; at = target = 0.0; stopTimer(); repaint(); }
    bool isResting() const { return resting; }
    void set (const juce::StringArray& n, int chosen)
    {
        const bool was = resting; resting = false; chosen = juce::jlimit (0, juce::jmax (0, n.size() - 1), chosen); if (n != names || was) { names = n; at = target = chosen; stopTimer(); } else if (turned (target) != chosen) { target += nearest (chosen - target); wake(); } repaint();
    }
    int chosen() const { return resting ? -1 : turned (target); }
    const juce::StringArray& all() const { return names; }
    void turn (int way) { const int n = names.size(); if (n < 1 || (n < 2 && ! resting)) return; if (resting) { resting = false; target = beside (way); at = target - way; leaving = n > 2 ? turned (at) : -1; wake(); if (onChoose) onChoose (turned (target)); return; } if (n == 2 && ! juce::isPositiveAndBelow (chosen() + way, 2)) return; target += way; wake(); if (onChoose) onChoose (turned (target)); }
    void paint (juce::Graphics& g) override
    {
        const int n = names.size(); const float half = (float) getWidth() * 0.5f, cx = half, y = (float) getHeight() * 0.5f; const auto white = paper();
        if (resting)
        {
            g.setColour (white.withAlpha (0.60f)); g.setFont (light (large)); g.drawText (idle, getLocalBounds(), juce::Justification::centred, false); const auto f = light (little);
            if (n > 0) for (int d : { -1, 1 }) { const auto& name = names[beside (d)]; if (n == 1 && d < 0) continue; g.setColour (white.withAlpha (over >= 0 && over == beside (d) ? 0.85f : 0.5f)); g.setFont (f); g.drawText (name, juce::Rectangle<float> (juce::jmin (restStep(), 2.0f * (half - 30.0f - restStep())), 2.0f * y).withCentre ({ cx + (float) d * restStep(), y }), juce::Justification::centred, true); }
        }
        else for (int i = 0; i < n; ++i)
        {
            const double d = n == 2 ? i - at : nearest (i - at); if (std::abs (d) > 1.95) continue; const float near = std::exp (-(float) (d * d) * 2.4f), size = little + (big (i) - little) * near; const auto font = light (size); const auto& name = i == leaving ? idle : names[i]; const float w = juce::GlyphArrangement::getStringWidth (font, name), x = cx + (float) d * step(), edge = half - (slim ? 20.0f : 26.0f);
            const float inside = juce::jlimit (0.0f, 1.0f, (edge - std::abs (x - cx) + w * 0.5f) / juce::jmax (1.0f, w)), over_ = over == i && near < 0.5f ? 0.35f : 0.0f; const auto base = white.withAlpha (0.5f + over_).interpolatedWith (colour, juce::jlimit (0.0f, 1.0f, near * 1.25f - 0.2f)); if (inside <= 0.02f) continue;
            const float side = d < 0 ? -1.0f : 1.0f; juce::ColourGradient fade (base, x - side * w * 0.5f, y, base.withMultipliedAlpha (inside > 0.98f ? 1.0f : 0.0f), cx + side * edge, y, false); juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (juce::Rectangle<float> (cx - edge, 0.0f, 2.0f * edge, 2.0f * y).toNearestInt()); if (inside > 0.98f) g.setColour (base); else g.setGradientFill (fade);
            g.setFont (font); g.drawText (name, juce::Rectangle<float> (w + 8.0f, 2.0f * y).withCentre ({ x, y }), juce::Justification::centred, false);
        }
        if (n > 1 || (resting && n > 0)) for (int d : { -1, 1 })
        {
            const bool end = ! resting && n == 2 && ! juce::isPositiveAndBelow (chosen() + d, 2), lit = over == -2 - (d > 0); const float f = (float) d, x = cx + (half - (slim ? 6.0f : 8.0f)) * f, w = slim ? 2.6f : 3.4f, h = slim ? 5.4f : 7.0f; juce::Path p; p.startNewSubPath (x - w * f, y - h); p.lineTo (x + w * f, y); p.lineTo (x - w * f, y + h);
            g.setColour (white.withAlpha (end ? 0.18f : lit ? 1.0f : 0.7f)); g.strokePath (p, juce::PathStrokeType (slim ? (lit ? 2.2f : 1.7f) : 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
    void mouseMove (const juce::MouseEvent& e) override { const int o = under (e.position); if (o != over) { over = o; repaint(); } setMouseCursor (o != -1 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (! ::triad::wasClick (e)) return; const int o = under (e.position); if (o == -1) return; if (o < -1) turn (o == -2 ? -1 : 1); else if (resting && o < names.size()) turn (o == beside (1) ? 1 : -1); else if (o >= names.size() || o == chosen()) { if (onAll) onAll(); } else { target += names.size() == 2 ? o - target : nearest (o - target); wake(); if (onChoose) onChoose (o); } }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { const float d = std::abs (w.deltaY) > std::abs (w.deltaX) ? -w.deltaY : w.deltaX; if (w.isInertial) return; rolled += d; if (std::abs (rolled) > 0.09f) { turn (rolled > 0 ? 1 : -1); rolled = 0.0f; } }
private:
    int beside (int way) const { const int n = juce::jmax (1, names.size()); return lastOne < 0 ? (way > 0 ? 0 : n - 1) : (lastOne + way + n) % n; }   // (while none is chosen)
    int turned (double v) const { const int n = juce::jmax (1, names.size()); return ((juce::roundToInt (v) % n) + n) % n; }
    double nearest (double d) const { const double n = juce::jmax (1, names.size()); return d - n * std::round (d / n); }
    float big (int i) const { return juce::GlyphArrangement::getStringWidth (light (large), names[i]) > (float) getWidth() - (slim ? 0.56f * (float) getWidth() : 200.0f) ? lower : large; }
    float restStep() const { return juce::jmin ((float) getWidth() * 0.5f - 60.0f, juce::jmax (((float) getWidth() * 0.5f - 24.0f) * 0.74f, 0.5f * juce::GlyphArrangement::getStringWidth (light (large), idle) + 60.0f)); }
    float step() const { const int n = names.size(), c = chosen(); const float mine = juce::GlyphArrangement::getStringWidth (light (big (c)), names[c]); float s = slim ? ((float) getWidth() * 0.5f - 24.0f) * 0.74f : (float) getWidth() * 0.31f; for (int d : { -1, 1 }) s = juce::jmax (s, mine * 0.5f + (slim ? 16.0f : 26.0f) + 0.5f * juce::GlyphArrangement::getStringWidth (light (little), names[(c + d + n) % n])); return s; }
    // Which name is there; -2 and -3: the arrows; -1: nothing.
    int under (juce::Point<float> p) const { const float half = (float) getWidth() * 0.5f; if (resting) { const int n = names.size(); if (p.x < 24.0f) return n > 0 ? -2 : -1; if (p.x > 2.0f * half - 24.0f) return n > 0 ? -3 : -1; const float d = p.x - half; if (std::abs (d) < 0.5f * restStep()) return n; return n == 0 || (n == 1 && d < 0) ? -1 : beside (d > 0 ? 1 : -1); } if (names.size() < 2) return names.size() == 1 && std::abs (p.x - half) < 60.0f ? 0 : -1; if (p.x < 24.0f) return -2; if (p.x > 2.0f * half - 24.0f) return -3; const double d = (p.x - half) / step(); const int r = juce::roundToInt (d); if (names.size() == 2 && ! juce::isPositiveAndBelow (chosen() + r, 2)) return -1; const int i = turned (target + r); return std::abs (p.x - half - (float) r * step()) < 0.5f * juce::GlyphArrangement::getStringWidth (light (r == 0 ? big (i) : little), names[i]) + 12.0f ? i : -1; }
    void wake() { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); }
    void timerCallback() override { const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.05, (now - last) * 0.001); last = now; at += (target - at) * (1.0 - std::exp (-dt * 13.0)); if (std::abs (target - at) < 0.002) { at = target = turned (target); leaving = -1; stopTimer(); } repaint(); }
    juce::StringArray names; double at = 0.0, target = 0.0, last = 0.0; int over = -1, leaving = -1, lastOne = -1; float rolled = 0.0f, large = 25.0f, lower = 20.0f, little = 15.0f; juce::String idle; bool resting = false, slim = false;   // leaving: whose place the title has on its way out
};
}
