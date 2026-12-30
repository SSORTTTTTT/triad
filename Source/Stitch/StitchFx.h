#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "LiveFx.h"
#include "StitchFace.h"

// Sound Stitch's effects inside Triad (v24): one of them as a plug-in in Triad's built-in format, so it loads, saves,
// reloads, is bypassed, mixed and dragged like any other effect, and its knobs are listed for the LFOs and the Matrix.
// The sound is LiveFx, what it shows is StitchFace (both Sound Stitch's own code); this is only what holds them together.
namespace triad::live { void menusKnowEffects(); }   // the menus draw the built-in effects' icons (InkMenu)
class StitchFx final : public juce::AudioPluginInstance, private juce::Timer, private juce::AsyncUpdater
{
public:
    explicit StitchFx (const juce::String& type);              // "Distortion", "EQ" ... (triad::live::names())
    ~StitchFx() override;

    static constexpr const char* prefix = "triad:fx:";
    static juce::String identifierOf (const juce::String& type);
    static juce::String typeOf (const juce::String& identifier);   // empty: none of these
    static juce::PluginDescription makeDescription (const juce::String& type);
    // The effect menu's headings, each with its effects.
    static const std::vector<std::pair<juce::String, juce::StringArray>>& groups();

    // ---- For its window (message thread) ----
    const juce::String& type() const noexcept { return kind; }
    triad::live::Face& face() noexcept { return *shown; }
    float getLoudness() const noexcept { return loudness.load(); }   // (tests)
    int numKnobs() const noexcept { return (int) knobs.size(); }
    juce::AudioProcessorParameter& knob (int i) const { return *getParameters()[i]; }
    void moveKnob (int i, float normalised);                   // by hand: a note value is let go
    void resetKnob (int i);
    int note (int i) const noexcept { return notes[(size_t) i].load(); }   // 0: as set, 1..18 a note value
    void setNote (int i, int note);
    float shownPlace (int i) const;                            // where its knob stands: with a note value at that note's place, and what an LFO adds from there
    void chooseMode (int);
    void chooseLane (int lane, int mode);                      // the Multiband: one lane's type
    void chooseSpace (int);
    void chooseShape (int);                                    // the Waveshaper: one of its curves
    void setWord (int knob, float plain);                      // a word that was clicked: the value it stands for
    bool loadSpace (const juce::File&, juce::String& whyNot);
    void chooseExtra (int);
    void pictureEdited();                                      // its picture was worked with the mouse
    bool follow();                                             // the face as the knobs stand now (LFOs move them); true: something moved
    void listen (bool on) { listening = on; }                  // the window is open: keep the last moment of sound for it
    const juce::AudioBuffer<float>& heard();
    double heardRate() const noexcept { return rate; }

    // ---- AudioProcessor ----
    const juce::String getName() const override { return kind; }
    void prepareToPlay (double sampleRate, int maximumBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    double getTailLengthSeconds() const override;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    void fillInPluginDescription (juce::PluginDescription& d) const override { d = makeDescription (kind); }

private:
    class Knob;
    void timerCallback() override { serve(); }
    void handleAsyncUpdate() override;
    void tellLatency();                                        // Flanger: Through-zero needs a moment, Classic none
    void serve();                                              // the knobs' plain values for work that is too heavy for the audio thread
    float plainNow (int i, double bpm) const;                  // any thread, no allocation
    void options (const triad::live::Face&);
    void push();                                               // the face's knobs, type and settings to the sound
    void keep();                                               // what is saved, as it is now
    juce::String kind;
    std::unique_ptr<triad::live::Face> shown;                  // message thread (plain() and normalise(): any)
    std::unique_ptr<triad::live::Effect> live;
    std::vector<Knob*> knobs;
    std::unique_ptr<std::atomic<int>[]> notes;
    std::unique_ptr<std::atomic<float>[]> noteAt;              // where the knob stood when its note value was chosen (an LFO moves it from there)
    std::vector<float> facePlace;                              // what the face was last given, to see what its picture changed
    std::atomic<int> mode { 0 }; std::atomic<float> times { 1.0f };   // times: what the first knob's value is multiplied by (the Chorus's 60s)
    float speedOf (int i) const noexcept { return i == 0 ? times.load (std::memory_order_relaxed) : 1.0f; }
    std::atomic<double> bpm { 120.0 };
    double rate = 48000.0;
    juce::AudioBuffer<float> pair;                             // a mono track goes through as two equal sides
    juce::CriticalSection stateLock;
    juce::ValueTree kept, arriving;                            // guarded by stateLock
    // The last moment of sound that came in, for pictures that show it.
    static constexpr int ringSize = 8192;
    std::unique_ptr<std::atomic<float>[]> ring[2];
    std::atomic<juce::uint32> ringAt { 0 };
    std::atomic<bool> listening { false };
    std::atomic<int> notesHeard { 0 };                         // starts of notes in it, for the pictures
    std::atomic<float> loudness { 0.0f };                      // how loud it is right now: some of the Distortion's pictures follow it
    float loud = 0.0f; int sinceNote = 0;                      // (audio thread)
    juce::uint32 lastRead = 0;
    juce::AudioBuffer<float> moment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StitchFx)
};
