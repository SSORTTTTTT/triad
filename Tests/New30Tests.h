#pragma once
#include "MutateTests.h"

// 0.30.0: what Thomas found in v29 (30 December 2026, 04:00; his recording: Triad Time's window kept its old wave while he mutated).
namespace new30Tests
{
using namespace mutateTests; using new29Tests::findAll;
inline double peak (TriadTime& t, float in, int blocks = 60) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; double least = 9, most = 0; for (int k = 0; k < blocks; ++k) { for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, in); t.processBlock (b, m); if (k > 20) for (int i = 0; i < 512; ++i) { least = juce::jmin (least, (double) b.getSample (0, i)); most = juce::jmax (most, (double) b.getSample (0, i)); } } return most - least; }
// The open window of a Triad Time shows what a mutation, going back and undo put into it, at once, with the folder and the page it is from.
inline void openWindow (const juce::File& pictures)
{
    juce::SharedResourcePointer<TriadSettings> settings; const auto kept = settings->allSettings(); const auto root = TriadSettings::presetFolder(), own = root.getChildFile (triad::presetTree::mutations), away = root.getSiblingFile ("Mutations before the test"); root.createDirectory(); away.deleteRecursively(); if (own.exists()) own.moveFileTo (away);
    {
        TriadProcessor p; p.prepareToPlay (48000.0, 512); check (p.loadEffect (0, 0, TriadTime::makeDescription(), false).isEmpty(), "Triad Time in a band"); p.setPresetName ("Airy Keys"); std::unique_ptr<TriadEditor> e (dynamic_cast<TriadEditor*> (p.createEditorIfNeeded())); e->addToDesktop (0); e->setVisible (true); pump (200); auto* time = dynamic_cast<TriadTime*> (p.getHostedEffect (0, 0)); check (time != nullptr, "It is there"); time->setShape (TriadTime::timeEnvelope, 0, triad::timePresets::shape (3), false);
        p.showEffect (0, 0); pump (500); auto* w = time->getActiveEditor(); check (w != nullptr, "Its window"); std::vector<ShapePanel*> panels; findAll (*w, panels); check (panels.size() == 1, "Its grid"); auto& panel = *panels[0]; settings->setMutation ([] { mu::Choice c; c.time = c.volume = true; return c.toText(); }());
        const auto shows = [&] (const char* what) { pump (200); const int env = TriadTime::timeEnvelope; const auto now = triad::mod::toText (time->getShape (env, time->getSlot (env))); check (triad::mod::toText (panel.getEditor().getShape()) == now, String (what) + ": the grid shows it"); return now; }; auto before = shows ("As it opens"); int changed = 0, named = 0;
        for (int i = 0; i < 6; ++i) { e->mutate(); const auto now = shows ("A mutation"); changed += now != before; before = now; const auto walk = panel.getWalk(); if (walk.at >= 0) { ++named; bool lit = false; for (int k = 0; k < panel.getNumPaletteButtons(); ++k) lit = lit || panel.isPaletteCurrent (k); check (lit, "Its picture in the list below is lit: " + walk.names[walk.at]); } }
        check (changed >= 5 && named == 6, "Another wave each time, with its name: " + String (changed) + ", " + String (named)); if (pictures != juce::File()) png (pictures, "Time-mutated.png", picture (*w)); e->undo(); shows ("Undo"); e->mutateBack(); shows ("Back"); p.editorBeingDeleted (e.get()); e = nullptr;
    }
    own.deleteRecursively(); if (away.exists()) away.moveFileTo (own); settings->setAllSettings (kept); std::cout << "PASS: Triad Time's open window follows a mutation" << std::endl;
}
// Time and Volume on and off: a right-click on the name, or the switch by it.
inline void onAndOff (const juce::File& pictures)
{
    TriadTime t; t.prepareToPlay (48000.0, 512); Beat beat; t.setPlayHead (&beat); t.setShape (TriadTime::volumeEnvelope, 0, { { 0, 1, 0 }, { .5f, 1, 0 }, { .5f, 0, 0 }, { 1, 0, 0 } }, false); check (t.isOn (0) && t.isOn (1), "Both are on to start with");
    juce::MemoryBlock old; { t.getStateInformation (old); }
    std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); pump (400); std::vector<triad::stitch::NameWord*> names; findAll (*w, names); triad::stitch::NameWord *time = nullptr, *volume = nullptr; for (auto* n : names) { if (n->getButtonText() == "TIME") time = n; if (n->getButtonText() == "VOLUME") volume = n; } check (time != nullptr && volume != nullptr, "The two names");
    const auto mid = [] (juce::Component& c) { return c.getLocalBounds().toFloat().getCentre(); }; realMouse::click (*volume, mid (*volume), true); check (! t.isOn (TriadTime::volumeEnvelope) && t.isOn (TriadTime::timeEnvelope), "A right-click turns Volume off"); check (time->getToggleState(), "and does not go there"); pump (300); if (pictures != juce::File()) png (pictures, "Time-off.png", picture (*w));
    double span = 0; { double ppq = 0; juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; float least = 9, most = -9; for (int k = 0; k < 400; ++k) { beat.ppq = ppq; ppq += 512 / 48000.0 * 2.0; for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, .5f); t.processBlock (b, m); if (k > 40) for (int i = 0; i < 512; ++i) { least = juce::jmin (least, b.getSample (0, i)); most = juce::jmax (most, b.getSample (0, i)); } } span = most - least; } check (span < 1.0e-3, "Off: the gate is open: " + String (span, 5));
    realMouse::click (*volume, mid (*volume), true); check (t.isOn (TriadTime::volumeEnvelope), "And on again"); { double ppq = 0; juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; float least = 9; for (int k = 0; k < 400; ++k) { beat.ppq = ppq; ppq += 512 / 48000.0 * 2.0; for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, .5f); t.processBlock (b, m); if (k > 40) for (int i = 0; i < 512; ++i) least = juce::jmin (least, b.getSample (0, i)); } check (least < .01f, "On: it closes"); }
    juce::Button* sw = nullptr; std::vector<juce::Button*> all; findAll (*w, all); for (auto* b : all) if (b->getName() == "onOff" && b->isVisible() && std::abs (b->getScreenBounds().getCentreX() - time->getScreenBounds().getCentreX()) < 60) sw = b; check (sw != nullptr, "A switch by the name"); realMouse::click (*sw, mid (*sw)); check (! t.isOn (TriadTime::timeEnvelope), "The switch does it too"); juce::MemoryBlock now; t.getStateInformation (now);
    { TriadTime u; u.setStateInformation (now.getData(), (int) now.getSize()); check (! u.isOn (TriadTime::timeEnvelope) && u.isOn (TriadTime::volumeEnvelope), "It is kept with the song"); } t.setOn (TriadTime::timeEnvelope, true);
    // A song from before: both on.
    { auto xml = juce::AudioProcessor::getXmlFromBinary (old.getData(), (int) old.getSize()); check (xml != nullptr, "Its state"); xml->removeAttribute ("timeOn"); xml->removeAttribute ("volumeOn"); juce::MemoryBlock m; juce::AudioProcessor::copyXmlToBinary (*xml, m); TriadTime u; u.setOn (TriadTime::timeEnvelope, false); u.setStateInformation (m.getData(), (int) m.getSize()); check (u.isOn (TriadTime::timeEnvelope) && u.isOn (TriadTime::volumeEnvelope), "A song from before 0.30.0 has both on"); }
    t.setPlayHead (nullptr); w = nullptr; std::cout << "PASS: Time and Volume on and off" << std::endl;
}
inline void run (const juce::File& pictures) { openWindow (pictures); onAndOff (pictures); }
}
