#pragma once
#include "Shapes.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_data_structures/juce_data_structures.h>
#include "Filters.h"
#include "Impulse.h"
#include "Slopes.h"
#include "MultiLanes.h"

// Sound Stitch effects. Everything here runs offline on a short one-shot (the sound is re-rendered whenever a
// setting changes), so effects can be as heavy as they like and may make the sound longer (delay and reverb tails).
namespace ss
{
enum class Unit { percent, db, hz, ms, ratio, q, plain, semis, seconds, count };

struct Param
{
    juce::String name;
    float min = 0.0f, max = 1.0f, def = 0.0f, value = 0.0f;
    Unit unit = Unit::percent;
    bool logScale = false;
    bool centred = false;                     // V11: zero in the middle, fine around it, coarse at the ends (the Bode's shift)
    float curve = 1.0f;                       // V11: below 1, the low values get more of the knob's turn
    bool toggle = false;                      // V11: on / off, a word instead of a knob ("Flip left")
    bool timed = false;                       // V12: a time (or a speed) that can also be a note value, following the project's tempo
    int note = 0;                             // V12: 0 as set by hand (ms, Hz); 1..21: that note value, `value` follows the tempo. Saved as it is: a number never changes its meaning
    bool hidden = false;                      // V12: no knob of its own (dragged in the picture)
    int steps = 0;                            // V17.0.1: it only stands at this many even steps from min to max (a number of voices); 0: anywhere
    int stops() const { return note > 0 ? numDivisions - 1 : steps; }   // turning the knob goes from one to the next of these. A note value stays what it is, straight, dotted or triplet: 1/4, 1/8, 1/16 ...
    bool read (const juce::String& typed);    // V17.0.1: what was typed over its value, "250 ms", "1/8 dotted", "2.4k"; false: not a number
    static constexpr int numNotes = 21;       // 1..18: 1/32 triplet .. 1/1 dotted, short to long; V16: 19..21: 1/64 triplet, 1/64, 1/64 dotted (at the end, so older songs keep their notes)
    static constexpr int numDivisions = 7;    // 1/1 .. 1/64
    static int noteInOrder (int place);       // V16: the notes from short to long, place 0..20: for knobs and lists
    static int placeOf (int note);            // ... and back
    static juce::String noteName (int note);  // "1/8", "1/8 dotted", "1/8 triplet"
    static double noteMs (int note, double bpm);
    static int noteFrom (int division, int kind);   // division 0..6: 1/1 .. 1/64; kind 0 straight, 1 dotted, 2 triplet
    void followTempo (double bpm);            // a note value's `value`
    int nearestNote (double bpm) const;       // the note value closest to where it stands
    float normalised() const;                 // 0..1 for the knob's arc
    void setNormalised (float);
    juce::String text() const;                // "38%", "2.4 kHz", "-18 dB", "4:1"
};

class Chain;
void convolveForTests (juce::AudioBuffer<float>&, const juce::AudioBuffer<float>& with);

// V12: how a chain is run. As it is; or for a note that was let go (what goes into the first effect that rings on stops there, the
// ringing goes on); or without what rings on (so the part that rings can be told from the rest)
struct Pass
{
    int stopAt = -1, stopLen = 0, keep = 0;   // samples: where the sound stops, over how long, and how much of the buffer is needed after it anyway
    bool noTails = false;
    void apply (juce::AudioBuffer<float>&) const;
};

class Effect
{
public:
    explicit Effect (juce::String typeName) : type (std::move (typeName)) {}
    virtual ~Effect() = default;

    const juce::String type;
    bool on = true;
    int mode = 0;
    juce::StringArray modes;                  // the menu next to the name ("Tube", "Hard" ...)
    std::vector<int> modeOrder;               // V13: the order they are shown in (empty: as listed). New types are added at the end of modes, so older songs keep theirs
    std::vector<Param> params;
    std::vector<int> knobOrder;               // the knobs' order on the page (empty: as listed). New knobs are added at the end of params, so older presets keep theirs
    int mainKnob = 0;                         // the knob this effect is about: lit, and what its animation follows

