#include "Engine.h"
#include "SoundSet.h"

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

double noteToMidi (const juce::String& name)
{
    const auto t = name.removeCharacters (" \t").toUpperCase();
    if (t.isEmpty()) return -1000.0;
    static const int base[] { 9, 11, 0, 2, 4, 5, 7 };   // A B C D E F G
    const auto letter = t[0];
    if (letter < 'A' || letter > 'G') return -1000.0;
    int pc = base[letter - 'A'];
    int i = 1;
    while (i < t.length() && (t[i] == '#' || t[i] == 'B' || t[i] == (juce::juce_wchar) 0x266F || t[i] == (juce::juce_wchar) 0x266D))
    {
        pc += (t[i] == 'B' || t[i] == (juce::juce_wchar) 0x266D) ? -1 : 1;
        ++i;
    }
    const auto rest = t.substring (i);
    if (rest.isEmpty() || ! rest.trimCharactersAtStart ("-").containsOnly ("0123456789")) return -1000.0;
    const int oct = rest.getIntValue();
    return 12.0 * (oct + 1) + pc;
}

// ITU-R BS.1770's weighting (a shelf that lifts what the ear hears best, a cut under 38 Hz), and the loudest 100 ms: short enough that a kick counts for what it is
double keyTarget (double note, const Settings& s, bool inC) { if (s.octave != 0) return 12.0 * (s.octave + 1) + s.keyNote; const double at = s.keyNote + 12.0 * std::round ((note - s.keyNote) / 12.0); return inC && at < 23.5 ? at + 12.0 : at; }
double loudest (const juce::AudioBuffer<float>& b, double sampleRate)
{
    const int n = b.getNumSamples(), size = juce::jmax (1, juce::jmin (n, (int) (0.04 * sampleRate))), hop = juce::jmax (1, size / 4); double top = 0; if (n < 1 || b.getNumChannels() < 1) return -100.0;
    for (int at = 0; at + size <= n; at += hop) { double sum = 0; for (int c = 0; c < b.getNumChannels(); ++c) { const double r = b.getRMSLevel (c, at, size); sum += r * r; } top = juce::jmax (top, sum / b.getNumChannels()); } return top > 1.0e-10 ? 10.0 * std::log10 (top) : -100.0;
}
double loudness (const juce::AudioBuffer<float>& b, double sr)
{
    const int n = b.getNumSamples(), chans = juce::jmin (2, b.getNumChannels()), win = juce::jmax (1, (int) (0.1 * sr)); if (n < 8 || chans < 1) return -100.0;
    struct Two { double b0, b1, b2, a1, a2; }; const double pi = juce::MathConstants<double>::pi;
    const Two shelf = [&] { const double K = std::tan (pi * 1681.974450955533 / sr), Q = 0.7071752369554196, V = std::pow (10.0, 3.999843853973347 / 20.0), Vb = std::pow (V, 0.4996667741545416), a0 = 1 + K / Q + K * K; return Two { (V + Vb * K / Q + K * K) / a0, 2 * (K * K - V) / a0, (V - Vb * K / Q + K * K) / a0, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0 }; }();
    const Two cut = [&] { const double K = std::tan (pi * 38.13547087602444 / sr), Q = 0.5003270373238773, a0 = 1 + K / Q + K * K; return Two { 1, -2, 1, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0 }; }();
    std::vector<double> sum ((size_t) n + 1, 0.0); std::vector<double> power ((size_t) n, 0.0); for (int c = 0; c < chans; ++c) { const auto* x = b.getReadPointer (c); double p[4] {}; for (int i = 0; i < n; ++i) { const double u = shelf.b0 * x[i] + p[0]; p[0] = shelf.b1 * x[i] - shelf.a1 * u + p[1]; p[1] = shelf.b2 * x[i] - shelf.a2 * u; const double y = cut.b0 * u + p[2]; p[2] = cut.b1 * u - cut.a1 * y + p[3]; p[3] = cut.b2 * u - cut.a2 * y; power[(size_t) i] += y * y; } }
    for (int i = 0; i < n; ++i) sum[(size_t) i + 1] = sum[(size_t) i] + power[(size_t) i]; double most = 0; for (int i = 0; i < n; i += juce::jmax (1, win / 20)) most = juce::jmax (most, sum[(size_t) juce::jmin (n, i + win)] - sum[(size_t) i]); most /= win * (chans == 1 ? 0.5 : 1.0);
    return most < 1.0e-10 ? -100.0 : -0.691 + 10.0 * std::log10 (most);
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
void applyHitStart (const juce::AudioBuffer<float>& audio, double sr, float startMs, bool snap, Analysis& a)
{
    const int n = audio.getNumSamples();
    if (startMs < 0.0f || n < 2) return;
    int st = juce::jlimit (0, n - 2, (int) std::round (startMs * 0.001 * sr));
    if (snap)
    {
        std::vector<float> mono ((size_t) n, 0.0f);
        for (int ch = 0; ch < audio.getNumChannels(); ++ch)
            for (int i = 0; i < n; ++i) mono[(size_t) i] += audio.getSample (ch, i);
        st = nearestZeroCrossing (mono.data(), n, st, (int) (0.004 * sr));
    }
    a.onset = st;
    a.transientEnd = juce::jlimit (st + 1, n - 1, juce::jmax (a.transientEnd, st + (int) (0.002 * sr)));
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

namespace
{
// onset and click end for one set of detect settings; returns the click length the detector found (ms)
float findHit (const std::vector<float>& m, double sr, const Detect& det, float peak, int& onset, int& transientEnd)
{
    const int n = (int) m.size();
    const float sens = juce::jlimit (0.0f, 1.0f, det.sensitivity);
    const float thr = juce::jmax (peak * 0.1f * (1.0f - sens) + peak * 0.002f, 1.0e-5f);   // 0.7 -> about 3 % of the peak
    int on = 0;
    while (on < n && std::abs (m[(size_t) on]) < thr) ++on;
    if (on >= n) on = 0;
    // back to where the wave leaves zero (further for a slow attack)
    int z = on;
    const int back = (int) (juce::jmax (0.01, det.attackMs * 0.004) * sr);
    while (z > 0 && on - z < back && (m[(size_t) z - 1] > 0) == (m[(size_t) on] > 0) && std::abs (m[(size_t) z - 1]) > 1.0e-5f) --z;
    onset = z;

    // The click: high-frequency energy (above ~1.5 kHz) in ATTACK-long steps; the click is over 20 dB below its peak.
    const int hop = juce::jmax (1, (int) (juce::jlimit (0.0f, 20.0f, det.attackMs) * 0.001 * sr));   // 0.0 ms: one sample
    std::vector<float> env;
    {
        double lp = 0;
        const double a = std::exp (-juce::MathConstants<double>::twoPi * 1500.0 / sr);
        double acc = 0; int cnt = 0;
        for (int i = onset; i < juce::jmin (n, onset + (int) (0.3 * sr)); ++i)
        {
            lp = a * lp + (1 - a) * m[(size_t) i];
            const double hp = m[(size_t) i] - lp;
            acc += hp * hp; ++cnt;
            if (cnt == hop) { env.push_back ((float) std::sqrt (acc / cnt)); acc = 0; cnt = 0; }
        }
    }
    const double hopMs = hop * 1000.0 / sr;
    int peakAt = 0;
    for (int i = 0; i < juce::jmin ((int) env.size(), (int) (60.0 / hopMs) + 1); ++i) if (env[(size_t) i] > env[(size_t) peakAt]) peakAt = i;
    int endHop = peakAt;
    const float floor = env.empty() ? 0.0f : env[(size_t) peakAt] * 0.1f;
    while (endHop < (int) env.size() && env[(size_t) endHop] > floor) ++endHop;
    const float autoMs = (float) juce::jlimit (2.0, 80.0, endHop * hopMs);
    const float useMs = det.releaseMs > 0 ? juce::jlimit (0.5f, 250.0f, det.releaseMs) : autoMs;
    const int target = juce::jlimit (0, juce::jmax (0, n - 2), onset + (int) (useMs * 0.001 * sr));
    if (det.releaseMs > 0)
    {
        // set by hand: the first zero crossing at or after it (never earlier than asked)
        transientEnd = target;
        for (int i = target; i < juce::jmin (n - 1, target + (int) (0.004 * sr)); ++i)
            if ((m[(size_t) i] <= 0.0f && m[(size_t) i + 1] > 0.0f) || (m[(size_t) i] >= 0.0f && m[(size_t) i + 1] < 0.0f))
            { transientEnd = std::abs (m[(size_t) i]) <= std::abs (m[(size_t) i + 1]) ? i : i + 1; break; }
    }
    else
        transientEnd = nearestZeroCrossing (m.data(), n, target, (int) (0.003 * sr), 0);
    return autoMs;
}
}

bool hasClearNote (const Analysis& a)
{
    if (a.rawPitchHz <= 0.0) return false;
    if (a.confidence >= 0.8f) return true;
    return a.confidence >= 0.5f && a.crossingsPerS < 1500.0f;   // weaker, but not noise
}

Analysis analyse (const juce::AudioBuffer<float>& audio, double sr)
{
    Analysis r;
    const auto m = monoOf (audio);
    const int n = (int) m.size();
    if (n == 0) return r;
    for (auto v : m) r.peak = juce::jmax (r.peak, std::abs (v));
    findHit (m, sr, Detect{}, r.peak, r.onset, r.transientEnd);

    // The note: where the sound has settled. 808s start a little sharp (their pitch drops into the note over the first
    // 100 ms or so), so the note is read from 150 ms in, over half a second; shorter sounds use what they have.
    int start = juce::jmax (r.transientEnd + (int) (0.02 * sr), r.onset + (int) (0.15 * sr));
    if (n - start < (int) (0.2 * sr)) start = juce::jmin (n - 1, r.transientEnd + (int) (0.02 * sr));
    const int len = juce::jmin (n - start, (int) (0.5 * sr));
    float conf = 0;
    r.pitchHz = len > (int) (0.05 * sr) ? detectPitch (m.data() + start, len, sr, &conf) : 0.0;
    r.confidence = conf;
    r.rawPitchHz = r.pitchHz;
    if (len > 1)
    {
        int crossings = 0;
        for (int i = start + 1; i < start + len; ++i) if ((m[(size_t) i - 1] < 0.0f) != (m[(size_t) i] < 0.0f)) ++crossings;
        r.crossingsPerS = (float) (crossings * sr / len);
    }
    // Only a sound with a clear note gets a key. A hi-hat, a snare or a noise can fool the reader into a weak low
    // "note" (a 0.6 s hat read as G#2); tuning it to that would pitch it far off for nothing.
    if (! hasClearNote (r)) r.pitchHz = 0.0;
    return r;
}

Analysis detectHit (const juce::AudioBuffer<float>& audio, double sr, const Detect& det, const Analysis& base)
{
    Analysis r = base;
    if (det.isDefault() || audio.getNumSamples() == 0) return r;
    findHit (monoOf (audio), sr, det, base.peak, r.onset, r.transientEnd);
    return r;
}

float autoReleaseMs (const juce::AudioBuffer<float>& audio, double sr, const Detect& det)
{
    if (audio.getNumSamples() == 0) return 0.0f;
    const auto m = monoOf (audio);
    float peak = 0; for (auto v : m) peak = juce::jmax (peak, std::abs (v));
    Detect d = det; d.releaseMs = -1.0f;
    int on = 0, te = 0;
    return findHit (m, sr, d, peak, on, te);
}

float Adsr::at (double ms, double lengthMs) const
{
    double e;
    if (ms < a) e = ms / juce::jmax (0.001, (double) a);
    else if (ms < a + d) e = 1.0 - (1.0 - s) * (ms - a) / juce::jmax (0.001, (double) d);
    else e = s;
    const double end = endFor (lengthMs), relStart = releaseFrom (lengthMs);
    if (ms >= relStart)   // the release falls fast, then eases out, as it is drawn
    {
        const double q = juce::jmax (0.0, 1.0 - (ms - relStart) / juce::jmax (0.001, end - relStart));
        e = juce::jmin (e, (double) s) * q * q;
    }
    return (float) juce::jlimit (0.0, 1.0, e);
}

// ---- Sound / Settings state ----------------------------------------------------------------------------------------
juce::ValueTree Sound::toTree (bool byName) const
{
    juce::ValueTree t ("SOUND");
    t.setProperty ("name", name, nullptr);
    t.setProperty ("path", path, nullptr);
    if (! loaded()) return t; if (set.isNotEmpty()) { t.setProperty ("set", set, nullptr); if (inC) t.setProperty ("in", "C", nullptr); if (byName && soundset::untouched (*this)) return t; }
    {
        juce::FlacAudioFormat flac;
        juce::MemoryBlock block;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream> (block, false);
        const float top = audio.getMagnitude (0, audio.getNumSamples()); auto kept = audio; if (top > 1.0f) { kept.applyGain (1.0f / top); t.setProperty ("loud", top, nullptr); }   // (FLAC ends at 0 dB: a louder sound is stored lower, and how much)
        if (auto w = flac.createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (sampleRate)
                                                       .withNumChannels (audio.getNumChannels()).withBitsPerSample (24)))
        {
            w->writeFromAudioSampleBuffer (kept, 0, kept.getNumSamples());
            w.reset();
            t.setProperty ("flac", block.toBase64Encoding(), nullptr);
        }
    }
    return t;
}
void Sound::fromTree (const juce::ValueTree& t)
{
    name = t.getProperty ("name").toString();
    path = t.getProperty ("path").toString(); set = t.getProperty ("set").toString(); inC = t.getProperty ("in").toString() == "C"; if (set.isNotEmpty() && ! t.hasProperty ("flac")) { const int i = soundset::find (set); if (i >= 0) { *this = soundset::make (i, t.getProperty ("in").toString() == "C"); return; } }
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
        if (const float loud = t.getProperty ("loud", 1.0f); loud > 1.0f && loud < 1000.0f) audio.applyGain (loud);
        analysis = analyse (audio, sampleRate);
    }
}

