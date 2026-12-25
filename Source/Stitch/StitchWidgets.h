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
    float fontSize = 13.0f;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override {}
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
};
WordsLook& words();          // body 13
WordsLook& smallWords();     // body 11.5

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
    IconButton (Icon i, const juce::String& tooltip) : juce::Button (tooltip), icon (i) { setTooltip (tooltip); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    Icon icon;
};

// A plus (to add something): quiet, white under the mouse.
class PlusButton final : public juce::Button
{
public:
    explicit PlusButton (const juce::String& tooltip) : juce::Button (tooltip) { setTooltip (tooltip); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

// The six dots to drag a row by.
void drawGrip (juce::Graphics&, juce::Point<float> centre, juce::Colour);
}
