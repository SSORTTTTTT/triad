// V15 mockups (26 Dec): how one hit moves each effect's picture, twenty ways each. The same drawing kit as the plugin's own pictures; what is picked goes into Source/FxLive.cpp
#pragma once
#include "v12.h"
#include <cstdio>
namespace v15
{
using namespace fxi; using v12::R;
struct Now { d t = 0, T = 0, level = 0, rush = 0; int count = 0; d age[4] { 9, 9, 9, 9 }; };   // seconds; how loud it is (0..1); what the hits have added to the time; how many hits so far
inline Now now;
inline std::vector<d> beats { 0, .8571, 1.7143, 2.1429, 2.5714 };   // when the hits come, in seconds of the loop
inline d gau (d x, d w) { return exp (-(x * x) / (w * w)); }
inline d E (d in = .012, d out = .20) { d s = 0; for (d t : now.age) if (t > 0) s += (1 - exp (-t / in)) * exp (-t / out); return s; }                    // up at once, then away
inline d A1 (d in = .012, d out = .20) { return tanh (1.25 * E (in, out)); }                                                                               // the same, never over 1
inline d Spr (d f = 2.4, d out = .26) { d s = 0; for (d t : now.age) if (t > 0) s += exp (-t / out) * sin (TAU * f * t); return s; }                         // springs to and fro
inline d Ring (d r, d speed = 2.0, d w = .16, d fade = 1.0, d late = 0) { d s = 0; for (d t : now.age) if (t > late) s += gau (r - speed * (t - late) + .06, w) * exp (-(t - late) * fade); return s; }   // a wave that runs away from r = 0
inline d Two (d r, d speed = 2.0, d w = .13, d fade = 1.0) { return Ring (r, speed, w, fade) + .7 * Ring (r, speed, w, fade, .17); }
inline d Dip (d at = .035, d w = .032) { d s = 0; for (d t : now.age) s += gau (t - at, w); return s; }                                                    // for a moment
inline d Shoot() { return -.80 * Dip() + 1.20 * [] { d s = 0; for (d t : now.age) if (t > .06) s += (1 - exp (-(t - .06) / .02)) * exp (-(t - .06) / .22); return s; }(); }   // ducks, then shoots up
inline d vn (d x, d y) { const d ix = floor (x), iy = floor (y), u = sm (x - ix), v = sm (y - iy); auto h = [] (d q, d w) { return hs (q * 1.31 + w * 57.7); }; return mix (mix (h (ix, iy), h (ix + 1, iy), u), mix (h (ix, iy + 1), h (ix + 1, iy + 1), u), v); }
inline d tw (d x) { return 1 - 4 * abs (fr (x + .25) - .5); }                                                                                              // like sin (2 pi x), but pointed
struct Look { const char* effect; int first; std::vector<const char*> names; void (*draw) (int way, d T); d speed; d aspect; };   // aspect: how wide the box is for its height
struct Out   // frames to a GIF, or stills
{
    juce::File dir; juce::String name; int W0, H0; FILE* ff = nullptr; std::vector<unsigned char> raw; juce::Image im; int n = 0;
    Out (const juce::File& o, const juce::String& nm, int w, int h, int delay, bool film) : dir (o), name (nm), W0 (w), H0 (h), raw ((size_t) (w * h * 3)), im (juce::Image::RGB, w, h, true) { o.createDirectory(); if (film) ff = popen (("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s " + juce::String (w) + "x" + juce::String (h) + " -r 100/" + juce::String (delay) + " -i - -filter_complex \"split[a][b];[a]palettegen=max_colors=128:stats_mode=full[p];[b][p]paletteuse=dither=none:diff_mode=rectangle\" '" + o.getChildFile (nm + ".gif").getFullPathName() + "'").toRawUTF8(), "w"); }
    void add() { if (ff == nullptr) { v12::savePng (im, dir.getChildFile (name + "_" + juce::String (n++) + ".png")); return; } const juce::Image::BitmapData b (im, juce::Image::BitmapData::readOnly); size_t o = 0; for (int y = 0; y < H0; ++y) { const auto* s = b.getLinePointer (y); for (int x = 0; x < W0; ++x, s += b.pixelStride) { raw[o++] = s[2]; raw[o++] = s[1]; raw[o++] = s[0]; } } fwrite (raw.data(), 1, raw.size(), ff); }
    ~Out() { if (ff) pclose (ff); }
};
extern int satField;   // 0 Tape, 1 Tube, 2 Transformer
Look flangerLook(), phaserLook(), chorusLook(), hyperLook(), bodeLook(), delayLook15(), eqLook(), compressorLook(), multibandLook(), saturationLook(), clipperLook(), filterLook(), tubeLook(), transformerLook(), pingLook(), wideLook();
int signs (const juce::File&, const juce::StringArray&), places (const juce::File&, const juce::StringArray&);
int icons (const juce::File&, const juce::StringArray&), plumes (const juce::File&, const juce::StringArray&), louder (const juce::File&, const juce::StringArray&);
}
