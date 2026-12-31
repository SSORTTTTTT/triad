#pragma once
#include "HandPaint.h"
#include "FxArt.h"
#include "FxLive.h"
#include "Effects.h"

// The two boxes beside an effect's knobs (V11): its animation, and what it does to the sound.
namespace ss::ui
{
// The effect's own animation. It follows the effect's main knob, in its sound's colour, and only runs while it can be seen.
// The Waveshaper's is also where its curve is drawn, with the mouse.
class FxAnim final : public juce::Component, private juce::Timer
{
public:
    FxAnim(); ~FxAnim() override;
    void show (const Effect*, juce::Colour);     // nullptr: nothing. Call again after any change: the amount glides there
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    std::function<void (float x0, float y0, float x1, float y1)> onDraw;   // a stroke on the curve, 0..1 in and out
    static fxart::State stateFor (const Effect&);
    std::function<int()> notesPlayed;            // V12: how many notes have been played so far: the pictures with hits in them flash with every one
    std::function<float()> loudness;             // V13: how loud the plugin is right now (0..1): some of the Distortion's pictures follow it
    std::function<float (int)> tone;             // V15: how loud each part of the range is (ss::Tones): the light under the Filter's line follows it
    const fxart::Live& liveNow() const { return live; } std::function<void()> onStep;   // V20: what stands beside it moves with it (the Tape's heads)
    fxart::Live& liveForTests() { return live; } int paintedForTests() const; double tookForTests() const;   // how many pictures the hand has made; ms for one
    double phaseForTests = -1.0;                 // (the tests: a still at this place in the loop)
    bool steppedForTests = false;                // (the tests: time passes only through advance())
    void advance (double seconds);
private:
    void timerCallback() override;
    // V18: a live picture is painted beside the window's thread, one after the other, as fast as the screen shows them (sixty a second); the window only puts the newest one on the page. So a picture that takes long never
    // makes the plug-in slow, and one that is quick is always smooth. Hand paints; tick comes with every picture the screen shows (or from the timer where there is none)
    HandPaint hand; std::unique_ptr<juce::VBlankAttachment> screen; double lastShown = 0.0; juce::String tag() const { return type + " " + juce::String (live.mode); } void tick(); bool byHand() const { return isLive && ! steppedForTests; }
    std::vector<float> shownResponse;
    juce::Point<float> toField (juce::Point<float>) const;
    juce::String type;
    juce::Colour colour;
    fxart::State state;
    fxart::Live live; std::vector<double> liveTo; bool isLive = false; double speed = 1.0, every = 0.0, loudTop = 0.0, shownLoud = 0.0; fxart::LoudLight light; bool moves = false; double quietFor = 9.0; int heard = -1; bool pretend = true;   // pretend: the last hit was not a note, only the picture showing what it does
    double shownAmount = -1.0, phase = 0.0, last = 0.0, paintMs = 0.0;
    juce::Point<float> lastDraw;
};

// The start of the sound: grey as it goes in, coloured as it comes out. Worked out off the message thread, newest request first.
class FxWave final : public juce::Component, private juce::Thread, private juce::Timer
{
public:
    FxWave();
    ~FxWave() override;
    // the sound as it enters the chain, and the chain up to and including this effect
    void show (std::shared_ptr<const juce::AudioBuffer<float>> in, double sampleRate, const Chain*, int index, juce::Colour);
    void paint (juce::Graphics&) override;
    void waitForTests();                         // until the latest request is on screen
private:
    struct Job { std::shared_ptr<const juce::AudioBuffer<float>> in; double sr = 44100.0; Chain chain; int serial = 0; };
    struct Shape { std::vector<float> lo, hi; };
    struct Result { Shape before, after; int serial = 0; };
    static Shape shapeOf (const juce::AudioBuffer<float>&, double sr, double seconds);
    static double secondsFor (const juce::String& type);
    void run() override;
    void timerCallback() override;
    static void drawShape (juce::Graphics&, juce::Rectangle<float>, const Shape&, float scale, juce::Colour, bool lit); static void draw (juce::Graphics&, juce::Rectangle<float>, const Shape& before, const Shape& after, const Shape& target, juce::Colour);
    HandPaint hand; void again(); int glidedTo = -1; juce::Colour drawnIn;
    juce::CriticalSection lock;
    std::unique_ptr<Job> next;
    std::shared_ptr<Result> ready;
    Shape before, after, target;
    juce::Colour colour;
    juce::String signature;
    int serial = 0, shownSerial = 0;
    double glideFrom = 0.0;
    Shape startAfter;
};
}
