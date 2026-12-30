#include "InkMenu.h"
#include "TriadTime.h"
#include "Stitch/StitchWidgets.h"
#include "Stitch/NameSheet.h"
#include "Stitch/TurningNames.h"
#include "ShapePanel.h"
#include "Theme.h"
#include "TriadIdentity.h"
#include "SettingsPanel.h"
#include "UpdateDot.h"
#include "TriadSigns.h"
#include "ViewPanel.h"
#if ! TRIAD_TIME_PLUGIN
 #include "Stitch/StitchFx.h"
#endif

namespace mod = triad::mod;
using namespace triad::ui;

// ---- Patterns ---------------------------------------------------------------------------------------------
namespace
{
// TIME: y = 1 is live, y = 0 one pattern length back (as ShaperBox's "As LFO Length" and Gross Beat); one beat further back
// is 1 / (length in beats) lower. Presets are drawn for 1 bar.
constexpr float beatBack = 1.0f / 4.0f;
mod::Shape points (std::initializer_list<mod::Point> list) { mod::Shape s (list); mod::normalise (s); return s; }
// A staircase that repeats the piece starting at `from` (x) every `step` (x), each repeat `back` lower.
mod::Shape repeats (float from, float step, float back)
{
    mod::Shape s { { 0.0f, 1.0f, 0.0f } };
    float y = 1.0f;
    for (float x = from + step; x < 0.9999f; x += step)
    {
        s.push_back ({ x, y, 0.0f });
        y -= back;
        s.push_back ({ x, y, 0.0f });
    }
    s.push_back ({ 1.0f, y, 0.0f });
    mod::normalise (s);
    return s;
}
// VOLUME: on/off steps from a pattern string ('x' on, '.' off), each character an equal part of the bar.
mod::Shape gates (const char* pattern)
{
    const int n = (int) std::strlen (pattern);
    mod::Shape s;
    for (int i = 0; i < n; ++i)
    {
        const float y = pattern[i] == 'x' ? 1.0f : 0.0f;
        const float x0 = (float) i / (float) n, x1 = (float) (i + 1) / (float) n;
        if (s.empty() || ! juce::exactlyEqual (s.back().y, y)) { if (! s.empty()) s.push_back ({ x0, s.back().y, 0.0f }); s.push_back ({ x0, y, 0.0f }); }
        if (i == n - 1) s.push_back ({ x1, y, 0.0f });
    }
    mod::normalise (s);
    return s;
}
// One curved ramp per part: from `from` to `to`, `count` times in the bar.
mod::Shape ramps (int count, float from, float to, float midpoint)
{
    mod::Shape s;
    const float curve = mod::curveForMidpoint (midpoint);
    for (int i = 0; i < count; ++i)
    {
        const float x0 = (float) i / (float) count, x1 = (float) (i + 1) / (float) count;
        s.push_back ({ x0, from, curve });
        s.push_back ({ x1, to, 0.0f });
    }
    mod::normalise (s);
    return s;
}
struct Preset { const char* name; mod::Shape shape; };
const std::array<std::vector<Preset>, 2>& presets()
{
    static const std::array<std::vector<Preset>, 2> list = []
    {
        const float tape = mod::curveForMidpoint (0.25f);   // speed falling evenly to a stop
        std::array<std::vector<Preset>, 2> p;
        p[0] = {
            { "Off (live)", mod::flat (1.0f) },
            { "Half speed", points ({ { 0.0f, 1.0f, 0.0f }, { 1.0f, 1.0f - 2.0f * beatBack, 0.0f } }) },
            { "Half speed, 2nd half", points ({ { 0.0f, 1.0f, 0.0f }, { 0.5f, 1.0f, 0.0f }, { 1.0f, 1.0f - beatBack, 0.0f } }) },
            { "Tape stop, beat 4", points ({ { 0.0f, 1.0f, 0.0f }, { 0.75f, 1.0f, tape }, { 1.0f, 1.0f - 0.5f * beatBack, 0.0f } }) },
            { "Tape stop, whole bar", points ({ { 0.0f, 1.0f, tape }, { 1.0f, 1.0f - 2.0f * beatBack, 0.0f } }) },
            { "Repeat 1/16, beat 4", repeats (0.75f, 1.0f / 16.0f, 0.25f * beatBack) },
            { "Repeat 1/8, beats 3-4", repeats (0.5f, 1.0f / 8.0f, 0.5f * beatBack) },
            { "Repeat beat 1", repeats (0.0f, 0.25f, beatBack) },
            { "Reverse, beat 4", points ({ { 0.0f, 1.0f, 0.0f }, { 0.75f, 1.0f, 0.0f }, { 1.0f, 1.0f - 2.0f * beatBack, 0.0f } }) },
            { "Reverse, 2nd half", points ({ { 0.0f, 1.0f, 0.0f }, { 0.5f, 1.0f, 0.0f }, { 1.0f, 1.0f - 4.0f * beatBack, 0.0f } }) },
            { "Scratch, beats 3-4", points ({ { 0.0f, 1.0f, 0.0f }, { 0.5f, 1.0f, 0.0f },
                                             { 0.5625f, 0.875f, 0.0f }, { 0.625f, 0.9375f, 0.0f }, { 0.6875f, 0.8125f, 0.0f }, { 0.75f, 0.875f, 0.0f },
                                             { 0.8125f, 0.75f, 0.0f }, { 0.875f, 0.8125f, 0.0f }, { 0.9375f, 0.6875f, 0.0f }, { 1.0f, 0.75f, 0.0f } }) },
            { "Roll 1/32, beat 4", repeats (0.75f, 1.0f / 32.0f, 0.125f * beatBack) },
        };
        p[1] = {
            { "Full", mod::flat (1.0f) },
            { "Gate 1/8", gates ("x.x.x.x.x.x.x.x.") },
            { "Gate 1/16", gates ("x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.") },
            { "Pump 1/4", ramps (4, 0.0f, 1.0f, 0.78f) },
            { "Off-beats 1/8", gates (".x.x.x.x") },
            { "Trance gate", gates ("x.xx.xx.x.xx.x.x") },
            { "Triplet gate", gates ("x.x.x.x.x.x.x.x.x.x.x.x.") },
            { "Cut beat 4", gates ("xxx.") },
            { "Fade out", points ({ { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } }) },
            { "Swell 1/4", ramps (4, 0.0f, 1.0f, 0.25f) },
            { "Stutter, beat 4", gates ("xxxxxxxxxxxxxxxxxxxxxxxxx.x.x.x.") },
            { "Half-bar mute", gates ("x.") },
        };
        return p;
    }();
    return list;
}
juce::StringArray lengthLabels()
{
    juce::StringArray labels;
    for (int i : TriadTime::syncedLengths()) labels.add (mod::lengths()[(size_t) i].label);
    return labels;
}
int lengthChoice (int lengthIndex)
{
    const auto& list = TriadTime::syncedLengths();
    const auto it = std::find (list.begin(), list.end(), lengthIndex);
    return it == list.end() ? -1 : (int) std::distance (list.begin(), it);
}
}

juce::String TriadTime::slotName (int envelope, int slot)
{
    const auto& list = presets()[(size_t) juce::jlimit (0, 1, envelope)];
    return slot >= 0 && slot < (int) list.size() ? juce::String (list[(size_t) slot].name) : juce::String();
}
mod::Shape TriadTime::slotPreset (int envelope, int slot)
{
    const auto& list = presets()[(size_t) juce::jlimit (0, 1, envelope)];
    return slot >= 0 && slot < (int) list.size() ? list[(size_t) slot].shape : mod::flat();
}
const std::vector<int>& TriadTime::syncedLengths()
{
    static const std::vector<int> list = []
    {
        std::vector<int> l;
        for (int i = 0; i < (int) mod::lengths().size(); ++i)
            if (mod::lengths()[(size_t) i].column != 3) l.push_back (i);
        return l;
    }();
    return list;
}
bool TriadTime::isVolumeLength (int i)
{
    return i >= 0 && i < (int) mod::lengths().size() && mod::lengths()[(size_t) i].column != 3;
}

juce::PluginDescription TriadTime::makeDescription()
{
    juce::PluginDescription d;
    d.name = "Triad Time";
    d.descriptiveName = "Triad Time (time and volume gate)";
    d.pluginFormatName = formatName;
    d.category = "Fx";
    d.manufacturerName = "Thomas Ross";
    d.version = TRIAD_VERSION;
    d.fileOrIdentifier = identifier;
    d.uniqueId = d.deprecatedUid = 0x5472546d;   // 'TrTm'
    d.isInstrument = false;
    d.numInputChannels = d.numOutputChannels = 2;
    return d;
}

