#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Modulation.h"
#include "AudioEngine.h"

// Triad Time: a time and volume gate in the spirit of Gross Beat, by Thomas Ross. It keeps the last
// moments of the sound in a rolling buffer and plays them back the way two drawn envelopes say:
//   TIME   - how far back it plays (top = live, lower = further back: a step repeats, a slope down slows
//            the sound down or plays it backwards, a slope back up catches up).
//   VOLUME - the gate (top = 100%, bottom = silence).
// Both are drawn with Triad's LFO system (presets, USER folder, generator) and follow the song's tempo.
// Jumps in time are crossfaded (SMOOTHING) and the gate has attack and release, so nothing clicks.
// Built into Triad (its only built-in effect) and installed on its own as a VST3 / AU plug-in.
class TriadTime final : public juce::AudioPluginInstance, private juce::AsyncUpdater
{
public:
    TriadTime();
    ~TriadTime() override;

    static constexpr const char* formatName = "Triad";        // Triad's built-in format
    static constexpr const char* identifier = "triad:time";
    static juce::PluginDescription makeDescription();

    enum Envelope { timeEnvelope = 0, volumeEnvelope = 1 };
    static constexpr int numSlots = 12;                        // patterns per envelope (like presets you switch)
    static constexpr double historySeconds = 12.0;             // the rolling buffer (it grows for long TIME patterns)
    static constexpr double maxHistorySeconds = 240.0;         // ... up to 4 minutes (32 bars at 32 BPM)
    static juce::String slotName (int envelope, int slot);
    static triad::mod::Shape slotPreset (int envelope, int slot);
    // How far back the TIME envelope's bottom reaches: one pattern length (a 1-bar pattern reaches 1 bar back), as
    // ShaperBox ("As LFO Length") and Gross Beat: a line from the top-left corner to the bottom-right corner holds the
    // sound still, a line half as steep plays it at half speed, one twice as steep plays it backwards.
    static double timeDepthInBeats (double lengthBeats) { return lengthBeats; }
    // The playing speed along a straight line of the TIME envelope (1: normal, 0.5: an octave down, 0: frozen, < 0:
    // backwards), and how it reads ("-12 st", "freeze", "reverse"): the same for any length, as the depth is one length.
    static double segmentSpeed (const triad::mod::Point& from, const triad::mod::Point& to);
    static juce::String pitchText (double speed);
    static bool isTimeLength (int i)                           // the TIME envelope: synced lengths from 1/16 to 32 bars (0.23.0; the buffer grows for the long ones)
    {
        if (i < 0 || i >= (int) triad::mod::lengths().size() || triad::mod::lengths()[(size_t) i].column == 3) return false;
        const auto beats = triad::mod::lengthInBeats (i, 4.0); return beats >= 0.25 && beats <= 32.0 * 4.0;
    }
    static bool isVolumeLength (int lengthIndex);              // the VOLUME envelope: any synced length

