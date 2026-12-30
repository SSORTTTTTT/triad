#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <atomic>
#include <functional>
#include <memory>

// Sound Stitch's look for Triad (Thomas, 25 Dec 2026: "the same knobs, sliders, menus and colours as Sound Stitch").
// Nothing here is a copy: StitchBridge.cpp compiles against Sound Stitch's own code in SoundStitch/Source (Ui, Caps,
// NightIcons) and hands Triad its knobs, faders, colours, type and menus in plain JUCE terms, so Triad's files never
// include Sound Stitch's headers (Sound Stitch carries its own copy of Triad's Look.h, which would clash).
namespace stitch
{
void init();   // the black ("night") look, once per process

// ---- Colours (chosen in Sound Stitch's settings; never write a colour into a page) ----
juce::Colour page();        // the window, #050506
juce::Colour paper();       // the words (white); quiet words are paper() at 45 to 60 %
juce::Colour gridInk();     // fine lines and dots behind a wave or a curve
juce::Colour accent();      // what lights up that belongs to no band
juce::Colour display();     // the box behind a picture or a wave, about #08080a, corners 14
juce::Colour menuBack();    // menus, #131318, corners 14
juce::Colour menuLit (juce::Colour);   // a word lit in a menu
constexpr float displayCorner = 14.0f;

// ---- Type: Inter ----
juce::Font light (float height);                       // names, headings
juce::Font body (float height, bool medium = false);   // the rest

// ---- Knob: a turned metal cap seen from slightly above, light round it only as far as the value ----
// It is a juce::Slider: attach parameters as usual. Double-click: back to defaultValue. Right-click: type a value.
struct KnobStyle
{
    juce::Colour colour { 0xffb466e0 };
    float ring = 16.0f;             // the cap's radius
    bool large = true;              // name over the cap, value under it
    bool compact = false;           // the cap on the left, name and value beside it
    bool beside = false;            // name and value on the right of the cap
    bool leading = false;           // name and value always lit
    double defaultValue = 0.0;
};
std::unique_ptr<juce::Slider> makeKnob (const juce::String& name, std::function<juce::String (double)> format);
void styleKnob (juce::Slider&, const KnobStyle&);
bool openKnobCaret (juce::Slider&);                         // as if it had been clicked (tests, films)
void setKnobStops (juce::Slider&, std::function<int()> steps);   // (0.29.0) how many steps there are right now from one end to the other (0: none): drag and wheel go from one to the next
void setKnobTyped (juce::Slider&, std::function<bool (const juce::String&)>);   // reads what was typed over its value itself
void setKnobReset (juce::Slider&, std::function<void()>);                       // a double-click: this instead of its first value
void setKnobCaret (juce::Slider&, std::function<void()>);   // a little caret by its value: a click there opens this (note values)
void setKnobLit (juce::Slider&, bool);              // the light it has under the mouse, for one that does not take the mouse itself
void setKnobHoverForTests (juce::Slider&, float);   // (mockups: as if the mouse were on it)
// The page's own colours: background, panels and menus, knobs and sliders, displays, grid lines, text, accent (Sound Stitch's
// "Additional colors"). Changed here they are Triad's alone: nothing is written into Sound Stitch's settings.
using PageColours = std::array<juce::Colour, 7>;
PageColours pageColours();
void setPageColours (const PageColours&);
PageColours standardPageColours();                    // how it comes
PageColours sharedPageColours();                      // what Sound Stitch uses now
juce::StringArray soundPresetNames();                 // Sound Blend, Neon, Ice, Ember, then those saved in Sound Stitch
void soundPreset (const juce::String& name, std::array<juce::Colour, 3>& sounds, PageColours& page);
PageColours randomPageColours (juce::Random&);
void makeLegible (std::vector<juce::Colour>& sounds, PageColours& page, bool changeSounds, bool changePage);   // only as far as needed
void setSoundColoursForTests (juce::Colour first, juce::Colour second, juce::Colour together);   // (mockups: STYLE.md's)

// ---- Fader: a mixing-board cap with metal ends over a thin line of light ----
struct FaderStyle
{
    juce::Colour colour { 0xffb466e0 };
    bool showText = true;           // its name over the left end of the line, its value over the right end
    float capScale = 1.0f, textSize = 11.5f;
    double defaultValue = 0.0;
};
std::unique_ptr<juce::Slider> makeFader (const juce::String& name, std::function<juce::String (double)> format);
void styleFader (juce::Slider&, const FaderStyle&);
void setFaderHoverForTests (juce::Slider&, float);

// ---- Drawing, for Triad's own components ----
void drawKnob (juce::Graphics&, juce::Point<float> centre, float radius, float value, juce::Colour, float hover);
void drawFaderCap (juce::Graphics&, juce::Point<float> centre, float scale, float grow);
void drawFaderLine (juce::Graphics&, juce::Rectangle<float> track, float value, juce::Colour, float hover, float scale);
constexpr float knobGrow = 0.18f, capGrow = 0.22f;   // under the mouse: this much larger, only a little brighter
void drawGlow (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour, float alpha);   // a soft light (an on dot)
enum class Icon { gear, save, undo, redo, load, minus, plus };
void drawIcon (juce::Graphics&, juce::Rectangle<float>, Icon, juce::Colour);
// (0.25.0, his picks of 26 Dec: SoundStitch/STYLE.md) Undo and redo: 350, a big tip and a short tail; a light runs through it
// under the mouse, purple once on a click. makeUndo gives the button that moves; drawSign one that stands still.
std::unique_ptr<juce::Button> makeUndo (bool redo);
void drawSign (juce::Graphics&, juce::Rectangle<float>, bool redo, bool lit, float alpha = 1.0f);
// A word to step with (372: Prev, Next): seconds since the mouse came and since the click (below 0: none).
// Words that behave like Prev and Next (V15): under the mouse a bit larger with a light through the letters, clicked their colour
// runs through once. One for all the words a component draws itself; it repaints what `area` gives (none: all of it).
// Sound Stitch's own signs (0.26.0: "every sign the two share looks the same"): the gear turns, Save rises onto its line, a folder opens and an arrow drops into it.
enum class SignButton { gear, save, load };
class LitWords;
std::unique_ptr<juce::Button> makeSignButton (SignButton, const juce::String& hint);
void drawFigure (juce::Graphics&, juce::Rectangle<float>, float thick);   // Thomas's own figure
void drawPen (juce::Graphics&, juce::Point<float> centre, juce::Colour, float shown, double sinceOver);   // beside a name that can be typed (862): it comes up and nods
// The bar over the points selected in a grid (0.27.0, Thomas: "these are the icons needed in the section not those other ones"): the bin, 2x, 1/2, the two arrows and the two flips as they are in the
// row under the grid, a word or two under each, for the points selected; nothing behind them ("I want to be able to see the whole grid"). Where the grid is right-clicked (it was a drop-down menu until then) a row of words is there as well. Only they take the mouse.
class EditSigns final : public juce::Component, private juce::Timer
{
public:
    enum Do { remove = 0, twice, half, left, right, flipAcross, flipOver, selectAll, toGrid, paste, reset, count, icons = selectAll };
    float size = 1.0f;   // of the icons and their words: 1 in Triad Time (542), 0.8 in Triad's LFO tab (541; Thomas's picks of 27 December)
    static std::function<void (juce::Graphics&, int, juce::Point<float>, float, juce::Colour, double)> picture;   // draws one of the seven (Triad's own signs: ShapePanel.cpp)
    EditSigns();
    ~EditSigns() override;
    std::function<void (int)> onDo;
    std::function<bool (int)> can;   // else it is there, but faint
    std::function<bool (int)> has;   // else it is not there at all
    juce::Colour colour;
    void show (juce::Rectangle<float> plot, float fromX, float toX, const std::vector<juce::Point<float>>& points, bool words);   // (they stand where the fewest points are: the top, the foot or the middle)
    void hide();
    bool isShown() const noexcept { return shown; }
    bool covers (juce::Rectangle<float>) const;   // what is written there steps aside
    int layout() const { return shown ? juce::roundToInt (rows.getX() * 7.0f + rows.getY() * 131.0f) | 1 : 0; }   // (another number: they stand somewhere else)
    juce::Rectangle<float> spot (int) const;   // (tests, films)
    void settle();
    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    void timerCallback() override;
    int at (juce::Point<float>) const;
    void over (int);
    float editSize() const { return 10.0f + 1.8f * size; }
    float iconHigh() const { return 24.0f * size + editSize() * 1.45f + 8.0f; }
    float wordHigh() const { return editSize() * 2.1f; }
    juce::Rectangle<float> cell[count], rows, plot; float in = 0; bool shown = false; int place = 0, on = -1, pressed = -1; double last = 0, since = 0;
    std::unique_ptr<LitWords> lights;
};
class LitWords
{
public:
    LitWords (juce::Component&, int words);
    ~LitWords();
    void over (int which);                                 // -1: none
    void press (int which);
    float strength (int which) const;                      // 0..1: how much the mouse is on it
    double since (int which) const;                        // seconds since it came (under 0: it is not on it)
    void draw (juce::Graphics&, int which, juce::Rectangle<float> area, const juce::String& word, const juce::Font&, juce::Justification, juce::Colour rest, juce::Colour click, int side) const;
    void drawSoftly (juce::Graphics&, int which, juce::Rectangle<float> area, const juce::String& word, const juce::Font&, juce::Colour rest, juce::Colour click, float share) const;   // a name, not a button (as the one in Sound Stitch's header)
    std::function<juce::Rectangle<int>()> area;
    void advanceForTests (double seconds);
private:
    struct Lights; std::unique_ptr<Lights> lights;
};
void drawStepWord (juce::Graphics&, juce::Point<float> centre, const juce::String& word, float fontSize, int direction, float hover, double sinceHover, double sinceClick);
// The preset bar: the words Prev and Next (step), the name (click: the list), the dots under it.
std::unique_ptr<juce::Component> makePresetBar (std::function<void (int step)> onStep, std::function<void()> onName);
juce::Rectangle<int> presetBarSliding (const juce::Component& bar);   // where a name too long for it slides (empty: it fits)
float presetBarSlid (const juce::Component& bar);                     // how far it has slid (tests)
void setPresetBar (juce::Component&, const juce::String& name, int index);   // (another preset: its name slides in, the dot glides over)

// ---- The preset menu (575, 646, 647): search, sections, categories beside their presets, the effects inside (StitchPresets.cpp; only in Triad) ----
struct PresetFolder { struct Item { juce::String name; std::vector<juce::String> effects; int id = 0; bool heart = false; }; juce::String section, name; std::vector<Item> items; juce::String path; };   // section (0.27.0): Mix, Motion, Time, Mutations (0.29.0), User; path (0.28.0): of one's own folders, "Drums/808s", "" for the one everything is in
std::unique_ptr<juce::Component> makePresetMenu (juce::Component& bar, std::function<void (int id)> onPick, std::function<void (int id, bool)> onHeart = {});   // onHeart: a favorite now, or not any more
// One's own folders and presets (0.28.0, 719): what was asked for in the menu. newFolder: in the folder `path`; folderMenu, presetMenu: a right-click on one, at `at` (of the menu); movePreset: dragged into `path`.
struct PresetWish { enum Kind { newFolder, folderMenu, presetMenu, movePreset } kind = newFolder; juce::String path; int id = 0; juce::Point<int> at; };
void setPresetMenuWish (juce::Component&, std::function<void (const PresetWish&)>);
void refreshPresetMenu (juce::Component&, const std::vector<PresetFolder>&, const juce::String& show = {});   // it stays open where it is; show: a folder's path to go to
juce::Rectangle<float> presetMenuFolder (const juce::Component&, const juce::String& path, bool arrow = false);   // where a folder of one's own stands, or its arrow (empty: not seen now)
juce::Rectangle<float> presetMenuNewFolder (const juce::Component&);
juce::StringArray presetMenuEffects();   // those at the foot, in their order
void setPresetMenuAny (juce::Component&, bool any, std::function<void (bool)> changed);   // (0.29.0, 1598) which of the two words is chosen, and who remembers it
juce::Rectangle<float> presetMenuWith (const juce::Component&, bool only);   // (0.29.0) at the foot: "Presets only with", "Presets with"
juce::Rectangle<float> presetMenuMutate (const juce::Component&);  // (0.29.0) "Mutate preset", beside it (item id 4)
juce::Rectangle<float> presetMenuPencil (const juce::Component&, int item);   // (0.30.0) beside a preset of one's own, while the mouse is on it
juce::Rectangle<float> presetMenuClose (const juce::Component&);   // (0.29.0) its Close, in the corner
juce::String presetMenuChosen (const juce::Component&);     // the category chosen; one's own folder: "/" and its path
void siftPresetMenuHearts (juce::Component&, bool only);    // as if Favorites had been clicked
void heartPresetMenu (juce::Component&, int item);          // as if this one's heart had been
//   // an item's id; 1: Init, 2: show my folder, 3: reset everything, 4: mutate it
void openPresetMenu (juce::Component&, const std::vector<PresetFolder>&, const juce::String& current);
void closePresetMenu (juce::Component&);
bool isPresetMenuOpen (const juce::Component&);
void setPresetMenuCurrent (juce::Component&, const juce::String& name);
juce::Rectangle<float> presetMenuBox (const juce::Component&);
juce::Point<float> presetMenuSpot (const juce::Component&, int folder, int item, int section = -1);   // (tests, films) the middle of a category's row (All stands before them), of an item's (folder -1), of a section (0: Mix ...; 99: Everything), or of an effect at the foot (section 100 + which)
void siftPresetMenu (juce::Component&, const juce::StringArray& effects, const juce::String& typed);   // as if those were clicked on and that was typed
juce::StringArray presetMenuNames (const juce::Component&);                                             // the presets it shows

// ---- Hints (304): only the word, two to five of them, under what the mouse is on; its keys grey beside it ----
// setHint: what a control says. The words lie on the same black as round them: setSurface tells it for whatever stands on
// another one than the page (a menu's panel, a drawer, a grid).
void setHint (juce::Component&, const juce::String& word, const juce::String& keys = {});
juce::String hintOf (juce::Component&);                 // what it says now ("" when nothing)
void setSurface (juce::Component&, juce::Colour);
juce::Colour surfaceOf (const juce::Component*);
class Hints : public juce::Component                    // one over the whole window: the last child, as large as its parent
{
public:
    virtual void look (juce::Component* under, double seconds) = 0;   // (tests: as if the mouse were on it)
    virtual juce::String shown() const = 0;
    virtual float strength() const = 0;
};
std::unique_ptr<Hints> makeHints (juce::Component& window);
inline std::atomic<bool>& bandCornersOn() { static std::atomic<bool> on { true }; return on; }   // (Settings > Corners on bands, 0.31.0: "corners or no frame ... possible in the settings that you could turn it on or off")
inline std::atomic<bool>& framesOn() { static std::atomic<bool> on { true }; return on; }   // (Settings > Frame around selection, 0.29.0) the four corners round what is chosen in the preset menu, the plug-ins' and the shapes' menus; without them it is only lit
inline std::atomic<bool>& hintsOn() { static std::atomic<bool> on { true }; return on; }   // (Settings > Hints)

// ---- A value typed in: the hints' letters, no frame, the same black behind; the number in its colour while it is chosen ----
void typeLook (juce::TextEditor&, juce::Colour, juce::Justification = juce::Justification::centred, juce::Colour behind = {});
// A box to type into, over `area` of `parent`. Return, or a click elsewhere: done; Escape: as it was.
class TypeBox
{
public:
    void open (juce::Component& parent, juce::Rectangle<int> area, const juce::String& now, juce::Colour, juce::Justification, std::function<void (const juce::String&)> done);
    void close();
    juce::TextEditor* box() const noexcept { return typing ? editor.get() : nullptr; }
private:
    void finish (bool use);
    std::unique_ptr<juce::TextEditor> editor;
    std::function<void (const juce::String&)> onDone;
    bool typing = false;
};

// ---- Menus: dark, round corners, no edge, no lines; only the word under the mouse lights up ----
std::unique_ptr<juce::LookAndFeel_V4> makeMenuLook();
void setMenuColour (juce::Colour);   // the colour the next menu lights its words in (right before it opens)
}
