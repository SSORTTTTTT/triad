#pragma once
#include "UiCommon.h"
#include "Stitch/StitchBridge.h"
class TriadSettings;

// Triad's colours (0.26.0, Thomas: the settings of Sound Stitch, "10 different bands ... all going from left to right, and then additional
// colors"): one for each band, the page's own (as Sound Stitch's Additional colours) and Triad Time's two lines. Kept in Triad.settings; Triad Time
// and Triad Split go with Triad's until they are given their own; until something is changed here the page's are those Sound Stitch uses.
namespace triad::ui
{
struct LookColours
{
    std::array<juce::Colour, 10> bands = standardBandColours();
    stitch::PageColours page {};
    juce::Colour time, volume;
    juce::String name;                                        // the preset it is, or "Custom"
    static constexpr int numRoles = 9;                        // the page's seven, then Time's line and Volume's
    juce::Colour& role (int i) { return i < 7 ? page[(size_t) i] : i == 7 ? time : volume; }
    juce::Colour role (int i) const { return i < 7 ? page[(size_t) i] : i == 7 ? time : volume; }
    static juce::String roleName (int i);
    bool sameColours (const LookColours& o) const { return bands == o.bands && page == o.page && time == o.time && volume == o.volume; }
    juce::String toText() const;
    static LookColours fromText (const juce::String&);        // what it lacks: how it comes
};
LookColours standardLook();                                   // "Triad"
// Of the window that is drawn, or whose LookScope lives; else of this plug-in.
const LookColours& currentLook();
void applyLook (const LookColours&, bool save);               // every window that has these; saved: in the other plug-ins too. Triad Time and Triad Split have their own from then on
bool hasOwnLook (LookOwner);
void shareLook (LookOwner);                                   // Triad's again
LookOwner lookWornBy (LookOwner);                             // itself, or Triad when it has none of its own
LookOwner whoseLook();                                        // whose colours are in use now
// Other colours for as long as it lives, for a picture of the window in them (0.31.0): nothing is kept, no window is told.
struct TryLook { explicit TryLook (const LookColours&); ~TryLook(); TryLook (const TryLook&) = delete; TryLook& operator= (const TryLook&) = delete; private: struct Before; std::unique_ptr<Before> before; };
void syncLook (bool evenSo = false);   // evenSo: all settings were put back at once; the file's time is in whole seconds and may not tell                                              // follows what another plug-in changed
void applyDrawing (const TriadSettings&);             // the settings read while drawing: the sound's line (tall or short, how fast it falls), hints, pictures a second
juce::StringArray lookPresetNames();                          // Triad, Neon, Ice, Ember, Sound Stitch's saved ones, then Triad's own
LookColours lookPreset (const juce::String& name);
bool isOwnLookPreset (const juce::String& name);              // saved here: it can be taken away
bool saveLookPreset (const juce::String& name, const LookColours&);
void removeLookPreset (const juce::String& name);            // to the Trash when there is one
juce::String renameLookPreset (const juce::String& from, const juce::String& to);   // one saved here (0.31.0); the name it has now: "Blue 2" when there is a Blue already, the old one when it could not be done
LookColours randomLook (const LookColours&, bool bands, juce::Random&);   // new colours for the bands, or for the page
LookColours legibleLook (const LookColours&, bool bands);
}
