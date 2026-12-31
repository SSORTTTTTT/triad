#include "../InkMenu.h"
#include "../MovingIcons.h"
#include "StitchFx.h"
#include "StitchWidgets.h"
#include "DelaySigns.h"
#include "TurningNames.h"
#include "TypePanel.h"
#include "MultiLanes.h"
#include "../Look.h"
#include "../TriadTime.h"

using triad::live::Face;

// ---- What there is ------------------------------------------------------------------------------------------------------
const std::vector<std::pair<juce::String, juce::StringArray>>& StitchFx::groups()
{
    static const std::vector<std::pair<juce::String, juce::StringArray>> g {
        { "DISTORTION", { "Distortion", "Saturation", "Waveshaper", "Clipper" } },
        { "EQ + FILTER", { "EQ", "Filter" } },
        { "DYNAMICS", { "Compressor", "Multiband" } },
        { "MODULATION", { "Hyper / Dimension", "Chorus", "Flanger", "Phaser", "Bode" } },
        { "SPACE", { "Delay", "Reverb", "Convolve" } },
        { "STEREO", { "Utility" } } };
    return g;
}
juce::String StitchFx::identifierOf (const juce::String& type) { return prefix + type.toLowerCase().retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789"); }
juce::String StitchFx::typeOf (const juce::String& id)
{
    for (const auto& g : groups()) for (const auto& n : g.second) if (identifierOf (n) == id) return n;
    return {};
}
juce::PluginDescription StitchFx::makeDescription (const juce::String& type)
{
    juce::PluginDescription d;
    d.name = d.descriptiveName = type;
    d.pluginFormatName = TriadTime::formatName;
    d.category = "Fx";
    for (const auto& g : groups())
        if (g.second.contains (type))
            d.category = "Fx|" + juce::String (g.first == "DISTORTION" ? "Distortion" : g.first == "EQ + FILTER" ? "EQ" : g.first == "DYNAMICS" ? "Dynamics" : g.first == "MODULATION" ? "Modulation"
                                               : g.first == "STEREO" ? "Spatial" : type == "Delay" ? "Delay" : "Reverb");
    d.manufacturerName = "Thomas Ross";
    d.version = TRIAD_VERSION;
    d.fileOrIdentifier = identifierOf (type);
    d.uniqueId = d.deprecatedUid = d.fileOrIdentifier.hashCode();
    d.isInstrument = false;
    d.numInputChannels = d.numOutputChannels = 2;
    return d;
}

// ---- A knob: the LFOs and the Matrix move it like any plug-in's parameter ---------------------------------------------------
class StitchFx::Knob final : public juce::HostedAudioProcessorParameter
{
public:
    Knob (StitchFx& f, int i, const juce::String& n, float start) : fx (f), number (i), name (n), first (start), value (start) {}
    juce::String getParameterID() const override { return "k" + juce::String (number); }
    float getValue() const override { return value.load (std::memory_order_relaxed); }
    void setValue (float v) override { value.store (juce::jlimit (0.0f, 1.0f, v), std::memory_order_relaxed); }
    float getDefaultValue() const override { return first; }
    juce::String getName (int length) const override { return name.substring (0, length); }
    juce::String getLabel() const override { return {}; }
    juce::String getText (float v, int length) const override { const auto t = fx.shown->knobText (number, juce::jlimit (0.0f, 1.0f, v)); return length > 0 ? t.substring (0, length) : t; }
    float getValueForText (const juce::String& t) const override { return fx.shown->normalise (number, t.getFloatValue()); }
private:
    StitchFx& fx; const int number; const juce::String name; const float first; std::atomic<float> value;
};

// ---- The effect -----------------------------------------------------------------------------------------------------------
StitchFx::StitchFx (const juce::String& type)
    : AudioPluginInstance (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                            .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      kind (type), shown (Face::make (type)), live (triad::live::create (type))
{
    jassert (live != nullptr && live->knobs().size() == (size_t) shown->numKnobs());
    const auto n = (size_t) shown->numKnobs();
    notes = std::make_unique<std::atomic<int>[]> (n); noteAt = std::make_unique<std::atomic<float>[]> (n);
    for (size_t i = 0; i < n; ++i)
    {
        notes[i] = 0; noteAt[i] = 0.0f;
        const float start = shown->get ((int) i);
        auto k = std::make_unique<Knob> (*this, (int) i, shown->fixedName ((int) i), start);
        knobs.push_back (k.get()); facePlace.push_back (start);
        addHostedParameter (std::move (k));
    }
    mode = shown->mode(); times = shown->times(); for (size_t i = 0; i < n; ++i) { notes[i] = shown->defaultNote ((int) i); noteAt[i] = facePlace[i]; }   // (0.31.0: a new Delay stands at 1/4)
    for (auto& r : ring) { r = std::make_unique<std::atomic<float>[]> (ringSize); for (int i = 0; i < ringSize; ++i) r[(size_t) i] = 0.0f; }
    moment.setSize (2, 4096); moment.clear();
    shown->notesHeard = [this] { return notesHeard.load(); }; shown->loudness = [this] { return loudness.load(); }; shown->laneLevels = [this] (float* to, int most) { return live->laneLevels (to, most); };
    options (*shown); keep();
    live->setTree (kept.createCopy()); serve();
    if (kind == "Convolve") startTimerHz (8);                   // only its spaces are made outside the audio thread
}
StitchFx::~StitchFx() { stopTimer(); cancelPendingUpdate(); }

bool StitchFx::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}
double StitchFx::getTailLengthSeconds() const { return kind == "Reverb" || kind == "Convolve" || kind == "Delay" ? 12.0 : kind == "Bode" || kind == "Filter" ? 4.0 : 0.5; }
void StitchFx::prepareToPlay (double sampleRate, int maximumBlock)
{
    rate = sampleRate > 0.0 ? sampleRate : 48000.0;
    pair.setSize (2, juce::jmax (16, maximumBlock));
    live->setMode (mode.load());
    const double tempo = bpm.load();
    for (int i = 0; i < numKnobs(); ++i) live->setKnob (i, plainNow (i, tempo));
    live->prepare (rate);
    setLatencySamples (live->latency());
}
float StitchFx::plainNow (int i, double tempo) const
{
    const float v = knobs[(size_t) i]->getValue(), k = speedOf (i); const int note = notes[(size_t) i].load (std::memory_order_relaxed);
    if (note <= 0) return shown->plain (i, v, 0, tempo) * k;
    // A note value at the song's tempo; what an LFO adds to the knob is added from there.
    const float at = shown->plain (i, v, note, tempo), moved = v - noteAt[(size_t) i].load (std::memory_order_relaxed);
    return std::abs (moved) < 1.0e-4f ? at : shown->plain (i, juce::jlimit (0.0f, 1.0f, shown->normalise (i, at / k) + moved), 0, tempo) * k;
}
void StitchFx::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals quiet;
    const int n = buffer.getNumSamples(), channels = juce::jmin (2, getMainBusNumInputChannels(), buffer.getNumChannels());
    if (n == 0 || channels == 0) return;
    bool plays = false; double beat = 0.0;
    if (auto* head = getPlayHead()) if (const auto p = head->getPosition()) { if (const auto b = p->getBpm(); b && *b > 1.0) bpm.store (*b, std::memory_order_relaxed); if (const auto at = p->getPpqPosition()) { beat = *at; plays = p->getIsPlaying(); } }
    if (listening.load (std::memory_order_relaxed))
    {
        const auto at = ringAt.load (std::memory_order_relaxed);
        for (int ch = 0; ch < 2; ++ch) { const auto* x = buffer.getReadPointer (juce::jmin (ch, channels - 1)); for (int i = juce::jmax (0, n - ringSize); i < n; ++i) ring[ch][(at + (juce::uint32) i) % ringSize].store (x[i], std::memory_order_relaxed); }
        ringAt.store (at + (juce::uint32) n, std::memory_order_release);
        // A note starts: suddenly much louder than the moment before.
        for (int from = 0; from < n; from += 128)
        {
            const int m = juce::jmin (128, n - from); const float now = buffer.getMagnitude (0, from, m); sinceNote += m;
            if (now > 0.02f && now > loud * 1.7f && sinceNote > (int) (rate * 0.09)) { sinceNote = 0; notesHeard.fetch_add (1, std::memory_order_relaxed); }
            loud = now > loud ? now : now + (loud - now) * (float) std::exp (-m / (0.12 * rate));
        }
        loudness.store (juce::jmax (buffer.getMagnitude (0, n), loudness.load (std::memory_order_relaxed) * (float) std::exp (-12.0 * n / rate)), std::memory_order_relaxed);   // (as Sound Stitch measures it)
    }
    const double tempo = bpm.load (std::memory_order_relaxed);
    live->setMode (mode.load (std::memory_order_relaxed)); live->setOffline (isNonRealtime()); live->setSong (plays, beat, tempo);
    for (int i = 0; i < numKnobs(); ++i) live->setKnob (i, plainNow (i, tempo));
    if (channels == 2)
    {
        juce::AudioBuffer<float> both (buffer.getArrayOfWritePointers(), 2, n);
        live->process (both);
        if (listening.load (std::memory_order_relaxed)) shown->comesOut (both, n, rate);
        return;
    }
    for (int at = 0; at < n; at += pair.getNumSamples())
    {
        const int m = juce::jmin (pair.getNumSamples(), n - at);
        for (int ch = 0; ch < 2; ++ch) pair.copyFrom (ch, 0, buffer, 0, at, m);
        juce::AudioBuffer<float> both (pair.getArrayOfWritePointers(), 2, m);
        live->process (both);
        if (listening.load (std::memory_order_relaxed)) shown->comesOut (both, m, rate);
        buffer.copyFrom (0, at, pair.getReadPointer (0), m, 0.5f); buffer.addFrom (0, at, pair, 1, 0, m, 0.5f);
    }
}

