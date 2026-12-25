// Sound Stitch's Verb.cpp is compiled here (and nowhere else in Triad). The same sixteen lines (Room, Hall, Plate) and the
// same loop (Space), their memory kept from block to block; SIZE, PRE-DELAY and the rest may move: the delays glide.
#include "Verb.cpp"
#include "LiveParts.h"

namespace triad::live
{
using namespace ss::verb;
namespace
{
// how far a delay still is from where it should be; it gets there without a click, at most this fast
struct Bias
{
    float off = 0;
    void moved (int from, int to) { off += (float) (from - to); }
    void tick (int samples, double sr) { if (off == 0.0f) return; const float share = 1.0f - std::exp (-(float) samples / (float) (0.08 * sr)), most = 0.35f * (float) samples; off -= juce::jlimit (-most, most, off * share); if (std::abs (off) < 0.02f) off = 0; }
};
struct Gliding   // an allpass whose length and gain may move
{
    Line l; int len = 0, left = 0; float g = 0.6f, gTo = 0.6f, off = 0, step = 0, biasStep = 0, biasNow = 0; Bias bias; double depth = 0, inc = 0, ph = 0; double sr = 48000;
    void make (int most) { l.make (most + 1024); len = 0; left = 0; off = step = biasNow = biasStep = 0; bias = {}; depth = inc = ph = 0; }
    void set (int n, float gain) { n = jmax (4, n); if (len == 0) { len = n; g = gain; } else if (n != len) { bias.moved (len, n); biasNow += (float) (len - n); len = n; } gTo = gain; }
    float run (float x)
    {
        if (--left < 0)
        {
            left = 15;
            if (depth > 0.0 || off != 0.0f) { ph += inc * 16.0; if (ph > 1.0) ph -= 1.0; step = ((float) (depth * std::sin (twoPi * ph)) - off) / 16.0f; } else step = 0;
            if (bias.off != 0.0f || biasNow != 0.0f) { biasNow = bias.off; bias.tick (16, sr); biasStep = (bias.off - biasNow) / 16.0f; if (bias.off == 0.0f && biasStep == 0.0f) biasNow = 0; } else biasStep = 0;
        }
        if (g != gTo) { g += (gTo - g) * 0.004f; if (std::abs (g - gTo) < 1.0e-5f) g = gTo; }
        off += step; if (depth <= 0.0 && std::abs (off) < 1.0e-4f) off = 0;
        biasNow += biasStep; const float more = off + biasNow;
        const float b = more != 0.0f ? l.at (len, more) : l.at (len);
        const float v = x - g * b; l.put (v); return b + g * v;
    }
};
}
struct VerbTank::Memory
{
    static constexpr int N = 16, every = 32, A = 9;
    double sr = 48000; Settings s; bool fresh = true;
    // Room, Hall, Plate
    double r1[N] {}, r2[N] {}, r3[N] {}, r4[N] {}; struct Draw { double a; float pan, sign; } draws[14];
    std::array<Pole, N> damp, rumble; std::array<double, N> dep {}, inc {}, ph {}; std::array<int, N> fixed {}; std::array<Bias, N> bias; std::array<float, N> g {}, off {}, step {};
    struct Tap { int at = 1; float l = 0, r = 0, lTo = 0, rTo = 0; Bias bias; } taps[14]; int numTaps = 0, stages = 4, pre = 1; Bias preBias;
    float level = 0, levelTo = 0, fb = 0, back[2] {};
    std::array<std::array<Gliding, A>, 2> ap; std::array<Line, 2> before; std::array<Pole, 2> hp1, hp2, lp1, lp2, dampL, dampH;
    std::vector<float> mem; int span = 1024, w = 0, count = 0; float dz[N] {}, rz[N] {};

