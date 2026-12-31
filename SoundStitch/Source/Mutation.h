#pragma once
#include <juce_core/juce_core.h>
#include <array>
// V19 (30 Dec, 07:23): MUTATE, a new version of the preset that is open: what its menu says (955). Never more or other effects, never the cuts, the key or the volume matching
namespace ss::mutation
{
struct Choice
{
    float amount = 0.35f, harsh = 0.25f;                       // how many knobs move and how far; where the changes lean
    bool knobs = true, modes = true, sounds = true;            // what a click changes
    std::array<bool, 3> on { true, true, true };               // the effects of Sound A, of Sound B, after both: off = locked
    std::array<bool, 2> bring { true, true };                  // which of the two sounds are replaced
    bool own = false;                                          // one's own files may be among the new ones
    bool brings (int side) const { return sounds && bring[(size_t) side]; }
    juce::String toText() const { juce::String b; for (bool x : { knobs, modes, sounds, on[0], on[1], on[2], bring[0], bring[1], own }) b << (x ? "1" : "0"); return juce::String (amount, 3) + " " + juce::String (harsh, 3) + " " + b; }
    static Choice fromText (const juce::String& s)             // "": the stock one
    {
        Choice c; const auto t = juce::StringArray::fromTokens (s, " ", {}); if (t.size() < 3 || t[2].length() < 9) return c; c.amount = juce::jlimit (0.0f, 1.0f, t[0].getFloatValue()); c.harsh = juce::jlimit (0.0f, 1.0f, t[1].getFloatValue());
        const auto at = [&] (int i) { return t[2][i] == '1'; }; c.knobs = at (0); c.modes = at (1); c.sounds = at (2); c.on = { at (3), at (4), at (5) }; c.bring = { at (6), at (7) }; c.own = at (8); return c;
    }
};
}
// ---- What a click does ----
#include "Engine.h"
namespace ss::mutation
{
struct Result { std::vector<std::pair<int, int>> touched; int knobs = 0, modes = 0; };   // touched: whose effects (0 Sound A, 1 Sound B, 2 after both) and which one: what lights up
// New settings for the effects of one of the three lists. probe: what goes into them (a second of it): a version that disappears, blows up or is much louder or quieter than the one before is thrown away and another one made
Result mutate (Chain&, int whose, const Choice&, juce::Random&, double bpm, const juce::AudioBuffer<float>& probe, double sampleRate);
float hardness (const juce::String& type, const juce::String& mode);                      // how hard a mode sounds, 0..1
}
