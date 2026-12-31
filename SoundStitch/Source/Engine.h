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
    float crossingsPerS = 0.0f; // how often the settled part crosses zero: a hi-hat or noise does it thousands of times a second
    double rawPitchHz = 0.0;    // what the pitch reader guessed, before deciding the sound has no note
    float peak = 0.0f;
};
// HIT DETECT: how a sound's hit is found. ATTACK is the detector's time (longer reads a slow, soft rise as one hit);
// RELEASE is where the hit ends (-1: auto, from the click's high frequencies); SENSITIVITY sets how quiet a start counts.
struct Detect
{
    float attackMs = 1.0f;       // 0.0 .. 20
    float releaseMs = -1.0f;     // -1 auto, else 1 .. 250
    float sensitivity = 0.7f;    // 0 .. 1
    bool isDefault() const { return std::abs (attackMs - 1.0f) < 1.0e-4f && releaseMs < 0 && std::abs (sensitivity - 0.7f) < 1.0e-4f; }
};
bool hasClearNote (const Analysis&);
struct Settings;
// the Blend ring envelope in samples for a blend L samples long (squeezed to fit when the blend is shorter than it)
void ringEnvelopeSamples (const Settings&, double sr, double L, double& aS, double& dS, double& relStart);
Analysis analyse (const juce::AudioBuffer<float>&, double sampleRate);
// The hit's start and end with these detect settings (the note is kept from the sound's own analysis). Quick.
Analysis detectHit (const juce::AudioBuffer<float>&, double sampleRate, const Detect&, const Analysis& base);
float autoReleaseMs (const juce::AudioBuffer<float>&, double sampleRate, const Detect&);   // what RELEASE "auto" finds
double detectPitch (const float* mono, int numSamples, double sampleRate, float* confidence = nullptr);
struct Settings; double keyTarget (double note, const Settings&, bool inC);   // V20: where a sound with this note (MIDI) goes in the song's key: the nearest one, or the octave that is chosen. An 808 of the set (inC) never goes under C1: nobody would hear it
double loudest (const juce::AudioBuffer<float>&, double sampleRate);   // V20: the level (dB) of its loudest 40 ms (one swing of a low 808): how large it looks on the waveform
double loudness (const juce::AudioBuffer<float>&, double sampleRate);   // V19: how loud it is to the ear (LUFS, its loudest 100 ms); -100: silence
int nearestZeroCrossing (const float* mono, int numSamples, int index, int radius, int wantSlope = 0);   // slope +1 rising, -1 falling
// A start set by hand (ms from the file's start; < 0 leaves the detected one): moves the analysis' onset there,
// on the nearest zero crossing when `snap`, and keeps the end of the hit after it
void applyHitStart (const juce::AudioBuffer<float>&, double sampleRate, float startMs, bool snap, Analysis&);
juce::String noteName (double hz);   // "F#1" (+cents is dropped)
double noteToMidi (const juce::String& name);   // "C1", "f#2", "Db1", "C-1" -> MIDI note (C1 = 24); -1000 when it is not a note
double hzToMidi (double hz);
double hzToMidi (double hz);

struct Sound
{
    juce::AudioBuffer<float> audio;   // stereo
    double sampleRate = 44100.0;
    juce::String name, path, set;     // set: V19: one of those that come with Sound Stitch (SoundSet.h), its name there
    Analysis analysis; bool inC = false;   // inC: V20: an 808 of the set as it is now, on C1 (keyTarget)
    bool loaded() const { return audio.getNumSamples() > 0; }
    juce::ValueTree toTree (bool byName = false) const;   // the audio is kept with the project (FLAC, base64). byName: one from the set, just as it came, is kept by its name alone
    void fromTree (const juce::ValueTree&);
};

// A volume envelope (BLEND: each sound's own shape). Times in ms, sustain 0..1; the release ends with the sound.
struct Adsr
{
    float a = 0.0f, d = 0.0f, s = 1.0f, r = 20.0f;   // attack 0 ms by default (the hit stays sharp)
    float len = 0.0f;                                 // V11: where the release ends (ms; 0: with the sound). Dragged earlier, the sound is shorter
    double endFor (double lengthMs) const { return len > 0.0f ? juce::jmin ((double) len, lengthMs) : lengthMs; }
    double releaseFrom (double lengthMs) const { return juce::jmin (endFor (lengthMs), juce::jmax ((double) a + d, endFor (lengthMs) - r)); }
    bool flat() const { return a <= 0.0f && d <= 0.0f && s >= 0.999f && r <= 0.0f && len <= 0.0f; }
    float at (double ms, double lengthMs) const;
};

