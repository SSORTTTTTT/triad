#include "MutateMenu.h"
#include "LearnStage.h"
#include "MutateArt.h"
#include "TriadSigns.h"

namespace triad::mutate
{
using namespace art;
namespace
{
// ---- The film at the right (836): a way that branches; its window goes back, an LFO and two effects come beside it, and with each step they change. ----
constexpr d whole = 16.4, starts[] { 1.0, 4.4, 7.6, 10.7 }, oneStep = 1.25; const C ground (0xff101014); namespace L = triad::learnFilm::stage; using L::Camera; using Flat = L::Pen;
P mixP (P a, P b, float q) { return a + (b - a) * q; }
float over (float x) { x = juce::jlimit (0.0f, 1.0f, x); const float s = 2.1f, y = x - 1; return 1 + (s + 1) * y * y * y + s * y * y; }
float wave (int k, d u) { u -= std::floor (u); switch (k & 3) { case 1: return (float) (u < .5 ? (u < .25 ? .95 : .30) : (u < .75 ? .70 : .08)); case 2: return .5f + .42f * std::sin (tau * 2 * (float) u - 1.2f); case 3: return (float) (1 - std::abs (2 * std::fmod (3 * u, 1.0) - 1)) * (float) (.35 + .6 * u); default: return L::wave (u); } }
struct Way
{
    G& g; const Camera& c; float n, a, flash; d t; C lamp; P focus { 0, 0 }; struct Node { int i; P at; float q; float z = 13; }; std::vector<Node> nodes {}; float hotZ = 14; static R room() { return { 26, 52, 248, 198 }; }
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
P branches (Way& w)   // 802, going on: branches to both sides of one long way, and their ends divide
{
    const int now = (int) std::floor (w.n + 1e-4f); const float fr = w.n - (float) now; const C white_ = Way::paper(), lit_ = w.lamp, blue = w.lamp.interpolatedWith (C (0xff7cc4ec), .6f); const auto side = [] (int i) { return (i & 1) ? -1.0f : 1.0f; }; const float puff = 1 + .28f * w.flash; P newest;
    const auto look = [&] (std::function<P (int)> f) { w.focus = mixP (f (now), f (now + 1), fr); };
    const P D (50, -36), across (.584f, .811f); look ([&] (int i) { return D * (float) i + D * .15f; }); const auto main_ = [&] (float s) { return D * s; }; w.curve ([&] (float u) { return main_ (w.n - 4 + 4.75f * u); }, 1, [&] (float) { return white_; }, 5.6f, 9, 44); w.dot (main_ (w.n + .75f), 9, white_);
        for (int i = now - 4; i <= now + 1; ++i) { const P b0 = D * ((float) i - .55f), e = b0 + D * .42f + across * (side (i) * 52), e2 = e + D * .62f + across * (side (i) * 6); w.way (b0, b0 + D * .52f, e, w.grown (i), lit_); if (w.grown (i) > .01f) { const P z = bent (b0, b0 + D * .52f, e, w.grown (i)); w.dot (z, 8.6f * (i == now + 1 || i == now ? puff : 1.0f), lit_); w.nodes.push_back ({ i, z, w.grown (i) }); if (i <= now) newest = z; } w.part (e, e + D * .30f + across * (side (i) * 14), e2, w.grown (i + 1), i + 1 >= now ? blue : lit_, 7.4f); if (i == now + 1 && fr > .5f) newest = e; }
    return newest;
}
void film (G& g, P topLeft, d t, C lamp, float scale)
{
    G::ScopedSaveState all_ (g); g.addTransform (juce::AffineTransform::scale (scale).translated (topLeft.x, topLeft.y)); t = std::fmod (t, whole); const auto away = [&] (d a, d b) { return eased (t, a, b); }; const auto mix = [] (float a, float b, float q) { return a + (b - a) * q; };
    const float apart = away (2.7, 3.9) * (1 - away (15.2, 16.3)), inB = away (3.1, 4.2) * (1 - away (15.0, 15.9)), inC = away (5.5, 6.6) * (1 - away (15.1, 16.0)), yaw = -.42f * (float) std::cos (2 * juce::MathConstants<d>::pi * t / whole), k1 = eased (t, starts[2] + 1.4, starts[2] + 2.1), k2 = eased (t, starts[3] + 1.4, starts[3] + 2.2);
    float n = 0, flash = 0; for (d s : starts) { n += eased (t, s, s + oneStep); if (const d q = t - s - .80; q > 0) flash = juce::jmax (flash, (float) std::exp (-q * 2.6)); }
    const auto camera = [&] (float px, float py, float ps, float z) { Camera c; c.yaw = yaw; c.pitch = .15f; c.s = .97f; c.ps = ps; c.px = px; c.py = py; c.z0 = z; c.set(); return c; };
    const Camera A = camera (mix (150, 90, apart), mix (138, 74, apart), mix (1, .60f, apart), -30 * apart), B = camera (mix (340, 224, inB), mix (104, 116, inB), .54f, mix (150, 40, inB)), D = camera (mix (90, 100, inC), mix (340, 212, inC), .52f, mix (150, 66, inC)); g.reduceClipRegion (-30, -14, 366, 346);
    L::slab (g, A, 1); { const Flat p { g, A }; L::window (p, 1); p.rect (Way::room().expanded (0, 2), ground, 8); } Way w { g, A, n, 1, flash, t, lamp }; const P hot = branches (w);
    const P spot = A.at (w.hotZ).to (w.flat (hot)); { const float e = w.edge (hot); if (flash > .02f && e > .1f) { const float q = 1 - flash, r = (16 + 46 * q) * (1 - .4f * apart); g.setGradientFill (juce::ColourGradient (lamp.withAlpha (.36f * flash * e), spot, lamp.withAlpha (0.0f), spot.translated (r * 1.5f, 0), true)); g.fillEllipse (R (3 * r, 3 * r).withCentre (spot)); g.setColour (lamp.withAlpha (.8f * flash * e)); g.drawEllipse (R (2 * r, 2 * r).withCentre (spot), 2.0f * flash + .3f); } }
    const auto shadow = [&] (const Camera& c, float a) { g.setColour (juce::Colours::black.withAlpha (.45f * a)); g.fillPath (L::outline (c.at (-12), L::win.expanded (3), 14)); };
    float shapeAt = 0; for (int i = 1; i < 4; ++i) shapeAt += eased (t, starts[i] + 1.15, starts[i] + 1.75); const int was = (int) std::floor (shapeAt + 1e-4f); const float sf = shapeAt - (float) was; const d phase = juce::jmax (0.0, t - 3.4) / 3.2; const auto val = [&] (d u) { return wave (was, u) + (wave (was + 1, u) - wave (was, u)) * sf; }; const float v = val (phase); float hit = 0, hitC = 0, hitA = 0; for (int i = 1; i < 4; ++i) { if (const d q = t - starts[i] - 1.2; q > 0) hit = juce::jmax (hit, (float) std::exp (-q * 2.4)); if (i > 1) if (const d q = t - starts[i] - 1.45; q > 0) { const float x = (float) std::exp (-q * 2.0); hitC = juce::jmax (hitC, x); if (i == 2) hitA = x; } }
    if (inB > .01f)   // the LFO, as Learn shows it
    {
        const float a = juce::jmin (1.0f, inB * 1.4f); shadow (B, a); L::slab (g, B, a); const Flat p { g, B }; L::window (p, a); const R r = L::lfoScreen, in = r.reduced (9, 11); const auto onW = [&] (d u) { return P (in.getX() + in.getWidth() * (float) u, in.getBottom() - in.getHeight() * val (juce::jmin (.9999, u))); }; p.rect (r, W (.055f * a), 7); for (int i = 0; i <= 8; ++i) p.rect ({ in.getX() + in.getWidth() * (float) i / 8 - .5f, r.getY() + 4, 1, r.getHeight() - 8 }, W ((i % 4 == 0 ? .13f : .06f) * a)); const C ink_ = lamp.interpolatedWith (juce::Colours::white, .5f * hit);
        Path y; for (int i = 0; i <= 200; ++i) { const P q = onW (i / 200.0); if (i) y.lineTo (q); else y.startNewSubPath (q); } Path f (y); f.lineTo (in.getRight(), r.getBottom() - 3); f.lineTo (in.getX(), r.getBottom() - 3); f.closeSubPath(); p.fill (f, lamp.withMultipliedAlpha ((.17f + .25f * hit) * a)); p.stroke (y, ink_.withMultipliedAlpha (a), 2.6f); p.line ({ 150, 181 }, { 150, 193 }, lamp.withMultipliedAlpha (.7f * a), 1.8f); L::knob (p, { 150, 217 }, 19, v, 1, lamp, a); p.text ("LFO 1", { 36, 217 }, 16, W (.8f * a)); p.text (S (juce::roundToInt (v * 100)) + "%", { 264, 217 }, 16, lamp.withMultipliedAlpha (a), true);
        const float h = 34 * away (4.0, 4.7) * (1 - away (14.8, 15.3)); if (h > .4f) { const Camera top = B.at (h); constexpr int m = 110; P low[m + 1], up[m + 1]; float yy[m + 1]; for (int i = 0; i <= m; ++i) { const P q = onW ((d) i / m); yy[i] = q.y; low[i] = B.to (q); up[i] = top.to (q); } for (int k = 0; k < m; ++k) { const int i = yaw > 0 ? m - 1 - k : k; Path s; s.startNewSubPath (low[i]); s.lineTo (low[i + 1]); s.lineTo (up[i + 1]); s.lineTo (up[i]); s.closeSubPath(); g.setColour (lamp.interpolatedWith (juce::Colours::black, .42f + .26f * juce::jlimit (-1.0f, 1.0f, (yy[i + 1] - yy[i]) * .225f)).withMultipliedAlpha (.88f * a)); g.fillPath (s); g.strokePath (s, St (.5f)); } Path e; e.startNewSubPath (up[0]); for (int i = 1; i <= m; ++i) e.lineTo (up[i]); g.setColour (lamp.brighter (.35f + .8f * hit).withMultipliedAlpha (a)); g.strokePath (e, St (2.1f, St::curved, St::rounded)); const P z = top.to (onW (phase - std::floor (phase))); g.setColour (lamp.withMultipliedAlpha (.35f * a)); g.fillEllipse (R (15, 15).withCentre (z)); g.setColour (W (a)); g.fillEllipse (R (7.5f, 7.5f).withCentre (z)); }
    }
    if (inC > .01f)   // the effects: the Delay becomes a Reverb, and (in the second half) one more joins
    {
        const float a = juce::jmin (1.0f, inC * 1.4f), wob = .035f * (float) std::sin (t * 2.6); shadow (D, a); L::slab (g, D, a); const Flat p { g, D }; L::window (p, a);
        const auto picture = [&] (P m, float half0, const S& type, float al, float big, C k) { if (al < .02f || type.isEmpty()) return; const float half = half0 * big; const P x = D.to (m + P (-half, -half)), y = D.to (m + P (half, -half)), z = D.to (m + P (-half, half)); G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::fromTargetPoints (P (0, 0), x, P (50, 0), y, P (0, 50), z)); ink::effectIcon() (g, R (0, 0, 50, 50), type, k.withMultipliedAlpha (al * a)); };
        const auto to_ = [&] (float x, float y, float z) { return x + (y - x) * k1 + (z - y) * k2; }; const float hit2 = hitA, both = hitC; const float knobs[3][4] { { .10f + .78f * v, to_ (.66f, .30f, .82f) + wob, to_ (.45f, .82f, .25f), to_ (.18f, .55f, .72f) }, { to_ (.30f, .74f, .46f) - wob, to_ (.62f, .22f, .86f) + wob, to_ (.80f, .50f, .28f), to_ (.35f, .68f, .52f) }, { .12f + .62f * k2 + wob, .20f + .30f * k2, .05f + .80f * k2 - wob, .5f } }; const S second = k1 > .5f ? "Reverb" : "Delay";
        const auto swap = [&] (P m, float half) { const C k = W (.95f).interpolatedWith (lamp, .9f * juce::jmax (hit2, both)); picture (m + P (0, -16 * k1), half, "Delay", 1 - juce::jmin (1.0f, 1.6f * k1), 1 - .35f * k1, k); picture (m + P (0, 16 * (1 - k1)), half, "Reverb", juce::jmax (0.0f, 1.6f * k1 - .6f), .65f + .35f * over (k1), k); }; const auto frame = [&] (R r, float light, float al) { p.rect (r, W ((.05f + .06f * light) * a * al), 9); p.frame (r.reduced (.6f), 9, W (.13f * a * al).interpolatedWith (lamp.withMultipliedAlpha (a * al), .85f * light), 1.2f + .8f * light); };
        const float lights[] { both * k2, both }; const C word = W (.88f * a);
        for (int e = 0; e < 2; ++e)
        {
            const R r (28 + 126.0f * (float) e, 54, 118, 194); frame (r, lights[e], 1); const P m (r.getCentreX(), r.getY() + 40); if (e == 1) swap (m, 25); else picture (m, 25, "Waveshaper", 1, 1, W (.95f).interpolatedWith (lamp, .9f * lights[0]));
            const auto say = [&] (const S& s, float size, float y, C k) { p.text (s, { m.x - juce::GlyphArrangement::getStringWidth (stitch::body (size, true), s) * .5f, r.getY() + y }, size, k); }; say (e == 0 ? S ("Waveshaper") : second, 14.5f, 77, word);
            const char* const was_[] { "Sine fold", "Ping-pong" }; const char* const mid_[] { "Sine fold", "Room" }; const char* const then_[] { "Quantize", "Plate" }; const float dip = 1 - .8f * juce::jmax (e == 1 ? 4 * k1 * (1 - k1) : 0.0f, 4 * k2 * (1 - k2)); say (k2 > .5f ? then_[e] : k1 > .5f ? mid_[e] : was_[e], 12.0f, 93, W (.52f * a).interpolatedWith (lamp.withMultipliedAlpha (a), juce::jmin (1.0f, lights[e] * 1.4f)).withMultipliedAlpha (dip));
            for (int k = 0; k < 4; ++k) L::knob (p, { m.x + (k % 2 ? 27.0f : -27.0f), r.getY() + (k < 2 ? 123.0f : 166.0f) }, 17, knobs[e][k], e == 0 && k == 0 ? 1.0f : juce::jmin (1.0f, lights[e] * 1.3f + both), lamp, a);
        }
    }
    const auto fly = [&] (P from, P to2, d s, d lasts, float a) { const d q = (t - s) / lasts; if (q <= 0 || q >= 1.12 || a < .1f) return; for (int i = 11; i >= 0; --i) { const float u = juce::jlimit (0.0f, 1.0f, (float) (q - i * .022)), e = u * u * (3 - 2 * u); const P z = bent (from, { (from.x + to2.x) * .5f, juce::jmin (from.y, to2.y) - 34 }, to2, e); const float r = 5.0f * (1 - .07f * (float) i), al = a * (i == 0 ? 1.0f : .30f * (1 - (float) i / 12)) * (float) juce::jlimit (0.0, 1.0, (1.12 - q) * 6); if (i == 0) { g.setGradientFill (juce::ColourGradient (lamp.withAlpha (.5f * al), z, lamp.withAlpha (0.0f), z.translated (15, 0), true)); g.fillEllipse (R (30, 30).withCentre (z)); } g.setColour ((i == 0 ? juce::Colours::white : lamp).withAlpha (al)); g.fillEllipse (R (2 * r, 2 * r).withCentre (z)); } };
    const P goals[] { P (209, 94), P (150, 150) }; for (int i = 1; i < 4; ++i) { fly (spot, B.at (20).to ({ 150, 110 }), starts[i] + .78, .52, inB); if (i > 1) fly (spot, D.at (4).to (goals[i - 2]), starts[i] + .90, .60, inC); }
}
// ---- Words that change, and the four signs under Chaos (844) ----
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
    click.setTitle ("Mutate preset"); arrow.setTitle ("Mutate options"); stitch::setHint (click, "Mutate this preset"); stitch::setHint (arrow, "How far it may go"); click.onClick = [this] { if (onMutate) onMutate(); }; click.right = arrow.right = [this] { if (onMenu) onMenu(); }; arrow.onClick = [this] { if (onMenu) onMenu(); };
}
void Icon::resized() {}
void Icon::hit() { struck = now = seconds(); repaint(); }
void Icon::setOpen (bool o) { isOpen = o; }
void Icon::setQuiet (bool q) { if (q == quiet) return; quiet = q; stitch::setHint (click, q ? S() : S ("Mutate this preset")); }
void Icon::step (double)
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
void Note::show (const S& n, const S& l, const S& o) { name = n; line = l; original = o; rest = 3.2; leaving = false; now = last = seconds(); setVisible (true); if (onShown) onShown (true); repaint(); }
void Note::leave() { leaving = true; }
bool Note::hitTest (int x, int y) { return in > .4f && getLocalBounds().reduced (pad).contains (x, y); }
void Note::step (double)
{
    if (! isVisible()) return; const double t = seconds(), dt = juce::jlimit (0.0, .1, t - last); last = t; if (inside) rest = juce::jmax (rest, 1.4); else rest -= dt; if (rest <= 0) leaving = true; in = juce::jlimit (0.0f, 1.0f, in + (float) dt * (leaving ? -3.2f : 5.0f)); const float was = back; go (back, onBackNow ? 1.0f : 0.0f, .3f, dt); if (leaving && in <= 0) { setVisible (false); inside = onBackNow = false; if (onShown) onShown (false); return; } if (in < 1 || leaving || ! there (was, back)) repaint();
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
    R r; for (const auto& b : scene.bands) { r = r.isEmpty() ? b.r.getUnion (b.floor) : r.getUnion (b.r).getUnion (b.floor); if (! b.box.isEmpty()) r = r.getUnion (b.box); } for (const auto& q : scene.goals) r = r.isEmpty() ? q.r : r.getUnion (q.r); strips = r.expanded (34, 28).getSmallestIntegerContainer().getIntersection (getLocalBounds()); way = r.getUnion (R (90, 60).withCentre (scene.me)).expanded (70, 20).getSmallestIntegerContainer().getIntersection (getLocalBounds());
}
void Lights::step (double)
{
    if (light == noLight) return; if (const double t = seconds() - began; now > 0 && t - now < 1.0 / 75) return; else now = t;   // (sixty pictures a second, also on a faster screen)
    if (now > ends) { light = noLight; repaint(); return; }
    if (! read && now > .22) { read = true; if (letters) {
        // Only its name and who made it: the number and the small fader move, as they were when this was read they would stand beside themselves.
        for (auto& q : scene.goals) { q.text = letters (q.r); if (! q.text.isValid() || q.line.isEmpty()) continue; const float k = (float) q.text.getWidth() / juce::jmax (1.0f, q.r.getWidth()); const int x = juce::roundToInt ((q.r.getWidth() - 64) * k), y = juce::roundToInt ((q.line.getY() - 6 - q.r.getY()) * k); q.text.clear ({ juce::jmax (0, x), 0, q.text.getWidth(), q.text.getHeight() }); q.text.clear ({ 0, juce::jmax (0, y), q.text.getWidth(), q.text.getHeight() }); }
        for (auto& b : scene.bands) if (b.number != nullptr) b.number->text = letters (b.number->r); } }   // (by now the rows say what is in them)
    repaint (now < last (scene) + .8 ? way : strips);
}
void Lights::paint (G& g) { if (light != noLight) draw (g, scene, light, now); }
// ---- The menu ------------------------------------------------------------------------------------------------------------------------
namespace
{
const char* const partNames[] { "Knobs", "LFO shapes", "Modes", "New FX" };
const char* const partLines[] { "Turns the knobs of your effects.", "Gives the LFOs new shapes.", "Switches modes: Diode 1 to Hard Clip.", "Swaps effects and adds new ones." };
int top (int i) { return 102 + 62 * i; }
constexpr float down = 74;   // the bands' room
}
Menu::Menu (TriadProcessor& p, TriadSettings& s, Doors d_) : processor (p), settings (s), doors (std::move (d_)), choice (mutation::Choice::fromText (s.getMutation()))
{
    setSize (wide_, high_); setPaintingIsUnclipped (true); setTitle ("Mutate preset"); const float start[] { choice.amount, choice.harsh, choice.chaos }; const char* const names[] { "Amount", "Soft to Harsh", "Chaos" };
    for (int i = 0; i < 3; ++i)
    {
        auto& x = v[(size_t) i]; x.setSliderStyle (juce::Slider::LinearHorizontal); x.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); x.setRange (0, 100, 0); x.setValue (100.0 * start[i], juce::dontSendNotification); x.setDoubleClickReturnValue (true, i == 0 ? 35 : i == 1 ? 25 : 12); x.setColour (juce::Slider::trackColourId, stitch::accent()); x.setTitle (names[i]); addAndMakeVisible (x); x.setBounds (-4, top (i) + 15, left_ - 6, 20);
        x.textFromValueFunction = [] (double q) { return S (juce::roundToInt (q)) + "%"; }; x.valueFromTextFunction = [] (const S& t) { return t.retainCharacters ("0123456789.").getDoubleValue(); };
        x.onValueChange = [this] { choice.amount = (float) v[0].getValue() * .01f; choice.harsh = (float) v[1].getValue() * .01f; choice.chaos = (float) v[2].getValue() * .01f; if (! choice.own) for (int k = 0; k < 4; ++k) choice.on[(size_t) k] = choice.does (k); if (! juce::Component::isMouseButtonDownAnywhere()) keep(); repaint(); }; x.onDragEnd = [this] { keep(); };
    }
    readBands(); for (int i = 0; i < 4; ++i) lit[(size_t) i] = choice.does (i) ? 1.0f : 0.0f; rowLit = { choice.time ? 1.0f : 0.0f, choice.volume ? 1.0f : 0.0f }; for (int i = 0; i < total(); ++i) bandLit[(size_t) i] = bandOn[(size_t) i] ? 1.0f : 0.0f; keptNow = keeps(); allLit = every() ? 0.0f : 1.0f; followLit = choice.own ? 1.0f : 0.0f; if (doors.original) original = doors.original(); isMutated = original.isNotEmpty() ? 1.0f : 0.0f;
    addMouseListener (this, true);
}
Menu::~Menu() { removeMouseListener (this); keep(); }
void Menu::keep() { if (const auto t = choice.toText(); t != settings.getMutation()) settings.setMutation (t); }
ink::Sheet Menu::sheet (std::shared_ptr<Menu> m) { ink::Sheet s; s.small = s.edge = true; s.body = m; s.bodySize = { wide_, high_ }; return s; }
void Menu::mutated (const S& n, const S& w) { saved = n; where = w; if (doors.original) original = doors.original(); if (now - lastHit < .05) return; hits.push_back (now); lastHit = now; }
void Menu::wentBack() { backAt = now; }
int Menu::chainOf (int i) const { return i == 0 ? TriadProcessor::preBand : i == bandsN + 1 ? TriadProcessor::postBand : i - 1; }
C Menu::inkOf (int i) const { return triad::ui::bandColour (chainOf (i)); }
S Menu::nameOf (int i) const { return i == 0 ? S ("Pre") : i == bandsN + 1 ? S ("Post") : S (i); }
void Menu::readBands() { bandsN = processor.getBandCount(); for (int i = 0; i < total(); ++i) bandOn[(size_t) i] = ! processor.isChainKept (chainOf (i)); }
bool Menu::every() const { for (int i = 0; i < total(); ++i) if (! bandOn[(size_t) i]) return false; return true; }
R Menu::bandAt (int i) const
{
    constexpr float W0 = (float) left_ - 12, side = 34, gap_ = 5, y = 372, h = 25; if (i == 0) return { 0, y, side, h }; if (i == bandsN + 1) return { W0 - side, y, side, h };
    if (bandsN > 3) return { 39 + 57 * (float) (i - 1) - scroll, y, 52, h };   // (the same size however many there are: they scroll)
    const float each = (W0 - 2 * side - gap_ * (float) (bandsN + 1)) / (float) bandsN; return { side + gap_ + (each + gap_) * (float) (i - 1), y, each, h };
}
float Menu::furthest() const { return bandsN > 3 ? juce::jmax (0.0f, 57.0f * (float) bandsN - 5 - 166) : 0.0f; }
R Menu::chipAt (int i) const { const float w[] { 50, 74, 50, 54 }; float x = 0; for (int k = 0; k < i; ++k) x += w[k] + 5; return { x, 288, w[i], 50 }; }
R Menu::spot (const S& id) const
{
    if (id.startsWith ("chip:")) return chipAt (id.getTrailingIntValue()); if (id.startsWith ("band:")) return bandAt (id.getTrailingIntValue()); if (id == "all") return { (float) left_ - 92, 348, 80, 18 }; if (id == "follow") return { 84, (float) top (2) - 3, 104, 21 };
    if (id == "time" || id == "volume") { const float y = 354 + down + (bandsN > 3 ? 8.0f : 0.0f) + (id == "volume" ? 25.0f : 0.0f); return { 0, y, (float) left_ - 14, 25 }; }
    if (id == "picture") return { 280, 0, 340, 318 }; if (id == "corner") return { 524, 332 + down, 102, 70 }; if (id == "back") return { 296, 384 + down, 222, 22 }; return {};
}
S Menu::over (P p) const
{
    for (int i = 0; i < 4; ++i) if (chipAt (i).contains (p)) return "chip:" + S (i); for (int i = 0; i < total(); ++i) if (bandAt (i).expanded (2, 4).contains (p) && (bandsN <= 3 || i == 0 || i == bandsN + 1 || (p.x > 37 && p.x < 207))) return "band:" + S (i);
    if (! every() && spot ("all").contains (p)) return "all"; if (choice.own && spot ("follow").contains (p)) return "follow"; if (original.isNotEmpty() && spot ("back").contains (p)) return "back"; for (const char* id : { "time", "volume", "corner", "picture" }) if (spot (id).contains (p)) return id; return {};
}
void Menu::turn (int i) { if (! choice.own) { for (int k = 0; k < 4; ++k) choice.on[(size_t) k] = choice.does (k); choice.own = true; } choice.on[(size_t) i] = ! choice.on[(size_t) i]; }
bool Menu::press (const S& id)
{
    if (id.startsWith ("chip:")) { turn (juce::jlimit (0, 3, id.getTrailingIntValue())); keep(); } else if (id.startsWith ("band:")) { const int c = chainOf (juce::jlimit (0, total() - 1, id.getTrailingIntValue())); processor.setChainKept (c, ! processor.isChainKept (c)); readBands(); } else if (id == "all") { for (int i = 0; i < total(); ++i) processor.setChainKept (chainOf (i), false); readBands(); }
    else if (id == "follow") { choice.own = false; for (int k = 0; k < 4; ++k) choice.on[(size_t) k] = choice.does (k); keep(); } else if (id == "time") { choice.time = ! choice.time; keep(); } else if (id == "volume") { choice.volume = ! choice.volume; keep(); }
    else if (id == "picture" || id == "corner") { keep(); if (doors.mutate) doors.mutate(); } else if (id == "back") { if (doors.back) doors.back(); } else return false; repaint(); return true;
}
void Menu::mouseMove (const juce::MouseEvent& e) { mouse = e.getEventRelativeTo (this).position; if (e.eventComponent == this) setMouseCursor (over (mouse).isNotEmpty() ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void Menu::mouseExit (const juce::MouseEvent& e) { const auto p = e.getEventRelativeTo (this).position; mouse = getLocalBounds().toFloat().contains (p) && e.eventComponent != this ? p : P (-900, -900); }
void Menu::mouseDown (const juce::MouseEvent& e) { if (e.eventComponent != this) return; mouse = e.position; pressed = e.mods.isPopupMenu() ? S() : over (mouse); grabbed = scrollTo; }
void Menu::mouseDrag (const juce::MouseEvent& e) { mouse = e.getEventRelativeTo (this).position; if (e.eventComponent == this && bandsN > 3 && e.mouseDownPosition.y > 360 && e.mouseDownPosition.y < 410 && e.mouseDownPosition.x < 210 && std::abs (e.getDistanceFromDragStartX()) > 4) { pressed.clear(); scrollTo = juce::jlimit (0.0f, furthest(), (float) grabbed - (float) e.getDistanceFromDragStartX()); } }
void Menu::mouseUp (const juce::MouseEvent& e) { if (e.eventComponent != this) return; const auto was = pressed; pressed.clear(); if (was.isNotEmpty() && over (e.position) == was) press (was); }
void Menu::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { const auto p = e.getEventRelativeTo (this).position; if (bandsN > 3 && p.y > 342 && p.y < 426 && p.x < left_) scrollTo = juce::jlimit (0.0f, furthest(), scrollTo - 220 * (std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY)); }
S Menu::keeps() const
{
    juce::StringArray off, on; for (int i = 0; i < total(); ++i) (bandOn[(size_t) i] ? on : off).add (nameOf (i));
    const auto spoken = [] (juce::StringArray a) { juce::StringArray nums, all; for (const auto& x : a) if (x != "Pre" && x != "Post") nums.add (x); if (nums.size() == 1) all.add ("Band " + nums[0]); else if (nums.size() > 1) { const S last_ = nums[nums.size() - 1]; nums.remove (nums.size() - 1); all.add ("Bands " + nums.joinIntoString (", ") + (a.contains ("Pre") || a.contains ("Post") ? ", " : " and ") + last_); } if (a.contains ("Pre")) all.insert (0, "Pre"); if (a.contains ("Post")) all.add ("Post"); if (all.size() < 2) return all.joinIntoString (""); const S last_ = all[all.size() - 1]; all.remove (all.size() - 1); return all.joinIntoString (", ") + " and " + last_; };
    if (off.isEmpty()) return "All of them get mutated."; if (on.isEmpty()) return "Nothing gets mutated."; if (on.size() <= 3 && off.size() > 3) return "Only " + spoken (on) + "."; if (off.size() > 4) return S (off.size()) + " of them stay as they are."; return spoken (off) + (off.size() == 1 ? " stays as it is." : " stay as they are.");
}
S Menu::tells (int k) const
{
    if (k < 0) return {}; if (k < 200 && k >= 100) return partLines[k - 100]; static const char* const l[] { "Only the knobs move.", "The LFOs get new shapes too.", "Modes too: Diode 1 becomes Hard Clip.", "Effects get swapped and added too." }; if (k < 100) return l[k];
    juce::StringArray a; for (int i = 0; i < 4; ++i) if ((k - 200) & (1 << i)) a.add (partNames[i]); if (a.isEmpty()) return "Nothing picked."; if (a.size() == 4) return "All four, picked by you."; const S last_ = a[a.size() - 1]; a.remove (a.size() - 1); return "Only " + (a.isEmpty() ? last_ : a.joinIntoString (", ") + " and " + last_) + ".";
}
void Menu::step (double)
{
    const double t = seconds(); if (began < 0) { began = last = t; } const double dt = juce::jlimit (0.0, .1, t - last); if (dt < 1.0 / 75) return; last = t; now = held >= 0 ? held : t - began; readBands(); const auto id = over (mouse); if (doors.original) original = doors.original();
    for (int i = 0; i < 3; ++i) go (light[(size_t) i], R (-10, (float) top (i) - 6, (float) left_ + 4, 56).contains (mouse) ? 1.0f : 0.0f, .28f, dt); int at_ = -1; for (int i = 0; i < 4; ++i) { const bool o = id == "chip:" + S (i); if (o) at_ = i; go (chip[(size_t) i], o ? 1.0f : 0.0f, .30f, dt); go (lit[(size_t) i], choice.does (i) ? 1.0f : 0.0f, .28f, dt); }
    go (picture, id == "picture" ? 1.0f : 0.0f, .28f, dt); go (atCorner, id == "corner" ? 1.0f : 0.0f, .30f, dt); go (atBack, id == "back" ? 1.0f : 0.0f, .30f, dt); go (followLit, choice.own ? 1.0f : 0.0f, .28f, dt); go (followOver, id == "follow" ? 1.0f : 0.0f, .30f, dt); go (row[0], id == "time" ? 1.0f : 0.0f, .30f, dt); go (row[1], id == "volume" ? 1.0f : 0.0f, .30f, dt); go (rowLit[0], choice.time ? 1.0f : 0.0f, .28f, dt); go (rowLit[1], choice.volume ? 1.0f : 0.0f, .28f, dt); go (isMutated, original.isNotEmpty() ? 1.0f : 0.0f, .22f, dt);
    for (int i = 0; i < 2; ++i) { const double y = v[(size_t) i].getValue(); level[i].set (y < 28 ? 0 : y < 62 ? 1 : 2, now); } int mask = 0, far = 0; for (int i = 0; i < 4; ++i) if (choice.does (i)) { mask |= 1 << i; far = i; } told.set (at_ >= 0 ? 100 + at_ : choice.own ? 200 + mask : far, now);
    const double cuts[] { 3.0, 5.6, 9.0, 12.1, 15.2 }; int k = 0; for (double c : cuts) if (std::fmod (now, whole) >= c) ++k; const bool back_ = backAt > lastHit; caption.set (back_ && now - backAt < 3 ? 9 : now - lastHit < 3 && ! back_ ? 10 + (int) (juce::jmax ((size_t) 1, hits.size()) % 1000) : k % 5, now);
    scrollTo = juce::jlimit (0.0f, furthest(), scrollTo); go (scroll, scrollTo, .45f, dt); go (allLit, every() ? 0.0f : 1.0f, .28f, dt); for (int i = 0; i < total(); ++i) { go (bandOver[(size_t) i], id == "band:" + S (i) ? 1.0f : 0.0f, .30f, dt); go (bandLit[(size_t) i], bandOn[(size_t) i] ? 1.0f : 0.0f, .28f, dt); } if (const S n = keeps(); n != keptNow) { keptWas = keptNow; keptNow = n; kept.set (kept.now + 1, now); } if (kept.now < 0) kept.set (0, now); repaint();
}
void Menu::paintBands (G& g, C lamp)
{
    g.setFont (stitch::body (13.5f, true)); g.setColour (W (.94f)); g.drawText ("Mutate bands", 0, 349, 160, 16, juce::Justification::centredLeft, false); g.setColour (W (.62f).interpolatedWith (lamp, spot ("all").contains (mouse) ? 1.0f : 0.0f).withMultipliedAlpha (allLit)); g.drawText ("Mutate all", spot ("all"), juce::Justification::centredRight, false); const bool many = bandsN > 3;
    if (many) for (int i = 1; i <= bandsN; ++i) { const float seg = 166.0f / (float) bandsN, x = 39 + seg * (float) (i - 1); const R r = bandAt (i); const float seen = juce::jlimit (0.0f, 1.0f, (juce::jmin (r.getRight(), 207.0f) - juce::jmax (r.getX(), 37.0f)) / r.getWidth()); g.setColour (W (.16f).interpolatedWith (inkOf (i), seen)); g.fillRoundedRectangle (R (x + .8f, 402, seg - 1.6f, 2.6f), 1.3f); }
    for (int i = 0; i < total(); ++i)
    {
        const R r = bandAt (i); const C k = inkOf (i); const float on = bandLit[(size_t) i], o = bandOver[(size_t) i]; const bool chain = i == 0 || i == bandsN + 1, slides = many && ! chain; G::ScopedSaveState part (g); float a = 1; if (slides) { a = juce::jlimit (0.0f, 1.0f, juce::jmin (r.getRight() - 38, 206 - r.getX()) / 40.0f); if (a <= 0) continue; g.reduceClipRegion (37, 360, 170, 45); g.beginTransparencyLayer (a); }
        g.setColour (k.withAlpha (.16f * on + .06f * o)); g.fillRoundedRectangle (r, 6); g.setColour (W (.15f + .22f * o).interpolatedWith (k, on)); g.drawRoundedRectangle (r.reduced (.6f), 6, 1.2f); g.setFont (stitch::body (chain ? 11.5f : 13.0f, true)); g.setColour (W (.36f + .40f * o).interpolatedWith (k, on)); g.drawText (nameOf (i), r.expanded (4, 0), juce::Justification::centred, false); if (slides) g.endTransparencyLayer();
    }
    const float in = kept.in (now); const R r (0, many ? 411.0f : 402.0f, (float) left_ - 4, 20); say (g, keptWas, r, 13.0f, W (.64f * kept.out (now))); say (g, keptNow, r.translated (0, 3 * (1 - in)), 13.0f, W (.64f * in));
}
void Menu::paint (G& g)
{
    const C lamp = lampNow(); float turned = 0, flash = 0; for (double h : hits) { turned += tau * eased (now, h, h + 1.5); if (now > h) flash = juce::jmax (flash, (float) std::exp (-(now - h) * 1.8)); } const float slow = (float) (2 * juce::MathConstants<d>::pi * now / whole);
    { G::ScopedSaveState s (g); Path box; box.addRoundedRectangle (R (-17, -6, wide_ + 34, (float) getHeight() + 10), 11); g.reduceClipRegion (box); bigHelix (g, { 262, (float) getHeight() * .5f }, 18.2f * (float) getHeight() / 408.0f, slow + turned, flash, lamp, .125f + .09f * flash); }
    g.setFont (stitch::light (23.0f)); g.setColour (W (.96f)); g.drawText ("Mutate preset", 0, 4, 240, 30, juce::Justification::centredLeft, false); say (g, "Click the picture or the icon for a new version of this preset. Each one is saved in Mutations.", R (0, 39, (float) left_ - 10, 56), 13.0f, W (.62f));
    static const char* const name[] { "Amount", "Soft to Harsh", "Chaos" }; static const char* const low[2][3] { { "Small moves, still recognizable.", "Clear changes, same character.", "Big moves, far from the original." }, { "Keeps the effects gentle.", "More drive and more mix on every effect.", "Every effect hits hard." } };
    for (int i = 0; i < 3; ++i)
    {
        const int y = top (i); g.setFont (stitch::body (13.5f, true)); g.setColour (W (.94f).interpolatedWith (lamp, light[(size_t) i])); g.drawText (name[i], 0, y, 160, 15, juce::Justification::centredLeft, false); g.setColour (W (.94f)); g.drawText (S (juce::roundToInt (v[(size_t) i].getValue())) + "%", left_ - 74, y, 60, 15, juce::Justification::centredRight, false);
        if (i == 2 && followLit > .02f) { g.setFont (stitch::body (12.0f, true)); g.setColour (W (.62f).interpolatedWith (lamp, followOver).withMultipliedAlpha (followLit)); g.drawText ("Follow Chaos", spot ("follow").toNearestInt(), juce::Justification::centred, false); }
        const R r (0, (float) y + 36, (float) left_ - 4, 20); const Fade& f = i < 2 ? level[i] : told; const float in = f.in (now); const auto text = [&] (int k) { return i < 2 ? (k < 0 ? S() : S (low[i][k])) : tells (k); }; const C ink_ = W (.64f).interpolatedWith (lamp, i < 2 ? .75f * light[(size_t) i] : juce::jmax (.75f * light[2], chip[0], chip[1], juce::jmax (chip[2], chip[3])));
        say (g, text (f.was), r, 13.0f, ink_.withMultipliedAlpha (f.out (now))); say (g, text (f.now), r.translated (0, 3 * (1 - in)), 13.0f, ink_.withMultipliedAlpha (in));
    }
    for (int i = 0; i < 4; ++i)
    {
        const R r = chipAt (i); const float q = chip[(size_t) i], on = lit[(size_t) i]; const C ink_ = W (.46f + .44f * q).interpolatedWith (lamp, on); g.setColour (lamp.withAlpha (.13f * on).overlaidWith (W (.05f * q))); g.fillRoundedRectangle (r, 8); g.setColour (W (.16f + .20f * q).interpolatedWith (lamp, on)); g.drawRoundedRectangle (r.reduced (.6f), 8, 1.2f);
        sign (g, { r.getCentreX(), r.getY() + 17 }, i, ink_, on, now); g.setFont (stitch::body (11.5f, true)); g.setColour (ink_); g.drawText (partNames[i], r.withTrimmedTop (31).withHeight (14).expanded (6, 0), juce::Justification::centred, false);
    }
    paintBands (g, lamp); g.setColour (W (.12f)); g.fillRect (0, juce::roundToInt (spot ("time").getY()) - 5, left_ - 14, 1);
    for (int i = 0; i < 2; ++i) { const R r = spot (i ? "volume" : "time"); g.setFont (stitch::body (13.0f, true)); g.setColour (W (.94f).interpolatedWith (lamp, .75f * row[(size_t) i])); g.drawText (i ? "Mutate Triad Volume as well" : "Mutate Triad Time as well", r.withTrimmedRight (46).withHeight (26), juce::Justification::centredLeft, false); g.setColour (W (.45f + .30f * row[(size_t) i]).interpolatedWith (lamp, rowLit[(size_t) i])); g.drawText (i ? (choice.volume ? "On" : "Off") : choice.time ? "On" : "Off", r.withHeight (26), juce::Justification::centredRight, false); }
    { G::ScopedSaveState s (g); const float push = now > lastHit && now - lastHit < 2 ? (float) (std::exp (-(now - lastHit) * 7) * std::sin (juce::jmin (3.1416, (now - lastHit) * 14))) : 0.0f; const P m = spot ("picture").getCentre(); const float z = 1 + .012f * picture - .035f * push; g.addTransform (juce::AffineTransform::scale (z, z, m.x, m.y)); film (g, { 278, 2 + down * .22f }, now, lamp, 1.14f); }
    static const char* const heads[] { "A new version branches off", "The LFOs change shape", "The knobs move", "Effects turn into others", "Modes change too" }; static const char* const lines[] { "It grows out of your preset.", "The same LFO, with a new wave.", "Every effect gets new settings.", "Here the Delay becomes a Reverb.", "Here Sine fold becomes Quantize." };
    const R r (300, 336 + down, 220, 66); const auto both = [&] (int k, float a, float up) { if (a < .01f || k < 0) return; const bool made = k >= 10; g.setFont (stitch::light (19.0f)); g.setColour ((made ? lamp : W (.95f)).withMultipliedAlpha (a)); g.drawText (k == 9 ? original.isNotEmpty() ? original : processor.getPresetName() : made ? saved : S (heads[k]), r.withHeight (24).translated (0, up), juce::Justification::centredLeft, true); say (g, k == 9 ? S ("Your mutations stay saved.") : made ? where : S (lines[k]), r.withTrimmedTop (28).withTrimmedRight (4).translated (0, up), 13.0f, W (.64f * a)); }; const float in = caption.in (now); both (caption.was, caption.out (now), 0); both (caption.now, in, 5 * (1 - in));
    const R c = spot ("corner"); g.setColour (juce::Colours::black.withAlpha (.45f)); g.fillRoundedRectangle (c, 9); g.setColour (lamp.withAlpha (juce::jmin (1.0f, .05f + .13f * atCorner + .20f * flash))); g.fillRoundedRectangle (c, 9); g.setColour (W (.18f).interpolatedWith (lamp, juce::jmin (1.0f, .35f + .65f * atCorner + flash))); g.drawRoundedRectangle (c.reduced (.6f), 9, 1.2f);
    bigHelix (g, { c.getCentreX(), c.getY() + 28 }, 1.55f * (1 + .06f * atCorner), 4 * slow + turned, juce::jmax (flash, atCorner), lamp, 1.0f); g.setFont (stitch::body (12.0f, true)); g.setColour (W (.80f + .16f * atCorner).interpolatedWith (lamp, .5f * atCorner)); g.drawText ("Click to mutate", c.withTrimmedTop (50).withHeight (15), juce::Justification::centred, false);
    if (isMutated > .02f && original.isNotEmpty()) { const C k = W (.90f).interpolatedWith (lamp, atBack).withMultipliedAlpha (isMutated); backSign (g, { 301, 395 + down }, k); g.setFont (stitch::body (13.0f, true)); g.drawText ("Back to " + original, R (318, 386 + down, 198, 18), juce::Justification::centredLeft, true); }
}
float Menu::Fade::in (double t) const { return eased (t, since + .18, since + .42); }
float Menu::Fade::out (double t) const { return 1 - eased (t, since, since + .20); }
}
