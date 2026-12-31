#include "MutateMenu.h"
#include "MutateStage.h"
#include "FxArt.h"
#include "Hints.h"
// V19 (30 Dec, 07:23): Triad's MUTATE (Source/MutateMenu.cpp and Tests/StitchMutate.h of its 0.30.0; the film and the menu are mock-up 955), with what Sound Stitch needs of it
namespace ss::mutate
{
using namespace art;
double& clockForTests() { return heldClock(); }
namespace
{
// ---- The film: a way that branches; a red branch brings a new Sound A, a blue one a new Sound B, and with each step the knobs and the modes change ----
constexpr d whole = 16.4, starts[] { 1.0, 4.4, 7.6, 10.7 }, oneStep = 1.25; const C ground (0xff101014); namespace L = ss::mutate::stage; using L::Camera; using Flat = L::Pen; C red() { return soundLight (0); } C blue() { return soundLight (1); } C both() { return stitch::soundColours().c; }
P mixP (P a, P b, float q) { return a + (b - a) * q; }
struct Way
{
    G& g; const Camera& c; float n, a, flash; d t; C lamp; P focus { 0, 0 }; struct Node { int i; P at; float q; float z = 13; }; std::vector<Node> nodes; float hotZ = 14; static R room() { return { 26, 52, 248, 198 }; }
    P flat (P w) const { return room().getCentre() + w - focus; }
    float edge (P w) const { const P f = flat (w); const R r = room(); const auto s = [] (float x) { x = juce::jlimit (0.0f, 1.0f, x / 26.0f); return x * x * (3 - 2 * x); }; return s (f.x - r.getX()) * s (r.getRight() - f.x) * s (f.y - r.getY()) * s (r.getBottom() - f.y); }
    C on (C k, float e) const { return ground.interpolatedWith (k, juce::jlimit (0.0f, 1.0f, e)).withMultipliedAlpha (a * juce::jlimit (0.0f, 1.0f, e * 5)); }
    float grown (int i) const { return smooth (n - (float) (i - 1)); }
    static C paper() { return C (0xffe9e9ee); }
    void curve (std::function<P (float)> f, float q, std::function<C (float)> k, float w, float z = 9, int m = 26) const { if (q < .01f) return; const Camera low = c.at (.5f), up = c.at (z); for (int pass = 0; pass < 2; ++pass) { const Flat pen { g, pass ? up : low }; P x = f (0); for (int i = 1; i <= m; ++i) { const float u = q * (float) i / (float) m; const P y = f (u); const float e = edge ((x + y) * .5f); if (e > .01f) { Path s; s.startNewSubPath (flat (x)); s.lineTo (flat (y)); pen.stroke (s, pass ? on (k (u), e) : on (juce::Colours::black, .75f * e), pass ? w : w * 1.5f); } x = y; } } }
    void way (P x, P y, P z, float q, C k, float w = 5.2f, float up = 9) const { curve ([&] (float u) { return bent (x, y, z, u); }, q, [k] (float) { return k; }, w, up); }
    void dot (P w, float r, C k, float z = 14) const { const float e = edge (w); if (e < .01f || r < .3f) return; Flat { g, c.at (.5f) }.dot (flat (w), 2.5f * r, on (juce::Colours::black, .7f * e)); Flat { g, c.at (z) }.dot (flat (w), 2 * r, on (k, e)); }
    // One out of another: they hang together until they are apart.
    void part (P x, P y, P z, float q, C k, float r, float w = 5.2f) const { if (q < .01f) return; way (x, y, z, q, k, w); const P e = bent (x, y, z, q); const float gone = e.getDistanceFrom (x); if (gone < 2.8f * r) { const Flat pen { g, c.at (14) }; const float ed = edge (x); if (ed > .01f) pen.line (flat (x), flat (e), on (k, ed), 2 * r * (1 - gone / (2.8f * r))); } dot (e, r * (.7f + .3f * q), k); }
    juce::AffineTransform lies (P w, float half, float z) const { const Camera k = c.at (z); const P f = flat (w), x = k.to (f + P (-half, -half)), y = k.to (f + P (half, -half)), v = k.to (f + P (-half, half)); return juce::AffineTransform::fromTargetPoints (P (0, 0), x, P (2 * half, 0), y, P (0, 2 * half), v); }
    // A small card with something on it (its content is drawn in a square of 2 * half).
    void card (P w, float half, C k, float lit_, std::function<void (float alpha)> content, float z = 13) const { const float e = juce::jlimit (0.0f, 1.0f, (edge (w) - .45f) * 1.9f); if (e < .02f || half < 2) return; const R r = R (2 * half, 2 * half).withCentre (flat (w)); { const Flat pen { g, c.at (z < 20 ? .5f : z - 8) }; pen.rect (r.expanded (2.5f), C (0xff000000).withAlpha (.6f * e * a), half * .5f); } const Flat pen { g, c.at (z) }; pen.rect (r, on (C (0xff060608), e), half * .42f); pen.frame (r.reduced (1), half * .40f, on (k, e), 2.1f + 1.4f * lit_ * flash); G::ScopedSaveState s (g); g.addTransform (lies (w, half, z)); content (e * a); }
};

float sideOf (int i) { return (i & 1) != 0 ? 1.0f : -1.0f; }   // the first branch that is seen beside the sounds is a red one
constexpr float seam = .30f;
P branches (Way& w)   // as in Triad: one long way, Sound A's branches to one side, Sound B's to the other
{
    const int now = (int) std::floor (w.n + 1e-4f); const float fr = w.n - (float) now, puff = 1 + .28f * w.flash; const C white_ = Way::paper(); P newest; const P D (50, -36), across (.584f, .811f); w.focus = mixP (D * (float) now + D * .15f, D * (float) (now + 1) + D * .15f, fr); const auto main_ = [&] (float s) { return D * s; }; w.curve ([&] (float u) { return main_ (w.n - 4 + 4.75f * u); }, 1, [&] (float) { return white_; }, 5.6f, 9, 44); w.dot (main_ (w.n + .75f), 9, white_);
    for (int i = now - 4; i <= now + 1; ++i) { const float s = sideOf (i); const C k = s < 0 ? red() : blue(); const P b0 = D * ((float) i - .55f), e = b0 + D * .42f + across * (s * 52), e2 = e + D * .62f + across * (s * 6); w.way (b0, b0 + D * .52f, e, w.grown (i), k); if (w.grown (i) > .01f) { const P z = bent (b0, b0 + D * .52f, e, w.grown (i)); w.dot (z, 8.6f * (i == now + 1 || i == now ? puff : 1.0f), k); if (i <= now) newest = z; } w.part (e, e + D * .30f + across * (s * 14), e2, w.grown (i + 1), both(), 7.4f); if (i == now + 1 && fr > .5f) newest = e; } return newest;
}
float bodyOf (int k, float u) { const float x = (u - seam) / (1 - seam); switch (k) { case 1: return std::sin (tau * 5.0f * x) * .92f * std::exp (-1.0f * x); case 2: return std::tanh (1.9f * std::sin (tau * 6.0f * x)) * .74f * std::exp (-1.6f * x); default: return std::sin (tau * 7.0f * x) * .84f * std::exp (-1.45f * x); } }
// Three kicks one can tell apart at a glance: a long one that dives, a short dry one, a fat one that is driven.
float kickOf (int k, float u) { const float x = u / seam; switch (k) { case 1: return std::sin (tau * (4.6f * x - 1.9f * x * x)) * 1.04f * std::exp (-3.6f * x); case 2: return std::tanh (3.2f * std::sin (tau * (6.4f * x - 2.4f * x * x))) * .84f * (1 - .28f * x) * (x > .94f ? (1 - x) / .06f : 1.0f); default: return std::sin (tau * (8.6f * x - 4.6f * x * x)) * .98f * std::exp (-1.1f * x); } }
// What it shows is what the menu says: a sound that stays does not move; in Blend the two lie over each other.
struct Shows { bool a = true, b = true, blended = false; };
void film (G& g, P topLeft, d t, C lamp, float scale, const Shows& shows)
{
    G::ScopedSaveState all_ (g); g.addTransform (juce::AffineTransform::scale (scale).translated (topLeft.x, topLeft.y)); t = std::fmod (t, whole); const auto away = [&] (d a, d b) { return eased (t, a, b); }; const auto mix = [] (float a, float b, float q) { return a + (b - a) * q; };
    const float apart = away (2.7, 3.9) * (1 - away (15.2, 16.3)), inB = away (3.1, 4.2) * (1 - away (15.0, 15.9)), inC = away (5.5, 6.6) * (1 - away (15.1, 16.0)), yaw = -.42f * (float) std::cos (2 * juce::MathConstants<d>::pi * t / whole), k0 = away (6.8, 7.6), k1 = away (starts[2] + 1.4, starts[2] + 2.1), k2 = away (starts[3] + 1.4, starts[3] + 2.2);
    float n = 0, flash = 0; for (d s : starts) { n += eased (t, s, s + oneStep); if (const d q = t - s - .80; q > 0) flash = juce::jmax (flash, (float) std::exp (-q * 2.6)); }
    const auto camera = [&] (float px, float py, float ps, float z) { Camera c; c.yaw = yaw; c.pitch = .15f; c.s = .97f; c.ps = ps; c.px = px; c.py = py; c.z0 = z; c.set(); return c; };
    const Camera A = camera (mix (150, 90, apart), mix (138, 74, apart), mix (1, .60f, apart), -30 * apart), B = camera (mix (340, 224, inB), mix (104, 116, inB), .54f, mix (150, 40, inB)), D = camera (mix (90, 100, inC), mix (340, 212, inC), .52f, mix (150, 66, inC)); g.reduceClipRegion (-30, -14, 366, 338);
    L::slab (g, A, 1); { const Flat p { g, A }; L::window (p, 1); p.rect (Way::room().expanded (0, 2), ground, 8); } Way w { g, A, n, 1, flash, t, lamp }; const P hot = branches (w);
    const P spot = A.at (w.hotZ).to (w.flat (hot)); { const float e = w.edge (hot); if (flash > .02f && e > .1f) { const float q = 1 - flash, r = (16 + 46 * q) * (1 - .4f * apart); g.setGradientFill (juce::ColourGradient (lamp.withAlpha (.36f * flash * e), spot, lamp.withAlpha (0.0f), spot.translated (r * 1.5f, 0), true)); g.fillEllipse (R (3 * r, 3 * r).withCentre (spot)); g.setColour (lamp.withAlpha (.8f * flash * e)); g.drawEllipse (R (2 * r, 2 * r).withCentre (spot), 2.0f * flash + .3f); } }
    const auto shadow = [&] (const Camera& c, float a) { g.setColour (juce::Colours::black.withAlpha (.45f * a)); g.fillPath (L::outline (c.at (-12), L::win.expanded (3), 14)); }; const auto lit = [&] (d at, float speed) { return t > at ? (float) std::exp (-(t - at) * speed) : 0.0f; };
    const bool blended = shows.blended;
    if (inB > .01f)   // the two sounds: the hit is red, the body blue, the seam is sewn
    {
        const float a = juce::jmin (1.0f, inB * 1.4f), sew = juce::jmax (lit (starts[1] + 1.3, 1.5f), juce::jmax (lit (starts[2] + 1.3, 1.5f), lit (starts[3] + 1.3, 1.5f))); shadow (B, a); L::slab (g, B, a); const Flat p { g, B }; L::window (p, a); const R r = L::lfoScreen, in = r.reduced (9, 11); p.rect (r, W (.055f * a), 7); for (int i = 1; i < 8; ++i) p.rect ({ in.getX() + in.getWidth() * (float) i / 8 - .5f, r.getY() + 4, 1, r.getHeight() - 8 }, W (.05f * a)); p.rect ({ in.getX(), in.getCentreY() - .5f, in.getWidth(), 1 }, W (.12f * a));
        // Which hit and which body: 953 swaps them, one after the other.
        const float sa = shows.a ? away (5.45, 6.15) + away (11.75, 12.45) : 0.0f, sb = shows.b ? away (8.65, 9.35) + (shows.a ? 0.0f : away (5.45, 6.15) + away (11.75, 12.45)) : 0.0f; const float h = 20 * away (4.0, 4.7) * (1 - away (14.8, 15.3)); const Camera top = B.at (h); const d phase = juce::jmax (0.0, t - 3.4) / 3.2; const float at_ = (float) (phase - std::floor (phase));
        const auto heard = [&] (int side, int which, float u) { if (! blended) return side ? bodyOf (which, u) : kickOf (which, u); const auto s = [] (float x) { x = juce::jlimit (0.0f, 1.0f, x); return x * x * (3 - 2 * x); }; return side ? bodyOf (which, seam + (1 - seam) * u) * (.30f + .70f * s (u / .55f)) : kickOf (which, u * .42f) * (1 - s ((u - .22f) / .50f)); };
        const auto part = [&] (int side, int which, float shift, float al)   // one of the two: shift: how far above or under its place
        {
            if (al < .01f) return; constexpr int m = 130; const float u0 = side ? (blended ? 0.0f : seam) : 0.0f, u1 = side ? 1.0f : blended ? .72f : seam; const C k = side ? blue() : red(); std::vector<P> low, up, flat_; for (int i = 0; i <= m; ++i) { const float u = u0 + (u1 - u0) * (float) i / m; const P q (in.getX() + in.getWidth() * u, in.getCentreY() + shift - in.getHeight() * .48f * heard (side, which, u)); flat_.push_back (q); low.push_back (B.to (q)); up.push_back (top.to (q)); }
            { Path f; f.startNewSubPath (flat_.front().x, in.getCentreY() + shift); for (const P& q : flat_) f.lineTo (q); f.lineTo (flat_.back().x, in.getCentreY() + shift); f.closeSubPath(); p.fill (f, k.withMultipliedAlpha (.24f * a * al)); }
            if (h > .4f) for (int j = 0; j < m; ++j) { const int i = yaw > 0 ? m - 1 - j : j; Path s; s.startNewSubPath (low[(size_t) i]); s.lineTo (low[(size_t) i + 1]); s.lineTo (up[(size_t) i + 1]); s.lineTo (up[(size_t) i]); s.closeSubPath(); g.setColour (k.interpolatedWith (juce::Colours::black, .46f + .26f * juce::jlimit (-1.0f, 1.0f, (flat_[(size_t) i + 1].y - flat_[(size_t) i].y) * .16f)).withMultipliedAlpha (.86f * a * al)); g.fillPath (s); g.strokePath (s, St (.5f)); }
            Path e; e.startNewSubPath (up[0]); for (const P& q : up) e.lineTo (q); g.setColour (k.brighter (.30f).withMultipliedAlpha (a * al)); g.strokePath (e, St (2.0f, St::curved, St::rounded));
        };
        const auto two = [&] (int side, float s) { const int was = (int) std::floor (s + 1e-4f); const float q = s - (float) was; part (side, was % 3, -58 * q, 1 - juce::jmin (1.0f, 1.5f * q)); if (q > .001f) part (side, (was + 1) % 3, 58 * (1 - q), juce::jmax (0.0f, 1.5f * q - .5f)); }; if (yaw > 0) { two (1, sb); two (0, sa); } else { two (0, sa); two (1, sb); }
        // the seam: a thread that goes over it (in Blend there is none)
        if (! blended) { const float x = in.getX() + in.getWidth() * seam; const Camera z = B.at (h + 2); const Flat up { g, z }; const C k = both().interpolatedWith (juce::Colours::white, .15f + .55f * sew).withMultipliedAlpha (a); up.line ({ x, r.getY() + 5 }, { x, r.getBottom() - 5 }, k.withMultipliedAlpha (.45f), 1.5f); for (int i = 0; i < 6; ++i) { const float y = r.getY() + 15 + (r.getHeight() - 30) * (float) i / 5, s = 5.4f + 1.4f * sew; up.line ({ x - s, y - s * .72f }, { x + s, y + s * .72f }, k, 2.4f); up.line ({ x - s, y + s * .72f }, { x + s, y - s * .72f }, k, 2.4f); } }
        { const float u = at_; const int side = u < seam ? 0 : 1; const float y = in.getCentreY() - in.getHeight() * .48f * heard (side, side ? (int) std::floor (sb + .5f) % 3 : (int) std::floor (sa + .5f) % 3, u); const P z = top.to ({ in.getX() + in.getWidth() * u, y }); g.setColour ((side ? blue() : red()).withMultipliedAlpha (.35f * a)); g.fillEllipse (R (14, 14).withCentre (z)); g.setColour (W (a)); g.fillEllipse (R (7, 7).withCentre (z)); }
        p.text ("Sound A", { 36, 217 }, 16, red().brighter (.2f).withMultipliedAlpha (a)); p.text ("Sound B", { 264, 217 }, 16, blue().withMultipliedAlpha (a), true);
    }
    if (inC > .01f)   // the effects of both: first their knobs, then their modes
    {
        const float a = juce::jmin (1.0f, inC * 1.4f), wob = .035f * (float) std::sin (t * 2.6); shadow (D, a); L::slab (g, D, a); const Flat p { g, D }; L::window (p, a);
        const auto picture = [&] (P m, float half, const S& type, C k) { const P x = D.to (m + P (-half, -half)), y = D.to (m + P (half, -half)), z = D.to (m + P (-half, half)); G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::fromTargetPoints (P (0, 0), x, P (50, 0), y, P (0, 50), z)); ss::ui::fxart::drawIcon (g, R (0, 0, 50, 50), type, k.withMultipliedAlpha (a)); };
        const auto to_ = [&] (float w0, float x, float y, float z) { return w0 + (x - w0) * k0 + (y - x) * k1 + (z - y) * k2; }; const float knobs[2][4] { { to_ (.22f, .78f, .52f, .90f) + wob, to_ (.66f, .30f, .82f, .46f), to_ (.45f, .82f, .25f, .60f) - wob, to_ (.18f, .55f, .72f, .30f) }, { to_ (.30f, .74f, .46f, .20f) - wob, to_ (.62f, .22f, .86f, .50f), to_ (.80f, .50f, .28f, .68f) + wob, to_ (.35f, .68f, .52f, .84f) } };
        const float hits = juce::jmax (lit (7.0, 1.7f), juce::jmax (lit (starts[2] + 1.45, 2.0f), lit (starts[3] + 1.45, 2.0f))); const char* const names[] { "Distortion", "Reverb" }; const char* const modes[2][3] { { "Tube", "Hard Clip", "Rectify" }, { "Room", "Hall", "Plate" } };
        for (int e = 0; e < 2; ++e)
        {
            const C own = e ? blue() : red().brighter (.15f); const R r (28 + 126.0f * (float) e, 54, 118, 194); p.rect (r, W ((.05f + .06f * hits) * a), 9); p.frame (r.reduced (.6f), 9, W (.13f * a).interpolatedWith (own.withMultipliedAlpha (a), .85f * hits), 1.2f + .8f * hits); const P m (r.getCentreX(), r.getY() + 40); picture (m, 25, names[e], W (.95f).interpolatedWith (own, .9f * hits));
            const auto say_ = [&] (const S& s, float size, float y, C k) { p.text (s, { m.x - juce::GlyphArrangement::getStringWidth (stitch::body (size, true), s) * .5f, r.getY() + y }, size, k); }; say_ (names[e], 14.5f, 77, W (.88f * a)); const float dip = 1 - .8f * juce::jmax (4 * k1 * (1 - k1), 4 * k2 * (1 - k2)), modeLit = juce::jmax (lit (starts[2] + 1.75, 1.3f), lit (starts[3] + 1.8, 1.3f)); say_ (modes[e][k2 > .5f ? 2 : k1 > .5f ? 1 : 0], 12.0f, 93, W (.52f * a).interpolatedWith (own.withMultipliedAlpha (a), modeLit).withMultipliedAlpha (dip));
            for (int k = 0; k < 4; ++k) L::knob (p, { m.x + (k % 2 ? 27.0f : -27.0f), r.getY() + (k < 2 ? 123.0f : 166.0f) }, 17, juce::jlimit (0.0f, 1.0f, knobs[e][k]), juce::jmin (1.0f, .35f + hits), own, a);
        }
    }
    const auto fly = [&] (P from, P to2, d s, d lasts, float a, C k) { const d q = (t - s) / lasts; if (q <= 0 || q >= 1.12 || a < .1f) return; for (int i = 11; i >= 0; --i) { const float u = juce::jlimit (0.0f, 1.0f, (float) (q - i * .022)), e = u * u * (3 - 2 * u); const P z = bent (from, { (from.x + to2.x) * .5f, juce::jmin (from.y, to2.y) - 34 }, to2, e); const float r = 5.0f * (1 - .07f * (float) i), al = a * (i == 0 ? 1.0f : .30f * (1 - (float) i / 12)) * (float) juce::jlimit (0.0, 1.0, (1.12 - q) * 6); if (i == 0) { g.setGradientFill (juce::ColourGradient (k.withAlpha (.5f * al), z, k.withAlpha (0.0f), z.translated (15, 0), true)); g.fillEllipse (R (30, 30).withCentre (z)); } g.setColour ((i == 0 ? juce::Colours::white : k).withAlpha (al)); g.fillEllipse (R (2 * r, 2 * r).withCentre (z)); } };
    for (int i = 2; i < 4; ++i) for (int e = 0; e < 2; ++e) fly (spot, D.at (4).to ({ 87 + 126.0f * (float) e, 150 }), starts[i] + .90 + .05 * e, .60, inC, e ? blue() : red()); if (shows.a || shows.b) for (int i = 1; i < 4; ++i) { const bool toB = ! shows.a || (i == 2 && shows.b); if (i == 2 && ! shows.b) continue; fly (spot, B.at (20).to ({ toB ? 180.0f : 66.0f, 110 }), starts[i] + .65, .50, inB, toB ? blue() : red()); }
}
void say (G& g, const S& words_, R r, float size, C k, bool strong = false) { juce::AttributedString a; a.setLineSpacing (2.0f); a.setJustification (juce::Justification::topLeft); a.append (words_, stitch::body (size, strong), k); juce::TextLayout l; l.createLayout (a, r.getWidth()); l.draw (g, r); }
void sign (G& g, P c, int k, C ink_, float on, double t)
{
    const St st (1.7f, St::curved, St::rounded); g.setColour (ink_); const float m = on * (float) t;
    if (k == 0) { const float th = -.9f + 1.5f * on * (float) std::sin (t * 1.7); Path a; a.addCentredArc (c.x, c.y + .6f, 8.2f, 8.2f, 0, -2.35f, 2.35f, true); g.setColour (ink_.withMultipliedAlpha (.45f)); g.strokePath (a, st); Path b; b.addCentredArc (c.x, c.y + .6f, 8.2f, 8.2f, 0, -2.35f, th, true); b.startNewSubPath (c + P (std::sin (th), -std::cos (th)) * 1.0f + P (0, .6f)); b.lineTo (c + P (std::sin (th), -std::cos (th)) * 5.2f + P (0, .6f)); g.setColour (ink_); g.strokePath (b, st); }
    if (k == 1) { Path w; const float q = .5f + .5f * std::sin (m * 1.3f) * on; for (int i = 0; i <= 50; ++i) { const float u = (float) i / 50, x = u * 2 + m * .30f, fr = x - std::floor (x), sine = std::sin (tau * x), saw = 1 - 2 * std::abs (2 * fr - 1); const P z (c.x - 11 + 22 * u, c.y - 6.4f * (sine + (saw - sine) * q * on)); if (i) w.lineTo (z); else w.startNewSubPath (z); } g.strokePath (w, st); }
    if (k == 2) { const float q = .5f + .5f * std::sin (m * 1.6f); g.setColour (ink_.withMultipliedAlpha (.45f)); g.drawRoundedRectangle (R (20, 17).withCentre (c), 3.6f, 1.4f); Path w; for (int i = 0; i <= 40; ++i) { const float u = -1 + (float) i / 20, soft_ = std::tanh (1.6f * u) / std::tanh (1.6f), hard = juce::jlimit (-1.0f, 1.0f, u * 3.2f); const P z (c.x + 7.0f * u, c.y - 5.2f * (soft_ + (hard - soft_) * (on > 0 ? q : 0))); if (i) w.lineTo (z); else w.startNewSubPath (z); } g.setColour (ink_); g.strokePath (w, st); }
    if (k == 3) { const float up = on * (.5f + .5f * (float) std::sin (t * 2.2)); g.setColour (ink_.withMultipliedAlpha (.45f)); g.drawRoundedRectangle (R (15, 15).withCentre (c + P (-3.0f, 1.8f)), 3.4f, 1.4f); const R r = R (15, 15).withCentre (c + P (3.0f, -1.8f - 1.2f * up)); g.setColour (juce::Colours::black); g.fillRoundedRectangle (r.expanded (1.6f), 4.6f); g.setColour (ink_); g.drawRoundedRectangle (r, 3.4f, 1.6f); g.fillRect (R (6.6f, 1.6f).withCentre (r.getCentre())); g.fillRect (R (1.6f, 6.6f).withCentre (r.getCentre())); }
}

void backSign (G& g, P a, C k) { Path w; w.startNewSubPath (a + P (5, -5)); w.lineTo (a); w.lineTo (a + P (5, 5)); w.startNewSubPath (a); w.lineTo (a + P (11, 0)); g.setColour (k); g.strokePath (w, St (1.6f, St::curved, St::rounded)); }
}
// ---- The icon ------------------------------------------------------------------------------------------------------------------------
Icon::Icon()
{
    setSize (wide, high); setPaintingIsUnclipped (true); addAndMakeVisible (arrow); addAndMakeVisible (click); arrow.setBounds (0, 4, 25, 32); click.setBounds (25, 4, 33, 32); for (auto* b : { &click, &arrow }) { b->setMouseCursor (juce::MouseCursor::PointingHandCursor); b->setWantsKeyboardFocus (false); }
    click.setTitle ("Mutate preset"); arrow.setTitle ("Mutate options"); ss::ui::setHint (click, "Mutate this preset"); ss::ui::setHint (arrow, "How far it may go"); click.onClick = [this] { if (onMutate) onMutate(); }; click.right = arrow.right = [this] { if (onMenu) onMenu(); }; arrow.onClick = [this] { if (onMenu) onMenu(); };
}
void Icon::hit() { struck = now = seconds(); repaint(); }
void Icon::step()
{
    const double t = seconds(), dt = juce::jlimit (0.0, .1, t - last); last = t; const bool on = isShowing() && (click.isOver() || arrow.isOver()); if (on && ! inside) came = t; if (! on && inside) went = t; inside = on; const float a = on || isOpen ? 1.0f : 0.0f, b = isOpen || (on && arrow.isOver()) ? 1.0f : 0.0f, c = isOpen ? 1.0f : 0.0f; const bool still = there (over, a) && there (onArrow, b) && there (turned, c) && ! on && t - went > .6 && t - struck > 2.4; go (over, a, .32f, dt); go (onArrow, b, .32f, dt); go (turned, c, .30f, dt); if (still) return; now = t; repaint();
}
void Icon::paint (G& g)
{
    const P me = centre(); const C lamp = lampNow(); const bool was = now - struck < 2.3; const float on = juce::jmax (eased (now, came, came + .3) * (inside ? 1.0f : 1 - eased (now, went, went + .4)), was ? 1 - eased (now, struck + 1.6, struck + 2.2) : 0.0f);
    if (over > .02f)   // there is more behind it
    {
        const R full (me.x - 39, me.y - 16, 58, 32), r = full.withLeft (full.getRight() - 32 - (full.getWidth() - 32) * over).reduced (.6f); g.setColour (lamp.withAlpha (.10f * over)); g.fillRoundedRectangle (r, 8); g.setColour (W (.20f).interpolatedWith (lamp, .75f).withMultipliedAlpha (over)); g.drawRoundedRectangle (r, 8, 1.2f);
        if (onArrow > .02f) { G::ScopedSaveState s (g); g.reduceClipRegion (R (r.getX(), r.getY(), me.x - 15 - r.getX(), r.getHeight()).toNearestInt()); g.setColour (lamp.withAlpha (.20f * onArrow)); g.fillRoundedRectangle (r, 8); } g.setColour (W (.18f * over)); g.fillRect (R (me.x - 15.5f, me.y - 9, 1, 18));
        const float bob = 1.3f * (float) std::sin (now * 4.2) * (1 - onArrow), s = 4.6f + .6f * onArrow; const P c = me + P (-27, bob * .7f); G::ScopedSaveState q (g); g.addTransform (juce::AffineTransform::rotation (pi * turned, c.x, c.y)); Path w; w.startNewSubPath (c + P (-s, -s * .5f)); w.lineTo (c + P (0, s * .5f)); w.lineTo (c + P (s, -s * .5f)); g.setColour (W (.60f).interpolatedWith (lamp, onArrow).withMultipliedAlpha (over)); g.strokePath (w, St (1.9f, St::curved, St::rounded));
    }
    G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::scale (.92f).translated (me.x, me.y)); helixIcon ({ g, was ? juce::jmin (art::second - .01, art::first + (now - struck)) : wakes + juce::jmin (.55, juce::jmax (0.0, now - came)), W (.95f), lamp, on });
}
// ---- The note under it ---------------------------------------------------------------------------------------------------------------
Note::Note() { setPaintingIsUnclipped (true); setAccessible (false); setVisible (false); }
int Note::wide() const { const auto w = [] (const juce::Font& f, const S& t) { return juce::GlyphArrangement::getStringWidth (f, t); }; return juce::jlimit (250, 430, juce::roundToInt (juce::jmax (w (stitch::light (18.0f), name) + 36, w (stitch::body (12.5f, true), line) + 36, w (stitch::body (13.0f, true), "Back to " + original) + 54))); }
void Note::show (const S& n, const S& l, const S& o) { name = n; line = l; original = o; rest = 3.2; leaving = false; last = seconds(); setVisible (true); repaint(); }
bool Note::hitTest (int x, int y) { return in > .4f && getLocalBounds().reduced (pad).contains (x, y); }
void Note::step()
{
    if (! isVisible()) return; const double t = seconds(), dt = juce::jlimit (0.0, .1, t - last); last = t; if (inside) rest = juce::jmax (rest, 1.4); else rest -= dt; if (rest <= 0) leaving = true; in = juce::jlimit (0.0f, 1.0f, in + (float) dt * (leaving ? -3.2f : 5.0f)); const float was = back; go (back, onBackNow ? 1.0f : 0.0f, .3f, dt); if (leaving && in <= 0) { setVisible (false); inside = onBackNow = false; return; } if (in < 1 || leaving || ! there (was, back)) repaint();
}
void Note::mouseMove (const juce::MouseEvent& e) { inside = true; onBackNow = original.isNotEmpty() && backArea().contains (e.position); setMouseCursor (onBackNow ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void Note::mouseExit (const juce::MouseEvent&) { inside = onBackNow = false; }
void Note::mouseUp (const juce::MouseEvent& e) { if (original.isNotEmpty() && backArea().contains (e.position) && onBack) onBack(); }
void Note::paint (G& g)
{
    const float a = in * in * (3 - 2 * in); if (a < .01f) return; const R note = getLocalBounds().toFloat().reduced ((float) pad); const C lamp = lampNow(); G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (0, -8 * (1 - a))); g.beginTransparencyLayer (a);
    juce::DropShadow (juce::Colours::black.withAlpha (.8f), 22, { 0, 5 }).drawForRectangle (g, note.toNearestInt()); g.setColour (juce::Colours::black); g.fillRoundedRectangle (note, 12); g.setColour (W (.15f)); g.drawRoundedRectangle (note.reduced (.5f), 12, 1); g.setFont (stitch::light (18.0f)); g.setColour (lamp); g.drawText (name, note.reduced (16, 0).withTrimmedTop (10).withHeight (22), juce::Justification::centredLeft, true); g.setFont (stitch::body (12.5f, true)); g.setColour (W (.60f)); g.drawText (line, note.reduced (16, 0).withTrimmedTop (34).withHeight (16), juce::Justification::centredLeft, true);
    if (original.isNotEmpty()) { const C k = W (.92f).interpolatedWith (lamp, back); backSign (g, { note.getX() + 17, note.getY() + 64 }, k); g.setFont (stitch::body (13.0f, true)); g.drawText ("Back to " + original, note.withTrimmedLeft (34).withTrimmedRight (12).withTrimmedTop (55).withHeight (18), juce::Justification::centredLeft, true); } g.endTransparencyLayer();
}
// ---- The lights ----------------------------------------------------------------------------------------------------------------------
void Lights::start (Scene s, int l, std::function<juce::Image (R)> read_)
{
    scene = std::move (s); light = scene.goals.empty() ? (int) noLight : l; repaint(); if (light == noLight) return; plan (scene, light); letters = std::move (read_); read = false; began = seconds(); now = 0; ends = juce::jmin (6.0, lasts (scene, light));
    R r; for (const auto& b : scene.bands) r = r.isEmpty() ? b.r.getUnion (b.floor) : r.getUnion (b.r).getUnion (b.floor); for (const auto& q : scene.goals) r = r.isEmpty() ? q.r : r.getUnion (q.r); strips = r.expanded (30, 24).getSmallestIntegerContainer().getIntersection (getLocalBounds()); way = r.getUnion (R (90, 60).withCentre (scene.me)).expanded (70, 20).getSmallestIntegerContainer().getIntersection (getLocalBounds());
}
void Lights::step()
{
    if (light == noLight) return; if (const double t = seconds() - began; now > 0 && t - now < 1.0 / 75) return; else now = t;   // (sixty pictures a second, also on a faster screen)
    if (now > ends) { light = noLight; repaint(); return; }
    if (! read && now > .22) { read = true; if (letters) for (auto& q : scene.goals) q.text = letters (q.r); }   // (by now the rows say what is in them)
    repaint (now < last (scene) + .8 ? way : strips);
}
void Lights::paint (G& g) { if (light != noLight) draw (g, scene, light, now); }
// ---- The menu ------------------------------------------------------------------------------------------------------------------------
namespace
{
constexpr float leftW = (float) Menu::left; constexpr double wholeFilm = whole; int top (int i) { return 102 + 62 * i; } const char* const partNames[] { "Knobs", "Modes", "Sounds" }; constexpr int partSigns[] { 0, 2, 1 }; C inkOf (int i) { return i == 0 ? red() : i == 1 ? blue() : both(); }
}
Menu::Menu (Doors d_) : doors (std::move (d_))
{
    setPaintingIsUnclipped (true); setTitle ("Mutate preset"); setWantsKeyboardFocus (true); setVisible (false); setSize (wide + 2 * side, high + 2 * above); int i = 0;
    for (auto* x : { &amount, &harsh })
    {
        x->setRange (0, 100, 0); x->showText = false; x->defaultValue = i == 0 ? 35 : 25; x->setTitle (x->getName()); addAndMakeVisible (*x); ss::ui::onMenu (*x); ++i;
        x->onValueChange = [this] { choice.amount = (float) amount.getValue() * .01f; choice.harsh = (float) harsh.getValue() * .01f; if (! juce::Component::isMouseButtonDownAnywhere()) keep(); repaint(); }; x->onDragEnd = [this] { keep(); };
    }
    resized(); addMouseListener (this, true);
}
Menu::~Menu() { removeMouseListener (this); if (auto* p = getParentComponent()) p->removeMouseListener (&beside); }
void Menu::resized() { amount.setBounds (side - 14, above + top (0) + 13, left - 10 + 14, 24); harsh.setBounds (side - 14, above + top (1) + 13, left - 10 + 14, 24); }
void Menu::open (const mutation::Choice& c)
{
    choice = c; amount.setValue (100.0 * c.amount, juce::dontSendNotification); harsh.setValue (100.0 * c.harsh, juce::dontSendNotification); amount.firstLook(); harsh.firstLook(); amount.colour = harsh.colour = both(); original = doors.original ? doors.original() : S(); isMutated = original.isNotEmpty() ? 1.0f : 0.0f; lit = { c.knobs ? 1.0f : 0.0f, c.modes ? 1.0f : 0.0f, c.sounds ? 1.0f : 0.0f }; for (int i = 0; i < 3; ++i) onLit[(size_t) i] = c.on[(size_t) i] ? 1.0f : 0.0f; for (int i = 0; i < 2; ++i) bringLit[(size_t) i] = c.bring[(size_t) i] ? 1.0f : 0.0f; ownLit = c.own ? 1.0f : 0.0f; soundsLit = c.sounds ? 1.0f : 0.0f;
    began = -1; now = 0; hits.clear(); lastHit = backAt = -99; saved = where = {}; caption = says = {}; level[0] = level[1] = {}; lineNow = line(); lineWas = {}; closing = false; amount.setAlpha (smooth (shown)); harsh.setAlpha (smooth (shown)); setVisible (true); toFront (true); if (auto* p = getParentComponent()) { p->removeMouseListener (&beside); p->addMouseListener (&beside, true); } repaint();
}
void Menu::close() { if (! isOpen()) return; keep(); closing = true; if (auto* p = getParentComponent()) p->removeMouseListener (&beside); if (onClose) onClose(); }
void Menu::Beside::mouseDown (const juce::MouseEvent& e) { if (! m.isOpen() || e.eventComponent == &m || m.isParentOf (e.eventComponent) || (m.icon != nullptr && (e.eventComponent == m.icon || m.icon->isParentOf (e.eventComponent)))) return; if (! m.hitTest (juce::roundToInt (e.getEventRelativeTo (&m).position.x), juce::roundToInt (e.getEventRelativeTo (&m).position.y))) m.close(); }
bool Menu::hitTest (int x, int y) { return R (side - 17.0f, above - 8.0f, wide + 34.0f, high + 16.0f).contains ((float) x, (float) y); }
bool Menu::keyPressed (const juce::KeyPress& k) { if (k != juce::KeyPress::escapeKey) return false; close(); return true; }
void Menu::keep() { if (doors.keep) doors.keep (choice); }
void Menu::mutated (const S& n, const S& w) { saved = n; where = w; if (doors.original) original = doors.original(); if (now - lastHit < .05) return; hits.push_back (now); lastHit = now; }
S Menu::line() const
{
    const bool a = brings (0), b = brings (1), blend = doors.blended && doors.blended(), own[] { choice.brings (0) && ! a, choice.brings (1) && ! b }; if (own[0] && own[1]) return "Both sounds are your own files. They stay."; if (! a && ! b) return own[0] || own[1] ? "Your own file stays." : "Your sounds stay."; if (a && b) return blend ? "Two new sounds from the set, blended together." : "Two new sounds from the set, stitched together.";
    if (own[0] || own[1]) return a ? "Only a new sound in Sound A. Sound B is your own file, it stays." : "Only a new sound in Sound B. Sound A is your own file, it stays.";
    return a ? "Only a new sound in Sound A. Sound B stays." : "Only a new sound in Sound B. Sound A stays.";
}
R Menu::spot (const S& id) const
{
    const float i = (float) id.getTrailingIntValue(); if (id.startsWith ("chip:")) return { 83 * i, 228, 78, 50 }; if (id.startsWith ("on:")) return { 83 * i, 308, 78, 25 }; if (id.startsWith ("bring:")) return { 83 * i, 368, 78, 25 }; if (id == "own") return { 0, 434, leftW - 14, 26 };
    if (id == "picture") return { 280, 26, 340, 380 }; if (id == "corner") return { 524, 416, 102, 70 }; if (id == "back") return { 296, 474, 222, 22 }; return {};
}
S Menu::over (P p) const
{
    for (int i = 0; i < 3; ++i) { if (spot ("chip:" + S (i)).contains (p)) return "chip:" + S (i); if (spot ("on:" + S (i)).expanded (2, 4).contains (p)) return "on:" + S (i); if (i < 2 && choice.sounds && spot ("bring:" + S (i)).expanded (2, 4).contains (p)) return "bring:" + S (i); }
    if (original.isNotEmpty() && spot ("back").contains (p)) return "back"; for (const char* id : { "own", "corner", "picture" }) if (spot (id).contains (p)) return id; return {};
}
bool Menu::press (const S& id)
{
    const auto i = (size_t) juce::jmax (0, id.getTrailingIntValue()); if (id.startsWith ("chip:")) { bool* const c[] { &choice.knobs, &choice.modes, &choice.sounds }; *c[i] = ! *c[i]; if (i == 2 && choice.sounds && ! choice.bring[0] && ! choice.bring[1]) choice.bring = { true, true }; keep(); }
    else if (id.startsWith ("on:")) { choice.on[i] = ! choice.on[i]; keep(); } else if (id.startsWith ("bring:")) { choice.bring[i] = ! choice.bring[i]; keep(); } else if (id == "own") { choice.own = ! choice.own; keep(); }
    else if (id == "picture" || id == "corner") { keep(); if (doors.mutate) doors.mutate(); } else if (id == "back") { if (doors.back) doors.back(); } else return false; repaint(); return true;
}
void Menu::mouseMove (const juce::MouseEvent& e) { mouse = mouseIn (e); if (e.eventComponent == this) setMouseCursor (over (mouse).isNotEmpty() ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void Menu::mouseExit (const juce::MouseEvent& e) { const auto p = mouseIn (e); mouse = e.eventComponent != this && R (0, 0, wide, high).contains (p) ? p : P (-900, -900); }
void Menu::mouseDown (const juce::MouseEvent& e) { if (e.eventComponent != this) return; mouse = mouseIn (e); pressed = e.mods.isPopupMenu() ? S() : over (mouse); }
void Menu::mouseUp (const juce::MouseEvent& e) { if (e.eventComponent != this) return; const auto was = pressed; pressed.clear(); if (was.isNotEmpty() && over (mouseIn (e)) == was) press (was); }
float Menu::Fade::in (double t) const { return eased (t, since + .18, since + .42); }
float Menu::Fade::out (double t) const { return 1 - eased (t, since, since + .20); }
void Menu::step()
{
    if (! isVisible()) return; const double t = seconds(); if (began < 0) began = last = t; const double dt = juce::jlimit (0.0, .1, t - last); if (dt < 1.0 / 75) return; last = t; now = held >= 0 ? held : t - began; go (shown, closing ? 0.0f : 1.0f, .42f, dt); if (closing && shown <= .003f) { setVisible (false); shown = 0; closing = false; return; }
    const auto id = over (mouse); if (doors.original) original = doors.original(); const auto one = [&] (float& x, bool on, float each = .28f) { go (x, on ? 1.0f : 0.0f, each, dt); };
    for (int i = 0; i < 2; ++i) { one (light[(size_t) i], R (-10, (float) top (i) - 6, leftW + 4, 56).contains (mouse)); one (bringLit[(size_t) i], choice.bring[(size_t) i]); one (bringOver[(size_t) i], id == "bring:" + S (i), .30f); const double y = (i ? harsh : amount).getValue(); level[i].set (y < 28 ? 0 : y < 62 ? 1 : 2, now); }
    const bool parts[] { choice.knobs, choice.modes, choice.sounds }; for (int i = 0; i < 3; ++i) { one (chip[(size_t) i], id == "chip:" + S (i), .30f); one (lit[(size_t) i], parts[i]); one (onLit[(size_t) i], choice.on[(size_t) i]); one (onOver[(size_t) i], id == "on:" + S (i), .30f); }
    one (picture, id == "picture"); one (atCorner, id == "corner", .30f); one (atBack, id == "back", .30f); one (ownLit, choice.own); one (ownOver, id == "own", .30f); one (soundsLit, choice.sounds); one (isMutated, original.isNotEmpty(), .22f); if (const S n = line(); n != lineNow) { lineWas = lineNow; lineNow = n; says.set (says.now + 1, now); } if (says.now < 0) says.set (0, now);
    const double cuts[] { 5.3, 7.0, 8.5, 11.6, 13.6, 15.4 }; int k = 0; for (double c : cuts) if (std::fmod (now, wholeFilm) >= c) ++k; const bool back_ = backAt > lastHit; caption.set (back_ && now - backAt < 3 ? 9 : now - lastHit < 3 && ! back_ ? 10 + (int) (juce::jmax ((size_t) 1, hits.size()) % 1000) : k % 6, now); repaint();
}
void Menu::paint (G& g0)
{
    const float a = smooth (shown); if (a < .01f) return; G::ScopedSaveState all_ (g0); g0.addTransform (juce::AffineTransform::translation ((float) side, (float) above - 8 * (1 - a))); const bool part = a < .995f; if (part) g0.beginTransparencyLayer (a); amount.setAlpha (a); harsh.setAlpha (a); auto& g = g0;
    const C lamp = lampNow(); float turned = 0, flash = 0; for (double h : hits) { turned += tau * eased (now, h, h + 1.5); if (now > h) flash = juce::jmax (flash, (float) std::exp (-(now - h) * 1.8)); } const float slow = (float) (2 * juce::MathConstants<d>::pi * now / wholeFilm); const R frame (-17, -8, wide + 34, high + 16);
    juce::DropShadow (juce::Colours::black.withAlpha (.8f), 22, { 0, 5 }).drawForRectangle (g, frame.toNearestInt()); g.setColour (juce::Colours::black); g.fillRoundedRectangle (frame, 11); { G::ScopedSaveState s (g); Path box; box.addRoundedRectangle (frame.reduced (1), 10.5f); g.reduceClipRegion (box); bigHelix (g, { 262, high * .5f }, 18.2f * high / 408.0f, slow + turned, flash, lamp, .125f + .09f * flash); } g.setColour (W (.13f)); g.drawRoundedRectangle (frame.reduced (.5f), 11, 1);
    const auto head = [&] (const char* s, float y) { g.setFont (stitch::body (13.5f, true)); g.setColour (W (.94f)); g.drawText (s, R (0, y, 200, 16), juce::Justification::centredLeft, false); }; g.setFont (stitch::light (23.0f)); g.setColour (W (.96f)); g.drawText ("Mutate preset", 0, 4, 240, 30, juce::Justification::centredLeft, false); say (g, "Click the picture or the icon for a new version of this preset. Each one is saved in Mutations.", R (0, 39, leftW - 10, 56), 13.0f, W (.62f));
    static const char* const low[2][3] { { "Small moves, still recognizable.", "Clear changes, same character.", "Big moves, far from the original." }, { "Keeps the effects gentle.", "More drive and more mix on every effect.", "Every effect hits hard." } };
    for (int i = 0; i < 2; ++i)
    {
        const int y = top (i); Fader& f_ = i ? harsh : amount; g.setFont (stitch::body (13.5f, true)); g.setColour (W (.94f).interpolatedWith (lamp, light[(size_t) i])); g.drawText (f_.getName(), 0, y, 160, 15, juce::Justification::centredLeft, false); g.setColour (W (.94f)); g.drawText (S (juce::roundToInt (f_.drawnValue())) + "%", (int) leftW - 74, y, 60, 15, juce::Justification::centredRight, false);
        const R r (0, (float) y + 36, leftW - 4, 20); const Fade& f = level[i]; const float in = f.in (now); const auto text = [&] (int k) { return k < 0 ? S() : S (low[i][k]); }; const C ink_ = W (.64f).interpolatedWith (lamp, .75f * light[(size_t) i]); say (g, text (f.was), r, 13.0f, ink_.withMultipliedAlpha (f.out (now))); say (g, text (f.now), r.translated (0, 3 * (1 - in)), 13.0f, ink_.withMultipliedAlpha (in));
    }
    for (int i = 0; i < 3; ++i)
    {
        const R r = spot ("chip:" + S (i)); const float q = chip[(size_t) i], on = lit[(size_t) i]; const C ink_ = W (.46f + .44f * q).interpolatedWith (lamp, on); g.setColour (lamp.withAlpha (.13f * on).overlaidWith (W (.05f * q))); g.fillRoundedRectangle (r, 8); g.setColour (W (.16f + .20f * q).interpolatedWith (lamp, on)); g.drawRoundedRectangle (r.reduced (.6f), 8, 1.2f);
        sign (g, { r.getCentreX(), r.getY() + 17 }, partSigns[i], ink_, on, now); g.setFont (stitch::body (11.5f, true)); g.setColour (ink_); g.drawText (partNames[i], r.withTrimmedTop (31).withHeight (14), juce::Justification::centred, false);
    }
    const auto choose = [&] (R r, const char* word, C k, float on, float o, float al) { g.setColour (k.withAlpha ((.16f * on + .06f * o) * al)); g.fillRoundedRectangle (r, 6); g.setColour (W (.15f + .22f * o).interpolatedWith (k, on).withMultipliedAlpha (al)); g.drawRoundedRectangle (r.reduced (.6f), 6, 1.2f); g.setFont (stitch::body (12.0f, true)); g.setColour (W (.40f + .40f * o).interpolatedWith (k.brighter (.15f), on).withMultipliedAlpha (al)); g.drawText (word, r, juce::Justification::centred, false); };
    static const char* const names_[] { "Sound A", "Sound B", "Blended" }; head ("Mutate the effects on", 287); for (int i = 0; i < 3; ++i) choose (spot ("on:" + S (i)), names_[i], inkOf (i), onLit[(size_t) i], onOver[(size_t) i], 1);
    const float al = .45f + .55f * soundsLit; g.setFont (stitch::body (13.5f, true)); g.setColour (W (.94f * al)); g.drawText ("Replace the sounds in", 0, 347, 200, 16, juce::Justification::centredLeft, false); for (int i = 0; i < 2; ++i) choose (spot ("bring:" + S (i)), names_[i], inkOf (i), bringLit[(size_t) i] * soundsLit, bringOver[(size_t) i], al);
    { const float in = says.in (now); const R r (0, 398, leftW - 10, 36); if (says.was >= 0) say (g, lineWas, r, 13.0f, W (.64f * says.out (now))); say (g, lineNow, r.translated (0, 3 * (1 - in)), 13.0f, W (.64f * in)); }
    { const R r = spot ("own"); g.setFont (stitch::body (12.5f, true)); g.setColour (W (.64f * al).interpolatedWith (lamp, .75f * ownOver)); g.drawText ("Use my own files in the set", r.withTrimmedRight (40), juce::Justification::centredLeft, false); g.setColour (W ((.40f + .30f * ownOver) * al).interpolatedWith (lamp, ownLit * soundsLit)); g.drawText (choice.own ? "On" : "Off", r, juce::Justification::centredRight, false); }
    g.setColour (W (.12f)); g.fillRect (0, 463, (int) leftW - 14, 1); say (g, "The cuts, the key and the volume stay.", R (0, 470, leftW - 12, 24), 13.0f, W (.64f));
    const Shows shows { brings (0), brings (1), doors.blended && doors.blended() };
    { G::ScopedSaveState s (g); const float push = now > lastHit && now - lastHit < 2 ? (float) (std::exp (-(now - lastHit) * 7) * std::sin (juce::jmin (3.1416, (now - lastHit) * 14))) : 0.0f; const P m = spot ("picture").getCentre(); const float z = 1 + .012f * picture - .035f * push; g.addTransform (juce::AffineTransform::scale (z, z, m.x, m.y)); film (g, { 278, 30 }, now, lamp, 1.14f, shows); }
    const bool only = ! shows.a && ! shows.b; const auto headOf = [&] (int k) -> S { switch (k) { case 0: return shows.blended ? "In Blend it works too" : "A new version branches off"; case 1: return only ? "Your sounds stay" : shows.a ? "A new Sound A" : "A new Sound B"; case 2: return "The knobs move"; case 3: return only ? "Modes change too" : shows.a ? (shows.b ? "A new Sound B" : "Sound B stays") : "Another Sound B"; case 4: return only ? "Modes change too" : shows.a ? "Another Sound A" : "Another Sound B"; default: return "Each one is saved"; } };
    const auto lineOf = [&] (int k) -> S { switch (k) { case 0: return shows.blended ? "It never switches your mode." : "It grows out of your preset."; case 1: return only ? "Only their effects change." : "From the set, cut and in your key."; case 2: return "Every effect gets new settings."; case 3: return only ? "Here Tube becomes Hard Clip." : shows.a && ! shows.b ? "Only the effects on it change." : "Of the same kind as the one before."; case 4: return "Here Hard Clip becomes Rectify."; default: return "Back returns to your preset."; } };
    const R r (300, 424, 220, 60); const auto words = [&] (int k, float al2, float up) { if (al2 < .01f || k < 0) return; const bool made = k >= 10; g.setFont (stitch::light (19.0f)); g.setColour ((made ? lamp : W (.95f)).withMultipliedAlpha (al2)); g.drawText (k == 9 ? original : made ? saved : headOf (k), r.withHeight (24).translated (0, up), juce::Justification::centredLeft, true); say (g, k == 9 ? S ("Your mutations stay saved.") : made ? where : lineOf (k), r.withTrimmedTop (28).withHeight (18).translated (0, up), 13.0f, W (.64f * al2)); }; const float in = caption.in (now); words (caption.was, caption.out (now), 0); words (caption.now, in, 5 * (1 - in));
    const R c = spot ("corner"); g.setColour (juce::Colours::black.withAlpha (.45f)); g.fillRoundedRectangle (c, 9); g.setColour (lamp.withAlpha (juce::jmin (1.0f, .05f + .13f * atCorner + .20f * flash))); g.fillRoundedRectangle (c, 9); g.setColour (W (.18f).interpolatedWith (lamp, juce::jmin (1.0f, .35f + .65f * atCorner + flash))); g.drawRoundedRectangle (c.reduced (.6f), 9, 1.2f);
    bigHelix (g, { c.getCentreX(), c.getY() + 28 }, 1.55f * (1 + .06f * atCorner), 4 * slow + turned, juce::jmax (flash, atCorner), lamp, 1.0f); g.setFont (stitch::body (12.0f, true)); g.setColour (W (.80f + .16f * atCorner).interpolatedWith (lamp, .5f * atCorner)); g.drawText ("Click to mutate", c.withTrimmedTop (50).withHeight (15), juce::Justification::centred, false);
    if (isMutated > .02f && original.isNotEmpty()) { const C k = W (.90f).interpolatedWith (lamp, atBack).withMultipliedAlpha (isMutated); backSign (g, { 301, 485 }, k); g.setFont (stitch::body (13.0f, true)); g.drawText ("Back to " + original, R (318, 476, 198, 18), juce::Justification::centredLeft, true); }
    if (part) g0.endTransparencyLayer();
}
}
