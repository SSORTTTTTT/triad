#pragma once
#include "Ui.h"
#include "Effects.h"
#include "FxLive.h"
#include "Modes.h"
#include <array>
// V12: the big pictures on the FX page you work in with the mouse: Multiband's three bands, the splitter with the sound moving through it, the waveshaper's
// curve, and the sound behind the EQ. And the menu that sets a time in milliseconds or as a note value.
namespace ss::ui
{
juce::Colour bandTint (int band, int bands, juce::Colour);          // low .. high round the sound's own colour

// Which part of the spectrum sounds right now: follows the sound where it is playing, falls slowly, rests on the sound's own spectrum when nothing plays
class SpectrumFeed final
{
public:
    static constexpr int points = 260;
    void sound (std::shared_ptr<const juce::AudioBuffer<float>>, double sampleRate);
    bool step (double playSeconds, double dt);                     // < 0: nothing plays. True while anything moves
    std::vector<float> now { std::vector<float> ((size_t) points, 0.0f) };   // 0..1, 20 Hz .. 20 kHz
    static std::vector<float> at (const juce::AudioBuffer<float>&, double sampleRate, double seconds);
private:
    std::shared_ptr<const juce::AudioBuffer<float>> buf; double sr = 44100.0; std::vector<float> rest;
};

// A view that moves: a timer that only runs while it can be seen
class LiveView : public juce::Component, private juce::Timer
{
public:
    std::function<double()> playing;                                // where the sound is, in seconds (< 0: silent)
    std::function<void()> onChange;                                 // after the mouse changed something (inside: onEdit)
    std::function<void (const std::function<void()>&)> edit;        // changes go through this (undo, the render thread kept out)
    juce::Colour colour;
    std::function<float()> loudness;                                // V15: how loud it comes out: the louder, the brighter the sound is drawn
    double light = 0.72;
    bool stillForTests = false;
    void visibilityChanged() override { if (isVisible()) { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (30); } else stopTimer(); }
    virtual void tick (double dt) = 0;
protected:
    juce::Colour shineOn (juce::Colour c, float a) const { const float k = (float) light, v = a * c.getFloatAlpha() * k; return c.interpolatedWith (juce::Colours::white, juce::jlimit (0.0f, 1.0f, (v - 1.0f) * 0.8f + juce::jmax (0.0f, k - 1.0f) * 0.4f)).withAlpha (juce::jlimit (0.0f, 1.0f, v)); }
    void change (const std::function<void()>& f) { if (edit) edit (f); else f(); if (onChange) onChange(); repaint(); }
private:
    void timerCallback() override { const double n = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.2, (n - last) * 0.001); last = n; if (! isShowing() || stillForTests) return; const double loud = loudness ? (double) loudness() : 0.0; quietFor = loud > 0.003 ? 0.0 : quietFor + dt; lamp.step (loud, dt, quietFor > 1.2); const double was = light; light = lamp.light (0.6); if (std::abs (light - was) > 0.004) repaint(); tick (dt); }
    double last = 0, quietFor = 9; fxart::LoudLight lamp;
};

// Multiband: three wide bands with the sound running through them. White line: louder is held down. Dashed line: quieter is lifted. Both are dragged
class BandsView final : public LiveView
{
public:
    void show (Effect*, std::shared_ptr<const juce::AudioBuffer<float>>, double sampleRate);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
    void tick (double) override;
    juce::Rectangle<float> band (int b) const;
    double place = 0;                                                // how far the sound has run by, in columns
    BandsView(); void resized() override;
    void setSmall (bool b) { if (small != b) { small = b; resized(); } }   // in a splitter's small window: less under each lane
    std::array<ModeLine, 3> lines;                                   // V17: under each lane: its own mode
    float foot() const { return small ? 17.0f : 25.0f; }             // ... in this much room
private:
    int find (juce::Point<float>) const;                            // which line: band * 2 + (0 the white one, 1 the dashed one)
    float yOf (int b, double db) const;
    void levels();                                                   // the sound's level in each band, column by column
    Effect* fx = nullptr; std::shared_ptr<const juce::AudioBuffer<float>> buf; double sr = 44100.0; std::vector<float> level[3]; int hot = -1, held = -1;
    // V15 (581): what has run by, newest at the right: the sound itself where a note plays it, otherwise the sound going round
    float loop (int b, long column) const; void fill();
    struct Seen { fxart::Live live; std::vector<float> db; float before = -100.0f; int was = -1; double fresh = 1.0; }; Seen seen[3]; double slide = 0, dry = 0;   // V17: what each lane's picture knows: how loud it was, sixty times a second, and when its hits came
    static constexpr size_t kept = 132; bool small = false;
};

