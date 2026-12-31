#pragma once
// (Included by LiveFx.cpp, in its namespace.) 0.32.0: the Delay's PITCH, block by block (Sound Stitch V20 has a whole sound at once, SoundStitch/Source/Effects.cpp, pitchedCopy). What goes into the echoes comes out so many
// semitones higher or lower and exactly as long: pieces of up to 70 ms, each laid where its wave goes on from the one before (the best match within 17 ms), read faster or slower. Every piece has a pitch of its own, that of the
// moment it is taken from: a new pitch, and a hit, begin a new piece right where they are, so an echo keeps the pitch it started with. It comes `late` samples after what went in; the Delay takes them off its first round.
class PitchIn
{
public:
    void prepare (double sr)
    {
        rate = sr; late = (int) (0.080 * sr) + 2 * points; size = juce::nextPowerOfTwo (3 * late + 4096); mask = size - 1; for (auto* r : { &side[0], &side[1], &mid }) r->assign ((size_t) size, 0.0f); semis.assign ((size_t) size, 0); mark.assign ((size_t) size, 0);
        if (table.empty()) { table.resize ((size_t) (points * steps + 2)); for (size_t i = 0; i < table.size(); ++i) { const double x = (double) i / steps, w = x < points ? 0.42 + 0.5 * std::cos (juce::MathConstants<double>::pi * x / points) + 0.08 * std::cos (2 * juce::MathConstants<double>::pi * x / points) : 0.0; table[i] = (float) (w * (x < 1.0e-9 ? 1.0 : std::sin (juce::MathConstants<double>::pi * x) / (juce::MathConstants<double>::pi * x))); } }
        fast = std::exp (-1 / (0.0015 * sr)); slow = std::exp (-1 / (0.060 * sr)); reset();
    }
    int lateness() const noexcept { return late; }
    double before (int c, int ago) const noexcept { return side[c][(size_t) ((n - 1 - ago) & mask)]; }   // as it went in
    void reset() noexcept
    {
        for (auto* r : { &side[0], &side[1], &mid }) std::fill (r->begin(), r->end(), 0.0f); std::fill (semis.begin(), semis.end(), (signed char) 0); std::fill (mark.begin(), mark.end(), (char) 0); n = 0; count = 0; next = 0; quick = calm = 0; lastMark = -1000000; lastSemis = 100;
    }
    // One sample in, one out: that of `late` samples ago.
    void run (double l, double r, int st, double& outL, double& outR) noexcept
    {
        const size_t at = (size_t) (n & mask); side[0][at] = (float) l; side[1][at] = (float) r; mid[at] = (float) (l + r); semis[at] = (signed char) st;
        // Where something begins: another pitch, or a hit (suddenly four times as loud as just before).
        const double e = juce::jmax (std::abs (l), std::abs (r)); quick = juce::jmax (e, quick * fast); const bool hit = quick > 0.003 && quick > 4.0 * calm && n - lastMark > (juce::int64) (0.045 * rate); calm = e + (calm - e) * slow; mark[at] = 0;
        if (st != lastSemis) { mark[at] = 1; lastSemis = st; lastMark = n; } else if (hit) { mark[(size_t) (juce::jmax ((juce::int64) 0, n - (juce::int64) (0.0015 * rate)) & mask)] = 1; lastMark = n; }   // (a hit is noticed a moment after it began)
        const juce::int64 o = n - late; ++n; outL = outR = 0; if (o < 0) return;
        if (mark[(size_t) (o & mask)] != 0 || count == 0) begin (o, true); else if (o >= next) begin (o, false);
        for (int k = 0; k < count; ++k)
        {
            auto& p = piece[k]; const double w = p.in <= 0 ? 1.0 : juce::jlimit (0.0, 1.0, (double) (o - p.from + 1) / p.in), v = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::pi * w); double a = 0, b = 0; read (p, o, a, b); if (k == 0) { outL = a; outR = b; } else { outL += (a - outL) * v; outR += (b - outR) * v; }
        }
        while (count > 1 && o - piece[1].from + 1 >= piece[1].in) { for (int k = 1; k < count; ++k) piece[k - 1] = piece[k]; --count; }   // (the one behind it is not heard any more)
    }
