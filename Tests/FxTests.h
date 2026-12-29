#pragma once
#include "Waiting.h"
#include "../Source/Stitch/StitchFx.h"
#include "TimeTests.h"

// Sound Stitch's effects built into Triad (0.24.0). That they sound like Sound Stitch's is LiveFxTests' job; here: every one
// loads, plays, is moved by an LFO, is saved and reopened, and its window works.
namespace fxTests
{
using timeTests::Head;
inline void check (bool ok, const juce::String& what) { require (ok, what.toRawUTF8()); }
// Something like music: a low note, a chord and hits.
inline std::vector<float> music (size_t n)
{
    std::vector<float> v (n); juce::Random r (5);
    for (size_t i = 0; i < n; ++i)
    {
        const double t = (double) i / 48000.0, hit = std::exp (-(double) (i % 12000) / 1500.0);
        v[i] = (float) (0.2 * std::sin (t * 345.6) + 0.1 * std::sin (t * 1382.0) + 0.08 * std::sin (t * 1741.0) + hit * 0.25 * (r.nextFloat() * 2 - 1));
    }
    return v;
}
inline float rms (const std::vector<float>& v, size_t from = 0) { double s = 0; for (size_t i = from; i < v.size(); ++i) s += v[i] * v[i]; return (float) std::sqrt (s / juce::jmax (1.0, (double) v.size() - (double) from)); }
inline float apart (const std::vector<float>& a, const std::vector<float>& b, size_t from = 0) { float d = 0; for (size_t i = from; i < juce::jmin (a.size(), b.size()); ++i) d = juce::jmax (d, std::abs (a[i] - b[i])); return d; }
template <typename Kind> void findAll (juce::Component& c, std::vector<Kind*>& list) { for (auto* child : c.getChildren()) { if (auto* k = dynamic_cast<Kind*> (child)) list.push_back (k); findAll (*child, list); } }

inline void run()
{
    constexpr double rate = 48000.0; constexpr int block = 512;
    const auto in = music (48000);
    juce::StringArray listed; for (const auto& g : StitchFx::groups()) listed.addArray (g.second);
    auto made = triad::live::names(); auto a = listed, b = made; a.sort (false); b.sort (false);
    check (a == b && listed.size() == 17, "All 17 effects are listed, each once");
    std::set<int> ids; for (const auto& d : TriadBuiltInFormat::effects()) { ids.insert (d.uniqueId); check (d.pluginFormatName == TriadTime::formatName && d.category.startsWith ("Fx"), d.name + " is described like Triad Time"); }
    check (ids.size() == 18, "Every built-in effect has an ID of its own");
    for (const auto& name : listed)
    {
        const auto say = [&] (const juce::String& s) { return name + ": " + s; };
        TriadProcessor p; p.prepareToPlay (rate, block);
        while (p.getBandCount() > 1) p.removeBand (p.getBandCount() - 1);
        const auto error = p.loadEffect (0, 0, StitchFx::makeDescription (name), false);
        auto* fx = dynamic_cast<StitchFx*> (p.getHostedEffect (0, 0));
        check (error.isEmpty() && fx != nullptr && p.getSlotInfo (0, 0).name == name, say ("loads into a band") + " " + error);
        const auto knobs = p.getEffectParameters (0, 0);
        std::set<juce::String> names; for (const auto& k : knobs) names.insert (k.second);
        check ((int) knobs.size() == fx->numKnobs() && names.size() == knobs.size(), say ("each of its knobs can be linked, under a name of its own"));
        Head head; const auto out = timeTests::run (p, head, in, block);
        float peak = 0; bool finite = true; for (float v : out) { finite = finite && std::isfinite (v); peak = juce::jmax (peak, std::abs (v)); }
        check (finite && peak < 4.0f && rms (out, 24000) > 0.01f, say ("plays") + " (peak " + juce::String (peak, 2) + ", level " + juce::String (rms (out, 24000), 3) + ")");
        check (p.getSlotInfo (0, 0).reportedLatency == fx->getLatencySamples(), say ("Triad knows its latency"));
        // Everything set by hand, then the project saved and opened again.
        juce::Random r (name.hashCode());
        if (const int m = fx->face().modes().size(); m > 1) fx->chooseMode (m - 1);
        for (int i = 0; i < fx->numKnobs(); ++i) if (! fx->face().knobToggle (i)) fx->moveKnob (i, 0.2f + 0.6f * r.nextFloat());
        int timed = -1; for (int i = 0; i < fx->numKnobs(); ++i) if (fx->face().knobTimed (i)) timed = i;
        if (timed >= 0) fx->setNote (timed, 9);
        if (name == "Convolve") fx->chooseSpace (3);
        if (name == "EQ") { fx->chooseExtra (0); fx->face().set (6, 0.7f); fx->pictureEdited(); }
        if (name == "Waveshaper") { fx->chooseMode (fx->face().modes().indexOf ("Drawn")); fx->chooseExtra (2); }
        juce::MemoryBlock project; p.getStateInformation (project);
        TriadProcessor again; again.prepareToPlay (rate, block); again.setStateInformation (project.getData(), (int) project.getSize());
        waiting::pump (200);
        auto* back = dynamic_cast<StitchFx*> (again.getHostedEffect (0, 0)); fx->follow();
        check (back != nullptr && back->face().mode() == fx->face().mode(), say ("reopens with its type"));
        for (int i = 0; i < fx->numKnobs(); ++i)
            check (std::abs (back->knob (i).getValue() - fx->knob (i).getValue()) < 1.0e-5f && back->note (i) == fx->note (i) && std::abs (back->face().get (i) - fx->face().get (i)) < 2.0e-3f,
                     say ("reopens with " + knobs[(size_t) i].second + " where it was") + " (" + juce::String (fx->knob (i).getValue(), 4) + " / " + juce::String (back->knob (i).getValue(), 4)
                          + ", shown " + juce::String (fx->face().get (i), 4) + " / " + juce::String (back->face().get (i), 4) + ")");
        check (back->face().spaceName() == fx->face().spaceName() && back->face().save().toXmlString() == fx->face().save().toXmlString(), say ("reopens with everything else"));
        {   // ... and sounds the same as the one saved, started afresh
            StitchFx one (name), two (name); juce::MemoryBlock state; fx->getStateInformation (state);
            one.setStateInformation (state.getData(), (int) state.getSize()); state.reset(); one.getStateInformation (state); two.setStateInformation (state.getData(), (int) state.getSize());
            StitchFx fresh (name); juce::MemoryBlock plain;
            for (auto* f : { &one, &two, &fresh }) { f->setNonRealtime (true); f->setRateAndBufferSizeDetails (rate, block); f->prepareToPlay (rate, block); }
            Head h1, h2, h3; const auto x = timeTests::run (one, h1, in, block), y = timeTests::run (two, h2, in, 333), z = timeTests::run (fresh, h3, in, block);
            check (apart (x, y) < 0.02f, say ("sounds the same after saving and in blocks of another size") + " (" + juce::String (apart (x, y), 5) + ")");
            check (apart (x, z) > 0.005f, say ("what was set is heard"));
        }
        // An LFO on its first knob that does something: the sound changes, nothing breaks, and the DAW never sees the knob.
        for (int i = 0; i < p.getParameters().size(); ++i) check (! names.count (p.getParameters()[i]->getName (60)) || p.getParameters()[i]->getName (60) == "Mix", say ("its knobs are not offered to the DAW"));
        {
            const int main = juce::jmax (0, fx->face().mainKnob()); const float before = fx->knob (main).getValue();
            const int lfo = p.addLfo (0); p.setLfoShape (0, lfo, triad::mod::Shape { { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 0.0f } }, false); const int route = p.addRoute (0, lfo, knobs[(size_t) main].first); p.setRouteAmount (0, route, 0.5f);
            Head h; float low = 1, high = 0; juce::AudioBuffer<float> audio (2, block); juce::MidiBuffer midi; p.setPlayHead (&h); bool good = true;
            for (size_t at = 0; at + block <= in.size(); at += block)
            {
                for (int ch = 0; ch < 2; ++ch) audio.copyFrom (ch, 0, in.data() + at, block);
                p.processBlock (audio, midi); h.advance (block);
                low = juce::jmin (low, fx->knob (main).getValue()); high = juce::jmax (high, fx->knob (main).getValue()); good = good && std::isfinite (audio.getMagnitude (0, block)) && audio.getMagnitude (0, block) < 8.0f;
            }
            p.setPlayHead (nullptr); juce::ignoreUnused (before);
            check (route >= 0 && high - low > 0.05f && good, say ("an LFO moves " + knobs[(size_t) main].second) + " (" + juce::String (low, 2) + " to " + juce::String (high, 2) + ")");
            fx->follow(); check (std::abs (fx->face().get (main) - fx->knob (main).getValue()) < 1.0e-3f || fx->note (main) > 0, say ("its picture follows the LFO"));
            p.removeRoute (0, route);
        }
        // Its window: every type, opened, painted and closed; a knob turned there.
        {
            std::unique_ptr<juce::AudioProcessorEditor> window (fx->createEditorIfNeeded());
            check (window != nullptr && window->getWidth() >= 500 && window->getHeight() >= 200 && window->getWidth() <= 1100 && window->getHeight() <= 640, say ("has a window"));
            for (int m = 0; m < juce::jmax (1, fx->face().modes().size()); m += juce::jmax (1, fx->face().modes().size() / 6))
            {
                if (fx->face().modes().size() > 1) fx->chooseMode (m);
                waiting::pump (50);
                const auto shot = window->createComponentSnapshot (window->getLocalBounds()); int lit = 0;
                for (int y = 0; y < shot.getHeight(); y += 3) for (int x = 0; x < shot.getWidth(); x += 3) lit += shot.getPixelAt (x, y).getBrightness() > 0.25f ? 1 : 0;
                check (lit > 60, say ("its window is drawn"));
                std::vector<juce::Slider*> sliders; findAll (*window, sliders);
                for (auto* s : sliders) if (s->isVisible()) for (auto* t : sliders) if (t != s && t->isVisible()) check (! s->getBounds().intersects (t->getBounds()), say ("its knobs do not overlap"));
                for (auto* s : sliders) if (s->isVisible()) check (window->getLocalBounds().contains (s->getBounds()), say ("its knobs fit in the window"));
            }
            std::vector<juce::Slider*> sliders; findAll (*window, sliders);
            for (auto* s : sliders)
                if (s->isVisible())
                {
                    const double to = s->proportionOfLengthToValue (0.62); s->setValue (to, juce::sendNotificationSync); fx->follow(); int hit = 0;
                    for (int i = 0; i < fx->numKnobs(); ++i) if (std::abs (fx->knob (i).getValue() - 0.62f) < 2.0e-3f) ++hit;
                    if (timed >= 0 && s->getName() == fx->face().knobName (timed) && fx->note (timed) > 0) hit = fx->note (timed) == fx->face().noteAt (timed, 0.62f, 9) ? 1 : 0;   // (0.29.0: with a note value it goes from one to the next)
                    check (hit > 0, say ("turning " + s->getName() + " in its window turns the knob"));
                }
        }
        std::cout << "  " << name << ": " << fx->numKnobs() << " knobs, " << juce::jmax (1, fx->face().modes().size()) << " types, latency " << fx->getLatencySamples() << std::endl;
    }
    // ---- Note values: the knob follows the song's tempo; an LFO still moves it from there --------------------------------------
    {
        StitchFx d ("Delay"); d.setRateAndBufferSizeDetails (rate, block); d.prepareToPlay (rate, block);
        const int quarter = triad::live::Face::noteNames().indexOf ("1/4") + 1; check (quarter > 0, "There is a quarter note");
        d.setNote (0, quarter); Head h; h.bpm = 120.0; timeTests::run (d, h, in, block); d.follow();
        check (std::abs (d.face().plain (0, d.face().get (0), 0, 120.0) - 500.0f) < 3.0f, "Delay at 1/4 and 120 BPM: 500 ms");
        h.bpm = 150.0; timeTests::run (d, h, in, block); d.follow();
        check (std::abs (d.face().plain (0, d.face().get (0), 0, 120.0) - 400.0f) < 3.0f, "The tempo changes to 150: 400 ms");
        d.moveKnob (0, 0.5f); check (d.note (0) == 0, "Turned by hand, it lets go of the note value");
    }
    // ---- Convolve makes its spaces beside the window and the sound -----------------------------------------------------------
    {
        const auto then = juce::Time::getMillisecondCounterHiRes();
        std::vector<std::unique_ptr<StitchFx>> many;
        for (int i = 0; i < 12; ++i)
        {
            many.push_back (std::make_unique<StitchFx> ("Convolve")); auto& c = *many.back();
            c.chooseMode (2); c.chooseSpace (i % c.face().spaces().size()); c.setRateAndBufferSizeDetails (rate, block); c.prepareToPlay (rate, block);
        }
        const auto took = juce::Time::getMillisecondCounterHiRes() - then;
        check (took < 1500.0, "12 plates (up to half a second of work each) load without holding up the window (" + juce::String (took, 0) + " ms)");
        // Playing: the dry sound at once, the space as soon as it is there.
        auto& c = *many.front(); c.moveKnob (2, 1.0f); juce::MidiBuffer midi; juce::AudioBuffer<float> audio (2, block); bool rang = false; double waited = 0;
        for (int k = 0; k < 3000 && ! rang; ++k)
        {
            audio.clear(); if (k % 40 == 0) for (int ch = 0; ch < 2; ++ch) audio.setSample (ch, 0, 0.8f);
            c.processBlock (audio, midi); rang = k % 40 > 4 && audio.getMagnitude (0, block) > 1.0e-4f; juce::Thread::sleep (5); waited += 5;
        }
        check (rang, "...and its space comes in while it plays"); std::cout << "  12 Convolves loaded in " << juce::String (took, 0) << " ms; the first space rang after about " << waited << " ms" << std::endl;
        // A bounce started straight after loading has the space from its first sample.
        StitchFx b ("Convolve"); b.chooseMode (2); b.moveKnob (2, 1.0f); b.setNonRealtime (true); b.setRateAndBufferSizeDetails (rate, block); b.prepareToPlay (rate, block);
        std::vector<float> hit (24000); hit[0] = 0.8f; Head h; const auto out = timeTests::run (b, h, hit, block);
        check (rms (out, 4800) > 1.0e-5f, "A bounce waits for the space (" + juce::String (rms (out, 4800), 6) + ")");
        // Closed while a space is being made for it.
        StitchFx last ("Convolve"); last.chooseMode (2); last.prepareToPlay (rate, block); last.chooseSpace (5);
    }
    // ---- The effect menu lists them in one folder -----------------------------------------------------------------------------
    {
        TriadProcessor p; p.prepareToPlay (rate, block);
        check (p.loadEffect (0, 0, StitchFx::makeDescription ("Reverb"), false).isEmpty() && p.loadEffect (0, 1, StitchFx::makeDescription ("Bode"), false).isEmpty(), "Two of them in one band");
        check (p.getLatencySamples() == dynamic_cast<StitchFx*> (p.getHostedEffect (0, 1))->getLatencySamples() && p.getLatencySamples() > 0, "Bode's latency is reported to the DAW");
    }
    // ---- Flanger: Through-zero needs 2.6 ms, Classic none; Triad and the DAW follow the choice, and a project opens with it --------------
    {
        TriadProcessor p; p.prepareToPlay (rate, block); check (p.loadEffect (0, 0, StitchFx::makeDescription ("Flanger"), false).isEmpty(), "A flanger"); auto* f = dynamic_cast<StitchFx*> (p.getHostedEffect (0, 0)); const int wait = juce::roundToInt (rate * 0.0026);
        check (f->getLatencySamples() == 0 && p.getLatencySamples() == 0, "Classic: no latency"); f->chooseMode (1); waiting::pump (200); check (f->getLatencySamples() == wait && p.getLatencySamples() == wait, "Through-zero: 2.6 ms, told to the DAW (" + juce::String (p.getLatencySamples()) + ")");
        juce::MemoryBlock saved; f->getStateInformation (saved); f->chooseMode (0); waiting::pump (200); check (p.getLatencySamples() == 0, "Back to Classic: none"); f->setStateInformation (saved.getData(), (int) saved.getSize()); waiting::pump (200); check (p.getLatencySamples() == wait, "Opened with Through-zero");
    }
    std::cout << "PASS: built-in effects" << std::endl;
}
}