// ---- Processor ----------------------------------------------------------------------------------------------
TriadTime::TriadTime()
    : AudioPluginInstance (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                            .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    using namespace juce;
    const int bar = lengthChoice (mod::defaultLength());
    auto addInt = [this] (const char* id, const char* name, int initial)
    {
        auto p = std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, 1, numSlots, initial);
        auto* raw = p.get();
        addHostedParameter (std::move (p));
        return raw;
    };
    auto addFloat = [this] (const char* id, const char* name, NormalisableRange<float> range, float initial, const char* unit)
    {
        auto p = std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, initial, AudioParameterFloatAttributes().withLabel (unit));
        auto* raw = p.get();
        addHostedParameter (std::move (p));
        return raw;
    };
    auto addChoice = [this, bar] (const char* id, const char* name)
    {
        auto p = std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, lengthLabels(), juce::jmax (0, bar));
        auto* raw = p.get();
        addHostedParameter (std::move (p));
        return raw;
    };
    timeSlot = addInt ("timePattern", "Time pattern", 1);
    volumeSlot = addInt ("volumePattern", "Volume pattern", 1);
    timeLength = addChoice ("timeLength", "Time length");
    volumeLength = addChoice ("volumeLength", "Volume length");
    timeMix = addFloat ("timeMix", "Time mix", { 0.0f, 100.0f, 0.1f }, 100.0f, "%");
    volumeMix = addFloat ("volumeMix", "Volume mix", { 0.0f, 100.0f, 0.1f }, 100.0f, "%");
    smoothing = addFloat ("smoothing", "Smoothing", { 0.0f, 50.0f, 0.1f, 0.5f }, 8.0f, "ms");
    attack = addFloat ("attack", "Attack", { 0.0f, 500.0f, 0.1f, 0.35f }, 2.0f, "ms");
    release = addFloat ("release", "Release", { 0.0f, 1000.0f, 0.1f, 0.35f }, 12.0f, "ms");
    {
        auto p = std::make_unique<AudioParameterBool> (ParameterID { "volumeFirst", 1 }, "VOLUME before TIME", false);
        volumeFirst = p.get();
        addHostedParameter (std::move (p));
    }
    for (int e = 0; e < 2; ++e)   // (the last ones, so the others keep their places)
    {
        auto p = std::make_unique<AudioParameterBool> (ParameterID { e == timeEnvelope ? "timeOn" : "volumeOn", 2 }, e == timeEnvelope ? "Time on" : "Volume on", true);
        (e == timeEnvelope ? timeOn : volumeOn) = p.get();
        addHostedParameter (std::move (p));
    }
    for (int e = 0; e < 2; ++e)
        for (int s = 0; s < numSlots; ++s) shapes[(size_t) e][(size_t) s] = slotPreset (e, s);
    for (auto& p : playing) p.reserve (2048);
    // As the settings want a new one (its parameters' own defaults stay 1 bar, so old songs read as they did).
    const juce::SharedResourcePointer<TriadSettings> settings;
    const auto start = settings->getTimeStart();
    if (isTimeLength (start.length)) if (const int c = lengthChoice (start.length); c >= 0) { *timeLength = c; *volumeLength = c; }
    if (start.grid == 4 || start.grid == 8 || start.grid == 16 || start.grid == 32 || start.grid == 64) gridDivision = start.grid; else gridDivision = 16;
    gridTriplet = start.triplet;
}
TriadTime::~TriadTime() { cancelPendingUpdate(); }
void TriadTime::setVolumeFirst (bool first)
{
    if (volumeFirst == nullptr || volumeFirst->get() == first) return;
    volumeFirst->beginChangeGesture();
    volumeFirst->setValueNotifyingHost (first ? 1.0f : 0.0f);
    volumeFirst->endChangeGesture();
}

void TriadTime::setOn (int envelope, bool on)
{
    auto* p = envelope == timeEnvelope ? timeOn : volumeOn; if (p == nullptr || p->get() == on) return;
    p->beginChangeGesture(); p->setValueNotifyingHost (on ? 1.0f : 0.0f); p->endChangeGesture();
}
bool TriadTime::isBusesLayoutSupported (const BusesLayout& layout) const
{
    const auto in = layout.getMainInputChannelSet(), out = layout.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}
int TriadTime::historyNeeded() const
{
    // One TIME length back, at the song's tempo with room for it to slow down a little; at least 12 s.
    const double beats = mod::lengthInBeats (getLength (timeEnvelope), songBeatsPerBar.load());
    const double seconds = beats * 60.0 / juce::jmax (30.0, songBpm.load() * 0.8) + 1.0;
    return (int) std::ceil (juce::jlimit (historySeconds, maxHistorySeconds, seconds) * rate) + 8;
}
void TriadTime::growHistory()
{
    const juce::ScopedTryLock lock (historyLock);
    if (! lock.isLocked()) return;   // being prepared or released this moment: the next tick
    if (incomingState.load (std::memory_order_acquire) == 2) { incoming.setSize (2, 0); incomingState.store (0, std::memory_order_release); }
    if (! prepared || incomingState.load (std::memory_order_acquire) != 0) return;
    const int needed = historyNeeded();
    if (needed <= historyCapacity.load()) return;
    incoming.setSize (2, needed, false, true, false);
    incoming.clear();
    incomingState.store (1, std::memory_order_release);
}
void TriadTime::prepareToPlay (double sampleRate, int)
{
    historyWatch.stopTimer();
    const juce::ScopedLock lock (historyLock);
    rate = sampleRate > 0.0 ? sampleRate : 48000.0;
    incoming.setSize (2, 0);
    incomingState.store (0);
    historySize = historyNeeded();
    trace.setRate (sampleRate);
    history.setSize (2, historySize, false, true, false);
    history.clear();
    historyCapacity.store (historySize);
    historyWatch.startTimerHz (4);
    written = 0;
    previousDelay = -1.0;
    previousSpeed = 1.0;
    fadeLeft = 0;
    gate = 1.0f;
    for (auto& c : cursors) c = {};
    timeMixSmooth.reset (rate, 0.02);
    volumeMixSmooth.reset (rate, 0.02);
    timeMixSmooth.setCurrentAndTargetValue (isOn (timeEnvelope) ? timeMix->get() * 0.01f : 0.0f);
    volumeMixSmooth.setCurrentAndTargetValue (isOn (volumeEnvelope) ? volumeMix->get() * 0.01f : 0.0f);
    pullShapes (true);
    prepared = true;
}
void TriadTime::releaseResources()
{
    historyWatch.stopTimer();
    const juce::ScopedLock lock (historyLock);
    prepared = false;
    history.setSize (2, 0);   // the buffer is the big part (12 s or more): give it back while not playing
    historySize = 0;
    historyCapacity.store (0);
    incoming.setSize (2, 0);
    incomingState.store (0);
}

void TriadTime::pullShapes (bool force)
{
    const int version = shapeVersion.load();
    const int slots[2] { getSlot (timeEnvelope), getSlot (volumeEnvelope) };
    if (! force && version == playingVersion && slots[0] == playingSlot[0] && slots[1] == playingSlot[1]) return;
    const juce::SpinLock::ScopedTryLockType lock (shapeLock);
    if (! lock.isLocked()) return;   // the editor is changing a shape this very moment: next block
    for (int e = 0; e < 2; ++e)
    {
        const auto& source = shapes[(size_t) e][(size_t) slots[e]];
        auto& target = playing[(size_t) e];
        target.clear();
        const size_t n = juce::jmin (source.size(), target.capacity());
        target.insert (target.end(), source.begin(), source.begin() + (std::ptrdiff_t) n);
        if (target.size() < 2) target = { { 0.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 0.0f } };
        playingSlot[(size_t) e] = slots[e];
        cursors[(size_t) e] = {};
    }
    playingVersion = version;
}

float TriadTime::evaluate (const mod::Shape& s, float x, Cursor& cursor) noexcept
{
    // As mod::evaluate, but carrying on from the segment of the previous sample (one step per sample).
    if (s.empty()) return 1.0f;
    if (x <= s.front().x) { cursor.segment = 0; cursor.lastX = x; return s.front().y; }
    if (x < cursor.lastX || cursor.segment >= s.size()) cursor.segment = 0;
    cursor.lastX = x;
    size_t i = cursor.segment;
    while (i + 1 < s.size() && x >= s[i + 1].x) ++i;
    cursor.segment = i;
    if (i + 1 >= s.size()) return s.back().y;
    const auto& a = s[i];
    const auto& b = s[i + 1];
    const float width = b.x - a.x;
    if (width <= 1.0e-7f) return b.y;
    return a.y + (b.y - a.y) * mod::curveFraction ((x - a.x) / width, a.curve);
}

