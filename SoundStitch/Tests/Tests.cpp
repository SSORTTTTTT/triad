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
    {
        // a hi-hat (filtered noise with a fast decay) has no note, so it is never tuned; the kick and 808 keep theirs
        juce::Random rr (7);
        for (const double lenS : { 0.14, 0.6 })
        {
            Sound hat; hat.sampleRate = sr; hat.audio.setSize (2, (int) (lenS * sr)); hat.audio.clear();
            float prev = 0.0f;
            for (int i = 0; i < hat.audio.getNumSamples(); ++i)
            {
                const float w = rr.nextFloat() * 2.0f - 1.0f, v = (w - prev) * 0.6f * (float) std::exp (-i / sr * 9.0);
                prev = w;
                hat.audio.setSample (0, i, v); hat.audio.setSample (1, i, v);
            }
            hat.analysis = analyse (hat.audio, sr);
            check (hat.analysis.pitchHz == 0.0, "a " + juce::String (lenS, 2) + " s hi-hat gets no note (read " + juce::String (hat.analysis.rawPitchHz, 1)
                                                + " Hz at " + juce::String (hat.analysis.confidence, 2) + ", " + juce::String (hat.analysis.crossingsPerS, 0) + " crossings/s)");
        }
        check (kick.analysis.pitchHz > 0.0 || kick.analysis.rawPitchHz == 0.0, "the kick keeps its note when it has one");
        // two short sounds blended: the ring envelope is squeezed to fit, so its release does not eat the blend
        Settings bs; bs.mode = 1; bs.envA = 6; bs.envD = 120; bs.envR = 300;
        double aS, dS, rel;
        const double L = 0.14 * sr;
        ringEnvelopeSamples (bs, sr, L, aS, dS, rel);
        check (aS + dS <= rel + 1 && rel < L && (aS + dS) > 0.25 * L, "a 140 ms blend keeps attack, decay and release in order ("
                                                       + juce::String (aS / sr * 1000, 1) + " / " + juce::String ((aS + dS) / sr * 1000, 1) + " / " + juce::String (rel / sr * 1000, 1) + " ms)");
        ringEnvelopeSamples (bs, sr, 2.0 * sr, aS, dS, rel);
        check (std::abs (aS / sr * 1000 - 6) < 0.01 && std::abs (rel - (2.0 * sr - 0.3 * sr)) < 1, "a long blend keeps the envelope's own times");
    }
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

    // ---- v1.1: volume, polarity, hit detect, longer fades, hard splice, sub / mid A + B ----
    {
        auto finiteAll = [] (const juce::AudioBuffer<float>& b)
        { for (int ch = 0; ch < b.getNumChannels(); ++ch) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (ch, i))) return false; return true; };
        auto tailRms = [] (const juce::AudioBuffer<float>& b, int from, int len)
        { double s = 0; for (int i = from; i < juce::jmin (b.getNumSamples(), from + len); ++i) s += b.getSample (0, i) * b.getSample (0, i); return std::sqrt (s / juce::jmax (1, len)); };
        Settings v; v.autoMatch = false; v.phaseAlign = false;
        RenderInfo i0, i1;
        auto plain = render (kick, bass, v, sr, &i0);
        v.volDbB = 6.0f;
        auto louder = render (kick, bass, v, sr, &i1);
        const int at = i0.stitchSample + (int) (0.1 * sr);
        const double ratio = tailRms (louder, at, (int) (0.2 * sr)) / juce::jmax (1.0e-9, tailRms (plain, at, (int) (0.2 * sr)));
        check (std::abs (ratio - 2.0) < 0.1, "VOLUME B +6 dB doubles the body (" + juce::String (ratio, 2) + "x)");
        v.volDbB = 0.0f; v.invB = true;
        auto flipped = render (kick, bass, v, sr);
        double dot = 0;
        for (int i = at; i < juce::jmin (plain.getNumSamples(), flipped.getNumSamples(), at + (int) (0.2 * sr)); ++i) dot += plain.getSample (0, i) * flipped.getSample (0, i);
        check (dot < 0, "polarity flip on B turns the body upside down");
        v.invB = false;

        Detect d; d.releaseMs = 12.0f;
        const auto hb = detectHit (bass.audio, sr, d, bass.analysis);
        const double relMs = (hb.transientEnd - hb.onset) * 1000.0 / sr;
        check (std::abs (relMs - 12.0) < 3.5, "RELEASE 12 ms ends the hit at " + juce::String (relMs, 1) + " ms");
        v.detB = d;
        RenderInfo i2;
        render (kick, bass, v, sr, &i2);
        check (i2.bodyStartMs > 11.0f && i2.bodyStartMs < 20.0f, "body starts after a 12 ms release (" + juce::String (i2.bodyStartMs, 1) + " ms)");
        Detect slow; slow.attackMs = 8.0f; slow.sensitivity = 0.3f;
        const auto hs = detectHit (kick.audio, sr, slow, kick.analysis);
        check (hs.transientEnd > hs.onset, "slow ATTACK and low SENSITIVITY still find the hit");
        check (autoReleaseMs (kick.audio, sr, Detect{}) > 1.0f, "RELEASE auto value is shown (" + juce::String (autoReleaseMs (kick.audio, sr, Detect{}), 1) + " ms)");
        v.detB = Detect();

        Settings longF; longF.fadeMs = 200.0f; longF.xfadeMs = 220.0f;
        auto lf = render (kick, bass, longF, sr);
        check (lf.getNumSamples() > 0 && finiteAll (lf), "fade 200 ms and crossfade 220 ms render cleanly");

        Settings hardS; hardS.xfadeMs = 0.0f; hardS.fadeMs = 0.0f;
        RenderInfo ih;
        auto hs2 = render (kick, bass, hardS, sr, &ih);
        const int K = ih.stitchSample;
        const float peakH = hs2.getMagnitude (0, hs2.getNumSamples());
        const float a0 = std::abs (hs2.getSample (0, K - 1)) / peakH, a1 = std::abs (hs2.getSample (0, K)) / peakH;
        check (a0 < 0.06f && a1 < 0.06f, "crossfade off: both sides of the splice sit near zero (" + juce::String (a0, 3) + ", " + juce::String (a1, 3) + ")");
        float jmp = 0, jb = 0;
        for (int i = K - 30; i < K + 30; ++i) jmp = juce::jmax (jmp, std::abs (hs2.getSample (0, i) - hs2.getSample (0, i - 1)));
        for (int i = K + 3000; i < K + 9000; ++i) jb = juce::jmax (jb, std::abs (hs2.getSample (0, i) - hs2.getSample (0, i - 1)));
        if (jmp > jb * 2.5f + 0.01f) for (int i = K - 30; i < K + 30; ++i) if (std::abs (hs2.getSample (0, i) - hs2.getSample (0, i - 1)) > 0.05f) std::cout << "    jump at K" << (i - K) << ": " << hs2.getSample (0, i - 1) << " -> " << hs2.getSample (0, i) << std::endl;
        check (jmp < jb * 2.5f + 0.01f, "crossfade off: no click (jump " + juce::String (jmp, 4) + " vs body " + juce::String (jb, 4) + ")");

        Settings ab; ab.subFrom = 2; ab.midFrom = 2; ab.subMix = 0.7f; ab.midMix = 0.3f;
        auto abOut = render (kick, bass, ab, sr);
        check (abOut.getNumSamples() > 0 && finiteAll (abOut), "sub and mid A + B blend renders");
        auto st2 = ab.toTree(); Settings back2; back2.fromTree (st2);
        check (back2.subFrom == 2 && juce::approximatelyEqual (back2.subMix, 0.7f) && back2.invA == ab.invA, "new settings save and load");
        Settings dt; dt.detA.releaseMs = 9.0f; dt.volDbA = -3.0f; dt.invB = true;
        Settings dt2; dt2.fromTree (dt.toTree());
        check (juce::approximatelyEqual (dt2.detA.releaseMs, 9.0f) && juce::approximatelyEqual (dt2.volDbA, -3.0f) && dt2.invB, "hit detect, volume and polarity save and load");
    }

    // ---- BLEND (ring mod) and the tuning options ----
    {
        auto finiteAll = [] (const juce::AudioBuffer<float>& b)
        { for (int ch = 0; ch < b.getNumChannels(); ++ch) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (ch, i))) return false; return true; };
        const Sound other = make808 (61.735);
        Settings bl; bl.mode = 1;
        RenderInfo bi;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        auto blended = render (bass, other, bl, sr, &bi);
        const double took = juce::Time::getMillisecondCounterHiRes() - t0;
        check (blended.getNumSamples() > (int) (0.5 * sr) && finiteAll (blended), "BLEND renders (" + juce::String (blended.getNumSamples() / sr, 2) + " s, " + juce::String (took, 0) + " ms)");
        const double hzOut = pitchOf (blended, (int) (0.4 * sr), (int) (0.3 * sr));
        check (std::abs (bi.shiftA - (float) (36.0 - hzToMidi (46.249))) < 0.05f && std::abs (bi.shiftB) <= 12.0f, "BLEND tunes A to C and B to the same note (A " + juce::String (bi.shiftA, 2) + " st, B " + juce::String (bi.shiftB, 2) + " st)");
        juce::ignoreUnused (hzOut);
        Settings dryOnly = bl; dryOnly.ringMix = 0.0f;
        auto dryOut = render (bass, other, dryOnly, sr);
        Settings ringOnly = bl; ringOnly.ringMix = 1.0f; ringOnly.envS = 1.0f; ringOnly.envA = 0.1f; ringOnly.envD = 0.1f; ringOnly.toneHz = 20000.0f;
        auto ringOut = render (bass, other, ringOnly, sr);
        double diff = 0;
        for (int i = (int) (0.2 * sr); i < (int) (0.4 * sr); ++i) diff += std::abs (ringOut.getSample (0, i) - dryOut.getSample (0, i));
        check (diff > 10.0, "ring mod changes the sound (mix 0 vs mix 100 %)");
        for (int how = 0; how < 3; ++how)
        {
            Settings hs = bl; hs.ringHow = how;
            auto o = render (bass, other, hs, sr);
            check (o.getNumSamples() > 0 && finiteAll (o) && o.getMagnitude (0, o.getNumSamples()) < 4.0f, juce::String ("BLEND how ") + (how == 0 ? "RING A x B" : how == 1 ? "AM" : "A x |B|") + " is clean");
        }
        Settings one = bl; Sound none;
        check (render (bass, none, one, sr).getNumSamples() > 0, "BLEND with one sound renders");
        Settings bs = bl; bs.blStartMsB = 50.0f; bs.blLenA = 0.3f;
        auto cut = render (bass, other, bs, sr);
        check (cut.getNumSamples() > 0 && finiteAll (cut), "BLEND start and length per sound");
        Settings back4; back4.fromTree (bs.toTree());
        check (back4.mode == 1 && juce::approximatelyEqual (back4.blStartMsB, 50.0f) && juce::approximatelyEqual (back4.blLenA, 0.3f), "BLEND settings save and load");

        {
            Settings ea = bl; ea.adsrB.a = 0.5f; ea.adsrB.d = 50.0f; ea.adsrB.s = 0.0f; ea.adsrB.r = 5.0f; ea.ringMix = 0.0f;
            Settings eb = ea; eb.adsrB = Adsr();
            auto withEnv = render (bass, other, ea, sr), without = render (bass, other, eb, sr);
            double d1 = 0, d2 = 0;
            for (int i = (int) (0.3 * sr); i < (int) (0.5 * sr); ++i) { d1 += std::abs (withEnv.getSample (0, i)); d2 += std::abs (without.getSample (0, i)); }
            check (d1 < d2 * 0.8, "BLEND: Sound B's ADSR (sustain 0) takes B out after its decay");
            Adsr e; e.a = 10.0f; e.d = 20.0f; e.s = 0.5f; e.r = 100.0f;
            check (std::abs (e.at (5.0, 1000.0) - 0.5f) < 0.01f && std::abs (e.at (20.0, 1000.0) - 0.75f) < 0.01f && std::abs (e.at (500.0, 1000.0) - 0.5f) < 0.01f
                   && std::abs (e.at (950.0, 1000.0) - 0.125f) < 0.01f, "ADSR shape: attack, decay, sustain, release (V11: falling fast, then easing out)");
            e.len = 600.0f; check (std::abs (e.at (400.0, 1000.0) - 0.5f) < 0.01f && std::abs (e.at (550.0, 1000.0) - 0.125f) < 0.01f && e.at (601.0, 1000.0) == 0.0f, "ADSR with its end moved to 600 ms: it is over there");
            Settings sv; sv.adsrA.d = 33.0f; Settings sv2; sv2.fromTree (sv.toTree());
            check (juce::approximatelyEqual (sv2.adsrA.d, 33.0f), "ADSR on A and B saves and loads");
        }
        Settings oc; oc.octave = 2; RenderInfo oi;
        render (kick, bass, oc, sr, &oi);
        check (std::abs (hzToMidi (46.249) + oi.bodyShift - 36.0) < 0.05, "octave C2: the body goes to C2 (" + juce::String (oi.bodyShift, 2) + " st)");
        oc.octave = 1; render (kick, bass, oc, sr, &oi);
        check (std::abs (hzToMidi (46.249) + oi.bodyShift - 24.0) < 0.05, "octave C1: the body goes to C1 (" + juce::String (oi.bodyShift, 2) + " st)");
        Settings ws; ws.wholeSemis = true; RenderInfo wi;
        render (kick, bass, ws, sr, &wi);
        check (std::abs (wi.bodyShift - std::round (wi.bodyShift)) < 1.0e-4f, "whole semitones only (" + juce::String (wi.bodyShift, 2) + " st)");
        Settings asLoaded; asLoaded.keyAuto = false; RenderInfo li;
        render (kick, bass, asLoaded, sr, &li);
        check (std::abs (li.hitShift) < 1.0e-4f && std::abs (li.bodyShift) < 1.0e-4f, "AS LOADED: nothing is retuned");
    }

    // ---- v1.1: editing (Edison style) ----
    {
        juce::AudioBuffer<float> buf (2, 44100);
        for (int i = 0; i < 44100; ++i) for (int ch = 0; ch < 2; ++ch) buf.setSample (ch, i, (float) i / 44100.0f);
        auto b = buf;
        Edit del; del.type = Edit::remove; del.a = 0.1; del.b = 0.3;
        applyEdit (b, 44100.0, del);
        check (b.getNumSamples() == 44100 - 8820 && std::abs (b.getSample (0, 4410) - 0.3f) < 0.001f, "delete removes the selection");
        Edit sil; sil.type = Edit::silence; sil.a = 0.0; sil.b = 0.05;
        applyEdit (b, 44100.0, sil);
        check (b.getSample (0, 100) == 0.0f && b.getSample (0, 3000) != 0.0f, "silence clears the selection");
        auto clip = std::make_shared<juce::AudioBuffer<float>> (2, 441); clip->clear(); for (int i = 0; i < 441; ++i) clip->setSample (0, i, -1.0f);
        Edit ins; ins.type = Edit::insert; ins.a = 0.5; ins.b = 0.5; ins.clip = clip; ins.clipRate = 44100.0;
        const int before = b.getNumSamples();
        applyEdit (b, 44100.0, ins);
        check (b.getNumSamples() == before + 441 && b.getSample (0, 22050) == -1.0f, "paste inserts at the cursor");
        Edit fo; fo.type = Edit::fadeOut; fo.a = 0.6; fo.b = 0.7;
        applyEdit (b, 44100.0, fo);
        check (std::abs (b.getSample (0, (int) (0.7 * 44100) - 1)) < 0.01f, "fade out ends at zero");
        Edit back3 = Edit::fromTree (ins.toTree());
        check (back3.clip != nullptr && back3.clip->getNumSamples() == 441 && back3.type == Edit::insert, "a pasted clip saves and loads");
        ins.clipRate = 22050.0; auto c2 = buf; const int n2 = c2.getNumSamples();
        applyEdit (c2, 44100.0, ins);
        check (std::abs (c2.getNumSamples() - (n2 + 882)) <= 2, "a clip from another sample rate is converted");
    }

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


// ---- Real files: analysis, a second pitch check (FFT), and every pair stitched ----------------------------------
static double fftPitch (const juce::AudioBuffer<float>& b, double rate, int start, int len)
{
    int order = 14;
    while ((1 << order) < len && order < 17) ++order;
    const int size = 1 << order;
    juce::dsp::FFT fft (order);
    std::vector<float> data ((size_t) size * 2, 0.0f);
    const int n = juce::jmin (len, size, b.getNumSamples() - start);
    for (int i = 0; i < n; ++i)
    {
        const float w = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / (float) n);
        float s = 0; for (int ch = 0; ch < b.getNumChannels(); ++ch) s += b.getSample (ch, start + i);
        data[(size_t) i] = s * w;
    }
    fft.performFrequencyOnlyForwardTransform (data.data());
    const double binHz = rate / size;
    int best = 0; float bestMag = 0;
    for (int k = (int) (22.0 / binHz); k < (int) (250.0 / binHz); ++k) if (data[(size_t) k] > bestMag) { bestMag = data[(size_t) k]; best = k; }
    // a strong peak an octave down is the real fundamental
    const int half = juce::roundToInt (best / 2.0);
    if (half * binHz > 22.0 && data[(size_t) half] > bestMag * 0.35f) best = half;
    const double a = data[(size_t) best - 1], c = data[(size_t) best], d = data[(size_t) best + 1];
    const double off = (a - 2 * c + d) != 0 ? 0.5 * (a - d) / (a - 2 * c + d) : 0.0;
    return (best + off) * binHz;
}
static double cents (double a, double b) { return a > 0 && b > 0 ? 1200.0 * std::log2 (a / b) : 9999.0; }

static void drawCut (const Sound& s, const juce::File& out, double bodyStartMs)
{
    const int W = 900, H = 260;
    juce::Image img (juce::Image::RGB, W, H, true);
    juce::Graphics g (img);
    g.fillAll (juce::Colour (0xff17191a));
    const int from = juce::jmax (0, s.analysis.onset - (int) (0.005 * s.sampleRate)), to = juce::jmin (s.audio.getNumSamples(), s.analysis.onset + (int) (0.12 * s.sampleRate));
    auto xOf = [&] (int i) { return (float) (i - from) / (float) (to - from) * W; };
    g.setColour (juce::Colour (0xff3a3f42)); g.drawHorizontalLine (H / 2, 0, (float) W);
    juce::Path p;
    for (int i = from; i < to; ++i)
    {
        const float v = (s.audio.getSample (0, i) + s.audio.getSample (1, i)) * 0.5f;
        const float y = H * 0.5f - v / juce::jmax (0.01f, s.analysis.peak) * H * 0.42f;
        if (i == from) p.startNewSubPath (xOf (i), y); else p.lineTo (xOf (i), y);
    }
    g.setColour (juce::Colour (0xff67c6b8)); g.strokePath (p, juce::PathStrokeType (1.4f));
    auto mark = [&] (int i, juce::Colour c, const juce::String& t, int row)
    {
        g.setColour (c); g.fillRect (xOf (i) - 1.0f, 0.0f, 2.0f, (float) H);
        g.setFont (13.0f); g.drawText (t, (int) xOf (i) + 4, 4 + row * 16, 300, 15, juce::Justification::left);
    };
    mark (s.analysis.onset, juce::Colours::white, "start", 0);
    mark (s.analysis.transientEnd, juce::Colour (0xffe8b15c), "click ends", 1);
    mark (s.analysis.onset + (int) (bodyStartMs * 0.001 * s.sampleRate), juce::Colour (0xff9bd85c), "body starts " + juce::String (bodyStartMs, 1) + " ms", 2);
    g.setColour (juce::Colour (0xffa3aca2)); g.setFont (13.0f);
    g.drawText (s.name + "   first 120 ms", 8, H - 20, W, 16, juce::Justification::left);
    out.deleteFile();
    juce::FileOutputStream fos (out);
    juce::PNGImageFormat().writeImageToStream (img, fos);
}

static int analyseFiles (const juce::StringArray& files, const juce::File& outDir)
{
    std::vector<Sound> sounds;
    for (const auto& f : files)
    {
        Sound s; juce::String err;
        if (! loadSound (juce::File (f), s, err)) { std::cout << "cannot load " << f << ": " << err << std::endl; continue; }
        sounds.push_back (std::move (s));
    }
    std::cout << "PER FILE" << std::endl;
    for (auto& s : sounds)
    {
        const double sr2 = s.sampleRate;
        const int on = s.analysis.onset;
        auto yinAt = [&] (double t) { std::vector<float> m; const int st = on + (int) (t * sr2), len = (int) (0.25 * sr2);
            if (st + len >= s.audio.getNumSamples()) return 0.0;
            for (int i = 0; i < len; ++i) m.push_back ((s.audio.getSample (0, st + i) + s.audio.getSample (1, st + i)) * 0.5f);
            return detectPitch (m.data(), len, sr2); };
        const double fft = fftPitch (s.audio, sr2, s.analysis.transientEnd + (int) (0.02 * sr2), (int) (0.5 * sr2));
        Settings st; RenderInfo info;
        Sound none;
        render (none, s, st, sr2, &info);   // body-only render gives the auto body start
        Settings two; RenderInfo inf2;
        render (s, s, two, sr2, &inf2);
        std::cout << "  " << s.name << "  " << juce::String (s.audio.getNumSamples() / sr2, 2) << " s  " << (int) sr2 << " Hz" << std::endl
                  << "      start " << juce::String (on * 1000.0 / sr2, 1) << " ms   click ends +" << juce::String ((s.analysis.transientEnd - on) * 1000.0 / sr2, 1)
                  << " ms   body starts +" << juce::String (inf2.bodyStartMs, 1) << " ms" << std::endl
                  << "      note (YIN) " << juce::String (s.analysis.pitchHz, 2) << " Hz = " << noteName (s.analysis.pitchHz)
                  << " conf " << juce::String (s.analysis.confidence, 2)
                  << " raw " << juce::String (s.analysis.rawPitchHz, 1) << " Hz, " << juce::String (s.analysis.crossingsPerS, 0) << " crossings/s"
                  << "   FFT " << juce::String (fft, 2) << " Hz = " << noteName (fft) << "   diff " << juce::String (cents (s.analysis.pitchHz, fft), 0) << " cents" << std::endl
                  << "      over time: 50ms " << noteName (yinAt (0.05)) << " " << juce::String (yinAt (0.05), 1)
                  << "  150ms " << noteName (yinAt (0.15)) << " " << juce::String (yinAt (0.15), 1)
                  << "  400ms " << noteName (yinAt (0.4)) << " " << juce::String (yinAt (0.4), 1)
                  << "  800ms " << noteName (yinAt (0.8)) << " " << juce::String (yinAt (0.8), 1) << std::endl;
        drawCut (s, outDir.getChildFile ("cut-" + juce::File::createLegalFileName (s.name) + ".png"), inf2.bodyStartMs);
    }
    std::cout << "PAIRS (hit from A, body from B)" << std::endl;
    int bad = 0, pairs = 0;
    for (size_t a = 0; a < sounds.size(); ++a)
        for (size_t b = 0; b < sounds.size(); ++b)
        {
            if (a == b) continue;
            Settings st; RenderInfo info;
            const double sr2 = 44100.0;
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            auto out = render (sounds[a], sounds[b], st, sr2, &info);
            const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
            const int seam = info.stitchSample;
            auto jump = [&] (int from, int to) { float j = 0; for (int i = juce::jmax (1, from); i < juce::jmin (out.getNumSamples(), to); ++i) j = juce::jmax (j, std::abs (out.getSample (0, i) - out.getSample (0, i - 1))); return j; };
            // a click: the seam jumps clearly more than both what comes before it and what comes after it
            const float js = jump (seam - 60, seam + 60), jb = juce::jmax (jump (seam - 600, seam - 60), jump (seam + 60, seam + 3000));
            const double hz = pitchOf (out, seam + (int) (0.35 * sr2), (int) (0.4 * sr2));
            const double m = hzToMidi (hz);
            const double offC = m - std::round (m / 12.0) * 12.0;
            const bool clickOk = js < jb * 1.5f + 0.005f, keyOk = std::abs (offC) < 0.15;
            ++pairs; if (! clickOk || ! keyOk) ++bad;
            std::cout << "  " << (clickOk && keyOk ? "ok   " : "CHECK") << " A " << sounds[a].name.substring (0, 22).paddedRight (' ', 22)
                      << " B " << sounds[b].name.substring (0, 22).paddedRight (' ', 22)
                      << " seam jump " << juce::String (js, 3) << " vs body " << juce::String (jb, 3)
                      << "  result " << noteName (hz) << " (" << juce::String (offC * 100, 0) << " c)  " << juce::String (ms, 0) << " ms" << std::endl;
            {
                Settings hs; hs.xfadeMs = 0.0f; hs.fadeMs = 0.0f; RenderInfo hi;
                auto ho = render (sounds[a], sounds[b], hs, sr2, &hi);
                const int K2 = hi.stitchSample;
                float hj = 0, hb = 0;
                for (int i = juce::jmax (1, K2 - 60); i < juce::jmin (ho.getNumSamples(), K2 + 60); ++i) hj = juce::jmax (hj, std::abs (ho.getSample (0, i) - ho.getSample (0, i - 1)));
                for (int i = juce::jmax (1, K2 - 600); i < K2 - 60; ++i) hb = juce::jmax (hb, std::abs (ho.getSample (0, i) - ho.getSample (0, i - 1)));
                for (int i = K2 + 60; i < juce::jmin (ho.getNumSamples(), K2 + 3000); ++i) hb = juce::jmax (hb, std::abs (ho.getSample (0, i) - ho.getSample (0, i - 1)));
                const bool hok = hj < hb * 1.5f + 0.005f;
                if (! hok) ++bad;
                std::cout << "        hard splice " << (hok ? "ok   " : "CHECK") << " jump " << juce::String (hj, 3) << " vs around " << juce::String (hb, 3) << std::endl;
            }
            {
                // BLEND (ring mod) on the same pair: clean, in key, quick
                Settings bs; bs.mode = 1; RenderInfo bi;
                const auto tb0 = juce::Time::getMillisecondCounterHiRes();
                auto bo = render (sounds[a], sounds[b], bs, sr2, &bi);
                const double bms = juce::Time::getMillisecondCounterHiRes() - tb0;
                bool fin = bo.getNumSamples() > 0;
                for (int i = 0; fin && i < bo.getNumSamples(); ++i) fin = std::isfinite (bo.getSample (0, i)) && std::isfinite (bo.getSample (1, i));
                const float pk = bo.getNumSamples() > 0 ? bo.getMagnitude (0, bo.getNumSamples()) : 0.0f;
                const bool bok = fin && pk > 0.02f && pk < 4.0f;
                if (! bok) ++bad;
                std::cout << "        blend " << (bok ? "ok   " : "CHECK") << " peak " << juce::String (juce::Decibels::gainToDecibels (pk), 1) << " dB  " << juce::String (bo.getNumSamples() / sr2, 2) << " s  " << juce::String (bms, 0) << " ms" << std::endl;
            }
            if (a == 0) { auto f = outDir.getChildFile ("stitched-" + juce::String ((int) b) + ".wav"); writeWav (f, out, sr2, 24); }
        }
    std::cout << pairs - bad << " / " << pairs << " pairs clean and in key" << std::endl;
    return 0;
}

#if ! SS_ENGINE_ONLY
static void waveViewZoomShots (const juce::String& folder)
{
    // the waveform alone at several zoom levels, at Retina scale
    juce::AudioBuffer<float> b (2, 44100);
    for (int i = 0; i < 44100; ++i) { const float v = 0.8f * std::sin (juce::MathConstants<float>::twoPi * 55.0f * i / 44100.0f) * std::exp (-i / 30000.0f); b.setSample (0, i, v); b.setSample (1, i, v); }
    ss::ui::WaveView w;
    w.setSize (1300, 260);
    w.setAudio (&b, 44100.0);
    w.colour = juce::Colour (0xff67c6b8);
    for (double spanMs : { 1000.0, 300.0, 120.0, 30.0, 700.0 })
    {
        if (spanMs == 700.0) { w.split = 15.0 * 44.1; w.colour = juce::Colour (0xff9bd85c); w.colourAfter = juce::Colour (0xff67c6b8); w.setSize (1376, 260); }
        w.setView (0, spanMs * 44.1);
        juce::Image img (juce::Image::ARGB, 2600, 520, true);
        juce::Graphics g (img);
        g.fillAll (juce::Colour (0xff1b1e1f));
        g.addTransform (juce::AffineTransform::scale (2.0f));
        w.paintEntireComponent (g, true);
        juce::File f (folder + "/wave-" + juce::String ((int) spanMs) + "ms.png");
        f.deleteFile();
        juce::FileOutputStream fo (f);
        juce::PNGImageFormat().writeImageToStream (img, fo);
    }
}

static void interfaceTests (const juce::String& snapshotFolder)
{
    waveViewZoomShots (snapshotFolder);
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
        check (e->isSimpleForTests(), "the plug-in opens in the Simple view");
        // the signature on exported names: off by default, once only, exactly as typed
        {
            auto& pf = ss::ui::prefs();
            const auto oldOn = pf.getValue ("signOn"), oldSig = pf.getValue ("signature");
            pf.setValue ("signature", "(SSORT)");
            pf.setValue ("signOn", false);
            const auto off = ss::ui::signedNameForTests ("808 x Kick");
            pf.setValue ("signOn", true);
            const auto on = ss::ui::signedNameForTests ("808 x Kick");
            const auto twice = ss::ui::signedNameForTests ("808 x Kick (SSORT)");
            check (off == "808 x Kick" && on == "808 x Kick (SSORT)" && twice == "808 x Kick (SSORT)", "signature: off by default, added when on (" + on + "), never twice");
            // a name that is taken gets _2, _3 ...
            {
                auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ss-unique-test");
                dir.deleteRecursively(); dir.createDirectory();
                const auto f1 = ss::ui::uniqueFileForTests (dir, "A x B (SSORT)"); f1.create();
                const auto f2 = ss::ui::uniqueFileForTests (dir, "A x B (SSORT)"); f2.create();
                const auto f3 = ss::ui::uniqueFileForTests (dir, "A x B (SSORT)");
                check (f1.getFileName() == "A x B (SSORT).wav" && f2.getFileName() == "A x B (SSORT)_2.wav" && f3.getFileName() == "A x B (SSORT)_3.wav",
                       "a taken name gets _2, _3 ... (" + f3.getFileName() + ")");
                dir.deleteRecursively();
            }
            if (oldOn.isEmpty()) pf.removeValue ("signOn"); else pf.setValue ("signOn", oldOn);
            if (oldSig.isEmpty()) pf.removeValue ("signature"); else pf.setValue ("signature", oldSig);
        }
        e->setUiScale (1.0f);
    e->setSimple (false);
        e->setSimple (false);   // the rest of these checks are on the Advanced view
        e->selectEffectForTests (1, 1);
        juce::Thread::sleep (50);
        for (int i = 0; i < 3; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (30);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);   // a Retina screen
        juce::File out (snapshotFolder + "/SoundStitch-main.png");
        out.deleteFile();
        juce::FileOutputStream fos (out);
        juce::PNGImageFormat png;
        check (png.writeImageToStream (img, fos), "snapshot " + out.getFullPathName());
        // Auto name: "<Sound A's file> x <Sound B's file>", extensions off, the names as they are
        {
            auto ka = makeKick(); ka.name = "808 - LUV [M8].wav";
            auto kb = make808(); kb.name = "BWB WAV 6 808 (4)_2.wav";
            proc.setSoundForTests (0, ka); proc.setSoundForTests (1, kb);
            const auto n = e->autoNameForTests();
            check (n == "808 - LUV [M8] x BWB WAV 6 808 (4)_2" && proc.exportName == n, "Auto name: " + n);
            // Auto name every sound (a setting): the name follows the sounds without pressing Auto
            auto& pf = ss::ui::prefs();
            const auto oldAuto = pf.getValue ("autoNameAlways");
            pf.setValue ("autoNameAlways", true);
            auto kc = make808(); kc.name = "Next 808.wav";
            proc.setSoundForTests (1, kc);
            e->refreshAllForTests();
            check (proc.exportName == "808 - LUV [M8] x Next 808", "Auto name every sound: follows a new sound (" + proc.exportName + ")");
            // right-click the key and type a note: AS LOADED, the sound tuned there exactly
            {
                check (ss::noteToMidi ("C1") == 24.0 && ss::noteToMidi ("f#2") == 42.0 && ss::noteToMidi ("Db1") == 25.0 && ss::noteToMidi ("x9") < -100.0, "note names read (C1, f#2, Db1)");
                auto& panelA = e->soundPanelForTests (0);
                proc.edit ([] (ss::Settings& q) { q.wholeSemis = true; }); const bool ok = panelA.setKeyTargetForTests ("C1");
                const double own = ss::hzToMidi (proc.getSound (0).analysis.pitchHz);
                const auto& st = proc.getSettings();
                check (ok && ! st.keyAuto && st.wholeSemis && std::abs (st.semisA - std::round (24.0 - own)) < 0.001, "typed C1: AS LOADED, Sound A shifted to C1 in whole semitones (" + juce::String (st.semisA, 2) + " st)");
                check (! panelA.setKeyTargetForTests ("hello"), "a typo changes nothing");
                check (panelA.setKeyTargetForTests ("-3") && std::abs (proc.getSettings().semisA + 3.0f) < 0.001f, "typed -3: Sound A down 3 semitones");
                check (panelA.setKeyTargetForTests ("+2 st") && std::abs (proc.getSettings().semisA - 2.0f) < 0.001f, "typed +2 st: up 2");
                panelA.nudgeKeyForTests (1);
                check (std::abs (proc.getSettings().semisA - 3.0f) < 0.001f, "scroll / drag on the key: one semitone a step (+2 -> +3)");
                proc.undo();
                proc.undo(); proc.undo();
                proc.undo();
            }
            if (oldAuto.isEmpty()) pf.removeValue ("autoNameAlways"); else pf.setValue ("autoNameAlways", oldAuto);
        }
        // Edison paste: select a cycle, Cmd+C, then Cmd+V again and again: each press adds the cycle, the selection stays
        {
            e->showStitchForTests();
            e->syncForTests();
            auto& w = e->soundWaveForTests (1);
            const int len0 = proc.getSound (1).audio.getNumSamples();
            const double c0 = 0.20 * 44100.0, c1 = c0 + 44100.0 / 55.0;
            w.setSelection (c0, c1);
            const double s0 = w.selectionStart(), s1 = w.selectionEnd();   // (snapped to zero crossings)
            const juce::KeyPress cmdC ('c', juce::ModifierKeys::commandModifier, 'c'), cmdV ('v', juce::ModifierKeys::commandModifier, 'v');
            check (e->commandKey (cmdC) || w.keyPressed (cmdC), "Cmd+C on the waveform");
            for (int i = 0; i < 4; ++i) w.keyPressed (cmdV);
            const int clip = (int) std::round (s1) - (int) std::round (s0);
            const int len1 = proc.getSound (1).audio.getNumSamples();
            check (std::abs (len1 - (len0 + 4 * clip)) <= 4, "Cmd+V four times adds four copies (" + juce::String (len1 - len0) + " samples, one cycle " + juce::String (clip) + ")");
            check (w.hasSelection() && std::abs (w.selectionStart() - s0) < 0.5 && std::abs (w.selectionEnd() - s1) < 0.5, "the selection stays where it was, ready for the next paste");
            for (int i = 0; i < 4; ++i) proc.undo();
            check (proc.getSound (1).audio.getNumSamples() == len0, "undo takes the copies back out");
        }
        {
            const auto ft = e->frameTimesForTests();
            const double first = ft["paintFirst"].getDoubleValue(), cached = ft["paintCached"].getDoubleValue(), step = ft["dragStep"].getDoubleValue();
            std::cout << "  frame times: first draw " << first << " ms, cached redraw " << cached << " ms, drag step " << step << " ms" << std::endl;
            check (cached < 8.3, "a cached waveform redraw fits a 120 fps frame (" + juce::String (cached, 2) + " ms < 8.3 ms)");
            check (step < 8.3, "a marker drag step fits a 120 fps frame (" + juce::String (step, 2) + " ms < 8.3 ms)");
        }
        for (const auto& [name, view] : e->snapshotViewsForTests())
        {
            auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            view();
            for (int i = 0; i < 3; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (30);
            im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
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
    {
        // INSTRUMENT: slides (FL Studio: overlapping notes), legato, glide, pitch bend, MPE (Ableton), poly
        SoundStitchProcessor ip; juce::String e2;
        // two made-up 808s (a decaying 55 Hz sine with a click), so the test runs anywhere
        auto tone = [] (const juce::String& name, double hz)
        {
            auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (name);
            juce::AudioBuffer<float> b (1, 88200);
            for (int i = 0; i < b.getNumSamples(); ++i) { const double t = i / 44100.0; b.setSample (0, i, (float) (std::sin (juce::MathConstants<double>::twoPi * hz * t) * std::exp (-t * 1.5) * 0.8 + (i < 200 ? 0.5 * (1.0 - i / 200.0) : 0.0))); }
            f.deleteFile();
            std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), 44100.0, 1, 24, {}, 0));
            if (w != nullptr) { os.release(); w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
            return f;
        };
        ip.loadSound (0, tone ("ss-test-a.wav", 55.0), e2); ip.loadSound (1, tone ("ss-test-b.wav", 49.0), e2);
        ip.prepareToPlay (44100.0, 512); ip.renderNow();
        juce::AudioBuffer<float> buf (2, 512);
        auto play = [&] (std::initializer_list<juce::MidiMessage> msgs, int blocks = 1)
        {
            juce::MidiBuffer mb; for (auto& m : msgs) mb.addEvent (m, 0);
            ip.processBlock (buf, mb);
            for (int i = 1; i < blocks; ++i) { juce::MidiBuffer none; ip.processBlock (buf, none); }
        };
        auto set = [&] (std::function<void (ss::Settings&)> f) { ip.edit (f); ip.pushInstrument(); };
        // 808 slide: an overlapping note doesn't restart the sound, it slides to the new pitch
        set ([] (ss::Settings& st) { st.voiceMode = 1; st.slide808 = true; st.slideMs = 50.0f; });
        play ({ juce::MidiMessage::noteOn (1, 48, 0.9f) }, 8);
        const double posBefore = ip.voicePosForTests();
        play ({ juce::MidiMessage::noteOn (1, 55, 0.9f) });
        check (ip.voicePosForTests() > posBefore, "808 slide: the overlapping note keeps the sound going (no restart)");
        const float mid = ip.voicePitchForTests();
        check (mid > 48.0f && mid < 55.0f, "808 slide: halfway through, the pitch is between the notes (" + juce::String (mid, 2) + ")");
        play ({}, 6);
        check (std::abs (ip.voicePitchForTests() - 55.0f) < 0.01f, "808 slide: it lands on the new note after the slide time");
        play ({ juce::MidiMessage::noteOff (1, 55) }, 3);
        check (std::abs (ip.voicePitchForTests() - 48.0f) < 0.01f || ip.voicePitchForTests() < 55.0f, "let go of the top note: it slides back to the note still held");
        play ({ juce::MidiMessage::noteOff (1, 48), juce::MidiMessage::allNotesOff (1) }, 4);
        // MONO without slides: a new note restarts
        set ([] (ss::Settings& st) { st.slide808 = false; st.voiceMode = 1; st.glideMs = 0.0f; });
        play ({ juce::MidiMessage::noteOn (1, 48, 0.9f) }, 8);
        play ({ juce::MidiMessage::noteOn (1, 50, 0.9f) });
        check (ip.voicePosForTests() < 600.0 && ip.activeVoicesForTests() == 1, "MONO: a new note restarts the sound, one voice");
        play ({ juce::MidiMessage::allNotesOff (1) }, 4);
        // glide (ALWAYS): even a new, separate note glides from the last one
        set ([] (ss::Settings& st) { st.voiceMode = 1; st.glideMs = 100.0f; st.glideMode = 0; });
        play ({ juce::MidiMessage::noteOn (1, 40, 0.9f), juce::MidiMessage::noteOff (1, 40) }, 2);
        play ({ juce::MidiMessage::noteOn (1, 52, 0.9f) }, 2);
        const float g = ip.voicePitchForTests();
        check (g > 40.0f && g < 52.0f, "glide: a new note starts at the last one and glides (" + juce::String (g, 2) + ")");
        play ({ juce::MidiMessage::allNotesOff (1) }, 4);
        // pitch bend: the DAW's pitch (FL Studio's channel pitch) moves the note by the bend range
        set ([] (ss::Settings& st) { st.glideMs = 0.0f; st.bendRange = 12.0f; st.mpe = false; });
        play ({ juce::MidiMessage::noteOn (1, 48, 0.9f), juce::MidiMessage::pitchWheel (1, 16383) }, 2);
        check (std::abs (ip.voicePitchForTests() - 60.0f) < 0.05f, "pitch bend all the way up with a 12 st range: an octave up");
        play ({ juce::MidiMessage::pitchWheel (1, 8192), juce::MidiMessage::allNotesOff (1) }, 4);
        // POLY: two notes, two voices
        set ([] (ss::Settings& st) { st.voiceMode = 0; });
        play ({ juce::MidiMessage::noteOn (2, 48, 0.9f), juce::MidiMessage::noteOn (3, 55, 0.9f) }, 2);
        check (ip.activeVoicesForTests() == 2, "POLY: a chord plays every note");
        // MPE: a bend on one note's channel moves only that note
        set ([] (ss::Settings& st) { st.mpe = true; st.mpeRange = 48.0f; });
        play ({ juce::MidiMessage::pitchWheel (3, 8192 + 2048) }, 1);
        check (std::abs (ip.voicePitchForTests() - 67.0f) < 0.1f, "MPE: the newest note's own channel bends only it (+12 of 48 st)");
        play ({ juce::MidiMessage::allNotesOff (1) }, 4);
        // the settings come back with the project
        ss::Settings st2; st2.fromTree (ip.getSettings().toTree());
        check (st2.mpe && st2.voiceMode == 0 && std::abs (st2.bendRange - 12.0f) < 0.01f, "the instrument's settings are saved with the project");
    }
    {
        // night: a long file name slides when hovered and eases home when left; a short one never moves
        ss::ui::MarqueeLabel m; m.setBounds (0, 0, 120, 30); m.font = ss::ui::body (16.5f, true);
        m.setText ("F1LTHY LUKRATIVE KICK ONE SHOT AVALANCHE");
        m.setHovered (true); m.advanceForTests (0.3);
        check (m.offsetForTests() == 0.0f, "a long name waits a moment before it slides");
        m.advanceForTests (2.0);
        const float moved = m.offsetForTests();
        check (moved > 30.0f, "hovered, a long name slides along (" + juce::String (moved, 0) + " px after 2.3 s)");
        m.setHovered (false); m.advanceForTests (1.0);
        check (m.offsetForTests() == 0.0f, "let go, it eases back to the start");
        ss::ui::MarqueeLabel shortName; shortName.setBounds (0, 0, 300, 30); shortName.setText ("808 - Spinz 2020");
        shortName.setHovered (true); shortName.advanceForTests (3.0);
        check (shortName.offsetForTests() == 0.0f, "a name that fits never moves");
    }
    ed.reset();
}
#endif


#if ! SS_ENGINE_ONLY
// ---- Undo, redo and waveform edits through the processor ----------------------------------------------------------------

// ---- Null test: the exported file against what the plugin plays ----------------------------------------------------------
// Renders the export file exactly like the Save sound / Drag to DAW buttons do, reads it back from disk, plays the sound
// through processBlock with a MIDI note (the way the DAW hears it), flips one and adds them. What's left is the difference.
struct NullResult { double residualDb = 0, peakDb = 0; int clipped = 0; int samples = 0; };
static NullResult nullTest (SoundStitchProcessor& p, double rate, int bits, const juce::File& dir, const juce::String& name)
{
    NullResult res;
    p.prepareToPlay (rate, 512);
    p.renderNow();
    // 1. the export, written and read back like any WAV the DAW would load
    const auto rendered = p.renderForExport (rate);
    const auto file = dir.getChildFile (name + ".wav");
    writeWav (file, rendered, rate, bits);
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (file));
    juce::AudioBuffer<float> exported (2, (int) rd->lengthInSamples);
    rd->read (&exported, 0, exported.getNumSamples(), 0, true, true);
    // 2. playback: one note at C3 (original pitch), full velocity, in 512-sample blocks
    juce::AudioBuffer<float> played (2, exported.getNumSamples());
    played.clear();
    juce::AudioBuffer<float> block (2, 512);
    for (int pos = 0; pos < played.getNumSamples(); pos += 512)
    {
        juce::MidiBuffer midi;
        if (pos == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 127), 0);
        const int n = juce::jmin (512, played.getNumSamples() - pos);
        block.setSize (2, n, false, false, true);
        p.processBlock (block, midi);
        for (int ch = 0; ch < 2; ++ch) played.copyFrom (ch, pos, block, ch, 0, n);
    }
    // 3. flip one, add, measure
    double peak = 0, resid = 0;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < played.getNumSamples(); ++i)
        {
            const double a = played.getSample (ch, i), e = exported.getSample (ch, i);
            peak = juce::jmax (peak, std::abs (a));
            resid = juce::jmax (resid, std::abs (a - e));
            if (std::abs (e) >= 0.9999 && std::abs (a) > 1.0) ++res.clipped;
        }
    res.residualDb = juce::Decibels::gainToDecibels (resid, -200.0);
    res.peakDb = juce::Decibels::gainToDecibels (peak, -200.0);
    res.samples = played.getNumSamples();
    file.deleteFile();
    return res;
}

static void nullTests()
{
    std::cout << "Null test: export vs playback" << std::endl;
    juce::ScopedJuceInitialiser_GUI gui;
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ss-null");
    dir.createDirectory();
    for (int hq = 0; hq < 2; ++hq)
    {
        SoundStitchProcessor p;
        p.setSoundForTests (0, makeKick());
        p.setSoundForTests (1, make808());
        p.hq = hq == 1;
        p.edit ([] (Settings& s) { s.outputDb = -6.0f; s.level = 0; s.slide808 = false; });   // (808 slide off: the second run's note would slide on from the first one's instead of starting)
        //   // below 0 dB, SOFT CLIP (OFF is the V11 default and lets peaks over 0 dB clip in 24-bit)
        auto r = nullTest (p, 48000.0, 32, dir, "f32");
        check (r.residualDb < -120.0, "export (32-bit float) nulls with playback" + juce::String (hq ? " (HQ)" : "") + ": " + juce::String (r.residualDb, 1) + " dB left");
        r = nullTest (p, 48000.0, 24, dir, "i24");
        check (r.residualDb < -125.0, "export (24-bit) nulls with playback to the 24-bit floor" + juce::String (hq ? " (HQ)" : "") + ": " + juce::String (r.residualDb, 1) + " dB left");
    }
    // a loud stitch (Sound A at +12 dB): each level mode
    const char* names[] { "SOFT CLIP", "NORMALIZE", "OFF" };
    for (int lv = 0; lv < 3; ++lv)
    {
        SoundStitchProcessor p;
        p.setSoundForTests (0, makeKick());
        p.setSoundForTests (1, make808());
        p.hq = true;
        p.edit ([lv] (Settings& s) { s.volDbA = 12.0f; s.volDbB = 6.0f; s.level = lv; });
        const auto r = nullTest (p, 96000.0, 24, dir, "loud");
        const auto& inf = p.getRenderedResult()->info;
        const juce::String what = juce::String (names[lv]) + " (raw peak " + juce::String (inf.rawPeakDb, 1) + " dB, now " + juce::String (inf.peakDb, 1) + " dB)";
        check (inf.rawPeakDb > 1.0f, "the loud test really goes over 0 dB: " + juce::String (inf.rawPeakDb, 1) + " dB");
        if (lv == 0) check (inf.peakDb <= -0.09f && r.residualDb < -125.0, what + ": never passes -0.1 dB, the 24-bit export nulls (" + juce::String (r.residualDb, 1) + " dB)");
        if (lv == 1) check (std::abs (inf.peakDb + 0.3f) < 0.01f && r.residualDb < -125.0, what + ": peak at -0.3 dB, the 24-bit export nulls (" + juce::String (r.residualDb, 1) + " dB)");
        if (lv == 2) check (r.residualDb > -20.0, what + ": OFF still clips in 24-bit, as the warning says (" + juce::String (r.residualDb, 1) + " dB left)");
    }
    {
        check (juce::approximatelyEqual (softClip (0.4f), 0.4f) && juce::approximatelyEqual (softClip (-0.5f), -0.5f), "soft clip leaves everything up to -6 dB untouched");
        float prev = 0.0f; bool smooth = true;
        for (int i = 1; i <= 4000; ++i) { const float y = softClip (i * 0.001f); smooth = smooth && y >= prev && y < 0.98856f; prev = y; }
        check (smooth, "soft clip rises smoothly and stays under -0.1 dB up to +12 dB in");
    }
}


// --null kick.wav body.wav: the null test on real files, with the settings from a real session (Sound A at +12 dB)
static int nullFiles (const juce::String& a, const juce::String& b)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ss-null");
    dir.createDirectory();
    for (float outDb : { -0.8f, -8.0f })
        for (int bits : { 24, 32 })
        {
            SoundStitchProcessor p; juce::String err;
            p.loadSound (0, juce::File (a), err); p.loadSound (1, juce::File (b), err);
            p.hq = true;
            p.edit ([outDb] (Settings& s) { s.keyAuto = false; s.volDbA = 12.0f; s.keepMs = 65.9f; s.fadeMs = 6.0f; s.xfadeMs = 24.9f; s.outputDb = outDb; });
            const auto r = nullTest (p, 96000.0, bits, dir, "real");
            std::cout << "OUTPUT " << outDb << " dB, " << (bits == 32 ? "32-bit float" : "24-bit") << ": peak " << juce::String (r.peakDb, 1)
                      << " dB, left after the null " << juce::String (r.residualDb, 1) << " dB, clipped samples " << r.clipped << std::endl;
        }
    return 0;
}


// --looks kick.wav body.wav outdir: the plug-in in each look, with real sounds (STITCH, BLEND, effects, and the preset menu open)
static int lookShots (const juce::String& a, const juce::String& b, const juce::String& outDir)
{
    using namespace ss::ui;
    juce::ScopedJuceInitialiser_GUI gui;
    SoundStitchProcessor p; juce::String err;
    p.loadSound (0, juce::File (a), err); p.loadSound (1, juce::File (b), err);
    p.edit ([] (Settings& s) { s.keyAuto = false; s.volDbA = 12.0f; s.keepMs = 65.9f; s.fadeMs = 6.0f; s.xfadeMs = 24.9f; });
    {
        auto& st = p.editSettings();   // effect chains to show on the Effects page
        st.chainA.effects.push_back (createEffect ("Clipper"));
        st.chainA.effects.push_back (createEffect ("Splitter L/M/H"));
        st.chainA.effects.push_back (createEffect ("Saturation"));
        st.chainB.effects.push_back (createEffect ("Distortion"));
        st.chainB.effects.push_back (createEffect ("EQ"));
        st.chainC.effects.push_back (createEffect ("Compressor"));
        p.settingsChanged();
    }
    p.prepareToPlay (44100.0, 512);
    p.renderNow();
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto* e = dynamic_cast<SoundStitchEditor*> (ed.get());
    if (e == nullptr) return 1;
    e->setUiScale (1.0f);
    e->setSimple (false);
    const juce::File dir (outDir); dir.createDirectory();
    auto pump = [] { for (int i = 0; i < 4; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (25); };
    auto save = [&] (const juce::Image& im, const juce::String& name)
    {
        auto f = dir.getChildFile (name + ".png"); f.deleteFile();
        juce::FileOutputStream fo (f); juce::PNGImageFormat png; png.writeImageToStream (im, fo);
    };
    const auto views = e->snapshotViewsForTests();
    auto view = [&] (const juce::String& n) { for (auto& [name, fn] : views) if (name == n) fn(); };
    // Thomas's own colours: A red, B blue, the third (accents: seam, tags, lit buttons) purple
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    for (int lk : { 4, 1, 2, 0 })
    {
        setLook (lk);
        e->lookChangedForTests();
        relayoutAll (*ed);
        const auto name = lookNames()[lk];
        view ("blend"); pump(); save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), name + " 2 Blend");
        view ("effects-splitter"); pump(); save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), name + " 3 Effects");
        view ("effects-eq"); pump(); save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), name + " 3b Effects EQ");
        e->showStitchForTests(); pump();
        auto main = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        save (main, name + " 1 Stitch");
        // the preset menu, open under its button
        juce::PopupMenu m;
        m.addSectionHeader ("PRESETS");
        m.addItem (1, "Init (start fresh)");
        for (auto n : { "Avalanche x Hijack", "Hard 808 splice", "Punchy kick, long tail", "Soft clip demo" }) m.addItem (10, n, true, juce::String (n) == "Avalanche x Hijack");
        m.addSeparator();
        m.addItem (2, "Show presets folder");
        const auto btn = e->presetButtonBoundsForTests();
        auto pic = menuPicture (ed->getLookAndFeel(), m, juce::jmax (260, btn.getWidth()), 2.0f, 3);
        {
            juce::Graphics g (main);
            g.setOpacity (1.0f);
            for (int i = 1; i <= 8; ++i)   // the menu's shadow
            {
                g.setColour (juce::Colours::black.withAlpha (0.05f));
                g.fillRoundedRectangle (juce::Rectangle<float> ((float) btn.getX() * 2.0f, (float) btn.getBottom() * 2.0f + 12.0f, (float) pic.getWidth(), (float) pic.getHeight())
                                            .expanded ((float) i * 3.0f).translated (0.0f, (float) i * 2.0f), 28.0f + (float) i * 3.0f);
            }
            g.setOpacity (1.0f);
            g.drawImageAt (pic, btn.getX() * 2, btn.getBottom() * 2 + 12);
        }
        save (main, name + " 4 Menu open");
        std::cout << name << " done" << std::endl;
    }
    // the Simple view (Studio): the main controls only, a shorter window; Advanced grows it back
    {
        setLook (4);
        e->lookChangedForTests();
        e->setSimple (true);
        p.edit ([] (Settings& st) { st.keyAuto = true; st.keyNote = 3; });   // tune to D#: both keys show "X -> D#1"
        e->syncForTests();
        relayoutAll (*ed); pump();
        e->showStitchForTests(); pump();
        save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), "Simple 1 Stitch");
        view ("blend"); pump(); save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), "Simple 2 Blend");
        view ("effects-splitter"); pump(); save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), "Simple 3 Effects");
        e->setSimple (false);
        // Advanced, Blend: the ring mod envelope off (the default), then turned on: thin dotted lines
        view ("blend"); e->blendEnvelopeForTests (false); pump(); save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), "Advanced Blend envelope off");
        e->blendEnvelopeForTests (true); pump(); save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), "Advanced Blend envelope on");
        e->blendEnvelopeForTests (false);
        {
            auto& pf = ss::ui::prefs();
            const auto oldOn = pf.getValue ("signOn"), oldSig = pf.getValue ("signature");
            pf.setValue ("signature", "(SSORT)"); pf.setValue ("signOn", true);
            e->openSettingsForTests(); pump();
            save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), "Settings");
            if (oldOn.isEmpty()) pf.removeValue ("signOn"); else pf.setValue ("signOn", oldOn);
            if (oldSig.isEmpty()) pf.removeValue ("signature"); else pf.setValue ("signature", oldSig);
        }
        std::cout << "Simple done" << std::endl;
    }
    setLook (0);
    ed.reset();
    return 0;
}


// --motion kick.wav body.wav outdir: frames of the plug-in in use (Studio look), for GIFs
static int motionShots (const juce::String& a, const juce::String& b, const juce::String& outDir)
{
    using namespace ss::ui;
    juce::ScopedJuceInitialiser_GUI gui;
    SoundStitchProcessor p; juce::String err;
    p.loadSound (0, juce::File (a), err); p.loadSound (1, juce::File (b), err);
    p.edit ([] (Settings& s) { s.keyAuto = false; s.volDbA = 12.0f; s.keepMs = 65.9f; s.fadeMs = 6.0f; s.xfadeMs = 24.9f; });
    p.prepareToPlay (44100.0, 512);
    p.renderNow();
    setLook (4);
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto* e = dynamic_cast<SoundStitchEditor*> (ed.get());
    if (e == nullptr) return 1;
    e->setUiScale (1.0f);
    e->setSimple (false);
    e->lookChangedForTests();
    e->showStitchForTests();
    const juce::File dir (outDir); dir.createDirectory();
    int frame = 0; juce::String seq;
    auto shot = [&]
    {
        auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile (seq + juce::String::formatted ("_%04d.png", frame++)); f.deleteFile();
        juce::FileOutputStream fo (f); juce::PNGImageFormat png; png.writeImageToStream (im, fo);
    };
    auto ease = [] (double t) { return t < 0.5 ? 4 * t * t * t : 1 - std::pow (-2 * t + 2, 3) / 2; };
    const auto& rr = *p.getRenderedResult();
    const double sr = rr.sampleRate, seam = rr.info.stitchSample, len = rr.audio.getNumSamples();
    auto& cw = e->combinedWaveForTests();
    // 1. zoom: the whole sound into the seam, hold, back out a little
    seq = "1-zoom"; frame = 0;
    const double a0 = 0, b0 = len, a1 = seam - 0.045 * sr, b1 = seam + 0.03 * sr;
    for (int i = 0; i < 12; ++i) { cw.setView (a0, b0); cw.fitHeight(); shot(); }
    for (int i = 0; i <= 54; ++i)
    {
        const double t = ease (i / 54.0);
        const double la = std::log (b0 - a0), lb = std::log (b1 - a1), w = std::exp (la + (lb - la) * t);
        // anchored on the seam: it stays put on screen while everything around it opens up
        const double f0 = (seam - a0) / (b0 - a0), f1 = (seam - a1) / (b1 - a1), fr = f0 + (f1 - f0) * t;
        cw.setView (juce::jmax (0.0, seam - w * fr), seam + w * (1.0 - fr));
        shot();
    }
    for (int i = 0; i < 18; ++i) shot();
    // 2. the crossfade knob turned: 24.9 -> 2 -> 60 -> 24.9 ms, the seam redrawn as it goes
    seq = "2-crossfade"; frame = 0;
    auto xf = [&] (double from, double to, int n)
    {
        for (int i = 1; i <= n; ++i)
        {
            const float v = (float) (from + (to - from) * ease (i / (double) n));
            p.edit ([v] (Settings& s) { s.xfadeMs = v; });
            e->syncForTests();
            shot();
        }
    };
    e->syncForTests();
    cw.setView (a1 - 0.02 * sr, b1 + 0.03 * sr);
    for (int i = 0; i < 8; ++i) shot();
    xf (24.9, 2.0, 24); for (int i = 0; i < 6; ++i) shot();
    xf (2.0, 60.0, 34); for (int i = 0; i < 6; ++i) shot();
    xf (60.0, 24.9, 22); for (int i = 0; i < 10; ++i) shot();
    // 3. KEEP moved on the hit: the marker, the seam and the stitched sound follow
    seq = "3-keep"; frame = 0;
    auto keep = [&] (double from, double to, int n)
    {
        for (int i = 1; i <= n; ++i)
        {
            const float v = (float) (from + (to - from) * ease (i / (double) n));
            p.edit ([v] (Settings& s) { s.keepMs = v; });
            e->syncForTests();
            shot();
        }
    };
    for (int i = 0; i < 8; ++i) shot();
    keep (65.9, 30.0, 30); for (int i = 0; i < 6; ++i) shot();
    keep (30.0, 95.0, 40); for (int i = 0; i < 6; ++i) shot();
    keep (95.0, 65.9, 26); for (int i = 0; i < 10; ++i) shot();
    // 4. the preset menu: fades in (140 ms, eased) under its button, a row lit, then the next row
    seq = "4-menu"; frame = 0;
    juce::PopupMenu m;
    m.addSectionHeader ("PRESETS");
    m.addItem (1, "Init (start fresh)");
    for (auto n : { "Avalanche x Hijack", "Hard 808 splice", "Punchy kick, long tail", "Soft clip demo" }) m.addItem (10, n, true, juce::String (n) == "Avalanche x Hijack");
    m.addSeparator();
    m.addItem (2, "Show presets folder");
    const auto btn = e->presetButtonBoundsForTests();
    auto base = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    auto put = [&] (float alpha, int lit)
    {
        auto im = base.createCopy();
        auto pic = menuPicture (ed->getLookAndFeel(), m, juce::jmax (260, btn.getWidth()), 1.0f, lit);
        {
            juce::Graphics g (im);
            for (int i = 1; i <= 8; ++i)
            {
                g.setColour (juce::Colours::black.withAlpha (0.05f * alpha));
                g.fillRoundedRectangle (juce::Rectangle<float> ((float) btn.getX(), (float) btn.getBottom() + 6.0f, (float) pic.getWidth(), (float) pic.getHeight())
                                            .expanded ((float) i * 1.5f).translated (0.0f, (float) i), 14.0f + (float) i * 1.5f);
            }
            g.setOpacity (alpha);
            g.drawImageAt (pic, btn.getX(), btn.getBottom() + 6);
        }
        auto f = dir.getChildFile (seq + juce::String::formatted ("_%04d.png", frame++)); f.deleteFile();
        juce::FileOutputStream fo (f); juce::PNGImageFormat png; png.writeImageToStream (im, fo);
    };
    for (int i = 0; i < 10; ++i) put (0.0f, -1);
    for (int i = 0; i <= 5; ++i) { const float t = i / 5.0f; put (1.0f - std::pow (1.0f - t, 3.0f), -1); }   // 140 ms at 30 fps
    for (int i = 0; i < 10; ++i) put (1.0f, -1);
    for (int row : { 1, 2, 3, 4 }) for (int i = 0; i < 9; ++i) put (1.0f, row);
    for (int i = 0; i < 12; ++i) put (1.0f, 3);
    ed.reset();
    return 0;
}


static void blendColourTests()
{
    using namespace ss::ui;
    std::cout << "Blend colours" << std::endl;
    auto hueOf = [] (juce::Colour c) { return c.getHue() * 360.0f; };
    const auto red = juce::Colour (0xffe0473c), blue = juce::Colour (0xff3a6fe0), yellow = juce::Colour (0xffe8cf3a), teal = juce::Colour (0xff5fb4d8);
    const float rb = hueOf (paintMix (red, blue, 0.5f)), by = hueOf (paintMix (blue, yellow, 0.5f)), ry = hueOf (paintMix (red, yellow, 0.5f)), rt = hueOf (paintMix (red, teal, 0.5f));
    check (rb > 255.0f && rb < 320.0f, "red + blue mix to purple (hue " + juce::String (rb, 0) + ")");
    check (by > 75.0f && by < 160.0f, "blue + yellow mix to green (hue " + juce::String (by, 0) + ")");
    check (ry > 15.0f && ry < 50.0f, "red + yellow mix to orange (hue " + juce::String (ry, 0) + ")");
    check (rt > 250.0f && rt < 330.0f, "red + teal (Thomas's A and B) mix to purple (hue " + juce::String (rt, 0) + ")");
    check (paintMix (red, blue, 0.0f) == red && paintMix (red, blue, 1.0f) == blue, "all A is A's colour, all B is B's");
    // the blend says who is sounding
    auto weightsWith = [] (float dryA, float dryB, float ringMix)
    {
        Settings s; s.mode = 1; s.dryA = dryA; s.dryB = dryB; s.ringMix = ringMix; s.envA = 0; s.envD = 0; s.envS = 1; s.envR = 0;
        RenderInfo info;
        render (makeKick(), make808(), s, 44100.0, &info);
        if (info.mixB == nullptr) return -1.0f;
        double sum = 0; for (auto v : *info.mixB) sum += v;
        return (float) (sum / juce::jmax ((size_t) 1, info.mixB->size()));
    };
    const float onlyA = weightsWith (1.0f, 0.0f, 0.0f), onlyB = weightsWith (0.0f, 1.0f, 0.0f), allRing = weightsWith (1.0f, 1.0f, 1.0f);
    check (onlyA >= 0.0f && onlyA < 0.05f, "BLEND with only A dry: the colour is A's (" + juce::String (onlyA, 3) + ")");
    check (onlyB > 0.95f, "BLEND with only B dry: the colour is B's (" + juce::String (onlyB, 3) + ")");
    check (std::abs (allRing - 0.5f) < 0.05f, "BLEND all ring mod: half and half, the mixed colour (" + juce::String (allRing, 3) + ")");
    // the BLEND swap: B x A is a different sound when the ring is AM (A x (0.5 + 0.5 B)), and swapping twice is A x B again
    {
        auto am = [] (bool swapped)
        {
            Settings s; s.mode = 1; s.ringHow = 1; s.ringMix = 1.0f; s.blendSwapped = swapped;
            RenderInfo info; return render (makeKick(), make808(), s, 44100.0, &info);
        };
        const auto ab = am (false), ba = am (true), ab2 = am (false);
        double d = 0, d2 = 0;
        for (int i = 0; i < juce::jmin (ab.getNumSamples(), ba.getNumSamples()); ++i) d = juce::jmax (d, (double) std::abs (ab.getSample (0, i) - ba.getSample (0, i)));
        for (int i = 0; i < juce::jmin (ab.getNumSamples(), ab2.getNumSamples()); ++i) d2 = juce::jmax (d2, (double) std::abs (ab.getSample (0, i) - ab2.getSample (0, i)));
        check (d > 0.01 && d2 < 1.0e-6, "BLEND swap: B x A differs from A x B (AM), and swapping back is the same sound again");
    }
    // STITCH: the hit's start moved by hand (dragged or turned): the cut follows it, it is saved, double-click goes back to auto
    {
        Settings s; s.mode = 0;
        RenderInfo autoInfo, setInfo;
        render (makeKick(), make808(), s, 44100.0, &autoInfo);
        Settings t = s; t.hitStartMs = autoInfo.hitStartMs + 6.0f;
        const auto moved = render (makeKick(), make808(), t, 44100.0, &setInfo);
        check (std::abs (setInfo.hitStartMs - t.hitStartMs) < 4.5f, "hit start set by hand is used (" + juce::String (setInfo.hitStartMs, 1) + " ms for " + juce::String (t.hitStartMs, 1) + ", on a zero crossing)");
        check (moved.getNumSamples() > 0 && std::abs (setInfo.keepMs - autoInfo.keepMs) < 5.0f, "KEEP is measured from the new start");
        Settings u; u.fromTree (t.toTree());
        check (juce::approximatelyEqual (u.hitStartMs, t.hitStartMs), "the hit start is saved with the project");
    }
    // the instant preview while Mix / the ADSR turn: the parts of one render, mixed for other settings, are that sound
    {
        Settings s; s.mode = 1; s.ringMix = 0.2f;
        RenderInfo info;
        const auto first = render (makeKick(), make808(), s, 44100.0, &info);
        check (info.blendParts != nullptr && (int) info.blendParts->a.size() == first.getNumSamples(), "BLEND keeps its parts for the live preview");
        double worst = 0, peak = 0;
        const Settings before = s;
        for (float m : { 0.0f, 0.35f, 0.65f, 1.0f })
        {
            Settings t = before; t.ringMix = m; t.envD = 60.0f + 300.0f * m; t.envS = 0.3f + 0.5f * m; t.outputDb = -3.0f * m;
            const auto real = render (makeKick(), make808(), t, 44100.0, nullptr);
            std::vector<float> mono, w;
            blendPreview (*info.blendParts, t, mono, w);
            for (int i = 0; i < juce::jmin (real.getNumSamples(), (int) mono.size()); ++i)
            {
                const double r = 0.5 * (real.getSample (0, i) + real.getSample (1, i));
                worst = juce::jmax (worst, std::abs (r - mono[(size_t) i])); peak = juce::jmax (peak, std::abs (r));
            }
        }
        check (worst < 1.0e-4 * juce::jmax (1.0, peak), "BLEND live preview = the real render at other Mix / ADSR / Output (worst " + juce::String (worst, 7) + ")");
    }
}


// --motion6 kick.wav body.wav outdir: V6 in use: the Blend colours while MIX turns, and typing a value into KEEP
static int motion6 (const juce::String& a, const juce::String& b, const juce::String& outDir)
{
    using namespace ss::ui;
    juce::ScopedJuceInitialiser_GUI gui;
    SoundStitchProcessor p; juce::String err;
    p.loadSound (0, juce::File (a), err); p.loadSound (1, juce::File (b), err);
    p.edit ([] (Settings& s) { s.keyAuto = false; s.volDbA = 12.0f; s.keepMs = 65.9f; s.fadeMs = 6.0f; s.xfadeMs = 24.9f; });
    p.prepareToPlay (44100.0, 512);
    p.renderNow();
    setLook (4);
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto* e = dynamic_cast<SoundStitchEditor*> (ed.get());
    if (e == nullptr) return 1;
    e->setUiScale (1.0f);
    e->setSimple (false);
    e->lookChangedForTests();
    const juce::File dir (outDir); dir.createDirectory();
    int frame = 0; juce::String seq;
    auto shot = [&]
    {
        auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile (seq + juce::String::formatted ("_%04d.png", frame++)); f.deleteFile();
        juce::FileOutputStream fo (f); juce::PNGImageFormat png; png.writeImageToStream (im, fo);
    };
    auto ease = [] (double t) { return t < 0.5 ? 4 * t * t * t : 1 - std::pow (-2 * t + 2, 3) / 2; };
    // 1. BLEND: MIX turned 0 -> 100 % -> 35 %; the waveform's colour follows what it is made of
    seq = "5-blend-mix"; frame = 0;
    for (auto& [name, fn] : e->snapshotViewsForTests()) if (name == "blend") fn();
    auto setMix = [&] (float v) { p.edit ([v] (Settings& s) { s.ringMix = v; s.envA = 2.0f; s.envD = 80.0f; s.envS = 0.8f; s.envR = 300.0f; }); e->syncForTests(); };
    setMix (0.0f);
    auto& bw = e->blendWaveForTests();
    bw.setView (0, 1.4 * 44100.0);
    for (int i = 0; i < 12; ++i) shot();
    // the Mix knob turned the way a hand does: the panel's own live preview, no render between frames
    auto& mk = e->mixKnobForTests();
    mk.heldForTests = true;
    int previewFrames = 0, turnFrames = 0;
    auto turn = [&] (float from, float to, int n) { for (int i = 1; i <= n; ++i) { mk.setValue (from + (to - from) * ease (i / (double) n), juce::sendNotificationSync); previewFrames += e->blendShowingPreviewForTests() ? 1 : 0; ++turnFrames; bw.setView (0, 1.4 * 44100.0); shot(); } };
    turn (0.0f, 1.0f, 54); for (int i = 0; i < 14; ++i) shot();
    turn (1.0f, 0.35f, 36); for (int i = 0; i < 14; ++i) shot();
    mk.heldForTests = false;
    std::cout << "  mix turned: live preview on " << previewFrames << " of " << turnFrames << " frames" << std::endl;
    // 3. KEEP turned slowly left to right and back: markers glide, the stitched sound fades into its new shape
    {
        seq = "7-keep-turn"; frame = 0;
        e->showStitchForTests();
        e->syncForTests();
        double clock = 100.0;
        std::function<void (juce::Component&)> tickAll = [&] (juce::Component& c)
        {
            if (auto* w = dynamic_cast<WaveView*> (&c)) w->tick (clock);
            for (auto* ch : c.getChildren()) tickAll (*ch);
        };
        auto step = [&] { clock += 1.0 / 30.0; tickAll (*ed); shot(); };
        auto& keep = e->keepKnobForTests();
        auto& cw = e->combinedWaveForTests();
        const double sr = p.getRenderedResult()->sampleRate;
        cw.setView (0.0, 0.16 * sr);
        for (int i = 0; i < 10; ++i) step();
        keep.heldForTests = true;
        auto turnTo = [&] (double from, double to, int n)
        {
            for (int i = 1; i <= n; ++i)
            {
                keep.setValue (from + (to - from) * ease (i / (double) n), juce::sendNotificationSync);
                e->syncForTests();
                cw.setView (0.0, 0.16 * sr);
                step();
            }
        };
        turnTo (65.9, 25.0, 45);
        for (int i = 0; i < 6; ++i) step();
        turnTo (25.0, 120.0, 90);
        for (int i = 0; i < 6; ++i) step();
        turnTo (120.0, 65.9, 45);
        keep.heldForTests = false;
        e->syncForTests();
        for (int i = 0; i < 14; ++i) step();
    }
    // 2. KEEP: right-click, type 80, Return
    seq = "6-type-keep"; frame = 0;
    e->showStitchForTests();
    e->syncForTests();
    for (int i = 0; i < 12; ++i) shot();
    auto& k = e->keepKnobForTests();
    k.startTyping();
    for (int i = 0; i < 12; ++i) shot();
    for (auto t : { "8", "80" }) { if (auto* box = k.typingBox()) box->setText (t, false); for (int i = 0; i < 9; ++i) shot(); }
    for (int i = 0; i < 6; ++i) shot();
    k.finishTyping (true);
    for (int i = 0; i < 3; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    e->syncForTests();
    for (int i = 0; i < 30; ++i) shot();
    ed.reset();
    return 0;
}

static void undoTests()
{
    std::cout << "Undo and editing" << std::endl;
    juce::ScopedJuceInitialiser_GUI gui;
    SoundStitchProcessor p;
    p.setSoundForTests (0, makeKick());
    p.setSoundForTests (1, make808());
    p.checkpoint (true);
    p.edit ([] (Settings& s) { s.volDbA = -6.0f; });
    p.edit ([] (Settings& s) { s.volDbA = -9.0f; });   // within 0.5 s: the same step
    check (juce::approximatelyEqual (p.getSettings().volDbA, -9.0f), "a knob change is made");
    p.undo();
    check (juce::approximatelyEqual (p.getSettings().volDbA, 0.0f), "undo brings the knob back (one knob move = one step)");
    p.redo();
    check (juce::approximatelyEqual (p.getSettings().volDbA, -9.0f), "redo puts it back");

    const int lenB = p.getSound (1).audio.getNumSamples();
    Edit del; del.type = Edit::remove; del.a = 0.2; del.b = 0.4;
    p.applyWaveEdit (1, del);
    check (p.getSound (1).audio.getNumSamples() == lenB - (int) std::round (0.2 * 44100), "delete on Sound B shortens it");
    check (p.getSound (1).analysis.pitchHz > 40, "Sound B is analysed again after the edit");
    p.undoToggle();
    check (p.getSound (1).audio.getNumSamples() == lenB, "Cmd+Z undoes the edit");
    p.undoToggle();
    check (p.getSound (1).audio.getNumSamples() == lenB - (int) std::round (0.2 * 44100), "Cmd+Z again brings it back (FL Studio style)");
    p.undo(); p.undo();
    check (juce::approximatelyEqual (p.getSettings().volDbA, 0.0f) && p.getSound (1).audio.getNumSamples() == lenB, "Cmd+Opt+Z steps further back");
    p.redo();
    check (juce::approximatelyEqual (p.getSettings().volDbA, -9.0f), "Cmd+Shift+Z steps forward");

    p.renderNow();
    const int before = p.getRendered().getNumSamples();
    check (p.copyToClipboard (2, 0.0, 0.05), "copy from the combined sound");
    p.applyWaveEdit (2, p.makePaste (0.1, 0.1));
    p.renderNow();
    check (std::abs (p.getRendered().getNumSamples() - (before + (int) std::round (0.05 * p.getHostRate()))) <= 2, "paste on the combined sound adds the clip");
    p.edit ([] (Settings& s) { s.balance = 0.3f; });
    p.renderNow();
    check (std::abs (p.getRendered().getNumSamples() - (before + (int) std::round (0.05 * p.getHostRate()))) <= 2, "combined edits stay when a setting changes");
    juce::MemoryBlock state;
    p.getStateInformation (state);
    SoundStitchProcessor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    check (q.getCombinedEdits().size() == 1 && q.getCombinedEdits()[0].clip != nullptr, "combined edits are saved with the project");
    p.undo(); p.undo();
    p.renderNow();
    check (p.getRendered().getNumSamples() == before, "undo removes the paste");
}
#endif


// ---- The icon sheet: options for the load / replace icon and the polarity flip, at large and real size ----------------
static int iconSheet (const juce::String& outDir)
{
    using namespace ss::ui;
    juce::File dir (outDir); dir.createDirectory();
    setLook (4);   // Studio, Thomas's colours
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    const float k = 2.0f;   // retina
    const int W = 1400, H = 820;
    juce::Image img (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
    juce::Graphics g (img);
    g.addTransform (juce::AffineTransform::scale (k));
    g.fillAll (page());
    auto title = [&] (const juce::String& t, int y) { g.setColour (text()); g.setFont (heading (24.0f)); g.drawText (t, 40, y, 1000, 30, juce::Justification::left); };
    auto label = [&] (const juce::String& t, juce::Rectangle<float> r) { g.setColour (dim()); g.setFont (mono (11.0f)); g.drawFittedText (t, r.toNearestInt(), juce::Justification::centredTop, 2); };
    const auto col = soundColours().a;
    // a cell: the icon large, as it sits (bare), and hovered (the border and soft light that show it can be clicked), then real size
    auto cell = [&] (float x, float y, const juce::String& name, int icon, bool flipped, bool lit)
    {
        auto c = juce::Rectangle<float> (x, y, 200, 210);
        g.setColour (card()); g.fillRoundedRectangle (c, 14.0f);
        g.setColour (line()); g.drawRoundedRectangle (c.reduced (0.5f), 14.0f, 1.0f);
        const auto ic = lit ? lookColour (col) : text().withAlpha (0.88f);
        auto big = juce::Rectangle<float> (x + 20, y + 22, 72, 72), hov = juce::Rectangle<float> (x + 108, y + 22, 72, 72);
        drawIconForSheet (g, big.reduced (10), icon, ic, flipped);
        // hovered: a soft light under it, its clickable edge shows, and it grows a little and brightens
        drawGlow (g, hov.getCentre(), 56.0f, lit ? lookColour (col) : juce::Colours::white, lit ? 0.3f : 0.14f);
        g.setColour (text().withAlpha (0.22f)); g.drawRoundedRectangle (hov.reduced (2), 10.0f, 1.0f);
        drawIconForSheet (g, hov.reduced (6), icon, lit ? lookColour (col).brighter (0.25f) : juce::Colours::white, flipped);
        label ("as it sits", big.withY (y + 98).withHeight (16)); label ("hovered", hov.withY (y + 98).withHeight (16));
        // real size, in a strip like the card header
        auto strip = juce::Rectangle<float> (x + 20, y + 124, 160, 34);
        g.setColour (field()); g.fillRoundedRectangle (strip, 8.0f);
        drawIconForSheet (g, strip.withSizeKeepingCentre (26, 26), icon, ic, flipped);
        g.setColour (text()); g.setFont (body (13.0f, true));
        g.drawText (name, (int) x + 10, (int) y + 168, 180, 30, juce::Justification::centred);
    };
    title ("Load / replace a sound", 28);
    const std::pair<const char*, int> loads[] { { "A  waveform, no box", FlatButton::loadWave }, { "B  tray + arrow up (your sketch)", FlatButton::loadTray },
                                                { "C  folder with a wave", FlatButton::loadFolder }, { "D  sound file", FlatButton::loadFile },
                                                { "E  wave into a tray", FlatButton::loadInto }, { "F  library (stack)", FlatButton::loadStack } };
    for (int i = 0; i < 6; ++i) cell (40.0f + i * 220.0f, 70.0f, loads[i].first, loads[i].second, false, false);
    title ("Polarity flip  (bare, no box; clicked = it turns over and lights up)", 320);
    const std::pair<const char*, int> pols[] { { "1  sine", FlatButton::polSine }, { "2  sine on the zero line", FlatButton::polSineBar },
                                               { "3  sine + faint mirror", FlatButton::polMirror } };
    for (int i = 0; i < 3; ++i)
    {
        cell (40.0f + i * 440.0f, 362.0f, juce::String (pols[i].first) + "  (off)", pols[i].second, false, false);
        cell (40.0f + i * 440.0f + 210.0f, 362.0f, juce::String (pols[i].first) + "  (on)", pols[i].second, true, true);
    }
    g.setColour (dim()); g.setFont (body (13.0f));
    g.drawText ("Off: left half up, right half down.  On: it flips over (left down, right up) and takes the sound's colour.  The polarity icons move away from the load icons so they no longer look alike.",
                40, 600, 1320, 20, juce::Justification::left);
    juce::PNGImageFormat png;
    auto f = dir.getChildFile ("Icon options.png"); f.deleteFile();
    juce::FileOutputStream os (f); png.writeImageToStream (img, os);
    std::cout << "icons -> " << f.getFullPathName() << std::endl;
    // the flip, moving: hover (it grows, brightens, a light comes up under it), click (it turns over, takes the colour), click back
    {
        auto fdir = dir.getChildFile ("flip"); fdir.createDirectory();
        const int FW = 900, FH = 300, frames = 150;
        const int icons[] { FlatButton::polSine, FlatButton::polSineBar, FlatButton::polMirror };
        auto ease = [] (double t) { t = juce::jlimit (0.0, 1.0, t); return t * t * (3.0 - 2.0 * t); };
        for (int fr = 0; fr < frames; ++fr)
        {
            const double t = fr / 30.0;   // seconds
            // timeline: 0-0.6 rest, 0.6-1.0 hover in, 1.4 click -> on (0.35 s flip), 3.0 click -> off, 4.2 hover out
            const double hover = ease ((t - 0.6) / 0.4) * (1.0 - ease ((t - 4.2) / 0.4));
            const double on = ease ((t - 1.4) / 0.35) * (1.0 - ease ((t - 3.0) / 0.35));
            juce::Image im (juce::Image::ARGB, (int) (FW * k), (int) (FH * k), true);
            juce::Graphics gg (im);
            gg.addTransform (juce::AffineTransform::scale (k));
            gg.fillAll (page());
            for (int i = 0; i < 3; ++i)
            {
                auto c = juce::Rectangle<float> (30.0f + i * 290.0f, 30.0f, 260.0f, 240.0f);
                gg.setColour (card()); gg.fillRoundedRectangle (c, 16.0f);
                const auto centre = c.getCentre().translated (0, -16);
                const float size = 90.0f * (float) (1.0 + 0.14 * hover);
                const auto iconCol = juce::Colours::white.withAlpha ((float) (0.82 + 0.18 * hover)).interpolatedWith (lookColour (col).brighter ((float) (0.2 * hover)), (float) on);
                if (hover > 0.01 || on > 0.01) drawGlow (gg, centre, 80.0f, on > 0.5 ? lookColour (col) : juce::Colours::white, (float) (0.12 * hover + 0.2 * on));
                if (hover > 0.01) { gg.setColour (text().withAlpha ((float) (0.22 * hover))); gg.drawRoundedRectangle (juce::Rectangle<float> (size + 24, size + 24).withCentre (centre), 12.0f, 1.0f); }
                // the turn: squash to a line and open out upside down
                const double turn = on;   // 0 off .. 1 on
                const float sy = (float) std::cos (turn * juce::MathConstants<double>::pi);   // 1 -> -1
                juce::Graphics::ScopedSaveState st (gg);
                gg.addTransform (juce::AffineTransform::scale (1.0f, std::abs (sy) < 0.04f ? 0.04f : std::abs (sy), centre.x, centre.y));
                drawIconForSheet (gg, juce::Rectangle<float> (size, size).withCentre (centre), icons[i], iconCol, sy < 0.0f);
            }
            gg.setColour (dim()); gg.setFont (mono (12.0f));
            const char* names[] { "1  sine", "2  sine on the zero line", "3  sine + faint mirror" };
            for (int i = 0; i < 3; ++i) gg.drawText (names[i], 30 + i * 290, 232, 260, 20, juce::Justification::centred);
            auto f2 = fdir.getChildFile ("flip_" + juce::String (fr).paddedLeft ('0', 4) + ".png"); f2.deleteFile();
            juce::FileOutputStream o2 (f2); juce::PNGImageFormat p2; p2.writeImageToStream (im, o2);
        }
        std::cout << "flip frames -> " << fdir.getFullPathName() << std::endl;
    }
    return 0;
}


// ---- Chosen icons, moving: the folder that stacks when clicked, the polarity wave that swaps with its mirror -------------
static int iconMotion (const juce::String& outDir)
{
    using namespace ss::ui;
    juce::File dir (outDir); dir.createDirectory();
    setLook (4);
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    const auto col = lookColour (soundColours().a);
    const float k = 2.0f;
    auto ease = [] (double t) { t = juce::jlimit (0.0, 1.0, t); return t * t * (3.0 - 2.0 * t); };
    auto sineAt = [] (float x0, float x1, float y, float amp)   // one cycle: left half up, right half down (amp < 0: turned over)
    {
        juce::Path p; p.startNewSubPath (x0, y);
        for (int i = 1; i <= 64; ++i) { const float t = (float) i / 64.0f; p.lineTo (x0 + (x1 - x0) * t, y - std::sin (t * juce::MathConstants<float>::twoPi) * amp); }
        return p;
    };
    // the clickable area on hover: just the four rounded corners, soft
    auto corners = [] (juce::Graphics& g, juce::Rectangle<float> r, float alpha)
    {
        if (alpha <= 0.01f) return;
        const float rad = juce::jmin (8.0f, r.getWidth() * 0.07f), leg = juce::jmin (9.0f, r.getWidth() * 0.08f);
        g.setColour (text().withAlpha (alpha));
        juce::Path p;
        auto corner = [&] (float x, float y, float dx, float dy)
        {
            p.startNewSubPath (x + dx * (rad + leg), y);
            p.lineTo (x + dx * rad, y);
            p.quadraticTo (x, y, x, y + dy * rad);
            p.lineTo (x, y + dy * (rad + leg));
        };
        corner (r.getX(), r.getY(), 1, 1); corner (r.getRight(), r.getY(), -1, 1);
        corner (r.getX(), r.getBottom(), 1, -1); corner (r.getRight(), r.getBottom(), -1, -1);
        g.strokePath (p, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    auto folderPath = [] (juce::Rectangle<float> r)
    {
        juce::Path f;
        f.startNewSubPath (r.getX(), r.getBottom());
        f.lineTo (r.getX(), r.getY());
        f.lineTo (r.getX() + r.getWidth() * 0.36f, r.getY());
        f.lineTo (r.getX() + r.getWidth() * 0.46f, r.getY() + r.getHeight() * 0.16f);
        f.lineTo (r.getRight(), r.getY() + r.getHeight() * 0.16f);
        f.lineTo (r.getRight(), r.getBottom());
        f.closeSubPath();
        return f;
    };
    // draw one icon at a state: hover 0..1 (grows, brightens, light under it, corners), on 0..1 (the click)
    auto drawLoad = [&] (juce::Graphics& g, juce::Point<float> c, float size, double hover, double on)
    {
        const float s = size * (float) (1.0 + 0.12 * hover);
        drawGlow (g, c, s * 1.05f, on > 0.5 ? col : juce::Colours::white, (float) (0.10 * hover + 0.22 * on));
        corners (g, juce::Rectangle<float> (size * 1.5f, size * 1.5f).withCentre (c), (float) (0.32 * hover));
        const float w = juce::jmax (1.6f, s * 0.06f);
        auto front = juce::Rectangle<float> (s * 0.84f, s * 0.64f).withCentre (c.translated (-s * 0.04f * (float) on, s * 0.05f * (float) on));
        const auto bright = juce::Colours::white.withAlpha ((float) (0.8 + 0.2 * hover)).interpolatedWith (col.brighter ((float) (0.25 * hover)), (float) on);
        // the stack slides out behind it when clicked
        for (int layer = 2; layer >= 1; --layer)
        {
            const float off = (float) on * s * 0.09f * (float) layer;
            if (off < 0.3f) continue;
            auto r = front.translated (off, -off);
            g.setColour (bright.withAlpha ((float) (0.5 - 0.15 * layer) * (float) on));
            g.strokePath (folderPath (r), juce::PathStrokeType (w * 0.85f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour (card()); g.fillPath (folderPath (front));   // the front one hides the stack behind it
        g.setColour (bright);
        g.strokePath (folderPath (front), juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        // the little wave on the folder
        juce::Path wv; const float x0 = front.getX() + front.getWidth() * 0.18f, x1 = front.getRight() - front.getWidth() * 0.18f, y = front.getY() + front.getHeight() * 0.6f;
        wv.startNewSubPath (x0, y);
        for (int i = 1; i <= 48; ++i) { const float t = (float) i / 48.0f; wv.lineTo (x0 + (x1 - x0) * t, y - std::sin (t * juce::MathConstants<float>::twoPi * 2.0f) * front.getHeight() * 0.18f * (1.0f - t * 0.55f)); }
        g.strokePath (wv, juce::PathStrokeType (w * 0.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    auto drawPol = [&] (juce::Graphics& g, juce::Point<float> c, float size, double hover, double on)
    {
        const float s = size * (float) (1.0 + 0.12 * hover);
        drawGlow (g, c, s * 1.05f, on > 0.5 ? col : juce::Colours::white, (float) (0.10 * hover + 0.22 * on));
        corners (g, juce::Rectangle<float> (size * 1.5f, size * 1.5f).withCentre (c), (float) (0.32 * hover));
        const float w = juce::jmax (1.8f, s * 0.07f), amp = s * 0.3f;
        const float x0 = c.x - s * 0.44f, x1 = c.x + s * 0.44f;
        const float m = (float) (1.0 - 2.0 * on);   // 1 -> -1: the bright one turns over, the faint one comes the other way
        const auto bright = juce::Colours::white.withAlpha ((float) (0.8 + 0.2 * hover)).interpolatedWith (col.brighter ((float) (0.25 * hover)), (float) on);
        g.setColour (bright.withAlpha (0.3f));
        g.strokePath (sineAt (x0, x1, c.y, -amp * m), juce::PathStrokeType (w * 0.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (bright);
        g.strokePath (sineAt (x0, x1, c.y, amp * m), juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    auto save = [&] (const juce::Image& im, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat p; p.writeImageToStream (im, o); };
    // 1) the states, side by side
    {
        const int W = 1240, H = 560;
        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
        g.fillAll (page());
        const char* states[] { "as it sits", "hovered", "clicked (on)", "on + hovered" };
        const double hv[] { 0, 1, 0, 1 }, onv[] { 0, 0, 1, 1 };
        for (int row = 0; row < 2; ++row)
        {
            g.setColour (text()); g.setFont (heading (22.0f));
            g.drawText (row == 0 ? "Load / replace (folder; clicked: the library stacks out behind it)" : "Polarity flip (the wave and its mirror swap)", 40, 24 + row * 270, 1100, 28, juce::Justification::left);
            for (int i = 0; i < 4; ++i)
            {
                auto cell = juce::Rectangle<float> (40.0f + i * 296.0f, 64.0f + row * 270.0f, 276.0f, 190.0f);
                g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                const auto c = cell.getCentre().translated (0, -14);
                if (row == 0) drawLoad (g, c, 92.0f, hv[i], onv[i]); else drawPol (g, c, 92.0f, hv[i], onv[i]);
                // real size, as in the card header
                auto strip = juce::Rectangle<float> (cell.getRight() - 64, cell.getBottom() - 44, 48, 32);
                g.setColour (field()); g.fillRoundedRectangle (strip, 8.0f);
                if (row == 0) drawLoad (g, strip.getCentre(), 20.0f, hv[i], onv[i]); else drawPol (g, strip.getCentre(), 20.0f, hv[i], onv[i]);
                g.setColour (dim()); g.setFont (mono (11.5f));
                g.drawText (states[i], (int) cell.getX() + 16, (int) cell.getBottom() - 36, 160, 20, juce::Justification::left);
            }
        }
        save (im, dir.getChildFile ("Icon states.png"));
    }
    // 2) the motion: rest, hover in, click on, hold, click off, hover out
    for (int which = 0; which < 2; ++which)
    {
        auto fdir = dir.getChildFile (which == 0 ? "load" : "pol"); fdir.createDirectory();
        const int FW = 520, FH = 340, frames = 165;
        for (int fr = 0; fr < frames; ++fr)
        {
            const double t = fr / 30.0;
            const double hover = ease ((t - 0.5) / 0.35) * (1.0 - ease ((t - 4.6) / 0.35));
            const double on = ease ((t - 1.3) / 0.42) * (1.0 - ease ((t - 3.2) / 0.42));
            juce::Image im (juce::Image::ARGB, (int) (FW * k), (int) (FH * k), true);
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
            g.fillAll (page());
            auto cell = juce::Rectangle<float> (20.0f, 20.0f, FW - 40.0f, FH - 40.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 18.0f);
            if (which == 0) drawLoad (g, cell.getCentre().translated (0, -10), 120.0f, hover, on); else drawPol (g, cell.getCentre().translated (0, -10), 120.0f, hover, on);
            g.setColour (dim()); g.setFont (mono (12.0f));
            const juce::String st = on > 0.5 ? (which == 0 ? "clicked: choosing a sound" : "flipped") : (hover > 0.5 ? "hovered" : "as it sits");
            g.drawText (st, cell.withTop (cell.getBottom() - 40).toNearestInt(), juce::Justification::centred);
            auto f = fdir.getChildFile ("f_" + juce::String (fr).paddedLeft ('0', 4) + ".png");
            save (im, f);
        }
    }
    std::cout << "icon motion -> " << dir.getFullPathName() << std::endl;
    return 0;
}


// ---- Design language round 2: halo light only (no borders), the "on" colour from the buttons colour (opposite or brighter) --
static int designRound2 (const juce::String& outDir)
{
    using namespace ss::ui;
    juce::File dir (outDir); dir.createDirectory();
    setLook (4);
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    const auto hw = lookColour (soundColours().c);   // the buttons / hardware colour (Thomas: purple)
    const auto opposite = juce::Colour::fromHSV (std::fmod (hw.getHue() + 0.5f, 1.0f), juce::jmin (1.0f, hw.getSaturation() * 1.05f), juce::jmax (0.85f, hw.getBrightness()), 1.0f);
    const auto brighter = hw.withMultipliedSaturation (0.85f).brighter (0.45f);
    const float k = 2.0f;
    auto ease = [] (double t) { t = juce::jlimit (0.0, 1.0, t); return t * t * (3.0 - 2.0 * t); };
    auto save = [&] (const juce::Image& im, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat p; p.writeImageToStream (im, o); };
    auto stroke = [] (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
    auto sineAt = [] (float x0, float x1, float y, float amp, float cycles = 1.0f, bool fade = false)
    {
        juce::Path p; p.startNewSubPath (x0, y);
        for (int i = 1; i <= 64; ++i) { const float t = (float) i / 64.0f; p.lineTo (x0 + (x1 - x0) * t, y - std::sin (t * juce::MathConstants<float>::twoPi * cycles) * amp * (fade ? 1.0f - t * 0.55f : 1.0f)); }
        return p;
    };
    auto folderPath = [] (juce::Rectangle<float> r)
    {
        juce::Path f;
        f.startNewSubPath (r.getX(), r.getBottom()); f.lineTo (r.getX(), r.getY());
        f.lineTo (r.getX() + r.getWidth() * 0.36f, r.getY()); f.lineTo (r.getX() + r.getWidth() * 0.46f, r.getY() + r.getHeight() * 0.16f);
        f.lineTo (r.getRight(), r.getY() + r.getHeight() * 0.16f); f.lineTo (r.getRight(), r.getBottom()); f.closeSubPath();
        return f;
    };
    auto floppyPath = [] (juce::Rectangle<float> r)
    {
        juce::Path f;
        f.startNewSubPath (r.getX(), r.getY()); f.lineTo (r.getRight() - r.getWidth() * 0.2f, r.getY());
        f.lineTo (r.getRight(), r.getY() + r.getHeight() * 0.2f); f.lineTo (r.getRight(), r.getBottom()); f.lineTo (r.getX(), r.getBottom()); f.closeSubPath();
        return f;
    };
    // the shared language: a halo under it on hover (white), in the on colour when on; it grows a little on hover
    struct St { double hover, on; juce::Colour onCol; };
    auto colourOf = [&] (const St& st) { return juce::Colours::white.withAlpha ((float) (0.78 + 0.22 * st.hover)).interpolatedWith (st.onCol.brighter ((float) (0.2 * st.hover)), (float) st.on); };
    auto halo = [&] (juce::Graphics& g, juce::Point<float> c, float r, const St& st)
    {
        if (st.hover > 0.01) drawGlow (g, c, r, juce::Colours::white, (float) (0.13 * st.hover * (1.0 - st.on)));
        if (st.on > 0.01) drawGlow (g, c, r * 1.1f, st.onCol, (float) (0.26 * st.on + 0.08 * st.hover));
    };
    // ---- the icons, drawn at a state --------------------------------------------------------------------------------
    auto drawLoad = [&] (juce::Graphics& g, juce::Point<float> c, float size, const St& st)
    {
        const float s = size * (float) (1.0 + 0.12 * st.hover), w = juce::jmax (1.5f, s * 0.06f);
        halo (g, c, s * 1.05f, st);
        const auto col = colourOf (st);
        auto front = juce::Rectangle<float> (s * 0.84f, s * 0.64f).withCentre (c.translated (-s * 0.04f * (float) st.on, s * 0.05f * (float) st.on));
        for (int layer = 2; layer >= 1; --layer)
        {
            const float off = (float) st.on * s * 0.09f * (float) layer;
            if (off < 0.3f) continue;
            g.setColour (col.withAlpha ((float) (0.5 - 0.15 * layer) * (float) st.on));
            g.strokePath (folderPath (front.translated (off, -off)), stroke (w * 0.85f));
        }
        g.setColour (card()); g.fillPath (folderPath (front));
        g.setColour (col); g.strokePath (folderPath (front), stroke (w));
        g.strokePath (sineAt (front.getX() + front.getWidth() * 0.18f, front.getRight() - front.getWidth() * 0.18f, front.getY() + front.getHeight() * 0.6f, front.getHeight() * 0.18f, 2.0f, true), stroke (w * 0.9f));
    };
    auto drawPol = [&] (juce::Graphics& g, juce::Point<float> c, float size, const St& st)
    {
        const float s = size * (float) (1.0 + 0.12 * st.hover), w = juce::jmax (1.6f, s * 0.07f), amp = s * 0.3f;
        halo (g, c, s * 1.05f, st);
        const auto col = colourOf (st);
        const float m = (float) (1.0 - 2.0 * st.on);
        g.setColour (col.withAlpha (0.3f)); g.strokePath (sineAt (c.x - s * 0.44f, c.x + s * 0.44f, c.y, -amp * m), stroke (w * 0.8f));
        g.setColour (col); g.strokePath (sineAt (c.x - s * 0.44f, c.x + s * 0.44f, c.y, amp * m), stroke (w));
    };
    auto drawFloppy = [&] (juce::Graphics& g, juce::Point<float> c, float size, const St& st)
    {
        const float s = size * (float) (1.0 + 0.12 * st.hover), w = juce::jmax (1.5f, s * 0.06f);
        halo (g, c, s * 1.05f, st);
        const auto col = colourOf (st);
        auto front = juce::Rectangle<float> (s * 0.66f, s * 0.66f).withCentre (c.translated (-s * 0.04f * (float) st.on, s * 0.04f * (float) st.on));
        for (int layer = 2; layer >= 1; --layer)   // saving: copies fade out behind it
        {
            const float off = (float) st.on * s * 0.09f * (float) layer;
            if (off < 0.3f) continue;
            g.setColour (col.withAlpha ((float) (0.5 - 0.15 * layer) * (float) st.on));
            g.strokePath (floppyPath (front.translated (off, -off)), stroke (w * 0.85f));
        }
        g.setColour (card()); g.fillPath (floppyPath (front));
        g.setColour (col); g.strokePath (floppyPath (front), stroke (w));
        g.drawRect (juce::Rectangle<float> (front.getX() + front.getWidth() * 0.22f, front.getY(), front.getWidth() * 0.46f, front.getHeight() * 0.3f), w * 0.8f);
        g.drawRoundedRectangle (juce::Rectangle<float> (front.getX() + front.getWidth() * 0.16f, front.getY() + front.getHeight() * 0.56f, front.getWidth() * 0.68f, front.getHeight() * 0.44f), 1.5f, w * 0.8f);
    };
    auto drawGear = [&] (juce::Graphics& g, juce::Point<float> c, float size, const St& st)
    {
        // hover: a little bigger; clicked: bigger again and turns a tooth's width
        const float s = size * (float) (1.0 + 0.12 * st.hover + 0.18 * st.on), w = juce::jmax (1.5f, s * 0.06f);
        halo (g, c, s * 1.0f, st);
        const auto col = colourOf (st);
        const float ro = s * 0.42f, ri = s * 0.31f, rot = (float) st.on * juce::MathConstants<float>::pi / 8.0f;
        juce::Path p;
        for (int i = 0; i < 32; ++i)
        {
            const float ang = juce::MathConstants<float>::twoPi * (float) i / 32.0f + rot;
            const float rr = (i % 4 == 0 || i % 4 == 1) ? ro : ri;
            const auto pt = juce::Point<float> (c.x + rr * std::sin (ang), c.y - rr * std::cos (ang));
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        p.closeSubPath();
        g.setColour (col); g.strokePath (p, stroke (w));
        g.drawEllipse (juce::Rectangle<float> (s * 0.3f, s * 0.3f).withCentre (c), w);
    };
    auto drawUndo = [&] (juce::Graphics& g, juce::Point<float> c, float size, const St& st, bool redo)
    {
        const float s = size * (float) (1.0 + 0.12 * st.hover), w = juce::jmax (1.5f, s * 0.07f);
        halo (g, c, s * 0.95f, st);
        auto r = juce::Rectangle<float> (s * 0.7f, s * 0.7f).withCentre (c);
        auto X = [&] (float fx) { return redo ? r.getRight() - fx * r.getWidth() : r.getX() + fx * r.getWidth(); };
        juce::Path p;
        p.startNewSubPath (X (0.92f), r.getY() + r.getHeight() * 0.86f);
        p.cubicTo (X (1.02f), r.getY() + r.getHeight() * 0.22f, X (0.42f), r.getY() + r.getHeight() * 0.10f, X (0.12f), r.getY() + r.getHeight() * 0.42f);
        p.startNewSubPath (X (0.10f), r.getY() + r.getHeight() * 0.08f); p.lineTo (X (0.10f), r.getY() + r.getHeight() * 0.48f); p.lineTo (X (0.48f), r.getY() + r.getHeight() * 0.50f);
        g.setColour (colourOf (st)); g.strokePath (p, stroke (w));
    };
    // a clickable word: a halo behind the word on hover (it grows a touch and brightens); selected / on: lit in the on colour
    auto drawWord = [&] (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& word, float size, const St& st)
    {
        halo (g, r.getCentre(), r.getWidth() * 0.62f, st);
        g.setColour (st.on > 0.5 ? st.onCol.brighter (0.15f) : juce::Colours::white.withAlpha ((float) (0.62 + 0.38 * st.hover)));
        g.setFont (body (size * (float) (1.0 + 0.06 * st.hover), st.on > 0.5 || st.hover > 0.5));
        g.drawText (word, r.toNearestInt(), juce::Justification::centred);
    };
    // ---- 1) states sheet: every icon at rest / hovered / on (opposite colour) / on (brighter tone) -------------------
    {
        const int W = 1320, H = 1060;
        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
        g.fillAll (page());
        g.setColour (text()); g.setFont (heading (24.0f));
        g.drawText ("Halo light only: no borders. On = the buttons colour's opposite, or a brighter tone of it", 40, 22, 1240, 30, juce::Justification::left);
        const char* cols[] { "as it sits", "hovered", "on: opposite colour", "on: brighter tone" };
        for (int i = 0; i < 4; ++i) { g.setColour (dim()); g.setFont (mono (12.0f)); g.drawText (cols[i], 220 + i * 270, 64, 250, 18, juce::Justification::centred); }
        const char* rows[] { "load a sound", "polarity", "save preset", "settings", "undo", "a word (Advanced)" };
        for (int row = 0; row < 6; ++row)
        {
            const float y = 92.0f + row * 156.0f;
            g.setColour (text()); g.setFont (body (15.0f, true)); g.drawText (rows[row], 40, (int) y + 52, 170, 30, juce::Justification::left);
            for (int i = 0; i < 4; ++i)
            {
                auto cell = juce::Rectangle<float> (220.0f + i * 270.0f, y, 250.0f, 140.0f);
                g.setColour (card()); g.fillRoundedRectangle (cell, 14.0f);
                const St st { i == 1 ? 1.0 : 0.0, i >= 2 ? 1.0 : 0.0, i == 3 ? brighter : opposite };
                const auto c = cell.getCentre();
                switch (row)
                {
                    case 0: drawLoad (g, c, 74.0f, st); break;
                    case 1: drawPol (g, c, 74.0f, st); break;
                    case 2: drawFloppy (g, c, 74.0f, st); break;
                    case 3: drawGear (g, c, 66.0f, st); break;
                    case 4: drawUndo (g, c, 64.0f, st, false); break;
                    default: drawWord (g, cell.withSizeKeepingCentre (160, 40), "Advanced", 17.0f, st); break;
                }
            }
        }
        g.setColour (dim()); g.setFont (body (12.5f));
        g.drawText ("Buttons colour here: your purple.  Its opposite is the yellow-green; the brighter tone is a lighter purple.  Later: a Button A / Button B colour pair in the settings.", 40, H - 34, 1240, 20, juce::Justification::left);
        save (im, dir.getChildFile ("Design 1 - icon states.png"));
    }
    // ---- 2) the top bar: words and icons, no boxes (rest; and with things hovered / on) -------------------------------
    auto topBar = [&] (juce::Graphics& g, juce::Rectangle<float> bar, int hovered, bool polOn, double t)
    {
        juce::ignoreUnused (t);
        g.setColour (page()); g.fillRect (bar);
        // logo + name
        g.setColour (soundColours().a); g.fillRoundedRectangle (bar.getX() + 22, bar.getCentreY() - 8, 24, 6, 3);
        g.setColour (soundColours().b); g.fillRoundedRectangle (bar.getX() + 30, bar.getCentreY() + 2, 24, 6, 3);
        g.setColour (text()); g.setFont (heading (24.0f)); g.drawText ("Sound Stitch", (int) bar.getX() + 66, (int) bar.getY(), 180, (int) bar.getHeight(), juce::Justification::centredLeft);
        g.setColour (dim()); g.setFont (body (12.0f)); g.drawText ("V10", (int) bar.getX() + 220, (int) bar.getY() + 3, 40, (int) bar.getHeight(), juce::Justification::centredLeft);
        // tabs as words: the selected one lit
        const char* tabs[] { "Stitch", "Blend", "Effects" };
        for (int i = 0; i < 3; ++i)
            drawWord (g, juce::Rectangle<float> (300.0f + i * 110.0f, bar.getY() + 10, 96, bar.getHeight() - 20), tabs[i], 17.0f, St { hovered == 10 + i ? 1.0 : 0.0, i == 0 ? 1.0 : 0.0, opposite });
        float x = bar.getRight() - 40;
        auto place = [&] (float wdt) { x -= wdt; const auto r = juce::Rectangle<float> (x, bar.getY(), wdt, bar.getHeight()); x -= 14; return r; };
        auto r = place (34); drawGear (g, r.getCentre(), 30.0f, St { hovered == 1 ? 1.0 : 0.0, 0.0, opposite });
        r = place (60); drawWord (g, r, "HQ 2x", 14.5f, St { hovered == 2 ? 1.0 : 0.0, 0.0, opposite });
        r = place (34); drawFloppy (g, r.getCentre(), 30.0f, St { hovered == 3 ? 1.0 : 0.0, 0.0, opposite });
        r = place (170);   // preset: < name >
        {
            const St st { hovered == 4 ? 1.0 : 0.0, 0.0, opposite };
            halo (g, r.getCentre(), r.getWidth() * 0.55f, st);
            g.setColour (juce::Colours::white.withAlpha ((float) (0.5 + 0.3 * st.hover))); g.setFont (body (16.0f));
            g.drawText ("<", r.withWidth (20).toNearestInt(), juce::Justification::centred);
            g.drawText (">", r.withTrimmedLeft (r.getWidth() - 20).toNearestInt(), juce::Justification::centred);
            g.setColour (juce::Colours::white.withAlpha ((float) (0.78 + 0.22 * st.hover))); g.setFont (body (15.0f * (float) (1.0 + 0.05 * st.hover), st.hover > 0.5));
            g.drawText ("Init", r.reduced (24, 0).toNearestInt(), juce::Justification::centred);
        }
        r = place (30); drawUndo (g, r.getCentre(), 28.0f, St { hovered == 5 ? 1.0 : 0.0, 0.0, opposite }, true);
        r = place (30); drawUndo (g, r.getCentre(), 28.0f, St { hovered == 6 ? 1.0 : 0.0, 0.0, opposite }, false);
        r = place (100); drawWord (g, r, "Advanced", 15.0f, St { hovered == 7 ? 1.0 : 0.0, 0.0, opposite });
        juce::ignoreUnused (polOn);
    };
    // a card header strip under it (Sound A): name, volume word, the Auto tag as a word, key, polarity, - +, load
    auto cardHeader = [&] (juce::Graphics& g, juce::Rectangle<float> h, int hovered, bool polOn, bool loadOn)
    {
        g.setColour (card()); g.fillRoundedRectangle (h, 16.0f);
        g.setColour (soundColours().a); g.setFont (heading (26.0f)); g.drawText ("Sound A", (int) h.getX() + 20, (int) h.getY(), 140, (int) h.getHeight(), juce::Justification::centredLeft);
        g.setColour (text()); g.setFont (body (16.5f, true)); g.drawText ("808 - SKYCORE EXODiA", (int) h.getX() + 140, (int) h.getY(), 260, (int) h.getHeight(), juce::Justification::centredLeft);
        float x = h.getRight() - 16;
        auto place = [&] (float wdt) { x -= wdt; const auto r = juce::Rectangle<float> (x, h.getY(), wdt, h.getHeight()); x -= 10; return r; };
        auto r = place (40); drawLoad (g, r.getCentre(), 32.0f, St { hovered == 1 ? 1.0 : 0.0, loadOn ? 1.0 : 0.0, opposite });
        r = place (22); drawWord (g, r, "+", 22.0f, St { hovered == 2 ? 1.0 : 0.0, 0.0, opposite });
        r = place (22); drawWord (g, r, juce::String::fromUTF8 ("\xe2\x88\x92"), 22.0f, St { hovered == 3 ? 1.0 : 0.0, 0.0, opposite });
        r = place (44); drawPol (g, r.getCentre(), 34.0f, St { hovered == 4 ? 1.0 : 0.0, polOn ? 1.0 : 0.0, opposite });
        r = place (70);
        g.setColour (text().withAlpha (0.85f)); g.setFont (mono (12.0f, true)); g.drawText (juce::String::fromUTF8 ("C1 \xe2\x86\x92 D#1"), r.withHeight (r.getHeight() / 2 + 2).withTrimmedTop (4).toNearestInt(), juce::Justification::centredRight);
        g.setColour (dim()); g.setFont (mono (10.5f)); g.drawText ("+3.1 st", r.withTrimmedTop (r.getHeight() / 2).toNearestInt(), juce::Justification::centredRight);
        r = place (96); drawWord (g, r, "Set by hand", 13.5f, St { hovered == 5 ? 1.0 : 0.0, 0.0, opposite });
        r = place (110);
        g.setColour (soundColours().a); g.drawEllipse (juce::Rectangle<float> (26, 26).withCentre ({ r.getX() + 16, r.getCentreY() }), 2.0f);
        g.setColour (dim()); g.setFont (body (11.0f)); g.drawText ("Volume", (int) r.getX() + 36, (int) r.getY() + 8, 70, 14, juce::Justification::left);
        g.setColour (text()); g.setFont (body (13.0f, true)); g.drawText ("+12.0 dB", (int) r.getX() + 36, (int) r.getY() + 24, 80, 16, juce::Justification::left);
    };
    {
        const int W = 1440, H = 520;
        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
        g.fillAll (page());
        g.setColour (dim()); g.setFont (mono (12.0f));
        g.drawText ("At rest: words and icons, nothing boxed", 24, 8, 600, 16, juce::Justification::left);
        topBar (g, { 0.0f, 26.0f, (float) W, 62.0f }, 0, false, 0);
        cardHeader (g, { 18.0f, 96.0f, 1000.0f, 56.0f }, 0, false, false);
        g.setColour (dim()); g.drawText ("Hovered: the save icon and the Set by hand word (the halo, a touch bigger and brighter)", 24, 178, 900, 16, juce::Justification::left);
        topBar (g, { 0.0f, 196.0f, (float) W, 62.0f }, 3, false, 0);
        cardHeader (g, { 18.0f, 266.0f, 1000.0f, 56.0f }, 5, false, false);
        g.setColour (dim()); g.drawText ("On: polarity flipped and the sound browser open (the opposite colour), the gear hovered", 24, 348, 900, 16, juce::Justification::left);
        topBar (g, { 0.0f, 366.0f, (float) W, 62.0f }, 1, false, 0);
        cardHeader (g, { 18.0f, 436.0f, 1000.0f, 56.0f }, 0, true, true);
        save (im, dir.getChildFile ("Design 2 - top bar and card header.png"));
    }
    // ---- 3) GIFs: each icon: rest, hover in, click on, hold, click off, hover out ---------------------------------------
    const char* names[] { "load", "polarity", "save", "settings" };
    for (int which = 0; which < 4; ++which)
    {
        auto fdir = dir.getChildFile (names[which]); fdir.createDirectory();
        const int FW = 820, FH = 300, frames = 165;
        for (int fr = 0; fr < frames; ++fr)
        {
            const double t = fr / 30.0;
            const double hover = ease ((t - 0.5) / 0.35) * (1.0 - ease ((t - 4.6) / 0.35));
            const double on = ease ((t - 1.3) / 0.42) * (1.0 - ease ((t - 3.2) / 0.42));
            juce::Image im (juce::Image::ARGB, (int) (FW * k), (int) (FH * k), true);
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
            g.fillAll (page());
            for (int v = 0; v < 2; ++v)   // left: the opposite colour, right: a brighter tone
            {
                auto cell = juce::Rectangle<float> (20.0f + v * 400.0f, 20.0f, 380.0f, FH - 40.0f);
                g.setColour (card()); g.fillRoundedRectangle (cell, 18.0f);
                const St st { hover, on, v == 0 ? opposite : brighter };
                const auto c = cell.getCentre().translated (0, -12);
                switch (which)
                {
                    case 0: drawLoad (g, c, 110.0f, st); break;
                    case 1: drawPol (g, c, 110.0f, st); break;
                    case 2: drawFloppy (g, c, 110.0f, st); break;
                    default: drawGear (g, c, 96.0f, st); break;
                }
                g.setColour (dim()); g.setFont (mono (12.0f));
                g.drawText (v == 0 ? "on: opposite colour" : "on: brighter tone", cell.withTop (cell.getBottom() - 36).toNearestInt(), juce::Justification::centred);
            }
            auto f = fdir.getChildFile ("f_" + juce::String (fr).paddedLeft ('0', 4) + ".png");
            save (im, f);
        }
    }
    std::cout << "design round 2 -> " << dir.getFullPathName() << std::endl;
    return 0;
}


// ---- Icon exploration: 10 each for Stitch, Blend, FX, instrument / misc settings; preset arrows; modernised knobs --------
using IconFn = std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour, double)>;
static juce::Path waveP (float x0, float x1, float y, float amp, float cycles, float fade = 0.0f, float phase = 0.0f)
{
    juce::Path p; p.startNewSubPath (x0, y - std::sin (phase) * amp);
    for (int i = 1; i <= 72; ++i) { const float t = (float) i / 72.0f; p.lineTo (x0 + (x1 - x0) * t, y - std::sin (phase + t * juce::MathConstants<float>::twoPi * cycles) * amp * (1.0f - fade * t)); }
    return p;
}
static juce::PathStrokeType strk (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); }
static int iconExplore (const juce::String& outDir)
{
    using namespace ss::ui;
    juce::File dir (outDir); dir.createDirectory();
    setLook (4);
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    const auto A = lookColour (soundColours().a), B = lookColour (soundColours().b), C = lookColour (soundColours().c);
    const float k = 2.0f;
    const float PI2 = juce::MathConstants<float>::twoPi;
    auto save = [&] (const juce::Image& im, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat p; p.writeImageToStream (im, o); };
    // ---------- STITCH ----------
    std::vector<std::pair<juce::String, IconFn>> stitch {
        { "1  hit + body, one seam", [&] (auto& g, auto r, auto c, double) {
            const float y = r.getCentreY(), x = r.getX() + r.getWidth() * 0.42f;
            juce::Path hit; hit.startNewSubPath (r.getX(), y);
            const float hx[] { 0.04f, 0.1f, 0.16f, 0.22f, 0.28f, 0.34f, 0.42f }, hy[] { -0.42f, 0.38f, -0.3f, 0.26f, -0.18f, 0.1f, 0.0f };
            for (int i = 0; i < 7; ++i) hit.lineTo (r.getX() + r.getWidth() * hx[i], y + r.getHeight() * hy[i]);
            g.setColour (c.interpolatedWith (A, 0.35f)); g.strokePath (hit, strk (r.getWidth() * 0.05f));
            g.setColour (c.interpolatedWith (B, 0.35f)); g.strokePath (waveP (x, r.getRight(), y, r.getHeight() * 0.3f, 1.5f, 0.3f), strk (r.getWidth() * 0.05f));
            g.setColour (c.withAlpha (0.6f)); g.drawLine (x, r.getY() + r.getHeight() * 0.1f, x, r.getBottom() - r.getHeight() * 0.1f, 1.4f); } },
        { "2  needle + thread", [&] (auto& g, auto r, auto c, double) {
            g.setColour (c);
            juce::Path n; n.startNewSubPath (r.getX() + r.getWidth() * 0.18f, r.getBottom() - r.getHeight() * 0.18f); n.lineTo (r.getRight() - r.getWidth() * 0.18f, r.getY() + r.getHeight() * 0.18f);
            g.strokePath (n, strk (r.getWidth() * 0.06f));
            g.drawEllipse (juce::Rectangle<float> (r.getWidth() * 0.14f, r.getWidth() * 0.09f).withCentre ({ r.getRight() - r.getWidth() * 0.26f, r.getY() + r.getHeight() * 0.26f }).transformedBy ({}), r.getWidth() * 0.03f);
            juce::Path th; th.startNewSubPath (r.getRight() - r.getWidth() * 0.22f, r.getY() + r.getHeight() * 0.22f);
            th.cubicTo (r.getRight(), r.getY() + r.getHeight() * 0.55f, r.getX() + r.getWidth() * 0.4f, r.getBottom(), r.getX() + r.getWidth() * 0.06f, r.getY() + r.getHeight() * 0.7f);
            juce::Path d; const float dash[] { 4.0f, 3.5f }; strk (r.getWidth() * 0.035f).createDashedStroke (d, th, dash, 2);
            g.setColour (c.withAlpha (0.7f)); g.fillPath (d); } },
        { "3  cross-stitches", [&] (auto& g, auto r, auto c, double) {
            g.setColour (c.withAlpha (0.45f)); g.drawLine (r.getX() + r.getWidth() * 0.06f, r.getCentreY(), r.getRight() - r.getWidth() * 0.06f, r.getCentreY(), 1.2f);
            g.setColour (c);
            for (int i = 0; i < 4; ++i)
            {
                const float cx = r.getX() + r.getWidth() * (0.18f + 0.21f * (float) i), h = r.getHeight() * 0.16f;
                g.drawLine (cx - h, r.getCentreY() - h, cx + h, r.getCentreY() + h, r.getWidth() * 0.045f);
                g.drawLine (cx - h, r.getCentreY() + h, cx + h, r.getCentreY() - h, r.getWidth() * 0.045f);
            } } },
        { "4  two halves, stitched", [&] (auto& g, auto r, auto c, double) {
            auto L = juce::Rectangle<float> (r.getX() + r.getWidth() * 0.08f, r.getY() + r.getHeight() * 0.2f, r.getWidth() * 0.36f, r.getHeight() * 0.6f);
            auto R = L.withX (r.getRight() - r.getWidth() * 0.08f - L.getWidth());
            g.setColour (c.interpolatedWith (A, 0.4f)); g.drawRoundedRectangle (L, 4.0f, r.getWidth() * 0.04f);
            g.setColour (c.interpolatedWith (B, 0.4f)); g.drawRoundedRectangle (R, 4.0f, r.getWidth() * 0.04f);
            g.setColour (c);
            for (int i = 0; i < 3; ++i) { const float y = L.getY() + L.getHeight() * (0.22f + 0.28f * (float) i); g.drawLine (L.getRight() - 3, y, R.getX() + 3, y + 3, r.getWidth() * 0.03f); } } },
        { "5  zipper", [&] (auto& g, auto r, auto c, double) {
            g.setColour (c);
            for (int i = 0; i < 7; ++i)
            {
                const float x = r.getX() + r.getWidth() * (0.12f + 0.12f * (float) i), up = (i % 2 == 0) ? -1.0f : 1.0f;
                g.fillRoundedRectangle (juce::Rectangle<float> (r.getWidth() * 0.08f, r.getHeight() * 0.16f).withCentre ({ x, r.getCentreY() + up * r.getHeight() * 0.06f }), 2.0f);
            }
            g.drawRoundedRectangle (juce::Rectangle<float> (r.getWidth() * 0.16f, r.getHeight() * 0.3f).withCentre ({ r.getRight() - r.getWidth() * 0.06f, r.getCentreY() }), 3.0f, r.getWidth() * 0.035f); } },
        { "6  waves joining at a point", [&] (auto& g, auto r, auto c, double) {
            const float mx = r.getCentreX(), y = r.getCentreY();
            g.setColour (c.interpolatedWith (A, 0.4f)); g.strokePath (waveP (r.getX(), mx, y, r.getHeight() * 0.32f, 2.5f, 0.85f), strk (r.getWidth() * 0.045f));
            g.setColour (c.interpolatedWith (B, 0.4f)); g.strokePath (waveP (mx, r.getRight(), y, r.getHeight() * 0.3f, 1.0f, 0.2f, 0.0f), strk (r.getWidth() * 0.045f));
            g.setColour (c); g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.09f, r.getWidth() * 0.09f).withCentre ({ mx, y })); } },
        { "7  S with a stitch line", [&] (auto& g, auto r, auto c, double) {
            juce::Path sp; const auto b = r.reduced (r.getWidth() * 0.22f, r.getHeight() * 0.1f);
            sp.startNewSubPath (b.getRight(), b.getY() + b.getHeight() * 0.16f);
            sp.cubicTo (b.getRight() - b.getWidth() * 0.2f, b.getY() - b.getHeight() * 0.05f, b.getX() - b.getWidth() * 0.1f, b.getY(), b.getX(), b.getY() + b.getHeight() * 0.28f);
            sp.cubicTo (b.getX() + b.getWidth() * 0.05f, b.getCentreY(), b.getRight(), b.getCentreY() - b.getHeight() * 0.05f, b.getRight(), b.getY() + b.getHeight() * 0.72f);
            sp.cubicTo (b.getRight() + b.getWidth() * 0.1f, b.getBottom(), b.getX() + b.getWidth() * 0.2f, b.getBottom() + b.getHeight() * 0.05f, b.getX(), b.getY() + b.getHeight() * 0.84f);
            g.setColour (c.withAlpha (0.35f)); g.strokePath (sp, strk (r.getWidth() * 0.1f));
            juce::Path d; const float dash[] { 3.0f, 3.5f }; strk (r.getWidth() * 0.035f).createDashedStroke (d, sp, dash, 2);
            g.setColour (c); g.fillPath (d); } },
        { "8  A + B", [&] (auto& g, auto r, auto c, double) {
            g.setFont (heading (r.getHeight() * 0.46f));
            g.setColour (A); g.drawText ("A", r.withWidth (r.getWidth() * 0.4f).toNearestInt(), juce::Justification::centredRight);
            g.setColour (B); g.drawText ("B", r.withTrimmedLeft (r.getWidth() * 0.6f).toNearestInt(), juce::Justification::centredLeft);
            g.setColour (c); g.drawLine (r.getCentreX() - 5, r.getCentreY(), r.getCentreX() + 5, r.getCentreY(), 2.0f); g.drawLine (r.getCentreX(), r.getCentreY() - 5, r.getCentreX(), r.getCentreY() + 5, 2.0f); } },
        { "9  one wave, two colours", [&] (auto& g, auto r, auto c, double) {
            const auto w = waveP (r.getX() + r.getWidth() * 0.06f, r.getRight() - r.getWidth() * 0.06f, r.getCentreY(), r.getHeight() * 0.32f, 2.0f, 0.4f);
            juce::ColourGradient gr (A.interpolatedWith (c, 0.2f), r.getX(), 0, B.interpolatedWith (c, 0.2f), r.getRight(), 0, false);
            gr.addColour (0.42, A.interpolatedWith (c, 0.2f)); gr.addColour (0.48, B.interpolatedWith (c, 0.2f));
            g.setGradientFill (gr); g.strokePath (w, strk (r.getWidth() * 0.055f)); } },
        { "10  transient + tail", [&] (auto& g, auto r, auto c, double) {
            g.setColour (c);
            juce::Path p; const float y = r.getBottom() - r.getHeight() * 0.18f;
            p.startNewSubPath (r.getX() + r.getWidth() * 0.06f, y);
            p.lineTo (r.getX() + r.getWidth() * 0.14f, r.getY() + r.getHeight() * 0.1f);
            p.cubicTo (r.getX() + r.getWidth() * 0.3f, r.getY() + r.getHeight() * 0.5f, r.getX() + r.getWidth() * 0.5f, y - r.getHeight() * 0.24f, r.getRight() - r.getWidth() * 0.06f, y - r.getHeight() * 0.1f);
            g.strokePath (p, strk (r.getWidth() * 0.05f));
            g.setColour (c.withAlpha (0.5f)); g.drawLine (r.getX() + r.getWidth() * 0.3f, r.getY() + r.getHeight() * 0.12f, r.getX() + r.getWidth() * 0.3f, y, 1.3f); } },
    };
    // ---------- BLEND ----------
    std::vector<std::pair<juce::String, IconFn>> blend {
        { "1  double helix", [&] (auto& g, auto r, auto c, double t) {
            const float ph = (float) t * PI2;
            for (int strand = 0; strand < 2; ++strand)
            {
                const float off = strand == 0 ? 0.0f : juce::MathConstants<float>::pi;
                g.setColour ((strand == 0 ? A : B).interpolatedWith (c, 0.25f));
                g.strokePath (waveP (r.getX() + r.getWidth() * 0.06f, r.getRight() - r.getWidth() * 0.06f, r.getCentreY(), r.getHeight() * 0.3f, 1.5f, 0.0f, ph + off), strk (r.getWidth() * 0.045f));
            }
            g.setColour (c.withAlpha (0.5f));
            for (int i = 0; i < 7; ++i)
            {
                const float tt = (float) (i + 0.5f) / 7.0f, x = r.getX() + r.getWidth() * (0.06f + 0.88f * tt);
                const float a = std::sin (ph + tt * PI2 * 1.5f) * r.getHeight() * 0.3f;
                g.drawLine (x, r.getCentreY() - a, x, r.getCentreY() + a, 1.0f);
            } } },
        { "2  waves morphing", [&] (auto& g, auto r, auto c, double t) {
            const float m = 0.5f + 0.5f * std::sin ((float) t * PI2);
            juce::Path p; const float x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.06f;
            for (int i = 0; i <= 72; ++i)
            {
                const float u = (float) i / 72.0f, sine = std::sin (u * PI2 * 2.0f), sq = sine > 0 ? 0.8f : -0.8f;
                const float v = sine * (1.0f - m) + sq * m;
                const auto pt = juce::Point<float> (x0 + (x1 - x0) * u, r.getCentreY() - v * r.getHeight() * 0.3f);
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            g.setColour (A.interpolatedWith (B, m).interpolatedWith (c, 0.2f)); g.strokePath (p, strk (r.getWidth() * 0.05f)); } },
        { "3  overlap (paint mix)", [&] (auto& g, auto r, auto c, double) {
            const float d = r.getWidth() * 0.5f;
            auto L = juce::Rectangle<float> (d, d).withCentre ({ r.getCentreX() - d * 0.28f, r.getCentreY() });
            auto R = L.translated (d * 0.56f, 0);
            g.setColour (A.withAlpha (0.35f)); g.fillEllipse (L); g.setColour (B.withAlpha (0.35f)); g.fillEllipse (R);
            g.setColour (c); g.drawEllipse (L, r.getWidth() * 0.03f); g.drawEllipse (R, r.getWidth() * 0.03f); } },
        { "4  A x B", [&] (auto& g, auto r, auto c, double) {
            g.setColour (c); g.drawEllipse (r.reduced (r.getWidth() * 0.16f), r.getWidth() * 0.04f);
            const float h = r.getWidth() * 0.13f;
            g.drawLine (r.getCentreX() - h, r.getCentreY() - h, r.getCentreX() + h, r.getCentreY() + h, r.getWidth() * 0.05f);
            g.drawLine (r.getCentreX() - h, r.getCentreY() + h, r.getCentreX() + h, r.getCentreY() - h, r.getWidth() * 0.05f); } },
        { "5  slow wave carrying a fast one", [&] (auto& g, auto r, auto c, double) {
            juce::Path p; const float x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.06f;
            for (int i = 0; i <= 120; ++i)
            {
                const float u = (float) i / 120.0f, env = std::sin (u * juce::MathConstants<float>::pi);
                const auto pt = juce::Point<float> (x0 + (x1 - x0) * u, r.getCentreY() - std::sin (u * PI2 * 6.0f) * env * r.getHeight() * 0.32f);
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            g.setColour (c.withAlpha (0.35f)); g.strokePath (waveP (x0, x1, r.getCentreY(), r.getHeight() * 0.32f, 0.5f), strk (1.2f));
            g.setColour (c); g.strokePath (p, strk (r.getWidth() * 0.035f)); } },
        { "6  linked rings", [&] (auto& g, auto r, auto c, double) {
            const float d = r.getWidth() * 0.44f;
            g.setColour (A.interpolatedWith (c, 0.3f)); g.drawEllipse (juce::Rectangle<float> (d, d).withCentre ({ r.getCentreX() - d * 0.3f, r.getCentreY() }), r.getWidth() * 0.05f);
            g.setColour (B.interpolatedWith (c, 0.3f)); g.drawEllipse (juce::Rectangle<float> (d, d).withCentre ({ r.getCentreX() + d * 0.3f, r.getCentreY() }), r.getWidth() * 0.05f); } },
        { "7  two waves, one in the other", [&] (auto& g, auto r, auto c, double) {
            const float x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.06f;
            g.setColour (A.interpolatedWith (c, 0.3f)); g.strokePath (waveP (x0, x1, r.getCentreY(), r.getHeight() * 0.32f, 1.0f), strk (r.getWidth() * 0.045f));
            g.setColour (B.interpolatedWith (c, 0.3f)); g.strokePath (waveP (x0, x1, r.getCentreY(), r.getHeight() * 0.16f, 3.0f), strk (r.getWidth() * 0.035f)); } },
        { "8  swirl", [&] (auto& g, auto r, auto c, double t) {
            juce::Path p; const auto cc = r.getCentre();
            for (int i = 0; i <= 120; ++i)
            {
                const float u = (float) i / 120.0f, ang = u * PI2 * 1.6f + (float) t * PI2, rad = r.getWidth() * 0.06f + u * r.getWidth() * 0.34f;
                const auto pt = juce::Point<float> (cc.x + rad * std::cos (ang), cc.y + rad * std::sin (ang));
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            juce::ColourGradient gr (A, r.getX(), r.getY(), B, r.getRight(), r.getBottom(), false);
            g.setGradientFill (gr); g.strokePath (p, strk (r.getWidth() * 0.045f)); } },
        { "9  two drops merging", [&] (auto& g, auto r, auto c, double) {
            auto drop = [&] (juce::Point<float> p, float h, juce::Colour col)
            {
                juce::Path d; d.startNewSubPath (p.x, p.y - h * 0.6f);
                d.cubicTo (p.x + h * 0.5f, p.y - h * 0.05f, p.x + h * 0.4f, p.y + h * 0.4f, p.x, p.y + h * 0.4f);
                d.cubicTo (p.x - h * 0.4f, p.y + h * 0.4f, p.x - h * 0.5f, p.y - h * 0.05f, p.x, p.y - h * 0.6f);
                g.setColour (col); g.strokePath (d, strk (r.getWidth() * 0.04f));
            };
            drop ({ r.getCentreX() - r.getWidth() * 0.16f, r.getCentreY() }, r.getHeight() * 0.6f, A.interpolatedWith (c, 0.3f));
            drop ({ r.getCentreX() + r.getWidth() * 0.16f, r.getCentreY() }, r.getHeight() * 0.6f, B.interpolatedWith (c, 0.3f)); } },
        { "10  wave through a ring", [&] (auto& g, auto r, auto c, double) {
            g.setColour (c.withAlpha (0.55f)); g.drawEllipse (r.reduced (r.getWidth() * 0.18f), r.getWidth() * 0.035f);
            g.setColour (c); g.strokePath (waveP (r.getX() + r.getWidth() * 0.04f, r.getRight() - r.getWidth() * 0.04f, r.getCentreY(), r.getHeight() * 0.22f, 2.0f), strk (r.getWidth() * 0.045f)); } },
    };
    // ---------- FX ----------
    std::vector<std::pair<juce::String, IconFn>> fx {
        { "1  FX", [&] (auto& g, auto r, auto c, double) { g.setColour (c); g.setFont (heading (r.getHeight() * 0.56f)); g.drawText ("FX", r.toNearestInt(), juce::Justification::centred); } },
        { "2  three faders", [&] (auto& g, auto r, auto c, double) {
            g.setColour (c);
            const float pos[] { 0.3f, 0.65f, 0.45f };
            for (int i = 0; i < 3; ++i)
            {
                const float x = r.getX() + r.getWidth() * (0.25f + 0.25f * (float) i);
                g.drawLine (x, r.getY() + r.getHeight() * 0.14f, x, r.getBottom() - r.getHeight() * 0.14f, r.getWidth() * 0.03f);
                g.fillRoundedRectangle (juce::Rectangle<float> (r.getWidth() * 0.16f, r.getHeight() * 0.1f).withCentre ({ x, r.getY() + r.getHeight() * (0.14f + 0.72f * pos[i]) }), 2.0f);
            } } },
        { "3  a chain of three", [&] (auto& g, auto r, auto c, double) {
            g.setColour (c);
            for (int i = 0; i < 3; ++i)
            {
                auto b = juce::Rectangle<float> (r.getWidth() * 0.2f, r.getWidth() * 0.2f).withCentre ({ r.getX() + r.getWidth() * (0.18f + 0.32f * (float) i), r.getCentreY() });
                g.drawRoundedRectangle (b, 3.0f, r.getWidth() * 0.035f);
                if (i < 2) g.drawLine (b.getRight() + 2, r.getCentreY(), b.getRight() + r.getWidth() * 0.12f - 2, r.getCentreY(), r.getWidth() * 0.03f);
            } } },
        { "4  wave through a box", [&] (auto& g, auto r, auto c, double) {
            auto b = r.reduced (r.getWidth() * 0.28f, r.getHeight() * 0.2f);
            g.setColour (c.withAlpha (0.6f)); g.strokePath (waveP (r.getX() + r.getWidth() * 0.02f, b.getX(), r.getCentreY(), r.getHeight() * 0.12f, 1.0f), strk (r.getWidth() * 0.03f));
            g.setColour (c); g.drawRoundedRectangle (b, 4.0f, r.getWidth() * 0.04f);
            juce::Path sq; const float x0 = b.getRight(), x1 = r.getRight() - r.getWidth() * 0.02f, h = r.getHeight() * 0.18f, y = r.getCentreY();
            sq.startNewSubPath (x0, y); sq.lineTo (x0, y - h); sq.lineTo ((x0 + x1) * 0.5f, y - h); sq.lineTo ((x0 + x1) * 0.5f, y + h); sq.lineTo (x1, y + h);
            g.strokePath (sq, strk (r.getWidth() * 0.035f)); } },
        { "5  sparkle", [&] (auto& g, auto r, auto c, double) {
            auto star = [&] (juce::Point<float> p, float s)
            {
                juce::Path st; st.startNewSubPath (p.x, p.y - s); st.quadraticTo (p.x, p.y, p.x + s, p.y); st.quadraticTo (p.x, p.y, p.x, p.y + s);
                st.quadraticTo (p.x, p.y, p.x - s, p.y); st.quadraticTo (p.x, p.y, p.x, p.y - s);
                g.strokePath (st, strk (r.getWidth() * 0.035f));
            };
            g.setColour (c); star (r.getCentre().translated (-r.getWidth() * 0.06f, r.getHeight() * 0.04f), r.getWidth() * 0.3f);
            star (r.getCentre().translated (r.getWidth() * 0.26f, -r.getHeight() * 0.24f), r.getWidth() * 0.11f); } },
        { "6  clipped wave", [&] (auto& g, auto r, auto c, double) {
            juce::Path p; const float x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.06f;
            for (int i = 0; i <= 72; ++i) { const float u = (float) i / 72.0f; const float v = juce::jlimit (-0.6f, 0.6f, std::sin (u * PI2 * 2.0f) * 1.2f);
                const auto pt = juce::Point<float> (x0 + (x1 - x0) * u, r.getCentreY() - v * r.getHeight() * 0.42f); if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt); }
            g.setColour (c); g.strokePath (p, strk (r.getWidth() * 0.045f)); } },
        { "7  EQ curve", [&] (auto& g, auto r, auto c, double) {
            juce::Path p; p.startNewSubPath (r.getX() + r.getWidth() * 0.04f, r.getBottom() - r.getHeight() * 0.2f);
            p.cubicTo (r.getX() + r.getWidth() * 0.3f, r.getBottom() - r.getHeight() * 0.2f, r.getX() + r.getWidth() * 0.32f, r.getY() + r.getHeight() * 0.18f, r.getCentreX(), r.getY() + r.getHeight() * 0.18f);
            p.cubicTo (r.getX() + r.getWidth() * 0.68f, r.getY() + r.getHeight() * 0.18f, r.getX() + r.getWidth() * 0.7f, r.getCentreY(), r.getRight() - r.getWidth() * 0.04f, r.getCentreY());
            g.setColour (c); g.strokePath (p, strk (r.getWidth() * 0.045f));
            g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.1f, r.getWidth() * 0.1f).withCentre ({ r.getCentreX(), r.getY() + r.getHeight() * 0.18f })); } },
        { "8  knob with a spark", [&] (auto& g, auto r, auto c, double) {
            auto kb = r.reduced (r.getWidth() * 0.22f);
            g.setColour (c); g.drawEllipse (kb, r.getWidth() * 0.045f);
            g.drawLine (kb.getCentreX(), kb.getCentreY(), kb.getCentreX() + kb.getWidth() * 0.3f, kb.getCentreY() - kb.getHeight() * 0.3f, r.getWidth() * 0.045f);
            g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.08f, r.getWidth() * 0.08f).withCentre ({ r.getRight() - r.getWidth() * 0.12f, r.getY() + r.getHeight() * 0.12f })); } },
        { "9  wave in, colour out", [&] (auto& g, auto r, auto c, double) {
            const float x0 = r.getX() + r.getWidth() * 0.04f, x1 = r.getRight() - r.getWidth() * 0.04f;
            juce::ColourGradient gr (juce::Colours::white.withAlpha (0.7f), x0, 0, c, x1, 0, false);
            g.setGradientFill (gr); g.strokePath (waveP (x0, x1, r.getCentreY(), r.getHeight() * 0.3f, 2.0f, -0.6f), strk (r.getWidth() * 0.045f)); } },
        { "10  stacked layers", [&] (auto& g, auto r, auto c, double) {
            for (int i = 2; i >= 0; --i)
            {
                juce::Path p; const float y = r.getCentreY() + r.getHeight() * (0.16f * (float) i - 0.16f), w = r.getWidth() * 0.36f;
                p.startNewSubPath (r.getCentreX(), y - r.getHeight() * 0.14f); p.lineTo (r.getCentreX() + w, y); p.lineTo (r.getCentreX(), y + r.getHeight() * 0.14f); p.lineTo (r.getCentreX() - w, y); p.closeSubPath();
                g.setColour (c.withAlpha (i == 0 ? 1.0f : 0.5f)); g.strokePath (p, strk (r.getWidth() * 0.035f));
            } } },
    };
    // ---------- INSTRUMENT / MISC (envelope + wrench) ----------
    auto envNodes = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float w)
    {
        const juce::Point<float> p0 (r.getX(), r.getBottom()), p1 (r.getX() + r.getWidth() * 0.28f, r.getY()), p2 (r.getRight(), r.getBottom());
        juce::Path e; e.startNewSubPath (p0); e.lineTo (p1); e.quadraticTo (p1.x + r.getWidth() * 0.2f, r.getBottom(), p2.x, p2.y);
        g.setColour (c); g.strokePath (e, strk (w));
        for (auto p : { p0, p1, p2 }) { const float d = w * 3.2f; g.setColour (card()); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p)); g.setColour (c); g.drawEllipse (juce::Rectangle<float> (d, d).withCentre (p), w * 0.8f); }
    };
    auto wrenchPath = [&] (juce::Rectangle<float> r)
    {
        juce::Path w; const float s = r.getWidth();
        w.startNewSubPath (r.getX() + s * 0.18f, r.getBottom() - s * 0.18f); w.lineTo (r.getX() + s * 0.6f, r.getY() + s * 0.4f);
        juce::Path head; head.addCentredArc (r.getX() + s * 0.7f, r.getY() + s * 0.3f, s * 0.2f, s * 0.2f, 0.0f, 3.9f, 3.9f + 4.7f, true);
        w.addPath (head);
        return w;
    };
    std::vector<std::pair<juce::String, IconFn>> misc {
        { "1  envelope (nodes)", [&] (auto& g, auto r, auto c, double) { envNodes (g, r.reduced (r.getWidth() * 0.16f), c, r.getWidth() * 0.04f); } },
        { "2  wrench", [&] (auto& g, auto r, auto c, double) { g.setColour (c); g.strokePath (wrenchPath (r.reduced (r.getWidth() * 0.1f)), strk (r.getWidth() * 0.06f)); } },
        { "3  envelope + small wrench", [&] (auto& g, auto r, auto c, double) {
            envNodes (g, r.reduced (r.getWidth() * 0.16f).withTrimmedRight (r.getWidth() * 0.12f), c, r.getWidth() * 0.04f);
            g.setColour (c); g.strokePath (wrenchPath (juce::Rectangle<float> (r.getWidth() * 0.38f, r.getWidth() * 0.38f).withPosition (r.getRight() - r.getWidth() * 0.42f, r.getBottom() - r.getWidth() * 0.42f)), strk (r.getWidth() * 0.04f)); } },
        { "4  envelope over a wrench", [&] (auto& g, auto r, auto c, double) {
            g.setColour (c.withAlpha (0.35f)); g.strokePath (wrenchPath (r.reduced (r.getWidth() * 0.08f)), strk (r.getWidth() * 0.07f));
            envNodes (g, r.reduced (r.getWidth() * 0.22f), c, r.getWidth() * 0.04f); } },
        { "5  envelope + sliders", [&] (auto& g, auto r, auto c, double) {
            envNodes (g, r.withTrimmedBottom (r.getHeight() * 0.42f).reduced (r.getWidth() * 0.14f, r.getHeight() * 0.08f), c, r.getWidth() * 0.035f);
            g.setColour (c);
            for (int i = 0; i < 2; ++i) { const float y = r.getY() + r.getHeight() * (0.7f + 0.16f * (float) i); g.drawLine (r.getX() + r.getWidth() * 0.14f, y, r.getRight() - r.getWidth() * 0.14f, y, 1.5f);
                g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.09f, r.getWidth() * 0.09f).withCentre ({ r.getX() + r.getWidth() * (i == 0 ? 0.36f : 0.66f), y })); } } },
        { "6  keys + envelope", [&] (auto& g, auto r, auto c, double) {
            auto kb = r.withTrimmedTop (r.getHeight() * 0.52f).reduced (r.getWidth() * 0.14f, r.getHeight() * 0.04f);
            g.setColour (c); g.drawRoundedRectangle (kb, 2.0f, r.getWidth() * 0.03f);
            for (int i = 1; i < 4; ++i) g.drawLine (kb.getX() + kb.getWidth() * (float) i / 4.0f, kb.getY(), kb.getX() + kb.getWidth() * (float) i / 4.0f, kb.getBottom(), 1.2f);
            envNodes (g, r.withTrimmedBottom (r.getHeight() * 0.52f).reduced (r.getWidth() * 0.18f, r.getHeight() * 0.06f), c, r.getWidth() * 0.032f); } },
        { "7  envelope in a dial", [&] (auto& g, auto r, auto c, double) {
            g.setColour (c.withAlpha (0.5f)); g.drawEllipse (r.reduced (r.getWidth() * 0.1f), r.getWidth() * 0.035f);
            envNodes (g, r.reduced (r.getWidth() * 0.28f), c, r.getWidth() * 0.035f); } },
        { "8  wrench + node", [&] (auto& g, auto r, auto c, double) {
            g.setColour (c); g.strokePath (wrenchPath (r.reduced (r.getWidth() * 0.1f)), strk (r.getWidth() * 0.055f));
            const float d = r.getWidth() * 0.16f; g.setColour (card()); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre ({ r.getX() + r.getWidth() * 0.28f, r.getBottom() - r.getWidth() * 0.28f }));
            g.setColour (c); g.drawEllipse (juce::Rectangle<float> (d, d).withCentre ({ r.getX() + r.getWidth() * 0.28f, r.getBottom() - r.getWidth() * 0.28f }), r.getWidth() * 0.035f); } },
        { "9  envelope, more (three dots)", [&] (auto& g, auto r, auto c, double) {
            envNodes (g, r.reduced (r.getWidth() * 0.16f).withTrimmedBottom (r.getHeight() * 0.14f), c, r.getWidth() * 0.035f);
            g.setColour (c); for (int i = 0; i < 3; ++i) g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ r.getCentreX() + (float) (i - 1) * 9.0f, r.getBottom() - r.getHeight() * 0.1f })); } },
        { "10  tools (wrench + envelope crossed)", [&] (auto& g, auto r, auto c, double) {
            g.setColour (c); g.strokePath (wrenchPath (r.reduced (r.getWidth() * 0.12f)), strk (r.getWidth() * 0.05f));
            juce::Graphics::ScopedSaveState ss (g);
            g.addTransform (juce::AffineTransform::rotation (-0.5f, r.getCentreX(), r.getCentreY()));
            envNodes (g, r.reduced (r.getWidth() * 0.2f, r.getHeight() * 0.3f), c.withAlpha (0.85f), r.getWidth() * 0.03f); } },
    };
    // ---------- PRESET ARROWS ----------
    auto arrowPair = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, int style)
    {
        const float h = r.getHeight() * 0.22f, lx = r.getX() + r.getWidth() * 0.1f, rx = r.getRight() - r.getWidth() * 0.1f, y = r.getCentreY();
        g.setColour (c);
        auto both = [&] (std::function<void (float x, float dir)> fn) { fn (lx, -1.0f); fn (rx, 1.0f); };
        switch (style)
        {
            case 0: both ([&] (float x, float d) { juce::Path p; p.addTriangle (x + d * h * 0.7f, y, x - d * h * 0.5f, y - h * 0.7f, x - d * h * 0.5f, y + h * 0.7f); g.fillPath (p); }); break;
            case 1: both ([&] (float x, float d) { g.drawArrow ({ x - d * h * 1.2f, y, x + d * h * 0.8f, y }, 1.6f, h * 0.9f, h * 0.8f); }); break;
            case 2: both ([&] (float x, float d) { for (int i = 0; i < 2; ++i) { juce::Path p; const float o = d * (float) i * h * 0.6f; p.startNewSubPath (x - d * h * 0.4f + o, y - h * 0.7f); p.lineTo (x + d * h * 0.3f + o, y); p.lineTo (x - d * h * 0.4f + o, y + h * 0.7f); g.strokePath (p, strk (1.6f)); } }); break;
            case 3: both ([&] (float x, float d) { juce::Path p; p.addCentredArc (x, y, h * 0.9f, h * 0.9f, 0.0f, d > 0 ? 3.6f : -3.6f, d > 0 ? 3.6f + 4.2f : -3.6f - 4.2f, true); g.strokePath (p, strk (1.6f));
                                                  juce::Path hd; const float ex = x + d * h * 0.9f * 0.5f; hd.addTriangle (ex, y - h * 1.0f, ex + d * h * 0.6f, y - h * 0.55f, ex - d * h * 0.05f, y - h * 0.25f); g.fillPath (hd); }); break;
            case 4: both ([&] (float x, float d) { g.drawEllipse (juce::Rectangle<float> (h * 2.4f, h * 2.4f).withCentre ({ x, y }), 1.3f); juce::Path p; p.startNewSubPath (x - d * h * 0.25f, y - h * 0.55f); p.lineTo (x + d * h * 0.3f, y); p.lineTo (x - d * h * 0.25f, y + h * 0.55f); g.strokePath (p, strk (1.6f)); }); break;
            case 5: both ([&] (float x, float d) { juce::Path p; p.startNewSubPath (x - d * h * 1.4f, y + h * 0.5f); p.lineTo (x + d * h * 0.4f, y + h * 0.5f); p.lineTo (x - d * h * 0.2f, y - h * 0.4f); g.strokePath (p, strk (1.6f)); }); break;
            case 6: both ([&] (float x, float d) { juce::Path p; p.addTriangle (x + d * h * 0.6f, y, x - d * h * 0.4f, y - h * 0.6f, x - d * h * 0.4f, y + h * 0.6f); g.strokePath (p, strk (1.4f)); }); break;
            case 7: both ([&] (float x, float d) { g.fillRoundedRectangle (juce::Rectangle<float> (h * 0.35f, h * 1.4f).withCentre ({ x - d * h * 0.55f, y }), 1.0f); juce::Path p; p.addTriangle (x + d * h * 0.6f, y, x - d * h * 0.2f, y - h * 0.7f, x - d * h * 0.2f, y + h * 0.7f); g.fillPath (p); }); break;
            case 8: both ([&] (float x, float d) { juce::Path p; p.startNewSubPath (x - d * h * 0.9f, y - h * 0.6f); p.quadraticTo (x + d * h * 0.4f, y - h * 0.6f, x + d * h * 0.4f, y + h * 0.4f); g.strokePath (p, strk (1.6f));
                                                  juce::Path hd; hd.addTriangle (x + d * h * 0.05f, y + h * 0.2f, x + d * h * 0.75f, y + h * 0.2f, x + d * h * 0.4f, y + h * 0.85f); g.fillPath (hd); }); break;
            default: { g.setColour (c.withAlpha (0.5f)); for (int i = 0; i < 5; ++i) g.fillEllipse (juce::Rectangle<float> (i == 2 ? 6.0f : 4.0f, i == 2 ? 6.0f : 4.0f).withCentre ({ r.getCentreX() + (float) (i - 2) * 10.0f, r.getBottom() - h * 0.4f }));
                       g.setColour (c); both ([&] (float x, float d) { juce::Path p; p.startNewSubPath (x - d * h * 0.3f, y - h * 0.6f); p.lineTo (x + d * h * 0.3f, y); p.lineTo (x - d * h * 0.3f, y + h * 0.6f); g.strokePath (p, strk (1.2f)); }); } break;
        }
    };
    // ---------- a sheet: 10 cells (2 x 5), each: at rest, hovered (halo, bigger, brighter), real size with its word ----------
    auto sheet = [&] (const juce::String& title, const juce::String& word, const std::vector<std::pair<juce::String, IconFn>>& icons, const juce::String& file)
    {
        const int W = 1440, H = 700;
        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
        g.fillAll (page());
        g.setColour (text()); g.setFont (heading (24.0f)); g.drawText (title, 40, 20, 1300, 30, juce::Justification::left);
        for (size_t i = 0; i < icons.size(); ++i)
        {
            const int col = (int) i % 5, row = (int) i / 5;
            auto cell = juce::Rectangle<float> (40.0f + col * 276.0f, 66.0f + row * 312.0f, 256.0f, 292.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            auto rest = juce::Rectangle<float> (cell.getX() + 22, cell.getY() + 26, 90, 90), hov = rest.translated (122, 0);
            icons[i].second (g, rest.reduced (10), juce::Colours::white.withAlpha (0.8f), 0.0);
            drawGlow (g, hov.getCentre(), 62.0f, juce::Colours::white, 0.12f);
            icons[i].second (g, hov.reduced (4), juce::Colours::white, 0.0);
            g.setColour (dim()); g.setFont (mono (11.0f));
            g.drawText ("as it sits", rest.withY (rest.getBottom() + 2).withHeight (16).toNearestInt(), juce::Justification::centred);
            g.drawText ("hovered", hov.withY (hov.getBottom() + 2).withHeight (16).toNearestInt(), juce::Justification::centred);
            // as a tab: the icon at real size with its word, lit (selected) in the buttons colour
            auto tab = juce::Rectangle<float> (cell.getX() + 22, cell.getY() + 150, 212, 50);
            g.setColour (field()); g.fillRoundedRectangle (tab, 10.0f);
            drawGlow (g, tab.getCentre(), 70.0f, C, 0.18f);
            icons[i].second (g, juce::Rectangle<float> (30, 30).withCentre ({ tab.getX() + 50, tab.getCentreY() }), C.brighter (0.2f), 0.0);
            g.setColour (C.brighter (0.25f)); g.setFont (body (17.0f, true)); g.drawText (word, (int) tab.getX() + 74, (int) tab.getY(), 120, (int) tab.getHeight(), juce::Justification::centredLeft);
            g.setColour (text()); g.setFont (body (13.5f, true));
            g.drawFittedText (icons[i].first, cell.withTop (cell.getBottom() - 74).reduced (12, 8).toNearestInt(), juce::Justification::centred, 2);
        }
        save (im, dir.getChildFile (file));
    };
    sheet ("Stitch: 10 options", "Stitch", stitch, "1 Stitch icons.png");
    sheet ("Blend: 10 options (1 double helix and 2 morphing wave also move: see the GIF)", "Blend", blend, "2 Blend icons.png");
    sheet ("FX: 10 options", "FX", fx, "3 FX icons.png");
    sheet ("Instrument & misc settings (envelope + wrench): 10 options", "Instrument", misc, "4 Instrument icons.png");
    // preset arrows
    {
        const int W = 1440, H = 470;
        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
        g.fillAll (page());
        g.setColour (text()); g.setFont (heading (24.0f)); g.drawText ("Preset arrows: 10 options (not the little chevrons)", 40, 20, 1300, 30, juce::Justification::left);
        const char* names[] { "1  solid triangles", "2  thin arrows", "3  double chevrons", "4  round arrows", "5  in rings", "6  hooked", "7  open triangles", "8  skip (bar + triangle)", "9  curling", "10  dots + thin chevrons" };
        for (int i = 0; i < 10; ++i)
        {
            const int col = i % 5, row = i / 5;
            auto cell = juce::Rectangle<float> (40.0f + col * 276.0f, 66.0f + row * 196.0f, 256.0f, 180.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            auto bar = juce::Rectangle<float> (cell.getX() + 18, cell.getY() + 26, 220, 56);
            arrowPair (g, bar, juce::Colours::white.withAlpha (0.75f), i);
            g.setColour (juce::Colours::white.withAlpha (0.9f)); g.setFont (body (16.0f)); g.drawText ("Init", bar.toNearestInt(), juce::Justification::centred);
            auto bar2 = bar.translated (0, 58);   // hovered: a halo behind the whole preset
            drawGlow (g, bar2.getCentre(), 110.0f, juce::Colours::white, 0.1f);
            arrowPair (g, bar2, juce::Colours::white, i);
            g.setColour (juce::Colours::white); g.setFont (body (17.0f, true)); g.drawText ("808 Slides", bar2.toNearestInt(), juce::Justification::centred);
            g.setColour (text()); g.setFont (body (13.0f, true)); g.drawText (names[i], cell.withTop (cell.getBottom() - 34).toNearestInt(), juce::Justification::centred);
        }
        save (im, dir.getChildFile ("5 Preset arrows.png"));
    }
    // ---------- knobs: the original style, modernised (no outline-circle knobs) -------------------------------------
    // A: the original ring (our real knob), B: thinner arc with a soft lit trail, C: a filled body with an inner arc, D: arc with a value glow at its tip
    auto knobStyle = [&] (juce::Graphics& g, juce::Point<float> c, float rad, float v, int style, double hover, juce::Colour col)
    {
        const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f, av = a0 + (a1 - a0) * v;
        const float rr = rad * (float) (1.0 + 0.08 * hover);
        drawGlow (g, c, rr * 1.7f, col, (float) (0.05 + 0.15 * v + 0.12 * hover));
        auto arc = [&] (float r, float from, float to, float w, juce::Colour cc) { juce::Path p; p.addCentredArc (c.x, c.y, r, r, 0.0f, from, to, true); g.setColour (cc); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
        switch (style)
        {
            case 0:   // the original: track + value ring, dark body, pointer
                arc (rr, a0, a1, rr * 0.13f, juce::Colours::white.withAlpha (0.08f));
                arc (rr, a0, av, rr * 0.13f, col.brighter ((float) (0.2 * hover)));
                { juce::ColourGradient body (control().brighter (0.15f), c.x, c.y - rr, control().darker (0.3f), c.x, c.y + rr, false); g.setGradientFill (body); g.fillEllipse (juce::Rectangle<float> (rr * 1.4f, rr * 1.4f).withCentre (c)); }
                g.setColour (juce::Colours::white.withAlpha (0.9f)); g.drawLine (c.x, c.y, c.x + std::sin (av) * rr * 0.55f, c.y - std::cos (av) * rr * 0.55f, rr * 0.09f);
                break;
            case 1:   // thinner arc, a soft lit trail behind the value, a small solid body
                arc (rr, a0, a1, rr * 0.06f, juce::Colours::white.withAlpha (0.1f));
                arc (rr, a0, av, rr * 0.2f, col.withAlpha (0.18f));
                arc (rr, a0, av, rr * 0.07f, col.brighter ((float) (0.25 * hover)));
                { juce::ColourGradient body (control().brighter (0.2f), c.x, c.y - rr, control().darker (0.35f), c.x, c.y + rr, false); g.setGradientFill (body); g.fillEllipse (juce::Rectangle<float> (rr * 1.3f, rr * 1.3f).withCentre (c)); }
                g.setColour (col.brighter (0.4f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.16f, rr * 0.16f).withCentre ({ c.x + std::sin (av) * rr * 0.42f, c.y - std::cos (av) * rr * 0.42f }));
                break;
            case 2:   // a full lit body: the value as an inner arc, the pointer a short line
                { juce::ColourGradient body (control().brighter (0.25f), c.x, c.y - rr, control().darker (0.25f), c.x, c.y + rr, false); g.setGradientFill (body); g.fillEllipse (juce::Rectangle<float> (rr * 2.0f, rr * 2.0f).withCentre (c)); }
                g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawEllipse (juce::Rectangle<float> (rr * 2.0f, rr * 2.0f).withCentre (c), 1.0f);
                arc (rr * 0.78f, a0, av, rr * 0.1f, col.brighter ((float) (0.2 * hover)));
                g.setColour (juce::Colours::white.withAlpha (0.9f)); g.drawLine (c.x + std::sin (av) * rr * 0.3f, c.y - std::cos (av) * rr * 0.3f, c.x + std::sin (av) * rr * 0.62f, c.y - std::cos (av) * rr * 0.62f, rr * 0.09f);
                break;
            default:  // segmented ring (ticks) lit up to the value
                for (int i = 0; i <= 24; ++i)
                {
                    const float a = a0 + (a1 - a0) * (float) i / 24.0f;
                    const bool on = a <= av + 0.001f;
                    g.setColour (on ? col.brighter ((float) (0.2 * hover)) : juce::Colours::white.withAlpha (0.1f));
                    g.drawLine (c.x + std::sin (a) * rr * 0.86f, c.y - std::cos (a) * rr * 0.86f, c.x + std::sin (a) * rr * 1.08f, c.y - std::cos (a) * rr * 1.08f, rr * 0.07f);
                }
                { juce::ColourGradient body (control().brighter (0.15f), c.x, c.y - rr, control().darker (0.3f), c.x, c.y + rr, false); g.setGradientFill (body); g.fillEllipse (juce::Rectangle<float> (rr * 1.4f, rr * 1.4f).withCentre (c)); }
                g.setColour (juce::Colours::white.withAlpha (0.9f)); g.drawLine (c.x, c.y, c.x + std::sin (av) * rr * 0.55f, c.y - std::cos (av) * rr * 0.55f, rr * 0.08f);
                break;
        }
    };
    {
        const int W = 1440, H = 520;
        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
        g.fillAll (page());
        g.setColour (text()); g.setFont (heading (24.0f)); g.drawText ("Knobs: the original look, modernised (A is today's)", 40, 20, 1300, 30, juce::Justification::left);
        const char* names[] { "A  today's ring", "B  thin arc, lit trail, dot", "C  full body, inner arc", "D  lit ticks" };
        for (int s2 = 0; s2 < 4; ++s2)
        {
            auto cell = juce::Rectangle<float> (40.0f + s2 * 345.0f, 66.0f, 325.0f, 420.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            const juce::Colour cols[] { A, B, C };
            for (int i = 0; i < 3; ++i)
            {
                const auto cc = juce::Point<float> (cell.getX() + 62 + i * 100.0f, cell.getY() + 90);
                knobStyle (g, cc, 28.0f, 0.25f + 0.3f * (float) i, s2, 0.0, cols[i]);
            }
            g.setColour (dim()); g.setFont (mono (11.0f)); g.drawText ("as they sit (A, B and buttons colours)", cell.withY (cell.getY() + 136).withHeight (16).toNearestInt(), juce::Justification::centred);
            knobStyle (g, { cell.getCentreX() - 70, cell.getY() + 240 }, 40.0f, 0.62f, s2, 1.0, A);
            knobStyle (g, { cell.getCentreX() + 70, cell.getY() + 240 }, 40.0f, 0.9f, s2, 1.0, B);
            g.setColour (dim()); g.drawText ("hovered / being turned", cell.withY (cell.getY() + 300).withHeight (16).toNearestInt(), juce::Justification::centred);
            // compact in a row with its words, as in the cards
            auto row = juce::Rectangle<float> (cell.getX() + 18, cell.getY() + 330, 290, 50);
            g.setColour (field()); g.fillRoundedRectangle (row, 10.0f);
            knobStyle (g, { row.getX() + 28, row.getCentreY() }, 14.0f, 0.55f, s2, 0.0, A);
            g.setColour (dim()); g.setFont (body (11.0f)); g.drawText ("Volume", (int) row.getX() + 50, (int) row.getY() + 8, 80, 14, juce::Justification::left);
            g.setColour (text()); g.setFont (body (13.0f, true)); g.drawText ("+12.0 dB", (int) row.getX() + 50, (int) row.getY() + 24, 80, 16, juce::Justification::left);
            knobStyle (g, { row.getX() + 168, row.getCentreY() }, 14.0f, 0.3f, s2, 0.0, B);
            g.setColour (dim()); g.setFont (body (11.0f)); g.drawText ("Keep", (int) row.getX() + 190, (int) row.getY() + 8, 80, 14, juce::Justification::left);
            g.setColour (text()); g.setFont (body (13.0f, true)); g.drawText ("47.6 ms", (int) row.getX() + 190, (int) row.getY() + 24, 80, 16, juce::Justification::left);
            g.setColour (text()); g.setFont (body (14.0f, true)); g.drawText (names[s2], cell.withTop (cell.getBottom() - 34).toNearestInt(), juce::Justification::centred);
        }
        save (im, dir.getChildFile ("6 Knobs.png"));
    }
    // ---------- GIFs: Blend 1 + 2 moving; knobs hovered and turned ---------------------------------------------------
    {
        auto fdir = dir.getChildFile ("blendgif"); fdir.createDirectory();
        for (int fr = 0; fr < 120; ++fr)
        {
            const double t = fr / 120.0;
            juce::Image im (juce::Image::ARGB, (int) (640 * k), (int) (260 * k), true);
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
            g.fillAll (page());
            for (int v = 0; v < 2; ++v)
            {
                auto cell = juce::Rectangle<float> (20.0f + v * 310.0f, 20.0f, 290.0f, 220.0f);
                g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                drawGlow (g, cell.getCentre().translated (0, -12), 90.0f, C, 0.16f);
                blend[(size_t) v].second (g, juce::Rectangle<float> (130, 110).withCentre (cell.getCentre().translated (0, -12)), juce::Colours::white, t);
                g.setColour (text()); g.setFont (body (13.0f, true)); g.drawText (blend[(size_t) v].first, cell.withTop (cell.getBottom() - 34).toNearestInt(), juce::Justification::centred);
            }
            auto f = fdir.getChildFile ("f_" + juce::String (fr).paddedLeft ('0', 4) + ".png"); save (im, f);
        }
    }
    {
        auto fdir = dir.getChildFile ("knobgif"); fdir.createDirectory();
        auto ease = [] (double t) { t = juce::jlimit (0.0, 1.0, t); return t * t * (3.0 - 2.0 * t); };
        for (int fr = 0; fr < 150; ++fr)
        {
            const double t = fr / 30.0;
            const double hover = ease ((t - 0.4) / 0.3) * (1.0 - ease ((t - 4.4) / 0.3));
            const float v = (float) (0.2 + 0.65 * ease ((t - 1.0) / 1.4) - 0.35 * ease ((t - 2.8) / 1.0));
            juce::Image im (juce::Image::ARGB, (int) (1000 * k), (int) (260 * k), true);
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
            g.fillAll (page());
            const char* names[] { "A  today's ring", "B  thin arc, lit trail, dot", "C  full body, inner arc", "D  lit ticks" };
            for (int s2 = 0; s2 < 4; ++s2)
            {
                auto cell = juce::Rectangle<float> (20.0f + s2 * 245.0f, 20.0f, 225.0f, 220.0f);
                g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                knobStyle (g, cell.getCentre().translated (0, -14), 46.0f, v, s2, hover, A);
                g.setColour (text()); g.setFont (body (12.5f, true)); g.drawText (names[s2], cell.withTop (cell.getBottom() - 32).toNearestInt(), juce::Justification::centred);
            }
            auto f = fdir.getChildFile ("f_" + juce::String (fr).paddedLeft ('0', 4) + ".png"); save (im, f);
        }
    }
    std::cout << "icon exploration -> " << dir.getFullPathName() << std::endl;
    return 0;
}


// ---- Icon round 3: his picks built upon (Stitch 1/6, Blend 1/2 with a drastic morph, FX faders, tool + ADSR, preset arrows) ----
static float morphShape (float u, float m)   // m cycles 0..3: sine -> square -> saw -> sine; u in cycles
{
    const float PI2 = juce::MathConstants<float>::twoPi;
    auto sh = [&] (int k) -> float
    {
        const float s = std::sin (u * PI2);
        switch (((k % 3) + 3) % 3)
        {
            case 0: return s;
            case 1: return std::tanh (s * 7.0f) * 0.82f;
            default: { float f = u + 0.5f; f -= std::floor (f); return (2.0f * f - 1.0f) * 0.92f; }
        }
    };
    m = std::fmod (m, 3.0f); if (m < 0) m += 3.0f;
    const int k = (int) std::floor (m); float f = m - (float) k; f = f * f * (3.0f - 2.0f * f);
    return sh (k) * (1.0f - f) + sh (k + 1) * f;
}
static juce::Path morphP (float x0, float x1, float y, float amp, float cycles, float m, float phase = 0.0f, float fade = 0.0f)
{
    juce::Path p;
    for (int i = 0; i <= 160; ++i)
    {
        const float t = (float) i / 160.0f;
        const juce::Point<float> pt (x0 + (x1 - x0) * t, y - morphShape (phase + t * cycles, m) * amp * (1.0f - fade * t));
        if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
    }
    return p;
}
static int iconExplore3 (const juce::String& outDir)
{
    using namespace ss::ui;
    juce::File dir (outDir); dir.createDirectory();
    setLook (4);
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    const auto A = lookColour (soundColours().a), B = lookColour (soundColours().b), C = lookColour (soundColours().c);
    const float k = 2.0f, PI = juce::MathConstants<float>::pi, PI2 = juce::MathConstants<float>::twoPi;
    auto save = [&] (const juce::Image& im, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat p; p.writeImageToStream (im, o); };
    auto ease = [] (double t) { t = juce::jlimit (0.0, 1.0, t); return t * t * (3.0 - 2.0 * t); };
    auto tintA = [&] (juce::Colour c) { return c.interpolatedWith (A, 0.4f); };
    auto tintB = [&] (juce::Colour c) { return c.interpolatedWith (B, 0.4f); };

    // ---------------- STITCH: two percussive sounds joined at a hard seam ----------------
    // the hit: a kick's fast, spiky first cycles, decaying into the seam
    auto hitP = [&] (juce::Rectangle<float> r, float x0, float x1, float endAmp = 0.1f)
    {
        juce::Path p; const float y = r.getCentreY(), H = r.getHeight();
        p.startNewSubPath (x0, y);
        const int n = 9;
        for (int i = 1; i <= n; ++i)
        {
            const float t = (float) i / n, amp = H * (0.44f * (1.0f - t) + endAmp * t);
            p.lineTo (x0 + (x1 - x0) * (t - 0.5f / n), y + (i % 2 ? -amp : amp));
        }
        p.lineTo (x1, y);
        return p;
    };
    auto bodyP = [&] (juce::Rectangle<float> r, float x0, float x1, float amp = 0.3f, float cycles = 1.5f, float fade = 0.3f) { return waveP (x0, x1, r.getCentreY(), r.getHeight() * amp, cycles, fade); };
    auto seam = [&] (juce::Graphics& g, juce::Rectangle<float> r, float x, juce::Colour c, float w = 1.6f, float ext = 0.08f)
    { g.setColour (c); g.drawLine (x, r.getY() + r.getHeight() * ext, x, r.getBottom() - r.getHeight() * ext, w); };
    std::vector<std::pair<juce::String, IconFn>> stitch {
        { "1  kick into 808, solid seam", [&] (auto& g, auto r, auto c, double) {
            const float x = r.getX() + r.getWidth() * 0.44f, w = r.getWidth() * 0.045f;
            g.setColour (tintA (c)); g.strokePath (hitP (r, r.getX(), x), strk (w));
            g.setColour (tintB (c)); g.strokePath (bodyP (r, x, r.getRight()), strk (w));
            seam (g, r, x, c, r.getWidth() * 0.035f, 0.04f); } },
        { "2  seam with stitches across it", [&] (auto& g, auto r, auto c, double) {
            const float x = r.getCentreX(), w = r.getWidth() * 0.042f;
            g.setColour (tintA (c)); g.strokePath (hitP (r, r.getX(), x), strk (w));
            g.setColour (tintB (c)); g.strokePath (bodyP (r, x, r.getRight()), strk (w));
            seam (g, r, x, c.withAlpha (0.55f), 1.2f, 0.04f);
            g.setColour (c);
            for (int i = 0; i < 3; ++i) { const float y = r.getY() + r.getHeight() * (0.2f + 0.3f * (float) i), s = r.getWidth() * 0.06f; g.drawLine (x - s, y - s * 0.6f, x + s, y + s * 0.6f, 1.5f); } } },
        { "3  hard cut: hit stops mid-swing", [&] (auto& g, auto r, auto c, double) {
            const float x = r.getX() + r.getWidth() * 0.46f, y = r.getCentreY(), H = r.getHeight(), w = r.getWidth() * 0.045f;
            juce::Path a; a.startNewSubPath (r.getX(), y);
            const float pts[] { -0.42f, 0.36f, -0.3f, 0.24f, -0.3f };
            for (int i = 0; i < 5; ++i) a.lineTo (r.getX() + (x - r.getX()) * (0.12f + 0.22f * (float) i), y + H * pts[i]);
            a.lineTo (x, y - H * 0.34f);
            g.setColour (tintA (c)); g.strokePath (a, strk (w));
            g.setColour (tintB (c)); g.strokePath (waveP (x, r.getRight(), y, H * 0.34f, 1.25f, 0.25f, PI * 0.5f), strk (w));
            drawGlow (g, { x, y }, r.getWidth() * 0.28f, c, 0.18f);
            seam (g, r, x, c, r.getWidth() * 0.03f, 0.02f); } },
        { "4  meeting point + seam (1 + 6)", [&] (auto& g, auto r, auto c, double) {
            const float mx = r.getCentreX(), y = r.getCentreY(), w = r.getWidth() * 0.042f;
            seam (g, r, mx, c.withAlpha (0.4f), 1.2f, 0.06f);
            g.setColour (tintA (c)); g.strokePath (hitP (r, r.getX(), mx, 0.02f), strk (w));
            g.setColour (tintB (c)); g.strokePath (bodyP (r, mx, r.getRight(), 0.3f, 1.0f, 0.2f), strk (w));
            g.setColour (c); g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.1f, r.getWidth() * 0.1f).withCentre ({ mx, y })); } },
        { "5  dashed seam, two colours", [&] (auto& g, auto r, auto c, double) {
            const float x = r.getX() + r.getWidth() * 0.42f, w = r.getWidth() * 0.045f;
            g.setColour (A.interpolatedWith (c, 0.25f)); g.strokePath (hitP (r, r.getX(), x), strk (w));
            g.setColour (B.interpolatedWith (c, 0.25f)); g.strokePath (bodyP (r, x, r.getRight()), strk (w));
            juce::Path l; l.startNewSubPath (x, r.getY()); l.lineTo (x, r.getBottom());
            juce::Path d; const float dash[] { 3.0f, 3.0f }; juce::PathStrokeType (1.6f).createDashedStroke (d, l, dash, 2);
            g.setColour (c); g.fillPath (d); } },
        { "6  filled hit, line body", [&] (auto& g, auto r, auto c, double) {
            const float x = r.getX() + r.getWidth() * 0.4f, y = r.getCentreY(), H = r.getHeight();
            juce::Path f; f.startNewSubPath (r.getX(), y);
            for (int i = 0; i <= 20; ++i) { const float t = (float) i / 20.0f; f.lineTo (r.getX() + (x - r.getX()) * t, y - H * 0.42f * (1.0f - 0.75f * t) * (0.75f + 0.25f * std::sin (t * 40.0f))); }
            for (int i = 20; i >= 0; --i) { const float t = (float) i / 20.0f; f.lineTo (r.getX() + (x - r.getX()) * t, y + H * 0.42f * (1.0f - 0.75f * t) * (0.75f + 0.25f * std::cos (t * 37.0f))); }
            f.closeSubPath();
            g.setColour (tintA (c).withAlpha (0.8f)); g.fillPath (f);
            g.setColour (tintB (c)); g.strokePath (bodyP (r, x, r.getRight(), 0.32f, 1.25f, 0.25f), strk (r.getWidth() * 0.045f));
            seam (g, r, x, c, 1.8f, 0.04f); } },
        { "7  slanted cut", [&] (auto& g, auto r, auto c, double) {
            const float x0 = r.getX() + r.getWidth() * 0.52f, x1 = r.getX() + r.getWidth() * 0.38f, w = r.getWidth() * 0.045f;
            juce::Path left; left.startNewSubPath (r.getX() - 4, r.getY() - 4); left.lineTo (x0, r.getY() - 4); left.lineTo (x1, r.getBottom() + 4); left.lineTo (r.getX() - 4, r.getBottom() + 4); left.closeSubPath();
            juce::Path right; right.startNewSubPath (x0, r.getY() - 4); right.lineTo (r.getRight() + 4, r.getY() - 4); right.lineTo (r.getRight() + 4, r.getBottom() + 4); right.lineTo (x1, r.getBottom() + 4); right.closeSubPath();
            { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (left); g.setColour (tintA (c)); g.strokePath (hitP (r, r.getX(), x0 + 4, 0.25f), strk (w)); }
            { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (right); g.setColour (tintB (c)); g.strokePath (bodyP (r, x1 - 4, r.getRight(), 0.32f, 1.5f, 0.3f), strk (w)); }
            g.setColour (c); g.drawLine (x0, r.getY() + 2, x1, r.getBottom() - 2, 1.8f); } },
        { "8  small gap, seam caps", [&] (auto& g, auto r, auto c, double) {
            const float x = r.getCentreX(), gap = r.getWidth() * 0.05f, w = r.getWidth() * 0.045f;
            g.setColour (tintA (c)); g.strokePath (hitP (r, r.getX(), x - gap), strk (w));
            g.setColour (tintB (c)); g.strokePath (bodyP (r, x + gap, r.getRight()), strk (w));
            g.setColour (c);
            g.drawLine (x, r.getY() + r.getHeight() * 0.12f, x, r.getBottom() - r.getHeight() * 0.12f, 1.6f);
            for (float yy : { r.getY() + r.getHeight() * 0.12f, r.getBottom() - r.getHeight() * 0.12f }) g.drawLine (x - gap, yy, x + gap, yy, 1.6f); } },
        { "9  seam knot (ring at the join)", [&] (auto& g, auto r, auto c, double) {
            const float mx = r.getX() + r.getWidth() * 0.45f, y = r.getCentreY(), w = r.getWidth() * 0.042f, d = r.getWidth() * 0.14f;
            g.setColour (tintA (c)); g.strokePath (hitP (r, r.getX(), mx - d * 0.5f, 0.02f), strk (w));
            g.setColour (tintB (c)); g.strokePath (bodyP (r, mx + d * 0.5f, r.getRight(), 0.3f, 1.0f, 0.2f), strk (w));
            g.setColour (c); g.drawEllipse (juce::Rectangle<float> (d, d).withCentre ({ mx, y }), 1.8f);
            g.drawLine (mx, r.getY() + r.getHeight() * 0.06f, mx, y - d * 0.5f - 3, 1.4f); g.drawLine (mx, y + d * 0.5f + 3, mx, r.getBottom() - r.getHeight() * 0.06f, 1.4f); } },
        { "10  bars for the hit, wave for the body", [&] (auto& g, auto r, auto c, double) {
            const float x = r.getX() + r.getWidth() * 0.44f, y = r.getCentreY(), H = r.getHeight();
            g.setColour (tintA (c));
            for (int i = 0; i < 7; ++i)
            {
                const float t = (float) i / 6.0f, h = H * (0.86f - 0.62f * t) * (i % 2 ? 0.8f : 1.0f), bx = r.getX() + (x - r.getX() - 6) * t + 2;
                g.fillRoundedRectangle (juce::Rectangle<float> (r.getWidth() * 0.035f, h).withCentre ({ bx, y }), 1.5f);
            }
            g.setColour (tintB (c)); g.strokePath (bodyP (r, x, r.getRight(), 0.32f, 1.5f, 0.3f), strk (r.getWidth() * 0.045f));
            seam (g, r, x, c, 1.8f, 0.04f); } },
    };

    // ---------------- BLEND: helix and morph; on hover / open the wave sweeps sine -> square -> saw ----------------
    auto mOf = [] (double t) { return (float) (t * 3.0); };   // t: 0 at rest, then the morph runs
    std::vector<std::pair<juce::String, IconFn>> blend {
        { "1  morph: sine > square > saw", [&] (auto& g, auto r, auto c, double t) {
            const float m = mOf (t);
            g.setColour (A.interpolatedWith (B, 0.5f + 0.5f * std::sin ((float) t * PI2)).interpolatedWith (c, 0.25f));
            g.strokePath (morphP (r.getX() + r.getWidth() * 0.06f, r.getRight() - r.getWidth() * 0.06f, r.getCentreY(), r.getHeight() * 0.32f, 2.0f, m), strk (r.getWidth() * 0.05f)); } },
        { "2  helix, strands morphing", [&] (auto& g, auto r, auto c, double t) {
            const float m = mOf (t);
            for (int s = 0; s < 2; ++s)
            {
                g.setColour ((s == 0 ? A : B).interpolatedWith (c, 0.25f));
                juce::Path p; const float x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.06f;
                for (int i = 0; i <= 160; ++i) { const float u = (float) i / 160.0f; const float v = morphShape (u * 1.5f + (float) t * 0.5f, m) * (s == 0 ? 1.0f : -1.0f);
                    const juce::Point<float> pt (x0 + (x1 - x0) * u, r.getCentreY() - v * r.getHeight() * 0.3f); if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt); }
                g.strokePath (p, strk (r.getWidth() * 0.042f));
            }
            g.setColour (c.withAlpha (0.45f));
            for (int i = 0; i < 7; ++i) { const float u = (i + 0.5f) / 7.0f, x = r.getX() + r.getWidth() * (0.06f + 0.88f * u), a = morphShape (u * 1.5f + (float) t * 0.5f, m) * r.getHeight() * 0.3f; g.drawLine (x, r.getCentreY() - a, x, r.getCentreY() + a, 1.0f); } } },
        { "3  wavetable stack", [&] (auto& g, auto r, auto c, double t) {
            const float m = mOf (t);
            for (int f = 3; f >= 0; --f)
            {
                const float o = (float) f * r.getWidth() * 0.07f;
                g.setColour ((f == 0 ? c : c.withAlpha (0.18f + 0.1f * (float) (3 - f))).interpolatedWith (f == 0 ? C : c, f == 0 ? 0.15f : 0.0f));
                g.strokePath (morphP (r.getX() + r.getWidth() * 0.04f + o, r.getRight() - r.getWidth() * 0.26f + o, r.getCentreY() + r.getHeight() * 0.1f - o, r.getHeight() * 0.24f, 1.0f, m + (float) f * 0.5f), strk (r.getWidth() * (f == 0 ? 0.045f : 0.025f)));
            } } },
        { "4  morph with a trail", [&] (auto& g, auto r, auto c, double t) {
            const float m = mOf (t);
            for (int k2 = 3; k2 >= 0; --k2)
            {
                g.setColour ((k2 == 0 ? c : c.withAlpha (0.12f * (float) (4 - k2))).interpolatedWith (k2 == 0 ? A.interpolatedWith (B, 0.5f) : c, 0.2f));
                g.strokePath (morphP (r.getX() + r.getWidth() * 0.06f, r.getRight() - r.getWidth() * 0.06f, r.getCentreY(), r.getHeight() * 0.32f, 2.0f, m - (float) k2 * 0.18f), strk (r.getWidth() * (k2 == 0 ? 0.05f : 0.03f)));
            } } },
        { "5  helix: sine strand + morphing strand", [&] (auto& g, auto r, auto c, double t) {
            const float m = mOf (t), x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.06f;
            g.setColour (A.interpolatedWith (c, 0.25f)); g.strokePath (morphP (x0, x1, r.getCentreY(), r.getHeight() * 0.3f, 1.5f, 0.0f, (float) t * 0.5f), strk (r.getWidth() * 0.042f));
            g.setColour (B.interpolatedWith (c, 0.25f)); g.strokePath (morphP (x0, x1, r.getCentreY(), -r.getHeight() * 0.3f, 1.5f, m, (float) t * 0.5f), strk (r.getWidth() * 0.042f)); } },
        { "6  A in, B out (one wave crossing over)", [&] (auto& g, auto r, auto c, double t) {
            const float m = mOf (t), x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.06f;
            juce::Path p;
            for (int i = 0; i <= 160; ++i) { const float u = (float) i / 160.0f; const float v = morphShape (u * 2.0f, 0.0f) * (1.0f - u) + morphShape (u * 2.0f, 1.0f + m) * u;
                const juce::Point<float> pt (x0 + (x1 - x0) * u, r.getCentreY() - v * r.getHeight() * 0.32f); if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt); }
            juce::ColourGradient gr (A.interpolatedWith (c, 0.2f), x0, 0, B.interpolatedWith (c, 0.2f), x1, 0, false);
            g.setGradientFill (gr); g.strokePath (p, strk (r.getWidth() * 0.05f)); } },
        { "7  wavetable, scanning line", [&] (auto& g, auto r, auto c, double t) {
            const float m = mOf (t);
            for (int f = 4; f >= 0; --f)
            {
                const float o = (float) f * r.getWidth() * 0.055f, lit = 1.0f - std::min (1.0f, std::abs ((float) f - std::fmod ((float) t * 8.0f, 5.0f)));
                g.setColour (c.withAlpha (0.2f + 0.7f * (f == 0 ? 1.0f : juce::jmax (lit, 0.0f) * (t > 0 ? 1.0f : 0.0f))));
                g.strokePath (morphP (r.getX() + r.getWidth() * 0.02f + o, r.getRight() - r.getWidth() * 0.24f + o, r.getCentreY() + r.getHeight() * 0.14f - o, r.getHeight() * 0.2f, 1.0f, (float) f * 0.6f + m), strk (r.getWidth() * 0.03f));
            } } },
        { "8  one cycle in a scope", [&] (auto& g, auto r, auto c, double t) {
            const auto b = r.reduced (r.getWidth() * 0.08f);
            g.setColour (c.withAlpha (0.35f)); g.drawRoundedRectangle (b, b.getWidth() * 0.2f, 1.4f);
            g.setColour (c.withAlpha (0.15f)); g.drawLine (b.getX() + 4, b.getCentreY(), b.getRight() - 4, b.getCentreY(), 1.0f);
            g.setColour (A.interpolatedWith (B, 0.5f).interpolatedWith (c, 0.3f));
            g.strokePath (morphP (b.getX() + b.getWidth() * 0.14f, b.getRight() - b.getWidth() * 0.14f, b.getCentreY(), b.getHeight() * 0.3f, 1.0f, mOf (t)), strk (r.getWidth() * 0.05f)); } },
        { "9  helix in a ring", [&] (auto& g, auto r, auto c, double t) {
            const auto b = r.reduced (r.getWidth() * 0.06f);
            g.setColour (c.withAlpha (0.4f)); g.drawEllipse (b, 1.5f);
            juce::Graphics::ScopedSaveState s (g); juce::Path cl; cl.addEllipse (b.reduced (2)); g.reduceClipRegion (cl);
            for (int st = 0; st < 2; ++st) { g.setColour ((st == 0 ? A : B).interpolatedWith (c, 0.25f)); g.strokePath (morphP (b.getX(), b.getRight(), b.getCentreY(), b.getHeight() * 0.26f * (st == 0 ? 1.0f : -1.0f), 1.5f, mOf (t), (float) t * 0.5f), strk (r.getWidth() * 0.042f)); } } },
        { "10  two waves becoming one", [&] (auto& g, auto r, auto c, double t) {
            const float m = mOf (t), x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.06f, mid = x0 + (x1 - x0) * 0.42f;
            g.setColour (A.interpolatedWith (c, 0.3f)); g.strokePath (morphP (x0, mid, r.getCentreY() - r.getHeight() * 0.2f, r.getHeight() * 0.13f, 1.0f, 0.0f), strk (r.getWidth() * 0.035f));
            g.setColour (B.interpolatedWith (c, 0.3f)); g.strokePath (morphP (x0, mid, r.getCentreY() + r.getHeight() * 0.2f, r.getHeight() * 0.13f, 1.0f, 2.0f), strk (r.getWidth() * 0.035f));
            g.setColour (c.withAlpha (0.4f)); g.drawLine (mid + 2, r.getCentreY() - r.getHeight() * 0.2f, mid + r.getWidth() * 0.08f, r.getCentreY(), 1.2f); g.drawLine (mid + 2, r.getCentreY() + r.getHeight() * 0.2f, mid + r.getWidth() * 0.08f, r.getCentreY(), 1.2f);
            g.setColour (C.interpolatedWith (c, 0.3f)); g.strokePath (morphP (mid + r.getWidth() * 0.08f, x1, r.getCentreY(), r.getHeight() * 0.3f, 1.0f, 0.8f + m), strk (r.getWidth() * 0.05f)); } },
    };

    // ---------------- FX: three faders (his pick) + 10 more; on hover the faders move ----------------
    auto faders = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t, int n, bool caps, bool horizontal)
    {
        for (int i = 0; i < n; ++i)
        {
            const float rest[] { 0.3f, 0.65f, 0.45f, 0.75f }, moved[] { 0.7f, 0.25f, 0.6f, 0.35f };
            const float wob = t > 0 ? 0.06f * std::sin ((float) t * PI2 * 2.0f + (float) i * 1.7f) : 0.0f;
            const float pos = rest[i] + (moved[i] - rest[i]) * (float) ease (t * 3.0) + wob * (float) ease (t * 3.0);
            const float f = (float) i / (float) juce::jmax (1, n - 1);
            if (! horizontal)
            {
                const float x = r.getX() + r.getWidth() * (0.25f + 0.5f * f), y = r.getY() + r.getHeight() * (0.14f + 0.72f * pos);
                g.setColour (c.withAlpha (0.45f)); g.drawLine (x, r.getY() + r.getHeight() * 0.14f, x, r.getBottom() - r.getHeight() * 0.14f, r.getWidth() * 0.03f);
                g.setColour (c); g.drawLine (x, y, x, r.getBottom() - r.getHeight() * 0.14f, r.getWidth() * 0.03f);
                if (caps) drawGlow (g, { x, y }, r.getWidth() * 0.16f, C, 0.25f);
                g.fillRoundedRectangle (juce::Rectangle<float> (r.getWidth() * 0.16f, r.getHeight() * 0.1f).withCentre ({ x, y }), 2.0f);
            }
            else
            {
                const float y = r.getY() + r.getHeight() * (0.25f + 0.5f * f), x = r.getX() + r.getWidth() * (0.14f + 0.72f * pos);
                g.setColour (c.withAlpha (0.45f)); g.drawLine (r.getX() + r.getWidth() * 0.14f, y, r.getRight() - r.getWidth() * 0.14f, y, r.getHeight() * 0.03f);
                g.setColour (c); g.drawLine (r.getX() + r.getWidth() * 0.14f, y, x, y, r.getHeight() * 0.03f);
                g.fillRoundedRectangle (juce::Rectangle<float> (r.getWidth() * 0.1f, r.getHeight() * 0.16f).withCentre ({ x, y }), 2.0f);
            }
        }
    };
    auto knobIcon = [&] (juce::Graphics& g, juce::Point<float> p, float rad, float v, juce::Colour c)
    {
        juce::Path a; a.addCentredArc (p.x, p.y, rad, rad, 0.0f, PI * 1.25f, PI * 1.25f + PI * 1.5f * v, true);
        g.setColour (c.withAlpha (0.3f)); g.drawEllipse (juce::Rectangle<float> (rad * 2, rad * 2).withCentre (p), 1.0f);
        g.setColour (c); g.strokePath (a, strk (rad * 0.28f));
    };
    std::vector<std::pair<juce::String, IconFn>> fx {
        { "your pick: 2  three faders", [&] (auto& g, auto r, auto c, double t) { faders (g, r, c, t, 3, false, false); } },
        { "1  faders with lit caps", [&] (auto& g, auto r, auto c, double t) { faders (g, r, c, t, 3, true, false); } },
        { "2  four faders", [&] (auto& g, auto r, auto c, double t) { faders (g, r, c, t, 4, false, false); } },
        { "3  faders lying down", [&] (auto& g, auto r, auto c, double t) { faders (g, r, c, t, 3, false, true); } },
        { "4  faders under a wave", [&] (auto& g, auto r, auto c, double t) {
            g.setColour (c.withAlpha (0.7f)); g.strokePath (waveP (r.getX() + r.getWidth() * 0.12f, r.getRight() - r.getWidth() * 0.12f, r.getY() + r.getHeight() * 0.18f, r.getHeight() * 0.08f, 2.0f, 0.0f, (float) t * PI2 * 2.0f), strk (r.getWidth() * 0.03f));
            faders (g, r.withTrimmedTop (r.getHeight() * 0.25f), c, t, 3, false, false); } },
        { "5  rack: three units with lights", [&] (auto& g, auto r, auto c, double t) {
            for (int i = 0; i < 3; ++i)
            {
                const auto u = juce::Rectangle<float> (r.getWidth() * 0.76f, r.getHeight() * 0.22f).withCentre ({ r.getCentreX(), r.getY() + r.getHeight() * (0.22f + 0.28f * (float) i) });
                g.setColour (c.withAlpha (0.8f)); g.drawRoundedRectangle (u, 3.0f, 1.5f);
                const bool on = t > 0 ? std::fmod ((float) t * 6.0f + (float) i, 3.0f) < 1.6f : i != 1;
                if (on) drawGlow (g, { u.getX() + u.getWidth() * 0.16f, u.getCentreY() }, r.getWidth() * 0.12f, C, 0.35f);
                g.setColour (on ? C.brighter (0.4f) : c.withAlpha (0.3f)); g.fillEllipse (juce::Rectangle<float> (u.getHeight() * 0.36f, u.getHeight() * 0.36f).withCentre ({ u.getX() + u.getWidth() * 0.16f, u.getCentreY() }));
                g.setColour (c.withAlpha (0.6f)); g.drawLine (u.getX() + u.getWidth() * 0.34f, u.getCentreY(), u.getRight() - u.getWidth() * 0.12f, u.getCentreY(), 1.4f);
            } } },
        { "6  pedal", [&] (auto& g, auto r, auto c, double t) {
            const auto b = juce::Rectangle<float> (r.getWidth() * 0.58f, r.getHeight() * 0.8f).withCentre (r.getCentre());
            g.setColour (c); g.drawRoundedRectangle (b, b.getWidth() * 0.16f, r.getWidth() * 0.04f);
            knobIcon (g, { b.getX() + b.getWidth() * 0.3f, b.getY() + b.getHeight() * 0.24f }, b.getWidth() * 0.13f, 0.4f + 0.4f * (float) ease (t * 3.0), c);
            knobIcon (g, { b.getRight() - b.getWidth() * 0.3f, b.getY() + b.getHeight() * 0.24f }, b.getWidth() * 0.13f, 0.7f - 0.3f * (float) ease (t * 3.0), c);
            g.setColour (c.withAlpha (0.8f)); g.drawEllipse (juce::Rectangle<float> (b.getWidth() * 0.34f, b.getWidth() * 0.34f).withCentre ({ b.getCentreX(), b.getY() + b.getHeight() * 0.68f }), 1.6f);
            if (t > 0) drawGlow (g, { b.getCentreX(), b.getY() + b.getHeight() * 0.68f }, b.getWidth() * 0.4f, C, 0.3f); } },
        { "7  one fader, two knobs", [&] (auto& g, auto r, auto c, double t) {
            faders (g, r.withTrimmedRight (r.getWidth() * 0.5f).withTrimmedLeft (-r.getWidth() * 0.2f), c, t, 1, false, false);
            knobIcon (g, { r.getX() + r.getWidth() * 0.66f, r.getY() + r.getHeight() * 0.3f }, r.getWidth() * 0.12f, 0.3f + 0.5f * (float) ease (t * 3.0), c);
            knobIcon (g, { r.getX() + r.getWidth() * 0.66f, r.getY() + r.getHeight() * 0.7f }, r.getWidth() * 0.12f, 0.8f - 0.4f * (float) ease (t * 3.0), c); } },
        { "8  a wave through three nodes", [&] (auto& g, auto r, auto c, double t) {
            g.setColour (c.withAlpha (0.8f)); g.strokePath (waveP (r.getX() + r.getWidth() * 0.06f, r.getRight() - r.getWidth() * 0.06f, r.getCentreY(), r.getHeight() * 0.2f, 1.5f, 0.0f, (float) t * PI2), strk (r.getWidth() * 0.035f));
            for (int i = 0; i < 3; ++i)
            {
                const auto p = juce::Point<float> (r.getX() + r.getWidth() * (0.22f + 0.28f * (float) i), r.getCentreY());
                const bool lit = t > 0 && std::fmod ((float) t * 6.0f, 3.0f) >= (float) i && std::fmod ((float) t * 6.0f, 3.0f) < (float) i + 1.0f;
                if (lit) drawGlow (g, p, r.getWidth() * 0.16f, C, 0.4f);
                g.setColour (card()); g.fillRoundedRectangle (juce::Rectangle<float> (r.getWidth() * 0.15f, r.getWidth() * 0.15f).withCentre (p), 3.0f);
                g.setColour (lit ? C.brighter (0.4f) : c); g.drawRoundedRectangle (juce::Rectangle<float> (r.getWidth() * 0.15f, r.getWidth() * 0.15f).withCentre (p), 3.0f, 1.6f);
            } } },
        { "9  patch cable", [&] (auto& g, auto r, auto c, double t) {
            const auto j1 = juce::Point<float> (r.getX() + r.getWidth() * 0.22f, r.getY() + r.getHeight() * 0.3f), j2 = juce::Point<float> (r.getRight() - r.getWidth() * 0.22f, r.getY() + r.getHeight() * 0.3f);
            const float sag = r.getHeight() * (0.45f + 0.08f * std::sin ((float) t * PI2 * 2.0f) * (t > 0 ? 1.0f : 0.0f));
            juce::Path cab; cab.startNewSubPath (j1); cab.cubicTo (j1.x, j1.y + sag * 1.3f, j2.x, j2.y + sag * 1.3f, j2.x, j2.y);
            g.setColour (C.interpolatedWith (c, 0.4f)); g.strokePath (cab, strk (r.getWidth() * 0.05f));
            for (auto p : { j1, j2 }) { g.setColour (card()); g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.18f, r.getWidth() * 0.18f).withCentre (p)); g.setColour (c); g.drawEllipse (juce::Rectangle<float> (r.getWidth() * 0.18f, r.getWidth() * 0.18f).withCentre (p), 1.8f); g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.06f, r.getWidth() * 0.06f).withCentre (p)); } } },
        { "10  faders joined by a curve", [&] (auto& g, auto r, auto c, double t) {
            faders (g, r, c, t, 3, false, false);
            const float rest[] { 0.3f, 0.65f, 0.45f }, moved[] { 0.7f, 0.25f, 0.6f };
            juce::Path p;
            for (int i = 0; i < 3; ++i)
            {
                const float wob = t > 0 ? 0.06f * std::sin ((float) t * PI2 * 2.0f + (float) i * 1.7f) : 0.0f;
                const float pos = rest[i] + (moved[i] - rest[i]) * (float) ease (t * 3.0) + wob * (float) ease (t * 3.0);
                const juce::Point<float> q (r.getX() + r.getWidth() * (0.25f + 0.25f * (float) i), r.getY() + r.getHeight() * (0.14f + 0.72f * pos));
                if (i == 0) p.startNewSubPath (q.x - r.getWidth() * 0.18f, q.y); p.lineTo (q);
                if (i == 2) p.lineTo (q.x + r.getWidth() * 0.18f, q.y);
            }
            juce::Path sm = p.createPathWithRoundedCorners (r.getWidth() * 0.2f);
            g.setColour (C.interpolatedWith (c, 0.3f).withAlpha (0.8f)); g.strokePath (sm, strk (1.6f)); } },
    };

    // ---------------- INSTRUMENT: a tool and an ADSR in one ----------------
    // a spanner along +x: rounded handle from x0 to the head at (hx, y), its jaw opening to the right
    auto spanner = [&] (float x0, float hx, float y, float hh, float R, float jw)
    {
        juce::Path p;
        const float sL = std::sqrt (juce::jmax (0.0f, R * R - hh * hh)), sJ = std::sqrt (juce::jmax (0.0f, R * R - jw * jw));
        const float aL = -std::atan2 (sL, hh), aJ = std::atan2 (sJ, jw);
        p.startNewSubPath (x0, y - hh);
        p.lineTo (hx - sL, y - hh);
        p.addCentredArc (hx, y, R, R, 0.0f, aL, aJ, false);
        p.lineTo (hx + R * 0.05f, y - jw);
        p.quadraticTo (hx - R * 0.12f, y, hx + R * 0.05f, y + jw);
        p.lineTo (hx + sJ, y + jw);
        p.addCentredArc (hx, y, R, R, 0.0f, PI - aJ, PI - aL, false);
        p.lineTo (x0, y + hh);
        p.addCentredArc (x0, y, hh, hh, 0.0f, PI, PI2, false);
        p.closeSubPath();
        return p;
    };
    auto adsr = [&] (float x0, float x1, float yTop, float yBot, float sus = 0.5f)
    {
        juce::Path p; const float w = x1 - x0, h = yBot - yTop;
        p.startNewSubPath (x0, yBot);
        p.lineTo (x0 + w * 0.16f, yTop);
        p.quadraticTo (x0 + w * 0.24f, yTop + h * (1.0f - sus) * 0.95f, x0 + w * 0.4f, yTop + h * (1.0f - sus));
        p.lineTo (x0 + w * 0.7f, yTop + h * (1.0f - sus));
        p.quadraticTo (x0 + w * 0.78f, yBot - h * 0.05f, x1, yBot);
        return p;
    };
    auto rotated = [&] (juce::Path p, juce::Rectangle<float> r, float ang) { p.applyTransform (juce::AffineTransform::rotation (ang, r.getCentreX(), r.getCentreY())); return p; };
    std::vector<std::pair<juce::String, IconFn>> misc {
        { "1  spanner, ADSR inside the handle", [&] (auto& g, auto r, auto c, double) {
            const float s = r.getWidth(), y = r.getCentreY(), hh = s * 0.15f;
            auto w = rotated (spanner (r.getX() + s * 0.12f, r.getRight() - s * 0.2f, y, hh, s * 0.2f, s * 0.07f), r, -PI * 0.25f);
            g.setColour (c); g.strokePath (w, strk (s * 0.035f));
            auto e = rotated (adsr (r.getX() + s * 0.1f, r.getRight() - s * 0.44f, y - hh * 0.55f, y + hh * 0.55f), r, -PI * 0.25f);
            g.setColour (C.interpolatedWith (c, 0.35f)); g.strokePath (e, strk (s * 0.03f)); } },
        { "2  level spanner, ADSR in a filled body", [&] (auto& g, auto r, auto c, double) {
            const float s = r.getWidth(), y = r.getCentreY(), hh = s * 0.17f;
            auto w = spanner (r.getX() + s * 0.12f, r.getRight() - s * 0.2f, y, hh, s * 0.19f, s * 0.07f);
            g.setColour (c.withAlpha (0.14f)); g.fillPath (w);
            g.setColour (c); g.strokePath (w, strk (s * 0.03f));
            g.setColour (C.interpolatedWith (c, 0.3f)); g.strokePath (adsr (r.getX() + s * 0.08f, r.getRight() - s * 0.42f, y - hh * 0.6f, y + hh * 0.6f), strk (s * 0.032f)); } },
        { "3  solid spanner, ADSR cut out", [&] (auto& g, auto r, auto c, double) {
            const float s = r.getWidth(), y = r.getCentreY(), hh = s * 0.17f;
            auto w = rotated (spanner (r.getX() + s * 0.1f, r.getRight() - s * 0.2f, y, hh, s * 0.2f, s * 0.07f), r, -PI * 0.25f);
            g.setColour (c); g.fillPath (w);
            g.setColour (page().withAlpha (0.92f)); g.strokePath (rotated (adsr (r.getX() + s * 0.08f, r.getRight() - s * 0.44f, y - hh * 0.55f, y + hh * 0.55f), r, -PI * 0.25f), strk (s * 0.04f)); } },
        { "4  ADSR whose release ends in a jaw", [&] (auto& g, auto r, auto c, double) {
            const float s = r.getWidth(), y0 = r.getY() + s * 0.2f, y1 = r.getBottom() - s * 0.28f;
            juce::Path e; e.startNewSubPath (r.getX() + s * 0.05f, y1); e.lineTo (r.getX() + s * 0.18f, y0); e.quadraticTo (r.getX() + s * 0.24f, y0 + (y1 - y0) * 0.45f, r.getX() + s * 0.34f, y0 + (y1 - y0) * 0.45f);
            e.lineTo (r.getX() + s * 0.52f, y0 + (y1 - y0) * 0.45f); e.lineTo (r.getX() + s * 0.68f, y1 - s * 0.02f);
            g.setColour (c); g.strokePath (e, strk (s * 0.045f));
            const auto hc = juce::Point<float> (r.getX() + s * 0.78f, y1 + s * 0.05f);
            juce::Path jaw = spanner (hc.x - s * 0.05f, hc.x, hc.y, s * 0.04f, s * 0.13f, s * 0.05f);
            jaw.applyTransform (juce::AffineTransform::rotation (PI * 0.22f, hc.x, hc.y));
            g.strokePath (jaw, strk (s * 0.035f)); } },
        { "5  ring end holding a tiny ADSR", [&] (auto& g, auto r, auto c, double) {
            const float s = r.getWidth(), y = r.getCentreY();
            juce::Path w = spanner (r.getX() + s * 0.36f, r.getRight() - s * 0.18f, y, s * 0.07f, s * 0.15f, s * 0.06f);
            const auto rc = juce::Point<float> (r.getX() + s * 0.24f, y);
            w.addEllipse (juce::Rectangle<float> (s * 0.4f, s * 0.4f).withCentre (rc));
            w = rotated (w, r, -PI * 0.2f);
            g.setColour (c); g.strokePath (w, strk (s * 0.032f));
            auto e = adsr (rc.x - s * 0.13f, rc.x + s * 0.13f, rc.y - s * 0.09f, rc.y + s * 0.08f);
            e = rotated (e, r, -PI * 0.2f);
            g.setColour (C.interpolatedWith (c, 0.3f)); g.strokePath (e, strk (s * 0.03f)); } },
        { "6  adjustable wrench, ADSR grip", [&] (auto& g, auto r, auto c, double) {
            const float s = r.getWidth(), y = r.getCentreY(), hh = s * 0.13f;
            auto w = spanner (r.getX() + s * 0.1f, r.getRight() - s * 0.22f, y, hh, s * 0.21f, s * 0.08f);
            w = rotated (w, r, -PI * 0.2f);
            g.setColour (c); g.strokePath (w, strk (s * 0.03f));
            for (int i = 0; i < 3; ++i) { juce::Path l; const float x = r.getRight() - s * (0.32f - 0.05f * (float) i); l.startNewSubPath (x, y - s * 0.13f); l.lineTo (x, y - s * 0.05f); l = rotated (l, r, -PI * 0.2f); g.setColour (c.withAlpha (0.6f)); g.strokePath (l, strk (1.2f)); }
            g.setColour (C.interpolatedWith (c, 0.3f)); g.strokePath (rotated (adsr (r.getX() + s * 0.08f, r.getX() + s * 0.5f, y - hh * 0.55f, y + hh * 0.55f, 0.4f), r, -PI * 0.2f), strk (s * 0.028f)); } },
        { "7  the handle's edge is the ADSR", [&] (auto& g, auto r, auto c, double) {
            const float s = r.getWidth(), y = r.getCentreY() + s * 0.05f, hx = r.getRight() - s * 0.2f, R = s * 0.19f;
            juce::Path p; const float x0 = r.getX() + s * 0.08f, x1 = hx - R * 0.9f;
            p.startNewSubPath (x0, y + s * 0.06f);
            p.lineTo (x0 + (x1 - x0) * 0.16f, y - s * 0.26f);
            p.quadraticTo (x0 + (x1 - x0) * 0.26f, y - s * 0.1f, x0 + (x1 - x0) * 0.42f, y - s * 0.1f);
            p.lineTo (x0 + (x1 - x0) * 0.72f, y - s * 0.1f);
            p.quadraticTo (x0 + (x1 - x0) * 0.84f, y - s * 0.06f, x1, y - s * 0.06f);
            p.lineTo (x1, y + s * 0.06f); p.closeSubPath();
            g.setColour (C.interpolatedWith (c, 0.25f).withAlpha (0.18f)); g.fillPath (p);
            g.setColour (C.interpolatedWith (c, 0.25f)); g.strokePath (p, strk (s * 0.03f));
            g.setColour (c); g.strokePath (spanner (x1 - 1, hx, y, s * 0.06f, R, s * 0.07f), strk (s * 0.032f)); } },
        { "8  double-ended, ADSR between", [&] (auto& g, auto r, auto c, double) {
            const float s = r.getWidth(), y = r.getCentreY(), hh = s * 0.12f;
            auto w = spanner (r.getCentreX(), r.getRight() - s * 0.17f, y, hh, s * 0.16f, s * 0.06f);
            auto w2 = spanner (r.getCentreX(), r.getRight() - s * 0.17f, y, hh, s * 0.16f, s * 0.06f); w2.applyTransform (juce::AffineTransform::rotation (PI, r.getCentreX(), y));
            w.addPath (w2); w = rotated (w, r, -PI * 0.22f);
            g.setColour (c); g.strokePath (w, strk (s * 0.03f));
            g.setColour (C.interpolatedWith (c, 0.3f)); g.strokePath (rotated (adsr (r.getX() + s * 0.3f, r.getRight() - s * 0.3f, y - hh * 0.6f, y + hh * 0.6f), r, -PI * 0.22f), strk (s * 0.028f)); } },
        { "9  ADSR held in the jaw", [&] (auto& g, auto r, auto c, double) {
            const float s = r.getWidth(), y = r.getCentreY();
            auto w = spanner (r.getX() + s * 0.06f, r.getX() + s * 0.48f, y, s * 0.07f, s * 0.24f, s * 0.13f);
            g.setColour (c); g.strokePath (w, strk (s * 0.032f));
            g.setColour (C.interpolatedWith (c, 0.3f)); g.strokePath (adsr (r.getX() + s * 0.5f, r.getRight() - s * 0.02f, y - s * 0.1f, y + s * 0.1f, 0.45f), strk (s * 0.035f)); } },
        { "10  key with ADSR teeth", [&] (auto& g, auto r, auto c, double) {
            const float s = r.getWidth(), y = r.getCentreY();
            const auto bow = juce::Point<float> (r.getX() + s * 0.22f, y);
            g.setColour (c); g.drawEllipse (juce::Rectangle<float> (s * 0.3f, s * 0.3f).withCentre (bow), s * 0.035f);
            g.drawEllipse (juce::Rectangle<float> (s * 0.1f, s * 0.1f).withCentre (bow), s * 0.025f);
            g.drawLine (bow.x + s * 0.15f, y, r.getRight() - s * 0.06f, y, s * 0.035f);
            g.setColour (C.interpolatedWith (c, 0.3f)); g.strokePath (adsr (r.getX() + s * 0.48f, r.getRight() - s * 0.06f, y + s * 0.03f, y + s * 0.2f, 0.5f), strk (s * 0.03f)); } },
    };
    // flip the ADSR teeth to hang down (option 10): draw it upside down
    {
        auto orig = misc[9].second;
        misc[9].second = [&, orig] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t)
        {
            const float s = r.getWidth(), y = r.getCentreY();
            const auto bow = juce::Point<float> (r.getX() + s * 0.22f, y);
            g.setColour (c); g.drawEllipse (juce::Rectangle<float> (s * 0.3f, s * 0.3f).withCentre (bow), s * 0.035f);
            g.drawEllipse (juce::Rectangle<float> (s * 0.1f, s * 0.1f).withCentre (bow), s * 0.025f);
            g.drawLine (bow.x + s * 0.15f, y, r.getRight() - s * 0.06f, y, s * 0.035f);
            auto e = adsr (r.getX() + s * 0.48f, r.getRight() - s * 0.06f, y - s * 0.2f, y, 0.5f);
            e.applyTransform (juce::AffineTransform::verticalFlip (y * 2.0f));   // the peaks hang below the shaft like teeth
            g.setColour (C.interpolatedWith (c, 0.3f)); g.strokePath (e, strk (s * 0.03f)); (void) t;
        };
    }

    // ---------------- sheet: each option at rest, hovered (halo, bigger, brighter, moving), and as a lit tab ----------------
    auto sheet = [&] (const juce::String& title, const juce::String& word, const std::vector<std::pair<juce::String, IconFn>>& icons, double hoverT, const juce::String& file)
    {
        const int rows = ((int) icons.size() + 4) / 5;
        const int W = 1440, H = 66 + rows * 312 + 10;
        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
        g.fillAll (page());
        g.setColour (text()); g.setFont (heading (24.0f)); g.drawText (title, 40, 20, 1360, 30, juce::Justification::left);
        for (size_t i = 0; i < icons.size(); ++i)
        {
            const int col = (int) i % 5, row = (int) i / 5;
            auto cell = juce::Rectangle<float> (40.0f + col * 276.0f, 66.0f + row * 312.0f, 256.0f, 292.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            auto rest = juce::Rectangle<float> (cell.getX() + 22, cell.getY() + 26, 90, 90), hov = rest.translated (122, 0);
            icons[i].second (g, rest.reduced (10), juce::Colours::white.withAlpha (0.8f), 0.0);
            drawGlow (g, hov.getCentre(), 62.0f, juce::Colours::white, 0.12f);
            icons[i].second (g, hov.reduced (4), juce::Colours::white, hoverT);
            g.setColour (dim()); g.setFont (mono (11.0f));
            g.drawText ("as it sits", rest.withY (rest.getBottom() + 2).withHeight (16).toNearestInt(), juce::Justification::centred);
            g.drawText ("hovered", hov.withY (hov.getBottom() + 2).withHeight (16).toNearestInt(), juce::Justification::centred);
            auto tab = juce::Rectangle<float> (cell.getX() + 22, cell.getY() + 150, 212, 50);
            g.setColour (field()); g.fillRoundedRectangle (tab, 10.0f);
            drawGlow (g, tab.getCentre(), 70.0f, C, 0.18f);
            icons[i].second (g, juce::Rectangle<float> (30, 30).withCentre ({ tab.getX() + 46, tab.getCentreY() }), C.brighter (0.2f), hoverT);
            g.setColour (C.brighter (0.25f)); g.setFont (body (17.0f, true)); g.drawText (word, (int) tab.getX() + 70, (int) tab.getY(), 140, (int) tab.getHeight(), juce::Justification::centredLeft);
            g.setColour (i == 0 && icons[i].first.startsWith ("your") ? C.brighter (0.3f) : text()); g.setFont (body (13.5f, true));
            g.drawFittedText (icons[i].first, cell.withTop (cell.getBottom() - 74).reduced (12, 8).toNearestInt(), juce::Justification::centred, 2);
        }
        save (im, dir.getChildFile (file));
    };
    sheet ("Stitch, round 2: hit + body with a hard seam (built on 1 and 6)", "Stitch", stitch, 0.0, "1 Stitch round 2.png");
    sheet ("Blend, round 2: hovered = the wave sweeps sine > square > saw (see the GIFs)", "Blend", blend, 0.55, "2 Blend round 2.png");
    sheet ("FX: your pick (three faders) + 10 more; hovered = the faders move", "FX", fx, 0.45, "3 FX round 2.png");
    sheet ("Instrument: a tool and an ADSR in one, 10 new designs", "Instrument", misc, 0.0, "4 Instrument round 2.png");

    // ---------------- preset arrows: built on 2 (thin arrows), 3 (double chevrons) and 10 (dots) ----------------
    auto chevron = [&] (juce::Graphics& g, float x, float y, float h, float d, float w) { juce::Path p; p.startNewSubPath (x - d * h * 0.35f, y - h * 0.7f); p.lineTo (x + d * h * 0.35f, y); p.lineTo (x - d * h * 0.35f, y + h * 0.7f); g.strokePath (p, strk (w)); };
    // style: which arrow; nudge: -1..1 the side being pressed; litSide: which side is hovered (0 none, -1 left, 1 right)
    auto arrows = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, int style, float nudgeL, float nudgeR, float hovL, float hovR)
    {
        const float h = r.getHeight() * 0.22f, y = r.getCentreY();
        for (int side = 0; side < 2; ++side)
        {
            const float d = side == 0 ? -1.0f : 1.0f, hv = side == 0 ? hovL : hovR, nd = side == 0 ? nudgeL : nudgeR;
            const float x = (side == 0 ? r.getX() + r.getWidth() * 0.1f : r.getRight() - r.getWidth() * 0.1f) + d * nd * h * 0.6f;
            if (hv > 0) drawGlow (g, { x, y }, h * 3.2f * (1.0f + 0.15f * hv), juce::Colours::white, 0.14f * hv);
            const juce::Colour cc = c.brighter (0.3f * hv);
            const float sz = 1.0f + 0.12f * hv;
            g.setColour (cc);
            switch (style)
            {
                case 0: for (int i = 0; i < 2; ++i) chevron (g, x + d * (float) i * h * 0.55f * sz, y, h * sz, d, 1.5f); break;                                   // double chevrons, thin
                case 1: g.setColour (cc.withAlpha (0.45f)); chevron (g, x, y, h * sz, d, 1.6f); g.setColour (cc); chevron (g, x + d * h * 0.55f * sz, y, h * sz, d, 1.6f); break;   // back one dimmer
                case 2: for (int i = 0; i < 2; ++i) chevron (g, x + d * (float) i * h * 0.34f * sz, y, h * 0.85f * sz, d, 1.4f); break;                           // tight pair
                case 3: g.drawArrow ({ x - d * h * 1.4f * sz, y, x + d * h * 0.8f * sz, y }, 1.4f, h * 0.8f, h * 0.7f); break;                               // long thin arrow
                case 4: { g.drawLine (x - d * h * 1.0f * sz, y, x + d * h * 0.6f * sz, y, 1.6f); chevron (g, x + d * h * 0.35f * sz, y, h * 0.8f * sz, d, 1.6f); } break;   // open-head thin arrow
                case 5: case 6: for (int i = 0; i < (style == 5 ? 1 : 2); ++i) chevron (g, x + d * (float) i * h * 0.5f * sz, y, h * 0.8f * sz, d, 1.3f); break;   // with dots (drawn by caller)
                case 7: { g.drawLine (x - d * h * 0.9f * sz, y, x + d * h * 0.5f * sz, y, 1.4f); for (int i = 0; i < 2; ++i) chevron (g, x + d * (h * 0.25f + (float) i * h * 0.45f) * sz, y, h * 0.7f * sz, d, 1.4f); } break;   // arrow with a double head
                case 8: for (int i = 0; i < 3; ++i) { g.setColour (cc.withAlpha (0.35f + 0.32f * (float) i)); chevron (g, x + d * (float) (i - 1) * h * 0.45f * sz, y, h * 0.8f * sz, d, 1.4f); } break;   // three fading
                default: for (int i = 0; i < 2; ++i) chevron (g, x + d * (float) i * h * 0.55f * sz, y, h * sz, d, 2.0f); break;                                 // double chevrons, bolder
            }
        }
    };
    auto dots = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float pos, int n = 5)
    {
        const float y = r.getBottom() - 6.0f, gap = 10.0f, x0 = r.getCentreX() - gap * (float) (n - 1) * 0.5f;
        g.setColour (c.withAlpha (0.28f));
        for (int i = 0; i < n; ++i) g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ x0 + gap * (float) i, y }));
        // the current one: a lit pill that glides, stretching a little while it moves
        const float frac = pos - std::floor (pos), stretch = 4.0f * std::sin (frac * juce::MathConstants<float>::pi);
        const float cx = x0 + gap * pos;
        drawGlow (g, { cx, y }, 12.0f, C, 0.3f);
        g.setColour (C.brighter (0.5f)); g.fillRoundedRectangle (juce::Rectangle<float> (7.0f + stretch, 5.0f).withCentre ({ cx, y }), 2.5f);
    };
    const char* presetNames[] { "Init", "808 Slides", "Punch Kick", "Long Tail", "Grit" };
    auto presetName = [&] (juce::Graphics& g, juce::Rectangle<float> r, float pos, juce::Colour c, float size)
    {
        // the names slide: the current one leaves the way the arrow points, the next one comes in
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (r.reduced (r.getWidth() * 0.2f, 0).toNearestInt());
        const float slot = r.getWidth() * 0.5f;
        for (int i = 0; i < 5; ++i)
        {
            const float off = ((float) i - pos) * slot;
            if (std::abs (off) > slot * 1.2f) continue;
            g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, 1.0f - std::abs (off) / slot)));
            g.setFont (body (size, true)); g.drawText (presetNames[i], r.translated (off, -4.0f).toNearestInt(), juce::Justification::centred);
        }
    };
    {
        const int W = 1440, H = 66 + 2 * 196 + 10;
        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
        g.fillAll (page());
        g.setColour (text()); g.setFont (heading (24.0f)); g.drawText ("Preset arrows, round 2: built on 2 (thin arrows), 3 (double chevrons) and 10 (dots)", 40, 20, 1360, 30, juce::Justification::left);
        const char* names[] { "1  double chevrons, thin", "2  back chevron dimmer", "3  tight pair", "4  long thin arrow", "5  thin arrow, open head",
                              "6  single chevron + dots", "7  double chevron + dots", "8  arrow, double head", "9  three, fading", "10  double chevrons, bolder" };
        for (int i = 0; i < 10; ++i)
        {
            const int col = i % 5, row = i / 5;
            auto cell = juce::Rectangle<float> (40.0f + col * 276.0f, 66.0f + row * 196.0f, 256.0f, 180.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            auto bar = juce::Rectangle<float> (cell.getX() + 18, cell.getY() + 22, 220, 60);
            arrows (g, bar, juce::Colours::white.withAlpha (0.7f), i, 0, 0, 0, 0);
            g.setColour (juce::Colours::white.withAlpha (0.9f)); g.setFont (body (16.0f)); g.drawText ("Init", bar.translated (0, i == 5 || i == 6 ? -4.0f : 0.0f).toNearestInt(), juce::Justification::centred);
            if (i == 5 || i == 6) dots (g, bar, juce::Colours::white, 0.0f);
            auto bar2 = bar.translated (0, 62);
            arrows (g, bar2, juce::Colours::white.withAlpha (0.85f), i, 0, 0, 0, 1.0f);
            g.setColour (juce::Colours::white); g.setFont (body (17.0f, true)); g.drawText ("808 Slides", bar2.translated (0, i == 5 || i == 6 ? -4.0f : 0.0f).toNearestInt(), juce::Justification::centred);
            if (i == 5 || i == 6) dots (g, bar2, juce::Colours::white, 1.0f);
            if (i != 5 && i != 6) g.setColour (dim()); else g.setColour (juce::Colours::transparentBlack);
            g.setFont (mono (10.5f)); g.drawText ("right arrow hovered", bar2.withY (bar2.getBottom() - 4).withHeight (14).toNearestInt(), juce::Justification::centred);
            g.setColour (text()); g.setFont (body (13.0f, true)); g.drawText (names[i], cell.withTop (cell.getBottom() - 30).toNearestInt(), juce::Justification::centred);
        }
        save (im, dir.getChildFile ("5 Preset arrows round 2.png"));
    }

    // ---------------- GIFs ----------------
    auto frames = [&] (const juce::String& name, int n, int w, int h, std::function<void (juce::Graphics&, double)> draw)
    {
        auto fdir = dir.getChildFile (name); fdir.deleteRecursively(); fdir.createDirectory();
        const float kk = 1.5f;
        for (int fr = 0; fr < n; ++fr)
        {
            juce::Image im (juce::Image::ARGB, (int) (w * kk), (int) (h * kk), true);
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (kk));
            g.fillAll (page());
            draw (g, fr / 30.0);
            save (im, fdir.getChildFile ("f_" + juce::String (fr).paddedLeft ('0', 4) + ".png"));
        }
    };
    // preset dots (#10 from round 1 and the new double-chevron + dots): hover, click right twice, click left once
    frames ("presetgif", 210, 760, 300, [&] (juce::Graphics& g, double t)
    {
        // timeline (s): hover right 0.4, click 0.9, click 1.9, move to left 2.6, click left 3.2, leave 4.6, back to start 5.2..7
        auto step = [&] (double at) { return (float) ease ((t - at) / 0.32); };
        float pos = step (0.9) + step (1.9) - step (3.2) - step (5.6);
        const float hovR = (float) (ease ((t - 0.4) / 0.2) * (1.0 - ease ((t - 2.5) / 0.2)));
        const float hovL = (float) (ease ((t - 2.6) / 0.2) * (1.0 - ease ((t - 4.4) / 0.2)));
        auto press = [&] (double at) { const double u = (t - at) / 0.18; return u < 0 || u > 1 ? 0.0f : (float) std::sin (u * juce::MathConstants<double>::pi); };
        const float nR = press (0.9) + press (1.9), nL = press (3.2) + press (5.6);
        for (int v = 0; v < 2; ++v)
        {
            auto cell = juce::Rectangle<float> (20.0f + v * 370.0f, 20.0f, 350.0f, 260.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            auto bar = juce::Rectangle<float> (cell.getX() + 25, cell.getY() + 70, 300, 74);
            g.setColour (field()); g.fillRoundedRectangle (bar, 12.0f);
            arrows (g, bar, juce::Colours::white.withAlpha (0.75f), v == 0 ? 5 : 6, nL, nR, hovL, hovR);
            presetName (g, bar, pos, juce::Colours::white, 18.0f);
            dots (g, bar, juce::Colours::white, pos);
            // the pointer: where the mouse is
            const float mx = hovR > hovL ? bar.getRight() - bar.getWidth() * 0.1f + 6 : (hovL > 0 ? bar.getX() + bar.getWidth() * 0.1f + 6 : bar.getCentreX()), my = bar.getCentreY() + 10;
            if (hovR > 0.05f || hovL > 0.05f)
            {
                juce::Path ptr; ptr.startNewSubPath (mx, my); ptr.lineTo (mx, my + 16); ptr.lineTo (mx + 4.5f, my + 12); ptr.lineTo (mx + 11, my + 12); ptr.closeSubPath();
                g.setColour (juce::Colours::white.withAlpha (0.9f)); g.fillPath (ptr); g.setColour (juce::Colours::black.withAlpha (0.6f)); g.strokePath (ptr, juce::PathStrokeType (1.0f));
            }
            g.setColour (text()); g.setFont (body (14.0f, true));
            g.drawText (v == 0 ? "round 1 #10: dots + thin chevrons" : "new #7: double chevrons + dots", cell.withTop (cell.getBottom() - 40).toNearestInt(), juce::Justification::centred);
        }
    });
    // Blend: all ten at rest for a moment, then morphing (as when hovered or open)
    frames ("blendgif", 150, 1440, 330, [&] (juce::Graphics& g, double t)
    {
        const double m = t < 0.6 ? 0.0 : (t - 0.6) / 4.4;   // one full sine > square > saw > sine sweep over 4.4 s
        for (int i = 0; i < 10; ++i)
        {
            const int col = i % 5, row = i / 5;
            auto cell = juce::Rectangle<float> (20.0f + col * 284.0f, 12.0f + row * 158.0f, 270.0f, 148.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 14.0f);
            const float hov = (float) ease ((t - 0.4) / 0.25);
            drawGlow (g, cell.getCentre().translated (0, -12), 70.0f, juce::Colours::white, 0.1f * hov);
            blend[(size_t) i].second (g, juce::Rectangle<float> (96, 86).withCentre (cell.getCentre().translated (0, -14)), juce::Colours::white.withAlpha (0.8f + 0.2f * hov), m);
            g.setColour (text()); g.setFont (body (12.5f, true)); g.drawText (blend[(size_t) i].first, cell.withTop (cell.getBottom() - 30).toNearestInt(), juce::Justification::centred);
        }
    });
    // Blend tab: hover (starts morphing), click (lit, keeps morphing), with options 1, 2, 3, 7
    frames ("blendtabgif", 180, 1080, 170, [&] (juce::Graphics& g, double t)
    {
        const float hov = (float) (ease ((t - 0.5) / 0.25));
        const float lit = (float) ease ((t - 2.0) / 0.2);
        const double m = t < 0.5 ? 0.0 : (t - 0.5) / 4.0;
        const int picks[] { 0, 1, 2, 6 };
        for (int v = 0; v < 4; ++v)
        {
            auto cell = juce::Rectangle<float> (20.0f + v * 262.0f, 16.0f, 248.0f, 138.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 14.0f);
            auto tab = juce::Rectangle<float> (180, 54).withCentre (cell.getCentre().translated (0, -12));
            g.setColour (field()); g.fillRoundedRectangle (tab, 11.0f);
            if (hov > 0) drawGlow (g, tab.getCentre(), 80.0f * (1.0f + 0.12f * hov), lit > 0 ? C : juce::Colours::white, 0.1f * hov + 0.12f * lit);
            const auto col = juce::Colours::white.withAlpha (0.7f + 0.3f * hov).interpolatedWith (C.brighter (0.25f), lit);
            const float sz = 34.0f * (1.0f + 0.1f * hov);
            blend[(size_t) picks[v]].second (g, juce::Rectangle<float> (sz, sz).withCentre ({ tab.getX() + 44, tab.getCentreY() }), col, m);
            g.setColour (col); g.setFont (body (18.0f * (1.0f + 0.05f * hov), true)); g.drawText ("Blend", (int) tab.getX() + 70, (int) tab.getY(), 100, (int) tab.getHeight(), juce::Justification::centredLeft);
            g.setColour (dim()); g.setFont (body (12.0f, true)); g.drawText (blend[(size_t) picks[v]].first, cell.withTop (cell.getBottom() - 30).toNearestInt(), juce::Justification::centred);
        }
        g.setColour (dim()); g.setFont (mono (11.0f));
        g.drawText (t < 0.5 ? "as it sits" : t < 2.0 ? "hovered: morphing" : "clicked: open, lit, still morphing", 20, 0, 400, 16, juce::Justification::left);
    });
    // FX: hover on, faders move, hover off
    frames ("fxgif", 150, 1440, 330, [&] (juce::Graphics& g, double t)
    {
        const double hv = ease ((t - 0.4) / 0.25) * (1.0 - ease ((t - 4.2) / 0.3));
        const double ph = t < 0.4 ? 0.0 : (t > 4.2 ? juce::jmax (0.0, 3.8 / 6.0 * (1.0 - (t - 4.2) / 0.3)) : (t - 0.4) / 6.0);
        for (int i = 0; i < 10; ++i)
        {
            const int col = i % 5, row = i / 5;
            const auto& item = fx[(size_t) i];
            auto cell = juce::Rectangle<float> (20.0f + col * 284.0f, 12.0f + row * 158.0f, 270.0f, 148.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 14.0f);
            drawGlow (g, cell.getCentre().translated (0, -12), 70.0f * (float) (1.0 + 0.12 * hv), juce::Colours::white, 0.1f * (float) hv);
            const float sz = 86.0f * (float) (1.0 + 0.08 * hv);
            item.second (g, juce::Rectangle<float> (sz, sz).withCentre (cell.getCentre().translated (0, -14)), juce::Colours::white.withAlpha ((float) (0.8 + 0.2 * hv)), ph);
            g.setColour (i == 0 ? C.brighter (0.3f) : text()); g.setFont (body (12.5f, true)); g.drawText (item.first, cell.withTop (cell.getBottom() - 30).toNearestInt(), juce::Justification::centred);
        }
    });
    std::cout << "round 3 -> " << dir.getFullPathName() << std::endl;
    return 0;
}

// ---- Icon round 4: stitch seam GIFs + abstract stitch, blend scan/merge, FX rack/fader family, ADSR plain + abstract, preset dots ----
static float weirdShape (float u, float m)   // m 0..5: sine, square, saw, folded, butchered (harmonics + steps), back to sine
{
    const float PI2 = juce::MathConstants<float>::twoPi;
    auto sh = [&] (int k) -> float
    {
        const float s = std::sin (u * PI2);
        switch (((k % 5) + 5) % 5)
        {
            case 0: return s;
            case 1: return std::tanh (s * 7.0f) * 0.82f;
            case 2: { float f = u + 0.5f; f -= std::floor (f); return (2.0f * f - 1.0f) * 0.92f; }
            case 3: return std::sin (2.6f * std::sin (u * PI2)) * 0.95f;                                    // wavefolded
            default: { const float v = 0.6f * s + 0.35f * std::sin (u * PI2 * 5.0f) * (s > 0 ? 1.0f : -0.4f); return std::round (v * 4.0f) / 4.0f; }   // butchered
        }
    };
    m = std::fmod (m, 5.0f); if (m < 0) m += 5.0f;
    const int k = (int) std::floor (m); float f = m - (float) k; f = f * f * (3.0f - 2.0f * f);
    return sh (k) * (1.0f - f) + sh (k + 1) * f;
}
static juce::Path fnPath (float x0, float x1, float y, float amp, std::function<float (float)> fn, int n = 160)
{
    juce::Path p;
    for (int i = 0; i <= n; ++i) { const float u = (float) i / (float) n; const juce::Point<float> pt (x0 + (x1 - x0) * u, y - fn (u) * amp); if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt); }
    return p;
}
static int iconExplore4 (const juce::String& outDir)
{
    using namespace ss::ui;
    juce::File dir (outDir); dir.createDirectory();
    setLook (4);
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    const auto A = lookColour (soundColours().a), B = lookColour (soundColours().b), C = lookColour (soundColours().c);
    const float k = 2.0f, PI = juce::MathConstants<float>::pi, PI2 = juce::MathConstants<float>::twoPi;
    auto save = [&] (const juce::Image& im, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat p; p.writeImageToStream (im, o); };
    auto ease = [] (double t) { t = juce::jlimit (0.0, 1.0, t); return t * t * (3.0 - 2.0 * t); };
    auto tA = [&] (juce::Colour c) { return c.interpolatedWith (A, 0.45f); };
    auto tB = [&] (juce::Colour c) { return c.interpolatedWith (B, 0.45f); };

    // ================= STITCH =================
    // the hit, as a kick's first spiky cycles that end at the seam (the seam can move: the hit stretches with it)
    auto hitP = [&] (juce::Rectangle<float> r, float x0, float x1, float wiggle)
    {
        juce::Path p; const float y = r.getCentreY(), H = r.getHeight();
        p.startNewSubPath (x0, y);
        const int n = 9;
        for (int i = 1; i <= n; ++i)
        {
            const float t = (float) i / n, amp = H * (0.44f * (1.0f - t) + 0.1f * t) * (1.0f + 0.08f * std::sin (wiggle + (float) i * 1.3f));
            p.lineTo (x0 + (x1 - x0) * (t - 0.5f / n), y + (i % 2 ? -amp : amp));
        }
        p.lineTo (x1, y);
        return p;
    };
    // the seam slides: rest at 0.44, hovered it sweeps left and right; the body scrolls a little
    auto seamDrawn = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t, bool dashed)
    {
        const double hv = ease (t / 0.3);
        const float sx = 0.44f + (float) (hv * 0.13 * std::sin ((t - 0.3) * PI2 / 2.4 * (t > 0.3 ? 1.0 : 0.0)));
        const float x = r.getX() + r.getWidth() * sx, w = r.getWidth() * 0.045f;
        const float ph = (float) (t * 2.0);
        g.setColour ((dashed ? A.interpolatedWith (c, 0.25f) : tA (c))); g.strokePath (hitP (r, r.getX(), x, ph * 3.0f), strk (w));
        g.setColour ((dashed ? B.interpolatedWith (c, 0.25f) : tB (c)));
        g.strokePath (waveP (x, r.getRight(), r.getCentreY(), r.getHeight() * (0.3f + 0.03f * std::sin (ph)), 1.5f * (1.0f - sx) / 0.56f, 0.3f, -ph * 1.5f * (float) hv), strk (w));
        if (dashed)
        {
            juce::Path l; l.startNewSubPath (x, r.getY()); l.lineTo (x, r.getBottom());
            juce::Path d; const float dash[] { 3.0f, 3.0f }; juce::PathStrokeType (1.6f).createDashedStroke (d, l, dash, 2);
            g.setColour (c); g.fillPath (d);
        }
        else { g.setColour (c); g.drawLine (x, r.getY() + r.getHeight() * 0.04f, x, r.getBottom() - r.getHeight() * 0.04f, r.getWidth() * 0.035f); }
    };
    // abstract stitch: two different things joined at a point / seam
    std::vector<std::pair<juce::String, IconFn>> stitchAbs {
        { "1  spike + rounded body", [&] (auto& g, auto r, auto c, double) {
            const float x = r.getX() + r.getWidth() * 0.42f, y = r.getCentreY();
            juce::Path s; s.addTriangle (r.getX() + r.getWidth() * 0.08f, y, x, r.getY() + r.getHeight() * 0.1f, x, r.getBottom() - r.getHeight() * 0.1f);
            g.setColour (tA (c)); g.fillPath (s);
            g.setColour (tB (c)); g.fillRoundedRectangle (juce::Rectangle<float> (x + 3, r.getY() + r.getHeight() * 0.28f, r.getRight() - x - r.getWidth() * 0.06f, r.getHeight() * 0.44f), r.getHeight() * 0.22f);
            g.setColour (c); g.drawLine (x + 1.5f, r.getY() + 2, x + 1.5f, r.getBottom() - 2, 1.6f); } },
        { "2  two halves, cross-stitched", [&] (auto& g, auto r, auto c, double) {
            const auto b = r.reduced (r.getWidth() * 0.1f); const float x = b.getCentreX();
            g.setColour (tA (c).withAlpha (0.85f)); g.fillRoundedRectangle (b.withRight (x - 3), 5.0f);
            g.setColour (tB (c).withAlpha (0.85f)); g.fillRoundedRectangle (b.withLeft (x + 3), 5.0f);
            g.setColour (c);
            for (int i = 0; i < 3; ++i) { const float y = b.getY() + b.getHeight() * (0.22f + 0.28f * (float) i), s = b.getWidth() * 0.09f; g.drawLine (x - s, y - s * 0.6f, x + s, y + s * 0.6f, 1.6f); g.drawLine (x - s, y + s * 0.6f, x + s, y - s * 0.6f, 1.6f); } } },
        { "3  thread weaving two shapes", [&] (auto& g, auto r, auto c, double) {
            const auto a = juce::Rectangle<float> (r.getWidth() * 0.36f, r.getWidth() * 0.36f).withCentre ({ r.getX() + r.getWidth() * 0.3f, r.getCentreY() });
            const auto b = a.withCentre ({ r.getRight() - r.getWidth() * 0.3f, r.getCentreY() });
            g.setColour (tA (c)); g.drawEllipse (a, r.getWidth() * 0.04f);
            g.setColour (tB (c)); g.drawRoundedRectangle (b, 5.0f, r.getWidth() * 0.04f);
            juce::Path th; th.startNewSubPath (r.getX(), r.getCentreY());
            th.cubicTo (r.getX() + r.getWidth() * 0.3f, r.getY(), r.getCentreX(), r.getBottom(), r.getRight(), r.getCentreY() - r.getHeight() * 0.1f);
            juce::Path d; const float dash[] { 4.0f, 3.0f }; strk (1.8f).createDashedStroke (d, th, dash, 2); g.setColour (c); g.fillPath (d); } },
        { "4  sharp into smooth (one shape)", [&] (auto& g, auto r, auto c, double) {
            const float y = r.getCentreY(), x = r.getX() + r.getWidth() * 0.4f;
            juce::Path p; p.startNewSubPath (r.getX() + r.getWidth() * 0.06f, y);
            p.lineTo (r.getX() + r.getWidth() * 0.16f, r.getY() + r.getHeight() * 0.1f); p.lineTo (r.getX() + r.getWidth() * 0.24f, y + r.getHeight() * 0.25f);
            p.lineTo (r.getX() + r.getWidth() * 0.32f, r.getY() + r.getHeight() * 0.25f); p.lineTo (x, y);
            p.cubicTo (x + r.getWidth() * 0.15f, r.getBottom() + r.getHeight() * 0.1f, r.getRight() - r.getWidth() * 0.15f, r.getBottom(), r.getRight() - r.getWidth() * 0.06f, y);
            juce::ColourGradient gr (tA (c), x - 3, 0, tB (c), x + 3, 0, false); g.setGradientFill (gr); g.strokePath (p, strk (r.getWidth() * 0.05f));
            g.setColour (c); g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.08f, r.getWidth() * 0.08f).withCentre ({ x, y })); } },
        { "5  splice mark", [&] (auto& g, auto r, auto c, double) {
            const float y1 = r.getCentreY() - r.getHeight() * 0.14f, y2 = r.getCentreY() + r.getHeight() * 0.14f, x = r.getCentreX();
            g.setColour (tA (c)); g.drawLine (r.getX() + r.getWidth() * 0.08f, y1, x - 4, y1, r.getWidth() * 0.05f);
            g.setColour (tB (c)); g.drawLine (x + 4, y2, r.getRight() - r.getWidth() * 0.08f, y2, r.getWidth() * 0.05f);
            g.setColour (c); g.drawLine (x - 4, y1, x + 4, y2, r.getWidth() * 0.035f); } },
        { "6  dot + ring, stitched", [&] (auto& g, auto r, auto c, double) {
            const float y = r.getCentreY(), d = r.getWidth() * 0.32f;
            g.setColour (tA (c)); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre ({ r.getX() + r.getWidth() * 0.28f, y }));
            g.setColour (tB (c)); g.drawEllipse (juce::Rectangle<float> (d, d).withCentre ({ r.getRight() - r.getWidth() * 0.28f, y }), r.getWidth() * 0.045f);
            g.setColour (c); for (int i = 0; i < 3; ++i) { const float yy = y + r.getHeight() * 0.12f * (float) (i - 1); g.drawLine (r.getCentreX() - 5, yy, r.getCentreX() + 5, yy, 1.6f); } } },
        { "7  bar code hit, smooth tail", [&] (auto& g, auto r, auto c, double) {
            const float x = r.getX() + r.getWidth() * 0.46f, y = r.getCentreY();
            g.setColour (tA (c));
            for (int i = 0; i < 6; ++i) g.fillRect (juce::Rectangle<float> (r.getWidth() * (i % 2 ? 0.025f : 0.045f), r.getHeight() * 0.7f).withCentre ({ r.getX() + r.getWidth() * (0.1f + 0.06f * (float) i), y }));
            juce::Path tail; tail.startNewSubPath (x, r.getY() + r.getHeight() * 0.15f); tail.quadraticTo (x + r.getWidth() * 0.1f, y + r.getHeight() * 0.3f, r.getRight() - r.getWidth() * 0.04f, y + r.getHeight() * 0.3f);
            tail.lineTo (r.getRight() - r.getWidth() * 0.04f, r.getBottom() - r.getHeight() * 0.15f); tail.lineTo (x, r.getBottom() - r.getHeight() * 0.15f); tail.closeSubPath();
            g.setColour (tB (c).withAlpha (0.8f)); g.fillPath (tail);
            g.setColour (c); g.drawLine (x, r.getY() + 2, x, r.getBottom() - 2, 1.6f); } },
        { "8  two arrows meeting", [&] (auto& g, auto r, auto c, double) {
            const float y = r.getCentreY(), x = r.getCentreX();
            g.setColour (tA (c)); g.drawArrow ({ r.getX() + r.getWidth() * 0.06f, y, x - 4, y }, r.getWidth() * 0.05f, r.getWidth() * 0.2f, r.getWidth() * 0.16f);
            g.setColour (tB (c)); g.drawArrow ({ r.getRight() - r.getWidth() * 0.06f, y, x + 4, y }, r.getWidth() * 0.05f, r.getWidth() * 0.2f, r.getWidth() * 0.16f);
            g.setColour (c); g.drawLine (x, r.getY() + r.getHeight() * 0.12f, x, r.getBottom() - r.getHeight() * 0.12f, 1.6f); } },
        { "9  S: spike top, curve bottom", [&] (auto& g, auto r, auto c, double) {
            const auto b = r.reduced (r.getWidth() * 0.24f, r.getHeight() * 0.08f);
            juce::Path top; top.startNewSubPath (b.getRight(), b.getY() + b.getHeight() * 0.1f); top.lineTo (b.getX() + b.getWidth() * 0.3f, b.getY()); top.lineTo (b.getX(), b.getY() + b.getHeight() * 0.22f); top.lineTo (b.getCentreX(), b.getCentreY());
            g.setColour (tA (c)); g.strokePath (top, strk (r.getWidth() * 0.06f));
            juce::Path bot; bot.startNewSubPath (b.getCentreX(), b.getCentreY()); bot.cubicTo (b.getRight() + b.getWidth() * 0.15f, b.getCentreY() + b.getHeight() * 0.1f, b.getRight(), b.getBottom(), b.getX(), b.getBottom() - b.getHeight() * 0.08f);
            g.setColour (tB (c)); g.strokePath (bot, strk (r.getWidth() * 0.06f));
            g.setColour (c); g.drawLine (b.getCentreX() - b.getWidth() * 0.5f, b.getCentreY(), b.getCentreX() + b.getWidth() * 0.5f, b.getCentreY(), 1.4f); } },
        { "10  zip: teeth into a wave", [&] (auto& g, auto r, auto c, double) {
            const float y = r.getCentreY(), x = r.getCentreX();
            g.setColour (tA (c));
            for (int i = 0; i < 5; ++i) { const float xx = r.getX() + r.getWidth() * (0.08f + 0.075f * (float) i); g.fillRoundedRectangle (juce::Rectangle<float> (r.getWidth() * 0.05f, r.getHeight() * 0.14f).withCentre ({ xx, y + (i % 2 ? 5.0f : -5.0f) }), 1.5f); }
            g.setColour (tB (c)); g.strokePath (waveP (x, r.getRight() - r.getWidth() * 0.04f, y, r.getHeight() * 0.28f, 1.0f, 0.2f), strk (r.getWidth() * 0.05f));
            g.setColour (c); g.drawLine (x - 2, r.getY() + r.getHeight() * 0.14f, x - 2, r.getBottom() - r.getHeight() * 0.14f, 1.6f); } },
    };

    // ================= BLEND: scanning (from 7) and two-into-one (from 10) =================
    auto frame3d = [&] (juce::Graphics& g, juce::Rectangle<float> r, int f, int nf, float dx, float dy, float m, juce::Colour col, float w)
    {
        const float o = (float) f;
        g.setColour (col);
        g.strokePath (fnPath (r.getX() + r.getWidth() * 0.02f + o * dx, r.getRight() - r.getWidth() * 0.26f + o * dx, r.getCentreY() + r.getHeight() * 0.16f - o * dy, r.getHeight() * 0.2f,
                              [m, f] (float u) { return weirdShape (u, m + (float) f * 1.0f); }), strk (w));
        (void) nf;
    };
    auto scanAt = [] (double t, int nf) { return (float) std::fmod (t * 2.2 * nf, (double) nf); };   // which frame the scan is on
    std::vector<std::pair<juce::String, IconFn>> blend {
        { "1  scan: lit frame walks back, shapes get weird", [&] (auto& g, auto r, auto c, double t) {
            const int nf = 5; const float s = t > 0 ? scanAt (t, nf) : 0.0f;
            for (int f = nf - 1; f >= 0; --f)
            {
                const float lit = juce::jmax (0.0f, 1.0f - std::abs ((float) f - s));
                frame3d (g, r, f, nf, r.getWidth() * 0.055f, r.getHeight() * 0.07f, 0.0f, c.withAlpha (0.18f + 0.82f * lit).interpolatedWith (C, 0.3f * lit), r.getWidth() * (0.022f + 0.02f * lit));
            } } },
        { "2  scan line rewriting one wave", [&] (auto& g, auto r, auto c, double t) {
            const float x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.06f;
            const float sc = t > 0 ? (float) std::fmod (t * 0.8, 1.0) : 0.0f, sx = x0 + (x1 - x0) * sc;
            const float m = t > 0 ? 4.0f : 0.0f;
            g.setColour (A.interpolatedWith (c, 0.3f));
            g.strokePath (fnPath (x0, x1, r.getCentreY(), r.getHeight() * 0.3f, [&] (float u) { return u < sc ? weirdShape (u * 2.0f, m) : weirdShape (u * 2.0f, 0.0f); }), strk (r.getWidth() * 0.045f));
            if (t > 0) { drawGlow (g, { sx, r.getCentreY() }, r.getWidth() * 0.25f, C, 0.3f); g.setColour (C.brighter (0.4f)); g.drawLine (sx, r.getY() + r.getHeight() * 0.08f, sx, r.getBottom() - r.getHeight() * 0.08f, 1.6f); } } },
        { "3  stack + glowing scan plane", [&] (auto& g, auto r, auto c, double t) {
            const int nf = 5;
            for (int f = nf - 1; f >= 0; --f) frame3d (g, r, f, nf, r.getWidth() * 0.055f, r.getHeight() * 0.07f, (float) t * 3.0f, c.withAlpha (f == 0 ? 0.95f : 0.25f), r.getWidth() * (f == 0 ? 0.04f : 0.02f));
            if (t > 0)
            {
                const float s = (float) std::fmod (t * 0.9, 1.0), x = r.getX() + r.getWidth() * (0.04f + 0.66f * s);
                g.setColour (C.withAlpha (0.7f)); g.drawLine (x, r.getBottom() - r.getHeight() * 0.04f, x + r.getWidth() * 0.22f, r.getY() + r.getHeight() * 0.18f, 2.0f);
                drawGlow (g, { x + r.getWidth() * 0.11f, r.getCentreY() }, r.getWidth() * 0.22f, C, 0.25f);
            } } },
        { "4  playhead dot, butchered trail", [&] (auto& g, auto r, auto c, double t) {
            const float x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.06f;
            const float sc = t > 0 ? (float) std::fmod (t * 0.7, 1.0) : 1.0f;
            auto fn = [&] (float u) { const float d = juce::jlimit (0.0f, 1.0f, (sc - u) * 3.0f); return weirdShape (u * 2.0f, t > 0 ? 4.0f * d : 0.0f); };
            g.setColour (B.interpolatedWith (c, 0.3f)); g.strokePath (fnPath (x0, x1, r.getCentreY(), r.getHeight() * 0.3f, fn), strk (r.getWidth() * 0.045f));
            if (t > 0) { const float px = x0 + (x1 - x0) * sc, py = r.getCentreY() - fn (sc) * r.getHeight() * 0.3f; drawGlow (g, { px, py }, r.getWidth() * 0.18f, C, 0.4f); g.setColour (C.brighter (0.5f)); g.fillEllipse (juce::Rectangle<float> (7, 7).withCentre ({ px, py })); } } },
        { "5  fan of frames, the lit one mutates", [&] (auto& g, auto r, auto c, double t) {
            const int nf = 6; const float s = t > 0 ? scanAt (t, nf) : 0.0f;
            for (int f = nf - 1; f >= 0; --f)
            {
                const float lit = juce::jmax (0.0f, 1.0f - std::abs ((float) f - s));
                const float o = (float) f, x0 = r.getX() + r.getWidth() * (0.04f + 0.03f * o), x1 = r.getRight() - r.getWidth() * (0.3f - 0.05f * o), y = r.getBottom() - r.getHeight() * (0.28f + 0.09f * o);
                g.setColour (c.withAlpha (0.15f + 0.85f * lit).interpolatedWith (C, 0.35f * lit));
                g.strokePath (fnPath (x0, x1, y, r.getHeight() * (0.16f + 0.04f * lit), [o, lit, t] (float u) { return weirdShape (u, o * 0.8f + (float) t * 2.0f * lit); }), strk (r.getWidth() * (0.02f + 0.022f * lit)));
            } } },
        { "6  sine + noise into one", [&] (auto& g, auto r, auto c, double t) {
            const float x0 = r.getX() + r.getWidth() * 0.04f, mid = r.getX() + r.getWidth() * 0.46f, x1 = r.getRight() - r.getWidth() * 0.04f, ph = (float) t * 2.0f;
            juce::Random rr (3);
            std::vector<float> noise (161); for (auto& v : noise) v = rr.nextFloat() * 2.0f - 1.0f;
            g.setColour (A.interpolatedWith (c, 0.3f)); g.strokePath (fnPath (x0, mid, r.getCentreY() - r.getHeight() * 0.2f, r.getHeight() * 0.13f, [ph] (float u) { return std::sin ((u * 1.5f + ph) * juce::MathConstants<float>::twoPi); }), strk (r.getWidth() * 0.035f));
            g.setColour (B.interpolatedWith (c, 0.3f)); g.strokePath (fnPath (x0, mid, r.getCentreY() + r.getHeight() * 0.2f, r.getHeight() * 0.13f, [&] (float u) { return noise[(size_t) ((int) (u * 40.0f + ph * 40.0f) % 160)]; }, 40), strk (r.getWidth() * 0.025f));
            g.setColour (C.interpolatedWith (c, 0.25f)); g.strokePath (fnPath (mid + r.getWidth() * 0.06f, x1, r.getCentreY(), r.getHeight() * 0.32f, [&] (float u) { return std::sin ((u * 1.5f + ph) * juce::MathConstants<float>::twoPi) * (0.6f + 0.4f * noise[(size_t) ((int) (u * 40.0f + ph * 40.0f) % 160)]); }, 60), strk (r.getWidth() * 0.04f));
            g.setColour (c.withAlpha (0.4f)); g.drawLine (mid, r.getCentreY() - r.getHeight() * 0.2f, mid + r.getWidth() * 0.06f, r.getCentreY(), 1.2f); g.drawLine (mid, r.getCentreY() + r.getHeight() * 0.2f, mid + r.getWidth() * 0.06f, r.getCentreY(), 1.2f); } },
        { "7  Y: smooth + jagged meet", [&] (auto& g, auto r, auto c, double t) {
            const float x0 = r.getX() + r.getWidth() * 0.04f, mid = r.getX() + r.getWidth() * 0.5f, x1 = r.getRight() - r.getWidth() * 0.04f, ph = (float) t * 1.5f;
            juce::Path a, b, o;
            for (int i = 0; i <= 80; ++i)
            {
                const float u = (float) i / 80.0f, x = x0 + (mid - x0) * u, off = r.getHeight() * 0.26f * (1.0f - u * u);
                const juce::Point<float> pa (x, r.getCentreY() - off - std::sin ((u * 2.0f + ph) * PI2) * r.getHeight() * 0.08f);
                const juce::Point<float> pb (x, r.getCentreY() + off - weirdShape (u * 3.0f + ph, 2.0f) * r.getHeight() * 0.08f);
                if (i == 0) { a.startNewSubPath (pa); b.startNewSubPath (pb); } else { a.lineTo (pa); b.lineTo (pb); }
            }
            g.setColour (A.interpolatedWith (c, 0.3f)); g.strokePath (a, strk (r.getWidth() * 0.035f));
            g.setColour (B.interpolatedWith (c, 0.3f)); g.strokePath (b, strk (r.getWidth() * 0.035f));
            g.setColour (C.interpolatedWith (c, 0.25f)); g.strokePath (fnPath (mid, x1, r.getCentreY(), r.getHeight() * 0.3f, [ph] (float u) { return weirdShape (u * 1.5f + ph, 4.0f); }), strk (r.getWidth() * 0.045f)); } },
        { "8  slide together, multiply", [&] (auto& g, auto r, auto c, double t) {
            const float m = (float) ease (t / 0.6), x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.06f, ph = (float) t;
            const float ya = r.getCentreY() - r.getHeight() * 0.22f * (1.0f - m), yb = r.getCentreY() + r.getHeight() * 0.22f * (1.0f - m);
            auto sa = [ph] (float u) { return std::sin ((u * 1.0f + ph * 0.3f) * juce::MathConstants<float>::twoPi); };
            auto sb = [ph] (float u) { return weirdShape (u * 4.0f - ph, 1.0f); };
            g.setColour (A.interpolatedWith (c, 0.3f).withAlpha (1.0f - 0.7f * m)); g.strokePath (fnPath (x0, x1, ya, r.getHeight() * 0.16f, sa), strk (r.getWidth() * 0.035f));
            g.setColour (B.interpolatedWith (c, 0.3f).withAlpha (1.0f - 0.7f * m)); g.strokePath (fnPath (x0, x1, yb, r.getHeight() * 0.12f, sb), strk (r.getWidth() * 0.03f));
            if (m > 0) { g.setColour (C.interpolatedWith (c, 0.2f).withAlpha (m)); g.strokePath (fnPath (x0, x1, r.getCentreY(), r.getHeight() * 0.34f, [&] (float u) { return sa (u) * sb (u); }), strk (r.getWidth() * 0.045f)); } } },
        { "9  zipping: two in, one out", [&] (auto& g, auto r, auto c, double t) {
            const float x0 = r.getX() + r.getWidth() * 0.04f, x1 = r.getRight() - r.getWidth() * 0.04f, ph = (float) t * 1.5f;
            const float z = r.getX() + r.getWidth() * (0.5f + (t > 0 ? 0.12f * std::sin ((float) t * PI2 * 0.5f) : 0.0f));
            const float zu = (z - x0) / (x1 - x0);
            auto spread = [&] (float u) { return u < zu ? r.getHeight() * 0.2f * juce::jmin (1.0f, (zu - u) * 4.0f) : 0.0f; };
            juce::Path a, b;
            for (int i = 0; i <= 120; ++i)
            {
                const float u = (float) i / 120.0f, x = x0 + (x1 - x0) * u;
                const float va = std::sin ((u * 3.0f + ph) * PI2), vb = weirdShape (u * 3.0f + ph, 2.0f);
                const float merged = 0.5f * (va + vb);
                const float s = spread (u), w = s / (r.getHeight() * 0.2f);
                const juce::Point<float> pa (x, r.getCentreY() - s - (va * w + merged * (1 - w)) * r.getHeight() * 0.12f), pb (x, r.getCentreY() + s - (vb * w + merged * (1 - w)) * r.getHeight() * 0.12f);
                if (i == 0) { a.startNewSubPath (pa); b.startNewSubPath (pb); } else { a.lineTo (pa); b.lineTo (pb); }
            }
            g.setColour (A.interpolatedWith (c, 0.3f)); g.strokePath (a, strk (r.getWidth() * 0.032f));
            g.setColour (B.interpolatedWith (c, 0.3f)); g.strokePath (b, strk (r.getWidth() * 0.032f));
            g.setColour (C.brighter (0.3f)); g.fillEllipse (juce::Rectangle<float> (6, 6).withCentre ({ z, r.getCentreY() })); } },
        { "10  slow sine carrying a jagged one", [&] (auto& g, auto r, auto c, double t) {
            const float x0 = r.getX() + r.getWidth() * 0.04f, x1 = r.getRight() - r.getWidth() * 0.04f, ph = (float) t;
            auto env = [ph] (float u) { return std::sin ((u * 0.5f + ph * 0.25f) * juce::MathConstants<float>::twoPi); };
            g.setColour (A.interpolatedWith (c, 0.4f).withAlpha (0.5f));
            g.strokePath (fnPath (x0, x1, r.getCentreY(), r.getHeight() * 0.36f, env), strk (1.2f)); g.strokePath (fnPath (x0, x1, r.getCentreY(), -r.getHeight() * 0.36f, env), strk (1.2f));
            juce::ColourGradient gr (A.interpolatedWith (c, 0.2f), x0, 0, B.interpolatedWith (c, 0.2f), x1, 0, false); g.setGradientFill (gr);
            g.strokePath (fnPath (x0, x1, r.getCentreY(), r.getHeight() * 0.36f, [&] (float u) { return env (u) * weirdShape (u * 6.0f - ph * 2.0f, 2.0f + (float) t); }), strk (r.getWidth() * 0.035f)); } },
    };

    // ================= FX: rack + faders family =================
    auto faderSet = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t, int n, bool horiz, bool litCaps, bool fillBelow, bool leds, bool boxed)
    {
        const float hv = (float) ease (t / 0.3);
        if (boxed) { g.setColour (c.withAlpha (0.55f)); g.drawRoundedRectangle (r.reduced (r.getWidth() * 0.06f), r.getWidth() * 0.12f, 1.5f); }
        for (int i = 0; i < n; ++i)
        {
            const float rest[] { 0.3f, 0.65f, 0.45f, 0.75f, 0.4f }, moved[] { 0.72f, 0.25f, 0.6f, 0.35f, 0.8f };
            const float pos = rest[i] + (moved[i] - rest[i]) * hv + 0.06f * hv * std::sin ((float) t * PI2 * 1.2f + (float) i * 1.7f);
            const float f = n == 1 ? 0.5f : (float) i / (float) (n - 1), span = boxed ? 0.36f : 0.5f;
            const float lo = boxed ? 0.24f : 0.14f;
            juce::Point<float> a, b, cap;
            if (! horiz)
            {
                const float x = r.getX() + r.getWidth() * (0.5f - span * 0.5f + span * f);
                a = { x, r.getY() + r.getHeight() * lo }; b = { x, r.getBottom() - r.getHeight() * lo };
                cap = { x, a.y + (b.y - a.y) * pos };
            }
            else
            {
                const float y = r.getY() + r.getHeight() * (0.5f - span * 0.5f + span * f);
                a = { r.getX() + r.getWidth() * lo, y }; b = { r.getRight() - r.getWidth() * lo, y };
                cap = { a.x + (b.x - a.x) * (1.0f - pos), y };
            }
            g.setColour (c.withAlpha (0.35f)); g.drawLine ({ a, b }, r.getWidth() * 0.028f);
            if (fillBelow) { g.setColour ((litCaps ? C : c).withAlpha (0.9f)); g.drawLine (horiz ? juce::Line<float> (a, cap) : juce::Line<float> (cap, b), r.getWidth() * 0.034f); }
            if (litCaps) drawGlow (g, cap, r.getWidth() * (0.14f + 0.05f * hv), C, 0.3f + 0.25f * hv);
            g.setColour (litCaps ? C.brighter (0.35f + 0.3f * hv) : c);
            const auto capR = horiz ? juce::Rectangle<float> (r.getWidth() * 0.09f, r.getHeight() * 0.15f) : juce::Rectangle<float> (r.getWidth() * 0.15f, r.getHeight() * 0.09f);
            g.fillRoundedRectangle (capR.withCentre (cap), 2.0f);
            if (leds)
            {
                const auto lp = horiz ? juce::Point<float> (a.x - r.getWidth() * 0.07f, a.y) : juce::Point<float> (a.x, a.y - r.getHeight() * 0.08f);
                const bool on = pos > 0.45f;
                if (on) drawGlow (g, lp, r.getWidth() * 0.09f, C, 0.4f);
                g.setColour (on ? C.brighter (0.5f) : c.withAlpha (0.25f)); g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.06f, r.getWidth() * 0.06f).withCentre (lp));
            }
        }
    };
    auto rack = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t, int n, int inner)
    {
        const float hv = (float) ease (t / 0.3);
        for (int i = 0; i < n; ++i)
        {
            const float uh = r.getHeight() * (0.8f / (float) n) * 0.82f;
            const auto u = juce::Rectangle<float> (r.getWidth() * 0.78f, uh).withCentre ({ r.getCentreX(), r.getY() + r.getHeight() * (0.1f + 0.8f * ((float) i + 0.5f) / (float) n) });
            g.setColour (c.withAlpha (0.85f)); g.drawRoundedRectangle (u, 3.0f, 1.5f);
            const bool on = t > 0 ? std::fmod ((float) t * 4.0f + (float) i * 0.9f, 3.0f) < 1.7f : i != 1;
            const auto lp = juce::Point<float> (u.getX() + u.getWidth() * 0.14f, u.getCentreY());
            if (on) drawGlow (g, lp, r.getWidth() * 0.12f, C, 0.35f);
            g.setColour (on ? C.brighter (0.4f) : c.withAlpha (0.3f)); g.fillEllipse (juce::Rectangle<float> (uh * 0.36f, uh * 0.36f).withCentre (lp));
            const float lx = u.getX() + u.getWidth() * 0.3f, rx = u.getRight() - u.getWidth() * 0.1f;
            if (inner == 0) { g.setColour (c.withAlpha (0.6f)); g.drawLine (lx, u.getCentreY(), rx, u.getCentreY(), 1.4f); }
            else if (inner == 1)   // a little slider in each unit
            {
                const float pos = 0.3f + 0.4f * (float) ((i * 37) % 10) / 10.0f + 0.3f * hv * std::sin ((float) t * PI2 + (float) i * 2.0f);
                g.setColour (c.withAlpha (0.35f)); g.drawLine (lx, u.getCentreY(), rx, u.getCentreY(), 1.4f);
                g.setColour (c); g.drawLine (lx, u.getCentreY(), lx + (rx - lx) * pos, u.getCentreY(), 1.6f);
                g.fillRoundedRectangle (juce::Rectangle<float> (uh * 0.3f, uh * 0.6f).withCentre ({ lx + (rx - lx) * pos, u.getCentreY() }), 1.5f);
            }
            else   // a meter
            {
                const float lvl = 0.35f + 0.25f * (float) i * 0.5f + (t > 0 ? 0.3f * std::abs (std::sin ((float) t * 5.0f + (float) i * 1.3f)) : 0.0f);
                for (int s = 0; s < 8; ++s)
                {
                    const float sx = lx + (rx - lx) * ((float) s + 0.5f) / 8.0f;
                    g.setColour ((float) s / 8.0f < lvl ? (s >= 6 ? C.brighter (0.4f) : c) : c.withAlpha (0.18f));
                    g.fillRoundedRectangle (juce::Rectangle<float> ((rx - lx) / 8.0f * 0.6f, uh * 0.36f).withCentre ({ sx, u.getCentreY() }), 1.0f);
                }
            }
        }
    };
    std::vector<std::pair<juce::String, IconFn>> fx {
        { "1  rack, four units, lights chase", [&] (auto& g, auto r, auto c, double t) { rack (g, r, c, t, 4, 0); } },
        { "2  rack, a slider in each unit", [&] (auto& g, auto r, auto c, double t) { rack (g, r, c, t, 3, 1); } },
        { "3  rack, meters + lights", [&] (auto& g, auto r, auto c, double t) { rack (g, r, c, t, 3, 2); } },
        { "4  lit caps, lit track below", [&] (auto& g, auto r, auto c, double t) { faderSet (g, r, c, t, 3, false, true, true, false, false); } },
        { "5  four faders, lit caps", [&] (auto& g, auto r, auto c, double t) { faderSet (g, r, c, t, 4, false, true, false, false, false); } },
        { "6  lying down, lit caps", [&] (auto& g, auto r, auto c, double t) { faderSet (g, r, c, t, 3, true, true, true, false, false); } },
        { "7  five thin faders", [&] (auto& g, auto r, auto c, double t) { faderSet (g, r, c, t, 5, false, false, true, false, false); } },
        { "8  three faders in a strip", [&] (auto& g, auto r, auto c, double t) { faderSet (g, r, c, t, 3, false, false, true, false, true); } },
        { "9  faders with a light on top", [&] (auto& g, auto r, auto c, double t) { faderSet (g, r.withTrimmedTop (r.getHeight() * 0.06f), c, t, 3, false, false, false, true, false); } },
        { "10  lying down, light at the end", [&] (auto& g, auto r, auto c, double t) { faderSet (g, r.withTrimmedLeft (r.getWidth() * 0.06f), c, t, 3, true, false, true, true, false); } },
    };

    // ================= INSTRUMENT: ADSR, plain then abstract =================
    struct Env { float a = 0.18f, d = 0.38f, s = 0.55f, sEnd = 0.72f; };
    auto envPts = [&] (juce::Rectangle<float> b, Env e) {
        return std::array<juce::Point<float>, 5> { juce::Point<float> (b.getX(), b.getBottom()), { b.getX() + b.getWidth() * e.a, b.getY() },
                                                    { b.getX() + b.getWidth() * e.d, b.getY() + b.getHeight() * (1.0f - e.s) },
                                                    { b.getX() + b.getWidth() * e.sEnd, b.getY() + b.getHeight() * (1.0f - e.s) }, { b.getRight(), b.getBottom() } }; };
    auto envLine = [&] (juce::Rectangle<float> b, bool curved, Env e = {})
    {
        const auto p = envPts (b, e); juce::Path path; path.startNewSubPath (p[0]);
        if (curved) { path.quadraticTo (p[0].x + (p[1].x - p[0].x) * 0.15f, p[1].y + b.getHeight() * 0.1f, p[1].x, p[1].y); path.quadraticTo (p[1].x + (p[2].x - p[1].x) * 0.2f, p[2].y, p[2].x, p[2].y); path.lineTo (p[3]); path.quadraticTo (p[3].x + (p[4].x - p[3].x) * 0.2f, p[4].y, p[4].x, p[4].y); }
        else for (int i = 1; i < 5; ++i) path.lineTo (p[(size_t) i]);
        return path;
    };
    std::vector<std::pair<juce::String, IconFn>> adsrPlain {
        { "1  line + four nodes", [&] (auto& g, auto r, auto c, double) {
            const auto b = r.reduced (r.getWidth() * 0.12f, r.getHeight() * 0.2f); g.setColour (c); g.strokePath (envLine (b, false), strk (r.getWidth() * 0.035f));
            const auto p = envPts (b, {}); for (int i = 1; i < 4; ++i) { g.setColour (card()); g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.11f, r.getWidth() * 0.11f).withCentre (p[(size_t) i])); g.setColour (c); g.drawEllipse (juce::Rectangle<float> (r.getWidth() * 0.11f, r.getWidth() * 0.11f).withCentre (p[(size_t) i]), 1.6f); } } },
        { "2  filled shape, fading down", [&] (auto& g, auto r, auto c, double) {
            const auto b = r.reduced (r.getWidth() * 0.1f, r.getHeight() * 0.2f); auto p = envLine (b, true); auto f = p; f.closeSubPath();
            g.setGradientFill (juce::ColourGradient (C.interpolatedWith (c, 0.3f).withAlpha (0.6f), 0, b.getY(), C.withAlpha (0.0f), 0, b.getBottom(), false)); g.fillPath (f);
            g.setColour (c); g.strokePath (p, strk (r.getWidth() * 0.035f)); } },
        { "3  straight lines on a baseline", [&] (auto& g, auto r, auto c, double) {
            const auto b = r.reduced (r.getWidth() * 0.1f, r.getHeight() * 0.22f); g.setColour (c.withAlpha (0.35f)); g.drawLine (b.getX() - 3, b.getBottom(), b.getRight() + 3, b.getBottom(), 1.2f);
            g.setColour (c); g.strokePath (envLine (b, false), strk (r.getWidth() * 0.04f)); } },
        { "4  curved, the way it sounds", [&] (auto& g, auto r, auto c, double) { g.setColour (c); g.strokePath (envLine (r.reduced (r.getWidth() * 0.1f, r.getHeight() * 0.2f), true), strk (r.getWidth() * 0.045f)); } },
        { "5  in a rounded tile", [&] (auto& g, auto r, auto c, double) {
            const auto t2 = r.reduced (r.getWidth() * 0.08f); g.setColour (c.withAlpha (0.5f)); g.drawRoundedRectangle (t2, t2.getWidth() * 0.22f, 1.5f);
            g.setColour (c); g.strokePath (envLine (t2.reduced (t2.getWidth() * 0.16f, t2.getHeight() * 0.24f), true), strk (r.getWidth() * 0.04f)); } },
        { "6  in a circle", [&] (auto& g, auto r, auto c, double) {
            const auto t2 = r.reduced (r.getWidth() * 0.08f); g.setColour (c.withAlpha (0.5f)); g.drawEllipse (t2, 1.5f);
            g.setColour (c); g.strokePath (envLine (t2.reduced (t2.getWidth() * 0.2f, t2.getHeight() * 0.28f), true), strk (r.getWidth() * 0.04f)); } },
        { "7  stage guides", [&] (auto& g, auto r, auto c, double) {
            const auto b = r.reduced (r.getWidth() * 0.1f, r.getHeight() * 0.2f); const auto p = envPts (b, {});
            g.setColour (c.withAlpha (0.3f)); for (int i = 1; i < 4; ++i) g.drawLine (p[(size_t) i].x, b.getY() - 2, p[(size_t) i].x, b.getBottom() + 2, 1.0f);
            g.setColour (c); g.strokePath (envLine (b, false), strk (r.getWidth() * 0.04f)); } },
        { "8  sustain handle", [&] (auto& g, auto r, auto c, double) {
            const auto b = r.reduced (r.getWidth() * 0.1f, r.getHeight() * 0.2f); const auto p = envPts (b, {});
            g.setColour (c); g.strokePath (envLine (b, true), strk (r.getWidth() * 0.035f));
            const auto mid = (p[2] + p[3]) * 0.5f; drawGlow (g, mid, r.getWidth() * 0.18f, C, 0.35f); g.setColour (C.brighter (0.4f)); g.fillRoundedRectangle (juce::Rectangle<float> (r.getWidth() * 0.16f, r.getWidth() * 0.09f).withCentre (mid), 2.0f); } },
        { "9  dotted", [&] (auto& g, auto r, auto c, double) {
            const auto p = envLine (r.reduced (r.getWidth() * 0.1f, r.getHeight() * 0.2f), true); juce::PathFlatteningIterator it (p); juce::Path flat; flat.addPath (p);
            const float len = flat.getLength(); g.setColour (c);
            for (int i = 0; i <= 16; ++i) g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.06f, r.getWidth() * 0.06f).withCentre (flat.getPointAlongPath (len * (float) i / 16.0f))); } },
        { "10  thick with a glow", [&] (auto& g, auto r, auto c, double) {
            const auto p = envLine (r.reduced (r.getWidth() * 0.12f, r.getHeight() * 0.22f), true);
            g.setColour (C.withAlpha (0.25f)); g.strokePath (p, strk (r.getWidth() * 0.14f)); g.setColour (C.interpolatedWith (c, 0.4f)); g.strokePath (p, strk (r.getWidth() * 0.06f)); } },
    };
    std::vector<std::pair<juce::String, IconFn>> adsrAbs {
        { "1  four sliders (A D S R)", [&] (auto& g, auto r, auto c, double) {
            const float lv[] { 0.25f, 0.55f, 0.4f, 0.7f };
            for (int i = 0; i < 4; ++i) { const float x = r.getX() + r.getWidth() * (0.2f + 0.2f * (float) i); g.setColour (c.withAlpha (0.35f)); g.drawLine (x, r.getY() + r.getHeight() * 0.16f, x, r.getBottom() - r.getHeight() * 0.16f, 1.6f);
                const float y = r.getY() + r.getHeight() * (0.16f + 0.68f * lv[i]); g.setColour (c); g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.11f, r.getWidth() * 0.11f).withCentre ({ x, y })); } } },
        { "2  four bars, one per stage", [&] (auto& g, auto r, auto c, double) {
            const float h[] { 1.0f, 0.62f, 0.62f, 0.28f }, w[] { 0.12f, 0.16f, 0.28f, 0.2f }; float x = r.getX() + r.getWidth() * 0.1f;
            for (int i = 0; i < 4; ++i) { const float bw = r.getWidth() * w[i]; g.setColour (c.withAlpha (0.45f + 0.18f * (float) (3 - i))); g.fillRoundedRectangle (juce::Rectangle<float> (x, r.getBottom() - r.getHeight() * 0.18f - r.getHeight() * 0.62f * h[i], bw - 2.5f, r.getHeight() * 0.62f * h[i]), 2.0f); x += bw; } } },
        { "3  mountain with a plateau", [&] (auto& g, auto r, auto c, double) {
            auto p = envLine (r.reduced (r.getWidth() * 0.08f, r.getHeight() * 0.18f), true); p.closeSubPath();
            g.setGradientFill (juce::ColourGradient (C.interpolatedWith (c, 0.4f), 0, r.getY(), C.withAlpha (0.35f), 0, r.getBottom(), false)); g.fillPath (p); } },
        { "4  four coloured stages", [&] (auto& g, auto r, auto c, double) {
            const auto b = r.reduced (r.getWidth() * 0.1f, r.getHeight() * 0.2f); const auto p = envPts (b, {});
            const juce::Colour cols[] { A, C, B, c }; for (int i = 0; i < 4; ++i) { g.setColour (cols[i].interpolatedWith (c, 0.25f)); g.drawLine ({ p[(size_t) i], p[(size_t) i + 1] }, r.getWidth() * 0.05f); } } },
        { "5  stages with gaps", [&] (auto& g, auto r, auto c, double) {
            const auto b = r.reduced (r.getWidth() * 0.1f, r.getHeight() * 0.2f); const auto p = envPts (b, {});
            g.setColour (c); for (int i = 0; i < 4; ++i) { juce::Line<float> l (p[(size_t) i], p[(size_t) i + 1]); const float len = l.getLength(), cut = juce::jmin (5.0f, len * 0.2f);
                g.drawLine (juce::Line<float> (l.getPointAlongLine (cut), l.getPointAlongLine (len - cut)), r.getWidth() * 0.05f); } } },
        { "6  a dot on the peak, faint path", [&] (auto& g, auto r, auto c, double) {
            const auto b = r.reduced (r.getWidth() * 0.1f, r.getHeight() * 0.22f); g.setColour (c.withAlpha (0.35f)); g.strokePath (envLine (b, true), strk (r.getWidth() * 0.03f));
            const auto pk = envPts (b, {})[1]; drawGlow (g, pk, r.getWidth() * 0.22f, C, 0.45f); g.setColour (C.brighter (0.45f)); g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.13f, r.getWidth() * 0.13f).withCentre (pk)); } },
        { "7  three envelopes stacked", [&] (auto& g, auto r, auto c, double) {
            for (int i = 2; i >= 0; --i) { Env e; e.a = 0.12f + 0.06f * (float) i; e.s = 0.45f + 0.1f * (float) i;
                g.setColour (c.withAlpha (i == 0 ? 1.0f : 0.35f)); g.strokePath (envLine (r.reduced (r.getWidth() * 0.1f, r.getHeight() * 0.2f).translated ((float) i * 4.0f, (float) i * -4.0f), true, e), strk (r.getWidth() * (i == 0 ? 0.04f : 0.025f))); } } },
        { "8  envelope around a dial", [&] (auto& g, auto r, auto c, double) {
            const auto ctr = r.getCentre(); const float R0 = r.getWidth() * 0.22f, R1 = r.getWidth() * 0.4f; juce::Path p;
            for (int i = 0; i <= 100; ++i)
            {
                const float u = (float) i / 100.0f, a = PI * 1.25f + PI * 1.5f * u;
                const float v = u < 0.18f ? u / 0.18f : u < 0.38f ? 1.0f - 0.45f * (u - 0.18f) / 0.2f : u < 0.72f ? 0.55f : 0.55f * (1.0f - (u - 0.72f) / 0.28f);
                const float rr = R0 + (R1 - R0) * v; const juce::Point<float> pt (ctr.x + std::sin (a) * rr, ctr.y - std::cos (a) * rr);
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            g.setColour (c.withAlpha (0.3f)); g.drawEllipse (juce::Rectangle<float> (R0 * 2, R0 * 2).withCentre (ctr), 1.2f);
            g.setColour (c); g.strokePath (p, strk (r.getWidth() * 0.04f)); } },
        { "9  a hit: sharp rise, long fall", [&] (auto& g, auto r, auto c, double) {
            const auto b = r.reduced (r.getWidth() * 0.1f, r.getHeight() * 0.2f); juce::Path p; p.startNewSubPath (b.getX(), b.getBottom()); p.lineTo (b.getX() + b.getWidth() * 0.12f, b.getY());
            p.cubicTo (b.getX() + b.getWidth() * 0.25f, b.getBottom() - b.getHeight() * 0.1f, b.getX() + b.getWidth() * 0.5f, b.getBottom(), b.getRight(), b.getBottom());
            auto f = p; f.closeSubPath(); g.setColour (C.withAlpha (0.25f)); g.fillPath (f); g.setColour (c); g.strokePath (p, strk (r.getWidth() * 0.045f)); } },
        { "10  pixel steps", [&] (auto& g, auto r, auto c, double) {
            const auto b = r.reduced (r.getWidth() * 0.1f, r.getHeight() * 0.2f); const int n = 9;
            const float lv[] { 0.4f, 1.0f, 0.8f, 0.6f, 0.55f, 0.55f, 0.55f, 0.3f, 0.12f };
            for (int i = 0; i < n; ++i) { const float w = b.getWidth() / (float) n; g.setColour (c.withAlpha (0.5f + 0.5f * lv[i]));
                g.fillRoundedRectangle (juce::Rectangle<float> (b.getX() + w * (float) i + 1, b.getBottom() - b.getHeight() * lv[i], w - 2.5f, b.getHeight() * lv[i]), 1.5f); } } },
    };

    // ================= sheets =================
    auto sheet = [&] (const juce::String& title, const juce::String& word, const std::vector<std::pair<juce::String, IconFn>>& icons, double hoverT, const juce::String& file)
    {
        const int rows = ((int) icons.size() + 4) / 5;
        const int W = 1440, H = 66 + rows * 312 + 10;
        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
        g.fillAll (page());
        g.setColour (text()); g.setFont (heading (24.0f)); g.drawText (title, 40, 20, 1360, 30, juce::Justification::left);
        for (size_t i = 0; i < icons.size(); ++i)
        {
            const int col = (int) i % 5, row = (int) i / 5;
            auto cell = juce::Rectangle<float> (40.0f + col * 276.0f, 66.0f + row * 312.0f, 256.0f, 292.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            auto rest = juce::Rectangle<float> (cell.getX() + 22, cell.getY() + 26, 90, 90), hov = rest.translated (122, 0);
            icons[i].second (g, rest.reduced (10), juce::Colours::white.withAlpha (0.8f), 0.0);
            drawGlow (g, hov.getCentre(), 62.0f, juce::Colours::white, 0.12f);
            icons[i].second (g, hov.reduced (4), juce::Colours::white, hoverT);
            g.setColour (dim()); g.setFont (mono (11.0f));
            g.drawText ("as it sits", rest.withY (rest.getBottom() + 2).withHeight (16).toNearestInt(), juce::Justification::centred);
            g.drawText (hoverT > 0 ? "hovered" : "bigger", hov.withY (hov.getBottom() + 2).withHeight (16).toNearestInt(), juce::Justification::centred);
            auto tab = juce::Rectangle<float> (cell.getX() + 22, cell.getY() + 150, 212, 50);
            g.setColour (field()); g.fillRoundedRectangle (tab, 10.0f);
            drawGlow (g, tab.getCentre(), 70.0f, C, 0.18f);
            icons[i].second (g, juce::Rectangle<float> (30, 30).withCentre ({ tab.getX() + 46, tab.getCentreY() }), C.brighter (0.2f), hoverT);
            g.setColour (C.brighter (0.25f)); g.setFont (body (17.0f, true)); g.drawText (word, (int) tab.getX() + 70, (int) tab.getY(), 140, (int) tab.getHeight(), juce::Justification::centredLeft);
            g.setColour (text()); g.setFont (body (13.5f, true));
            g.drawFittedText (icons[i].first, cell.withTop (cell.getBottom() - 74).reduced (12, 8).toNearestInt(), juce::Justification::centred, 2);
        }
        save (im, dir.getChildFile (file));
    };
    sheet ("Stitch, abstract: 10 more", "Stitch", stitchAbs, 0.0, "1 Stitch abstract.png");
    sheet ("Blend: 1-5 scanning (from 7), 6-10 two very different waves into one (from 10). Hovered shown mid-move", "Blend", blend, 0.7, "2 Blend scan and merge.png");
    sheet ("FX: built on the rack, lit caps, four faders, lying down and three faders. Hovered = moving", "FX", fx, 0.55, "3 FX rack and faders.png");
    sheet ("Instrument: plain ADSR, 10 options", "Instrument", adsrPlain, 0.0, "4a Instrument plain ADSR.png");
    sheet ("Instrument: abstract ADSR, 10 options", "Instrument", adsrAbs, 0.0, "4b Instrument abstract ADSR.png");

    // icon + word placements (you are still deciding): beside, under, icon only, word only
    {
        const int W = 1440, H = 420;
        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
        g.fillAll (page());
        g.setColour (text()); g.setFont (heading (24.0f)); g.drawText ("Tabs: word beside, word under, icon only, word only (Blend selected)", 40, 20, 1360, 30, juce::Justification::left);
        const char* lbl[] { "word beside", "word under", "icon only", "word only" };
        const IconFn icons[] { stitchAbs[0].second, blend[0].second, fx[0].second };
        const char* words[] { "Stitch", "Blend", "FX" };
        // the real Stitch pick (1, solid seam) for the Stitch tab
        IconFn stitchPick = [&] (juce::Graphics& g2, juce::Rectangle<float> r, juce::Colour c, double t) { seamDrawn (g2, r, c, t, false); };
        for (int v = 0; v < 4; ++v)
        {
            auto cell = juce::Rectangle<float> (40.0f + v * 345.0f, 66.0f, 325.0f, 320.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            auto bar = juce::Rectangle<float> (cell.getX() + 14, cell.getY() + 60, 297, v == 1 ? 96 : 62);
            g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (bar, 12.0f);
            for (int tb = 0; tb < 3; ++tb)
            {
                auto tr = juce::Rectangle<float> (bar.getX() + 4 + tb * 97.0f, bar.getY() + 4, 93, bar.getHeight() - 8);
                const bool sel = tb == 1;
                if (sel) { g.setColour (field()); g.fillRoundedRectangle (tr, 9.0f); drawGlow (g, tr.getCentre(), 60.0f, C, 0.18f); }
                const auto col = sel ? C.brighter (0.25f) : juce::Colours::white.withAlpha (0.6f);
                const IconFn& ic = tb == 0 ? stitchPick : icons[tb];
                g.setFont (body (15.0f, true)); g.setColour (col);
                if (v == 0) { ic (g, juce::Rectangle<float> (26, 26).withCentre ({ tr.getX() + 24, tr.getCentreY() }), col, 0.0); g.setColour (col); g.drawText (words[tb], tr.withTrimmedLeft (42).toNearestInt(), juce::Justification::centredLeft); }
                else if (v == 1) { ic (g, juce::Rectangle<float> (34, 34).withCentre ({ tr.getCentreX(), tr.getY() + 28 }), col, 0.0); g.setColour (col); g.setFont (body (13.0f, true)); g.drawText (words[tb], tr.withTop (tr.getBottom() - 30).toNearestInt(), juce::Justification::centred); }
                else if (v == 2) ic (g, juce::Rectangle<float> (34, 34).withCentre (tr.getCentre()), col, 0.0);
                else g.drawText (words[tb], tr.toNearestInt(), juce::Justification::centred);
            }
            g.setColour (text()); g.setFont (body (15.0f, true)); g.drawText (lbl[v], cell.withTop (cell.getBottom() - 44).toNearestInt(), juce::Justification::centred);
            g.setColour (dim()); g.setFont (body (12.5f)); g.drawFittedText (v == 2 ? "names show on hover (tooltip)" : v == 3 ? "the icons live elsewhere (e.g. the logo)" : v == 1 ? "taller tab bar" : "today's layout", cell.withTop (cell.getBottom() - 100).withHeight (40).reduced (16, 0).toNearestInt(), juce::Justification::centred, 2);
        }
        save (im, dir.getChildFile ("6 Tab word placement.png"));
    }

    // preset dots: 1, 2 and 3 chevrons (fading), plus more dot designs
    auto chev = [&] (juce::Graphics& g, float x, float y, float h, float d, float w) { juce::Path p; p.startNewSubPath (x - d * h * 0.35f, y - h * 0.7f); p.lineTo (x + d * h * 0.35f, y); p.lineTo (x - d * h * 0.35f, y + h * 0.7f); g.strokePath (p, strk (w)); };
    // n chevrons; fade: back ones dimmer; flow: on hover a light runs outward through them; press: nudge
    auto chevrons = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, int n, bool fade, float hovL, float hovR, float nL, float nR, double t, bool flow)
    {
        const float h = r.getHeight() * 0.2f, y = r.getCentreY() - 4.0f;
        for (int side = 0; side < 2; ++side)
        {
            const float d = side == 0 ? -1.0f : 1.0f, hv = side == 0 ? hovL : hovR, nd = side == 0 ? nL : nR;
            const float x = (side == 0 ? r.getX() + r.getWidth() * 0.1f : r.getRight() - r.getWidth() * 0.1f) + d * nd * h * 0.6f;
            if (hv > 0) drawGlow (g, { x, y }, h * 3.2f * (1.0f + 0.15f * hv), juce::Colours::white, 0.14f * hv);
            const float sz = 1.0f + 0.12f * hv;
            for (int i = 0; i < n; ++i)
            {
                float a = fade ? 0.35f + 0.65f * (float) (i + 1) / (float) n : 1.0f;
                if (flow && hv > 0) { const float ph = (float) std::fmod (t * 2.5, 1.0) * (float) (n + 1) - (float) i; a = juce::jmax (a * (1.0f - 0.5f * hv), (1.0f - std::abs (ph - 0.5f)) * hv); }
                g.setColour (c.brighter (0.3f * hv).withAlpha (juce::jlimit (0.0f, 1.0f, a)));
                chev (g, x + d * (float) (i - (n - 1)) * h * 0.45f * sz, y, h * 0.8f * sz, d, 1.4f);
            }
        }
    };
    // dot styles: 0 dots + gliding pill, 1 dashes, 2 track line + dot, 3 ring around the current dot, 4 numbers 2 / 5
    auto pager = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float pos, int style)
    {
        const int n = 5; const float y = r.getBottom() - 7.0f, gap = 10.0f, x0 = r.getCentreX() - gap * (float) (n - 1) * 0.5f, cx = x0 + gap * pos;
        const float frac = pos - std::floor (pos), stretch = 4.0f * std::sin (frac * PI);
        switch (style)
        {
            case 1: for (int i = 0; i < n; ++i) { g.setColour (c.withAlpha (0.25f)); g.fillRoundedRectangle (juce::Rectangle<float> (7.0f, 2.5f).withCentre ({ x0 + gap * (float) i, y }), 1.0f); }
                    drawGlow (g, { cx, y }, 12.0f, C, 0.3f); g.setColour (C.brighter (0.5f)); g.fillRoundedRectangle (juce::Rectangle<float> (8.0f + stretch, 3.0f).withCentre ({ cx, y }), 1.5f); break;
            case 2: g.setColour (c.withAlpha (0.22f)); g.drawLine (x0 - 4, y, x0 + gap * (float) (n - 1) + 4, y, 1.2f);
                    g.setColour (C.withAlpha (0.8f)); g.drawLine (x0 - 4, y, cx, y, 1.6f); drawGlow (g, { cx, y }, 12.0f, C, 0.35f); g.setColour (C.brighter (0.5f)); g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ cx, y })); break;
            case 3: for (int i = 0; i < n; ++i) { g.setColour (c.withAlpha (0.3f)); g.fillEllipse (juce::Rectangle<float> (3.5f, 3.5f).withCentre ({ x0 + gap * (float) i, y })); }
                    g.setColour (C.brighter (0.4f)); g.drawEllipse (juce::Rectangle<float> (8.0f + stretch, 8.0f).withCentre ({ cx, y }), 1.3f); g.fillEllipse (juce::Rectangle<float> (3.5f, 3.5f).withCentre ({ cx, y })); break;
            case 4: { g.setColour (c.withAlpha (0.5f)); g.setFont (mono (10.0f)); g.drawText (juce::String ((int) std::round (pos) + 1) + " / " + juce::String (n), juce::Rectangle<float> (60, 12).withCentre ({ r.getCentreX(), y }).toNearestInt(), juce::Justification::centred); } break;
            default: for (int i = 0; i < n; ++i) { g.setColour (c.withAlpha (0.28f)); g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ x0 + gap * (float) i, y })); }
                     drawGlow (g, { cx, y }, 12.0f, C, 0.3f); g.setColour (C.brighter (0.5f)); g.fillRoundedRectangle (juce::Rectangle<float> (7.0f + stretch, 5.0f).withCentre ({ cx, y }), 2.5f); break;
        }
    };
    const char* presetNames[] { "Init", "808 Slides", "Punch Kick", "Long Tail", "Grit" };
    auto presetName = [&] (juce::Graphics& g, juce::Rectangle<float> r, float pos, juce::Colour c, float size)
    {
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (r.reduced (r.getWidth() * 0.2f, 0).toNearestInt());
        const float slot = r.getWidth() * 0.5f;
        for (int i = 0; i < 5; ++i)
        {
            const float off = ((float) i - pos) * slot;
            if (std::abs (off) > slot * 1.2f) continue;
            g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, 1.0f - std::abs (off) / slot)));
            g.setFont (body (size, true)); g.drawText (presetNames[i], r.translated (off, -5.0f).toNearestInt(), juce::Justification::centred);
        }
    };
    struct PresetOpt { const char* name; int n; bool fade; int dots; bool flow; };
    const PresetOpt popts[] { { "1  one chevron + dots", 1, false, 0, false }, { "2  two chevrons + dots", 2, false, 0, false }, { "3  three fading + dots", 3, true, 0, false },
                              { "4  three fading, light runs out on hover", 3, true, 0, true }, { "5  three fading + dashes", 3, true, 1, false }, { "6  two chevrons + track", 2, false, 2, false },
                              { "7  three fading + track", 3, true, 2, false }, { "8  one chevron + ringed dot", 1, false, 3, false }, { "9  three fading + ringed dot", 3, true, 3, false },
                              { "10  three fading + 2 / 5", 3, true, 4, false } };
    {
        const int W = 1440, H = 66 + 2 * 196 + 10;
        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
        g.fillAll (page());
        g.setColour (text()); g.setFont (heading (24.0f)); g.drawText ("Preset arrows with dots: one, two and three (fading) chevrons, and more dot styles", 40, 20, 1360, 30, juce::Justification::left);
        for (int i = 0; i < 10; ++i)
        {
            const int col = i % 5, row = i / 5;
            auto cell = juce::Rectangle<float> (40.0f + col * 276.0f, 66.0f + row * 196.0f, 256.0f, 180.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            auto bar = juce::Rectangle<float> (cell.getX() + 18, cell.getY() + 16, 220, 62);
            g.setColour (field()); g.fillRoundedRectangle (bar, 10.0f);
            chevrons (g, bar, juce::Colours::white.withAlpha (0.75f), popts[i].n, popts[i].fade, 0, 0, 0, 0, 0.0, false);
            presetName (g, bar, 0.0f, juce::Colours::white.withAlpha (0.9f), 16.0f); pager (g, bar, juce::Colours::white, 0.0f, popts[i].dots);
            auto bar2 = bar.translated (0, 70);
            g.setColour (field()); g.fillRoundedRectangle (bar2, 10.0f);
            chevrons (g, bar2, juce::Colours::white.withAlpha (0.85f), popts[i].n, popts[i].fade, 0, 1.0f, 0, 0, 0.12, popts[i].flow);
            presetName (g, bar2, 1.0f, juce::Colours::white, 17.0f); pager (g, bar2, juce::Colours::white, 1.0f, popts[i].dots);
            g.setColour (text()); g.setFont (body (12.5f, true)); g.drawText (popts[i].name, cell.withTop (cell.getBottom() - 28).toNearestInt(), juce::Justification::centred);
        }
        save (im, dir.getChildFile ("5 Preset arrows with dots.png"));
    }

    // ================= GIFs =================
    auto frames = [&] (const juce::String& name, int n, int w, int h, std::function<void (juce::Graphics&, double)> draw)
    {
        auto fdir = dir.getChildFile (name); fdir.deleteRecursively(); fdir.createDirectory();
        const float kk = 1.5f;
        for (int fr = 0; fr < n; ++fr)
        {
            juce::Image im (juce::Image::ARGB, (int) (w * kk), (int) (h * kk), true);
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (kk));
            g.fillAll (page());
            draw (g, fr / 30.0);
            save (im, fdir.getChildFile ("f_" + juce::String (fr).paddedLeft ('0', 4) + ".png"));
        }
    };
    // stitch 1 (solid) and 5 (dashed): rest, then hovered: the seam slides left and right, the waves follow
    frames ("stitchgif", 180, 760, 300, [&] (juce::Graphics& g, double t)
    {
        const double ht = t < 0.6 ? 0.0 : t - 0.6;
        const double out = ease ((t - 5.2) / 0.4);
        for (int v = 0; v < 2; ++v)
        {
            auto cell = juce::Rectangle<float> (20.0f + v * 370.0f, 20.0f, 350.0f, 260.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            const float hv = (float) (ease (ht / 0.3) * (1.0 - out));
            auto big = juce::Rectangle<float> (150, 110).withCentre ({ cell.getCentreX(), cell.getY() + 82 }).expanded (hv * 8.0f);
            drawGlow (g, big.getCentre(), 110.0f * (1.0f + 0.12f * hv), juce::Colours::white, 0.12f * hv);
            seamDrawn (g, big, juce::Colours::white.withAlpha (0.8f + 0.2f * hv), ht * (1.0 - out), v == 1);
            auto tab = juce::Rectangle<float> (200, 52).withCentre ({ cell.getCentreX(), cell.getY() + 186 });
            g.setColour (field()); g.fillRoundedRectangle (tab, 10.0f);
            drawGlow (g, tab.getCentre(), 70.0f, C, 0.18f);
            seamDrawn (g, juce::Rectangle<float> (34, 30).withCentre ({ tab.getX() + 42, tab.getCentreY() }), C.brighter (0.2f), ht * (1.0 - out), v == 1);
            g.setColour (C.brighter (0.25f)); g.setFont (body (17.0f, true)); g.drawText ("Stitch", (int) tab.getX() + 70, (int) tab.getY(), 120, (int) tab.getHeight(), juce::Justification::centredLeft);
            g.setColour (text()); g.setFont (body (13.5f, true)); g.drawText (v == 0 ? "1  solid seam, sliding" : "5  dashed seam, two colours, sliding", cell.withTop (cell.getBottom() - 34).toNearestInt(), juce::Justification::centred);
        }
    });
    // blend: all ten, rest then hovered (moving)
    frames ("blendgif", 180, 1440, 330, [&] (juce::Graphics& g, double t)
    {
        const double ht = t < 0.6 ? 0.0 : t - 0.6;
        for (int i = 0; i < 10; ++i)
        {
            const int col = i % 5, row = i / 5;
            auto cell = juce::Rectangle<float> (20.0f + col * 284.0f, 12.0f + row * 158.0f, 270.0f, 148.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 14.0f);
            const float hov = (float) ease (ht / 0.25);
            drawGlow (g, cell.getCentre().translated (0, -12), 70.0f, juce::Colours::white, 0.1f * hov);
            blend[(size_t) i].second (g, juce::Rectangle<float> (100, 86).withCentre (cell.getCentre().translated (0, -14)), juce::Colours::white.withAlpha (0.8f + 0.2f * hov), ht);
            g.setColour (text()); g.setFont (body (12.0f, true)); g.drawText (blend[(size_t) i].first, cell.withTop (cell.getBottom() - 30).toNearestInt(), juce::Justification::centred);
        }
    });
    frames ("fxgif", 150, 1440, 330, [&] (juce::Graphics& g, double t)
    {
        const double ht = t < 0.5 ? 0.0 : (t > 4.2 ? juce::jmax (0.0, 0.3 * (1.0 - (t - 4.2) / 0.3)) : t - 0.5);
        for (int i = 0; i < 10; ++i)
        {
            const int col = i % 5, row = i / 5;
            auto cell = juce::Rectangle<float> (20.0f + col * 284.0f, 12.0f + row * 158.0f, 270.0f, 148.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 14.0f);
            const float hv = (float) ease (juce::jmin (ht, 0.3) / 0.3);
            drawGlow (g, cell.getCentre().translated (0, -12), 70.0f * (1.0f + 0.12f * hv), juce::Colours::white, 0.1f * hv);
            const float sz = 86.0f * (1.0f + 0.08f * hv);
            fx[(size_t) i].second (g, juce::Rectangle<float> (sz, sz).withCentre (cell.getCentre().translated (0, -14)), juce::Colours::white.withAlpha (0.8f + 0.2f * hv), ht);
            g.setColour (text()); g.setFont (body (12.0f, true)); g.drawText (fx[(size_t) i].first, cell.withTop (cell.getBottom() - 30).toNearestInt(), juce::Justification::centred);
        }
    });
    // preset: three fading + dots, and the same with the light running out on hover
    frames ("presetgif", 210, 760, 300, [&] (juce::Graphics& g, double t)
    {
        auto step = [&] (double at) { return (float) ease ((t - at) / 0.32); };
        const float pos = step (0.9) + step (1.9) - step (3.2) - step (5.6);
        const float hovR = (float) (ease ((t - 0.4) / 0.2) * (1.0 - ease ((t - 2.5) / 0.2)));
        const float hovL = (float) (ease ((t - 2.6) / 0.2) * (1.0 - ease ((t - 4.4) / 0.2)) + ease ((t - 5.2) / 0.2) * (1.0 - ease ((t - 6.4) / 0.2)));
        auto press = [&] (double at) { const double u = (t - at) / 0.18; return u < 0 || u > 1 ? 0.0f : (float) std::sin (u * juce::MathConstants<double>::pi); };
        const float nR = press (0.9) + press (1.9), nL = press (3.2) + press (5.6);
        for (int v = 0; v < 2; ++v)
        {
            auto cell = juce::Rectangle<float> (20.0f + v * 370.0f, 20.0f, 350.0f, 260.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            auto bar = juce::Rectangle<float> (cell.getX() + 25, cell.getY() + 70, 300, 80);
            g.setColour (field()); g.fillRoundedRectangle (bar, 12.0f);
            chevrons (g, bar, juce::Colours::white.withAlpha (0.75f), 3, true, hovL, hovR, nL, nR, t, v == 1);
            presetName (g, bar, pos, juce::Colours::white, 18.0f);
            pager (g, bar, juce::Colours::white, pos, 0);
            const float mx = hovR > hovL ? bar.getRight() - bar.getWidth() * 0.1f + 6 : (hovL > 0 ? bar.getX() + bar.getWidth() * 0.1f + 6 : bar.getCentreX()), my = bar.getCentreY() + 8;
            if (hovR > 0.05f || hovL > 0.05f)
            {
                juce::Path ptr; ptr.startNewSubPath (mx, my); ptr.lineTo (mx, my + 16); ptr.lineTo (mx + 4.5f, my + 12); ptr.lineTo (mx + 11, my + 12); ptr.closeSubPath();
                g.setColour (juce::Colours::white.withAlpha (0.9f)); g.fillPath (ptr); g.setColour (juce::Colours::black.withAlpha (0.6f)); g.strokePath (ptr, juce::PathStrokeType (1.0f));
            }
            g.setColour (text()); g.setFont (body (14.0f, true));
            g.drawText (v == 0 ? "3  three fading + dots" : "4  three fading, light runs out on hover", cell.withTop (cell.getBottom() - 40).toNearestInt(), juce::Justification::centred);
        }
    });
    std::cout << "round 4 -> " << dir.getFullPathName() << std::endl;
    return 0;
}

// ---- Icon round 5: real kick + 808 stitches (sliding seam), slow neon blend (scan / two into one), rack lights, stacking ADSR, slow preset light ----
static void neonStroke (juce::Graphics& g, const juce::Path& p, juce::Colour c, float w, float glow)
{
    if (glow > 0.0f)
    {
        g.setColour (c.withAlpha (0.08f * glow)); g.strokePath (p, strk (juce::jmin (w * 5.0f, w + 9.0f)));
        g.setColour (c.withAlpha (0.16f * glow)); g.strokePath (p, strk (juce::jmin (w * 2.8f, w + 4.5f)));
    }
    g.setColour (c); g.strokePath (p, strk (w));
}
static int iconExplore5 (const juce::String& outDir, int phase)
{
    using namespace ss::ui;
    juce::File dir (outDir); dir.createDirectory();
    setLook (4);
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    const auto A = lookColour (soundColours().a), B = lookColour (soundColours().b), C = lookColour (soundColours().c);
    const float k = 2.0f, PI = juce::MathConstants<float>::pi, PI2 = juce::MathConstants<float>::twoPi;
    auto save = [&] (const juce::Image& im, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat p; p.writeImageToStream (im, o); };
    auto ease = [] (double t) { t = juce::jlimit (0.0, 1.0, t); return t * t * (3.0 - 2.0 * t); };
    auto tA = [&] (juce::Colour c) { return c.interpolatedWith (A, 0.45f); };
    auto tB = [&] (juce::Colour c) { return c.interpolatedWith (B, 0.45f); };

    // ================= STITCH: a real kick (pitch drops fast, a click at the front) into an 808 (long, low, fading) =================
    // the kick over u 0..1: about 3.5 cycles, its pitch sweeping down, loud and decaying
    auto kickV = [] (float u, float cyc = 3.6f) { const float ph = cyc * (0.55f * u + 0.45f * (1.0f - std::exp (-u * 4.0f)) / (1.0f - std::exp (-4.0f))); return std::sin (ph * juce::MathConstants<float>::twoPi) * (1.0f - 0.45f * u) + (u < 0.04f ? 0.25f * (1.0f - u / 0.04f) : 0.0f); };
    auto e808 = [] (float u, float cyc, float ph) { return std::sin ((u * cyc + ph) * juce::MathConstants<float>::twoPi) * 0.55f * (1.0f - 0.55f * u); };
    // where the seam sits: still at rest, sliding back and forth when hovered
    auto seamAt = [&] (double t) { const double hv = ease (t / 0.3); return 0.42f + (float) (hv * 0.12 * std::sin (juce::jmax (0.0, t - 0.3) * PI2 / 2.6)); };
    struct Kit { float x0, xs, x1, y, amp; };
    auto kit = [&] (juce::Rectangle<float> r, double t) { return Kit { r.getX() + r.getWidth() * 0.04f, r.getX() + r.getWidth() * seamAt (t), r.getRight() - r.getWidth() * 0.04f, r.getCentreY(), r.getHeight() * 0.42f }; };
    auto kickPath = [&] (const Kit& q) { return fnPath (q.x0, q.xs, q.y, q.amp, [&] (float u) { return kickV (u); }, 120); };
    auto bassPath = [&] (const Kit& q, double t) { const float w = (q.x1 - q.xs) / (q.x1 - q.x0); return fnPath (q.xs, q.x1, q.y, q.amp, [&] (float u) { return e808 (u, 2.2f * w, (float) (t * 0.15)); }, 120); };
    auto mirrorFill = [&] (float x0, float x1, float y, float amp, std::function<float (float)> env)
    {
        juce::Path p; p.startNewSubPath (x0, y);
        for (int i = 0; i <= 60; ++i) { const float u = (float) i / 60.0f; p.lineTo (x0 + (x1 - x0) * u, y - env (u) * amp); }
        for (int i = 60; i >= 0; --i) { const float u = (float) i / 60.0f; p.lineTo (x0 + (x1 - x0) * u, y + env (u) * amp); }
        p.closeSubPath(); return p;
    };
    auto solidSeam = [&] (juce::Graphics& g, juce::Rectangle<float> r, float x, juce::Colour c, float w) { g.setColour (c); g.drawLine (x, r.getY() + r.getHeight() * 0.04f, x, r.getBottom() - r.getHeight() * 0.04f, w); };
    auto dashSeam = [&] (juce::Graphics& g, juce::Rectangle<float> r, float x, juce::Colour c, double t)
    {
        juce::Path l; l.startNewSubPath (x, r.getY() - 6); l.lineTo (x, r.getBottom() + 6);
        juce::Path d; const float dash[] { 3.0f, 3.0f }; juce::PathStrokeType (1.6f).createDashedStroke (d, l, dash, 2);
        juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (r.toNearestInt());
        g.setColour (c); g.fillPath (d, juce::AffineTransform::translation (0, std::fmod ((float) t * 8.0f, 6.0f)));   // the dashes run slowly down
    };
    std::vector<std::pair<juce::String, IconFn>> stitch {
        { "1  kick + 808, solid seam", [&] (auto& g, auto r, auto c, double t) { const auto q = kit (r, t); const float w = r.getWidth() * 0.04f;
            g.setColour (tA (c)); g.strokePath (kickPath (q), strk (w)); g.setColour (tB (c)); g.strokePath (bassPath (q, t), strk (w)); solidSeam (g, r, q.xs, c, r.getWidth() * 0.032f); } },
        { "2  kick + 808, dashed seam", [&] (auto& g, auto r, auto c, double t) { const auto q = kit (r, t); const float w = r.getWidth() * 0.04f;
            g.setColour (A.interpolatedWith (c, 0.25f)); g.strokePath (kickPath (q), strk (w)); g.setColour (B.interpolatedWith (c, 0.25f)); g.strokePath (bassPath (q, t), strk (w)); dashSeam (g, r, q.xs, c, t); } },
        { "3  filled kick, line 808", [&] (auto& g, auto r, auto c, double t) { const auto q = kit (r, t);
            g.setColour (tA (c).withAlpha (0.85f)); g.fillPath (mirrorFill (q.x0, q.xs, q.y, q.amp, [] (float u) { return (u < 0.04f ? u / 0.04f : 1.0f) * (1.0f - 0.5f * u); }));
            g.setColour (tB (c)); g.strokePath (bassPath (q, t), strk (r.getWidth() * 0.04f)); solidSeam (g, r, q.xs, c, 1.8f); } },
        { "4  both filled, like a clip", [&] (auto& g, auto r, auto c, double t) { const auto q = kit (r, t);
            g.setColour (tA (c).withAlpha (0.85f)); g.fillPath (mirrorFill (q.x0, q.xs, q.y, q.amp, [] (float u) { return (u < 0.04f ? u / 0.04f : 1.0f) * (1.0f - 0.45f * u); }));
            g.setColour (tB (c).withAlpha (0.85f)); g.fillPath (mirrorFill (q.xs, q.x1, q.y, q.amp, [] (float u) { return 0.55f * (1.0f - 0.7f * u); }));
            solidSeam (g, r, q.xs, c, 1.8f); } },
        { "5  waveform inside its outline", [&] (auto& g, auto r, auto c, double t) { const auto q = kit (r, t);
            g.setColour (tA (c).withAlpha (0.3f)); g.fillPath (mirrorFill (q.x0, q.xs, q.y, q.amp * 1.05f, [] (float u) { return 1.0f - 0.45f * u; }));
            g.setColour (tB (c).withAlpha (0.3f)); g.fillPath (mirrorFill (q.xs, q.x1, q.y, q.amp * 1.05f, [] (float u) { return 0.55f * (1.0f - 0.55f * u); }));
            g.setColour (tA (c)); g.strokePath (kickPath (q), strk (r.getWidth() * 0.03f)); g.setColour (tB (c)); g.strokePath (bassPath (q, t), strk (r.getWidth() * 0.03f));
            solidSeam (g, r, q.xs, c, 1.6f); } },
        { "6  one line, colour turns at a glowing dot", [&] (auto& g, auto r, auto c, double t) { const auto q = kit (r, t); const float w = r.getWidth() * 0.042f;
            g.setColour (tA (c)); g.strokePath (kickPath (q), strk (w)); g.setColour (tB (c)); g.strokePath (bassPath (q, t), strk (w));
            drawGlow (g, { q.xs, q.y }, r.getWidth() * 0.2f, c, 0.3f); g.setColour (c); g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.09f, r.getWidth() * 0.09f).withCentre ({ q.xs, q.y })); } },
        { "7  bars, colour split at the seam", [&] (auto& g, auto r, auto c, double t) { const auto q = kit (r, t); const int n = 16;
            for (int i = 0; i < n; ++i)
            {
                const float u = ((float) i + 0.5f) / (float) n, x = q.x0 + (q.x1 - q.x0) * u, ku = (x - q.x0) / (q.xs - q.x0), bu = (x - q.xs) / (q.x1 - q.xs);
                const bool kickPart = x < q.xs; const float h = kickPart ? (1.0f - 0.45f * ku) * (0.75f + 0.25f * std::abs (std::sin (ku * 9.0f))) : 0.55f * (1.0f - 0.6f * bu);
                g.setColour (kickPart ? tA (c) : tB (c)); g.fillRoundedRectangle (juce::Rectangle<float> ((q.x1 - q.x0) / (float) n * 0.55f, q.amp * 2.0f * h).withCentre ({ x, q.y }), 1.5f);
            }
            solidSeam (g, r, q.xs, c, 1.8f); } },
        { "8  crossfade X at the seam", [&] (auto& g, auto r, auto c, double t) { const auto q = kit (r, t); const float w = r.getWidth() * 0.04f, xf = r.getWidth() * 0.06f;
            g.setColour (tA (c)); g.strokePath (kickPath (q), strk (w)); g.setColour (tB (c)); g.strokePath (bassPath (q, t), strk (w));
            g.setColour (c.withAlpha (0.8f)); g.drawLine (q.xs - xf, r.getY() + r.getHeight() * 0.08f, q.xs + xf, r.getBottom() - r.getHeight() * 0.08f, 1.4f); g.drawLine (q.xs - xf, r.getBottom() - r.getHeight() * 0.08f, q.xs + xf, r.getY() + r.getHeight() * 0.08f, 1.4f); } },
        { "9  seam with markers top and bottom", [&] (auto& g, auto r, auto c, double t) { const auto q = kit (r, t); const float w = r.getWidth() * 0.04f, m = r.getWidth() * 0.06f;
            g.setColour (tA (c)); g.strokePath (kickPath (q), strk (w)); g.setColour (tB (c)); g.strokePath (bassPath (q, t), strk (w));
            g.setColour (c.withAlpha (0.6f)); g.drawLine (q.xs, r.getY() + m, q.xs, r.getBottom() - m, 1.2f);
            g.setColour (c); juce::Path tri; tri.addTriangle (q.xs - m, r.getY(), q.xs + m, r.getY(), q.xs, r.getY() + m * 1.2f); tri.addTriangle (q.xs - m, r.getBottom(), q.xs + m, r.getBottom(), q.xs, r.getBottom() - m * 1.2f); g.fillPath (tri); } },
        { "10  kick bright, 808 glowing tail", [&] (auto& g, auto r, auto c, double t) { const auto q = kit (r, t); const float w = r.getWidth() * 0.04f;
            g.setColour (tA (c)); g.strokePath (kickPath (q), strk (w));
            neonStroke (g, bassPath (q, t), tB (c), w, 1.0f);
            solidSeam (g, r, q.xs, c, r.getWidth() * 0.03f); } },
    };

    // ================= BLEND: back to round 3's 7 (wavetable scanning line) and 10 (two waves becoming one), slower, neon =================
    // slow: a full scan takes ~4 s; the lit frame has a neon glow and the ones it leaves fade back slowly, like a sign cooling
    auto scanFrames = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t, int nf, bool line, bool mutate)
    {
        const float s = t > 0 ? (float) std::fmod (t * (double) nf / 4.0, (double) nf) : 0.0f;
        for (int f = nf - 1; f >= 0; --f)
        {
            // how lit this frame is: full when the scan is on it, then a slow tail fading back (behind the scan)
            float d = s - (float) f; if (d < 0) d += (float) nf;
            const float lit = t > 0 ? (d < 1.0f ? 1.0f - 0.3f * d : juce::jmax (0.0f, 0.7f * (1.0f - (d - 1.0f) / 2.2f))) : (f == 0 ? 1.0f : 0.0f);
            const float o = (float) f * r.getWidth() * 0.055f;
            const float m = (float) f * 0.6f + (mutate ? (float) t * 0.25f : 0.0f);
            const auto p = morphP (r.getX() + r.getWidth() * 0.02f + o, r.getRight() - r.getWidth() * 0.24f + o, r.getCentreY() + r.getHeight() * 0.14f - o, r.getHeight() * 0.2f, 1.0f, m);
            const auto col = c.withAlpha (0.18f + 0.82f * lit).interpolatedWith (C.brighter (0.3f), 0.45f * lit);
            neonStroke (g, p, col, r.getWidth() * (0.024f + 0.014f * lit), lit);
        }
        if (line && t > 0)
        {
            const float x = r.getX() + r.getWidth() * (0.06f + 0.7f * (float) std::fmod (t / 4.0, 1.0));
            g.setColour (C.withAlpha (0.5f)); g.drawLine (x, r.getBottom() - r.getHeight() * 0.04f, x + r.getWidth() * 0.22f, r.getY() + r.getHeight() * 0.2f, 1.4f);
        }
    };
    // two waves into one: slow scroll, a clean curved join, the result glows and its glow breathes slowly
    auto twoIntoOne = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t, int style)
    {
        const float x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.06f, mid = x0 + (x1 - x0) * 0.42f;
        const float ph = (float) (t * 0.25), m = 0.8f + (float) (t * 0.35);
        const float yA = r.getCentreY() - r.getHeight() * 0.2f, yB = r.getCentreY() + r.getHeight() * 0.2f, ja = mid + r.getWidth() * 0.09f;
        const float breathe = t > 0 ? 0.55f + 0.45f * std::sin ((float) t * PI2 / 3.0f) : 0.6f;
        float aA = 1.0f, aB = 1.0f;
        if (style == 2 && t > 0) { aA = 0.5f + 0.5f * std::sin ((float) t * PI2 / 3.0f); aB = 1.5f - aA; }
        g.setColour (A.interpolatedWith (c, 0.3f).withAlpha (aA)); g.strokePath (morphP (x0, mid, yA, r.getHeight() * 0.12f, 1.0f, 0.0f, ph), strk (r.getWidth() * (style == 1 ? 0.026f : 0.035f)));
        g.setColour (B.interpolatedWith (c, 0.3f).withAlpha (aB)); g.strokePath (morphP (x0, mid, yB, r.getHeight() * 0.12f, 1.0f, 1.0f, ph), strk (r.getWidth() * (style == 1 ? 0.026f : 0.035f)));
        g.setColour (c.withAlpha (0.4f));
        if (style == 0) { g.drawLine (mid + 2, yA, ja, r.getCentreY(), 1.2f); g.drawLine (mid + 2, yB, ja, r.getCentreY(), 1.2f); }
        else { juce::Path j; j.startNewSubPath (mid + 1, yA); j.quadraticTo (ja - 2, yA, ja, r.getCentreY()); j.startNewSubPath (mid + 1, yB); j.quadraticTo (ja - 2, yB, ja, r.getCentreY()); g.strokePath (j, strk (1.2f)); }
        neonStroke (g, morphP (ja, x1, r.getCentreY(), r.getHeight() * 0.3f, 1.0f, m, ph), C.interpolatedWith (c, 0.3f), r.getWidth() * 0.045f, breathe);
    };
    std::vector<std::pair<juce::String, IconFn>> blend {
        { "1  scan (7): slow, neon fading back", [&] (auto& g, auto r, auto c, double t) { scanFrames (g, r, c, t, 5, false, false); } },
        { "2  scan + slow scan line", [&] (auto& g, auto r, auto c, double t) { scanFrames (g, r, c, t, 5, true, false); } },
        { "3  scan, frames slowly reshaping", [&] (auto& g, auto r, auto c, double t) { scanFrames (g, r, c, t, 6, false, true); } },
        { "4  two into one (10): slow, neon", [&] (auto& g, auto r, auto c, double t) { twoIntoOne (g, r, c, t, 0); } },
        { "5  two into one, thin inputs, curved join", [&] (auto& g, auto r, auto c, double t) { twoIntoOne (g, r, c, t, 1); } },
        { "6  two into one, inputs take turns", [&] (auto& g, auto r, auto c, double t) { twoIntoOne (g, r, c, t, 2); } },
    };

    // ================= FX: the rack, 3 and 4 units, slower lights =================
    auto rack = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t, int n, bool soft)
    {
        for (int i = 0; i < n; ++i)
        {
            const float uh = r.getHeight() * (0.8f / (float) n) * 0.82f;
            const auto u = juce::Rectangle<float> (r.getWidth() * 0.78f, uh).withCentre ({ r.getCentreX(), r.getY() + r.getHeight() * (0.1f + 0.8f * ((float) i + 0.5f) / (float) n) });
            g.setColour (c.withAlpha (0.85f)); g.drawRoundedRectangle (u, 3.0f, 1.5f);
            // the light: a slow chase down the rack (one unit at a time, ~0.7 s each), or a soft breathing glow
            float lvl;
            if (t <= 0) lvl = i == 0 ? 1.0f : 0.25f;
            else if (! soft) { float d = std::fmod ((float) t / 0.7f, (float) n) - (float) i; if (d < 0) d += (float) n; lvl = d < 1.0f ? (float) ease (d / 0.25) * (1.0f - (float) ease ((d - 0.75) / 0.25)) : 0.0f; lvl = 0.2f + 0.8f * lvl; }
            else lvl = 0.25f + 0.75f * (0.5f + 0.5f * std::sin ((float) t * PI2 / 2.2f - (float) i * 1.1f));
            const auto lp = juce::Point<float> (u.getX() + u.getWidth() * 0.14f, u.getCentreY());
            drawGlow (g, lp, r.getWidth() * 0.12f, C, 0.4f * lvl);
            g.setColour (c.withAlpha (0.3f).interpolatedWith (C.brighter (0.4f), lvl)); g.fillEllipse (juce::Rectangle<float> (uh * 0.36f, uh * 0.36f).withCentre (lp));
            g.setColour (c.withAlpha (0.6f)); g.drawLine (u.getX() + u.getWidth() * 0.3f, u.getCentreY(), u.getRight() - u.getWidth() * 0.1f, u.getCentreY(), 1.4f);
        }
    };
    std::vector<std::pair<juce::String, IconFn>> fx {
        { "1  rack, 3 units, slow chase", [&] (auto& g, auto r, auto c, double t) { rack (g, r, c, t, 3, false); } },
        { "2  rack, 4 units, slow chase", [&] (auto& g, auto r, auto c, double t) { rack (g, r, c, t, 4, false); } },
        { "3  rack, 3 units, soft breathing", [&] (auto& g, auto r, auto c, double t) { rack (g, r, c, t, 3, true); } },
        { "4  rack, 4 units, soft breathing", [&] (auto& g, auto r, auto c, double t) { rack (g, r, c, t, 4, true); } },
    };

    // ================= INSTRUMENT: four bars + stacked envelopes; hovered = copies stack up behind =================
    auto stackBehind = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t, std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour)> draw)
    {
        const float hv = (float) ease (t / 0.35);
        for (int kk = 2; kk >= 1; --kk)
            if (hv > 0) draw (g, r.translated ((float) kk * r.getWidth() * 0.07f * hv, -(float) kk * r.getHeight() * 0.07f * hv), c.withAlpha ((kk == 2 ? 0.22f : 0.42f) * hv));
        draw (g, r, c);
    };
    auto bars4 = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, int style)
    {
        const float h[] { 1.0f, 0.62f, 0.62f, 0.28f }, wd[] { 0.13f, 0.17f, 0.3f, 0.2f };
        const auto b = r.reduced (r.getWidth() * 0.12f, r.getHeight() * 0.18f);
        float x = b.getX(); const float sum = 0.8f;
        for (int i = 0; i < 4; ++i)
        {
            const float bw = style == 2 ? b.getWidth() * 0.2f : b.getWidth() * wd[i] / sum;
            const auto bar = juce::Rectangle<float> (x, b.getBottom() - b.getHeight() * h[i], bw - (style == 2 ? b.getWidth() * 0.07f : 2.5f), b.getHeight() * h[i]);
            g.setColour (c.withAlpha (c.getFloatAlpha() * (0.5f + 0.17f * (float) (3 - i))));
            if (style == 1) g.fillRoundedRectangle (bar, bar.getWidth() * 0.45f); else g.fillRoundedRectangle (bar, 2.0f);
            x += style == 2 ? b.getWidth() * 0.27f : bw;
        }
        if (style == 3)
        {
            juce::Path e; e.startNewSubPath (b.getX(), b.getBottom()); e.lineTo (b.getX() + b.getWidth() * 0.06f, b.getY() - 4);
            e.lineTo (b.getX() + b.getWidth() * 0.3f, b.getBottom() - b.getHeight() * 0.62f - 4); e.lineTo (b.getX() + b.getWidth() * 0.7f, b.getBottom() - b.getHeight() * 0.62f - 4); e.lineTo (b.getRight(), b.getBottom());
            g.setColour (C.brighter (0.4f).withAlpha (c.getFloatAlpha())); g.strokePath (e, strk (1.8f));
        }
    };
    auto envCurve = [&] (juce::Rectangle<float> b, float a, float s)
    {
        juce::Path p; p.startNewSubPath (b.getX(), b.getBottom());
        p.quadraticTo (b.getX() + b.getWidth() * a * 0.2f, b.getY() + b.getHeight() * 0.1f, b.getX() + b.getWidth() * a, b.getY());
        p.quadraticTo (b.getX() + b.getWidth() * (a + 0.05f), b.getY() + b.getHeight() * (1.0f - s), b.getX() + b.getWidth() * (a + 0.2f), b.getY() + b.getHeight() * (1.0f - s));
        p.lineTo (b.getX() + b.getWidth() * 0.72f, b.getY() + b.getHeight() * (1.0f - s));
        p.quadraticTo (b.getX() + b.getWidth() * 0.8f, b.getBottom(), b.getRight(), b.getBottom());
        return p;
    };
    std::vector<std::pair<juce::String, IconFn>> adsr {
        { "1  four bars (stage widths)", [&] (auto& g, auto r, auto c, double t) { stackBehind (g, r, c, t, [&] (auto& g2, auto rr, auto cc) { bars4 (g2, rr, cc, 0); }); } },
        { "2  four bars, rounded", [&] (auto& g, auto r, auto c, double t) { stackBehind (g, r, c, t, [&] (auto& g2, auto rr, auto cc) { bars4 (g2, rr, cc, 1); }); } },
        { "3  four even bars", [&] (auto& g, auto r, auto c, double t) { stackBehind (g, r, c, t, [&] (auto& g2, auto rr, auto cc) { bars4 (g2, rr, cc, 2); }); } },
        { "4  four bars + the envelope over them", [&] (auto& g, auto r, auto c, double t) { stackBehind (g, r, c, t, [&] (auto& g2, auto rr, auto cc) { bars4 (g2, rr, cc, 3); }); } },
        { "5  three envelopes stacked (spread on hover)", [&] (auto& g, auto r, auto c, double t) {
            const float hv = (float) ease (t / 0.35);
            for (int i = 2; i >= 0; --i)
            {
                const float sp = 4.0f + 4.0f * hv;
                g.setColour (c.withAlpha (i == 0 ? c.getFloatAlpha() : c.getFloatAlpha() * (0.35f + 0.1f * hv)));
                g.strokePath (envCurve (r.reduced (r.getWidth() * 0.12f, r.getHeight() * 0.2f).translated ((float) i * sp, -(float) i * sp), 0.14f + 0.05f * (float) i, 0.45f + 0.1f * (float) i), strk (r.getWidth() * (i == 0 ? 0.04f : 0.025f)));
            } } },
        { "6  one envelope, copies stack up", [&] (auto& g, auto r, auto c, double t) { stackBehind (g, r, c, t, [&] (auto& g2, auto rr, auto cc) { g2.setColour (cc); g2.strokePath (envCurve (rr.reduced (rr.getWidth() * 0.12f, rr.getHeight() * 0.22f), 0.16f, 0.5f), strk (rr.getWidth() * 0.04f)); }); } },
        { "7  filled envelope, copies stack up", [&] (auto& g, auto r, auto c, double t) { stackBehind (g, r, c, t, [&] (auto& g2, auto rr, auto cc) { auto p = envCurve (rr.reduced (rr.getWidth() * 0.12f, rr.getHeight() * 0.22f), 0.16f, 0.5f); p.closeSubPath(); g2.setColour (cc.withMultipliedAlpha (0.85f)); g2.fillPath (p); }); } },
        { "8  bars inside an envelope outline", [&] (auto& g, auto r, auto c, double t) { stackBehind (g, r, c, t, [&] (auto& g2, auto rr, auto cc) {
            const auto b = rr.reduced (rr.getWidth() * 0.12f, rr.getHeight() * 0.2f); auto p = envCurve (b, 0.14f, 0.55f);
            g2.setColour (cc); g2.strokePath (p, strk (rr.getWidth() * 0.03f));
            for (int i = 0; i < 7; ++i) { const float u = ((float) i + 0.5f) / 7.0f, x = b.getX() + b.getWidth() * u;
                const float v = u < 0.14f ? u / 0.14f : u < 0.34f ? 1.0f - 0.45f * (u - 0.14f) / 0.2f : u < 0.72f ? 0.55f : 0.55f * (1.0f - (u - 0.72f) / 0.28f);
                g2.setColour (cc.withMultipliedAlpha (0.55f)); g2.fillRoundedRectangle (juce::Rectangle<float> (b.getWidth() * 0.07f, b.getHeight() * v * 0.85f).withBottomY (b.getBottom()).withCentre ({ x, b.getBottom() - b.getHeight() * v * 0.425f }), 1.5f); } }); } },
    };

    // ================= sheet =================
    auto sheet = [&] (const juce::String& title, const juce::String& word, const std::vector<std::pair<juce::String, IconFn>>& icons, double hoverT, const juce::String& file)
    {
        const int cols = juce::jmin (5, (int) icons.size()), rows = ((int) icons.size() + cols - 1) / cols;
        const int W = 40 + cols * 276 + 24, H = 66 + rows * 312 + 10;
        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
        g.fillAll (page());
        g.setColour (text()); g.setFont (heading (22.0f)); g.drawText (title, 40, 20, W - 60, 30, juce::Justification::left);
        for (size_t i = 0; i < icons.size(); ++i)
        {
            const int col = (int) i % cols, row = (int) i / cols;
            auto cell = juce::Rectangle<float> (40.0f + col * 276.0f, 66.0f + row * 312.0f, 256.0f, 292.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            auto rest = juce::Rectangle<float> (cell.getX() + 22, cell.getY() + 26, 90, 90), hov = rest.translated (122, 0);
            icons[i].second (g, rest.reduced (10), juce::Colours::white.withAlpha (0.8f), 0.0);
            drawGlow (g, hov.getCentre(), 62.0f, juce::Colours::white, 0.12f);
            icons[i].second (g, hov.reduced (4), juce::Colours::white, hoverT);
            g.setColour (dim()); g.setFont (mono (11.0f));
            g.drawText ("as it sits", rest.withY (rest.getBottom() + 2).withHeight (16).toNearestInt(), juce::Justification::centred);
            g.drawText ("hovered", hov.withY (hov.getBottom() + 2).withHeight (16).toNearestInt(), juce::Justification::centred);
            auto tab = juce::Rectangle<float> (cell.getX() + 22, cell.getY() + 150, 212, 50);
            g.setColour (field()); g.fillRoundedRectangle (tab, 10.0f);
            drawGlow (g, tab.getCentre(), 70.0f, C, 0.18f);
            icons[i].second (g, juce::Rectangle<float> (32, 30).withCentre ({ tab.getX() + 46, tab.getCentreY() }), C.brighter (0.2f), 0.0);
            g.setColour (C.brighter (0.25f)); g.setFont (body (17.0f, true)); g.drawText (word, (int) tab.getX() + 72, (int) tab.getY(), 140, (int) tab.getHeight(), juce::Justification::centredLeft);
            g.setColour (text()); g.setFont (body (13.5f, true));
            g.drawFittedText (icons[i].first, cell.withTop (cell.getBottom() - 74).reduced (12, 8).toNearestInt(), juce::Justification::centred, 2);
        }
        save (im, dir.getChildFile (file));
    };
    if (phase == 5) sheet ("Stitch: a real kick into an 808 (hovered: the seam slides, see the GIF)", "Stitch", stitch, 1.2, "1 Stitch kick into 808.png");
    if (phase == 5) sheet ("Blend: back to 7 (scan) and 10 (two into one), slower, neon", "Blend", blend, 1.3, "2 Blend neon.png");
    if (phase == 5) sheet ("FX: the rack, slower lights", "FX", fx, 0.9, "3 FX rack slow.png");
    if (phase == 5) sheet ("Instrument: four bars + stacked envelopes (hovered: copies stack behind)", "Instrument", adsr, 1.0, "4 Instrument bars and stacks.png");

    // ================= GIFs =================
    auto frames = [&] (const juce::String& name, int n, int w, int h, std::function<void (juce::Graphics&, double)> draw)
    {
        auto fdir = dir.getChildFile (name); fdir.deleteRecursively(); fdir.createDirectory();
        const float kk = 1.5f;
        for (int fr = 0; fr < n; ++fr)
        {
            juce::Image im (juce::Image::ARGB, (int) (w * kk), (int) (h * kk), true);
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (kk));
            g.fillAll (page());
            draw (g, fr / 30.0);
            save (im, fdir.getChildFile ("f_" + juce::String (fr).paddedLeft ('0', 4) + ".png"));
        }
    };
    // a grid of cells: rest, hover on (time runs), hover off near the end
    auto gridGif = [&] (const juce::String& name, const std::vector<std::pair<juce::String, IconFn>>& icons, int cols, double len, float iconW, float iconH)
    {
        const int rows = ((int) icons.size() + cols - 1) / cols;
        const int W = 20 + cols * 284, H = 12 + rows * 158 + 4;
        frames (name, (int) (len * 30), W, H, [&] (juce::Graphics& g, double t)
        {
            const double off = ease ((t - (len - 0.8)) / 0.4);
            const double ht = t < 0.6 ? 0.0 : (t - 0.6) * (1.0 - off);
            const float hv = (float) (ease ((t - 0.6) / 0.3) * (1.0 - off));
            for (size_t i = 0; i < icons.size(); ++i)
            {
                const int col = (int) i % cols, row = (int) i / cols;
                auto cell = juce::Rectangle<float> (20.0f + col * 284.0f, 12.0f + row * 158.0f, 270.0f, 148.0f);
                g.setColour (card()); g.fillRoundedRectangle (cell, 14.0f);
                drawGlow (g, cell.getCentre().translated (0, -12), 72.0f * (1.0f + 0.12f * hv), juce::Colours::white, 0.1f * hv);
                const float sc = 1.0f + 0.08f * hv;
                icons[i].second (g, juce::Rectangle<float> (iconW * sc, iconH * sc).withCentre (cell.getCentre().translated (0, -14)), juce::Colours::white.withAlpha (0.8f + 0.2f * hv), ht);
                g.setColour (text()); g.setFont (body (12.0f, true)); g.drawText (icons[i].first, cell.withTop (cell.getBottom() - 30).toNearestInt(), juce::Justification::centred);
            }
            g.setColour (dim()); g.setFont (mono (10.0f)); g.drawText (t < 0.6 || off > 0.5 ? "as it sits" : "hovered", 22, 0, 200, 12, juce::Justification::left);
        });
    };
    if (phase == 5) gridGif ("stitchgif", stitch, 5, 7.0, 120, 86);
    if (phase == 5) gridGif ("blendgif", blend, 3, 9.0, 110, 86);
    if (phase == 5) gridGif ("fxgif", fx, 4, 7.0, 90, 90);
    if (phase == 5) gridGif ("adsrgif", adsr, 4, 4.0, 90, 90);

    // ================= preset: three fading chevrons, the light running out slowly (speeds and kinds) =================
    auto chev = [&] (juce::Graphics& g, float x, float y, float h, float d, float w) { juce::Path p; p.startNewSubPath (x - d * h * 0.35f, y - h * 0.7f); p.lineTo (x + d * h * 0.35f, y); p.lineTo (x - d * h * 0.35f, y + h * 0.7f); g.strokePath (p, strk (w)); };
    // kind: 0 run (period s), 1 breathe together, 2 one run then stay lit at the front
    auto chevs = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float hovL, float hovR, float nL, float nR, double tL, double tR, int kind, double period)
    {
        const float h = r.getHeight() * 0.2f, y = r.getCentreY() - 4.0f;
        for (int side = 0; side < 2; ++side)
        {
            const float d = side == 0 ? -1.0f : 1.0f, hv = side == 0 ? hovL : hovR, nd = side == 0 ? nL : nR;
            const double th = side == 0 ? tL : tR;
            const float x = (side == 0 ? r.getX() + r.getWidth() * 0.1f : r.getRight() - r.getWidth() * 0.1f) + d * nd * h * 0.6f;
            if (hv > 0) drawGlow (g, { x, y }, h * 3.2f * (1.0f + 0.15f * hv), juce::Colours::white, 0.14f * hv);
            const float sz = 1.0f + 0.12f * hv;
            for (int i = 0; i < 3; ++i)
            {
                float a = 0.35f + 0.65f * (float) (i + 1) / 3.0f, lit = 0.0f;
                if (hv > 0 && th > 0)
                {
                    if (kind == 0) { const float ph = (float) std::fmod (th / period, 1.0) * 4.0f - (float) i; lit = juce::jmax (0.0f, 1.0f - std::abs (ph - 0.5f) / 0.9f); }
                    else if (kind == 1) lit = 0.5f + 0.5f * std::sin ((float) (th / period) * PI2 - PI * 0.5f);
                    else { const float ph = (float) (th / period) * 4.0f - (float) i; lit = ph < 0 ? 0.0f : (i == 2 ? juce::jmin (1.0f, ph) : juce::jmax (0.0f, 1.0f - std::abs (ph - 0.5f) / 0.9f)); }
                    a = juce::jmax (a * (1.0f - 0.45f * hv), lit * hv);
                }
                g.setColour (c.brighter (0.3f * hv).withAlpha (juce::jlimit (0.0f, 1.0f, a)));
                chev (g, x + d * (float) (i - 2) * h * 0.45f * sz, y, h * 0.8f * sz, d, 1.4f);
            }
        }
    };
    const char* presetNames[] { "Init", "808 Slides", "Punch Kick", "Long Tail", "Grit" };
    auto presetName = [&] (juce::Graphics& g, juce::Rectangle<float> r, float pos, juce::Colour c, float size)
    {
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (r.reduced (r.getWidth() * 0.2f, 0).toNearestInt());
        const float slot = r.getWidth() * 0.5f;
        for (int i = 0; i < 5; ++i)
        {
            const float off = ((float) i - pos) * slot;
            if (std::abs (off) > slot * 1.2f) continue;
            g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, 1.0f - std::abs (off) / slot)));
            g.setFont (body (size, true)); g.drawText (presetNames[i], r.translated (off, -5.0f).toNearestInt(), juce::Justification::centred);
        }
    };
    auto dots = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float pos)
    {
        const int n = 5; const float y = r.getBottom() - 7.0f, gap = 10.0f, x0 = r.getCentreX() - gap * (float) (n - 1) * 0.5f, cx = x0 + gap * pos;
        const float frac = pos - std::floor (pos), stretch = 4.0f * std::sin (frac * PI);
        for (int i = 0; i < n; ++i) { g.setColour (c.withAlpha (0.28f)); g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ x0 + gap * (float) i, y })); }
        drawGlow (g, { cx, y }, 12.0f, C, 0.3f); g.setColour (C.brighter (0.5f)); g.fillRoundedRectangle (juce::Rectangle<float> (7.0f + stretch, 5.0f).withCentre ({ cx, y }), 2.5f);
    };
    struct Opt { const char* name; int kind; double period; };
    const Opt opts[] { { "A  run, 1.2 s", 0, 1.2 }, { "B  run, 1.8 s", 0, 1.8 }, { "C  run, 2.5 s", 0, 2.5 }, { "D  all three breathe, 2.4 s", 1, 2.4 }, { "E  one slow run, then the front stays lit", 2, 1.6 }, { "F  run, 1.8 s (thicker)", 0, 1.8 } };
    if (phase == 5) frames ("presetgif", 300, 1140, 560, [&] (juce::Graphics& g, double t)
    {
        // hover the right arrow for 4 s (click at 3.0), then the left for 4 s (click at 7.6)
        const float hovR = (float) (ease ((t - 0.4) / 0.2) * (1.0 - ease ((t - 4.6) / 0.2)));
        const float hovL = (float) (ease ((t - 5.0) / 0.2) * (1.0 - ease ((t - 9.4) / 0.2)));
        auto press = [&] (double at) { const double u = (t - at) / 0.18; return u < 0 || u > 1 ? 0.0f : (float) std::sin (u * juce::MathConstants<double>::pi); };
        const float pos = (float) ease ((t - 3.0) / 0.32) - (float) ease ((t - 7.6) / 0.32);
        for (int v = 0; v < 6; ++v)
        {
            auto cell = juce::Rectangle<float> (20.0f + (v % 3) * 370.0f, 20.0f + (v / 3) * 270.0f, 350.0f, 250.0f);
            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
            auto bar = juce::Rectangle<float> (cell.getX() + 25, cell.getY() + 70, 300, 80);
            g.setColour (field()); g.fillRoundedRectangle (bar, 12.0f);
            chevs (g, bar, juce::Colours::white.withAlpha (0.75f), hovL, hovR, press (7.6), press (3.0), t - 5.0, t - 0.4, opts[v].kind, opts[v].period);
            if (v == 5) chevs (g, bar.translated (0.4f, 0), juce::Colours::white.withAlpha (0.35f), hovL, hovR, press (7.6), press (3.0), t - 5.0, t - 0.4, opts[v].kind, opts[v].period);
            presetName (g, bar, pos, juce::Colours::white, 18.0f);
            dots (g, bar, juce::Colours::white, pos);
            g.setColour (text()); g.setFont (body (14.0f, true)); g.drawText (opts[v].name, cell.withTop (cell.getBottom() - 40).toNearestInt(), juce::Justification::centred);
        }
    });
        if (phase >= 6)
    {
        // ---------- stitch: crossfade X and seam markers, all with the glowing 808 tail ----------
        auto base = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t, bool kickGlow) -> Kit
        {
            const auto q = kit (r, t); const float w = r.getWidth() * 0.04f;
            if (kickGlow) neonStroke (g, kickPath (q), tA (c), w, 0.7f); else { g.setColour (tA (c)); g.strokePath (kickPath (q), strk (w)); }
            neonStroke (g, bassPath (q, t), tB (c), w, 1.0f);
            return q;
        };
        auto xMark = [&] (juce::Graphics& g, juce::Rectangle<float> r, float x, juce::Colour c, float half, float top, float bot, float w)
        { g.setColour (c); g.drawLine (x - half, top, x + half, bot, w); g.drawLine (x - half, bot, x + half, top, w); };
        auto markers = [&] (juce::Graphics& g, juce::Rectangle<float> r, float x, juce::Colour c, int style)
        {
            const float m = r.getWidth() * 0.06f;
            juce::Path p;
            if (style == 0) { p.addTriangle (x - m, r.getY(), x + m, r.getY(), x, r.getY() + m * 1.2f); p.addTriangle (x - m, r.getBottom(), x + m, r.getBottom(), x, r.getBottom() - m * 1.2f); g.setColour (c); g.fillPath (p); }
            else if (style == 1) { g.setColour (c); for (float y : { r.getY() + m * 0.6f, r.getBottom() - m * 0.6f }) g.fillEllipse (juce::Rectangle<float> (m * 1.3f, m * 1.3f).withCentre ({ x, y })); }
            else { g.setColour (c); for (float y : { r.getY() + m * 0.4f, r.getBottom() - m * 0.4f }) g.fillRoundedRectangle (juce::Rectangle<float> (m * 1.8f, m * 0.7f).withCentre ({ x, y }), m * 0.3f); }
        };
        std::vector<std::pair<juce::String, IconFn>> st6 {
            { "X1  crossfade X + glowing tail", [&] (auto& g, auto r, auto c, double t) { const auto q = base (g, r, c, t, false); xMark (g, r, q.xs, c.withAlpha (0.85f), r.getWidth() * 0.06f, r.getY() + r.getHeight() * 0.08f, r.getBottom() - r.getHeight() * 0.08f, 1.5f); } },
            { "X2  small X on the seam line", [&] (auto& g, auto r, auto c, double t) { const auto q = base (g, r, c, t, false);
                g.setColour (c.withAlpha (0.45f)); g.drawLine (q.xs, r.getY() + r.getHeight() * 0.04f, q.xs, r.getBottom() - r.getHeight() * 0.04f, 1.2f);
                xMark (g, r, q.xs, c, r.getWidth() * 0.05f, q.y - r.getWidth() * 0.06f, q.y + r.getWidth() * 0.06f, 1.8f); } },
            { "X3  the X as the two fades (curves)", [&] (auto& g, auto r, auto c, double t) { const auto q = base (g, r, c, t, false);
                const float h = r.getWidth() * 0.08f, top = r.getY() + r.getHeight() * 0.08f, bot = r.getBottom() - r.getHeight() * 0.08f;
                juce::Path out; out.startNewSubPath (q.xs - h, top); out.quadraticTo (q.xs + h * 0.2f, top, q.xs + h, bot);
                juce::Path in; in.startNewSubPath (q.xs - h, bot); in.quadraticTo (q.xs + h * 0.2f, bot, q.xs + h, top);
                g.setColour (tA (c).brighter (0.2f)); g.strokePath (out, strk (1.5f)); g.setColour (tB (c).brighter (0.2f)); g.strokePath (in, strk (1.5f)); } },
            { "X4  X with a glowing centre", [&] (auto& g, auto r, auto c, double t) { const auto q = base (g, r, c, t, false);
                xMark (g, r, q.xs, c.withAlpha (0.8f), r.getWidth() * 0.06f, r.getY() + r.getHeight() * 0.1f, r.getBottom() - r.getHeight() * 0.1f, 1.4f);
                drawGlow (g, { q.xs, q.y }, r.getWidth() * 0.16f, c, 0.35f); g.setColour (c); g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.07f, r.getWidth() * 0.07f).withCentre ({ q.xs, q.y })); } },
            { "X5  X, both sounds glowing", [&] (auto& g, auto r, auto c, double t) { const auto q = base (g, r, c, t, true); xMark (g, r, q.xs, c.withAlpha (0.85f), r.getWidth() * 0.06f, r.getY() + r.getHeight() * 0.08f, r.getBottom() - r.getHeight() * 0.08f, 1.5f); } },
            { "M1  markers + glowing tail", [&] (auto& g, auto r, auto c, double t) { const auto q = base (g, r, c, t, false);
                g.setColour (c.withAlpha (0.6f)); g.drawLine (q.xs, r.getY() + r.getWidth() * 0.06f, q.xs, r.getBottom() - r.getWidth() * 0.06f, 1.2f); markers (g, r, q.xs, c, 0); } },
            { "M2  round markers, dashed seam", [&] (auto& g, auto r, auto c, double t) { const auto q = base (g, r, c, t, false);
                dashSeam (g, r.reduced (0, r.getWidth() * 0.1f), q.xs, c.withAlpha (0.8f), t); markers (g, r, q.xs, c, 1); } },
            { "M3  markers + a glowing seam", [&] (auto& g, auto r, auto c, double t) { const auto q = base (g, r, c, t, false);
                juce::Path l; l.startNewSubPath (q.xs, r.getY() + r.getWidth() * 0.06f); l.lineTo (q.xs, r.getBottom() - r.getWidth() * 0.06f);
                neonStroke (g, l, c, 1.6f, 1.0f); markers (g, r, q.xs, c, 0); } },
            { "M4  markers only (no line)", [&] (auto& g, auto r, auto c, double t) { const auto q = base (g, r, c, t, false); markers (g, r, q.xs, c, 0); } },
            { "M5  markers + X", [&] (auto& g, auto r, auto c, double t) { const auto q = base (g, r, c, t, false);
                markers (g, r, q.xs, c, 2); xMark (g, r, q.xs, c.withAlpha (0.8f), r.getWidth() * 0.05f, r.getY() + r.getHeight() * 0.16f, r.getBottom() - r.getHeight() * 0.16f, 1.4f); } },
        };
        // the Stitch pick: X3 (the X drawn as the two fades) with both sounds glowing
        IconFn stitchFinal = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t) {
            const auto q = base (g, r, c, t, true);
            const float h = r.getWidth() * 0.08f, top = r.getY() + r.getHeight() * 0.08f, bot = r.getBottom() - r.getHeight() * 0.08f;
            juce::Path out; out.startNewSubPath (q.xs - h, top); out.quadraticTo (q.xs + h * 0.2f, top, q.xs + h, bot);
            juce::Path in; in.startNewSubPath (q.xs - h, bot); in.quadraticTo (q.xs + h * 0.2f, bot, q.xs + h, top);
            g.setColour (tA (c).brighter (0.2f)); g.strokePath (out, strk (1.5f)); g.setColour (tB (c).brighter (0.2f)); g.strokePath (in, strk (1.5f)); };
        if (phase == 7)
        {
            frames ("stitchfinal", 210, 560, 320, [&] (juce::Graphics& g, double t)
            {
                const double off = ease ((t - 6.2) / 0.4);
                const double ht = t < 0.6 ? 0.0 : (t - 0.6) * (1.0 - off);
                const float hv = (float) (ease ((t - 0.6) / 0.3) * (1.0 - off));
                auto cell = juce::Rectangle<float> (10.0f, 10.0f, 540.0f, 300.0f);
                g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                const auto ctr = juce::Point<float> (cell.getX() + 170, cell.getCentreY() - 14);
                drawGlow (g, ctr, 120.0f * (1.0f + 0.12f * hv), juce::Colours::white, 0.12f * hv);
                const float sc = 1.0f + 0.08f * hv;
                stitchFinal (g, juce::Rectangle<float> (180 * sc, 140 * sc).withCentre (ctr), juce::Colours::white.withAlpha (0.8f + 0.2f * hv), ht);
                auto tab = juce::Rectangle<float> (190, 54).withCentre ({ cell.getRight() - 120, ctr.y });
                g.setColour (field()); g.fillRoundedRectangle (tab, 11.0f);
                drawGlow (g, tab.getCentre(), 80.0f * (1.0f + 0.1f * hv), C, 0.2f + 0.08f * hv);
                stitchFinal (g, juce::Rectangle<float> (36, 30).withCentre ({ tab.getX() + 38, tab.getCentreY() }), C.brighter (0.3f), ht);
                g.setColour (C.brighter (0.3f)); g.setFont (body (17.0f, true)); g.drawText ("Stitch", (int) tab.getX() + 66, (int) tab.getY(), 110, (int) tab.getHeight(), juce::Justification::centredLeft);
                g.setColour (text()); g.setFont (body (15.0f, true));
                g.drawText (juce::String ("Stitch: X3, both sounds glowing") + (t < 0.6 || off > 0.5 ? "  (at rest)" : "  (hovered)"), cell.withTop (cell.getBottom() - 40).toNearestInt(), juce::Justification::centred);
            });
            return 0;
        }
        if (phase == 6) sheet ("Stitch: crossfade X (X1-X5) and seam markers (M1-M5), all with the glowing 808 tail", "Stitch", st6, 1.2, "1 Stitch X and markers.png");
        if (phase == 6) gridGif ("stitch6gif", st6, 5, 7.0, 120, 86);

        // ---------- the picks ----------
        const IconFn stitchPick = stitchFinal, blendPick = blend[2].second, fxPick = fx[2].second, instPick = adsr[1].second;
        const double breathe = 2.6;
        // preset area as drawn in the top bar: three fading chevrons that breathe on hover, the name, the dots
        auto presetArea = [&] (juce::Graphics& g, juce::Rectangle<float> bar, double t, float hovR, float pos)
        {
            g.setColour (field()); g.fillRoundedRectangle (bar, bar.getHeight() * 0.3f);
            chevs (g, bar, juce::Colours::white.withAlpha (0.75f), 0.0f, hovR, 0.0f, 0.0f, 0.0, t, 1, breathe);
            presetName (g, bar, pos, juce::Colours::white, bar.getHeight() * 0.3f);
            dots (g, bar, juce::Colours::white, pos);
        };

        // ----- 1: the menu (top bar) on the real plug-in, Simple view, with every pick in place -----
        if (phase == 6) {
            juce::ScopedJuceInitialiser_GUI gui;
            SoundStitchProcessor p; juce::String err;
            p.loadSound (0, juce::File ("/tmp/mocksnd/808 - SKYCORE EXODiA.wav"), err); p.loadSound (1, juce::File ("/tmp/mocksnd/808 - Spinz 2020.wav"), err);
            p.prepareToPlay (44100.0, 512); p.renderNow();
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            auto* e = dynamic_cast<SoundStitchEditor*> (ed.get());
            e->setUiScale (1.0f); e->setSimple (true);
            for (int i = 0; i < 4; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (25);
            setLook (4);
            soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
            auto shot = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            const float W = (float) ed->getWidth();
            const float barH = 62.0f;
            juce::Image im (juce::Image::ARGB, shot.getWidth(), shot.getHeight(), true);
            juce::Graphics g (im);
            g.drawImageAt (shot, 0, 0);
            g.addTransform (juce::AffineTransform::scale (2.0f));
            g.setColour (page()); g.fillRect (0.0f, 0.0f, W, barH);
            // the name
            stitchPick (g, juce::Rectangle<float> (38, 26).withCentre ({ 44, barH * 0.5f }), juce::Colours::white.withAlpha (0.9f), 0.0);
            g.setColour (text()); g.setFont (body (20.0f, true)); g.drawText ("Sound Stitch", 72, 0, 160, (int) barH, juce::Justification::centredLeft);
            g.setColour (dim()); g.setFont (body (11.0f)); g.drawText ("V10", 172, 3, 40, (int) barH, juce::Justification::centredLeft);
            // the tabs: icon + word; Stitch selected (halo in the buttons colour, no box border)
            const IconFn tabIcons[] { stitchPick, blendPick, fxPick, instPick };
            const char* tabWords[] { "Stitch", "Blend", "FX", "Instrument" };
            const float tw[] { 118, 118, 92, 150 };
            float tx = 290;
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (tx - 6, 9, tw[0] + tw[1] + tw[2] + tw[3] + 12, barH - 18, 14.0f);
            for (int i = 0; i < 4; ++i)
            {
                auto r = juce::Rectangle<float> (tx, 12, tw[i], barH - 24);
                const bool sel = i == 0, later = i == 3;
                if (sel) { drawGlow (g, r.getCentre(), 80.0f, C, 0.22f); g.setColour (field().withAlpha (0.8f)); g.fillRoundedRectangle (r, 11.0f); }
                const auto col = sel ? C.brighter (0.3f) : juce::Colours::white.withAlpha (later ? 0.35f : 0.72f);
                tabIcons[i] (g, juce::Rectangle<float> (30, 24).withCentre ({ r.getX() + 26, r.getCentreY() }), col, 0.0);
                g.setColour (col); g.setFont (body (16.0f, true)); g.drawText (tabWords[i], r.withTrimmedLeft (48).toNearestInt(), juce::Justification::centredLeft);
                tx += tw[i];
            }
            // right side: Advanced (bigger word, no box), undo / redo, the preset, save (floppy), settings (big bare gear)
            float rx = W - 20;
            auto iconAt = [&] (int icon, float size, juce::Colour c) { rx -= size; drawBasicIcon (g, juce::Rectangle<float> (size, size).withCentre ({ rx + size * 0.5f, barH * 0.5f }), icon, c); rx -= 14; };
            iconAt (FlatButton::gear, 34, text());
            iconAt (FlatButton::floppy, 26, text().withAlpha (0.85f));
            rx -= 230; presetArea (g, juce::Rectangle<float> (rx, 9, 230, barH - 18), 0.0, 0.0f, 1.0f); rx -= 18;
            iconAt (FlatButton::redo, 24, text().withAlpha (0.55f));
            iconAt (FlatButton::undo, 24, text().withAlpha (0.85f));
            g.setColour (text()); g.setFont (body (17.0f, true)); g.drawText ("Advanced", (int) rx - 100, 0, 100, (int) barH, juce::Justification::centredRight);
            g.setColour (dim().withAlpha (0.5f)); g.drawLine (0, barH, W, barH, 0.6f);
            save (im, dir.getChildFile ("2 Menu with the picks.png"));
        }
        // ----- 2: each pick large, at rest and hovered, with its word (the GIFs show them moving) -----
        struct Pick { const char* name; const char* note; IconFn fn; double hoverT; };
        IconFn presetFn = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour, double t) { presetArea (g, r.withSizeKeepingCentre (r.getWidth() * 2.6f, r.getHeight() * 0.7f), t, t > 0 ? 1.0f : 0.0f, 1.0f); };
        const Pick picks[] { { "Stitch", "X3: the X drawn as the two fades, both sounds glowing; the seam slides on hover", stitchPick, 1.2 },
                             { "Blend", "wavetable scan, frames slowly reshaping (round 5 #3)", blendPick, 1.3 },
                             { "FX", "rack, 3 units, soft breathing lights (round 5 #3)", fxPick, 0.9 },
                             { "Instrument", "four rounded bars, copies stack behind on hover (round 5 #2)", instPick, 1.0 },
                             { "Presets", "three fading chevrons + dots, breathing 2.6 s on hover (D)", presetFn, 1.3 } };
        if (phase == 6) {
            const int W = 1440, H = 66 + 5 * 150 + 10;
            juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
            g.fillAll (page());
            g.setColour (text()); g.setFont (heading (24.0f)); g.drawText ("The picks: at rest, hovered, and as they sit in the bar", 40, 20, 1360, 30, juce::Justification::left);
            for (int i = 0; i < 5; ++i)
            {
                auto row = juce::Rectangle<float> (40.0f, 66.0f + i * 150.0f, 1360.0f, 136.0f);
                g.setColour (card()); g.fillRoundedRectangle (row, 16.0f);
                g.setColour (text()); g.setFont (body (20.0f, true)); g.drawText (picks[i].name, (int) row.getX() + 24, (int) row.getY() + 20, 200, 28, juce::Justification::left);
                g.setColour (dim()); g.setFont (body (13.0f)); g.drawFittedText (picks[i].note, (int) row.getX() + 24, (int) row.getY() + 52, 250, 60, juce::Justification::topLeft, 3);
                const bool wide = i == 4;
                auto rest = juce::Rectangle<float> (wide ? 120.0f : 120.0f, 100.0f).withCentre ({ row.getX() + (wide ? 440.0f : 400.0f), row.getCentreY() - 6 });
                auto hov = rest.withCentre ({ row.getX() + (wide ? 760.0f : 620.0f), rest.getCentreY() });
                picks[i].fn (g, rest.reduced (wide ? 30.0f : 10.0f), juce::Colours::white.withAlpha (0.8f), 0.0);
                drawGlow (g, hov.getCentre(), wide ? 120.0f : 70.0f, juce::Colours::white, 0.12f);
                picks[i].fn (g, hov.reduced (wide ? 28.0f : 4.0f), juce::Colours::white, picks[i].hoverT);
                g.setColour (dim()); g.setFont (mono (11.0f));
                g.drawText ("at rest", rest.withY (row.getBottom() - 24).withHeight (16).toNearestInt(), juce::Justification::centred);
                g.drawText ("hovered", hov.withY (row.getBottom() - 24).withHeight (16).toNearestInt(), juce::Justification::centred);
                if (! wide)
                {
                    auto tab = juce::Rectangle<float> (row.getRight() - 300, row.getCentreY() - 26, 240, 52);
                    g.setColour (field()); g.fillRoundedRectangle (tab, 11.0f);
                    drawGlow (g, tab.getCentre(), 80.0f, C, 0.2f);
                    picks[i].fn (g, juce::Rectangle<float> (32, 28).withCentre ({ tab.getX() + 40, tab.getCentreY() }), C.brighter (0.3f), 0.0);
                    g.setColour (C.brighter (0.3f)); g.setFont (body (17.0f, true)); g.drawText (picks[i].name, (int) tab.getX() + 68, (int) tab.getY(), 160, (int) tab.getHeight(), juce::Justification::centredLeft);
                    g.setColour (dim()); g.setFont (mono (11.0f)); g.drawText ("selected tab", tab.withY (row.getBottom() - 24).withHeight (16).toNearestInt(), juce::Justification::centred);
                }
            }
            save (im, dir.getChildFile ("3 The picks.png"));
        }
        // ----- 3: one GIF per pick: rest, hover (moving), off -----
        if (phase == 6) for (int i = 0; i < 5; ++i)
        {
            const bool wide = i == 4;
            const int GW = wide ? 520 : 420, GH = 260;
            frames ("pick" + juce::String (i), 180, GW, GH, [&] (juce::Graphics& g, double t)
            {
                const double off = ease ((t - 5.2) / 0.4);
                const double ht = t < 0.6 ? 0.0 : (t - 0.6) * (1.0 - off);
                const float hv = (float) (ease ((t - 0.6) / 0.3) * (1.0 - off));
                auto cell = juce::Rectangle<float> (10.0f, 10.0f, (float) GW - 20, (float) GH - 20);
                g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                const auto ctr = cell.getCentre().translated (0, -14);
                if (! wide) drawGlow (g, ctr, 110.0f * (1.0f + 0.12f * hv), juce::Colours::white, 0.12f * hv);
                const float sc = 1.0f + 0.08f * hv;
                if (wide) picks[i].fn (g, juce::Rectangle<float> (130.0f, 110.0f).withCentre (ctr), juce::Colours::white, ht);
                else picks[i].fn (g, juce::Rectangle<float> (150 * sc, 120 * sc).withCentre (ctr), juce::Colours::white.withAlpha (0.8f + 0.2f * hv), ht);
                g.setColour (text()); g.setFont (body (15.0f, true)); g.drawText (juce::String (picks[i].name) + (t < 0.6 || off > 0.5 ? "  (at rest)" : "  (hovered)"), cell.withTop (cell.getBottom() - 36).toNearestInt(), juce::Justification::centred);
            });
        }
            if (phase == 8 || phase == 9 || phase == 10 || phase == 11 || phase == 12 || phase == 13 || phase == 14 || phase == 15 || phase == 16 || phase == 17 || phase == 18 || phase == 19 || phase == 20 || phase == 21 || phase == 22)
        {
            const IconFn stitchP = stitchFinal, blendP = blend[2].second, fxP = fx[2].second, instP = adsr[1].second;
            auto tw = [] (int i, double t) { return t <= 0 ? 0.35f : (float) juce::jlimit (0.0, 1.0, 0.5 + 0.7 * std::sin (t * juce::MathConstants<double>::twoPi * 0.55 + i * 2.3)); };
            // ---------- Advanced: tech / circuit icons that twinkle when hovered ----------
            auto chip = [&] (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour c, float w)
            {
                g.setColour (c); g.drawRoundedRectangle (b, b.getWidth() * 0.16f, w);
                for (int i = 0; i < 3; ++i)
                {
                    const float f = 0.25f + 0.25f * (float) i, p = b.getWidth() * 0.14f;
                    g.drawLine (b.getX() + b.getWidth() * f, b.getY(), b.getX() + b.getWidth() * f, b.getY() - p, w);
                    g.drawLine (b.getX() + b.getWidth() * f, b.getBottom(), b.getX() + b.getWidth() * f, b.getBottom() + p, w);
                    g.drawLine (b.getX(), b.getY() + b.getHeight() * f, b.getX() - p, b.getY() + b.getHeight() * f, w);
                    g.drawLine (b.getRight(), b.getY() + b.getHeight() * f, b.getRight() + p, b.getY() + b.getHeight() * f, w);
                }
            };
            auto led = [&] (juce::Graphics& g, juce::Point<float> p, float d, float lv, juce::Colour c)
            {
                if (lv > 0.4f) drawGlow (g, p, d * 2.4f, C, 0.45f * lv);
                g.setColour (c.withAlpha (0.3f).interpolatedWith (C.brighter (0.5f), lv)); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p));
            };
            std::vector<std::pair<juce::String, IconFn>> adv {
                { "1  chip, four lights twinkling", [&] (auto& g, auto r, auto c, double t) { auto b = r.reduced (r.getWidth() * 0.28f); chip (g, b, c, r.getWidth() * 0.03f);
                    for (int i = 0; i < 4; ++i) led (g, { b.getX() + b.getWidth() * (i % 2 ? 0.68f : 0.32f), b.getY() + b.getHeight() * (i / 2 ? 0.68f : 0.32f) }, b.getWidth() * 0.16f, tw (i, t) * (t > 0 ? 1.0f : (i == 0 ? 2.0f : 0.6f)), c); } },
                { "2  circuit traces, light running", [&] (auto& g, auto r, auto c, double t) {
                    juce::Path p; const auto b = r.reduced (r.getWidth() * 0.12f);
                    p.startNewSubPath (b.getX(), b.getY() + b.getHeight() * 0.25f); p.lineTo (b.getX() + b.getWidth() * 0.4f, b.getY() + b.getHeight() * 0.25f); p.lineTo (b.getX() + b.getWidth() * 0.6f, b.getY() + b.getHeight() * 0.5f); p.lineTo (b.getRight(), b.getY() + b.getHeight() * 0.5f);
                    juce::Path q; q.startNewSubPath (b.getX(), b.getY() + b.getHeight() * 0.75f); q.lineTo (b.getX() + b.getWidth() * 0.55f, b.getY() + b.getHeight() * 0.75f); q.lineTo (b.getX() + b.getWidth() * 0.75f, b.getY() + b.getHeight() * 0.25f); q.lineTo (b.getRight(), b.getY() + b.getHeight() * 0.25f);
                    g.setColour (c.withAlpha (0.75f)); g.strokePath (p, strk (r.getWidth() * 0.03f)); g.strokePath (q, strk (r.getWidth() * 0.03f));
                    for (auto pt : { p.getPointAlongPath (0), p.getPointAlongPath (p.getLength()), q.getPointAlongPath (0), q.getPointAlongPath (q.getLength()) }) { g.setColour (card()); g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.09f, r.getWidth() * 0.09f).withCentre (pt)); g.setColour (c); g.drawEllipse (juce::Rectangle<float> (r.getWidth() * 0.09f, r.getWidth() * 0.09f).withCentre (pt), 1.3f); }
                    if (t > 0) { const float u = (float) std::fmod (t / 1.6, 1.0); led (g, p.getPointAlongPath (p.getLength() * u), r.getWidth() * 0.08f, 1.0f, c); led (g, q.getPointAlongPath (q.getLength() * std::fmod (u + 0.5f, 1.0f)), r.getWidth() * 0.08f, 1.0f, c); } } },
                { "3  chip with traces, ends blinking", [&] (auto& g, auto r, auto c, double t) { auto b = r.reduced (r.getWidth() * 0.34f); chip (g, b, c, r.getWidth() * 0.03f);
                    const juce::Point<float> ends[] { { r.getX() + r.getWidth() * 0.1f, r.getY() + r.getHeight() * 0.18f }, { r.getRight() - r.getWidth() * 0.1f, r.getY() + r.getHeight() * 0.3f }, { r.getRight() - r.getWidth() * 0.14f, r.getBottom() - r.getHeight() * 0.12f }, { r.getX() + r.getWidth() * 0.16f, r.getBottom() - r.getHeight() * 0.2f } };
                    const juce::Point<float> from[] { b.getTopLeft(), b.getTopRight(), b.getBottomRight(), b.getBottomLeft() };
                    for (int i = 0; i < 4; ++i) { g.setColour (c.withAlpha (0.6f)); juce::Path l; l.startNewSubPath (from[i]); l.lineTo (from[i].x, ends[i].y); l.lineTo (ends[i]); g.strokePath (l, strk (1.2f)); led (g, ends[i], r.getWidth() * 0.09f, tw (i, t), c); }
                    led (g, b.getCentre(), b.getWidth() * 0.3f, t > 0 ? 0.6f + 0.4f * tw (7, t) : 0.8f, c); } },
                { "4  dot grid, random twinkle", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.16f);
                    g.setColour (c.withAlpha (0.5f)); g.drawRoundedRectangle (b, b.getWidth() * 0.18f, 1.4f);
                    for (int i = 0; i < 9; ++i) led (g, { b.getX() + b.getWidth() * (0.25f + 0.25f * (float) (i % 3)), b.getY() + b.getHeight() * (0.25f + 0.25f * (float) (i / 3)) }, b.getWidth() * 0.11f, t > 0 ? tw (i * 3 + 1, t * 1.3) : (i == 4 ? 1.0f : 0.25f), c); } },
                { "5  chip, glowing core breathing", [&] (auto& g, auto r, auto c, double t) { auto b = r.reduced (r.getWidth() * 0.28f); chip (g, b, c, r.getWidth() * 0.03f);
                    const float lv = t > 0 ? 0.5f + 0.5f * std::sin ((float) t * PI2 / 1.8f) : 0.5f; drawGlow (g, b.getCentre(), b.getWidth() * 0.8f, C, 0.35f * lv);
                    g.setColour (c.withAlpha (0.3f).interpolatedWith (C.brighter (0.4f), lv)); g.fillRoundedRectangle (b.reduced (b.getWidth() * 0.28f), 2.0f); } },
                { "6  sparkles around a chip", [&] (auto& g, auto r, auto c, double t) { auto b = r.reduced (r.getWidth() * 0.32f).translated (-r.getWidth() * 0.05f, r.getHeight() * 0.05f); chip (g, b, c, r.getWidth() * 0.03f);
                    const juce::Point<float> sp[] { { r.getRight() - r.getWidth() * 0.14f, r.getY() + r.getHeight() * 0.14f }, { r.getRight() - r.getWidth() * 0.3f, r.getY() + r.getHeight() * 0.28f }, { r.getRight() - r.getWidth() * 0.08f, r.getY() + r.getHeight() * 0.38f } };
                    for (int i = 0; i < 3; ++i) { const float s = r.getWidth() * (i == 0 ? 0.1f : 0.06f) * (0.5f + 0.5f * tw (i, t) * (t > 0 ? 1.0f : 1.4f)); juce::Path st;
                        st.startNewSubPath (sp[i].x, sp[i].y - s); st.quadraticTo (sp[i].x, sp[i].y, sp[i].x + s, sp[i].y); st.quadraticTo (sp[i].x, sp[i].y, sp[i].x, sp[i].y + s); st.quadraticTo (sp[i].x, sp[i].y, sp[i].x - s, sp[i].y); st.quadraticTo (sp[i].x, sp[i].y, sp[i].x, sp[i].y - s);
                        drawGlow (g, sp[i], s * 2.0f, C, 0.3f * tw (i, t)); g.setColour (C.brighter (0.5f).interpolatedWith (c, 0.3f)); g.fillPath (st); } } },
                { "7  stacked boards, one light", [&] (auto& g, auto r, auto c, double t) {
                    for (int i = 2; i >= 0; --i) { const auto b = juce::Rectangle<float> (r.getWidth() * 0.56f, r.getHeight() * 0.36f).withCentre (r.getCentre().translated ((float) (i - 1) * r.getWidth() * 0.08f, (float) (1 - i) * r.getHeight() * 0.12f));
                        g.setColour (card()); g.fillRoundedRectangle (b, 4.0f); g.setColour (c.withAlpha (i == 0 ? 1.0f : 0.4f)); g.drawRoundedRectangle (b, 4.0f, 1.4f);
                        if (i == 0) { led (g, { b.getX() + b.getWidth() * 0.2f, b.getCentreY() }, b.getHeight() * 0.22f, t > 0 ? tw (2, t * 1.5) : 0.9f, c); g.setColour (c.withAlpha (0.6f)); g.drawLine (b.getX() + b.getWidth() * 0.38f, b.getCentreY(), b.getRight() - b.getWidth() * 0.12f, b.getCentreY(), 1.2f); } } } },
                { "8  a trace into a lit node", [&] (auto& g, auto r, auto c, double t) {
                    juce::Path p; const auto b = r.reduced (r.getWidth() * 0.12f); p.startNewSubPath (b.getX(), b.getBottom() - b.getHeight() * 0.1f); p.lineTo (b.getX() + b.getWidth() * 0.3f, b.getBottom() - b.getHeight() * 0.1f); p.lineTo (b.getX() + b.getWidth() * 0.55f, b.getCentreY()); p.lineTo (b.getX() + b.getWidth() * 0.55f, b.getY() + b.getHeight() * 0.3f);
                    g.setColour (c.withAlpha (0.75f)); g.strokePath (p, strk (r.getWidth() * 0.035f));
                    const auto n = juce::Point<float> (b.getX() + b.getWidth() * 0.7f, b.getY() + b.getHeight() * 0.22f);
                    g.setColour (c); g.drawEllipse (juce::Rectangle<float> (r.getWidth() * 0.3f, r.getWidth() * 0.3f).withCentre (n), 1.6f);
                    led (g, n, r.getWidth() * 0.14f, t > 0 ? 0.5f + 0.5f * std::sin ((float) t * PI2 / 1.4f) : 0.8f, c);
                    if (t > 0) led (g, p.getPointAlongPath (p.getLength() * (float) std::fmod (t / 1.4, 1.0)), r.getWidth() * 0.07f, 1.0f, c); } },
                { "9  processor die, a pulse across the grid", [&] (auto& g, auto r, auto c, double t) { auto b = r.reduced (r.getWidth() * 0.26f); chip (g, b, c, r.getWidth() * 0.03f);
                    const auto in = b.reduced (b.getWidth() * 0.16f);
                    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j)
                    {
                        const float d = (float) (i + j) / 4.0f, ph = t > 0 ? (float) std::fmod (t / 1.6, 1.0) : -1.0f;
                        const float lv = ph < 0 ? ((i + j) == 2 ? 0.8f : 0.2f) : juce::jmax (0.0f, 1.0f - std::abs (ph * 1.4f - d) * 3.5f);
                        const auto cell = juce::Rectangle<float> (in.getWidth() / 3.0f, in.getHeight() / 3.0f).withPosition (in.getX() + in.getWidth() / 3.0f * (float) i, in.getY() + in.getHeight() / 3.0f * (float) j).reduced (1.2f);
                        if (lv > 0.5f) drawGlow (g, cell.getCentre(), cell.getWidth() * 1.4f, C, 0.3f * lv);
                        g.setColour (c.withAlpha (0.18f).interpolatedWith (C.brighter (0.4f), lv)); g.fillRoundedRectangle (cell, 1.0f);
                    } } },
                { "10  bit cells lighting in turn", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.14f, r.getHeight() * 0.3f);
                    for (int i = 0; i < 8; ++i)
                    {
                        const int row = i / 4, col = i % 4;
                        const auto cell = juce::Rectangle<float> (b.getWidth() / 4.0f, b.getHeight() / 2.0f).withPosition (b.getX() + b.getWidth() / 4.0f * (float) col, b.getY() + b.getHeight() / 2.0f * (float) row).reduced (2.0f);
                        const float lv = t > 0 ? ((((int) (t * 3.0) * 5 + i * 3) % 7) < 3 ? 1.0f : 0.15f) : ((i == 1 || i == 6) ? 1.0f : 0.15f);
                        if (lv > 0.5f) drawGlow (g, cell.getCentre(), cell.getWidth(), C, 0.3f);
                        g.setColour (c.withAlpha (0.2f).interpolatedWith (C.brighter (0.4f), lv)); g.fillRoundedRectangle (cell, 2.0f);
                    } } },
                { "11  a square with twinkles", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.18f);
                    g.setColour (c); g.drawRoundedRectangle (b, b.getWidth() * 0.24f, r.getWidth() * 0.035f);
                    const juce::Point<float> sp[] { { b.getX() + b.getWidth() * 0.4f, b.getY() + b.getHeight() * 0.42f }, { b.getX() + b.getWidth() * 0.7f, b.getY() + b.getHeight() * 0.3f }, { b.getX() + b.getWidth() * 0.66f, b.getY() + b.getHeight() * 0.7f } };
                    const float big[] { 0.2f, 0.1f, 0.12f };
                    for (int i = 0; i < 3; ++i)
                    {
                        const float lv = t > 0 ? tw (i * 2 + 1, t * 1.2) : (i == 0 ? 1.0f : 0.6f), s2 = b.getWidth() * big[i] * (0.6f + 0.4f * lv);
                        juce::Path st; const auto p = sp[i];
                        st.startNewSubPath (p.x, p.y - s2); st.quadraticTo (p.x, p.y, p.x + s2, p.y); st.quadraticTo (p.x, p.y, p.x, p.y + s2); st.quadraticTo (p.x, p.y, p.x - s2, p.y); st.quadraticTo (p.x, p.y, p.x, p.y - s2);
                        drawGlow (g, p, s2 * 2.2f, C, 0.35f * lv); g.setColour (c.interpolatedWith (C.brighter (0.5f), 0.5f * lv)); g.fillPath (st);
                    } } },
            };
            if (phase == 8) sheet ("Advanced: 1-10 tech / circuit, 11 a square with twinkles (hovered: they twinkle, see the GIF)", "Advanced", adv, 1.1, "4 Advanced icons.png");
            if (phase == 8) gridGif ("advgif", adv, 4, 6.0, 90, 90);
            // ---------- undo / redo in the preset arrows' style (thin chevron heads, fading) ----------
            auto undoRedo = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, int style, bool redo, double t)
            {
                juce::Graphics::ScopedSaveState s (g);
                if (redo) g.addTransform (juce::AffineTransform::scale (-1.0f, 1.0f, r.getCentreX(), r.getCentreY()));
                const float nud = t > 0 ? -3.0f * (float) std::sin (juce::jlimit (0.0, 1.0, t / 0.2) * juce::MathConstants<double>::pi) : 0.0f;
                const auto b = r.reduced (r.getWidth() * 0.16f).translated (nud, 0);
                const float w = 1.6f, h = b.getHeight() * 0.22f;
                auto chevAt = [&] (juce::Point<float> p, float a) { juce::Path ch; ch.startNewSubPath (p.x + h * 0.7f, p.y - h); ch.lineTo (p.x, p.y); ch.lineTo (p.x + h * 0.7f, p.y + h); ch.applyTransform (juce::AffineTransform::rotation (a, p.x, p.y)); g.strokePath (ch, strk (w)); };
                g.setColour (c);
                juce::Path curve; curve.startNewSubPath (b.getX() + b.getWidth() * 0.12f, b.getY() + b.getHeight() * 0.4f);
                curve.cubicTo (b.getX() + b.getWidth() * 0.55f, b.getY() + b.getHeight() * 0.4f, b.getRight(), b.getY() + b.getHeight() * 0.5f, b.getRight() - b.getWidth() * 0.12f, b.getBottom() - b.getHeight() * 0.1f);
                const auto head = juce::Point<float> (b.getX() + b.getWidth() * 0.12f, b.getY() + b.getHeight() * 0.4f);
                switch (style)
                {
                    case 0: g.strokePath (curve, strk (w)); chevAt (head, 0.0f); break;
                    case 1: g.strokePath (curve, strk (w)); chevAt (head, 0.0f); chevAt (head.translated (h * 0.75f, 0), 0.0f); break;
                    case 2: for (int i = 0; i < 3; ++i) { g.setColour (c.withAlpha (1.0f - 0.3f * (float) i)); chevAt (curve.getPointAlongPath (curve.getLength() * 0.22f * (float) i), 0.0f); }
                            g.setColour (c.withAlpha (0.35f)); { juce::Path tail; tail.startNewSubPath (curve.getPointAlongPath (curve.getLength() * 0.5f)); for (int i = 6; i <= 10; ++i) tail.lineTo (curve.getPointAlongPath (curve.getLength() * 0.1f * (float) i)); g.strokePath (tail, strk (w)); } break;
                    case 3: { juce::Path u; u.startNewSubPath (b.getX() + b.getWidth() * 0.12f, b.getY() + b.getHeight() * 0.3f); u.lineTo (b.getX() + b.getWidth() * 0.6f, b.getY() + b.getHeight() * 0.3f);
                              u.addCentredArc (b.getX() + b.getWidth() * 0.6f, b.getY() + b.getHeight() * 0.55f, b.getHeight() * 0.25f, b.getHeight() * 0.25f, 0.0f, 0.0f, PI, false); u.lineTo (b.getX() + b.getWidth() * 0.35f, b.getY() + b.getHeight() * 0.8f);
                              g.strokePath (u, strk (w)); chevAt ({ b.getX() + b.getWidth() * 0.12f, b.getY() + b.getHeight() * 0.3f }, 0.0f); } break;
                    case 4: { juce::Path a; a.addCentredArc (b.getCentreX(), b.getCentreY() + 2, b.getWidth() * 0.32f, b.getWidth() * 0.32f, 0.0f, -PI * 0.55f, PI * 0.85f, true); g.strokePath (a, strk (w));
                              chevAt (a.getPointAlongPath (0), -PI * 0.3f); } break;
                    default: { chevAt ({ b.getX() + b.getWidth() * 0.18f, b.getCentreY() }, 0.0f); g.setColour (c.withAlpha (0.45f)); chevAt ({ b.getX() + b.getWidth() * 0.18f + h * 0.75f, b.getCentreY() }, 0.0f);
                               g.setColour (c.withAlpha (0.25f)); chevAt ({ b.getX() + b.getWidth() * 0.18f + h * 1.5f, b.getCentreY() }, 0.0f);
                               g.setColour (c.withAlpha (0.6f)); juce::Path tl; tl.startNewSubPath (b.getX() + b.getWidth() * 0.18f + h * 1.6f, b.getCentreY()); tl.quadraticTo (b.getRight(), b.getCentreY(), b.getRight() - b.getWidth() * 0.05f, b.getBottom() - b.getHeight() * 0.12f); g.strokePath (tl, strk (w)); } break;
                }
            };
            if (phase == 8)
            {
                const char* names[] { "1  curve, thin chevron head", "2  curve, double chevron head", "3  three fading chevrons on the curve", "4  U-turn, chevron head", "5  ring, chevron head", "6  fading chevrons + curl" };
                const int W = 40 + 3 * 456 + 24, H = 66 + 2 * 196 + 10;
                juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
                juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
                g.fillAll (page());
                g.setColour (text()); g.setFont (heading (22.0f)); g.drawText ("Undo / redo in the preset arrows' style (thin chevrons)", 40, 20, W - 60, 30, juce::Justification::left);
                for (int i = 0; i < 6; ++i)
                {
                    auto cell = juce::Rectangle<float> (40.0f + (i % 3) * 456.0f, 66.0f + (i / 3) * 196.0f, 436.0f, 180.0f);
                    g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                    undoRedo (g, juce::Rectangle<float> (70, 70).withCentre ({ cell.getX() + 70, cell.getY() + 62 }), juce::Colours::white.withAlpha (0.85f), i, false, 0.0);
                    undoRedo (g, juce::Rectangle<float> (70, 70).withCentre ({ cell.getX() + 160, cell.getY() + 62 }), juce::Colours::white.withAlpha (0.55f), i, true, 0.0);
                    // real size next to the preset arrows
                    auto bar = juce::Rectangle<float> (cell.getX() + 220, cell.getY() + 36, 200, 52);
                    undoRedo (g, juce::Rectangle<float> (30, 30).withCentre ({ bar.getX() - 4, bar.getCentreY() - 4 }), text().withAlpha (0.85f), i, false, 0.0);
                    undoRedo (g, juce::Rectangle<float> (30, 30).withCentre ({ bar.getX() + 28, bar.getCentreY() - 4 }), text().withAlpha (0.5f), i, true, 0.0);
                    presetArea (g, bar.withTrimmedLeft (50), 0.0, 0.0f, 1.0f);
                    g.setColour (text()); g.setFont (body (13.5f, true)); g.drawText (names[i], cell.withTop (cell.getBottom() - 40).toNearestInt(), juce::Justification::centred);
                }
                save (im, dir.getChildFile ("5 Undo redo options.png"));
            }

            // ---------- the menu, two ways: words beside, words under ----------
            auto logo = [&] (juce::Graphics& g, juce::Point<float> p, float s)
            {
                // the first mark: a red bar top left and a blue bar lower right, both glowing (bigger)
                drawGlow (g, p.translated (-s * 0.32f, -s * 0.12f), s * 0.8f, A, 0.38f); drawGlow (g, p.translated (s * 0.32f, s * 0.14f), s * 0.8f, B, 0.38f);
                g.setColour (A); g.fillRoundedRectangle (juce::Rectangle<float> (s * 0.9f, s * 0.3f).withCentre (p.translated (-s * 0.22f, -s * 0.2f)), s * 0.15f);
                g.setColour (B); g.fillRoundedRectangle (juce::Rectangle<float> (s * 0.9f, s * 0.3f).withCentre (p.translated (s * 0.22f, s * 0.2f)), s * 0.15f);
            };
            struct MenuCfg { bool advRight = false; float barH = 0.0f; float folderScale = 1.0f; bool tabBox = true; IconFn advIcon;
                             bool night = false, swapTop = false, newExport = false; IconFn swapIcon, dawIcon, saveIcon;
                             float swapFont = 17.0f; juce::String saveWord { "Save sound" }; bool newCombined = false, knobsInExport = false;
                             bool advFirst = false, headerReorder = false, bottomOrder2 = false, advMid = false, nameRight = false;
                             std::function<void (juce::Graphics&, juce::Rectangle<float>)> logoFn;
                             std::function<void (juce::Graphics&, juce::Point<float>, float, float, juce::Colour)> knobFn;
                             bool newAuto = false, bByHand = false, aByHand = false; float exportW = 0.0f; int tab = 0; bool shortAuto = false;
                             juce::String sndA { "/tmp/mocksnd/808 - SKYCORE EXODiA.wav" }, sndB { "/tmp/mocksnd/808 - Spinz 2020.wav" }; };
            MenuCfg menuCfg; menuCfg.advIcon = adv[0].second;
            auto makeMenu = [&] (bool under, const juce::String& file)
            {
                juce::ScopedJuceInitialiser_GUI gui;
                nightMode() = menuCfg.night; nightOldWidgetsForMockups() = true;
                SoundStitchProcessor p; juce::String err;
                p.loadSound (0, juce::File (menuCfg.sndA), err); p.loadSound (1, juce::File (menuCfg.sndB), err);
                if (menuCfg.bByHand) p.editSettings().bodyStartMs = 15.1f;
                if (menuCfg.aByHand) p.editSettings().keepMs = 47.6f;
                p.prepareToPlay (44100.0, 512); p.renderNow();
                std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
                auto* e = dynamic_cast<SoundStitchEditor*> (ed.get());
                e->setUiScale (1.0f); e->setSimple (true);
                if (menuCfg.tab != 0) e->showTab (menuCfg.tab);
                for (int i = 0; i < 4; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (25);
                setLook (4);
                soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
                // the card buttons to restyle: polarity (sine + faint mirror) and load (folder)
                std::vector<juce::Rectangle<float>> pols, loads;
                std::vector<std::pair<juce::Rectangle<float>, float>> knobs;
                struct AutoTag { juce::Rectangle<float> r; juce::Colour c; bool byHand; };
                std::vector<AutoTag> autoTags;
                juce::Rectangle<float> exportArea, combinedArea; std::vector<juce::Rectangle<float>> soundAreas;
                std::function<void (juce::Component&)> walk = [&] (juce::Component& c) {
                    for (auto* ch : c.getChildren())
                    {
                        if (! ch->isVisible()) continue;
                        const auto bb = ed->getLocalArea (ch, ch->getLocalBounds()).toFloat();
                        if (dynamic_cast<ExportBar*> (ch) != nullptr) exportArea = bb;
                        if (dynamic_cast<CombinedPanel*> (ch) != nullptr || dynamic_cast<BlendPanel*> (ch) != nullptr) combinedArea = bb;
                        if (dynamic_cast<SoundPanel*> (ch) != nullptr) soundAreas.push_back (bb);
                        if (dynamic_cast<PolarityButton*> (ch) != nullptr) pols.push_back (bb);
                        else if (auto* fb = dynamic_cast<FlatButton*> (ch); fb != nullptr && fb->icon == FlatButton::load) loads.push_back (bb);
                        else if (auto* fb2 = dynamic_cast<FlatButton*> (ch); fb2 != nullptr && fb2->tinted && (fb2->getButtonText() == "AUTO" || fb2->getButtonText() == "SET BY HAND"))
                            autoTags.push_back ({ bb, fb2->litColour, fb2->getButtonText() != "AUTO" });
                        else if (auto* kn = dynamic_cast<ArcKnob*> (ch); kn != nullptr && kn->compact) knobs.push_back ({ bb, (float) kn->valueToProportionOfLength (kn->getValue()) });
                        walk (*ch);
                    }
                };
                walk (*ed);
                auto shot = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
                const float W = (float) ed->getWidth(), oldBar = 50.0f, barH = menuCfg.barH > 0 ? menuCfg.barH : (under ? 92.0f : 62.0f), extra = barH - oldBar;
                juce::Image im (juce::Image::ARGB, shot.getWidth(), shot.getHeight() + (int) (extra * 2), true);
                juce::Graphics g (im);
                g.fillAll (page());
                g.drawImageAt (shot, 0, (int) (extra * 2));
                g.addTransform (juce::AffineTransform::scale (2.0f));
                // restyle the card buttons
                for (auto& bb0 : pols) { const auto bb = bb0.translated (0, extra); g.setColour (shot.getPixelAt ((int) (bb0.getX() * 2) - 6, (int) (bb0.getCentreY() * 2))); g.fillRect (bb.expanded (2));
                    drawIconForSheet (g, bb.withSizeKeepingCentre (bb.getHeight() * 1.3f, bb.getHeight()).reduced (2), FlatButton::polMirror, text(), false); }
                for (auto& bb0 : loads) { const auto bb = bb0.translated (0, extra); g.setColour (shot.getPixelAt ((int) (bb0.getX() * 2) - 6, (int) (bb0.getCentreY() * 2))); g.fillRect (bb.expanded (2));
                    drawIconForSheet (g, bb.withSizeKeepingCentre (bb.getHeight() * menuCfg.folderScale, bb.getHeight() * menuCfg.folderScale).reduced (1), FlatButton::loadFolder, text(), false); }
                // the knobs: lit ticks (picked earlier)
                std::vector<std::pair<juce::Rectangle<float>, float>> combKnobs;
                for (auto& [kb0, v] : knobs)
                {
                    if (menuCfg.newCombined && combinedArea.contains (kb0.getCentre())) { combKnobs.push_back ({ kb0, v }); if (menuCfg.knobsInExport) continue; }
                    const float d = juce::jmin (kb0.getHeight(), 34.0f);
                    const auto k0 = juce::Rectangle<float> (kb0.getX(), kb0.getCentreY() - d * 0.5f, d, d);
                    const auto kk = k0.translated (0, extra);
                    g.setColour (shot.getPixelAt ((int) (k0.getX() * 2) - 4, (int) (k0.getCentreY() * 2))); g.fillEllipse (kk.expanded (2));
                    const auto col = kk.getCentreY() > (float) shot.getHeight() * 0.25f + extra ? C : (kk.getCentreX() < W * 0.5f ? A : B);
                    const auto c = kk.getCentre(); const float rr = d * 0.5f - 2.0f;
                    if (menuCfg.knobFn) { menuCfg.knobFn (g, c, rr, v, col); continue; }
                    const float a0 = PI * 1.25f, a1 = PI * 2.75f, av = a0 + (a1 - a0) * v;
                    drawGlow (g, c, rr * 1.6f, col, 0.06f + 0.14f * v);
                    for (int i = 0; i <= 20; ++i)
                    {
                        const float a = a0 + (a1 - a0) * (float) i / 20.0f; const bool on = a <= av + 0.001f;
                        g.setColour (on ? col : juce::Colours::white.withAlpha (0.12f));
                        g.drawLine (c.x + std::sin (a) * rr * 0.8f, c.y - std::cos (a) * rr * 0.8f, c.x + std::sin (a) * rr * 1.04f, c.y - std::cos (a) * rr * 1.04f, rr * 0.09f);
                    }
                    juce::ColourGradient body (control().brighter (0.15f), c.x, c.y - rr, control().darker (0.3f), c.x, c.y + rr, false); g.setGradientFill (body); g.fillEllipse (juce::Rectangle<float> (rr * 1.3f, rr * 1.3f).withCentre (c));
                    g.setColour (juce::Colours::white.withAlpha (0.9f)); g.drawLine (c.x, c.y, c.x + std::sin (av) * rr * 0.5f, c.y - std::cos (av) * rr * 0.5f, rr * 0.09f);
                }
                auto litKnob = [&] (juce::Point<float> c, float rr, float v, juce::Colour col)
                {
                    if (menuCfg.knobFn) { menuCfg.knobFn (g, c, rr, v, col); return; }
                    const float a0 = PI * 1.25f, a1 = PI * 2.75f, av = a0 + (a1 - a0) * v;
                    drawGlow (g, c, rr * 1.6f, col, 0.06f + 0.14f * v);
                    for (int i = 0; i <= 20; ++i) { const float a = a0 + (a1 - a0) * (float) i / 20.0f; g.setColour (a <= av + 0.001f ? col : juce::Colours::white.withAlpha (0.12f));
                        g.drawLine (c.x + std::sin (a) * rr * 0.8f, c.y - std::cos (a) * rr * 0.8f, c.x + std::sin (a) * rr * 1.04f, c.y - std::cos (a) * rr * 1.04f, rr * 0.09f); }
                    juce::ColourGradient body2 (control().brighter (0.15f), c.x, c.y - rr, control().darker (0.3f), c.x, c.y + rr, false); g.setGradientFill (body2); g.fillEllipse (juce::Rectangle<float> (rr * 1.3f, rr * 1.3f).withCentre (c));
                    g.setColour (juce::Colours::white.withAlpha (0.9f)); g.drawLine (c.x, c.y, c.x + std::sin (av) * rr * 0.5f, c.y - std::cos (av) * rr * 0.5f, rr * 0.09f);
                };
                if (menuCfg.newCombined && ! combKnobs.empty() && ! combinedArea.isEmpty())
                {
                    // the combined sound's header: info, then Auto / As loaded, tune to C, Preview drawn like Soft clip / Normalize / Off
                    float kx0 = 1e9f, kx1 = 0, ky0 = 1e9f, ky1 = 0;
                    for (auto& [kb, v] : combKnobs) { kx0 = juce::jmin (kx0, kb.getX()); kx1 = juce::jmax (kx1, kb.getRight()); ky0 = juce::jmin (ky0, kb.getY()); ky1 = juce::jmax (ky1, kb.getBottom()); }
                    const float top = ky0 - 8 + extra, bot = ky1 + 8 + extra, cy2 = (top + bot) * 0.5f;
                    const float from = menuCfg.knobsInExport ? kx0 - 6 : kx1 + 8;
                    g.setColour (page()); g.fillRect (juce::Rectangle<float> (from, top, combinedArea.getRight() - 4 - from, bot - top));
                    float hx = from + (menuCfg.knobsInExport ? 4.0f : 14.0f);
                    g.setColour (dim()); g.setFont (body (12.5f)); g.drawText (menuCfg.tab == 1 ? "Key C   A +0.1 st   B -9.3 st   peak -1.7 dB" : "Key C   A +0.1 st   B -0.1 st   seam 47.6 ms   peak -1.3 dB   1.72 s", juce::Rectangle<float> (hx, cy2 - 10, 420, 20).toNearestInt(), juce::Justification::centredLeft);
                    float rx3 = combinedArea.getRight() - 22;
                    // Preview: play triangle + word
                    { const float w3 = 96; const auto pr = juce::Rectangle<float> (rx3 - w3, cy2 - 16, w3, 32); juce::Path tri; tri.addTriangle (pr.getX() + 14, cy2 - 6, pr.getX() + 14, cy2 + 6, pr.getX() + 24, cy2);
                      g.setColour (text().withAlpha (0.85f)); g.fillPath (tri); g.setFont (body (15.0f, true)); g.drawText ("Preview", pr.withTrimmedLeft (32).toNearestInt(), juce::Justification::centredLeft); rx3 = pr.getX() - 24; }
                    // tune to C, with a small chevron
                    { const float w3 = 104; const auto tu = juce::Rectangle<float> (rx3 - w3, cy2 - 16, w3, 32); g.setColour (text().withAlpha (0.85f)); g.setFont (body (15.0f, true)); g.drawText ("Tune to C", tu.withTrimmedRight (20).toNearestInt(), juce::Justification::centredRight);
                      juce::Path ch; ch.startNewSubPath (tu.getRight() - 14, cy2 - 3); ch.lineTo (tu.getRight() - 9, cy2 + 2); ch.lineTo (tu.getRight() - 4, cy2 - 3); g.strokePath (ch, strk (1.4f)); rx3 = tu.getX() - 22; }
                    // Auto / As loaded: the chosen one lit
                    { const char* opt[] { "Auto", "As loaded" }; const float ws[] { 70, 96 }; float x3 = rx3 - ws[0] - ws[1] - 6;
                      for (int i = 0; i < 2; ++i) { auto seg = juce::Rectangle<float> (x3, cy2 - 16, ws[i], 32); if (i == 0) { drawGlow (g, seg.getCentre(), 50.0f, C, 0.22f); g.setColour (field()); g.fillRoundedRectangle (seg, 10.0f); }
                          g.setColour (i == 0 ? C.brighter (0.35f) : text().withAlpha (0.6f)); g.setFont (body (14.5f, true)); g.drawText (opt[i], seg.toNearestInt(), juce::Justification::centred); x3 += ws[i] + 6; }
                      rx3 = rx3 - ws[0] - ws[1] - 6 - 40; }
                    if (menuCfg.tab == 1)
                    {   // Blend: the ring mode, drawn the same way (the chosen one lit, no pill)
                        const char* md[] { "Ring A \u00d7 B", "AM", "A \u00d7 |B|" }; const float ws[] { 112, 56, 92 }; float x3 = rx3 - ws[0] - ws[1] - ws[2] - 12;
                        for (int i = 0; i < 3; ++i) { auto seg = juce::Rectangle<float> (x3, cy2 - 16, ws[i], 32); if (i == 0) { drawGlow (g, seg.getCentre(), 54.0f, C, 0.22f); g.setColour (field()); g.fillRoundedRectangle (seg, 10.0f); }
                            g.setColour (i == 0 ? C.brighter (0.35f) : text().withAlpha (0.6f)); g.setFont (body (14.5f, true)); g.drawText (juce::String (juce::CharPointer_UTF8 (md[i])), seg.toNearestInt(), juce::Justification::centred); x3 += ws[i] + 6; }
                    }
                }
                std::vector<std::pair<juce::Rectangle<float>, float>> areaShift;
                if (menuCfg.tab == 1 && ! combinedArea.isEmpty())
                {   // Blend: no coloured divider line above the blended sound (no borders, like Stitch)
                    g.setColour (page()); g.fillRect (juce::Rectangle<float> (0, combinedArea.getY() - 6 + extra, W, 12));
                }
                if (menuCfg.headerReorder)
                {
                    // each sound card's header row: title | name | controls  ->  title | controls ...... name (next to the icons)
                    for (auto& sa : soundAreas)
                    {
                        float kTop = 1e9f, kBot = 0, kx = 1e9f;
                        for (auto& [kb, v] : knobs) if (sa.contains (kb.getCentre())) { kTop = juce::jmin (kTop, kb.getY()); kBot = juce::jmax (kBot, kb.getBottom()); kx = juce::jmin (kx, kb.getX()); }
                        float polX = sa.getRight();
                        for (auto& pb : pols) if (sa.contains (pb.getCentre())) polX = juce::jmin (polX, pb.getX());
                        if (kTop > 1e8f) continue;
                        const int y0 = (int) ((kTop - 6 + extra) * 2), y1 = (int) ((kBot + 6 + extra) * 2), x0 = (int) ((sa.getX() + 8) * 2), x1 = (int) ((polX - 6) * 2);
                        const auto bg = im.getPixelAt (x0 + 2, y0 + 2);
                        // find the runs of columns that hold something (text, knob, pill)
                        std::vector<std::pair<int, int>> runs; int start = -1, lastOn = -100;
                        for (int x = x0; x < x1; ++x)
                        {
                            bool on = false;
                            for (int y = y0; y < y1 && ! on; y += 1) { const auto px = im.getPixelAt (x, y); on = juce::jmax (px.getRed(), px.getGreen(), px.getBlue()) > 70; }
                            if (on) { if (start < 0) start = x; else if (x - lastOn > 24) { runs.push_back ({ start, lastOn }); start = x; } lastOn = x; }
                        }
                        if (start >= 0) runs.push_back ({ start, lastOn });
                        if (runs.size() < 3) continue;
                        // run 0 = the title; the name runs up to the volume knob; from the knob on: volume, Auto, key
                        const int kPx = (int) (kx * 2) - 4;
                        int nEnd = runs[1].second;
                        for (size_t ri = 1; ri < runs.size(); ++ri) if (runs[ri].first < kPx) nEnd = juce::jmin (runs[ri].second, kPx - 2);
                        const auto nameImg = im.getClippedImage ({ runs[1].first, y0, nEnd - runs[1].first + 1, y1 - y0 }).createCopy();
                        const int cFrom = juce::jmax (kPx, nEnd + 2), cTo = runs.back().second;
                        const auto ctrlImg = im.getClippedImage ({ cFrom, y0, cTo - cFrom + 1, y1 - y0 }).createCopy();
                        juce::Graphics gi (im);
                        gi.setColour (bg); gi.fillRect (runs[1].first - 2, y0, x1 - runs[1].first + 2, y1 - y0);
                        const int cx = runs[1].first;
                        gi.drawImageAt (ctrlImg, cx, y0);
                        areaShift.push_back ({ sa, (float) (cx - cFrom) / 2.0f });
                        {   // a long name is cut to the room left (faded at its end) so it never runs into the key
                            const int room = (x1 - 20) - (cx + ctrlImg.getWidth() + 56 + (menuCfg.newAuto ? 110 : 0));
                            if (nameImg.getWidth() <= room) gi.drawImageAt (nameImg, x1 - nameImg.getWidth() - 20, y0);
                            else
                            {
                                auto cut = nameImg.getClippedImage ({ 0, 0, juce::jmax (10, room), nameImg.getHeight() }).createCopy();
                                const int fw = juce::jmin (60, cut.getWidth() / 3);
                                for (int xx = cut.getWidth() - fw; xx < cut.getWidth(); ++xx) for (int yy = 0; yy < cut.getHeight(); ++yy)
                                    cut.setPixelAt (xx, yy, cut.getPixelAt (xx, yy).interpolatedWith (bg, (float) (xx - (cut.getWidth() - fw)) / (float) fw));
                                gi.drawImageAt (cut, x1 - cut.getWidth() - 20, y0);
                            }
                        }
                    }
                }
                // Auto / Set by hand on the cards: like the combined header's Auto (soft halo, quiet fill, lit word, no outline)
                if (menuCfg.newAuto)
                    for (auto& at : autoTags)
                    {
                        float dxs = 0; for (auto& [sa2, dx2] : areaShift) if (sa2.contains (at.r.getCentre())) dxs = dx2;
                        const auto bb = at.r.translated (dxs, extra);
                        const auto bgc = page();
                        const juce::String word = at.byHand ? "Set by hand" : "Auto";
                        const float tw3 = juce::GlyphArrangement::getStringWidth (body (14.0f, true), word) + 30.0f;
                        // the key text after it: lifted out (text only), moved right to make room, laid back on top of the halo so C1 stays readable
                        const int sx0 = (int) (bb.getRight() * 2) + 2, sy0 = (int) ((bb.getY() - 4) * 2), sw0 = 70 * 2, sh0 = (int) ((bb.getHeight() + 8) * 2);
                        auto strip = im.getClippedImage ({ sx0, sy0, sw0, sh0 }).createCopy();
                        for (int yy = 0; yy < strip.getHeight(); ++yy) for (int xx = 0; xx < strip.getWidth(); ++xx)
                        {
                            const auto px = strip.getPixelAt (xx, yy); const int m = juce::jmax (px.getRed(), px.getGreen(), px.getBlue());
                            strip.setPixelAt (xx, yy, m < 46 ? juce::Colours::transparentBlack : px.withAlpha ((juce::uint8) juce::jlimit (0, 255, (m - 46) * 4)));
                        }
                        {   // clear it with the colours just above and below it (column by column), so no box shows
                            const int cx0 = (int) ((bb.getX() - 10) * 2), cy0 = sy0 - 16, cw = sx0 + sw0 + 60 - cx0, ch = sh0 + 32;
                            for (int xx = cx0; xx < cx0 + cw; ++xx)
                            {
                                const auto up = im.getPixelAt (xx, cy0 - 3), dn = im.getPixelAt (xx, cy0 + ch + 3);
                                for (int yy = 0; yy < ch; ++yy) im.setPixelAt (xx, cy0 + yy, up.interpolatedWith (dn, (float) yy / (float) ch).withAlpha ((juce::uint8) 255));
                            }
                        }
                        const auto seg = juce::Rectangle<float> (tw3, 30.0f).withCentre (bb.getCentre()).withX (bb.getX());
                        drawGlow (g, seg.getCentre(), 46.0f, at.c, 0.2f);
                        g.setColour (field()); g.fillRoundedRectangle (seg, 10.0f);
                        g.setColour (at.c.brighter (0.35f)); g.setFont (body (14.0f, true)); g.drawText (word, seg.toNearestInt(), juce::Justification::centred);
                        {   // the key always sits where it would after "Set by hand", so it never moves when the button changes
                            const float twMax = juce::GlyphArrangement::getStringWidth (body (14.0f, true), "Set by hand") + 30.0f;
                            juce::Graphics gi (im); gi.drawImageAt (strip, (int) ((bb.getX() + twMax + 8) * 2), sy0); }
                    }
                g.setColour (page()); g.fillRect (0.0f, 0.0f, W, barH);
                if (menuCfg.logoFn) menuCfg.logoFn (g, juce::Rectangle<float> (40, 40).withCentre ({ 44.0f, barH * 0.5f }));
                else logo (g, { 42.0f, barH * 0.5f }, 30.0f);
                g.setColour (text()); g.setFont (body (20.0f, true)); g.drawText ("Sound Stitch", 74, 0, 160, (int) barH, juce::Justification::centredLeft);
                g.setColour (dim()); g.setFont (body (11.0f)); g.drawText ("V10", 196, 3, 40, (int) barH, juce::Justification::centredLeft);
                const IconFn tabIcons[] { stitchP, blendP, fxP, instP };
                const char* tabWords[] { "Stitch", "Blend", "FX", "Instrument" };
                const float twBeside[] { 116, 112, 86, 146 };
                float tx = 270;
                const float tabTop = 9, tabH = barH - 18;
                float total = 0; for (int i = 0; i < 4; ++i) total += under ? 96.0f : twBeside[i];
                if (menuCfg.tabBox) { g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (tx - 6, tabTop - 2, total + 12, tabH + 4, 14.0f); }
                for (int i = 0; i < 4; ++i)
                {
                    const float tw2 = under ? 96.0f : twBeside[i];
                    auto r = juce::Rectangle<float> (tx, tabTop + 1, tw2, tabH - 2);
                    const bool sel = i == menuCfg.tab, later = i == 3;
                    if (sel) { drawGlow (g, r.getCentre(), 80.0f, C, 0.22f); g.setColour (field().withAlpha (0.8f)); g.fillRoundedRectangle (r, 11.0f); }
                    const auto col = sel ? C.brighter (0.3f) : juce::Colours::white.withAlpha (later ? 0.35f : 0.72f);
                    g.setFont (body (16.0f, true));
                    if (! under) { tabIcons[i] (g, juce::Rectangle<float> (30, 24).withCentre ({ r.getX() + 26, r.getCentreY() }), col, 0.0); g.setColour (col); g.drawText (tabWords[i], r.withTrimmedLeft (48).toNearestInt(), juce::Justification::centredLeft); }
                    else { tabIcons[i] (g, juce::Rectangle<float> (36, 30).withCentre ({ r.getCentreX(), r.getY() + 24 }), col, 0.0); g.setColour (col); g.setFont (body (13.5f, true)); g.drawText (tabWords[i], r.withTop (r.getBottom() - 26).toNearestInt(), juce::Justification::centred); }
                    tx += tw2;
                }
                // Advanced: right after the tabs (or back on the right, by undo)
                if (! menuCfg.advRight)
                {
                    tx += 22;
                    if (! under) { menuCfg.advIcon (g, juce::Rectangle<float> (30, 30).withCentre ({ tx + 14, barH * 0.5f }), text().withAlpha (0.85f), 0.0);
                                   g.setColour (text()); g.setFont (body (17.0f, true)); g.drawText ("Advanced", (int) tx + 34, 0, 110, (int) barH, juce::Justification::centredLeft); }
                    else { menuCfg.advIcon (g, juce::Rectangle<float> (38, 38).withCentre ({ tx + 44, tabTop + 24 }), text().withAlpha (0.85f), 0.0);
                           g.setColour (text()); g.setFont (body (13.5f, true)); g.drawText ("Advanced", juce::Rectangle<float> (tx, tabTop + tabH - 26, 88, 24).toNearestInt(), juce::Justification::centred); }
                }
                // right: gear (a third smaller), floppy, preset (same font as Advanced), redo / undo in the chevron style
                float rx = W - 22;
                auto iconAt = [&] (int icon, float size, juce::Colour c) { rx -= size; drawBasicIcon (g, juce::Rectangle<float> (size, size).withCentre ({ rx + size * 0.5f, barH * 0.5f }), icon, c); rx -= 16; };
                iconAt (FlatButton::gear, 23, text());
                iconAt (FlatButton::floppy, 24, text().withAlpha (0.85f));
                rx -= 236;
                {
                    auto bar = juce::Rectangle<float> (rx, barH * 0.5f - 25, 236, 50);
                    g.setColour (field()); g.fillRoundedRectangle (bar, 15.0f);
                    chevs (g, bar, juce::Colours::white.withAlpha (0.75f), 0.0f, 0.0f, 0.0f, 0.0f, 0.0, 0.0, 1, breathe);
                    { juce::Graphics::ScopedSaveState s2 (g); g.setColour (text()); g.setFont (body (17.0f, true)); g.drawText ("808 Slides", bar.translated (0, -5).toNearestInt(), juce::Justification::centred); }
                    dots (g, bar, juce::Colours::white, 1.0f);
                }
                rx -= 14;
                undoRedo (g, juce::Rectangle<float> (32, 32).withCentre ({ rx - 16, barH * 0.5f }), text().withAlpha (0.5f), 0, true, 0.0); rx -= 38;
                undoRedo (g, juce::Rectangle<float> (32, 32).withCentre ({ rx - 16, barH * 0.5f }), text().withAlpha (0.85f), 0, false, 0.0);
                if (menuCfg.advRight && menuCfg.advFirst)
                {
                    // Advanced first, then Swap (your drawing): Swap sits next to undo
                    rx -= 34;
                    const float sw = juce::GlyphArrangement::getStringWidth (body (menuCfg.swapFont, true), "Swap");
                    g.setColour (text()); g.setFont (body (menuCfg.swapFont, true)); g.drawText ("Swap", (int) (rx - sw), 0, (int) sw + 4, (int) barH, juce::Justification::centredLeft);
                    menuCfg.swapIcon (g, juce::Rectangle<float> (26, 22).withCentre ({ rx - sw - 20, barH * 0.5f }), text().withAlpha (0.85f), 0.0);
                    rx -= sw + 34 + 30;
                    const float aw = juce::GlyphArrangement::getStringWidth (body (17.0f, true), "Advanced");
                    if (menuCfg.advMid && soundAreas.size() > 1)
                    {   // in the middle of the bar, over where Sound B starts
                        const float ax = juce::jmax (soundAreas[0].getRight(), soundAreas[1].getX()) + 4;
                        menuCfg.advIcon (g, juce::Rectangle<float> (28, 28).withCentre ({ ax + 14, barH * 0.5f }), text().withAlpha (0.85f), 0.0);
                        g.setColour (text()); g.setFont (body (17.0f, true)); g.drawText ("Advanced", (int) ax + 34, 0, (int) aw + 4, (int) barH, juce::Justification::centredLeft);
                    }
                    else
                    {
                        g.setColour (text()); g.setFont (body (17.0f, true)); g.drawText ("Advanced", (int) (rx - aw), 0, (int) aw + 4, (int) barH, juce::Justification::centredLeft);
                        menuCfg.advIcon (g, juce::Rectangle<float> (28, 28).withCentre ({ rx - aw - 20, barH * 0.5f }), text().withAlpha (0.85f), 0.0);
                    }
                }
                else if (menuCfg.advRight)
                {
                    rx -= 52;
                    g.setColour (text()); g.setFont (body (17.0f, true)); g.drawText ("Advanced", (int) rx - 100, 0, 100, (int) barH, juce::Justification::centredRight);
                    const float aw = juce::GlyphArrangement::getStringWidth (body (17.0f, true), "Advanced");
                    menuCfg.advIcon (g, juce::Rectangle<float> (28, 28).withCentre ({ rx - 100 + (100 - aw) - 18, barH * 0.5f }), text().withAlpha (0.85f), 0.0);
                    if (menuCfg.swapTop)
                    {
                        const float sx = rx - 100 + (100 - aw) - 52 - 62;
                        menuCfg.swapIcon (g, juce::Rectangle<float> (28, 24).withCentre ({ sx, barH * 0.5f }), text().withAlpha (0.85f), 0.0);
                        g.setColour (text()); g.setFont (body (menuCfg.swapFont, true)); g.drawText ("Swap", (int) sx + 20, 0, 60, (int) barH, juce::Justification::centredLeft);
                    }
                }
                if (! menuCfg.night) { g.setColour (dim().withAlpha (0.5f)); g.drawLine (0, barH, W, barH, 0.6f); }
                if (menuCfg.newExport && ! exportArea.isEmpty())
                {
                    // like the top bar: no boxes, words with icons, a soft light behind; the format moves to settings, save preset goes (it is up top)
                    const auto eb = exportArea.translated (0, extra).expanded (4, 4);
                    g.setColour (page()); g.fillRect (eb.withRight (W).withX (0).withBottom ((float) im.getHeight() / 2.0f));
                    { juce::ColourGradient lamp (C.withAlpha (0.10f), W * 0.62f, eb.getCentreY(), C.withAlpha (0.0f), W * 0.62f + W * 0.42f, eb.getCentreY(), true); g.setGradientFill (lamp); g.fillRect (eb.withX (0).withRight (W)); }
                    const float cy = eb.getCentreY();
                    float x = 22;
                    if (menuCfg.bottomOrder2)
                    {
                        const char* nm[] { menuCfg.tab == 1 ? "Mix" : "Balance", "Output" }; const char* val[] { menuCfg.tab == 1 ? "65 %" : "50 / 50", "-0.8 dB" };
                        for (int i = 0; i < 2; ++i)
                        {
                            litKnob ({ x + 16, cy }, 15.0f, i == 0 ? (menuCfg.tab == 1 ? 0.65f : 0.5f) : 0.62f, C);
                            g.setColour (dim()); g.setFont (body (11.0f)); g.drawText (nm[i], (int) x + 38, (int) cy - 16, 70, 14, juce::Justification::centredLeft);
                            g.setColour (text()); g.setFont (body (13.5f, true)); g.drawText (val[i], (int) x + 38, (int) cy, 80, 16, juce::Justification::centredLeft);
                            x += 112;
                        }
                        x += 20;
                        const char* lv2[] { "Soft clip", "Normalize", "Off" };
                        for (int i = 0; i < 3; ++i)
                        {
                            auto seg = juce::Rectangle<float> (x, cy - 16, i == 2 ? 54.0f : 96.0f, 32);
                            if (i == 0) { drawGlow (g, seg.getCentre(), 60.0f, C, 0.22f); g.setColour (field()); g.fillRoundedRectangle (seg, 10.0f); }
                            g.setColour (i == 0 ? C.brighter (0.35f) : text().withAlpha (0.6f)); g.setFont (body (14.5f, true)); g.drawText (lv2[i], seg.toNearestInt(), juce::Justification::centred);
                            x += seg.getWidth() + 6;
                        }
                        x += 30;
                        if (menuCfg.nameRight)   // the name + Auto name slide right, next to Drag to DAW
                            x = W - 26 - (menuCfg.exportW > 0 ? menuCfg.exportW : (menuCfg.saveWord.length() > 10 ? 176.0f : 158.0f)) - 30 - 150 - (menuCfg.shortAuto ? 12.0f : 40.0f) - (menuCfg.shortAuto ? 58.0f : 106.0f) - (menuCfg.shortAuto ? 176.0f : 230.0f);
                        auto nameBox = juce::Rectangle<float> (x, cy - 17, menuCfg.shortAuto ? 176.0f : 230.0f, 34);
                        g.setColour (field()); g.fillRoundedRectangle (nameBox, 10.0f);
                        g.setColour (text()); g.setFont (body (15.0f, true)); g.drawText ("Sound Stitch 01", nameBox.reduced (14, 0).toNearestInt(), menuCfg.shortAuto ? juce::Justification::centred : juce::Justification::centredLeft);
                        g.setColour (text().withAlpha (0.8f)); g.setFont (body (14.0f, true)); g.drawText (menuCfg.shortAuto ? "Auto" : "Auto name", juce::Rectangle<float> (nameBox.getRight() + 16, cy - 12, 90, 24).toNearestInt(), juce::Justification::centredLeft);
                        x = 1e6f;   // skip the old left part
                    }
                    if (x < 1e5f) {
                    // the name: a quiet field, the Auto word beside it
                    auto nameBox = juce::Rectangle<float> (x, cy - 17, 250, 34);
                    g.setColour (field()); g.fillRoundedRectangle (nameBox, 10.0f);
                    g.setColour (text()); g.setFont (body (15.0f, true)); g.drawText ("Sound Stitch 01", nameBox.reduced (14, 0).toNearestInt(), juce::Justification::centredLeft);
                    x = nameBox.getRight() + 18;
                    g.setColour (text().withAlpha (0.8f)); g.setFont (body (14.0f, true)); g.drawText ("Auto name", (int) x, 0, 90, 0, juce::Justification::centredLeft);
                    g.drawText ("Auto name", juce::Rectangle<float> (x, cy - 12, 90, 24).toNearestInt(), juce::Justification::centredLeft);
                    x += 104;
                    g.setColour (dim()); g.setFont (body (12.5f)); g.drawText ("1.72 s  |  peak -1.3 dB", juce::Rectangle<float> (x, cy - 12, 170, 24).toNearestInt(), juce::Justification::centredLeft);
                    x += 176;
                    // soft clip / normalize / off: the chosen one lit (halo + colour), no white pill
                    const char* lv[] { "Soft clip", "Normalize", "Off" };
                    for (int i = 0; i < 3; ++i)
                    {
                        auto seg = juce::Rectangle<float> (x, cy - 16, i == 2 ? 54.0f : 96.0f, 32);
                        if (i == 0) { drawGlow (g, seg.getCentre(), 60.0f, C, 0.22f); g.setColour (field()); g.fillRoundedRectangle (seg, 10.0f); }
                        g.setColour (i == 0 ? C.brighter (0.35f) : text().withAlpha (0.6f)); g.setFont (body (14.5f, true)); g.drawText (lv[i], seg.toNearestInt(), juce::Justification::centred);
                        x += seg.getWidth() + 6;
                    }
                    if (menuCfg.knobsInExport)
                    {
                        x += 6;
                        const char* nm[] { "Balance", "Output" }; const char* val[] { "50 / 50", "-0.8 dB" };
                        for (int i = 0; i < 2; ++i)
                        {
                            litKnob ({ x + 16, cy }, 15.0f, i == 0 ? 0.5f : 0.62f, C);
                            g.setColour (dim()); g.setFont (body (11.0f)); g.drawText (nm[i], (int) x + 38, (int) cy - 16, 70, 14, juce::Justification::centredLeft);
                            g.setColour (text()); g.setFont (body (13.5f, true)); g.drawText (val[i], (int) x + 38, (int) cy, 80, 16, juce::Justification::centredLeft);
                            x += 108;
                        }
                    }
                    }
                    // right: drag to DAW, save sound (the main action, lit)
                    float rx2 = W - 26;
                    {
                        const float w2 = menuCfg.exportW > 0 ? menuCfg.exportW : (menuCfg.saveWord.length() > 10 ? 176.0f : 158.0f); auto sv = juce::Rectangle<float> (rx2 - w2, cy - 19, w2, 38);
                        drawGlow (g, sv.getCentre(), 110.0f, C, 0.3f);
                        g.setColour (C.withAlpha (0.22f)); g.fillRoundedRectangle (sv, 12.0f);
                        const float isz = menuCfg.shortAuto ? 60.0f : 30.0f;
                        menuCfg.saveIcon (g, juce::Rectangle<float> (isz, isz).withCentre ({ sv.getX() + (menuCfg.shortAuto ? 46.0f : 14 + isz * 0.5f), cy }), C.brighter (0.45f), 0.0);
                        g.setColour (C.brighter (0.45f)); g.setFont (body (16.0f, true)); g.drawText (menuCfg.saveWord, sv.withTrimmedLeft (menuCfg.shortAuto ? 96 : 50).toNearestInt(), juce::Justification::centredLeft);
                        rx2 = sv.getX() - 30;
                    }
                    {
                        const float w2 = 150; auto dd = juce::Rectangle<float> (rx2 - w2, cy - 19, w2, 38);
                        menuCfg.dawIcon (g, juce::Rectangle<float> (32, 32).withCentre ({ dd.getX() + 22, cy }), text().withAlpha (0.85f), 0.0);
                        g.setColour (text()); g.setFont (body (16.0f, true)); g.drawText ("Drag to DAW", dd.withTrimmedLeft (46).toNearestInt(), juce::Justification::centredLeft);
                    }
                }
                save (im, dir.getChildFile (file));
                nightMode() = false;
            };
            if (phase == 10 || phase == 11 || phase == 12 || phase == 13 || phase == 14 || phase == 15 || phase == 16 || phase == 17 || phase == 18 || phase == 19 || phase == 20 || phase == 21 || phase == 22)
            {
                const IconFn adv2Pick = adv[9].second;   // a stand-in until the Advanced icon is picked
                auto stackClickT = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t, std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour)> draw)
                {
                    const float s2 = (float) ease (t / 0.3);
                    for (int kk = 2; kk >= 1; --kk) if (s2 > 0) draw (g, r.translated ((float) kk * r.getWidth() * 0.07f * s2, -(float) kk * r.getHeight() * 0.07f * s2), c.withAlpha ((kk == 2 ? 0.22f : 0.42f) * s2));
                    draw (g, r, c);
                };
                // ---------- swap: the two arrows move apart when hovered ----------
                auto arrowLine = [&] (juce::Graphics& g, float x0, float x1, float y, float h, juce::Colour c, float w)
                {
                    g.setColour (c); g.drawLine (x0, y, x1, y, w);
                    const float d = x1 > x0 ? 1.0f : -1.0f; juce::Path ch; ch.startNewSubPath (x1 - d * h, y - h); ch.lineTo (x1, y); ch.lineTo (x1 - d * h, y + h); g.strokePath (ch, strk (w));
                };
                IconFn swapIcon = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t)
                {
                    const float hv = (float) ease (t / 0.3), o = r.getWidth() * 0.1f * hv * (0.6f + 0.4f * (float) std::sin (juce::jmax (0.0, t - 0.3) * PI2 / 1.6));
                    const auto b = r.reduced (r.getWidth() * 0.14f);
                    arrowLine (g, b.getX() + o * 0.3f, b.getRight() + o, b.getY() + b.getHeight() * 0.32f, b.getHeight() * 0.16f, c, juce::jmax (1.5f, r.getWidth() * 0.05f));
                    arrowLine (g, b.getRight() - o * 0.3f, b.getX() - o, b.getY() + b.getHeight() * 0.68f, b.getHeight() * 0.16f, c, juce::jmax (1.5f, r.getWidth() * 0.05f));
                };
                // ---------- drag to DAW ----------
                auto clipBox = [&] (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour c, float w)
                {
                    g.setColour (c); g.drawRoundedRectangle (b, b.getHeight() * 0.22f, w);
                    g.strokePath (waveP (b.getX() + b.getWidth() * 0.14f, b.getRight() - b.getWidth() * 0.14f, b.getCentreY(), b.getHeight() * 0.24f, 2.0f, 0.4f), strk (w * 0.9f));
                };
                auto grip = [&] (juce::Graphics& g, juce::Point<float> p, float s, juce::Colour c) { g.setColour (c); for (int i = 0; i < 6; ++i) g.fillEllipse (juce::Rectangle<float> (s, s).withCentre (p.translated ((float) (i % 2) * s * 2.2f, (float) (i / 2) * s * 2.2f - s * 2.2f))); };
                std::vector<std::pair<juce::String, IconFn>> daw {
                    { "1  clip sliding into a lane", [&] (auto& g, auto r, auto c, double t) { const float hv = (float) ease (t / 0.3), m = r.getWidth() * 0.12f * hv * (0.5f + 0.5f * (float) std::sin (juce::jmax (0.0, t - 0.3) * PI2 / 1.4));
                        g.setColour (c.withAlpha (0.4f)); g.drawLine (r.getX() + r.getWidth() * 0.06f, r.getBottom() - r.getHeight() * 0.18f, r.getRight() - r.getWidth() * 0.06f, r.getBottom() - r.getHeight() * 0.18f, 1.4f);
                        clipBox (g, juce::Rectangle<float> (r.getWidth() * 0.5f, r.getHeight() * 0.32f).withPosition (r.getX() + r.getWidth() * 0.12f + m, r.getY() + r.getHeight() * 0.22f + m * 0.6f), c, r.getWidth() * 0.035f); } },
                    { "2  wave with an arrow out", [&] (auto& g, auto r, auto c, double t) { const float m = r.getWidth() * 0.08f * (float) ease (t / 0.3);
                        g.setColour (c); g.strokePath (waveP (r.getX() + r.getWidth() * 0.08f, r.getX() + r.getWidth() * 0.5f, r.getCentreY(), r.getHeight() * 0.24f, 1.5f, 0.3f), strk (r.getWidth() * 0.045f));
                        arrowLine (g, r.getX() + r.getWidth() * 0.55f + m, r.getRight() - r.getWidth() * 0.08f + m, r.getCentreY(), r.getHeight() * 0.12f, c, r.getWidth() * 0.045f); } },
                    { "3  grip dots + clip", [&] (auto& g, auto r, auto c, double t) { const float m = r.getWidth() * 0.06f * (float) ease (t / 0.3);
                        grip (g, { r.getX() + r.getWidth() * 0.16f, r.getCentreY() }, r.getWidth() * 0.06f, c.withAlpha (0.8f));
                        clipBox (g, juce::Rectangle<float> (r.getWidth() * 0.5f, r.getHeight() * 0.4f).withCentre ({ r.getX() + r.getWidth() * 0.64f + m, r.getCentreY() }), c, r.getWidth() * 0.035f); } },
                    { "4  clip with motion lines", [&] (auto& g, auto r, auto c, double t) { const float hv = (float) ease (t / 0.3), m = r.getWidth() * 0.1f * hv;
                        g.setColour (c.withAlpha (0.45f * (0.4f + hv))); for (int i = 0; i < 3; ++i) g.drawLine (r.getX() + r.getWidth() * (0.06f + 0.04f * (float) i) + m * 0.3f, r.getY() + r.getHeight() * (0.38f + 0.12f * (float) i), r.getX() + r.getWidth() * 0.3f + m, r.getY() + r.getHeight() * (0.38f + 0.12f * (float) i), 1.4f);
                        clipBox (g, juce::Rectangle<float> (r.getWidth() * 0.5f, r.getHeight() * 0.42f).withCentre ({ r.getX() + r.getWidth() * 0.6f + m, r.getCentreY() }), c, r.getWidth() * 0.035f); } },
                    { "5  dropping into a tray", [&] (auto& g, auto r, auto c, double t) { const float m = r.getHeight() * 0.1f * (float) ease (t / 0.3) * (0.5f + 0.5f * (float) std::sin (juce::jmax (0.0, t - 0.3) * PI2 / 1.2));
                        juce::Path tray; tray.startNewSubPath (r.getX() + r.getWidth() * 0.12f, r.getY() + r.getHeight() * 0.62f); tray.lineTo (r.getX() + r.getWidth() * 0.12f, r.getBottom() - r.getHeight() * 0.14f);
                        tray.lineTo (r.getRight() - r.getWidth() * 0.12f, r.getBottom() - r.getHeight() * 0.14f); tray.lineTo (r.getRight() - r.getWidth() * 0.12f, r.getY() + r.getHeight() * 0.62f); g.setColour (c); g.strokePath (tray, strk (r.getWidth() * 0.04f));
                        g.saveState(); g.addTransform (juce::AffineTransform::rotation (PI * 0.5f, r.getCentreX(), r.getY() + r.getHeight() * 0.36f + m));
                        arrowLine (g, r.getCentreX() - r.getHeight() * 0.26f, r.getCentreX() + r.getHeight() * 0.14f, r.getY() + r.getHeight() * 0.36f + m, r.getHeight() * 0.12f, c, r.getWidth() * 0.045f); g.restoreState(); } },
                    { "6  arrow out of a box, into a lane", [&] (auto& g, auto r, auto c, double t) { const float m = r.getWidth() * 0.06f * (float) ease (t / 0.3);
                        const auto box = juce::Rectangle<float> (r.getWidth() * 0.4f, r.getHeight() * 0.4f).withPosition (r.getX() + r.getWidth() * 0.1f, r.getY() + r.getHeight() * 0.14f);
                        g.setColour (c.withAlpha (0.7f)); g.drawRoundedRectangle (box, 4.0f, r.getWidth() * 0.03f);
                        g.setColour (c.withAlpha (0.4f)); g.drawLine (r.getX() + r.getWidth() * 0.1f, r.getBottom() - r.getHeight() * 0.16f, r.getRight() - r.getWidth() * 0.06f, r.getBottom() - r.getHeight() * 0.16f, 1.4f);
                        juce::Path a; a.startNewSubPath (box.getCentreX(), box.getCentreY()); a.quadraticTo (r.getRight() - r.getWidth() * 0.3f + m, box.getCentreY(), r.getRight() - r.getWidth() * 0.22f + m, r.getBottom() - r.getHeight() * 0.28f);
                        g.setColour (c); g.strokePath (a, strk (r.getWidth() * 0.04f));
                        const auto tip = a.getPointAlongPath (a.getLength()); juce::Path ch; ch.startNewSubPath (tip.x - r.getWidth() * 0.09f, tip.y - r.getWidth() * 0.06f); ch.lineTo (tip); ch.lineTo (tip.x + r.getWidth() * 0.06f, tip.y - r.getWidth() * 0.09f); g.strokePath (ch, strk (r.getWidth() * 0.04f)); } },
                    { "7  pointer holding a clip", [&] (auto& g, auto r, auto c, double t) { const float m = r.getWidth() * 0.08f * (float) ease (t / 0.3);
                        clipBox (g, juce::Rectangle<float> (r.getWidth() * 0.5f, r.getHeight() * 0.34f).withPosition (r.getX() + r.getWidth() * 0.1f + m, r.getY() + r.getHeight() * 0.16f + m * 0.5f), c, r.getWidth() * 0.035f);
                        const auto p = juce::Point<float> (r.getX() + r.getWidth() * 0.5f + m, r.getY() + r.getHeight() * 0.42f + m * 0.5f);
                        juce::Path ptr; ptr.startNewSubPath (p); ptr.lineTo (p.x, p.y + r.getHeight() * 0.38f); ptr.lineTo (p.x + r.getWidth() * 0.1f, p.y + r.getHeight() * 0.28f); ptr.lineTo (p.x + r.getWidth() * 0.26f, p.y + r.getHeight() * 0.28f); ptr.closeSubPath();
                        g.setColour (card()); g.fillPath (ptr); g.setColour (c); g.strokePath (ptr, strk (r.getWidth() * 0.035f)); } },
                    { "8  wave into stacked lanes", [&] (auto& g, auto r, auto c, double t) { const float hv = (float) ease (t / 0.3);
                        for (int i = 0; i < 3; ++i) { const auto lane = juce::Rectangle<float> (r.getWidth() * 0.42f, r.getHeight() * 0.16f).withPosition (r.getRight() - r.getWidth() * 0.48f, r.getY() + r.getHeight() * (0.2f + 0.24f * (float) i));
                            g.setColour (c.withAlpha (i == 1 ? 0.25f + 0.5f * hv : 0.25f)); g.fillRoundedRectangle (lane, 3.0f); }
                        g.setColour (c); g.strokePath (waveP (r.getX() + r.getWidth() * 0.06f, r.getX() + r.getWidth() * 0.4f, r.getCentreY(), r.getHeight() * 0.18f, 1.5f, 0.0f, (float) t * 3.0f), strk (r.getWidth() * 0.04f));
                        arrowLine (g, r.getX() + r.getWidth() * 0.4f, r.getRight() - r.getWidth() * 0.5f + hv * 3.0f, r.getCentreY(), r.getHeight() * 0.07f, c, 1.4f); } },
                };
                // ---------- save sound (export) ----------
                auto floppy = [&] (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour c, float w) { drawBasicIcon (g, b, FlatButton::floppy, c); juce::ignoreUnused (w); };
                auto outArrow = [&] (juce::Graphics& g, juce::Point<float> from, juce::Point<float> to, juce::Colour c, float w)
                {
                    g.setColour (c); g.drawLine ({ from, to }, w);
                    const auto dir = (to - from) / juce::jmax (0.001f, from.getDistanceFrom (to)); const auto n = juce::Point<float> (-dir.y, dir.x); const float h = w * 3.0f;
                    juce::Path ch; ch.startNewSubPath (to - dir * h + n * h); ch.lineTo (to); ch.lineTo (to - dir * h - n * h); g.strokePath (ch, strk (w));
                };
                std::vector<std::pair<juce::String, IconFn>> saveSnd {
                    { "1  floppy, arrow out", [&] (auto& g, auto r, auto c, double t) { const float m = r.getWidth() * 0.06f * (float) ease (t / 0.3);
                        floppy (g, r.reduced (r.getWidth() * 0.2f).translated (-r.getWidth() * 0.08f, r.getHeight() * 0.06f), c, 1.0f);
                        outArrow (g, { r.getRight() - r.getWidth() * 0.3f, r.getY() + r.getHeight() * 0.36f }, { r.getRight() - r.getWidth() * 0.08f + m, r.getY() + r.getHeight() * 0.12f - m }, c, r.getWidth() * 0.04f); } },
                    { "2  wave + arrow down into a tray", [&] (auto& g, auto r, auto c, double t) { const float m = r.getHeight() * 0.06f * (float) ease (t / 0.3);
                        g.setColour (c); g.strokePath (waveP (r.getX() + r.getWidth() * 0.12f, r.getRight() - r.getWidth() * 0.12f, r.getY() + r.getHeight() * 0.24f, r.getHeight() * 0.1f, 2.0f), strk (r.getWidth() * 0.035f));
                        outArrow (g, { r.getCentreX(), r.getY() + r.getHeight() * 0.38f }, { r.getCentreX(), r.getY() + r.getHeight() * 0.68f + m }, c, r.getWidth() * 0.04f);
                        juce::Path tray; tray.startNewSubPath (r.getX() + r.getWidth() * 0.16f, r.getY() + r.getHeight() * 0.7f); tray.lineTo (r.getX() + r.getWidth() * 0.16f, r.getBottom() - r.getHeight() * 0.1f);
                        tray.lineTo (r.getRight() - r.getWidth() * 0.16f, r.getBottom() - r.getHeight() * 0.1f); tray.lineTo (r.getRight() - r.getWidth() * 0.16f, r.getY() + r.getHeight() * 0.7f); g.strokePath (tray, strk (r.getWidth() * 0.04f)); } },
                    { "3  box, arrow out the top", [&] (auto& g, auto r, auto c, double t) { const float m = r.getHeight() * 0.06f * (float) ease (t / 0.3);
                        juce::Path box; box.startNewSubPath (r.getX() + r.getWidth() * 0.34f, r.getY() + r.getHeight() * 0.42f); box.lineTo (r.getX() + r.getWidth() * 0.2f, r.getY() + r.getHeight() * 0.42f); box.lineTo (r.getX() + r.getWidth() * 0.2f, r.getBottom() - r.getHeight() * 0.12f);
                        box.lineTo (r.getRight() - r.getWidth() * 0.2f, r.getBottom() - r.getHeight() * 0.12f); box.lineTo (r.getRight() - r.getWidth() * 0.2f, r.getY() + r.getHeight() * 0.42f); box.lineTo (r.getRight() - r.getWidth() * 0.34f, r.getY() + r.getHeight() * 0.42f);
                        g.setColour (c); g.strokePath (box, strk (r.getWidth() * 0.04f));
                        outArrow (g, { r.getCentreX(), r.getY() + r.getHeight() * 0.66f }, { r.getCentreX(), r.getY() + r.getHeight() * 0.12f - m }, c, r.getWidth() * 0.04f); } },
                    { "4  wave file, arrow right", [&] (auto& g, auto r, auto c, double t) { const float m = r.getWidth() * 0.06f * (float) ease (t / 0.3);
                        const auto f = juce::Rectangle<float> (r.getWidth() * 0.44f, r.getHeight() * 0.62f).withCentre ({ r.getX() + r.getWidth() * 0.36f, r.getCentreY() });
                        juce::Path fp; fp.startNewSubPath (f.getX(), f.getY()); fp.lineTo (f.getRight() - f.getWidth() * 0.3f, f.getY()); fp.lineTo (f.getRight(), f.getY() + f.getWidth() * 0.3f); fp.lineTo (f.getRight(), f.getBottom()); fp.lineTo (f.getX(), f.getBottom()); fp.closeSubPath();
                        g.setColour (c); g.strokePath (fp, strk (r.getWidth() * 0.035f)); g.strokePath (waveP (f.getX() + f.getWidth() * 0.16f, f.getRight() - f.getWidth() * 0.16f, f.getCentreY() + f.getHeight() * 0.1f, f.getHeight() * 0.12f, 1.5f), strk (r.getWidth() * 0.03f));
                        outArrow (g, { f.getRight() + r.getWidth() * 0.04f, r.getCentreY() }, { r.getRight() - r.getWidth() * 0.06f + m, r.getCentreY() }, c, r.getWidth() * 0.04f); } },
                    { "5  floppy with a wave label", [&] (auto& g, auto r, auto c, double t) { stackClickT (g, r, c, t, [&] (auto& g2, auto rr, auto cc) {
                        const auto b = rr.reduced (rr.getWidth() * 0.2f); g2.setColour (cc); g2.drawRoundedRectangle (b, b.getWidth() * 0.12f, rr.getWidth() * 0.04f);
                        g2.drawLine (b.getX() + b.getWidth() * 0.28f, b.getY(), b.getX() + b.getWidth() * 0.28f, b.getY() + b.getHeight() * 0.28f, rr.getWidth() * 0.035f); g2.drawLine (b.getX() + b.getWidth() * 0.28f, b.getY() + b.getHeight() * 0.28f, b.getRight() - b.getWidth() * 0.28f, b.getY() + b.getHeight() * 0.28f, rr.getWidth() * 0.035f);
                        g2.strokePath (waveP (b.getX() + b.getWidth() * 0.18f, b.getRight() - b.getWidth() * 0.18f, b.getY() + b.getHeight() * 0.68f, b.getHeight() * 0.12f, 1.5f), strk (rr.getWidth() * 0.035f)); }); } },
                    { "6  arrow out of a ring", [&] (auto& g, auto r, auto c, double t) { const float m = r.getWidth() * 0.05f * (float) ease (t / 0.3); const auto cc = r.getCentre().translated (-r.getWidth() * 0.06f, r.getHeight() * 0.06f);
                        juce::Path a; a.addCentredArc (cc.x, cc.y, r.getWidth() * 0.28f, r.getWidth() * 0.28f, 0.0f, PI * 0.15f, PI * 1.85f, true); g.setColour (c); g.strokePath (a, strk (r.getWidth() * 0.04f));
                        outArrow (g, cc, { r.getRight() - r.getWidth() * 0.1f + m, r.getY() + r.getHeight() * 0.1f - m }, c, r.getWidth() * 0.04f); } },
                    { "7  folded file, arrow down", [&] (auto& g, auto r, auto c, double t) { const float m = r.getHeight() * 0.05f * (float) ease (t / 0.3);
                        const auto f = r.reduced (r.getWidth() * 0.24f, r.getHeight() * 0.14f);
                        juce::Path fp; fp.startNewSubPath (f.getX(), f.getY()); fp.lineTo (f.getRight() - f.getWidth() * 0.3f, f.getY()); fp.lineTo (f.getRight(), f.getY() + f.getWidth() * 0.3f); fp.lineTo (f.getRight(), f.getBottom()); fp.lineTo (f.getX(), f.getBottom()); fp.closeSubPath();
                        g.setColour (c); g.strokePath (fp, strk (r.getWidth() * 0.035f));
                        outArrow (g, { f.getCentreX(), f.getY() + f.getHeight() * 0.3f }, { f.getCentreX(), f.getBottom() - f.getHeight() * 0.18f + m }, c, r.getWidth() * 0.035f); } },
                    { "8  floppy, stacked, small arrow", [&] (auto& g, auto r, auto c, double t) { stackClickT (g, r.translated (-r.getWidth() * 0.06f, r.getHeight() * 0.04f), c, t, [&] (auto& g2, auto rr, auto cc) { floppy (g2, rr.reduced (rr.getWidth() * 0.2f), cc, 1.0f); });
                        outArrow (g, { r.getRight() - r.getWidth() * 0.24f, r.getY() + r.getHeight() * 0.3f }, { r.getRight() - r.getWidth() * 0.06f, r.getY() + r.getHeight() * 0.12f }, c, r.getWidth() * 0.035f); } },
                };
                if (phase == 10) sheet ("Drag to DAW: 8 icons (hovered: the clip / arrow moves out)", "Drag to DAW", daw, 1.0, "3 Drag to DAW icons.png");
                if (phase == 10) sheet ("Save sound (export): 8 icons (hovered: the arrow moves; floppy ones stack when clicked)", "Save sound", saveSnd, 1.0, "4 Save sound icons.png");
                // swap GIF: rest, hover (arrows drift apart), off
                if (phase == 10) frames ("swapgif", 180, 460, 240, [&] (juce::Graphics& g, double t)
                {
                    const double off = ease ((t - 5.2) / 0.4);
                    const double ht = t < 0.6 ? 0.0 : (t - 0.6) * (1.0 - off);
                    const float hv = (float) (ease ((t - 0.6) / 0.3) * (1.0 - off));
                    auto cell = juce::Rectangle<float> (10.0f, 10.0f, 440.0f, 220.0f);
                    g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                    const auto ctr = juce::Point<float> (cell.getX() + 120, cell.getCentreY() - 10);
                    drawGlow (g, ctr, 90.0f * (1.0f + 0.12f * hv), juce::Colours::white, 0.12f * hv);
                    swapIcon (g, juce::Rectangle<float> (110, 90).withCentre (ctr), juce::Colours::white.withAlpha (0.8f + 0.2f * hv), ht);
                    // as it sits in the top bar: icon + the word
                    auto tb = juce::Rectangle<float> (150, 50).withCentre ({ cell.getRight() - 110, ctr.y });
                    drawGlow (g, tb.getCentre(), 70.0f * (1.0f + 0.1f * hv), juce::Colours::white, 0.1f * hv);
                    swapIcon (g, juce::Rectangle<float> (34, 28).withCentre ({ tb.getX() + 34, tb.getCentreY() }), text().withAlpha (0.8f + 0.2f * hv), ht);
                    g.setColour (text()); g.setFont (body (17.0f, true)); g.drawText ("Swap", (int) tb.getX() + 60, (int) tb.getY(), 80, (int) tb.getHeight(), juce::Justification::centredLeft);
                    g.setColour (dim()); g.setFont (body (13.0f, true)); g.drawText (t < 0.6 || off > 0.5 ? "Swap (at rest)" : "Swap (hovered)", cell.withTop (cell.getBottom() - 34).toNearestInt(), juce::Justification::centred);
                });
                if (phase == 10) gridGif ("dawgif", daw, 4, 5.0, 90, 90);
                if (phase == 10) gridGif ("savegif", saveSnd, 4, 5.0, 90, 90);
                // ---------- Advanced, round 3: loading-up sweeps, 4 x 4 twinkles, bulging dots (all round) ----------
                auto dotA = [&] (juce::Graphics& g, juce::Point<float> p, float d, float lv, juce::Colour c)
                {
                    if (lv > 0.45f) drawGlow (g, p, d * 2.3f, C, 0.42f * (lv - 0.3f));
                    g.setColour (c.withAlpha (0.2f).interpolatedWith (C.brighter (0.5f), juce::jlimit (0.0f, 1.0f, lv)));
                    g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p));
                };
                // the grid: n x n, optionally round (corners dropped); fn gives (level, size factor) for a dot
                auto dots = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, int n, bool round, float dotK, std::function<std::pair<float, float> (int col, int row)> fn)
                {
                    const auto b = r.reduced (r.getWidth() * 0.16f);
                    for (int row = 0; row < n; ++row) for (int col = 0; col < n; ++col)
                    {
                        if (round && n >= 4 && (col == 0 || col == n - 1) && (row == 0 || row == n - 1)) continue;
                        const auto p = juce::Point<float> (b.getX() + b.getWidth() * ((float) col + 0.5f) / (float) n, b.getY() + b.getHeight() * ((float) row + 0.5f) / (float) n);
                        const auto [lv, sz] = fn (col, row);
                        dotA (g, p, b.getWidth() / (float) n * dotK * sz, lv, c);
                    }
                };
                // loading: 0..1 over a slow cycle (fills, holds lit, eases back out)
                auto load = [&] (double t, double period = 3.6) { if (t <= 0) return 0.0f; const double u = std::fmod (t, period) / period; return (float) (u < 0.7 ? ease (u / 0.7) : (u < 0.88 ? 1.0 : 1.0 - ease ((u - 0.88) / 0.12))); };
                auto lit = [&] (float f, float at, float soft = 0.08f) { return juce::jlimit (0.0f, 1.0f, (f - at) / soft); };   // a dot comes on when the fill passes it
                auto twk = [] (double t, int i, double speed = 1.0) { return t <= 0 ? -1.0f : (float) juce::jlimit (0.0, 1.0, 0.5 + 0.75 * std::sin (t * speed * juce::MathConstants<double>::twoPi * 0.45 + (double) ((i * 7) % 13) * 0.9)); };
                std::vector<std::pair<juce::String, IconFn>> adv3 {
                    { "1  4 x 4, a diagonal sweep loading up", [&] (auto& g, auto r, auto c, double t) { const float f = load (t);
                        dots (g, r, c, 4, false, 0.42f, [&] (int x, int y) { const float at = (float) (x + y) / 7.0f * 0.92f; return std::pair<float, float> { t > 0 ? 0.16f + 0.84f * lit (f, at) : (x + y == 0 ? 0.9f : 0.16f), 1.0f }; }); } },
                    { "2  4 x 4, filling bottom to top", [&] (auto& g, auto r, auto c, double t) { const float f = load (t);
                        dots (g, r, c, 4, false, 0.42f, [&] (int x, int y) { const float at = (float) (3 - y) / 4.0f + (float) x * 0.02f; return std::pair<float, float> { t > 0 ? 0.16f + 0.84f * lit (f, at) : (y == 3 && x == 0 ? 0.9f : 0.16f), 1.0f }; }); } },
                    { "3  3 x 3, a diagonal sweep loading up", [&] (auto& g, auto r, auto c, double t) { const float f = load (t);
                        dots (g, r, c, 3, false, 0.42f, [&] (int x, int y) { const float at = (float) (x + y) / 5.0f * 0.9f; return std::pair<float, float> { t > 0 ? 0.16f + 0.84f * lit (f, at) : (x + y == 0 ? 0.9f : 0.16f), 1.0f }; }); } },
                    { "4  round grid, filling out from the middle", [&] (auto& g, auto r, auto c, double t) { const float f = load (t);
                        dots (g, r, c, 4, true, 0.42f, [&] (int x, int y) { const float d = std::hypot ((float) x - 1.5f, (float) y - 1.5f) / 2.2f; return std::pair<float, float> { t > 0 ? 0.16f + 0.84f * lit (f, d * 0.9f) : (d < 0.4f ? 0.9f : 0.16f), 1.0f }; }); } },
                    { "5  4 x 4, filling left to right", [&] (auto& g, auto r, auto c, double t) { const float f = load (t);
                        dots (g, r, c, 4, false, 0.42f, [&] (int x, int y) { const float at = (float) x / 4.0f + (float) y * 0.03f; return std::pair<float, float> { t > 0 ? 0.16f + 0.84f * lit (f, at) : (x == 0 && y == 0 ? 0.9f : 0.16f), 1.0f }; }); } },
                    { "6  5 x 5 tiny, a diagonal sweep loading up", [&] (auto& g, auto r, auto c, double t) { const float f = load (t, 4.2);
                        dots (g, r, c, 5, false, 0.4f, [&] (int x, int y) { const float at = (float) (x + y) / 9.0f * 0.92f; return std::pair<float, float> { t > 0 ? 0.14f + 0.86f * lit (f, at) : (x + y == 0 ? 0.9f : 0.14f), 1.0f }; }); } },
                    { "7  diagonal load, the newest dot brightest", [&] (auto& g, auto r, auto c, double t) { const float f = load (t);
                        dots (g, r, c, 4, false, 0.42f, [&] (int x, int y) { const float at = (float) (x + y) / 7.0f * 0.92f, on = lit (f, at), fresh = juce::jmax (0.0f, 1.0f - std::abs (f - at) * 7.0f);
                            return std::pair<float, float> { t > 0 ? 0.14f + 0.55f * on + 0.5f * fresh : (x + y == 0 ? 0.9f : 0.16f), 1.0f + 0.35f * fresh }; }); } },
                    { "8  diagonal load, dots swelling as they light", [&] (auto& g, auto r, auto c, double t) { const float f = load (t);
                        dots (g, r, c, 4, false, 0.5f, [&] (int x, int y) { const float at = (float) (x + y) / 7.0f * 0.92f, on = lit (f, at, 0.14f);
                            return std::pair<float, float> { t > 0 ? 0.16f + 0.84f * on : (x + y == 0 ? 0.9f : 0.16f), 0.55f + 0.45f * (t > 0 ? on : (x + y == 0 ? 1.0f : 0.0f)) }; }); } },
                    { "9  4 x 4 twinkle, slow and soft", [&] (auto& g, auto r, auto c, double t) {
                        dots (g, r, c, 4, false, 0.32f, [&] (int x, int y) { const int i = x + y * 4; const float v = twk (t, i, 0.7); return std::pair<float, float> { v < 0 ? ((i == 5 || i == 10 || i == 15) ? 0.85f : 0.18f) : 0.15f + 0.85f * v * v, 1.0f }; }); } },
                    { "10  5 x 5 tiny twinkle", [&] (auto& g, auto r, auto c, double t) {
                        dots (g, r, c, 5, false, 0.32f, [&] (int x, int y) { const int i = x + y * 5; const float v = twk (t, i * 3 + 1, 0.8); return std::pair<float, float> { v < 0 ? ((i % 6 == 0) ? 0.85f : 0.16f) : 0.14f + 0.86f * v * v * v, 1.0f }; }); } },
                    { "11  4 x 4 twinkle, lit dots swell", [&] (auto& g, auto r, auto c, double t) {
                        dots (g, r, c, 4, false, 0.46f, [&] (int x, int y) { const int i = x + y * 4; const float v = twk (t, i, 0.7), lv = v < 0 ? ((i == 6 || i == 9) ? 0.9f : 0.18f) : 0.15f + 0.85f * v * v; return std::pair<float, float> { lv, 0.6f + 0.4f * lv }; }); } },
                    { "12  3 x 3 twinkle, bigger dots", [&] (auto& g, auto r, auto c, double t) {
                        dots (g, r, c, 3, false, 0.44f, [&] (int x, int y) { const int i = x + y * 3; const float v = twk (t, i * 2, 0.6); return std::pair<float, float> { v < 0 ? (i == 4 ? 0.9f : 0.2f) : 0.18f + 0.82f * v * v, 1.0f }; }); } },
                    { "13  round grid twinkle", [&] (auto& g, auto r, auto c, double t) {
                        dots (g, r, c, 4, true, 0.4f, [&] (int x, int y) { const int i = x + y * 4; const float v = twk (t, i, 0.7); return std::pair<float, float> { v < 0 ? ((i == 5 || i == 10) ? 0.9f : 0.18f) : 0.15f + 0.85f * v * v, 1.0f }; }); } },
                    { "14  2 x 2 circles, swelling in turn", [&] (auto& g, auto r, auto c, double t) {
                        dots (g, r, c, 2, false, 0.62f, [&] (int x, int y) { const int order[] { 0, 1, 3, 2 }; const int i = order[x + y * 2];
                            const float v = t > 0 ? 0.5f + 0.5f * (float) std::sin (t * PI2 / 2.6 - (double) i * PI * 0.5) : (i == 0 ? 1.0f : 0.0f); return std::pair<float, float> { 0.2f + 0.8f * v, 0.6f + 0.4f * v }; }); } },
                    { "15  3 x 3 circles, swelling out from the middle", [&] (auto& g, auto r, auto c, double t) {
                        dots (g, r, c, 3, false, 0.6f, [&] (int x, int y) { const float d = std::abs ((float) x - 1.0f) + std::abs ((float) y - 1.0f);
                            const float v = t > 0 ? 0.5f + 0.5f * (float) std::sin (t * PI2 / 2.6 - (double) d * 1.2) : (d == 0 ? 1.0f : 0.0f); return std::pair<float, float> { 0.2f + 0.8f * v, 0.55f + 0.45f * v }; }); } },
                    { "16  4 x 4 circles, a swelling diagonal wave", [&] (auto& g, auto r, auto c, double t) {
                        dots (g, r, c, 4, false, 0.58f, [&] (int x, int y) { const float v = t > 0 ? 0.5f + 0.5f * (float) std::sin (t * PI2 / 2.8 - (double) (x + y) * 0.8) : ((x + y) == 3 ? 1.0f : 0.0f); return std::pair<float, float> { 0.18f + 0.82f * v, 0.5f + 0.5f * v }; }); } },
                    { "17  round grid, swelling from the middle", [&] (auto& g, auto r, auto c, double t) {
                        dots (g, r, c, 4, true, 0.56f, [&] (int x, int y) { const float d = std::hypot ((float) x - 1.5f, (float) y - 1.5f);
                            const float v = t > 0 ? 0.5f + 0.5f * (float) std::sin (t * PI2 / 2.6 - (double) d * 1.3) : (d < 1.0f ? 1.0f : 0.0f); return std::pair<float, float> { 0.18f + 0.82f * v, 0.5f + 0.5f * v }; }); } },
                    { "18  loads up, then twinkles while full", [&] (auto& g, auto r, auto c, double t) { const double u = std::fmod (juce::jmax (0.0, t), 5.0); const float f = t > 0 ? (float) ease (u / 2.2) * (float) (1.0 - ease ((u - 4.6) / 0.4)) : 0.0f;
                        dots (g, r, c, 4, false, 0.42f, [&] (int x, int y) { const int i = x + y * 4; const float at = (float) (x + y) / 7.0f * 0.92f, on = lit (f, at), tw2 = u > 2.3 ? twk (t, i, 0.8) : 1.0f;
                            return std::pair<float, float> { t > 0 ? 0.16f + 0.84f * on * (0.45f + 0.55f * tw2) : (x + y == 0 ? 0.9f : 0.16f), 1.0f }; }); } },
                    { "19  loads up swelling, then breathes", [&] (auto& g, auto r, auto c, double t) { const double u = std::fmod (juce::jmax (0.0, t), 5.0); const float f = t > 0 ? (float) ease (u / 2.2) * (float) (1.0 - ease ((u - 4.6) / 0.4)) : 0.0f;
                        const float b2 = u > 2.3 ? 0.85f + 0.15f * (float) std::sin ((u - 2.3) * PI2 / 1.6) : 1.0f;
                        dots (g, r, c, 4, false, 0.52f, [&] (int x, int y) { const float at = (float) (x + y) / 7.0f * 0.92f, on = lit (f, at, 0.14f);
                            return std::pair<float, float> { t > 0 ? 0.16f + 0.84f * on * b2 : (x + y == 0 ? 0.9f : 0.16f), 0.55f + 0.45f * (t > 0 ? on * b2 : 0.0f) }; }); } },
                    { "20  the count rises and falls slowly", [&] (auto& g, auto r, auto c, double t) { const float f = t > 0 ? 0.5f + 0.5f * (float) std::sin (t * PI2 / 4.0 - PI * 0.5) : 0.0f;
                        const int ord[] { 0, 5, 10, 15, 1, 4, 6, 9, 11, 14, 2, 8, 7, 13, 3, 12 };
                        dots (g, r, c, 4, false, 0.42f, [&] (int x, int y) { int rank = 0; for (int k2 = 0; k2 < 16; ++k2) if (ord[k2] == x + y * 4) rank = k2;
                            return std::pair<float, float> { t > 0 ? 0.16f + 0.84f * lit (f, (float) rank / 16.0f, 0.06f) : (rank == 0 ? 0.9f : 0.16f), 1.0f }; }); } },
                };
                if (phase == 10) sheet ("Advanced, round 3: loading-up sweeps (1-8), 4 x 4 twinkles (9-13), swelling dots (14-17), mixes (18-20)", "Advanced", adv3, 1.6, "2 Advanced round 3.png");
                if (phase == 10) gridGif ("adv3gif", adv3, 5, 8.0, 86, 86);
                if (phase == 12 || phase == 14 || phase == 15 || phase == 16 || phase == 17 || phase == 18 || phase == 19 || phase == 20 || phase == 21 || phase == 22)
                {
                    auto hash01 = [] (int i, int seed) { unsigned h = (unsigned) (i * 2654435761u) ^ (unsigned) (seed * 40503u); h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return (float) (h % 10000u) / 10000.0f; };
                    auto bars = [&] (juce::Graphics& g, juce::Rectangle<float> b, const std::vector<float>& hs, juce::Colour c, float w, float alpha = 1.0f)
                    { g.setColour (c.withMultipliedAlpha (alpha)); for (size_t i = 0; i < hs.size(); ++i) g.fillRoundedRectangle (juce::Rectangle<float> (w, juce::jmax (w, b.getHeight() * hs[i])).withCentre ({ b.getX() + b.getWidth() * ((float) i + 0.5f) / (float) hs.size(), b.getCentreY() }), w * 0.5f); };
                    auto headAt2 = [&] (juce::Graphics& g, juce::Point<float> tip, juce::Point<float> dir, float h, juce::Colour c, float w)
                    { const auto n = juce::Point<float> (-dir.y, dir.x); juce::Path ch; ch.startNewSubPath (tip - dir * h + n * h); ch.lineTo (tip); ch.lineTo (tip - dir * h - n * h); g.setColour (c); g.strokePath (ch, strk (w)); };
                    const float baseH[] { 0.9f, 0.62f, 0.78f, 0.45f, 0.58f, 0.3f };
                    // ================= export: bars + arrow, unique hover animations =================
                    std::vector<std::pair<juce::String, IconFn>> ex2;
                    const char* exNames[] { "1  bars pulse like a meter, arrow slides out (from 5)", "2  bars rise in turn, then the arrow shoots up (from 6)", "3  bars lie down into the line that becomes the arrow (from 17)",
                                            "4  bars travel right into the arrow head", "5  the tallest bar lifts out as the arrow", "6  bars scroll like a waveform, the arrow glows",
                                            "7  the arrow grows out of the last bar", "8  bars line up into an arrow-head shape", "9  bars bounce, the arrow leaves a dotted trail (up)",
                                            "10  bars in a dotted box, the arrow leaves the corner", "11  bars settle, the arrow's tail stretches", "12  bars shrink to dots, the dots fly out as the arrow" };
                    for (int e = 0; e < 12; ++e)
                    {
                        ex2.push_back ({ exNames[e], [&, e] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t) {
                            const float s = r.getWidth(), w = juce::jmax (1.5f, s * 0.045f), hv = (float) ease (t / 0.3), tt = (float) juce::jmax (0.0, t - 0.3);
                            const float loop = std::fmod (tt, 1.8f) / 1.8f;   // a 1.8 s cycle while hovered
                            std::vector<float> hs (baseH, baseH + 6);
                            const auto bb = juce::Rectangle<float> (r.getX() + s * 0.06f, r.getCentreY() - s * 0.24f, s * 0.48f, s * 0.48f);
                            auto arrowRight = [&] (float x0, float x1, juce::Colour col) { g.setColour (col); g.drawLine (x0, r.getCentreY(), x1, r.getCentreY(), w); headAt2 (g, { x1, r.getCentreY() }, { 1, 0 }, s * 0.1f, col, w); };
                            auto arrowUp = [&] (juce::Point<float> from, juce::Point<float> to, juce::Colour col) { g.setColour (col); g.drawLine ({ from, to }, w); headAt2 (g, to, (to - from) / juce::jmax (0.01f, from.getDistanceFrom (to)), s * 0.1f, col, w); };
                            switch (e)
                            {
                                case 0: { for (size_t i = 0; i < hs.size(); ++i) hs[i] *= 1.0f - 0.45f * hv * (0.5f + 0.5f * std::sin (tt * 7.0f + (float) i * 1.3f));
                                          bars (g, bb, hs, c, w); const float m = s * 0.08f * hv * std::sin (loop * PI2); arrowRight (bb.getRight() + s * 0.08f + m, r.getRight() - s * 0.06f + m, c); } break;
                                case 1: { const auto b2 = bb.withY (r.getY() + s * 0.36f).withHeight (s * 0.44f);
                                          for (size_t i = 0; i < hs.size(); ++i) { const float on = t > 0 ? juce::jlimit (0.0f, 1.0f, loop * 8.0f - (float) i) : 1.0f; hs[i] *= 0.3f + 0.7f * on; }
                                          bars (g, b2, hs, c, w); const float shoot = t > 0 ? juce::jlimit (0.0f, 1.0f, (loop - 0.75f) * 6.0f) : 0.0f;
                                          arrowUp ({ r.getX() + s * 0.58f, r.getY() + s * 0.44f }, { r.getRight() - s * 0.1f + s * 0.08f * shoot, r.getY() + s * 0.12f - s * 0.08f * shoot }, c.interpolatedWith (C.brighter (0.4f), shoot)); } break;
                                case 2: { const float lie = t > 0 ? (float) ease (juce::jlimit (0.0, 1.0, (double) loop * 2.2)) * (1.0f - (float) ease ((loop - 0.85) / 0.15)) : 0.0f;
                                          for (size_t i = 0; i < hs.size(); ++i) hs[i] = hs[i] * (1.0f - lie) + 0.0f;
                                          bars (g, bb, hs, c, w); const float x1 = bb.getX() + (r.getRight() - s * 0.06f - bb.getX()) * (0.55f + 0.45f * lie);
                                          g.setColour (c.withAlpha (0.4f + 0.6f * lie)); g.drawLine (bb.getX() + (bb.getWidth() + s * 0.06f) * (1.0f - lie), r.getCentreY(), x1, r.getCentreY(), w); headAt2 (g, { x1, r.getCentreY() }, { 1, 0 }, s * 0.1f, c, w); } break;
                                case 3: { const float shift = t > 0 ? loop : 0.0f;
                                          for (int i = 0; i < 6; ++i) { float u = std::fmod ((float) i / 6.0f + shift * 0.34f, 1.0f); const float x = r.getX() + s * 0.06f + s * 0.6f * u, h = s * 0.48f * baseH[i] * (1.0f - u * 0.9f);
                                              g.setColour (c.withAlpha (1.0f - u * 0.5f)); g.fillRoundedRectangle (juce::Rectangle<float> (w, juce::jmax (w, h)).withCentre ({ x, r.getCentreY() }), w * 0.5f); }
                                          headAt2 (g, { r.getRight() - s * 0.08f, r.getCentreY() }, { 1, 0 }, s * 0.12f, c, w * 1.1f); } break;
                                case 4: { const float lift = t > 0 ? (float) ease (juce::jlimit (0.0, 1.0, (double) loop * 2.0)) : 0.0f; hs[0] = 0.0f;
                                          bars (g, bb.translated (s * 0.06f, s * 0.1f), hs, c, w); const auto bx = bb.translated (s * 0.06f, s * 0.1f).getX() + bb.getWidth() / 12.0f;
                                          arrowUp ({ bx, r.getCentreY() + s * 0.32f - s * 0.12f * lift }, { bx + s * 0.3f * lift, r.getY() + s * 0.14f - s * 0.06f * lift }, c.interpolatedWith (C.brighter (0.4f), lift)); } break;
                                case 5: { for (size_t i = 0; i < hs.size(); ++i) hs[i] = 0.25f + 0.7f * std::abs (std::sin ((float) i * 0.9f + tt * 3.0f)) * (t > 0 ? 1.0f : 0.0f) + (t > 0 ? 0.0f : baseH[i] - 0.25f);
                                          bars (g, bb, hs, c, w); if (hv > 0) drawGlow (g, { r.getRight() - s * 0.2f, r.getCentreY() }, s * 0.22f, C, 0.35f * hv); arrowRight (bb.getRight() + s * 0.08f, r.getRight() - s * 0.06f, c.interpolatedWith (C.brighter (0.4f), hv)); } break;
                                case 6: { const float grow = t > 0 ? (float) ease (juce::jlimit (0.0, 1.0, (double) loop * 2.5)) : 0.6f; hs[5] = 0.0f; bars (g, bb, hs, c, w);
                                          const float x0 = bb.getX() + bb.getWidth() * 11.0f / 12.0f; arrowRight (x0, x0 + (r.getRight() - s * 0.06f - x0) * grow, c); } break;
                                case 7: { const float k2 = t > 0 ? (float) ease (juce::jlimit (0.0, 1.0, (double) loop * 2.0)) * (1.0f - (float) ease ((loop - 0.8) / 0.2)) : 0.0f; const float target[] { 0.25f, 0.4f, 0.55f, 0.7f, 0.85f, 0.25f };
                                          for (size_t i = 0; i < hs.size(); ++i) hs[i] = hs[i] * (1.0f - k2) + target[i] * k2; bars (g, bb.withWidth (s * 0.7f), hs, c, w);
                                          headAt2 (g, { r.getRight() - s * 0.06f, r.getCentreY() }, { 1, 0 }, s * 0.16f * k2 + 0.001f, c.withAlpha (k2), w); } break;
                                case 8: { for (size_t i = 0; i < hs.size(); ++i) hs[i] *= 0.7f + 0.3f * (t > 0 ? std::abs (std::sin (tt * 6.0f + (float) i)) : 1.0f);
                                          const auto b2 = bb.withY (r.getY() + s * 0.38f).withHeight (s * 0.42f); bars (g, b2, hs, c, w);
                                          const auto from = juce::Point<float> (r.getX() + s * 0.6f, r.getY() + s * 0.48f), to = juce::Point<float> (r.getRight() - s * 0.1f, r.getY() + s * 0.12f);
                                          if (t > 0) { g.setColour (C.brighter (0.3f)); for (int i = 0; i < 4; ++i) { const float u = std::fmod (loop + (float) i * 0.25f, 1.0f); g.fillEllipse (juce::Rectangle<float> (w, w).withCentre (from + (to - from) * u)); } }
                                          arrowUp (from, to, c); } break;
                                case 9: { const auto box = juce::Rectangle<float> (s * 0.58f, s * 0.58f).withPosition (r.getX() + s * 0.06f, r.getY() + s * 0.34f);
                                          juce::Path bxp; bxp.addRoundedRectangle (box, s * 0.08f); juce::Path d; const float dash[] { 3.0f, 3.0f }; juce::PathStrokeType (1.2f).createDashedStroke (d, bxp, dash, 2); g.setColour (c.withAlpha (0.5f)); g.fillPath (d);
                                          bars (g, box.reduced (s * 0.08f), hs, c, w * 0.9f); const float m = s * 0.06f * hv * (0.5f + 0.5f * std::sin (tt * 4.0f));
                                          arrowUp ({ box.getRight() - s * 0.12f, box.getY() + s * 0.12f }, { r.getRight() - s * 0.06f + m, r.getY() + s * 0.06f - m }, c); } break;
                                case 10: { for (size_t i = 0; i < hs.size(); ++i) hs[i] *= t > 0 ? 0.6f + 0.4f * (float) std::exp (-tt * 1.5f) * std::abs (std::cos (tt * 9.0f + (float) i)) : 1.0f;
                                           bars (g, bb, hs, c, w); const float st = hv * (0.5f + 0.5f * std::sin (tt * 2.5f)); arrowRight (bb.getRight() + s * 0.08f - s * 0.05f * st, r.getRight() - s * 0.06f + s * 0.04f * st, c); } break;
                                default: { const float k3 = t > 0 ? (float) ease (juce::jlimit (0.0, 1.0, (double) loop * 2.0)) : 0.0f;
                                           for (int i = 0; i < 6; ++i) { const float bx = bb.getX() + bb.getWidth() * ((float) i + 0.5f) / 6.0f, h = s * 0.48f * baseH[i] * (1.0f - k3) + w * k3;
                                               const float fly = k3 * juce::jlimit (0.0f, 1.0f, loop * 2.0f - (float) i * 0.1f); const float x = bx + (r.getRight() - s * 0.18f - bx) * fly * 0.9f;
                                               g.setColour (c.withAlpha (1.0f - 0.3f * fly)); g.fillRoundedRectangle (juce::Rectangle<float> (w, juce::jmax (w, h)).withCentre ({ x, r.getCentreY() }), w * 0.5f); }
                                           headAt2 (g, { r.getRight() - s * 0.06f, r.getCentreY() }, { 1, 0 }, s * 0.1f, c, w); } break;
                            }
                        } });
                    }
                    if (phase == 12) sheet ("Export sound, round 2: bars + an arrow (from your 5, 6, 17), each with its own hover animation (see the GIF)", "Export sound", ex2, 0.9, "1 Export sound round 2.png");
                    if (phase == 12) gridGif ("ex2gif", ex2, 4, 6.0, 90, 90);

                    // ================= drag to DAW: 10 with a cursor, 10 without; more DAW (lanes, timeline, slots) =================
                    auto cursor2 = [&] (juce::Graphics& g, juce::Point<float> tip, float h, juce::Colour c, float w)
                    {
                        juce::Path p; p.startNewSubPath (tip); p.lineTo (tip.x, tip.y + h); p.lineTo (tip.x + h * 0.24f, tip.y + h * 0.78f);
                        p.lineTo (tip.x + h * 0.4f, tip.y + h * 1.1f); p.lineTo (tip.x + h * 0.55f, tip.y + h * 1.03f); p.lineTo (tip.x + h * 0.4f, tip.y + h * 0.72f); p.lineTo (tip.x + h * 0.7f, tip.y + h * 0.72f); p.closeSubPath();
                        g.setColour (page()); g.fillPath (p); g.setColour (c); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    };
                    auto clip2 = [&] (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour c, float w, float alpha = 1.0f, bool filled = false)
                    {
                        g.setColour (page()); g.fillRoundedRectangle (b, b.getHeight() * 0.25f);
                        g.setColour (c.withMultipliedAlpha (alpha * (filled ? 0.3f : 0.0f))); g.fillRoundedRectangle (b, b.getHeight() * 0.25f);
                        g.setColour (c.withMultipliedAlpha (alpha)); g.drawRoundedRectangle (b, b.getHeight() * 0.25f, w);
                        const auto in = b.reduced (b.getWidth() * 0.12f, b.getHeight() * 0.24f);
                        for (int i = 0; i < 7; ++i) g.fillRoundedRectangle (juce::Rectangle<float> (w * 0.8f, juce::jmax (w * 0.8f, in.getHeight() * (0.95f - 0.11f * (float) i))).withCentre ({ in.getX() + in.getWidth() * ((float) i + 0.5f) / 7.0f, in.getCentreY() }), w * 0.4f);
                    };
                    auto lanes = [&] (juce::Graphics& g, juce::Rectangle<float> b, int n, juce::Colour c, int litLane = -1, float lit = 0.0f)
                    {
                        for (int i = 0; i < n; ++i) { const auto ln = juce::Rectangle<float> (b.getX(), b.getY() + b.getHeight() * (float) i / (float) n, b.getWidth(), b.getHeight() / (float) n).reduced (0, 1.5f);
                            g.setColour (c.withAlpha (0.12f).interpolatedWith (C, i == litLane ? 0.4f * lit : 0.0f)); g.fillRoundedRectangle (ln, 2.0f); }
                    };
                    auto dashedRect = [&] (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour c) { juce::Path p; p.addRoundedRectangle (b, b.getHeight() * 0.25f); juce::Path d; const float dash[] { 3.0f, 2.5f }; juce::PathStrokeType (1.2f).createDashedStroke (d, p, dash, 2); g.setColour (c); g.fillPath (d); };
                    const char* dNames[] { "1  cursor drags a clip along dots into the lanes", "2  cursor + clip, a ghost left behind", "3  cursor + two clips in 3D, fanning", "4  cursor drops a clip, the lane lights",
                                           "5  cursor + clip snapping to the grid", "6  cursor places a clip at the playhead", "7  cursor carries a clip from the plugin window to the DAW window", "8  cursor + clip on a dotted arc into a track",
                                           "9  cursor + three clips fanning out", "10  cursor fills a dashed drop slot",
                                           "11  a clip slides along dots into the lanes", "12  plugin window to DAW window, the clip travels", "13  lanes: a new clip fades in", "14  a clip with a ghost trail into a lane",
                                           "15  stacked clips lifting in 3D", "16  a clip drops into its dashed slot", "17  timeline ruler + the clip at the playhead", "18  a lane lights and its wave draws in",
                                           "19  a clip arcs over (dots) into a track", "20  one clip copies itself into the lanes" };
                    std::vector<std::pair<juce::String, IconFn>> drag2;
                    for (int d = 0; d < 20; ++d)
                    {
                        drag2.push_back ({ dNames[d], [&, d] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t) {
                            const float s = r.getWidth(), w = juce::jmax (1.2f, s * 0.032f), tt = (float) juce::jmax (0.0, t - 0.3);
                            const float u = t > 0 ? (float) ease (std::fmod (tt, 2.0f) / 1.4f) : 0.0f;   // a 2 s drag cycle: moves for 1.4 s, then rests
                            const bool cur = d < 10; const int k2 = d % 10;
                            const auto ln = juce::Rectangle<float> (s * 0.5f, s * 0.42f).withPosition (r.getRight() - s * 0.54f, r.getBottom() - s * 0.5f);
                            const auto clipStart = juce::Rectangle<float> (s * 0.36f, s * 0.2f).withPosition (r.getX() + s * 0.04f, r.getY() + s * 0.1f);
                            const auto clipEnd = juce::Rectangle<float> (s * 0.3f, ln.getHeight() / 3.0f - 3.0f).withPosition (ln.getX() + s * 0.06f, ln.getY() + ln.getHeight() / 3.0f + 1.5f);
                            auto lerpR = [] (juce::Rectangle<float> a, juce::Rectangle<float> b, float f) { return juce::Rectangle<float> (a.getX() + (b.getX() - a.getX()) * f, a.getY() + (b.getY() - a.getY()) * f, a.getWidth() + (b.getWidth() - a.getWidth()) * f, a.getHeight() + (b.getHeight() - a.getHeight()) * f); };
                            juce::Rectangle<float> cr = lerpR (clipStart, clipEnd, u);
                            switch (k2)
                            {
                                case 0: { lanes (g, ln, 3, c); g.setColour (c.withAlpha (0.45f)); for (int i = 0; i < 6; ++i) { const float f = (float) i / 6.0f; g.fillEllipse (juce::Rectangle<float> (w * 1.2f, w * 1.2f).withCentre (lerpR (clipStart, clipEnd, f).getCentre())); } clip2 (g, cr, c, w); } break;
                                case 1: { lanes (g, ln, 3, c); clip2 (g, clipStart, c, w, 0.25f); clip2 (g, cr, c, w); } break;
                                case 2: { lanes (g, ln, 3, c); const float fan = 0.4f + 0.6f * (t > 0 ? (float) std::sin (tt * 2.0f) * 0.5f + 0.5f : 0.0f); clip2 (g, cr.translated (s * 0.06f * fan, -s * 0.08f * fan), c, w, 0.45f); clip2 (g, cr, c, w); } break;
                                case 3: { const float landed = juce::jlimit (0.0f, 1.0f, (u - 0.85f) * 6.6f); lanes (g, ln, 3, c, 1, landed); if (landed > 0) drawGlow (g, clipEnd.getCentre(), s * 0.3f, C, 0.3f * landed); clip2 (g, cr, c.interpolatedWith (C.brighter (0.4f), landed), w); } break;
                                case 4: { lanes (g, ln, 3, c); g.setColour (c.withAlpha (0.25f)); for (int i = 0; i <= 5; ++i) { const float x = ln.getX() + ln.getWidth() * (float) i / 5.0f; g.drawLine (x, ln.getY() - 3, x, ln.getBottom(), 0.8f); }
                                          auto snap = cr; if (u > 0.85f) snap.setX (ln.getX() + std::round ((cr.getX() - ln.getX()) / (ln.getWidth() / 5.0f)) * ln.getWidth() / 5.0f); clip2 (g, snap, c, w); cr = snap; } break;
                                case 5: { lanes (g, ln, 3, c); const float px = ln.getX() + ln.getWidth() * 0.28f; g.setColour (C.brighter (0.3f)); g.drawLine (px, ln.getY() - s * 0.08f, px, ln.getBottom(), 1.4f);
                                          juce::Path tri; tri.addTriangle (px - 3.5f, ln.getY() - s * 0.1f, px + 3.5f, ln.getY() - s * 0.1f, px, ln.getY() - s * 0.05f); g.fillPath (tri); clip2 (g, cr.withX (cr.getX() + (px - clipEnd.getX()) * u), c, w); cr = cr.withX (cr.getX() + (px - clipEnd.getX()) * u); } break;
                                case 6: { const auto pw = juce::Rectangle<float> (s * 0.4f, s * 0.32f).withPosition (r.getX() + s * 0.02f, r.getY() + s * 0.06f); const auto dw = juce::Rectangle<float> (s * 0.56f, s * 0.48f).withPosition (r.getRight() - s * 0.58f, r.getBottom() - s * 0.52f);
                                          g.setColour (c.withAlpha (0.55f)); g.drawRoundedRectangle (pw, 3.0f, 1.2f); g.drawRoundedRectangle (dw, 3.0f, 1.2f); g.drawLine (dw.getX(), dw.getY() + s * 0.07f, dw.getRight(), dw.getY() + s * 0.07f, 1.0f); g.drawLine (pw.getX(), pw.getY() + s * 0.06f, pw.getRight(), pw.getY() + s * 0.06f, 1.0f);
                                          lanes (g, dw.withTrimmedTop (s * 0.1f).reduced (s * 0.03f), 3, c); cr = lerpR (juce::Rectangle<float> (s * 0.24f, s * 0.14f).withCentre (pw.getCentre().translated (0, s * 0.03f)), juce::Rectangle<float> (s * 0.24f, s * 0.1f).withCentre (dw.getCentre().translated (0, s * 0.04f)), u); clip2 (g, cr, c, w); } break;
                                case 7: { lanes (g, ln, 3, c); juce::Path arc; arc.startNewSubPath (clipStart.getCentre()); arc.quadraticTo (r.getRight() - s * 0.1f, r.getY() + s * 0.02f, clipEnd.getCentre().x, clipEnd.getCentre().y);
                                          g.setColour (c.withAlpha (0.45f)); for (int i = 0; i < 8; ++i) g.fillEllipse (juce::Rectangle<float> (w, w).withCentre (arc.getPointAlongPath (arc.getLength() * (float) i / 8.0f)));
                                          cr = juce::Rectangle<float> (clipStart.getWidth() * (1.0f - 0.2f * u), clipStart.getHeight() * (1.0f - 0.3f * u)).withCentre (arc.getPointAlongPath (arc.getLength() * u)); clip2 (g, cr, c, w); } break;
                                case 8: { lanes (g, ln, 3, c); const float fan = t > 0 ? 0.5f + 0.5f * (float) std::sin (tt * 2.2f) : 0.3f; for (int i = 2; i >= 0; --i) clip2 (g, cr.translated ((float) i * s * 0.05f * fan, (float) i * s * 0.06f * fan).withHeight (cr.getHeight()), c, w, i == 0 ? 1.0f : 0.35f + 0.2f * (float) (2 - i)); } break;
                                default: { lanes (g, ln, 3, c); const float filled = juce::jlimit (0.0f, 1.0f, (u - 0.85f) * 6.6f); dashedRect (g, clipEnd, c.withAlpha (0.7f - 0.5f * filled));
                                           if (filled > 0) { g.setColour (C.withAlpha (0.25f * filled)); g.fillRoundedRectangle (clipEnd, clipEnd.getHeight() * 0.25f); } clip2 (g, cr, c, w); } break;
                            }
                            if (cur) cursor2 (g, cr.getCentre().translated (s * 0.04f, s * 0.02f), s * 0.3f, c, w);
                        } });
                    }
                    if (phase == 12) sheet ("Drag to DAW, round 2: 1-10 with a cursor, 11-20 without; the DAW shown as lanes, slots, a timeline (see the GIF)", "Drag to DAW", drag2, 0.9, "2 Drag to DAW round 2.png");
                    if (phase == 12) gridGif ("drag2gif", drag2, 5, 6.0, 96, 96);

                    // ================= knobs, round 2: 30, glow growing with the value (from your 6, 11, 2, 5) =================
                    const float ka0 = PI * 1.25f, ka1 = PI * 2.75f;
                    auto kang = [&] (float v) { return ka0 + (ka1 - ka0) * v; };
                    auto kring = [] (juce::Point<float> c2, float rr, float a) { return juce::Point<float> (c2.x + std::sin (a) * rr, c2.y - std::cos (a) * rr); };
                    auto karc = [&] (juce::Point<float> c2, float rr, float from, float to) { juce::Path p; p.addCentredArc (c2.x, c2.y, rr, rr, 0.0f, from, to, true); return p; };
                    struct KS { const char* name; int ring, halo, bodyMode, ptr; };
                    // ring: 0 none, 1 ticks, 2 dots lit, 3 dots swelling near value (11), 4 fading arc (5), 5 glow arc, 6 dashes swelling, 7 two dot rows, 8 dots growing with value, 9 dots + fading arc
                    // halo: 0 none, 1 grows with value (6), 2 grows + breathes on hover, 3 arc-shaped glow, 4 concentric glow rings
                    // body: 0 plain, 1 glows from within (tinted by value), 2 liquid level, 3 lens (rim lit), 4 dark with coloured edge
                    // ptr: 0 line, 1 dot, 2 notch glowing, 3 none, 4 three dots
                    const KS ks[] { { "1  11's swelling dots + a halo growing with the value", 3, 1, 0, 0 }, { "2  11 + the body glowing from within", 3, 0, 1, 0 }, { "3  6, bigger: the halo grows and brightens", 0, 1, 0, 0 },
                                    { "4  6 + a dim dot ring", 2, 1, 0, 1 }, { "5  2's lit dots + inner glow", 2, 0, 1, 0 }, { "6  2 + a halo growing with the value", 2, 1, 0, 0 },
                                    { "7  5's fading arc + a halo", 4, 1, 0, 0 }, { "8  5 + the body glowing from within", 4, 0, 1, 0 }, { "9  11, each swelling dot glowing", 3, 3, 0, 1 },
                                    { "10  dots growing along the arc + halo", 8, 1, 0, 0 }, { "11  halo only + a value dot on the rim", 0, 1, 4, 1 }, { "12  halo + three-dot pointer", 0, 1, 0, 4 },
                                    { "13  a soft glowing arc, no hard line", 5, 0, 0, 3 }, { "14  a lens: the rim lights with the value", 0, 1, 3, 0 }, { "15  11 + glow that breathes on hover", 3, 2, 0, 0 },
                                    { "16  two rows of dots + inner glow", 7, 0, 1, 0 }, { "17  fading arc with dots over it", 9, 1, 0, 0 }, { "18  11 + 5 + 6 together", 9, 1, 1, 0 },
                                    { "19  light leaking out of the pointer notch", 2, 1, 0, 2 }, { "20  a liquid level of light inside", 2, 0, 2, 3 }, { "21  glow rings, more with the value", 0, 4, 0, 0 },
                                    { "22  dashes swelling near the value", 6, 1, 0, 0 }, { "23  11 + dark body with a coloured edge", 3, 1, 4, 1 }, { "24  arc glow + inner glow", 5, 1, 1, 3 },
                                    { "25  ticks + inner glow", 1, 0, 1, 0 }, { "26  2 + lens", 2, 0, 3, 0 }, { "27  big halo, thin ring, a pointer dot", 5, 1, 4, 1 },
                                    { "28  11 + liquid level", 3, 0, 2, 3 }, { "29  a glowing dot only + halo", 0, 2, 4, 1 }, { "30  dots growing + lens + breathing", 8, 2, 3, 0 } };
                    auto knob2 = [&] (juce::Graphics& g, const KS& k, juce::Point<float> c2, float rr, float v, juce::Colour col, float hv, double t)
                    {
                        const float av = kang (v), breath = k.halo == 2 ? 0.8f + 0.2f * hv * std::sin ((float) t * PI2 / 2.2f) : 1.0f;
                        // halo first (behind)
                        if (k.halo == 1 || k.halo == 2) drawGlow (g, c2, rr * (1.0f + 1.0f * v) * breath, col, (0.06f + 0.4f * v + 0.08f * hv) * breath);
                        if (k.halo == 3) for (int i = 0; i <= 10; ++i) { const float f = v * (float) i / 10.0f; drawGlow (g, kring (c2, rr, kang (f)), rr * 0.5f, col, 0.08f + 0.12f * (float) i / 10.0f); }
                        if (k.halo == 4) for (int i = 0; i < 4; ++i) if (v > (float) i * 0.25f) { g.setColour (col.withAlpha (0.12f + 0.1f * hv)); g.drawEllipse (juce::Rectangle<float> (rr * (2.3f + 0.35f * (float) i), rr * (2.3f + 0.35f * (float) i)).withCentre (c2), 1.2f); drawGlow (g, c2, rr * (1.3f + 0.2f * (float) i), col, 0.05f); }
                        // ring
                        const juce::Colour off = juce::Colours::white.withAlpha (0.1f);
                        switch (k.ring)
                        {
                            case 1: for (int i = 0; i <= 24; ++i) { const float a = kang ((float) i / 24.0f); g.setColour (a <= av + 0.001f ? col : off); g.drawLine ({ kring (c2, rr * 0.88f, a), kring (c2, rr * 1.06f, a) }, rr * 0.05f); } break;
                            case 2: for (int i = 0; i <= 16; ++i) { const float a = kang ((float) i / 16.0f); g.setColour (a <= av + 0.001f ? col : off); g.fillEllipse (juce::Rectangle<float> (rr * 0.13f, rr * 0.13f).withCentre (kring (c2, rr, a))); } break;
                            case 3: case 9: if (k.ring == 9) { for (int i = 0; i < 24; ++i) { const float f0 = (float) i / 24.0f * v, f1 = (float) (i + 1) / 24.0f * v; g.setColour (col.withAlpha (0.08f + 0.5f * (float) (i + 1) / 24.0f)); g.strokePath (karc (c2, rr * 0.86f, kang (f0), kang (f1) + 0.01f), juce::PathStrokeType (rr * 0.1f)); } }
                                    for (int i = 0; i <= 18; ++i) { const float f = (float) i / 18.0f, near = juce::jmax (0.0f, 1.0f - std::abs (f - v) * 6.0f); const auto p = kring (c2, rr, kang (f)); const float d = rr * (0.09f + 0.12f * near);
                                        if (k.halo == 3 && f <= v) drawGlow (g, p, d * 2.5f, col, 0.25f * (0.4f + near)); g.setColour (f <= v + 0.001f ? col.withAlpha (0.5f + 0.5f * near) : off); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p)); } break;
                            case 4: g.setColour (off.withAlpha (0.07f)); g.strokePath (karc (c2, rr, ka0, ka1), strk (rr * 0.08f));
                                    for (int i = 0; i < 24; ++i) { const float f0 = (float) i / 24.0f * v, f1 = (float) (i + 1) / 24.0f * v; g.setColour (col.withAlpha (0.1f + 0.9f * (float) (i + 1) / 24.0f)); g.strokePath (karc (c2, rr, kang (f0), kang (f1) + 0.01f), juce::PathStrokeType (rr * 0.12f)); } break;
                            case 5: { const auto p = karc (c2, rr, ka0, av); g.setColour (col.withAlpha (0.12f)); g.strokePath (p, strk (rr * 0.5f)); g.setColour (col.withAlpha (0.25f)); g.strokePath (p, strk (rr * 0.25f)); g.setColour (col.withAlpha (0.8f)); g.strokePath (p, strk (rr * 0.07f)); } break;
                            case 6: for (int i = 0; i < 16; ++i) { const float f0 = (float) i / 16.0f, near = juce::jmax (0.0f, 1.0f - std::abs (f0 - v) * 5.0f); g.setColour (f0 <= v ? col.withAlpha (0.5f + 0.5f * near) : off); g.strokePath (karc (c2, rr, kang (f0), kang (f0 + 0.03f)), strk (rr * (0.06f + 0.1f * near))); } break;
                            case 7: for (int row = 0; row < 2; ++row) for (int i = 0; i <= 16; ++i) { const float f = (float) i / 16.0f; g.setColour (f <= v + 0.001f ? col.withAlpha (row == 0 ? 1.0f : 0.5f) : off); g.fillEllipse (juce::Rectangle<float> (rr * 0.09f, rr * 0.09f).withCentre (kring (c2, rr * (row == 0 ? 1.0f : 0.85f), kang (f)))); } break;
                            case 8: for (int i = 0; i <= 16; ++i) { const float f = (float) i / 16.0f, d = rr * (0.05f + 0.12f * f); g.setColour (f <= v + 0.001f ? col : off); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (kring (c2, rr, kang (f)))); } break;
                            default: break;
                        }
                        // body
                        const float bk = k.ring == 0 ? 0.86f : 0.62f;
                        const auto bodyR = juce::Rectangle<float> (rr * 2 * bk, rr * 2 * bk).withCentre (c2);
                        { juce::ColourGradient b2 (control().brighter (0.12f), c2.x, c2.y - rr, control().darker (0.4f), c2.x, c2.y + rr, false); g.setGradientFill (b2); g.fillEllipse (bodyR); }
                        if (k.bodyMode == 1) { juce::ColourGradient in (col.withAlpha (0.15f + 0.55f * v), c2.x, c2.y, col.withAlpha (0.0f), c2.x + bodyR.getWidth() * 0.5f, c2.y, true); g.setGradientFill (in); g.fillEllipse (bodyR); }
                        if (k.bodyMode == 2) { g.saveState(); juce::Path cl; cl.addEllipse (bodyR); g.reduceClipRegion (cl); const float lvl = bodyR.getBottom() - bodyR.getHeight() * v;
                                               juce::ColourGradient lq (col.withAlpha (0.65f), c2.x, lvl, col.withAlpha (0.2f), c2.x, bodyR.getBottom(), false); g.setGradientFill (lq); g.fillRect (bodyR.withTop (lvl)); g.setColour (col.brighter (0.4f)); g.drawLine (bodyR.getX(), lvl, bodyR.getRight(), lvl, 1.2f); g.restoreState(); }
                        if (k.bodyMode == 3) { g.setColour (col.withAlpha (0.2f + 0.7f * v)); g.drawEllipse (bodyR, 1.0f + 1.6f * v); drawGlow (g, c2, bodyR.getWidth() * 0.6f, col, 0.08f + 0.2f * v); }
                        if (k.bodyMode == 4) { g.setColour (page()); g.fillEllipse (bodyR); g.setColour (col.withAlpha (0.35f + 0.4f * v)); g.drawEllipse (bodyR, 1.2f); }
                        // pointer
                        switch (k.ptr)
                        {
                            case 0: g.setColour (juce::Colours::white.withAlpha (0.92f)); g.drawLine ({ kring (c2, rr * 0.05f, av), kring (c2, rr * bk * 0.8f, av) }, rr * 0.07f); break;
                            case 1: { const auto p = kring (c2, k.ring == 0 ? rr * 1.02f : rr * bk * 0.65f, av); drawGlow (g, p, rr * 0.45f, col, 0.5f); g.setColour (col.brighter (0.5f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.18f, rr * 0.18f).withCentre (p)); } break;
                            case 2: { const auto p = kring (c2, rr * bk * 0.7f, av); drawGlow (g, p, rr * (0.4f + 0.5f * v), col, 0.4f + 0.3f * v); g.setColour (col.brighter (0.5f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.16f, rr * 0.16f).withCentre (p)); } break;
                            case 4: for (int i = 0; i < 3; ++i) { g.setColour (juce::Colours::white.withAlpha (0.5f + 0.25f * (float) i)); g.fillEllipse (juce::Rectangle<float> (rr * 0.09f, rr * 0.09f).withCentre (kring (c2, rr * bk * (0.25f + 0.22f * (float) i), av))); } break;
                            default: break;
                        }
                    };
                    if (phase == 18 || phase == 19 || phase == 20 || phase == 21 || phase == 22)
                    {
                        // round 3's knob 5 (two rows, swelling glowing dots) and knob 10 (one row, swelling glowing dots), the pointer a glowing strip
                        struct K5 { const char* name; int rows; bool dotGlow; float inner; float barFrom, barTo; bool taper; float barW; };
                        const K5 k5s[] {
                            { "1  knob 5, the pointer a glowing strip", 2, true, 0.0f, 0.2f, 0.9f, false, 1.0f },
                            { "2  knob 10, the pointer a glowing strip", 1, true, 0.0f, 0.2f, 0.9f, false, 1.0f },
                            { "3  knob 5, a longer strip reaching the dots", 2, true, 0.0f, 0.15f, 1.08f, false, 1.0f },
                            { "4  knob 5, strip + a swelling glow at the value", 2, true, 0.0f, 0.2f, 0.9f, true, 1.0f },
                            { "5  knob 10, strip + a swelling glow at the value", 1, true, 0.0f, 0.2f, 0.9f, true, 1.0f },
                            { "6  knob 10, a thicker strip", 1, true, 0.0f, 0.2f, 0.9f, false, 1.5f },
                            { "7  knob 10, a longer strip reaching the dots", 1, true, 0.0f, 0.15f, 1.08f, false, 1.0f },
                            { "8  knob 5, a thicker strip", 2, true, 0.0f, 0.2f, 0.9f, false, 1.5f },
                        };
                        auto knob5 = [&] (juce::Graphics& g, const K5& k, juce::Point<float> c2, float rr, float v, juce::Colour col, float hv)
                        {
                            const float av = kang (v); const juce::Colour off = juce::Colours::white.withAlpha (0.1f);
                            for (int row = 0; row < k.rows; ++row)
                            {
                                const float rad = rr * (1.0f - 0.15f * (float) row), dotK = 1.0f - 0.18f * (float) row; const int n = 18 - row * 3;
                                for (int i = 0; i <= n; ++i)
                                {
                                    const float f = (float) i / (float) n, near = juce::jmax (0.0f, 1.0f - std::abs (f - v) * 6.0f);
                                    const float d = rr * (0.08f + 0.12f * near) * dotK; const auto p = kring (c2, rad, kang (f)); const bool on = f <= v + 0.001f;
                                    if (k.dotGlow && on) drawGlow (g, p, d * 2.6f, col, 0.22f * (0.4f + near));
                                    g.setColour (on ? col.withAlpha ((0.5f + 0.5f * near) * (row == 0 ? 1.0f : 0.75f)).brighter (0.2f * hv) : off); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p));
                                }
                            }
                            if (k.taper)
                            {   // a short swelling strip of light riding at the value on the outer row
                                for (int i = 0; i < 14; ++i) { const float f0 = v - 0.12f + 0.24f * (float) i / 14.0f, f1 = f0 + 0.24f / 14.0f + 0.002f; if (f1 < 0.0f || f0 > 1.0f) continue;
                                    const float near = 1.0f - std::abs ((f0 + f1) * 0.5f - v) / 0.12f; const auto p = karc (c2, rr, kang (juce::jmax (0.0f, f0)), kang (juce::jmin (1.0f, f1)));
                                    g.setColour (col.withAlpha (0.12f * near)); g.strokePath (p, juce::PathStrokeType (rr * 0.4f * near)); g.setColour (col.withAlpha (0.5f * near)); g.strokePath (p, juce::PathStrokeType (rr * 0.12f * near)); }
                            }
                            const float bk = k.rows == 1 ? 0.62f : 0.56f;
                            const auto bodyR = juce::Rectangle<float> (rr * 2 * bk, rr * 2 * bk).withCentre (c2);
                            { juce::ColourGradient b2 (control().brighter (0.12f), c2.x, c2.y - rr, control().darker (0.4f), c2.x, c2.y + rr, false); g.setGradientFill (b2); g.fillEllipse (bodyR); }
                            if (k.inner > 0) { const float rad = bodyR.getWidth() * 0.5f * k.inner; juce::ColourGradient in (col.withAlpha (0.2f + 0.6f * v), c2.x, c2.y, col.withAlpha (0.0f), c2.x + rad, c2.y, true); g.setGradientFill (in); g.fillEllipse (juce::Rectangle<float> (rad * 2, rad * 2).withCentre (c2)); }
                            // the pointer: a glowing strip
                            const juce::Line<float> l (kring (c2, rr * bk * k.barFrom, av), kring (c2, rr * bk * k.barTo, av));
                            g.setColour (col.withAlpha (0.16f + 0.08f * hv)); g.drawLine (l, rr * 0.32f * k.barW);
                            g.setColour (col.withAlpha (0.34f + 0.1f * hv)); g.drawLine (l, rr * 0.17f * k.barW);
                            g.setColour (col.brighter (0.55f)); g.drawLine (l, rr * 0.075f * k.barW);
                        };
                        const int nK = (int) (sizeof (k5s) / sizeof (k5s[0])), cols = 4, rows = (nK + cols - 1) / cols, W = 40 + cols * 300 + 24, H = 66 + rows * 250 + 10;
                        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
                        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
                        g.fillAll (page());
                        g.setColour (text()); g.setFont (heading (22.0f)); g.drawText ("Knobs, round 5: knob 5 and knob 10 with the pointer as a glowing strip, plus variants (no lens). See the GIF", 40, 20, W - 60, 30, juce::Justification::left);
                        for (int i = 0; i < nK; ++i)
                        {
                            auto cell = juce::Rectangle<float> (40.0f + (i % cols) * 300.0f, 66.0f + (i / cols) * 250.0f, 286.0f, 236.0f);
                            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                            const juce::Colour cs[] { A, B, C };
                            for (int j = 0; j < 3; ++j) knob5 (g, k5s[i], { cell.getX() + 52 + j * 91.0f, cell.getY() + 58 }, 24.0f, 0.15f + 0.4f * (float) j, cs[j], 0.0f);
                            knob5 (g, k5s[i], { cell.getCentreX(), cell.getY() + 146 }, 32.0f, 0.75f, A, 1.0f);
                            g.setColour (text()); g.setFont (body (12.5f, true)); g.drawFittedText (k5s[i].name, cell.withTop (cell.getBottom() - 40).reduced (8, 4).toNearestInt(), juce::Justification::centred, 2);
                        }
                        if (phase >= 19) { menuCfg.knobFn = [knob5, kk = k5s[4]] (juce::Graphics& g2, juce::Point<float> c2, float rr, float v, juce::Colour col) { knob5 (g2, kk, c2, rr, v, col, 0.0f); }; }
                        if (phase == 18) {
                        save (im, dir.getChildFile ("Knobs round 5, strip pointer.png"));
                        frames ("knob5gif", 210, 20 + cols * 300, 12 + rows * 180 + 4, [&] (juce::Graphics& g2, double t)
                        {
                            const float hv = (float) (ease ((t - 0.5) / 0.3) * (1.0 - ease ((t - 6.3) / 0.3)));
                            const float v = (float) (0.15 + 0.75 * ease ((t - 1.0) / 1.8) - 0.45 * ease ((t - 3.6) / 1.4));
                            for (int i = 0; i < nK; ++i)
                            {
                                auto cell = juce::Rectangle<float> (20.0f + (i % cols) * 300.0f, 12.0f + (i / cols) * 180.0f, 288.0f, 170.0f);
                                g2.setColour (card()); g2.fillRoundedRectangle (cell, 14.0f);
                                knob5 (g2, k5s[i], cell.getCentre().translated (0, -14), 40.0f, v, i % 3 == 0 ? A : (i % 3 == 1 ? B : C), hv);
                                g2.setColour (text()); g2.setFont (body (11.5f, true)); g2.drawFittedText (k5s[i].name, cell.withTop (cell.getBottom() - 28).reduced (6, 0).toNearestInt(), juce::Justification::centred, 2);
                            }
                        });
                        return 0; }
                    }
                    if (phase == 17)
                    {
                        // knobs 5, 9, 10 (round 3) with a glowing strip in place of the glowing dot; no lens
                        struct KS4 { const char* name; int rows; int strip; float inner; int ptr; bool ramp; };
                        // strip: 1 full glowing strip up to the value, 2 a short strip riding at the value, 3 both rows as strips
                        // ptr: 0 white line, 1 glowing strip pointer (a short lit bar)
                        const KS4 k4s[] {
                            { "1  5 as a strip: two rows, a glowing strip up to the value", 2, 1, 0.0f, 0, false },
                            { "2  5 as a strip: two rows, a short strip riding the value", 2, 2, 0.0f, 0, false },
                            { "3  9 as a strip: full strip + big inner glow", 1, 1, 1.4f, 0, false },
                            { "4  9 as a strip: short strip + big inner glow", 1, 2, 1.4f, 0, false },
                            { "5  10 as a strip: full strip, the pointer a glowing bar", 1, 1, 0.0f, 1, false },
                            { "6  10 as a strip: short strip, the pointer a glowing bar", 1, 2, 0.0f, 1, false },
                            { "7  the strip brightens towards the value (ramp)", 1, 1, 0.9f, 0, true },
                            { "8  two rows, both glowing strips", 2, 3, 0.0f, 1, true },
                        };
                        auto knob4 = [&] (juce::Graphics& g, const KS4& k, juce::Point<float> c2, float rr, float v, juce::Colour col, float hv)
                        {
                            const float av = kang (v);
                            const juce::Colour off = juce::Colours::white.withAlpha (0.1f);
                            auto glowStrip = [&] (float rad, float f0, float f1, float w, float bright)
                            {
                                if (f1 <= f0) return;
                                const auto p = karc (c2, rad, kang (f0), kang (f1));
                                g.setColour (col.withAlpha (0.10f * bright)); g.strokePath (p, strk (w * 5.0f));
                                g.setColour (col.withAlpha (0.22f * bright)); g.strokePath (p, strk (w * 2.6f));
                                g.setColour (col.brighter (0.25f * hv).withAlpha (juce::jmin (1.0f, 0.9f * bright + 0.1f))); g.strokePath (p, strk (w));
                            };
                            auto rampStrip = [&] (float rad, float f0, float f1, float w)
                            {
                                const int n = 20; for (int i = 0; i < n; ++i) { const float a = f0 + (f1 - f0) * (float) i / (float) n, b = f0 + (f1 - f0) * (float) (i + 1) / (float) n;
                                    glowStrip (rad, a, b + 0.002f, w, 0.25f + 0.75f * (float) (i + 1) / (float) n); }
                            };
                            for (int row = 0; row < k.rows; ++row)
                            {
                                const float rad = rr * (1.0f - 0.15f * (float) row);
                                const bool stripRow = (k.strip == 3) || row == 0;
                                // the unlit track: dots
                                const int n = 18 - row * 3;
                                for (int i = 0; i <= n; ++i)
                                {
                                    const float f = (float) i / (float) n; const bool on = f <= v + 0.001f;
                                    if (stripRow && on && k.strip != 2) continue;   // the strip covers the lit part
                                    g.setColour (on ? col.withAlpha (row == 0 ? 0.9f : 0.6f) : off);
                                    g.fillEllipse (juce::Rectangle<float> (rr * 0.09f, rr * 0.09f).withCentre (kring (c2, rad, kang (f))));
                                }
                                if (! stripRow) continue;
                                const float w = rr * (row == 0 ? 0.09f : 0.07f);
                                if (k.strip == 2) glowStrip (rad, juce::jmax (0.0f, v - 0.14f), v, w * 1.2f, 1.0f);
                                else if (k.ramp) rampStrip (rad, 0.0f, v, w);
                                else glowStrip (rad, 0.0f, v, w, 0.5f + 0.5f * v);
                            }
                            const float bk = k.rows == 1 ? 0.62f : 0.56f;
                            const auto bodyR = juce::Rectangle<float> (rr * 2 * bk, rr * 2 * bk).withCentre (c2);
                            { juce::ColourGradient b2 (control().brighter (0.12f), c2.x, c2.y - rr, control().darker (0.4f), c2.x, c2.y + rr, false); g.setGradientFill (b2); g.fillEllipse (bodyR); }
                            if (k.inner > 0) { const float rad = bodyR.getWidth() * 0.5f * k.inner; juce::ColourGradient in (col.withAlpha (0.2f + 0.6f * v), c2.x, c2.y, col.withAlpha (0.0f), c2.x + rad, c2.y, true); g.setGradientFill (in); g.fillEllipse (juce::Rectangle<float> (rad * 2, rad * 2).withCentre (c2)); }
                            if (k.ptr == 0) { g.setColour (juce::Colours::white.withAlpha (0.92f)); g.drawLine ({ kring (c2, rr * 0.05f, av), kring (c2, rr * bk * 0.8f, av) }, rr * 0.07f); }
                            else { const juce::Line<float> l (kring (c2, rr * bk * 0.25f, av), kring (c2, rr * bk * 0.85f, av)); g.setColour (col.withAlpha (0.18f)); g.drawLine (l, rr * 0.3f); g.setColour (col.withAlpha (0.35f)); g.drawLine (l, rr * 0.16f); g.setColour (col.brighter (0.5f)); g.drawLine (l, rr * 0.07f); }
                        };
                        const int nK = (int) (sizeof (k4s) / sizeof (k4s[0])), cols = 4, rows = (nK + cols - 1) / cols, W = 40 + cols * 300 + 24, H = 66 + rows * 250 + 10;
                        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
                        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
                        g.fillAll (page());
                        g.setColour (text()); g.setFont (heading (22.0f)); g.drawText ("Knobs, round 4: your 5, 9 and 10 with a glowing strip instead of a glowing dot (no lens). See the GIF", 40, 20, W - 60, 30, juce::Justification::left);
                        for (int i = 0; i < nK; ++i)
                        {
                            auto cell = juce::Rectangle<float> (40.0f + (i % cols) * 300.0f, 66.0f + (i / cols) * 250.0f, 286.0f, 236.0f);
                            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                            const juce::Colour cs[] { A, B, C };
                            for (int j = 0; j < 3; ++j) knob4 (g, k4s[i], { cell.getX() + 52 + j * 91.0f, cell.getY() + 58 }, 24.0f, 0.15f + 0.4f * (float) j, cs[j], 0.0f);
                            knob4 (g, k4s[i], { cell.getCentreX(), cell.getY() + 146 }, 32.0f, 0.75f, A, 1.0f);
                            g.setColour (text()); g.setFont (body (12.5f, true)); g.drawFittedText (k4s[i].name, cell.withTop (cell.getBottom() - 40).reduced (8, 4).toNearestInt(), juce::Justification::centred, 2);
                        }
                        save (im, dir.getChildFile ("Knobs round 4, glowing strip.png"));
                        frames ("knob4gif", 210, 20 + cols * 300, 12 + rows * 180 + 4, [&] (juce::Graphics& g2, double t)
                        {
                            const float hv = (float) (ease ((t - 0.5) / 0.3) * (1.0 - ease ((t - 6.3) / 0.3)));
                            const float v = (float) (0.15 + 0.75 * ease ((t - 1.0) / 1.8) - 0.45 * ease ((t - 3.6) / 1.4));
                            for (int i = 0; i < nK; ++i)
                            {
                                auto cell = juce::Rectangle<float> (20.0f + (i % cols) * 300.0f, 12.0f + (i / cols) * 180.0f, 288.0f, 170.0f);
                                g2.setColour (card()); g2.fillRoundedRectangle (cell, 14.0f);
                                knob4 (g2, k4s[i], cell.getCentre().translated (0, -14), 40.0f, v, i % 3 == 0 ? A : (i % 3 == 1 ? B : C), hv);
                                g2.setColour (text()); g2.setFont (body (11.5f, true)); g2.drawFittedText (k4s[i].name, cell.withTop (cell.getBottom() - 28).reduced (6, 0).toNearestInt(), juce::Justification::centred, 2);
                            }
                        });
                        return 0;
                    }
                    if (phase == 15)
                    {
                        auto h01 = [] (int i, int seed) { unsigned h = (unsigned) (i * 2654435761u) ^ (unsigned) (seed * 40503u + 17u); h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return (float) (h % 10000u) / 10000.0f; };
                        const juce::Colour lp[][2] { { juce::Colour (0xffe8e8ee), C }, { A, B }, { juce::Colour (0xfff2b35b), juce::Colour (0xff47c2b1) }, { C, juce::Colour (0xff7ee0a8) }, { juce::Colour (0xffff7a59), juce::Colour (0xff8a7dff) } };
                        auto wedge = [&] (juce::Graphics& g, juce::Point<float> e1, juce::Point<float> e2, juce::Point<float> apex, juce::Colour col)
                        { const auto mid = (e1 + e2) * 0.5f; juce::ColourGradient gr (col.withAlpha (0.0f), mid.x, mid.y, col, apex.x, apex.y, false); g.setGradientFill (gr); juce::Path t2; t2.addTriangle (e1, e2, apex); g.fillPath (t2); };
                        auto star4 = [&] (juce::Graphics& g, juce::Point<float> p, float s2, juce::Colour col)
                        { juce::Path st; st.startNewSubPath (p.x, p.y - s2); st.quadraticTo (p.x, p.y, p.x + s2, p.y); st.quadraticTo (p.x, p.y, p.x, p.y + s2); st.quadraticTo (p.x, p.y, p.x - s2, p.y); st.quadraticTo (p.x, p.y, p.x, p.y - s2); g.setColour (col); g.fillPath (st); };
                        // dust flowing from a spread-out source towards a point, narrowing as it goes; twinkling
                        auto dust = [&] (juce::Graphics& g, juce::Point<float> from, juce::Point<float> to, float spread, int n, juce::Colour col, double t, int seed, float sz)
                        {
                            const auto dir = to - from; const auto nrm = juce::Point<float> (-dir.y, dir.x) / juce::jmax (0.01f, dir.getDistanceFromOrigin());
                            for (int i = 0; i < n; ++i)
                            {
                                const float u = std::fmod (h01 (i, seed) + (float) t * (0.25f + 0.2f * h01 (i, seed + 1)), 1.0f);
                                const float off = (h01 (i, seed + 2) - 0.5f) * spread * (1.0f - u);
                                const auto p = from + dir * u + nrm * off;
                                const float tw = 0.5f + 0.5f * std::sin ((float) t * 7.0f + (float) i * 1.7f);
                                const float d = sz * (0.5f + 0.8f * h01 (i, seed + 3)) * (0.6f + 0.4f * tw);
                                g.setColour (col.withAlpha ((0.35f + 0.65f * u) * (0.5f + 0.5f * tw))); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p));
                            }
                        };
                        auto core = [&] (juce::Graphics& g, juce::Point<float> p, float s, juce::Colour a, juce::Colour b, double t, bool sparkle)
                        {
                            const float tw = 0.85f + 0.15f * std::sin ((float) t * 3.0f);
                            drawGlow (g, p, s * 0.3f * tw, a.interpolatedWith (b, 0.5f), 0.7f);
                            if (sparkle) star4 (g, p, s * 0.11f * tw, juce::Colours::white);
                            g.setColour (juce::Colours::white); g.fillEllipse (juce::Rectangle<float> (s * 0.08f, s * 0.08f).withCentre (p));
                        };
                        using LF2 = std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour, juce::Colour, double)>;
                        const char* ln[] {
                            "1  #14 refined: two beams, one point, one beam out", "2  two dust streams into a point, a dust beam out", "3  a sine and a saw narrowing into the point",
                            "4  two bands of bars shrinking into the point", "5  sparkles from two corners into one big star", "6  two dotted beams, a glowing point",
                            "7  two beams in, a sine wave out", "8  two cones of light, a wide dust beam out", "9  two ripples meeting in a point",
                            "10  two streaks and a four-point star", "11  two beams, a twinkling dust trail out", "12  two beams into a speaker ring",
                            "13  beams from above and below, out to the right", "14  two beams crossing in a glow", "15  dust spiralling into the point",
                            "16  two wedges in, level bars out", "17  the beam out breaks into sparkles", "18  a wide beam and a thin beam meeting",
                            "19  two dotted waves converging", "20  a lens flare where they meet", "21  two beams meeting inside a ring",
                            "22  two curved ribbons of light", "23  into a star, out as a dust cone", "24  into a point that sends out pulses",
                            "25  two decaying envelopes converging", "26  two clouds of dust, one beam", "27  bundles of thin rays converging",
                            "28  two comets of dust merging into a beam", "29  the beams form an arrow head", "30  minimal: two lines, a glowing dot, a short tail" };
                        std::vector<std::pair<juce::String, LF2>> L;
                        for (int li = 0; li < 30; ++li)
                        {
                            L.push_back ({ ln[li], [&, li] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour a, juce::Colour b, double t) {
                                const float s = r.getWidth(); const auto c2 = r.getCentre(); const auto P = c2.translated (s * 0.04f, 0);
                                const auto tl = juce::Point<float> (r.getX() + s * 0.06f, r.getY() + s * 0.18f), bl = juce::Point<float> (r.getX() + s * 0.06f, r.getBottom() - s * 0.18f);
                                const auto rt = juce::Point<float> (r.getRight() - s * 0.04f, P.y);
                                auto outLine = [&] (float w) { juce::ColourGradient gr (a.interpolatedWith (b, 0.5f), P.x, 0, a.interpolatedWith (b, 0.5f).withAlpha (0.25f), rt.x, 0, false); g.setGradientFill (gr); g.drawLine (P.x, P.y, rt.x, rt.y, w); };
                                switch (li)
                                {
                                    case 0: wedge (g, tl, tl.translated (0, s * 0.2f), P, a); wedge (g, bl, bl.translated (0, -s * 0.2f), P, b); outLine (s * 0.05f); core (g, P, s, a, b, t, false); break;
                                    case 1: dust (g, tl.translated (0, s * 0.1f), P, s * 0.3f, 40, a, t, 1, s * 0.03f); dust (g, bl.translated (0, -s * 0.1f), P, s * 0.3f, 40, b, t, 2, s * 0.03f); dust (g, P, rt, s * 0.08f, 22, a.interpolatedWith (b, 0.5f).brighter (0.3f), t, 3, s * 0.025f); core (g, P, s, a, b, t, true); break;
                                    case 2: { juce::Path pa, pb; for (int i = 0; i <= 80; ++i) { const float u = (float) i / 80.0f, x = tl.x + (P.x - tl.x) * u, amp = s * 0.08f * (1.0f - u);
                                                  const float ya = tl.y + s * 0.1f + (P.y - tl.y - s * 0.1f) * u - std::sin ((u * 4.0f - (float) t) * PI2) * amp; float fr = u * 4.0f - (float) t * 1.0f; fr -= std::floor (fr);
                                                  const float yb = bl.y - s * 0.1f + (P.y - bl.y + s * 0.1f) * u - (2.0f * fr - 1.0f) * amp; if (i == 0) { pa.startNewSubPath (x, ya); pb.startNewSubPath (x, yb); } else { pa.lineTo (x, ya); pb.lineTo (x, yb); } }
                                              g.setColour (a); g.strokePath (pa, strk (s * 0.035f)); g.setColour (b); g.strokePath (pb, strk (s * 0.035f)); outLine (s * 0.045f); core (g, P, s, a, b, t, false); } break;
                                    case 3: for (int side = 0; side < 2; ++side) for (int i = 0; i < 6; ++i) { const float u = (float) i / 6.0f; const auto from = side == 0 ? tl.translated (0, s * 0.1f) : bl.translated (0, -s * 0.1f); const auto p = from + (P - from) * u;
                                                const float h = s * 0.2f * (1.0f - u) * (0.6f + 0.4f * std::abs (std::sin ((float) t * 4.0f + (float) i + (float) side))); g.setColour ((side == 0 ? a : b).withAlpha (0.5f + 0.5f * u)); g.fillRoundedRectangle (juce::Rectangle<float> (s * 0.035f, juce::jmax (2.0f, h)).withCentre (p), s * 0.017f); }
                                            outLine (s * 0.045f); core (g, P, s, a, b, t, false); break;
                                    case 4: dust (g, r.getTopLeft().translated (s * 0.08f, s * 0.08f), P, s * 0.22f, 30, a, t, 4, s * 0.035f); dust (g, r.getBottomLeft().translated (s * 0.08f, -s * 0.08f), P, s * 0.22f, 30, b, t, 5, s * 0.035f);
                                            drawGlow (g, P, s * 0.36f, a.interpolatedWith (b, 0.5f), 0.6f); star4 (g, P, s * (0.2f + 0.03f * std::sin ((float) t * 3.0f)), juce::Colours::white); break;
                                    case 5: for (int side = 0; side < 2; ++side) { const auto from = side == 0 ? tl.translated (0, s * 0.1f) : bl.translated (0, -s * 0.1f); for (int i = 0; i < 9; ++i) { float u = std::fmod ((float) i / 9.0f + (float) t * 0.3f, 1.0f); g.setColour ((side == 0 ? a : b).withAlpha (0.3f + 0.7f * u)); g.fillEllipse (juce::Rectangle<float> (s * 0.04f, s * 0.04f).withCentre (from + (P - from) * u)); } }
                                            outLine (s * 0.04f); core (g, P, s, a, b, t, false); break;
                                    case 6: wedge (g, tl, tl.translated (0, s * 0.2f), P, a); wedge (g, bl, bl.translated (0, -s * 0.2f), P, b);
                                            { juce::ColourGradient gr (a.interpolatedWith (b, 0.5f), P.x, 0, a.interpolatedWith (b, 0.5f).withAlpha (0.3f), rt.x, 0, false); g.setGradientFill (gr); g.strokePath (waveP (P.x, rt.x, P.y, s * 0.1f, 1.5f, 0.6f, -(float) t * 4.0f), strk (s * 0.04f)); } core (g, P, s, a, b, t, false); break;
                                    case 7: wedge (g, tl.translated (0, -s * 0.06f), tl.translated (0, s * 0.3f), P, a.withAlpha (0.8f)); wedge (g, bl.translated (0, s * 0.06f), bl.translated (0, -s * 0.3f), P, b.withAlpha (0.8f));
                                            { juce::Path cone; cone.addTriangle (P, rt.translated (0, -s * 0.16f), rt.translated (0, s * 0.16f)); juce::ColourGradient gr (a.interpolatedWith (b, 0.5f).withAlpha (0.5f), P.x, 0, a.interpolatedWith (b, 0.5f).withAlpha (0.0f), rt.x, 0, false); g.setGradientFill (gr); g.fillPath (cone); }
                                            dust (g, P, rt, s * 0.26f, 20, juce::Colours::white, t, 7, s * 0.02f); core (g, P, s, a, b, t, true); break;
                                    case 8: for (int i = 1; i <= 3; ++i) { const float ph = std::fmod ((float) i / 3.0f + (float) t * 0.4f, 1.0f); juce::Path a1; a1.addCentredArc (P.x, P.y, s * 0.42f * (1.0f - ph) + s * 0.06f, s * 0.42f * (1.0f - ph) + s * 0.06f, 0.0f, -PI * 0.85f, -PI * 0.55f, true);
                                                juce::Path a2; a2.addCentredArc (P.x, P.y, s * 0.42f * (1.0f - ph) + s * 0.06f, s * 0.42f * (1.0f - ph) + s * 0.06f, 0.0f, -PI * 0.45f - PI, -PI * 0.15f - PI, true);
                                                g.setColour (a.withAlpha (0.3f + 0.7f * ph)); g.strokePath (a1, strk (s * 0.035f)); g.setColour (b.withAlpha (0.3f + 0.7f * ph)); g.strokePath (a2, strk (s * 0.035f)); }
                                            outLine (s * 0.04f); core (g, P, s, a, b, t, false); break;
                                    case 9: g.setColour (a); g.drawLine (tl.x, tl.y + s * 0.08f, P.x, P.y, s * 0.04f); g.setColour (b); g.drawLine (bl.x, bl.y - s * 0.08f, P.x, P.y, s * 0.04f); outLine (s * 0.04f);
                                            drawGlow (g, P, s * 0.3f, a.interpolatedWith (b, 0.5f), 0.6f); star4 (g, P, s * (0.16f + 0.03f * std::sin ((float) t * 3.0f)), juce::Colours::white); break;
                                    case 10: wedge (g, tl, tl.translated (0, s * 0.2f), P, a); wedge (g, bl, bl.translated (0, -s * 0.2f), P, b); dust (g, P, rt, s * 0.12f, 26, a.interpolatedWith (b, 0.5f).brighter (0.4f), t, 10, s * 0.03f); core (g, P, s, a, b, t, true); break;
                                    case 11: { const auto ring = P.translated (s * 0.12f, 0); wedge (g, tl, tl.translated (0, s * 0.2f), ring.translated (-s * 0.12f, 0), a); wedge (g, bl, bl.translated (0, -s * 0.2f), ring.translated (-s * 0.12f, 0), b);
                                               g.setColour (a.interpolatedWith (b, 0.5f)); g.drawEllipse (juce::Rectangle<float> (s * 0.24f, s * 0.24f).withCentre (ring), s * 0.035f); g.drawEllipse (juce::Rectangle<float> (s * 0.1f, s * 0.1f).withCentre (ring), s * 0.03f);
                                               drawGlow (g, ring, s * 0.24f * (0.9f + 0.1f * std::sin ((float) t * 4.0f)), a.interpolatedWith (b, 0.5f), 0.4f); } break;
                                    case 12: { const auto top = juce::Point<float> (c2.x - s * 0.12f, r.getY() + s * 0.06f), bot = juce::Point<float> (c2.x - s * 0.12f, r.getBottom() - s * 0.06f);
                                               wedge (g, top.translated (-s * 0.12f, 0), top.translated (s * 0.12f, 0), P, a); wedge (g, bot.translated (-s * 0.12f, 0), bot.translated (s * 0.12f, 0), P, b); outLine (s * 0.05f); core (g, P, s, a, b, t, false); } break;
                                    case 13: { g.setColour (a); g.drawLine (tl.x, tl.y, r.getRight() - s * 0.06f, bl.y, s * 0.06f); g.setColour (b); g.drawLine (bl.x, bl.y, r.getRight() - s * 0.06f, tl.y, s * 0.06f); core (g, c2, s, a, b, t, true); } break;
                                    case 14: for (int side = 0; side < 2; ++side) for (int i = 0; i < 26; ++i) { const float u = std::fmod (h01 (i, side + 15) + (float) t * 0.3f, 1.0f); const float ang = (side == 0 ? 0.0f : PI) + u * PI * 1.6f, rad = s * 0.38f * (1.0f - u);
                                                 const auto p = P + juce::Point<float> (std::cos (ang), std::sin (ang)) * rad; g.setColour ((side == 0 ? a : b).withAlpha (0.3f + 0.7f * u)); g.fillEllipse (juce::Rectangle<float> (s * 0.03f, s * 0.03f).withCentre (p)); }
                                             core (g, P, s, a, b, t, true); break;
                                    case 15: { wedge (g, tl, tl.translated (0, s * 0.2f), P, a); wedge (g, bl, bl.translated (0, -s * 0.2f), P, b);
                                               for (int i = 0; i < 4; ++i) { const float h = s * (0.12f + 0.16f * std::abs (std::sin ((float) t * 3.0f + (float) i * 1.1f))); g.setColour (a.interpolatedWith (b, 0.5f).withAlpha (0.9f)); g.fillRoundedRectangle (juce::Rectangle<float> (s * 0.04f, h).withCentre ({ P.x + s * (0.12f + 0.09f * (float) i), P.y }), s * 0.02f); }
                                               core (g, P, s, a, b, t, false); } break;
                                    case 16: wedge (g, tl, tl.translated (0, s * 0.2f), P, a); wedge (g, bl, bl.translated (0, -s * 0.2f), P, b); { const auto mid = P + (rt - P) * 0.4f; juce::ColourGradient gr (a.interpolatedWith (b, 0.5f), P.x, 0, a.interpolatedWith (b, 0.5f).withAlpha (0.4f), mid.x, 0, false); g.setGradientFill (gr); g.drawLine (P.x, P.y, mid.x, mid.y, s * 0.045f);
                                             for (int i = 0; i < 8; ++i) { const float tw = 0.5f + 0.5f * std::sin ((float) t * 6.0f + (float) i * 2.0f); star4 (g, { mid.x + s * 0.05f * (float) i * 0.9f, mid.y + (h01 (i, 16) - 0.5f) * s * 0.18f }, s * 0.03f * tw + 0.5f, a.interpolatedWith (b, 0.5f).brighter (0.5f).withAlpha (tw)); } } core (g, P, s, a, b, t, false); break;
                                    case 17: wedge (g, tl.translated (0, -s * 0.04f), tl.translated (0, s * 0.32f), P, a); wedge (g, bl.translated (0, -s * 0.06f), bl, P, b); outLine (s * 0.05f); core (g, P, s, a, b, t, false); break;
                                    case 18: for (int side = 0; side < 2; ++side) { juce::Path p; const auto from = side == 0 ? tl.translated (0, s * 0.1f) : bl.translated (0, -s * 0.1f);
                                                 for (int i = 0; i <= 60; ++i) { const float u = (float) i / 60.0f; const auto q = from + (P - from) * u; const float off = std::sin ((u * 3.0f - (float) t) * PI2) * s * 0.05f * (1.0f - u); if (i % 3 == 0) { g.setColour ((side == 0 ? a : b).withAlpha (0.3f + 0.7f * u)); g.fillEllipse (juce::Rectangle<float> (s * 0.03f, s * 0.03f).withCentre (q.translated (0, off))); } } }
                                             outLine (s * 0.04f); core (g, P, s, a, b, t, false); break;
                                    case 19: wedge (g, tl, tl.translated (0, s * 0.2f), P, a); wedge (g, bl, bl.translated (0, -s * 0.2f), P, b);
                                             { juce::ColourGradient fl (juce::Colours::white.withAlpha (0.0f), P.x - s * 0.4f, 0, juce::Colours::white.withAlpha (0.0f), P.x + s * 0.4f, 0, false); fl.addColour (0.5, juce::Colours::white.withAlpha (0.8f)); g.setGradientFill (fl); g.fillRect (juce::Rectangle<float> (s * 0.8f, s * 0.018f).withCentre (P)); }
                                             core (g, P, s, a, b, t, true); break;
                                    case 20: { g.setColour (a.interpolatedWith (b, 0.5f).withAlpha (0.6f)); g.drawEllipse (r.reduced (s * 0.08f), s * 0.03f); g.saveState(); juce::Path cl; cl.addEllipse (r.reduced (s * 0.1f)); g.reduceClipRegion (cl);
                                               wedge (g, tl, tl.translated (0, s * 0.2f), P, a); wedge (g, bl, bl.translated (0, -s * 0.2f), P, b); outLine (s * 0.045f); g.restoreState(); core (g, P, s, a, b, t, false); } break;
                                    case 21: for (int side = 0; side < 2; ++side) { juce::Path p; const auto from = side == 0 ? tl : bl; p.startNewSubPath (from); p.quadraticTo (c2.x - s * 0.1f, side == 0 ? r.getBottom() - s * 0.2f : r.getY() + s * 0.2f, P.x, P.y);
                                                 juce::ColourGradient gr ((side == 0 ? a : b).withAlpha (0.1f), from.x, from.y, side == 0 ? a : b, P.x, P.y, false); g.setGradientFill (gr); g.strokePath (p, strk (s * 0.07f)); }
                                             outLine (s * 0.05f); core (g, P, s, a, b, t, false); break;
                                    case 22: wedge (g, tl, tl.translated (0, s * 0.2f), P, a); wedge (g, bl, bl.translated (0, -s * 0.2f), P, b);
                                             { juce::Path cone; cone.addTriangle (P, rt.translated (0, -s * 0.2f), rt.translated (0, s * 0.2f)); juce::ColourGradient gr (a.interpolatedWith (b, 0.5f).withAlpha (0.3f), P.x, 0, a.interpolatedWith (b, 0.5f).withAlpha (0.0f), rt.x, 0, false); g.setGradientFill (gr); g.fillPath (cone); }
                                             dust (g, P, rt, s * 0.38f, 30, a.interpolatedWith (b, 0.5f).brighter (0.5f), t, 22, s * 0.025f); drawGlow (g, P, s * 0.3f, a.interpolatedWith (b, 0.5f), 0.6f); star4 (g, P, s * 0.14f, juce::Colours::white); break;
                                    case 23: wedge (g, tl, tl.translated (0, s * 0.2f), P, a); wedge (g, bl, bl.translated (0, -s * 0.2f), P, b);
                                             for (int i = 0; i < 3; ++i) { const float ph = std::fmod ((float) i / 3.0f + (float) t * 0.5f, 1.0f); g.setColour (a.interpolatedWith (b, 0.5f).withAlpha (0.7f * (1.0f - ph))); g.drawEllipse (juce::Rectangle<float> (s * 0.6f * ph, s * 0.6f * ph).withCentre (P), 1.5f); }
                                             core (g, P, s, a, b, t, false); break;
                                    case 24: for (int side = 0; side < 2; ++side) { juce::Path p; const auto from = side == 0 ? tl.translated (0, s * 0.1f) : bl.translated (0, -s * 0.1f);
                                                 for (int i = 0; i <= 80; ++i) { const float u = (float) i / 80.0f; const auto q = from + (P - from) * u; const float env = std::exp (-u * 2.0f) * (1.0f - u); const juce::Point<float> pt (q.x, q.y - std::sin ((u * 6.0f - (float) t) * PI2) * s * 0.1f * env); if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt); }
                                                 g.setColour (side == 0 ? a : b); g.strokePath (p, strk (s * 0.03f)); }
                                             outLine (s * 0.04f); core (g, P, s, a, b, t, false); break;
                                    case 25: dust (g, tl.translated (s * 0.06f, s * 0.12f), P, s * 0.42f, 60, a, t, 25, s * 0.03f); dust (g, bl.translated (s * 0.06f, -s * 0.12f), P, s * 0.42f, 60, b, t, 26, s * 0.03f);
                                             { juce::ColourGradient gr (juce::Colours::white, P.x, 0, a.interpolatedWith (b, 0.5f).withAlpha (0.0f), rt.x, 0, false); g.setGradientFill (gr); g.drawLine (P.x, P.y, rt.x, rt.y, s * 0.04f); } core (g, P, s, a, b, t, true); break;
                                    case 26: for (int side = 0; side < 2; ++side) for (int i = 0; i < 7; ++i) { const auto from = (side == 0 ? tl : bl).translated (0, (side == 0 ? 1.0f : -1.0f) * s * 0.035f * (float) i); g.setColour ((side == 0 ? a : b).withAlpha (0.35f + 0.08f * (float) i)); g.drawLine (from.x, from.y, P.x, P.y, 1.2f); }
                                             outLine (s * 0.045f); core (g, P, s, a, b, t, false); break;
                                    case 27: dust (g, tl.translated (0, s * 0.1f), P, s * 0.1f, 36, a, t, 27, s * 0.035f); dust (g, bl.translated (0, -s * 0.1f), P, s * 0.1f, 36, b, t, 28, s * 0.035f);
                                             dust (g, P, rt, s * 0.04f, 30, a.interpolatedWith (b, 0.5f).brighter (0.4f), t, 29, s * 0.035f); core (g, P, s, a, b, t, true); break;
                                    case 28: { juce::Path ar1; ar1.addTriangle (tl, tl.translated (s * 0.1f, s * 0.04f), P); juce::Path ar2; ar2.addTriangle (bl, bl.translated (s * 0.1f, -s * 0.04f), P); g.setColour (a); g.fillPath (ar1); g.setColour (b); g.fillPath (ar2);
                                               g.setColour (a.interpolatedWith (b, 0.5f)); g.drawLine (P.x, P.y, rt.x, rt.y, s * 0.05f); juce::Path hd; hd.addTriangle (rt.translated (0, -s * 0.08f), rt.translated (0, s * 0.08f), rt.translated (s * 0.06f, 0)); g.fillPath (hd); core (g, P, s, a, b, t, false); } break;
                                    default: g.setColour (a); g.drawLine (tl.x + s * 0.1f, tl.y + s * 0.1f, P.x, P.y, s * 0.025f); g.setColour (b); g.drawLine (bl.x + s * 0.1f, bl.y - s * 0.1f, P.x, P.y, s * 0.025f);
                                             g.setColour (a.interpolatedWith (b, 0.5f).withAlpha (0.6f)); g.drawLine (P.x, P.y, P.x + s * 0.2f, P.y, s * 0.025f); core (g, P, s, a, b, t, false); break;
                                }
                            } });
                        }
                        const int cols = 6, rows = 5, W = 40 + cols * 230 + 24, H = 66 + rows * 214 + 10;
                        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
                        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
                        g.fillAll (page());
                        g.setColour (text()); g.setFont (heading (22.0f)); g.drawText ("Logos, round 3: built on #14 (two beams meeting): audio themes, sparkles and dust converging into one beam. See the GIF", 40, 20, W - 60, 30, juce::Justification::left);
                        for (int i = 0; i < 30; ++i)
                        {
                            auto cell = juce::Rectangle<float> (40.0f + (i % cols) * 230.0f, 66.0f + (i / cols) * 214.0f, 216.0f, 200.0f);
                            g.setColour (card()); g.fillRoundedRectangle (cell, 14.0f);
                            const auto& p1 = lp[i % 5]; const auto& p2 = lp[(i + 1) % 5];
                            L[(size_t) i].second (g, juce::Rectangle<float> (80, 80).withCentre ({ cell.getX() + 56, cell.getY() + 56 }), p1[0], p1[1], 0.7);
                            L[(size_t) i].second (g, juce::Rectangle<float> (80, 80).withCentre ({ cell.getRight() - 56, cell.getY() + 56 }), p2[0], p2[1], 1.9);
                            L[(size_t) i].second (g, juce::Rectangle<float> (26, 26).withCentre ({ cell.getX() + 30, cell.getY() + 128 }), p1[0], p1[1], 0.7);
                            g.setColour (text()); g.setFont (body (15.0f, true)); g.drawText ("Sound Stitch", (int) cell.getX() + 48, (int) cell.getY() + 118, 150, 20, juce::Justification::centredLeft);
                            g.setColour (dim()); g.setFont (body (11.5f)); g.drawFittedText (L[(size_t) i].first, cell.withTop (cell.getBottom() - 46).reduced (8, 4).toNearestInt(), juce::Justification::centred, 2);
                        }
                        save (im, dir.getChildFile ("Logos round 3, beams.png"));
                        frames ("logo3gif", 150, 20 + cols * 230, 12 + rows * 150 + 4, [&] (juce::Graphics& g2, double t)
                        {
                            for (int i = 0; i < 30; ++i)
                            {
                                auto cell = juce::Rectangle<float> (20.0f + (i % cols) * 230.0f, 12.0f + (i / cols) * 150.0f, 218.0f, 140.0f);
                                g2.setColour (card()); g2.fillRoundedRectangle (cell, 12.0f);
                                L[(size_t) i].second (g2, juce::Rectangle<float> (96, 96).withCentre (cell.getCentre().translated (0, -12)), lp[i % 5][0], lp[i % 5][1], t);
                                g2.setColour (text()); g2.setFont (body (10.5f, true)); g2.drawFittedText (L[(size_t) i].first, cell.withTop (cell.getBottom() - 26).reduced (6, 0).toNearestInt(), juce::Justification::centred, 2);
                            }
                        });
                        return 0;
                    }
                    if (phase == 14)
                    {
                        // knob variants from Thomas's picks (round 2: 1, 2, 9, 10, 14, 16, 17, 30 + two / three rows of dots)
                        struct K3 { const char* name; int rows; bool swell, grow, dotGlow, fade; float inner; int halo; bool lens, breathe; int ptr; };
                        const K3 k3s[] {
                            { "1  16+: two rows, a bigger inner glow + outer glow", 2, false, false, false, false, 1.35f, 1, false, false, 0 },
                            { "2  16+: two rows, big inner glow, breathing", 2, false, false, false, false, 1.5f, 1, false, true, 0 },
                            { "3  three rows + inner glow + outer glow", 3, false, false, false, false, 1.3f, 1, false, false, 0 },
                            { "4  three rows, swelling near the value", 3, true, false, false, false, 0.0f, 1, false, false, 0 },
                            { "5  two rows, swelling, each dot glowing", 2, true, false, true, false, 0.0f, 0, false, false, 1 },
                            { "6  10+: dots growing along + inner glow + halo", 1, false, true, false, false, 1.2f, 1, false, false, 0 },
                            { "7  10+: growing dots, each one glowing", 1, false, true, true, false, 0.0f, 1, false, false, 0 },
                            { "8  1, refined: swelling + a bigger halo", 1, true, false, false, false, 0.0f, 2, false, false, 0 },
                            { "9  2, refined: swelling + bigger inner glow", 1, true, false, false, false, 1.4f, 0, false, false, 0 },
                            { "10  9, refined: each swelling dot glows + pointer dot", 1, true, false, true, false, 0.0f, 0, false, false, 1 },
                            { "11  17+: fading arc with dots + halo", 1, false, false, false, true, 0.0f, 1, false, false, 0 },
                            { "12  17+: fading arc, two rows, inner glow", 2, false, false, false, true, 1.2f, 0, false, false, 0 },
                            { "13  30+: growing dots, lens, breathing, halo", 1, false, true, false, false, 0.0f, 1, true, true, 0 },
                            { "14  30+: three rows growing, lens", 3, false, true, false, false, 0.0f, 0, true, false, 0 },
                            { "15  14+: lens rim + halo", 0, false, false, false, false, 0.0f, 1, true, false, 0 },
                            { "16  14+: lens + inner glow + a dot ring", 1, false, false, false, false, 1.2f, 0, true, false, 0 },
                        };
                        auto knob3 = [&] (juce::Graphics& g, const K3& k, juce::Point<float> c2, float rr, float v, juce::Colour col, float hv, double t)
                        {
                            const float av = kang (v);
                            const float br = k.breathe ? 0.85f + 0.15f * (float) std::sin (t * juce::MathConstants<double>::twoPi / 2.2) * (0.4f + 0.6f * hv) : 1.0f;
                            // outer glow
                            if (k.halo == 1) drawGlow (g, c2, rr * (1.0f + 1.0f * v) * br, col, (0.06f + 0.36f * v + 0.08f * hv) * br);
                            if (k.halo == 2) drawGlow (g, c2, rr * (1.2f + 1.4f * v) * br, col, (0.08f + 0.45f * v + 0.1f * hv) * br);
                            const juce::Colour off = juce::Colours::white.withAlpha (0.1f);
                            // fading arc under the dots
                            if (k.fade) for (int i = 0; i < 24; ++i) { const float f0 = (float) i / 24.0f * v, f1 = (float) (i + 1) / 24.0f * v; g.setColour (col.withAlpha (0.08f + 0.6f * (float) (i + 1) / 24.0f)); g.strokePath (karc (c2, rr * (k.rows > 1 ? 1.0f : 0.86f), kang (f0), kang (f1) + 0.01f), juce::PathStrokeType (rr * 0.1f)); }
                            // dot rows (outer row first)
                            for (int row = 0; row < k.rows; ++row)
                            {
                                const float rad = rr * (1.0f - 0.15f * (float) row), dotK = 1.0f - 0.18f * (float) row;
                                const int n = 18 - row * 3;
                                for (int i = 0; i <= n; ++i)
                                {
                                    const float f = (float) i / (float) n, near = juce::jmax (0.0f, 1.0f - std::abs (f - v) * 6.0f);
                                    float d = rr * 0.1f * dotK;
                                    if (k.swell) d = rr * (0.08f + 0.12f * near) * dotK;
                                    if (k.grow) d = rr * (0.05f + 0.12f * f) * dotK;
                                    const auto p = kring (c2, rad, kang (f)); const bool on = f <= v + 0.001f;
                                    if (k.dotGlow && on) drawGlow (g, p, d * 2.6f, col, 0.22f * (0.4f + near));
                                    g.setColour (on ? col.withAlpha ((k.swell ? 0.5f + 0.5f * near : 1.0f) * (row == 0 ? 1.0f : 0.75f)) : off); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p));
                                }
                            }
                            // body
                            const float bk = k.rows == 0 ? 0.86f : (k.rows == 1 ? 0.62f : (k.rows == 2 ? 0.56f : 0.48f));
                            const auto bodyR = juce::Rectangle<float> (rr * 2 * bk, rr * 2 * bk).withCentre (c2);
                            { juce::ColourGradient b2 (control().brighter (0.12f), c2.x, c2.y - rr, control().darker (0.4f), c2.x, c2.y + rr, false); g.setGradientFill (b2); g.fillEllipse (bodyR); }
                            if (k.inner > 0)
                            {   // light from inside: reaches past the body edge when inner > 1
                                const float rad = bodyR.getWidth() * 0.5f * k.inner;
                                juce::ColourGradient in (col.withAlpha ((0.2f + 0.6f * v) * br), c2.x, c2.y, col.withAlpha (0.0f), c2.x + rad, c2.y, true);
                                g.setGradientFill (in); g.fillEllipse (juce::Rectangle<float> (rad * 2, rad * 2).withCentre (c2));
                            }
                            if (k.lens) { g.setColour (col.withAlpha ((0.2f + 0.7f * v) * br)); g.drawEllipse (bodyR, 1.0f + 1.6f * v); drawGlow (g, c2, bodyR.getWidth() * 0.6f, col, (0.08f + 0.2f * v) * br); }
                            // pointer
                            if (k.ptr == 0) { g.setColour (juce::Colours::white.withAlpha (0.92f)); g.drawLine ({ kring (c2, rr * 0.05f, av), kring (c2, rr * bk * 0.8f, av) }, rr * 0.07f); }
                            if (k.ptr == 1) { const auto p = kring (c2, rr * bk * 0.62f, av); drawGlow (g, p, rr * 0.45f, col, 0.5f); g.setColour (col.brighter (0.5f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.17f, rr * 0.17f).withCentre (p)); }
                        };
                        const int nK = (int) (sizeof (k3s) / sizeof (k3s[0])), cols = 4, rows = (nK + cols - 1) / cols, W = 40 + cols * 300 + 24, H = 66 + rows * 250 + 10;
                        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
                        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
                        g.fillAll (page());
                        g.setColour (text()); g.setFont (heading (22.0f)); g.drawText ("Knobs, round 3: variants of your picks (1, 2, 9, 10, 14, 16, 17, 30) + two and three rows of dots. See the GIF", 40, 20, W - 60, 30, juce::Justification::left);
                        for (int i = 0; i < nK; ++i)
                        {
                            auto cell = juce::Rectangle<float> (40.0f + (i % cols) * 300.0f, 66.0f + (i / cols) * 250.0f, 286.0f, 236.0f);
                            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                            const juce::Colour cs[] { A, B, C };
                            for (int j = 0; j < 3; ++j) knob3 (g, k3s[i], { cell.getX() + 52 + j * 91.0f, cell.getY() + 58 }, 24.0f, 0.15f + 0.4f * (float) j, cs[j], 0.0f, 0.0);
                            knob3 (g, k3s[i], { cell.getCentreX(), cell.getY() + 146 }, 32.0f, 0.75f, A, 1.0f, 0.5);
                            g.setColour (text()); g.setFont (body (12.5f, true)); g.drawFittedText (k3s[i].name, cell.withTop (cell.getBottom() - 40).reduced (8, 4).toNearestInt(), juce::Justification::centred, 2);
                        }
                        save (im, dir.getChildFile ("Knobs round 3.png"));
                        frames ("knob3gif", 210, 20 + cols * 300, 12 + rows * 180 + 4, [&] (juce::Graphics& g2, double t)
                        {
                            const float hv = (float) (ease ((t - 0.5) / 0.3) * (1.0 - ease ((t - 6.3) / 0.3)));
                            const float v = (float) (0.15 + 0.75 * ease ((t - 1.0) / 1.8) - 0.45 * ease ((t - 3.6) / 1.4));
                            for (int i = 0; i < nK; ++i)
                            {
                                auto cell = juce::Rectangle<float> (20.0f + (i % cols) * 300.0f, 12.0f + (i / cols) * 180.0f, 288.0f, 170.0f);
                                g2.setColour (card()); g2.fillRoundedRectangle (cell, 14.0f);
                                knob3 (g2, k3s[i], cell.getCentre().translated (0, -14), 40.0f, v, i % 3 == 0 ? A : (i % 3 == 1 ? B : C), hv, t);
                                g2.setColour (text()); g2.setFont (body (11.5f, true)); g2.drawFittedText (k3s[i].name, cell.withTop (cell.getBottom() - 28).reduced (6, 0).toNearestInt(), juce::Justification::centred, 2);
                            }
                        });
                        return 0;
                    }
                    if (phase == 12)
                    {
                        const int cols = 6, rows = 5, W = 40 + cols * 236 + 24, H = 66 + rows * 230 + 10;
                        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
                        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
                        g.fillAll (page());
                        g.setColour (text()); g.setFont (heading (22.0f)); g.drawText ("Knobs, round 2: 30, the glow grows with the value (from your 6, 11, 2, 5). See the GIF", 40, 20, W - 60, 30, juce::Justification::left);
                        for (int i = 0; i < 30; ++i)
                        {
                            auto cell = juce::Rectangle<float> (40.0f + (i % cols) * 236.0f, 66.0f + (i / cols) * 230.0f, 222.0f, 216.0f);
                            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                            const juce::Colour cs[] { A, B, C };
                            for (int j = 0; j < 3; ++j) knob2 (g, ks[i], { cell.getX() + 42 + j * 69.0f, cell.getY() + 54 }, 20.0f, 0.15f + 0.4f * (float) j, cs[j], 0.0f, 0.0);
                            knob2 (g, ks[i], { cell.getCentreX(), cell.getY() + 130 }, 28.0f, 0.75f, A, 1.0f, 0.5);
                            g.setColour (text()); g.setFont (body (12.0f, true)); g.drawFittedText (ks[i].name, cell.withTop (cell.getBottom() - 40).reduced (8, 4).toNearestInt(), juce::Justification::centred, 2);
                        }
                        save (im, dir.getChildFile ("3 Knobs round 2.png"));
                        frames ("knob2gif", 210, 20 + cols * 236, 12 + rows * 162 + 4, [&] (juce::Graphics& g2, double t)
                        {
                            const float hv = (float) (ease ((t - 0.5) / 0.3) * (1.0 - ease ((t - 6.3) / 0.3)));
                            const float v = (float) (0.15 + 0.75 * ease ((t - 1.0) / 1.8) - 0.45 * ease ((t - 3.6) / 1.4));
                            for (int i = 0; i < 30; ++i)
                            {
                                auto cell = juce::Rectangle<float> (20.0f + (i % cols) * 236.0f, 12.0f + (i / cols) * 162.0f, 224.0f, 152.0f);
                                g2.setColour (card()); g2.fillRoundedRectangle (cell, 14.0f);
                                knob2 (g2, ks[i], cell.getCentre().translated (0, -12), 34.0f, v, i % 3 == 0 ? A : (i % 3 == 1 ? B : C), hv, t);
                                g2.setColour (text()); g2.setFont (body (10.5f, true)); g2.drawFittedText (ks[i].name, cell.withTop (cell.getBottom() - 28).reduced (6, 0).toNearestInt(), juce::Justification::centred, 2);
                            }
                        });
                    }

                    // ================= Advanced, round 4: hold it and it slowly fills (3-4 s), twinkling and breathing =================
                    auto dotB = [&] (juce::Graphics& g, juce::Point<float> p, float d, float lv, juce::Colour c)
                    { if (lv > 0.4f) drawGlow (g, p, d * 2.3f, C, 0.42f * (lv - 0.25f)); g.setColour (c.withAlpha (0.18f).interpolatedWith (C.brighter (0.5f), juce::jlimit (0.0f, 1.0f, lv))); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p)); };
                    struct AV { const char* name; int n; int mode; bool round; bool swell; };
                    // mode: 0 random order, 1 bubbles out from a random spot, 2 rises from the bottom (random columns), 3 from the centre, 4 two seeds merging, 5 count rises (like 20), 6 diagonal with soft noise
                    const AV avs[] { { "1  5 x 5: random fill, twinkling, then one big breath", 5, 0, false, false }, { "2  5 x 5: bubbles out from a random spot", 5, 1, false, false },
                                     { "3  5 x 5: the count rises (like 20), then breathes", 5, 5, false, false }, { "4  4 x 4: random fill + breath", 4, 0, false, false },
                                     { "5  5 x 5: bubbles rising from the bottom", 5, 2, false, false }, { "6  5 x 5: from the centre, a twinkling edge", 5, 3, false, false },
                                     { "7  5 x 5: random fill, each new dot flashes", 5, 0, false, true }, { "8  5 x 5: dots swell to full as they light", 5, 1, false, true },
                                     { "9  5 x 5: two spots bubble up and meet", 5, 4, false, false }, { "10  round 5 x 5: random fill + breath", 5, 0, true, false },
                                     { "11  5 x 5: a soft diagonal fill, twinkling", 5, 6, false, false }, { "12  round 5 x 5: bubbles from a spot, swelling", 5, 1, true, true } };
                    std::vector<std::pair<juce::String, IconFn>> adv4;
                    for (int a = 0; a < 12; ++a)
                    {
                        const AV av = avs[a];
                        adv4.push_back ({ av.name, [&, av, a] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t) {
                            const int n = av.n; const auto b = r.reduced (r.getWidth() * 0.16f);
                            const float fillT = 3.4f, tt = (float) juce::jmax (0.0, t - 0.3);
                            const float f = t > 0 ? juce::jlimit (0.0f, 1.0f, tt / fillT) : 0.0f;                         // how far the fill has come
                            const float full = t > 0 ? (float) ease ((tt - fillT) / 0.6) : 0.0f;                          // after it fills: one slow breath, then keeps breathing
                            const float breathe = full * (0.75f + 0.25f * std::sin ((tt - fillT) * PI2 / 2.4f + PI * 0.5f));
                            const int seedA = (int) (hash01 (a, 7) * (float) (n * n)), seedB = (int) (hash01 (a, 11) * (float) (n * n));
                            for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x)
                            {
                                if (av.round && (x == 0 || x == n - 1) && (y == 0 || y == n - 1)) continue;
                                const int i = x + y * n;
                                float at = 0.0f;   // 0..1: when this dot lights during the fill
                                const float sx = (float) (seedA % n), sy = (float) (seedA / n);
                                switch (av.mode)
                                {
                                    case 0: at = hash01 (i, a + 3); break;
                                    case 1: at = std::hypot ((float) x - sx, (float) y - sy) / ((float) n * 1.3f) + 0.08f * hash01 (i, 5); break;
                                    case 2: at = (float) (n - 1 - y) / (float) n * 0.75f + 0.25f * hash01 (x, a); break;
                                    case 3: at = std::hypot ((float) x - (float) (n - 1) * 0.5f, (float) y - (float) (n - 1) * 0.5f) / ((float) n * 0.75f); break;
                                    case 4: at = juce::jmin (std::hypot ((float) x - sx, (float) y - sy), std::hypot ((float) x - (float) (seedB % n), (float) y - (float) (seedB / n))) / ((float) n * 0.95f) + 0.06f * hash01 (i, 9); break;
                                    case 5: { const float order = hash01 (i * 3 + 1, 2); at = order; } break;
                                    default: at = (float) (x + y) / (float) (2 * n - 2) * 0.85f + 0.15f * hash01 (i, 4); break;
                                }
                                at = juce::jlimit (0.0f, 0.97f, at);
                                const float on = juce::jlimit (0.0f, 1.0f, (f - at) / 0.12f);
                                const float fresh = juce::jmax (0.0f, 1.0f - std::abs (f - at - 0.06f) * 14.0f);
                                const float twinkle = t > 0 ? 0.75f + 0.25f * std::sin ((float) t * 4.2f + (float) i * 2.1f) : 1.0f;
                                float lv;
                                if (t <= 0) lv = (i == seedA || (a % 3 == 0 && i == (seedA + 7) % (n * n))) ? 0.85f : 0.16f;
                                else lv = 0.16f + 0.84f * on * (full > 0 ? (0.55f + 0.45f * breathe) : twinkle) + (av.swell ? 0.0f : 0.35f * fresh);
                                const float size = av.swell ? 0.45f + 0.55f * (t > 0 ? on * (full > 0 ? 0.85f + 0.15f * breathe : 1.0f) : (lv > 0.5f ? 1.0f : 0.0f)) : (1.0f + 0.3f * fresh) * (full > 0 ? 0.95f + 0.1f * breathe : 1.0f);
                                dotB (g, { b.getX() + b.getWidth() * ((float) x + 0.5f) / (float) n, b.getY() + b.getHeight() * ((float) y + 0.5f) / (float) n }, b.getWidth() / (float) n * (n == 5 ? 0.38f : 0.42f) * size, juce::jlimit (0.0f, 1.0f, lv), c);
                            }
                        } });
                    }
                    if (phase == 12) sheet ("Advanced, round 4: hold it and the grid slowly fills (about 3.4 s) while it twinkles, then breathes (hovered = mid-fill)", "Advanced", adv4, 2.0, "4 Advanced round 4.png");
                    // a longer GIF: rest, hold (fills over 3.4 s, then breathes), let go
                    if (phase == 12)
                    {
                        const int cols = 4, rows = 3; const int W = 20 + cols * 284, H = 12 + rows * 158 + 4;
                        frames ("adv4gif", 270, W, H, [&] (juce::Graphics& g, double t)
                        {
                            const double off = ease ((t - 8.4) / 0.4);
                            const double ht = t < 0.6 ? 0.0 : (t - 0.6) * (1.0 - off);
                            const float hv = (float) (ease ((t - 0.6) / 0.3) * (1.0 - off));
                            for (size_t i = 0; i < adv4.size(); ++i)
                            {
                                auto cell = juce::Rectangle<float> (20.0f + (float) (i % cols) * 284.0f, 12.0f + (float) (i / cols) * 158.0f, 270.0f, 148.0f);
                                g.setColour (card()); g.fillRoundedRectangle (cell, 14.0f);
                                drawGlow (g, cell.getCentre().translated (0, -12), 72.0f * (1.0f + 0.12f * hv), juce::Colours::white, 0.08f * hv);
                                adv4[i].second (g, juce::Rectangle<float> (92, 92).withCentre (cell.getCentre().translated (0, -12)), juce::Colours::white.withAlpha (0.8f + 0.2f * hv), off > 0.5 ? 0.0 : ht);
                                g.setColour (text()); g.setFont (body (11.5f, true)); g.drawText (adv4[i].first, cell.withTop (cell.getBottom() - 28).toNearestInt(), juce::Justification::centred);
                            }
                            g.setColour (dim()); g.setFont (mono (10.0f)); g.drawText (t < 0.6 || off > 0.5 ? "at rest" : (t < 4.3 ? "held: filling" : "held: full, breathing"), 22, 0, 240, 12, juce::Justification::left);
                        });
                    }

                    if (phase == 16 || phase == 19 || phase == 20 || phase == 21 || phase == 22)
                    {
                        // the layout with the picks: Export #6, Drag to DAW #4, Advanced #1 (round 4), Advanced in the middle, the name next to Drag to DAW
                        const auto keepKnob = menuCfg.knobFn;
                        menuCfg = { true, 52.0f, 0.82f, false, adv4[0].second };
                        menuCfg.night = true; menuCfg.swapTop = true; menuCfg.newExport = true; menuCfg.swapFont = 14.0f; menuCfg.swapIcon = swapIcon;
                        menuCfg.dawIcon = drag2[3].second; menuCfg.saveIcon = ex2[5].second; menuCfg.saveWord = "Export sound";
                        menuCfg.newCombined = true; menuCfg.knobsInExport = true; menuCfg.advFirst = true; menuCfg.headerReorder = true; menuCfg.bottomOrder2 = true; menuCfg.advMid = true; menuCfg.nameRight = true;
                        menuCfg.logoFn = [&] (juce::Graphics& g, juce::Rectangle<float> r)
                        {   // the temporary logo: logos round 2, #14, two beams meeting in a point of light
                            const float s = r.getWidth(); const auto c2 = r.getCentre(); const juce::Colour a = juce::Colour (0xffe8e8ee), b = C;
                            juce::ColourGradient g1 (a.withAlpha (0.0f), r.getX(), r.getY(), a, c2.x, c2.y, false); g.setGradientFill (g1); juce::Path t1; t1.addTriangle (r.getX() + s * 0.06f, r.getY() + s * 0.12f, r.getX() + s * 0.06f, r.getY() + s * 0.34f, c2.x, c2.y); g.fillPath (t1);
                            juce::ColourGradient g2 (b.withAlpha (0.0f), r.getX(), r.getBottom(), b, c2.x, c2.y, false); g.setGradientFill (g2); juce::Path t2; t2.addTriangle (r.getX() + s * 0.06f, r.getBottom() - s * 0.12f, r.getX() + s * 0.06f, r.getBottom() - s * 0.34f, c2.x, c2.y); g.fillPath (t2);
                            drawGlow (g, c2, s * 0.3f, a.interpolatedWith (b, 0.5f), 0.7f); g.setColour (juce::Colours::white); g.fillEllipse (juce::Rectangle<float> (s * 0.1f, s * 0.1f).withCentre (c2));
                            g.setColour (a.interpolatedWith (b, 0.5f)); g.drawLine (c2.x, c2.y, r.getRight() - s * 0.06f, c2.y, s * 0.06f);
                        };
                        if (phase == 19)
                        {   // the final Simple page: knob 5 with the strip pointer, Auto / Set by hand like the combined Auto, "Export"
                            menuCfg.newAuto = true; menuCfg.saveWord = "Export"; menuCfg.exportW = 176.0f; menuCfg.knobFn = keepKnob; menuCfg.shortAuto = true;
                            makeMenu (false, "Sound Stitch Simple page, final.png");
                            menuCfg.aByHand = true; makeMenu (false, "Sound Stitch Simple page, Sound A set by hand.png");
                            return 0;
                        }
                        if (phase == 22)
                        {   // the export name box: a long name (Auto: Sound A x Sound B) slides the same way when hovered
                            const juce::String full = "F1LTHY LUKRATIVE KICK ONE SHOT AVALANCHE x 808 - SKYCORE EXODiA";
                            for (int ver = 0; ver < 2; ++ver)
                            frames (ver == 0 ? "exportnamegif" : "exportnamegif2", 480, 720, 70, [&] (juce::Graphics& g2, double t)
                            {
                                g2.fillAll (page());
                                { juce::ColourGradient lamp (C.withAlpha (0.10f), 520.0f, 35.0f, C.withAlpha (0.03f), 0.0f, 35.0f, true); g2.setGradientFill (lamp); g2.fillAll(); }   // the bar's soft light
                                const float cy = 35.0f;
                                const auto win = juce::Rectangle<float> (20.0f, cy - 17.0f, 176.0f, 34.0f);
                                g2.setColour (field()); g2.fillRoundedRectangle (win, 10.0f);
                                const auto f = body (15.0f, true); const auto inner = win.reduced (14.0f, 0.0f);
                                const float tw = juce::GlyphArrangement::getStringWidth (f, full), over = juce::jmax (0.0f, tw - inner.getWidth());
                                const double hoverOn = 1.0, hoverOff = 11.0, speed = 40.0, slide = over / speed;
                                double off = 0.0;
                                if (t > hoverOn + 0.5 && t < hoverOff)
                                {
                                    const double u = t - hoverOn - 0.5, cyc = slide * 2.0 + 2.4, k2 = std::fmod (u, cyc);
                                    off = k2 < slide ? k2 * speed : (k2 < slide + 1.2 ? over : (k2 < slide * 2.0 + 1.2 ? over - (k2 - slide - 1.2) * speed : 0.0));
                                }
                                static double lastOff2 = 0.0; if (t >= hoverOff) off = lastOff2 * (1.0 - ease ((t - hoverOff) / 0.6)); else lastOff2 = off;
                                juce::Image strip (juce::Image::ARGB, (int) (inner.getWidth() * 3), (int) (inner.getHeight() * 3), true);
                                { juce::Graphics gs (strip); gs.addTransform (juce::AffineTransform::scale (3.0f)); gs.setColour (text()); gs.setFont (f);
                                  gs.drawText (full, juce::Rectangle<float> (-(float) off, 0.0f, tw + 4.0f, inner.getHeight()).toNearestInt(), juce::Justification::centredLeft, false); }
                                for (int xx = 0; xx < strip.getWidth(); ++xx)
                                {
                                    const float xf = (float) xx / 3.0f, fw = 26.0f; float a = 1.0f;
                                    if ((float) off < over - 0.5f) a = juce::jmin (a, (inner.getWidth() - xf) / fw);
                                    if (off > 0.5) a = juce::jmin (a, xf / fw);
                                    a = juce::jlimit (0.0f, 1.0f, a);
                                    if (a < 1.0f) for (int yy = 0; yy < strip.getHeight(); ++yy) strip.setPixelAt (xx, yy, strip.getPixelAt (xx, yy).withMultipliedAlpha (a));
                                }
                                g2.drawImage (strip, inner);
                                g2.setColour (text().withAlpha (0.8f)); g2.setFont (body (14.0f, true)); g2.drawText ("Auto", (int) win.getRight() + 16, (int) cy - 12, 50, 24, juce::Justification::centredLeft);
                                // Drag to DAW and Export beside it, as on the page
                                menuCfg.dawIcon (g2, juce::Rectangle<float> (32, 32).withCentre ({ win.getRight() + 100.0f, cy }), text().withAlpha (0.85f), 0.0);
                                g2.setColour (text()); g2.setFont (body (16.0f, true)); g2.drawText ("Drag to DAW", (int) win.getRight() + 124, (int) cy - 19, 120, 38, juce::Justification::centredLeft);
                                {   // Export: a bigger icon (it plays while the pointer is over Export, from 11.6 s), the word shifted right
                                    auto sv = juce::Rectangle<float> (176, 40).withPosition (win.getRight() + 262.0f, cy - 20); drawGlow (g2, sv.getCentre(), 116.0f, C, 0.3f);
                                    g2.setColour (C.withAlpha (0.22f)); g2.fillRoundedRectangle (sv, 12.0f);
                                    const double et = t > 11.6 ? t - 11.6 : 0.0;
                                    nightui::drawIcon (g2, juce::Rectangle<float> (60, 60).withCentre ({ sv.getX() + 46, cy }), ver == 0 ? nightui::exportSound : nightui::exportLong, C.brighter (0.45f), et);
                                    g2.setColour (C.brighter (0.45f)); g2.setFont (body (16.0f, true)); g2.drawText ("Export", sv.withTrimmedLeft (96).toNearestInt(), juce::Justification::centredLeft);
                                }
                                const float pin = (float) (ease ((t - 0.4) / 0.6) * (1.0 - ease ((t - hoverOff) / 0.5))), onExport = (float) ease ((t - 11.1) / 0.5);
                                if (pin > 0.01f || onExport > 0.01f)
                                {
                                    const float a2 = juce::jmax (pin, onExport);
                                    const auto tip = onExport > 0.01f ? juce::Point<float> (250.0f + (560.0f - 250.0f) * onExport, 70.0f - 30.0f * onExport)
                                                                      : juce::Point<float> (110.0f + 140.0f * (1.0f - pin), 40.0f + 30.0f * (1.0f - pin)); const float h = 16.0f;
                                    const float pinA = a2;
                                    juce::Path p; p.startNewSubPath (tip); p.lineTo (tip.x, tip.y + h); p.lineTo (tip.x + h * 0.26f, tip.y + h * 0.75f); p.lineTo (tip.x + h * 0.44f, tip.y + h * 1.08f);
                                    p.lineTo (tip.x + h * 0.58f, tip.y + h * 1.0f); p.lineTo (tip.x + h * 0.42f, tip.y + h * 0.7f); p.lineTo (tip.x + h * 0.72f, tip.y + h * 0.7f); p.closeSubPath();
                                    g2.setColour (juce::Colours::black.withAlpha (pinA)); g2.fillPath (p); g2.setColour (juce::Colours::white.withAlpha (pinA)); g2.strokePath (p, juce::PathStrokeType (1.2f));
                                }
                            });
                            return 0;
                        }
                        if (phase == 21)
                        {   // a long file name: cut and faded at rest; hovered, it slowly slides to show the rest (like a sign), then back
                            const juce::String full = "F1LTHY LUKRATIVE KICK ONE SHOT AVALANCHE";
                            frames ("namegif", 300, 760, 70, [&] (juce::Graphics& g2, double t)
                            {
                                g2.fillAll (page());
                                g2.setColour (B); g2.setFont (heading (26.0f)); g2.drawText ("Sound B", 20, 0, 140, 70, juce::Justification::centredLeft);
                                g2.setColour (dim()); g2.setFont (body (11.0f)); g2.drawText ("Volume", 186, 20, 60, 14, juce::Justification::centredLeft);
                                g2.setColour (text()); g2.setFont (body (13.0f, true)); g2.drawText ("0.0 dB", 186, 34, 60, 16, juce::Justification::centredLeft);
                                keepKnob (g2, { 166.0f, 35.0f }, 13.0f, 0.62f, B);
                                { const auto seg = juce::Rectangle<float> (64, 30).withCentre ({ 290.0f, 35.0f }); drawGlow (g2, seg.getCentre(), 40.0f, B, 0.2f); g2.setColour (field()); g2.fillRoundedRectangle (seg, 10.0f);
                                  g2.setColour (B.brighter (0.35f)); g2.setFont (body (14.0f, true)); g2.drawText ("Auto", seg.toNearestInt(), juce::Justification::centred); }
                                g2.setColour (text().withAlpha (0.85f)); g2.setFont (mono (12.0f, true)); g2.drawText (juce::String::fromUTF8 ("A1 \xe2\x86\x92 C2"), 350, 20, 70, 14, juce::Justification::centredRight);
                                g2.setColour (dim()); g2.setFont (mono (10.5f)); g2.drawText ("+2.7 st", 350, 36, 70, 14, juce::Justification::centredRight);
                                // the name's window
                                const auto win = juce::Rectangle<float> (446.0f, 18.0f, 230.0f, 34.0f);
                                const auto f = body (16.5f, true); const float tw = juce::GlyphArrangement::getStringWidth (f, full), over = juce::jmax (0.0f, tw - win.getWidth());
                                // hovered 1.0 - 8.0 s: wait 0.5 s, slide at 40 px/s to the end, hold 1.2 s, slide back; leaving, it eases home
                                const double hoverOn = 1.0, hoverOff = 8.4, speed = 40.0;
                                const double slide = over / speed;
                                double off = 0.0;
                                if (t > hoverOn + 0.5 && t < hoverOff)
                                {
                                    const double u = t - hoverOn - 0.5, cyc = slide * 2.0 + 2.4, k2 = std::fmod (u, cyc);
                                    off = k2 < slide ? k2 * speed : (k2 < slide + 1.2 ? over : (k2 < slide * 2.0 + 1.2 ? over - (k2 - slide - 1.2) * speed : 0.0));
                                    if (u < slide) off = u * speed;
                                }
                                static double lastOff = 0.0; if (t >= hoverOff) off = lastOff * (1.0 - ease ((t - hoverOff) / 0.6)); else lastOff = off;
                                juce::Image strip (juce::Image::ARGB, (int) (win.getWidth() * 3), (int) (win.getHeight() * 3), true);
                                { juce::Graphics gs (strip); gs.addTransform (juce::AffineTransform::scale (3.0f)); gs.setColour (text()); gs.setFont (f);
                                  gs.drawText (full, juce::Rectangle<float> (-(float) off, 0.0f, tw + 4.0f, win.getHeight()).toNearestInt(), juce::Justification::centredLeft, false); }
                                // the fades: the right edge while more is hidden there, the left edge once it has moved
                                for (int xx = 0; xx < strip.getWidth(); ++xx)
                                {
                                    const float xf = (float) xx / 3.0f, fw = 34.0f;
                                    float a = 1.0f;
                                    if ((float) off < over - 0.5f) a = juce::jmin (a, (win.getWidth() - xf) / fw);
                                    if (off > 0.5) a = juce::jmin (a, xf / fw);
                                    a = juce::jlimit (0.0f, 1.0f, a);
                                    if (a < 1.0f) for (int yy = 0; yy < strip.getHeight(); ++yy) { const auto px = strip.getPixelAt (xx, yy); strip.setPixelAt (xx, yy, px.withMultipliedAlpha (a)); }
                                }
                                g2.drawImage (strip, win);
                                // the icons after it
                                drawIconForSheet (g2, juce::Rectangle<float> (34, 24).withCentre ({ 704.0f, 35.0f }), FlatButton::polMirror, text(), false);
                                // the pointer, resting over the name while hovered
                                const float pin = (float) (ease ((t - 0.4) / 0.6) * (1.0 - ease ((t - hoverOff) / 0.5)));
                                if (pin > 0.01f)
                                {
                                    const auto tip = juce::Point<float> (560.0f + 120.0f * (1.0f - pin), 40.0f + 30.0f * (1.0f - pin)); const float h = 16.0f;
                                    juce::Path p; p.startNewSubPath (tip); p.lineTo (tip.x, tip.y + h); p.lineTo (tip.x + h * 0.26f, tip.y + h * 0.75f); p.lineTo (tip.x + h * 0.44f, tip.y + h * 1.08f);
                                    p.lineTo (tip.x + h * 0.58f, tip.y + h * 1.0f); p.lineTo (tip.x + h * 0.42f, tip.y + h * 0.7f); p.lineTo (tip.x + h * 0.72f, tip.y + h * 0.7f); p.closeSubPath();
                                    g2.setColour (juce::Colours::black.withAlpha (pin)); g2.fillPath (p); g2.setColour (juce::Colours::white.withAlpha (pin)); g2.strokePath (p, juce::PathStrokeType (1.2f));
                                }
                                g2.setColour (dim()); g2.setFont (mono (10.0f)); g2.drawText (t < hoverOn || t > hoverOff + 0.3 ? "at rest" : "hovered", 20, 2, 120, 12, juce::Justification::left);
                            });
                            return 0;
                        }
                        if (phase == 20)
                        {   // the Simple Blend page in the same look
                            menuCfg.newAuto = true; menuCfg.saveWord = "Export"; menuCfg.exportW = 176.0f; menuCfg.knobFn = keepKnob; menuCfg.tab = 1; menuCfg.shortAuto = true;
                            menuCfg.sndA = "/tmp/mocksnd/LUK AVALANCHE KICK x HIJACK 808 V2.wav"; menuCfg.sndB = "/tmp/mocksnd/F1LTHY LUKRATIVE KICK AVALANCHE.wav";
                            menuCfg.sndA = "/tmp/mocksnd/808 - SKYCORE EXODiA.wav"; menuCfg.sndB = "/tmp/mocksnd/F1LTHY LUKRATIVE KICK AVALANCHE.wav";
                            makeMenu (false, "Sound Stitch Blend page, Simple.png");
                            return 0;
                        }
                        makeMenu (false, "Layout with the picks.png");
                        return 0;
                    }
                    // ================= logos, round 2: two things joining (little or no S), any colours =================
                    const juce::Colour pal[][2] { { A, B }, { juce::Colour (0xfff2b35b), juce::Colour (0xff47c2b1) }, { C, juce::Colour (0xff7ee0a8) }, { juce::Colour (0xffe8e8ee), C }, { juce::Colour (0xffff7a59), juce::Colour (0xff8a7dff) } };
                    using LF = std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour, juce::Colour)>;
                    auto blobP = [] (juce::Point<float> p1, float r1, juce::Point<float> p2, float r2, float k3)
                    {   // two circles joined by a smooth neck (a metaball outline)
                        juce::Path p; const int N = 96; const float th = 1.0f;
                        for (int i = 0; i <= N; ++i)
                        {
                            const float a = (float) i / (float) N * juce::MathConstants<float>::twoPi; const juce::Point<float> dir (std::cos (a), std::sin (a));
                            // march out from the midpoint until the field drops under the threshold
                            const auto mid = (p1 + p2) * 0.5f; float lo = 0.0f, hi = (r1 + r2 + p1.getDistanceFrom (p2)) * 1.2f;
                            for (int it = 0; it < 22; ++it) { const float m = (lo + hi) * 0.5f; const auto q = mid + dir * m; const float fld = r1 * r1 / juce::jmax (0.001f, q.getDistanceSquaredFrom (p1)) + k3 * r2 * r2 / juce::jmax (0.001f, q.getDistanceSquaredFrom (p2)); if (fld > th) lo = m; else hi = m; }
                            const auto q = mid + dir * lo; if (i == 0) p.startNewSubPath (q); else p.lineTo (q);
                        }
                        p.closeSubPath(); return p;
                    };
                    std::vector<std::pair<juce::String, LF>> logos2 {
                        { "1  two drops melting into one", [&] (auto& g, auto r, auto a, auto b) { const auto p1 = r.getCentre().translated (-r.getWidth() * 0.16f, 0), p2 = r.getCentre().translated (r.getWidth() * 0.16f, 0);
                            auto p = blobP (p1, r.getWidth() * 0.2f, p2, r.getWidth() * 0.2f, 1.0f); juce::ColourGradient gr (a, p1.x - r.getWidth() * 0.2f, 0, b, p2.x + r.getWidth() * 0.2f, 0, false); g.setGradientFill (gr); g.fillPath (p); } },
                        { "2  two streams joining into one", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); juce::Path p1, p2; p1.startNewSubPath (r.getX() + s * 0.1f, r.getY() + s * 0.2f); p1.cubicTo (r.getCentreX() - s * 0.1f, r.getY() + s * 0.2f, r.getCentreX() - s * 0.05f, r.getCentreY(), r.getCentreX() + s * 0.1f, r.getCentreY());
                            p2.startNewSubPath (r.getX() + s * 0.1f, r.getBottom() - s * 0.2f); p2.cubicTo (r.getCentreX() - s * 0.1f, r.getBottom() - s * 0.2f, r.getCentreX() - s * 0.05f, r.getCentreY(), r.getCentreX() + s * 0.1f, r.getCentreY());
                            g.setColour (a); g.strokePath (p1, strk (s * 0.08f)); g.setColour (b); g.strokePath (p2, strk (s * 0.08f)); juce::ColourGradient gr (a.interpolatedWith (b, 0.5f), r.getCentreX(), 0, b.interpolatedWith (a, 0.2f), r.getRight(), 0, false); g.setGradientFill (gr); g.drawLine (r.getCentreX() + s * 0.08f, r.getCentreY(), r.getRight() - s * 0.08f, r.getCentreY(), s * 0.11f); } },
                        { "3  two combs meshing", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); for (int i = 0; i < 4; ++i) { const float x = r.getX() + s * (0.2f + 0.2f * (float) i); g.setColour (a); g.fillRoundedRectangle (juce::Rectangle<float> (s * 0.08f, s * 0.38f).withPosition (x - s * 0.04f, r.getY() + s * 0.14f), s * 0.04f); }
                            for (int i = 0; i < 3; ++i) { const float x = r.getX() + s * (0.3f + 0.2f * (float) i); g.setColour (b); g.fillRoundedRectangle (juce::Rectangle<float> (s * 0.08f, s * 0.38f).withPosition (x - s * 0.04f, r.getBottom() - s * 0.52f), s * 0.04f); } } },
                        { "4  zipper teeth closing", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); for (int i = 0; i < 6; ++i) { const float y = r.getY() + s * (0.14f + 0.13f * (float) i); const float close = juce::jmin (1.0f, (float) i / 3.0f);
                            g.setColour (a); g.fillRoundedRectangle (juce::Rectangle<float> (s * 0.2f, s * 0.07f).withPosition (r.getCentreX() - s * 0.2f - s * 0.1f * (1.0f - close) + (i % 2 ? s * 0.06f : 0.0f), y), 2.0f);
                            g.setColour (b); g.fillRoundedRectangle (juce::Rectangle<float> (s * 0.2f, s * 0.07f).withPosition (r.getCentreX() + s * 0.1f * (1.0f - close) - (i % 2 ? 0.0f : s * 0.06f), y + s * 0.065f), 2.0f); } } },
                        { "5  two puzzle halves", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto L = juce::Rectangle<float> (s * 0.34f, s * 0.5f).withPosition (r.getX() + s * 0.14f, r.getY() + s * 0.25f);
                            g.setColour (a); g.fillRoundedRectangle (L, 4.0f); g.fillEllipse (juce::Rectangle<float> (s * 0.16f, s * 0.16f).withCentre ({ L.getRight() + s * 0.04f, L.getCentreY() }));
                            const auto R = L.translated (s * 0.38f, 0); g.setColour (b); g.fillRoundedRectangle (R, 4.0f); g.setColour (page()); g.fillEllipse (juce::Rectangle<float> (s * 0.18f, s * 0.18f).withCentre ({ R.getX() + s * 0.0f, R.getCentreY() }));
                            g.setColour (a); g.fillEllipse (juce::Rectangle<float> (s * 0.16f, s * 0.16f).withCentre ({ L.getRight() + s * 0.04f, L.getCentreY() })); } },
                        { "6  a braid of two strands", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); for (int pass = 0; pass < 2; ++pass) for (int st = 0; st < 2; ++st) { juce::Path p; for (int i = 0; i <= 60; ++i) { const float u = (float) i / 60.0f; const float y = r.getY() + s * 0.1f + s * 0.8f * u, x = r.getCentreX() + std::sin (u * PI2 * 1.5f + (float) st * PI) * s * 0.18f; if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); }
                            const bool front = (pass == 1) == (st == 0); if (! front && pass == 1) continue; g.setColour (st == 0 ? a : b); g.strokePath (p, strk (s * 0.08f)); } } },
                        { "7  two loops woven through each other", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre(); juce::Path l1, l2; l1.addEllipse (juce::Rectangle<float> (s * 0.5f, s * 0.32f).withCentre (c2.translated (0, -s * 0.08f))); l2.addEllipse (juce::Rectangle<float> (s * 0.32f, s * 0.5f).withCentre (c2.translated (s * 0.08f, 0)));
                            g.setColour (a); g.strokePath (l1, strk (s * 0.07f)); g.setColour (b); g.strokePath (l2, strk (s * 0.07f)); g.saveState(); g.reduceClipRegion (juce::Rectangle<float> (c2.x - s * 0.3f, c2.y - s * 0.3f, s * 0.3f, s * 0.3f).toNearestInt()); g.setColour (a); g.strokePath (l1, strk (s * 0.07f)); g.restoreState(); } },
                        { "8  two waves woven over and under", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); for (int st = 0; st < 2; ++st) { g.setColour (st == 0 ? a : b); g.strokePath (waveP (r.getX() + s * 0.08f, r.getRight() - s * 0.08f, r.getCentreY(), s * 0.2f * (st == 0 ? 1.0f : -1.0f), 1.5f), strk (s * 0.07f)); }
                            g.saveState(); g.reduceClipRegion (juce::Rectangle<float> (r.getX() + s * 0.4f, r.getY(), s * 0.2f, s).toNearestInt()); g.setColour (a); g.strokePath (waveP (r.getX() + s * 0.08f, r.getRight() - s * 0.08f, r.getCentreY(), s * 0.2f, 1.5f), strk (s * 0.07f)); g.restoreState(); } },
                        { "9  a dovetail joint", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre(); juce::Path t1; t1.startNewSubPath (r.getX() + s * 0.12f, c2.y - s * 0.24f); t1.lineTo (c2.x - s * 0.06f, c2.y - s * 0.24f); t1.lineTo (c2.x + s * 0.1f, c2.y - s * 0.12f); t1.lineTo (c2.x + s * 0.1f, c2.y + s * 0.12f); t1.lineTo (c2.x - s * 0.06f, c2.y + s * 0.24f); t1.lineTo (r.getX() + s * 0.12f, c2.y + s * 0.24f); t1.closeSubPath();
                            juce::Path t2; t2.startNewSubPath (r.getRight() - s * 0.12f, c2.y - s * 0.24f); t2.lineTo (c2.x - s * 0.02f, c2.y - s * 0.24f); t2.lineTo (c2.x + s * 0.14f, c2.y - s * 0.12f); t2.lineTo (c2.x + s * 0.14f, c2.y + s * 0.12f); t2.lineTo (c2.x - s * 0.02f, c2.y + s * 0.24f); t2.lineTo (r.getRight() - s * 0.12f, c2.y + s * 0.24f); t2.closeSubPath();
                            g.setColour (b); g.fillPath (t2); g.setColour (a); g.fillPath (t1); } },
                        { "10  a needle through two loops", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); g.setColour (a); g.drawEllipse (juce::Rectangle<float> (s * 0.3f, s * 0.3f).withCentre (r.getCentre().translated (-s * 0.14f, s * 0.06f)), s * 0.06f); g.setColour (b); g.drawEllipse (juce::Rectangle<float> (s * 0.3f, s * 0.3f).withCentre (r.getCentre().translated (s * 0.14f, s * 0.06f)), s * 0.06f);
                            g.setColour (text()); g.drawLine (r.getX() + s * 0.08f, r.getY() + s * 0.2f, r.getRight() - s * 0.1f, r.getY() + s * 0.34f, s * 0.04f); g.drawEllipse (juce::Rectangle<float> (s * 0.08f, s * 0.04f).withCentre ({ r.getX() + s * 0.12f, r.getY() + s * 0.2f }), 1.2f); } },
                        { "11  two orbits around one core", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre(); g.saveState(); g.addTransform (juce::AffineTransform::rotation (0.5f, c2.x, c2.y)); g.setColour (a); g.drawEllipse (juce::Rectangle<float> (s * 0.76f, s * 0.3f).withCentre (c2), s * 0.04f); g.restoreState();
                            g.saveState(); g.addTransform (juce::AffineTransform::rotation (-0.5f, c2.x, c2.y)); g.setColour (b); g.drawEllipse (juce::Rectangle<float> (s * 0.76f, s * 0.3f).withCentre (c2), s * 0.04f); g.restoreState(); drawGlow (g, c2, s * 0.2f, a.interpolatedWith (b, 0.5f), 0.6f); g.setColour (a.interpolatedWith (b, 0.5f).brighter (0.4f)); g.fillEllipse (juce::Rectangle<float> (s * 0.14f, s * 0.14f).withCentre (c2)); } },
                        { "12  two chevrons nesting", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre(); juce::Path p1; p1.startNewSubPath (c2.x - s * 0.3f, c2.y - s * 0.24f); p1.lineTo (c2.x + s * 0.02f, c2.y); p1.lineTo (c2.x - s * 0.3f, c2.y + s * 0.24f);
                            juce::Path p2; p2.startNewSubPath (c2.x + s * 0.3f, c2.y - s * 0.24f); p2.lineTo (c2.x - s * 0.02f, c2.y); p2.lineTo (c2.x + s * 0.3f, c2.y + s * 0.24f); g.setColour (a); g.strokePath (p1, strk (s * 0.09f)); g.setColour (b); g.strokePath (p2, strk (s * 0.09f)); } },
                        { "13  two columns of dots merging into one", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); for (int i = 0; i < 6; ++i) { const float u = (float) i / 5.0f, y = r.getY() + s * (0.12f + 0.76f * u), dx = s * 0.22f * (1.0f - u);
                            g.setColour (a.interpolatedWith (b, u * 0.5f)); g.fillEllipse (juce::Rectangle<float> (s * 0.1f, s * 0.1f).withCentre ({ r.getCentreX() - dx, y })); g.setColour (b.interpolatedWith (a, u * 0.5f)); g.fillEllipse (juce::Rectangle<float> (s * 0.1f, s * 0.1f).withCentre ({ r.getCentreX() + dx, y })); } } },
                        { "14  two beams meeting in a point of light", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre(); juce::ColourGradient g1 (a.withAlpha (0.0f), r.getX(), r.getY(), a, c2.x, c2.y, false); g.setGradientFill (g1); juce::Path t1; t1.addTriangle (r.getX() + s * 0.06f, r.getY() + s * 0.12f, r.getX() + s * 0.06f, r.getY() + s * 0.34f, c2.x, c2.y); g.fillPath (t1);
                            juce::ColourGradient g2 (b.withAlpha (0.0f), r.getX(), r.getBottom(), b, c2.x, c2.y, false); g.setGradientFill (g2); juce::Path t2; t2.addTriangle (r.getX() + s * 0.06f, r.getBottom() - s * 0.12f, r.getX() + s * 0.06f, r.getBottom() - s * 0.34f, c2.x, c2.y); g.fillPath (t2);
                            drawGlow (g, c2, s * 0.3f, a.interpolatedWith (b, 0.5f), 0.7f); g.setColour (juce::Colours::white); g.fillEllipse (juce::Rectangle<float> (s * 0.1f, s * 0.1f).withCentre (c2)); g.setColour (a.interpolatedWith (b, 0.5f)); g.drawLine (c2.x, c2.y, r.getRight() - s * 0.06f, c2.y, s * 0.06f); } },
                        { "15  two crescents making a circle", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(), d = s * 0.66f; const auto c2 = r.getCentre(); juce::Path full; full.addEllipse (juce::Rectangle<float> (d, d).withCentre (c2)); g.saveState(); g.reduceClipRegion (full);
                            g.setColour (a); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (c2)); g.setColour (b); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (c2.translated (s * 0.16f, -s * 0.08f))); g.restoreState(); g.setColour (page()); g.drawEllipse (juce::Rectangle<float> (d, d).withCentre (c2.translated (s * 0.16f, -s * 0.08f)), 1.5f); } },
                        { "16  a bubble inside a bubble", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre(); g.setColour (a.withAlpha (0.35f)); g.fillEllipse (juce::Rectangle<float> (s * 0.7f, s * 0.7f).withCentre (c2)); g.setColour (a); g.drawEllipse (juce::Rectangle<float> (s * 0.7f, s * 0.7f).withCentre (c2), s * 0.035f);
                            g.setColour (b); g.fillEllipse (juce::Rectangle<float> (s * 0.34f, s * 0.34f).withCentre (c2.translated (s * 0.1f, s * 0.08f))); g.setColour (juce::Colours::white.withAlpha (0.6f)); g.fillEllipse (juce::Rectangle<float> (s * 0.08f, s * 0.08f).withCentre (c2.translated (-s * 0.16f, -s * 0.16f))); } },
                        { "17  a woven square (2 x 2)", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto bb = r.reduced (s * 0.18f); for (int i = 0; i < 2; ++i) { g.setColour (a); g.fillRoundedRectangle (juce::Rectangle<float> (bb.getWidth(), s * 0.16f).withPosition (bb.getX(), bb.getY() + bb.getHeight() * (0.15f + 0.5f * (float) i)), s * 0.04f); }
                            for (int i = 0; i < 2; ++i) { const float x = bb.getX() + bb.getWidth() * (0.15f + 0.5f * (float) i); g.setColour (b); g.fillRoundedRectangle (juce::Rectangle<float> (s * 0.16f, bb.getHeight()).withPosition (x, bb.getY()), s * 0.04f);
                                g.setColour (a); g.fillRoundedRectangle (juce::Rectangle<float> (s * 0.16f, s * 0.16f).withPosition (x, bb.getY() + bb.getHeight() * (0.15f + 0.5f * (float) (1 - i))), s * 0.02f); } } },
                        { "18  a cross-stitch: one X, two threads", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre(); g.setColour (a); g.drawLine (c2.x - s * 0.26f, c2.y - s * 0.26f, c2.x + s * 0.26f, c2.y + s * 0.26f, s * 0.1f); g.setColour (b); g.drawLine (c2.x - s * 0.26f, c2.y + s * 0.26f, c2.x + s * 0.26f, c2.y - s * 0.26f, s * 0.1f);
                            for (auto p : { c2.translated (-s * 0.32f, -s * 0.32f), c2.translated (s * 0.32f, s * 0.32f), c2.translated (-s * 0.32f, s * 0.32f), c2.translated (s * 0.32f, -s * 0.32f) }) { g.setColour (text().withAlpha (0.6f)); g.fillEllipse (juce::Rectangle<float> (s * 0.05f, s * 0.05f).withCentre (p)); } } },
                        { "19  two ribbons twisting into one", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); for (int st = 0; st < 2; ++st) { juce::Path p; for (int i = 0; i <= 60; ++i) { const float u = (float) i / 60.0f; const float x = r.getX() + s * 0.08f + s * 0.84f * u, y = r.getCentreY() + (st == 0 ? -1.0f : 1.0f) * s * 0.26f * (1.0f - u) * std::cos (u * PI * 1.5f); if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); }
                            g.setColour (st == 0 ? a : b); g.strokePath (p, strk (s * 0.09f * 1.0f)); } } },
                        { "20  two halves of a hexagon snapping", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre(); const float rr = s * 0.32f; auto half = [&] (int from, float dx, juce::Colour col) { juce::Path h; for (int i = 0; i <= 3; ++i) { const float an = PI / 6.0f + (float) (i + from) * PI / 3.0f; const juce::Point<float> p (c2.x + dx + std::cos (an) * rr, c2.y + std::sin (an) * rr); if (i == 0) h.startNewSubPath (p); else h.lineTo (p); } h.closeSubPath(); g.setColour (col); g.fillPath (h); };
                            half (-2, -s * 0.04f, a); half (1, s * 0.04f, b); } },
                        { "21  two comets merging", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre().translated (s * 0.14f, 0); for (int st = 0; st < 2; ++st) { juce::Path p; p.startNewSubPath (r.getX() + s * 0.08f, r.getCentreY() + (st == 0 ? -1.0f : 1.0f) * s * 0.28f); p.quadraticTo (c2.x - s * 0.2f, r.getCentreY() + (st == 0 ? -1.0f : 1.0f) * s * 0.2f, c2.x, c2.y);
                            juce::ColourGradient gr ((st == 0 ? a : b).withAlpha (0.0f), r.getX(), 0, st == 0 ? a : b, c2.x, 0, false); g.setGradientFill (gr); g.strokePath (p, strk (s * 0.07f)); }
                            drawGlow (g, c2, s * 0.26f, a.interpolatedWith (b, 0.5f), 0.7f); g.setColour (a.interpolatedWith (b, 0.5f).brighter (0.5f)); g.fillEllipse (juce::Rectangle<float> (s * 0.16f, s * 0.16f).withCentre (c2)); } },
                        { "22  two blocks, the overlap mixed", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto b1 = juce::Rectangle<float> (s * 0.46f, s * 0.46f).withCentre (r.getCentre().translated (-s * 0.11f, -s * 0.11f)), b2 = b1.translated (s * 0.22f, s * 0.22f);
                            g.setColour (a); g.fillRoundedRectangle (b1, s * 0.06f); g.setColour (b); g.fillRoundedRectangle (b2, s * 0.06f); g.setColour (a.interpolatedWith (b, 0.5f).brighter (0.3f)); g.fillRect (b1.getIntersection (b2)); } },
                        { "23  two arcs closing into a ring", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre(); const float rr = s * 0.3f; juce::Path p1; p1.addCentredArc (c2.x, c2.y, rr, rr, 0.0f, -PI * 0.92f, -PI * 0.08f, true); juce::Path p2; p2.addCentredArc (c2.x, c2.y, rr, rr, 0.0f, PI * 0.08f, PI * 0.92f, true);
                            g.setColour (a); g.strokePath (p1, strk (s * 0.1f)); g.setColour (b); g.strokePath (p2, strk (s * 0.1f)); for (float an : { 0.0f, PI }) { drawGlow (g, { c2.x + std::sin (an) * rr, c2.y - std::cos (an) * rr }, s * 0.12f, juce::Colours::white, 0.5f); } } },
                        { "24  a spliced tape", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre(); juce::Path t1; t1.startNewSubPath (r.getX() + s * 0.08f, c2.y - s * 0.12f); t1.lineTo (c2.x + s * 0.06f, c2.y - s * 0.12f); t1.lineTo (c2.x - s * 0.06f, c2.y + s * 0.12f); t1.lineTo (r.getX() + s * 0.08f, c2.y + s * 0.12f); t1.closeSubPath();
                            juce::Path t2; t2.startNewSubPath (r.getRight() - s * 0.08f, c2.y - s * 0.12f); t2.lineTo (c2.x + s * 0.1f, c2.y - s * 0.12f); t2.lineTo (c2.x - s * 0.02f, c2.y + s * 0.12f); t2.lineTo (r.getRight() - s * 0.08f, c2.y + s * 0.12f); t2.closeSubPath();
                            g.setColour (a); g.fillPath (t1); g.setColour (b); g.fillPath (t2); g.setColour (juce::Colours::white.withAlpha (0.85f)); g.drawLine (c2.x + s * 0.08f, c2.y - s * 0.16f, c2.x - s * 0.04f, c2.y + s * 0.16f, 1.6f); } },
                        { "25  a double helix, short", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); for (int st = 0; st < 2; ++st) { g.setColour (st == 0 ? a : b); g.strokePath (waveP (r.getX() + s * 0.1f, r.getRight() - s * 0.1f, r.getCentreY(), s * 0.22f * (st == 0 ? 1.0f : -1.0f), 1.0f), strk (s * 0.06f)); }
                            g.setColour (text().withAlpha (0.35f)); for (int i = 1; i < 6; ++i) { const float u = (float) i / 6.0f, x = r.getX() + s * 0.1f + s * 0.8f * u, aa = std::sin (u * PI2) * s * 0.22f; g.drawLine (x, r.getCentreY() - aa, x, r.getCentreY() + aa, 1.2f); } } },
                        { "26  two magnets pulling together", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre(); juce::Path u1; u1.addCentredArc (c2.x - s * 0.06f, c2.y, s * 0.24f, s * 0.24f, 0.0f, PI, PI2, true); g.setColour (a); g.strokePath (u1, strk (s * 0.12f));
                            juce::Path u2; u2.addCentredArc (c2.x + s * 0.06f, c2.y, s * 0.24f, s * 0.24f, 0.0f, 0.0f, PI, true); g.setColour (b); g.strokePath (u2, strk (s * 0.12f)); drawGlow (g, c2, s * 0.14f, juce::Colours::white, 0.4f); } },
                        { "27  two waves, one line out", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); g.setColour (a); g.strokePath (waveP (r.getX() + s * 0.06f, r.getCentreX(), r.getCentreY() - s * 0.16f, s * 0.1f, 1.0f), strk (s * 0.06f)); g.setColour (b); g.strokePath (waveP (r.getX() + s * 0.06f, r.getCentreX(), r.getCentreY() + s * 0.16f, s * 0.1f, 2.0f), strk (s * 0.06f));
                            juce::ColourGradient gr (a, r.getCentreX(), 0, b, r.getRight(), 0, false); g.setGradientFill (gr); g.strokePath (waveP (r.getCentreX() + s * 0.04f, r.getRight() - s * 0.06f, r.getCentreY(), s * 0.22f, 1.0f), strk (s * 0.08f)); } },
                        { "28  a knot of one thread in two colours", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto c2 = r.getCentre(); juce::Path p; for (int i = 0; i <= 200; ++i) { const float u = (float) i / 200.0f * PI2; const float rr = s * (0.2f + 0.1f * std::cos (3.0f * u)); const juce::Point<float> pt (c2.x + rr * std::cos (2.0f * u), c2.y + rr * std::sin (2.0f * u)); if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt); }
                            juce::ColourGradient gr (a, r.getX(), r.getY(), b, r.getRight(), r.getBottom(), false); g.setGradientFill (gr); g.strokePath (p, strk (s * 0.06f)); } },
                        { "29  two drops, a shared glow", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); auto drop = [&] (juce::Point<float> p, juce::Colour col, float ang) { juce::Path d; d.startNewSubPath (p.x, p.y - s * 0.24f); d.quadraticTo (p.x + s * 0.18f, p.y, p.x, p.y + s * 0.12f); d.quadraticTo (p.x - s * 0.18f, p.y, p.x, p.y - s * 0.24f); d.applyTransform (juce::AffineTransform::rotation (ang, p.x, p.y)); g.setColour (col); g.fillPath (d); };
                            drawGlow (g, r.getCentre(), s * 0.3f, a.interpolatedWith (b, 0.5f), 0.45f); drop (r.getCentre().translated (-s * 0.12f, 0), a, 0.5f); drop (r.getCentre().translated (s * 0.12f, 0), b, -0.5f); } },
                        { "30  two circles fused, a bright seam", [&] (auto& g, auto r, auto a, auto b) { const float s = r.getWidth(); const auto p1 = r.getCentre().translated (-s * 0.14f, 0), p2 = r.getCentre().translated (s * 0.14f, 0); auto p = blobP (p1, s * 0.22f, p2, s * 0.22f, 1.0f);
                            g.saveState(); g.reduceClipRegion (p); g.setColour (a); g.fillRect (r.withRight (r.getCentreX())); g.setColour (b); g.fillRect (r.withLeft (r.getCentreX())); g.restoreState(); drawGlow (g, r.getCentre(), s * 0.2f, juce::Colours::white, 0.5f); g.setColour (juce::Colours::white.withAlpha (0.9f)); g.drawLine (r.getCentreX(), r.getY() + s * 0.24f, r.getCentreX(), r.getBottom() - s * 0.24f, 1.6f); } },
                    };
                    {
                        const int cols = 6, rows = 5, W = 40 + cols * 230 + 24, H = 66 + rows * 214 + 10;
                        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
                        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
                        g.fillAll (page());
                        g.setColour (text()); g.setFont (heading (22.0f)); g.drawText ("Logos, round 2: two things joining into one (no S needed). Each in two colour pairs, then small with the name", 40, 20, W - 60, 30, juce::Justification::left);
                        for (int i = 0; i < 30; ++i)
                        {
                            auto cell = juce::Rectangle<float> (40.0f + (i % cols) * 230.0f, 66.0f + (i / cols) * 214.0f, 216.0f, 200.0f);
                            g.setColour (card()); g.fillRoundedRectangle (cell, 14.0f);
                            const auto& p1 = pal[i % 5]; const auto& p2 = pal[(i + 2) % 5];
                            logos2[(size_t) i].second (g, juce::Rectangle<float> (78, 78).withCentre ({ cell.getX() + 56, cell.getY() + 56 }), p1[0], p1[1]);
                            logos2[(size_t) i].second (g, juce::Rectangle<float> (78, 78).withCentre ({ cell.getRight() - 56, cell.getY() + 56 }), p2[0], p2[1]);
                            logos2[(size_t) i].second (g, juce::Rectangle<float> (24, 24).withCentre ({ cell.getX() + 30, cell.getY() + 128 }), p1[0], p1[1]);
                            g.setColour (text()); g.setFont (body (15.0f, true)); g.drawText ("Sound Stitch", (int) cell.getX() + 48, (int) cell.getY() + 118, 150, 20, juce::Justification::centredLeft);
                            g.setColour (dim()); g.setFont (body (11.5f)); g.drawFittedText (logos2[(size_t) i].first, cell.withTop (cell.getBottom() - 46).reduced (8, 4).toNearestInt(), juce::Justification::centred, 2);
                        }
                        save (im, dir.getChildFile ("5 Logos round 2.png"));
                    }
                    return 0;
                }
                if (phase == 11 || phase == 13)
                {
                    // ================= export sound: a wave with an arrow going out =================
                    auto headAt = [&] (juce::Graphics& g, juce::Point<float> tip, juce::Point<float> dir, float h, juce::Colour c, float w)
                    { const auto n = juce::Point<float> (-dir.y, dir.x); juce::Path ch; ch.startNewSubPath (tip - dir * h + n * h); ch.lineTo (tip); ch.lineTo (tip - dir * h - n * h); g.setColour (c); g.strokePath (ch, strk (w)); };
                    auto waveIn = [&] (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour c, int type, float w, float ph)
                    {
                        g.setColour (c);
                        switch (type)
                        {
                            case 0: g.strokePath (waveP (b.getX(), b.getRight(), b.getCentreY(), b.getHeight() * 0.4f, 1.5f, 0.0f, ph), strk (w)); break;
                            case 1: g.strokePath (waveP (b.getX(), b.getRight(), b.getCentreY(), b.getHeight() * 0.48f, 2.0f, 0.75f, ph), strk (w)); break;
                            case 2: for (int i = 0; i < 6; ++i) { const float h = b.getHeight() * (0.95f - 0.13f * (float) i) * (i % 2 ? 0.75f : 1.0f); g.fillRoundedRectangle (juce::Rectangle<float> (w * 1.1f, h).withCentre ({ b.getX() + b.getWidth() * ((float) i + 0.5f) / 6.0f, b.getCentreY() }), w * 0.5f); } break;
                            case 3: { g.drawRoundedRectangle (b.expanded (b.getWidth() * 0.12f, b.getHeight() * 0.3f), b.getHeight() * 0.3f, w * 0.9f); g.strokePath (waveP (b.getX(), b.getRight(), b.getCentreY(), b.getHeight() * 0.3f, 1.5f, 0.0f, ph), strk (w * 0.9f)); } break;
                            case 4: { const auto f = b.expanded (b.getWidth() * 0.12f, b.getHeight() * 0.6f); juce::Path fp; fp.startNewSubPath (f.getX(), f.getY()); fp.lineTo (f.getRight() - f.getWidth() * 0.28f, f.getY()); fp.lineTo (f.getRight(), f.getY() + f.getWidth() * 0.28f); fp.lineTo (f.getRight(), f.getBottom()); fp.lineTo (f.getX(), f.getBottom()); fp.closeSubPath();
                                      g.strokePath (fp, strk (w * 0.9f)); g.strokePath (waveP (b.getX() + b.getWidth() * 0.06f, b.getRight() - b.getWidth() * 0.06f, b.getCentreY() + b.getHeight() * 0.15f, b.getHeight() * 0.25f, 1.5f, 0.0f, ph), strk (w * 0.85f)); } break;
                            default: { juce::Path p; p.startNewSubPath (b.getX(), b.getCentreY()); for (int i = 0; i <= 40; ++i) { const float u = (float) i / 40.0f; p.lineTo (b.getX() + b.getWidth() * u, b.getCentreY() - b.getHeight() * 0.48f * (1.0f - 0.7f * u) * std::abs (std::sin (u * 9.0f + ph))); }
                                       for (int i = 40; i >= 0; --i) { const float u = (float) i / 40.0f; p.lineTo (b.getX() + b.getWidth() * u, b.getCentreY() + b.getHeight() * 0.48f * (1.0f - 0.7f * u) * std::abs (std::sin (u * 9.0f + ph))); } p.closeSubPath(); g.setColour (c.withMultipliedAlpha (0.85f)); g.fillPath (p); } break;
                        }
                    };
                    struct Ex { const char* name; int wave, arrow; };
                    const Ex exs[] { { "1  wave, arrow out to the right", 0, 0 }, { "2  wave turning into the arrow", 0, 3 }, { "3  fading wave, arrow right", 1, 0 }, { "4  fading wave turning into the arrow", 1, 3 },
                                     { "5  bars, arrow right", 2, 0 }, { "6  bars, arrow up and out", 2, 1 }, { "7  wave in a box, arrow up and out", 3, 1 }, { "8  wave in a box, arrow right", 3, 0 },
                                     { "9  wave file, arrow right", 4, 0 }, { "10  wave file, arrow up and out", 4, 1 }, { "11  solid wave, arrow right", 5, 0 }, { "12  solid wave turning into the arrow", 5, 3 },
                                     { "13  wave, arrow curving out", 0, 4 }, { "14  fading wave, arrow curving out", 1, 4 }, { "15  wave in a box, arrow out the top", 3, 2 }, { "16  wave file, arrow out the top", 4, 2 },
                                     { "17  bars turning into the arrow", 2, 3 }, { "18  solid wave, arrow up and out", 5, 1 }, { "19  wave, arrow up and out", 0, 1 }, { "20  fading wave, arrow up and out", 1, 1 } };
                    std::vector<std::pair<juce::String, IconFn>> exportIcons;
                    for (const auto& e : exs)
                    {
                        const int wv = e.wave, ar = e.arrow;
                        exportIcons.push_back ({ e.name, [&, wv, ar] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t) {
                            const float hv = (float) ease (t / 0.3), m = r.getWidth() * 0.07f * hv * (0.55f + 0.45f * (float) std::sin (juce::jmax (0.0, t - 0.3) * PI2 / 1.3)), ph = (float) t * 1.2f;
                            const float w = juce::jmax (1.4f, r.getWidth() * 0.042f);
                            switch (ar)
                            {
                                case 0: { const auto b = juce::Rectangle<float> (r.getX() + r.getWidth() * 0.08f, r.getCentreY() - r.getHeight() * 0.22f, r.getWidth() * 0.44f, r.getHeight() * 0.44f);
                                          waveIn (g, b, c, wv, w, ph); g.setColour (c); g.drawLine (b.getRight() + r.getWidth() * 0.08f + m, r.getCentreY(), r.getRight() - r.getWidth() * 0.06f + m, r.getCentreY(), w);
                                          headAt (g, { r.getRight() - r.getWidth() * 0.06f + m, r.getCentreY() }, { 1, 0 }, r.getWidth() * 0.1f, c, w); } break;
                                case 1: { const auto b = juce::Rectangle<float> (r.getX() + r.getWidth() * 0.1f, r.getY() + r.getHeight() * 0.42f, r.getWidth() * 0.5f, r.getHeight() * 0.36f);
                                          waveIn (g, b, c, wv, w, ph); const auto from = juce::Point<float> (r.getX() + r.getWidth() * 0.58f, r.getY() + r.getHeight() * 0.42f), to = juce::Point<float> (r.getRight() - r.getWidth() * 0.1f + m, r.getY() + r.getHeight() * 0.1f - m);
                                          g.setColour (c); g.drawLine ({ from, to }, w); headAt (g, to, (to - from) / from.getDistanceFrom (to), r.getWidth() * 0.1f, c, w); } break;
                                case 2: { const auto b = juce::Rectangle<float> (r.getX() + r.getWidth() * 0.22f, r.getY() + r.getHeight() * 0.56f, r.getWidth() * 0.56f, r.getHeight() * 0.22f);
                                          waveIn (g, b, c, wv, w, ph); g.setColour (c); g.drawLine (r.getCentreX(), r.getY() + r.getHeight() * 0.42f, r.getCentreX(), r.getY() + r.getHeight() * 0.08f - m, w);
                                          headAt (g, { r.getCentreX(), r.getY() + r.getHeight() * 0.08f - m }, { 0, -1 }, r.getWidth() * 0.1f, c, w); } break;
                                case 3: { // the wave's last cycle straightens into the arrow
                                          const float x0 = r.getX() + r.getWidth() * 0.06f, x1 = r.getRight() - r.getWidth() * 0.08f + m, y = r.getCentreY();
                                          if (wv == 2 || wv == 5) { waveIn (g, juce::Rectangle<float> (x0, y - r.getHeight() * 0.24f, r.getWidth() * 0.46f, r.getHeight() * 0.48f), c, wv, w, ph); g.setColour (c); g.drawLine (x0 + r.getWidth() * 0.5f, y, x1, y, w); }
                                          else { juce::Path p; for (int i = 0; i <= 80; ++i) { const float u = (float) i / 80.0f, x = x0 + (x1 - x0) * u, k2 = juce::jlimit (0.0f, 1.0f, (0.62f - u) / 0.25f);
                                                     const float amp = r.getHeight() * 0.3f * k2 * (wv == 1 ? (1.0f - 0.5f * u) : 1.0f); const juce::Point<float> pt (x, y - std::sin (u * PI2 * 2.0f + ph) * amp); if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt); }
                                                 g.setColour (c); g.strokePath (p, strk (w)); }
                                          headAt (g, { x1, y }, { 1, 0 }, r.getWidth() * 0.1f, c, w); } break;
                                default: { const auto b = juce::Rectangle<float> (r.getX() + r.getWidth() * 0.06f, r.getY() + r.getHeight() * 0.5f, r.getWidth() * 0.46f, r.getHeight() * 0.32f);
                                           waveIn (g, b, c, wv, w, ph); juce::Path a; a.startNewSubPath (b.getRight() + 2, b.getCentreY()); a.quadraticTo (r.getRight() - r.getWidth() * 0.12f + m * 0.5f, b.getCentreY(), r.getRight() - r.getWidth() * 0.14f + m * 0.5f, r.getY() + r.getHeight() * 0.14f - m);
                                           g.setColour (c); g.strokePath (a, strk (w)); headAt (g, a.getPointAlongPath (a.getLength()), { 0, -1 }, r.getWidth() * 0.1f, c, w); } break;
                            }
                        } });
                    }
                    // ================= drag to DAW: a cursor (with its little tail) moving a sound =================
                    auto cursor = [&] (juce::Graphics& g, juce::Point<float> tip, float h, juce::Colour c, float w)
                    {
                        juce::Path p; p.startNewSubPath (tip); p.lineTo (tip.x, tip.y + h); p.lineTo (tip.x + h * 0.24f, tip.y + h * 0.78f);
                        p.lineTo (tip.x + h * 0.4f, tip.y + h * 1.1f); p.lineTo (tip.x + h * 0.55f, tip.y + h * 1.03f); p.lineTo (tip.x + h * 0.4f, tip.y + h * 0.72f);
                        p.lineTo (tip.x + h * 0.7f, tip.y + h * 0.72f); p.closeSubPath();
                        g.setColour (page()); g.fillPath (p); g.setColour (c); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    };
                    auto clip = [&] (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour c, float w, int kind, float ph)
                    {
                        g.setColour (page()); g.fillRoundedRectangle (b, b.getHeight() * 0.24f);
                        g.setColour (c); if (kind != 3) g.drawRoundedRectangle (b, b.getHeight() * 0.24f, w);
                        const auto in = b.reduced (b.getWidth() * 0.14f, b.getHeight() * 0.22f);
                        if (kind == 1) for (int i = 0; i < 5; ++i) g.fillRoundedRectangle (juce::Rectangle<float> (w, in.getHeight() * (0.9f - 0.15f * (float) i)).withCentre ({ in.getX() + in.getWidth() * ((float) i + 0.5f) / 5.0f, in.getCentreY() }), w * 0.5f);
                        else if (kind == 2) { g.setColour (c.withAlpha (0.35f)); g.fillRoundedRectangle (b, b.getHeight() * 0.24f); g.setColour (c); g.strokePath (waveP (in.getX(), in.getRight(), in.getCentreY(), in.getHeight() * 0.45f, 2.0f, 0.3f, ph), strk (w)); }
                        else g.strokePath (waveP (in.getX(), in.getRight(), in.getCentreY(), in.getHeight() * 0.45f, 2.0f, 0.3f, ph), strk (w));
                    };
                    struct Dr { const char* name; int kind; };
                    const Dr drs[] { { "1  cursor holding a clip", 0 }, { "2  cursor holding a wave", 1 }, { "3  cursor holding bars", 2 }, { "4  cursor + clip, motion lines", 3 }, { "5  cursor + clip, dotted path", 4 },
                                     { "6  cursor dropping a clip on a lane", 5 }, { "7  cursor + clip, a ghost behind", 6 }, { "8  cursor + clip, a plus badge", 7 }, { "9  cursor, wave trail", 8 }, { "10  cursor, clip into lanes", 9 },
                                     { "11  cursor + small arrow", 10 }, { "12  cursor + tilted clip", 11 }, { "13  cursor + lit clip", 12 }, { "14  cursor, motion lines only", 13 }, { "15  cursor + clip, the lane lights", 14 },
                                     { "16  cursor + wave file", 15 }, { "17  cursor + two clips", 16 }, { "18  cursor + glowing clip", 17 }, { "19  cursor, arc of dots", 18 }, { "20  cursor + filled clip", 19 } };
                    std::vector<std::pair<juce::String, IconFn>> dragIcons;
                    for (const auto& d : drs)
                    {
                        const int kd = d.kind;
                        dragIcons.push_back ({ d.name, [&, kd] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double t) {
                            const float hv = (float) ease (t / 0.3), mv = hv * (0.55f + 0.45f * (float) std::sin (juce::jmax (0.0, t - 0.3) * PI2 / 1.4)), ph = (float) t * 1.4f;
                            const float s = r.getWidth(), w = juce::jmax (1.3f, s * 0.035f), mx = s * 0.1f * mv, my = s * 0.05f * mv;
                            const auto cb = juce::Rectangle<float> (s * 0.5f, s * 0.32f).withPosition (r.getX() + s * 0.1f + mx, r.getY() + s * 0.2f + my);
                            const auto tip = juce::Point<float> (cb.getCentreX() + s * 0.06f, cb.getCentreY() + s * 0.02f);
                            const float ch = s * 0.36f;
                            switch (kd)
                            {
                                case 1: g.setColour (c); g.strokePath (waveP (cb.getX(), cb.getRight(), cb.getCentreY(), cb.getHeight() * 0.42f, 2.0f, 0.3f, ph), strk (w)); break;
                                case 2: clip (g, cb, c, w, 1, ph); break;
                                case 3: case 13: { g.setColour (c.withAlpha (0.4f + 0.4f * hv)); for (int i = 0; i < 3; ++i) g.drawLine (r.getX() + s * 0.02f + mx * 0.4f, cb.getY() + cb.getHeight() * (0.2f + 0.3f * (float) i), cb.getX() - s * 0.04f, cb.getY() + cb.getHeight() * (0.2f + 0.3f * (float) i), w * 0.8f); if (kd == 3) clip (g, cb, c, w, 0, ph); } break;
                                case 4: case 18: { g.setColour (c.withAlpha (0.45f)); for (int i = 0; i < 6; ++i) { const float u = (float) i / 6.0f; const auto p = juce::Point<float> (r.getX() + s * 0.06f + (tip.x - r.getX() - s * 0.06f) * u, r.getBottom() - s * 0.1f - (r.getBottom() - s * 0.1f - tip.y) * u * (kd == 18 ? (2.0f - u) : 1.0f)); g.fillEllipse (juce::Rectangle<float> (w * 1.3f, w * 1.3f).withCentre (p)); }
                                                   if (kd == 4) clip (g, cb, c, w, 0, ph); } break;
                                case 5: case 9: case 14: { const float ly = r.getBottom() - s * 0.12f;
                                    if (kd == 9) for (int i = 0; i < 3; ++i) { g.setColour (c.withAlpha (i == 1 ? 0.2f + 0.4f * hv : 0.2f)); g.fillRoundedRectangle (juce::Rectangle<float> (s * 0.34f, s * 0.12f).withPosition (r.getRight() - s * 0.38f, r.getY() + s * (0.22f + 0.2f * (float) i)), 2.0f); }
                                    else { g.setColour (kd == 14 ? c.interpolatedWith (C.brighter (0.4f), hv) : c.withAlpha (0.45f)); g.drawLine (r.getX() + s * 0.06f, ly, r.getRight() - s * 0.06f, ly, kd == 14 ? w * 1.3f : w * 0.9f); if (kd == 14 && hv > 0) drawGlow (g, { r.getCentreX(), ly }, s * 0.3f, C, 0.25f * hv); }
                                    clip (g, cb, c, w, 0, ph); } break;
                                case 6: { clip (g, cb.translated (-mx - s * 0.04f, -my), c.withAlpha (0.3f), w, 0, ph); clip (g, cb, c, w, 0, ph); } break;
                                case 7: { clip (g, cb, c, w, 0, ph); const auto bp = cb.getTopRight().translated (-s * 0.02f, s * 0.02f); g.setColour (C.brighter (0.4f)); g.fillEllipse (juce::Rectangle<float> (s * 0.14f, s * 0.14f).withCentre (bp));
                                          g.setColour (page()); g.drawLine (bp.x - s * 0.04f, bp.y, bp.x + s * 0.04f, bp.y, w * 0.9f); g.drawLine (bp.x, bp.y - s * 0.04f, bp.x, bp.y + s * 0.04f, w * 0.9f); } break;
                                case 8: { g.setColour (c.withAlpha (0.5f)); g.strokePath (waveP (r.getX() + s * 0.04f, tip.x, tip.y + s * 0.04f, s * 0.08f, 2.0f, 0.0f, ph * 2.0f), strk (w * 0.9f)); } break;
                                case 10: { const float y = r.getBottom() - s * 0.16f; g.setColour (c); g.drawLine (r.getX() + s * 0.1f + mx, y, r.getX() + s * 0.42f + mx, y, w); headAt (g, { r.getX() + s * 0.42f + mx, y }, { 1, 0 }, s * 0.06f, c, w); } break;
                                case 11: { g.saveState(); g.addTransform (juce::AffineTransform::rotation (-0.22f, cb.getCentreX(), cb.getCentreY())); clip (g, cb, c, w, 0, ph); g.restoreState(); } break;
                                case 12: case 17: { if (kd == 17 || hv > 0) drawGlow (g, cb.getCentre(), s * 0.36f, C, kd == 17 ? 0.3f + 0.2f * hv : 0.3f * hv); clip (g, cb, kd == 12 ? c.interpolatedWith (C.brighter (0.4f), hv) : c, w, 0, ph); } break;
                                case 15: { const auto f = cb.withSizeKeepingCentre (cb.getHeight() * 1.0f, cb.getHeight() * 1.3f); juce::Path fp; fp.startNewSubPath (f.getX(), f.getY()); fp.lineTo (f.getRight() - f.getWidth() * 0.3f, f.getY()); fp.lineTo (f.getRight(), f.getY() + f.getWidth() * 0.3f); fp.lineTo (f.getRight(), f.getBottom()); fp.lineTo (f.getX(), f.getBottom()); fp.closeSubPath();
                                           g.setColour (page()); g.fillPath (fp); g.setColour (c); g.strokePath (fp, strk (w)); g.strokePath (waveP (f.getX() + f.getWidth() * 0.15f, f.getRight() - f.getWidth() * 0.15f, f.getCentreY() + f.getHeight() * 0.1f, f.getHeight() * 0.12f, 1.5f, 0.0f, ph), strk (w * 0.9f)); } break;
                                case 16: { clip (g, cb.translated (s * 0.06f, -s * 0.1f), c.withAlpha (0.5f), w, 0, ph); clip (g, cb, c, w, 0, ph); } break;
                                case 19: clip (g, cb, c, w, 2, ph); break;
                                default: clip (g, cb, c, w, 0, ph); break;
                            }
                            if (kd == 13) cursor (g, tip.translated (-s * 0.1f, -s * 0.05f), ch, c, w); else cursor (g, tip, ch, c, w);
                        } });
                    }
                    if (phase == 11)
                    {
                        sheet ("Export sound: 20 waves with an arrow going out (hovered: the arrow moves out, the wave scrolls)", "Export sound", exportIcons, 1.0, "3 Export sound icons.png");
                        gridGif ("exportgif", exportIcons, 5, 5.0, 90, 90);
                        sheet ("Drag to DAW: 20 cursors (with a tail) moving a sound (hovered: they drag)", "Drag to DAW", dragIcons, 1.0, "4 Drag to DAW icons.png");
                        gridGif ("draggif", dragIcons, 5, 5.0, 90, 90);
                    }
                    // ================= knobs: 20 in the new language (black, halo, thin, dots) =================
                    using KnobFn = std::function<void (juce::Graphics&, juce::Point<float>, float, float, juce::Colour, float)>;   // centre, radius, value 0..1, colour, hover 0..1
                    const float a0 = PI * 1.25f, a1 = PI * 2.75f;
                    auto angle = [&] (float v) { return a0 + (a1 - a0) * v; };
                    auto onRing = [] (juce::Point<float> c2, float rr, float a) { return juce::Point<float> (c2.x + std::sin (a) * rr, c2.y - std::cos (a) * rr); };
                    auto arcP = [&] (juce::Point<float> c2, float rr, float from, float to) { juce::Path p; p.addCentredArc (c2.x, c2.y, rr, rr, 0.0f, from, to, true); return p; };
                    auto kbody = [&] (juce::Graphics& g, juce::Point<float> c2, float rr, float k3) { juce::ColourGradient b2 (control().brighter (0.12f), c2.x, c2.y - rr, control().darker (0.4f), c2.x, c2.y + rr, false); g.setGradientFill (b2); g.fillEllipse (juce::Rectangle<float> (rr * 2 * k3, rr * 2 * k3).withCentre (c2)); };
                    auto pointer = [&] (juce::Graphics& g, juce::Point<float> c2, float rr, float v, float from, float to, float w) { const float a = angle (v); g.setColour (juce::Colours::white.withAlpha (0.92f)); g.drawLine ({ onRing (c2, rr * from, a), onRing (c2, rr * to, a) }, w); };
                    std::vector<std::pair<juce::String, KnobFn>> knobs {
                        { "1  lit ticks (today's pick), thinner", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { drawGlow (g, c2, rr * 1.7f, col, 0.05f + 0.12f * v + 0.12f * hv);
                            for (int i = 0; i <= 24; ++i) { const float a = a0 + (a1 - a0) * (float) i / 24.0f; g.setColour (a <= angle (v) + 0.001f ? col.brighter (0.2f * hv) : juce::Colours::white.withAlpha (0.08f)); g.drawLine ({ onRing (c2, rr * 0.88f, a), onRing (c2, rr * 1.06f, a) }, rr * 0.05f); }
                            kbody (g, c2, rr, 0.66f); pointer (g, c2, rr, v, 0.0f, 0.5f, rr * 0.07f); } },
                        { "2  dot ring lit to the value", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { drawGlow (g, c2, rr * 1.7f, col, 0.05f + 0.12f * v + 0.12f * hv);
                            for (int i = 0; i <= 16; ++i) { const float a = a0 + (a1 - a0) * (float) i / 16.0f; const bool on = a <= angle (v) + 0.001f; g.setColour (on ? col.brighter (0.2f * hv) : juce::Colours::white.withAlpha (0.1f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.13f, rr * 0.13f).withCentre (onRing (c2, rr, a))); }
                            kbody (g, c2, rr, 0.6f); pointer (g, c2, rr, v, 0.0f, 0.46f, rr * 0.07f); } },
                        { "3  dot ring, only the value dot glows", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) {
                            for (int i = 0; i <= 16; ++i) { const float a = a0 + (a1 - a0) * (float) i / 16.0f; g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.1f, rr * 0.1f).withCentre (onRing (c2, rr, a))); }
                            const auto p = onRing (c2, rr, angle (v)); drawGlow (g, p, rr * (0.6f + 0.3f * hv), col, 0.5f); g.setColour (col.brighter (0.4f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.22f, rr * 0.22f).withCentre (p)); kbody (g, c2, rr, 0.6f); } },
                        { "4  thin arc, a glowing tip, no body", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) {
                            g.setColour (juce::Colours::white.withAlpha (0.08f)); g.strokePath (arcP (c2, rr, a0, a1), strk (rr * 0.06f)); g.setColour (col); g.strokePath (arcP (c2, rr, a0, angle (v)), strk (rr * 0.06f));
                            const auto p = onRing (c2, rr, angle (v)); drawGlow (g, p, rr * (0.55f + 0.3f * hv), col, 0.55f); g.setColour (col.brighter (0.5f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.2f, rr * 0.2f).withCentre (p)); } },
                        { "5  arc fading in towards the value", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { g.setColour (juce::Colours::white.withAlpha (0.07f)); g.strokePath (arcP (c2, rr, a0, a1), strk (rr * 0.08f));
                            for (int i = 0; i < 24; ++i) { const float f0 = (float) i / 24.0f * v, f1 = (float) (i + 1) / 24.0f * v; g.setColour (col.withAlpha (0.1f + 0.9f * (float) (i + 1) / 24.0f).brighter (0.2f * hv)); g.strokePath (arcP (c2, rr, angle (f0), angle (f1) + 0.01f), juce::PathStrokeType (rr * 0.12f)); }
                            kbody (g, c2, rr, 0.62f); pointer (g, c2, rr, v, 0.1f, 0.48f, rr * 0.07f); } },
                        { "6  no ring: a halo that grows with the value", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { drawGlow (g, c2, rr * (1.0f + 0.9f * v), col, 0.12f + 0.35f * v + 0.1f * hv); kbody (g, c2, rr, 0.85f); pointer (g, c2, rr, v, 0.2f, 0.72f, rr * 0.08f); } },
                        { "7  twelve dots, a centre dot as pointer", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) {
                            for (int i = 0; i < 12; ++i) { const float a = a0 + (a1 - a0) * (float) i / 11.0f; g.setColour (a <= angle (v) + 0.001f ? col.brighter (0.2f * hv) : juce::Colours::white.withAlpha (0.1f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.12f, rr * 0.12f).withCentre (onRing (c2, rr, a))); }
                            kbody (g, c2, rr, 0.62f); const auto p = onRing (c2, rr * 0.4f, angle (v)); g.setColour (col.brighter (0.5f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.14f, rr * 0.14f).withCentre (p)); } },
                        { "8  eight rounded segments", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { drawGlow (g, c2, rr * 1.6f, col, 0.05f + 0.1f * v + 0.1f * hv);
                            for (int i = 0; i < 8; ++i) { const float f0 = (float) i / 8.0f, f1 = (float) (i + 1) / 8.0f - 0.035f; g.setColour (f0 < v ? col.brighter (0.2f * hv) : juce::Colours::white.withAlpha (0.09f)); g.strokePath (arcP (c2, rr, angle (f0), angle (f1)), strk (rr * 0.14f)); }
                            kbody (g, c2, rr, 0.6f); pointer (g, c2, rr, v, 0.0f, 0.45f, rr * 0.07f); } },
                        { "9  black body, the value as a dot on the rim", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { kbody (g, c2, rr, 1.0f); g.setColour (juce::Colours::white.withAlpha (0.1f + 0.1f * hv)); g.drawEllipse (juce::Rectangle<float> (rr * 2, rr * 2).withCentre (c2), 1.0f);
                            const auto p = onRing (c2, rr * 0.74f, angle (v)); drawGlow (g, p, rr * 0.5f, col, 0.5f); g.setColour (col.brighter (0.45f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.2f, rr * 0.2f).withCentre (p)); } },
                        { "10  a comet: the arc's tail fades", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) {
                            for (int i = 0; i < 20; ++i) { const float f1 = v - (float) i * 0.02f, f0 = f1 - 0.022f; if (f1 <= 0) break; g.setColour (col.withAlpha (1.0f - (float) i / 20.0f).brighter (0.2f * hv)); g.strokePath (arcP (c2, rr, angle (juce::jmax (0.0f, f0)), angle (f1)), juce::PathStrokeType (rr * (0.14f - 0.005f * (float) i))); }
                            drawGlow (g, onRing (c2, rr, angle (v)), rr * 0.5f, col, 0.5f); kbody (g, c2, rr, 0.6f); } },
                        { "11  dot ring swelling near the value", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) {
                            for (int i = 0; i <= 18; ++i) { const float f = (float) i / 18.0f, a = angle (f), near = juce::jmax (0.0f, 1.0f - std::abs (f - v) * 6.0f); g.setColour (f <= v + 0.001f ? col.withAlpha (0.5f + 0.5f * near).brighter (0.2f * hv) : juce::Colours::white.withAlpha (0.1f));
                                g.fillEllipse (juce::Rectangle<float> (rr * (0.09f + 0.12f * near), rr * (0.09f + 0.12f * near)).withCentre (onRing (c2, rr, a))); }
                            kbody (g, c2, rr, 0.58f); } },
                        { "12  two rings: dim track, inner lit arc", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { g.setColour (juce::Colours::white.withAlpha (0.1f)); g.strokePath (arcP (c2, rr, a0, a1), strk (rr * 0.04f));
                            g.setColour (col.brighter (0.2f * hv)); g.strokePath (arcP (c2, rr * 0.82f, a0, angle (v)), strk (rr * 0.1f)); drawGlow (g, c2, rr * 1.5f, col, 0.06f + 0.1f * v + 0.1f * hv); kbody (g, c2, rr, 0.56f); pointer (g, c2, rr, v, 0.0f, 0.42f, rr * 0.07f); } },
                        { "13  three marks + a pointer dot", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { g.setColour (juce::Colours::white.withAlpha (0.25f)); for (float f : { 0.0f, 0.5f, 1.0f }) g.drawLine ({ onRing (c2, rr * 0.92f, angle (f)), onRing (c2, rr * 1.08f, angle (f)) }, rr * 0.06f);
                            kbody (g, c2, rr, 0.8f); const auto p = onRing (c2, rr * 0.58f, angle (v)); drawGlow (g, p, rr * (0.4f + 0.2f * hv), col, 0.55f); g.setColour (col.brighter (0.45f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.18f, rr * 0.18f).withCentre (p)); } },
                        { "14  a lit disc: brighter as it turns up", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { drawGlow (g, c2, rr * 1.4f, col, 0.1f + 0.3f * v + 0.08f * hv);
                            g.setColour (col.withAlpha (0.12f + 0.4f * v)); g.fillEllipse (juce::Rectangle<float> (rr * 1.7f, rr * 1.7f).withCentre (c2)); kbody (g, c2, rr, 0.7f); pointer (g, c2, rr, v, 0.1f, 0.62f, rr * 0.08f); } },
                        { "15  dashes lit up to the value", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { drawGlow (g, c2, rr * 1.6f, col, 0.05f + 0.1f * v + 0.1f * hv);
                            for (int i = 0; i < 14; ++i) { const float f0 = (float) i / 14.0f, f1 = f0 + 0.04f; g.setColour (f0 < v ? col.brighter (0.2f * hv) : juce::Colours::white.withAlpha (0.08f)); g.strokePath (arcP (c2, rr, angle (f0), angle (f1)), strk (rr * 0.08f)); }
                            kbody (g, c2, rr, 0.62f); pointer (g, c2, rr, v, 0.0f, 0.46f, rr * 0.07f); } },
                        { "16  a soft pie inside a ring", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawEllipse (juce::Rectangle<float> (rr * 2, rr * 2).withCentre (c2), 1.2f);
                            juce::Path pie; pie.addPieSegment (juce::Rectangle<float> (rr * 1.7f, rr * 1.7f).withCentre (c2), a0, angle (v), 0.55f); g.setColour (col.withAlpha (0.55f + 0.25f * hv)); g.fillPath (pie); drawGlow (g, c2, rr * 1.5f, col, 0.08f * v + 0.1f * hv); } },
                        { "17  one dot going round a faint track", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { g.setColour (juce::Colours::white.withAlpha (0.1f)); g.strokePath (arcP (c2, rr, a0, a1), strk (rr * 0.04f));
                            const auto p = onRing (c2, rr, angle (v)); drawGlow (g, p, rr * (0.6f + 0.3f * hv), col, 0.55f); g.setColour (col.brighter (0.5f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.24f, rr * 0.24f).withCentre (p)); } },
                        { "18  ticks that grow longer with the value", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { drawGlow (g, c2, rr * 1.6f, col, 0.05f + 0.1f * v + 0.1f * hv);
                            for (int i = 0; i <= 20; ++i) { const float f = (float) i / 20.0f, a = angle (f); const bool on = f <= v + 0.001f; const float len = on ? 0.12f + 0.16f * f : 0.1f; g.setColour (on ? col.brighter (0.2f * hv) : juce::Colours::white.withAlpha (0.08f)); g.drawLine ({ onRing (c2, rr * 0.9f, a), onRing (c2, rr * (0.9f + len), a) }, rr * 0.05f); }
                            kbody (g, c2, rr, 0.66f); pointer (g, c2, rr, v, 0.0f, 0.48f, rr * 0.07f); } },
                        { "19  dot ring + a lit arc under it", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { g.setColour (col.withAlpha (0.35f)); g.strokePath (arcP (c2, rr * 0.84f, a0, angle (v)), strk (rr * 0.05f));
                            for (int i = 0; i <= 12; ++i) { const float a = a0 + (a1 - a0) * (float) i / 12.0f; g.setColour (a <= angle (v) + 0.001f ? col.brighter (0.25f * hv) : juce::Colours::white.withAlpha (0.1f)); g.fillEllipse (juce::Rectangle<float> (rr * 0.1f, rr * 0.1f).withCentre (onRing (c2, rr, a))); }
                            kbody (g, c2, rr, 0.56f); pointer (g, c2, rr, v, 0.0f, 0.42f, rr * 0.07f); } },
                        { "20  a notch in the body, ring glows", [&] (auto& g, auto c2, float rr, float v, auto col, float hv) { drawGlow (g, c2, rr * 1.5f, col, 0.08f + 0.15f * v + 0.1f * hv);
                            g.setColour (col.withAlpha (0.25f + 0.5f * v)); g.strokePath (arcP (c2, rr * 0.92f, a0, angle (v)), strk (rr * 0.05f)); kbody (g, c2, rr, 0.84f);
                            const auto p = onRing (c2, rr * 0.66f, angle (v)); g.setColour (page()); g.fillEllipse (juce::Rectangle<float> (rr * 0.2f, rr * 0.2f).withCentre (p)); g.setColour (col.brighter (0.4f)); g.drawEllipse (juce::Rectangle<float> (rr * 0.2f, rr * 0.2f).withCentre (p), 1.2f); } },
                    };
                    if (phase == 11)
                    {
                        // knob sheet: each at three values, hovered, and small in a row with its words
                        const int cols = 5, rows = 4, W = 40 + cols * 276 + 24, H = 66 + rows * 250 + 10;
                        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
                        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
                        g.fillAll (page());
                        g.setColour (text()); g.setFont (heading (22.0f)); g.drawText ("Knobs: 20 in the new look (black, halo, thin lines and dots). See the GIF for them turning", 40, 20, W - 60, 30, juce::Justification::left);
                        for (size_t i = 0; i < knobs.size(); ++i)
                        {
                            const int col = (int) i % cols, row = (int) i / cols;
                            auto cell = juce::Rectangle<float> (40.0f + col * 276.0f, 66.0f + row * 250.0f, 256.0f, 234.0f);
                            g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                            const juce::Colour cs[] { A, B, C };
                            for (int j = 0; j < 3; ++j) knobs[i].second (g, { cell.getX() + 50 + j * 78.0f, cell.getY() + 60 }, 24.0f, 0.2f + 0.33f * (float) j, cs[j], 0.0f);
                            knobs[i].second (g, { cell.getCentreX(), cell.getY() + 138 }, 32.0f, 0.75f, A, 1.0f);
                            g.setColour (dim()); g.setFont (mono (10.0f)); g.drawText ("hovered", juce::Rectangle<float> (cell.getX(), cell.getY() + 176, cell.getWidth(), 12).toNearestInt(), juce::Justification::centred);
                            g.setColour (text()); g.setFont (body (12.5f, true)); g.drawFittedText (knobs[i].first, cell.withTop (cell.getBottom() - 40).reduced (10, 4).toNearestInt(), juce::Justification::centred, 2);
                        }
                        save (im, dir.getChildFile ("5 Knobs, 20 new.png"));
                        frames ("knobgif", 210, W - 40, 12 + rows * 172 + 4, [&] (juce::Graphics& g2, double t)
                        {
                            const float hv = (float) (ease ((t - 0.5) / 0.3) * (1.0 - ease ((t - 6.3) / 0.3)));
                            const float v = (float) (0.2 + 0.65 * ease ((t - 1.0) / 1.8) - 0.4 * ease ((t - 3.6) / 1.4));
                            for (size_t i = 0; i < knobs.size(); ++i)
                            {
                                const int col = (int) i % cols, row = (int) i / cols;
                                auto cell = juce::Rectangle<float> (20.0f + col * 276.0f, 12.0f + row * 172.0f, 262.0f, 160.0f);
                                g2.setColour (card()); g2.fillRoundedRectangle (cell, 14.0f);
                                knobs[i].second (g2, cell.getCentre().translated (0, -12), 38.0f * (1.0f + 0.05f * hv), v, i % 3 == 0 ? A : (i % 3 == 1 ? B : C), hv);
                                g2.setColour (text()); g2.setFont (body (12.0f, true)); g2.drawText (knobs[i].first, cell.withTop (cell.getBottom() - 28).toNearestInt(), juce::Justification::centred);
                            }
                        });
                    }

                    // ================= logos: 50 (1-25 abstract), none like the Stitch tab icon =================
                    using LogoFn = std::function<void (juce::Graphics&, juce::Rectangle<float>)>;
                    auto ab = [&] (float t2) { return A.interpolatedWith (B, t2); };
                    auto disc = [&] (juce::Graphics& g, juce::Point<float> p, float d, juce::Colour c) { g.setColour (c); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p)); };
                    std::vector<std::pair<juce::String, LogoFn>> logos {
                        // abstract
                        { "1  two circles, the overlap lit", [&] (auto& g, auto r) { const float d = r.getWidth() * 0.56f; const auto p1 = r.getCentre().translated (-d * 0.24f, 0), p2 = r.getCentre().translated (d * 0.24f, 0);
                            disc (g, p1, d, A.withAlpha (0.85f)); disc (g, p2, d, B.withAlpha (0.85f)); juce::Path lens; lens.addEllipse (juce::Rectangle<float> (d, d).withCentre (p1)); g.saveState(); g.reduceClipRegion (lens); disc (g, p2, d, C.brighter (0.3f)); g.restoreState(); } },
                        { "2  two arcs locking together", [&] (auto& g, auto r) { const float rr = r.getWidth() * 0.26f; const auto c2 = r.getCentre();
                            juce::Path a; a.addCentredArc (c2.x - rr * 0.45f, c2.y, rr, rr, 0.0f, PI * 0.15f, PI * 1.85f, true); g.setColour (A); g.strokePath (a, strk (r.getWidth() * 0.09f));
                            juce::Path b2; b2.addCentredArc (c2.x + rr * 0.45f, c2.y, rr, rr, 0.0f, PI * 1.15f, PI * 2.85f, true); g.setColour (B); g.strokePath (b2, strk (r.getWidth() * 0.09f)); } },
                        { "3  two half discs, offset", [&] (auto& g, auto r) { const float d = r.getWidth() * 0.62f; juce::Path t2; t2.addPieSegment (juce::Rectangle<float> (d, d).withCentre (r.getCentre().translated (-r.getWidth() * 0.05f, -r.getHeight() * 0.04f)), -PI * 0.5f, PI * 0.5f, 0.0f);
                            juce::Path b2; b2.addPieSegment (juce::Rectangle<float> (d, d).withCentre (r.getCentre().translated (r.getWidth() * 0.05f, r.getHeight() * 0.04f)), PI * 0.5f, PI * 1.5f, 0.0f); g.setColour (A); g.fillPath (t2); g.setColour (B); g.fillPath (b2); } },
                        { "4  a ring, half and half", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); const float rr = r.getWidth() * 0.3f; juce::Path a; a.addCentredArc (c2.x, c2.y, rr, rr, 0.0f, 0.0f, PI, true); juce::Path b2; b2.addCentredArc (c2.x, c2.y, rr, rr, 0.0f, PI, PI2, true);
                            g.setColour (A); g.strokePath (a, strk (r.getWidth() * 0.12f)); g.setColour (B); g.strokePath (b2, strk (r.getWidth() * 0.12f)); } },
                        { "5  a broken ring, two colours", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); const float rr = r.getWidth() * 0.3f; juce::Path a; a.addCentredArc (c2.x, c2.y, rr, rr, 0.0f, 0.25f, PI - 0.25f, true); juce::Path b2; b2.addCentredArc (c2.x, c2.y, rr, rr, 0.0f, PI + 0.25f, PI2 - 0.25f, true);
                            g.setColour (A); g.strokePath (a, strk (r.getWidth() * 0.1f)); g.setColour (B); g.strokePath (b2, strk (r.getWidth() * 0.1f)); } },
                        { "6  two dots and a bridge", [&] (auto& g, auto r) { const float d = r.getWidth() * 0.26f; const auto p1 = r.getCentre().translated (-r.getWidth() * 0.22f, r.getHeight() * 0.08f), p2 = r.getCentre().translated (r.getWidth() * 0.22f, -r.getHeight() * 0.08f);
                            juce::Path br2; br2.startNewSubPath (p1); br2.quadraticTo (r.getCentreX(), r.getY() + r.getHeight() * 0.1f, p2.x, p2.y); juce::ColourGradient gr (A, p1.x, 0, B, p2.x, 0, false); g.setGradientFill (gr); g.strokePath (br2, strk (r.getWidth() * 0.05f)); disc (g, p1, d, A); disc (g, p2, d, B); } },
                        { "7  infinity loop, two colours", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); const float w2 = r.getWidth() * 0.34f, h2 = r.getHeight() * 0.2f; juce::Path p;
                            for (int i = 0; i <= 120; ++i) { const float u = (float) i / 120.0f * PI2; const juce::Point<float> pt (c2.x + w2 * std::sin (u), c2.y + h2 * std::sin (u) * std::cos (u) * 2.0f); if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt); }
                            juce::ColourGradient gr (A, c2.x - w2, 0, B, c2.x + w2, 0, false); g.setGradientFill (gr); g.strokePath (p, strk (r.getWidth() * 0.08f)); } },
                        { "8  two semicircles making an S", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); const float rr = r.getWidth() * 0.16f; juce::Path a; a.addCentredArc (c2.x, c2.y - rr, rr, rr, 0.0f, PI * 0.25f, PI * 1.5f, true);
                            juce::Path b2; b2.addCentredArc (c2.x, c2.y + rr, rr, rr, 0.0f, PI * 1.25f, PI * 2.5f, true); g.setColour (A); g.strokePath (a, strk (r.getWidth() * 0.1f)); g.setColour (B); g.strokePath (b2, strk (r.getWidth() * 0.1f)); } },
                        { "9  dot grid, two colours meeting", [&] (auto& g, auto r) { const auto b = r.reduced (r.getWidth() * 0.2f); for (int i = 0; i < 16; ++i) { const int x = i % 4, y = i / 4; const float t2 = (float) (x + (3 - y)) / 6.0f;
                            disc (g, { b.getX() + b.getWidth() * ((float) x + 0.5f) / 4.0f, b.getY() + b.getHeight() * ((float) y + 0.5f) / 4.0f }, b.getWidth() * 0.15f, ab (t2)); } } },
                        { "10  a hexagon split", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); const float rr = r.getWidth() * 0.34f; juce::Path h1, h2;
                            for (int i = 0; i <= 3; ++i) { const float a = PI / 6.0f + (float) i * PI / 3.0f; const juce::Point<float> p (c2.x + std::cos (a) * rr, c2.y + std::sin (a) * rr); if (i == 0) h1.startNewSubPath (p); else h1.lineTo (p); } h1.closeSubPath();
                            for (int i = 3; i <= 6; ++i) { const float a = PI / 6.0f + (float) i * PI / 3.0f; const juce::Point<float> p (c2.x + std::cos (a) * rr, c2.y + std::sin (a) * rr); if (i == 3) h2.startNewSubPath (p); else h2.lineTo (p); } h2.closeSubPath();
                            g.setColour (B); g.fillPath (h1); g.setColour (A); g.fillPath (h2); } },
                        { "11  two leaves", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); auto leaf = [&] (float ang, juce::Colour col) { juce::Path l; l.startNewSubPath (c2); l.quadraticTo (c2.x + r.getWidth() * 0.34f, c2.y - r.getWidth() * 0.1f, c2.x + r.getWidth() * 0.38f, c2.y - r.getWidth() * 0.34f); l.quadraticTo (c2.x + r.getWidth() * 0.06f, c2.y - r.getWidth() * 0.3f, c2.x, c2.y); l.applyTransform (juce::AffineTransform::rotation (ang, c2.x, c2.y)); g.setColour (col); g.fillPath (l); };
                            leaf (0.0f, B); leaf (PI, A); } },
                        { "12  a spiral, red into blue", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); juce::Path p; for (int i = 0; i <= 120; ++i) { const float u = (float) i / 120.0f, a = u * PI2 * 1.6f, rr = r.getWidth() * (0.04f + 0.3f * u); const juce::Point<float> pt (c2.x + std::cos (a) * rr, c2.y + std::sin (a) * rr); if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt); }
                            juce::ColourGradient gr (A, c2.x, c2.y, B, c2.x + r.getWidth() * 0.34f, c2.y, true); g.setGradientFill (gr); g.strokePath (p, strk (r.getWidth() * 0.07f)); } },
                        { "13  a prism: one in, two out", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); juce::Path tri; tri.addTriangle (c2.x, c2.y - r.getWidth() * 0.22f, c2.x - r.getWidth() * 0.2f, c2.y + r.getWidth() * 0.14f, c2.x + r.getWidth() * 0.2f, c2.y + r.getWidth() * 0.14f);
                            g.setColour (text().withAlpha (0.8f)); g.strokePath (tri, strk (r.getWidth() * 0.04f)); g.setColour (A); g.drawLine (c2.x + r.getWidth() * 0.08f, c2.y, r.getRight() - r.getWidth() * 0.06f, c2.y - r.getWidth() * 0.12f, r.getWidth() * 0.05f); g.setColour (B); g.drawLine (c2.x + r.getWidth() * 0.08f, c2.y, r.getRight() - r.getWidth() * 0.06f, c2.y + r.getWidth() * 0.06f, r.getWidth() * 0.05f);
                            g.setColour (C); g.drawLine (r.getX() + r.getWidth() * 0.06f, c2.y + r.getWidth() * 0.02f, c2.x - r.getWidth() * 0.08f, c2.y, r.getWidth() * 0.05f); } },
                        { "14  two bars crossing", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); const float l = r.getWidth() * 0.32f; g.setColour (A); g.drawLine (c2.x - l, c2.y - l, c2.x + l, c2.y + l, r.getWidth() * 0.12f); g.setColour (B); g.drawLine (c2.x - l, c2.y + l, c2.x + l, c2.y - l, r.getWidth() * 0.12f);
                            disc (g, c2, r.getWidth() * 0.1f, C.brighter (0.3f)); } },
                        { "15  chain links", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); const auto l1 = juce::Rectangle<float> (r.getWidth() * 0.44f, r.getWidth() * 0.26f).withCentre (c2.translated (-r.getWidth() * 0.13f, 0));
                            g.setColour (A); g.drawRoundedRectangle (l1, l1.getHeight() * 0.5f, r.getWidth() * 0.06f); g.setColour (B); g.drawRoundedRectangle (l1.translated (r.getWidth() * 0.26f, 0), l1.getHeight() * 0.5f, r.getWidth() * 0.06f); } },
                        { "16  two quarter circles", [&] (auto& g, auto r) { const auto b = r.reduced (r.getWidth() * 0.2f); juce::Path q1; q1.addPieSegment (b.translated (-b.getWidth() * 0.5f, -b.getHeight() * 0.5f).withSizeKeepingCentre (b.getWidth() * 2.0f, b.getHeight() * 2.0f), PI * 0.5f, PI, 0.0f);
                            juce::Path q2; q2.addPieSegment (b.translated (b.getWidth() * 0.5f, b.getHeight() * 0.5f).withSizeKeepingCentre (b.getWidth() * 2.0f, b.getHeight() * 2.0f), PI * 1.5f, PI2, 0.0f);
                            g.saveState(); g.reduceClipRegion (b.toNearestInt()); g.setColour (A); g.fillPath (q1); g.setColour (B); g.fillPath (q2); g.restoreState(); } },
                        { "17  a circle with a seam of light", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); const float d = r.getWidth() * 0.64f; g.saveState(); juce::Path cl; cl.addEllipse (juce::Rectangle<float> (d, d).withCentre (c2)); g.reduceClipRegion (cl);
                            g.setColour (A); g.fillRect (juce::Rectangle<float> (d, d).withCentre (c2).withRight (c2.x)); g.setColour (B); g.fillRect (juce::Rectangle<float> (d, d).withCentre (c2).withLeft (c2.x)); g.restoreState();
                            drawGlow (g, c2, d * 0.5f, juce::Colours::white, 0.3f); g.setColour (juce::Colours::white.withAlpha (0.9f)); g.drawLine (c2.x, c2.y - d * 0.5f, c2.x, c2.y + d * 0.5f, 1.6f); } },
                        { "18  a diamond split", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); const float s = r.getWidth() * 0.32f; juce::Path l, rp; l.addTriangle (c2.x, c2.y - s, c2.x - s, c2.y, c2.x, c2.y + s); rp.addTriangle (c2.x, c2.y - s, c2.x + s, c2.y, c2.x, c2.y + s);
                            g.setColour (A); g.fillPath (l); g.setColour (B); g.fillPath (rp); } },
                        { "19  an orb with a slit", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); const float d = r.getWidth() * 0.62f; juce::ColourGradient gr (A, c2.x - d * 0.5f, c2.y - d * 0.5f, B, c2.x + d * 0.5f, c2.y + d * 0.5f, false); g.setGradientFill (gr); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (c2));
                            g.setColour (page()); g.drawLine (c2.x - d * 0.36f, c2.y + d * 0.1f, c2.x + d * 0.36f, c2.y - d * 0.1f, r.getWidth() * 0.05f); } },
                        { "20  concentric rings, two colours", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); g.setColour (A); g.drawEllipse (juce::Rectangle<float> (r.getWidth() * 0.64f, r.getWidth() * 0.64f).withCentre (c2), r.getWidth() * 0.07f);
                            g.setColour (B); g.drawEllipse (juce::Rectangle<float> (r.getWidth() * 0.36f, r.getWidth() * 0.36f).withCentre (c2), r.getWidth() * 0.07f); disc (g, c2, r.getWidth() * 0.1f, C.brighter (0.3f)); } },
                        { "21  a capsule, two halves", [&] (auto& g, auto r) { const auto b = juce::Rectangle<float> (r.getWidth() * 0.7f, r.getWidth() * 0.3f).withCentre (r.getCentre()); juce::Path cap; cap.addRoundedRectangle (b, b.getHeight() * 0.5f); g.saveState(); g.reduceClipRegion (cap);
                            g.setColour (A); g.fillRect (b.withRight (b.getCentreX())); g.setColour (B); g.fillRect (b.withLeft (b.getCentreX())); g.restoreState(); g.setColour (page()); g.drawLine (b.getCentreX(), b.getY(), b.getCentreX(), b.getBottom(), 2.0f); } },
                        { "22  two triangles meeting tip to tip", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); const float s = r.getWidth() * 0.3f; juce::Path t1, t2; t1.addTriangle (c2.x - s * 1.1f, c2.y - s * 0.8f, c2.x - s * 1.1f, c2.y + s * 0.8f, c2.x - 1, c2.y); t2.addTriangle (c2.x + s * 1.1f, c2.y - s * 0.8f, c2.x + s * 1.1f, c2.y + s * 0.8f, c2.x + 1, c2.y);
                            g.setColour (A); g.fillPath (t1); g.setColour (B); g.fillPath (t2); drawGlow (g, c2, s * 0.6f, C, 0.5f); } },
                        { "23  overlapping rounded squares", [&] (auto& g, auto r) { const auto b = juce::Rectangle<float> (r.getWidth() * 0.44f, r.getWidth() * 0.44f); g.setColour (A.withAlpha (0.85f)); g.fillRoundedRectangle (b.withCentre (r.getCentre().translated (-r.getWidth() * 0.1f, -r.getWidth() * 0.1f)), b.getWidth() * 0.26f);
                            g.setColour (B.withAlpha (0.85f)); g.fillRoundedRectangle (b.withCentre (r.getCentre().translated (r.getWidth() * 0.1f, r.getWidth() * 0.1f)), b.getWidth() * 0.26f); } },
                        { "24  a knot (two loops)", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); g.setColour (A); g.drawEllipse (juce::Rectangle<float> (r.getWidth() * 0.4f, r.getWidth() * 0.56f).withCentre (c2.translated (-r.getWidth() * 0.1f, 0)), r.getWidth() * 0.06f);
                            g.setColour (B); g.drawEllipse (juce::Rectangle<float> (r.getWidth() * 0.4f, r.getWidth() * 0.56f).withCentre (c2.translated (r.getWidth() * 0.1f, 0)), r.getWidth() * 0.06f); } },
                        { "25  a glowing point between two arcs", [&] (auto& g, auto r) { const auto c2 = r.getCentre(); const float rr = r.getWidth() * 0.32f; juce::Path a; a.addCentredArc (c2.x, c2.y, rr, rr, 0.0f, -PI * 0.85f, -PI * 0.15f, true); juce::Path b2; b2.addCentredArc (c2.x, c2.y, rr, rr, 0.0f, PI * 0.15f, PI * 0.85f, true);
                            g.setColour (A); g.strokePath (a, strk (r.getWidth() * 0.07f)); g.setColour (B); g.strokePath (b2, strk (r.getWidth() * 0.07f)); drawGlow (g, c2, rr * 0.7f, C, 0.55f); disc (g, c2, r.getWidth() * 0.12f, C.brighter (0.4f)); } },
                    };
                    // letter marks and wordmarks (26-50)
                    struct Lm { const char* name; int kind; };
                    const Lm lms[] { { "26  SS, interlocked", 0 }, { "27  S in two colours (top / bottom)", 1 }, { "28  S with a seam of light", 2 }, { "29  ss lowercase, offset", 3 }, { "30  S inside a ring", 4 },
                                     { "31  S on a split disc", 5 }, { "32  S made of dashes", 6 }, { "33  SS stacked", 7 }, { "34  S squared", 8 }, { "35  [S]", 9 },
                                     { "36  Sound Stitch, the dot of light", 10 }, { "37  SOUND STITCH, spaced, two colours", 11 }, { "38  sound/stitch", 12 }, { "39  Sound Stitch over a thin line", 13 }, { "40  S S with a dot between", 14 },
                                     { "41  S in a rounded square", 15 }, { "42  S gradient", 16 }, { "43  S with a glow behind", 17 }, { "44  outlined S", 18 }, { "45  SS mirrored", 19 },
                                     { "46  sS", 20 }, { "47  S + a ring", 21 }, { "48  S on a capsule", 22 }, { "49  ss in a circle", 23 }, { "50  S. (period glowing)", 24 } };
                    for (const auto& lm : lms)
                    {
                        const int kd = lm.kind;
                        logos.push_back ({ lm.name, [&, kd] (juce::Graphics& g, juce::Rectangle<float> r) {
                            const auto c2 = r.getCentre(); const float s = r.getWidth();
                            auto letter = [&] (const juce::String& txt, juce::Rectangle<float> b, juce::Colour col, float size, bool bold = true) { g.setColour (col); g.setFont (bold ? heading (size) : body (size, true)); g.drawText (txt, b.toNearestInt(), juce::Justification::centred); };
                            auto clipHalf = [&] (bool top, std::function<void()> fn) { g.saveState(); g.reduceClipRegion ((top ? r.withBottom (c2.y) : r.withTop (c2.y)).toNearestInt()); fn(); g.restoreState(); };
                            switch (kd)
                            {
                                case 0: letter ("S", r.translated (-s * 0.1f, -s * 0.03f), A, s * 0.66f); letter ("S", r.translated (s * 0.1f, s * 0.03f), B.withAlpha (0.9f), s * 0.66f); break;
                                case 1: clipHalf (true, [&] { letter ("S", r, A, s * 0.8f); }); clipHalf (false, [&] { letter ("S", r, B, s * 0.8f); }); break;
                                case 2: letter ("S", r, text(), s * 0.8f); drawGlow (g, c2, s * 0.3f, C, 0.5f); g.setColour (C.brighter (0.5f)); g.drawLine (r.getX() + s * 0.2f, c2.y + s * 0.02f, r.getRight() - s * 0.2f, c2.y - s * 0.02f, 1.8f); break;
                                case 3: letter ("s", r.translated (-s * 0.1f, -s * 0.06f), A, s * 0.62f, false); letter ("s", r.translated (s * 0.12f, s * 0.08f), B, s * 0.62f, false); break;
                                case 4: g.setColour (ab (0.5f)); g.drawEllipse (r.reduced (s * 0.12f), s * 0.05f); letter ("S", r, text(), s * 0.5f); break;
                                case 5: { const float d = s * 0.72f; g.saveState(); juce::Path cl; cl.addEllipse (juce::Rectangle<float> (d, d).withCentre (c2)); g.reduceClipRegion (cl); g.setColour (A); g.fillRect (r.withRight (c2.x)); g.setColour (B); g.fillRect (r.withLeft (c2.x)); g.restoreState(); letter ("S", r, page(), s * 0.54f); } break;
                                case 6: { juce::GlyphArrangement ga; ga.addFittedText (heading (s * 0.8f), "S", r.getX(), r.getY(), r.getWidth(), r.getHeight(), juce::Justification::centred, 1); juce::Path p; ga.createPath (p);
                                          juce::Path d2; const float dash[] { 4.0f, 3.0f }; juce::PathStrokeType (1.8f).createDashedStroke (d2, p, dash, 2); juce::ColourGradient gr (A, r.getX(), r.getY(), B, r.getRight(), r.getBottom(), false); g.setGradientFill (gr); g.fillPath (d2); } break;
                                case 7: letter ("S", r.translated (0, -s * 0.16f), A, s * 0.46f); letter ("S", r.translated (0, s * 0.18f), B, s * 0.46f); break;
                                case 8: letter ("S", r.translated (-s * 0.08f, 0), text(), s * 0.72f); letter ("2", juce::Rectangle<float> (s * 0.3f, s * 0.3f).withCentre ({ r.getRight() - s * 0.22f, r.getY() + s * 0.26f }), C.brighter (0.3f), s * 0.3f); break;
                                case 9: letter ("[", r.translated (-s * 0.28f, 0), A, s * 0.66f, false); letter ("]", r.translated (s * 0.28f, 0), B, s * 0.66f, false); letter ("S", r, text(), s * 0.56f); break;
                                case 10: { letter ("Sound Stitch", r.withSizeKeepingCentre (s * 1.4f, s * 0.4f), text(), s * 0.2f, false); drawGlow (g, { c2.x + s * 0.02f, c2.y - s * 0.16f }, s * 0.1f, C, 0.6f); disc (g, { c2.x + s * 0.02f, c2.y - s * 0.16f }, s * 0.06f, C.brighter (0.4f)); } break;
                                case 11: { g.setFont (heading (s * 0.16f)); g.setColour (A); g.drawText ("S O U N D", r.withSizeKeepingCentre (s * 1.4f, s * 0.2f).translated (0, -s * 0.1f).toNearestInt(), juce::Justification::centred); g.setColour (B); g.drawText ("S T I T C H", r.withSizeKeepingCentre (s * 1.4f, s * 0.2f).translated (0, s * 0.12f).toNearestInt(), juce::Justification::centred); } break;
                                case 12: { g.setFont (body (s * 0.2f, true)); const float gap = s * 0.06f;
                                           g.setColour (A); g.drawText ("sound", juce::Rectangle<float> (c2.x - gap - s * 0.8f, c2.y - s * 0.15f, s * 0.8f, s * 0.3f).toNearestInt(), juce::Justification::centredRight);
                                           g.setColour (dim()); g.drawText ("/", juce::Rectangle<float> (c2.x - gap, c2.y - s * 0.15f, gap * 2.0f, s * 0.3f).toNearestInt(), juce::Justification::centred);
                                           g.setColour (B); g.drawText ("stitch", juce::Rectangle<float> (c2.x + gap, c2.y - s * 0.15f, s * 0.8f, s * 0.3f).toNearestInt(), juce::Justification::centredLeft); } break;
                                case 13: { letter ("Sound Stitch", r.withSizeKeepingCentre (s * 1.4f, s * 0.36f).translated (0, -s * 0.06f), text(), s * 0.2f, false); juce::ColourGradient gr (A, r.getX(), 0, B, r.getRight(), 0, false); g.setGradientFill (gr); g.fillRect (juce::Rectangle<float> (s * 1.0f, 2.0f).withCentre ({ c2.x, c2.y + s * 0.14f })); } break;
                                case 14: letter ("S", r.translated (-s * 0.18f, 0), A, s * 0.6f); letter ("S", r.translated (s * 0.18f, 0), B, s * 0.6f); drawGlow (g, c2, s * 0.12f, C, 0.6f); disc (g, c2, s * 0.08f, C.brighter (0.4f)); break;
                                case 15: { g.setColour (field()); g.fillRoundedRectangle (r.reduced (s * 0.14f), s * 0.18f); g.setColour (ab (0.5f).withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (s * 0.14f), s * 0.18f, 1.4f); letter ("S", r, text(), s * 0.5f); } break;
                                case 16: { juce::GlyphArrangement ga; ga.addFittedText (heading (s * 0.82f), "S", r.getX(), r.getY(), r.getWidth(), r.getHeight(), juce::Justification::centred, 1); juce::Path p; ga.createPath (p);
                                           juce::ColourGradient gr (A, r.getX(), r.getY(), B, r.getRight(), r.getBottom(), false); g.setGradientFill (gr); g.fillPath (p); } break;
                                case 17: drawGlow (g, c2, s * 0.42f, C, 0.45f); letter ("S", r, text(), s * 0.74f); break;
                                case 18: { juce::GlyphArrangement ga; ga.addFittedText (heading (s * 0.82f), "S", r.getX(), r.getY(), r.getWidth(), r.getHeight(), juce::Justification::centred, 1); juce::Path p; ga.createPath (p);
                                           juce::ColourGradient gr (A, r.getX(), r.getY(), B, r.getRight(), r.getBottom(), false); g.setGradientFill (gr); g.strokePath (p, juce::PathStrokeType (1.6f)); } break;
                                case 19: { letter ("S", r.translated (-s * 0.14f, 0), A, s * 0.6f); g.saveState(); g.addTransform (juce::AffineTransform::scale (-1.0f, 1.0f, c2.x + s * 0.14f, c2.y)); letter ("S", r.translated (s * 0.14f, 0), B, s * 0.6f); g.restoreState(); } break;
                                case 20: letter ("s", r.translated (-s * 0.14f, s * 0.06f), A, s * 0.5f, false); letter ("S", r.translated (s * 0.12f, 0), B, s * 0.68f); break;
                                case 21: { letter ("S", r.translated (-s * 0.1f, 0), A, s * 0.66f); g.setColour (B); g.drawEllipse (juce::Rectangle<float> (s * 0.3f, s * 0.3f).withCentre ({ c2.x + s * 0.22f, c2.y + s * 0.1f }), s * 0.06f); } break;
                                case 22: { const auto b = juce::Rectangle<float> (s * 0.42f, s * 0.7f).withCentre (c2); juce::ColourGradient gr (A, 0, b.getY(), B, 0, b.getBottom(), false); g.setGradientFill (gr); g.fillRoundedRectangle (b, b.getWidth() * 0.5f); letter ("S", r, page(), s * 0.48f); } break;
                                case 23: { g.setColour (ab (0.5f).withAlpha (0.8f)); g.drawEllipse (r.reduced (s * 0.12f), 1.6f); letter ("s", r.translated (-s * 0.09f, -s * 0.02f), A, s * 0.46f, false); letter ("s", r.translated (s * 0.09f, s * 0.04f), B, s * 0.46f, false); } break;
                                default: { letter ("S", r.translated (-s * 0.06f, 0), text(), s * 0.74f); const auto p = juce::Point<float> (c2.x + s * 0.26f, c2.y + s * 0.24f); drawGlow (g, p, s * 0.18f, C, 0.6f); disc (g, p, s * 0.1f, C.brighter (0.4f)); } break;
                            }
                        } });
                    }
                    if (phase == 11)
                    {
                        const int cols = 10, rows = 5, W = 40 + cols * 138 + 24, H = 66 + rows * 168 + 10;
                        juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
                        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
                        g.fillAll (page());
                        g.setColour (text()); g.setFont (heading (22.0f)); g.drawText ("Sound Stitch logos: 1-25 abstract, 26-50 letter marks and wordmarks (each: the mark, then with the name)", 40, 20, W - 60, 30, juce::Justification::left);
                        for (size_t i = 0; i < logos.size(); ++i)
                        {
                            const int col = (int) i % cols, row = (int) i / cols;
                            auto cell = juce::Rectangle<float> (40.0f + col * 138.0f, 66.0f + row * 168.0f, 128.0f, 158.0f);
                            g.setColour (card()); g.fillRoundedRectangle (cell, 12.0f);
                            logos[i].second (g, juce::Rectangle<float> (64, 64).withCentre ({ cell.getCentreX(), cell.getY() + 46 }));
                            // small, as it sits in the top bar with the name
                            logos[i].second (g, juce::Rectangle<float> (22, 22).withCentre ({ cell.getX() + 18, cell.getY() + 100 }));
                            g.setColour (text()); g.setFont (body (11.5f, true)); g.drawText ("Sound Stitch", (int) cell.getX() + 32, (int) cell.getY() + 92, 90, 16, juce::Justification::centredLeft);
                            g.setColour (dim()); g.setFont (body (10.0f)); g.drawFittedText (logos[i].first, cell.withTop (cell.getBottom() - 42).reduced (6, 2).toNearestInt(), juce::Justification::centred, 2);
                        }
                        save (im, dir.getChildFile ("6 Logos, 50.png"));
                    }
                    // ================= the two final mockups =================
                    menuCfg = { true, 52.0f, 0.82f, false, adv3[19].second };
                    menuCfg.night = true; menuCfg.swapTop = true; menuCfg.newExport = true; menuCfg.swapFont = 14.0f;
                    menuCfg.swapIcon = swapIcon; menuCfg.dawIcon = dragIcons[0].second; menuCfg.saveIcon = exportIcons[1].second; menuCfg.saveWord = "Export sound";
                    menuCfg.newCombined = true;
                    if (phase == 13)
                    {
                        menuCfg.knobsInExport = true; menuCfg.advFirst = true; menuCfg.headerReorder = true; menuCfg.bottomOrder2 = true; menuCfg.advMid = true; menuCfg.nameRight = true;
                        menuCfg.advIcon = adv3[19].second;
                        makeMenu (false, "1 Layout from your drawing.png");
                        return 0;
                    }
                    menuCfg.knobsInExport = true;  makeMenu (false, "1 Final, knobs moved to the bottom bar.png");
                    menuCfg.knobsInExport = false; makeMenu (false, "2 Final, knobs where they were.png");
                    return 0;
                }
                // ---------- the whole plug-in in the black theme ----------
                menuCfg = { true, 52.0f, 0.82f, false, adv3[0].second };
                menuCfg.night = true; menuCfg.swapTop = true; menuCfg.newExport = true;
                menuCfg.swapIcon = swapIcon; menuCfg.dawIcon = daw[3].second; menuCfg.saveIcon = saveSnd[0].second;
                makeMenu (false, "1 Black theme, no outlines, new export bar.png");
                return 0;
            }
            if (phase == 9)
            {
                // ---------- Advanced, round 2: cells and dots, abstract, breathing (not so tech) ----------
                auto br = [] (double t, float ph, double period = 2.4) { return t <= 0 ? -1.0f : 0.5f + 0.5f * (float) std::sin (t * juce::MathConstants<double>::twoPi / period - ph); };
                auto dot = [&] (juce::Graphics& g, juce::Point<float> p, float d, float lv, juce::Colour c, bool square = false)
                {
                    if (lv > 0.45f) drawGlow (g, p, d * 2.2f, C, 0.4f * (lv - 0.3f));
                    g.setColour (c.withAlpha (0.22f).interpolatedWith (C.brighter (0.5f), lv));
                    if (square) g.fillRoundedRectangle (juce::Rectangle<float> (d, d).withCentre (p), d * 0.28f); else g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p));
                };
                auto grid = [&] (juce::Rectangle<float> b, int cols, int rows, int i) { return juce::Point<float> (b.getX() + b.getWidth() * ((float) (i % cols) + 0.5f) / (float) cols, b.getY() + b.getHeight() * ((float) (i / cols) + 0.5f) / (float) rows); };
                auto rest = [] (float lv, bool on) { return lv < 0 ? (on ? 0.9f : 0.2f) : lv; };
                std::vector<std::pair<juce::String, IconFn>> adv2 {
                    { "1  eight cells, lighting in turn (slow)", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.12f, r.getHeight() * 0.3f);
                        for (int i = 0; i < 8; ++i) { const float lv = t > 0 ? ((((int) (t * 1.6) * 5 + i * 3) % 8) < 3 ? 1.0f : 0.18f) : ((i == 1 || i == 6) ? 0.9f : 0.18f); dot (g, grid (b, 4, 2, i), b.getWidth() * 0.18f, lv, c, true); } } },
                    { "2  eight cells, a slow wave through them", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.12f, r.getHeight() * 0.3f);
                        for (int i = 0; i < 8; ++i) dot (g, grid (b, 4, 2, i), b.getWidth() * 0.18f, rest (br (t, (float) (i % 4) * 0.9f + (float) (i / 4) * 0.4f), i == 0 || i == 5), c, true); } },
                    { "3  3 x 3 dots, breathing out from the middle", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.2f);
                        for (int i = 0; i < 9; ++i) { const float d = std::abs ((float) (i % 3) - 1.0f) + std::abs ((float) (i / 3) - 1.0f); dot (g, grid (b, 3, 3, i), b.getWidth() * 0.17f, rest (br (t, d * 1.1f), i == 4), c); } } },
                    { "4  4 x 4 tiny dots, twinkling", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.18f);
                        for (int i = 0; i < 16; ++i) dot (g, grid (b, 4, 4, i), b.getWidth() * 0.1f, rest (t > 0 ? juce::jmax (0.15f, br (t * 1.3, (float) ((i * 7) % 11) * 0.6f) * 2.0f - 1.0f) : -1.0f, i == 5 || i == 10 || i == 15), c); } },
                    { "5  2 x 2 squares, one lit at a time", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.22f); const int order[] { 0, 1, 3, 2 };
                        for (int i = 0; i < 4; ++i) { const float pos = t > 0 ? (float) std::fmod (t / 0.8, 4.0) : 0.0f; float d = pos - (float) order[i]; if (d < 0) d += 4.0f;
                            dot (g, grid (b, 2, 2, i), b.getWidth() * 0.38f, t > 0 ? juce::jmax (0.18f, 1.0f - d * 0.6f) : (i == 0 ? 0.9f : 0.2f), c, true); } } },
                    { "6  ring of dots, a light going round", [&] (auto& g, auto r, auto c, double t) { const auto cc = r.getCentre(); const float R = r.getWidth() * 0.3f;
                        for (int i = 0; i < 8; ++i) { const float a = (float) i / 8.0f * PI2; float d = (t > 0 ? (float) std::fmod (t / 0.4, 8.0) : 0.0f) - (float) i; if (d < 0) d += 8.0f;
                            dot (g, { cc.x + std::sin (a) * R, cc.y - std::cos (a) * R }, r.getWidth() * 0.1f, juce::jmax (0.18f, 1.0f - d * 0.3f), c); } } },
                    { "7  a staircase lighting up", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.18f);
                        for (int i = 0; i < 4; ++i) for (int j = 0; j <= i; ++j) { const auto p = juce::Point<float> (b.getX() + b.getWidth() * ((float) i + 0.5f) / 4.0f, b.getBottom() - b.getHeight() * ((float) j + 0.5f) / 4.0f);
                            dot (g, p, b.getWidth() * 0.16f, rest (br (t, (float) i * 0.8f + (float) j * 0.3f), i == 3), c, true); } } },
                    { "8  a plus of five, the middle breathing", [&] (auto& g, auto r, auto c, double t) { const auto cc = r.getCentre(); const float s = r.getWidth() * 0.22f;
                        const juce::Point<float> ps[] { cc, cc.translated (-s, 0), cc.translated (s, 0), cc.translated (0, -s), cc.translated (0, s) };
                        for (int i = 0; i < 5; ++i) dot (g, ps[i], r.getWidth() * (i == 0 ? 0.2f : 0.12f), rest (br (t, i == 0 ? 0.0f : 1.4f), i == 0), c); } },
                    { "9  three rows, levels twinkling", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.16f, r.getHeight() * 0.24f); const int len[] { 5, 3, 4 };
                        for (int row = 0; row < 3; ++row) for (int i = 0; i < len[row]; ++i) dot (g, { b.getX() + b.getWidth() * ((float) i + 0.5f) / 5.0f, b.getY() + b.getHeight() * ((float) row + 0.5f) / 3.0f }, b.getWidth() * 0.11f, rest (br (t * 1.2, (float) (i + row * 2) * 0.7f), i == len[row] - 1), c); } },
                    { "10  seven in a hexagon", [&] (auto& g, auto r, auto c, double t) { const auto cc = r.getCentre(); const float R = r.getWidth() * 0.27f;
                        dot (g, cc, r.getWidth() * 0.14f, rest (br (t, 0.0f), true), c);
                        for (int i = 0; i < 6; ++i) { const float a = (float) i / 6.0f * PI2; dot (g, { cc.x + std::sin (a) * R, cc.y - std::cos (a) * R }, r.getWidth() * 0.12f, rest (br (t, 1.0f + (float) i * 0.5f), false), c); } } },
                    { "11  a little constellation", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.16f);
                        const juce::Point<float> ps[] { { b.getX() + b.getWidth() * 0.1f, b.getY() + b.getHeight() * 0.7f }, { b.getX() + b.getWidth() * 0.35f, b.getY() + b.getHeight() * 0.4f }, { b.getX() + b.getWidth() * 0.6f, b.getY() + b.getHeight() * 0.55f }, { b.getX() + b.getWidth() * 0.85f, b.getY() + b.getHeight() * 0.15f }, { b.getX() + b.getWidth() * 0.7f, b.getY() + b.getHeight() * 0.9f } };
                        g.setColour (c.withAlpha (0.25f)); for (int i = 0; i < 3; ++i) g.drawLine ({ ps[i], ps[i + 1] }, 1.0f); g.drawLine ({ ps[2], ps[4] }, 1.0f);
                        for (int i = 0; i < 5; ++i) dot (g, ps[i], r.getWidth() * (i == 3 ? 0.13f : 0.09f), rest (br (t * 1.1, (float) i * 1.3f), i == 3), c); } },
                    { "12  eight cells, a cursor stepping", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.12f, r.getHeight() * 0.3f);
                        const int cur = t > 0 ? (int) (t / 0.45) % 8 : 0;
                        for (int i = 0; i < 8; ++i) dot (g, grid (b, 4, 2, i), b.getWidth() * 0.18f, i == cur ? 1.0f : (i == 2 || i == 7 ? 0.45f : 0.16f), c, true); } },
                    { "13  twelve dots filling a ring", [&] (auto& g, auto r, auto c, double t) { const auto cc = r.getCentre(); const float R = r.getWidth() * 0.3f; const float fill = t > 0 ? (float) std::fmod (t / 2.4, 1.0) * 13.0f : 8.0f;
                        for (int i = 0; i < 12; ++i) { const float a = (float) i / 12.0f * PI2; dot (g, { cc.x + std::sin (a) * R, cc.y - std::cos (a) * R }, r.getWidth() * 0.075f, (float) i < fill ? 0.85f : 0.16f, c); } } },
                    { "14  dot grid, a diagonal sweep", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.18f); const float sw = t > 0 ? (float) std::fmod (t / 1.8, 1.0) * 9.0f - 1.5f : 3.0f;
                        for (int i = 0; i < 16; ++i) { const float d = (float) (i % 4 + i / 4); dot (g, grid (b, 4, 4, i), b.getWidth() * 0.12f, juce::jmax (0.16f, 1.0f - std::abs (d - sw) * 0.55f), c); } } },
                    { "15  four squares breathing in and out", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.2f);
                        for (int i = 0; i < 4; ++i) { const float lv = rest (br (t, (float) i * 1.4f), i == 3); dot (g, grid (b, 2, 2, i), b.getWidth() * (0.24f + 0.16f * lv), lv, c, true); } } },
                    { "16  a scatter of pixels", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.16f); const int on[] { 0, 2, 5, 6, 7, 9, 12, 13, 15 };
                        for (int k2 = 0; k2 < 9; ++k2) { const int i = on[k2]; dot (g, grid (b, 4, 4, i), b.getWidth() * 0.19f, rest (br (t * 1.3, (float) k2 * 0.95f), k2 % 3 == 0), c, true); } } },
                    { "17  dots + a sparkle", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.2f);
                        for (int i = 0; i < 9; ++i) if (i != 2) dot (g, grid (b, 3, 3, i), b.getWidth() * 0.14f, rest (br (t, (float) i * 0.7f), false), c);
                        const auto p = grid (b, 3, 3, 2); const float s2 = b.getWidth() * (0.16f + 0.06f * juce::jmax (0.0f, br (t, 0.0f, 1.6))); juce::Path st;
                        st.startNewSubPath (p.x, p.y - s2); st.quadraticTo (p.x, p.y, p.x + s2, p.y); st.quadraticTo (p.x, p.y, p.x, p.y + s2); st.quadraticTo (p.x, p.y, p.x - s2, p.y); st.quadraticTo (p.x, p.y, p.x, p.y - s2);
                        drawGlow (g, p, s2 * 2.0f, C, 0.4f); g.setColour (C.brighter (0.5f)); g.fillPath (st); } },
                    { "18  squares inside squares, breathing", [&] (auto& g, auto r, auto c, double t) {
                        for (int i = 0; i < 3; ++i) { const float lv = rest (br (t, (float) i * 1.1f), i == 2); const auto b = r.reduced (r.getWidth() * (0.14f + 0.12f * (float) i));
                            if (lv > 0.5f) drawGlow (g, b.getCentre(), b.getWidth() * 0.6f, C, 0.2f * lv); g.setColour (c.withAlpha (0.25f).interpolatedWith (C.brighter (0.4f), lv)); g.drawRoundedRectangle (b, b.getWidth() * 0.25f, 1.6f); }
                        dot (g, r.getCentre(), r.getWidth() * 0.08f, rest (br (t, 3.3f), true), c); } },
                    { "19  columns of dots, like a meter", [&] (auto& g, auto r, auto c, double t) { const auto b = r.reduced (r.getWidth() * 0.18f);
                        for (int col = 0; col < 4; ++col) { const float lvl = t > 0 ? 1.0f + 3.0f * (0.5f + 0.5f * std::sin ((float) t * 2.2f + (float) col * 1.7f)) : (float) (1 + (col * 5) % 4);
                            for (int row = 0; row < 4; ++row) dot (g, grid (b, 4, 4, col + (3 - row) * 4), b.getWidth() * 0.13f, (float) row < lvl ? 0.8f : 0.16f, c); } } },
                    { "20  a spiral of dots", [&] (auto& g, auto r, auto c, double t) { const auto cc = r.getCentre();
                        for (int i = 0; i < 9; ++i) { const float a = (float) i * 0.9f + (t > 0 ? (float) t * 0.4f : 0.0f), R = r.getWidth() * (0.06f + 0.035f * (float) i);
                            dot (g, { cc.x + std::cos (a) * R, cc.y + std::sin (a) * R }, r.getWidth() * (0.05f + 0.008f * (float) i), rest (br (t, (float) i * 0.6f), i == 8), c); } } },
                };
                sheet ("Advanced, round 2: cells and dots, abstract, breathing (hovered shown mid-move, see the GIF)", "Advanced", adv2, 1.1, "2 Advanced round 2.png");
                gridGif ("adv2gif", adv2, 5, 6.0, 86, 86);
                // ---------- the menu, refined: words beside, Advanced back by undo, folder a bit smaller, shorter bar, no box behind the tabs ----------
                menuCfg = { true, 52.0f, 0.82f, false, adv2[0].second };
                makeMenu (false, "1 Menu words beside, refined.png");
                return 0;
            }
            makeMenu (false, "1 Menu A words beside.png");
            makeMenu (true, "2 Menu B words under.png");

            // ---------- every icon in use: a layout sheet and one GIF (hover, then click) ----------
            using Fn2 = std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour, double, double)>;   // hover time, click time (< 0: not clicked)
            auto stackClick = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, double ct, std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour)> draw)
            {
                const float s = ct < 0 ? 0.0f : (float) (ease (ct / 0.25) * (1.0 - ease ((ct - 1.0) / 0.5)));
                for (int kk = 2; kk >= 1; --kk) if (s > 0) draw (g, r.translated ((float) kk * r.getWidth() * 0.09f * s, -(float) kk * r.getHeight() * 0.09f * s), c.withAlpha ((kk == 2 ? 0.25f : 0.45f) * s));
                draw (g, r, c);
            };
            struct Item { juce::String name, note; Fn2 fn; bool wide = false; };
            std::vector<Item> items {
                { "Stitch", "tab: the seam slides on hover", [&] (auto& g, auto r, auto c, double ht, double) { stitchP (g, r, c, ht); } },
                { "Blend", "tab: the wavetable scans, frames reshape", [&] (auto& g, auto r, auto c, double ht, double) { blendP (g, r, c, ht); } },
                { "FX", "tab: the rack lights breathe", [&] (auto& g, auto r, auto c, double ht, double) { fxP (g, r, c, ht); } },
                { "Instrument", "tab: copies stack behind", [&] (auto& g, auto r, auto c, double ht, double) { instP (g, r, c, ht); } },
                { "Advanced", "pick from sheet 4 (chip shown)", [&] (auto& g, auto r, auto c, double ht, double) { adv[0].second (g, r, c, ht); } },
                { "Undo", "nudges left when clicked", [&] (auto& g, auto r, auto c, double, double ct) { undoRedo (g, r, c, 0, false, ct); } },
                { "Redo", "nudges right when clicked", [&] (auto& g, auto r, auto c, double, double ct) { undoRedo (g, r, c, 0, true, ct); } },
                { "Save preset", "floppy: copies stack behind when clicked", [&] (auto& g, auto r, auto c, double, double ct) { stackClick (g, r.reduced (r.getWidth() * 0.18f), c, ct, [&] (auto& g2, auto rr, auto cc) { drawBasicIcon (g2, rr, FlatButton::floppy, cc); }); } },
                { "Settings", "gear, a third smaller: grows when clicked", [&] (auto& g, auto r, auto c, double, double ct) { const float s = ct < 0 ? 0.0f : (float) (ease (ct / 0.2) * (1.0 - ease ((ct - 0.6) / 0.4)));
                    juce::Graphics::ScopedSaveState ss (g); g.addTransform (juce::AffineTransform::rotation (s * 0.5f, r.getCentreX(), r.getCentreY())); drawBasicIcon (g, r.reduced (r.getWidth() * 0.22f).expanded (r.getWidth() * 0.1f * s), FlatButton::gear, c); } },
                { "Load sound", "folder: copies stack behind when clicked", [&] (auto& g, auto r, auto c, double, double ct) { stackClick (g, r.reduced (r.getWidth() * 0.14f), c, ct, [&] (auto& g2, auto rr, auto cc) { drawIconForSheet (g2, rr, FlatButton::loadFolder, cc, false); }); } },
                { "Polarity", "sine + faint mirror: they swap when clicked", [&] (auto& g, auto r, auto c, double, double ct) { const float f = ct < 0 ? 0.0f : (float) ease (ct / 0.35);
                    if (f < 1.0f) drawIconForSheet (g, r.reduced (r.getWidth() * 0.12f), FlatButton::polMirror, c.withMultipliedAlpha (1.0f - f), false);
                    if (f > 0.0f) drawIconForSheet (g, r.reduced (r.getWidth() * 0.12f), FlatButton::polMirror, c.withMultipliedAlpha (f), true); } },
                { "Zoom", "bare - and +, bigger", [&] (auto& g, auto r, auto c, double, double) { drawBasicIcon (g, r.withTrimmedRight (r.getWidth() * 0.5f).reduced (r.getWidth() * 0.1f), FlatButton::minus, c); drawBasicIcon (g, r.withTrimmedLeft (r.getWidth() * 0.5f).reduced (r.getWidth() * 0.1f), FlatButton::plus, c); } },
                { "Knobs", "lit ticks; brighter and turning while hovered", [&] (auto& g, auto r, auto c, double ht, double) {
                    const float hv = (float) ease (ht / 0.3), v = 0.3f + 0.45f * (float) ease ((ht - 0.4) / 1.5) - 0.2f * (float) ease ((ht - 3.0) / 1.0);
                    const auto cc = r.getCentre(); const float rr = r.getWidth() * 0.36f * (1.0f + 0.06f * hv), a0 = PI * 1.25f, a1 = PI * 2.75f, av = a0 + (a1 - a0) * v;
                    const auto col = A.brighter (0.25f * hv); juce::ignoreUnused (c);
                    drawGlow (g, cc, rr * 1.7f, col, 0.06f + 0.15f * v + 0.12f * hv);
                    for (int i = 0; i <= 24; ++i) { const float a = a0 + (a1 - a0) * (float) i / 24.0f; g.setColour (a <= av + 0.001f ? col : juce::Colours::white.withAlpha (0.1f));
                        g.drawLine (cc.x + std::sin (a) * rr * 0.86f, cc.y - std::cos (a) * rr * 0.86f, cc.x + std::sin (a) * rr * 1.08f, cc.y - std::cos (a) * rr * 1.08f, rr * 0.07f); }
                    juce::ColourGradient body (control().brighter (0.15f), cc.x, cc.y - rr, control().darker (0.3f), cc.x, cc.y + rr, false); g.setGradientFill (body); g.fillEllipse (juce::Rectangle<float> (rr * 1.4f, rr * 1.4f).withCentre (cc));
                    g.setColour (juce::Colours::white.withAlpha (0.9f)); g.drawLine (cc.x, cc.y, cc.x + std::sin (av) * rr * 0.55f, cc.y - std::cos (av) * rr * 0.55f, rr * 0.08f); } },
                { "Presets", "three fading chevrons + dots, breathing 2.6 s", [&] (auto& g, auto r, auto, double ht, double) { presetArea (g, r.withSizeKeepingCentre (r.getWidth() * 2.4f, r.getHeight() * 0.6f), ht, ht > 0 ? 1.0f : 0.0f, 1.0f); }, true },
            };
            {
                const int cols = 5, rows = 3, W = 40 + cols * 276 + 24, H = 66 + rows * 230 + 10;
                juce::Image im (juce::Image::ARGB, (int) (W * k), (int) (H * k), true);
                juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (k));
                g.fillAll (page());
                g.setColour (text()); g.setFont (heading (22.0f)); g.drawText ("Every icon in use: at rest and hovered / clicked (all halo, no boxes)", 40, 20, W - 60, 30, juce::Justification::left);
                for (size_t i = 0; i < items.size(); ++i)
                {
                    const int col = (int) i % cols, row = (int) i / cols;
                    auto cell = juce::Rectangle<float> (40.0f + col * 276.0f, 66.0f + row * 230.0f, items[i].wide ? 532.0f : 256.0f, 214.0f);
                    g.setColour (card()); g.fillRoundedRectangle (cell, 16.0f);
                    if (items[i].wide)
                    {
                        items[i].fn (g, juce::Rectangle<float> (90, 90).withCentre ({ cell.getX() + 140, cell.getY() + 80 }), juce::Colours::white.withAlpha (0.8f), 0.0, -1.0);
                        items[i].fn (g, juce::Rectangle<float> (90, 90).withCentre ({ cell.getX() + 395, cell.getY() + 80 }), juce::Colours::white, 1.3, -1.0);
                    }
                    else
                    {
                        auto rest = juce::Rectangle<float> (cell.getX() + 22, cell.getY() + 24, 96, 96), hov = rest.translated (118, 0);
                        items[i].fn (g, rest.reduced (12), juce::Colours::white.withAlpha (0.8f), 0.0, -1.0);
                        drawGlow (g, hov.getCentre(), 64.0f, juce::Colours::white, 0.12f);
                        items[i].fn (g, hov.reduced (8), juce::Colours::white, 1.1, 0.3);
                    }
                    g.setColour (text()); g.setFont (body (16.0f, true)); g.drawText (items[i].name, cell.withTop (cell.getBottom() - 74).withHeight (24).toNearestInt(), juce::Justification::centred);
                    g.setColour (dim()); g.setFont (body (12.0f)); g.drawFittedText (items[i].note, cell.withTop (cell.getBottom() - 50).reduced (12, 6).toNearestInt(), juce::Justification::centredTop, 2);
                }
                save (im, dir.getChildFile ("3 Every icon.png"));
            }
            {
                const int cols = 5, rows = 3, W = 20 + cols * 284, H = 12 + rows * 172 + 4;
                frames ("allgif", 240, W, H, [&] (juce::Graphics& g, double t)
                {
                    const double off = ease ((t - 7.2) / 0.4);
                    const double ht = t < 0.6 ? 0.0 : (t - 0.6) * (1.0 - off);
                    const float hv = (float) (ease ((t - 0.6) / 0.3) * (1.0 - off));
                    const double ct = t < 2.6 ? -1.0 : (t < 4.6 ? t - 2.6 : (t < 5.0 ? -1.0 : t - 5.0));   // two clicks
                    for (size_t i = 0; i < items.size(); ++i)
                    {
                        const int col = (int) i % cols, row = (int) i / cols;
                        auto cell = juce::Rectangle<float> (20.0f + col * 284.0f, 12.0f + row * 172.0f, items[i].wide ? 554.0f : 270.0f, 160.0f);
                        g.setColour (card()); g.fillRoundedRectangle (cell, 14.0f);
                        const auto ctr = cell.getCentre().translated (0, -16);
                        if (! items[i].wide) drawGlow (g, ctr, 64.0f * (1.0f + 0.12f * hv), juce::Colours::white, 0.12f * hv);
                        const float sz = items[i].wide ? 90.0f : 84.0f * (1.0f + 0.08f * hv);
                        // the polarity keeps its state between clicks: count clicks so far
                        double myCt = ct;
                        if (items[i].name == "Polarity") { const int clicks = (t >= 2.6 ? 1 : 0) + (t >= 5.0 ? 1 : 0); const double since = t >= 5.0 ? t - 5.0 : t - 2.6;
                            if (clicks == 1 && since > 0.35) myCt = 1.0; else if (clicks == 2) myCt = juce::jmax (0.0, 0.35 - since); else if (clicks == 0) myCt = -1.0; }
                        items[i].fn (g, juce::Rectangle<float> (sz, sz).withCentre (ctr), juce::Colours::white.withAlpha (0.8f + 0.2f * hv), ht, myCt);
                        g.setColour (text()); g.setFont (body (13.0f, true)); g.drawText (items[i].name, cell.withTop (cell.getBottom() - 32).toNearestInt(), juce::Justification::centred);
                    }
                    g.setColour (dim()); g.setFont (mono (10.0f));
                    g.drawText (t < 0.6 || off > 0.5 ? "at rest" : (ct >= 0 && ct < 1.0 ? "clicked" : "hovered"), 22, 0, 200, 12, juce::Justification::left);
                });
            }
            return 0;
        }
    }
    std::cout << "round 5 -> " << dir.getFullPathName() << std::endl;
    return 0;
}

// ---- How long the interface takes with these two sounds (open, first draw of each tab, a redraw) -----------------------
static int uiTime (const juce::String& a, const juce::String& b)
{
    using namespace ss::ui;
    juce::ScopedJuceInitialiser_GUI gui;
    auto ms = [] (double t0) { return juce::String ((juce::Time::getMillisecondCounterHiRes() - t0), 1) + " ms"; };
    SoundStitchProcessor p; juce::String err;
    double t0 = juce::Time::getMillisecondCounterHiRes();
    p.loadSound (0, juce::File (a), err); p.loadSound (1, juce::File (b), err);
    std::cout << "load both: " << ms (t0) << std::endl;
    p.prepareToPlay (44100.0, 512);
    t0 = juce::Time::getMillisecondCounterHiRes(); p.renderNow(); std::cout << "render: " << ms (t0) << std::endl;
    t0 = juce::Time::getMillisecondCounterHiRes();
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto* e = dynamic_cast<SoundStitchEditor*> (ed.get());
    std::cout << "open editor: " << ms (t0) << std::endl;
    e->setUiScale (1.0f);
    for (auto simple : { true, false })
    {
        e->setSimple (simple);
        const int r0 = p.rendersDone.load();
        t0 = juce::Time::getMillisecondCounterHiRes();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (3000);
        std::cout << (simple ? "simple" : "advanced") << " idle 3 s: " << (p.rendersDone.load() - r0) << " renders by themselves" << std::endl;
    }
    const auto views = e->snapshotViewsForTests();
    e->setSimple (false);
    for (auto& [name, fn] : views) if (name == "seam") fn();
    for (int i = 0; i < 3; ++i)
    {
        auto& w = i < 2 ? e->soundWaveForTests (i) : e->combinedWaveForTests();
        juce::Image im (juce::Image::ARGB, w.getWidth() * 2, w.getHeight() * 2, true);
        double best = 1e9, first = 0;
        for (int rep = 0; rep < 4; ++rep)
        {
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f));
            w.repaint();
            const double t1 = juce::Time::getMillisecondCounterHiRes();
            w.paintEntireComponent (g, false);
            const double d = juce::Time::getMillisecondCounterHiRes() - t1;
            if (rep == 0) first = d; best = juce::jmin (best, d);
        }
        std::cout << (i == 0 ? "wave A" : i == 1 ? "wave B" : "combined") << ": first " << juce::String (first, 1) << " ms, cached " << juce::String (best, 1) << " ms" << std::endl;
        // idle: 2 s of frames; how many of them still redraw the waveform from scratch
        int slow = 0; double total = 0;
        for (int f = 0; f < 240; ++f)
        {
            w.tick (10.0 + f / 120.0);
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f));
            const double t1 = juce::Time::getMillisecondCounterHiRes();
            w.paintEntireComponent (g, false);
            const double d = juce::Time::getMillisecondCounterHiRes() - t1;
            total += d; if (d > 8.0) ++slow;
        }
        std::cout << "   idle 2 s: " << slow << " of 240 frames redrawn from scratch, " << juce::String (total / 240.0, 2) << " ms a frame" << std::endl;
    }
    for (auto simple : { true, false })
    {
        e->setSimple (simple);
        for (auto& [name, fn] : views)
        {
            if (name != "stitch" && name != "blend" && name != "effects-splitter") continue;
            fn();
            t0 = juce::Time::getMillisecondCounterHiRes();
            auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            const auto first = ms (t0);
            t0 = juce::Time::getMillisecondCounterHiRes();
            im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            std::cout << (simple ? "simple " : "advanced ") << name << ": first draw " << first << ", redraw " << ms (t0) << std::endl;
        }
    }
    return 0;
}

// ---- Mockups of the next pages (FX restyled, Instrument), drawn over the real night editor ----
static int mockupPages (const juce::String& outDir)
{
    using namespace ss::ui;
    juce::ScopedJuceInitialiser_GUI gui;
    nightMode() = true; nightOldWidgetsForMockups() = false;
    juce::File dir (outDir); dir.createDirectory();
    setLook (4);
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    const auto A = lookColour (soundColours().a), B = lookColour (soundColours().b), C = lookColour (soundColours().c);
    const float PI = juce::MathConstants<float>::pi;
    auto save = [&] (const juce::Image& im, const juce::String& name) { auto f = dir.getChildFile (name); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat p; p.writeImageToStream (im, o); };
    auto strk = [] (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
    // a compact knob like the bar's: knob 5 on the left, its name over its value
    auto knob = [&] (juce::Graphics& g, float x, float cy, const juce::String& name, const juce::String& value, float v, juce::Colour col, float rr = 15.0f)
    {
        nightui::drawKnob (g, { x + rr + 2.0f, cy }, rr, v, col, 0.0f, PI * 1.25f, PI * 2.75f);
        g.setColour (dim()); g.setFont (body (11.0f)); g.drawText (name, (int) (x + rr * 2 + 10), (int) cy - 16, 110, 14, juce::Justification::centredLeft);
        g.setColour (text()); g.setFont (body (13.5f, true)); g.drawText (value, (int) (x + rr * 2 + 10), (int) cy, 110, 16, juce::Justification::centredLeft);
    };
    auto bigKnob = [&] (juce::Graphics& g, juce::Point<float> c, const juce::String& name, const juce::String& value, float v, juce::Colour col)
    {
        drawGlow (g, c, 44.0f, col, 0.05f + 0.1f * v);
        nightui::drawKnob (g, c, 30.0f, v, col, 0.0f, PI * 1.25f, PI * 2.75f);
        g.setColour (dim()); g.setFont (body (12.0f)); g.drawText (name, juce::Rectangle<float> (120, 16).withCentre (c.translated (0, -48)).toNearestInt(), juce::Justification::centred);
        g.setColour (text()); g.setFont (body (15.0f, true)); g.drawText (value, juce::Rectangle<float> (120, 18).withCentre (c.translated (0, 48)).toNearestInt(), juce::Justification::centred);
    };
    // choices side by side, the chosen one lit (and its halo)
    auto choices = [&] (juce::Graphics& g, float x, float cy, const juce::StringArray& words, int on, juce::Colour col, float fs = 14.0f)
    {
        for (int i = 0; i < words.size(); ++i)
        {
            const float w = nightui::choiceWidth (words[i], fs);
            const auto seg = juce::Rectangle<float> (x, cy - 15, w, 30);
            if (i == on) drawGlow (g, seg.getCentre(), juce::jmax (44.0f, w * 0.62f), col, 0.22f);
            nightui::drawChoice (g, seg, words[i], i == on, col, fs);
            x += w + 6;
        }
        return x;
    };
    auto label = [&] (juce::Graphics& g, float x, float y, const juce::String& t) { g.setColour (dim()); g.setFont (body (11.0f)); g.drawText (t, (int) x, (int) y, 300, 14, juce::Justification::centredLeft); };
    auto editorShot = [&] (int tab, bool instrument, juce::Rectangle<int>& combined, juce::Rectangle<int>& exportBar)
    {
        SoundStitchProcessor p; juce::String err;
        p.loadSound (0, juce::File ("/tmp/mocksnd/808 - SKYCORE EXODiA.wav"), err); p.loadSound (1, juce::File ("/tmp/mocksnd/808 - Spinz 2020.wav"), err);
        p.prepareToPlay (44100.0, 512); p.renderNow();
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto* e = dynamic_cast<SoundStitchEditor*> (ed.get());
        e->setUiScale (1.0f); e->setSimple (true);
        if (tab != 0) e->showTab (tab);
        e->lookChangedForTests();
        for (int i = 0; i < 6; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (25);
        e->syncForTests();
        if (instrument)
        {
            e->mockInstrumentTabForTests();
            // the combined sound's amp envelope, drawn on its waveform (drag the points)
            auto& w = e->combinedWaveForTests();
            const double sr = 44100.0;
            w.setView (0, 1.75 * sr); w.fitHeight();
            w.envelope = { { 0.0, 0.0f, false, {} }, { 0.006 * sr, 1.0f, true, "A" }, { 0.16 * sr, 0.72f, true, "D" }, { 1.15 * sr, 0.72f, true, "S" }, { 1.6 * sr, 0.0f, true, "R" } };
            w.envColour = C; w.envDotted = false; w.envCaption = "amp envelope  |  drag the points";
            w.repaint();
            // each sound's own envelope on its card (shaping it before the stitch)
            for (int i = 0; i < 2; ++i)
            {
                auto& sw = e->soundWaveForTests (i);
                const double v0 = sw.getViewStart(), v1 = sw.getViewEnd(), len = v1 - v0;
                const float sus = i == 0 ? 0.55f : 0.85f;
                sw.envelope = { { v0, 0.0f, false, {} }, { v0 + len * 0.02, 1.0f, true, "A" }, { v0 + len * (i == 0 ? 0.3 : 0.18), sus, true, "D" },
                                { v0 + len * 0.78, sus, true, "S" }, { v0 + len * 0.97, 0.0f, true, "R" } };
                sw.envColour = i == 0 ? A : B; sw.envDotted = false; sw.envCaption = i == 0 ? "Sound A envelope" : "Sound B envelope";
                sw.repaint();
            }
        }
        combined = e->combinedBoundsForTests(); exportBar = e->exportBarBoundsForTests();
        return ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
    };

    // =================================== the FX page, restyled ===================================
    {
        juce::Rectangle<int> cb, eb;
        const auto stitchShot = editorShot (0, false, cb, eb);
        juce::Rectangle<int> cb2, eb2;
        const auto fxShot = editorShot (2, false, cb2, eb2);
        const int W = 1440, H = 900;
        juce::Image im (juce::Image::ARGB, W * 2, H * 2, true);
        juce::Graphics g (im);
        g.drawImageAt (fxShot.getClippedImage ({ 0, 0, W * 2, 104 }), 0, 0);   // the top bar, FX chosen
        g.addTransform (juce::AffineTransform::scale (2.0f));
        g.setColour (page()); g.fillRect (0, 52, W, H - 52);
        // --- the sound strip: the combined waveform, larger, Preview beside it ---
        {
            const auto waveSrc = juce::Rectangle<int> (cb.getX() + 14, cb.getY() + 66, cb.getWidth() - 28, cb.getHeight() - 98);
            const auto wimg = stitchShot.getClippedImage ({ waveSrc.getX() * 2, waveSrc.getY() * 2, waveSrc.getWidth() * 2, waveSrc.getHeight() * 2 });
            g.drawImage (wimg, juce::Rectangle<float> (250, 64, (float) W - 272, 124), juce::RectanglePlacement::stretchToFit);
            g.setColour (text()); g.setFont (heading (26.0f)); g.drawText ("Combined Sound", 22, 70, 230, 32, juce::Justification::centredLeft);
            g.setColour (dim()); g.setFont (body (12.0f)); g.drawText ("1.72 s   peak -1.3 dB   5 effects", 22, 104, 230, 16, juce::Justification::centredLeft);
            juce::Path tri; tri.addTriangle (30, 140, 30, 154, 41, 147); g.setColour (text().withAlpha (0.85f)); g.fillPath (tri);
            g.setFont (body (15.0f, true)); g.drawText ("Preview", 50, 135, 100, 24, juce::Justification::centredLeft);
            // a playhead, glowing
            const float px = 250 + ((float) W - 272) * 0.31f;
            drawGlow (g, { px, 126 }, 30, juce::Colours::white, 0.08f); g.setColour (juce::Colours::white.withAlpha (0.8f)); g.drawLine (px, 66, px, 186, 1.2f);
        }
        // --- the three chains: a glowing signal line through each, a lit node per effect, a tiny picture of what it does ---
        struct Fx { const char* name; const char* mode; int pic; bool on; };
        const std::vector<Fx> chains[3] { { { "Saturation", "Tape", 0, true }, { "Clipper", "Soft", 1, true } },
                                          { { "EQ", "Stereo", 2, true } },
                                          { { "Compressor", "Clean", 3, true }, { "Reverb", "Room", 4, false } } };
        const char* roles[] { "The hit", "The body", "After the stitch" };
        const char* titles[] { "Sound A", "Sound B", "Combined Sound" };
        const juce::Colour cols[] { A, B, C };
        auto pic = [&] (juce::Graphics& gg, juce::Rectangle<float> r, int kind, juce::Colour col, float glow)
        {
            juce::Path p;
            for (int i = 0; i <= 40; ++i)
            {
                const float u = (float) i / 40.0f; float y = 0.0f;
                switch (kind)
                {
                    case 0: y = std::tanh ((u * 2.0f - 1.0f) * 2.6f) * 0.5f + 0.5f; break;                                          // saturation
                    case 1: y = juce::jlimit (0.0f, 1.0f, (u - 0.5f) * 1.8f + 0.5f); y = juce::jlimit (0.12f, 0.88f, y); break;        // clipper
                    case 2: y = 0.5f + 0.32f * std::exp (-std::pow ((u - 0.35f) * 6.0f, 2.0f)) - 0.18f * std::exp (-std::pow ((u - 0.75f) * 7.0f, 2.0f)); break;   // EQ
                    case 3: y = u < 0.55f ? u : 0.55f + (u - 0.55f) * 0.3f; break;                                                   // compressor
                    default: y = 0.5f + 0.42f * std::exp (-u * 3.2f) * std::sin (u * 34.0f); break;                                   // reverb tail
                }
                const juce::Point<float> pt (r.getX() + r.getWidth() * u, r.getBottom() - r.getHeight() * y);
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            if (glow > 0) { gg.setColour (col.withAlpha (0.15f * glow)); gg.strokePath (p, strk (5.0f)); }
            gg.setColour (col.withAlpha (0.4f + 0.5f * glow)); gg.strokePath (p, strk (1.5f));
        };
        const float colW = 448, gapW = 26, top = 212;
        for (int c = 0; c < 3; ++c)
        {
            const float x0 = 22 + (colW + gapW) * (float) c;
            const auto col = cols[c];
            g.setColour (dim()); g.setFont (body (11.5f)); g.drawText (roles[c], (int) x0, (int) top, 200, 14, juce::Justification::centredLeft);
            g.setColour (col); g.setFont (heading (26.0f)); g.drawText (titles[c], (int) x0, (int) top + 14, 300, 32, juce::Justification::centredLeft);
            g.setColour (dim()); g.setFont (body (12.0f)); g.drawText (juce::String ((int) chains[c].size()) + (chains[c].size() == 1 ? " effect" : " effects"), (int) (x0 + colW - 120), (int) top + 24, 120, 16, juce::Justification::centredRight);
            const float lx = x0 + 14, y0 = top + 84;
            const int n = (int) chains[c].size();
            const float rowH = 54;
            // the signal line: in at the top, through every effect, out at the bottom (to the combined chain)
            const float yEnd = y0 + rowH * (float) n + 54;
            { juce::ColourGradient lg (col.withAlpha (0.55f), lx, y0, col.withAlpha (0.12f), lx, yEnd, false); g.setGradientFill (lg); g.fillRect (lx - 0.8f, y0 - 8, 1.6f, yEnd - y0 + 8); }
            if (c == 2)
            {   // the combined chain starts where A and B meet: the stitch, lit
                drawGlow (g, { lx, y0 - 16 }, 18, C, 0.35f);
                nightui::drawIcon (g, juce::Rectangle<float> (24, 18).withCentre ({ lx, y0 - 16 }), nightui::stitch, C.brighter (0.3f), 0.0);
                g.setColour (dim()); g.setFont (body (11.0f)); g.drawText ("A and B, stitched", (int) lx + 20, (int) y0 - 24, 160, 16, juce::Justification::centredLeft);
            }
            for (int i = 0; i < n; ++i)
            {
                const auto& fx = chains[c][(size_t) i];
                const auto row = juce::Rectangle<float> (x0 + 30, y0 + rowH * (float) i + 4, colW - 30, rowH - 10);
                const bool sel = c == 0 && i == 0;
                if (sel) { g.setColour (col.withAlpha (0.08f)); g.fillRoundedRectangle (row, 12.0f); drawGlow (g, { lx, row.getCentreY() }, 26, col, 0.3f); }
                // the node on the line
                const juce::Point<float> nd (lx, row.getCentreY());
                if (fx.on) drawGlow (g, nd, 14, col, 0.5f);
                g.setColour (fx.on ? col.brighter (0.3f) : dim()); g.fillEllipse (juce::Rectangle<float> (9, 9).withCentre (nd));
                g.setColour (fx.on ? text() : dim()); g.setFont (body (16.5f, true)); g.drawText (fx.name, row.withTrimmedLeft (16).toNearestInt(), juce::Justification::centredLeft);
                pic (g, juce::Rectangle<float> (58, 22).withCentre ({ row.getRight() - 140, row.getCentreY() }), fx.pic, col, fx.on ? (sel ? 1.0f : 0.5f) : 0.0f);
                g.setColour (dim()); g.setFont (body (12.5f)); g.drawText (fx.mode, (int) (row.getRight() - 96), (int) row.getY(), 60, (int) row.getHeight(), juce::Justification::centredRight);
                // on / off: a small dot switch
                const juce::Point<float> sw (row.getRight() - 18, row.getCentreY());
                g.setColour (fx.on ? col.withAlpha (0.25f) : juce::Colours::white.withAlpha (0.08f)); g.fillRoundedRectangle (juce::Rectangle<float> (22, 12).withCentre (sw), 6.0f);
                g.setColour (fx.on ? col.brighter (0.4f) : dim()); g.fillEllipse (juce::Rectangle<float> (8, 8).withCentre (sw.translated (fx.on ? 5.0f : -5.0f, 0)));
            }
            // add an effect: a plus in a soft ring on the line, and the word
            const juce::Point<float> ap (lx, y0 + rowH * (float) n + 22);
            g.setColour (page()); g.fillEllipse (juce::Rectangle<float> (22, 22).withCentre (ap));
            g.setColour (col.withAlpha (0.5f)); g.drawEllipse (juce::Rectangle<float> (20, 20).withCentre (ap), 1.2f);
            g.setColour (col.brighter (0.2f)); g.drawLine (ap.x - 5, ap.y, ap.x + 5, ap.y, 1.5f); g.drawLine (ap.x, ap.y - 5, ap.x, ap.y + 5, 1.5f);
            g.setColour (dim()); g.setFont (body (13.5f, true)); g.drawText ("Add effect", (int) ap.x + 22, (int) ap.y - 10, 120, 20, juce::Justification::centredLeft);
            if (c < 2)
            {   // out: an arrow toward the combined chain
                g.setColour (dim()); g.setFont (body (11.0f)); g.drawText (juce::String::fromUTF8 ("into the stitch \xe2\x86\x92"), (int) lx - 6, (int) yEnd + 2, 200, 14, juce::Justification::centredLeft);
            }
        }
        // --- the chosen effect, big: its curve glowing, its modes as choices, knob 5 dials ---
        {
            const float y0 = 590;
            { juce::ColourGradient sep (A.withAlpha (0.5f), 22, y0, A.withAlpha (0.0f), 420, y0, false); g.setGradientFill (sep); g.fillRect (22.0f, y0, 400.0f, 1.2f); }
            g.setColour (dim()); g.setFont (body (11.5f)); g.drawText ("Editing  Sound A", 22, (int) y0 + 14, 200, 14, juce::Justification::centredLeft);
            g.setColour (text()); g.setFont (heading (30.0f)); g.drawText ("Saturation", 22, (int) y0 + 28, 300, 36, juce::Justification::centredLeft);
            choices (g, 22, y0 + 92, { "Tape", "Tube", "Warm", "Digital" }, 0, A);
            // the curve: what it does to the wave
            const auto vis = juce::Rectangle<float> (22, y0 + 122, 330, 114);
            for (int gx = 0; gx <= 10; ++gx) for (int gy = 0; gy <= 4; ++gy) { g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillEllipse (juce::Rectangle<float> (2, 2).withCentre ({ vis.getX() + vis.getWidth() * (float) gx / 10.0f, vis.getY() + vis.getHeight() * (float) gy / 4.0f })); }
            { juce::Path d; d.startNewSubPath (vis.getBottomLeft()); d.lineTo (vis.getTopRight()); g.setColour (juce::Colours::white.withAlpha (0.12f)); const float dash[] { 3, 4 }; juce::Path dd; juce::PathStrokeType (1.0f).createDashedStroke (dd, d, dash, 2); g.fillPath (dd); }
            juce::Path cur;
            for (int i = 0; i <= 80; ++i) { const float u = (float) i / 80.0f; const float y = std::tanh ((u * 2.0f - 1.0f) * 2.2f) / std::tanh (2.2f) * 0.5f + 0.5f; const juce::Point<float> pt (vis.getX() + vis.getWidth() * u, vis.getBottom() - vis.getHeight() * y); if (i == 0) cur.startNewSubPath (pt); else cur.lineTo (pt); }
            g.setColour (A.withAlpha (0.1f)); g.strokePath (cur, strk (12.0f)); g.setColour (A.withAlpha (0.25f)); g.strokePath (cur, strk (5.0f)); g.setColour (A.brighter (0.3f)); g.strokePath (cur, strk (2.0f));
            // the dials
            const char* kn[] { "Drive", "Warmth", "Tone", "Mix", "Output" }; const char* kv[] { "30 %", "55 %", "4.2 kHz", "80 %", "0.0 dB" }; const float vv[] { 0.3f, 0.55f, 0.6f, 0.8f, 0.8f };
            for (int i = 0; i < 5; ++i) bigKnob (g, { 470.0f + 150.0f * (float) i, y0 + 170 }, kn[i], kv[i], vv[i], A);
            // on, and what it is doing right now
            { const auto on = juce::Rectangle<float> (W - 22 - 64, y0 + 30, 64, 30); drawGlow (g, on.getCentre(), 44, A, 0.22f); nightui::drawChoice (g, on, "On", true, A, 14.0f); }
            g.setColour (dim()); g.setFont (body (12.0f)); g.drawText ("+2.4 dB of harmonics  |  peak -1.3 dB", W - 22 - 300, (int) y0 + 66, 300, 16, juce::Justification::centredRight);
        }
        // the bottom bar, as on the other pages
        g.drawImage (stitchShot.getClippedImage ({ 0, eb.getY() * 2 - 8, W * 2, (900 - eb.getY()) * 2 + 8 }), juce::Rectangle<float> (0, (float) eb.getY() - 4, (float) W, (float) (900 - eb.getY()) + 4));
        save (im, "FX page, restyled.png");
    }

    // =================================== the Instrument page ===================================
    {
        juce::Rectangle<int> cb, eb;
        const auto shot = editorShot (0, true, cb, eb);
        const int W = 1440, cardRow = 56, extra = 92, H = 900 + cardRow + extra;
        juce::Image im (juce::Image::ARGB, W * 2, H * 2, true);
        juce::Graphics g (im);
        g.fillAll (page());
        const int cut1 = (cb.getY() - 4) * 2, cut2 = (cb.getBottom() - 2) * 2;
        g.drawImageAt (shot.getClippedImage ({ 0, 0, W * 2, cut1 }), 0, 0);
        g.drawImageAt (shot.getClippedImage ({ 0, cut1, W * 2, cut2 - cut1 }), 0, cut1 + cardRow * 2);
        g.drawImageAt (shot.getClippedImage ({ 0, cut2, W * 2, shot.getHeight() - cut2 }), 0, cut2 + (cardRow + extra) * 2);
        g.addTransform (juce::AffineTransform::scale (2.0f));
        {   // each card's own ADSR under its waveform (the cards grow by this row)
            const float ry = (float) cb.getY() - 4, rcy = ry + 30;
            const char* an2[] { "Attack", "Decay", "Sustain", "Release" };
            const char* avA[] { "1 ms", "90 ms", "55 %", "60 ms" }; const char* avB[] { "4 ms", "220 ms", "85 %", "380 ms" };
            const float vA[] { 0.05f, 0.25f, 0.55f, 0.15f }, vB[] { 0.1f, 0.4f, 0.85f, 0.45f };
            for (int sIdx = 0; sIdx < 2; ++sIdx)
            {
                float kx = sIdx == 0 ? 36.0f : (float) W * 0.5f + 16.0f;
                label (g, kx, ry + 2, sIdx == 0 ? "Sound A envelope (ADSR)" : "Sound B envelope (ADSR)");
                for (int i = 0; i < 4; ++i) { knob (g, kx, rcy + 6, an2[i], sIdx == 0 ? avA[i] : avB[i], sIdx == 0 ? vA[i] : vB[i], sIdx == 0 ? A : B); kx += 132; }
            }
        }
        // the instrument's controls, under the combined sound (the window grows by this strip)
        const float y = (float) cb.getBottom() + 4 + cardRow, cy = y + 50;
        float x = 36;
        label (g, x, y + 10, "Combined envelope (ADSR)");
        const char* an[] { "Attack", "Decay", "Sustain", "Release" }; const char* av[] { "6 ms", "160 ms", "72 %", "450 ms" }; const float vv[] { 0.08f, 0.35f, 0.72f, 0.5f };
        for (int i = 0; i < 4; ++i) { knob (g, x, cy, an[i], av[i], vv[i], C); x += 104; }
        g.setColour (juce::Colours::white.withAlpha (0.06f)); g.fillRect (x - 6, y + 14, 1.0f, 64.0f);
        x += 14;
        label (g, x, y + 10, "Voices");
        const float vx = x; x = choices (g, x, cy, { "Poly", "Mono", "Legato" }, 2, C);
        g.setColour (dim()); g.setFont (body (10.5f)); g.drawText ("one note at a time, overlapping notes glide", (int) vx, (int) cy + 18, 260, 14, juce::Justification::centredLeft);
        g.setColour (juce::Colours::white.withAlpha (0.06f)); g.fillRect (x + 14, y + 14, 1.0f, 64.0f);
        x += 24;
        label (g, x, y + 10, "Glide (portamento)");
        knob (g, x, cy, "Time", "80 ms", 0.3f, C); x += 100;
        x = choices (g, x, cy, { "Always", "Legato only" }, 1, C);
        g.setColour (juce::Colours::white.withAlpha (0.06f)); g.fillRect (x + 14, y + 14, 1.0f, 64.0f);
        x += 24;
        label (g, x, y + 10, "Slide notes");
        knob (g, x, cy, "Bend range", juce::String::fromUTF8 ("\xc2\xb1") + "12 st", 0.5f, C); x += 112;
        x = choices (g, x, cy, { "808 slide" }, 0, C);
        g.setColour (juce::Colours::white.withAlpha (0.06f)); g.fillRect (x + 14, y + 14, 1.0f, 64.0f);
        x += 24;
        label (g, x, y + 10, "MPE");
        x = choices (g, x, cy, { "Off", "On" }, 1, C);
        x += 8;
        knob (g, x, cy, "Pitch bend", "48 st", 0.9f, C);
        save (im, "Instrument page.png");
    }
    std::cout << "mockup pages -> " << dir.getFullPathName() << std::endl;
    return 0;
}

// ---- V11 animation ideas (20): FX stairs, text that lights itself, knobs that grow, tabs that keep moving ----
static int v11Anims (const juce::String& outDir)
{
    using namespace ss::ui;
    juce::ScopedJuceInitialiser_GUI gui;
    nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4);
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    const auto C = lookColour (soundColours().c), A = lookColour (soundColours().a);
    const float PI = juce::MathConstants<float>::pi;
    juce::File dir (outDir); dir.createDirectory();
    auto ease = [] (double t) { t = juce::jlimit (0.0, 1.0, t); return t * t * (3.0 - 2.0 * t); };
    const double period = 6.0;
    // the hover the cells act out: the pointer comes on at 1.0 s and leaves at 4.6 s
    auto hoverAmt = [&] (double t) { return (float) (ease ((t - 1.0) / 0.25) * (1.0 - ease ((t - 4.6) / 0.25))); };

    // FX blocks: n rack units; appear (0..1 each); shape: 0 stacked, 1 steps
    auto block = [&] (juce::Graphics& g, juce::Rectangle<float> u, float a, juce::Colour col, float lit)
    {
        if (a <= 0.01f) return;
        g.setColour (col.withAlpha (0.9f * a)); g.drawRoundedRectangle (u, 4.0f, 1.8f);
        const auto lp = juce::Point<float> (u.getX() + u.getWidth() * 0.15f, u.getCentreY());
        g.setColour (C.brighter (0.4f).withAlpha (a * (0.35f + 0.65f * lit))); g.fillEllipse (juce::Rectangle<float> (u.getHeight() * 0.32f, u.getHeight() * 0.32f).withCentre (lp));
        g.setColour (col.withAlpha (0.6f * a)); g.drawLine (u.getX() + u.getWidth() * 0.32f, u.getCentreY(), u.getRight() - u.getWidth() * 0.1f, u.getCentreY(), 1.6f);
    };
    auto stairs = [&] (juce::Graphics& g, juce::Rectangle<float> r, double t, int n, bool upward, bool steps, bool rise, int style)
    {
        const juce::Colour col = juce::Colours::white.withAlpha (0.85f);
        const double cyc = std::fmod (t, 3.0), each = 0.32, gap = 0.1;
        for (int i = 0; i < n; ++i)
        {
            const int k = upward ? i : n - 1 - i;              // the order it appears in (i = 0 is the bottom unit)
            float a, lit = 0.0f;
            if (style == 2)   // the light walks up the steps, all faintly there
            {
                const double ph = std::fmod (t / 0.45, (double) n + 1.5) - k;
                lit = (float) juce::jmax (0.0, 1.0 - std::abs (ph) * 1.2); a = 0.3f + 0.7f * lit;
            }
            else
            {
                a = (float) ease ((cyc - k * (each + gap)) / each);
                const double outAt = 2.2 + (style == 1 ? k * 0.12 : 0.0);
                a *= (float) (1.0 - ease ((cyc - outAt) / 0.35));
                lit = a;
            }
            const float uh = r.getHeight() / (float) n * 0.74f, uw = r.getWidth() * (steps ? 0.6f : 0.8f);
            float x = r.getCentreX() - uw * 0.5f;
            if (steps) x = r.getX() + r.getWidth() * 0.04f + (r.getWidth() * 0.36f) * (float) i / (float) juce::jmax (1, n - 1);
            float y = r.getBottom() - (r.getHeight() / (float) n) * ((float) i + 0.5f) - uh * 0.5f;
            if (rise) y += (1.0f - a) * uh * 0.6f;
            block (g, { x, y, uw, uh }, a, col, lit);
        }
    };
    // a word that lights itself (no light behind it)
    auto litWord = [&] (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& w, float on, float hov, int style)
    {
        const auto f = body (15.0f, true);
        g.setFont (f);
        juce::Colour base = juce::Colours::white.withAlpha (0.42f + 0.25f * hov);
        juce::Colour lit = style == 1 ? C.brighter (0.6f) : juce::Colours::white;
        const auto col = base.interpolatedWith (lit, on);
        if (style == 3 && on > 0.0f)   // its own glow, shaped like the letters
            for (int dx = -2; dx <= 2; ++dx) for (int dy = -2; dy <= 2; ++dy)
            { if (dx == 0 && dy == 0) continue; g.setColour (juce::Colours::white.withAlpha (0.035f * on)); g.drawText (w, r.translated ((float) dx * 0.7f, (float) dy * 0.7f), juce::Justification::centred); }
        g.setColour (col); g.drawText (w, r, juce::Justification::centred);
        if (style == 2 && on > 0.0f) { g.setColour (juce::Colours::white.withAlpha (on)); g.fillEllipse (juce::Rectangle<float> (4, 4).withCentre ({ r.getCentreX(), r.getBottom() - 2 })); }
    };
    auto knob = [&] (juce::Graphics& g, juce::Point<float> c, float rr, float v, float hov, const juce::String& name, const juce::String& val, float textLift)
    {
        nightui::drawKnob (g, c, rr, v, C, hov, PI * 1.25f, PI * 2.75f);
        g.setColour (juce::Colours::white.withAlpha (0.45f + 0.4f * textLift)); g.setFont (body (12.0f)); g.drawText (name, juce::Rectangle<float> (120, 16).withCentre (c.translated (0, -rr - 16)), juce::Justification::centred);
        g.setColour (juce::Colours::white.withAlpha (0.8f + 0.2f * textLift)); g.setFont (body (14.0f + 1.0f * textLift, true)); g.drawText (val, juce::Rectangle<float> (120, 18).withCentre (c.translated (0, rr + 16)), juce::Justification::centred);
    };
    auto pointer = [&] (juce::Graphics& g, juce::Point<float> tip, float a)
    {
        if (a <= 0.01f) return;
        const float h = 15.0f; juce::Path p; p.startNewSubPath (tip); p.lineTo (tip.x, tip.y + h); p.lineTo (tip.x + h * 0.26f, tip.y + h * 0.75f); p.lineTo (tip.x + h * 0.44f, tip.y + h * 1.08f);
        p.lineTo (tip.x + h * 0.58f, tip.y + h * 1.0f); p.lineTo (tip.x + h * 0.42f, tip.y + h * 0.7f); p.lineTo (tip.x + h * 0.72f, tip.y + h * 0.7f); p.closeSubPath();
        g.setColour (juce::Colours::black.withAlpha (a)); g.fillPath (p); g.setColour (juce::Colours::white.withAlpha (a)); g.strokePath (p, juce::PathStrokeType (1.2f));
    };
    const char* names[] {
        "1  FX: 3 blocks, bottom to top", "2  FX: 3 blocks, top to bottom", "3  FX: 4 blocks, bottom to top", "4  FX: 4 blocks, top to bottom",
        "5  FX: 3 blocks as steps, climbing", "6  FX: 4 steps, each rising as it fades in", "7  FX: in from the bottom, out from the bottom", "8  FX: a light walking up 4 steps",
        "9  words: the chosen one bright white", "10  words: the chosen one in its colour", "11  words: bright white + a small dot", "12  words: white with a glow of its own letters",
        "13  knob grows 8% and brightens on hover", "14  knob grows with a little bounce", "15  knob grows, its name and value light up", "16  knob grows more while you turn it",
        "17  Stitch chosen: the seam keeps sliding", "18  Blend chosen: the scan keeps moving", "19  FX chosen: the stairs keep building", "20  Advanced on: twinkling the whole time" };
    const int cols = 5, rows = 4, cw = 290, ch = 200, W = 20 + cols * (cw + 10) + 10, H = 64 + rows * (ch + 10) + 10;
    auto drawCell = [&] (juce::Graphics& g, int idx, juce::Rectangle<float> cell, double t)
    {
        g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (cell, 14.0f);
        const auto stage = cell.withTrimmedBottom (36).reduced (16);
        const float hv = hoverAmt (t);
        if (idx < 8)
        {
            const auto ic = juce::Rectangle<float> (96, 96).withCentre (stage.getCentre());
            const int n = (idx == 2 || idx == 3 || idx == 5 || idx == 7) ? 4 : 3;
            const bool up = idx != 1 && idx != 3;
            stairs (g, ic, t, n, up, idx == 4 || idx == 5 || idx == 7, idx == 5, idx == 6 ? 1 : (idx == 7 ? 2 : 0));
        }
        else if (idx < 12)
        {
            // Soft clip / Normalize / Off: the chosen one moves along every 2 s; the pointer hovers the next one
            const juce::StringArray w { "Soft clip", "Normalize", "Off" };
            const int chosen = (int) (t / 2.0) % 3;
            float x = stage.getCentreX() - 130;
            const float ws[] { 92, 100, 48 };
            for (int i = 0; i < 3; ++i)
            {
                const float since = (float) std::fmod (t, 2.0);
                const float on = i == chosen ? (float) ease (since / 0.25) : (i == (chosen + 2) % 3 ? (float) (1.0 - ease (since / 0.25)) : 0.0f);
                const float hov = i == (chosen + 1) % 3 ? (float) ease ((since - 0.8) / 0.2) * (float) (1.0 - ease ((since - 1.8) / 0.15)) : 0.0f;
                litWord (g, { x, stage.getCentreY() - 14, ws[i], 28 }, w[i], on, hov, idx - 8);
                x += ws[i] + 12;
            }
        }
        else if (idx < 16)
        {
            const auto c = stage.getCentre().translated (0, 4);
            float grow = 1.0f + 0.08f * hv, v = 0.62f, lift = 0.0f;
            if (idx == 13) { const double u = juce::jlimit (0.0, 1.0, (t - 1.0) / 0.45); const float sp = (float) (1.0 - std::exp (-u * 6.0) * std::cos (u * 11.0)); grow = 1.0f + 0.1f * sp * (float) (1.0 - ease ((t - 4.6) / 0.25)); if (t < 1.0) grow = 1.0f; }
            if (idx == 14) lift = hv;
            if (idx == 15)
            {   // turning it from 2 s to 4 s: it grows a bit more while held
                const float held = (float) (ease ((t - 2.0) / 0.2) * (1.0 - ease ((t - 4.0) / 0.2)));
                grow = 1.0f + 0.08f * hv + 0.07f * held; lift = juce::jmax (hv * 0.5f, held);
                v = 0.62f - 0.3f * (float) std::sin (juce::jlimit (0.0, 1.0, (t - 2.0) / 2.0) * PI);
            }
            if (idx == 12) lift = hv * 0.4f;
            knob (g, c, 26.0f * grow, v, hv, "Output", juce::String (-24.0f + 30.0f * v, 1) + " dB", lift);
            pointer (g, c.translated (8 + 60 * (1 - hv), 6 + 30 * (1 - hv)), juce::jmax (hv, 0.0f));
        }
        else
        {
            // the chosen tab in the top bar: its icon never stops, its word lit (no box behind it)
            const int icons[] { nightui::stitch, nightui::blend, nightui::fx, nightui::advanced };
            const char* words[] { "Stitch", "Blend", "FX", "Advanced" };
            const int k = idx - 16;
            const auto ir = juce::Rectangle<float> (44, 36).withCentre (stage.getCentre().translated (-46, 0));
            const double tt = t + 0.001;
            if (k == 2) stairs (g, ir.withSizeKeepingCentre (34, 34), tt, 3, true, false, false, 0);
            else nightui::drawIcon (g, ir, icons[k], C.brighter (0.3f), k == 3 ? std::fmod (tt, 9.0) + 0.3 : tt);
            litWord (g, { ir.getRight() + 6, ir.getCentreY() - 14, 100, 28 }, words[k], 1.0f, 0.0f, 0);
        }
        g.setColour (juce::Colours::white.withAlpha (0.75f)); g.setFont (body (12.0f, true));
        g.drawFittedText (names[idx], cell.withTop (cell.getBottom() - 34).reduced (8, 2).toNearestInt(), juce::Justification::centred, 2);
    };
    auto drawAll = [&] (juce::Graphics& g, double t)
    {
        g.fillAll (juce::Colour (0xff050506));
        g.setColour (juce::Colours::white); g.setFont (heading (22.0f));
        g.drawText ("V11 animation ideas: FX stairs, words that light themselves (no backlight), knobs that grow, tabs that keep moving", 20, 16, W - 40, 30, juce::Justification::left);
        for (int i = 0; i < 20; ++i) drawCell (g, i, juce::Rectangle<float> (20.0f + (i % cols) * (cw + 10), 64.0f + (i / cols) * (ch + 10), (float) cw, (float) ch), t);
    };
    {   // the sheet (JPEG): a moment mid-way, everything showing
        juce::Image im (juce::Image::RGB, W * 2, H * 2, true);
        juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f));
        drawAll (g, 1.9);
        auto f = dir.getChildFile ("V11 animation ideas.jpg"); f.deleteFile(); juce::FileOutputStream o (f); juce::JPEGImageFormat jp; jp.setQuality (0.92f); jp.writeImageToStream (im, o);
    }
    auto fdir = dir.getChildFile ("frames"); fdir.createDirectory();
    const int nf = (int) (period * 30);
    for (int fi = 0; fi < nf; ++fi)
    {
        juce::Image im (juce::Image::RGB, W, H, true);
        juce::Graphics g (im);
        drawAll (g, fi / 30.0);
        auto f = fdir.getChildFile ("f_" + juce::String (fi).paddedLeft ('0', 4) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat p; p.writeImageToStream (im, o);
    }
    std::cout << "v11 anims -> " << dir.getFullPathName() << std::endl;
    return 0;
}

// ---- V11: 12 fresh layouts for the controls around the same three windows (no "Sound A/B/Combined" words) ----
static int layoutIdeas (const juce::String& baseFile, const juce::String& outDir)
{
    using namespace ss::ui;
    juce::ScopedJuceInitialiser_GUI gui;
    nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4);
    const float PI = juce::MathConstants<float>::pi;
    const auto colA = juce::Colour (0xffe4574e), colB = juce::Colour (0xff5fb3d9), colC = juce::Colour (0xffb466e0);
    auto base = juce::ImageFileFormat::loadFrom (juce::File (baseFile));
    if (! base.isValid()) { std::cout << "no base" << std::endl; return 1; }
    juce::File dir (outDir); dir.createDirectory();
    const auto W = juce::Colours::white;
    auto bgAt = [&] (int x, int y) { return base.getPixelAt (x * 2, y * 2); };
    const auto bgTop = bgAt (255, 25), bgHead = bgAt (720, 75), bgComb = bgAt (720, 530), bgBot = bgAt (480, 870);

    auto text = [&] (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float size, juce::Colour c, juce::Justification j = juce::Justification::centredLeft, bool med = false)
    { g.setColour (c); g.setFont (body (size, med)); g.drawText (s, r, j, false); };
    auto textW = [&] (const juce::String& s, float size, bool med = false) { return juce::GlyphArrangement::getStringWidth (body (size, med), s); };
    // a long name shows as much as fits and fades out (hover slides the rest out, as approved)
    auto name = [&] (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float size, juce::Colour c, juce::Colour bg, juce::Justification j = juce::Justification::centredLeft)
    {
        const float w = textW (s, size, true);
        if (w <= r.getWidth()) { text (g, s, r, size, c, j, true); return; }
        { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (r.toNearestInt()); text (g, s, r.withWidth (w + 4), size, c, juce::Justification::centredLeft, true); }
        juce::ColourGradient gr (bg.withAlpha (0.0f), r.getRight() - 46, 0, bg, r.getRight(), 0, false);
        g.setGradientFill (gr); g.fillRect (r.withLeft (r.getRight() - 46));
    };
    // #10: hovered = white, chosen = its colour, the rest quiet; no box, no glow behind
    auto choices = [&] (juce::Graphics& g, juce::StringArray w, int on, float x, float cy, float size, juce::Colour c, float gap = 14.0f)
    {
        for (int i = 0; i < w.size(); ++i)
        {
            const float ww = textW (w[i], size, true);
            text (g, w[i], { x, cy - 10, ww + 2, 20 }, size, i == on ? c.brighter (0.25f) : W.withAlpha (0.42f), juce::Justification::centredLeft, true);
            x += ww + gap;
        }
        return x - gap;
    };
    auto choicesWidth = [&] (juce::StringArray w, float size, float gap = 14.0f) { float x = 0; for (auto& s : w) x += textW (s, size, true) + gap; return x - gap; };
    auto stroke = [&] (juce::Graphics& g, const juce::Path& p, juce::Colour c, float th = 1.6f) { g.setColour (c); g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
    const auto ic = W.withAlpha (0.62f);
    // small line icons, 18 px box centred at c
    auto icon = [&] (juce::Graphics& g, const juce::String& k, juce::Point<float> c, juce::Colour col)
    {
        juce::Path p; const float s = 8.0f;
        if (k == "folder") { p.startNewSubPath (c.x - s, c.y + s * 0.8f); p.lineTo (c.x - s, c.y - s * 0.6f); p.lineTo (c.x - s * 0.3f, c.y - s * 0.6f); p.lineTo (c.x, c.y - s * 0.25f); p.lineTo (c.x + s, c.y - s * 0.25f); p.lineTo (c.x + s, c.y + s * 0.8f); p.closeSubPath(); }
        else if (k == "drag") { p.startNewSubPath (c.x - s, c.y); p.lineTo (c.x - s, c.y + s); p.lineTo (c.x + s, c.y + s); p.lineTo (c.x + s, c.y); p.startNewSubPath (c.x, c.y + s * 0.35f); p.lineTo (c.x, c.y - s); p.startNewSubPath (c.x - s * 0.45f, c.y - s * 0.5f); p.lineTo (c.x, c.y - s); p.lineTo (c.x + s * 0.45f, c.y - s * 0.5f); }
        else if (k == "polarity") { p.addEllipse (juce::Rectangle<float> (s * 1.6f, s * 1.6f).withCentre (c)); p.startNewSubPath (c.x - s, c.y + s); p.lineTo (c.x + s, c.y - s); }
        else if (k == "reverse") { for (int i = 0; i <= 24; ++i) { const float x = c.x - s + 2 * s * i / 24.0f, y = c.y + 2.5f + std::sin (i / 24.0f * PI * 2) * s * 0.4f; i ? p.lineTo (x, y) : p.startNewSubPath (x, y); }
                                   p.startNewSubPath (c.x + s * 0.6f, c.y - s * 0.6f); p.lineTo (c.x - s * 0.8f, c.y - s * 0.6f); p.startNewSubPath (c.x - s * 0.4f, c.y - s); p.lineTo (c.x - s * 0.8f, c.y - s * 0.6f); p.lineTo (c.x - s * 0.4f, c.y - s * 0.2f); }
        else if (k == "minus") { p.startNewSubPath (c.x - s * 0.7f, c.y); p.lineTo (c.x + s * 0.7f, c.y); }
        else if (k == "plus") { p.startNewSubPath (c.x - s * 0.7f, c.y); p.lineTo (c.x + s * 0.7f, c.y); p.startNewSubPath (c.x, c.y - s * 0.7f); p.lineTo (c.x, c.y + s * 0.7f); }
        else if (k == "more") { for (int i = -1; i <= 1; ++i) { g.setColour (col); g.fillEllipse (juce::Rectangle<float> (3.4f, 3.4f).withCentre (c.translated (i * 6.0f, 0))); } return; }
        else if (k == "play") { juce::Path t; t.addTriangle (c.x - s * 0.5f, c.y - s * 0.7f, c.x - s * 0.5f, c.y + s * 0.7f, c.x + s * 0.75f, c.y); g.setColour (col); g.fillPath (t); return; }
        else if (k == "down") { p.startNewSubPath (c.x - s * 0.5f, c.y - s * 0.25f); p.lineTo (c.x, c.y + s * 0.25f); p.lineTo (c.x + s * 0.5f, c.y - s * 0.25f); }
        else if (k == "auto") { // a pitch line finding its note
            for (int i = 0; i <= 20; ++i) { const float u = i / 20.0f, x = c.x - s + 2 * s * u, y = c.y + std::sin (u * PI * 3) * s * 0.55f * (1 - u); i ? p.lineTo (x, y) : p.startNewSubPath (x, y); }
            p.startNewSubPath (c.x + s * 0.3f, c.y); p.lineTo (c.x + s, c.y); }
        else if (k == "perc") { p.startNewSubPath (c.x - s, c.y + s * 0.6f); p.lineTo (c.x - s * 0.55f, c.y + s * 0.6f); p.lineTo (c.x - s * 0.3f, c.y - s); p.lineTo (c.x - s * 0.05f, c.y + s * 0.6f); p.lineTo (c.x + s, c.y + s * 0.6f); }
        else if (k == "loaded") { p.addEllipse (juce::Rectangle<float> (s * 0.9f, s * 0.9f).withCentre (c.translated (0, -s * 0.35f))); p.startNewSubPath (c.x, c.y + s * 0.1f); p.lineTo (c.x, c.y + s); }
        else if (k == "fork") { p.startNewSubPath (c.x - s * 0.45f, c.y - s); p.lineTo (c.x - s * 0.45f, c.y); p.quadraticTo (c.x - s * 0.45f, c.y + s * 0.4f, c.x, c.y + s * 0.4f); p.quadraticTo (c.x + s * 0.45f, c.y + s * 0.4f, c.x + s * 0.45f, c.y); p.lineTo (c.x + s * 0.45f, c.y - s); p.startNewSubPath (c.x, c.y + s * 0.4f); p.lineTo (c.x, c.y + s); }
        stroke (g, p, col);
    };
    auto icons = [&] (juce::Graphics& g, juce::StringArray ks, float x, float cy, float step = 28.0f) { for (auto& k : ks) { icon (g, k, { x + 9, cy }, ic); x += step; } return x; };
    auto iconsWidth = [&] (int n, float step = 28.0f) { return n * step - (step - 18); };
    auto knob = [&] (juce::Graphics& g, juce::Point<float> c, float r, float v, juce::Colour col) { nightui::drawKnob (g, c, r, v, col, 0.0f, PI * 1.25f, PI * 2.75f); };
    auto modeIcons = [&] (juce::Graphics& g, float x, float cy, juce::Colour col, int on) { const char* k[] { "auto", "perc", "loaded" }; for (int i = 0; i < 3; ++i) { icon (g, k[i], { x + 9, cy }, i == on ? col.brighter (0.25f) : W.withAlpha (0.38f)); x += 26; } return x; };

    struct Snd { juce::String nm, from, to, st; juce::Colour col; juce::Rectangle<float> card; };
    const Snd sA { "F1LTHY LUKRATIVE KICK AVALANCHE", "A1", "C1", "-9.3 st", colA, { 33, 50, 678, 57 } };
    const Snd sB { "808 - SKYCORE EXODiA", "C1", "C1", "+0.1 st", colB, { 729, 50, 678, 57 } };
    const juce::StringArray modes { "Auto", "Percussive", "As loaded" };
    const juce::String info = "Key C   A -9.3 st   B +0.1 st   seam 34.4 ms   peak -1.2 dB   6.60 s";
    const float cyH = 77.0f, cyC = 536.0f;
    const auto comb = juce::Rectangle<float> (33, 512, 1374, 48);

    auto header = [&] (juce::Graphics& g, int v, const Snd& s, bool isB)
    {
        auto r = s.card; const float L = r.getX(), R = r.getRight();
        const auto keyTxt = s.from + " \xe2\x86\x92 " + s.to;
        switch (v)
        {
            case 0: { // name leads; everything else tucked right
                knob (g, { L + 12, cyH }, 11, 0.5f, s.col);
                float rx = R - iconsWidth (3); icons (g, { "polarity", "folder", "drag" }, rx, cyH);
                rx -= 22 + textW (keyTxt, 13); text (g, keyTxt, { rx, cyH - 10, 80, 20 }, 13, W.withAlpha (0.55f));
                rx -= 22 + choicesWidth (modes, 13); choices (g, modes, 0, rx, cyH, 13, s.col);
                name (g, s.nm, { L + 34, cyH - 12, rx - L - 56, 24 }, 17, s.col, bgHead); break; }
            case 1: { // mirrored: names on the outside edges, tools meet in the middle
                if (! isB) { name (g, s.nm, { L, cyH - 12, 260, 24 }, 16, W.withAlpha (0.92f), bgHead);
                             float x = R - iconsWidth (3); icons (g, { "polarity", "folder", "drag" }, x, cyH);
                             x -= 20 + 26 * 3; modeIcons (g, x, cyH, s.col, 0); text (g, keyTxt, { x - 70, cyH - 10, 60, 20 }, 13, s.col, juce::Justification::centredRight); knob (g, { L + 290, cyH }, 11, 0.5f, s.col); }
                else { name (g, s.nm, { R - 260, cyH - 12, 260, 24 }, 16, W.withAlpha (0.92f), bgHead, juce::Justification::centredRight);
                       float x = icons (g, { "drag", "folder", "polarity" }, L, cyH); x += 2; x = modeIcons (g, x, cyH, s.col, 0);
                       text (g, keyTxt, { x + 10, cyH - 10, 60, 20 }, 13, s.col); knob (g, { R - 290, cyH }, 11, 0.5f, s.col); }
                break; }
            case 2: { // the note leads, big, in the sound's colour
                text (g, s.to, { L, cyH - 15, 40, 30 }, 24, s.col, juce::Justification::centredLeft, true);
                text (g, "from " + s.from + "  " + s.st, { L + 42, cyH - 2, 100, 14 }, 11, W.withAlpha (0.45f));
                text (g, "Auto", { L + 42, cyH - 15, 60, 14 }, 11, s.col.brighter (0.3f), juce::Justification::centredLeft, true);
                icon (g, "down", { L + 76, cyH - 8 }, W.withAlpha (0.45f));
                float rx = R - iconsWidth (3); icons (g, { "polarity", "folder", "drag" }, rx, cyH);
                knob (g, { rx - 26, cyH }, 11, 0.5f, s.col);
                name (g, s.nm, { L + 140, cyH - 12, rx - L - 190, 24 }, 16, W.withAlpha (0.9f), bgHead); break; }
            case 3: { // icons only, name centred
                knob (g, { L + 12, cyH }, 11, 0.5f, s.col); modeIcons (g, L + 36, cyH, s.col, 0);
                text (g, s.to, { L + 118, cyH - 10, 40, 20 }, 14, s.col, juce::Justification::centredLeft, true);
                name (g, s.nm, { r.getCentreX() - 160, cyH - 12, 320, 24 }, 16, W.withAlpha (0.92f), bgHead, juce::Justification::centred);
                icons (g, { "reverse", "polarity", "folder", "drag" }, R - iconsWidth (4), cyH); break; }
            case 4: { // two lines: name, then one quiet line of facts
                name (g, s.nm, { L, cyH - 20, 400, 22 }, 16, W.withAlpha (0.94f), bgHead);
                float x = L; x = choices (g, { "Auto" }, 0, x, cyH + 9, 12, s.col);
                text (g, "\xc2\xb7  " + keyTxt + "  " + s.st + "  \xc2\xb7  0.0 dB", { x + 8, cyH - 1, 240, 20 }, 12, W.withAlpha (0.45f));
                float rx = R - iconsWidth (3); icons (g, { "polarity", "folder", "drag" }, rx, cyH);
                knob (g, { rx - 28, cyH }, 12, 0.5f, s.col); break; }
            case 5: { // centred name, a cluster each side
                knob (g, { L + 12, cyH }, 11, 0.5f, s.col); choices (g, modes, 0, L + 34, cyH, 12, s.col, 12);
                name (g, s.nm, { r.getCentreX() - 110, cyH - 12, 220, 24 }, 15, s.col, bgHead, juce::Justification::centred);
                float rx = R - iconsWidth (3); icons (g, { "polarity", "folder", "drag" }, rx, cyH);
                text (g, keyTxt, { rx - 80, cyH - 10, 66, 20 }, 13, W.withAlpha (0.55f), juce::Justification::centredRight); break; }
            case 6: { // a thin volume line under the name, mode as one word with a chevron
                name (g, s.nm, { L, cyH - 18, 330, 22 }, 16, W.withAlpha (0.94f), bgHead);
                const float lx = L, lw = 150, ly = cyH + 11; g.setColour (W.withAlpha (0.12f)); g.fillRoundedRectangle (lx, ly - 1, lw, 2, 1);
                g.setColour (s.col); g.fillRoundedRectangle (lx, ly - 1, lw * 0.72f, 2, 1); g.fillEllipse (juce::Rectangle<float> (7, 7).withCentre ({ lx + lw * 0.72f, ly }));
                text (g, "0.0 dB", { lx + lw + 8, ly - 7, 60, 14 }, 11, W.withAlpha (0.45f));
                float rx = R - iconsWidth (3); icons (g, { "polarity", "folder", "drag" }, rx, cyH);
                text (g, keyTxt, { rx - 84, cyH - 10, 66, 20 }, 13, W.withAlpha (0.55f), juce::Justification::centredRight);
                text (g, "Auto", { rx - 160, cyH - 10, 50, 20 }, 13, s.col.brighter (0.25f), juce::Justification::centredRight, true);
                icon (g, "down", { rx - 102, cyH + 1 }, W.withAlpha (0.45f)); break; }
            case 7: { // one sentence, dots between
                float x = L; knob (g, { x + 12, cyH }, 11, 0.5f, s.col); x += 32;
                const float nw = juce::jmin (230.0f, textW (s.nm, 15, true)); name (g, s.nm, { x, cyH - 12, nw, 24 }, 15, W.withAlpha (0.92f), bgHead); x += nw + 10;
                text (g, "\xc2\xb7", { x, cyH - 10, 10, 20 }, 14, W.withAlpha (0.3f)); x += 14;
                x = choices (g, { "Auto" }, 0, x, cyH, 13, s.col); x += 10;
                text (g, "\xc2\xb7   " + keyTxt + "   " + s.st, { x, cyH - 10, 160, 20 }, 13, W.withAlpha (0.5f));
                icons (g, { "reverse", "polarity", "folder", "drag" }, R - iconsWidth (4), cyH); break; }
            case 8: { // the least: name + note, everything else behind "..."
                name (g, s.nm, { L, cyH - 12, 380, 24 }, 17, W.withAlpha (0.94f), bgHead);
                text (g, s.to, { R - 120, cyH - 10, 40, 20 }, 15, s.col, juce::Justification::centredRight, true);
                knob (g, { R - 58, cyH }, 11, 0.5f, s.col); icon (g, "more", { R - 10, cyH }, ic); break; }
            case 9: { // a colour dot instead of a title
                g.setColour (s.col); g.fillEllipse (juce::Rectangle<float> (9, 9).withCentre ({ L + 5, cyH }));
                name (g, s.nm, { L + 18, cyH - 12, 300, 24 }, 15, W.withAlpha (0.92f), bgHead);
                float rx = R - iconsWidth (3); icons (g, { "polarity", "folder", "drag" }, rx, cyH);
                knob (g, { rx - 28, cyH }, 11, 0.5f, s.col);
                float mx = rx - 58 - 26 * 3; modeIcons (g, mx, cyH, s.col, 0);
                text (g, s.to, { mx - 48, cyH - 10, 40, 20 }, 14, s.col, juce::Justification::centredRight, true); break; }
            case 10: { // big quiet name in colour, note as a superscript
                const float nw = juce::jmin (330.0f, textW (s.nm, 20, true)); name (g, s.nm, { L, cyH - 14, nw, 28 }, 20, s.col, bgHead);
                text (g, s.to, { L + nw + 6, cyH - 16, 40, 14 }, 11, W.withAlpha (0.6f), juce::Justification::centredLeft, true);
                float rx = R - iconsWidth (3, 24); icons (g, { "polarity", "folder", "drag" }, rx, cyH, 24);
                modeIcons (g, rx - 92, cyH, s.col, 0); knob (g, { rx - 112, cyH }, 10, 0.5f, s.col); break; }
            default: { // grouped by job: pitch | file | level
                float x = L; x = choices (g, modes, 0, x, cyH, 12, s.col, 11);
                text (g, keyTxt, { x + 14, cyH - 10, 70, 20 }, 12, W.withAlpha (0.55f));
                name (g, s.nm, { r.getCentreX() - 20, cyH - 12, 200, 24 }, 15, W.withAlpha (0.92f), bgHead, juce::Justification::centred);
                float rx = R - 26; knob (g, { rx + 14, cyH }, 11, 0.5f, s.col);
                icons (g, { "polarity", "folder", "drag" }, rx - 14 - iconsWidth (3), cyH); break; }
        }
    };
    auto combHeader = [&] (juce::Graphics& g, int v)
    {
        const float L = comb.getX(), R = comb.getRight(), cy = cyC;
        const juce::StringArray cm { "Auto", "As loaded" };
        auto tune = [&] (float x, float size = 14.0f) { text (g, "Tune to C", { x, cy - 10, 90, 20 }, size, W.withAlpha (0.85f), juce::Justification::centredLeft, true); icon (g, "down", { x + textW ("Tune to C", size, true) + 12, cy + 1 }, W.withAlpha (0.6f)); };
        auto preview = [&] (float x) { icon (g, "play", { x + 6, cy }, W.withAlpha (0.8f)); text (g, "Preview", { x + 18, cy - 10, 70, 20 }, 14, W.withAlpha (0.8f)); };
        switch (v % 6)
        {
            case 0: text (g, info, { L, cy - 10, 600, 20 }, 12, W.withAlpha (0.42f));
                    { float x = R - 80; preview (x); x -= 150; tune (x); x -= 24 + choicesWidth (cm, 14); choices (g, cm, 0, x, cy, 14, colC); } break;
            case 1: { // play in the middle, choices either side
                const float cx = comb.getCentreX(); g.setColour (colC.withAlpha (0.9f)); juce::Path t; t.addTriangle (cx - 6, cy - 9, cx - 6, cy + 9, cx + 10, cy); g.fillPath (t);
                choices (g, cm, 0, cx - 40 - choicesWidth (cm, 14), cy, 14, colC); tune (cx + 40);
                text (g, info, { L, cy - 10, 420, 20 }, 11, W.withAlpha (0.36f)); break; }
            case 2: { // tuning first, facts on the right
                float x = L; icon (g, "fork", { x + 9, cy }, colC); x += 26; tune (x); x += 130; choices (g, cm, 0, x, cy, 13, colC);
                text (g, info, { R - 560, cy - 10, 470, 20 }, 12, W.withAlpha (0.4f), juce::Justification::centredRight); preview (R - 80); break; }
            case 3: { // icons only
                float x = L; icon (g, "play", { x + 9, cy }, colC); x += 32; icon (g, "fork", { x + 9, cy }, ic);
                text (g, "C", { x + 22, cy - 10, 20, 20 }, 14, W.withAlpha (0.85f), juce::Justification::centredLeft, true); icon (g, "down", { x + 42, cy + 1 }, W.withAlpha (0.5f));
                x += 64; choices (g, cm, 0, x, cy, 13, colC);
                text (g, info, { R - 520, cy - 10, 520, 20 }, 12, W.withAlpha (0.4f), juce::Justification::centredRight); break; }
            case 4: { // facts become the title line
                text (g, "C  \xc2\xb7  6.60 s  \xc2\xb7  seam 34.4 ms  \xc2\xb7  peak -1.2 dB", { L, cy - 11, 520, 22 }, 14, W.withAlpha (0.72f));
                float x = R - 80; preview (x); x -= 140; tune (x); x -= 20 + choicesWidth (cm, 13); choices (g, cm, 0, x, cy, 13, colC); break; }
            default: { // everything right, nothing left
                float x = R - 80; preview (x); x -= 140; tune (x); x -= 20 + choicesWidth (cm, 13); x = choices (g, cm, 0, x, cy, 13, colC) - choicesWidth (cm, 13);
                text (g, info, { x - 560, cy - 10, 520, 20 }, 12, W.withAlpha (0.38f), juce::Justification::centredRight); break; }
        }
    };
    // the top bar with the picks: chosen tab = icon + word in colour, no box; FX = the 3-block stairs (#2)
    auto fxStairs = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour col)
    {
        for (int i = 0; i < 3; ++i)
        {
            const float uh = r.getHeight() / 3.0f * 0.74f; const auto u = juce::Rectangle<float> (r.getX() + r.getWidth() * 0.1f, r.getY() + r.getHeight() / 3.0f * (i + 0.5f) - uh * 0.5f, r.getWidth() * 0.8f, uh);
            g.setColour (col); g.drawRoundedRectangle (u, 2.5f, 1.4f);
            g.fillEllipse (juce::Rectangle<float> (uh * 0.32f, uh * 0.32f).withCentre ({ u.getX() + u.getWidth() * 0.16f, u.getCentreY() }));
            g.drawLine (u.getX() + u.getWidth() * 0.34f, u.getCentreY(), u.getRight() - u.getWidth() * 0.1f, u.getCentreY(), 1.2f);
        }
    };
    auto topTabs = [&] (juce::Graphics& g, int chosen, int hovered, double tChosen, double tHover)
    {
        g.setColour (bgTop); g.fillRect (juce::Rectangle<float> (258, 2, 590, 51));
        const float iconX[] { 289, 402, 515, 607, 744 }, wordX[] { 314, 427, 540, 634, 768 };
        const char* words[] { "Stitch", "Blend", "FX", "Instrument", "Advanced" };
        const int ids[] { nightui::stitch, nightui::blend, nightui::fx, nightui::instrument, nightui::advanced };
        for (int i = 0; i < 5; ++i)
        {
            const bool on = i == chosen, hov = i == hovered;
            const auto col = (on || hov) ? colC.brighter (0.35f) : W.withAlpha (0.55f);
            const auto ir = juce::Rectangle<float> (34, 28).withCentre ({ iconX[i], 26 });
            const double t = on ? tChosen : (hov ? tHover : 0.0);
            if (i == 2) { if (t > 0) { // stairs building, top to bottom
                              const double cyc = std::fmod (t, 3.0);
                              juce::Graphics::ScopedSaveState ss (g);
                              for (int k = 0; k < 3; ++k) { const float a = (float) (juce::jlimit (0.0, 1.0, (cyc - k * 0.42) / 0.32) * (1.0 - juce::jlimit (0.0, 1.0, (cyc - 2.2) / 0.35)));
                                  g.saveState(); g.reduceClipRegion (ir.withY (ir.getY() + ir.getHeight() / 3.0f * k).withHeight (ir.getHeight() / 3.0f).toNearestInt()); fxStairs (g, ir.reduced (3, 2), col.withAlpha (juce::jmax (0.08f, a))); g.restoreState(); } }
                          else fxStairs (g, ir.reduced (3, 2), col); }
            else nightui::drawIcon (g, ir, ids[i], col, i == 4 && on ? std::fmod (t, 9.0) + 0.3 : t);
            text (g, words[i], { wordX[i], 14, 110, 24 }, 15.5f, (on || hov) ? colC.brighter (0.35f) : W.withAlpha (0.62f), juce::Justification::centredLeft, true);
        }
    };
    auto bottomOff = [&] (juce::Graphics& g)
    {
        g.setColour (bgBot); g.fillRect (juce::Rectangle<float> (245, 850, 226, 42));
        choices (g, { "Soft clip", "Normalize", "Off" }, 2, 272, 871, 15, colC, 26);
    };
    const char* titles[] { "1  Name leads, the rest tucked right", "2  Mirrored: names outside, tools meet in the middle", "3  The note leads", "4  Icons only, name centred",
                           "5  Two lines: name, then one quiet line", "6  Centred name, a cluster each side", "7  A thin volume line under the name", "8  One line with dots between",
                           "9  The least: name, note, and ...", "10  A colour dot, mode as icons", "11  Big name in colour, note as superscript", "12  Grouped: pitch | file | level" };
    juce::Array<juce::Image> outs;
    for (int v = 0; v < 12; ++v)
    {
        juce::Image im = base.createCopy();
        {
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f));
            topTabs (g, 0, -1, 1.3, 0.0);
            g.setColour (bgHead); g.fillRect (juce::Rectangle<float> (0, 49, 1440, 58));
            g.setColour (bgComb); g.fillRect (juce::Rectangle<float> (0, 508, 1440, 53));
            header (g, v, sA, false); header (g, v, sB, true); combHeader (g, v);
            bottomOff (g);
        }
        auto small = im.rescaled (1440, 900, juce::Graphics::highResamplingQuality);
        auto f = dir.getChildFile ("Layout " + juce::String (v + 1) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat png; png.writeImageToStream (small, o);
        outs.add (small);
    }
    {   // the sheet: 3 x 4, with titles
        const int tw = 720, th = 450, cols = 3, Wd = 24 + cols * (tw + 24), Hd = 80 + 4 * (th + 60);
        juce::Image sh (juce::Image::RGB, Wd, Hd, true); juce::Graphics g (sh); g.fillAll (juce::Colour (0xff050506));
        text (g, "12 layout ideas: same windows, same top and bottom bars; new placements for the controls between them", { 24, 20, (float) Wd - 48, 36 }, 24, W);
        for (int v = 0; v < 12; ++v)
        {
            const int x = 24 + (v % cols) * (tw + 24), y = 80 + (v / cols) * (th + 60);
            g.drawImage (outs[v], juce::Rectangle<float> ((float) x, (float) y, (float) tw, (float) th));
            text (g, titles[v], { (float) x, (float) y + th + 8, (float) tw, 28 }, 18, W.withAlpha (0.85f), juce::Justification::centredLeft, true);
        }
        auto f = dir.getChildFile ("Layout ideas sheet.jpg"); f.deleteFile(); juce::FileOutputStream o (f); juce::JPEGImageFormat jp; jp.setQuality (0.9f); jp.writeImageToStream (sh, o);
    }
    {   // GIF frames: the pointer walks across the tabs; hovered = icon moves + icon/word go purple; click Blend
        auto fdir = dir.getChildFile ("tabframes"); fdir.createDirectory();
        const auto crop = juce::Rectangle<int> (230 * 2, 0, 640 * 2, 52 * 2);
        const float ptsX[] { 289, 402, 515, 607, 744 };
        const int nf = 30 * 9;
        for (int fi = 0; fi < nf; ++fi)
        {
            const double t = fi / 30.0;
            // 0-1 rest, then hover each tab 1.2 s; at 4.0 s (on Blend second time) click
            int hov = -1; double th = 0.0; float px = 860, py = 60;
            const double seq[] { 1.0, 2.2, 3.4, 4.6, 5.8, 7.0 };
            const int order[] { 1, 2, 3, 4, 1 };
            for (int k = 0; k < 5; ++k) if (t >= seq[k] && t < seq[k + 1]) { hov = order[k]; th = t - seq[k]; px = ptsX[order[k]] + 30; py = 30; }
            const bool clicked = t >= 6.3;
            const int chosen = clicked ? 1 : 0;
            if (clicked && hov == 1) hov = -1;
            if (t >= 7.0) { px = 860; py = 60; }
            juce::Image im = base.createCopy();
            {
                juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f));
                topTabs (g, chosen, hov == chosen ? -1 : hov, clicked ? t - 6.3 + 0.01 : t + 0.01, th + 0.01);
                if (clicked && t < 6.45) { g.setColour (W.withAlpha (0.25f)); g.drawEllipse (juce::Rectangle<float> (26, 26).withCentre ({ px, py }), 1.5f); }
                juce::Path p; const float h = 15; p.startNewSubPath (px, py); p.lineTo (px, py + h); p.lineTo (px + h * 0.26f, py + h * 0.75f); p.lineTo (px + h * 0.44f, py + h * 1.08f);
                p.lineTo (px + h * 0.58f, py + h); p.lineTo (px + h * 0.42f, py + h * 0.7f); p.lineTo (px + h * 0.72f, py + h * 0.7f); p.closeSubPath();
                g.setColour (juce::Colours::black); g.fillPath (p); g.setColour (W); g.strokePath (p, juce::PathStrokeType (1.2f));
            }
            auto fr = im.getClippedImage (crop);
            auto f = fdir.getChildFile ("f_" + juce::String (fi).paddedLeft ('0', 4) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat png; png.writeImageToStream (fr, o);
        }
    }
    std::cout << "layouts -> " << dir.getFullPathName() << std::endl;
    return 0;
}

// ---- V11 round 2: 20 mockups. Taller combined window (its header row is gone), facts under the ruler,
//      tuning in the bottom bar, sliders instead of knobs, export without a button behind it ----
static int layoutIdeas2 (const juce::String& baseFile, const juce::String& outDir)
{
    using namespace ss::ui;
    juce::ScopedJuceInitialiser_GUI gui;
    nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4);
    const float PI = juce::MathConstants<float>::pi;
    const auto colA = juce::Colour (0xffe4574e), colB = juce::Colour (0xff5fb3d9), colC = juce::Colour (0xffb466e0);
    soundColours().a = colA; soundColours().b = colB; soundColours().c = colC;
    auto base = juce::ImageFileFormat::loadFrom (juce::File (baseFile));
    if (! base.isValid()) return 1;
    juce::File dir (outDir); dir.createDirectory();
    const auto W = juce::Colours::white;
    const juce::String dot = juce::String::fromUTF8 ("   \xc2\xb7   ");
    auto px = [&] (int x, int y) { return base.getPixelAt (x * 2, y * 2); };
    const auto bgTop = px (255, 25), bgHead = px (720, 75), bgPage = px (720, 898), bgBar = px (600, 850), bgCard = px (260, 572);

    auto text = [&] (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float size, juce::Colour c, juce::Justification j = juce::Justification::centredLeft, bool med = false)
    { g.setColour (c); g.setFont (body (size, med)); g.drawText (s, r, j, false); };
    auto textW = [&] (const juce::String& s, float size, bool med = false) { return juce::GlyphArrangement::getStringWidth (body (size, med), s); };
    auto name = [&] (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float size, juce::Colour c, juce::Colour bg, juce::Justification j = juce::Justification::centredLeft)
    {
        const float w = textW (s, size, true);
        if (w <= r.getWidth()) { text (g, s, r, size, c, j, true); return juce::jmin (w, r.getWidth()); }
        { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (r.toNearestInt()); text (g, s, r.withWidth (w + 4), size, c, juce::Justification::centredLeft, true); }
        juce::ColourGradient gr (bg.withAlpha (0.0f), r.getRight() - 46, 0, bg, r.getRight(), 0, false); g.setGradientFill (gr); g.fillRect (r.withLeft (r.getRight() - 46));
        return r.getWidth();
    };
    auto choicesWidth = [&] (juce::StringArray w, float size, float gap) { float x = 0; for (auto& s : w) x += textW (s, size, true) + gap; return x - gap; };
    auto choices = [&] (juce::Graphics& g, juce::StringArray w, int on, float x, float cy, float size, juce::Colour c, float gap)
    {
        for (int i = 0; i < w.size(); ++i) { const float ww = textW (w[i], size, true);
            text (g, w[i], { x, cy - 10, ww + 2, 20 }, size, i == on ? c.brighter (0.25f) : W.withAlpha (0.42f), juce::Justification::centredLeft, true); x += ww + gap; }
    };
    auto stroke = [&] (juce::Graphics& g, const juce::Path& p, juce::Colour c, float th = 1.6f) { g.setColour (c); g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
    const auto ic = W.withAlpha (0.66f);
    auto sine = [&] (float x0, float x1, float cy, float amp, float sign) { juce::Path p; for (int i = 0; i <= 28; ++i) { const float u = i / 28.0f, x = x0 + (x1 - x0) * u, y = cy - sign * std::sin (u * PI * 2) * amp; i ? p.lineTo (x, y) : p.startNewSubPath (x, y); } return p; };
    auto icon = [&] (juce::Graphics& g, const juce::String& k, juce::Point<float> c)
    {
        const float s = 9.0f; juce::Path p;
        if (k == "polarity") { stroke (g, sine (c.x - s, c.x + s, c.y, s * 0.55f, 1), ic); stroke (g, sine (c.x - s, c.x + s, c.y, s * 0.55f, -1), W.withAlpha (0.3f)); return; }
        if (k == "folder") { p.startNewSubPath (c.x - s, c.y + s * 0.8f); p.lineTo (c.x - s, c.y - s * 0.7f); p.lineTo (c.x - s * 0.3f, c.y - s * 0.7f); p.lineTo (c.x, c.y - s * 0.4f); p.lineTo (c.x + s, c.y - s * 0.4f); p.lineTo (c.x + s, c.y + s * 0.8f); p.closeSubPath(); stroke (g, p, ic);
                             juce::Path w; const float hs[] { 0.2f, 0.45f, 0.75f, 0.4f, 0.6f, 0.25f }; for (int i = 0; i < 6; ++i) { const float x = c.x - s * 0.55f + i * s * 0.22f, h = hs[i] * s * 0.55f; w.startNewSubPath (x, c.y + s * 0.22f - h); w.lineTo (x, c.y + s * 0.22f + h); }
                             stroke (g, w, ic, 1.3f); return; }
        if (k == "drag") { p.startNewSubPath (c.x - s, c.y); p.lineTo (c.x - s, c.y + s); p.lineTo (c.x + s, c.y + s); p.lineTo (c.x + s, c.y); p.startNewSubPath (c.x, c.y + s * 0.35f); p.lineTo (c.x, c.y - s);
                           p.startNewSubPath (c.x - s * 0.45f, c.y - s * 0.5f); p.lineTo (c.x, c.y - s); p.lineTo (c.x + s * 0.45f, c.y - s * 0.5f); stroke (g, p, ic); return; }
        if (k == "down") { p.startNewSubPath (c.x - 4, c.y - 2); p.lineTo (c.x, c.y + 2); p.lineTo (c.x + 4, c.y - 2); stroke (g, p, W.withAlpha (0.55f), 1.4f); return; }
        if (k == "play") { p.addTriangle (c.x - 4.5f, c.y - 6, c.x - 4.5f, c.y + 6, c.x + 6.5f, c.y); g.setColour (W.withAlpha (0.85f)); g.fillPath (p); return; }
    };
    auto tools = [&] (juce::Graphics& g, float x, float cy, bool reverse) { juce::StringArray k { "polarity", "folder", "drag" }; if (reverse) k = { "drag", "folder", "polarity" }; for (auto& s : k) { icon (g, s, { x + 10, cy }); x += 32; } };
    const float toolsW = 32 * 3 - 12;
    // layout 7's slider: a thin line, the filled part in colour, a dot at the value
    auto slider = [&] (juce::Graphics& g, float x, float cy, float w, float v, juce::Colour c)
    {
        g.setColour (W.withAlpha (0.12f)); g.fillRoundedRectangle (x, cy - 1, w, 2, 1);
        g.setColour (c); g.fillRoundedRectangle (x, cy - 1, w * v, 2, 1);
        g.setColour (c.brighter (0.3f)); g.fillEllipse (juce::Rectangle<float> (8, 8).withCentre ({ x + w * v, cy }));
    };
    // balance: from the middle, left = more hit (A), right = more body (B)
    auto balance = [&] (juce::Graphics& g, float x, float cy, float w, float v)
    {
        juce::ColourGradient gr (colA.withAlpha (0.55f), x, cy, colB.withAlpha (0.55f), x + w, cy, false); gr.addColour (0.5, W.withAlpha (0.1f));
        g.setGradientFill (gr); g.fillRoundedRectangle (x, cy - 1, w, 2, 1);
        g.setColour (W.withAlpha (0.35f)); g.fillRect (x + w * 0.5f - 0.5f, cy - 4, 1.0f, 8.0f);
        g.setColour (W); g.fillEllipse (juce::Rectangle<float> (8, 8).withCentre ({ x + w * v, cy }));
        text (g, "A", { x - 12, cy - 7, 10, 14 }, 10, colA, juce::Justification::centredLeft, true);
        text (g, "B", { x + w + 4, cy - 7, 10, 14 }, 10, colB, juce::Justification::centredLeft, true);
    };

    struct Snd { juce::String nm, key, st; juce::Colour col; float L, R; };
    const Snd sA { "F1LTHY LUKRATIVE KICK AVALANCHE", juce::String::fromUTF8 ("A1 \xe2\x86\x92 C1"), "-9.3 st", colA, 33, 711 };
    const Snd sB { "808 - SKYCORE EXODiA", juce::String::fromUTF8 ("C1 \xe2\x86\x92 C1"), "+0.1 st", colB, 729, 1407 };
    const float l1 = 66.0f, l2 = 90.0f, cyH = 77.0f;

    auto header = [&] (juce::Graphics& g, int h, const Snd& s, bool isB)
    {
        const float L = s.L, R = s.R;
        auto nameSup = [&] (float x, float maxW, juce::Justification j)   // name in its colour, the key small and raised after it (layout 11)
        {
            const float kw = textW (s.key, 10, true), nw = juce::jmin (textW (s.nm, 16, true), maxW - kw - 8);
            float nx = x; if (j == juce::Justification::centredRight) nx = x + maxW - nw - kw - 8; if (j == juce::Justification::centred) nx = x + (maxW - nw - kw - 8) * 0.5f;
            name (g, s.nm, { nx, l1 - 11, nw, 22 }, 16, s.col, bgHead);
            text (g, s.key, { nx + nw + 6, l1 - 14, kw + 2, 12 }, 10, W.withAlpha (0.6f), juce::Justification::centredLeft, true);
            return std::pair<float, float> (nx, nw + kw + 8);
        };
        auto volLine = [&] (float x, float w, bool withSt, juce::Justification j = juce::Justification::centredLeft)
        {
            const juce::String t = withSt ? "0.0 dB   " + s.st : "0.0 dB";
            const float tw = textW (t, 10.5f);
            if (j == juce::Justification::centredRight) { text (g, t, { x, l2 - 7, tw + 2, 14 }, 10.5f, W.withAlpha (0.45f)); slider (g, x + tw + 10, l2, w, 0.72f, s.col); }
            else { slider (g, x, l2, w, 0.72f, s.col); text (g, t, { x + w + 10, l2 - 7, tw + 4, 14 }, 10.5f, W.withAlpha (0.45f)); }
        };
        switch (h)
        {
            case 0: nameSup (L, R - L - toolsW - 40, juce::Justification::centredLeft); volLine (L, 150, true); tools (g, R - toolsW, cyH, false); break;
            case 1: { nameSup (L, R - L - toolsW - 40, juce::Justification::centredLeft);
                      slider (g, L, l2, 110, 0.72f, s.col);
                      text (g, "0.0 dB" + dot + s.key + dot + s.st, { L + 120, l2 - 7, 260, 14 }, 10.5f, W.withAlpha (0.45f));
                      tools (g, R - toolsW, cyH, false); break; }
            case 2: if (! isB) { nameSup (L, R - L - toolsW - 40, juce::Justification::centredLeft); volLine (L, 150, true); tools (g, R - toolsW, cyH, false); }
                    else { nameSup (L + toolsW + 40, R - L - toolsW - 40, juce::Justification::centredRight); volLine (R - 150 - textW ("0.0 dB   " + s.st, 10.5f) - 10, 150, true, juce::Justification::centredRight); tools (g, L, cyH, true); }
                    break;
            case 3: { const float cx = (L + R - toolsW) * 0.5f; nameSup (cx - 230, 460, juce::Justification::centred);
                      slider (g, cx - 80, l2, 160, 0.72f, s.col); text (g, "0.0 dB", { cx + 90, l2 - 7, 60, 14 }, 10.5f, W.withAlpha (0.45f));
                      tools (g, R - toolsW, cyH, false); break; }
            default: { // one row: name + key, then a long thin fader to the tools
                      const float kw = textW (s.key, 10, true), nw = juce::jmin (textW (s.nm, 16, true), 260.0f);
                      name (g, s.nm, { L, cyH - 11, nw, 22 }, 16, s.col, bgHead);
                      text (g, s.key, { L + nw + 6, cyH - 14, kw + 2, 12 }, 10, W.withAlpha (0.6f), juce::Justification::centredLeft, true);
                      const float fx = L + nw + kw + 30, fw = R - toolsW - 70 - fx;
                      slider (g, fx, cyH, fw, 0.72f, s.col); text (g, "0.0 dB", { fx + fw + 10, cyH - 7, 50, 14 }, 10.5f, W.withAlpha (0.45f));
                      tools (g, R - toolsW, cyH, false); break; }
        }
    };

    // bottom-bar groups
    struct Grp { float w; std::function<void (juce::Graphics&, float x, float cy)> draw; };
    const juce::StringArray outModes { "Soft clip", "Normalize", "Off" }, pitch { "Auto", "Percussive", "As loaded" };
    auto gBalance = [&] (float w) { return Grp { w + 30, [&, w] (juce::Graphics& g, float x, float cy) {
        text (g, "Balance", { x + 12, cy - 17, 60, 12 }, 10, W.withAlpha (0.45f)); text (g, "50 / 50", { x + 12 + w - 50, cy - 17, 50, 12 }, 10, W.withAlpha (0.7f), juce::Justification::centredRight);
        balance (g, x + 12, cy + 5, w, 0.5f); } }; };
    auto gOutput = [&] (float w) { return Grp { w, [&, w] (juce::Graphics& g, float x, float cy) {
        text (g, "Output", { x, cy - 17, 60, 12 }, 10, W.withAlpha (0.45f)); text (g, "-0.8 dB", { x + w - 50, cy - 17, 50, 12 }, 10, W.withAlpha (0.7f), juce::Justification::centredRight);
        slider (g, x, cy + 5, w, 0.66f, colC); } }; };
    auto gModes = [&] (float size) { return Grp { choicesWidth (outModes, size, 18), [&, size] (juce::Graphics& g, float x, float cy) { choices (g, outModes, 2, x, cy, size, colC, 18); } }; };
    auto gPitch = [&] (float size, bool previewWord) {
        const float cw = choicesWidth (pitch, size, 14), tw = textW ("Tune to C", size, true) + 18, pw = previewWord ? 20 + textW ("Preview", size) : 14;
        return Grp { cw + 26 + tw + 22 + pw, [&, size, cw, tw, previewWord] (juce::Graphics& g, float x, float cy) {
            choices (g, pitch, 0, x, cy, size, colC, 14); x += cw + 26;
            text (g, "Tune to C", { x, cy - 10, tw, 20 }, size, W.withAlpha (0.88f), juce::Justification::centredLeft, true); icon (g, "down", { x + tw - 6, cy + 1 }); x += tw + 22;
            icon (g, "play", { x + 6, cy }); if (previewWord) text (g, "Preview", { x + 18, cy - 10, 70, 20 }, size, W.withAlpha (0.85f)); } }; };
    auto gName = [&] (float w) { return Grp { w + 56, [&, w] (juce::Graphics& g, float x, float cy) {
        g.setColour (juce::Colour (0xff050507)); g.fillRoundedRectangle (x, cy - 16, w, 32, 8);
        text (g, "Sound Stitch 01", { x, cy - 10, w, 20 }, 14, W.withAlpha (0.95f), juce::Justification::centred, true);
        text (g, "Auto", { x + w + 14, cy - 10, 44, 20 }, 13, W.withAlpha (0.45f), juce::Justification::centredLeft, true); } }; };
    auto gDrag = [&]() { return Grp { 34 + textW ("Drag to DAW", 14, true), [&] (juce::Graphics& g, float x, float cy) {
        nightui::drawIcon (g, juce::Rectangle<float> (30, 30).withCentre ({ x + 14, cy }), nightui::dragDaw, W.withAlpha (0.85f), 0.0);
        text (g, "Drag to DAW", { x + 34, cy - 10, 110, 20 }, 14, W.withAlpha (0.9f), juce::Justification::centredLeft, true); } }; };
    auto gExport = [&]() { return Grp { 76 + textW ("Export", 16, true), [&] (juce::Graphics& g, float x, float cy) {   // no button behind it: the icon and word lit
        nightui::drawIcon (g, juce::Rectangle<float> (64, 34).withCentre ({ x + 30, cy }), nightui::exportLong, colC.brighter (0.3f), 0.0);
        text (g, "Export", { x + 70, cy - 11, 80, 22 }, 16, colC.brighter (0.35f), juce::Justification::centredLeft, true); } }; };
    auto gStack = [&] (float w) { return Grp { w + 110, [&, w] (juce::Graphics& g, float x, float cy) {   // balance over output, one tight block
        text (g, "Balance", { x, cy - 19, 54, 12 }, 10, W.withAlpha (0.45f)); balance (g, x + 66, cy - 13, w, 0.5f); text (g, "50 / 50", { x + 66 + w + 18, cy - 19, 50, 12 }, 10, W.withAlpha (0.7f));
        text (g, "Output", { x, cy + 6, 54, 12 }, 10, W.withAlpha (0.45f)); slider (g, x + 66, cy + 12, w, 0.66f, colC); text (g, "-0.8 dB", { x + 66 + w + 18, cy + 6, 50, 12 }, 10, W.withAlpha (0.7f)); } }; };
    auto row = [&] (juce::Graphics& g, std::vector<Grp> gs, float x0, float x1, float cy)
    {
        float sum = 0; for (auto& q : gs) sum += q.w;
        const float gap = gs.size() > 1 ? (x1 - x0 - sum) / (float) (gs.size() - 1) : 0.0f;
        if (gap < 10) std::cout << "  tight row: gap " << gap << std::endl;
        float x = x0; for (auto& q : gs) { q.draw (g, x, cy); x += q.w + gap; }
    };

    const juce::String infoFull = "Key C" + dot + "A -9.3 st" + dot + "B +0.1 st" + dot + "seam 34.4 ms" + dot + "peak -1.2 dB" + dot + "6.60 s";
    const juce::String infoShort = "C" + dot + "6.60 s" + dot + "peak -1.2 dB";
    const char* hNames[] { "Name + raised key, volume line under", "Name + raised key, one small facts line", "Mirrored: B's name on the right", "Centred name", "One row: name, key, long fader" };
    const char* bNames[] { "bottom bar in one row", "bottom bar in two rows", "bottom bar turned around, tuning under the window", "bottom bar with stacked sliders" };

    juce::Array<juce::Image> outs; juce::StringArray titles;
    for (int v = 0; v < 20; ++v)
    {
        const int h = v / 4, b = v % 4;
        const float barTop = 874.0f, barH = b == 1 ? 92.0f : (b == 3 ? 58.0f : 52.0f), H = barTop + barH + 8;
        juce::Image im (juce::Image::RGB, 2880, (int) (H * 2), true);
        {
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f));
            g.fillAll (bgPage);
            g.drawImage (base, 0, 0, 1440, 514, 0, 0, 2880, 1028);                       // top bar + the two windows, as they are
            g.drawImage (base, 0, 514, 1440, 324, 0, 1124, 2880, 516);                  // the combined window, taller (its header row is gone)
            g.drawImage (base, 0, 840, 1440, 15, 0, 1642, 2880, 30);                    // the time ruler
            g.setColour (bgCard); g.fillRect (juce::Rectangle<float> (106, 516, 240, 24));
            text (g, "SEAM 34.4 ms  |  crossfade 4.0 ms", { 112, 518, 240, 18 }, 11, colC.brighter (0.2f));
            // facts, small, under the ruler
            const int info = v % 3;
            if (b != 2) text (g, info == 2 ? infoShort : infoFull, { 34, 857, 700, 14 }, 10.5f, W.withAlpha (0.38f), info == 1 ? juce::Justification::centredLeft : juce::Justification::centredLeft);
            else        text (g, info == 2 ? infoShort : infoFull, { 34, 857, 700, 14 }, 10.5f, W.withAlpha (0.38f));
            // top bar: chosen tab = icon in its own colours (A red / B blue for Stitch), word lit; no box
            g.setColour (bgTop); g.fillRect (juce::Rectangle<float> (258, 2, 590, 51));
            {
                const float iconX[] { 289, 402, 515, 607, 744 }, wordX[] { 314, 427, 540, 634, 768 };
                const char* words[] { "Stitch", "Blend", "FX", "Instrument", "Advanced" };
                const int ids[] { nightui::stitch, nightui::blend, nightui::fx, nightui::instrument, nightui::advanced };
                for (int i = 0; i < 5; ++i)
                {
                    const auto ir = juce::Rectangle<float> (36, 28).withCentre ({ iconX[i], 26 });
                    if (i == 2) { for (int k = 0; k < 3; ++k) { const float uh = 6.2f; const auto u = juce::Rectangle<float> (ir.getX() + 6, ir.getY() + 3 + k * 8.0f, ir.getWidth() - 12, uh);
                                      g.setColour (W.withAlpha (0.55f)); g.drawRoundedRectangle (u, 2.0f, 1.3f); g.fillEllipse (juce::Rectangle<float> (2.4f, 2.4f).withCentre ({ u.getX() + 4, u.getCentreY() })); g.drawLine (u.getX() + 8, u.getCentreY(), u.getRight() - 3, u.getCentreY(), 1.1f); } }
                    else nightui::drawIcon (g, ir, ids[i], i == 0 ? W : W.withAlpha (0.55f), i == 0 ? 1.3 : 0.0);
                    text (g, words[i], { wordX[i], 14, 110, 24 }, 15.5f, i == 0 ? colC.brighter (0.35f) : W.withAlpha (0.62f), juce::Justification::centredLeft, true);
                }
            }
            g.setColour (bgHead); g.fillRect (juce::Rectangle<float> (0, 49, 1440, 58));
            header (g, h, sA, false); header (g, h, sB, true);
            // bottom bar
            g.setColour (bgBar); g.fillRoundedRectangle (8, barTop, 1424, barH, 10);
            const float cy = barTop + barH * 0.5f;
            if (b == 0) row (g, { gBalance (110), gOutput (100), gModes (13), gPitch (13, false), gName (170), gDrag(), gExport() }, 26, 1414, cy);
            else if (b == 1) { row (g, { gPitch (14, true), gModes (14) }, 30, 1410, barTop + 26);
                               g.setColour (W.withAlpha (0.06f)); g.fillRect (30.0f, barTop + 46, 1380.0f, 1.0f);
                               row (g, { gBalance (150), gOutput (140), gName (220), gDrag(), gExport() }, 26, 1414, barTop + 70); }
            else if (b == 2) { row (g, { gName (200), gDrag(), gBalance (120), gOutput (110), gModes (13), gExport() }, 26, 1414, cy);
                               auto p = gPitch (12, true); p.draw (g, 1407 - p.w, 864); }
            else row (g, { gStack (120), gModes (13), gPitch (13, true), gName (170), gDrag(), gExport() }, 26, 1414, cy);
        }
        juce::String t = juce::String (v + 1) + "  " + hNames[h] + "; " + bNames[b];
        titles.add (t);
        auto small = im.rescaled (1440, (int) H, juce::Graphics::highResamplingQuality);
        auto f = dir.getChildFile ("Mockup " + juce::String (v + 1) + ".jpg"); f.deleteFile(); juce::FileOutputStream o (f); juce::JPEGImageFormat jp; jp.setQuality (0.93f); jp.writeImageToStream (small, o);
        outs.add (small);
        std::cout << t << std::endl;
    }
    {   // the sheet
        const int tw = 560, cols = 4, Wd = 24 + cols * (tw + 24); int Hd = 80; juce::Array<int> rowH;
        for (int r = 0; r < 5; ++r) { int mh = 0; for (int c = 0; c < cols; ++c) mh = juce::jmax (mh, outs[r * cols + c].getHeight() * tw / 1440); rowH.add (mh); Hd += mh + 56; }
        juce::Image sh (juce::Image::RGB, Wd, Hd, true); juce::Graphics g (sh); g.fillAll (juce::Colour (0xff050506));
        text (g, "20 mockups: 5 header styles (rows) x 4 bottom bars (columns); taller combined window, facts under the ruler, sliders, export with no button", { 24, 20, (float) Wd - 48, 36 }, 22, W);
        int y = 80;
        for (int r = 0; r < 5; ++r)
        {
            for (int c = 0; c < cols; ++c) { auto im = outs[r * cols + c]; const int x = 24 + c * (tw + 24), hh = im.getHeight() * tw / 1440;
                g.drawImage (im, juce::Rectangle<float> ((float) x, (float) y, (float) tw, (float) hh));
                text (g, juce::String (r * cols + c + 1), { (float) x, (float) y + rowH[r] + 6, 40, 24 }, 18, W, juce::Justification::centredLeft, true); }
            y += rowH[r] + 56;
        }
        auto f = dir.getChildFile ("20 mockups sheet.jpg"); f.deleteFile(); juce::FileOutputStream o (f); juce::JPEGImageFormat jp; jp.setQuality (0.9f); jp.writeImageToStream (sh, o);
    }
    return 0;
}

// ---- V11 round 3: 20 more. Header like 19/20 (and 7), name box far left, big Balance + Output sliders, small stacked
//      or vertical choices, Drag to DAW next to Export, no Preview, taller combined window; 5 slider thumb styles ----
struct Mock3State { float bal = 0.5f, balHover = 0.0f; double exportT = 0.9; juce::Point<float> ptr { -100, -100 }; bool press = false; };
static int layoutIdeas3 (const juce::String& baseFile, const juce::String& outDir, bool finalOnly = false, const juce::String& blendFile = {})
{
    using namespace ss::ui;
    juce::ScopedJuceInitialiser_GUI gui;
    nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4);
    const float PI = juce::MathConstants<float>::pi;
    const auto colA = juce::Colour (0xffe4574e), colB = juce::Colour (0xff5fb3d9), colC = juce::Colour (0xffb466e0);
    soundColours().a = colA; soundColours().b = colB; soundColours().c = colC;
    auto base = juce::ImageFileFormat::loadFrom (juce::File (baseFile));
    const bool blendPage = blendFile.isNotEmpty() && ! blendFile.startsWith ("inst:") && ! blendFile.startsWith ("rel:");
    const auto baseStitch = base;
    if (! base.isValid()) return 1;
    juce::File dir (outDir); dir.createDirectory();
    const auto W = juce::Colours::white;
    const juce::String dot = juce::String::fromUTF8 ("   \xc2\xb7   ");
    auto px = [&] (int x, int y) { return base.getPixelAt (x * 2, y * 2); };
    const auto bgTop = px (255, 25), bgHead = px (720, 75), bgPage = px (720, 898), bgBar = px (600, 850), bgCard = px (260, 572);

    auto text = [&] (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float size, juce::Colour c, juce::Justification j = juce::Justification::centredLeft, bool med = false)
    { g.setColour (c); g.setFont (body (size, med)); g.drawText (s, r, j, false); };
    auto textW = [&] (const juce::String& s, float size, bool med = false) { return juce::GlyphArrangement::getStringWidth (body (size, med), s); };
    auto name = [&] (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float size, juce::Colour c, juce::Colour bg)
    {
        const float w = textW (s, size, true);
        if (w <= r.getWidth()) { text (g, s, r, size, c, juce::Justification::centredLeft, true); return; }
        { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (r.toNearestInt()); text (g, s, r.withWidth (w + 4), size, c, juce::Justification::centredLeft, true); }
        juce::ColourGradient gr (bg.withAlpha (0.0f), r.getRight() - 46, 0, bg, r.getRight(), 0, false); g.setGradientFill (gr); g.fillRect (r.withLeft (r.getRight() - 46));
    };
    auto stroke = [&] (juce::Graphics& g, const juce::Path& p, juce::Colour c, float th = 1.6f) { g.setColour (c); g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
    const auto ic = W.withAlpha (0.66f);
    auto sine = [&] (float x0, float x1, float cy, float amp, float sign) { juce::Path p; for (int i = 0; i <= 28; ++i) { const float u = i / 28.0f, x = x0 + (x1 - x0) * u, y = cy - sign * std::sin (u * PI * 2) * amp; i ? p.lineTo (x, y) : p.startNewSubPath (x, y); } return p; };
    auto icon = [&] (juce::Graphics& g, const juce::String& k, juce::Point<float> c, float sc = 1.0f)
    {
        const float s = 9.0f * sc; juce::Path p; const float lw = 1.6f * juce::jmin (1.25f, sc);
        if (k == "polarity") { stroke (g, sine (c.x - s, c.x + s, c.y, s * 0.55f, 1), ic, lw); stroke (g, sine (c.x - s, c.x + s, c.y, s * 0.55f, -1), W.withAlpha (0.3f), lw); return; }
        if (k == "folder") { p.startNewSubPath (c.x - s, c.y + s * 0.8f); p.lineTo (c.x - s, c.y - s * 0.7f); p.lineTo (c.x - s * 0.3f, c.y - s * 0.7f); p.lineTo (c.x, c.y - s * 0.4f); p.lineTo (c.x + s, c.y - s * 0.4f); p.lineTo (c.x + s, c.y + s * 0.8f); p.closeSubPath(); stroke (g, p, ic, lw);
                             juce::Path w; const float hs[] { 0.2f, 0.45f, 0.75f, 0.4f, 0.6f, 0.25f }; for (int i = 0; i < 6; ++i) { const float x = c.x - s * 0.55f + i * s * 0.22f, h = hs[i] * s * 0.55f; w.startNewSubPath (x, c.y + s * 0.22f - h); w.lineTo (x, c.y + s * 0.22f + h); }
                             stroke (g, w, ic, 1.3f * juce::jmin (1.25f, sc)); return; }
        if (k == "drag") { p.startNewSubPath (c.x - s, c.y); p.lineTo (c.x - s, c.y + s); p.lineTo (c.x + s, c.y + s); p.lineTo (c.x + s, c.y); p.startNewSubPath (c.x, c.y + s * 0.35f); p.lineTo (c.x, c.y - s);
                           p.startNewSubPath (c.x - s * 0.45f, c.y - s * 0.5f); p.lineTo (c.x, c.y - s); p.lineTo (c.x + s * 0.45f, c.y - s * 0.5f); stroke (g, p, ic, lw); return; }
        if (k == "down") { p.startNewSubPath (c.x - 4, c.y - 2); p.lineTo (c.x, c.y + 2); p.lineTo (c.x + 4, c.y - 2); stroke (g, p, W.withAlpha (0.55f), 1.4f); return; }
    };
    const float toolsW = 32 * 3 - 12;
    auto tools = [&] (juce::Graphics& g, float x, float cy) { for (auto k : { "polarity", "folder", "drag" }) { icon (g, k, { x + 10, cy }); x += 32; } };
    const float bigToolsW = 40 * 3 + 20;
    auto bigTools = [&] (juce::Graphics& g, float x, float cy)   // original size, wider spacing: polarity, zoom out / in, folder
    {
        // the plug-in's own icons (V10): polarity = the sine and its faint mirror; the folder with a wave on it
        drawIconForSheet (g, juce::Rectangle<float> (28, 20).withCentre ({ x + 10, cy }), FlatButton::polMirror, W.withAlpha (0.9f), false); x += 40;
        juce::Path m; m.startNewSubPath (x + 3, cy); m.lineTo (x + 15, cy); stroke (g, m, ic, 1.6f); x += 40;
        juce::Path p; p.startNewSubPath (x + 3, cy); p.lineTo (x + 15, cy); p.startNewSubPath (x + 9, cy - 6); p.lineTo (x + 9, cy + 6); stroke (g, p, ic, 1.6f); x += 40;
        drawIconForSheet (g, juce::Rectangle<float> (22, 22).withCentre ({ x + 10, cy }), FlatButton::loadFolder, W.withAlpha (0.88f), false);
    };


    // the thumb, five ways: 0 dot, 1 bar, 2 FL-style fader cap, 3 pill, 4 glowing notch. grow: hover/drag swell
    auto thumb = [&] (juce::Graphics& g, int style, juce::Point<float> c, juce::Colour col, float scale, float grow)
    {
        const float k = scale * (1.0f + 0.18f * grow);
        if (grow > 0.0f) { juce::ColourGradient gl (col.withAlpha (0.35f * grow), c.x, c.y, col.withAlpha (0.0f), c.x + 16 * k, c.y, true); g.setGradientFill (gl); g.fillEllipse (juce::Rectangle<float> (32 * k, 32 * k).withCentre (c)); }
        switch (style)
        {
            case 0: g.setColour (col.brighter (0.3f + 0.3f * grow)); g.fillEllipse (juce::Rectangle<float> (11 * k, 11 * k).withCentre (c)); break;
            case 1: { auto r = juce::Rectangle<float> (6 * k, 18 * k).withCentre (c); g.setColour (col.brighter (0.25f + 0.3f * grow)); g.fillRoundedRectangle (r, 2 * k); g.setColour (W.withAlpha (0.7f)); g.drawRoundedRectangle (r, 2 * k, 0.8f); break; }
            case 2: { auto r = juce::Rectangle<float> (13 * k, 22 * k).withCentre (c);   // a mixer fader cap: grey ridges, a line in the colour
                      juce::ColourGradient gr (juce::Colour (0xffc9ccd2).brighter (0.15f * grow), r.getX(), r.getY(), juce::Colour (0xff5d6168), r.getRight(), r.getBottom(), false);
                      g.setGradientFill (gr); g.fillRoundedRectangle (r, 2.5f * k);
                      g.setColour (juce::Colours::black.withAlpha (0.35f)); for (int i = -1; i <= 1; i += 2) g.fillRect (r.getX() + 2 * k, c.y + i * 6 * k - 0.5f, r.getWidth() - 4 * k, 1.0f);
                      g.setColour (col.brighter (0.4f)); g.fillRect (r.getX() + 1.5f * k, c.y - 1.2f * k, r.getWidth() - 3 * k, 2.4f * k); break; }
            case 3: { auto r = juce::Rectangle<float> (20 * k, 9 * k).withCentre (c); g.setColour (col.brighter (0.2f + 0.3f * grow)); g.fillRoundedRectangle (r, 4.5f * k); g.setColour (W.withAlpha (0.85f)); g.fillEllipse (juce::Rectangle<float> (3 * k, 3 * k).withCentre (c)); break; }
            default: { g.setColour (col.withAlpha (0.35f)); g.fillRoundedRectangle (juce::Rectangle<float> (6 * k, 22 * k).withCentre (c), 3 * k);
                       g.setColour (W); g.fillRoundedRectangle (juce::Rectangle<float> (2.4f * k, 20 * k).withCentre (c), 1.2f * k); break; }
        }
    };
    auto slider = [&] (juce::Graphics& g, int style, float x, float cy, float w, float v, juce::Colour col, float scale, float grow = 0.0f)
    {
        const float th = style == 2 ? 4.0f : 3.0f;
        g.setColour (style == 2 ? juce::Colours::black.withAlpha (0.8f) : W.withAlpha (0.12f)); g.fillRoundedRectangle (x, cy - th * 0.5f, w, th, th * 0.5f);
        g.setColour (col.withAlpha (style == 2 ? 0.8f : 1.0f)); g.fillRoundedRectangle (x, cy - (style == 2 ? 1.0f : th * 0.5f), w * v, style == 2 ? 2.0f : th, 1.5f);
        thumb (g, style, { x + w * v, cy }, col, scale, grow);
    };
    auto balanceS = [&] (juce::Graphics& g, int style, float x, float cy, float w, float v, float grow)
    {
        juce::ColourGradient gr (colA.withAlpha (0.75f), x, cy, colB.withAlpha (0.75f), x + w, cy, false); gr.addColour (0.5, W.withAlpha (0.12f));
        g.setGradientFill (gr); g.fillRoundedRectangle (x, cy - 1.5f, w, 3, 1.5f);
        g.setColour (W.withAlpha (0.4f)); g.fillRect (x + w * 0.5f - 0.5f, cy - 6, 1.0f, 12.0f);
        thumb (g, style, { x + w * v, cy }, W.withAlpha (0.95f).interpolatedWith (colA, juce::jmax (0.0f, 0.5f - v) * 1.4f).interpolatedWith (colB, juce::jmax (0.0f, v - 0.5f) * 1.4f), 1.0f, grow);
        text (g, "A", { x - 14, cy - 7, 10, 14 }, 11, colA, juce::Justification::centredLeft, true);
        text (g, "B", { x + w + 5, cy - 7, 10, 14 }, 11, colB, juce::Justification::centredLeft, true);
    };
    auto choicesWidth = [&] (juce::StringArray w, float size, float gap) { float x = 0; for (auto& s : w) x += textW (s, size, true) + gap; return x - gap; };
    auto colWidth = [&] (juce::StringArray w, float size) { float m = 0; for (auto& s : w) m = juce::jmax (m, textW (s, size, true)); return m; };
    auto choices = [&] (juce::Graphics& g, juce::StringArray w, int on, float x, float cy, float size, float gap)
    { for (int i = 0; i < w.size(); ++i) { const float ww = textW (w[i], size, true); text (g, w[i], { x, cy - 9, ww + 2, 18 }, size, i == on ? colC.brighter (0.3f) : W.withAlpha (0.42f), juce::Justification::centredLeft, true); x += ww + gap; } };
    auto choicesCol = [&] (juce::Graphics& g, juce::StringArray w, int on, float x, float cy, float size, float step)
    { for (int i = 0; i < w.size(); ++i) text (g, w[i], { x, cy + (i - (w.size() - 1) * 0.5f) * step - 8, 120, 16 }, size, i == on ? colC.brighter (0.3f) : W.withAlpha (0.42f), juce::Justification::centredLeft, true); };

    struct Snd { juce::String nm, key, st; juce::Colour col; float L, R; };
    const Snd sA0 { "F1LTHY LUKRATIVE KICK AVALANCHE", juce::String::fromUTF8 ("A1 \xe2\x86\x92 C1"), "-9.3 st", colA, 33, 711 };
    const Snd sB0 { "808 - SKYCORE EXODiA", juce::String::fromUTF8 ("C1 \xe2\x86\x92 C1"), "+0.1 st", colB, 729, 1407 };
    const Snd sA1 { "808 - SKYCORE EXODiA", juce::String::fromUTF8 ("C1 \xe2\x86\x92 C1"), "+0.1 st", colA, 33, 711 };
    const Snd sB1 { "808 - Spinz 2020", juce::String::fromUTF8 ("C1 \xe2\x86\x92 C1"), "-0.1 st", colB, 729, 1407 };
    auto header = [&] (juce::Graphics& g, int hv, int style, const Snd& s)
    {
        const float L = s.L, R = s.R;
        const float kw = textW (s.key, 10, true);
        if (hv == 2)
        {   // final: name + raised key, dB / st right after them, the fader, then big tools filling the space
            const float cy = 77, nw = juce::jmin (textW (s.nm, 16, true), 250.0f);
            name (g, s.nm, { L, cy - 11, nw, 22 }, 16, s.col, bgHead);
            text (g, s.key, { L + nw + 6, cy - 15, kw + 2, 12 }, 10, W.withAlpha (0.6f), juce::Justification::centredLeft, true);
            const juce::String vs = "0.0 dB   " + s.st; const float vw = textW (vs, 10.5f);
            text (g, vs, { L + nw + 6, cy + 1, vw + 4, 13 }, 10.5f, W.withAlpha (0.45f));
            const float fx = L + nw + juce::jmax (kw, vw) + 30, fw = R - bigToolsW - 34 - fx;
            slider (g, style, fx, cy, fw, 0.72f, s.col, 0.8f);
            bigTools (g, R - bigToolsW, cy);
            return;
        }
        if (hv == 0)
        {   // 19/20: one row, name + raised key, a long fader, small dB / st after it
            const float cy = 77, nw = juce::jmin (textW (s.nm, 16, true), 250.0f);
            name (g, s.nm, { L, cy - 11, nw, 22 }, 16, s.col, bgHead);
            text (g, s.key, { L + nw + 6, cy - 15, kw + 2, 12 }, 10, W.withAlpha (0.6f), juce::Justification::centredLeft, true);
            const float fx = L + nw + kw + 28, fw = R - toolsW - 128 - fx;
            slider (g, style, fx, cy, fw, 0.72f, s.col, 0.8f);
            text (g, "0.0 dB   " + s.st, { fx + fw + 14, cy - 7, 90, 14 }, 10.5f, W.withAlpha (0.45f));
            tools (g, R - toolsW, cy);
        }
        else
        {   // 7: name + raised key, then a long slider with small dB and semitones
            const float nw = juce::jmin (textW (s.nm, 16, true), R - L - toolsW - 80 - kw);
            name (g, s.nm, { L, 55, nw, 22 }, 16, s.col, bgHead);
            text (g, s.key, { L + nw + 6, 52, kw + 2, 12 }, 10, W.withAlpha (0.6f), juce::Justification::centredLeft, true);
            slider (g, style, L + 2, 92, 300, 0.72f, s.col, 0.75f);
            text (g, "0.0 dB" + dot + s.st, { L + 316, 85, 160, 14 }, 10.5f, W.withAlpha (0.45f));
            tools (g, R - toolsW, 77);
        }
    };
    (void) tools;

    const juce::StringArray outModes { "Soft clip", "Normalize", "Off" }, pitch { "Auto", "Percussive", "As loaded" };
    struct Grp { float w; std::function<void (juce::Graphics&, float, float)> draw; };
    auto row = [&] (juce::Graphics& g, std::vector<Grp> gs, float x0, float x1, float cy)
    {
        float sum = 0; for (auto& q : gs) sum += q.w;
        const float gap = gs.size() > 1 ? (x1 - x0 - sum) / (float) (gs.size() - 1) : 0.0f;
        if (gap < 12) std::cout << "  tight row: gap " << gap << std::endl;
        float x = x0; juce::Array<float> xs; for (auto& q : gs) { xs.add (x); q.draw (g, x, cy); x += q.w + gap; }
    };
    const float small = 11.5f;
    auto layout = [&] (int b, int style, const Mock3State& st, juce::Graphics& g, float barTop, float barH, juce::Rectangle<float>* balRect, juce::Rectangle<float>* expRect)
    {
        const float cy = barTop + barH * 0.5f;
        auto gName = [&] (float w) { return Grp { w + 58, [&, w] (juce::Graphics& g, float x, float cy) {
            g.setColour (W.withAlpha (0.065f)); g.fillRoundedRectangle (x, cy - 17, w, 34, 8);
            text (g, "Sound Stitch 01", { x, cy - 10, w, 20 }, 14, W.withAlpha (0.95f), juce::Justification::centred, true);
            text (g, "Auto", { x + w + 14, cy - 10, 44, 20 }, 13, W.withAlpha (0.45f), juce::Justification::centredLeft, true); } }; };
        auto gBal = [&] (float w) { return Grp { w + 30, [&, w] (juce::Graphics& g, float x, float cy) {
            text (g, "Balance", { x + 14, cy - 21, 70, 14 }, 11.5f, W.withAlpha (0.5f));
            text (g, juce::String (juce::roundToInt ((1 - st.bal) * 100)) + " / " + juce::String (juce::roundToInt (st.bal * 100)), { x + 14 + w - 60, cy - 21, 60, 14 }, 11.5f, W.withAlpha (0.8f), juce::Justification::centredRight);
            balanceS (g, style, x + 14, cy + 7, w, st.bal, st.balHover);
            if (balRect) *balRect = { x + 14, cy + 7, w, 0 }; } }; };
        auto gOut = [&] (float w) { return Grp { w, [&, w] (juce::Graphics& g, float x, float cy) {
            text (g, "Output", { x, cy - 21, 70, 14 }, 11.5f, W.withAlpha (0.5f)); text (g, "-0.8 dB", { x + w - 60, cy - 21, 60, 14 }, 11.5f, W.withAlpha (0.8f), juce::Justification::centredRight);
            slider (g, style, x, cy + 7, w, 0.66f, colC, 1.0f); } }; };
        auto gStack2 = [&] (float size) { const float w = juce::jmax (choicesWidth (outModes, size, 14), choicesWidth (pitch, size, 14) + 22 + textW ("Tune to C", size, true) + 14);
            return Grp { w, [&, size] (juce::Graphics& g, float x, float cy) {
                choices (g, pitch, 0, x, cy - 10, size, 14);
                const float tx = x + choicesWidth (pitch, size, 14) + 22; text (g, "Tune to C", { tx, cy - 19, 90, 18 }, size, W.withAlpha (0.85f), juce::Justification::centredLeft, true);
                icon (g, "down", { tx + textW ("Tune to C", size, true) + 9, cy - 9 });
                choices (g, outModes, 2, x, cy + 11, size, 14); } }; };
        const juce::StringArray how { juce::String::fromUTF8 ("Ring A \xc3\x97 B"), "AM", juce::String::fromUTF8 ("A \xc3\x97 |B|") };
        auto gMix = [&] (float w, bool ends) { return Grp { w + (ends ? 60.0f : 0.0f), [&, w, ends] (juce::Graphics& g, float x, float cy) {
            const float sx = x + (ends ? 30.0f : 0.0f);
            text (g, "Mix", { sx, cy - 21, 70, 14 }, 11.5f, W.withAlpha (0.5f)); text (g, "65 %", { sx + w - 60, cy - 21, 60, 14 }, 11.5f, W.withAlpha (0.8f), juce::Justification::centredRight);
            if (ends) { juce::ColourGradient gr (colA.interpolatedWith (colB, 0.5f).withAlpha (0.7f), sx, cy, colC.withAlpha (0.9f), sx + w, cy, false); g.setGradientFill (gr); g.fillRoundedRectangle (sx, cy + 5.5f, w, 3, 1.5f);
                        thumb (g, style, { sx + w * 0.65f, cy + 7 }, colC, 1.0f, 0.0f);
                        text (g, "A+B", { x - 4, cy, 32, 14 }, 10, W.withAlpha (0.5f), juce::Justification::centredRight, true);
                        text (g, juce::String::fromUTF8 ("A\xc3\x97" "B"), { sx + w + 6, cy, 32, 14 }, 10, colC.brighter (0.3f), juce::Justification::centredLeft, true); }
            else slider (g, style, sx, cy + 7, w, 0.65f, colC, 1.0f); } }; };
        auto gHowCol = [&] (float size) { return Grp { colWidth (how, size), [&, size] (juce::Graphics& g, float x, float cy) { choicesCol (g, how, 0, x, cy, size, 16); } }; };
        auto gModesCol = [&] (float size) { return Grp { colWidth (outModes, size), [&, size] (juce::Graphics& g, float x, float cy) { choicesCol (g, outModes, 2, x, cy, size, 16); } }; };
        auto gPitchCol = [&] (float size) { const float cw = colWidth (pitch, size); return Grp { cw + 20 + textW ("Tune to C", size, true) + 14, [&, size, cw] (juce::Graphics& g, float x, float cy) {
            choicesCol (g, pitch, 0, x, cy, size, 16);
            text (g, "Tune to C", { x + cw + 20, cy - 9, 90, 18 }, size, W.withAlpha (0.85f), juce::Justification::centredLeft, true); icon (g, "down", { x + cw + 20 + textW ("Tune to C", size, true) + 9, cy + 1 }); } }; };
        auto gPitchRow = [&] (float size) { const float cw = choicesWidth (pitch, size, 14); return Grp { cw + 22 + textW ("Tune to C", size, true) + 14, [&, size, cw] (juce::Graphics& g, float x, float cy) {
            choices (g, pitch, 0, x, cy, size, 14); text (g, "Tune to C", { x + cw + 22, cy - 9, 90, 18 }, size, W.withAlpha (0.85f), juce::Justification::centredLeft, true);
            icon (g, "down", { x + cw + 22 + textW ("Tune to C", size, true) + 9, cy + 1 }); } }; };
        auto gModesRow = [&] (float size) { return Grp { choicesWidth (outModes, size, 16), [&, size] (juce::Graphics& g, float x, float cy) { choices (g, outModes, 2, x, cy, size, 16); } }; };
        auto gDragExport = [&]() { const float dw = 34 + textW ("Drag to DAW", 14, true); return Grp { dw + 36 + 66 + textW ("Export", 14, true), [&, dw] (juce::Graphics& g, float x, float cy) {
            nightui::drawIcon (g, juce::Rectangle<float> (30, 30).withCentre ({ x + 14, cy }), nightui::dragDaw, W.withAlpha (0.85f), 0.0);
            text (g, "Drag to DAW", { x + 34, cy - 10, 110, 20 }, 14, W.withAlpha (0.9f), juce::Justification::centredLeft, true);
            const float ex = x + dw + 36;   // export: no button behind; the waveform dances, the arrow glows, the word is lit
            nightui::drawIcon (g, juce::Rectangle<float> (60, 34).withCentre ({ ex + 28, cy }), nightui::exportLong, colC.brighter (0.3f), st.exportT);
            text (g, "Export", { ex + 66, cy - 10, 80, 20 }, 14, colC.brighter (0.4f), juce::Justification::centredLeft, true);
            if (expRect) *expRect = { ex, cy - 17, 66 + textW ("Export", 14, true), 34 }; } }; };
        switch (b)
        {
            case 0: row (g, { gName (190), gBal (250), gOut (190), gStack2 (small), gDragExport() }, 26, 1414, cy); break;
            case 1: row (g, { gName (190), gBal (250), gOut (190), gModesCol (small), gPitchCol (small), gDragExport() }, 26, 1414, cy); break;
            case 2: row (g, { gName (190), gModesCol (small), gBal (280), gOut (210), gPitchCol (small), gDragExport() }, 26, 1414, cy); break;
            case 6: row (g, { gName (180), gMix (250, false), gOut (180), gHowCol (small), gModesCol (small), gPitchCol (small), gDragExport() }, 26, 1414, cy); break;
            case 8: row (g, { gName (180), gMix (220, true), gOut (170), gHowCol (small), gModesCol (small), gPitchCol (small), gDragExport() }, 26, 1414, cy); break;
            case 7: row (g, { gName (190), gMix (290, false), gOut (220), gModesCol (small), gPitchCol (small), gDragExport() }, 26, 1414, cy); break;
            case 5: row (g, { gName (190), gBal (290), gOut (220), gModesCol (small), gPitchCol (small), gDragExport() }, 26, 1414, cy); break;
            case 3: row (g, { gPitchRow (11.5f), gModesRow (11.5f) }, 30, 1410, barTop + 18);
                    g.setColour (W.withAlpha (0.06f)); g.fillRect (30.0f, barTop + 34, 1380.0f, 1.0f);
                    row (g, { gName (200), gBal (320), gOut (250), gDragExport() }, 26, 1414, barTop + 66); break;
            default: { // Balance over Output, both long, in the middle
                Grp both { 330, [&] (juce::Graphics& g, float x, float cy) {
                    text (g, "Balance", { x, cy - 22, 60, 14 }, 11.5f, W.withAlpha (0.5f)); balanceS (g, style, x + 72, cy - 15, 220, st.bal, st.balHover);
                    if (balRect) *balRect = { x + 72, cy - 15, 220, 0 };
                    text (g, juce::String (juce::roundToInt ((1 - st.bal) * 100)) + " / " + juce::String (juce::roundToInt (st.bal * 100)), { x + 304, cy - 22, 60, 14 }, 11.5f, W.withAlpha (0.8f));
                    text (g, "Output", { x, cy + 6, 60, 14 }, 11.5f, W.withAlpha (0.5f)); slider (g, style, x + 72, cy + 13, 220, 0.66f, colC, 1.0f);
                    text (g, "-0.8 dB", { x + 304, cy + 6, 60, 14 }, 11.5f, W.withAlpha (0.8f)); } };
                row (g, { gName (190), both, gModesCol (small), gPitchCol (small), gDragExport() }, 26, 1414, cy); break; }
        }
    };
    auto barHeight = [] (int b) { return b == 3 ? 100.0f : (b == 0 ? 66.0f : 74.0f); };
    const juce::StringArray howW { juce::String::fromUTF8 ("Ring A \xc3\x97 B"), "AM", juce::String::fromUTF8 ("A \xc3\x97 |B|") };
    const float barTop = 914.0f;
    const char* bNames[] { "choices stacked in two small rows", "choices as two small columns", "Output choices left of Balance", "two-row bar, choices on top", "Balance over Output, both long" };
    const char* sNames[] { "dot", "bar", "mixer-fader cap", "pill", "glowing notch" };
    auto draw = [&] (juce::Graphics& g, int v, const Mock3State& st, juce::Rectangle<float>* balRect, juce::Rectangle<float>* expRect)
    {
        const int bk = v >= 30 ? v - 30 : -1;
        const bool fin = v >= 20; const int b = bk >= 0 ? (bk == 0 ? 6 : (bk == 3 ? 8 : 7)) : (fin ? 5 : v / 4), style = fin ? 2 : (v % 4 + b) % 5, hv = fin ? 2 : v % 2;
        const float barH = barHeight (b);
        g.fillAll (bgPage);
        g.drawImage (base, 0, 0, 1440, 514, 0, 0, 2880, 1028);
        if (bk >= 0) g.drawImage (base, 0, 514, 1440, 362, 0, 1156, 2880, 484);
        else g.drawImage (base, 0, 514, 1440, 362, 0, 1124, 2880, 516);           // combined window, taller again
        g.drawImage (base, 0, 878, 1440, 15, 0, 1642, 2880, 30);             // ruler
        if (bk < 0)
        {
            g.setColour (bgCard); g.fillRect (juce::Rectangle<float> (106, 516, 240, 26));
            text (g, "SEAM 34.4 ms  |  crossfade 4.0 ms", { 112, 519, 240, 18 }, 11, colC.brighter (0.2f));
            text (g, "Key C" + dot + "A -9.3 st" + dot + "B +0.1 st" + dot + "seam 34.4 ms" + dot + "peak -1.2 dB" + dot + "6.60 s", { 34, 894, 700, 13 }, 10, W.withAlpha (0.36f));
        }
        else
        {
            text (g, "Key C" + dot + "A +0.1 st" + dot + "B -0.1 st" + dot + juce::String::fromUTF8 ("A \xc3\x97 B over the whole sound") + dot + "6.60 s" + dot + "peak -2.3 dB", { 34, 894, 760, 13 }, 10, W.withAlpha (0.36f));
            if (bk == 1) choices (g, howW, 0, 1407 - choicesWidth (howW, 11, 16), 900, 11, 16);                // the blend choices under the ruler, right
            if (bk == 2) choices (g, howW, 0, 40, 530, 12.5f, 18);                                              // the blend choices inside the window, top left
        }
        g.setColour (bgTop); g.fillRect (juce::Rectangle<float> (258, 2, 590, 51));
        const int chosenTab = bk >= 0 ? 1 : 0;
        {
            const float iconX[] { 289, 402, 515, 607, 744 }, wordX[] { 314, 427, 540, 634, 768 };
            const char* words[] { "Stitch", "Blend", "FX", "Instrument", "Advanced" };
            const int ids[] { nightui::stitch, nightui::blend, nightui::fx, nightui::instrument, nightui::advanced };
            for (int i = 0; i < 5; ++i)
            {
                const auto ir = juce::Rectangle<float> (36, 28).withCentre ({ iconX[i], 26 });
                if (i == 2) { for (int k = 0; k < 3; ++k) { const auto u = juce::Rectangle<float> (ir.getX() + 6, ir.getY() + 3 + k * 8.0f, ir.getWidth() - 12, 6.2f);
                                  g.setColour (W.withAlpha (0.55f)); g.drawRoundedRectangle (u, 2.0f, 1.3f); g.fillEllipse (juce::Rectangle<float> (2.4f, 2.4f).withCentre ({ u.getX() + 4, u.getCentreY() })); g.drawLine (u.getX() + 8, u.getCentreY(), u.getRight() - 3, u.getCentreY(), 1.1f); } }
                else nightui::drawIcon (g, ir, ids[i], i == chosenTab ? W : W.withAlpha (0.55f), i == chosenTab ? 1.3 : 0.0);
                text (g, words[i], { wordX[i], 14, 110, 24 }, 15.5f, i == chosenTab ? colC.brighter (0.35f) : W.withAlpha (0.62f), juce::Justification::centredLeft, true);
            }
        }
        g.setColour (bgHead); g.fillRect (juce::Rectangle<float> (0, 49, 1440, 58));
        header (g, hv, style, bk >= 0 ? sA1 : sA0); header (g, hv, style, bk >= 0 ? sB1 : sB0);
        if (fin) { g.setColour (bgTop); g.fillRect (0.0f, barTop - 6, 1440.0f, barH + 14); }   // the bar: the same black as the top bar
        else { g.setColour (bgBar); g.fillRoundedRectangle (8, barTop, 1424, barH, 10); }
        layout (b, style, st, g, barTop, barH, balRect, expRect);
        return std::pair<juce::String, float> (bk >= 0 ? juce::String ("blend") : fin ? juce::String ("final") : juce::String (v + 1) + "  " + bNames[juce::jmin (b, 4)] + ", " + sNames[style] + (hv ? " (header like 7)" : " (header like 19/20)"), barTop + barH + 8);
    };
    juce::Array<juce::Image> outs;
    if (blendFile.startsWith ("rel:"))
    {   // (1) each sound's envelope with a release you can move: shorten or lengthen the 808; (2) the instrument strip with Slide + MPE as one group
        const auto ib = juce::ImageFileFormat::loadFrom (juce::File (blendFile.fromFirstOccurrenceOf ("rel:", false, false)));
        const int style = 2;
        struct Env { float a, d, s, rs, re; };
        auto envelope = [&] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour col, Env e, float totalMs, float dragGlow)
        {
            auto X = [&] (float u) { return r.getX() + r.getWidth() * u; };
            const float top = r.getY(), bot = r.getBottom(), sy = top + (1 - e.s) * r.getHeight();
            g.setColour (juce::Colours::black.withAlpha (0.62f)); g.fillRect (juce::Rectangle<float> (X (e.re), top, r.getRight() - X (e.re), r.getHeight()));   // after the release: silent
            juce::Path p; p.startNewSubPath (X (0), bot); p.lineTo (X (e.a), top); p.lineTo (X (e.d), sy); p.lineTo (X (e.rs), sy); p.quadraticTo (X (e.rs + (e.re - e.rs) * 0.25f), bot - (bot - sy) * 0.15f, X (e.re), bot);
            juce::Path fill (p); fill.lineTo (X (0), bot); fill.closeSubPath(); g.setColour (col.withAlpha (0.07f)); g.fillPath (fill);
            g.setColour (col.brighter (0.2f)); g.strokePath (p, juce::PathStrokeType (1.8f));
            auto handle = [&] (juce::Point<float> c, const juce::String& l, float glow)
            {
                if (glow > 0) { juce::ColourGradient gl (col.withAlpha (0.5f * glow), c.x, c.y, col.withAlpha (0.0f), c.x + 18, c.y, true); g.setGradientFill (gl); g.fillEllipse (juce::Rectangle<float> (36, 36).withCentre (c)); }
                const float rr = 7.5f + 2.0f * glow;
                g.setColour (juce::Colours::black); g.fillEllipse (juce::Rectangle<float> (rr * 2, rr * 2).withCentre (c));
                g.setColour (col.brighter (0.3f + 0.3f * glow)); g.drawEllipse (juce::Rectangle<float> (rr * 2, rr * 2).withCentre (c), 1.6f);
                text (g, l, juce::Rectangle<float> (rr * 2, rr * 2).withCentre (c), 9.5f, W, juce::Justification::centred, true);
            };
            handle ({ X (e.a) + 1, top }, "A", 0); handle ({ X (e.d), sy }, "D", 0); handle ({ X (e.rs), sy }, "S", 0); handle ({ X (e.re), bot - 1 }, "R", dragGlow);
            const float relMs = (e.re - e.rs) * totalMs;
            const juce::String lab = "Release " + juce::String (juce::roundToInt (relMs)) + " ms";
            const float lw = textW (lab, 11, true) + 4;
            text (g, lab, { juce::jmin (X (e.re) + 12, r.getRight() - lw), bot - 30, lw, 14 }, 11, col.brighter (0.35f), juce::Justification::centredLeft, true);
            g.setColour (col.withAlpha (0.35f)); for (float yy = top; yy < bot; yy += 6) g.fillRect (X (e.re) - 0.5f, yy, 1.0f, 3.0f);   // the sound ends here
        };
        const auto rA = juce::Rectangle<float> (35, 126, 674, 349), rB = juce::Rectangle<float> (731, 126, 674, 349);
        auto cards = [&] (juce::Graphics& g, Env eA, Env eB, float glowB)
        {
            g.fillAll (bgTop);
            g.drawImage (ib, 0, 0, 1440, 400, 0, 216, 2880, 800);   // the two windows (no ADSR lines), from y 108
            g.setColour (bgTop); g.fillRect (juce::Rectangle<float> (40, 18, 200, 30)); g.fillRect (juce::Rectangle<float> (736, 18, 200, 30));   // the START tags out of the way
            g.addTransform (juce::AffineTransform::translation (0, -108));
            envelope (g, rA, colA, eA, 6800, 0); envelope (g, rB, colB, eB, 1700, glowB);
        };
        {
            juce::Image im (juce::Image::RGB, 2880, 800, true);
            { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); cards (g, { 0.0f, 0.03f, 0.85f, 0.42f, 0.62f }, { 0.0f, 0.05f, 0.8f, 0.5f, 0.86f }, 0); }
            auto fl = dir.getChildFile ("Release - movable on each sound.png"); fl.deleteFile(); juce::FileOutputStream o (fl); juce::PNGImageFormat png; png.writeImageToStream (im.rescaled (1440, 400, juce::Graphics::highResamplingQuality), o);
        }
        {   // GIF: B's release dragged shorter, then longer
            auto fd = dir.getChildFile ("relframes"); fd.createDirectory();
            auto ease = [] (double t) { t = juce::jlimit (0.0, 1.0, t); return t * t * (3 - 2 * t); };
            for (int fi = 0; fi < 150; ++fi)
            {
                const double t = fi / 30.0;
                float re = 0.86f; float glow = 0;
                if (t > 0.6 && t < 4.4) { glow = (float) (ease ((t - 0.6) / 0.2) * (1 - ease ((t - 4.2) / 0.2))); }
                if (t > 0.9 && t < 2.4) re = 0.86f - 0.3f * (float) ease ((t - 0.9) / 1.5);
                else if (t >= 2.4 && t < 4.1) re = 0.56f + 0.36f * (float) ease ((t - 2.4) / 1.7);
                else if (t >= 4.1) re = 0.92f - 0.06f * (float) ease ((t - 4.1) / 0.8);
                juce::Image im (juce::Image::RGB, 1400, 800, true);
                {
                    juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.addTransform (juce::AffineTransform::translation (-723, 0));
                    cards (g, { 0.0f, 0.03f, 0.85f, 0.42f, 0.62f }, { 0.0f, 0.05f, 0.8f, 0.5f, re }, glow);
                    const auto p = juce::Point<float> (rB.getX() + rB.getWidth() * re + 4, rB.getBottom() + 3); const float h = 15;
                    juce::Path pp; pp.startNewSubPath (p); pp.lineTo (p.x, p.y + h); pp.lineTo (p.x + h * 0.26f, p.y + h * 0.75f); pp.lineTo (p.x + h * 0.44f, p.y + h * 1.08f);
                    pp.lineTo (p.x + h * 0.58f, p.y + h); pp.lineTo (p.x + h * 0.42f, p.y + h * 0.7f); pp.lineTo (p.x + h * 0.72f, p.y + h * 0.7f); pp.closeSubPath();
                    g.setColour (juce::Colours::black); g.fillPath (pp); g.setColour (W); g.strokePath (pp, juce::PathStrokeType (1.2f));
                }
                auto fl = fd.getChildFile ("f_" + juce::String (fi).paddedLeft ('0', 4) + ".png"); fl.deleteFile(); juce::FileOutputStream o (fl); juce::PNGImageFormat png; png.writeImageToStream (im, o);
            }
        }
        {   // the instrument strip, smaller, Slide + MPE together
            juce::Image im (juce::Image::RGB, 2880, 170, true);
            {
                juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.fillAll (bgTop);
                const float sy = 14, ls = 10.0f, cs = 10.5f;
                auto lab = [&] (const juce::String& l, const juce::String& v, float x, float w) { text (g, l, { x, sy - 4, w, 12 }, ls, W.withAlpha (0.5f)); if (v.isNotEmpty()) text (g, v, { x + w - 60, sy - 4, 60, 12 }, ls, W.withAlpha (0.82f), juce::Justification::centredRight); };
                auto sep = [&] (float x) { g.setColour (W.withAlpha (0.08f)); g.fillRect (x - 20, sy - 2, 1.0f, 50.0f); };
                float x = 34;
                text (g, "Envelope", { x, sy - 4, 80, 12 }, ls, colC.brighter (0.3f), juce::Justification::centredLeft, true);
                { const char* n[] { "Attack", "Decay", "Sustain", "Release" }; const char* v[] { "0.0 ms", "0.0 ms", "100 %", "30 ms" }; const float vv[] { 0, 0, 1, 0.3f };
                  for (int k = 0; k < 4; ++k) { const float sx = x + k * 128; text (g, n[k], { sx, sy + 12, 60, 12 }, ls, W.withAlpha (0.5f)); text (g, v[k], { sx + 50, sy + 12, 56, 12 }, ls, W.withAlpha (0.82f), juce::Justification::centredRight); slider (g, style, sx, sy + 34, 106, vv[k], colC, 0.7f); } }
                x = 580; sep (x); lab ("Voices", {}, x, 60); choicesCol (g, { "Poly", "Mono", "Legato" }, 1, x, sy + 33, cs, 13);
                x = 670; sep (x); lab ("Glide", "off", x, 130); slider (g, style, x, sy + 22, 130, 0.0f, colC, 0.7f); choices (g, { "Always", "Legato only" }, 0, x, sy + 42, cs, 12);
                x = 850; sep (x);
                text (g, "Slide / MPE", { x, sy - 4, 90, 12 }, ls, W.withAlpha (0.5f));
                choicesCol (g, { "Off", "Slide", "MPE" }, 1, x, sy + 33, cs, 13);
                lab ("Slide time", "70 ms", x + 70, 150); slider (g, style, x + 70, sy + 22, 150, 0.25f, colC, 0.7f);
                text (g, "overlapping notes glide", { x + 70, sy + 34, 160, 12 }, 9.5f, W.withAlpha (0.35f));
                x = 1110; sep (x); lab (juce::String::fromUTF8 ("Pitch bend"), juce::String::fromUTF8 ("\xc2\xb1" "2 st"), x, 130); slider (g, style, x, sy + 22, 130, 0.08f, colC, 0.7f);
                text (g, "MPE: 48 st", { x, sy + 34, 130, 12 }, 9.5f, W.withAlpha (0.35f));
            }
            auto fl = dir.getChildFile ("Instrument strip - Slide and MPE combined.png"); fl.deleteFile(); juce::FileOutputStream o (fl); juce::PNGImageFormat png; png.writeImageToStream (im.rescaled (1440, 85, juce::Graphics::highResamplingQuality), o);
        }
        return 0;
    }
    if (blendFile.startsWith ("inst:"))
    {   // the Instrument page in the new style: no Stitch / Blend controls; envelopes, voices, glide, slide, MPE
        const auto ib = juce::ImageFileFormat::loadFrom (juce::File (blendFile.fromFirstOccurrenceOf ("inst:", false, false)));
        auto ipx = [&] (int x, int y) { return ib.getPixelAt (x * 2, y * 2); };
        const auto tint = ipx (500, 618);
        const int style = 2;
        const Snd iA { "808 - SKYCORE EXODiA", juce::String::fromUTF8 ("C1 \xe2\x86\x92 C1"), "+0.1 st", colA, 33, 711 };
        const Snd iB { "808 - Spinz 2020", juce::String::fromUTF8 ("C1 \xe2\x86\x92 C1"), "-0.1 st", colB, 729, 1407 };
        auto lbl = [&] (juce::Graphics& g, const juce::String& l, const juce::String& v, float x, float y, float w)
        { text (g, l, { x, y, w * 0.6f, 13 }, 10.5f, W.withAlpha (0.5f)); text (g, v, { x + w - 70, y, 70, 13 }, 10.5f, W.withAlpha (0.82f), juce::Justification::centredRight); };
        auto adsrRow = [&] (juce::Graphics& g, float x, float y, float w, juce::Colour col, const float* v, const juce::StringArray& vals, float sc)
        {   // A D S R as four sliders, the same as the bottom bar's
            const char* names[] { "Attack", "Decay", "Sustain", "Release" };
            const float gap = 22, sw = (w - gap * 3) / 4;
            for (int k = 0; k < 4; ++k) { const float sx = x + k * (sw + gap); lbl (g, names[k], vals[k], sx, y, sw); slider (g, style, sx, y + 24, sw, v[k], col, sc); }
        };
        for (int variant = 0; variant < 2; ++variant)
        {
            const float H = 1052;
            juce::Image im (juce::Image::RGB, 2880, (int) (H * 2), true);
            {
                juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f));
                g.fillAll (bgTop);
                g.drawImage (ib, 0, 0, 1440, 108, 0, 0, 2880, 216);
                // the two windows: variant 0 keeps their size with A D S R sliders under them; variant 1 lets them grow and puts small A D S R values inside
                const float cardH = variant == 0 ? 394.0f : 438.0f;
                g.drawImage (ib, 0, 108, 1440, cardH, 0, 216, 2880, 788);
                const float combTop = variant == 0 ? 562.0f : 576.0f;
                g.drawImage (ib, 0, combTop, 1440, 880 - combTop, 0, 1226, 2880, 526);
                g.setColour (tint); g.fillRect (juce::Rectangle<float> (38, combTop + 1, 420, 18));
                text (g, "amp envelope   |   SEAM 47.6 ms   |   crossfade 4.0 ms", { 62, combTop + 3, 400, 14 }, 10.5f, colC.brighter (0.25f));
                g.drawImage (ib, 0, 882, 1440, 15, 0, 1758, 2880, 30);
                text (g, "Key C" + dot + "A +0.1 st" + dot + "B -0.1 st" + dot + "seam 47.6 ms" + dot + "peak -1.3 dB" + dot + "1.72 s", { 34, 898, 700, 13 }, 10, W.withAlpha (0.36f));
                // top bar: Instrument chosen (its bars keep moving), the word lit, no box
                g.setColour (bgTop); g.fillRect (juce::Rectangle<float> (258, 2, 590, 51));
                {
                    const float iconX[] { 289, 402, 515, 607, 744 }, wordX[] { 314, 427, 540, 634, 768 };
                    const char* words[] { "Stitch", "Blend", "FX", "Instrument", "Advanced" };
                    const int ids[] { nightui::stitch, nightui::blend, nightui::fx, nightui::instrument, nightui::advanced };
                    for (int t = 0; t < 5; ++t)
                    {
                        const auto ir = juce::Rectangle<float> (36, 28).withCentre ({ iconX[t], 26 });
                        if (t == 2) { for (int k = 0; k < 3; ++k) { const auto u = juce::Rectangle<float> (ir.getX() + 6, ir.getY() + 3 + k * 8.0f, ir.getWidth() - 12, 6.2f);
                                          g.setColour (W.withAlpha (0.55f)); g.drawRoundedRectangle (u, 2.0f, 1.3f); g.fillEllipse (juce::Rectangle<float> (2.4f, 2.4f).withCentre ({ u.getX() + 4, u.getCentreY() })); g.drawLine (u.getX() + 8, u.getCentreY(), u.getRight() - 3, u.getCentreY(), 1.1f); } }
                        else nightui::drawIcon (g, ir, ids[t], t == 3 ? colC.brighter (0.35f) : W.withAlpha (0.55f), t == 3 ? 1.1 : 0.0);
                        text (g, words[t], { wordX[t], 14, 110, 24 }, 15.5f, t == 3 ? colC.brighter (0.35f) : W.withAlpha (0.62f), juce::Justification::centredLeft, true);
                    }
                }
                g.setColour (bgHead); g.fillRect (juce::Rectangle<float> (0, 49, 1440, 59));
                header (g, 2, style, iA); header (g, 2, style, iB);
                const float vA[] { 0.0f, 0.0f, 1.0f, 0.0f };
                const juce::StringArray valA { "0.0 ms", "0.0 ms", "100 %", "0.0 ms" };
                if (variant == 0) { adsrRow (g, 36, 512, 640, colA, vA, valA, 0.75f); adsrRow (g, 732, 512, 640, colB, vA, valA, 0.75f); }
                else for (int c = 0; c < 2; ++c)
                {   // small values inside each window, bottom left: drag a value or the points on the waveform
                    const float x0 = c == 0 ? 44.0f : 740.0f, y0 = 108 + cardH - 50;
                    juce::String t = juce::String ("A ") + "0.0 ms" + "     D " + "0.0 ms" + "     S " + "100 %" + "     R " + "0.0 ms";
                    text (g, t, { x0, y0, 400, 14 }, 11, (c == 0 ? colA : colB).brighter (0.35f), juce::Justification::centredLeft, true);
                }
                // the instrument strip, the same small-text-and-slider language as the bottom bar
                const float sy = 922;
                {
                    float x = 34;
                    text (g, "Envelope", { x, sy - 4, 80, 13 }, 10.5f, colC.brighter (0.3f), juce::Justification::centredLeft, true);
                    const float vC[] { 0.0f, 0.0f, 1.0f, 0.3f }; const juce::StringArray valC { "0.0 ms", "0.0 ms", "100 %", "30 ms" };
                    adsrRow (g, x, sy + 12, 520, colC, vC, valC, 0.8f);
                    x = 600; g.setColour (W.withAlpha (0.08f)); g.fillRect (x - 18, sy, 1.0f, 50.0f);
                    text (g, "Voices", { x, sy - 4, 80, 13 }, 10.5f, W.withAlpha (0.5f)); choicesCol (g, { "Poly", "Mono", "Legato" }, 1, x, sy + 33, 11.5f, 14);
                    x = 690; g.setColour (W.withAlpha (0.08f)); g.fillRect (x - 18, sy, 1.0f, 50.0f);
                    text (g, "Glide", { x, sy - 4, 60, 13 }, 10.5f, W.withAlpha (0.5f)); text (g, "off", { x + 110, sy - 4, 40, 13 }, 10.5f, W.withAlpha (0.82f), juce::Justification::centredRight);
                    slider (g, style, x, sy + 26, 150, 0.0f, colC, 0.8f);
                    choicesCol (g, { "Always", "Legato only" }, 0, x + 172, sy + 22, 11.5f, 15);
                    x = 960; g.setColour (W.withAlpha (0.08f)); g.fillRect (x - 18, sy, 1.0f, 50.0f);
                    text (g, "808 slide", { x, sy - 4, 80, 13 }, 10.5f, W.withAlpha (0.5f)); choicesCol (g, { "On", "Off" }, 0, x, sy + 22, 11.5f, 15);
                    text (g, "Bend range", { x + 70, sy - 4, 80, 13 }, 10.5f, W.withAlpha (0.5f)); text (g, juce::String::fromUTF8 ("\xc2\xb1" "2 st"), { x + 150, sy - 4, 50, 13 }, 10.5f, W.withAlpha (0.82f), juce::Justification::centredRight);
                    slider (g, style, x + 70, sy + 26, 130, 0.08f, colC, 0.8f);
                    x = 1206; g.setColour (W.withAlpha (0.08f)); g.fillRect (x - 18, sy, 1.0f, 50.0f);
                    text (g, "MPE", { x, sy - 4, 60, 13 }, 10.5f, W.withAlpha (0.5f)); choicesCol (g, { "Off", "On" }, 0, x, sy + 22, 11.5f, 15);
                    text (g, "Pitch bend", { x + 50, sy - 4, 80, 13 }, 10.5f, W.withAlpha (0.5f)); text (g, "48 st", { x + 120, sy - 4, 50, 13 }, 10.5f, W.withAlpha (0.82f), juce::Justification::centredRight);
                    slider (g, style, x + 50, sy + 26, 120, 1.0f, colC, 0.8f);
                }
                // bottom bar: just what the instrument needs (no Balance / Mix, no ring mod, no tuning)
                const float cy = 1016;
                g.setColour (W.withAlpha (0.065f)); g.fillRoundedRectangle (26, cy - 17, 190, 34, 8);
                text (g, "Sound Stitch 01", { 26, cy - 10, 190, 20 }, 14, W.withAlpha (0.95f), juce::Justification::centred, true);
                text (g, "Auto", { 230, cy - 10, 44, 20 }, 13, W.withAlpha (0.45f), juce::Justification::centredLeft, true);
                text (g, "Output", { 330, cy - 21, 70, 14 }, 11.5f, W.withAlpha (0.5f)); text (g, "-0.8 dB", { 330 + 300 - 60, cy - 21, 60, 14 }, 11.5f, W.withAlpha (0.8f), juce::Justification::centredRight);
                slider (g, style, 330, cy + 7, 300, 0.66f, colC, 1.0f);
                choicesCol (g, { "Soft clip", "Normalize", "Off" }, 2, 690, cy, 11.5f, 16);
                const float dx = 1414 - (34 + textW ("Drag to DAW", 14, true) + 36 + 66 + textW ("Export", 14, true));
                nightui::drawIcon (g, juce::Rectangle<float> (30, 30).withCentre ({ dx + 14, cy }), nightui::dragDaw, W.withAlpha (0.85f), 0.0);
                text (g, "Drag to DAW", { dx + 34, cy - 10, 110, 20 }, 14, W.withAlpha (0.9f), juce::Justification::centredLeft, true);
                const float ex = dx + 34 + textW ("Drag to DAW", 14, true) + 36;
                nightui::drawIcon (g, juce::Rectangle<float> (60, 34).withCentre ({ ex + 28, cy }), nightui::exportLong, colC.brighter (0.3f), 0.9);
                text (g, "Export", { ex + 66, cy - 10, 80, 20 }, 14, colC.brighter (0.4f), juce::Justification::centredLeft, true);
            }
            auto fl = dir.getChildFile (variant == 0 ? "Instrument 1 - ADSR sliders under the windows.png" : "Instrument 2 - ADSR values inside the windows.png");
            fl.deleteFile(); juce::FileOutputStream o (fl); juce::PNGImageFormat png; png.writeImageToStream (im.rescaled (1440, (int) H, juce::Graphics::highResamplingQuality), o);
        }
        return 0;
    }
    if (blendPage)
    {
        base = juce::ImageFileFormat::loadFrom (juce::File (blendFile));
        const char* bn[] { "Blend 1 - choices in the bar", "Blend 2 - choices under the window", "Blend 3 - choices inside the window", "Blend 4 - Mix with ends" };
        for (int k = 0; k < 4; ++k)
        {
            const int b = k == 0 ? 6 : (k == 3 ? 8 : 7); const float H = barTop + barHeight (b) + 8;
            juce::Image im (juce::Image::RGB, 2880, (int) (H * 2), true);
            { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); Mock3State st; draw (g, 30 + k, st, nullptr, nullptr); }
            auto fl = dir.getChildFile (juce::String (bn[k]) + ".png"); fl.deleteFile(); juce::FileOutputStream o (fl); juce::PNGImageFormat png; png.writeImageToStream (im.rescaled (1440, (int) H, juce::Graphics::highResamplingQuality), o);
        }
        return 0;
    }
    if (finalOnly)
    {
        const float H = barTop + barHeight (5) + 8;
        juce::Image im (juce::Image::RGB, 2880, (int) (H * 2), true);
        { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); Mock3State st; draw (g, 20, st, nullptr, nullptr); }
        auto f = dir.getChildFile ("Final Stitch page.png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat png; png.writeImageToStream (im.rescaled (1440, (int) H, juce::Graphics::highResamplingQuality), o);
    }
    for (int v = 0; v < (finalOnly ? 0 : 20); ++v)
    {
        const float H = barTop + barHeight (v / 4) + 8;
        juce::Image im (juce::Image::RGB, 2880, (int) (H * 2), true);
        juce::String t;
        { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); Mock3State st; t = draw (g, v, st, nullptr, nullptr).first; }
        auto sm = im.rescaled (1440, (int) H, juce::Graphics::highResamplingQuality);
        auto f = dir.getChildFile ("Mockup " + juce::String (21 + v) + ".jpg"); f.deleteFile(); juce::FileOutputStream o (f); juce::JPEGImageFormat jp; jp.setQuality (0.93f); jp.writeImageToStream (sm, o);
        outs.add (sm); std::cout << t << std::endl;
    }
    if (! finalOnly)
    {
        const int tw = 560, cols = 4, Wd = 24 + cols * (tw + 24); int Hd = 80; juce::Array<int> rowH;
        for (int r = 0; r < 5; ++r) { int mh = 0; for (int c = 0; c < cols; ++c) mh = juce::jmax (mh, outs[r * cols + c].getHeight() * tw / 1440); rowH.add (mh); Hd += mh + 56; }
        juce::Image sh (juce::Image::RGB, Wd, Hd, true); juce::Graphics g (sh); g.fillAll (juce::Colour (0xff050506));
        text (g, "Mockups 21-40: name box far left, big Balance + Output, small choices, Drag to DAW + Export together, no Preview; 5 thumb styles", { 24, 20, (float) Wd - 48, 36 }, 22, W);
        int y = 80;
        for (int r = 0; r < 5; ++r)
        {
            for (int c = 0; c < cols; ++c) { auto im = outs[r * cols + c]; const int x = 24 + c * (tw + 24), hh = im.getHeight() * tw / 1440;
                g.drawImage (im, juce::Rectangle<float> ((float) x, (float) y, (float) tw, (float) hh));
                text (g, juce::String (21 + r * cols + c), { (float) x, (float) y + rowH[r] + 6, 40, 24 }, 18, W, juce::Justification::centredLeft, true); }
            y += rowH[r] + 56;
        }
        auto f = dir.getChildFile ("Mockups 21-40 sheet.jpg"); f.deleteFile(); juce::FileOutputStream o (f); juce::JPEGImageFormat jp; jp.setQuality (0.9f); jp.writeImageToStream (sh, o);
    }
    {   // GIF: the bottom bar of 26 (two columns, mixer-fader caps): drag Balance (the cap swells), then hover Export (waveform dances, arrow glows)
        const int v = finalOnly ? 20 : 5; const float H = barTop + barHeight (finalOnly ? 5 : 1) + 8;
        juce::Rectangle<float> balR, expR;
        { juce::Image tmp (juce::Image::RGB, 1440, (int) H, true); juce::Graphics g (tmp); Mock3State st; draw (g, v, st, &balR, &expR); }
        auto fdir = dir.getChildFile ("barframes"); fdir.createDirectory();
        auto ease = [] (double t) { t = juce::jlimit (0.0, 1.0, t); return t * t * (3 - 2 * t); };
        const int nf = 30 * 8;
        for (int fi = 0; fi < nf; ++fi)
        {
            const double t = fi / 30.0; Mock3State st; st.exportT = 0.0;
            // 0.6-1.0 move to the balance cap; 1.0-3.2 drag left then back; 3.6 leave; 4.0 hover export until 7.2
            const float bx0 = balR.getX() + balR.getWidth() * 0.5f, by = balR.getY();
            if (t < 0.6) st.ptr = { bx0 + 120, by + 40 };
            else if (t < 1.0) st.ptr = juce::Point<float> (bx0 + 120, by + 40) + (juce::Point<float> (bx0, by) - juce::Point<float> (bx0 + 120, by + 40)) * (float) ease ((t - 0.6) / 0.4);
            else if (t < 3.4) { const double u = (t - 1.0) / 2.4; st.bal = 0.5f - 0.28f * (float) std::sin (u * PI); st.ptr = { balR.getX() + balR.getWidth() * st.bal, by }; st.press = true; }
            else if (t < 4.0) { st.ptr = juce::Point<float> (bx0, by) + (expR.getCentre() - juce::Point<float> (bx0, by)) * (float) ease ((t - 3.4) / 0.6); }
            else if (t < 7.2) { st.ptr = expR.getCentre(); st.exportT = t - 4.0; }
            else st.ptr = expR.getCentre().translated (60, 30);
            const float near = (float) (t >= 0.8 && t < 3.6 ? ease ((t - 0.8) / 0.2) * (1 - ease ((t - 3.4) / 0.2)) : 0.0);
            st.balHover = near * (st.press ? 1.0f : 0.6f);
            juce::Image im (juce::Image::RGB, 2880, (int) (H * 2), true);
            {
                juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); draw (g, v, st, nullptr, nullptr);
                const auto p = st.ptr; const float h = 15; juce::Path pp; pp.startNewSubPath (p); pp.lineTo (p.x, p.y + h); pp.lineTo (p.x + h * 0.26f, p.y + h * 0.75f); pp.lineTo (p.x + h * 0.44f, p.y + h * 1.08f);
                pp.lineTo (p.x + h * 0.58f, p.y + h); pp.lineTo (p.x + h * 0.42f, p.y + h * 0.7f); pp.lineTo (p.x + h * 0.72f, p.y + h * 0.7f); pp.closeSubPath();
                g.setColour (juce::Colours::black); g.fillPath (pp); g.setColour (W); g.strokePath (pp, juce::PathStrokeType (1.2f));
            }
            auto fr = im.getClippedImage ({ 0, (int) ((barTop - 30) * 2), 2880, (int) ((H - barTop + 30) * 2) });
            auto f = fdir.getChildFile ("f_" + juce::String (fi).paddedLeft ('0', 4) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat png; png.writeImageToStream (fr, o);
        }
    }
    return 0;
}

// ---- V11: the card icons' animations (folder stacks out on hover, polarity flips on click) + the envelope shaping the waveform ----
static int iconAndEnvelopeGifs (const juce::String& outDir)
{
    using namespace ss::ui;
    juce::ScopedJuceInitialiser_GUI gui;
    nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4);
    const auto colB = juce::Colour (0xff5fb3d9), W = juce::Colours::white;
    juce::File dir (outDir); dir.createDirectory();
    auto ease = [] (double t) { t = juce::jlimit (0.0, 1.0, t); return t * t * (3 - 2 * t); };
    auto pointer = [&] (juce::Graphics& g, juce::Point<float> p, float h)
    {
        juce::Path pp; pp.startNewSubPath (p); pp.lineTo (p.x, p.y + h); pp.lineTo (p.x + h * 0.26f, p.y + h * 0.75f); pp.lineTo (p.x + h * 0.44f, p.y + h * 1.08f);
        pp.lineTo (p.x + h * 0.58f, p.y + h); pp.lineTo (p.x + h * 0.42f, p.y + h * 0.7f); pp.lineTo (p.x + h * 0.72f, p.y + h * 0.7f); pp.closeSubPath();
        g.setColour (juce::Colours::black); g.fillPath (pp); g.setColour (W); g.strokePath (pp, juce::PathStrokeType (1.2f));
    };
    auto save = [&] (const juce::Image& im, juce::File f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat p; p.writeImageToStream (im, o); };
    {   // 1) icons: 0.8-2.8 hover the folder (copies stack out behind it), 3.4 click polarity (sine and mirror swap, lit in B's colour), 5.4 click again
        auto fd = dir.getChildFile ("iconframes"); fd.createDirectory();
        const float S = 3.0f;   // drawn 3x so the small icons read
        const float cy = 40, xs[] { 40, 80, 120, 160 };
        for (int fi = 0; fi < 210; ++fi)
        {
            const double t = fi / 30.0;
            juce::Image im (juce::Image::RGB, (int) (220 * S), (int) (80 * S), true);
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (S)); g.fillAll (juce::Colours::black);
            const float hovF = (float) (ease ((t - 0.8) / 0.2) * (1 - ease ((t - 2.8) / 0.2)));
            const float stack = (float) (ease ((t - 0.9) / 0.3) * (1 - ease ((t - 2.8) / 0.35)));
            const float hovP = (float) (ease ((t - 3.1) / 0.2) * (1 - ease ((t - 6.3) / 0.2)));
            // polarity: flipped after the first click, back after the second
            float flip = (float) ease ((t - 3.4) / 0.35) - (float) ease ((t - 5.4) / 0.35);
            const auto pr = juce::Rectangle<float> (28, 20).withCentre ({ xs[0], cy });
            if (hovP > 0) drawGlow (g, pr.getCentre(), 22, W, 0.1f * hovP);
            const auto pc = W.withAlpha (0.88f).interpolatedWith (colB.brighter (0.3f), flip);
            if (flip < 1) drawIconForSheet (g, pr, FlatButton::polMirror, pc.withMultipliedAlpha (1 - flip), false);
            if (flip > 0) drawIconForSheet (g, pr, FlatButton::polMirror, pc.withMultipliedAlpha (flip), true);
            juce::Path m; m.startNewSubPath (xs[1] - 6, cy); m.lineTo (xs[1] + 6, cy);
            juce::Path p; p.startNewSubPath (xs[2] - 6, cy); p.lineTo (xs[2] + 6, cy); p.startNewSubPath (xs[2], cy - 6); p.lineTo (xs[2], cy + 6);
            g.setColour (W.withAlpha (0.66f)); g.strokePath (m, juce::PathStrokeType (1.6f)); g.strokePath (p, juce::PathStrokeType (1.6f));
            const auto fr = juce::Rectangle<float> (22, 22).withCentre ({ xs[3], cy });
            if (hovF > 0) drawGlow (g, fr.getCentre(), 22, W, 0.1f * hovF);
            for (int k = 2; k >= 1; --k) if (stack > 0) drawIconForSheet (g, fr.translated (k * 2.4f * stack, -k * 2.4f * stack), FlatButton::loadFolder, W.withAlpha ((k == 2 ? 0.22f : 0.42f) * stack), false);
            drawIconForSheet (g, fr, FlatButton::loadFolder, W.withAlpha (0.88f + 0.12f * hovF), false);
            // pointer path
            juce::Point<float> pt { 200, 70 };
            if (t >= 0.5 && t < 0.8) pt = juce::Point<float> (200, 70) + (juce::Point<float> (xs[3] + 2, cy + 3) - juce::Point<float> (200, 70)) * (float) ease ((t - 0.5) / 0.3);
            else if (t >= 0.8 && t < 2.8) pt = { xs[3] + 2, cy + 3 };
            else if (t >= 2.8 && t < 3.1) pt = juce::Point<float> (xs[3] + 2, cy + 3) + (juce::Point<float> (xs[0] + 4, cy + 4) - juce::Point<float> (xs[3] + 2, cy + 3)) * (float) ease ((t - 2.8) / 0.3);
            else if (t >= 3.1 && t < 6.3) pt = { xs[0] + 4, cy + 4 };
            else if (t >= 6.3) pt = { 200, 70 };
            const bool click = (t >= 3.4 && t < 3.55) || (t >= 5.4 && t < 5.55);
            if (click) { g.setColour (W.withAlpha (0.3f)); g.drawEllipse (juce::Rectangle<float> (16, 16).withCentre (pt), 1.0f); }
            pointer (g, pt, 11);
            save (im, fd.getChildFile ("f_" + juce::String (fi).paddedLeft ('0', 4) + ".png"));
        }
    }
    {   // 2) the envelope shapes the waveform: drag Decay shorter (and Sustain lower), then the Release shorter; the waveform follows live
        auto fd = dir.getChildFile ("envframes"); fd.createDirectory();
        const auto r = juce::Rectangle<float> (20, 20, 660, 300);
        for (int fi = 0; fi < 240; ++fi)
        {
            const double t = fi / 30.0;
            float d = 0.08f, sl = 0.85f, rs = 0.55f, re = 0.9f; int drag = -1;
            if (t >= 0.8 && t < 3.2) { const float u = (float) ease ((t - 0.8) / 1.2) * (1 - (float) ease ((t - 2.2) / 1.0)) ; d = 0.08f + 0.14f * u; sl = 0.85f - 0.55f * u; drag = 1; }
            if (t >= 3.6 && t < 7.0) { const float u = (float) ease ((t - 3.6) / 1.4) * (1 - (float) ease ((t - 5.6) / 1.2)); re = 0.9f - 0.28f * u; drag = 3; }
            auto X = [&] (float u) { return r.getX() + r.getWidth() * u; };
            auto env = [&] (float u) {   // the ADSR gain at u (0..1 of the sound)
                if (u < 0.01f) return u / 0.01f;
                if (u < d) return 1.0f - (1.0f - sl) * (u - 0.01f) / (d - 0.01f);
                if (u < rs) return sl;
                if (u < re) { const float q = (u - rs) / (re - rs); return sl * (1 - q) * (1 - q); }
                return 0.0f; };
            juce::Image im (juce::Image::RGB, 1400, 680, true);
            juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.fillAll (juce::Colours::black);
            g.setColour (colB.withAlpha (0.05f)); g.fillRect (r);
            // a synthetic 808 (falling pitch, natural decay) multiplied by the envelope, drawn as the card does
            const float mid = r.getCentreY(), amp = r.getHeight() * 0.46f;
            juce::Path wv, ghost; double ph = 0;
            for (int i = 0; i <= 1400; ++i)
            {
                const float u = i / 1400.0f, f = 0.9f + 3.0f * std::exp (-u * 40.0f);
                ph += f * 0.09; const float nat = 0.35f + 0.65f * std::exp (-u * 1.2f);
                const float y0 = (float) std::sin (ph) * nat, y = y0 * env (u);
                const float x = X (u);
                i ? ghost.lineTo (x, mid - y0 * amp) : ghost.startNewSubPath (x, mid - y0 * amp);
                i ? wv.lineTo (x, mid - y * amp) : wv.startNewSubPath (x, mid - y * amp);
            }
            g.setColour (colB.withAlpha (0.12f)); g.strokePath (ghost, juce::PathStrokeType (1.0f));   // the untouched sound, faint
            g.setColour (colB); g.strokePath (wv, juce::PathStrokeType (1.3f));
            g.setColour (colB.withAlpha (0.4f)); g.drawLine (r.getX(), mid, r.getRight(), mid, 0.8f);
            // the envelope and its points
            const float top = r.getY() + 6, bot = r.getBottom() - 6, sy = top + (1 - sl) * (bot - top);
            juce::Path p; p.startNewSubPath (X (0), bot); p.lineTo (X (0.01f), top); p.lineTo (X (d), sy); p.lineTo (X (rs), sy); p.quadraticTo (X (rs + (re - rs) * 0.25f), bot - (bot - sy) * 0.15f, X (re), bot);
            g.setColour (colB.brighter (0.25f)); g.strokePath (p, juce::PathStrokeType (1.8f));
            auto handle = [&] (juce::Point<float> c, const juce::String& l, bool on)
            {
                if (on) drawGlow (g, c, 20, colB, 0.5f);
                const float rr = on ? 9.0f : 7.5f;
                g.setColour (juce::Colours::black); g.fillEllipse (juce::Rectangle<float> (rr * 2, rr * 2).withCentre (c));
                g.setColour (colB.brighter (on ? 0.6f : 0.3f)); g.drawEllipse (juce::Rectangle<float> (rr * 2, rr * 2).withCentre (c), 1.6f);
                g.setColour (W); g.setFont (body (9.5f, true)); g.drawText (l, juce::Rectangle<float> (rr * 2, rr * 2).withCentre (c), juce::Justification::centred);
            };
            handle ({ X (0.01f), top }, "A", false); handle ({ X (d), sy }, "D", drag == 1); handle ({ X (rs), sy }, "S", false); handle ({ X (re), bot }, "R", drag == 3);
            g.setFont (body (11.0f, true)); g.setColour (colB.brighter (0.35f));
            g.drawText ("Decay " + juce::String (juce::roundToInt ((d - 0.01f) * 1700)) + " ms     Sustain " + juce::String (juce::roundToInt (sl * 100)) + " %     Release " + juce::String (juce::roundToInt ((re - rs) * 1700)) + " ms",
                        juce::Rectangle<float> (r.getX() + 8, r.getBottom() + 4, 500, 14), juce::Justification::centredLeft);
            if (drag == 1) pointer (g, { X (d) + 4, sy + 5 }, 14); else if (drag == 3) pointer (g, { X (re) + 4, bot + 5 }, 14);
            save (im, fd.getChildFile ("f_" + juce::String (fi).paddedLeft ('0', 4) + ".png"));
        }
    }
    return 0;
}

// ---- V11 FX visuals: for every effect, 20 abstract animations driven by its amount; a waveform box per effect; an icon per effect ----
namespace fxviz
{
constexpr float TAU = juce::MathConstants<float>::twoPi;
static float hsh (float n) { const float v = std::sin (n * 12.9898f + 78.233f) * 43758.5453f; return v - std::floor (v); }
static const float pSF[] { 2, 4, 7, 11, 17 }, pF[] { 0.15f, 0.32f, 0.5f, 0.68f, 0.85f }, pA[] { 0.5f, 0.3f, 0.2f, 0.13f, 0.08f }, pSP[] { -0.35f, -0.6f, 0.8f, -1.1f, 1.4f };
static float baseW (float x, float t) { float v = 0; for (int k = 0; k < 5; ++k) v += pA[k] * std::sin (TAU * (pSF[k] * x + pSP[k] * t) + (float) k); return v; }
static float linW (float x, float t, const std::function<float (float)>& g) { float v = 0; for (int k = 0; k < 5; ++k) v += pA[k] * g (pF[k]) * std::sin (TAU * (pSF[k] * x + pSP[k] * t) + (float) k); return v; }
static float burst (float x, float t) { return 0.2f + 0.8f * std::pow (juce::jmax (0.0f, std::sin (TAU * (1.4f * x - 0.5f * t))), 3.0f); }
// the drum hit for the waveform box: an 808-ish tone with a falling pitch and a click, at x0
static float hitPh (float u) { return TAU * (9.0f * u + (31.0f / 14.0f) * (1.0f - std::exp (-14.0f * u))); }
static float hitEnv (float u) { return std::exp (-u * 5.5f); }
static float hitTr (float u) { return std::exp (-u * 90.0f) * 0.6f * std::sin (TAU * u * 120.0f); }
static float hitDry (float u) { return u < 0 ? 0.0f : hitEnv (u) * std::sin (hitPh (u)) + hitTr (u); }
static float hitParts (float u, float g1, float g2, float g3, float shift = 0)
{ if (u < 0) return 0.0f; const float ph = hitPh (u), sh = TAU * shift * u; return hitEnv (u) * (g1 * std::sin (ph + sh) + g2 * 0.35f * std::sin (3 * ph + sh) + g3 * 0.2f * std::sin (7 * ph + sh)) + hitTr (u) * g3; }
constexpr float X0 = 0.06f;

struct D { float chaos = 0, fold = 0, flat = 0, smooth = 0, bright = 0, squash = 0, width = 0, voices = 1, detune = 0, notch = 0, notchN = 0, swirl = 0, shift = 0, echoes = 0, fb = 0, tail = 0, density = 0, level = 1, split = -1, split2 = -1; };
struct Fx
{
    juce::String name, does, shows;
    std::function<D (float)> desc;
    std::function<float (float, float, float)> wave;          // x, t, a: the processed loop
    std::function<float (float, float, float)> resp;          // f, t, a: linear gain
    std::function<float (float, float, float, int)> hit;      // x, t, a, line: the processed drum hit
    int lines = 1;                                            // the waveform box: 1, or 2 (L/R, low/high) or 3 (low/mid/high)
};
static float one (float, float, float) { return 1.0f; }

static std::vector<Fx> effects()
{
    std::vector<Fx> v;
    auto add = [&] (juce::String n, juce::String does, juce::String shows) -> Fx& { v.push_back ({}); auto& f = v.back(); f.name = n; f.does = does; f.shows = shows;
        f.desc = [] (float) { return D(); }; f.wave = [] (float x, float t, float) { return baseW (x, t); }; f.resp = one; f.hit = [] (float x, float, float, int) { return hitDry (x - X0); }; return f; };
    auto sig = [] (float z) { return 1.0f / (1.0f + std::exp (-z)); };
    { auto& f = add ("Splitter L/H", "Splits the sound into low and high, so each half gets its own effects.", "The split point slides: the low half and the high half trade space.");
      f.desc = [] (float a) { D d; d.split = 0.2f + 0.6f * a; return d; }; f.lines = 2;
      f.hit = [sig] (float x, float, float a, int ln) { const float xo = 0.2f + 0.6f * a, wl = sig ((xo - 0.3f) * 12), wh = 1 - wl;
          return ln == 0 ? hitParts (x - X0, 1, wl, 0) : hitParts (x - X0, 0, wh, 1); }; }
    { auto& f = add ("Splitter L/M/H", "Three bands, low, mid and high, each with its own effects.", "Both split points move up together.");
      f.desc = [] (float a) { D d; d.split = 0.15f + 0.3f * a; d.split2 = 0.5f + 0.35f * a; return d; }; f.lines = 3;
      f.hit = [] (float x, float, float, int ln) { return hitParts (x - X0, ln == 0 ? 1.0f : 0.0f, ln == 1 ? 1.0f : 0.0f, ln == 2 ? 1.0f : 0.0f); }; }
    auto dist = [] (float v, float a) { const float k = 1 + 12 * a; return std::tanh (k * v) / std::tanh (k); };
    { auto& f = add ("Distortion", "Pushes the wave hard so it crunches: new harmonics and grit.", "Peaks square off and get jagged; random spikes jump out; new energy up high.");
      f.desc = [] (float a) { D d; d.chaos = a; d.fold = 0.2f * a; d.bright = 0.8f * a; return d; };
      f.wave = [dist] (float x, float t, float a) { const float sp = std::pow (juce::jmax (0.0f, std::sin (37 * x + 9 * t) * std::sin (13 * x - 5 * t)), 4.0f) * 3; return dist (baseW (x, t) * (1 + a * 0.7f * sp), a) * 0.9f; };
      f.resp = [] (float fq, float, float a) { return 1 + a * 1.2f * fq; };
      f.hit = [dist] (float x, float, float a, int) { const float u = x - X0; return u < 0 ? 0.0f : dist (hitDry (u) * (1 + a * 0.6f * std::pow (juce::jmax (0.0f, std::sin (u * 230)), 8.0f)), a) * 0.92f; }; }
    auto sat = [] (float v, float a) { const float k = 3 * a; return v * (1 + k) / (1 + k * std::abs (v)); };
    { auto& f = add ("Saturation", "Gentle, warm overdrive: tape, tube, transformer.", "Peaks round off softly; the sound thickens and swells.");
      f.desc = [] (float a) { D d; d.smooth = a; d.bright = -0.2f * a; d.chaos = 0.25f * a; d.level = 1 + 0.2f * a; return d; };
      f.wave = [sat] (float x, float t, float a) { return sat (baseW (x, t), a) * 0.95f; };
      f.resp = [] (float fq, float, float a) { return 1 + 0.4f * a * (1 - fq); };
      f.hit = [sat] (float x, float, float a, int) { return sat (hitDry (x - X0), a); }; }
    auto fold = [] (float v, float a) { return (1 - a) * v + a * std::sin (v * (1 + 4 * a) * 1.5708f); };
    { auto& f = add ("Waveshaper", "Bends the wave through a shape: folds and twists it.", "The wave folds back over itself into new, buzzy shapes.");
      f.desc = [] (float a) { D d; d.fold = a; d.chaos = 0.4f * a; return d; };
      f.wave = [fold] (float x, float t, float a) { return fold (baseW (x, t), a); };
      f.resp = [] (float fq, float, float a) { return 1 + 0.8f * a * std::abs (std::sin (fq * 14)); };
      f.hit = [fold] (float x, float, float a, int) { return fold (hitDry (x - X0), a); }; }
    auto clip = [] (float v, float a) { const float c = 1 - 0.65f * a, kn = 0.06f, av = std::abs (v); const float o = av < c - kn ? av : c - kn * std::exp (-(av - c + kn) / kn); return v < 0 ? -o : o; };
    { auto& f = add ("Clipper", "Cuts the peaks off at a ceiling, so the sound gets louder.", "The ceiling comes down and the tops go flat.");
      f.desc = [] (float a) { D d; d.flat = a; d.level = 1 + 0.3f * a; d.chaos = 0.2f * a; return d; };
      f.wave = [clip] (float x, float t, float a) { return clip (baseW (x, t) * 1.2f, a); };
      f.hit = [clip] (float x, float, float a, int) { return clip (hitDry (x - X0) * (1 + 0.6f * a), a); }; }
    auto eqR = [] (float fq, float t, float a) { const float f0 = 0.5f + 0.18f * std::sin (0.9f * t);
        const float db = 12 * a * std::exp (-std::pow ((fq - f0) / 0.09f, 2.0f)) - 6 * a / (1 + std::exp ((fq - 0.18f) / 0.03f)) + 4 * a / (1 + std::exp (-(fq - 0.82f) / 0.03f));
        return std::pow (10.0f, db / 20.0f); };
    { auto& f = add ("EQ", "Boosts or cuts the lows, mids and highs.", "A band lifts and moves; the lows dip, the highs open.");
      f.desc = [] (float a) { D d; d.bright = 0.3f * a; return d; }; f.resp = eqR;
      f.wave = [eqR] (float x, float t, float a) { return linW (x, t, [&] (float fq) { return eqR (fq, t, a); }); };
      f.hit = [eqR] (float x, float t, float a, int) { return hitParts (x - X0, eqR (0.15f, t, a), eqR (0.5f, t, a), eqR (0.8f, t, a)); }; }
    auto lpR = [] (float fq, float, float a) { const float fc = 0.95f - 0.72f * a; return 1.0f / std::sqrt (1 + std::pow (fq / fc, 10.0f)) * (1 + 1.6f * a * std::exp (-std::pow ((fq - fc) / 0.035f, 2.0f))); };
    { auto& f = add ("Filter", "Darkens (low pass) or thins (high pass) the sound.", "The cutoff closes in, the top end fades, the resonance rides the edge.");
      f.desc = [] (float a) { D d; d.bright = -a; return d; }; f.resp = lpR;
      f.wave = [lpR] (float x, float t, float a) { return linW (x, t, [&] (float fq) { return lpR (fq, t, a); }); };
      f.hit = [lpR] (float x, float t, float a, int) { const float u = x - X0; return hitParts (u, lpR (0.15f, t, a), lpR (0.5f, t, a), lpR (0.8f, t, a)) + (u > 0 ? a * 0.25f * hitEnv (u) * std::sin (hitPh (u) * (5 - 3 * a)) : 0.0f); }; }
    auto comp = [] (float lvl, float a) { const float T = 1 - 0.62f * a; return lvl > T ? (T + (lvl - T) / 5) / lvl : 1.0f; };
    auto mk = [] (float a) { const float T = 1 - 0.62f * a; return 1 + (1 / (T + (1 - T) / 5) - 1) * 0.6f; };
    { auto& f = add ("Compressor", "Evens out the loud and quiet parts; adds punch.", "The threshold drops and loud peaks get pulled down (gain reduction).");
      f.desc = [] (float a) { D d; d.squash = a; return d; };
      f.wave = [comp, mk] (float x, float t, float a) { const float e = burst (x, t) * 1.1f; return baseW (x, t) * e * comp (e, a) * mk (a); };
      f.hit = [comp, mk] (float x, float, float a, int) { const float u = x - X0; return u < 0 ? 0.0f : hitDry (u) * comp (hitEnv (u) * 1.05f, a) * mk (a); }; }
    { auto& f = add ("Multiband", "A compressor for each band: lows, mids and highs.", "Each band gets squashed on its own.");
      f.desc = [] (float a) { D d; d.squash = 0.8f * a; d.split = 0.33f; d.split2 = 0.66f; return d; }; f.lines = 3;
      f.wave = [comp, mk] (float x, float t, float a) { const float e = burst (x, t) * 1.1f; return baseW (x, t) * e * comp (e, 0.8f * a) * mk (0.8f * a); };
      f.hit = [comp] (float x, float, float a, int ln) { const float u = x - X0; if (u < 0) return 0.0f; const float g = comp (hitEnv (u) * 1.05f, a * (0.6f + 0.2f * ln));
          return hitParts (u, ln == 0 ? g : 0.0f, ln == 1 ? g * 1.2f : 0.0f, ln == 2 ? g * 1.4f : 0.0f); }; }
    auto voicesHit = [] (float x, float t, float a, int ln, int n, float det, float spread)
    { float s = 0, wsum = 0; for (int i = 0; i < n; ++i) { const float pan = n == 1 ? 0.0f : (-1 + 2.0f * i / (n - 1)) * spread, gl = ln == 0 ? (1 - pan) * 0.5f : (1 + pan) * 0.5f;
          const float u = x - X0 - i * 0.004f * a, ph = hitPh (u) * (1 + (i - (n - 1) * 0.5f) * det) + 0.4f * std::sin (t * 1.3f + i);
          if (u > 0) s += gl * (hitEnv (u) * std::sin (ph) + hitTr (u)); wsum += gl; } return wsum > 0 ? s / wsum : 0.0f; };
    { auto& f = add ("Hyper / Dimension", "Copies of the sound, detuned and spread wide.", "More voices fan out to the sides.");
      f.desc = [] (float a) { D d; d.voices = 1 + 6 * a; d.width = a; d.detune = a; return d; }; f.lines = 2;
      f.wave = [] (float x, float t, float a) { const int n = 1 + juce::roundToInt (6 * a); float s = 0; for (int i = 0; i < n; ++i) s += baseW (x * (1 + (i - (n - 1) * 0.5f) * 0.012f * a) + i * 0.013f * a, t); return s / std::sqrt ((float) n); };
      f.hit = [voicesHit] (float x, float t, float a, int ln) { return voicesHit (x, t, a, ln, 1 + juce::roundToInt (6 * a), 0.012f * a, a); }; }
    { auto& f = add ("Chorus", "Thickens with a few slightly detuned, moving copies.", "The copies drift apart and wobble.");
      f.desc = [] (float a) { D d; d.voices = 1 + 2 * a; d.detune = a; d.width = 0.6f * a; return d; }; f.lines = 2;
      f.resp = [] (float fq, float t, float a) { return 1 - 0.35f * a * (0.5f + 0.5f * std::cos (TAU * (6 * fq + 0.3f * std::sin (1.4f * t)))); };
      f.wave = [] (float x, float t, float a) { float s = 0; for (int i = 0; i < 3; ++i) s += (i == 0 ? 1.0f : a) * baseW (x + a * 0.04f * std::sin (t * 1.4f + i * 2.1f), t); return s / (1 + 2 * a) * 1.3f; };
      f.hit = [voicesHit] (float x, float t, float a, int ln) { return voicesHit (x, t, a, ln, 3, 0.008f * a, 0.7f * a); }; }
    auto flR = [] (float fq, float t, float a) { const float dl = 7 + 5 * std::sin (0.8f * t); return (1 - a) + a * std::abs (std::cos (1.5708f * fq * dl * 2)) * 1.2f; };
    { auto& f = add ("Flanger", "A short, moving delay: the jet-like swoosh.", "Comb notches sweep up and down and dig deeper.");
      f.desc = [] (float a) { D d; d.notch = a; d.notchN = 12; d.swirl = a; return d; }; f.resp = flR;
      f.wave = [flR] (float x, float t, float a) { return linW (x, t, [&] (float fq) { return flR (fq, t, a); }); };
      f.hit = [] (float x, float t, float a, int) { const float dl = 0.004f + 0.014f * (0.5f + 0.5f * std::sin (0.8f * t)); return (hitDry (x - X0) + a * 0.85f * hitDry (x - X0 - dl)) / (1 + 0.5f * a); }; }
    auto phR = [] (float fq, float t, float a) { return (1 - a * 0.9f) + a * 0.9f * std::pow (std::abs (std::sin (3.1416f * (2.5f * fq + 0.35f * std::sin (0.7f * t)))), 0.6f); };
    { auto& f = add ("Phaser", "A few moving notches: a swirly, moving tone.", "Broad notches swirl through the sound.");
      f.desc = [] (float a) { D d; d.notch = a; d.notchN = 4; d.swirl = a; return d; }; f.resp = phR;
      f.wave = [phR] (float x, float t, float a) { return linW (x, t, [&] (float fq) { return phR (fq, t, a); }); };
      f.hit = [phR] (float x, float t, float a, int) { return hitParts (x - X0, phR (0.15f, t, a), phR (0.5f, t, a) * 1.4f, phR (0.8f, t, a) * 1.6f); }; }
    { auto& f = add ("Bode", "Shifts every frequency by the same amount: metallic, inharmonic.", "The whole spectrum slides; the harmonics stop lining up.");
      f.desc = [] (float a) { D d; d.shift = a; return d; };
      f.wave = [] (float x, float t, float a) { float v = 0; for (int k = 0; k < 5; ++k) v += pA[k] * std::sin (TAU * ((pSF[k] + 9 * a) * x + pSP[k] * t) + (float) k); return v; };
      f.hit = [] (float x, float, float a, int) { return hitParts (x - X0, 1, 1, 1, 40 * a); }; }
    { auto& f = add ("Delay", "Echoes of the sound.", "More echoes, each a little quieter (feedback).");
      f.desc = [] (float a) { D d; d.echoes = 1 + 6 * a; d.fb = a; d.tail = 0.3f * a; return d; }; f.lines = 2;
      f.wave = [] (float x, float t, float a) { const int n = 1 + juce::roundToInt (6 * a); float s = 0, g = 1; for (int i = 0; i <= n; ++i, g *= 0.35f + 0.55f * a) s += g * baseW (x - i * 0.11f, t) * (i == 0 ? 1.0f : 0.8f); return s * 0.75f; };
      f.hit = [] (float x, float, float a, int ln) { const int n = 1 + juce::roundToInt (6 * a); float s = 0, g = 1; for (int i = 0; i <= n; ++i, g *= 0.35f + 0.55f * a) if (i == 0 || (i % 2) == ln) s += g * hitDry (x - X0 - i * 0.13f); return s; }; }
    auto noiseS = [] (float u) { float s = 0; for (int j = 0; j < 7; ++j) s += std::sin (TAU * (u * (37 + 23 * j) + hsh ((float) j))) / 7; return s; };
    { auto& f = add ("Reverb", "Space around the sound: a room, hall or plate.", "The tail grows longer, denser and wider.");
      f.desc = [] (float a) { D d; d.tail = a; d.density = a; d.width = 0.5f * a; return d; };
      f.wave = [noiseS] (float x, float t, float a) { return baseW (x, t) * (1 - 0.25f * a) + a * 0.55f * noiseS (x + t * 0.05f) * (0.6f + 0.4f * std::sin (TAU * (3 * x - 0.2f * t))); };
      f.hit = [noiseS] (float x, float, float a, int) { const float u = x - X0; return u < 0 ? 0.0f : hitDry (u) * (1 - 0.3f * a) + a * 0.6f * noiseS (u) * std::exp (-u / (0.05f + 0.6f * a)) * (1 - std::exp (-u * 60)); }; }
    { auto& f = add ("Convolve", "Real spaces and textures (spring, room, plate, metal) from recordings.", "The texture's ringing tail grows.");
      f.desc = [] (float a) { D d; d.tail = 0.8f * a; d.density = 0.6f * a; d.chaos = 0.2f * a; return d; };
      f.resp = [] (float fq, float, float a) { return 1 + 0.5f * a * std::sin (TAU * fq * 9) * std::exp (-fq); };
      f.wave = [] (float x, float t, float a) { return baseW (x, t) * (1 - 0.3f * a) + a * 0.5f * std::sin (TAU * (29 * x + 2 * t)) * std::abs (std::sin (TAU * (4 * x - 0.3f * t))); };
      f.hit = [] (float x, float, float a, int) { const float u = x - X0; return u < 0 ? 0.0f : hitDry (u) * (1 - 0.3f * a) + a * 0.6f * std::exp (-u / (0.05f + 0.5f * a)) * std::sin (TAU * (60 * u + 30 * u * u)) * std::abs (std::sin (TAU * 7 * u)); }; }
    { auto& f = add ("Utility", "Gain, stereo width, pan and mono.", "From mono (one line) to wide (the sides open up).");
      f.desc = [] (float a) { D d; d.width = a; d.level = 0.7f + 0.3f * a; return d; }; f.lines = 2;
      f.wave = [] (float x, float t, float a) { return baseW (x, t) * (0.7f + 0.3f * a); };
      f.hit = [] (float x, float, float a, int ln) { const float u = x - X0, side = u < 0 ? 0.0f : 0.5f * hitEnv (u) * std::sin (hitPh (u) * 1.5f + 1); return hitDry (u) + (ln == 0 ? a : -a) * side; }; }
    return v;
}

// ---------- drawing ----------
static void glow (juce::Graphics& g, const juce::Path& p, juce::Colour c, float w)
{
    const juce::PathStrokeType::JointStyle j = juce::PathStrokeType::curved;
    g.setColour (c.withAlpha (c.getFloatAlpha() * 0.09f)); g.strokePath (p, juce::PathStrokeType (w * 4.5f, j, juce::PathStrokeType::rounded));
    g.setColour (c.withAlpha (c.getFloatAlpha() * 0.24f)); g.strokePath (p, juce::PathStrokeType (w * 2.2f, j, juce::PathStrokeType::rounded));
    g.setColour (c); g.strokePath (p, juce::PathStrokeType (w, j, juce::PathStrokeType::rounded));
}
static float specAt (const Fx& fx, const D& d, float f, float t, float a)
{
    const float fs = f - d.shift * 0.25f;
    float b = fs < 0 ? 0.03f : 0.22f + 0.6f * std::exp (-2.2f * fs) * (0.75f + 0.25f * std::sin (t * 2.3f + fs * 17));
    b *= fx.resp (f, t, a) * (1 + d.bright * (f - 0.4f));
    b += d.chaos * 0.45f * (0.5f + 0.5f * std::sin (f * 40 + t * 7)) * (0.3f + 0.7f * f) + d.fold * 0.3f * (0.5f + 0.5f * std::sin (f * 63 - t * 5)) * f;
    if (d.squash > 0) b = std::pow (juce::jmax (0.0f, b), 1 - 0.5f * d.squash) * (1 - 0.3f * d.squash);
    b *= 1 + d.tail * 0.4f * (0.5f + 0.5f * std::sin (f * 90 + t * 2));
    return juce::jlimit (0.0f, 1.0f, b);
}
static const char* styleNames[] { "Wave", "Envelope", "Spectrum", "Dot field", "Waterfall", "Circle", "Rings", "Particles", "Orbits", "XY scope",
                                  "Voices", "Fan", "Spiral", "Mesh", "Pulses", "Meters", "Bands", "Tunnel", "Morph", "Strings" };

static void drawStyle (juce::Graphics& g, juce::Rectangle<float> r, int style, const Fx& fx, float t, float a, juce::Colour col)
{
    using juce::jlimit; using juce::jmax; using juce::jmin;
    const D d = fx.desc (a);
    const auto W = juce::Colours::white;
    const float cx = r.getCentreX(), cy = r.getCentreY(), w = r.getWidth(), h = r.getHeight(), M = jmin (w, h);
    auto wv = [&] (float x, float tt) { return jlimit (-1.4f, 1.4f, fx.wave (x, tt, a) * d.level); };
    auto dry = [&] (float x, float tt) { return baseW (x, tt); };
    auto X = [&] (float u) { return r.getX() + u * w; };
    switch (style)
    {
        case 0: { juce::Path pd, pw; for (int i = 0; i <= 150; ++i) { const float u = i / 150.0f, x = X (u);
                    i ? pd.lineTo (x, cy - dry (u, t) * h * 0.36f) : pd.startNewSubPath (x, cy - dry (u, t) * h * 0.36f);
                    i ? pw.lineTo (x, cy - wv (u, t) * h * 0.36f) : pw.startNewSubPath (x, cy - wv (u, t) * h * 0.36f); }
                  g.setColour (W.withAlpha (0.16f)); g.strokePath (pd, juce::PathStrokeType (1.0f)); glow (g, pw, col, 1.4f); break; }
        case 1: { juce::Path top, fill; std::vector<float> e (91);
                  for (int i = 0; i <= 90; ++i) { float m = 0; for (int j = -4; j <= 4; ++j) m = jmax (m, std::abs (wv (i / 90.0f + j * 0.004f, t))); e[(size_t) i] = m; }
                  for (int i = 0; i <= 90; ++i) { const float x = X (i / 90.0f), y = cy - e[(size_t) i] * h * 0.42f; i ? top.lineTo (x, y) : top.startNewSubPath (x, y); i ? fill.lineTo (x, y) : fill.startNewSubPath (x, y); }
                  for (int i = 90; i >= 0; --i) fill.lineTo (X (i / 90.0f), cy + e[(size_t) i] * h * 0.42f);
                  fill.closeSubPath(); juce::ColourGradient gr (col.withAlpha (0.55f), cx, cy, col.withAlpha (0.04f), cx, r.getY(), false); g.setGradientFill (gr); g.fillPath (fill);
                  glow (g, top, col, 1.0f); juce::Path bot; bot.addPath (top, juce::AffineTransform::verticalFlip (cy * 2)); glow (g, bot, col.withAlpha (0.7f), 1.0f); break; }
        case 2: { const int n = 28; const float bw = w / n;
                  for (int i = 0; i < n; ++i) { const float f = (i + 0.5f) / n, v = specAt (fx, d, f, t, a); auto br = juce::Rectangle<float> (r.getX() + i * bw + 1.5f, r.getBottom() - v * h * 0.92f, bw - 3, v * h * 0.92f);
                      const bool hi = d.split >= 0 && f > d.split && (d.split2 < 0 || f < d.split2);
                      juce::ColourGradient gr ((hi ? W : col).withAlpha (0.9f), 0, br.getY(), (hi ? W : col).withAlpha (0.15f), 0, br.getBottom(), false); g.setGradientFill (gr); g.fillRoundedRectangle (br, 1.5f);
                      g.setColour (W.withAlpha (0.8f)); g.fillRect (br.getX(), br.getY() - 3, br.getWidth(), 1.2f); } break; }
        case 3: { const int cols = 22, rows = 12;
                  for (int i = 0; i < cols; ++i) { const float f = (i + 0.5f) / cols, v = specAt (fx, d, f, t, a) * rows;
                      for (int j = 0; j < rows; ++j) { const float b = jlimit (0.0f, 1.0f, v - j); if (b <= 0.02f) { g.setColour (W.withAlpha (0.05f)); }
                          else g.setColour ((d.split >= 0 && f > d.split ? W : col).withAlpha (0.25f + 0.75f * b));
                          g.fillEllipse (juce::Rectangle<float> (3.4f, 3.4f).withCentre ({ X (f), r.getBottom() - 6 - j * (h - 12) / (rows - 1) })); } } break; }
        case 4: { for (int k = 15; k >= 0; --k) { const float tk = t - k * 0.1f, yb = r.getBottom() - 6 - k * h * 0.045f, sh = 1 - k * 0.025f; juce::Path p, f;
                      for (int i = 0; i <= 60; ++i) { const float u = i / 60.0f, x = cx + (u - 0.5f) * w * sh, y = yb - specAt (fx, d, u, tk, a) * h * 0.36f; i ? p.lineTo (x, y) : p.startNewSubPath (x, y); i ? f.lineTo (x, y) : f.startNewSubPath (x, y); }
                      f.lineTo (cx + 0.5f * w * sh, yb + 2); f.lineTo (cx - 0.5f * w * sh, yb + 2); f.closeSubPath(); g.setColour (juce::Colour (0xff0b0b0e)); g.fillPath (f);
                      g.setColour (col.withAlpha (0.95f * (1 - k / 16.0f))); g.strokePath (p, juce::PathStrokeType (k == 0 ? 1.6f : 1.0f)); } break; }
        case 5: { juce::Path p, q; const float R0 = M * 0.3f;
                  for (int i = 0; i <= 180; ++i) { const float u = i / 180.0f, th = u * TAU; const float rr = R0 + wv (u, t) * M * 0.13f, r2 = R0 + dry (u, t) * M * 0.13f;
                      const auto pt = juce::Point<float> (cx + std::cos (th) * rr * (1 + 0.3f * d.width), cy + std::sin (th) * rr), p2 = juce::Point<float> (cx + std::cos (th) * r2, cy + std::sin (th) * r2);
                      i ? p.lineTo (pt) : p.startNewSubPath (pt); i ? q.lineTo (p2) : q.startNewSubPath (p2); }
                  p.closeSubPath(); q.closeSubPath(); g.setColour (W.withAlpha (0.12f)); g.strokePath (q, juce::PathStrokeType (1.0f)); glow (g, p, col, 1.3f); break; }
        case 6: { const int K = jlimit (4, 12, 4 + juce::roundToInt (5 * (d.tail + d.echoes / 7 + d.density + d.voices / 7)));
                  for (int k = 0; k < K; ++k) { const float rr = std::fmod (t * 0.28f * (1 + d.fb) + (float) k / K, 1.0f), R = rr * M * 0.48f; const float al = std::pow (1 - rr, 1.3f - 0.8f * d.tail);
                      juce::Path p; for (int i = 0; i <= 96; ++i) { const float th = i / 96.0f * TAU + d.swirl * t * 0.6f;
                          float q = R * (1 + 0.16f * d.chaos * std::sin (9 * th + k * 1.7f + 3 * t) + 0.12f * d.fold * std::sin (5 * th - 2 * t));
                          if (d.flat > 0) q = jmin (q, R * (1 - 0.25f * d.flat * std::abs (std::sin (2 * th))));
                          const auto pt = juce::Point<float> (cx + std::cos (th) * q * (1 + 0.5f * d.width), cy + std::sin (th) * q * (1 - 0.4f * d.squash)); i ? p.lineTo (pt) : p.startNewSubPath (pt); }
                      glow (g, p, ((d.split >= 0 && rr > d.split) ? W : col).withAlpha (jlimit (0.0f, 1.0f, al)), 1.1f); } break; }
        case 7: { const int n = 40 + juce::roundToInt (60 * d.density);
                  for (int i = 0; i < n; ++i) { const float th = hsh ((float) i) * TAU, sp = 0.3f + 0.7f * hsh (i + 7.0f), ph = hsh (i + 13.0f);
                      const float u = std::fmod (t * 0.25f * sp * (1 + d.fb) + ph, 1.0f), spread = 0.55f + 0.45f * jlimit (0.0f, 1.0f, d.width + d.tail + d.echoes / 7 + d.voices / 7 + d.chaos * 0.5f);
                      const float rad = u * M * 0.55f * spread, jit = d.chaos * M * 0.06f * (hsh (i + std::floor (t * 12)) - 0.5f) * 2;
                      const auto pt = juce::Point<float> (cx + std::cos (th) * rad * (1 + 0.5f * d.width) - std::sin (th) * jit, cy + std::sin (th) * rad * (1 - 0.4f * d.squash) + std::cos (th) * jit);
                      const float al = std::pow (1 - u, 1.0f / (0.35f + 1.5f * d.tail)), sz = 1.2f + 2.6f * std::abs (wv (ph, t));
                      g.setColour ((i % 3 == 0 ? W : col).withAlpha (0.9f * al)); g.fillEllipse (juce::Rectangle<float> (sz, sz).withCentre (pt)); } break; }
        case 8: { const int n = jlimit (3, 9, juce::roundToInt (2 + d.voices + d.echoes)); const float core = 3 + 5 * std::abs (wv (0.5f, t));
                  ss::ui::drawGlow (g, { cx, cy }, core * 3, col, 0.5f); g.setColour (W); g.fillEllipse (juce::Rectangle<float> (core, core).withCentre ({ cx, cy }));
                  for (int k = 0; k < n; ++k) { const float rad = M * (0.14f + 0.3f * (k + 1) / n * (0.4f + 0.6f * jmax (d.width, 0.3f)));
                      for (int s = 0; s < 18; ++s) { const float tt = t - s * 0.02f * (1 + 3 * d.tail), ang = tt * (0.7f + 0.35f * k) * (1 + d.detune * 0.4f) + k * TAU / n;
                          const float jit = d.chaos * 4 * std::sin (tt * 40 + k), al = (1 - s / 18.0f) * (k % 2 ? 0.7f : 1.0f);
                          g.setColour (col.withAlpha (al)); const float sz = 4.5f - s * 0.2f; g.fillEllipse (juce::Rectangle<float> (sz, sz).withCentre ({ cx + std::cos (ang) * (rad + jit) * (1 + 0.4f * d.width), cy + std::sin (ang) * (rad + jit) * (1 - 0.35f * d.squash) })); } }
                  break; }
        case 9: { const bool st = d.width > 0.01f || d.voices > 1.01f; const float s = M * 0.42f;
                  g.setColour (W.withAlpha (0.07f)); g.drawLine (cx - s, cy, cx + s, cy, 1); g.drawLine (cx, cy - s, cx, cy + s, 1);
                  for (int i = 0; i < 260; ++i) { const float u = i / 260.0f; float px, py;
                      if (st) { const float side = 0.5f * std::sin (TAU * (9 * u - 0.8f * t) + 1) * (0.25f + d.width); const float L = wv (u, t) * 0.6f + d.width * side, R = wv (u, t) * 0.6f - d.width * side;
                                px = cx + (L - R) * s * 0.8f; py = cy - (L + R) * s * 0.55f; }
                      else { px = cx + dry (u, t) * s * 0.7f; py = cy - wv (u, t) * s * 0.7f; }
                      g.setColour (col.withAlpha (0.15f + 0.85f * u)); g.fillEllipse (juce::Rectangle<float> (2.4f, 2.4f).withCentre ({ px, py })); } break; }
        case 10: { const int n = jlimit (1, 8, juce::roundToInt (jmax (d.voices, 1 + d.echoes)));
                   for (int i = n - 1; i >= 0; --i) { juce::Path p; const float off = i * (0.02f + 0.05f * d.detune + 0.09f * (d.echoes > 0 ? 1.0f : 0.0f)), gn = d.echoes > 0 ? std::pow (0.4f + 0.5f * d.fb, (float) i) : 1.0f / std::sqrt (i + 1.0f);
                       const float yo = (i - (n - 1) * 0.5f) * h * 0.06f * (d.width + 0.4f);
                       for (int k = 0; k <= 120; ++k) { const float u = k / 120.0f, y = cy + yo - fx.wave (u - off, t, a * (d.echoes > 0 ? 0.0f : 1.0f)) * h * 0.3f * gn; k ? p.lineTo (X (u), y) : p.startNewSubPath (X (u), y); }
                       glow (g, p, (i == 0 ? col : col.interpolatedWith (W, 0.4f)).withAlpha (i == 0 ? 1.0f : 0.35f + 0.5f * gn), 1.1f); } break; }
        case 11: { const int n = jlimit (3, 13, juce::roundToInt (d.voices * 2 + 1 + d.echoes)); const float spread = (0.3f + 0.65f * d.width) * w * 0.5f;
                   for (int i = 0; i < n; ++i) { const float pan = n == 1 ? 0.0f : -1 + 2.0f * i / (n - 1); juce::Path p; const float tx = cx + pan * spread, ty = r.getY() + h * (0.12f + 0.25f * (1 - d.level + 0.3f * std::abs (pan)));
                       for (int k = 0; k <= 40; ++k) { const float u = k / 40.0f, x = cx + (tx - cx) * u, y = r.getBottom() - 4 + (ty - r.getBottom() + 4) * u;
                           const float wob = std::sin (u * 9 + t * 3 + i * (1 + d.detune)) * (2 + 6 * (d.chaos + d.fold)) * u + wv (u * 0.5f + i * 0.05f, t) * 3 * u; k ? p.lineTo (x + wob, y) : p.startNewSubPath (x + wob, y); }
                       glow (g, p, col.withAlpha (0.5f + 0.5f * (1 - std::abs (pan))), 1.0f); g.setColour (W); g.fillEllipse (juce::Rectangle<float> (3, 3).withCentre ({ tx, ty })); } break; }
        case 12: { const int N = 340; const float rot = t * (0.3f + 1.2f * d.swirl);
                   for (int i = 0; i < N; ++i) { const float u = i / (float) N, th = u * TAU * 3 + rot, rr = 4 + u * M * 0.45f;
                       float b = d.notch > 0 ? 1 - d.notch * 0.92f * std::pow (0.5f + 0.5f * std::cos (u * TAU * (d.notchN * 0.5f + 1) + t * (1 + 3 * d.swirl)), 3.0f) : specAt (fx, d, u, t, a) * 1.2f;
                       const float jit = d.chaos * 3 * std::sin (i * 1.7f + t * 20);
                       g.setColour (col.withAlpha (jlimit (0.05f, 1.0f, b))); g.fillEllipse (juce::Rectangle<float> (2.6f, 2.6f).withCentre ({ cx + std::cos (th) * (rr + jit) * (1 + 0.3f * d.width), cy + std::sin (th) * (rr + jit) * (1 - 0.3f * d.squash) })); } break; }
        case 13: { const int cols = 18, rows = 9;
                   for (int j = 0; j < rows; ++j) for (int i = 0; i < cols; ++i) { const float u = (i + 0.5f) / cols, v = (j + 0.5f) / rows;
                       float dy = wv (u + v * 0.15f, t - v * 0.3f) * (h / rows) * 1.2f * (1 + 0.6f * d.chaos) * (1 - 0.6f * d.squash);
                       if (d.flat > 0) dy = jlimit (-(1 - 0.75f * d.flat) * h / rows, (1 - 0.75f * d.flat) * h / rows, dy);
                       const float x = cx + (u - 0.5f) * w * (0.85f + 0.15f * d.width), y = r.getY() + v * h + dy;
                       if (d.tail > 0.05f) { g.setColour (col.withAlpha (0.2f * d.tail)); g.fillEllipse (juce::Rectangle<float> (2.4f, 2.4f).withCentre ({ x, r.getY() + v * h + wv (u + v * 0.15f, t - v * 0.3f - 0.2f) * (h / rows) })); }
                       g.setColour ((j == rows / 2 ? W : col).withAlpha (0.35f + 0.6f * std::abs (dy) / (h / rows))); g.fillEllipse (juce::Rectangle<float> (3, 3).withCentre ({ x, y })); } break; }
        case 14: { // drum hits travelling left, each one shaped by the effect (and its echoes / tail)
                   g.setColour (W.withAlpha (0.06f)); g.drawLine (r.getX(), cy, r.getRight(), cy, 1);
                   juce::Path p; for (int i = 0; i <= 200; ++i) { const float u = i / 200.0f; const float lx = std::fmod (u + t * 0.18f, 0.5f) / 0.5f;   // two hits across the box
                       const float y = cy - fx.hit (lx * 0.6f + X0 * 0.4f, t, a, 0) * h * 0.38f; i ? p.lineTo (X (u), y) : p.startNewSubPath (X (u), y); }
                   glow (g, p, col, 1.2f); break; }
        case 15: { float ein = 0, eout = 0; for (int i = 0; i < 12; ++i) { const float u = 0.44f + i * 0.01f; const float bi = d.squash > 0 ? burst (u, t) * 1.1f : 1.0f;
                       ein = jmax (ein, std::abs (dry (u, t) * bi)); eout = jmax (eout, std::abs (wv (u, t))); }
                   const float gr = jlimit (0.0f, 1.0f, ein - eout + 0.1f * d.squash), ceil = 1 - 0.65f * d.flat;
                   const char* lab[] { "IN", "OUT", "GR" }; const float vals[] { ein, eout, gr };
                   for (int k = 0; k < 3; ++k) { const auto br = juce::Rectangle<float> (cx - 60 + k * 46, r.getY() + 8, 22, h - 26);
                       g.setColour (W.withAlpha (0.06f)); g.fillRoundedRectangle (br, 3);
                       const float v = jlimit (0.0f, 1.0f, vals[k] / 1.3f); auto fill = k == 2 ? br.withHeight (br.getHeight() * v) : br.withTrimmedTop (br.getHeight() * (1 - v));
                       juce::ColourGradient gr2 ((k == 0 ? W : col).withAlpha (0.95f), 0, fill.getY(), (k == 0 ? W : col).withAlpha (0.25f), 0, fill.getBottom(), false); g.setGradientFill (gr2); g.fillRoundedRectangle (fill, 3);
                       g.setColour (W.withAlpha (0.5f)); g.setFont (ss::ui::body (9.0f)); g.drawText (lab[k], br.withY (br.getBottom() + 2).withHeight (12), juce::Justification::centred); }
                   if (d.flat > 0) { const float y = r.getY() + 8 + (h - 26) * (1 - ceil / 1.3f); g.setColour (col.brighter (0.4f)); g.drawLine (cx - 66, y, cx + 50, y, 1.2f); } break; }
        case 16: { std::vector<float> xs { 0 }; if (d.split >= 0) xs.push_back (d.split); if (d.split2 >= 0) xs.push_back (d.split2); if (xs.size() == 1) { xs.push_back (0.33f); xs.push_back (0.66f); } xs.push_back (1);
                   for (size_t b = 0; b + 1 < xs.size(); ++b) { float avg = 0; for (int i = 0; i < 8; ++i) avg += specAt (fx, d, xs[b] + (xs[b + 1] - xs[b]) * (i + 0.5f) / 8, t, a) / 8;
                       const float lv = jlimit (0.05f, 1.0f, avg * 1.4f); auto br = juce::Rectangle<float> (X (xs[b]) + 3, r.getBottom() - lv * h * 0.9f, (xs[b + 1] - xs[b]) * w - 6, lv * h * 0.9f);
                       const auto c2 = b % 2 ? W : col; juce::ColourGradient gr (c2.withAlpha (0.8f), 0, br.getY(), c2.withAlpha (0.1f), 0, br.getBottom(), false); g.setGradientFill (gr); g.fillRoundedRectangle (br, 4);
                       if (b > 0) { juce::Path ln; ln.startNewSubPath (X (xs[b]), r.getY() + 4); ln.lineTo (X (xs[b]), r.getBottom()); glow (g, ln, col.brighter (0.3f), 1.0f); } } break; }
        case 17: { const int K = 6 + juce::roundToInt (8 * jlimit (0.0f, 1.0f, d.tail + d.echoes / 7));
                   for (int k = 0; k < K; ++k) { const float s = std::fmod ((float) k / K + t * 0.15f * (1 + d.fb), 1.0f), half = s * M * 0.5f; const float rot = d.swirl * t * 0.5f + k * 0.05f * d.detune;
                       juce::Path p; const int N = 64; for (int i = 0; i <= N; ++i) { const float th = i / (float) N * TAU; const float sq = std::pow (std::abs (std::cos (th)), 0.35f) * (std::cos (th) < 0 ? -1.0f : 1.0f), sy = std::pow (std::abs (std::sin (th)), 0.35f) * (std::sin (th) < 0 ? -1.0f : 1.0f);
                           const float j = 1 + d.chaos * 0.08f * std::sin (th * 11 + k + t * 4); float px = sq * half * j * (1 + 0.4f * d.width), py = sy * half * j * (1 - 0.3f * d.squash);
                           const auto pt = juce::Point<float> (cx + px * std::cos (rot) - py * std::sin (rot), cy + px * std::sin (rot) + py * std::cos (rot)); i ? p.lineTo (pt) : p.startNewSubPath (pt); }
                       glow (g, p, col.withAlpha (jlimit (0.0f, 1.0f, s * (1.2f - s))), 1.0f); } break; }
        case 18: { const int n = jlimit (1, 5, juce::roundToInt (d.voices)); const float R0 = M * 0.26f * (1 + 0.15f * std::abs (wv (0.5f, t)));
                   for (int vix = n - 1; vix >= 0; --vix) { juce::Path p; for (int i = 0; i <= 200; ++i) { const float th = i / 200.0f * TAU + vix * 0.25f * d.detune;
                           float rr = R0 * (1 + 0.12f * std::sin (3 * th + t) * (1 - 0.6f * d.smooth) + d.chaos * 0.28f * std::pow (std::sin (13 * th + 5 * t), 3.0f) + d.fold * 0.2f * std::sin (7 * th - 2 * t) + d.tail * 0.1f * std::sin (th * 2 - t));
                           if (d.flat > 0) rr = jmin (rr, R0 * (1.15f - 0.3f * d.flat));
                           const auto pt = juce::Point<float> (cx + std::cos (th) * rr * (1 + 0.45f * d.width), cy + std::sin (th) * rr * (1 - 0.35f * d.squash)); i ? p.lineTo (pt) : p.startNewSubPath (pt); }
                       p.closeSubPath(); if (vix == 0) { g.setColour (col.withAlpha (0.12f + 0.12f * d.smooth)); g.fillPath (p); } glow (g, p, col.withAlpha (vix == 0 ? 1.0f : 0.4f), 1.2f); } break; }
        default: { const int n = jlimit (3, 9, 3 + juce::roundToInt (d.voices + d.echoes));
                   for (int i = 0; i < n; ++i) { const float y0 = r.getY() + h * (i + 1) / (n + 1); juce::Path p; const float gn = d.echoes > 0 ? std::pow (0.45f + 0.45f * d.fb, (float) i) : 1.0f;
                       for (int k = 0; k <= 120; ++k) { const float u = k / 120.0f; float dv = wv (u + i * 0.07f * (1 + d.detune), t - i * 0.05f) * std::sin (u * 3.1416f) * (h / (n + 1)) * 0.9f * gn;
                           dv += d.chaos * 2.5f * std::sin (u * 90 + t * 15 + i) * std::sin (u * 3.1416f); k ? p.lineTo (X (u), y0 - dv) : p.startNewSubPath (X (u), y0 - dv); }
                       glow (g, p, ((d.split >= 0 && (float) i / n > d.split) ? W : col).withAlpha (0.45f + 0.55f * gn), 1.0f); } break; }
    }
}
// the technical waveform box: the dry hit faint, the processed hit lit (two or three lines for stereo / bands)
static void drawWaveBox (juce::Graphics& g, juce::Rectangle<float> r, const Fx& fx, float t, float a, juce::Colour col)
{
    const auto W = juce::Colours::white;
    g.setColour (W.withAlpha (0.05f)); for (int i = 1; i < 4; ++i) g.drawLine (r.getX(), r.getY() + r.getHeight() * i / 4, r.getRight(), r.getY() + r.getHeight() * i / 4, 0.8f);
    const int L = fx.lines; const float lh = r.getHeight() / (float) L;
    for (int ln = 0; ln < L; ++ln)
    {
        const float cy = r.getY() + lh * (ln + 0.5f), amp = lh * 0.42f;
        juce::Path pd, pw; for (int i = 0; i <= 220; ++i) { const float u = i / 220.0f, x = r.getX() + u * r.getWidth();
            const float yd = cy - fx.hit (u, t, 0.0f, ln) * amp, yw = cy - juce::jlimit (-1.3f, 1.3f, fx.hit (u, t, a, ln)) * amp;
            i ? pd.lineTo (x, yd) : pd.startNewSubPath (x, yd); i ? pw.lineTo (x, yw) : pw.startNewSubPath (x, yw); }
        g.setColour (W.withAlpha (0.13f)); g.strokePath (pd, juce::PathStrokeType (1.0f));
        glow (g, pw, ln == 0 ? col : col.interpolatedWith (W, 0.55f), 1.2f);
    }
}
// one icon per effect, plain line art (white), in a 24 x 24 box
static void drawIcon (juce::Graphics& g, juce::Rectangle<float> r, int idx, juce::Colour c)
{
    const float s = r.getWidth() / 24.0f; auto P = [&] (float x, float y) { return juce::Point<float> (r.getX() + x * s, r.getY() + y * s); };
    juce::Path p; const juce::PathStrokeType st (1.6f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    auto fn = [&] (float x0, float x1, std::function<float (float)> f, int n = 40) { juce::Path q; for (int i = 0; i <= n; ++i) { const float u = i / (float) n, x = x0 + (x1 - x0) * u; i ? q.lineTo (P (x, f (u))) : q.startNewSubPath (P (x, f (u))); } return q; };
    g.setColour (c);
    switch (idx)
    {
        case 0: g.strokePath (fn (3, 21, [] (float u) { return 7 + 10 / (1 + std::exp (-(u - 0.5f) * 14)); }), st); g.strokePath (fn (3, 21, [] (float u) { return 17 - 10 / (1 + std::exp (-(u - 0.5f) * 14)); }), st); g.fillEllipse (juce::Rectangle<float> (3 * s, 3 * s).withCentre (P (12, 12))); break;
        case 1: for (int k = 0; k < 3; ++k) g.strokePath (fn (2 + k * 6.5f, 9 + k * 6.5f, [] (float u) { return 18 - 10 * std::sin (u * 3.1416f); }, 20), st); break;
        case 2: g.strokePath (fn (2, 22, [] (float u) { const float v = std::sin (u * 6.2832f * 1.5f); return 12 - 7 * std::tanh (4 * v) - (std::abs (u - 0.62f) < 0.04f ? 4.0f : 0.0f); }, 60), st); break;
        case 3: g.strokePath (fn (2, 22, [] (float u) { const float v = std::sin (u * 6.2832f * 1.5f); return 12 - 8 * v * 2 / (1 + 1.4f * std::abs (v)); }, 60), st); break;
        case 4: g.strokePath (fn (2, 22, [] (float u) { return 12 - 7 * std::sin (2.6f * std::sin (u * 6.2832f * 1.25f)); }, 70), st); break;
        case 5: { g.strokePath (fn (2, 22, [] (float u) { return 12 - juce::jlimit (-5.0f, 5.0f, 9 * std::sin (u * 6.2832f * 1.5f)); }, 70), st);
                  juce::Path dsh; dsh.startNewSubPath (P (2, 6.2f)); dsh.lineTo (P (22, 6.2f)); float dl[] { 1.5f * s, 2.0f * s }; juce::PathStrokeType (1.0f * s).createDashedStroke (dsh, dsh, dl, 2); g.fillPath (dsh); break; }
        case 6: { g.strokePath (fn (2, 22, [] (float u) { return 15 - 7 * std::exp (-std::pow ((u - 0.5f) / 0.14f, 2.0f)) + 2 * (u < 0.2f ? 1 - u / 0.2f : 0.0f); }), st);
                  for (float x : { 6.0f, 12.0f, 18.0f }) { const float u = (x - 2) / 20; g.fillEllipse (juce::Rectangle<float> (3.2f * s, 3.2f * s).withCentre (P (x, 15 - 7 * std::exp (-std::pow ((u - 0.5f) / 0.14f, 2.0f)) + 2 * (u < 0.2f ? 1 - u / 0.2f : 0.0f)))); } break; }
        case 7: g.strokePath (fn (2, 22, [] (float u) { const float fc = 0.6f; return 8 + 12 * (1 - 1 / std::sqrt (1 + std::pow (u / fc, 10.0f))) - 4 * std::exp (-std::pow ((u - fc) / 0.06f, 2.0f)); }), st); break;
        case 8: { juce::Path q; q.startNewSubPath (P (3, 21)); q.lineTo (P (12, 12)); q.quadraticTo (P (14, 10.5f), P (21, 8)); g.strokePath (q, st);
                  juce::Path d2; d2.startNewSubPath (P (12, 12)); d2.lineTo (P (21, 3)); float dl[] { 1.2f * s, 1.8f * s }; juce::PathStrokeType (1.0f * s).createDashedStroke (d2, d2, dl, 2); g.setColour (c.withAlpha (0.5f)); g.fillPath (d2); g.setColour (c); break; }
        case 9: { const float hs[] { 12, 7, 10 }; for (int k = 0; k < 3; ++k) { g.drawRoundedRectangle (juce::Rectangle<float> (P (3.5f + k * 6.5f, 21 - hs[k]), P (8.5f + k * 6.5f, 21)), 1.2f * s, 1.5f * s); g.drawLine (juce::Line<float> (P (3.5f + k * 6.5f, 21 - hs[k] - 2.5f), P (8.5f + k * 6.5f, 21 - hs[k] - 2.5f)), 1.5f * s); } break; }
        case 10: for (int k = -2; k <= 2; ++k) { juce::Path q; q.startNewSubPath (P (12, 21)); q.quadraticTo (P (12 + k * 2.0f, 12), P (12 + k * 4.5f, 3)); g.strokePath (q, st); } break;
        case 11: for (int k = 0; k < 3; ++k) { g.setColour (c.withAlpha (k == 1 ? 1.0f : 0.55f)); g.strokePath (fn (2, 22, [k] (float u) { return 12 - 6 * std::sin (u * 6.2832f * 1.2f + k * 0.5f); }), st); } break;
        case 12: g.strokePath (fn (2, 22, [] (float u) { return 7 + 11 * (1 - std::abs (std::cos (u * 3.1416f * 4.5f))) * 0.9f; }, 80), st); break;
        case 13: { juce::Path q; for (int i = 0; i <= 80; ++i) { const float u = i / 80.0f, th = u * 6.2832f * 2.2f, rr = 1 + u * 9; const auto pt = P (12 + std::cos (th) * rr, 12 + std::sin (th) * rr); i ? q.lineTo (pt) : q.startNewSubPath (pt); } g.strokePath (q, st); break; }
        case 14: { for (int k = 0; k < 3; ++k) { g.setColour (c.withAlpha (0.45f)); g.drawLine (juce::Line<float> (P (3 + k * 4, 21), P (3 + k * 4, 21 - (10 - k * 3))), 1.6f * s);
                       g.setColour (c); g.drawLine (juce::Line<float> (P (11 + k * 4, 21), P (11 + k * 4, 21 - (10 - k * 3))), 1.6f * s); }
                   juce::Path ar; ar.startNewSubPath (P (4, 5)); ar.lineTo (P (20, 5)); ar.startNewSubPath (P (17, 2.5f)); ar.lineTo (P (20, 5)); ar.lineTo (P (17, 7.5f)); g.strokePath (ar, juce::PathStrokeType (1.4f * s)); break; }
        case 15: for (int k = 0; k < 5; ++k) { g.setColour (c.withAlpha (1.0f - k * 0.17f)); const float hh = 15 * std::pow (0.7f, (float) k); g.drawLine (juce::Line<float> (P (4 + k * 4, 20), P (4 + k * 4, 20 - hh)), 1.8f * s); } break;
        case 16: { g.drawLine (juce::Line<float> (P (4, 20), P (4, 4)), 1.8f * s); for (int k = 0; k < 16; ++k) { const float x = 6 + k * 1.0f + hsh ((float) k) * 0.8f, hh = 13 * std::exp (-k / 6.0f) * (0.5f + 0.5f * hsh (k + 3.0f));
                       g.setColour (c.withAlpha (0.35f + 0.5f * std::exp (-k / 6.0f))); g.drawLine (juce::Line<float> (P (x, 20), P (x, 20 - hh)), 0.9f * s); } break; }
        case 17: { g.drawEllipse (juce::Rectangle<float> (P (2.5f, 2.5f), P (21.5f, 21.5f)), 1.4f * s);
                   g.strokePath (fn (5, 19, [] (float u) { return 12 - 6 * std::exp (-u * 3) * std::sin (u * 6.2832f * 3); }, 60), st); break; }
        default: { g.drawEllipse (juce::Rectangle<float> (P (2.5f, 6), P (14.5f, 18)), 1.6f * s); g.drawEllipse (juce::Rectangle<float> (P (9.5f, 6), P (21.5f, 18)), 1.6f * s); break; }
    }
}
}   // namespace fxviz

static int fxVisuals (const juce::String& outDir, int from, int to)
{
    using namespace ss::ui;
    juce::ScopedJuceInitialiser_GUI gui;
    nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4);
    const auto colC = juce::Colour (0xffb466e0), W = juce::Colours::white, card = juce::Colour (0xff0b0b0e);
    soundColours().c = colC;
    juce::File dir (outDir); dir.createDirectory();
    const auto fxs = fxviz::effects();
    auto save = [&] (const juce::Image& im, juce::File f, bool jpg = false) { f.deleteFile(); juce::FileOutputStream o (f); if (jpg) { juce::JPEGImageFormat j; j.setQuality (0.92f); j.writeImageToStream (im, o); } else { juce::PNGImageFormat p; p.writeImageToStream (im, o); } };
    const double period = 4.0; const int fps = 20, nf = (int) (period * fps);
    auto amt = [&] (double t) { return (float) (0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * t / period)); };
    auto knobTag = [&] (juce::Graphics& g, juce::Point<float> c, float a)
    { nightui::drawKnob (g, c, 7.0f, a, colC, 0.0f, juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f);
      g.setColour (W.withAlpha (0.75f)); g.setFont (body (10.5f, true)); g.drawText (juce::String (juce::roundToInt (a * 100)) + "%", juce::Rectangle<float> (c.x + 12, c.y - 7, 40, 14), juce::Justification::centredLeft); };
    // 1) the 20 designs for each effect
    const int cols = 5, rows = 4, cw = 196, chh = 156, stageH = 124, Wd = 20 + cols * (cw + 10) + 10, Hd = 78 + rows * (chh + 10) + 6;
    for (int e = from; e < juce::jmin (to, (int) fxs.size()); ++e)
    {
        const auto& fx = fxs[(size_t) e];
        auto fd = dir.getChildFile ("fx" + juce::String (e)); fd.createDirectory();
        for (int fi = 0; fi < nf; ++fi)
        {
            const float t = (float) fi / fps, a = amt (t);
            juce::Image im (juce::Image::RGB, Wd, Hd, true); juce::Graphics g (im); g.fillAll (juce::Colour (0xff050506));
            g.setColour (W); g.setFont (heading (22.0f)); g.drawText (fx.name, 20, 12, 400, 28, juce::Justification::left);
            g.setColour (W.withAlpha (0.75f)); g.setFont (body (12.5f)); g.drawText (fx.does, 20, 40, Wd - 300, 16, juce::Justification::left);
            g.setColour (colC.brighter (0.3f)); g.drawText ("Turning it up: " + fx.shows, 20, 56, Wd - 300, 16, juce::Justification::left);
            knobTag (g, { (float) Wd - 120, 34 }, a); g.setColour (W.withAlpha (0.5f)); g.setFont (body (10.5f)); g.drawText ("amount", Wd - 128, 46, 60, 14, juce::Justification::left);
            for (int s = 0; s < 20; ++s)
            {
                const auto cell = juce::Rectangle<float> (20.0f + (s % cols) * (cw + 10), 78.0f + (s / cols) * (chh + 10), (float) cw, (float) chh);
                g.setColour (card); g.fillRoundedRectangle (cell, 12.0f);
                { juce::Graphics::ScopedSaveState ss (g); const auto stage = cell.withHeight ((float) stageH).reduced (10, 8); g.reduceClipRegion (cell.withHeight ((float) stageH).toNearestInt());
                  fxviz::drawStyle (g, stage, s, fx, t, a, colC); }
                g.setColour (W.withAlpha (0.82f)); g.setFont (body (11.5f, true)); g.drawText (juce::String (s + 1) + "  " + fxviz::styleNames[s], cell.withTop (cell.getY() + stageH + 4).withHeight (20).reduced (10, 0), juce::Justification::centredLeft);
            }
            save (im, fd.getChildFile ("f_" + juce::String (fi).paddedLeft ('0', 4) + ".png"));
        }
        std::cout << "fx " << e << " " << fx.name << std::endl;
    }
    if (from == 0)
    {
        // 2) the waveform boxes: every effect's waveform box together
        auto fd = dir.getChildFile ("waves"); fd.createDirectory();
        const int wc = 4, ww = 300, wh = 120, WW = 20 + wc * (ww + 12) + 8, HH = 60 + 5 * (wh + 34) + 6;
        for (int fi = 0; fi < nf; ++fi)
        {
            const float t = (float) fi / fps, a = amt (t);
            juce::Image im (juce::Image::RGB, WW, HH, true); juce::Graphics g (im); g.fillAll (juce::Colour (0xff050506));
            g.setColour (W); g.setFont (heading (22.0f)); g.drawText ("The waveform box: how each effect changes a hit (faint = before, lit = after)", 20, 12, WW - 200, 28, juce::Justification::left);
            knobTag (g, { (float) WW - 110, 26 }, a);
            for (int e = 0; e < (int) fxs.size(); ++e)
            {
                const auto cell = juce::Rectangle<float> (20.0f + (e % wc) * (ww + 12), 56.0f + (e / wc) * (wh + 34), (float) ww, (float) wh + 26);
                g.setColour (card); g.fillRoundedRectangle (cell, 12.0f);
                fxviz::drawWaveBox (g, cell.withHeight ((float) wh).reduced (10, 8), fxs[(size_t) e], t, a, colC);
                g.setColour (W.withAlpha (0.85f)); g.setFont (body (12.0f, true)); g.drawText (fxs[(size_t) e].name, cell.withTop (cell.getY() + wh).withHeight (24).reduced (12, 0), juce::Justification::centredLeft);
            }
            save (im, fd.getChildFile ("f_" + juce::String (fi).paddedLeft ('0', 4) + ".png"));
        }
        // 3) the icons: a sheet, and the Add an effect menu with them
        {
            const int ic = 5, cwI = 210, chI = 120, WW2 = 20 + ic * (cwI + 10) + 10, HH2 = 70 + 4 * (chI + 10);
            juce::Image im (juce::Image::RGB, WW2 * 2, HH2 * 2, true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.fillAll (juce::Colour (0xff050506));
            g.setColour (W); g.setFont (heading (22.0f)); g.drawText ("An icon for each effect (left: as it sits in a list, right: chosen / hovered)", 20, 14, WW2 - 40, 28, juce::Justification::left);
            for (int e = 0; e < (int) fxs.size(); ++e)
            {
                const auto cell = juce::Rectangle<float> (20.0f + (e % ic) * (cwI + 10), 60.0f + (e / ic) * (chI + 10), (float) cwI, (float) chI);
                g.setColour (card); g.fillRoundedRectangle (cell, 12.0f);
                fxviz::drawIcon (g, juce::Rectangle<float> (48, 48).withCentre ({ cell.getX() + 60, cell.getY() + 46 }), e, W.withAlpha (0.88f));
                drawGlow (g, { cell.getX() + 150, cell.getY() + 46 }, 40, colC, 0.25f);
                fxviz::drawIcon (g, juce::Rectangle<float> (48, 48).withCentre ({ cell.getX() + 150, cell.getY() + 46 }), e, colC.brighter (0.35f));
                g.setColour (W.withAlpha (0.88f)); g.setFont (body (13.0f, true)); g.drawText (fxs[(size_t) e].name, cell.withTop (cell.getBottom() - 30).withHeight (22), juce::Justification::centred);
            }
            save (im, dir.getChildFile ("FX icons.png"));
        }
        {
            const int WW3 = 1060, HH3 = 600;
            juce::Image im (juce::Image::RGB, WW3 * 2, HH3 * 2, true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.fillAll (juce::Colours::black);
            g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (16, 16, WW3 - 32, HH3 - 32, 14);
            g.setColour (W.withAlpha (0.5f)); g.setFont (body (12.0f)); g.drawText ("Add an effect", 40, 30, 200, 16, juce::Justification::left);
            const char* hints[] { "low + high, FX per band", "low + mid + high, FX per band", "crunch and grit", "warm, thicker tone", "bends the wave", "louder, cuts the peaks", "shape lows, mids, highs", "darken or thin it out",
                                  "evens out, more punch", "squash each band", "wider, more layered", "thick, slightly detuned", "jet-like sweep", "swirly, moving tone", "metallic frequency shift", "echoes", "space and tail", "real rooms, textures", "gain, width, pan, mono" };
            for (int e = 0; e < (int) fxs.size(); ++e)
            {
                const int col = e < 10 ? 0 : 1, row = e < 10 ? e : e - 10;
                const float x = 40.0f + col * 500, y = 58.0f + row * 52;
                const bool hov = e == 3;
                if (hov) drawGlow (g, { x + 14, y + 14 }, 26, colC, 0.25f);
                fxviz::drawIcon (g, juce::Rectangle<float> (26, 26).withCentre ({ x + 14, y + 14 }), e, hov ? colC.brighter (0.35f) : W.withAlpha (0.82f));
                g.setColour (hov ? colC.brighter (0.35f) : W.withAlpha (0.9f)); g.setFont (body (15.0f, true)); g.drawText (fxs[(size_t) e].name, (int) x + 40, (int) y + 4, 200, 20, juce::Justification::left);
                g.setColour (W.withAlpha (0.45f)); g.setFont (body (12.5f)); g.drawText (hints[e], (int) x + 200, (int) y + 4, 240, 20, juce::Justification::right);
            }
            save (im, dir.getChildFile ("Add an effect menu with icons.png"));
        }
    }
    return 0;
}

// The real editor in the night design, Simple view, snapshotted at 2x (checking V10 against the mockups)
static int nightShot (const juce::String& outFile, int tab, const juce::String& sndA, const juce::String& sndB, bool advancedView)
{
    using namespace ss::ui;
    juce::ScopedJuceInitialiser_GUI gui;
    nightMode() = true;
    SoundStitchProcessor p; juce::String err;
    p.loadSound (0, juce::File (sndA), err); p.loadSound (1, juce::File (sndB), err);
    if (tab == 2)
    {   // the FX page with a few effects in, so it shows what it looks like in use
        auto& st = p.editSettings();
        st.chainA.effects.push_back (ss::createEffect ("Saturation")); st.chainA.effects.push_back (ss::createEffect ("Clipper"));
        st.chainB.effects.push_back (ss::createEffect ("EQ"));
        st.chainC.effects.push_back (ss::createEffect ("Compressor")); st.chainC.effects.push_back (ss::createEffect ("Reverb"));
        p.settingsChanged();
    }
    p.prepareToPlay (44100.0, 512); p.renderNow();
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto* e = dynamic_cast<SoundStitchEditor*> (ed.get());
    e->setUiScale (1.0f); e->setSimple (! advancedView);
    if (tab == 2) { e->showTab (2); e->selectEffectForTests (0, 0); }
    if (tab != 0) e->showTab (tab);
    setLook (4);
    soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
    e->lookChangedForTests();
    for (int i = 0; i < 6; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (25);
    e->syncForTests();
    auto shot = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
    juce::File f (outFile); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat png; png.writeImageToStream (shot, o);
    std::cout << "night shot -> " << f.getFullPathName() << " " << shot.getWidth() << "x" << shot.getHeight() << std::endl;
    return 0;
}

int fxIdeas (const juce::String& outDir, int from, int to, bool still);
int fxIconIdeas (const juce::String& dataFile, const juce::String& outDir);
int fxIdeas2 (const juce::String& outDir, int from, int to, bool still, int round);
int rainMock (const juce::String& outDir);
int verbMock (const juce::String& outDir);
int v12Mock (const juce::String& outDir, const juce::String& what);
int fxPageMock (const juce::String& basePng, const juce::String& outDir, const juce::String& what);
int v11EngineTests(); int v12EngineTests(); int v12Shots (const juce::String&, const juce::String&);
int v11Shots (const juce::String& outDir, const juce::String& what);
int v11UiTests();
int v13EngineTests(); int v13UiTests(); int v15UiTests (const juce::String& pictures); int v16Tests (const juce::String& pictures); int v16Net(); int v16Modes(); int v17Tests (const juce::String& pictures); int designerShots (const juce::File&); int v16Pictures (const juce::File&, const juce::String& how); int v16FlangerMenu (const juce::File&, const juce::String& how); int v13Shots (const juce::String&, const juce::String&); int v13MoreShots (const juce::File&, const juce::String&); int v13Tour (const juce::File&, const juce::String&, bool, int); int v15Sizes (const juce::File&, const juce::String&); int v15Pages (const juce::File&, const juce::String&); int v15Promo (const juce::File&, const juce::String&); int v15Window (const juce::File&);
int sounds13 (const juce::File&, const juce::String&, const juce::File&);
int main (int argc, char** argv)
{
   #if ! SS_ENGINE_ONLY
    if (argc > 4 && juce::String (argv[1]) == "--sounds13") return sounds13 (juce::File (argv[2]), argv[3], juce::File (argv[4]));
    if (argc > 1 && juce::String (argv[1]) == "--v11ui") return v11UiTests();
    if (argc > 3 && juce::String (argv[1]) == "--v11shots") return v11Shots (argv[2], argv[3]);
    if (argc > 3 && juce::String (argv[1]) == "--v12shots") return v12Shots (argv[2], argv[3]);
    if (argc > 3 && juce::String (argv[1]) == "--fxiconideas") return fxIconIdeas (argv[2], argv[3]);
    if (argc > 2 && juce::String (argv[1]) == "--rain") return rainMock (argv[2]);
    if (argc > 3 && juce::String (argv[1]) == "--v12") return v12Mock (argv[2], argv[3]);
    if (argc > 2 && juce::String (argv[1]) == "--verb12") return verbMock (argv[2]);
    if (argc > 4 && juce::String (argv[1]) == "--fxpage") return fxPageMock (argv[2], argv[3], argv[4]);
    if (argc > 4 && juce::String (argv[1]) == "--fxideas2") return fxIdeas2 (argv[2], juce::String (argv[3]).getIntValue(), juce::String (argv[4]).getIntValue(), argc > 5, 2);
    if (argc > 4 && juce::String (argv[1]) == "--fxideas3") return fxIdeas2 (argv[2], juce::String (argv[3]).getIntValue(), juce::String (argv[4]).getIntValue(), argc > 5, 3);
    if (argc > 4 && juce::String (argv[1]) == "--fxideas4") return fxIdeas2 (argv[2], juce::String (argv[3]).getIntValue(), juce::String (argv[4]).getIntValue(), argc > 5, 4);
    if (argc > 4 && juce::String (argv[1]) == "--fxideas5") return fxIdeas2 (argv[2], juce::String (argv[3]).getIntValue(), juce::String (argv[4]).getIntValue(), argc > 5, 5);
    if (argc > 4 && juce::String (argv[1]) == "--fxideas") return fxIdeas (argv[2], juce::String (argv[3]).getIntValue(), juce::String (argv[4]).getIntValue(), argc > 5);
   #endif
    if (argc > 1 && juce::String (argv[1]) == "--v11engine") return v11EngineTests();
    if (argc > 1 && juce::String (argv[1]) == "--v13ui") return v13UiTests();
    if (argc > 1 && juce::String (argv[1]) == "--v15ui") return v15UiTests (argc > 2 ? juce::String (argv[2]) : juce::String());
    if (argc > 1 && juce::String (argv[1]) == "--v16") return v16Tests (argc > 2 ? juce::String (argv[2]) : juce::String());
    if (argc > 1 && juce::String (argv[1]) == "--v16net") return v16Net();
    if (argc > 1 && juce::String (argv[1]) == "--v17") return v17Tests (argc > 2 ? juce::String (argv[2]) : juce::String());
    if (argc > 1 && juce::String (argv[1]) == "--v16modes") return v16Modes();
    if (argc > 2 && juce::String (argv[1]) == "--v16pics") return v16Pictures (juce::File (argv[2]), argc > 3 ? juce::String (argv[3]) : juce::String());
    if (argc > 2 && juce::String (argv[1]) == "--v16flangers") return v16FlangerMenu (juce::File (argv[2]), argc > 3 ? juce::String (argv[3]) : juce::String());
    if (argc > 2 && juce::String (argv[1]) == "--window") return v15Window (juce::File (argv[2]));
    if (argc > 2 && juce::String (argv[1]) == "--designer") return designerShots (juce::File (argv[2]));
    if (argc > 3 && juce::String (argv[1]) == "--v13shots") return v13Shots (argv[2], argv[3]);
    if (argc > 3 && juce::String (argv[1]) == "--tour") { const juce::String how = argc > 4 ? argv[4] : ""; if (how == "size") return v15Sizes (juce::File (argv[2]), argv[3]); if (how == "promo") return v15Promo (juce::File (argv[2]), argv[3]); if (how == "pages") return v15Pages (juce::File (argv[2]), argv[3]); return v13Tour (juce::File (argv[2]), argv[3], how == "v15", how.startsWith ("menu") ? how.getLastCharacters (1).getIntValue() : how.startsWith ("win") ? 20 + how.getLastCharacters (1).getIntValue() : -1); }
    if (argc > 3 && juce::String (argv[1]) == "--v13more") return v13MoreShots (juce::File (argv[2]), argv[3]);
    if (argc > 1 && juce::String (argv[1]) == "--v13engine") { juce::ScopedJuceInitialiser_GUI gui13; return v13EngineTests(); }
    if (argc > 1 && juce::String (argv[1]) == "--v12engine") { juce::ScopedJuceInitialiser_GUI gui12; return v12EngineTests(); }
    if (argc > 2 && juce::String (argv[1]) == "--analyse")
    {
        juce::ScopedJuceInitialiser_GUI gui;
        juce::StringArray files; for (int i = 3; i < argc; ++i) files.add (argv[i]);
        return analyseFiles (files, juce::File (argv[2]));
    }
   #if ! SS_ENGINE_ONLY
    if (argc > 3 && juce::String (argv[1]) == "--null") return nullFiles (argv[2], argv[3]);
    if (argc > 4 && juce::String (argv[1]) == "--looks") return lookShots (argv[2], argv[3], argv[4]);
    if (argc > 2 && juce::String (argv[1]) == "--icons") { juce::ScopedJuceInitialiser_GUI gui; return iconSheet (argv[2]); }
    if (argc > 4 && juce::String (argv[1]) == "--fxviz") return fxVisuals (argv[2], juce::String (argv[3]).getIntValue(), juce::String (argv[4]).getIntValue());
    if (argc > 2 && juce::String (argv[1]) == "--icongifs") return iconAndEnvelopeGifs (argv[2]);
    if (argc > 4 && juce::String (argv[1]) == "--blend3") return layoutIdeas3 (argv[2], argv[3], true, argv[4]);
    if (argc > 3 && juce::String (argv[1]) == "--final3") return layoutIdeas3 (argv[2], argv[3], true);
    if (argc > 3 && juce::String (argv[1]) == "--layouts3") return layoutIdeas3 (argv[2], argv[3]);
    if (argc > 3 && juce::String (argv[1]) == "--layouts2") return layoutIdeas2 (argv[2], argv[3]);
    if (argc > 3 && juce::String (argv[1]) == "--layouts") return layoutIdeas (argv[2], argv[3]);
    if (argc > 2 && juce::String (argv[1]) == "--v11anims") return v11Anims (argv[2]);
    if (argc > 2 && juce::String (argv[1]) == "--mockpages") return mockupPages (argv[2]);
    if (argc > 2 && juce::String (argv[1]) == "--nightshot")
        return nightShot (argv[2], argc > 3 ? juce::String (argv[3]).getIntValue() : 0, argc > 4 ? juce::String (argv[4]) : juce::String ("/tmp/mocksnd/808 - SKYCORE EXODiA.wav"),
                          argc > 5 ? juce::String (argv[5]) : juce::String ("/tmp/mocksnd/808 - Spinz 2020.wav"), argc > 6);
    if (argc > 2 && juce::String (argv[1]) == "--explore22") return iconExplore5 (argv[2], 22);
    if (argc > 2 && juce::String (argv[1]) == "--explore21") return iconExplore5 (argv[2], 21);
    if (argc > 2 && juce::String (argv[1]) == "--explore20") return iconExplore5 (argv[2], 20);
    if (argc > 2 && juce::String (argv[1]) == "--explore19") return iconExplore5 (argv[2], 19);
    if (argc > 2 && juce::String (argv[1]) == "--explore18") return iconExplore5 (argv[2], 18);
    if (argc > 2 && juce::String (argv[1]) == "--explore17") return iconExplore5 (argv[2], 17);
    if (argc > 2 && juce::String (argv[1]) == "--explore16") return iconExplore5 (argv[2], 16);
    if (argc > 2 && juce::String (argv[1]) == "--explore15") return iconExplore5 (argv[2], 15);
    if (argc > 2 && juce::String (argv[1]) == "--explore14") return iconExplore5 (argv[2], 14);
    if (argc > 2 && juce::String (argv[1]) == "--explore13") return iconExplore5 (argv[2], 13);
    if (argc > 2 && juce::String (argv[1]) == "--explore12") return iconExplore5 (argv[2], 12);
    if (argc > 2 && juce::String (argv[1]) == "--explore11") return iconExplore5 (argv[2], 11);
    if (argc > 2 && juce::String (argv[1]) == "--explore10") return iconExplore5 (argv[2], 10);
    if (argc > 2 && juce::String (argv[1]) == "--explore9") return iconExplore5 (argv[2], 9);
    if (argc > 2 && juce::String (argv[1]) == "--explore8") return iconExplore5 (argv[2], 8);
    if (argc > 2 && juce::String (argv[1]) == "--explore7") return iconExplore5 (argv[2], 7);
    if (argc > 2 && juce::String (argv[1]) == "--explore6") return iconExplore5 (argv[2], 6);
    if (argc > 2 && juce::String (argv[1]) == "--explore5") return iconExplore5 (argv[2], 5);
    if (argc > 2 && juce::String (argv[1]) == "--explore4") return iconExplore4 (argv[2]);
    if (argc > 2 && juce::String (argv[1]) == "--explore3") return iconExplore3 (argv[2]);
    if (argc > 3 && juce::String (argv[1]) == "--uitime") return uiTime (argv[2], argv[3]);
    if (argc > 2 && juce::String (argv[1]) == "--explore") { juce::ScopedJuceInitialiser_GUI gui; return iconExplore (argv[2]); }
    if (argc > 2 && juce::String (argv[1]) == "--design2") { juce::ScopedJuceInitialiser_GUI gui; return designRound2 (argv[2]); }
    if (argc > 2 && juce::String (argv[1]) == "--icon-motion") { juce::ScopedJuceInitialiser_GUI gui; return iconMotion (argv[2]); }
    if (argc > 4 && juce::String (argv[1]) == "--motion") return motionShots (argv[2], argv[3], argv[4]);
    if (argc > 4 && juce::String (argv[1]) == "--motion6") return motion6 (argv[2], argv[3], argv[4]);
   #endif
    engineTests();
    failures += v11EngineTests(); failures += v12EngineTests(); failures += v13EngineTests();
   #if ! SS_ENGINE_ONLY
    undoTests();
    blendColourTests();
    nullTests();
    failures += v11UiTests();
    interfaceTests (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
   #else
    juce::ignoreUnused (argc, argv);
   #endif
    std::cout << (failures == 0 ? "ALL TESTS PASSED" : juce::String (failures) + " TEST(S) FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
