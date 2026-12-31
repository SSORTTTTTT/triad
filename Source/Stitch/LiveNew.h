#pragma once
// (Included by LiveFx.cpp, in its namespace.) 0.30.0: Sound Stitch V18's Compressor, Delay and Waveshaper, block by block. The formulas and numbers are those of SoundStitch/Source/Effects.cpp.

// ---- Compressor: six ways to hold a sound down. Clean hears it 12 ms before it comes: that is its latency. A song from before 0.30.0 keeps the old one until a type is chosen (its tree does not say "made") ----
class SixCompressors final : public Across
{
public:
    SixCompressors() { like ("Compressor"); }
    void setTree (const juce::ValueTree& t) override { before.store ((int) t.getProperty ("made", 0) < 18); }
    int latencyIn (int m) const override { return m == 0 && ! before.load() ? (int) (0.012 * rate) : 0; }
private:
    enum { clean = 0, punchy, glue, smooth, tubes, fast, old_ };
    int wanted() const override { return before.load (std::memory_order_relaxed) ? (int) old_ : juce::jlimit (0, 5, mode); }
    void readyAll() override { hand(); old.prepare (rate); const int ahead = (int) (0.012 * rate); for (auto& w : wait) w.assign ((size_t) ahead + 1, 0.0f); for (int k = 0; k < 6; ++k) ways[k].set (k, rate); clear (clean); }
    void hand() { old.setMode (juce::jmin (2, mode)); for (int i = 0; i < 3; ++i) old.setKnob (i, target[(size_t) i]); }
    void clear (int k) override { if (k == old_) { hand(); old.prepare (rate); return; } ways[k].clear(); if (k == clean) { for (auto& w : wait) std::fill (w.begin(), w.end(), 0.0f); at = 0; } }
    struct Way
    {
        double fall = 0, square = 0, squareDown = 0, low300 = 0, rest = 0, up = 0, down = 0, down2 = 0, learn = 0, learn4 = 0, forget = 0, deep = 0, top = 0, loud[2] {}, low[2] {}, lamp = 0, g = 0, g1 = 0, memory = 0, still[2] {}, sub[2] {}; float gain = 1; bool fresh = true;
        void clear() { top = lamp = g = g1 = memory = 0; for (int c = 0; c < 2; ++c) loud[c] = low[c] = still[c] = sub[c] = 0; fresh = true; }
        void set (int mode, double sr)
        {
            const auto speed = [sr] (double ms) { return 1 - std::exp (-1 / (ms * .001 * sr)); }; fall = std::exp (-1 / ((mode == punchy ? 10 : mode == glue ? 8 : mode == smooth ? 6 : mode == fast ? 5 : 13) * .001 * sr)); square = speed (4); squareDown = speed (30); low300 = speed (1000.0 / (ss::twoPi * 300)); rest = speed (1000.0 / (ss::twoPi * 9)); deep = speed (1000.0 / (ss::twoPi * 95));
            static constexpr double ups[] { 3.5, 8, 6, 7, 9, .8 }, downs[] { 110, 45, 100, 70, 160, 65 }; up = speed (ups[mode]); down = speed (downs[mode]); down2 = down * 2; learn = speed (mode == smooth ? 1400 : mode == tubes ? 420 : 700); learn4 = learn * .4; forget = speed (mode == smooth ? 1000 : mode == fast ? 320 : mode == glue ? 600 : 2600);
        }
    } ways[6];
    void run (int engine, const float* const* x, float* const* y, int m) override
    {
        if (engine == old_) { hand(); through (old, x, y, m); return; }
        auto& w = ways[engine]; const double T = now[0], slope = 1 - 1 / juce::jmax (1.0f, now[1]); const float makeup = ss::dbToGain (now[2]); if (w.fresh) { w.fresh = false; w.gain = makeup; } const float stepG = (makeup - w.gain) / (float) m;
        const auto dB = [] (double v) { return v > 1.0e-7 ? 20 * std::log10 (v) : -140.0; }; const auto bend = [&] (double level, double knee) { const double o = level - T; return o <= -knee / 2 ? 0.0 : o >= knee / 2 ? slope * o : slope * juce::square (o + knee / 2) / (2 * knee); };
        for (int i = 0; i < m; ++i)
        {
            double s[2] { x[0][i], x[1][i] }, want = 0; const double peak = juce::jmax (std::abs (s[0]), std::abs (s[1]));
            if (engine == clean)
            {
                for (int c = 0; c < 2; ++c) { const double q = s[c]; w.loud[c] += (q * q - w.loud[c]) * (q * q > w.loud[c] ? w.square : w.squareDown); wait[c][(size_t) at] = x[c][i]; } at = (at + 1) % (int) wait[0].size(); for (int c = 0; c < 2; ++c) s[c] = wait[c][(size_t) at];
                want = bend (dB (std::sqrt (1.35 * juce::jmax (w.loud[0], w.loud[1]))), 6); w.g += (want - w.g) * (want > w.g ? w.up : w.down);
            }
            else if (engine == smooth) { double q = 0; for (int c = 0; c < 2; ++c) { w.low[c] += (s[c] - w.low[c]) * w.low300; q = juce::jmax (q, std::abs (.5 * s[c] + .5 * w.low[c])); } w.top = juce::jmax (q, w.top * w.fall); w.lamp += (w.top - w.lamp) * w.up; want = bend (dB (w.lamp), 10); }
            else
            {
                w.top = juce::jmax (peak, w.top * w.fall); const double L = dB (w.top);
                if (engine == punchy) want = 1.22 * bend (L, 1); else if (engine == glue) want = bend (L, 5); else if (engine == fast) want = 1.10 * bend (L, 3); else { const double o = juce::jmax (0.0, L - T + 3); want = slope * o * o / (o + 7); }
            }
            if (engine == punchy) { w.g1 += (want - w.g1) * (want > w.g1 ? w.up : w.down); w.g += (w.g1 - w.g) * (w.g1 > w.g ? w.up : w.down2); }
            else if (engine != clean) { const double keep = engine == smooth ? .28 : engine == glue ? .30 : engine == fast ? .25 : .62; w.memory += (w.g - w.memory) * (w.g > w.memory ? w.learn : w.forget); w.g += (juce::jmax (want, juce::jmin (w.g, keep * w.memory)) - w.g) * (want > w.g ? w.up : w.down); if (engine == tubes && want > keep * w.memory) w.memory += (want - w.memory) * w.learn4; }
            const double held = w.g == 0.0 ? 1.0 : std::exp (w.g * -0.11512925464970229); w.gain += stepG;   // (10 to the power of -g / 20)
            for (int c = 0; c < 2; ++c)
            {
                double v = s[c] * held; if (engine == smooth || engine == tubes || engine == glue) { w.sub[c] += (v - w.sub[c]) * w.deep; const double q = w.sub[c]; v -= (engine == smooth ? 1.7 : engine == tubes ? 1.0 : .5) * q * q * q / (1 + 5 * q * q); }
                if (engine == smooth) { const double e = .020 * v * v; w.still[c] += (e - w.still[c]) * w.rest; v += e - w.still[c] - .24 * v * v * v / (1 + 2 * v * v); }
                else if (engine == glue) v -= .14 * v * v * v / (1 + 2 * v * v);
                else if (engine == tubes) { const double e = (.12 + .011 * w.g) * v * v / (1 + std::abs (v)); w.still[c] += (e - w.still[c]) * w.rest; v = v + e - w.still[c]; v -= .30 * v * v * v / (1 + 1.6 * v * v); }
                else if (engine == fast) { const double q = juce::jmin (1.0, w.g / 14); v -= (.12 + 1.1 * q) * v * v * v / (1 + 3.5 * v * v); }
                y[c][i] = (float) (v * w.gain);
            }
        }
        w.gain = makeup;
    }
    std::atomic<bool> before { false }; Compressor old; std::vector<float> wait[2]; int at = 0;
};

