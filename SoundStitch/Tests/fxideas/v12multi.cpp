// Multiband with the controls Thomas is used to (depth, time, gains, upward and downward, three bands), in our own look; and Utility: only the knobs, larger
#include "v12.h"
namespace v12
{
using namespace ss::ui;
namespace
{
juce::String pct (d x) { return juce::String (juce::roundToInt (x * 100)) + "%"; } juce::String dbs (d x) { return (x > .04 ? "+" : "") + juce::String (abs (x) < .05 ? 0.0 : x, 1) + " dB"; }
struct MB { d depth = 1, time = .5, in = .5, out = .5, up = 1, down = 1, gain[3] { .5, .5, .5 }, lo[3] { .36, .36, .36 }, hi[3] { .62, .62, .62 }; int hot = -1; };
const char* bandName[] { "High", "Mid", "Low" }; const char* bandHz[] { "2.5 kHz +", "120 Hz - 2.5 kHz", "0 - 120 Hz" };
juce::Colour tint (int b) { const auto c = cC; return b == 1 ? c : c.withRotatedHue (b == 2 ? -.115f : .115f).brighter (b == 2 ? .05f : .12f); }
d level (int b, int id) { const d per[] { 13, 26, 52 }, fall[] { 3.4, 2.1, 1.3 }; const d k = id / per[b]; const int hit = (int) floor (k); const d top = b == 0 ? (hit % 4 == 2 ? .92 : .55 + .12 * hs (hit)) : b == 1 ? (hit % 2 ? .95 : .66) : .98; return cl (top - fr (k) * .20 * fall[b] - .05 * hs (id + b * 99)); }   // 0..1, in dB from the floor to the top
struct Out { d raw, res; }; 
Out react (const MB& m, int b, int id)
{
    const d per[] { 13, 26, 52 }, in = (m.in - .5) * .55, e = cl (level (b, id) + in), age = fr (id / per[b]) * per[b], late = 1 - exp (-(age + 1.2) / mix (.4, 9, m.time * m.time)); d r = e;
    if (e > m.hi[b]) r = m.hi[b] + (e - m.hi[b]) * (1 - .90 * m.depth * m.down * late); if (e < m.lo[b] && e > .02) r = m.lo[b] - (m.lo[b] - e) * (1 - .80 * m.depth * m.up * late); return { e, cl (r + (m.gain[b] - .5) * .55 + (m.out - .5) * .55, .01, 1) };
}
// the band as a moving wave: over the outer line it is held down, under the inner line it is lifted up
void waveBand (juce::Graphics& g, R r, const MB& m, int b, d T, bool lines, bool handles = false)
{
    const auto c = tint (b).brighter (.12f); const d H = r.getHeight() / 2 - 3, cy = r.getCentreY(), pitch = 5; const d s = T * 26; const int n = (int) (r.getWidth() / pitch) + 2, fl = (int) floor (s); juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (r.toNearestInt());
    auto col1 = [&] (d x, d y0, d y1, juce::Colour q, d w) { g.setColour (q); g.fillRoundedRectangle ((float) (x - w / 2), (float) y0, (float) w, (float) mx (1, y1 - y0), (float) (w / 2)); };
    for (int i = 0; i < n; ++i)
    {
        const d x = r.getX() + (i - fr (s)) * pitch; const auto o = react (m, b, i + fl); const d a0 = o.raw * H, a1 = o.res * H; const bool held = o.raw > m.hi[b], lifted = o.raw < m.lo[b] && o.raw > .02;
        if (a0 > a1 + 1) for (int q = -1; q <= 1; q += 2) col1 (x, cy + (q > 0 ? a1 : -a0), cy + (q > 0 ? a0 : -a1), W (.20), 1.6);   // what was pressed away
        col1 (x, cy - a1, cy + a1, c.withAlpha (held ? .95f : lifted ? .50f : .68f), 2.3);
        if (lifted && a1 > a0 + 1) for (int q = -1; q <= 1; q += 2) col1 (x, cy + (q > 0 ? a0 : -a1), cy + (q > 0 ? a1 : -a0), c.brighter (.7f).withAlpha ((float) (.35 + .55 * m.up * m.depth)), 2.3); if (held) for (int q = -1; q <= 1; q += 2) col1 (x, cy + (q > 0 ? a1 - 3 : -a1), cy + (q > 0 ? a1 : -a1 + 3), W(), 2.5);
    }
    if (lines) for (int q = -1; q <= 1; q += 2)
    {
        g.setColour (W (.95)); g.fillRect (r.getX(), (float) (cy + q * m.hi[b] * H) - .7f, r.getWidth(), 1.4f); const float y = (float) (cy + q * m.lo[b] * H); g.setColour (c.brighter (.5f).withAlpha (.9f)); for (float x = r.getX(); x < r.getRight(); x += 10) g.fillRect (x, y - .6f, 5.0f, 1.2f);
        if (handles) { g.setColour (W()); g.fillEllipse (R (9, 9).withCentre (pt (r.getRight() - 16, cy + q * m.hi[b] * H))); g.setColour (c.brighter (.5f)); g.fillEllipse (R (9, 9).withCentre (pt (r.getRight() - 34, y))); }
    }
}
// the band as one row of ticks: quiet on the left (lifted), loud on the right (held down), and where the sound is now
void ticks (juce::Graphics& g, R r, const MB& m, int b, d T)
{
    const auto c = tint (b).brighter (.12f); const int n = (int) (r.getWidth() / 5); const auto o = react (m, b, (int) (T * 26) + 40); const d y = r.getCentreY();
    for (int i = 0; i < n; ++i) { const d u = (i + .5) / n; const bool lo = u < m.lo[b], hi = u > m.hi[b]; const d deep = lo ? (m.lo[b] - u) / m.lo[b] * m.up * m.depth : hi ? (u - m.hi[b]) / (1 - m.hi[b]) * m.down * m.depth : 0, h = (lo || hi ? 9 + 11 * deep : 5) * r.getHeight() / 44, on = exp (-pow ((u - o.raw) / .05, 2)); g.setColour ((hi ? juce::Colours::white : c).withAlpha ((float) cl ((lo ? .30 + .35 * deep : hi ? .24 + .30 * deep : .16) + .75 * on))); g.fillRoundedRectangle ((float) (r.getX() + u * r.getWidth()) - 1.2f, (float) (y - h), 2.4f, (float) (2 * h), 1.2f); }
    const float x = r.getX() + (float) o.raw * r.getWidth(), x2 = r.getX() + (float) o.res * r.getWidth(); g.setColour (W (.35)); g.fillRect (juce::jmin (x, x2), (float) y - .7f, abs (x2 - x), 1.4f); g.setColour (W()); g.fillRoundedRectangle (x - 1.6f, r.getY() - 1, 3.2f, r.getHeight() + 2, 1.6f); g.setColour (c.brighter (.6f)); g.fillEllipse (R (8, 8).withCentre (pt (x2, y)));
}
struct Kd { const char* n; juce::String t; d v; };
std::vector<Kd> main6 (const MB& m) { return { { "Depth", pct (m.depth), m.depth }, { "Time", pct (m.time * 2), m.time }, { "In", dbs ((m.in - .5) * 48), m.in }, { "Out", dbs ((m.out - .5) * 48), m.out }, { "Upward", pct (m.up * 2 > 2 ? 2 : m.up), m.up }, { "Downward", pct (m.down), m.down } }; }
void head (juce::Graphics& g, const juce::String& type, d y, const juce::StringArray& modes, int mode)
{
    fxart::drawIcon (g, R (33, 33).withCentre (pt (52, y + 20)), type, lit (cC)); word (g, type, R (84, (float) y, 420, 40), hf (27), lit (cC)); float x = 1406; word (g, "On", R (x - 30, (float) y, 30, 40), bf (14, true), lit (cC), Rt); x -= 74;
    for (int i = modes.size(); --i >= 0;) { const float w = wordW (modes[i], bf (14, true)); word (g, modes[i], R (x - w, (float) y, w + 2, 40), bf (14, true), i == mode ? lit (cC) : W (.45)); x -= w + 26; }
}
juce::String change (const MB& m, int b, d T) { const auto o = react (m, b, (int) (T * 26) + 40); return dbs ((o.res - o.raw) * 48); }
// 1: the lines are in the bands
void layoutOne (juce::Graphics& g, d y, const MB& m, d T)
{
    head (g, "Multiband", y, { "OTT", "Gentle" }, 0); const auto k = main6 (m); for (int i = 0; i < 6; ++i) knob (g, 88 + (i % 4) * 108 + (i > 3 ? 108 : 0), y + 104 + (i / 4) * 130, 20, k[(size_t) i].n, k[(size_t) i].t, k[(size_t) i].v, cC, m.hot == i);
    const float X = 500, w = 720, h = 80; for (int b = 0; b < 3; ++b)
    {
        const float Y = (float) y + 46 + b * (h + 7); const R r (X, Y, w, h); g.setColour (boxC); g.fillRoundedRectangle (r, 12); { juce::Graphics::ScopedSaveState s (g); juce::Path q; q.addRoundedRectangle (r, 12); g.reduceClipRegion (q); waveBand (g, r, m, b, T, true, true); }
        word (g, bandName[b], R (X + w + 22, Y + 12, 60, 24), bf (17, true), tint (b).brighter (.2f)); word (g, change (m, b, T), R (X + w + 22, Y + 40, 90, 22), bf (14, true), W (.92)); nightui::drawKnob (g, pt (1356, Y + h / 2 - 6), 17, (float) m.gain[b], tint (b), m.hot == 6 + b ? 1.0f : 0, (float) (PI * 1.25), (float) (PI * 2.75)); word (g, dbs ((m.gain[b] - .5) * 24), R (1306, Y + h - 20, 100, 16), bf (12, true), W (.8), M);
    }
}
// 2: knobs, the bands as rows of ticks, the animation: a third each
void layoutTwo (juce::Graphics& g, d y, const MB& m, d T)
{
    head (g, "Multiband", y, { "OTT", "Gentle" }, 0); const auto k = main6 (m); for (int i = 0; i < 6; ++i) knob (g, 100 + (i % 3) * 144, y + 104 + (i / 3) * 130, 21, k[(size_t) (i == 0 ? 0 : i == 1 ? 1 : i == 2 ? 4 : i == 3 ? 2 : i == 4 ? 3 : 5)].n, k[(size_t) (i == 0 ? 0 : i == 1 ? 1 : i == 2 ? 4 : i == 3 ? 2 : i == 4 ? 3 : 5)].t, k[(size_t) (i == 0 ? 0 : i == 1 ? 1 : i == 2 ? 4 : i == 3 ? 2 : i == 4 ? 3 : 5)].v, cC);
    for (int b = 0; b < 3; ++b) { const float Y = (float) y + 48 + b * 86; word (g, bandName[b], R (500, Y, 50, 20), bf (15, true), tint (b).brighter (.2f)); word (g, bandHz[b], R (552, Y, 130, 20), bf (12), W (.45)); word (g, change (m, b, T), R (780, Y, 60, 20), bf (13, true), W (.92), Rt); ticks (g, R (500, Y + 26, 340, 38), m, b, T); nightui::drawKnob (g, pt (896, Y + 34), 17, (float) m.gain[b], tint (b), 0, (float) (PI * 1.25), (float) (PI * 2.75)); word (g, dbs ((m.gain[b] - .5) * 24), R (846, Y + 62, 100, 16), bf (12, true), W (.8), M); }
    const R r (960, (float) y + 44, 446, 256); g.setColour (boxC); g.fillRoundedRectangle (r, 14); juce::Graphics::ScopedSaveState s (g); juce::Path q; q.addRoundedRectangle (r, 14); g.reduceClipRegion (q); for (int b = 0; b < 3; ++b) waveBand (g, R (r.getX(), r.getY() + 5 + b * 82.5f, r.getWidth(), 80), m, b, T, true);
}
// the one he put together: the six knobs three across and two down, the three bands with their lines, a gain knob beside each
void layoutPick (juce::Graphics& g, d y, const MB& m, d T)
{
    head (g, "Multiband", y, { "OTT", "Gentle" }, 0); const auto k = main6 (m); const int od[] { 0, 1, 4, 2, 3, 5 }; for (int i = 0; i < 6; ++i) knob (g, 100 + (i % 3) * 140, y + 104 + (i / 3) * 130, 21, k[(size_t) od[i]].n, k[(size_t) od[i]].t, k[(size_t) od[i]].v, cC, m.hot == od[i]);
    const float X = 510, w = 760, h = 80; for (int b = 0; b < 3; ++b)
    {
        const float Y = (float) y + 46 + b * (h + 7); const R r (X, Y, w, h); g.setColour (boxC); g.fillRoundedRectangle (r, 12); { juce::Graphics::ScopedSaveState s (g); juce::Path q; q.addRoundedRectangle (r, 12); g.reduceClipRegion (q); waveBand (g, r, m, b, T, true, true); }
        nightui::drawKnob (g, pt (1312, Y + h / 2), 19, (float) m.gain[b], tint (b), m.hot == 6 + b ? 1.0f : 0, (float) (PI * 1.25), (float) (PI * 2.75)); word (g, bandName[b], R (1348, Y + h / 2 - 21, 70, 20), bf (15, true), tint (b).brighter (.2f)); word (g, dbs ((m.gain[b] - .5) * 24), R (1348, Y + h / 2 + 1, 80, 20), bf (13, true), W (.92));
    }
}
// 3: low, mid and high beside each other, each with its own gain; the rest of the knobs in one row
void layoutThree (juce::Graphics& g, d y, const MB& m, d T)
{
    head (g, "Multiband", y, { "OTT", "Gentle" }, 0); const float w = 445; for (int q = 0; q < 3; ++q)
    {
        const int b = 2 - q; const R r (34 + q * (w + 18), (float) y + 68, w, 126); g.setColour (boxC); g.fillRoundedRectangle (r, 14); { juce::Graphics::ScopedSaveState s (g); juce::Path c; c.addRoundedRectangle (r, 14); g.reduceClipRegion (c); waveBand (g, r, m, b, T, true, true); }
        word (g, bandName[b], R (r.getX() + 2, r.getY() - 25, 60, 20), bf (15, true), tint (b).brighter (.2f)); word (g, change (m, b, T), R (r.getRight() - 90, r.getY() - 25, 88, 20), bf (13, true), W (.92), Rt);
    }
    const auto k = main6 (m); for (int i = 0; i < 6; ++i) knob (g, 88 + i * 122, y + 250, 18, k[(size_t) i].n, k[(size_t) i].t, k[(size_t) i].v, cC); for (int q = 0; q < 3; ++q) { const int b = 2 - q; knob (g, 1000 + q * 150, y + 250, 18, juce::String (bandName[b]) + " gain", dbs ((m.gain[b] - .5) * 24), m.gain[b], tint (b)); }
}
// ---- Utility ----
void flip (juce::Graphics& g, d x, d y, const char* side, bool on, d s = 1)
{
    const auto c = on ? lit (cC) : W (.55); juce::Path q; for (int i = 0; i <= 40; ++i) { const d u = i / 40.0; const P z = pt (x + (u - .5) * 46 * s, y + (on ? 1 : -1) * 11 * s * sin (TAU * u)); i ? q.lineTo (z) : q.startNewSubPath (z); } g.setColour (c); g.strokePath (q, juce::PathStrokeType ((float) (2.2 * s), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (W (.18)); g.fillRect ((float) (x - 23 * s), (float) y - .5f, (float) (46 * s), 1.0f);
    word (g, side, R (120, 18).withCentre (pt (x, y - 11 * s - 24)), bf (13), W (.6), M); word (g, on ? "Flipped" : "Normal", R (120, 18).withCentre (pt (x, y + 11 * s + 24)), bf (13, true), on ? lit (cC) : W (.92), M);
}
}
int multis (const juce::File& out, const juce::String& what)
{
    auto paper = [] (juce::Graphics& g, d sc) { g.fillAll (juce::Colour (0xff030304)); g.addTransform (juce::AffineTransform::scale ((float) sc)); };
    if (what == "multi-page")
    {
        auto im = canvas (1440, 1050, 2); { juce::Graphics g (im); paper (g, 2); MB m; m.gain[1] = .6; m.lo[2] = .30; m.hi[0] = .55; const char* nm[] { "1", "2", "3" }; for (int k = 0; k < 3; ++k) { const d y = 34 + k * 346; word (g, nm[k], R (4, (float) y + 8, 26, 24), bf (15, true), W (.5), M); if (k == 0) layoutOne (g, y, m, 3.1); if (k == 1) layoutTwo (g, y, m, 3.1); if (k == 2) layoutThree (g, y, m, 3.1); } } savePng (im, out.getChildFile ("Multiband - three layouts.png"));
    }
    if (what == "multi-pick") { auto im = canvas (1440, 330, 2); { juce::Graphics g (im); paper (g, 2); MB m; m.gain[1] = .6; m.lo[2] = .30; m.hi[0] = .55; layoutPick (g, 8, m, 3.1); } savePng (im, out.getChildFile ("Multiband - your layout.png")); }
    if (what == "multi-gif")
    {
        Frames f { out.getChildFile ("multi") }; const char* say[] { "Depth: how much of it all", "Time: how fast it reacts", "In: louder into it", "Out: louder out of it", "Upward: quiet parts are lifted", "Downward: loud parts are held", "High gain", "Mid gain", "Low gain" }; d T = 2; const int per = 44;
        for (int k = 0; k < 9; ++k) for (int i = 0; i < per; ++i)
        {
            MB m; m.time = .3; m.hot = k; d* at[] { &m.depth, &m.time, &m.in, &m.out, &m.up, &m.down, &m.gain[0], &m.gain[1], &m.gain[2] }; const d u = i / (d) per, io = mn (sm (cl (i / 7.0)), sm (cl ((per - i) / 7.0))), hump = sin (PI * u) * sin (PI * u); const bool fromFull = k == 0 || k == 4 || k == 5; *at[k] = fromFull ? 1 - hump : k == 1 ? mix (.3, .05 + .9 * hump, io) : .5 + .42 * hump; T += 1 / 25.0;
            auto im = canvas (1200, 270, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black); g.addTransform (juce::AffineTransform::scale (1200 / 1440.0f)); layoutPick (g, 6, m, T); word (g, say[k], R (510, 6, 420, 40), bf (17, true), W (.92)); f.add (im);
        }
    }
    if (what == "utility")
    {
        auto im = canvas (1440, 1080, 2); { juce::Graphics g (im); paper (g, 2); for (int k = 0; k < 3; ++k)
        {
            const d y = 34 + k * 352; word (g, juce::String (k + 1), R (4, (float) y + 8, 26, 24), bf (15, true), W (.5), M); head (g, "Utility", y, { "Stereo", "Mono" }, 0); struct U { const char* n; const char* t; d v; }; const U u[] { { "Gain", "0.0 dB", .5 }, { "Width", "100%", .5 }, { "Pan", "Centre", .5 }, { "High pass", "35 Hz", .10 }, { "Low pass", "Off", 1 }, { "Mono bass", "120 Hz", .46 }, { "Mix", "100%", 1 } };
            if (k == 0) { const int od[] { 0, 3, 4, 5, 1, 2, 6 }; for (int i = 0; i < 7; ++i) knob (g, 116 + i * 156, y + 176, i ? 32 : 38, u[od[i]].n, u[od[i]].t, u[od[i]].v, cC, i == 0); flip (g, 1236, y + 176, "Left", false); flip (g, 1346, y + 176, "Right", true); }   // one row, everything large
            if (k == 1) { const char* tt[] { "Level", "Filter", "Stereo", "Polarity" }; const float gx[] { 34, 358, 682, 1146 }; for (int i = 0; i < 4; ++i) word (g, tt[i], R (gx[i], (float) y + 58, 200, 24), bf (15, true), lit (cC)); auto K1 = [&] (d x, int i, d r, d hot = 0) { knob (g, x, y + 190, r, u[i].n, u[i].t, u[i].v, cC, hot); }; K1 (96, 0, 34, 1); K1 (236, 6, 30); K1 (420, 3, 30); K1 (560, 4, 30); K1 (744, 1, 30); K1 (884, 2, 30); K1 (1024, 5, 30); flip (g, 1204, y + 190, "Left", false, 1.15); flip (g, 1338, y + 190, "Right", true, 1.15); }   // in groups
            if (k == 2) { for (int i = 0; i < 4; ++i) { const int od[] { 0, 1, 2, 6 }; knob (g, 96 + i * 150, y + 178, i ? 30 : 36, u[od[i]].n, u[od[i]].t, u[od[i]].v, cC, i == 0); } const int fd[] { 3, 5, 4 }; const char* w3[] { "35 Hz", "120 Hz", "Off" }; const d at[] { .10, .46, 1 }; const R r (690, (float) y + 178, 440, 2); word (g, "20 Hz", R (690, (float) y + 200, 80, 18), bf (12), W (.45)); word (g, "20 kHz", R (1050, (float) y + 200, 80, 18), bf (12), W (.45), Rt); g.setColour (W (.14)); g.fillRoundedRectangle (r.expanded (0, 1), 2); g.setColour (cC); g.fillRoundedRectangle (R (r.getX() + (float) at[0] * r.getWidth(), r.getY() - 1, (float) (at[2] - at[0]) * r.getWidth(), 4), 2); g.setColour (W (.9)); g.fillRoundedRectangle (R (r.getX() + (float) at[0] * r.getWidth(), r.getY() - 1, (float) (at[1] - at[0]) * r.getWidth(), 4), 2);   // one line for all that has to do with pitch
                for (int i = 0; i < 3; ++i) { const float x = r.getX() + (float) at[i] * r.getWidth(); g.setColour (i == 1 ? juce::Colours::white : lit (cC)); g.fillEllipse (R (15, 15).withCentre (pt (x, r.getY() + 1))); const d ny = y + (i == 1 ? 118 : 118); word (g, u[fd[i]].n, R (110, 18).withCentre (pt (x, ny)), bf (13), W (.6), M); word (g, w3[i], R (110, 18).withCentre (pt (x, ny + 20)), bf (13, true), W (.92), M); } flip (g, 1236, y + 178, "Left", false, 1.1); flip (g, 1350, y + 178, "Right", true, 1.1); }
        } } savePng (im, out.getChildFile ("Utility - three layouts.png"));
    }
    return 0;
}
}