float TriadTime::readAt (int channel, double position) const noexcept
{
    // position: an absolute sample index (fractional), at most the newest sample written.
    if (position < 0.0 || historySize <= 0) return 0.0f;
    const auto* data = history.getReadPointer (channel);
    const auto newest = (double) (written - 1);
    position = juce::jmin (position, newest);
    const auto i = (juce::int64) std::floor (position);
    const float f = (float) (position - (double) i);
    auto at = [&] (juce::int64 k) { return k < 0 || k > written - 1 || written - 1 - k >= historySize ? 0.0f : data[(size_t) (k % historySize)]; };
    if (f <= 1.0e-6f) return at (i);
    if ((double) i + 2.0 > newest)   // the newest samples: no future ones to interpolate with
        return at (i) + (at (i + 1) - at (i)) * f;
    // 4-point Hermite.
    const float y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + y1;
}

void TriadTime::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear();
    const int n = audio.getNumSamples();
    const int channels = juce::jmin (2, audio.getNumChannels(), getTotalNumInputChannels() > 0 ? 2 : 0);
    if (! prepared || historySize <= 0 || channels == 0) return;
    if (incomingState.load (std::memory_order_acquire) == 1)
    {
        // A larger buffer for a long TIME pattern: take it (it starts empty, as after a new length).
        std::swap (history, incoming);
        historySize = history.getNumSamples();
        historyCapacity.store (historySize);
        written = 0;
        previousDelay = -1.0;
        fadeLeft = 0;
        incomingState.store (2, std::memory_order_release);
    }
    pullShapes (false);
    spectrum.push (audio, n);   // the sound coming in (only while a window shows its spectrum)
    // Where the song is: the DAW's position while it plays, otherwise a clock of our own at the last tempo.
    double beats = freeBeats, bpm = lastBpm, beatsPerBar = 4.0;
    bool playingSong = false;
    if (auto* head = getPlayHead())
        if (const auto pos = head->getPosition())
        {
            if (const auto b = pos->getBpm(); b.hasValue() && *b > 1.0) bpm = *b;
            if (const auto sig = pos->getTimeSignature(); sig.hasValue() && sig->denominator > 0)
                beatsPerBar = sig->numerator * 4.0 / sig->denominator;
            if (pos->getIsPlaying())
                if (const auto ppq = pos->getPpqPosition(); ppq.hasValue()) { beats = *ppq; playingSong = true; }
        }
    lastBpm = bpm;
    songBpm.store (bpm, std::memory_order_relaxed);
    songBeatsPerBar.store (beatsPerBar, std::memory_order_relaxed);
    const double beatsPerSample = bpm / 60.0 / rate, samplesPerBeat = rate * 60.0 / bpm;
    const double timeBeats = juce::jmax (0.25, mod::lengthInBeats (getLength (timeEnvelope), beatsPerBar));
    const double volumeBeats = juce::jmax (1.0 / 32.0, mod::lengthInBeats (getLength (volumeEnvelope), beatsPerBar));
    const double depth = timeDepthInBeats (timeBeats) * samplesPerBeat;
    const int smoothSamples = juce::roundToInt (smoothing->get() * 0.001f * rate);
    auto coefficient = [this] (float ms) { return ms <= 0.01f ? 0.0f : (float) std::exp (-1.0 / (ms * 0.001 * rate)); };
    const float rise = coefficient (attack->get()), fall = coefficient (release->get());
    timeMixSmooth.setTargetValue (isOn (timeEnvelope) ? timeMix->get() * 0.01f : 0.0f);
    volumeMixSmooth.setTargetValue (isOn (volumeEnvelope) ? volumeMix->get() * 0.01f : 0.0f);
    const auto& timeShape = playing[timeEnvelope];
    const auto& volumeShape = playing[volumeEnvelope];
    const auto limit = (double) (historySize - 8);
    float timePhase = 0.0f, volumePhase = 0.0f;
    const int traced = tracedEnvelope.load (std::memory_order_relaxed);
    if (traced != tracing) { tracing = traced; trace.reset(); }
    const bool gateFirst = isVolumeFirst();
    for (int s = 0; s < n; ++s)
    {
        const double at = beats + s * beatsPerSample;
        // VOLUME: the gate, with attack and release (applied after TIME, or first: see below).
        volumePhase = (float) (at / volumeBeats - std::floor (at / volumeBeats));
        const float target = evaluate (volumeShape, volumePhase, cursors[volumeEnvelope]);
        gate = target + (gate - target) * (target > gate ? rise : fall);
        const float tm = timeMixSmooth.getNextValue(), vm = volumeMixSmooth.getNextValue();
        const float gain = 1.0f - vm + vm * gate;
        // Into the rolling buffer: the sound as it comes in, or gated first (VOLUME before TIME: TIME then plays back
        // the gated sound, gaps and all).
        const auto slot = (size_t) (written % historySize);
        float dry[2], level = 0.0f;
        for (int c = 0; c < 2; ++c)
        {
            dry[c] = audio.getSample (juce::jmin (c, channels - 1), s);
            level = juce::jmax (level, std::abs (dry[c]));
            if (gateFirst) dry[c] *= gain;
            history.setSample (c, (int) slot, dry[c]);
        }
        ++written;
        const auto newest = (double) (written - 1);
        // TIME: how far back to play.
        timePhase = (float) (at / timeBeats - std::floor (at / timeBeats));
        const float y = evaluate (timeShape, timePhase, cursors[timeEnvelope]);
        const double delay = juce::jlimit (0.0, limit, (1.0 - (double) y) * depth);
        if (previousDelay < 0.0) previousDelay = delay;
        const double change = delay - previousDelay;
        if (std::abs (change) > 8.0)
        {
            // A jump: the head that was playing carries on at its own speed and fades out while the new one fades in.
            if (fadeLeft == 0 && smoothSamples > 0)
            {
                fadePosition = newest - 1.0 - previousDelay + previousSpeed;
                fadeSpeed = previousSpeed;
                fadeLeft = fadeLength = smoothSamples;
            }
            jumps.fetch_add (1, std::memory_order_relaxed);
        }
        else previousSpeed = juce::jlimit (-4.0, 4.0, 1.0 - change);
        previousDelay = delay;
        const double position = newest - delay;
        float wet[2] { readAt (0, position), readAt (1, position) };
        if (fadeLeft > 0)
        {
            const float t = 1.0f - (float) fadeLeft / (float) fadeLength;
            const float in = std::sin (t * juce::MathConstants<float>::halfPi), out = std::cos (t * juce::MathConstants<float>::halfPi);
            for (int c = 0; c < 2; ++c) wet[c] = wet[c] * in + readAt (c, juce::jmin (fadePosition, newest)) * out;
            fadePosition += fadeSpeed;
            --fadeLeft;
        }
        if (traced >= 0) trace.add (traced == timeEnvelope ? timePhase : volumePhase, level);
        const float after = gateFirst ? 1.0f : gain;
        for (int c = 0; c < channels; ++c)
            audio.setSample (c, s, (dry[c] + (wet[c] - dry[c]) * tm) * after);
    }
    if (traced >= 0) trace.endBlock();
    if (! playingSong) freeBeats = beats + n * beatsPerSample;
    phases[timeEnvelope].store (timePhase, std::memory_order_relaxed);
    phases[volumeEnvelope].store (volumePhase, std::memory_order_relaxed);
    clocks[timeEnvelope].set (timePhase, beatsPerSample * rate / timeBeats);
    clocks[volumeEnvelope].set (volumePhase, beatsPerSample * rate / volumeBeats);
    for (int c = channels; c < audio.getNumChannels(); ++c) audio.clear (c, 0, n);
}

void TriadTime::setTracedEnvelope (int envelope)
{
    tracedEnvelope.store (envelope == timeEnvelope || envelope == volumeEnvelope ? envelope : -1);
}
double TriadTime::segmentSpeed (const mod::Point& from, const mod::Point& to)
{
    // How far back = (1 - y) x one length; time passes at one length per x. Speed = 1 - (change in delay / time).
    const double dx = (double) to.x - (double) from.x;
    if (dx <= 1.0e-9) return 1.0;
    return 1.0 + ((double) to.y - (double) from.y) / dx;
}
juce::String TriadTime::pitchText (double speed)
{
    // Which way it plays (FWD / REV) and how far its pitch moves: half speed is -12 st, a quarter -24, double +12.
    if (std::abs (speed - 1.0) < 1.0e-4) return {};          // live or a steady delay: as recorded
    if (std::abs (speed) < 1.0e-4) return "FREEZE";
    const double semitones = 12.0 * std::log2 (std::abs (speed));
    const double whole = std::round (semitones);
    const bool round = std::abs (semitones - whole) < 0.05;
    const double shown = round ? whole : std::round (semitones * 10.0) / 10.0;
    const auto number = round ? juce::String ((int) std::abs (whole)) : juce::String (std::abs (shown), 1);
    const juce::String sign = shown < 0.0 ? juce::String::fromUTF8 ("\xe2\x88\x92") : shown > 0.0 ? juce::String ("+") : juce::String();
    return juce::String (speed < 0.0 ? "REV " : "FWD ") + sign + number + " st";
}

