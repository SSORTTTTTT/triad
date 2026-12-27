#pragma once
// Mock-ups for v26, part thirteen (27 December, 00:20): Spectrum and This band for every band, bands 4 to 10 at band 3's place, in the stock colours of each scheme. Drawn by the plug-in's own code.
#include "Mock35.h"
#include "../Source/LookColours.h"
#include "../Source/TriadSigns.h"
namespace mock36
{
using namespace mock35;
inline void make (const juce::File& dir)
{
    const auto keep = triad::ui::bandPalette(); using triad::signs::Sign; int n = 0;
    for (const char* name : { "Triad", "Neon", "Ice", "Ember" })
    {
        triad::ui::bandPalette() = triad::ui::lookPreset (name).bands;
        still (dir, S (++n) + " " + name, 760, 800, [&] (G& g)
        {
            g.fillAll (C (0xff050506)); say (g, name, 30, 48, 30, W (.95f), J::centredLeft, true); const auto sign = [&] (Sign s, const S& word, float x, float y, int b, C c, bool on) { triad::signs::drawSign (g, s, { x, y }, 1.25f, W (.95f), violet(), b, on, -1); say (g, word, x, y + 32, 12.5f, c, J::centred); };
            sign (Sign::fullSpectrum, "Full spectrum", 520, 44, -1, W (.75f), false); sign (Sign::fullSound, "Full sound", 666, 44, -1, W (.75f), false); g.setColour (W (.10f)); g.fillRect (R (30, 100, 700, 1));
            for (int b = 0; b < 10; ++b) { const float x = 30 + 370.0f * (float) (b / 5), y = 156 + 132.0f * (float) (b % 5); const C c = band (b); say (g, "Band " + S (b + 1), x, y + 4, 22, c, J::centredLeft, true); sign (Sign::spectrum, "Spectrum", x + 148, y - 4, b, c.brighter (.15f), true); sign (Sign::thisBand, "This band", x + 258, y - 4, b, c.brighter (.15f), true); }
        }, 1.5f);
    }
    triad::ui::bandPalette() = keep;
}
}
