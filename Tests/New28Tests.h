#pragma once
#include "New27Tests.h"
#include "FxLiveDecl.h"
#include "../Source/Stitch/MultiLanesArt.h"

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
// 740: every moving band on one line over the picture, its number sliding with it; the ends of its way are dragged there.
inline void movingLine (const juce::File& pictures)
{
    using T = TriadProcessor::Destination; TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); pump (100); while (p.getBandCount() < 6) check (p.addBand(), "Six bands"); const float at[] { 110, 300, 850, 2400, 7000 }; for (int i = 0; i < 5; ++i) { auto* q = p.crossoverParameter (i); q->setValueNotifyingHost (q->convertTo0to1 (at[i])); } pump (100);
    const float ways[][2] { { .12f, .38f }, { .55f, .25f }, { .45f, .72f }, { .80f, .55f } }; for (int b = 1; b <= 4; ++b) { const int l = p.linkEdgesToLfo (b, T::moveEdges); check (l >= 0, "An LFO moves band " + juce::String (b + 1)); p.setLfoOn (b, l, true); p.setLfoShape (b, l, triad::mod::Shape { { 0, ways[b - 1][0], 0 }, { .5f, ways[b - 1][1], 0 }, { 1, ways[b - 1][0], 0 } }, false); }
    juce::AudioBuffer<float> sound (2, 512); juce::MidiBuffer none; for (int k = 0; k < 30; ++k) { sound.clear(); p.processBlock (sound, none); } pump (150); e.refreshNow(); auto& d = e.getDisplay(); const auto lanes = d.laneRanges(); check (d.laneHeight() < 1.0f && lanes.size() == 5, "Five dividers on the line, nothing under the picture"); for (const auto& l : lanes) check (std::abs (l.y - d.lineY()) < 3.0f, "All on one line");
    if (pictures != juce::File()) themeTests::snapshot (pictures, "Small-moving.png", e);
    // The low end of band 2's way (divider 1), dragged with a real mouse.
    const auto first = lanes.front(); check (first.divider == 0 && ! first.quietLow, "The first end is band 2's"); const float was = p.crossoverSweep (0).first; realMouse::drag (d, { first.x1, first.y }, { first.x1 + 40.0f, first.y }); pump (100); e.refreshNow(); check (p.crossoverSweep (0).first > was * 1.15f, "Dragged up: from " + juce::String (was, 1) + " to " + juce::String (p.crossoverSweep (0).first, 1) + " Hz");
    // Not shown: no line, no number, no ghost; its name stands again.
    auto t = p.getTrigger (3); t.hideMove = true; p.setTrigger (3, t); e.refreshNow(); pump (60); for (const auto& l : d.laneRanges()) check (d.laneBand (l.divider) != 3, "A band that is not shown is not on the line"); std::cout << "PASS: moving bands on one line, ends dragged with a real mouse" << std::endl;
}
// 733, 734: the icon of the page one is in always moves, without the mouse; the others rest. And Learn's picture is a button.
inline void movingIcons()
{
    TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); pump (900); std::vector<triad::signs::PageTab*> tabs; findAll (e, tabs); check (tabs.size() == 3, "Bands, LFO, Matrix"); const auto only = [&] (int n) { bool good = true; for (int i = 0; i < 3; ++i) good = good && tabs[(size_t) i]->isMoving() == (i == n); return good; };
    check (lookTests::soon (300, [&] { return only (0); }), "In Bands its icon moves, the other two rest"); realMouse::click (*tabs[1], tabs[1]->getLocalBounds().getCentre().toFloat()); realMouse::move (e, { 500, 400 }); check (lookTests::soon (900, [&] { return only (1); }), "In the LFO tab that one"); realMouse::click (*tabs[2], tabs[2]->getLocalBounds().getCentre().toFloat()); realMouse::move (e, { 500, 400 }); check (lookTests::soon (900, [&] { return only (2); }), "...and in the Matrix that one");
    { TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); pump (500); std::vector<triad::stitch::NameWord*> names; findAll (*w, names); std::vector<triad::stitch::NameWord*> two; for (auto* n : names) if (n->isShowing()) two.push_back (n); check (two.size() == 2, "Time and Volume"); auto* time = two[0]->getToggleState() ? two[0] : two[1]; auto* volume = time == two[0] ? two[1] : two[0]; check (lookTests::soon (300, [&] { return time->isMoving() && ! volume->isMoving(); }), "In Time its icon moves"); realMouse::click (*volume, volume->getLocalBounds().getCentre().toFloat()); realMouse::move (*w, { 600, 400 }); check (lookTests::soon (3300, [&] { return volume->isMoving() && ! time->isMoving(); }), "In Volume that one"); }
    while (p.getSlotCount (1) < 1) p.addSlot (1); p.loadEffect (1, 0, StitchFx::makeDescription ("Filter"), false); pump (150); e.setTab (TriadEditor::Tab::lfo); e.getLfoPage().select (1, 0); pump (300); e.refreshNow(); auto& routes = e.getLfoPage().getRoutesButton(); realMouse::click (routes, routes.getLocalBounds().getCentre().toFloat()); pump (500); auto m = e.getLfoPage().getRoutesMenu(); check (m != nullptr, "The LFO's menu"); check (! p.isLearningParameter(), "Not learning yet"); realMouse::click (*m, { 716.0f, 140.0f }); check (p.isLearningParameter(), "A real click on Learn's picture starts Learn"); realMouse::click (*m, { 716.0f, 316.0f }); check (! p.isLearningParameter(), "...and one on the word stops it"); m = nullptr; ink::close(); pump (300);
    std::cout << "PASS: icons that always move, Learn's picture with a real mouse" << std::endl;
}
// 722 to 726: the lanes' pictures (Source/Stitch/MultiLanesArt.h), all four, with their lines where HOLD and LIFT are
inline void lanes (const juce::File& pictures)
{
    juce::Image im (juce::Image::RGB, 1100, 640, true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); const auto c = triad::stitch::accent();
    for (int m = 0; m < 4; ++m) for (int k = 0; k < 2; ++k)
    {
        ss::ui::fxart::Live l; l.T = 5.09; l.light = 1.1; for (int i = 0; i < 132; ++i) { const double t = i / 60.0, h = std::fmod (t, 0.5); l.past.push_back ((float) multilanes::heightOf (juce::Decibels::gainToDecibels (0.75 * std::exp (-h / 0.13) + 0.004, -100.0))); } for (int i = 0; i < 4; ++i) l.age[i] = 0.2 + 0.5 * i; l.hits = 4; l.level = l.past.back();
        const juce::Rectangle<float> r (10.0f + 270.0f * (float) k, 8.0f + 78.0f * (float) m, 260.0f, 70.0f); g.setColour (juce::Colour (0xff0a0a0d)); g.fillRoundedRectangle (r, 14.0f); multilanes::Look q; q.mode = m; q.hold = k == 0 ? -19.0 : -10.0; q.lift = k == 0 ? -32.0 : -40.0; multilanes::drawLane (g, r, c, l, q);
        int lit = 0; if (m == multilanes::ott) for (float d : { -1.0f, 0.0f, 1.0f }) lit += im.getPixelAt ((int) (2.0f * r.getX()) + 60, (int) (2.0f * (r.getCentreY() - 35.0f * 0.93f * (float) multilanes::heightOf (q.hold)) + d)).getBrightness() > 0.8f ? 1 : 0; if (m == multilanes::ott) check (lit > 0, "OTT's white line stands where HOLD is");
    }
    if (pictures != juce::File()) { const auto f = pictures.getChildFile ("Small-lanes.png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); } std::cout << "PASS: the Multiband's four pictures in a lane" << std::endl;
}
inline void run (const juce::File& pictures) { bandMenu (pictures); movingLine (pictures); movingIcons(); lanes (pictures); }
}
