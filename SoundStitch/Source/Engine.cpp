#include "Engine.h"

namespace ss
{
namespace
{
std::vector<float> monoOf (const juce::AudioBuffer<float>& b)
{
    std::vector<float> m ((size_t) b.getNumSamples(), 0.0f);
    const int chans = juce::jmax (1, b.getNumChannels());
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
    {
        const auto* d = b.getReadPointer (ch);
        for (int i = 0; i < b.getNumSamples(); ++i) m[(size_t) i] += d[i] / (float) chans;
    }
    return m;
}

float rmsRange (const juce::AudioBuffer<float>& b, int start, int len)
{
    start = juce::jlimit (0, b.getNumSamples(), start);
    len = juce::jlimit (0, b.getNumSamples() - start, len);
    if (len <= 0) return 0.0f;
    double s = 0;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = start; i < start + len; ++i) { const double v = b.getSample (ch, i); s += v * v; }
    return (float) std::sqrt (s / (len * juce::jmax (1, b.getNumChannels())));
}

// Resamples [start, start+len) of `in` (input rate) so that it plays `speed` input samples per output sample.
juce::AudioBuffer<float> resample (const juce::AudioBuffer<float>& in, int start, int len, double speed)
{
    // Pad before and after so the interpolator has history and the region may start before 0 / end past the end.
    const int pre = juce::jmax (0, -start);
    start = juce::jmax (0, start);
    len = juce::jmax (0, juce::jmin (len - pre, in.getNumSamples() - start));
    const int outLen = (int) std::ceil ((pre + len) / speed);
    juce::AudioBuffer<float> out (2, juce::jmax (1, outLen));
    out.clear();
    if (len <= 0) return out;
    for (int ch = 0; ch < 2; ++ch)
    {
        std::vector<float> src ((size_t) (pre + len + 512), 0.0f);
        const auto* d = in.getReadPointer (juce::jmin (ch, in.getNumChannels() - 1));
        for (int i = 0; i < len; ++i) src[(size_t) (pre + i)] = d[start + i];
        if (std::abs (speed - 1.0) < 1.0e-9)
        {
            for (int i = 0; i < juce::jmin (outLen, pre + len); ++i) out.setSample (ch, i, src[(size_t) i]);
            continue;
        }
        juce::WindowedSincInterpolator interp;
        interp.process (speed, src.data(), out.getWritePointer (ch), outLen, (int) src.size(), 0);
    }
    return out;
}
}

