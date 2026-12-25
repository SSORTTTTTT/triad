#include "Impulse.h"
#include <juce_dsp/juce_dsp.h>

namespace ss::impulse
{
namespace
{
using d = double; using Buf = juce::AudioBuffer<float>; using C = juce::dsp::Complex<float>;
constexpr d PI = 3.14159265358979323846, TAU = 2 * PI;
struct Rnd { juce::uint32 s; explicit Rnd (int seed) : s ((juce::uint32) seed * 2654435761u + 0x9e3779b9u) { for (int i = 0; i < 8; ++i) next(); } juce::uint32 next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } d u() { return next() / 4294967296.0; } d both() { return u() * 2 - 1; } d in (d a, d b) { return a + (b - a) * u(); } };
d mix (d a, d b, d t) { return a + (b - a) * t; } d lim (d v, d a = 0, d b = 1) { return v < a ? a : v > b ? b : v; } d smooth (d t) { t = lim (t); return t * t * (3 - 2 * t); }
int orderFor (int n) { int o = 1; while ((1 << o) < n) ++o; return o; }
struct Two { d b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; float run (float x) { const d y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float) y; } };
enum Kind { lp, hp, bp, bell, low, high };
Two two (Kind k, d f, d q, d gainDb, d sr)
{
    f = lim (f, 5, sr * .49); const d w = TAU * f / sr, cw = std::cos (w), al = std::sin (w) / (2 * q), A = std::pow (10.0, gainDb / 40); d b0 = 1, b1 = 0, b2 = 0, a0 = 1, a1 = 0, a2 = 0; const d s = 2 * std::sqrt (A) * al;
    switch (k)
    {
        case lp: b0 = b2 = (1 - cw) / 2; b1 = 1 - cw; a0 = 1 + al; a1 = -2 * cw; a2 = 1 - al; break;
        case hp: b0 = b2 = (1 + cw) / 2; b1 = -(1 + cw); a0 = 1 + al; a1 = -2 * cw; a2 = 1 - al; break;
        case bp: b0 = al; b1 = 0; b2 = -al; a0 = 1 + al; a1 = -2 * cw; a2 = 1 - al; break;
        case bell: b0 = 1 + al * A; b1 = -2 * cw; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * cw; a2 = 1 - al / A; break;
        case low: b0 = A * (A + 1 - (A - 1) * cw + s); b1 = 2 * A * (A - 1 - (A + 1) * cw); b2 = A * (A + 1 - (A - 1) * cw - s); a0 = A + 1 + (A - 1) * cw + s; a1 = -2 * (A - 1 + (A + 1) * cw); a2 = A + 1 + (A - 1) * cw - s; break;
        case high: b0 = A * (A + 1 + (A - 1) * cw + s); b1 = -2 * A * (A - 1 + (A + 1) * cw); b2 = A * (A + 1 + (A - 1) * cw - s); a0 = A + 1 - (A - 1) * cw + s; a1 = 2 * (A - 1 - (A + 1) * cw); a2 = A + 1 - (A - 1) * cw - s; break;
    }
    Two t; t.b0 = b0 / a0; t.b1 = b1 / a0; t.b2 = b2 / a0; t.a1 = a1 / a0; t.a2 = a2 / a0; return t;
}
void filter (Buf& b, Kind k, d f, d q, d gainDb, d sr) { for (int c = 0; c < b.getNumChannels(); ++c) { Two t = two (k, f, q, gainDb, sr); auto* x = b.getWritePointer (c); for (int i = 0; i < b.getNumSamples(); ++i) x[i] = t.run (x[i]); } }
Buf blank (d seconds, d sr) { Buf b (2, juce::jmax (256, (int) (seconds * sr))); b.clear(); return b; }
void put (Buf& to, const Buf& from, int at, float gl, float gr) { const int n = juce::jmin (from.getNumSamples(), to.getNumSamples() - at); if (n > 0 && at >= 0) { to.addFrom (0, at, from, 0, 0, n, gl); to.addFrom (1, at, from, 1, 0, n, gr); } }
void ping (float* x, int n, d pos, d g) { const int i = (int) pos; const d f = pos - i; if (i >= 0 && i + 1 < n) { x[i] += (float) (g * (1 - f)); x[i + 1] += (float) (g * f); } }

