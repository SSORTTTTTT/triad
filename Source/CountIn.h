#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <cmath>
#include <vector>

// One bar counted in before a band's movement is drawn (0.28.0; Thomas's 710, "genuinely perfect"): a click on every beat at the song's tempo, from the song's next bar line on; when the next
// bar begins, it goes. When the song stands still it counts by itself. The clicks are played by the audio thread, on the sample, as late as the music itself comes out of Triad.
namespace triad
{
// The six sounds (727 to 732), made here: sines and noise, 0.05 to 0.3 seconds.
namespace clicks
{
inline constexpr const char* names[] { "Wood", "Click", "Classic", "Rim", "Soft", "Shaker" }; inline constexpr int count = 6, standard = 4;   // Soft
inline std::vector<float> make (int sound, bool first, double rate)
{
    constexpr double sr = 44100.0, tau = juce::MathConstants<double>::twoPi; static constexpr double seconds[] { 0.16, 0.05, 0.14, 0.12, 0.30, 0.14 }; const int n = (int) (sr * seconds[sound]); std::vector<double> s ((size_t) n), noise ((size_t) n); juce::Random r (5 + sound * 2 + (first ? 1 : 0));
    for (auto& v : noise) v = std::sqrt (-2.0 * std::log (juce::jmax (1.0e-12, r.nextDouble()))) * std::cos (tau * r.nextDouble()); const auto sharper = [&noise] { double was = 0; for (auto& v : noise) { const double now = v; v = now - was; was = now; } };
    const auto env = [] (double x, double d, double a = 0.0004) { return std::exp (-x / d) * juce::jmin (1.0, x / a); }; if (sound == 1 || sound == 3) sharper(); if (sound == 5) { sharper(); sharper(); }
    double low = 0; const double soft = 1.0 - std::exp (-tau * 9000.0 / sr);
    for (int i = 0; i < n; ++i)
    {
        const double x = i / sr, z = noise[(size_t) i]; double v = 0;
        if (sound == 0) { const double f = first ? 1480 : 1080; v = std::sin (tau * f * x) * env (x, 0.024) + 0.45 * std::sin (tau * f * 2.57 * x) * env (x, 0.010) + 0.18 * z * env (x, 0.0022); }
        else if (sound == 1) v = std::sin (tau * (first ? 3400 : 2500) * x) * env (x, 0.0032, 0.0002) + 0.5 * z * env (x, 0.0012, 0.0001);
        else if (sound == 2) { const double f = first ? 1760 : 1318.5; v = (std::sin (tau * f * x) + 0.12 * std::sin (2 * tau * f * x)) * juce::jmin (1.0, x / 0.0015) * (x < 0.045 ? 1.0 : std::exp (-(x - 0.045) / 0.012)); }
        else if (sound == 3) { const double k = first ? 1.18 : 1.0; v = 0.8 * std::sin (tau * 520 * k * x) * env (x, 0.016) + 0.8 * std::sin (tau * 1720 * k * x) * env (x, 0.010) + 0.35 * std::sin (tau * 2650 * k * x) * env (x, 0.007) + 0.30 * z * env (x, 0.005); }
        else if (sound == 4) { const double f = first ? 587.3 : 440; v = std::sin (tau * (f * x + 18.0 * (1.0 - std::exp (-x / 0.008)) * 0.02)) * env (x, 0.060, 0.003) + 0.10 * std::sin (2 * tau * f * x) * env (x, 0.025, 0.003); }
        else { low += soft * (z - low); v = low * juce::jmin (1.0, std::pow (x / 0.007, 1.5)) * std::exp (-juce::jmax (0.0, x - 0.007) / (first ? 0.034 : 0.022)); }
        s[(size_t) i] = v;
    }
    // All about equally loud, the first of the bar a little louder.
    double most = 1.0e-9; for (double v : s) most = juce::jmax (most, std::abs (v)); const int w = (int) (0.05 * sr); double sum = 0, best = 0; for (int i = 0; i < n; ++i) { sum += s[(size_t) i] * s[(size_t) i]; if (i >= w) sum -= s[(size_t) (i - w)] * s[(size_t) (i - w)]; best = juce::jmax (best, sum / w); }
    const double gain = juce::jmin (0.80, 0.105 / (std::sqrt (juce::jmax (1.0e-12, best)) / most)) / most * (first ? 1.0 : 0.78); const int m = juce::jmax (1, (int) (n * rate / sr)); std::vector<float> out ((size_t) m);
    for (int i = 0; i < m; ++i) { const double at = i * sr / rate; const int a = juce::jmin (n - 1, (int) at), b = juce::jmin (n - 1, a + 1); out[(size_t) i] = (float) (gain * (s[(size_t) a] + (s[(size_t) b] - s[(size_t) a]) * (at - a))); } return out;
}
}

class CountIn
{
public:
    enum State { off = 0, waiting, counting, gone };           // waiting: for the song's next bar line; gone: the bar has been counted, now it goes
    // Message thread.
    void start (int sound) { which.store (juce::jlimit (0, clicks::count - 1, sound)); asked.fetch_add (1); state.store (waiting); beat.store (-1); }
    void stop() { stopped.fetch_add (1); state.store (off); beat.store (-1); }
    void hear (int sound) { which.store (juce::jlimit (0, clicks::count - 1, sound)); heard.fetch_add (1); }   // one click, to choose by
    State getState() const noexcept { return (State) state.load(); }
    int getBeat() const noexcept { return beat.load(); }       // the one that sounds now: 0, 1 ...; -1: not yet
    double getSinceBeat() const noexcept { return since.load(); }   // how many beats ago it was
    double getGoneAt() const noexcept { return goneAt.load(); }   // where the song was when it went (in quarter notes)
    juce::uint32 getBlocks() const noexcept { return blocks.load(); }   // goes up as long as audio runs
    static int beatsIn (double beatsPerBar) { return juce::jlimit (1, 16, (int) std::ceil (beatsPerBar - 1.0e-6)); }
    void prepare (double sampleRate) { rate = sampleRate; for (int s = 0; s < clicks::count; ++s) for (int f = 0; f < 2; ++f) sounds[s][f] = clicks::make (s, f == 1, sampleRate); for (auto& v : voices) v = {}; }   // (nothing plays then)

