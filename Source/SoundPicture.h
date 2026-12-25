#pragma once
#include <juce_core/juce_core.h>
#include <complex>
#include <vector>

// The sound as a line from low to high, the same in the BANDS picture, behind the LFOs' grid and behind Triad Time's
// (0.25.0, one copy; Thomas: "make peaks taller and with the same detailing ... a little bit more definition").
namespace triad::ui
{
// How tall a loudness of 0..1 stands: taller than it was, the quiet parts between the peaks left low (so the peaks stand
// out), easing in towards the top so nothing is cut off.
inline float eased (float v) noexcept { return v <= 0.7f ? juce::jmax (0.0f, v) : 0.7f + 0.3f * (1.0f - std::exp ((0.7f - v) / 0.3f)); }
inline float peakHeight (float loudness) noexcept { return eased (1.6f * loudness - 0.05f); }

class SoundFeed
{
public:
    static constexpr int points = 520;
    const std::vector<float>& line() const noexcept { return now; }   // 0..1 at every point
    double hzAt (double point) const noexcept { return low * std::exp (span * point / (points - 1)); }
    // `bins`: the transform of a windowed stretch of the sound. Each point is the loudest of its stretch of frequencies
    // (between two steps of the transform: a curve through them), in dB over 66 dB with a 2.7 dB/octave tilt.
    void take (const std::vector<std::complex<float>>& bins, float windowSum, double binHz, double lowHz, double highHz)
    {
        low = lowHz; span = std::log (highHz / lowHz);
        const int last = (int) bins.size() / 2 - 1;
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
    void silence() { std::fill (target.begin(), target.end(), 0.0f); }
    // Quick up, slow down (as Sound Stitch moves it). Returns the tallest point.
    float move (double dt)
    {
        const float up = (float) (1.0 - std::exp (-dt * 60.0)), down = (float) (1.0 - std::exp (-dt * 9.0));
        float tallest = 0.0f;
        for (size_t i = 0; i < now.size(); ++i) { const float d = target[i] - now[i]; now[i] += d * (d > 0.0f ? up : down); tallest = juce::jmax (tallest, now[i]); }
        return tallest;
    }
private:
    std::vector<float> now = std::vector<float> ((size_t) points, 0.0f), target = std::vector<float> ((size_t) points, 0.0f);
    double low = 20.0, span = std::log (1000.0);
};
}
