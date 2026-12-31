#pragma once
#include "MutateLights.h"
#include "Ui.h"
#include "Modes.h"
#include "FxEditor.h"
#include "FxViews.h"
#include "PluginProcessor.h"
#include "NightIcons.h"
#include "NewVersion.h"

// The panels of Sound Stitch's window (the mockups): Sound A (the hit), the combined sound, Sound B (the body), the
// export bar, the effects chains with their + menu and effect cards, and the Splitter, Trim and Settings screens.
namespace ss::ui
{
class EditorShell;

// What the panels need from the window.
struct Context
{
    SoundStitchProcessor& proc;
    std::function<void()> refresh;                                  // everything re-reads the model
    std::function<void (Chain*, int effectIndex, juce::String title, juce::Colour)> openSplitter;
    std::function<void()> openTrim;
    std::function<void()> openSettings;
    std::shared_ptr<const SoundStitchProcessor::Rendered> rendered;  // the latest result
    bool simple = false;                                            // the Simple view: only the main controls (Advanced shows all)
    bool instrument = false;                                        // the INSTRUMENT tab is showing (the cards and the combined sound show envelopes)
    bool simpleView() const noexcept { return simple || instrument; }   // the panels' layout: Simple (the Instrument tab always lays out like Simple)
    std::function<void()> chainsChanged;                            // V20: an effect went into a list that is not on the page (a splitter's band): all of them are read again
    std::function<void (bool)> setSimple;                           // switch between them (the window grows or shrinks)
    void edit (const std::function<void (Settings&)>& fn) { proc.edit (fn); }
};

// ---- V13: what is there before a sound is loaded (his pick: 295): light from above, on the floor under the words. beam: false: only the pool of light, under both of them
class OpeningLight final : public juce::Component, private juce::Timer
{
public:
    OpeningLight (bool beam, double start, double phase);
    void want (bool);                               // false: it goes out, and the sound rises where the floor was
    void hold (bool h) { held = h; }                // a file is held over it
    void paint (juce::Graphics&) override;
    void step (double seconds);
    juce::Colour colour; juce::String word; std::function<void (float)> onRise;   // onRise: 0..1 while the sound comes up, 1: it is there
    bool wantedForTests() const { return wanted; }
private:
    void timerCallback() override; void run(); float breath (double ph, double period) const;
    const bool beam; const double start, phase; bool wanted = false, held = false; double t = 0, left = 1, last = 0, lastSeen = 0; float over = 0; juce::Image im; std::vector<float> still, grain, c1, c2, c3;
};

// ---- An effects chain: a row per effect (on/off dot, name, drag to reorder), the splitter's bands as curves, and +.
class ChainView final : public juce::Component
{
public:
    ChainView (Context&, std::function<Chain*()> chain, juce::Colour);
    ~ChainView() override;
    void rebuild();
    int getIdealHeight() const;
    int selected = 0;
    std::function<void()> onSelectionChanged, onLayoutChanged, onUserSelect;
    bool showSelection = true;
    bool inBand = false;                            // V12: a splitter's lane: no splitters inside a splitter
    bool plainRows = false;                         // night, the effect page: a splitter's graph is in the editor, not in its row
    juce::String splitterTitle;
    juce::Colour colour;
    void resized() override;
    void paintOverChildren (juce::Graphics&) override;
    void showAddMenu();
    Chain* chain() const { return getChain(); }
    // V12: a row that is dragged lifts, the others make room for it. The right-click menu: Replace, Duplicate, Copy, Paste, Copy to, Move up, Move down, Remove
    void dragTo (int row, float y);                 // y: where its top is now
    void drop();
    // V13: dragged out of its own list, it goes to the one under the mouse (a sound, a splitter's band). With Option (Alt) held it stays, and a copy goes
    void dragOut (int row, juce::Point<float> grabbed, juce::Point<float> mouse, bool copy);   // both in this list's coordinates
    std::vector<std::pair<juce::String, ChainView*>> siblings;                                   // the page's three lists, for Copy to
    void putAt (int slot, std::unique_ptr<Effect>);                                              // one more effect, and it is chosen
    bool takes (const Effect&) const;                                                            // (no splitter inside a splitter)
    bool copyForTests = false; juce::Component* ghostForTests() const; ChainView* targetForTests() const { return target; }
    bool stepRows();                                // one frame of the movement; false: everything is at rest
    juce::PopupMenu menuFor (int row);
    static int bandId (int side, int effect, int band) { return 500 + side * 400 + effect * 4 + band; }   // V20: Copy to a band of a splitter (side: 0 Sound A, 1 B, 2 after both)
    juce::PopupMenu effectsMenu (int firstId) const;
    void menuPicked (int row, int result);          // result: 1 to 6, 50 + the list to copy to, or 100 + the effect to replace it with
    void mouseUp (const juce::MouseEvent&) override;  // right-click under the rows: Paste
    int landing() const { return landAt; }
    // V13, the page with every effect: one of them is carried over this list
    std::function<void (bool again)> onOpen;        // a click on an effect's name: its page (again: it was open already)
    std::function<void()> onEmptyClick;             // a click under the rows
    juce::Point<int> plusAt() const { return plus.getBounds().getCentre(); }
    int slotAt (float y) const;                     // where it would go: before a row, or (at the plus) after the last one
    void offer (bool carried, int slot);            // carried: the plus lights up. slot: it is over this list, and would go there (-1: it is not)
    int offered() const { return offerSlot; }
    void beckon();                                  // the plus lights up for a moment
    void arriving (float u);                        // the newest row: its icon is on its way (0..1; 1: there)
    void menuForTests (int row); void showMenuFor (int row) { menuForTests (row); }
    // V15: all of this sound's effects away at once (Undo brings them back)
    juce::PopupMenu listMenu(); void showListMenu(); bool showRow (const juce::PopupMenu&, std::function<void (int)>, juce::Component* row); void clearEffects(); std::function<void()> onCleared;
    juce::Rectangle<int> rowBounds (int row) const;
private:
    struct Row; struct Mover;
    std::unique_ptr<Mover> mover; int dragRow = -1, landAt = -1, freshRow = -1; float dragY = 0, lift = 0, fresh = 0; bool dropping = false;
    Context& ctx;
    std::function<Chain*()> getChain;
    std::vector<std::unique_ptr<Row>> rows;
    FlatButton plus { "+" };
    int rowH = 34;
    void moveEffect (int from, int to);
    struct Ghost; std::unique_ptr<Ghost> ghost; ChainView* target = nullptr; bool copying = false; int gapAt = -1;   // gapAt: another list's effect is held over this one, and would go here
    bool lightPlus = false; int offerSlot = -1; float plusUp = 0, plusGone = 0, arrive = 1; double beckonTill = 0;
    ChainView* listAt (juce::Point<float> mouse); void setGap (int); void endDrag(); void ensureMover();
};

// ---- V13: the Convolve's space: its name (a click: all of them, and files of one's own), arrows to the one before and after, and how it dies away
class SpaceBox final : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit SpaceBox (Context&);
    ~SpaceBox() override;
    void show (ConvolveEffect*, juce::Colour);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override; void filesDropped (const juce::StringArray&, int, int) override; void fileDragEnter (const juce::StringArray&, int, int) override; void fileDragExit (const juce::StringArray&) override;
    std::function<void()> onChange;                 // another one was chosen
    std::function<ConvolveEffect*()> effect;
    juce::PopupMenu menu(); void openMenu (juce::Component& at, bool inFolder = false); SpaceMenu* panelForTests() const { return panel.get(); } void picked (int result); void step (int by); void loadFile (const juce::File&);
    bool curve = true;                              // its outline over the name
    bool busyForTests() const;                      // the outline is still on its way
    static juce::File folder(); static void setFolder (const juce::File&);   // My folder
    static juce::Array<juce::File> soundsIn (const juce::File& dir);          // sorted
private:
    void timerCallback() override; void ask(); void outlines(); std::unique_ptr<SpaceMenu> panel; juce::Component::SafePointer<juce::Component> openedAt;
    juce::Rectangle<float> nameArea() const;
    Context& ctx; StepArrow back { -1 }, next { 1 }; juce::Colour colour { 0xffb466e0 }; juce::String name, asked; bool over = false, dropping = false; std::vector<float> from, now, to; float glide = 1.0f; std::vector<juce::File> files; std::unique_ptr<juce::FileChooser> chooser; std::shared_ptr<std::atomic<int>> jobs;
};

