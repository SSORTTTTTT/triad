#pragma once
#include "MoveMenu.h"
#include "CrossoverDisplay.h"
#include "BandStrip.h"
#include "BandScroll.h"
#include "SettingsPanel.h"
#include "UpdateDot.h"
#include "TriadSigns.h"
#include "LfoPage.h"
#include "MatrixPage.h"
#include "MutateMenu.h"
#include "PluginCatalog.h"
#include "PluginSearch.h"
#include "Settings.h"
#include "Theme.h"
#include "Stitch/StitchWidgets.h"
#include "Stitch/NameSheet.h"

using TriadLook = triad::ui::TriadLook;

// The frequency panel's view of Triad (its bands, PRE / POST, LIVE, band copy / paste).
std::unique_ptr<CrossoverHost> makeCrossoverHost (TriadProcessor&);

// A small "Save as" panel shown inside Triad's own window (typing works in every DAW).
class NamePrompt final : public juce::Component, private juce::Timer
{
public:
    NamePrompt();
    void show (const juce::String& title, const juce::String& initial, std::function<void (const juce::String&)> onSave);
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void visibilityChanged() override { if (isVisible()) startTimerHz (60); else stopTimer(); }
    void resized() override;
    void lookAndFeelChanged() override;
    juce::TextEditor text;
    juce::Point<float> penPlace() const;   // beside the name
    float penShown() const { return text.hasKeyboardFocus (true) ? 1.0f : over; }
private:
    void finish (bool save);
    void timerCallback() override;
    float over = 0.0f; double overSince = -1.0;
    juce::TextButton saveButton { "Save" }, cancelButton { "Cancel" };
    juce::String title;
    std::function<void (const juce::String&)> callback;
};

