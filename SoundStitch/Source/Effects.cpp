#include "Effects.h"
#include "Verb.h"
#include "BigFft.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <map>

namespace ss
{
namespace
{
constexpr double twoPi = juce::MathConstants<double>::twoPi;

// ---- A biquad (RBJ cookbook), transposed direct form II -----------------------------------------------------------
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1[2] {}, z2[2] {};
    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    float run (float x, int ch)
    {
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return (float) y;
    }
    void set (double nb0, double nb1, double nb2, double na0, double na1, double na2)
    {
        b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0;
    }
    enum Kind { lp, hp, bp, notch, peak, lowShelf, highShelf, allpass };
    static Biquad make (Kind k, double f, double q, double gainDb, double sr)
    {
        Biquad b;
        f = juce::jlimit (5.0, sr * 0.49, f);
        q = juce::jmax (0.05, q);
        const double w = twoPi * f / sr, cw = std::cos (w), sw = std::sin (w), alpha = sw / (2.0 * q);
        const double A = std::pow (10.0, gainDb / 40.0);
        switch (k)
        {
            case lp:    b.set ((1 - cw) / 2, 1 - cw, (1 - cw) / 2, 1 + alpha, -2 * cw, 1 - alpha); break;
            case hp:    b.set ((1 + cw) / 2, -(1 + cw), (1 + cw) / 2, 1 + alpha, -2 * cw, 1 - alpha); break;
            case bp:    b.set (alpha, 0, -alpha, 1 + alpha, -2 * cw, 1 - alpha); break;
            case notch: b.set (1, -2 * cw, 1, 1 + alpha, -2 * cw, 1 - alpha); break;
            case allpass: b.set (1 - alpha, -2 * cw, 1 + alpha, 1 + alpha, -2 * cw, 1 - alpha); break;
            case peak:  b.set (1 + alpha * A, -2 * cw, 1 - alpha * A, 1 + alpha / A, -2 * cw, 1 - alpha / A); break;
            case lowShelf:
            {
                const double s = 2 * std::sqrt (A) * alpha;
                b.set (A * ((A + 1) - (A - 1) * cw + s), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - s),
                       (A + 1) + (A - 1) * cw + s, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - s);
                break;
            }
            case highShelf:
            {
                const double s = 2 * std::sqrt (A) * alpha;
                b.set (A * ((A + 1) + (A - 1) * cw + s), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - s),
                       (A + 1) - (A - 1) * cw + s, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - s);
                break;
            }
        }
        return b;
    }
    double magnitudeDb (double f, double sr) const
    {
        const std::complex<double> z = std::polar (1.0, -twoPi * f / sr);
        const auto num = b0 + b1 * z + b2 * z * z, den = 1.0 + a1 * z + a2 * z * z;
        return 20.0 * std::log10 (juce::jmax (1.0e-9, std::abs (num / den)));
    }
};

void runFilter (Biquad bq, juce::AudioBuffer<float>& buf)
{
    for (int ch = 0; ch < juce::jmin (2, buf.getNumChannels()); ++ch)
    {
        bq.z1[ch] = bq.z2[ch] = 0;
        auto* d = buf.getWritePointer (ch);
        for (int i = 0; i < buf.getNumSamples(); ++i) d[i] = bq.run (d[i], ch);
    }
}

// Linkwitz-Riley crossover pieces (24 dB: two Butterworth 2nd-order; 48 dB: two 4th-order Butterworths).
void lrFilter (juce::AudioBuffer<float>& buf, bool high, double f, double sr, bool steep)
{
    const auto kind = high ? Biquad::hp : Biquad::lp;
    if (! steep)
    {
        for (int r = 0; r < 2; ++r) runFilter (Biquad::make (kind, f, 0.70710678, 0, sr), buf);
        return;
    }
    for (int r = 0; r < 2; ++r)
    {
        runFilter (Biquad::make (kind, f, 0.54119610, 0, sr), buf);
        runFilter (Biquad::make (kind, f, 1.30656296, 0, sr), buf);
    }
}
// What a band that skipped a crossover needs so the bands still add up flat: LP + HP of the same crossover.
void lrAllpass (juce::AudioBuffer<float>& buf, double f, double sr, bool steep)
{
    juce::AudioBuffer<float> hi (buf);
    lrFilter (buf, false, f, sr, steep);
    lrFilter (hi, true, f, sr, steep);
    for (int ch = 0; ch < buf.getNumChannels(); ++ch) buf.addFrom (ch, 0, hi, ch, 0, buf.getNumSamples());
}

void mixDryWet (juce::AudioBuffer<float>& wet, const juce::AudioBuffer<float>& dry, float mix)
{
    if (mix >= 0.999f) return;
    for (int ch = 0; ch < wet.getNumChannels(); ++ch)
    {
        auto* w = wet.getWritePointer (ch);
        const auto* d = dry.getReadPointer (ch);
        const int n = juce::jmin (wet.getNumSamples(), dry.getNumSamples());
        for (int i = 0; i < n; ++i) w[i] = d[i] + (w[i] - d[i]) * mix;
        for (int i = n; i < wet.getNumSamples(); ++i) w[i] *= mix;
    }
}

float rms (const juce::AudioBuffer<float>& b)
{
    double s = 0; int n = 0;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = 0; i < b.getNumSamples(); ++i) { const double v = b.getSample (ch, i); s += v * v; ++n; }
    return n ? (float) std::sqrt (s / n) : 0.0f;
}

// Applies a shaping function sample by sample, with a level match so turning drive up does not just make it louder.
template <typename Fn>
void shape (juce::AudioBuffer<float>& buf, float mix, float makeupTowardsDry, Fn fn)
{
    juce::AudioBuffer<float> dry (buf);
    const float inRms = rms (buf);
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
    {
        auto* d = buf.getWritePointer (ch);
        for (int i = 0; i < buf.getNumSamples(); ++i) d[i] = fn (d[i], ch);
    }
    const float outRms = rms (buf);
    if (outRms > 1.0e-6f && inRms > 1.0e-6f)
    {
        const float match = inRms / outRms;
        buf.applyGain (1.0f + (match - 1.0f) * makeupTowardsDry);
    }
    mixDryWet (buf, dry, mix);
}

// Analytic signal through one big FFT (offline, so the whole sound at once).
void frequencyShift (juce::AudioBuffer<float>& buf, double shiftLeft, double shiftRight, double sr)
{
    const int n = buf.getNumSamples();
    int order = 1;
    while ((1 << order) < n * 2) ++order;
    order = juce::jmin (order, 22);
    const int size = 1 << order;
    juce::dsp::FFT fft (order);
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
    {
        std::vector<juce::dsp::Complex<float>> in ((size_t) size), out ((size_t) size);
        for (int i = 0; i < juce::jmin (n, size); ++i) in[(size_t) i] = { buf.getSample (ch, i), 0.0f };
        fft.perform (in.data(), out.data(), false);
        // keep positive frequencies (x2), drop negative ones
        for (int k = 1; k < size / 2; ++k) out[(size_t) k] *= 2.0f;
        for (int k = size / 2 + 1; k < size; ++k) out[(size_t) k] = {};
        fft.perform (out.data(), in.data(), true);
        const double f = ch == 0 ? shiftLeft : shiftRight;
        auto* d = buf.getWritePointer (ch);
        for (int i = 0; i < n; ++i)
        {
            const auto a = std::complex<double> (in[(size_t) i].real(), in[(size_t) i].imag());
            const auto rot = std::polar (1.0, twoPi * f * i / sr);
            d[i] = (float) (a * rot).real();
        }
    }
}

// Convolution through one big FFT (offline). Left and right go through together: one as the real, one as the imaginary part
void convolve (juce::AudioBuffer<float>& buf, const juce::AudioBuffer<float>& ir)
{
    const int n = buf.getNumSamples(), m = ir.getNumSamples(), total = n + m - 1, ch = buf.getNumChannels(), ic = ir.getNumChannels();
    int order = 1;
    while ((1 << order) < total) ++order;
    const int size = 1 << order; using C = BigFft::C; BigFft fft (order); std::vector<C> a ((size_t) size), b ((size_t) size), A ((size_t) size), B ((size_t) size);
    { const auto *l = buf.getReadPointer (0), *r = buf.getReadPointer (juce::jmin (1, ch - 1)); for (int i = 0; i < n; ++i) a[(size_t) i] = { l[i], r[i] }; } { const auto *l = ir.getReadPointer (0), *r = ir.getReadPointer (juce::jmin (1, ic - 1)); for (int i = 0; i < m; ++i) b[(size_t) i] = { l[i], r[i] }; }
    fft.perform (a.data(), A.data(), false); fft.perform (b.data(), B.data(), false);
    for (int k = 0; k <= size / 2; ++k)
    {
        const int z = (size - k) & (size - 1); const C a1 = A[(size_t) k], a2 = std::conj (A[(size_t) z]), b1 = B[(size_t) k], b2 = std::conj (B[(size_t) z]); auto mul = [] (C x, C y) { return C { x.real() * y.real() - x.imag() * y.imag(), x.real() * y.imag() + x.imag() * y.real() }; };
        const C l = mul (a1 + a2, b1 + b2) * 0.25f, r = mul (a1 - a2, b1 - b2) * -0.25f;   // each side's own; (both halves of the right one are turned by a quarter)
        A[(size_t) k] = { l.real() - r.imag(), l.imag() + r.real() }; A[(size_t) z] = { l.real() + r.imag(), r.real() - l.imag() };
    }
    fft.perform (A.data(), a.data(), true); juce::AudioBuffer<float> out (ch, total); for (int c = 0; c < ch; ++c) { auto* x = out.getWritePointer (c); if (c == 0) for (int i = 0; i < total; ++i) x[i] = a[(size_t) i].real(); else for (int i = 0; i < total; ++i) x[i] = a[(size_t) i].imag(); }
    buf = out;
}

// A short modulated delay line read with linear interpolation.
float readDelay (const std::vector<float>& line, int writePos, double delaySamples)
{
    const int size = (int) line.size();
    double rp = writePos - delaySamples;
    while (rp < 0) rp += size;
    const int i0 = (int) rp % size, i1 = (i0 + 1) % size;
    const float frac = (float) (rp - std::floor (rp));
    return line[(size_t) i0] + (line[(size_t) i1] - line[(size_t) i0]) * frac;
}

void ensureStereo (juce::AudioBuffer<float>& buf)
{
    if (buf.getNumChannels() >= 2) return;
    juce::AudioBuffer<float> s (2, buf.getNumSamples());
    s.copyFrom (0, 0, buf, 0, 0, buf.getNumSamples());
    s.copyFrom (1, 0, buf, 0, 0, buf.getNumSamples());
    buf = s;
}

float dbToGain (float db) { return juce::Decibels::decibelsToGain (db, -120.0f); }

// ---- The effects ----------------------------------------------------------------------------------------------------
// The 16 shapes, each fitted to recordings of a clean sine through that kind of distortion (24 Dec 2026): d = DRIVE 0..1, x = the sound (1 = full scale). They agree with what was measured to within about one percent
namespace drive
{
enum Mode { tube = 0, softClip, hardClip, diode1, diode2, linearFold, sineFold, zeroSquare, downsample, asym, rectify, sineShaper, stompBox, tape, overdrive, softSat, numModes };
constexpr float pi = juce::MathConstants<float>::pi;
struct Shaper
{
    int mode = 0; float d = 0, g = 1, h = 1, k = 1, c1 = 0, c2 = 0, c3 = 0, n1 = 1, n2 = 1, n3 = 1;
    Shaper (int m, float amount, int stack) : mode (m), d (amount)
    {
        const float d2 = d * d, d3 = d2 * d;
        switch (m)
        {
            case tube:       g = 2.0f * (1.0f - d) + 0.02f; break;
            case softClip:   g = 0.5f + 1.5f * d3; break;
            case hardClip:   g = 0.5f + 2.0f * d3; break;
            case diode1:     g = 10.25f + 50.0f * std::pow (d, 3.5f); break;
            case diode2:     g = juce::jmax (0.6f, 10.95f * d); break;
            case linearFold: g = d3 * (41.47f + 2.55f * (1.0f - d) * (1.0f - d)); break;                       // (it folds by how loud the sound is in decibels: every step up is one more fold)
            case sineFold:   g = d3 * (118.34f + 10.0f * std::pow (1.0f - d, 4.0f)); break;
            case zeroSquare: g = 0.985f * d; break;
            case asym:       g = 0.613f + 12.9f * d2; break;
            case rectify:    g = 0.5f + 10.0f * d2; break;
            case stompBox:   g = 0.5f + 3.5f * d; h = 0.105f + 0.042f / g; break;
            case tape:       g = 0.5f + 1.5f * d; h = 0.185f * std::pow (2.0f / g, 1.26f); break;
            case overdrive:  g = 1.17f * std::pow (1.1087f, (float) (stack - 1)) * std::pow (10.0f, 2.0f * d); break;
            case softSat:    g = 0.5f + 8.0f * d2; break;
            case sineShaper:
                g = 0.86f + 6.97f * d2; c1 = pi * juce::jmin (1.0f, 0.2f + 1.6f * d); c2 = pi * juce::jmax (0.0f, d < 0.5f ? (d - 0.25f) * 2.0f : d); c3 = pi * juce::jmax (0.0f, d - 0.5f);
                { auto full = [] (float c) { return c > 1.0e-3f && c < pi * 0.5f ? 1.0f / std::sin (c) : 1.0f; }; n1 = full (c1); n2 = full (c2); n3 = full (c3); } break;
            default: break;
        }
    }
    static float knee (float u, float at, float room, float slope) { return at + room * (1.0f - std::exp (-slope * (u - at) / room)); }
    static float stage (float z, float c, float n) { return c < 1.0e-3f ? z : std::sin (c * z) * n; }
    float operator() (float x) const
    {
        const float a = std::abs (x), u = g * a; float y = 0;
        switch (mode)
        {
            case tube:       return x / (g + d * a);
            case softClip:   { const float q = juce::jlimit (0.0f, 1.0f, 1.0f - (u - 0.5f) / 1.5f); y = u < 0.5f ? u : 1.0f - 0.5f * std::pow (q, 2.69f); break; }
            case hardClip:   y = juce::jmin (1.0f, u); break;
            case diode1:     y = u / (1.0f + (g + 0.643f) * a); break;
            case diode2:     { const float e = 0.077f * (1.0f - std::cos (u)); return u < 2.52f ? std::copysign (std::sin (u), x) + e : std::copysign (0.625f, x) + 0.055f; }
            case linearFold: { float n = std::log1p (u) / 0.078f + 0.5f; n -= 2.0f * std::floor (n * 0.5f); y = n < 1.0f ? 2.0f * n - 1.0f : 3.0f - 2.0f * n; break; }
            case sineFold:   y = std::sin (14.079f * std::log1p (u)); break;
            case zeroSquare: { const float w = g + 0.4925f * a, w2 = w * w, w4 = w2 * w2; return x / (a + 0.002f) * w / std::pow (1.0f + w4 * w2 * w * std::sqrt (w), 1.0f / 7.5f); }
            case asym:       { const float v = u, o = v / std::pow (1.0f + std::pow (v / 0.9707f, 1.975f), 1.0f / 1.975f), e = 0.0245f * v * v / std::sqrt (juce::jmax (0.05f, 4.779f - 2.8026f * v + v * v)) / (1.0f - 0.00087f * v); return x > 0 ? juce::jmin (1.0f, o + e) : -(o - e); }
            case rectify:    return juce::jmin (1.0f, u);
            case sineShaper: { const float z = std::sin (juce::jmin (u, 40.0f)), r = z * (1.0f + 0.5f * std::pow (1.0f - std::abs (z), 3.0f)); y = stage (stage (stage (r, c3, n3), c2, n2), c1, n1); break; }
            case stompBox:   { const float q = a - 0.8f / g; y = q < 0 ? u : 0.8f + 0.2f * (1.0f - std::exp (-h * q / 0.2f)); break; }
            case tape:       y = u < 0.6667f ? u : knee (u, 0.6667f, 0.69f, h); break;
            case overdrive:  y = u < 0.9f ? u : u < 1.1f ? 1.0f - (1.1f - u) * (1.1f - u) / 0.4f : 1.0f; break;
            case softSat:    y = u < 0.5f ? u : u < 1.5f ? 1.0f - 0.5f * (1.5f - u) * (1.5f - u) : 1.0f; break;
            default:         return x;
        }
        return x < 0 ? -y : y;
    }
};
// worked out at four times the sample rate, so the many new harmonics don't fold back down as whistles
template <typename Fn> void clean (juce::AudioBuffer<float>& b, Fn fn)
{
    constexpr int block = 2048; const int ch = b.getNumChannels(), n = b.getNumSamples(); juce::dsp::Oversampling<float> os ((size_t) ch, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true); os.initProcessing ((size_t) block);
    const int late = juce::roundToInt (os.getLatencyInSamples()); juce::AudioBuffer<float> in (ch, n + late); in.clear(); for (int c = 0; c < ch; ++c) in.copyFrom (c, 0, b, c, 0, n);
    for (int at = 0; at < n + late; at += block)
    {
        const int m = juce::jmin (block, n + late - at); juce::dsp::AudioBlock<float> part = juce::dsp::AudioBlock<float> (in).getSubBlock ((size_t) at, (size_t) m); auto up = os.processSamplesUp (part);
        for (size_t c = 0; c < up.getNumChannels(); ++c) { auto* d = up.getChannelPointer (c); for (size_t i = 0; i < up.getNumSamples(); ++i) d[i] = fn (d[i]); } os.processSamplesDown (part);
    }
    for (int c = 0; c < ch; ++c) b.copyFrom (c, 0, in, c, late, n);
}
}
class Distortion final : public Effect
{
public:
    Distortion() : Effect ("Distortion")
    {
        modes = { "Tube", "Soft Clip", "Hard Clip", "Diode 1", "Diode 2", "Linear Fold", "Sin Fold", "Zero-Square", "Downsample", "Asym", "Rectify", "Sine Shaper", "Stomp Box", "Tape Sat.", "Overdrive", "Soft Sat." };
        addParam ("DRIVE", 0, 1, 0.6f, Unit::percent);
        addParam ("TONE", 500, 18000, 18000, Unit::hz, true);
        addParam ("MIX", 0, 1, 1, Unit::percent);
        addParam ("STACK", 1, 16, 1, Unit::plain);                               // Overdrive: how many of them push into each other
        knobOrder = { 0, 3, 1, 2 };
    }
    bool knobUsed (int i) const override { return i != 3 || mode == drive::overdrive; }
    juce::String knobText (int i, const Param& at) const override { return i == 3 ? juce::String (juce::roundToInt (at.value)) : i == 1 && at.value > 17500.0f ? juce::String ("Open") : Effect::knobText (i, at); }
    // V12 has 16 modes. Up to V11 there were five: Tube, Hard, Diode, Fold, Rectify. What was saved with those opens on the same kind
    juce::ValueTree toTree() const override { auto t = Effect::toTree(); t.setProperty ("modes", modes.size(), nullptr); return t; }
    void fromTree (const juce::ValueTree& t) override
    {
        Effect::fromTree (t); static const int was[] { drive::tube, drive::hardClip, drive::diode1, drive::sineFold, drive::rectify };
        if (! t.hasProperty ("modes")) mode = was[juce::jlimit (0, 4, (int) t.getProperty ("mode", 0))];
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        const juce::AudioBuffer<float> dry (b); const float before = rms (b), d = p (0); if (before < 1.0e-7f) return;
        if (mode == drive::downsample)
        {   // one value is held until the next one is taken; DRIVE takes them less and less often
            const double each = (1.0 + 96.0 * d * d) * sr / 48000.0;
            for (int ch = 0; ch < b.getNumChannels(); ++ch) { auto* x = b.getWritePointer (ch); double next = 0; float held = 0; for (int i = 0; i < b.getNumSamples(); ++i) { if (i >= next) { held = x[i]; next += each; } x[i] = held; } }
        }
        else { const drive::Shaper f (mode, d, juce::roundToInt (p (3))); drive::clean (b, f); }
        if (mode == drive::sineShaper) runFilter (Biquad::make (Biquad::hp, 12.0, 0.6, 0, sr), b);
        if (const float after = rms (b); after > 1.0e-6f) b.applyGain (1.0f + (before / after - 1.0f) * (mode == drive::downsample ? 1.0f : 0.85f));   // turning DRIVE up doesn't just make it louder
        mixDryWet (b, dry, p (2));
        if (p (1) < 17500.0f) runFilter (Biquad::make (Biquad::lp, p (1), 0.707, 0, sr), b);   // (all the way up: open)
    }
};

