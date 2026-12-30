#include <deque>
// Sound Stitch's Effects.cpp is compiled here (and nowhere else in Triad), so the live forms below use its very curves,
// filters and knobs. Do not add Effects.cpp to a target that has this file.
#include "Effects.cpp"
#include "LiveFx.h"
#include "LiveParts.h"
#include "MultiEffect.h"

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

// ---- Filter: the four it has always had here, all the others in LiveFilter.cpp ------------------------------------------
class Filter final : public FromStitch
{
public:
    Filter() : FromStitch ("Filter") {}
    void prepare (double sr) override { startKnobs (sr); a.reset(); b.reset(); bank.prepare (sr); for (auto& w : wetSide) w.assign ((size_t) hop, 0.0f); set_ = -1; set (1); }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples(), chans = juce::jmin (2, buf.getNumChannels());
        for (int at = 0; at < n; at += hop)
        {
            const int m = juce::jmin (hop, n - at);
            if (glide (m) || mode != set_) set (m);
            if (mode > 3)
            {
                if (chans < 2) return;
                float* x[] { buf.getWritePointer (0, at), buf.getWritePointer (1, at) }; const float wet = now[ss::FilterEffect::wet];
                for (size_t ch = 0; ch < 2; ++ch) std::copy (x[ch], x[ch] + m, wetSide[ch].begin());
                bank.process (wetSide[0].data(), wetSide[1].data(), m);
                for (size_t ch = 0; ch < 2; ++ch) for (int i = 0; i < m; ++i) { const float y = wetSide[ch][(size_t) i]; x[ch][i] = wet >= 0.999f ? y : x[ch][i] + (y - x[ch][i]) * wet; }
                continue;
            }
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
    void set (int samples)
    {
        using F = ss::FilterEffect;
        if (mode > 3) { bank.set (mode, now[F::cutoff], now[F::res], now[F::drive], now[F::shape], samples); set_ = mode; return; }
        const Biquad::Kind kinds[] { Biquad::lp, Biquad::hp, Biquad::bp, Biquad::notch };
        const float res = now[ss::FilterEffect::res];
        if (mode != set_) { b.reset(); if (set_ > 3) a.reset(); set_ = mode; }
        coefficients (a, Biquad::make (kinds[mode], now[ss::FilterEffect::cutoff], 0.6 + res * res * 14.0, 0, rate));
        coefficients (b, Biquad::make (kinds[mode], now[ss::FilterEffect::cutoff], 0.6, 0, rate));
    }
    Biquad a, b;
    int set_ = -1;
    FilterBank bank;
    std::vector<float> wetSide[2];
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
        for (int i = 0; i < 8; ++i) options[(size_t) i] = (settings.bands[(size_t) i].on ? 1 : 0) + 2 * settings.bands[(size_t) i].type;
    }
    void setOption (int band, int v) override { if (band >= 0 && band < 8 && options[(size_t) band].exchange (v) != v) changed = true; }
    void prepare (double sr) override { startKnobs (sr); for (auto& b : memory) for (auto& f : b) f.reset(); set(); }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        if (buf.getNumChannels() < 2) return;
        for (int at = 0; at < n; at += hop)
        {
            const int m = juce::jmin (hop, n - at);
            if (glide (m) | changed.exchange (false)) set();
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
            auto& b = settings.bands[i]; const int o = options[i];
            if ((o & 1) != (b.on ? 1 : 0) || o / 2 != b.type) { for (auto& f : memory[i]) f.reset(); b.on = (o & 1) != 0; b.type = juce::jlimit (0, (int) ss::EqBand::numTypes - 1, o / 2); }
            b.freq = now[i * 3]; b.gain = now[i * 3 + 1]; b.q = now[i * 3 + 2];
            made[i].clear();
            if (b.on) ss::eqBandFilters (b, rate, made[i]);
            for (size_t k = 0; k < made[i].size(); ++k) coefficients (memory[i][k], made[i][k]);
        }
    }
    std::array<std::vector<Biquad>, 8> made;
    std::array<std::array<Biquad, 2>, 8> memory;
    std::array<std::atomic<int>, 8> options {};
    std::atomic<bool> changed { false };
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
// As loud as it came in, followed over the last third of a second or so (Sound Stitch measures the whole sound).
struct Level
{
    double in = 0, out = 0, forget = 0;
    void prepare (double sr) { in = out = 0; forget = std::exp (-1.0 / (0.3 * sr)); }
    float next (float x0, float x1, float y0, float y1, float share)
    {
        in = in * forget + x0 * x0 + x1 * x1; out = out * forget + y0 * y0 + y1 * y1;
        const float match = in > 1.0e-9 && out > 1.0e-9 ? juce::jmin (16.0f, (float) std::sqrt (in / out)) : 1.0f;
        return 1.0f + (match - 1.0f) * share;
    }
};
// The simple ones: set() when a knob has moved, then tick() for each sample.
class PerSample : public FromStitch
{
public:
    void prepare (double sr) override { startKnobs (sr); clear(); set(); was = mode; }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        if (buf.getNumChannels() < 2) return;
        for (int at = 0; at < n; at += hop)
        {
            const int m = juce::jmin (hop, n - at);
            if (glide (m) || mode != was) { set(); was = mode; }
            auto* l = buf.getWritePointer (0, at); auto* r = buf.getWritePointer (1, at);
            for (int i = 0; i < m; ++i) { const float x[2] { l[i], r[i] }; float y[2]; tick (x, y); l[i] = y[0]; r[i] = y[1]; }
        }
    }
protected:
    using FromStitch::FromStitch;
    virtual void clear() {}
    virtual void set() = 0;
    virtual void tick (const float* x, float* y) = 0;
    static float blend (float dry, float wet, float mix) { return mix >= 0.999f ? wet : dry + (wet - dry) * mix; }