// ---- The selected effect's controls: its mode, its knobs; the EQ's graph and bands; the splitter's crossovers.
void drawPageSign (juce::Graphics&, juce::Rectangle<float>, int which, juce::Colour, double seconds);   // V20: 0 Echo, 1 Sound
void drawPitchSign (juce::Graphics&, juce::Rectangle<float>, float on, float far, juce::Colour rest, juce::Colour lit, double seconds);   // the switch of the Delay's Pitch
class EffectCard final : public juce::Component
{
public:
    EffectCard (Context&, juce::Colour);
    ~EffectCard() override;
    void show (Chain*, int index);
    int getIdealHeight() const;
    void paint (juce::Graphics&) override;
    void resized() override;
    juce::Colour colour;
    std::function<void()> onLayoutChanged;
    bool onPage = false;                            // night: the effect page's editor (knobs, animation, waveform). Off: the small card in a splitter's band
    juce::String soundName;                         // night: "on Sound A", after the effect's name
    std::shared_ptr<const juce::AudioBuffer<float>> soundIn;   // night: the sound as it goes into this chain
    double soundRate = 44100.0;
    void refreshPictures();                         // night: the animation and the waveform follow the effect as it is now
    FxAnim& animForTests() { return anim; }
    static double& signClockForTests() { static double v = -1.0; return v; }
    FxWave& waveForTests() { return wave; }
    juce::Component* flipForTests (int k); juce::Component* ringForTests (int k);
    Segmented& shapeForTests() { return shapeAB; }
    juce::ComboBox& modeForTests() { return modeBox; }
    StepArrow& arrowForTests (int dir) { return dir < 0 ? modeBack : modeNext; }
    FlatButton* toggleForTests (const juce::String& name) { for (auto& t : toggles) if (t.second->getButtonText() == name) return t.second.get(); return nullptr; }
    SpaceBox& spaceForTests() { return space; }
    ArcKnob* knobForTests (const juce::String& name) { for (auto& k : knobs) if (k->getName() == name) return k.get(); return nullptr; }
private:
    void resizedNight();
    void resizedPopped();
    void paintNight (juce::Graphics&);
    void timePicked (int param);                    // the caret: the note values
    // V12
    struct Lane;                                    // a splitter's band: its effects, Mute, Solo, its level
    struct FlipSwitch;                              // Utility: a side as it is, or turned over
    struct RingSwitch; std::array<std::unique_ptr<juce::Button>, 2> rings;   // Utility: Stereo, Mono (1601)
    BandsView bands; SplitView splitView; ShaperView shaper; ShapePicker shapes; ColourView colourView; EqView eqView; Segmented shapeAB { { "SHAPE A", "SHAPE B" }, juce::Colour (0xffb466e0) };
    SpaceBox space;                                 // V13: the Convolve
    int wordFor (int mode) const, modeFor (int word) const;
    struct Dim; std::unique_ptr<Dim> dimmer;       // behind an opened effect: click it to close
    std::vector<std::unique_ptr<Lane>> lanes;
    std::vector<std::pair<int, std::unique_ptr<FlipSwitch>>> flips;
    std::unique_ptr<EffectCard> pop;                // an effect in a band, opened in front of the crossover
    int popBand = -1;
    // V18, the Waveshaper: the kinds of shapes over the grid, the three pages of its knobs (Curve, Color, Output), Clip
    Segmented kindWords { {}, juce::Colours::white }, pageWords { { "Curve", "Color", "Output" }, juce::Colours::white }, clipWords { { "Off", "Soft", "Hard" }, juce::Colours::white }; FlatButton colourWord { "On" }; int knobPage = 0, kindSeen = -2;
    // V18, the Delay: two pages of knobs (Echo, Sound); the Tape's three heads, each on or off; what kind of DRIVE, and whether it stands before the echo or after it
    static double signTime() { return signClockForTests() >= 0.0 ? signClockForTests() : juce::Time::getMillisecondCounterHiRes() * 0.001; } int signStep = -1;   // V20: Echo and Sound move by themselves
    FlatButton pitchSwitch { "Pitch" }; Ease pitchFlip { [this] { pitchSwitch.repaint(); }, 0.50f };   // V20 (31 Dec, 02:24)
    Segmented dirtWords { { "Warm", "Grit", "Hard" }, juce::Colours::white }, placeWords { { "Before", "After" }, juce::Colours::white }; FlatButton head1 { "1" }, head2 { "2" }, head3 { "3" }; std::array<FlatButton*, 3> headWords { &head1, &head2, &head3 }; bool isDelay() const, paged() const; void showDelayWords(), placeHeads (juce::Rectangle<int>), delayLabels (juce::Graphics&, juce::Colour) const, delayLabelsSmall (juce::Graphics&, juce::Colour) const;
    bool knobShown (int param) const; void pickShape (int which); void turnTo (int page);
    Segmented modeWords { {}, juce::Colours::white }, bandWords { {}, juce::Colours::white };
    FlatButton snapWord { "Snap" }, alikeWord { "Both sides alike" }, flipWord { "Flip" }, resetWord { "Reset" };
    CrossButton closeWord;
    void openPop (int band, int effectIndex);
    void setBandCount (int);
    std::vector<ArcKnob*> usedKnobs();
    juce::String laneSignature() const;
    juce::String lanesFor;
public:
    bool popped = false;                            // this card is one opened from a band
    std::function<void()> onClose;
    void closePop();
    bool wantsRoom() const;                         // the splitter, the EQ and the waveshaper: the sound on top folds up to make room
    EffectCard* popForTests() { return pop.get(); }
    void openPopForTests (int band, int i) { openPop (band, i); }
    BandsView& bandsForTests() { return bands; }
    SplitView& splitForTests() { return splitView; }
    ShaperView& shaperForTests() { return shaper; } ShapePicker& shapesForTests() { return shapes; } ColourView& colourForTests() { return colourView; } Segmented& kindsForTests() { return kindWords; } Segmented& pagesForTests() { return pageWords; } FlatButton& pitchSwitchForTests() { return pitchSwitch; } Segmented& clipForTests() { return clipWords; } FlatButton& colourOnForTests() { return colourWord; } Segmented& dirtForTests() { return dirtWords; } Segmented& placeForTests() { return placeWords; } FlatButton& headForTests (int k) { return *headWords[(size_t) k]; }
    EqView& eqForTests() { return eqView; }
    Segmented& modeWordsForTests() { return modeWords; }
    ModeLine& modeLineForTests() { return modeLine; } ModeLine& presetLineForTests() { return presetLine; } ModeSheet* modeSheetForTests() { return modeSheet.get(); } void showModesForTests() { showModes(); }
private:
    FxAnim anim;
    FxWave wave;
    SplitterGraph splitGraph;
    Effect* effect() const;
    void build();
    void refreshEqControls();
    Context& ctx;
    Chain* chain = nullptr;
    int index = -1;
    ModeLine modeLine, presetLine; std::vector<juce::File> ownSpaces; juce::String ownSpacesOf; void followSpaces(); std::unique_ptr<ModeSheet> modeSheet; void chooseMode (int), showModes(), layoutNight (juce::Rectangle<int>);   // V17 (1510, 1514)
    juce::ComboBox modeBox;
    StepArrow modeBack { -1 }, modeNext { 1 };      // V12: < Tube >: step through the types; a click on the name opens the whole list
    void stepMode (int by);
    FlatButton onButton { "On" }, editBands { "Edit bands" };
    std::vector<std::unique_ptr<ArcKnob>> knobs;
    std::vector<int> knobParam;                     // which of the effect's settings each knob turns
    std::vector<std::pair<int, std::unique_ptr<FlatButton>>> toggles;   // on / off settings: a word that lights up ("Flip left")
    void followKnobs();
    EqGraph eqGraph;
    std::vector<std::unique_ptr<FlatButton>> bandTabs;
    juce::ComboBox bandType;
    FlatButton bandOn { "Band on" };
};

