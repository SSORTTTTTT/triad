// V12: the new reverb, note values, Convolve's level, Multiband, and what rings on after a note.
#include "../Source/PluginProcessor.h"
#include "../Source/Verb.h"
#include <iostream>
using namespace ss;
namespace
{
constexpr double sr = 48000.0; int bad = 0;
void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl; if (! ok) ++bad; }
juce::String f1 (double v, int d = 1) { return juce::String (v, d); }
double db (double v) { return 20.0 * std::log10 (juce::jmax (1.0e-9, v)); }
double rms (const juce::AudioBuffer<float>& b, int a, int n) { n = juce::jmin (n, b.getNumSamples() - a); if (n <= 0) return 0; double e = 0; for (int ch = 0; ch < b.getNumChannels(); ++ch) { const double r = b.getRMSLevel (ch, a, n); e += r * r; } return std::sqrt (e / b.getNumChannels()); }
juce::AudioBuffer<float> hit (double secs, double f = 0, double fall = 40)       // noise, or a note, that dies away
{
    juce::AudioBuffer<float> b (2, (int) (secs * sr)); juce::Random r (5); for (int i = 0; i < b.getNumSamples(); ++i) { const double t = i / sr; const float v = (float) (0.5 * std::exp (-t * fall) * (f > 0 ? std::sin (juce::MathConstants<double>::twoPi * f * t) : r.nextDouble() * 2 - 1)); b.setSample (0, i, v); b.setSample (1, i, v); } return b;
}
// seconds until it has fallen by 60 dB, from the slope between -5 and -35
double t60 (const juce::AudioBuffer<float>& b, int from)
{
    std::vector<double> e; double s = 0; for (int i = b.getNumSamples(); --i >= from;) { for (int c = 0; c < 2; ++c) { const double v = b.getSample (c, i); s += v * v; } if (((i - from) % 480) == 0) e.push_back (s); } std::reverse (e.begin(), e.end()); int a = -1, z = -1; for (size_t i = 0; i < e.size(); ++i) { const double d = 10 * std::log10 (e[i] / e[0] + 1e-30); if (a < 0 && d < -5) a = (int) i; if (z < 0 && d < -35) z = (int) i; } return a < 0 || z <= a ? -1 : (z - a) * 0.01 * 2.0;
}
}
int v12EngineTests()
{
    bad = 0; std::cout << "V12 engine: the reverb" << std::endl;
    {
        for (int type = 0; type < 3; ++type) for (double T : { 0.6, 2.0, 5.0 })
        {
            verb::Settings v; v.type = type; v.seconds = T; v.highCut = 20000; v.lowCut = 5; v.movement = 0; v.diffusion = 0.6; juce::AudioBuffer<float> b = hit (0.05), w; b.setSize (2, (int) ((T * 1.2 + 0.5) * sr), true, true); verb::run (b, w, sr, v);
            juce::AudioBuffer<float> mid (w); for (int c = 0; c < 2; ++c) { juce::IIRFilter lp, hp; lp.setCoefficients (juce::IIRCoefficients::makeLowPass (sr, 1000)); hp.setCoefficients (juce::IIRCoefficients::makeHighPass (sr, 250)); lp.processSamples (mid.getWritePointer (c), mid.getNumSamples()); hp.processSamples (mid.getWritePointer (c), mid.getNumSamples()); }
            const double got = t60 (mid, (int) (0.06 * sr)); check (std::abs (got / T - 1) < 0.25, juce::String (type == 0 ? "Room" : type == 1 ? "Hall" : "Plate") + ": DECAY " + f1 (T) + " s rings " + f1 (got, 2) + " s");
        }
        // as loud with a short decay as with a long one, and with every size
        double lo = 1e9, hi = -1e9; juce::String s; for (int type = 0; type < 4; ++type) for (double T : { 0.5, 1.2, 4.0 }) { verb::Settings v; v.type = type; v.seconds = T; v.feedback = T / 5; juce::AudioBuffer<float> b (2, (int) (6 * sr)), w; juce::Random r (3); for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (c, i, 0.2f * (r.nextFloat() * 2 - 1)); verb::run (b, w, sr, v); const double d = db (rms (w, (int) (4.5 * sr), (int) sr) / rms (b, 0, b.getNumSamples())); lo = juce::jmin (lo, d); hi = juce::jmax (hi, d); s << f1 (d) << " "; }
        check (hi - lo < 9 && hi < 5 && lo > -8, "the reverb's level stays put whatever the type and decay (dB against what goes in): " + s);
        verb::Settings v; v.preMs = 200; juce::AudioBuffer<float> b = hit (0.02), w; b.setSize (2, (int) sr, true, true); verb::run (b, w, sr, v); check (db (w.getMagnitude (0, (int) (0.198 * sr))) < -90 && db (w.getMagnitude ((int) (0.2 * sr), (int) (0.1 * sr))) > -40, "PRE-DELAY: silence first, then the reverb");
        for (int type = 0; type < 4; ++type) { verb::Settings q; q.type = type; q.seconds = 20; q.feedback = 1; q.movement = 1; q.diffusion = 1; q.size = 1; q.rate = 10; q.freeze = type < 3; juce::AudioBuffer<float> c = hit (1.0), x; c.setSize (2, (int) (12 * sr), true, true); verb::run (c, x, sr, q); const double pk = x.getMagnitude (0, x.getNumSamples()); check (std::isfinite (pk) && pk < 4.0, juce::String ("everything turned up stays in bounds, type ") + juce::String (type) + ", peak " + f1 (db (pk)) + " dB"); }
        { auto fx = createEffect ("Reverb"); check (fx->modes.size() == 4 && fx->modes[3] == "Space" && ! fx->knobUsed (8) && fx->knobUsed (1), "Room, Hall, Plate, Space; Feedback only for Space"); fx->mode = 3; check (fx->knobUsed (8) && ! fx->knobUsed (1) && fx->knobName (5) == "DEPTH", "Space: Feedback, Depth and Rate"); juce::ValueTree old ("FX"); old.setProperty ("type", "Reverb", nullptr); old.setProperty ("p0", 0.6f, nullptr); old.setProperty ("p2", 0.2f, nullptr); auto was = createEffect ("Reverb"); was->fromTree (old); check (was->p (0) == 0.6f && was->p (2) == 0.2f && was->p (6) == 90.0f, "an older reverb opens"); }
        { Chain c; c.effects.push_back (createEffect ("Reverb")); auto x = hit (0.3); const auto t0 = juce::Time::getMillisecondCounterHiRes(); c.process (x, sr); std::cout << "        a reverb of " << f1 (x.getNumSamples() / sr) << " s takes " << f1 (juce::Time::getMillisecondCounterHiRes() - t0) << " ms" << std::endl; check (db (rms (x, (int) (1.0 * sr), 4800) / rms (x, 0, 4800)) > -48, "with its first settings it can be heard a second later: " + f1 (db (rms (x, (int) (1.0 * sr), 4800) / rms (x, 0, 4800))) + " dB"); }
    }
    std::cout << "V12 engine: note values" << std::endl;
    {
        Param q; q.timed = true; q.min = 10; q.max = 1000; q.unit = Unit::ms; q.note = Param::noteFrom (3, 0); q.followTempo (140); check (q.text() == "1/8" && std::abs (q.value - 214.2857f) < 0.01f, "1/8 at 140 is 214.3 ms");
        q.note = Param::noteFrom (2, 1); q.followTempo (120); check (q.text() == "1/4 dotted" && std::abs (q.value - 750.0f) < 0.01f, "1/4 dotted at 120 is 750 ms"); q.note = Param::noteFrom (4, 2); q.followTempo (120); check (q.text() == "1/16 triplet" && std::abs (q.value - 83.333f) < 0.01f, "1/16 triplet at 120 is 83.3 ms");
        { auto k = q; k.note = Param::noteFrom (2, 2); k.setNormalised (0); check (k.text() == "1/64 triplet", "the knob steps through them, shortest first"); k.note = Param::noteFrom (2, 1); k.setNormalised (1); check (k.note == 18 && k.text() == "1/1 dotted", "to 1/1 dotted"); } q.note = 0; q.value = 260; check (Param::noteName (q.nearestNote (120)) == "1/8", "260 ms at 120 is nearest to 1/8");
        int n = 0; for (auto& e : effectList()) { const auto fx = createEffect (e.name); for (auto& p : fx->params) n += p.timed; } check (n == 9, "every time and speed knob has them: Delay, Bode, Reverb (two), Chorus, Flanger, Phaser, Convolve, Hyper (" + juce::String (n) + ")");
        auto d = createEffect ("Delay"); d->params[0].note = Param::noteFrom (3, 0); d->followTempo (100); auto d2 = d->clone(); check (d2->params[0].note == Param::noteFrom (3, 0) && std::abs (d2->p (0) - 300.0f) < 0.01f, "saved with the effect");
    }
    std::cout << "V12 engine: Convolve and Multiband" << std::endl;
    for (int mode = 0; mode < 4; ++mode)
    {
        double lo = 1e9, hi = -1e9; juce::String s; for (double f : { 41.2, 55.0, 65.4, 82.4, 98.0, 110.0, 130.8, 164.8, 220.0, 329.6, 440.0 }) { juce::AudioBuffer<float> b (2, (int) (2.5 * sr)); for (int i = 0; i < b.getNumSamples(); ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, 0.25f * (float) std::sin (juce::MathConstants<double>::twoPi * f * i / sr)); auto fx = createEffect ("Convolve"); static_cast<ConvolveEffect&> (*fx).asBefore = true; fx->mode = mode; fx->params[0].value = 0.6f; fx->params[2].value = 1; const double in = rms (b, 0, b.getNumSamples()); fx->process (b, sr); const double d = db (rms (b, (int) (1.8 * sr), (int) (0.6 * sr)) / in); lo = juce::jmin (lo, d); hi = juce::jmax (hi, d); s << f1 (d) << " "; }
        check (hi - lo < 8 && hi < 5 && lo > -8, createEffect ("Convolve")->modes[mode] + " as it was in V12: bass notes come out about as loud as they go in (dB): " + s);
    }
    {
        auto lvl = [] (double in, float depth, float up, float down, int mode = 0) { auto fx = createEffect ("Multiband"); fx->typeChosen (mode == 0 ? 4 : mode); fx->params[0].value = depth; fx->params[2].value = up; fx->params[5].value = down; juce::AudioBuffer<float> b (2, (int) sr); for (int i = 0; i < b.getNumSamples(); ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, (float) (std::pow (10.0, in / 20) * std::sin (juce::MathConstants<double>::twoPi * 600 * i / sr))); fx->process (b, sr); return db (rms (b, 24000, 20000) * std::sqrt (2.0)); };
        check (std::abs (lvl (-12, 0, 1, 1) + 12) < 0.6 && std::abs (lvl (-45, 0, 1, 1) + 45) < 0.6, "DEPTH 0 changes nothing"); const double loud = lvl (-3, 1, 1, 1), quiet = lvl (-45, 1, 1, 1); check (loud < -8 && quiet > -32, "loud parts are held (-3 comes out at " + f1 (loud) + "), quiet ones lifted (-45 at " + f1 (quiet) + ")"); check (std::abs (lvl (-45, 1, 0, 0) + 45) < 0.6, "UPWARD 0 and DOWNWARD 0: nothing moves");
        auto fx = createEffect ("Multiband"); fx->params[6].value = 12; juce::AudioBuffer<float> b (2, (int) sr); for (int i = 0; i < b.getNumSamples(); ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, 0.05f * (float) std::sin (juce::MathConstants<double>::twoPi * 60 * i / sr)); auto w = b; fx->process (w, sr); fx->params[6].value = 0; fx->process (b, sr); check (std::abs (db (rms (w, 24000, 20000) / rms (b, 24000, 20000))) < 0.2, "HIGH's gain leaves the lows alone");
    }
    std::cout << "V12 engine: the Distortion's 16 modes" << std::endl;
    {
        auto proto = createEffect ("Distortion"); check (proto->modes.size() == 16, "16 modes");
        auto tone = [] (double f, float g) { juce::AudioBuffer<float> b (2, (int) (0.8 * sr)); for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (c, i, g * (float) (std::sin (juce::MathConstants<double>::twoPi * f * i / sr) * juce::jmin (1.0, i / 480.0))); return b; };
        std::vector<juce::AudioBuffer<float>> outs; juce::String lv; bool finite = true, level = true, still = true, more = true; double worst = 0;
        for (int m = 0; m < proto->modes.size(); ++m)
        {
            double rich[3] {};
            for (int k = 0; k < 3; ++k)
            {
                auto fx = createEffect ("Distortion"); fx->mode = m; fx->params[0].value = k == 2 ? 0.75f : k ? 0.9f : 0.15f; fx->params[1].value = 18000; auto b = tone (82.4, 0.9f); const double in = rms (b, 0, b.getNumSamples()); fx->process (b, sr); double dc = 0, pk = 0;
                for (int i = 0; i < b.getNumSamples(); ++i) { const float v = b.getSample (0, i); finite = finite && std::isfinite (v); dc += v; pk = juce::jmax (pk, (double) std::abs (v)); } dc /= b.getNumSamples(); const double d = db (rms (b, 0, b.getNumSamples()) / in); worst = juce::jmax (worst, std::abs (d)); level = level && std::abs (d) < 4 && pk < 4.0;
                // what is not the note itself
                double re = 0, im = 0, all = 0; const int a = 9600, n = (int) (sr / 82.4 * 40); for (int i = 0; i < n; ++i) { const double v = b.getSample (0, a + i) - (m == 10 ? 0 : dc), w = juce::MathConstants<double>::twoPi * 82.4 * i / sr; re += v * std::cos (w); im += v * std::sin (w); all += v * v; } const double main = 2 * (re * re + im * im) / n; rich[k] = db (std::sqrt (juce::jmax (0.0, all - main) / juce::jmax (1e-12, all)));
                if (k == 2) outs.push_back (b);
            }
            more = more && (m == 10 || rich[1] > rich[0] + 0.5); lv << (m ? ", " : "") << proto->modes[m] << " " << juce::roundToInt (rich[0]) << " to " << juce::roundToInt (rich[1]);
            auto q = createEffect ("Distortion"); q->mode = m; q->params[2].value = 0; q->params[1].value = 18000; auto c = tone (82.4, 0.5f), d0 = c; q->process (c, sr); for (int i = 4800; i < 9600; ++i) still = still && std::abs (c.getSample (0, i) - d0.getSample (0, i)) < 0.02f;
        }
        check (finite && level, "every mode comes out about as loud as it goes in (" + f1 (worst) + " dB at most)"); check (more, "DRIVE adds more in every mode (dB next to the note): " + lv); check (still, "MIX at 0: only the sound itself");
        double close = 1e9; juce::String pair; for (size_t a = 0; a < outs.size(); ++a) for (size_t b = a + 1; b < outs.size(); ++b) { double e = 0, s0 = 0; for (int i = 9600; i < 19200; ++i) { const double x = outs[a].getSample (0, i), y = outs[b].getSample (0, i); e += (x - y) * (x - y); s0 += x * x + y * y; } const double q = db (std::sqrt (2 * e / s0)); if (q < close) { close = q; pair = proto->modes[(int) a] + " / " + proto->modes[(int) b]; } }
        check (close > -30, "no two modes sound the same (closest: " + pair + ", " + juce::String (juce::roundToInt (close)) + " dB apart)");
        juce::ValueTree old ("FX"); old.setProperty ("type", "Distortion", nullptr); juce::String names; for (int k = 0; k < 5; ++k) { old.setProperty ("mode", k, nullptr); auto fx = createEffect ("Distortion"); fx->fromTree (old); names << fx->modes[fx->mode] << " "; } check (names == "Tube Hard Clip Diode 1 Sin Fold Rectify ", "projects from before open on the same kind: " + names);
        auto fx = createEffect ("Distortion"); fx->mode = 15; auto fy = createEffect ("Distortion"); fy->fromTree (fx->toTree()); check (fy->mode == 15, "a new mode is kept");
        {   // each more stack pushes harder
            double last = -1e9; bool up = true; juce::String q; for (int st : { 1, 4, 8, 16 }) { auto o = createEffect ("Distortion"); o->mode = 14; o->params[0].value = 0.0f; o->params[1].value = 18000; o->params[3].value = (float) st; auto b = tone (82.4, 0.5f); o->process (b, sr); double pk = 0; for (int i = 9600; i < 19200; ++i) pk = juce::jmax (pk, (double) std::abs (b.getSample (0, i))); const double sq = rms (b, 9600, 9600) / pk; up = up && sq > last - 1e-3; last = sq; q << st << ": " << f1 (sq, 3) << "  "; } check (up && last > 0.8, "Overdrive's STACK pushes it towards a square (rms / peak  " + q + ")"); check (! createEffect ("Distortion")->knobUsed (3), "only Overdrive has STACK");
        }
    }
    {
        WaveshaperEffect w; w.setNodes (WaveshaperEffect::startShape (1)); w.params[0].value = 0.0f; check (std::abs (w.transfer (0.3f) - 0.3f) < 0.001f, "Waveshaper: with only one shape, AMOUNT 0 is the sound as it was"); w.setShape (true, WaveshaperEffect::startShape (3)); const float a = w.transfer (0.5f); w.params[0].value = 1.0f; const float b = w.transfer (0.5f); w.params[0].value = 0.5f; check (std::abs (a - 0.707f) < 0.01f && std::abs (b - 1.0f) < 0.01f && std::abs (w.transfer (0.5f) - 0.5f * (a + b)) < 0.001f, "two shapes: AMOUNT slides from A into B"); auto c = w.clone(); check (std::abs (static_cast<WaveshaperEffect&> (*c).transfer (0.5f) - w.transfer (0.5f)) < 0.001f, "both are saved");
    }
    std::cout << "V12 engine: letting go" << std::endl;
    {
        SoundStitchProcessor p; p.setPlayConfigDetails (0, 2, sr, 256); p.prepareToPlay (sr, 256); Sound s; s.audio = hit (1.6, 110, 0.6); s.sampleRate = sr; s.name = "x"; s.analysis = analyse (s.audio, sr); p.setSoundForTests (1, s);
        auto& st = p.editSettings(); st.keyAuto = false; st.level = 2; st.amp.r = 20; st.voiceMode = 1; st.chainC.effects.push_back (createEffect ("Reverb")); st.chainC.effects.back()->params[1].value = 0.55f; p.pushInstrument(); p.renderNow(); auto r = p.getRenderedResult(); check (r->rings(), "a sound with a reverb has something that rings on");
        // PLAY OUT against the truth: the dry sound stopped by hand, then the reverb
        auto play = [&] (bool out, double hold, bool slow, double total = 3.0) { p.editSettings().playOut = out; p.pushInstrument(); p.setNonRealtime (! slow); juce::AudioBuffer<float> all (2, (int) (total * sr)); all.clear(); juce::MidiBuffer off; { juce::AudioBuffer<float> z (2, 256); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::allNotesOff (1), 0); for (int k = 0; k < 8; ++k) { p.processBlock (z, m); m.clear(); } } const int nOff = (int) (hold * sr); for (int at = 0; at + 256 <= all.getNumSamples(); at += 256) { juce::MidiBuffer m; if (at == 0) m.addEvent (juce::MidiMessage::noteOn (1, 60, 1.0f), 0); if (nOff >= at && nOff < at + 256) m.addEvent (juce::MidiMessage::noteOff (1, 60), nOff - at); juce::AudioBuffer<float> blk (2, 256); p.processBlock (blk, m); for (int c = 0; c < 2; ++c) all.copyFrom (c, at, blk, c, 0, 256); if (slow) juce::Thread::sleep (6); } return all; };
        const auto rung = play (true, 0.4, false); st.playOut = false; p.renderNow(); check (! p.getRenderedResult()->rings(), "CUT: nothing is kept ringing"); const auto cut = play (false, 0.4, false); st.playOut = true; p.renderNow();
        check (db (rms (cut, (int) (0.5 * sr), 9600)) < -90 && db (rms (rung, (int) (0.5 * sr), 9600)) > -45, "let go after 0.4 s: CUT is silent at 0.5 s, PLAY OUT still rings at " + f1 (db (rms (rung, (int) (0.5 * sr), 9600))) + " dB");
        juce::AudioBuffer<float> truth = hit (1.6, 110, 0.6); Pass ps; ps.stopAt = (int) (0.4 * sr); ps.stopLen = (int) (0.02 * sr); ps.apply (truth); auto fx = createEffect ("Reverb"); fx->params[1].value = 0.55f; truth.setSize (2, rung.getNumSamples(), true, true); fx->process (truth, sr); truth.applyGain (juce::Decibels::decibelsToGain (p.getSettings().outputDb)); int lag = 0; double bestC = -1; for (int d = -300; d <= 300; ++d) { double c = 0, a = 0, b = 0; for (int i = 20000; i < 70000; i += 3) { const double x = truth.getSample (0, i), y = rung.getSample (0, i + d); c += x * y; a += x * x; b += y * y; } c /= std::sqrt (a * b + 1e-20); if (c > bestC) { bestC = c; lag = d; } } check (bestC > 0.98, "and it's the reverb of what was really played (match " + f1 (bestC * 100, 2) + " %, " + juce::String (lag) + " samples)");
        check (db (rms (rung, (int) (2.4 * sr), 9600)) < db (rms (rung, (int) (0.5 * sr), 9600)) - 12, "it dies away");
        const auto live = play (true, 0.4, true); check (std::abs (db (rms (live, (int) (0.7 * sr), 9600) / rms (rung, (int) (0.7 * sr), 9600))) < 1.0, "played live the same tail takes over (" + f1 (db (rms (live, (int) (0.7 * sr), 9600) / rms (rung, (int) (0.7 * sr), 9600)), 2) + " dB apart)");
        float step = 0; for (const auto* b : { &rung, &live }) for (int i = (int) (0.38 * sr); i < (int) (0.8 * sr); ++i) step = juce::jmax (step, std::abs (b->getSample (0, i) - b->getSample (0, i - 1))); float before = 0; for (int i = (int) (0.1 * sr); i < (int) (0.38 * sr); ++i) before = juce::jmax (before, std::abs (rung.getSample (0, i) - rung.getSample (0, i - 1))); check (step < before * 1.6f, "no click where the note is let go");
        {   // a new note in MONO: the one before stops, its reverb goes on
            p.setNonRealtime (true); juce::AudioBuffer<float> blk (2, 4800); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::allNotesOff (1), 0); m.addEvent (juce::MidiMessage::noteOn (1, 60, 1.0f), 300); m.addEvent (juce::MidiMessage::noteOn (1, 63, 1.0f), 3000); p.processBlock (blk, m); check (p.activeVoicesForTests() == 2, "MONO: the next note doesn't cut the reverb of the one before"); for (int k = 0; k < 150; ++k) { juce::MidiBuffer e; if (k == 0) { e.addEvent (juce::MidiMessage::noteOff (1, 60), 0); e.addEvent (juce::MidiMessage::noteOff (1, 63), 0); } p.processBlock (blk, e); } check (p.activeVoicesForTests() == 0, "and every voice is free again in the end"); }
        {   // many quick notes: nothing breaks, nothing grows
            p.setNonRealtime (false); juce::AudioBuffer<float> blk (2, 512); float pk = 0; for (int k = 0; k < 400; ++k) { juce::MidiBuffer e; if (k % 4 == 0) e.addEvent (juce::MidiMessage::noteOn (1, 48 + (k * 7) % 24, 0.9f), 10); if (k % 4 == 2) e.addEvent (juce::MidiMessage::noteOff (1, 48 + ((k - 2) * 7) % 24), 99); p.processBlock (blk, e); pk = juce::jmax (pk, blk.getMagnitude (0, 512)); if (k % 8 == 0) juce::Thread::sleep (3); } check (std::isfinite (pk) && pk < 8.0f, "a hundred quick notes, peak " + f1 (db (pk)) + " dB"); }
        st.chainC.effects.back()->params[3].note = Param::noteFrom (3, 0); p.setBpmForTests (90); p.renderNow(); check (p.getSettings().chainC.usesTempo(), "a note value makes the sound follow the tempo");
    }
    return bad;
}
