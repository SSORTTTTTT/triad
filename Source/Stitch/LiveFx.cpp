// Sound Stitch's Effects.cpp is compiled here (and nowhere else in Triad), so the live forms below use its very curves,
// filters and knobs. Do not add Effects.cpp to a target that has this file.
#include "Effects.cpp"
#include "LiveFx.h"

namespace triad::live
{
void Effect::addKnob (Knob k) { target.push_back (k.def); now.push_back (k.def); list.push_back (std::move (k)); }
void Effect::startKnobs (double sr) { rate = sr; now = target; }
bool Effect::glide (int samples)
{
    // Most of the way in 15 ms; the last bit in one go, so a knob at rest is exactly where it was set.
    const float share = 1.0f - std::exp (-(float) samples / (float) (0.005 * rate));
    bool moving = false;
    for (size_t i = 0; i < now.size(); ++i)
    {
        const float d = target[i] - now[i];
        if (d == 0.0f) continue;
        moving = true;
        now[i] = std::abs (d) < (list[i].max - list[i].min) * 1.0e-5f ? target[i] : now[i] + d * share;
    }
    return moving;
}
namespace
{
using ss::Biquad;
void coefficients (Biquad& to, const Biquad& from) { to.b0 = from.b0; to.b1 = from.b1; to.b2 = from.b2; to.a1 = from.a1; to.a2 = from.a2; }

class FromStitch : public Effect   // knobs, ranges and types as Sound Stitch has them
{
protected:
    explicit FromStitch (const char* type)
    {
        const auto e = ss::createEffect (type);
        for (const auto& p : e->params) addKnob ({ p.name, p.min, p.max, p.def });
        modeNames = e->modes;
    }
};

// ---- Filter: the four plain ones so far (the other types keep their memory in ways that need their own live form) ------
class Filter final : public FromStitch
{
public:
    Filter() : FromStitch ("Filter") { while (modeNames.size() > 4) modeNames.remove (modeNames.size() - 1); }
    void prepare (double sr) override { startKnobs (sr); a.reset(); b.reset(); set(); }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples(), chans = juce::jmin (2, buf.getNumChannels());
        for (int at = 0; at < n; at += hop)
        {
            const int m = juce::jmin (hop, n - at);
            if (glide (m) || mode != set_) set();
            const float drive = now[ss::FilterEffect::drive], k = 1.0f + drive * 6.0f, wet = now[ss::FilterEffect::wet];
            const float in = drive > 0.01f ? k : 0.0f, norm = std::tanh (k);
            for (int ch = 0; ch < chans; ++ch)
            {
                auto* x = buf.getWritePointer (ch, at);
                for (int i = 0; i < m; ++i)
                {
                    float y = in > 0.0f ? std::tanh (x[i] * in) / norm : x[i];
                    y = a.run (y, ch);
                    if (mode < 2) y = b.run (y, ch);
                    x[i] += (y - x[i]) * wet;
                }
            }
        }
    }
private:
    void set()
    {
        const Biquad::Kind kinds[] { Biquad::lp, Biquad::hp, Biquad::bp, Biquad::notch };
        const float res = now[ss::FilterEffect::res];
        if (mode != set_) { b.reset(); set_ = mode; }
        coefficients (a, Biquad::make (kinds[mode], now[ss::FilterEffect::cutoff], 0.6 + res * res * 14.0, 0, rate));
        coefficients (b, Biquad::make (kinds[mode], now[ss::FilterEffect::cutoff], 0.6, 0, rate));
    }
    Biquad a, b;
    int set_ = -1;
};

// ---- Distortion: all 16 shapes, at four times the rate as Sound Stitch does ------------------------------------------------
class Distortion final : public FromStitch
{
public:
    Distortion() : FromStitch ("Distortion"), over (2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true) {}
    int latency() const override { return late; }
    void prepare (double sr) override
    {
        startKnobs (sr);
        over.initProcessing ((size_t) hop); over.reset();
        late = juce::roundToInt (over.getLatencyInSamples());
        dry.setSize (2, late + hop); dry.clear();
        work.setSize (2, hop); work.clear();
        tone.reset(); dc.reset();
        coefficients (dc, Biquad::make (Biquad::hp, 12.0, 0.6, 0, sr));
        loudIn = loudOut = 0.0; held[0] = held[1] = 0.0f; next = 0.0;
        forget = std::exp (-1.0 / (0.3 * sr));
    }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        if (buf.getNumChannels() < 2) return;
        for (int at = 0; at < n; at += hop)
        {
            const int m = juce::jmin (hop, n - at);
            glide (m);
            for (int ch = 0; ch < 2; ++ch) { dry.copyFrom (ch, late, buf, ch, at, m); work.copyFrom (ch, 0, buf, ch, at, m); }
            if (mode == ss::drive::downsample)
            {
                const double each = (1.0 + 96.0 * now[0] * now[0]) * rate / 48000.0;
                for (int i = 0; i < m; ++i)
                {
                    if (next <= 0.0) { held[0] = work.getSample (0, i); held[1] = work.getSample (1, i); next += each; }
                    next -= 1.0;
                    work.setSample (0, i, held[0]); work.setSample (1, i, held[1]);
                }
            }
            juce::dsp::AudioBlock<float> part (work.getArrayOfWritePointers(), 2, (size_t) m);
            auto up = over.processSamplesUp (part);
            if (mode != ss::drive::downsample)
            {
                const ss::drive::Shaper f (mode, now[0], juce::roundToInt (now[3]));
                for (size_t ch = 0; ch < 2; ++ch) { auto* d = up.getChannelPointer (ch); for (size_t i = 0; i < up.getNumSamples(); ++i) d[i] = f (d[i]); }
            }
            over.processSamplesDown (part);
            // As loud as it came in. Sound Stitch measures the whole sound; live, the last third of a second or so.
            const float share = mode == ss::drive::downsample ? 1.0f : 0.85f, wet = now[2];
            const bool toned = now[1] < 17500.0f;
            if (toned) coefficients (tone, Biquad::make (Biquad::lp, now[1], 0.707, 0, rate)); else tone.reset();
            for (int i = 0; i < m; ++i)
            {
                float y[2], x[2];
                for (int ch = 0; ch < 2; ++ch) { x[ch] = dry.getSample (ch, i); y[ch] = work.getSample (ch, i); if (mode == ss::drive::sineShaper) y[ch] = dc.run (y[ch], ch); }
                loudIn = loudIn * forget + x[0] * x[0] + x[1] * x[1];
                loudOut = loudOut * forget + y[0] * y[0] + y[1] * y[1];
                const float match = loudOut > 1.0e-9 && loudIn > 1.0e-9 ? juce::jmin (16.0f, (float) std::sqrt (loudIn / loudOut)) : 1.0f;
                const float gain = 1.0f + (match - 1.0f) * share;
                for (int ch = 0; ch < 2; ++ch)
                {
                    float v = x[ch] + (y[ch] * gain - x[ch]) * wet;
                    if (toned) v = tone.run (v, ch);
                    buf.setSample (ch, at + i, v);
                }
            }
            for (int ch = 0; ch < 2; ++ch) { auto* d = dry.getWritePointer (ch); std::memmove (d, d + m, (size_t) late * sizeof (float)); }
        }
    }
private:
    juce::dsp::Oversampling<float> over;
    juce::AudioBuffer<float> dry, work;
    Biquad tone, dc;
    int late = 0;
    double loudIn = 0, loudOut = 0, forget = 0, next = 0;
    float held[2] {};
};

