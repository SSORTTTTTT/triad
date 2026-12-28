#pragma once
#include "PluginProcessor.h"
#include "InkMenu.h"

// What an LFO moves and what starts it, in one black menu (0.27.0; Thomas's picks 584, 589, 641, 642 and 696): the search, the band and its effects side by side with their knobs (a click links one or lets
// it go; its amount beside it, dragged), Learn with its film, Song or Audio, and an LFO more or less. It took the place of the drawer with Trigger and Routing.
class LfoMenu final : public juce::Component, private juce::Timer
{
public:
    LfoMenu (TriadProcessor&, int band, int lfo);
    ~LfoMenu() override;
    std::function<void (int slot)> onLearn;                         // the next knob turned in an effect's window; -1: stop
    std::function<void (int lfo)> onShow;                           // this one is looked at now (added, or the one before a removed one)
    static constexpr int wide = 876, high = 392;
    static triad::ink::Sheet sheet (std::shared_ptr<LfoMenu>, juce::Colour lamp);
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    // For the tests and the films.
    juce::TextEditor& search() noexcept { return typed; }
    juce::StringArray shownWords() const;                            // the knobs that are there now
    juce::Rectangle<float> spot (const juce::String& what) const;    // "Cutoff", "Song", "Learn", "Add an LFO" ...: where it stands
    bool press (const juce::String& what);
    int getLfo() const noexcept { return lfo; }
    double filmAt = -1.0;                                            // (a film's own clock)
private:
    using D = TriadProcessor::Destination; using P = juce::Point<float>; using R = juce::Rectangle<float>;
    struct Knob { D to; juce::String name; int route = -1; };
    struct Column { juce::String name, type; int slot = -1, all = 0; bool turnedLast = false, more = false; std::vector<Knob> knobs; };
    enum class What { knob, amount, rest, head, song, audio, thisBand, fullSound, everyHit, afterPause, threshold, add, remove, learn };
    struct Item { What what; R area; juce::String word; int column = -1, knob = -1; float light = 0.0f; double order = 0.0; };
    void read(); void place(); void timerCallback() override; int at (P) const; void doItem (int); void link (Knob&); double seconds() const; float in (double order) const; bool scrolls() const { return content > view + 1.0f; }
    juce::Colour bandInk() const; juce::Colour lamp() const; void setAmount (int route, float signedAmount); float amountOf (int route) const; juce::String signature() const; juce::String lfoName() const; void drawKnob (juce::Graphics&, const Item&, float a);
    TriadProcessor& processor; int band, lfo; juce::TextEditor typed; std::vector<Column> columns, found; std::vector<Item> items; juce::String seen, query; juce::Rectangle<float> learnArea, thresholdLine; float content = 0.0f, scroll = 0.0f, scrollTo = 0.0f, level = -100.0f, dragFrom = 0.0f; bool turned = false, focused = false, slidingList = false;
    int over = -1, held = -1; double born, last, linkedAt = -10.0; D linkedTo; std::map<juce::String, float> lights;
    static constexpr float view = 548.0f, rowsTop = 124.0f, rowStep = 33.0f, columnStep = 142.0f, foot = 288.0f; static constexpr int rowsMost = 5;
};
