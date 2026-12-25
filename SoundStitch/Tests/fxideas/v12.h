// V12 mockups (24 Dec): shared by the pages and the animations
#pragma once
#include "kit.h"
#include "../../Source/NightIcons.h"
#include "../../Source/FxArt.h"
#include "../../Source/Effects.h"
#include "../../Source/Filters.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <functional>
namespace v12
{
using namespace fxi; using R = juce::Rectangle<float>;
inline const juce::Colour cA (0xffe4574e), cB (0xff5fb3d9), cC (0xffb466e0), boxC (0xff08080a);
struct Snd { juce::AudioBuffer<float> b; double sr = 44100; };
Snd load (const juce::String& file, double seconds = 4.0);
inline juce::Colour W (d al = 1) { return juce::Colours::white.withAlpha ((float) cl (al)); }
inline juce::Colour lit (juce::Colour c) { return c.brighter (0.25f); }
inline const auto L = juce::Justification::centredLeft, M = juce::Justification::centred, Rt = juce::Justification::centredRight;
void word (juce::Graphics&, const juce::String&, R, juce::Font, juce::Colour, juce::Justification = L);
float wordW (const juce::String&, juce::Font);
juce::Font bf (d size, bool bold = false); juce::Font hf (d size);
void knob (juce::Graphics&, d x, d y, d rad, const juce::String& name, const juce::String& value, d v, juce::Colour, d hover = 0);
void fader (juce::Graphics&, R, const juce::String& name, const juce::String& value, d v, juce::Colour);   // name and value over the line
void chevron (juce::Graphics&, d x, d y, juce::Colour, bool down = true);
void cursor (juce::Graphics&, d x, d y, d scale = 1);
void wave (juce::Graphics&, R, const juce::AudioBuffer<float>&, d sr, d from, d secs, d scale, juce::Colour, bool lit, d alpha = 1);
std::vector<float> spectrum (const Snd&, d at, int points);        // 0..1 for each point from 20 Hz to 20 kHz
struct Frames { juce::File dir; int n = 0; void add (const juce::Image&); };
void savePng (const juce::Image&, const juce::File&);
juce::Image canvas (int w, int h, d scale);                          // black; draw in logical points
void inBox (juce::Graphics&, R box, juce::Colour, const std::function<void()>& draw, d rad = 14, d zoom = 1);   // a stage of 246 x 138, filled
// the animations; everything they need comes in, nothing moves by itself
struct Dist { int type = 0; d drive = .5, tone = .7, mix = .7, travel = 0; };
void distortion (const Dist&);
struct Tap { d age, amp; bool note; };
void delayLook (int look, const std::vector<Tap>&, d period, d feedback, d mixv);
void diffuserLook (int look, d cutoff, d res, d stages01, d t);
void reverbIdea (int k);        // uses p and a
const char* reverbName (int k);
int pages (const juce::File& out, const juce::String& what);
int anims (const juce::File& out, const juce::String& what);
int verbs (const juce::File& out, const juce::String& what);
int dists (const juce::File& out, const juce::String& what);
int delays (const juce::File& out);
int reacts (const juce::File& out, const juce::String& what);
int multis (const juce::File& out, const juce::String& what);
int rooms (const juce::File& out, const juce::String& what);
int fires (const juce::File& out, const juce::String& what);
int distModes (const juce::File& out, const juce::String& what);
int advs (const juce::File& out, const juce::String& what);
int knobs20 (const juce::File& out, const juce::String& what);
int caps (const juce::File& out, const juce::String& what);
int moves (const juce::File& out, const juce::String& what);
int rooms13 (const juce::File& out, const juce::String& what);
int rooms13b (const juce::File& out, const juce::String& what);
int rooms13c (const juce::File& out, const juce::String& what);
int rooms13d (const juce::File& out, const juce::String& what);
int icons14 (const juce::File& out, const juce::String& what); int metal14 (const juce::File& out, const juce::String& what); int words14 (const juce::File& out, const juce::String& what);
int pages14 (const juce::File& out, const juce::String& what);
int arrows14 (const juce::File& out, const juce::String& what);
int hits14 (const juce::File& out, const juce::String& what);
int satur (const juce::File& out, const juce::String& what);
int ambients (const juce::File& out, const juce::String& what);
int waters (const juce::File& out, const juce::String& what);
int distModes2 (const juce::File& out, const juce::String& what, int no);
int distModes3 (const juce::File& out, const juce::String& what, int no);
int distModes4 (const juce::File& out, const juce::String& what, int no);
int distModes5 (const juce::File& out, const juce::String& what, int no);
int distModes6 (const juce::File& out, const juce::String& what, int no);
void delayTiles (bool pingPong, d age, d period, d feedback, d mixv);
int lights (const juce::File& out, const juce::String& what);
void poolFloor (d size, d time, d bright, d flash);
}
