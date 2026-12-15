#include "Effects.h"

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
void frequencyShift (juce::AudioBuffer<float>& buf, double shiftHz, double sr, double spreadHz)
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
        const double f = shiftHz + (ch == 0 ? -spreadHz : spreadHz);
        auto* d = buf.getWritePointer (ch);
        for (int i = 0; i < n; ++i)
        {
            const auto a = std::complex<double> (in[(size_t) i].real(), in[(size_t) i].imag());
            const auto rot = std::polar (1.0, twoPi * f * i / sr);
            d[i] = (float) (a * rot).real();
        }
    }
}

// Convolution through one big FFT (offline).
void convolve (juce::AudioBuffer<float>& buf, const juce::AudioBuffer<float>& ir)
{
    const int n = buf.getNumSamples(), m = ir.getNumSamples(), total = n + m - 1;
    int order = 1;
    while ((1 << order) < total) ++order;
    const int size = 1 << order;
    juce::dsp::FFT fft (order);
    juce::AudioBuffer<float> out (buf.getNumChannels(), total);
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
    {
        std::vector<juce::dsp::Complex<float>> a ((size_t) size), b ((size_t) size), A ((size_t) size), B ((size_t) size);
        for (int i = 0; i < n; ++i) a[(size_t) i] = { buf.getSample (ch, i), 0.0f };
        for (int i = 0; i < m; ++i) b[(size_t) i] = { ir.getSample (juce::jmin (ch, ir.getNumChannels() - 1), i), 0.0f };
        fft.perform (a.data(), A.data(), false);
        fft.perform (b.data(), B.data(), false);
        for (int k = 0; k < size; ++k) A[(size_t) k] *= B[(size_t) k];
        fft.perform (A.data(), a.data(), true);
        for (int i = 0; i < total; ++i) out.setSample (ch, i, a[(size_t) i].real());
    }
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
class Distortion final : public Effect
{
public:
    Distortion() : Effect ("Distortion")
    {
        modes = { "Tube", "Hard", "Diode", "Fold", "Rectify" };
        addParam ("DRIVE", 0, 1, 0.4f, Unit::percent);
        addParam ("TONE", 500, 18000, 2400, Unit::hz, true);
        addParam ("MIX", 0, 1, 1, Unit::percent);
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        const float gain = dbToGain (p (0) * 36.0f);
        const int m = mode;
        shape (b, p (2), 0.85f, [gain, m] (float x, int)
        {
            const float v = x * gain;
            switch (m)
            {
                case 0: return std::tanh (v + 0.25f) - std::tanh (0.25f);
                case 1: return juce::jlimit (-1.0f, 1.0f, v);
                case 2: return v > 0 ? 1.0f - std::exp (-v) : -(1.0f - std::exp (v)) * 0.6f;
                case 3: return std::sin (v * 1.2f);
                default: return std::abs (std::tanh (v)) * 2.0f - 0.5f;
            }
        });
        juce::AudioBuffer<float> tmp (b);
        runFilter (Biquad::make (Biquad::lp, p (1), 0.707, 0, sr), b);
        juce::ignoreUnused (tmp);
    }
};

class Saturation final : public Effect
{
public:
    Saturation() : Effect ("Saturation")
    {
        modes = { "Tape", "Tube", "Transformer" };
        addParam ("DRIVE", 0, 1, 0.3f, Unit::percent);
        addParam ("WARMTH", 0, 1, 0.55f, Unit::percent);
        addParam ("MIX", 0, 1, 0.8f, Unit::percent);
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        const float k = 1.0f + p (0) * 12.0f;
        const float bias = mode == 1 ? 0.18f : (mode == 2 ? 0.05f : 0.0f);
        if (p (1) > 0.01f) runFilter (Biquad::make (Biquad::lowShelf, 180, 0.7, p (1) * 4.0, sr), b);
        shape (b, p (2), 0.9f, [k, bias] (float x, int)
        {
            return (std::tanh (k * x + bias) - std::tanh (bias)) / std::tanh (k);
        });
        if (p (1) > 0.01f) runFilter (Biquad::make (Biquad::highShelf, 7000, 0.7, -p (1) * 6.0, sr), b);
    }
};

class Waveshaper final : public Effect
{
public:
    Waveshaper() : Effect ("Waveshaper")
    {
        modes = { "Sine fold", "Chebyshev", "Asymmetric", "Quantize" };
        addParam ("AMOUNT", 0, 1, 0.45f, Unit::percent);
        addParam ("SYMMETRY", 0, 1, 0.5f, Unit::percent);
        addParam ("MIX", 0, 1, 0.7f, Unit::percent);
    }
    void process (juce::AudioBuffer<float>& b, double) override
    {
        const float a = p (0), sym = (p (1) - 0.5f) * 1.2f;
        const int m = mode;
        shape (b, p (2), 0.8f, [a, sym, m] (float x, int)
        {
            const float v = x + sym * 0.3f;
            switch (m)
            {
                case 0: return std::sin (v * (1.0f + a * 9.0f));
                case 1: { const float t = juce::jlimit (-1.0f, 1.0f, v * (1.0f + a * 2.0f)); return t * (1 - a) + (4 * t * t * t - 3 * t) * a; }
                case 2: return v > 0 ? std::tanh (v * (1 + a * 8)) : std::tanh (v * (1 + a * 2)) * (1 - a * 0.5f);
                default: { const float steps = 2.0f + (1.0f - a) * 30.0f; return std::round (v * steps) / steps; }
            }
        });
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

class Filter final : public Effect
{
public:
    Filter() : Effect ("Filter")
    {
        modes = { "Low pass", "High pass", "Band pass", "Notch" };
        addParam ("CUTOFF", 20, 20000, 3200, Unit::hz, true);
        addParam ("RES", 0, 1, 0.2f, Unit::percent);
        addParam ("DRIVE", 0, 1, 0.1f, Unit::percent);
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        if (p (2) > 0.01f)
        {
            const float k = 1.0f + p (2) * 6.0f;
            for (int ch = 0; ch < b.getNumChannels(); ++ch)
            {
                auto* d = b.getWritePointer (ch);
                for (int i = 0; i < b.getNumSamples(); ++i) d[i] = std::tanh (d[i] * k) / std::tanh (k);
            }
        }
        const Biquad::Kind kinds[] { Biquad::lp, Biquad::hp, Biquad::bp, Biquad::notch };
        const double q = 0.6 + p (1) * p (1) * 14.0;
        runFilter (Biquad::make (kinds[juce::jlimit (0, 3, mode)], p (0), q, 0, sr), b);
        if (mode < 2) runFilter (Biquad::make (kinds[mode], p (0), 0.6, 0, sr), b);   // 24 dB/oct
    }
};

class Compressor final : public Effect
{
public:
    Compressor() : Effect ("Compressor")
    {
        modes = { "Clean", "Punchy", "Glue" };
        addParam ("THRESH", -60, 0, -18, Unit::db);
        addParam ("RATIO", 1, 20, 4, Unit::ratio);
        addParam ("GAIN", 0, 24, 3, Unit::db);
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        const double atk[] { 2.0, 12.0, 25.0 }, rel[] { 80.0, 120.0, 300.0 };
        const double a = std::exp (-1.0 / (atk[mode] * 0.001 * sr)), r = std::exp (-1.0 / (rel[mode] * 0.001 * sr));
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

class Multiband final : public Effect
{
public:
    Multiband() : Effect ("Multiband")
    {
        modes = { "OTT", "Gentle" };
        addParam ("LOW", 0, 1, 0.3f, Unit::percent);
        addParam ("MID", 0, 1, 0.45f, Unit::percent);
        addParam ("HIGH", 0, 1, 0.2f, Unit::percent);
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        juce::AudioBuffer<float> low (b), mid (b), high (b);
        lrFilter (low, false, 120, sr, false);  lrAllpass (low, 2500, sr, false);
        lrFilter (mid, true, 120, sr, false);   lrFilter (mid, false, 2500, sr, false);
        lrFilter (high, true, 120, sr, false);  lrFilter (high, true, 2500, sr, false);
        juce::AudioBuffer<float>* bands[] { &low, &mid, &high };
        const float strength = mode == 0 ? 0.8f : 0.4f;
        for (int k = 0; k < 3; ++k)
        {
            auto& band = *bands[k];
            const float amt = p (k) * strength;
            const double a = std::exp (-1.0 / (0.003 * sr)), r = std::exp (-1.0 / (0.08 * sr));
            double env = 1.0e-4;
            for (int i = 0; i < band.getNumSamples(); ++i)
            {
                float peak = 0;
                for (int ch = 0; ch < band.getNumChannels(); ++ch) peak = juce::jmax (peak, std::abs (band.getSample (ch, i)));
                env = peak > env ? a * env + (1 - a) * peak : r * env + (1 - r) * peak;
                const float db = juce::Decibels::gainToDecibels ((float) env, -90.0f);
                const float target = -16.0f;
                const float g = db < -70.0f ? 1.0f : dbToGain (juce::jlimit (-18.0f, 18.0f, (target - db) * amt));
                for (int ch = 0; ch < band.getNumChannels(); ++ch) band.setSample (ch, i, band.getSample (ch, i) * g);
            }
        }
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            b.copyFrom (ch, 0, low, ch, 0, b.getNumSamples());
            b.addFrom (ch, 0, mid, ch, 0, b.getNumSamples());
            b.addFrom (ch, 0, high, ch, 0, b.getNumSamples());
        }
    }
};

// Modulated short delays: chorus, flanger, hyper/dimension.
void modDelay (juce::AudioBuffer<float>& b, double sr, double baseMs, double depthMs, double rateHz, double feedback,
               float mix, int voices, double stereoPhase)
{
    ensureStereo (b);
    juce::AudioBuffer<float> dry (b);
    const int n = b.getNumSamples();
    const int size = (int) (sr * 0.08) + 4;
    for (int ch = 0; ch < 2; ++ch)
    {
        std::vector<float> line ((size_t) size, 0.0f);
        int w = 0;
        auto* d = b.getWritePointer (ch);
        float fb = 0;
        for (int i = 0; i < n; ++i)
        {
            const float in = dry.getSample (ch, i);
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
            d[i] = sum;
            w = (w + 1) % size;
        }
    }
    mixDryWet (b, dry, mix);
}

class Chorus final : public Effect
{
public:
    Chorus() : Effect ("Chorus")
    {
        modes = { "Classic", "Wide" };
        addParam ("RATE", 0.05f, 5, 0.8f, Unit::hz, true);
        addParam ("DEPTH", 0, 1, 0.35f, Unit::percent);
        addParam ("MIX", 0, 1, 0.25f, Unit::percent);
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        modDelay (b, sr, 7.0, 1.0 + p (1) * 8.0, p (0), 0.0, p (2), mode == 1 ? 3 : 2, mode == 1 ? 1.6 : 0.8);
    }
};

class Flanger final : public Effect
{
public:
    Flanger() : Effect ("Flanger")
    {
        modes = { "Classic", "Through-zero" };
        addParam ("RATE", 0.02f, 4, 0.4f, Unit::hz, true);
        addParam ("FEEDBACK", 0, 1, 0.5f, Unit::percent);
        addParam ("MIX", 0, 1, 0.3f, Unit::percent);
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        modDelay (b, sr, mode == 1 ? 0.2 : 0.6, 4.0, p (0), p (1) * 0.9, p (2), 1, 0.5);
    }
};

class Hyper final : public Effect
{
public:
    Hyper() : Effect ("Hyper / Dimension")
    {
        modes = { "Wide", "Classic" };
        addParam ("DETUNE", 0, 1, 0.25f, Unit::percent);
        addParam ("SIZE", 0, 1, 0.4f, Unit::percent);
        addParam ("MIX", 0, 1, 0.3f, Unit::percent);
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        modDelay (b, sr, 4.0 + p (1) * 22.0, 0.5 + p (0) * 3.0, 0.9 + p (0) * 2.0, 0.0, p (2), mode == 0 ? 5 : 3, 2.1);
    }
};

class Phaser final : public Effect
{
public:
    Phaser() : Effect ("Phaser")
    {
        modes = { "4-stage", "8-stage" };
        addParam ("RATE", 0.02f, 5, 0.6f, Unit::hz, true);
        addParam ("FEEDBACK", 0, 1, 0.4f, Unit::percent);
        addParam ("MIX", 0, 1, 0.35f, Unit::percent);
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

class Bode final : public Effect
{
public:
    Bode() : Effect ("Bode")
    {
        modes = { "Shift", "Stereo spread" };
        addParam ("SHIFT", -500, 500, 12, Unit::hz);
        addParam ("SPREAD", 0, 1, 0.2f, Unit::percent);
        addParam ("MIX", 0, 1, 0.4f, Unit::percent);
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        ensureStereo (b);
        juce::AudioBuffer<float> dry (b);
        frequencyShift (b, p (0), sr, mode == 1 ? p (1) * 40.0 : p (1) * 8.0);
        mixDryWet (b, dry, p (2));
    }
};

class Delay final : public Effect
{
public:
    Delay() : Effect ("Delay")
    {
        modes = { "Stereo", "Ping-pong" };
        addParam ("TIME", 10, 1000, 180, Unit::ms, true);
        addParam ("FEEDBACK", 0, 0.95f, 0.25f, Unit::percent);
        addParam ("MIX", 0, 1, 0.15f, Unit::percent);
    }
    double tailSeconds() const override
    {
        const double fb = juce::jmax (0.05, (double) p (1));
        const double repeats = juce::jlimit (1.0, 40.0, std::log (0.001) / std::log (fb));
        return juce::jmin (4.0, p (0) * 0.001 * repeats);
    }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        ensureStereo (b);
        juce::AudioBuffer<float> dry (b);
        const int delay = juce::jmax (1, (int) (p (0) * 0.001 * sr));
        const int n = b.getNumSamples();
        juce::AudioBuffer<float> wet (2, n);
        wet.clear();
        for (int i = 0; i < n; ++i)
            for (int ch = 0; ch < 2; ++ch)
            {
                if (i < delay) continue;
                const int src = mode == 1 ? 1 - ch : ch;
                const float v = dry.getSample (ch, i - delay) * (mode == 1 && ch == 1 ? 0.0f : 1.0f)
                              + wet.getSample (src, i - delay) * p (1);
                wet.setSample (ch, i, v);
            }
        for (int ch = 0; ch < 2; ++ch)
        {
            b.copyFrom (ch, 0, dry, ch, 0, n);
            b.addFrom (ch, 0, wet, ch, 0, n, p (2));
        }
    }
};

class Reverb final : public Effect
{
public:
    Reverb() : Effect ("Reverb")
    {
        modes = { "Room", "Hall", "Plate" };
        addParam ("SIZE", 0, 1, 0.35f, Unit::percent);
        addParam ("DECAY", 0, 1, 0.4f, Unit::percent);
        addParam ("MIX", 0, 1, 0.12f, Unit::percent);
    }
    double tailSeconds() const override { return 0.6 + p (0) * 2.0 + p (1) * 1.5 + mode * 0.5; }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        ensureStereo (b);
        juce::Reverb rv;
        juce::Reverb::Parameters prm;
        const float sizeBase[] { 0.35f, 0.7f, 0.55f };
        prm.roomSize = juce::jlimit (0.0f, 0.98f, sizeBase[mode] + p (0) * 0.3f);
        prm.damping = juce::jlimit (0.0f, 1.0f, 1.0f - p (1) * (mode == 2 ? 1.0f : 0.8f));
        prm.wetLevel = p (2);
        prm.dryLevel = 1.0f - p (2) * 0.5f;
        prm.width = 1.0f;
        rv.setParameters (prm);
        rv.setSampleRate (sr);
        rv.processStereo (b.getWritePointer (0), b.getWritePointer (1), b.getNumSamples());
    }
};

class Convolve final : public Effect
{
public:
    Convolve() : Effect ("Convolve")
    {
        modes = { "Spring", "Room", "Plate", "Metal" };
        addParam ("SIZE", 0, 1, 0.6f, Unit::percent);
        addParam ("TONE", 0, 1, 0.5f, Unit::percent);
        addParam ("MIX", 0, 1, 0.2f, Unit::percent);
    }
    double tailSeconds() const override { return 0.2 + p (0) * 2.0; }
    void process (juce::AudioBuffer<float>& b, double sr) override
    {
        ensureStereo (b);
        juce::AudioBuffer<float> dry (b);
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
        runFilter (Biquad::make (Biquad::lp, 1500 + p (1) * 14000, 0.7, 0, sr), ir);
        ir.applyGain (1.0f / juce::jmax (1.0f, std::sqrt ((float) len) * 0.05f));
        convolve (b, ir);
        mixDryWet (b, dry, p (2));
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
    }
    void process (juce::AudioBuffer<float>& b, double) override
    {
        ensureStereo (b);
        const float g = dbToGain (p (0)), width = mode == 1 ? 0.0f : p (1), pan = p (2);
        const float lg = g * std::sqrt (juce::jlimit (0.0f, 1.0f, (1 - pan) * 0.5f)) * 1.4142f;
        const float rg = g * std::sqrt (juce::jlimit (0.0f, 1.0f, (1 + pan) * 0.5f)) * 1.4142f;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float l = b.getSample (0, i), r = b.getSample (1, i);
            const float m = (l + r) * 0.5f, s = (l - r) * 0.5f * width;
            b.setSample (0, i, (m + s) * lg);
            b.setSample (1, i, (m - s) * rg);
        }
    }
};
}

void crossoverFilter (juce::AudioBuffer<float>& b, bool high, double hz, double sr) { lrFilter (b, high, hz, sr, false); }
void crossoverAllpass (juce::AudioBuffer<float>& b, double hz, double sr) { lrAllpass (b, hz, sr, false); }

// ---- Params -------------------------------------------------------------------------------------------------------
float Param::normalised() const
{
    if (logScale && min > 0) return (float) (std::log (value / min) / std::log (max / min));
    return (value - min) / (max - min);
}
void Param::setNormalised (float n)
{
    n = juce::jlimit (0.0f, 1.0f, n);
    value = (logScale && min > 0) ? min * std::pow (max / min, n) : min + n * (max - min);
}
juce::String Param::text() const
{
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
        case Unit::plain:   return std::abs (value) < 0.02f ? "C" : (value < 0 ? "L" : "R") + juce::String (juce::roundToInt (std::abs (value) * 100));
    }
    return juce::String (value);
}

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
    return t;
}
void Effect::fromTree (const juce::ValueTree& t)
{
    on = t.getProperty ("on", true);
    mode = juce::jlimit (0, juce::jmax (0, modes.size() - 1), (int) t.getProperty ("mode", 0));
    for (size_t i = 0; i < params.size(); ++i)
    {
        const auto key = "p" + juce::String ((int) i);
        if (t.hasProperty (key)) params[i].value = juce::jlimit (params[i].min, params[i].max, (float) t.getProperty (key));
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
void Chain::process (juce::AudioBuffer<float>& buf, double sr) const
{
    for (const auto& e : effects)
    {
        if (! e->on) continue;
        const double tail = e->tailSeconds();
        if (tail > 0.0)
        {
            const int extra = (int) (tail * sr);
            const int newLen = juce::jmin (buf.getNumSamples() + extra, (int) (8.0 * sr));
            if (newLen > buf.getNumSamples()) buf.setSize (buf.getNumChannels(), newLen, true, true, false);
        }
        e->process (buf, sr);
    }
}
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
    return juce::jmin (4.0, t);
}
void SplitterEffect::process (juce::AudioBuffer<float>& buf, double sr)
{
    const bool steep = mode == 1;
    const float f1 = crossover (0), f2 = juce::jmax (crossover (0) * 1.2f, crossover (1));
    std::array<juce::AudioBuffer<float>, 3> parts;
    if (three)
    {
        parts[0] = buf; lrFilter (parts[0], false, f1, sr, steep); lrAllpass (parts[0], f2, sr, steep);
        parts[1] = buf; lrFilter (parts[1], true, f1, sr, steep);  lrFilter (parts[1], false, f2, sr, steep);
        parts[2] = buf; lrFilter (parts[2], true, f1, sr, steep);  lrFilter (parts[2], true, f2, sr, steep);
    }
    else
    {
        parts[0] = buf; lrFilter (parts[0], false, f1, sr, steep);
        parts[1] = buf; lrFilter (parts[1], true, f1, sr, steep);
    }
    bool anySolo = false;
    for (int b = 0; b < numBands(); ++b) anySolo = anySolo || solo[(size_t) b];
    int longest = buf.getNumSamples();
    for (int b = 0; b < numBands(); ++b)
    {
        bandChains[(size_t) b].process (parts[(size_t) b], sr);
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
        { "Distortion", "crunch and grit" }, { "Saturation", "warm, thicker tone" }, { "Waveshaper", "bends the wave" },
        { "Clipper", "louder, cuts the peaks" }, { "EQ", "shape lows, mids, highs" }, { "Filter", "darken or thin it out" },
        { "Compressor", "evens out, more punch" }, { "Multiband", "squash each band" }, { "Hyper / Dimension", "wider, more layered" },
        { "Chorus", "thick, slightly detuned" }, { "Flanger", "jet-like sweep" }, { "Phaser", "swirly, moving tone" },
        { "Bode", "metallic frequency shift" }, { "Delay", "echoes" }, { "Reverb", "space and tail" },
        { "Convolve", "real rooms, textures" }, { "Utility", "gain, width, pan, mono" } };
    return list;
}
std::unique_ptr<Effect> createEffect (const juce::String& type)
{
    if (type == "Splitter L/H") return std::make_unique<SplitterEffect> (false);
    if (type == "Splitter L/M/H") return std::make_unique<SplitterEffect> (true);
    if (type == "Distortion") return std::make_unique<Distortion>();
    if (type == "Saturation") return std::make_unique<Saturation>();
    if (type == "Waveshaper") return std::make_unique<Waveshaper>();
    if (type == "Clipper") return std::make_unique<Clipper>();
    if (type == "EQ") return std::make_unique<EqEffect>();
    if (type == "Filter") return std::make_unique<Filter>();
    if (type == "Compressor") return std::make_unique<Compressor>();
    if (type == "Multiband") return std::make_unique<Multiband>();
    if (type == "Hyper / Dimension") return std::make_unique<Hyper>();
    if (type == "Chorus") return std::make_unique<Chorus>();
    if (type == "Flanger") return std::make_unique<Flanger>();
    if (type == "Phaser") return std::make_unique<Phaser>();
    if (type == "Bode") return std::make_unique<Bode>();
    if (type == "Delay") return std::make_unique<Delay>();
    if (type == "Reverb") return std::make_unique<Reverb>();
    if (type == "Convolve") return std::make_unique<Convolve>();
    if (type == "Utility") return std::make_unique<Utility>();
    return nullptr;
}
}