private:
    int was = -1;
};
class Clipper final : public PerSample
{
public:
    Clipper() : PerSample ("Clipper") {}
private:
    void set() override { ceil = ss::dbToGain (now[0]); knee = juce::jmax (0.001f, now[1]); gain = ss::dbToGain (now[2]); start = 1.0f - knee; norm = std::tanh (1.0f + knee); }
    void tick (const float* in, float* out) override
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            const float x = in[ch] * gain / ceil, ax = std::abs (x); float y;
            if (mode == 1) y = x;
            else if (mode == 2) y = std::tanh (x * (1.0f + knee)) / norm * (x > 0 ? 1.0f : 0.97f);
            else { y = ax <= start ? ax : start + (1.0f - start) * std::tanh ((ax - start) / juce::jmax (0.001f, 1.0f - start)); y = juce::jmin (y, 1.0f) * (x < 0 ? -1.0f : 1.0f); }
            out[ch] = juce::jlimit (-1.0f, 1.0f, y) * ceil;
        }
    }
    float ceil = 1, knee = 0, gain = 1, start = 1, norm = 1;
};
class Waveshaper final : public PerSample
{
public:
    Waveshaper() : PerSample ("Waveshaper") { mode = ss::WaveshaperEffect::drawn; }
    void setTree (const juce::ValueTree& t) override
    {
        ss::WaveshaperEffect n; n.fromTree (t);
        { const juce::SpinLock::ScopedLockType hold (lock); std::swap (curve.nodes, n.nodes); std::swap (curve.from, n.from); std::swap (curve.curve, n.curve); }   // (held for a moment only; what was there is freed here)
    }
    void process (juce::AudioBuffer<float>& b) override { const juce::SpinLock::ScopedLockType hold (lock); PerSample::process (b); }
private:
    void clear() override { level.prepare (rate); }
    void set() override { curve.mode = mode; curve.params[0].value = now[0]; push = (now[1] - 0.5f) * 1.2f * 0.3f; }
    void tick (const float* x, float* y) override
    {
        const float a = curve.transfer (x[0] + push), b = curve.transfer (x[1] + push), g = level.next (x[0], x[1], a, b, 0.8f);
        y[0] = blend (x[0], a * g, now[2]); y[1] = blend (x[1], b * g, now[2]);
    }
    ss::WaveshaperEffect curve; Level level; float push = 0; juce::SpinLock lock;
};
class Compressor final : public PerSample
{
public:
    Compressor() : PerSample ("Compressor") {}
private:
    void clear() override { env = 0; }
    void set() override
    {
        const double atk[] { 2.0, 12.0, 25.0 }, rel[] { 80.0, 120.0, 300.0 };
        const int way = juce::jlimit (0, 2, mode); a = std::exp (-1.0 / (atk[way] * 0.001 * rate)); r = std::exp (-1.0 / (rel[way] * 0.001 * rate)); makeup = ss::dbToGain (now[2]);
    }
    void tick (const float* x, float* y) override
    {
        const float peak = juce::jmax (std::abs (x[0]), std::abs (x[1]));
        env = peak > env ? a * env + (1 - a) * peak : r * env + (1 - r) * peak;
        const float over = juce::Decibels::gainToDecibels ((float) env, -120.0f) - now[0], g = ss::dbToGain (-(over > 0 ? over - over / now[1] : 0.0f)) * makeup;
        y[0] = x[0] * g; y[1] = x[1] * g;
    }
    double env = 0, a = 0, r = 0; float makeup = 1;
};
// The Multiband (0.28.0): Sound Stitch's split at 120 Hz and 2.5 kHz (lrFilter, lrAllpass), and in each lane what MultiLanes.h says.
class Multiband final : public Effect
{
public:
    using M = LaneMultiband;
    Multiband() { const M e; for (const auto& p : e.params) addKnob ({ p.name, p.min, p.max, p.def }); modeNames = e.modes; }
    void prepare (double sr) override
    {
        startKnobs (sr); const auto put = [sr] (Biquad (&f)[2], bool high, double hz) { f[0] = f[1] = Biquad::make (high ? Biquad::hp : Biquad::lp, hz, 0.70710678, 0, sr); };
        put (lowUnder, false, 120); put (flatLow, false, 2500); put (flatHigh, true, 2500); put (over, true, 120); put (midUnder, false, 2500); put (highOver, true, 2500);
        for (int k = 0; k < 3; ++k) { lanes[k].prepare (sr, k); most[k] = 0; } step = juce::jmax (1, juce::roundToInt (sr / 60.0)); left = step;
    }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples(); if (buf.getNumChannels() < 2) return; float* const w[] { buf.getWritePointer (0), buf.getWritePointer (1) };
        for (int at = 0; at < n; at += hop)
        {
            const int m = juce::jmin (hop, n - at); glide (m); const multilanes::Knobs k { now[M::depth], now[M::time], now[M::upward], now[M::downward] }; float gain[3];
            for (int b = 0; b < 3; ++b) { lanes[b].set (M::asMode (target[(size_t) (M::mode0 + b)]), k); gain[b] = now[(size_t) (M::gain0 + b)]; } const float in = ss::dbToGain (now[M::in]), out = ss::dbToGain (now[M::out]);
            for (int i = at; i < at + m; ++i)
            {
                float x[3][2]; for (int ch = 0; ch < 2; ++ch)
                {
                    const float v = w[ch][i] * in, low = through (lowUnder, v, ch), rest = through (over, v, ch); x[2][ch] = through (flatLow, low, ch) + through (flatHigh, low, ch); x[1][ch] = through (midUnder, rest, ch); x[0][ch] = through (highOver, rest, ch);
                }
                float y[2] { 0, 0 }; for (int b = 0; b < 3; ++b)
                {
                    const float loud = juce::jmax (std::abs (x[b][0]), std::abs (x[b][1])); most[b] = juce::jmax (most[b], loud); const float g = ss::dbToGain ((float) lanes[b].next (loud, now[(size_t) (M::hold0 + b)], now[(size_t) (M::lift0 + b)]) + gain[b]); y[0] += x[b][0] * g; y[1] += x[b][1] * g;
                }
                w[0][i] = y[0] * out; w[1][i] = y[1] * out;
                if (--left <= 0) { left = step; const auto c = written.load (std::memory_order_relaxed); for (int b = 0; b < 3; ++b) { ring[c % ringSize][b].store (most[b], std::memory_order_relaxed); most[b] = 0; } written.store (c + 1, std::memory_order_release); }
            }
        }
    }
    int laneLevels (float* to, int room) override
    {
        const auto end = written.load (std::memory_order_acquire); if (end - seen > (juce::uint32) juce::jmin (room, ringSize - 8)) seen = end - (juce::uint32) juce::jmin (room, ringSize - 8); int n = 0; for (; seen != end; ++seen, ++n) for (int b = 0; b < 3; ++b) *to++ = ring[seen % ringSize][b].load (std::memory_order_relaxed); return n;
    }
