#pragma once
#include <array>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Triad/UiCommon.h"
#include "Triad/Look.h"
#include "Triad/Theme.h"
#include "Engine.h"
#include "WordLight.h"
#include "Motor.h"

// Sound Stitch's look (the mockups): dark panels with a coloured stripe, condensed headings, small mono labels and
// round arc knobs. The interface colours follow the Triad theme (Theme.h, copied from Triad as it is); Sound A, Sound B
// and the combined sound have colours of their own, with presets you can name and save.
namespace ss::ui
{
// ---- Fonts ----
juce::Font heading (float height);                  // condensed bold (Fira Sans Bold, narrowed)
juce::Font body (float height, bool medium = false);
juce::Font mono (float height, bool bold = false);
juce::Font light (float height);                    // the look's light weight (big numbers, titles)

// ---- Looks ----
// Classic is the original (its colours follow the Triad theme). The others carry their own colours, type, lighting,
// knobs and waveforms: Graphite (charcoal, white light, waveforms as fine particles), Halo (deep blue-black, each
// sound's colour as light), Porcelain (light, soft shadows).
struct LookSpec
{
    juce::String name;
    juce::Colour page, card, cardTop, control, field, line, text, dim, ink;
    float radius = 9.0f;        // panel corners
    bool particles = false;     // waveforms as a cloud of fine particles
    bool glow = false;          // light around lines, arcs and the lit things
    bool light = false;         // a light look
    float tint = 1.0f;          // how much of each sound's own colour the waveforms and knobs take (0: white light)
};
int lookId();                                        // 0 Classic, 1 Graphite, 2 Halo, 3 Porcelain, 4 Studio (the default)
void setLook (int);
juce::StringArray lookNames();
const LookSpec& look();
bool& nightMode();                                    // the black theme (no outlines, one deep black): on by default
bool night();                                        // the black theme is showing (night mode, in the Studio look)
bool& nightOldWidgetsForMockups();                   // (the mockup renderer: the black page with the old widgets, which it draws over)
bool colourLight();                                  // Halo, Studio: light in the sounds' colours
bool whitePills();                                   // Graphite, Studio: selected switches are white pills
juce::Colour lookColour (juce::Colour soundColour);  // a sound's colour as this look draws it
juce::String lookText (const juce::String&);         // Classic: as written; the others: "HIT DETECT" -> "Hit detect"
void drawGlow (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour, float alpha);
void drawIconForSheet (juce::Graphics&, juce::Rectangle<float>, int icon, juce::Colour, bool flipped);
void drawBasicIcon (juce::Graphics&, juce::Rectangle<float>, int icon, juce::Colour);   // gear, floppy, undo... as the buttons draw them (mockups)   // the icon sheet (choosing icons)
void relayoutAll (juce::Component&);
// Two colours mixed like paint (on the red-yellow-blue wheel): red + blue = purple, blue + yellow = green,
// red + yellow = orange. t = 0 gives a, 1 gives b.
juce::Colour paintMix (juce::Colour a, juce::Colour b, float t);
void backlight (juce::Graphics&, juce::Component& parent);   // the looks: soft light behind the parent's buttons and switches                 // after a look change: every component lays itself out and redraws

// ---- Colours ----
struct NightColours;
struct SoundColours
{
    juce::Colour a { 0xffe4574e }, b { 0xff5fb3d9 }, c { 0xffb466e0 };
    juce::Colour operator[] (int i) const { return i == 0 ? a : (i == 1 ? b : c); }
};
SoundColours& soundColours();
juce::StringArray colourPresetNames();               // built-ins first ("Sound Blend", "Neon", "Ice", "Ember"), then saved ones
SoundColours colourPreset (const juce::String& name);
NightColours nightPreset (const juce::String& name);     // the additional colours saved with it (or how it comes)
juce::String currentColourPreset();
void applyColours (const SoundColours&, const juce::String& presetName);   // stored for every Sound Stitch
bool saveColourPreset (const juce::String& name);
bool deleteColourPreset (const juce::String& name);
// what the keys are called on this computer
#if JUCE_WINDOWS
 #define SS_CMD "Ctrl"
 #define SS_ALT "Alt"
#else
 #define SS_CMD "Cmd"
 #define SS_ALT "Option"
#endif
juce::PropertiesFile& prefs();                       // ~/Library/Application Support/Sound Stitch/SoundStitch.settings

// The interface colours, from the Triad theme of the moment.
// ---- the settings' "Additional colours": everything on the page that is not one of the three sounds ----
struct NightColours
{
    enum Role { background, panels, knobs, displays, gridLines, text, accent, count };
    std::array<juce::Colour, count> c;
    juce::Colour& operator[] (int i) { return c[(size_t) i]; } const juce::Colour& operator[] (int i) const { return c[(size_t) i]; }
    bool operator== (const NightColours& o) const { return c == o.c; }
};
NightColours standardNight();                       // how it comes (a clear accent: Combined's colour)
NightColours& nightColours();
void applyNight (const NightColours&, bool save = true);
const char* nightRoleName (int role);
juce::Colour paper();       // the words (white unless chosen otherwise)
juce::Colour gridInk();     // the fine lines and dots behind a wave or a curve
juce::Colour accent();      // what lights up that belongs to no sound
juce::Colour display();     // the box behind a picture or a wave
juce::Colour slab (float up = 0);   // a row, a card (up: held or under the mouse)
float contrastOf (juce::Colour, juce::Colour);
// so everything can be read: the words, the lines and the sounds' colours move away from what is behind them, only as far as needed
void makeLegible (SoundColours&, NightColours&, bool sounds, bool rest);
SoundColours randomSounds (juce::Random&);
NightColours randomNight (juce::Random&);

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

// A small arrow to step with: left (-1) or right (1). Lights up under the mouse.
struct StepArrow final : public juce::Component
{
    explicit StepArrow (int d) : dir (d) { setRepaintsOnMouseActivity (true); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && ! e.mods.isPopupMenu() && onStep) onStep (dir); }
    const int dir; juce::Colour colour { 0xffb466e0 }; std::function<void (int)> onStep;
};
// The window's look: Triad's (Classic), or menus, dropdowns and tooltips in the chosen look. Menus fade in with the display.
class StitchLook final : public triad::ui::TriadLook
{
public:
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackgroundWithOptions (juce::Graphics&, int width, int height, const juce::PopupMenu::Options&) override;
    void drawPopupMenuItemWithOptions (juce::Graphics&, const juce::Rectangle<int>& area, bool isHighlighted,
                                       const juce::PopupMenu::Item&, const juce::PopupMenu::Options&) override;
    void drawPopupMenuSectionHeaderWithOptions (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&, const juce::PopupMenu::Options&) override;
    void getIdealPopupMenuItemSizeWithOptions (const juce::String& text, bool isSeparator, int standardMenuItemHeight,
                                               int& idealWidth, int& idealHeight, const juce::PopupMenu::Options&) override;
    int getPopupMenuBorderSizeWithOptions (const juce::PopupMenu::Options&) override;
    void preparePopupMenuWindow (juce::Component&) override;
    // V12: every menu is the same quiet box: dark, round, no edge; only the word under the mouse lights up, in the colour of what it belongs to
    int getMenuWindowFlags() override;
    juce::Component* getParentComponentForMenuOptions (const juce::PopupMenu::Options&) override;
    int getPopupMenuColumnSeparatorWidthWithOptions (const juce::PopupMenu::Options&) override;
    void drawPopupMenuColumnSeparatorWithOptions (juce::Graphics&, const juce::Rectangle<int>&, const juce::PopupMenu::Options&) override;
    void getIdealPopupMenuSectionHeaderSizeWithOptions (const juce::String&, int standardMenuItemHeight, int& idealWidth, int& idealHeight, const juce::PopupMenu::Options&) override;
    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu (juce::ComboBox&, juce::Label&) override;
    void drawLabel (juce::Graphics&, juce::Label&) override;
    void drawAlertBox (juce::Graphics&, juce::AlertWindow&, const juce::Rectangle<int>& textArea, juce::TextLayout&) override;
    juce::Font getAlertWindowTitleFont() override;
    juce::Font getAlertWindowMessageFont() override;
    juce::Font getAlertWindowFont() override;
    int getAlertWindowButtonHeight() override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
    void applyLook();   // the colours JUCE's own widgets take (text boxes, dropdowns, menus) for the chosen look
};
// The colour that lights up in the next menu (a sound's own, else the combined sound's). Set it right before a menu opens.
juce::Colour& menuColour();
juce::Component*& menuHostForTests();                 // (no screen: the menus open inside this component)
const juce::Colour menuBox { 0xff131318 };              // (as it comes; what is chosen in the settings: nightColours())
juce::Colour menuBack();
juce::Colour menuLit (juce::Colour);
// A question or a message in a window of the menus' look.
juce::AlertWindow* question (juce::Component& from, const juce::String& title, const juce::String& message);
void say (juce::Component& from, const juce::String& message);
// Draws a menu, open, into an image (the snapshots: what the menu looks like without opening a window).
juce::Image menuPicture (juce::LookAndFeel&, const juce::PopupMenu&, int width, float scale, int highlighted);