// ---- what the spaces are built from ---------------------------------------------------------------------------------
// A tail: noise in nine octaves, each dying away in its own time (t60 at 100 Hz, 1 kHz and 8 kHz) and as loud as `tilt` says. rise: how long it takes to come in.
// Below 200 Hz both sides are the same, so the bottom stays in the middle
struct Tail { d low = 1, mid = 1, top = .5, rise = .01, tilt = 0, width = 1, from = 0, bright = 14000, gain = 1; };
void tail (Buf& b, const Tail& q, int seed, d sr)
{
    const int n = b.getNumSamples(); std::vector<float> noise[2]; { Rnd r (seed); for (auto& v : noise) { v.resize ((size_t) n); for (auto& x : v) x = (float) (r.both() + r.both() + r.both()) * .6f; } }
    static const d at[] { 45, 90, 180, 360, 720, 1440, 2880, 5760, 11520 }; const int start = (int) (q.from * sr);
    for (d hz : at)
    {
        if (hz > sr * .46) break; const d u = std::log10 (hz / 100), t60 = u < 1 ? std::exp (mix (std::log (q.low), std::log (q.mid), lim (u))) : std::exp (mix (std::log (q.mid), std::log (q.top), (u - 1) / .9));
        const d g = q.gain * std::pow (10.0, q.tilt * std::log2 (hz / 1000) / 20) * (hz > q.bright ? std::pow (q.bright / hz, 2.0) : 1), same = hz < 200 ? 1 : hz < 400 ? .6 : 1 - q.width; const float a = (float) std::exp (-6.9078 / (juce::jmax (.004, t60) * sr)), up = (float) (1 - std::exp (-1 / juce::jmax (1.0, q.rise * sr)));
        for (int c = 0; c < 2; ++c)
        {
            Two f = two (bp, hz, 1.41, 0, sr); auto* x = b.getWritePointer (c); float e = (float) g, in = 0; const float s1 = c == 0 ? 0.0f : (float) same, s2 = c == 0 ? 1.0f : (float) std::sqrt (1 - same * same);
            for (int i = start; i < n; ++i) { const float v = f.run (noise[1][(size_t) (i - start)] * s1 * (c ? 0 : 1) + noise[0][(size_t) (i - start)] * (c ? s1 : s2) + (c ? noise[1][(size_t) (i - start)] * s2 : 0)); in += (1 - in) * up; x[i] += v * e * in; e *= a; if (e < 1.0e-6f) break; }
        }
    }
}
// The walls of a box-shaped room (metres): the first echoes, as if the sound came from a mirrored room behind each wall. keep: how much a wall gives back, low, middle and high
struct Walls { d x = 5, y = 4, z = 2.8, keepLow = .9, keepMid = .8, keepTop = .6, until = .09, gain = 1; };
void walls (Buf& b, const Walls& w, int seed, d sr)
{
    Rnd r (seed); const d S[3] { w.x * r.in (.28, .42), w.y * r.in (.30, .44), w.z * .45 }, M[3] { w.x * r.in (.60, .74), w.y * r.in (.56, .70), w.z * .52 }, L[3] { w.x, w.y, w.z }; const int n = b.getNumSamples(); constexpr d ear = .16;
    Buf low3 (2, n), mid3 (2, n), top3 (2, n); low3.clear(); mid3.clear(); top3.clear(); const d far0 = std::sqrt (std::pow (S[0] - M[0], 2) + std::pow (S[1] - M[1], 2) + std::pow (S[2] - M[2], 2)), reach = w.until * 343 + far0; int N[3]; for (int k = 0; k < 3; ++k) N[k] = juce::jmin (14, (int) std::ceil (reach / (2 * L[k])));
    for (int i = -N[0]; i <= N[0]; ++i) for (int j = -N[1]; j <= N[1]; ++j) for (int k = -N[2]; k <= N[2]; ++k) for (int p = 0; p < 8; ++p)
    {
        const int px = p & 1, py = (p >> 1) & 1, pz = (p >> 2) & 1, hits = std::abs (2 * i - px) + std::abs (2 * j - py) + std::abs (2 * k - pz); const d x = (px ? -S[0] : S[0]) + 2 * i * L[0] - M[0], y = (py ? -S[1] : S[1]) + 2 * j * L[1] - M[1], z = (pz ? -S[2] : S[2]) + 2 * k * L[2] - M[2], far_ = std::sqrt (x * x + y * y + z * z); if (far_ > reach) continue;
        const d rough = 1 + .10 * r.both(), sign = hits > 1 && r.u() < .35 ? -1 : 1;
        for (int c = 0; c < 2; ++c) { const d side = c ? ear : -ear, f = std::sqrt ((x - side) * (x - side) + y * y + z * z), t = (f - far0 + ear) / 343 * rough * sr, g = sign * far0 / juce::jmax (.3, f) * (1 - lim ((far_ - reach * .6) / (reach * .4)) * .8) * (1 + (c ? -1 : 1) * .35 * x / juce::jmax (.5, far_) * -1); ping (low3.getWritePointer (c), n, t, g * std::pow (w.keepLow, hits)); ping (mid3.getWritePointer (c), n, t, g * std::pow (w.keepMid, hits)); ping (top3.getWritePointer (c), n, t, g * std::pow (w.keepTop, hits)); }
    }
    const float a1 = (float) (1 - std::exp (-TAU * 500 / sr)), a2 = (float) (1 - std::exp (-TAU * juce::jmin (3000.0, sr * .4) / sr));
    for (int c = 0; c < 2; ++c) { auto* x = b.getWritePointer (c); const auto *l = low3.getReadPointer (c), *m = mid3.getReadPointer (c), *h = top3.getReadPointer (c); float zl = 0, zm = 0, zm2 = 0, zh = 0; for (int i = 0; i < n; ++i) { zl += (l[i] - zl) * a1; zm += (m[i] - zm) * a1; zm2 += (m[i] - zm2) * a2; zh += (h[i] - zh) * a2; x[i] += (float) w.gain * (zl + (zm2 - zm) + (h[i] - zh)); } }
}
// A ringing part: a decaying sine that starts at `at`
void tone (Buf& b, d hz, d t60, d gl, d gr, d at, d phase, d sr, d attack = 0)
{
    if (hz > sr * .47 || hz < 12) return; const int from = (int) (at * sr), n = b.getNumSamples(); if (from >= n) return; const d w = TAU * hz / sr, a = std::exp (-6.9078 / (t60 * sr)); d re = std::cos (phase), im = std::sin (phase); const d cr = a * std::cos (w), ci = a * std::sin (w); const int last = juce::jmin (n, from + (int) (t60 * 1.45 * sr)), fade = juce::jmax (1, (int) (attack * sr));
    auto *L = b.getWritePointer (0), *R = b.getWritePointer (1); const float l = (float) gl, r = (float) gr;
    for (int i = from; i < last; ++i) { const float v = (float) im * (i - from < fade ? (float) (i - from) / (float) fade : 1.0f); L[i] += v * l; R[i] += v * r; const d x = re * cr - im * ci; im = re * ci + im * cr; re = x; }
}
// Everything worked out per frequency: fill (channel, hz) gives the size and turn of every one; comes back as sound
template <class F> void perHz (Buf& b, d sr, F fill, d gain = 1)
{
    const int n = b.getNumSamples(), o = orderFor (n + 1), N = 1 << o; juce::dsp::FFT fft (o); std::vector<C> f ((size_t) N), t ((size_t) N);
    for (int c = 0; c < 2; ++c) { std::fill (f.begin(), f.end(), C {}); for (int k = 1; k < N / 2; ++k) { const std::complex<d> v = fill (c, (d) k * sr / N); f[(size_t) k] = C ((float) v.real(), (float) v.imag()); f[(size_t) (N - k)] = std::conj (f[(size_t) k]); } fft.perform (f.data(), t.data(), true); auto* x = b.getWritePointer (c); for (int i = 0; i < n; ++i) x[i] += (float) gain * t[(size_t) i].real(); }
}
Buf folded (const Buf& a, const Buf& b, int length)
{
    const int o = orderFor (a.getNumSamples() + b.getNumSamples()), N = 1 << o; juce::dsp::FFT fft (o); Buf out (2, length); out.clear();
    for (int c = 0; c < 2; ++c) { std::vector<C> x ((size_t) N), X ((size_t) N), y ((size_t) N), Y ((size_t) N); for (int i = 0; i < a.getNumSamples(); ++i) x[(size_t) i] = { a.getSample (c, i), 0 }; for (int i = 0; i < b.getNumSamples(); ++i) y[(size_t) i] = { b.getSample (c, i), 0 }; fft.perform (x.data(), X.data(), false); fft.perform (y.data(), Y.data(), false); for (int i = 0; i < N; ++i) X[(size_t) i] *= Y[(size_t) i]; fft.perform (X.data(), x.data(), true); for (int i = 0; i < juce::jmin (length, N); ++i) out.setSample (c, i, x[(size_t) i].real()); }
    return out;
}
void fadeEnd (Buf& b, d seconds, d sr) { const int n = juce::jmin (b.getNumSamples(), (int) (seconds * sr)); if (n > 1) b.applyGainRamp (b.getNumSamples() - n, n, 1, 0); }
void turnRound (Buf& b) { b.reverse (0, b.getNumSamples()); }

