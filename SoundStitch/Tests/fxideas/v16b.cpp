// V16 (28 Dec): the four old rounds of Flanger pictures again, all 80 under their old numbers (65 became the picture of Classic, 30 the Bode's)
#include "kit.h"
#include <cstdio>
#include <iostream>
namespace fxi { Set flanger2(), flanger3(), flanger4(); }
int v16FlangerMenu (const juce::File& dir, const juce::String& how)
{
    using namespace fxi; using namespace ss::ui; juce::ScopedJuceInitialiser_GUI gui; nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4); fxi::col = juce::Colour (0xffb466e0).brighter (0.12f); dir.createDirectory();
    std::vector<Anim> all; for (const auto& s : { flanger(), flanger2(), flanger3(), flanger4() }) { std::cout << s.name << " " << s.v.size() << std::endl; for (const auto& x : s.v) all.push_back (x); }
    const int cols = 4, per = 20, cw = 246, st = 138, gap = 12, lab = 34, nf = 80, k = 1; const bool film = how == "film";
    for (int from = 0; from < (int) all.size(); from += per)
    {
        const int n = juce::jmin (per, (int) all.size() - from), rows = (n + cols - 1) / cols, W = (gap + cols * (cw + gap)) * k, H = ((gap + rows * (st + lab)) * k + 1) / 2 * 2; const auto name = "Flanger " + juce::String (from + 1) + " to " + juce::String (from + n); FILE* ff = nullptr;
        if (film) { const auto f = dir.getChildFile (name + ".mp4"); f.deleteFile(); ff = popen (("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s " + std::to_string (W) + "x" + std::to_string (H) + " -r 25 -i - -c:v libx264 -preset medium -crf 21 -pix_fmt yuv420p -movflags +faststart \"" + f.getFullPathName().toStdString() + "\"").c_str(), "w"); }
        std::vector<std::vector<unsigned char>> frames; for (int f = 0; f < nf; ++f)
        {
            if (! film && f != 23) continue; fxi::p = (d) f / nf; fxi::a = .80; fxi::J = fxi::p; juce::Image im (juce::Image::RGB, W, H, true);
            {
                juce::Graphics g (im); fxi::G = &g; g.fillAll (juce::Colours::black); for (int i = 0; i < n; ++i)
                {
                    const juce::Rectangle<int> c (gap + (i % cols) * (cw + gap), gap + (i / cols) * (st + lab), cw, st); const int no = from + i + 1; g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (c.toFloat(), 12.0f);
                    { juce::Graphics::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (c.toFloat(), 12.0f); g.reduceClipRegion (clip); g.addTransform (juce::AffineTransform::translation ((float) c.getCentreX(), (float) c.getCentreY())); all[(size_t) (from + i)].draw(); }
                    g.setColour (juce::Colours::white.withAlpha (no == 65 ? 1.0f : .86f)); g.setFont (body (13.0f, true)); g.drawText (juce::String (no) + "  " + all[(size_t) (from + i)].name + (no == 65 ? "  (now)" : ""), c.withY (c.getBottom() + 3).withHeight (22).translated (4, 0), juce::Justification::centredLeft);
                }
                fxi::G = nullptr;
            }
            if (ff == nullptr) { const auto q = dir.getChildFile (name + ".png"); q.deleteFile(); juce::FileOutputStream o (q); juce::PNGImageFormat().writeImageToStream (im, o); continue; }
            std::vector<unsigned char> raw ((size_t) (W * H * 3)); const juce::Image::BitmapData b (im, juce::Image::BitmapData::readOnly); size_t o = 0; for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const auto c = b.getPixelColour (x, y); raw[o++] = c.getRed(); raw[o++] = c.getGreen(); raw[o++] = c.getBlue(); } frames.push_back (std::move (raw));
        }
        if (ff) { for (int loop = 0; loop < 4; ++loop) for (const auto& f : frames) fwrite (f.data(), 1, f.size(), ff); pclose (ff); } std::cout << name << std::endl;
    }
    return 0;
}
#ifdef V16_ALONE
int main (int argc, char** argv) { return v16FlangerMenu (juce::File (argv[1]), argc > 2 ? argv[2] : ""); }
#endif
