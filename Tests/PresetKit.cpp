// The factory presets' workshop (0.27.0; Thomas, 2026-12-27; his rules: docs/V27-PRESETS.md). Development only.
//   Triad Preset Kit list                                       every built-in effect with its types and knobs
//   Triad Preset Kit patterns <folder> <n>                      Triad Time's patterns as points (what the recipes' phrases are made of)
//   Triad Preset Kit make <recipes.json> <out> <sounds> [i/n]   builds each preset with Triad's own code, makes it as loud as the sound without it, saves it (.triadpreset) as the
//                                                               save button does, plays the sound through it (wav) and takes a picture of the window
//   Triad Preset Kit check <recipes.json> <out>                 opens every saved file again and holds it against the rules
#include <juce_audio_formats/juce_audio_formats.h>
#include "../Source/PluginEditor.h"
#include "../Source/PluginProcessor.h"
#include "../Source/Stitch/StitchFx.h"
#include "../Source/TimePresets.h"
#include "../Source/TriadTime.h"
#include <iostream>
#include <map>
#include <set>

namespace
{
using S = juce::String; using V = juce::var; constexpr double rate = 48000.0, tempo = 144.0; constexpr int block = 512;
void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
int problems = 0; void wrong (const S& what) { ++problems; std::cout << "!! " << what << std::endl; }
struct SongHead final : juce::AudioPlayHead
{
    double at = 0; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (tempo); p.setIsPlaying (true); p.setPpqPosition (at); p.setTimeInSamples ((juce::int64) (at * 60.0 / tempo * rate)); p.setPpqPositionOfLastBarStart (std::floor (at / 4) * 4); p.setTimeSignature (TimeSignature { 4, 4 }); return p; }
};
int lengthOf (const S& label) { const auto& l = triad::mod::lengths(); for (int i = 0; i < (int) l.size(); ++i) if (S (l[(size_t) i].label) == label) return i; wrong ("no length " + label); return triad::mod::defaultLength(); }
triad::mod::Shape shapeOf (const V& v) { triad::mod::Shape s; if (auto* a = v.getArray()) for (const auto& p : *a) s.push_back ({ (float) (double) p[0], (float) (double) p[1], p.size() > 2 ? (float) (double) p[2] : 0.0f }); triad::mod::normalise (s); s = triad::mod::removeRedundant (s); // (no more points than the line needs: he edits them by hand)
    for (size_t i = 1; i + 1 < s.size();) { const auto &q = s[i - 1], &m = s[i], &z = s[i + 1]; const bool straight = juce::exactlyEqual (q.curve, 0.0f) && juce::exactlyEqual (m.curve, 0.0f) && z.x - q.x > 1.0e-5f && std::abs (q.y + (z.y - q.y) * (m.x - q.x) / (z.x - q.x) - m.y) < 1.0e-4f; if (straight && m.x > q.x && z.x > m.x) s.erase (s.begin() + (long) i); else ++i; }
    return s; }
