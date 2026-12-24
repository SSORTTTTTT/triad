#include "Verb.h"
#include <array>
#include <cmath>
#include <vector>
namespace ss::verb
{
namespace
{
using juce::jlimit; using juce::jmax; using juce::jmin; constexpr double twoPi = juce::MathConstants<double>::twoPi;
struct Line      // a delay line that can be read between two samples
{
    std::vector<float> d; int w = 0, mask = 0;
    void make (int need) { int n = 8; while (n < need + 8) n <<= 1; d.assign ((size_t) n, 0.0f); mask = n - 1; w = 0; }
    void put (float v) { d[(size_t) w] = v; w = (w + 1) & mask; }
    float at (int back) const { return d[(size_t) ((w - back) & mask)]; }                 // back 1: the last one put in
    float at (double back) const { const int i = (int) back; return between (i, (float) (back - i)); }
    float at (int back, float more) const { const int m = (int) std::floor (more); return between (back + m, more - (float) m); }
    float between (int i, float f) const
    {
        const float a = at (i - 1), b = at (i), c = at (i + 1), e = at (i + 2);
        const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.0f * c - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b - c); return ((c3 * f + c2) * f + c1) * f + b;
    }
};
struct Pole { float a = 0, z = 0; void lp (double hz, double sr) { a = (float) std::exp (-twoPi * jlimit (5.0, sr * 0.49, hz) / sr); } float low (float x) { z = x + (z - x) * a; return z; } float high (float x) { return x - low (x); } };
struct Allpass
{
    Line l; int len = 1; float g = 0.6f; double depth = 0, inc = 0, ph = 0; float off = 0, step = 0; int left = 0;
    void make (int n, float gain) { len = jmax (4, n); g = gain; l.make (len + 512); }
    float run (float x)
    {
        float b; if (depth > 0.0) { if (--left < 0) { left = 15; ph += inc * 16.0; if (ph > 1.0) ph -= 1.0; step = ((float) (depth * std::sin (twoPi * ph)) - off) / 16.0f; } off += step; b = l.at (len, off); } else b = l.at (len);
        const float v = x - g * b; l.put (v); return b + g * v;
    }
};
int near (double ms, double sr, int seed) { int n = jmax (8, (int) (ms * 0.001 * sr)) | 1; n += 2 * (seed % 5); for (;; n += 2) { bool prime = true; for (int k = 3; k * k <= n; k += 2) if (n % k == 0) { prime = false; break; } if (prime) return n; } }
double seconds (const Settings& s) { return s.freeze ? 60.0 : jlimit (0.05, 30.0, s.seconds); }
double loopMs (const Settings& s) { return jmax (12.0, s.preMs) + 40.0 + 260.0 * s.size; }

void lines (const juce::AudioBuffer<float>& in, juce::AudioBuffer<float>& wet, double sr, const Settings& s)
{
    constexpr int N = 16; const int n = in.getNumSamples(), chans = in.getNumChannels();
    // the lines' lengths: spread evenly in ratio, scaled by SIZE
    const double lo[] { 5.5, 19, 4.2 }, hi[] { 31, 83, 23 }, small[] { 0.35, 0.45, 0.55 }, large[] { 2.1, 2.0, 1.9 }; const int t = jlimit (0, 2, s.type); const double scale = small[t] * std::pow (large[t] / small[t], s.size);
    const double T = seconds (s), bright[] { 0.55, 0.42, 0.75 };
    std::array<Pole, N> damp, rumble; std::array<double, N> len {}, dep {}, inc {}, ph {}; std::array<float, N> g {}; double kept = 0;
    juce::Random rnd (77 + t);
    for (int k = 0; k < N; ++k)
    {
        const double ms = lo[t] * std::pow (hi[t] / lo[t], (k + 0.5 * rnd.nextDouble()) / (N - 0.5)) * scale; const int L = near (ms, sr, k); len[(size_t) k] = L;
        g[(size_t) k] = s.freeze ? 0.99995f : (float) std::pow (10.0, -3.0 * L / (T * sr)); kept += g[(size_t) k] * g[(size_t) k] / N;
        // the highs die sooner: at the damping's corner the line loses twice as much
        damp[(size_t) k].lp (s.freeze ? sr * 0.49 : jmin (sr * 0.45, jmax (900.0, s.highCut * (0.55 + bright[t]) * std::pow (0.9 + 30.0 / ms, 0.35))), sr); rumble[(size_t) k].lp (18.0, sr);
        dep[(size_t) k] = s.movement * s.movement * (0.0002 + 0.0011 * rnd.nextDouble()) * sr + s.movement * 0.00006 * sr; dep[(size_t) k] = jmin (dep[(size_t) k], len[(size_t) k] * 0.25); inc[(size_t) k] = (0.13 + 1.15 * rnd.nextDouble()) * (0.5 + s.movement) / sr; ph[(size_t) k] = rnd.nextDouble();
    }
    const float level = (float) (std::sqrt (jmax (1.0e-4, 1.0 - kept)) * 1.95);           // the same loudness for a short and a long decay
    // what comes first: the walls close by. Then the sound is spread by allpasses before it goes into the lines
    struct Tap { int at; float l, r; }; std::vector<Tap> taps; const int nt = t == 0 ? 14 : t == 1 ? 9 : 0; for (int k = 0; k < nt; ++k) { const double ms = (t == 0 ? 2.5 : 11.0) + (t == 0 ? 42.0 : 95.0) * std::pow ((k + rnd.nextDouble() * 0.6) / nt, 1.25) * (0.35 + 1.1 * s.size); const float a = (float) (std::pow (0.86, k) * (t == 0 ? 0.62 : 0.36) * (1.0 - 0.55 * s.diffusion)), pan = rnd.nextFloat(); const float sg = rnd.nextBool() ? 1.0f : -1.0f; taps.push_back ({ jmax (1, (int) (ms * 0.001 * sr)), a * sg * (0.35f + pan), a * sg * (1.35f - pan) }); }
    std::array<int, N> fixed {}; for (size_t k = 0; k < N; ++k) fixed[k] = (int) len[k]; const int stages = t == 2 ? 6 : 4; std::array<std::array<Allpass, 6>, 2> ap; const double apMs[] { 2.13, 3.51, 5.93, 8.77, 12.9, 17.3 }; for (int c = 0; c < 2; ++c) for (int k = 0; k < stages; ++k) ap[(size_t) c][(size_t) k].make (near (apMs[k] * (0.6 + 0.9 * s.size) * (t == 1 ? 1.5 : 1.0) * (c ? 1.07 : 1.0), sr, k + c), (float) (0.12 + 0.62 * s.diffusion));
    const int pre = jmax (1, (int) (s.preMs * 0.001 * sr)); std::array<Line, 2> before; for (auto& b : before) b.make (pre + (int) (0.35 * sr)); std::array<Pole, 2> hp1, hp2, lp1, lp2; for (int c = 0; c < 2; ++c) { hp1[(size_t) c].lp (s.lowCut, sr); hp2[(size_t) c].lp (s.lowCut, sr); lp1[(size_t) c].lp (s.highCut * 1.3, sr); lp2[(size_t) c].lp (s.highCut * 1.3, sr); }
    // (the lines' lengths move slowly: worked out every 32 samples and drawn straight in between)
    int longest = 0; for (auto q : fixed) longest = jmax (longest, q); int span = 1024; while (span < longest * 1.3 + 1100) span <<= 1; const int mask = span - 1; int w = 0; std::vector<float> mem ((size_t) (span * N), 0.0f);
    alignas (16) float dz[N] {}, rz[N] {}, vv[N] {}, da[N], gg[N]; const float ra = rumble[0].a; for (int k = 0; k < N; ++k) { da[k] = damp[(size_t) k].a; gg[k] = g[(size_t) k]; }
    std::array<float, N> off {}, step {}; const bool still = s.movement < 0.001; constexpr int every = 32; for (size_t k = 0; k < N; ++k) off[k] = still ? 0.0f : (float) (dep[k] * std::sin (twoPi * ph[k]));
    auto* wl = wet.getWritePointer (0); auto* wr = wet.getWritePointer (1);
    for (int i = 0; i < n; ++i)
    {
        float x[2]; for (int c = 0; c < 2; ++c) { const auto cc = (size_t) c; float q = in.getSample (jmin (c, chans - 1), i); q = hp2[cc].high (hp1[cc].high (q)); q = lp2[cc].low (lp1[cc].low (q)); before[cc].put (q); x[c] = before[cc].at (pre); }
        float el = 0, er = 0; for (auto& k : taps) { el += before[0].at (pre + k.at) * k.l; er += before[1].at (pre + k.at) * k.r; }
        for (int c = 0; c < 2; ++c) for (int k = 0; k < stages; ++k) x[c] = ap[(size_t) c][(size_t) k].run (x[c]);
        if (! still && i % every == 0) for (size_t k = 0; k < N; ++k) { ph[k] += inc[k] * every; if (ph[k] > 1.0) ph[k] -= 1.0; step[k] = ((float) (dep[k] * std::sin (twoPi * ph[k])) - off[k]) / (float) every; }
        // read: four samples round the place, then everything else for all sixteen lines at once
        alignas (16) float s0[N], s1[N], s2[N], s3[N], fr[N];
        if (still) for (int k = 0; k < N; ++k) s1[k] = mem[(size_t) (k * span + ((w - fixed[(size_t) k]) & mask))];
        else for (int k = 0; k < N; ++k)
        {
            const auto kk = (size_t) k; off[kk] += step[kk]; const float place = (float) fixed[kk] + off[kk]; const int back = (int) place; fr[k] = place - (float) back; const float* q = mem.data() + k * span;
            s0[k] = q[(w - back + 1) & mask]; s1[k] = q[(w - back) & mask]; s2[k] = q[(w - back - 1) & mask]; s3[k] = q[(w - back - 2) & mask];
        }
        if (! still) for (int k = 0; k < N; ++k) { const float c1 = 0.5f * (s2[k] - s0[k]), c2 = s0[k] - 2.5f * s1[k] + 2.0f * s2[k] - 0.5f * s3[k], c3 = 0.5f * (s3[k] - s0[k]) + 1.5f * (s1[k] - s2[k]); s1[k] = ((c3 * fr[k] + c2) * fr[k] + c1) * fr[k] + s1[k]; }
        for (int k = 0; k < N; ++k) { dz[k] = s1[k] + (dz[k] - s1[k]) * da[k]; rz[k] = dz[k] + (rz[k] - dz[k]) * ra; vv[k] = (dz[k] - rz[k]) * gg[k]; }
        float ol = 0, or_ = 0; for (int k = 0; k < N; k += 4) { ol += vv[k] - vv[k + 2]; or_ += vv[k + 1] - vv[k + 3]; }
        alignas (16) float t0[N], t1[N];
        for (int k = 0; k < 8; ++k) { t0[k] = vv[k] + vv[k + 8]; t0[k + 8] = vv[k] - vv[k + 8]; }
        for (int b = 0; b < N; b += 8) for (int k = 0; k < 4; ++k) { t1[b + k] = t0[b + k] + t0[b + k + 4]; t1[b + k + 4] = t0[b + k] - t0[b + k + 4]; }
        for (int b = 0; b < N; b += 4) { const float a0 = t1[b] + t1[b + 2], a1 = t1[b + 1] + t1[b + 3], a2 = t1[b] - t1[b + 2], a3 = t1[b + 1] - t1[b + 3]; t0[b] = a0 + a1; t0[b + 1] = a0 - a1; t0[b + 2] = a2 + a3; t0[b + 3] = a2 - a3; }
        for (int k = 0; k < N; ++k) mem[(size_t) (k * span + w)] = t0[k] * 0.25f + x[k & 1] * ((k & 4) ? -0.5f : 0.5f);
        w = (w + 1) & mask;
        wl[i] = ol * level * 0.71f + el; wr[i] = or_ * level * 0.71f + er;
    }
}

void loop (const juce::AudioBuffer<float>& in, juce::AudioBuffer<float>& wet, double sr, const Settings& s)
{
    constexpr int A = 9; const int n = in.getNumSamples(), chans = in.getNumChannels(); const int pre = jmax (8, (int) (jmax (12.0, s.preMs) * 0.001 * sr)); const double ms[A] { 5.3, 8.9, 13.7, 19.1, 27.7, 38.3, 52.9, 71.3, 97.1 }; const double scale = 0.16 + 1.25 * s.size * s.size + 0.30 * s.size;
    std::array<Line, 2> line; std::array<std::array<Allpass, A>, 2> ap; std::array<Pole, 2> dampL, dampH, hp, lp;
    for (int c = 0; c < 2; ++c)
    {
        const auto cc = (size_t) c; line[cc].make (pre + 16); hp[cc].lp (s.lowCut, sr); lp[cc].lp (s.highCut * 1.3, sr); dampL[cc].lp (jmin (sr * 0.45, jmax (1500.0, s.highCut * 1.6)), sr); dampH[cc].lp (25.0, sr);
        for (int k = 0; k < A; ++k) { auto& q = ap[cc][(size_t) k]; q.make (near (ms[k] * scale * (c ? 1.043 : 1.0), sr, k + 2 * c), (float) (0.30 + 0.42 * s.diffusion)); q.depth = jmin (q.len * 0.45, s.movement * s.movement * 0.0042 * sr * (0.4 + 0.09 * k) + s.movement * 0.0001 * sr); q.l.make (q.len + (int) q.depth + 64); q.inc = s.rate * (0.72 + 0.081 * k) / sr; q.ph = std::fmod (0.137 * k + 0.31 * c, 1.0); }
    }
    const float fb = (float) (0.97 * jlimit (0.0, 1.0, s.feedback)), level = (float) (std::sqrt (1.0 - 0.94 * fb * fb) * 1.75); float back[2] {};
    for (int i = 0; i < n; ++i)
    {
        float o[2]; for (int c = 0; c < 2; ++c) { const auto cc = (size_t) c; const float q = lp[cc].low (hp[cc].high (in.getSample (jmin (c, chans - 1), i))); line[cc].put (q + back[c]); o[c] = line[cc].at (pre); for (auto& a : ap[cc]) o[c] = a.run (o[c]); }
        for (int c = 0; c < 2; ++c) { const auto cc = (size_t) c; const float m = o[c] * 0.94f + o[1 - c] * 0.34f * (c ? -1.0f : 1.0f); back[c] = fb * dampH[cc].high (dampL[cc].low (m)); wet.setSample (c, i, o[c] * level); }
    }
}
}
double tail (const Settings& s)
{
    if (s.type == space) { const double fb = 0.97 * jlimit (0.0, 1.0, s.feedback), rounds = fb < 0.05 ? 1.0 : jlimit (1.0, 60.0, std::log (0.0012) / std::log (fb)); return jlimit (0.4, 11.0, loopMs (s) * 0.001 * (rounds + 1.0) + 0.2); }
    return jlimit (0.2, 11.0, s.preMs * 0.001 + 0.15 + (s.freeze ? 11.0 : s.seconds * 1.05));
}
void run (const juce::AudioBuffer<float>& in, juce::AudioBuffer<float>& wet, double sr, const Settings& s)
{
    juce::ScopedNoDenormals quiet;
    wet.setSize (2, in.getNumSamples(), false, false, true); wet.clear(); if (in.getNumSamples() == 0) return; if (s.type == space) loop (in, wet, sr, s); else lines (in, wet, sr, s);
    // the end: never a click where the ringing is cut off
    const int n = wet.getNumSamples(), f = jmin (n / 3, (int) ((s.freeze ? 1.2 : 0.25) * sr)); for (int c = 0; c < 2; ++c) wet.applyGainRamp (c, n - f, f, 1.0f, 0.0f);
}
}