// A chain and the card of its selected effect, scrolling together.
class ChainArea final : public juce::Component
{
public:
    ChainArea (Context&, std::function<Chain*()>, juce::Colour, const juce::String& label);
    void rebuild();
    void resized() override;
    void paint (juce::Graphics&) override;
    ChainView chainView;
    EffectCard card;
    void selectEffect (int i);
private:
    void layoutContent();
    juce::String label;
    juce::Viewport viewport;
    juce::Component content;
};

// ---- Sound A (the hit) or Sound B (the body): a big Edison-style waveform, CUT / LEVEL / HIT DETECT knobs ----
class SoundPanel final : public juce::Component, public juce::FileDragAndDropTarget, public juce::SettableTooltipClient
{
    friend class AdvancedStrip;     // (its sliders move these controls)
public:
    ArcKnob& keepKnobForTests() { return k1; }
    ArcKnob& lengthKnobForTests() { return k2; }
    WaveView& waveForTests() { return wave; }
    ArcKnob& startKnobForTests() { return startKnob; }
    SoundPanel (Context&, int role, bool blend = false);   // 0 = the hit / A (left), 1 = the body / B (right); blend: the BLEND tab's cards
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    MarqueeLabel& nameLabelForTests() { return nameLabel; }
    Fader& volumeFaderForTests() { return volF; }
    ArcKnob& widthKnobForTests() { return width; }
    Fader& releaseFaderForTests() { return fadR; }
    PolarityButton& polarityForTests() { return polarity; }
    bool instrument = false;   // the INSTRUMENT tab's card: this sound's envelope on its waveform, its ADSR under it
    ss::Adsr& envFor (Settings&) const;               // the envelope these knobs and points move (Stitch's or Blend's, by the mode)
    const ss::Adsr& envFor (const Settings&) const;
    // the key ("F2"): drag it up / down or scroll on it to move the sound by semitones; double-click or right-click to type
    bool draggingKey = false;
    float keyDragStart = 0.0f;
    float currentSemis() const;   // this sound's shift now (the auto shift while in AUTO, so nothing jumps)
    void setSemis (float);        // AS LOADED, this sound's semitones
public:
    void nudgeKeyForTests (int steps) { setSemis (std::round (currentSemis()) + (float) steps); }
    bool draggingCard = false;
    juce::Point<int> dragOffset;
    void mouseUp (const juce::MouseEvent&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; light.hold (true); repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; light.hold (false); repaint(); }
    void browse();
    OpeningLight& lightForTests() { return light; }
    int soundIndex() const; bool isA() const { return soundIndex() == 0; }
    WaveView& waveView() { return wave; }
private:
    Context& ctx;
    const int role;
    const bool blend;
    bool dragOver = false;
    WaveView wave;
    OpeningLight light;
    FlatButton loadButton { "Replace..." }, zoomOut { "-" }, zoomIn { "+" }, autoTag { "AUTO-CUT" };
    PolarityButton polarity;
    MarqueeLabel nameLabel;          // night: the file name, right by the icons (a long one slides when hovered)
    juce::Rectangle<int> nightKey;   // night: where the key sits (fixed: just past where "Set by hand" ends)
    ArcKnob k1, k2, k3, startKnob, volume, attack, release, sensitivity;
    ArcKnob envA, envD, envS, envR;   // BLEND: this sound's ADSR
    // V11, night: the strip over the waveform (the name in its colour, its key and shift, the volume fader, four icons),
    // the envelope's faders under it on the Instrument tab, one slim row of knobs in Advanced
    Fader volF, fadA, fadD, fadS, fadR;
    ArcKnob width;
    bool overKey = false;
    juce::AudioBuffer<float> shaped;                 // the sound with its envelope on it (the Instrument tab)
    void resizedNight();
    void paintNight (juce::Graphics&);
    void shapeWave();
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> header, waveBox, dropZone, knobRow;
    juce::String lastSoundId;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> groups;
    // the hit with this sound's detect settings, worked out once per change (not on every drag step)
    juce::String hitKey;
    ss::Analysis hitCache;
    float autoRelCache = 0.0f;
    float envLengthMs = 1000.0f;
    double lengthAll = 4.0;                           // the LENGTH slider's right end, "all": as long as this sound is from its start on
    void fitRanges();                                 // START and LENGTH reach as far as the sound does
    double envStart = 0.0, envSpeed = 1.0;   // where the drawn envelope starts (samples of the file) and the sound's pitch factor
    const ss::Analysis& hitFor (const ss::Sound&, const ss::Detect&);
    bool usesHitStart() const { return role == 0 && ! blend; }
    juce::String keyNote() const;
    int keyWidth() const;
    // right-click the key ("F2") to type the note this sound should be: switches to AS LOADED and sets its semitones
    juce::Rectangle<int> keyRect;
    std::unique_ptr<juce::TextEditor> keyTyping;
    void startKeyTyping();
public:
    bool setKeyTargetForTests (const juce::String& note);   // as if typed
private:
    bool applyKeyTarget (const juce::String& note);   // STITCH, the hit: its start can be moved
    void updateMarkers();
    ss::Detect& detect (Settings&) const;
};

