#include "../InkMenu.h"
#include "../MovingIcons.h"
#include "StitchFx.h"
#include "StitchWidgets.h"
#include "../Look.h"
#include "../TriadTime.h"

using triad::live::Face;

// ---- What there is ------------------------------------------------------------------------------------------------------
const std::vector<std::pair<juce::String, juce::StringArray>>& StitchFx::groups()
{
    static const std::vector<std::pair<juce::String, juce::StringArray>> g {
        { "DISTORTION", { "Distortion", "Saturation", "Waveshaper", "Clipper" } },
        { "EQ + FILTER", { "EQ", "Filter" } },
        { "DYNAMICS", { "Compressor" } },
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
    mode = shown->mode();
    for (auto& r : ring) { r = std::make_unique<std::atomic<float>[]> (ringSize); for (int i = 0; i < ringSize; ++i) r[(size_t) i] = 0.0f; }
    moment.setSize (2, 4096); moment.clear();
    shown->notesHeard = [this] { return notesHeard.load(); }; shown->loudness = [this] { return loudness.load(); };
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
    const float v = knobs[(size_t) i]->getValue(); const int note = notes[(size_t) i].load (std::memory_order_relaxed);
    if (note <= 0) return shown->plain (i, v, 0, tempo);
    // A note value at the song's tempo; what an LFO adds to the knob is added from there.
    const float at = shown->plain (i, v, note, tempo), moved = v - noteAt[(size_t) i].load (std::memory_order_relaxed);
    return std::abs (moved) < 1.0e-4f ? at : shown->plain (i, juce::jlimit (0.0f, 1.0f, shown->normalise (i, at) + moved), 0, tempo);
}
void StitchFx::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals quiet;
    const int n = buffer.getNumSamples(), channels = juce::jmin (2, getMainBusNumInputChannels(), buffer.getNumChannels());
    if (n == 0 || channels == 0) return;
    if (auto* head = getPlayHead()) if (const auto p = head->getPosition()) if (const auto b = p->getBpm(); b && *b > 1.0) bpm.store (*b, std::memory_order_relaxed);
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
    live->setMode (mode.load (std::memory_order_relaxed)); live->setOffline (isNonRealtime());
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
void StitchFx::resetKnob (int i) { auto& k = knob (i); k.beginChangeGesture(); moveKnob (i, shown->defaultNormalised (i)); k.endChangeGesture(); }
void StitchFx::setNote (int i, int n)
{
    if (! shown->knobTimed (i)) return;
    if (n == 0) { const float v = shown->normalise (i, plainNow (i, bpm.load())); moveKnob (i, v); return; }   // it stays where it is
    noteAt[(size_t) i] = knobs[(size_t) i]->getValue(); notes[(size_t) i] = n;
    keep();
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
    mode = shown->mode(); tellLatency();
    options (*shown); keep();
}
void StitchFx::keep()
{
    auto t = shown->save();
    const juce::ScopedLock hold (stateLock);
    kept = std::move (t);
}
void StitchFx::chooseMode (int m) { shown->chooseMode (m); push(); live->setTree (shown->save()); serve(); }
void StitchFx::chooseSpace (int k) { shown->chooseSpace (k); push(); live->setTree (shown->save()); serve(); }
bool StitchFx::loadSpace (const juce::File& f, juce::String& why) { if (! shown->loadFile (f, why)) return false; push(); live->setTree (shown->save()); serve(); return true; }
void StitchFx::chooseExtra (int k) { shown->extraChosen (k); pictureEdited(); }
void StitchFx::pictureEdited() { push(); live->setTree (shown->save()); }
// Through-zero is late, Classic is not: the latency goes with the mode.
void StitchFx::tellLatency() { if (kind == "Flanger") if (const int l = live->latencyIn (mode.load()); l != getLatencySamples()) setLatencySamples (l); }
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
        const float v = notes[(size_t) i].load() > 0 ? shown->normalise (i, plainNow (i, tempo)) : knobs[(size_t) i]->getValue();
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
    root.setAttribute ("version", 1); root.setAttribute ("type", kind); root.setAttribute ("mode", mode.load());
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
    for (int i = 0; i < numKnobs(); ++i) knobs[(size_t) i]->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, values[(size_t) i]));
    mode = read->mode(); tellLatency();
    options (*read);
    { const juce::ScopedLock hold (stateLock); kept = tree.isValid() ? tree.createCopy() : read->save(); arriving = kept.createCopy(); }
    live->setTree (tree.isValid() ? tree.createCopy() : read->save()); serve();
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
// The types' names on the top line, over the middle of the picture (0.27.0, his pick 580: "It's like framing a picture"): the chosen one large, those beside it small, and they
// turn from one to the next. The arrows, the names beside it and the wheel turn it; a click on the chosen one shows them all.
class TurningNames final : public juce::Component, private juce::Timer
{
public:
    TurningNames() { stitch::setHint (*this, "Another type"); }
    ~TurningNames() override { stopTimer(); }
    std::function<void (int)> onChoose; std::function<void()> onAll; juce::Colour colour;
    void set (const juce::StringArray& n, int chosen)
    {
        chosen = juce::jlimit (0, juce::jmax (0, n.size() - 1), chosen); if (n != names) { names = n; at = target = chosen; stopTimer(); } else if (turned (target) != chosen) { target += nearest (chosen - target); wake(); } repaint();
    }
    int chosen() const { return turned (target); }
    const juce::StringArray& all() const { return names; }
    void turn (int way) { const int n = names.size(); if (n < 2) return; if (n == 2 && ! juce::isPositiveAndBelow (chosen() + way, 2)) return; target += way; wake(); if (onChoose) onChoose (turned (target)); }
    void paint (juce::Graphics& g) override
    {
        const int n = names.size(); if (n == 0) return; const float half = (float) getWidth() * 0.5f, cx = half, y = (float) getHeight() * 0.5f; const auto paper = stitch::paper();
        for (int i = 0; i < n; ++i)
        {
            const double d = n == 2 ? i - at : nearest (i - at); if (std::abs (d) > 1.95) continue; const float near = std::exp (-(float) (d * d) * 2.4f), size = 15.0f + (big (i) - 15.0f) * near; const auto font = look::light (size); const float w = juce::GlyphArrangement::getStringWidth (font, names[i]), x = cx + (float) d * step(), edge = half - 26.0f;
            const float inside = juce::jlimit (0.0f, 1.0f, (edge - std::abs (x - cx) + w * 0.5f) / juce::jmax (1.0f, w)), over_ = over == i && near < 0.5f ? 0.35f : 0.0f; const auto base = paper.withAlpha (0.5f + over_).interpolatedWith (colour, juce::jlimit (0.0f, 1.0f, near * 1.25f - 0.2f)); if (inside <= 0.02f) continue;
            const float side = d < 0 ? -1.0f : 1.0f; juce::ColourGradient fade (base, x - side * w * 0.5f, y, base.withMultipliedAlpha (inside > 0.98f ? 1.0f : 0.0f), cx + side * edge, y, false); juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (juce::Rectangle<float> (cx - edge, 0.0f, 2.0f * edge, 2.0f * y).toNearestInt()); if (inside > 0.98f) g.setColour (base); else g.setGradientFill (fade);
            g.setFont (font); g.drawText (names[i], juce::Rectangle<float> (w + 8.0f, 2.0f * y).withCentre ({ x, y }), juce::Justification::centred, false);
        }
        if (n > 1) for (int d : { -1, 1 }) { const bool end = n == 2 && ! juce::isPositiveAndBelow (chosen() + d, 2); const float f = (float) d, x = cx + (half - 8.0f) * f; juce::Path p; p.startNewSubPath (x - 3.4f * f, y - 7.0f); p.lineTo (x + 3.4f * f, y); p.lineTo (x - 3.4f * f, y + 7.0f); g.setColour (paper.withAlpha (end ? 0.18f : over == -2 - (d > 0) ? 1.0f : 0.7f)); g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    }
    void mouseMove (const juce::MouseEvent& e) override { const int o = under (e.position); if (o != over) { over = o; repaint(); } setMouseCursor (o != -1 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mouseWasClicked()) return; const int o = under (e.position); if (o == -1) return; if (o < -1) turn (o == -2 ? -1 : 1); else if (o == chosen()) { if (onAll) onAll(); } else { target += names.size() == 2 ? o - target : nearest (o - target); wake(); if (onChoose) onChoose (o); } }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { const float d = std::abs (w.deltaY) > std::abs (w.deltaX) ? -w.deltaY : w.deltaX; if (w.isInertial) return; rolled += d; if (std::abs (rolled) > 0.09f) { turn (rolled > 0 ? 1 : -1); rolled = 0.0f; } }
private:
    int turned (double v) const { const int n = juce::jmax (1, names.size()); return ((juce::roundToInt (v) % n) + n) % n; }
    double nearest (double d) const { const double n = juce::jmax (1, names.size()); return d - n * std::round (d / n); }
    float big (int i) const { return juce::GlyphArrangement::getStringWidth (look::light (25.0f), names[i]) > (float) getWidth() - 200.0f ? 20.0f : 25.0f; }
    float step() const { const int n = names.size(), c = chosen(); const float mine = juce::GlyphArrangement::getStringWidth (look::light (big (c)), names[c]); float s = (float) getWidth() * 0.31f; for (int d : { -1, 1 }) s = juce::jmax (s, mine * 0.5f + 26.0f + 0.5f * juce::GlyphArrangement::getStringWidth (look::light (15.0f), names[(c + d + n) % n])); return s; }
    // Which name is there; -2 and -3: the arrows; -1: nothing.
    int under (juce::Point<float> p) const { const float half = (float) getWidth() * 0.5f; if (names.size() < 2) return names.size() == 1 && std::abs (p.x - half) < 60.0f ? 0 : -1; if (p.x < 24.0f) return -2; if (p.x > 2.0f * half - 24.0f) return -3; const double d = (p.x - half) / step(); const int r = juce::roundToInt (d); if (names.size() == 2 && ! juce::isPositiveAndBelow (chosen() + r, 2)) return -1; const int i = turned (target + r); return std::abs (p.x - half - (float) r * step()) < 0.5f * juce::GlyphArrangement::getStringWidth (look::light (r == 0 ? big (i) : 15.0f), names[i]) + 12.0f ? i : -1; }
    void wake() { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); }
    void timerCallback() override { const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.05, (now - last) * 0.001); last = now; at += (target - at) * (1.0 - std::exp (-dt * 13.0)); if (std::abs (target - at) < 0.002) { at = target = turned (target); stopTimer(); } repaint(); }
    juce::StringArray names; double at = 0.0, target = 0.0, last = 0.0; int over = -1; float rolled = 0.0f;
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
                s.onDragStart = [this, k] { fx.knob (k).beginChangeGesture(); held = k; };
                s.onDragEnd = [this, k] { fx.knob (k).endChangeGesture(); held = -1; };
                s.onValueChange = [this, k, slider = item.knob.get()] { fx.moveKnob (k, fx.face().normalise (k, (float) slider->getValue())); fx.face().refreshPicture(); };
                addChildComponent (s);
            }
            items.push_back (std::move (item));
        }
        type.colour = colour; type.onAll = [this] { if (convolve()) spaceMenu(); else typeMenu(); }; type.onChoose = [this] (int k) { if (convolve()) { fx.chooseSpace (k); refresh(); } else if (juce::isPositiveAndBelow (k, (int) listed.size())) { fx.chooseMode (listed[(size_t) k]); refresh(); } };
        group.onClick = [this] { groupMenu(); }; addChildComponent (type); addChildComponent (group);
        if (picture == nullptr && face.modes().size() > 1) for (const auto& m : face.modes()) { const int k = modeWords.size(); auto* b = modeWords.add (new juce::TextButton (m)); b->setLookAndFeel (&look::words()); b->setColour (juce::TextButton::buttonOnColourId, colour); b->onClick = [this, k] { fx.chooseMode (k); refresh(); }; stitch::setHint (*b, m); addAndMakeVisible (*b); }
        for (const auto& w : face.extraWords())
        {
            const int k = words.size(); auto* b = words.add (new juce::TextButton (w)); b->setLookAndFeel (&look::words());
            b->onClick = [this, k] { fx.chooseExtra (k); refresh(); }; addAndMakeVisible (*b);
        }
        fx.listen (true);
        for (auto& i : items) if (i.knob != nullptr) stitch::setHint (*i.knob, "Drag, right-click to type"); else stitch::setHint (*i.word, "On or off");
        stitch::setHint (group, "Another kind"); if (convolve()) stitch::setHint (type, "Another space");
        loadSign = stitch::makeSignButton (stitch::SignButton::load, "Your own sound as the space"); loadSign->onClick = [this] { pickFile(); }; addChildComponent (*loadSign);
        for (auto* w : words) stitch::setHint (*w, fx.type() == "EQ" ? "What this band does" : "Start from this one");
        if (picture != nullptr && (fx.type() == "EQ" || fx.type() == "Waveshaper")) { stitch::setHint (*picture, fx.type() == "EQ" ? "Drag its points" : "Draw the curve"); stitch::setSurface (*picture, stitch::display()); }
        hints = stitch::makeHints (*this);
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
        refresh();
        startTimerHz (30);
    }
    ~StitchFxEditor() override
    {
        fx.listen (false); fx.face().onEdit = nullptr;
        if (picture != nullptr) removeChildComponent (picture);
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
        if (! between.isEmpty()) { g.setColour (look::paper().withAlpha (0.18f)); g.fillRect (between); }
        if (const auto t = fx.face().extraTitle(); t.isNotEmpty())
        {
            g.setColour (look::quiet (0.45f)); g.setFont (look::body (13.0f));
            g.drawText (t, wordsArea().removeFromLeft (titleWidth()), juce::Justification::centredLeft, false);
        }
    }
    void resized() override
    {
        hints->setBounds (getLocalBounds());
        int x = margin + 46 + nameWidth() + 18;
        if (group.isVisible()) { group.setBounds (x, 18, juce::jmin (group.width(), getWidth() - x - margin), 32); x = group.getRight(); }
        if (loadSign->isVisible()) { loadSign->setBounds (x, 16, 38, 34); x = loadSign->getRight(); }
        // The names over the middle of the picture, as wide as it is at most.
        if (type.isVisible()) { const int px = columns > 0 ? margin + columns * cell + 6 : margin, w = getWidth() - px - margin, cx = px + w / 2, half = juce::jmin (246, w / 2, cx - x - 8); type.setBounds (cx - half, 10, 2 * half, 48); }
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
    struct Item { int index = 0; std::unique_ptr<juce::Slider> knob; std::unique_ptr<juce::TextButton> word; };
    static constexpr int margin = 26, top = 72, cell = 92, row = 124, tall = 108;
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
        type.setVisible (picture != nullptr && names.size() > 1); if (type.isVisible()) type.set (names, at); group.setVisible (kind.isNotEmpty()); if (group.isVisible()) group.setButtonText (kind); loadSign->setVisible (convolve());
        for (int k = 0; k < modeWords.size(); ++k) modeWords[k]->setToggleState (k == face.mode(), juce::dontSendNotification);
        for (auto& i : items)
        {
            const bool used = face.knobUsed (i.index);
            if (i.knob != nullptr) { i.knob->setVisible (used); i.knob->setName (face.knobName (i.index)); }
            else { i.word->setVisible (used); i.word->setToggleState (fx.knob (i.index).getValue() > 0.5f, juce::dontSendNotification); }
        }
        const int lit = face.extraLit(); const auto litColour = face.extraColour (colour);
        for (int k = 0; k < words.size(); ++k) { words[k]->setColour (juce::TextButton::buttonOnColourId, litColour); words[k]->setToggleState (k == lit, juce::dontSendNotification); }
        shownMode = face.mode(); showKnobs(); face.refreshPicture(); resized(); repaint();
    }
    void showKnobs()
    {
        auto& face = fx.face();
        for (auto& i : items)
            if (i.knob != nullptr) { if (i.index != held) i.knob->setValue (face.plain (i.index, face.get (i.index), 0, 120.0), juce::dontSendNotification); i.knob->repaint(); }
            else i.word->setToggleState (fx.knob (i.index).getValue() > 0.5f, juce::dontSendNotification);
    }
    // The knobs that LFOs turn move with every frame of the screen (0.25.0); the picture is told 30 times a second, it moves
    // at its own pace. The timer: where no frames come.
    void timerCallback() override { step (true); }
    void step (bool picture_)
    {
        auto& face = fx.face();
        if (picture_ && (fx.type() == "EQ" || fx.type() == "Waveshaper")) face.hear (fx.heard(), fx.heardRate());
        moved = fx.follow() || moved;
        if (face.mode() != shownMode) { refresh(); moved = false; return; }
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
    void typeMenu()   // all of them; where there are kinds (Filter), this kind's
    {
        using namespace triad::ink; auto& face = fx.face(); const auto modes = face.modes(); const auto groups = face.modeGroups(); Sheet s; s.title = fx.type(); s.effect = fx.type();
        for (const auto& [name, list] : groups) { if (groups.size() > 1) { if (std::find (list.begin(), list.end(), face.mode()) == list.end()) continue; s.title = name; } Part p; for (int i : list) { Entry e; e.id = i + 1; e.word = modes[i]; e.lit = i == face.mode(); p.entries.push_back (std::move (e)); } s.parts.push_back (std::move (p)); }
        open (std::move (s), type, [this] (int r) { fx.chooseMode (r - 1); });
    }
    void groupMenu()
    {
        using namespace triad::ink; auto& face = fx.face(); Sheet s; Part p { Part::large, {}, {}, 0 }; std::vector<int> first; const auto modes = face.modes();
        if (convolve()) for (int i = 0; i < modes.size(); ++i) { Entry e; e.id = i + 1; e.word = modes[i]; e.lit = i == face.mode(); p.entries.push_back (std::move (e)); first.push_back (i); }
        else for (const auto& [name, list] : face.modeGroups()) { Entry e; e.id = (int) first.size() + 1; e.word = name; e.note = juce::String ((int) list.size()); e.lit = std::find (list.begin(), list.end(), face.mode()) != list.end(); p.entries.push_back (std::move (e)); first.push_back (list.front()); }
        s.parts.push_back (std::move (p)); open (std::move (s), group, [this, first] (int r) { fx.chooseMode (first[(size_t) r - 1]); });
    }
    void spaceMenu()
    {
        using namespace triad::ink; Sheet s; s.title = "Space"; Part p, own { Part::list, {}, {}, 0, 4, true }; const auto names = fx.face().spaces(); const int at = fx.face().space();
        for (int i = 0; i < names.size(); ++i) { Entry e; e.id = i + 1; e.word = names[i]; e.lit = i == at; p.entries.push_back (std::move (e)); } { Entry e; e.id = 1000; e.word = "Your own sound"; e.sign = "folder"; own.entries.push_back (std::move (e)); } s.parts = { std::move (p), std::move (own) };
        open (std::move (s), type, [this] (int r) { if (r < 1000) fx.chooseSpace (r - 1); else pickFile(); });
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
    TurningNames type; DropWord group; std::vector<int> listed; juce::Rectangle<float> between; juce::OwnedArray<juce::TextButton> modeWords;   // the types on the top line, the kind of them beside the title; Utility's two under the knobs
    bool convolve() const { return ! fx.face().spaces().isEmpty(); }
    std::unique_ptr<juce::Button> loadSign;   // Convolve: a folder, a sound of one's own
    juce::OwnedArray<juce::TextButton> words;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<stitch::Hints> hints;   // only the word (his pick 304)
    int columns = 3, held = -1, shownMode = -1;
};
}
void triad::live::menusKnowEffects()
{
    if (triad::ink::effectIcon()) return;
    triad::ink::effectOfHook() = [] (const juce::String& format, const juce::String& name) { return format == TriadTime::formatName ? name : juce::String(); };
    triad::ink::effectIcon() = [] (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& type, juce::Colour c) { if (type == "Triad Time") triad::moving::drawRings (g, r.withSizeKeepingCentre (r.getWidth() * 1.1f, r.getHeight() * 0.76f), 0.0, c, false, 1.0f); else drawFxIcon (g, r, type, c); };
}
juce::AudioProcessorEditor* StitchFx::createEditor() { triad::live::menusKnowEffects(); return new StitchFxEditor (*this); }
