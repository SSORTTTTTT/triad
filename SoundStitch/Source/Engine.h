#pragma once
#include "Effects.h"
#include <juce_audio_formats/juce_audio_formats.h>

// Sound Stitch's engine: two sounds in, one stitched sound out. A gives the hit (its first few milliseconds), B gives
// the body (after its own click), cut on zero crossings, tuned to the same key, level-matched, phase-aligned and
// crossfaded; each sound and the result have their own effects chain.
namespace ss
{
// What the analysis found in a sound (at its own sample rate).
struct Analysis
{
    int onset = 0;              // first sample of the hit (on a zero crossing)
    int transientEnd = 0;       // where the click / snap is over (on a zero crossing)
    double pitchHz = 0.0;       // the note of the tail / body (0: none found)
    float confidence = 0.0f;    // 0..1 how periodic it is
    float peak = 0.0f;
};
Analysis analyse (const juce::AudioBuffer<float>&, double sampleRate);
double detectPitch (const float* mono, int numSamples, double sampleRate, float* confidence = nullptr);
int nearestZeroCrossing (const float* mono, int numSamples, int index, int radius, int wantSlope = 0);   // slope +1 rising, -1 falling
juce::String noteName (double hz);   // "F#1" (+cents is dropped)
double hzToMidi (double hz);

struct Sound
{
    juce::AudioBuffer<float> audio;   // stereo
    double sampleRate = 44100.0;
    juce::String name, path;
    Analysis analysis;
    bool loaded() const { return audio.getNumSamples() > 0; }
    juce::ValueTree toTree() const;   // the audio is kept with the project (FLAC, base64)
    void fromTree (const juce::ValueTree&);
};

struct Settings
{
    bool swapped = false;                 // false: A gives the hit and B the body
    float keepMs = -1.0f;                 // the hit's length (-1: auto, from the analysis)
    float fadeMs = 6.0f;                  // the hit's fade-out
    float bodyStartMs = -1.0f;            // where the body starts in its own file (-1: auto, after its click)
    float bodyLengthS = 0.0f;             // 0: all of it
    bool keyAuto = true;
    int keyNote = 0;                      // 0 = C .. 11 = B
    float semisA = 0.0f, semisB = 0.0f;   // Manual: each sound's own shift (semitones, fractions = cents)
    bool autoMatch = true, phaseAlign = true, snapZero = true;
    float xfadeMs = 4.0f;
    float balance = 0.0f;                 // -1 more hit .. +1 more body
    float outputDb = -0.8f;
    int subFrom = 1, midFrom = 0;         // 0 = A, 1 = B: where the hit section's sub and mids come from
    float subSplitHz = 120.0f, midSplitHz = 1500.0f;
    Chain chainA, chainB, chainC;         // Sound A's, Sound B's, the combined sound's
    juce::ValueTree toTree() const;
    void fromTree (const juce::ValueTree&);
};

// The numbers the interface shows next to the result.
struct RenderInfo
{
    double hitNoteHz = 0, bodyNoteHz = 0;   // detected (before shifting)
    float hitShift = 0, bodyShift = 0;      // semitones applied
    float hitGainDb = 0, bodyGainDb = 0;    // auto-match + balance
    float keepMs = 0, bodyStartMs = 0;      // what was used (auto or set)
    int stitchSample = 0;                   // where the seam is in the result
    double lengthS = 0;
    float peakDb = -100;
};

// Renders the stitched sound at the given sample rate. Thread-safe as long as each call gets its own copies.
juce::AudioBuffer<float> render (const Sound& a, const Sound& b, const Settings&, double sampleRate, RenderInfo* info = nullptr);

// Reads an audio file (WAV, AIFF, FLAC, MP3 where the system decodes it) into a Sound and analyses it.
bool loadSound (const juce::File&, Sound&, juce::String& error);
bool writeWav (const juce::File&, const juce::AudioBuffer<float>&, double sampleRate, int bits);
}
