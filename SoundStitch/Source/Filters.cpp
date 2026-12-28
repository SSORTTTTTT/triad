#include "Filters.h"
#include <juce_dsp/juce_dsp.h>
#include <complex>

namespace ss::filters
{
namespace
{
using d = double;
constexpr d pi = juce::MathConstants<double>::pi;
enum Kind { basic, plain, ladder, multi, tri, comb, phaser, shelf, ring, hold, combs, allpasses, room, bassAdd, formant, reject, dirtComb, svfDirt, djMixer, diffuser, stringComb, morph, wideBand };
enum Out { L, H, B, P, N };           // low, high, band, peak, notch

d cl (d v, d lo, d hi) { return v < lo ? lo : (v > hi ? hi : v); }
d mix (d a, d b, d t) { return a + (b - a) * t; }
struct One { d g = 0, z = 0; void set (d f, d sr) { g = std::tan (pi * cl (f, 5, sr * 0.49) / sr); g = g / (1 + g); } d lp (d x) { const d v = (x - z) * g, y = v + z; z = y + v; return y; } };
// a state-variable filter: low, band and high at once, steady at any cutoff
struct Svf
{
    d g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0, s1 = 0, s2 = 0, lo = 0, ba = 0, hi = 0;
    void set (d f, d q, d sr) { g = std::tan (pi * cl (f, 5, sr * 0.49) / sr); k = 1 / juce::jmax (0.03, q); a1 = 1 / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2; }
    void tick (d x) { const d v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3; s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; ba = v1; lo = v2; hi = x - k * v1 - v2; }
    d out (int o) const { switch (o) { case L: return lo; case H: return hi; case B: return ba * k; case P: return lo - hi; default: return lo + hi; } }
};
struct Allpass2   // one second-order all-pass stage
{
    d b0 = 0, b1 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    void set (d f, d q, d sr) { const d w = 2 * pi * cl (f, 5, sr * 0.49) / sr, al = std::sin (w) / (2 * q); b0 = (1 - al) / (1 + al); b1 = -2 * std::cos (w) / (1 + al); }
    d run (d x) { const d y = b0 * (x - y2) + b1 * (x1 - y1) + x2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; }
};
struct Line       // a delay read between its samples (four-point)
{
    std::vector<float> l; size_t w = 0;
    explicit Line (size_t n) : l (n + 8, 0.0f) {}
    void push (d v) { w = (w + 1) % l.size(); l[w] = (float) v; }
    d at (d delay) const
    {
        delay = cl (delay, 1, (d) l.size() - 6);
        const auto i = (int) delay; const d f = delay - i; const auto n = (int) l.size();
        auto s = [&] (int k) { return (d) l[(size_t) ((((int) w - i - k) % n + n) % n)]; };
        const d a = s (-1 + (i < 1)), b = s (0), c = s (1), e = s (2);
        return b + 0.5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a)));
    }
};
d resQ (d r) { return 0.7071 * std::exp (r * 3.3); }                 // 0.71 (flat) .. 19
void forEach (juce::AudioBuffer<float>& b, const std::function<std::function<d (d)> (int)>& make)
{
    for (int ch = 0; ch < b.getNumChannels(); ++ch) { auto f = make (ch); auto* x = b.getWritePointer (ch); for (int i = 0; i < b.getNumSamples(); ++i) x[i] = (float) f (x[i]); }
}
// a slope of 6, 12, 18 or 24 dB; the resonance sits on its last pair
struct Slope
{
    One o; Svf s, t; int db = 12, out = L; d bump = 0; Svf res;
    void set (int slope, int o_, d f, d r, d sr)
    {
        db = slope; out = o_; o.set (f, sr); s.set (f, resQ (r), sr); t.set (f, slope == 24 && (o_ == L || o_ == H) ? 0.55 : resQ (r * 0.6), sr);
        if (slope == 18) t.set (f, 0.7071, sr);
        res.set (f, 2.0 + 6 * r, sr); bump = slope == 6 ? r * 3.5 : 0;
    }
    d run (d x)
    {
        if (db == 6) { const d y = o.lp (x); res.tick (x); return (out == H ? x - y : y) + bump * res.out (B) * 0.5; }
        s.tick (x); const d y = s.out (out);
        if (db == 18) { const d l = o.lp (y); return out == H ? y - l : l; }
        if (db == 24) { t.tick (y); return t.out (out); }
        return y;
    }
};
struct Ladder     // four one-pole stages in a loop; which stage is heard sets the slope
{
    d G = 0, k = 0, z[4] {}; int tap = 4, flavour = 0; d comp = 0.5;
    void set (d f, d r, int db, int fl, d sr) { const d g = std::tan (pi * cl (f, 5, sr * 0.45) / sr); G = g / (1 + g); k = r * (fl == 1 ? 4.3 : 4.05); tap = juce::jlimit (1, 4, db / 6); flavour = fl; comp = fl == 1 ? 0.1 : 0.5; }
    d sat (d x) const { switch (flavour) { case 1: return std::tanh (1.6 * x) / 1.6 + 0.02 * x; case 2: return x / (1 + std::abs (x) * (x > 0 ? 0.7 : 1.0)); case 3: return std::tanh (2.6 * x) / 2.2; default: return std::tanh (x); } }
    d run (d x)
    {
        const d G2 = G * G, S = (1 - G) * (z[3] + G * z[2] + G2 * z[1] + G2 * G * z[0]);
        d u = sat ((x * (1 + k * comp) - k * S) / (1 + k * G2 * G2)), y = 0, taps[4];
        for (int i = 0; i < 4; ++i) { if (flavour == 3) u = std::tanh (1.4 * u) / 1.3; const d v = (u - z[i]) * G; y = v + z[i]; z[i] = y + v; u = y; taps[i] = y; }
        return flavour == 1 ? taps[2] * 0.45 + taps[3] * 0.65 : taps[tap - 1];
    }
};
const char* polarity (int p) { return p > 0 ? "+" : "-"; }
}
int diffuserStages (float s) { return juce::jmax (1, juce::roundToInt (juce::jlimit (0.0f, 1.0f, s) * 64.0f) - 1); }   // 15, 31, 47, 63 at the quarters

