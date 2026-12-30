#pragma once
#include "Effects.h"
#include "MultiLanes.h"

// The Multiband's knobs and types, as Triad has them (0.28.0). 0 to 14 are class Multiband's in SoundStitch/Source/Effects.cpp; 15 to 17 are each lane's own
// type (MultiLanes.h), and they are what counts: the type on top only sets all three. Its sound is in LiveFx.cpp, its page in StitchFace.cpp.
namespace triad::live
{
class LaneMultiband final : public ss::Effect
{
public:
    enum { depth = 0, time, upward, in, out, downward, gain0, lift0 = 9, hold0 = 12, mode0 = 15, count = 18 };   // (lanes: 0 High, 1 Mid, 2 Low)
    LaneMultiband() : Effect ("Multiband")
    {
        using U = ss::Unit; for (const char* n : multilanes::names) modes.add (n);
        addParam ("DEPTH", 0, 1, 0.6f, U::percent); addParam ("TIME", 0.1f, 2, 1, U::percent); addParam ("UPWARD", 0, 2, 1, U::percent); addParam ("IN", -24, 24, 0, U::db); addParam ("OUT", -24, 24, 0, U::db); addParam ("DOWNWARD", 0, 2, 1, U::percent);
        for (auto n : { "HIGH GAIN", "MID GAIN", "LOW GAIN" }) addParam (n, -24, 24, 0, U::db);
        for (auto n : { "HIGH LIFT", "MID LIFT", "LOW LIFT" }) { addParam (n, -60, -6, -32, U::db); params.back().hidden = true; }
        for (auto n : { "HIGH HOLD", "MID HOLD", "LOW HOLD" }) { addParam (n, -48, 0, -19, U::db); params.back().hidden = true; }
        for (auto n : { "HIGH MODE", "MID MODE", "LOW MODE" }) { addParam (n, 0, (float) (multilanes::numModes - 1), 0, U::percent); params.back().hidden = true; }
        knobOrder = { depth, time, upward, downward, in, out, gain0, gain0 + 1, gain0 + 2 }; mainKnob = depth;
    }
    static int asMode (float v) { return juce::jlimit (0, multilanes::numModes - 1, juce::roundToInt (v)); }
    int lane (int k) const { return asMode (p (mode0 + k)); }
    bool same() const { return lane (0) == lane (1) && lane (1) == lane (2); }
    bool lifts() const { return multilanes::lifts (lane (0)) || multilanes::lifts (lane (1)) || multilanes::lifts (lane (2)); }
    // OTT's lines stand lower (0.30.0, Sound Stitch V18: measured on the one everybody knows); lines that were moved by hand stay, and a song keeps its own.
    void typeChosen (int m) override { m = juce::jlimit (0, multilanes::numModes - 1, m); for (int k = 0; k < 3; ++k) ss::multiband::standLines (*this, k, m); Effect::typeChosen (m); for (int k = 0; k < 3; ++k) params[(size_t) (mode0 + k)].value = (float) mode; }
    void laneChosen (int k, int m) { m = juce::jlimit (0, multilanes::numModes - 1, m); ss::multiband::standLines (*this, k, m); params[(size_t) (mode0 + k)].value = (float) juce::jlimit (0, multilanes::numModes - 1, m); if (same()) mode = lane (0); }
    juce::String knobName (int i) const override { return i >= gain0 && i < gain0 + 3 ? "GAIN" : Effect::knobName (i); }
    juce::String knobText (int i, const ss::Param& at) const override { return i >= mode0 ? juce::String (multilanes::names[asMode (at.value)]) : Effect::knobText (i, at); }
    multilanes::Knobs knobs() const { return { p (depth), p (time), p (upward), p (downward) }; }
    void process (juce::AudioBuffer<float>&, double) override {}   // (Triad plays it live)
};
}
