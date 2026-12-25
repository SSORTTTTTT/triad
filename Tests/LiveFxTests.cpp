// The live effects against Sound Stitch's own, on the same sound; any block sizes; knobs moved while playing; no
// allocation while playing.
#include "Effects.h"
#include "../Source/Stitch/LiveFx.h"
#include <iostream>
#include <atomic>
#include <cstdlib>
#include <new>
static std::atomic<int> allocations { 0 };
static thread_local bool counting = false;
void* operator new (std::size_t n) { if (counting) ++allocations; if (auto* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
namespace
{
int failures = 0;
void check (bool ok, const juce::String& what) { if (! ok) { ++failures; std::cout << "FAIL: " << what << std::endl; } }
constexpr double sr = 48000.0;
juce::AudioBuffer<float> music (int n)
{
    juce::AudioBuffer<float> b (2, n); juce::Random r (5);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr; const float hit = (float) std::exp (-std::fmod (t, 0.25) * 12.0);
        const float s = 0.35f * (float) std::sin (juce::MathConstants<double>::twoPi * 110.0 * t) + 0.15f * (float) std::sin (juce::MathConstants<double>::twoPi * 1370.0 * t) * hit;
        b.setSample (0, i, s + 0.05f * (r.nextFloat() * 2 - 1)); b.setSample (1, i, 0.8f * s + 0.05f * (r.nextFloat() * 2 - 1));
    }
    return b;
}
void play (triad::live::Effect& e, juce::AudioBuffer<float>& b, bool uneven, const std::function<void (int)>& each = {})
{
    juce::Random r (9); const int before = allocations;
    for (int at = 0; at < b.getNumSamples();)
    {
        const int m = juce::jmin (b.getNumSamples() - at, uneven ? 1 + r.nextInt (700) : 512);
        if (each) each (at);
        juce::AudioBuffer<float> part (b.getArrayOfWritePointers(), 2, at, m);
        counting = true; e.process (part); counting = false; at += m;
    }
    check (allocations == before, "allocates while playing");
}
// How far apart (dB under the sound), the live one `late` samples later, after `skip`; `scaled`: apart from a plain gain
double apart (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& live, int late, int skip, bool scaled)
{
    double aa = 0, ll = 0, al = 0;
    for (int ch = 0; ch < 2; ++ch) for (int i = skip; i + late < live.getNumSamples(); ++i) { const double x = a.getSample (ch, i), y = live.getSample (ch, i + late); aa += x * x; ll += y * y; al += x * y; }
    const double g = scaled ? al / ll : 1.0;
    return 10.0 * std::log10 (juce::jmax (1.0e-30, aa - 2 * g * al + g * g * ll) / aa);
}
}
int main()
{
    const int n = 4 * 48000;
    const auto in = music (n);
    for (const auto& name : triad::live::names())
    {
        auto probe = triad::live::create (name);
        for (int mode = 0; mode < juce::jmax (1, probe->modes().size()); ++mode)
            for (int setting = 0; setting < 3; ++setting)
            {
                auto live = triad::live::create (name); auto ref = ss::createEffect (name);
                ref->mode = mode; live->setMode (mode); juce::Random r (100 * mode + setting);
                if (auto* eq = dynamic_cast<ss::EqEffect*> (ref.get()))
                    for (int i = 0; i < 4; ++i) { auto& b = eq->bands[(size_t) i]; if (setting) { b.gain = r.nextFloat() * 24 - 12; b.q = 0.5f + r.nextFloat() * 3; } live->setKnob (i * 3, b.freq); live->setKnob (i * 3 + 1, b.gain); live->setKnob (i * 3 + 2, b.q); }
                else
                    for (size_t i = 0; i < ref->params.size(); ++i) { auto& p = ref->params[i]; if (setting) p.setNormalised (0.1f + 0.8f * r.nextFloat()); live->setKnob ((int) i, p.value); }
                juce::AudioBuffer<float> whole (in), blocks (in);
                ref->process (whole, sr); live->prepare (sr); play (*live, blocks, setting == 2);
                const bool matched = name == "Distortion";   // its loudness is followed as it plays, not measured over the whole sound
                const double db = apart (whole, blocks, live->latency(), matched ? 48000 : 0, matched);
                std::cout << name << " / " << probe->modes()[mode] << " / " << setting << ": " << juce::String (db, 1) << " dB apart" << (live->latency() ? ", " + juce::String (live->latency()) + " samples late" : juce::String()) << std::endl;
                check (db < (matched ? -25.0 : -90.0), name + " " + probe->modes()[mode] + " differs from Sound Stitch's");
            }
        // Every knob swept by an LFO at once: finite, not wild; and quiet after silence.
        auto live = triad::live::create (name);
        for (int mode = 0; mode < juce::jmax (1, live->modes().size()); ++mode)
        {
            live->setMode (mode); live->prepare (sr); juce::AudioBuffer<float> b (in);
            play (*live, b, true, [&] (int at) { for (int i = 0; i < (int) live->knobs().size(); ++i) { const auto& k = live->knobs()[(size_t) i]; const float s = 0.5f + 0.5f * (float) std::sin (at / sr * (3.0 + i)); live->setKnob (i, k.min + (k.max - k.min) * s * (name == "EQ" ? 0.4f : 1.0f)); } });
            float peak = 0; bool finite = true; for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < n; ++i) { const float v = b.getSample (ch, i); finite = finite && std::isfinite (v); peak = juce::jmax (peak, std::abs (v)); }
            check (finite && peak < 40.0f, name + " " + live->modes()[mode] + " with moving knobs: peak " + juce::String (peak));
        }
        // How much of a core it takes.
        live->setMode (0); live->prepare (sr); juce::AudioBuffer<float> b (in); const auto t = juce::Time::getMillisecondCounterHiRes(); play (*live, b, false);
        std::cout << "  CPU " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t) / 40.0, 2) << " %" << std::endl;
    }
    std::cout << (failures ? juce::String (failures) + " FAILED" : juce::String ("PASS: live effects")) << std::endl;
    return failures ? 1 : 0;
}
