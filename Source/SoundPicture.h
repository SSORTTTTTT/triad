#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <atomic>
#include <complex>
#include <vector>

// The sound as a line from low to high, the same in the BANDS picture, behind the LFOs' grid and behind Triad Time's
// (0.25.0, one copy; Thomas: "make peaks taller and with the same detailing ... a little bit more definition").
namespace triad::ui
{
// How tall a loudness of 0..1 stands: taller than it was, the quiet parts between the peaks left low (so the peaks stand
// out), easing in towards the top so nothing is cut off.
inline float eased (float v) noexcept { return v <= 0.7f ? juce::jmax (0.0f, v) : 0.7f + 0.3f * (1.0f - std::exp ((0.7f - v) / 0.3f)); }
// Two looks (0.26.0, Thomas: "tall waveforms or short waveforms", "the exact wave look that is in the SoundStitch splitter"): tall as
// in 0.25, or short, as 0.24 and Sound Stitch's splitter (FxViews.cpp, SpectrumFeed) draw it.
inline std::atomic<bool>& shortSound() noexcept { static std::atomic<bool> on { false }; return on; }
inline std::atomic<float>& soundFall() noexcept { static std::atomic<float> speed { 9.0f }; return speed; }   // (how fast it falls, 1/s)
inline float peakHeight (float loudness) noexcept { return eased (1.6f * loudness - 0.05f); }

class SoundFeed
{
public:
    static constexpr int points = 519;   // (every second one is one of the splitter's 260: the short line is exactly its line)
    const std::vector<float>& line() const noexcept { return now; }   // 0..1 at every point
    double hzAt (double point) const noexcept { return low * std::exp (span * point / (points - 1)); }
    // `bins`: the transform of a windowed stretch of the sound. Each point is the loudest of its stretch of frequencies
    // (between two steps of the transform: a curve through them), in dB over 66 dB with a 2.7 dB/octave tilt.
    void take (const std::vector<std::complex<float>>& bins, float windowSum, double binHz, double lowHz, double highHz)
    {
        low = lowHz; span = std::log (highHz / lowHz);
        const int last = (int) bins.size() / 2 - 1;
        if (shortSound().load (std::memory_order_relaxed)) { takeShort (bins, windowSum, binHz, last); return; }
        const auto db = [&] (int k) { return 20.0f * std::log10 (std::abs (bins[(size_t) juce::jlimit (1, last, k)]) * 2.0f / windowSum + 1.0e-6f); };
        for (int i = 0; i < points; ++i)
        {
            const double f = hzAt (i - 0.5), x0 = f / binHz, x1 = hzAt (i + 0.5) / binHz;
            float level = -120.0f;
            if (x1 - x0 < 1.5)
            {
                const double x = juce::jlimit (1.0, (double) last - 1.0, (x0 + x1) * 0.5);
                const int k = (int) x;
                const float t = (float) (x - k), a = db (k - 1), b = db (k), c = db (k + 1), d = db (k + 2);
                level = b + 0.5f * t * (c - a + t * (2.0f * a - 5.0f * b + 4.0f * c - d + t * (3.0f * (b - c) + d - a)));
                level = juce::jmin (level, juce::jmax (b, c) + 1.5f);
            }
            else
            {
                float most = 0.0f;
                for (int k = juce::jmax (1, (int) x0); k <= (int) x1 && k <= last; ++k) most = juce::jmax (most, std::norm (bins[(size_t) k]));
                level = 20.0f * std::log10 (std::sqrt (most) * 2.0f / windowSum + 1.0e-6f);
            }
            target[(size_t) i] = peakHeight ((float) juce::jlimit (0.0, 1.0, (level + 2.7 * std::log2 ((f + 1.0) / 1000.0) + 66.0) / 66.0));
        }
        auto before = target[0];
        for (size_t i = 1; i + 1 < target.size(); ++i) { const auto here = target[i]; target[i] = (before + 2.0f * here + target[i + 1]) * 0.25f; before = here; }
    }
    // The splitter's own way: 260 points, each the loudest step of its stretch (or between two of them), the line smoothed across twice.
    void takeShort (const std::vector<std::complex<float>>& bins, float windowSum, double binHz, int last)
    {
        constexpr int n = (points + 1) / 2;
        std::array<float, (size_t) n> now260 {}, before {};
        const auto size = [&] (int k) { return std::abs (bins[(size_t) juce::jlimit (1, last, k)]); };
        for (int i = 0; i < n; ++i)
        {
            const double f0 = low * std::exp (span * (i - 0.5) / (n - 1)), f1 = low * std::exp (span * (i + 0.5) / (n - 1)), x0 = f0 / binHz, x1 = f1 / binHz;
            float v = 0.0f;
            if (x1 - x0 < 1.5) { const double x = juce::jlimit (1.0, last - 1.0, (x0 + x1) * 0.5); const int k = (int) x; v = size (k) + (size (k + 1) - size (k)) * (float) (x - k); }
            else for (int k = juce::jmax (1, (int) x0); k <= (int) x1 && k <= last; ++k) v = juce::jmax (v, size (k));
            now260[(size_t) i] = (float) juce::jlimit (0.0, 1.0, (20.0 * std::log10 (v * 2.0 / windowSum + 1.0e-6) + 2.7 * std::log2 ((f0 + 1.0) / 1000.0) + 66.0) / 66.0);
        }
        for (int pass = 0; pass < 2; ++pass) { before = now260; for (size_t i = 1; i + 1 < now260.size(); ++i) now260[i] = (before[i - 1] + 2.0f * before[i] + before[i + 1]) * 0.25f; }
        constexpr float share = 0.93f / 0.96f;   // (the splitter's highest point is a little lower in the picture)
        for (int i = 0; i < points; ++i) target[(size_t) i] = share * (i % 2 == 0 ? now260[(size_t) i / 2] : 0.5f * (now260[(size_t) i / 2] + now260[(size_t) i / 2 + 1]));
    }
    void silence() { std::fill (target.begin(), target.end(), 0.0f); }
    // Quick up, slow down (as Sound Stitch moves it). Returns the tallest point.
    float move (double dt)
    {
        const float up = (float) (1.0 - std::exp (-dt * 60.0)), down = (float) (1.0 - std::exp (-dt * soundFall().load (std::memory_order_relaxed)));
        float tallest = 0.0f;
        for (size_t i = 0; i < now.size(); ++i) { const float d = target[i] - now[i]; now[i] += d * (d > 0.0f ? up : down); tallest = juce::jmax (tallest, now[i]); }
        return tallest;
    }
private:
    std::vector<float> now = std::vector<float> ((size_t) points, 0.0f), target = std::vector<float> ((size_t) points, 0.0f);
    double low = 20.0, span = std::log (1000.0);
};

// ---- Drawing it ------------------------------------------------------------------------------------------------------------
// On the Mac one long line with hundreds of peaks takes many times as long to draw as the same line in short pieces (every
// row of the picture crosses all of it), so it is drawn in pieces. They meet on whole pixels of the screen: nothing shows.
struct PixelColumns
{
    float origin = 0.0f, scale = 1.0f;   // where x = 0 is on the screen, and how many pixels one unit has
    PixelColumns (juce::Graphics& g, const juce::Component* c)
    {
        scale = juce::jmax (0.1f, g.getInternalContext().getPhysicalPixelScaleFactor());
        if (c == nullptr || c->getWidth() <= 0) return;
        const auto* top = c->getTopLevelComponent();
        const auto area = top->getLocalArea (c, c->getLocalBounds().toFloat());
        const float zoom = area.getWidth() / (float) c->getWidth();   // (the window's size setting)
        if (zoom > 0.01f) origin = area.getX() * scale / zoom;
    }
    float nearest (float x) const noexcept { return (std::round (origin + x * scale) - origin) / scale; }
};
// The sound between `points` and the floor, and the line along them where `inked` (one per point) says so.
inline void drawSoundLine (juce::Graphics& g, const juce::Component* on, const std::vector<juce::Point<float>>& points, const std::vector<char>& inked,
                           float floorY, const juce::ColourGradient& light, juce::Colour ink, float width)
{
    const int n = (int) points.size();
    if (n < 2) return;
    constexpr int every = 26;
    const PixelColumns columns (g, on);
    const auto part = g.getClipBounds().toFloat().expanded (3.0f, 0.0f);
    // Where one piece ends and the next begins: between two points, on a whole pixel.
    const auto border = [&] (int k)
    {
        const auto a = points[(size_t) k - 1], b = points[(size_t) k];
        const float x = juce::jlimit (a.x, juce::jmax (a.x, b.x), columns.nearest (0.5f * (a.x + b.x))), t = b.x > a.x ? (x - a.x) / (b.x - a.x) : 0.5f;
        return juce::Point<float> (x, a.y + (b.y - a.y) * t);
    };
    for (int pass = 0; pass < 2; ++pass)
        for (int from = 0; from < n; from += every)
        {
            const int to = juce::jmin (n, from + every);   // points from .. to - 1
            const auto left = from == 0 ? points.front() : border (from), right = to == n ? points.back() : border (to);
            if (right.x < part.getX() || left.x > part.getRight()) continue;
            juce::Path p;
            if (pass == 0)
            {
                p.startNewSubPath (left.x, floorY); p.lineTo (left);
                for (int i = from; i < to; ++i) p.lineTo (points[(size_t) i]);
                p.lineTo (right); p.lineTo (right.x, floorY); p.closeSubPath();
                g.setGradientFill (light); g.fillPath (p);
                continue;
            }
            bool down = from > 0 && inked[(size_t) from - 1] != 0 && inked[(size_t) from] != 0;
            if (down) p.startNewSubPath (left);
            for (int i = from; i < to; ++i)
            {
                if (inked[(size_t) i] == 0) { down = false; continue; }
                if (down) p.lineTo (points[(size_t) i]); else p.startNewSubPath (points[(size_t) i]);
                down = true;
            }
            if (down && to < n && inked[(size_t) to] != 0) p.lineTo (right);
            if (! p.isEmpty()) { g.setColour (ink); g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::beveled, juce::PathStrokeType::butt)); }
        }
}
}