// ---- Delay: Stereo, Ping-pong, Tape, Reverse, Cloud, Analog. TIME moved while it plays glides, as a tape's would. As it stands when it is new, Stereo and Ping-pong are what they always were -------------------------
class SixDelays final : public FromStitch
{
    using D = ss::DelayEffect;
public:
    SixDelays() : FromStitch ("Delay") {}
    void setTree (const juce::ValueTree& t) override { if ((int) t.getProperty ("mode", 0) == D::tape) needBox(); }
    void prepare (double sr) override
    {
        startKnobs (sr); higher.prepare (sr); for (auto& r : roundAgain) r.assign ((size_t) higher.lateness() + 2, 0.0); for (auto& r : backwards) r.assign ((size_t) higher.lateness() + 2, 0.0); size = (int) (sr * 3.3) + 64; for (auto* l : { &line, &echo }) { l->setSize (2, size); l->clear(); } wet.setSize (2, chunk); send.setSize (2, chunk); prepared = true; playing = mode; heardFall = std::exp (-1 / (.35 * sr)); for (int c = 0; c < 2; ++c) { mirrors[c].clear(); for (double ms : { 7.3, 11.9, 19.7, 31.1, 43.7, 59.3 }) { mirrors[c].push_back ({}); mirrors[c].back().d.assign ((size_t) (ms * (c ? 1.07 : 1) * .001 * sr) + 1, 0.0); } } { const juce::ScopedLock hold (making); if (own != nullptr) readyBox(); } if (mode == D::tape) needBox();
        time = wantedTime(); duck = toDuck = 1; entry = 1; restart();
    }
    // PITCH (0.32.0): what goes into the echoes, higher or lower (LivePitch.h). It comes `late` samples after the sound; the line is written that much further back then, where it would have stood anyway, and what comes round again waits as long, so every
    // echo is on time (a TIME under 80 ms: the first one comes that late, the others follow in TIME). Off, not one sample is different from before; on or off while it plays, no echo is lost and nothing clicks.
    int pitchState() const { return pitching; }
    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples(); if (buf.getNumChannels() < 2) return;
        for (int from = 0; from < n; from += chunk)
        {
            const int m = juce::jmin (chunk, n - from); float mixes[chunk / hop + 1], widths[chunk / hop + 1], springs[chunk / hop + 1]; float* const x[] { buf.getWritePointer (0, from), buf.getWritePointer (1, from) }; float* const w[] { wet.getWritePointer (0), wet.getWritePointer (1) }; const int kind = playing;
            for (int at = 0, h = 0; at < m; at += hop, ++h)
            {
                const int q = juce::jmin (hop, m - at); glide (q); if (mode != playing) { if (mode <= D::pingPong && playing <= D::pingPong) playing = mode; else toDuck = 0; }
                mixes[h] = now[D::mix]; widths[h] = now[D::width]; springs[h] = now[D::spring]; const float* const in[] { x[0] + at, x[1] + at }; float* const out[] { w[0] + at, w[1] + at }; echoes (in, out, q);
                if (duck != toDuck || duck < 1) for (int i = 0; i < q; ++i) { duck = juce::jlimit (0.0f, 1.0f, duck + (toDuck > duck ? 1.0f : -1.0f) / (0.010f * (float) rate)); out[0][i] *= duck; out[1][i] *= duck; }
                if (duck <= 0 && toDuck <= 0) { playing = mode; toDuck = 1; restart(); entry = 0; }   // (another type: this one goes, the next one begins with an empty tape, softly)
            }
            if (auto* b = box.load (std::memory_order_acquire); b != nullptr && kind == D::tape && (springs[0] > 0.001f || springWas > 0.001f))   // the spring in the same box: it hears the echoes and a little of the sound itself (1.5: 1.25 there, and what the live Convolve is quieter by)
            {
                const float dry = heads() ? .35f : 1.0f; for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) send.setSample (c, i, w[c][i] + dry * x[c][i]); juce::AudioBuffer<float> part (send.getArrayOfWritePointers(), 2, m); b->setOffline (offline); b->process (part);
                for (int i = 0; i < m; ++i) { springWas += (springs[i / hop] - springWas) * 0.002f; for (int c = 0; c < 2; ++c) w[c][i] += 1.5f * springWas * part.getSample (c, i); }
            }
            for (int i = 0; i < m; ++i)
            {
                float l = w[0][i], r = w[1][i]; if (const float v = widths[i / hop]; v < .999f) { const float a = .5f * (l + r), b = .5f * (l - r) * v; l = a + b; r = a - b; } const float mix = mixes[i / hop]; x[0][i] += l * mix; x[1][i] += r * mix;
            }
        }
    }
