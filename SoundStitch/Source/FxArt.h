#pragma once
#include "Ui.h"

// The effects' icons (next to every name) and their animations (the box beside the knobs), picked in the V11 mockups.
namespace ss::ui::fxart
{
struct State
{
    double amount = 0.5;                       // how far the effect is turned up, 0..1
    double cutoff = 1.0, res = 0.0;            // the filter's own (0..1 along the spectrum)
    int mode = 0;
    double band[3] { 0.5, 0.5, 0.5 };          // multiband: low, mid, high
    std::vector<float> curve;                  // waveshaper: the curve, 0..1 in, -1..1 out
    std::vector<float> response;               // filter: how much of each frequency comes through (empty: the four plain ones, drawn from cutoff and res)
    std::vector<float> turns;                  // the diffuser: each frequency's turn of phase, 0..1
    bool curveMine = false;                    // it is the drawn one: the field shows 0..1 out (the built-in curves fold below zero)
};
bool hasAnimation (const juce::String& type);
double loopSeconds (const juce::String& type);
void drawAnimation (juce::Graphics&, juce::Rectangle<float> box, const juce::String& type, juce::Colour, double phase, const State&);
juce::Rectangle<float> waveshaperField (juce::Rectangle<float> box);   // where the curve is drawn (and drawn on)
void drawIcon (juce::Graphics&, juce::Rectangle<float>, const juce::String& type, juce::Colour);
}
