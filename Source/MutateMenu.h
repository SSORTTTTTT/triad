#pragma once
#include "PluginProcessor.h"
#include "InkMenu.h"
#include "Mutation.h"
#include "MutateLights.h"
#include "Settings.h"
#include "Stitch/StitchWidgets.h"

// MUTATE's own parts of the window (0.29.0; Thomas's picks 770, 836, 844, 853, 856, 861, 862, 868, 893 and 894 of 29 December 2026): the icon in the top bar with the arrow beside it, the note under it, its menu, the panel the lights are chosen in, and the lights themselves.
namespace triad::mutate
{
// The helix: a click mutates; with the mouse on it there is a frame with an arrow at its left, which opens the menu (a right-click does too).
class Icon final : public juce::Component
{
public:
    Icon();
    std::function<void()> onMutate, onMenu;
    void hit();                                                 // it turns on: a mutation has been made
    void setOpen (bool);                                        // its menu is open: the arrow points up
    void setQuiet (bool);                                       // no word under it: the note stands there
    juce::Button& getButton() noexcept { return click; }
    juce::Button& getArrow() noexcept { return arrow; }
    juce::Point<float> centre() const { return { 39.0f, 20.0f }; }
    static constexpr int wide = 60, high = 40;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct Zone final : juce::Button { Zone (const juce::String& n) : juce::Button (n) {} std::function<void()> right; void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (right) right(); return; } juce::Button::mouseDown (e); } void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) juce::Button::mouseUp (e); } void paintButton (juce::Graphics&, bool, bool) override {} };
    void step (double);
    Zone click { "Mutate preset" }, arrow { "Mutate options" }; double now = 0, came = -9, went = -9, struck = -99, last = 0; float over = 0, onArrow = 0, turned = 0; bool isOpen = false, inside = false, quiet = false; juce::VBlankAttachment frames { this, [this] (double t) { step (t); } };
};
// Under the icon after a mutation: its name, where it is saved, and the way back.
class Note final : public juce::Component
{
public:
    Note();
    std::function<void()> onBack; std::function<void (bool)> onShown;   // onShown: it is there, it is gone
    void show (const juce::String& name, const juce::String& line, const juce::String& original);
    void leave();
    bool isShown() const noexcept { return isVisible() && ! leaving; }
    juce::String getName() const { return name; }
    juce::String getLine() const { return line; }
    juce::Rectangle<float> backArea() const { return { 10.0f + pad, 52.0f + pad, (float) getWidth() - 20.0f - 2 * pad, 25.0f }; }
    static constexpr int pad = 26, high = 84; int wide() const;
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; bool hitTest (int, int) override;
private:
    void step (double);
    juce::String name, line, original; double now = 0, last = 0, rest = 0; float in = 0, back = 0; bool leaving = false, onBackNow = false, inside = false; juce::VBlankAttachment frames { this, [this] (double t) { step (t); } };
};
// The lights, over the window: only over the plug-ins and the part of the bands they stand in, and on their way there.
class Lights final : public juce::Component
{
public:
    Lights() { setInterceptsMouseClicks (false, false); setPaintingIsUnclipped (true); setAccessible (false); }
    void start (Scene, int light, std::function<juce::Image (juce::Rectangle<float>)> letters);
    void stop() { if (light != noLight) { light = noLight; repaint(); } }
    bool isRunning() const noexcept { return light != noLight; }
    const Scene& getScene() const noexcept { return scene; }
    int getLight() const noexcept { return light; }
    void paint (juce::Graphics&) override;
private:
    void step (double);
    Scene scene; int light = noLight; double now = 0, began = -1, ends = 0; bool read = false; std::function<juce::Image (juce::Rectangle<float>)> letters; juce::Rectangle<int> way, strips; juce::VBlankAttachment frames { this, [this] (double t) { step (t); } };
};
// Its menu.
class Menu final : public juce::Component
{
public:
    struct Doors { std::function<void()> mutate, back; std::function<juce::String()> original; };   // original: the preset the mutations are made from ("": none yet)
    Menu (TriadProcessor&, TriadSettings&, Doors);
    ~Menu() override;
    static ink::Sheet sheet (std::shared_ptr<Menu>);
    void mutated (const juce::String& name, const juce::String& where); void wentBack();
    const mutation::Choice& getChoice() const noexcept { return choice; }
    juce::Slider& getSlider (int i) noexcept { return v[(size_t) i]; }
    juce::Rectangle<float> spot (const juce::String& id) const;   // "chip:0", "band:0" (Pre, 1.., Post last), "all", "follow", "time", "volume", "picture", "corner", "back"
    bool press (const juce::String& id);
    juce::String bandsLine() const { return keptNow; } juce::String chaosLine() const { return tells (told.now); }
    void hold (double t) { held = t; }                            // (films and pictures: this moment)
    static constexpr int wide_ = 634, high_ = 482, left_ = 256;
    void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    using R = juce::Rectangle<float>; using P = juce::Point<float>;
    struct Fade { int now = -1, was = -1; double since = -9; void set (int k, double t) { if (k == now) return; was = now; now = k; since = t; } float in (double) const; float out (double) const; };
    void step (double); void keep(); void readBands(); juce::String keeps() const, nameOf (int) const, tells (int) const; juce::Colour inkOf (int) const; int chainOf (int) const; int total() const { return bandsN + 2; } bool every() const; R bandAt (int) const, chipAt (int) const; float furthest() const; juce::String over (P) const; void turn (int); void paintBands (juce::Graphics&, juce::Colour);
    TriadProcessor& processor; TriadSettings& settings; Doors doors; mutation::Choice choice; std::array<stitch::ValueSlider, 3> v; double now = 0, began = -1, last = 0, held = -1, lastHit = -99, backAt = -99, grabbed = 0; std::vector<double> hits; P mouse { -900, -900 }; juce::String pressed, saved, where, keptNow, keptWas, original; std::array<float, 3> light {}; std::array<float, 4> chip {}, lit {}; std::array<float, 2> row {}, rowLit {}; std::array<float, 14> bandLit {}, bandOver {}; std::array<bool, 14> bandOn {};
    int bandsN = 0; float scroll = 0, scrollTo = 0, allLit = 0, picture = 0, atCorner = 0, atBack = 0, isMutated = 0, followLit = 0, followOver = 0; Fade level[2], told, caption, kept; juce::VBlankAttachment frames { this, [this] (double t) { step (t); } };
};
}