// ---- EQ: eight bands. Its knobs: FREQ, GAIN and Q of each; which are on and what they are is set, not moved ------------------
class Eq final : public Effect
{
public:
    Eq()
    {
        modeNames = settings.modes;
        for (int i = 0; i < 8; ++i)
        {
            const auto& b = settings.bands[(size_t) i]; const auto n = juce::String (i + 1);
            addKnob ({ "FREQ " + n, 20.0f, 20000.0f, b.freq }); addKnob ({ "GAIN " + n, -24.0f, 24.0f, b.gain }); addKnob ({ "Q " + n, 0.1f, 18.0f, b.q });
        }
        for (auto& v : made) v.reserve (4);
    }
    void prepare (double sr) override { startKnobs (sr); for (auto& b : memory) for (auto& f : b) f.reset(); set(); }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        if (buf.getNumChannels() < 2) return;
        for (int at = 0; at < n; at += hop)
        {
            const int m = juce::jmin (hop, n - at);
            if (glide (m)) set();
            auto* l = buf.getWritePointer (0, at); auto* r = buf.getWritePointer (1, at);
            for (int i = 0; i < m; ++i)
            {
                float a = l[i], b = r[i];
                if (mode != 0) { const float mid = (a + b) * 0.5f, side = (a - b) * 0.5f; a = mode == 1 ? mid : side; b = mode == 1 ? side : mid; }
                for (size_t band = 0; band < 8; ++band)
                    for (size_t k = 0; k < made[band].size(); ++k) { a = memory[band][k].run (a, 0); if (mode == 0) b = memory[band][k].run (b, 1); }
                if (mode != 0) { const float mid = mode == 1 ? a : b, side = mode == 1 ? b : a; a = mid + side; b = mid - side; }
                l[i] = a; r[i] = b;
            }
        }
    }
    ss::EqEffect settings;
