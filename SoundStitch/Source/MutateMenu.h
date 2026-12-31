#pragma once
#include "Ui.h"
#include "Mutation.h"
#include "MutateLights.h"
#include <functional>
// V19 (30 Dec, 07:23; Triad's Source/MutateMenu.h, mock-up 955): MUTATE's own parts of the window: the helix left of Save with the arrow beside it, the note under it, its menu, and the lights over what changed
namespace ss::mutate
{
using ss::ui::Fader;
double& clockForTests();   // 0 or more: the time stands there (pictures and films)
class Icon final : public juce::Component
{
public:
    Icon();
    std::function<void()> onMutate, onMenu;
    void hit();                                                 // it turns on: a mutation has been made
    void setOpen (bool o) { isOpen = o; }                       // its menu is open: the arrow points up
    juce::Button& getButton() noexcept { return click; } juce::Button& getArrow() noexcept { return arrow; }
    juce::Point<float> centre() const { return { 39.0f, 20.0f }; }
    static constexpr int wide = 60, high = 40;
    void paint (juce::Graphics&) override; void step();
private:
    struct Zone final : juce::Button { Zone (const juce::String& n) : juce::Button (n) {} std::function<void()> right; void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (right) right(); return; } juce::Button::mouseDown (e); } void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) juce::Button::mouseUp (e); } void paintButton (juce::Graphics&, bool, bool) override {} };
    Zone click { "Mutate preset" }, arrow { "Mutate options" }; double now = 0, came = -9, went = -9, struck = -99, last = 0; float over = 0, onArrow = 0, turned = 0; bool isOpen = false, inside = false; juce::VBlankAttachment frames { this, [this] (double) { step(); } };
};
class Note final : public juce::Component                       // under the icon after a mutation: its name, where it is saved, and the way back
{
public:
    Note();
    std::function<void()> onBack;
    void show (const juce::String& name, const juce::String& line, const juce::String& original); void leave() { leaving = true; }
    bool isShown() const noexcept { return isVisible() && ! leaving; } juce::String getName() const { return name; } juce::String getLine() const { return line; }
    juce::Rectangle<float> backArea() const { return { 10.0f + pad, 52.0f + pad, (float) getWidth() - 20.0f - 2 * pad, 25.0f }; }
    static constexpr int pad = 26, high = 84; int wide() const; void step();
    void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; bool hitTest (int, int) override;
private:
    juce::String name, line, original; double last = 0, rest = 0; float in = 0, back = 0; bool leaving = false, onBackNow = false, inside = false; juce::VBlankAttachment frames { this, [this] (double) { step(); } };
};
class Lights final : public juce::Component                     // over the window: only over what changed, and on their way there
{
public:
    Lights() { setInterceptsMouseClicks (false, false); setPaintingIsUnclipped (true); setAccessible (false); }
    void start (Scene, int light, std::function<juce::Image (juce::Rectangle<float>)> letters); void stop() { if (light != noLight) { light = noLight; repaint(); } }
    bool isRunning() const noexcept { return light != noLight; } const Scene& getScene() const noexcept { return scene; } int getLight() const noexcept { return light; }
    void paint (juce::Graphics&) override; void step();
private:
    Scene scene; int light = noLight; double now = 0, began = -1, ends = 0; bool read = false; std::function<juce::Image (juce::Rectangle<float>)> letters; juce::Rectangle<int> way, strips; juce::VBlankAttachment frames { this, [this] (double) { step(); } };
};
class Menu final : public juce::Component
{
public:
    struct Doors { std::function<void()> mutate, back; std::function<juce::String()> original; std::function<bool()> blended; std::function<bool (int side)> stays; std::function<void (const mutation::Choice&)> keep; };   // original: the preset the mutations are made from ("": none yet). stays: this sound is one of the user's files, and those are never replaced unless the switch is on
    explicit Menu (Doors); ~Menu() override;
    void open (const mutation::Choice&); void close(); bool isOpen() const { return isVisible() && ! closing; }
    void mutated (const juce::String& name, const juce::String& where); void wentBack() { backAt = now; }
    const mutation::Choice& getChoice() const noexcept { return choice; } Fader& getSlider (int i) noexcept { return i == 0 ? amount : harsh; }
    juce::Rectangle<float> spot (const juce::String& id) const;  // "chip:0", "on:0", "bring:0", "own", "picture", "corner", "back"
    bool press (const juce::String& id); juce::String line() const; void hold (double t) { held = t; }
    static constexpr int wide = 634, high = 498, left = 256, side = 44, above = 30;   // side, above: the room round it for its frame and its shadow
    void step(); void paint (juce::Graphics&) override; bool hitTest (int, int) override; bool keyPressed (const juce::KeyPress&) override; void resized() override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    std::function<void()> onClose; juce::Component* icon = nullptr;   // a click there is its own business
private:
    using R = juce::Rectangle<float>; using P = juce::Point<float>;
    struct Fade { int now = -1, was = -1; double since = -9; void set (int k, double t) { if (k == now) return; was = now; now = k; since = t; } float in (double) const; float out (double) const; };
    struct Beside final : juce::MouseListener { Menu& m; explicit Beside (Menu& x) : m (x) {} void mouseDown (const juce::MouseEvent&) override; } beside { *this };
    void keep(); bool brings (int side) const { return choice.brings (side) && ! (doors.stays && doors.stays (side)); } juce::String over (P) const; P mouseIn (const juce::MouseEvent& e) const { return e.getEventRelativeTo (const_cast<Menu*> (this)).position - P ((float) side, (float) above); }
    Doors doors; mutation::Choice choice; Fader amount { "Amount", [] (double v) { return juce::String (juce::roundToInt (v)) + "%"; } }, harsh { "Soft to Harsh", [] (double v) { return juce::String (juce::roundToInt (v)) + "%"; } };
    double now = 0, began = -1, last = 0, held = -1, lastHit = -99, backAt = -99; std::vector<double> hits; P mouse { -900, -900 }; juce::String pressed, saved, where, original, lineNow, lineWas; std::array<float, 2> light {}, bringLit {}, bringOver {}; std::array<float, 3> chip {}, lit {}, onLit {}, onOver {}; float picture = 0, atCorner = 0, atBack = 0, isMutated = 0, ownLit = 0, ownOver = 0, soundsLit = 1, shown = 0; bool closing = false; Fade level[2], caption, says; juce::VBlankAttachment frames { this, [this] (double) { step(); } };
};
}
