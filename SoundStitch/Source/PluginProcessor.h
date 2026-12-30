#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "Tones.h"
#include "Mutation.h"
#include "SoundSet.h"
#include <set>
#include <optional>
#include <future>
#include <functional>

// Sound Stitch as an instrument: the stitched sound is rendered in the background whenever something changes, and
// plays on MIDI notes (C3 / note 60 = the sound as rendered) and on the PLAY button.
class SoundStitchProcessor final : public juce::AudioProcessor,
                                   public juce::ChangeBroadcaster,
                                   private juce::Thread,
                                   private juce::AsyncUpdater
{
public:
    SoundStitchProcessor();
    ~SoundStitchProcessor() override;

    // ---- the model (message thread) ----
    const ss::Sound& getSound (int index) const { return sounds[(size_t) juce::jlimit (0, 1, index)]; }
    bool loadSound (int index, const juce::File&, juce::String& error);
    void clearSound (int index);
    void swapSounds();                              // the SWAP button: A <-> B (each keeps its own effects)
    void swapBlend();                               // BLEND: carrier <-> modulator (A x B <-> B x A)
    ss::Settings& editSettings() { return settings; }
    const ss::Settings& getSettings() const { return settings; }
    void settingsChanged();                         // call after editing settings: re-renders in the background
    // Edits the settings while the render thread is kept out, then re-renders.
    template <typename Fn> void edit (Fn&& fn)
    {
        checkpoint();
        {
            const juce::ScopedLock sl (modelLock);
            fn (settings);
        }
        settingsChanged();
    }

    // ---- editing the waveforms (Edison style). index 0 = Sound A, 1 = Sound B, 2 = the combined sound ----
    void applyWaveEdit (int index, const ss::Edit&);
    // Copies [a, b) seconds of a waveform to the clipboard (the combined sound as last rendered).
    bool copyToClipboard (int index, double a, double b);
    bool hasClipboard() const { return clipboard != nullptr; }
    ss::Edit makePaste (double a, double b) const;   // an insert edit with the clipboard (replaces a..b when b > a)
    const std::vector<ss::Edit>& getCombinedEdits() const { return combinedEdits[(size_t) juce::jlimit (0, 1, settings.mode)]; }
    void clearCombinedEdits();

    // ---- undo (every change to the sounds, the settings and the edits) ----
    void undo();
    void redo();
    void undoToggle();          // ⌘Z, FL Studio style: undo the last change, again to bring it back
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }
    void checkpoint (bool force = false);   // remember the state before a change (changes within 0.5 s merge)
    int getSoundVersion (int i) const { return soundVersion[(size_t) juce::jlimit (0, 1, i)]; }
    void setSoundForTests (int index, const ss::Sound&);

    // ---- the result ----
    struct RenderInputs;
    struct Rendered
    {
        juce::AudioBuffer<float> audio;
        double sampleRate = 44100.0;
        ss::RenderInfo info;
        int version = 0;
        // V12: what rings on after the note is let go (the reverbs' and delays' part of `audio`; empty: nothing rings), and what it takes to
        // make the sound again for a note that stops early
        juce::AudioBuffer<float> ringing;
        std::shared_ptr<const RenderInputs> made;
        bool rings() const { return ringing.getNumSamples() > 0; }
    };
    struct RenderInputs { ss::Sound a, b; ss::Settings s; std::vector<ss::Edit> edits; bool hq = false; ss::Measured as; int length = 0; float levelGain = 1.0f; };
    std::shared_ptr<const Rendered> getRenderedResult() const;
    const juce::AudioBuffer<float>& getRendered() const;     // tests
    void renderNow();                                        // tests: render on this thread
    juce::AudioBuffer<float> renderForExport (double sampleRate);
    bool isRendering() const noexcept { return busy.load(); }

    // ---- playback ----
    void preview (bool start);
    bool isPreviewing() const noexcept { return previewOn.load(); }
    double getPlayPosition() const noexcept { return playPos.load(); }   // seconds into the result, < 0 when silent
    std::atomic<bool> loop { false }, gate { true }, hq { false };
    double getHostRate() const noexcept { return hostRate.load(); }

    // ---- presets (the settings and effects, not the sounds) ----
    static juce::File presetFolder(); static juce::File& presetFolderForTests();   // (somewhere else than the real one)
    static juce::File exportFolder();
    bool savePreset (const juce::String& name, const juce::File& in = {}, bool withFiles = false);   // V18 withFiles: the two sounds are kept in it, and everything as it stands on the pages (his "Save preset with files included"); otherwise the effects only. in: one of the folders in presetFolder() (none: that one itself)
    bool matchLoudness (int which);           // V19: this sound becomes as loud as the other one, to the ear: its volume moves, nothing else. One step in Undo
    static bool wholeSemitones();             // the user's own "Tuning"
    bool loadPreset (const juce::File&);
    void initPreset();                        // V13: no effects
    // ---- V19: MUTATE (30 Dec, 07:23): a new version of the preset that is open, put in, one step in Undo, and saved by itself ----
    struct Mutated { bool any = false, saved = false; juce::String name, where, original; std::vector<std::pair<int, int>> touched; std::array<bool, 2> brought { false, false }, own { false, false }; };   // touched: whose effects and which; brought: a new Sound A, B; own: it stayed, because it is one of the user's files
    Mutated mutate (const ss::mutation::Choice&, juce::int64 seed = 0);   // always from the original, or from what was changed by hand since. What is locked stays as it is now
    void mutateLater (const ss::mutation::Choice&, std::function<void (const Mutated&)> done);   // the same, without holding up the window: what a click does
    bool mutateLeaves (int side, const ss::mutation::Choice& c) { if (c.own) return false; const auto& s = mutateOriginal().isNotEmpty() && from->sounds[(size_t) side] != nullptr ? *from->sounds[(size_t) side] : sounds[(size_t) side]; return s.loaded() && s.set.isEmpty(); }   // one's own file: it is never replaced unless the switch is on
    bool mutateBack();                        // the original again
    juce::String mutateOriginal();            // what a mutation that is open now came from ("": none is)
    static juce::File mutationFolder() { return presetFolder().getChildFile ("Mutations"); } static juce::String mutationDay (juce::Time);   // "12-30-26 Mutations"
    static juce::File& ownListForTests();     // where the user's own sounds are remembered (only their places: for "Use my own files in the set")
    // V13: presets hold effects only: the three lists. The ones that come with it, then one's own files; -1: none of them (Init)
    bool loadFactory (int index);
    void resetAll();                          // every setting as it comes
    juce::String currentPreset; juce::File currentPresetFile;   // (the file, where it is one of one's own and it is known)
    juce::String exportName = "Sound Stitch 01";
    int exportBits = 32;           // (float: what is louder than 0 dB is kept)
    double exportRate = 48000.0;   // 0: the project's rate (the standard, his wish of 29 December: 32-bit float, 48 kHz). Drag to DAW is always 32-bit float at the project's rate, whatever this says: the file is what the plug-in plays

    // ---- AudioProcessor ----
    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Sound Stitch"; }
    bool acceptsMidi() const override { return true; }
    bool supportsMPE() const override { return true; }   // Ableton: "Enable MPE Mode" on the plugin sends each note on its own channel
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return tailLength.load(); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

