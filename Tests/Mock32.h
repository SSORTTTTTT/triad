#pragma once
// Mock-ups for v26, part nine (26 December, 23:33: "can you show each place that these new icons will be on the menus"): pictures of the real windows with the icons
// in their places, over each the numbers to choose from. The pictures are 1.5 times the window.
#include "Mock31.h"
namespace mock32
{
using namespace mock31;
struct Place { float x, y; const char* word; const char* numbers; std::function<void (const Pen&)> draw; bool on = false; float dx = 0, dy = -22; };
inline std::function<void (const Pen&)> c (int k, d u = .30) { return [k, u] (const Pen& p) { choice (p, k, u); }; }
inline std::function<void (const Pen&)> st (int k, int i, d u = .30) { return [k, i, u] (const Pen& p) { setSign (p, k, i, u); }; }
inline C yellow() { return C (0xffffd34d); }
inline void put (G& g, const std::vector<Place>& all, float size = .82f, C accent = violet())
{
    for (auto& a : all)
    {
        a.draw (Pen { g, { a.x, a.y }, size, W (.95f), violet(), 1 }); say (g, S::fromUTF8 (a.word), a.x, a.y + 23, 12.0f, a.on ? accent.brighter (.2f) : W (.80f), J::centred);
        if (*a.numbers) { const S n = S::fromUTF8 (a.numbers); const float w = textWidth (n, stitch::body (10.0f, true)) + 8; g.setColour (yellow().withAlpha (.95f)); g.fillRoundedRectangle (R (w, 14).withCentre ({ a.x + a.dx, a.y + a.dy }), 4); say (g, n, a.x + a.dx, a.y + a.dy, 10.0f, juce::Colours::black, J::centred); }
    }
}
inline void wipe (G& g, R r, C with) { g.setColour (with); g.fillRect (r); }
inline void window (const juce::File& dir, const S& name, const juce::File& picture, R part, float scale, std::function<void (G&)> draw)   // part: of the window, in its own points
{
    const auto im = juce::ImageFileFormat::loadFrom (picture); if (! im.isValid()) { std::cout << "  no " << picture.getFullPathName() << std::endl; return; }
    still (dir, name, juce::roundToInt (part.getWidth()), juce::roundToInt (part.getHeight()), [&] (G& g) { g.addTransform (juce::AffineTransform::translation (-part.getX(), -part.getY())); g.drawImageTransformed (im, juce::AffineTransform::scale (1 / 1.5f)); draw (g); }, scale);
}
inline void make (const juce::File& dir, const juce::File& a, const juce::File& b)
{
    const C page (0xff050506), panel (0xff141414), black = juce::Colours::black;
    const auto bar = [&] (G& g) { wipe (g, { 296, 456, 284, 44 }, page); wipe (g, { 655, 456, 82, 44 }, page); put (g, { { 322, 474, "Snap", "363-366", c (364), true }, { 384, 474, "Save", "", [] (const Pen& p) { p.g.setColour (W (.9f)); stitch::makeSignButton (stitch::SignButton::save, "Save"); Path o; o.addRoundedRectangle (R (17, 17).withCentre (p.c), 2.6f); o.addRectangle (p.c.x - 4.5f, p.c.y - 8.5f, 9.0f, 5.5f); o.addRectangle (p.c.x - 5.0f, p.c.y + 1.0f, 10.0f, 7.5f); p.g.strokePath (o, juce::PathStrokeType (1.5f)); } }, { 452, 474, "Spectrum", "355-358", c (355), true }, { 534, 474, "Full spectrum", "359-362", c (359) }, { 672, 474, "2x", "367-370", c (368) }, { 720, 474, "1/2", "371-374", c (372, .6) } }, .72f); };
    window (dir, "1 LFO page", a.getChildFile ("51 Routing.png"), { 0, 0, 1000, 700 }, 1.5f, [&] (G& g)
    {
        bar (g); wipe (g, { 716, 112, 258, 332 }, panel);
        say (g, "Trigger", 722, 130, 17, W (.95f), J::centredLeft, true); put (g, { { 752, 172, "Song", "291-294", c (293, .45) }, { 830, 172, "Audio", "295-298", c (298, .16), true }, { 745, 238, "This band", "299-302", c (299), true }, { 806, 238, "Full sound", "303-306", c (303) }, { 866, 238, "Every hit", "307-310", c (307), true }, { 932, 238, "After a pause", "311-314", c (311) } }, .78f);
        say (g, "Routing", 722, 292, 17, W (.95f), J::centredLeft, true); g.setColour (black); g.fillRoundedRectangle (R (718, 308, 252, 66), 8); ball (Pen { g, { 734, 326 }, 1, W (1), violet(), 1 }, 0, 0, 3.5, violet().brighter (.3f)); say (g, "Band Mix", 748, 326, 12.5f, W (.9f), J::centredLeft); say (g, "100%", 748, 346, 12.5f, W (.9f), J::centredLeft); g.setColour (band (0)); g.fillRoundedRectangle (R (734, 360, 118, 2.4f), 1.2f);
        put (g, { { 888, 342, "Invert", "", c (323, .06) }, { 940, 342, "Lock", "327-330", c (327, .7) } }, .72f); put (g, { { 760, 408, "Route to", "315-318", c (318, .22) }, { 846, 408, "Learn", "319-322", c (322) } }, .82f);
    });
    window (dir, "2 LFO page, the dice", a.getChildFile ("26 The drawer.png"), { 0, 0, 1000, 700 }, 1.5f, [&] (G& g) { wipe (g, { 720, 626, 252, 36 }, panel); put (g, { { 746, 636, "Hard", "", st (377, 0) }, { 794, 636, "Mix", "375-377", st (377, 1), false, -82, 0 }, { 842, 636, "Soft", "", st (377, 2) } }, .70f); say (g, "Set A", 892, 643, 13, band (0), J::centred); say (g, "Set B", 938, 643, 13, W (.6f), J::centred); });
    window (dir, "3 Bands page", juce::File ("/home/claude/work/r26/8 Bands page after.png"), { 0, 0, 1000, 700 }, 1.5f, [&] (G& g)
    {
        wipe (g, { 30, 412, 260, 40 }, page); put (g, { { 62, 423, "Pre", "347-350", c (348) }, { 118, 423, "Post", "351-354", c (352) }, { 178, 423, "Band", "331-334", c (334) }, { 238, 423, "Live", "335-338", c (337) } }, .72f);
        for (int i = 0; i < 3; ++i) { const float x = 320.0f * (float) i; wipe (g, { x + 218, 460, 76, 28 }, page); put (g, { { x + 230, 469, "Mute", i == 2 ? "339-342" : "", c (342, .5) }, { x + 279, 469, "Solo", i == 2 ? "343-346" : "", c (343, .5) } }, .72f); }
    });
    window (dir, "4 Matrix", a.getChildFile ("52 Matrix.png"), { 0, 0, 1000, 700 }, 1.5f, [&] (G& g) { wipe (g, { 200, 490, 60, 34 }, page); put (g, { { 216, 506, "Invert", "", c (323, .06) }, { 276, 506, "Lock", "327-330", c (327, .7) } }, .78f); });
    window (dir, "5 Triad Split", b.getChildFile ("55 Triad Split.png"), { 0, 0, 980, 520 }, 1.5f, [&] (G& g)
    {
        wipe (g, { 26, 330, 460, 90 }, page); say (g, "Play", 30, 344, 19, violet().brighter (.15f), J::centredLeft, true); static const char* const n[] { "All", "1", "2", "3", "None" }; std::vector<Place> p; for (int i = 0; i < 5; ++i) p.push_back ({ 62.0f + 74.0f * (float) i, 392, n[i], i == 2 ? "378-380" : "", st (378, i), i == 0 }); put (g, p, 1.0f);
        wipe (g, { 800, 8, 90, 34 }, page); wipe (g, { 146, 290, 50, 24 }, page); put (g, { { 846, 19, "Link", "381-384", c (382, .2), true, -50, 0 }, { 172, 300, "Band", "331-334", c (334) } }, .72f);
    });
    window (dir, "6 Triad Time", b.getChildFile ("44 Triad Time.png"), { 0, 0, 1300, 687 }, 1.5f, [&] (G& g)
    {
        const R at (1188, 517, 38, 24); wipe (g, at.expanded (1, 4), page); triad::moving::drawTimeAndVolume (g, at, 0.0, hue (0), hue (1), 0.0f); g.setColour (yellow()); g.fillRoundedRectangle (R (34, 14).withCentre ({ at.getCentreX(), at.getY() - 12 }), 4); say (g, "247", at.getCentreX(), at.getY() - 12, 10.0f, juce::Colours::black, J::centred);
        wipe (g, { 545, 512, 44, 34 }, page); wipe (g, { 704, 512, 64, 34 }, page); put (g, { { 567, 523, "Snap", "363-366", c (364), true }, { 712, 523, "2x", "367-370", c (368), false, -8 }, { 754, 523, "1/2", "371-374", c (372, .6), false, 4 } }, .72f);
    });
}
}