// V13: three real kinds of saturation. Tape rounds every peak a little and the highs give way first. A tube bends one half of the wave more than the other, which
// adds the octave above. A transformer's iron core only fills up in the lows (what it carries is the wave's integral): an 808 gets teeth, the highs pass by clean
namespace satur
{
// y = x / (1 + |x|^n)^(1/n): straight when quiet, 1 at most. The higher n, the later and harder it gives way
inline float round2 (float x) { return x / std::sqrt (1.0f + x * x); }
inline float round3 (float x) { return x / std::cbrt (1.0f + std::abs (x * x * x)); }
// the same as drive::clean, but every channel has its own memory: fn (channel, samples, how many)
template <typename Fn> void upFour (juce::AudioBuffer<float>& b, Fn fn)
{
    constexpr int block = 2048; const int ch = b.getNumChannels(), n = b.getNumSamples(); juce::dsp::Oversampling<float> os ((size_t) ch, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true); os.initProcessing ((size_t) block);
    const int late = juce::roundToInt (os.getLatencyInSamples()); juce::AudioBuffer<float> in (ch, n + late); in.clear(); for (int c = 0; c < ch; ++c) in.copyFrom (c, 0, b, c, 0, n);
    for (int at = 0; at < n + late; at += block)
    {
        const int m = juce::jmin (block, n + late - at); juce::dsp::AudioBlock<float> part = juce::dsp::AudioBlock<float> (in).getSubBlock ((size_t) at, (size_t) m); auto up = os.processSamplesUp (part);
        for (size_t c = 0; c < up.getNumChannels(); ++c) fn ((int) c, up.getChannelPointer (c), (int) up.getNumSamples());
        os.processSamplesDown (part);
    }
    for (int c = 0; c < ch; ++c) b.copyFrom (c, 0, in, c, late, n);
}
void tape (juce::AudioBuffer<float>& b, float d, double sr)
{
    const double lift = 5.0 + 5.0 * d; const float g = dbToGain (1.0f + 25.0f * d);
    runFilter (Biquad::make (Biquad::highShelf, 3200, 0.6, lift, sr), b);                       // written louder on top, so the highs meet the limit first ...
    const float up = 1.0f - std::exp (-1.0f / (0.004f * (float) sr * 4)), down = 1.0f - std::exp (-1.0f / (0.090f * (float) sr * 4)); float env[2] {};
    upFour (b, [&] (int ch, float* x, int n) { float e = env[ch & 1]; for (int i = 0; i < n; ++i) { const float v = x[i] * g, a = std::abs (v); e += (a - e) * (a > e ? up : down); x[i] = round2 (v / (1.0f + 0.16f * e)); } env[ch & 1] = e; });   // ... and it gives a little under a loud stretch: that is the glue
    runFilter (Biquad::make (Biquad::highShelf, 3200, 0.6, -lift, sr), b);
    runFilter (Biquad::make (Biquad::peak, 75, 0.9, 1.0 + 1.4 * d, sr), b); runFilter (Biquad::make (Biquad::lp, 19000 - 6500 * d, 0.6, 0, sr), b);   // the small bump below, the soft end above
}
void tube (juce::AudioBuffer<float>& b, float d, double sr)
{
    const float g = dbToGain (0.5f + 25.0f * d), rest = 0.30f + 0.30f * d; const float follow = 1.0f - std::exp (-1.0f / (0.030f * (float) sr * 4)); float env[2] {};
    upFour (b, [&] (int ch, float* x, int n)
    {
        float e = env[ch & 1];
        for (int i = 0; i < n; ++i) { const float v = x[i] * g; e += (std::abs (v) - e) * follow; const float bias = rest + 0.22f * round2 (e), t0 = std::tanh (bias); x[i] = (std::tanh (v + bias) - t0) / (1.0f - t0 * t0) * (1.0f - 0.35f * bias); }   // it stands off the middle, and further off the louder it gets
        env[ch & 1] = e;
    });
    runFilter (Biquad::make (Biquad::hp, 9.0, 0.6, 0, sr), b);
}
void transformer (juce::AudioBuffer<float>& b, float d, double sr)
{
    const float g = dbToGain (1.0f + 20.0f * d), a = (float) std::exp (-twoPi * 38.0 / sr); const int ch = b.getNumChannels(), n = b.getNumSamples();
    juce::AudioBuffer<float> low (b); runFilter (Biquad::make (Biquad::lp, 800, 0.5, 0, sr), low); for (int c = 0; c < ch; ++c) b.addFrom (c, 0, low, c, 0, n, -1.0f);   // what passes by: the highs
    const int more = n + 512; low.setSize (ch, more, true, true);                              // (the core still holds something when the sound is over: letting go at once would click)
    for (int c = 0; c < ch; ++c) { auto* x = low.getWritePointer (c); float z = 0; for (int i = 0; i < more; ++i) x[i] = z += (x[i] - z) * (1.0f - a); }                       // what the core holds
    const auto core = [] (float v) { return 0.80f * round3 (v) + 0.20f * v / (1.0f + 0.05f * std::abs (v)); }; const float g1 = g * 1.5f, still = core (0.06f);
    upFour (low, [&] (int, float* x, int m) { for (int i = 0; i < m; ++i) x[i] = (core (x[i] * g1 + 0.06f) - still) / g1; });
    for (int c = 0; c < ch; ++c) { auto* x = low.getWritePointer (c); float z = 0; for (int i = 0; i < more; ++i) { const float v = x[i]; x[i] = (v - a * z) / (1.0f - a); z = v; } }
    for (int c = 0; c < ch; ++c) b.addFrom (c, 0, low, c, 0, n);
    runFilter (Biquad::make (Biquad::hp, 9.0, 0.6, 0, sr), b);
}
// FUZZ: the wave squared off hard, only what is new in the highs, as loud as the sound itself is at that moment
void fuzz (juce::AudioBuffer<float>& b, float amount, double sr)
{
    juce::AudioBuffer<float> f (b); const float up = 1.0f - std::exp (-1.0f / (0.0015f * (float) sr * 4)), down = 1.0f - std::exp (-1.0f / (0.035f * (float) sr * 4)); float env[2] {};
    upFour (f, [&] (int ch, float* x, int n) { float e = env[ch & 1]; for (int i = 0; i < n; ++i) { const float a = std::abs (x[i]); e += (a - e) * (a > e ? up : down); const float v = x[i] / (e + 1.0e-4f); x[i] = (round3 (v * 9.0f) + 0.45f * round3 ((v - 0.45f) * 14.0f)) * e; } env[ch & 1] = e; });
    runFilter (Biquad::make (Biquad::hp, 1900, 0.7, 0, sr), f); runFilter (Biquad::make (Biquad::hp, 1500, 0.6, 0, sr), f); runFilter (Biquad::make (Biquad::lp, 13500, 0.7, 0, sr), f);
    const float level = 1.9f * amount * amount + 0.5f * amount; for (int c = 0; c < b.getNumChannels(); ++c) b.addFrom (c, 0, f, c, 0, b.getNumSamples(), level);
}
// STEREO: one side a little later than the other. What is below 120 Hz stays in the middle, so a club's mono bass keeps its weight
void spread (juce::AudioBuffer<float>& b, float ms, double sr)
{
    const int by = juce::roundToInt (std::abs (ms) * 0.001 * sr); if (by < 1) return; ensureStereo (b); const int n = b.getNumSamples(), late = ms < 0 ? 0 : 1; b.setSize (2, n + by, true, true);
    juce::AudioBuffer<float> low (b); for (int r = 0; r < 2; ++r) { runFilter (Biquad::make (Biquad::lp, 120.0, 0.7071, 0, sr), low); low.reverse (0, low.getNumSamples()); }   // (there and back: nothing shifts in time)
    for (int c = 0; c < 2; ++c) b.addFrom (c, 0, low, c, 0, n + by, -1.0f);
    auto* x = b.getWritePointer (late); std::memmove (x + by, x, (size_t) n * sizeof (float)); juce::FloatVectorOperations::clear (x, by); for (int c = 0; c < 2; ++c) b.addFrom (c, 0, low, c, 0, n + by);
}
}
class Saturation final : public Effect
{
public:
    enum { driveKnob = 0, warmth, mixKnob, color, fuzz, stereo };
    Saturation() : Effect ("Saturation")
    {
        modes = { "Tape", "Tube", "Transformer" };
        addParam ("DRIVE", 0, 1, 0.4f, Unit::percent);
        addParam ("WARMTH", 0, 1, 0.55f, Unit::percent);
        addParam ("MIX", 0, 1, 0.8f, Unit::percent);
        addParam ("COLOR", -1, 1, 0, Unit::percent);                              // V13: what is louder before the saturation: left the lows, right the highs
        addParam ("FUZZ", 0, 1, 0, Unit::percent);
        addParam ("STEREO", -15, 15, 0, Unit::ms);
        knobOrder = { driveKnob, color, warmth, fuzz, stereo, mixKnob };
    }
    juce::String knobText (int i, const Param& at) const override
    {
        if (i == color) { const int v = juce::roundToInt (at.value * 100); return v == 0 ? juce::String ("Even") : (v < 0 ? "Lows " : "Highs ") + juce::String (std::abs (v)); }
        if (i == fuzz && at.value < 0.005f) return "Off";
        if (i == stereo) return std::abs (at.value) < 0.05f ? juce::String ("Off") : juce::String (std::abs (at.value), 1) + (at.value < 0 ? " ms L" : " ms R");
        return Effect::knobText (i, at);
    }
    // Up to V12 the three were nearly the same. A song made with those keeps that sound, until its type is chosen again
    bool asBefore = false;
    juce::ValueTree toTree() const override { auto t = Effect::toTree(); if (! asBefore) t.setProperty ("made", 13, nullptr); return t; }
    void fromTree (const juce::ValueTree& t) override { Effect::fromTree (t); asBefore = (int) t.getProperty ("made", 0) < 13; }
    void typeChosen (int m) override { asBefore = false; Effect::typeChosen (m); }
    double tailSeconds() const override { return std::abs (p (stereo)) * 0.001; }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        const float d = p (driveKnob), w = p (warmth), c = p (color);
        if (asBefore) before (b, sr);
        else if (rms (b) > 1.0e-7f)
        {
            const juce::AudioBuffer<float> dry (b); const float was = rms (b); const double tilt = c * 10.0;
            if (std::abs (c) > 0.004f) { runFilter (Biquad::make (Biquad::lowShelf, 260, 0.6, -tilt * 0.6, sr), b); runFilter (Biquad::make (Biquad::highShelf, 1500, 0.6, tilt, sr), b); }
            if (w > 0.01f) runFilter (Biquad::make (Biquad::lowShelf, 180, 0.7, w * 4.0, sr), b);
            if (mode == 0) satur::tape (b, d, sr); else if (mode == 1) satur::tube (b, d, sr); else satur::transformer (b, d, sr);
            if (std::abs (c) > 0.004f) { runFilter (Biquad::make (Biquad::lowShelf, 260, 0.6, tilt * 0.6 * 0.7, sr), b); runFilter (Biquad::make (Biquad::highShelf, 1500, 0.6, -tilt * 0.7, sr), b); }   // the sound itself stays nearly as it was: only what gets bent moves
            if (w > 0.01f) runFilter (Biquad::make (Biquad::highShelf, 7000, 0.7, -w * 6.0, sr), b);
            const float top = 1.08f * dry.getMagnitude (0, dry.getNumSamples());
            for (int turn = 0; turn < 2; ++turn)   // turning DRIVE up doesn't just make it louder, and it never gets spikier than it came in: what sticks out is rounded off
            {
                if (const float now = rms (b); now > 1.0e-6f) b.applyGain (1.0f + (was / now - 1.0f) * 0.92f);
                if (b.getMagnitude (0, b.getNumSamples()) > top) satur::upFour (b, [top] (int, float* x, int n) { const float from = 0.6f * top, room = 0.4f * top; for (int k = 0; k < n; ++k) if (const float a = std::abs (x[k]); a > from) x[k] = std::copysign (from + room * std::tanh ((a - from) / room), x[k]); });
            }
            if (p (fuzz) > 0.004f) satur::fuzz (b, p (fuzz), sr);
            mixDryWet (b, dry, p (mixKnob));
        }
        if (asBefore && p (fuzz) > 0.004f) satur::fuzz (b, p (fuzz) * p (mixKnob), sr);
        satur::spread (b, p (stereo), sr);
    }
private:
    void before (juce::AudioBuffer<float>& b, double sr) const
    {
        const float k = 1.0f + p (0) * 12.0f;
        const float bias = mode == 1 ? 0.18f : (mode == 2 ? 0.05f : 0.0f);
        if (p (1) > 0.01f) runFilter (Biquad::make (Biquad::lowShelf, 180, 0.7, p (1) * 4.0, sr), b);
        shape (b, p (2), 0.9f, [k, bias] (float x, int) { return (std::tanh (k * x + bias) - std::tanh (bias)) / std::tanh (k); });
        if (p (1) > 0.01f) runFilter (Biquad::make (Biquad::highShelf, 7000, 0.7, -p (1) * 6.0, sr), b);
    }
};

class Clipper final : public Effect
{
public:
    Clipper() : Effect ("Clipper")
    {
        modes = { "Soft", "Hard", "Analog" };
        addParam ("CEILING", -24, 0, -0.8f, Unit::db);
        addParam ("KNEE", 0, 1, 0.35f, Unit::percent);
        addParam ("GAIN", 0, 24, 4, Unit::db);
        mainKnob = 2;
    }
    void process (juce::AudioBuffer<float>& b, double) override
    {
        const float ceil = dbToGain (p (0)), knee = juce::jmax (0.001f, p (1)), gain = dbToGain (p (2));
        const int m = mode;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            auto* d = b.getWritePointer (ch);
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const float x = d[i] * gain / ceil;
                float y;
                if (m == 1) y = juce::jlimit (-1.0f, 1.0f, x);
                else if (m == 2) y = std::tanh (x * (1.0f + knee)) / std::tanh (1.0f + knee) * (x > 0 ? 1.0f : 0.97f);
                else
                {
                    const float ax = std::abs (x), start = 1.0f - knee;
                    y = ax <= start ? ax : start + (1.0f - start) * std::tanh ((ax - start) / juce::jmax (0.001f, 1.0f - start));
                    y = juce::jmin (y, 1.0f) * (x < 0 ? -1.0f : 1.0f);
                }
                d[i] = juce::jlimit (-1.0f, 1.0f, y) * ceil;
            }
        }
    }
};

// V18: six ways to hold a sound down, each of them with its own way of listening, its own speed and its own colour.
//   Clean   hears how loud it is, not the waves, and hears it a moment before: nothing gets bent, not even an 808, and no hit sticks out
//   Punchy  lets the hit through whole, then clamps down hard and lets go at once
//   Glue    the same hand on everything: soft at first, and slow to let go
//   Smooth  a lamp and an eye that sees it: it leans on the lows more than on the highs, and the longer it held, the slower it lets go
//   Tube    the louder, the harder it holds; warm, round and unhurried
//   Fast    catches the very first wave, and bites a little more the harder it works
class Compressor final : public Effect
{
public:
    enum { clean = 0, punchy, glue, smooth, tubes, fast };
    Compressor() : Effect ("Compressor")
    {
        modes = { "Clean", "Punchy", "Glue", "Smooth", "Tube", "Fast" };
        addParam ("THRESH", -60, 0, -18, Unit::db);
        addParam ("RATIO", 1, 20, 4, Unit::ratio);
        addParam ("GAIN", 0, 24, 3, Unit::db);
    }
    juce::ValueTree toTree() const override { auto t = Effect::toTree(); if (! asBefore) t.setProperty ("made", 18, nullptr); return t; }
    void fromTree (const juce::ValueTree& t) override { Effect::fromTree (t); asBefore = (int) t.getProperty ("made", 0) < 18; }
    void typeChosen (int m) override { asBefore = false; Effect::typeChosen (m); }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        if (asBefore) { before (b, sr); return; }
        const int n = b.getNumSamples(), chans = juce::jmin (2, b.getNumChannels()); const double T = p (0), slope = 1 - 1 / juce::jmax (1.0f, p (1)), makeup = dbToGain (p (2));
        auto speed = [&] (double ms) { return 1 - std::exp (-1 / (ms * .001 * sr)); }; auto dB = [] (double v) { return v > 1.0e-7 ? 20 * std::log10 (v) : -140.0; };
        auto bend = [&] (double level, double knee) { const double o = level - T; return o <= -knee / 2 ? 0.0 : o >= knee / 2 ? slope * o : slope * juce::square (o + knee / 2) / (2 * knee); };
        const double fall = std::exp (-1 / ((mode == punchy ? 10 : mode == glue ? 8 : mode == smooth ? 6 : mode == fast ? 5 : 13) * .001 * sr)), square = speed (4), squareDown = speed (30), low300 = speed (1000.0 / (twoPi * 300)), rest = speed (1000.0 / (twoPi * 9)); const int ahead = (int) (.012 * sr);
        double top = 0, loud[2] {}, low[2] {}, lamp = 0, g = 0, g1 = 0, memory = 0, still[2] {}, sub[2] {};
        struct Speeds { double up, down; } const at[] { { speed (3.5), speed (110) }, { speed (8), speed (45) }, { speed (6), speed (100) }, { speed (7), speed (70) }, { speed (9), speed (160) }, { speed (.8), speed (65) } }; const auto k = at[juce::jlimit (0, 5, mode)];
        const double learn = speed (mode == smooth ? 1400 : mode == tubes ? 420 : 700), forget = speed (mode == smooth ? 1000 : mode == fast ? 320 : mode == glue ? 600 : 2600), deep = speed (1000.0 / (twoPi * 95));
        for (int i = mode == clean ? -ahead : 0; i < n; ++i)   // (Clean: it is ready before the sound begins)
        {
            double x[2] {}, peak = 0; if (i >= 0) for (int c = 0; c < chans; ++c) { x[c] = b.getSample (c, i); peak = juce::jmax (peak, std::abs (x[c])); }
            if (mode == clean) for (int c = 0; c < chans; ++c) { const double q = i + ahead < n ? b.getSample (c, i + ahead) : 0; loud[c] += (q * q - loud[c]) * (q * q > loud[c] ? square : squareDown); }
            // what it hears, and how far it would hold that down
            double want = 0;
            if (mode == clean) { want = bend (dB (std::sqrt (1.35 * juce::jmax (loud[0], loud[1]))), 6); }
            else if (mode == smooth) { double s = 0; for (int c = 0; c < chans; ++c) { low[c] += (x[c] - low[c]) * low300; s = juce::jmax (s, std::abs (.5 * x[c] + .5 * low[c])); } top = juce::jmax (s, top * fall); lamp += (top - lamp) * k.up; want = bend (dB (lamp), 10); }
            else
            {
                top = juce::jmax (peak, top * fall); const double L = dB (top);
                if (mode == punchy) want = 1.22 * bend (L, 1); else if (mode == glue) want = bend (L, 5); else if (mode == fast) want = 1.10 * bend (L, 3); else { const double o = juce::jmax (0.0, L - T + 3); want = slope * o * o / (o + 7); }
            }
            // how fast it follows
            if (mode == punchy) { g1 += (want - g1) * (want > g1 ? k.up : k.down); g += (g1 - g) * (g1 > g ? k.up : k.down * 2); }
            else if (mode == clean) g += (want - g) * (want > g ? k.up : k.down);
            else
            {
                const double keep = mode == smooth ? .28 : mode == glue ? .30 : mode == fast ? .25 : .62; memory += (g - memory) * (g > memory ? learn : forget); g += (juce::jmax (want, juce::jmin (g, keep * memory)) - g) * (want > g ? k.up : k.down); if (mode == tubes && want > keep * memory) memory += (want - memory) * learn * .4;
            }
            if (i < 0) continue; const double held = std::pow (10.0, -g / 20);
            // the colour of what holds it
            for (int c = 0; c < chans; ++c)
            {
                double y = x[c] * held; if (mode == smooth || mode == tubes || mode == glue) { sub[c] += (y - sub[c]) * deep; const double q = sub[c]; y -= (mode == smooth ? 1.7 : mode == tubes ? 1.0 : .5) * q * q * q / (1 + 5 * q * q); }   // (the iron in them: the very lows get a little rounder)
                if (mode == smooth) { const double e = .020 * y * y; still[c] += (e - still[c]) * rest; y += e - still[c] - .24 * y * y * y / (1 + 2 * y * y); }
                else if (mode == glue) y -= .14 * y * y * y / (1 + 2 * y * y);
                else if (mode == tubes) { const double e = (.12 + .011 * g) * y * y / (1 + std::abs (y)); still[c] += (e - still[c]) * rest; y = y + e - still[c]; y -= .30 * y * y * y / (1 + 1.6 * y * y); }
                else if (mode == fast) { const double m = juce::jmin (1.0, g / 14); y -= (.12 + 1.1 * m) * y * y * y / (1 + 3.5 * y * y); }
                b.setSample (c, i, (float) (y * makeup));
            }
        }
    }
private:
    bool asBefore = false;
    void before (juce::AudioBuffer<float>& b, double sr)   // as it was up to V17
    {
        const int way = juce::jlimit (0, 2, mode); const double atk[] { 2.0, 12.0, 25.0 }, rel[] { 80.0, 120.0, 300.0 };
        const double a = std::exp (-1.0 / (atk[way] * 0.001 * sr)), r = std::exp (-1.0 / (rel[way] * 0.001 * sr));
        const float thr = p (0), ratio = p (1), makeup = dbToGain (p (2));
        double env = 0;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            float peak = 0;
            for (int ch = 0; ch < b.getNumChannels(); ++ch) peak = juce::jmax (peak, std::abs (b.getSample (ch, i)));
            env = peak > env ? a * env + (1 - a) * peak : r * env + (1 - r) * peak;
            const float db = juce::Decibels::gainToDecibels ((float) env, -120.0f);
            const float over = db - thr;
            const float reduce = over > 0 ? over - over / ratio : 0.0f;
            const float g = dbToGain (-reduce) * makeup;
            for (int ch = 0; ch < b.getNumChannels(); ++ch) b.setSample (ch, i, b.getSample (ch, i) * g);
        }
    }
};

// V17: three lanes, and each of them is Clean, Punchy, Glue, Gentle or OTT (MultiLanes.h, shared with Triad). The lanes' own modes, three hidden values at the end, decide the sound; `mode` is the one last
// chosen for all three
class Multiband final : public Effect
{
public:
    enum { depth = 0, time, upward, in, out, downward, gain0, lo0 = 9, hi0 = 12, mode0 = multiband::mode0 };   // (bands: 0 high, 1 mid, 2 low, as they stand on the page)
    Multiband() : Effect ("Multiband")
    {
        for (auto* n : multilanes::names) modes.add (n);
        addParam ("DEPTH", 0, 1, 0.6f, Unit::percent);
        addParam ("TIME", 0.1f, 2, 1, Unit::percent);
        addParam ("UPWARD", 0, 2, 1, Unit::percent);
        addParam ("IN", -24, 24, 0, Unit::db);
        addParam ("OUT", -24, 24, 0, Unit::db);
        addParam ("DOWNWARD", 0, 2, 1, Unit::percent);
        for (auto n : { "HIGH", "MID", "LOW" }) addParam (n, -24, 24, 0, Unit::db);
        for (auto n : { "HIGH LIFT", "MID LIFT", "LOW LIFT" }) { addParam (n, -60, -6, -32, Unit::db); params.back().hidden = true; }
        for (auto n : { "HIGH HOLD", "MID HOLD", "LOW HOLD" }) { addParam (n, -48, 0, -19, Unit::db); params.back().hidden = true; }
        for (auto n : { "HIGH MODE", "MID MODE", "LOW MODE" }) { addParam (n, 0, (float) multilanes::numModes - 1.0f, (float) multilanes::clean, Unit::plain); params.back().hidden = true; }
        mainKnob = 0;
    }
    void typeChosen (int m) override { for (int b = 0; b < 3; ++b) multiband::standLines (*this, b, juce::jlimit (0, multilanes::numModes - 1, m)); allAre (m); }   // all three at once, always
    void allAre (int m) { Effect::typeChosen (m); for (int b = 0; b < 3; ++b) params[(size_t) (mode0 + b)].value = (float) mode; }
    bool knobQuiet (int i) const override { if (i != upward) return false; for (int b = 0; b < 3; ++b) if (multilanes::lifts (multiband::laneMode (*this, b))) return false; return true; }
    void fromTree (const juce::ValueTree& t) override
    {
        Effect::fromTree (t);
        if (! t.hasProperty ("p3"))   // saved before V12: one amount for each band
        {
            const Multiband fresh; params = fresh.params;
            params[depth].value = juce::jlimit (0.0f, 1.0f, ((float) t.getProperty ("p0", 0.3f) + (float) t.getProperty ("p1", 0.45f) + (float) t.getProperty ("p2", 0.2f)) / 3.0f);
        }
        if (! t.hasProperty ("p" + juce::String ((int) mode0))) allAre (multilanes::fromBefore ((int) t.getProperty ("mode", 0)));   // saved before V17: OTT or Gentle, all of it
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        b.applyGain (dbToGain (p (in)));
        juce::AudioBuffer<float> low (b), mid (b), high (b);
        lrFilter (low, false, multilanes::lowSplit, sr, false);  lrAllpass (low, multilanes::highSplit, sr, false);
        lrFilter (mid, true, multilanes::lowSplit, sr, false);   lrFilter (mid, false, multilanes::highSplit, sr, false);
        lrFilter (high, true, multilanes::lowSplit, sr, false);  lrFilter (high, true, multilanes::highSplit, sr, false);
        juce::AudioBuffer<float>* bands[] { &high, &mid, &low }; const multilanes::Knobs knobs = multiband::knobs (*this);
        for (int k = 0; k < 3; ++k)
        {
            auto& band = *bands[k]; multilanes::Lane lane; lane.prepare (sr, k); lane.set (multiband::laneMode (*this, k), knobs); const double hold = p (hi0 + k), lift = p (lo0 + k), gain = p (gain0 + k);
            for (int i = 0; i < band.getNumSamples(); ++i)
            {
                double v = 0; for (int ch = 0; ch < band.getNumChannels(); ++ch) v = juce::jmax (v, (double) std::abs (band.getSample (ch, i)));
                const float amp = dbToGain ((float) (lane.next (v, hold, lift) + gain)); for (int ch = 0; ch < band.getNumChannels(); ++ch) band.setSample (ch, i, band.getSample (ch, i) * amp);
            }
        }
        const float o = dbToGain (p (out));
        for (int ch = 0; ch < b.getNumChannels(); ++ch) { b.copyFrom (ch, 0, low, ch, 0, b.getNumSamples()); b.addFrom (ch, 0, mid, ch, 0, b.getNumSamples()); b.addFrom (ch, 0, high, ch, 0, b.getNumSamples()); b.applyGain (ch, 0, b.getNumSamples(), o); }
    }
};