// ---- Its knobs, type and settings ---------------------------------------------------------------------------------------------
void StitchFx::moveKnob (int i, float v)
{
    v = juce::jlimit (0.0f, 1.0f, v);
    auto& k = *knobs[(size_t) i];
    if (notes[(size_t) i].exchange (0) != 0) keep();
    if (! juce::exactlyEqual (k.getValue(), v)) k.setValueNotifyingHost (v);
    facePlace[(size_t) i] = v; shown->set (i, v);
}
void StitchFx::resetKnob (int i) { auto& k = knob (i); k.beginChangeGesture(); moveKnob (i, shown->defaultNormalised (i)); if (const int n = shown->defaultNote (i); n > 0) setNote (i, n); k.endChangeGesture(); }
void StitchFx::setNote (int i, int n)
{
    if (! shown->knobTimed (i)) return;
    if (n == 0) { const float v = shown->normalise (i, plainNow (i, bpm.load()) / speedOf (i)); moveKnob (i, v); return; }   // it stays where it is
    noteAt[(size_t) i] = knobs[(size_t) i]->getValue(); notes[(size_t) i] = n;
    keep();
}
float StitchFx::shownPlace (int i) const
{
    const int n = note (i); if (n <= 0) return shown->get (i);
    return juce::jlimit (0.0f, 1.0f, shown->notePlace (i, n) + knobs[(size_t) i]->getValue() - noteAt[(size_t) i].load());
}
void StitchFx::options (const Face& f) { for (int i = 0; f.option (i) >= 0; ++i) live->setOption (i, f.option (i)); }
void StitchFx::push()
{
    for (int i = 0; i < numKnobs(); ++i)
        if (const float v = shown->get (i); std::abs (v - facePlace[(size_t) i]) > 1.0e-6f)
        {
            auto& k = *knobs[(size_t) i];
            k.beginChangeGesture(); moveKnob (i, v); k.endChangeGesture();
        }
    mode = shown->mode(); times = shown->times(); tellLatency();
    options (*shown); keep();
}
void StitchFx::keep()
{
    auto t = shown->save();
    const juce::ScopedLock hold (stateLock);
    kept = std::move (t);
}
void StitchFx::chooseMode (int m) { shown->chooseMode (m); push(); live->setTree (shown->save()); tellLatency(); serve(); }
void StitchFx::chooseLane (int k, int m) { shown->chooseLane (k, m); push(); }
void StitchFx::chooseShape (int k) { shown->chooseShape (k); push(); live->setTree (shown->save()); tellLatency(); serve(); }
void StitchFx::setWord (int i, float plain) { auto& k = knob (i); k.beginChangeGesture(); moveKnob (i, shown->normalise (i, plain)); k.endChangeGesture(); shown->refreshPicture(); keep(); }
void StitchFx::chooseSpace (int k) { shown->chooseSpace (k); push(); live->setTree (shown->save()); serve(); }
bool StitchFx::loadSpace (const juce::File& f, juce::String& why) { if (! shown->loadFile (f, why)) return false; push(); live->setTree (shown->save()); serve(); return true; }
void StitchFx::chooseExtra (int k) { shown->extraChosen (k); pictureEdited(); }
void StitchFx::pictureEdited() { push(); live->setTree (shown->save()); }
// Through-zero is late, Classic is not: the latency goes with the mode.
void StitchFx::tellLatency() { if (kind == "Flanger" || kind == "Compressor" || kind == "Waveshaper" || kind == "Chorus" || kind == "Hyper / Dimension") if (const int l = live->latencyIn (mode.load()); l != getLatencySamples()) setLatencySamples (l); }
void StitchFx::serve()
{
    std::vector<float> v; const double tempo = bpm.load();
    for (int i = 0; i < numKnobs(); ++i) v.push_back (plainNow (i, tempo));
    live->service (v);
}
bool StitchFx::follow()
{
    bool moved = false; const double tempo = bpm.load();
    for (int i = 0; i < numKnobs(); ++i)
    {
        const float v = notes[(size_t) i].load() > 0 ? shown->normalise (i, plainNow (i, tempo) / speedOf (i)) : knobs[(size_t) i]->getValue();
        if (std::abs (v - facePlace[(size_t) i]) < 1.0e-6f) continue;
        facePlace[(size_t) i] = v; shown->set (i, v); moved = true;
    }
    return moved;
}
const juce::AudioBuffer<float>& StitchFx::heard()
{
    const auto end = ringAt.load (std::memory_order_acquire); const auto n = (juce::uint32) moment.getNumSamples();
    if (end == lastRead) moment.clear();   // nothing plays
    else for (int ch = 0; ch < 2; ++ch) for (juce::uint32 i = 0; i < n; ++i) moment.setSample (ch, (int) i, ring[ch][(end - n + i) % ringSize].load (std::memory_order_relaxed));
    lastRead = end;
    return moment;
}

// ---- Saved with the project ------------------------------------------------------------------------------------------------------
void StitchFx::getStateInformation (juce::MemoryBlock& data)
{
    juce::XmlElement root ("TriadFx");
    root.setAttribute ("version", 2); root.setAttribute ("type", kind); root.setAttribute ("mode", mode.load());
    for (int i = 0; i < numKnobs(); ++i)
    {
        auto* x = root.createNewChildElement ("Knob");
        x->setAttribute ("id", knobs[(size_t) i]->getParameterID()); x->setAttribute ("value", (double) knobs[(size_t) i]->getValue());
        if (const int n = notes[(size_t) i].load(); n > 0) { x->setAttribute ("note", n); x->setAttribute ("from", (double) noteAt[(size_t) i].load()); }
    }
    {
        const juce::ScopedLock hold (stateLock);
        if (auto x = kept.createXml()) root.createNewChildElement ("Effect")->addChildElement (x.release());
    }
    copyXmlToBinary (root, data);
}
void StitchFx::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName ("TriadFx") || xml->getStringAttribute ("type") != kind) return;
    // Any thread: the sound follows at once, the face on the message thread.
    juce::ValueTree tree;
    if (auto* e = xml->getChildByName ("Effect")) if (auto* first = e->getFirstChildElement()) tree = juce::ValueTree::fromXml (*first);
    const auto read = Face::make (kind);
    if (tree.isValid()) read->load (tree);
    std::vector<float> values; for (int i = 0; i < numKnobs(); ++i) { values.push_back (read->get (i)); notes[(size_t) i] = 0; }
    for (auto* x : xml->getChildWithTagNameIterator ("Knob"))
        for (int i = 0; i < numKnobs(); ++i)
            if (x->getStringAttribute ("id") == knobs[(size_t) i]->getParameterID())
            {
                values[(size_t) i] = (float) x->getDoubleAttribute ("value", values[(size_t) i]);
                noteAt[(size_t) i] = (float) x->getDoubleAttribute ("from", values[(size_t) i]);
                notes[(size_t) i] = juce::jlimit (0, Face::noteNames().size(), x->getIntAttribute ("note"));
            }
    if (kind == "Chorus" && xml->getIntAttribute ("version", 1) < 2)   // until 0.28.0 RATE ended at 5 Hz, now at 10 (60 I+II): as fast as it was
    {
        const auto again = [&] (float v) { return read->normalise (0, 0.05f * std::pow (5.0f / 0.05f, juce::jlimit (0.0f, 1.0f, v))); }; if (xml->getChildByName ("Knob") != nullptr) { values[0] = again (values[0]); noteAt[0] = again (noteAt[0].load()); }
    }
    for (int i = 0; i < numKnobs(); ++i) knobs[(size_t) i]->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, values[(size_t) i]));
    mode = read->mode(); times = read->times();
    options (*read);
    const auto own = tree.isValid() && kind != "Chorus" && kind != "Waveshaper" ? tree : read->save();   // (those two: with the mark of what is from before 0.30.0)
    { const juce::ScopedLock hold (stateLock); kept = own.createCopy(); arriving = kept.createCopy(); }
    live->setTree (own.createCopy()); tellLatency(); serve();
    if (juce::MessageManager::existsAndIsCurrentThread()) handleAsyncUpdate(); else triggerAsyncUpdate();
}
void StitchFx::handleAsyncUpdate()
{
    juce::ValueTree t;
    { const juce::ScopedLock hold (stateLock); t = arriving; arriving = {}; }
    if (! t.isValid()) return;
    shown->load (t);
    for (int i = 0; i < numKnobs(); ++i) facePlace[(size_t) i] = shown->get (i);
    follow(); shown->refreshPicture();
}