// ---- Analysis --------------------------------------------------------------------------------------------------------
double hzToMidi (double hz) { return hz > 0 ? 69.0 + 12.0 * std::log2 (hz / 440.0) : 0.0; }
juce::String noteName (double hz)
{
    if (hz <= 0) return "-";
    static const char* names[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int m = juce::roundToInt (hzToMidi (hz));
    return juce::String (names[((m % 12) + 12) % 12]) + juce::String (m / 12 - 1);
}

int nearestZeroCrossing (const float* x, int n, int index, int radius, int wantSlope)
{
    if (n < 2) return 0;
    index = juce::jlimit (0, n - 2, index);
    int best = index;
    float bestAbs = std::numeric_limits<float>::max();
    for (int d = 0; d <= radius; ++d)
        for (int s : { index - d, index + d })
        {
            if (s < 0 || s >= n - 1) continue;
            const bool crosses = (x[s] <= 0.0f && x[s + 1] > 0.0f) || (x[s] >= 0.0f && x[s + 1] < 0.0f);
            if (! crosses) continue;
            const int slope = x[s + 1] > x[s] ? 1 : -1;
            if (wantSlope != 0 && slope != wantSlope) continue;
            const int at = std::abs (x[s]) <= std::abs (x[s + 1]) ? s : s + 1;
            const float a = std::abs (x[at]) + (float) d * 1.0e-7f;
            if (a < bestAbs) { bestAbs = a; best = at; }
            if (d > 0 && bestAbs < std::numeric_limits<float>::max()) return best;
        }
    return best;
}

double detectPitch (const float* x, int n, double sr, float* confidence)
{
    if (confidence) *confidence = 0.0f;
    if (n < 64) return 0.0;
    // Down to about 8 kHz (plenty for 25 .. 1000 Hz), after a low-pass, so the search is quick.
    const int dec = juce::jmax (1, (int) (sr / 8000.0));
    const double fs = sr / dec;
    std::vector<float> y;
    y.reserve ((size_t) (n / dec + 1));
    double lp1 = 0, lp2 = 0;
    const double a = std::exp (-juce::MathConstants<double>::twoPi * 1800.0 / sr);
    for (int i = 0; i < n; ++i)
    {
        lp1 = a * lp1 + (1 - a) * x[i];
        lp2 = a * lp2 + (1 - a) * lp1;
        if (i % dec == 0) y.push_back ((float) lp2);
    }
    const int tauMin = juce::jmax (2, (int) (fs / 1000.0)), tauMax = (int) (fs / 25.0);
    const int N = (int) y.size() - tauMax - 1;
    if (N < tauMax) return 0.0;
    const int W = juce::jmin (N, (int) (fs * 0.25));
    std::vector<double> d ((size_t) tauMax + 2, 0.0), cmnd ((size_t) tauMax + 2, 1.0);
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        double s = 0;
        for (int j = 0; j < W; ++j) { const double v = y[(size_t) j] - y[(size_t) (j + tau)]; s += v * v; }
        d[(size_t) tau] = s;
    }
    double running = 0;
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        running += d[(size_t) tau];
        cmnd[(size_t) tau] = running > 0 ? d[(size_t) tau] * tau / running : 1.0;
    }
    int tau = -1;
    for (int t = tauMin; t < tauMax; ++t)
        if (cmnd[(size_t) t] < 0.15)
        {
            while (t + 1 < tauMax && cmnd[(size_t) t + 1] < cmnd[(size_t) t]) ++t;
            tau = t;
            break;
        }
    if (tau < 0)
    {
        double best = 1e9;
        for (int t = tauMin; t < tauMax; ++t) if (cmnd[(size_t) t] < best) { best = cmnd[(size_t) t]; tau = t; }
        if (best > 0.45) return 0.0;
    }
    // Parabolic interpolation for a fraction of a sample.
    double t = tau;
    if (tau > 1 && tau < tauMax)
    {
        const double s0 = cmnd[(size_t) tau - 1], s1 = cmnd[(size_t) tau], s2 = cmnd[(size_t) tau + 1];
        const double den = s0 + s2 - 2 * s1;
        if (std::abs (den) > 1e-12) t += 0.5 * (s0 - s2) / den;
    }
    if (confidence) *confidence = (float) juce::jlimit (0.0, 1.0, 1.0 - cmnd[(size_t) tau]);
    return fs / t;
}

Analysis analyse (const juce::AudioBuffer<float>& audio, double sr)
{
    Analysis r;
    const auto m = monoOf (audio);
    const int n = (int) m.size();
    if (n == 0) return r;
    for (auto v : m) r.peak = juce::jmax (r.peak, std::abs (v));
    const float thr = juce::jmax (r.peak * 0.03f, 1.0e-4f);
    int on = 0;
    while (on < n && std::abs (m[(size_t) on]) < thr) ++on;
    if (on >= n) on = 0;
    // back to where the wave leaves zero
    int z = on;
    const int back = (int) (0.01 * sr);
    while (z > 0 && on - z < back && (m[(size_t) z - 1] > 0) == (m[(size_t) on] > 0) && std::abs (m[(size_t) z - 1]) > 1.0e-5f) --z;
    r.onset = z;

    // The click: high-frequency energy (above ~1.5 kHz) in 1 ms steps; the snap is over when it falls 20 dB below its peak.
    const int hop = juce::jmax (1, (int) (0.001 * sr));
    std::vector<float> env;
    {
        double lp = 0;
        const double a = std::exp (-juce::MathConstants<double>::twoPi * 1500.0 / sr);
        double acc = 0; int cnt = 0;
        for (int i = r.onset; i < juce::jmin (n, r.onset + (int) (0.15 * sr)); ++i)
        {
            lp = a * lp + (1 - a) * m[(size_t) i];
            const double hp = m[(size_t) i] - lp;
            acc += hp * hp; ++cnt;
            if (cnt == hop) { env.push_back ((float) std::sqrt (acc / cnt)); acc = 0; cnt = 0; }
        }
    }
    int peakAt = 0;
    for (int i = 0; i < juce::jmin ((int) env.size(), 60); ++i) if (env[(size_t) i] > env[(size_t) peakAt]) peakAt = i;
    int endMs = peakAt;
    const float floor = env.empty() ? 0.0f : env[(size_t) peakAt] * 0.1f;
    while (endMs < (int) env.size() && env[(size_t) endMs] > floor) ++endMs;
    endMs = juce::jlimit (2, 80, endMs);
    r.transientEnd = nearestZeroCrossing (m.data(), n, r.onset + endMs * hop, (int) (0.003 * sr), 0);

    // The note: where the sound has settled. 808s start a little sharp (their pitch drops into the note over the first
    // 100 ms or so), so the note is read from 150 ms in, over half a second; shorter sounds use what they have.
    int start = juce::jmax (r.transientEnd + (int) (0.02 * sr), r.onset + (int) (0.15 * sr));
    if (n - start < (int) (0.2 * sr)) start = juce::jmin (n - 1, r.transientEnd + (int) (0.02 * sr));
    const int len = juce::jmin (n - start, (int) (0.5 * sr));
    float conf = 0;
    r.pitchHz = len > (int) (0.05 * sr) ? detectPitch (m.data() + start, len, sr, &conf) : 0.0;
    r.confidence = conf;
    return r;
}

