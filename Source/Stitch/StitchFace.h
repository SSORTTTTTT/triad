#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_data_structures/juce_data_structures.h>

// What a Sound Stitch effect shows (v24): its knobs' names and values, its types, its picture and its icon, all from
// Sound Stitch's own code (StitchFace.cpp has its headers; here is plain JUCE). The sound itself is LiveFx.
namespace triad::live
{
class Face
{
public:
    virtual ~Face() = default;
    static std::unique_ptr<Face> make (const juce::String& type);

    virtual int numKnobs() const = 0;
    virtual juce::String knobName (int) const = 0;                     // as it is for the type chosen
    virtual juce::String fixedName (int) const = 0;                    // the same whatever the type (the Matrix lists it)
    virtual juce::String knobText (int, float normalised) const = 0;
    virtual bool knobUsed (int) const = 0;                             // false: not there for this type
    virtual bool knobHidden (int) const = 0;                           // worked in the picture instead
    virtual bool knobToggle (int) const = 0;
    virtual bool knobTimed (int) const = 0;                            // can follow the song's tempo
    virtual float defaultNormalised (int) const = 0;
    // Any thread, no allocation: the plain value, or the note value's at this tempo (note 1..18; 0: as set).
    virtual float plain (int, float normalised, int note, double bpm) const = 0;
    virtual float normalise (int, float plain) const = 0;
    virtual std::vector<int> knobOrder() const = 0;
    virtual int mainKnob() const = 0;
    static juce::StringArray noteNames();                              // 1..21
    // 0.29.0 (Sound Stitch 1609): with a note value the knob turns from one to the next, 1/4, 1/8, 1/16 ..., and stays straight, dotted or triplet. Where that note stands on the knob (0..1), and which one stands there.
    virtual float notePlace (int knob, int note) const = 0;
    virtual int noteAt (int knob, float place, int like) const = 0;
    virtual bool typed (int knob, const juce::String& text, int& note, float& place) const = 0;   // what was typed over its value, "250 ms", "1/8 dotted", "2.4k"; false: not understood
    virtual float times() const { return 1.0f; }                       // (0.31.0) the Chorus's 60s: the speed one hears is so many times what its first knob, RATE, stands at. knobText and typed say and take that speed
    virtual int defaultNote (int /*knob*/) const { return 0; }         // (0.31.0) the note value a new one opens with (the Delay's time: 1/4); 0: none
    virtual int steps (int knob) const = 0;                            // it only stands at so many even steps (a number of voices); 0: anywhere
    static constexpr int noteSteps = 6;

    virtual juce::StringArray modes() const = 0;
    virtual std::vector<std::pair<juce::String, std::vector<int>>> modeGroups() const = 0;   // for the menu; a group may have no name
    virtual int mode() const = 0;
    virtual void chooseMode (int) = 0;                                 // from the menu (may set a knob: read them again)
    virtual int defaultMode() const = 0;

    virtual void set (int knob, float normalised) = 0;                 // the picture follows
    virtual float get (int knob) const = 0;
    virtual juce::ValueTree save() const = 0;
    virtual void load (const juce::ValueTree&) = 0;

