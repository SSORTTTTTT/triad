#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "Triad/UiCommon.h"
#include "Triad/Look.h"
#include "Triad/Theme.h"
#include "Engine.h"

// Sound Stitch's look (the mockups): dark panels with a coloured stripe, condensed headings, small mono labels and
// round arc knobs. The interface colours follow the Triad theme (Theme.h, copied from Triad as it is); Sound A, Sound B
// and the combined sound have colours of their own, with presets you can name and save.
namespace ss::ui
{
// ---- Fonts ----
juce::Font heading (float height);                  // condensed bold (Fira Sans Bold, narrowed)
juce::Font body (float height, bool medium = false);
juce::Font mono (float height, bool bold = false);

// ---- Colours ----
struct SoundColours
{
    juce::Colour a { 0xff9bd85c }, b { 0xff67c6b8 }, c { 0xffe8b15c };
    juce::Colour operator[] (int i) const { return i == 0 ? a : (i == 1 ? b : c); }
};
SoundColours& soundColours();
juce::StringArray colourPresetNames();               // built-ins first ("Sound Blend", "Neon", "Ice", "Ember"), then saved ones
SoundColours colourPreset (const juce::String& name);
juce::String currentColourPreset();
void applyColours (const SoundColours&, const juce::String& presetName);   // stored for every Sound Stitch
bool saveColourPreset (const juce::String& name);
bool deleteColourPreset (const juce::String& name);
juce::PropertiesFile& prefs();                       // ~/Library/Application Support/Sound Stitch/SoundStitch.settings

// The interface colours, from the Triad theme of the moment.
juce::Colour page();        // the window behind the panels
juce::Colour card();        // a panel
juce::Colour control();     // a button, a row
juce::Colour field();       // a waveform box, an input
juce::Colour line();        // outlines
juce::Colour text();
juce::Colour dim();
juce::Colour ink();         // dark text on a bright fill

void drawCard (juce::Graphics&, juce::Rectangle<float>, juce::Colour stripe, bool strong);
void drawTag (juce::Graphics&, juce::Rectangle<float>, const juce::String&, juce::Colour);

// ---- Widgets ----
// A round knob with an arc (the mockups'): its name above, its value below. Double-click: back to default.
class ArcKnob final : public juce::Slider
{
public:
    ArcKnob (const juce::String& name, std::function<juce::String (double)> format);
    juce::Colour colour { 0xff9bd85c };
    std::function<juce::String (double)> format;
    void paint (juce::Graphics&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    double defaultValue = 0.0;
    std::function<void()> onReset;   // double-click: this instead of the default value (e.g. back to auto)
};

// A flat button in the mockups' style: mono text; `lit` fills it with its colour.
class FlatButton final : public juce::Button
{
public:
    explicit FlatButton (const juce::String& text, juce::Colour lit = juce::Colour (0xffe8b15c));
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::Colour litColour;
    bool lit = false, tinted = false, bigText = false, dashed = false;
    float textSize = 12.0f;
};

// A row of choices (Auto | Manual, A | B, 2 bands | 3 bands).
class Segmented final : public juce::Component
{
public:
    Segmented (juce::StringArray options, juce::Colour);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void setSelected (int, bool notify = false);
    int getSelected() const noexcept { return selected; }
    std::function<void (int)> onChange;
    juce::Colour colour;
    juce::StringArray options;
private:
    int selected = 0;
};

// An on/off switch with a title and a line under it (Auto-match volume, Phase align).
class SwitchCard final : public juce::Component
{
public:
    SwitchCard (const juce::String& title, juce::Colour);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool on = true;
    juce::String title, detail;
    juce::Colour colour;
    std::function<void (bool)> onChange;
};

// ---- The waveform (Edison-style): zooms from the whole sound down to single samples, shows zero crossings when close,
// and has cut lines you drag (snapping to the nearest zero crossing).
class WaveView final : public juce::Component
{
public:
    WaveView();
    void setAudio (const juce::AudioBuffer<float>* audio, double sampleRate);
    struct Marker
    {
        double pos = 0;            // samples
        juce::Colour colour;
        juce::String label;
        bool draggable = true;
    };
    std::vector<Marker> markers;
    struct Shade { double from = 0, to = 0; juce::Colour colour; };
    std::vector<Shade> shades;
    struct Fade { double from = 0, to = 0; bool out = true; };   // drawn dashed
    std::vector<Fade> fades;
    // Colour runs: the waveform drawn in colour A up to `split`, colour B after (the combined sound).
    juce::Colour colour { 0xff9bd85c }, colourAfter;
    double split = -1;
    double playhead = -1;          // samples
    bool snapToZero = true, showRuler = false;
    std::function<void (int markerIndex, double samples)> onMarkerMoved;
    std::function<void()> onDoubleClick;

    void setView (double start, double end);   // samples
    void zoomAround (double centre, double factor);
    void zoomIn()  { zoomAround (viewCentre(), 0.5); }
    void zoomOut() { zoomAround (viewCentre(), 2.0); }
    void showAll();
    double viewCentre() const { return (viewStart + viewEnd) * 0.5; }
    double getViewStart() const noexcept { return viewStart; }
    double getViewEnd() const noexcept { return viewEnd; }
    juce::String zoomText() const;   // "8x", "1 sample"

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMagnify (const juce::MouseEvent&, float scale) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    double xToSample (float x) const;
    float sampleToX (double s) const;
    int markerAt (float x) const;
    float sampleAt (int i) const;
    const juce::AudioBuffer<float>* audio = nullptr;
    double rate = 44100.0, viewStart = 0, viewEnd = 1;
    int dragging = -1;
    double panAnchor = 0, panStart = 0;
};

// ---- An EQ curve with numbered nodes (EQ Eight's numbering, in a small Kilohearts-size box) ----
class EqGraph final : public juce::Component
{
public:
    EqGraph();
    EqEffect* eq = nullptr;
    juce::Colour colour;
    std::function<void()> onChange, onSelect;
    bool compact = false;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    float freqToX (double f) const;
    double xToFreq (float x) const;
    float dbToY (double db) const;
    double yToDb (float y) const;
    juce::Point<float> nodePos (int band) const;
    int dragging = -1;
};

// ---- A splitter's bands as filter curves (small in the chain, large with SEE SPECTRUM) ----
class SplitterGraph final : public juce::Component
{
public:
    SplitterGraph();
    SplitterEffect* splitter = nullptr;
    bool large = false;
    std::function<void()> onChange;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = -1; }
private:
    float freqToX (double f) const;
    double xToFreq (float x) const;
    juce::Rectangle<float> plot() const;
    int dragging = -1;
};

juce::Colour bandColour (int band);   // LOW / MID / HIGH: Triad's band colours
juce::String formatHz (double hz);
}
