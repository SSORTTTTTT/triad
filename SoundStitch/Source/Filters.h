#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

// The Filter effect's types (V11): each one is a few lines of data and one of a dozen small algorithms, all written here.
// They run offline on a whole sound, at a fixed cutoff.
namespace ss::filters
{
struct Type
{
    juce::String group, name;
    int kind = 0;
    int a = 0, b = 0, c = 0;       // what the kind makes of them (slope, stages, polarity, which two filters ...)
    juce::String shape;            // what the fourth knob is for this type ("FAT", "BLEND", "STAGES" ...); empty: it has none
    float shapeDefault = 0.0f;
};
const std::vector<Type>& types();  // the first four are the ones every version has had
int groupStart (int index);        // the first type of this one's group

void run (int type, juce::AudioBuffer<float>&, double sampleRate, float cutoff, float res, float drive, float shape);
int diffuserStages (float shape);  // 1 .. 63
// how much of each frequency comes through, on `bands` points from 20 Hz to 20 kHz (1 = untouched); measured, so it is right for every type
std::vector<float> response (int type, float cutoff, float res, float shape, float mix, int bands);
std::vector<float> diffuserHill (float cutoff, float res, float shape, float mix, int points);   // its picture
bool isDiffuser (int type);
double diffuserTail (float cutoff, float res, float shape);   // seconds until the lowest notes are through
}
