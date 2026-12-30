#pragma once
// 944 to 948 (30 December 2026, 04:00): Time and Volume on and off at the top of Triad Time: "when we right click on it ... turn it off and on", "or maybe there's like a button under it with like an off and on look". A right-click works in all of them.
#include "Mock73.h"
namespace mock74
{
using namespace mock73; using mock68::Time68; using mock68::Song68;
inline void gifs (const juce::File& dir, const S& only)
{
    static const char* const names[] { "Right-click only", "On and Off under the name", "A power sign", "A small light", "A small switch" }; const int before = TriadTime::onOffWay;
    for (int way = 0; way < 5; ++way)
    {
        const int number = 944 + way; if (only.isNotEmpty() && ! only.contains (S (number))) continue; filmDither = "none"; TriadTime::onOffWay = way; Time68 s; s.t.setOn (0, true); s.t.setOn (1, true); s.t.setShape (TriadTime::timeEnvelope, 0, triad::timePresets::shape (3), false); s.t.setShape (TriadTime::volumeEnvelope, 0, triad::mod::duck (3, 4), false); { juce::MemoryBlock b; s.t.getStateInformation (b); s.t.setStateInformation (b.getData(), (int) b.getSize()); } pump (500);
        Song68 song; s.t.setPlayHead (&song); const R whole = s.w->getScreenBounds().toFloat(), view (whole.getX(), whole.getY(), 640, 400); Film m (dir, S (number) + " " + names[way], view, 900, { 420, 230 }); juce::AudioBuffer<float> buffer (2, 512); juce::MidiBuffer midi; double owed = 0; juce::Random r (4); double clock = 0;
        m.sound = [&] (double seconds) { owed += seconds * 48000.0; while (owed >= 512) { for (int i = 0; i < 512; ++i) { const double beat = std::fmod (clock * 2.0, 1.0) / 2.0; const float x = (float) (.75 * std::sin (tau * 52.0 * beat) * std::exp (-beat * 8) + .16 * (r.nextDouble() * 2 - 1)); clock += 1 / 48000.0; for (int c = 0; c < 2; ++c) buffer.setSample (c, i, x); } s.t.processBlock (buffer, midi); song.ppq += 512 / 48000.0 * 2.0; owed -= 512; } };
        const auto name = [&] (const char* word) { return one<juce::Button> (*s.w, [word] (juce::Button& q) { return q.getButtonText() == word; }); }; std::vector<juce::Button*> both; { std::function<void (juce::Component&)> walk_ = [&] (juce::Component& c) { if (auto* b = dynamic_cast<juce::Button*> (&c)) both.push_back (b); for (auto* x : c.getChildren()) walk_ (*x); }; walk_ (*s.w); } const auto sw = [&] (int e) { juce::Button* best = nullptr; const float x = mid (*name (e ? "VOLUME" : "TIME")).x; float near_ = 1e9f; for (auto* b : both) if (b->getName() == "onOff") if (const float d_ = std::abs (mid (*b).x - x); d_ < near_) { near_ = d_; best = b; } return best; };
        const auto right = [&] (P at, double t) { m.click (at, t, true); m.hold (.05); }; const P off (4, 3);
        m.hold (.8); right (mid (*name ("VOLUME")) + off, .8); m.hold (1.3); right (mid (*name ("VOLUME")) + off, .1); m.hold (1.0); if (way == 0) right (mid (*name ("TIME")) + off, .5); else m.click (mid (*sw (0)) + P (2, 2), .6); m.hold (1.7); if (way == 0) right (mid (*name ("TIME")) + off, .1); else m.click (mid (*sw (0)) + P (2, 2), .1); m.hold (1.2); s.t.setPlayHead (nullptr);
    }
    TriadTime::onOffWay = before;
}
}
