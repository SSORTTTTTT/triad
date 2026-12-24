// V11: the sound engine's new parts (the Bode's BLUR, the drawn waveshaper).
#include "../Source/Effects.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>
using namespace ss;
namespace
{
constexpr double sr = 48000.0;
int bad = 0;
void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl; if (! ok) ++bad; }
juce::AudioBuffer<float> sine (double f, double secs, float lvl = 0.5f)
{
    juce::AudioBuffer<float> b (2, (int) (secs * sr));
    for (int i = 0; i < b.getNumSamples(); ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, lvl * (float) std::sin (juce::MathConstants<double>::twoPi * f * i / sr));
    return b;
}
double tone (const juce::AudioBuffer<float>& b, double f, int a, int n)
{
    double c = 0, s = 0;
    for (int i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * i / n), v = b.getSample (0, a + i) * w; c += v * std::cos (juce::MathConstants<double>::twoPi * f * i / sr); s += v * std::sin (juce::MathConstants<double>::twoPi * f * i / sr); }
    return 20.0 * std::log10 (4.0 * std::sqrt (c * c + s * s) / n + 1.0e-9);
}
struct Spread { double energy, centreMs, widthMs; };
Spread spreadOf (const juce::AudioBuffer<float>& b, int from)
{
    double e = 0, c = 0, w = 0;
    for (int i = 0; i < b.getNumSamples(); ++i) { const double v = b.getSample (0, i); e += v * v; c += v * v * i; }
    c /= juce::jmax (1.0e-12, e);
    for (int i = 0; i < b.getNumSamples(); ++i) { const double v = b.getSample (0, i); w += v * v * (i - c) * (i - c); }
    return { e, (c - from) / sr * 1000.0, std::sqrt (w / juce::jmax (1.0e-12, e)) / sr * 1000.0 };
}
juce::AudioBuffer<float> bode (juce::AudioBuffer<float> b, float shift, float spread, float mix, float blur, float delay, float fb, float drift = 0.0f)
{
    Chain c; c.effects.push_back (createEffect ("Bode"));
    const float v[] { shift, spread, mix, blur, delay, fb, drift };
    for (size_t i = 0; i < 7; ++i) c.effects[0]->params[i].value = v[i];
    c.process (b, sr);
    return b;
}
}
// a file through the Bode, everything but BLUR at zero (to compare with a recording)
int bodeFile (const juce::String& in, const juce::String& out, float blur, float cutoff = 0.0f)   // (with a cutoff: the diffuser instead, blur = its stages)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File (in))); if (r == nullptr) return 1;
    juce::AudioBuffer<float> b (2, (int) r->lengthInSamples); r->read (&b, 0, b.getNumSamples(), 0, true, true);
    auto fx = createEffect ("Bode"); const float v[] { 0, 0, 1, blur, 0, 0, 0 }; for (size_t i = 0; i < 7; ++i) fx->params[i].value = v[i];
    if (cutoff > 0.0f) { int m = 0; for (int i = 0; i < (int) filters::types().size(); ++i) if (filters::isDiffuser (i)) m = i; filters::run (m, b, r->sampleRate, cutoff, 0.0f, 0.0f, blur); }
    else fx->process (b, r->sampleRate);
    juce::File f (out); f.deleteFile(); juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), r->sampleRate, 2, 16, {}, 0)); w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    return 0;
}
int v11EngineTests()
{
    bad = 0;
    std::cout << "V11 engine: Bode" << std::endl;
    {
        auto fx = createEffect ("Bode");
        check (fx->params[3].name == "BLUR" && fx->mainKnob == 3 && fx->knobOrder[0] == 3, "BLUR is there, first, and the main knob");
        // blur: the same energy, spread out in time; more with every turn of the knob
        juce::AudioBuffer<float> click (2, (int) sr); click.clear(); for (int c = 0; c < 2; ++c) for (int k = -40; k <= 40; ++k) { const double x = k * 2.0 * 15000.0 / sr; click.setSample (c, 100 + k, (float) ((k == 0 ? 1.0 : std::sin (juce::MathConstants<double>::pi * x) / (juce::MathConstants<double>::pi * x)) * (0.5 + 0.5 * std::cos (juce::MathConstants<double>::pi * k / 41.0)))); }   // a click with everything up to 15 kHz
        const double was0 = spreadOf (click, 100).energy;
        const struct { float blur; double centre, width; } want[] { { 0.0f, 0.0, 0.05 }, { 0.25f, 3.4, 2.4 }, { 0.5f, 8.8, 4.4 }, { 0.75f, 18.0, 7.3 }, { 1.0f, 30.3, 11.8 } };   // measured on the reference sounds (24 Dec)
        for (const auto& w : want)
        {
            const auto s = spreadOf (bode (click, 0, 0, 1, w.blur, 0, 0), 100);
            std::cout << "        blur " << w.blur << ": energy " << s.energy / was0 << ", centre " << s.centreMs << " ms, spread " << s.widthMs << " ms" << std::endl;
            check (std::abs (s.energy / was0 - 1.0) < 0.03 && std::abs (s.centreMs - w.centre) < 0.4 + w.centre * 0.12 && std::abs (s.widthMs - w.width) < 0.3 + w.width * 0.2, "  smeared as far as the reference, no louder, no duller");
        }
        // the shifter in the loop: each repeat 100 Hz higher, the mirror image (the other sideband) far below
        const auto o = bode (sine (50, 3.0), 100, 0, 1, 0, 20, 0.5f);
        const double a = tone (o, 150, 48000, 48000), b2 = tone (o, 250, 48000, 48000), c = tone (o, 350, 48000, 48000), m = tone (o, 50, 48000, 48000);
        std::cout << "        150 Hz " << a << " dB, 250 Hz " << b2 << " dB, 350 Hz " << c << " dB, left over at 50 Hz " << m << " dB" << std::endl;
        check (std::abs (a + 6.0) < 0.5 && std::abs (b2 + 12.0) < 0.5 && std::abs (c + 18.0) < 0.7, "shift + feedback: 50 Hz becomes 150, 250, 350 Hz, each 6 dB down");
        check (m < -60.0, "nothing left at the old frequency");
        {   // drift: the pitch wanders and quivers a little (wow and flutter); without it nothing moves
            auto wobble = [&] (float dr) { const auto q = bode (sine (440, 3.0), 0, 0, 1, 0.5f, 0, 0, dr); double lo = 1e9, hi = 0; int last = -1; double prev = 0; for (int i = 48000; i < 130000; ++i) { const double v = q.getSample (0, i); if (prev < 0 && v >= 0) { const double at = i - v / (v - prev); if (last >= 0) {} static double la = 0; if (last >= 0) { const double f = sr / (at - la); lo = juce::jmin (lo, f); hi = juce::jmax (hi, f); } la = at; last = i; } prev = v; } return 1200.0 * std::log2 (hi / lo); };
            const double still = wobble (0.0f), moving = wobble (1.0f);
            std::cout << "        drift off: " << still << " cents of movement, full: " << moving << " cents" << std::endl;
            check (still < 1.0 && moving > 8.0 && moving < 120.0, "DRIFT makes the pitch wander, at zero it is perfectly still");
        }
        // it can't run away
        const auto z = bode (sine (55, 2.0, 0.9f), 7, 1, 1, 1, 60, 0.95f);
        std::cout << "        most feedback, most blur: peak " << z.getMagnitude (0, z.getNumSamples()) << ", end " << z.getMagnitude (z.getNumSamples() - 4800, 4800) << ", " << z.getNumSamples() / sr << " s" << std::endl;
        check (z.getMagnitude (0, z.getNumSamples()) < 2.6f && z.getMagnitude (z.getNumSamples() - 4800, 4800) < z.getMagnitude (0, z.getNumSamples()) * 0.02f, "full feedback stays in bounds and dies away");
        // older presets: no blur, no delay, no feedback, so exactly the old sound
        juce::ValueTree old ("FX"); old.setProperty ("type", "Bode", nullptr); old.setProperty ("p0", 40.0f, nullptr); old.setProperty ("p1", 0.0f, nullptr); old.setProperty ("p2", 1.0f, nullptr);
        auto was = createEffect ("Bode"); was->fromTree (old);
        check (was->p (3) == 0.0f && was->p (4) == 0.0f && was->p (5) == 0.0f && was->tailSeconds() == 0.0, "a Bode saved before V11 loads without them");
        auto copy = fx->clone(); check (copy->p (3) == fx->p (3), "a new one keeps its blur when copied");
        const auto t0 = juce::Time::getMillisecondCounterHiRes(); bode (sine (50, 4.0), 12, .2f, .5f, .5f, 80, .5f);
        std::cout << "        4 s of sound took " << juce::Time::getMillisecondCounterHiRes() - t0 << " ms" << std::endl;
    }
    std::cout << "V11 engine: Utility" << std::endl;
    {
        auto run = [&] (std::vector<std::pair<int, float>> set, juce::AudioBuffer<float> b) { auto u = createEffect ("Utility"); for (auto& [i, v] : set) u->params[(size_t) i].value = v; u->process (b, sr); return b; };
        juce::AudioBuffer<float> st (2, 96000); for (int i = 0; i < 96000; ++i) { st.setSample (0, i, 0.4f * (float) std::sin (juce::MathConstants<double>::twoPi * 50 * i / sr)); st.setSample (1, i, 0.4f * (float) std::sin (juce::MathConstants<double>::twoPi * 800 * i / sr)); }
        auto same = run ({}, st); double diff = 0; for (int i = 0; i < 96000; ++i) diff = juce::jmax (diff, (double) std::abs (same.getSample (0, i) - st.getSample (0, i))); check (diff < 1.0e-4, "a new Utility changes nothing");
        check (std::abs (run ({ { 7, 1.0f } }, st).getSample (0, 480 + 240) + st.getSample (0, 720)) < 1.0e-4f && std::abs (run ({ { 7, 1.0f } }, st).getSample (1, 700) - st.getSample (1, 700)) < 1.0e-4f, "flip left turns only the left over");
        check (std::abs (run ({ { 8, 1.0f } }, st).getSample (1, 700) + st.getSample (1, 700)) < 1.0e-4f, "flip right turns only the right over");
        check (tone (run ({ { 4, 400.0f } }, st), 50, 24000, 48000) < tone (st, 50, 24000, 48000) - 30.0, "high pass at 400 Hz takes 50 Hz out");
        auto mb = run ({ { 5, 300.0f } }, st); auto diffTone = [&] (const juce::AudioBuffer<float>& b, double f) { juce::AudioBuffer<float> s (1, b.getNumSamples()); for (int i = 0; i < b.getNumSamples(); ++i) s.setSample (0, i, b.getSample (0, i) - b.getSample (1, i)); return tone (s, f, 24000, 48000); };
        check (diffTone (mb, 50) < diffTone (st, 50) - 40.0 && std::abs (diffTone (mb, 800) - diffTone (st, 800)) < 0.5, "mono bass at 300 Hz: 50 Hz is mono, 800 Hz keeps its width");
        auto half = run ({ { 4, 400.0f }, { 6, 0.0f } }, st); check (std::abs (half.getSample (0, 5000) - st.getSample (0, 5000)) < 1.0e-5f, "mix at 0 is the sound untouched");
        juce::ValueTree old ("FX"); old.setProperty ("type", "Utility", nullptr); old.setProperty ("p0", 3.0f, nullptr); auto was = createEffect ("Utility"); was->fromTree (old); check (was->p (3) == 20000.0f && was->p (4) == 20.0f && was->p (6) == 1.0f, "older Utilities load as they were");
    }
    std::cout << "V11 engine: Filter types" << std::endl;
    {
        const auto& ts = filters::types();
        std::cout << "        " << ts.size() << " types" << std::endl;
        juce::Random rnd (5); juce::AudioBuffer<float> in (2, 24000); for (int i = 0; i < 24000; ++i) for (int c = 0; c < 2; ++c) in.setSample (c, i, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 55 * i / sr) + 0.2f * (rnd.nextFloat() * 2 - 1));
        juce::StringArray wrong, silent; double worst = 0; juce::String slow;
        for (int t = 0; t < (int) ts.size(); ++t)
            for (float cut : { 40.0f, 400.0f, 9000.0f }) for (float r : { 0.0f, 1.0f }) for (float sh : { 0.0f, 0.5f, 1.0f })
            {
                auto b = in; const auto t0 = juce::Time::getMillisecondCounterHiRes(); filters::run (t, b, sr, cut, r, 0.6f, sh); const double ms = juce::Time::getMillisecondCounterHiRes() - t0; if (ms > worst) { worst = ms; slow = ts[(size_t) t].name; }
                const float pk = b.getMagnitude (0, 24000); bool fine = std::isfinite (pk) && pk <= 0.7f * (ts[(size_t) t].shape == "BOOST" ? 9.1f : 2.05f); float endPk = b.getMagnitude (20000, 4000); if (! fine) wrong.addIfNotAlreadyThere (ts[(size_t) t].name);
                if (cut == 400.0f && r == 0.0f && endPk < 0.004f) silent.addIfNotAlreadyThere (ts[(size_t) t].name);
            }
        check (wrong.isEmpty(), "every type at every extreme stays finite and in bounds" + (wrong.isEmpty() ? juce::String() : ": " + wrong.joinIntoString (", ")));
        check (silent.isEmpty(), "none of them goes silent" + (silent.isEmpty() ? juce::String() : ": " + silent.joinIntoString (", ")));
        std::cout << "        slowest: " << slow << ", " << worst << " ms for half a second" << std::endl;
        { double most = 0; juce::String which; for (int t = 0; t < (int) ts.size(); ++t) { const auto t0 = juce::Time::getMillisecondCounterHiRes(); (void) filters::response (t, 300.0f, 0.5f, 0.6f, 1.0f, 301); const double ms = juce::Time::getMillisecondCounterHiRes() - t0; if (t > 4 && ms > most) { most = ms; which = ts[(size_t) t].name; } }
          std::cout << "        the filter's line: at most " << most << " ms (" << which << ")" << std::endl; check (most < 60.0, "the filter's line is worked out fast enough to follow a knob"); }
        auto find = [&] (const juce::String& n) { for (int i = 0; i < (int) ts.size(); ++i) if (ts[(size_t) i].name == n) return i; return -1; };
        auto dbAt = [&] (const juce::String& n, double f, float cut, float r = 0.0f, float sh = 0.0f) { const auto v = filters::response (find (n), cut, r, sh, 1.0f, 241); return 20.0 * std::log10 (v[(size_t) juce::roundToInt (std::log10 (f / 20.0) / 3.0 * 240.0)] + 1.0e-9); };
        for (int db : { 6, 12, 18, 24 }) { const double lo = dbAt ("Low " + juce::String (db), 4000, 1000), hi = dbAt ("High " + juce::String (db), 250, 1000), pass = dbAt ("Low " + juce::String (db), 100, 1000); std::cout << "        " << db << " dB: two octaves out " << lo << " / " << hi << " dB, passband " << pass << std::endl; check (std::abs (lo + 2 * db) < 3.5 && std::abs (hi + 2 * db) < 3.5 && std::abs (pass) < 0.5, "Low / High " + juce::String (db) + " fall " + juce::String (db) + " dB an octave"); }
        check (dbAt ("Notch 12", 1000, 1000) < -18.0 && std::abs (dbAt ("Notch 12", 100, 1000)) < 1.0, "the notch cuts its own frequency only");
        check (dbAt ("Band 24", 1000, 1000) > -2.0 && dbAt ("Band 24", 100, 1000) < -30.0, "the band passes its own frequency only");
        check (dbAt ("Ladder low 24", 1000, 1000, 0.95f) > 12.0 && dbAt ("Ladder low 24", 8000, 1000) < -55.0, "the ladder rings at its cutoff and falls 24 dB an octave");
        check (std::abs (dbAt ("Bell 12", 1000, 1000, 0.2f, 1.0f) - 18.0) < 1.5, "the bell boosts by what it says");
        // the diffuser: every frequency at the same level, later around the cutoff, more with every stage
        double flat = 0; { const auto v = filters::response (find ("Diffuser"), 1000.0f, 0.3f, 0.5f, 1.0f, 60); for (float q : v) flat = juce::jmax (flat, std::abs (20.0 * std::log10 (q))); }
        juce::AudioBuffer<float> hit (2, 480000); hit.clear(); hit.setSample (0, 10, 1.0f); hit.setSample (1, 10, 1.0f);
        bool grows = true; for (float st : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f }) { auto b = hit; filters::run (find ("Diffuser"), b, sr, 200.0f, 0.3f, 0.0f, st); const auto q = spreadOf (b, 10); std::cout << "        " << filters::diffuserStages (st) << " stages: energy " << q.energy << ", on average " << q.centreMs << " ms late" << std::endl; grows = grows && std::abs (q.centreMs - filters::diffuserStages (st) * 2000.0 / sr) < 0.15 && std::abs (q.energy - 1.0) < 0.02; }
        check (flat < 1.2 && grows, "the diffuser changes no level (" + juce::String (flat, 2) + " dB), only time, more with every stage");
        FilterEffect fe; fe.typeChosen (find ("Diffuser")); check (fe.knobName (3) == "STAGES" && fe.knobText (3, fe.params[3]) == juce::String (filters::diffuserStages (0.35f)), "choosing the diffuser makes the fourth knob STAGES");
        fe.typeChosen (find ("Ring mod")); check (! fe.knobUsed (3), "a type without a fourth knob has none");
        juce::ValueTree old ("FX"); old.setProperty ("type", "Filter", nullptr); old.setProperty ("mode", 2, nullptr); old.setProperty ("p0", 500.0f, nullptr); auto was = createEffect ("Filter"); was->fromTree (old); check (was->mode == 2 && was->modes[2] == "Band pass" && was->p (4) == 1.0f, "older filters keep their type and sound");
    }
    std::cout << "V11 engine: Waveshaper" << std::endl;
    {
        WaveshaperEffect w;
        check (w.mode == WaveshaperEffect::drawn && w.modes[w.mode] == "Drawn", "a new waveshaper is ready to be drawn on");
        w.draw (0.0f, 1.0f, 0.5f, 1.0f); w.draw (0.5f, 1.0f, 1.0f, 0.25f);
        check (std::abs (w.transfer (0.5f) - 1.0f) < 0.02f && std::abs (w.transfer (1.0f) - 0.25f) < 0.01f && std::abs (w.transfer (-0.5f) + 1.0f) < 0.02f, "the sound follows the drawn curve, both halves");
        check (w.transfer (0.0f) == 0.0f, "silence stays silent whatever is drawn");
        w.params[2].value = 1.0f;
        auto b = sine (50, 0.5, 0.9f); w.process (b, sr);
        check (tone (b, 150, 2400, 19200) > -40.0, "drawing adds harmonics");
        auto c = w.clone(); auto& cw = static_cast<WaveshaperEffect&> (*c);
        check (std::abs (cw.curve[20] - w.curve[20]) < 0.001f, "the curve is saved with the effect");
        WaveshaperEffect s; s.mode = 0; s.params[0].value = 0.45f;
        const float at = s.transfer (0.3f); s.draw (0.9f, 0.5f, 1.0f, 0.5f);
        check (s.mode == WaveshaperEffect::drawn && std::abs (s.transfer (0.3f) - juce::jmax (0.0f, at)) < 0.03f, "drawing on another mode starts from that mode's shape");
        juce::ValueTree old ("FX"); old.setProperty ("type", "Waveshaper", nullptr); old.setProperty ("mode", 1, nullptr); old.setProperty ("p0", 0.4f, nullptr);
        auto was = createEffect ("Waveshaper"); was->fromTree (old); check (was->mode == 1 && was->p (0) == 0.4f, "older waveshapers keep their mode");
    }
    return bad;
}