// ---- Envelopes (message thread) ------------------------------------------------------------------------------
mod::Shape TriadTime::getShape (int envelope, int slot) const
{
    const juce::SpinLock::ScopedLockType lock (shapeLock);
    return shapes[(size_t) juce::jlimit (0, 1, envelope)][(size_t) juce::jlimit (0, numSlots - 1, slot)];
}
void TriadTime::setShape (int envelope, int slot, const mod::Shape& shape, bool undoable)
{
    envelope = juce::jlimit (0, 1, envelope);
    slot = juce::jlimit (0, numSlots - 1, slot);
    auto next = shape;
    mod::normalise (next);
    if (next.size() > 2048) next.resize (2048);
    if (undoable)
    {
        undoStack[(size_t) envelope].push_back ({ slot, getShape (envelope, slot) });
        if (undoStack[(size_t) envelope].size() > 100) undoStack[(size_t) envelope].erase (undoStack[(size_t) envelope].begin());
        redoStack[(size_t) envelope].clear();
    }
    {
        const juce::SpinLock::ScopedLockType lock (shapeLock);
        shapes[(size_t) envelope][(size_t) slot] = std::move (next);
    }
    ++shapeVersion;
    triggerAsyncUpdate();   // the DAW (or Triad) learns the effect changed: saved with the song, an undo step
}
void TriadTime::beginEdit (int envelope)
{
    envelope = juce::jlimit (0, 1, envelope);
    const int slot = getSlot (envelope);
    undoStack[(size_t) envelope].push_back ({ slot, getShape (envelope, slot) });
    redoStack[(size_t) envelope].clear();
}
bool TriadTime::undo (int envelope)
{
    auto& from = undoStack[(size_t) juce::jlimit (0, 1, envelope)];
    if (from.empty()) return false;
    const auto [slot, shape] = from.back();
    from.pop_back();
    redoStack[(size_t) envelope].push_back ({ slot, getShape (envelope, slot) });
    setShape (envelope, slot, shape, false);
    if (getSlot (envelope) != slot) setSlot (envelope, slot);
    return true;
}
bool TriadTime::redo (int envelope)
{
    auto& from = redoStack[(size_t) juce::jlimit (0, 1, envelope)];
    if (from.empty()) return false;
    const auto [slot, shape] = from.back();
    from.pop_back();
    undoStack[(size_t) envelope].push_back ({ slot, getShape (envelope, slot) });
    setShape (envelope, slot, shape, false);
    if (getSlot (envelope) != slot) setSlot (envelope, slot);
    return true;
}
int TriadTime::getSlot (int envelope) const
{
    const auto* p = envelope == timeEnvelope ? timeSlot : volumeSlot;
    return juce::jlimit (0, numSlots - 1, p->get() - 1);
}
void TriadTime::setSlot (int envelope, int slot)
{
    auto* p = envelope == timeEnvelope ? timeSlot : volumeSlot;
    p->beginChangeGesture();
    *p = juce::jlimit (1, numSlots, slot + 1);
    p->endChangeGesture();
}
int TriadTime::getLength (int envelope) const
{
    const auto* p = envelope == timeEnvelope ? timeLength : volumeLength;
    const auto& list = syncedLengths();
    return list[(size_t) juce::jlimit (0, (int) list.size() - 1, p->getIndex())];
}
void TriadTime::setLength (int envelope, int lengthIndex)
{
    if (! (envelope == timeEnvelope ? isTimeLength (lengthIndex) : isVolumeLength (lengthIndex))) return;
    const int choice = lengthChoice (lengthIndex);
    if (choice < 0) return;
    auto* p = envelope == timeEnvelope ? timeLength : volumeLength;
    p->beginChangeGesture();
    *p = choice;
    p->endChangeGesture();
}
float TriadTime::getPhase (int envelope) const { return phases[(size_t) juce::jlimit (0, 1, envelope)].load (std::memory_order_relaxed); }
float TriadTime::getPhaseNow (int envelope) const { return getPhase (envelope) < 0.0f ? -1.0f : clocks[(size_t) juce::jlimit (0, 1, envelope)].now(); }
void TriadTime::handleAsyncUpdate() { updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }

// ---- State ----------------------------------------------------------------------------------------------------
void TriadTime::getStateInformation (juce::MemoryBlock& data)
{
    juce::XmlElement root ("TriadTime");
    root.setAttribute ("version", 2);   // 2: the TIME grid reaches one pattern length back (1: two)
    for (auto* p : getParameters())
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (p))
            root.setAttribute (withId->getParameterID(), (double) withId->getValue());
    root.setAttribute ("grid", gridDivision.load());
    root.setAttribute ("gridTriplet", gridTriplet.load());
    for (int e = 0; e < 2; ++e)
        for (int s = 0; s < numSlots; ++s)
            if (auto x = mod::toXml (getShape (e, s), e == timeEnvelope ? "Time" : "Volume"))
            {
                x->setAttribute ("slot", s + 1);
                root.addChildElement (x.release());
            }
    copyXmlToBinary (root, data);
}
void TriadTime::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName ("TriadTime")) return;
    for (auto* p : getParameters())
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (p))
            p->setValueNotifyingHost (xml->hasAttribute (withId->getParameterID()) ? (float) xml->getDoubleAttribute (withId->getParameterID()) : p->getDefaultValue());
    gridDivision = juce::jlimit (4, 64, xml->getIntAttribute ("grid", 64));   // (saved before 0.25.0: the window always opened at 1/64)
    gridTriplet = xml->getBoolAttribute ("gridTriplet", false);
    // Saved before the order could be swapped (0.17.0): TIME plays first, as it always did.
    if (! xml->hasAttribute ("volumeFirst") && volumeFirst != nullptr) volumeFirst->setValueNotifyingHost (0.0f);
    for (int e = 0; e < 2; ++e)
        for (int s = 0; s < numSlots; ++s) setShape (e, s, slotPreset (e, s), false);
    for (auto* x : xml->getChildIterator())
    {
        const int e = x->hasTagName ("Time") ? timeEnvelope : x->hasTagName ("Volume") ? volumeEnvelope : -1;
        const int s = x->getIntAttribute ("slot") - 1;
        if (e < 0 || s < 0 || s >= numSlots) continue;
        auto shape = mod::fromXml (x);
        // Saved by Triad Time 0.8 / 0.9, whose TIME grid reached twice the pattern's length back: the same delays on
        // today's grid (one length back). Anything further back than one length stays at the bottom.
        if (e == timeEnvelope && xml->getIntAttribute ("version", 1) < 2)
            for (auto& p : shape) p.y = juce::jmax (0.0f, 2.0f * p.y - 1.0f);
        if (shape.size() >= 2) setShape (e, s, shape, false);
    }
    for (auto& u : undoStack) u.clear();
    for (auto& r : redoStack) r.clear();
    ++songsLoaded;
}