// Modulated short delays: chorus, flanger, hyper/dimension.
void modDelay (juce::AudioBuffer<float>& b, double sr, double baseMs, double depthMs, double rateHz, double feedback,
               float mix, int voices, double stereoPhase, double dryMs = 0.0)
{
    ensureStereo (b);
    juce::AudioBuffer<float> dry (b);
    const int n = b.getNumSamples(), late = juce::roundToInt (dryMs * 0.001 * sr);   // dryMs: the original is this much later too, and the result that much earlier: the original stays in time, the copies come before and after it
    const int size = (int) (sr * 0.08) + 4;
    for (int ch = 0; ch < 2; ++ch)
    {
        std::vector<float> line ((size_t) size, 0.0f);
        int w = 0;
        auto* d = b.getWritePointer (ch);
        float fb = 0;
        for (int i = 0; i < n + late; ++i)
        {
            const float in = i < n ? dry.getSample (ch, i) : 0.0f;
            line[(size_t) w] = in + fb * (float) feedback;
            float sum = 0;
            for (int v = 0; v < voices; ++v)
            {
                const double ph = twoPi * rateHz * i / sr + v * twoPi / voices + ch * stereoPhase;
                const double delay = (baseMs + depthMs * 0.5 * (1.0 + std::sin (ph)) + v * 1.3) * 0.001 * sr;
                sum += readDelay (line, w, juce::jlimit (1.0, (double) size - 2, delay));
            }
            sum /= (float) voices;
            fb = sum;
            if (i >= late) d[i - late] = sum;
            w = (w + 1) % size;
        }
    }
    mixDryWet (b, dry, mix);
}

// a value between two samples of a finished sound: twelve points, the highs stay (before the sound: silence)
struct Reading
{
    static constexpr int points = 12, phases = 256; std::vector<float> w; Reading() : w ((size_t) (points * (phases + 1)))
    {
        for (int q = 0; q <= phases; ++q) { double sum = 0; for (int k = 0; k < points; ++k) { const double x = k - points / 2 + 1 - (double) q / phases, a = x / (points / 2.0), s = std::abs (x) < 1e-9 ? 1.0 : std::sin (juce::MathConstants<double>::pi * x) / (juce::MathConstants<double>::pi * x), c = std::abs (a) >= 1 ? 0.0 : 0.42 + 0.5 * std::cos (juce::MathConstants<double>::pi * a) + 0.08 * std::cos (twoPi * a); w[(size_t) (q * points + k)] = (float) (s * c); sum += s * c; } for (int k = 0; k < points; ++k) w[(size_t) (q * points + k)] /= (float) sum; }
    }
    float operator() (const float* d, int n, double at) const
    {
        const double f = std::floor (at); const int i = (int) f - points / 2 + 1; if (i + points <= 0 || i >= n) return 0.0f; const double ph = (at - f) * phases; const int q = (int) ph; const float u = (float) (ph - q); const float *a = w.data() + q * points, *b = a + points; float s = 0;
        if (i >= 0 && i + points <= n) { for (int k = 0; k < points; ++k) s += d[i + k] * (a[k] + (b[k] - a[k]) * u); return s; } for (int k = 0; k < points; ++k) if (const int j = i + k; j >= 0 && j < n) s += d[j] * (a[k] + (b[k] - a[k]) * u); return s;
    }
};
// ---- Vintage (V18, his idea of 29 Dec, 15:45): what an old machine does to a sound. DRIFT: the pitch wanders slowly; WOBBLE: a tape that does not run quite round, with a little flutter; WARMTH: fuller below, softer on top, a little
// saturated. wide: left and right wander each on their own. As loud as it came in ----
double wander (double t, unsigned seed)                                                // a smooth walk between -1 and 1, one step a unit
{
    auto h = [seed] (long i) { unsigned x = (unsigned) i * 374761393u + seed * 668265263u; x = (x ^ (x >> 13)) * 1274126177u; return ((x ^ (x >> 16)) & 0xffffff) / (double) 0x7fffff - 1.0; }; const double f = std::floor (t), u = t - f, e = u * u * u * (u * (u * 6 - 15) + 10); return h ((long) f) * (1 - e) + h ((long) f + 1) * e;
}
void aged (juce::AudioBuffer<float>& b, double sr, double drift, double wobble, double warmth, bool wide)
{
    const float was = rms (b); if (was < 1.0e-7f) return; const int n = b.getNumSamples(); static const Reading read; const bool moves = drift > 0.003 || wobble > 0.003;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
    {
        auto* d = b.getWritePointer (ch); const unsigned own = 17u + (wide ? 31u * (unsigned) ch : 0u);
        if (moves)
        {
            const std::vector<float> in (d, d + n); double late = 0, step = 0; constexpr int hop = 16; for (int i = 0; i < n; ++i)
            {
                if (i % hop == 0)   // how far off the pitch is, in cents
                {
                    const double t = i / sr, turn = t * 1.05 + 0.10 * wander (t * 0.35, 77), slow = 34 * drift * (0.75 * wander (t * 0.42 + 3, own) + 0.45 * wander (t * 1.05 + 9, own + 5)), wow = wobble * (26 * std::sin (twoPi * turn) * (0.8 + 0.35 * wander (t * 0.6, 41)) + 7 * std::sin (twoPi * 2 * turn + 1.1)), flutter = wobble * 4.5 * std::sin (twoPi * 6.7 * t + 1.5 * wander (t * 2, 91));
                    step = std::pow (2.0, (1 - std::exp (-t / 0.09)) * (slow + wow + flutter) / 1200) - 1;
                }
                late -= step; d[i] = read (in.data(), n, i - late);
            }
        }
        if (warmth > 0.003)
        {
            const float peak = juce::jmax (1.0e-6f, b.getMagnitude (ch, 0, n)); const double k = (0.35 + 1.5 * warmth) / peak, off = 0.16 * warmth, zero = std::tanh (off); juce::AudioBuffer<float> one (&d, 1, n); runFilter (Biquad::make (Biquad::lowShelf, 210, 0.70710678, 2.6 * warmth, sr), one);
            satur::upFour (one, [k, off, zero] (int, float* x, int m) { for (int i = 0; i < m; ++i) x[i] = (float) ((std::tanh (x[i] * k + off) - zero) / k); });
            runFilter (Biquad::make (Biquad::highShelf, juce::jmin (4200.0, sr * 0.45), 0.70710678, -5.0 * warmth, sr), one); runFilter (Biquad::make (Biquad::lp, juce::jmin (juce::jmap (std::pow (warmth, 0.7), 19000.0, 6800.0), sr * 0.45), 0.62, 0, sr), one); runFilter (Biquad::make (Biquad::hp, 6, 0.70710678, 0, sr), one);
        }
    }
    if (const float now = rms (b); now > 1.0e-7f) b.applyGain (was / now);
}
// ---- Vintage Chorus: the way the string machines of the seventies did it, and not the ordinary chorus with an old sound on top (his 29 Dec, 23:15: they must work differently): three lines, a third of a turn apart, each of them moved by a slow
// and by a quick wave at once; so there is always one that goes up, one that comes down, one that turns round, and the whole sound shimmers instead of sweeping. Darker than what goes in. What is under 110 Hz stays as it is: an 808 keeps its body.
// wide: every side hears other lines ----
void strings (juce::AudioBuffer<float>& b, double sr, double rate, double depth, double mix, bool wide)
{
    ensureStereo (b); const float was = rms (b); if (was < 1.0e-7f || mix < 0.0005) return; const int n = b.getNumSamples(); static const Reading read; const double k = 1.0 - std::exp (-twoPi * 110.0 / sr), slow = 0.75 * rate, quick = 6.0 * std::pow (juce::jmax (0.02, rate) / 0.8, 0.4), far = 2.0 * depth * juce::jmin (1.6, std::pow (0.8 / juce::jmax (0.05, rate), 0.6)), shake = 0.17 * 2.0 * depth;
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* d = b.getWritePointer (ch); std::vector<float> low ((size_t) n), in ((size_t) n), out ((size_t) n, 0.0f); { double a = 0, c = 0; for (int i = 0; i < n; ++i) { a += (d[i] - a) * k; c += (a - c) * k; low[(size_t) i] = (float) c; in[(size_t) i] = d[i] - (float) c; } }
        std::vector<float> line = in; { juce::AudioBuffer<float> one (1, n); one.copyFrom (0, 0, line.data(), n); runFilter (Biquad::make (Biquad::lp, juce::jmin (8500.0, sr * 0.45), 0.62, 0, sr), one); for (int i = 0; i < n; ++i) { const double x = one.getSample (0, i); line[(size_t) i] = (float) (x - 0.06 * x * x * x / (1.0 + 0.4 * x * x)); } }
        static constexpr double near_[2][3] { { 1.0, 0.75, 0.55 }, { 0.55, 0.75, 1.0 } }, apart[2][3] { { 1.0, 0.62, 0.0 }, { 0.0, 0.62, 1.0 } }; double all = 0; for (int v = 0; v < 3; ++v) all += juce::square (wide ? apart[ch][v] : near_[ch][v]);
        for (int v = 0; v < 3; ++v)
        {
            const double gain = (wide ? apart[ch][v] : near_[ch][v]) / std::sqrt (all); if (gain < 1.0e-6) continue; const double turn = v / 3.0 + (wide && ch == 1 ? 0.21 : 0.0);
            auto lateAt = [&] (int i) { const double t = i / sr; return (5.6 + 0.9 * v + 1.7 * far * std::sin (twoPi * (slow * t + turn)) + shake * std::sin (twoPi * (quick * t + 2 * turn))) * 0.001 * sr; }; constexpr int hop = 8; double from = lateAt (0); for (int i = 0; i < n; i += hop) { const double to = lateAt (i + hop), step = (to - from) / hop; for (int q = 0; q < juce::jmin (hop, n - i); ++q) out[(size_t) (i + q)] += (float) (gain * read (line.data(), n, i + q - juce::jmax (0.5, from + step * q))); from = to; }
        }
        const double dry = std::cos (mix * juce::MathConstants<double>::halfPi), wet = std::sin (mix * juce::MathConstants<double>::halfPi); for (int i = 0; i < n; ++i) d[i] = low[(size_t) i] + (float) (dry * in[(size_t) i] + wet * out[(size_t) i]);
    }
    if (const float now = rms (b); now > 1.0e-7f) b.applyGain (was / now);
}
// A copy that is a little out of tune all the time (Vintage Hyper), as the racks of the eighties made it: it reads a little faster or slower than the sound goes; when it has run too far it jumps back, to the place where the wave looks most like
// the one it leaves, and fades over. cents (t): how far it is off. late: where it begins (ms)
std::vector<float> offTune (const std::vector<float>& in, double sr, double late, const std::function<double (double)>& cents)
{
    static const Reading read; const int n = (int) in.size(), fade = juce::roundToInt (0.030 * sr); const double least = 0.0012 * sr, most = 0.0165 * sr; std::vector<float> out ((size_t) n); double at = late * 0.001 * sr, old = 0, step = 0; int left = 0;
    auto alike = [&] (int i, double a, double c) { double x = 0, aa = 1.0e-9, cc = 1.0e-9; const int len = juce::roundToInt (0.012 * sr); for (int q = 0; q < len; q += 3) { const int p1 = (int) (i + q - a), p2 = (int) (i + q - c); if (p1 < 0 || p2 < 0 || p1 >= n || p2 >= n) continue; const double u = in[(size_t) p1], w = in[(size_t) p2]; x += u * w; aa += u * u; cc += w * w; } return x / std::sqrt (aa * cc); };
    for (int i = 0; i < n; ++i)
    {
        if (i % 16 == 0) step = std::pow (2.0, cents (i / sr) / 1200) - 1; at -= step; old -= step;
        if (left == 0 && ((step > 0 && at < least) || (step < 0 && at > most))) { const double way = step > 0 ? 1 : -1; double best = -2, jump = 0.010 * sr; for (double j = 0.0062 * sr; j < 0.0145 * sr; j += sr / 24000.0) if (const double q = alike (i, at, at + way * j); q > best) { best = q; jump = j; } old = at; at += way * jump; left = fade; }
        float y = read (in.data(), n, i - at); if (left > 0) { const float w = (float) left / (float) fade; y = y * (1.0f - w) + w * read (in.data(), n, i - old); --left; } out[(size_t) i] = y;
    }
    return out;
}
// ---- Chorus. 60 I, 60 II and 60 I+II (29 Dec 05:58, his favourite chorus): as the one in an analog synth of 1982 measures (written for this one, from what has been published about it): one triangle, two delay lines
// that go against each other, 1.66 to 5.35 ms, 0.513 times a second (I) or 0.863 (II); both buttons: 9.75 times a second, only 3.3 to 3.7 ms, both sides together. The copies are darker than what goes in (3 dB less at
// 4 kHz, 12 at 8.5) and at the middle of MIX 2 dB louder than the sound itself: his recordings of 29 Dec, 23:42, measured. V20 (30 Dec, 23:41: "I just want the mode to change"): choosing a type leaves every knob where it is.
// The speed is all that I and II differ in, so each 60 has its own: with RATE where a new one has it (0.8) it runs exactly as fast as the original, and RATE makes it faster or slower from there; the number says how fast it really is.
// With DEPTH and MIX at 50 % they are the original too ----
class Chorus final : public Effect
{
public:
    Chorus() : Effect ("Chorus")
    {
        modes = { "Classic", "Wide", "60 I", "60 II", "60 I+II", "Vintage Classic", "Vintage Wide" }; modeOrder = { 0, 1, 5, 6, 2, 3, 4 };
        addParam ("RATE", 0.05f, 10, 0.8f, Unit::hz, true); params.back().timed = true;
        addParam ("DEPTH", 0, 1, 0.35f, Unit::percent);
        addParam ("MIX", 0, 1, 0.25f, Unit::percent);
        addParam ("DRIFT", 0, 1, 0.45f, Unit::percent); addParam ("WOBBLE", 0, 1, 0.35f, Unit::percent); addParam ("WARMTH", 0, 1, 0.5f, Unit::percent);   // (Vintage only)
        mainKnob = 1;
    }
    static bool sixty (int m) { return m >= 2 && m <= 4; } bool knobUsed (int i) const override { return i < 3 || mode > 4; }
    static float times (int m) { static const float speeds[] { 0.513f, 0.863f, 9.75f }; return sixty (m) ? speeds[m - 2] / 0.8f : 1.0f; } float speedAt (const Param& q) const { return q.note > 0 ? q.value : juce::jlimit (0.02f, 20.0f, q.value * times (mode)); }
    juce::String knobText (int i, const Param& at) const override { if (i != 0 || at.note > 0) return Effect::knobText (i, at); auto q = at; q.value = speedAt (at); return Effect::knobText (i, q); }
    bool readKnob (int i, Param& q, const juce::String& typed) const override { if (! q.read (typed)) return false; if (i == 0 && q.note == 0) q.value = juce::jlimit (q.min, q.max, q.value / times (mode)); return true; }
    juce::ValueTree toTree() const override { auto t = Effect::toTree(); t.setProperty ("made", 20, nullptr); return t; }
    void fromTree (const juce::ValueTree& t) override { Effect::fromTree (t); if ((int) t.getProperty ("made", 0) < 20 && sixty (mode) && params[0].note == 0) params[0].value = juce::jlimit (params[0].min, params[0].max, params[0].value / times (mode)); }   // (V17 to V19 kept the speed itself: it runs as fast as it did)
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        if (mode > 4) { strings (b, sr, p (0), p (1), p (2), mode == 6); aged (b, sr, p (3), p (4), p (5), mode == 6); return; } if (mode < 2) { modDelay (b, sr, 7.0, 1.0 + p (1) * 8.0, p (0), 0.0, p (2), mode == 1 ? 3 : 2, mode == 1 ? 1.6 : 0.8); return; }
        ensureStereo (b); static const Reading read; const int n = b.getNumSamples(); const bool both = mode == 4; const double rate = speedAt (params[0]), m = p (2), half = 1.0 - std::abs (2.0 * m - 1.0), k = 1.0 - 0.38 * half, dry = k * juce::jmin (1.0, 2.0 - 2.0 * m), wet = k * juce::jmin (1.0, 2.0 * m) * (1.0 + 0.265 * half), way = (both ? 0.2 : 1.845) * p (1) * 2.0, middle = juce::jmax (3.505, way + 0.35);
        for (int ch = 0; ch < 2; ++ch)
        {
            // into the line and out of it again: two gentle filters, and a line that gives way a little when it is loud
            std::vector<float> in ((size_t) n); auto* d = b.getWritePointer (ch); auto low = Biquad::make (Biquad::lp, juce::jmin (4600.0, sr * 0.45), 0.60, 0, sr), after = Biquad::make (Biquad::lp, juce::jmin (11500.0, sr * 0.45), 0.80, 0, sr); double a1 = 0, a2 = 0, b1 = 0, b2 = 0;
            auto run = [] (const Biquad& q, double x, double& z1, double& z2) { const double y = q.b0 * x + z1; z1 = q.b1 * x - q.a1 * y + z2; z2 = q.b2 * x - q.a2 * y; return y; };
            double under = 0; const double deep = 1.0 - std::exp (-twoPi * 31.0 / sr);   // (the line does not let the very lowest through: under 31 Hz it fades)
            for (int i = 0; i < n; ++i) { under += (d[i] - under) * deep; const double x = run (low, d[i] - under, a1, a2); in[(size_t) i] = (float) (x - 0.045 * x * x * x / (1.0 + 0.3 * x * x)); }
            const double turn = ch == 0 || both ? 0.0 : 0.5; auto lateAt = [&] (int i) { const double s = std::sin (twoPi * (turn + rate * i / sr)); return (middle + way * (both ? s : std::asin (0.985 * s) / 1.3974)) * 0.001 * sr; };
            constexpr int hop = 16; double from = lateAt (0); for (int i = 0; i < n; i += hop) { const double to = lateAt (i + hop), step = (to - from) / hop; for (int q = 0; q < juce::jmin (hop, n - i); ++q) d[i + q] = (float) (dry * d[i + q] + wet * run (after, read (in.data(), n, i + q - from - step * q), b1, b2)); from = to; }
        }
    }
};

class Flanger final : public Effect
{
public:
    Flanger() : Effect ("Flanger")
    {
        modes = { "Classic", "Through-zero" };
        addParam ("RATE", 0.02f, 4, 0.4f, Unit::hz, true); params.back().timed = true;
        addParam ("FEEDBACK", 0, 1, 0.5f, Unit::percent);
        addParam ("MIX", 0, 1, 0.3f, Unit::percent);
        mainKnob = 1;
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        modDelay (b, sr, 0.6, 4.0, p (0), p (1) * 0.9, p (2), 1, 0.5, mode == 1 ? 2.6 : 0.0);   // Through-zero (V16): the original in the middle of the sweep, 0.6 .. 4.6 ms: the copy passes it twice a turn
    }
};