    void clear (const Settings& to)   // no new memory
    {
        std::fill (mem.begin(), mem.end(), 0.0f); for (auto& b : before) { std::fill (b.d.begin(), b.d.end(), 0.0f); b.w = 0; }
        for (auto& c : ap) for (auto& a : c) { std::fill (a.l.d.begin(), a.l.d.end(), 0.0f); a.l.w = 0; a.len = 0; a.left = 0; a.off = a.step = a.biasNow = a.biasStep = 0; a.bias = {}; a.depth = a.inc = a.ph = 0; a.sr = sr; }
        for (auto* q : { &hp1, &hp2, &lp1, &lp2, &dampL, &dampH }) for (auto& p : *q) p = {}; for (auto& p : damp) p = {}; for (auto& p : rumble) p = {};
        for (auto& b : bias) b = {}; for (auto& t : taps) t = {}; preBias = {}; w = count = 0; back[0] = back[1] = 0; std::fill (dz, dz + N, 0.0f); std::fill (rz, rz + N, 0.0f);
        const int t = jlimit (0, 2, to.type); juce::Random rnd (77 + t);
        for (int k = 0; k < N; ++k) { r1[k] = rnd.nextDouble(); r2[k] = rnd.nextDouble(); r3[k] = rnd.nextDouble(); r4[k] = rnd.nextDouble(); ph[(size_t) k] = r4[k]; }
        numTaps = t == 0 ? 14 : t == 1 ? 9 : 0; for (int k = 0; k < numTaps; ++k) { draws[k].a = rnd.nextDouble(); draws[k].pan = rnd.nextFloat(); draws[k].sign = rnd.nextBool() ? 1.0f : -1.0f; }
        fresh = true;
    }
    void put (const Settings& to)
    {
        if (fresh || to.type != s.type) { if (! fresh) clear (to); }
        s = to; if (s.type == space) putLoop(); else putLines();
        fresh = false;
    }
    void putLines()
    {
        const double lo[] { 5.5, 19, 4.2 }, hi[] { 31, 83, 23 }, small[] { 0.35, 0.45, 0.55 }, large[] { 2.1, 2.0, 1.9 }; const int t = jlimit (0, 2, s.type); const double scale = small[t] * std::pow (large[t] / small[t], s.size);
        const double T = seconds (s), bright[] { 0.55, 0.42, 0.75 }; double kept = 0;
        for (int k = 0; k < N; ++k)
        {
            const auto kk = (size_t) k; const double ms = lo[t] * std::pow (hi[t] / lo[t], (k + 0.5 * r1[k]) / (N - 0.5)) * scale; const int len = near (ms, sr, k);
            if (! fresh && len != fixed[kk]) { bias[kk].moved (fixed[kk], len); off[kk] += (float) (fixed[kk] - len); } fixed[kk] = len;
            g[kk] = s.freeze ? 0.99995f : (float) std::pow (10.0, -3.0 * len / (T * sr)); kept += g[kk] * g[kk] / N;
            damp[kk].lp (s.freeze ? sr * 0.49 : jmin (sr * 0.45, jmax (900.0, s.highCut * (0.55 + bright[t]) * std::pow (0.9 + 30.0 / ms, 0.35))), sr); rumble[kk].lp (18.0, sr);
            dep[kk] = s.movement * s.movement * (0.0002 + 0.0011 * r2[k]) * sr + s.movement * 0.00006 * sr; dep[kk] = jmin (dep[kk], (double) len * 0.25); inc[kk] = (0.13 + 1.15 * r3[k]) * (0.5 + s.movement) / sr;
            if (s.movement < 0.001) dep[kk] = 0;
            if (fresh) { off[kk] = (float) (dep[kk] * std::sin (twoPi * ph[kk])); step[kk] = 0; }
        }
        levelTo = (float) (std::sqrt (jmax (1.0e-4, 1.0 - kept)) * 1.95); if (fresh) level = levelTo;
        for (int k = 0; k < numTaps; ++k)
        {
            const double ms = (t == 0 ? 2.5 : 11.0) + (t == 0 ? 42.0 : 95.0) * std::pow ((k + draws[k].a * 0.6) / numTaps, 1.25) * (0.35 + 1.1 * s.size); const float a = (float) (std::pow (0.86, k) * (t == 0 ? 0.62 : 0.36) * (1.0 - 0.55 * s.diffusion)); const int at = jmax (1, (int) (ms * 0.001 * sr));
            auto& q = taps[k]; if (! fresh && at != q.at) q.bias.moved (q.at, at); q.at = at; q.lTo = a * draws[k].sign * (0.35f + draws[k].pan); q.rTo = a * draws[k].sign * (1.35f - draws[k].pan); if (fresh) { q.l = q.lTo; q.r = q.rTo; }
        }
        stages = t == 2 ? 6 : 4; const double apMs[] { 2.13, 3.51, 5.93, 8.77, 12.9, 17.3 }; for (int c = 0; c < 2; ++c) for (int k = 0; k < stages; ++k) ap[(size_t) c][(size_t) k].set (near (apMs[k] * (0.6 + 0.9 * s.size) * (t == 1 ? 1.5 : 1.0) * (c ? 1.07 : 1.0), sr, k + c), (float) (0.12 + 0.62 * s.diffusion));
        const int p = jmax (1, (int) (s.preMs * 0.001 * sr)); if (! fresh && p != pre) preBias.moved (pre, p); pre = p;
        for (int c = 0; c < 2; ++c) { const auto cc = (size_t) c; hp1[cc].lp (s.lowCut, sr); hp2[cc].lp (s.lowCut, sr); lp1[cc].lp (s.highCut * 1.3, sr); lp2[cc].lp (s.highCut * 1.3, sr); }
    }
    void putLoop()
    {
        const int p = jmax (8, (int) (jmax (12.0, s.preMs) * 0.001 * sr)); if (! fresh && p != pre) preBias.moved (pre, p); pre = p;
        const double ms[A] { 5.3, 8.9, 13.7, 19.1, 27.7, 38.3, 52.9, 71.3, 97.1 }; const double scale = 0.16 + 1.25 * s.size * s.size + 0.30 * s.size;
        for (int c = 0; c < 2; ++c)
        {
            const auto cc = (size_t) c; hp1[cc].lp (s.lowCut, sr); lp1[cc].lp (s.highCut * 1.3, sr); dampL[cc].lp (jmin (sr * 0.45, jmax (1500.0, s.highCut * 1.6)), sr); dampH[cc].lp (25.0, sr);
            for (int k = 0; k < A; ++k) { auto& q = ap[cc][(size_t) k]; q.set (near (ms[k] * scale * (c ? 1.043 : 1.0), sr, k + 2 * c), (float) (0.30 + 0.42 * s.diffusion)); q.depth = jmin (q.len * 0.45, s.movement * s.movement * 0.0042 * sr * (0.4 + 0.09 * k) + s.movement * 0.0001 * sr); q.inc = s.rate * (0.72 + 0.081 * k) / sr; if (fresh) q.ph = std::fmod (0.137 * k + 0.31 * c, 1.0); }
        }
        fb = (float) (0.97 * jlimit (0.0, 1.0, s.feedback)); levelTo = (float) (std::sqrt (1.0 - 0.94 * fb * fb) * 1.75); if (fresh) level = levelTo;
    }
    float preAt (size_t c, int more, float extra) const { const float b = preBias.off + extra; return b != 0.0f ? before[c].at (pre + more, b) : before[c].at (pre + more); }
    void lines (const float* const* in, float* const* out, int n)
    {
        const int mask = span - 1; const float ra = rumble[0].a; float da[N], gg[N]; for (int k = 0; k < N; ++k) { da[k] = damp[(size_t) k].a; gg[k] = g[(size_t) k]; }
        for (int i = 0; i < n; ++i)
        {
            float x[2];
            for (size_t c = 0; c < 2; ++c) { float q = in[c][i]; q = hp2[c].high (hp1[c].high (q)); q = lp2[c].low (lp1[c].low (q)); before[c].put (q); x[c] = preAt (c, 0, 0.0f); }
            float el = 0, er = 0; for (int k = 0; k < numTaps; ++k) { auto& t = taps[k]; el += preAt (0, t.at, t.bias.off) * t.l; er += preAt (1, t.at, t.bias.off) * t.r; }
            for (size_t c = 0; c < 2; ++c) for (int k = 0; k < stages; ++k) x[c] = ap[c][(size_t) k].run (x[c]);
            if (preBias.off != 0.0f) preBias.tick (1, sr);
            if (count == 0)
            {
                for (size_t k = 0; k < N; ++k)
                {
                    ph[k] += inc[k] * every; if (ph[k] > 1.0) ph[k] -= 1.0; bias[k].tick (every, sr);
                    step[k] = ((float) (dep[k] * std::sin (twoPi * ph[k])) + bias[k].off - off[k]) / (float) every;
                    if (dep[k] == 0.0 && bias[k].off == 0.0f && std::abs (off[k]) < 1.0e-3f) off[k] = step[k] = 0;
                }
                for (int k = 0; k < numTaps; ++k) { auto& t = taps[k]; t.bias.tick (every, sr); t.l += (t.lTo - t.l) * 0.1f; t.r += (t.rTo - t.r) * 0.1f; if (std::abs (t.l - t.lTo) < 1.0e-5f) t.l = t.lTo; if (std::abs (t.r - t.rTo) < 1.0e-5f) t.r = t.rTo; }
            }
            count = (count + 1) % every;
            float s0[N], s1[N], s2[N], s3[N], fr[N];
            for (int k = 0; k < N; ++k)
            {
                const auto kk = (size_t) k; off[kk] += step[kk]; const float place = (float) fixed[kk] + off[kk]; const int at = (int) place; fr[k] = place - (float) at; const float* q = mem.data() + k * span;
                s0[k] = q[(w - at + 1) & mask]; s1[k] = q[(w - at) & mask]; s2[k] = q[(w - at - 1) & mask]; s3[k] = q[(w - at - 2) & mask];
            }
            for (int k = 0; k < N; ++k) { const float c1 = 0.5f * (s2[k] - s0[k]), c2 = s0[k] - 2.5f * s1[k] + 2.0f * s2[k] - 0.5f * s3[k], c3 = 0.5f * (s3[k] - s0[k]) + 1.5f * (s1[k] - s2[k]); s1[k] = ((c3 * fr[k] + c2) * fr[k] + c1) * fr[k] + s1[k]; }
            float vv[N], t0[N], t1[N];
            for (int k = 0; k < N; ++k) { dz[k] = s1[k] + (dz[k] - s1[k]) * da[k]; rz[k] = dz[k] + (rz[k] - dz[k]) * ra; vv[k] = (dz[k] - rz[k]) * gg[k]; }
            float ol = 0, or_ = 0; for (int k = 0; k < N; k += 4) { ol += vv[k] - vv[k + 2]; or_ += vv[k + 1] - vv[k + 3]; }
            for (int k = 0; k < 8; ++k) { t0[k] = vv[k] + vv[k + 8]; t0[k + 8] = vv[k] - vv[k + 8]; }
            for (int b = 0; b < N; b += 8) for (int k = 0; k < 4; ++k) { t1[b + k] = t0[b + k] + t0[b + k + 4]; t1[b + k + 4] = t0[b + k] - t0[b + k + 4]; }
            for (int b = 0; b < N; b += 4) { const float a0 = t1[b] + t1[b + 2], a1 = t1[b + 1] + t1[b + 3], a2 = t1[b] - t1[b + 2], a3 = t1[b + 1] - t1[b + 3]; t0[b] = a0 + a1; t0[b + 1] = a0 - a1; t0[b + 2] = a2 + a3; t0[b + 3] = a2 - a3; }
            for (int k = 0; k < N; ++k) mem[(size_t) (k * span + w)] = t0[k] * 0.25f + x[k & 1] * ((k & 4) ? -0.5f : 0.5f);
            w = (w + 1) & mask;
            slide(); out[0][i] = ol * level * 0.71f + el; out[1][i] = or_ * level * 0.71f + er;
        }
    }
    void loop (const float* const* in, float* const* out, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            float o[2];
            for (size_t c = 0; c < 2; ++c) { const float q = lp1[c].low (hp1[c].high (in[c][i])); before[c].put (q + back[c]); o[c] = preAt (c, 0, 0.0f); for (auto& a : ap[c]) o[c] = a.run (o[c]); }
            if (preBias.off != 0.0f) preBias.tick (1, sr);
            slide();
            for (size_t c = 0; c < 2; ++c) { const float m = o[c] * 0.94f + o[1 - c] * 0.34f * (c ? -1.0f : 1.0f); back[c] = fb * dampH[c].high (dampL[c].low (m)); out[c][i] = o[c] * level; }
        }
    }
    void slide() { if (level != levelTo) { level += (levelTo - level) * 0.003f; if (std::abs (level - levelTo) < 1.0e-5f) level = levelTo; } }
};
VerbTank::VerbTank() : m (std::make_unique<Memory>()) {}
VerbTank::~VerbTank() = default;
static Settings settingsOf (const VerbSettings& v)
{
    Settings s; s.type = v.type; s.size = v.size; s.seconds = v.seconds; s.preMs = v.preMs; s.diffusion = v.diffusion; s.movement = v.movement; s.lowCut = v.lowCut; s.highCut = v.highCut; s.feedback = v.feedback; s.rate = v.rate; s.freeze = v.freeze; return s;
}
void VerbTank::prepare (double sampleRate, const VerbSettings& v)
{
    auto& q = *m; q.sr = sampleRate; q.span = 1024; while (q.span < sampleRate * 0.25 + 1100) q.span <<= 1; q.mem.assign ((size_t) (q.span * Memory::N), 0.0f);
    for (auto& b : q.before) b.make ((int) (sampleRate * 0.75)); for (auto& c : q.ap) for (auto& a : c) a.make ((int) (sampleRate * 0.22));
    const auto s = settingsOf (v); q.clear (s); q.put (s);
}
void VerbTank::set (const VerbSettings& v) { m->put (settingsOf (v)); }
void VerbTank::process (const float* a, const float* b, float* l, float* r, int n) { const float* in[] { a, b }; float* out[] { l, r }; if (m->s.type == space) m->loop (in, out, n); else m->lines (in, out, n); }
}