private:
    static float through (Biquad (&f)[2], float x, int ch) { return f[1].run (f[0].run (x, ch), ch); }   // (each keeps left and right)
    Biquad lowUnder[2], flatLow[2], flatHigh[2], over[2], midUnder[2], highOver[2]; multilanes::Lane lanes[3]; float most[3] {}; int step = 800, left = 800;
    static constexpr int ringSize = 64; std::atomic<float> ring[ringSize][3] {}; std::atomic<juce::uint32> written { 0 }; juce::uint32 seen = 0;   // (seen: the window's side)
};
// Chorus, Flanger, Hyper / Dimension: short delays that sway.
class Sway final : public PerSample
{
public:
    explicit Sway (const char* type) : PerSample (type), kind (type[0]) {}
    // Through-zero (0.27.0; Thomas: "I want the 0 through to be a real mode"): the copy sways as in Classic, and the sound itself waits
    // for as long as the middle of that sway, so twice in every turn the copy meets it and passes it. That wait is the latency.
    int latencyIn (int m) const override { return kind == 'F' && m == 1 ? wait : 0; }
private:
    void clear() override { wait = juce::roundToInt (rate * 0.0026); for (auto& l : plain) l.assign ((size_t) wait + 1, 0.0f); pw = 0; size = (int) (rate * 0.08) + 4; for (auto& l : line) l.assign ((size_t) size, 0.0f); w = 0; turn = 0; fb[0] = fb[1] = 0; fresh = true; }
    void set() override
    {
        if (kind == 'C')      { base = 7.0; toDepth = 1.0 + now[1] * 8.0; speed = now[0]; back = 0; voices = mode == 1 ? 3 : 2; apartBy = mode == 1 ? 1.6 : 0.8; }
        else if (kind == 'F') { base = 0.6; toDepth = 4.0; toWaits = mode == 1 ? 1.0f : 0.0f; speed = now[0]; back = (float) (now[1] * 0.9); voices = 1; apartBy = 0.5; }
        else                  { base = 4.0 + now[1] * 22.0; toDepth = 0.5 + now[0] * 3.0; speed = 0.9 + now[0] * 2.0; back = 0; voices = mode == 0 ? 5 : 3; apartBy = 2.1; }
        if (fresh) { atBase = base; depth = toDepth; waits = toWaits; fresh = false; }
    }
    void tick (const float* x, float* y) override
    {
        // (the length glides sample by sample: a step in it would tick)
        atBase = std::abs (base - atBase) < 1.0e-6 ? base : atBase + (base - atBase) * 0.004; depth = std::abs (toDepth - depth) < 1.0e-6 ? toDepth : depth + (toDepth - depth) * 0.004;
        if (waits != toWaits) waits = juce::jlimit (0.0f, 1.0f, waits + (toWaits > waits ? 0.002f : -0.002f));   // (another mode while it plays: across, not a tick)
        for (int ch = 0; ch < 2; ++ch)
        {
            line[ch][(size_t) w] = x[ch] + fb[ch] * back; float sum = 0; float own = x[ch];
            if (kind == 'F') { plain[ch][(size_t) pw] = x[ch]; const float late = plain[ch][(size_t) ((pw + 1) % (wait + 1))]; own = waits >= 1.0f ? late : own + (late - own) * waits; }
            for (int v = 0; v < voices; ++v)
            {
                const double late = (atBase + depth * 0.5 * (1.0 + std::sin (ss::twoPi * turn + v * ss::twoPi / voices + ch * apartBy)) + v * 1.3) * 0.001 * rate;
                sum += ss::readDelay (line[ch], w, juce::jlimit (1.0, (double) size - 2, late));
            }
            fb[ch] = sum / (float) voices; y[ch] = blend (own, fb[ch], now[2]);
        }
        w = (w + 1) % size; pw = (pw + 1) % (wait + 1); turn += speed / rate; turn -= std::floor (turn);
    }
    const char kind; std::vector<float> line[2], plain[2]; int size = 0, w = 0, voices = 1, wait = 0, pw = 0; bool fresh = true; float waits = 0, toWaits = 0;
    double turn = 0, base = 1, atBase = 1, toDepth = 1, depth = 1, speed = 1, apartBy = 0; float back = 0, fb[2] {};
};
#include "LiveSway.h"
class Phaser final : public PerSample
{
public:
    Phaser() : PerSample ("Phaser") {}
private:
    void clear() override { for (auto& a : x1) a.fill (0); for (auto& a : y1) a.fill (0); fb[0] = fb[1] = 0; turn = 0; }
    void set() override {}
    void tick (const float* x, float* y) override
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            const double f = juce::jmin (rate * 0.45, 200.0 * std::pow (15.0, 0.5 * (1 + std::sin (ss::twoPi * turn + ch * 0.9)))), t = std::tan (juce::MathConstants<double>::pi * f / rate), c = (t - 1) / (t + 1);
            double v = x[ch] + fb[ch] * now[1] * 0.85;
            for (size_t s = 0; s < (mode == 0 ? 4u : 8u); ++s) { const double o = c * v + x1[(size_t) ch][s] - c * y1[(size_t) ch][s]; x1[(size_t) ch][s] = v; y1[(size_t) ch][s] = o; v = o; }
            fb[ch] = v; y[ch] = blend (x[ch], (float) v, now[2]);
        }
        turn += now[0] / rate; turn -= std::floor (turn);
    }
    std::array<std::array<double, 8>, 2> x1 {}, y1 {}; double fb[2] {}, turn = 0;
};
class Utility final : public PerSample
{
public:
    Utility() : PerSample ("Utility") {}
private:
    void clear() override { for (auto* q : { &hp, &lp, &side[0], &side[1] }) q->reset(); }
    void set() override
    {
        high = now[4] > 20.1f; low = now[3] < 19900.0f; mono = now[5] > 20.1f;
        if (high) coefficients (hp, Biquad::make (Biquad::hp, now[4], 0.7071, 0, rate)); else hp.reset();
        if (low) coefficients (lp, Biquad::make (Biquad::lp, now[3], 0.7071, 0, rate)); else lp.reset();
        if (mono) { coefficients (side[0], Biquad::make (Biquad::hp, now[5], 0.5412, 0, rate)); coefficients (side[1], Biquad::make (Biquad::hp, now[5], 1.3066, 0, rate)); } else { side[0].reset(); side[1].reset(); }
        const float g = ss::dbToGain (now[0]), pan = now[2]; width = mode == 1 ? 0.0f : now[1];
        lg = g * std::sqrt (juce::jlimit (0.0f, 1.0f, (1 - pan) * 0.5f)) * 1.4142f; rg = g * std::sqrt (juce::jlimit (0.0f, 1.0f, (1 + pan) * 0.5f)) * 1.4142f;
    }
    void tick (const float* x, float* y) override
    {
        float v[2] { now[7] > 0.5f ? -x[0] : x[0], now[8] > 0.5f ? -x[1] : x[1] };
        for (int ch = 0; ch < 2; ++ch) { if (high) v[ch] = hp.run (v[ch], ch); if (low) v[ch] = lp.run (v[ch], ch); }
        const float m = (v[0] + v[1]) * 0.5f; float s = (v[0] - v[1]) * 0.5f * width;
        if (mono) s = side[1].run (side[0].run (s, 0), 0);
        y[0] = blend (x[0], (m + s) * lg, now[6]); y[1] = blend (x[1], (m - s) * rg, now[6]);
    }
    Biquad hp, lp, side[2]; bool high = false, low = false, mono = false; float width = 1, lg = 1, rg = 1;
};
// A plain delay that may change its length: it glides there.
struct Later
{
    std::vector<float> d; int size = 0, w = 0; double now = 0, to = 0;
    void make (int most) { size = most + 8; d.assign ((size_t) size, 0.0f); w = 0; }
    void start (double samples) { now = to = samples; }
    float run (float x, double glide = 0.0)   // glide: how much of the way in one sample (0: at once)
    {
        d[(size_t) w] = x;
        if (now != to) { now = glide <= 0.0 || std::abs (to - now) < 0.01 ? to : now + juce::jlimit (-0.5, 0.5, (to - now) * glide); }
        const int whole = (int) now; const float part = (float) (now - whole);
        const float a = d[(size_t) ((w - whole + size) % size)], b = part > 0.0f ? d[(size_t) ((w - whole - 1 + size) % size)] : a;
        w = (w + 1) % size;
        return a + (b - a) * part;
    }
};
// ---- Saturation: V13's Tape, Tube and Transformer, COLOR, WARMTH, FUZZ and STEREO --------------------------------------------
class Saturation final : public FromStitch
{
public:
    Saturation() : FromStitch ("Saturation"), over (2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true), overFuzz (2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true) {}
    int latency() const override { return late * 2; }
    void prepare (double sr) override
    {
        startKnobs (sr);
        for (auto* o : { &over, &overFuzz }) { o->initProcessing ((size_t) hop); o->reset(); }
        late = juce::roundToInt (over.getLatencyInSamples());
        for (auto* b : { &work, &fuzzed, &highs, &dry, &refs }) { b->setSize (2, hop); b->clear(); }
        for (int ch = 0; ch < 2; ++ch)
        {
            for (auto* l : { &dryLate[ch], &highLate[ch], &bodyLate[ch] }) { l->make (late * 2 + 4); }
            refLate[ch].make (late + 4); refLate[ch].start (late);
            dryLate[ch].start (late * 2); highLate[ch].start (late); bodyLate[ch].start (late);
            side[ch].make ((int) (0.016 * sr) + 4); side[ch].start (0);
            env[ch] = envFuzz[ch] = 0; core[ch] = back[ch] = 0;
        }
        for (auto* f : all()) f->reset();
        was = -1; pkIn = pkOut = 0; loud.prepare (sr); fade = 1; split = std::abs (target[5]) > 0.05f ? 1.0f : 0.0f;
    }
    void process (juce::AudioBuffer<float>& buf) override
    {
        using S = ss::Saturation; const int n = buf.getNumSamples();
        if (buf.getNumChannels() < 2) return;
        for (int at = 0; at < n; at += hop)
        {
            const int m = juce::jmin (hop, n - at);
            if (mode != was) { if (was >= 0) { for (int ch = 0; ch < 2; ++ch) env[ch] = core[ch] = back[ch] = 0; fade = 0; } was = mode; }
            glide (m); set();
            const float d = now[S::driveKnob], fuzz = now[S::fuzz], wet = now[S::mixKnob];
            for (int ch = 0; ch < 2; ++ch)
            {
                auto* w = work.getWritePointer (ch); const auto* x = buf.getReadPointer (ch, at); auto* h = highs.getWritePointer (ch);
                for (int i = 0; i < m; ++i)
                {
                    dry.setSample (ch, i, dryLate[ch].run (x[i])); refs.setSample (ch, i, refLate[ch].run (x[i]));
                    float v = warmLow.run (colorHigh.run (colorLow.run (x[i], ch), ch), ch);
                    if (mode == 0) v = tapeUp.run (v, ch);
                    if (mode == 2) { const float low = ironLow.run (v, ch); h[i] = highLate[ch].run (v - low); core[ch] += (low - core[ch]) * (1.0f - iron); v = core[ch]; }
                    w[i] = v;
                }
            }
            bend (m, d);
            const float g1 = ss::dbToGain (1.0f + 20.0f * d) * 1.5f;
            for (int i = 0; i < m; ++i)
            {
                float y[2]; const float ref[2] { refs.getSample (0, i), refs.getSample (1, i) };
                for (int ch = 0; ch < 2; ++ch)
                {
                    float v = work.getSample (ch, i);
                    if (mode == 0) v = tapeTop.run (tapeBump.run (tapeDown.run (v, ch), ch), ch);
                    else if (mode == 1) v = dc.run (v, ch);
                    else { v /= g1; const float r = (v - iron * back[ch]) / (1.0f - iron); back[ch] = v; v = dc.run (highs.getSample (ch, i) + r, ch); }
                    y[ch] = warmHigh.run (unHigh.run (unLow.run (v, ch), ch), ch);
                }
                // as loud as it came in (the last third of a second), and no spikier: what sticks out is rounded off
                const float g = loud.next (ref[0], ref[1], y[0], y[1], 0.9936f);
                pkIn = juce::jmax (std::abs (ref[0]), std::abs (ref[1]), pkIn * peakFall); pkOut = juce::jmax (std::abs (y[0] * g), std::abs (y[1] * g), pkOut * peakFall);
                const float top = 1.08f * pkIn, over_ = top > 1.0e-6f ? juce::jlimit (0.0f, 1.0f, (pkOut / top - 1.0f) * 12.0f) : 0.0f;
                for (int ch = 0; ch < 2; ++ch)
                {
                    float v = y[ch] * g;
                    if (over_ > 0.0f) if (const float a = std::abs (v), from = 0.6f * top, room = 0.4f * top; a > from) v += (std::copysign (from + room * std::tanh ((a - from) / room), v) - v) * over_;
                    work.setSample (ch, i, v);
                }
            }
            // FUZZ hears what came out so far; it is one more trip through the higher rate, so the rest waits for it
            for (int ch = 0; ch < 2; ++ch) fuzzed.copyFrom (ch, 0, work, ch, 0, m);
            if (fuzz > 0.004f || fuzzOn) makeFuzz (m);
            const float level = fuzz > 0.004f ? 1.9f * fuzz * fuzz + 0.5f * fuzz : 0.0f;
            fuzzOn = fuzz > 0.004f;
            for (int i = 0; i < m; ++i)
            {
                fade = juce::jmin (1.0f, fade + 0.002f);
                for (int ch = 0; ch < 2; ++ch)
                {
                    float v = bodyLate[ch].run (work.getSample (ch, i)); if (level > 0.0f) v += fuzzed.getSample (ch, i) * level;
                    const float x = dry.getSample (ch, i); v = x + (v - x) * wet * fade;
                    buf.setSample (ch, at + i, v);
                }
            }
            spread (buf, at, m);
        }
    }
private:
    std::array<Biquad*, 16> all() { return { &colorLow, &colorHigh, &warmLow, &unLow, &unHigh, &warmHigh, &tapeUp, &tapeDown, &tapeBump, &tapeTop, &dc, &ironLow, &fz1, &fz2, &fz3, &unused }; }
    void set()
    {
        using S = ss::Saturation; const double d = now[S::driveKnob], w = now[S::warmth], tilt = std::abs (now[S::color]) > 0.004f ? now[S::color] * 10.0 : 0.0; const bool warm = w > 0.01;
        auto put = [this] (Biquad& q, Biquad::Kind k, double f, double res, double db) { coefficients (q, Biquad::make (k, f, res, db, rate)); };
        put (colorLow, Biquad::lowShelf, 260, 0.6, -tilt * 0.6); put (colorHigh, Biquad::highShelf, 1500, 0.6, tilt); put (warmLow, Biquad::lowShelf, 180, 0.7, warm ? w * 4.0 : 0.0);
        put (unLow, Biquad::lowShelf, 260, 0.6, tilt * 0.42); put (unHigh, Biquad::highShelf, 1500, 0.6, -tilt * 0.7); put (warmHigh, Biquad::highShelf, 7000, 0.7, warm ? -w * 6.0 : 0.0);
        const double lift = 5.0 + 5.0 * d; put (tapeUp, Biquad::highShelf, 3200, 0.6, lift); put (tapeDown, Biquad::highShelf, 3200, 0.6, -lift); put (tapeBump, Biquad::peak, 75, 0.9, 1.0 + 1.4 * d); put (tapeTop, Biquad::lp, 19000 - 6500 * d, 0.6, 0);
        put (dc, Biquad::hp, 9.0, 0.6, 0); put (ironLow, Biquad::lp, 800, 0.5, 0); put (fz1, Biquad::hp, 1900, 0.7, 0); put (fz2, Biquad::hp, 1500, 0.6, 0); put (fz3, Biquad::lp, 13500, 0.7, 0);
        iron = (float) std::exp (-ss::twoPi * 38.0 / rate); peakFall = (float) std::exp (-1.0 / (3.0 * rate));
    }
    void bend (int m, float d)   // the bent part, at four times the rate
    {
        juce::dsp::AudioBlock<float> part (work.getArrayOfWritePointers(), 2, (size_t) m); auto up = over.processSamplesUp (part); const int n = (int) up.getNumSamples(); const float fast = (float) rate * 4;
        using ss::satur::round2; using ss::satur::round3;
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* x = up.getChannelPointer ((size_t) ch); float e = env[ch];
            if (mode == 0) { const float g = ss::dbToGain (1.0f + 25.0f * d), a1 = 1.0f - std::exp (-1.0f / (0.004f * fast)), a2 = 1.0f - std::exp (-1.0f / (0.090f * fast)); for (int i = 0; i < n; ++i) { const float v = x[i] * g, a = std::abs (v); e += (a - e) * (a > e ? a1 : a2); x[i] = round2 (v / (1.0f + 0.16f * e)); } }
            else if (mode == 1) { const float g = ss::dbToGain (0.5f + 25.0f * d), rest = 0.30f + 0.30f * d, follow = 1.0f - std::exp (-1.0f / (0.030f * fast)); for (int i = 0; i < n; ++i) { const float v = x[i] * g; e += (std::abs (v) - e) * follow; const float bias = rest + 0.22f * round2 (e), t0 = std::tanh (bias); x[i] = (std::tanh (v + bias) - t0) / (1.0f - t0 * t0) * (1.0f - 0.35f * bias); } }
            else { const auto iron_ = [] (float v) { return 0.80f * round3 (v) + 0.20f * v / (1.0f + 0.05f * std::abs (v)); }; const float g1 = ss::dbToGain (1.0f + 20.0f * d) * 1.5f, still = iron_ (0.06f); for (int i = 0; i < n; ++i) x[i] = iron_ (x[i] * g1 + 0.06f) - still; }
            env[ch] = e;
        }
        over.processSamplesDown (part);
    }
    void makeFuzz (int m)
    {
        juce::dsp::AudioBlock<float> part (fuzzed.getArrayOfWritePointers(), 2, (size_t) m); auto up = overFuzz.processSamplesUp (part); const int n = (int) up.getNumSamples(); const float fast = (float) rate * 4, a1 = 1.0f - std::exp (-1.0f / (0.0015f * fast)), a2 = 1.0f - std::exp (-1.0f / (0.035f * fast));
        using ss::satur::round3;
        for (int ch = 0; ch < 2; ++ch) { auto* x = up.getChannelPointer ((size_t) ch); float e = envFuzz[ch]; for (int i = 0; i < n; ++i) { const float a = std::abs (x[i]); e += (a - e) * (a > e ? a1 : a2); const float v = x[i] / (e + 1.0e-4f); x[i] = (round3 (v * 9.0f) + 0.45f * round3 ((v - 0.45f) * 14.0f)) * e; } envFuzz[ch] = e; }
        overFuzz.processSamplesDown (part);
        for (int ch = 0; ch < 2; ++ch) { auto* x = fuzzed.getWritePointer (ch); for (int i = 0; i < m; ++i) x[i] = fz3.run (fz2.run (fz1.run (x[i], ch), ch), ch); }
    }
    void spread (juce::AudioBuffer<float>& buf, int at, int m)
    {
        // STEREO: one side a little later. What is below 120 Hz stays in the middle (a 24 dB crossover; off, the sound isn't touched).
        const float ms = now[ss::Saturation::stereo]; const bool on = std::abs (ms) > 0.02f;
        side[0].to = ms < 0 ? -ms * 0.001 * rate : 0; side[1].to = ms > 0 ? ms * 0.001 * rate : 0;
        if (! on && split == 0.0f) { for (auto& s : side) s.start (0); for (auto& f : cross) f.reset(); return; }
        for (int k = 0; k < 4; ++k) coefficients (cross[(size_t) k], Biquad::make (k < 2 ? Biquad::lp : Biquad::hp, 120.0, 0.7071, 0, rate));
        for (int i = 0; i < m; ++i)
        {
            split = juce::jlimit (0.0f, 1.0f, split + (on ? 0.002f : -0.002f));
            for (int ch = 0; ch < 2; ++ch)
            {
                const float x = buf.getSample (ch, at + i), low = cross[1].run (cross[0].run (x, ch), ch), high = cross[3].run (cross[2].run (x, ch), ch);
                buf.setSample (ch, at + i, x + (low + side[ch].run (high, 0.002) - x) * split);
            }
        }
    }
    juce::dsp::Oversampling<float> over, overFuzz;
    juce::AudioBuffer<float> work, fuzzed, highs, dry, refs;
    Biquad colorLow, colorHigh, warmLow, unLow, unHigh, warmHigh, tapeUp, tapeDown, tapeBump, tapeTop, dc, ironLow, fz1, fz2, fz3, unused; std::array<Biquad, 4> cross;
    Later dryLate[2], highLate[2], bodyLate[2], side[2], refLate[2];
    float env[2] {}, envFuzz[2] {}, core[2] {}, back[2] {}, iron = 0, pkIn = 0, pkOut = 0, peakFall = 1, fade = 1, split = 0;
    int late = 0, was = -1; bool fuzzOn = false; Level loud;
};
// ---- Bode: delay, blur, shift, round and round. It reports the longest its BLUR ever looks ahead, so the timing never moves ----
class LiveBlur   // Sound Stitch's Blur with an amount and a drift that may move
{
public:
    void prepare (double sr, int ch) { rate = sr; channel = ch; for (auto& l : line) l.assign ((size_t) (0.0125 * sr) + 64, 0.0f); for (int i = 0; i < stages; ++i) { wow[i] = 0.27 + 0.13 * i; flutter[i] = 4.7 + 0.67 * i; turn[i] = 0.19 * i + 0.27 * ch; } n = 0; fresh = true; }
    static int longest (double sr) { return (int) std::lround (stages * minimum + 1.02 * 2.28 * 0.001 * sr) + 1; }
    void set (float amount, float drift)
    {
        static const double share[stages] { 0.0449, 0.0631, 0.0817, 0.1093, 0.1339, 0.1637, 0.1877, 0.2157 }, right[stages] { 1.031, 0.972, 1.043, 0.961, 1.027, 0.978, 1.018, 0.985 };
        const double b = juce::jlimit (0.0f, 1.0f, amount), centre = 29.4 * std::pow (b, 1.85) + 1.0 * juce::jmin (1.0, b * 4.0); double extra = 0;
        for (int i = 0; i < stages; ++i) { const double want = share[i] * centre * (channel == 0 ? 1.0 : right[i]) * 0.001 * rate; deep[i] = drift * (0.11 + 0.05 * i) * 0.001 * rate; len[i] = juce::jmax (want, minimum + deep[i] * 1.02); extra += len[i] - want; }
        ahead = (int) std::lround (extra); gain = (float) (b < 0.25 ? 0.79 * std::sqrt (b * 4.0) : b < 0.5 ? 0.79 - 0.11 * (b - 0.25) * 4.0 : b < 0.75 ? 0.68 - 0.09 * (b - 0.5) * 4.0 : 0.59 - 0.013 * (b - 0.75) * 4.0);
        if (fresh) { for (int i = 0; i < stages; ++i) now[i] = at (i, 0); fresh = false; }
    }
    int early() const { return ahead; }
    float tick (float x)
    {
        if (n % hop == 0) for (int i = 0; i < stages; ++i) { const double to = at (i, n + hop); slope[i] = juce::jlimit (-0.4, 0.4, (to - now[i]) / hop); }
        for (int i = 0; i < stages; ++i)
        {
            auto& l = line[i]; const int w = (int) (n % (juce::int64) l.size()); const float d = read (l, w, now[i]), v = x + gain * d;
            now[i] += slope[i]; l[(size_t) w] = v; x = d - gain * v;
        }
        ++n; return x;
    }
private:
    static constexpr int stages = 8, hop = 32, taps = 12, phases = 256; static constexpr double minimum = taps / 2 + 1;
    double rate = 48000, len[stages] {}, deep[stages] {}, wow[stages] {}, flutter[stages] {}, turn[stages] {}, now[stages] {}, slope[stages] {}; float gain = 0; int ahead = 0, channel = 0; bool fresh = true; juce::int64 n = 0; std::vector<float> line[stages];
    double at (int i, juce::int64 when) const { const double t = (double) when / rate; return juce::jmax (minimum, len[i] + deep[i] * (0.85 * std::sin (ss::twoPi * (wow[i] * t + turn[i])) + 0.15 * std::sin (ss::twoPi * (flutter[i] * t + turn[i] * 2.0)))); }
    static const std::vector<float>& table()
    {
        static const auto made = [] { std::vector<float> t ((size_t) ((phases + 1) * taps)); for (int p = 0; p <= phases; ++p) { double sum = 0; for (int k = 0; k < taps; ++k) { const double x = k - (taps / 2 - 1) - (double) p / phases, win = 0.5 + 0.5 * std::cos (juce::MathConstants<double>::pi * juce::jlimit (-1.0, 1.0, x / (taps / 2))), v = win * (std::abs (x) < 1.0e-9 ? 1.0 : std::sin (juce::MathConstants<double>::pi * x) / (juce::MathConstants<double>::pi * x)); t[(size_t) (p * taps + k)] = (float) v; sum += v; } for (int k = 0; k < taps; ++k) t[(size_t) (p * taps + k)] /= (float) sum; } return t; }();
        return made;
    }
    static float read (const std::vector<float>& l, int w, double delay)
    {
        const int size = (int) l.size(); const double place = (double) w - delay + size; const int i0 = (int) place; const float ph = (float) (place - i0) * phases; const int p = (int) ph; const float f = ph - (float) p; const float* c = table().data() + p * taps; float out = 0;
        int j = i0 - (taps / 2 - 1); while (j >= size) j -= size; while (j < 0) j += size;
        for (int k = 0; k < taps; ++k) { out += l[(size_t) j] * (c[k] + ((p < phases ? c[k + taps] : c[k]) - c[k]) * f); if (++j == size) j = 0; }
        return out;
    }
public:
    static void warm() { table(); }
};
class Bode final : public FromStitch
{
public:
    Bode() : FromStitch ("Bode") { LiveBlur::warm(); }
    int latency() const override { return most; }
    void prepare (double sr) override
    {
        startKnobs (sr); most = LiveBlur::longest (sr); blur = target[3];
        for (int ch = 0; ch < 2; ++ch)
        {
            first[ch].prepare (sr, ch); again[ch].prepare (sr, ch); quad[ch] = std::make_unique<ss::Quadrature>(); round[ch] = std::make_unique<ss::Quadrature>();
            dry[ch].make (most + 4); dry[ch].start (most); pre[ch].make ((int) (0.501 * sr) + 4); pad[ch].make (most + 4); loop[ch].make ((int) (0.501 * sr) + 4); angle[ch] = turn[ch] = last[ch] = 0; shifted[ch] = 0;
        }
        set (true);
    }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        if (buf.getNumChannels() < 2) return;
        for (int at = 0; at < n; at += hop)
        {
            const int m = juce::jmin (hop, n - at);
            glide (m); set (false);
            const float fb = now[5], wet = now[2];
            for (int ch = 0; ch < 2; ++ch)
            {
                auto* x = buf.getWritePointer (ch, at); const double step = ss::twoPi * shift[ch] / rate; const bool on = std::abs (shift[ch]) > 0.0005;
                for (int i = 0; i < m; ++i)
                {
                    float v = pad[ch].run (first[ch].tick (pre[ch].run (x[i], 0.002)), 0.01);
                    // the shift: a frequency shifter that works sample by sample (Sound Stitch does this pass over the whole sound at once)
                    shifted[ch] = juce::jlimit (0.0f, 1.0f, shifted[ch] + (on ? 0.002f : -0.002f));
                    const auto [re, im] = quad[ch]->tick (v);
                    if (shifted[ch] > 0.0f) v += ((float) (re * std::cos (angle[ch]) - im * std::sin (angle[ch])) - v) * shifted[ch];
                    angle[ch] += step; if (std::abs (angle[ch]) > ss::twoPi) angle[ch] -= std::copysign (ss::twoPi, angle[ch]);
                    // what is fed back goes round again: later, blurrier and shifted once more each time
                    const float in = again[ch].tick (loop[ch].run (last[ch], 0.002) * fb); float back = in;
                    const auto [r2, i2] = round[ch]->tick (in);
                    if (shifted[ch] > 0.0f) back += ((float) (r2 * std::cos (turn[ch]) - i2 * std::sin (turn[ch])) - in) * shifted[ch];
                    turn[ch] += step; if (std::abs (turn[ch]) > ss::twoPi) turn[ch] -= std::copysign (ss::twoPi, turn[ch]);
                    v += back; v = std::abs (v) < 1.5f ? v : std::copysign (1.5f + std::tanh (std::abs (v) - 1.5f), v); last[ch] = v;
                    const float d = dry[ch].run (x[i]); x[i] = wet >= 0.999f ? v : d + (v - d) * wet;
                }
            }
        }
    }
