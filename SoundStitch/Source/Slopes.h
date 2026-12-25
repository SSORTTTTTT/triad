#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <vector>

// V13: a divider between two bands, as steep as one likes: 6 dB per octave and step, 1 (6 dB) to 16 (96 dB, nearly a wall). The same family of filters as in Triad: odd ones are
// Butterworth, even ones Linkwitz-Riley. Low and high always add up to the sound again, only turned in phase (an all-pass); 4 and 8 are the 24 and 48 dB there were before
namespace ss
{
struct Slope
{
    static constexpr int softest = 1, usual = 4, hardest = 16;
    static int fit (int s) { return juce::jlimit (softest, hardest, s); }
    static int db (int s) { return 6 * s; }
    // how much of a frequency goes to the low / the high side (0..1)
    static double lowShare (int s, double hz, double at) { const double r = std::pow (hz / at, (double) s); return s % 2 ? 1.0 / std::sqrt (1.0 + r * r) : 1.0 / (1.0 + r); }
    static double highShare (int s, double hz, double at) { return lowShare (s, at, hz); }
};
class Divider
{
public:
    Divider (int slope, double hz, double sampleRate)
    {
        const int n = Slope::fit (slope); const double g = std::tan (juce::MathConstants<double>::pi * juce::jlimit (5.0, sampleRate * 0.49, hz) / sampleRate), pi = juce::MathConstants<double>::pi;
        auto pair = [g] (std::vector<Section>& list, double angle) { Section s; s.g = g; s.r2 = 2.0 * std::cos (angle); s.h = 1.0 / (1.0 + s.r2 * g + g * g); list.push_back (s); }; auto single = [g] (std::vector<Section>& list) { Section s; s.g = g / (1.0 + g); s.one = true; list.push_back (s); };
        if (n % 2) { for (int j = 1; j <= n / 2; ++j) { pair (low, j * pi / n); if (j % 2) pair (turn, j * pi / n); } single (low); }
        else { const int k = n / 2; for (int twice = 0; twice < 2; ++twice) for (auto* l : { &low, &turn }) { if (l == &turn && twice) continue; for (int j = 1; j <= k / 2; ++j) pair (*l, k % 2 ? j * pi / k : (2.0 * j - 1.0) * pi / (2.0 * k)); if (k % 2) single (*l); } }
    }
    // b becomes the low part, the high part comes back
    juce::AudioBuffer<float> split (juce::AudioBuffer<float>& b)
    {
        juce::AudioBuffer<float> high (b.getNumChannels(), b.getNumSamples()); for (int c = 0; c < b.getNumChannels(); ++c) { still(); auto* x = b.getWritePointer (c); auto* y = high.getWritePointer (c); for (int i = 0; i < b.getNumSamples(); ++i) { double l = x[i], all = x[i]; for (auto& s : low) l = s.lowpass (l); for (auto& s : turn) all = s.allpass (all); x[i] = (float) l; y[i] = (float) (all - l); } } return high;
    }
    // only turned, as the two parts together would be (for a band this divider doesn't touch)
    void pass (juce::AudioBuffer<float>& b) { for (int c = 0; c < b.getNumChannels(); ++c) { still(); auto* x = b.getWritePointer (c); for (int i = 0; i < b.getNumSamples(); ++i) { double v = x[i]; for (auto& s : turn) v = s.allpass (v); x[i] = (float) v; } } }
private:
    struct Section
    {
        double g = 0, r2 = 0, h = 0, a = 0, b = 0; bool one = false;
        double lowpass (double x) { if (one) { const double v = (x - a) * g, y = v + a; a = y + v; return y; } const double yh = (x - (r2 + g) * a - b) * h, yb = g * yh + a; a = g * yh + yb; const double yl = g * yb + b; b = g * yb + yl; return yl; }
        double allpass (double x) { if (one) { const double v = (x - a) * g, y = v + a; a = y + v; return 2 * y - x; } const double yh = (x - (r2 + g) * a - b) * h, yb = g * yh + a; a = g * yh + yb; const double yl = g * yb + b; b = g * yb + yl; return yl - r2 * yb + yh; }
    };
    void still() { for (auto* l : { &low, &turn }) for (auto& s : *l) s.a = s.b = 0; }
    std::vector<Section> low, turn;
};
}