// ---- Sound / Settings state ----------------------------------------------------------------------------------------
juce::ValueTree Sound::toTree() const
{
    juce::ValueTree t ("SOUND");
    t.setProperty ("name", name, nullptr);
    t.setProperty ("path", path, nullptr);
    if (! loaded()) return t;
    {
        juce::FlacAudioFormat flac;
        juce::MemoryBlock block;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream> (block, false);
        if (auto w = flac.createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (sampleRate)
                                                       .withNumChannels (audio.getNumChannels()).withBitsPerSample (24)))
        {
            w->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
            w.reset();
            t.setProperty ("flac", block.toBase64Encoding(), nullptr);
        }
    }
    return t;
}
void Sound::fromTree (const juce::ValueTree& t)
{
    name = t.getProperty ("name").toString();
    path = t.getProperty ("path").toString();
    audio.setSize (2, 0);
    juce::MemoryBlock block;
    if (! block.fromBase64Encoding (t.getProperty ("flac").toString()) || block.getSize() == 0) return;
    juce::FlacAudioFormat flac;
    if (auto reader = std::unique_ptr<juce::AudioFormatReader> (flac.createReaderFor (new juce::MemoryInputStream (block, false), true)))
    {
        sampleRate = reader->sampleRate;
        audio.setSize (2, (int) reader->lengthInSamples);
        reader->read (&audio, 0, (int) reader->lengthInSamples, 0, true, true);
        if (reader->numChannels == 1) audio.copyFrom (1, 0, audio, 0, 0, audio.getNumSamples());
        analysis = analyse (audio, sampleRate);
    }
}

