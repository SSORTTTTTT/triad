#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "LookColours.h"
#include "Stitch/StitchBridge.h"
#include <functional>
#include <vector>

// Color schemes chosen from small pictures of the window itself (0.31.0, his pick 958, 30 December 2026): a panel over the settings, as the lights of a mutation have one; three beside each other, headings when there are several kinds, the wheel scrolls it.
namespace triad::ui
{
// What the wheel, the rail or a jump does to a page that is longer than its place.
struct Rolling
{
    float at = 0, to = 0, most = 0;
    void size (float all, float seen) { most = juce::jmax (0.0f, all - seen); to = juce::jlimit (0.0f, most, to); at = juce::jlimit (0.0f, most, at); }
    void wheel (const juce::MouseWheelDetails& w) { to = juce::jlimit (0.0f, most, to - w.deltaY * 520.0f); if (w.isSmooth) at = to; }
    void show (float top, float foot, float seen) { if (top < to) to = top; else if (foot > to + seen) to = foot - seen; to = juce::jlimit (0.0f, most, to); }
    bool step (double dt) { if (std::abs (to - at) < 0.3f) { const bool moved = at != to; at = to; return moved; } at += (to - at) * (float) (1.0 - std::exp (-dt * 16.0)); return true; }
    bool rolls() const noexcept { return most > 1.0f; }
    juce::Rectangle<float> thumb (juce::Rectangle<float> rail) const { const float part = rail.getHeight() / (rail.getHeight() + most); return rail.withHeight (rail.getHeight() * part).translated (0, rail.getHeight() * (1.0f - part) * (most > 0 ? at / most : 0.0f)); }
    void dragTo (float y, juce::Rectangle<float> rail) { const float high = thumb (rail).getHeight(); to = at = juce::jlimit (0.0f, most, (y - rail.getY() - high * 0.5f) / juce::jmax (1.0f, rail.getHeight() - high) * most); }
    void draw (juce::Graphics&, juce::Rectangle<float> view, juce::Rectangle<float> rail, juce::Colour) const;   // the fades at both ends, and the rail
};
class SchemeChooser final : public juce::Component
{
public:
    struct Item { juce::String name; LookColours look; bool own = false; juce::Image picture {}; float bright = 0; };   // own: saved here, it can be taken away
    struct Part { juce::String title; std::vector<Item> items; };
    SchemeChooser();
    std::function<void (const Item&)> onChoose;
    std::function<void (const juce::String&)> onRemove;
    std::function<juce::String (const juce::String& from, const juce::String& to)> onRename;   // gives back the name it has now
    std::function<juce::Image (const LookColours&, int width, int height)> takePicture;   // the window in these colours
    void open (std::vector<Part>, const juce::String& chosen); void close();
    bool isOpen() const noexcept { return isVisible() && ! closing; }
    juce::Rectangle<float> cellOf (const juce::String& name) const; juce::Rectangle<float> box() const; juce::Rectangle<float> view() const;
    void reveal (const juce::String& name); void remove (const juce::String& name); void rename (const juce::String& name); juce::TextEditor* nameBox() const noexcept { return typing.box(); }   // (typed where the name stands)
    const std::vector<Part>& getParts() const noexcept { return parts; } const Rolling& getRolling() const noexcept { return rolling; } juce::String getChosen() const { return chosen; } bool allPictures() const;
    void paint (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    void step(); void each (const std::function<void (int part, int item, juce::Rectangle<float>)>&) const; juce::String at (juce::Point<float>) const; Item* find (const juce::String&);
    float shape() const, cellHigh() const, headings() const, tall() const, seen() const; int columns() const; juce::Rectangle<float> rail() const, pencilOf (juce::Rectangle<float> cell) const;
    stitch::TypeBox typing; juce::String naming;
    std::vector<Part> parts; juce::String chosen, hot; Rolling rolling; bool closing = false, dragging = false, onPencil = false; float in = 0; double last = 0; juce::VBlankAttachment frames { this, [this] (double) { step(); } };
};
}