// ---- Editor -----------------------------------------------------------------------------------------------------
namespace
{
// The TIME and VOLUME colours (lines, tabs, knobs): from the theme, any colour Thomas likes.
const juce::Colour& timeColour = currentPalette.timeLine;
const juce::Colour& volumeColour = currentPalette.volumeLine;

struct EnvelopeHost final : ShapeHost
{
    EnvelopeHost (TriadTime& p, int e) : processor (p), envelope (e) {}
    TriadTime& processor;
    int envelope;
    mod::Shape getShape() const override { return processor.getShape (envelope, processor.getSlot (envelope)); }
    void setShape (const mod::Shape& s, bool undoable) override { processor.setShape (envelope, processor.getSlot (envelope), s, undoable); }
    void beginEdit() override { processor.beginEdit (envelope); }
    bool canUndo() const override { return processor.canUndo (envelope); }
    bool canRedo() const override { return processor.canRedo (envelope); }
    bool undo() override { return processor.undo (envelope); }
    bool redo() override { return processor.redo (envelope); }
    int getLength() const override { return processor.getLength (envelope); }
    void setLength (int index) override { processor.setLength (envelope, index); }
    bool allowsLength (int index) const override
    {
        return envelope == TriadTime::timeEnvelope ? TriadTime::isTimeLength (index) : TriadTime::isVolumeLength (index);
    }
    float getPhase() const override { return processor.getPhase (envelope); }
    float getPhaseNow() const override { return processor.getPhaseNow (envelope); }
    juce::Colour getColour() const override { const auto& c = envelope == TriadTime::timeEnvelope ? timeColour : volumeColour; return processor.isOn (envelope) ? c : c.withMultipliedSaturation (0.12f).withMultipliedBrightness (0.62f); }   // (off: gray)
    juce::String valueLabel (int percent) const override
    {
        if (envelope != TriadTime::timeEnvelope) return juce::String (percent) + "%";
        // How far back, in parts of the pattern (as ShaperBox: 0 at the top, -4/4 at the bottom, one length back).
        const int quarters = juce::roundToInt ((100 - percent) / 25.0);
        return quarters == 0 ? juce::String ("0") : "-" + juce::String (quarters) + "/4";
    }
    bool squareGrid() const override { return true; }
    // Behind the grid (0.15.0, the gear's BEHIND THE GRID): the sound coming in, across the pattern (the waveform), or
    // its spectrum, as Triad's (the whole range lit in the envelope's colour).
    bool hasBackdrop() const override { return backdrop != TriadSettings::Backdrop::off; }
    bool backdropFollowsPlayhead() const override { return backdrop == TriadSettings::Backdrop::waveform; }
    void paintBackdrop (juce::Graphics& g, juce::Rectangle<float> plot) override
    {
        if (backdrop == TriadSettings::Backdrop::spectrum)
        {
            processor.setTracedEnvelope (-1);
            if (spectrumView == nullptr) spectrumView = std::make_unique<triad::ui::SpectrumBackdrop>();
            spectrumView->paint (g, plot, processor.getSpectrumTap(), processor.getSampleRateForDisplay(), 20.0f, 20000.0f, getColour());
            return;
        }
        processor.setTracedEnvelope (envelope);
        processor.readTrace (level, age);
        triad::ui::drawWaveTrace (g, plot, level, age, getColour(), std::numeric_limits<float>::quiet_NaN());
    }
    TriadSettings::Backdrop backdrop = TriadSettings::Backdrop::off;   // the setting (Triad Time's gear, or Triad's)
    std::array<float, triad::WaveTrace::bins> level {};
    std::array<int, triad::WaveTrace::bins> age {};
    std::unique_ptr<triad::ui::SpectrumBackdrop> spectrumView;
    bool shadeBelowDiagonal() const override { return envelope == TriadTime::timeEnvelope; }
    bool offersTimePresets() const override { return envelope == TriadTime::timeEnvelope; }
    bool ducksFirst() const override { return true; }
    juce::String segmentLabel (const mod::Point& from, const mod::Point& to) const override
    {
        if (envelope != TriadTime::timeEnvelope) return {};
        return TriadTime::pitchText (TriadTime::segmentSpeed (from, to));
    }
    int segmentLabelMode() const override { return envelope == TriadTime::timeEnvelope ? labelMode : 0; }
    int labelMode = (int) TriadSettings::PitchLabels::dragging;   // the setting (Triad Time's gear, Triad's gear)
};

// The heart beside PATTERN (0.17.0): the pattern playing into FAVORITES as it is drawn now, or out again (the pattern
// buttons that had their own hearts became the PATTERN menu).
class PatternHeart final : public juce::Button
{
public:
    PatternHeart() : juce::Button ("patternHeart") { stitch::setHint (*this, "A favorite"); }
    bool favourite = false;
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        if (! triad::stitch::enabled())   // (Sound Stitch's look: the heart alone)
        {
            g.setColour (currentPalette.controls.brighter (down ? 0.15f : over ? 0.07f : 0.0f));
            g.fillRoundedRectangle (r, 4.0f);
        }
        triad::ui::drawHeart (g, r.withSizeKeepingCentre (14.0f, 14.0f), favourite, over, dimTextColour.withAlpha (0.8f));
    }
};

class MixPanel final : public juce::Component
{
public:
    // 0.25.0 (Thomas: "we don't need to see this the whole time"): Time, Volume, Smooth, Attack and Release in a drawer, as
    // the faders of Generate.
    static constexpr int preferredHeight = 194;
    void setFaders (std::vector<std::pair<juce::String, juce::Slider*>> list)
    {
        rows = std::move (list);
        for (auto& r : rows) { addAndMakeVisible (*r.second); r.second->onValueChange = [this] { repaint(); }; }
    }
    void resized() override { for (int i = 0; i < (int) rows.size(); ++i) rows[(size_t) i].second->setBounds (row (i).withTrimmedLeft (62).withTrimmedRight (54)); }
    void paint (juce::Graphics& g) override
    {
        g.setFont (stitch::body (12.0f));
        for (int i = 0; i < (int) rows.size(); ++i)
        {
            auto line = row (i);
            const auto& s = *rows[(size_t) i].second;
            g.setColour (triad::stitch::quiet (0.5f));
            g.drawText (rows[(size_t) i].first, line.removeFromLeft (60), juce::Justification::centredLeft, false);
            const double v = s.getValue();
            const bool ms = s.getProperties()["triadUnit"].toString() == "ms";
            g.setColour (triad::stitch::quiet (0.95f));
            g.drawText (ms ? juce::String (v, v < 9.95 ? 1 : 0) + " ms" : juce::String (juce::roundToInt (v)) + "%", line.removeFromRight (52), juce::Justification::centredRight, false);
        }
    }
private:
    // (the two mixes, a little room, then the three times)
    juce::Rectangle<int> row (int i) const { return getLocalBounds().reduced (10, 0).withHeight (28).withY ((getHeight() - 5 * 30 - 14) / 2 + i * 30 + (i > 1 ? 14 : 0)); }
    std::vector<std::pair<juce::String, juce::Slider*>> rows;
};