    float p (int i) const { return params[(size_t) i].value; }
    // V11: a knob can change what it is with the type (the filter's fourth: STAGES, BLEND, DAMP ...), or not be there at all
    virtual juce::String knobName (int i) const { return params[(size_t) i].name; }
    virtual juce::String typeWord() const { return juce::isPositiveAndBelow (mode, modes.size()) ? modes[mode] : juce::String(); }   // what a chain writes beside its name
    virtual bool knobUsed (int) const { return true; }
    virtual bool readKnob (int, Param& q, const juce::String& typed) const { return q.read (typed); }   // V20: what was typed over it
    virtual juce::String knobText (int, const Param& at) const { return at.text(); }   // what the knob says when it stands there
    virtual bool knobQuiet (int) const { return false; }   // V17: does nothing in this mode: it stays where it is, only quieter
    virtual void typeChosen (int newMode) { mode = juce::jlimit (0, juce::jmax (0, modes.size() - 1), newMode); }   // from the menu
    virtual std::vector<std::pair<juce::String, std::pair<int, int>>> modeGroups() const { return {}; }              // the menu's groups: name, first, how many
    // Processes the buffer in place; may make it longer (tail).
    virtual void process (juce::AudioBuffer<float>&, double sampleRate) = 0;
    virtual double tailSeconds() const { return 0.0; }
    virtual void hearWhole (const juce::AudioBuffer<float>&) {}                          // V13: what would have gone in if the note had not been let go (so its level can be the same)
    virtual bool ringsOn() const { return false; }                                       // V12: a reverb, a delay ...: goes on after the note
    virtual void processDry (juce::AudioBuffer<float>& b, double sampleRate) { process (b, sampleRate); }   // the same without the part that rings on
    virtual void followTempo (double bpm) { for (auto& q : params) q.followTempo (bpm); }
    virtual bool usesTempo() const { for (auto& q : params) if (q.note > 0) return true; return false; }
    virtual juce::ValueTree toTree() const;
    virtual void fromTree (const juce::ValueTree&);
    virtual bool isSplitter() const { return false; }
    virtual bool isEq() const { return false; }
    std::unique_ptr<Effect> clone() const;
protected:
    void addParam (const juce::String& name, float min, float max, float def, Unit unit, bool logScale = false);
};

class Chain
{
public:
    Chain() = default;
    Chain (const Chain& other) { *this = other; }
    Chain& operator= (const Chain& other);
    std::vector<std::unique_ptr<Effect>> effects;
    void process (juce::AudioBuffer<float>&, double sampleRate, const Pass& = {}) const;
    bool ringsOn() const;
    void followTempo (double bpm);
    bool usesTempo() const;
    juce::ValueTree toTree (const juce::String& name) const;
    void fromTree (const juce::ValueTree&);
    int countOn() const;
};

// ---- Filter: every type in Filters.cpp, in groups ------------------------------------------------------------------
class FilterEffect final : public Effect
{
public:
    enum { cutoff = 0, res, drive, shape, wet };
    FilterEffect();
    void process (juce::AudioBuffer<float>&, double sampleRate) override;
    double tailSeconds() const override;
    juce::String knobName (int) const override;
    bool knobUsed (int) const override;
    juce::String knobText (int, const Param&) const override;
    void typeChosen (int) override;
    std::vector<std::pair<juce::String, std::pair<int, int>>> modeGroups() const override;
};

// ---- V13: Convolve: the sound is played in a space, through a spring, a sheet of steel, a loudspeaker ... ------------------
class ConvolveEffect final : public Effect
{
public:
    enum { size = 0, tone, mixKnob, attack, decay, pre, damp, gain };
    // a file of the user's own. It is kept in the song (packed), so the song opens on any computer
    struct Own { juce::String name, path, packed; juce::AudioBuffer<float> audio; double sampleRate = 44100.0; juce::int64 id = 0; };
    ConvolveEffect();
    void process (juce::AudioBuffer<float>&, double sampleRate) override;
    void processDry (juce::AudioBuffer<float>&, double sampleRate) override;
    void hearWhole (const juce::AudioBuffer<float>& b) override { whole = std::make_unique<juce::AudioBuffer<float>> (b); }
    double tailSeconds() const override;
    bool ringsOn() const override { return p (mixKnob) > 0.001f; }
    bool knobUsed (int i) const override { return ! asBefore || i <= mixKnob; }
    juce::String knobText (int, const Param&) const override;
    void typeChosen (int) override;
    juce::ValueTree toTree() const override;
    void fromTree (const juce::ValueTree&) override;
    int preset() const { return chosen[(size_t) juce::jlimit (0, 5, mode)]; }
    void choose (int which);                                 // one of this type's own
    void step (int by);                                      // the arrows
    bool load (const juce::File&, juce::String& whyNot);     // a file in place of them
    bool hasOwn() const { return own != nullptr; }
    juce::String ownPath() const { return own ? own->path : juce::String(); }
    juce::String soundName() const;
    std::vector<float> outline (int points) const;           // how loud it is as it goes on, 0..1, for the small picture in the menu's box (quick: from a rough version)
    bool asBefore = false;                                   // a song from V12 or earlier: it keeps its sound until a type or a sound is chosen
private:
    double stretch() const;
    std::shared_ptr<const juce::AudioBuffer<float>> response (double sampleRate) const;
    juce::AudioBuffer<float> before (double sampleRate) const;
    std::array<int, 6> chosen {};
    std::shared_ptr<const Own> own;
    std::unique_ptr<juce::AudioBuffer<float>> whole;
};

// ---- EQ: up to 8 bands (Ableton EQ Eight's numbering, a Kilohearts-size panel) -----------------------------------
struct EqBand
{
    enum Type { lowCut = 0, lowShelf, bell, notch, highShelf, highCut, numTypes };
    bool on = false;
    int type = bell;
    float freq = 1000.0f, gain = 0.0f, q = 0.71f;
    static juce::String typeName (int t);
    double magnitudeDb (double hz, double sampleRate) const;   // this band's response
};

class EqEffect final : public Effect
{
public:
    EqEffect();
    std::array<EqBand, 8> bands;
    int selected = 2;
    void process (juce::AudioBuffer<float>&, double sampleRate) override;
    juce::ValueTree toTree() const override;
    void fromTree (const juce::ValueTree&) override;
    bool isEq() const override { return true; }
    double responseDb (double hz, double sampleRate) const;   // all bands that are on
};

// ---- Waveshaper: the wave goes through a curve. "Drawn": the one the user draws (0..1 in, 0..1 out, the same for the lower half) ----
// The Delay (V18, his 30 Dec, 00:07 to 02:18: "the best delay that there is"). Stereo and Ping-pong as they always were; Tape: three heads on one tape that never runs quite evenly, with a spring; Reverse: every echo backwards; Cloud: every round
// melts more, until it is a room; Analog: the warm, dark pedal. For all of them: TONE, DRIVE before or after the echo, SAMPLE RATE and BITS, WIDTH. As it stands when it is new, nothing of that does anything: songs from before sound as they did
class DelayEffect final : public Effect
{
public:
    enum { time, feedback, mix, tone, drive, rate, bits, width, spring, wobble, noise, diffusion, place, dirt, head1, head2, head3, pitch, pitchOn };
    enum { stereo, pingPong, tape, reverse, cloud, analog };
    DelayEffect();
    bool knobUsed (int i) const override { return i <= width || i == pitch || (mode == tape && i <= noise) || (mode == analog && i == wobble) || (mode == cloud && i == diffusion); }   // (place, dirt and the heads are words, not knobs)
    bool knobQuiet (int i) const override { return i == pitch && p (pitchOn) < .5f; }   // V20 (31 Dec, 02:24): its sign switches it on
    static int pageOf (int i) { return (i >= tone && i <= bits) || i == pitch ? 1 : 0; }   // Echo, Sound
    int heads() const { return (p (head1) > .5f ? 1 : 0) | (p (head2) > .5f ? 2 : 0) | (p (head3) > .5f ? 4 : 0); }
    double coarse() const;                                  // 0: as clean as it goes in; 1: SAMPLE RATE and BITS all the way down (the picture gets coarser with it)
    static double headGain (int h) { return h == 0 ? 1.0 : h == 1 ? 0.86 : 0.74; }
    double round() const;                                   // how much of the sound is left after one round
    juce::String knobText (int i, const Param& at) const override;
    bool ringsOn() const override { return p (mix) > 0.001f; }
    void processDry (juce::AudioBuffer<float>&, double) override;
    double tailSeconds() const override;
    void process (juce::AudioBuffer<float>&, double) override;
};

class WaveshaperEffect final : public Effect
{
public:
    enum { drawn = 4, points = 65 };
    WaveshaperEffect();
    std::array<float, points> curve;
    // V12: the drawn curve as points you drag, from -1 to 1 both ways, each with the bend of the line to the next one. None: `curve` (drawn before V12)
    struct Node { float x = 0, y = 0, bend = 0; };
    std::vector<Node> nodes;                                // the shape at AMOUNT 100 %
    std::vector<Node> from;                                 // the shape at AMOUNT 0 %, drawn as well (none: a straight line, as it always was). AMOUNT slides from one into the other
    std::vector<Node> shapeAt (bool first) const { return first ? (from.empty() ? startShape (6) : from) : nodesNow(); }
    void setShape (bool first, std::vector<Node>);
    static float along (const std::vector<Node>&, float x);
    static std::vector<Node> startShape (int which);        // 0 soft, 1 hard, 2 fold, 3 sine, 4 steps, 5 one side, 6 a straight line
    static juce::StringArray startNames() { return { "Soft", "Hard", "Fold", "Sine", "Steps", "One side", "Line" }; }
    // V18 (his list, 29 Dec 16:16): the saturation curves people know by name, written for this one. A curve like that is worked out exactly and goes on past the edge; the points on show are only laid over it, and as soon as one of them
    // is dragged it is a drawn one. DRIVE pushes the sound into the curve
    // `kind` is the number of the shape (Shapes.h): 0 to 7 these curves, 8 to 14 startShape, 15 Lift, from 16 on the ones of Shapes.cpp; own: drawn
    enum Curve { own = -1, analogClip, softSine, bassShaper, mediumCurve, hardCurve, sinoidFold, digitalClip, waveshaper, numCurves, firstStart = numCurves, oneSide = firstStart + 5, lift = shapes::perGroup - 1, numShapes = shapes::count };
    enum { amount, symmetry, mixKnob, drive, threshold, bend3, ripple, linear, damp, period, colour, lows, highs, hertz, width, clip, output };
    static int pageOf (int param) { return param == mixKnob ? -1 : param >= clip ? 2 : param >= colour ? 1 : 0; }   // on which page of the card its knob stands: Curve, Color, Output. -1: on the first and the last
    static juce::String shapeName (int which); static float wideOf (int which);   // wideOf: how far a small picture shows it
    // COLOR: an EQ before the curve, the same one turned round after it: what it lifts gets more of the curve, what it lowers less. LOWS a shelf, HIGHS a bell wherever FREQUENCY puts it
    static constexpr double mostColour = 18.0, lowsAt = 180.0; bool coloured() const { return p (colour) > 0.5f && (std::abs (p (lows)) > 0.004f || std::abs (p (highs)) > 0.004f); } double colourDb (double hz) const;
    static juce::StringArray curveNames() { return { "Analog Clip", "Soft Sine", "Bass Shaper", "Medium Curve", "Hard Curve", "Sinoid Fold", "Digital Clip", "Waveshaper" }; }
    int kind = own; bool named() const { return mode == drawn && kind >= 0; } void setCurve (int which); float curveAt (int which, float x) const; float driven() const;   // driven: DRIVE as a factor
    std::vector<Node> pointsOn (int which) const;           // points and bends laid over such a curve
    juce::String typeWord() const override; juce::String knobText (int i, const Param& at) const override { return (i == lows || i == highs) && at.value > 0.004f ? "+" + at.text() : at.text(); }
    bool knobUsed (int i) const override;
    std::vector<Node> nodesNow() const;                     // the points on show: the drawn ones, or what stands for the curve of this mode
    void setNodes (std::vector<Node>);                      // from here on it is the user's own
    float transfer (float x) const;                         // what comes out for x (-1..1), before the mix
    std::vector<float> shownCurve() const;                  // the current mode's curve, 0..1 in, -1..1 out (what the page draws)
    void draw (float x0, float y0, float x1, float y1);     // a stroke on the curve; the first one starts from the shape shown
    void process (juce::AudioBuffer<float>&, double sampleRate) override;
    juce::ValueTree toTree() const override;
    void fromTree (const juce::ValueTree&) override;
};

// ---- Splitter: 2 or 3 bands with draggable crossovers; each band has its own chain --------------------------------
class SplitterEffect final : public Effect
{
public:
    explicit SplitterEffect (bool threeBands);
    bool three;
    std::array<Chain, 3> bandChains;
    std::array<float, 3> bandLevelDb { 0.0f, 0.0f, 0.0f };
    std::array<bool, 3> mute { false, false, false }, solo { false, false, false };
    std::array<int, 2> slopes { Slope::usual, Slope::usual };    // V13: each divider's own (1: 6 dB per octave .. 16: 96 dB)
    void setSlope (int divider, int s) { slopes[(size_t) divider] = Slope::fit (s); mode = slopes[0] == 8 ? 1 : 0; }
    int numBands() const { return three ? 3 : 2; }
    float crossover (int i) const { return params[(size_t) i].value; }   // 0: low/mid (or the split), 1: mid/high
    void process (juce::AudioBuffer<float>&, double sampleRate) override;
    double tailSeconds() const override;
    bool ringsOn() const override { for (auto& c : bandChains) if (c.ringsOn()) return true; return false; }
    void processDry (juce::AudioBuffer<float>&, double sampleRate) override;
    void followTempo (double bpm) override { for (auto& c : bandChains) c.followTempo (bpm); }
    bool usesTempo() const override { for (auto& c : bandChains) if (c.usesTempo()) return true; return false; }
    juce::ValueTree toTree() const override;
    void fromTree (const juce::ValueTree&) override;
    bool isSplitter() const override { return true; }
private:
    void run (juce::AudioBuffer<float>&, double sampleRate, const Pass&);
};

// Linkwitz-Riley crossover pieces, used by the engine's sub / mid sources too.
void crossoverFilter (juce::AudioBuffer<float>&, bool high, double hz, double sampleRate);
void crossoverAllpass (juce::AudioBuffer<float>&, double hz, double sampleRate);

// The + menu, in order, with a short description each.
struct EffectInfo { juce::String name, description; };
const std::vector<EffectInfo>& effectList();
std::unique_ptr<Effect> createEffect (const juce::String& type);
std::unique_ptr<Effect> freshEffect (const juce::String& type);   // V20: as one adds it by hand: the Delay opens at 1/4. (createEffect: as songs keep it)
// V17: the Multiband's lanes: 0 High, 1 Mid, 2 Low, as they stand on the page
namespace multiband
{
enum { gain0 = 6, lift0 = 9, hold0 = 12, mode0 = 15 };
inline int laneMode (const Effect& e, int lane) { return juce::jlimit (0, multilanes::numModes - 1, juce::roundToInt (e.p (mode0 + lane))); }
inline bool differ (const Effect& e) { return laneMode (e, 0) != laneMode (e, 1) || laneMode (e, 1) != laneMode (e, 2); }
inline multilanes::Knobs knobs (const Effect& e) { return { (double) e.p (0), (double) e.p (1), (double) e.p (2), (double) e.p (5) }; }
// V18: where a lane's two lines stand when its type is chosen. OTT's stand lower (measured on his own OTT, 30 Dec): it holds and lifts nearly everything. The others': where they always were. Lines that were moved by hand stay where they are
inline float holdFor (int lane, int mode) { return mode != multilanes::ott ? -19.0f : lane == 0 ? -26.0f : lane == 1 ? -28.0f : -30.0f; }  inline float liftFor (int mode) { return mode != multilanes::ott ? -32.0f : -41.0f; }
inline void standLines (Effect& e, int lane, int mode) { auto& hold = e.params[(size_t) (hold0 + lane)].value; auto& lift = e.params[(size_t) (lift0 + lane)].value; const int was = laneMode (e, lane); if (std::abs (hold - holdFor (lane, was)) < 0.01f && std::abs (lift - liftFor (was)) < 0.01f) { hold = holdFor (lane, mode); lift = liftFor (mode); } }
inline void setLane (Effect& e, int lane, int mode) { standLines (e, lane, mode); e.params[(size_t) (mode0 + lane)].value = (float) mode; if (! differ (e)) e.mode = mode; }   // (all three the same again: that is the one on top)
}
}
