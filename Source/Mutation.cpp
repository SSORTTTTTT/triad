#include "Mutation.h"
#include "Modulation.h"
#include "AudioEngine.h"
#include "TimePresets.h"
#include "TriadTime.h"
#include "Stitch/StitchFx.h"
#include "PluginProcessor.h"

namespace triad::mutation
{
namespace
{
using juce::String; using Xml = juce::XmlElement; using Face = triad::live::Face; using Kind = TriadProcessor::Destination;
// What a knob is allowed: which way HARSH pulls it (-1..1), how much of the way it goes, and where it has to stay.
struct Rule { float lean = 0.0f, far = 1.0f, low = 0.0f, high = 1.0f; };
Rule ruleFor (const String& type, const String& knob)
{
    const auto is = [&] (const char* t) { return type == t; }; const auto k = [&] (const char* n) { return knob == n; };
    if (k ("Mix")) return is ("Distortion") || is ("Saturation") || is ("Waveshaper") ? Rule { .6f, .8f, .15f, 1 } : is ("Filter") || is ("Utility") || is ("Bode") ? Rule { .3f, .6f, .35f, 1 } : Rule { .5f, .7f, .06f, .78f };
    if (is ("Distortion")) return k ("Drive") ? Rule { 1 } : k ("Tone") ? Rule { .2f, .7f, .25f, 1 } : Rule { .4f, .6f };
    if (is ("Saturation")) return k ("Drive") ? Rule { 1 } : k ("Fuzz") ? Rule { .8f, .8f } : k ("Stereo") ? Rule { 0, .5f, .3f, .8f } : Rule { .2f };
    if (is ("Waveshaper")) return k ("Amount") ? Rule { 1, 1, .1f, 1 } : k ("Drive") ? Rule { .7f, .35f, .42f, .70f } : k ("Output") || k ("Clip") || k ("Color") ? Rule { 0, 0 } : k ("Lows") || k ("Highs") ? Rule { .1f, .35f, .28f, .72f } : k ("Frequency") ? Rule { 0, .4f, .25f, .85f } : Rule { 0, .5f, .25f, .75f };   // (0.30.0: its pages. Output and Clip stay: they are how loud it is)
    if (is ("Clipper")) return k ("Ceiling") ? Rule { -.6f, .3f, .60f, 1 } : k ("Knee") ? Rule { -.7f } : Rule { .7f, .30f, 0, .45f };
    if (is ("EQ")) return knob.endsWith ("gain") ? Rule { 0, .45f, .33f, .67f } : knob.endsWith ("freq") ? Rule { 0, .30f } : Rule { .2f, .5f, .1f, .8f };
    if (is ("Filter")) return k ("Cutoff") ? Rule { .2f, .45f, .12f, .95f } : k ("Res") ? Rule { .7f, .8f, 0, .80f } : k ("Drive") ? Rule { .9f, .8f } : Rule {};
    if (is ("Compressor")) return k ("Thresh") ? Rule { -.6f, .5f, .30f, 1 } : k ("Ratio") ? Rule { .7f, .6f } : Rule { 0, .12f, 0, .30f };
    if (is ("Multiband")) return knob.endsWith ("mode") ? Rule { 0, 0 } : k ("Depth") ? Rule { .8f, .7f } : k ("In") || k ("Out") ? Rule { 0, .10f, .40f, .56f } : knob.endsWith ("gain") ? Rule { 0, .20f, .38f, .60f } : knob.endsWith ("lift") || knob.endsWith ("hold") ? Rule { 0, .35f } : k ("Upward") || k ("Downward") ? Rule { .4f, .5f, .15f, .85f } : Rule { 0, .8f };
    // 0.30.0, the types that sound old: never seasick, never more hiss than sound; the heads of the tape stay (all three off is silence), and what kind of drive it is.
    if (k ("Wobble")) return { .2f, .6f, 0, .65f }; if (k ("Drift")) return { 0, .7f, 0, .80f }; if (k ("Warmth")) return { 0, .7f, .10f, .95f }; if (k ("Noise")) return { .4f, .4f, 0, .35f }; if (k ("Spring")) return { .1f, .6f, 0, .60f };
    if (is ("Delay")) { if (knob.startsWith ("Head ") || k ("Place") || k ("Dirt") || k ("Pitch") || k ("Pitch on")) return { 0, 0 }; if (k ("Drive")) return { .8f, .45f, 0, .45f }; if (k ("Sample rate") || k ("Bits")) return { -.6f, .4f, .45f, 1 }; if (k ("Width")) return { 0, .5f, .30f, 1 }; if (k ("Tone")) return { .2f, .6f, .25f, 1 }; }
    if (k ("Feedback")) return is ("Bode") ? Rule { .5f, .6f, 0, .70f } : Rule { .7f, .8f, .06f, .84f };
    if (is ("Hyper / Dimension")) return knob.endsWith ("mix") || k ("Detune") ? Rule { .5f, .9f, .05f, .95f } : Rule { .1f };
    if (is ("Bode")) return k ("Shift") ? Rule { 0, .22f, .2f, .8f } : k ("Delay") ? Rule { 0, .5f, 0, .8f } : Rule { .4f, .7f };
    if (is ("Reverb")) return k ("Freeze") ? Rule { 0, 0 } : k ("Decay") ? Rule { .3f, .8f, .1f, .86f } : k ("Pre-delay") ? Rule { 0, .4f, 0, .5f } : k ("Low cut") ? Rule { 0, .5f, .1f, .62f } : k ("High cut") ? Rule { .2f, .6f, .35f, 1 } : Rule { 0, .9f };
    if (is ("Convolve")) return k ("Gain") ? Rule { 0, .06f, .42f, .56f } : k ("Attack") ? Rule { 0, .5f, 0, .40f } : k ("Pre-delay") ? Rule { 0, .4f, 0, .40f } : k ("Tone") ? Rule { .2f, .6f } : Rule { .1f, .9f };
    if (is ("Utility")) return k ("Gain") ? Rule { 0, .04f, .44f, .56f } : k ("Width") ? Rule { .2f, .5f, .25f, .85f } : k ("Pan") ? Rule { 0, .12f, .4f, .6f } : k ("Low pass") ? Rule { 0, .35f, .6f, 1 } : k ("High pass") ? Rule { 0, .35f, 0, .35f } : k ("Mono bass") ? Rule { 0, .6f, 0, .6f } : Rule { 0, 0 };
    if (k ("Depth") || k ("Detune")) return { .4f, .9f };
    return {};
}
// How far a knob may go in this mode: beyond it the sound is gone or jumps up (a rectifier at full drive makes one flat line of it, a high pass far up leaves nothing).
struct Room { float low = 0, high = 1; };
Room roomFor (const String& type, const String& mode, const String& knob)
{
    const auto starts = [&] (std::initializer_list<const char*> l) { for (auto* t : l) if (mode.startsWith (t)) return true; return false; };
    if (type == "Distortion") { if (mode == "Rectify") return knob == "Drive" ? Room { 0, .55f } : knob == "Mix" ? Room { 0, .72f } : Room {}; return knob == "Drive" ? Room { 0, mode == "Zero-Square" ? .75f : .90f } : Room {}; }
    if (type == "Saturation") return knob == "Drive" ? Room { 0, .85f } : Room {};
    if (type == "Clipper") return knob == "Gain" ? Room { 0, .12f } : Room {};
    if (type == "Waveshaper") return knob == "Mix" ? Room { 0, mode == "Drawn" ? .75f : .52f } : knob == "Amount" ? Room { 0, .88f } : Room {};
    if (type == "Filter")
    {
        if (mode.contains ("shelf") || mode.startsWith ("Bell") || mode == "Add bass") return knob == "Res" ? Room { 0, .22f } : knob == "Cutoff" ? Room { .15f, .85f } : Room {};   // (there Res is how much louder)
        const bool one = ! mode.contains ("+") && ! mode.contains (">"), plain = starts ({ "Low", "High", "Band", "Peak", "Notch", "Ladder" }); if (knob == "Cutoff") return one && mode.startsWith ("High") ? Room { 0, .42f } : one && starts ({ "Low", "Ladder low" }) ? Room { .42f, 1 } : one && mode.startsWith ("Band") ? Room { .30f, .72f } : plain ? Room { .20f, .85f } : Room { .15f, .80f };
        if (knob == "Res") return plain ? Room { 0, .70f } : Room { 0, .34f }; if (knob == "Mix") return plain ? Room {} : Room { 0, .70f }; if (knob == "Drive") return Room { 0, .55f };
    }
    return {};
}
struct Work
{
    const Choice& c; juce::Random& r; Result out; float dir; std::set<std::pair<int, int>> touched;
    float any() { return r.nextFloat(); } float both() { return 2.0f * r.nextFloat() - 1.0f; } bool chance (float p) { return r.nextFloat() < p; }
    // A move of -1..1: never tiny, and it leans the way SOFT TO HARSH points.
    float step (float lean) { const float v = both(), s = v < 0 ? -1.0f : 1.0f; return juce::jlimit (-1.0f, 1.0f, .80f * s * (.30f + .70f * std::abs (v)) + .80f * lean * dir); }
    void mark (int chain, int slot) { if (touched.insert ({ chain, slot }).second) out.touched.push_back ({ chain, slot }); }
};
int pick (Work& w, const std::vector<float>& weights)
{
    float all = 0; for (float v : weights) all += v; if (all <= 0) return -1; float at = w.any() * all; for (int i = 0; i < (int) weights.size(); ++i) { at -= weights[(size_t) i]; if (at <= 0) return i; } return (int) weights.size() - 1;
}
// ---- An effect of Triad's own -----------------------------------------------------------------------------------------------------
std::unique_ptr<Xml> stateOf (const Xml& slot)
{
    auto* st = slot.getChildByName ("State"); if (st == nullptr) return {}; juce::MemoryBlock data; if (! data.fromBase64Encoding (st->getAllSubText())) return {};
    return juce::AudioProcessor::getXmlFromBinary (data.getData(), (int) data.getSize());
}
void putState (Xml& slot, const juce::MemoryBlock& data)
{
    if (auto* old = slot.getChildByName ("State")) slot.removeChildElement (old, true);
    if (auto* old = slot.getChildByName ("Knobs")) slot.removeChildElement (old, true);   // (undo's own list of values: the new ones are in the state)
    slot.createNewChildElement ("State")->addTextElement (data.toBase64Encoding());
}
struct Fx { std::unique_ptr<Face> face; String type; std::vector<float> at; std::vector<int> note; std::vector<float> from; };
Fx readFx (const String& type, const Xml* state)
{
    Fx f; f.type = type; f.face = Face::make (type); if (state != nullptr) if (auto* e = state->getChildByName ("Effect")) if (auto* tree = e->getFirstChildElement()) f.face->load (juce::ValueTree::fromXml (*tree));
    for (int i = 0; i < f.face->numKnobs(); ++i) { f.at.push_back (f.face->get (i)); f.note.push_back (state == nullptr ? f.face->defaultNote (i) : 0); f.from.push_back (f.at.back()); }
    if (state != nullptr) { StitchFx ids (type); for (auto* x : state->getChildWithTagNameIterator ("Knob")) for (int i = 0; i < ids.numKnobs(); ++i) if (auto* p = dynamic_cast<juce::HostedAudioProcessorParameter*> (&ids.knob (i)); p != nullptr && p->getParameterID() == x->getStringAttribute ("id")) { f.at[(size_t) i] = (float) x->getDoubleAttribute ("value", f.at[(size_t) i]); f.note[(size_t) i] = x->getIntAttribute ("note"); f.from[(size_t) i] = (float) x->getDoubleAttribute ("from", f.at[(size_t) i]); } }
    return f;
}
void writeFx (Xml& slot, Fx& f)
{
    for (int i = 0; i < (int) f.at.size(); ++i) f.face->set (i, f.at[(size_t) i]);
    StitchFx ids (f.type); Xml root ("TriadFx"); root.setAttribute ("version", 2); root.setAttribute ("type", f.type); root.setAttribute ("mode", f.face->mode());
    for (int i = 0; i < ids.numKnobs(); ++i) if (auto* p = dynamic_cast<juce::HostedAudioProcessorParameter*> (&ids.knob (i))) { auto* x = root.createNewChildElement ("Knob"); x->setAttribute ("id", p->getParameterID()); x->setAttribute ("value", (double) f.at[(size_t) i]); if (f.note[(size_t) i] > 0) { x->setAttribute ("note", f.note[(size_t) i]); x->setAttribute ("from", (double) f.from[(size_t) i]); } }
    if (auto x = f.face->save().createXml()) root.createNewChildElement ("Effect")->addChildElement (x.release());
    juce::MemoryBlock data; juce::AudioProcessor::copyXmlToBinary (root, data); putState (slot, data);
}
// Another mode: what stands beyond its room comes in.
void keepIn (Fx& f) { for (int i = 0; i < juce::jmin ((int) f.at.size(), f.face->numKnobs()); ++i) if (f.note[(size_t) i] == 0) { const auto room = roomFor (f.type, f.face->modes()[f.face->mode()], f.face->fixedName (i)); f.at[(size_t) i] = juce::jlimit (room.low, room.high, f.at[(size_t) i]); } }
bool changeMode (Work& w, Fx& f)
{
    const float k = w.c.strength (modes), wild = w.c.own ? juce::jmax (.35f, k) : k;
    if (const auto spaces = f.face->spaces(); spaces.size() > 1) { const int now = f.face->space(); const int next = w.r.nextInt (spaces.size()); if (next == now) return false; f.face->chooseSpace (next); return true; }
    // The Waveshaper (0.30.0): another of its ninety-six curves, of the same kind for the most part.
    if (const auto kinds = f.face->shapes(); ! kinds.empty())
    {
        const int now = f.face->shape(); int home = -1, first = 0; std::vector<int> starts; for (int g = 0; g < (int) kinds.size(); ++g) { starts.push_back (first); if (now >= first && now < first + kinds[(size_t) g].second.size()) home = g; first += kinds[(size_t) g].second.size(); }
        std::vector<float> weight; for (int g = 0; g < (int) kinds.size(); ++g) { const float off = (hardness (f.type, kinds[(size_t) g].first) - w.c.harsh) / (.25f + .35f * wild); weight.push_back ((std::exp (-off * off) + .04f * wild) * (home < 0 ? 1.0f : g == home ? 1.0f : .10f + .50f * wild * wild)); }
        const int g = pick (w, weight); if (g < 0 || kinds[(size_t) g].second.isEmpty()) return false; const int next = starts[(size_t) g] + w.r.nextInt (kinds[(size_t) g].second.size()); if (next == now) return false; const auto before = f.at; f.face->chooseShape (next);
        for (int i = 0; i < (int) f.at.size(); ++i) if (std::abs (f.face->get (i) - before[(size_t) i]) > 1.0e-4f && f.note[(size_t) i] == 0) f.at[(size_t) i] = f.face->get (i);
        keepIn (f); return true;
    }
    const auto names = f.face->modes(); if (names.size() < 2) return false; const int now = f.face->mode();
    if (f.type == "EQ" || f.type == "Utility") return false;   // (stereo, mid, side: another thing, not another sound of the same)
    int home = -1; const auto groups = f.face->modeGroups(); for (int g = 0; g < (int) groups.size(); ++g) for (int m : groups[(size_t) g].second) if (m == now) home = g;
    std::vector<float> weight ((size_t) names.size(), 0.0f); const float wide = .20f + .35f * wild;
    for (int m = 0; m < names.size(); ++m) { if (m == now || names[m] == "Drawn" || names[m].contains ("shelf") || names[m].startsWith ("Bell") || names[m] == "Add bass") continue; const float off = (hardness (f.type, names[m]) - w.c.harsh) / wide; float v = std::exp (-off * off) + .04f * wild; if (groups.size() > 1 && home >= 0) { bool same = false; for (int q : groups[(size_t) home].second) same = same || q == m; v *= same ? 1.0f : .02f + .30f * wild * wild; } weight[(size_t) m] = v; }
    const int next = pick (w, weight); if (next < 0) return false; const auto before = f.at; f.face->chooseMode (next);
    if (f.face->lanes() > 0) for (int lane = 0; lane < f.face->lanes(); ++lane) if (w.chance (.5f * wild)) f.face->chooseLane (lane, w.r.nextInt (juce::jmin (3, names.size())));
    for (int i = 0; i < (int) f.at.size(); ++i) if (std::abs (f.face->get (i) - before[(size_t) i]) > 1.0e-4f && f.note[(size_t) i] == 0) f.at[(size_t) i] = f.face->get (i);   // (some modes bring a knob along)
    keepIn (f); return true;
}
int moveKnobs (Work& w, Fx& f, float reach, bool atLeastOne)
{
    std::vector<int> can; for (int i = 0; i < f.face->numKnobs(); ++i) if (f.face->knobUsed (i) && ! f.face->knobToggle (i) && ruleFor (f.type, f.face->fixedName (i)).far > 0) { if (f.type == "EQ" && f.face->option (i / 3) == 0) continue; can.push_back (i); }
    if (can.empty()) return 0; const int sure = can[(size_t) w.r.nextInt ((int) can.size())]; int moved = 0; const float share = .45f + .55f * w.c.amount;
    for (int i : can)
    {
        if (! (atLeastOne && i == sure) && ! w.chance (share)) continue; const auto rule = ruleFor (f.type, f.face->fixedName (i)); auto& v = f.at[(size_t) i]; const float d = w.step (rule.lean) * rule.far * reach;
        if (const int note = f.note[(size_t) i]; note > 0)   // it stays on the beat, and straight, dotted or triplet
        {
            const float place = f.face->notePlace (i, note); int next = note; for (float far = 1; far < 5 && next == note; far += .5f) next = f.face->noteAt (i, juce::jlimit (0.0f, 1.0f, place + d * far), note); if (next == note) continue; f.note[(size_t) i] = next; ++moved; continue;
        }
        const auto room = roomFor (f.type, f.face->modes()[f.face->mode()], f.face->fixedName (i)); float to = juce::jlimit (juce::jmin (juce::jmax (rule.low, room.low), v), juce::jmax (juce::jmin (rule.high, room.high), v), v + d); if (const int steps = f.face->steps (i); steps > 1) to = std::round (to * (float) (steps - 1)) / (float) (steps - 1);
        if (std::abs (to - v) > .002f) { v = to; ++moved; }
    }
    return moved;
}
// ---- LFO shapes -------------------------------------------------------------------------------------------------------------------
mod::Shape otherShape (Work& w, const mod::Shape& was, float strength)
{
    // Weak: its own points move. Strong: another shape, softer or harder as SOFT TO HARSH says.
    if (w.any() > .25f + 1.2f * strength)
    {
        auto s = was; const float far = .10f + .40f * strength + .20f * w.c.amount; if (s.size() < 3) { s = mod::evaluate (s, .5f) > .5f ? mod::Shape { { 0, 1, 0 }, { .5f, 1 - far, 0 }, { 1, 1, 0 } } : mod::Shape { { 0, 0, 0 }, { .5f, far, 0 }, { 1, 0, 0 } }; return s; }
        for (size_t i = 0; i < s.size(); ++i) { if (i > 0 && s[i].x - s[i - 1].x < 1.0e-4f) continue; s[i].y = juce::jlimit (0.0f, 1.0f, s[i].y + w.both() * far); if (std::abs (s[i].curve) > .05f || w.chance (.4f * (1 - w.c.harsh))) s[i].curve = juce::jlimit (-8.0f, 8.0f, s[i].curve + w.both() * 4 * far); } mod::normalise (s); return s;
    }
    const float h = w.c.harsh; const std::vector<float> weights { .0f, .10f + 1.0f * h, .25f + .55f * h, .70f - .30f * h, .30f + .40f * h, .10f + .80f * h, 1.10f - .95f * h };   // basic, squares, steps, triangles, angles, hard + curve, soft
    const auto list = mod::presetsIn (juce::jmax (1, pick (w, weights))); return list.empty() ? was : mod::preset (list[(size_t) w.r.nextInt ((int) list.size())]);
}
int otherLength (Work& w, int now)
{
    static const auto order = [] { std::vector<int> v; for (int i = 0; i < (int) mod::lengths().size(); ++i) if (const double b = mod::lengthInBeats (i, 4.0); mod::lengths()[(size_t) i].column == 1 && b >= .5 && b <= 16 && std::abs (std::log2 (b) - std::round (std::log2 (b))) < 1.0e-6) v.push_back (i); std::sort (v.begin(), v.end(), [] (int a, int b) { return mod::lengthInBeats (a, 4.0) < mod::lengthInBeats (b, 4.0); }); return v; }();
    const auto it = std::find (order.begin(), order.end(), now); if (it == order.end()) return now; const int at = juce::jlimit (0, (int) order.size() - 1, (int) (it - order.begin()) + (w.chance (.5f + .3f * w.dir) ? -1 : 1)); return order[(size_t) at];
}
// ---- Another effect ---------------------------------------------------------------------------------------------------------------
String otherEffect (Work& w, const String& now, float wild, const std::set<String>& here)   // here: what its band has already, so there are not two of one kind
{
    std::vector<String> names; std::vector<float> weight; int home = -1, g = 0; for (const auto& group : StitchFx::groups()) { if (group.second.contains (now)) home = g; ++g; } g = 0;
    for (const auto& group : StitchFx::groups()) { for (const auto& n : group.second) { if (n == now || n == "Utility" || here.count (n) > 0) continue; const bool hard = group.first == "DISTORTION" || n == "Bode"; float v = n == "EQ" || n == "Compressor" || n == "Clipper" ? .25f : 1.0f; v *= hard ? .25f + 1.2f * w.c.harsh : 1.15f - .6f * w.c.harsh; if (home >= 0) v *= g == home ? 1.0f : .04f + .80f * wild * wild; names.push_back (n); weight.push_back (v); } ++g; }
    const int k = pick (w, weight); return k < 0 ? now : names[(size_t) k];
}
void putEffect (Work& w, Xml& slot, const String& type, float reach)
{
    while (auto* old = slot.getChildByName ("PLUGIN")) slot.removeChildElement (old, true); slot.addChildElement (StitchFx::makeDescription (type).createXml().release());
    auto f = readFx (type, nullptr); for (int i = 0; i < f.face->numKnobs(); ++i) if (const auto n = f.face->fixedName (i); ! f.face->knobTimed (i) && ((n == "Drive" && type != "Delay" && type != "Waveshaper") || (type == "Waveshaper" && n == "Amount"))) f.at[(size_t) i] = juce::jlimit (0.0f, 1.0f, .22f + .55f * w.c.harsh + .10f * w.both());
    changeMode (w, f); keepIn (f); moveKnobs (w, f, juce::jmax (.18f, reach), true); writeFx (slot, f);
}
void moveTriadTime (Work& w, Xml& slot)
{
    TriadTime t; auto* st = slot.getChildByName ("State"); juce::MemoryBlock data; if (st != nullptr && data.fromBase64Encoding (st->getAllSubText())) t.setStateInformation (data.getData(), (int) data.getSize());
    if (w.c.time) { const int e = TriadTime::timeEnvelope; t.setShape (e, t.getSlot (e), timePresets::shape (w.r.nextInt (timePresets::numPresets)), false); }
    if (w.c.volume) { const int e = TriadTime::volumeEnvelope; const auto list = mod::presetsIn (w.chance (.35f + .35f * w.c.harsh) ? 1 : w.chance (.5f) ? 0 : 6); auto s = mod::preset (list[(size_t) w.r.nextInt ((int) list.size())]); if (s.size() < 3) s = mod::duck (w.r.nextInt (12), 4); else if (const int d = mod::duckOf (s); d >= 0) s = mod::duck (d, 4); t.setShape (e, t.getSlot (e), s, false); }
    t.getStateInformation (data); putState (slot, data);
}
}
juce::String Choice::toText() const { int mask = 0; for (int i = 0; i < numParts; ++i) mask |= on[(size_t) i] ? 1 << i : 0; return String (amount, 3) + " " + String (harsh, 3) + " " + String (chaos, 3) + " " + String (own ? mask : -1) + " " + String ((int) time) + " " + String ((int) volume); }
Choice Choice::fromText (const String& text)
{
    Choice c; const auto t = juce::StringArray::fromTokens (text, " ", {}); if (t.size() < 6) return c; const auto unit = [&] (int i) { return juce::jlimit (0.0f, 1.0f, t[i].getFloatValue()); }; c.amount = unit (0); c.harsh = unit (1); c.chaos = unit (2); const int mask = t[3].getIntValue(); c.own = mask >= 0;
    for (int i = 0; i < numParts; ++i) c.on[(size_t) i] = c.own ? (mask & (1 << i)) != 0 : c.does (i); c.time = t[4].getIntValue() != 0; c.volume = t[5].getIntValue() != 0; return c;
}
float Choice::reach() const { const float a = juce::jlimit (0.0f, 1.0f, amount), full = a < .35f ? juce::jmap (a, 0.0f, .35f, .05f, .25f) : juce::jmap (a, .35f, 1.0f, .25f, .60f); return full * (.60f + .40f * strength (knobs)); }
float hardness (const String& type, const String& mode)
{
    static const std::map<String, float> of { { "Distortion/Soft Sat.", .05f }, { "Distortion/Tape Sat.", .15f }, { "Distortion/Tube", .25f }, { "Distortion/Soft Clip", .32f }, { "Distortion/Overdrive", .42f }, { "Distortion/Diode 1", .48f }, { "Distortion/Diode 2", .54f }, { "Distortion/Asym", .58f }, { "Distortion/Sine Shaper", .62f }, { "Distortion/Stomp Box", .68f }, { "Distortion/Hard Clip", .74f }, { "Distortion/Linear Fold", .80f }, { "Distortion/Sin Fold", .84f }, { "Distortion/Rectify", .90f }, { "Distortion/Downsample", .96f }, { "Distortion/Zero-Square", 1.0f },
        { "Saturation/Tape", .15f }, { "Saturation/Transformer", .45f }, { "Saturation/Tube", .75f }, { "Waveshaper/Chebyshev", .25f }, { "Waveshaper/Asymmetric", .45f }, { "Waveshaper/Sine fold", .65f }, { "Waveshaper/Quantize", .95f }, { "Clipper/Soft", .15f }, { "Clipper/Analog", .45f }, { "Clipper/Hard", .85f }, { "Compressor/Clean", .15f }, { "Compressor/Glue", .45f }, { "Compressor/Punchy", .80f }, { "Compressor/Smooth", .25f }, { "Compressor/Tube", .35f }, { "Compressor/Fast", .90f },
        { "Waveshaper/Soft", .10f }, { "Waveshaper/Basic", .30f }, { "Waveshaper/Uneven", .42f }, { "Waveshaper/Fold", .62f }, { "Waveshaper/Hard", .72f }, { "Waveshaper/Steps", .95f }, { "Delay/Stereo", .15f }, { "Delay/Ping-pong", .22f }, { "Delay/Tape", .35f }, { "Delay/Cloud", .40f }, { "Delay/Analog", .50f }, { "Delay/Reverse", .65f },
        { "Chorus/Classic", .20f }, { "Chorus/60 I", .25f }, { "Chorus/Wide", .30f }, { "Chorus/60 II", .35f }, { "Chorus/Vintage Classic", .35f }, { "Chorus/Vintage Wide", .45f }, { "Chorus/60 I+II", .50f }, { "Hyper / Dimension/Classic", .30f }, { "Hyper / Dimension/Vintage Classic", .38f }, { "Hyper / Dimension/Wide", .50f }, { "Hyper / Dimension/Vintage Wide", .58f },
        { "Multiband/Gentle", .05f }, { "Multiband/Clean", .30f }, { "Multiband/Glue", .45f }, { "Multiband/Punchy", .70f }, { "Multiband/OTT", .95f }, { "Reverb/Room", .20f }, { "Reverb/Hall", .40f }, { "Reverb/Plate", .60f }, { "Reverb/Space", .85f } };
    const auto it = of.find (type + "/" + mode); if (it != of.end()) return it->second; return type == "Filter" ? (mode.startsWith ("Comb") || mode.startsWith ("Flange") ? .85f : mode.startsWith ("Phaser") ? .65f : mode.contains ("24") || mode.startsWith ("Ladder") ? .55f : .35f) : .5f;
}
Result mutate (const Xml& original, const Choice& c, const std::function<bool (int)>& mayTouch, juce::Random& r)
{
    Work w { c, r, {}, 2.0f * juce::jlimit (0.0f, 1.0f, c.harsh) - 1.0f, {} }; w.out.state = std::make_unique<Xml> (original); auto& root = *w.out.state; const int count = juce::jlimit (1, triad::maxBands, root.getIntAttribute ("bands", 3)); const float reach = c.reach(), much = .45f + .55f * c.amount;
    auto* parameters = root.getChildByName ("Parameters"); const auto value = [&] (const String& id) -> Xml* { if (parameters != nullptr) for (auto* x : parameters->getChildIterator()) if (x->getStringAttribute ("id") == id) return x; return nullptr; };
    bool anything = false; std::vector<std::pair<int, Xml*>> chains; for (auto* node : root.getChildIterator()) { const int chain = node->hasTagName ("Band") ? node->getIntAttribute ("index", -1) : node->hasTagName ("Pre") ? TriadProcessor::preBand : node->hasTagName ("Post") ? TriadProcessor::postBand : -1; if (chain >= 0 && (chain < count || TriadProcessor::isExtraChain (chain)) && mayTouch (chain)) chains.push_back ({ chain, node }); }
    for (auto& [chain, node] : chains)
    {
        const auto typeOf = [] (const Xml& slot) { auto* d = slot.getChildByName ("PLUGIN"); juce::PluginDescription p; return d != nullptr && p.loadFromXml (*d) ? (p.fileOrIdentifier == TriadTime::identifier ? String ("Triad Time") : StitchFx::typeOf (p.fileOrIdentifier)) : String(); };
        std::vector<Xml*> filled; Xml* empty = nullptr; for (auto* s : node->getChildWithTagNameIterator ("Slot")) { if (s->getChildByName ("PLUGIN") != nullptr) filled.push_back (s); else if (empty == nullptr) empty = s; }
        std::set<int> replaced;   // slots whose knobs are other knobs now
        // 1. Other effects, and one more.
        if (c.does (effects))
        {
            std::set<String> here; for (auto* s : filled) here.insert (typeOf (*s));
            const float k = c.own ? juce::jmax (.35f, c.strength (effects)) : c.strength (effects);
            for (auto* s : filled) if (const auto type = typeOf (*s); type.isNotEmpty() && type != "Triad Time" && type != "Utility" && w.chance ((.12f + .50f * k) * (.6f + .4f * much))) { const auto next = otherEffect (w, type, k, here); if (next == type) continue; here.erase (type); here.insert (next); putEffect (w, *s, next, reach); replaced.insert (s->getIntAttribute ("id")); w.mark (chain, s->getIntAttribute ("index")); ++w.out.numEffects; }
            if (filled.size() < 6 && w.chance ((filled.empty() ? .10f : .20f) + .40f * k * much) && (! filled.empty() || ! TriadProcessor::isExtraChain (chain)))
            {
                if (empty == nullptr) { const int index = node->getIntAttribute ("slots", (int) filled.size()), id = node->getIntAttribute ("nextSlot", 1000); empty = node->createNewChildElement ("Slot"); empty->setAttribute ("index", index); empty->setAttribute ("id", id); empty->setAttribute ("enabled", true); node->setAttribute ("slots", index + 1); node->setAttribute ("nextSlot", id + 1); }
                empty->setAttribute ("mix", (double) (45.0f + 45.0f * w.any())); if (const auto next = otherEffect (w, {}, 1, here); next.isNotEmpty()) putEffect (w, *empty, next, reach); replaced.insert (empty->getIntAttribute ("id")); w.mark (chain, empty->getIntAttribute ("index")); ++w.out.numEffects;
            }
        }
        // 2. and 3. Modes, knobs, mixes.
        for (auto* s : filled)
        {
            const int id = s->getIntAttribute ("id"), index = s->getIntAttribute ("index"); if (replaced.count (id) > 0) continue; const auto type = typeOf (*s);
            if (type == "Triad Time") { if (c.time || c.volume) { moveTriadTime (w, *s); w.mark (chain, index); ++w.out.numShapes; } }
            else if (type.isNotEmpty())
            {
                const auto state = stateOf (*s); auto f = readFx (type, state.get()); bool changed = false; const float k = c.own ? juce::jmax (.35f, c.strength (modes)) : c.strength (modes);
                if (c.does (modes) && w.chance ((.20f + .70f * k) * (.6f + .4f * much)) && changeMode (w, f)) { changed = true; ++w.out.numModes; }
                // A knob that an LFO moves stands anywhere: what counts is where it moves from.
                std::vector<Xml*> moved; for (auto* route : node->getChildWithTagNameIterator ("Route")) if (route->getIntAttribute ("kind") == Kind::effectParameter && route->getIntAttribute ("slot") == id) if (const int i = route->getIntAttribute ("paramIndex", -1); i >= 0 && i < (int) f.at.size()) { f.at[(size_t) i] = juce::jlimit (0.0f, 1.0f, (float) route->getDoubleAttribute ("base", f.at[(size_t) i])); moved.push_back (route); }
                if (c.does (knobs)) if (const int n = moveKnobs (w, f, reach, true); n > 0) { changed = true; w.out.numKnobs += n; }
                for (auto* route : moved) route->setAttribute ("base", (double) f.at[(size_t) route->getIntAttribute ("paramIndex")]);
                if (changed) { writeFx (*s, f); w.mark (chain, index); }
            }
            if (c.does (knobs) && w.chance (.55f * much)) { const float was = (float) s->getDoubleAttribute ("mix", 100.0), to = juce::jlimit (juce::jmin (was, 20.0f), 100.0f, was + 100.0f * w.step (.5f) * reach * .7f); if (std::abs (to - was) > .5f) { s->setAttribute ("mix", (double) std::round (to)); w.mark (chain, index); ++w.out.numKnobs; } }
        }
        // Links to knobs that are not there any more.
        for (auto* route = node->getChildByName ("Route"); route != nullptr;) { auto* next = route->getNextElementWithTagName ("Route"); if (route->getIntAttribute ("kind") == Kind::effectParameter && replaced.count (route->getIntAttribute ("slot")) > 0) node->removeChildElement (route, true); route = next; }
        // 4. The LFOs that move something (not the ones that move the band's edges: the crossovers stay).
        std::map<int, std::vector<Xml*>> uses; std::set<int> edges; for (auto* route : node->getChildWithTagNameIterator ("Route")) { if (route->getIntAttribute ("kind") == Kind::bandEdges) edges.insert (route->getIntAttribute ("lfo")); if (! route->getBoolAttribute ("muted", true)) uses[route->getIntAttribute ("lfo")].push_back (route); }
        for (auto* l : node->getChildWithTagNameIterator ("Lfo"))
        {
            const int id = l->getIntAttribute ("id"); if (uses.count (id) == 0 || edges.count (id) > 0) continue; const float k = c.own ? juce::jmax (.35f, c.strength (shapes)) : c.strength (shapes); bool changed = false;
            if (c.does (shapes))
            {
                if (w.chance ((.55f + .45f * k) * (.7f + .3f * much))) { const auto was = mod::fromXml (l->getChildByName ("Shape")); if (auto* old = l->getChildByName ("Shape")) l->removeChildElement (old, true); l->addChildElement (mod::toXml (otherShape (w, was, k), "Shape").release()); l->setAttribute ("touched", true); changed = true; }
                if (w.chance ((.10f + .35f * k) * much)) if (const int was = l->getIntAttribute ("length", mod::defaultLength()), to = otherLength (w, was); to != was) { l->setAttribute ("length", to); changed = true; }
            }
            if (changed) ++w.out.numShapes;
            for (auto* route : uses[id])
            {
                if (c.does (knobs) && w.chance (.5f * much)) { const float was = (float) route->getDoubleAttribute ("amount", 1.0), to = juce::jlimit (juce::jmin (was, .10f), 1.0f, was + w.step (.4f) * reach); if (std::abs (to - was) > .005f) { route->setAttribute ("amount", (double) to); ++w.out.numKnobs; changed = true; } }
                if (changed) for (auto* s : node->getChildWithTagNameIterator ("Slot")) if (s->getIntAttribute ("id") == route->getIntAttribute ("slot") && route->getIntAttribute ("kind") != Kind::bandMix && route->getIntAttribute ("kind") != Kind::bandVolume && s->getChildByName ("PLUGIN") != nullptr) w.mark (chain, s->getIntAttribute ("index"));
            }
        }
        // 5. The band's own mix, and its volume: 3 dB at most.
        if (c.does (knobs) && ! TriadProcessor::isExtraChain (chain) && ! filled.empty())
        {
            if (auto* x = value (TriadProcessor::bandGainID (chain)); x != nullptr && w.chance (.6f * much)) { const double was = x->getDoubleAttribute ("value"), d = 3.0 * juce::jmin (1.0f, reach / .40f) * w.both(); x->setAttribute ("value", juce::jlimit (-60.0, juce::jmax (was, 6.0), std::round ((was + d) * 10.0) / 10.0)); }
            if (auto* x = value (TriadProcessor::bandMixID (chain)); x != nullptr && w.chance (.4f * much)) { const float was = (float) x->getDoubleAttribute ("value", 100.0); x->setAttribute ("value", (double) std::round (juce::jlimit (juce::jmin (was, 40.0f), 100.0f, was + 100.0f * w.step (.4f) * reach * .5f))); }
        }
        anything = anything || ! w.out.touched.empty();
    }
    juce::ignoreUnused (anything); std::sort (w.out.touched.begin(), w.out.touched.end(), [] (auto a, auto b) { const auto order = [] (int k) { return k == TriadProcessor::preBand ? -1 : k; }; return order (a.first) != order (b.first) ? order (a.first) < order (b.first) : a.second < b.second; });
    return std::move (w.out);
}
}
