// V13, next round (25 Dec, 19:27): the Distortion's 16 pictures stay as they are; ten ways each of them moves when a sound hits it.
// First on normal knobs, then Mix, Drive and Tone from 0 to 100. With the sound, worked out by the real effect
#include "v12.h"
#include "../../Source/FxLive.h"
#include <cstdio>
namespace v12
{
using namespace ss::ui;
int hits14 (const juce::File& out, const juce::String& what)
{
    static const char* names[] { "", "Jump", "Spring", "From the middle", "Left to right", "Towards you", "Rush", "More drive", "Light only", "Ducks, then shoots up", "Follows the loudness",
        "Snaps into pieces", "Cut into strips", "Blown to dust", "Whipped", "A hole torn in it", "Crushed into teeth", "Wound up", "Shattered like glass", "The signal is lost", "Falls down, whipped tight", "Half 9, half 10", "More of 9: ducks, shoots up", "More of 10: follows the loudness", "Half 6, half 9", "More of 6: rushes on", "More of 9: ducks, shoots up", "", "", "", "",
        "Round teeth", "Molars", "Domes, from the middle", "Two jaws bite", "Fins, leaning", "One after the other", "Fingers", "Springing up and down", "A crown", "Crumpled like a can",
        "The same, hardly drifting", "Peaks go square", "Cut flat under a ceiling", "Square teeth", "Square, round corners", "Steps", "A wave turns square", "Blocks", "Sharp teeth, cut flat", "Pressed by a plate", "Square, with fire on top", "In a circle", "Two circles", "Foot down, then the circle", "", "", "", "", "", "",
        "Ceiling and floor bite", "Teeth both ways", "Long fangs", "Closes like a zip", "Chews sideways", "Falls through the floor", "Mirrored below", "Teeth with roots", "A cave closes", "Turns over",
        "Crystals", "Thorns with thorns", "Fans of needles", "Barbed branches", "Folded paper", "Slivers thrown up", "Plants of blades", "Closing claws", "Stars, all spikes", "Towers with a stone",
        "Mirror, long sharp fangs", "Mirror, jagged edge", "63, sharper", "63, mirrored", "Fangs into the gaps", "Ridge behind ridge", "Jagged mirror", "Sharp wave, mirrored", "Fangs to the middle", "Cracked edges" };
    const auto fx = ss::createEffect ("Distortion"); const juce::Colour red (0xffe4574e); const auto args = juce::StringArray::fromTokens (what, "|", "");   // hits|mode|still time (or film)|sound
    const int mode = args[1].getIntValue(), from = args[4].getIntValue(); /* 10: the violent ones, 11 to 20 */ const bool film = args[2] == "film"; const double stillAt = args[2].getDoubleValue(), beat = 60.0 / 140.0 * 2, sr = 44100, secs = beat * 16 + .35; const int fps = 30, cw = 456, ch = 256, W0 = 1440, tiles = from == 40 ? 11 : from == 30 || from == 60 || from == 70 || from == 80 ? 10 : from >= 20 ? 3 : 10, H0 = tiles == 3 ? 600 : 1232;
    auto knobs = [&] (double t) { double k[3] { .5, .5, 1 }; const double q = t / beat; auto run = [&] (double from) { return cl ((q - from - .15) / 3.35); }; auto back = [&] (double from, double v) { return mix (1, v, sm (cl ((q - from - 3.6) / .35))); };   // drive, mix, tone
        if (q >= 4 && q < 8) k[1] = q < 4.15 ? mix (.5, 0, sm ((q - 4) / .15)) : q < 7.6 ? run (4) : back (4, .5); if (q >= 8 && q < 12) k[0] = q < 8.15 ? mix (.5, 0, sm ((q - 8) / .15)) : q < 11.6 ? run (8) : back (8, .5); if (q >= 12) k[2] = q < 12.15 ? mix (1, 0, sm ((q - 12) / .15)) : run (12); return std::array<double, 3> { k[0], k[1], k[2] }; };
    // the sound: one hit after the other, each through the effect with the knobs as they are then
    const auto in = load (args[3], 1.2); const int N = (int) (secs * sr); juce::AudioBuffer<float> all (2, N); all.clear(); std::vector<double> at;
    for (int h = 0; h < 16; ++h)
    {
        const double t0 = h * beat; at.push_back (t0); const auto k = knobs (t0 + .12); fx->typeChosen (mode); fx->params[0].setNormalised ((float) k[0]); fx->params[1].setNormalised ((float) k[2]); fx->params[2].setNormalised ((float) k[1]);
        const int len = (int) ((h == 15 ? secs - t0 : beat) * sr); juce::AudioBuffer<float> b (2, len); b.clear(); const double step = in.sr / sr; for (int c = 0; c < 2; ++c) for (int i = 0; i < len; ++i) { const double x = i * step; const int n = (int) x; if (n + 1 < in.b.getNumSamples()) b.setSample (c, i, (float) mix (in.b.getSample (c, n), in.b.getSample (c, n + 1), x - n)); }
        fx->process (b, sr); b.applyGainRamp (len - 700, 700, 1, 0); const float pk = b.getMagnitude (0, len); if (pk > 0) b.applyGain (.8f / pk); for (int c = 0; c < 2; ++c) all.copyFrom (c, (int) (t0 * sr), b, c, 0, juce::jmin (len, N - (int) (t0 * sr)));
    }
    std::vector<float> loud ((size_t) (N / 441 + 2)); { float e = 0; for (int i = 0; i < N; ++i) { const float a0 = std::abs (all.getSample (0, i)); e = a0 > e ? e + (a0 - e) * .02f : e * .99985f; loud[(size_t) (i / 441)] = juce::jmin (1.0f, e / .8f); } }
    const auto wav = out.getChildFile ("hits" + juce::String (mode) + ".wav"); out.createDirectory(); wav.deleteFile(); { juce::WavAudioFormat f; auto s = std::make_unique<juce::FileOutputStream> (wav); std::unique_ptr<juce::AudioFormatWriter> w (f.createWriterFor (s.get(), sr, 2, 16, {}, 0)); s.release(); w->writeFromAudioSampleBuffer (all, 0, N); }
    std::unique_ptr<FILE, int (*)(FILE*)> pipe (nullptr, +[] (FILE*) { return 0; }); FILE* ff = nullptr;
    if (film) ff = popen (("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s " + juce::String (W0) + "x" + juce::String (H0) + " -r " + juce::String (fps) + " -i - -i " + wav.getFullPathName() + " -c:v libx264 -preset medium -crf 23 -pix_fmt yuv420p -c:a aac -b:a 160k -movflags +faststart -shortest '" + out.getChildFile ("hits" + juce::String (mode) + ".mp4").getFullPathName() + "'").toRawUTF8(), "w");
    double T = 0; const int frames = film ? (int) (secs * fps) : (int) (stillAt * fps) + 1; std::vector<unsigned char> raw ((size_t) (W0 * H0 * 3)); juce::Image im (juce::Image::RGB, W0, H0, true);
    for (int f = 0; f < frames; ++f)
    {
        const double t = f / (double) fps; const auto k = knobs (t); T += (.22 + 1.25 * k[1] * k[1]) / fps; if (! film && f + 1 < frames) continue;
        fxart::Live l; l.mode = mode; l.v = { k[0], k[2], k[1] }; l.T = T; l.level = loud[(size_t) (t * 100)]; int n = 0; for (int h = (int) at.size() - 1; h >= 0; --h) { const double a0 = t - at[(size_t) h]; if (a0 < 0) continue; if (n == 0) l.hits = h + 1; if (n < 4) l.age[n++] = a0; l.rush += 1.1 * fxart::hitForce (l.v) * (1 - std::exp (-a0 / .22)); }
        juce::Graphics g (im); g.fillAll (juce::Colour (0xff050506));
        for (int w = 1; w <= tiles; ++w)
        {
            const int c = (w - 1) % 3, r = (w - 1) / 3; const R b ((float) (20 + c * (cw + 16)), (float) (18 + r * 302), (float) cw, (float) ch); g.setColour (boxC); g.fillRoundedRectangle (b, 14); l.way = w + from; fxart::drawLive (g, b, "Distortion", red, l);
            word (g, juce::String (w + from), R (b.getX() + 6, b.getBottom() + 9, 34, 24), bf (19, true), W (.97)); word (g, names[w + from], R (b.getX() + (w + from > 9 ? 36 : 28), b.getBottom() + 9, 400, 24), bf (18), W (.66));
        }
        const float step = tiles == 11 ? 142 : 190, px = tiles == 3 ? 50 : tiles == 11 ? 20 + 2 * (cw + 16) + 16 : 20 + cw + 16 + 30, py = 18 + (tiles == 3 ? 1 : 3) * 302; word (g, fx->modes[mode], R (px, py + 4, 500, 44), hf (34), lit (red)); const int turning = t / beat < 4 ? -1 : t / beat < 8 ? 2 : t / beat < 12 ? 0 : 1; const char* kn[] { "Drive", "Tone", "Mix" }; const double kv[] { k[0], k[2], k[1] };
        for (int i = 0; i < 3; ++i) knob (g, px + 70 + i * step, py + 158, 40, kn[i], juce::String (juce::roundToInt (kv[i] * 100)) + "%", kv[i], red, i == turning ? 1 : 0);
        if (ff) { const juce::Image::BitmapData d0 (im, juce::Image::BitmapData::readOnly); size_t o = 0; for (int y = 0; y < H0; ++y) { const auto* s = d0.getLinePointer (y); for (int x = 0; x < W0; ++x, s += d0.pixelStride) { raw[o++] = s[2]; raw[o++] = s[1]; raw[o++] = s[0]; } } fwrite (raw.data(), 1, raw.size(), ff); }
    }
    if (ff) pclose (ff); else savePng (im, out.getChildFile ("hits" + juce::String (mode) + ".png")); return 0;
}
}
