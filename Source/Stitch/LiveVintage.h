#pragma once
// (Included by LiveSway.h, in its namespace.) 0.30.0, Sound Stitch V18's Vintage types, block by block: `strings`, `offTune` and `aged` of SoundStitch/Source/Effects.cpp. The numbers are theirs. Two things a finished sound allows and a live one
// does not: DRIFT and WOBBLE read a little ahead of the sound at times, so here all of it waits 16 ms (told to the DAW), and the pitch is led back slowly, so that it never runs away from there; and "as loud as it came in" is followed.
struct Aged
{
    Aged() : over (2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true) { over.initProcessing ((size_t) hop); osLate = juce::roundToInt (over.getLatencyInSamples()); }
    static constexpr int hop = 32; int latency (double rate) const { return juce::roundToInt (0.016 * rate) + osLate; }
    void prepare (double r)
    {
        sr = r; wait = juce::roundToInt (0.016 * r); for (auto& l : line) l.prepare (2 * wait + 64); for (auto& l : plain) l.assign ((size_t) osLate + 1, 0.0f); over.initProcessing ((size_t) hop); clear();
    }
    void clear()
    {
        for (auto& l : line) l.clear(); for (auto& l : plain) std::fill (l.begin(), l.end(), 0.0f); pw = 0; over.reset(); for (auto* b : { &shelf, &top, &roof, &floor_ }) b->reset(); t = 0; warm = -1; made = -1; for (int c = 0; c < 2; ++c) { off[c] = step[c] = 0; peak[c] = soft[c] = 0; }
    }
    // In place, up to 32 samples; what comes out is latency() late.
    void run (const ss::Reading& read, float* const* io, int m, double drift, double wobble, double warmth, bool wide)
    {
        const bool moves = drift > 0.003 || wobble > 0.003; const double back = 1.0 / (0.35 * sr), most = wait - 8.0, rise = 1.0 - std::exp (-1.0 / (0.004 * sr)), fall = std::exp (-1.0 / (3.0 * sr));
        for (int at = 0; at < m; at += 16)
        {
            const int q = juce::jmin (16, m - at); if (moves)
            {
                const double turn = t * 1.05 + 0.10 * ss::wander (t * 0.35, 77), wow = wobble * (26 * std::sin (ss::twoPi * turn) * (0.8 + 0.35 * ss::wander (t * 0.6, 41)) + 7 * std::sin (ss::twoPi * 2 * turn + 1.1)), flutter = wobble * 4.5 * std::sin (ss::twoPi * 6.7 * t + 1.5 * ss::wander (t * 2, 91));
                for (int c = 0; c < 2; ++c) { const unsigned own = 17u + (wide ? 31u * (unsigned) c : 0u); const double slow = 34 * drift * (1.15 * ss::wander (t * 0.42 + 3, own) + 1.25 * ss::wander (t * 1.05 + 9, own + 5)); step[c] = std::pow (2.0, (slow + wow + flutter) / 1200) - 1; }
            }
            else step[0] = step[1] = 0;
            for (int c = 0; c < 2; ++c) for (int i = at; i < at + q; ++i)
            {
                const float x = io[c][i]; line[c].put (x); peak[c] = juce::jmax ((double) std::abs (x), peak[c] * fall); soft[c] += (peak[c] - soft[c]) * rise; off[c] += step[c] - off[c] * back; if (! moves && std::abs (off[c]) < 0.002) off[c] = 0; off[c] = juce::jlimit (-most, most, off[c]); io[c][i] = line[c].read (read, wait - off[c]);
            }
            t += q / sr;
        }
        const float toWarm = warmth > 0.003 ? 1.0f : 0.0f; if (warm < 0) warm = toWarm; float late[2][hop]; for (int i = 0; i < m; ++i) { for (int c = 0; c < 2; ++c) { plain[c][(size_t) pw] = io[c][i]; late[c][i] = plain[c][(size_t) ((pw + 1) % (osLate + 1))]; } pw = (pw + 1) % (osLate + 1); }
        if (toWarm > 0 || warm > 0)
        {
            if (std::abs (warmth - made) > 1.0e-6) { made = warmth; const double w = juce::jmax (0.003, warmth); put (shelf, Biquad::make (Biquad::lowShelf, 210, 0.70710678, 2.6 * w, sr)); put (top, Biquad::make (Biquad::highShelf, juce::jmin (4200.0, sr * 0.45), 0.70710678, -5.0 * w, sr)); put (roof, Biquad::make (Biquad::lp, juce::jmin (juce::jmap (std::pow (w, 0.7), 19000.0, 6800.0), sr * 0.45), 0.62, 0, sr)); put (floor_, Biquad::make (Biquad::hp, 6, 0.70710678, 0, sr)); }
            for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) io[c][i] = shelf.run (io[c][i], c);
            juce::dsp::AudioBlock<float> part (io, 2, (size_t) m); auto up = over.processSamplesUp (part); const double off_ = 0.16 * warmth, zero = std::tanh (off_); for (int c = 0; c < 2; ++c) { const double k = (0.35 + 1.5 * warmth) / juce::jmax (1.0e-6, soft[c]); auto* x = up.getChannelPointer ((size_t) c); for (size_t i = 0; i < up.getNumSamples(); ++i) x[i] = (float) ((std::tanh (x[i] * k + off_) - zero) / k); } over.processSamplesDown (part);
            for (int i = 0; i < m; ++i) { warm = juce::jlimit (0.0f, 1.0f, warm + (toWarm > warm ? 0.002f : toWarm < warm ? -0.002f : 0.0f)); for (int c = 0; c < 2; ++c) { const float y = floor_.run (roof.run (top.run (io[c][i], c), c), c); io[c][i] = late[c][i] + (y - late[c][i]) * warm; } }
        }
        else for (int c = 0; c < 2; ++c) std::copy (late[c], late[c] + m, io[c]);
    }