struct Settings
{
    int mode = 0;                         // 0 STITCH (hit of one, body of the other), 1 BLEND (ring mod over the whole sound)
    bool swapped = false;                 // false: A gives the hit and B the body
    bool blendSwapped = false;            // BLEND: false: A is the carrier and B the modulator (A x B); true: B x A. SWAP turns both round, so every page shows the same order
    bool turned() const { return mode == 1 ? blendSwapped : swapped; }   // the sounds as they stand on the pages: true: B on the left
    float hitStartMs = -1.0f;             // STITCH: where the hit starts in its file (ms from the file's start; -1: auto, where it is detected)
    float keepMs = -1.0f;                 // the hit's length (-1: auto, from the analysis)
    float fadeMs = 6.0f;                  // the hit's fade-out
    float bodyStartMs = -1.0f;            // where the body starts in its own file (-1: auto, after its click)
    float bodyLengthS = 0.0f;             // 0: all of it
    bool keyAuto = true;                  // AUTO: detect and tune to the key; off: AS LOADED (only the SEMITONES knobs move them)
    bool percussive = false;              // V11 PERCUSSIVE: like AS LOADED, and no pitch is read or shown at all (drums, hats, claps)
    int keyNote = 0;                      // 0 = C .. 11 = B
    int octave = 0;                       // 0 nearest to the sound's own note, 1 the key in octave 1 (C1), 2 octave 2 (C2)
    bool wholeSemis = false;              // tune by whole semitones only (keeps the sound's own cents)
    float semisA = 0.0f, semisB = 0.0f;   // Manual: each sound's own shift (semitones, fractions = cents)
    bool autoMatch = true, phaseAlign = true, snapZero = true;
    bool matchDry = true;                 // the volumes are matched as the sounds are before their effects, so an effect on one never changes the other (false: a song from V17 or before that could not be brought over)
    float xfadeMs = 4.0f;                 // 0: off (a hard splice, zero crossing to zero crossing)
    float balance = 0.0f;                 // -1 more hit .. +1 more body
    float outputDb = -0.8f;
    int level = 2;                        // (V11: OFF by default, so playback = export untouched) the last stage, on what you hear and export: 0 SOFT CLIP, 1 NORMALIZE (peak to -0.3 dB), 2 OFF
    int subFrom = 2, midFrom = 2;         // 0 = A, 1 = B, 2 = A + B: where the hit section's sub and mids come from
    float subMix = 0.5f, midMix = 0.5f;   // A + B: how much is B (0 .. 1)
    float volDbA = 0.0f, volDbB = 0.0f;   // each sound's VOLUME (on top of auto-match)
    bool invA = false, invB = false;      // each sound's polarity
    bool widthLinked = false;             // V19: both widths move together
    float widthA = 1.0f, widthB = 1.0f;   // V11: each sound's stereo width: 0 mono, 1 as loaded, 2 twice as wide
    Detect detA, detB;                    // each sound's HIT DETECT
    // ---- BLEND (ring mod) ----
    float blStartMsA = 0.0f, blStartMsB = 0.0f;   // where each sound starts (after its own onset)
    float blLenA = 0.0f, blLenB = 0.0f;           // seconds, 0: all of it
    float dryA = 0.5f, dryB = 0.5f;               // how much of each sound is in the dry part
    float envA = 6.0f, envD = 120.0f, envS = 0.45f, envR = 300.0f;   // the ring mod's ADSR (ms, sustain 0..1)
    float ringMix = 0.65f;                         // dry -> ring
    float toneHz = 8000.0f;                        // low-pass on the ring (20 kHz: open)
    int ringHow = 0;                               // 0 RING A x B, 1 AM, 2 A x |B|
    Adsr adsrA, adsrB;                             // each sound's own volume shape in the blend
    // ---- INSTRUMENT ----
    Adsr stEnvA { 0.0f, 0.0f, 1.0f, 0.0f }, stEnvB { 0.0f, 0.0f, 1.0f, 0.0f };   // STITCH: each sound's own volume shape (flat: no change)
    Adsr amp { 0.0f, 0.0f, 1.0f, 30.0f };          // the played note's envelope (release: after the key is let go)
    int voiceMode = 1;                             // 0 POLY, 1 MONO, 2 LEGATO (overlapping notes don't restart the sound)
    float glideMs = 0.0f;                          // portamento time (0: off)
    int glideMode = 0;                             // 0 ALWAYS, 1 LEGATO ONLY (only overlapping notes glide)
    bool slide808 = false;                         // (V12: off; the button is gone, FL's slide notes come with the FL version) overlapping notes slide into each other (FL Studio: overlap the notes)
    float slideMs = 70.0f;                         // how long an 808 slide takes
    float bendRange = 2.0f;                        // pitch bend wheel / DAW pitch, semitones each way
    bool mpe = false;                              // MPE: notes on their own channels, each with its own bend (Ableton: Enable MPE Mode)
    bool playOut = true;                           // V12: let go of a note and the reverbs and delays play on (off: cut with the note)
    float mpeRange = 48.0f;                        // MPE per-note bend range, semitones
    float subSplitHz = 120.0f, midSplitHz = 1500.0f;
    Chain chainA, chainB, chainC;         // Sound A's, Sound B's, the combined sound's
    juce::ValueTree toTree() const;
    void fromTree (const juce::ValueTree&);
};