private:
    void set (bool start)
    {
        blur = start || std::abs (now[3] - blur) < 1.0e-4f ? now[3] : blur + (now[3] - blur) * 0.03f;
        const double spread = mode == 1 ? now[1] * 40.0 : now[1] * 8.0, delay = (int) (now[4] * 0.001 * rate);
        for (int ch = 0; ch < 2; ++ch)
        {
            shift[ch] = mode == 2 ? (ch == 0 ? -std::abs (now[0]) : std::abs (now[0])) - (ch == 0 ? spread : -spread) : now[0] + (ch == 0 ? -spread : spread);
            if (start) shifted[ch] = std::abs (shift[ch]) > 0.0005 ? 1.0f : 0.0f;
            first[ch].set (blur, now[6]); again[ch].set (blur, now[6]);
            pre[ch].to = delay; pad[ch].to = juce::jmax (0, most - first[ch].early()); loop[ch].to = juce::jmax (1, juce::jmax ((int) delay, (int) (0.004 * rate)) - again[ch].early()) - 1;
            if (start) { pre[ch].start (pre[ch].to); pad[ch].start (pad[ch].to); loop[ch].start (loop[ch].to); }
        }
    }
    LiveBlur first[2], again[2]; std::unique_ptr<ss::Quadrature> quad[2], round[2]; Later dry[2], pre[2], pad[2], loop[2];
    double angle[2] {}, turn[2] {}, shift[2] {}; float last[2] {}, shifted[2] {}, blur = 0; int most = 0;
};
// ---- Reverb -----------------------------------------------------------------------------------------------------------------
class Reverb final : public FromStitch
{
public:
    Reverb() : FromStitch ("Reverb") {}
    void prepare (double sr) override { startKnobs (sr); tank.prepare (sr, wanted()); was = mode; since = 0; fade = 1; for (auto& w : wet) w.assign ((size_t) hop, 0.0f); }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        if (buf.getNumChannels() < 2) return;
        for (int at = 0; at < n; at += hop)
        {
            const int m = juce::jmin (hop, n - at);
            moved = glide (m) || moved; since += m;
            if (mode != was || (moved && since >= 256)) { if (mode != was) fade = 0; tank.set (wanted()); was = mode; moved = false; since = 0; }
            auto* l = buf.getWritePointer (0, at); auto* r = buf.getWritePointer (1, at);
            tank.process (l, r, wet[0].data(), wet[1].data(), m);
            const float dry = ss::Reverb::dryGain (now[ss::Reverb::mixKnob]), w = ss::Reverb::wetGain (now[ss::Reverb::mixKnob]);
            for (int i = 0; i < m; ++i) { fade = juce::jmin (1.0f, fade + 0.0005f); l[i] = l[i] * dry + wet[0][(size_t) i] * w * fade; r[i] = r[i] * dry + wet[1][(size_t) i] * w * fade; }
        }
    }