// ---- The combined sound: full width under A and B ----
class CombinedPanel final : public juce::Component, private juce::Timer
{
    friend class AdvancedStrip;     // (its sliders move these controls)
public:
    explicit CombinedPanel (Context&);
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    void layoutCompact();
    WaveView& waveView() { return wave; }
    void zoomToSeamForTests()
    {
        if (shown == nullptr) return;
        const double k = shown->info.stitchSample, sr = shown->sampleRate, half = 0.08;
        wave.setView (juce::jmax (0.0, k - half * sr * 0.8), k + half * sr * 1.2);
        wave.fitHeight();
    }
private:
    void timerCallback() override;
    Context& ctx;
    WaveView wave; OpeningLight light { false, 1.1, -2.4 }; void wakeLight();
    FlatButton zoomOut { "-" }, zoomIn { "+" }, zoomSeam { "Zoom to seam" }, fit { "Fit" }, playButton { "Preview" }, loopButton { "Loop" },
               clearEdits { "Clear edits" }, matchButton { "Auto-match volume" }, alignButton { "Phase align" }, snapButton { "Snap to zero" };
    Segmented keyMode { { "AUTO", "AS LOADED" }, juce::Colour (0xffe8b15c) };
    juce::ComboBox keyBox;
    ArcKnob xfade, balance, output, volA, volB;
    int infoLeft = -1, infoRight = -1;   // the Simple view: where the info line fits between the header's knobs and the key   // volA / volB: the Simple view keeps every knob in this one row
    Segmented subFrom { { "A", "A + B", "B" }, juce::Colour (0xffe7eae5) }, midFrom { { "A", "A + B", "B" }, juce::Colour (0xffe7eae5) };
    MixBar subMix, midMix;
    juce::Rectangle<int> header, controls;
    std::shared_ptr<const SoundStitchProcessor::Rendered> shown;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> groups;
    bool zoomedOnce = false;
    void resizedNight();
    juce::Rectangle<int> factsLine;   // night: the small facts under the ruler
};