juce::ValueTree Settings::toTree() const
{
    juce::ValueTree t ("SETTINGS");
    t.setProperty ("swapped", swapped, nullptr);
    t.setProperty ("blendSwapped", blendSwapped, nullptr);
    t.setProperty ("hitStartMs", hitStartMs, nullptr);
    t.setProperty ("keepMs", keepMs, nullptr);
    t.setProperty ("fadeMs", fadeMs, nullptr);
    t.setProperty ("bodyStartMs", bodyStartMs, nullptr);
    t.setProperty ("bodyLengthS", bodyLengthS, nullptr);
    t.setProperty ("keyAuto", keyAuto, nullptr);
    t.setProperty ("percussive", percussive, nullptr);
    t.setProperty ("keyNote", keyNote, nullptr);
    t.setProperty ("semisA", semisA, nullptr);
    t.setProperty ("semisB", semisB, nullptr);
    t.setProperty ("autoMatch", autoMatch, nullptr); t.setProperty ("matchDry", matchDry, nullptr);
    t.setProperty ("phaseAlign", phaseAlign, nullptr);
    t.setProperty ("snapZero", snapZero, nullptr);
    t.setProperty ("xfadeMs", xfadeMs, nullptr);
    t.setProperty ("balance", balance, nullptr);
    t.setProperty ("outputDb", outputDb, nullptr);
    t.setProperty ("level", level, nullptr);
    t.setProperty ("subFrom", subFrom, nullptr);
    t.setProperty ("midFrom", midFrom, nullptr);
    t.setProperty ("subMix", subMix, nullptr);
    t.setProperty ("mode", mode, nullptr);
    t.setProperty ("octave", octave, nullptr);
    t.setProperty ("wholeSemis", wholeSemis, nullptr);
    {
        juce::ValueTree bt ("BLEND");
        bt.setProperty ("startA", blStartMsA, nullptr); bt.setProperty ("startB", blStartMsB, nullptr);
        bt.setProperty ("lenA", blLenA, nullptr); bt.setProperty ("lenB", blLenB, nullptr);
        bt.setProperty ("dryA", dryA, nullptr); bt.setProperty ("dryB", dryB, nullptr);
        bt.setProperty ("a", envA, nullptr); bt.setProperty ("d", envD, nullptr); bt.setProperty ("s", envS, nullptr); bt.setProperty ("r", envR, nullptr);
        bt.setProperty ("mix", ringMix, nullptr); bt.setProperty ("tone", toneHz, nullptr); bt.setProperty ("how", ringHow, nullptr);
        for (int i = 0; i < 2; ++i)
        {
            const auto& e = i == 0 ? adsrA : adsrB;
            const juce::String p = i == 0 ? "A" : "B";
            bt.setProperty ("envA" + p, e.a, nullptr); bt.setProperty ("envD" + p, e.d, nullptr); bt.setProperty ("envS" + p, e.s, nullptr); bt.setProperty ("envR" + p, e.r, nullptr); if (e.len > 0.0f) bt.setProperty ("envLen" + p, e.len, nullptr);
        }
        t.appendChild (bt, nullptr);
    }
    {
        juce::ValueTree it ("INSTRUMENT");
        auto putEnv = [&] (const juce::String& p, const Adsr& e) { it.setProperty (p + "a", e.a, nullptr); it.setProperty (p + "d", e.d, nullptr); it.setProperty (p + "s", e.s, nullptr); it.setProperty (p + "r", e.r, nullptr); if (e.len > 0.0f) it.setProperty (p + "len", e.len, nullptr); };
        putEnv ("stA", stEnvA); putEnv ("stB", stEnvB); putEnv ("amp", amp);
        it.setProperty ("voices", voiceMode, nullptr); it.setProperty ("glide", glideMs, nullptr); it.setProperty ("glideMode", glideMode, nullptr);
        it.setProperty ("slide", slide808, nullptr); it.setProperty ("slideMs", slideMs, nullptr); it.setProperty ("bend", bendRange, nullptr);
        it.setProperty ("playOut", playOut, nullptr);
        it.setProperty ("mpe", mpe, nullptr); it.setProperty ("mpeRange", mpeRange, nullptr);
        t.appendChild (it, nullptr);
    }
    t.setProperty ("midMix", midMix, nullptr);
    t.setProperty ("volDbA", volDbA, nullptr);
    t.setProperty ("volDbB", volDbB, nullptr);
    if (widthLinked) t.setProperty ("widthLinked", true, nullptr); t.setProperty ("widthA", widthA, nullptr); t.setProperty ("widthB", widthB, nullptr);
    t.setProperty ("invA", invA, nullptr);
    t.setProperty ("invB", invB, nullptr);
    for (int i = 0; i < 2; ++i)
    {
        const auto& d = i == 0 ? detA : detB;
        juce::ValueTree dt (i == 0 ? "DETECT_A" : "DETECT_B");
        dt.setProperty ("attackMs", d.attackMs, nullptr);
        dt.setProperty ("releaseMs", d.releaseMs, nullptr);
        dt.setProperty ("sensitivity", d.sensitivity, nullptr);
        t.appendChild (dt, nullptr);
    }
    t.appendChild (chainA.toTree ("CHAIN_A"), nullptr);
    t.appendChild (chainB.toTree ("CHAIN_B"), nullptr);
    t.appendChild (chainC.toTree ("CHAIN_C"), nullptr);
    return t;
}
void Settings::fromTree (const juce::ValueTree& t)
{
    Settings d;
    swapped = t.getProperty ("swapped", d.swapped);
    blendSwapped = t.getProperty ("blendSwapped", d.blendSwapped);
    hitStartMs = t.getProperty ("hitStartMs", d.hitStartMs);
    keepMs = t.getProperty ("keepMs", d.keepMs);
    fadeMs = t.getProperty ("fadeMs", d.fadeMs);
    bodyStartMs = t.getProperty ("bodyStartMs", d.bodyStartMs);
    bodyLengthS = t.getProperty ("bodyLengthS", d.bodyLengthS);
    keyAuto = t.getProperty ("keyAuto", d.keyAuto);
    percussive = t.getProperty ("percussive", d.percussive);
    if (percussive) { keyAuto = false; percussive = false; }   // (V15: Percussive is gone, such a song opens As loaded: it sounds the same)
    keyNote = juce::jlimit (0, 11, (int) t.getProperty ("keyNote", d.keyNote));
    semisA = t.getProperty ("semisA", d.semisA);
    semisB = t.getProperty ("semisB", d.semisB);
    autoMatch = t.getProperty ("autoMatch", d.autoMatch); matchDry = t.getProperty ("matchDry", false);   // (songs up to V17: after the effects)
    phaseAlign = t.getProperty ("phaseAlign", d.phaseAlign);
    snapZero = t.getProperty ("snapZero", d.snapZero);
    xfadeMs = t.getProperty ("xfadeMs", d.xfadeMs);
    balance = t.getProperty ("balance", d.balance);
    outputDb = t.getProperty ("outputDb", d.outputDb);
    level = juce::jlimit (0, 2, (int) t.getProperty ("level", d.level));
    subFrom = t.getProperty ("subFrom", d.subFrom);
    midFrom = juce::jlimit (0, 2, (int) t.getProperty ("midFrom", d.midFrom));
    subFrom = juce::jlimit (0, 2, subFrom);
    subMix = t.getProperty ("subMix", d.subMix);
    mode = juce::jlimit (0, 1, (int) t.getProperty ("mode", d.mode));
    octave = juce::jlimit (0, 2, (int) t.getProperty ("octave", d.octave));
    wholeSemis = t.getProperty ("wholeSemis", d.wholeSemis);
    {
        const auto bt = t.getChildWithName ("BLEND");
        blStartMsA = bt.getProperty ("startA", d.blStartMsA); blStartMsB = bt.getProperty ("startB", d.blStartMsB);
        blLenA = bt.getProperty ("lenA", d.blLenA); blLenB = bt.getProperty ("lenB", d.blLenB);
        dryA = bt.getProperty ("dryA", d.dryA); dryB = bt.getProperty ("dryB", d.dryB);
        envA = bt.getProperty ("a", d.envA); envD = bt.getProperty ("d", d.envD); envS = bt.getProperty ("s", d.envS); envR = bt.getProperty ("r", d.envR);
        ringMix = bt.getProperty ("mix", d.ringMix); toneHz = bt.getProperty ("tone", d.toneHz); ringHow = juce::jlimit (0, 2, (int) bt.getProperty ("how", d.ringHow));
        for (int i = 0; i < 2; ++i)
        {
            auto& e = i == 0 ? adsrA : adsrB;
            const juce::String p = i == 0 ? "A" : "B";
            const Adsr def;
            e.a = bt.getProperty ("envA" + p, def.a); e.d = bt.getProperty ("envD" + p, def.d); e.s = bt.getProperty ("envS" + p, def.s); e.r = bt.getProperty ("envR" + p, def.r); e.len = bt.getProperty ("envLen" + p, 0.0f);
        }
    }
    {
        const auto it = t.getChildWithName ("INSTRUMENT");
        auto getEnv = [&] (const juce::String& p, Adsr& e, const Adsr& def)
        { e.a = it.getProperty (p + "a", def.a); e.d = it.getProperty (p + "d", def.d); e.s = it.getProperty (p + "s", def.s); e.r = it.getProperty (p + "r", def.r); e.len = it.getProperty (p + "len", 0.0f); };
        getEnv ("stA", stEnvA, d.stEnvA); getEnv ("stB", stEnvB, d.stEnvB); getEnv ("amp", amp, d.amp);
        voiceMode = juce::jlimit (0, 2, (int) it.getProperty ("voices", d.voiceMode));
        glideMs = it.getProperty ("glide", d.glideMs); glideMode = juce::jlimit (0, 1, (int) it.getProperty ("glideMode", d.glideMode));
        slide808 = false;   // (V12: gone from the page. LEGATO with a glide does the same)
        playOut = it.getProperty ("playOut", d.playOut); slideMs = it.getProperty ("slideMs", d.slideMs); bendRange = it.getProperty ("bend", d.bendRange);
        mpe = it.getProperty ("mpe", d.mpe); mpeRange = it.getProperty ("mpeRange", d.mpeRange);
    }
    midMix = t.getProperty ("midMix", d.midMix);
    volDbA = t.getProperty ("volDbA", d.volDbA);
    volDbB = t.getProperty ("volDbB", d.volDbB);
    widthLinked = t.getProperty ("widthLinked", false); widthA = juce::jlimit (0.0f, 2.0f, (float) t.getProperty ("widthA", d.widthA)); widthB = juce::jlimit (0.0f, 2.0f, (float) t.getProperty ("widthB", d.widthB));
    invA = t.getProperty ("invA", d.invA);
    invB = t.getProperty ("invB", d.invB);
    for (int i = 0; i < 2; ++i)
    {
        auto& dd = i == 0 ? detA : detB;
        const auto dt = t.getChildWithName (i == 0 ? "DETECT_A" : "DETECT_B");
        dd = Detect();
        if (dt.isValid())
        {
            dd.attackMs = dt.getProperty ("attackMs", dd.attackMs);
            dd.releaseMs = dt.getProperty ("releaseMs", dd.releaseMs);
            dd.sensitivity = dt.getProperty ("sensitivity", dd.sensitivity);
        }
    }
    chainA.fromTree (t.getChildWithName ("CHAIN_A"));
    chainB.fromTree (t.getChildWithName ("CHAIN_B"));
    chainC.fromTree (t.getChildWithName ("CHAIN_C"));
}

