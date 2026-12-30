#pragma once
#include "Widgets.h"
#include "Stitch/StitchWidgets.h"
#include "BandStrip.h"
#include "BandScroll.h"

// 0.31.0 (Thomas: "this same look is going to be implemented into the matrix tab ... the exact same"): the lists look like the bands: the number, the range, a row for each route with a small fader for how much, corners round it, Pre and Post left and right.
// The MATRIX tab, laid out like Sound Stitch's effects page (Thomas, 25 Dec 2026): on top, a list of routes for PRE,
// each band and POST, side by side (scroll sideways): the on / off dot, the LFO, where it goes, how much, the grip; a
// plus to add one. Under them, the chosen route: its LFO's name, the Amount knob, where it comes from and goes, INV and
// LOCK, and two pictures of the same size: the LFO's line, and what it does to the knob it moves.
class MatrixPage;

class RouteItem final : public juce::Component
{
public:
    RouteItem (MatrixPage&, TriadProcessor&, int band, int route, juce::Colour);
    static constexpr int high = SlotRow::high, lineAt = SlotRow::lineAt;
    void animate (double dt); void resized() override; float hovered() const { return in; }
    juce::Rectangle<int> dotArea() const { return { 0, 0, 20, 27 }; } juce::Rectangle<int> lfoArea() const { return { getWidth() - 36, 0, 34, 23 }; }
    triad::stitch::ValueSlider fader;   // how much
    void update();
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;   // (its hint)
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true; }
    void mouseExit (const juce::MouseEvent&) override { hover = false; at = { -9, -9 }; }
    int getRoute() const noexcept { return route; }
    void recolour (juce::Colour c) { colour = c; repaint(); }
private:
    double shownAmount() const; float in = 0.0f; bool hover = false; juce::Point<float> at { -9, -9 }; triad::stitch::Motor motor;

    MatrixPage& page;
    TriadProcessor& processor;
    int band, route;
    juce::Colour colour;
    TriadProcessor::RouteInfo info;
    bool shown = false;
};

// One band's list of routes.
class BandMatrix final : public juce::Component
{
public:
    BandMatrix (MatrixPage&, TriadProcessor&, int band);
    void animate (double dt) { for (auto& r : rows) r->animate (dt); }
    juce::Button& getAddButton() noexcept { return addButton; }
    void refresh();
    void resized() override;
    void paint (juce::Graphics&) override;
    void lookAndFeelChanged() override;   // other colours for the bands
    int getNumRows() const noexcept { return (int) rows.size(); }
    int getBand() const noexcept { return band; }
    RouteItem* getRow (int route) const { return route >= 0 && route < (int) rows.size() ? rows[(size_t) route].get() : nullptr; }
    std::function<void (int band, int lfo)> onEditLfo;
private:
    void rebuild();
    MatrixPage& page;
    TriadProcessor& processor;
    int band;
    juce::Colour colour;
    juce::Viewport view;
    juce::Component holder;
    std::vector<std::unique_ptr<RouteItem>> rows;
    triad::stitch::PlusButton addButton { "Another route" };
    juce::String built, shownRange;
};

// The chosen route.
class RouteCard final : public juce::Component, private juce::Timer
{
public:
    RouteCard (MatrixPage&, TriadProcessor&);
    ~RouteCard() override;
    void lookAndFeelChanged() override { show (band, route); }   // other colours for the bands
    void show (int band, int route);
    void update();
    void paint (juce::Graphics&) override;
    void resized() override;
    juce::Slider& getAmountKnob() noexcept { return amount; }
private:
    // The playheads in its two pictures: with every frame of the screen (0.25.0); the timer where no frames come.
    void timerCallback() override { if (juce::Time::getMillisecondCounterHiRes() - drawnAt > 60.0) drawPictures(); }
    void drawPictures() { drawnAt = juce::Time::getMillisecondCounterHiRes(); repaint (pictureArea (0).getUnion (pictureArea (1)).expanded (4).toNearestInt()); }
    double drawnAt = 0.0, lastFrame = 0.0;
    juce::SharedResourcePointer<triad::ui::FramePacer> pacer;
    juce::VBlankAttachment frames { this, [this] (double t) { if (isShowing() && pacer->due (lastFrame, t)) drawPictures(); } };
    juce::Rectangle<float> pictureArea (int which) const;
    void paintLine (juce::Graphics&, juce::Rectangle<float>, bool destination) const;
    MatrixPage& page;
    TriadProcessor& processor;
    int band = -1, route = -1;
    TriadProcessor::RouteInfo info;
    std::unique_ptr<juce::Slider> amountOwner;
    juce::Slider& amount;
    juce::TextButton source, destination, invert { "Inv" }, lock { "Lock" }, edit { "Edit LFO" }, remove { "Remove" };
};

class MatrixPage final : public juce::Component
{
public:
    explicit MatrixPage (TriadProcessor&);
    void refresh();
    void resized() override;
    int getNumPanels() const noexcept { return (int) panels.size(); }
    BandMatrix* getPanel (int band) const
    {
        for (auto& p : panels) if (p->getBand() == band) return p.get();
        return nullptr;
    }
    void select (int band, int route);
    int getSelectedBand() const noexcept { return selectedBand; }
    int getSelectedRoute() const noexcept { return selectedRoute; }
    RouteCard& getCard() noexcept { return card; }
    juce::Viewport& getList() noexcept { return view; }
    void animate (double dt) { bandScroll.follow (view.getHorizontalScrollBar(), dt); for (auto& p : panels) p->animate (dt); }   // every frame, from the editor
    void colourScroll() { for (auto& p : panels) { p->resized(); p->repaint(); } }   // (corners on or off)
    std::function<void (int band, int lfo)> onEditLfo;
private:
    TriadProcessor& processor;
    juce::Viewport view;
    juce::Component holder;
    std::vector<std::unique_ptr<BandMatrix>> panels;
    RouteCard card;
    int builtCount = -1, selectedBand = 0, selectedRoute = -1;   // -1: none yet (the first refresh picks a route that is on)
    bool startedAtBands = false; BandScroll bandScroll;
};
