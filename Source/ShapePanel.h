#pragma once
#include "Look.h"
#include "Generator.h"
#include "Settings.h"
#include "AudioEngine.h"
#include "SoundPicture.h"
#include "MovingIcons.h"
#include "Stitch/StitchWidgets.h"

// Triad's shape editing, shared by the LFO tab and Triad Time: the grid editor, its toolbar (length, grid,
// snap, 2x, 1/2, flip, undo...), the preset palette (every folder, the USER folder) and the shape generator.
// What is edited (an LFO of a band, or one of Triad Time's envelopes) is a ShapeHost.

// The shape being edited and what goes with it.
struct ShapeHost
{
    virtual ~ShapeHost() = default;
    virtual triad::mod::Shape getShape() const = 0;
    virtual void setShape (const triad::mod::Shape&, bool undoable) = 0;   // undoable: a step of its own
    virtual void beginEdit() {}                       // a drag (or a double-click) starts: one undo step for all of it
    virtual bool canUndo() const { return false; }
    virtual bool canRedo() const { return false; }
    virtual bool undo() { return false; }
    virtual bool redo() { return false; }
    virtual int getLength() const = 0;                // index into triad::mod::lengths()
    virtual void setLength (int) = 0;
    virtual bool allowsLength (int index) const { juce::ignoreUnused (index); return true; }
    virtual float getPhase() const = 0;               // the playing position 0..1 (< 0: not playing)
    virtual float getPhaseNow() const { return getPhase(); }   // the same, carried on to this very moment (smooth motion)
    virtual juce::Colour getColour() const = 0;
    virtual juce::String valueLabel (int percent) const { return juce::String (percent) + "%"; }   // the scale on the left
    // Instead of 0..100% on the left: labels at heights 0..1 (0.18.0, band-edge LFOs: 20, 50, 100 ... 20k Hz), each
    // with a faint line across.
    virtual std::vector<std::pair<float, juce::String>> valueMarks() const { return {}; }
    // Triad Time's grid, laid out as ShaperBox's: 4 x 4 big squares; across, every quarter divided in 4 (bright lines) and
    // those in 4 again (faint: 64 columns at GRID 1/64 for a 1-bar pattern); down, every quarter in 4 (16 rows), and
    // points snap to all of them. Triad's LFOs keep their own grid (false).
    virtual bool squareGrid() const { return false; }
    // Triad Time's TIME: shaded below the corner-to-corner diagonal (where it reaches back before the cycle began), as
    // ShaperBox's Time view, instead of under the line.
    virtual bool shadeBelowDiagonal() const { return false; }
    virtual bool fillsUnderLine() const { return true; }   // design: false for band-edge LFOs (their backdrop shows the band)
    // Triad Time's TIME: its own preset folders (pitch and chops, TimePresets.h) in the palette, first in the folder menu.
    virtual bool offersTimePresets() const { return false; }
    virtual bool ducksFirst() const { return false; }        // Triad Time (0.29.0): BASIC opens with a line of sidechain shapes, without the flat one
    // The proportions ShaperBox draws its grid with (width / height of the plot, 1 bar across and 1 bar down).
    static constexpr float shaperBoxAspect = 3.48f;   // (Triad Time's grid had these proportions until 0.25.0; it is taller now)
    // A label on a straight line (Triad Time's TIME: what it plays, "FWD -12 st", "REV 0 st", "FREEZE"), and when the
    // labels show: 0 never, 1 on the lines either side of a point being dragged, 2 on every line (that has room).
    virtual juce::String segmentLabel (const triad::mod::Point& from, const triad::mod::Point& to) const { juce::ignoreUnused (from, to); return {}; }
    virtual int segmentLabelMode() const { return 0; }
    // A label over each point (design, band-edge LFOs: the frequency it takes the edge to, "1.23 kHz").
    virtual juce::String pointLabel (const triad::mod::Point&) const { return {}; }
    virtual void setStatus (const juce::String&) {}
    // The wave menu's "Reset wave" (0.20.0): back to how the LFO started (Triad's LFOs; none in Triad Time).
    virtual bool canResetShape() const { return false; }
    virtual void resetShape() {}
    // Behind the grid, drawn every frame (0.15.0): the sound coming in, as a waveform across the cycle or as a spectrum.
    // hasBackdrop: whether there is one now; paintBackdrop draws it in the grid's area (under the grid lines and the line).
    virtual bool hasBackdrop() const { return false; }
    virtual bool backdropFollowsPlayhead() const { return false; }   // (0.25.0) only the part the playhead passes changes: only that is drawn again
    virtual void paintBackdrop (juce::Graphics&, juce::Rectangle<float> plot) { juce::ignoreUnused (plot); }
};