// ---- Widgets ----
// A round knob with an arc (the mockups'): its name above, its value below. Double-click: back to default.
// Something that eases between 0 and 1 (a hover, a flip): it runs only while it moves.
class Ease final : private juce::Timer
{
public:
    explicit Ease (std::function<void()> step, float seconds = 0.16f) : onStep (std::move (step)), secs (seconds) {}
    float value = 0.0f;
    float shaped() const noexcept { return value * value * (3.0f - 2.0f * value); }
    void to (float v) { if (juce::approximatelyEqual (v, target)) return; target = v; last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); }
    void jump (float v) { target = value = v; stopTimer(); }
    float goal() const noexcept { return target; }
private:
    void timerCallback() override
    {
        const double now = juce::Time::getMillisecondCounterHiRes();
        const float d = (float) juce::jlimit (0.0, 0.05, (now - last) * 0.001) / secs;
        last = now;
        value = target > value ? juce::jmin (target, value + d) : juce::jmax (target, value - d);
        if (juce::approximatelyEqual (value, target)) stopTimer();
        if (onStep) onStep();
    }
    std::function<void()> onStep;
    const float secs;
    float target = 0.0f;
    double last = 0.0;
};

class ArcKnob final : public juce::Slider
{
public:
    ArcKnob (const juce::String& name, std::function<juce::String (double)> format);
    juce::Colour colour { 0xff9bd85c };
    std::function<juce::String (double)> format;
    void paint (juce::Graphics&) override;
    void paintLook (juce::Graphics&);
    float idealCompactWidth() const;   // the looks' slim knob: ring + its name or value, whichever is wider, uncut
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;          // right-click: type a value
    void startTyping();
    void finishTyping (bool apply);
    juce::TextEditor* typingBox() const { return typing.get(); }
    void mouseEnter (const juce::MouseEvent&) override;         // night: it grows a little, its name and value light up
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool large = false;              // night, the effect page: a big ring, the name over it and the value under it
    float ring = 27.0f;              // ...and that ring's radius
    bool leading = false;            // ...the effect's main knob: its name and value always lit
    bool beside = false;             // V12: name and value on the right of the ring (Multiband's three gains)
    std::function<void()> onCaret;   // V12: a time: the little caret by its value (or a double-click on it) opens the note values
    std::function<int()> stops;      // V17.0.1: how many steps there are right now from one end to the other (note values, a number of voices); 0: none. Scrolling goes one step at a time
    std::function<bool (const juce::String&)> onTyped;   // reads what was typed itself; false: not understood
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; double snapValue (double v, DragMode m) override { const int n = stops ? stops() : 0; return n > 0 && m != notDragging ? proportionOfLengthToValue (std::round (valueToProportionOfLength (v) * n) / n) : v; }
    Ease hover { [this] { repaint(); } };
    bool compact = false;            // the looks' small form: the ring on the left, name and value beside it
    bool heldForTests = false;       // (the tests: behave as if a hand is on it, like a mouse drag)
    double defaultValue = 0.0;
    std::function<void()> onReset;   // double-click: this instead of the default value (e.g. back to auto)
    juce::String note;               // a small line under the value ("auto", "was 46 ms", "1-250 ms")
    juce::Colour noteColour;
private:
    std::unique_ptr<juce::TextEditor> typing; float rolled = 0; double rolledAt = 0;
    juce::Rectangle<float> valueArea;   // where the value is drawn (the typing box goes there)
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
    bool leftAlign = false;   // night: the word starts at the left edge (a column of words)
    std::function<void (juce::Graphics&, juce::Rectangle<float>, bool over)> drawOwn;   // night: somebody else draws it
    // an icon instead of the text (the text stays as its name / tooltip); bare: no button box, just the icon (it glows on hover)
    enum Icon { noIcon = 0, gear, floppy, undo, redo, load, minus, plus,
                // options being chosen (icon sheet): sound files / load, and the polarity flip
                loadWave, loadTray, loadFolder, loadFile, loadInto, loadStack,
                polSine, polSineBar, polMirror, polPhi };
    int icon = noIcon;
    bool bare = false;
    Ease hover { [this] { repaint(); }, 0.22f };   // night: the folder's copies stack out behind it
    Ease turn { [this] { repaint(); }, 0.50f };    // V15: the gear turns
    Ease land { [this] { repaint(); }, 0.95f };    // V15 (891): Save rises and slides down onto a line
    bool glowPill = false;   // night: always drawn lit (a soft halo, a quiet fill, its word in colour): the card's Auto / Set by hand
    void buttonStateChanged() override; void clicked() override;
private:
    WordLights light { *this };
    bool isWord() const { return icon == noIcon && drawOwn == nullptr; }
};