// ---- springs: a wave runs along the coil and back. Low notes are quicker than high ones, up to a limit where they almost stand still: that is the "boing" ----
struct Coil { d ms = 38, top = 4200, keep = .72, wet = 1; };
void coils (Buf& b, const std::vector<Coil>& cs, d blur, d highs, d sr, int seed)
{
    Rnd r (seed); struct One { d T, F, keep, g[2], ph; }; std::vector<One> all; for (auto& c : cs) { const d pan = r.in (.25, .75); all.push_back ({ c.ms * .001, c.top, c.keep, { c.wet * std::sqrt (1 - pan), c.wet * std::sqrt (pan) * (r.u() < 2 ? 1 : -1) }, r.u() * TAU }); }
    const d secs = b.getNumSamples() / sr;
    perHz (b, sr, [&] (int c, d f)
    {
        std::complex<d> sum {}; for (auto& s : all)
        {
            if (f > 19000) break; const d F = s.F * (c ? 1.012 : 1); if (f < F * .985)
            {
                const d x = f / F, way = s.T * F * std::asin (x), slow = s.T / std::sqrt (1 - x * x), fall = std::exp (-f / 9000) * s.keep * (1 - .34 * x * x * x), edge = (1 - .45 * x * x) * (1 - smooth ((x - .74) / .24)); d g = s.g[c] * edge; std::complex<d> turn = std::polar (1.0, -TAU * way), two_ = turn * turn; for (int k = 0; k < 60; ++k) { if ((2 * k + 1) * slow > secs * .92 || g * g < 1e-9) break; sum += g * turn * std::polar (1.0, blur * k * std::sin (f * .013 * (1 + s.ph * .1) + k * 1.7 + s.ph)); turn *= two_; g *= fall; }
            }
            if (highs > 0 && f > 300 && f < 14000) { const d way = s.T * .55 * (f + 1.1e-5 * f * f), slow = s.T * .55 * (1 + 2.2e-5 * f); d g = s.g[c] * highs * std::exp (-f / 6500); std::complex<d> turn = std::polar (1.0, -TAU * way), two_ = turn * turn; for (int k = 0; k < 24; ++k) { if ((2 * k + 1) * slow > secs * .92) break; sum += g * turn; turn *= two_; g *= s.keep * .82; } }
        }
        return sum * (f < 90 ? f / 90 : 1.0);
    });
}
// ---- a sheet of steel: the high notes run through it first, the low ones follow. After that it is thick at once, like no room is ----
void sheet (Buf& b, d thick, d w, d h, d keep, d until, d gain, d sr, int seed)
{
    Rnd r (seed); const d kap = .75 * thick, sx = w * .31, sy = h * .42, mx[2] { w * .73, w * .81 }, my[2] { h * .33, h * .71 }; struct Im { d far_, g; }; std::vector<Im> im[2];
    for (int c = 0; c < 2; ++c) for (int i = -4; i <= 4; ++i) for (int j = -4; j <= 4; ++j) for (int p = 0; p < 4; ++p) { const d x = ((p & 1) ? -sx : sx) + 2 * i * w - mx[c], y = ((p & 2) ? -sy : sy) + 2 * j * h - my[c], f = std::sqrt (x * x + y * y); const int hits = std::abs (2 * i - (p & 1)) + std::abs (2 * j - ((p >> 1) & 1)); if (f < 4.6 * std::sqrt (w * h)) im[c].push_back ({ f, (hits % 2 ? -1 : 1) * std::pow (keep, hits) / std::sqrt (.4 + f) }); }
    for (auto& v : im) std::sort (v.begin(), v.end(), [] (const Im& a, const Im& q) { return a.far_ < q.far_; });
    perHz (b, sr, [&] (int c, d f) { if (f > 19000) return std::complex<d> {}; const d k = std::sqrt (TAU * f / kap), cg = 2 * kap * k; std::complex<d> s {}; const d lossy = std::exp (-f / 16000); for (auto& q : im[c]) { const d t = q.far_ / cg; if (t > until) break; s += q.g * lossy * (1 - smooth ((t - until * .5) / (until * .5))) * std::polar (1.0, -k * q.far_);   /* (polar wants no minus as a size: on the Mac that is no number at all) */ } return s * (f < 45 ? f / 45 : 1.0); }, gain);
}
// ---- a loudspeaker in its box: how loud every frequency is. No longer than it has to be (all of its turn comes from its loudness) ----
void box (Buf& b, const std::vector<std::pair<d, d>>& curve, d ripple, d apart, int seed, d sr)
{
    const int o = 14, N = 1 << o; juce::dsp::FFT fft (o); const int n = b.getNumSamples();
    for (int c = 0; c < 2; ++c)
    {
        Rnd r (seed); d ph[9], wd[9]; for (int i = 0; i < 9; ++i) { ph[i] = r.u() * TAU + (c ? apart * r.both() : 0 * r.both()); wd[i] = r.in (3.0, 34.0); } std::vector<C> a ((size_t) N), q ((size_t) N);
        for (int k = 0; k <= N / 2; ++k)
        {
            const d hz = juce::jmax (10.0, (d) k * sr / N), u = std::log2 (hz); size_t i = 0; while (i + 1 < curve.size() && curve[i + 1].first < hz) ++i; d db = 0; if (hz <= curve.front().first) db = curve.front().second + (std::log2 (hz) - std::log2 (curve.front().first)) * 18; else if (i + 1 >= curve.size()) db = curve.back().second - (u - std::log2 (curve.back().first)) * 30; else { const d f = (u - std::log2 (curve[i].first)) / (std::log2 (curve[i + 1].first) - std::log2 (curve[i].first)); db = mix (curve[i].second, curve[i + 1].second, .5 - .5 * std::cos (PI * f)); }
            d w = 0; for (int m = 0; m < 9; ++m) w += std::sin (u * wd[m] + ph[m]); db += w / 3 * ripple * lim ((u - 8.5) / 3); a[(size_t) k] = { (float) (juce::jmax (-90.0, db) * .1151293), 0 }; if (k > 0 && k < N / 2) a[(size_t) (N - k)] = a[(size_t) k];
        }
        fft.perform (a.data(), q.data(), true); for (int k = 1; k < N / 2; ++k) { q[(size_t) k] *= 2.0f; q[(size_t) (N - k)] = {}; } for (auto& v : q) v = { v.real(), 0 }; fft.perform (q.data(), a.data(), false); for (auto& v : a) v = std::polar (std::exp (v.real()), v.imag()); fft.perform (a.data(), q.data(), true); auto* x = b.getWritePointer (c); for (int i = 0; i < juce::jmin (n, N); ++i) x[i] += q[(size_t) i].real();
    }
}
// a bell of any kind: what notes it has, how loud, how long
struct Part { d ratio, gain, t60; };
void struck (Buf& b, d base, const std::vector<Part>& parts, d beat, d sr, int seed, d at = 0, d g = 1, d pan = 0) { Rnd r (seed); for (auto& p : parts) for (int q = 0; q < 2; ++q) { const d f = base * p.ratio * (q ? 1 + beat * r.in (.4, 1.2) : 1), side = lim (.5 + .5 * pan + (q ? .22 : -.22) * (r.u() < .5 ? 1 : -1)); tone (b, f, p.t60 * r.in (.9, 1.1), g * p.gain * std::sqrt (1 - side), g * p.gain * std::sqrt (side), at, r.u() * TAU, sr); } }
// many small things ringing at once: a sheet, a drum, glass
void crowd (Buf& b, int many, d from, d to, d t60low, d t60top, d gain, d tilt, d spread, d sr, int seed, d power = 1) { Rnd r (seed); for (int i = 0; i < many; ++i) { const d u = std::pow (r.u(), power), f = from * std::pow (to / from, u), t = std::exp (mix (std::log (t60low), std::log (t60top), std::log (f / from) / std::log (to / from))) * r.in (.6, 1.3), g = gain * std::pow (10.0, tilt * std::log2 (f / from) / 20) * r.in (.3, 1) / std::sqrt ((d) many) * 3, side = r.u(); tone (b, f, t, g * std::sqrt (1 - side), g * std::sqrt (side), spread * r.u() * r.u(), r.u() * TAU, sr); } }

const std::vector<Info> springs { { "Amp Spring", 2.2f }, { "Two Springs", 2.8f }, { "Long Spring", 4.0f }, { "Short Spring", 1.2f }, { "Loose Coil", 3.2f }, { "Drip", 1.8f }, { "Dub Tank", 4.5f }, { "Dark Spring", 2.6f } };
const std::vector<Info> rooms { { "Quiet Pool", 3.4f }, { "Small Room", .55f }, { "Wood Room", .9f }, { "Tiled Bathroom", 1.3f }, { "Closet", .25f }, { "Studio", .7f }, { "Garage", 1.4f }, { "Empty Club", 1.9f }, { "Stairwell", 2.6f }, { "Tunnel", 3.6f }, { "Chapel", 3.0f }, { "Big Hall", 3.2f }, { "Cathedral", 7.0f }, { "Hangar", 5.0f } };
const std::vector<Info> plates { { "Silver Plate", 2.4f }, { "Dark Plate", 2.8f }, { "Bright Plate", 2.0f }, { "Tight Plate", .8f }, { "Gold Foil", 1.4f }, { "Big Sheet", 4.5f }, { "Thunder Sheet", 3.5f }, { "Slow Plate", 3.8f } };
const std::vector<Info> metals { { "Singing Bowl", 6.0f }, { "Gong", 6.0f }, { "Steel Pipe", 2.0f }, { "Church Bell", 5.5f }, { "Wind Chimes", 5.0f }, { "Oil Drum", 1.6f }, { "Cymbal", 3.5f }, { "Saw Blade", 2.6f }, { "Tin Can", .5f }, { "Iron Gate", 2.4f } };
const std::vector<Info> boxes { { "Four Speakers", .16f }, { "Small Amp", .12f }, { "Bass Cabinet", .2f }, { "Club Stack", .45f }, { "Old Radio", .08f }, { "Telephone", .06f }, { "Megaphone", .18f }, { "Toy Speaker", .07f }, { "Car Trunk", .3f }, { "Next Door", .6f } };
const std::vector<Info> strange { { "Kaleidoscope", 4.0f }, { "Backwards", 1.6f }, { "Broken Glass", 2.4f }, { "Chains in a Tunnel", 4.5f }, { "Needle and Dust", 2.0f }, { "Breathing", 4.0f }, { "Steel Sweep", 1.8f }, { "Under Water", 3.0f }, { "Swarm", 3.5f }, { "Choir in the Wall", 5.0f }, { "Stutter", 1.7f }, { "Rain on Tin", 3.0f }, { "Falling", 3.5f }, { "Black Hole", 8.0f } };

