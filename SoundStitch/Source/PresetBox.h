#pragma once
#include "Ui.h"
// V13: the presets under their name in the top bar (his pick: 300). The folders on the left, what is in the one under the mouse on the right, each with the icons of its effects
namespace ss::ui
{
class PresetBox final : public juce::Component, private juce::Timer
{
public:
    struct Item { juce::String name; std::vector<juce::String> effects; int id = 0; };
    struct Folder { juce::String name; std::vector<Item> items; };
    PresetBox();
    ~PresetBox() override;
    void open (std::vector<Folder>, const juce::String& current);   // it covers the page below the top bar and dims it
    void close();
    void setCurrent (const juce::String& n) { current = n; repaint(); }
    bool isOpen() const { return isVisible() && ! closing; }
    std::function<void (int id)> onPick;                            // an item's id; 1: Init, 2: show my folder, 3: reset everything
    juce::Component* bar = nullptr;                                 // the top bar's name: a click there is its own business
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool step (double seconds);                                     // one frame; false: at rest
    juce::Rectangle<float> box() const;
    juce::Point<float> folderAt (int) const, itemAt (int) const;    // the middle of a row
    int shownFolder() const { return chosen; }
private:
    struct Spot { int folder = -1, item = -1, foot = -1; bool operator== (const Spot& o) const { return folder == o.folder && item == o.item && foot == o.foot; } };
    Spot spotAt (juce::Point<float>) const; void timerCallback() override; void run(); void choose (int);
    std::vector<Folder> folders; juce::String current; Spot over; juce::Point<float> was;
    int chosen = 0, before = -1, waiting = -1; double t = 0, sw = 1, gone = 0, held = 0, last = 0, scroll = 0, scrollTo = 0; bool closing = false; std::vector<float> glow, litItems, foot { 0, 0 };
};
}