// Flip polarity: a wave with an up / down arrow; flipped, the wave is drawn upside down and lit.
class PolarityButton final : public juce::Button, private juce::Timer
{
public:
    PolarityButton() : juce::Button ("Flip polarity") { setMouseCursor (juce::MouseCursor::PointingHandCursor); setTooltip ("Flip polarity (turn the wave upside down)"); }
    bool flipped = false;
    juce::Colour litColour { 0xffe8b15c };
    Ease flip { [this] { repaint(); }, 0.35f };    // night: the wave crossfades into its mirror
    void paintButton (juce::Graphics&, bool over, bool down) override; void buttonStateChanged() override; float swing() const; bool swinging() const { return since >= 0.0; }
private:
    void timerCallback() override; double since = -1.0;
};

// V19 (30 Dec, 07:19; 1793): makes a sound as loud as the other one. Two bars, one lower than the other; under the mouse they come to the same height
// (V20 mock-ups of 30 Dec, 16:05, until he has picked: how much larger the words are, 1 to 1.3; where the bottom bar's levels stand; how the switches of the Stitch sliders look)
inline float more (float size) { return size * 1.2f; }   // (his picks, 30 Dec, 16:49: 20 % larger; Balance, Mix, Output and the FX page 30 %)
inline float most (float size) { return size * 1.3f; }
constexpr float barLarge = 1.4f;   // V20 (31 Dec, 00:23): Balance, Mix and Output 40 % larger (1809)
constexpr float barWord = 22.0f;                          // every word of the bottom bar, on every page
// "all the text on the same line": a word is put by the line it stands on, not by the middle of its box
inline float middleOn (const juce::Font& f, float line) { return line - f.getAscent() + f.getHeight() * 0.5f; }
inline juce::Rectangle<float> onLine (juce::Rectangle<float> r, const juce::Font& f, float line) { const float h = f.getHeight() * 1.5f; return { r.getX(), middleOn (f, line) - h * 0.5f, r.getWidth(), h }; }
constexpr float signHigh = 72.0f, signAt = 25.0f, signFoot = 14.0f;   // a sign with its word under it: how high, where the middle of the sign is, how far over its foot the word's line is
class MatchButton final : public juce::Button
{
public:
    MatchButton() : juce::Button ("Match loudness") { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    juce::Colour mine, theirs; bool leftMine = true; float size = 18.0f;   // V20 (1795): in the bottom bar, its word as large as Soft clip
    Ease near { [this] { repaint(); }, 0.32f }, flash { [this] { repaint(); }, 0.55f };
    void clicked() override { flash.jump (1.0f); flash.to (0.0f); } void buttonStateChanged() override { near.to (isOver() || isDown() ? 1.0f : 0.0f); } void paintButton (juce::Graphics&, bool, bool) override;
};
// V19 (30 Dec, 07:19; 1798): a chain. Closed and lit: both sounds' widths move together
class LinkButton final : public juce::Button
{
public:
    LinkButton() : juce::Button ("Link the widths") { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    bool on = false; juce::Colour colour; Ease near { [this] { repaint(); }, 0.2f }, shut { [this] { repaint(); }, 0.3f };
    void buttonStateChanged() override { near.to (isOver() || isDown() ? 1.0f : 0.0f); } void paintButton (juce::Graphics&, bool, bool) override;
};

// A row of choices (Auto | Manual, A | B, 2 bands | 3 bands).
class Segmented final : public juce::Component, public juce::SettableTooltipClient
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
    juce::StringArray shown;          // night: the words drawn (when they differ from lookText (option))
    float nightFont = 14.5f;
    bool column = false;              // night: the words under each other, left-aligned, no padding
    float columnStep = 16.0f;
    std::vector<ChoiceSign> signs;   // V15: a sign over each word, as large as Poly, Mono and Legato (they stand 'tight' apart)
    float tight = 0.0f;              // V12: over 0: side by side with this much room between the words, starting at the very left
    float idealNightWidth() const;    // night: each choice as wide as its word, side by side
    juce::Rectangle<float> nightSegment (int index) const; float signSize = 1.0f;   // V20: its signs larger than their words ask for
    float beforeW = 0.0f, aboveH = 0.0f; std::function<void (juce::Graphics&, juce::Rectangle<float>, int, juce::Colour, double)> before;   // V20: a small picture before every word (the last: how long the mouse has been on it, -1: it is not)
private:
    int selected = 0;
    int hovered = -1;
    WordLights light { *this, 4 };
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
};

// Night: a button drawn as one of the picked icons with its word beside it (the top bar's tabs, Advanced, Swap, undo /
// redo, Drag to DAW, Export). Hovered, the icon animates (the GIFs); selected, it sits lit in a soft halo.
class NightButton final : public juce::Button, private juce::Timer
{
public:
    NightButton (const juce::String& word, int icon);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    int icon;
    float fontSize = 16.0f, iconW = 30.0f, iconH = 24.0f, gap = 10.0f; float iconDown = 14.0f; bool solid = false;   // solid: white, as Export is
    bool selected = false, later = false, lit = false;   // later: not made yet (dimmed); lit: the main action (Export)
    bool showWord = true, under = false;   // under (V15): the word under the icon, as large as every other choice's
    float idealWidth() const;
    double hoverTime() const;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void clicked() override;
private:
    void timerCallback() override;
    double hoverStart = -1.0, clickAt = -1.0, chosenAt = -1.0; float signHover = 0.0f; WordLights light { *this };
};
// V15: a word one can click, in any size and colour
class WordButton final : public juce::Button
{
public:
    explicit WordButton (const juce::String& word) : juce::Button (word) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    juce::Font font { juce::FontOptions (14.0f) }; juce::Colour rest { juce::Colours::white }, click { juce::Colours::white }; juce::Justification just { juce::Justification::centredLeft };
    float idealWidth() const { return juce::GlyphArrangement::getStringWidth (font, getButtonText()); }
    std::function<void()> onMenu;                        // the right mouse button
    void paintButton (juce::Graphics& g, bool, bool) override { const auto r = getLocalBounds().toFloat(); drawLitWord (g, r, getButtonText(), font, just, rest, click, wordSide (*this, r.getCentreX()), light[0]); }
    void buttonStateChanged() override { light.over (isOver() || isDown() ? 0 : -1); } void clicked() override { light.press (0); }
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onMenu) onMenu(); return; } juce::Button::mouseDown (e); }
private:
    WordLights light { *this };
};

