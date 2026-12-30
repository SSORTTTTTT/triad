#pragma once
// (Included by LiveFx.cpp, in its namespace.) The Chorus with its 60 I, 60 II and 60 I+II, and the new Hyper / Dimension (Sound Stitch V17.0.1), block by block. The formulas are those of Chorus and Hyper in
// SoundStitch/Source/Effects.cpp; what is late is read with the same twelve points (ss::Reading). 0.30.0: Vintage (LiveVintage.h).

// The sound of the last moment, to be read between its samples.
struct Lately
{
    std::vector<float> d; int size = 0, mask = 0, w = 0; static constexpr int guard = ss::Reading::points;
    void prepare (int most) { size = 1; while (size < most + 64) size *= 2; mask = size - 1; d.assign ((size_t) (size + guard), 0.0f); w = 0; }
    void clear() { std::fill (d.begin(), d.end(), 0.0f); w = 0; }
    void put (float v) { d[(size_t) w] = v; if (w < guard) d[(size_t) (size + w)] = v; w = (w + 1) & mask; }
    float read (const ss::Reading& r, double late) const   // so many samples behind the newest: 6 or more
    {
        const double at = (double) (w - 1 + 2 * size) - juce::jlimit (6.0, (double) (size - 32), late), f = std::floor (at), ph = (at - f) * ss::Reading::phases; const int q = (int) ph; const float u = (float) (ph - q);
        const float *a = r.w.data() + q * ss::Reading::points, *b = a + ss::Reading::points, *s = d.data() + (((int) f - ss::Reading::points / 2 + 1) & mask); float sum = 0; for (int k = 0; k < ss::Reading::points; ++k) sum += s[k] * (a[k] + (b[k] - a[k]) * u); return sum;
    }
};
// An effect whose types are made in different ways: the next one first hears 45 ms on its own (what it repeats has to be there), then it goes across in 20 ms.
class Across : public Effect
{
public:
    void prepare (double sr) override { startKnobs (sr); readyAll(); on = wanted(); left = 0; whole = juce::jmax (hop, (int) (0.02 * sr)); }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples(); if (buf.getNumChannels() < 2) return;
        for (int at = 0; at < n; at += hop)
        {
            const int m = juce::jmin (hop, n - at); glide (m); float* const io[] { buf.getWritePointer (0, at), buf.getWritePointer (1, at) }; float in[2][hop], other[2][hop]; for (int ch = 0; ch < 2; ++ch) std::copy (io[ch], io[ch] + m, in[ch]);
            if (left == 0 && wanted() != on) { from = on; on = wanted(); clear (on); left = whole + (int) (0.045 * rate); }
            const float* const x[] { in[0], in[1] }; run (on, x, io, m); if (left <= 0) continue;
            float* const o[] { other[0], other[1] }; run (from, x, o, m); for (int i = 0; i < m; ++i) { const float u = 1.0f - (float) juce::jlimit (0, whole, left - i) / (float) whole; for (int ch = 0; ch < 2; ++ch) io[ch][i] = other[ch][i] + (io[ch][i] - other[ch][i]) * u; } left = juce::jmax (0, left - m);
        }
    }
protected:
    void like (const char* type) { const auto e = ss::createEffect (type); for (const auto& p : e->params) addKnob ({ p.name, p.min, p.max, p.def }); modeNames = e->modes; }
    virtual int wanted() const = 0; virtual void readyAll() = 0; virtual void clear (int engine) = 0; virtual void run (int engine, const float* const* x, float* const* y, int m) = 0;
    void through (Effect& e, const float* const* x, float* const* y, int m) { for (int ch = 0; ch < 2; ++ch) if (y[ch] != x[ch]) std::copy (x[ch], x[ch] + m, y[ch]); juce::AudioBuffer<float> b (y, 2, m); e.process (b); }
    const ss::Reading& reading = table();
