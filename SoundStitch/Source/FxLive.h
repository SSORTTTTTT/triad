#pragma once
#include "Ui.h"
#include "Effects.h"
// V12: the effects' pictures that follow every knob (approved by Thomas from films, one knob after the other). FxAnim keeps the time and lets the knobs glide.
namespace ss::ui::fxart
{
struct Live
{
    std::vector<double> v;                       // the knobs as this picture reads them (mostly 0..1)
    int mode = 0;
    double T = 0.0;                              // how far time has come for this picture
    double age[4] { 9, 9, 9, 9 };                // seconds since the last hits
    int hits = 0;                                // V13: how many there have been
    double alpha = 1.0;
    int way = 0; double level = 0.0, rush = 0.0; // the Distortion: how a hit moves it (0: not at all; 1 to 10 are mockups), how loud the sound is now (0..1), what the hits have added to T
    std::vector<float> resp;                     // the filter: how much of each frequency comes through (1 = all of it), 20 Hz to 20 kHz
};
bool isLive (const Effect&);
std::vector<double> liveValues (const Effect&);
double liveSpeed (const Effect&);                // T per second
double liveEvery (const Effect&);                // when nothing plays: a hit every so many seconds (0: this picture needs none)
bool liveGlides (const juce::String& type, size_t i);
void drawLive (juce::Graphics&, juce::Rectangle<float> box, const juce::String& type, juce::Colour, const Live&);
}
