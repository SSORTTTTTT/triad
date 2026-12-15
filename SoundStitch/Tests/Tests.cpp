// Sound Stitch tests: the engine (analysis, stitching, every effect, saving) and, unless SS_ENGINE_ONLY, a snapshot of
// the interface.
#include "Engine.h"
#if ! SS_ENGINE_ONLY
 #include "PluginProcessor.h"
 #include "PluginEditor.h"
#endif
#include <juce_gui_basics/juce_gui_basics.h>

using namespace ss;

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl;
    if (! ok) ++failures;
}

static const double sr = 44100.0;

// A kick: a 3 ms noise click and a falling sine (150 Hz -> 50 Hz), after 1000 samples of silence.
static Sound makeKick()
{
    Sound s;
    s.sampleRate = sr;
    s.name = "Test Kick.wav";
    const int n = (int) (0.5 * sr);
    s.audio.setSize (2, n);
    s.audio.clear();
    juce::Random r (7);
    double ph = 0;
    for (int i = 1000; i < n; ++i)
    {
        const double t = (i - 1000) / sr;
        const double f = 50.0 + 100.0 * std::exp (-t * 30.0);
        ph += juce::MathConstants<double>::twoPi * f / sr;
        double v = std::sin (ph) * std::exp (-t * 6.0) * 0.8;
        if (t < 0.003) v += (r.nextFloat() * 2 - 1) * 0.7 * (1.0 - t / 0.003);
        s.audio.setSample (0, i, (float) v);
        s.audio.setSample (1, i, (float) v);
    }
    s.analysis = analyse (s.audio, sr);
    return s;
}

// An 808: a 2 ms click and a long sine at F#1 (46.25 Hz) with a little drive.
static Sound make808 (double hz = 46.249)
{
    Sound s;
    s.sampleRate = sr;
    s.name = "Test 808.wav";
    const int n = (int) (1.6 * sr);
    s.audio.setSize (2, n);
    s.audio.clear();
    juce::Random r (9);
    double ph = 0;
    for (int i = 500; i < n; ++i)
    {
        const double t = (i - 500) / sr;
        const double f = hz * (1.0 + 0.25 * std::exp (-t * 60.0));
        ph += juce::MathConstants<double>::twoPi * f / sr;
        double v = std::tanh (std::sin (ph) * 1.6) * 0.7 * std::exp (-t * 1.2);
        if (t < 0.002) v += (r.nextFloat() * 2 - 1) * 0.5;
        s.audio.setSample (0, i, (float) v);
        s.audio.setSample (1, i, (float) v);
    }
    s.analysis = analyse (s.audio, sr);
    return s;
}

static double pitchOf (const juce::AudioBuffer<float>& b, int start, int len)
{
    std::vector<float> m ((size_t) len);
    for (int i = 0; i < len; ++i) m[(size_t) i] = b.getSample (0, juce::jmin (b.getNumSamples() - 1, start + i));
    return detectPitch (m.data(), len, sr);
}

