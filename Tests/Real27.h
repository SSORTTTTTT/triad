#pragma once
// 0.27.0's menus as they are in the plug-ins (not drawn): opened one after another and photographed.
#include "Mock51.h"
#include "../Source/InkMenu.h"
#include "../Source/LfoMenu.h"
#include "../Source/TriadTime.h"
#include "../Source/TriadSplit.h"
namespace real27
{
using S = juce::String;
inline void wait (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
template <typename K> K* find (juce::Component& c, std::function<bool (K&)> ok) { for (auto* k : c.getChildren()) { if (auto* q = dynamic_cast<K*> (k)) if (ok (*q)) return q; if (auto* q = find<K> (*k, ok)) return q; } return nullptr; }
inline juce::Component* byHint (juce::Component& w, const S& start) { return find<juce::Component> (w, [&] (juce::Component& c) { return c.isShowing() && stitch::hintOf (c).startsWith (start); }); }
inline void rightClick (juce::Component& c, juce::Point<float> at) { const auto now = juce::Time::getCurrentTime(); const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::rightButtonModifier, 1, 0, 0, 0, 0, &c, &c, now, at, now, 1, false); c.mouseDown (e); c.mouseUp (e); }
const triad::mod::Shape zig { { 0, 0, 0 }, { .3125f, .25f, 0 }, { .3125f, .625f, 0 }, { .625f, .25f, 0 }, { .625f, .5f, 0 }, { .75f, .125f, 0 }, { .75f, .75f, 0 }, { 1, .5f, 0 } };
inline void menus (const juce::File& dir, const S& only)
{
    triad::stitch::enabled() = true; triad::stitch::applyPalette(); dir.createDirectory(); const auto on = [&] (const S& n) { return only.isEmpty() || n.containsIgnoreCase (only); };
    const auto shot = [&] (juce::Component& w, const S& n) { triad::ink::settle(); mock26::png (w.createComponentSnapshot (w.getLocalBounds(), true, 2.0f), dir.getChildFile (n + ".png")); }; const auto done = [] { triad::ink::close(); wait (250); };
    TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); int slot = 0;
    for (const char* f : { "Filter", "Distortion", "Delay" }) { while (p.getSlotCount (1) <= slot) p.addSlot (1); p.loadEffect (1, slot++, StitchFx::makeDescription (f), false); } p.loadEffect (0, 0, StitchFx::makeDescription ("EQ"), false); wait (400); for (const auto& q : p.getEffectParameters (1, 0)) if (q.second.contains ("Cutoff")) { p.setLfoOn (1, 0, true); p.setRouteAmount (1, p.addRoute (1, 0, q.first), .72f); break; } { triad::mod::Shape s { { 0, .9f, -2 }, { .25f, 0, 0 }, { .25f, .5f, 0 }, { .5f, .9f, 0 }, { .5f, .15f, 1.5f }, { .8f, .75f, 0 }, { 1, .35f, 0 } }; p.setLfoShape (1, 0, s, false); } wait (200); e.refreshNow();
    auto* display = find<CrossoverDisplay> (e, [] (CrossoverDisplay&) { return true; }); const auto plot = display->plotBounds();
    if (on ("Band")) { rightClick (*display, { plot.getCentreX(), plot.getCentreY() }); wait (100); shot (e, "Band right-click"); done(); e.showBandMenu (1, *e.getStrip (1)); wait (100); shot (e, "Band strip"); done(); display->showCrossoverMenu (0); wait (100); shot (e, "Divider"); triad::ink::choose (-1); wait (100); shot (e, "Divider how steep"); done(); display->showSlopeMenu (1); wait (100); shot (e, "Slope"); done(); }
    if (on ("Move"))
    {
        e.setTab (TriadEditor::Tab::bands); wait (100); e.drawMove (1); wait (500); auto m = e.moveMenu.lock(); m->ownClock = false; shot (e, "Move 1 choose"); m->setBars (6, 1); wait (60); shot (e, "Move 2 dotted"); m->setBars (4, 0); m->press(); wait (60); shot (e, "Move 3 armed"); m->grab (2); for (int k = 0; k < 96 && m->getState() != MoveMenu::State::done; ++k) { m->moveBy (2.2f * (float) std::sin (k * 0.12)); m->advance (0.17, false, 0); if (k == 50) { wait (40); shot (e, "Move 4 drawing"); } } wait (200); shot (e, "Move 5 done"); std::cout << "points " << p.getLfoInfo (1, m->getLfo()).shape.size() << ", length " << triad::mod::lengths()[(size_t) p.getLfoInfo (1, m->getLfo()).length].label << std::endl; const int made = m->getLfo(); m = nullptr; done(); e.showLfoAt (1, made); wait (200); e.refreshNow(); shot (e, "Move 6 LFO tab"); e.setTab (TriadEditor::Tab::bands); wait (100); shot (e, "Move 7 bands"); rightClick (*display, { plot.getCentreX(), plot.getCentreY() }); wait (100); shot (e, "Move 8 band menu"); done(); p.removeLfo (1, made); wait (100);
    }
    if (on ("Preset")) { e.setTab (TriadEditor::Tab::bands); auto folders = e.presetFolders(); stitch::openPresetMenu (e.getPresetMenu(), folders, {}); wait (900); stitch::heartPresetMenu (e.getPresetMenu(), 1); stitch::heartPresetMenu (e.getPresetMenu(), 4); wait (300); shot (e, "Preset hearts"); stitch::siftPresetMenuHearts (e.getPresetMenu(), true); wait (600); shot (e, "Preset favorites"); stitch::siftPresetMenuHearts (e.getPresetMenu(), false); stitch::heartPresetMenu (e.getPresetMenu(), 1); stitch::heartPresetMenu (e.getPresetMenu(), 4); stitch::closePresetMenu (e.getPresetMenu()); wait (400); }
    if (on ("Other"))
    {
        e.setTab (TriadEditor::Tab::lfo); wait (150); e.refreshNow(); if (auto* b = dynamic_cast<juce::Button*> (byHint (e, "Another folder"))) { b->onClick(); wait (700); shot (e, "Other folders"); b->onClick(); wait (400); } else std::cout << "no folders" << std::endl;
        if (auto* b = dynamic_cast<juce::Button*> (byHint (e, "Keep this shape"))) { b->onClick(); wait (400); shot (e, "Other save shape"); if (auto* t = find<juce::TextEditor> (e, [] (juce::TextEditor& c) { return c.isShowing(); })) if (t->onEscapeKey) t->onEscapeKey(); wait (300); } else std::cout << "no save" << std::endl;
        e.openPluginSearch (0, 0); wait (700); shot (e, "Other search"); e.getPluginSearch().close(); wait (300); for (int page = 0; page < SettingsPanel::numPages; ++page) { e.openSettings ((SettingsPanel::Page) page); wait (400); shot (e, "Other settings " + S (page)); } e.getSettingsPanel().close(); wait (300);
    }
    if (on ("Matrix")) { e.setTab (TriadEditor::Tab::matrix); wait (300); e.refreshNow(); shot (e, "Matrix"); }
    if (on ("Slot")) if (auto* row = find<SlotRow> (*e.getStrip (1), [] (SlotRow&) { return true; })) { rightClick (*row, { 60, 12 }); wait (100); shot (e, "Slot"); done(); }
    if (on ("LFO"))
    {
        e.setTab (TriadEditor::Tab::lfo); auto& page = e.getLfoPage(); page.select (1, 0); wait (200); e.refreshNow(); shot (e, "LFO tab"); page.showRoutes(); wait (1300); auto menu = page.getRoutesMenu(); menu->filmAt = 7.6; wait (60); shot (e, "LFO menu"); p.setTrigger (1, { true, false, false, -24.0f }); menu->press ("Audio"); wait (400); shot (e, "LFO menu audio"); menu->press ("Song"); menu->search().setText ("e", true); wait (400); shot (e, "LFO menu searched"); menu->search().setText ({}, true); menu->press ("Drive"); wait (900); shot (e, "LFO menu linked"); menu = nullptr; done();
        dynamic_cast<juce::Button*> (byHint (e, "Which band"))->onClick(); wait (100); shot (e, "LFO bands"); done(); p.addLfo (1); wait (60); e.refreshNow(); dynamic_cast<juce::Button*> (byHint (page, "Which LFO"))->onClick(); wait (100); shot (e, "LFO list"); done(); page.showLfoMenu (0); wait (100); shot (e, "LFO name right-click"); done();
        page.select (0, 0); p.setLfoOn (0, 0, true); while (p.getSlotCount (0) < 4) p.addSlot (0); p.loadEffect (0, 1, StitchFx::makeDescription ("Reverb"), false); p.loadEffect (0, 2, StitchFx::makeDescription ("Chorus"), false); p.loadEffect (0, 3, StitchFx::makeDescription ("Compressor"), false); wait (300); page.showRoutes(); wait (1300); page.getRoutesMenu()->filmAt = 7.6; wait (60); shot (e, "LFO menu many"); done(); page.select (1, 0); wait (100);
    }
    if (on ("Wave"))
    {
        e.setTab (TriadEditor::Tab::lfo); e.getLfoPage().select (1, 0); wait (200); e.refreshNow(); auto& grid = e.getLfoPage().getEditor(); const auto r = grid.plot(); rightClick (grid, { r.getX() + .42f * r.getWidth(), r.getY() + .25f * r.getHeight() }); wait (120); shot (e, "Wave LFO tab"); done(); e.getLfoPage().getShapePanel().showLengthMenu(); wait (100); shot (e, "Wave length"); done(); e.getLfoPage().getShapePanel().showGridMenu(); wait (100); shot (e, "Wave grid"); done();
        TriadTime t; t.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); wait (200); auto* g2 = find<ShapeEditor> (*w, [] (ShapeEditor&) { return true; }); g2->apply ([] (const triad::mod::Shape&) { return zig; }); wait (200); const auto q = g2->plot(); rightClick (*g2, { q.getX() + .40f * q.getWidth(), q.getY() + .22f * q.getHeight() }); wait (120); shot (*w, "Wave Triad Time"); done(); if (auto* b = dynamic_cast<juce::Button*> (byHint (*w, "Which of 12"))) { b->onClick(); wait (120); shot (*w, "Wave patterns"); done(); }
        TriadSplit s; std::unique_ptr<juce::AudioProcessorEditor> sw (s.createEditorIfNeeded()); sw->setTopLeftPosition (0, 0); sw->addToDesktop (0); sw->setVisible (true); wait (150); if (auto* b = dynamic_cast<juce::Button*> (byHint (*sw, "Share its"))) { b->onClick(); wait (100); shot (*sw, "Wave Split link"); done(); }
    }
    if (on ("Both"))   // his morning picture: the wave's menu in the LFO tab and in Triad Time, beside each other
    {
        e.setTab (TriadEditor::Tab::lfo); e.getLfoPage().select (1, 0); wait (200); e.refreshNow(); juce::Image parts[2]; const auto part = [] (juce::Component& w) { triad::ink::settle(); const auto im = w.createComponentSnapshot (w.getLocalBounds(), true, 2.0f); const auto b = triad::ink::sheetBounds(); const juce::Point<float> c = b.getCentre() * 2.0f; const juce::Rectangle<int> cut ((int) c.x - 520, (int) c.y - 560, 1040, 1120); return im.getClippedImage (cut.constrainedWithin (im.getBounds())); };
        auto& grid = e.getLfoPage().getEditor(); auto r = grid.plot(); rightClick (grid, { r.getX() + .30f * r.getWidth(), r.getY() + .10f * r.getHeight() }); wait (120); parts[0] = part (e); done();
        TriadTime t; t.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); wait (200); auto* g2 = find<ShapeEditor> (*w, [] (ShapeEditor&) { return true; }); g2->apply ([] (const triad::mod::Shape&) { return zig; }); wait (200); r = g2->plot(); rightClick (*g2, { r.getX() + .30f * r.getWidth(), r.getY() + .10f * r.getHeight() }); wait (120); parts[1] = part (*w); done();
        juce::Image out (juce::Image::RGB, 2120, 1230, true); { juce::Graphics g (out); g.fillAll (juce::Colours::black); g.setColour (juce::Colours::white.withAlpha (0.96f)); g.setFont (stitch::light (46.0f)); g.drawText ("702  LFO tab", 40, 14, 900, 80, juce::Justification::centredLeft, false); g.drawText ("703  Triad Time", 1110, 14, 900, 80, juce::Justification::centredLeft, false); g.drawImageAt (parts[0], 0, 110); g.drawImageAt (parts[1], 1080, 110); } mock26::png (out, dir.getChildFile ("702 and 703 Right-click on the wave.png"));
    }
    if (on ("Effect")) for (const char* name : { "Distortion", "Filter", "Delay", "Convolve", "Utility", "EQ", "Clipper", "Compressor", "Hyper / Dimension", "Flanger" })
    {
        StitchFx fx (name); fx.setPlayConfigDetails (2, 2, 48000.0, 512); fx.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (fx.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); wait (900); const S n = "Effect " + S (name).replace (" / ", " "); shot (*w, n);
        if (S (name) == "Delay") for (auto* s : { find<juce::Slider> (*w, [] (juce::Slider& c) { return c.getName().contains ("Time"); }) }) if (s != nullptr) { stitch::openKnobCaret (*s); wait (120); shot (*w, n + " notes"); done(); }
        if (S (name) == "Distortion" || S (name) == "Filter") if (auto* c = byHint (*w, "Another type")) { const auto now = juce::Time::getCurrentTime(); const auto at = c->getLocalBounds().getCentre().toFloat(); c->mouseUp ({ juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, c, c, now, at, now, 1, false }); wait (120); shot (*w, n + " all"); done(); }
        if (S (name) == "Filter" || S (name) == "Convolve") if (auto* c = dynamic_cast<juce::Button*> (byHint (*w, "Another kind"))) { c->onClick(); wait (120); shot (*w, n + " kinds"); done(); } fx.editorBeingDeleted (w.get());
    }
}
}
