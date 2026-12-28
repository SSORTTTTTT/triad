#pragma once
#include "Stitch/StitchWidgets.h"

// Triad's official mark and signs (Thomas, 26 December 2026: "keep these three as the official logos and icons"; green, blue and purple, until 0.27.0: since then all of them have the first three bands' colours). (0.26.0, Thomas's picks of 26 December): the mark (164: one white mound becomes three, in the bands' colours, their light adds up where
// they cross), the pages' signs (Bands 1, LFO 140, Matrix 181), and the mountains the settings' Bands page is made of (103).
namespace triad::signs
{
// Mounds standing on the foot of `area`, each in its light; where they cross the lights are added, as real ones are. Drawn pixel by pixel, so it costs little.
struct Mound { float x = 0, wide = 10, high = 10; juce::Colour colour; float top = 0.86f, foot = 0.09f; float line = 0.0f; };   // x: its middle, wide: half its foot; line: how bright its edge is
void drawMounds (juce::Graphics&, juce::Rectangle<float> area, const std::vector<Mound>&);
float moundHeight (float x);   // 0..1: how high the line of one is at x (-1..1 of its foot)

// The mark. open 0: one white mound; 1: three in their colours. lift: how much taller each is than at rest (0..1). size: 40 by 40 at 1.
void drawMark (juce::Graphics&, juce::Point<float> centre, float size, float open, const std::array<float, 3>& lift);

// A page's sign (0 Bands, 1 LFO, 2 Matrix), about 40 by 26 at size 1. light: how strong it is drawn; energy: how much it moves (0: at rest); t: its clock.
void drawPage (juce::Graphics&, int page, juce::Point<float> centre, float size, float light, float energy, double t);

// The signs over the words one chooses between (Stitch/ChoiceSigns.cpp): the sign on top, its word under it, all as large. ink: how it is drawn, lamp: its light; band:
// the one it is about (-1: the whole sound); on: chosen; t: seconds under the mouse (under 0: it stands still). 40 by 26 at size 1.
enum class Sign { none, song, audio, thisBand, fullSound, everyHit, afterPause, routeTo, learn, invert, lock, spectrum, fullSpectrum, snap, twice, half, hard, mix, soft, save, play, link, pull, lid };   // play: Triad Split's, band -1 all of them, -2 none; pull: Edit LFO, a point of its wave is pulled; lid: Remove, the bin's lid lifts (577)
void drawSign (juce::Graphics&, Sign, juce::Point<float> centre, float size, juce::Colour ink, juce::Colour lamp, int band, bool on, double t);
constexpr float signScale = 0.74f; constexpr int signHeight = 38;    // how large they stand in the windows, and how much height a button with its word needs
constexpr float barScale = 0.57f; constexpr int barHeight = 32;       // on the bar under the grid: as large as the arrows and the trash beside them (Thomas, 27 December)
void setSign (juce::Button&, Sign, const juce::String& word, float scale = signScale);         // from now on the button is drawn as this sign with the word under it (by the looks: paintSign)
void setSignBand (juce::Button&, int band);
bool paintSign (juce::Graphics&, juce::Button&, juce::Colour lit);    // false: it has none; lit: its colour when it is on
int signWidth (const juce::Button&);                                  // what the sign or its word needs

// The mark in the header, the plug-in's name and a quiet word after it. It moves all the time: one white mound, the three come out of it and stay a while, then one again; each
// breathes, and rises with how loud its band is. Under the mouse Thomas's own figure pops up in its place and the name makes room, as in Sound Stitch's header (HeaderMark there).
class HeaderMark final : public juce::Component, private juce::Timer
{
public:
    HeaderMark (const juce::String& name, const juce::String& after);
    ~HeaderMark() override { stopTimer(); }
    void hear (const std::array<float, 3>& peaks);   // how loud the lows, the middle and the highs are (peaks, 1: full), a few times a second
    std::function<double()> clockForFilms;
    int width() const;                           // what it needs
    void paint (juce::Graphics&) override;
    void visibilityChanged() override { if (isVisible()) startTimerHz (30); else stopTimer(); }
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
private:
    void timerCallback() override;
    double clock() const { return clockForFilms ? clockForFilms() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
    float pop() const, open() const, breath (int mound) const;
    juce::String title, quiet; double born, since = -1.0, left = -1.0, last = 0.0, heardAt = 0.0; std::array<float, 3> target {}, lift {}, drawn {}; float drawnOpen = -1.0f; stitch::LitWords word { *this, 1 };
    static constexpr float markAt = 28.0f, textAt = 56.0f, room = 9.0f;   // (as in Sound Stitch's header)
};

// A page's word with its sign before it.
class PageTab final : public juce::Button, private juce::Timer
{
public:
    PageTab (int page, const juce::String& name);
    ~PageTab() override { stopTimer(); }
    int width() const;
    void paintButton (juce::Graphics&, bool over, bool down) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void clicked() override { words.press (0); juce::Button::clicked(); }
    void buttonStateChanged() override { juce::Button::buttonStateChanged(); wake(); }
    void parentHierarchyChanged() override { juce::Button::parentHierarchyChanged(); wake(); }
    void visibilityChanged() override { juce::Button::visibilityChanged(); wake(); }
    bool isMoving() const noexcept { return isTimerRunning() && energy > 0.9f; }
    void lookForTests (float e, double at) { energy = e; time = at; repaint(); }
private:
    void timerCallback() override; void wake();
    int page; float energy = 0.0f; double time = 0.0, last = 0.0; stitch::LitWords words { *this, 1 };
};
}