// ---- BLEND: A x B over the whole sound, the ring mod coming in with its ADSR ----
namespace
{
// a sound's stereo width: its middle stays, its sides are scaled (0: mono)
static void applyWidth (juce::AudioBuffer<float>& b, float width)
{
    if (b.getNumChannels() < 2 || std::abs (width - 1.0f) < 0.001f) return;
    auto* l = b.getWritePointer (0); auto* r = b.getWritePointer (1);
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float m = 0.5f * (l[i] + r[i]), side = 0.5f * (l[i] - r[i]) * width;
        l[i] = m + side; r[i] = m - side;
    }
}
static std::shared_ptr<const juce::AudioBuffer<float>> startOf (const juce::AudioBuffer<float>& b, double sr)
{
    auto c = std::make_shared<juce::AudioBuffer<float>> (b.getNumChannels(), juce::jmin (b.getNumSamples(), (int) (2.0 * sr)));
    for (int ch = 0; ch < c->getNumChannels(); ++ch) c->copyFrom (ch, 0, b, ch, 0, c->getNumSamples());
    return c;
}
Pass passFor (const RenderPass& rp, double sr, int offset, int keep)   // offset: where the result's start is in this track
{
    Pass q; q.noTails = rp.noTails; if (rp.stopAt >= 0.0) { q.stopAt = juce::jmax (0, offset + (int) (rp.stopAt * sr)); q.stopLen = juce::jmax (1, (int) (rp.stopLen * sr)); q.keep = keep; } return q;
}
juce::AudioBuffer<float> renderBlend (const Sound& a, const Sound& b, const Settings& s, double sr, RenderInfo& inf, const RenderPass& rp)
{
    // tuning: A (the carrier) is the reference; B goes to the same note
    float shA = s.semisA, shB = s.semisB;
    inf.hitNoteHz = s.percussive ? 0.0 : a.analysis.pitchHz;
    inf.bodyNoteHz = s.percussive ? 0.0 : b.analysis.pitchHz;
    if (s.keyAuto && ! s.percussive)
    {
        shA = shB = 0.0f;
        const double ma = hzToMidi (a.analysis.pitchHz), mb = hzToMidi (b.analysis.pitchHz);
        // the carrier is the reference (A, or B when swapped)
        const double ref = s.blendSwapped ? (b.analysis.pitchHz > 0 ? mb : ma) : (a.analysis.pitchHz > 0 ? ma : mb);
        if (ref > 0)
        {
            const double target = keyTarget (ref, s, (s.blendSwapped ? b.analysis.pitchHz > 0 : a.analysis.pitchHz <= 0) ? b.inC : a.inC);
            if (a.analysis.pitchHz > 0) shA = (float) (target - ma);
            if (b.analysis.pitchHz > 0)
            {
                double sh = target - mb;
                while (sh > 12.0) sh -= 12.0;
                while (sh < -12.0) sh += 12.0;
                shB = (float) sh;
            }
        }
        if (s.wholeSemis) { shA = std::round (shA); shB = std::round (shB); }
    }
    inf.shiftA = inf.hitShift = shA;
    inf.shiftB = inf.bodyShift = shB;

    auto track = [&] (const Sound& snd, float shift, float startMs, float lenS, const Chain& chain, float volDb, const Adsr& env)
    {
        if (! snd.loaded()) return juce::AudioBuffer<float>();
        const double speed = (snd.sampleRate / sr) * std::pow (2.0, shift / 12.0);
        const int start = juce::jlimit (0, snd.audio.getNumSamples() - 1, snd.analysis.onset + (int) (startMs * 0.001 * snd.sampleRate));
        int len = snd.audio.getNumSamples() - start;
        if (lenS > 0.01f) len = juce::jmin (len, (int) (lenS * snd.sampleRate * std::pow (2.0, shift / 12.0)));
        auto t = resample (snd.audio, start, len, speed);
        t.applyGain (juce::Decibels::decibelsToGain (volDb));
        applyWidth (t, &chain == &s.chainA ? s.widthA : s.widthB);
        // the sound's own ADSR
        const double lenMs = t.getNumSamples() * 1000.0 / sr;
        for (int i = 0; i < t.getNumSamples(); ++i)
        {
            const float g = env.at (i * 1000.0 / sr, lenMs);
            for (int ch = 0; ch < t.getNumChannels(); ++ch) t.setSample (ch, i, t.getSample (ch, i) * g);
        }
        if (env.len > 0.0f) t.setSize (t.getNumChannels(), juce::jlimit (1, juce::jmax (1, t.getNumSamples()), (int) (env.len * 0.001 * sr)), true, true, false);   // the release ends earlier: so does the sound
        inf.beforeFx[&chain == &s.chainA ? 0 : 1] = startOf (t, sr);
        chain.process (t, sr, passFor (rp, sr, 0, (int) (0.02 * sr)));
        return t;
    };
    auto ta = track (a, shA, s.blStartMsA, s.blLenA, s.chainA, s.volDbA, s.adsrA);
    auto tb = track (b, shB, s.blStartMsB, s.blLenB, s.chainB, s.volDbB, s.adsrB);
    const int L = juce::jmax (ta.getNumSamples(), tb.getNumSamples());
    if (L == 0) return {};
    juce::AudioBuffer<float> out (2, L);
    out.clear();
    auto at = [] (const juce::AudioBuffer<float>& t, int ch, int i) { return i < t.getNumSamples() ? t.getSample (ch, i) : 0.0f; };
    const auto* was = rp.as != nullptr && rp.as->known ? rp.as : nullptr;
    const float pa = was != nullptr ? was->peakA : ta.getNumSamples() > 0 ? ta.getMagnitude (0, ta.getNumSamples()) : 0.0f;
    const float pb = was != nullptr ? was->peakB : tb.getNumSamples() > 0 ? tb.getMagnitude (0, tb.getNumSamples()) : 0.0f;
    inf.measured.known = true; inf.measured.peakA = pa; inf.measured.peakB = pb;

    // the ring part, each sound at full scale so the product is strong
    juce::AudioBuffer<float> ring (2, L);
    ring.clear();
    if (pa > 1.0e-6f && pb > 1.0e-6f)
    {
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < L; ++i)
            {
                const float va = at (ta, ch, i) / pa, vb = at (tb, ch, i) / pb;
                const float x = s.blendSwapped ? vb : va, y = s.blendSwapped ? va : vb;   // carrier, modulator
                const float v = s.ringHow == 0 ? x * y : (s.ringHow == 1 ? x * (0.5f + 0.5f * y) : x * std::abs (y));
                ring.setSample (ch, i, v);
            }
        const float rpk = was != nullptr ? was->peakRing : ring.getMagnitude (0, L);
        inf.measured.peakRing = rpk;
        if (rpk > 1.0e-6f) ring.applyGain (juce::jmax (pa, pb) / rpk);
        if (s.toneHz < 19000.0f)
            for (int ch = 0; ch < 2; ++ch)
                for (int stage = 0; stage < 2; ++stage)
                {
                    juce::IIRFilter f;
                    f.setCoefficients (juce::IIRCoefficients::makeLowPass (sr, juce::jlimit (40.0, sr * 0.45, (double) s.toneHz), 0.707));
                    f.processSamples (ring.getWritePointer (ch), L);
                }
    }
    // the ADSR: how much ring mod, over the whole sound (release at the end)
    double aS, dS, relStart;
    ringEnvelopeSamples (s, sr, (double) L, aS, dS, relStart);
    const float mix = juce::jlimit (0.0f, 1.0f, s.ringMix);
    auto weights = std::make_shared<std::vector<float>> ((size_t) L, 0.5f);
    float envA = 0.0f, envB = 0.0f, envR = 0.0f;
    const float follow = 1.0f - std::exp (-1.0f / (float) (0.004 * sr));   // ~4 ms
    for (int i = 0; i < L; ++i)
    {
        double e;
        if (i < aS) e = i / juce::jmax (1.0, aS);
        else if (i < aS + dS) e = 1.0 - (1.0 - s.envS) * (i - aS) / juce::jmax (1.0, dS);
        else e = s.envS;
        if (i >= relStart) e = s.envS * juce::jmax (0.0, 1.0 - (i - relStart) / juce::jmax (1.0, (double) L - relStart));
        const float w = (float) e * mix;
        float pA = 0.0f, pB = 0.0f, pR = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
        {
            const float va = s.dryA * at (ta, ch, i) * (1.0f - w), vb = s.dryB * at (tb, ch, i) * (1.0f - w), vr = ring.getSample (ch, i) * w;
            out.setSample (ch, i, va + vb + vr);
            pA += va * va; pB += vb * vb; pR += vr * vr;
        }
        // who is sounding right now (energy, followed over ~4 ms)
        envA += (pA - envA) * follow; envB += (pB - envB) * follow; envR += (pR - envR) * follow;
        const float tot = envA + envB + envR;
        (*weights)[(size_t) i] = tot > 1.0e-12f ? (envB + 0.5f * envR) / tot : (i > 0 ? (*weights)[(size_t) i - 1] : 0.5f);
    }
    inf.mixB = weights;
    {
        auto parts = std::make_shared<BlendParts>();
        parts->sr = sr;
        parts->a.resize ((size_t) L); parts->b.resize ((size_t) L); parts->ring.resize ((size_t) L);
        for (int i = 0; i < L; ++i)
        {
            parts->a[(size_t) i] = s.dryA * 0.5f * (at (ta, 0, i) + at (ta, 1, i));
            parts->b[(size_t) i] = s.dryB * 0.5f * (at (tb, 0, i) + at (tb, 1, i));
            parts->ring[(size_t) i] = 0.5f * (ring.getSample (0, i) + ring.getSample (1, i));
        }
        parts->mix = s.ringMix; parts->envA = s.envA; parts->envD = s.envD; parts->envS = s.envS; parts->envR = s.envR; parts->outputDb = s.outputDb;
        inf.blendParts = parts;
    }
    const int endFade = juce::jmin (L, (int) (0.005 * sr));
    for (int i = 0; i < endFade; ++i)
        for (int ch = 0; ch < 2; ++ch)
            out.setSample (ch, L - 1 - i, out.getSample (ch, L - 1 - i) * (float) i / (float) endFade);
    inf.beforeFx[2] = startOf (out, sr);
    { Pass whole; whole.noTails = rp.noTails; s.chainC.process (out, sr, whole); }
    out.applyGain (juce::Decibels::decibelsToGain (s.outputDb));
    inf.stitchSample = 0;
    inf.lengthS = out.getNumSamples() / sr;
    inf.peakDb = juce::Decibels::gainToDecibels (out.getMagnitude (0, out.getNumSamples()), -100.0f);
    return out;
}
}