    // Envelopes (message thread). The slot shown and played is the slot parameter's.
    triad::mod::Shape getShape (int envelope, int slot) const;
    void setShape (int envelope, int slot, const triad::mod::Shape&, bool undoable);
    int getSlot (int envelope) const;                          // 0 .. numSlots - 1
    void setSlot (int envelope, int slot);                     // as a gesture (automation follows)
    int getLength (int envelope) const;                        // index into triad::mod::lengths()
    void setLength (int envelope, int lengthIndex);
    // The window's grid (0.25.0): kept with the song; a new Triad Time starts as the settings say (TriadSettings::TimeStart).
    std::atomic<int> songsLoaded { 0 };                        // how often a state was loaded (the window forgets which presets its waves came from)
    std::atomic<int> gridDivision { 64 };
    std::atomic<bool> gridTriplet { false };
    float getPhase (int envelope) const;                       // the playing position 0..1, -1 before it plays
    float getPhaseNow (int envelope) const;                    // the same, carried on to this moment (for the screen)
    void beginEdit (int envelope);
    bool undo (int envelope);
    bool redo (int envelope);
    bool canUndo (int envelope) const { return ! undoStack[(size_t) envelope].empty(); }
    bool canRedo (int envelope) const { return ! redoStack[(size_t) envelope].empty(); }
    int getJumpCount() const noexcept { return jumps.load(); }   // time jumps crossfaded so far (tests)
    // The sound coming in across the pattern of `envelope` (-1: none), for the grid's background (0.15.0).
    void setTracedEnvelope (int envelope);
    void readTrace (std::array<float, triad::WaveTrace::bins>& level, std::array<int, triad::WaveTrace::bins>& age) const { trace.read (level, age); }
    // The sound coming in, for the spectrum behind the grid (as Triad's BANDS and LFO tabs); fed while `active`.
    triad::SpectrumTap& getSpectrumTap() noexcept { return spectrum; }
    double getSampleRateForDisplay() const noexcept { return rate; }

    // Parameters (automatable; Triad's LFOs can move them too).
    juce::AudioParameterInt* timeSlot = nullptr;
    juce::AudioParameterInt* volumeSlot = nullptr;
    juce::AudioParameterChoice* timeLength = nullptr;
    juce::AudioParameterChoice* volumeLength = nullptr;
    juce::AudioParameterFloat* timeMix = nullptr;      // %: 0 = dry, 100 = the TIME envelope's sound
    juce::AudioParameterFloat* volumeMix = nullptr;    // %: how much of the gate is applied
    juce::AudioParameterFloat* smoothing = nullptr;    // ms: crossfade at each jump in time
    juce::AudioParameterFloat* attack = nullptr;       // ms: the gate opening
    juce::AudioParameterFloat* release = nullptr;      // ms: the gate closing
    // The order (0.17.0, Thomas: drag the TIME and VOLUME tabs past each other): false = TIME then VOLUME (the gate shapes
    // what TIME plays), true = VOLUME then TIME (the gate first; TIME repeats, reverses or slows the gated sound).
    juce::AudioParameterBool* volumeFirst = nullptr;
    bool isVolumeFirst() const noexcept { return volumeFirst != nullptr && volumeFirst->get(); }
    void setVolumeFirst (bool);                        // as a gesture the DAW records (undoable there)
    // Time and Volume each on or off (0.30.0, Thomas: "when we right click on it ... turn it off and on"); their mixes stay as they are set.
    juce::AudioParameterBool* timeOn = nullptr;
    juce::AudioParameterBool* volumeOn = nullptr;
    bool isOn (int envelope) const noexcept { const auto* p = envelope == timeEnvelope ? timeOn : volumeOn; return p == nullptr || p->get(); }
    void setOn (int envelope, bool);
    static inline int onOffWay = 1;                    // how its switch looks: 0 none, 1 On / Off under the name, 2 a power sign, 3 a small light, 4 a small switch (944 to 948)

