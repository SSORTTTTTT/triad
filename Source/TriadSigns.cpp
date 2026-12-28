#include "TriadSigns.h"
#include "UiCommon.h"

namespace triad::signs
{
using P = juce::Point<float>; using R = juce::Rectangle<float>;
namespace
{
constexpr double tau = juce::MathConstants<double>::twoPi;
float mix (float a, float b, float t) { return a + (b - a) * t; }
float ease (float t) { t = juce::jlimit (0.0f, 1.0f, t); return t * t * (3.0f - 2.0f * t); }
}
float moundHeight (float x)
{
    // The line of a cubic (its foot, two handles, its top), looked up: height over -1..1.
    static const auto table = [] { std::array<float, 513> t {}; for (int i = 0; i <= 512; ++i) { const double a = -(double) i / 512.0; double lo = 0, hi = 1; for (int k = 0; k < 30; ++k) { const double z = (lo + hi) / 2, o = 1 - z, q = -o * o * o - 1.59 * o * o * z - 1.74 * o * z * z; (q < a ? lo : hi) = z; } const double z = lo, o = 1 - z; t[(size_t) i] = (float) (3 * o * z * z + z * z * z); } return t; }();
    const float a = std::abs (x) * 512.0f; if (a >= 512.0f) return 0.0f; const int i = (int) a; return mix (table[(size_t) i], table[(size_t) i + 1], a - (float) i);
}
void drawMounds (juce::Graphics& g, R area, const std::vector<Mound>& mounds)
{
    const float scale = juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); const int w = (int) std::ceil (area.getWidth() * scale), h = (int) std::ceil (area.getHeight() * scale); if (w < 2 || h < 2 || w * h > 12000000) return;
    juce::Image im (juce::Image::ARGB, w, h, true);
    {
        const juce::Image::BitmapData data (im, juce::Image::BitmapData::writeOnly); const float base = (float) h;
        struct Now { float r, g, b, y, high, top, foot, line, steep; }; std::vector<Now> here;
        for (int x = 0; x < w; ++x)
        {
            here.clear(); const float at = area.getX() + ((float) x + 0.5f) / scale; float highest = base;
            for (const auto& m : mounds)
            {
                const float u = (at - m.x) / m.wide; if (std::abs (u) >= 1.0f) continue; const float q = moundHeight (u) * m.high * scale; if (q < 0.05f) continue; const float d = 0.5f / (scale * m.wide), slope = std::abs (moundHeight (u + d) - moundHeight (u - d)) * m.high * scale;
                here.push_back ({ m.colour.getFloatRed(), m.colour.getFloatGreen(), m.colour.getFloatBlue(), base - q, m.high * scale, m.top * m.colour.getFloatAlpha(), m.foot * m.colour.getFloatAlpha(), m.line, std::sqrt (1.0f + slope * slope) }); highest = juce::jmin (highest, base - q);
            }
            if (here.empty()) continue;
            for (int y = juce::jmax (0, (int) highest - 3); y < h; ++y)
            {
                float r = 0, gr = 0, b = 0, a = 0; const float py = (float) y + 0.5f;
                for (const auto& n : here)
                {
                    const float away = (py - n.y) / n.steep, in = juce::jlimit (0.0f, 1.0f, away + 0.5f); if (in <= 0.0f && n.line <= 0.0f) continue;
                    float c = in * mix (n.foot, n.top, juce::jlimit (0.0f, 1.0f, (base - py) / n.high)); if (n.line > 0.0f) c = juce::jmax (c, n.line * juce::jlimit (0.0f, 1.0f, 0.62f * scale + 0.5f - std::abs (away - 0.55f * scale)));
                    r += n.r * c; gr += n.g * c; b += n.b * c; a = juce::jmax (a, c);
                }
                // More light than there is room for spills into the other colours: it turns white.
                const float over = juce::jmax (0.0f, juce::jmax (r, gr, b) - 1.0f) / 3.0f; r = juce::jmin (1.0f, r + over); gr = juce::jmin (1.0f, gr + over); b = juce::jmin (1.0f, b + over); a = juce::jmin (1.0f, juce::jmax (a, r, gr, b)); if (a <= 0.0f) continue;
                reinterpret_cast<juce::PixelARGB*> (data.getPixelPointer (x, y))->setARGB ((juce::uint8) (a * 255.0f + 0.5f), (juce::uint8) (r * 255.0f + 0.5f), (juce::uint8) (gr * 255.0f + 0.5f), (juce::uint8) (b * 255.0f + 0.5f));
            }
        }
    }
    g.setOpacity (1.0f); g.drawImage (im, area.withSize ((float) w / scale, (float) h / scale));
}
void drawMark (juce::Graphics& g, P c, float s, float open, const std::array<float, 3>& lift)
{
    std::vector<Mound> m; const auto white = juce::Colour (0xfff4f4f8); const float tint = ease (open * 1.08f - 0.08f), wide = ease (open);
    for (int i = 0; i < 3; ++i)
    {
        const bool middle = i == 1; const float light = middle ? mix (0.96f, 0.86f, tint) : 0.86f * std::pow (juce::jlimit (0.0f, 1.0f, wide), 1.35f); if (light < 0.01f) continue;
        m.push_back ({ c.x + (float) (i - 1) * 9.6f * wide * s, mix (10.4f, 9.8f, wide) * s, (middle ? 24.0f : mix (20.0f, 17.5f, wide)) * s * (1.0f + 0.30f * lift[(size_t) i]), white.interpolatedWith (triad::ui::bandColour (i), middle ? tint : 0.55f + 0.45f * tint), light, light * (middle ? mix (0.20f, 0.10f, tint) : 0.10f) });
    }
    drawMounds (g, { c.x - 21.0f * s, c.y - 21.0f * s, 42.0f * s, 33.0f * s }, m);
}
// The three pages' signs, as the logo over them: in the colours of the first three bands (0.27.0, Thomas: "change color with the changing of the color scheme of the bands",
// "make the triad logo change colors with the three bands").
void drawPage (juce::Graphics& g, int page, P c, float s, float light, float energy, double t)
{
    const auto at = [&] (float x, float y) { return P (c.x + x * s, c.y + y * s); };
    if (page == 0)   // Bands (1): three hills with a thin line, each in turn a little higher and lower
        for (int i = 0; i < 3; ++i)
        {
            const float up = 1.0f + 0.32f * energy * (float) std::sin (t * 4.2 - i * 1.15), high = (i == 1 ? 17.0f : 14.0f) * up, x = -11.0f + 11.0f * (float) i; juce::Path line, fill; fill.startNewSubPath (at (x - 10.5f, 9.0f));
            for (int k = 0; k <= 48; ++k) { const float u = -1.0f + 2.0f * (float) k / 48.0f; const auto z = at (x + u * 10.5f, 9.0f - high * std::pow (juce::jmax (0.0f, std::cos (u * juce::MathConstants<float>::halfPi)), 1.35f)); if (k) line.lineTo (z); else line.startNewSubPath (z); fill.lineTo (z); }
            fill.lineTo (at (x + 10.5f, 9.0f)); fill.closeSubPath(); const auto colour = triad::ui::bandColour (i).withMultipliedAlpha (light);
            g.setGradientFill (juce::ColourGradient (colour.withMultipliedAlpha (0.60f), 0, at (0, 9.0f - high).y, colour.withMultipliedAlpha (0.06f), 0, at (0, 9.0f).y, false)); g.fillPath (fill); g.setColour (colour); g.strokePath (line, juce::PathStrokeType (1.7f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    if (page == 1)   // LFO (140): three slopes, each in turn taller and brighter
        for (int i = 0; i < 3; ++i)
        {
            const float turn = (float) std::pow (0.5 + 0.5 * std::cos (tau * (t * 0.5 - i / 3.0)), 2.0), hit = mix (0.45f, turn, energy), x = -19.0f + 11.0f * (float) i, high = 12.0f + 5.0f * hit; juce::Path o; o.startNewSubPath (at (x, 9.0f)); o.lineTo (at (x + 16.0f, 9.0f - high)); o.lineTo (at (x + 16.0f, 9.0f)); o.closeSubPath();
            const auto colour = triad::ui::bandColour (i).withMultipliedAlpha (light); g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.0f), at (x, 9.0f), colour.withMultipliedAlpha (0.62f + 0.38f * hit), at (x + 16.0f, 9.0f - high), false)); g.fillPath (o);
        }
    if (page == 2)   // Matrix (181): one becomes three, and light runs out along each in turn
        for (int i = 0; i < 3; ++i)
        {
            const float y = (float) (i - 1) * 9.5f; juce::Path o; const int n = 36;
            const auto mid = [&] (float x) { return y * ease ((x + 14.0f) / 26.0f); }; const auto half = [] (float x) { return 3.8f * ease ((x + 18.0f) / 30.0f) + 0.45f; };
            for (int k = 0; k <= n; ++k) { const float x = -18.0f + 36.0f * (float) k / (float) n; const auto z = at (x, mid (x) - half (x)); if (k) o.lineTo (z); else o.startNewSubPath (z); } for (int k = n; k >= 0; --k) { const float x = -18.0f + 36.0f * (float) k / (float) n; o.lineTo (at (x, mid (x) + half (x))); } o.closeSubPath();
            const auto colour = triad::ui::bandColour (i).withMultipliedAlpha (light); double turn = t * 0.5 - i / 3.0; turn -= std::floor (turn); const float where = (float) turn * 1.5f - 0.25f;
            juce::ColourGradient z (colour, at (-18.0f, 0), colour, at (18.0f, 0), false); z.clearColours(); for (int k = 0; k <= 14; ++k) { const float q = (float) k / 14.0f, d = (q - where) / 0.16f, still = 0.18f + 0.70f * q, moving = 0.38f * (0.25f + 0.75f * q) + 0.75f * std::exp (-d * d); z.addColour (q, colour.withMultipliedAlpha (juce::jlimit (0.0f, 1.0f, mix (still, moving, energy)))); }
            g.setGradientFill (z); g.fillPath (o);
        }
}
// ---- A button as a sign with its word under it ------------------------------------------------------------------------------------
void setSign (juce::Button& b, Sign s, const juce::String& word, float scale) { b.getProperties().set ("triadSign", (int) s); b.getProperties().set ("signScale", scale); b.getProperties().set ("signWord", word); b.repaint(); }
void setSignBand (juce::Button& b, int band) { auto& p = b.getProperties(); if ((int) p.getWithDefault ("signBand", -99) == band) return; p.set ("signBand", band); b.repaint(); }
int signWidth (const juce::Button& b) { return juce::jmax (juce::roundToInt (46.0f * (float) b.getProperties().getWithDefault ("signScale", signScale)), juce::roundToInt (juce::GlyphArrangement::getStringWidth (stitch::body (11.5f, true), b.getProperties()["signWord"].toString())) + 4); }
bool paintSign (juce::Graphics& g, juce::Button& b, juce::Colour lit)
{
    const auto& props = b.getProperties(); const auto s = (Sign) (int) props.getWithDefault ("triadSign", 0); if (s == Sign::none) return false;
    auto& light = triad::stitch::lightOf (b); const bool on = b.getToggleState(), ready = b.isEnabled(); const float over = ready ? light.strength (0) : 0.0f, scale = (float) props.getWithDefault ("signScale", signScale), picture = 26.0f * scale, top = 0.5f * ((float) b.getHeight() - picture - 17.0f), cx = (float) b.getWidth() * 0.5f;
    // Quiet until it is chosen or under the mouse; one that only does something (no choice) a little brighter.
    const float much = ! ready ? 0.25f : juce::jlimit (0.0f, 1.0f, (on ? 0.97f : b.getClickingTogglesState() || b.getRadioGroupId() != 0 || (bool) props.getWithDefault ("signChoice", false) ? 0.52f : 0.74f) + 0.45f * over);
    drawSign (g, s, { cx, top + 0.5f * picture }, scale * (1.0f + 0.07f * over), triad::stitch::quiet (much), lit.withMultipliedAlpha (much), (int) props.getWithDefault ("signBand", -1), on, over > 0.0f ? light.since (0) : -1.0);
    const R word (0.0f, top + picture + 3.0f, (float) b.getWidth(), 14.0f); const auto text = props["signWord"].toString(); const auto font = stitch::body (scale < 0.7f ? 11.0f : 11.5f, true);
    if (! ready) { g.setColour (triad::stitch::quiet (0.25f)); g.setFont (font); g.drawText (text, word, juce::Justification::centred, false); }
    else light.draw (g, 0, word, text, font, juce::Justification::centred, on ? lit : triad::stitch::quiet (juce::jmax (0.62f, much - 0.1f)), lit, 1);
    return true;
}
// ---- In the header -----------------------------------------------------------------------------------------------------------------
HeaderMark::HeaderMark (const juce::String& n, const juce::String& after) : title (n), quiet (after) { born = last = clock(); setInterceptsMouseClicks (true, false); startTimerHz (30); }
int HeaderMark::width() const { return juce::roundToInt (textAt + juce::GlyphArrangement::getStringWidth (stitch::light (24.0f), title) + 8.0f + juce::GlyphArrangement::getStringWidth (stitch::body (11.0f), quiet) + 4.0f + room); }
void HeaderMark::hear (const std::array<float, 3>& peaks) { const double t = clock(); const float sink = (float) juce::jlimit (0.0, 0.2, t - heardAt) * 2.6f; heardAt = t; for (size_t i = 0; i < 3; ++i) target[i] = juce::jmax (target[i] - sink, juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (peaks[i], -60.0f) + 40.0f) / 40.0f)); }
float HeaderMark::pop() const { if (since < 0.0) return 0.0f; const double t = clock() - since, up = 1.0 - std::exp (-6.5 * t) * std::cos (9.0 * t); if (left < 0.0) return (float) up; return (float) (up * (1.0 - (double) ease ((float) ((clock() - left) / 0.25)))); }
// One mound first, white; a moment later the two others come out of it, stay, and go back into it: seven seconds a round. From the start again when the figure has gone.
float HeaderMark::open() const { const double q = std::fmod (juce::jmax (0.0, clock() - born), 7.0); return ease ((float) ((q - 0.45) / 1.0)) * (1.0f - ease ((float) ((q - 5.9) / 1.0))); }
float HeaderMark::breath (int i) const { const auto t = (float) std::fmod (clock() / 3.5, 1.0); return juce::jlimit (0.0f, 1.0f, lift[(size_t) i] + 0.16f * (0.5f + 0.5f * std::sin (juce::MathConstants<float>::twoPi * (t - (float) i / 3.0f)))); }
void HeaderMark::mouseEnter (const juce::MouseEvent&) { since = clock(); left = -1.0; word.over (0); startTimerHz (60); }
void HeaderMark::mouseExit (const juce::MouseEvent&) { left = clock(); born = left + 0.05; word.over (-1); }
void HeaderMark::timerCallback()
{
    if (! isShowing()) return;
    const double now = clock(); const float dt = (float) juce::jlimit (0.0, 0.1, now - last); last = now; if (left >= 0.0 && now - left > 0.4) { since = left = -1.0; startTimerHz (30); }
    for (size_t i = 0; i < 3; ++i) lift[i] += (target[i] - lift[i]) * (1.0f - std::exp (-dt * (target[i] > lift[i] ? 16.0f : 6.0f)));
    float moved = std::abs (open() - drawnOpen); for (int i = 0; i < 3; ++i) moved = juce::jmax (moved, std::abs (breath (i) - drawn[(size_t) i])); if (since >= 0.0) repaint(); else if (moved > 0.004f) repaint (0, 0, (int) (textAt - 4.0f), getHeight());   // (the mark alone)
}
void HeaderMark::paint (juce::Graphics& g)
{
    const float cy = (float) getHeight() * 0.5f, p = pop(), gone = 1.0f - juce::jlimit (0.0f, 1.0f, p); drawnOpen = open(); for (int i = 0; i < 3; ++i) drawn[(size_t) i] = breath (i);
    if (gone > 0.02f) { const bool layer = gone < 0.99f; if (layer) g.beginTransparencyLayer (gone); drawMark (g, { markAt, cy + 3.0f }, 1.02f, drawnOpen, drawn); if (layer) g.endTransparencyLayer(); }
    if (p > 0.02f) { juce::Graphics::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale (p, p, markAt, cy + 16.0f)); stitch::drawFigure (g, R (48.0f, 46.0f).withCentre ({ markAt, cy }), 1.55f); }
    const auto font = stitch::light (24.0f); const float x = textAt + room * p, w = juce::GlyphArrangement::getStringWidth (font, title); word.drawSoftly (g, 0, R (x, cy - 16.0f, w + 6.0f, 32.0f), title, font, triad::stitch::quiet (0.95f), stitch::accent(), 0.35f);
    g.setColour (triad::stitch::quiet (0.40f)); g.setFont (stitch::body (11.0f)); g.drawText (quiet, R (x + w + 8.0f, cy - 7.0f, 140.0f, 18.0f), juce::Justification::centredLeft, false);
}
namespace { constexpr float signSize = 0.74f, signWide = 30.0f, wordSize = 15.0f; }
PageTab::PageTab (int p, const juce::String& name) : juce::Button (name), page (p) { setRadioGroupId (1001); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
int PageTab::width() const { return juce::roundToInt (signWide + 7.0f + juce::GlyphArrangement::getStringWidth (stitch::body (wordSize, true), getName()) + 8.0f); }
void PageTab::mouseEnter (const juce::MouseEvent& e) { juce::Button::mouseEnter (e); words.over (0); if (energy <= 0.0f) time = 0.0; last = juce::Time::getMillisecondCounterHiRes() * 0.001; startTimerHz (60); }
void PageTab::wake() { if (! getToggleState() || isTimerRunning()) return; if (energy <= 0.0f) time = 0.0; last = juce::Time::getMillisecondCounterHiRes() * 0.001; startTimerHz (60); }   // (0.28.0, 733: the sign of the page one is in always moves)
void PageTab::mouseExit (const juce::MouseEvent& e) { juce::Button::mouseExit (e); words.over (-1); }
void PageTab::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001, dt = juce::jlimit (0.0, 0.1, now - last); last = now; time += dt; const bool moves = isOver() || (getToggleState() && isShowing()); energy = juce::jlimit (0.0f, 1.0f, energy + (float) dt / (moves ? 0.35f : -0.45f)); if (energy <= 0.0f && ! moves) stopTimer(); repaint();
}
void PageTab::paintButton (juce::Graphics& g, bool over, bool)
{
    const bool on = getToggleState(); const float cy = (float) getHeight() * 0.5f, lit = ease (energy);
    drawPage (g, page, { signWide * 0.5f, cy + 0.5f }, signSize, juce::jmax (on ? 1.0f : 0.52f, 0.52f + 0.48f * lit), lit, time);
    words.draw (g, 0, { signWide + 7.0f, 0.0f, (float) getWidth() - signWide - 7.0f, (float) getHeight() }, getName(), stitch::body (wordSize, true), juce::Justification::centredLeft, on ? stitch::accent() : triad::stitch::quiet (over ? 0.95f : 0.55f), stitch::accent().brighter (0.15f), 1);   // (away from its sign)
}
}
