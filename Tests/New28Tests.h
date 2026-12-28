#pragma once
#include "New27Tests.h"

// 0.28.0: his picks of 28 December, 23:30. Everything here is clicked with a real mouse (RealMouse.h), as in a DAW.
namespace new28Tests
{
using namespace new27Tests; namespace ink = triad::ink;
inline juce::Image whole_ (juce::Component& w) { return w.createComponentSnapshot (w.getLocalBounds(), true, 1.0f); }
inline juce::Point<float> middle (int id) { return ink::boundsOf (id).getCentre(); }
// 704: the band's menu is little, at the mouse, nothing behind it gets dark; its switch stays open, is saved and can be undone.
inline void bandMenu (const juce::File& pictures)
{
    using D = CrossoverDisplay; TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); pump (150); const int lfo = p.linkEdgesToLfo (1, TriadProcessor::Destination::moveEdges); p.setLfoOn (1, lfo, true); p.setLfoShape (1, lfo, triad::mod::Shape { { 0, .2f, 0 }, { .5f, .7f, 0 }, { 1, .2f, 0 } }, false); pump (120); e.refreshNow(); auto& d = e.getDisplay(); const auto plot = d.plotBounds();
    const auto before = whole_ (e); const juce::Point<float> at { plot.getX() + 0.42f * plot.getWidth(), plot.getY() + 0.35f * plot.getHeight() }; realMouse::click (d, at, true); ink::settle(); auto* menu = ink::open(); check (menu != nullptr, "A real right-click on a band opens its menu"); const auto box = ink::sheetBounds(); check (box.getWidth() < 340 && box.getHeight() < 260, "It is little: " + juce::String (box.getWidth()) + " by " + juce::String (box.getHeight()));
    { const auto now = whole_ (e); double far = 0; int n = 0; for (int y = 560; y < 690; y += 7) for (int x = 20; x < 980; x += 9) { far += std::abs (now.getPixelAt (x, y).getBrightness() - before.getPixelAt (x, y).getBrightness()); ++n; } check (far / n < 0.004, "Nothing behind it gets dark (" + juce::String (far / n, 5) + ")"); }
    if (pictures != juce::File()) themeTests::snapshot (pictures, "Small-band.png", e);
    check (! p.getTrigger (1).hideMove, "Shown, to begin with"); realMouse::click (*menu, middle (D::bandShow)); check (ink::open() == menu && p.getTrigger (1).hideMove, "A click on Show its movement: off, and the menu stays"); realMouse::click (*menu, middle (D::bandShow)); check (! p.getTrigger (1).hideMove, "...and on again"); realMouse::click (*menu, middle (D::bandShow));
    juce::MemoryBlock state; p.getStateInformation (state); { TriadProcessor q; q.setStateInformation (state.getData(), (int) state.getSize()); check (q.getTrigger (1).hideMove && ! q.getTrigger (0).hideMove, "Saved with the song, for that band"); }
    realMouse::click (*menu, middle (D::allDividersBase + triad::CrossoverFilter::maxOrder)); check (p.getCrossoverSlope (0) == triad::CrossoverFilter::maxOrder && p.getCrossoverSlope (1) == triad::CrossoverFilter::maxOrder, "Steep: Hard"); pump (300); check (ink::open() == nullptr, "Closed"); realMouse::click (d, at, true); menu = ink::open(); check (menu != nullptr, "Open again"); realMouse::click (*menu, middle (D::bandAdd)); check (p.getBandCount() == 4, "Add"); pump (300);
    realMouse::click (d, at, true); menu = ink::open(); realMouse::click (*menu, { 30.0f, 650.0f }); check (ink::open() == nullptr, "A click beside it closes it"); pump (300); std::cout << "PASS: the band's little menu with a real mouse" << std::endl;
}
inline void run (const juce::File& pictures) { bandMenu (pictures); }
}
