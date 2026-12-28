#pragma once
#include "PluginProcessor.h"
#include "InkMenu.h"
#include "Settings.h"

// "Draw the band's movement" (0.27.0; Thomas's picks 591 and 645, "perfect"): how many bars, the red dot, then the band is dragged while the song plays, and the way it went becomes an LFO of that band. While
// it is dragged it is heard: the LFO is there from the first move on, held where the hand is.
class MoveMenu final : public juce::Component, private juce::Timer
{
public:
    MoveMenu (TriadProcessor&, int band);
    ~MoveMenu() override;
    std::function<void (int band, int lfo)> onOpen;                 // "Open the LFO"
    static constexpr int wide = 740, high = 446;
    static triad::ink::Sheet sheet (std::shared_ptr<MoveMenu>);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    enum class State { choosing, armed, drawing, done };
    // For the tests and the films.
    State getState() const noexcept { return state; }
    int getLfo() const noexcept { return lfo; }
    int getBars() const noexcept { return bars; }
    void setBars (int, int kind);                                    // 1 to 32 (dotted and triplet ones to 16); 0 straight, 1 dotted, 2 triplet
    int mostBars() const noexcept { return kind == 0 ? 32 : 16; }
    void press();                                                    // the red dot
    void again();
    void grab (int what); void moveBy (float octaves);               // what: 0 its low edge, 1 its high one, 2 all of it; from where it was grabbed
    void advance (double beats, bool playing, double ppq);           // as if this much of the song had gone by
    int getBeat() const noexcept { return beat; }                    // the one that is counted now (0, 1 ...), -1: waiting for the song's next bar
    juce::Point<float> edgeAt (int which) const;                     // where its low or high edge is (which: 0, 1)
    juce::Rectangle<float> dotArea() const { return { 2.0f, 6.0f, 24.0f, 24.0f }; }
    bool ownClock = true;                                            // (off: only advance() moves it on)
    static triad::mod::Shape shapeOf (const std::vector<std::pair<double, float>>& drawn, double phase);   // the points that say it (at most a few dozen), turned so that it plays where it was drawn
private:
    using P = juce::Point<float>; using R = juce::Rectangle<float>;
    struct Word { juce::String text; R area; std::function<void()> click; bool lit = false, large = false; };
    void words(); void begin (double ppq); void finish(); void drop(); void timerCallback() override; double lengthBeats() const; int lengthIndex() const; float resting() const; std::vector<float> cuts() const; juce::Colour ink() const; float valueNow() const; void typeBars();
    // One bar is counted in first (0.28.0, 710): by the audio thread, with a click on each beat (CountIn); where no audio runs, here and silently.
    void setBeat (int), stopCount(); int beat = -1; double beatAt = 0.0, counted = 0.0, blocksAt = 0.0; juce::uint32 blocks = 0; juce::SharedResourcePointer<TriadSettings> settings;
    TriadProcessor& processor; const int band; State state = State::choosing; int bars = 4, kind = 0, edge = -1, lfo = -1, over = -1; bool made = false, waiting = false; triad::mod::Shape before; float held = 0.0f, from = 0.0f; double gone = 0.0, phase0 = 0.0, lastPpq = -1.0, last, born; std::vector<std::pair<double, float>> drawn; std::vector<Word> list; std::unique_ptr<juce::TextEditor> typing; R typeArea; bool typed = false, dragging = false; float dragX = 0.0f;
    const R plot { 0.0f, 122.0f, 740.0f, 222.0f }, lane { 0.0f, 382.0f, 740.0f, 62.0f };
};