// A knob's place: a number is 0..1 of its way, a word its value ("1200", "-6").
float placeOf (triad::live::Face& f, int k, const V& v) { return v.isString() ? f.normalise (k, v.toString().getFloatValue()) : juce::jlimit (0.0f, 1.0f, (float) (double) v); }
int knobOf (triad::live::Face& f, const S& name) { for (int i = 0; i < f.numKnobs(); ++i) if (f.fixedName (i).equalsIgnoreCase (name) || f.knobName (i).equalsIgnoreCase (name)) return i; return -1; }
std::unique_ptr<juce::AudioPluginInstance> effectOf (const V& r, const S& whose)
{
    const S type = r["t"];
    if (type == "Triad Time")
    {
        auto t = std::make_unique<TriadTime>(); const auto flat = triad::mod::flat (1.0f); const bool time = r.hasProperty ("time"), volume = r.hasProperty ("volume");
        t->setShape (TriadTime::timeEnvelope, 0, time ? shapeOf (r["time"]["shape"]) : flat, false); t->setShape (TriadTime::volumeEnvelope, 0, volume ? shapeOf (r["volume"]["shape"]) : flat, false);
        if (time) t->setLength (TriadTime::timeEnvelope, lengthOf (r["time"]["len"])); if (volume) t->setLength (TriadTime::volumeEnvelope, lengthOf (r["volume"]["len"]));
        const auto put = [&] (juce::AudioParameterFloat* p, const char* key) { if (r.hasProperty (key)) p->setValueNotifyingHost (p->convertTo0to1 ((float) (double) r[key])); }; put (t->timeMix, "timeMix"); put (t->volumeMix, "volumeMix"); put (t->smoothing, "smooth"); put (t->attack, "attack"); put (t->release, "release");
        return t;
    }
    auto fx = std::make_unique<StitchFx> (type); auto& f = fx->face();
    if (r.hasProperty ("mode")) { const int m = f.modes().indexOf (r["mode"].toString(), true); if (m < 0) wrong (whose + ": " + type + " has no type " + r["mode"].toString() + " (" + f.modes().joinIntoString (", ") + ")"); else fx->chooseMode (m); }
    if (r.hasProperty ("space")) { const int m = f.spaces().indexOf (r["space"].toString(), true); if (m < 0) wrong (whose + ": no space " + r["space"].toString() + " (" + f.spaces().joinIntoString (", ") + ")"); else fx->chooseSpace (m); }
    if (r.hasProperty ("start")) { const int m = f.extraWords().indexOf (r["start"].toString(), true); if (m < 0) wrong (whose + ": no start " + r["start"].toString()); else fx->chooseExtra (m); }
    if (auto* bands = r["eq"].getArray())   // its bands: type, frequency, gain, Q; the others are off
    {
        auto tree = f.save(); int i = 0; const auto types = f.extraWords();
        for (auto c : tree) if (c.hasProperty ("freq")) { const bool on = i < bands->size(); c.setProperty ("on", on, nullptr); if (on) { const auto& b = bands->getReference (i); const int type_ = types.indexOf (b[0].toString(), true); if (type_ < 0) wrong (whose + ": no EQ type " + b[0].toString()); c.setProperty ("type", type_, nullptr); c.setProperty ("freq", (float) (double) b[1], nullptr); c.setProperty ("gain", (float) (double) b[2], nullptr); c.setProperty ("q", (float) (double) b[3], nullptr); } ++i; }
        if (i != 8) wrong (whose + ": the EQ's bands were not found: " + tree.toXmlString());
        juce::XmlElement x ("TriadFx"); x.setAttribute ("version", 1); x.setAttribute ("type", type); x.setAttribute ("mode", f.mode()); x.createNewChildElement ("Effect")->addChildElement (tree.createXml().release()); juce::MemoryBlock d; juce::AudioProcessor::copyXmlToBinary (x, d); fx->setStateInformation (d.getData(), (int) d.getSize());
    }
    if (auto* o = r["k"].getDynamicObject()) for (const auto& n : o->getProperties()) { const int k = knobOf (f, n.name.toString()); if (k < 0) wrong (whose + ": " + type + " has no knob " + n.name.toString()); else { if (! f.knobUsed (k)) wrong (whose + ": " + type + " (" + f.modes()[f.mode()] + ") does not use " + n.name.toString()); fx->moveKnob (k, placeOf (f, k, n.value)); } }
    if (auto* o = r["note"].getDynamicObject()) for (const auto& n : o->getProperties()) { const int k = knobOf (f, n.name.toString()), at = triad::live::Face::noteNames().indexOf (n.value.toString()); if (k < 0 || at < 0) wrong (whose + ": no note " + n.value.toString() + " for " + n.name.toString()); else fx->setNote (k, at + 1); }
    return fx;
}
void setTo (TriadProcessor& p, const S& id, float v) { auto* q = p.parameters.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
void chain (TriadProcessor& p, int band, const V& list, const S& whose)
{
    if (auto* a = list.getArray()) for (int i = 0; i < a->size(); ++i)
    {
        if (i >= p.getSlotCount (band)) p.addSlot (band); const auto why = p.loadInstance (band, i, effectOf (a->getReference (i), whose)); if (why.isNotEmpty()) wrong (whose + ": " + why);
        if (a->getReference (i).hasProperty ("mix")) p.setSlotMix (band, i, (float) (double) a->getReference (i)["mix"]);
    }
}
int bandOf (const V& v) { return v.isString() ? (v.toString() == "pre" ? TriadProcessor::preBand : TriadProcessor::postBand) : (int) v - 1; }
// An LFO: its slot's own one (or the band's, for the band's volume and mix) when nothing uses that yet, else a new one. to: [what, lowest, highest]; the knob ends where the blend needs it.
void lfo (TriadProcessor& p, const V& r, const S& whose)
{
    const int band = bandOf (r["band"]); int at = -1; using D = TriadProcessor::Destination; bool fresh = true;
    for (const auto& t : *r["to"].getArray())
    {
        const S what = t[0].toString(); const bool ofBand = what == "Volume" || what == "Band mix"; const int slot = ofBand ? -1 : what.upToFirstOccurrenceOf (":", false, false).getIntValue() - 1; const S knob = what.fromFirstOccurrenceOf (":", false, false);
        D d; float lo = 0, hi = 1;
        if (what == "Volume") { d.kind = D::bandVolume; lo = (float) (double) t[1]; hi = 1.0f; }
        else if (what == "Band mix") { d.kind = D::bandMix; lo = (float) (double) t[1]; hi = (float) (double) t[2]; }
        else if (knob == "Mix of slot") { const auto all = p.getDestinations (band); for (const auto& q : all) if (q.first.kind == D::slotMix && q.second.startsWith (S (slot + 1))) d = q.first; lo = (float) (double) t[1]; hi = (float) (double) t[2]; }
        else
        {
            auto* fx = dynamic_cast<StitchFx*> (p.getHostedEffect (band, slot)); if (fx == nullptr) { wrong (whose + ": no effect in " + what); continue; }
            const int k = knobOf (fx->face(), knob); if (k < 0 || ! fx->face().knobUsed (k)) { wrong (whose + ": " + fx->type() + " has no " + knob); continue; }
            if (fx->note (k) > 0) wrong (whose + ": " + knob + " has a note value and an LFO");
            for (const auto& q : p.getEffectParameters (band, slot)) if (q.first.parameter == k) d = q.first; lo = placeOf (fx->face(), k, t[1]); hi = placeOf (fx->face(), k, t[2]);
        }
        bool upside = false; if (hi < lo) { std::swap (lo, hi); upside = true; } const float amount = juce::jlimit (0.0f, 1.0f, hi - lo), base = amount > 0.999f ? 0.5f : juce::jlimit (0.0f, 1.0f, lo / (1.0f - amount));
        if (d.kind == D::effectParameter) dynamic_cast<StitchFx*> (p.getHostedEffect (band, slot))->moveKnob (d.parameter, base); else if (d.kind == D::slotMix) p.setSlotMix (band, slot, base * 100.0f); else if (d.kind == D::bandMix) setTo (p, TriadProcessor::bandMixID (band), base * 100.0f);
        int route = -1;
        if (fresh)
        {
            fresh = false; const int own = ofBand ? p.getBandLfo (band) : p.getSlotLfo (band, slot); const auto routes = own >= 0 ? p.getRoutesFrom (band, own) : std::vector<int>();
            if (own >= 0 && routes.size() == 1 && p.getRouteInfo (band, routes[0]).muted && ! p.isLfoOn (band, own)) { at = own; route = routes[0]; p.setRouteDestination (band, route, d); p.setRouteMuted (band, route, false); }
            else at = p.addLfo (band);
        }
        if (route < 0) route = p.addRoute (band, at, d); if (route < 0) { wrong (whose + ": the LFO does not go to " + what); continue; }
        p.setRouteAmount (band, route, d.kind == D::bandVolume ? 1.0f - lo : amount); p.setRouteInvert (band, route, upside);
    }
    if (at < 0) return; p.setLfoShape (band, at, shapeOf (r["shape"]), false); p.setLfoLength (band, at, lengthOf (r["len"]));
}
void build (TriadProcessor& p, const V& r)
{
    const S name = r["name"]; p.initialize(); pump (5); while (p.getBandCount() > 3) if (! p.removeBand (p.getBandCount() - 1)) break; while (p.getBandCount() < 3) if (! p.addBand()) break;
    setTo (p, TriadProcessor::crossoverID (1), (float) (double) r["cross"][1]); setTo (p, TriadProcessor::crossoverID (0), (float) (double) r["cross"][0]); setTo (p, TriadProcessor::crossoverID (1), (float) (double) r["cross"][1]);
    if (r.hasProperty ("slope")) p.setAllCrossoverSlopes ((int) r["slope"]);
    chain (p, TriadProcessor::preBand, r["pre"], name); chain (p, TriadProcessor::postBand, r["post"], name); for (int b = 0; b < 3; ++b) { chain (p, b, r["bands"][b], name); if (r.hasProperty ("mix")) setTo (p, TriadProcessor::bandMixID (b), (float) (double) r["mix"][b]); }
    if (auto* a = r["lfos"].getArray()) for (const auto& l : *a) lfo (p, l, name);
    p.setPresetName (name); pump (20);
}
juce::AudioBuffer<float> readWav (const juce::File& f) { juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f)); juce::AudioBuffer<float> b (2, r != nullptr ? (int) r->lengthInSamples : 0); if (r != nullptr) r->read (&b, 0, b.getNumSamples(), 0, true, true); else wrong ("no sound " + f.getFullPathName()); return b; }
void writeWav (const juce::File& f, const juce::AudioBuffer<float>& b) { f.getParentDirectory().createDirectory(); f.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::OutputStream> o = f.createOutputStream(); if (auto r = std::unique_ptr<juce::AudioFormatWriter> (w.createWriterFor (o.release(), rate, 2, 24, {}, 0))) r->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
void savePng (const juce::Image& im, const juce::File& f) { f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); }
double loud (const juce::AudioBuffer<float>& b)   // the ear's weighting (the K filter), the quiet parts left out
{
    std::vector<double> e; const int len = 19200; juce::AudioBuffer<float> x (b);
    for (int ch = 0; ch < 2; ++ch) { const double f[2][5] { { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 }, { 1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621 } }; for (const auto& c : f) { double x1 = 0, x2 = 0, y1 = 0, y2 = 0; auto* d = x.getWritePointer (ch); for (int i = 0; i < x.getNumSamples(); ++i) { const double v = d[i], y = c[0] * v + c[1] * x1 + c[2] * x2 - c[3] * y1 - c[4] * y2; x2 = x1; x1 = v; y2 = y1; y1 = y; d[i] = (float) y; } } }
    for (int at = 0; at + len <= x.getNumSamples(); at += len / 4) { double s = 0; for (int ch = 0; ch < 2; ++ch) { const auto m = x.getRMSLevel (ch, at, len); s += (double) m * m; } e.push_back (s); }
    const double top = e.empty() ? 0.0 : *std::max_element (e.begin(), e.end()); double sum = 0; int n = 0; for (auto v : e) if (v > top * 0.02) { sum += v; ++n; } return 10.0 * std::log10 (juce::jmax (1.0e-9, sum / juce::jmax (1, n)));
}
// The sound twice through it: the second time counts (the tails of the end are there at the start, Triad Time knows what was before).
juce::AudioBuffer<float> play (TriadProcessor& p, const juce::AudioBuffer<float>& in, int before = 0)   // before: how much of its end is played first (0: all of it)
{
    SongHead head; p.setPlayHead (&head); juce::MidiBuffer m; juce::AudioBuffer<float> out (2, in.getNumSamples()), b (2, block); out.clear(); const int late = p.getLatencySamples(), n = in.getNumSamples(), lead = before > 0 ? before : n;
    for (int at = 0; at < lead + n + late + block; at += block)
    {
        const int place = at + n - lead; for (int i = 0; i < block; ++i) for (int ch = 0; ch < 2; ++ch) b.setSample (ch, i, in.getSample (ch, (place + i) % n)); head.at = place * tempo / 60.0 / rate; p.processBlock (b, m); if (at % (block * 6) == 0) pump (1);
        for (int i = 0; i < block; ++i) if (const int to = at + i - late - lead; to >= 0 && to < n) for (int ch = 0; ch < 2; ++ch) out.setSample (ch, to, b.getSample (ch, i));
    }
    p.setPlayHead (nullptr); return out;
}
bool fine (const juce::AudioBuffer<float>& b) { for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (ch, i))) return false; return true; }
double db (double v) { return juce::Decibels::gainToDecibels (v, -100.0); }
void pictures (TriadProcessor& p, const V& r, const juce::File& to)
{
    std::unique_ptr<juce::AudioProcessorEditor> made (p.createEditor()); auto& e = *dynamic_cast<TriadEditor*> (made.get()); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); pump (150); e.refreshNow(); savePng (e.createComponentSnapshot (e.getLocalBounds(), true, 1.5f), to.getSiblingFile (to.getFileName() + " a.png"));
    if (auto* a = r["lfos"].getArray(); a != nullptr && ! a->isEmpty())
    {
        int shown = 0; for (int i = 0; i < a->size(); ++i) if (a->getReference (i)["to"][0][0].toString().containsChar (':')) { shown = i; break; }   // (one that moves a knob tells the most)
        const int band = bandOf (a->getReference (shown)["band"]); int which = 0; const S wanted = a->getReference (shown)["to"][0][0].toString().fromFirstOccurrenceOf (":", false, false); for (int i = 0; i < p.getLfoCount (band); ++i) if (p.isLfoOn (band, i)) { which = i; bool it = false; for (int q : p.getRoutesFrom (band, i)) it = it || p.getRouteInfo (band, q).destinationName.containsIgnoreCase (wanted); if (it) break; }
        e.setTab (TriadEditor::Tab::lfo); e.getLfoPage().select (band, which); pump (150); e.refreshNow(); savePng (e.createComponentSnapshot (e.getLocalBounds(), true, 1.5f), to.getSiblingFile (to.getFileName() + " b.png"));
    }
    made.reset();
    if (const auto wish = r["pictureOf"].toString(); wish.isNotEmpty())   // the effects' own windows, of the band that has this one: " e1", " e2" ...
        for (int b : { TriadProcessor::preBand, 0, 1, 2, TriadProcessor::postBand })
        {
            bool here = false; for (int k = 0; k < p.getSlotCount (b); ++k) if (auto* f = dynamic_cast<StitchFx*> (p.getHostedEffect (b, k)); f != nullptr && f->type() == wish) here = true; if (! here) continue; int n = 0;
            for (int k = 0; k < p.getSlotCount (b); ++k) if (auto* f = dynamic_cast<StitchFx*> (p.getHostedEffect (b, k)); f != nullptr && (f->type() == wish || f->type() == "Distortion"))
            {
                std::unique_ptr<juce::AudioProcessorEditor> w (f->createEditorIfNeeded()); w->addToDesktop (0); w->setVisible (true); pump (250); savePng (w->createComponentSnapshot (w->getLocalBounds(), true, 1.5f), to.getSiblingFile (to.getFileName() + " e" + S (++n) + ".png")); f->editorBeingDeleted (w.get()); w.reset();
            }
            break;
        }
    for (int b : { TriadProcessor::preBand, 0, 1, 2, TriadProcessor::postBand }) for (int s = 0; s < p.getSlotCount (b); ++s) if (auto* t = dynamic_cast<TriadTime*> (p.getHostedEffect (b, s)))
    {
        bool moves = false; for (const auto& q : t->getShape (TriadTime::timeEnvelope, 0)) moves = moves || q.y < 0.999f;
        std::unique_ptr<juce::AudioProcessorEditor> w (t->createEditorIfNeeded()); juce::Component holder; holder.setSize (w->getWidth(), w->getHeight()); holder.addAndMakeVisible (*w); holder.addToDesktop (0); holder.setVisible (true); pump (100);
        const auto word = [&] (juce::Component& c, const S& text, auto&& self) -> juce::TextButton* { for (auto* k : c.getChildren()) { if (auto* q = dynamic_cast<juce::TextButton*> (k); q != nullptr && q->getButtonText().equalsIgnoreCase (text)) return q; if (auto* q = self (*k, text, self)) return q; } return nullptr; };
        for (int pass = 0; pass < 2; ++pass) { if (auto* q = word (*w, pass == 0 ? "time" : "volume", word); q != nullptr && q->onClick) q->onClick(); pump (120); if (pass == 0 ? moves : (bool) r["pictureOfVolume"]) savePng (holder.createComponentSnapshot (holder.getLocalBounds(), true, 1.5f), to.getSiblingFile (to.getFileName() + (pass == 0 ? " c.png" : " d.png"))); }
        t->editorBeingDeleted (w.get()); w.reset(); return;
    }
}
// What a saved preset is, read from Triad after opening the file.
struct Seen { int gentle = 0, harsh = 0; juce::StringArray effects; std::vector<double> lengths; int moving = 0; bool timeInBand = false, foreign = false, lowBand = false, usesTime = false, usesVolume = false; };
Seen lookAt (TriadProcessor& p)
{
    Seen s; const auto saved = p.createPresetXml(); const auto note = [&] (int index) { s.lengths.push_back (triad::mod::lengthInBeats (index, 4.0) / 4.0); };
    for (int b : { TriadProcessor::preBand, 0, 1, 2, TriadProcessor::postBand })
    {
        for (int k = 0; k < p.getSlotCount (b); ++k) if (const auto i = p.getSlotInfo (b, k); i.hasContent)
        {
            s.effects.add (i.name); if (! i.loaded || i.format != "Triad") s.foreign = true; if (b == 0) s.lowBand = true;
            if (auto* f = dynamic_cast<StitchFx*> (p.getHostedEffect (b, k)); f != nullptr && f->type() == "Distortion")
            {
                const juce::XmlElement* part = nullptr; for (auto* x : saved->getChildIterator()) { const auto look = [&] (const juce::XmlElement& e) { if (b == TriadProcessor::preBand ? e.hasTagName ("Pre") : b == TriadProcessor::postBand ? e.hasTagName ("Post") : e.hasTagName ("Band") && e.getIntAttribute ("index") == b) part = &e; }; look (*x); for (auto* y : x->getChildIterator()) look (*y); }
                int slotId = -1, nth = 0; if (part != nullptr) for (auto* x : part->getChildWithTagNameIterator ("Slot")) if (nth++ == k) slotId = x->getIntAttribute ("id");
                const auto top = [&] (const S& knob) { const int n = knobOf (f->face(), knob); float v = f->knob (n).getValue(); if (part != nullptr) for (auto* x : part->getChildWithTagNameIterator ("Route")) if (x->getIntAttribute ("kind") == 3 && x->getIntAttribute ("slot") == slotId && x->getIntAttribute ("paramIndex") == n) v = (float) x->getDoubleAttribute ("base"); for (int r = 0; r < p.getRouteCount (b); ++r) { const auto q = p.getRouteInfo (b, r); if (! q.muted && q.destination.kind == TriadProcessor::Destination::effectParameter && q.destination.parameter == n && q.destinationName.startsWith (S (k + 1) + " ")) v = v + q.amount * (1.0f - v); } return v; };
                if (top ("Drive") < 0.705f && top ("Mix") < 0.705f) ++s.gentle; else ++s.harsh;
            }
            if (auto* t = dynamic_cast<TriadTime*> (p.getHostedEffect (b, k))) { bool a = false, v = false; for (const auto& q : t->getShape (0, t->getSlot (0))) a = a || q.y < 0.999f; for (const auto& q : t->getShape (1, t->getSlot (1))) v = v || q.y < 0.999f; s.usesTime |= a; s.usesVolume |= v; if (a && ! TriadProcessor::isExtraChain (b)) s.timeInBand = true; if (a) note (t->getLength (0)); if (v) note (t->getLength (1)); }
        }
        for (int l = 0; l < p.getLfoCount (b); ++l) if (p.isLfoOn (b, l)) { ++s.moving; note (p.getLfoInfo (b, l).length); }
    }
    return s;
}
}
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const S what (argc > 1 ? argv[1] : "list");
    if (what == "list")
    {
        for (const auto& group : StitchFx::groups())
            for (const auto& type : group.second)
            {
                StitchFx fx (type); fx.prepareToPlay (48000.0, 512); auto& face = fx.face();
                std::cout << "== " << type << " (" << group.first << "), types: " << face.modes().joinIntoString (", ").substring (0, 700) << "; default " << face.defaultMode() << "\n";
                for (int i = 0; i < fx.numKnobs(); ++i)
                {
                    std::cout << "   " << i << " " << face.fixedName (i) << (face.knobUsed (i) ? "" : " (not used)") << (face.knobTimed (i) ? " (timed)" : "") << ":";
                    for (float v : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f }) std::cout << " " << face.knobText (i, v);
                    std::cout << " | plain " << face.plain (i, 0.0f, 0, 120.0) << " to " << face.plain (i, 1.0f, 0, 120.0) << " | default " << face.knobText (i, face.defaultNormalised (i)) << " (" << juce::String (face.defaultNormalised (i), 3) << ")\n";
                }
                if (! face.spaces().isEmpty()) for (int m = 0; m < face.modes().size(); ++m) { fx.chooseMode (m); std::cout << "   spaces of " << face.modes()[m] << ": " << face.spaces().joinIntoString (", ") << "\n"; }
                if (! face.extraWords().isEmpty()) std::cout << "   extra: " << face.extraWords().joinIntoString (", ") << "\n";
                if (type == "EQ") std::cout << face.save().toXmlString() << "\n";
            }
        std::cout << "notes: " << triad::live::Face::noteNames().joinIntoString (", ") << std::endl; return 0;
    }
    if (what == "patterns" && argc > 3)
    {
        const auto list = triad::timePresets::presetsIn (S (argv[2]).getIntValue()); juce::Random r (S (argv[3]).getIntValue()); const int n = argc > 4 ? S (argv[4]).getIntValue() : 5;
        for (int i = 0; i < n; ++i) { const int k = list[(size_t) r.nextInt ((int) list.size())]; std::cout << k << "|" << triad::timePresets::entries[k].name << "|"; for (const auto& q : triad::timePresets::shape (k)) std::cout << "[" << q.x << "," << q.y << "," << q.curve << "],"; std::cout << std::endl; }
        return 0;
    }
    if (argc < 4) return 1;
    const auto recipes = juce::JSON::parse (juce::File (argv[2]).loadFileAsString()); const juce::File out (argv[3]); auto* list = recipes.getArray(); if (list == nullptr) { std::cout << "no recipes" << std::endl; return 1; }
    if (what == "make")
    {
        const juce::File sounds (argv[4]); const int part = argc > 5 ? S (argv[5]).getIntValue() : 0, parts = argc > 5 ? S (argv[5]).fromFirstOccurrenceOf ("/", false, false).getIntValue() : 1; const S only (argc > 6 ? argv[6] : "");
        for (int i = 0; i < list->size(); ++i)
        {
            const auto& r = list->getReference (i); const S name = r["name"], number = S (i + 1).paddedLeft ('0', 2); if (i % parts != part || (only.isNotEmpty() && ! ("," + only + ",").contains ("," + S (i + 1) + ","))) continue;
            auto p = std::make_unique<TriadProcessor>(); p->setPlayConfigDetails (2, 2, rate, block); p->prepareToPlay (rate, block); build (*p, r); pump (250);
            const auto dry = readWav (sounds.getChildFile (r["sound"].toString() + ".wav")); const double was = loud (dry); juce::AudioBuffer<float> wet; const std::array<double, 3> given { r["gain"][0], r["gain"][1], r["gain"][2] }; double trim = r["trim"];
            for (int go = 0; go < 4; ++go)
            {
                for (int b = 0; b < 3; ++b) setTo (*p, TriadProcessor::bandGainID (b), (float) (std::round ((given[(size_t) b] + trim) * 10.0) / 10.0)); pump (20); wet = play (*p, dry, r.hasProperty ("quick") ? (int) (rate * 60.0 / tempo * 8.0) : 0);
                const double off = loud (wet) - was, peak = db (wet.getMagnitude (0, wet.getNumSamples())); if (go == 3 || (std::abs (off) < 0.4 && peak < -0.3)) break; trim -= juce::jmax (off, peak + 1.0); trim = juce::jlimit (-24.0, 10.0, trim);
            }
            const double off = loud (wet) - was, peak = db (wet.getMagnitude (0, wet.getNumSamples())); if (! fine (wet)) wrong (name + ": not a sound"); if (peak > 0.0) wrong (name + ": too loud a peak"); if (off < -3.5) wrong (name + ": quiet");
            const auto f = out.getChildFile ("Presets").getChildFile (r["section"].toString()).getChildFile (r["category"].toString()).getChildFile (name + ".triadpreset"); f.getParentDirectory().createDirectory(); if (! p->createPresetXml()->writeTo (f)) wrong (name + ": not written");
            writeWav (out.getChildFile ("wav/" + number + ".wav"), wet); if (! r.hasProperty ("nopicture")) pictures (*p, r, out.getChildFile ("png/" + number));
            std::cout << number << " " << r["section"].toString() << " / " << r["category"].toString() << " / " << name << ": trim " << S (trim, 1) << ", against the original " << S (off, 1) << " dB, peak " << S (peak, 1) << ", latency " << p->getLatencySamples() << std::endl;
        }
    }
    if (what == "check")
    {
        std::map<S, std::map<int, int>> byLength; std::map<S, int> low, melodic; int good = 0, movers = 0, dirty = 0; std::set<S> names;
        for (const auto& r : *list)
        {
            const S name = r["name"], section = r["section"], category = r["category"]; const auto f = out.getChildFile ("Presets").getChildFile (section).getChildFile (category).getChildFile (name + ".triadpreset"); const auto xml = juce::XmlDocument::parse (f); const int before = problems; if (xml == nullptr) { wrong (name + ": missing"); continue; } if (! names.insert (name.toLowerCase()).second) wrong (name + ": twice");
            auto p = std::make_unique<TriadProcessor>(); p->setPlayConfigDetails (2, 2, rate, block); p->prepareToPlay (rate, block); p->loadPresetXml (*xml); pump (120); const auto s = lookAt (*p);
            if (p->getBandCount() != 3) wrong (name + ": " + S (p->getBandCount()) + " bands"); if (s.foreign) wrong (name + ": an effect that is not Triad's, or not loaded"); if (s.timeInBand) wrong (name + ": Time in a band"); if (p->getPresetName() != name) wrong (name + ": called " + p->getPresetName());
            if (section == "Mix" && s.moving > 0) wrong (name + ": an LFO in Mix"); if (section == "Motion" && s.moving == 0) wrong (name + ": nothing moves"); if (section != "Time" && s.usesTime) wrong (name + ": Triad Time's time outside its section");
            const bool time = category.startsWith ("Time"), volume = category.contains ("Volume"), motion = category.contains ("Motion"); if (section == "Time" && (s.usesTime != time || s.usesVolume != volume || (s.moving > 0) != motion)) wrong (name + ": not what " + category + " says");
            for (auto l : s.lengths) if (l != 2.0 && l != 4.0 && l != 8.0) wrong (name + ": something is " + S (l) + " bars long"); if (s.moving > 0 || s.usesTime || s.usesVolume) ++byLength[section][(int) (s.lengths.empty() ? 0 : *std::max_element (s.lengths.begin(), s.lengths.end()))];
            if (motion || section == "Motion") { ++movers; if (s.gentle > 0) ++dirty; if (s.harsh > 0 && r.hasProperty ("gentle")) wrong (name + ": distortion over 70 % drive or mix"); }
            if ((bool) r["melodic"]) { ++melodic[section]; if (s.lowBand) ++low[section]; }
            auto again = p->createPresetXml(); juce::StringArray a, b; std::function<void (const juce::XmlElement&, juce::StringArray&)> states = [&] (const juce::XmlElement& x, juce::StringArray& o) { for (auto* c : x.getChildIterator()) { if (c->hasTagName ("State")) o.add (c->getAllSubText().trim()); states (*c, o); } }; states (*xml, a); states (*again, b); if (a != b) wrong (name + ": other settings after opening");
            if (problems == before) ++good;
        }
        std::cout << good << " of " << list->size() << " keep the rules" << std::endl; std::cout << "  " << dirty << " of " << movers << " moving ones have gentle distortion" << std::endl; for (const auto& s : byLength) { std::cout << "  " << s.first << ":"; for (const auto& l : s.second) std::cout << " " << l.second << " of " << l.first << " bars,"; std::cout << std::endl; } for (const auto& m : melodic) std::cout << "  " << m.first << ": " << low[m.first] << " of " << m.second << " melodic ones have something on the low band" << std::endl;
    }
    std::cout << (problems == 0 ? "PASS" : S (problems) + " problems") << std::endl; return problems == 0 ? 0 : 1;
}