// ---- The BLEND tab's result: A x B over the whole sound, the ring mod's ADSR drawn on it (drag the points) ----
class BlendPanel final : public juce::Component, private juce::Timer
{
    friend class AdvancedStrip;     // (its sliders move these controls)
public:
    explicit BlendPanel (Context&);
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    WaveView& waveView() { return wave; }
private:
    void timerCallback() override;
    Context& ctx;
    WaveView wave; OpeningLight light { false, 1.1, -2.4 }; void wakeLight();
    FlatButton zoomOut { "-" }, zoomIn { "+" }, fit { "Fit" }, playButton { "Preview" }, loopButton { "Loop" }, clearEdits { "Clear edits" }, envButton { "Envelope" };
    bool showEnvelope = false;   // the ring mod envelope's lines on the blended sound: off until asked for (Advanced only)
    Segmented keyMode { { "AUTO", "AS LOADED" }, juce::Colour (0xffe8b15c) };
    juce::ComboBox keyBox;
    Segmented how { { "RING  A x B", "AM", "A x |B|" }, juce::Colour (0xffe8b15c) };
    ArcKnob attack, decay, sustain, release, mix, tone, output, volA, volB, dryA, dryB;
    int infoLeft = -1, infoRight = -1;
    juce::Rectangle<int> header, controls;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> groups;
    std::shared_ptr<const SoundStitchProcessor::Rendered> shown;
    bool zoomedOnce = false;
    void resizedNight();
    juce::Rectangle<int> factsLine;                    // night: the small facts under the ruler
    void showWave();                                   // the render, or (while Mix / the ADSR / Output move) the instant mix of its parts
    juce::AudioBuffer<float> preview;
    bool showingPreview = false;
public:
    bool showingPreviewForTests() const noexcept { return showingPreview; }
    ArcKnob& mixKnobForTests() { return mix; }
    void showEnvelopeForTests (bool on) { if (showEnvelope != on) envButton.onClick(); }
};

// ---- V12, Advanced: one strip under the combined sound (his pick: 4) ----
struct EnvShape;
class AdvancedStrip final : public juce::Component
{
public:
    AdvancedStrip (Context&, SoundPanel& a, SoundPanel& b, CombinedPanel* stitch, BlendPanel* blended);     // one of the last two
    ~AdvancedStrip() override;
    static constexpr int height = 132;                  // (as in V19: the waveforms and the window keep their size)
    void refresh();
    void choose (int);                                  // 0 Sound A, 1 Sound B, 2 Stitch or Blended
    int chosenForTests() const { return chosen; }
    juce::Component* controlForTests (const juce::String& name);
    juce::Rectangle<int> word (int) const;
    void settleForTests() { in.jump (1.0f); grow.jump (1.0f); fade(); }
    static constexpr float wordSmall = 22.0f, wordLarge = 34.0f; static constexpr int wordsEnd = 204;   // V15: the names, and the line after them
    float size (int) const;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    struct Dot;
    struct Mirror { std::unique_ptr<Fader> fader; ArcKnob* knob; int page; };       // a slider that moves one of the cards' own controls
    void fade();
    Context& ctx; SoundPanel* cards[2]; CombinedPanel* together; BlendPanel* blend;
    std::vector<Mirror> sliders; std::vector<std::unique_ptr<Dot>> dots; std::unique_ptr<EnvShape> shape;
    LinkButton link; Fader low { "Low end", [] (double v) { const int b = juce::roundToInt (v * 100.0); return juce::String (100 - b) + " / " + juce::String (b); } }, mids { "Mids", [] (double v) { const int b = juce::roundToInt (v * 100.0); return juce::String (100 - b) + " / " + juce::String (b); } };
    float wordFrom[3] { wordLarge, wordSmall, wordSmall }; float swing() const; Ease grow { [this] { repaint(); }, 0.36f }; juce::Rectangle<float> boxFrom; int before = -1; float lineOf (int) const; juce::String nameOf (int) const; juce::Rectangle<float> boxOf (int) const;   // V17 (1527): the corner box slides to the chosen one
public: juce::Rectangle<float> cornerBox() const; private:
    int chosen = 0, over = -1; Ease in { [this] { fade(); }, 0.2f }; WordLights lights { *this, 3 };
};