// Time or Volume on or off (0.30.0). way: how it looks (the drawings 944 to 948, until Thomas has chosen).
int& onOffWay = TriadTime::onOffWay;
class OnOff final : public juce::Button
{
public:
    OnOff() : juce::Button ("onOff") { setClickingTogglesState (false); setMouseCursor (juce::MouseCursor::PointingHandCursor); setWantsKeyboardFocus (false); }
    juce::Colour colour;
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const bool on = getToggleState(); const auto r = getLocalBounds().toFloat(); const auto m = r.getCentre(); const auto rest = triad::stitch::quiet (over ? 0.75f : 0.42f), lit = on ? colour.withMultipliedBrightness (over ? 1.15f : 1.0f) : rest; g.setColour (lit);
        if (onOffWay == 1) { g.setFont (stitch::body (11.5f, true)); g.drawText (on ? "On" : "Off", getLocalBounds(), juce::Justification::centredLeft, false); }
        if (onOffWay == 2) { juce::Path p; p.addCentredArc (m.x, m.y + 0.8f, 5.4f, 5.4f, 0.0f, 0.62f, juce::MathConstants<float>::twoPi - 0.62f, true); p.startNewSubPath (m.x, m.y - 6.2f); p.lineTo (m.x, m.y - 0.6f); g.strokePath (p, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        if (onOffWay == 3) { if (on) { g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.55f), m, colour.withAlpha (0.0f), m.translated (7.5f, 0), true)); g.fillEllipse (juce::Rectangle<float> (15, 15).withCentre (m)); g.setColour (colour.interpolatedWith (juce::Colours::white, 0.45f)); g.fillEllipse (juce::Rectangle<float> (5.4f, 5.4f).withCentre (m)); } else g.drawEllipse (juce::Rectangle<float> (5.4f, 5.4f).withCentre (m), 1.2f); }
        if (onOffWay == 4) { const auto b = juce::Rectangle<float> (21.0f, 11.0f).withCentre (m); g.setColour (on ? colour.withAlpha (0.34f) : triad::stitch::quiet (0.14f)); g.fillRoundedRectangle (b, 5.5f); g.setColour (lit); g.drawRoundedRectangle (b.reduced (0.5f), 5.0f, 1.0f); g.setColour (on ? colour.interpolatedWith (juce::Colours::white, 0.35f) : rest); g.fillEllipse (juce::Rectangle<float> (6.6f, 6.6f).withCentre ({ on ? b.getRight() - 5.5f : b.getX() + 5.5f, m.y })); }
    }
};
class TriadTimeEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TriadTimeEditor (TriadTime& p) : AudioProcessorEditor (p), processor (p)
    {
        // Sound Stitch's look (0.23.0): its colours, type and controls, as Triad's window.
        wearLook (*this, LookOwner::time); look.owner = LookOwner::time;   // (its own colours, in Triad too)
        triad::stitch::enabled() = true;
        triad::stitch::applyPalette();
        look.applyTheme();
        look.setDefaultSansSerifTypeface (stitch::body (13.0f, true).getTypefacePtr());
        setLookAndFeel (&look);
        for (auto* tab : { &timeTab, &volumeTab })
        {
            tab->setClickingTogglesState (false);
            tab->onGrow = [this] { layoutNames(); };
            // Their icons (526), in their lines' colours, whatever those are changed to.
            tab->signSize = { 28.4f, 20.0f }; tab->signPeriod = triad::moving::ringsPeriod;
            tab->sign = [volume = tab == &volumeTab] (juce::Graphics& g, juce::Rectangle<float> r, double t, juce::Colour c, float lit, float alpha) { triad::moving::drawRings (g, r, t, c, volume, lit, alpha); };
            addAndMakeVisible (*tab);
        }
        stitch::setHint (timeTab, "How far back it plays", "right-click: on, off");
        stitch::setHint (volumeTab, "How loud it is", "right-click: on, off");
        timeTab.onClick = [this] { showEnvelope (TriadTime::timeEnvelope); };
        volumeTab.onClick = [this] { showEnvelope (TriadTime::volumeEnvelope); };
        for (int e = 0; e < 2; ++e) { tabOf (e).onRight = [this, e] { toggle (e); }; switches[(size_t) e].onClick = [this, e] { toggle (e); }; addAndMakeVisible (switches[(size_t) e]); } showSwitches();
        // Drag one tab past the other to swap the order the sound goes through them (0.17.0): left first.
        for (auto* tab : { &timeTab, &volumeTab }) tab->addMouseListener (this, false);
        shownVolumeFirst = processor.isVolumeFirst();
        // 0.28.0 (714: "patterns on top like the presets"): the presets of the section one is in, one to the next. The twelve patterns are still there
        // for the DAW, which switches them ("TIME pattern", "VOLUME pattern").
        turning.setSizes (20.0f, 16.0f, 13.0f, true); turning.colour = stitch::paper(); turning.onAll = [this] { shapes.showCategoryMenu(); }; turning.onChoose = [this] (int k) { shapes.walkTo (k); refreshSlots(); };
        addAndMakeVisible (turning); shapes.onWalk = [this] { refreshSlots(); }; generator.onDrawn = [this] { shapes.forgetWalk(); };
        patternHeart.onClick = [this] { togglePatternFavourite (processor.getSlot (envelope)); };
        addAndMakeVisible (patternHeart);
        // 0.29.0 (Thomas's drawing): Undo and Redo up here, right of Volume.
        shapes.setUndoOutside(); addAndMakeVisible (shapes.getUndoButton()); addAndMakeVisible (shapes.getRedoButton());
        // A shape's name: on the same page as in Triad, when it is saved and when it gets another one.
        addChildComponent (nameSheet);
        shapes.askName = [this] (const juce::String& title, const juce::String& initial, std::function<void (const juce::String&)> done)
        {
            triad::stitch::NameSheet::Ask a; a.title = title; a.empty = "Name this shape"; a.text = initial; a.go = title.startsWith ("Rename") ? "Rename" : "Save";
            a.done = [done = std::move (done)] (const juce::String& name, int, bool) -> juce::String { if (name.isEmpty()) return "It needs a name"; done (name); return {}; }; nameSheet.show (std::move (a));
        };
        shapes.onChange = [this] { refreshSlots(); };
        takeGrid();
        shapes.setLayout (ShapePanel::Layout::browser);   // 0.16.1: Thomas's layout (presets in a browser under the grid)
        addAndMakeVisible (shapes);
        addAndMakeVisible (shapes.getBrowser());
        generator.setTarget (&shapes.getEditor());
        generator.onKeep = [this] { shapes.keepGenerated(); };
        addAndMakeVisible (generator);
        if (GenerateDrawer::enabled)   // (0.23.0 mock-up: Generate in a drawer, the presets 7 across)
        {
            drawer.setContent (generator);
            addChildComponent (drawer);
            addAndMakeVisible (drawer.getButton());
        }
        struct KnobSetup { triad::stitch::ValueSlider* knob; juce::RangedAudioParameter* parameter; juce::Colour colour; bool ms; const char* tip; };
        for (const auto& k : { KnobSetup { &timeMixKnob, processor.timeMix, timeColour, false, "How much of Time" },
                               KnobSetup { &volumeMixKnob, processor.volumeMix, volumeColour, false, "How much of Volume" },
                               KnobSetup { &smoothingKnob, processor.smoothing, timeColour, true,
                                           "No clicks at the jumps" },
                               KnobSetup { &attackKnob, processor.attack, volumeColour, true, "How fast it opens" },
                               KnobSetup { &releaseKnob, processor.release, volumeColour, true, "How fast it closes" } })
        {
            k.knob->setSliderStyle (juce::Slider::LinearHorizontal);
            k.knob->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            k.knob->setColour (juce::Slider::trackColourId, k.colour);
            if (k.ms) k.knob->getProperties().set ("triadUnit", "ms");
            stitch::setHint (*k.knob, k.tip);
            k.knob->typeArea = [knob = k.knob] { return knob->getBounds().withX (knob->getRight()).withWidth (56).withSizeKeepingCentre (56, 22); };   // over its value
            attachments.push_back (std::make_unique<juce::SliderParameterAttachment> (*k.parameter, *k.knob));
        }
        mixPanel.setFaders ({ { "Time", &timeMixKnob }, { "Volume", &volumeMixKnob }, { "Smooth", &smoothingKnob }, { "Attack", &attackKnob }, { "Release", &releaseKnob } });
        mixDrawer.setIcon (GenerateDrawer::Icon::mix, "Time and Volume");
        mixDrawer.setContent (mixPanel);
        addChildComponent (mixDrawer);
        addAndMakeVisible (mixDrawer.getButton());
        mixDrawer.onOpen = [this] { drawer.setOpen (false); };
        drawer.onOpen = [this] { mixDrawer.setOpen (false); };
        shapes.setOneRow (true, 112);
        gearButton.onClick = [this] { settingsPanel.open(); };
        addAndMakeVisible (gearButton); updateDot.over (gearButton);
        addAndMakeVisible (mark);
        SettingsPanel::apply (*settings);
        startGrid = settings->getTimeStart();
        settingsPanel.window.changed = [this] { settingsChanged(); };
        addChildComponent (settingsPanel);
        applyLabelMode (settings->getPitchLabels());
        applyBackdrop();
        showEnvelope (TriadTime::timeEnvelope);
        hints = stitch::makeHints (*this);
        // The grid spans the whole window at ShaperBox's proportions (1 bar across is 3.48 x 1 bar down), so a line drawn at
        // ShaperBox's angle bends the pitch as much (a cut from 0 to -1/16 over 1/8 = an octave down).
        setSize (windowWidth, windowHeight);
        startTimerHz (15);
    }
    ~TriadTimeEditor() override
    {
        syncGrid();
        processor.setTracedEnvelope (-1);
        processor.getSpectrumTap().active.store (false);
        setLookAndFeel (nullptr);
    }
    void showEnvelope (int e)
    {
        const LookScope scope (LookOwner::time);
        envelope = e;
        generator.setTasteKey (e == TriadTime::timeEnvelope ? "time" : "volume");   // the check and the X train each its own taste
        // TIME's dice draws from the Gross Beat banks' time patterns or Triad Time's TIME presets; VOLUME's from the banks' volume ones.
        if (e == TriadTime::timeEnvelope) generator.setSources ({ mod::Source::grossBeatTime, mod::Source::timePresets });
        else generator.setSources ({ mod::Source::grossBeatVolume, mod::Source::infiltrator });
        timeTab.setToggleState (e == TriadTime::timeEnvelope, juce::dontSendNotification);
        volumeTab.setToggleState (e == TriadTime::volumeEnvelope, juce::dontSendNotification);
        for (auto* tab : { &timeTab, &volumeTab })
        {
            const auto c = tab == &timeTab ? timeColour : volumeColour; tab->colour = c;
            tab->setColour (juce::TextButton::buttonColourId, tab->getToggleState() ? c.withAlpha (0.85f) : slotRow);
            tab->setColour (juce::TextButton::buttonOnColourId, c.withAlpha (0.85f));
            tab->setColour (juce::TextButton::textColourOnId, inkColour);
            tab->setColour (juce::TextButton::textColourOffId, tab->getToggleState() ? inkColour : c);
        }
        shapes.setHost (&hostFor (e));
        refreshSlots();
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (background);
        auto header = getLocalBounds().removeFromTop (headerHeight).reduced (16, 0);
        if (triad::stitch::enabled())
        {
            // Sound Stitch's look: the name is the mark's (0.26.0), no tips (the hints say them).
            const auto& left = processor.isVolumeFirst() ? volumeTab : timeTab;
            const float x = (float) left.getRight() + 5.0f, y = (float) left.getBounds().getCentreY();
            juce::Path arrow;
            arrow.startNewSubPath (x, y - 4.0f); arrow.lineTo (x + 4.0f, y); arrow.lineTo (x, y + 4.0f);
            g.setColour (triad::stitch::quiet (0.35f));
            g.strokePath (arrow, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            return;
        }
        g.setColour (textColour);
        g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
        g.drawText ("TRIAD TIME", header.removeFromLeft (170), juce::Justification::centredLeft);
        g.setColour (dimTextColour);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText ("by Thomas Ross", header.removeFromLeft (110), juce::Justification::centredLeft);
        // Between the tabs: which way the sound goes.
        {
            const auto& left = processor.isVolumeFirst() ? volumeTab : timeTab;
            const float x = (float) left.getRight() + 4.0f, y = (float) left.getBounds().getCentreY();
            juce::Path arrow;
            arrow.addTriangle (x, y - 4.0f, x, y + 4.0f, x + 6.0f, y);
            g.setColour (dimTextColour);
            g.fillPath (arrow);
        }
        // The tips, top right (Thomas's layout).
        auto tips = juce::Rectangle<int> (patternHeart.getRight() + 16, 0, getWidth() - 16 - 44 - (patternHeart.getRight() + 16), headerHeight);
        g.setFont (juce::FontOptions (10.5f));
        g.drawFittedText (u8 ("Double-click: add point \xc2\xb7 Drag: move \xc2\xb7 Double-click a point: delete"), tips.removeFromTop (tips.getHeight() / 2).withTrimmedTop (8),
                          juce::Justification::bottomRight, 1, 0.9f);
        g.drawFittedText (u8 ("Small dot: curve \xc2\xb7 Drag across: select points \xc2\xb7 Right-click: more"), tips.withTrimmedBottom (8),
                          juce::Justification::topRight, 1, 0.9f);
    }
    // The pitch labels on the TIME lines: from the settings (shared with Triad's settings and every Triad Time).
    void applyLabelMode (TriadSettings::PitchLabels mode)
    {
        if (timeHost.labelMode == (int) mode) return;
        timeHost.labelMode = (int) mode;
        shapes.getEditor().repaint();
    }
    // The sound behind the grid, as set in the gear (here or in Triad's).
    void applyBackdrop()
    {
        const auto mode = settings->getTimeBackdrop();
        if (mode == timeHost.backdrop) return;
        timeHost.backdrop = volumeHost.backdrop = mode;
        if (mode != TriadSettings::Backdrop::waveform) processor.setTracedEnvelope (-1);
        if (mode != TriadSettings::Backdrop::spectrum) processor.getSpectrumTap().active.store (false);
        shapes.getEditor().repaint();
    }
public:
    TriadSettings::Backdrop getBackdrop() const noexcept { return timeHost.backdrop; }
private:
    // Whatever was chosen in the settings shows at once.
    void settingsChanged()
    {
        applyLabelMode (settings->getPitchLabels()); applyBackdrop();
        const auto start = settings->getTimeStart(); auto& grid = shapes.getEditor();
        if (start.grid != startGrid.grid || start.triplet != startGrid.triplet) { grid.gridDivision = start.grid; grid.triplet = start.triplet; }
        startGrid = start; grid.repaint(); repaint();
    }
    // The grid's division is the plug-in's (kept with the song): to the window when it opens or a song is loaded, and back.
    void takeGrid()
    {
        auto& e = shapes.getEditor();
        gridSeen = processor.gridDivision.load(); tripletSeen = processor.gridTriplet.load();
        e.gridDivision = gridSeen; e.triplet = tripletSeen;
        e.repaint();
    }
    void syncGrid()
    {
        auto& e = shapes.getEditor();
        if (processor.gridDivision.load() != gridSeen || processor.gridTriplet.load() != tripletSeen) { takeGrid(); return; }
        if (e.gridDivision == gridSeen && e.triplet == tripletSeen) return;
        gridSeen = e.gridDivision; tripletSeen = e.triplet;
        processor.gridDivision = gridSeen; processor.gridTriplet = tripletSeen;
    }
    int gridSeen = 64;
    bool tripletSeen = false;
    void themeChanged()
    {
        // A new theme (from here or another plug-in): re-colour what was set up once, then redraw everything.
        if (triad::stitch::enabled()) triad::stitch::applyPalette();
        look.applyTheme();
        for (auto* knob : { &timeMixKnob, &smoothingKnob }) knob->setColour (juce::Slider::trackColourId, timeColour);
        for (auto* knob : { &volumeMixKnob, &attackKnob, &releaseKnob }) knob->setColour (juce::Slider::trackColourId, volumeColour);
        showEnvelope (envelope);
        sendLookAndFeelChange();
        repaint();
    }
    // 0.25.0 (Thomas): the header, the grid as large as the window lets it, everything to press on one line, the presets.
    static constexpr int windowWidth = 1300, windowHeight = 687, headerHeight = 54, presetsHeight = 130, bottomMargin = 8;
    // Time and Volume, in the order the sound goes through them, left first: the one shown is larger, the other makes room.
    void layoutNames()
    {
        auto& first = processor.isVolumeFirst() ? volumeTab : timeTab; auto& second = processor.isVolumeFirst() ? timeTab : volumeTab;
        const int before = onOffWay == 2 ? 18 : 0, up = onOffWay == 1 || onOffWay == 4 ? 5 : 0; int x = namesArea.getX() - (onOffWay == 2 ? 16 : 0);
        for (auto* t : { &first, &second })
        {
            auto& s = switches[t == &timeTab ? (size_t) TriadTime::timeEnvelope : (size_t) TriadTime::volumeEnvelope]; s.setVisible (onOffWay > 0); t->getProperties().set ("hintDown", up > 0 || onOffWay == 3 ? 12 : 0); t->setBounds (namesArea.withX (x + before).withWidth (t->width()).translated (0, -up)); const int word = t->getX() + 36, foot = namesArea.getBottom();
            s.setBounds (onOffWay == 1 ? juce::Rectangle<int> (word, foot - 12, 30, 15) : onOffWay == 2 ? juce::Rectangle<int> (x - 2, namesArea.getCentreY() - 11, 20, 22) : onOffWay == 3 ? juce::Rectangle<int> (t->getX() + 5, foot - 8, 18, 14) : juce::Rectangle<int> (word - 2, foot - 11, 27, 15)); x = t->getRight() + (onOffWay == 2 ? 14 : 20);
        }
        repaint (namesArea);
    }
    juce::Rectangle<int> namesArea;
    // On and off (0.30.0): a right-click on a name, or the small switch by it.
    triad::stitch::NameWord& tabOf (int e) { return e == TriadTime::timeEnvelope ? timeTab : volumeTab; }
    void toggle (int e) { processor.setOn (e, ! processor.isOn (e)); showSwitches(); }
    void showSwitches() { for (int e = 0; e < 2; ++e) { const bool on = shownOn[(size_t) e] = processor.isOn (e); tabOf (e).setOff (! on); auto& s = switches[(size_t) e]; s.colour = e == TriadTime::timeEnvelope ? timeColour : volumeColour; s.setToggleState (on, juce::dontSendNotification); stitch::setHint (s, on ? "Turn it off" : "Turn it on"); s.repaint(); } shapes.getEditor().repaint(); layoutNames(); }
    void resized() override
    {
        auto r = getLocalBounds().reduced (16, 0);
        auto header = r.removeFromTop (headerHeight);
        gearButton.setBounds (header.removeFromRight (32).withSizeKeepingCentre (32, 30)); updateDot.follow (gearButton);
        settingsPanel.setBounds (getLocalBounds());
        const bool words = triad::stitch::enabled();   // Sound Stitch's look: the tabs are words
        mark.setBounds (header.removeFromLeft (words ? 284 : 290).withTrimmedRight (1).translated (-13, 0));   // Triad Time by Thomas Ross
        auto tabs = header.withSizeKeepingCentre (header.getWidth(), 36);
        namesArea = tabs.removeFromLeft (250).withTrimmedRight (12); layoutNames();
        turning.setBounds (juce::Rectangle<int> (504, 36).withCentre ({ 860, tabs.getCentreY() })); patternHeart.setBounds (juce::Rectangle<int> (30, 30).withCentre ({ 1149, tabs.getCentreY() }));
        shapes.getUndoButton().setBounds (juce::Rectangle<int> (34, 26).withCentre ({ 527, tabs.getCentreY() })); shapes.getRedoButton().setBounds (juce::Rectangle<int> (34, 26).withCentre ({ 565, tabs.getCentreY() })); nameSheet.setBounds (getLocalBounds());
        r.removeFromBottom (bottomMargin);
        const auto presets = r.removeFromBottom (presetsHeight);
        shapes.getBrowser().setBounds (presets);
        shapes.setBrowserColumns (7, 0);
        shapes.setBounds (r);
        hints->setBounds (getLocalBounds());
        // The two drawers' icons end the line; open, they slide in over the presets' right end and the line.
        auto end = shapes.getToolbarEnd().translated (shapes.getX(), shapes.getY()).withTrimmedRight (6);
        drawer.getButton().setBounds (end.removeFromRight (48).withSizeKeepingCentre (48, 40));
        mixDrawer.getButton().setBounds (end.removeFromRight (58).withSizeKeepingCentre (58, 34));
        const auto open = [&presets] (int height) { return juce::Rectangle<int> (presets.getRight() - 300, presets.getBottom() - height - 12, 300, height + 12); };
        drawer.setOpenArea (open (GeneratorPanel::preferredHeight));
        mixDrawer.setOpenArea (open (MixPanel::preferredHeight));
        for (auto* d : { &drawer, &mixDrawer }) { d->toFront (false); d->getButton().toFront (false); }
        for (auto* d : { &drawer, &mixDrawer }) if (d->isOpen()) d->toFront (false);
        settingsPanel.toFront (false);
    }
    ShapePanel& getShapePanel() noexcept { return shapes; }
    // The heart on pattern button s (1-12) of the envelope shown: its shape into FAVORITES, or out again.
    void togglePatternFavourite (int s)
    {
        const auto shape = processor.getShape (envelope, s);
        const auto walk = shapes.getWalk(); const auto name = walk.at >= 0 ? walk.names[walk.at] : juce::String (envelope == TriadTime::timeEnvelope ? "Time" : "Volume") + " wave";
        const bool now = triad::favouriteShapes::toggle (name, shape);
        favouritesSeen = triad::favouriteShapes::version();
        juce::ignoreUnused (now);
        refreshSlots();
    }
    bool isPatternFavourite (int s) const
    {
        return s >= 0 && s < TriadTime::numSlots && triad::favouriteShapes::contains (processor.getShape (envelope, s));
    }
private:
    juce::int64 favouritesSeen = 0;
    EnvelopeHost& hostFor (int e) { return e == TriadTime::timeEnvelope ? timeHost : volumeHost; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        // A tab dragged past the other one: swap the order (once per drag).
        const bool isTab = e.eventComponent == &timeTab || e.eventComponent == &volumeTab;
        if (! isTab || swappedThisDrag) return;
        const bool leftTab = e.eventComponent == (processor.isVolumeFirst() ? &volumeTab : &timeTab);
        const int dx = e.getDistanceFromDragStartX();
        if ((leftTab && dx > 60) || (! leftTab && dx < -60))
        {
            processor.setVolumeFirst (! processor.isVolumeFirst());
            swappedThisDrag = true;
            orderChanged();
        }
    }
    void mouseUp (const juce::MouseEvent&) override { swappedThisDrag = false; }
    void orderChanged()
    {
        shownVolumeFirst = processor.isVolumeFirst();
        resized();
        repaint();
    }
    void refreshSlots()
    {
        shapes.setWalkPlace (juce::String (envelope) + "/" + juce::String (processor.getSlot (envelope))); const auto walk = shapes.getWalk(); if (walk.at >= 0) turning.set (walk.names, walk.at); else turning.rest (walk.names, walk.section);
        const bool favourite = isPatternFavourite (processor.getSlot (envelope));
        if (favourite != patternHeart.favourite) { patternHeart.favourite = favourite; patternHeart.repaint(); }
        shown[0] = processor.getSlot (0);
        shown[1] = processor.getSlot (1);
    }
    void timerCallback() override
    {
        shapes.updateToolbar();
        syncGrid();
        if (++settingsTicks >= 8)
        {
            settingsTicks = 0;
            applyLabelMode (settings->getPitchLabels());   // changed in Triad's settings
            applyBackdrop();
            if (ViewPanel::apply (*settings)) shapes.getEditor().repaint();   // moved in another window
            if (const auto v = triad::favouriteShapes::version(); v != favouritesSeen) { favouritesSeen = v; refreshSlots(); }   // hearts marked elsewhere
            if (processor.isVolumeFirst() != shownVolumeFirst) orderChanged();   // the DAW's automation or undo
        }
    }
    // Every frame of the screen (up to 120 a second): a pattern switched by automation (or one of Triad's LFOs)
    // shows at once.
    void frame (double time)
    {
        if (! pacer->due (lastFrame, time)) return;
        if (processor.isOn (0) != shownOn[0] || processor.isOn (1) != shownOn[1]) showSwitches();   // (the DAW, a preset, undo)
        // Other waves came in while it is open: a mutation, undo, a preset, another song (0.30.0: until then only its top line knew, the grid stayed as it was).
        if (const int n = processor.songsLoaded.load(); n != songs) { songs = n; shapes.setHost (&hostFor (envelope)); shapes.forgetWalks(); shapes.goToShown(); refreshSlots(); }
        if (processor.getSlot (0) != shown[0] || processor.getSlot (1) != shown[1])
        {
            shapes.setHost (&hostFor (envelope));   // (first: the top line names the wave that is on the grid)
            refreshSlots();
        }
    }
    TriadTime& processor;
    // Sound Stitch's look, on before any part is made (the shape panel's search field reads it as it is built).
    const bool stitchLook = [] { triad::stitch::enabled() = true; triad::stitch::applyPalette(); return true; }();
    triad::ui::TriadLook look;
    GenerateDrawer drawer, mixDrawer;
    int envelope = TriadTime::timeEnvelope;
    int shown[2] { -1, -1 }; std::array<bool, 2> shownOn { true, true }; std::array<OnOff, 2> switches;
    EnvelopeHost timeHost { processor, TriadTime::timeEnvelope }, volumeHost { processor, TriadTime::volumeEnvelope };
    triad::stitch::NameWord timeTab { "TIME" }, volumeTab { "VOLUME" };
    std::unique_ptr<juce::Button> gearOwner { stitch::makeSignButton (stitch::SignButton::gear, "Settings") }; juce::Button& gearButton { *gearOwner }; UpdateDot updateDot;
    juce::SharedResourcePointer<TriadSettings> settings;
    int settingsTicks = 0, songs = 0;
    triad::stitch::TurningNames turning { "Another wave" };
    PatternHeart patternHeart;
    triad::stitch::NameSheet nameSheet;
    bool shownVolumeFirst = false, swappedThisDrag = false;
    ShapePanel shapes;
    GeneratorPanel generator;
    triad::stitch::ValueSlider timeMixKnob, volumeMixKnob, smoothingKnob, attackKnob, releaseKnob;
    MixPanel mixPanel;
    std::vector<std::unique_ptr<juce::SliderParameterAttachment>> attachments;
    std::unique_ptr<stitch::Hints> hints;   // only the word (his pick 304)
    double lastFrame = 0.0;
    juce::SharedResourcePointer<triad::ui::FramePacer> pacer;
    juce::VBlankAttachment frames { this, [this] (double t) { frame (t); } };
    SettingsPanel settingsPanel { SettingsPanel::For::time };
    triad::signs::HeaderMark mark { "Triad Time", "by Thomas Ross" };   // (164)
    TriadSettings::TimeStart startGrid;
    triad::ui::ThemeWatcher themeWatcher { [this] { themeChanged(); }, triad::ui::LookOwner::time };   // last: the window is built when it first calls
};
}