private:
    static constexpr int points = 10, steps = 512, most = 6; static inline std::vector<float> table;
    struct Piece { juce::int64 from = 0; double at = 0, ratio = 1; int in = 0; } piece[most]; int count = 0;
    double rate = 48000, fast = 0, slow = 0, quick = 0, calm = 0; int late = 0, size = 1, mask = 0, lastSemis = 100; juce::int64 n = 0, next = 0, lastMark = 0; std::vector<float> side[2], mid; std::vector<signed char> semis; std::vector<char> mark;
    float mono (juce::int64 i) const noexcept { return i < 0 ? 0.0f : mid[(size_t) (i & mask)]; }
    void read (const Piece& p, juce::int64 o, double& a, double& b) const noexcept
    {
        const double x = juce::jmin (p.at + (double) (o - p.from) * p.ratio, (double) (n - 2)); if (p.ratio == 1.0 && x == std::floor (x)) { const auto i = (juce::int64) x; if (i >= 0) { a = side[0][(size_t) (i & mask)]; b = side[1][(size_t) (i & mask)]; } return; }
        const double narrow = p.ratio > 0.93 ? 0.93 / p.ratio : 1.0, reach = points / narrow; const auto lo = juce::jmax ((juce::int64) std::ceil (x - reach), juce::jmax ((juce::int64) 0, n - size + 1)), hi = juce::jmin ((juce::int64) std::floor (x + reach), n - 1); float sa = 0, sb = 0; const double per = narrow * steps;
        for (auto i = lo; i <= hi; ++i) { const float w = table[(size_t) (std::abs (x - (double) i) * per)]; const auto q = (size_t) (i & mask); sa += w * side[0][q]; sb += w * side[1][q]; } a = sa * narrow; b = sb * narrow;
    }
    void begin (juce::int64 o, bool fresh) noexcept
    {
        const double ratio = std::pow (2.0, semis[(size_t) (o & mask)] / 12.0), much = rate / 48000.0; const int hop = juce::jmax (64, (int) (0.035 * juce::jlimit (0.42, 1.0, std::sqrt (ratio)) * rate)), out = juce::jmax (32, (int) (hop / ratio)), reach = (int) (0.017 * rate);
        // What begins soon must not be heard before its time: a piece that runs ahead stops short of it.
        juce::int64 edge = n + 1; for (juce::int64 i = o + 1, end = juce::jmin (n - 1, o + 2 * (juce::int64) hop + reach); i <= end; ++i) if (mark[(size_t) (i & mask)] != 0) { edge = i; break; }
        double at = (double) o; int in = fresh ? juce::jmax (1, (int) (0.0025 * rate)) : out;
        if (! fresh && count > 0)
        {
            const auto& was = piece[count - 1]; const double goesOn = was.at + (double) (o - was.from) * was.ratio; const auto top_ = [&] { const double long_ = juce::jmin ((double) (edge - o), 2.0 * out); return (juce::int64) ((double) edge - long_ * ratio) - 2; }(); const juce::int64 far = juce::jmin ((juce::int64) goesOn, n - 1 - hop);
            if (ratio == 1.0 && was.ratio == 1.0 && std::abs (goesOn - (double) o) < 1.0) at = goesOn;
            else
            {
                juce::int64 hi = juce::jmin (juce::jmin (o + reach, n - 1 - hop), edge <= n ? top_ : o + reach), lo = juce::jmin (o, hi) - reach; lo = juce::jmax (lo, juce::jmax ((juce::int64) 0, n - size + 2)); hi = juce::jmax (hi, lo);
                const int coarse = juce::jmax (1, juce::roundToInt (6 * much)), stride = juce::jmax (1, juce::roundToInt (4 * much)); const auto alike = [&] (juce::int64 q, int step) { double x = 0, e = 1.0e-9; for (int i = 0; i < hop; i += step) { const double u = mono (far + i), v = mono (q + i); x += u * v; e += v * v; } return x / std::sqrt (e); };
                auto best = juce::jlimit (lo, hi, o); double top = alike (best, coarse) * 1.02 + 1.0e-9; for (auto q = lo; q <= hi; q += stride) if (const double v = alike (q, coarse); v > top) { top = v; best = q; }
                auto fine = best; top = -1.0e30; for (auto q = juce::jmax (lo, best - stride); q <= juce::jmin (hi, best + stride); ++q) if (const double v = alike (q, juce::jmax (1, coarse / 3)); v > top) { top = v; fine = q; } at = (double) fine + (goesOn - (double) far) * (far == (juce::int64) goesOn ? 1.0 : 0.0);
            }
        }
        if (count == most) { for (int k = 1; k < count; ++k) piece[k - 1] = piece[k]; --count; } piece[count++] = { o, at, ratio, in }; next = o + out;
    }
};