    // The audio thread. ppq: where the song is at the block's first sample; late: how many samples later the music comes out.
    void process (juce::AudioBuffer<float>& audio, bool playing, double ppq, double bpm, double beatsPerBar, int late, bool silent)
    {
        blocks.fetch_add (1, std::memory_order_relaxed); const int n = audio.getNumSamples(); const double each = bpm / 60.0 / rate;
        if (const int a = asked.load(); a != asks) { asks = a; mine = waiting; done = 0; own = 0.0; wasPlaying = playing; lastBeat = -1.0; } if (const int s = stopped.load(); s != stops) { stops = s; if (state.load() == off) { mine = off; for (auto& v : voices) v.at = -1; } }
        if (const int h = heard.load(); h != hears) { hears = h; say (0, true); }
        if (mine == waiting || mine == counting)
        {
            if (playing != wasPlaying) { wasPlaying = playing; mine = waiting; done = 0; own = 0.0; lastBeat = -1.0; beat.store (-1); state.store (waiting); }   // (started or stopped meanwhile: from the beginning)
            const double bar = juce::jmax (0.25, beatsPerBar), start = playing ? ppq : own; const int need = beatsIn (bar);
            for (int i = 0; i < n; ++i)
            {
                // Where in the bar this sample is: a beat begins where that passes a whole number, or falls back (the next bar, or a loop that begins again).
                const double at = start + i * each, in = at - std::floor (at / bar + 1.0e-9) * bar; const bool begins = lastBeat < 0.0 ? in < each * 0.75 : std::floor (in + 1.0e-7) > std::floor (lastBeat + 1.0e-7) || in < lastBeat - 1.0e-4, first = begins && in < 0.5;
                lastBeat = juce::jmax (0.0, in); if (! begins) continue;
                if (mine == waiting) { if (! first) continue; mine = counting; done = 0; state.store (counting); }
                if (done >= need || (first && done > 0)) { mine = gone; goneAt.store (at); since.store (0.0); state.store (gone); break; }
                if (! silent) say (i + late, done == 0); beat.store (done++); beatAt = at;
            }
            if (mine == counting) since.store (juce::jmax (0.0, start + n * each - beatAt)); own += n * each;
        }
        for (auto& v : voices) if (v.at >= 0)
        {
            const auto& s = sounds[v.sound][v.first ? 1 : 0]; int from = juce::jmin (n, v.wait); v.wait -= from; const int m = juce::jmin (n - from, (int) s.size() - v.at);
            if (! silent && m > 0) for (int ch = 0; ch < juce::jmin (2, audio.getNumChannels()); ++ch) audio.addFrom (ch, from, s.data() + v.at, m); if (m > 0) v.at += m; if (v.at >= (int) s.size()) v.at = -1;
        }
    }
private:
    void say (int wait, bool first) { auto* to = &voices[0]; for (auto& v : voices) if (v.at < 0) { to = &v; break; } *to = { which.load(), first, 0, wait }; }
    struct Voice { int sound = 0; bool first = false; int at = -1, wait = 0; };
    std::vector<float> sounds[clicks::count][2]; Voice voices[8]; double rate = 48000.0;
    std::atomic<int> which { clicks::standard }, asked { 0 }, stopped { 0 }, heard { 0 }, state { off }, beat { -1 }; std::atomic<double> since { 0.0 }, goneAt { 0.0 }; std::atomic<juce::uint32> blocks { 0 };
    int asks = 0, stops = 0, hears = 0, mine = off, done = 0; double own = 0.0, lastBeat = -1.0, beatAt = 0.0; bool wasPlaying = false;   // (the audio thread's)
};
}