// ---- The INSTRUMENT tab's controls, under the combined sound: the played note's ADSR, Poly / Mono / Legato, glide,
// 808 slides (overlapping notes slide: in FL Studio, overlap the notes), the pitch bend range, MPE (Ableton: Enable MPE Mode)
class InstrumentStrip final : public juce::Component
{
public:
    InstrumentStrip (Context&, SoundPanel& a, SoundPanel& b); int tuneWidth(); void placeTuning (juce::Component& where, juce::Rectangle<int>);   // V20: Auto tuning, As loaded and the key
    juce::Component* sheetForTests() const; void chooseEnvelope (int); void openDrop (int which);   // V20: what is under a caret: 1 Glide, 3 the envelope's four values, 0: closed
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    Context& ctx;
    ArcKnob ampA, ampD, ampS, ampR, glide, bend, mpeRange;
    Segmented voices { { "POLY", "MONO", "LEGATO" }, juce::Colour (0xffe8b15c) }, glideMode { { "ALWAYS", "LEGATO ONLY" }, juce::Colour (0xffe8b15c) },
              mpeSel { { "OFF", "ON" }, juce::Colour (0xffe8b15c) };
    FlatButton slide { "808 slide" };
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> groups;
    // V11, night: faders, and one Off / Slide / MPE choice
    Fader fA, fD, fS, fR, fGlide, fBend, fMpe;
    // V12 (his pick 3): Poly / Mono / Legato with their drawings, Glide, the envelope as one small drawing, its four values, MPE, the bend, Cut / Play out, the tuning
    struct VoicePick; struct EnvDraw; struct SignButton; struct Names; struct Own; struct KeySign; struct Caret; struct Drop; int dropped = 0; std::unique_ptr<Caret> valueCaret, glideCaret; std::unique_ptr<Drop> drop; std::vector<float> rules; SoundPanel* cards[2]; std::unique_ptr<Names> names; std::array<std::unique_ptr<Own>, 2> own; std::unique_ptr<KeySign> keySign;
    std::unique_ptr<VoicePick> voicePick; std::unique_ptr<EnvDraw> envDraw; std::unique_ptr<SignButton> mpeButton, bendButton, glideButton; float glideWas = 80.0f;
    Segmented after { { "CUT", "PLAY OUT" }, juce::Colour (0xffe8b15c) }, pitch { { "AUTO TUNING", "AS LOADED" }, juce::Colour (0xffe8b15c) }; juce::ComboBox keyBox;
public:
    ~InstrumentStrip() override;
    Segmented& voicesForTests() { return voices; }
    Segmented& afterForTests() { return after; }
    Segmented& pitchForTests() { return pitch; }
    juce::ComboBox& keyBoxForTests() { return keyBox; }
    juce::Component& voicePickForTests(); juce::Component& envelopeForTests(); juce::Button& mpeForTests(); juce::Button& glideForTests();
    juce::Point<float> envelopePointForTests (int k) const;
    Fader& valueForTests (int k) { return *std::array<Fader*, 6> { &fA, &fD, &fS, &fR, &fGlide, &fBend }[(size_t) k]; }
};

// ---- V13: every effect, below the three chains, while no effect's page is open (his pick: 297). Dragged onto a plus sign, one of them goes into that chain ----
class FxShelf final : public juce::Component, private juce::Timer
{
public:
    FxShelf(); ~FxShelf() override;
    static int count(); static juce::String nameOf (int);
    void begin();                                   // they come in, one after the other
    void place (float top, float height);           // where they are, in this component (it covers the whole page, and lets clicks between the names through)
    void setAway (bool, bool now = false);          // an effect's page opens over them
    bool isAway() const { return away; }
    std::array<ChainView*, 3> chains {};
    std::function<void (float)> onAway;             // how far they are gone (0..1)
    std::function<void (ChainView&)> onLanded;      // V15: one has arrived in this list
    juce::Point<float> iconAt (int) const;
    int itemAt (juce::Point<float>) const;
    bool step (double seconds);                     // one frame; false: everything is at rest
    void paint (juce::Graphics&) override; bool hitTest (int, int) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    bool carriesForTests() const { return carried != nullptr; }
private:
    void timerCallback() override; void run(); void carry (double dt); void fly (double dt);
    struct Carried; std::unique_ptr<Carried> carried; std::array<float, 24> glow; std::array<WordLight, 24> words; ChainView* target = nullptr;
    double age = 0, last = 0, flown = 0; float gone = 0, lift = 0, ink = 0, wantTop = 0, wantPitch = 84, shownTop = -1, shownPitch = 84, fromSize = 30; int hover = -1, held = -1, pressed = -1, landed = 0; bool away = false, flying = false;
    juce::Point<float> hand, home, from; juce::Colour inkTo;
};

