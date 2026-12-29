#pragma once
// The logo by itself (29 December 2026, 22:59): a large picture on nothing, and frames of its movement as in the header (one white mound, three come out of it, and back: seven seconds a round), raw on stdout's file for ffmpeg.
#include "Mock68.h"
namespace mocklogo
{
inline float soft_ (float t) { t = juce::jlimit (0.0f, 1.0f, t); return t * t * (3.0f - 2.0f * t); }
inline std::array<float, 3> breath (double t, float much) { std::array<float, 3> a; for (int i = 0; i < 3; ++i) a[(size_t) i] = much * (0.5f + 0.5f * std::sin (juce::MathConstants<float>::twoPi * ((float) (t / 3.5) - (float) i / 3.0f))); return a; }
inline void draw (juce::Graphics& g, float side, float open, const std::array<float, 3>& lift) { const float s = side / 50.0f; triad::signs::drawMark (g, { side * .5f, side * .5f + 0.4f * s }, s, open, lift); }
inline void run (const juce::File& dir)
{
    dir.createDirectory();
    { const int side = 2048; juce::Image im (juce::Image::ARGB, side, side, true, juce::SoftwareImageType()); { juce::Graphics g (im); draw (g, (float) side, 1.0f, { .08f, .08f, .08f }); } juce::PNGImageFormat png; juce::FileOutputStream f (dir.getChildFile ("Triad logo.png")); f.setPosition (0); f.truncate(); png.writeImageToStream (im, f); }
    const int side = 1080, fps = 60, frames = 7 * fps; auto* pipe = popen (("env -u LD_PRELOAD ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgra -s 1080x1080 -r 60 -i - -c:v libx264 -crf 12 -preset medium -pix_fmt yuv420p -movflags +faststart \"" + dir.getChildFile ("once.mp4").getFullPathName() + "\"").toRawUTF8(), "w");
    for (int k = 0; k < frames; ++k)
    {
        // It starts and ends with the three: a still of the first frame is the logo.
        const double t = (double) k / fps, q = std::fmod (t + 2.6, 7.0); const float open = soft_ ((float) ((q - .45) / 1.0)) * (1.0f - soft_ ((float) ((q - 5.9) / 1.0)));
        juce::Image im (juce::Image::RGB, side, side, true, juce::SoftwareImageType()); { juce::Graphics g (im); g.fillAll (juce::Colours::black); draw (g, (float) side, open, breath (t, .16f)); } im = im.convertedToFormat (juce::Image::ARGB); const juce::Image::BitmapData d (im, juce::Image::BitmapData::readOnly);
        for (int y = 0; y < side; ++y) std::fwrite (d.getLinePointer (y), 1, (size_t) side * 4, pipe);
    }
    pclose (pipe);
}
}