const std::vector<Type>& types()
{
    static const auto all = []
    {
        std::vector<Type> v;
        const juce::String n = "Normal", m = "Two in one", cb = "Combs", fl = "Flangers", f = "Phasers", s = "Special", c = "Character";
        auto add = [&] (const juce::String& g, const juce::String& name, int kind, int a = 0, int b = 0, int cc = 0, const char* shape = "", float def = 0.0f) { v.push_back ({ g, name, kind, a, b, cc, shape, def }); };
        for (auto* t : { "Low pass", "High pass", "Band pass", "Notch" }) add (n, t, basic);
        for (int db : { 6, 12, 18, 24 }) add (n, "Low " + juce::String (db), plain, L, db, 0, "FAT");
        for (int db : { 6, 12, 18, 24 }) add (n, "High " + juce::String (db), plain, H, db, 0, "FAT");
        for (int db : { 12, 24 }) add (n, "Band " + juce::String (db), plain, B, db, 0, "FAT");
        for (int db : { 12, 24 }) add (n, "Peak " + juce::String (db), plain, P, db, 0, "FAT");
        for (int db : { 12, 24 }) add (n, "Notch " + juce::String (db), plain, N, db, 0, "FAT");
        for (int db : { 6, 12, 18, 24 }) add (n, "Ladder low " + juce::String (db), ladder, db, 0, 0, "FAT");
        const char* w[] { "Low", "High", "Band", "Peak", "Notch" };
        add (m, "Low + High 6", multi, L, H, 6, "BLEND", 0.5f);
        for (auto q : std::initializer_list<std::pair<int, int>> { { L, H }, { L, B }, { L, P }, { L, N }, { H, B }, { H, P }, { H, N }, { B, P }, { B, N }, { P, P }, { P, N }, { N, N } })
            add (m, juce::String (w[q.first]) + " + " + w[q.second] + " 12", multi, q.first, q.second, 12, "BLEND", 0.5f);
        for (int mid : { B, P, N }) for (int db : { 12, 24 }) add (m, juce::String ("Low > ") + w[mid] + " > High " + juce::String (db), tri, L * 100 + mid * 10 + H, db, 0, "BLEND", 0.5f);
        for (int db : { 12, 24 }) add (m, "Band > Peak > Notch " + juce::String (db), tri, B * 100 + P * 10 + N, db, 0, "BLEND", 0.5f);
        const char* dampName[] { "", " low", " high", " low + high" };
        for (int flange = 0; flange < 2; ++flange) for (int damp = 0; damp < 4; ++damp) for (int p : { 1, -1 })
            add (flange ? fl : cb, juce::String (flange ? "Flange" : "Comb") + dampName[damp] + " " + polarity (p), comb, flange, damp, p, damp ? "DAMP" : "", 0.4f);
        for (int st : { 12, 24, 36, 48 }) for (int p : { 1, -1 }) add (f, "Phaser " + juce::String (st) + " " + polarity (p), phaser, st / 6, 0, p);
        for (int damp : { 1, 2, 3 }) for (int p : { 1, -1 }) add (f, juce::String ("Phaser 48") + dampName[damp] + " " + polarity (p), phaser, 8, damp, p, "DAMP", 0.4f);
        for (int p : { 1, -1 }) add (f, juce::String ("Flange + phaser ") + polarity (p), phaser, 2, 7, p, "DAMP", 0.4f);
        add (s, "Diffuser", diffuser, 0, 0, 0, "STAGES", 0.35f);
        for (int db : { 6, 12 }) add (s, "Low shelf " + juce::String (db), shelf, L, db, 0, "BOOST", 0.75f);
        add (s, "Bell 12", shelf, B, 12, 0, "BOOST", 0.75f);
        for (int db : { 6, 12 }) add (s, "High shelf " + juce::String (db), shelf, H, db, 0, "BOOST", 0.75f);
        add (s, "Ring mod", ring, 1); add (s, "Ring mod x2", ring, 2);
        add (s, "Sample + hold", hold, 1); add (s, "Sample + hold inverse", hold, -1);
        add (s, "Combs", combs, 0, 0, 0, "SPREAD", 0.3f); add (s, "All-passes", allpasses, 0, 0, 0, "SPREAD", 0.5f); add (s, "Small room", room, 0, 0, 0, "DAMP", 0.5f);
        add (s, "Add bass", bassAdd, 0, 0, 0, "BASS", 0.5f);
        for (int i = 0; i < 3; ++i) add (s, "Formant " + juce::String (i + 1), formant, i, 0, 0, "VOWEL", 0.0f);
        add (s, "Band reject", reject, 0, 0, 0, "WIDTH", 0.4f);
        for (int i = 1; i <= 2; ++i) for (int o : { L, B }) add (s, "Dirty comb " + juce::String (i) + (o == L ? " low" : " band"), dirtComb, i, o, 0, "DAMP", 0.5f);
        add (s, "Scream low", svfDirt, L, 3, 0, "FAT"); add (s, "Scream band", svfDirt, B, 3, 0, "FAT");
        add (c, "Warm ladder", ladder, 24, 0, 0, "FAT"); add (c, "Acid ladder", ladder, 24, 1, 0, "FAT"); add (c, "Diode ladder", ladder, 24, 2, 0, "FAT"); add (c, "Dirty ladder", ladder, 24, 3, 0, "FAT");
        add (c, "Buzzy", svfDirt, L, 1, 0, "FAT"); add (c, "Squelchy", svfDirt, L, 2, 0, "FAT"); add (c, "Squelchy high", svfDirt, H, 2, 0, "FAT");
        add (c, "Round low", svfDirt, L, 0, 0, "FAT"); add (c, "Sharp low", plain, L, 24, 1, "FAT");
        add (c, "DJ mixer", djMixer); add (c, "String comb", stringComb, 0, 0, 0, "STRETCH", 0.3f);
        add (c, "Morph", morph, 0, 0, 0, "MORPH", 0.0f); add (c, "Wide band", wideBand, 0, 0, 0, "WIDTH", 0.4f);
        return v;
    }();
    return all;
}
int groupStart (int i) { const auto& t = types(); i = juce::jlimit (0, (int) t.size() - 1, i); while (i > 0 && t[(size_t) i - 1].group == t[(size_t) i].group) --i; return i; }
bool isDiffuser (int i) { return i >= 0 && i < (int) types().size() && types()[(size_t) i].kind == diffuser; }
static d diffuserQ (d r) { return std::exp (5.26 * r * r) / 32; }      // very wide (measured on the reference sounds, 24 Dec: 1/32) .. 6: all of it right at the cutoff

