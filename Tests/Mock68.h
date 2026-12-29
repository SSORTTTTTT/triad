#pragma once
// 871 and 872 (29 December 2026, 22:26): Triad Time opens with sidechain shapes on Basic's bottom line. Built: this films the plug-in's own window.
#include "Mock67.h"
namespace mock68
{
using namespace mock67;
struct Time68
{
    TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w; ShapePanel* panel = nullptr;
    Time68()
    {
        const juce::SharedResourcePointer<TriadSettings> settings; settings->setVolumePaletteCategory (0);
        t.prepareToPlay (48000.0, 512); w.reset (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); pump (400); panel = one<ShapePanel> (*w, [] (ShapePanel&) { return true; });
    }
    ~Time68() { t.editorBeingDeleted (w.get()); w = nullptr; pump (100); }
    P tab (const char* word) { auto* b = one<juce::Button> (*w, [word] (juce::Button& q) { return q.getButtonText() == word || q.getName() == word; }); return b != nullptr ? mid (*b) : P(); }
    P card (int i) { return mid (*panel->getPaletteButton (i)) - P (0, 8); }
};
struct Song68 final : juce::AudioPlayHead { double ppq = 0; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (120.0); i.setPpqPosition (ppq); i.setIsPlaying (true); i.setTimeSignature (TimeSignature { 4, 4 }); return i; } };
inline void gifs (const juce::File& dir, const S& only)
{
    filmDither = "none"; const auto want = [&] (int i) { return only.isEmpty() || only.contains (S (i)); };
    if (want (871))
    {
        Time68 s; Song68 song; s.t.setPlayHead (&song); const R whole = s.w->getScreenBounds().toFloat(), view = whole.withTop (whole.getY() - 46);
        Film m (dir, "871 Sidechain shapes when Triad Time opens", view, 1100, { 640, 250 }); juce::AudioBuffer<float> buffer (2, 512); juce::MidiBuffer midi; double owed = 0;
        m.sound = [&] (double seconds) { owed += seconds * 48000.0; while (owed >= 512) { for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) buffer.setSample (c, i, .3f); s.t.processBlock (buffer, midi); song.ppq += 512 / 48000.0 * 2.0; owed -= 512; } };
        m.over = [&] (G& g, d) { g.setFont (stitch::body (13.0f, true)); g.setColour (W (.55f)); g.drawText ("You asked for", R (view.getX() + 18, view.getY() + 8, 120, 30), juce::Justification::centredLeft, false); g.setColour (W (.85f)); g.drawText ("a whole bottom line of sidechain shapes, and no Flat", R (view.getX() + 112, view.getY() + 8, 500, 30), juce::Justification::centredLeft, false); };
        const auto card = [&] (int i) { return mid (*s.panel->getPaletteButton (i)) + P (18, -6); }; auto* volume = one<juce::Button> (*s.w, [] (juce::Button& q) { return q.getButtonText() == "VOLUME" || q.getName() == "VOLUME"; });
        m.hold (.7); m.click (mid (*volume), .8); m.hold (1.3); m.click (card (7), 1.0); m.hold (2.0); m.still(); for (int i : { 8, 9, 10, 11, 12 }) { m.click (card (i), .4); m.hold (.75); }
        { auto* next = &s.panel->getNextPage(); m.click (mid (*next), .8); m.hold (.9); for (int i : { 0, 1, 2, 3, 4, 5 }) { m.click (card (i), .4); m.hold (.7); } } m.hold (1.0); s.t.setPlayHead (nullptr);
    }
}
}
