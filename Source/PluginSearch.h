#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginCatalog.h"
#include "UiCommon.h"
#include "Look.h"
#include "Settings.h"
#include "Stitch/StitchWidgets.h"

// The plug-ins (0.26.0, Thomas's pick 48: "when you hit the plus button, it just automatically goes to that search function"): the + of a band lays
// this over Triad's window. Large thin letters to type into, the folders at the left (the chosen one bulges out), the plug-ins at the right.
// Typing searches all of them; Up / Down, Return or a click loads, Tab goes to the next folder, Esc closes. No Cmd+F (it would clash with Ableton's).
namespace triad::search
{
// The plug-ins matching `query`, best first: the name itself, names starting with it, a word of the name starting with
// it, names containing it (spaces and dashes ignored: "proq3" finds "Pro-Q 3"), then the maker. Several words: each
// must match the name or the maker. Ties: favourites, then A to Z, VST3 before AU. Plug-ins that crashed Triad's
// scanner are left out. An empty query lists every plug-in (favourites first, then A to Z).
std::vector<int> match (const std::vector<EffectEntry>&, const juce::String& query, const std::function<bool (const EffectEntry&)>& isFavourite = {});

void drawMagnifier (juce::Graphics&, juce::Rectangle<float> area, juce::Colour);

// The folders, the plug-ins of the one chosen, and what one types.
class Panel final : public juce::Component, private juce::ListBoxModel, private juce::KeyListener
{
public:
    Panel();
    ~Panel() override;
    // What only the window it lies over can do (each may be missing).
    struct Window
    {
        std::function<juce::String (const EffectEntry&)> typeOf;       // DELAY, REVERB ... (triad::effectTypes())
        std::function<void()> lookForNew, rescan, browse, addEmptySlot;
        std::function<juce::String()> progress;                         // looking for plug-ins: how far; empty: not looking
        std::function<std::shared_ptr<std::vector<EffectEntry>>()> entriesNow;   // the list again, once the looking is done
    } window;
    juce::Colour tint { juce::Colours::white };                         // the band's
    // Opens over its parent: `target` names where the effect goes ("Band 2"); `choose` gets the chosen entry's index in `entries`.
    // The heart on each row (0.15.0) marks a favourite through `setFavourite`.
    void open (std::shared_ptr<std::vector<EffectEntry>> entries, const juce::String& target, const juce::String& initialText,
               std::function<bool (const EffectEntry&)> isFavourite, std::function<void (int)> choose,
               std::function<void (const EffectEntry&, bool)> setFavourite = {});
    void toggleFavourite (int row);                 // the heart on a row of getResults()
    void setFavouritesOnly (bool);                  // the folder Favorites, or Everything
    bool isFavouritesOnly() const { return folderName() == "Favorites"; }
    bool isFavouriteRow (int row) const;
    void close();
    void setQuery (const juce::String&);            // as if typed
    juce::String getQuery() const { return box.getText(); }
    const std::vector<int>& getResults() const noexcept { return results; }
    const EffectEntry* getEntry (int index) const { return list != nullptr && index >= 0 && index < (int) list->size() ? &(*list)[(size_t) index] : nullptr; }   // (what `choose` got)
    int getSelectedResult() const;                  // a row of getResults(), -1 for none
    void selectResult (int row);
    bool chooseSelected();                          // Return: loads the selected plug-in; false if there is none
    bool handleKey (const juce::KeyPress& k) { return keyPressed (k, &box); }   // Up / Down / Page Up / Page Down / Tab
    juce::TextEditor& getTextBox() noexcept { return box; }
    juce::StringArray getFolders() const;
    bool openFolder (const juce::String& name);
    juce::String folderName() const;
    juce::Rectangle<int> rowArea (int result) const;                    // where a plug-in's row is (films, tests)
    juce::Rectangle<float> spot (const juce::String& word) const;       // a word at the foot: "A to Z", "Look for new" ...
    bool press (const juce::String& word);
    triad::stitch::GrowList& getSide() noexcept { return side; }
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;   // "Search", until something is typed
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;                  // outside the box: close
private:
    struct Line { juce::String heading; int result = -1; };              // a quiet word over a group, or a plug-in
    struct Word { juce::String text; juce::Rectangle<float> area; bool chosen, right; std::function<void()> click; };
    int getNumRows() override { return (int) lines.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void selectedRowsChanged (int row) override;
    void returnKeyPressed (int) override { chooseSelected(); }
    juce::MouseCursor getMouseCursorForRow (int) override { return juce::MouseCursor::PointingHandCursor; }
    bool keyPressed (const juce::KeyPress&, juce::Component*) override;
    void makeFolders(), findTypes();
    void update (bool keepPlace = false);
    void layoutWords();
    void moreMenu();
    bool isFavourite (int entry) const { return favourite != nullptr && list != nullptr && favourite ((*list)[(size_t) entry]); }
    juce::Rectangle<int> frame() const;
    static constexpr int heartColumn = 30;   // the heart, at the right of each row
    juce::SharedResourcePointer<TriadSettings> settings;
    std::shared_ptr<std::vector<EffectEntry>> list;
    std::vector<juce::String> types;         // each plug-in's, as the folders are called
    std::function<bool (const EffectEntry&)> favourite;
    std::function<void (const EffectEntry&, bool)> markFavourite;
    std::function<void (int)> onChoose;
    std::vector<int> results;
    std::vector<Line> lines;
    std::vector<Word> words;
    juce::String targetText, progressShown; bool icons = false;   // icons (0.31.0): some of Triad's own are in this folder
    int folder = 0, before = 0, lastResult = -1; bool filling = false;
    juce::TextEditor box;
    juce::ListBox rows { "Plug-ins", this };
    triad::stitch::GrowList side;
    triad::stitch::LitWords lights { *this, 1 };
    std::unique_ptr<juce::Button> fileSign { stitch::makeSignButton (stitch::SignButton::load, "Choose a plug-in file") };
    struct Watch final : juce::Timer { Panel& p; explicit Watch (Panel& x) : p (x) {} void timerCallback() override; } watch { *this };   // the looking's progress
};
}