namespace triad::ui
{
// The sound across a cycle (WaveTrace) drawn as a filled waveform, up and down from the middle of `plot`: this cycle in
// `colour`, what is left of the one before fainter. Heights as a clip in the playlist (lifted a little: level^0.6).
// thresholdDb (when not NaN): the trigger's threshold, as two faint lines.
void drawWaveTrace (juce::Graphics&, juce::Rectangle<float> plot, const std::array<float, triad::WaveTrace::bins>& level,
                    const std::array<int, triad::WaveTrace::bins>& age, juce::Colour colour, float thresholdDb);
float waveHeight (float level);   // 0..1 of the half height

// A live spectrum behind a grid. 0.25.0 (Thomas): drawn as the BANDS tab's picture (Sound Stitch's splitter): the same
// points, tilt and movement, a fill fading down and a bright line; the range low .. high Hz in `colour` (a band's) as
// loud as its slopes let it through, the whole sound faint behind it. Reads a SpectrumTap.
class SpectrumBackdrop
{
public:
    SpectrumBackdrop();
    // lowOrder / highOrder (0.20.0): the band's slopes (crossover orders), so the lit range fades as they do; 0: a hard
    // edge (an open end).
    // viewLow / viewHigh (0.21.0): the frequencies across the plot (the LFO tab's spectrum zoomed to the range an LFO
    // works in; FULL SPECTRUM: 20 Hz to 20 kHz).
    void paint (juce::Graphics&, juce::Rectangle<float> plot, triad::SpectrumTap&, double sampleRate, float lowHz, float highHz, juce::Colour colour,
                int lowOrder = 0, int highOrder = 0, float viewLow = 20.0f, float viewHigh = 20000.0f);
private:
    static constexpr int fftSize = 8192;   // 0.20.0: twice the detail (5.9 Hz steps at 48 kHz)
    SoundFeed feed;
    std::vector<float> samples, window, shares;
    std::array<float, 7> shareKey {};
    double silence = 1.0;
    std::vector<std::complex<float>> bins;
    float windowSum = 0.0f;
    uint32_t lastWrite = 0;
    double lastTime = 0.0;
};
}