private:
    VerbSettings wanted() const
    {
        using R = ss::Reverb; VerbSettings v; v.type = mode; v.size = now[R::size]; v.seconds = (float) R::secondsAt (now[R::decay]); v.preMs = now[R::pre]; v.diffusion = now[R::diffusion]; v.movement = now[R::movement];
        v.lowCut = now[R::lowCut] < 20.5f ? 5.0f : now[R::lowCut]; v.highCut = now[R::highCut]; v.feedback = now[R::feedback]; v.rate = now[R::rate]; v.freeze = mode != ss::verb::space && now[R::freeze] > 0.5f; return v;
    }
    VerbTank tank; std::vector<float> wet[2]; int was = -1, since = 0; bool moved = false; float fade = 1;
};
// ---- Convolve: the 64 spaces, or a file. Making a space takes up to a second or more: one worker makes them for every Convolve
// open, never the window's thread or the audio's, and keeps the last ones (a project opened again has them at once) -----------
struct Space { juce::AudioBuffer<float> ir; float level = 1; };
struct SpaceDesk   // what a Convolve and the worker share; it outlives the Convolve while a space for it is being made
{
    juce::CriticalSection lock; juce::ValueTree tree; std::vector<float> values; double sampleRate = 0; juce::String built; bool queued = false;   // guarded by lock
    juce::CriticalSection loading; juce::dsp::Convolution* conv = nullptr;   // guarded by loading; none: the Convolve is gone
    std::atomic<float> levelTo { 1.0f }; std::atomic<int> asked { 0 }, served { 0 };
};
class SpaceMaker
{
public:
    SpaceMaker() : pool (juce::ThreadPoolOptions{}.withThreadName ("Triad spaces").withNumberOfThreads (1).withDesiredThreadPriority (juce::Thread::Priority::normal)) {}
    ~SpaceMaker() { pool.removeAllJobs (true, -1); }
    void ask (std::shared_ptr<SpaceDesk> d)
    {
        { const juce::ScopedLock hold (d->lock); if (d->sampleRate <= 0) return; ++d->asked; if (d->queued) return; d->queued = true; }
        pool.addJob ([this, d] { work (*d); });
    }
private:
    using C = ss::ConvolveEffect;
    void work (SpaceDesk& d)
    {
        C e; double sr; juce::ValueTree tree; juce::String key;
        struct Served { SpaceDesk& d; int n = 0; ~Served() { d.served = n; } } served { d };   // however it ends
        {
            const juce::ScopedLock hold (d.lock); d.queued = false; served.n = d.asked; tree = d.tree; sr = d.sampleRate;
            if (tree.isValid()) e.fromTree (tree); if (d.values.size() == e.params.size()) for (size_t i = 0; i < e.params.size(); ++i) e.params[i].value = d.values[i];
            for (int i : { (int) C::size, (int) C::tone, (int) C::attack, (int) C::decay, (int) C::pre, (int) C::damp }) key << juce::String (e.p (i), 4) << " ";
            key << e.mode << "." << e.preset() << " " << (e.hasOwn() ? "o" + tree.getProperty ("ownId").toString() : juce::String()) << " " << juce::String (sr, 0);
            if (key == d.built) return;
        }
        { const juce::ScopedLock hold (d.loading); if (d.conv == nullptr) return; }
        const auto space = make (e, tree, key, sr);
        { const juce::ScopedLock hold (d.loading); if (d.conv == nullptr) return;
          auto copy = space->ir; d.levelTo = space->level; d.conv->loadImpulseResponse (std::move (copy), sr, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no); }
        const juce::ScopedLock hold (d.lock); d.built = key;
    }
    std::shared_ptr<const Space> make (const C& e, const juce::ValueTree& tree, const juce::String& key, double sr)
    {
        for (const auto& k : known) if (k.first == key) return k.second;
        // (as ConvolveEffect::response does it)
        const auto own = e.hasOwn() ? ss::unpacked (tree.getProperty ("own").toString(), (juce::int64) tree.getProperty ("ownId"), e.soundName(), e.ownPath()) : nullptr;
        const double secs = own ? own->audio.getNumSamples() / own->sampleRate : ss::impulse::list (e.mode)[(size_t) e.preset()].seconds;
        const double by = juce::jmax (0.25, juce::jmin (std::pow (2.0, (e.mode == ss::impulse::cabs && ! own ? 2.0 : 4.0) * (juce::roundToInt (e.p (C::size) * 200) / 200.0 - 0.5)), 12.0 / juce::jmax (0.01, secs)));
        const auto name = (own ? "o" + juce::String (own->id) : juce::String (e.mode) + "." + juce::String (e.preset())) + " " + juce::String (by, 4) + " " + juce::String (sr, 0);
        if (name != rawName) { if (own) { raw = ss::impulse::stretched (own->audio, by * sr / own->sampleRate); ss::impulse::trim (raw); ss::impulse::level (raw, sr); } else raw = ss::impulse::make (e.mode, e.preset(), by, sr); rawName = name; }
        auto made = std::make_shared<Space>(); auto& ir = made->ir; ir = raw;
        ss::impulse::Knobs k; k.tone = e.p (C::tone); k.attackMs = e.p (C::attack); k.decay = e.p (C::decay); k.preMs = e.p (C::pre); k.damp = e.p (C::damp); ss::impulse::form (ir, k, sr); ss::impulse::trim (ir);
        // as loud as what goes in, measured once for the space with a sound like music (Sound Stitch measures it with the sound itself)
        juce::AudioBuffer<float> in (2, (int) sr); { juce::Random r (4); float p = 0, q = 0; for (int i = 0; i < in.getNumSamples(); ++i) for (int ch = 0; ch < 2; ++ch) { const float white = r.nextFloat() * 2 - 1; float& z = ch ? q : p; z = 0.985f * z + 0.1f * white; in.setSample (ch, i, (z + 0.05f * white) * std::exp (-3.0f * (float) (i % (int) (sr / 4)) / (float) (sr / 4))); } }
        juce::AudioBuffer<float> out (in); ss::convolve (out, ir); const double a = ss::loudness (in, sr), b = ss::loudness (out, sr);
        made->level = a > 1.0e-9 && b > 1.0e-9 ? (float) juce::jlimit (0.2, 20.0, std::pow (a / b, 0.88)) : 1.0f;
        known.push_front ({ key, made }); if (known.size() > 12) known.pop_back();
        return made;
    }
    std::deque<std::pair<juce::String, std::shared_ptr<const Space>>> known; juce::AudioBuffer<float> raw; juce::String rawName;   // the worker's own
    juce::ThreadPool pool;   // last: it stops before what it uses goes
};
class Convolve final : public FromStitch
{
public:
    Convolve() : FromStitch ("Convolve"), conv (juce::dsp::Convolution::NonUniform { 256 }) { mode = ss::impulse::room; desk->conv = &conv; }
    ~Convolve() override { const juce::ScopedLock hold (desk->loading); desk->conv = nullptr; }
    void prepare (double sr) override
    {
        startKnobs (sr); wet.setSize (2, 512);
        { const juce::ScopedLock hold (desk->lock); desk->values = now; desk->sampleRate = sr; }
        { const juce::ScopedLock hold (desk->loading); conv.prepare ({ sr, 512, 2 }); conv.reset(); }   // (a space it has already is kept, at the new rate)
        ready = conv.getCurrentIRSize() > 1; level = ready ? desk->levelTo.load() : 0.0f; first = true;
        follow = 1; soft[0] = soft[1] = loudest[0] = loudest[1] = 0; for (auto& f : hear) { f.reset(); coefficients (f, Biquad::make (Biquad::hp, 90, 0.6, 0, sr)); }
        maker->ask (desk);
    }
    void setTree (const juce::ValueTree& t) override { { const juce::ScopedLock hold (desk->lock); desk->tree = t; } maker->ask (desk); }
    void service (const std::vector<float>& v) override { bool go = false; { const juce::ScopedLock hold (desk->lock); if (v != desk->values) { desk->values = v; go = true; } } if (go) maker->ask (desk); }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        if (buf.getNumChannels() < 2) return;
        using C = ss::ConvolveEffect;
        if (first && offline) waitForSpace();
        first = false;
        for (int at = 0; at < n;)
        {
            const int m = juce::jmin (512, n - at);
            const float m0 = now[C::mixKnob], g0 = ss::dbToGain (now[C::gain]); for (int i = 0; i < m; i += hop) glide (juce::jmin (hop, m - i)); const float m1 = now[C::mixKnob], g1 = ss::dbToGain (now[C::gain]);
            const juce::dsp::AudioBlock<const float> in (buf.getArrayOfReadPointers(), 2, (size_t) at, (size_t) m); juce::dsp::AudioBlock<float> out (wet.getArrayOfWritePointers(), 2, (size_t) m);
            conv.process (juce::dsp::ProcessContextNonReplacing<float> (in, out));
            if (! ready && conv.getCurrentIRSize() > 1) { ready = true; soft[1] = loudest[1] = 0; }   // (before its first space there is no wet sound, only the dry)
            const float to = ready ? desk->levelTo.load() : 0.0f;
            // Some spaces ring with one note and swallow the next (a gong, a bottle): over a second or two the level finds
            // its place for what is played, only while something is (a tail left alone is never turned up).
            {
                double a = 0, b = 0; for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < m; ++i) { const float x = hear[0].run (buf.getSample (ch, at + i), ch), y = hear[1].run (wet.getSample (ch, i), ch); a += x * x; b += y * y; }
                const double k = 1 - std::exp (-m / (0.1 * rate)), keep = std::exp (-m / (4.0 * rate)); soft[0] += (a / m - soft[0]) * k; soft[1] += (b / m - soft[1]) * k; for (int q = 0; q < 2; ++q) loudest[q] = juce::jmax (soft[q], loudest[q] * keep);
                if (ready && soft[0] > loudest[0] * 0.05 && loudest[0] > 1.0e-9 && loudest[1] > 1.0e-12)
                {
                    const double want = juce::jlimit (0.2, 20.0, std::pow (loudest[0] / loudest[1], 0.44)) / juce::jmax (0.01f, to), step = std::pow (10.0, 9.0 / 20.0 * m / rate);
                    follow = (float) juce::jlimit (follow / step, follow * step, juce::jlimit (0.12, 8.0, want));
                }
            }
            for (int i = 0; i < m; ++i)
            {
                level += (to * follow - level) * 0.001f; const float t = (float) (i + 1) / (float) m, mix = m0 + (m1 - m0) * t, d = ss::besideDry (mix), w = ss::besideWet (mix) * (g0 + (g1 - g0) * t) * level;
                for (int ch = 0; ch < 2; ++ch) buf.setSample (ch, at + i, buf.getSample (ch, at + i) * d + wet.getSample (ch, i) * w);
            }
            at += m;
        }
    }