// Night: a slider with a mixer-fader cap (the strips' volumes, Balance, Output, the envelopes). Its name sits over the
// left end of the track and its value over the right, unless they are off.
class Fader final : public juce::Slider
{
public:
    Fader (const juce::String& name, std::function<juce::String (double)> format);
    std::function<juce::String (double)> format;
    std::function<void()> onReset;
    double defaultValue = 0.0;
    juce::Colour colour { 0xffb466e0 }, from, to;   // from / to: the track fades from one colour to the other (Balance, Mix)
    juce::String leftEnd, rightEnd;                 // small words at the ends ("A" ... "B")
    juce::Colour leftColour, rightColour;
    bool showText = true, middleMark = false;
    bool words = false;                             // V12: no track: the name, the value under it (drag it up and down or sideways, right-click to type)
    float capScale = 1.0f, textSize = 11.5f, valueSize = 0.0f;   // valueSize: 0 = as the name
    bool under = false;                             // V20 (30 Dec, 14:00): its number stands under the middle of the track
    struct Lines { float name = 0.0f, track = 0.0f, value = 0.0f; } lines;   // V20 (16:49): track > 0: where its name, its track and its number are, so that they stand on one line with what is beside it
    bool together = false;                          // V20: the name and its number beside each other, in the middle over the track
    bool centred = false;                           // V20 (16:05): and its name over the middle: Balance, Mix, Output
    juce::Rectangle<float> valueArea() const;       // where that number is
    bool heldForTests = false;
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::TextEditor* typingBox() const { return typing.get(); }
    void startTyping();
    void finishTyping (bool apply);
    juce::Rectangle<float> track() const;
    Ease hover { [this] { repaint(); } };
    // Its motor (Motor.h, as in Triad): changed by anything but the hand on it, the value is there at once and the cap drives there, its number with it.
    void place (double value, double from = -1.0);  // what a refresh sets (undo, a preset ...). from: where the cap was (0..1), when the range has just been changed
    void go (double value);                         // the same, and whoever listens is told (a double-click, a typed number)
    void firstLook();                               // it means something else now (another page): the next value is simply there
    double drawnAt() const;                         // where the cap is, 0..1
    double drawnValue() const;                      // what its number says
    bool isDriving() const { return motor.wasSent() && motor.isDriving(); }
    std::function<void()> onDrive;                  // for a number of its that is written somewhere else
    void valueChanged() override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    void sendFrom (double was);
    void drive();
    struct Watch final : public juce::ComponentMovementWatcher       // hidden and shown again, it (or its page) opens: no driving then
    {
        explicit Watch (Fader& f) : juce::ComponentMovementWatcher (&f), owner (f) {}
        using juce::ComponentMovementWatcher::componentMovedOrResized; using juce::ComponentMovementWatcher::componentVisibilityChanged;
        void componentMovedOrResized (bool, bool) override {}
        void componentPeerChanged() override { owner.firstLook(); }
        void componentVisibilityChanged() override { owner.firstLook(); }
        Fader& owner;
    };
    std::unique_ptr<juce::TextEditor> typing;
    double downValue = 0.0;
    Motor motor; double goal = 0.0; bool seen = false, going = false;
    Watch watch { *this };
    juce::VBlankAttachment frames { this, [this] (double) { drive(); } };
};
constexpr float knobGrow = 0.18f, capGrow = 0.22f;      // under the mouse: this much larger, and only a little brighter
struct FaderLook { float cap = 14.0f, line = 3.2f; };      // half the cap's length, how thick the light in the slot is
FaderLook& faderLook();
void drawFaderCap (juce::Graphics&, juce::Point<float> centre, juce::Colour, float scale, float grow);
void drawFaderLine (juce::Graphics&, juce::Rectangle<float> track, float value, juce::Colour from, juce::Colour to, bool two, float hover, float scale);

