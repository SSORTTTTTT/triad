// V15 mockups: ten ways in one GIF, all to the same five hits
#include "v15.h"
#include <cstdio>
namespace v15
{
constexpr d loopSecs = 3.4286;
void setNow (d t, d speed)
{
    now = {}; now.t = t; now.T = t * speed; std::vector<d> ages; for (int c = 1; c >= -2; --c) for (int h = (int) beats.size() - 1; h >= 0; --h) { const d a0 = t - (beats[(size_t) h] + c * loopSecs); if (a0 >= 0) ages.push_back (a0); } for (size_t i = 0; i < 4 && i < ages.size(); ++i) now.age[i] = ages[i];
    for (d a0 : ages) { now.level = mx (now.level, (1 - exp (-a0 / .010)) * exp (-a0 / .36)); } const int nb = (int) beats.size(); const auto& hitAt = beats; for (int h = 0; h < nb; ++h) if (t >= hitAt[(size_t) h]) { now.count = h + 1; now.rush += 1 - exp (-(t - hitAt[(size_t) h]) / .22); } for (int h = 0; h < nb; ++h) now.rush -= exp (-(t + loopSecs - hitAt[(size_t) h]) / .22);
}
int films (const juce::File& out, const juce::String& what)   // v15|effect|film or times|first way (0 or 10)|hundredths of a second a picture|width of one|colours
{
    const auto args = juce::StringArray::fromTokens (what, "|", ""); Look looks[] { flangerLook(), phaserLook(), chorusLook(), hyperLook(), bodeLook(), delayLook15(), eqLook(), compressorLook(), multibandLook(), saturationLook(), clipperLook(), filterLook(), tubeLook(), transformerLook(), pingLook(), wideLook() };
    const Look* look = nullptr; for (auto& q : looks) if (args[1].equalsIgnoreCase (q.effect)) look = &q; if (look == nullptr) return 1; satField = args[1] == "Saturation Tube" ? 1 : args[1] == "Saturation Transformer" ? 2 : 0; if (args[1] == "Delay Ping-pong") beats = { 0, loopSecs / 2 }; const bool film = args[2] == "film", ambient = args[1] == "Filter"; const int from = args[3].getIntValue(), n = juce::jmin (10, (int) look->names.size() - from), delay = args.size() > 4 ? args[4].getIntValue() : ambient ? 8 : 5, colours = args.size() > 6 ? args[6].getIntValue() : ambient ? 200 : 96; const d fps = 100.0 / delay;
    const int cw = args.size() > 5 ? args[5].getIntValue() : 444, ch = juce::roundToInt (cw / look->aspect), W0 = 2 * cw + 3 * 14, rowH = ch + 36, H0 = 62 + (n + 1) / 2 * rowH + 6; const d secs = ambient ? 6.0 : loopSecs; const juce::Colour c = v12::cC; out.createDirectory();
    const auto name = juce::String (look->effect).replaceCharacter ('/', '-') + " " + juce::String (look->first + from) + " to " + juce::String (look->first + from + n - 1); FILE* ff = nullptr;
    if (film) ff = popen (("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s " + juce::String (W0) + "x" + juce::String (H0) + " -r 100/" + juce::String (delay) + " -i - -filter_complex \"split[a][b];[a]palettegen=max_colors=" + juce::String (colours) + ":stats_mode=full[p];[b][p]paletteuse=dither=" + (ambient ? "bayer:bayer_scale=4" : "none") + ":diff_mode=rectangle\" '" + out.getChildFile (name + ".gif").getFullPathName() + "'").toRawUTF8(), "w");
    std::vector<d> stills; if (! film) for (auto& s : juce::StringArray::fromTokens (args[2], ",", "")) stills.push_back (s.getDoubleValue()); const int frames = film ? juce::roundToInt (secs * fps) : (int) stills.size(); std::vector<unsigned char> raw ((size_t) (W0 * H0 * 3)); juce::Image im (juce::Image::RGB, W0, H0, true);
    for (int f = 0; f < frames; ++f)
    {
        const d t = film ? f / fps : stills[(size_t) f]; juce::Graphics g (im); g.fillAll (juce::Colour (0xff050506)); v12::word (g, look->effect, R (16, 10, 560, 42), v12::hf (28), v12::lit (c));
        if (! ambient) { const float x0 = (float) W0 - 330, w = 310, y = 32; const auto& hitAt = beats; for (int h = 0; h < (int) beats.size(); ++h) { juce::Path q; const float x = x0 + w * (float) (hitAt[(size_t) h] / loopSecs); q.startNewSubPath (x, y); for (int i = 0; i <= 30; ++i) q.lineTo (x + (float) i * 1.0f, y - 16.0f * (float) exp (-i / 7.0)); for (int i = 30; i >= 0; --i) q.lineTo (x + (float) i * 1.0f, y + 16.0f * (float) exp (-i / 7.0)); q.closeSubPath(); const d on = t >= hitAt[(size_t) h] ? exp (-(t - hitAt[(size_t) h]) / .25) : 0; g.setColour (c.interpolatedWith (juce::Colours::white, (float) (.8 * on)).withAlpha ((float) (.35 + .65 * on))); g.fillPath (q); } g.setColour (v12::W (.9)); g.fillRect (x0 + w * (float) (t / loopSecs), y - 18, 1.5f, 36.0f); }
        for (int i = 0; i < n; ++i)
        {
            const int k = from + i; const R b ((float) (14 + (i % 2) * (cw + 14)), (float) (62 + i / 2 * rowH), (float) cw, (float) ch); setNow (t, look->speed); g.setColour (v12::boxC); g.fillRoundedRectangle (b, 14);
            { juce::Graphics::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (b, 14); g.reduceClipRegion (clip); G = &g; col = c.brighter (.12f); g.addTransform (juce::AffineTransform::scale (cw / 246.0f).translated (b.getCentreX(), b.getCentreY())); look->draw (k + 1, now.T); }
            v12::word (g, juce::String (look->first + k), R (b.getX() + 4, b.getBottom() + 5, 44, 24), v12::bf (17, true), v12::W (.97)); v12::word (g, look->names[(size_t) k], R (b.getX() + 46, b.getBottom() + 5, 390, 24), v12::bf (16), v12::W (.66));
        }
        if (ff) { const juce::Image::BitmapData d0 (im, juce::Image::BitmapData::readOnly); size_t o = 0; for (int y = 0; y < H0; ++y) { const auto* s = d0.getLinePointer (y); for (int x = 0; x < W0; ++x, s += d0.pixelStride) { raw[o++] = s[2]; raw[o++] = s[1]; raw[o++] = s[0]; } } fwrite (raw.data(), 1, raw.size(), ff); }
        else v12::savePng (im, out.getChildFile (juce::String (look->effect).replaceCharacter ('/', '-') + "_" + juce::String (from) + "_" + juce::String (f) + ".png"));
    }
    if (ff) pclose (ff); return 0;
}
}