// ---- Hyper / Dimension, as he wants it since 29 Dec 05:45: two effects in one, each with its own MIX (what each of them does is told in every manual of such an effect; the numbers and the way it is written are our own).
// Hyper: up to seven copies, a few thousandths of a second late, each of them drifting sharp and flat on its own way: RATE how fast, DETUNE how far, UNISON how many (0: off).
// Dimension: four short repeats that swell slowly; what they add on the left they take away on the right, so all of it is width and the middle stays as it was. SIZE how late they are.
// The low end under 110 Hz goes around both of them: a bass that is copied a little late cancels itself out ----
class Hyper final : public Effect
{
public:
    enum { detune, size, mixH, rate, unison, mixD, drift, wobble, warmth };                             // (the first three are where V17 and before had DETUNE, SIZE and MIX)
    bool asBefore = false;                                                       // a song from V17 or before: it keeps its sound and its three knobs until a type is chosen
    Hyper() : Effect ("Hyper / Dimension")
    {
        modes = { "Wide", "Classic", "Vintage Classic", "Vintage Wide" }; modeOrder = { 1, 0, 2, 3 };   // how far the copies stand apart; Vintage: the same out of an old machine (`aged`)
        addParam ("DETUNE", 0, 1, 0.30f, Unit::percent);
        addParam ("SIZE", 0, 1, 0.50f, Unit::percent);
        addParam ("HYPER MIX", 0, 1, 0.50f, Unit::percent);
        addParam ("RATE", 0.05f, 8, 0.6f, Unit::hz, true); params.back().timed = true;
        addParam ("UNISON", 0, 7, 4, Unit::count); params.back().steps = 7;
        addParam ("DIMENSION MIX", 0, 1, 0.30f, Unit::percent); addParam ("DRIFT", 0, 1, 0.45f, Unit::percent); addParam ("WOBBLE", 0, 1, 0.35f, Unit::percent); addParam ("WARMTH", 0, 1, 0.5f, Unit::percent);
        order();
    }
    void order() { if (asBefore) knobOrder = { detune, size, mixH, rate, unison, mixD, drift, wobble, warmth }; else knobOrder = { rate, detune, unison, mixH, size, mixD, drift, wobble, warmth }; } bool wide() const { return mode == 0 || mode == 3; }
    juce::String knobName (int i) const override { return asBefore && i == mixH ? juce::String ("MIX") : Effect::knobName (i); }
    bool knobUsed (int i) const override { return asBefore ? i <= mixH : i < drift || mode > 1; }
    void typeChosen (int m) override { if (asBefore) { asBefore = false; for (int i : { (int) rate, (int) unison, (int) mixD }) params[(size_t) i].value = params[(size_t) i].def; order(); } Effect::typeChosen (m); }
    juce::ValueTree toTree() const override { auto t = Effect::toTree(); if (! asBefore) t.setProperty ("made", 18, nullptr); return t; }
    void fromTree (const juce::ValueTree& t) override { Effect::fromTree (t); asBefore = (int) t.getProperty ("made", 0) < 18; order(); }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        if (asBefore) { modDelay (b, sr, 4.0 + p (size) * 22.0, 0.5 + p (detune) * 3.0, 0.9 + p (detune) * 2.0, 0.0, p (mixH), mode == 0 ? 5 : 3, 2.1); return; }
        ensureStereo (b); const int n = b.getNumSamples(), voices = juce::jlimit (0, 7, juce::roundToInt (p (unison))); static const Reading read;
        std::vector<float> low[2], high[2]; const double k = 1.0 - std::exp (-twoPi * 110.0 / sr);
        for (int ch = 0; ch < 2; ++ch) { low[ch].resize ((size_t) n); high[ch].resize ((size_t) n); const auto* d = b.getReadPointer (ch); double a = 0, c = 0; for (int i = 0; i < n; ++i) { a += (d[i] - a) * k; c += (a - c) * k; low[ch][(size_t) i] = (float) c; high[ch][(size_t) i] = d[i] - (float) c; } }
        if (const double m = p (mixH); voices > 0 && m > 0.0005)
        {
            static const double speeds[] { 1.0, 0.83, 1.19, 0.71, 1.37, 0.91, 1.09 }, lates[] { 0.7, 2.9, 1.6, 4.3, 3.6, 5.2, 2.2 };
            const double r = juce::jmax (0.02, (double) p (rate)), amount = std::pow ((double) p (detune), 1.4), way = juce::jmin (16.0, 26.0 * amount * std::pow (0.6 / r, 0.6)), spread = wide() ? 1.0 : 0.5, dry = std::cos (m * juce::MathConstants<double>::halfPi), wet = std::sin (m * juce::MathConstants<double>::halfPi) / std::sqrt ((double) voices), deep = (1 - dry) / voices, k2 = 1.0 - std::exp (-twoPi * 260.0 / sr);   // (up high the copies add up as noise does, down low, where a wave is much longer than they are late, as one sound: the level stays the same)
            std::vector<float> out[2]; for (auto& o : out) o.assign ((size_t) n, 0.0f);
            for (int v = 0; v < voices; ++v)
            {
                const int pair = v / 2, pairs = (voices + 1) / 2; const bool middle = v == voices - 1 && voices % 2 == 1; const double pos = middle ? 0.0 : (v % 2 ? 1 : -1) * spread * (1.0 - (double) pair / pairs), begin = 0.17 + v * 0.381966;
                if (mode > 1)   // Vintage: it does not sweep; it is out of tune all the time, half of them too high, half too low, and wanders a little round that place, RATE says how quickly
                {
                    static const double off[] { 1.0, -1.0, 0.62, -0.68, 0.35, -0.31, 0.12 }; const double much = 2.0 + 34.0 * std::pow ((double) p (detune), 1.25), own = off[v] * much; std::vector<float> mid ((size_t) n); for (int i = 0; i < n; ++i) mid[(size_t) i] = 0.5f * (high[0][(size_t) i] + high[1][(size_t) i]);
                    const auto copy = offTune (mid, sr, 2.0 + 13.0 * std::fmod (begin, 1.0), [&] (double t) { return own * (1.0 + 0.30 * wander (t * 1.6 * r + 5 * v, 300u + (unsigned) v)); }); for (int ch = 0; ch < 2; ++ch) { const float gain = (float) (std::sqrt (2.0) * (ch == 0 ? std::cos ((pos + 1) * juce::MathConstants<double>::pi / 4) : std::sin ((pos + 1) * juce::MathConstants<double>::pi / 4))); for (int i = 0; i < n; ++i) out[ch][(size_t) i] += gain * copy[(size_t) i]; }
                }
                for (int ch = 0; ch < 2; ++ch)
                {
                    if (mode > 1) break; const double gain = std::sqrt (2.0) * (ch == 0 ? std::cos ((pos + 1) * juce::MathConstants<double>::pi / 4) : std::sin ((pos + 1) * juce::MathConstants<double>::pi / 4)); if (gain < 1e-6) continue; const double turn = begin + (middle && ch == 1 ? 0.5 : 0.0); const auto* d = high[ch].data(); auto* o = out[ch].data();
                    // (out and back at an even speed, softly round at both ends: a copy is a little too high for a while, then a little too low)
                    auto lateAt = [&] (int i) { return (lates[v] * (0.35 + 0.65 * spread) + way * (0.5 + 0.5 * std::asin (0.94 * std::sin (twoPi * (turn + r * speeds[v] * i / sr))) / 1.2226)) * 0.001 * sr; }; constexpr int hop = 16; double from = lateAt (0); for (int i = 0; i < n; i += hop) { const double to = lateAt (i + hop), step = (to - from) / hop; for (int q = 0; q < juce::jmin (hop, n - i); ++q) o[i + q] += (float) gain * read (d, n, i + q - from - step * q); from = to; }
                }
            }
            for (int ch = 0; ch < 2; ++ch) { double under = 0; for (int i = 0; i < n; ++i) { const double o = out[ch][(size_t) i]; under += (o - under) * k2; high[ch][(size_t) i] = (float) (dry * high[ch][(size_t) i] + deep * under + wet * (o - under)); } }
        }
        if (const double m = p (mixD); m > 0.0005)
        {
            static const double parts[] { 0.31, 0.52, 0.77, 1.0 }, signs[] { 1, -1, -1, 1 }, swells[] { 0.43, 0.61, 0.53, 0.37 }; const double latest = 2.5 + 40.0 * std::pow ((double) p (size), 1.3), keep = 1.0 / std::sqrt (1.0 + 0.5 * m * m); std::vector<float> mid ((size_t) n), side ((size_t) n, 0.0f);
            for (int i = 0; i < n; ++i) mid[(size_t) i] = 0.5f * (high[0][(size_t) i] + high[1][(size_t) i]);
            if (mode > 1)   // Vintage: two lines that move against each other, slowly and evenly, as in the old racks; again only between the sides, so nothing is lost in mono
            {
                auto tri = [] (double x) { x -= std::floor (x); return 4 * std::abs (x - 0.5) - 1; }; for (int e = 0; e < 2; ++e) { constexpr int hop = 16; auto lateAt = [&] (int i) { return juce::jmax (0.4, (e ? 0.86 : 0.38) * latest + (e ? -1 : 1) * juce::jmin (1.3, 0.3 * latest) * tri (0.5 * i / sr)) * 0.001 * sr; }; double from = lateAt (0); for (int i = 0; i < n; i += hop) { const double to = lateAt (i + hop), step = (to - from) / hop; for (int q = 0; q < juce::jmin (hop, n - i); ++q) side[(size_t) (i + q)] += (e ? -0.95f : 0.95f) * read (mid.data(), n, i + q - from - step * q); from = to; } }
            }
            else for (int q = 0; q < 4; ++q) { const double late = parts[q] * latest * 0.001 * sr; for (int i = 0; i < n; ++i) side[(size_t) i] += (float) (0.65 * signs[q] * (0.72 + 0.28 * std::sin (twoPi * (swells[q] * i / sr + q * 0.27)))) * read (mid.data(), n, i - late); }
            for (int i = 0; i < n; ++i) { const float s = (float) m * side[(size_t) i]; high[0][(size_t) i] = (float) keep * (high[0][(size_t) i] + s); high[1][(size_t) i] = (float) keep * (high[1][(size_t) i] - s); }
        }
        for (int ch = 0; ch < 2; ++ch) { auto* d = b.getWritePointer (ch); for (int i = 0; i < n; ++i) d[i] = low[ch][(size_t) i] + high[ch][(size_t) i]; }
        if (mode > 1) aged (b, sr, p (drift), p (wobble), p (warmth), wide());
    }
};

class Phaser final : public Effect
{
public:
    Phaser() : Effect ("Phaser")
    {
        modes = { "4-stage", "8-stage" };
        addParam ("RATE", 0.02f, 5, 0.6f, Unit::hz, true); params.back().timed = true;
        addParam ("FEEDBACK", 0, 1, 0.4f, Unit::percent);
        addParam ("MIX", 0, 1, 0.35f, Unit::percent);
        mainKnob = 1;
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        ensureStereo (b);
        juce::AudioBuffer<float> dry (b);
        const int stages = mode == 0 ? 4 : 8;
        for (int ch = 0; ch < 2; ++ch)
        {
            std::vector<double> x1 ((size_t) stages, 0.0), y1 ((size_t) stages, 0.0);
            double fb = 0;
            auto* d = b.getWritePointer (ch);
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const double lfo = 0.5 * (1 + std::sin (twoPi * p (0) * i / sr + ch * 0.9));
                const double f = 200.0 * std::pow (15.0, lfo);
                const double t = std::tan (juce::MathConstants<double>::pi * f / sr), c = (t - 1) / (t + 1);
                double v = dry.getSample (ch, i) + fb * p (1) * 0.85;
                for (int s = 0; s < stages; ++s)
                {
                    const double y = c * v + x1[(size_t) s] - c * y1[(size_t) s];
                    x1[(size_t) s] = v; y1[(size_t) s] = y; v = y;
                }
                fb = v;
                d[i] = (float) v;
            }
        }
        mixDryWet (b, dry, p (2));
    }
};

// Two all-pass chains whose outputs stay a quarter turn apart: a frequency shifter that works sample by sample, for the
// inside of a feedback loop. The coefficients come from the standard elliptic half-band design.
class Quadrature
{
public:
    Quadrature()
    {
        const double k0 = std::tan ((1.0 - transition * 2.0) * juce::MathConstants<double>::pi / 4.0), k = k0 * k0;
        const double kr = std::pow (1.0 - k * k, 0.25), e = 0.5 * (1.0 - kr) / (1.0 + kr), e4 = e * e * e * e;
        const double q = e * (1.0 + e4 * (2.0 + e4 * (15.0 + 150.0 * e4)));
        const int order = count * 2 + 1;
        for (int c = 1; c <= count; ++c)
        {
            double num = 0.0, den = 0.5;
            for (int i = 0; i < 12; ++i) num += (i % 2 ? -1.0 : 1.0) * std::pow (q, i * (i + 1)) * std::sin ((i * 2 + 1) * c * juce::MathConstants<double>::pi / order);
            for (int i = 1; i < 12; ++i) den += (i % 2 ? -1.0 : 1.0) * std::pow (q, i * i) * std::cos (i * 2 * c * juce::MathConstants<double>::pi / order);
            const double ww = std::pow (num * std::pow (q, 0.25) / den, 2.0), x = std::sqrt ((1.0 - ww * k) * (1.0 - ww / k)) / (1.0 + ww);
            coef[c - 1] = (1.0 - x) / (1.0 + x);
        }
    }
    std::pair<double, double> tick (double in)
    {
        double a = in, b = last;
        last = in;
        for (int i = 0; i < count; ++i) { auto& v = i % 2 ? b : a; v = pass (i, v); }
        return { a, b };
    }
private:
    static constexpr int count = 12;
    static constexpr double transition = 0.0004;
    double coef[count] {}, x1[count] {}, x2[count] {}, y1[count] {}, y2[count] {}, last = 0.0;
    double pass (int i, double x)
    {
        const double y = coef[i] * (x + y2[i]) - x2[i];
        x2[i] = x1[i]; x1[i] = x; y2[i] = y1[i]; y1[i] = y;
        return y;
    }
};

// BLUR: the sound is smeared in time, nothing else: it runs through a row of eight short all-pass delays, each answering a
// click with a small cloud, and the clouds multiply. Not louder, not duller: the same energy, spread out. Tuned by ear and
// measurement to centre the smear about 3.5, 8.5, 18 and 30 ms after the sound at 25, 50, 75 and 100 %, left and right a
// little different. DRIFT lets the delays wander slowly and quiver, like worn tape: chorus, wow and flutter.
class Blur
{
public:
    Blur (float amount, float driftAmount, double sr, int channel) : amt (juce::jlimit (0.0f, 1.0f, amount)), rate (sr)
    {
        static const double share[stages] { 0.0449, 0.0631, 0.0817, 0.1093, 0.1339, 0.1637, 0.1877, 0.2157 };   // no common factors
        static const double right[stages] { 1.031, 0.972, 1.043, 0.961, 1.027, 0.978, 1.018, 0.985 };
        const double b = amt, centre = 29.4 * std::pow (b, 1.85) + 1.0 * juce::jmin (1.0, b * 4.0);
        double extra = 0.0;
        for (int i = 0; i < stages; ++i)
        {
            const double want = share[i] * centre * (channel == 0 ? 1.0 : right[i]) * 0.001 * sr;
            deep[i] = driftAmount * (0.11 + 0.05 * i) * 0.001 * sr;   // at full: about a quarter tone either way, like a worn tape
            len[i] = juce::jmax (want, minimum + deep[i] * 1.02);
            extra += len[i] - want;   // (what the shortest delay possible, and the room to drift, add: taken off again at the end)
            line[i].assign ((size_t) (len[i] + deep[i] * 1.05) + 2 * taps, 0.0f);
            wow[i] = 0.27 + 0.13 * i; flutter[i] = 4.7 + 0.67 * i; turn[i] = 0.19 * i + 0.27 * channel;
        }
        ahead = (int) std::lround (extra);
        // how much each stage rings: a little more when the blur is short, so it stays thick
        gain = (float) (b < 0.25 ? 0.79 * std::sqrt (b * 4.0) : b < 0.5 ? 0.79 - 0.11 * (b - 0.25) * 4.0 : b < 0.75 ? 0.68 - 0.09 * (b - 0.5) * 4.0 : 0.59 - 0.013 * (b - 0.75) * 4.0);
        off = amt <= 0.0f && driftAmount <= 0.0f;
    }
    int latency() const { return off ? 0 : ahead; }
    float tick (float x)
    {
        if (off) return x;
        if (n % hop == 0) drift();
        for (int i = 0; i < stages; ++i)
        {
            auto& l = line[i];
            const int w = (int) (n % (juce::int64) l.size());
            const float d = read (l, w, now[i]), v = x + gain * d;
            now[i] += slope[i];
            l[(size_t) w] = v;
            x = d - gain * v;
        }
        ++n;
        return x;
    }
private:
    static constexpr int stages = 8, hop = 32, taps = 12, phases = 256;
    static constexpr double minimum = taps / 2 + 1;
    const float amt; const double rate;
    float gain = 0.0f;
    int ahead = 0;
    bool off = false;
    juce::int64 n = 0;
    double len[stages] {}, deep[stages] {}, wow[stages] {}, flutter[stages] {}, turn[stages] {}, now[stages] {}, slope[stages] {};
    std::vector<float> line[stages];
    double lengthAt (int i, juce::int64 at) const
    {
        const double t = (double) at / rate;
        return juce::jmax (minimum, len[i] + deep[i] * (0.85 * std::sin (twoPi * (wow[i] * t + turn[i])) + 0.15 * std::sin (twoPi * (flutter[i] * t + turn[i] * 2.0))));
    }
    void drift()   // where each delay is now and how it glides over the next few samples
    {
        for (int i = 0; i < stages; ++i) { now[i] = lengthAt (i, n); slope[i] = (lengthAt (i, n + hop) - now[i]) / hop; }
    }
    // between two samples, read through a short windowed sinc: six delays in a row (and again on every repeat) would
    // lose the top end with anything simpler
    static float read (const std::vector<float>& l, int w, double delay)
    {
        static const auto table = []
        {
            std::vector<float> t ((size_t) ((phases + 1) * taps));
            for (int p = 0; p <= phases; ++p)
            {
                double sum = 0.0;
                for (int k = 0; k < taps; ++k)
                {
                    const double x = k - (taps / 2 - 1) - (double) p / phases, win = 0.5 + 0.5 * std::cos (juce::MathConstants<double>::pi * juce::jlimit (-1.0, 1.0, x / (taps / 2)));
                    const double v = win * (std::abs (x) < 1.0e-9 ? 1.0 : std::sin (juce::MathConstants<double>::pi * x) / (juce::MathConstants<double>::pi * x));
                    t[(size_t) (p * taps + k)] = (float) v; sum += v;
                }
                for (int k = 0; k < taps; ++k) t[(size_t) (p * taps + k)] /= (float) sum;
            }
            return t;
        }();
        const int size = (int) l.size();
        const double at = (double) w - delay + size;
        const int i0 = (int) at;
        const float ph = (float) (at - i0) * phases;
        const int p = (int) ph;
        const float f = ph - (float) p;
        const float* c = table.data() + p * taps;
        float out = 0.0f;
        for (int k = 0; k < taps; ++k)
        {
            int j = i0 + k - (taps / 2 - 1);
            while (j >= size) j -= size;
            while (j < 0) j += size;
            out += l[(size_t) j] * (c[k] + ((p < phases ? c[k + taps] : c[k]) - c[k]) * f);
        }
        return out;
    }
};

class Bode final : public Effect
{
public:
    Bode() : Effect ("Bode")
    {
        modes = { "Shift", "Stereo spread", "Left down, right up" };
        addParam ("SHIFT", -500, 500, 0, Unit::hz);
        params.back().centred = true;
        addParam ("SPREAD", 0, 1, 0.0f, Unit::percent);
        addParam ("MIX", 0, 1, 1.0f, Unit::percent);
        addParam ("BLUR", 0, 1, 0.5f, Unit::percent);
        addParam ("DELAY", 0, 500, 0, Unit::ms);
        params.back().curve = 0.4f; params.back().timed = true;
        addParam ("FEEDBACK", 0, 0.95f, 0.0f, Unit::percent);
        addParam ("DRIFT", 0, 1, 0.0f, Unit::percent);
        knobOrder = { 3, 0, 4, 5, 6, 1, 2 };
        mainKnob = 3;
    }
    bool ringsOn() const override { return p (2) > 0.001f && p (5) > 0.02f; }
    void processDry (juce::AudioBuffer<float>& b, double sr) override { const float fb = params[5].value; params[5].value = 0.0f; process (b, sr); params[5].value = fb; }   // the first pass, no repeats
    void fromTree (const juce::ValueTree& t) override
    {
        if (! t.hasProperty ("p3")) for (int i = 3; i < 7; ++i) params[(size_t) i].value = 0.0f;   // saved before V11: it had none of these, so it sounds the same
        Effect::fromTree (t);
    }
    double tailSeconds() const override
    {
        const double once = p (4) * 0.001 + p (3) * 0.075 + p (6) * 0.02, fb = p (5);
        const double repeats = fb < 0.02 ? 1.0 : juce::jlimit (1.0, 60.0, std::log (0.003) / std::log (fb));
        return once <= 0.0005 && fb < 0.02 ? 0.0 : juce::jmin (5.0, once * repeats + p (3) * 0.12);
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        ensureStereo (b);
        juce::AudioBuffer<float> dry (b);
        const double spread = mode == 1 ? p (1) * 40.0 : p (1) * 8.0;
        const float blur = p (3), drift = p (6), fb = p (5);
        const int n = b.getNumSamples(), delay = (int) (p (4) * 0.001 * sr);
        auto shiftOf = [&] (int ch) { return mode == 2 ? (ch == 0 ? -std::abs (p (0)) : std::abs (p (0))) - (ch == 0 ? spread : -spread) : p (0) + (ch == 0 ? -spread : spread); };
        // the first pass: delayed and blurred, then shifted (exact, over the whole sound at once)
        for (int ch = 0; ch < 2; ++ch)
        {
            Blur first (blur, drift, sr, ch);
            const int early = first.latency();
            auto* w = b.getWritePointer (ch);
            for (int i = 0; i < n + early; ++i)
            {
                const float v = first.tick (i >= delay && i - delay < n ? dry.getSample (ch, i - delay) : 0.0f);
                if (i >= early) w[i - early] = v;
            }
        }
        if (std::abs (shiftOf (0)) > 0.0005 || std::abs (shiftOf (1)) > 0.0005) frequencyShift (b, shiftOf (0), shiftOf (1), sr);
        // what is fed back goes round again: later, blurrier and shifted once more each time
        if (fb > 0.005f)
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                Blur again (blur, drift, sr, ch);
                Quadrature quad;
                const int gap = juce::jmax (1, juce::jmax (delay, (int) (0.004 * sr)) - again.latency());
                auto* w = b.getWritePointer (ch);
                const double step = twoPi * shiftOf (ch) / sr;
                double angle = 0.0;
                for (int i = 0; i < n; ++i, angle += step)
                {
                    const float in = again.tick (i >= gap ? w[i - gap] * fb : 0.0f);
                    float back = in;
                    if (std::abs (step) > 0.0) { const auto [re, im] = quad.tick (in); back = (float) (re * std::cos (angle) - im * std::sin (angle)); }
                    const float v = w[i] + back;
                    w[i] = std::abs (v) < 1.5f ? v : std::copysign (1.5f + std::tanh (std::abs (v) - 1.5f), v);
                }
            }
        }
        // a long tail is let down gently at its end, never cut
        const int extra = juce::jmin (n / 2, (int) (tailSeconds() * sr)), fade = juce::jmin (extra / 2, (int) (1.2 * sr));
        for (int i = 0; i < fade; ++i)
        {
            const float g = 0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * (float) (i + 1) / (float) fade);
            for (int ch = 0; ch < 2; ++ch) b.getWritePointer (ch)[n - fade + i] *= g;
        }
        mixDryWet (b, dry, p (2));
    }
};