private:
    static constexpr int chunk = 512;
    struct Dirt   // ss::dirty with what stays the same worked out once
    {
        double k = 1, b = 0, tb = 0, gain = 1, fine = 0; int kind = 0; bool on = false;
        void set (double much, int kind_, double round) { on = much >= 1.0e-4; if (! on) return; kind = kind_; k = std::pow (10.0, much * (kind == 0 ? 24.0 : 30.0) / 20.0); b = .18 * much; tb = std::tanh (b); fine = juce::jmin (1.0, much * 12); gain = (round > 0 ? juce::jmin (std::pow (k, .30), 1 / std::sqrt (round)) / (kind == 1 ? 1.5 : 1.0) : std::pow (k, .42)) / k; }
        double run (double x) const { if (! on) return x; const double v = k * x; double y; if (kind == 0) y = std::tanh (v + b) - tb; else if (kind == 1) { const double c = v / (1 + std::abs (v)); y = 1.65 * (1.35 * c - .35 * std::sin (juce::MathConstants<double>::pi * c) * (.4 + .6 * (v > 0))); } else y = juce::jlimit (-1.0, 1.0, v); return x + fine * (y * gain - x); }
    };
    struct Round { double k = 1, p = 1; explicit Round (double much) : k (1 + 7 * much * much + 1.5 * much), p (std::pow (1 + 7 * much * much + 1.5 * much, .78)) {} double run (double x) const { return std::tanh (k * x) / p; } };   // ss::tapeRound
    struct Mirror { std::vector<double> d; size_t w = 0; double run (double x, double g) { double& s = d[w]; const double y = s - g * x; s = x + g * y; w = (w + 1) % d.size(); return y; } };
    double wantedTime() const { const double t = juce::jmax (1.0, now[D::time] * 0.001 * rate); return now[D::time] == target[D::time] && (playing <= D::pingPong || playing == D::reverse) ? std::floor (t) : t; }
    int heads() const { return (target[D::head1] > .5f ? 1 : 0) | (target[D::head2] > .5f ? 2 : 0) | (target[D::head3] > .5f ? 4 : 0); }
    // so many samples ago; what was there before the last restart is silence
    float back (const juce::AudioBuffer<float>& l, int c, int late) const { return late < 1 || late > age || late >= size ? 0.0f : l.getSample (c, (w0 - late + size) % size); }
    double smooth (const juce::AudioBuffer<float>& l, int c, double late) const
    {
        const double p = -late; const int i = (int) std::floor (p); const double f = p - i; const double a = back (l, c, -(i - 1)), b = back (l, c, -i), d = back (l, c, -(i + 1)), e = back (l, c, -(i + 2)), c1 = .5 * (d - a), c2 = a - 2.5 * b + 2 * d - .5 * e, c3 = .5 * (e - a) + 1.5 * (b - d); return ((c3 * f + c2) * f + c1) * f + b;
    }
    void restart()
    {
        age = 0; ticks = 0; for (int c = 0; c < 2; ++c) { lo[c].z = lo2[c].z = hi[c].z = bump[c].z = hiss[c].z = still[c].z = 0; fewer[c].held = 0; fewer[c].ct = 1; }
        for (auto& r : mirrors) for (auto& q : r) { std::fill (q.d.begin(), q.d.end(), 0.0); q.w = 0; }
        rnd = juce::Random (3); drift = slow = heard = wow = wowStep = 0; pitching = off; wantsOff = 0; backLate = 0; wowNext = runs (0); ph = 0; length = 0; quiet = 1 << 30; fresh = true; time = wantedTime(); across = playing == D::pingPong ? 1.0 : 0.0;
    }
    double runs (double i)   // how far off the tape's speed is
    {
        const double t = i / rate; slow += (rnd.nextDouble() * 2 - 1 - slow) * .96 * 4 / rate; drift += (slow * 65 - drift) * 19.2 * 16 / rate; return now[D::wobble] * (.0016 * std::sin (ss::twoPi * .55 * t) + .0007 * std::sin (ss::twoPi * 1.3 * t + 1) + .00022 * std::sin (ss::twoPi * 6.7 * t) + .00012 * std::sin (ss::twoPi * 11.3 * t + 2) + .0010 * drift);
    }
    void echoes (const float* const* x, float* const* y, int m)
    {
        for (size_t i = 0; i < now.size(); ++i) model.params[i].value = now[i]; for (int k = 0; k < 3; ++k) model.params[(size_t) (D::head1 + k)].value = target[(size_t) (D::head1 + k)]; model.mode = playing;
        const double open = std::pow (30.0, (double) now[D::tone] - 1), push = now[D::drive], toG = model.round(); const bool after = target[D::place] > .5f, clear = now[D::tone] > .999f, on = push > 1.0e-4; const int kind = juce::jlimit (0, 2, juce::roundToInt (target[D::dirt]));
        const bool wantsPitch = target[D::pitchOn] > .5f && (pitching == on_ || std::abs (target[D::pitch]) > 0.5f); steps = juce::jlimit (-24, 24, juce::roundToInt (target[D::pitch])); pitchWanted = wantsPitch;
        const double top = rate * .45, base = playing == D::tape ? 5200 : playing == D::analog ? 2300 : playing == D::reverse ? 9000 : playing == D::cloud ? 7700 : 18000;
        for (int c = 0; c < 2; ++c) { lo[c].set (juce::jlimit (60.0, top, base * open), rate); lo2[c].set (juce::jlimit (60.0, top, (playing == D::analog ? 3300 : 7800) * open), rate); hi[c].set (playing == D::tape ? 85 : playing == D::analog ? 60 : 90, rate); bump[c].set (130, rate); hiss[c].set (900, rate); still[c].set (14, rate); fewer[c].set (now[D::rate], now[D::bits], rate); }
        into.set (after ? 0.0 : push, kind, 0); inside.set (after ? push : 0.0, kind, juce::jmax (.02, toG)); const bool rest = after && on;
        double toLift = 1; if (after && on) { const double k = std::pow (10.0, push * (kind == 0 ? 24.0 : 30.0) / 20.0); toLift = 1 + juce::jmin (1.0, push * 12) * (std::pow (k, .42) / juce::jmin (std::pow (k, .30), 1 / std::sqrt (juce::jmax (.02, toG))) * (kind == 1 ? 1.5 : 1.0) - 1); }
        const int h = heads(); double sum = 0; int many = 0; for (int e = 0; e < 3; ++e) if (h & (1 << e)) { sum += D::headGain (e); ++many; } const double toFair = 1 / std::sqrt ((double) juce::jmax (1, many)), toBack = many ? toG / juce::jmax (.3, sum * toFair) / std::pow (2.72, .22) : 0;
        if (fresh) { fresh = false; g = toG; lift = toLift; fair = toFair; backGain = toBack; for (int e = 0; e < 3; ++e) headOn[e] = h & (1 << e) ? 1.0 : 0.0; }
        const double T1 = wantedTime(), stepT = (T1 - time) / m, stepG = (toG - g) / m, stepL = (toLift - lift) / m, near_ = 1.0 - std::exp (-1.0 / (0.004 * rate));
        const auto colour = [&] (int c, double v) { const double q = inside.run (fewer[c].run (v)), z = still[c].low (q); return rest ? q - z : q; }; const auto softer = [&] (int c, double v) { const double z = lo[c].low (v); return clear ? v : z; };
        static const Round tape_ (.40), pedal_ (.25); const double glideBack = 1.0 / (0.012 * rate);
        for (int i = 0; i < m; ++i, ++ticks)
        {
            time = i == m - 1 ? T1 : time + stepT; g += stepG; lift += stepL; if (entry < 1) entry = juce::jmin (1.0, entry + 1.0 / (0.006 * rate)); const double soft = entry < 1 ? entry * entry * (3 - 2 * entry) : 1.0; double in[2] { soft * into.run (x[0][i]), soft * into.run (x[1][i]) }, out[2] {}, put[2] {}, comes[2] {}; const double t = (double) ticks / rate;
            if (playing <= D::pingPong)
            {
                const double way = playing == D::pingPong ? 1.0 : 0.0; if (across != way) across = std::abs (way - across) < 0.005 ? way : across + (way > across ? 0.004 : -0.004); const int whole = (int) time; const float part = (float) (time - whole); double v[2]; for (int c = 0; c < 2; ++c) { const float a = back (line, c, whole); v[c] = part > 0.0f ? a + (back (line, c, whole + 1) - a) * part : a; } for (int c = 0; c < 2; ++c) out[c] = colour (c, softer (c, v[c]));
                for (int c = 0; c < 2; ++c) { comes[c] = (out[c] * (1 - across) + out[1 - c] * across) * g; put[c] = (c == 1 ? in[c] * (1 - across) : in[c]) + comes[c]; }
            }
            else if (playing == D::tape)
            {
                if (ticks % 16 == 0) { wow = wowNext; wowNext = runs ((double) ticks + 16); wowStep = (wowNext - wow) / 16; } else wow += wowStep; fair += (toFair - fair) * near_; backGain += (toBack - backGain) * near_; if (std::abs (toFair - fair) < 1.0e-9) fair = toFair; if (std::abs (toBack - backGain) < 1.0e-9) backGain = toBack; for (int e = 0; e < 3; ++e) { const double to = h & (1 << e) ? 1.0 : 0.0; headOn[e] += (to - headOn[e]) * near_; if (std::abs (to - headOn[e]) < 1.0e-6) headOn[e] = to; }
                for (int c = 0; c < 2; ++c)
                {
                    double v = 0; for (int e = 0; e < 3; ++e) if (headOn[e] > 0) { const double late = juce::jmax (4.0, time * (e + 1) * (1 + wow * (1 + .35 * e)) + (c ? 1 : -1) * (e - 1) * .00054 * rate); v += headOn[e] * D::headGain (e) * smooth (line, c, late); }
                    v = hi[c].high (lo2[c].low (lo[c].low (v * fair))); v += .28 * bump[c].low (v); v = colour (c, v); heard = juce::jmax (std::abs (v), heard * heardFall); const double air = now[D::noise] * .0075 * juce::jmin (1.0, heard * 60) * hiss[c].high (rnd.nextDouble() * 2 - 1); out[c] = v + air; comes[c] = backGain * v; put[c] = tape_.run (in[c] + comes[c]);
                }
            }
            else if (playing == D::reverse)
            {
                // Pieces as long as TIME, each played backwards while the next one is recorded. They begin with the sound, or, when the song plays, on its beats: so a bounce is what was heard.
                const bool sounds = std::abs (x[0][i]) > 1.0e-4f || std::abs (x[1][i]) > 1.0e-4f; if (sounds) { if (quiet > (int) time && quiet > (int) (.35 * rate) && ! songPlays()) { ph = 0; length = piece (i); } quiet = 0; } else if (quiet < (1 << 30)) ++quiet; if (length <= 0 || ph >= length) { ph = 0; length = piece (i); }
                const int F = juce::jmin (length / 3, (int) (.012 * rate)); const double edge = juce::jlimit (0.0, 1.0, juce::jmin (ph / (double) F, (length - ph) / (.004 * rate)));
                for (int c = 0; c < 2; ++c) { double r = edge * back (line, c, 2 * ph + 1); { auto& ring = backwards[c]; const int L = lateNow(); ring[(size_t) ringAt] = edge * back (line, c, 2 * ph + 1 + L); if (backLate > 0) r += (ring[(size_t) ((ringAt - L + (int) ring.size()) % (int) ring.size())] - r) * backLate; } const double late = c ? (time == std::floor (time) ? std::floor (time * 1.018) : time * 1.018) : time, e = g * (late == std::floor (late) ? (double) back (echo, c, (int) late) : smooth (echo, c, late)), z = lo2[c].low (r); out[c] = colour (c, (clear ? r : z) + lo[c].low (e)); put[c] = in[c]; echo.setSample (c, w0, (float) out[c]); } ++ph;
            }
            else if (playing == D::cloud)
            {
                double v[2]; const double melt = .885 * now[D::diffusion]; for (int c = 0; c < 2; ++c) { const double late = juce::jmax (4.0, time * (1 + .00042 * std::sin (ss::twoPi * (.31 + .07 * c) * t + c))); double q = colour (c, smooth (line, c, late)); const double z = lo2[c].low (q); out[c] = clear ? q : z; for (auto& mirror : mirrors[c]) q = mirror.run (q, melt); v[c] = hi[c].high (lo[c].low (q)); } for (int c = 0; c < 2; ++c) { comes[c] = g * (.86 * v[c] + .14 * v[1 - c]); put[c] = in[c] + comes[c]; }
            }
            else for (int c = 0; c < 2; ++c) { const double late = juce::jmax (4.0, time * (1 + .0022 * now[D::wobble] * std::sin (ss::twoPi * .8 * t + (c ? 1.9 : 0)))), v = colour (c, 1.1 * hi[c].high (lo2[c].low (lo[c].low (smooth (line, c, late))))); out[c] = v; comes[c] = g / 1.1 / pedalPow() * v; put[c] = pedal_.run (in[c] + comes[c]); }
            if (pitching != off || wantsPitch) { late (x[0][i], x[1][i], put, comes, soft); for (int c = 0; c < 2; ++c) y[c][i] = (float) (lift * out[c]); } else for (int c = 0; c < 2; ++c) { line.setSample (c, w0, (float) put[c]); y[c][i] = (float) (lift * out[c]); } ringAt = (ringAt + 1) % (int) roundAgain[0].size(); backLate = juce::jlimit (0.0, 1.0, backLate + (pitching != off ? glideBack : -glideBack)); w0 = (w0 + 1) % size; age = juce::jmin (age + 1, size);
        }
        g = toG; lift = toLift; songBeat += m * songBpm / (60.0 * rate);
    }
    // The line with PITCH on: off, on_, or going (switched off, and what was still on its way is written).
    enum { off, on_, going };
    int lateNow() const { return juce::jlimit (0, higher.lateness(), (int) (time * 0.985) - 64); }
    int over() const { return (int) (0.004 * rate); }
    double shaped (double v) const { static const Round tape_ (.40), pedal_ (.25); return playing == D::tape ? tape_.run (v) : playing == D::analog ? pedal_.run (v) : v; }
    void late (float l, float r, const double* put, const double* comes, double soft)
    {
        const int L = lateNow(), many = (int) roundAgain[0].size(); if (pitching == off) { pitching = on_; higher.reset(); lateOut = 0; for (auto& q : roundAgain) std::fill (q.begin(), q.end(), 0.0); } else if (pitching == on_ && ! pitchWanted) { pitching = going; wantsOff = L + over(); }
        double a = 0, b = 0; higher.run (l, r, pitching == going || lateOut == 0 ? 0 : steps, a, b);   // (it begins, and ends, with the sound as it is, and goes over from there)
        for (int c = 0; c < 2; ++c) roundAgain[c][(size_t) ringAt] = comes[c];
        if (lateOut >= L)   // (what is further back stands in the line already, as it was)
        {
            // Where it begins and ends, over 4 ms from and to the sound as it is. (A TIME shorter than it takes: what is pitched begins later than that, softly.)
            const auto rise = [this] (int k) { const double w = juce::jlimit (0.0, 1.0, (k + 1.0) / over()); return w * w * (3 - 2 * w); }; const double w = pitching == going ? 1 - rise (over() - (wantsOff - 1) - 1) : rise (lateOut - L); if (L < higher.lateness()) { const double v = rise (lateOut - higher.lateness()); a *= v; b *= v; } if (w < 1) { a = w * a + (1 - w) * higher.before (0, L); b = w * b + (1 - w) * higher.before (1, L); }
            const double in[2] { soft * into.run (a), soft * into.run (b) }; const int back_ = (ringAt - L + many) % many;
            for (int c = 0; c < 2; ++c) { const double from = playing == D::pingPong && c == 1 ? in[c] * (1 - across) : in[c], v = playing == D::reverse ? from : shaped (from + roundAgain[c][(size_t) back_]); line.setSample (c, (w0 - L + size) % size, (float) v); if (L < lastLate) for (int k = L + 1; k < lastLate; ++k) line.setSample (c, (w0 - k + size) % size, (float) v); }   // (TIME gets shorter than that: no hole)
        }
        lateOut = juce::jmin (lateOut + 1, 1 << 28);
        lastLate = L + 1;
        if (pitching == going) { if (wantsOff <= L) for (int c = 0; c < 2; ++c) line.setSample (c, w0, (float) put[c]); if (--wantsOff <= 0) pitching = off; }
    }
    PitchIn higher; std::vector<double> roundAgain[2], backwards[2]; int pitching = off, wantsOff = 0, ringAt = 0, lateOut = 0, lastLate = 0, steps = 0; double backLate = 0; bool pitchWanted = false;
    static double pedalPow() { static const double p = std::pow (1.83, .22); return p; }
    bool songPlays() const { return songOn; }
    int piece (int offset) const   // how long the next one is: to the next line of the song's own grid
    {
        const double P = juce::jmax (64.0, std::floor (time)); if (! songPlays()) return (int) P; const double each = juce::jmax (1.0e-6, juce::jmax (64.0, now[D::time] * 0.001 * rate) * songBpm / (60.0 * rate)), at = (songBeat + offset * songBpm / (60.0 * rate)) / each, off = at - std::round (at); return juce::jmax (64, juce::roundToInt ((1.0 - off) * P));
    }
