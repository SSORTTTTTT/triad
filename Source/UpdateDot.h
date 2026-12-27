#pragma once
#include "Stitch/StitchWidgets.h"
#include "Updater.h"

// The dot on the gear when there is a newer Triad or there are new presets (0.27.0). It breathes, slowly, and lets the mouse through to the gear.
class UpdateDot final : public juce::Component, private juce::ChangeListener, private juce::Timer
{
public:
    UpdateDot() { setInterceptsMouseClicks (false, false); updater->addChangeListener (this); show(); }
    ~UpdateDot() override { stopTimer(); updater->removeChangeListener (this); }
    void over (juce::Component& gear) { if (auto* p = gear.getParentComponent()) p->addAndMakeVisible (*this); follow (gear); show(); updater->windowOpened(); }
    void follow (juce::Component& gear) { setBounds (juce::Rectangle<int> (22, 22).withCentre (gear.getBounds().getCentre().translated (10, -9))); toFront (false); }   // after the gear was moved
    triad::Updater& getUpdater() noexcept { return *updater; }
    std::function<double()> clockForFilms;
    void paint (juce::Graphics& g) override
    {
        const double t = clockForFilms ? clockForFilms() : juce::Time::getMillisecondCounterHiRes() * 0.001; const float breath = 0.5f + 0.5f * (float) std::sin (t * juce::MathConstants<double>::twoPi / 2.8); const auto c = getLocalBounds().toFloat().getCentre(); const auto col = stitch::accent().brighter (0.2f);
        stitch::drawGlow (g, c, 9.0f, col, 0.30f + 0.35f * breath); g.setColour (stitch::surfaceOf (this)); g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (c)); g.setColour (col); g.fillEllipse (juce::Rectangle<float> (6.6f, 6.6f).withCentre (c));
    }
private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { show(); }
    void timerCallback() override { if (isShowing()) repaint(); }
    void show() { const bool on = updater->hasNews(); setVisible (on); if (on) startTimerHz (24); else stopTimer(); }
    juce::SharedResourcePointer<triad::Updater> updater;
};