juce::ValueTree Settings::toTree() const
{
    juce::ValueTree t ("SETTINGS");
    t.setProperty ("swapped", swapped, nullptr);
    t.setProperty ("keepMs", keepMs, nullptr);
    t.setProperty ("fadeMs", fadeMs, nullptr);
    t.setProperty ("bodyStartMs", bodyStartMs, nullptr);
    t.setProperty ("bodyLengthS", bodyLengthS, nullptr);
    t.setProperty ("keyAuto", keyAuto, nullptr);
    t.setProperty ("keyNote", keyNote, nullptr);
    t.setProperty ("semisA", semisA, nullptr);
    t.setProperty ("semisB", semisB, nullptr);
    t.setProperty ("autoMatch", autoMatch, nullptr);
    t.setProperty ("phaseAlign", phaseAlign, nullptr);
    t.setProperty ("snapZero", snapZero, nullptr);
    t.setProperty ("xfadeMs", xfadeMs, nullptr);
    t.setProperty ("balance", balance, nullptr);
    t.setProperty ("outputDb", outputDb, nullptr);
    t.setProperty ("subFrom", subFrom, nullptr);
    t.setProperty ("midFrom", midFrom, nullptr);
    t.appendChild (chainA.toTree ("CHAIN_A"), nullptr);
    t.appendChild (chainB.toTree ("CHAIN_B"), nullptr);
    t.appendChild (chainC.toTree ("CHAIN_C"), nullptr);
    return t;
}
void Settings::fromTree (const juce::ValueTree& t)
{
    Settings d;
    swapped = t.getProperty ("swapped", d.swapped);
    keepMs = t.getProperty ("keepMs", d.keepMs);
    fadeMs = t.getProperty ("fadeMs", d.fadeMs);
    bodyStartMs = t.getProperty ("bodyStartMs", d.bodyStartMs);
    bodyLengthS = t.getProperty ("bodyLengthS", d.bodyLengthS);
    keyAuto = t.getProperty ("keyAuto", d.keyAuto);
    keyNote = juce::jlimit (0, 11, (int) t.getProperty ("keyNote", d.keyNote));
    semisA = t.getProperty ("semisA", d.semisA);
    semisB = t.getProperty ("semisB", d.semisB);
    autoMatch = t.getProperty ("autoMatch", d.autoMatch);
    phaseAlign = t.getProperty ("phaseAlign", d.phaseAlign);
    snapZero = t.getProperty ("snapZero", d.snapZero);
    xfadeMs = t.getProperty ("xfadeMs", d.xfadeMs);
    balance = t.getProperty ("balance", d.balance);
    outputDb = t.getProperty ("outputDb", d.outputDb);
    subFrom = t.getProperty ("subFrom", d.subFrom);
    midFrom = t.getProperty ("midFrom", d.midFrom);
    chainA.fromTree (t.getChildWithName ("CHAIN_A"));
    chainB.fromTree (t.getChildWithName ("CHAIN_B"));
    chainC.fromTree (t.getChildWithName ("CHAIN_C"));
}