static void runType (int index, juce::AudioBuffer<float>& buf, double sr, float cutoff, float res, float drive, float shape, bool limit)
{
    const auto& t = types()[(size_t) juce::jlimit (0, (int) types().size() - 1, index)];
    const d f = cl (cutoff, 8, juce::jmin (20000.0, sr * 0.45)), r = cl (res, 0, 1), v = cl (shape, 0, 1), period = sr / f;
    const int n = buf.getNumSamples();
    const float inPeak = buf.getMagnitude (0, n);
    if (inPeak <= 0.0f) return;
    juce::AudioBuffer<float> dry; dry.makeCopyOf (buf);
    if (drive > 0.01f) { const d k = 1 + drive * 7; forEach (buf, [k] (int) { return [k] (d x) { return std::tanh (x * k) / std::tanh (k); }; }); }
    const d damp = 200 * std::pow (60.0, 1 - v);                       // DAMP: 12 kHz down to 200 Hz
    auto loopFilter = [&] (int which) { auto lo = std::make_shared<One>(), hi = std::make_shared<One>(); lo->set (damp, sr); hi->set (60 * std::pow (30.0, v), sr);
        return [=] (d x) { if (which & 1) x = lo->lp (x); if (which & 2) x -= hi->lp (x); return x; }; };
    switch (t.kind)
    {
        case plain:
            forEach (buf, [&] (int) { auto s = std::make_shared<Slope>(); s->set (t.b, t.a, f, t.c == 1 ? cl (r + 0.12, 0, 1) : r, sr); return [s] (d x) { return s->run (x); }; }); break;
        case ladder:
            forEach (buf, [&] (int) { auto s = std::make_shared<Ladder>(); s->set (f, r, t.a, t.b, sr); return [s] (d x) { return s->run (x); }; }); break;
        case multi:   // two filters at the cutoff (a pair of the same kind sits an octave and a half apart), blended
            forEach (buf, [&] (int) { auto a = std::make_shared<Slope>(), b = std::make_shared<Slope>(); const bool same = t.a == t.b; a->set (t.c, t.a, same ? f / 1.7 : f, r, sr); b->set (t.c, t.b, same ? f * 1.7 : f, r, sr);
                const bool apart = (t.a == L || t.a == H || t.a == B) && (t.b == H || t.b == B) && ! same;   // they don't pass the same things: in the middle both are fully there
                const d ga = apart ? juce::jmin (1.0, 2 - 2 * v) : 1 - v, gb = apart ? juce::jmin (1.0, 2 * v) : v; return [=] (d x) { return ga * a->run (x) + gb * b->run (x); }; }); break;
        case tri:     // from the first through the second to the third
            forEach (buf, [&] (int) { auto a = std::make_shared<Slope>(), b = std::make_shared<Slope>(), c = std::make_shared<Slope>(); a->set (t.b, t.a / 100, f, r, sr); b->set (t.b, t.a / 10 % 10, f, r, sr); c->set (t.b, t.a % 10, f, r, sr);
                return [=] (d x) { const d y0 = a->run (x), y1 = b->run (x), y2 = c->run (x); return v < 0.5 ? mix (y0, y1, v * 2) : mix (y1, y2, v * 2 - 1); }; }); break;
        case comb:    // a delay one cycle of the cutoff long: rung back into itself (comb) or laid over the sound (flange)
            forEach (buf, [&] (int) { auto l = std::make_shared<Line> ((size_t) period + 16); auto lf = loopFilter (t.b); const d fb = t.a ? r * 0.9 : 0.5 + 0.485 * r; const int sign = t.c, fl = t.a;
                return [=] (d x) { const d e = lf (l->at (period - 1)); l->push (x + sign * fb * e); return fl ? 0.5 * (x + sign * e) : (x + sign * fb * e) * std::sqrt (1 - fb * fb * 0.8); }; }); break;
        case phaser:
            forEach (buf, [&] (int) { auto ap = std::make_shared<std::vector<One>> ((size_t) t.a); for (auto& o : *ap) o.set (f, sr); auto last = std::make_shared<d> (0); auto lf = loopFilter (t.b & 3); const d fb = r * 0.92; const int sign = t.c; const bool fl = t.b == 7;
                auto l = std::make_shared<Line> ((size_t) period + 16);
                return [=] (d x) { d y = x + sign * fb * *last; for (auto& o : *ap) y = 2 * o.lp (y) - y; if (fl) { l->push (y); y = l->at (period - 1); } const d e = lf (y); *last = std::tanh (e); return 0.5 * (x + sign * e); }; }); break;
        case shelf:
            forEach (buf, [&] (int) { auto s = std::make_shared<Svf>(); auto o = std::make_shared<One>(); s->set (f, resQ (r * 0.6), sr); o->set (f, sr); const d g = std::pow (10.0, (v - 0.5) * 36 / 20) - 1; const int k = t.a, db = t.b;
                return [=] (d x) { if (db == 6) { const d l = o->lp (x); return x + g * (k == L ? l : x - l); } s->tick (x); return x + g * s->out (k); }; }); break;
        case ring:
        {
            const d w = 2 * pi * f / sr, edge = 1 + r * 12; const int times = t.a;
            forEach (buf, [&] (int) { auto i = std::make_shared<d> (0); return [=] (d x) { const d p = w * (*i)++; d m = std::tanh (std::sin (p + 0.7) * edge) / std::tanh (edge); if (times == 2) m *= std::tanh (std::sin (p * 1.5 + 0.7) * edge) / std::tanh (edge); return x * m * 1.25; }; }); break;
        }
        case hold:
            forEach (buf, [&] (int) { auto ph = std::make_shared<d> (1), h = std::make_shared<d> (0); auto seed = std::make_shared<juce::Random> (7); const d st = juce::jmin (1.0, f * 2 / sr); const int sign = t.a;
                return [=] (d x) { *ph += st; if (*ph >= 1) { *ph -= std::floor (*ph) + r * 0.8 * (seed->nextDouble() - 0.5); *h = x; } return sign > 0 ? *h : x - *h; }; }); break;
        case combs:
            forEach (buf, [&] (int) { std::vector<std::pair<std::shared_ptr<Line>, d>> ls; for (d q : { 1.0, 1.5, 2.0, 2.9 }) { const d p = juce::jmax (4.0, period / std::pow (q, v * 2)); ls.push_back ({ std::make_shared<Line> ((size_t) p + 16), p }); } const d fb = 0.4 + 0.57 * r;
                return [=] (d x) { d y = 0; for (auto& l : ls) { const d e = x + fb * l.first->at (l.second - 1); l.first->push (e); y += e; } return y * 0.35 * std::sqrt (1 - fb * fb * 0.8); }; }); break;
        case allpasses:
            forEach (buf, [&] (int) { auto a = std::make_shared<std::vector<Allpass2>> (8); for (int i = 0; i < 8; ++i) (*a)[(size_t) i].set (f * std::pow (2.0, (i - 3.5) * v * 1.2), 0.5 + 6 * r, sr); return [=] (d x) { d y = x; for (auto& o : *a) y = o.run (y); return 0.5 * (x + y); }; }); break;
        case room:
            forEach (buf, [&] (int ch) { struct C { std::shared_ptr<Line> l; d p; std::shared_ptr<One> o; }; std::vector<C> cs; const d base = cl (period * 6, sr * 0.004, sr * 0.09); for (d q : { 1.0, 1.137, 1.291, 1.478 }) { const d p = base * q * (ch ? 1.021 : 1); auto o = std::make_shared<One>(); o->set (damp, sr); cs.push_back ({ std::make_shared<Line> ((size_t) p + 16), p, o }); }
                const d fb = 0.45 + 0.5 * r; return [=] (d x) { d y = 0; for (auto& c : cs) { const d e = c.o->lp (c.l->at (c.p)); c.l->push (x + fb * e); y += e; } return x * 0.6 + y * 0.35; }; }); break;
        case bassAdd:
            forEach (buf, [&] (int) { auto s = std::make_shared<Slope>(); s->set (24, L, f, r * 0.7, sr); return [=] (d x) { return x + std::tanh (s->run (x) * (0.5 + 2.5 * v)); }; }); break;
        case formant:
        {
            static const d vowel[3][5][3] { { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } },
                                            { { 850, 1220, 2810 }, { 610, 2330, 2990 }, { 310, 2790, 3310 }, { 590, 920, 2710 }, { 370, 950, 2670 } },
                                            { { 660, 1720, 2410 }, { 490, 1350, 1690 }, { 440, 1020, 2240 }, { 640, 1190, 2390 }, { 390, 1990, 2550 } } };
            const d p = v * 3.999, tune = std::pow (f / 1000.0, 0.6); const int i = (int) p;
            forEach (buf, [&] (int) { auto s = std::make_shared<std::array<Svf, 3>>(); for (int k = 0; k < 3; ++k) (*s)[(size_t) k].set (mix (vowel[t.a][i][k], vowel[t.a][i + 1][k], p - i) * tune, 4 + 14 * r, sr); return [=] (d x) { d y = 0; const d g[] { 1.6, 1.1, 0.7 }; for (int k = 0; k < 3; ++k) { (*s)[(size_t) k].tick (x); y += g[k] * (*s)[(size_t) k].out (B); } return y * 1.5; }; }); break;
        }
        case reject:
            forEach (buf, [&] (int) { auto l = std::make_shared<Slope>(), h = std::make_shared<Slope>(); const d w = std::pow (2.0, 0.15 + v * 2.5); l->set (24, L, f / w, r * 0.7, sr); h->set (24, H, f * w, r * 0.7, sr); return [=] (d x) { return l->run (x) + h->run (x); }; }); break;
        case dirtComb:
            forEach (buf, [&] (int) { auto l = std::make_shared<Line> ((size_t) period + 16); auto s = std::make_shared<Svf>(); s->set (juce::jmin (damp * 1.5, sr * 0.4), 0.8, sr); const d fb = 0.6 + (t.a == 2 ? 0.75 : 0.5) * r, push = t.a == 2 ? 3.2 : 1.6; const int o = t.b;
                return [=] (d x) { s->tick (l->at (period - 1)); const d e = std::tanh (push * (x + fb * s->out (o))) / push * 1.15; l->push (e); return e; }; }); break;
        case svfDirt:  // a state-variable filter with something soft (0), buzzy (1), squelchy (2) or screaming (3) in its loop, run twice as fast
        {
            const d g = std::tan (pi * juce::jmin (f, sr * 0.45) / (sr * 2)); const int fl = t.b, o = t.a; const d k = fl == 3 ? 1.6 - 1.72 * r : fl == 2 ? 1.5 - 1.53 * r : 1.42 - 1.36 * r;
            forEach (buf, [=] (int) { auto z = std::make_shared<std::array<d, 2>>(); (*z)[0] = (*z)[1] = 0;
                return [=] (d x)
                {
                    d& ba = (*z)[0]; d& lo = (*z)[1]; d l = 0, b = 0, h = 0;
                    for (int two = 0; two < 2; ++two)
                    {
                        h = (x - lo - (k + g) * ba) / (1 + g * (g + k));
                        const d v1 = g * h; b = ba + v1; ba = b + v1; const d v2 = g * b; l = lo + v2; lo = l + v2;
                        ba = fl == 1 ? (std::tanh (2.2 * ba + 0.18) - 0.178) / 2.1 : fl == 2 ? ba / (1 + 0.35 * std::abs (ba)) : fl == 3 ? std::tanh (1.3 * ba) / 1.25 : std::tanh (ba);
                        lo = cl (lo, -6, 6);
                    }
                    const d y = o == L ? l : (o == H ? h : b);
                    return fl == 3 ? std::tanh (1.8 * y) / 1.3 : y;
                }; });
            break;
        }
        case djMixer:  // the cutoff's lower half closes a low pass, its upper half opens a high pass; the middle is open
        {
            const d p = std::log (f / 20) / std::log (1000.0); const bool low = p < 0.5; const d ff = low ? 20 * std::pow (1000.0, cl (p * 2 + 0.02, 0, 1)) : 20 * std::pow (1000.0, cl (p * 2 - 1, 0, 1));
            forEach (buf, [&] (int) { auto s = std::make_shared<Slope>(); s->set (24, low ? L : H, ff, 0.1 + r * 0.7, sr); const bool open = std::abs (p - 0.5) < 0.015; return [=] (d x) { return open ? x : s->run (x); }; }); break;
        }
        case diffuser:
            forEach (buf, [&] (int) { auto a = std::make_shared<std::vector<Allpass2>> ((size_t) diffuserStages ((float) v)); for (auto& o : *a) o.set (f, diffuserQ (r), sr); return [a] (d x) { for (auto& o : *a) x = o.run (x); return x; }; }); break;
        case stringComb:  // a comb whose loop stretches the overtones, like a stiff string or a bar
            forEach (buf, [&] (int) { auto a = std::make_shared<std::vector<Allpass2>> (4); for (auto& o : *a) o.set (juce::jmin (f * (3 + 9 * (1 - v)), sr * 0.4), 0.6, sr); auto l = std::make_shared<Line> ((size_t) period + 16); auto o = std::make_shared<One>(); o->set (juce::jmin (9000.0, sr * 0.4), sr); const d fb = 0.6 + 0.385 * r;
                return [=] (d x) { d e = l->at (juce::jmax (1.0, period - 2)); for (auto& q : *a) e = q.run (e); e = o->lp (e); l->push (x + fb * e); return (x + fb * e) * 0.6; }; }); break;
        case morph:
            forEach (buf, [&] (int) { auto s = std::make_shared<Svf>(); s->set (f, resQ (r), sr); const d p = v * 3; const int i = juce::jmin (2, (int) p); static constexpr int os[] { L, B, H, N }; return [=] (d x) { s->tick (x); return mix (s->out (os[i]), s->out (os[i + 1]), p - i); }; }); break;
        case wideBand:
            forEach (buf, [&] (int) { auto l = std::make_shared<Slope>(), h = std::make_shared<Slope>(); const d w = std::pow (2.0, 0.1 + v * 3); h->set (12, H, f / w, r * 0.8, sr); l->set (12, L, f * w, r * 0.8, sr); return [=] (d x) { return l->run (h->run (x)); }; }); break;
        default: break;
    }
    if (t.shape == "FAT" && v > 0.01)   // the low end a filter takes away, put back under it
        for (int ch = 0; ch < buf.getNumChannels(); ++ch) { Slope s; s.set (12, L, 110, 0, sr); auto* y = buf.getWritePointer (ch); const auto* x = dry.getReadPointer (ch); for (int i = 0; i < n; ++i) y[i] += (float) (v * s.run (x[i])); }
    // whatever the settings: no NaN, and never wildly louder than what went in
    float peak = 0.0f; for (int ch = 0; ch < buf.getNumChannels(); ++ch) { auto* y = buf.getWritePointer (ch); for (int i = 0; i < n; ++i) { if (! std::isfinite (y[i])) y[i] = 0.0f; peak = juce::jmax (peak, std::abs (y[i])); } }
    const float most = inPeak * (t.kind == shelf ? 9.0f : 2.0f);        // a shelf or a bell is asked to boost
    if (limit && peak > most) buf.applyGain (most / peak);
}
double diffuserTail (float cutoff, float res, float shape)
{
    const d f = cutoff, q = diffuserQ (res), low = 28, x = low / f;   // how late 28 Hz comes, and the sharpest place, the cutoff itself
    const d group = 1 / (pi * f * q) * (1 + x * x) / ((1 - x * x) * (1 - x * x) + x * x / (q * q)), peak = 2 * q / (pi * f);
    return juce::jmin (2.5, 0.05 + diffuserStages (shape) * juce::jmax (group, peak) * 2.2);
}
void run (int index, juce::AudioBuffer<float>& buf, double sr, float cutoff, float res, float drive, float shape) { runType (index, buf, sr, cutoff, res, drive, shape, true); }

