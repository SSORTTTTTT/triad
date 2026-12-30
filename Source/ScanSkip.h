#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginCatalog.h"
#include "SchemeChooser.h"

// Plug-ins that are never opened when Triad looks for plug-ins (0.31.0; a friend of Thomas's: some that no longer work open their licence windows at every rescan). A panel over the settings: type a name, click it, it is left alone from then on.
namespace triad::ui
{
class ScanSkip final : public juce::Component
{
public:
    ScanSkip();
    std::function<std::vector<PluginCatalog::Bundle>()> all;             // every plug-in file that was found
    std::function<void (const juce::StringArray&)> onChange;             // the names left alone now
    void open (const juce::StringArray& skipped); void close(); bool isOpen() const noexcept { return isVisible() && ! closing; }
    struct Row { juce::String heading, name, note; bool on = false; };
    const std::vector<Row>& getRows() const noexcept { return rows; } juce::Rectangle<float> rowAt (int) const; juce::Rectangle<float> box() const, view() const; juce::TextEditor& getSearch() noexcept { return search; } const Rolling& getRolling() const noexcept { return rolling; } const juce::StringArray& getSkipped() const noexcept { return skipped; }
    void toggle (const juce::String& name);
    void paint (juce::Graphics&) override; void paintOverChildren (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    void step(), make(); int at (juce::Point<float>) const; juce::Rectangle<float> rail() const; float seen() const;
    std::vector<PluginCatalog::Bundle> found; std::vector<Row> rows; std::vector<float> glow; juce::StringArray skipped; juce::TextEditor search; Rolling rolling; int hot = -1; bool closing = false, dragging = false; float in = 0; double last = 0; juce::VBlankAttachment frames { this, [this] (double) { step(); } };
};
}