juce::AudioProcessorEditor* TriadTime::createEditor() { const triad::ui::LookScope scope (triad::ui::LookOwner::time); return new TriadTimeEditor (*this); }

// ---- Triad's built-in format ---------------------------------------------------------------------------------------
std::vector<juce::PluginDescription> TriadBuiltInFormat::effects()
{
    std::vector<juce::PluginDescription> all { TriadTime::makeDescription() };
   #if ! TRIAD_TIME_PLUGIN
    for (const auto& group : StitchFx::groups())
        for (const auto& name : group.second) all.push_back (StitchFx::makeDescription (name));
   #endif
    return all;
}
void TriadBuiltInFormat::findAllTypesForFile (juce::OwnedArray<juce::PluginDescription>& results, const juce::String& id)
{
    for (const auto& d : effects())
        if (d.fileOrIdentifier == id) results.add (new juce::PluginDescription (d));
}
juce::String TriadBuiltInFormat::getNameOfPluginFromIdentifier (const juce::String& id)
{
    for (const auto& d : effects())
        if (d.fileOrIdentifier == id) return d.name;
    return id;
}
void TriadBuiltInFormat::createPluginInstance (const juce::PluginDescription& d, double rate, int block, PluginCreationCallback callback)
{
   #if ! TRIAD_TIME_PLUGIN
    if (const auto type = StitchFx::typeOf (d.fileOrIdentifier); type.isNotEmpty())
    {
        auto fx = std::make_unique<StitchFx> (type);
        fx->setRateAndBufferSizeDetails (rate, block);
        callback (std::move (fx), {});
        return;
    }
   #endif
    if (d.fileOrIdentifier != TriadTime::identifier) { callback (nullptr, "Unknown built-in effect: " + d.name); return; }
    auto instance = std::make_unique<TriadTime>();
    instance->setRateAndBufferSizeDetails (rate, block);
    callback (std::move (instance), {});
}

#if TRIAD_TIME_PLUGIN
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TriadTime(); }
#endif
