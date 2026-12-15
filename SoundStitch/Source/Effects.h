#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_data_structures/juce_data_structures.h>

// Sound Stitch effects. Everything here runs offline on a short one-shot (the sound is re-rendered whenever a
// setting changes), so effects can be as heavy as they like and may make the sound longer (delay and reverb tails).
namespace ss
{
enum class Unit { percent, db, hz, ms, ratio, q, plain, semis, seconds };

struct Param
{
    juce::String name;
    float min = 0.0f, max = 1.0f, def = 0.0f, value = 0.0f;
    Unit unit = Unit::percent;
    bool logScale = false;
    float normalised() const;                 // 0..1 for the knob's arc
    void setNormalised (float);
    juce::String text() const;                // "38%", "2.4 kHz", "-18 dB", "4:1"
};

class Chain;

class Effect
{
public:
    explicit Effect (juce::String typeName) : type (std::move (typeName)) {}
    virtual ~Effect() = default;

    const juce::String type;
    bool on = true;
    int mode = 0;
    juce::StringArray modes;                  // the menu next to the name ("Tube", "Hard" ...)
    std::vector<Param> params;

    float p (int i) const { return params[(size_t) i].value; }
    // Processes the buffer in place; may make it longer (tail).
    virtual void process (juce::AudioBuffer<float>&, double sampleRate) = 0;
    virtual double tailSeconds() const { return 0.0; }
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
    void process (juce::AudioBuffer<float>&, double sampleRate) const;
    juce::ValueTree toTree (const juce::String& name) const;
    void fromTree (const juce::ValueTree&);
    int countOn() const;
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

// ---- Splitter: 2 or 3 bands with draggable crossovers; each band has its own chain --------------------------------
class SplitterEffect final : public Effect
{
public:
    explicit SplitterEffect (bool threeBands);
    bool three;
    std::array<Chain, 3> bandChains;
    std::array<float, 3> bandLevelDb { 0.0f, 0.0f, 0.0f };
    std::array<bool, 3> mute { false, false, false }, solo { false, false, false };
    int numBands() const { return three ? 3 : 2; }
    float crossover (int i) const { return params[(size_t) i].value; }   // 0: low/mid (or the split), 1: mid/high
    void process (juce::AudioBuffer<float>&, double sampleRate) override;
    double tailSeconds() const override;
    juce::ValueTree toTree() const override;
    void fromTree (const juce::ValueTree&) override;
    bool isSplitter() const override { return true; }
};

// Linkwitz-Riley crossover pieces, used by the engine's sub / mid sources too.
void crossoverFilter (juce::AudioBuffer<float>&, bool high, double hz, double sampleRate);
void crossoverAllpass (juce::AudioBuffer<float>&, double hz, double sampleRate);

// The + menu, in order, with a short description each.
struct EffectInfo { juce::String name, description; };
const std::vector<EffectInfo>& effectList();
std::unique_ptr<Effect> createEffect (const juce::String& type);
}