// ---- Render ------------------------------------------------------------------------------------------------------------
juce::AudioBuffer<float> render (const Sound& a, const Sound& b, const Settings& s, double sr, RenderInfo* info)
{
    RenderInfo localInfo;
    auto& inf = info ? *info : localInfo;
    inf = {};
    const Sound& hit = s.swapped ? b : a;
    const Sound& body = s.swapped ? a : b;
    const Chain& hitChain = s.swapped ? s.chainB : s.chainA;
    const Chain& bodyChain = s.swapped ? s.chainA : s.chainB;
    const float manualHit = s.swapped ? s.semisB : s.semisA, manualBody = s.swapped ? s.semisA : s.semisB;

    // ---- Key ----
    inf.hitNoteHz = hit.analysis.pitchHz;
    inf.bodyNoteHz = body.analysis.pitchHz;
    float hitShift = manualHit, bodyShift = manualBody;
    if (s.keyAuto)
    {
        hitShift = bodyShift = 0.0f;
        const double mb = hzToMidi (body.analysis.pitchHz), mh = hzToMidi (hit.analysis.pitchHz);
        const double ref = body.analysis.pitchHz > 0 ? mb : mh;
        if (ref > 0)
        {
            // the C (or the chosen key) nearest the body: the same note for both sounds
            const double target = s.keyNote + 12.0 * std::round ((ref - s.keyNote) / 12.0);
            if (body.analysis.pitchHz > 0) bodyShift = (float) (target - mb);
            if (hit.analysis.pitchHz > 0)
            {
                double sh = target - mh;
                while (sh > 12.0) sh -= 12.0;
                while (sh < -12.0) sh += 12.0;
                hitShift = (float) sh;
            }
        }
    }
    inf.hitShift = hitShift;
    inf.bodyShift = bodyShift;

    auto finish = [&] (juce::AudioBuffer<float> out)
    {
        s.chainC.process (out, sr);
        out.applyGain (juce::Decibels::decibelsToGain (s.outputDb));
        inf.lengthS = out.getNumSamples() / sr;
        inf.peakDb = juce::Decibels::gainToDecibels (out.getMagnitude (0, out.getNumSamples()), -100.0f);
        return out;
    };

    if (! hit.loaded() && ! body.loaded()) return {};
    if (! hit.loaded() || ! body.loaded())
    {
        // One sound only: it plays through its own chain and the combined chain.
        const Sound& one = hit.loaded() ? hit : body;
        const float shift = hit.loaded() ? hitShift : bodyShift;
        const double speed = (one.sampleRate / sr) * std::pow (2.0, shift / 12.0);
        auto out = resample (one.audio, one.analysis.onset, one.audio.getNumSamples() - one.analysis.onset, speed);
        (hit.loaded() ? hitChain : bodyChain).process (out, sr);
        return finish (std::move (out));
    }

    const double hitSpeed = (hit.sampleRate / sr) * std::pow (2.0, hitShift / 12.0);
    const double bodySpeed = (body.sampleRate / sr) * std::pow (2.0, bodyShift / 12.0);
    const auto hitMono = monoOf (hit.audio), bodyMono = monoOf (body.audio);

    // ---- The hit: its first `keep` ms (in the result's time) ----
    // the hit keeps its click and its punch: at least 18 ms (the first cycles of the kick), at most 60 ms
    const int autoKeepIn = juce::jlimit ((int) (0.018 * hit.sampleRate), (int) (0.06 * hit.sampleRate),
                                         hit.analysis.transientEnd - hit.analysis.onset + (int) (0.012 * hit.sampleRate));
    int K = s.keepMs > 0 ? (int) (s.keepMs * 0.001 * sr) : (int) (autoKeepIn / hitSpeed);
    K = juce::jlimit ((int) (0.001 * sr), (int) (0.5 * sr), K);
    if (s.snapZero)
    {
        // snap where the hit is cut to a zero crossing of the hit (input positions)
        const int inPos = hit.analysis.onset + (int) (K * hitSpeed);
        const int z = nearestZeroCrossing (hitMono.data(), (int) hitMono.size(), inPos, (int) (0.004 * hit.sampleRate));
        K = juce::jmax (1, (int) ((z - hit.analysis.onset) / hitSpeed));
    }
    const int X = juce::jmax (1, (int) (s.xfadeMs * 0.001 * sr));
    const int F = juce::jmax (X, (int) (s.fadeMs * 0.001 * sr));
    inf.keepMs = (float) (K * 1000.0 / sr);

    // ---- The body: from after its own click ----
    int bodyStartIn = s.bodyStartMs >= 0 ? body.analysis.onset + (int) (s.bodyStartMs * 0.001 * body.sampleRate)
                                         : body.analysis.transientEnd + (int) (0.0015 * body.sampleRate);   // a little past the click
    if (s.snapZero)
    {
        if (s.bodyStartMs >= 0)   // set by hand: the nearest crossing
            bodyStartIn = nearestZeroCrossing (bodyMono.data(), (int) bodyMono.size(), bodyStartIn, (int) (0.004 * body.sampleRate));
        else                      // auto: the next crossing after the click, never back into it
        {
            const int n = (int) bodyMono.size();
            for (int i = juce::jmax (0, bodyStartIn); i < juce::jmin (n - 1, bodyStartIn + (int) (0.01 * body.sampleRate)); ++i)
                if ((bodyMono[(size_t) i] <= 0.0f && bodyMono[(size_t) i + 1] > 0.0f) || (bodyMono[(size_t) i] >= 0.0f && bodyMono[(size_t) i + 1] < 0.0f))
                {
                    bodyStartIn = std::abs (bodyMono[(size_t) i]) <= std::abs (bodyMono[(size_t) i + 1]) ? i : i + 1;
                    break;
                }
        }
    }
    bodyStartIn = juce::jlimit (0, juce::jmax (0, body.audio.getNumSamples() - 1), bodyStartIn);
    inf.bodyStartMs = (float) ((bodyStartIn - body.analysis.onset) * 1000.0 / body.sampleRate);

    // tracks in the result's sample rate
    const int hitLenIn = (int) ((K + F + X + (int) (0.06 * sr)) * hitSpeed);
    auto hitTrack = resample (hit.audio, hit.analysis.onset, hitLenIn, hitSpeed);
    const int preOut = K + X;                         // the body also runs under the hit section (for the sub / mids)
    const int preIn = (int) (preOut * bodySpeed);
    int bodyEndIn = body.audio.getNumSamples();
    if (s.bodyLengthS > 0.01f) bodyEndIn = juce::jmin (bodyEndIn, bodyStartIn + (int) (s.bodyLengthS * body.sampleRate * std::pow (2.0, bodyShift / 12.0)));
    auto bodyTrack = resample (body.audio, bodyStartIn - preIn, bodyEndIn - (bodyStartIn - preIn), bodySpeed);
    int bodySeam = preOut;                            // where the body's start is in bodyTrack

    hitChain.process (hitTrack, sr);
    bodyChain.process (bodyTrack, sr);

    // ---- Phase align: move the body by up to half its period so its wave lines up with the hit's at the seam ----
    if (s.phaseAlign)
    {
        const double period = (body.analysis.pitchHz > 0 ? sr / (body.analysis.pitchHz * std::pow (2.0, bodyShift / 12.0)) : sr * 0.02);
        const int search = juce::jlimit (8, (int) (0.02 * sr), (int) (period * 0.5));
        const int w = juce::jmax (X * 2, (int) (0.003 * sr));
        double best = -1e9; int bestD = 0;
        for (int d = -search; d <= search; ++d)
        {
            double num = 0, ea = 0, eb = 0;
            for (int i = -w; i < w; ++i)
            {
                const int hi = K + i, bi = bodySeam + d + i;
                if (hi < 0 || hi >= hitTrack.getNumSamples() || bi < 0 || bi >= bodyTrack.getNumSamples()) continue;
                const float ha = (hitTrack.getSample (0, hi) + hitTrack.getSample (1, hi)) * 0.5f;
                const float bb = (bodyTrack.getSample (0, bi) + bodyTrack.getSample (1, bi)) * 0.5f;
                num += ha * bb; ea += ha * ha; eb += bb * bb;
            }
            const double c = (ea > 0 && eb > 0) ? num / std::sqrt (ea * eb) : 0.0;
            const double score = c - 0.0005 * std::abs (d) / search;   // prefer small moves
            if (score > best) { best = score; bestD = d; }
        }
        bodySeam = juce::jlimit (0, juce::jmax (0, bodyTrack.getNumSamples() - 1), bodySeam + bestD);
    }

    // ---- Levels ----
    float hitGain = 1.0f, bodyGain = 1.0f;
    if (s.autoMatch)
    {
        const int w = juce::jmax ((int) (0.004 * sr), juce::jmin (K, (int) (0.012 * sr)));
        const float rh = rmsRange (hitTrack, K - w, w), rb = rmsRange (bodyTrack, bodySeam, (int) (0.015 * sr));
        if (rh > 1.0e-6f && rb > 1.0e-6f)
        {
            const float ratio = juce::jlimit (0.06f, 16.0f, rh / rb);
            hitGain = 1.0f / std::sqrt (ratio);
            bodyGain = std::sqrt (ratio);
        }
    }
    hitGain *= juce::Decibels::decibelsToGain (-s.balance * 6.0f);
    bodyGain *= juce::Decibels::decibelsToGain (s.balance * 6.0f);
    hitTrack.applyGain (hitGain);
    bodyTrack.applyGain (bodyGain);
    inf.hitGainDb = juce::Decibels::gainToDecibels (hitGain);
    inf.bodyGainDb = juce::Decibels::gainToDecibels (bodyGain);

    // The body lined up with the result's timeline (its start at K).
    const int offset = bodySeam - K;
    const int outLen = K + juce::jmax (1, bodyTrack.getNumSamples() - bodySeam);
    juce::AudioBuffer<float> aligned (2, outLen);
    aligned.clear();
    for (int ch = 0; ch < 2; ++ch)
        for (int t = 0; t < outLen; ++t)
        {
            const int bi = t + offset;
            if (bi >= 0 && bi < bodyTrack.getNumSamples()) aligned.setSample (ch, t, bodyTrack.getSample (ch, bi));
        }

    // ---- The hit section: its sub and mids can come from either sound ----
    const int secLen = juce::jmin (outLen, K + X);
    juce::AudioBuffer<float> hitSec (2, secLen), bodySec (2, secLen);
    hitSec.clear();
    for (int ch = 0; ch < 2; ++ch)
    {
        hitSec.copyFrom (ch, 0, hitTrack, ch, 0, juce::jmin (secLen, hitTrack.getNumSamples()));
        bodySec.copyFrom (ch, 0, aligned, ch, 0, secLen);
    }
    const bool subFromHit = (s.subFrom == 0) != s.swapped, midFromHit = (s.midFrom == 0) != s.swapped;
    juce::AudioBuffer<float> section (2, secLen);
    if (subFromHit && midFromHit) section = hitSec;
    else
    {
        juce::AudioBuffer<float> sub (subFromHit ? hitSec : bodySec), mid (midFromHit ? hitSec : bodySec), top (hitSec);
        crossoverFilter (sub, false, s.subSplitHz, sr);  crossoverAllpass (sub, s.midSplitHz, sr);
        crossoverFilter (mid, true, s.subSplitHz, sr);   crossoverFilter (mid, false, s.midSplitHz, sr);
        crossoverFilter (top, true, s.subSplitHz, sr);   crossoverFilter (top, true, s.midSplitHz, sr);
        section.clear();
        for (int ch = 0; ch < 2; ++ch)
        {
            section.addFrom (ch, 0, sub, ch, 0, secLen);
            section.addFrom (ch, 0, mid, ch, 0, secLen);
            section.addFrom (ch, 0, top, ch, 0, secLen);
        }
    }

    // ---- Stitch: the hit fades out (F) as the body fades in (X), both centred on K ----
    juce::AudioBuffer<float> out (2, outLen);
    out.clear();
    const int xStart = K - X / 2, xEnd = xStart + X;
    const int fStart = xEnd - F;
    for (int t = 0; t < outLen; ++t)
    {
        float gh = 0.0f, gb = 0.0f;
        if (t < fStart) gh = 1.0f;
        else if (t < xEnd) gh = 0.5f * (1.0f + std::cos (juce::MathConstants<float>::pi * (float) (t - fStart) / (float) juce::jmax (1, xEnd - fStart)));
        if (t >= xEnd) gb = 1.0f;
        else if (t >= xStart) gb = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::pi * (float) (t - xStart) / (float) X));
        for (int ch = 0; ch < 2; ++ch)
        {
            const float h = t < secLen ? section.getSample (ch, t) : 0.0f;
            out.setSample (ch, t, h * gh + aligned.getSample (ch, t) * gb);
        }
    }
    // a short fade at the very end, so a shortened body never clicks off
    const int endFade = juce::jmin (outLen, (int) (0.005 * sr));
    for (int i = 0; i < endFade; ++i)
        for (int ch = 0; ch < 2; ++ch)
            out.setSample (ch, outLen - 1 - i, out.getSample (ch, outLen - 1 - i) * (float) i / (float) endFade);

    inf.stitchSample = K;
    return finish (std::move (out));
}

