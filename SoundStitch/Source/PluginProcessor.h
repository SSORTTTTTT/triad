#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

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
    struct Rendered
    {
        juce::AudioBuffer<float> audio;
        double sampleRate = 44100.0;
        ss::RenderInfo info;
        int version = 0;
    };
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
    static juce::File presetFolder();
    static juce::File exportFolder();
    bool savePreset (const juce::String& name);
    bool loadPreset (const juce::File&);
    void initPreset();
    juce::String currentPreset;
    juce::String exportName = "Sound Stitch 01";
    int exportBits = 24;
    double exportRate = 44100.0;   // 0: the project's rate (WAV 24-bit 44.1 kHz by default)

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
    double getTailLengthSeconds() const override { return 0.0; }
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
    juce::ValueTree stateTree (bool withSounds) const;
    void applyStateTree (const juce::ValueTree&, bool withSounds);

    struct Snapshot
    {
        juce::ValueTree settings;
        std::array<std::shared_ptr<const ss::Sound>, 2> sounds;
        std::array<std::vector<ss::Edit>, 2> edits;
    };
    Snapshot snapshot();
    void restore (const Snapshot&);
    std::vector<Snapshot> undoStack, redoStack;
    std::array<std::shared_ptr<const ss::Sound>, 2> soundCache;
    std::array<int, 2> soundVersion { 0, 0 }, cachedVersion { -1, -1 };
    double lastCheckpoint = 0;
    bool toggledBack = false;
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
        bool on() const noexcept { return stage != 0; }
    };
    static constexpr int maxVoices = 12;
    std::array<VoiceState, maxVoices> voices;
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
        std::atomic<bool> slide { false }, mpe { false };
    } inst;
    void pushInstrument();
    int activeVoicesForTests() const { int n = 0; for (auto& v : voices) if (v.on() && v.stage != 5) ++n; return n; }
    float voicePitchForTests() const;   // the newest sounding voice's pitch with its bends (semitones)
    double voicePosForTests() const;
private:
    std::atomic<bool> previewOn { false }, previewRequest { false }, previewStop { false };
    std::atomic<double> playPos { -1.0 }, hostRate { 44100.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SoundStitchProcessor)
};
