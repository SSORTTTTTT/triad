#include "v12.h"
namespace v12
{
using namespace ss::ui;
namespace
{
const juce::Colour chain[] { cA, cB, cC }; const char* sound[] { "Sound A", "Sound B", "Combined Sound" }; const char* under[] { "The hit", "The body", "After the stitch" }; const float colX[] { 34, 506, 978 };
Snd kick, bass, both, shot; juce::Image top;
struct Row { juce::String type, mode; bool on = true; };
struct Page { std::vector<Row> rows[3]; int sc = 2, si = 0; d play = -1; };
void icon (juce::Graphics& g, d x, d y, d size, const juce::String& type, juce::Colour c) { fxart::drawIcon (g, R ((float) size, (float) size).withCentre (pt (x, y)), type, c); }
void row (juce::Graphics& g, d x, d y, d w, const Row& r, juce::Colour c, bool sel, d lift = 0, d alpha = 1)
{
    if (lift > 0) { const R b ((float) (x - 2 - 3 * lift), (float) (y - 19 - 1.5 * lift), (float) (w + 4 + 6 * lift), (float) (38 + 3 * lift)); juce::DropShadow (juce::Colours::black.withAlpha ((float) (.9 * lift)), 22, { 0, 9 }).drawForRectangle (g, b.toNearestInt()); g.setColour (juce::Colour (0xff0b0b0e).interpolatedWith (juce::Colour (0xff1a1a20), (float) lift)); g.fillRoundedRectangle (b, 9); }
    drawGlow (g, pt (x + 17, y), 10, c, (float) (.4 * alpha)); g.setColour (c.withMultipliedAlpha ((float) alpha)); g.fillEllipse ((float) x + 12, (float) y - 5, 10, 10);
    icon (g, x + 47, y, 23, r.type, (sel || lift > .3 ? lit (c) : W (.82)).withMultipliedAlpha ((float) alpha));
    word (g, r.type, R ((float) x + 68, (float) y - 12, (float) w - 160, 24), hf (17), (sel || lift > .3 ? lit (c) : W (.95)).withMultipliedAlpha ((float) alpha)); word (g, r.mode, R ((float) (x + w - 178), (float) y - 10, 148, 20), bf (11.5), W (.45 * alpha), Rt);
    g.setColour (W ((lift > .3 ? .95 : .5) * alpha)); for (int q = 0; q < 6; ++q) g.fillEllipse ((float) (x + w - 16 + (q % 2) * 6), (float) (y - 6 + (q / 2) * 5), 1.9f, 1.9f);
}
void plus (juce::Graphics& g, d x, d y, d al = .62) { g.setColour (W (al)); g.fillRect ((float) x - 5.5f, (float) y - 1, 12.0f, 2.0f); g.fillRect ((float) x - .5f, (float) y - 6, 2.0f, 12.0f); }
void header (juce::Graphics& g) { g.drawImage (top, R (0, 0, 1440, 62)); }
// ---- the green part: the sound itself, what it is, Preview ----
void green (juce::Graphics& g, const Page& pg)
{
    word (g, "Combined Sound", R (32, 72, 160, 18), bf (12.5), W (.62)); word (g, juce::String::fromUTF8 ("1.72 s   \xc2\xb7   peak -0.8 dB"), R (32, 91, 170, 18), bf (12), W (.45));
    juce::Path t; t.addTriangle (62, 187, 62, 199, 71, 193); g.setColour (W (.7)); g.fillPath (t); word (g, "Preview", R (76, 183, 80, 20), bf (13.5, true), W (.75));
    const R w (196, 70, 1210, 128); const d secs = 1.75, seam = .034;
    g.setColour (W (.07)); for (int k = 1; k < 7; ++k) g.fillRect ((float) (w.getX() + w.getWidth() * k * .25 / secs), w.getY(), 1.0f, w.getHeight());
    { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (w.withWidth ((float) (w.getWidth() * seam / secs)).toNearestInt()); wave (g, w, both.b, both.sr, 0, secs, 1, cA, true); }
    { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (w.withTrimmedLeft ((float) (w.getWidth() * seam / secs)).toNearestInt()); wave (g, w, both.b, both.sr, 0, secs, 1, cB, true); }
    for (int k = 0; k < 7; ++k) word (g, juce::String (k * 250) + " ms", R ((float) (w.getX() + w.getWidth() * k * .25 / secs), 203, 80, 16), bf (11), W (.45));
    if (pg.play >= 0) { const float x = (float) (w.getX() + w.getWidth() * pg.play / secs); g.setColour (W (.9)); g.fillRect (x, w.getY(), 1.4f, w.getHeight()); }
}
// ---- the purple part: the three chains ----
constexpr d rowTop = 299, rowStep = 41;
void chains (juce::Graphics& g, const Page& pg, bool rows = true)
{
    for (int c = 0; c < 3; ++c)
    {
        const float X = colX[c]; word (g, sound[c], R (X, 246, 260, 32), hf (22), chain[c]); word (g, under[c], R (X + wordW (sound[c], hf (22)) + 12, 251, 160, 24), bf (12), W (.45));
        const int n = (int) pg.rows[c].size(); word (g, n ? juce::String (n) + (n == 1 ? " effect" : " effects") : juce::String(), R (X + 268, 251, 160, 24), bf (12), W (.45), Rt); if (! rows) continue;
        for (int i = 0; i < n; ++i) row (g, X, rowTop + i * rowStep, 428, pg.rows[c][(size_t) i], chain[c], pg.sc == c && pg.si == i); if (n < 6) plus (g, X + 214, rowTop + n * rowStep);
    }
}
// ---- the yellow part: the effect being worked on ----
void title (juce::Graphics& g, const juce::String& type, int c, const juce::StringArray& modes, int mode, d y = 536)
{
    icon (g, 52, y + 20, 33, type, lit (chain[c])); word (g, type, R (84, (float) y, 420, 40), hf (27), lit (chain[c])); word (g, juce::String ("on ") + sound[c], R (84 + wordW (type, hf (27)) + 14, (float) y + 4, 200, 36), bf (13), W (.45));
    float x = 1406; word (g, "On", R (x - 30, (float) y, 30, 40), bf (14, true), lit (chain[c]), Rt); x -= 74;
    for (int i = modes.size(); --i >= 0;) { const float w = wordW (modes[i], bf (14, true)); word (g, modes[i], R (x - w, (float) y, w + 2, 40), bf (14, true), i == mode ? lit (chain[c]) : W (.45)); x -= w + 26; }
}
struct K { juce::String n, t; d v; bool main = false, caret = false; };
void knobsRow (juce::Graphics& g, const std::vector<K>& ks, juce::Colour c, d x, d w, d y)
{
    const d step = mn (150, w / (d) ks.size()); for (size_t i = 0; i < ks.size(); ++i) { const d cx = x + step * (i + .5), rad = ks[i].main ? 26 : 22; knob (g, cx, y, rad, ks[i].n, ks[i].t, ks[i].v, c, ks[i].main ? 1 : 0); if (ks[i].caret) chevron (g, cx + wordW (ks[i].t, bf (13, true)) / 2 + 11, y + rad * 1.75 + 9, W (.7)); }
}
void beforeAfter (juce::Graphics& g, R b, const juce::String& type, const std::vector<float>& vals, int mode, const Snd& s, juce::Colour c, d secs)
{
    g.setColour (boxC); g.fillRoundedRectangle (b, 14); auto fx = ss::createEffect (type); fx->mode = mode; for (size_t i = 0; i < vals.size() && i < fx->params.size(); ++i) fx->params[i].value = vals[i];
    ss::Chain ch; ch.effects.push_back (std::move (fx)); juce::AudioBuffer<float> wet; wet.makeCopyOf (s.b); ch.process (wet, s.sr); const int N = juce::jmin (wet.getNumSamples(), (int) (secs * s.sr)); const float pk = juce::jmax (wet.getMagnitude (0, N), s.b.getMagnitude (0, juce::jmin (N, s.b.getNumSamples())));
    const auto r = b.reduced (16, 18); g.setColour (W (.1)); g.fillRect (r.withHeight (1).withY (r.getCentreY())); wave (g, r, s.b, s.sr, 0, secs, 1 / pk, W(), false); wave (g, r, wet, s.sr, 0, secs, 1 / pk, c.brighter (.2f), true);
}
Page usual() { Page p_; p_.rows[0] = { { "Distortion", "Tube" }, { "Clipper", "Soft" } }; p_.rows[1] = { { "Filter", "Low 24" }, { "Chorus", "Classic" } }; p_.rows[2] = { { "EQ", "" }, { "Splitter L/M/H", "" }, { "Reverb", "Hall" } }; return p_; }
juce::Image start (d sc = 2) { return canvas (1440, 996, sc); }
struct On { juce::Graphics g; On (juce::Image& im, d sc) : g (im) { g.fillAll (juce::Colour (0xff030304)); g.addTransform (juce::AffineTransform::scale ((float) sc)); } };
// ---- Splitter: the crossover with the sound moving through it, and a lane under every band ----
struct Fx { juce::String type; }; struct Split { d f1 = 150, f2 = 2200; std::vector<float> spec, held; std::vector<Fx> lane[3]; int hot = -1; d open = 0; int openLane = 1; };
juce::Colour band (int i, juce::Colour c) { return i == 1 ? c : c.withRotatedHue (i == 0 ? -.115f : .115f).brighter (i ? .12f : .05f); }
d fx (d f) { return std::log (f / 20) / std::log (1000.0); }
void crossover (juce::Graphics& g, R r, const Split& s, juce::Colour c)
{
    g.setColour (boxC); g.fillRoundedRectangle (r, 14); juce::Graphics::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (r, 14); g.reduceClipRegion (clip);
    const float base = r.getBottom() - 26, H = base - r.getY() - 34; auto X = [&] (d u) { return r.getX() + (float) u * r.getWidth(); };
    g.setColour (W (.05)); for (d f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 }) g.fillRect (X (fx (f)), r.getY(), 1.0f, base - r.getY());
    auto part = [&] (int b, d u) { const d f = 20 * pow (1000.0, u); auto lo = [&] (d fc) { return 1 / (1 + pow (f / fc, 4)); }; return b == 0 ? lo (s.f1) : b == 1 ? (1 - lo (s.f1)) * lo (s.f2) : 1 - lo (s.f2); };
    const int n = 480;
    for (int b = 0; b < 3; ++b)
    {
        const auto bc = band (b, c); juce::Path q, e; q.startNewSubPath (X (0), base); for (int i = 0; i <= n; ++i) { const d u = (d) i / n, v = cl (1 + std::log10 (part (b, u) + 1e-5) * 20 / 42); const P z (X (u), base - (float) (v * H)); q.lineTo (z); i ? e.lineTo (z) : e.startNewSubPath (z); } q.lineTo (X (1), base); q.closeSubPath();
        g.setColour (bc.withAlpha (s.hot == b ? .20f : .12f)); g.fillPath (q); g.setColour (bc.withAlpha (.55f)); g.strokePath (e, juce::PathStrokeType (1.2f));
    }
    if (! s.spec.empty())   // the sound: each band's share in its own colour
        for (int b = 0; b < 3; ++b)
        {
            const int m = (int) s.spec.size(); juce::Path q, e; q.startNewSubPath (X (0), base); bool down = false; for (int i = 0; i < m; ++i) { const d u = (d) i / (m - 1), v = s.spec[(size_t) i] * pow (part (b, u), .35); const P z (X (u), base - (float) (v * H * .93)); q.lineTo (z); if (part (b, u) > .06) { down ? e.lineTo (z) : e.startNewSubPath (z); down = true; } else down = false; } q.lineTo (X (1), base); q.closeSubPath();
            const auto bc = band (b, c).brighter (.15f); g.setGradientFill (juce::ColourGradient (bc.withAlpha (.62f), 0, base - H, bc.withAlpha (.16f), 0, base, false)); g.fillPath (q); g.setColour (bc.withAlpha (.95f)); g.strokePath (e, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    const char* nm[] { "Low", "Mid", "High" }; const d mid[] { fx (s.f1) / 2, (fx (s.f1) + fx (s.f2)) / 2, (1 + fx (s.f2)) / 2 };
    for (int b = 0; b < 3; ++b) word (g, nm[b], R (120, 22).withCentre (pt (X (mid[b]), r.getY() + 18)), bf (14, true), band (b, c).brighter (.2f), M);
    for (d f : { s.f1, s.f2 })
    {
        const float x = X (fx (f)); g.setColour (W (.55)); for (float y = r.getY() + 34; y < base; y += 7) g.fillRect (x - .6f, y, 1.3f, 3.6f); g.setColour (juce::Colours::white); g.fillEllipse (x - 6, base - 6, 12, 12); g.drawEllipse (x - 5, r.getY() + 44, 10, 10, 2); g.setColour (juce::Colour (0xff0b0b0e)); g.fillEllipse (x - 3.6f, r.getY() + 45.4f, 7.2f, 7.2f);
        const auto t = f >= 1000 ? juce::String (f / 1000, 1) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz"; const R pill = R (70, 22).withCentre (pt (x, base - 24)); g.setColour (juce::Colour (0xf0101014)); g.fillRoundedRectangle (pill, 6); word (g, t, pill, bf (12.5, true), W (.95), M); word (g, "24 dB", R (x + 12, r.getY() + 40, 50, 18), bf (11.5), W (.6));
    }
    for (auto [f, t] : std::initializer_list<std::pair<d, const char*>> { { 50, "50" }, { 100, "100" }, { 500, "500" }, { 1000, "1 kHz" }, { 5000, "5 kHz" }, { 10000, "10 kHz" } }) word (g, t, R (60, 16).withCentre (pt (X (fx (f)), base + 14)), bf (11), W (.42), M);
}
void lanes (juce::Graphics& g, R r, const Split& s, juce::Colour c)
{
    const float w = (r.getWidth() - 36) / 3; const char* nm[] { "Low", "Mid", "High" }; auto hz = [] (d f) { return f >= 1000 ? juce::String (f / 1000, 1) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz"; }; const juce::String range[] { "20 Hz - " + hz (s.f1), hz (s.f1) + " - " + hz (s.f2), hz (s.f2) + " - 20 kHz" };
    for (int b = 0; b < 3; ++b)
    {
        const auto bc = band (b, c); const R q (r.getX() + b * (w + 18), r.getY(), w, r.getHeight()); g.setColour (bc.withAlpha (.8f)); g.fillRoundedRectangle (q.withHeight (2.2f), 1.1f);
        word (g, nm[b], R (q.getX() + 2, q.getY() + 9, 60, 22), bf (15, true), bc.brighter (.2f)); word (g, range[b], R (q.getX() + 48, q.getY() + 9, 160, 22), bf (12), W (.5)); word (g, "Mute", R (q.getRight() - 90, q.getY() + 9, 38, 22), bf (12, true), W (.45), Rt); word (g, "Solo", R (q.getRight() - 42, q.getY() + 9, 40, 22), bf (12, true), W (.45), Rt);
        float y = q.getY() + 52; for (size_t i = 0; i < s.lane[b].size(); ++i) { row (g, q.getX() - 8, y, w + 8, { s.lane[b][i].type, i == 0 && b == 1 ? "Tube" : "" }, bc, s.open > .5 && s.openLane == b && i == 0); y += 36; } plus (g, q.getCentreX(), y);
        const R v (q.getX() + 2, q.getBottom() - 13, w - 74, 3); g.setColour (W (.11)); g.fillRoundedRectangle (v, 1.5f); const float vx = v.getX() + v.getWidth() * .74f; g.setColour (bc); g.fillRoundedRectangle (v.withWidth (vx - v.getX()), 1.5f); const R cap = R (9, 16).withCentre (pt (vx, v.getCentreY())); g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb9babd), cap.getTopLeft(), juce::Colour (0xff6c6d71), cap.getBottomLeft(), false)); g.fillRoundedRectangle (cap, 2.2f); word (g, "0.0 dB", R (q.getRight() - 62, q.getBottom() - 22, 60, 20), bf (12, true), W (.85), Rt);
    }
}
// an effect in a lane, opened: it comes up in front of the crossover
void popped (juce::Graphics& g, const Split& s, juce::Colour c, d travel)
{
    if (s.open <= .01) return; const auto bc = band (s.openLane, c); const d e = sm (s.open); const R r = R (940, 230).withCentre (pt (720, 698 + 16 * (1 - e)));
    g.beginTransparencyLayer ((float) e); g.setColour (juce::Colours::black.withAlpha (.5f)); g.fillRect (R (34, 580, 1372, 218)); juce::DropShadow (juce::Colours::black, 34, { 0, 12 }).drawForRectangle (g, r.toNearestInt()); g.setColour (juce::Colour (0xff101014)); g.fillRoundedRectangle (r, 16);
    icon (g, r.getX() + 32, r.getY() + 29, 27, "Distortion", bc.brighter (.2f)); word (g, "Distortion", R (r.getX() + 56, r.getY() + 12, 200, 34), hf (22), bc.brighter (.2f)); word (g, "on Mid", R (r.getX() + 56 + wordW ("Distortion", hf (22)) + 12, r.getY() + 14, 90, 34), bf (12.5), W (.45));
    float x = r.getRight() - 52; for (auto* m : { "Rectify", "Fold", "Diode", "Hard", "Tube" }) { const float w = wordW (m, bf (13, true)); word (g, m, R (x - w, r.getY() + 12, w + 2, 34), bf (13, true), juce::String (m) == "Tube" ? bc.brighter (.2f) : W (.45)); x -= w + 20; }
    g.setColour (W (.8)); g.drawLine (r.getRight() - 32, r.getY() + 23, r.getRight() - 21, r.getY() + 34, 1.7f); g.drawLine (r.getRight() - 21, r.getY() + 23, r.getRight() - 32, r.getY() + 34, 1.7f);
    knobsRow (g, { { "Drive", "55%", .55, true }, { "Tone", "9.0 kHz", .8 }, { "Mix", "60%", .6 } }, bc, r.getX() + 20, 420, r.getY() + 140); inBox (g, R (r.getX() + 470, r.getY() + 52, 450, 162), bc, [&] { distortion ({ 0, .55, .9, .6, travel }); }, 12); g.endTransparencyLayer();
}
void splitter (juce::Graphics& g, const Split& s, int c, d travel = 0) { title (g, "Splitter L/M/H", c, {}, 0); crossover (g, R (34, 582, 1372, 214), s, chain[c]); lanes (g, R (34, 806, 1372, 178), s, chain[c]); popped (g, s, chain[c], travel); }
// ---- Waveshaper: the curve, big ----
struct Pt { d x, y, bend; };
d curveAt (const std::vector<Pt>& v, d x) { for (size_t i = 1; i < v.size(); ++i) if (x <= v[i].x) { const auto& a0 = v[i - 1]; const auto& b0 = v[i]; const d u = (x - a0.x) / mx (1e-6, b0.x - a0.x), k = a0.bend * 6; const d w = abs (k) < .01 ? u : (exp (k * u) - 1) / (exp (k) - 1); return mix (a0.y, b0.y, w); } return v.back().y; }
void shaperField (juce::Graphics& g, R r, const std::vector<Pt>& v, juce::Colour c, int hot, d level)
{
    g.setColour (boxC); g.fillRoundedRectangle (r, 14); const R f = r.reduced (20); auto X = [&] (d x) { return f.getX() + (float) ((x + 1) / 2) * f.getWidth(); }; auto Y = [&] (d y) { return f.getBottom() - (float) ((y + 1) / 2) * f.getHeight(); };
    for (int i = 0; i <= 8; ++i) { g.setColour (W (i == 4 ? .16 : .055)); g.fillRect (f.getX() + f.getWidth() * i / 8 - .5f, f.getY(), 1.0f, f.getHeight()); g.fillRect (f.getX(), f.getY() + f.getHeight() * i / 8 - .5f, f.getWidth(), 1.0f); }
    { juce::Path q; q.startNewSubPath (X (-1), Y (-1)); q.lineTo (X (1), Y (1)); const float da[] { 5, 5 }; juce::Path dq; juce::PathStrokeType (1.2f).createDashedStroke (dq, q, da, 2); g.setColour (W (.28)); g.fillPath (dq); }
    juce::Path q, u; u.startNewSubPath (X (-1), Y (0)); for (int i = 0; i <= 400; ++i) { const d x = -1 + i / 200.0; const P z (X (x), Y (cl (curveAt (v, x), -1, 1))); i ? q.lineTo (z) : q.startNewSubPath (z); u.lineTo (z); } u.lineTo (X (1), Y (0)); u.closeSubPath();
    g.setColour (c.withAlpha (.22f)); g.fillPath (u); if (level > 0) { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (R (X (-level), f.getY() - 4, X (level) - X (-level), f.getHeight() + 8).toNearestInt()); g.setColour (c.withAlpha (.30f)); g.fillPath (u); }
    g.setColour (c.withAlpha (.2f)); g.strokePath (q, juce::PathStrokeType (7, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (c.brighter (.2f)); g.strokePath (q, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    for (size_t i = 0; i < v.size(); ++i)
    {
        const P z (X (v[i].x), Y (v[i].y)); const bool h = (int) i == hot; if (h) drawGlow (g, z, 20, juce::Colours::white, .5f); g.setColour (juce::Colours::white); g.fillEllipse (R (h ? 13.0f : 10.0f, h ? 13.0f : 10.0f).withCentre (z)); g.setColour (c); g.fillEllipse (R (5, 5).withCentre (z));
        if (i + 1 < v.size()) { const d mxx = (v[i].x + v[i + 1].x) / 2; g.setColour (c.brighter (.4f)); const R b = R (7, 7).withCentre (pt (X (mxx), Y (curveAt (v, mxx)))); g.setColour (juce::Colour (0xff0b0b0e)); g.fillEllipse (b); g.setColour (c.brighter (.4f)); g.drawEllipse (b, 1.4f); }
    }
    word (g, "in", R (30, 14).withCentre (pt (f.getRight() - 12, Y (0) + 11)), bf (11), W (.45), M); word (g, "out", R (30, 14).withCentre (pt (X (0) + 17, f.getY() + 8)), bf (11), W (.45), M);
}
void waveshaper (juce::Graphics& g, const std::vector<Pt>& v, int c, int hot, d t, d level)
{
    title (g, "Waveshaper", c, {}, 0); const R field (34, 584, 560, 400); shaperField (g, field, v, chain[c], hot, level);
    const char* shapes[] { "Soft", "Hard", "Fold", "Sine", "Steps", "One side", "Drawn" }; word (g, "Start from", R (622, 586, 100, 20), bf (12), W (.5)); float x = 622;
    for (int i = 0; i < 7; ++i) { const R b (x, 612, 96, 62); std::vector<float> cv; const bool on = i == 6; g.setColour (juce::Colour (on ? 0xff16121c : 0xff0b0b0e)); g.fillRoundedRectangle (b, 8); juce::Path q; for (int k = 0; k <= 60; ++k) { const d X = -1 + k / 30.0; const d y = i == 0 ? tanh (2.2 * X) : i == 1 ? cl (2.4 * X, -1, 1) : i == 2 ? sin (X * 5) : i == 3 ? sin (X * PI / 2) : i == 4 ? floor (X * 4 + .5) / 4 : i == 5 ? (X > 0 ? tanh (3 * X) : .35 * X) : curveAt (v, X); const P z (b.getCentreX() + (float) X * 36, b.getCentreY() - 7 - (float) cl (y, -1, 1) * 17); k ? q.lineTo (z) : q.startNewSubPath (z); } g.setColour (on ? lit (chain[c]) : W (.6)); g.strokePath (q, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); word (g, shapes[i], b.withTop (b.getBottom() - 18), bf (11, on), on ? lit (chain[c]) : W (.6), M); x += 101.5f; }
    const R w (622, 688, 784, 146); g.setColour (boxC); g.fillRoundedRectangle (w, 14); const auto wr = w.reduced (16, 14); const auto& s = bass; const float pk = s.b.getMagnitude (0, (int) (.12 * s.sr)); juce::AudioBuffer<float> wet; wet.makeCopyOf (s.b); for (int i = 0; i < wet.getNumSamples(); ++i) wet.setSample (0, i, (float) cl (curveAt (v, cl (wet.getSample (0, i) / pk, -1, 1)), -1, 1) * pk); wave (g, wr, s.b, s.sr, .012 + t, .1, .92 / pk, W(), false); wave (g, wr, wet, s.sr, .012 + t, .1, .92 / pk, chain[c].brighter (.2f), true);
    knobsRow (g, { { "Drive", "+3.0 dB", .6, true }, { "Symmetry", "50%", .5 }, { "Mix", "100%", 1 } }, chain[c], 622, 400, 914);
    float tx = 1060; for (auto [t2, on] : std::initializer_list<std::pair<const char*, bool>> { { "Snap", true }, { "Both sides alike", false }, { "Flip", false }, { "Reset", false } }) { const float ww = wordW (t2, bf (13.5, true)); word (g, t2, R (tx, 902, ww + 4, 24), bf (13.5, true), on ? lit (chain[c]) : W (.5)); tx += ww + 26; }
}
// ---- EQ, big: the sound behind it, each band its own colour ----
void eq (juce::Graphics& g, const std::vector<float>& spec, int c, int hot, d gain2)
{
    title (g, "EQ", c, {}, 0); const R r (34, 584, 1372, 330); g.setColour (boxC); g.fillRoundedRectangle (r, 14); juce::Graphics::ScopedSaveState k_ (g); juce::Path clip; clip.addRoundedRectangle (r, 14); { juce::Graphics::ScopedSaveState k2 (g); g.reduceClipRegion (clip);
    struct B { int type; d f, gn, q; }; const std::vector<B> b { { 0, 28, 0, .7 }, { 2, 58, gain2, 1.1 }, { 2, 260, -5.5, 1.3 }, { 2, 2400, 4, 1.0 }, { 3, 9000, 3, .7 } }; const juce::Colour bc[] { juce::Colour (0xffe07a5f), juce::Colour (0xffb466e0), juce::Colour (0xff6c8cf0), juce::Colour (0xff4fc3c7), juce::Colour (0xffe879b9) };
    auto db = [] (const B& q, d f) { const std::complex<d> s (0, f / q.f); const d A = pow (10, q.gn / 40); std::complex<d> h; if (q.type == 0) h = s * s / (s * s + s / q.q + 1.0); else if (q.type == 2) h = (s * s + s * (A / q.q) + 1.0) / (s * s + s / (A * q.q) + 1.0); else { const d ra = sqrt (A); h = A * (A * s * s + (ra / q.q) * s + 1.0) / (s * s + (ra / q.q) * s + A); } return 20 * std::log10 (std::abs (h) + 1e-9); };
    auto X = [&] (d u) { return r.getX() + (float) u * r.getWidth(); }; auto Y = [&] (d v) { return r.getCentreY() - (float) (v / 18 * (r.getHeight() / 2 - 16)); };
    for (int i = -12; i <= 12; i += 6) { g.setColour (W (i ? .05 : .14)); g.fillRect (r.getX(), Y (i), r.getWidth(), 1.0f); if (i) word (g, (i > 0 ? "+" : "") + juce::String (i), R (r.getRight() - 40, Y (i) - 8, 32, 16), bf (11), W (.35), Rt); } for (d f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 }) { g.setColour (W (.05)); g.fillRect (X (fx (f)), r.getY(), 1.0f, r.getHeight()); word (g, f >= 1000 ? juce::String (f / 1000) + "k" : juce::String (f), R (40, 14).withCentre (pt (X (fx (f)), r.getBottom() - 10)), bf (11), W (.4), M); }
    auto total = [&] (d f) { d v = 0; for (auto& q : b) v += db (q, f); return v; }; const int m = (int) spec.size();
    for (int pass = 0; pass < 2; ++pass) { juce::Path q, e; q.startNewSubPath (X (0), r.getBottom()); for (int i = 0; i < m; ++i) { const d u = (d) i / (m - 1), f = 20 * pow (1000.0, u); const d v = cl (spec[(size_t) i] + (pass ? total (f) / 66 * cl (spec[(size_t) i] * 12) : 0)); const P z (X (u), r.getBottom() - (float) (v * r.getHeight() * .84)); q.lineTo (z); i ? e.lineTo (z) : e.startNewSubPath (z); } q.lineTo (X (1), r.getBottom()); q.closeSubPath(); if (pass) { g.setGradientFill (juce::ColourGradient (chain[c].withAlpha (.42f), 0, r.getY() + 40, chain[c].withAlpha (.06f), 0, r.getBottom(), false)); g.fillPath (q); g.setColour (chain[c].withAlpha (.65f)); } else { g.setColour (W (.05)); g.fillPath (q); g.setColour (W (.22)); } g.strokePath (e, juce::PathStrokeType (1.0f)); }
    for (size_t i = 0; i < b.size(); ++i) { juce::Path q; q.startNewSubPath (X (0), Y (0)); for (int k = 0; k <= 300; ++k) { const d u = k / 300.0; q.lineTo (X (u), Y (cl (db (b[i], 20 * pow (1000.0, u)), -20, 20))); } q.lineTo (X (1), Y (0)); q.closeSubPath(); g.setColour (bc[i].withAlpha ((int) i == hot ? .34f : .13f)); g.fillPath (q); }
    juce::Path q; for (int k = 0; k <= 600; ++k) { const d u = k / 600.0; const P z (X (u), Y (cl (total (20 * pow (1000.0, u)), -22, 22))); k ? q.lineTo (z) : q.startNewSubPath (z); } g.setColour (W (.16)); g.strokePath (q, juce::PathStrokeType (6, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (juce::Colours::white); g.strokePath (q, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    for (size_t i = 0; i < b.size(); ++i) { const P z (X (fx (b[i].f)), Y (total (b[i].f))); const bool h = (int) i == hot; if (h) drawGlow (g, z, 26, bc[i], .8f); g.setColour (bc[i]); g.fillEllipse (R (h ? 22.0f : 17.0f, h ? 22.0f : 17.0f).withCentre (z)); word (g, juce::String ((int) i + 1), R (20, 16).withCentre (z), bf (11, true), juce::Colours::black, M); if (h) { const R t = R (176, 52).withCentre (pt (z.x + 40, z.y - 56)); g.setColour (juce::Colour (0xf2121217)); g.fillRoundedRectangle (t, 9); word (g, "58 Hz", R (t.getX() + 12, t.getY() + 7, 70, 18), bf (14, true), W (.96)); word (g, (b[i].gn > 0 ? "+" : "") + juce::String (b[i].gn, 1) + " dB", R (t.getX() + 84, t.getY() + 7, 80, 18), bf (14, true), bc[i].brighter (.3f), Rt); word (g, "Bell", R (t.getX() + 12, t.getY() + 28, 70, 16), bf (12), W (.6)); word (g, "Q 1.10", R (t.getX() + 84, t.getY() + 28, 80, 16), bf (12), W (.6), Rt); } } }
    float x = 40; int i = 0; for (auto* t : { "Low cut", "Low shelf", "Bell", "Notch", "High shelf", "High cut" }) { const float w = wordW (t, bf (14, true)); word (g, t, R (x, 936, w + 2, 24), bf (14, true), i++ == 2 ? juce::Colour (0xffb466e0).brighter (.3f) : W (.5)); x += w + 28; }
    word (g, "Double-click: add a band     Scroll on a dot: narrower or wider     Hold Alt: hear only that band", R (700, 936, 706, 24), bf (12), W (.42), Rt);
}
}
// ---- round 2: the page in thirds, the short Instrument strips ----
namespace
{
void soundStrip (juce::Graphics& g, float y, float h, d play = -1)      // the sound, any height
{
    const bool slim = h < 160; word (g, "Combined Sound", R (32, y + 10, 160, 18), bf (12.5), W (.62)); word (g, juce::String::fromUTF8 ("1.72 s   \xc2\xb7   peak -0.8 dB"), R (32, y + 29, 170, 18), bf (12), W (.45));
    const float py = y + h - (slim ? 28 : 46); juce::Path t; t.addTriangle (62, py - 6, 62, py + 6, 71, py); g.setColour (W (.7)); g.fillPath (t); word (g, "Preview", R (76, py - 10, 80, 20), bf (13.5, true), W (.75));
    const R w (196, y + 8, 1210, h - 34); const d secs = 1.75, seam = .034; g.setColour (W (.07)); for (int k = 1; k < 7; ++k) g.fillRect ((float) (w.getX() + w.getWidth() * k * .25 / secs), w.getY(), 1.0f, w.getHeight());
    for (int b = 0; b < 2; ++b) { juce::Graphics::ScopedSaveState s (g); const auto cut = (float) (w.getWidth() * seam / secs); g.reduceClipRegion ((b ? w.withTrimmedLeft (cut) : w.withWidth (cut)).toNearestInt()); wave (g, w, both.b, both.sr, 0, secs, 1, b ? cB : cA, true); }
    for (int k = 0; k < 7; ++k) word (g, juce::String (k * 250) + " ms", R ((float) (w.getX() + w.getWidth() * k * .25 / secs), w.getBottom() + 6, 80, 16), bf (11), W (.45)); if (play >= 0) { g.setColour (W (.9)); g.fillRect ((float) (w.getX() + w.getWidth() * play / secs), w.getY(), 1.4f, w.getHeight()); }
}
void chainsAt (juce::Graphics& g, const Page& pg, float y) { juce::Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (0, y - 246)); chains (g, pg); }
void glyph (juce::Graphics& g, d x, d y, int k, juce::Colour c, d s = 1)
{
    auto bar = [&] (d x0, d y0, d w, d al = 1) { g.setColour (c.withMultipliedAlpha ((float) al)); g.fillRoundedRectangle ((float) (x + x0 * s), (float) (y + y0 * s), (float) (w * s), (float) (4.6 * s), (float) (2.3 * s)); };
    if (k == 0) { bar (0, 0, 40); bar (0, 8, 40, .75); bar (0, 16, 40, .5); } else if (k == 1) { bar (0, 8, 17); bar (22, 8, 18, .75); }
    else { bar (0, 15, 18); bar (22, 1, 18, .9); juce::Path q; q.startNewSubPath (pt (x + 15 * s, y + 17 * s)); q.cubicTo (pt (x + 22 * s, y + 17 * s), pt (x + 17 * s, y + 3.5 * s), pt (x + 25 * s, y + 3.5 * s)); g.setColour (c.withMultipliedAlpha (.75f)); g.strokePath (q, juce::PathStrokeType ((float) (3.2 * s), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
}
d words (juce::Graphics& g, d x, d y, std::initializer_list<const char*> w, int on, d size, d gap) { int i = 0; for (auto* t : w) { const float ww = wordW (t, bf (size, true)); word (g, t, R ((float) x, (float) y, ww + 3, 26), bf (size, true), i == on ? lit (cC) : W (.48)); x += ww + gap; ++i; } return x; }
void cap (juce::Graphics& g, d x, d y, const char* t) { word (g, t, R ((float) x, (float) y, 200, 16), bf (12), W (.55)); }
void mpe (juce::Graphics& g, d x, d y, bool on = false) { const R b ((float) x, (float) y, 46, 22); g.setColour (on ? cC.withAlpha (.22f) : W (.07)); g.fillRoundedRectangle (b, 11); word (g, "MPE", b, bf (12, true), on ? lit (cC) : W (.55), M); }
void bend (juce::Graphics& g, d x, d y, d w) { fader (g, R ((float) x, (float) y, (float) w, 44), "Pitch bend", juce::String::fromUTF8 ("\xc2\xb1""2 st"), .08, cC); }
void tuneTo (juce::Graphics& g, d x, d y, d size) { word (g, "Tune to C", R ((float) x, (float) y, 90, 26), bf (size, true), W (.95)); chevron (g, x + wordW ("Tune to C", bf (size, true)) + 14, y + 13, W (.8)); }
void instBar (juce::Graphics& g, d y)
{
    g.setColour (juce::Colour (0xff101012)); g.fillRoundedRectangle (R (26, (float) y - 16, 190, 32), 8); word (g, "Sound Stitch 01", R (26, (float) y - 16, 190, 32), bf (14, true), W (.95), M); word (g, "Auto", R (232, (float) y - 12, 44, 24), bf (13, true), W (.45)); fader (g, R (330, (float) y - 22, 300, 44), "Output", "-0.8 dB", .78, cC);
    words (g, 700, y - 13, { "Soft clip", "Normalize", "Off" }, 2, 15.5, 24); nightui::drawIcon (g, R (1052, (float) y - 17, 34, 34), nightui::dragDaw, W (.9), 0); word (g, "Drag to DAW", R (1092, (float) y - 12, 100, 24), bf (14, true), W (.95)); nightui::drawIcon (g, R (1268, (float) y - 17, 66, 34), nightui::exportLong, lit (cC), 0); word (g, "Export", R (1344, (float) y - 12, 70, 24), bf (14, true), lit (cC));
}
const char* adsr[] { "Attack", "Decay", "Sustain", "Release" }; const char* adsrV[] { "0.0 ms", "0.0 ms", "100 %", "30.0 ms" }; const d adsrF[] { .03, .03, .97, .22 }; const char* vn[] { "Poly", "Mono", "Legato" };
int strip (juce::Graphics& g, int v)       // one idea; gives back how tall it is
{
    auto env = [&] (d x, d y, d w, d gap) { for (int k = 0; k < 4; ++k) fader (g, R ((float) (x + k * (w + gap)), (float) y, (float) w, 44), adsr[k], adsrV[k], adsrF[k], cC); };
    if (v == 0)
    {   // one line, no titles
        d x = 34; for (int k = 0; k < 3; ++k) { const auto c = k == 1 ? lit (cC) : W (.48); glyph (g, x, 14, k, c, .8); word (g, vn[k], R ((float) x, 38, 90, 24), bf (17, true), c); x += k == 0 ? 66 : 68; }
        fader (g, R (268, 12, 126, 44), "Glide", "off", .03, cC); words (g, 268, 46, { "Always", "Legato" }, 0, 12, 12); env (430, 12, 104, 14); mpe (g, 934, 23); bend (g, 996, 12, 96); words (g, 1122, 23, { "Cut", "Play out" }, 1, 14, 14); words (g, 1242, 5, { "Auto" }, 0, 13.5, 0); words (g, 1242, 23, { "Percussive" }, 1, 13.5, 0); words (g, 1242, 41, { "As loaded" }, 1, 13.5, 0); tuneTo (g, 1328, 23, 14); return 76;
    }
    if (v == 1)
    {   // voices stacked in the corner, two lines beside them
        for (int k = 0; k < 3; ++k) { const auto c = k == 1 ? lit (cC) : W (.48); glyph (g, 34, 13 + k * 31, k, c, .8); word (g, vn[k], R (78, 8.0f + k * 31, 100, 28), bf (20, true), c); }
        env (216, 8, 150, 16); fader (g, R (216, 58, 150, 44), "Glide", "off", .03, cC); words (g, 384, 70, { "Always", "Legato" }, 0, 13, 14); mpe (g, 540, 73); bend (g, 606, 58, 104);
        cap (g, 910, 6, "After the note"); words (g, 910, 24, { "Cut", "Play out" }, 1, 15.5, 18); cap (g, 910, 58, "Tuning"); words (g, 910, 76, { "Auto", "Percussive", "As loaded" }, 0, 15.5, 18); tuneTo (g, 1120, 76, 15.5); return 108;
    }
    if (v == 2)
    {   // the envelope as one small drawing you drag
        d x = 34; for (int k = 0; k < 3; ++k) { const auto c = k == 1 ? lit (cC) : W (.48); glyph (g, x, 18, k, c, .9); word (g, vn[k], R ((float) x, 46, 90, 26), bf (18, true), c); x += k == 0 ? 74 : 78; }
        fader (g, R (290, 14, 130, 44), "Glide", "off", .03, cC); words (g, 290, 50, { "Always", "Legato" }, 0, 12.5, 12); const R e (456, 10, 250, 66); g.setColour (boxC.brighter (.04f)); g.fillRoundedRectangle (e, 9); const P q[] { { e.getX() + 10, e.getBottom() - 8 }, { e.getX() + 22, e.getY() + 12 }, { e.getX() + 78, e.getY() + 24 }, { e.getX() + 176, e.getY() + 24 }, { e.getX() + 236, e.getBottom() - 8 } }; juce::Path l, f; l.startNewSubPath (q[0]); l.lineTo (q[1]); l.quadraticTo ({ e.getX() + 38, e.getY() + 23 }, q[2]); l.lineTo (q[3]); l.quadraticTo ({ e.getX() + 190, e.getBottom() - 14 }, q[4]); f = l; f.closeSubPath(); g.setColour (cC.withAlpha (.24f)); g.fillPath (f); g.setColour (lit (cC)); g.strokePath (l, juce::PathStrokeType (2, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); for (int k = 1; k < 5; ++k) { g.setColour (juce::Colours::white); g.fillEllipse (R (8, 8).withCentre (q[k])); }
        for (int k = 0; k < 4; ++k) { word (g, adsr[k], R (722.0f + (k % 2) * 92, 12.0f + (k / 2) * 32, 60, 14), bf (11.5), W (.55)); word (g, adsrV[k], R (722.0f + (k % 2) * 92, 25.0f + (k / 2) * 32, 70, 16), bf (12.5, true), W (.92)); }
        mpe (g, 930, 24); bend (g, 992, 14, 96); words (g, 930, 50, { "Cut", "Play out" }, 1, 14, 14); words (g, 1130, 14, { "Auto", "Percussive", "As loaded" }, 0, 14.5, 15); tuneTo (g, 1130, 44, 14.5); return 86;
    }
    if (v == 3)
    {   // small knobs
        d x = 34; for (int k = 0; k < 3; ++k) { const auto c = k == 1 ? lit (cC) : W (.48); glyph (g, x, 20, k, c, .9); word (g, vn[k], R ((float) x, 48, 90, 26), bf (18, true), c); x += k == 0 ? 74 : 78; }
        auto kn = [&] (d cx, const char* n, const juce::String& t, d val) { nightui::drawKnob (g, pt (cx, 45), 13, (float) val, cC, 0, (float) (PI * 1.25), (float) (PI * 2.75)); word (g, n, R (80, 14).withCentre (pt (cx, 14)), bf (12), W (.6), M); word (g, t, R (80, 14).withCentre (pt (cx, 77)), bf (12, true), W (.92), M); };
        kn (324, "Glide", "off", .02); words (g, 368, 32, { "Always" }, 0, 13, 0); words (g, 368, 50, { "Legato" }, 1, 13, 0); for (int k = 0; k < 4; ++k) kn (490 + k * 84, adsr[k], adsrV[k], adsrF[k]); kn (846, "Pitch bend", juce::String::fromUTF8 ("\xc2\xb1""2 st"), .08); mpe (g, 890, 34); words (g, 976, 20, { "Cut", "Play out" }, 1, 15, 16); word (g, "after the note", R (976, 46, 120, 18), bf (12), W (.42)); words (g, 1130, 20, { "Auto", "Percussive", "As loaded" }, 0, 14.5, 15); tuneTo (g, 1130, 48, 14.5); return 88;
    }
    if (v == 4)
    {   // two thin lines: how it plays, and what it sounds like
        d x = 34; for (int k = 0; k < 3; ++k) { const auto c = k == 1 ? lit (cC) : W (.48); glyph (g, x, 18, k, c, .72); word (g, vn[k], R ((float) x + 38, 12, 90, 28), bf (20, true), c); x += k == 0 ? 100 : 110; }
        env (370, 6, 122, 14); mpe (g, 934, 17); bend (g, 996, 6, 104); word (g, "Glide", R (34, 60, 50, 26), bf (13), W (.6)); fader (g, R (78, 46, 120, 44), "", "", .03, cC); words (g, 212, 60, { "Always", "Legato" }, 0, 13, 12);
        cap (g, 370, 65, "After the note"); words (g, 464, 60, { "Cut", "Play out" }, 1, 14.5, 16); cap (g, 640, 65, "Tuning"); words (g, 692, 60, { "Auto", "Percussive", "As loaded" }, 0, 14.5, 18); tuneTo (g, 940, 60, 14.5); return 94;
    }
    // five quiet groups, the voices on a soft plate in the corner
    g.setColour (juce::Colour (0xff0c0b10)); g.fillRoundedRectangle (R (26, 6, 242, 74), 11); d x = 42; for (int k = 0; k < 3; ++k) { const auto c = k == 1 ? lit (cC) : W (.48); if (k == 1) { g.setColour (cC.withAlpha (.13f)); g.fillRoundedRectangle (R ((float) x - 10, 11, 70, 64), 9); } glyph (g, x, 21, k, c, .9); word (g, vn[k], R ((float) x, 47, 90, 24), bf (17, true), c); x += k == 0 ? 74 : 76; }
    fader (g, R (292, 18, 120, 44), "Glide", "off", .03, cC); words (g, 292, 53, { "Always", "Legato" }, 0, 12.5, 12); env (446, 18, 102, 14); g.setColour (W (.07)); for (float lx : { 280.0f, 428.0f, 916.0f, 1100.0f }) g.fillRect (lx, 16.0f, 1.0f, 56.0f);
    mpe (g, 932, 21); bend (g, 990, 18, 94); words (g, 932, 53, { "Cut", "Play out" }, 1, 13.5, 14); words (g, 1118, 18, { "Auto", "Percussive", "As loaded" }, 0, 14.5, 16); tuneTo (g, 1118, 48, 14.5); return 86;
}
}
int pages (const juce::File& out, const juce::String& what)
{
    kick = load ("/tmp/mocksnd/F1LTHY LUKRATIVE KICK AVALANCHE.wav"); bass = load ("/tmp/mocksnd/808 - Spinz 2020.wav"); both = load ("/tmp/mocksnd/LUK AVALANCHE KICK x HIJACK 808 V2.wav");
    {   // the hit, then the 808 (what the plugin would have stitched), and a short hit to hear what comes after it
        const auto& k = kick; auto& b = both; b = bass; const int seam = (int) (.034 * b.sr), fade = (int) (.004 * b.sr), from = (int) (.0151 * b.sr), len = b.b.getNumSamples() - from + seam; juce::AudioBuffer<float> o (2, len); o.clear();
        for (int i = 0; i < len; ++i) { const float u = juce::jlimit (0.0f, 1.0f, (float) (i - seam) / (float) fade); const float x = i < k.b.getNumSamples() ? k.b.getSample (0, i) : 0.0f, y = i - seam + from < bass.b.getNumSamples() && i >= seam ? bass.b.getSample (0, i - seam + from) : 0.0f; for (int c = 0; c < 2; ++c) o.setSample (c, i, .9f * (x * (1 - u) + y * u)); } b.b = o;
        shot = both; for (int c = 0; c < 2; ++c) for (int i = 0; i < shot.b.getNumSamples(); ++i) shot.b.setSample (c, i, shot.b.getSample (c, i) * (float) exp (-mx (0, i / shot.sr - .05) * 26));
    }
    { auto im = juce::ImageFileFormat::loadFrom (juce::File ("/home/claude/v11/FX.png")); top = im.getClippedImage ({ 0, 0, 2880, 124 }).createCopy(); }
    auto page = [&] (const juce::String& name, Page pg, const std::function<void (juce::Graphics&)>& ed) { auto im = start(); { On o (im, 2); header (o.g); green (o.g, pg); chains (o.g, pg); ed (o.g); } savePng (im, out.getChildFile (name + ".png")); };
    const juce::StringArray dm { "Tube", "Hard", "Diode", "Fold", "Rectify" };
    if (what == "page-fx")
    {
        auto pg = usual(); pg.sc = 0; pg.si = 0;
        page ("FX page 1 - knobs on the left", pg, [&] (juce::Graphics& g) { title (g, "Distortion", 0, dm, 0); knob (g, 188, 690, 40, "Drive", "60%", .6, cA, 1); knob (g, 116, 890, 27, "Tone", "9.0 kHz", .8, cA); knob (g, 260, 890, 27, "Mix", "70%", .7, cA); inBox (g, R (356, 584, 656, 400), cA, [] { distortion ({ 0, .6, .95, .7, 2.4 }); }); beforeAfter (g, R (1030, 584, 376, 400), "Distortion", { .6f, 9000, .7f }, 0, kick, cA, .1); });
        page ("FX page 2 - knobs underneath", pg, [&] (juce::Graphics& g) { title (g, "Distortion", 0, dm, 0); inBox (g, R (34, 584, 474, 256), cA, [] { distortion ({ 0, .6, .95, .7, 2.4 }); }); beforeAfter (g, R (526, 584, 880, 256), "Distortion", { .6f, 9000, .7f }, 0, kick, cA, .14); knobsRow (g, { { "Drive", "60%", .6, true }, { "Tone", "9.0 kHz", .8 }, { "Mix", "70%", .7 } }, cA, 34, 474, 916); });
        pg.sc = 2; pg.si = 2; pg.rows[2][2] = { "Delay", "Stereo" };
        page ("Delay - note values", pg, [&] (juce::Graphics& g)
        {
            title (g, "Delay", 2, { "Stereo", "Ping-pong" }, 0); inBox (g, R (34, 584, 474, 256), cC, [] { delayLook (0, { { .30, 1, true }, { .05, .6, false } }, .25, .6, .8); }); beforeAfter (g, R (526, 584, 880, 256), "Delay", { 250, .6f, .6f }, 0, shot, cC, 1.75);
            knobsRow (g, { { "Time", "1/8", .55, true, true }, { "Feedback", "60%", .63 }, { "Low cut", "Off", 0 }, { "High cut", "8.0 kHz", .75 }, { "Mix", "60%", .6 } }, cC, 34, 640, 916);
            const R m (166, 700, 300, 232); juce::DropShadow (juce::Colours::black, 26, { 0, 8 }).drawForRectangle (g, m.toNearestInt()); g.setColour (juce::Colour (0xff121217)); g.fillRoundedRectangle (m, 12);
            word (g, "Milliseconds", R (m.getX() + 18, m.getY() + 12, 110, 24), bf (13.5, true), W (.5)); word (g, "Notes", R (m.getX() + 132, m.getY() + 12, 60, 24), bf (13.5, true), lit (cC)); const char* n[] { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32" }; const char* kd[] { "Straight", "Dotted", "Triplet" }; for (int k = 0; k < 3; ++k) word (g, kd[k], R (m.getX() + 18 + k * 90, m.getY() + 46, 84, 18), bf (11.5), W (.42)); for (int i = 0; i < 6; ++i) for (int k = 0; k < 3; ++k) word (g, n[i] + juce::String (k == 1 ? " ." : k == 2 ? " T" : ""), R (m.getX() + 18 + k * 90, m.getY() + 68 + i * 25, 84, 22), bf (14, true), i == 3 && k == 0 ? lit (cC) : W (.85));
        });
    }
    if (what == "page-more")
    {
        auto pg = usual(); pg.sc = 2; pg.si = 0; page ("EQ - bigger, with the sound behind it", pg, [&] (juce::Graphics& g) { eq (g, spectrum (both, .12, 400), 2, 1, 6.5); });
        pg.rows[0].push_back ({ "Waveshaper", "Drawn" }); pg.sc = 0; pg.si = 2; const std::vector<Pt> v { { -1, -.55, 0 }, { -.5, -.9, .3 }, { -.15, .1, 0 }, { .2, .25, .4 }, { .55, .95, -.4 }, { 1, .6, 0 } }; page ("Waveshaper - big drawing window", pg, [&] (juce::Graphics& g) { waveshaper (g, v, 0, 4, 0, .8); cursor (g, 34 + 20 + 520 * .775 + 3, 584 + 20 + 360 * .025 + 3, 1.15); });
        pg = usual(); pg.sc = 2; pg.si = 2; page ("Reverb - first draft of the controls", pg, [&] (juce::Graphics& g)
        {
            title (g, "Reverb", 2, { "Room", "Hall", "Plate", "Space" }, 1); inBox (g, R (34, 584, 474, 256), cC, [] {}); fxart::drawAnimation (g, R (34, 584, 474, 256), "Reverb", cC, .4, [] { fxart::State q; q.amount = .5; return q; }()); beforeAfter (g, R (526, 584, 880, 256), "Reverb", { .9f, 1.0f, .5f }, 1, shot, cC, 1.6);
            knobsRow (g, { { "Mix", "50%", .5, true }, { "Decay", "4.2 s", .62 }, { "Size", "70%", .7 }, { "Pre-delay", "1/32", .2, false, true }, { "Diffusion", "80%", .8 }, { "Movement", "25%", .25 }, { "Low cut", "120 Hz", .28 }, { "High cut", "9.0 kHz", .8 } }, cC, 34, 1060, 916); word (g, "Freeze", R (1150, 904, 70, 24), bf (14, true), W (.5)); word (g, "Ring out after the note", R (1232, 904, 174, 24), bf (14, true), lit (cC), Rt);
        });
    }
    if (what == "page-split")
    {
        auto pg = usual(); pg.sc = 2; pg.si = 1; Split s; s.spec = spectrum (both, .09, 420); s.lane[0] = { { "Compressor" } }; s.lane[1] = { { "Distortion" }, { "Chorus" } }; s.lane[2] = { { "Reverb" } };
        page ("Splitter 1 - bands with their effects", pg, [&] (juce::Graphics& g) { splitter (g, s, 2); }); s.open = 1; page ("Splitter 2 - an effect opened from its band", pg, [&] (juce::Graphics& g) { splitter (g, s, 2, 2.4); });
    }
    if (what == "page-splitgif")
    {
        Frames f { out.getChildFile ("split") }; const int nf = 190; Split s; std::vector<float> sm_ (420, 0.0f); auto pg = usual(); pg.sc = 2; pg.si = 1;
        for (int i = 0; i < nf; ++i)
        {
            const d t = i / 25.0; s.lane[0] = { { "Compressor" } }; s.lane[1] = { { "Chorus" } }; s.lane[2] = {}; if (i > 88) s.lane[1] = { { "Distortion" }, { "Chorus" } }; const d nt = std::fmod (t, 1.9); auto now = spectrum (both, .02 + nt, 420); for (size_t k = 0; k < sm_.size(); ++k) sm_[k] = juce::jmax (now[k], sm_[k] - .045f); s.spec = sm_; s.f1 = i < 28 ? 150 : 150 * pow (2.0, .9 * sm (cl ((i - 28) / 26.0)) * (1 - 0 * i)); s.open = cl ((i - 104) / 7.0) * (1 - cl ((i - 172) / 7.0));
            auto im = canvas (1440, 456, .75); { juce::Graphics g (im); g.fillAll (juce::Colours::black); g.addTransform (juce::AffineTransform::translation (0, -532).scaled (.75f)); splitter (g, s, 2, t * 1.1);
                d cx = 720, cy = 890; if (i < 60) { cx = 34 + 1372 * fx (s.f1) + 3; cy = 772; } else { const d u = sm (cl ((i - 60) / 26.0)); const P a0 = pt (34 + 1372 * fx (s.f1) + 3, 772), b0 = pt (640, 860); cx = mix (a0.x, b0.x, u); cy = mix (a0.y, b0.y, u); if (i > 150) { const d w = sm (cl ((i - 150) / 18.0)); cx = mix (640, 1148, w); cy = mix (860, 622, w); } } cursor (g, cx, cy, 1.25); } f.add (im);
        }
    }
    if (what == "page-shapergif")
    {
        Frames f { out.getChildFile ("shaper") }; std::vector<Pt> v { { -1, -1, 0 }, { 0, 0, 0 }, { 1, 1, 0 } }; const int nf = 200; const float ox = 54, oy = 604; auto X = [&] (d x) { return ox + (x + 1) / 2 * 520; }; auto Y = [&] (d y) { return oy + 360 - (y + 1) / 2 * 360; };
        for (int i = 0; i < nf; ++i)
        {   // drag a point, add one, bend a line, add another
            const d t = i / 25.0; auto k = [&] (int a0, int b0) { return sm (cl ((d) (i - a0) / (b0 - a0))); }; v = { { -1, -1, 0 } }; int hot = -1; P cu = pt (X (.0), Y (.0));
            const P a1 = pt (mix (.5, .42, k (10, 40)), mix (.5, .96, k (10, 40))), a2 = pt (mix (-.5, -.35, k (62, 92)), mix (-.5, -.9, k (62, 92))); const d bend = .55 * k (108, 138), last = mix (1, .15, k (152, 182));
            if (i >= 58) v.push_back ({ a2.x, a2.y, bend }); else v.back().bend = 0; v.push_back ({ 0, 0, 0 }); v.push_back ({ a1.x, a1.y, 0 }); v.push_back ({ 1, last, 0 });
            auto idx = [&] (d x) { for (size_t q = 0; q < v.size(); ++q) if (abs (v[q].x - x) < 1e-6) return (int) q; return -1; }; auto go = [&] (P f0, P t0, int s0, int s1) { const d u = k (s0, s1); return pt (mix (X (f0.x), X (t0.x), u), mix (Y (f0.y), Y (t0.y), u)); };
            if (i < 44) { hot = idx (a1.x); cu = go (a1, a1, 0, 1); } else if (i < 60) cu = go (a1, pt (-.5, -.5), 44, 58); else if (i < 95) { hot = idx (a2.x); cu = go (a2, a2, 0, 1); } else if (i < 142) { const d mxx = a2.x / 2; const P m = pt (mxx, curveAt (v, mxx)); cu = i < 108 ? go (a2, m, 95, 107) : go (m, m, 0, 1); } else { const d mxx = a2.x / 2; hot = i >= 152 ? idx (1) : -1; cu = i < 152 ? go (pt (mxx, curveAt (v, mxx)), pt (1, last), 142, 151) : go (pt (1, last), pt (1, last), 0, 1); }
            auto im = canvas (1440, 456, .75); { juce::Graphics g (im); g.fillAll (juce::Colours::black); g.addTransform (juce::AffineTransform::translation (0, -532).scaled (.75f)); waveshaper (g, v, 0, hot, .0, .35 + .6 * exp (-2.2 * std::fmod (t, 1.6))); cursor (g, cu.x + 3, cu.y + 3, 1.25); } f.add (im);
        }
    }
    if (what == "page-inst")
    {
        auto glyph = [] (juce::Graphics& g, d x, d y, int k, juce::Colour c) { g.setColour (c); auto bar = [&] (d x0, d y0, d w, d al = 1) { g.setColour (c.withMultipliedAlpha ((float) al)); g.fillRoundedRectangle ((float) (x + x0), (float) (y + y0), (float) w, 4.6f, 2.3f); };
            if (k == 0) { bar (0, 0, 40); bar (0, 8, 40, .75); bar (0, 16, 40, .5); } else if (k == 1) { bar (0, 8, 17); bar (22, 8, 18, .75); } else { bar (0, 15, 18); bar (22, 1, 18, .9); juce::Path q; q.startNewSubPath ((float) x + 15, (float) y + 17); q.cubicTo ((float) x + 22, (float) y + 17, (float) x + 17, (float) y + 3.5f, (float) x + 25, (float) y + 3.5f); g.setColour (c.withMultipliedAlpha (.75f)); g.strokePath (q, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } };
        auto words = [] (juce::Graphics& g, d x, d y, std::initializer_list<const char*> w, int on, d size, d gap) { int i = 0; for (auto* t : w) { const float ww = wordW (t, bf (size, true)); word (g, t, R ((float) x, (float) y, ww + 3, 26), bf (size, true), i == on ? lit (cC) : W (.48)); x += ww + gap; ++i; } return x; };
        auto cap = [] (juce::Graphics& g, d x, d y, const char* t) { word (g, t, R ((float) x, (float) y, 200, 16), bf (12), W (.55)); };
        auto bar = [&] (juce::Graphics& g, d y, bool inst)
        {
            g.setColour (juce::Colour (0xff101012)); g.fillRoundedRectangle (R (26, (float) y - 17, 190, 34), 8); word (g, "Sound Stitch 01", R (26, (float) y - 17, 190, 34), bf (14, true), W (.95), M); word (g, "Auto", R (232, (float) y - 12, 44, 24), bf (13, true), W (.45));
            if (inst) fader (g, R (330, (float) y - 23, 300, 44), "Output", "-0.8 dB", .78, cC); else { word (g, "A", R (318, (float) y - 5, 12, 18), bf (11.5), cA); fader (g, R (336, (float) y - 23, 250, 44), "Balance", "50 / 50", .5, cA); g.setColour (cB); g.fillRoundedRectangle (R (468, (float) y + 3, 118, 2.2f), 1.1f); word (g, "B", R (594, (float) y - 5, 12, 18), bf (11.5), cB); fader (g, R (636, (float) y - 23, 190, 44), "Output", "-0.8 dB", .78, cC); }
            words (g, inst ? 700 : 868, y - 13, { "Soft clip", "Normalize", "Off" }, 2, 15.5, 24); nightui::drawIcon (g, R (inst ? 1052.0f : 1104.0f, (float) y - 17, 34, 34), nightui::dragDaw, W (.9), 0); word (g, "Drag to DAW", R (inst ? 1092.0f : 1144.0f, (float) y - 12, 100, 24), bf (14, true), W (.95)); nightui::drawIcon (g, R (1268, (float) y - 17, 66, 34), nightui::exportLong, lit (cC), 0); word (g, "Export", R (1344, (float) y - 12, 70, 24), bf (14, true), lit (cC));
        };
        for (int v = 0; v < 2; ++v)
        {
            auto im = canvas (1440, 272, 2); juce::Graphics g (im); g.fillAll (juce::Colour (0xff030304)); g.addTransform (juce::AffineTransform::scale (2.0f));
            const char* vn[] { "Poly", "Mono", "Legato" }; d x = 34;
            if (v == 0) { cap (g, 34, 12, "Voices"); for (int k = 0; k < 3; ++k) { const auto c = k == 1 ? lit (cC) : W (.48); glyph (g, x, 38, k, c); word (g, vn[k], R ((float) x, 66, 90, 28), bf (19, true), c); x += k == 0 ? 92 : 94; } }
            else { cap (g, 34, 12, "Voices"); for (int k = 0; k < 3; ++k) { const auto c = k == 1 ? lit (cC) : W (.48); glyph (g, 34, 45 + k * 44, k, c); word (g, vn[k], R (90, 38.0f + k * 44, 120, 34), bf (24, true), c); } }
            const d L0 = v == 0 ? 350 : 256; const char* en[] { "Attack", "Decay", "Sustain", "Release" }; const char* ev[] { "0.0 ms", "0.0 ms", "100 %", "30.0 ms" }; const d ef[] { .02, .02, .98, .22 }; cap (g, L0, 12, "Envelope"); const d fw = v == 0 ? 126 : 138; for (int k = 0; k < 4; ++k) fader (g, R ((float) (L0 + k * (fw + 16)), 38, (float) fw, 44), en[k], ev[k], ef[k], cC);
            const d R0 = v == 0 ? 956 : 908; cap (g, R0, 12, "After the note"); words (g, R0, 42, { "Cut", "Ring out" }, 1, 17, 22);
            const d P0 = 1290; fader (g, R ((float) P0, 38, 116, 44), "Pitch bend", juce::String::fromUTF8 ("\xc2\xb1""2 st"), .06, cC);
            const d y2 = v == 0 ? 116 : 104; const d G0 = v == 0 ? 34 : 256; fader (g, R ((float) G0, (float) y2 + 18, v == 0 ? 160.0f : 176.0f, 44), "Glide", "off", .02, cC); words (g, G0 + (v == 0 ? 178 : 194), y2 + 32, { "Always", "Legato" }, 0, 13, 14);
            const d S0 = v == 0 ? 350 : 604; cap (g, S0, y2, "Slide / MPE"); words (g, S0, y2 + 26, { "Off", "Slide", "MPE" }, 0, 17, 22);
            cap (g, R0, y2, "Tuning"); const d e = words (g, R0, y2 + 26, { "Auto", "Percussive", "As loaded" }, 0, 15.5, 20); word (g, "Tune to C", R ((float) e + 14, (float) y2 + 26, 80, 26), bf (15.5, true), W (.95)); chevron (g, e + 14 + wordW ("Tune to C", bf (15.5, true)) + 16, y2 + 39, W (.8));
            bar (g, 232, true); savePng (im, out.getChildFile ("Instrument " + juce::String (v + 1) + (v ? " - voices stacked.png" : " - voices on top.png")));
        }
        { auto im = canvas (1440, 84, 2); juce::Graphics g (im); g.fillAll (juce::Colour (0xff030304)); g.addTransform (juce::AffineTransform::scale (2.0f)); bar (g, 42, false); savePng (im, out.getChildFile ("Stitch bottom bar - tuning moved away.png")); }
    }
    if (what == "page-inst2")
    {
        const char* nm[] { "One line, no titles", "Voices stacked in the corner", "The envelope as one small drawing", "Small knobs", "Two thin lines", "Voices on a soft plate" }; auto im = canvas (1440, 1140, 2); juce::Graphics g (im); g.fillAll (juce::Colour (0xff030304)); g.addTransform (juce::AffineTransform::scale (2.0f)); float y = 8;
        for (int v = 0; v < 6; ++v) { word (g, juce::String (v + 1) + "   " + nm[v], R (34, y, 500, 22), bf (13, true), juce::Colour (0xfff0c35a)); juce::Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (0, y + 26)); const int h = strip (g, v); instBar (g, h + 34); y += h + 34 + 30 + 26 + 10; g.setColour (W (.10)); g.fillRect (0.0f, (float) h + 68, 1440.0f, 1.0f); }
        std::cout << "height " << y << std::endl; savePng (im.getClippedImage ({ 0, 0, 2880, juce::jmin (2280, (int) (2 * y)) }), out.getChildFile ("Instrument - six shorter versions.png"));
    }
    if (what == "page-thirds")
    {   // three areas of the same height; in the editor three of the same width. Few knobs: on the left. Many: underneath, the two pictures the same size
        const float A = 62, H = 304, B = A + H + 8, C0 = B + H + 4; auto pg = usual(); pg.sc = 0; pg.si = 0; const juce::StringArray dm { "Tube", "Hard", "Diode", "Fold", "Rectify" };
        { auto im = start(); { On o (im, 2); auto& g = o.g; header (g); soundStrip (g, A, H); chainsAt (g, pg, B); title (g, "Distortion", 0, dm, 0, C0); const float y = C0 + 44, h = 996 - 12 - y, w = 445; knob (g, 96, y + h / 2, 30, "Drive", "60%", .6, cA, 1); knob (g, 246, y + h / 2, 25, "Tone", "9.0 kHz", .8, cA); knob (g, 386, y + h / 2, 25, "Mix", "70%", .7, cA); inBox (g, R (34 + w + 18, y, w, h), cA, [] { distortion ({ 0, .6, .95, .7, 2.4 }); }); beforeAfter (g, R (34 + 2 * (w + 18), y, w, h), "Distortion", { .6f, 9000, .7f }, 0, kick, cA, .1); } savePng (im, out.getChildFile ("FX page - equal thirds.png")); }
        pg.sc = 2; pg.si = 2;
        { auto im = start(); { On o (im, 2); auto& g = o.g; header (g); soundStrip (g, A, H); chainsAt (g, pg, B); title (g, "Reverb", 2, { "Room", "Hall", "Plate", "Space" }, 1, C0); const float y = C0 + 42, h = 150, w = 677; inBox (g, R (34, y, w, h), cC, [] { poolFloor (150, .9, .85, .25); }); beforeAfter (g, R (34 + w + 18, y, w, h), "Reverb", { .9f, 1.0f, .5f }, 1, shot, cC, 1.6);
            const std::vector<K> ks { { "Mix", "50%", .5, true }, { "Decay", "4.2 s", .62 }, { "Size", "70%", .7 }, { "Pre-delay", "1/32", .2, false, true }, { "Diffusion", "80%", .8 }, { "Movement", "25%", .25 }, { "Low cut", "120 Hz", .28 }, { "High cut", "9.0 kHz", .8 } }; for (size_t i = 0; i < ks.size(); ++i) { const d cx = 94 + i * 128.0, cy = y + h + 53; knob (g, cx, cy, 17, ks[i].n, ks[i].t, ks[i].v, cC, ks[i].main ? 1 : 0); if (ks[i].caret) chevron (g, cx + wordW (ks[i].t, bf (13, true)) / 2 + 11, cy + 17 * 1.75 + 9, W (.7)); } word (g, "Freeze", R (1110, y + h + 41, 70, 24), bf (14, true), W (.5)); word (g, "Play out after the note", R (1200, y + h + 41, 206, 24), bf (14, true), lit (cC), Rt); } savePng (im, out.getChildFile ("Reverb - knobs underneath.png")); }
        pg.sc = 2; pg.si = 1; Split s; s.spec = spectrum (both, .09, 420); s.lane[0] = { { "Compressor" } }; s.lane[1] = { { "Distortion" }, { "Chorus" } }; s.lane[2] = { { "Reverb" } };
        { auto im = start(); { On o (im, 2); auto& g = o.g; header (g); soundStrip (g, 62, 118); chainsAt (g, pg, 190); splitter (g, s, 2); } savePng (im, out.getChildFile ("Splitter - the sound folds up to make room.png")); }
    }
    if (what == "page-insticon")
    {   // the bars keep moving; behind them three blocks fade in one after the other, as on the FX icon
        Frames f { out.getChildFile ("insticon") }; const int nf = 100; const char* nm[] { "1  Three blocks behind the bars", "2  Each bar leaves three blocks", "3  Three echoes behind" };
        for (int i = 0; i < nf; ++i)
        {
            const d t = (d) i / nf; auto im = canvas (1200, 380, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black);
            auto draw = [&] (int v, d x, d y, d s, juce::Colour c)
            {
                auto h = [&] (int b, d tt) { return .34 + .30 * (.5 + .5 * sin (TAU * (2 * tt + b * .23))) + .26 * hs (b + 3); }; auto fade = [&] (int k) { const d u = fr (2 * t - k * .16); return sm (cl (u / .18)) * (1 - sm (cl ((u - .55) / .3))); };
                auto rr = [&] (d x0, d y0, d w, d hh, d al, bool white = false) { g.setColour ((white ? juce::Colours::white : c).withMultipliedAlpha ((float) cl (al))); g.fillRoundedRectangle ((float) (x + x0 * s), (float) (y + y0 * s), (float) (w * s), (float) (hh * s), (float) (.045 * s)); };
                if (v == 0) for (int k = 0; k < 3; ++k) rr (-.02, .70 - k * .34, 1.04, .26, .34 * fade (k)); if (v == 1) for (int b = 0; b < 4; ++b) for (int k = 0; k < 3; ++k) rr (.02 + b * .26, .70 - k * .34, .18, .26, .42 * fade (k) * (1 - .12 * b)); if (v == 2) for (int k = 3; k >= 1; --k) for (int b = 0; b < 4; ++b) { const d hh = h (b, t - k * .035); rr (.02 + b * .26 + k * .045, .98 - hh - k * .07, .18, hh, .34 * fade (3 - k) * (1.1 - .25 * k)); }
                for (int b = 0; b < 4; ++b) { const d hh = h (b, t); if (v) { g.setColour (juce::Colours::black.withAlpha (.0f)); } rr (.02 + b * .26, .98 - hh, .18, hh, 1); }
            };
            for (int v = 0; v < 3; ++v) { const d x = 40 + v * 390; draw (v, x + 85, 40, 150, cC.brighter (.25f)); draw (v, x + 76, 262, 30, cC.brighter (.25f)); word (g, "Instrument", R ((float) x + 120, 264, 140, 28), bf (17, true), lit (cC)); word (g, nm[v], R ((float) x, 326, 330, 24), bf (14, true), W (.75), M); } f.add (im);
        }
    }
    if (what == "page-swapgif")
    {   // picking an effect up and dropping it somewhere else; then right-click, Replace
        Frames f { out.getChildFile ("swap") }; const int nf = 220; const d x0 = 44, y0 = 40, st = 46, w = 440; std::vector<Row> rs { { "Distortion", "Tube" }, { "Clipper", "Soft" }, { "Chorus", "Classic" }, { "Reverb", "Hall" } }; std::vector<d> y (4, 0); for (int i = 0; i < 4; ++i) y[(size_t) i] = y0 + i * st; juce::String third = "Chorus";
        for (int i = 0; i < nf; ++i)
        {
            auto k = [&] (int a0, int b0) { return sm (cl ((d) (i - a0) / (b0 - a0))); }; const d lift = k (14, 20) * (1 - k (78, 85)); const d drag = i < 20 ? 0 : 2.12 * k (24, 62) - .12 * k (62, 72); std::vector<int> order; const int at = juce::jlimit (0, 3, juce::roundToInt (drag));   // where it would land now
            for (int q = 1; q < 4; ++q) order.push_back (q); order.insert (order.begin() + at, 0); for (int s = 0; s < 4; ++s) { const int e = order[(size_t) s]; const d want = e == 0 && lift > 0 ? y0 + drag * st : y0 + s * st; y[(size_t) e] += (want - y[(size_t) e]) * (e == 0 && i < 78 ? 1 : .34); }
            if (i > 196) rs[1] = { "Saturation", "Tape" };
            auto im = canvas (1000, 330, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black);
            for (int e = 1; e < 4; ++e) row (g, x0, y[(size_t) e], w, rs[(size_t) e], cC, false, 0, e == 1 && i > 190 && i < 204 ? .3 + .7 * abs ((i - 197) / 7.0) : 1); if (lift > .02) { g.setColour (cC.withAlpha ((float) (.10 * lift))); g.fillRoundedRectangle (R ((float) x0 - 2, (float) (y0 + at * st - 19), (float) w + 4, 38), 9); } row (g, x0, y[0], w, rs[0], cC, i < 90, lift);
            const d mo = k (108, 113) * (1 - k (188, 193)), lo = k (138, 144) * (1 - k (188, 193)); const char* it[] { "Replace", "Duplicate", "Move up", "Move down", "Remove" };
            if (mo > .02) { g.beginTransparencyLayer ((float) mo); const R m (250, 58, 168, 178); juce::DropShadow (juce::Colours::black, 24, { 0, 8 }).drawForRectangle (g, m.toNearestInt()); g.setColour (juce::Colour (0xff131318)); g.fillRoundedRectangle (m, 11); for (int q = 0; q < 5; ++q) { word (g, it[q], R (m.getX() + 18, m.getY() + 11 + q * 32, 130, 28), bf (15, true), q == 0 && i > 122 ? lit (cC) : W (.9)); } chevron (g, 0, 0, juce::Colours::transparentBlack); { juce::Path c; c.startNewSubPath (m.getRight() - 22, m.getY() + 20); c.lineTo (m.getRight() - 17, m.getY() + 25); c.lineTo (m.getRight() - 22, m.getY() + 30); g.setColour (i > 122 ? lit (cC) : W (.6)); g.strokePath (c, juce::PathStrokeType (1.6f)); } g.endTransparencyLayer(); }
            if (lo > .02) { g.beginTransparencyLayer ((float) lo); const R m (426, 20, 540, 290); juce::DropShadow (juce::Colours::black, 24, { 0, 8 }).drawForRectangle (g, m.toNearestInt()); g.setColour (juce::Colour (0xff131318)); g.fillRoundedRectangle (m, 11); int q = 0; for (auto& e : ss::effectList()) { if (e.name.startsWith ("Splitter")) continue; const float X = m.getX() + 20 + (q % 3) * 174, Y = m.getY() + 30 + (q / 3) * 46; const bool h = e.name == "Saturation" && i > 166; icon (g, X + 12, Y, 24, e.name, h ? lit (cC) : W (.85)); word (g, e.name == "Hyper / Dimension" ? juce::String ("Hyper / Dim.") : e.name, R (X + 34, Y - 12, 134, 24), bf (14.5, true), h ? lit (cC) : W (.92)); ++q; } g.endTransparencyLayer(); }
            P c = pt (x0 + w - 13, y[0]); if (i > 84) { const P p1 = pt (252, y0 + 0 * st), p2 = pt (300, 84), p3 = pt (490 + 174, 50); const d u1 = k (86, 104), u2 = k (114, 124), u3 = k (146, 166); c = pt (mix (mix (mix (x0 + w - 13, p1.x, u1), p2.x, u2), p3.x, u3), mix (mix (mix (y[0], p1.y, u1), p2.y, u2), p3.y, u3)); } cursor (g, c.x, c.y, 1.15); f.add (im);
        }
    }
    return 0;
}
}
