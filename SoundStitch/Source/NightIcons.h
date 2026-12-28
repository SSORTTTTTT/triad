#pragma once
#include "Ui.h"

// The black ("night") design: the icons picked in the mockups, drawn live. Each icon takes t, the seconds it has been
// hovered (0 = at rest, drawn still); hovered, it animates as in the GIFs.
namespace ss::ui::nightui
{
enum Icon { stitch = 0, blend, fx, instrument, advanced, swap, undo, redo, exportSound, dragDaw, exportLong };   // exportLong: a longer waveform sloping down

void drawIcon (juce::Graphics&, juce::Rectangle<float>, int icon, juce::Colour, double t);
void drawLogo (juce::Graphics&, juce::Rectangle<float>);   // the mark until V15 (only the old mockups draw it)

// The logo (27 December): centre is the ring's middle, scale the pixels a unit (its beams go from 40 units on the left to 76 on the right), room how far its rays may go up and down
void drawMark (juce::Graphics&, juce::Point<float> centre, float scale, double t, float alpha, float room);
float markWidth (float scale); double markPeriod(), markStar();   // how wide; how long one turn takes; when in it the star bursts out
void drawFigure (juce::Graphics&, juce::Rectangle<float>, float thick = 1.0f);   // Thomas's own logo: the company's

// The preset bar: three fading chevrons each side (they breathe when hovered) and the dots under the name.
void drawChevrons (juce::Graphics&, juce::Rectangle<float> bar, juce::Colour, float hoverLeft, float hoverRight, double tLeft, double tRight);
// V13: an arrow (dir: -1 left, 1 right) or, undoing, the bowed one (-1 undo, 1 redo). tHover, tClick: seconds since the mouse came, since the click (< 0: none)
void drawSign (juce::Graphics&, juce::Point<float> centre, bool undoing, int dir, float scale, float hover, double tHover, double tClick, float alpha);
void drawStepWord (juce::Graphics&, juce::Point<float> centre, const juce::String& word, juce::Font, int dir, float hover, double tHover, double tClick);
void drawPresetDots (juce::Graphics&, juce::Rectangle<float> bar, int count, float position);

// The approved knob (round 5, #5): one row of dots swelling and glowing at the value, a swelling glow at the value, the pointer a glowing strip.
void drawKnob (juce::Graphics&, juce::Point<float> centre, float radius, float value, juce::Colour, float hover, float startAngle, float endAngle);

// A choice drawn the night way: the chosen one lit (a soft halo, a quiet fill, its word in colour), the rest plain words.
void drawChoice (juce::Graphics&, juce::Rectangle<float>, const juce::String& word, bool on, juce::Colour, float fontSize, float hover = 0.0f);
float choiceWidth (const juce::String& word, float fontSize);   // the width a choice wants (its word + padding)
}