// Night: a name too long for its room: cut, its end fading. Hovered, it waits a moment, then slowly slides along to show
// the rest (like a sign), holds, and slides back; let go, it eases home. Short names sit right-aligned and never move.
// It takes no clicks (the card under it keeps its own); the card tells it when the pointer is over it.
class MarqueeLabel final : public juce::Component, private juce::Timer
{
public:
    MarqueeLabel() { setInterceptsMouseClicks (false, false); }
    void setText (const juce::String&);
    juce::String getText() const { return text; }
    void setHovered (bool);
    void paint (juce::Graphics&) override;
    juce::Font font { juce::FontOptions (16.5f) };
    juce::Colour colour { 0xffe8e8ee };
    juce::Justification fitJustification { juce::Justification::centredRight };   // where a name that fits sits
    float lead = 0.0f;   // V15: room before the first letter (lit, the word slides that way a little)
    float glow = 0.0f; double glowSince = 0.0;   // V15 (862): the title, with a light in its letters under the mouse
    float textWidth() const { return juce::GlyphArrangement::getStringWidth (font, text); }
    float offsetForTests() const noexcept { return offset; }
    void advanceForTests (double seconds) { clockOffset += seconds; timerCallback(); }
private:
    void timerCallback() override;
    double now() const;
    float overflow() const;
    juce::String text;
    double hoverAt = -1.0, leaveAt = -1.0, clockOffset = 0.0;
    float offset = 0.0f, leaveFrom = 0.0f;
};

