#include "SoundSet.h"
#include <map>
#include <mutex>
namespace ss::soundset
{
namespace
{
constexpr double rate = 48000.0; constexpr int over = 4; constexpr double pi = juce::MathConstants<double>::pi;
enum Bite { clean, warm, hard, fold, square, tube };
// What one is made of. Times in ms unless they say otherwise; f: the note it settles on: G1. The 808s start from C1 since V20, see make()
struct Make
{
    const char* name; Kind kind; double f;
    double sweep, sweepMs;                                  // it falls into its note from this many semitones above, this fast
    double snap, snapMs;                                    // and at the very start from this many more
    double hold, fall, ends;                                // it stays loud, then falls (to a third in this time), and is over (s)
    Bite bite; double drive, keep;                          // how it is driven, and how much of the clean one is under it
    double second;                                          // the octave above
    double dark;                                            // Hz: above that it gets quieter (0: open)
    double tick, tickHz, tickMs;                            // the click: how loud, how high, how long
    double dust, dustMs;                                    // noise that goes with it
    double shake, shakeHz;                                  // it growls: how deep, how fast
};
const std::vector<Make>& makes()
{
    static const std::vector<Make> v {
        // name            kind  f      sweep ms   snap ms   hold fall  ends  bite   drive keep second dark  tick Hz   ms   dust ms   shake Hz
        { "Knock Kick",    kick, 49.00, 22,  26,   20, 3.0,  18,  95,  0.42, warm,   1.8, 0.2, 0.10, 0,     .30, 3200, 1.6, .04, 18,  0, 0 },
        { "Thump Kick",    kick, 49.00, 15,  34,   10, 4.0,  30, 130,  0.50, warm,   1.3, 0.3, 0.05, 2600,  .10, 1500, 2.4, .02, 25,  0, 0 },
        { "Brick Kick",    kick, 49.00, 19,  18,   14, 2.5,  40,  60,  0.30, hard,   2.6, 0.0, 0.12, 6500,  .22, 2400, 1.4, .05, 14,  0, 0 },
        { "Pillow Kick",   kick, 49.00, 11,  42,    0, 1.0,  20, 170,  0.60, clean,  1.0, 0.0, 0.04, 900,   .03,  700, 4.0, .00, 10,  0, 0 },
        { "Hammer Kick",   kick, 49.00, 26,  16,   24, 2.0,  22,  80,  0.36, tube,   3.2, 0.1, 0.16, 9000,  .42, 4100, 1.1, .06, 12,  0, 0 },
        { "Dive Kick",     kick, 49.00, 30,  60,   12, 3.0,  40, 160,  0.62, warm,   1.6, 0.3, 0.05, 0,     .12, 2600, 1.8, .02, 20,  0, 0 },
        { "Tick Kick",     kick, 49.00, 17,  20,   28, 1.6,  10,  85,  0.38, clean,  1.2, 0.0, 0.08, 0,     .55, 5200, 0.9, .03,  8,  0, 0 },
        { "Punch Kick",    kick, 49.00, 21,  22,   16, 3.0,  34,  75,  0.34, tube,   2.2, 0.2, 0.18, 7800,  .26, 2900, 1.5, .04, 16,  0, 0 },
        { "Round Kick",    kick, 49.00, 13,  30,    6, 3.0,  26, 140,  0.52, warm,   1.1, 0.4, 0.03, 1700,  .06, 1200, 2.8, .01, 20,  0, 0 },
        { "Dust Kick",     kick, 49.00, 16,  28,   12, 3.0,  18, 110,  0.46, warm,   1.7, 0.3, 0.08, 5200,  .14, 2100, 2.0, .22, 46,  0, 0 },
        { "Iron Kick",     kick, 49.00, 24,  14,   22, 1.8,  28,  62,  0.32, fold,   1.5, 0.3, 0.10, 8200,  .34, 6100, 1.2, .05, 10,  0, 0 },
        { "Boulder Kick",  kick, 49.00, 18,  38,   14, 4.0,  50, 150,  0.58, hard,   2.0, 0.3, 0.09, 3400,  .16, 1700, 2.2, .05, 30,  0, 0 },
        { "Tight Kick",    kick, 49.00, 20,  15,   18, 2.0,  12,  48,  0.22, warm,   1.9, 0.2, 0.10, 0,     .30, 3600, 1.2, .03, 10,  0, 0 },
        { "Heavy Kick",    kick, 49.00, 23,  32,   12, 4.0,  60, 120,  0.54, tube,   2.6, 0.2, 0.14, 5000,  .18, 2000, 2.0, .04, 22,  0, 0 },
        { "Rubber Kick",   kick, 49.00, 28,  44,    0, 1.0,  14, 120,  0.48, clean,  1.3, 0.0, 0.14, 4200,  .08, 1800, 2.0, .00, 10,  0, 0 },
        { "Snap Kick",     kick, 49.00, 18,  18,   30, 2.4,  14,  72,  0.34, warm,   2.2, 0.2, 0.08, 0,     .48, 2700, 2.6, .12, 20,  0, 0 },
        { "Stomp Kick",    kick, 49.00, 14,  24,   18, 5.0,  46,  90,  0.42, hard,   1.7, 0.4, 0.12, 4300,  .20, 1300, 3.4, .10, 34,  0, 0 },
        { "Velvet Kick",   kick, 49.00, 12,  36,    8, 2.0,  24, 150,  0.56, warm,   1.2, 0.5, 0.06, 1300,  .05, 1000, 3.0, .03, 30,  0, 0 },
        { "Cannon Kick",   kick, 49.00, 27,  40,   20, 4.0,  70, 190,  0.78, tube,   3.0, 0.2, 0.12, 6000,  .26, 2300, 2.2, .08, 60,  0, 0 },
        { "Spike Kick",    kick, 49.00, 32,  12,   30, 1.4,   8,  66,  0.30, square, 1.6, 0.4, 0.08, 9500,  .40, 4800, 0.8, .04,  8,  0, 0 },
        { "Clean 808",     low,  49.00,  8,  22,   10, 4.0,  60, 900,  2.60, clean,  1.0, 0.0, 0.04, 0,     .12, 2200, 2.0, .00, 10,  0, 0 },
        { "Warm 808",      low,  49.00, 10,  26,    8, 4.0, 120, 800,  2.40, warm,   1.9, 0.2, 0.06, 1800,  .10, 1800, 2.2, .00, 10,  0, 0 },
        { "Long 808",      low,  49.00,  9,  30,    6, 4.0, 300, 1500, 3.60, warm,   1.3, 0.3, 0.05, 2600,  .08, 1600, 2.4, .00, 10,  0, 0 },
        { "Short 808",     low,  49.00, 12,  20,   12, 3.0,  60, 380,  1.20, warm,   1.6, 0.2, 0.08, 3600,  .20, 2600, 1.8, .02, 14,  0, 0 },
        { "Growl 808",     low,  49.00, 10,  24,   10, 4.0, 160, 760,  2.30, fold,   1.8, 0.4, 0.10, 2400,  .12, 2000, 2.0, .00, 10,  .42, 23.0 },
        { "Fuzz 808",      low,  49.00, 11,  22,   12, 3.0, 220, 700,  2.10, square, 2.4, 0.3, 0.12, 3200,  .14, 2400, 1.8, .03, 20,  0, 0 },
        { "Deep 808",      low,  49.00,  7,  34,    4, 4.0, 180, 1200, 3.00, clean,  1.2, 0.0, 0.02, 700,   .04,  900, 3.6, .00, 10,  0, 0 },
        { "Buzz 808",      low,  49.00,  9,  18,   12, 3.0, 200, 640,  2.00, tube,   4.6, 0.2, 0.20, 5200,  .16, 3000, 1.6, .02, 14,  0, 0 },
        { "Soft 808",      low,  49.00,  6,  40,    0, 1.0,  90, 760,  2.20, warm,   1.1, 0.5, 0.03, 1100,  .02,  800, 4.0, .00, 10,  0, 0 },
        { "Hard 808",      low,  49.00, 14,  18,   16, 2.6, 260, 520,  1.70, hard,   3.4, 0.0, 0.10, 6400,  .30, 3400, 1.4, .04, 16,  0, 0 },
        { "Round 808",     low,  49.00,  8,  28,    4, 4.0, 200, 860,  2.40, warm,   1.5, 0.4, 0.14, 1500,  .06, 1400, 2.6, .00, 10,  0, 0 },
        { "Rust 808",      low,  49.00, 12,  24,   10, 3.0, 140, 720,  2.10, fold,   2.5, 0.3, 0.08, 2900,  .16, 2100, 2.2, .14, 160, 0, 0 },
        { "Bell 808",      low,  49.00,  9,  20,   14, 3.0,  80, 700,  2.10, clean,  1.1, 0.0, 0.34, 0,     .18, 2800, 2.0, .00, 10,  0, 0 },
        { "Tape 808",      low,  49.00, 10,  30,    6, 4.0, 160, 880,  2.50, warm,   2.4, 0.1, 0.05, 1250,  .08, 1500, 2.8, .03, 220, .06, 5.2 },
        { "Square 808",    low,  49.00, 10,  22,   10, 3.0, 240, 660,  2.00, square, 1.5, 0.2, 0.00, 1300,  .12, 1900, 2.0, .00, 10,  0, 0 },
        { "Fold 808",      low,  49.00, 13,  26,   12, 3.0, 180, 780,  2.30, fold,   3.4, 0.2, 0.06, 4200,  .14, 2300, 1.8, .00, 10,  0, 0 },
        { "Knock 808",     low,  49.00, 24,  24,   20, 3.0,  70, 620,  1.90, tube,   2.2, 0.3, 0.12, 5600,  .36, 3100, 1.6, .05, 18,  0, 0 },
        { "Smoke 808",     low,  49.00,  9,  32,    6, 4.0, 140, 940,  2.70, warm,   1.7, 0.3, 0.09, 950,   .06, 1100, 3.2, .10, 320, .10, 3.4 },
        { "Thick 808",     low,  49.00, 11,  26,   10, 4.0, 280, 740,  2.20, tube,   2.9, 0.4, 0.24, 2300,  .12, 1900, 2.2, .00, 10,  0, 0 },
        { "Dark 808",      low,  49.00, 10,  28,    8, 4.0, 220, 1000, 2.80, hard,   1.8, 0.3, 0.06, 620,   .05, 1000, 3.0, .02, 40,  0, 0 },
    }; return v;
}
double bitten (Bite b, double x, double d)
{
    switch (b)
    {
        case warm: return std::tanh (d * x) / std::tanh (d);
        case hard: { const double y = juce::jlimit (-1.0, 1.0, d * x); return 1.5 * y - 0.5 * y * y * y; }
        case fold: return std::sin (0.5 * pi * d * x) / juce::jmax (0.6, std::sin (0.5 * pi * juce::jmin (1.0, d)));
        case square: return std::tanh (6.0 * d * x) * (0.72 + 0.28 * std::abs (x));
        case tube: { const double y = d * x + 0.28; return (std::tanh (y) - std::tanh (0.28)) / (0.5 * (std::tanh (d + 0.28) + std::tanh (d - 0.28))); }
        default: return x;
    }
}
// Down from four times the rate: a long, smooth low pass, so what the drive made above it does not come back lower
std::vector<float> down (const std::vector<double>& in)
{
    constexpr int half = 64; static const auto taps = [] { std::vector<double> h ((size_t) (2 * half + 1)); double sum = 0; for (int i = -half; i <= half; ++i) { const double x = i / (double) over * 0.92, w = 0.42 + 0.5 * std::cos (pi * i / (half + 1.0)) + 0.08 * std::cos (2 * pi * i / (half + 1.0)); const double v = (i == 0 ? 1.0 : std::sin (pi * x) / (pi * x)) * w; h[(size_t) (i + half)] = v; sum += v; } for (auto& v : h) v /= sum; return h; }();
    std::vector<float> out (in.size() / over); for (size_t i = 0; i < out.size(); ++i) { double s = 0; const int c = (int) i * over; for (int k = -half; k <= half; ++k) { const int j = c + k; if (j >= 0 && j < (int) in.size()) s += in[(size_t) j] * taps[(size_t) (k + half)]; } out[i] = (float) s; } return out;
}
std::vector<float> play (const Make& m, int seed)
{
    const double sr = rate * over; const int n = (int) (m.ends * rate) * over; std::vector<double> x ((size_t) n); juce::Random r (4711 + 97 * seed); double phase = 0, noise = 0, noise2 = 0, dark = 0, dark2 = 0, tickPhase = 0;
    const double darkK = m.dark > 0 ? 1.0 - std::exp (-2.0 * pi * m.dark / sr) : 1.0, dustK = 1.0 - std::exp (-2.0 * pi * 5200.0 / sr), dustL = 1.0 - std::exp (-2.0 * pi * 500.0 / sr), last = m.ends * 1000.0;
    for (int i = 0; i < n; ++i)
    {
        const double ms = 1000.0 * i / sr, st = m.sweep * std::exp (-ms / m.sweepMs) + m.snap * std::exp (-ms / m.snapMs); phase += m.f * std::pow (2.0, st / 12.0) / sr; const double w = 2.0 * pi * phase;
        const double up = 1.0 - std::exp (-ms / 0.12), loud = up * (ms < m.hold ? 1.0 : std::exp (-(ms - m.hold) / m.fall)); const double shake = m.shakeHz > 0 ? 1.0 - m.shake * (0.5 - 0.5 * std::cos (2.0 * pi * m.shakeHz * ms * 0.001)) * (1.0 - std::exp (-ms / 60.0)) : 1.0;
        const double body = loud * (std::sin (w) + m.second * std::exp (-ms / (m.kind == low ? 420.0 : 45.0)) * std::sin (2.0 * w)) / (1.0 + 0.5 * m.second); double y = (1.0 - m.keep) * bitten (m.bite, body * shake, m.drive) + m.keep * body;
        dark += darkK * (y - dark); dark2 += darkK * (dark - dark2); if (m.dark > 0) y = 0.35 * dark + 0.65 * dark2;
        tickPhase += m.tickHz * (1.0 + 1.4 * std::exp (-ms / (0.4 * m.tickMs))) / sr; const double white = 2.0 * r.nextDouble() - 1.0; noise += dustK * (white - noise); noise2 += dustL * (noise - noise2); const double hiss = 1.7 * (noise - noise2);
        y += m.tick * std::exp (-ms / m.tickMs) * (0.62 * std::sin (2.0 * pi * tickPhase) + 0.9 * hiss) * (1.0 - std::exp (-ms / 0.05)); y += m.dust * std::exp (-ms / m.dustMs) * hiss * (m.kind == low ? 0.35 + 0.65 * loud : 1.0);
        const double left = last - ms; const double out = juce::jlimit (0.0, 1.0, left / (m.kind == low ? 260.0 : 50.0)); x[(size_t) i] = y * out * out * (3.0 - 2.0 * out);
    }
    auto o = down (x); float slow = 0; const float k = 1.0f - std::exp (-2.0f * (float) pi * 7.0f / (float) rate); for (auto& v : o) { slow += k * (v - slow); v -= slow; }   // (what a lopsided drive pushes to one side)
    float top = 0; for (float v : o) top = juce::jmax (top, std::abs (v)); for (auto& v : o) v *= 0.89f / juce::jmax (0.001f, top); const int f = juce::jmin (480, (int) o.size()); for (int i = 0; i < f; ++i) o[o.size() - 1 - (size_t) i] *= (float) i / (float) f; return o;
}
}
const std::vector<Info>& all() { static const auto v = [] { std::vector<Info> a; for (const auto& m : makes()) a.push_back ({ m.name, m.kind }); return a; }(); return v; }
int find (const juce::String& name) { const auto& a = all(); for (int i = 0; i < (int) a.size(); ++i) if (a[(size_t) i].name == name) return i; return -1; }
Sound make (int index, bool inC)
{
    static std::mutex lock; static std::map<int, Sound> made; const std::lock_guard<std::mutex> l (lock); const int i = juce::jlimit (0, (int) all().size() - 1, index); auto m = makes()[(size_t) i]; inC = inC && m.kind == low; const int key = i + (inC ? 1000 : 0); if (const auto it = made.find (key); it != made.end()) return it->second;
    if (inC) m.f = 32.703; const auto x = play (m, i); Sound s; s.sampleRate = rate; s.name = s.set = all()[(size_t) i].name; s.audio.setSize (2, (int) x.size()); for (int c = 0; c < 2; ++c) s.audio.copyFrom (c, 0, x.data(), (int) x.size()); if (const double l = loudness (s.audio, rate); l > -7.0) s.audio.applyGain ((float) std::pow (10.0, (-7.0 - l) / 20.0));   // (all about as loud as each other, so a new one never jumps out)
    s.analysis = analyse (s.audio, s.sampleRate); if (made.size() > 12) made.clear(); s.inC = inC; made[key] = s; return s;
}
bool untouched (const Sound& s)
{
    const int i = s.set.isEmpty() ? -1 : find (s.set); if (i < 0) return false; const auto o = make (i, s.inC); if (o.audio.getNumSamples() != s.audio.getNumSamples() || std::abs (o.sampleRate - s.sampleRate) > 0.5) return false;
    for (int k = 0; k < s.audio.getNumSamples(); k += 7) if (std::abs (s.audio.getSample (0, k) - o.audio.getSample (0, k)) > 1.0e-5f) return false; return true;
}
Kind kindOfName (const juce::String& name, bool& says)
{
    const auto t = " " + name.toLowerCase().replaceCharacters ("_-.()[]", "       ") + " "; says = true; const auto has = [&] (std::initializer_list<const char*> l) { for (auto* w : l) if (t.contains (w)) return true; return false; };
    if (has ({ "kick", " kik", " bd ", " kck", "bassdrum", "bass drum" })) return kick; if (has ({ "808", " sub ", " bass" })) return low; if (has ({ "snare", "clap", " hat", "hihat", "rim", " perc", "cymbal", "crash", "ride", "shaker", " tom ", " vox", "chord", " fx " })) return oneShot; says = false; return oneShot;
}
Kind kindOf (const Sound& s)
{
    if (const int i = s.set.isEmpty() ? -1 : find (s.set); i >= 0) return all()[(size_t) i].kind; bool says = false; const auto k = kindOfName (s.name, says); if (says || ! s.loaded()) return k;
    // By its sound: how much of it is low, and how long the low part goes on
    const int n = s.audio.getNumSamples(), from = juce::jlimit (0, n - 1, s.analysis.onset); const float a = 1.0f - std::exp (-2.0f * (float) pi * 160.0f / (float) s.sampleRate); float l1 = 0, l2 = 0; double lows = 0, whole = 0; const int block = juce::jmax (1, (int) (0.02 * s.sampleRate)); std::vector<double> parts;
    double part = 0; for (int i = from; i < n; ++i) { const float x = s.audio.getSample (0, i); l1 += a * (x - l1); l2 += a * (l1 - l2); lows += (double) l2 * l2; whole += (double) x * x; part += (double) l2 * l2; if ((i - from + 1) % block == 0) { parts.push_back (part); part = 0; } }
    if (whole < 1.0e-9 || lows < 0.30 * whole || parts.empty()) return oneShot; const double top = *std::max_element (parts.begin(), parts.end()); int last = 0; for (int i = 0; i < (int) parts.size(); ++i) if (parts[(size_t) i] > 0.02 * top) last = i;   // (17 dB down)
    return (last + 1) * 0.02 > 0.45 ? low : kick;
}
}