private:
    void run() override;
    void handleAsyncUpdate() override { sendChangeMessage(); }
    std::shared_ptr<Rendered> doRender (double sampleRate);
    void bringOver();
    static juce::AudioBuffer<float> renderPass (const RenderInputs&, double sampleRate, const ss::RenderPass&, ss::RenderInfo*);   // with the edits, before the level stage
    std::atomic<double> tailLength { 0.0 }, hostBpm { 120.0 };
    std::atomic<bool> tempoMoved { false };
public:
    double getBpm() const noexcept { return hostBpm.load(); }
    std::atomic<int> notesPlayed { 0 };   // (the pictures flash with every note)
    std::atomic<float> loudness { 0.0f };  // how loud it comes out right now (the pictures follow it)
    ss::Tones tones;                       // V15: and how loud its lows, mids and highs are
    void setBpmForTests (double b) { hostBpm = b; tempoMoved = true; }
private:
    juce::ValueTree stateTree (bool withSounds, bool byName = false) const;
    void applyStateTree (const juce::ValueTree&, bool withSounds);

    struct Snapshot
    {
        juce::ValueTree settings;
        std::array<std::shared_ptr<const ss::Sound>, 2> sounds;
        std::array<std::vector<ss::Edit>, 2> edits;
        juce::String preset; juce::File file; bool files = false;   // V19: and which preset it was
    };
    Snapshot snapshot();
    void restore (const Snapshot&);
    std::vector<Snapshot> undoStack, redoStack;
    std::array<std::shared_ptr<const ss::Sound>, 2> soundCache;
    std::array<int, 2> soundVersion { 0, 0 }, cachedVersion { -1, -1 };
    double lastCheckpoint = 0;
    bool toggledBack = false;
    struct From { std::array<ss::Chain, 3> chains; std::array<std::shared_ptr<const ss::Sound>, 2> sounds; juce::String name; juce::File file; bool files = false; juce::int64 stamp = 0; std::set<juce::int64> made; juce::StringArray heard; };   // V19: what the mutations are made from; made: the ones that came of it; heard: the last new sounds, so they do not come again at once
    std::optional<From> from; std::pair<int, juce::String> fromNow { -1, {} }; bool presetFiles = false; juce::int64 stamp (const Snapshot&) const; static ss::Sound anotherSound (ss::soundset::Kind, bool own, juce::Random&, const juce::String& notThis, const juce::StringArray& heard);
    struct Mutation { ss::mutation::Choice c; ss::Settings s; std::array<ss::Chain, 3> chains; std::array<std::shared_ptr<const ss::Sound>, 2> sounds, now, next; juce::StringArray heard; double bpm = 120; juce::int64 seed = 0, here = 0; Mutated out; };   // chains, sounds: the original's; now: the two that are there; next: the ones after it
    std::unique_ptr<Mutation> beginMutation (const ss::mutation::Choice&, juce::int64 seed); static void makeMutation (Mutation&); Mutated endMutation (Mutation&); std::future<void> mutateWork; bool mutating = false; std::unique_ptr<std::pair<ss::mutation::Choice, std::function<void (const Mutated&)>>> waiting; void rememberOwn (const juce::File&) const;
    std::array<std::vector<ss::Edit>, 2> combinedEdits;   // per mode: STITCH, BLEND
    std::shared_ptr<const juce::AudioBuffer<float>> clipboard;
    double clipboardRate = 44100.0;

    std::array<ss::Sound, 2> sounds;
    ss::Settings settings;
    juce::CriticalSection modelLock;               // the render thread copies the model under it
    std::atomic<int> version { 0 };
