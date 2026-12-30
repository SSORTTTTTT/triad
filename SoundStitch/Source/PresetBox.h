#pragma once
#include "Ui.h"
#include <functional>
// V17 (1522, 719 to 721): the presets: a search on top, the folders on the left (one's own with folders inside folders), what is in the chosen one beside them with a heart and the signs of its effects, and every
// effect at the foot, to see only the presets that have it. One's own presets are real files in real folders: they can be named and moved here, and thrown away after a question (into the Trash)
namespace ss::ui
{
void drawHeart (juce::Graphics&, juce::Point<float> centre, float size, bool on, juce::Colour ink);
void drawFolder (juce::Graphics&, juce::Point<float> centre, juce::Colour ink, juce::Colour plus = {});   // plus: a new one
void drawPencil (juce::Graphics&, juce::Point<float> centre, float size, juce::Colour);

class PresetBox final : public juce::Component, private juce::Timer
{
public:
    struct Item { juce::String name; std::vector<juce::String> effects; int id = 0; juce::File file; juce::String key; bool heart = false, files = false; };   // files: its sounds are in it (V18). file: one of one's own. key: what a heart is kept under
    struct Folder { juce::String name; std::vector<Item> items; int deep = 0; bool own = false, folded = false; juce::File dir; bool mutated = false; };              // mutated (V19): what MUTATE made, a folder for each day. In the order they stand; one inside another comes after it, one deeper
    PresetBox();
    ~PresetBox() override;
    void open (std::vector<Folder>, const juce::String& current);   // it covers the page below the top bar and dims it
    void refill (std::vector<Folder>, const juce::File& goTo = {});  // something was named, moved or made: the same place, or this folder
    void close();
    void setCurrent (const juce::String&);                          // the one that is chosen now; it rolls into view (Prev and Next go on while the box is open)
    bool isOpen() const { return isVisible() && ! closing; } bool keyPressed (const juce::KeyPress&) override;   // Escape closes it
    std::function<void (int id)> onPick;                            // V17.0.1: it stays open, so one goes from preset to preset; a click on the name on top, beside it or Escape closes it. An item's id; 1: Init, 2: show my folder, 3: reset everything
    std::function<void (const juce::String& key, bool)> onHeart;
    std::function<void (const juce::File& dir, bool folded)> onFold;
    std::function<void (const juce::File& in)> onNewFolder;
    std::function<void (const juce::File& what, const juce::File& into)> onDrop;   // dragged onto one of one's folders
    std::function<void (const juce::File& what)> onName;            // its pencil, or the right mouse button: another name, another folder
    juce::Component* bar = nullptr;                                 // the top bar's name: a click there is its own business
    juce::Component* above = nullptr;                               // the naming page: while it is there, clicks are its
    void paint (juce::Graphics&) override; void paintOverChildren (juce::Graphics&) override; void resized() override;
    void mouseMove (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void pressed (const juce::MouseEvent&);                         // every press in the window: one beside the box closes it
    bool step (double seconds);                                     // one frame; false: at rest
    // where things are
    juce::Rectangle<float> box() const;
    juce::Point<float> folderAt (int) const, foldAt (int) const, itemAt (int) const, heartAt (int) const, pencilAt (int item) const, effectAt (int) const;   // folder -1: All
    juce::Rectangle<float> favoritesAt() const, newFolderAt() const, clearAt() const, wordAt (int) const, footWordAt (int) const;
    bool any = false; void setAny (bool); std::function<void (bool)> onAny;   // the icons at the foot: false "Presets only with" (all of the chosen ones), true "Presets with" (at least one of them)
    // V18 (30 Dec, 03:43): whose presets: 0 everything, 1 the ones that come with it, 2 one's own, 3 (V19) the mutations, once there is one; and of one's own: 0 all, 1 with files, 2 without
    int whose = 0, kind = 0; void setWhose (int), setKind (int); std::function<void (int)> onWhose; juce::Rectangle<float> whoseAt (int) const, kindAt (int) const;
    int shownFolder() const { return chosen; }                      // -1: All
    juce::Point<float> wordForTests (int i) const { return wordAt (i).getCentre(); }   // Init, Reset everything, Close
    juce::StringArray names() const; const Item& itemForTests (int i) const { return at (list[(size_t) i]); } int numItems() const { return (int) list.size(); } int numFolders() const { return (int) folders.size(); } const Folder& folder (int i) const { return folders[(size_t) i]; }
    void choose (int folder); void setFolded (int folder, bool); void setQuery (const juce::String&); void setWith (const juce::StringArray&); void setHearts (bool);
    static const juce::StringArray& everyEffect();
private:
    struct Row { int folder, item; };
    struct Spot { int folder = -2, item = -1, effect = -1, foot = -1; bool search = false, heart = false, fold = false, pencil = false; bool operator== (const Spot& o) const { return folder == o.folder && item == o.item && effect == o.effect && foot == o.foot && heart == o.heart && fold == o.fold && pencil == o.pencil; } bool any() const { return folder >= -1 || item >= 0 || effect >= 0 || foot >= 0; } };
    // apart from the box itself: a component that also listens to the whole window hears its own clicks twice (Triad v27's hearts went on and off again)
    struct Beside final : juce::MouseListener { PresetBox& b; explicit Beside (PresetBox& x) : b (x) {} void mouseDown (const juce::MouseEvent& e) override { b.pressed (e); } } beside { *this };
    Spot spotAt (juce::Point<float>) const; void timerCallback() override; void run(); void sift (bool softly); void pick (int id);
    bool fits (const Folder&, const Item&) const, inside (int folder, int of) const, hasFolders (int) const; int count (int folder) const, parentOf (int) const, total (int whose) const; bool own (int folder) const { return folder >= 0 && folders[(size_t) folder].own && ! folders[(size_t) folder].mutated; } juce::String pathOf (int folder, int from) const;
    float standing (int folder) const, rowY (int folder) const, leftHigh() const, listBottom() const; double most() const, mostLeft() const; const Item& at (const Row& r) const { return folders[(size_t) r.folder].items[(size_t) r.item]; } bool mine() const { return whose >= 2 || (chosen >= 0 && folders[(size_t) chosen].own); } std::vector<Folder> everything; std::vector<Folder> theirs() const; void settle (const juce::String& now);
    juce::TextEditor typed; std::vector<Folder> folders; std::vector<Row> list, old; juce::StringArray with; juce::String current, query; Spot over; juce::Point<float> was; juce::Rectangle<float> frame;
    int chosen = -1, waiting = -2, oldChosen = -1; double t = 0, sw = 1, gone = 0, held = 0, last = 0, scroll = 0, scrollTo = 0, oldScroll = 0, left = 0, leftTo = 0; bool closing = false, hearts = false; juce::File carried; juce::String carriedName; bool carrying = false, carriesFolder = false; juce::Point<float> hand; int goal = -1; double goalSince = 0; int dropAt (juce::Point<float>) const;   // what is being dragged, and the folder under it
    struct Picked { double row = -1; float width = 0; int count = 0, folder = -2; } picked; float roomFor (int) const, nameWidth (int) const; double clock = 0, overSince = 0; int overWas = -1, folderWas = -9;   // V17.0.1
    std::vector<float> glow, openness, signs, litItems, foot = std::vector<float> (15, 0.0f);
};

// V17 (720, 721): the name of a preset or of a folder, written as "Name this sound" is, and under it the folder it goes into
class PresetNamer final : public juce::Component, private juce::Timer
{
public:
    struct Place { juce::String name; juce::File dir; int deep = 0; };
    struct Job { juce::String title, empty, text, go, note; std::vector<Place> places; juce::File in; std::function<juce::File (const juce::String& name, const juce::File& in)> newFolder; std::function<std::vector<Place>()> again;   // V17.0.1 (Triad's 752): "Add folder" under the folders: it makes one and says where it is ({}: it could not); again: the folders after that
       std::function<juce::String (const juce::String& name, const juce::File& in)> check; std::function<void (const juce::String& name, const juce::File& in)> done; juce::String more; std::function<void (const juce::String& name, const juce::File& in)> doMore; juce::String also; std::function<void()> doAlso;   // also (V19): "Show in its folder"
          // V18 (30 Dec, 03:43): `more` is only for "Delete". What a preset holds is a question of its own, with two answers and a line that says what the chosen one means: one word that saves, never two
       juce::String eitherName; juce::StringArray either, eitherSays; int pick = 0; std::function<void (int)> onPick; bool ask = false; };   // ask: a plain question: the name stands there, nothing is typed and no folder is chosen   // more: a third word beside `go`, and what it does (V18: "Save preset with files included"). check: what the word says instead of `go` ("Replace": then `note` stands over it); "!" in front: it can't be done, and why
    PresetNamer();
    ~PresetNamer() override { stopTimer(); }
    void open (Job); void close(); bool isOpen() const { return isVisible() && ! closing; }
    void paint (juce::Graphics&) override; void resized() override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; bool keyPressed (const juce::KeyPress&) override;
    juce::Rectangle<float> spot (int what) const;                    // 0 Cancel, 1 the word that does it, 2 the folder, 3 Add folder, 4 the third word, 5 and 6 the two answers, 7 the fourth word, 10 and on: the folders to choose from
    juce::Rectangle<float> panel() const; bool adds() const { return job.newFolder != nullptr; }
    juce::TextEditor& textForTests() { return typed; } juce::File placeForTests() const { return job.in; } bool listForTests() const { return listing; } void settleForTests(); juce::String wordForTests() const { return word; } int pickForTests() const { return job.either.isEmpty() ? -1 : job.pick; } juce::String titleForTests() const { return job.title; }
private:
    void timerCallback() override; int under (juce::Point<float>) const; void look(); void go (bool more = false); float below() const { return job.either.isEmpty() ? 0.0f : 76.0f; } juce::String placeName() const; static constexpr float rowH = 28.0f; int shown() const { return juce::jmin (11, (int) job.places.size()); } void addFolder(); void back (const juce::File& chosen); void turnTo (Job, bool fresh);
    std::unique_ptr<Job> waiting;                                    // the page that asked for a new folder: it comes back afterwards
    Job job; juce::TextEditor typed; juce::String word; bool can = false, listing = false, closing = false; int over = -1, first = 0; double t = 0, gone = 0, last = 0, listed = 0; float rolled = 0;
};
}
