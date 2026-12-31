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
// 0.30.0 (Sound Stitch V18): what the comparison above can't ask.
std::vector<double> centsOf (const juce::AudioBuffer<float>& b, int ch, double hz)   // how far off the pitch of a sine is, thirty times a second
{
    std::vector<double> out; const int w = 1600; double was = 0; for (int at = 24000; at + w < b.getNumSamples(); at += w) { double x = 0, y = 0; for (int i = at; i < at + w; ++i) { const double a = juce::MathConstants<double>::twoPi * hz * i / sr, v = b.getSample (ch, i) * (0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * (i - at) / w)); x += v * std::cos (a); y += v * std::sin (a); } const double p = std::atan2 (-y, x); if (at > 24000) { double d = p - was; while (d > juce::MathConstants<double>::pi) d -= juce::MathConstants<double>::twoPi; while (d < -juce::MathConstants<double>::pi) d += juce::MathConstants<double>::twoPi; out.push_back (1200 * std::log2 (1 + d / (juce::MathConstants<double>::twoPi * w / sr * hz))); } was = p; } return out;
}
double most (const std::vector<double>& v) { double m = 0; for (double x : v) m = juce::jmax (m, std::abs (x)); return m; }
// 0.32.0: the Delay's PITCH as it plays. The echoes only; each with the pitch it began with, on time, without clicks; off, nothing is different.
// Since V20 Sound Stitch keeps on the 60s' RATE how far the knob is turned and works out their speed itself; the live Chorus is told the speed (StitchFx::speedOf).
float told (const ss::Effect& e, int i) { static constexpr float own[] { 0.513f / 0.8f, 0.863f / 0.8f, 9.75f / 0.8f }; const float v = e.params[(size_t) i].value; return e.type == "Chorus" && i == 0 && e.mode >= 2 && e.mode <= 4 ? juce::jlimit (0.02f, 20.0f, v * own[e.mode - 2]) : v; }
double pitchOf (const juce::AudioBuffer<float>& b, int from, int n)   // of one tone, from its own likeness later on
{
    const float* d = b.getReadPointer (0, from); std::vector<double> w ((size_t) n); for (int i = 0; i < n; ++i) w[(size_t) i] = d[i] * (0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * i / n)); double best = -1, at = 0; const auto power = [&] (double hz) { double a = 0, c = 0; const double k = juce::MathConstants<double>::twoPi * hz / sr; for (int i = 0; i < n; ++i) { a += w[(size_t) i] * std::cos (k * i); c += w[(size_t) i] * std::sin (k * i); } return a * a + c * c; };
    for (double st = -30; st <= 60; st += 0.25) { const double hz = 110.0 * std::pow (2.0, st / 12.0); if (const double v = power (hz); v > best) { best = v; at = hz; } } double wide = 0.25; for (int k = 0; k < 8; ++k) { wide *= 0.5; for (double q : { at * std::pow (2.0, wide / 12.0), at / std::pow (2.0, wide / 12.0) }) if (const double v = power (q); v > best) { best = v; at = q; } } return at;
}
void pitched()
{
    using D = ss::DelayEffect; using S = juce::String; const int n = 4 * 48000; const auto make = [&] (int mode, float ms, float back, float st) { auto e = triad::live::create ("Delay"); e->setMode (mode); e->setKnob (D::time, ms); e->setKnob (D::feedback, back); e->setKnob (D::mix, 1); e->setKnob (D::noise, 0); e->setKnob (D::wobble, 0); e->setKnob (D::spring, 0); e->setKnob (D::pitch, st); e->setKnob (D::pitchOn, std::abs (st) > 0 ? 1.0f : 0.0f); e->prepare (sr); return e; };
    const auto through = [&] (triad::live::Effect& e, const juce::AudioBuffer<float>& in, std::function<void (int)> each = {}) { auto out = in; for (int at = 0; at < n; at += 128) { if (each) each (at); juce::AudioBuffer<float> part (out.getArrayOfWritePointers(), 2, at, juce::jmin (128, n - at)); e.process (part); } for (int c = 0; c < 2; ++c) out.addFrom (c, 0, in, c, 0, n, -1.0f); return out; };   // (only the echoes)
    const auto tone = [&] (double hz, double from, double to) { juce::AudioBuffer<float> b (2, n); b.clear(); for (int i = (int) (from * sr); i < juce::jmin (n, (int) (to * sr)); ++i) { const double t = i / sr - from, e = juce::jmin (1.0, t / 0.002, (to - from - t) / 0.010); for (int c = 0; c < 2; ++c) b.setSample (c, i, (float) (0.4 * e * std::sin (juce::MathConstants<double>::twoPi * hz * t))); } return b; };
    // A tone of 300 ms, 400 ms apart: every echo at its pitch, as loud, on time.
    double cents = 0, off = 0, louder = 0; S worst; for (int mode : { (int) D::stereo, (int) D::tape, (int) D::cloud, (int) D::analog }) for (int st : { -24, -12, -7, -1, 1, 5, 7, 12, 19, 24 })
    {
        const auto in = tone (440, 0.1, 0.4); auto e = make (mode, 400, 0.5f, (float) st), plain = make (mode, 400, 0.5f, 0); if (mode == D::cloud) for (auto* q : { e.get(), plain.get() }) q->setKnob (D::diffusion, 0); const auto a = through (*e, in), b = through (*plain, in); const double want = 440 * std::pow (2.0, st / 12.0);
        for (int k = 1; k <= (mode == D::cloud ? 1 : 3); ++k) { const int from = (int) ((0.1 + 0.4 * k + 0.05) * sr); const double c = 1200 * std::log2 (pitchOf (a, from, 9600) / want); if (std::abs (c) > 4 && ! juce::SystemStats::getEnvironmentVariable ("LOUD", {}).isEmpty()) std::cout << "   " << mode << " " << st << " echo " << k << ": " << c << " cents, " << a.getRMSLevel (0, from, 9600) << std::endl; if (std::abs (c) > std::abs (cents)) { cents = c; worst = S (mode) + " " + S (st) + " echo " + S (k); } }
        const int one = (int) (0.45 * sr), len = (int) (0.4 * sr); if (mode == D::stereo) { const double l = juce::Decibels::gainToDecibels (a.getRMSLevel (0, one, len) / b.getRMSLevel (0, one, len)); if (std::abs (l) > std::abs (louder)) louder = l; int first = 0; while (first < n && std::abs (a.getSample (0, first)) < 0.05f) ++first; int then = 0; while (then < n && std::abs (b.getSample (0, then)) < 0.05f) ++then; const double ms = (first - then) / 48.0; if (! juce::SystemStats::getEnvironmentVariable ("LOUD", {}).isEmpty()) std::cout << "   " << st << ": " << ms << " ms" << std::endl; if (std::abs (ms) > std::abs (off)) off = ms; }
    }
    std::cout << "  the Delay's Pitch: at most " << S (cents, 1) << " cents off (" << worst << "), " << S (louder, 1) << " dB louder or softer, " << S (off, 1) << " ms early or late" << std::endl; check (std::abs (cents) < 12, "in tune"); check (std::abs (louder) < 1.5, "as loud"); check (std::abs (off) < 6, "on time (four times as slow, the beginning is as well)");
    {   // It climbs: a hit every half second, each a semitone higher; the ones before stay as they are.
        juce::AudioBuffer<float> in (2, n); in.clear(); for (int k = 0; k < 6; ++k) for (int i = 0; i < 9600; ++i) for (int c = 0; c < 2; ++c) in.setSample (c, 24000 * k + i, (float) (0.5 * std::exp (-i / 4800.0) * std::sin (juce::MathConstants<double>::twoPi * 440 * i / sr))); auto e = make (D::stereo, 250, 0.0f, 1); const auto a = through (*e, in, [&] (int at) { e->setKnob (D::pitch, (float) ((at + 64) / 24000 + 1)); });
        double far = 0, late = 0; for (int k = 0; k < 6; ++k) { const int from = 24000 * k + 12000; far = juce::jmax (far, std::abs (1200 * std::log2 (pitchOf (a, from + 240, 7200) / (440 * std::pow (2.0, (k + 1) / 12.0))))); int i = from - 4800; while (i < from + 4800 && std::abs (a.getSample (0, i)) < 0.05f) ++i; late = juce::jmax (late, std::abs ((i - from) / 48.0)); } std::cout << "  climbing: " << S (far, 1) << " cents off at most, " << S (late, 2) << " ms" << std::endl; check (far < 15 && late < 3, "The echoes climb a semitone at a time");
        auto w = make (D::stereo, 500, 0.9f, 1); const auto b = through (*w, tone (440, 0, 0.35), [&] (int at) { w->setKnob (D::pitch, at < 12000 * 2 ? 1.0f : 9.0f); }); double kept = 0; for (int k = 1; k < 7; ++k) kept = juce::jmax (kept, std::abs (1200 * std::log2 (pitchOf (b, 24000 * k + 2400, 9600) / (440 * std::pow (2.0, 1 / 12.0))))); check (kept < 12, "An echo keeps the pitch it started with: " + S (kept, 1));
    }
    {   // No clicks: a tone that goes on, while Pitch moves, goes on and off. (A click is broad: what is over 5 kHz.)
        const auto in = tone (330, 0, 4); double loud = 0; S where; for (int mode = 0; mode < 6; ++mode) for (int way = 0; way < 3; ++way) for (float ms : { 300.0f, 40.0f })
        {
            if (mode == D::reverse && ms < 100) continue; auto e = make (mode, ms, 0.4f, way == 2 ? 5.0f : 1.0f); const auto a = through (*e, in, [&] (int at) { const int k = at / 9600; if (way == 0) e->setKnob (D::pitch, (float) (k % 13 - 6)); if (way == 1) e->setKnob (D::pitch, (float) ((k * 7) % 25 - 12)); if (way == 2) e->setKnob (D::pitchOn, k % 2 ? 1.0f : 0.0f); });
            auto still = make (mode, ms, 0.4f, 0); const auto q = through (*still, in); const auto high = [&] (const juce::AudioBuffer<float>& b) { double top = 0; std::array<double, 4> z {}; for (int i = 4800; i < n - 4800; ++i) { double x = b.getSample (0, i); for (auto& y : z) { const double last = y; y = x; x = x - last; } if (i > 4820) top = juce::jmax (top, std::abs (x)); } return top; }; const double h = high (a), base = high (q); if (h - base > loud) { loud = h - base; where = S (mode) + " way " + S (way) + " " + S (ms); } if (S (juce::SystemStats::getEnvironmentVariable ("LOUD", {})).isNotEmpty()) std::cout << "   " << mode << " " << way << " " << ms << ": " << h << " / " << base << std::endl;
            check (std::isfinite (a.getMagnitude (0, n)) && a.getMagnitude (0, n) < 4, "sane");
        }
        std::cout << "  no clicks: " << S (loud, 5) << " at most (" << where << ")" << std::endl; check (loud < 0.02, "Pitch moved, on and off without clicks: " + S (loud, 4) + " " + where);
    }
    {   // Off: to the last bit as without it, also after it has been on. And what it costs.
        const auto in = music (n); auto a = make (D::stereo, 250, 0.4f, 0), b = make (D::stereo, 250, 0.4f, 0); b->setKnob (D::pitch, 7); const auto x = through (*a, in), y = through (*b, in); float d = 0; for (int i = 0; i < n; ++i) d = juce::jmax (d, std::abs (x.getSample (0, i) - y.getSample (0, i))); check (d == 0.0f, "Off: nothing is different");
        for (int st : { 24, 7, -12 }) { auto e = make (D::stereo, 250, 0.4f, (float) st); auto c = in; const auto t = juce::Time::getMillisecondCounterHiRes(); counting = true; allocations = 0; for (int at = 0; at < n; at += 256) { juce::AudioBuffer<float> part (c.getArrayOfWritePointers(), 2, at, juce::jmin (256, n - at)); e->process (part); } counting = false; const double cost = (juce::Time::getMillisecondCounterHiRes() - t) / 40.0; std::cout << "  " << (st > 0 ? "+" : "") << st << ": " << S (cost, 2) << " % CPU" << std::endl; check (allocations.load() == 0, "Pitch: no memory asked for while playing"); }
        juce::Random r (9); for (int k = 0; k < 24; ++k) { auto e = make (k % 6, 1.0f + r.nextFloat() * 900, r.nextFloat(), (float) (r.nextInt (49) - 24)); auto c = in; for (int at = 0; at < n;) { const int m = juce::jmin (1 + r.nextInt (700), n - at); if (r.nextInt (12) == 0) e->setKnob (D::time, 1 + r.nextFloat() * 900); if (r.nextInt (12) == 0) e->setKnob (D::pitch, (float) (r.nextInt (49) - 24)); if (r.nextInt (30) == 0) e->setKnob (D::pitchOn, (float) r.nextInt (2)); if (r.nextInt (60) == 0) e->setMode (r.nextInt (6)); juce::AudioBuffer<float> part (c.getArrayOfWritePointers(), 2, at, m); e->process (part); at += m; } check (std::isfinite (c.getMagnitude (0, n)) && c.getMagnitude (0, n) < 12, "Anything moved: sane, " + S (c.getMagnitude (0, n))); }
    }
    {   // Beside Sound Stitch's: the same loudness over time (its echoes are on time where it has them).
        const auto in = music (n); auto e = make (D::stereo, 250, 0.4f, 7); const auto a = through (*e, in); auto ref = ss::createEffect ("Delay"); ref->params[D::time].value = 250; ref->params[D::feedback].value = 0.4f; ref->params[D::mix].value = 1; ref->params[D::pitch].value = 7; ref->params[D::pitchOn].value = 1; auto b = in; ref->process (b, sr); for (int c = 0; c < 2; ++c) b.addFrom (c, 0, in, c, 0, n, -1.0f);
        double sum = 0, far = 0; int k = 0; for (int at = 24000; at + 2400 < n; at += 2400, ++k) { const double d = juce::Decibels::gainToDecibels (a.getRMSLevel (0, at, 2400) + 1e-5f) - juce::Decibels::gainToDecibels (b.getRMSLevel (0, at, 2400) + 1e-5f); sum += d; far = juce::jmax (far, std::abs (d)); } std::cout << "  against Sound Stitch's: " << S (sum / k, 2) << " dB on the whole, " << S (far, 1) << " dB at most in 50 ms" << std::endl; check (std::abs (sum / k) < 1.5, "as loud as Sound Stitch's");
    }
}
void newOnes (const juce::AudioBuffer<float>& in)
{
    const int n = in.getNumSamples(); using S = juce::String; using W = ss::WaveshaperEffect; using D = ss::DelayEffect; const auto cut = [n] (const juce::AudioBuffer<float>& b, int late) { juce::AudioBuffer<float> c (2, n - late); for (int ch = 0; ch < 2; ++ch) c.copyFrom (ch, 0, b, ch, late, n - late); return c; };
    {   // All 96 shapes, each pushed, half of them with Color and Clip
        double worst = -999, dearest = 0; S where, dear; for (int k = 0; k < W::numShapes; ++k)
        {
            W ref; ref.setCurve (k); ref.params[W::drive].value = (float) (k % 5) * 4.0f; if (k % 2) { ref.params[W::lows].value = .5f; ref.params[W::highs].value = -.4f; ref.params[W::clip].value = (float) (1 + k % 3 / 2); ref.params[W::output].value = -3; } auto live = triad::live::create ("Waveshaper"); for (size_t i = 0; i < ref.params.size(); ++i) live->setKnob ((int) i, ref.params[i].value); live->setTree (ref.toTree()); live->setMode (ref.mode); live->prepare (sr);
            auto a = in, b = in; ref.process (a, sr); const auto t = juce::Time::getMillisecondCounterHiRes(); play (*live, b, true); const double cost = (juce::Time::getMillisecondCounterHiRes() - t) / 40.0; if (cost > dearest) { dearest = cost; dear = W::shapeName (k); } const double off = apartLocally (a, b, live->latency(), 48000); if (off > worst) { worst = off; where = W::shapeName (k); } check (off < -22, "Waveshaper, " + W::shapeName (k) + ": " + S (off, 1) + " dB apart");
            check (live->latency() > 0 && live->latency() < 200, "its latency: " + S (live->latency())); if (k % 2) { float top = 0; for (int c = 0; c < 2; ++c) top = juce::jmax (top, b.getMagnitude (c, 0, n)); check (top <= juce::Decibels::decibelsToGain (-3.0f) + 1e-4f, W::shapeName (k) + ": Clip holds it under Output"); }
        }
        std::cout << "  96 shapes: at most " << S (worst, 1) << " dB apart (" << where << "), the dearest " << S (dearest, 2) << " % (" << dear << ")" << std::endl;
    }
    {   // The Tape's spring: as loud and as bright as Sound Stitch's
        auto ref = ss::createEffect ("Delay"); ref->typeChosen (D::tape); ref->params[D::spring].value = .8f; ref->params[D::noise].value = 0; auto live = triad::live::create ("Delay"); for (size_t i = 0; i < ref->params.size(); ++i) live->setKnob ((int) i, ref->params[i].value); live->setMode (D::tape); live->setTree (ref->toTree()); live->setOffline (true); live->prepare (sr); auto a = in, b = in; ref->process (a, sr); play (*live, b, false);
        auto dryR = ss::createEffect ("Delay"); dryR->typeChosen (D::tape); dryR->params[D::spring].value = 0; dryR->params[D::noise].value = 0; auto c = in; dryR->process (c, sr); for (auto* x : { &a, &b }) for (int ch = 0; ch < 2; ++ch) x->addFrom (ch, 0, c, ch, 0, n, -1.0f);   // (only the spring is left)
        const double loud = 20 * std::log10 (b.getRMSLevel (0, 48000, n - 48000) / a.getRMSLevel (0, 48000, n - 48000)), t = tone (a, b, 48000); std::cout << "  the Tape's spring: " << S (loud, 1) << " dB louder than Sound Stitch's, " << S (t, 2) << " dB in tone" << std::endl; check (std::abs (loud) < 3 && t < 3, "the spring");
    }
    {   // Another type while it plays: no click. A tone goes in; the largest step stays near its own
        auto live = triad::live::create ("Delay"); live->setKnob (D::mix, 1); live->setKnob (D::noise, 0); live->setKnob (D::spring, 0); live->prepare (sr); juce::AudioBuffer<float> b (2, n); for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < n; ++i) b.setSample (ch, i, .3f * (float) std::sin (juce::MathConstants<double>::twoPi * 200 * i / sr)); play (*live, b, true, [&] (int at) { live->setMode (at / 14000 % 6); live->setKnob (D::head1 + at / 5000 % 3, at / 2500 % 2 ? 1.0f : 0.0f); });
        float step = 0; int whereS = 0; for (int ch = 0; ch < 2; ++ch) for (int i = 2400; i < n; ++i) if (const float d = std::abs (b.getSample (ch, i) - b.getSample (ch, i - 1)); d > step) { step = d; whereS = i; } std::cout << "    (at " << whereS << ", type " << whereS / 14000 % 6 << ", " << whereS % 14000 << " after the change)" << std::endl; std::cout << "  the Delay's types and heads while it plays: the largest step " << S (step, 4) << " (the tone's own 0.0079)" << std::endl; check (step < .06f, "clicks");
    }
    {   // Reverse cuts on the song's beats, wherever playback starts: the same bar sounds the same
        const auto bar = [&] (double startBeat) { auto live = triad::live::create ("Delay"); live->setMode (D::reverse); live->setKnob (D::time, 250); live->setKnob (D::feedback, 0); live->setKnob (D::mix, 1); live->prepare (sr); juce::AudioBuffer<float> b (2, n); for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < n; ++i) { const double beat = startBeat + i / 24000.0; b.setSample (ch, i, (float) (std::sin (beat * 900) * std::exp (-std::fmod (beat, 1.0) * 6))); } juce::AudioBuffer<float> dry (b); double at = startBeat; for (int i = 0; i < n; i += 480) { live->setSong (true, at, 120); juce::AudioBuffer<float> part (b.getArrayOfWritePointers(), 2, i, 480); live->process (part); at += 480 / 24000.0; } for (int ch = 0; ch < 2; ++ch) b.addFrom (ch, 0, dry, ch, 0, n, -1.0f); return b; };
        const auto one = bar (0.0), two = bar (1.37); const int shift = juce::roundToInt (1.37 * 24000); double off = 0, all = 0; for (int i = 48000; i + shift < n; ++i) { const double x = one.getSample (0, i + shift), y = two.getSample (0, i); off += (x - y) * (x - y); all += x * x; } const double db = 10 * std::log10 (juce::jmax (1e-12, off / all)); std::cout << "  Reverse from another place in the song: " << S (db, 1) << " dB apart" << std::endl; check (db < -40, "Reverse follows the song");
    }
    for (const char* type : { "Chorus", "Hyper / Dimension" }) for (int wide = 0; wide < 2; ++wide)
    {   // Vintage: without its age the same machine; DRIFT and WOBBLE move the pitch as far as Sound Stitch's; as loud as it came in; mono underneath
        const bool chorus = type[0] == 'C'; const int mode = (chorus ? 5 : 2) + wide, first = chorus ? 3 : 6; const auto make = [&] (float drift, float wobble, float warmth, bool only) { auto ref = ss::createEffect (type); ref->typeChosen (mode); ref->params[(size_t) first].value = drift; ref->params[(size_t) first + 1].value = wobble; ref->params[(size_t) first + 2].value = warmth; if (only) { if (chorus) ref->params[2].value = 0; else ref->params[2].value = ref->params[5].value = 0; } return ref; };
        const auto both = [&] (float drift, float wobble, float warmth, bool only, const juce::AudioBuffer<float>& what) { auto ref = make (drift, wobble, warmth, only); auto live = triad::live::create (type); for (size_t i = 0; i < ref->params.size(); ++i) live->setKnob ((int) i, ref->params[i].value); live->setMode (mode); live->prepare (sr); auto a = what, b = what; ref->process (a, sr); play (*live, b, true); return std::make_pair (a, cut (b, live->latency())); };
        const S name = ss::createEffect (type)->modes[mode]; const auto [a, b] = both (0, 0, 0, false, in); const double off = apartLocally (a, b, 0, 48000), t = tone (a, b, 48000), loud = 20 * std::log10 (b.getRMSLevel (0, 48000, n - 60000) / in.getRMSLevel (0, 48000, n - 60000)); std::cout << "  " << type << ", " << name << ", not aged: " << S (off, 1) << " dB apart, " << S (t, 2) << " dB in tone, " << S (loud, 1) << " dB louder" << std::endl; check (chorus ? off < -20 : t < 1.5, "the same machine"); check (std::abs (loud) < 1.5, "as loud as it came in");
        juce::AudioBuffer<float> sine (2, n); for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < n; ++i) sine.setSample (ch, i, .4f * (float) std::sin (juce::MathConstants<double>::twoPi * 600 * i / sr)); for (int which = 1; which < 2; ++which) { const auto [x, y] = both (which ? 0.0f : 1.0f, which ? 1.0f : 0.0f, 0, true, sine); const double p = most (centsOf (x, 0, 600)), q = most (centsOf (y, 0, 600)); std::cout << "    " << (which ? "Wobble" : "Drift") << ": " << S (q, 1) << " cents at most, Sound Stitch's " << S (p, 1) << std::endl; check (q > p * .5 && q < p * 1.6, "moves as far"); }
        if (wide == 0 && chorus) { juce::AudioBuffer<float> longer (2, 24 * 48000); for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < longer.getNumSamples(); ++i) longer.setSample (ch, i, .4f * (float) std::sin (juce::MathConstants<double>::twoPi * 600 * i / sr)); const auto keep = n; juce::ignoreUnused (keep); auto ref = make (1, 0, 0, true); auto live = triad::live::create (type); for (size_t i = 0; i < ref->params.size(); ++i) live->setKnob ((int) i, ref->params[i].value); live->setMode (mode); live->prepare (sr); auto a2 = longer, b2 = longer; ref->process (a2, sr); play (*live, b2, true); const auto spread_ = [] (std::vector<double> v) { double q = 0; for (double z : v) q += z * z; return std::sqrt (q / (double) v.size()); }; const auto p = centsOf (a2, 0, 600), q = centsOf (b2, 0, 600); std::cout << "    Drift over 24 s: " << S (spread_ (q), 1) << " cents on average, " << S (most (q), 1) << " at most; Sound Stitch's " << S (spread_ (p), 1) << ", " << S (most (p), 1) << std::endl; check (spread_ (q) > .7 * spread_ (p) && spread_ (q) < 1.4 * spread_ (p), "Drift"); }
        { const auto [x, y] = both (0, 0, 1, true, in); const double w = tone (x, y, 48000); std::cout << "    Warmth: " << S (w, 2) << " dB in tone" << std::endl; check (w < 1.5, "Warmth"); }
    }
    {   // A 60 from 0.29.0 keeps its sound, a new one is the new one
        for (int mode : { 2, 3, 4 }) { auto ref = ss::createEffect ("Chorus"); ref->typeChosen (mode); const auto run = [&] (bool old) { auto live = triad::live::create ("Chorus"); for (size_t i = 0; i < ref->params.size(); ++i) live->setKnob ((int) i, told (*ref, (int) i)); live->setMode (mode); auto t = ref->toTree(); if (old) t.setProperty ("asIn29", true, nullptr); live->setTree (t); live->prepare (sr); auto b = in; play (*live, b, false); return b; }; auto a = in; ref->process (a, sr); const double fresh = apart (a, run (false), 0, 0, false), old = apart (a, run (true), 0, 0, false); std::cout << "  " << ref->modes[mode] << ": " << S (fresh, 1) << " dB apart, as in 0.29.0 " << S (old, 1) << std::endl; check (fresh < -85 && old > -30, "the two ways of a 60"); }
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
    if (only.isEmpty() || only.contains ("pitch")) pitched();
    if (only.isEmpty() || only.contains ("new")) newOnes (in);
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
                    for (size_t i = 0; i < ref->params.size(); ++i) { auto& p = ref->params[i]; if (setting) p.setNormalised (0.1f + 0.8f * r.nextFloat()); if (p.toggle) p.value = p.value > 0.5f ? 1.0f : 0.0f; live->setKnob ((int) i, told (*ref, (int) i)); }
                if (name == "Convolve") live->setTree (ref->toTree());
                // (0.30.0) What can only be compared by itself: where SAMPLE RATE's steps begin (Stereo, Ping-pong), and the Tape's spring (newOnes); the Waveshaper's types from before 0.30.0 as a song from then has them
                using D = ss::DelayEffect; if (name == "Delay") { ref->params[(size_t) D::pitchOn].value = 0; live->setKnob (D::pitchOn, 0); }   // (Pitch: pitched())
                if (name == "Delay") for (int i : { (int) D::rate, (int) D::bits, (int) D::spring }) if (i == D::spring ? mode == D::tape : mode <= D::pingPong) { ref->params[(size_t) i].value = i == D::spring ? 0.0f : ref->params[(size_t) i].max; live->setKnob (i, ref->params[(size_t) i].value); }
                if (name == "Waveshaper" && mode < 4) { ref->params[3].value = 0; for (int i : { 11, 12, 15 }) ref->params[(size_t) i].value = 0; for (int i : { 3, 11, 12, 15 }) live->setKnob (i, 0.0f); auto t = ref->toTree(); t.setProperty ("asIn29", true, nullptr); live->setTree (t); } else if (name == "Waveshaper") live->setTree (ref->toTree());
                const bool vintage = (name == "Chorus" && mode > 4) || (name == "Hyper / Dimension" && mode > 1);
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
                if (vintage) { juce::AudioBuffer<float> b (2, n - live->latency()); for (int ch = 0; ch < 2; ++ch) b.copyFrom (ch, 0, blocks, ch, live->latency(), b.getNumSamples()); blocks = b; }
                if (spectrum || vintage) { const double t = tone (whole, blocks, 24000); if (t > worstTone) { worstTone = t; where = what; } if (t > 1.5) std::cout << "  " << what << ": " << juce::String (t, 2) << " dB in tone" << std::endl; check (t < 3.0, what + " is tuned differently"); continue; }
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