std::vector<float> response (int type, float cutoff, float res, float shape, float wet, int bands)
{
    if (type < 4)   // the plain four, straight from their formula
    {
        std::vector<float> out;
        for (int k = 0; k < bands; ++k)
        {
            const std::complex<d> s (0, 20 * std::pow (1000.0, (d) k / (bands - 1)) / cl (cutoff, 5, 21600)); const d q = 0.6 + res * res * 14.0;
            const auto bottom = s * s + s / q + 1.0; const auto top = type == 0 ? std::complex<d> (1) : type == 1 ? s * s : type == 2 ? s / q : s * s + 1.0;
            auto h = top / bottom; if (type < 2) h *= top / (s * s + s / 0.6 + 1.0);
            out.push_back ((float) std::abs (1.0 + (h - 1.0) * (d) wet));
        }
        return out;
    }
    static constexpr int order = 14, n = 1 << order; constexpr d sr = 48000;
    static const auto noise = [] { std::vector<float> v ((size_t) n); juce::Random r (3); for (auto& x : v) x = 0.02f * (r.nextFloat() * 2 - 1); return v; }();
    static juce::dsp::FFT fft (order);
    static const auto inBins = [] { std::vector<float> a ((size_t) n * 2, 0.0f); std::copy (noise.begin(), noise.end(), a.begin()); fft.performFrequencyOnlyForwardTransform (a.data()); return a; }();
    // the noise goes round twice and the second round is measured: by then nothing starts or stops, so nothing leaks between the bands
    juce::AudioBuffer<float> b (1, n * 2); for (int twice = 0; twice < 2; ++twice) std::copy (noise.begin(), noise.end(), b.getWritePointer (0) + twice * n);
    runType (type, b, sr, cutoff, res, 0.0f, shape, false);
    std::vector<float> a ((size_t) n * 2, 0.0f); for (int i = 0; i < n; ++i) a[(size_t) i] = noise[(size_t) i] + (b.getSample (0, n + i) - noise[(size_t) i]) * wet;
    fft.performFrequencyOnlyForwardTransform (a.data());
    // per point: the average of what its stretch of frequencies gets, with fractions of the bins at both ends, so the line is smooth
    static const auto usable = [] { d m = 0; for (int i = 1; i < n / 2; ++i) m = juce::jmax (m, (d) inBins[(size_t) i]); return m * 1.0e-3; }();
    std::vector<d> sum ((size_t) n / 2 + 1, 0.0); d last = 0;
    for (int i = 0; i < n / 2; ++i) { if (inBins[(size_t) i] > usable) last = juce::square ((d) a[(size_t) i] / inBins[(size_t) i]); sum[(size_t) i + 1] = sum[(size_t) i] + last; }
    auto upTo = [&] (d x) { x = cl (x, 0, n / 2 - 1); const auto i = (size_t) x; return sum[i] + (sum[i + 1] - sum[i]) * (x - (d) i); };
    std::vector<float> out;
    for (int k = 0; k < bands; ++k)
    {
        const d mid = 20 * std::pow (1000.0, (d) k / (bands - 1)) / sr * n + 0.5, half = juce::jmax (0.75, mid * 0.5 * (std::pow (1000.0, 1.6 / (bands - 1)) - 1));
        out.push_back ((float) std::sqrt ((upTo (mid + half) - upTo (mid - half)) / (juce::jmin (mid + half, n / 2 - 1.0) - juce::jmax (mid - half, 0.0))));
    }
    if (const int k = types()[(size_t) type].kind; k == ring || k == hold)   // these move sounds to other places: only the broad shape means something
        for (int pass = 0; pass < 3; ++pass)
        {
            auto was = out; const int reach = juce::jmax (1, bands / 14);
            for (int i = 0; i < bands; ++i) { d sum = 0; int c = 0; for (int j = juce::jmax (0, i - reach); j <= juce::jmin (bands - 1, i + reach); ++j) { sum += was[(size_t) j]; ++c; } out[(size_t) i] = (float) (sum / c); }
        }
    return out;
}
// the diffuser takes nothing away, so its picture is a hill instead: where on the keyboard the sound is smeared, how wide and how much
std::vector<float> diffuserHill (float cutoff, float res, float shape, float wet, int points)
{
    std::vector<float> out; const d at = std::log (cl (cutoff, 20, 20000) / 20) / std::log (1000.0), width = 0.20 - 0.14 * res, high = (0.12 + 0.88 * std::sqrt (cl (shape, 0, 1))) * wet;
    for (int k = 0; k < points; ++k) { const d f = (d) k / (points - 1); out.push_back ((float) (0.42 + 0.72 * high * std::exp (-std::pow ((f - at) / width, 2)))); }
    return out;
}
}