private:
    void set()
    {
        for (size_t i = 0; i < 8; ++i)
        {
            auto& b = settings.bands[i]; b.freq = now[i * 3]; b.gain = now[i * 3 + 1]; b.q = now[i * 3 + 2];
            made[i].clear();
            if (b.on) ss::eqBandFilters (b, rate, made[i]);
            for (size_t k = 0; k < made[i].size(); ++k) coefficients (memory[i][k], made[i][k]);
        }
    }
    std::array<std::vector<Biquad>, 8> made;
    std::array<std::array<Biquad, 2>, 8> memory;
};

// ---- Delay: Stereo and Ping-pong. TIME moved while it plays glides, as a tape's would --------------------------------------
class Delay final : public FromStitch
{
public:
    Delay() : FromStitch ("Delay") {}
    void prepare (double sr) override { startKnobs (sr); size = (int) (sr * 1.1) + 8; line.setSize (2, size); line.clear(); w = 0; time = wanted(); }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        if (buf.getNumChannels() < 2) return;
        for (int at = 0; at < n; at += hop)
        {
            const int m = juce::jmin (hop, n - at);
            glide (m);
            const double to = wanted(), step = (to - time) / m;
            for (int i = 0; i < m; ++i)
            {
                const double t = i == m - 1 ? to : time + step * (i + 1);
                const int whole = (int) t; const float part = (float) (t - whole);
                float x[2] { buf.getSample (0, at + i), buf.getSample (1, at + i) }, wet[2];
                for (int ch = 0; ch < 2; ++ch)
                {
                    const float a = line.getSample (ch, (w - whole + size) % size);
                    wet[ch] = part > 0.0f ? a + (line.getSample (ch, (w - whole - 1 + size) % size) - a) * part : a;
                }
                for (int ch = 0; ch < 2; ++ch)
                {
                    line.setSample (ch, w, x[ch] * (mode == 1 && ch == 1 ? 0.0f : 1.0f) + wet[mode == 1 ? 1 - ch : ch] * now[1]);
                    buf.setSample (ch, at + i, x[ch] + wet[ch] * now[2]);
                }
                w = (w + 1) % size;
            }
            time = to;
        }
    }
private:
    double wanted() const { const double t = juce::jmax (1.0, now[0] * 0.001 * rate); return now[0] == target[0] ? std::floor (t) : t; }
    juce::AudioBuffer<float> line;
    int size = 0, w = 0;
    double time = 1.0;
};
}
juce::StringArray names() { return { "Filter", "Distortion", "EQ", "Delay" }; }
std::unique_ptr<Effect> create (const juce::String& n)
{
    if (n == "Filter") return std::make_unique<Filter>();
    if (n == "Distortion") return std::make_unique<Distortion>();
    if (n == "EQ") return std::make_unique<Eq>();
    if (n == "Delay") return std::make_unique<Delay>();
    return {};
}
}