Buf aRoom (int i, d sr)
{
    struct Q { Walls w; Tail t; d body; }; static const Q q[]   // the walls, then what is left when nothing can be told apart any more
    {
        { { 13, 9, 5, .97, .95, .86, .10, .8 }, { 2.6, 3.2, 1.5, .030, -1.0, 1, .012, 9000, .10 }, 0 },     // Quiet Pool
        { { 3.6, 3.0, 2.5, .84, .76, .60, .05, 1 }, { .40, .42, .26, .006, -1, .9, .004, 9000, .13 }, 0 },     // Small Room
        { { 5.6, 4.2, 2.9, .80, .84, .58, .07, 1 }, { .55, .80, .38, .008, -1, .9, .006, 6500, .12 }, 0 },     // Wood Room
        { { 2.9, 2.2, 2.6, .92, .93, .88, .05, 1 }, { .9, 1.25, .75, .004, .8, .9, .003, 13000, .15 }, 0 },    // Tiled Bathroom
        { { 1.3, 1.0, 2.2, .72, .48, .22, .03, 1 }, { .20, .13, .06, .002, -3, .7, .002, 3000, .16 }, 0 },     // Closet
        { { 8.0, 6.0, 3.6, .78, .74, .62, .08, 1 }, { .55, .62, .42, .010, -.4, 1, .008, 11000, .10 }, 0 },    // Studio
        { { 6.4, 5.6, 2.6, .94, .88, .70, .08, 1 }, { 1.4, 1.15, .55, .008, -.8, .9, .006, 7000, .13 }, 0 },   // Garage
        { { 24, 16, 5, .92, .84, .66, .12, .9 }, { 2.1, 1.6, .75, .022, -1, 1, .014, 7500, .09 }, 0 },        // Empty Club
        { { 3.2, 5.0, 17, .95, .93, .82, .14, .9 }, { 2.2, 2.5, 1.2, .020, -.4, .95, .010, 9000, .09 }, 0 },   // Stairwell
        { { 4.6, 80, 4.2, .97, .94, .78, .16, .9 }, { 4.2, 3.2, 1.1, .040, -1.6, .9, .016, 5500, .09 }, 0 },   // Tunnel
        { { 18, 10, 9, .94, .92, .78, .12, .7 }, { 2.9, 2.9, 1.3, .035, -.8, 1, .018, 8500, .10 }, 0 },       // Chapel
        { { 38, 24, 14, .94, .91, .74, .14, .6 }, { 3.2, 2.8, 1.2, .060, -.8, 1, .022, 8000, .10 }, 0 },      // Big Hall
        { { 70, 28, 26, .97, .94, .72, .18, .5 }, { 7.6, 6.2, 1.9, .110, -1.2, 1, .030, 6000, .10 }, 0 },     // Cathedral
        { { 60, 45, 12, .97, .90, .62, .18, .7 }, { 5.8, 3.9, 1.0, .080, -1.8, 1, .024, 5000, .10 }, 0 },     // Hangar
    };
    auto b = blank (rooms[(size_t) i].seconds * 1.15, sr); walls (b, q[i].w, 40 + i, sr); auto t = q[i].t; t.gain *= 1.4; tail (b, t, 140 + i, sr);
    if (i == 0) for (int k = 0; k < 2; ++k) filter (b, bell, k ? 640 : 1500, 1.1, k ? 1.5 : 2.0, sr);                                                                   // the water gives the middle a shine
    if (i == 9) for (d at = .47; at < 1.6; at += .47) { Buf e = blank (.5, sr); tail (e, { .3, .28, .1, .012, -2, 1, 0, 2500, .05 * std::exp (-at) }, 900 + (int) (at * 10), sr); put (b, e, (int) (at * sr), 1, 1); }   // the far end answers
    filter (b, hp, i == 4 ? 60 : 95, .6, 0, sr); return b;
}
Buf aSpring (int i, d sr)
{
    auto b = blank (springs[(size_t) i].seconds, sr);
    switch (i)
    {
        case 0: coils (b, { { 33, 4300, .74, 1 }, { 41, 3900, .72, .9 } }, .35, .18, sr, 1); break;
        case 1: coils (b, { { 37, 4700, .78, 1 }, { 46.5, 4200, .78, 1 } }, .30, .12, sr, 2); break;
        case 2: coils (b, { { 58, 4100, .82, 1 }, { 67, 3700, .82, .9 }, { 74, 3400, .80, .6 } }, .40, .10, sr, 3); break;
        case 3: coils (b, { { 19, 5200, .66, 1 }, { 24, 4700, .66, .8 } }, .25, .20, sr, 4); break;
        case 4: coils (b, { { 71, 2300, .80, 1 }, { 88, 1900, .78, .8 } }, .85, .05, sr, 5); filter (b, bell, 1800, 1.2, 4, sr); break;
        case 5: coils (b, { { 29, 2600, .62, 1 }, { 34, 3100, .60, .9 } }, .06, 0, sr, 6); filter (b, bell, 2300, .9, 7, sr); break;
        case 6: coils (b, { { 42, 3300, .87, 1 }, { 51, 3000, .87, .9 }, { 63, 2700, .86, .8 } }, .55, .06, sr, 7); filter (b, bell, 420, .8, 3, sr); break;
        default: coils (b, { { 45, 2700, .80, 1 }, { 54, 2400, .80, .9 } }, .45, 0, sr, 8); filter (b, lp, 2100, .6, 0, sr); break;
    }
    filter (b, hp, 110, .7, 0, sr); return b;
}
Buf aPlate (int i, d sr)
{
    struct Q { d thick, w, h, keep, until, dir; Tail t; }; static const Q q[]
    {
        { 1.0, 2.0, 1.0, .90, .12, .9, { 3.0, 2.3, 1.1, .010, .6, 1, .004, 12000, .12 } }, { 1.3, 2.2, 1.1, .88, .12, .7, { 3.8, 2.4, .60, .014, -1.6, 1, .005, 5000, .13 } },
        { .8, 1.8, .9, .92, .12, 1, { 1.9, 1.9, 1.5, .007, 1.8, 1, .003, 16000, .10 } }, { 1.1, 1.2, .7, .80, .07, 1, { .75, .7, .45, .004, .6, 1, .003, 12000, .13 } },
        { .35, .32, .28, .84, .10, 1.2, { 1.2, 1.3, .9, .005, 1.2, 1, .002, 14000, .10 } }, { 2.6, 4.2, 2.2, .93, .16, .9, { 5.6, 4.2, 1.5, .030, -.6, 1, .008, 8000, .10 } },
        { .5, 1.6, 1.2, .95, .30, 1.3, { 3.4, 2.4, .9, .080, -2.2, 1, .010, 6000, .13 } }, { 1.6, 3.0, 1.6, .92, .14, .4, { 4.0, 3.4, 1.4, .260, -.4, 1, .004, 9000, .14 } }
    };
    auto b = blank (plates[(size_t) i].seconds * 1.1, sr); sheet (b, q[i].thick, q[i].w, q[i].h, q[i].keep, q[i].until, .8 * q[i].dir, sr, 60 + i); auto t = q[i].t; t.gain *= 1.5; tail (b, t, 160 + i, sr);
    if (i == 6) { Rnd r (66); const int n = b.getNumSamples(); d ph = 0, now = 1, to = 1; for (int s = 0; s < n; ++s) { if (s % juce::jmax (1, (int) (sr * .05)) == 0) to = r.in (.25, 1.5); now += (to - now) * 40 / sr; ph += TAU * 9 / sr; const float g = (float) (now * (1 + .25 * std::sin (ph + 3 * std::sin (ph * .23)))); b.getWritePointer (0)[s] *= g; b.getWritePointer (1)[s] *= (float) (1.6 - .6 * g); } filter (b, low, 300, .7, 5, sr); }   // shaken by hand
    filter (b, hp, 55, .6, 0, sr); return b;
}
Buf aMetal (int i, d sr)
{
    auto b = blank (metals[(size_t) i].seconds, sr);
    switch (i)
    {
        case 0: struck (b, 262, { { 1, 1, 6.5 }, { 2.71, .7, 4.6 }, { 5.18, .42, 2.8 }, { 8.28, .22, 1.6 }, { 11.9, .10, .9 } }, .0035, sr, 1); break;
        case 1: crowd (b, 210, 95, 6500, 6.0, 1.0, 1, -1.8, .10, sr, 2, .8); { Rnd r (22); for (int k = 0; k < 120; ++k) { const d f = 900 * std::pow (6.0, r.u()), s = r.u(); tone (b, f, r.in (.7, 1.8), .05 * std::sqrt (1 - s), .05 * std::sqrt (s), r.in (0, .12), r.u() * TAU, sr, r.in (.15, .55)); } } struck (b, 98, { { 1, .8, 6 }, { 1.52, .7, 5.5 }, { 2.03, .5, 5 }, { 2.76, .4, 4 } }, .004, sr, 23); break;
        case 2: struck (b, 236, { { 1, .9, 1.7 }, { 2.756, .9, 1.4 }, { 5.404, .7, 1.0 }, { 8.933, .5, .7 }, { 13.34, .3, .45 }, { 18.6, .2, .3 } }, .002, sr, 3); for (int k = 1; k < 26; ++k) tone (b, 143.0 * (2 * k - 1), 1.1 / std::sqrt ((d) k), .30 / k, .30 / k * (k % 2 ? 1 : -1), 0, k, sr); break;
        case 3: struck (b, 329.6, { { .5, .75, 6.5 }, { 1, .9, 4.8 }, { 1.2, .85, 3.9 }, { 1.5, .5, 2.8 }, { 2, 1, 2.6 }, { 2.51, .45, 1.6 }, { 2.66, .4, 1.4 }, { 3.01, .45, 1.2 }, { 4.17, .32, .8 }, { 5.43, .22, .6 }, { 6.79, .15, .45 } }, .0012, sr, 4); break;
        case 4: { Rnd r (5); static const d notes[] { 523.3, 587.3, 698.5, 784, 880, 1046.5, 1174.7 }; d at = 0; for (int k = 0; k < 26 && at < 3.4; ++k) { const d f = notes[r.next() % 7] * r.in (.998, 1.002); struck (b, f, { { 1, 1, 2.4 }, { 2.756, .5, 1.4 }, { 5.404, .25, .7 } }, .001, sr, 50 + k, at, .8 * std::exp (-at * .55) * r.in (.35, 1), r.both()); at += r.in (.015, .11 + at * .12); } break; }
        case 5: crowd (b, 150, 78, 3600, 1.5, .28, 1, -2.4, .004, sr, 6, 1.0); struck (b, 71, { { 1, .8, 1.1 }, { 1.62, .7, .9 }, { 2.31, .6, .8 } }, .006, sr, 63); tail (b, { .7, .35, .12, .002, -2, .8, 0, 3000, .035 }, 64, sr); break;
        case 6: crowd (b, 330, 380, 15000, 3.6, 1.5, 1, .5, .05, sr, 7, .62); tail (b, { .6, 2.2, 1.6, .03, 2.0, 1, 0, 16000, .02 }, 71, sr); filter (b, hp, 320, .7, 0, sr); break;
        case 7: { Rnd r (8); for (int k = 0; k < 90; ++k) { const d f = 310 + 61.0 * k * r.in (.985, 1.015), t = 2.6 * std::exp (-k * .018), s = r.u(); tone (b, f, t, .5 / std::sqrt (1 + k * .16) * std::sqrt (1 - s), .5 / std::sqrt (1 + k * .16) * std::sqrt (s), .0006 * k * r.u(), r.u() * TAU, sr); } filter (b, bell, 2600, .8, 5, sr); break; }
        case 8: crowd (b, 46, 640, 8800, .42, .10, 1, -.6, .002, sr, 9); { Walls w { .11, .075, .075, .82, .80, .70, .02, .5 }; walls (b, w, 91, sr); } break;
        default: crowd (b, 34, 190, 5200, 2.2, .5, 1, -1.4, .003, sr, 10); { Buf e = blank (metals[9].seconds, sr); crowd (e, 30, 230, 4800, 1.4, .4, 1, -1.2, .003, sr, 11); for (d at : { .021, .047, .088, .150, .236 }) put (b, e, (int) (at * sr), (float) (.55 * std::exp (-at * 4)), (float) (.45 * std::exp (-at * 5))); } break;
    }
    fadeEnd (b, .05, sr); filter (b, hp, i == 1 || i == 5 ? 55 : 120, .7, 0, sr); return b;
}
Buf aBox (int i, d sr)
{
    auto b = blank (boxes[(size_t) i].seconds, sr); auto echo = [&] (d ms, d g) { Buf e (b); for (int c = 0; c < 2; ++c) { auto* x = b.getWritePointer (c); const int by = (int) ((ms + (c ? .4 : 0)) * .001 * sr); for (int k = b.getNumSamples(); --k >= by;) x[k] += (float) g * e.getSample (c, k - by); } };
    switch (i)
    {
        case 0: box (b, { { 60, -14 }, { 85, 1 }, { 115, 4 }, { 220, 0 }, { 420, -4 }, { 900, -2 }, { 1700, 1 }, { 2600, 4 }, { 3700, 2 }, { 5000, -8 }, { 6500, -22 }, { 9000, -40 } }, 3.2, .5, 1, sr); echo (2.9, -.22); break;
        case 1: box (b, { { 90, -16 }, { 130, 0 }, { 190, 3 }, { 420, -1 }, { 900, 1 }, { 2200, 3 }, { 3400, 4 }, { 4800, -4 }, { 7000, -20 }, { 10000, -38 } }, 4.0, .5, 2, sr); echo (1.6, -.18); break;
        case 2: box (b, { { 32, -8 }, { 48, 2 }, { 75, 4 }, { 140, 1 }, { 400, -5 }, { 900, -3 }, { 1800, 0 }, { 2800, -4 }, { 4200, -18 }, { 7000, -40 } }, 2.2, .2, 3, sr); echo (4.6, -.15); break;
        case 3: box (b, { { 30, -4 }, { 45, 4 }, { 70, 5 }, { 120, 1 }, { 300, -3 }, { 900, -1 }, { 2500, 2 }, { 6000, 1 }, { 11000, -5 }, { 16000, -16 } }, 2.4, .8, 4, sr); echo (5.8, .22); echo (13.1, -.16); tail (b, { .42, .32, .16, .012, -1.5, 1, .008, 5000, .012 }, 304, sr); break;
        case 4: box (b, { { 170, -26 }, { 330, -6 }, { 620, 2 }, { 1100, 5 }, { 1700, 2 }, { 2600, 4 }, { 3500, -6 }, { 4800, -26 }, { 8000, -48 } }, 6.0, .1, 5, sr); echo (.55, -.35); break;
        case 5: box (b, { { 220, -40 }, { 340, -6 }, { 600, 0 }, { 1100, 3 }, { 2100, 6 }, { 3000, 2 }, { 3500, -14 }, { 4300, -46 } }, 4.0, 0, 6, sr); break;
        case 6: box (b, { { 260, -36 }, { 430, -10 }, { 800, 3 }, { 1300, 9 }, { 1900, 5 }, { 2700, 8 }, { 4000, 0 }, { 5600, -16 }, { 9000, -40 } }, 5.0, .3, 7, sr); echo (1.9, .55); echo (3.85, .32); echo (5.7, .18); echo (41, .10); break;
        case 7: box (b, { { 380, -34 }, { 700, -6 }, { 1200, 5 }, { 1600, 10 }, { 2300, 2 }, { 3600, 7 }, { 5200, 2 }, { 7500, -10 }, { 12000, -34 } }, 7.0, .1, 8, sr); break;
        case 8: box (b, { { 28, -6 }, { 42, 6 }, { 58, 10 }, { 85, 4 }, { 160, -4 }, { 400, -12 }, { 1000, -18 }, { 2500, -26 }, { 6000, -40 } }, 3.0, .3, 9, sr); crowd (b, 26, 170, 1500, .16, .05, .04, -1, .004, sr, 308); echo (3.4, .25); break;
        default: { box (b, { { 30, 0 }, { 55, 5 }, { 90, 3 }, { 180, -5 }, { 420, -18 }, { 1000, -32 }, { 3000, -52 } }, 3.0, .6, 10, sr); Buf t = blank (.6, sr); t.setSample (0, 0, 1); t.setSample (1, 0, 1); tail (t, { .55, .45, .2, .010, -1.5, 1, .009, 4000, .05 }, 309, sr); b = folded (b, t, b.getNumSamples()); break; }
    }
    fadeEnd (b, boxes[(size_t) i].seconds * .4, sr); return b;
}
Buf aStrange (int i, d sr)
{
    const d secs = strange[(size_t) i].seconds; auto b = blank (secs, sr); Rnd r (500 + i); const int n = b.getNumSamples();
    switch (i)
    {
        case 0:   // Kaleidoscope: the same small pattern again and again, turned, folded and a little higher or lower each time
        {
            static const d step[] { 1, 1.5, 2, .75, 3, 1.25, .5, 2.5, 1.5, 4, 1, 3 }; d at = 0; for (int k = 0; k < 40 && at < secs * .8; ++k) { const d q = step[k % 12] * (k % 24 > 11 ? .5 : 1), g = std::exp (-at * 1.05) * .55, side = .5 + .45 * std::sin (k * 2.4); for (int m = 0; m < 6; ++m) tone (b, 293.7 * q * (m + 1) * (1 + .0011 * m * m), .9 / (1 + .35 * m), g / (1 + m) * std::sqrt (1 - side), g / (1 + m) * std::sqrt (side), at, r.u() * TAU, sr, k % 2 ? .12 : .004); at += .055 + .11 * std::abs (std::sin (k * .55)); } tail (b, { 1.2, 2.8, 1.8, .15, .6, 1, 0, 12000, .018 }, 501, sr); filter (b, hp, 150, .7, 0, sr); break;
        }
        case 1: { tail (b, { 1.2, 1.35, .85, .001, -.4, 1, 0, 11000, .2 }, 502, sr); filter (b, hp, 110, .7, 0, sr); turnRound (b); const int cut = (int) (.012 * sr); b.applyGainRamp (n - cut, cut, 1, .0f); break; }
        case 2:   // Broken Glass: first all of it, then piece after piece
            { d at = 0; for (int k = 0; k < 190 && at < secs * .92; ++k) { const d f = 1500 * std::pow (7.0, r.u()), g = .30 * std::exp (-at * 1.7) * r.in (.25, 1), s = r.u(), t = r.in (.04, .34); for (d m : { 1.0, 1.62, 2.41 }) tone (b, f * m, t / m, g / m * std::sqrt (1 - s), g / m * std::sqrt (s), at, r.u() * TAU, sr); at += k < 70 ? r.in (0, .0035) : r.in (.002, .045); } tail (b, { .05, .22, .25, .001, 2.5, 1, 0, 16000, .03 }, 503, sr); filter (b, hp, 700, .7, 0, sr); break; }
        case 3:   // Chains in a Tunnel
            { Buf dry = blank (2.2, sr); d at = 0; for (int k = 0; k < 90 && at < 2.0; ++k) { const d g = .5 * r.in (.2, 1) * std::exp (-at * .8), s = .5 + .45 * std::sin (at * 3.1); for (int m = 0; m < 5; ++m) { const d f = r.in (900, 5200); tone (dry, f, r.in (.02, .11), g * std::sqrt (1 - s), g * std::sqrt (s), at, r.u() * TAU, sr); } at += r.in (.004, .05) * (k % 11 == 10 ? 3.5 : 1); } Buf t = aRoom (9, sr); b = folded (dry, t, n); put (b, dry, 0, 1.6f, 1.6f); break; }
        case 4:   // Needle and Dust
            { for (int c = 0; c < 2; ++c) { auto* x = b.getWritePointer (c); x[0] += 1; Two f = two (bp, 2600, .5, 0, sr); for (int k = 0; k < n; ++k) { const d g = std::exp (-1.4 * k / (secs * sr) * 2); if (r.u() < 26 / sr) { const d a = std::pow (r.u(), 3.0) * .9 * g * (r.u() < .5 ? -1 : 1); for (int m = 0; m < juce::jmin (n - k, (int) (.0016 * sr)); ++m) x[k + m] += (float) (a * std::exp (-m / (.00035 * sr)) * std::cos (m * TAU * 3400 / sr)); } x[k] += f.run ((float) r.both()) * (float) (.030 * g); } } filter (b, hp, 180, .7, 0, sr); filter (b, lp, 8500, .7, 0, sr); break; }
        case 5:   // Breathing: air through a mouth, in and out
            { for (int c = 0; c < 2; ++c) { auto* x = b.getWritePointer (c); Two a = two (bp, 620, 2.2, 0, sr), e = two (bp, 1500, 3, 0, sr), h = two (bp, 4600, 1.2, 0, sr); for (int k = 0; k < n; ++k) { const d t = k / sr, ph = std::fmod (t, 1.32) / 1.32, in = ph < .42 ? std::pow (std::sin (PI * ph / .42), 1.5) : 0, out = ph > .5 ? std::pow (std::sin (PI * (ph - .5) / .5), .8) * std::exp (-(ph - .5) * 3) * 1.4 : 0; const float w = (float) r.both(); x[k] = (float) ((a.run (w) * (1.4 * out + .3 * in) + e.run (w) * (.5 * out + 1.0 * in) + h.run (w) * (.20 * out + .85 * in)) * std::exp (-t * .75) * .5); } } b.setSample (0, 0, .7f); b.setSample (1, 0, .7f); filter (b, hp, 200, .7, 0, sr); break; }
        case 6: perHz (b, sr, [&] (int c, d f) { std::complex<d> s {}; for (int k = 0; k < 4; ++k) { const d T = .13 + .20 * k + (c ? .012 : 0), way = T * (f * (1 + 1.0) - f * std::log (juce::jmax (40.0, f) / 9000) * .55); s += std::polar (std::pow (.62, k) * std::exp (-f / 11000) * (k % 2 == c ? 1 : .55), -TAU * way * .5); } return s * lim (f / 180); }, .8); break;   // Steel Sweep: every knock comes back as a falling whistle
        case 7:   // Under Water: dull, never still, now and then a bubble
            { tail (b, { 2.6, 2.4, .5, .05, -3.5, 1, 0, 900, .16 }, 507, sr); for (int c = 0; c < 2; ++c) { auto* x = b.getWritePointer (c); std::vector<float> keep (x, x + n); for (int k = 0; k < n; ++k) { const d t = k / sr, by = (.0032 + .0026 * std::sin (TAU * .9 * t + c * 1.4) + .0009 * std::sin (TAU * 3.7 * t + c)) * sr, p = k - by; const int q = (int) std::floor (p); if (q >= 0 && q + 1 < n) x[k] += .9f * (float) mix (keep[(size_t) q], keep[(size_t) q + 1], p - q); } } for (int k = 0; k < 26; ++k) { const d at = r.in (.05, secs * .75), f0 = r.in (260, 900), len = r.in (.02, .075), g = .16 * std::exp (-at * .9), s = r.u(); d ph = 0; const int from = (int) (at * sr), m = (int) (len * sr); for (int q = 0; q < m && from + q < n; ++q) { const d u = (d) q / m; ph += TAU * f0 * (1 + 1.1 * u * u) / sr; const float v = (float) (g * std::sin (ph) * std::sin (PI * u)); b.getWritePointer (0)[from + q] += v * (float) std::sqrt (1 - s); b.getWritePointer (1)[from + q] += v * (float) std::sqrt (s); } } filter (b, lp, 1900, .7, 0, sr); filter (b, hp, 90, .7, 0, sr); break; }
        case 8:   // Swarm: many small wings, circling
            { for (int k = 0; k < 34; ++k) { const d f0 = r.in (165, 330), w1 = r.in (.3, 1.6), w2 = r.in (2, 7), p1 = r.u() * TAU, p2 = r.u() * TAU, turn = r.in (.15, .7) * (r.u() < .5 ? -1 : 1), g0 = r.in (.4, 1) * .055; d ph = r.u(); for (int q = 0; q < n; ++q) { const d t = q / sr; ph += f0 * (1 + .10 * std::sin (TAU * w1 * t + p1) + .025 * std::sin (TAU * w2 * t + p2)) / sr; ph -= std::floor (ph); const d saw = 2 * ph - 1, s = .5 + .45 * std::sin (TAU * turn * t + p2), g = g0 * std::exp (-t * 1.25) * (.6 + .4 * std::sin (TAU * (w1 * .7) * t + p2)); b.getWritePointer (0)[q] += (float) (saw * g * std::sqrt (1 - s)); b.getWritePointer (1)[q] += (float) (saw * g * std::sqrt (s)); } } filter (b, hp, 420, .7, 0, sr); filter (b, bell, 2400, .8, 6, sr); filter (b, lp, 9000, .7, 0, sr); break; }
        case 9:   // Choir in the Wall: voices on a minor chord, "ooh" that opens
            { static const d notes[] { 146.8, 220, 293.7, 349.2, 440, 587.3 }; for (d f0 : notes) for (int v = 0; v < 5; ++v) { const d off = r.in (-.006, .006), s = r.u(), late = r.in (0, .25); for (int h = 1; h < 14; ++h) { const d f = f0 * h * (1 + off + r.in (-.0012, .0012)); auto bump = [] (d x, d at, d w) { return std::exp (-std::pow ((x - at) / w, 2.0)); }; const d vowel = .9 * bump (f, 420, 190) + .75 * bump (f, 860, 220) + .28 * bump (f, 2600, 420) + .10 * bump (f, 3300, 500) + .02, g = .16 * vowel / std::sqrt ((d) h); tone (b, f, r.in (3.0, 4.6), g * std::sqrt (1 - s), g * std::sqrt (s), late, r.u() * TAU, sr, r.in (.25, .8)); } } tail (b, { 1, 2.6, 1.2, .4, -1, 1, 0, 5000, .012 }, 509, sr); filter (b, hp, 130, .7, 0, sr); break; }
        case 10:   // Stutter: a room, cut into pieces
            { Buf t = blank (secs, sr); tail (t, { 1.0, 1.0, .8, .001, 0, 1, 0, 12000, .2 }, 510, sr); filter (t, hp, 120, .7, 0, sr); static const d at[] { 0, .107, .214, .3745, .428, .535, .749, .8025, .856, 1.07, 1.284 }; for (int k = 0; k < 11; ++k) { const int from = (int) (at[k] * sr), len = (int) (.040 * sr), f = juce::jmax (8, (int) (.0015 * sr)); const float g = (float) std::exp (-at[k] * 1.3); Buf e (2, len); for (int c = 0; c < 2; ++c) e.copyFrom (c, 0, t, c, (k % 3) * len, len); e.applyGainRamp (0, k ? f : 1, k ? 0.0f : 1.0f, 1); e.applyGainRamp (len - f, f, 1, 0); put (b, e, from, g * (k % 2 ? .45f : 1), g * (k % 2 ? 1 : .45f)); } break; }
        case 11: { for (int k = 0; k < 240; ++k) { const d at = secs * .9 * std::pow (r.u(), 1.5), f = r.in (1100, 6200), g = .26 * std::pow (r.u(), 1.6) * std::exp (-at * .9), s = r.u(); tone (b, f, r.in (.012, .07), g * std::sqrt (1 - s), g * std::sqrt (s), at, r.u() * TAU, sr); tone (b, f * .37, r.in (.02, .10), g * .7 * std::sqrt (1 - s), g * .7 * std::sqrt (s), at, r.u() * TAU, sr); } tail (b, { .4, 1.4, .9, .02, 0, 1, 0, 9000, .020 }, 511, sr); filter (b, hp, 260, .7, 0, sr); break; }
        case 12:   // Falling: a bundle of notes that slides down and never lands
            { for (int k = 0; k < 9; ++k) for (int c = 0; c < 2; ++c) { d ph = r.u(); auto* x = b.getWritePointer (c); for (int q = 0; q < n; ++q) { const d t = q / sr, u = std::fmod (k + 8.99 - t * 1.25 + (c ? .02 : 0), 9.0) / 9, f = 70 * std::pow (2.0, u * 6.6); ph += f / sr; ph -= std::floor (ph); x[q] += (float) (.30 * std::sin (TAU * ph) * std::pow (std::sin (PI * u), 2.0) * std::exp (-t * 1.1)); } } tail (b, { .6, 1.8, 1.2, .05, 0, 1, 0, 9000, .020 }, 512, sr); filter (b, hp, 120, .7, 0, sr); break; }
        default:   // Black Hole: it swells out of nothing, then everything high is swallowed first
            { tail (b, { 9.0, 7.5, 1.6, .9, -1.8, 1, 0, 7000, .14 }, 513, sr); for (int k = 0; k < 40; ++k) { const d f = r.in (110, 420), s = r.u(); tone (b, f, r.in (4, 9), .020 * std::sqrt (1 - s), .020 * std::sqrt (s), r.in (0, 1.5), r.u() * TAU, sr, r.in (.8, 2.2)); } filter (b, hp, 85, .7, 0, sr); break; }
    }
    fadeEnd (b, .06, sr); return b;
}
}