private:
    static void put (Biquad& to, const Biquad& from) { coefficients (to, from); }
    juce::dsp::Oversampling<float> over; int osLate = 0, wait = 0, pw = 0; double sr = 48000, t = 0, off[2] {}, step[2] {}, peak[2] {}, soft[2] {}, made = -1; float warm = -1; Lately line[2]; std::vector<float> plain[2]; Biquad shelf, top, roof, floor_;
};
// The sound itself, as late as what is made of it, and the gain that makes that as loud.
struct AsLoud
{
    std::vector<float> d[2]; int w = 0, late = 0; Level level;
    void prepare (double sr, int by) { late = by; level.prepare (sr); for (auto& l : d) l.assign ((size_t) by + 1, 0.0f); w = 0; }
    void clear (double sr) { level.prepare (sr); for (auto& l : d) std::fill (l.begin(), l.end(), 0.0f); w = 0; }
    void run (const float* const* x, float* const* y, int m) { for (int i = 0; i < m; ++i) { float s[2]; for (int c = 0; c < 2; ++c) { d[c][(size_t) w] = x[c][i]; s[c] = d[c][(size_t) ((w + 1) % (late + 1))]; } w = (w + 1) % (late + 1); const float g = level.next (s[0], s[1], y[0][i], y[1][i], 1.0f); y[0][i] *= g; y[1][i] *= g; } }
};
// The Chorus of the string machines: three lines, a third of a turn apart, each moved by a slow and by a quick wave.
struct Strings
{
    Lately line[2]; Biquad dark[2]; double a[2] {}, c[2] {}, slowT = 0, quickT = 0, late[2][3] {}, sr = 48000; float dry = 1, wet = 0; bool fresh = true; Aged aged; AsLoud same;
    void prepare (double r) { sr = r; for (auto& l : line) l.prepare ((int) (0.020 * sr)); for (auto& f : dark) f = Biquad::make (Biquad::lp, juce::jmin (8500.0, sr * 0.45), 0.62, 0, sr); aged.prepare (sr); same.prepare (sr, aged.latency (sr)); clear(); }
    void clear() { for (auto& l : line) l.clear(); for (auto& f : dark) f.reset(); for (int q = 0; q < 2; ++q) a[q] = c[q] = 0; slowT = quickT = 0; fresh = true; aged.clear(); same.clear (sr); }
    void run (const ss::Reading& read, const float* const* x, float* const* y, int m, double rate, double depth, double mix, double drift, double wobble, double warmth, bool wide)
    {
        static constexpr double nearBy[2][3] { { 1.0, 0.75, 0.55 }, { 0.55, 0.75, 1.0 } }, apart[2][3] { { 1.0, 0.62, 0.0 }, { 0.0, 0.62, 1.0 } }; float in[2][32]; for (int ch = 0; ch < 2; ++ch) std::copy (x[ch], x[ch] + m, in[ch]);
        const double k = 1.0 - std::exp (-ss::twoPi * 110.0 / sr), slow = 0.75 * rate, quick = 6.0 * std::pow (juce::jmax (0.02, rate) / 0.8, 0.4), far = 2.0 * depth * juce::jmin (1.6, std::pow (0.8 / juce::jmax (0.05, rate), 0.6)), shake = 0.17 * 2.0 * depth; const float toDry = (float) std::cos (mix * juce::MathConstants<double>::halfPi), toWet = (float) std::sin (mix * juce::MathConstants<double>::halfPi);
        const auto lateAt = [&] (int ch, int v, double s, double q) { const double turn = v / 3.0 + (wide && ch == 1 ? 0.21 : 0.0); return (5.6 + 0.9 * v + 1.7 * far * std::sin (ss::twoPi * (s + turn)) + shake * std::sin (ss::twoPi * (q + 2 * turn))) * 0.001 * sr; };
        if (fresh) { fresh = false; dry = toDry; wet = toWet; for (int ch = 0; ch < 2; ++ch) for (int v = 0; v < 3; ++v) late[ch][v] = lateAt (ch, v, slowT, quickT); } double all[2] {}; for (int ch = 0; ch < 2; ++ch) { for (int v = 0; v < 3; ++v) all[ch] += juce::square (wide ? apart[ch][v] : nearBy[ch][v]); all[ch] = 1.0 / std::sqrt (all[ch]); }
        for (int at = 0; at < m; at += 8)
        {
            const int n = juce::jmin (8, m - at); slowT += slow * n / sr; slowT -= std::floor (slowT); quickT += quick * n / sr; quickT -= std::floor (quickT); const float d0 = dry, w0 = wet, share = (float) n / (float) (m - at); dry += (toDry - dry) * share; wet += (toWet - wet) * share;
            for (int ch = 0; ch < 2; ++ch)
            {
                double step[3]; for (int v = 0; v < 3; ++v) step[v] = (lateAt (ch, v, slowT, quickT) - late[ch][v]) / n;
                for (int i = 0; i < n; ++i)
                {
                    const float v0 = in[ch][at + i], u = (float) i / (float) n; a[ch] += (v0 - a[ch]) * k; c[ch] += (a[ch] - c[ch]) * k; const float h = v0 - (float) c[ch]; const double z = dark[ch].run (h, 0); line[ch].put ((float) (z - 0.06 * z * z * z / (1.0 + 0.4 * z * z)));
                    double o = 0; for (int v = 0; v < 3; ++v) if (const double g = (wide ? apart[ch][v] : nearBy[ch][v]) * all[ch]; g > 1.0e-6) o += g * line[ch].read (read, late[ch][v] + step[v] * i); y[ch][at + i] = (float) c[ch] + (d0 + (dry - d0) * u) * h + (w0 + (wet - w0) * u) * (float) o;
                }
                for (int v = 0; v < 3; ++v) late[ch][v] += step[v] * n;
            }
        }
        aged.run (read, y, m, drift, wobble, warmth, wide); const float* const own[] { in[0], in[1] }; same.run (own, y, m);
    }
};
// Hyper / Dimension from an old rack: copies that are out of tune all the time (read a little too fast or too slow; run too far, one jumps back to where the wave looks most like the one it leaves), and a Dimension of two lines that move against each other.
struct Rack
{
    struct Copy { double at = 0, old = 0, step = 0, walk = 0; int left = 0; float on = 0; } copies[7]; Lately mid, wide_; double a[2] {}, c[2] {}, under[2] {}, sr = 48000, turn = 0, lateD[2] {}, even = 1; float mD = 0, dry = 1, wet = 0, deep = 0; bool fresh = true; Aged aged; AsLoud same;
    void prepare (double r) { sr = r; mid.prepare ((int) (0.050 * sr)); wide_.prepare ((int) (0.050 * sr)); aged.prepare (sr); same.prepare (sr, aged.latency (sr)); clear(); }
    void clear() { mid.clear(); wide_.clear(); for (int v = 0; v < 7; ++v) { copies[v] = {}; copies[v].at = (2.0 + 13.0 * std::fmod (0.17 + v * 0.381966, 1.0)) * 0.001 * sr; copies[v].old = copies[v].at; copies[v].walk = 5.0 * v; } for (int q = 0; q < 2; ++q) a[q] = c[q] = under[q] = 0; turn = 0; fresh = true; aged.clear(); same.clear (sr); }
    // How alike the last 12 ms are, so far back and so far back.
    double alike (double x, double y) const
    {
        const int len = juce::roundToInt (0.012 * sr), p = (int) x, q = (int) y; double xy = 0, xx = 1.0e-9, yy = 1.0e-9; const float* d = mid.d.data(); const int top = mid.w - 1 + 2 * mid.size; for (int i = 0; i < len; i += 3) { const double u = d[(top - i - p) & mid.mask], w = d[(top - i - q) & mid.mask]; xy += u * w; xx += u * u; yy += w * w; } return xy / std::sqrt (xx * yy);
    }
    void run (const ss::Reading& read, const float* const* x, float* const* y, int m, double rate, double detune, int voices, double mixH, double size, double mixD, double drift, double wobble, double warmth, bool wide)
    {
        static constexpr double offs[] { 1.0, -1.0, 0.62, -0.68, 0.35, -0.31, 0.12 }, pi = juce::MathConstants<double>::pi; const double r = juce::jmax (0.02, rate), much = 2.0 + 34.0 * std::pow (detune, 1.25), k = 1.0 - std::exp (-ss::twoPi * 110.0 / sr), k2 = 1.0 - std::exp (-ss::twoPi * 260.0 / sr), least = 0.0012 * sr, most = 0.0165 * sr, spread = wide ? 1.0 : 0.5; const int fade = juce::roundToInt (0.030 * sr), pairs = (voices + 1) / 2;
        float in[2][32], low[2][32], high[2][32]; for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < m; ++i) { const float v = in[ch][i] = x[ch][i]; a[ch] += (v - a[ch]) * k; c[ch] += (a[ch] - c[ch]) * k; low[ch][i] = (float) c[ch]; high[ch][i] = v - (float) c[ch]; }
        const bool plays = voices > 0 && mixH > 0.0005; const float toDry = plays ? (float) std::cos (mixH * pi / 2) : 1.0f, toWet = plays ? (float) (std::sin (mixH * pi / 2) / std::sqrt ((double) voices)) : 0.0f, toDeep = plays ? (1 - toDry) / (float) voices : 0.0f; const double latest = (2.5 + 40.0 * std::pow (size, 1.3)) * 0.001 * sr;
        const auto tri = [] (double z) { z -= std::floor (z); return 4 * std::abs (z - 0.5) - 1; }; const auto lineAt = [&] (int e, double z) { return juce::jmax (0.4e-3 * sr, (e ? 0.86 : 0.38) * latest + (e ? -1 : 1) * juce::jmin (1.3e-3 * sr, 0.3 * latest) * tri (z)); };
        if (fresh) { fresh = false; dry = toDry; wet = toWet; deep = toDeep; mD = (float) mixD; for (int v = 0; v < 7; ++v) copies[v].on = v < voices ? 1.0f : 0.0f; for (int e = 0; e < 2; ++e) lateD[e] = lineAt (e, turn); }
        float gain[7][2]; for (int v = 0; v < 7; ++v) { const bool centre = v == voices - 1 && voices % 2 == 1; const double pos = centre || v >= voices ? 0.0 : (v % 2 ? 1 : -1) * spread * (1.0 - (double) (v / 2) / pairs); for (int ch = 0; ch < 2; ++ch) gain[v][ch] = (float) (std::sqrt (2.0) * (ch == 0 ? std::cos ((pos + 1) * pi / 4) : std::sin ((pos + 1) * pi / 4))); }
        const float d0 = dry, w0 = wet, p0 = deep, glide = 1.0f / (0.010f * (float) sr);
        for (int at = 0; at < m; at += 16)
        {
            const int n = juce::jmin (16, m - at); for (int v = 0; v < 7; ++v) { auto& q = copies[v]; q.walk += 1.6 * r * n / sr; q.step = std::pow (2.0, offs[v] * much * (1.0 + 0.30 * ss::wander (q.walk, 300u + (unsigned) v)) / 1200) - 1; }
            for (int i = at; i < at + n; ++i)
            {
                mid.put (0.5f * (high[0][i] + high[1][i])); double out[2] {};
                for (int v = 0; v < 7; ++v)
                {
                    auto& q = copies[v]; const float want = v < voices ? 1.0f : 0.0f; if (q.on != want) q.on = juce::jlimit (0.0f, 1.0f, q.on + (want > q.on ? glide : -glide)); if (q.on <= 0.0f || ! (plays || wet > 0)) continue; q.at -= q.step; q.old -= q.step;
                    if (q.left == 0 && ((q.step > 0 && q.at < least) || (q.step < 0 && q.at > most))) { const double way = q.step > 0 ? 1 : -1; double best = -2, jump = 0.010 * sr; for (double j = 0.0062 * sr; j < 0.0145 * sr; j += sr / 24000.0) if (const double z = alike (q.at, q.at + way * j); z > best) { best = z; jump = j; } q.old = q.at; q.at += way * jump; q.left = fade; }
                    float o = mid.read (read, q.at); if (q.left > 0) { const float w = (float) q.left / (float) fade; o = o * (1.0f - w) + w * mid.read (read, q.old); --q.left; } for (int ch = 0; ch < 2; ++ch) out[ch] += q.on * gain[v][ch] * o;
                }
                const float u = (float) (i + 1) / (float) m, D = d0 + (toDry - d0) * u, W = w0 + (toWet - w0) * u, P = p0 + (toDeep - p0) * u; for (int ch = 0; ch < 2; ++ch) { under[ch] += (out[ch] - under[ch]) * k2; high[ch][i] = (float) (D * high[ch][i] + P * under[ch] + W * (out[ch] - under[ch])); }
            }
            const double next = turn + 0.5 * n / sr, to[] { lineAt (0, next), lineAt (1, next) }, step[] { (to[0] - lateD[0]) / n, (to[1] - lateD[1]) / n }; const float md = mD, stepM = ((float) mixD - md) / (float) (m - at);
            for (int i = 0; i < n; ++i) { const int z = at + i; wide_.put (0.5f * (high[0][z] + high[1][z])); const float mm = md + stepM * (float) i, keep = 1.0f / std::sqrt (1.0f + 0.5f * mm * mm), s = mm > 0.0005f ? mm * 0.95f * (wide_.read (read, lateD[0] + step[0] * i) - wide_.read (read, lateD[1] + step[1] * i)) : 0.0f; y[0][z] = low[0][z] + (mm > 0.0005f ? keep * (high[0][z] + s) : high[0][z]); y[1][z] = low[1][z] + (mm > 0.0005f ? keep * (high[1][z] - s) : high[1][z]); }
            mD = md + stepM * (float) n; turn = next - std::floor (next); lateD[0] = to[0]; lateD[1] = to[1];
        }
        dry = toDry; wet = toWet; deep = toDeep; aged.run (read, y, m, drift, wobble, warmth, wide); const float* const own[] { in[0], in[1] }; same.run (own, y, m);
    }
};