// ---- Delay ----
double cubicAt (const std::vector<double>& d, double p) { const int n = (int) d.size(), i = (int) std::floor (p); const double f = p - i; auto at = [&] (int k) { return k < 0 || k >= n ? 0.0 : d[(size_t) k]; }; const double a = at (i - 1), b = at (i), c = at (i + 1), e = at (i + 2), c1 = .5 * (c - a), c2 = a - 2.5 * b + 2 * c - .5 * e, c3 = .5 * (e - a) + 1.5 * (b - c); return ((c3 * f + c2) * f + c1) * f + b; }
struct OnePole { double z = 0, k = 1; void set (double hz, double sr) { k = 1 - std::exp (-twoPi * hz / sr); } double low (double x) { z += (x - z) * k; return z; } double high (double x) { return x - low (x); } };
struct ShortMirror { std::vector<double> d; size_t w = 0; double g; ShortMirror (double ms, double gain, double sr) : d ((size_t) (ms * .001 * sr) + 1, 0.0), g (gain) {} double run (double x) { double& s = d[w]; const double y = s - g * x; s = x + g * y; w = (w + 1) % d.size(); return y; } };
double tapeRound (double x, double much) { const double k = 1 + 7 * much * much + 1.5 * much; return std::tanh (k * x) / std::pow (k, .78); }
// DRIVE: Warm rounds it off, a little more on one side; Grit bites and folds a little; Hard cuts it off. round: how much is left of the echo after one round, when it stands inside it (then it never grows there); 0: outside, about as loud as before
double dirty (double x, double much, int kind, double round)
{
    if (much < 1.0e-4) return x; const double k = std::pow (10.0, much * (kind == 0 ? 24.0 : 30.0) / 20.0), v = k * x; double y; if (kind == 0) { const double b = .18 * much; y = std::tanh (v + b) - std::tanh (b); } else if (kind == 1) { const double c = v / (1 + std::abs (v)); y = 1.65 * (1.35 * c - .35 * std::sin (juce::MathConstants<double>::pi * c) * (.4 + .6 * (v > 0))); } else y = juce::jlimit (-1.0, 1.0, v);
    const double fine = juce::jmin (1.0, much * 12); return x + fine * (y / k * (round > 0 ? juce::jmin (std::pow (k, .30), 1 / std::sqrt (round)) / (kind == 1 ? 1.5 : 1.0) : std::pow (k, .42)) - x);
}
// SAMPLE RATE and BITS: taken less often, and with fewer steps
struct Coarse { double held = 0, ct = 1, per = 1, step = 0; bool on = false; void set (double hz, double bits, double sr) { on = hz < 43900 || bits < 15.9; per = juce::jmin (1.0, hz / sr); step = bits < 15.9 ? std::pow (2.0, 1 - bits) : 0; } double run (double x) { if (! on) return x; ct += per; if (ct >= 1) { ct -= 1; held = step > 0 ? (x < 0 ? -1 : 1) * std::floor (std::abs (x) / step + .35) * step : x; } return held; } };
}   // (of the namespace without a name)
DelayEffect::DelayEffect() : Effect ("Delay")
{
    modes = { "Stereo", "Ping-pong", "Tape", "Reverse", "Cloud", "Analog" }; modeOrder = { 0, 1, 2, 3, 4, 5 };
    addParam ("TIME", 10, 1000, 180, Unit::ms, true); params.back().timed = true;
    addParam ("FEEDBACK", 0, 0.95f, 0.45f, Unit::percent);
    addParam ("MIX", 0, 1, 0.35f, Unit::percent);   // (V12: 15 % could hardly be heard)
    addParam ("TONE", 0, 1, 1, Unit::percent); addParam ("DRIVE", 0, 1, 0, Unit::percent); addParam ("SAMPLE RATE", 1000, 44100, 44100, Unit::hz, true); addParam ("BITS", 2, 16, 16, Unit::plain); addParam ("WIDTH", 0, 1, 1, Unit::percent);
    addParam ("SPRING", 0, 1, 0.25f, Unit::percent); addParam ("WOBBLE", 0, 1, 0.35f, Unit::percent); addParam ("NOISE", 0, 1, 0.15f, Unit::percent); addParam ("DIFFUSION", 0, 1, 0.7f, Unit::percent);
    addParam ("PLACE", 0, 1, 1, Unit::plain); addParam ("DIRT", 0, 2, 0, Unit::plain); for (auto* h : { "HEAD 1", "HEAD 2", "HEAD 3" }) addParam (h, 0, 1, 1, Unit::plain); addParam ("PITCH", -24, 24, 0, Unit::semis); params.back().steps = 48; addParam ("PITCH ON", 0, 1, 0, Unit::plain);   // V20: every echo so many semitones higher or lower (pitchedCopy)
    mainKnob = 1;
}
juce::String DelayEffect::knobText (int i, const Param& at) const
{
    if (i == bits) return at.value > 15.9f ? juce::String ("Off") : juce::String (at.value, at.value < 9.95f ? 1 : 0); if (i == rate && at.value > 43900) return "Off"; if (i == tone && at.value > 0.999f) return "Open"; if (i == pitch) { const int st = juce::roundToInt (at.value); return (st > 0 ? "+" : "") + juce::String (st) + " st"; } return at.text();
}
double DelayEffect::coarse() const { const double a = 1 - std::log (juce::jlimit (3000.0, 44100.0, (double) p (rate)) / 3000.0) / std::log (44100.0 / 3000.0), b = (16 - juce::jlimit (3.5, 16.0, (double) p (bits))) / 12.5; return p (rate) > 43900 && p (bits) > 15.9f ? 0.0 : juce::jlimit (0.0, 1.0, juce::jmax (a, b * .8, .6 * a + .6 * b)); }
double DelayEffect::round() const
{
    const double fb = juce::jlimit (0.0, .95, (double) p (feedback)) / .95; if (fb <= 0) return 0; if (mode == tape) { const int h = heads(), n = (h & 1) + ((h >> 1) & 1) + ((h >> 2) & 1); return n == 0 ? 0.0 : .97 * std::pow (fb, n == 1 ? .71 : n == 2 ? .54 : .32); } if (mode == analog) return .97 * std::pow (fb, .64); if (mode == cloud) return .96 * std::pow (fb, .86); return p (feedback);
}
void DelayEffect::processDry (juce::AudioBuffer<float>& b, double) { ensureStereo (b); }
double DelayEffect::tailSeconds() const
{
    const double fb = juce::jmax (0.05, round()), repeats = juce::jlimit (1.0, 40.0, std::log (0.001) / std::log (fb)), T = p (time) * 0.001; const int h = heads(); const double far = mode == tape ? (h & 4 ? 3.0 : h & 2 ? 2.0 : 1.0) : 1.0;
    return juce::jmin (9.0, T * (repeats * (mode == tape ? .5 + .5 * far : 1.0) + (mode == tape ? far - 1 : mode == reverse ? 2 : 0)) + (mode == cloud ? .35 * p (diffusion) * repeats * .5 : 0.0) + (mode == tape && p (spring) > .01f ? 2.2 : 0.0));
}
// PITCH (V20, 30 Dec, 23:33): what goes into the echoes, so many semitones higher or lower and exactly as long as before. First it is stretched: pieces of 70 ms (shorter ones to go down), each laid where its wave goes on from the one before (the best match
// within 17 ms: a whole turn of the lowest notes), both sides at the same places so that the picture stays; then it is read faster or slower. The very beginning is taken as it is: a hit stays one hit
void pitchedCopy (juce::AudioBuffer<float>& b, double semis, double sr)
{
    int n = b.getNumSamples(); { int last = 0; for (int c = 0; c < b.getNumChannels(); ++c) { const auto* d = b.getReadPointer (c); for (int i = n; --i > last;) if (std::abs (d[i]) > 1.0e-6f) { last = i; break; } } n = juce::jmin (n, last + 2); }
    if (n < 64 || std::abs (semis) < 0.01) return; const double r = std::pow (2.0, semis / 12.0); const int hop = juce::jmax (64, (int) (0.035 * juce::jlimit (0.42, 1.0, std::sqrt (r)) * sr)), win = 2 * hop, reach = (int) (0.017 * sr), many = (int) std::ceil (n * r) + win + 32, chans = b.getNumChannels();
    std::vector<float> mid ((size_t) (n + win + 2 * reach), 0.0f); for (int c = 0; c < chans; ++c) { const auto* d = b.getReadPointer (c); for (int i = 0; i < n; ++i) mid[(size_t) i] += d[i]; } const int room = (int) mid.size(); std::vector<std::vector<float>> out ((size_t) chans, std::vector<float> ((size_t) many, 0.0f)); std::vector<float> fade ((size_t) hop); for (int i = 0; i < hop; ++i) fade[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * ((float) i + 0.5f) / (float) hop);
    int from = 0; for (int k = 0; k * hop < many; ++k)
    {
        if (k > 0)
        {
            const int next = from + hop, ideal = (int) (k * hop / r), lo = juce::jmax (0, ideal - reach), hi = juce::jmin (room - hop - 1, ideal + reach); if (hi <= lo || next + hop >= room) { from = juce::jlimit (0, room - 1, ideal); if (ideal >= n) break; }
            else
            {
                const auto alike = [&] (int q, int step) { double x = 0, e = 1.0e-9; for (int i = 0; i < hop; i += step) { const double u = mid[(size_t) (next + i)], v = mid[(size_t) (q + i)]; x += u * v; e += v * v; } return x / std::sqrt (e); }; int best = juce::jlimit (lo, hi, ideal); double top = alike (best, 6) + 1.0e-9; for (int q = lo; q <= hi; q += 4) if (const double v = alike (q, 6); v > top) { top = v; best = q; }
                int fine = best; top = -1.0e30; for (int q = juce::jmax (lo, best - 4); q <= juce::jmin (hi, best + 4); ++q) if (const double v = alike (q, 2); v > top) { top = v; fine = q; } from = fine;
            }
        }
        for (int c = 0; c < chans; ++c) { const auto* d = b.getReadPointer (c); auto& o = out[(size_t) c]; for (int i = 0; i < win; ++i) { const int at = k * hop + i, src = from + i; if (at >= many || src >= n) break; o[(size_t) at] += d[src] * (i < hop ? (k == 0 ? 1.0f : fade[(size_t) i]) : 1.0f - fade[(size_t) (i - hop)]); } }
    }
    double before = 0, after = 0; for (int c = 0; c < chans; ++c) { const auto* d = b.getReadPointer (c); for (int i = 0; i < n; ++i) before += (double) d[i] * d[i]; }
    static const Reading read; for (int c = 0; c < chans; ++c)
    {
        auto& o = out[(size_t) c]; if (r > 1.001) for (double q : { 0.541, 1.307 }) for (int turn = 0; turn < 2; ++turn) { const auto f = Biquad::make (Biquad::lp, sr * 0.44 / r, q, 0, sr); double z1 = 0, z2 = 0; const auto run = [&] (float& v) { const double x = v, y = f.b0 * x + z1; z1 = f.b1 * x - f.a1 * y + z2; z2 = f.b2 * x - f.a2 * y; v = (float) y; }; if (turn == 0) for (auto& v : o) run (v); else for (size_t i = o.size(); i-- > 0;) run (o[i]); }   // (there and back: nothing comes later for it)
        auto* w = b.getWritePointer (c); for (int i = 0; i < b.getNumSamples(); ++i) { w[i] = i * r < many - 8 ? read (o.data(), many, i * r) : 0.0f; after += (double) w[i] * w[i]; }
    }
    if (after > 1.0e-9) b.applyGain ((float) juce::jlimit (0.7, 1.4, std::sqrt (before / after)));   // (as loud as it was)
}
void DelayEffect::process (juce::AudioBuffer<float>& b, double sr)
{
    ensureStereo (b); const int n = b.getNumSamples(); const bool plain = mode <= pingPong && p (tone) > .999f && p (drive) < 1.0e-4f && p (rate) > 43900 && p (bits) > 15.9f && p (width) > .999f; juce::AudioBuffer<float> dry (b), wet (2, n), sent (b); wet.clear(); if (p (pitchOn) > .5f && std::abs (p (pitch)) > 0.5f) pitchedCopy (sent, std::round (p (pitch)), sr); const int delay = juce::jmax (1, (int) (p (time) * 0.001 * sr));
    if (plain)   // to the last bit as in every version before
    {
        for (int i = 0; i < n; ++i) for (int ch = 0; ch < 2; ++ch) { if (i < delay) continue; const int src = mode == 1 ? 1 - ch : ch; const float v = sent.getSample (ch, i - delay) * (mode == 1 && ch == 1 ? 0.0f : 1.0f) + wet.getSample (src, i - delay) * p (1); wet.setSample (ch, i, v); }
        for (int ch = 0; ch < 2; ++ch) b.addFrom (ch, 0, wet, ch, 0, n, p (2)); return;
    }
    const double T = juce::jmax (1.0, p (time) * 0.001 * sr), open = std::pow (30.0, (double) p (tone) - 1), push = p (drive), g = round(), move = p (wobble); const bool after = p (place) > .5f, clear = p (tone) > .999f; const int kind = juce::jlimit (0, 2, juce::roundToInt (p (dirt))); juce::Random rnd (3);
    std::vector<double> in[2], line[2] { std::vector<double> ((size_t) n), std::vector<double> ((size_t) n) }, out[2] { std::vector<double> ((size_t) n), std::vector<double> ((size_t) n) }; for (int c = 0; c < 2; ++c) { in[c].resize ((size_t) n); const auto* d = sent.getReadPointer (c); for (int i = 0; i < n; ++i) in[c][(size_t) i] = after ? d[i] : dirty (d[i], push, kind, 0); }
    // what happens to an echo on every round: TONE, SAMPLE RATE and BITS, and DRIVE when it stands after the echo
    OnePole lo[2], lo2[2], hi[2], bump[2], hiss[2]; Coarse fewer[2]; const double top = sr * .45, base = mode == tape ? 5200 : mode == analog ? 2300 : mode == reverse ? 9000 : mode == cloud ? 7700 : 18000; for (int c = 0; c < 2; ++c) { lo[c].set (juce::jlimit (60.0, top, base * open), sr); lo2[c].set (juce::jlimit (60.0, top, (mode == analog ? 3300 : 7800) * open), sr); hi[c].set (mode == tape ? 85 : mode == analog ? 60 : 90, sr); bump[c].set (130, sr); hiss[c].set (900, sr); fewer[c].set (p (rate), p (bits), sr); }
    OnePole still[2]; for (auto& q : still) q.set (14, sr); const bool rest = after && push > 1.0e-4; auto colour = [&] (int c, double x) { const double y = dirty (fewer[c].run (x), after ? push : 0.0, kind, juce::jmax (.02, g)); return rest ? still[c].high (y) : y; };
    if (mode <= pingPong)
    {
        const int D = (int) T; for (int i = D; i < n; ++i) { double v[2]; for (int c = 0; c < 2; ++c) { const int src = mode == 1 ? 1 - c : c; v[c] = (mode == 1 && c == 1 ? 0.0 : in[c][(size_t) (i - D)]) + out[src][(size_t) (i - D)] * g; } for (int c = 0; c < 2; ++c) out[c][(size_t) i] = colour (c, clear ? v[c] : lo[c].low (v[c])); }
    }
    else if (mode == tape)
    {
        // three heads on one tape, the second twice as far as the first, the third three times. What they read goes back onto the tape: every round a little darker and rounder. The hiss is there while something is on the tape
        const int h = heads(); double drift = 0, slow = 0, sum = 0; int many = 0; for (int e = 0; e < 3; ++e) if (h & (1 << e)) { sum += headGain (e); ++many; } const double fair = 1 / std::sqrt ((double) juce::jmax (1, many)), back_ = many ? g / juce::jmax (.3, sum * fair) / std::pow (2.72, .22) : 0; double heard = 0; const double fall = std::exp (-1 / (.35 * sr));
        constexpr int hop = 16; double wow = 0, next = 0, step = 0; auto run = [&] (int i)   // how far off the tape's speed is, worked out every 16 samples
        {
            const double t = i / sr; slow += (rnd.nextDouble() * 2 - 1 - slow) * .96 * 4 / sr; drift += (slow * 65 - drift) * 19.2 * hop / sr; return move * (.0016 * std::sin (twoPi * .55 * t) + .0007 * std::sin (twoPi * 1.3 * t + 1) + .00022 * std::sin (twoPi * 6.7 * t) + .00012 * std::sin (twoPi * 11.3 * t + 2) + .0010 * drift);
        };
        next = run (0); for (int i = 0; i < n; ++i)
        {
            if (i % hop == 0) { wow = next; next = run (i + hop); step = (next - wow) / hop; } else wow += step;
            for (int c = 0; c < 2; ++c)
            {
                double back = 0; for (int e = 0; e < 3; ++e) if (h & (1 << e)) { const double late = juce::jmax (2.0, T * (e + 1) * (1 + wow * (1 + .35 * e)) + (c ? 1 : -1) * (e - 1) * .00054 * sr); back += headGain (e) * cubicAt (line[c], i - late); }
                back = hi[c].high (lo2[c].low (lo[c].low (back * fair))); back += .28 * bump[c].low (back); back = colour (c, back); heard = juce::jmax (std::abs (back), heard * fall); const double air = p (noise) * .0075 * juce::jmin (1.0, heard * 60) * hiss[c].high (rnd.nextDouble() * 2 - 1);
                out[c][(size_t) i] = back + air; line[c][(size_t) i] = tapeRound (in[c][(size_t) i] + back_ * back, .40);
            }
        }
    }
    else if (mode == reverse)
    {
        // cut into pieces as long as TIME, each of them played backwards; the repeats are the same again, later
        const int P = juce::jmax (64, (int) T), F = juce::jmin (P / 3, (int) (.012 * sr)); std::vector<double> rev[2]; for (int c = 0; c < 2; ++c) { rev[c].assign ((size_t) n, 0.0); for (int i = P; i < n; ++i) { const int k = i / P, ph = i - k * P, src = k * P - 1 - ph; rev[c][(size_t) i] = juce::jmin (1.0, juce::jmin (ph / (double) F, (P - ph) / (.004 * sr))) * in[c][(size_t) src]; } }
        for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) { const int late = (int) (c ? P * 1.018 : P); const double r = i >= late ? g * out[c][(size_t) (i - late)] : 0; out[c][(size_t) i] = colour (c, (clear ? rev[c][(size_t) i] : lo2[c].low (rev[c][(size_t) i])) + lo[c].low (r)); }
    }
    else if (mode == cloud)
    {
        // every round goes through a row of short mirrors: the first echo is still clear, the next ones melt, the end is a room
        std::vector<ShortMirror> row[2]; for (int c = 0; c < 2; ++c) for (double ms : { 7.3, 11.9, 19.7, 31.1, 43.7, 59.3 }) row[c].push_back (ShortMirror (ms * (c ? 1.07 : 1), .885 * p (diffusion), sr));
        for (int i = 0; i < n; ++i) { double y[2]; for (int c = 0; c < 2; ++c) { const double late = juce::jmax (2.0, T * (1 + .00042 * std::sin (twoPi * (.31 + .07 * c) * i / sr + c))); double v = colour (c, cubicAt (line[c], i - late)); out[c][(size_t) i] = v; if (! clear) out[c][(size_t) i] = lo2[c].low (v); for (auto& m : row[c]) v = m.run (v); y[c] = hi[c].high (lo[c].low (v)); } for (int c = 0; c < 2; ++c) line[c][(size_t) i] = in[c][(size_t) i] + g * (.86 * y[c] + .14 * y[1 - c]); }
    }
    else
    {
        // the warm pedal: soft and dark, every echo darker than the last; its time breathes a little
        const double back_ = g / 1.1 / std::pow (1.83, .22); for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) { const double late = juce::jmax (2.0, T * (1 + .0022 * move * std::sin (twoPi * .8 * i / sr + (c ? 1.9 : 0)))); const double y = colour (c, 1.1 * hi[c].high (lo2[c].low (lo[c].low (cubicAt (line[c], i - late))))); out[c][(size_t) i] = y; line[c][(size_t) i] = tapeRound (in[c][(size_t) i] + back_ * y, .25); }
    }
    double lift = 1; if (after && push > 1.0e-4) { const double k = std::pow (10.0, push * (kind == 0 ? 24.0 : 30.0) / 20.0); lift = 1 + juce::jmin (1.0, push * 12) * (std::pow (k, .42) / juce::jmin (std::pow (k, .30), 1 / std::sqrt (juce::jmax (.02, g))) * (kind == 1 ? 1.5 : 1.0) - 1); }   // DRIVE inside the echo is held back there; here it gets that loudness back
    for (int c = 0; c < 2; ++c) { auto* w = wet.getWritePointer (c); for (int i = 0; i < n; ++i) w[i] = (float) (lift * out[c][(size_t) i]); }
    if (mode == tape && p (spring) > .001f)   // the spring in the same box: it hears the echoes and a little of the sound itself
    {
        juce::AudioBuffer<float> s (2, n); for (int c = 0; c < 2; ++c) { s.copyFrom (c, 0, wet, c, 0, n); s.addFrom (c, 0, dry, c, 0, n, heads() ? .35f : 1.0f); } const float was = rms (s); static thread_local std::unique_ptr<Effect> box; if (box == nullptr) { box = createEffect ("Convolve"); box->typeChosen (0); for (auto& q : box->params) if (q.name == "MIX") q.value = 1; } box->process (s, sr); if (const float now = rms (s); was > 1.0e-7f && now > 1.0e-7f) for (int c = 0; c < 2; ++c) wet.addFrom (c, 0, s, c, 0, n, 1.25f * p (spring) * was / now);
    }
    if (p (width) < .999f) { auto* l = wet.getWritePointer (0); auto* r = wet.getWritePointer (1); const float w = p (width); for (int i = 0; i < n; ++i) { const float m = .5f * (l[i] + r[i]), s = .5f * (l[i] - r[i]) * w; l[i] = m + s; r[i] = m - s; } }
    for (int ch = 0; ch < 2; ++ch) b.addFrom (ch, 0, wet, ch, 0, n, p (mix));
}
namespace
{

class Reverb final : public Effect
{
public:
    enum { size = 0, decay, mixKnob, pre, diffusion, movement, lowCut, highCut, feedback, rate, freeze };
    Reverb() : Effect ("Reverb")
    {
        modes = { "Room", "Hall", "Plate", "Space" };
        addParam ("SIZE", 0, 1, 0.45f, Unit::percent);
        addParam ("DECAY", 0, 1, 0.5f, Unit::percent);
        addParam ("MIX", 0, 1, 0.35f, Unit::percent);
        // V12
        addParam ("PRE-DELAY", 0, 500, 0, Unit::ms); params.back().curve = 0.4f; params.back().timed = true;
        addParam ("DIFFUSION", 0, 1, 0.6f, Unit::percent);
        addParam ("MOVEMENT", 0, 1, 0.25f, Unit::percent);
        addParam ("LOW CUT", 20, 1000, 90, Unit::hz, true);
        addParam ("HIGH CUT", 1000, 20000, 9000, Unit::hz, true);
        addParam ("FEEDBACK", 0, 1, 0.45f, Unit::percent);
        addParam ("RATE", 0.05f, 10, 0.4f, Unit::hz, true); params.back().timed = true;
        addParam ("FREEZE", 0, 1, 0, Unit::percent); params.back().toggle = true;
        knobOrder = { mixKnob, decay, feedback, size, pre, diffusion, movement, rate, lowCut, highCut, freeze };
        mainKnob = mixKnob;
    }
    bool isSpace() const { return mode == verb::space; }
    juce::String knobName (int i) const override { return i == movement && isSpace() ? juce::String ("DEPTH") : Effect::knobName (i); }
    bool knobUsed (int i) const override { return i == decay || i == freeze ? ! isSpace() : i == feedback || i == rate ? isSpace() : true; }
    static double secondsAt (float v) { return 0.2 * std::pow (100.0, (double) v); }
    juce::String knobText (int i, const Param& at) const override
    {
        if (i == decay) { const double t = secondsAt (at.value); return juce::String (t, t < 1.0 ? 2 : 1) + " s"; }
        if (i == lowCut && at.value < 20.5f) return "Off";
        if (i == highCut && at.value > 19800.0f) return "Off";
        return Effect::knobText (i, at);
    }
    verb::Settings now() const
    {
        verb::Settings v; v.type = mode; v.size = p (size); v.seconds = secondsAt (p (decay)); v.preMs = p (pre); v.diffusion = p (diffusion); v.movement = p (movement);
        v.lowCut = p (lowCut) < 20.5f ? 5.0 : p (lowCut); v.highCut = p (highCut); v.feedback = p (feedback); v.rate = p (rate); v.freeze = ! isSpace() && p (freeze) > 0.5f; return v;
    }
    // MIX: up to the middle the reverb comes in next to the sound, past it the sound itself goes. All the way up: only the reverb
    static float dryGain (float m) { return juce::jmin (1.0f, 2.0f - 2.0f * m); }
    static float wetGain (float m) { return juce::jmin (1.0f, 2.0f * m); }
    double tailSeconds() const override { return verb::tail (now()); }
    bool ringsOn() const override { return p (mixKnob) > 0.001f; }
    void processDry (juce::AudioBuffer<float>& b, double) override { ensureStereo (b); b.applyGain (dryGain (p (mixKnob))); }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        ensureStereo (b);
        juce::AudioBuffer<float> wet;
        verb::run (b, wet, sr, now());
        b.applyGain (dryGain (p (mixKnob)));
        for (int ch = 0; ch < 2; ++ch) b.addFrom (ch, 0, wet, ch, 0, b.getNumSamples(), wetGain (p (mixKnob)));
    }
};

class Utility final : public Effect
{
public:
    Utility() : Effect ("Utility")
    {
        modes = { "Stereo", "Mono" };
        addParam ("GAIN", -24, 24, 0, Unit::db);
        addParam ("WIDTH", 0, 2, 1, Unit::percent);
        addParam ("PAN", -1, 1, 0, Unit::plain);
        // V11: polarity left / right, a low pass, a high pass, mono bass up to a frequency, mix. All off (or fully open) to start with
        addParam ("LOW PASS", 20, 20000, 20000, Unit::hz, true);
        addParam ("HIGH PASS", 20, 20000, 20, Unit::hz, true);
        addParam ("MONO BASS", 20, 1000, 20, Unit::hz, true);
        addParam ("MIX", 0, 1, 1, Unit::percent);
        addParam ("FLIP LEFT", 0, 1, 0, Unit::percent); params.back().toggle = true;
        addParam ("FLIP RIGHT", 0, 1, 0, Unit::percent); params.back().toggle = true;
        knobOrder = { 0, 3, 4, 5, 1, 2, 6, 7, 8 };
    }
    juce::String knobText (int i, const Param& at) const override
    {
        if (i == 3 && at.value > 19900.0f) return "Off";
        if ((i == 4 || i == 5) && at.value < 20.1f) return "Off";
        return Effect::knobText (i, at);
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        ensureStereo (b);
        const bool mixed = p (6) < 0.999f;
        juce::AudioBuffer<float> dry; if (mixed) dry.makeCopyOf (b);
        if (p (7) > 0.5f) b.applyGain (0, 0, b.getNumSamples(), -1.0f);
        if (p (8) > 0.5f) b.applyGain (1, 0, b.getNumSamples(), -1.0f);
        if (p (4) > 20.1f) runFilter (Biquad::make (Biquad::hp, p (4), 0.7071, 0, sr), b);
        if (p (3) < 19900.0f) runFilter (Biquad::make (Biquad::lp, p (3), 0.7071, 0, sr), b);
        const float g = dbToGain (p (0)), width = mode == 1 ? 0.0f : p (1), pan = p (2);
        const float lg = g * std::sqrt (juce::jlimit (0.0f, 1.0f, (1 - pan) * 0.5f)) * 1.4142f;
        const float rg = g * std::sqrt (juce::jlimit (0.0f, 1.0f, (1 + pan) * 0.5f)) * 1.4142f;
        // mono bass: the sides lose everything under the frequency (24 dB), the middle is never touched
        const bool monoBass = p (5) > 20.1f;
        Biquad side[2] { Biquad::make (Biquad::hp, p (5), 0.5412, 0, sr), Biquad::make (Biquad::hp, p (5), 1.3066, 0, sr) };
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float l = b.getSample (0, i), r = b.getSample (1, i);
            const float m = (l + r) * 0.5f;
            float s = (l - r) * 0.5f * width;
            if (monoBass) s = side[1].run (side[0].run (s, 0), 0);
            b.setSample (0, i, (m + s) * lg);
            b.setSample (1, i, (m - s) * rg);
        }
        if (mixed) mixDryWet (b, dry, p (6));
    }
};
}

