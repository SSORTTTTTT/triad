#pragma once
#include <algorithm>
#include <cmath>

// The Multiband's rules (0.28.0; Thomas, 28 Dec 2026): three lanes, and each of them is Clean, Punchy, Glue or OTT. Triad and
// Sound Stitch use this very file, so that both sound the same: change it in Triad first, then copy it to SoundStitch/Source.
// Nothing here needs JUCE. Levels are in dB, lanes count as they stand on the page: 0 High, 1 Mid, 2 Low.
namespace multilanes
{
enum Mode { clean = 0, punchy, glue, ott };
inline constexpr const char* names[] { "Clean", "Punchy", "Glue", "OTT" };
inline constexpr const char* mixed = "Each its own";              // what stands on top when the lanes differ
inline constexpr double lowSplit = 120.0, highSplit = 2500.0;     // Hz, as before

struct Knobs { double depth = 0.6, time = 1.0, upward = 1.0, downward = 1.0; };   // 0..1, 0.1..2, 0..2, 0..2

// UPWARD lifts what is quiet: that is what OTT is. The other three only hold down what is loud, like the Compressor.
inline bool lifts (int mode) { return mode == ott; }
// How much of what is over the HOLD line goes away. Clean, Punchy and Glue: as the knobs come, 0.75 (4 : 1, the Compressor's own).
inline double share (int mode, const Knobs& k) { return mode == ott ? std::min (0.97, 0.9 * k.depth * k.downward) : std::min (0.95, 1.25 * k.depth * k.downward); }
// What comes out for a level going in, once it has settled. The pictures draw with it.
inline double held (int mode, const Knobs& k, double db, double hold, double lift)
{
    if (db > hold) return db - (db - hold) * share (mode, k);
    lift = std::min (lift, hold); if (! lifts (mode) || db >= lift) return db;
    return db + std::min (30.0, (lift - db) * std::min (0.92, 0.72 * k.depth * k.upward)) * std::clamp ((db + 84.0) / 24.0, 0.0, 1.0);   // (never the noise under everything)
}
// Louder again. As the knobs come: 3.9 dB in OTT, 3 dB in the others (the Compressor's GAIN as it comes).
inline double makeUp (int mode, const Knobs& k) { return (mode == ott ? 6.5 : 5.0) * k.depth * std::min (1.0, k.downward); }

struct Times { double attack, release; };   // ms
inline Times times (int mode, int lane, double time)
{
    constexpr double ottIn[] { 5.0, 11.0, 26.0 }, ottOut[] { 90.0, 130.0, 210.0 };   // high, mid, low
    constexpr double in[] { 2.0, 12.0, 25.0 }, out[] { 80.0, 120.0, 300.0 };         // the Compressor's Clean, Punchy, Glue
    constexpr double size[] { 0.7, 1.0, 2.2 };                                       // the highs faster, the lows slower: a fast one bends a low note
    if (mode == ott) return { ottIn[lane] * time, ottOut[lane] * time };
    return { in[mode] * size[lane] * time, out[mode] * size[lane] * time };
}

// One lane while it plays: next() gets how loud the lane is at this moment (the louder of left and right, 0..1 and more) and says by how
// many dB to turn it up or down, the make-up included, the lane's own GAIN not. Another mode while it plays goes across, without a tick.
class Lane
{
public:
    void prepare (double sampleRate, int which) { rate = sampleRate; lane = which; reset(); }
    void reset() { env = peak = g = seam = last = 0; heard = false; }
    void set (int newMode, const Knobs& k)
    {
        if (newMode != mode) { mode = newMode; crossing = heard; }
        knobs = k; const auto t = times (mode, lane, k.time); a = fall (t.attack); r = fall (t.release); peakFall = fall (lane == 2 ? 22.0 : 6.0); seamFall = fall (8.0); up = makeUp (mode, k);
    }
    double next (double loud, double hold, double lift)
    {
        env = loud > env ? loud + (env - loud) * a : loud + (env - loud) * r; peak = std::max (loud, peak * peakFall); double want;
        if (mode == ott) { const double db = 20.0 * std::log10 (std::max (1.0e-6, peak)), to = held (mode, knobs, db, hold, lift) - db; g = to < g ? to + (g - to) * a : to + (g - to) * r; want = g + up; }
        else { const double db = 20.0 * std::log10 (std::max (1.0e-6, env)); g = held (mode, knobs, db, hold, lift) - db; want = g + up; }
        if (crossing) { seam = last - want; crossing = false; }
        heard = true; last = want + seam; seam = std::abs (seam) < 1.0e-4 ? 0.0 : seam * seamFall; return last;
    }
private:
    double fall (double ms) const { return std::exp (-1.0 / (ms * 0.001 * rate)); }
    Knobs knobs; double rate = 48000.0, a = 0, r = 0, peakFall = 0, seamFall = 0, up = 0, env = 0, peak = 0, g = 0, seam = 0, last = 0; int mode = clean, lane = 0; bool heard = false, crossing = false;
};

// A sound saved before (no lane has a mode of its own there): its mode 0 was OTT, its mode 1 Gentle, the same with 55 % of DEPTH and twice
// the TIME. It becomes OTT in all three lanes and sounds as it did (TIME ends at 200 %).
inline void fromBefore (int oldMode, double& depth, double& time) { if (oldMode == 1) { depth *= 0.55; time = std::min (2.0, time * 2.0); } }
}
