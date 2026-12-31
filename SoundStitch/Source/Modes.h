#pragma once
#include "Ui.h"
#include <functional>
// V17 (his picks of 28 Dec): the modes of an effect on the top line over its picture (1510), all of them with small moving pictures (1514), the corner box round what is chosen
// (1524 and on), and the three sounds' signs beside their titles (1538)
namespace ss::ui
{
inline bool wasClick (const juce::MouseEvent& e) { return e.getDistanceFromDragStart() < 6; }   // however long it was held (JUCE's mouseWasClicked() forgets a click that took longer than 0.3 seconds)
bool framesOn(); void setFrames (bool);   // V17.0.1: Settings, "Frame around selection"
void drawCorners (juce::Graphics&, juce::Rectangle<float>, juce::Colour, float length = 9.0f, float thickness = 2.0f);   // four corners round what is chosen
// V17.0.1 (from Triad): the frame round a word, 10 px beside it and 1.5 letters high; up: 0..1, it comes in while the word grows
void drawWordFrame (juce::Graphics&, juce::Rectangle<float> word, float letter, juce::Colour, float up = 1.0f);
juce::Rectangle<float> cornersFor (float textWidth, float textHeight, juce::Point<float> centre);                            // the box round a word of this size

// 0 the kick, 1 a small piece that grows out of silence into the body, 2 both together. 46 x 25 (times k); t: seconds, a light runs through
void drawSoundSign (juce::Graphics&, juce::Point<float> centre, float k, int which, juce::Colour, double t);
class SoundSign final : public juce::Component, private juce::Timer
{
public:
    explicit SoundSign (int w) : which (w) { setInterceptsMouseClicks (false, false); }
    ~SoundSign() override { stopTimer(); }
    juce::Colour colour; void setWhich (int w) { if (which != w) { which = w; repaint(); } } int whichForTests() const { return which; }
    void paint (juce::Graphics&) override;
    void visibilityChanged() override { check(); } void parentHierarchyChanged() override { check(); }
private:
    void check() { if (isShowing()) startTimerHz (24); else stopTimer(); }
    void timerCallback() override { if (isShowing()) repaint(); else stopTimer(); }
    int which;
};

// one mode as a small moving picture (t: seconds; it pretends a hit every 0.6 s). "" + false: this effect has none
bool hasModePictures (const juce::String& type);
void drawModePicture (juce::Graphics&, juce::Rectangle<float>, const juce::String& type, int mode, juce::Colour, double t);

// a cross that closes a small window
class CrossButton final : public juce::Button
{
public:
    CrossButton() : juce::Button ("Close") { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

// The names on one line, the chosen one large, the ones beside it small; they turn from one to the next. The arrows, the names beside it and the wheel turn it, a click on the chosen one shows them all
class ModeLine final : public juce::Component, private juce::Timer
{
public:
    ModeLine();
    ~ModeLine() override { stopTimer(); }
    std::function<void (int)> onChoose; std::function<void()> onAll;
    juce::Colour colour { juce::Colours::white };
    void set (const juce::StringArray& names, int chosen);
    void setSizes (float chosenOne, float longOne, float beside, bool fine) { large = chosenOne; lower = longOne; little = beside; slim = fine; repaint(); }   // how large the chosen name is, where it is long, and those beside it; fine: small arrows, the names nearer
    void setInstead (const juce::String& s) { if (instead != s) { instead = s; repaint(); } }   // stands in the middle for the chosen one ("Each its own"); the arrows go on from the chosen one
    int chosen() const { return turned (target); }
    const juce::StringArray& all() const { return names; }
    void turn (int way);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void settleForTests() { at = target = turned (target); stopTimer(); repaint(); }
    juce::Point<float> spotForTests (int what) const;       // -1, 1: the arrows, 0: the chosen name, 2, -2: the names beside it
private:
    int turned (double) const; double nearest (double) const; float big (int) const; float step() const; int under (juce::Point<float>) const; void wake(); void timerCallback() override;
    juce::StringArray names; double at = 0, target = 0, last = 0; int over = -1; float rolled = 0, large = 25.0f, lower = 20.0f, little = 15.0f; bool slim = false; juce::String instead; const juce::String& nameOf (int i) const { return instead.isNotEmpty() && i == turned (target) ? instead : names.getReference (i); }
};

// All modes of an effect over the page, each with its moving picture. The Filter's many types: in groups, on top
class ModeSheet final : public juce::Component, private juce::Timer
{
public:
    struct Item { juce::String name; int mode = 0; };
    struct Group { juce::String name; std::vector<Item> items; };
    ModeSheet();
    ~ModeSheet() override;
    void open (const juce::String& type, std::vector<Group>, int chosenMode, juce::Colour, juce::Rectangle<float> line);   // line: where the name that was clicked stands
    void close();
    bool isOpen() const { return isVisible() && ! closing; }
    std::function<void (int mode)> onPick; std::function<void()> onGone;
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; bool keyPressed (const juce::KeyPress&) override;
    juce::Rectangle<float> box() const, cell (int) const, groupAt (int) const; int numItems() const; int shownGroup() const { return group; }
    int modeForTests (int i) const { return groups[(size_t) group].items[(size_t) i].mode; }
    juce::String nameForTests (int i) const { return groups[(size_t) group].items[(size_t) i].name; }
    void settleForTests();
    double longestForTests() const { return longest; }       // ms, the longest the window was held up by one frame of them
    int madeForTests() const;                                // how many small pictures were made since it opened
private:
    struct Grid { int cols; float cw, ch, pw, ph, fs; }; Grid grid() const;
    void timerCallback() override; void tell(); int itemAt (juce::Point<float>) const; int groupUnder (juce::Point<float>) const; void show (int g);
    juce::String type; std::vector<Group> groups; int group = 0, chosen = 0, over = -1, overGroup = -1; juce::Colour colour; juce::Rectangle<float> line;
    struct Painters; std::unique_ptr<Painters> painters;     // V17.0.1: they make the pictures beside the message thread, several at once
    std::vector<juce::Image> pictures; std::vector<float> glow; double t = 0, gone = 0, last = 0, longest = 0; float sharp = 2.0f; bool closing = false;
};

// What can be done with an effect (1604): one row of signs with their words, over the row that was clicked. Replace goes on to every effect with its sign (1606), Copy to to the other sounds.
// It is made from the right-click menu's own items, so what can be chosen and what cannot is written in one place (ChainView::menuFor)
enum RowSign { signReplace, signDuplicate, signCopy, signPaste, signUp, signDown, signRemove, signReset, signCopyTo };
void drawRowSign (juce::Graphics&, int which, juce::Point<float> centre, float k, juce::Colour ink, juce::Colour part);
void drawRings (juce::Graphics&, juce::Point<float> centre, bool mono, float apart, juce::Colour);        // 1601: Stereo two rings, Mono one
class RowMenu final : public juce::Component, private juce::Timer
{
public:
    struct Item { int id = 0, sign = 0; juce::String word, full; bool on = true; juce::Colour colour; std::vector<Item> more; juce::String of; int side = 0, line = 0, place = 0, bands = 0; };   // V20, Copy to: of: the splitter it is a band of ("": a sound), side: whose; line and place: where it stands
    RowMenu() { setWantsKeyboardFocus (true); }
    ~RowMenu() override { stopTimer(); }
    static std::vector<Item> from (const juce::PopupMenu&);
    void open (std::vector<Item>, juce::Point<float> mouse, juce::Colour, std::function<void (int id)>);   // mouse: in the parent's coordinates
    void close(); bool isOpen() const { return isVisible() && ! closing; }
    void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; bool keyPressed (const juce::KeyPress&) override;
    const std::vector<Item>& shown() const { return items; } juce::Rectangle<float> box() const, cell (int) const; int level() const { return depth; }   // 0 the row, 1 every effect, 2 the other sounds
    void settleForTests() { t = turned = 1; repaint(); }
private:
    void timerCallback() override; int itemAt (juce::Point<float>) const; void go (std::vector<Item>, int level);
    std::vector<Item> items; std::vector<float> glow; juce::Point<float> at; juce::Colour colour; std::function<void (int)> onPick; int depth = 0, over = -1; double t = 0, gone = 0, turned = 1, last = 0; bool closing = false;
};

// V17.0.1: the Convolve's spaces, in the same black panel as an effect's types: every space with its own small waveform (its real sound, as long as it goes on), under them Load your own and My folder. It stays
// open, so one goes from one to the next; Escape, a click beside it or on the name closes it. Made from SpaceBox's menu, so what is in it is written in one place
class SpaceMenu final : public juce::Component, private juce::Timer
{
public:
    struct Item { int id = 0; juce::String word; bool chosen = false, enabled = true; std::vector<Item> more; };
    SpaceMenu() { setWantsKeyboardFocus (true); setVisible (false); }
    ~SpaceMenu() override { stopTimer(); }
    static std::vector<Item> from (const juce::PopupMenu&);
    std::function<std::vector<Item>()> fill; std::function<void (int id)> onPick; std::function<std::vector<float> (int id)> curve; std::function<float (int id)> length;   // curve: its outline, 0..1 (empty: not there yet); length: seconds
    void open (juce::Rectangle<float> line, juce::Colour, bool inFolder = false); void close(); void refresh(); bool isOpen() const { return isVisible() && ! closing; }
    void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; bool keyPressed (const juce::KeyPress&) override;
    juce::Rectangle<float> box() const, cell (int) const, foot (int) const, back() const; int level() const { return (int) path.size(); } const std::vector<Item>& cells() const { return shown; } const std::vector<Item>& feet() const { return under; }
    void settleForTests() { t = 1; repaint(); }
    int look = 0;                                                    // (0: waveforms over the names; the other two are mock-ups)
private:
    void timerCallback() override; void go(); int itemAt (juce::Point<float>) const; int columns() const, rowsShown() const, rows() const; float cw() const, ch() const;   // itemAt: cells, 1000 + the feet, 2000 back; -1 beside, -2 nothing
    std::vector<Item> all, shown, under; std::vector<juce::String> path; juce::Rectangle<float> line; juce::Colour colour; std::vector<float> glow, footGlow; int over = -1, overWas = -1; double t = 0, gone = 0, last = 0, clock = 0, overSince = 0; float scroll = 0, scrollTo = 0, backGlow = 0; bool closing = false;
};
}