    // AudioProcessor
    const juce::String getName() const override { return "Triad Time"; }
    void prepareToPlay (double sampleRate, int maximumBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    double getTailLengthSeconds() const override { return 0.0; }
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
    void fillInPluginDescription (juce::PluginDescription& d) const override { d = makeDescription(); }

    // The synced lengths the length parameters choose from (indices into triad::mod::lengths()).
    static const std::vector<int>& syncedLengths();

private:
    void handleAsyncUpdate() override;
    struct Cursor { size_t segment = 0; float lastX = -1.0f; };
    static float evaluate (const triad::mod::Shape&, float x, Cursor&) noexcept;
    float readAt (int channel, double position) const noexcept;
    void pullShapes (bool force);

    mutable juce::SpinLock shapeLock;
    std::array<std::array<triad::mod::Shape, numSlots>, 2> shapes;   // guarded by shapeLock
    std::atomic<int> shapeVersion { 1 };
    std::array<std::vector<std::pair<int, triad::mod::Shape>>, 2> undoStack, redoStack;   // (slot, shape)

    // Audio thread.
    std::array<triad::mod::Shape, 2> playing;                          // reserved: no allocation when refreshed
    std::array<int, 2> playingSlot { -1, -1 };
    int playingVersion = 0;
    std::array<Cursor, 2> cursors;
    juce::AudioBuffer<float> history;
    int historySize = 0;
    // 0.23.0: TIME reaches one pattern back, so a long pattern needs more than 12 s. The message thread makes a larger
    // buffer when the TIME length (or a slower tempo) asks for it; the audio thread takes it at the start of a block
    // (a swap: no allocation there) and hands the old one back to be freed.
    juce::AudioBuffer<float> incoming;
    std::atomic<int> incomingState { 0 };     // 0 free, 1 ready for the audio thread, 2 taken (it holds the old buffer)
    std::atomic<int> historyCapacity { 0 };
    std::atomic<double> songBpm { 120.0 }, songBeatsPerBar { 4.0 };
    juce::CriticalSection historyLock;        // the message thread's grow against prepare / release (never the audio thread)
    int historyNeeded() const;                // samples the TIME pattern needs now (message thread)
    void growHistory();                       // message thread
    struct HistoryWatch final : public juce::Timer
    {
        explicit HistoryWatch (TriadTime& t) : owner (t) {}
        void timerCallback() override { owner.growHistory(); }
        TriadTime& owner;
    } historyWatch { *this };
    juce::int64 written = 0;                                           // samples written since prepare
    double rate = 48000.0, freeBeats = 0.0, lastBpm = 120.0;
    double previousDelay = -1.0, previousSpeed = 1.0, fadePosition = 0.0, fadeSpeed = 1.0;
    int fadeLeft = 0, fadeLength = 0;
    float gate = 1.0f;
    juce::SmoothedValue<float> timeMixSmooth, volumeMixSmooth;
    std::atomic<float> phases[2] { -1.0f, -1.0f };
    std::array<triad::PhaseClock, 2> clocks;
    std::atomic<int> jumps { 0 };
    triad::WaveTrace trace;
    triad::SpectrumTap spectrum;
    std::atomic<int> tracedEnvelope { -1 };
    int tracing = -1;   // audio thread: the envelope traced in the last block
    bool prepared = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TriadTime)
};

// Triad's built-in effects as a plug-in format ("Triad"), so they load, save and reload like any other.
class TriadBuiltInFormat final : public juce::AudioPluginFormat
{
public:
    static std::vector<juce::PluginDescription> effects();       // what it offers: Triad Time and (0.24.0) Sound Stitch's effects
    juce::String getName() const override { return TriadTime::formatName; }
    void findAllTypesForFile (juce::OwnedArray<juce::PluginDescription>&, const juce::String& identifier) override;
    bool fileMightContainThisPluginType (const juce::String& identifier) override { return identifier.startsWith ("triad:"); }
    juce::String getNameOfPluginFromIdentifier (const juce::String& identifier) override;
    bool pluginNeedsRescanning (const juce::PluginDescription&) override { return false; }
    bool doesPluginStillExist (const juce::PluginDescription& d) override { return getNameOfPluginFromIdentifier (d.fileOrIdentifier) != d.fileOrIdentifier; }
    bool canScanForPlugins() const override { return false; }
    bool isTrivialToScan() const override { return true; }
    juce::StringArray searchPathsForPlugins (const juce::FileSearchPath&, bool, bool) override { return {}; }
    juce::FileSearchPath getDefaultLocationsToSearch() override { return {}; }
    bool requiresUnblockedMessageThreadDuringCreation (const juce::PluginDescription&) const override { return false; }
protected:
    void createPluginInstance (const juce::PluginDescription&, double initialSampleRate, int initialBufferSize,
                               PluginCreationCallback) override;
};