// The grid, in the spirit of ShaperBox / Gross Beat / Serum: points on a grid that snap by default,
// segments you can bend, and the playing position shown as it moves.
//   Add a point: double-click.        Move: drag a point (Alt / Cmd: no snapping).
//   Delete: double-click a point.     Curve: drag the small dot in the middle of a line.
//   Select: drag in empty space.      Right-click: flip, copy, paste, grid options.
class ShapeEditor final : public juce::Component, public juce::TooltipClient
{
public:
    ShapeEditor() { addChildComponent (signs); signs.can = [this] (int k) { return canDo (k); }; signs.has = [this] (int k) { return k != stitch::EditSigns::reset || (host != nullptr && host->canResetShape()); }; stitch::EditSigns::picture = drawRowSign; signs.onDo = [this] (int k) { doSign (k); }; setWantsKeyboardFocus (true); setTitle ("Shape"); if (triad::stitch::enabled()) stitch::setSurface (*this, stitch::display()); }
    juce::String getTooltip() override;              // the hint: what the mouse can do where it is
    static inline const juce::Component* drawing = nullptr;   // the grid being painted (what is behind it is drawn on its pixels)
    void setHost (ShapeHost*);
    ShapeHost* getHost() const noexcept { return host; }
    void reload();                                   // re-read the shape from the host
    void apply (const std::function<triad::mod::Shape (const triad::mod::Shape&)>&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    // 0.27.0: the bar over two points or more selected; right-click on the grid: a menu with the same signs and the rest. What they do is done
    // to the points selected, or to the whole wave when none are.
    void showMenu (juce::Point<float> mouse);
    std::function<void()> onGrid;                    // the grid, the snap or the triplets were chosen in it
    bool gridChosen (int id);
    static constexpr int cutItem = 101, copyItem = 102, gridItem = 200, snapItem = 301, tripletItem = 302;
    stitch::EditSigns& getSigns() noexcept { return signs; }
    void moveToGrid();
    void flipOver();                                 // upside down: the points selected
    void onStretch (const std::function<triad::mod::Shape (const triad::mod::Shape&)>&);   // from the first point selected to the last, as if it were a wave of its own
    void updateSigns();
    void resized() override { signs.setBounds (getLocalBounds()); updateSigns(); }
    void selectAll();
    void deleteSelected();
    // Move the wave, or the points selected, one grid step left (-1) or right (+1); fine: an eighth of a step
    // (0.16.1, ShaperBox's move buttons). The whole wave wraps round the cycle; selected points stop at their neighbours.
    void moveWave (int direction, bool fine);
    int numSelected() const;
    // Copy, cut and paste (0.25.0, Thomas: Cmd X too): the points selected, or the whole wave when none (or all) are.
    // Some of them: the line from the first to the last selected one. It is pasted where the mouse is (at the grid's
    // nearest line), or, with the mouse elsewhere, right after the last one; pasted points are selected, ready to move.
    void copyShape();
    void cutShape();
    void pasteShape (float where = -1.0f);          // where: a place in the cycle (the menu's), else the mouse's
    bool copiesPart() const { return numSelected() >= 1 && numSelected() < (int) shape.size(); }
    bool undo();
    bool redo();
    // Grid: note value of one column (4 = 1/4, 8 = 1/8 ...), triplets, snapping.
    int gridDivision = 16;
    bool triplet = false, snap = true;
    int columns() const;
    int rows() const;           // the grid's rows: 8 (Triad's LFOs), 16 (Triad Time, as ShaperBox)
    int snapRows() const;       // the steps points snap to up and down: 16
    juce::Rectangle<float> plot() const;
    float plotAspect() const;                        // the grid's width / height on screen
    juce::Point<float> toScreen (const triad::mod::Point&) const;
    const triad::mod::Shape& getShape() const noexcept { return shape; }
    std::function<void()> onChange;
    std::function<void (const triad::mod::Shape& was, bool again)> onStep;   // after undo (again: redo), before onChange
    int getLayerRenders() const noexcept { return layerRenders; }
    void frame (double time);   // every frame of the screen (up to 120 a second): the playing position
    static triad::mod::Shape clipboard;
    struct ClipPart { triad::mod::Shape points; float next = 0.0f; juce::String text; };   // a stretch: points as they stood in the cycle
    static ClipPart clipPart;
    // From the settings (0.25.0): how strong the grid's lines are, and the sound behind it (1: as made).
    static inline float gridStrength = 1.0f, soundStrength = 1.0f;
    static float strengthFor (float setting) { return setting < 0.5f ? 0.1f + 1.8f * setting : 1.0f + 3.6f * (setting - 0.5f); }
private:
    void paintLayer (juce::Graphics&);
    bool drawSegmentLabel (juce::Graphics&, int segment, bool onlyIfRoom) const;
    int hitPoint (juce::Point<float>) const;
    int hitCurve (juce::Point<float>) const;
    juce::Point<float> curveHandle (int segment) const;
    triad::mod::Point snapPoint (triad::mod::Point, bool snapping) const;
    void commit (bool undoable);
    juce::Colour shapeColour() const;
    bool isSquareGrid() const;
    bool canDo (int sign) const;
    void doSign (int sign);
    std::pair<float, float> selectedStretch() const;
public:
    static void drawRowSign (juce::Graphics&, int, juce::Point<float>, float size, juce::Colour, double);   // the bar's seven, as in the row under the grid
private:
    float pasteAt = -1.0f;                           // right-clicked: where in the cycle
    stitch::EditSigns signs;

    ShapeHost* host = nullptr;
    triad::mod::Shape shape { triad::mod::flat() }, dragStart;
    std::vector<bool> selected;
    enum class Drag { none, points, curve, select } drag = Drag::none;
    int dragIndex = -1, hoverPoint = -1, hoverCurve = -1;
    juce::Point<float> mouseStart;
    juce::Rectangle<float> selection;
    std::vector<bool> selectionStart;
    float phase = -1.0f;
    // Everything but the playing position is drawn once into an image (until the shape, selection, hover,
    // grid or size changes), so following the playhead costs a narrow strip per frame.
    juce::Image layer;
    juce::int64 layerKey = 0;
    int layerRenders = 0;
    double lastFrame = 0.0, lastWhole = 0.0;
    bool hadBackdrop = false;
    juce::SharedResourcePointer<triad::ui::FramePacer> pacer;
    juce::VBlankAttachment frames { this, [this] (double t) { frame (t); } };
};

// The USER folder of the palette: shapes Thomas saved, one file each (.triadlfo) in ~/Music/Triad/LFO Shapes,
// so every Triad, every Triad Time and every project sees them.
namespace triad::userShapes
{
struct Entry { juce::String name; triad::mod::Shape shape; juce::File file; };
// Two folders (0.26.0): the shapes saved by name, and those kept from the dice (Save under it, the check), in "Generated" beside them.
juce::File folder (bool generated);
std::vector<Entry> load (bool generated = false);                       // sorted by name
juce::File save (const juce::String& name, const triad::mod::Shape&, bool generated = false);   // a new name if it is taken; {} on failure
bool rename (const juce::File&, const juce::String& newName);
bool remove (const juce::File&);                                        // to the Trash when there is one
}

// The names one gives to Triad's own shapes (0.29.0, Thomas: "I want to be able to rename LFOs"): a list beside one's own shapes, for every Triad and Triad Time. `usual`: folder and name as they come.
namespace triad::shapeNames
{
juce::String of (const juce::String& folder, const juce::String& usual);       // its name now
bool has (const juce::String& folder, const juce::String& usual);
bool set (const juce::String& folder, const juce::String& usual, const juce::String& name);   // "" or the usual one: as it came
}

// FAVORITES (0.15.0): the shapes and patterns marked with the heart, in Triad and Triad Time (one list for the computer,
// in TriadSettings::favouriteShapesFile()). A favourite is the shape itself, so it stays if a folder changes later.
namespace triad::favouriteShapes
{
struct Entry { juce::String name; triad::mod::Shape shape; juce::String key; };
std::vector<Entry> load();                                    // newest first
juce::String keyOf (const triad::mod::Shape&);
bool contains (const triad::mod::Shape&);
bool add (const juce::String& name, const triad::mod::Shape&);
bool remove (const triad::mod::Shape&);
bool toggle (const juce::String& name, const triad::mod::Shape&);   // true: now a favourite
bool rename (const triad::mod::Shape&, const juce::String& name);   // (0.29.0) its name in the list
juce::int64 version();                                         // changes whenever the list does (any window, any plug-in)
}

// The grid with its toolbar and the preset palette under it.
class ShapePanel final : public juce::Component, private juce::Timer
{
public:
    ShapePanel();
    ~ShapePanel() override;
    void setHost (ShapeHost*);                   // what is edited (reloads the grid)
    ShapeEditor& getEditor() noexcept { return editor; }
    void updateToolbar();
    // The preset palette shows one category (folder) at a time, a page of up to 11 shapes at a time;
    // big folders have several pages (< and >, or the mouse wheel over the palette).
    static constexpr int paletteSize = 11;
    // The layout (0.16.1). `strip`: Triad's LFO tab, the toolbar and a row of 11 small shapes under the grid. `browser`:
    // Triad Time's approved layout, the toolbar with room for the window's own boxes (MIX AND SMOOTHING) right of SAVE
    // and the move buttons; the presets in a browser of their own (getBrowser(), placed by the window): the folder
    // button, FAVORITES, a search box, the pages (click the page number to type one) and 10 shapes with their names.
    enum class Layout { strip, browser };
    void setLayout (Layout);
    Layout getLayout() const noexcept { return layout; }
    juce::Component& getBrowser();
    static constexpr int browserPageSize = 10, browserToolbarHeight = 42, browserToolbarGap = 2;
    int pageSize() const noexcept { return layout == Layout::browser ? browserColumns * 2 : paletteSize; }
    // 0.23.0 mock-up (Generate in a drawer): the browser's tiles across (5; 7 with the whole width) and room at the right
    // of its top row for the drawer's button.
    void setBrowserColumns (int columns, int topRightInset);
    // 0.25.0 (Thomas, Triad Time): the folder, FAVORITES, the search and the pages in the toolbar too, so the browser is
    // only its tiles; `end`: room at the toolbar's right end for the window's own buttons.
    void setOneRow (bool, int end);
    juce::Rectangle<int> getToolbarEnd() const;            // (in this panel) that room
    void setGridInsetRight (int width);                    // room beside the grid for the window's own panel (LFO: ROUTING)
    // The browser's search: the shapes whose names have every word typed (from every folder and USER); "" = the folder.
    void setSearch (const juce::String&);
    juce::String getSearch() const { return search; }
    void toggleFavouritesFolder();                         // FAVORITES: open it, or back to the folder before
    juce::Button& getMoveLeftButton() noexcept { return moveLeftButton; }
    juce::Button& getMoveRightButton() noexcept { return moveRightButton; }
    bool isPaletteCurrent (int paletteButton) const;       // the shape on the grid (outlined)
    // The folders (0.26.0, Thomas: "extra" was confusing): the shapes by type, seven of them, whoever drew them (by hand, or the dice); then
    // one's own.
    static constexpr int numTypes = 7;        // Basic, Squares, Steps, Triangles, Angles, Hard + curve, Soft
    static const std::vector<int>& presetsOf (int type);      // what is in one, in its order
    static juce::String presetTitle (int type, int position); // and as what
    static int typeOf (const triad::mod::Shape&);             // where a shape belongs
    static constexpr int userFolder = 1000;   // Saved: the shapes saved by name
    static constexpr int generatedFolder = 5000;   // Generated: those kept from the dice
    static constexpr int timeFolder = 2000;   // Triad Time's TIME folders: timeFolder + 0 ... (first in the menu for TIME)
    static constexpr int allFolder = 3000;    // ALL: every preset together (Triad's shapes and the TIME patterns)
    static constexpr int favouritesFolder = 4000;   // FAVORITES: the shapes marked with the heart (newest first)
    // The heart in the corner of palette button i (as if clicked).
    void toggleFavourite (int paletteButton);
    bool isPaletteFavourite (int paletteButton) const;
    void setPaletteCategory (int);            // a preset category, or userFolder
    int getPaletteCategory() const noexcept { return paletteCategory; }
    void setPalettePage (int);
    int getPalettePage() const noexcept { return palettePage; }
    int getNumPalettePages() const;
    int getNumPaletteButtons() const noexcept { return (int) presetButtons.size(); }
    juce::Button* getPaletteButton (int i) const { return i >= 0 && i < (int) presetButtons.size() ? presetButtons[(size_t) i].get() : nullptr; }
    // SAVE: keeps the shape in the USER folder (asks for a name through askName, when set).
    std::function<void (const juce::String& title, const juce::String& initial, std::function<void (const juce::String&)>)> askName;
    juce::File saveShapeToUser (const juce::String& name);   // then shows Saved on the page with it
    juce::File keepGenerated();                              // the dice's shape into Generated (once; what is there already is given back)
    // The folders' menu (his pick 52), over the window: the folders at the left, the shapes of the one under the mouse at the right.
    void showCategoryMenu();
    void closeMenu();
    bool isMenuOpen() const;
    juce::Component* getMenu() const;
    juce::StringArray getMenuFolders() const;
    bool lookAt (const juce::String& folder);                // as if the mouse rested on it
    bool pickFolder (const juce::String& folder);            // as if clicked
    juce::Button* getMenuShape (int i) const;                // the shapes shown (a click uses it)
    static constexpr int menuWidth = 620, menuHeight = 340;
    juce::Button& getSaveButton() noexcept { return saveButton; }
    void goTo (int category, int index);                     // (0.29.0) that folder, on the page with its shape `index`
    bool goToShown();                                        // (0.30.0) the wave on the grid came from outside (a mutation, undo): its folder and its page; false: it is in none
    std::function<void()> onChange;           // the shape or the length changed
    // 0.28.0 (714): the presets of the section one is in, one after the other, for a line that walks through them (Triad Time's top).
    // at: the one on the grid, also when it was changed by hand since; -1: none of these.
    struct Walk { juce::StringArray names; int at = -1; juce::String section; };
    Walk getWalk();
    void walkTo (int index);                  // as if its tile had been clicked; the page with it comes too
    std::function<void()> onWalk;             // another section, or something else in it
    void setWalkPlace (const juce::String&);  // whose wave this is (Time or Volume, which pattern): each remembers where it was
    void forgetWalks() { walkAt.clear(); if (onWalk) onWalk(); }
    void forgetWalk();                        // the wave on the grid is a new one (the dice, a flat line)
    // A value typed over its button (a right-click on it, or on the arrows beside it).
    void typeLength();
    void typeGrid();
    static int lengthFromText (const juce::String&);   // "2 bars", "1/8", "1/8T", "3 bars d", "0.5 Hz", "4" (bars); -1: none
    juce::TextEditor* getTypingBox() const { return typing.box(); }
    juce::Button& getLengthButton() noexcept { return lengthButton; }
    juce::Button& getUndoButton() noexcept { return undoButton; }
    void setUndoOutside() { undoOutside = true; }           // (0.29.0) the window has Undo and Redo on its own top line
    juce::Button& getRedoButton() noexcept { return redoButton; }
    juce::Button& getPrevPage() noexcept { return prevPage; }
    juce::Button& getNextPage() noexcept { return nextPage; }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseUp (const juce::MouseEvent&) override;   // on the page number: jump to a page (or, in ALL, to a folder)
    void showPageMenu(); void showLengthMenu(); void showGridMenu();
    void resized() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;   // the search's magnifying glass (one row)
private:
    void paintGlass (juce::Graphics&) const;
    void timerCallback() override;              // hearts marked in another window (or plug-in) show here too
    juce::int64 favouritesSeen = 0;
    void stepLength (int direction);
    void rebuildPalette();
    void refreshWalk(); juce::StringArray walkNames; std::vector<juce::String> walkKeys; juce::String walkOf, walkPlace; std::map<juce::String, std::pair<juce::String, juce::String>> walkAt;   // walkAt: for each wave the section and the name of the preset it came from
    struct PaletteShape { juce::String name; triad::mod::Shape shape; juce::File file; juce::String folder = {}, usual = {}; };   // folder, usual: Triad's own, as it came (shapeNames)
    void showShapeMenu (const PaletteShape&);                // a right-click on a tile
    void renameShape (const PaletteShape&, const juce::String& name);
    void namesChanged();
    std::vector<PaletteShape> shapesOf (int category, int first, int count) const;   // some of a folder's (all of the search's: category -1)
    int countOf (int category) const;
    static juce::String folderName (int category);
    juce::String paletteFolderName() const { return folderName (paletteCategory); }
    std::unique_ptr<juce::Button> makeTile (const PaletteShape&, bool named, std::function<void()> used);
    struct Menu;
    friend struct Menu;
    std::unique_ptr<juce::Component> menu;   // (a Menu)
    bool isTimeFolder (int category) const noexcept { return category >= timeFolder && category < allFolder; }
    bool timeHost() const { return host != nullptr && host->offersTimePresets(); }
    // A sidechain shape (0.29.0, Thomas: "it just needs to be that one shape ... it switches the bars to 1/4"): one duck over the whole grid, and the
    // length goes to one beat. The next other shape, and undo, bring the length of before back.
    // Any of Volume's shapes with "sidechain" in its name (or its folder's) does the same: a saved one too, as it was drawn.
    void use (const triad::mod::Shape&, bool sidechain = false);
    bool saysSidechain (const PaletteShape&) const;
    void stepped (const triad::mod::Shape& was, bool again);
    juce::String gridKey() const;                             // the shape on the grid (favouriteShapes::keyOf); one PUMP on each beat is PUMP 1/4
    struct Took { juce::String place, was, now; int lengthWas, lengthNow; }; std::vector<Took> took; std::map<juce::String, int> lengthBefore;
    bool ducksFirst() const { return host != nullptr && host->ducksFirst(); }
    int validCategory (int category) const;

