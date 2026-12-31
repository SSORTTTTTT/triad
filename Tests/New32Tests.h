#pragma once
#include "New31Tests.h"

// 0.32.0: Sound Stitch V20 in Triad (Thomas, 31 December 2026, 03:06): the Delay's Pitch with its switch, the signs out of squares, the Tape's heads, Drive modes and Drive position. (How the Pitch sounds: LiveFxTests, "pitch".)
namespace new32Tests
{
using namespace new31Tests;
constexpr int timeKnob = 0, dirtKnob = 13, placeKnob = 12, headOne = 14, pitchKnob = 17, pitchSwitch = 18;
// A tone goes in for 0.2 s; how high it is when it comes again half a second later.
inline double echoPitch (StitchFx& f, double hz)
{
    f.setPlayConfigDetails (2, 2, 48000.0, 480); f.prepareToPlay (48000.0, 480); juce::MidiBuffer none; std::vector<float> all; int at = 0; for (int k = 0; k < 75; ++k) { juce::AudioBuffer<float> b (2, 480); b.clear(); for (int i = 0; i < 480; ++i, ++at) if (at < 9600) for (int c = 0; c < 2; ++c) b.setSample (c, i, .4f * (float) std::sin (juce::MathConstants<double>::twoPi * hz * at / 48000.0)); f.processBlock (b, none); for (int i = 0; i < 480; ++i) all.push_back (b.getSample (0, i)); }
    int crossings = 0, first = 0, last = 0; for (int i = 25200; i < 32400; ++i) if (all[(size_t) i - 1] < 0 && all[(size_t) i] >= 0) { if (crossings++ == 0) first = i; last = i; } return crossings > 1 ? 48000.0 * (crossings - 1) / (last - first) : 0.0;
}
inline void delayPitch (const juce::File& pictures)
{
    const auto plain = [] (StitchFx& f, int k) { return f.face().plain (k, f.knob (k).getValue(), 0, 120.0); };
    StitchFx f ("Delay"); check (f.face().fixedName (pitchKnob) == "Pitch" && f.face().fixedName (headOne) == "Head 1", f.face().fixedName (pitchKnob)); check (std::abs (plain (f, pitchKnob)) < .01f && plain (f, pitchSwitch) < .5f, "A new Delay: Pitch off, at 0"); check (f.face().knobQuiet (pitchKnob), "...and dim"); check (std::abs (echoPitch (f, 330) - 330) < 1, "Its echoes as they went in");
    f.setPlayConfigDetails (2, 2, 48000.0, 512); f.prepareToPlay (48000.0, 512); f.chooseMode (2); std::unique_ptr<juce::AudioProcessorEditor> w (f.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); pump (400);
    const auto named = [&] (const String& n) { std::vector<juce::Button*> all; findAll (*w, all); juce::Button* b = nullptr; for (auto* q : all) if (q->isShowing() && (q->getName() == n || q->getButtonText() == n)) b = q; return b; }; const auto press = [&] (const String& n) { auto* b = named (n); check (b != nullptr, n + " is there"); realMouse::click (*b, b->getLocalBounds().toFloat().getCentre()); pump (250); }; const auto shot = [&] (const char* n) { if (pictures != juce::File()) png (pictures, n, picture (*w)); };
    const auto pitchSlider = [&] { std::vector<juce::Slider*> all; findAll (*w, all); juce::Slider* s = nullptr; for (auto* q : all) if (q->isShowing() && q->getName() == "Pitch") s = q; return s; };
    // The Tape's heads: at the left of the picture, on both pages; a click switches one off.
    std::vector<juce::Component*> parts; for (const char* n : { "1", "2", "3" }) { auto* b = named (n); check (b != nullptr && b->getWidth() == 88 && b->getX() > 290 && b->getRight() < 420, String ("Head ") + n + " stands left of the picture"); } check (named ("1")->getBottom() <= named ("2")->getY() && named ("2")->getBottom() <= named ("3")->getY(), "Under each other"); press ("2"); check (plain (f, headOne + 1) < .5f, "The second head is off"); shot ("Delay-tape-echo.png"); press ("2"); check (plain (f, headOne + 1) > .5f, "...and on");
    press ("Sound"); check (named ("1") != nullptr, "The heads stay on the other page"); auto* sw = named ("Pitch on or off"); auto* knob = pitchSlider(); check (sw != nullptr && knob != nullptr && sw->getY() >= knob->getY() + 80 && std::abs (sw->getBounds().getCentreX() - knob->getBounds().getCentreX()) <= 1, "The switch stands under the number"); check (knob->getAlpha() < .5f, "Off: the knob is dim"); shot ("Delay-pitch-off.png");
    press ("Pitch on or off"); pump (500); check (plain (f, pitchSwitch) > .5f && knob->getAlpha() > .99f && std::abs (plain (f, pitchKnob)) < .01f, "A click on the squares: on, still at 0"); press ("Pitch on or off"); check (plain (f, pitchSwitch) < .5f && knob->getAlpha() < .5f, "...and off");
    realMouse::drag (*knob, knob->getLocalBounds().toFloat().getCentre(), knob->getLocalBounds().toFloat().getCentre().translated (0, -40)); pump (600); const float up = plain (f, pitchKnob); check (plain (f, pitchSwitch) > .5f, "Turning the knob switches it on"); check (up > .9f && std::abs (up - std::round (up)) < .01f, "Whole semitones: " + String (up)); check (knob->getAlpha() > .99f, "...and it is lit"); shot ("Delay-pitch-up.png");
    f.knob (pitchKnob).setValueNotifyingHost (f.face().normalise (pitchKnob, -12)); pump (400); shot ("Delay-pitch-down.png"); check (f.face().knobText (pitchKnob, f.face().normalise (pitchKnob, -12)) == "-12 st" && f.face().knobText (pitchKnob, f.face().normalise (pitchKnob, 7)) == "+7 st", "What it says");
    // Drive modes and Drive position.
    press ("Grit"); check (std::abs (plain (f, dirtKnob) - 1) < .01f && named ("Grit")->getToggleState() && ! named ("Warm")->getToggleState(), "Grit"); press ("Before echo"); check (plain (f, placeKnob) < .5f && named ("Before echo")->getToggleState(), "Before echo"); shot ("Delay-drive.png");
    { std::vector<juce::Component*> on; for (const char* n : { "Warm", "Grit", "Hard", "Before echo", "After echo", "Echo", "Sound", "Pitch on or off" }) on.push_back (named (n)); for (size_t i = 0; i < on.size(); ++i) { check (on[i] != nullptr && on[i]->getX() >= 8 && on[i]->getRight() <= 316, "Inside its column"); for (size_t k = 0; k < i; ++k) check (! on[i]->getBounds().intersects (on[k]->getBounds()), "Nothing lies over another"); } }
    f.editorBeingDeleted (w.get()); w = nullptr;
    // It sounds: only the echoes; kept with the song; an older song has none.
    f.chooseMode (0); f.moveKnob (pitchKnob, f.face().normalise (pitchKnob, 7)); f.setWord (pitchSwitch, 1); for (int k : { 3, 4 }) f.resetKnob (k); const double seven = echoPitch (f, 330); check (std::abs (1200 * std::log2 (seven / (330 * std::pow (2.0, 7 / 12.0)))) < 12, "Seven semitones higher: " + String (seven, 1) + " Hz"); juce::MemoryBlock m; f.getStateInformation (m); StitchFx g ("Delay"); g.setStateInformation (m.getData(), (int) m.getSize()); check (std::abs (plain (g, pitchKnob) - 7) < .01f && plain (g, pitchSwitch) > .5f && std::abs (echoPitch (g, 330) - seven) < .5, "Saved and opened");
    const auto old = changed (f, [] (juce::XmlElement& x, juce::XmlElement* e) { if (e != nullptr) for (const char* q : { "p17", "p18" }) e->removeAttribute (q); std::vector<juce::XmlElement*> gone; for (auto* k : x.getChildWithTagNameIterator ("Knob")) if (k->getStringAttribute ("id") == "k17" || k->getStringAttribute ("id") == "k18") gone.push_back (k); check (gone.size() == 2, "They are in there"); for (auto* k : gone) x.removeChildElement (k, true); }); StitchFx o ("Delay"); o.setStateInformation (old.getData(), (int) old.getSize()); check (std::abs (plain (o, pitchKnob)) < .01f && plain (o, pitchSwitch) < .5f && std::abs (echoPitch (o, 330) - 330) < 1, "A song from before: no Pitch");
    // An LFO can move it.
    TriadProcessor p; p.prepareToPlay (48000.0, 512); check (p.loadEffect (0, 0, StitchFx::makeDescription ("Delay"), false).isEmpty(), "Loads"); bool there = false; for (const auto& [d, n] : p.getEffectParameters (0, 0)) there = there || n.endsWithIgnoreCase ("Pitch"); check (there, "The LFOs can move Pitch");
    std::cout << "PASS: the Delay's Pitch, its switch, heads and drive" << std::endl;
}
inline void run (const juce::File& pictures) { delayPitch (pictures); }
}
