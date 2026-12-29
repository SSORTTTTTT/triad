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
    int way = 0; double level = 0.0, rush = 0.0; // the Distortion: how a hit moves it (distortionWay; 0: not at all), how loud the sound is now (0..1), what the hits have added to T
    double light = 1.0;                          // V15: how bright the whole picture is: the louder the sound, the brighter (1: as it was drawn, more: towards white)
    double loud = 0.0;                           // how loud it is, -40 dB none, -3 dB all of it (LoudLight)
    double play = -1.0;                          // V18: the Chorus swells with the sound (1746): 1 while something plays, 0 when nothing does; less: the picture as it was drawn (the small ones)
    std::vector<float> past; double pastAt = 0;  // V15: how loud it was, sixty times a second, newest last (the Compressor's bars), and how far on the way to the next one
    std::vector<double> tones;                   // V15: the filter: how loud the lows ... highs are (0..1, ss::Tones)
    std::vector<float> resp;                     // the filter: how much of each frequency comes through (1 = all of it), 20 Hz to 20 kHz
};
bool isLive (const Effect&);
std::vector<double> liveValues (const Effect&);
double liveSpeed (const Effect&);                // T per second
double liveEvery (const Effect&);                // when nothing plays: a hit every so many seconds (0: this picture needs none)
bool liveGlides (const juce::String& type, size_t i);
int distortionWay (int mode);                    // V13: how a hit moves this type's picture, his pick for each of them
// V15: which pictures a note moves, and how bright a picture is. loud: as it comes out of the plugin (0..1), power: how far the knobs that matter are up (0..1)
bool movedByHits (const Effect&);
double power (const juce::String& type, const std::vector<double>& v);
struct LoudLight
{
    double lit = 0.0, floor = 0.72;              // 0..1: how loud, in even steps of decibels; how dark it gets when it is quiet: darker while something plays
    double step (double loud, double dt, bool resting);   // the new lit
    double light (double power) const { return floor + (1.0 + 0.55 * power - floor) * lit; }
};
double hitForce (const std::vector<double>& v);  // how hard a hit moves it with the Distortion's knobs like this
void drawLive (juce::Graphics&, juce::Rectangle<float> box, const juce::String& type, juce::Colour, const Live&);
}