public:
    std::atomic<int> rendersDone { 0 }, versionForTests { 0 };   // tests: how many renders the thread finished
private:
    std::atomic<bool> busy { false };
    juce::WaitableEvent wake;

    juce::SpinLock resultLock;
    std::shared_ptr<Rendered> result;
    std::vector<std::shared_ptr<Rendered>> retired;  // kept alive until the audio thread is surely done with them

    // Plays the rendered sound (audio thread), as an instrument: each note a voice with its own envelope (the INSTRUMENT
    // tab's ADSR), POLY / MONO / LEGATO, glide, 808 slides (overlapping notes slide), pitch bend, and MPE (each note's own
    // bend on its own channel). A voice that is cut fades out over 4 ms, so a new note never clicks.
    struct VoiceState
    {
        std::shared_ptr<Rendered> buf;
        double pos = 0;
        int note = -1, channel = 1;
        float vel = 0.0f, pitch = 60.0f, target = 60.0f, glideStep = 0.0f;   // pitch in semitones (MIDI note numbers), gliding to target
        float mpeBend = 0.0f, pressure = 0.0f;
        int stage = 0;                // 0 off, 1 attack, 2 decay, 3 sustain, 4 release, 5 a quick fade (cut by a new note)
        float level = 0.0f, relStep = 0.0f;
        bool preview = false;
        juce::uint32 age = 0;
        // V12, let go with PLAY OUT: the sound fades with the release, what rings goes on; as soon as the real tail (the sound stopped where
        // the key was let go) is made, it takes over
        bool ringing = false;
        float ringLevel = 0.0f, over = 0.0f, dryAtCut = 0.0f;   // the level when it was let go; how far the real tail has taken over (0..1)
        int job = -1;
        bool on() const noexcept { return stage != 0; }
    };
    static constexpr int maxVoices = 24;
    std::array<VoiceState, maxVoices> voices;
    // The real tails, made next to the audio thread: a voice asks (0 free -> 1 asked), the maker answers (2 ready), the voice gives it back.
    // Only the maker ever frees anything. When the project is being exported there is no hurry: the audio thread makes it itself.
    struct TailJob
    {
        std::atomic<int> state { 0 };
        std::atomic<bool> given { false };    // the voice doesn't need it any more
        std::shared_ptr<Rendered> from;
        double at = 0, len = 0;               // seconds in the rendered sound
        std::shared_ptr<const juce::AudioBuffer<float>> tail;
    };
    std::array<TailJob, 48> jobs;
    struct TailMaker final : public juce::Thread
    {
        explicit TailMaker (SoundStitchProcessor& p_) : juce::Thread ("Sound Stitch tails"), owner (p_) {}
        void run() override;
        std::shared_ptr<const juce::AudioBuffer<float>> make (const std::shared_ptr<Rendered>&, double at, double len);
        SoundStitchProcessor& owner;
        juce::WaitableEvent wake;
        struct Kept { std::shared_ptr<Rendered> from; int at = 0, len = 0; std::shared_ptr<const juce::AudioBuffer<float>> tail; };
        std::vector<Kept> kept;               // the last ones: a loop asks for the same tails again and again
        juce::CriticalSection lock;
    };
    TailMaker tails { *this };
    std::array<int, 16> held {};      // the keys held (MONO / LEGATO: let one go and the one held before sounds again)
    int heldCount = 0;
    float globalBend = 0.0f, lastPitch = -1.0f;
    juce::uint32 voiceClock = 0;
    std::shared_ptr<Rendered> playing;
    int heldNote = -1;
public:
    // the instrument's settings, as the audio thread reads them (set from the settings on every change)
    struct InstParams
    {
        std::atomic<float> a { 0.0f }, d { 0.0f }, s { 1.0f }, r { 30.0f }, glideMs { 0.0f }, slideMs { 70.0f }, bendRange { 2.0f }, mpeRange { 48.0f };
        std::atomic<int> voiceMode { 1 }, glideMode { 0 };
        std::atomic<bool> slide { false }, mpe { false }, playOut { true };
    } inst;
    void pushInstrument();
    int activeVoicesForTests() const { int n = 0; for (auto& v : voices) if (v.on() && v.stage != 5) ++n; return n; }
    float voicePitchForTests() const;   // the newest sounding voice's pitch with its bends (semitones)
    double voicePosForTests() const;
private:
    std::atomic<bool> previewOn { false }, previewRequest { false }, previewStop { false };
    std::atomic<double> playPos { -1.0 }, hostRate { 44100.0 };

    JUCE_DECLARE_WEAK_REFERENCEABLE (SoundStitchProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SoundStitchProcessor)
};