// ---- Convolve ------------------------------------------------------------------------------------------------------
// V12: every note comes out about as loud. The space keeps its colour (at half strength); the peaks and holes between one
// frequency and the next go, they made some bass notes 19 dB louder than others
static void evenOut (juce::AudioBuffer<float>& ir, double sr)
{
    const int len = ir.getNumSamples(); int order = 1; while ((1 << order) < len * 2) ++order; const int size = 1 << order; BigFft fft (order); using C = juce::dsp::Complex<float>;
    for (int ch = 0; ch < ir.getNumChannels(); ++ch)
    {
        std::vector<C> t ((size_t) size), f ((size_t) size); std::vector<float> target ((size_t) size / 2 + 1);
        for (int i = 0; i < len; ++i) t[(size_t) i] = { ir.getSample (ch, i), 0.0f };
        std::vector<float> env ((size_t) len); { const float a = std::exp (-1.0f / (float) (0.02 * sr)); float e = 0; for (int i = len; --i >= 0;) { e = juce::jmax (std::abs (ir.getSample (ch, i)), e * a); env[(size_t) i] = e; } e = 0; for (int i = 0; i < len; ++i) { e = juce::jmax (env[(size_t) i], e * a); env[(size_t) i] = e; } }
        for (int round = 0; round < 4; ++round)
        {
            fft.perform (t.data(), f.data(), false);
            if (round == 0)
            {   // its colour: the energy around every frequency, half an octave wide
                std::vector<double> sum ((size_t) size / 2 + 2, 0.0); for (int k = 0; k <= size / 2; ++k) sum[(size_t) k + 1] = sum[(size_t) k] + std::norm (f[(size_t) k]);
                double ref = 0; int nref = 0; for (int k = 0; k <= size / 2; ++k) { const int a = (int) (k * 0.84), b = juce::jmin (size / 2, juce::jmax (a + 6, (int) (k * 1.19))); const double m = std::sqrt ((sum[(size_t) b + 1] - sum[(size_t) a]) / (b + 1 - a)); target[(size_t) k] = (float) std::sqrt (m + 1.0e-9); const double hz = k * sr / size; if (hz > 45 && hz < 1200) { ref += std::log (target[(size_t) k] + 1.0e-9) / juce::jmax (1.0, hz); ++nref; } }
                double w = 0; for (int k = 0; k <= size / 2; ++k) { const double hz = k * sr / size; if (hz > 45 && hz < 1200) w += 1.0 / hz; } const float g = nref > 0 ? (float) std::exp (-ref / w) : 1.0f; for (auto& v : target) v = juce::jlimit (0.2f, 3.0f, v * g);
            }
            for (int k = 0; k <= size / 2; ++k) { const float m = std::abs (f[(size_t) k]); const C v = m > 1.0e-9f ? f[(size_t) k] * (target[(size_t) k] / m) : C { target[(size_t) k], 0.0f }; f[(size_t) k] = v; if (k > 0 && k < size / 2) f[(size_t) (size - k)] = std::conj (v); }
            fft.perform (f.data(), t.data(), true);
            for (int i = 0; i < size; ++i) t[(size_t) i] = { i < len ? juce::jlimit (-6.0f * env[(size_t) i], 6.0f * env[(size_t) i], t[(size_t) i].real()) : 0.0f, 0.0f };
        }
        for (int i = 0; i < len; ++i) ir.setSample (ch, i, t[(size_t) i].real());
    }
}
juce::AudioBuffer<float> ConvolveEffect::before (double sr) const
{
    static juce::CriticalSection lock; static struct { int mode = -1; float size = 0, tone = 0; double sr = 0; juce::AudioBuffer<float> ir; } last;   // (it only changes with SIZE, TONE and the type)
    const juce::ScopedLock sl (lock); if (last.mode == mode && last.size == p (0) && last.tone == p (1) && last.sr == sr) return last.ir;
    const int len = juce::jmax (64, (int) ((0.15 + p (0) * 1.8) * sr));
    juce::AudioBuffer<float> ir (2, len);
    juce::Random rnd (1234 + mode);
    const double decay = 6.9 / (len / sr);
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < len; ++i)
        {
            const double t = i / sr;
            double v = rnd.nextFloat() * 2.0 - 1.0;
            if (mode == 0) v = std::sin (twoPi * (900 + 400 * std::sin (t * 37)) * t) * 0.6 + v * 0.4;   // springy chirp
            if (mode == 3) v = std::sin (twoPi * 1700 * t) * std::sin (twoPi * 2310 * t) + v * 0.2;     // metallic
            ir.setSample (ch, i, (float) (v * std::exp (-decay * t) * (mode == 1 ? 1.0 : 0.7)));
        }
    evenOut (ir, sr);
    runFilter (Biquad::make (Biquad::lp, 1500 + p (1) * 14000, 0.7, 0, sr), ir);
    last.mode = mode; last.size = p (0); last.tone = p (1); last.sr = sr; last.ir = ir;
    return ir;
}
ConvolveEffect::ConvolveEffect() : Effect ("Convolve")
{
    modes = { "Spring", "Room", "Plate", "Metal", "Cabs", "Weird" };
    addParam ("SIZE", 0, 1, 0.5f, Unit::percent);
    addParam ("TONE", 0, 1, 0.5f, Unit::percent);
    addParam ("MIX", 0, 1, 0.25f, Unit::percent);
    addParam ("ATTACK", 0, 1000, 0, Unit::ms); params.back().curve = 0.4f;
    addParam ("DECAY", 0, 1, 0.5f, Unit::percent);
    addParam ("PRE-DELAY", 0, 500, 0, Unit::ms); params.back().curve = 0.4f; params.back().timed = true;
    addParam ("DAMP", 0, 1, 0, Unit::percent);
    addParam ("GAIN", -12, 12, 0, Unit::db);
    mainKnob = 2; mode = impulse::room;
}
juce::String ConvolveEffect::knobText (int i, const Param& at) const
{
    if ((i == attack || i == pre) && at.note == 0) return at.value < 0.05f ? juce::String ("Off") : at.value >= 100 ? juce::String (juce::roundToInt (at.value)) + " ms" : juce::String (at.value, 1) + " ms";
    if (i == damp && at.value < 0.005f) return "Off";
    return Effect::knobText (i, at);
}
double ConvolveEffect::stretch() const
{
    const double secs = own ? own->audio.getNumSamples() / own->sampleRate : impulse::list (mode)[(size_t) preset()].seconds, by = std::pow (2.0, (mode == impulse::cabs && ! own ? 2.0 : 4.0) * (juce::roundToInt (p (size) * 200) / 200.0 - 0.5));
    return juce::jmax (0.25, juce::jmin (by, 12.0 / juce::jmax (0.01, secs)));
}
double ConvolveEffect::tailSeconds() const
{
    if (asBefore) return 0.2 + p (0) * 2.0;
    return (own ? own->audio.getNumSamples() / own->sampleRate : impulse::list (mode)[(size_t) preset()].seconds * 1.1) * stretch() + p (pre) * 0.001;
}
void ConvolveEffect::typeChosen (int m) { asBefore = false; own = nullptr; Effect::typeChosen (m); }
void ConvolveEffect::choose (int which) { asBefore = false; own = nullptr; chosen[(size_t) mode] = juce::jlimit (0, (int) impulse::list (mode).size() - 1, which); }
void ConvolveEffect::step (int by) { const int n = (int) impulse::list (mode).size(); choose (own || asBefore ? preset() : ((preset() + by) % n + n) % n); }
juce::String ConvolveEffect::soundName() const { return asBefore ? juce::String ("As it was (V12)") : own ? own->name : juce::String (impulse::list (mode)[(size_t) preset()].name); }

namespace
{
juce::String packed (const juce::AudioBuffer<float>& b, double sr)
{
    juce::FlacAudioFormat flac; juce::MemoryBlock block; std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream> (block, false);
    if (auto w = flac.createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (sr).withNumChannels (b.getNumChannels()).withBitsPerSample (24))) { w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); w.reset(); return block.toBase64Encoding(); }
    return {};
}
// songs are copied with every change: the same file is only unpacked once
std::shared_ptr<const ConvolveEffect::Own> unpacked (const juce::String& data, juce::int64 id, const juce::String& name, const juce::String& path)
{
    static juce::CriticalSection lock; static std::map<juce::int64, std::weak_ptr<const ConvolveEffect::Own>> known; const juce::ScopedLock sl (lock);
    if (auto it = known.find (id); it != known.end()) if (auto have = it->second.lock()) return have;
    auto o = std::make_shared<ConvolveEffect::Own>(); o->name = name; o->path = path; o->packed = data; o->id = id; juce::MemoryBlock block; if (! block.fromBase64Encoding (data) || block.getSize() == 0) return {}; juce::FlacAudioFormat flac;
    auto r = std::unique_ptr<juce::AudioFormatReader> (flac.createReaderFor (new juce::MemoryInputStream (block, false), true)); if (r == nullptr || r->lengthInSamples < 8) return {};
    o->sampleRate = r->sampleRate; const int n = (int) juce::jmin ((juce::int64) (20 * r->sampleRate), r->lengthInSamples); o->audio.setSize (2, n); r->read (&o->audio, 0, n, 0, true, true); if (r->numChannels == 1) o->audio.copyFrom (1, 0, o->audio, 0, 0, n); known[id] = o; return o;
}
}
bool ConvolveEffect::load (const juce::File& f, juce::String& whyNot)
{
    juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f)); if (r == nullptr || r->lengthInSamples < 8) { whyNot = "Couldn't read " + f.getFileName(); return false; }
    // at most 12 seconds, without the silence before and after
    const int most = (int) juce::jmin ((juce::int64) (24.0 * r->sampleRate), r->lengthInSamples); juce::AudioBuffer<float> b (2, most); r->read (&b, 0, most, 0, true, true); if (r->numChannels == 1) b.copyFrom (1, 0, b, 0, 0, most);
    const float top = b.getMagnitude (0, most); if (top < 1.0e-5f) { whyNot = f.getFileName() + " is silent"; return false; } int first = 0; while (first < most - 8 && juce::jmax (std::abs (b.getSample (0, first)), std::abs (b.getSample (1, first))) < top * 0.002f) ++first;
    const int n = juce::jmin (most - first, (int) (12.0 * r->sampleRate)); juce::AudioBuffer<float> cut (2, n); for (int c = 0; c < 2; ++c) cut.copyFrom (c, 0, b, c, first, n); cut.applyGain (0.9f / top); if (n > 512 && most - first > n) cut.applyGainRamp (n - 512, 512, 1, 0); impulse::trim (cut);
    const auto data = packed (cut, r->sampleRate); if (data.isEmpty()) { whyNot = "Couldn't read " + f.getFileName(); return false; }
    auto o = unpacked (data, data.hashCode64() * 31 + f.getFullPathName().hashCode64(), f.getFileNameWithoutExtension(), f.getFullPathName()); if (o == nullptr) { whyNot = "Couldn't read " + f.getFileName(); return false; } own = o; asBefore = false; return true;
}
juce::ValueTree ConvolveEffect::toTree() const
{
    auto t = Effect::toTree(); if (! asBefore) t.setProperty ("made", 13, nullptr); juce::StringArray c; for (int v : chosen) c.add (juce::String (v)); t.setProperty ("chosen", c.joinIntoString (" "), nullptr);
    if (own) { t.setProperty ("own", own->packed, nullptr); t.setProperty ("ownId", own->id, nullptr); t.setProperty ("ownName", own->name, nullptr); t.setProperty ("ownPath", own->path, nullptr); } return t;
}
void ConvolveEffect::fromTree (const juce::ValueTree& t)
{
    asBefore = (int) t.getProperty ("made", 0) < 13; Effect::fromTree (t); const auto c = juce::StringArray::fromTokens (t.getProperty ("chosen").toString(), " ", ""); for (int i = 0; i < 6; ++i) chosen[(size_t) i] = i < c.size() ? juce::jlimit (0, (int) impulse::list (i).size() - 1, c[i].getIntValue()) : 0;
    own = nullptr; if (t.hasProperty ("own")) own = unpacked (t.getProperty ("own").toString(), (juce::int64) t.getProperty ("ownId"), t.getProperty ("ownName").toString(), t.getProperty ("ownPath").toString());
}
// What it answers a single click with. The last few are kept: turning a knob only does its own part again
std::shared_ptr<const juce::AudioBuffer<float>> ConvolveEffect::response (double sr) const
{
    using Ptr = std::shared_ptr<const juce::AudioBuffer<float>>; static juce::CriticalSection lock; static std::vector<std::pair<juce::String, Ptr>> kept[2]; const int most[] { 4, 6 };
    auto find = [&] (int w, const juce::String& k) -> Ptr { const juce::ScopedLock sl (lock); for (auto& q : kept[w]) if (q.first == k) return q.second; return {}; };
    auto keep = [&] (int w, const juce::String& k, Ptr v) { const juce::ScopedLock sl (lock); kept[w].emplace_back (k, v); if ((int) kept[w].size() > most[w]) kept[w].erase (kept[w].begin()); };
    const double by = stretch(); const auto raw = (own ? "o" + juce::String (own->id) : juce::String (mode) + "." + juce::String (preset())) + " " + juce::String (by, 4) + " " + juce::String (sr, 0); juce::String all = raw; for (int i : { (int) tone, (int) attack, (int) decay, (int) pre, (int) damp }) all << " " << juce::String (p (i), 4);
    if (auto have = find (1, all)) return have;
    auto base = find (0, raw); if (base == nullptr) { juce::AudioBuffer<float> b; if (own) { b = impulse::stretched (own->audio, by * sr / own->sampleRate); impulse::trim (b); impulse::level (b, sr); } else b = impulse::make (mode, preset(), by, sr); base = std::make_shared<const juce::AudioBuffer<float>> (std::move (b)); keep (0, raw, base); }
    juce::AudioBuffer<float> b (*base); impulse::Knobs k; k.tone = p (tone); k.attackMs = p (attack); k.decay = p (decay); k.preMs = p (pre); k.damp = p (damp); impulse::form (b, k, sr); impulse::trim (b); auto done = std::make_shared<const juce::AudioBuffer<float>> (std::move (b)); keep (1, all, done); return done;
}
std::vector<float> ConvolveEffect::outline (int points) const
{
    constexpr double sr = 11025.0; std::vector<float> v ((size_t) points, 0.0f); if (asBefore) { for (int i = 0; i < points; ++i) v[(size_t) i] = std::exp (-4.0f * (float) i / (float) points); return v; }
    const auto ir = response (sr); const int n = juce::jmax (1, ir->getNumSamples()); float top = 1.0e-6f; for (int i = 0; i < points; ++i) { const int a = (int) ((juce::int64) n * i / points), e = juce::jmax (a + 1, (int) ((juce::int64) n * (i + 1) / points)); v[(size_t) i] = juce::jmax (ir->getRMSLevel (0, a, juce::jmin (n - a, e - a)), ir->getRMSLevel (1, a, juce::jmin (n - a, e - a))); top = juce::jmax (top, v[(size_t) i]); }
    for (auto& x : v) x = juce::jlimit (0.0f, 1.0f, 1.0f + juce::Decibels::gainToDecibels (x / top, -48.0f) / 48.0f); return v;
}
// how loud the loudest tenth of a second is, roughly as an ear hears it
static double loudness (const juce::AudioBuffer<float>& b, double sr)
{
    juce::AudioBuffer<float> k (b); runFilter (Biquad::make (Biquad::hp, 90, 0.6, 0, sr), k); runFilter (Biquad::make (Biquad::highShelf, 1600, 0.7, 5, sr), k); const int n = k.getNumSamples(), step = juce::jmax (1, (int) (0.025 * sr)); std::vector<double> e; for (int i = 0; i < n; i += step) { double v = 0; for (int c = 0; c < k.getNumChannels(); ++c) { const auto* x = k.getReadPointer (c); for (int q = i; q < juce::jmin (n, i + step); ++q) v += (double) x[q] * x[q]; } e.push_back (v); }
    double top = 0; for (size_t i = 0; i < e.size(); ++i) { double v = 0; for (size_t q = i; q < juce::jmin (e.size(), i + 4); ++q) v += e[q]; top = juce::jmax (top, v); } return std::sqrt (top);
}
// MIX as in the Reverb: up to the middle the space comes in next to the sound, past it the sound itself goes. All the way up: only the space
static float besideDry (float m) { return juce::jmin (1.0f, 2.0f - 2.0f * m); }
static float besideWet (float m) { return juce::jmin (1.0f, 2.0f * m); }
void ConvolveEffect::processDry (juce::AudioBuffer<float>& b, double) { ensureStereo (b); b.applyGain (asBefore ? 1.0f - p (mixKnob) : besideDry (p (mixKnob))); }
void ConvolveEffect::process (juce::AudioBuffer<float>& b, double sr)
{
    ensureStereo (b); juce::AudioBuffer<float> dry (b); const auto ref = std::move (whole);
    if (asBefore) { convolve (b, before (sr)); mixDryWet (b, dry, p (mixKnob)); return; }
    if (p (mixKnob) < 0.001f) return;
    const auto ir = response (sr); auto through = [&] (const juce::AudioBuffer<float>& in)
    {   // (silence at the end needs no working out)
        int last = in.getNumSamples(); while (last > 256 && in.getMagnitude (last - 256, 256) == 0.0f) last -= 256; juce::AudioBuffer<float> w (2, last); for (int c = 0; c < 2; ++c) w.copyFrom (c, 0, in, juce::jmin (c, in.getNumChannels() - 1), 0, last); convolve (w, *ir); return w;
    };
    auto wet = through (b); const int n = juce::jmax (b.getNumSamples(), juce::jmin (wet.getNumSamples(), (int) (14.0 * sr))); double in = 0, out = 0, room = 1; auto compare = [&] (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& w) { in = loudness (a, sr); out = loudness (w, sr); room = 1.35 * a.getMagnitude (0, a.getNumSamples()) / juce::jmax (1.0e-9f, w.getMagnitude (0, w.getNumSamples())); }; if (ref != nullptr) compare (*ref, through (*ref)); else compare (dry, wet);
    // whatever goes in and whatever it goes through: it comes out about as loud. (An 808 through a toy speaker would be gone.) And no peak much higher than before. GAIN comes after that
    const float even = in > 1.0e-9 && out > 1.0e-9 ? (float) juce::jmin (room, juce::jlimit (0.2, 20.0, std::pow (in / out, 0.88))) : 1.0f; wet.setSize (2, n, true, true); if (n < 14.0 * sr) {} else wet.applyGainRamp (n - (int) (0.05 * sr), (int) (0.05 * sr), 1, 0); wet.applyGain (even * dbToGain (p (gain)) * besideWet (p (mixKnob)));
    b = std::move (wet); for (int c = 0; c < 2; ++c) b.addFrom (c, 0, dry, c, 0, juce::jmin (n, dry.getNumSamples()), besideDry (p (mixKnob)));
}

// ---- Filter -------------------------------------------------------------------------------------------------------
FilterEffect::FilterEffect() : Effect ("Filter")
{
    for (const auto& t : filters::types()) modes.add (t.name);
    addParam ("CUTOFF", 8, 20000, 3200, Unit::hz, true);
    addParam ("RES", 0, 1, 0.2f, Unit::percent);
    addParam ("DRIVE", 0, 1, 0.1f, Unit::percent);
    addParam ("SHAPE", 0, 1, 0.0f, Unit::percent);
    addParam ("MIX", 0, 1, 1.0f, Unit::percent);
    knobOrder = { cutoff, res, drive, wet, shape };
}
void FilterEffect::process (juce::AudioBuffer<float>& b, double sr)
{
    juce::AudioBuffer<float> dry; if (p (wet) < 0.999f) dry.makeCopyOf (b);
    if (mode > 3) filters::run (mode, b, sr, p (cutoff), p (res), p (drive), p (shape));
    else   // the four it has always had, exactly as they were
    {
        if (p (drive) > 0.01f)
        {
            const float k = 1.0f + p (drive) * 6.0f;
            for (int ch = 0; ch < b.getNumChannels(); ++ch)
            {
                auto* d = b.getWritePointer (ch);
                for (int i = 0; i < b.getNumSamples(); ++i) d[i] = std::tanh (d[i] * k) / std::tanh (k);
            }
        }
        const Biquad::Kind kinds[] { Biquad::lp, Biquad::hp, Biquad::bp, Biquad::notch };
        runFilter (Biquad::make (kinds[juce::jlimit (0, 3, mode)], p (cutoff), 0.6 + p (res) * p (res) * 14.0, 0, sr), b);
        if (mode < 2) runFilter (Biquad::make (kinds[mode], p (cutoff), 0.6, 0, sr), b);   // 24 dB/oct
    }
    if (dry.getNumSamples() > 0) mixDryWet (b, dry, p (wet));
}
double FilterEffect::tailSeconds() const   // what rings on after the sound: combs, the room, a diffuser with many stages, a sharp resonance
{
    if (mode < 4) return 0.0;
    const auto name = modes[mode];
    if ((name.containsIgnoreCase ("comb") || name.startsWith ("Flange")) || name == "Small room") return juce::jmin (2.5, 0.1 + p (res) * 60.0 / juce::jmax (20.0f, p (cutoff)));
    if (filters::isDiffuser (mode)) return filters::diffuserTail (p (cutoff), p (res), p (shape));
    return juce::jmin (0.6, p (res) * 14.0 / juce::jmax (20.0f, p (cutoff)));
}
juce::String FilterEffect::knobName (int i) const { return i == shape ? filters::types()[(size_t) mode].shape : Effect::knobName (i); }
bool FilterEffect::knobUsed (int i) const { return i != shape || filters::types()[(size_t) mode].shape.isNotEmpty(); }
juce::String FilterEffect::knobText (int i, const Param& at) const
{
    if (i != shape) return Effect::knobText (i, at);
    const auto what = filters::types()[(size_t) mode].shape;
    if (what == "STAGES") return juce::String (filters::diffuserStages (at.value));
    if (what == "BOOST") { const float db = (at.value - 0.5f) * 36.0f; return (db > 0.05f ? "+" : "") + juce::String (db, 1) + " dB"; }
    if (what == "VOWEL") { static const char* v[] { "A", "E", "I", "O", "U" }; return v[juce::jlimit (0, 4, juce::roundToInt (at.value * 4.0f))]; }
    return Effect::knobText (i, at);
}
void FilterEffect::typeChosen (int m)
{
    const auto was = filters::types()[(size_t) mode].shape;
    Effect::typeChosen (m);
    const auto& now = filters::types()[(size_t) mode];
    if (now.shape != was) params[(size_t) shape].value = now.shapeDefault;   // the fourth knob is something else now: it starts where that is useful
}
std::vector<std::pair<juce::String, std::pair<int, int>>> FilterEffect::modeGroups() const
{
    std::vector<std::pair<juce::String, std::pair<int, int>>> g;
    const auto& t = filters::types();
    for (int i = 0; i < (int) t.size(); ++i) { if (g.empty() || g.back().first != t[(size_t) i].group) g.push_back ({ t[(size_t) i].group, { i, 0 } }); ++g.back().second.second; }
    return g;
}