// V17.0.1 (Triad's 753): a name too long for its place, drawn in a list or in the bar on top. It stands still at first, then slides along until its end is there, waits and comes back, again and again; what is left out fades
// at the edges. since: seconds since it began (below 0: it stands at its start). One that fits is just drawn
bool tooLong (const juce::String&, const juce::Font&, float room);
void drawSlidingName (juce::Graphics&, const juce::String&, juce::Rectangle<float> place, const juce::Font&, juce::Colour, juce::Colour behind, double since, juce::Justification whenItFits = juce::Justification::centredLeft);
float slidOutForTests (float over, double since);

// Night: the preset bar. Three fading chevrons each side (step to the previous / next preset), the name (click: the
// menu), the dots under it (where this preset sits in the list).
class NightPresetBar final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    NightPresetBar();
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::String name { "Init" };
    int count = 1, index = 0;
    void show (const juce::String& newName, int newIndex);   // V13: another preset: its name slides in, the dot glides over
    std::function<void (int)> onStep;     // -1 / +1
    std::function<void()> onName;
private:
    void timerCallback() override;
    int side (juce::Point<int>) const;    // -1 left chevrons, 1 right, 0 the name
    int hoverSide = 0;
    juce::String oldName; double changed = -9.0; int way = 1; float dot = 0.0f; double nameSince = 0.0; juce::Rectangle<float> namePlace() const { const auto r = getLocalBounds().toFloat().reduced (68.0f, 0.0f); const auto f = body (20.0f, true); return onLine (r, f, r.getCentreY() + 5.4f); }   // V17.0.1: a long name slides
    double hoverStart = 0.0, clickL = -1.0, clickR = -1.0;
    float hovL = 0.0f, hovR = 0.0f;
};

