#pragma once
// Mock-ups for v26, part three: the films with the mouse in them.
#include "Mock26b.h"
namespace mock26
{
struct Script   // where the mouse is, and what its clicks do
{
    struct Key { double t; P p; std::function<void()> click; }; std::vector<Key> keys; size_t done = 0;
    P at (double t) { while (done < keys.size() && t >= keys[done].t) { if (keys[done].click) keys[done].click(); ++done; } if (done == 0) return keys.front().p; if (done >= keys.size()) return keys.back().p; const auto &a = keys[done - 1], &b = keys[done]; const double way = juce::jmin (0.75, (b.t - a.t) * 0.8), u = juce::jlimit (0.0, 1.0, (t - (b.t - 0.22 - way)) / way); const float k = ease ((float) u); return a.p + (b.p - a.p) * k; }   // (it rests a little before it clicks)
};
inline void header (G& g, P mouse, int on, std::array<double, 3>& since, double t, std::array<int, 3> set)
{
    g.setColour (stitch::page()); g.fillRect (120, 6, 345, 44); static const char* n[] { "Bands", "LFO", "Matrix" }; const float xs[] { 150, 262, 357 };
    for (int i = 0; i < 3; ++i) { const float w = textWidth (n[i], stitch::body (15.0f, true)); const R area (xs[i] - 18, 8, w + 46, 40); const bool over = area.contains (mouse); if (over && since[(size_t) i] < 0) since[(size_t) i] = t; if (! over) since[(size_t) i] = -1; const C c = i == on ? violet().brighter (0.15f) : W (over ? 0.95f : 0.55f); tabSign (Pen { g, { xs[i], 27 }, 0.74, c, violet().brighter (0.3f), over ? t - since[(size_t) i] : -1.0 }, set[(size_t) i]); say (g, n[i], xs[i] + 21, 27, 15.0f, c); }
}
inline void films (const juce::File& dir, const S& part, const juce::Image& bands, const juce::Image& bandsAfter, const juce::Image& lfo, const juce::Image& matrix)
{
    if (part.contains ("settings"))
    {
        Settings z; z.window = bands; z.tall = true; float in = 0; bool open = false; Script s; z.page = 0; z.chosen = 1; const auto mid = [] (R r) { return r.getCentre(); };
        s.keys = { { 0, { 820, 300 }, {} }, { 1.0, { 963, 27 }, [&] { open = true; } }, { 2.6, mid (z.block (5)), [&] { z.chosen = 5; } }, { 4.2, mid (z.tab (1)), [&] { z.page = 1; } }, { 5.6, { 500, 196 }, [&] { z.rest = 4; } }, { 7.0, mid (z.tab (2)), [&] { z.page = 2; } }, { 8.6, { 720, 210 }, [&] { z.tall = false; } }, { 11.0, { 280, 210 }, [&] { z.tall = true; } }, { 13.0, { 720, 214 }, [&] { z.tall = false; } }, { 15.4, { 895, 97 }, [&] { open = false; } } };
        film (dir, "45-47 Settings", 1000, 700, 16.4, [&] (G& g, double t) { const auto m = s.at (t); z.mouse = m; in = cl (in + (open ? 1 : -1) / 6.0f); g.drawImage (bands, R (0, 0, 1000, 700)); if (in > 0) { g.beginTransparencyLayer (in); z.paint (g, t); g.endTransparencyLayer(); } pointer (g, m); }, 1.6f);
    }
    if (part.contains ("search"))
    {
        Search z; z.window = bands; z.kind = 0; bool open = false, loaded = false; float in = 0; Script s; s.keys = { { 0, { 640, 330 }, {} }, { 1.1, { 495, 538 }, [&] { open = true; } }, { 2.6, { 215, 255 }, {} }, { 3.4, { 660, 470 }, {} }, { 4.2, { 660, 474 }, [&] { z.typed = "d"; } }, { 4.5, { 660, 474 }, [&] { z.typed = "de"; } }, { 4.8, { 660, 474 }, [&] { z.typed = "del"; } }, { 6.0, { 660, 474 }, [&] { z.row = 1; } }, { 6.4, { 660, 474 }, [&] { z.row = 2; } }, { 7.4, { 660, 474 }, [&] { open = false; loaded = true; } }, { 9.4, { 700, 420 }, {} } };
        film (dir, "48 Search", 1000, 700, 9.4, [&] (G& g, double t) { const auto m = s.at (t); z.mouse = m; z.t = t; in = cl (in + (open ? 1 : -1) / 5.0f); z.window = loaded ? bandsAfter : bands; z.in = ease (in); z.paint (g); pointer (g, m); }, 1.6f);
    }
    if (part.contains ("header"))
    {
        const std::array<int, 3> sets[] { { 1, 9, 21 }, { 5, 14, 18 } }; for (int q = 0; q < 2; ++q)
        {
            std::array<double, 3> since { -1, -1, -1 }; int on = 0; Script s; s.keys = { { 0, { 560, 300 }, {} }, { 1.0, { 176, 32 }, {} }, { 2.9, { 280, 32 }, {} }, { 4.0, { 280, 32 }, [&] { on = 1; } }, { 6.0, { 384, 32 }, {} }, { 7.0, { 384, 32 }, [&] { on = 2; } }, { 8.8, { 176, 32 }, [&] { on = 0; } }, { 10.4, { 430, 220 }, {} } };
            film (dir, "57 In the header " + S (q == 0 ? "1 9 21" : "5 14 18"), 1000, 420, 10.4, [&] (G& g, double t) { const auto m = s.at (t); g.drawImage (on == 0 ? bands : on == 1 ? lfo : matrix, R (0, 0, 1000, 700)); header (g, m, on, since, t, sets[q]); pointer (g, m); }, 1.6f);
        }
    }
}
}