// The splitter: the bands' curves with the sound's spectrum moving through them. A divider is dragged left and right; its dot up and down makes it softer or harder (V13, as in Triad), a click on the words beside it lists them all
class SplitView final : public LiveView
{
public:
    void show (SplitterEffect*, std::shared_ptr<const juce::AudioBuffer<float>>, double sampleRate);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
    void tick (double) override;
    float xOf (double hz) const; double hzAt (float x) const;
    juce::PopupMenu menu (int divider) const; void picked (int divider, int result);
    juce::Point<float> dot (int divider) const; juce::Rectangle<float> words (int divider) const;
private:
    enum Part { none, line, slope, list };
    int find (juce::Point<float>) const; Part partAt (juce::Point<float>, int divider) const; double shareOf (int divider, bool high, double hz) const; double freq (int divider) const;
    SplitterEffect* fx = nullptr; SpectrumFeed feed; int hot = -1, held = -1, grabSlope = 4, litAt = -1; Part hotPart = none, heldPart = none; float grabY = 0; double shown[2] { 4, 4 }, lit = 0; const void* shownFor = nullptr;
};

// The EQ, large: the sound behind it (grey as it comes in, coloured as it goes out), every band in its own colour, the one in hand says what it does
class EqView final : public LiveView
{
public:
    void show (EqEffect*, std::shared_ptr<const juce::AudioBuffer<float>>, double sampleRate);
    std::function<void()> onSelect;
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void tick (double) override;
    float xOf (double hz) const; double hzAt (float x) const; float yOf (double db) const; double dbAt (float y) const; juce::Point<float> node (int b) const;
    static juce::Colour bandColourFor (int b);
private:
    int find (juce::Point<float>) const;
    EqEffect* fx = nullptr; SpectrumFeed feed; int hot = -1, held = -1; bool moved = false;
};

// The waveshaper's curve, large: points to drag, a handle on every line to bend it, double-click for a new point (or on one to take it away)
class ShaperView final : public LiveView
{
public:
    void show (WaveshaperEffect*, std::shared_ptr<const juce::AudioBuffer<float>>, double sampleRate);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
    void tick (double) override;
    juce::Point<float> toScreen (float x, float y) const; juce::Point<float> toCurve (juce::Point<float>) const;
    bool snap = true, alike = false, first = false;  // first: the shape at 0 % is being drawn, not the one at 100 %
    void flip(); void reset();
private:
    int find (juce::Point<float>, bool& bend) const; float push() const;
    void put (std::vector<WaveshaperEffect::Node>);
    WaveshaperEffect* fx = nullptr; std::shared_ptr<const juce::AudioBuffer<float>> buf; double sr = 44100.0, level = 0; int hot = -1, held = -1; bool hotBend = false, heldBend = false; float bendFrom = 0, yFrom = 0;
};
// V18: the Waveshaper's Color: how much more or less of the sound goes into the curve, from low to high. Two points to drag: the lows (up and down), and one that goes anywhere (the wheel: how wide)
class ColourView final : public LiveView
{
public:
    void show (WaveshaperEffect*, std::shared_ptr<const juce::AudioBuffer<float>>, double sampleRate);
    void paint (juce::Graphics&) override; void tick (double) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    juce::Point<float> node (int which) const;               // 0: the lows, 1: the one that goes anywhere
private:
    float xOf (double hz) const; double hzAt (float x) const; float yOf (double db) const; int find (juce::Point<float>) const;
    WaveshaperEffect* fx = nullptr; SpectrumFeed feed; int hot = -1, held = -1;
};
// The little curves, sixteen of a kind (V18: `group`, Shapes.h)
class ShapePicker final : public juce::Component
{
public:
    std::function<void (int)> onPick; juce::Colour colour; WaveshaperEffect* fx = nullptr; int group = 0; static int count() { return shapes::perGroup; } juce::Rectangle<float> cell (int) const; int at (juce::Point<float>) const;   // (onPick gives the number of the shape, over all kinds)
    void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); } void mouseUp (const juce::MouseEvent&) override;
private:
    int over = -1;
};

// The time menu: Milliseconds, or Notes: straight, dotted, triplet. Gives the note (0: milliseconds)
void showNoteMenu (juce::Component& target, const Param&, juce::Colour, double bpm, std::function<void (int note)>);
juce::Image noteMenuForTests (const Param&, juce::Colour, int over = -1);
}
