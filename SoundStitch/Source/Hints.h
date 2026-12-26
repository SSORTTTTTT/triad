#pragma once
#include "Ui.h"
// V13: what a sign means (his pick: 304). Only the word, under it, with its keys if it has any: no box, no sentence. What has its name beside it already says nothing
namespace ss::ui
{
void setHint (juce::Component&, const juce::String& word, const juce::String& keys = {});
void onMenu (juce::Component&);                            // this one has the menus' shade behind it, not the page's: hints over it take that
// V15: what a control does that has no words of its own, by its name (kind: the effect it belongs to)
juce::String hintByName (const juce::String& kind, const juce::String& name);
void setKind (juce::Component&, const juce::String& effect);
juce::String inFewWords (const juce::String& explanation);   // the same thing as a sentence of the old looks, short; what is short already stays
// V13: a value typed in looks like the hints: the same letters, no frame, behind it the same black as round it
void typeLook (juce::TextEditor&, juce::Colour accent, juce::Justification = juce::Justification::centred, juce::Colour behind = juce::Colours::transparentBlack /* none: the page's black */);
class Hints final : public juce::Component, private juce::Timer
{
public:
    Hints();
    void paint (juce::Graphics&) override;
    void look (juce::Component* under, double seconds);   // what the mouse is on now
    juce::String shown() const { return word; }
    static juce::String of (juce::Component&);              // what it would say over this one
    float strength() const { return on; }
    void mouseForTests (juce::Point<int> p) { mouse = p; }
    bool stepped = false;                                // (the tests: only look() moves it)
private:
    void timerCallback() override;
    juce::Component::SafePointer<juce::Component> at, done; juce::String word, keys, next, doneWord; juce::Colour behind; juce::Rectangle<int> area; juce::Point<int> mouse, from; double rest = 0, last = 0; float on = 0; bool leaving = false, large = false;
};
// the old looks keep their boxes with sentences
struct Tips final : public juce::TooltipWindow { using juce::TooltipWindow::TooltipWindow; juce::String getTipFor (juce::Component& c) override { return night() ? juce::String() : juce::TooltipWindow::getTipFor (c); } };
}
