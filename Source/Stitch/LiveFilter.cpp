// Sound Stitch's Filters.cpp is compiled here (and nowhere else in Triad): the same types and small algorithms, with
// their memory kept from block to block.
#include "Filters.cpp"
#include "LiveParts.h"

namespace triad::live
{
using namespace ss::filters;
struct FilterBank::Memory
{
    double sr = 48000.0;
    int type = -1, kind = plain;
    bool fat = false;
    d f = 1000, r = 0, v = 0, k = 1;
    // what every type may need, for one side
    struct Side
    {
        explicit Side (size_t n) : l { Line (n), Line (n), Line (n), Line (n) } {}
        Slope s[3], fat; Ladder ladder; Svf svf[3]; One one[8], lo, hi, damp[4]; Allpass2 ap[64]; Line l[4]; std::array<d, 2> z {};
        d last = 0, turn = 0, ph = 1, held = 0; juce::Random random { 7 }; int stages = 0;
    };
    std::unique_ptr<Side> side[2];
    // the delays glide from sample to sample
    d late[4] {}, step[4] {}, lateTo[4] {};
    bool fresh = true;
    d inPeak = 0, outPeak = 0, forget = 0;
    d a0 = 0, a1 = 0, fb = 0, w = 0; int n = 1;
    void clear() { for (auto& s : side) s = std::make_unique<Side> ((size_t) (sr * 0.16) + 64); fresh = true; inPeak = outPeak = 0; }
    void wipe()   // (audio thread: the same without new memory)
    {
        for (auto& s : side)
        {
            for (auto& q : s->s) q = {}; s->fat = {}; s->ladder = {}; for (auto& q : s->svf) q = {}; for (auto& q : s->one) q = {}; s->lo = s->hi = {}; for (auto& q : s->damp) q = {}; for (auto& q : s->ap) q = {};
            for (auto& q : s->l) { std::fill (q.l.begin(), q.l.end(), 0.0f); q.w = 0; }
            s->z = {}; s->last = s->turn = s->held = 0; s->ph = 1; s->stages = 0; s->random.setSeed (7);
        }
        fresh = true;
    }
    d loop (Side& s, int which, d x) const { if (which & 1) x = s.lo.lp (x); if (which & 2) x -= s.hi.lp (x); return x; }
    void set (int samples)
    {
        const auto& t = types()[(size_t) type]; const d period = sr / f, damp = 200 * std::pow (60.0, 1 - v);
        for (auto& p : side)
        {
            auto& s = *p; const int ch = &p == &side[1] ? 1 : 0;
            s.lo.set (damp, sr); s.hi.set (60 * std::pow (30.0, v), sr);
            if (fat) s.fat.set (12, L, 110, 0, sr);
            switch (kind)
            {
                case plain: s.s[0].set (t.b, t.a, f, t.c == 1 ? cl (r + 0.12, 0, 1) : r, sr); break;
                case ladder: s.ladder.set (f, r, t.a, t.b, sr); break;
                case multi: { const bool same = t.a == t.b; s.s[0].set (t.c, t.a, same ? f / 1.7 : f, r, sr); s.s[1].set (t.c, t.b, same ? f * 1.7 : f, r, sr); const bool apart = (t.a == L || t.a == H || t.a == B) && (t.b == H || t.b == B) && ! same; a0 = apart ? juce::jmin (1.0, 2 - 2 * v) : 1 - v; a1 = apart ? juce::jmin (1.0, 2 * v) : v; break; }
                case tri: s.s[0].set (t.b, t.a / 100, f, r, sr); s.s[1].set (t.b, t.a / 10 % 10, f, r, sr); s.s[2].set (t.b, t.a % 10, f, r, sr); break;
                case comb: fb = t.a ? r * 0.9 : 0.5 + 0.485 * r; lateTo[0] = period - 1; break;
                case phaser: for (int i = 0; i < t.a; ++i) s.one[i].set (f, sr); fb = r * 0.92; lateTo[0] = period - 1; break;
                case shelf: s.svf[0].set (f, resQ (r * 0.6), sr); s.one[0].set (f, sr); a0 = std::pow (10.0, (v - 0.5) * 36 / 20) - 1; break;
                case ring: w = 2 * pi * f / sr; a0 = 1 + r * 12; a1 = std::tanh (a0); break;
                case (int) ss::filters::hold: break;
                case combs: { int i = 0; for (d q : { 1.0, 1.5, 2.0, 2.9 }) lateTo[i++] = juce::jmax (4.0, period / std::pow (q, v * 2)) - 1; fb = 0.4 + 0.57 * r; break; }
                case allpasses: for (int i = 0; i < 8; ++i) s.ap[i].set (f * std::pow (2.0, (i - 3.5) * v * 1.2), 0.5 + 6 * r, sr); break;
                case room: { const d base = cl (period * 6, sr * 0.004, sr * 0.09); int i = 0; for (d q : { 1.0, 1.137, 1.291, 1.478 }) { lateTo[i] = base * q; s.damp[i++].set (damp, sr); } fb = 0.45 + 0.5 * r; juce::ignoreUnused (ch); break; }
                case bassAdd: s.s[0].set (24, L, f, r * 0.7, sr); break;
                case formant:
                {
                    static const d vowel[3][5][3] { { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } },
                                                    { { 850, 1220, 2810 }, { 610, 2330, 2990 }, { 310, 2790, 3310 }, { 590, 920, 2710 }, { 370, 950, 2670 } },
                                                    { { 660, 1720, 2410 }, { 490, 1350, 1690 }, { 440, 1020, 2240 }, { 640, 1190, 2390 }, { 390, 1990, 2550 } } };
                    const d p_ = v * 3.999, tune = std::pow (f / 1000.0, 0.6); const int i = (int) p_;
                    for (int q = 0; q < 3; ++q) s.svf[q].set (mix (vowel[t.a][i][q], vowel[t.a][i + 1][q], p_ - i) * tune, 4 + 14 * r, sr); break;
                }
                case reject: { const d wide = std::pow (2.0, 0.15 + v * 2.5); s.s[0].set (24, L, f / wide, r * 0.7, sr); s.s[1].set (24, H, f * wide, r * 0.7, sr); break; }
                case dirtComb: s.svf[0].set (juce::jmin (damp * 1.5, sr * 0.4), 0.8, sr); fb = 0.6 + (t.a == 2 ? 0.75 : 0.5) * r; a0 = t.a == 2 ? 3.2 : 1.6; lateTo[0] = period - 1; break;
                case svfDirt: a0 = std::tan (pi * juce::jmin (f, sr * 0.45) / (sr * 2)); a1 = t.b == 3 ? 1.6 - 1.72 * r : t.b == 2 ? 1.5 - 1.53 * r : 1.42 - 1.36 * r; break;
                case djMixer: { const d p_ = std::log (f / 20) / std::log (1000.0); const bool low = p_ < 0.5; s.s[0].set (24, low ? L : H, low ? 20 * std::pow (1000.0, cl (p_ * 2 + 0.02, 0, 1)) : 20 * std::pow (1000.0, cl (p_ * 2 - 1, 0, 1)), 0.1 + r * 0.7, sr); n = std::abs (p_ - 0.5) < 0.015; break; }
                case diffuser: { const int want = diffuserStages ((float) v); for (int i = s.stages; i < want; ++i) s.ap[i] = {}; s.stages = want; s.ap[0].set (f, diffuserQ (r), sr); for (int i = 1; i < want; ++i) { s.ap[i].b0 = s.ap[0].b0; s.ap[i].b1 = s.ap[0].b1; } break; }
                case stringComb: for (int i = 0; i < 4; ++i) s.ap[i].set (juce::jmin (f * (3 + 9 * (1 - v)), sr * 0.4), 0.6, sr); s.one[0].set (juce::jmin (9000.0, sr * 0.4), sr); fb = 0.6 + 0.385 * r; lateTo[0] = juce::jmax (1.0, period - 2); break;
                case morph: s.svf[0].set (f, resQ (r), sr); break;
                case wideBand: { const d wide = std::pow (2.0, 0.1 + v * 3); s.s[1].set (12, H, f / wide, r * 0.8, sr); s.s[0].set (12, L, f * wide, r * 0.8, sr); break; }
                default: break;
            }
        }
        for (int i = 0; i < 4; ++i) { if (fresh) late[i] = lateTo[i]; step[i] = late[i] == lateTo[i] ? 0.0 : (lateTo[i] - late[i]) / juce::jmax (1, samples); }
        fresh = false;
    }
    d run (int ch, d x)
    {
        const auto& t = types()[(size_t) type]; auto& s = *side[ch];
        switch (kind)
        {
            case plain: return s.s[0].run (x);
            case ladder: return s.ladder.run (x);
            case multi: return a0 * s.s[0].run (x) + a1 * s.s[1].run (x);
            case tri: { const d y0 = s.s[0].run (x), y1 = s.s[1].run (x), y2 = s.s[2].run (x); return v < 0.5 ? mix (y0, y1, v * 2) : mix (y1, y2, v * 2 - 1); }
            case comb: { const d e = loop (s, t.b, s.l[0].at (late[0])); s.l[0].push (x + t.c * fb * e); return t.a ? 0.5 * (x + t.c * e) : (x + t.c * fb * e) * std::sqrt (1 - fb * fb * 0.8); }
            case phaser: { d y = x + t.c * fb * s.last; for (int i = 0; i < t.a; ++i) y = 2 * s.one[i].lp (y) - y; if (t.b == 7) { s.l[0].push (y); y = s.l[0].at (late[0]); } const d e = loop (s, t.b & 3, y); s.last = std::tanh (e); return 0.5 * (x + t.c * e); }
            case shelf: { if (t.b == 6) { const d l = s.one[0].lp (x); return x + a0 * (t.a == L ? l : x - l); } s.svf[0].tick (x); return x + a0 * s.svf[0].out (t.a); }
            case ring: { const d p = s.turn; s.turn += w; if (s.turn > 4 * pi) s.turn -= 4 * pi; d m = std::tanh (std::sin (p + 0.7) * a0) / a1; if (t.a == 2) m *= std::tanh (std::sin (p * 1.5 + 0.7) * a0) / a1; return x * m * 1.25; }
            case (int) ss::filters::hold: { s.ph += juce::jmin (1.0, f * 2 / sr); if (s.ph >= 1) { s.ph -= std::floor (s.ph) + r * 0.8 * (s.random.nextDouble() - 0.5); s.held = x; } return t.a > 0 ? s.held : x - s.held; }
            case combs: { d y = 0; for (int i = 0; i < 4; ++i) { const d e = x + fb * s.l[i].at (late[i]); s.l[i].push (e); y += e; } return y * 0.35 * std::sqrt (1 - fb * fb * 0.8); }
            case allpasses: { d y = x; for (int i = 0; i < 8; ++i) y = s.ap[i].run (y); return 0.5 * (x + y); }
            case room: { d y = 0; for (int i = 0; i < 4; ++i) { const d e = s.damp[i].lp (s.l[i].at (late[i] * (ch ? 1.021 : 1))); s.l[i].push (x + fb * e); y += e; } return x * 0.6 + y * 0.35; }
            case bassAdd: return x + std::tanh (s.s[0].run (x) * (0.5 + 2.5 * v));
            case formant: { d y = 0; const d g[] { 1.6, 1.1, 0.7 }; for (int q = 0; q < 3; ++q) { s.svf[q].tick (x); y += g[q] * s.svf[q].out (B); } return y * 1.5; }
            case reject: return s.s[0].run (x) + s.s[1].run (x);
            case dirtComb: { s.svf[0].tick (s.l[0].at (late[0])); const d e = std::tanh (a0 * (x + fb * s.svf[0].out (t.b))) / a0 * 1.15; s.l[0].push (e); return e; }
            case svfDirt:
            {
                d& ba = s.z[0]; d& lo = s.z[1]; d l = 0, b = 0, h = 0; const d g = a0; const int fl = t.b;
                for (int two = 0; two < 2; ++two)
                {
                    h = (x - lo - (a1 + g) * ba) / (1 + g * (g + a1));
                    const d v1 = g * h; b = ba + v1; ba = b + v1; const d v2 = g * b; l = lo + v2; lo = l + v2;
                    ba = fl == 1 ? (std::tanh (2.2 * ba + 0.18) - 0.178) / 2.1 : fl == 2 ? ba / (1 + 0.35 * std::abs (ba)) : fl == 3 ? std::tanh (1.3 * ba) / 1.25 : std::tanh (ba);
                    lo = cl (lo, -6, 6);
                }
                const d y = t.a == L ? l : (t.a == H ? h : b);
                return fl == 3 ? std::tanh (1.8 * y) / 1.3 : y;
            }
            case djMixer: { const d y = s.s[0].run (x); return n ? x : y; }
            case diffuser: for (int i = 0; i < s.stages; ++i) x = s.ap[i].run (x); return x;
            case stringComb: { d e = s.l[0].at (late[0]); for (int i = 0; i < 4; ++i) e = s.ap[i].run (e); e = s.one[0].lp (e); s.l[0].push (x + fb * e); return (x + fb * e) * 0.6; }
            case morph: { s.svf[0].tick (x); const d p = v * 3; const int i = juce::jmin (2, (int) p); const int os[] { L, B, H, N }; return mix (s.svf[0].out (os[i]), s.svf[0].out (os[i + 1]), p - i); }
            case wideBand: return s.s[0].run (s.s[1].run (x));
            default: return x;
        }
    }
};
FilterBank::FilterBank() : m (std::make_unique<Memory>()) {}
FilterBank::~FilterBank() = default;
void FilterBank::prepare (double sampleRate) { m->sr = sampleRate; m->forget = std::exp (-1.0 / (4.0 * sampleRate)); m->type = -1; m->clear(); }
void FilterBank::set (int type, float cutoff, float res, float drive, float shape, int samples)
{
    type = juce::jlimit (4, (int) types().size() - 1, type);
    if (type != m->type) { const bool first = m->type < 0; m->type = type; m->kind = types()[(size_t) type].kind; m->fat = types()[(size_t) type].shape == "FAT"; if (! first) m->wipe(); }
    m->f = cl (cutoff, 8, juce::jmin (20000.0, m->sr * 0.45)); m->r = cl (res, 0, 1); m->v = cl (shape, 0, 1); m->k = drive > 0.01f ? 1 + (d) drive * 7 : 0;
    m->set (samples);
}
void FilterBank::process (float* left, float* right, int samples)
{
    auto& q = *m; float* x[] { left, right }; const d norm = q.k > 0 ? std::tanh (q.k) : 1.0; const d room = q.kind == shelf ? 9.0 : 2.0; const bool fat = q.fat && q.v > 0.01;
    for (int i = 0; i < samples; ++i)
    {
        d y[2], in[2];
        for (int j = 0; j < 4; ++j) if (q.step[j] != 0.0) q.late[j] += q.step[j];
        for (int ch = 0; ch < 2; ++ch)
        {
            in[ch] = x[ch][i]; y[ch] = (float) q.run (ch, q.k > 0 ? (d) (float) (std::tanh (in[ch] * q.k) / norm) : in[ch]);
            if (fat) y[ch] += (float) (q.v * q.side[ch]->fat.run (in[ch]));
            if (! std::isfinite (y[ch])) { q.wipe(); y[ch] = 0; for (int j = 0; j < 4; ++j) { q.late[j] = q.lateTo[j]; q.step[j] = 0; } q.fresh = false; q.set (1); }
        }
        // never wildly louder than what went in (the loudest of the last few seconds)
        q.inPeak = juce::jmax (std::abs (in[0]), std::abs (in[1]), q.inPeak * q.forget); q.outPeak = juce::jmax (std::abs (y[0]), std::abs (y[1]), q.outPeak * q.forget);
        const d g = holdDown && q.outPeak > room * q.inPeak && q.outPeak > 1.0e-9 ? room * q.inPeak / q.outPeak : 1.0;
        left[i] = (float) (y[0] * g); right[i] = (float) (y[1] * g);
    }
    for (int j = 0; j < 4; ++j) if (q.step[j] != 0.0) { q.late[j] = q.lateTo[j]; q.step[j] = 0; }
}
}
