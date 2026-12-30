#include "Mutation.h"
#include "Effects.h"
#include <map>
#include <set>
// V19: Triad's rules (Source/Mutation.cpp of its 0.30.0, Thomas's of 30 December), for the effects as they are here: no Chaos, no LFOs, never another effect. How a knob may move is said for its way round, 0 to 1
namespace ss::mutation
{
namespace
{
using juce::String;
struct Rule { float lean = 0, far = 1, low = 0, high = 1; };   // which way Soft to Harsh pulls it (-1..1), how much of the way it goes, where it has to stay
Rule ruleFor (const String& type, const String& knob)
{
    const auto is = [&] (const char* t) { return type == t; }; const auto k = [&] (const char* n) { return knob == n; };
    if (k ("MIX")) return is ("Distortion") || is ("Saturation") || is ("Waveshaper") ? Rule { .6f, .8f, .15f, 1 } : is ("Filter") || is ("Utility") || is ("Bode") ? Rule { .3f, .6f, .35f, 1 } : Rule { .5f, .7f, .06f, .78f };
    if (is ("Distortion")) return k ("DRIVE") ? Rule { 1 } : k ("TONE") ? Rule { .2f, .7f, .25f, 1 } : k ("STACK") ? Rule { .6f, .4f, 0, .5f } : Rule {};
    if (is ("Saturation")) return k ("DRIVE") ? Rule { 1 } : k ("FUZZ") ? Rule { .8f, .8f } : k ("STEREO") ? Rule { 0, .5f, .3f, .7f } : k ("COLOR") ? Rule { .2f, .7f, .2f, .8f } : Rule { .2f };
    if (is ("Waveshaper"))
    {
        if (k ("AMOUNT")) return { 1, 1, .1f, 1 }; if (k ("SYMMETRY")) return { 0, .5f, .25f, .75f }; if (k ("DRIVE")) return { .7f, .30f, .42f, .70f }; if (k ("THRESHOLD")) return { -.4f, .4f, .40f, .92f }; if (k ("DEPTH")) return { .5f, .8f, .05f, .90f }; if (k ("DAMP")) return { -.3f, .6f, 0, .80f };
        if (k ("LOWS") || k ("HIGHS")) return { 0, .4f, .25f, .75f }; if (k ("FREQUENCY")) return { 0, .35f, .20f, .85f }; if (k ("OUTPUT") || k ("CLIP")) return { 0, 0 }; return { 0, .8f, .05f, .95f };
    }
    if (is ("Clipper")) return k ("CEILING") ? Rule { -.6f, .3f, .60f, 1 } : k ("KNEE") ? Rule { -.7f } : Rule { .7f, .30f, 0, .45f };
    if (is ("Filter")) return k ("CUTOFF") ? Rule { .2f, .45f, .12f, .95f } : k ("RES") ? Rule { .7f, .8f, 0, .80f } : k ("DRIVE") ? Rule { .9f, .8f } : Rule {};
    if (is ("Compressor")) return k ("THRESH") ? Rule { -.6f, .5f, .30f, 1 } : k ("RATIO") ? Rule { .7f, .6f } : Rule { 0, .12f, 0, .30f };
    if (is ("Multiband")) return k ("DEPTH") ? Rule { .8f, .7f } : k ("IN") || k ("OUT") ? Rule { 0, .10f, .40f, .56f } : k ("HIGH") || k ("MID") || k ("LOW") ? Rule { 0, .20f, .38f, .60f } : k ("UPWARD") || k ("DOWNWARD") ? Rule { .4f, .5f, .15f, .85f } : k ("TIME") ? Rule { 0, .8f } : Rule { 0, 0 };
    if (k ("FEEDBACK")) return is ("Bode") ? Rule { .5f, .6f, 0, .70f } : Rule { .7f, .8f, .06f, .84f };
    if (is ("Hyper / Dimension")) return k ("HYPER MIX") || k ("DIMENSION MIX") || k ("DETUNE") ? Rule { .5f, .9f, .05f, .95f } : Rule { .1f };
    if (is ("Bode")) return k ("SHIFT") ? Rule { 0, .22f, .2f, .8f } : k ("DELAY") ? Rule { 0, .5f, 0, .8f } : Rule { .4f, .7f };
    if (is ("Delay")) return k ("TIME") ? Rule { 0, .4f, .1f, .9f } : k ("TONE") ? Rule { .2f, .7f, .2f, 1 } : k ("DRIVE") ? Rule { .9f, .7f, 0, .75f } : k ("SAMPLE RATE") ? Rule { -.6f, .5f, .35f, 1 } : k ("BITS") ? Rule { -.6f, .5f, .30f, 1 } : k ("NOISE") ? Rule { .3f, .5f, 0, .5f } : k ("PLACE") || k ("DIRT") || knob.startsWith ("HEAD") ? Rule { 0, 0 } : Rule { .1f, .9f };
    if (is ("Reverb")) return k ("FREEZE") ? Rule { 0, 0 } : k ("DECAY") ? Rule { .3f, .8f, .1f, .86f } : k ("PRE-DELAY") ? Rule { 0, .4f, 0, .5f } : k ("LOW CUT") ? Rule { 0, .5f, .1f, .62f } : k ("HIGH CUT") ? Rule { .2f, .6f, .35f, 1 } : Rule { 0, .9f };
    if (is ("Convolve")) return k ("GAIN") ? Rule { 0, .06f, .42f, .56f } : k ("ATTACK") ? Rule { 0, .3f, 0, .30f } : k ("PRE-DELAY") ? Rule { 0, .4f, 0, .40f } : k ("TONE") ? Rule { .2f, .6f } : Rule { .1f, .9f };
    if (is ("Utility")) return k ("GAIN") ? Rule { 0, .04f, .44f, .56f } : k ("WIDTH") ? Rule { .2f, .5f, .25f, .85f } : k ("PAN") ? Rule { 0, .12f, .4f, .6f } : k ("LOW PASS") ? Rule { 0, .35f, .6f, 1 } : k ("HIGH PASS") ? Rule { 0, .2f, 0, .18f } : k ("MONO BASS") ? Rule { 0, .6f, 0, .6f } : Rule { 0, 0 };
    if (k ("DEPTH") || k ("DETUNE")) return { .4f, .9f }; return {};
}
// How far a knob may go in this mode: beyond it the sound is gone or jumps up
struct Room { float low = 0, high = 1; };
Room roomFor (const String& type, const String& mode, const String& knob)
{
    const auto starts = [&] (std::initializer_list<const char*> l) { for (auto* t : l) if (mode.startsWith (t)) return true; return false; };
    if (type == "Distortion") { if (mode == "Rectify") return knob == "DRIVE" ? Room { 0, .55f } : knob == "MIX" ? Room { 0, .72f } : Room {}; return knob == "DRIVE" ? Room { 0, mode == "Zero-Square" ? .75f : .90f } : Room {}; }
    if (type == "Saturation") return knob == "DRIVE" ? Room { 0, .85f } : Room {}; if (type == "Clipper") return knob == "GAIN" ? Room { 0, .30f } : Room {}; if (type == "Waveshaper") return knob == "AMOUNT" ? Room { 0, .95f } : Room {};
    if (type == "Filter")
    {
        if (mode.contains ("shelf") || mode.startsWith ("Bell") || mode == "Add bass") return knob == "RES" ? Room { 0, .22f } : knob == "CUTOFF" ? Room { .15f, .85f } : Room {};   // (there Res is how much louder)
        const bool one = ! mode.contains ("+") && ! mode.contains (">"), plain = starts ({ "Low", "High", "Band", "Peak", "Notch", "Ladder" }); if (knob == "CUTOFF") return one && mode.startsWith ("High") ? Room { 0, .36f } : one && starts ({ "Low", "Ladder low" }) ? Room { .36f, 1 } : one && mode.startsWith ("Band") ? Room { .20f, .60f } : plain ? Room { .20f, .85f } : Room { .15f, .80f };
        if (knob == "RES") return plain ? Room { 0, .70f } : Room { 0, .34f }; if (knob == "MIX") return plain ? Room {} : Room { 0, .70f }; if (knob == "DRIVE") return Room { 0, .55f };
    }
    return {};
}
struct Work
{
    const Choice& c; juce::Random& r; double bpm; float dir, reach, much; Result out {};
    float any() { return r.nextFloat(); } float both() { return 2.0f * r.nextFloat() - 1.0f; } bool chance (float p) { return r.nextFloat() < p; }
    float step (float lean) { const float v = both(), s = v < 0 ? -1.0f : 1.0f; return juce::jlimit (-1.0f, 1.0f, .80f * s * (.30f + .70f * std::abs (v)) + .80f * lean * dir); }   // never tiny, and it leans the way Soft to Harsh says
};
int pick (Work& w, const std::vector<float>& weights)
{
    float all = 0; for (float v : weights) all += v; if (all <= 0) return -1; float at = w.any() * all; for (int i = 0; i < (int) weights.size(); ++i) { at -= weights[(size_t) i]; if (at <= 0) return i; } return (int) weights.size() - 1;
}
void keepIn (Effect& e) { for (int i = 0; i < (int) e.params.size(); ++i) { auto& q = e.params[(size_t) i]; if (q.note > 0 || q.toggle) continue; const auto room = roomFor (e.type, e.typeWord(), q.name); const float n = q.normalised(); if (n < room.low - 1.0e-4f || n > room.high + 1.0e-4f) q.setNormalised (juce::jlimit (room.low, room.high, n)); } }
bool changeMode (Work& w, Effect& e)
{
    if (e.type == "EQ" || e.type == "Utility" || e.isSplitter()) return false;   // (stereo, mid, side: another thing, not another sound of the same)
    const float wide = .20f + .15f * w.c.amount; const auto fits = [&] (const String& mode) { const float off = (hardness (e.type, mode) - w.c.harsh) / wide; return std::exp (-off * off) + .02f; };
    if (auto* c = dynamic_cast<ConvolveEffect*> (&e)) { if (c->hasOwn()) return false; if (w.chance (.5f)) { const auto was = c->soundName(); c->step (w.chance (.5f) ? 1 : -1); return c->soundName() != was; } }   // (one's own file stays; half the time another sound of the same type)
    if (auto* s = dynamic_cast<WaveshaperEffect*> (&e)) if (s->mode == WaveshaperEffect::drawn) { if (! s->named()) return false; const auto names = WaveshaperEffect::curveNames(); std::vector<float> weight; for (int i = 0; i < names.size(); ++i) weight.push_back (i == s->kind ? 0.0f : fits (names[i])); const int next = pick (w, weight); if (next < 0) return false; s->setCurve (next); return true; }   // (a drawn curve is one's own)
    if (e.modes.size() < 2) return false; const int now = e.mode; int home = -1; const auto groups = e.modeGroups(); for (int g = 0; g < (int) groups.size(); ++g) if (now >= groups[(size_t) g].second.first && now < groups[(size_t) g].second.first + groups[(size_t) g].second.second) home = g;
    std::vector<float> weight ((size_t) e.modes.size(), 0.0f); for (int m = 0; m < e.modes.size(); ++m) { const auto& n = e.modes[m]; if (m == now || n == "Drawn" || n.contains ("shelf") || n.startsWith ("Bell") || n == "Add bass" || n == "Diffuser") continue; float v = fits (n); if (e.type == "Filter" && home <= 0 && n.startsWith ("High") && ! e.modes[now].startsWith ("High")) v *= .05f; if (home >= 0 && ! (m >= groups[(size_t) home].second.first && m < groups[(size_t) home].second.first + groups[(size_t) home].second.second)) v *= .05f; weight[(size_t) m] = v; }
    const int next = pick (w, weight); if (next < 0) return false; e.typeChosen (next); keepIn (e); return e.mode != now;
}
bool canMove (const Effect& e, int i) { const auto& q = e.params[(size_t) i]; return e.knobUsed (i) && ! e.knobQuiet (i) && ! q.toggle && ! q.hidden && ruleFor (e.type, q.name).far > 0; }
bool moveOne (Work& w, Effect& e, int i)
{
    auto& q = e.params[(size_t) i]; const auto rule = ruleFor (e.type, q.name);
    if (q.timed && q.note > 0)   // it stays on the beat, and straight, dotted or triplet
    {
        const int place = Param::placeOf (q.note), kind = place % 3, was = place / 3, far = w.chance (w.reach) ? 2 : 1, to = juce::jlimit (juce::jmin (1, was), juce::jmax (5, was), was + (w.chance (.5f) ? far : -far)); if (to == was) return false; q.note = Param::noteInOrder (3 * to + kind); q.followTempo (w.bpm); return true;
    }
    const auto room = roomFor (e.type, e.typeWord(), q.name); const float v = q.normalised(), before = q.value; float far = rule.far * w.reach; if (q.steps > 0) far = juce::jmax (far, 1.3f / (float) q.steps); const float d = w.step (rule.lean) * far;
    float to = juce::jlimit (juce::jmin (juce::jmax (rule.low, room.low), v), juce::jmax (juce::jmin (rule.high, room.high), v), v + d); if (std::abs (to - v) < .004f) to = juce::jlimit (juce::jmin (juce::jmax (rule.low, room.low), v), juce::jmax (juce::jmin (rule.high, room.high), v), v - d); if (std::abs (to - v) < .004f) return false; q.setNormalised (to); if (e.type == "Distortion" && q.name == "STACK") q.value = std::round (q.value); return ! juce::approximatelyEqual (q.value, before);
}
int moveBands (Work& w, EqEffect& e)
{
    int moved = 0; std::vector<int> on; for (int i = 0; i < 8; ++i) if (e.bands[(size_t) i].on) on.push_back (i); if (on.empty()) return 0; const int sure = on[(size_t) w.r.nextInt ((int) on.size())];
    for (int i : on) { if (i != sure && ! w.chance (w.much)) continue; auto& b = e.bands[(size_t) i]; const bool cut = b.type == EqBand::lowCut || b.type == EqBand::highCut, bends = b.type == EqBand::bell || b.type == EqBand::lowShelf || b.type == EqBand::highShelf; const float was = b.freq; const float up = b.type == EqBand::lowCut ? juce::jmax (90.0f, was) : 18000.0f, down_ = b.type == EqBand::highCut ? juce::jmin (3500.0f, was) : 20.0f; b.freq = juce::jlimit (down_, up, was * std::pow (2.0f, w.step (0) * w.reach * (cut ? 1.2f : 2.0f))); if (bends) b.gain = juce::jlimit (juce::jmin (-9.0f, b.gain), juce::jmax (9.0f, b.gain), b.gain + w.step (b.type == EqBand::highShelf ? .4f : 0.0f) * w.reach * 12.0f); ++moved; }
    return moved;
}
int moveKnobs (Work& w, Effect& e)
{
    if (auto* q = dynamic_cast<EqEffect*> (&e)) return moveBands (w, *q); std::vector<int> can; for (int i = 0; i < (int) e.params.size(); ++i) if (canMove (e, i)) can.push_back (i); if (can.empty()) return 0; for (int i = (int) can.size() - 1; i > 0; --i) std::swap (can[(size_t) i], can[(size_t) w.r.nextInt (i + 1)]);
    int moved = 0; for (size_t i = 0; i < can.size(); ++i) if ((moved == 0 || w.chance (w.much)) && moveOne (w, e, can[i])) ++moved; return moved;
}
bool one (Work& w, Effect& e)   // true: it is not what it was
{
    if (! e.on) return false; if (auto* s = dynamic_cast<SplitterEffect*> (&e)) { bool any = false; for (int b = 0; b < s->numBands(); ++b) for (auto& x : s->bandChains[(size_t) b].effects) any = one (w, *x) || any; return any; }   // (where it splits stays)
    bool changed = false; if (w.c.modes && w.chance (.25f + .55f * w.much) && changeMode (w, e)) { ++w.out.modes; changed = true; } if (w.c.knobs) if (const int n = moveKnobs (w, e); n > 0) { w.out.knobs += n; changed = true; } return changed;
}
// Another type can be louder or quieter by nature: an output knob in the chain gives that back (never more than 9 dB)
bool level (Chain& c, const Chain& original, float db)
{
    static const std::map<String, String> trims { { "Compressor", "GAIN" }, { "Multiband", "OUT" }, { "Convolve", "GAIN" }, { "Utility", "GAIN" } };
    for (int i = (int) c.effects.size(); --i >= 0;) { auto& e = *c.effects[(size_t) i]; const auto t = trims.find (e.type); if (! e.on || t == trims.end()) continue; for (size_t k = 0; k < e.params.size(); ++k) if (auto& q = e.params[k]; q.name == t->second) { const float was = original.effects[(size_t) i]->params[k].value, to = juce::jlimit (juce::jmax (q.min, was - 9.0f), juce::jmin (q.max, was + 9.0f), q.value + db); if (std::abs (to - q.value) < .1f) return false; q.value = to; return true; } } return false;
}
double heard (const Chain& c, const juce::AudioBuffer<float>& probe, double sr, float& top) { auto b = probe; c.process (b, sr); top = b.getMagnitude (0, b.getNumSamples()); for (int ch = 0; ch < b.getNumChannels(); ++ch) for (int i = 0; i < b.getNumSamples(); i += 5) if (! std::isfinite (b.getSample (ch, i))) return 1000.0; return loudness (b, sr); }
}
float hardness (const String& type, const String& mode)
{
    static const std::map<String, float> of { { "Distortion/Soft Sat.", .05f }, { "Distortion/Tape Sat.", .15f }, { "Distortion/Tube", .25f }, { "Distortion/Soft Clip", .32f }, { "Distortion/Overdrive", .42f }, { "Distortion/Diode 1", .48f }, { "Distortion/Diode 2", .54f }, { "Distortion/Asym", .58f }, { "Distortion/Sine Shaper", .62f }, { "Distortion/Stomp Box", .68f }, { "Distortion/Hard Clip", .74f }, { "Distortion/Linear Fold", .80f }, { "Distortion/Sin Fold", .84f }, { "Distortion/Rectify", .90f }, { "Distortion/Downsample", .96f }, { "Distortion/Zero-Square", 1.0f },
        { "Saturation/Tape", .15f }, { "Saturation/Transformer", .45f }, { "Saturation/Tube", .75f }, { "Waveshaper/Chebyshev", .25f }, { "Waveshaper/Asymmetric", .45f }, { "Waveshaper/Sine fold", .65f }, { "Waveshaper/Quantize", .95f }, { "Waveshaper/Soft Sine", .10f }, { "Waveshaper/Analog Clip", .20f }, { "Waveshaper/Bass Shaper", .35f }, { "Waveshaper/Medium Curve", .45f }, { "Waveshaper/Waveshaper", .55f }, { "Waveshaper/Hard Curve", .70f }, { "Waveshaper/Sinoid Fold", .82f }, { "Waveshaper/Digital Clip", .92f },
        { "Clipper/Soft", .15f }, { "Clipper/Analog", .45f }, { "Clipper/Hard", .85f }, { "Compressor/Clean", .15f }, { "Compressor/Smooth", .10f }, { "Compressor/Tube", .35f }, { "Compressor/Glue", .45f }, { "Compressor/Fast", .65f }, { "Compressor/Punchy", .80f }, { "Delay/Stereo", .15f }, { "Delay/Ping-pong", .25f }, { "Delay/Analog", .35f }, { "Delay/Tape", .45f }, { "Delay/Cloud", .60f }, { "Delay/Reverse", .75f },
        { "Multiband/Gentle", .05f }, { "Multiband/Clean", .30f }, { "Multiband/Glue", .45f }, { "Multiband/Punchy", .70f }, { "Multiband/OTT", .95f }, { "Reverb/Room", .20f }, { "Reverb/Hall", .40f }, { "Reverb/Plate", .60f }, { "Reverb/Space", .85f }, { "Convolve/Room", .15f }, { "Convolve/Plate", .30f }, { "Convolve/Spring", .45f }, { "Convolve/Cabs", .55f }, { "Convolve/Metal", .75f }, { "Convolve/Weird", .95f } };
    const auto it = of.find (type + "/" + mode); if (it != of.end()) return it->second;
    if (type == "Filter") return mode.startsWith ("Dirty") || mode.startsWith ("Scream") || mode.startsWith ("Buzzy") || mode.startsWith ("Ring") || mode.startsWith ("Sample") ? .95f : mode.startsWith ("Acid") || mode.startsWith ("Squelchy") || mode.startsWith ("Diode") ? .75f : mode.startsWith ("Comb") || mode.startsWith ("Flange") ? .85f : mode.startsWith ("Phaser") ? .65f : mode.contains ("24") || mode.startsWith ("Ladder") ? .55f : .35f; return .5f;
}
Result mutate (Chain& chain, int whose, const Choice& c, juce::Random& r, double bpm, const juce::AudioBuffer<float>& probe, double sr)
{
    const float a = juce::jlimit (0.0f, 1.0f, c.amount), reach = a < .35f ? juce::jmap (a, 0.0f, .35f, .05f, .25f) : juce::jmap (a, .35f, 1.0f, .25f, .60f); const Chain original (chain); Result best; if (! (c.knobs || c.modes) || chain.effects.empty()) return best; const bool listens = probe.getNumSamples() > 100; float top = 0; const double was = listens ? heard (original, probe, sr, top) : 0.0; const double may = 2.0 + 2.0 * a; double nearest = 1.0e9; Chain kept (original); const bool silent = was < -60.0;
    const double began = juce::Time::getMillisecondCounterHiRes(); const auto spent = [began] { return juce::Time::getMillisecondCounterHiRes() - began; }; for (int go = 0; go < 7; ++go)   // the later ones go less far, so there always is one
    {
        Choice how (c); if (go > 4 && c.knobs) how.modes = false; Chain next (original); Work w { how, r, bpm, 2.0f * juce::jlimit (0.0f, 1.0f, c.harsh) - 1.0f, reach * (go < 4 ? 1.0f : go < 5 ? .5f : go < 6 ? .3f : .12f), .45f + .55f * a }; for (int i = 0; i < (int) next.effects.size(); ++i) if (one (w, *next.effects[(size_t) i])) w.out.touched.push_back ({ whose, i });
        if (w.out.touched.empty()) { if (go < 3) continue; if (c.modes && ! c.knobs) for (int i = 0; i < (int) next.effects.size() && w.out.touched.empty(); ++i) if (next.effects[(size_t) i]->on && changeMode (w, *next.effects[(size_t) i])) { ++w.out.modes; w.out.touched.push_back ({ whose, i }); } if (w.out.touched.empty()) break; }   // (only modes, and none of them came up: one does)
        double now = listens && ! silent ? heard (next, probe, sr, top) : was; if (now < 900.0 && now > -60.0 && std::abs (now - was) > 1.0 && level (next, original, (float) (was - now))) now = heard (next, probe, sr, top); const double off = now > 900.0 ? 1.0e8 : std::abs (now - was); if (off < nearest) { nearest = off; kept = next; best = w.out; } if (off <= may || (nearest <= 6.0 && spent() > 220.0)) break; if (spent() > 160.0) go = juce::jmax (go, 3);   // (heavy effects on a slow computer: sooner a small step)
    }
    if (nearest > 8.0 && nearest < 1.0e9) { return {}; } if (! best.touched.empty()) chain = kept; return best;   // (nothing came near it: it stays as it is)
}
}