// A thin bar you drag left / right: how much of a blend is B ("mix 30 / 70").
class MixBar final : public juce::Component
{
public:
    MixBar();
    float value = 0.5f;          // 0 = all A .. 1 = all B
    juce::Colour a, b;
    std::function<void (float)> onChange;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override { value = 0.5f; repaint(); if (onChange) onChange (value); }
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

// ---- The waveform (Edison-style). Drawn for every physical pixel of the screen (Retina): zoomed out, the exact min / max
// of every sample filled from the zero line with a sharp edge; zoomed in, a smooth band-limited line through the samples;
// all the way in, every sample as a dot. Drag to select, then cut / copy / paste / duplicate / delete / silence / fade.
class WaveView final : public juce::Component, public juce::SettableTooltipClient
{
public:
    void settleForTests() { prevAlpha = 0.0f; prevLayer = {}; }   // the picture from before is gone
    bool twoForTests() const { return prevAlpha > 0.0f && ! prevLayer.isNull(); }   // the one from before still lies over it
    WaveView();
    ~WaveView() override;
    // Shows a buffer. The view stays where it is (kept inside the new length); call showAll() or setView() to move it.
    void setAudio (const juce::AudioBuffer<float>* audio, double sampleRate);
    struct Marker
    {
        double pos = 0;            // samples
        juce::Colour colour;
        juce::String label;
        bool draggable = true;
        int row = 0;               // label row (0 = top)
        bool ghost = false;        // dashed (an old position, for reference)
    };
    std::vector<Marker> markers;
    struct Shade { double from = 0, to = 0; juce::Colour colour; };
    std::vector<Shade> shades;
    struct Fade { double from = 0, to = 0; bool out = true; juce::Colour colour; };   // drawn dashed
    std::vector<Fade> fades;
    // Colour runs: the waveform drawn in colour A up to `split`, colour B after (the combined sound).
    juce::Colour signColour;   // V15: the signs over a selection (none: the waveform's own colour)
    juce::Colour colour { 0xff9bd85c }, colourAfter, colourDim;   // colourDim: drawn after `dimFrom` (the part not used)
    // BLEND: colour each moment by how much of it is A or B (per sample, 0 = A, 1 = B), mixing mixA and mixB like paint
    void setMix (std::shared_ptr<const std::vector<float>> weights, juce::Colour a, juce::Colour b);
    std::shared_ptr<const std::vector<float>> mixWeights;
    juce::Colour mixA, mixB;
    std::vector<double> mixPrefix;   // running sums of the weights (an average over any range in one step)
    float mixAt (double from, double to) const;
    double split = -1, dimFrom = -1;
    double playhead = -1;          // samples
    bool snapToZero = true, showRuler = true, editable = true;
    float vZoom = 1.0f;            // vertical zoom (Option + scroll)
    float gain = 1.0f, gGain = 1.0f;   // V20: how loud this sound is played (its volume slider, Match): the waveform is drawn as high as that, and grows or shrinks to it
    void setGain (float g, bool atOnce = false) { if (atOnce) gGain = g; if (g != gain || atOnce) { gain = g; repaint(); } }
    std::function<void (int markerIndex, double samples)> onMarkerMoved;
    // an envelope drawn over the waveform (BLEND's ADSR): points you drag, level 0..1
    struct EnvPoint { double pos = 0; float level = 0; bool draggable = true; juce::String label, note; };   // note: words by the point ("Release 612 ms")
    std::vector<EnvPoint> envelope;
    juce::Colour envColour { 0xffe8b15c };
    juce::String envCaption;
    bool envCurved = false;   // V11: the last stretch (the release) falls as a curve
    const juce::AudioBuffer<float>* ghost = nullptr;   // V11: drawn faint behind (the sound before its envelope)
    std::function<void (int markerIndex)> onMarkerReset;   // V11: a line double-clicked goes back to automatic
    bool envDotted = false;   // drawn light: a thin dotted line and small handles, no fill (so it stays out of the way)
    std::function<void (int pointIndex, double samples, float level)> onEnvMoved;
    std::function<void()> onDoubleClick, onViewChanged;
    std::function<void()> onFrame;   // called in step with the display (up to 120 times a second): the playhead

    // editing: the view builds the edit; the owner applies it (and keeps the clipboard)
    std::function<void (const ss::Edit&)> onApplyEdit;
    std::function<void (double fromSeconds, double toSeconds)> onCopy;
    std::function<bool()> canPaste;
    std::function<ss::Edit (double fromSeconds, double toSeconds)> makePaste;
    bool hasSelection() const noexcept { return selEnd > selStart; }
    double selectionStart() const noexcept { return selStart; }
    double selectionEnd() const noexcept { return selEnd; }
    void setSelection (double from, double to);   // samples
    void clearSelection();
    void editCommand (int command);               // one of the Command values below
    enum Command { cut = 1, copy, paste, duplicate, remove, silence, fadeIn, fadeOut, reverse, selectAll, zoomToSelection };

