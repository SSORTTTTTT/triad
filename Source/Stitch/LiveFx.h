#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_data_structures/juce_data_structures.h>
#include <memory>
#include <vector>

// Sound Stitch's effects, live (v24). Sound Stitch renders a whole sound at once; Triad plays block by block. Here each
// effect keeps its memory between blocks, its knobs may move while it plays (Triad's LFOs and Matrix), and nothing is
// allocated after prepare(). The curves, filters and knobs themselves are Sound Stitch's own code (LiveFx.cpp includes
// its Effects.cpp), so there is one copy of them.
namespace triad::live
{
struct Knob { juce::String name; float min = 0, max = 1, def = 0; };
class Effect
{
public:
    virtual ~Effect() = default;
    virtual void prepare (double sampleRate) = 0;             // message thread; also clears the memory
    virtual void process (juce::AudioBuffer<float>&) = 0;     // stereo, any block size
    virtual int latency() const { return latencyIn (mode); }
    virtual int latencyIn (int) const { return 0; }           // for an effect where it depends on the mode (after prepare())
    // Message thread. Things that are set, not moved by LFOs: a band of the EQ (on, kind), a drawn curve, a space.
    virtual void setOption (int, int) {}
    virtual void setTree (const juce::ValueTree&) {}
    // Message thread, a few times a second, with every knob's plain value: work too heavy for the audio thread starts here.
    virtual void service (const std::vector<float>&) {}
    // The Multiband: how loud its lanes were before anything was done to them, sixty times a second (High, Mid, Low): those since the last call, at most `most`.
    virtual int laneLevels (float*, int) { return 0; }
    void setOffline (bool o) noexcept { offline = o; }        // a bounce: there is time to wait for such work
    virtual void setSong (bool /*plays*/, double /*beat*/, double /*bpm*/) noexcept {}   // audio thread, before process(): where the song stands (the Delay's Reverse cuts on its beats)
    const std::vector<Knob>& knobs() const noexcept { return list; }
    const juce::StringArray& modes() const noexcept { return modeNames; }
    void setKnob (int i, float v) noexcept { if (i >= 0 && i < (int) list.size()) target[(size_t) i] = juce::jlimit (list[(size_t) i].min, list[(size_t) i].max, v); }
    void setMode (int m) noexcept { mode = juce::jlimit (0, juce::jmax (0, modeNames.size() - 1), m); }
protected:
    static constexpr int hop = 32;                            // knobs glide in steps this long
    void addKnob (Knob);
    void startKnobs (double sampleRate);                      // they stand where they are set
    bool glide (int samples);                                 // on their way, true while any still moves
    std::vector<Knob> list;
    juce::StringArray modeNames;
    std::vector<float> target, now;
    int mode = 0;
    bool offline = false;
    double rate = 48000.0;
};
juce::StringArray names();                                    // what there is a live form of so far
std::unique_ptr<Effect> create (const juce::String& name);
}