class TriadEditor final : public juce::AudioProcessorEditor, public StripHost,
                          private juce::Timer, private juce::ChangeListener
{
public:
    // 0.17.0: 80 taller (was 620), so the LFO tab's grid keeps its height with the shapes browser under it (Thomas's
    // layout, as Triad Time's); the bands get more room for slots.
    static constexpr int logicalWidth = 1000, logicalHeight = 700;
    enum class Tab { bands = 0, lfo, matrix };

    explicit TriadEditor (TriadProcessor&);
    ~TriadEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    // StripHost
    void chooseEffect (int band, int slot, juce::Component& target) override;
    void setCrossoverFrequency (int index, float hz) override;
    void showLfo (int band, int slot) override;
    void linkEdgesToLfo (int band, int edge);   // "~ Link to LFO" on a band's edges (0.18.0)
    void drawMove (int band);                    // "Draw the band's movement" (0.27.0)
    void showLfoAt (int band, int lfo) { setTab (Tab::lfo); lfoPage.select (band, lfo); }
    MoveMenu* getMoveMenu() const { return moveMenu.lock().get(); }   // while it is open
    std::weak_ptr<MoveMenu> moveMenu;
    void showBandMenu (int band, juce::Component& target, bool atMouse = false) override;
    // A choice from the band menu (its item ids): copy/paste band state, chains, LFOs, move, remove.
    void bandMenuChoice (int band, int choice, const juce::Array<juce::File>& chainFiles = {});
    enum BandMenuItem { bandMenuCopy = 7, bandMenuPaste = 8, bandMenuPastePlugin = 9 };
    void bandDrag (int band, const juce::MouseEvent&, int phase) override;
    bool isFavourite (const juce::String& format, const juce::String& name) override;
    void setFavourite (const juce::String& format, const juce::String& name, bool) override;
    juce::String getFavouriteType (const juce::String& format, const juce::String& name) override;
    void setFavouriteType (const juce::String& format, const juce::String& name, const juce::String& type) override;
    // The type a plug-in is listed under in FAVORITES: one set by hand, else its own (an Audio Unit borrows the
    // category of the VST3 of the same name; Audio Units only say "Effect").
    juce::String favouriteTypeOf (const EffectEntry&, const std::vector<EffectEntry>& all) const;

    // MUTATE (0.29.0): a new version of the preset, kept in the day's folder; back to the one they came from; its menu.
    void mutate(); void mutateBack(); void openMutateMenu();
    triad::mutate::Icon& getMutateIcon() noexcept { return mutateIcon; } triad::mutate::Note& getMutateNote() noexcept { return mutateNote; } triad::mutate::Lights& getMutateLights() noexcept { return mutateLights; }
    std::shared_ptr<triad::mutate::Menu> getMutateMenu() const { return mutateMenu.lock(); }   // while it is open
    juce::Random mutationChance;                                   // (tests: the same ones again)
    void setTab (Tab);
    void openSettings (SettingsPanel::Page = SettingsPanel::bands);   // the gear (0.26.0)
    SettingsPanel& getSettingsPanel() noexcept { return settingsPanel; }
    Tab getTab() const noexcept { return tab; }
    void setScale (double);
    double getScale() const noexcept { return scale; }
    CrossoverDisplay& getDisplay() noexcept { return frequencyDisplay; }
    LfoPage& getLfoPage() noexcept { return lfoPage; }
    MatrixPage& getMatrixPage() noexcept { return matrixPage; }
    int getNumStrips() const noexcept { return (int) strips.size(); }
    BandStrip* getStrip (int band) const
    {
        if (band == TriadProcessor::preBand) return preStrip.get();
        if (band == TriadProcessor::postBand) return postStrip.get();
        return band >= 0 && band < (int) strips.size() ? strips[(size_t) band].get() : nullptr;
    }
    // The PRE chain's strip stands left of the bands, and POST's right of them (0.31.0, his 986: "left and right of the bands"): always there, one scrolls to it, or presses Pre / Post (again: back to the bands).
    bool isPreShown() const { return isSeen (preStrip.get()); }     // most of it is in sight
    bool isPostShown() const { return isSeen (postStrip.get()); }
    bool isSeen (const BandStrip*) const;
    void showColumn (int column, bool glide = true);                // 0: Pre, 1: the first band ...: at the left edge
    void finishGlide() { if (glideTo >= 0.0) { viewport.setViewPosition (juce::roundToInt (glideTo), 0); glideTo = -1.0; } }   // (tests)
    void togglePre() { toggleChain (TriadProcessor::preBand); }
    void togglePost() { toggleChain (TriadProcessor::postBand); }
    void toggleChain (int band);
    void showChainMenu (int band, juce::Component& target, bool atMouse);
    juce::String getStatusText() const { return status.getText(); }
    void refreshNow() { timerCallback(); animate (lastFrame + 0.05); }
    // Every frame of the screen (up to 60 a second): meters, CPU, the LFO dots on the knobs.
    void animate (double frameTime);
    bool savePreset (const juce::String& name, const juce::String& place = {});   // place: a folder of one's own, "Drums/808s"
    void askWhereToSave (const juce::String& name);          // (721)
    void presetWish (const stitch::PresetWish&);             // what is asked for in the preset menu: a folder, another name, another place
    void askDelete (const juce::File& preset); juce::String deletePreset (const juce::File&);   // (0.30.0) into the Trash; gives back what went wrong
    std::function<bool (const juce::File&)> trashForTests;
    juce::String movePreset (const juce::File& what, const juce::File& folder);   // a preset or a folder; gives back what went wrong
    triad::stitch::NameSheet& getNameSheet() noexcept { return nameSheet; }
    bool isSomethingOpen() const;                           // a menu, a page or a text box of Triad's own: Escape is for that
    bool keyPressed (const juce::KeyPress&) override;
    bool loadPreset (const juce::File&);
    // The startup preset (settings): "" = Init, a preset name, or TriadSettings::currentSettings.
    void setStartupPreset (const juce::String& choice);
    bool useCurrentSettingsAtStartup();   // saves the current settings and opens new Triads with them
    bool saveChain (int band, const juce::String& name);
    // The back / forward arrows left of the gear.
    void undo();
    void redo();
    juce::Button& getUndoButton() noexcept { return undoButton; }
    triad::signs::HeaderMark& getMark() noexcept { return mark; }
    triad::signs::PageTab& getTabButton (int i) noexcept { return *tabButtons[(size_t) juce::jlimit (0, 2, i)]; }
    juce::Button& getRedoButton() noexcept { return redoButton; }
    juce::Viewport& getBandRow() noexcept { return viewport; } const BandScroll& getBandScroll() const noexcept { return bandScroll; }
    juce::Component& getPresetBar() noexcept { return *presetBar; }
    juce::Component& getPresetMenu() noexcept { return *presetMenu; }
    stitch::Hints& getHints() noexcept { return *hints; }
    // The presets there are, in the menu's order: every folder inside the presets folder, then one's own ("User").
    std::vector<stitch::PresetFolder> presetFolders();
    juce::String presetKey (int id) const;
    void presetPicked (int id);
    void showPresets() { showPresetMenu(); }
    juce::Array<juce::File> presetFiles() const;                // one's own
    bool loadFactoryPreset (int index);                          // one of Triad's (FactoryPresets)
    static constexpr int firstFactoryId = 1000000;               // their ids in the menu
    void stepPreset (int step);   // Prev and Next: the previous / next preset
    bool loadChain (int band, const juce::File&);
    // Plug-in search (0.14.0): the magnifying glass at the top of the effect menu, or typing while it is open (no Cmd+F:
    // Thomas, so it never clashes with Ableton's). Opens over the window, for `band` / `slot` (a slot past the last: a new
    // one); `typed` starts the search.
    void openPluginSearch (int band, int slot, const juce::String& typed = {});
    triad::search::Panel& getPluginSearch() noexcept { return pluginSearch; }
    // Every plug-in the effect menu offers (Triad Time built in first); `builtIns` gets how many are built in.
    std::shared_ptr<std::vector<EffectEntry>> effectList (int* builtIns = nullptr) const;
    void loadEntry (int band, int slot, const EffectEntry&);

private:
    class Content final : public juce::Component
    {
    public:
        explicit Content (TriadEditor& e) : owner (e) {}
        void paint (juce::Graphics& g) override { owner.paintContent (g); }
    private:
        TriadEditor& owner;
    };
    class PresetButton final : public juce::Button
    {
    public:
        PresetButton() : Button ("Presets") {}
        void paintButton (juce::Graphics&, bool over, bool down) override;
        juce::String presetName;
    };

    void paintContent (juce::Graphics&);
    void layoutContent();
    void timerCallback() override;
    double lastFrame = 0.0;
    juce::SharedResourcePointer<triad::ui::FramePacer> pacer;
    juce::VBlankAttachment frames { this, [this] (double t) { animate (t); } };
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void rebuildStrips();
    void bandsRecoloured();   // what is made with the bands' colours, once the mouse is let go
    void layoutStrips();
    void browse (int band, int slot);
    void showPresetMenu();
    void settingsChanged();
    void addPluginFolder();

    TriadProcessor& processor;
    // Sound Stitch's look, on before any part is made (parts such as the shape panel's search field read it as built).
    const bool stitchLook = [] { triad::stitch::enabled() = true; triad::stitch::applyPalette(); return true; }();
    TriadLook look;
    juce::SharedResourcePointer<PluginCatalog> catalog;
    juce::SharedResourcePointer<TriadSettings> settings;
    Content content { *this };
    triad::signs::HeaderMark mark { "Triad", juce::String (TRIAD_PRODUCT_NAME).fromLastOccurrenceOf (" ", false, false).toLowerCase() };   // (164)
    triad::signs::PageTab bandsTab { 0, "Bands" }, lfoTab { 1, "LFO" }, matrixTab { 2, "Matrix" };
    std::array<triad::signs::PageTab*, 3> tabButtons { &bandsTab, &lfoTab, &matrixTab };
    PresetButton presetButton;   // (not shown: Sound Stitch's preset bar instead)
    std::unique_ptr<juce::Component> presetBar, presetMenu;   // his picks 372 (Prev, Next) and 300 (folders beside the presets)
    std::unique_ptr<stitch::Hints> hints;                     // 304: only the word
    juce::String shownPreset;
    int lastFactory = -1;                                     // which of Triad's own is loaded
    juce::File lastPreset;                                    // (two folders may hold presets of the same name)
    int presetIndex() const;                                  // the shown preset in the menu's order, from 1; 0: none of them (Init)
    int presetScan = 0;
    std::unique_ptr<juce::Button> gearOwner { stitch::makeSignButton (stitch::SignButton::gear, "Settings") }, saveOwner { stitch::makeSignButton (stitch::SignButton::save, "Save preset") };
    juce::Button& gearButton { *gearOwner }; UpdateDot updateDot;   // (0.27.0: there is a newer Triad, or new presets)
    std::unique_ptr<juce::Button> undoOwner { stitch::makeUndo (false) }, redoOwner { stitch::makeUndo (true) };   // his pick 350
    juce::Button &undoButton { *undoOwner }, &redoButton { *redoOwner };
    juce::Button& saveButton { *saveOwner };
    triad::mutate::Icon mutateIcon; triad::mutate::Lights mutateLights; triad::mutate::Note mutateNote; std::weak_ptr<triad::mutate::Menu> mutateMenu; juce::File originalFile; int originalFactory = -1;   // where the preset came from that the mutations are made of
    void lightUp (const std::vector<std::pair<int, int>>& touched);
    juce::Component bandsPage;
    CrossoverDisplay frequencyDisplay;
    juce::Component stripHolder;
    BandScroll bandScroll;   // (before the viewport: its bar is drawn with it)
    juce::Viewport viewport;
    std::vector<std::unique_ptr<BandStrip>> strips;
    std::unique_ptr<BandStrip> preStrip, postStrip;
    std::map<std::pair<int, int>, double> mixesBefore;   // where the faders stood when Mutate was pressed
    double glideTo = -1.0, glideAt = 0.0; int glideSet = -1, placedAt = 0; bool placed = false;   // the row of bands on its way to Pre, Post or the bands; placedAt: a column's width and gap when it was last laid out
    int stripOrigin() const;   // where the band strips start (after the PRE strip, when it is shown)
    void updateChains();
    LfoPage lfoPage;
    MatrixPage matrixPage;
    juce::Label status;
    NamePrompt prompt; triad::stitch::NameSheet nameSheet; juce::String savedIn;   // savedIn: the folder the last one was saved in
    void presetMoved (const juce::File& from, const juce::File& to);
    SettingsPanel settingsPanel;
    TriadSettings::TimeStart startGrid;
    std::array<juce::Colour, 10> drawnBands = triad::ui::bandPalette();   // the bands' colours the LFO page was made with
    triad::search::Panel pluginSearch;
    std::unique_ptr<juce::FileChooser> chooser;
    Tab tab = Tab::bands;
    double scale = 1.0;
    int builtCount = -1;
    struct Drag { int band = -1; float startMouse = 0.0f; int startX = 0; bool active = false; int target = -1; } drag;
    void themeChanged();
    triad::ui::ThemeWatcher themeWatcher { [this] { themeChanged(); } };   // last: the window is built when it first calls
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TriadEditor)
};