private:
    static const ss::Reading& table() { static const ss::Reading r; return r; }
    int on = 0, from = 0, left = 0, whole = 960;
};
#include "LiveVintage.h"
class SixtyChorus final : public Across
{
public:
    SixtyChorus() { like ("Chorus"); }
    int latencyIn (int m) const override { return m > 4 ? vintage[0].aged.latency (rate) : 0; }
    // A 60 from 0.28.0 or 0.29.0 keeps the sound it had there, until a type is chosen (0.30.0: matched to a recording of one). Its tree says so (StitchFace).
    void setTree (const juce::ValueTree& t) override { asIn29.store ((bool) t.getProperty ("asIn29", false)); }
private:
    int wanted() const override { return mode; }   // 0, 1: Classic and Wide, 2, 3, 4: the 60s, 5, 6: Vintage
    void readyAll() override { for (int k = 0; k < 2; ++k) { hand (k); classic[k].prepare (rate); } for (auto& s : sixty) s.prepare (rate); for (auto& s : vintage) s.prepare (rate); }
    void clear (int k) override { if (k < 2) { hand (k); classic[k].prepare (rate); } else if (k < 5) sixty[k - 2].clear(); else vintage[k - 5].clear(); }   // (the same sizes again: nothing is allocated)
    void hand (int k) { classic[k].setMode (k); for (int i = 0; i < 3; ++i) classic[k].setKnob (i, target[(size_t) i]); }
    void run (int k, const float* const* x, float* const* y, int m) override { if (k < 2) { hand (k); through (classic[k], x, y, m); } else if (k < 5) sixty[k - 2].run (reading, x, y, m, k == 4, now[0], now[1], now[2], asIn29.load (std::memory_order_relaxed)); else vintage[k - 5].run (reading, x, y, m, now[0], now[1], now[2], now[3], now[4], now[5], k == 6); }
    struct Sixty
    {
        Lately line[2]; Biquad low[2], after[2]; double sr = 48000, turn = 0, late[2] {}, under[2] {}; bool older = false; float dry = 1, wet = 0; bool fresh = true;
        void prepare (double r) { sr = r; for (auto& l : line) l.prepare ((int) (0.012 * sr)); tune(); clear(); }
        void tune() { for (int c = 0; c < 2; ++c) { coefficients (low[c], Biquad::make (Biquad::lp, juce::jmin (older ? 9500.0 : 4600.0, sr * 0.45), older ? 0.62 : 0.60, 0, sr)); coefficients (after[c], Biquad::make (Biquad::lp, juce::jmin (older ? 11000.0 : 11500.0, sr * 0.45), older ? 0.66 : 0.80, 0, sr)); } }
        void clear() { for (auto& l : line) l.clear(); for (auto& f : low) f.reset(); for (auto& f : after) f.reset(); turn = under[0] = under[1] = 0; fresh = true; }
        void run (const ss::Reading& read, const float* const* x, float* const* y, int m, bool both, double speed, double depth, double mix, bool as29)
        {
            if (as29 != older) { older = as29; tune(); } const double half = 1.0 - std::abs (2.0 * mix - 1.0), k = 1.0 - (older ? 0.32 : 0.38) * half, deep = older ? 0.0 : 1.0 - std::exp (-ss::twoPi * 31.0 / sr), way = (both ? 0.2 : 1.845) * depth * 2.0, middle = juce::jmax (3.505, way + 0.35); const float toDry = (float) (k * juce::jmin (1.0, 2.0 - 2.0 * mix)), toWet = (float) (k * juce::jmin (1.0, 2.0 * mix) * (older ? 1.0 : 1.0 + 0.265 * half));
            const auto lateAt = [&] (int ch, double t) { const double s = std::sin (ss::twoPi * (t + (ch == 0 || both ? 0.0 : 0.5))); return (middle + way * (both ? s : std::asin (0.985 * s) / 1.3974)) * 0.001 * sr; };
            if (fresh) { fresh = false; dry = toDry; wet = toWet; for (int ch = 0; ch < 2; ++ch) late[ch] = lateAt (ch, turn); }
            for (int at = 0; at < m; at += 16)
            {
                const int q = juce::jmin (16, m - at); turn += speed * q / sr; turn -= std::floor (turn); const float d0 = dry, w0 = wet, share = (float) q / (float) (m - at); dry += (toDry - dry) * share; wet += (toWet - wet) * share;
                for (int ch = 0; ch < 2; ++ch)
                {
                    const double to = lateAt (ch, turn), step = (to - late[ch]) / q; for (int i = 0; i < q; ++i)
                    {
                        const float v = x[ch][at + i], u = (float) i / (float) q; under[ch] += (v - under[ch]) * deep; const double in = low[ch].run (older ? v : (float) (v - under[ch]), 0); line[ch].put ((float) (in - 0.045 * in * in * in / (1.0 + 0.3 * in * in)));
                        y[ch][at + i] = (d0 + (dry - d0) * u) * v + (w0 + (wet - w0) * u) * after[ch].run (line[ch].read (read, late[ch] + step * i), 0);
                    }
                    late[ch] = to;
                }
            }
        }
    };
    Sway classic[2] { Sway ("Chorus"), Sway ("Chorus") }; Sixty sixty[3]; Strings vintage[2]; std::atomic<bool> asIn29 { false };
};
// Hyper: up to seven copies that drift; Dimension: four short repeats, all of it width; the lows go around both. A song from before 0.29.0 keeps the old one until a type is chosen (its tree does not say "made").
class HyperDimension final : public Across
{
public:
    HyperDimension() { like ("Hyper / Dimension"); }
    void setTree (const juce::ValueTree& t) override { before.store ((int) t.getProperty ("made", 0) < 18); }
    int latencyIn (int m) const override { return m > 1 && ! before.load() ? rack[0].aged.latency (rate) : 0; }
private:
    enum { detune, sizeK, mixH, rateK, unison, mixD, driftK, wobbleK, warmthK };
    int wanted() const override { return before.load (std::memory_order_relaxed) ? 1 : mode > 1 ? mode : 0; }   // 2, 3: Vintage
    void readyAll() override { hand(); old.prepare (rate); for (auto& l : line) l.prepare ((int) (0.030 * rate)); mid.prepare ((int) (0.050 * rate)); for (auto& q : rack) q.prepare (rate); clear (0); }
    void clear (int k) override
    {
        if (k == 1) { hand(); old.prepare (rate); return; } if (k > 1) { rack[k - 2].clear(); return; }
        for (auto& l : line) l.clear(); mid.clear(); for (int ch = 0; ch < 2; ++ch) a[ch] = c[ch] = 0; for (int v = 0; v < 7; ++v) turns[v] = 0.17 + v * 0.381966; for (int q = 0; q < 4; ++q) swell[q] = q * 0.27; is = asked(); left = 0; freshD = true;
    }
    void hand() { old.setMode (mode); for (int i = 0; i < 3; ++i) old.setKnob (i, target[(size_t) i]); }
    // So many copies, standing so far apart: another number goes across too.
    struct Copies { int count = -1; float spread = 1; bool fresh = true; double under[2] {}, late[7][2] {}; };
    Copies asked() const { Copies q; q.count = juce::jlimit (0, 7, juce::roundToInt (target[unison])); q.spread = mode == 0 ? 1.0f : 0.5f; return q; }
    void run (int engine, const float* const* x, float* const* y, int m) override
    {
        if (engine == 1) { hand(); through (old, x, y, m); return; }
        if (engine > 1) { rack[engine - 2].run (reading, x, y, m, now[rateK], now[detune], juce::jlimit (0, 7, juce::roundToInt (target[unison])), now[mixH], now[sizeK], now[mixD], now[driftK], now[wobbleK], now[warmthK], engine == 3); return; }
        static constexpr double speeds[] { 1.0, 0.83, 1.19, 0.71, 1.37, 0.91, 1.09 }, lates[] { 0.7, 2.9, 1.6, 4.3, 3.6, 5.2, 2.2 }, pi = juce::MathConstants<double>::pi;
        const double k = 1.0 - std::exp (-ss::twoPi * 110.0 / rate), k2 = 1.0 - std::exp (-ss::twoPi * 260.0 / rate), r = juce::jmax (0.02, (double) now[rateK]), way = juce::jmin (16.0, 26.0 * std::pow ((double) now[detune], 1.4) * std::pow (0.6 / r, 0.6)), mh = now[mixH], md = now[mixD];
        if (left == 0) if (const auto q = asked(); q.count != is.count || ! juce::exactlyEqual (q.spread, is.spread)) { was = is; is = q; left = whole = juce::jmax (hop, (int) (0.02 * rate)); }
        float low[2][hop], high[2][hop]; Copies* const each[] { &is, &was }; const int sets = left > 0 ? 2 : 1; double start[7]; std::copy (std::begin (turns), std::end (turns), start); for (int v = 0; v < 7; ++v) { turns[v] += r * speeds[v] * m / rate; turns[v] -= std::floor (turns[v]); }
        struct Set { double gain[7][2] {}, late[7][2] {}, step[7][2] {}, dry = 1, wet = 0, deep = 0; } sound[2];
        for (int s = 0; s < sets; ++s)
        {
            auto& q = *each[s]; auto& z = sound[s]; if (q.count > 0) { z.dry = std::cos (mh * pi * 0.5); z.wet = std::sin (mh * pi * 0.5) / std::sqrt ((double) q.count); z.deep = (1.0 - z.dry) / q.count; }
            for (int v = 0; v < q.count; ++v)
            {
                const int pairs = (q.count + 1) / 2; const bool middle = v == q.count - 1 && q.count % 2 == 1; const double pos = middle ? 0.0 : (v % 2 ? 1 : -1) * q.spread * (1.0 - (double) (v / 2) / pairs);
                for (int ch = 0; ch < 2; ++ch)
                {
                    z.gain[v][ch] = std::sqrt (2.0) * (ch == 0 ? std::cos ((pos + 1) * pi / 4) : std::sin ((pos + 1) * pi / 4)); const auto lateAt = [&] (double t) { return (lates[v] * (0.35 + 0.65 * q.spread) + way * (0.5 + 0.5 * std::asin (0.94 * std::sin (ss::twoPi * (t + (middle && ch == 1 ? 0.5 : 0.0)))) / 1.2226)) * 0.001 * rate; };
                    if (q.fresh) q.late[v][ch] = lateAt (start[v]); const double to = lateAt (start[v] + r * speeds[v] * m / rate); z.late[v][ch] = q.late[v][ch]; z.step[v][ch] = (to - q.late[v][ch]) / m; q.late[v][ch] = to;
                }
            }
            q.fresh = false;
        }
        for (int i = 0; i < m; ++i)
        {
            const double u = left > 0 ? 1.0 - (double) juce::jmax (0, left - i) / whole : 1.0; for (int ch = 0; ch < 2; ++ch)
            {
                a[ch] += (x[ch][i] - a[ch]) * k; c[ch] += (a[ch] - c[ch]) * k; low[ch][i] = (float) c[ch]; const float h = x[ch][i] - (float) c[ch]; line[ch].put (h); double out[2] { h, h };
                for (int s = 0; s < sets; ++s)
                {
                    auto& q = *each[s]; const auto& z = sound[s]; if (q.count == 0) continue; double o = 0; if (mh > 0.0005) for (int v = 0; v < q.count; ++v) if (z.gain[v][ch] >= 1.0e-6) o += z.gain[v][ch] * line[ch].read (reading, z.late[v][ch] + z.step[v][ch] * i);
                    q.under[ch] += (o - q.under[ch]) * k2; out[s] = z.dry * h + z.deep * q.under[ch] + z.wet * (o - q.under[ch]);
                }
                high[ch][i] = (float) (sets == 2 ? out[1] + (out[0] - out[1]) * u : out[0]);
            }
        }
        left = juce::jmax (0, left - m);
        static constexpr double parts[] { 0.31, 0.52, 0.77, 1.0 }, signs[] { 1, -1, -1, 1 }, swells[] { 0.43, 0.61, 0.53, 0.37 }; const double latest = (2.5 + 40.0 * std::pow ((double) now[sizeK], 1.3)) * 0.001 * rate; if (freshD) { lateD = latest; mD = md; freshD = false; }
        double loud[4], more[4]; for (int q = 0; q < 4; ++q) { const auto at = [&] (double t) { return 0.65 * signs[q] * (0.72 + 0.28 * std::sin (ss::twoPi * t)); }; loud[q] = at (swell[q]); swell[q] += swells[q] * m / rate; swell[q] -= std::floor (swell[q]); more[q] = (at (swell[q]) - loud[q]) / m; }
        const double stepD = (latest - lateD) / m, stepM = (md - mD) / m; for (int i = 0; i < m; ++i)
        {
            mid.put (0.5f * (high[0][i] + high[1][i])); const double mm = mD + stepM * i, keep = 1.0 / std::sqrt (1.0 + 0.5 * mm * mm); double side = 0; if (mm > 0.0005) for (int q = 0; q < 4; ++q) side += (loud[q] + more[q] * i) * mid.read (reading, parts[q] * (lateD + stepD * i));
            y[0][i] = low[0][i] + (float) (keep * (high[0][i] + mm * side)); y[1][i] = low[1][i] + (float) (keep * (high[1][i] - mm * side));
        }
        lateD = latest; mD = md;
    }
    std::atomic<bool> before { false }; Sway old { "Hyper / Dimension" }; Rack rack[2]; Lately line[2], mid; double a[2] {}, c[2] {}, turns[7] {}, swell[4] {}, lateD = 0, mD = 0; bool freshD = true; Copies is, was; int left = 0, whole = 960;
};
