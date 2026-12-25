#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

// V13: the Convolve's spaces. Every one is worked out here, from the walls of a room, the wave running through a spring, the ringing of a sheet of metal ...; no recordings are
// shipped. The same numbers come out on every computer. A file of the user's own can take their place
namespace ss::impulse
{
enum Mode { spring = 0, room, plate, metal, cabs, weird, numModes };
struct Info { const char* name; float seconds; };                                                  // how long it goes on at SIZE 50 %
const std::vector<Info>& list (int mode);
// stretch: 1 as it is, 2 twice as large (twice as long, an octave lower). Stereo, about as loud as what goes in
juce::AudioBuffer<float> make (int mode, int preset, double stretch, double sampleRate);

struct Knobs { float tone = 0.5f, attackMs = 0, decay = 0.5f, preMs = 0, damp = 0, gainDb = 0; };   // decay 0.5: as it is
void form (juce::AudioBuffer<float>& ir, const Knobs&, double sampleRate);                          // the knobs' work on it
juce::AudioBuffer<float> stretched (const juce::AudioBuffer<float>&, double by);                    // for a file of one's own
void level (juce::AudioBuffer<float>&, double sampleRate);                                          // about as loud as what goes in, whatever it is
void trim (juce::AudioBuffer<float>&, float belowDb = -80.0f);                                      // silence at the end goes
}