// ---- Its window -------------------------------------------------------------------------------------------------------------------
namespace
{
namespace look = triad::stitch;
// A word that opens a menu: quiet, white under the mouse, with a small caret.
class DropWord final : public juce::Button
{
public:
    DropWord() : juce::Button ({}) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        look::lightOf (*this).draw (g, 0, getLocalBounds().toFloat().withTrimmedRight (14.0f), getButtonText(), font(), juce::Justification::centredLeft, look::quiet (over ? 0.80f : 0.62f), stitch::accent(), -1); g.setColour (over ? look::paper() : look::quiet (0.62f));
        const float x = juce::jmin ((float) getWidth() - 10.0f, juce::GlyphArrangement::getStringWidth (font(), getButtonText()) + 7.0f), y = (float) getHeight() * 0.5f - 1.0f;
        juce::Path p; p.startNewSubPath (x, y); p.lineTo (x + 3.5f, y + 3.5f); p.lineTo (x + 7.0f, y);
        g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    int width() const { return (int) std::ceil (juce::GlyphArrangement::getStringWidth (font(), getButtonText())) + 18; }
private:
    static juce::Font font() { return look::body (14.0f, true); }
};
// Which page of knobs is shown (the Delay: Echo, Sound; the Waveshaper: Curve, Color, Output). 0.31.0 (Thomas: "must be much easier to see: large words with an icon, a frame around the chosen one").
class PageWord final : public juce::Button
{
public:
    explicit PageWord (const juce::String& w) : juce::Button (w) { setButtonText (w); setMouseCursor (juce::MouseCursor::PointingHandCursor); setWantsKeyboardFocus (false); setClickingTogglesState (false); }
    juce::Colour colour; bool small = false;   // small: three of them
    // 0.32.0 (Sound Stitch V20, 1872 and 1867): the Delay's two, Echo and Sound, out of squares that move by themselves, without a frame; the chosen one in the effect's color.
    bool squares() const { return getButtonText() == "Echo" || getButtonText() == "Sound"; } double seconds = 0;
    juce::Font font() const { return look::light (small ? 16.5f : squares() ? 23.0f : 20.0f); }
    int width() const { return (int) std::ceil (juce::GlyphArrangement::getStringWidth (font(), getButtonText())) + (small ? 42 : squares() ? 46 : 60); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        if (squares())
        {
            const auto r = getLocalBounds().toFloat().withTrimmedLeft (juce::jmax (0.0f, 0.5f * (float) (getWidth() - width()))); const auto ink = getToggleState() ? colour.brighter (0.25f) : look::quiet (over ? 0.95f : 0.62f);
            triad::stitch::squares::drawPageSign (g, r.withWidth (34.0f), getButtonText() == "Echo" ? 0 : 1, ink, seconds); g.setFont (font()); g.setColour (ink); g.drawText (getButtonText(), r.withTrimmedLeft (40.0f), juce::Justification::centredLeft, false); return;
        }
        const auto r = getLocalBounds().toFloat().reduced (1.5f); const float in = juce::jmax (0.0f, 0.5f * (float) (getWidth() - width())); const bool on = getToggleState(), framed = stitch::framesOn().load (std::memory_order_relaxed); const auto lit = colour.brighter (0.15f), word = on ? look::paper() : look::quiet (over ? 0.85f : 0.55f);
        if (on) { g.setColour (colour.withAlpha (framed ? 0.10f : 0.22f)); g.fillRoundedRectangle (r, 7.0f); if (framed) triad::ink::drawFrame (g, r, lit, 10.0f, 2.0f); }
        { juce::Graphics::ScopedSaveState keep (g); const float k = small ? 0.72f : 1.0f; g.addTransform (juce::AffineTransform::scale (k).translated (r.getX() + in + (small ? 17.0f : 24.0f), r.getCentreY())); sign (g, {}, on ? look::paper() : look::quiet (over ? 0.85f : 0.55f), on ? lit : over ? lit.withAlpha (0.85f) : look::quiet (0.42f)); } g.setFont (font()); g.setColour (word); g.drawText (getButtonText(), r.withTrimmedLeft (in + (small ? 31.0f : 44.0f)), juce::Justification::centredLeft, false);
    }
private:
    // About 24 by 20 round c: the first of its parts in the words' color, the rest in the effect's.
    void sign (juce::Graphics& g, juce::Point<float> c, juce::Colour ink, juce::Colour lamp) const
    {
        const auto t = getButtonText(); const juce::PathStrokeType pen (1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); const auto bar = [&] (float x, float h, float w, juce::Colour k) { g.setColour (k); g.fillRoundedRectangle (juce::Rectangle<float> (w, h).withCentre ({ c.x + x, c.y }), w * 0.5f); };
        if (t == "Echo") { const float high[] { 18.0f, 13.0f, 9.0f, 5.5f }; for (int i = 0; i < 4; ++i) bar (-9.0f + 6.0f * (float) i, high[i], 2.8f, i == 0 ? ink : lamp.withMultipliedAlpha (1.0f - 0.22f * (float) (i - 1))); return; }
        if (t == "Sound") { juce::Path p; for (int i = 0; i <= 44; ++i) { const float u = (float) i / 44.0f, y = std::sin (u * juce::MathConstants<float>::twoPi * 2.0f) * 8.5f * std::sin (u * juce::MathConstants<float>::pi); i == 0 ? p.startNewSubPath (c.x - 11.0f, c.y) : p.lineTo (c.x - 11.0f + 22.0f * u, c.y - y); } g.setGradientFill (juce::ColourGradient (ink, c.x - 11.0f, 0, lamp, c.x + 11.0f, 0, false)); g.strokePath (p, pen); return; }
        if (t == "Curve") { juce::Path p; p.startNewSubPath (c.x - 10.0f, c.y + 8.0f); p.cubicTo (c.x + 1.0f, c.y + 8.0f, c.x - 1.0f, c.y - 8.0f, c.x + 10.0f, c.y - 8.0f); g.setColour (lamp); g.strokePath (p, pen); for (float s : { -1.0f, 1.0f }) { g.setColour (ink); g.fillEllipse (juce::Rectangle<float> (5.4f, 5.4f).withCentre ({ c.x + 10.0f * s, c.y - 8.0f * s })); } return; }
        if (t == "Color") { for (int i = 0; i < 3; ++i) { const float a = juce::MathConstants<float>::twoPi * (float) i / 3.0f; g.setColour ((i == 0 ? ink : lamp).withMultipliedAlpha (i == 2 ? 0.60f : 0.95f)); g.drawEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ c.x + 4.6f * std::sin (a), c.y - 4.6f * std::cos (a) }), 1.7f); } return; }
        { juce::Path p; p.startNewSubPath (c.x - 11.0f, c.y); p.lineTo (c.x + 5.0f, c.y); p.startNewSubPath (c.x - 0.5f, c.y - 5.5f); p.lineTo (c.x + 5.0f, c.y); p.lineTo (c.x - 0.5f, c.y + 5.5f); g.setColour (ink); g.strokePath (p, pen); bar (10.0f, 18.0f, 2.8f, lamp); }   // Output
    }
};
class StitchFxEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit StitchFxEditor (StitchFx& f) : AudioProcessorEditor (f), fx (f)
    {
        triad::stitch::enabled() = true; triad::stitch::applyPalette();
        skin.applyTheme(); skin.setDefaultSansSerifTypeface (stitch::body (13.0f, true).getTypefacePtr()); setLookAndFeel (&skin);
        auto& face = fx.face();
        fx.follow();
        colour = look::accent();
        picture = face.picture (colour);
        if (picture != nullptr) addAndMakeVisible (*picture);
        face.onEdit = [this] { fx.pictureEdited(); refresh(); };
        for (int i : face.knobOrder())
        {
            if (face.knobHidden (i)) continue;
            Item item; item.index = i; const int k = i;
            if (face.knobToggle (i))
            {
                item.word = std::make_unique<juce::TextButton> (face.knobName (i));
                item.word->setLookAndFeel (&look::words()); item.word->setColour (juce::TextButton::buttonOnColourId, colour);
                item.word->onClick = [this, k] { auto& p = fx.knob (k); p.beginChangeGesture(); fx.moveKnob (k, p.getValue() > 0.5f ? 0.0f : 1.0f); p.endChangeGesture(); refresh(); };
                addChildComponent (*item.word);
            }
            else
            {
                // In the knob's own units, so a typed value is read as it is shown.
                item.knob = stitch::makeKnob (face.knobName (i), [this, k] (double v)
                {
                    const int n = fx.note (k); return n > 0 ? Face::noteNames()[n - 1] : fx.face().knobText (k, fx.face().normalise (k, (float) v));
                });
                auto& s = *item.knob;
                const double lo = face.plain (i, 0.0f, 0, 120.0), hi = face.plain (i, 1.0f, 0, 120.0);
                s.setNormalisableRange ({ lo, juce::jmax (hi, lo + 1.0e-6), [this, k] (double, double, double p) { return (double) fx.face().plain (k, (float) p, 0, 120.0); },
                                          [this, k] (double, double, double v) { return juce::jlimit (0.0, 1.0, (double) fx.face().normalise (k, (float) v)); } });
                stitch::KnobStyle style; style.colour = colour; style.ring = 21.0f; style.leading = i == face.mainKnob(); style.defaultValue = face.plain (i, face.defaultNormalised (i), 0, 120.0);
                stitch::styleKnob (s, style);
                if (face.knobTimed (i)) stitch::setKnobCaret (s, [this, k] { noteMenu (k); });
                // 0.29.0 (Sound Stitch 1609): with a note value it goes from one to the next; a number of voices one by one.
                stitch::setKnobStops (s, [this, k] { return fx.note (k) > 0 ? Face::noteSteps : fx.face().steps (k); });
                stitch::setKnobReset (s, [this, k] { fx.resetKnob (k); fx.follow(); refresh(); });
                stitch::setKnobTyped (s, [this, k] (const juce::String& t) { int n = 0; float at = 0; if (! fx.face().typed (k, t, n, at)) return false; auto& p = fx.knob (k); p.beginChangeGesture(); if (n > 0) fx.setNote (k, n); else fx.moveKnob (k, at); p.endChangeGesture(); switchOn (k); fx.follow(); refresh(); return true; });
                if (const int sw = face.switchOf (i); sw >= 0) { item.flip = std::make_unique<PitchSwitch>(); auto& f = *item.flip; f.lit = colour; f.onClick = [this, sw] { fx.setWord (sw, wordOn (sw) ? 0.0f : 1.0f); refresh(); }; stitch::setHint (f, "On or off"); addChildComponent (f); }
                s.onDragStart = [this, k] { fx.knob (k).beginChangeGesture(); held = k; };
                s.onDragEnd = [this, k] { fx.knob (k).endChangeGesture(); held = -1; };
                s.onValueChange = [this, k, slider = item.knob.get()] 
                {
                    const float at = fx.face().normalise (k, (float) slider->getValue()); if (const int n = fx.note (k); n > 0) { if (const int to = fx.face().noteAt (k, at, n); to != n) { fx.setNote (k, to); fx.follow(); } } else fx.moveKnob (k, at);
                    switchOn (k); fx.face().refreshPicture();
                };
                addChildComponent (s);
            }
            items.push_back (std::move (item));
        }
        type.colour = colour; type.onAll = [this] { if (convolve()) spaceMenu(); else typeMenu(); }; type.onChoose = [this] (int k) { if (convolve()) { fx.chooseSpace (k); refresh(); } else if (shaping()) { fx.chooseShape (k); refresh(); } else if (juce::isPositiveAndBelow (k, (int) listed.size())) { fx.chooseMode (listed[(size_t) k]); refresh(); } };
        // Convolve (0.28.0, 739: "exactly how I want it"): two lines, Mode over Preset, half as large; what is chosen is lit in both.
        kinds.colour = colour; kinds.onAll = [this] { typeMenu(); }; kinds.onChoose = [this] (int k) { fx.chooseMode (k); refresh(); }; addChildComponent (kinds); if (convolve()) for (auto* l : { &type, &kinds }) l->setSizes (15.5f, 13.5f, 11.5f, true);
        group.onClick = [this] { groupMenu(); }; addChildComponent (type); addChildComponent (group);
        // The Multiband: under each lane the switch of its own type.
        for (int k = 0; k < face.lanes(); ++k)   // (no hint: High, Mid and Low stand beside them, and it lay over the word)
        { auto* l = laneLines.add (new look::TurningNames (juce::String())); l->setSizes (15.0f, 14.0f, 11.0f, true); l->colour = colour; l->onChoose = [this, k] (int m) { fx.chooseLane (k, m); refresh(); }; l->onAll = [l] { l->turn (1); }; addAndMakeVisible (l); }
        if (picture == nullptr && face.modes().size() > 1) for (const auto& m : face.modes()) { const int k = modeWords.size(); auto* b = modeWords.add (new juce::TextButton (m)); b->setLookAndFeel (&look::words()); b->setColour (juce::TextButton::buttonOnColourId, colour); b->onClick = [this, k] { fx.chooseMode (k); refresh(); }; stitch::setHint (*b, m); addAndMakeVisible (*b); }
        for (const auto& w : face.extraWords())
        {
            const int k = words.size(); auto* b = words.add (new juce::TextButton (w)); b->setLookAndFeel (&look::words());
            b->onClick = [this, k] { if (shaping()) { typeMenu (k); return; } fx.chooseExtra (k); refresh(); }; addAndMakeVisible (*b);
        }
        for (const auto& w : face.pages()) { const int k = pageWords.size(); auto* b = pageWords.add (new PageWord (w)); b->colour = colour; b->small = face.pages().size() > 2; b->onClick = [this, k] { turnTo (k); }; stitch::setHint (*b, "Which knobs are shown"); addAndMakeVisible (*b); }
        fx.listen (true);
        for (auto& i : items) if (i.knob != nullptr) stitch::setHint (*i.knob, "Drag, right-click to type"); else stitch::setHint (*i.word, "On or off");
        stitch::setHint (group, "Another kind"); if (convolve()) stitch::setHint (type, "Another preset");
        loadSign = stitch::makeSignButton (stitch::SignButton::load, "Your own sound as the space"); loadSign->onClick = [this] { pickFile(); }; addChildComponent (*loadSign);
        for (auto* w : words) stitch::setHint (*w, fx.type() == "EQ" ? "What this band does" : "All of this kind");
        if (picture != nullptr && (fx.type() == "EQ" || fx.type() == "Waveshaper")) { stitch::setHint (*picture, fx.type() == "EQ" ? "Drag its points" : "Draw the curve"); stitch::setSurface (*picture, stitch::display()); }
        hints = stitch::makeHints (*this);
        if (paged()) { columns = 3; setSize (820, shaping() ? 484 : 540); refresh(); startTimerHz (30); return; }
        // Room for the type with the most knobs.
        int knobCount = 0, toggles = 0; const auto each = Face::make (fx.type());
        for (int m = 0; m < juce::jmax (1, each->modes().size()); ++m)
        {
            each->chooseMode (m); int k = 0, t = 0; for (const auto& i : items) if (each->knobUsed (i.index)) (i.knob != nullptr ? k : t)++; if (picture == nullptr && each->modes().size() > 1) ++t;
            knobCount = juce::jmax (knobCount, k); toggles = juce::jmax (toggles, t);
        }
        columns = knobCount <= 4 ? 2 : 3; if (picture == nullptr) columns = juce::jmax (1, knobCount);
        if (knobCount == 0) columns = 0;
        const int rows = columns > 0 ? (knobCount + columns - 1) / columns : 0;
        setSize (picture == nullptr ? 2 * margin + columns * cell - 20 : 820, juce::jmax (picture == nullptr ? 0 : 400, top + rows * row - 16 + (toggles > 0 ? 34 : 0) + margin));
        if (! laneLines.isEmpty()) setSize (820, 470);
        refresh();
        startTimerHz (30);
    }
    ~StitchFxEditor() override
    {
        fx.listen (false); fx.face().onEdit = nullptr;
        if (picture != nullptr) removeChildComponent (picture);
        clicks.clear();
        for (auto& i : items) if (i.word != nullptr) i.word->setLookAndFeel (nullptr);
        for (auto* w : words) w->setLookAndFeel (nullptr);
        for (auto* w : modeWords) w->setLookAndFeel (nullptr);
        setLookAndFeel (nullptr);
        fx.editorBeingDeleted (this);
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (look::page());
        triad::live::drawFxIcon (g, juce::Rectangle<float> (34.0f, 34.0f).withPosition ((float) margin, 16.0f), fx.type(), colour);
        g.setColour (look::paper()); g.setFont (look::light (23.0f));
        g.drawText (fx.type(), margin + 46, 14, nameWidth(), 38, juce::Justification::centredLeft, false);
        if (kinds.isVisible()) { g.setColour (look::quiet (0.42f)); g.setFont (look::body (11.0f, true)); for (const auto* l : { &kinds, &type }) if (l->isVisible()) g.drawText (l == &kinds ? "Mode" : "Preset", juce::Rectangle<int> (l->getX() - 78, l->getY(), 60, l->getHeight()), juce::Justification::centredRight, false); }
        if (paged()) { g.setFont (look::body (shaping() ? 13.0f : 15.0f, true)); g.setColour (look::quiet (shaping() ? 0.45f : 0.62f)); for (const auto& [text, at, right] : notes) g.drawText (text, at, right ? juce::Justification::centredRight : juce::Justification::centredLeft, false); }
        if (! between.isEmpty()) { g.setColour (look::paper().withAlpha (0.18f)); g.fillRect (between); }
        if (! laneLines.isEmpty()) { g.setColour (look::quiet (0.4f)); g.setFont (look::body (11.0f, true)); g.drawText ("All three", 720, 24, 74, 18, juce::Justification::centredRight, false); }
        if (const auto t = fx.face().extraTitle(); t.isNotEmpty())
        {
            g.setColour (look::quiet (0.45f)); g.setFont (look::body (13.0f));
            g.drawText (t, wordsArea().removeFromLeft (titleWidth()), juce::Justification::centredLeft, false);
        }
    }
    void resized() override
    {
        hints->setBounds (getLocalBounds()); if (types != nullptr) types->setBounds (getLocalBounds()); if (! laneLines.isEmpty()) { layoutLanes(); return; }
        int x = margin + 46 + nameWidth() + 18;
        if (group.isVisible()) { group.setBounds (x, 18, juce::jmin (group.width(), getWidth() - x - margin), 32); x = group.getRight(); }
        if (loadSign->isVisible()) { loadSign->setBounds (x, 16, 38, 34); x = loadSign->getRight(); }
        // The names over the middle of the picture, as wide as it is at most.
        if (kinds.isVisible()) { const int right = getWidth() - margin, left = right - 458; kinds.setBounds (left, 9, right - left, 25); type.setBounds (left, 34, right - left, 25); }
        else if (type.isVisible()) { const int px = columns > 0 ? margin + columns * cell + 6 : margin, w = getWidth() - px - margin, cx = px + w / 2, half = juce::jmin (246, w / 2, cx - x - 8); type.setBounds (cx - half, 10, 2 * half, 48); }
        if (paged()) { layoutPage(); return; }
        // The knobs that this type has, in rows; words (on / off) under them.
        int n = 0; const int left = margin - 10;
        for (auto& i : items) if (i.knob != nullptr && i.knob->isVisible()) { i.knob->setBounds (left + (n % columns) * cell, top - 4 + (n / columns) * row, cell, tall); ++n; }
        int y = top + (columns > 0 ? (n + columns - 1) / columns : 0) * row - 12, wx = margin;
        for (auto* w : modeWords) { const int ww = wordWidth (w->getButtonText()); w->setBounds (wx, y, ww, 26); wx += ww + 12; } if (! modeWords.isEmpty()) { between = { (float) wx, (float) y + 4.0f, 1.0f, 18.0f }; wx += 13; }   // (648: Utility's Stereo and Mono, then what it flips)
        for (auto& i : items) if (i.word != nullptr && i.word->isVisible()) { const int w = wordWidth (i.word->getButtonText()); i.word->setBounds (wx, y, w, 26); wx += w + 12; }
        if (picture != nullptr)
        {
            const int px = columns > 0 ? margin + columns * cell + 6 : margin;
            picture->setBounds (juce::Rectangle<int> (px, top, getWidth() - px - margin, getHeight() - top - margin - (words.isEmpty() ? 0 : 34)));
        }
        auto a = wordsArea(); a.removeFromLeft (titleWidth());
        for (auto* w : words) { w->setBounds (a.removeFromLeft (wordWidth (w->getButtonText()))); a.removeFromLeft (8); }
    }