static void engineTests()
{
    std::cout << "Analysis" << std::endl;
    auto kick = makeKick();
    auto bass = make808();
    check (std::abs (kick.analysis.onset - 1000) < 30, "kick onset found (" + juce::String (kick.analysis.onset) + ", expected ~1000)");
    const double kickHitMs = (kick.analysis.transientEnd - kick.analysis.onset) * 1000.0 / sr;
    check (kickHitMs >= 2 && kickHitMs <= 80, "kick transient length " + juce::String (kickHitMs, 1) + " ms");
    check (std::abs (bass.analysis.pitchHz - 46.249) < 1.0, "808 pitch " + juce::String (bass.analysis.pitchHz, 2) + " Hz = " + noteName (bass.analysis.pitchHz));
    check (std::abs (bass.analysis.onset - 500) < 30, "808 onset found (" + juce::String (bass.analysis.onset) + ")");
    const auto m = [] (const Sound& s, int i) { return s.audio.getSample (0, i); };
    check (std::abs (m (bass, bass.analysis.transientEnd)) < 0.05f, "808 body starts on a zero crossing");
    {
        auto other = make808 (61.735);   // B1
        check (std::abs (other.analysis.pitchHz - 61.735) < 1.2, "second 808 pitch " + juce::String (other.analysis.pitchHz, 2) + " Hz = " + noteName (other.analysis.pitchHz));
    }

    std::cout << "Stitching" << std::endl;
    Settings st;
    RenderInfo info;
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    auto out = render (kick, bass, st, sr, &info);
    const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
    check (out.getNumSamples() > (int) (0.5 * sr), "result has the body (" + juce::String (out.getNumSamples() / sr, 2) + " s)");
    check (ms < 500, "rendered in " + juce::String (ms, 1) + " ms");
    const double outHz = pitchOf (out, info.stitchSample + (int) (0.15 * sr), (int) (0.3 * sr));
    const double outMidi = hzToMidi (outHz);
    check (std::abs (outMidi - std::round (outMidi / 12.0) * 12.0) < 0.3, "body tuned to a C: " + juce::String (outHz, 2) + " Hz = " + noteName (outHz)
           + " (shift " + juce::String (info.bodyShift, 2) + " st)");
    // no click at the seam: the biggest sample-to-sample jump there is no bigger than in the body around it
    auto maxJump = [&] (int from, int to)
    {
        float j = 0;
        for (int i = juce::jmax (1, from); i < juce::jmin (out.getNumSamples(), to); ++i) j = juce::jmax (j, std::abs (out.getSample (0, i) - out.getSample (0, i - 1)));
        return j;
    };
    const int seam = info.stitchSample;
    const float jumpSeam = maxJump (seam - 200, seam + 200), jumpBody = maxJump (seam + 2000, seam + 8000);
    check (jumpSeam < jumpBody * 2.5f + 0.01f, "no click at the seam (jump " + juce::String (jumpSeam, 4) + " vs body " + juce::String (jumpBody, 4) + ")");
    bool finite = true;
    for (int i = 0; i < out.getNumSamples(); ++i) finite = finite && std::isfinite (out.getSample (0, i));
    check (finite, "result is clean (no NaN)");
    check (info.bodyStartMs >= 2.0f, "body starts after its 2 ms click (" + juce::String (info.bodyStartMs, 1) + " ms)");
    check (info.keepMs >= 15 && info.keepMs < 70, "hit kept " + juce::String (info.keepMs, 1) + " ms");

    st.swapped = true;
    auto swappedOut = render (kick, bass, st, sr);
    check (swappedOut.getNumSamples() > 0, "swap A / B renders");
    st.swapped = false;
    st.keyAuto = false; st.semisB = -2.0f;
    auto manual = render (kick, bass, st, sr, &info);
    check (std::abs (info.bodyShift + 2.0f) < 0.01f, "manual semitones used");
    st.keyAuto = true;
    st.subFrom = 0; st.midFrom = 1;
    check (render (kick, bass, st, sr).getNumSamples() > 0, "sub from A, mid from B renders");
    Sound empty;
    check (render (kick, empty, st, sr).getNumSamples() > 0, "one sound only renders");

    std::cout << "Effects" << std::endl;
    juce::AudioBuffer<float> noise (2, (int) (0.3 * sr));
    juce::Random r (3);
    for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < noise.getNumSamples(); ++i) noise.setSample (ch, i, (r.nextFloat() * 2 - 1) * 0.3f);
    for (const auto& infoFx : effectList())
    {
        auto fx = createEffect (infoFx.name);
        check (fx != nullptr, infoFx.name + " exists");
        if (fx == nullptr) continue;
        for (int mode = 0; mode < juce::jmax (1, fx->modes.size()); ++mode)
        {
            fx->mode = mode;
            auto b = noise;
            const auto t1 = juce::Time::getMillisecondCounterHiRes();
            Chain c; c.effects.push_back (fx->clone());
            c.process (b, sr);
            const auto took = juce::Time::getMillisecondCounterHiRes() - t1;
            bool ok = b.getNumSamples() >= noise.getNumSamples();
            float mag = 0;
            for (int ch = 0; ch < b.getNumChannels(); ++ch)
                for (int i = 0; i < b.getNumSamples(); ++i) { ok = ok && std::isfinite (b.getSample (ch, i)); mag = juce::jmax (mag, std::abs (b.getSample (ch, i))); }
            check (ok && mag < 50.0f && took < 2000, "  " + infoFx.name + (fx->modes.size() ? " (" + fx->modes[mode] + ")" : juce::String())
                   + " " + juce::String (took, 0) + " ms, peak " + juce::String (mag, 2));
        }
    }
    {
        // an empty splitter adds back up to the same level
        SplitterEffect sp (true);
        auto b = noise;
        sp.process (b, sr);
        const float a = noise.getRMSLevel (0, 0, noise.getNumSamples()), c = b.getRMSLevel (0, 0, noise.getNumSamples());
        check (std::abs (juce::Decibels::gainToDecibels (c / a)) < 1.0f, "empty splitter is flat (" + juce::String (juce::Decibels::gainToDecibels (c / a), 2) + " dB)");
        sp.bandChains[2].effects.push_back (createEffect ("Reverb"));
        b = noise;
        sp.process (b, sr);
        check (b.getNumSamples() > noise.getNumSamples(), "a band's reverb tail is kept");
    }
    {
        EqEffect eq;
        eq.bands[2].gain = -6.0f;
        check (std::abs (eq.responseDb (420, sr) + 6.0) < 0.5, "EQ bell cuts 6 dB at 420 Hz (" + juce::String (eq.responseDb (420, sr), 2) + ")");
    }

    std::cout << "Saving" << std::endl;
    Settings a;
    a.keepMs = 21; a.keyNote = 7; a.swapped = true;
    a.chainA.effects.push_back (createEffect ("Clipper"));
    auto sp = createEffect ("Splitter L/M/H");
    dynamic_cast<SplitterEffect*> (sp.get())->bandChains[1].effects.push_back (createEffect ("Distortion"));
    a.chainA.effects.push_back (std::move (sp));
    a.chainC.effects.push_back (createEffect ("EQ"));
    Settings b2;
    b2.fromTree (a.toTree());
    check (juce::approximatelyEqual (b2.keepMs, 21.0f) && b2.keyNote == 7 && b2.swapped, "settings come back");
    check (b2.chainA.effects.size() == 2 && b2.chainA.effects[1]->isSplitter()
           && dynamic_cast<SplitterEffect*> (b2.chainA.effects[1].get())->bandChains[1].effects.size() == 1, "chains and splitter bands come back");
    Sound k2;
    k2.fromTree (kick.toTree());
    check (k2.audio.getNumSamples() == kick.audio.getNumSamples() && std::abs (k2.analysis.onset - kick.analysis.onset) < 3, "sounds are saved with the project");

    const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ss-test.wav");
    check (writeWav (tmp, out, sr, 24), "WAV export");
    Sound back;
    juce::String err;
    check (loadSound (tmp, back, err) && back.audio.getNumSamples() == out.getNumSamples(), "exported WAV loads again");
}