int v12EngineTests();
#if SS_ENGINE_ONLY   // a small build of just this, for quick checks of the sound
// any effect on a file: --fx Name in.wav out.wav mode v0 v1 ... (measuring)
int fxFile (int argc, char** argv)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File (argv[3]))); if (r == nullptr) return 1;
    juce::AudioBuffer<float> b (2, (int) r->lengthInSamples); r->read (&b, 0, b.getNumSamples(), 0, true, true);
    Chain c; c.effects.push_back (createEffect (argv[2])); auto& fx = *c.effects.back(); fx.mode = juce::String (argv[5]).getIntValue();
    for (int i = 6; i < argc && i - 6 < (int) fx.params.size(); ++i) fx.params[(size_t) i - 6].value = juce::String (argv[i]).getFloatValue();
    c.process (b, r->sampleRate);
    juce::File f (argv[4]); f.deleteFile(); juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), r->sampleRate, 2, 32, {}, 0)); w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    return 0;
}
int main (int argc, char** argv) { if (argc > 5 && juce::String (argv[1]) == "--fx") return fxFile (argc, argv); if (argc > 3) return bodeFile (argv[1], argv[2], juce::String (argv[3]).getFloatValue(), argc > 4 ? juce::String (argv[4]).getFloatValue() : 0.0f); juce::ScopedJuceInitialiser_GUI gui_; const int n = (argc > 1 && juce::String (argv[1]) == "--v12" ? 0 : v11EngineTests()) + v12EngineTests(); std::cout << (n == 0 ? "ENGINE OK" : "ENGINE: " + juce::String (n) + " FAILED") << std::endl; return n; }
#endif
