#pragma once
#include "Ui.h"
#include "NewVersion.h"

// V16: the dot on the gear when there is a newer Sound Stitch. It breathes slowly, without a glow, and lets the mouse through to the gear.
namespace ss::ui
{
inline float newDotBreath() { return 0.5f + 0.5f * (float) std::sin (juce::Time::getMillisecondCounterHiRes() * 0.001 * juce::MathConstants<double>::twoPi / 2.8); }
inline void drawNewDot (juce::Graphics& g, juce::Point<float> c, float size) { g.setColour (menuLit (accent()).withAlpha (0.62f + 0.38f * newDotBreath())); g.fillEllipse (juce::Rectangle<float> (size, size).withCentre (c)); }
class NewDot final : public juce::Component, private juce::ChangeListener, private juce::Timer
{
public:
    NewDot() { setInterceptsMouseClicks (false, false); versions->addChangeListener (this); show(); }
    ~NewDot() override { stopTimer(); versions->removeChangeListener (this); }
    void follow (juce::Component& gear) { setBounds (juce::Rectangle<int> (14, 14).withCentre (gear.getBounds().getCentre().translated (10, -9))); }
    NewVersion& getVersions() noexcept { return *versions; }
    void paint (juce::Graphics& g) override { const auto c = getLocalBounds().toFloat().getCentre(); g.setColour (page()); g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (c)); drawNewDot (g, c, 6.6f); }
private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { show(); }
    void timerCallback() override { if (isShowing()) repaint(); }
    void show() { const bool on = versions->hasNews(); setVisible (on); if (on) startTimerHz (24); else stopTimer(); }
    juce::SharedResourcePointer<NewVersion> versions;
};
}
