#include "LearnFilm.h"
#include "LearnStage.h"

namespace triad::learnFilm
{
using namespace stage;
void draw (G& g, P topLeft, double t, C lamp, float opacity, const juce::String& name)
{
    G::ScopedSaveState all (g); g.addTransform (juce::AffineTransform::translation (topLeft.x, topLeft.y)); t = std::fmod (juce::jmax (0.0, t), length);
    const float open = ease (t, 0, .5), in = ease (t, 1.15, 1.85) * (1 - ease (t, 3.05, 3.85)), out = (1 - ease (t, length - .45, length - .05)) * opacity, apart = ease (t, 3.95, 5.1), zoom = 1 + 1.2f * in, birth = mix (.55f, 1, open) + .03f * std::sin (open * pi), a = juce::jmin (1.0f, open * 1.5f) * out;
    const double phase = juce::jmax (0.0, t - take) / onePass; const float turned = .16f + .64f * ease (t, 2.05, 2.75), v = t < take - .5 ? turned : mix (turned, .10f + .80f * wave (phase), ease (t, take - .5, take));
    Camera c; c.yaw = mix (-.44f, .44f, ease (t, .2, length - .3)); c.pitch = .15f; c.s = zoom * birth * .97f; c.ps = mix (1, .70f, apart); c.px = mix (150, 108, apart); c.py = mix (138, 94, apart); c.z0 = -34 * apart; c.centre (hotKnob, in);
    Path box; if (in > .001f) box.addRoundedRectangle (-4, -4, 308, 284, 16); else box.addRectangle (-24, -12, 352, 300); g.reduceClipRegion (box);
    slab (g, c, a); plugFace ({ g, c }, v, ease (t, spark - .08, spark + .08), 1 - .4f * ease (t, spark + .1, spark + .5), t, lamp, a); const P spot = c.to (hotKnob); const float r = knobSize * zoom;
    if (apart > 0) { const float la = ease (t, 4.0, 4.6) * out; Camera n (c); n.ox = n.oy = 0; n.ps = mix (.86f, .74f, apart); n.px = mix (140, 184, apart); n.py = mix (150, 176, apart); n.z0 = mix (-30, 74, apart); n.s = birth * .97f; n.set(); g.setColour (juce::Colours::black.withAlpha (.45f * la)); g.fillPath (outline (n.at (-12), win.expanded (3), 14)); slab (g, n, la); lfoFace ({ g, n }, phase, v, lamp, la, name); standing (g, n, 34 * ease (t, 4.95, 5.55), t > take ? phase : -1.0, lamp, la); }
    if (const double since = t - spark; since >= 0 && since <= .8)   // the spark
    {
        const float q = (float) (since / .8), e = 1 - (1 - q) * (1 - q), far = juce::jmin (r * 2.1f, 128.0f); g.setGradientFill ({ lamp.withMultipliedAlpha (.42f * (1 - q) * (1 - q) * opacity), spot.x, spot.y, lamp.withAlpha (0.0f), spot.x + far, spot.y, true }); g.fillEllipse (R (2 * far, 2 * far).withCentre (spot)); g.setColour (lamp.withMultipliedAlpha (.9f * (1 - q) * opacity)); const float big = juce::jmin (r * (1 + 1.3f * e), r + 46 * e); g.drawEllipse (R (2 * big, 2 * big).withCentre (spot), 2.2f * (1 - q) + .4f);
        for (int i = 0; i < 10; ++i) { const float th = (float) i * pi / 5, s0 = juce::jmin (r, 40.0f), at0 = r - s0; const P d (std::sin (th), -std::cos (th)); g.setColour (white (.9f * (1 - q) * opacity)); Path p; p.startNewSubPath (spot + d * (at0 + s0 * (1.45f + .9f * e))); p.lineTo (spot + d * (at0 + s0 * (1.62f + 1.25f * e))); g.strokePath (p, Stroke (1.8f, Stroke::curved, Stroke::rounded)); }
        if (since < .6) { const float k = (float) (since / .6); for (int i = 0; i < 22; ++i) { const float th = tau * (random (i) + (float) i) / 22, d = r * (1.2f + (1.1f + 1.9f * random (i + 40)) * (1 - (1 - k) * (1 - k))), s = (3.4f + 2.4f * random (i + 80)) * (1 - .6f * k); g.setColour ((i % 3 ? lamp.brighter (.3f) : white (1)).withMultipliedAlpha ((1 - k) * opacity)); g.fillEllipse (R (s, s).withCentre (spot + P (std::cos (th), std::sin (th)) * d)); } }
    }
    if (t < 3.4)   // the mouse: to the knob, holds and turns it, and away
    {
        const P aim = spot + P (5, 6), held = spot + P (std::sin (-2.35f + 4.7f * v), -std::cos (-2.35f + 4.7f * v)) * (r * .55f), at = t < 1.15 ? mix (P (262, 262), aim, ease (t, .5, 1.1)) : t < 2.0 ? mix (aim, held, ease (t, 1.6, 2.0)) : t < 2.9 ? held : mix (held, P (292, 270), ease (t, 2.9, 3.4)); Path p; p.startNewSubPath (at); for (auto q : { P (0, 17), P (4.2f, 13.4f), P (6.8f, 19.2f), P (9.7f, 17.9f), P (7.1f, 12.2f), P (12.4f, 11.8f) }) p.lineTo (at + q); p.closeSubPath(); const float m = juce::jmin (1.0f, open * 2) * (1 - ease (t, 3.2, 3.4)) * opacity; g.setColour (white (m)); g.fillPath (p); g.setColour (juce::Colours::black.withAlpha (m)); g.strokePath (p, Stroke (1.1f, Stroke::curved));
        if (t >= 2.0 && t < 2.45) { const float q = (float) ((t - 2.0) / .45); g.setColour (white (.55f * (1 - q) * opacity)); g.drawEllipse (R (10 + 26 * q, 10 + 26 * q).withCentre (at), 1.6f); }
    }
}
}