private:
    // The Multiband (722): six knobs at the left, the three lanes, and beside each of them its gain.
    void layoutLanes()
    {
        const int left = 206, wide = 508, first = 66; if (picture != nullptr) picture->setBounds (left, first, wide, getHeight() - first - 4); type.setBounds (left + wide / 2 - 246, 10, 492, 48); int n = 0;
        for (auto& i : items) if (i.knob != nullptr) { if (n < 6) i.knob->setBounds (62 - 42 + 84 * (n % 2), 130 - 54 + 120 * (n / 2), 84, tall); else i.knob->setBounds (766 - 46, first + fx.face().laneArea (n - 6).getCentreY() - 54, cell, tall); ++n; }
        for (int k = 0; k < laneLines.size(); ++k) laneLines[k]->setBounds (left + wide / 2 - 128, first + fx.face().laneArea (k).getBottom(), 256, 28);
    }
    // 0.30.0, the Delay and the Waveshaper: the knobs of one page, up to three in a row (two and two where there are four), the words of that page under them, and at the foot which page it is.
    void layoutPage()
    {
        if (! shaping()) { layoutDelay(); return; }
        const int foot = getHeight() - margin - 34, wide = columns * cell, left = margin - 10; std::vector<juce::Slider*> on; for (auto& i : items) if (i.knob != nullptr && i.knob->isVisible()) on.push_back (i.knob.get()); const int n = (int) on.size(), across = n == 4 ? 2 : n < 3 ? juce::jmax (1, n) : 3, rows = (n + across - 1) / across, each = wide / across;
        int lines = 0; for (const auto& c : clicks) lines = juce::jmax (lines, c->line + 1); const bool beside = lines == 1 && across == 3 && n % 3 == 1; if (beside) lines = 0;   // (the Tape: its heads stand beside its last knob)
        const int room = foot - 6 - top - lines * 32, pitch = juce::jmin (across == 2 ? 138 : 116, room / juce::jmax (1, rows)), from = top - 4 + (rows < 3 ? juce::jmin (18, (room - rows * pitch) / 2) : 0); for (int i = 0; i < n; ++i) on[(size_t) i]->setBounds (left + (i % across) * each + (each - cell) / 2, from + (i / across) * pitch, cell, tall);
        notes.clear(); for (int l = 0; l < 4; ++l)
        {
            std::vector<Click*> of; for (auto& c : clicks) if (c->line == l) of.push_back (c.get()); if (of.empty()) continue; int w = -10; for (auto* c : of) w += wordWidth (c->button->getButtonText()) + 10; const auto text = [] (const juce::String& s) { return s.isEmpty() ? 0 : (int) std::ceil (juce::GlyphArrangement::getStringWidth (look::body (13.0f, true), s)) + 10; }; const int before = text (of[0]->title), after = text (of[0]->tail);
            int x, y; if (beside) { const int a = left + cell, b = left + wide; y = from + 2 * pitch + 40; x = (a + b - w) / 2; notes.push_back ({ of[0]->title, { a, y - 28, b - a, 24 }, false }); std::get<1> (notes.back()).setX (x + 5); } else { y = from + rows * pitch + 6 + l * 32; x = left + (wide - w - before - after) / 2 + before; if (before > 0) notes.push_back ({ of[0]->title, { x - before, y, before - 6, 26 }, true }); }
            for (auto* c : of) { const int q = wordWidth (c->button->getButtonText()); c->button->setBounds (x, y, q, 26); x += q + 10; } if (after > 0) notes.push_back ({ of[0]->tail, { x - 4, y, after, 26 }, false });
        }
        // The pages: as wide as the knobs over them, all the same width where they fit so.
        const int many = pageWords.size(), gap = many > 2 ? 4 : 10, share = (wide - 8 - gap * (many - 1)) / juce::jmax (1, many); bool same = true; int all_ = gap * (many - 1); for (auto* w : pageWords) { same = same && w->width() <= share; all_ += w->width(); } int x = same ? left + 4 : left + (wide - all_) / 2; for (auto* w : pageWords) { const int q = same ? share : w->width(); w->setBounds (x, foot - 2, q, 38); x += q + gap; }
        const int px = margin + wide + 6; if (picture != nullptr) picture->setBounds (px, top, getWidth() - px - margin, foot - 8 - top - (words.isEmpty() ? -34 : 0)); auto a = juce::Rectangle<int> (px, foot + 6, getWidth() - px - margin, 26); int all = -10; for (auto* w : words) all += wordWidth (w->getButtonText()) + 10; a.removeFromLeft (juce::jmax (0, (a.getWidth() - all) / 2)); for (auto* w : words) { w->setBounds (a.removeFromLeft (wordWidth (w->getButtonText()))); a.removeFromLeft (10); }
    }
    // The Delay (0.32.0, as Sound Stitch V20 has it): its knobs, three and what is left in the middle under them; on Sound the kinds of drive and its place, with their titles; Echo and Sound at the foot; the Tape's heads at the left of the picture, each where its own line begins.
    void layoutDelay()
    {
        const int foot = getHeight() - margin - 34, wide = columns * cell, left = margin - 10; std::vector<Item*> on; for (auto& i : items) if (i.knob != nullptr && i.knob->isVisible()) on.push_back (&i); const int n = (int) on.size(); int drive = 0; for (const auto& c : clicks) if (c->sign != nullptr && c->sign->look_ != Face::Words::heads) drive = juce::jmax (drive, c->line + 1);
        const int across = n == 4 ? 2 : 3, rows = (n + across - 1) / across, room = foot - 8 - top - (drive > 0 ? 126 : 0), pitch = juce::jmin (across == 2 ? 146 : 126, room / juce::jmax (1, rows)), from = top - 4 + juce::jlimit (0, 24, (room - rows * pitch) / 2);
        for (int i = 0; i < n; ++i) { const int r = i / across, many = juce::jmin (across, n - r * across), each = wide / (across == 2 ? 2 : 3), x = left + (wide - many * each) / 2 + (i % across) * each + (each - cell) / 2; on[(size_t) i]->knob->setBounds (x, from + r * pitch, cell, tall); if (on[(size_t) i]->flip != nullptr) on[(size_t) i]->flip->setBounds (x - 8, from + r * pitch + tall - 9, cell + 16, 32); }
        notes.clear(); int y = foot - 130, seen = -1; for (auto& c : clicks) if (c->sign != nullptr && c->sign->look_ != Face::Words::heads && c->line != seen)
        {
            seen = c->line; int w = -8; for (auto& q : clicks) if (q->line == seen) w += q->sign->width() + 8; int x = left + (wide - w) / 2; notes.push_back ({ c->title, { left + 8, y, wide - 16, 20 }, false }); for (auto& q : clicks) if (q->line == seen) { q->button->setBounds (x, y + 21, q->sign->width(), 30); x += q->sign->width() + 8; } y += 61;
        }
        { const int share = (wide - 18) / 2; int x = left + 4; for (auto* w : pageWords) { w->setBounds (x, foot - 2, share, 38); x += share + 10; } }
        const int px = margin + wide + 6; auto box = juce::Rectangle<int> (px, top, getWidth() - px - margin, getHeight() - margin + 4 - top); const bool taped = std::any_of (clicks.begin(), clicks.end(), [] (auto& c) { return c->sign != nullptr && c->sign->look_ == Face::Words::heads; });
        if (taped) { const auto side = box.removeFromLeft (88); const float each = (float) box.getHeight() / 138.0f * 10.6f; for (auto& c : clicks) if (c->sign->look_ == Face::Words::heads) c->button->setBounds (juce::Rectangle<float> ((float) side.getX(), (float) side.getCentreY() + each * 4.0f * (float) (c->sign->which - 1) - 29.0f, 88.0f, 58.0f).toNearestInt()); }
        if (picture != nullptr) picture->setBounds (box);
    }
    // What moves by itself on its page: twelve pictures a second, as on an old screen.
    void stepSigns (double dt)
    {
        if (! paged() || shaping()) return; const int was = (int) (signs * 12.0); signs += dt; const bool next = (int) (signs * 12.0) != was; auto& face = fx.face(); if (next) for (auto* w : pageWords) { w->seconds = signs; w->repaint(); }
        for (auto& i : items) if (i.flip != nullptr && i.flip->isVisible()) i.flip->step (wordOn (face.switchOf (i.index)), face.plain (i.index, fx.shownPlace (i.index), 0, 120.0) / 24.0f, signs, dt);
        if (next) for (auto& c : clicks) if (c->sign != nullptr && c->sign->look_ == Face::Words::heads) { c->sign->hit = face.headHit (c->sign->which); c->sign->seconds = face.pictureTime(); c->sign->repaint(); }
    }
    double signs = 0;
    // The words of the page that is shown, made anew when there are others.
    void showClicks()
    {
        auto& face = fx.face(); const auto lines = face.wordsOn (page); juce::String now; for (const auto& l : lines) now << l.title << l.names.joinIntoString (",") << l.knobs.front() << ";"; if (now != clicksAre)
        {
            clicksAre = now; clicks.clear(); for (int l = 0; l < (int) lines.size(); ++l) for (int k = 0; k < lines[(size_t) l].names.size(); ++k)
            {
                const auto& w = lines[(size_t) l]; auto c = std::make_unique<Click>(); c->line = l; c->title = w.title; c->tail = w.tail; c->several = w.knobs.size() == 1 && w.names.size() > 1; c->alone = w.names.size() == 1; c->knob = w.knobs[(size_t) (c->several ? 0 : k)]; c->value = k; if (w.look == Face::Words::plain) c->button = std::make_unique<juce::TextButton> (w.names[k]); else { auto s = std::make_unique<SignWord> (w.names[k], w.look, k); s->lit = colour; c->sign = s.get(); c->button = std::move (s); } auto& b = *c->button; b.setLookAndFeel (&look::words()); b.setColour (juce::TextButton::buttonOnColourId, colour);
                b.onClick = [this, i = c->knob, v = c->value, one = c->several] { fx.setWord (i, one ? (float) v : fx.face().plain (i, fx.knob (i).getValue(), 0, 120.0) > 0.5f ? 0.0f : 1.0f); refresh(); }; stitch::setHint (b, w.hints[k]); addAndMakeVisible (b); clicks.push_back (std::move (c));
            }
        }
        for (auto& c : clicks) { const float v = face.plain (c->knob, fx.knob (c->knob).getValue(), 0, 120.0); const bool on = c->several ? juce::roundToInt (v) == c->value : v > 0.5f; if (c->alone) c->button->setButtonText (on ? "On" : "Off"); c->button->setToggleState (on, juce::dontSendNotification); }
    }
    void turnTo (int p)
    {
        page = juce::jlimit (0, juce::jmax (0, pageWords.size() - 1), p); if (auto* other = fx.face().pagePicture (page, colour); other != picture) { if (picture != nullptr) removeChildComponent (picture); picture = other; if (picture != nullptr) { addAndMakeVisible (*picture); picture->toBack(); stitch::setHint (*picture, "Drag its two points"); stitch::setSurface (*picture, stitch::display()); } } refresh();
    }
    void showLanes()   // which types they have; on top the one they share
    {
        if (laneLines.isEmpty()) return; auto& face = fx.face(); const auto modes = face.modes(); const int a = face.laneMode (0); const bool same = a == face.laneMode (1) && a == face.laneMode (2); for (int k = 0; k < laneLines.size(); ++k) laneLines[k]->set (modes, face.laneMode (k)); if (same) type.set (modes, a); else type.rest (modes, multilanes::mixed, face.mode());
        for (auto& i : items) if (i.knob != nullptr) { const bool quiet = face.knobQuiet (i.index); if (const float want = quiet ? 0.32f : 1.0f; ! juce::approximatelyEqual (i.knob->getAlpha(), want)) { i.knob->setAlpha (want); stitch::setHint (*i.knob, quiet ? "Only in Gentle and OTT" : "Drag, right-click to type"); } }
    }
    // The switch of the Delay's Pitch (1876): the squares under its number.
    struct PitchSwitch final : juce::Button
    {
        PitchSwitch() : juce::Button ("Pitch on or off") { setMouseCursor (juce::MouseCursor::PointingHandCursor); setWantsKeyboardFocus (false); }
        void paintButton (juce::Graphics& g, bool over, bool) override { triad::stitch::squares::drawPitchSign (g, getLocalBounds().toFloat(), in * in * (3.0f - 2.0f * in), far, look::paper().withAlpha (over ? 1.0f : 0.72f), lit.brighter (over ? 0.65f : 0.4f), seconds); }
        void step (bool isOn, float where, double now, double dt) { const float to = juce::jlimit (0.0f, 1.0f, in + (isOn ? 1.0f : -1.0f) * (float) dt * 2.4f); far = where; if (! juce::exactlyEqual (to, in) || (int) (now * 12.0) != (int) (seconds * 12.0)) { in = to; seconds = now; repaint(); } }
        juce::Colour lit; float in = 0.0f, far = 0.0f; double seconds = 0;
    };
    bool wordOn (int knob) const { return fx.face().plain (knob, fx.knob (knob).getValue(), 0, 120.0) > 0.5f; }
    void switchOn (int knob) { if (const int sw = fx.face().switchOf (knob); sw >= 0 && ! wordOn (sw)) { fx.setWord (sw, 1.0f); showQuiet(); } }
    // A knob that does nothing right now stands there dimly (Pitch while it is off).
    void showQuiet() { if (! paged()) return; for (auto& i : items) if (i.knob != nullptr) if (const float want = fx.face().knobQuiet (i.index) ? 0.40f : 1.0f; ! juce::approximatelyEqual (i.knob->getAlpha(), want)) i.knob->setAlpha (want); }
    struct Item { int index = 0; std::unique_ptr<juce::Slider> knob; std::unique_ptr<juce::TextButton> word; std::unique_ptr<PitchSwitch> flip; };
    static constexpr int margin = 26, top = 72, cell = 92, row = 124, tall = 112;   // (tall: the words on the knobs are 20 % larger since 0.32.0)
    int nameWidth() const { return (int) std::ceil (juce::GlyphArrangement::getStringWidth (look::light (23.0f), fx.type())) + 4; }
    static int wordWidth (const juce::String& w) { return (int) std::ceil (juce::GlyphArrangement::getStringWidth (look::body (13.0f), w)) + 12; }
    int titleWidth() const { const auto t = fx.face().extraTitle(); return t.isEmpty() ? 0 : wordWidth (t) + 8; }
    juce::Rectangle<int> wordsArea() const { const int px = columns > 0 ? margin + columns * cell + 6 : margin; return { px + 4, getHeight() - margin - 26, getWidth() - px - margin, 26 }; }
    void refresh()   // after anything was chosen
    {
        auto& face = fx.face(); const auto modes = face.modes();
        // Which names turn: the types; where there are kinds of them (Filter), those of its kind; Convolve: the spaces of its kind.
        const auto groups = face.modeGroups(); juce::String kind; listed.clear(); juce::StringArray names; int at = 0;
        if (convolve()) { kind = modes[face.mode()]; names = face.spaces(); at = juce::jmax (0, face.space()); if (face.space() < 0 && face.spaceName().isNotEmpty()) { names.add (face.spaceName()); at = names.size() - 1; } }
        else { for (const auto& [name, list] : groups) if (groups.size() < 2 || std::find (list.begin(), list.end(), face.mode()) != list.end()) { if (groups.size() > 1) kind = name; for (int i : list) listed.push_back (i); } for (size_t i = 0; i < listed.size(); ++i) { names.add (modes[listed[i]]); if (listed[i] == face.mode()) at = (int) i; } }
        if (shaping()) { names.clear(); for (const auto& s : face.shapes()) names.addArray (s.second); at = face.shape(); if (at < 0) type.rest (names, face.shapeWord()); }
        type.setVisible (picture != nullptr && names.size() > 1); if (type.isVisible() && laneLines.isEmpty() && at >= 0) type.set (names, at); group.setVisible (kind.isNotEmpty() && ! convolve()); kinds.setVisible (convolve()); if (convolve()) kinds.set (modes, face.mode()); if (group.isVisible()) group.setButtonText (kind); loadSign->setVisible (convolve());
        for (int k = 0; k < modeWords.size(); ++k) modeWords[k]->setToggleState (k == face.mode(), juce::dontSendNotification);
        const auto order = face.knobOrder(); std::stable_sort (items.begin(), items.end(), [&order] (const Item& a, const Item& b) { return std::find (order.begin(), order.end(), a.index) < std::find (order.begin(), order.end(), b.index); });   // (Hyper / Dimension of an older song: three, until a type is chosen)
        for (auto& i : items)
        {
            const bool used = face.knobUsed (i.index) && face.onPage (i.index, page);
            if (i.knob != nullptr) { i.knob->setVisible (used); i.knob->setName (face.knobName (i.index)); if (i.flip != nullptr) i.flip->setVisible (used); }
            else { i.word->setVisible (used); i.word->setToggleState (fx.knob (i.index).getValue() > 0.5f, juce::dontSendNotification); }
        }
        const int lit = face.extraLit(); const auto litColour = face.extraColour (colour);
        for (int k = 0; k < words.size(); ++k) { words[k]->setColour (juce::TextButton::buttonOnColourId, litColour); words[k]->setToggleState (k == lit, juce::dontSendNotification); }
        if (paged()) { for (int k = 0; k < pageWords.size(); ++k) pageWords[k]->setToggleState (k == page, juce::dontSendNotification); showClicks(); }
        shownMode = face.mode(); shownShape = face.shape(); showKnobs(); face.refreshPicture(); resized(); repaint();
    }
    void showKnobs()
    {
        auto& face = fx.face();
        for (auto& i : items)
            if (i.knob != nullptr) { if (i.index != held) i.knob->setValue (face.plain (i.index, fx.shownPlace (i.index), 0, 120.0), juce::dontSendNotification); i.knob->repaint(); }
            else i.word->setToggleState (fx.knob (i.index).getValue() > 0.5f, juce::dontSendNotification);
        showLanes(); if (paged()) { showClicks(); showQuiet(); }
    }
    // The knobs that LFOs turn move with every frame of the screen (0.25.0); the picture is told 30 times a second, it moves
    // at its own pace. The timer: where no frames come.
    void timerCallback() override { stepSigns (1.0 / 30.0); step (true); }
    void step (bool picture_)
    {
        auto& face = fx.face();
        if (picture_ && (fx.type() == "EQ" || fx.type() == "Waveshaper")) face.hear (fx.heard(), fx.heardRate());
        moved = fx.follow() || moved;
        if (face.mode() != shownMode || face.shape() != shownShape) { refresh(); moved = false; return; }
        if (! moved) return;
        showKnobs();
        if (picture_) { face.refreshPicture(); moved = false; }
    }
    bool moved = false;
    double lastFrame = 0.0;
    juce::SharedResourcePointer<triad::ui::FramePacer> pacer;
    juce::VBlankAttachment frames { this, [this] (double t) { if (isShowing() && pacer->due (lastFrame, t)) step (false); } };
    void open (triad::ink::Sheet s, juce::Component& under, std::function<void (int)> chosen)
    {
        s.lamp = colour; juce::Component::SafePointer<StitchFxEditor> safe (this);
        triad::ink::show (std::move (s), under, [safe, chosen] (int r) { if (safe != nullptr && r > 0) { chosen (r); safe->refresh(); } });
    }
    // 0.28.0: a click on the type's name shows all of them, each as a small moving picture (TypePanel.h).
    void typeMenu (int openGroup = -1)
    {
        auto& face = fx.face(); const auto modes = face.modes(); std::vector<look::TypePanel::Group> all; if (shaping()) { int k = 0; for (const auto& [name, list] : face.shapes()) { look::TypePanel::Group one; one.name = name; one.names = list; for (int i = 0; i < list.size(); ++i) one.modes.push_back (k++); all.push_back (std::move (one)); } }
        else if (convolve()) { look::TypePanel::Group one; one.names = modes; for (int i = 0; i < modes.size(); ++i) one.modes.push_back (i); all.push_back (std::move (one)); }
        else for (const auto& [name, list] : face.modeGroups()) { look::TypePanel::Group one; one.name = name; for (int i : list) { one.names.add (modes[i]); one.modes.push_back (i); } all.push_back (std::move (one)); }
        types = std::make_unique<look::TypePanel> (fx.type(), std::move (all), shaping() ? face.shape() : type.isResting() ? -1 : face.mode(), colour, convolve() ? kinds.getBounds().getUnion (type.getBounds()) : type.getBounds()); types->setBounds (getLocalBounds()); types->onChoose = [this] (int m) { if (shaping()) fx.chooseShape (m); else fx.chooseMode (m); refresh(); }; if (openGroup >= 0) types->showGroup (openGroup);
        juce::Component::SafePointer<StitchFxEditor> safe (this); types->onGone = [safe, mine = types.get()] { if (safe != nullptr && safe->types.get() == mine) safe->types = nullptr; }; addAndMakeVisible (*types); if (isShowing()) types->grabKeyboardFocus();
    }
    void groupMenu()
    {
        using namespace triad::ink; auto& face = fx.face(); Sheet s; Part p { Part::large, {}, {}, 0 }; std::vector<int> first;
        for (const auto& [name, list] : face.modeGroups()) { Entry e; e.id = (int) first.size() + 1; e.word = name; e.note = juce::String ((int) list.size()); e.lit = std::find (list.begin(), list.end(), face.mode()) != list.end(); p.entries.push_back (std::move (e)); first.push_back (list.front()); }
        s.parts.push_back (std::move (p)); open (std::move (s), group, [this, first] (int r) { fx.chooseMode (first[(size_t) r - 1]); });
    }
    void spaceMenu()
    {
        if (spaces == nullptr) { spaces = triad::live::makeSpacePanel (fx.face(), [this] (int k) { if (k < 0) pickFile(); else { fx.chooseSpace (k); refresh(); } }); addAndMakeVisible (*spaces); }
        const int from = 66; spaces->setBounds (getLocalBounds().withTrimmedTop (from)); spaces->toFront (false); triad::live::openSpacePanel (*spaces, juce::Rectangle<float> ((float) type.getBounds().getCentreX() - 60.0f, (float) (getHeight() - from) - 2.0f, 120.0f, 2.0f), colour);
    }
    void pickFile()
    {
        chooser = std::make_unique<juce::FileChooser> ("Choose a sound to use as the space", juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        juce::Component::SafePointer<StitchFxEditor> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& c)
        {
            if (safe == nullptr || c.getResult() == juce::File()) return;
            juce::String why;
            if (! safe->fx.loadSpace (c.getResult(), why)) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "That file did not load", why, {}, safe.getComponent());
            safe->refresh();
        });
    }
    void noteMenu (int k)
    {
        // 569: straight, dotted and triplet side by side, from a whole bar down to 1/64.
        using namespace triad::ink; Sheet s; s.title = fx.face().knobName (k); Part t { Part::table, {}, {}, 0, 3 }, hand { Part::list, {}, {}, 0, 4, true }; t.heads = { "Straight", "Dotted", "Triplet" }; const auto names = Face::noteNames(); const int at = fx.note (k);
        for (const char* row : { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" }) for (const char* kind : { "", " dotted", " triplet" }) { const int i = names.indexOf (juce::String (row) + kind); Entry e; if (i >= 0) { e.id = i + 1; e.word = row; e.lit = i + 1 == at; } t.entries.push_back (std::move (e)); }
        { Entry e; e.id = 100; e.word = "By hand"; e.sign = "pencil"; e.lit = at == 0; hand.entries.push_back (std::move (e)); } s.parts = { std::move (t), std::move (hand) };
        for (auto& i : items) if (i.index == k && i.knob != nullptr) { open (std::move (s), *i.knob, [this, k] (int r) { fx.setNote (k, r == 100 ? 0 : r); fx.follow(); }); return; }
    }
    StitchFx& fx;
    triad::ui::TriadLook skin;
    juce::Colour colour;
    juce::Component* picture = nullptr;
    std::vector<Item> items;
    look::TurningNames type, kinds { "Another mode" }; DropWord group; std::vector<int> listed; juce::Rectangle<float> between; juce::OwnedArray<juce::TextButton> modeWords;   // the types on the top line, the kind of them beside the title; Utility's two under the knobs
    bool convolve() const { return ! fx.face().spaces().isEmpty(); }
    std::unique_ptr<juce::Component> spaces; std::unique_ptr<look::TypePanel> types; juce::OwnedArray<look::TurningNames> laneLines;
    std::unique_ptr<juce::Button> loadSign;   // Convolve: a folder, a sound of one's own
    juce::OwnedArray<juce::TextButton> words;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<stitch::Hints> hints;   // only the word (his pick 304)
    int columns = 3, held = -1, shownMode = -1, shownShape = -1;
    // 0.30.0: the pages of knobs (the Delay, the Waveshaper) and the words that belong to one.
    // A word with its picture out of squares or grains (1862, 1844), and a head of the Tape (1868).
    struct SignWord final : juce::TextButton
    {
        SignWord (const juce::String& w, Face::Words::Look l, int k) : juce::TextButton (w), look_ (l), which (k) {}
        static juce::Font font() { return look::body (15.0f, true); }
        int width() const { return look_ == Face::Words::heads ? 88 : (int) std::ceil (juce::GlyphArrangement::getStringWidth (font(), getButtonText())) + signWide() + 7; } int signWide() const { return look_ == Face::Words::place ? 47 : 39; }
        void paintButton (juce::Graphics& g, bool over, bool) override
        {
            auto r = getLocalBounds().toFloat(); const bool on = getToggleState(); if (look_ == Face::Words::heads) { triad::stitch::squares::drawTapeHead (g, r, which, on, over, lit, on ? hit : 0.0f, seconds); return; }
            const auto ink = on ? lit.brighter (0.25f) : look::quiet (over ? 0.95f : 0.62f); const auto s = r.removeFromLeft ((float) signWide()); (look_ == Face::Words::dirt ? triad::stitch::squares::drawDirtSign : triad::stitch::squares::drawPlaceSign) (g, s, which, ink, 0.0); g.setFont (font()); g.setColour (ink); g.drawText (getButtonText(), r.withTrimmedLeft (5.0f), juce::Justification::centredLeft, false);
        }
        Face::Words::Look look_; int which; juce::Colour lit; float hit = 0.0f; double seconds = 0;
    };
    struct Click { int line = 0, knob = 0, value = 0; bool several = false, alone = false; SignWord* sign = nullptr; juce::String title, tail; std::unique_ptr<juce::TextButton> button; ~Click() { if (button != nullptr) button->setLookAndFeel (nullptr); } };
    juce::OwnedArray<PageWord> pageWords; std::vector<std::unique_ptr<Click>> clicks; juce::String clicksAre; std::vector<std::tuple<juce::String, juce::Rectangle<int>, bool>> notes; int page = 0;
    bool paged() const { return ! pageWords.isEmpty(); } bool shaping() const { return fx.type() == "Waveshaper"; }
};
}
void triad::live::menusKnowEffects()
{
    if (triad::ink::effectIcon()) return;
    triad::ink::effectOfHook() = [] (const juce::String& format, const juce::String& name) { return format == TriadTime::formatName ? name : juce::String(); };
    triad::ink::effectIcon() = [] (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& type, juce::Colour c) { if (type == "Triad Time") triad::moving::drawRings (g, r.withSizeKeepingCentre (r.getWidth() * 1.1f, r.getHeight() * 0.76f), 0.0, c, false, 1.0f); else drawFxIcon (g, r, type, c); };
}
juce::AudioProcessorEditor* StitchFx::createEditor() { triad::live::menusKnowEffects(); return new StitchFxEditor (*this); }
