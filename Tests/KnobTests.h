#pragma once
#include "FxTests.h"
#include "../Source/PluginEditor.h"

// 0.25.0 (Thomas): an LFO turns the knob it moves (no dot beside a knob that stands still). The set value stays what it was.
// And what latency does to an export: nothing. The bands are lined up inside Triad, playing and exporting alike.
namespace knobTests
{
using fxTests::check; using timeTests::Head;
inline void knobsTurn()
{
    constexpr double rate = 48000.0; constexpr int block = 512;
    TriadProcessor p; p.prepareToPlay (rate, block);
    check (p.loadEffect (0, 0, StitchFx::makeDescription ("Clipper"), false).isEmpty(), "An effect for its mix knob");
    TriadEditor editor (p); editor.setVisible (true); editor.addToDesktop (0); editor.refreshNow(); editor.refreshNow();
    auto* strip = editor.getStrip (0); auto& row = strip->getRow (0); auto& mix = strip->getMixKnob(); auto& volume = strip->getVolumeSlider();
    check (row.shownValue() == 100.0 && &strip->getShownMix() == &mix && &strip->getShownVolume() == &volume, "Without an LFO the knobs show what is set");
    const int lfo = p.addLfo (0); p.setLfoShape (0, lfo, triad::mod::Shape { { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 0.0f } }, false);
    int slotRoute = -1, mixRoute = -1, volumeRoute = -1;
    for (const auto& [destination, name] : p.getDestinations (0))
    {
        const int r = destination.kind == TriadProcessor::Destination::slotMix || destination.kind == TriadProcessor::Destination::bandMix
                      || destination.kind == TriadProcessor::Destination::bandVolume ? p.addRoute (0, lfo, destination) : -1;
        if (r < 0) continue;
        p.setRouteAmount (0, r, 1.0f);
        (destination.kind == TriadProcessor::Destination::slotMix ? slotRoute : destination.kind == TriadProcessor::Destination::bandMix ? mixRoute : volumeRoute) = r;
    }
    check (slotRoute >= 0 && mixRoute >= 0 && volumeRoute >= 0, "An LFO on the slot's mix, the band's mix and its volume");
    Head head; p.setPlayHead (&head); juce::MidiBuffer midi; juce::AudioBuffer<float> audio (2, block);
    float lowSlot = 999, highSlot = -999, lowMix = 999, highMix = -999, lowVolume = 999, highVolume = -999, worst = 0; juce::Image first; int pictures = 0;
    for (int k = 0; k < 400; ++k)
    {
        audio.clear(); p.processBlock (audio, midi); head.advance (block); editor.refreshNow();
        bool moved = false; const float live = p.getSlotLiveMix (0, 0, moved); const auto band = p.getBandLive (0);
        const float slot = (float) row.shownValue(), m = (float) strip->getShownMix().getValue(), v = (float) strip->getShownVolume().getValue();
        if (k > 20 && live > 8.0f && live < 92.0f) worst = juce::jmax (worst, std::abs (slot - live), std::abs (m - band.mix));   // (not at the ramp's jump)
        lowSlot = juce::jmin (lowSlot, slot); highSlot = juce::jmax (highSlot, slot); lowMix = juce::jmin (lowMix, m); highMix = juce::jmax (highMix, m); lowVolume = juce::jmin (lowVolume, v); highVolume = juce::jmax (highVolume, v);
        if (k % 100 == 50) { const auto area = row.knob.getBounds().expanded (4); const auto shot = row.createComponentSnapshot (area); if (first.isNull()) first = shot; else for (int y = 0; y < shot.getHeight(); ++y) for (int x = 0; x < shot.getWidth(); ++x) if (std::abs (shot.getPixelAt (x, y).getBrightness() - first.getPixelAt (x, y).getBrightness()) > 0.1f) { ++pictures; x = y = 9999; } }
    }
    p.setPlayHead (nullptr);
    check (highSlot - lowSlot > 80.0f && highMix - lowMix > 80.0f && highVolume - lowVolume > 20.0f,
           "The LFO turns them: slot mix " + juce::String (lowSlot, 0) + " to " + juce::String (highSlot, 0) + "%, band mix " + juce::String (lowMix, 0) + " to " + juce::String (highMix, 0)
               + "%, volume " + juce::String (lowVolume, 1) + " to " + juce::String (highVolume, 1) + " dB");
    check (worst < 12.0f, "...where the sound has them (" + juce::String (worst, 1) + "% behind at most)");
    check (pictures > 0, "...and the slot's knob is drawn turning");
    check (row.knob.getValue() == 100.0 && mix.getValue() == 100.0 && std::abs (volume.getValue()) < 1.0e-3 && p.getSlotMix (0, 0) == 100.0f, "What was set by hand stays set");
    check (&strip->getShownMix() != &mix && &strip->getShownVolume() != &volume && strip->getShownMix().getBounds() == mix.getBounds() && strip->getShownVolume().getBounds() == volume.getBounds(), "The turning ones are exactly over the real ones");
    const auto centre = strip->getLocalPoint (&mix, mix.getLocalBounds().getCentre());
    check (strip->getComponentAt (centre) == &mix, "...and the mouse still gets the real one");
    p.removeRoute (0, juce::jmax (slotRoute, mixRoute, volumeRoute)); p.removeRoute (0, slotRoute + mixRoute + volumeRoute - juce::jmax (slotRoute, mixRoute, volumeRoute) - juce::jmin (slotRoute, mixRoute, volumeRoute)); p.removeRoute (0, juce::jmin (slotRoute, mixRoute, volumeRoute));
    for (int k = 0; k < 6; ++k) editor.refreshNow();
    check (strip == editor.getStrip (0) && &strip->getShownMix() == &mix && &strip->getShownVolume() == &volume && mix.getAlpha() == 1.0f && volume.getAlpha() == 1.0f && strip->getRow (0).shownValue() == 100.0, "The LFO gone, they show what is set again");
}
inline void exportsInLine()
{
    // Three bands, two of them with effects that add latency (122 and 169 samples), the middle one empty.
    constexpr double rate = 48000.0; constexpr int block = 512; const auto in = fxTests::music (96000);
    const auto play = [&] (bool effects, float bandMix, bool exporting, int size, int& latency)
    {
        TriadProcessor p; p.setNonRealtime (exporting); p.prepareToPlay (rate, size);
        if (effects)
        {
            check (p.loadEffect (0, 0, StitchFx::makeDescription ("Saturation"), false).isEmpty() && p.loadEffect (2, 0, StitchFx::makeDescription ("Bode"), false).isEmpty(), "Two effects with latency");
            for (int b : { 0, 2 }) if (auto* x = p.parameters.getParameter (TriadProcessor::bandMixID (b))) x->setValueNotifyingHost (x->convertTo0to1 (bandMix));
        }
        Head h; auto out = timeTests::run (p, h, in, size); latency = p.getLatencySamples(); return out;
    };
    int none = 0, some = 0, same = 0;
    const auto plain = play (false, 100, false, block, none), dry = play (true, 0, true, block, some);
    check (none == 0 && some == 169, "Triad reports the slowest band (169 samples)");
    float off = 0; for (size_t i = 24000; i < plain.size(); ++i) off = juce::jmax (off, std::abs (dry[i] - plain[i - (size_t) some]));
    check (off < 1.0e-4f, "Low, mid and high come out together: the sum is the plain sound, only later by what is reported (" + juce::String (juce::Decibels::gainToDecibels (off), 0) + " dB apart)");
    const auto played = play (true, 100, false, block, same), exported = play (true, 100, true, block, same);
    check (fxTests::apart (played, exported) < 1.0e-6f, "An export is what was heard (" + juce::String (fxTests::apart (played, exported), 8) + ")");
}
inline void run() { knobsTurn(); exportsInLine(); std::cout << "PASS: knobs turn with their LFOs; bands in line on export" << std::endl; }
}
