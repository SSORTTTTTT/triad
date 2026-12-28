#pragma once
#include <algorithm>
#include <cmath>

// The Multiband's rules (Thomas, 28 and 29 December 2026): three lanes, and each of them is Clean, Punchy, Glue, Gentle or OTT. Triad and Sound
// Stitch share this file and MultiLanesArt.h, so that both sound and look the same: Triad's branch has the original, Sound Stitch exact copies.
// Change them only in Triad, with "MultiLanes" in the commit's title. Nothing here needs JUCE.
// The settings, in both plug-ins: 0 to 14 as class Multiband in SoundStitch/Source/Effects.cpp has them, then 15 HIGH MODE, 16 MID MODE, 17 LOW
// MODE (the numbers below). A new one starts in Clean, all three. Levels are in dB; lanes count as they stand on the page: 0 High, 1 Mid, 2 Low.
namespace multilanes
{
enum Mode { clean = 0, punchy, glue, gentle, ott }; inline constexpr int numModes = 5;
inline constexpr const char* names[] { "Clean", "Punchy", "Glue", "Gentle", "OTT" };
inline constexpr const char* mixed = "Each its own";              // what stands on top when the lanes differ
inline constexpr double lowSplit = 120.0, highSplit = 2500.0;     // Hz, as before

struct Knobs { double depth = 0.6, time = 1.0, upward = 1.0, downward = 1.0; };   // 0..1, 0.1..2, 0..2, 0..2

// UPWARD lifts what is quiet: that is what OTT and Gentle do. The other three only hold down what is loud, like the Compressor.
inline bool lifts (int mode) { return mode == ott || mode == gentle; }
// Gentle: OTT with 55 % of DEPTH and twice the time, as it always was.
inline double depthOf (int mode, const Knobs& k) { return mode == gentle ? k.depth * 0.55 : k.depth; }
// How much of what is over the HOLD line goes away. Clean, Punchy and Glue: as the knobs come, 0.75 (4 : 1, the Compressor's own).
inline double share (int mode, const Knobs& k) { return lifts (mode) ? std::min (0.97, 0.9 * depthOf (mode, k) * k.downward) : std::min (0.95, 1.25 * k.depth * k.downward); }
// What comes out for a level going in, once it has settled. The pictures draw with it.
inline double held (int mode, const Knobs& k, double db, double hold, double lift)
{
    if (db > hold) return db - (db - hold) * share (mode, k);
    lift = std::min (lift, hold); if (! lifts (mode) || db >= lift) return db;
    return db + std::min (30.0, (lift - db) * std::min (0.92, 0.72 * depthOf (mode, k) * k.upward)) * std::clamp ((db + 84.0) / 24.0, 0.0, 1.0);   // (never the noise under everything)
}
// Louder again. As the knobs come: 3.9 dB in OTT, 2.1 dB in Gentle, 3 dB in the others (the Compressor's GAIN as it comes).
inline double makeUp (int mode, const Knobs& k) { return (lifts (mode) ? 6.5 : 5.0) * depthOf (mode, k) * std::min (1.0, k.downward); }

struct Times { double attack, release; };   // ms
inline Times times (int mode, int lane, double time)
{
    constexpr double ottIn[] { 5.0, 11.0, 26.0 }, ottOut[] { 90.0, 130.0, 210.0 };   // high, mid, low
    constexpr double in[] { 2.0, 12.0, 25.0 }, out[] { 80.0, 120.0, 300.0 };         // the Compressor's Clean, Punchy, Glue
    constexpr double size[] { 0.7, 1.0, 2.2 };                                       // the highs faster, the lows slower: a fast one bends a low note
    if (lifts (mode)) { const double t = mode == gentle ? 2.0 * time : time; return { ottIn[lane] * t, ottOut[lane] * t }; }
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
        if (lifts (mode)) { const double db = 20.0 * std::log10 (std::max (1.0e-6, peak)), to = held (mode, knobs, db, hold, lift) - db; g = to < g ? to + (g - to) * a : to + (g - to) * r; want = g + up; }
        else { const double db = 20.0 * std::log10 (std::max (1.0e-6, env)); g = held (mode, knobs, db, hold, lift) - db; want = g + up; }
        if (crossing) { seam = last - want; crossing = false; }
        heard = true; last = want + seam; seam = std::abs (seam) < 1.0e-4 ? 0.0 : seam * seamFall; return last;
    }
private:
    double fall (double ms) const { return std::exp (-1.0 / (ms * 0.001 * rate)); }
    Knobs knobs; double rate = 48000.0, a = 0, r = 0, peakFall = 0, seamFall = 0, up = 0, env = 0, peak = 0, g = 0, seam = 0, last = 0; int mode = clean, lane = 0; bool heard = false, crossing = false;
};

// A sound saved before (no lane has a mode of its own there): its mode 0 was OTT, its mode 1 Gentle. The same in all three lanes, and it sounds as it did.
inline int fromBefore (int oldMode) { return oldMode == 1 ? gentle : ott; }
}
