#pragma once
#include <functional>
#include <vector>
#include <juce_gui_extra/juce_gui_extra.h>
// V15: every word one can click behaves like Prev and Next (his wish, 26 Dec): under the mouse it gets a little bigger, slides a little and a light runs through its letters;
// clicked, its colour runs through once. On the left half of the window it goes to the left like Prev, on the right half to the right like Next.
namespace ss::ui
{
struct WordLight
{
    float on = 0.0f; double since = -1.0, click = -1.0; bool over = false;
    void hover (bool o);
    void press();
    bool step (double dt);                              // true while something moves
    bool quiet() const { return on <= 0.0f && click < 0.0; }
};
int wordSide (const juce::Component&, float x);           // -1: in the left half of the window, 1: in the right half
// the word as g.drawText would put it into area. rest: its colour now, click: the colour that runs through it after a click
void drawLitWord (juce::Graphics&, juce::Rectangle<float> area, const juce::String& word, const juce::Font&, juce::Justification, juce::Colour rest, juce::Colour click, int side, const WordLight&);
void drawLitWordAt (juce::Graphics&, juce::Rectangle<float> area, const juce::String& word, const juce::Font&, juce::Justification, juce::Colour rest, juce::Colour click, int side, float on, double sinceOver, double sinceClick);   // (sinceClick: 99 = not)
double sinceOver (const WordLight&), sinceClick (const WordLight&);   // seconds (a click long gone: 99)
// V15 (710): what Cut, Copy, Paste, Duplicate, Delete, Silence, Fade in and Fade out (0..7) do to a small wave. size: of the square it stands in, part: the colour of what is cut, copied, new ...,
// act 0..1: how far it has come in doing it (1: done, as it stands there)
void drawEditSign (juce::Graphics&, int which, juce::Point<float> centre, float size, juce::Colour ink, juce::Colour part, float act);
// V15: a sign over a word that is a choice; t: seconds under the mouse (under 0: it stands still). It stands in 40 x 24 (times scale), centre in its middle
enum class ChoiceSign { poly, mono, legato, fork, asLoaded, softClip, normalize, asIs, glide, mpe, bend, ring, am, ringAbs, tailCut, tailRing };   // the last two: a note is let go, its echoes stop or ring on
void drawFolderSign (juce::Graphics&, juce::Point<float> centre, float scale, juce::Colour ink, double t);   // (956) under the mouse it opens, an arrow bounces into it and the light with it. 30 x 20, the light reaches 24 up
void drawChoiceSign (juce::Graphics&, ChoiceSign, juce::Point<float> centre, float scale, juce::Colour ink, juce::Colour warm, double t);
void drawSignWord (juce::Graphics&, ChoiceSign, juce::Rectangle<float> cell, const juce::String& word, float size, juce::Colour rest, juce::Colour lit, int side, const WordLight&, float larger = 1.0f);   // the sign on top, the word at the bottom
// the lights of one component's words, and the clock that moves them. The words may reach a little over its edges
class WordLights final : private juce::Timer
{
public:
    explicit WordLights (juce::Component& c, int words = 1);
    ~WordLights() override { stopTimer(); }
    void over (int which);                               // -1: none
    void press (int which);
    const WordLight& operator[] (int i) const;
    void advanceForTests (double dt) { move (dt); }
    std::function<juce::Rectangle<int>()> area;          // what has to be drawn again, of something large (none: all of it)
private:
    void timerCallback() override; bool move (double dt); void run();
    juce::Component& owner; std::vector<WordLight> v; double last = 0.0;
};
}
