#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Icons that move (0.25.0, Thomas, 25 Dec: a 3D dice "spinning to a new number ... when you hover over it spins", a check and
// an X with "some kind of movement", an icon of purple and orange "mixing between each other"). Drawn live: `t` is the time
// in seconds since the mouse came over (below 0: at rest, still), `lit` 0..1 how lit it is.
namespace triad::moving
{
// ---- The dice: a real cube, lit from the top left, a pixel at a time ---------------------------------------------------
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
constexpr int numDice = 20;
juce::String diceName (int look);
void drawDice (juce::Graphics&, juce::Rectangle<float>, int look, const DiceRoll&, double now, juce::Colour accent, juce::Colour second, float lit);

// ---- The check and the X -------------------------------------------------------------------------------------------------
constexpr int numMarks = 10;
juce::String markName (int style, bool yes);
void drawMark (juce::Graphics&, juce::Rectangle<float>, bool yes, int style, double t, juce::Colour, float lit, juce::Colour page = juce::Colour (0xff050506));

// ---- Two colours mixing (Triad Time: Time and Volume) ----------------------------------------------------------------------
constexpr int numMixes = 8;
juce::String mixName (int style);
void drawMix (juce::Graphics&, juce::Rectangle<float>, int style, double t, juce::Colour first, juce::Colour second, float lit);
}

// ---- Buttons that are these icons ------------------------------------------------------------------------------------------
namespace triad::moving
{
// Thomas's picks (25 Dec 2026), counted from 0.
inline int chosenDice = 0, chosenYes = 7, chosenNo = 7, chosenMix = 1;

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
    void clicked() override { play(); juce::Button::clicked(); }
    void play() { if (seconds() < 0.0 || seconds() > 0.12) begun = now; started(); repaint(); }
    void frame (double time);            // (called with every frame of the screen)
protected:
    virtual void started() {}
    virtual bool busy() const { return false; }
    virtual double period() const { return 1.0; }   // it can come to rest at whole multiples of this
    double seconds() const noexcept { return begun >= 0.0 ? now - begun : -1.0; }
    double now = 1.0;
    float lit = 0.0f;                    // 0..1, a tenth of a second behind the mouse
private:
    double begun = -1.0;
    juce::VBlankAttachment frames { this, [this] (double t) { frame (t); } };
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