// ---- The Effects tab: the combined sound to listen to, the three chains side by side, the selected effect big below ----
class EffectsPage final : public juce::Component
{
public:
    std::function<void()> onLaid; juce::Rectangle<int> previewBox() const { return playButton.getBounds(); } juce::Rectangle<int> stripFrame() const { return strip.getBounds(); } int previewIndex() const { return getIndexOfChildComponent (&playButton); }   // V20: Swap stands over Preview, wherever that goes, and under the page's menus
    explicit EffectsPage (Context&);
    void refresh();
    void rebuild();
    void paint (juce::Graphics&) override;
    void resized() override;
    void select (int column, int effectIndex);   // tests
    int effectCount() const;
    EffectCard& cardForTests() { return card; }
    ChainView& chainForTests (int c) { return *chains[(size_t) c]; } ChainView& chainAt (int c) { return *chains[(size_t) c]; } WordButton& nameAt (int c) { return names[(size_t) c]; }   // (V19: MUTATE's lights go there)
    void visibilityChanged() override;
    void mouseUp (const juce::MouseEvent&) override;   // a click where nothing is: back to every effect
    void openPage (bool);                              // V13: the chosen effect's page, or (closed) every effect
    bool pageOpen() const { return open || ! night(); }
    FxShelf& shelfForTests() { return shelf; }
    WordButton& nameForTests (int i) { return names[(size_t) i]; } WordButton& resetForTests (int i) { return resets[(size_t) i]; }
private:
    std::unique_ptr<RowMenu> menuRow;
public: RowMenu& rowMenu() { if (menuRow == nullptr) menuRow = std::make_unique<RowMenu>(); addChildComponent (*menuRow); menuRow->setBounds (getLocalBounds()); return *menuRow; } private:   // (1604)
    void showCard(); std::array<std::unique_ptr<SoundSign>, 3> signs;   // V17: beside the three titles
    FxShelf shelf; bool open = false;
    Context& ctx;
    WaveView strip;
    FlatButton playButton { "Preview" };
    std::array<std::unique_ptr<ChainView>, 3> chains;
    std::array<WordButton, 3> names { WordButton { "Sound A" }, WordButton { "Sound B" }, WordButton { "Combined Sound" } }, resets { WordButton { "Reset" }, WordButton { "Reset" }, WordButton { "Reset" } }; void placeHeads();   // V15: over each list: the sound (a click: its menu), and Reset beside how many effects it has
    EffectCard card;
    juce::Viewport cardView;
    juce::Component cardHolder;
    int active = 0;
    std::array<juce::String, 3> signatures;
    juce::Rectangle<int> stripBox, cardBox;
    std::array<juce::Rectangle<int>, 3> columns; int seat (int i) const { return i < 2 && ctx.proc.getSettings().turned() ? 1 - i : i; } bool turnedWas = false;   // V18 (30 Dec, 04:04): after Swap the sounds change places here too, names, colours, effects and all, as on the other pages: the hit is always on the left
    std::shared_ptr<const SoundStitchProcessor::Rendered> shown;
};

// ---- Export ----
class ExportBar final : public juce::Component, private juce::Timer
{
public:
    explicit ExportBar (Context&);
    std::function<void()> onLaid;                       // V20: the window puts Swap where the bar left room for it
    ~ExportBar() override;
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    MarqueeLabel& nameLabelForTests() { return nameLabel; } void hoverNameForTests (bool in) { hoverName (in); } juce::TextEditor& nameBoxForTests() { return name; } juce::Component& dragForTests(); juce::Component& exportForTests() { return exportN; }
private:
    Ease over { [] {}, 0.18f }; double overAt = 0.0; void timerCallback() override; void hoverName (bool); void showName(); bool named() const; static juce::String unnamed();   // V15 (862): the title
    struct DragTile;
    struct NameBox final : public juce::TextEditor
    {
        std::function<void (bool)> onFocus;
        void focusGained (FocusChangeType t) override { juce::TextEditor::focusGained (t); if (onFocus) onFocus (true); }
        void focusLost (FocusChangeType t) override { juce::TextEditor::focusLost (t); if (onFocus) onFocus (false); }
    };
    Context& ctx;
    NameBox name;
    MarqueeLabel nameLabel;   // night: the name shown in the box when it is not being typed in (a long one slides when hovered)
    ArcKnob knobL, knobR;     // night: Balance (Stitch) or Mix (Blend), and Output, on the left of the bar
    bool knobLReady = false;
    NightButton exportN { "Export", nightui::exportLong }; MatchButton match; juce::Rectangle<int> swapSlot;   // V20: Match (1795) stands here, and there is room for Swap (the window's own button, it is on the FX page too)
public: juce::Rectangle<int> swapPlace() const { return swapSlot; } MatchButton& matchForTests() { return match; } private:
    // V11, night: Balance or Mix and Output as faders; how the two are blended; the pitch: Auto / Percussive / As loaded, and the key
    Fader fadL, fadR;
    int fadLMode = -1;
    Segmented how { { "RING  A x B", "AM", "A x |B|" }, juce::Colour (0xffe8b15c) }, pitch { { "AUTO TUNING", "AS LOADED" }, juce::Colour (0xffe8b15c) };
    juce::ComboBox keyBox;
    void resizedNight();
    juce::ComboBox format;
    Segmented level { { "SOFT CLIP", "NORMALIZE", "EXPORT AS IS" }, juce::Colour (0xffe8b15c) };
    FlatButton savePreset { "Save preset" }, saveSound { "Save sound..." }, autoName { "Auto" }; WordLights autoLight { autoName };
    std::unique_ptr<DragTile> dragTile;
public:
    juce::String autoNameForTests() { autoName.onClick(); return name.getText(); } juce::File renderToFileForTests() { return renderToFile(); }
    Fader& leftFaderForTests() { return fadL; }
    Fader& outputFaderForTests() { return fadR; }
    Segmented& pitchForTests() { return pitch; }
    juce::ComboBox& keyBoxForTests() { return keyBox; }
    juce::String autoNameText (bool otherWay = false) const;
private:
    std::unique_ptr<juce::FileChooser> chooser;
    juce::File renderToFile();
    void applyFormat();
};

// ---- Screens laid over the window ----
class Overlay : public juce::Component
{
public:
    Overlay();
    std::function<void()> onClose;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::Rectangle<int> box() const;
protected:
    FlatButton done { "Done" };
    juce::String title;
    juce::Colour colour { 0xffe7eae5 };
};

class SplitterOverlay final : public Overlay
{
public:
    SplitterOverlay (Context&, Chain*, int index, const juce::String& title, juce::Colour);
    ~SplitterOverlay() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct Lane;
    SplitterEffect* splitter() const;
    void rebuild();
    Context& ctx;
    Chain* chain;
    int index;
    Segmented bands { { "2  Low / High", "3  Low / Mid / High" }, juce::Colour (0xffe7eae5) };
    FlatButton spectrumButton { "See spectrum" }, slope { "24 dB/oct" };
    SplitterGraph graph;
    struct Strip;
    std::unique_ptr<Strip> strip;
    std::vector<std::unique_ptr<Lane>> lanes;
    bool spectrum = false;
};

