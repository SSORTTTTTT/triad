// Reverb: rain on water, only the rings. A light mix sprinkles on a steady beat; turned up it pours, each drop landing at its own moment.
#include "kit.h"
namespace fxi
{
void rain()
{
    // only the water: every hit is a flash and the rings running out from it (no falling lines)
    const d count = 5 + 640 * pow (a, 1.75), gold = 0.61803398875; const int R = 2;            // R rounds a loop
    const d size = mix (1, .36, sm (a * 1.15)), life = mix (.74, .5, a);
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < 646; ++i)
        {
            const d al = cl (count - i); if (al <= 0) break;
            const d ph = i < 8 ? i / 8.0 : fr (i * gold + .031), s = R * p + ph; const int round = (int) floor (s) % R; const d t = fr (s);
            const d q = t / life; if (q >= 1) continue;
            const d hx = fr (hs (i * 3 + 7) + round * .37 + i * .013), hy = fr (hs (i * 5 + 11) + round * .53), hz = pow (hy, .8);
            const d x = -106 + 212 * hx, y = -51 + 104 * hz, dep = .42 + .58 * hz, small = i < 8 ? mix (1, .72, a) : size * (.7 + .6 * hs (i + 3)); const int wh = i % 5 == 0;
            if (pass == 0)
            {
                const int rings = small > .75 ? 3 : small > .42 ? 2 : 1;
                for (int r = 0; r < rings; ++r) { const d g = q - r * .17; if (g > 0) ov (x, y, (1.5 + 30 * pow (g, .8)) * dep * small, (.7 + 12 * pow (g, .8)) * dep * small, al * pow (1 - q, 1.35) * (r == 0 ? .95 : r == 1 ? .6 : .36), mix (1.4, 1, a) * (r ? .85 : 1), wh); }
            }
            else
            {
                const d k = exp (-q * 10); if (k < .05) continue;
                if (small > .7) hal (x, y, 11 * dep, al * k * .6, 1);
                ov (x, y, (1.6 + 1.6 * small) * dep * k + .3, (.8 + .8 * small) * dep * k + .2, al * k, mix (1.8, 1.3, a), 1);
            }
        }
}
}
int rainMock (const juce::String& outDir)
{
    using namespace fxi; using namespace ss::ui; juce::ScopedJuceInitialiser_GUI gui; nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4); col = juce::Colour (0xffb466e0).brighter (0.12f);
    const auto W = juce::Colours::white; const int nf = 160, w = 1080, h = 700; juce::File dir (outDir); dir.createDirectory();
    const char* nm[] { "Light mix: a sprinkle, on a steady beat", "Halfway: proper rain", "All the way up: pouring", "Turning the knob up and back down" }; const d fixed[] { .12, .5, 1 };
    for (int f = 0; f < nf; ++f)
    {
        juce::Image im (juce::Image::RGB, w, h, true); juce::Graphics g (im); G = &g; g.fillAll (juce::Colour (0xff050506));
        for (int i = 0; i < 4; ++i)
        {
            const juce::Rectangle<float> c (14.0f + (i % 2) * 530, 14.0f + (i / 2) * 340, 520, 330); g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (c, 14);
            const d u = (d) f / nf; a = i < 3 ? fixed[i] : sm (.5 - .5 * cos (TAU * u)); p = fr (2 * u);
            { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (c.withHeight (288).toNearestInt()); g.addTransform (juce::AffineTransform::scale (2.36f).translated (c.getCentreX(), c.getY() + 146)); rain(); }
            g.setColour (W.withAlpha (.9f)); g.setFont (body (15.0f, true)); g.drawText (nm[i], c.withTop (c.getBottom() - 38).reduced (16, 0), juce::Justification::centredLeft);
            g.setColour (col.brighter (.3f)); g.drawText ("Mix " + juce::String (juce::roundToInt (a * 100)) + "%", c.withTop (c.getBottom() - 38).reduced (16, 0), juce::Justification::centredRight);
        }
        auto fi = dir.getChildFile ("r_" + juce::String (f).paddedLeft ('0', 4) + ".png"); fi.deleteFile(); juce::FileOutputStream o (fi); juce::PNGImageFormat png; png.writeImageToStream (im, o);
    }
    return 0;
}