// ---- Files --------------------------------------------------------------------------------------------------------------
bool loadSound (const juce::File& file, Sound& sound, juce::String& error)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
    if (reader == nullptr) { error = "Can't read " + file.getFileName() + " (try WAV, AIFF, FLAC or MP3)."; return false; }
    const auto len = (int) std::min<juce::int64> (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 30.0));
    if (len <= 0) { error = file.getFileName() + " is empty."; return false; }
    sound.audio.setSize (2, len);
    sound.audio.clear();
    reader->read (&sound.audio, 0, len, 0, true, true);
    if (reader->numChannels == 1) sound.audio.copyFrom (1, 0, sound.audio, 0, 0, len);
    sound.sampleRate = reader->sampleRate;
    sound.name = file.getFileName();
    sound.path = file.getFullPathName();
    sound.analysis = analyse (sound.audio, sound.sampleRate);
    return true;
}

bool writeWav (const juce::File& file, const juce::AudioBuffer<float>& buf, double sr, int bits)
{
    file.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream (file.createOutputStream());
    if (stream == nullptr) return false;
    auto opts = juce::AudioFormatWriterOptions{}.withSampleRate (sr).withNumChannels (buf.getNumChannels()).withBitsPerSample (bits);
    if (bits == 32) opts = opts.withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint);
    auto writer = wav.createWriterFor (stream, opts);
    if (writer == nullptr) return false;
    return writer->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
}
}
