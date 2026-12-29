#include "Presets.h"
#include <algorithm>

namespace ss::presets
{
namespace
{
// one effect: its name, its type, its knobs (the others stay as they come); a splitter's bands; the EQ's bands; a Convolve's space
struct Band { EqBand::Type type; float hz, db, q; };
struct Fx
{
    const char* name; const char* type = nullptr; std::vector<std::pair<const char*, float>> set {}; std::vector<Band> eq {}; std::vector<std::vector<Fx>> bands {}; const char* space = nullptr; int note = 0;   // note: a time that follows the tempo (Param's note values)
};
struct Made { const char* folder; const char* name; std::vector<Fx> all, a {}, b {}; };   // on the whole sound; on Sound A only; on Sound B only
constexpr auto cut = EqBand::lowCut, low = EqBand::lowShelf, bell = EqBand::bell, high = EqBand::highShelf, off = EqBand::highCut;
const int eighth = Param::noteFrom (3, 0), sixteenth = Param::noteFrom (4, 0), dotted = Param::noteFrom (3, 1), quarter = Param::noteFrom (2, 0);
const std::vector<Made>& made()
{
    static const std::vector<Made> m {
        // ---- Percussion ----
        { "Percussion", "Tight Snap", { { "Distortion", "Diode 1", { { "DRIVE", .28f }, { "MIX", .45f } } }, { "Compressor", "Punchy", { { "THRESH", -20 }, { "RATIO", 4 }, { "GAIN", 6 } } }, { "EQ", nullptr, {}, { { cut, 60, 0, .71f }, { bell, 210, 1.5f, 1 }, { bell, 3200, 2.5f, .9f }, { high, 9000, 2, .71f } } }, { "Clipper", "Soft", { { "GAIN", 0 } } } } },
        { "Percussion", "Wood Room", { { "Saturation", "Tube", { { "DRIVE", .32f }, { "MIX", .7f } } }, { "Convolve", "Room", { { "MIX", .24f }, { "SIZE", .42f }, { "DAMP", .2f } }, {}, {}, "Wood Room" } } },
        { "Percussion", "Crushed Hat", { { "Distortion", "Downsample", { { "DRIVE", .34f }, { "MIX", .6f } } }, { "Filter", "High 12", { { "CUTOFF", 420 }, { "RES", .12f }, { "DRIVE", .15f } } } } },
        { "Percussion", "Wide Clap", { { "Hyper / Dimension", "Wide", { { "DETUNE", .25f }, { "RATE", .8f }, { "UNISON", 5 }, { "HYPER MIX", .45f }, { "SIZE", .45f }, { "DIMENSION MIX", .35f } } }, { "Reverb", "Plate", { { "SIZE", .32f }, { "DECAY", .30f }, { "MIX", .22f }, { "LOW CUT", 260 } } } } },
        { "Percussion", "Rim in a Can", { { "Convolve", "Metal", { { "MIX", .34f }, { "SIZE", .3f }, { "DECAY", .28f } }, {}, {}, "Oil Drum" }, { "Filter", "Peak 12", { { "CUTOFF", 1500 }, { "RES", .3f }, { "DRIVE", 0 }, { "MIX", .35f } } }, { "Clipper", "Soft", { { "GAIN", 0 } } } } },
        { "Percussion", "Dusty Perc", { { "Saturation", "Tape", { { "DRIVE", .5f }, { "WARMTH", .7f }, { "FUZZ", .12f } } }, { "EQ", nullptr, {}, { { cut, 70, 0, .71f }, { bell, 600, 1.5f, 1 }, { off, 9500, 0, .71f } } }, { "Delay", "Ping-pong", { { "FEEDBACK", .22f }, { "MIX", .14f } }, {}, {}, nullptr, sixteenth } } },
        { "Percussion", "Long Shaker", { { "Delay", "Ping-pong", { { "FEEDBACK", .38f }, { "MIX", .24f } }, {}, {}, nullptr, sixteenth }, { "Reverb", "Room", { { "SIZE", .4f }, { "DECAY", .35f }, { "MIX", .2f }, { "LOW CUT", 300 } } } } },
        // ---- Kick ----
        { "Kick", "Soft Punch", { { "Saturation", "Tape", { { "DRIVE", .34f }, { "WARMTH", .6f } } }, { "Compressor", "Punchy", { { "THRESH", -16 }, { "RATIO", 3 }, { "GAIN", 2 } } } } },
        { "Kick", "Hard Knock", { { "Distortion", "Hard Clip", { { "DRIVE", .26f }, { "MIX", .4f } } }, { "Clipper", "Analog", { { "GAIN", 0 }, { "CEILING", -1 } } }, { "EQ", nullptr, {}, { { cut, 28, 0, .71f }, { bell, 62, 2, 1 }, { bell, 300, -3, 1.2f }, { bell, 3400, 2.5f, 1 } } } } },
        { "Kick", "Click Forward", {}, { { "EQ", nullptr, {}, { { cut, 40, 0, .71f }, { bell, 2600, 4, .9f }, { high, 7000, 3, .71f } } }, { "Distortion", "Asym", { { "DRIVE", .3f }, { "MIX", .4f } } } } },
        { "Kick", "Round Low", { { "Saturation", "Transformer", { { "DRIVE", .4f }, { "COLOR", -.35f } } }, { "Filter", "Low pass", { { "CUTOFF", 5200 }, { "RES", .05f }, { "DRIVE", .1f } } } } },
        { "Kick", "Broken Drum", { { "Waveshaper", "Sine fold", { { "AMOUNT", .45f }, { "MIX", .4f } } }, { "Clipper", "Hard", { { "GAIN", 2 }, { "CEILING", -1.5f } } } } },
        { "Kick", "Big Room", { { "Compressor", "Glue", { { "THRESH", -18 }, { "RATIO", 3 }, { "GAIN", 2 } } }, { "Reverb", "Hall", { { "SIZE", .55f }, { "DECAY", .42f }, { "MIX", .18f }, { "LOW CUT", 220 }, { "PRE-DELAY", 18 } } } } },
        // ---- 808 and Bass ----
        { "808 and Bass", "Warm 808", { { "Saturation", "Tape", { { "DRIVE", .52f }, { "WARMTH", .75f }, { "MIX", .85f } } }, { "EQ", nullptr, {}, { { cut, 24, 0, .71f }, { low, 70, 1.5f, .71f }, { bell, 260, -2, 1 }, { bell, 900, 2, .8f } } } } },
        { "808 and Bass", "Speaker Break", { { "Distortion", "Overdrive", { { "DRIVE", .42f }, { "MIX", .45f } } }, { "Convolve", "Cabs", { { "MIX", .45f }, { "GAIN", -5 } }, {}, {}, "Bass Cabinet" }, { "Clipper", "Soft", { { "GAIN", 0 } } } } },
        { "808 and Bass", "Growl Low", { { "Splitter L/H", nullptr, { { "SPLIT", 120 } }, {}, { {}, { { "Distortion", "Sin Fold", { { "DRIVE", .42f }, { "MIX", .7f } } }, { "Bode", "Stereo spread", { { "SHIFT", 6 }, { "SPREAD", .3f }, { "MIX", .35f } } } } } }, { "Clipper", "Soft", { { "GAIN", 1 } } } } },
        { "808 and Bass", "Clean Sub, Dirty Top", { { "Splitter L/H", nullptr, { { "SPLIT", 150 } }, {}, { { { "Utility", "Mono" } }, { { "Distortion", "Tube", { { "DRIVE", .7f }, { "MIX", .85f } } } } } } } },
        { "808 and Bass", "Slow Swell", { { "Filter", "Ladder low 24", { { "CUTOFF", 900 }, { "RES", .25f }, { "DRIVE", .3f } } }, { "Phaser", "8-stage", { { "RATE", .12f }, { "FEEDBACK", .4f }, { "MIX", .3f } } } } },
        { "808 and Bass", "Rubber", { { "Flanger", "Classic", { { "RATE", .1f }, { "FEEDBACK", .55f }, { "MIX", .24f } } }, { "Compressor", "Punchy", { { "THRESH", -22 }, { "RATIO", 4 }, { "GAIN", 9 } } }, { "Clipper", "Soft", { { "GAIN", 0 } } } } },
        // ---- Synth ----
        { "Synth", "Glass Pluck", { { "Delay", "Ping-pong", { { "FEEDBACK", .4f }, { "MIX", .26f } }, {}, {}, nullptr, eighth }, { "Reverb", "Plate", { { "SIZE", .6f }, { "DECAY", .55f }, { "MIX", .3f }, { "HIGH CUT", 14000 } } } } },
        { "Synth", "Night Pad", { { "Chorus", "Wide", { { "RATE", .28f }, { "DEPTH", .5f }, { "MIX", .45f } } }, { "Reverb", "Hall", { { "SIZE", .75f }, { "DECAY", .7f }, { "MIX", .42f } } }, { "Filter", "Low pass", { { "CUTOFF", 3800 }, { "RES", .1f }, { "DRIVE", 0 } } } } },
        { "Synth", "Wide Keys", { { "Hyper / Dimension", "Wide", { { "DETUNE", .3f }, { "RATE", .5f }, { "UNISON", 4 }, { "HYPER MIX", .4f }, { "SIZE", .5f }, { "DIMENSION MIX", .3f } } }, { "Chorus", "Classic", { { "RATE", .6f }, { "DEPTH", .3f }, { "MIX", .16f } } } } },
        { "Synth", "Cold Lead", { { "Distortion", "Soft Clip", { { "DRIVE", .4f }, { "MIX", .6f } } }, { "Flanger", "Through-zero", { { "RATE", .15f }, { "MIX", .25f } } }, { "Delay", "Stereo", { { "FEEDBACK", .35f }, { "MIX", .25f } }, {}, {}, nullptr, dotted } } },
        { "Synth", "Slow Swirl", { { "Phaser", "8-stage", { { "RATE", .15f }, { "FEEDBACK", .5f }, { "MIX", .5f } } }, { "Reverb", "Space", { { "SIZE", .6f }, { "MIX", .3f } } } } },
        { "Synth", "Far Bells", { { "Bode", "Stereo spread", { { "SHIFT", 45 }, { "SPREAD", .6f }, { "MIX", .3f } } }, { "Convolve", "Metal", { { "MIX", .32f }, { "SIZE", .6f } }, {}, {}, "Church Bell" } } },
        // ---- Synth Colour ----
        { "Synth Colour", "Tape Colour", { { "Saturation", "Tape", { { "DRIVE", .5f }, { "WARMTH", .55f }, { "STEREO", 2 } } }, { "Chorus", "Classic", { { "RATE", .35f }, { "DEPTH", .22f }, { "MIX", .18f } } } } },
        { "Synth Colour", "Old Chorus", { { "Chorus", "Classic", { { "RATE", .5f }, { "DEPTH", .6f }, { "MIX", .32f } } }, { "Saturation", "Transformer", { { "DRIVE", .3f } } } } },
        { "Synth Colour", "Silver Comb", { { "Flanger", "Classic", { { "RATE", .06f }, { "FEEDBACK", .72f }, { "MIX", .35f } } }, { "Convolve", "Plate", { { "MIX", .22f } }, {}, {}, "Silver Plate" } } },
        { "Synth Colour", "Bent Down", { { "Bode", "Shift", { { "SHIFT", -28 }, { "MIX", .45f } } }, { "Filter", "Low pass", { { "CUTOFF", 4200 }, { "RES", .2f }, { "DRIVE", .15f } } } } },
        { "Synth Colour", "Vowels", { { "Filter", "Formant 1", { { "CUTOFF", 700 }, { "RES", .4f }, { "MIX", .5f } } }, { "Phaser", "4-stage", { { "RATE", .2f }, { "MIX", .2f } } } } },
        { "Synth Colour", "Sharp Fold", { { "Distortion", "Linear Fold", { { "DRIVE", .42f }, { "MIX", .55f } } }, { "EQ", nullptr, {}, { { cut, 50, 0, .71f }, { bell, 420, -2, 1 }, { high, 6500, 2, .71f } } } } },
        // ---- Space ----
        { "Space", "Small Pool", { { "Convolve", "Room", { { "MIX", .32f } }, {}, {}, "Quiet Pool" } } },
        { "Space", "Cathedral", { { "Reverb", "Hall", { { "SIZE", .95f }, { "DECAY", .85f }, { "MIX", .4f }, { "PRE-DELAY", 30 } } }, { "EQ", nullptr, {}, { { cut, 30, 0, .71f }, { bell, 350, -2, 1 }, { high, 8000, -1.5f, .71f } } } } },
        { "Space", "Metal Hall", { { "Convolve", "Metal", { { "MIX", .22f }, { "SIZE", .55f } }, {}, {}, "Gong" }, { "Reverb", "Hall", { { "SIZE", .7f }, { "DECAY", .6f }, { "MIX", .26f } } } } },
        { "Space", "Star Field", { { "Reverb", "Space", { { "SIZE", .8f }, { "MIX", .45f } } }, { "Chorus", "Wide", { { "RATE", .2f }, { "DEPTH", .4f }, { "MIX", .3f } } } } },
        { "Space", "Echo Steps", { { "Delay", "Ping-pong", { { "FEEDBACK", .55f }, { "MIX", .34f } }, {}, {}, nullptr, eighth }, { "Filter", "Low pass", { { "CUTOFF", 6000 }, { "RES", .1f }, { "DRIVE", 0 } } } } },
        { "Space", "Dub Tank", { { "Convolve", "Spring", { { "MIX", .3f } }, {}, {}, "Dub Tank" }, { "Delay", "Stereo", { { "FEEDBACK", .5f }, { "MIX", .26f } }, {}, {}, nullptr, dotted } } },
        // ---- Lo-fi ----
        { "Lo-fi", "Telephone", { { "Convolve", "Cabs", { { "MIX", .8f } }, {}, {}, "Telephone" }, { "Distortion", "Stomp Box", { { "DRIVE", .3f }, { "MIX", .35f } } } } },
        { "Lo-fi", "Worn Tape", { { "Saturation", "Tape", { { "DRIVE", .6f }, { "WARMTH", .8f }, { "FUZZ", .1f }, { "MIX", .7f } } }, { "Flanger", "Classic", { { "RATE", .3f }, { "FEEDBACK", .1f }, { "MIX", .14f } } }, { "EQ", nullptr, {}, { { cut, 28, 0, .71f }, { off, 8000, 0, .71f } } } } },
        { "Lo-fi", "Eight Bit", { { "Distortion", "Downsample", { { "DRIVE", .78f }, { "MIX", .8f } } }, { "Waveshaper", "Quantize", { { "AMOUNT", .5f }, { "MIX", .4f } } }, { "Clipper", "Hard", { { "GAIN", 0 } } } } },
        { "Lo-fi", "Attic Radio", { { "Convolve", "Cabs", { { "MIX", .75f } }, {}, {}, "Old Radio" }, { "Saturation", "Tube", { { "DRIVE", .45f }, { "FUZZ", .15f } } }, { "Reverb", "Room", { { "SIZE", .3f }, { "MIX", .16f } } } } },
        { "Lo-fi", "Needle and Dust", { { "Convolve", "Weird", { { "MIX", .3f } }, {}, {}, "Needle and Dust" }, { "Saturation", "Tape", { { "DRIVE", .4f }, { "WARMTH", .7f } } } } } };
    return m;
}
std::unique_ptr<Effect> build (const Fx& f)
{
    auto e = createEffect (f.name); if (e == nullptr) { jassertfalse; return nullptr; }
    if (f.type != nullptr) { const int m = e->modes.indexOf (f.type); jassert (m >= 0); if (m >= 0) e->typeChosen (m); }
    if (auto* c = dynamic_cast<ConvolveEffect*> (e.get()); c != nullptr && f.space != nullptr) for (int k = 0; k < 8; ++k) { c->choose (k); if (c->soundName() == f.space) break; }
    for (const auto& s : f.set) for (auto& p : e->params) if (p.name == s.first) { p.value = juce::jlimit (p.min, p.max, s.second); p.note = 0; }
    if (f.note > 0) for (auto& p : e->params) if (p.timed) { p.note = f.note; break; }
    if (auto* q = dynamic_cast<EqEffect*> (e.get()); q != nullptr && ! f.eq.empty()) for (size_t i = 0; i < q->bands.size(); ++i) { if (i < f.eq.size()) q->bands[i] = { true, f.eq[i].type, f.eq[i].hz, f.eq[i].db, f.eq[i].q }; else q->bands[i].on = false; }
    if (auto* s = dynamic_cast<SplitterEffect*> (e.get())) for (size_t b = 0; b < f.bands.size() && b < 3; ++b) for (const auto& k : f.bands[b]) if (auto x = build (k)) s->bandChains[b].effects.push_back (std::move (x));
    return e;
}
}
const std::vector<Preset>& all() { static const std::vector<Preset> v = [] { std::vector<Preset> o; for (const auto& m : made()) o.push_back ({ m.folder, m.name }); return o; }(); return v; }
const juce::StringArray& folders() { static const juce::StringArray v = [] { juce::StringArray o; for (const auto& m : made()) o.addIfNotAlreadyThere (m.folder); return o; }(); return v; }
int find (const juce::String& name) { const auto& v = all(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == name) return (int) i; return -1; }
void load (int index, Settings& s)
{
    if (! juce::isPositiveAndBelow (index, (int) made().size())) return; const auto& m = made()[(size_t) index];
    auto fill = [] (Chain& c, const std::vector<Fx>& v) { c.effects.clear(); for (const auto& f : v) if (auto e = build (f)) c.effects.push_back (std::move (e)); }; fill (s.chainA, m.a); fill (s.chainB, m.b); fill (s.chainC, m.all);
}
std::vector<juce::String> effectsOf (int index) { std::vector<juce::String> v; if (juce::isPositiveAndBelow (index, (int) made().size())) { const auto& m = made()[(size_t) index]; for (auto* c : { &m.a, &m.b, &m.all }) for (const auto& f : *c) { v.push_back (f.name); std::vector<juce::String> in; for (const auto& band : f.bands) for (const auto& k : band) if (std::find (in.begin(), in.end(), juce::String (k.name)) == in.end()) in.push_back (k.name); v.insert (v.end(), in.begin(), in.end()); } } return v; }   // (a splitter: then what is in its bands, each once)
}