public:
    void setSong (bool plays, double beat, double tempo) noexcept override { songOn = plays && tempo > 1.0; songBeat = beat; songBpm = songOn ? tempo : 120.0; }
private:
    // The Tape's spring is Sound Stitch's own Convolve, its first space. It is made when a Tape is there, never on the audio thread.
    void needBox()
    {
        const juce::ScopedLock hold (making); if (own != nullptr) return; own = std::make_unique<Convolve>(); auto e = ss::createEffect ("Convolve"); e->typeChosen (0); for (auto& q : e->params) if (q.name == "MIX") q.value = 1; for (size_t i = 0; i < e->params.size(); ++i) own->setKnob ((int) i, e->params[i].value); own->setMode (e->mode); own->setTree (e->toTree()); if (prepared) readyBox();
    }
    void readyBox() { own->setOffline (offline); own->prepare (rate); box.store (own.get(), std::memory_order_release); }
    juce::CriticalSection making; std::unique_ptr<Convolve> own; std::atomic<Convolve*> box { nullptr }; bool prepared = false; float springWas = 0;
    juce::AudioBuffer<float> line, echo, wet, send; D model; int size = 1, w0 = 0, age = 0, playing = 0; juce::int64 ticks = 0; double time = 1, g = 0, lift = 1, fair = 1, backGain = 0, headOn[3] {}, heard = 0, heardFall = 0; float duck = 1, toDuck = 1; double entry = 1, across = 0; bool fresh = true;
    ss::OnePole lo[2], lo2[2], hi[2], bump[2], hiss[2], still[2]; ss::Coarse fewer[2]; Dirt into, inside; std::vector<Mirror> mirrors[2]; juce::Random rnd { 3 }; double drift = 0, slow = 0, wow = 0, wowNext = 0, wowStep = 0;
    int ph = 0, length = 0, quiet = 1 << 30; bool songOn = false; double songBeat = 0, songBpm = 120;
};