private:
    void waitForSpace()   // a bounce has the time: it starts with the space there
    {
        for (int k = 0; k < 10000 && desk->served.load() < desk->asked.load(); ++k) juce::Thread::sleep (2);
        juce::AudioBuffer<float> none (2, 512);
        for (int k = 0; k < 2000 && conv.getCurrentIRSize() <= 1; ++k) { none.clear(); juce::dsp::AudioBlock<float> b (none); conv.process (juce::dsp::ProcessContextReplacing<float> (b)); if (conv.getCurrentIRSize() <= 1) juce::Thread::sleep (1); }
        for (int k = 0; k < 40; ++k) { if (k < 20) juce::Thread::sleep (1); none.clear(); juce::dsp::AudioBlock<float> b (none); conv.process (juce::dsp::ProcessContextReplacing<float> (b)); }   // (past its crossfade)
        conv.reset(); ready = conv.getCurrentIRSize() > 1; level = desk->levelTo.load();
    }
    juce::SharedResourcePointer<SpaceMaker> maker; std::shared_ptr<SpaceDesk> desk = std::make_shared<SpaceDesk>();
    juce::dsp::Convolution conv; juce::AudioBuffer<float> wet; float level = 0, follow = 1; bool ready = false, first = true; double soft[2] {}, loudest[2] {}; Biquad hear[2];
};
}
juce::StringArray names() { return { "Distortion", "Saturation", "Waveshaper", "Clipper", "EQ", "Filter", "Compressor", "Multiband", "Hyper / Dimension", "Chorus", "Flanger", "Phaser", "Bode", "Delay", "Reverb", "Convolve", "Utility" }; }
std::unique_ptr<Effect> create (const juce::String& n)
{
    if (n == "Filter") return std::make_unique<Filter>();
    if (n == "Distortion") return std::make_unique<Distortion>();
    if (n == "EQ") return std::make_unique<Eq>();
    if (n == "Delay") return std::make_unique<Delay>();
    if (n == "Waveshaper") return std::make_unique<Waveshaper>();
    if (n == "Clipper") return std::make_unique<Clipper>();
    if (n == "Compressor") return std::make_unique<Compressor>();
    if (n == "Multiband") return std::make_unique<Multiband>();
    if (n == "Hyper / Dimension") return std::make_unique<HyperDimension>();
    if (n == "Chorus") return std::make_unique<SixtyChorus>();
    if (n == "Flanger") return std::make_unique<Sway> ("Flanger");
    if (n == "Phaser") return std::make_unique<Phaser>();
    if (n == "Saturation") return std::make_unique<Saturation>();
    if (n == "Bode") return std::make_unique<Bode>();
    if (n == "Reverb") return std::make_unique<Reverb>();
    if (n == "Convolve") return std::make_unique<Convolve>();
    if (n == "Utility") return std::make_unique<Utility>();
    return {};
}
}