const std::vector<Info>& list (int mode) { switch (mode) { case spring: return springs; case plate: return plates; case metal: return metals; case cabs: return boxes; case weird: return strange; default: return rooms; } }

void trim (Buf& b, float belowDb)
{
    const float top = b.getMagnitude (0, b.getNumSamples()), under = top * juce::Decibels::decibelsToGain (belowDb, -200.0f); int last = b.getNumSamples(); while (last > 256 && b.getMagnitude (juce::jmax (0, last - 256), 256) < under) last -= 256;
    if (last < b.getNumSamples()) b.setSize (2, juce::jmax (64, last), true);
}
// As loud as what goes in, for a sound with as much in every octave from 50 Hz to 10 kHz; but no single note more than 16 dB louder than that (a bell would jump out)
void level (Buf& b, double sr)
{
    const int o = juce::jmin (20, orderFor (b.getNumSamples() + 1)), N = 1 << o; juce::dsp::FFT fft (o); std::vector<d> pow_ ((size_t) N / 2 + 1); std::vector<C> t ((size_t) N), f ((size_t) N);
    for (int i = 0; i < juce::jmin (N, b.getNumSamples()); ++i) t[(size_t) i] = { b.getSample (0, i), b.getSample (b.getNumChannels() - 1, i) }; fft.perform (t.data(), f.data(), false); for (int k = 1; k < N / 2; ++k) pow_[(size_t) k] = .25 * (std::norm (f[(size_t) k]) + std::norm (f[(size_t) (N - k)]));   // (left and right in one go)
    std::vector<d> sum ((size_t) N / 2 + 2, 0.0); for (int k = 0; k <= N / 2; ++k) sum[(size_t) k + 1] = sum[(size_t) k] + pow_[(size_t) k]; d all = 0, top = 0; int cnt = 0;
    for (d hz = 50; hz < juce::jmin (10000.0, sr * .45); hz *= std::pow (2.0, 1.0 / 12)) { const int a = juce::jmax (1, (int) (hz * .971 * N / sr)), e = juce::jmin (N / 2, juce::jmax (a + 1, (int) (hz * 1.029 * N / sr) + 1)); const d v = (sum[(size_t) e] - sum[(size_t) a]) / (e - a); all += v; top = juce::jmax (top, v); ++cnt; }
    const d mean = all / juce::jmax (1, cnt), peak = top / 40.0; if (const d v = juce::jmax (mean, peak); v > 1e-20) b.applyGain ((float) (1 / std::sqrt (v)));
}
// Noise has peaks and holes from one bass note to the next: below 500 Hz they are filled and flattened, so an 808 is about as loud in every key. It still dies away as it did:
// what is changed never gets louder than the lows were at that moment. (Done on the lows alone, at a low rate: quick)
static void evenLows (Buf& b, double sr)
{
    const int len = b.getNumSamples(), o = orderFor ((int) (len * 1.12) + 2048), N = 1 << o, top = juce::jmin (N / 2 - 1, (int) (700.0 * N / sr)), so = juce::jmin (o, orderFor (4 * (top + 1))), M = 1 << so; juce::dsp::FFT fft (o), few (so); std::vector<C> t ((size_t) N), f ((size_t) N);
    for (int i = 0; i < len; ++i) t[(size_t) i] = { b.getSample (0, i), b.getSample (1, i) };
    fft.perform (t.data(), f.data(), false); auto soft = [&] (int k) { return (float) (1 - smooth ((k * sr / N - 430) / 250)); }; const int live = (int) ((juce::int64) len * M / N); const d rate = sr * M / N; std::vector<C> add ((size_t) N);
    for (int c = 0; c < 2; ++c)
    {
        std::vector<C> S ((size_t) M), was, x ((size_t) M); for (int k = 1; k <= top; ++k) { const C a = f[(size_t) k], z = std::conj (f[(size_t) (N - k)]), q = (a - z) * .5f; S[(size_t) k] = c == 0 ? (a + z) * .5f : C { q.imag(), -q.real() }; }   // (left and right in one go)
        std::vector<float> goal ((size_t) top + 1); { std::vector<d> sum ((size_t) top + 2, 0.0); for (int k = 0; k <= top; ++k) sum[(size_t) k + 1] = sum[(size_t) k] + std::norm (S[(size_t) k]); for (int k = 0; k <= top; ++k) { const int a = (int) (k * .82), e = juce::jmin (top, juce::jmax (a + 6, (int) (k * 1.22))); goal[(size_t) k] = soft (k) * (float) std::sqrt ((sum[(size_t) e + 1] - sum[(size_t) a]) / (e + 1 - a)); } }
        for (int k = 1; k <= top; ++k) { S[(size_t) k] *= soft (k); S[(size_t) (M - k)] = std::conj (S[(size_t) k]); } was = S; few.perform (S.data(), x.data(), true);
        const float fall = (float) std::exp (-1 / (.016 * rate)); auto follow = [&] (std::vector<float>& env) { env.resize ((size_t) live); float e = 0; for (int i = live; --i >= 0;) env[(size_t) i] = e = juce::jmax (std::abs (x[(size_t) i].real()), e * fall); e = 0; for (int i = 0; i < live; ++i) env[(size_t) i] = e = juce::jmax (env[(size_t) i], e * fall); };
        std::vector<float> env, now; follow (env);
        for (int turn = 0; turn < 7; ++turn)
        {
            if (turn > 0) few.perform (x.data(), S.data(), false); for (int k = 1; k <= top; ++k) { S[(size_t) k] *= juce::jlimit (.1f, 10.0f, goal[(size_t) k] / juce::jmax (1.0e-9f, std::abs (S[(size_t) k]))); S[(size_t) (M - k)] = std::conj (S[(size_t) k]); } for (int k = top + 1; k < M - top; ++k) S[(size_t) k] = {}; S[0] = {};
            few.perform (S.data(), x.data(), true); follow (now); for (int i = 0; i < M; ++i) x[(size_t) i] = { i < live ? x[(size_t) i].real() * juce::jmin (1.0f, 1.5f * env[(size_t) i] / juce::jmax (1.0e-12f, now[(size_t) i])) : 0.0f, 0.0f };
        }
        few.perform (x.data(), S.data(), false); for (int k = 1; k <= top; ++k) { const C q = S[(size_t) k] - was[(size_t) k]; add[(size_t) k] += c == 0 ? q : C { -q.imag(), q.real() }; add[(size_t) (N - k)] += c == 0 ? std::conj (q) : C { q.imag(), q.real() }; }
    }
    fft.perform (add.data(), t.data(), true); for (int i = 0; i < len; ++i) { b.addSample (0, i, t[(size_t) i].real()); b.addSample (1, i, t[(size_t) i].imag()); } fadeEnd (b, len / sr * .04, sr);
}
Buf make (int mode, int preset, double stretch, double sampleRate)
{
    const int i = juce::jlimit (0, (int) list (mode).size() - 1, preset); const d sr = sampleRate * juce::jlimit (.2, 5.0, stretch);   // worked out at a higher or lower rate and played at the usual one: larger or smaller, with nothing missing
    Buf b; switch (mode) { case spring: b = aSpring (i, sr); break; case plate: b = aPlate (i, sr); break; case metal: b = aMetal (i, sr); break; case cabs: b = aBox (i, sr); break; case weird: b = aStrange (i, sr); break; default: b = aRoom (i, sr); break; }
    if (mode == spring || mode == room || mode == plate || (mode == weird && (i == 1 || i == 7 || i == 10 || i == 13))) evenLows (b, sampleRate); trim (b); level (b, sampleRate); return b;
}
Buf stretched (const Buf& in, double by)
{
    if (std::abs (by - 1) < 1e-4) return in; const int n = in.getNumSamples(), m = juce::jmax (64, (int) (n * by)); Buf src (in); if (by < 1) for (int r = 0; r < 2; ++r) filter (src, lp, 21000 * by, .7, 0, 48000);   // (what gets too high goes first)
    Buf out (in.getNumChannels(), m); for (int c = 0; c < in.getNumChannels(); ++c) { const auto* x = src.getReadPointer (c); auto* y = out.getWritePointer (c); auto at = [&] (int i) { return i < 0 || i >= n ? 0.0f : x[i]; }; for (int k = 0; k < m; ++k) { const d p = k / by; const int i = (int) p; const float f = (float) (p - i), a = at (i - 1), b = at (i), e = at (i + 1), g = at (i + 2); y[k] = b + .5f * f * (e - a + f * (2 * a - 5 * b + 4 * e - g + f * (3 * (b - e) + g - a))); } } return out;
}
void form (Buf& b, const Knobs& k, double sr)
{
    if (std::abs (k.tone - .5f) > .004f) { const d v = (k.tone - .5) * 2; filter (b, low, 420, .6, -8 * v, sr); filter (b, high, 1600, .6, 13 * v, sr); }
    const int n = b.getNumSamples(); const auto* l = b.getReadPointer (0); const auto* r = b.getReadPointer (b.getNumChannels() - 1);
    // how long it takes to be a thousand times quieter: from where 99.9 % of it is over
    d all = 0; for (int i = 0; i < n; ++i) all += l[i] * l[i] + r[i] * r[i]; d run = 0; int end = n; for (int i = n; --i > 0;) { run += l[i] * l[i] + r[i] * r[i]; if (run > all * .001) { end = i; break; } } const d T = juce::jmax (.01, end / sr) * 2;
    if (std::abs (k.decay - .5f) > .004f)
    {   // left: dies away sooner (down to a twentieth). Right: later (what is there is held up, at most half as long again)
        const d v = (k.decay - .5) * 2, want = v < 0 ? std::pow (20.0, v) : 1 + v * .9, rate = -6.9078 / T * (1 / want - 1), most = 1.5; const float a = (float) std::exp (rate / sr); const int stop = (int) (juce::jmin ((d) n, end * most)); for (int c = 0; c < b.getNumChannels(); ++c) { auto* x = b.getWritePointer (c); float e = 1; for (int i = 0; i < n; ++i) { x[i] *= e; if (i < stop) e *= a; if (e < 1e-7f) e = 0; } } if (v > 0) fadeEnd (b, juce::jmin (.25 * n / sr, .4), sr);
    }
    if (k.damp > .004f) for (int c = 0; c < b.getNumChannels(); ++c)
    {   // the highs go sooner and sooner
        auto* x = b.getWritePointer (c); float z1 = 0, z2 = 0, a = 1; const d fast = 5.5 * k.damp / juce::jmax (.05, T * .5); for (int i = 0; i < n; ++i) { if ((i & 31) == 0) { const d f = 260 + 20000 * std::exp (-fast * i / sr) * (1 - .55 * k.damp); a = (float) (1 - std::exp (-TAU * juce::jmin (f, sr * .45) / sr)); } z1 += (x[i] - z1) * a; z2 += (z1 - z2) * a; x[i] = z2; }
    }
    if (k.attackMs > .5f) { const int m = juce::jmin (n, (int) (k.attackMs * .001 * sr)); for (int c = 0; c < b.getNumChannels(); ++c) { auto* x = b.getWritePointer (c); for (int i = 0; i < m; ++i) { const float u = (float) i / (float) m; x[i] *= u * u; } } }
    if (std::abs (k.gainDb) > .02f) b.applyGain (juce::Decibels::decibelsToGain (k.gainDb));
    if (const int by = (int) (k.preMs * .001 * sr); by > 0) { Buf o (b.getNumChannels(), n + by); o.clear(); for (int c = 0; c < b.getNumChannels(); ++c) o.copyFrom (c, by, b, c, 0, n); b = o; }
}
}