// ---- Waveshaper: the curve, worked out four times as finely; Color: an EQ before it and the same one turned round after it; Clip and Output at the very end. A song from before 0.30.0 keeps the plain way it had, without any of that
// delay (its tree says so, StitchFace), until a shape is chosen ----
class Shaper96 final : public Across
{
    using W = ss::WaveshaperEffect;
public:
    Shaper96() : bend (2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true), clips (2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true) { like ("Waveshaper"); mode = W::drawn; bend.initProcessing ((size_t) hop); osLate = juce::roundToInt (bend.getLatencyInSamples()); }
    int latencyIn (int) const override { return before.load() ? 0 : 2 * osLate; }
    void setTree (const juce::ValueTree& t) override
    {
        W n; n.fromTree (t); const bool old = (bool) t.getProperty ("asIn29", false); float zeroN = n.nodes.empty() ? 0.0f : W::along (n.nodes, 0.0f), zeroF = n.from.empty() ? 0.0f : W::along (n.from, 0.0f);
        { const juce::SpinLock::ScopedLockType hold (lock); std::swap (curve.nodes, n.nodes); std::swap (curve.from, n.from); std::swap (curve.curve, n.curve); curve.kind = n.kind; nodesZero = zeroN; fromZero = zeroF; ++version; before.store (old); }   // (held for a moment only; what was there is freed here)
    }
    void process (juce::AudioBuffer<float>& b) override { const juce::SpinLock::ScopedLockType hold (lock); Across::process (b); }
private:
    int wanted() const override { return before.load (std::memory_order_relaxed) ? 1 : 0; }
    void readyAll() override { for (auto* o : { &bend, &clips }) o->initProcessing ((size_t) hop); for (int c = 0; c < 2; ++c) { dry[c].assign ((size_t) osLate + 1, 0.0f); tail[c].assign ((size_t) osLate + 1, 0.0f); } clear (0); clear (1); }
    void clear (int k) override { auto& s = sides[k]; for (auto* f : { &s.lows, &s.highs, &s.lowsBack, &s.highsBack, &s.steady }) f->reset(); s.level.prepare (rate); s.set = -1; s.clipOn = -1; if (k == 0) { bend.reset(); clips.reset(); for (int c = 0; c < 2; ++c) { std::fill (dry[c].begin(), dry[c].end(), 0.0f); std::fill (tail[c].begin(), tail[c].end(), 0.0f); steepAt[c] = 0; } at = 0; } }
    struct Side { Biquad lows, highs, lowsBack, highsBack, steady; Level level; int set = -1; float clipOn = -1, out = 1; std::array<float, 32> was {}; bool col = false, uneven = false; };
    // The curve with what stays the same worked out once (W::transfer).
    float bent (float v) const
    {
        const float a = now[0]; if (mode != W::drawn) return curve.transfer (v); const int kind = curve.kind; if (kind < 0 && curve.nodes.empty()) return curve.transfer (v);
        const float x = v * driven, y0 = curve.from.empty() ? v : W::along (curve.from, juce::jlimit (-1.0f, 1.0f, v)) - fromZero, y = kind < 0 ? W::along (curve.nodes, juce::jlimit (-1.0f, 1.0f, x)) - nodesZero : kind == W::bassShaper ? bass (x) : curve.curveAt (kind, x); return y0 + (y - y0) * a;
    }
    float bass (float x) const { const float q = std::abs (x), t = threshold; return q <= t ? x : t > 0.999f ? (x < 0 ? -1.0f : 1.0f) : (x < 0 ? -1.0f : 1.0f) * (t + (1 - t) * (1 - std::exp ((t - q) / (1 - t)))); }
    void settle (Side& s, bool fine)
    {
        bool same = s.set == version * 8 + mode; for (size_t i = 0; i < now.size(); ++i) same = same && juce::exactlyEqual (s.was[i], now[i]); if (same) { driven = s.was[31]; threshold = s.was[30]; lean = s.was[29]; off = s.was[28]; return; }
        s.set = version * 8 + mode; curve.mode = mode; for (size_t i = 0; i < now.size(); ++i) { curve.params[i].value = now[i]; s.was[i] = now[i]; } curve.params[W::colour].value = target[W::colour];
        driven = curve.driven(); threshold = ss::dbToGain (now[W::threshold]); lean = curve.named() && curve.kind == W::waveshaper ? 0.0f : (now[W::symmetry] - 0.5f) * 1.2f * 0.3f; off = 0; s.uneven = false; if (fine) { off = bent (lean); float most = 0; for (int i = 1; i <= 16; ++i) most = juce::jmax (most, std::abs (bent (lean + (float) i / 16.0f) + bent (lean - (float) i / 16.0f) - 2 * off)); s.uneven = most > 0.02f; }
        const bool col = curve.coloured(); if (col || s.col) { coefficients (s.lows, ss::colourLows (curve, 1, rate)); coefficients (s.lowsBack, ss::colourLows (curve, -1, rate)); coefficients (s.highs, ss::colourHighs (curve, 1, rate)); coefficients (s.highsBack, ss::colourHighs (curve, -1, rate)); } s.col = col; coefficients (s.steady, Biquad::make (Biquad::hp, 10, 0.70710678, 0, rate));
        s.was[31] = driven; s.was[30] = threshold; s.was[29] = lean; s.was[28] = off;
    }
    void run (int engine, const float* const* x, float* const* y, int m) override
    {
        const bool fine = engine == 0; auto& s = sides[engine]; settle (s, fine); float own[2][hop]; for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) y[c][i] = own[c][i] = x[c][i];
        if (s.col) for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) y[c][i] = s.highs.run (s.lows.run (y[c][i], c), c);
        if (fine)
        {
            for (int i = 0; i < m; ++i) { for (int c = 0; c < 2; ++c) { dry[c][(size_t) at] = own[c][i]; own[c][i] = dry[c][(size_t) ((at + 1) % (osLate + 1))]; } at = (at + 1) % (osLate + 1); }
            juce::dsp::AudioBlock<float> part (y, 2, (size_t) m); auto up = bend.processSamplesUp (part); const bool steep = curve.named() && curve.kind == W::hardCurve; for (int c = 0; c < 2; ++c)
            {
                auto* z = up.getChannelPointer ((size_t) c); const int n = (int) up.getNumSamples(); if (! steep) { for (int i = 0; i < n; ++i) z[i] = bent (z[i] + lean) - off; steepAt[c] = 0; continue; }
                float a = steepAt[c], fa = bent (a + lean); for (int i = 0; i < n; ++i) { const float v = z[i], h = 0.25f * (v - a), fv = bent (v + lean); z[i] = (fa + 4 * bent (a + h + lean) + 2 * bent (a + 2 * h + lean) + 4 * bent (a + 3 * h + lean) + fv) / 12.0f - off; a = v; fa = fv; } steepAt[c] = a;
            }
            bend.processSamplesDown (part);
        }
        else for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) y[c][i] = bent (y[c][i] + lean);
        if (s.col) for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) y[c][i] = s.lowsBack.run (s.highsBack.run (y[c][i], c), c);
        if (s.uneven) for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) y[c][i] = s.steady.run (y[c][i], c);
        const float mix = now[W::mixKnob]; for (int i = 0; i < m; ++i) { const float g = s.level.next (own[0][i], own[1][i], y[0][i], y[1][i], 0.8f); for (int c = 0; c < 2; ++c) y[c][i] = mix >= 0.999f ? y[c][i] * g : own[c][i] + (y[c][i] * g - own[c][i]) * mix; }
        // the very end: Clip keeps it under the ceiling, OUTPUT turns that down
        const int kind = juce::jlimit (0, 2, juce::roundToInt (target[W::clip])); const float toClip = kind > 0 ? 1.0f : 0.0f, toOut = now[W::output] < -0.01f ? ss::dbToGain (now[W::output]) : 1.0f; if (s.clipOn < 0) { s.clipOn = toClip; s.out = toOut; } if (kind > 0) clipKind = kind; const auto held = [this] (float v) { return clipKind == 1 ? curve.curveAt (W::analogClip, v) : juce::jlimit (-1.0f, 1.0f, v); };
        if (fine)
        {
            float cut[2][hop]; const bool work = toClip > 0 || s.clipOn > 0; for (int c = 0; c < 2; ++c) std::copy (y[c], y[c] + m, cut[c]);
            { float* const both[] { cut[0], cut[1] }; juce::dsp::AudioBlock<float> part (both, 2, (size_t) m); if (work) { auto up = clips.processSamplesUp (part); for (size_t c = 0; c < 2; ++c) { auto* z = up.getChannelPointer (c); for (size_t i = 0; i < up.getNumSamples(); ++i) z[i] = held (z[i]); } clips.processSamplesDown (part); } }
            for (int i = 0; i < m; ++i) { s.clipOn = juce::jlimit (0.0f, 1.0f, s.clipOn + (toClip > s.clipOn ? 0.002f : toClip < s.clipOn ? -0.002f : 0.0f)); for (int c = 0; c < 2; ++c) { tail[c][(size_t) tailAt] = y[c][i]; const float late = tail[c][(size_t) ((tailAt + 1) % (osLate + 1))]; y[c][i] = s.clipOn <= 0 ? late : late + (juce::jlimit (-1.0f, 1.0f, cut[c][i]) - late) * s.clipOn; } tailAt = (tailAt + 1) % (osLate + 1); }
        }
        else if (toClip > 0 || s.clipOn > 0) for (int i = 0; i < m; ++i) { s.clipOn = juce::jlimit (0.0f, 1.0f, s.clipOn + (toClip > s.clipOn ? 0.002f : toClip < s.clipOn ? -0.002f : 0.0f)); for (int c = 0; c < 2; ++c) y[c][i] += (held (y[c][i]) - y[c][i]) * s.clipOn; }
        if (toOut < 1 || s.out < 1) { const float step = (toOut - s.out) / (float) m; for (int i = 0; i < m; ++i) { s.out += step; y[0][i] *= s.out; y[1][i] *= s.out; } s.out = toOut; }
    }
    juce::dsp::Oversampling<float> bend, clips; int osLate = 0, at = 0, tailAt = 0, clipKind = 1, version = 0; std::vector<float> dry[2], tail[2]; float steepAt[2] {}; Side sides[2]; W curve; float nodesZero = 0, fromZero = 0, driven = 1, threshold = 1, lean = 0, off = 0; juce::SpinLock lock; std::atomic<bool> before { false };
};
