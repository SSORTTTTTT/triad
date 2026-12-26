#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <juce_audio_basics/juce_audio_basics.h>
// V15: how loud the lows, the mids and the highs come out right now, eight places from 45 Hz to 11 kHz (the light under the Filter's line follows them). Two band-passes one after the other for each,
// both sides added together. Runs on the audio thread: nothing is allocated, nothing waits.
namespace ss
{
class Tones
{
public:
    static constexpr int count = 8;
    static float hertz (int i) { static constexpr float f[count] { 45, 100, 220, 480, 1050, 2300, 5000, 11000 }; return f[(size_t) juce::jlimit (0, count - 1, i)]; }
    void process (const juce::AudioBuffer<float>& b, int n, double rate) noexcept
    {
        if (n <= 0 || b.getNumChannels() < 1 || rate < 1000.0) return;
        if (std::abs (rate - sr) > 0.5) { sr = rate; for (int i = 0; i < count; ++i) { g[i] = (float) std::tan (juce::MathConstants<double>::pi * juce::jmin (0.42, hertz (i) / sr)); a[i] = 1.0f / (1.0f + g[i] * (g[i] + k)); } for (auto& s : z) for (auto& q : s) q.fill (0.0f); }
        const float* l = b.getReadPointer (0); const float* r = b.getReadPointer (b.getNumChannels() > 1 ? 1 : 0); std::array<float, count> top {};
        for (int s = 0; s < n; ++s)
        {
            const float in = 0.5f * (l[s] + r[s]);
            for (int i = 0; i < count; ++i) { float x = in; for (int q = 0; q < 2; ++q) { auto& c1 = z[(size_t) q][0][(size_t) i]; auto& c2 = z[(size_t) q][1][(size_t) i]; const float v1 = a[i] * (c1 + g[i] * (x - c2)), v2 = c2 + g[i] * v1; c1 = 2.0f * v1 - c1; c2 = 2.0f * v2 - c2; x = k * v1; } top[(size_t) i] = juce::jmax (top[(size_t) i], std::abs (x)); }
        }
        for (int i = 0; i < count; ++i) { const float was = now[(size_t) i].load (std::memory_order_relaxed) * (float) std::exp (-(3.4 + 0.9 * i) * n / sr); const float v = juce::jmax (top[(size_t) i], was); now[(size_t) i].store (std::isfinite (v) && v > 1.0e-6f ? v : 0.0f, std::memory_order_relaxed); }   // the lows fall more slowly than the highs
        for (auto& s : z) for (auto& q : s) for (auto& v : q) if (! std::isfinite (v) || std::abs (v) < 1.0e-15f) v = 0.0f;
    }
    float get (int i) const noexcept { return now[(size_t) juce::jlimit (0, count - 1, i)].load (std::memory_order_relaxed); }
    // 0..1 for the picture: every step of decibels is the same step up; highs are softer than lows in any sound, so they are lifted (2.2 dB an octave from 100 Hz, 14 at most)
    static double height (int i, double level) { const double lift = juce::jlimit (0.0, 14.0, 2.2 * std::log2 (hertz (i) / 100.0)); return level < 1.0e-5 ? 0.0 : juce::jlimit (0.0, 1.0, (20.0 * std::log10 (level) + lift + 36.0) / 33.0); }
private:
    static constexpr float k = 0.8f;   // (1 / Q)
    double sr = 0.0; float g[count] {}, a[count] {}; std::array<std::array<std::array<float, count>, 2>, 2> z {}; std::array<std::atomic<float>, count> now {};
};
}
