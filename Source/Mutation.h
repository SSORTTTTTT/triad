#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>

// MUTATE (0.29.0): a new version of the preset that is open. Worked out from a snapshot of it (what undo keeps), always from the original, so nothing here touches the sound: the processor takes the result over in place.
// The rules are Thomas's (30 December 2026): AMOUNT is the master (how far, how many), SOFT TO HARSH the direction, CHAOS what may change: to 25 % the knobs, to 50 % the LFO shapes too, to 75 % the effects' modes, over that the effects themselves; in its
// quarter each builds up, past it it is at full strength. A kept (locked) band is not touched, neither are the crossovers and the inside of other companies' plug-ins (only their mix); a band's volume moves 3 dB at most.
namespace triad::mutation
{
enum Part { knobs = 0, shapes, modes, effects, numParts };
struct Choice
{
    float amount = 0.35f, harsh = 0.25f, chaos = 0.12f;     // 0..1
    bool own = false;                                        // the four were picked by hand: CHAOS no longer turns them on and off
    std::array<bool, numParts> on { true, false, false, false };
    bool time = true, volume = false;                        // Triad Time's TIME pattern, its VOLUME pattern
    bool does (int part) const { return own ? on[(size_t) part] : part <= juce::jlimit (0, 3, (int) (chaos * 4.0f)); }
    float strength (int part) const { return juce::jlimit (0.0f, 1.0f, (chaos - 0.25f * (float) part) * 4.0f); }   // in its quarter
    float reach() const;                                     // how far a knob may move, 0..1 of its way
    juce::String toText() const; static Choice fromText (const juce::String&);   // as the settings keep it ("": the stock one)
};
struct Result
{
    std::unique_ptr<juce::XmlElement> state;                 // a snapshot, as undo's
    std::vector<std::pair<int, int>> touched;                // chain (as the processor counts them) and slot: what lights up
    int numKnobs = 0, numShapes = 0, numModes = 0, numEffects = 0;
};
// mayTouch: by chain (0.. the bands, triad::maxBands PRE, + 1 POST).
Result mutate (const juce::XmlElement& original, const Choice&, const std::function<bool (int chain)>& mayTouch, juce::Random&);
float hardness (const juce::String& type, const juce::String& mode);   // how hard a mode sounds, 0..1 (tests)
}
