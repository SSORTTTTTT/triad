#pragma once
#include "StitchBridge.h"
#include "../UiCommon.h"

// Triad's pieces in Sound Stitch's look (the rules: SoundStitch/STYLE.md). Less text; no light behind words or buttons,
// only the word or icon itself lights up, in the colour it belongs to; no boxes, frames or divider lines round controls
// (space and brightness group things; boxes only behind pictures and waves); quiet words grey, what is chosen or under
// the mouse white or in colour.
namespace triad::stitch
{
using namespace ::stitch;

// On in Triad's window (its editor sets it); Triad Split's and Triad Time's own windows keep their look until their turn.
inline bool& enabled() { static bool on = false; return on; }

// The colour the next menu lights its words in (a band's menus: the band's; else the accent). Set before a menu opens.
inline juce::Colour& menuColour() { static juce::Colour c; return c; }
inline juce::Colour menuInk() { return menuColour().isTransparent() ? accent() : menuColour(); }

// Quiet words: paper() at a share, drawn opaque on the page (a share of a colour that is already see-through goes wrong).
inline juce::Colour quiet (float share) { return page().interpolatedWith (paper(), share); }

// Every colour of Triad's palette from Sound Stitch's (so whatever still reads the palette is in the same look).
void applyPalette();

// TextButtons drawn as words: quiet, white under the mouse, in their colour when on (their buttonOnColourId).
class WordsLook final : public juce::LookAndFeel_V4
{
public:
    float fontSize = 13.0f; bool thin = false;   // thin: large light letters (0.31.0, the row over the bands)
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override {}
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
};
WordsLook& words();          // body 13
WordsLook& smallWords();     // body 11.5
WordsLook& largeWords();     // light 17
// Buttons one can hit (0.31.0, Thomas: "just more clickable"): the word on a soft pill, filled in its colour when on. A button called "..." is drawn as three dots.
class PillLook final : public juce::LookAndFeel_V4
{
public:
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    static void pill (juce::Graphics&, juce::Rectangle<float>, bool over, juce::Colour on = {});
};
PillLook& pills();
// A slider along a line that its owner draws (0.31.0): only where the line runs, `inset` from both ends.
class LineLook final : public juce::LookAndFeel_V4
{
public:
    static constexpr int inset = 8;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override {}
    juce::Slider::SliderLayout getSliderLayout (juce::Slider& s) override { return { s.getLocalBounds().reduced (inset, 0), {} }; }
};
LineLook& lineLook();

// A rotary slider drawn as Sound Stitch's knob alone (no name or value: its owner writes them where they fit).
class KnobLook final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float, float, juce::Slider&) override;
};
KnobLook& knobLook();