void ringEnvelopeSamples (const Settings& s, double sr, double L, double& aS, double& dS, double& relStart)
{
    aS = s.envA * 0.001 * sr; dS = s.envD * 0.001 * sr;
    double rS = s.envR * 0.001 * sr;
    // a short blend (two hi-hats) is shorter than the envelope's own times: squeeze the whole shape to fit, so
    // attack, decay and release all still happen instead of the release eating the sound
    const double need = aS + dS + rS;
    if (need > L && need > 0.0) { const double k = L / need; aS *= k; dS *= k; rS *= k; }
    relStart = juce::jmax (aS + dS, L - rS);
}

bool BlendParts::usedFor (const Settings& s) const
{
    return mix == s.ringMix && envA == s.envA && envD == s.envD && envS == s.envS && envR == s.envR && outputDb == s.outputDb;
}
void blendPreview (const BlendParts& p, const Settings& s, std::vector<float>& mono, std::vector<float>& wB)
{
    // the same sums as renderBlend, on the mono parts
    const int L = (int) p.a.size();
    mono.assign ((size_t) L, 0.0f);
    wB.assign ((size_t) L, 0.5f);
    if (L == 0) return;
    const double sr = p.sr;
    double aS, dS, relStart;
    ringEnvelopeSamples (s, sr, (double) L, aS, dS, relStart);
    const float mix = juce::jlimit (0.0f, 1.0f, s.ringMix);
    const float g = juce::Decibels::decibelsToGain (s.outputDb) * p.scale;
    const float follow = 1.0f - std::exp (-1.0f / (float) (0.004 * sr));
    const int endFade = juce::jmin (L, (int) (0.005 * sr));
    float eA = 0.0f, eB = 0.0f, eR = 0.0f;
    for (int i = 0; i < L; ++i)
    {
        double e;
        if (i < aS) e = i / juce::jmax (1.0, aS);
        else if (i < aS + dS) e = 1.0 - (1.0 - s.envS) * (i - aS) / juce::jmax (1.0, dS);
        else e = s.envS;
        if (i >= relStart) e = s.envS * juce::jmax (0.0, 1.0 - (i - relStart) / juce::jmax (1.0, (double) L - relStart));
        const float w = (float) e * mix;
        const float va = p.a[(size_t) i] * (1.0f - w), vb = p.b[(size_t) i] * (1.0f - w), vr = p.ring[(size_t) i] * w;
        float v = va + vb + vr;
        if (i >= L - endFade) v *= (float) (L - 1 - i) / (float) endFade;
        mono[(size_t) i] = v * g;
        eA += (va * va - eA) * follow; eB += (vb * vb - eB) * follow; eR += (vr * vr - eR) * follow;
        const float tot = eA + eB + eR;
        wB[(size_t) i] = tot > 1.0e-12f ? (eB + 0.5f * eR) / tot : (i > 0 ? wB[(size_t) i - 1] : 0.5f);
    }
}