    void setView (double start, double end);   // samples
    void setViewAnimated (double start, double end);   // eases there over a few frames
    bool isInteracting() const noexcept { return dragMode != 0; }
    bool instantSwap = false;
    void setOrder (bool turned) { if (order >= 0 && order != (turned ? 1 : 0)) { noFadeUntil = juce::Time::getMillisecondCounterHiRes() * 0.001 + 1.5; prevAlpha = 0.0f; prevLayer = {}; } order = turned ? 1 : 0; }   // V18: Swap: what comes now is another sound, nothing fades
    static WaveView* lastClicked();   // the waveform the keyboard shortcuts act on (the last one clicked)   // the next new data is drawn straight away, with no fade from the old picture (a live preview)
    void zoomAround (double centre, double factor);
    void zoomIn()  { zoomStep (0.5); }
    void zoomOut() { zoomStep (2.0); }
    void zoomStep (double factor);   // eased
    void showAll();
    void fitHeight (double from = -1, double to = -1);   // vertical zoom so what is in view (or from..to) fills the height
    double viewCentre() const { return (viewStart + viewEnd) * 0.5; }
    double getViewStart() const noexcept { return viewStart; }
    double getViewEnd() const noexcept { return viewEnd; }
    juce::String zoomText() const;   // "8x", "35 px / sample"
    juce::String rangeText() const;  // "0 - 700 ms"

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMagnify (const juce::MouseEvent&, float scale) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
private:
    struct EditBar; struct QuickBar;
    double xToSample (float x) const;
    float sampleToX (double s) const;
    int markerAt (float x) const;
    int envPointAt (juce::Point<float>) const;
    juce::Point<float> envToXY (const EnvPoint&) const;
    juce::Point<float> handleXY (const EnvPoint&) const;
    float sampleAt (int i) const;
    float sincAt (double pos) const;
    double snapped (double s, bool freely) const;
    juce::Rectangle<float> plotArea() const;
    void drawLayer (juce::Graphics&, float scale);   // grid, waveform, zero crossings, ruler: cached as an image
    void frame (double timestamp);
public:
    juce::Point<float> handleForTests (int i) const { return handleXY (envelope[(size_t) i]); }
    void tick (double timestamp) { frame (timestamp); }   // (the tests: step the animation clock by hand)
private:
    // gliding: markers, shades and fades ease to where they are set (instead of jumping zero crossing to zero crossing),
    // and a new waveform fades in over the old one
    std::vector<double> gMarker, gShadeFrom, gShadeTo, gFadeFrom, gFadeTo;
    void syncGlide();
    bool glideMoving() const;
    juce::Image prevLayer;
    float prevAlpha = 0.0f; double prevSince = 0.0, noFadeUntil = 0.0; int order = -1; juce::String layerColours;
    juce::String layerViewKey;
    void stepMarker (int direction);
public:
    std::function<void()> onDelete;                  // V20: Sound A and B: "Delete sound" in the right-click menu
    std::function<void()> onZoomToSeam;              // the combined sound: in the right-click menu
    void showMenuForTests() { showMenu(); }
    juce::Rectangle<float> foldBox() const; bool folded = false, foldPress = false;   // V20: the small arrow left of From: it hides the line, and brings it back
    void drawSelected (juce::Graphics&, float alpha) const;   // V15 (903): From, To, Length and Samples at the foot of what is selected
    static float editBarSize;   // the signs over a selection: 1 as in the first V15 build
    juce::Component& editBarForTests(); juce::Rectangle<float> editSignForTests (int) const;   // 0 to 9: Cut Copy Paste Duplicate Delete, Silence Reverse Fade in Fade out Zoom in; 10: Hide or Show
    juce::Component& quickBarForTests(); juce::StringArray quickNamesForTests() const; juce::Rectangle<float> quickItemForTests (int) const; bool isQuickBarOpen() const; bool toolsOpen() const; static void setToolsHidden (bool);
private:
    void showMenu();
    void placeEditBar();
    void rebuildPeaks();
    const juce::AudioBuffer<float>* audio = nullptr;
    double rate = 44100.0, viewStart = 0, viewEnd = 1;
    int dragging = -1;           // marker
    int dragMode = 0;            // 0 none, 1 marker, 2 select, 3 selection start edge, 4 selection end edge, 5 pan
    double selStart = 0, selEnd = 0, anchor = 0, cursorPos = -1;
    double panAnchor = 0, panStart = 0;
    bool moved = false;
    std::vector<float> monoData; // the audio as one channel
    struct Peak { float lo, hi, sq; };
    std::vector<Peak> peaks;     // per 64 samples
    std::unique_ptr<EditBar> editBar; std::unique_ptr<QuickBar> quickBar; juce::Point<float> menuAt;   // V17: the tools beside a selection; the few of the right-click without one
    // the cached layer: redrawn only when the view, size, audio or colours change (not when a marker moves)
    juce::Image layer;
    juce::String layerKey;
    juce::uint64 dataVersion = 0;
    // easing the view, and the display-synced callback
    std::unique_ptr<juce::VBlankAttachment> vblank;
    bool animating = false;
    double animStart = 0, animEnd = 1, lastFrame = 0;
    int selectedMarker = -1;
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