void crossoverFilter (juce::AudioBuffer<float>& b, bool high, double hz, double sr) { lrFilter (b, high, hz, sr, false); }
void crossoverAllpass (juce::AudioBuffer<float>& b, double hz, double sr) { lrAllpass (b, hz, sr, false); }

// ---- Params -------------------------------------------------------------------------------------------------------
// The number of a note is what songs are saved with: 1/32 triplet was 1 before there was a 1/64, and stays 1. Its place says how long it is.
int Param::noteInOrder (int place) { const int k = juce::jlimit (0, numNotes - 1, place); return k < 3 ? 19 + k : k - 2; }
int Param::placeOf (int n) { n = juce::jlimit (1, (int) numNotes, n); return n > 18 ? n - 19 : n + 2; }
juce::String Param::noteName (int n)
{
    const int k = placeOf (n); static const char* d[] { "1/64", "1/32", "1/16", "1/8", "1/4", "1/2", "1/1" }; static const char* w[] { " triplet", "", " dotted" };
    return juce::String (d[k / 3]) + w[k % 3];
}
int Param::noteFrom (int division, int kind) { return noteInOrder ((numDivisions - 1 - juce::jlimit (0, numDivisions - 1, division)) * 3 + (kind == 2 ? 0 : kind == 1 ? 2 : 1)); }
double Param::noteMs (int n, double bpm)
{
    const int k = placeOf (n); const double whole = 240000.0 / juce::jlimit (20.0, 400.0, bpm); static const double f[] { 2.0 / 3.0, 1.0, 1.5 };
    return whole / 64.0 * (1 << (k / 3)) * f[k % 3];
}
void Param::followTempo (double bpm) { if (timed && note > 0) { const double ms = noteMs (note, bpm); value = (float) (unit == Unit::hz ? 1000.0 / ms : ms); } }
int Param::nearestNote (double bpm) const
{
    const double ms = juce::jmax (1.0, unit == Unit::hz ? 1000.0 / juce::jmax (0.001, (double) value) : (double) value); int best = 1; double d = 1.0e9;
    for (int n = 1; n <= numNotes; ++n) { const double e = std::abs (std::log (noteMs (n, bpm) / ms)); if (e < d) { d = e; best = n; } } return best;
}
float Param::normalised() const
{
    if (note > 0) { const float n = (float) (placeOf (note) / 3) / (float) (numDivisions - 1); return unit == Unit::hz ? 1.0f - n : n; }   // (a speed: shorter notes are faster)
    if (logScale && min > 0) return (float) (std::log (value / min) / std::log (max / min));
    if (centred) return 0.5f + 0.5f * std::copysign (std::cbrt (std::abs (value) / max), value);
    const float n = (value - min) / (max - min);
    return juce::approximatelyEqual (curve, 1.0f) ? n : std::pow (n, curve);
}
void Param::setNormalised (float n)
{
    n = juce::jlimit (0.0f, 1.0f, n);
    if (note > 0) { note = noteInOrder (juce::roundToInt ((unit == Unit::hz ? 1.0f - n : n) * (float) (numDivisions - 1)) * 3 + placeOf (note) % 3); return; }
    if (steps > 0) { value = min + (max - min) * (float) juce::roundToInt (n * (float) steps) / (float) steps; return; }
    if (logScale && min > 0) { value = min * std::pow (max / min, n); return; }
    if (centred) { const float c = std::abs (n - 0.5f) < 0.004f ? 0.0f : n * 2.0f - 1.0f; value = c * c * c * max; return; }
    value = min + (juce::approximatelyEqual (curve, 1.0f) ? n : std::pow (n, 1.0f / curve)) * (max - min);
}
bool Param::read (const juce::String& typed)
{
    const auto t = typed.trim().toLowerCase(); if (timed && t.containsChar ('/'))
    {
        static const char* d[] { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" }; const auto first = t.upToFirstOccurrenceOf (" ", false, false).retainCharacters ("0123456789/"), rest = t.fromFirstOccurrenceOf ("/", false, false).trimCharactersAtStart ("0123456789 ");
        for (int i = 0; i < numDivisions; ++i) if (first == d[i]) { note = noteFrom (i, rest.startsWithChar ('d') || rest.startsWithChar ('.') ? 1 : rest.startsWithChar ('t') ? 2 : 0); return true; } return false;
    }
    if (t == "off" && min <= 0 && max >= 0) { value = 0; note = 0; return true; }
    const auto num = t.replaceCharacter (',', '.').retainCharacters ("0123456789.-+"); if (! num.containsAnyOf ("0123456789")) { if (unit == Unit::plain && t == "c") { value = 0; return true; } return false; } float v = num.getFloatValue();
    if (unit == Unit::percent) v *= 0.01f; else if (unit == Unit::plain && max <= 1.0f) v *= t.startsWithChar ('l') ? -0.01f : 0.01f; else if (unit == Unit::hz && t.containsChar ('k')) v *= 1000.0f; else if (unit == Unit::ms && t.endsWithChar ('s') && ! t.endsWith ("ms")) v *= 1000.0f; else if (unit == Unit::seconds && t.endsWith ("ms")) v *= 0.001f;
    note = 0; value = juce::jlimit (min, max, v); if (steps > 0) setNormalised ((value - min) / (max - min)); return true;
}
juce::String Param::text() const
{
    if (note > 0) return noteName (note);
    auto sign = [] (float v) { return juce::String (v > 0.05f ? "+" : (v < -0.05f ? "-" : "")); };
    switch (unit)
    {
        case Unit::percent: return juce::String (juce::roundToInt (value * 100.0f)) + "%";
        case Unit::db:      return sign (value) + juce::String (std::abs (value), 1) + " dB";
        case Unit::hz:
        {
            const float a = std::abs (value);
            const auto s = a >= 1000.0f ? juce::String (a / 1000.0f, a >= 10000 ? 1 : 2).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + " kHz"
                                        : (a >= 100.0f ? juce::String (juce::roundToInt (a)) : juce::String (a, 1).trimCharactersAtEnd ("0").trimCharactersAtEnd (".")) + " Hz";
            return (min < 0 ? sign (value) : juce::String()) + s;
        }
        case Unit::ms:      return value >= 100 ? juce::String (juce::roundToInt (value)) + " ms" : juce::String (value, 1) + " ms";
        case Unit::ratio:   return juce::String (value, value < 10 ? 1 : 0).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + ":1";
        case Unit::q:       return juce::String (value, 2);
        case Unit::semis:   return sign (value) + juce::String (std::abs (value), 1) + " st";
        case Unit::seconds: return juce::String (value, 2) + " s";
        case Unit::count:   return value < 0.5f ? juce::String ("Off") : juce::String (juce::roundToInt (value));
        case Unit::plain:   return std::abs (value) < 0.02f ? "C" : (value < 0 ? "L" : "R") + juce::String (juce::roundToInt (std::abs (value) * 100));
    }
    return juce::String (value);
}

void convolveForTests (juce::AudioBuffer<float>& b, const juce::AudioBuffer<float>& ir) { convolve (b, ir); }
// ---- Effect / Chain --------------------------------------------------------------------------------------------------
void Effect::addParam (const juce::String& name, float min, float max, float def, Unit unit, bool logScale)
{
    Param pr;
    pr.name = name; pr.min = min; pr.max = max; pr.def = def; pr.value = def; pr.unit = unit; pr.logScale = logScale;
    params.push_back (pr);
}
juce::ValueTree Effect::toTree() const
{
    juce::ValueTree t ("FX");
    t.setProperty ("type", type, nullptr);
    t.setProperty ("on", on, nullptr);
    t.setProperty ("mode", mode, nullptr);
    for (size_t i = 0; i < params.size(); ++i) t.setProperty ("p" + juce::String ((int) i), params[i].value, nullptr);
    for (size_t i = 0; i < params.size(); ++i) if (params[i].note > 0) t.setProperty ("n" + juce::String ((int) i), params[i].note, nullptr);
    return t;
}
void Effect::fromTree (const juce::ValueTree& t)
{
    on = t.getProperty ("on", true);
    mode = juce::jlimit (0, juce::jmax (0, modes.size() - 1), (int) t.getProperty ("mode", 0));
    for (size_t i = 0; i < params.size(); ++i)
    {
        const auto key = "p" + juce::String ((int) i);
        params[i].note = params[i].timed ? juce::jlimit (0, (int) Param::numNotes, (int) t.getProperty ("n" + juce::String ((int) i), 0)) : 0;
        if (t.hasProperty (key)) params[i].value = params[i].note > 0 ? (float) t.getProperty (key) : juce::jlimit (params[i].min, params[i].max, (float) t.getProperty (key));
    }
}
std::unique_ptr<Effect> Effect::clone() const
{
    auto e = createEffect (type);
    if (e != nullptr) e->fromTree (toTree());
    return e;
}

Chain& Chain::operator= (const Chain& other)
{
    if (this == &other) return *this;
    effects.clear();
    for (const auto& e : other.effects) if (auto c = e->clone()) effects.push_back (std::move (c));
    return *this;
}
void Pass::apply (juce::AudioBuffer<float>& b) const
{
    if (stopAt < 0) return;
    const int n = b.getNumSamples(), a = juce::jlimit (0, n, stopAt), e = juce::jlimit (a, n, stopAt + juce::jmax (1, stopLen)), stay = juce::jlimit (juce::jmin (n, 1), n, juce::jmax (e, keep));
    for (int ch = 0; ch < b.getNumChannels(); ++ch) { if (e > a) b.applyGainRamp (ch, a, e - a, 1.0f, juce::jmax (0.0f, 1.0f - (float) (e - a) / (float) juce::jmax (1, stopLen))); if (n > e) b.clear (ch, e, n - e); }
    b.setSize (b.getNumChannels(), stay, true, true, false);
}
void Chain::process (juce::AudioBuffer<float>& buf, double sr, const Pass& pass) const
{
    juce::ScopedNoDenormals quiet;
    bool stopped = pass.stopAt < 0;
    for (const auto& e : effects)
    {
        if (! e->on) continue;
        const bool rings = e->ringsOn();
        if (rings && pass.noTails) { e->processDry (buf, sr); continue; }
        if (rings && ! stopped) { e->hearWhole (buf); pass.apply (buf); stopped = true; }
        const double tail = e->tailSeconds();
        if (tail > 0.0)
        {
            const int extra = (int) (tail * sr);
            const int newLen = juce::jmin (buf.getNumSamples() + extra, (int) (14.0 * sr));
            if (newLen > buf.getNumSamples()) buf.setSize (buf.getNumChannels(), newLen, true, true, false);
        }
        e->process (buf, sr);
    }
    if (! stopped) pass.apply (buf);
}
bool Chain::ringsOn() const { for (auto& e : effects) if (e->on && e->ringsOn()) return true; return false; }
void Chain::followTempo (double bpm) { for (auto& e : effects) e->followTempo (bpm); }
bool Chain::usesTempo() const { for (auto& e : effects) if (e->on && e->usesTempo()) return true; return false; }
juce::ValueTree Chain::toTree (const juce::String& name) const
{
    juce::ValueTree t (name);
    for (const auto& e : effects) t.appendChild (e->toTree(), nullptr);
    return t;
}
void Chain::fromTree (const juce::ValueTree& t)
{
    effects.clear();
    for (const auto& c : t)
        if (auto e = createEffect (c.getProperty ("type").toString()))
        {
            e->fromTree (c);
            effects.push_back (std::move (e));
        }
}
int Chain::countOn() const
{
    int n = 0;
    for (const auto& e : effects) if (e->on) ++n;
    return n;
}

// ---- EQ --------------------------------------------------------------------------------------------------------------
juce::String EqBand::typeName (int t)
{
    static const char* names[] { "Low cut", "Low shelf", "Bell", "Notch", "High shelf", "High cut" };
    return names[juce::jlimit (0, numTypes - 1, t)];
}
static void eqBandFilters (const EqBand& b, double sr, std::vector<Biquad>& out)
{
    switch (b.type)
    {
        case EqBand::lowCut:   for (int i = 0; i < 2; ++i) out.push_back (Biquad::make (Biquad::hp, b.freq, b.q, 0, sr)); break;
        case EqBand::highCut:  for (int i = 0; i < 2; ++i) out.push_back (Biquad::make (Biquad::lp, b.freq, b.q, 0, sr)); break;
        case EqBand::lowShelf: out.push_back (Biquad::make (Biquad::lowShelf, b.freq, b.q, b.gain, sr)); break;
        case EqBand::highShelf:out.push_back (Biquad::make (Biquad::highShelf, b.freq, b.q, b.gain, sr)); break;
        case EqBand::notch:    out.push_back (Biquad::make (Biquad::notch, b.freq, b.q, 0, sr)); break;
        default:               out.push_back (Biquad::make (Biquad::peak, b.freq, b.q, b.gain, sr)); break;
    }
}
double EqBand::magnitudeDb (double hz, double sr) const
{
    std::vector<Biquad> f;
    eqBandFilters (*this, sr, f);
    double db = 0;
    for (const auto& bq : f) db += bq.magnitudeDb (hz, sr);
    return db;
}
// ---- Waveshaper -----------------------------------------------------------------------------------------------------
WaveshaperEffect::WaveshaperEffect() : Effect ("Waveshaper")
{
    modes = { "Sine fold", "Chebyshev", "Asymmetric", "Quantize", "Drawn" };
    addParam ("AMOUNT", 0, 1, 1.0f, Unit::percent);
    addParam ("SYMMETRY", 0, 1, 0.5f, Unit::percent);
    addParam ("MIX", 0, 1, 0.7f, Unit::percent);
    addParam ("DRIVE", -36, 36, 0, Unit::db);                                     // V18, all from here on. Below 0: for a sound that is loud already
    addParam ("THRESHOLD", -50, 0, -14, Unit::db);                                // Bass Shaper: where it begins to bend
    addParam ("CURVE", 0, 1, 0.35f, Unit::percent); addParam ("DEPTH", 0, 1, 0.30f, Unit::percent); addParam ("LINEAR", 0, 1, 0.50f, Unit::percent); addParam ("DAMP", 0, 1, 0, Unit::percent); addParam ("PERIOD", 0, 1, 0.40f, Unit::percent);   // Waveshaper
    addParam ("COLOR", 0, 1, 1, Unit::percent); params.back().toggle = true; addParam ("LOWS", -1, 1, 0, Unit::percent); addParam ("HIGHS", -1, 1, 0, Unit::percent); addParam ("FREQUENCY", 30, 18500, 2500, Unit::hz, true); addParam ("WIDTH", 0, 1, 0.5f, Unit::percent);
    addParam ("CLIP", 0, 2, 0, Unit::count); params.back().hidden = true; params.back().steps = 2; addParam ("OUTPUT", -36, 0, 0, Unit::db);
    knobOrder = { drive, threshold, amount, symmetry, bend3, ripple, linear, damp, period, colour, lows, highs, hertz, width, clip, output, mixKnob };
    mode = drawn; kind = firstStart;   // a new one starts as a soft curve, ready to be drawn over
    for (int i = 0; i < points; ++i) curve[(size_t) i] = std::tanh (3.0f * (float) i / (float) (points - 1)) / std::tanh (3.0f);
    nodes = startShape (0);
}
float WaveshaperEffect::along (const std::vector<Node>& v, float x)
{
    if (v.empty()) return x;
    if (x <= v.front().x) return v.front().y;
    for (size_t i = 1; i < v.size(); ++i)
        if (x <= v[i].x)
        {
            const auto& a = v[i - 1]; const auto& b = v[i]; const float u = (x - a.x) / juce::jmax (1.0e-6f, b.x - a.x), k = a.bend * 7.0f;
            return a.y + (b.y - a.y) * (std::abs (k) < 0.01f ? u : (std::exp (k * u) - 1.0f) / (std::exp (k) - 1.0f));
        }
    return v.back().y;
}
std::vector<WaveshaperEffect::Node> WaveshaperEffect::startShape (int w)
{
    if (w == 0) return { { -1, -1, 0.58f }, { 0, 0, -0.58f }, { 1, 1, 0 } };
    if (w == 1) return { { -1, -1, 0 }, { -0.4f, -1, 0 }, { 0.4f, 1, 0 }, { 1, 1, 0 } };
    if (w == 2) return { { -1, 1, -0.2f }, { -0.7f, -0.2f, 0.25f }, { -0.36f, -1, -0.25f }, { 0, 0, 0.25f }, { 0.36f, 1, -0.25f }, { 0.7f, 0.2f, 0.2f }, { 1, -1, 0 } };
    if (w == 3) return { { -1, -1, 0.26f }, { -0.5f, -0.707f, 0.06f }, { 0, 0, -0.06f }, { 0.5f, 0.707f, -0.26f }, { 1, 1, 0 } };
    if (w == 4) { std::vector<Node> v; for (int i = -4; i <= 4; ++i) { const float y = (float) i / 4.0f; v.push_back ({ juce::jmax (-1.0f, y - 0.115f), y, 0 }); v.push_back ({ juce::jmin (1.0f, y + 0.115f), y, 0 }); } return v; }
    if (w == 5) return { { -1, -0.35f, 0 }, { 0, 0, -0.62f }, { 1, 1, 0 } };
    return { { -1, -1, 0 }, { 0, 0, 0 }, { 1, 1, 0 } };
}
bool WaveshaperEffect::knobUsed (int i) const { return i == threshold ? kind == bassShaper : i == symmetry ? kind != waveshaper : i < bend3 || i > period || kind == waveshaper; }
juce::String WaveshaperEffect::shapeName (int k) { return k < 0 ? juce::String ("Drawn") : k < numCurves ? curveNames()[k] : k < lift ? startNames()[k - firstStart] : k == lift ? juce::String ("Lift") : juce::String (shapes::name (k)); }
juce::String WaveshaperEffect::typeWord() const { return mode == drawn ? shapeName (kind) : Effect::typeWord(); }
float WaveshaperEffect::wideOf (int k) { return k == sinoidFold ? 3.2f : k < waveshaper ? 2.0f : k < shapes::perGroup ? 1.0f : shapes::wide (k); }
namespace
{
Biquad colourLows (const WaveshaperEffect& w, double way, double sr) { return Biquad::make (Biquad::lowShelf, WaveshaperEffect::lowsAt, 0.6, way * WaveshaperEffect::mostColour * w.p (WaveshaperEffect::lows), sr); }
Biquad colourHighs (const WaveshaperEffect& w, double way, double sr) { return Biquad::make (Biquad::peak, w.p (WaveshaperEffect::hertz), 6.0 * std::pow (0.05, (double) w.p (WaveshaperEffect::width)), way * WaveshaperEffect::mostColour * w.p (WaveshaperEffect::highs), sr); }
// Points and bends on any shape: where it turns round and where it jumps, then more of them wherever the bends alone don't follow it
std::vector<WaveshaperEffect::Node> laidOn (const std::function<float (float)>& at)
{
    using Node = WaveshaperEffect::Node; constexpr int n = 1000; std::vector<float> y; for (int i = -n; i <= n; ++i) y.push_back (juce::jlimit (-1.0f, 1.0f, at ((float) i / (float) n))); const int last = 2 * n; std::vector<int> on { 0, n, last };
    for (int i = 1; i < last; ++i) { const float a = y[(size_t) i] - y[(size_t) i - 1], b = y[(size_t) i + 1] - y[(size_t) i]; if (std::abs (a) > 0.05f) { on.push_back (i - 1); on.push_back (i); } else if (a * b < 0 || (a == 0.0f) != (b == 0.0f)) on.push_back (i); }
    std::sort (on.begin(), on.end()); on.erase (std::unique (on.begin(), on.end()), on.end());
    auto bent = [&] (int a, int b) { const float whole = y[(size_t) b] - y[(size_t) a]; if (std::abs (whole) < 0.01f) return 0.0f; const float r = juce::jlimit (0.03f, 0.97f, (y[(size_t) ((a + b) / 2)] - y[(size_t) a]) / whole); return juce::jlimit (-1.0f, 1.0f, 2.0f * std::log (1.0f / r - 1.0f) / 7.0f); };
    auto worst = [&] (int a, int b, int& where) { const std::vector<Node> two { { 0, y[(size_t) a], bent (a, b) }, { 1, y[(size_t) b], 0 } }; float off = 0; for (int i = a + 1; i < b; ++i) if (const float e = std::abs (WaveshaperEffect::along (two, (float) (i - a) / (float) (b - a)) - y[(size_t) i]); e > off) { off = e; where = i; } return off; };
    for (int more = 0; more < 24; ++more) { float most = 0.03f; int put = -1; for (size_t i = 0; i + 1 < on.size(); ++i) { int w = 0; if (const float e = worst (on[i], on[i + 1], w); e > most) { most = e; put = juce::jlimit (on[i] + 1, on[i + 1] - 1, w); } } if (put < 0) break; on.insert (std::lower_bound (on.begin(), on.end(), put), put); if (put != n) { const int other = last - put; if (! std::binary_search (on.begin(), on.end(), other)) on.insert (std::lower_bound (on.begin(), on.end(), other), other); } }   // (always one on each side, so an even shape stays even)
    std::vector<Node> v; for (size_t i = 0; i < on.size(); ++i) v.push_back ({ (float) (on[i] - n) / (float) n, y[(size_t) on[i]], i + 1 < on.size() ? bent (on[i], on[i + 1]) : 0.0f }); return v;
}
}
double WaveshaperEffect::colourDb (double hz) const { return colourLows (*this, 1, 48000).magnitudeDb (hz, 48000) + colourHighs (*this, 1, 48000).magnitudeDb (hz, 48000); }
float WaveshaperEffect::driven() const { return dbToGain (p (drive)); }
float WaveshaperEffect::curveAt (int which, float x) const
{
    const float a = std::abs (x), s = x < 0 ? -1.0f : 1.0f; constexpr float half = juce::MathConstants<float>::halfPi, round = juce::MathConstants<float>::twoPi;
    switch (which)
    {
        case analogClip:  { constexpr float t = 0.737f; return a <= t ? x : s * (1 - (1 - t) * std::exp ((t - a) / (1 - t))); }   // straight up to three quarters, then softly into the ceiling (measured, his recordings of 30 Dec: also the next two)
        case softSine:    return a >= 1 ? s : std::sin (half * x);                                          // a quarter of a sine up to the ceiling: the roundest
        case bassShaper:  { const float t = dbToGain (p (threshold)); return a <= t ? x : t > 0.999f ? s : s * (t + (1 - t) * (1 - std::exp ((t - a) / (1 - t)))); }   // straight up to THRESHOLD, from there on it nears the ceiling and never bends sharply
        case mediumCurve: return a <= 1.0f / 3.0f ? 2 * x : a >= 2.0f / 3.0f ? s : s * (1 - juce::square (2 - 3 * a) / 3.0f);   // twice as steep, and at two thirds it is full
        case hardCurve:   return std::atan (10.0f * x) / half;                                                   // steeper still, and it nears the ceiling without ever touching it
        case sinoidFold:  return std::sin (half * x);                                                        // over the ceiling it folds back, again and again
        case digitalClip: return juce::jlimit (-1.0f, 1.0f, x);                                              // straight, then cut off
        case waveshaper:                                                                                     // CURVE bends it (third harmonic), DEPTH lays a sine over it, PERIOD is how close its waves are, LINEAR how steep the straight part is, DAMP holds down what is quiet
        {
            const float q = juce::jlimit (-1.0f, 1.0f, x), hold = p (damp) * 0.45f; float y = q * 2.0f * p (linear) + p (bend3) * 2.6f * (q - q * q * q) + p (ripple) * 0.6f * std::sin (round * (1.0f + 9.0f * p (period)) * q); if (hold > 0.001f) y *= 1 - std::exp (-(q * q) / (hold * hold)); return curveAt (analogClip, y);
        }
        case lift: { const float r = std::sqrt (a); return r <= 0.264f ? x * 3.455f : s * juce::square (juce::jmin (1.0f, 0.4907f + 0.692f * (r - 0.264f))); }   // everything quiet comes up by 10.8 dB, from about -23 dB on it bends towards the ceiling (his screenshot, 29 Dec)
        default: break;
    }
    if (which >= firstStart && which < lift) { static const auto starts = [] { std::vector<std::vector<Node>> v; for (int i = firstStart; i < lift; ++i) v.push_back (startShape (i - firstStart)); return v; }(); return along (starts[(size_t) (which - firstStart)], juce::jlimit (-1.0f, 1.0f, x)); }
    return which >= shapes::perGroup && which < numShapes ? shapes::at (which, x) : x;
}
std::vector<WaveshaperEffect::Node> WaveshaperEffect::pointsOn (int which) const
{
    if (which >= firstStart && which < lift) return startShape (which - firstStart);
    if (which >= lift) { static const auto laid = [] { std::vector<std::vector<Node>> v; const WaveshaperEffect any; for (int k = lift; k < numShapes; ++k) v.push_back (laidOn ([&any, k] (float x) { return any.curveAt (k, x); })); return v; }(); return which < numShapes ? laid[(size_t) (which - lift)] : startShape (6); }
    const int n = which == waveshaper ? 12 : which == digitalClip ? 1 : which == bassShaper ? 4 : 2; std::vector<Node> v; auto at = [&] (float x) { return juce::jlimit (-1.0f, 1.0f, curveAt (which, x)); };
    for (int i = -n; i <= n; ++i) { const float x = (float) i / (float) n, z = (float) (i + 1) / (float) n; Node q { x, at (x), 0 }; if (i < n) { const float whole = at (z) - q.y; if (std::abs (whole) > 0.01f) { const float r = juce::jlimit (0.03f, 0.97f, (at ((x + z) * 0.5f) - q.y) / whole); q.bend = juce::jlimit (-1.0f, 1.0f, 2.0f * std::log (1.0f / r - 1.0f) / 7.0f); } } v.push_back (q); }   // (bent so that the middle of every piece lies on the curve)
    return v;
}
void WaveshaperEffect::setCurve (int which)
{
    if (which < 0 || which >= numShapes) return; mode = drawn; kind = which; nodes = pointsOn (which); if (std::abs (p (drive)) < 0.05f && (which == analogClip || which == bassShaper || which == digitalClip)) params[drive].value = 9.0f;   // (without any DRIVE these three do nothing yet)
}
std::vector<WaveshaperEffect::Node> WaveshaperEffect::nodesNow() const
{
    if (named()) return pointsOn (kind);
    if (mode == drawn && ! nodes.empty()) return nodes;
    std::vector<Node> v; constexpr int n = 8; for (int i = -n; i <= n; ++i) { const float x = (float) i / (float) n; v.push_back ({ x, juce::jlimit (-1.0f, 1.0f, transfer (x)), 0 }); } return v;
}
void WaveshaperEffect::setNodes (std::vector<Node> v)
{
    setShape (false, std::move (v));
}
void WaveshaperEffect::setShape (bool first, std::vector<Node> v)
{
    if (v.size() < 2) return;
    std::stable_sort (v.begin(), v.end(), [] (const Node& a, const Node& b) { return a.x < b.x; });
    for (auto& q : v) { q.x = juce::jlimit (-1.0f, 1.0f, q.x); q.y = juce::jlimit (-1.0f, 1.0f, q.y); q.bend = juce::jlimit (-1.0f, 1.0f, q.bend); }
    if (mode != drawn) { nodes = nodesNow(); mode = drawn; params[0].value = 1.0f; }
    if (first && nodes.empty()) nodes = nodesNow();
    if (! first) kind = own; else if (kind >= 0) nodes = pointsOn (kind);
    (first ? from : nodes) = std::move (v);
}
float WaveshaperEffect::transfer (float v) const
{
    const float a = p (0); if (mode == drawn && (kind >= 0 || std::abs (p (drive)) > 0.001f) && (kind >= 0 || ! nodes.empty()))   // V18
    {
        const float x = v * driven(), y0 = from.empty() ? v : along (from, juce::jlimit (-1.0f, 1.0f, v)) - along (from, 0.0f), y = kind >= 0 ? curveAt (kind, x) : along (nodes, juce::jlimit (-1.0f, 1.0f, x)) - along (nodes, 0.0f); return y0 + (y - y0) * a;
    }
    switch (mode)
    {
        case 0: return std::sin (v * (1.0f + a * 9.0f));
        case 1: { const float t = juce::jlimit (-1.0f, 1.0f, v * (1.0f + a * 2.0f)); return t * (1 - a) + (4 * t * t * t - 3 * t) * a; }
        case 2: return v > 0 ? std::tanh (v * (1 + a * 8)) : std::tanh (v * (1 + a * 2)) * (1 - a * 0.5f);
        case 3: { const float steps = 2.0f + (1.0f - a) * 30.0f; return std::round (v * steps) / steps; }
        default: break;
    }
    if (! nodes.empty())   // (a curve that doesn't pass through the middle: the part of it that would only be a steady offset is taken off, so silence stays silent)
    {
        const float y = along (nodes, juce::jlimit (-1.0f, 1.0f, v)) - along (nodes, 0.0f);
        const float y0 = from.empty() ? v : along (from, juce::jlimit (-1.0f, 1.0f, v)) - along (from, 0.0f);
        return y0 + (y - y0) * a;
    }
    // the drawn curve; it always starts at nothing in, nothing out, so silence stays silent
    const float x = juce::jmin (1.0f, std::abs (v)) * (float) (points - 1);
    const int k = juce::jmin ((int) x, points - 2);
    const float y0 = k == 0 ? 0.0f : curve[(size_t) k], y = y0 + (curve[(size_t) k + 1] - y0) * (x - (float) k);
    return v + (std::copysign (y, v) - v) * a;
}
std::vector<float> WaveshaperEffect::shownCurve() const
{
    std::vector<float> out;
    for (int i = 0; i < 257; ++i) out.push_back (juce::jlimit (-1.0f, 1.0f, transfer ((float) i / 256.0f)));
    return out;
}
void WaveshaperEffect::draw (float x0, float y0, float x1, float y1)
{
    if (kind >= 0) { nodes = pointsOn (kind); kind = own; }
    if (mode != drawn)   // from here on it is the user's own, starting from the shape on show
    {
        std::vector<float> now;
        for (int i = 0; i < points; ++i) now.push_back (juce::jlimit (0.0f, 1.0f, transfer ((float) i / (float) (points - 1))));
        std::copy (now.begin(), now.end(), curve.begin()); nodes.clear();
        mode = drawn;
        params[0].value = 1.0f;
    }
    if (! nodes.empty()) { for (int i = 0; i < points; ++i) curve[(size_t) i] = juce::jlimit (0.0f, 1.0f, along (nodes, (float) i / (float) (points - 1))); nodes.clear(); }   // (free drawing)
    if (x1 < x0) { std::swap (x0, x1); std::swap (y0, y1); }
    const float m = (float) (points - 1);
    const int a = juce::jlimit (0, points - 1, juce::roundToInt (x0 * m)), b = juce::jlimit (0, points - 1, juce::roundToInt (x1 * m));
    for (int i = a; i <= b; ++i)
        curve[(size_t) i] = juce::jlimit (0.0f, 1.0f, b == a ? y1 : y0 + (y1 - y0) * (float) (i - a) / (float) (b - a));
}
void WaveshaperEffect::process (juce::AudioBuffer<float>& b, double sr)
{
    const float sym = named() && kind == waveshaper ? 0.0f : (p (1) - 0.5f) * 1.2f; const bool col = coloured();
    if (named() || std::abs (p (drive)) > 0.001f || col)   // V18: four times as finely, so no wrong tones come in; as loud as it came in, whatever DRIVE does
    {
        const juce::AudioBuffer<float> dry (b); const float was = rms (b); if (was > 1.0e-7f)
        {
            const float lean = sym * 0.3f, off = transfer (lean); float uneven = 0; for (int i = 1; i <= 16; ++i) uneven = juce::jmax (uneven, std::abs (transfer (lean + (float) i / 16.0f) + transfer (lean - (float) i / 16.0f) - 2 * off));
            if (col) { runFilter (colourLows (*this, 1, sr), b); runFilter (colourHighs (*this, 1, sr), b); }
            std::array<float, 2> before { 0, 0 }; const bool steep = named() && kind == hardCurve;   // (so steep that even four times as finely is not enough: what lies between two points counts as well)
            satur::upFour (b, [this, lean, off, steep, &before] (int ch, float* x, int n) { if (! steep) { for (int i = 0; i < n; ++i) x[i] = transfer (x[i] + lean) - off; return; } float a = before[(size_t) (ch & 1)]; for (int i = 0; i < n; ++i) { const float z = x[i], h = 0.25f * (z - a); x[i] = (transfer (a + lean) + 4 * transfer (a + h + lean) + 2 * transfer (a + 2 * h + lean) + 4 * transfer (a + 3 * h + lean) + transfer (z + lean)) / 12.0f - off; a = z; } before[(size_t) (ch & 1)] = a; });
            if (col) { runFilter (colourHighs (*this, -1, sr), b); runFilter (colourLows (*this, -1, sr), b); }
            if (uneven > 0.02f) runFilter (Biquad::make (Biquad::hp, 10, 0.70710678, 0, sr), b);   // (not the same on both sides: that would push the whole sound off its middle line)
            if (const float now = rms (b); now > 1.0e-6f) b.applyGain (1.0f + (was / now - 1.0f) * 0.8f); mixDryWet (b, dry, p (2));
        }
    }
    else shape (b, p (2), 0.8f, [this, sym] (float x, int) { return transfer (x + sym * 0.3f); });
    // the very end: Clip keeps it under the ceiling, OUTPUT turns that down
    if (const int c = juce::roundToInt (p (clip)); c > 0) { satur::upFour (b, [this, c] (int, float* x, int n) { for (int i = 0; i < n; ++i) x[i] = c == 1 ? curveAt (analogClip, x[i]) : juce::jlimit (-1.0f, 1.0f, x[i]); }); for (int ch = 0; ch < b.getNumChannels(); ++ch) juce::FloatVectorOperations::clip (b.getWritePointer (ch), b.getReadPointer (ch), -1.0f, 1.0f, b.getNumSamples()); }
    if (p (output) < -0.01f) b.applyGain (dbToGain (p (output)));
}
juce::ValueTree WaveshaperEffect::toTree() const
{
    auto t = Effect::toTree();
    juce::StringArray c;
    for (float v : curve) c.add (juce::String (v, 4));
    t.setProperty ("curve", c.joinIntoString (" "), nullptr);
    juce::StringArray q; for (auto& v : nodes) q.add (juce::String (v.x, 4) + "," + juce::String (v.y, 4) + "," + juce::String (v.bend, 4));
    t.setProperty ("nodes", q.joinIntoString (" "), nullptr);
    if (kind >= 0) t.setProperty ("curveKind", kind, nullptr);
    q.clear(); for (auto& v : from) q.add (juce::String (v.x, 4) + "," + juce::String (v.y, 4) + "," + juce::String (v.bend, 4)); if (! q.isEmpty()) t.setProperty ("from", q.joinIntoString (" "), nullptr);
    return t;
}
void WaveshaperEffect::fromTree (const juce::ValueTree& t)
{
    Effect::fromTree (t);
    nodes.clear(); from.clear();   // (saved before V12: only the curve)
    kind = juce::jlimit (-1, (int) numShapes - 1, (int) t.getProperty ("curveKind", -1));
    for (int k = 0; k < 2; ++k) for (const auto& n : juce::StringArray::fromTokens (t.getProperty (k ? "from" : "nodes").toString(), " ", "")) { const auto v = juce::StringArray::fromTokens (n, ",", ""); if (v.size() == 3) (k ? from : nodes).push_back ({ v[0].getFloatValue(), v[1].getFloatValue(), v[2].getFloatValue() }); }
    if (nodes.size() == 1) nodes.clear();
    if (from.size() == 1) from.clear();
    if (nodes.empty() && ! t.hasProperty ("curve") && ! t.hasProperty ("mode")) nodes = startShape (0);
    const auto c = juce::StringArray::fromTokens (t.getProperty ("curve").toString(), " ", "");
    if (c.size() == points) for (int i = 0; i < points; ++i) curve[(size_t) i] = juce::jlimit (0.0f, 1.0f, c[i].getFloatValue());
}

EqEffect::EqEffect() : Effect ("EQ")
{
    modes = { "Stereo", "Mid", "Side" };
    bands[0] = { true, EqBand::lowCut, 30.0f, 0.0f, 0.71f };
    bands[1] = { true, EqBand::bell, 110.0f, 0.0f, 0.9f };
    bands[2] = { true, EqBand::bell, 420.0f, 0.0f, 1.4f };
    bands[3] = { true, EqBand::highShelf, 6000.0f, 0.0f, 0.71f };
    bands[4] = { false, EqBand::bell, 1000.0f, 0.0f, 0.71f };
    bands[5] = { false, EqBand::bell, 2500.0f, 0.0f, 0.71f };
    bands[6] = { false, EqBand::notch, 3500.0f, 0.0f, 4.0f };
    bands[7] = { false, EqBand::highCut, 18000.0f, 0.0f, 0.71f };
}
double EqEffect::responseDb (double hz, double sr) const
{
    double db = 0;
    for (const auto& b : bands) if (b.on) db += b.magnitudeDb (hz, sr);
    return db;
}
void EqEffect::process (juce::AudioBuffer<float>& buf, double sr)
{
    std::vector<Biquad> filters;
    for (const auto& b : bands) if (b.on) eqBandFilters (b, sr, filters);
    if (filters.empty()) return;
    if (mode == 0 || buf.getNumChannels() < 2)
    {
        for (auto& f : filters) runFilter (f, buf);
        return;
    }
    // Mid or Side only
    const int n = buf.getNumSamples();
    juce::AudioBuffer<float> ms (1, n), other (1, n);
    for (int i = 0; i < n; ++i)
    {
        const float l = buf.getSample (0, i), r = buf.getSample (1, i);
        ms.setSample (0, i, mode == 1 ? (l + r) * 0.5f : (l - r) * 0.5f);
        other.setSample (0, i, mode == 1 ? (l - r) * 0.5f : (l + r) * 0.5f);
    }
    for (auto& f : filters) runFilter (f, ms);
    for (int i = 0; i < n; ++i)
    {
        const float m = mode == 1 ? ms.getSample (0, i) : other.getSample (0, i);
        const float s = mode == 1 ? other.getSample (0, i) : ms.getSample (0, i);
        buf.setSample (0, i, m + s);
        buf.setSample (1, i, m - s);
    }
}
juce::ValueTree EqEffect::toTree() const
{
    auto t = Effect::toTree();
    t.setProperty ("selected", selected, nullptr);
    for (size_t i = 0; i < bands.size(); ++i)
    {
        juce::ValueTree b ("BAND");
        b.setProperty ("on", bands[i].on, nullptr);
        b.setProperty ("type", bands[i].type, nullptr);
        b.setProperty ("freq", bands[i].freq, nullptr);
        b.setProperty ("gain", bands[i].gain, nullptr);
        b.setProperty ("q", bands[i].q, nullptr);
        t.appendChild (b, nullptr);
    }
    return t;
}
void EqEffect::fromTree (const juce::ValueTree& t)
{
    Effect::fromTree (t);
    selected = juce::jlimit (0, 7, (int) t.getProperty ("selected", 2));
    int i = 0;
    for (const auto& b : t)
    {
        if (! b.hasType ("BAND") || i >= 8) continue;
        bands[(size_t) i] = { (bool) b.getProperty ("on"), juce::jlimit (0, EqBand::numTypes - 1, (int) b.getProperty ("type")),
                              juce::jlimit (20.0f, 20000.0f, (float) b.getProperty ("freq")),
                              juce::jlimit (-24.0f, 24.0f, (float) b.getProperty ("gain")),
                              juce::jlimit (0.1f, 18.0f, (float) b.getProperty ("q")) };
        ++i;
    }
}

// ---- Splitter ----------------------------------------------------------------------------------------------------------
SplitterEffect::SplitterEffect (bool threeBands) : Effect (threeBands ? "Splitter L/M/H" : "Splitter L/H"), three (threeBands)
{
    modes = { "24 dB/oct", "48 dB/oct" };
    addParam (three ? "X-LOW" : "SPLIT", 30, 16000, three ? 120.0f : 150.0f, Unit::hz, true);
    addParam ("X-HIGH", 30, 16000, 1500, Unit::hz, true);
}
double SplitterEffect::tailSeconds() const
{
    double t = 0;
    for (int b = 0; b < numBands(); ++b)
        for (const auto& e : bandChains[(size_t) b].effects)
            if (e->on) t += e->tailSeconds();
    return juce::jmin (11.0, t);
}
void SplitterEffect::process (juce::AudioBuffer<float>& buf, double sr) { run (buf, sr, {}); }
void SplitterEffect::processDry (juce::AudioBuffer<float>& buf, double sr) { Pass p_; p_.noTails = true; run (buf, sr, p_); }
void SplitterEffect::run (juce::AudioBuffer<float>& buf, double sr, const Pass& pass)
{
    const float f1 = crossover (0), f2 = juce::jmax (crossover (0) * 1.2f, crossover (1));
    std::array<juce::AudioBuffer<float>, 3> parts; parts[0] = buf; parts[1] = Divider (slopes[0], f1, sr).split (parts[0]);
    if (three) { Divider second (slopes[1], f2, sr); parts[2] = second.split (parts[1]); second.pass (parts[0]); }
    bool anySolo = false;
    for (int b = 0; b < numBands(); ++b) anySolo = anySolo || solo[(size_t) b];
    int longest = buf.getNumSamples();
    for (int b = 0; b < numBands(); ++b)
    {
        bandChains[(size_t) b].process (parts[(size_t) b], sr, pass);
        longest = juce::jmax (longest, parts[(size_t) b].getNumSamples());
    }
    const int chans = buf.getNumChannels();
    buf.setSize (chans, longest, false, true, false);
    buf.clear();
    for (int b = 0; b < numBands(); ++b)
    {
        if (mute[(size_t) b] || (anySolo && ! solo[(size_t) b])) continue;
        const float g = dbToGain (bandLevelDb[(size_t) b]);
        auto& part = parts[(size_t) b];
        for (int ch = 0; ch < chans; ++ch)
            buf.addFrom (ch, 0, part, juce::jmin (ch, part.getNumChannels() - 1), 0, part.getNumSamples(), g);
    }
}
juce::ValueTree SplitterEffect::toTree() const
{
    auto t = Effect::toTree();
    t.setProperty ("slope0", slopes[0], nullptr); t.setProperty ("slope1", slopes[1], nullptr);
    for (int b = 0; b < 3; ++b)
    {
        auto c = bandChains[(size_t) b].toTree ("BANDCHAIN");
        c.setProperty ("level", bandLevelDb[(size_t) b], nullptr);
        c.setProperty ("mute", mute[(size_t) b], nullptr);
        c.setProperty ("solo", solo[(size_t) b], nullptr);
        t.appendChild (c, nullptr);
    }
    return t;
}
void SplitterEffect::fromTree (const juce::ValueTree& t)
{
    Effect::fromTree (t);
    for (int k = 0; k < 2; ++k) slopes[(size_t) k] = Slope::fit ((int) t.getProperty (k ? "slope1" : "slope0", mode == 1 ? 8 : 4));   // (up to V12: 24 or 48 dB, the same for both)
    int b = 0;
    for (const auto& c : t)
    {
        if (! c.hasType ("BANDCHAIN") || b >= 3) continue;
        bandChains[(size_t) b].fromTree (c);
        bandLevelDb[(size_t) b] = c.getProperty ("level", 0.0f);
        mute[(size_t) b] = c.getProperty ("mute", false);
        solo[(size_t) b] = c.getProperty ("solo", false);
        ++b;
    }
}

// ---- Factory -------------------------------------------------------------------------------------------------------------
const std::vector<EffectInfo>& effectList()
{
    static const std::vector<EffectInfo> list {
        { "Splitter L/H", "low + high, FX per band" }, { "Splitter L/M/H", "low + mid + high, FX per band" },
        { "Distortion", "crunch and grit" }, { "Saturation", "warm, thicker tone" }, { "Waveshaper", "draw the curve" },
        { "Clipper", "louder, cuts the peaks" }, { "EQ", "shape lows, mids, highs" }, { "Filter", "every kind, and a diffuser" },
        { "Compressor", "evens out, more punch" }, { "Multiband", "squash each band" }, { "Hyper / Dimension", "wider, more layered" },
        { "Chorus", "thick, slightly detuned" }, { "Flanger", "jet-like sweep" }, { "Phaser", "swirly, moving tone" },
        { "Bode", "shifts and blurs" }, { "Delay", "echoes" }, { "Reverb", "space and tail" },
        { "Convolve", "real rooms, textures" }, { "Utility", "gain, width, pan, mono" } };
    return list;
}
std::unique_ptr<Effect> freshEffect (const juce::String& type) { auto e = createEffect (type); if (e != nullptr && type == "Delay") e->params[DelayEffect::time].note = Param::noteFrom (2, 0); return e; }
std::unique_ptr<Effect> createEffect (const juce::String& type)
{
    if (type == "Splitter L/H") return std::make_unique<SplitterEffect> (false);
    if (type == "Splitter L/M/H") return std::make_unique<SplitterEffect> (true);
    if (type == "Distortion") return std::make_unique<Distortion>();
    if (type == "Saturation") return std::make_unique<Saturation>();
    if (type == "Waveshaper") return std::make_unique<WaveshaperEffect>();
    if (type == "Clipper") return std::make_unique<Clipper>();
    if (type == "EQ") return std::make_unique<EqEffect>();
    if (type == "Filter") return std::make_unique<FilterEffect>();
    if (type == "Compressor") return std::make_unique<Compressor>();
    if (type == "Multiband") return std::make_unique<Multiband>();
    if (type == "Hyper / Dimension") return std::make_unique<Hyper>();
    if (type == "Chorus") return std::make_unique<Chorus>();
    if (type == "Flanger") return std::make_unique<Flanger>();
    if (type == "Phaser") return std::make_unique<Phaser>();
    if (type == "Bode") return std::make_unique<Bode>();
    if (type == "Delay") return std::make_unique<DelayEffect>();
    if (type == "Reverb") return std::make_unique<Reverb>();
    if (type == "Convolve") return std::make_unique<ConvolveEffect>();
    if (type == "Utility") return std::make_unique<Utility>();
    return nullptr;
}
}