#if ! SS_ENGINE_ONLY
static void interfaceTests (const juce::String& snapshotFolder)
{
    std::cout << "Interface" << std::endl;
    juce::ScopedJuceInitialiser_GUI gui;
    SoundStitchProcessor proc;
    proc.prepareToPlay (44100.0, 512);
    proc.setSoundForTests (0, makeKick());
    proc.setSoundForTests (1, make808());
    {
        auto& s = proc.editSettings();
        s.chainA.effects.push_back (createEffect ("Clipper"));
        s.chainA.effects.push_back (createEffect ("Splitter L/M/H"));
        s.chainA.effects.push_back (createEffect ("Saturation"));
        s.chainB.effects.push_back (createEffect ("Distortion"));
        s.chainB.effects.push_back (createEffect ("EQ"));
        s.chainC.effects.push_back (createEffect ("Compressor"));
        proc.settingsChanged();
    }
    proc.renderNow();
    check (proc.getRendered().getNumSamples() > 0, "processor renders");
    // MIDI plays it
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
    proc.processBlock (buf, midi);
    check (buf.getMagnitude (0, 512) > 0.001f, "a MIDI note plays the sound");
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    check (ed != nullptr, "editor opens");
    if (auto* e = dynamic_cast<SoundStitchEditor*> (ed.get()))
    {
        e->selectEffectForTests (1, 1);
        juce::Thread::sleep (50);
        for (int i = 0; i < 3; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (30);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File out (snapshotFolder + "/SoundStitch-main.png");
        out.deleteFile();
        juce::FileOutputStream fos (out);
        juce::PNGImageFormat png;
        check (png.writeImageToStream (img, fos), "snapshot " + out.getFullPathName());
        for (const auto& [name, view] : e->snapshotViewsForTests())
        {
            auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            view();
            for (int i = 0; i < 3; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (30);
            im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::File f (snapshotFolder + "/SoundStitch-" + name + ".png");
            f.deleteFile();
            juce::FileOutputStream fo (f);
            check (png.writeImageToStream (im, fo), "snapshot " + f.getFileName());
        }
    }
    juce::MemoryBlock state;
    proc.getStateInformation (state);
    SoundStitchProcessor proc2;
    proc2.setStateInformation (state.getData(), (int) state.getSize());
    check (proc2.editSettings().chainA.effects.size() == 3, "plug-in state comes back (" + juce::String (state.getSize() / 1024) + " KB)");
    ed.reset();
}
#endif

int main (int argc, char** argv)
{
    engineTests();
   #if ! SS_ENGINE_ONLY
    interfaceTests (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
   #else
    juce::ignoreUnused (argc, argv);
   #endif
    std::cout << (failures == 0 ? "ALL TESTS PASSED" : juce::String (failures) + " TEST(S) FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
