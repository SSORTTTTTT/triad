#pragma once
#include "LookColours.h"
#include "MovingIcons.h"
#include "MutateLights.h"
#include "SchemeChooser.h"
#include "ScanSkip.h"
#include "Settings.h"
#include "Stitch/StitchWidgets.h"
#include "Stitch/TurningNames.h"
#include "Updater.h"

// Triad's settings (0.26.0, Thomas: "the settings menu ... how it's laid out" in Sound Stitch, SettingsOverlay): one box in front of the window with
// three pages. Bands: the ten bands' colours. Additional colours: the page's and Triad Time's lines. More settings: the sound's line, tall or
// short, the plug-in list, everything else. All of it words that light up, sliders and pictures; every change is seen, and kept, at once.
class SettingsPanel final : public juce::Component, private juce::Timer
{
public:
    enum Page { bands = 0, colours, more, numPages };
    // What only the window it lies over can do.
    struct Window
    {
        std::function<void (double)> setScale;                   // the window's size
        std::function<void()> changed;                           // something that is drawn differently now
        std::function<void()> keepAsStart;                       // "My settings": what is open now
        std::function<void()> lookForPlugins, rescanPlugins, addFolder, configureList;   // the plug-in list (none: Triad Time, which has none)
        std::function<void (int)> hearClick;                     // the metronome's sound, once (none: no metronome)
        std::function<void()> takeColours;                      // what was set up once takes the colours in use now, at once (a picture in others: 0.31.0)
        std::function<std::vector<PluginCatalog::Bundle>()> bundles; std::function<void (const juce::StringArray&)> skip;   // (0.31.0) the plug-in files that were found; those never to be opened
        std::function<juce::String()> progress;                  // how far the looking is
    } window;
    enum class For { triad, time, split };                       // (Triad Time and Triad Split: only what they have)
    explicit SettingsPanel (For = For::triad);
    ~SettingsPanel() override { stopTimer(); }
    void open (Page p = bands);
    void close();
    void setPage (Page);
    Page getPage() const noexcept { return page; }
    void chooseColour (int);                                     // a band (page Bands) or a role
    int getChosen() const noexcept { return page == colours ? role : band; }
    static void apply (const TriadSettings&);                    // the choices that are read while drawing (the sound's line, hints ...)
    // Every word, by its name ("page:1", "colour:3", "waveforms:0", "window:next" ...): where it is, and as if clicked. Tests and films.
    juce::Rectangle<float> spot (const juce::String& id) const;
    juce::StringArray spotNames() const;
    bool press (const juce::String& id);
    void setBar (int bar, double value, bool finished);          // the sliders: 0..1
    juce::TextEditor* getTypingBox() const { return typing.box(); }
    std::function<double()> clockForFilms;
    static constexpr float boxWidth = 920.0f, boxHeight = 632.0f;

    void paint (juce::Graphics&) override;
    void resized() override { layout(); }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
private:
    struct Spot { juce::String id; juce::Rectangle<float> area; std::function<void()> click; juce::String hint; };
    struct Word { juce::String text; juce::Rectangle<float> area; float size; int style; int spot; bool right; };   // style 0 quiet name, 1 a choice, 2 chosen, 3 bright, 4 the heading
    struct Arrow { juce::Rectangle<float> area; int way, spot; };
    struct Bar { juce::Rectangle<float> line; juce::ColourGradient colours; double value = 0.0; std::function<void (double, bool)> set; juce::String name; };
    void timerCallback() override;
    void layout();
    void layoutColours (float x, float top), layoutMore (float x, float top), layoutOptions (float x, float y), layoutUpdates (float x1, float y1, float x2, float y2);
    juce::Rectangle<float> frame() const;
    int find (juce::Point<float>) const;
    int barAt (juce::Point<float>) const;
    double clock() const { return clockForFilms ? clockForFilms() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
    juce::Colour chosenColour() const;
    void setColour (juce::Colour, bool finished);
    void use (const triad::ui::LookColours&, bool finished);
    void typeHex(), typeName(), openSchemes(); juce::Image pictureIn (const triad::ui::LookColours&, int width, int height);
    void paintBands (juce::Graphics&, double t) const;           // mountains, their light adding up where they cross (his pick 103)
    void paintRole (juce::Graphics&, juce::Rectangle<float>, int, bool on, float over, double t) const;
    juce::SharedResourcePointer<TriadSettings> settings;
    juce::SharedResourcePointer<triad::Updater> updater; juce::String shownOffer; int shownStep = -1; void useUpdater(); juce::String updateHint() const;   // (0.27.0)
    const triad::ui::LookOwner owner;                                       // whose colours these are: Triad Time and Triad Split can have their own
    const bool forTime, forSplit;                                // (forTime: not Triad itself)
    Page page = bands;
    int band = 0, role = 6, hot = -1, held = -1;
    float hue = 0.0f, strength = 0.0f, bright = 0.0f;            // of the chosen colour (kept, so a grey keeps its hue while it is dragged)
    std::vector<Spot> spots; std::vector<Word> words; std::vector<Arrow> arrows; std::vector<Bar> bars; std::vector<std::pair<juce::Rectangle<float>, int>> blocks;
    juce::Rectangle<float> schemeDots;
    juce::Rectangle<float> hexArea; float ruleY = 0.0f; bool sure = false;
    // Save settings, Revert and Initialize on the top line (0.28.0, 716). asOpened: what Revert goes back to as long as nothing was saved.
    void layoutKeep (float right, float y), putBack (const juce::String& all); juce::String asOpened; double keptAt = -10.0; bool shownKept = false;
    triad::stitch::TurningNames clickNames { "The count-in's sound" };
    juce::String shownProgress;
    stitch::LitWords lights { *this, 1 };
    // Colour, Strength and Brightness drive to where a preset, chance or another colour sends them, as motorised faders; the one in the hand follows the hand.
    std::array<triad::stitch::Motor, 3> motors; std::array<double, 3> goals {}, places {}; juce::String goalsOf; void sendBars(), drive();
    juce::VBlankAttachment driving { this, [this] (double) { drive(); } };
    stitch::TypeBox typing; bool naming = false;                 // (naming: a pen beside it)
    std::unique_ptr<juce::Button> folderSign { stitch::makeSignButton (stitch::SignButton::load, "Plug-ins kept elsewhere") };   // beside "Add a folder"
    struct Die final : triad::moving::DiceButton { Die() : DiceButton ("Randomize") {} void paintButton (juce::Graphics& g, bool, bool) override { const auto r = getLocalBounds().toFloat(); paintDice (g, r.withSizeKeepingCentre (23.0f, 23.0f)); } } die;   // (as large as the words beside it)
    double progressAt = 0.0;
public:
    triad::ui::SchemeChooser schemes;                            // (0.31.0, 958) over the page: the color schemes, as small pictures of the window
    triad::ui::ScanSkip scanSkip;                                // (0.31.0) over the page: plug-ins that are never opened when Triad looks for plug-ins
    triad::mutate::LightChooser mutateLights;                    // (0.29.0, 893) over the page: which light a mutation has
};