    // The picture (nullptr: only knobs). onEdit: it was worked with the mouse (knobs, options or the tree changed).
    virtual juce::Component* picture (juce::Colour) = 0;
    virtual void refreshPicture() = 0;
    virtual void stepPicture (double /*seconds*/) {}                   // (films: from the first call on, its time passes only here)
    virtual void hear (const juce::AudioBuffer<float>& latest, double sampleRate) = 0;   // the last moment of sound, for pictures that show it
    std::function<int()> notesHeard;                                   // how many so far: the pictures with hits in them flash with each
    virtual void comesOut (const juce::AudioBuffer<float>&, int n, double rate) noexcept = 0;   // the audio thread (0.26.0): how loud its lows ... highs are (ss::Tones): the light under the Filter's line
    virtual float tone (int part) const noexcept = 0;                  // (0..7)
    std::function<float()> loudness;                                   // how loud it is right now (0..1): the Distortion's pictures move with it
    std::function<void()> onEdit;
    // Words under the picture (EQ: the band's type; Waveshaper: shapes to start from).
    virtual juce::StringArray extraWords() const { return {}; }
    virtual int extraLit() const { return -1; }
    virtual void extraChosen (int) {}
    virtual juce::String extraTitle() const { return {}; }
    virtual juce::Colour extraColour (juce::Colour otherwise) const { return otherwise; }
    // What is set with a click and no knob, for live::Effect::setOption (the EQ: is a band on, and its type). -1: no such option.
    virtual int option (int) const { return -1; }
    // The Convolve: which space, and a file of one's own.
    virtual juce::StringArray spaces() const { return {}; }
    virtual int space() const { return -1; }
    virtual juce::String spaceName() const { return {}; }
    virtual void chooseSpace (int) {}
    // The Multiband: each of its three lanes has a type of its own; the one on top (chooseMode) sets all three.
    virtual int lanes() const { return 0; }
    virtual int laneMode (int) const { return 0; }
    virtual void chooseLane (int /*lane*/, int /*mode*/) {}
    virtual bool knobQuiet (int) const { return false; }               // it does nothing in this type (Upward), so it stands there quietly
    virtual juce::Rectangle<int> laneArea (int) const { return {}; }   // in the picture
    std::function<int (float*, int)> laneLevels;                       // how loud the lanes were (live::Effect::laneLevels)
    virtual bool loadFile (const juce::File&, juce::String& whyNot) { whyNot = "Not here"; return false; }
    // 0.30.0 (Sound Stitch V18): the Delay and the Waveshaper have more knobs than fit beside a picture: they stand on pages ("Echo", "Sound"), and some of what can be chosen is a word, not a knob.
    virtual juce::StringArray pages() const { return {}; }
    virtual bool onPage (int /*knob*/, int /*page*/) const { return true; }
    struct Words { juce::String title, tail; juce::StringArray names, hints; std::vector<int> knobs; enum Look { plain, dirt, place, heads } look = plain; };   // one knob, several names: they are its values 0, 1, 2; otherwise each word turns a knob of its own on and off (a single one: "On", "Off")
    virtual std::vector<Words> wordsOn (int /*page*/) const { return {}; }                                // as they are for the type chosen
    // 0.32.0 (Sound Stitch V20): a knob with a switch of its own under its number (the Delay's Pitch): which one, -1: none. Turning the knob switches it on.
    virtual int switchOf (int /*knob*/) const { return -1; }
    // The Tape's heads stand beside the picture and move with it: how brightly one is lit right now, and the picture's own time.
    virtual float headHit (int) const { return 0.0f; }
    virtual double pictureTime() const { return 0.0; }
    virtual juce::Component* pagePicture (int /*page*/, juce::Colour c) { return picture (c); }
    // The Waveshaper: its curves, sixteen of a kind; they stand where the others have their types. shape(): -1: one's own, or a kind from before.
    virtual std::vector<std::pair<juce::String, juce::StringArray>> shapes() const { return {}; }
    virtual int shape() const { return -1; }
    virtual void chooseShape (int) {}
    virtual juce::String shapeWord() const { return {}; }
};
// One type of an effect as a small moving picture, with a sound that is made up for it (0.28.0: a click on the type's name shows them all). t: seconds.
void drawTypePicture (juce::Graphics&, juce::Rectangle<float>, const juce::String& type, int mode, juce::Colour, double t, bool beside = false);
// 0.29.0 (Sound Stitch 1611): the Convolve's spaces in a black panel, each with its own small waveform, under them Load your own. It stays open, so one goes from one to the next; a click beside it or Escape closes it.
// `line`: it opens upwards from there. onPick: 0 .. the space, -1 Load your own.
std::unique_ptr<juce::Component> makeSpacePanel (Face&, std::function<void (int)> onPick);
void openSpacePanel (juce::Component&, juce::Rectangle<float> line, juce::Colour);
bool isSpacePanelOpen (const juce::Component&); void closeSpacePanel (juce::Component&); juce::Rectangle<float> spacePanelCell (const juce::Component&, int i); int numSpaceOutlines();   // (tests, films)
bool drawsBeside (const juce::String& type);   // (0.29.0) its pictures cost so much that other threads draw them (beside = true: safe there)
void drawFxIcon (juce::Graphics&, juce::Rectangle<float>, const juce::String& type, juce::Colour);
}