    ShapeHost* host = nullptr;
    ShapeEditor editor;
    juce::TextButton saveButton { "SAVE" };
    triad::stitch::TypeButton lengthButton, gridButton;
    juce::TextButton snapButton { "SNAP" }, doubleButton { "2x" }, halfButton { "1/2" };
    stitch::TypeBox typing;
    triad::ui::IconButton prevLength { triad::ui::IconButton::Icon::left, "Shorter" },
                          nextLength { triad::ui::IconButton::Icon::right, "Longer" },
                          clearButton { triad::ui::IconButton::Icon::trash, "Start over, a flat line" },
                          reverseButton { triad::ui::IconButton::Icon::reverse, "Back to front" },
                          flipButton { triad::ui::IconButton::Icon::flipVertical, "Upside down" };
    std::unique_ptr<juce::Button> undoOwner { stitch::makeUndo (false) }, redoOwner { stitch::makeUndo (true) };   // his pick 350
    juce::Button &undoButton { *undoOwner }, &redoButton { *redoOwner };
    std::vector<std::unique_ptr<juce::Button>> presetButtons;
    int paletteCategory = 0, palettePage = 0;
    juce::TextButton categoryButton;
    triad::stitch::StepWord prevPage { -1, "The page before" }, nextPage { 1, "The page after" };   // his pick 372
    juce::Label pageLabel;
    int browserColumns = 5, browserTopInset = 0;
    juce::Rectangle<int> paletteArea;
    juce::SharedResourcePointer<TriadSettings> settings;
    // 0.16.1: the browser layout
    struct Browser;
    friend struct Browser;
    void layoutBrowser();
    void layoutTiles();
    void refreshCurrent();
    juce::Component& paletteParent();
    int searchCount() const;
    Layout layout = Layout::strip;
    std::unique_ptr<Browser> browser;
    bool oneRow = false, undoOutside = false;
    int toolbarEnd = 0, gridInsetRight = 0;
    juce::String search;
    int folderBeforeFavourites = 0;
    juce::Colour builtColour;
    triad::ui::IconButton moveLeftButton { triad::ui::IconButton::Icon::moveLeft, "Move it left", "Shift: a little" },
                          moveRightButton { triad::ui::IconButton::Icon::moveRight, "Move it right", "Shift: a little" };
    juce::TextButton favouritesButton;
    juce::TextEditor searchBox;
};

// The shape generator: Angular / Soft / Chaos, HARD / MIX / SOFT, and the dice that draws a new shape on the
// target editor's grid (undoable). Under the dice: the green check (you like the shape on the grid) and the red X
// (you do not: it draws a new one), which train the dice on your taste, one taste per kind of shape.
class GeneratorPanel final : public juce::Component
{
public:
    GeneratorPanel();
    static constexpr int preferredHeight = 250;
    void keep();                                 // the save sign, or the check: the shape on the grid is kept (0.26.0)
    std::function<void()> onKeep, onDrawn;       // onDrawn: the dice drew a new one
    juce::Button& getKeepButton() noexcept { return *keepButton; }
    // The presets the dice draws from (FROM: chips): Triad's LFOs INFILTRATOR or SHAPERBOX; Triad Time's TIME GROSS BEAT or
    // TIME PRESETS; its VOLUME GROSS BEAT or INFILTRATOR. The first is the default; each dice (taste key) remembers its own.
    void setSources (const std::vector<triad::mod::Source>&);
    void setSource (triad::mod::Source);
    triad::mod::Source getSource() const noexcept { return source; }
    void setTarget (ShapeEditor* e) { target = e; updateRatingButtons(); }
    void generate();
    // Which taste the check and the X train and the dice follows: "lfo" (Triad's LFOs), "time", "volume" (Triad Time).
    void setTasteKey (const juce::String&);
    juce::String getTasteKey() const { return tasteKey; }
    void rate (bool liked);                      // the shape on the grid; a dislike then draws a new one
    triad::mod::Taste getTaste() const;          // as saved
    void forgetTaste();
    juce::Button& getLikeButton() noexcept { return *likeButton; }
    juce::Button& getDislikeButton() noexcept { return *dislikeButton; }
    static juce::File tasteFile (const juce::String& key);   // next to Triad's settings
    void setStyle (float angular, float soft, float chaos);   // 0..1 each
    triad::mod::Style getStyle() const;
    void setSeed (juce::int64 seed) { random.setSeed (seed); }
    juce::Button& getGenerateButton() noexcept { return *generateButton; }
    void mouseDown (const juce::MouseEvent&) override;   // right-click the check or the X: forget the taste
    juce::Slider& getChaosSlider() noexcept { return chaosSlider; }
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    void saveStyle();
    void updateRatingButtons();
    void showTasteMenu();
    ShapeEditor* target = nullptr;
    juce::String tasteKey { "lfo" };
    std::unique_ptr<juce::Button> likeButton, dislikeButton, keepButton;
    triad::stitch::ValueSlider angularSlider, softSlider, chaosSlider;
    // Hard, Mix and Soft: the faders drive there, as a mixing desk's motorised ones; a hand on one stops its motor.
    std::array<triad::stitch::ValueSlider*, 3> faders() { return { &angularSlider, &softSlider, &chaosSlider }; }
    std::array<triad::stitch::Motor, 3> motors;
    void drive(), letGo (juce::Slider&);
    juce::VBlankAttachment frames { this, [this] (double) { drive(); } };
    juce::TextButton hardStyleButton { "HARD" }, mixStyleButton { "MIX" }, softStyleButton { "SOFT" };
    std::vector<triad::mod::Source> sources { triad::mod::Source::infiltrator };
    triad::mod::Source source = triad::mod::Source::infiltrator;
    std::vector<std::unique_ptr<juce::TextButton>> sourceButtons;
    void updateSourceButtons();
    std::unique_ptr<juce::Button> generateButton;
    juce::Random random;
    juce::StringArray recentShapes;
    juce::SharedResourcePointer<TriadSettings> settings;
};

// Generate out of the way (0.23.0 mock-up, Thomas: "it doesn't need to be there the whole time ... you press like a caret
// ... it slides over top ... and you can just slide it back"): a small dice with a caret beside the presets' pages; a
// click slides the generator in over the presets' right end, another (or the caret on the panel) slides it back.
class GenerateDrawer final : public juce::Component, private juce::Timer
{
public:
    static inline bool enabled = true;    // 0.23.0 (Thomas's OK, 25 Dec); off: the earlier layout (the mock-up tool compares)
    GenerateDrawer();
    void setContent (juce::Component&);
    juce::Button& getButton() noexcept { return button; }
    enum class Icon { dice, routing, mix };   // mix (0.25.0): Triad Time's Time, Volume, Smooth, Attack and Release
    std::function<void()> onOpen;           // (one drawer at a time: the window closes the other)
    void setIcon (Icon i, const juce::String& hint) { icon = i; stitch::setHint (button, hint); button.repaint(); }
    Icon getIcon() const noexcept { return icon; }
    void setOpenArea (juce::Rectangle<int>);   // where it sits when open, in its parent
    void setOpen (bool open, bool animate = true);
    void frame (double time);                  // (called with every frame of the screen)
    bool isOpen() const noexcept { return target > 0.5f; }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
public:
    static inline int style = 2;           // (2: black, with a fine line: his 700; the others for the mock-ups: 0 melts into the page, 1 no line, 3 framed)
    bool hitTest (int x, int y) override;
    juce::Rectangle<int> card() const { return getLocalBounds().withTrimmedLeft (melt).withTrimmedTop (melt).withTrimmedBottom (melt); }   // what is seen of it
private:
    static constexpr float handleWidth = 22.0f; static constexpr int melt = 10;   // how far its black reaches past it
    bool overHandle = false;
    void timerCallback() override;
    void place();
    double lastFrame = 0.0;
    juce::VBlankAttachment frames { this, [this] (double t) { if (! triad::moving::filming) frame (t); } };
    class Toggle final : public triad::moving::DiceButton
    {
    public:
        explicit Toggle (GenerateDrawer& d) : DiceButton ("Generate"), drawer (d) { stitch::setHint (*this, "Draw a shape for me"); }
        void paintButton (juce::Graphics&, bool over, bool down) override;
    protected:
        double period() const override;
        bool restarts() const override { return drawer.icon != Icon::routing; }
        void step() override;                   // Trigger and routing: the icon opens and closes with its drawer
        bool busy() const override { return DiceButton::busy() || now - turned < 0.5; }
    private:
        GenerateDrawer& drawer;
        bool wasOpen = false;
        double turned = -10.0;
        float openFrom = 0.0f, opened = 0.0f;
    };
    juce::Component* content = nullptr;
    Icon icon = Icon::dice;
    Toggle button { *this };
    juce::Rectangle<int> openArea;
    float amount = 0.0f, target = 0.0f;
};