// ---- Render ------------------------------------------------------------------------------------------------------------
juce::AudioBuffer<float> render (const Sound& a, const Sound& b, const Settings& s, double sr, RenderInfo* info, const RenderPass& rp)
{
    RenderInfo localInfo;
    auto& inf = info ? *info : localInfo;
    inf = {};
    // each sound as this render sees it: its polarity, and its hit found with its own HIT DETECT settings
    Sound aW, bW;
    for (int i = 0; i < 2; ++i)
    {
        const Sound& src = i == 0 ? a : b;
        Sound& w = i == 0 ? aW : bW;
        w.sampleRate = src.sampleRate; w.name = src.name; w.path = src.path;
        w.audio.makeCopyOf (src.audio);
        if (i == 0 ? s.invA : s.invB) w.audio.applyGain (-1.0f);
        w.inC = src.inC; w.analysis = detectHit (w.audio, w.sampleRate, i == 0 ? s.detA : s.detB, src.analysis);
    }
    if (s.mode == 0)   // the hit's start, set by hand (dragged or typed)
    {
        Sound& h = s.swapped ? bW : aW;
        applyHitStart (h.audio, h.sampleRate, s.hitStartMs, s.snapZero, h.analysis);
        inf.hitStartMs = (float) (h.analysis.onset * 1000.0 / h.sampleRate);
    }
    const Sound& hit = s.swapped ? bW : aW;
    const Sound& body = s.swapped ? aW : bW;
    const float hitVol = juce::Decibels::decibelsToGain (s.swapped ? s.volDbB : s.volDbA);
    const float bodyVol = juce::Decibels::decibelsToGain (s.swapped ? s.volDbA : s.volDbB);
    const Chain& hitChain = s.swapped ? s.chainB : s.chainA;
    const Chain& bodyChain = s.swapped ? s.chainA : s.chainB;
    const float manualHit = s.swapped ? s.semisB : s.semisA, manualBody = s.swapped ? s.semisA : s.semisB;

    // ---- Key ----
    inf.hitNoteHz = s.percussive ? 0.0 : hit.analysis.pitchHz;
    inf.bodyNoteHz = s.percussive ? 0.0 : body.analysis.pitchHz;
    float hitShift = manualHit, bodyShift = manualBody;
    if (s.keyAuto && ! s.percussive)
    {
        hitShift = bodyShift = 0.0f;
        const double mb = hzToMidi (body.analysis.pitchHz), mh = hzToMidi (hit.analysis.pitchHz);
        const double ref = body.analysis.pitchHz > 0 ? mb : mh;
        if (ref > 0)
        {
            // the C (or the chosen key) nearest the body, or in the chosen octave: the same note for both sounds
            const double target = keyTarget (ref, s, body.analysis.pitchHz > 0 ? body.inC : hit.inC);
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
    if (s.keyAuto && ! s.percussive && s.wholeSemis) { hitShift = std::round (hitShift); bodyShift = std::round (bodyShift); }
    inf.hitShift = hitShift;
    inf.bodyShift = bodyShift;
    inf.shiftA = s.swapped ? bodyShift : hitShift;
    inf.shiftB = s.swapped ? hitShift : bodyShift;
    if (s.mode == 1) return renderBlend (aW, bW, s, sr, inf, rp);

    auto finish = [&] (juce::AudioBuffer<float> out)
    {
        inf.beforeFx[2] = startOf (out, sr);
        { Pass whole; whole.noTails = rp.noTails; s.chainC.process (out, sr, whole); }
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
        out.applyGain (hit.loaded() ? hitVol : bodyVol);
        applyWidth (out, hit.loaded() == s.swapped ? s.widthB : s.widthA);
        inf.beforeFx[hit.loaded() == s.swapped ? 1 : 0] = startOf (out, sr);
        (hit.loaded() ? hitChain : bodyChain).process (out, sr, passFor (rp, sr, 0, (int) (0.02 * sr)));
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
    const bool hard = s.xfadeMs < 0.05f;              // CROSSFADE off: a hard splice
    const int X = hard ? 0 : juce::jmax (1, (int) (s.xfadeMs * 0.001 * sr));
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
    {
        // INSTRUMENT: each sound's own volume shape (flat by default): the hit over what is kept of it, the body from its start
        const Adsr& hitEnv = s.swapped ? s.stEnvB : s.stEnvA;
        const Adsr& bodyEnv = s.swapped ? s.stEnvA : s.stEnvB;
        auto shape = [sr] (juce::AudioBuffer<float>& b, int from, int len, const Adsr& e)
        {
            if (e.flat()) return;
            const double lenMs = juce::jmax (1, len) * 1000.0 / sr;
            for (int i = juce::jmax (0, from); i < b.getNumSamples(); ++i)
            {
                const float g = i - from < len ? e.at ((i - from) * 1000.0 / sr, lenMs) : 0.0f;
                for (int ch = 0; ch < b.getNumChannels(); ++ch) b.setSample (ch, i, b.getSample (ch, i) * g);
            }
        };
        shape (hitTrack, 0, K + F + X, hitEnv);
        shape (bodyTrack, preOut, bodyTrack.getNumSamples() - preOut, bodyEnv);
        if (bodyEnv.len > 0.0f)   // the release ends earlier: so does the sound
            bodyTrack.setSize (bodyTrack.getNumChannels(), juce::jlimit (preOut + 64, juce::jmax (preOut + 64, bodyTrack.getNumSamples()), preOut + (int) (bodyEnv.len * 0.001 * sr)), true, true, false);
    }
    applyWidth (hitTrack, s.swapped ? s.widthB : s.widthA);
    applyWidth (bodyTrack, s.swapped ? s.widthA : s.widthB);
    int bodySeam = preOut;                            // where the body's start is in bodyTrack

    inf.beforeFx[s.swapped ? 1 : 0] = startOf (hitTrack, sr);
    inf.beforeFx[s.swapped ? 0 : 1] = startOf (bodyTrack, sr);
    const auto* was = rp.as != nullptr && rp.as->known ? rp.as : nullptr;
    // the two are matched in volume as they are before their effects: turning one up (or filtering it) must not change the other
    const bool dryMatch = s.autoMatch && s.matchDry && was == nullptr && ! (hitChain.effects.empty() && bodyChain.effects.empty());
    auto startOnly = [] (const juce::AudioBuffer<float>& t, int n) { n = juce::jlimit (1, juce::jmax (1, t.getNumSamples()), n); juce::AudioBuffer<float> r (t.getNumChannels(), n); r.clear(); for (int c = 0; c < r.getNumChannels(); ++c) r.copyFrom (c, 0, t, c, 0, juce::jmin (n, t.getNumSamples())); return r; };
    juce::AudioBuffer<float> dryHit (2, 1), dryBody (2, 1); if (dryMatch) { dryHit = startOnly (hitTrack, K + X * 4 + (int) (0.1 * sr)); dryBody = startOnly (bodyTrack, preOut + X * 4 + (int) (0.15 * sr)); }
    hitChain.process (hitTrack, sr, passFor (rp, sr, 0, K + F + X + (int) (0.06 * sr)));
    bodyChain.process (bodyTrack, sr, passFor (rp, sr, was != nullptr ? was->offset : X, preOut + (int) (0.06 * sr)));

    // where the body starts, so that the two meet well
    auto seamOf = [&] (const juce::AudioBuffer<float>& hitTrack, const juce::AudioBuffer<float>& bodyTrack, int bodySeam)
    {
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
        if (hard && s.snapZero && K > 1 && K < hitTrack.getNumSamples())
        {
            // a hard splice meets zero to zero: the body starts on its own crossing going the same way as the hit's
            auto monoAt = [] (const juce::AudioBuffer<float>& t, int i) { return (t.getSample (0, i) + t.getSample (1, i)) * 0.5f; };
            const int slope = monoAt (hitTrack, K) >= monoAt (hitTrack, K - 1) ? 1 : -1;
            const auto bm = monoOf (bodyTrack);
            const double period = body.analysis.pitchHz > 0 ? sr / (body.analysis.pitchHz * std::pow (2.0, bodyShift / 12.0)) : sr * 0.02;
            bodySeam = nearestZeroCrossing (bm.data(), (int) bm.size(), bodySeam, juce::jlimit (8, (int) (0.02 * sr), (int) period), slope);
        }
        return bodySeam;
    };
    if (was == nullptr) bodySeam = seamOf (hitTrack, bodyTrack, bodySeam);

    if (was != nullptr) bodySeam = juce::jlimit (0, juce::jmax (0, bodyTrack.getNumSamples() - 1), was->seam);
    inf.measured.known = true; inf.measured.seam = bodySeam;

    // ---- Levels ----
    float hitGain = 1.0f, bodyGain = 1.0f;
    if (s.autoMatch && was == nullptr)
    {
        const int w = juce::jmax ((int) (0.004 * sr), juce::jmin (K, (int) (0.012 * sr)));
        const float rh = rmsRange (dryMatch ? dryHit : hitTrack, K - w, w), rb = dryMatch ? rmsRange (dryBody, seamOf (dryHit, dryBody, preOut), (int) (0.015 * sr)) : rmsRange (bodyTrack, bodySeam, (int) (0.015 * sr));
        if (rh > 1.0e-6f && rb > 1.0e-6f)
        {
            const float ratio = juce::jlimit (0.06f, 16.0f, rh / rb);
            hitGain = 1.0f / std::sqrt (ratio);
            bodyGain = std::sqrt (ratio);
        }
    }
    hitGain *= juce::Decibels::decibelsToGain (-s.balance * 6.0f) * hitVol;
    bodyGain *= juce::Decibels::decibelsToGain (s.balance * 6.0f) * bodyVol;
    if (was != nullptr) { hitGain = was->hitGain; bodyGain = was->bodyGain; }
    inf.measured.hitGain = hitGain; inf.measured.bodyGain = bodyGain;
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
    const int secLen = juce::jmin (outLen, K + juce::jmax (X, (int) (0.016 * sr)));   // a little past the seam, for the splice search
    juce::AudioBuffer<float> hitSec (2, secLen), bodySec (2, secLen);
    hitSec.clear();
    for (int ch = 0; ch < 2; ++ch)
    {
        hitSec.copyFrom (ch, 0, hitTrack, ch, 0, juce::jmin (secLen, hitTrack.getNumSamples()));
        bodySec.copyFrom (ch, 0, aligned, ch, 0, secLen);
    }
    // how much of each band is the hit (A, B or a blend of both)
    auto hitShare = [&] (int from, float mixB)
    {
        const float wA = from == 0 ? 1.0f : from == 1 ? 0.0f : 1.0f - juce::jlimit (0.0f, 1.0f, mixB);
        return s.swapped ? 1.0f - wA : wA;   // A is the body when swapped
    };
    const float subHit = hitShare (s.subFrom, s.subMix), midHit = hitShare (s.midFrom, s.midMix);
    auto blend = [&] (float h)
    {
        juce::AudioBuffer<float> r (2, secLen);
        for (int ch = 0; ch < 2; ++ch)
        {
            r.copyFrom (ch, 0, hitSec, ch, 0, secLen);
            r.applyGain (ch, 0, secLen, h);
            r.addFrom (ch, 0, bodySec, ch, 0, secLen, 1.0f - h);
        }
        return r;
    };
    juce::AudioBuffer<float> section (2, secLen);
    if (subHit > 0.999f && midHit > 0.999f) section = hitSec;
    else
    {
        juce::AudioBuffer<float> sub (blend (subHit)), mid (blend (midHit)), top (hitSec);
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

    // ---- CROSSFADE off: a hand splice, like in Edison: the hit is cut on its own zero crossing, and the body is slid
    // (by under half a cycle) so it starts on a zero crossing going the same way. Zero meets zero, slope meets slope.
    int bodyShiftSamples = 0;
    if (hard && s.snapZero)
    {
        auto sm = [&] (int t) { return t >= 0 && t < secLen ? (section.getSample (0, t) + section.getSample (1, t)) * 0.5f : 0.0f; };
        const double period = body.analysis.pitchHz > 0 ? sr / (body.analysis.pitchHz * std::pow (2.0, bodyShift / 12.0)) : sr * 0.02;
        const int w = juce::jlimit ((int) (0.002 * sr), secLen - K - 2, (int) (0.012 * sr));
        int P = K;
        for (int p = juce::jmax (1, K); p < K + w; ++p)
            if ((sm (p - 1) <= 0.0f && sm (p) > 0.0f) || (sm (p - 1) >= 0.0f && sm (p) < 0.0f))
            { P = std::abs (sm (p - 1)) < std::abs (sm (p)) ? p - 1 : p; break; }
        const int slope = sm (P + 1) >= sm (P - 1) ? 1 : -1;
        std::vector<float> bmono ((size_t) outLen);
        for (int t = 0; t < outLen; ++t) bmono[(size_t) t] = (aligned.getSample (0, t) + aligned.getSample (1, t)) * 0.5f;
        // the body's crossing at or after its own start (never back into its click)
        const int q = nearestZeroCrossing (bmono.data(), outLen, P + (int) (period * 0.5), (int) (period * 0.5) + 2, slope);
        bodyShiftSamples = was != nullptr ? was->moved : q - P;
        K = was != nullptr ? was->keep : P;
        inf.keepMs = (float) (K * 1000.0 / sr);
        if (bodyShiftSamples != 0)
        {
            juce::AudioBuffer<float> moved (2, outLen);
            moved.clear();
            for (int ch = 0; ch < 2; ++ch)
                for (int t = 0; t < outLen; ++t)
                {
                    const int from = t + bodyShiftSamples;
                    if (from >= 0 && from < outLen) moved.setSample (ch, t, aligned.getSample (ch, from));
                }
            aligned = std::move (moved);
        }
    }

    // ---- Stitch: the hit fades out (F) as the body fades in (X), both centred on K ----
    juce::AudioBuffer<float> out (2, outLen);
    out.clear();
    const int xStart = K - X / 2, xEnd = xStart + X;
    const int fStart = juce::jmax (0, xEnd - F);
    for (int t = 0; t < outLen; ++t)
    {
        float gh = 0.0f, gb = 0.0f;
        if (t < fStart) gh = 1.0f;
        else if (t < xEnd && xEnd > fStart) gh = 0.5f * (1.0f + std::cos (juce::MathConstants<float>::pi * (float) (t - fStart) / (float) juce::jmax (1, xEnd - fStart)));
        if (t >= xEnd) gb = 1.0f;
        else if (t >= xStart && X > 0) gb = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::pi * (float) (t - xStart) / (float) X));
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
    inf.measured.keep = K; inf.measured.moved = bodyShiftSamples; inf.measured.offset = offset + bodyShiftSamples;
    return finish (std::move (out));
}

// ---- Edits --------------------------------------------------------------------------------------------------------------
juce::AudioBuffer<float> resampleBuffer (const juce::AudioBuffer<float>& in, double fromRate, double toRate)
{
    if (std::abs (fromRate - toRate) < 0.5) { juce::AudioBuffer<float> c; c.makeCopyOf (in); return c; }
    auto out = resample (in, 0, in.getNumSamples(), fromRate / toRate);
    out.setSize (2, juce::jmax (1, (int) std::round (in.getNumSamples() * toRate / fromRate)), true);
    return out;
}

void applyEdit (juce::AudioBuffer<float>& buf, double sr, const Edit& e)
{
    const int n = buf.getNumSamples();
    const int a = juce::jlimit (0, n, (int) std::round (e.a * sr)), b = juce::jlimit (a, n, (int) std::round (e.b * sr));
    const int chans = buf.getNumChannels();
    switch (e.type)
    {
        case Edit::remove:
        {
            if (b <= a) return;
            juce::AudioBuffer<float> out (chans, juce::jmax (1, n - (b - a)));
            for (int ch = 0; ch < chans; ++ch)
            {
                out.copyFrom (ch, 0, buf, ch, 0, a);
                if (n - b > 0) out.copyFrom (ch, a, buf, ch, b, n - b);
            }
            buf = std::move (out);
            return;
        }
        case Edit::silence: for (int ch = 0; ch < chans; ++ch) buf.clear (ch, a, b - a); return;
        case Edit::fadeIn:  for (int ch = 0; ch < chans; ++ch) buf.applyGainRamp (ch, a, b - a, 0.0f, 1.0f); return;
        case Edit::fadeOut: for (int ch = 0; ch < chans; ++ch) buf.applyGainRamp (ch, a, b - a, 1.0f, 0.0f); return;
        case Edit::reverse: if (b > a) buf.reverse (a, b - a); return;
        case Edit::insert:
        {
            if (e.clip == nullptr || e.clip->getNumSamples() == 0) return;
            const auto clip = resampleBuffer (*e.clip, e.clipRate, sr);
            const int c = clip.getNumSamples();
            juce::AudioBuffer<float> out (chans, n - (b - a) + c);
            for (int ch = 0; ch < chans; ++ch)
            {
                out.copyFrom (ch, 0, buf, ch, 0, a);
                out.copyFrom (ch, a, clip, juce::jmin (ch, clip.getNumChannels() - 1), 0, c);
                if (n - b > 0) out.copyFrom (ch, a + c, buf, ch, b, n - b);
            }
            buf = std::move (out);
            return;
        }
        default: return;
    }
}

juce::ValueTree Edit::toTree() const
{
    juce::ValueTree t ("EDIT");
    t.setProperty ("type", type, nullptr);
    t.setProperty ("a", a, nullptr);
    t.setProperty ("b", b, nullptr);
    if (clip != nullptr && clip->getNumSamples() > 0)
    {
        juce::FlacAudioFormat flac;
        juce::MemoryBlock block;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream> (block, false);
        const float top = clip->getMagnitude (0, clip->getNumSamples()); auto kept = *clip; if (top > 1.0f) { kept.applyGain (1.0f / top); t.setProperty ("loud", top, nullptr); }
        if (auto w = flac.createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (clipRate)
                                                       .withNumChannels (clip->getNumChannels()).withBitsPerSample (24)))
        {
            w->writeFromAudioSampleBuffer (kept, 0, kept.getNumSamples());
            w.reset();
            t.setProperty ("flac", block.toBase64Encoding(), nullptr);
            t.setProperty ("rate", clipRate, nullptr);
        }
    }
    return t;
}
Edit Edit::fromTree (const juce::ValueTree& t)
{
    Edit e;
    e.type = t.getProperty ("type", 0);
    e.a = t.getProperty ("a", 0.0);
    e.b = t.getProperty ("b", 0.0);
    e.clipRate = t.getProperty ("rate", 44100.0);
    juce::MemoryBlock block;
    if (block.fromBase64Encoding (t.getProperty ("flac").toString()) && block.getSize() > 0)
    {
        juce::FlacAudioFormat flac;
        if (auto reader = std::unique_ptr<juce::AudioFormatReader> (flac.createReaderFor (new juce::MemoryInputStream (block, false), true)))
        {
            auto c = std::make_shared<juce::AudioBuffer<float>> (2, (int) reader->lengthInSamples);
            reader->read (c.get(), 0, (int) reader->lengthInSamples, 0, true, true);
            if (reader->numChannels == 1) c->copyFrom (1, 0, *c, 0, 0, c->getNumSamples());
            if (const float loud = t.getProperty ("loud", 1.0f); loud > 1.0f && loud < 1000.0f) c->applyGain (loud);
            e.clip = c;
        }
    }
    return e;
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

float softClip (float x) noexcept
{
    constexpr float knee = 0.5f, ceiling = 0.98855f;   // -6 dB, -0.1 dB
    const float a = std::abs (x);
    if (a <= knee) return x;
    const float y = knee + (ceiling - knee) * std::tanh ((a - knee) / (ceiling - knee));
    return x < 0 ? -y : y;
}
void applyLevel (juce::AudioBuffer<float>& buf, int mode, RenderInfo& info)
{
    const int n = buf.getNumSamples();
    const float before = n > 0 ? buf.getMagnitude (0, n) : 0.0f;
    info.rawPeakDb = juce::Decibels::gainToDecibels (before, -100.0f);
    if (n > 0 && before > 0.0f)
    {
        if (mode == 0)
        {
            for (int ch = 0; ch < buf.getNumChannels(); ++ch)
            {
                auto* d = buf.getWritePointer (ch);
                for (int i = 0; i < n; ++i) d[i] = softClip (d[i]);
            }
        }
        else if (mode == 1)
            buf.applyGain (juce::Decibels::decibelsToGain (-0.3f) / before);
    }
    const float after = n > 0 ? buf.getMagnitude (0, n) : 0.0f;
    info.peakDb = juce::Decibels::gainToDecibels (after, -100.0f);
    info.levelDb = info.peakDb - info.rawPeakDb;
}

juce::AudioBuffer<float> atRate (const juce::AudioBuffer<float>& in, double from, double to)
{
    const int n = in.getNumSamples(), chans = in.getNumChannels(); if (n == 0 || from <= 0 || to <= 0 || std::abs (from - to) < 0.01) return in;
    constexpr double pi = juce::MathConstants<double>::pi, beta = 11.0; constexpr int half = 96, fine = 512;      // Kaiser window: more than 110 dB down
    auto bessel = [] (double x) { double sum = 1, term = 1; for (int k = 1; k < 60; ++k) { term *= (x / (2 * k)) * (x / (2 * k)); sum += term; if (term < 1e-14 * sum) break; } return sum; };
    const double cut = juce::jmin (1.0, to / from) * 0.965, wide = half / juce::jmin (1.0, to / from), i0 = bessel (beta); const int reach = (int) std::ceil (wide), steps = reach * fine;
    std::vector<double> h ((size_t) steps + 2, 0.0); for (int i = 0; i <= steps; ++i) { const double x = (double) i / fine, u = x / wide; if (u >= 1.0) continue; const double a = pi * cut * x; h[(size_t) i] = cut * (x < 1e-9 ? 1.0 : std::sin (a) / a) * bessel (beta * std::sqrt (1 - u * u)) / i0; }
    const int m = juce::jmax (1, (int) std::ceil (n * to / from)); juce::AudioBuffer<float> out (chans, m); std::vector<double> w ((size_t) (2 * reach + 2));
    for (int i = 0; i < m; ++i)
    {
        const double at = i * from / to; const int a = juce::jmax (0, (int) std::ceil (at - wide)), b = juce::jmin (n - 1, (int) std::floor (at + wide)); for (int k = a; k <= b; ++k) { const double x = std::abs (at - k) * fine; const int q = juce::jmin (steps, (int) x); w[(size_t) (k - a)] = h[(size_t) q] + (h[(size_t) q + 1] - h[(size_t) q]) * (x - q); }
        for (int c = 0; c < chans; ++c) { const auto* d = in.getReadPointer (c); double sum = 0; for (int k = a; k <= b; ++k) sum += w[(size_t) (k - a)] * d[k]; out.setSample (c, i, (float) sum); }
    }
    return out;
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