class TrimOverlay final : public Overlay, private juce::Timer
{
public:
    explicit TrimOverlay (Context&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
private:
    void timerCallback() override;
    Context& ctx;
    WaveView hitWave, bodyWave, seamWave;
    FlatButton hitIn { "+" }, hitOut { "-" }, bodyIn { "+" }, bodyOut { "-" }, resetHit { "Reset to auto-cut" }, resetBody { "Reset to auto-cut" },
               snap { "Snap to zero crossing" };
    std::shared_ptr<const SoundStitchProcessor::Rendered> shown;
    void setupMarkers();
};

juce::String signedNameForTests (const juce::String& exportName);   // the name an export gets (signature rules)
juce::File uniqueFileForTests (const juce::File& folder, const juce::String& name);   // _2, _3 ... when the name is taken

// V12: the settings as a box in front of the plug-in (his pick: 3 and 5 together): the three sounds as waves, one colour editor for the
// one that is chosen, "Additional colours" for the rest of the page, presets, and the options in three columns
juce::File saveFolder(); juce::String signedName (juce::String); void applyExportFormat (SoundStitchProcessor&, int formatId); int exportFormatId (const SoundStitchProcessor&); extern const char* const exportFormatNames[7];
int newSounds();          // 0 tuned to the key, 1 as loaded
class SettingsOverlay final : public Overlay, public juce::SettableTooltipClient, private juce::Timer, private juce::ChangeListener
{
public:
    SettingsOverlay (Context&, std::function<void (float)> setScale);
    ~SettingsOverlay() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    juce::Rectangle<int> spotForTests (const juce::String& id) const;      // where something that can be clicked is
    juce::StringArray spotsForTests() const;
    juce::Rectangle<float> frame() const;                                   // the box itself
    std::function<void (juce::PopupMenu, juce::Rectangle<int>, std::function<void (int)>)> menuForTests;
    double barForTests (int k) const { return barAt (k); }
    double barValueForTests (int k) const { return hsv[k]; }
    juce::StringArray wordsForTests() const; void clickForTests (const juce::String& id);
private:
    struct Spot { juce::String id; juce::Rectangle<float> r; std::function<void()> click; juce::String tip; };
    struct Word { juce::String text; juce::Rectangle<float> r; float size; int style; int spot; juce::Justification just { juce::Justification::centredLeft }; };   // style: 0 a name, 1 a choice, 2 chosen, 3 a value, 4 a tool, 5 the title, 6 a small name that is chosen
    void layout();
    void paintBlock (juce::Graphics&, int, juce::Rectangle<float>, bool chosen, bool over);
    void colourChanged (bool finished);
    juce::Colour chosenColour() const;
    void setChosen (juce::Colour, bool finished);
    void choose (int);
    void timerCallback() override;
    int spotAt (juce::Point<float>) const;
    void menu (juce::StringArray items, int ticked, juce::Rectangle<float> under, std::function<void (int)>);
    void savePreset();
    void typeHex();
    Context& ctx;
    std::function<void (float)> setScale;
    std::vector<Spot> spots; std::vector<Word> words;
    std::vector<std::pair<juce::Rectangle<float>, int>> blocks;             // the pictures you pick a colour with
    std::array<juce::Rectangle<float>, 3> bars;                             // colour, strength, brightness
    struct Arrow { juce::Rectangle<float> r; float dir; int spot; }; std::vector<Arrow> arrows;
    juce::Rectangle<float> dice, undoAt; int diceSpot = -1, undoSpot = -1;
    bool more = false; int chosenSound = 0, chosenRest = 0; float hsv[3] {};
    int hot = -1, held = -1; double spinFrom = -10.0; bool dirty = false; int since = 0; WordLights lights { *this, 80 };
    // Colour, Strength and Brightness drive to where a preset, Randomize, Make legible, undo or another colour sends them (Motor.h, as in Triad); the one in the hand follows the hand
    double barAt (int k) const { return motors[(size_t) k].wasSent() ? motors[(size_t) k].at() : (double) hsv[k]; }   // where a cap is drawn, 0..1
    std::array<Motor, 3> motors; std::array<double, 3> goals {}; bool sentBefore = false; void sendBars(), drive();
    juce::VBlankAttachment driving { this, [this] (double) { drive(); } };
    SoundColours soundsBefore; NightColours nightBefore; juce::String presetBefore;
    ss::mutate::LightChooser lightsPanel;   // V19: "Lights when mutating"
public: ss::mutate::LightChooser& lightsPanelForTests() { return lightsPanel; } private:
    juce::TextEditor signature; std::unique_ptr<juce::TextEditor> hex; std::unique_ptr<juce::FileChooser> chooser;
    std::array<juce::Path, 3> shapes; juce::String shapesOf;
    struct Corner { juce::String id; juce::Rectangle<float> now, goal; }; std::vector<Corner> corners; double cornersAt = 0; juce::Rectangle<float> cornersIn;   // V17 (1529): the corner box round every chosen word; it slides to another one
public: juce::Rectangle<float> cornerForTests (const juce::String& id) const { for (auto& c : corners) if (c.id == id) return c.goal; return {}; } private:
    // V16: a newer Sound Stitch: left of Done
    juce::SharedResourcePointer<NewVersion> versions; juce::String shownOffer; juce::Point<float> newDotAt; void useNewVersion(), newsMoved(); void changeListenerCallback (juce::ChangeBroadcaster*) override;
};
}
