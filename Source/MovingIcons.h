#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Icons that move (0.25.0, Thomas, 25 Dec: a 3D dice "spinning to a new number ... when you hover over it spins", a check and
// an X with "some kind of movement", an icon of purple and orange "mixing between each other"). Drawn live: `t` is the time
// in seconds since the mouse came over (below 0: at rest, still), `lit` 0..1 how lit it is.
namespace triad::moving
{
// ---- The dice: a cube in lines --------------------------------------------------------------------------------------------
struct Turn { float w = 1.0f, x = 0.0f, y = 0.0f, z = 0.0f; };   // a rotation (unit quaternion)
class DiceRoll
{
public:
    explicit DiceRoll (int startNumber = 5, juce::int64 seed = 0);
    void roll (double now);                      // to a new number, never the one it shows
    bool isRolling (double now) const noexcept { return now - started < length; }
    int getNumber() const noexcept { return number; }
    Turn turn (double now) const;
    float hop (double now) const;                // 0..1: how high off the table
    static constexpr double length = 0.95;
private:
    static Turn facing (int number, int quarter);
    int number;
    juce::Random random;
    Turn from, to;
    float axis[3] { 0.0f, 1.0f, 0.0f }, angle = 0.0f;
    double started = -100.0;
};
void drawDice (juce::Graphics&, juce::Rectangle<float>, const DiceRoll&, double now, float lit);   // black metal, white lines; lit: its lines and dots light up pink

// ---- The check (its echoes rise: leave three quarters of its height free above it) and the X ------------------------------
void drawCheck (juce::Graphics&, juce::Rectangle<float>, double t, juce::Colour, float lit);
void drawCross (juce::Graphics&, juce::Rectangle<float>, double t, juce::Colour, float lit);

// ---- Trigger and routing (the LFO page's side menu) --------------------------------------------------------------------------
constexpr double routingPeriod = 0.85;
struct RoutingIcon
{
    double hovered = -1.0, clicked = -1.0;   // seconds since the mouse came over it, since it opened or closed (below 0: not)
    float open = 0.0f, lit = 0.0f;           // 0: a wave into three knobs; 1: they have become three sliders (a little past 1 while it springs)
};
void drawRouting (juce::Graphics&, juce::Rectangle<float>, const RoutingIcon&, juce::Colour ink, juce::Colour accent);

// ---- Time and Volume (Triad Time): six rings round a corner each ----------------------------------------------------------------
// Thomas's 526 of 27 December: Time's corner at the right, Volume's at the left, the light runs through both from left to right, once in three seconds.
constexpr double ringsPeriod = 3.0;   // (they look as at rest at every multiple of it)
constexpr float ringsWide = 1.42f, ringsApart = 0.4915f;   // how wide one is for each pixel of height, and the room between the two for each pixel of width (as in the picture he chose)
constexpr float buttonRings = 1.0f, buttonRingsHigh = 17.0f, buttonRingsApart = ringsApart;   // on the button beside the dice: rounder, so the two together are not much longer than the dice (Thomas, 01:11)
void drawRings (juce::Graphics&, juce::Rectangle<float>, double t, juce::Colour, bool volume, float lit, float alpha = 1.0f, float wide = ringsWide);
void drawTimeAndVolume (juce::Graphics&, juce::Rectangle<float>, double t, juce::Colour time, juce::Colour volume, float lit, float wide = ringsWide, float apart = ringsApart);   // both, side by side
}

// ---- Buttons that are these icons ------------------------------------------------------------------------------------------
namespace triad::moving
{
// (the mock-up tool films with a clock of its own: it gives the frames then)
inline bool filming = false;

// Moves with the screen (up to 120 a second) while the mouse is over it, and ends what it began when the mouse leaves.
class MovingButton : public juce::Button
{
public:
    explicit MovingButton (const juce::String& name) : juce::Button (name)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setBufferedToImage (true);   // drawn once while it is still
    }
    void mouseEnter (const juce::MouseEvent& e) override { juce::Button::mouseEnter (e); if (isEnabled()) play(); }
    void mouseExit (const juce::MouseEvent& e) override { juce::Button::mouseExit (e); }
    void clicked() override { if (seconds() < 0.0 || restarts()) play(); juce::Button::clicked(); }
    void play() { if (seconds() < 0.0 || seconds() > 0.12) begun = now; started(); repaint(); }
    void frame (double time);            // (called with every frame of the screen)
protected:
    virtual void started() {}
    virtual bool busy() const { return false; }
    virtual bool restarts() const { return true; }  // a click begins its movement again (or: it just goes on)
    virtual void step() {}                          // (at the start of every frame)
    virtual double period() const { return 1.0; }   // it can come to rest at whole multiples of this
    double seconds() const noexcept { return begun >= 0.0 ? now - begun : -1.0; }
    double now = 1.0;
    float lit = 0.0f;                    // 0..1, a tenth of a second behind the mouse
private:
    double begun = -1.0;
    bool wasMoving = false;
    juce::VBlankAttachment frames { this, [this] (double t) { if (! filming) frame (t); } };
};

// The dice: a roll to a new number when the mouse comes over it and when it is pressed.
class DiceButton : public MovingButton
{
public:
    explicit DiceButton (const juce::String& name) : MovingButton (name) {}
    int getNumber() const noexcept { return roll.getNumber(); }
    void paintButton (juce::Graphics& g, bool, bool) override { paintDice (g, getLocalBounds().toFloat()); }
protected:
    void paintDice (juce::Graphics&, juce::Rectangle<float>);
    void started() override { roll.roll (now); }
    bool busy() const override { return roll.isRolling (now); }
    DiceRoll roll { 5 };
};
}
