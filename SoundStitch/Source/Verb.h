#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
// The Reverb's sound (V12). Room, Hall and Plate: sixteen delay lines feeding each other through one mixing matrix, each damped on its own.
// Space: the reverb sits inside the pre-delay's loop, so every repeat comes back softer and wider.
namespace ss::verb
{
enum Type { room = 0, hall, plate, space };
struct Settings
{
    int type = room;
    double size = 0.45, seconds = 1.2, preMs = 0, diffusion = 0.6, movement = 0.25, lowCut = 90, highCut = 9000;
    double feedback = 0.45, rate = 0.4;      // Space
    bool freeze = false;
};
double tail (const Settings&);               // how long it rings on, seconds
void run (const juce::AudioBuffer<float>& in, juce::AudioBuffer<float>& wet, double sampleRate, const Settings&);   // wet: only the reverb, as long as `in`, about as loud as what goes in
}
