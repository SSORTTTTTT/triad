// The live effects against Sound Stitch's own, on the same sound; any block sizes; knobs moved while playing; no
// allocation while playing.
#include "Effects.h"
#include "../Source/Stitch/LiveFx.h"
#include "../Source/Stitch/LiveParts.h"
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
// The Convolve makes its spaces beside the sound: these comparisons start when it has the one asked for
void settle (triad::live::Effect& e, const juce::String& name) { if (name != "Convolve") return; juce::AudioBuffer<float> none (2, 1); none.clear(); e.setOffline (true); e.process (none); e.setOffline (false); }

// The same in stretches of 50 ms, each with a gain of its own (a level that is followed live moves slowly): the average, by loudness
double apartLocally (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& live, int late, int skip)
{
    double all = 0, left = 0; constexpr int w = 2400;
    for (int at = skip; at + w + late <= juce::jmin (a.getNumSamples(), live.getNumSamples()); at += w)
    { double aa = 0, ll = 1.0e-20, al = 0; for (int ch = 0; ch < 2; ++ch) for (int i = at; i < at + w; ++i) { const double x = a.getSample (ch, i), y = live.getSample (ch, i + late); aa += x * x; ll += y * y; al += x * y; } all += aa; left += aa - al * al / ll; }
    return 10.0 * std::log10 (juce::jmax (1.0e-30, left / juce::jmax (1.0e-30, all)));
}
// Spectrum in third octaves of what comes out, for effects that can't be the same sample by sample
std::vector<double> bands (const juce::AudioBuffer<float>& b, int from)
{
    juce::dsp::FFT fft (13); std::vector<double> e (30, 0.0); std::vector<float> a (16384);
    for (int at = from; at + 8192 <= b.getNumSamples(); at += 4096) for (int ch = 0; ch < 2; ++ch)
    {
        for (int i = 0; i < 8192; ++i) a[(size_t) i] = b.getSample (ch, at + i) * (0.5f - 0.5f * (float) std::cos (juce::MathConstants<double>::twoPi * i / 8192)); std::fill (a.begin() + 8192, a.end(), 0.0f);
        fft.performFrequencyOnlyForwardTransform (a.data()); for (int k = 4; k < 4096; ++k) { const int q = (int) (3.0 * std::log2 (k * sr / 8192 / 25.0)); if (q >= 0 && q < 30) e[(size_t) q] += (double) a[(size_t) k] * a[(size_t) k]; }
    }
    return e;
}
double tone (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, int from)   // the average difference in dB, level apart
{
    const auto x = bands (a, from), y = bands (b, from); double mean = 0, off = 0, top = 0; std::vector<double> d; for (double v : x) top = juce::jmax (top, v);
    for (size_t i = 0; i < x.size(); ++i) if (x[i] > top * 1.0e-5) { d.push_back (10 * std::log10 (juce::jmax (1.0e-20, y[i]) / x[i])); mean += d.back(); } mean /= (double) d.size(); for (double v : d) off += std::abs (v - mean); return off / (double) d.size();
}
}
int main (int argc, char** argv)
{
    if (argc == 8 && juce::String (argv[1]) == "clip")   // clip <in.f32 stereo> <out.f32> <mode> <ceiling dB> <knee> <gain dB>: the Clipper as the plug-in plays it (and, to compare, as Sound Stitch does: <out>.ss)
    {
        juce::MemoryBlock d; juce::File (argv[2]).loadFileAsData (d); const int m = (int) (d.getSize() / 8); const auto* f = (const float*) d.getData(); juce::AudioBuffer<float> b (2, m); for (int i = 0; i < m; ++i) for (int ch = 0; ch < 2; ++ch) b.setSample (ch, i, f[2 * i + ch]); juce::AudioBuffer<float> c (b);
        auto e = triad::live::create ("Clipper"); auto r = ss::createEffect ("Clipper"); r->typeChosen (juce::String (argv[4]).getIntValue()); e->setMode (juce::String (argv[4]).getIntValue()); for (int k = 0; k < 3; ++k) { const float v = juce::String (argv[5 + k]).getFloatValue(); e->setKnob (k, v); r->params[(size_t) k].value = v; } e->prepare (sr); play (*e, b, false); r->process (c, sr);
        for (int w = 0; w < 2; ++w) { juce::MemoryOutputStream o; const auto& x = w ? c : b; for (int i = 0; i < m; ++i) for (int ch = 0; ch < 2; ++ch) o.writeFloat (x.getSample (ch, i)); juce::File (juce::String (argv[3]) + (w ? ".ss" : "")).replaceWithData (o.getData(), o.getDataSize()); } return 0;
    }
    const int n = 4 * 48000; const auto in = music (n);
    juce::StringArray only; for (int i = 1; i < argc; ++i) only.add (argv[i]);
    for (const auto& name : triad::live::names())
    {
        if (! only.isEmpty() && ! only.contains (name)) continue;
        auto probe = triad::live::create (name); double worst = -999, worstTone = 0; juce::String where;
        // How it is compared: sample by sample; apart from a plain gain (its loudness is followed live, or held down where it would run wild); or by its spectrum
        const bool gain = name == "Distortion" || name == "Waveshaper" || name == "Filter", spectrum = name == "Saturation" || name == "Bode" || name == "Convolve";
        for (int mode = 0; mode < juce::jmax (1, probe->modes().size()); ++mode)
            for (int setting = 0; setting < 3; ++setting)
            {
                auto live = triad::live::create (name); auto ref = ss::createEffect (name);
                ref->typeChosen (mode); live->setMode (mode); juce::Random r (100 * mode + setting);
                if (auto* eq = dynamic_cast<ss::EqEffect*> (ref.get()))
                    for (int i = 0; i < 4; ++i) { auto& b = eq->bands[(size_t) i]; if (setting) { b.gain = r.nextFloat() * 24 - 12; b.q = 0.5f + r.nextFloat() * 3; b.type = r.nextInt (6); live->setOption (i, 1 + 2 * b.type); } live->setKnob (i * 3, b.freq); live->setKnob (i * 3 + 1, b.gain); live->setKnob (i * 3 + 2, b.q); }
                else
                    for (size_t i = 0; i < ref->params.size(); ++i) { auto& p = ref->params[i]; if (setting) p.setNormalised (0.1f + 0.8f * r.nextFloat()); if (p.toggle) p.value = p.value > 0.5f ? 1.0f : 0.0f; live->setKnob ((int) i, p.value); }
                if (name == "Convolve") live->setTree (ref->toTree());
                juce::AudioBuffer<float> whole (in), blocks (in);
                ref->process (whole, sr);
                if (name == "Filter" && mode > 3) { if (ref->params[4].value < 0.999f) { ref->params[4].value = 1.0f; live->setKnob (4, 1.0f); whole = in; ref->process (whole, sr); } triad::live::FilterBank::holdDown = false; } live->prepare (sr); settle (*live, name); play (*live, blocks, setting == 2); triad::live::FilterBank::holdDown = true;
                if (whole.getNumSamples() > n) whole.setSize (2, n, true); else if (whole.getNumSamples() < n) whole.setSize (2, n, true, true);
                if (name == "Reverb") { whole.setSize (2, n - 60000, true); juce::AudioBuffer<float> c (2, n - 60000 + live->latency()); for (int ch = 0; ch < 2; ++ch) c.copyFrom (ch, 0, blocks, ch, 0, c.getNumSamples()); blocks = c; }
                const auto what = name + " / " + (probe->modes().isEmpty() ? juce::String ("-") : probe->modes()[mode]) + " / " + juce::String (setting);
                if (name == "Convolve")
                {   // the space alone: the same shape, and how much louder or quieter
                    auto r2 = ss::createEffect (name); r2->fromTree (ref->toTree()); for (int i : { 5, 7 }) r2->params[(size_t) i].value = 0; r2->params[2].value = 1; auto l2 = triad::live::create (name); l2->setMode (mode); l2->setTree (r2->toTree()); for (size_t i = 0; i < r2->params.size(); ++i) l2->setKnob ((int) i, r2->params[i].value);
                    juce::AudioBuffer<float> a (in), b (in); r2->process (a, sr); l2->prepare (sr); settle (*l2, name); play (*l2, b, false); a.setSize (2, n, true, true); std::cout << "  " << what << ", the space alone: " << juce::String (apartLocally (a, b, 0, 48000), 1) << " dB apart, level " << juce::String (20 * std::log10 (b.getRMSLevel (0, n - 48000, 48000) / a.getRMSLevel (0, n - 48000, 48000)), 1) << " dB" << std::endl;
                }
                if (false) std::cout << "  " << what << ": " << juce::String (apartLocally (whole, blocks, 0, 24000), 1) << " dB apart in stretches" << std::endl;
                if (spectrum) { const double t = tone (whole, blocks, 24000); if (t > worstTone) { worstTone = t; where = what; } if (t > 1.5) std::cout << "  " << what << ": " << juce::String (t, 2) << " dB in tone" << std::endl; check (t < 3.0, what + " is tuned differently"); continue; }
                const double db = apart (whole, blocks, live->latency(), gain ? 48000 : 0, gain); if (db > worst) { worst = db; where = what; }
                if (db > (gain ? -40.0 : -90.0)) std::cout << "  " << what << ": " << juce::String (db, 1) << " dB apart" << std::endl;
                check (db < (gain ? -25.0 : -85.0), what + " differs from Sound Stitch's");
            }
        // Every knob swept by LFOs at once, types switched while it plays: finite, not wild, no clicks out of nowhere
        auto live = triad::live::create (name); live->prepare (sr); settle (*live, name); float wildest = 0; bool finite = true; double cpu = 0;
        for (int pass = 0; pass < 2; ++pass)
        {
            juce::AudioBuffer<float> b (in);
            play (*live, b, true, [&] (int at) { if (pass == 1 && probe->modes().size() > 1) live->setMode ((at / 4000) % probe->modes().size()); for (int i = 0; i < (int) live->knobs().size(); ++i) { const auto& k = live->knobs()[(size_t) i]; const float s = 0.5f + 0.5f * (float) std::sin (at / sr * (3.0 + i)); live->setKnob (i, k.min + (k.max - k.min) * s * (name == "EQ" ? 0.4f : 1.0f)); } });
            for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < n; ++i) { const float v = b.getSample (ch, i); finite = finite && std::isfinite (v); wildest = juce::jmax (wildest, std::abs (v)); }
        }
        check (finite && wildest < (name == "Multiband" ? 4000.0f : 40.0f), name + " with moving knobs: peak " + juce::String (wildest));
        for (int mode = 0; mode < juce::jmax (1, probe->modes().size()); ++mode) { live->setMode (mode); live->prepare (sr); settle (*live, name); juce::AudioBuffer<float> b (in); const auto t = juce::Time::getMillisecondCounterHiRes(); play (*live, b, false); cpu = juce::jmax (cpu, (juce::Time::getMillisecondCounterHiRes() - t) / 40.0); }
        if (name == "Flanger")
        {   // It really passes: half and half, no feedback, there are moments where nothing but the sound itself is left (the two are one); Classic never gets there
            for (int mode = 0; mode < 2; ++mode)
            {
                auto f = triad::live::create (name); f->setMode (mode); f->setKnob (0, 0.4f); f->setKnob (1, 0.0f); f->setKnob (2, 0.5f); f->prepare (sr); const int late = f->latency(); check (late == (mode == 1 ? 125 : 0), "The Flanger's latency: " + juce::String (late));
                juce::AudioBuffer<float> hiss (2, n); juce::Random r (7); for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < n; ++i) hiss.setSample (ch, i, r.nextFloat() * 0.5f - 0.25f); juce::AudioBuffer<float> b (hiss); play (*f, b, false); double nearest = 0; int meets = 0; bool in_ = false;
                for (int at = 4800; at + 48 < n; at += 24) { double off = 0, all = 0; for (int i = at; i < at + 48; ++i) { const double x = hiss.getSample (0, i - late), y = b.getSample (0, i); off += (y - x) * (y - x); all += x * x; } const double d = 10 * std::log10 (juce::jmax (1.0e-12, off / all)); nearest = juce::jmin (nearest, d); if (d < -20 && ! in_) ++meets; in_ = d < -10 ? in_ || d < -20 : false; }
                std::cout << "  Flanger / " << f->modes()[mode] << ": the copy comes as near as " << juce::String (nearest, 1) << " dB, meets the sound " << meets << " times in " << n / 48000 << " s" << std::endl;
                check (mode == 1 ? nearest < -20 && meets == 3 : nearest > -9 && meets == 0, "Through-zero passes the sound, Classic does not");
            }
        }
        if (name == "Hyper / Dimension")
        {   // A song from before 0.29.0 (its tree does not say "made"): the old sound, until a type is chosen. Another number of copies while it plays: no tick.
            for (int mode = 0; mode < 2; ++mode) { auto ref = ss::createEffect (name); ref->mode = mode; ref->params[0].value = 0.4f; ref->params[1].value = 0.7f; ref->params[2].value = 0.6f; auto t = ref->toTree(); t.removeProperty ("made", nullptr); ref->fromTree (t); auto l = triad::live::create (name); l->setMode (mode); l->setTree (ref->toTree()); for (int i = 0; i < 6; ++i) l->setKnob (i, ref->params[(size_t) i].value); l->prepare (sr); juce::AudioBuffer<float> x (in), y (in); ref->process (x, sr); play (*l, y, true); const double db = apart (x, y, 0, 0, false); std::cout << "  as before 0.29.0, " << ref->modes[mode] << ": " << juce::String (db, 1) << " dB apart" << std::endl; check (db < -85.0, "Hyper / Dimension in an older song"); }
            auto l = triad::live::create (name); l->prepare (sr); juce::AudioBuffer<float> s (2, n); for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < n; ++i) s.setSample (ch, i, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * i / sr)); play (*l, s, false, [&] (int at) { l->setKnob (4, (float) ((at / 9600) % 8)); l->setMode ((at / 28800) % 2); }); float step = 0; for (int ch = 0; ch < 2; ++ch) for (int i = 4800; i < n; ++i) step = juce::jmax (step, std::abs (s.getSample (ch, i) - s.getSample (ch, i - 1))); std::cout << "  other numbers of copies while it plays: the largest step " << juce::String (step, 4) << " (the tone's own 0.0144)" << std::endl; check (step < 0.05f, "No tick between numbers of copies");
        }
        if (name == "Chorus") { auto l = triad::live::create (name); l->prepare (sr); juce::AudioBuffer<float> s (2, n); for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < n; ++i) s.setSample (ch, i, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * i / sr)); play (*l, s, false, [&] (int at) { l->setMode ((at / 9600) % 5); }); float step = 0; for (int ch = 0; ch < 2; ++ch) for (int i = 4800; i < n; ++i) step = juce::jmax (step, std::abs (s.getSample (ch, i) - s.getSample (ch, i - 1))); std::cout << "  other types while it plays: the largest step " << juce::String (step, 4) << std::endl; check (step < 0.05f, "No tick between the Chorus's types"); }
        // Silence in, long enough: silence out (denormals or a loop that feeds itself would show)
        if (name != "Reverb" && name != "Filter" && name != "Bode") { juce::AudioBuffer<float> q (2, 14 * 48000); q.clear(); for (int i = 0; i < (int) live->knobs().size(); ++i) live->setKnob (i, live->knobs()[(size_t) i].def); play (*live, q, false); const float left = q.getMagnitude (13 * 48000, 48000); check (left < 1.0e-3f, name + " goes on after silence: " + juce::String (left)); }
        std::cout << name << ": " << (spectrum ? "tone within " + juce::String (worstTone, 2) + " dB on average" : "at most " + juce::String (worst, 1) + " dB apart") << " (" << where << "), moving knobs peak " << juce::String (wildest, 2) << ", CPU at most " << juce::String (cpu, 2) << " %, " << live->latency() << " samples late" << std::endl;
    }
    std::cout << (failures ? juce::String (failures) + " FAILED" : juce::String ("PASS: live effects")) << std::endl;
    return failures ? 1 : 0;
}