// An icon button: the icon alone, quiet, white under the mouse.
class IconButton final : public juce::Button
{
public:
    IconButton (Icon i, const juce::String& hint) : juce::Button (hint), icon (i) { setHint (*this, hint); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    Icon icon;
};

// A plus (to add something): quiet, white under the mouse.
class PlusButton final : public juce::Button
{
public:
    explicit PlusButton (const juce::String& hint) : juce::Button (hint) { setHint (*this, hint); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

// Prev or Next (0.25.0, his pick 372): the word alone, no arrow. Under the mouse it slides a little its way and a light runs
// through its letters; clicked, it runs through once in purple.
class StepWord final : public juce::Button, private juce::Timer
{
public:
    StepWord (int direction, const juce::String& hint, float fontSize = 12.5f);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void enablementChanged() override { repaint(); }
    void clicked() override;
    static constexpr int width = 44;
private:
    void timerCallback() override;
    static double now() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
    int dir;
    float size, hover = 0.0f;
    bool over = false;
    double came = -1.0, pressed = -1.0;
};

// A button whose value can also be typed (his pick: "on every knob and every arrow"): right-click.
class TypeButton final : public juce::TextButton
{
public:
    using juce::TextButton::TextButton;
    std::function<void()> onType;
    void mouseDown (const juce::MouseEvent& e) override { typing = e.mods.isPopupMenu() && onType != nullptr; if (typing) onType(); else juce::TextButton::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (! typing) juce::TextButton::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! typing) juce::TextButton::mouseUp (e); }
private:
    bool typing = false;
};

// A plain slider whose value can be typed, as on Sound Stitch's knobs and faders: right-click. `typeArea` is where its value
// is written, in its parent.
class ValueSlider final : public juce::Slider
{
public:
    std::function<juce::Rectangle<int>()> typeArea;
    juce::Justification typeSide { juce::Justification::centredRight }; std::function<void (const juce::MouseEvent&)> pressed;   // pressed: before the slider takes it
    void startTyping();
    juce::TextEditor* typingBox() const { return box.box(); }
    void mouseDown (const juce::MouseEvent& e) override { typing = e.mods.isPopupMenu(); if (typing) startTyping(); else { if (pressed) pressed (e); juce::Slider::mouseDown (e); } }
    void mouseDrag (const juce::MouseEvent& e) override { if (! typing) juce::Slider::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! typing) juce::Slider::mouseUp (e); }
private:
    TypeBox box;
    bool typing = false;
};
// A fader's motor (27 December, Thomas: "slide into place not like teleport into place like a motorized or flying fader"): sent somewhere it is off at once, drives as fast
// as its motor goes however far it is, brakes, runs over by a hair and settles; at an end it just stands. Places are 0..1 along the fader.
class Motor
{
public:
    void send (double from, double to) { a = from; b = juce::jlimit (0.0, 1.0, to); begun = clock(); }
    void send (double from, double to, double later) { send (from, to); begun += later; }   // later: seconds until it starts
    void stop() { begun = -1.0; }
    bool isDriving() const { return begun >= 0.0 && clock() - begun < seconds (std::abs (b - a)) + settle; }
    bool wasSent() const { return begun >= 0.0; }
    double at() const;
    static double place (double from, double to, double t);      // where one is, t seconds after it was sent
    static double seconds (double way);                          // until it is there: a sixth of a second for a short way, just under half a second for all of it
    static constexpr double settle = 0.10;
    static inline std::function<double()> clockForFilms;
    static double clock() { return clockForFilms ? clockForFilms() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
private:
    static constexpr double fastest = 2.6, start = 0.07, brake = 0.10;   // lengths a second; seconds
    double a = 0.0, b = 0.0, begun = -1.0;
};
// A slider whose picture its motor moves (its value is there at once): where it is drawn, 0..1.
double drawnAt (juce::Slider&);
void drawAt (juce::Slider&, double place);                       // below 0: where its value is
// The number in what was typed ("1.5 k": 1500; a comma counts as a point). False: there is none.
bool typedNumber (const juce::String&, double& number);

// Names one chooses between, one under the other, as Sound A, Sound B and Stitch stand beside each other (792): the chosen one grows, 46 to
// 32, and the others make room; under the mouse a light runs through the letters.
class GrowList final : public juce::Component, private juce::Timer
{
public:
    struct Item { juce::String name, count; juce::Colour heart; bool space = false; };   // heart: one before the name; space: a gap over it
    static constexpr float ratio = 46.0f / 32.0f;
    static constexpr float inset = 12.0f;                       // the names begin here: room for the frame round the chosen one (0.29.0)
    GrowList();
    ~GrowList() override { stopTimer(); }
    float size = 16.5f;                                         // the letters of those not chosen
    std::function<juce::Colour()> colour;                       // the chosen one's
    std::function<void (int)> onPick, onOver;
    std::function<juce::String (int)> hint;
    void setItems (std::vector<Item>);
    const std::vector<Item>& getItems() const noexcept { return items; }
    void choose (int, bool glide = true);                       // (tells nobody)
    int getChosen() const noexcept { return chosen; }
    juce::Rectangle<float> row (int) const;
    float height() const;                                       // what it needs
    int at (juce::Point<float>) const;
    void finishForTests() { for (size_t i = 0; i < grown.size(); ++i) grown[i] = (int) i == chosen ? 1.0f : 0.0f; repaint(); }
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    void timerCallback() override;
    std::vector<Item> items; std::vector<float> grown; int chosen = -1, over = -1; double last = 0.0;
    std::unique_ptr<LitWords> lights;
};
LitWords& lightOf (juce::Component&);   // the light of the one word on it (it lights up under the mouse, as Prev and Next do; made the first time it is drawn)
// Such a word in `area`, from its left: narrower or cut short if it does not fit.
void drawLitName (juce::Graphics&, LitWords&, juce::Rectangle<float> area, const juce::String&, juce::Font, juce::Colour rest, juce::Colour click);
// One of a few names side by side (Triad Time's Time and Volume): thin letters, the chosen one grows, 46 to 32, and the other makes room.
class NameWord final : public juce::TextButton, private juce::Timer
{
public:
    explicit NameWord (const juce::String& name) : juce::TextButton (name) {}
    ~NameWord() override { stopTimer(); }
    float size = 17.0f;                                         // the letters while it is not chosen
    juce::Colour colour;
    std::function<void()> onGrow;                               // its width is another now
    std::function<void()> onRight;                              // (0.30.0) a right-click, which is no click
    void setOff (bool o) { if (off == o) return; off = o; begin(); repaint(); }   // (0.30.0) what it stands for is off: gray, and its icon rests
    void mouseDown (const juce::MouseEvent& e) override { if (onRight && e.mods.isPopupMenu()) { onRight(); return; } juce::TextButton::mouseDown (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (onRight && e.mods.isPopupMenu()) return; juce::TextButton::mouseUp (e); }
    std::function<void (juce::Graphics&, juce::Rectangle<float>, double t, juce::Colour, float lit, float alpha)> sign;   // an icon before it, which moves while the mouse is over it (t: seconds, below 0 at rest) and stops at a multiple of its period
    juce::Point<float> signSize; double signPeriod = 1.0;
    int width() const;
    void begin() { if (! isTimerRunning()) { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); } }
    void settle() { grown = getToggleState() ? 1.0f : 0.0f; if (onGrow) onGrow(); repaint(); }
    void buttonStateChanged() override { juce::TextButton::buttonStateChanged(); if (! juce::exactlyEqual (grown, getToggleState() ? 1.0f : 0.0f)) begin(); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void parentHierarchyChanged() override { juce::TextButton::parentHierarchyChanged(); if (sign && getToggleState()) begin(); }   // (the icon of the page one is in always moves)
    void visibilityChanged() override { juce::TextButton::visibilityChanged(); if (sign && getToggleState()) begin(); }
    bool isMoving() const noexcept { return isTimerRunning() && moved >= 0.0; }
private:
    void timerCallback() override;
    float wordAt() const { return sign ? signSize.x + 8.0f : 0.0f; }
    juce::Font font() const; juce::String word() const; float grown = 0.0f, lit = 0.0f; bool off = false; double last = 0.0, moved = -1.0;
};
int sideOf (const juce::Component&, float x);                   // -1: in the left half of its window, 1: in the right half (which way a lit word slides)

// The six dots to drag a row by.
void drawGrip (juce::Graphics&, juce::Point<float> centre, juce::Colour);
}
