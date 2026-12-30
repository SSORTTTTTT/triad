#pragma once
#include "Ui.h"
// V18: a picture that takes long to draw is painted beside the window's thread, one after the other; the window only puts the newest one on the page. So it never makes the plug-in slow.
// show() in paint: the newest one, as sharp as the screen and point for point on the screen's (false: there is none that fits, draw it yourself). ask(): paint this. arrived(): there is a new one, repaint
namespace ss::ui
{
class HandPaint
{
public:
    using Draw = std::function<void (juce::Graphics&, juce::Rectangle<float> area)>;
    HandPaint(); ~HandPaint();
    bool show (juce::Graphics&, juce::Component&, const juce::String& tag);   // tag: what it is a picture of; one of something else is never shown
    void ask (juce::Component&, const juce::String& tag, Draw);              // (nothing before the first paint: how sharp the screen is isn't known yet)
    bool arrived(); bool waiting() const;                                    // waiting: something asked for isn't there yet
    void stop();                                                             // the thread and the pictures go
    bool knowsTheScreen() const { return sharp > 0.0f; } int made() const; double took() const;
private:
    struct Hand; std::unique_ptr<Hand> hand; float sharp = 0.0f; juce::Point<float> offset;
    struct Picture { juce::Image image; juce::String tag; float sharp = 0; juce::Point<float> offset; } now;
};
}