// The numbers the interface shows next to the result.
// BLEND, kept apart so the panel can redraw the blend instantly while Mix or the ADSR turns (mono, at the output rate)
struct BlendParts
{
    std::vector<float> a, b, ring;   // A's dry part, B's dry part, the ring part: before the ADSR and Mix
    double sr = 44100.0;
    float scale = 1.0f;              // what the effects on the blend and the level stage did to the peak
    float mix = 0, envA = 0, envD = 0, envS = 0, envR = 0, outputDb = 0;   // what this render used
    bool usedFor (const Settings&) const;
};

// V12: what a render measured, so the same sound can be made again for a note that is let go early (its levels and its seam stay where they were)
struct Measured
{
    bool known = false;
    int seam = 0, keep = 0, moved = 0, offset = 0;      // samples: where the body starts in its track, the hit's length, the body's slide, where the result's start is in the body's track
    float hitGain = 1, bodyGain = 1, peakA = 0, peakB = 0, peakRing = 0;
};
// how to render: all of it; or for a note let go at `stopAt` seconds, fading over `stopLen`; or without the parts that ring on
struct RenderPass { double stopAt = -1, stopLen = 0; bool noTails = false; const Measured* as = nullptr; };

struct RenderInfo
{
    Measured measured;
    double hitNoteHz = 0, bodyNoteHz = 0;   // detected (before shifting)
    float shiftA = 0, shiftB = 0;           // semitones applied to Sound A and Sound B (either mode)
    float hitShift = 0, bodyShift = 0;      // semitones applied
    float hitGainDb = 0, bodyGainDb = 0;    // auto-match + balance
    float keepMs = 0, bodyStartMs = 0;      // what was used (auto or set)
    float hitStartMs = 0;                   // where the hit starts in its file (ms), as used
    int stitchSample = 0;                   // where the seam is in the result
    double lengthS = 0;
    float peakDb = -100;                    // after the level stage (what plays and exports)
    float rawPeakDb = -100;                 // before it
    float levelDb = 0;                      // how much the level stage moved the peak (soft clip: what it took off)
    // BLEND: for each output sample, how much of what you hear is B (0 = all A, 1 = all B; the ring-modded part counts
    // as half of each). Smoothed over ~4 ms. The waveform colours itself from it: A's colour, B's colour, mixed like paint.
    std::shared_ptr<const std::vector<float>> mixB;
    std::shared_ptr<BlendParts> blendParts;   // BLEND only
    // the start of Sound A, Sound B and the combined sound as they go into their effects (the effect page's "before")
    std::array<std::shared_ptr<const juce::AudioBuffer<float>>, 3> beforeFx;
};
// The blend for these settings from its parts: the waveform (mono) and how much of it is B, sample by sample
void blendPreview (const BlendParts&, const Settings&, std::vector<float>& mono, std::vector<float>& weightsB);

// An edit on a waveform (Edison style). Times in seconds; paste inserts clip at `a` (replacing a..b when b > a).
struct Edit
{
    enum Type { remove, silence, fadeIn, fadeOut, insert, reverse };
    int type = remove;
    double a = 0, b = 0;
    std::shared_ptr<const juce::AudioBuffer<float>> clip;
    double clipRate = 44100.0;
    juce::ValueTree toTree() const;
    static Edit fromTree (const juce::ValueTree&);
};
void applyEdit (juce::AudioBuffer<float>&, double sampleRate, const Edit&);
juce::AudioBuffer<float> resampleBuffer (const juce::AudioBuffer<float>&, double fromRate, double toRate);

// Renders the stitched sound at the given sample rate. Thread-safe as long as each call gets its own copies.
juce::AudioBuffer<float> render (const Sound& a, const Sound& b, const Settings&, double sampleRate, RenderInfo* info = nullptr, const RenderPass& = {});

// Reads an audio file (WAV, AIFF, FLAC, MP3 where the system decodes it) into a Sound and analyses it.
bool loadSound (const juce::File&, Sound&, juce::String& error);
// The level stage. SOFT CLIP: untouched up to -6 dB, then a smooth curve that never passes -0.1 dB.
// NORMALIZE: one gain that puts the peak at -0.3 dB. OFF: nothing (a 24-bit file clips anything over 0 dB).
void applyLevel (juce::AudioBuffer<float>&, int mode, RenderInfo&);
float softClip (float x) noexcept;
// The same sound at another sample rate (a long, steep filter; nothing is lost up to 20 kHz)
juce::AudioBuffer<float> atRate (const juce::AudioBuffer<float>&, double from, double to);
bool writeWav (const juce::File&, const juce::AudioBuffer<float>&, double sampleRate, int bits);
}
