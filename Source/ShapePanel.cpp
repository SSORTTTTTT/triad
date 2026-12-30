#include "ShapePanel.h"
#include "InkMenu.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include "TimePresets.h"
#include "Stitch/StitchWidgets.h"
#include "TriadSigns.h"

using namespace triad::ui;
namespace mod = triad::mod;

triad::mod::Shape ShapeEditor::clipboard;
ShapeEditor::ClipPart ShapeEditor::clipPart;

namespace
{
constexpr float pointRadius = 4.5f;

// A preset shape in the palette under the grid, drawn as a small picture. Right-click: onMenu (USER shapes).
class ShapeButton final : public juce::Button
{
public:
    ShapeButton (const juce::String& name, mod::Shape s, juce::Colour c) : Button (name), shape (std::move (s)), colour (c)
    {
    }
    std::function<void()> onMenu;
    std::function<void()> onHeart;   // the heart in the lower left corner (FAVORITES)
    juce::String getTooltip() override
    {
        if (overHeart) return favourite ? "Not a favorite any more" : "A favorite";
        return "Use this shape";
    }
    bool favourite = false;
    bool showName = false;           // the browser's tiles (0.16.1): the name under the shape, the heart beside it
    bool current = false;            // the shape on the grid: outlined
    // 0.29.0: a sidechain shape's card shows it once, large, as it comes on the grid.
    void showOneBeat (int duck) { picture = mod::duck (duck, 1); }
    const mod::Shape& getShape() const noexcept { return shape; }
    juce::Rectangle<float> heartArea() const
    {
        return showName ? juce::Rectangle<float> (9.0f, (float) getHeight() - 20.0f, 13.0f, 12.0f)
                        : juce::Rectangle<float> (3.0f, (float) getHeight() - 15.0f, 12.0f, 12.0f);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() && onMenu) { onMenu(); return; }
        if (onHeart && heartArea().expanded (3.0f).contains (e.position)) { onHeart(); return; }   // only the heart: the shape stays
        Button::mouseDown (e);
    }
    void mouseMove (const juce::MouseEvent& e) override
    {
        const bool over = onHeart && heartArea().expanded (3.0f).contains (e.position);
        if (over != overHeart) { overHeart = over; repaint(); }
        Button::mouseMove (e);
    }
    void mouseExit (const juce::MouseEvent& e) override { overHeart = false; Button::mouseExit (e); }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const auto r = getLocalBounds().toFloat().reduced (1.0f);
        auto fill = showName ? (down ? currentPalette.controlsOn : over ? currentPalette.controls.brighter (0.08f) : currentPalette.controls)
                             : (down ? currentPalette.controlsOn : over ? slotRowHover : currentPalette.paletteButton);
        if (triad::stitch::enabled()) fill = stitch::display();   // Sound Stitch's look: a picture's dark box
        g.setColour (fill);
        g.fillRoundedRectangle (r, showName ? 8.0f : 4.0f);
        const auto area = showName ? r.reduced (12.0f, 8.0f).withTrimmedBottom (17.0f) : r.reduced (6.0f, 5.0f);
        // Drawn from the shape's own points (steps exactly, curves finely), so dense shapes stay crisp.
        juce::Path p;
        auto at = [&area] (float x, float y) { return juce::Point<float> (area.getX() + area.getWidth() * x, area.getBottom() - area.getHeight() * y); };
        const auto& line = picture.empty() ? shape : picture;
        for (size_t i = 0; i < line.size(); ++i)
        {
            const auto& b = line[i];
            if (i == 0) { p.startNewSubPath (at (b.x, b.y)); continue; }
            const auto& a = line[i - 1];
            const float width = (b.x - a.x) * area.getWidth();
            if (std::abs (a.curve) > 1.0e-3f && width > 1.0f)
                for (int k = 1; k < juce::jmax (2, (int) (width / 1.5f)); ++k)
                {
                    const float t = (float) k / (float) juce::jmax (2, (int) (width / 1.5f));
                    p.lineTo (at (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * mod::curveFraction (t, a.curve)));
                }
            p.lineTo (at (b.x, b.y));
        }
        g.setColour (over || current ? colour : textColour.withAlpha (triad::stitch::enabled() ? 0.7f : 0.85f));
        g.strokePath (p, juce::PathStrokeType (line.size() > 40 ? 1.1f : (showName ? 1.8f : 1.6f), juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
        if (showName)
        {
            g.setColour (current ? (triad::stitch::enabled() ? colour.brighter (0.3f) : textColour) : dimTextColour);
            g.setFont (triad::stitch::enabled() ? stitch::body (12.0f, current) : juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
            g.drawFittedText (getName(), juce::Rectangle<float> (heartArea().getRight() + 6.0f, (float) getHeight() - 24.0f,
                                                                  r.getWidth() - heartArea().getRight() - 12.0f, 20.0f).toNearestInt(),
                              juce::Justification::centredLeft, 1, 0.8f);
        }
        if (onHeart)
        {
            // A small patch of the button's own colour under the heart, so the shape's line does not run through it.
            g.setColour (fill.withAlpha (0.9f));
            g.fillRoundedRectangle (heartArea().expanded (1.5f), 3.0f);
            drawHeart (g, heartArea(), favourite, overHeart, dimTextColour.withAlpha (over ? 0.8f : 0.5f));
        }
        if (current && showName && ! triad::stitch::enabled())   // (Sound Stitch's look: no outline, the line and name lit)
        {
            g.setColour (triad::ui::menuColours().chosen);
            g.drawRoundedRectangle (r.reduced (1.0f), 8.0f, 2.0f);
        }
    }
private:
    mod::Shape shape, picture;       // picture: what the card draws, where that isn't the whole shape
    juce::Colour colour;
    bool overHeart = false;
};

// The generator's big button: the dice (0.25.0). It rolls to a new number under the mouse and with every new shape.
class GenerateButton final : public triad::moving::DiceButton
{
public:
    GenerateButton() : DiceButton ("New shape")
    {
        stitch::setHint (*this, "New shape");
    }
    void paintButton (juce::Graphics& g, bool, bool) override { paintDice (g, getLocalBounds().toFloat().withSizeKeepingCentre (56.0f, 56.0f).translated (0.0f, 2.0f)); }
};
}

namespace
{
// The green check (like) and the red X (dislike) beside the dice; they move under the mouse and when pressed (0.25.0).
class RateButton final : public triad::moving::MovingButton
{
public:
    explicit RateButton (bool likeIt) : MovingButton (likeIt ? "Like" : "Dislike"), like (likeIt) {}
    void setCount (int n) { count = n; }
    int getCount() const noexcept { return count; }
    void flash() { play(); }
    double period() const override { return 2.2; }
    void paintButton (juce::Graphics& g, bool, bool) override
    {
        auto colour = like ? juce::Colour (0xff62cf72) : juce::Colour (0xffe8594f);
        if (! isEnabled()) colour = colour.interpolatedWith (juce::Colours::black, 0.7f);   // (the drawer's black)
        // At the foot of the button: the check's echoes rise above it.
        const auto area = juce::Rectangle<float> (markSize, markSize).withCentre ({ (float) getWidth() * 0.5f, (float) getHeight() - markSize * 0.5f - 4.0f });
        if (like) triad::moving::drawCheck (g, area, seconds(), colour, lit); else triad::moving::drawCross (g, area, seconds(), colour, lit);
    }
    static constexpr float markSize = 36.0f;
private:
    const bool like;
    int count = 0;
};
}

namespace
{
// Under the dice: keeps the shape (0.26.0, Thomas: "a button underneath the dice that says save"). Kept, the sign rises a little, lands
// on its line and the word says so.
class KeepButton final : public triad::moving::MovingButton
{
public:
    KeepButton() : MovingButton ("Save") {}
    void done() { kept = now; play(); }
    void paintButton (juce::Graphics& g, bool, bool) override
    {
        const double t = now - kept; const bool fresh = t >= 0.0 && t < 1.9; const auto green = juce::Colour (0xff62cf72);
        const float in = fresh ? (float) juce::jlimit (0.0, 1.0, juce::jmin (t / 0.18, (1.9 - t) / 0.3)) : 0.0f;
        const auto ink = triad::stitch::quiet (0.6f + 0.35f * lit).interpolatedWith (green, in);
        const auto rise = [] (double u) { return u < 0.0 || u > 0.62 ? 0.0 : u < 0.22 ? -4.5 * std::sin (u / 0.22 * 1.5708) : -4.5 * std::cos ((u - 0.22) / 0.40 * 1.5708); };
        const float cx = (float) getWidth() * 0.5f, cy = 10.0f, left = cx - 7.5f; const auto font = stitch::body (11.5f, true); const juce::String word = in > 0.5f ? "Saved" : "Save";   // (its word under it, as every sign's)
        stitch::drawIcon (g, juce::Rectangle<float> (15.0f, 15.0f).withCentre ({ left + 7.5f, cy + (float) (fresh ? rise (t) : rise (lit > 0.0f ? seconds() : -1.0)) }), stitch::Icon::save, ink);
        g.setColour (ink); g.fillRoundedRectangle (left - 1.0f + 8.5f * (1.0f - juce::jmax (lit, in)), cy + 10.0f, 17.0f * juce::jmax (lit, in), 1.4f, 0.7f);
        g.setFont (font); g.drawText (word, juce::Rectangle<float> (0.0f, (float) getHeight() - 15.0f, (float) getWidth(), 15.0f), juce::Justification::centred, false);
    }
protected:
    bool busy() const override { return now - kept < 2.0; }
private:
    double kept = -100.0;
};
}
// ---- Shape editor -----------------------------------------------------------------------------------
void ShapeEditor::setHost (ShapeHost* h)
{
    host = h;
    drag = Drag::none;
    reload();
}
juce::Colour ShapeEditor::shapeColour() const { return host != nullptr ? host->getColour() : accent; }
bool ShapeEditor::undo()
{
    const auto was = shape;
    if (host == nullptr || ! host->undo()) return false;
    reload();
    if (onStep) onStep (was, false);
    if (onChange) onChange();
    return true;
}
bool ShapeEditor::redo()
{
    const auto was = shape;
    if (host == nullptr || ! host->redo()) return false;
    reload();
    if (onStep) onStep (was, true);
    if (onChange) onChange();
    return true;
}
void ShapeEditor::reload()
{
    if (drag != Drag::none) return;
    shape = host != nullptr ? host->getShape() : mod::flat();
    if (shape.size() < 2) shape = mod::flat();
    selected.assign (shape.size(), false);
    updateSigns();
    repaint();
}
void ShapeEditor::commit (bool undoable)
{
    if (host != nullptr) host->setShape (shape, undoable);
    if (selected.size() != shape.size()) selected.assign (shape.size(), false);
    updateSigns();
    repaint();
    if (onChange) onChange();
}
void ShapeEditor::apply (const std::function<mod::Shape (const mod::Shape&)>& operation)
{
    auto next = operation (shape);
    mod::normalise (next);
    shape = std::move (next);
    selected.assign (shape.size(), false);
    commit (true);
}
juce::Rectangle<float> ShapeEditor::plot() const
{
    return getLocalBounds().toFloat().withTrimmedLeft (38.0f).withTrimmedTop (20.0f).withTrimmedRight (10.0f).withTrimmedBottom (10.0f);
}
float ShapeEditor::plotAspect() const
{
    const auto r = plot();
    return r.getWidth() > 1.0f && r.getHeight() > 1.0f ? r.getWidth() / r.getHeight() : mod::plotAspect;
}
int ShapeEditor::columns() const
{
    const double beats = host != nullptr ? mod::lengthInBeats (host->getLength(), 4.0) : 4.0;
    if (beats <= 0.0) return 16;
    double columnBeats = 4.0 / gridDivision * (triplet ? 2.0 / 3.0 : 1.0);
    while (beats / columnBeats > 128.0) columnBeats *= 2.0;   // long patterns (to 32 bars): wider columns, still on the beats
    return juce::jlimit (8, 128, (int) std::round (beats / columnBeats));
}
bool ShapeEditor::isSquareGrid() const { return host != nullptr && host->squareGrid(); }
int ShapeEditor::rows() const { return isSquareGrid() ? 16 : 8; }
int ShapeEditor::snapRows() const { return 16; }
juce::Point<float> ShapeEditor::toScreen (const mod::Point& p) const
{
    const auto r = plot();
    return { r.getX() + r.getWidth() * p.x, r.getBottom() - r.getHeight() * p.y };
}
mod::Point ShapeEditor::snapPoint (mod::Point p, bool snapping) const
{
    p.x = juce::jlimit (0.0f, 1.0f, p.x);
    p.y = juce::jlimit (0.0f, 1.0f, p.y);
    if (snapping)
    {
        const auto c = (float) columns();
        p.x = std::round (p.x * c) / c;
        const auto r = (float) snapRows();
        p.y = std::round (p.y * r) / r;
    }
    return p;
}
juce::Point<float> ShapeEditor::curveHandle (int i) const
{
    const auto& a = shape[(size_t) i];
    const auto& b = shape[(size_t) i + 1];
    const float y = a.y + (b.y - a.y) * mod::curveFraction (0.5f, a.curve);
    return toScreen ({ 0.5f * (a.x + b.x), y, 0.0f });
}
int ShapeEditor::hitPoint (juce::Point<float> pos) const
{
    int best = -1;
    float distance = 9.0f;
    for (size_t i = 0; i < shape.size(); ++i)
    {
        const auto d = toScreen (shape[i]).getDistanceFrom (pos);
        if (d <= distance) { distance = d; best = (int) i; }
    }
    return best;
}
int ShapeEditor::hitCurve (juce::Point<float> pos) const
{
    for (size_t i = 0; i + 1 < shape.size(); ++i)
    {
        const auto a = toScreen (shape[i]), b = toScreen (shape[i + 1]);
        if (b.x - a.x < 14.0f || std::abs (b.y - a.y) < 6.0f) continue;
        if (curveHandle ((int) i).getDistanceFrom (pos) <= 7.0f) return (int) i;
    }
    return -1;
}

void ShapeEditor::frame (double time)
{
    // Every frame of the screen, up to 120 a second (ProMotion): the playing position, carried on smoothly between
    // the audio's updates.
    const double before = lastFrame;
    if (! pacer->due (lastFrame, time)) return;
    const auto next = host != nullptr ? host->getPhaseNow() : -1.0f;
    if (host != nullptr && (host->hasBackdrop() || hadBackdrop))
    {
        // The sound behind the grid moves, as often as the screen shows it (0.25.0: up to 120 a second). The spectrum is
        // drawn whole. The waveform only grows where the playhead passes: from a little behind it (the audio's blocks come
        // later than the line, which is carried on between them), and whole when a cycle ends (and every other second).
        const bool had = hadBackdrop;
        hadBackdrop = host->hasBackdrop();
        const float was = phase, step = next - was;
        phase = next;
        const bool playing = was >= 0.0f && next >= 0.0f, stopped = was < 0.0f && next < 0.0f;
        if (! had || ! hadBackdrop || ! host->backdropFollowsPlayhead() || time - lastWhole > 2.0 || ! (stopped || (playing && step >= 0.0f && step < 0.1f)))
        {
            lastWhole = time;
            repaint();
        }
        else if (playing && step > 0.0f)
        {
            const float behind = step * (float) (0.15 / juce::jlimit (1.0 / 240.0, 0.1, time - before)), width = plot().getWidth();
            const int from = juce::roundToInt (toScreen ({ was, 0.0f, 0.0f }).x - behind * width) - 9, to = juce::roundToInt (toScreen ({ next, 0.0f, 0.0f }).x) + 9;
            repaint (juce::jmax (0, from), 0, to - juce::jmax (0, from), getHeight());
        }
        return;
    }
    if (std::abs (next - phase) <= 1.0e-4f) return;
    // Repaint only the strips under the old and the new playing position.
    const auto strip = [this] (float p)
    {
        if (p < 0.0f) return juce::Rectangle<int>();
        const int x = juce::roundToInt (toScreen ({ p, 0.0f, 0.0f }).x);
        return juce::Rectangle<int> (x - 7, 0, 14, getHeight());
    };
    repaint (strip (phase));
    phase = next;
    repaint (strip (phase));
}
void ShapeEditor::paint (juce::Graphics& g)
{
    const triad::ui::FramePacer::Timed timed (*pacer);
    const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    auto key = (juce::uint64) (juce::String (getWidth()) + "x" + juce::String (getHeight()) + "@" + juce::String (scale) + "/" + juce::String ((juce::int64) shapeColour().getARGB())
                               + "/" + juce::String (columns()) + "/" + juce::String (hoverPoint) + "/" + juce::String (hoverCurve)
                               + "/t" + juce::String (themeGeneration)).hashCode64();
    auto mix = [&key] (int v) { key = key * 1099511628211ull + (juce::uint64) (juce::uint32) v; };
    for (const auto& p : shape) { mix (juce::roundToInt (p.x * 1.0e6f)); mix (juce::roundToInt (p.y * 1.0e6f)); mix (juce::roundToInt (p.curve * 1.0e4f)); }
    for (bool b : selected) mix (b ? 7 : 3);
    if (host != nullptr)
    {
        // What the labels say depends on more than the shape (band-edge LFOs: where the band's dividers are set), so
        // they count too: moving a divider on the BANDS tab redraws the LFO grid's Hz.
        for (const auto& [v, text] : host->valueMarks()) { mix (juce::roundToInt (v * 1.0e5f)); mix (text.hashCode()); }
        for (const auto& p : shape) mix (host->pointLabel (p).hashCode());
    }
    const int labelMode = host != nullptr ? host->segmentLabelMode() : 0;
    mix (labelMode);
    mix (signs.layout());   // (labels step aside for the signs over a selection)
    const bool backdrop = host != nullptr && host->hasBackdrop();
    mix (backdrop ? 11 : 13);
    mix (juce::roundToInt (gridStrength * 1000.0f));
    if (labelMode == 2) { mix (drag == Drag::points ? dragIndex : -2); }
    if ((juce::int64) key != layerKey || ! layer.isValid())
    {
        layerKey = (juce::int64) key;
        ++layerRenders;
        layer = juce::Image (juce::Image::ARGB, juce::jmax (1, juce::roundToInt ((float) getWidth() * scale)),
                             juce::jmax (1, juce::roundToInt ((float) getHeight() * scale)), true);
        juce::Graphics lg (layer);
        lg.addTransform (juce::AffineTransform::scale (scale));
        paintLayer (lg);
    }
    if (host != nullptr && host->hasBackdrop())
    {
        // The sound coming in, under the grid (the picture over it is see-through where it shows the grid's background).
        g.setColour (gridBackground);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (plot().toNearestInt());
        drawing = this;
        host->paintBackdrop (g, plot());
        drawing = nullptr;
    }
    triad::ui::drawPixelExact (g, layer, scale);
    const auto colour = shapeColour();
    // "4 points selected" under the selected points, in the grid's colour (0.16.1): the move buttons move them.
    if (const int count = numSelected(); count >= 2 && drag != Drag::select && ! signs.isShown())   // (not with the bar over them)
    {
        float lo = 1.0e9f, hi = -1.0e9f;
        for (size_t i = 0; i < shape.size(); ++i)
            if (selected[i]) { lo = juce::jmin (lo, toScreen (shape[i]).x); hi = juce::jmax (hi, toScreen (shape[i]).x); }
        const auto text = juce::String (count) + " points selected";
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        const float w = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), text) + 16.0f;
        const auto r = plot();
        const auto pill = juce::Rectangle<float> (juce::jlimit (r.getX(), r.getRight() - w, (lo + hi) * 0.5f - w * 0.5f), r.getBottom() - 22.0f, w, 18.0f);
        g.setColour (colour);
        g.fillRoundedRectangle (pill, 5.0f);
        g.setColour (colour.getPerceivedBrightness() > 0.45f ? inkColour : textColour);
        g.drawText (text, pill, juce::Justification::centred);
    }
    if (drag == Drag::select)
    {
        // In the band's own colour (Triad Time: TIME's or VOLUME's), lighter (0.16.0, Thomas).
        g.setColour (colour.withAlpha (0.16f)); g.fillRect (selection);
        g.setColour (colour.brighter (0.3f)); g.drawRect (selection, 1.5f);
    }
    // While a point is dragged: what the straight lines either side of it do (Triad Time's TIME: their pitch).
    if (drag == Drag::points && host != nullptr && host->segmentLabelMode() > 0 && dragIndex >= 0 && dragIndex < (int) shape.size())
        for (int i : { dragIndex - 1, dragIndex })
            drawSegmentLabel (g, i, false);
    // Playing position.
    if (phase >= 0.0f)
    {
        const auto r = plot();
        const auto p = toScreen ({ phase, mod::evaluate (shape, phase), 0.0f });
        g.setColour (currentPalette.marker.withAlpha (0.35f));
        g.fillRect (juce::Rectangle<float> (p.x - 0.75f, r.getY(), 1.5f, r.getHeight()));   // at sub-pixel positions: glides
        g.setColour (currentPalette.marker);
        g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (p));
    }
}
void ShapeEditor::paintLayer (juce::Graphics& g)
{
    const auto r = plot();
    const auto colour = shapeColour();
    if (host == nullptr || ! host->hasBackdrop())   // with a backdrop, paint() fills it first and draws the sound on it
    {
        g.setColour (gridBackground);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
    }
    const int cols = columns();
    const auto gridLine = [] (float alpha) { return currentPalette.gridLines.withAlpha (juce::jlimit (0.0f, 1.0f, alpha * gridStrength)); };
    if (isSquareGrid())
    {
        // Triad Time, laid out as ShaperBox's grid: the quarters of both directions make 4 x 4 big squares. Across, each
        // quarter is divided in 4 by bright lines and each of those in 4 again by faint ones (64 columns at GRID 1/64 for a
        // 1-bar pattern); down, each quarter in 4 by faint lines (16 rows).
        for (int c = 0; c <= cols; ++c)
        {
            const float alpha = (c * 4) % cols == 0 ? 0.40f : (c * 16) % cols == 0 ? 0.26f : 0.13f;
            g.setColour (gridLine (alpha));
            g.drawVerticalLine (juce::roundToInt (r.getX() + r.getWidth() * (float) c / (float) cols), r.getY(), r.getBottom());
        }
        for (int row = 0; row <= 16; ++row)
        {
            g.setColour (gridLine (row % 4 == 0 ? 0.40f : 0.13f));
            g.drawHorizontalLine (juce::roundToInt (r.getY() + r.getHeight() * (float) row / 16.0f), r.getX(), r.getRight());
        }
    }
    // Grid: columns, beats and quarters of the cycle; eight rows.
    else for (int c = 0; c <= cols; ++c)
    {
        const float x = r.getX() + r.getWidth() * (float) c / (float) cols;
        const bool quarter = (c * 4) % cols == 0;
        g.setColour (gridLine (quarter ? 0.22f : 0.07f));
        g.drawVerticalLine (juce::roundToInt (x), r.getY(), r.getBottom());
    }
    if (! isSquareGrid())
        for (int row = 0; row <= 8; ++row)
        {
            const float y = r.getY() + r.getHeight() * (float) row / 8.0f;
            g.setColour (gridLine (row % 4 == 0 ? 0.2f : 0.07f));
            g.drawHorizontalLine (juce::roundToInt (y), r.getX(), r.getRight());
        }
    g.setFont (triad::stitch::enabled() ? stitch::body (11.0f) : juce::Font (juce::FontOptions (10.0f)));
    g.setColour (triad::stitch::enabled() ? triad::stitch::quiet (0.62f) : dimTextColour);
    if (isSquareGrid())
    {
        // As ShaperBox: 0, 1/4 ... 4/4 across the top; 0, -2/4 and -4/4 down the side.
        for (int q = 0; q <= 4; ++q)
            g.drawText (juce::String (q) + (q == 0 ? "" : "/4"),
                        juce::Rectangle<float> (r.getX() + r.getWidth() * (float) q / 4.0f - (q == 0 ? 0.0f : q == 4 ? 40.0f : 20.0f), 2.0f, 40.0f, 16.0f),
                        q == 0 ? juce::Justification::centredLeft : q == 4 ? juce::Justification::centredRight : juce::Justification::centred);
        for (int v : { 100, 50, 0 })
            g.drawText (host->valueLabel (v), juce::Rectangle<float> (0.0f, r.getBottom() - r.getHeight() * (float) v / 100.0f - 8.0f, 34.0f, 16.0f),
                        juce::Justification::centredRight);
    }
    else
    {
        for (int q = 1; q < 4; ++q)
            g.drawText (juce::String (q) + "/4", juce::Rectangle<float> (r.getX() + r.getWidth() * (float) q / 4.0f - 20.0f, 2.0f, 40.0f, 16.0f),
                        juce::Justification::centred);
        const auto marks = host != nullptr ? host->valueMarks() : std::vector<std::pair<float, juce::String>>();
        if (! marks.empty())
        {
            // A frequency scale (band-edge LFOs): labelled marks with a faint line across, small ticks between them, and
            // beside it a bar over the range the line covers, the labels inside it lit.
            float low = 1.0f, high = 0.0f;
            for (int i = 0; i <= 128; ++i)
            {
                const float y = mod::evaluate (shape, (float) i / 128.0f);
                low = juce::jmin (low, y); high = juce::jmax (high, y);
            }
            for (const auto& point : shape) { low = juce::jmin (low, point.y); high = juce::jmax (high, point.y); }
            const float barTop = r.getBottom() - r.getHeight() * high, barBottom = r.getBottom() - r.getHeight() * low;
            g.setColour (colour.withAlpha (0.85f));
            g.fillRoundedRectangle (juce::Rectangle<float> (r.getX() - 7.0f, barTop - 1.0f, 3.0f, juce::jmax (2.0f, barBottom - barTop + 2.0f)), 1.5f);
            for (const auto& [v, text] : marks)
            {
                const float y = r.getBottom() - r.getHeight() * v;
                if (text.isEmpty())
                {
                    g.setColour (currentPalette.gridLines.withAlpha (0.35f));
                    g.drawHorizontalLine (juce::roundToInt (y), r.getX() - 3.0f, r.getX() + 3.0f);
                    continue;
                }
                g.setColour (currentPalette.gridLines.withAlpha (0.08f));
                g.drawHorizontalLine (juce::roundToInt (y), r.getX() - 3.0f, r.getRight());
                const bool inside = y >= barTop - 0.5f && y <= barBottom + 0.5f;
                g.setColour (inside ? textColour.withAlpha (0.95f) : dimTextColour);
                g.setFont (juce::FontOptions (10.0f, inside ? juce::Font::bold : juce::Font::plain));
                g.drawText (text, juce::Rectangle<float> (0.0f, y - 8.0f, r.getX() - 11.0f, 16.0f), juce::Justification::centredRight);
            }
            g.setFont (juce::FontOptions (10.0f));
            g.setColour (dimTextColour);
        }
        else
            for (int v : { 100, 75, 50, 25, 0 })
                g.drawText (host != nullptr ? host->valueLabel (v) : juce::String (v) + "%", juce::Rectangle<float> (0.0f, r.getBottom() - r.getHeight() * (float) v / 100.0f - 8.0f, r.getX() - 11.0f, 16.0f),
                            juce::Justification::centredRight);
    }
    // The shape: hatched fill under a solid line (Triad Time's TIME: the triangle below the diagonal, as ShaperBox).
    juce::Path line, fill;
    fill.startNewSubPath (r.getX(), r.getBottom());
    const int steps = juce::jmax (64, (int) r.getWidth());
    for (int i = 0; i <= steps; ++i)
    {
        const float x = (float) i / (float) steps;
        const auto p = toScreen ({ x, mod::evaluate (shape, x), 0.0f });
        if (i == 0) line.startNewSubPath (p); else line.lineTo (p);
        fill.lineTo (p);
    }
    // Vertical steps are drawn exactly.
    for (size_t i = 0; i + 1 < shape.size(); ++i)
        if (juce::exactlyEqual (shape[i].x, shape[i + 1].x))
        {
            line.startNewSubPath (toScreen (shape[i]));
            line.lineTo (toScreen (shape[i + 1]));
        }
    fill.lineTo (r.getRight(), r.getBottom());
    fill.closeSubPath();
    if (host != nullptr && ! host->fillsUnderLine()) {}   // design: band-edge LFOs show what passes instead
    else if (host != nullptr && host->shadeBelowDiagonal())
    {
        // ShaperBox's Time view: broad faint stripes in the triangle under the corner-to-corner diagonal (further back than
        // the cycle has played), its edge drawn faintly; nothing under the line itself.
        fill.clear();
        fill.addTriangle (r.getTopLeft(), r.getBottomRight(), r.getBottomLeft());
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (fill);
        g.setColour (currentPalette.gridLines.withAlpha (0.045f));
        for (float x = r.getX() - r.getHeight(); x < r.getRight(); x += 8.0f)
            g.drawLine (x, r.getBottom(), x + r.getHeight(), r.getY(), 3.5f);
    }
    else
    {
        g.setColour (colour.withAlpha (0.12f));
        g.fillPath (fill);
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (fill);
        g.setColour (colour.withAlpha (0.1f));
        for (float x = r.getX() - r.getHeight(); x < r.getRight(); x += 9.0f)
            g.drawLine (x, r.getBottom(), x + r.getHeight(), r.getY(), 1.0f);
    }
    if (host != nullptr && host->shadeBelowDiagonal())
    {
        g.setColour (currentPalette.gridLines.withAlpha (0.12f));
        g.drawLine ({ r.getTopLeft(), r.getBottomRight() }, 1.2f);
    }
    g.setColour (colour);
    g.strokePath (line, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // Labels on every line that has room for one (the lines either side of a point being dragged get theirs on top).
    if (host != nullptr && host->segmentLabelMode() == 2)
        for (int i = 0; i + 1 < (int) shape.size(); ++i)
            if (drag != Drag::points || (i != dragIndex - 1 && i != dragIndex))
                drawSegmentLabel (g, i, true);
    // Over each point, what it stands for (design: band-edge LFOs, the frequency): above it, or under it at the top.
    if (host != nullptr)
    {
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        float lastRight = -1.0e9f;
        for (size_t i = 0; i < shape.size(); ++i)
        {
            const auto text = host->pointLabel (shape[i]);
            if (text.isEmpty() || (i > 0 && juce::exactlyEqual (shape[i].x, shape[i - 1].x) && juce::exactlyEqual (shape[i].y, shape[i - 1].y))) continue;
            const auto p = toScreen (shape[i]);
            const float w = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), text) + 8.0f;
            const bool above = p.y - 22.0f >= r.getY();
            auto box = juce::Rectangle<float> (w, 14.0f).withCentre (p.translated (0.0f, above ? -15.0f : 15.0f));
            box = box.withX (juce::jlimit (r.getX(), r.getRight() - w, box.getX()));
            if (box.getX() < lastRight + 2.0f || signs.covers (box)) continue;   // no room next to the one before, or the selection's signs are there
            lastRight = box.getRight();
            g.setColour (gridBackground.withAlpha (0.85f));
            g.fillRoundedRectangle (box, 3.5f);
            g.setColour (textColour.withAlpha (0.92f));
            g.drawText (text, box, juce::Justification::centred);
        }
    }
    // Curve handles and points.
    for (size_t i = 0; i + 1 < shape.size(); ++i)
    {
        const auto a = toScreen (shape[i]), b = toScreen (shape[i + 1]);
        if (b.x - a.x < 14.0f || std::abs (b.y - a.y) < 6.0f) continue;
        const auto h = curveHandle ((int) i);
        g.setColour (gridBackground); g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (h));
        g.setColour (colour.withAlpha (hoverCurve == (int) i ? 1.0f : 0.7f));
        g.drawEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (h), 1.4f);
    }
    const bool wraps = mod::wrapsInOneLine (shape);   // a line that runs on round the end has no corner there: no dots at the edges
    for (size_t i = 0; i < shape.size(); ++i)
    {
        const auto p = toScreen (shape[i]);
        const bool sel = i < selected.size() && selected[i];
        if (wraps && (i == 0 || i + 1 == shape.size()) && ! sel && hoverPoint != (int) i) continue;
        // A selected point: bigger, filled with a lighter shade of the band's colour, ringed in the colour itself.
        const float radius = pointRadius + (hoverPoint == (int) i ? 1.5f : 0.0f) + (sel ? 1.5f : 0.0f);
        g.setColour (sel ? colour.brighter (0.35f) : currentPalette.marker);
        g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (p));
        if (sel) { g.setColour (colour); g.drawEllipse (juce::Rectangle<float> (radius * 2.0f + 4.0f, radius * 2.0f + 4.0f).withCentre (p), 2.0f); }
    }
}

bool ShapeEditor::drawSegmentLabel (juce::Graphics& g, int i, bool onlyIfRoom) const
{
    if (host == nullptr || i < 0 || i + 1 >= (int) shape.size() || ! juce::exactlyEqual (shape[(size_t) i].curve, 0.0f)) return false;
    const auto text = host->segmentLabel (shape[(size_t) i], shape[(size_t) i + 1]);
    if (text.isEmpty()) return false;
    const auto r = plot();
    const auto a = toScreen (shape[(size_t) i]), b = toScreen (shape[(size_t) i + 1]);
    g.setFont (triad::stitch::enabled() ? juce::Font (stitch::body (11.5f, true)) : juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    const float w = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), text) + 10.0f;
    if (onlyIfRoom && b.x - a.x < w + 6.0f) return false;
    // Above the middle of the line, or under it when the line runs along the top.
    const auto middle = (a + b) * 0.5f;
    const bool above = middle.y - 24.0f >= r.getY();
    auto box = juce::Rectangle<float> (w, 17.0f).withCentre (middle.translated (0.0f, above ? -14.0f : 14.0f)).constrainedWithin (r);
    if (signs.covers (box)) { box = juce::Rectangle<float> (w, 17.0f).withCentre (middle.translated (0.0f, above ? 14.0f : -14.0f)).constrainedWithin (r); if (signs.covers (box)) return false; }   // aside for the selection's signs
    const auto colour = shapeColour();
    g.setColour (gridBackground.withAlpha (0.9f));
    g.fillRoundedRectangle (box, 4.0f);
    g.setColour (colour);
    if (! triad::stitch::enabled()) g.drawRoundedRectangle (box.reduced (0.5f), 4.0f, 1.0f);   // (no box round a word)
    g.drawText (text, box, juce::Justification::centred);
    return true;
}

void ShapeEditor::mouseMove (const juce::MouseEvent& e)
{
    const auto p = hitPoint (e.position), c = p < 0 ? hitCurve (e.position) : -1;
    if (p != hoverPoint || c != hoverCurve) { hoverPoint = p; hoverCurve = c; repaint(); }
    setMouseCursor (p >= 0 ? juce::MouseCursor::DraggingHandCursor : c >= 0 ? juce::MouseCursor::UpDownResizeCursor
                                                                         : juce::MouseCursor::CrosshairCursor);
}
juce::String ShapeEditor::getTooltip()
{
    if (hoverPoint >= 0) return hoverPoint == 0 || hoverPoint == (int) shape.size() - 1 ? "Drag it up or down" : "Drag, double-click to remove";
    return hoverCurve >= 0 ? "Drag to bend the line" : "Double-click for a point";
}
void ShapeEditor::mouseDown (const juce::MouseEvent& e)
{
    if (isShowing()) grabKeyboardFocus();
    if (selected.size() != shape.size()) selected.assign (shape.size(), false);
    if (e.mods.isPopupMenu()) { showMenu (e.position); return; }
    mouseStart = e.position;
    dragStart = shape;
    if (const int p = hitPoint (e.position); p >= 0)
    {
        if (e.mods.isShiftDown()) selected[(size_t) p] = ! selected[(size_t) p];
        else if (! selected[(size_t) p]) { selected.assign (shape.size(), false); selected[(size_t) p] = true; }
        drag = Drag::points;
        dragIndex = p;
        if (host != nullptr) host->beginEdit();
    }
    else if (const int c = hitCurve (e.position); c >= 0)
    {
        drag = Drag::curve;
        dragIndex = c;
        if (host != nullptr) host->beginEdit();
    }
    else
    {
        drag = Drag::select;
        selectionStart = e.mods.isShiftDown() ? selected : std::vector<bool> (shape.size(), false);
        selection = {};
    }
    updateSigns();   // (out of the way while something is dragged)
    repaint();
}
void ShapeEditor::mouseDrag (const juce::MouseEvent& e)
{
    const auto r = plot();
    if (drag == Drag::points && dragIndex >= 0 && dragIndex < (int) dragStart.size())
    {
        const bool snapping = snap && ! e.mods.isAltDown() && ! e.mods.isCommandDown();
        const auto& anchor = dragStart[(size_t) dragIndex];
        auto target = snapPoint ({ anchor.x + (e.position.x - mouseStart.x) / r.getWidth(),
                                   anchor.y - (e.position.y - mouseStart.y) / r.getHeight(), 0.0f }, snapping);
        float dx = target.x - anchor.x, dy = target.y - anchor.y;
        // Keep the order: moved points cannot pass a point that stays put, and the ends stay at 0 and 1.
        const int last = (int) dragStart.size() - 1;
        for (int i = 0; i <= last; ++i)
        {
            if (! selected[(size_t) i]) continue;
            if (i == 0 || i == last) continue;
            const bool leftFixed = ! selected[(size_t) i - 1] || i - 1 == 0;
            const bool rightFixed = ! selected[(size_t) i + 1] || i + 1 == last;
            if (leftFixed) dx = juce::jmax (dx, dragStart[(size_t) i - 1].x - dragStart[(size_t) i].x);
            if (rightFixed) dx = juce::jmin (dx, dragStart[(size_t) i + 1].x - dragStart[(size_t) i].x);
        }
        for (int i = 0; i <= last; ++i)
            if (selected[(size_t) i])
            {
                dy = juce::jlimit (-dragStart[(size_t) i].y, 1.0f - dragStart[(size_t) i].y, dy);
            }
        shape = dragStart;
        for (int i = 0; i <= last; ++i)
            if (selected[(size_t) i])
            {
                auto& p = shape[(size_t) i];
                if (i != 0 && i != last) p.x = juce::jlimit (0.0f, 1.0f, dragStart[(size_t) i].x + dx);
                p.y = juce::jlimit (0.0f, 1.0f, dragStart[(size_t) i].y + dy);
            }
        if (host != nullptr) host->setShape (shape, false);
        repaint();
    }
    else if (drag == Drag::curve && dragIndex >= 0 && dragIndex + 1 < (int) shape.size())
    {
        auto& a = shape[(size_t) dragIndex];
        const auto& b = shape[(size_t) dragIndex + 1];
        const float value = (r.getBottom() - e.position.y) / r.getHeight();
        if (! juce::exactlyEqual (a.y, b.y))
        {
            a.curve = e.mods.isPopupMenu() ? 0.0f : mod::curveForMidpoint ((value - a.y) / (b.y - a.y));
            if (host != nullptr) host->setShape (shape, false);
            repaint();
        }
    }
    else if (drag == Drag::select)
    {
        selection = juce::Rectangle<float> (mouseStart, e.position);
        for (size_t i = 0; i < shape.size(); ++i)
            selected[i] = selectionStart[i] || selection.contains (toScreen (shape[i]));
        repaint();
    }
}
void ShapeEditor::mouseUp (const juce::MouseEvent&)
{
    if (drag == Drag::points || drag == Drag::curve)
    {
        // Points dragged on top of each other become one.
        auto cleaned = mod::removeRedundant (shape);
        if (cleaned.size() != shape.size()) { shape = cleaned; selected.assign (shape.size(), false); }
        if (host != nullptr) host->setShape (shape, false);
        if (onChange) onChange();
    }
    drag = Drag::none;
    updateSigns();
    repaint();
}
void ShapeEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    drag = Drag::none;
    if (const int p = hitPoint (e.position); p >= 0)
    {
        if (p == 0 || p == (int) shape.size() - 1) return;   // the ends stay
        if (host != nullptr) host->beginEdit();
        shape.erase (shape.begin() + p);
    }
    else if (const int c = hitCurve (e.position); c >= 0)
    {
        if (host != nullptr) host->beginEdit();
        shape[(size_t) c].curve = 0.0f;
    }
    else
    {
        const auto r = plot();
        const auto p2 = snapPoint ({ (e.position.x - r.getX()) / r.getWidth(), (r.getBottom() - e.position.y) / r.getHeight(), 0.0f },
                                   snap && ! e.mods.isAltDown() && ! e.mods.isCommandDown());
        if (p2.x <= 0.0f || p2.x >= 1.0f) return;
        if (host != nullptr) host->beginEdit();
        auto at = std::upper_bound (shape.begin(), shape.end(), p2.x, [] (float x, const mod::Point& q) { return x < q.x; });
        const auto index = (size_t) std::distance (shape.begin(), at);
        mod::Point point = p2;
        if (index > 0) point.curve = shape[index - 1].curve;
        shape.insert (at, point);
    }
    selected.assign (shape.size(), false);
    commit (false);
}
void ShapeEditor::selectAll() { selected.assign (shape.size(), true); updateSigns(); repaint(); }
// ---- The signs over what is selected (0.26.0: Sound Stitch's) ----
std::pair<float, float> ShapeEditor::selectedStretch() const { float a = 1.0f, b = 0.0f; for (size_t i = 0; i < shape.size() && i < selected.size(); ++i) if (selected[i]) { a = juce::jmin (a, shape[i].x); b = juce::jmax (b, shape[i].x); } return { a, b }; }
bool ShapeEditor::canDo (int sign) const
{
    using E = stitch::EditSigns;
    if (sign == E::selectAll) return numSelected() < (int) shape.size();
    if (sign == E::remove && copiesPart()) { for (size_t i = 1; i + 1 < shape.size(); ++i) if (selected[i]) return true; return false; }   // (the first and the last stay)
    if (sign == E::paste) return ! clipPart.points.empty() || clipboard.size() >= 2;
    return true;
}
void ShapeEditor::doSign (int sign)
{
    using E = stitch::EditSigns; const float here = pasteAt >= 0.0f ? pasteAt : selectedStretch().first; pasteAt = -1.0f;
    const bool shift = juce::ModifierKeys::currentModifiers.isShiftDown();
    switch (sign)
    {
        case E::remove: if (copiesPart()) deleteSelected(); else apply ([] (const mod::Shape&) { return mod::flat (1.0f); }); break;   // (all of it: as the bin under the grid)
        case E::twice: { const int times = shift ? 3 : 2; onStretch ([times] (const mod::Shape& s) { return mod::repeated (s, times); }); break; }
        case E::half: onStretch (mod::halved); break;
        case E::left: moveWave (-1, shift); break;
        case E::right: moveWave (1, shift); break;
        case E::flipAcross: onStretch (mod::reversed); break;
        case E::flipOver: flipOver(); break;
        case E::selectAll: selectAll(); break;
        case E::toGrid: moveToGrid(); break;
        case E::paste: pasteShape (here); break;
        case E::reset: if (host != nullptr) { host->resetShape(); reload(); if (onChange) onChange(); } break;
        default: break;
    }
    updateSigns(); repaint();
}
void ShapeEditor::updateSigns()
{
    const LookScope scope (*this); const bool some = numSelected() >= 2;
    if (! triad::stitch::enabled() || drag != Drag::none || ! some) { signs.hide(); return; }
    const auto [a, b] = selectedStretch(); const auto r = plot(); std::vector<juce::Point<float>> points; for (const auto& p : shape) points.push_back (toScreen (p));
    for (int i = 0; i <= 120; ++i) { const float x = (float) i / 120.0f; points.push_back (toScreen ({ x, mod::evaluate (shape, x), 0.0f })); }   // (nor where the line itself is, if there is room elsewhere: nothing is drawn behind them)
    signs.colour = shapeColour(); signs.show (r, r.getX() + a * r.getWidth(), r.getX() + b * r.getWidth(), points, false);
}
void ShapeEditor::moveToGrid()
{
    const auto chosen = selected; const bool part = copiesPart(); const int cols = columns(), rows = snapRows();
    if (! part) { apply ([cols, rows] (const mod::Shape& s) { return mod::snapped (s, cols, rows); }); return; }
    // Only the points selected; none passes a point beside it that stays where it is.
    apply ([&] (const mod::Shape& s)
    {
        auto n = s; const auto near = [] (float v, int steps) { return steps > 0 ? (float) juce::roundToInt (v * (float) steps) / (float) steps : v; };
        for (size_t i = 0; i < n.size() && i < chosen.size(); ++i) if (chosen[i]) { n[i].y = near (n[i].y, rows); if (i > 0 && i + 1 < n.size()) n[i].x = juce::jlimit (n[i - 1].x, chosen[i + 1] ? 1.0f : s[i + 1].x, near (n[i].x, cols)); }
        return n;
    });
    if (chosen.size() == shape.size()) selected = chosen;
}
void ShapeEditor::flipOver()
{
    const auto chosen = selected; const bool part = copiesPart(), all = numSelected() == (int) shape.size();
    apply ([&] (const mod::Shape& s) { if (! part) return mod::flippedVertical (s); auto n = s; for (size_t i = 0; i < n.size() && i < chosen.size(); ++i) if (chosen[i]) n[i].y = 1.0f - n[i].y; return n; });
    if ((part || all) && chosen.size() == shape.size()) selected = chosen;
}
void ShapeEditor::onStretch (const std::function<mod::Shape (const mod::Shape&)>& operation)
{
    const auto [a, b] = selectedStretch(); const float from = a, wide = b - a;
    if (! copiesPart()) { const bool all = numSelected() == (int) shape.size(); apply (operation); if (all) selectAll(); return; }
    if (wide < 1.0e-4f) return;
    auto piece = mod::part (shape, from, from + wide); if (piece.size() < 2) return;
    for (auto& p : piece) p.x = juce::jlimit (0.0f, 1.0f, (p.x - from) / wide);
    piece = operation (piece); if (piece.size() < 2) return; for (auto& p : piece) p.x = from + p.x * wide;
    apply ([&] (const mod::Shape& s) { return mod::replaced (s, piece, from); });
    selected.assign (shape.size(), false); for (size_t i = 0; i < shape.size(); ++i) selected[i] = shape[i].x >= from - 1.0e-4f && shape[i].x <= from + wide + 1.0e-4f;
}
void ShapeEditor::drawRowSign (juce::Graphics& g, int which, juce::Point<float> centre, float size, juce::Colour c, double t)
{
    using E = stitch::EditSigns; using I = triad::ui::IconButton; juce::Graphics::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale (size).translated (centre));
    const auto box = [] (float w, float h, float dx = 0.0f, float dy = 0.0f) { return juce::Rectangle<float> (w, h).withCentre ({ dx, dy }); };
    const float move = t < 0.0 ? 0.0f : (float) (2.2 * std::sin (juce::MathConstants<double>::twoPi * t * 1.3) * std::exp (-t * 0.9));   // under the mouse it nods the way it goes
    switch (which)
    {
        case E::remove: I::drawIcon (g, I::Icon::trash, box (19.0f, 20.0f, 0.0f, move * 0.5f), c); break;
        case E::twice: triad::signs::drawSign (g, triad::signs::Sign::twice, {}, 0.72f, c, c, -1, false, t); break;
        case E::half: triad::signs::drawSign (g, triad::signs::Sign::half, {}, 0.72f, c, c, -1, false, t); break;
        case E::left: I::drawIcon (g, I::Icon::moveLeft, box (20.0f, 20.0f, -std::abs (move)), c); break;
        case E::right: I::drawIcon (g, I::Icon::moveRight, box (20.0f, 20.0f, std::abs (move)), c); break;
        case E::flipAcross: I::drawIcon (g, I::Icon::reverse, box (22.0f, 18.0f, move), c); break;
        case E::flipOver: I::drawIcon (g, I::Icon::flipVertical, box (18.0f, 21.0f, 0.0f, move), c); break;
        default: break;
    }
}
void ShapeEditor::deleteSelected()
{
    if (selected.size() != shape.size()) return;
    mod::Shape kept;
    for (size_t i = 0; i < shape.size(); ++i)
        if (! selected[i] || i == 0 || i + 1 == shape.size()) kept.push_back (shape[i]);
    if (kept.size() == shape.size()) return;
    if (host != nullptr) host->beginEdit();
    shape = kept;
    selected.assign (shape.size(), false);
    commit (false);
}
int ShapeEditor::numSelected() const
{
    return selected.size() == shape.size() ? (int) std::count (selected.begin(), selected.end(), true) : 0;
}
void ShapeEditor::moveWave (int direction, bool fine)
{
    const float step = (fine ? 0.125f : 1.0f) / (float) juce::jmax (1, columns()) * (float) (direction < 0 ? -1 : 1);
    if (const int count = numSelected(); count == 0 || count == (int) shape.size())
    {
        apply ([step] (const mod::Shape& s) { return mod::shifted (s, step); });
        if (count > 0) selectAll();
        return;
    }
    // The selected points: each run of them moves together, but not past the points either side of it (the first and
    // last points of the cycle stay at its ends).
    if (host != nullptr) host->beginEdit();
    const int n = (int) shape.size();
    int i = 1;
    while (i < n - 1)
    {
        if (! selected[(size_t) i]) { ++i; continue; }
        int j = i;
        while (j + 1 < n - 1 && selected[(size_t) j + 1]) ++j;
        const float room = step < 0.0f ? juce::jmax (step, shape[(size_t) i - 1].x - shape[(size_t) i].x)
                                       : juce::jmin (step, shape[(size_t) j + 1].x - shape[(size_t) j].x);
        for (int k = i; k <= j; ++k) shape[(size_t) k].x = juce::jlimit (0.0f, 1.0f, shape[(size_t) k].x + room);
        i = j + 1;
    }
    commit (false);
}
void ShapeEditor::copyShape()
{
    clipPart = {};
    if (copiesPart())
    {
        // From the first point selected to the last (one alone: that point), as they stand in the cycle.
        size_t first = shape.size(), last = 0;
        for (size_t i = 0; i < shape.size(); ++i) if (selected[i]) { first = juce::jmin (first, i); last = i; }
        for (size_t i = first; i <= last; ++i) clipPart.points.push_back (shape[i]);
        clipPart.next = shape[last].x;
        // As text a stretch is a whole wave of its own (to send to somebody, or to paste into another plug-in).
        auto whole = clipPart.points;
        const float x0 = whole.front().x, width = whole.back().x - x0;
        for (auto& p : whole) p.x = width > 1.0e-5f ? (p.x - x0) / width : p.x;
        mod::normalise (whole);
        ShapeEditor::clipboard = whole;
    }
    else ShapeEditor::clipboard = shape;
    clipPart.text = mod::toText (ShapeEditor::clipboard);
    juce::SystemClipboard::copyTextToClipboard (clipPart.text);
}
void ShapeEditor::cutShape()
{
    const bool some = copiesPart();
    copyShape();
    if (some) deleteSelected();
    else apply ([] (const mod::Shape&) { return mod::flat(); });   // the whole wave: as the bin
}
void ShapeEditor::pasteShape (float where)
{
    const auto text = juce::SystemClipboard::getTextFromClipboard();
    if (! clipPart.points.empty() && (text == clipPart.text || text.isEmpty()))
    {
        const auto piece = clipPart.points;
        const float width = piece.back().x - piece.front().x;
        const auto r = plot();
        const auto mouse = getMouseXYRelative().toFloat();
        float at = clipPart.next;
        if (where >= 0.0f) at = where;
        else if (isShowing() && isMouseOver() && r.contains (mouse)) at = snapPoint ({ (mouse.x - r.getX()) / r.getWidth(), 0.5f, 0.0f }, snap).x;
        at = juce::jlimit (0.0f, juce::jmax (0.0f, 1.0f - width), at);
        clipPart.next = at + width;
        apply ([&] (const mod::Shape& s) { return mod::replaced (s, piece, at); });
        for (size_t i = 0; i < shape.size(); ++i)
            for (const auto& p : piece)
                if (std::abs (shape[i].x - (at + p.x - piece.front().x)) < 1.0e-4f && std::abs (shape[i].y - p.y) < 1.0e-4f) selected[i] = true;
        updateSigns();
        repaint();
        return;
    }
    auto pasted = mod::fromText (text);
    if (pasted.size() < 2) pasted = ShapeEditor::clipboard;
    if (pasted.size() < 2) return;
    apply ([pasted] (const mod::Shape&) { return pasted; });
}
bool ShapeEditor::keyPressed (const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey) { deleteSelected(); return true; }
    if (mods.isCommandDown())
    {
        const auto c = juce::CharacterFunctions::toLowerCase (key.getTextCharacter() != 0 ? key.getTextCharacter() : (juce::juce_wchar) key.getKeyCode());
        if (c == 'a') { selectAll(); return true; }
        if (c == 'c') { copyShape(); return true; }
        if (c == 'x') { cutShape(); return true; }
        if (c == 'v') { pasteShape(); return true; }
        if (c == 'z' && ! mods.isShiftDown()) { undo(); return true; }
        if ((c == 'z' && mods.isShiftDown()) || c == 'y') { redo(); return true; }
    }
    return false;
}
// ---- USER folder ------------------------------------------------------------------------------------------
namespace triad::userShapes
{
static constexpr const char* extension = ".triadlfo";
juce::File folder (bool generated) { const auto f = TriadSettings::lfoShapeFolder(); return generated ? f.getChildFile ("Generated") : f; }
std::vector<Entry> load (bool generated)
{
    std::vector<Entry> list;
    for (const auto& f : folder (generated).findChildFiles (juce::File::findFiles, false, juce::String ("*") + extension))
    {
        auto shape = mod::fromText (f.loadFileAsString());
        if (shape.size() >= 2) list.push_back ({ f.getFileNameWithoutExtension(), std::move (shape), f });
    }
    std::sort (list.begin(), list.end(), [] (const Entry& a, const Entry& b) { return a.name.compareNatural (b.name) < 0; });
    return list;
}
static juce::File freeFile (const juce::File& in, const juce::String& wanted, const juce::File& except = {})
{
    auto base = juce::File::createLegalFileName (wanted.trim());
    if (base.isEmpty()) base = "My shape";
    auto f = in.getChildFile (base + extension);
    for (int n = 2; f.exists() && f != except; ++n) f = in.getChildFile (base + " " + juce::String (n) + extension);
    return f;
}
juce::File save (const juce::String& name, const mod::Shape& shape, bool generated)
{
    if (shape.size() < 2 || ! folder (generated).createDirectory()) return {};
    const auto f = freeFile (folder (generated), name);
    return f.replaceWithText (mod::toText (shape)) ? f : juce::File();
}
bool rename (const juce::File& f, const juce::String& newName)
{
    return f.existsAsFile() && f.moveFileTo (freeFile (f.getParentDirectory(), newName, f));
}
bool remove (const juce::File& f)
{
    return f.existsAsFile() && (f.moveToTrash() || f.deleteFile());
}
}

namespace triad::shapeNames
{
namespace
{
juce::File file() { return TriadSettings::lfoShapeFolder().getChildFile ("Names.xml"); }
struct Cache { juce::Time modified; juce::int64 size = -1; std::map<juce::String, juce::String> names; };
Cache& cache() { static Cache c; return c; }
juce::String keyOf (const juce::String& folder, const juce::String& usual) { return folder + " / " + usual; }
// Read again only when another window or plug-in wrote it (looked at a few times a second at most: every tile asks).
const std::map<juce::String, juce::String>& current()
{
    static juce::uint32 looked = 0; auto& c = cache(); const auto now = juce::Time::getMillisecondCounter(); if (c.size >= 0 && now - looked < 250) return c.names; looked = now;
    const auto f = file(); const auto modified = f.getLastModificationTime(); const auto size = f.existsAsFile() ? f.getSize() : 0; if (modified == c.modified && size == c.size) return c.names;
    c.modified = modified; c.size = size; c.names.clear(); if (auto xml = juce::XmlDocument::parse (f); xml != nullptr && xml->hasTagName ("TriadShapeNames")) for (auto* item : xml->getChildWithTagNameIterator ("Shape")) if (const auto name = item->getStringAttribute ("name"); name.isNotEmpty()) c.names[item->getStringAttribute ("of")] = name;
    return c.names;
}
}
juce::String of (const juce::String& folder, const juce::String& usual) { const auto& n = current(); if (n.empty()) return usual; const auto it = n.find (keyOf (folder, usual)); return it == n.end() ? usual : it->second; }
bool has (const juce::String& folder, const juce::String& usual) { return current().count (keyOf (folder, usual)) > 0; }
bool set (const juce::String& folder, const juce::String& usual, const juce::String& name)
{
    auto names = current(); const auto key = keyOf (folder, usual), n = name.trim(); if (n.isEmpty() || n == usual) names.erase (key); else names[key] = n;
    juce::XmlElement root ("TriadShapeNames"); for (const auto& [of_, now] : names) { auto* item = root.createNewChildElement ("Shape"); item->setAttribute ("of", of_); item->setAttribute ("name", now); }
    const auto f = file(); f.getParentDirectory().createDirectory(); const bool ok = root.writeTo (f); if (ok) { auto& c = cache(); c.names = std::move (names); c.modified = f.getLastModificationTime(); c.size = f.getSize(); } return ok;
}
}

// ---- The sound behind the grid -----------------------------------------------------------------------------------
namespace triad::ui
{
float waveHeight (float level)
{
    // As a clip in the playlist (its amplitude), lifted so tails and quiet sounds still show; 0.25.0 taller (Thomas), easing
    // in towards the edges of the grid so the loudest parts are not cut flat.
    if (shortSound().load (std::memory_order_relaxed)) return juce::jlimit (0.0f, 1.0f, std::pow (juce::jmax (0.0f, level), 0.6f));   // (0.26.0: the short look, as 0.24)
    return juce::jlimit (0.0f, 1.0f, eased (1.18f * std::pow (juce::jmax (0.0f, level), 0.62f)));
}
void drawWaveTrace (juce::Graphics& g, juce::Rectangle<float> plot, const std::array<float, triad::WaveTrace::bins>& level,
                    const std::array<int, triad::WaveTrace::bins>& age, juce::Colour colour, float thresholdDb)
{
    // 0.25.0 (Thomas: as clear, and lit the same way, as the BANDS tab's picture): the wave's outline as a bright line, a
    // fill strongest at its edges and fading to the middle; what is left of the cycle before, the same but faint.
    constexpr int bins = triad::WaveTrace::bins;
    const float mid = plot.getCentreY(), half = plot.getHeight() * 0.5f - 2.0f, step = plot.getWidth() / (float) bins;
    const float strength = ShapeEditor::soundStrength;
    // Only the steps that are to be drawn again (and a few more, so nothing shows where the part ends).
    const auto part = g.getClipBounds().toFloat();
    constexpr int every = 40;   // (drawn in pieces: SoundPicture.h)
    const int first = juce::jlimit (0, bins, ((int) std::floor ((part.getX() - plot.getX()) / step) - 4) / every * every), end = juce::jlimit (first, bins, ((int) std::ceil ((part.getRight() - plot.getX()) / step) + 4 + every - 1) / every * every);
    const PixelColumns columns (g, ShapeEditor::drawing);
    // The loudest of each step and its neighbours, softened a little: hits stay sharp, the line does not fray.
    std::array<float, bins> peaks, tops;
    for (int i = juce::jmax (0, first - 1); i < juce::jmin (bins, end + 1); ++i)
    {
        float v = level[(size_t) i];
        for (int k : { i - 1, i + 1 }) if (k >= 0 && k < bins && age[(size_t) k] == age[(size_t) i]) v = juce::jmax (v, level[(size_t) k]);
        peaks[(size_t) i] = v;
    }
    for (int i = first; i < end; ++i)
    {
        const auto at = [&] (int k) { k = juce::jlimit (0, bins - 1, k); return age[(size_t) k] == age[(size_t) i] ? peaks[(size_t) k] : peaks[(size_t) i]; };
        tops[(size_t) i] = waveHeight (0.25f * at (i - 1) + 0.5f * at (i) + 0.25f * at (i + 1)) * half;
    }
    const auto x = [&] (int k) { return plot.getX() + step * ((float) k + 0.5f); };
    // Where one piece ends and the next begins (before step k): on a whole pixel, and how tall the wave is there.
    const auto border = [&] (int k)
    {
        const float at = juce::jlimit (x (k - 1), x (k), columns.nearest (0.5f * (x (k - 1) + x (k)))), t = (at - x (k - 1)) / step;
        return juce::Point<float> (at, tops[(size_t) k - 1] + (tops[(size_t) k] - tops[(size_t) k - 1]) * t);
    };
    const auto shown = [&] (int k, int pass) { return k >= 0 && k < bins && age[(size_t) k] == pass && tops[(size_t) k] >= 0.5f; };
    for (int pass = 1; pass >= 0; --pass)
    {
        const float share = strength * (pass == 0 ? 1.0f : 0.3f);
        const auto lit = [&] (float a) { return colour.withAlpha (juce::jlimit (0.0f, 1.0f, a * share)); };
        juce::ColourGradient light (lit (0.56f), 0.0f, plot.getY(), lit (0.56f), 0.0f, plot.getBottom(), false);
        light.addColour (0.5, lit (0.14f));
        std::vector<juce::Path> lines;
        g.setGradientFill (light);
        for (int from = first; from < end; from += every)
            for (int i = from; i < juce::jmin (end, from + every);)
            {
                if (! shown (i, pass)) { ++i; continue; }
                int j = i;
                while (j + 1 < juce::jmin (end, from + every) && shown (j + 1, pass)) ++j;
                // (it goes on into the piece before, or the one after)
                const bool before = i == from && i > first && shown (i - 1, pass), after = j + 1 == from + every && j + 1 < end && shown (j + 1, pass);
                const auto left = before ? border (i) : juce::Point<float> (x (i) - step * 0.5f, 0.0f), right = after ? border (j + 1) : juce::Point<float> (x (j) + step * 0.5f, 0.0f);
                juce::Path fill, line;
                fill.startNewSubPath (left.x, mid - left.y);
                for (int k = i; k <= j; ++k) fill.lineTo (x (k), mid - tops[(size_t) k]);
                fill.lineTo (right.x, mid - right.y); fill.lineTo (right.x, mid + right.y);
                for (int k = j; k >= i; --k) fill.lineTo (x (k), mid + tops[(size_t) k]);
                fill.lineTo (left.x, mid + left.y);
                fill.closeSubPath();
                g.fillPath (fill);
                for (float side : { -1.0f, 1.0f })
                {
                    if (before) line.startNewSubPath (left.x, mid + side * left.y); else line.startNewSubPath (x (i), mid + side * tops[(size_t) i]);
                    for (int k = before ? i : i + 1; k <= j; ++k) line.lineTo (x (k), mid + side * tops[(size_t) k]);
                    if (after) line.lineTo (right.x, mid + side * right.y);
                }
                lines.push_back (std::move (line));
                i = j + 1;
            }
        g.setColour (lit (0.72f));   // (under the drawn line, which stays the brightest)
        for (const auto& line : lines) g.strokePath (line, juce::PathStrokeType (1.1f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
    }
    if (! std::isnan (thresholdDb))
    {
        const float h = waveHeight (juce::Decibels::decibelsToGain (thresholdDb)) * half;
        g.setColour (triad::stitch::quiet (0.7f));
        const float dashes[] { 4.0f, 4.0f };
        for (float y : { mid - h, mid + h })
            g.drawDashedLine (juce::Line<float> (plot.getX(), y, plot.getRight(), y), dashes, 2, 1.0f);
    }
}
}

namespace triad::ui
{
SpectrumBackdrop::SpectrumBackdrop()
    : samples ((size_t) fftSize), window ((size_t) fftSize), bins ((size_t) fftSize)
{
    for (int i = 0; i < fftSize; ++i)
    {
        window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) (fftSize - 1));
        windowSum += window[(size_t) i];
    }
}
void SpectrumBackdrop::paint (juce::Graphics& g, juce::Rectangle<float> plot, triad::SpectrumTap& tap, double sampleRate, float low, float high,
                              juce::Colour colour, int lowOrder, int highOrder, float viewLow, float viewHigh)
{
    // The BANDS picture's own line of sound (SoundPicture.h) and its light.
    viewLow = juce::jmax (1.0f, viewLow);
    viewHigh = juce::jmax (viewLow * 1.01f, viewHigh);
    const double rate = juce::jmax (8000.0, sampleRate), binHz = rate / (double) fftSize;
    tap.active.store (true);
    const double time = juce::Time::getMillisecondCounterHiRes() * 0.001, dt = juce::jlimit (0.0, 0.1, time - lastTime);
    lastTime = time;
    const auto w = tap.getWriteIndex();
    if (w != lastWrite && tap.read (samples.data(), fftSize))
    {
        lastWrite = w;
        silence = 0.0;
        for (size_t i = 0; i < (size_t) fftSize; ++i) bins[i] = { samples[i] * window[i], 0.0f };
        triad::fft (bins);
        feed.take (bins, windowSum, binHz, viewLow, viewHigh);
    }
    else silence += dt;
    if (silence > 0.2) feed.silence();
    feed.move (dt);
    constexpr int points = SoundFeed::points;
    // How much of the sound the band lets through at each point: worked out again only when it changes.
    const std::array<float, 7> key { viewLow, viewHigh, low, high, (float) lowOrder, (float) highOrder, (float) rate };
    if (key != shareKey)
    {
        shareKey = key;
        shares.resize ((size_t) points);
        const double span = std::log ((double) viewHigh / viewLow);
        for (int i = 0; i < points; ++i)
        {
            const float f = (float) (viewLow * std::exp (span * i / (points - 1)));
            float share = 1.0f;
            if (lowOrder > 0) share *= triad::CrossoverFilter::highMagnitude (lowOrder, f, low, rate); else if (f < low) share = 0.0f;
            if (highOrder > 0) share *= triad::CrossoverFilter::lowMagnitude (highOrder, f, high, rate); else if (f > high * 1.0001f) share = 0.0f;
            shares[(size_t) i] = std::pow (juce::jlimit (0.0f, 1.0f, share), 0.35f);
        }
    }
    const auto& sound = feed.line();
    const float bottom = plot.getBottom() - 1.0f, height = (bottom - plot.getY()) * 0.96f, strength = ShapeEditor::soundStrength;
    std::vector<juce::Point<float>> line ((size_t) points); std::vector<char> inked ((size_t) points);
    const auto draw = [&] (bool band)
    {
        for (int i = 0; i < points; ++i)
        {
            const float share = band ? shares[(size_t) i] : 1.0f;
            line[(size_t) i] = { plot.getX() + plot.getWidth() * (float) i / (float) (points - 1), bottom - sound[(size_t) i] * share * height };
            inked[(size_t) i] = share > 0.374f ? 1 : 0;   // (0.06 of the sound)
        }
        const auto lit = [&] (float a) { return (band ? colour.brighter (0.15f) : textColour).withAlpha (juce::jlimit (0.0f, 1.0f, a * strength)); };
        drawSoundLine (g, ShapeEditor::drawing, line, inked, bottom, juce::ColourGradient (lit (band ? 0.62f : 0.16f), 0.0f, plot.getY(), lit (band ? 0.16f : 0.05f), 0.0f, bottom, false),
                       lit (band ? 0.95f : 0.22f), band ? 1.3f : 1.0f);
    };
    const bool whole = lowOrder <= 0 && highOrder <= 0 && low <= viewLow * 1.001f && high >= viewHigh * 0.999f;
    if (! whole) draw (false);
    draw (true);
}
}

// ---- FAVORITES: the shapes marked with the heart ---------------------------------------------------------------
namespace triad::favouriteShapes
{
namespace
{
struct Cache { juce::Time modified; juce::int64 size = -1; std::vector<Entry> entries; juce::int64 version = 0; };
Cache& cache()
{
    static Cache c;
    return c;
}
std::vector<Entry>& current()
{
    // Read again only when the file changed (another window or plug-in may have marked a heart).
    auto& c = cache();
    const auto file = TriadSettings::favouriteShapesFile();
    const auto modified = file.getLastModificationTime();
    const auto size = file.existsAsFile() ? file.getSize() : 0;
    if (modified != c.modified || size != c.size)
    {
        c.modified = modified;
        c.size = size;
        c.entries.clear();
        if (auto xml = juce::XmlDocument::parse (file); xml != nullptr && xml->hasTagName ("TriadFavorites"))
            for (auto* item : xml->getChildWithTagNameIterator ("Item"))
            {
                auto shape = mod::fromXml (item->getChildByName ("TriadLfoShape"));
                if (shape.size() < 2) continue;
                auto key = item->getStringAttribute ("key");
                if (key.isEmpty()) key = keyOf (shape);
                c.entries.push_back ({ item->getStringAttribute ("name"), std::move (shape), key });
            }
        ++c.version;
    }
    return c.entries;
}
bool write (const std::vector<Entry>& entries)
{
    juce::XmlElement root ("TriadFavorites");
    for (const auto& e : entries)
    {
        auto* item = root.createNewChildElement ("Item");
        item->setAttribute ("name", e.name);
        item->setAttribute ("key", e.key);
        item->addChildElement (mod::toXml (e.shape, "TriadLfoShape").release());
    }
    const auto file = TriadSettings::favouriteShapesFile();
    file.getParentDirectory().createDirectory();
    const bool ok = root.writeTo (file);
    cache().size = -1;   // read again (the new list), whatever the file system's time resolution
    current();
    return ok;
}
}
// (A sidechain shape is the same one, however many times it is there: 0.29.0.)
juce::String keyOf (const mod::Shape& shape) { const int d = mod::duckOf (shape); return mod::toText (d < 0 ? shape : mod::duck (d, d == mod::numDucks() - 1 ? 4 : 1)); }
bool rename (const mod::Shape& shape, const juce::String& name)
{
    const auto key = keyOf (shape); auto list = current(); bool found = false; for (auto& e : list) if (e.key == key && e.name != name) { e.name = name; found = true; } return found && write (list);
}
std::vector<Entry> load() { return current(); }
bool contains (const mod::Shape& shape)
{
    const auto key = keyOf (shape);
    for (const auto& e : current()) if (e.key == key) return true;
    return false;
}
bool add (const juce::String& name, const mod::Shape& shape)
{
    if (shape.size() < 2 || contains (shape)) return false;
    auto list = current();
    list.insert (list.begin(), { name.isNotEmpty() ? name : juce::String ("Favorite"), shape, keyOf (shape) });   // newest first
    return write (list);
}
bool remove (const mod::Shape& shape)
{
    const auto key = keyOf (shape);
    auto list = current();
    const auto before = list.size();
    list.erase (std::remove_if (list.begin(), list.end(), [&key] (const Entry& e) { return e.key == key; }), list.end());
    return list.size() != before && write (list);
}
bool toggle (const juce::String& name, const mod::Shape& shape)
{
    if (contains (shape)) { remove (shape); return false; }
    add (name, shape);
    return contains (shape);
}
juce::int64 version() { current(); return cache().version; }
}

// ---- Shape panel: the grid, its toolbar and the palette ---------------------------------------------------
// ---- The browser (0.16.1) ---------------------------------------------------------------------------------------
struct ShapePanel::Browser final : public juce::Component
{
    explicit Browser (ShapePanel& o) : owner (o) { setTitle ("Presets"); }
    void resized() override { owner.layoutBrowser(); }
    void paint (juce::Graphics& g) override
    {
        g.setColour (panel);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 12.0f);
        if (! owner.presetButtons.empty()) return;
        const auto message = owner.search.isNotEmpty() ? "Nothing is called \"" + owner.search + "\""
                           : owner.paletteCategory == userFolder ? juce::String ("No saved shapes yet: press SAVE to keep the shape on the grid here")
                           : owner.paletteCategory == favouritesFolder ? juce::String ("No favorites yet: click the heart on a shape")
                                                                       : juce::String();
        g.setColour (dimTextColour);
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.drawText (message, owner.paletteArea, juce::Justification::centred);
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        if (! owner.oneRow) owner.paintGlass (g);
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override
    {
        const float delta = std::abs (wheel.deltaY) > std::abs (wheel.deltaX) ? wheel.deltaY : -wheel.deltaX;
        if (std::abs (delta) > 0.0f) owner.setPalettePage (owner.palettePage + (delta < 0.0f ? 1 : -1));
    }
    ShapePanel& owner;
};
ShapePanel::ShapePanel()
{
    addAndMakeVisible (editor);
    editor.onChange = [this] { updateToolbar(); refreshCurrent(); if (onChange) onChange(); };
    editor.onStep = [this] (const mod::Shape& was, bool again) { stepped (was, again); };
    stitch::setHint (lengthButton, "How long, right-click to type");
    for (auto* b : { &prevLength, &nextLength }) b->onType = [this] { typeLength(); };
    lengthButton.onType = [this] { typeLength(); };
    gridButton.onType = [this] { typeGrid(); };
    stitch::setHint (undoButton, "Undo"); stitch::setHint (redoButton, "Redo");
    lengthButton.onClick = [this] { showLengthMenu(); };
    prevLength.onClick = [this] { stepLength (-1); };
    nextLength.onClick = [this] { stepLength (1); };
    stitch::setHint (gridButton, "How fine, right-click to type");
    gridButton.onClick = [this] { showGridMenu(); }; editor.onGrid = [this] { updateToolbar(); };
    snapButton.setClickingTogglesState (true);
    { using triad::signs::Sign; triad::signs::setSign (snapButton, Sign::snap, "Snap", triad::signs::barScale); triad::signs::setSign (saveButton, Sign::save, "Save", triad::signs::barScale); triad::signs::setSign (doubleButton, Sign::twice, "2x", triad::signs::barScale); triad::signs::setSign (halfButton, Sign::half, "1/2", triad::signs::barScale); }
    stitch::setHint (snapButton, "Points stick to the grid", "Cmd: free");
    snapButton.onClick = [this] { editor.snap = snapButton.getToggleState(); };
    stitch::setHint (doubleButton, "Twice in the same time", "Shift: 3x");
    doubleButton.onClick = [this]
    {
        const int times = juce::ModifierKeys::currentModifiers.isShiftDown() ? 3 : 2;
        editor.apply ([times] (const mod::Shape& s) { return mod::repeated (s, times); });
    };
    stitch::setHint (halfButton, "Only its first half");
    halfButton.onClick = [this] { editor.apply (mod::halved); };
    clearButton.onClick = [this] { editor.apply ([] (const mod::Shape&) { return mod::flat (1.0f); }); forgetWalk(); };
    reverseButton.onClick = [this] { editor.apply (mod::reversed); };
    flipButton.onClick = [this] { editor.apply (mod::flippedVertical); };
    undoButton.onClick = [this] { if (editor.undo()) updateToolbar(); };
    redoButton.onClick = [this] { if (editor.redo()) updateToolbar(); };
    // Move the wave (or the points selected) by a grid step; Shift: an eighth of one (0.16.1).
    moveLeftButton.onClick = [this] { editor.moveWave (-1, juce::ModifierKeys::currentModifiers.isShiftDown()); };
    moveRightButton.onClick = [this] { editor.moveWave (1, juce::ModifierKeys::currentModifiers.isShiftDown()); };
    for (auto* c : std::initializer_list<juce::Component*> { &lengthButton, &prevLength, &nextLength, &gridButton, &snapButton, &clearButton,
                                                            &doubleButton, &halfButton, &moveLeftButton, &moveRightButton, &reverseButton, &flipButton,
                                                            &undoButton, &redoButton })
        addAndMakeVisible (*c);
    // The browser's FAVORITES and search (shown in the browser layout).
    favouritesButton.setButtonText (u8 ("\xe2\x99\xa5 FAVORITES"));
    stitch::setHint (favouritesButton, "The ones you liked");
    favouritesButton.onClick = [this] { toggleFavouritesFolder(); };
    searchBox.setTextToShowWhenEmpty ("Search", dimTextColour);
    if (triad::stitch::enabled()) stitch::typeLook (searchBox, accent, juce::Justification::centredLeft);   // typed in the hints' letters, no box
    searchBox.setIndents (34, 0);
    searchBox.onTextChange = [this] { setSearch (searchBox.getText()); };
    searchBox.onEscapeKey = [this] { searchBox.clear(); setSearch ({}); };
    // Preset palette: one category at a time.
    stitch::setHint (categoryButton, "Another folder");
    categoryButton.onClick = [this] { showCategoryMenu(); };
    addAndMakeVisible (categoryButton);
    {
        paletteCategory = validCategory (settings->getPaletteCategory());
    }
    stitch::setHint (saveButton, "Keep this shape");
    saveButton.onClick = [this]
    {
        const auto initial = "My shape " + juce::String ((int) triad::userShapes::load (false).size() + 1);
        if (askName == nullptr) { saveShapeToUser (initial); return; }
        juce::Component::SafePointer<ShapePanel> safe (this);
        askName ("Save this shape", initial, [safe] (const juce::String& name) { if (safe != nullptr) safe->saveShapeToUser (name); });
    };
    addAndMakeVisible (saveButton);
    prevPage.onClick = [this] { setPalettePage (palettePage - 1); };
    nextPage.onClick = [this] { setPalettePage (palettePage + 1); };
    pageLabel.setJustificationType (juce::Justification::centred);
    pageLabel.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    stitch::setHint (pageLabel, "Another page");
    pageLabel.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    pageLabel.addMouseListener (this, false);
    // In the browser: click the page number and type one (Thomas: "click where it has 1/200 and you can just pick a page").
    pageLabel.onEditorShow = [this]
    {
        const LookScope scope (*this);
        if (auto* typing = pageLabel.getCurrentTextEditor())
        {
            stitch::typeLook (*typing, stitch::accent());
            typing->setInputRestrictions (5, "0123456789");
            typing->setText (juce::String (palettePage + 1), false);
            typing->setJustification (juce::Justification::centred);
            typing->setCaretPosition (0); typing->setHighlightedRegion ({ 0, typing->getTotalNumChars() });
        }
    };
    pageLabel.onTextChange = [this]
    {
        if (const int typed = pageLabel.getText().getIntValue(); typed >= 1) setPalettePage (typed - 1);
        pageLabel.setText (juce::String (palettePage + 1) + " / " + juce::String (getNumPalettePages()), juce::dontSendNotification);
    };
    for (auto* c : std::initializer_list<juce::Component*> { &prevPage, &nextPage, &pageLabel }) addAndMakeVisible (*c);
    favouritesSeen = triad::favouriteShapes::version();
    rebuildPalette();
    startTimer (1000);
}
void ShapePanel::timerCallback()
{
    if (! isShowing()) return;
    const auto v = triad::favouriteShapes::version();
    if (v != favouritesSeen) { favouritesSeen = v; rebuildPalette(); }
}
void ShapePanel::toggleFavourite (int index)
{
    if (auto* b = dynamic_cast<ShapeButton*> (getPaletteButton (index)); b != nullptr && b->onHeart) b->onHeart();
}
bool ShapePanel::isPaletteFavourite (int index) const
{
    auto* b = dynamic_cast<ShapeButton*> (getPaletteButton (index));
    return b != nullptr && b->favourite;
}
ShapePanel::~ShapePanel() = default;
namespace
{
// The page each folder was left on (0.23.0, Thomas: "it doesn't save what page I'm on"): kept while the DAW runs, for
// every window (TIME's folders apart from the others), so a folder opens where it was left: after another tab, after
// picking a pattern, after closing and opening the window.
std::map<std::pair<bool, int>, int>& leftPages() { static std::map<std::pair<bool, int>, int> pages; return pages; }
int pageLeftOn (bool time, int category)
{
    const auto it = leftPages().find ({ time, category });
    return it == leftPages().end() ? 0 : it->second;
}
}
void ShapePanel::setHost (ShapeHost* h)
{
    const bool wasTime = timeHost();
    host = h;
    editor.setHost (h);
    // Triad Time's TIME envelope opens its own folders (and remembers the one chosen there); everything else Triad's.
    if (timeHost() != wasTime)
    {
        const int wanted = timeHost() ? settings->getTimePaletteCategory (timeFolder) : ducksFirst() ? settings->getVolumePaletteCategory() : settings->getPaletteCategory();
        const int category = validCategory (wanted);
        if (category != paletteCategory) { paletteCategory = category; palettePage = pageLeftOn (timeHost(), category); rebuildPalette(); }
        else if (layout == Layout::browser) rebuildPalette();
    }
    else if (layout == Layout::browser)
    {
        // The tiles in the envelope's colour (TIME's, VOLUME's), the one in use outlined; built again only for a new
        // colour (automation may switch patterns quickly).
        if (host != nullptr && host->getColour() != builtColour) rebuildPalette();
        else refreshCurrent();
    }
    updateToolbar();
}
int ShapePanel::validCategory (int category) const
{
    if (category == userFolder || category == generatedFolder || category == allFolder || category == favouritesFolder) return category;
    if (isTimeFolder (category)) return juce::jlimit (timeFolder, timeFolder + triad::timePresets::numFolders - 1, category);
    // Up to 0.25 the dice's shapes and "Extra" were folders of their own: now they are where their kind is.
    if (category >= numTypes && category < mod::numPresetCategories()) { static constexpr int now[] { 1, 4, 5, 6 }; return category - numTypes < 4 ? now[category - numTypes] : 1; }
    return juce::jlimit (0, numTypes - 1, category);
}
// ---- The shapes by type (0.26.0) --------------------------------------------------------------------------------------------------
namespace
{
const char* const typeNames[] { "Basic", "Squares", "Steps", "Triangles", "Angles", "Hard + curve", "Soft" };
const char* const typeWords[] { "Shape", "Square", "Steps", "Triangle", "Angle", "Curve", "Soft" };
struct TypeFolder { std::vector<int> presets; juce::StringArray names; };
const std::array<TypeFolder, ShapePanel::numTypes>& typeFolders()
{
    static const auto folders = []
    {
        // What was drawn by hand first; the preview sheets' shapes and the dice's after it, numbered. (The folder that had every preview
        // shape a second time is left out.)
        std::array<TypeFolder, ShapePanel::numTypes> f;
        for (int c = 0; c < mod::numPresetCategories(); ++c)
        {
            if (mod::isExtraCategory (c)) continue;
            for (const int i : mod::presetsIn (c))
            {
                static constexpr int same[] { 1, 4, 5, 6 };
                const int type = c < ShapePanel::numTypes ? c : c - ShapePanel::numTypes < 4 ? same[c - ShapePanel::numTypes] : ShapePanel::typeOf (mod::preset (i)); auto& to = f[(size_t) type]; const auto name = mod::presetName (i);
                to.presets.push_back (i); to.names.add (c < ShapePanel::numTypes && ! name.startsWith ("Extra ") ? name : juce::String (typeWords[type]) + " " + juce::String (to.names.size() + 1).paddedLeft ('0', 3));
            }
        }
        return f;
    }();
    return folders;
}
}
namespace
{
// 0.29.0 (Thomas: "sidechain shapes ... really important to have on the start"): BASIC as Triad Time shows it, seven to a line. The plain ones, a line of
// sidechain shapes with Pump 1/4, and the rest of them on the next page. The flat one is what the bin does: it stays in Everything and in the search.
const TypeFolder& duckingBasics()
{
    static const auto folder = []
    {
        TypeFolder f; const auto& all = typeFolders()[0];
        for (const char* name : { "Ramp down", "Ramp up", "Triangle", "Sine", "Square", "Saw 1/4", "Gate 1/8",
                                  "Sidechain 1", "Sidechain 2", "Sidechain 3", "Sidechain 4", "Sidechain 5", "Sidechain 6", "Pump 1/4",
                                  "Sidechain 7", "Sidechain 8", "Sidechain 9", "Sidechain 10", "Sidechain 11", "Sidechain 12", "Pump" })
            if (const int k = all.names.indexOf (name); k >= 0) { f.presets.push_back (all.presets[(size_t) k]); f.names.add (name); }
        return f;
    }();
    return folder;
}
}
const std::vector<int>& ShapePanel::presetsOf (int type) { return typeFolders()[(size_t) juce::jlimit (0, numTypes - 1, type)].presets; }
juce::String ShapePanel::presetTitle (int type, int position) { return typeFolders()[(size_t) juce::jlimit (0, numTypes - 1, type)].names[position]; }
int ShapePanel::typeOf (const mod::Shape& s)
{
    bool slope = false, curve = false, jump = false; std::vector<float> levels;
    const auto level = [&levels] (float y) { for (float l : levels) if (std::abs (l - y) < 0.02f) return; levels.push_back (y); };
    for (size_t i = 0; i + 1 < s.size(); ++i)
    {
        const float dx = s[i + 1].x - s[i].x, dy = std::abs (s[i + 1].y - s[i].y);
        if (dx < 1.0e-4f) { jump = jump || dy > 0.02f; continue; }
        level (s[i].y); if (dy > 0.01f) { slope = true; curve = curve || std::abs (s[i].curve) > 0.05f; level (s[i + 1].y); }
    }
    return ! slope ? (levels.size() <= 2 ? 1 : 2) : curve ? (jump ? 5 : 6) : jump ? 4 : 3;
}
namespace
{
// The browser's search: every word typed is in the name, or in the folder's name and the name together.
struct SearchWords
{
    explicit SearchWords (const juce::String& text) { words.addTokens (text.toLowerCase(), " ", {}); words.removeEmptyStrings(); }
    bool matches (const juce::String& name, const juce::String& folder) const
    {
        const auto n = name.toLowerCase(), both = folder.toLowerCase() + " " + n;
        for (const auto& w : words) if (! both.contains (w)) return false;
        return ! words.isEmpty();
    }
    juce::StringArray words;
};
}
namespace
{
// "PITCH + CHOPS" as one reads it.
juce::String spokenFolder (const char* t) { const juce::String s (t); return s.substring (0, 1) + s.substring (1).toLowerCase(); }
}
int ShapePanel::searchCount() const
{
    const SearchWords words (search);
    int count = 0;
    for (const bool dice : { false, true }) for (const auto& e : triad::userShapes::load (dice)) count += words.matches (e.name, dice ? "Generated" : "Saved") ? 1 : 0;
    for (int c = 0; c < numTypes; ++c)
        for (int i = 0; i < (int) presetsOf (c).size(); ++i) count += words.matches (triad::shapeNames::of (typeNames[c], presetTitle (c, i)), typeNames[c]) ? 1 : 0;
    for (int f = 0; f < triad::timePresets::numFolders; ++f)
        for (const int i : triad::timePresets::presetsIn (f)) count += words.matches (triad::shapeNames::of (triad::timePresets::folderNames[f], triad::timePresets::entries[i].name), triad::timePresets::folderNames[f]) ? 1 : 0;
    return count;
}
int ShapePanel::countOf (int category) const
{
    // Counted without building the shapes (Everything has over 10,000).
    if (category == userFolder || category == generatedFolder) return (int) triad::userShapes::load (category == generatedFolder).size();
    if (category == favouritesFolder) return (int) triad::favouriteShapes::load().size();
    if (isTimeFolder (category)) return (int) triad::timePresets::presetsIn (category - timeFolder).size();
    if (category == allFolder) { int n = triad::timePresets::numPresets; for (int c = 0; c < numTypes; ++c) n += (int) presetsOf (c).size(); return n; }
    if (category == 0 && ducksFirst()) return (int) duckingBasics().presets.size();
    return (int) presetsOf (category).size();
}
std::vector<ShapePanel::PaletteShape> ShapePanel::shapesOf (int category, int first, int count) const
{
    std::vector<PaletteShape> list; int at = 0;
    const auto wanted = [&] { const int k = at++; return k >= first && k < first + count; };   // (only those are built)
    const auto addType = [&] (int c, bool named) { const auto& in = presetsOf (c); for (int i = 0; i < (int) in.size(); ++i) if (wanted()) { const auto usual = presetTitle (c, i); list.push_back ({ (named ? juce::String (typeNames[c]) + " / " : juce::String()) + triad::shapeNames::of (typeNames[c], usual), mod::preset (in[(size_t) i]), {}, typeNames[c], usual }); } };
    const auto addTime = [&] (int f, bool named) { for (const int i : triad::timePresets::presetsIn (f)) if (wanted()) { const juce::String folder (triad::timePresets::folderNames[f]), usual (triad::timePresets::entries[i].name); list.push_back ({ (named ? spokenFolder (triad::timePresets::folderNames[f]) + " / " : juce::String()) + triad::shapeNames::of (folder, usual), triad::timePresets::shape (i), {}, folder, usual }); } };
    if (category < 0)
    {
        // The search. Each plug-in's own shapes first: Triad Time's TIME patterns, Triad's LFO shapes.
        const SearchWords words (search);
        for (const bool dice : { false, true }) for (auto& e : triad::userShapes::load (dice)) if (words.matches (e.name, dice ? "Generated" : "Saved") && wanted()) list.push_back ({ e.name, std::move (e.shape), e.file });
        const auto time = [&]
        {
            for (int f = 0; f < triad::timePresets::numFolders; ++f)
                for (const int i : triad::timePresets::presetsIn (f))
                    if (const auto name = triad::shapeNames::of (triad::timePresets::folderNames[f], triad::timePresets::entries[i].name); words.matches (name, triad::timePresets::folderNames[f]) && wanted())
                        list.push_back ({ name, triad::timePresets::shape (i), {}, triad::timePresets::folderNames[f], triad::timePresets::entries[i].name });
        };
        const auto types = [&]
        {
            for (int c = 0; c < numTypes; ++c)
                for (int i = 0; i < (int) presetsOf (c).size(); ++i)
                    if (const auto name = triad::shapeNames::of (typeNames[c], presetTitle (c, i)); words.matches (name, typeNames[c]) && wanted()) list.push_back ({ name, mod::preset (presetsOf (c)[(size_t) i]), {}, typeNames[c], presetTitle (c, i) });
        };
        if (timeHost()) { time(); types(); } else { types(); time(); }
        return list;
    }
    if (category == userFolder || category == generatedFolder) { for (auto& e : triad::userShapes::load (category == generatedFolder)) if (wanted()) list.push_back ({ e.name, std::move (e.shape), e.file }); }
    else if (category == favouritesFolder) { for (auto& e : triad::favouriteShapes::load()) if (wanted()) list.push_back ({ e.name, std::move (e.shape), {} }); }
    else if (isTimeFolder (category)) addTime (category - timeFolder, false);
    else if (category == allFolder)
    {
        // Every preset in one place: Triad's folders in order, then the TIME patterns (each named with its folder).
        for (int c = 0; c < numTypes; ++c) addType (c, true);
        for (int f = 0; f < triad::timePresets::numFolders; ++f) addTime (f, true);
    }
    else if (category == 0 && ducksFirst())
    {
        const auto& in = duckingBasics();
        for (int i = 0; i < (int) in.presets.size(); ++i) if (wanted()) list.push_back ({ triad::shapeNames::of (typeNames[0], in.names[i]), mod::preset (in.presets[(size_t) i]), {}, typeNames[0], in.names[i] });
    }
    else addType (juce::jlimit (0, numTypes - 1, category), false);
    return list;
}
juce::String ShapePanel::folderName (int category)
{
    if (category >= timeFolder && category < allFolder) return spokenFolder (triad::timePresets::folderNames[juce::jlimit (0, triad::timePresets::numFolders - 1, category - timeFolder)]);
    return category == allFolder ? "Everything" : category == favouritesFolder ? "Favorites" : category == userFolder ? "Saved" : category == generatedFolder ? "Generated" : typeNames[juce::jlimit (0, numTypes - 1, category)];
}
namespace
{
int oneBeat() { static const int i = [] { const auto& all = mod::lengths(); for (int k = 0; k < (int) all.size(); ++k) if (all[(size_t) k].column == 1 && juce::exactlyEqual (all[(size_t) k].beats, 1.0)) return k; return mod::defaultLength(); }(); return i; }
}
bool ShapePanel::saysSidechain (const PaletteShape& e) const
{
    return ducksFirst() && ! timeHost() && (e.name + " / " + e.usual + " / " + e.folder).removeCharacters (" -_").containsIgnoreCase ("sidechain");
}
void ShapePanel::use (const mod::Shape& chosen, bool sidechain)
{
    // (PUMP 1/4 is one of them in Triad Time; for Triad's LFOs it stays four in its bar.)
    const int d = mod::duckOf (chosen); const bool ducks = d >= 0 && (d < mod::numDucks() - 1 || ducksFirst()); auto next = ducks ? mod::duck (d, 1) : chosen; sidechain = sidechain || ducks;
    if (host != nullptr)
    {
        const int was = host->getLength(); const auto text = mod::toText (editor.getShape()); const auto before = lengthBefore.find (walkPlace);
        if (sidechain && was != oneBeat() && host->allowsLength (oneBeat())) { lengthBefore[walkPlace] = was; host->setLength (oneBeat()); }
        else if (! sidechain && before != lengthBefore.end()) { if (was == oneBeat()) host->setLength (before->second); lengthBefore.erase (before); }
        if (const int now = host->getLength(); now != was) { auto s = next; mod::normalise (s); took.push_back ({ walkPlace, text, mod::toText (s), was, now }); if (took.size() > 100) took.erase (took.begin()); }
    }
    editor.apply ([&next] (const mod::Shape&) { return next; });
}
void ShapePanel::stepped (const mod::Shape& was, bool again)
{
    if (host == nullptr) return; const auto from = mod::toText (was), to = mod::toText (editor.getShape()); const int length = host->getLength();
    for (auto t = took.rbegin(); t != took.rend(); ++t)
        if (t->place == walkPlace && from == (again ? t->was : t->now) && to == (again ? t->now : t->was) && length == (again ? t->lengthWas : t->lengthNow))
        {
            const int next = again ? t->lengthNow : t->lengthWas; if (next == oneBeat()) lengthBefore[walkPlace] = length; else lengthBefore.erase (walkPlace);
            host->setLength (next); return;
        }
}
juce::String ShapePanel::gridKey() const
{
    const auto key = triad::favouriteShapes::keyOf (editor.getShape());
    if (host == nullptr || ! ducksFirst() || host->getLength() != oneBeat()) return key;
    static const auto one = triad::favouriteShapes::keyOf (mod::duck (mod::numDucks() - 1, 1)), four = triad::favouriteShapes::keyOf (mod::duck (mod::numDucks() - 1, 4)); return key == one ? four : key;
}
std::unique_ptr<juce::Button> ShapePanel::makeTile (const PaletteShape& entry, bool named, std::function<void()> used)
{
    auto b = std::make_unique<ShapeButton> (entry.name, entry.shape, named && host != nullptr ? host->getColour() : accent);
    b->showName = named;
    if (const int d = mod::duckOf (entry.shape); d >= 0 && (d < mod::numDucks() - 1 || ducksFirst())) b->showOneBeat (d);
    b->current = triad::favouriteShapes::keyOf (entry.shape) == gridKey();
    b->onClick = [this, shape = entry.shape, side = saysSidechain (entry), used] { use (shape, side); if (used) used(); };
    b->favourite = triad::favouriteShapes::contains (entry.shape);
    b->onHeart = [this, name = entry.name, shape = entry.shape, button = b.get()]
    {
        const bool now = triad::favouriteShapes::toggle (name, shape);
        favouritesSeen = triad::favouriteShapes::version();
        if (host != nullptr) host->setStatus (now ? "Added \"" + name + "\" to FAVORITES" : "Removed \"" + name + "\" from FAVORITES");
        if (paletteCategory == favouritesFolder)
        {
            juce::Component::SafePointer<ShapePanel> safe (this);
            juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->rebuildPalette(); });   // it leaves the folder (not while its button is busy)
        }
        else { button->favourite = now; button->repaint(); }
    };
    b->onMenu = [this, entry] { showShapeMenu (entry); };   // (0.29.0: every shape, Triad's own too)
    return b;
}
void ShapePanel::rebuildPalette()
{
    for (auto& b : presetButtons) removeChildComponent (b.get());
    presetButtons.clear();
    const int size = pageSize(), pages = getNumPalettePages();
    palettePage = juce::jlimit (0, pages - 1, palettePage);
    builtColour = host != nullptr ? host->getColour() : accent;
    for (const auto& entry : shapesOf (search.isNotEmpty() ? -1 : paletteCategory, palettePage * size, size))
    {
        auto b = makeTile (entry, layout == Layout::browser, {});
        paletteParent().addAndMakeVisible (*b);
        presetButtons.push_back (std::move (b));
    }
    categoryButton.setButtonText ((search.isNotEmpty() ? juce::String ("Search") : paletteFolderName()) + u8 (" \xe2\x96\xbe"));
    favouritesButton.setToggleState (paletteCategory == favouritesFolder && search.isEmpty(), juce::dontSendNotification);
    pageLabel.setText (juce::String (palettePage + 1) + (layout == Layout::browser ? " / " : "/") + juce::String (pages), juce::dontSendNotification);
    prevPage.setEnabled (palettePage > 0);
    nextPage.setEnabled (palettePage < pages - 1);
    resized();
    if (browser != nullptr) { layoutBrowser(); browser->repaint(); }
    repaint();
    if (onWalk) { refreshWalk(); onWalk(); }
}
// ---- 714: from one preset of the section to the next --------------------------------------------------------
void ShapePanel::refreshWalk()
{
    const auto now = juce::String (paletteCategory) + (timeHost() ? "t|" : "|") + search; const bool changes = search.isNotEmpty() || paletteCategory == userFolder || paletteCategory == generatedFolder || paletteCategory == favouritesFolder;
    if (now == walkOf && ! changes) return;   // (Triad's own never change)
    walkOf = now; walkNames.clearQuick(); walkKeys.clear();
    for (const auto& e : shapesOf (search.isNotEmpty() ? -1 : paletteCategory, 0, 1 << 30)) { walkNames.add (e.name.upToFirstOccurrenceOf (":", false, false).trim()); walkKeys.push_back (triad::favouriteShapes::keyOf (e.shape)); }
}
ShapePanel::Walk ShapePanel::getWalk()
{
    if (walkOf.isEmpty()) refreshWalk();
    Walk w { walkNames, -1, search.isNotEmpty() ? juce::String ("Search") : paletteFolderName() }; const auto on = gridKey(); auto& was = walkAt[walkPlace]; const int before = was.first == walkOf ? walkNames.indexOf (was.second) : -1;
    if (before >= 0 && walkKeys[(size_t) before] == on) w.at = before; else if (const auto it = std::find (walkKeys.begin(), walkKeys.end(), on); it != walkKeys.end()) w.at = (int) (it - walkKeys.begin()); else w.at = before;
    if (w.at >= 0) was = { walkOf, walkNames[w.at] }; return w;
}
void ShapePanel::walkTo (int index)
{
    if (walkOf.isEmpty()) refreshWalk(); const auto one = shapesOf (search.isNotEmpty() ? -1 : paletteCategory, index, 1); if (index < 0 || one.empty()) return;
    walkAt[walkPlace] = { walkOf, one.front().name.upToFirstOccurrenceOf (":", false, false).trim() }; use (one.front().shape, saysSidechain (one.front())); setPalettePage (index / pageSize());
}
void ShapePanel::setWalkPlace (const juce::String& place) { walkPlace = place; }
void ShapePanel::forgetWalk() { walkAt.erase (walkPlace); if (onWalk) onWalk(); }
int ShapePanel::getNumPalettePages() const
{
    const int count = search.isNotEmpty() ? searchCount() : countOf (paletteCategory);
    return juce::jmax (1, (count + pageSize() - 1) / pageSize());
}
void ShapePanel::setPaletteCategory (int category)
{
    category = validCategory (category);
    if (search.isNotEmpty())
    {
        // Choosing a folder ends a search.
        search = {};
        searchBox.clear();
        paletteCategory = -1;
    }
    if (category == paletteCategory && ! presetButtons.empty()) return;
    paletteCategory = category;
    palettePage = search.isEmpty() ? pageLeftOn (timeHost(), category) : 0;
    if (timeHost()) settings->setTimePaletteCategory (category);
    else if (ducksFirst()) settings->setVolumePaletteCategory (category);
    else settings->setPaletteCategory (category);
    rebuildPalette();
}
void ShapePanel::setPalettePage (int page)
{
    page = juce::jlimit (0, getNumPalettePages() - 1, page);
    if (search.isEmpty()) leftPages()[{ timeHost(), paletteCategory }] = page;
    if (page == palettePage) return;
    palettePage = page;
    rebuildPalette();
}
void ShapePanel::mouseUp (const juce::MouseEvent& e)
{
    // The strip's page number opens the page menu; the browser's is typed into (a click edits it).
    if (e.eventComponent == &pageLabel && layout == Layout::strip && getNumPalettePages() > 1) showPageMenu();
}
void ShapePanel::showPageMenu()
{
    using namespace triad::ink; Sheet s; const int pages = getNumPalettePages(); s.lamp = host != nullptr ? host->getColour() : stitch::accent();
    if (paletteCategory == allFolder)
    {
        // All: where each folder starts.
        s.title = "Folders"; Part p; int start = 0;
        const auto addFolder = [&] (const juce::String& name, int count)
        {
            if (count <= 0) return;
            const int page = start / pageSize(); Entry e; e.id = page + 1; e.word = name; e.note = "p. " + juce::String (page + 1); e.lit = palettePage >= page && palettePage <= (start + count - 1) / pageSize(); p.entries.push_back (std::move (e));
            start += count;
        };
        for (int c = 0; c < numTypes; ++c) addFolder (typeNames[c], countOf (c));
        for (int f = 0; f < triad::timePresets::numFolders; ++f) addFolder ("Triad Time: " + folderName (timeFolder + f), countOf (timeFolder + f));
        s.parts.push_back (std::move (p));
    }
    else { s.title = "Page"; Part p { Part::words, {}, {}, 0 }; for (int k = 0; k < pages; ++k) { Entry e; e.id = k + 1; e.word = juce::String (k + 1); e.lit = k == palettePage; p.entries.push_back (std::move (e)); } s.parts.push_back (std::move (p)); }
    juce::Component::SafePointer<ShapePanel> safe (this);
    show (std::move (s), pageLabel, [safe] (int choice) { if (safe != nullptr && choice > 0) safe->setPalettePage (choice - 1); });
}
void ShapePanel::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (paletteArea.contains (e.getEventRelativeTo (this).getPosition()) && getNumPalettePages() > 1)
    {
        const float delta = std::abs (wheel.deltaY) > std::abs (wheel.deltaX) ? wheel.deltaY : -wheel.deltaX;
        if (std::abs (delta) > 0.0f) setPalettePage (palettePage + (delta < 0.0f ? 1 : -1));
        return;
    }
    Component::mouseWheelMove (e, wheel);
}
juce::File ShapePanel::saveShapeToUser (const juce::String& name)
{
    const auto file = triad::userShapes::save (name, host != nullptr ? host->getShape() : editor.getShape());
    if (file == juce::File())
    {
        if (host != nullptr) host->setStatus ("Could not save the shape");
        return {};
    }
    if (host != nullptr) host->setStatus ("Saved \"" + file.getFileNameWithoutExtension() + "\"");
    paletteCategory = userFolder;
    if (timeHost()) settings->setTimePaletteCategory (userFolder);
    else if (ducksFirst()) settings->setVolumePaletteCategory (userFolder);
    else settings->setPaletteCategory (userFolder);
    const auto list = shapesOf (userFolder, 0, 1 << 30);
    for (int k = 0; k < (int) list.size(); ++k)
        if (list[(size_t) k].file == file) palettePage = k / pageSize();
    rebuildPalette();
    return file;
}
juce::File ShapePanel::keepGenerated()
{
    const auto shape = host != nullptr ? host->getShape() : editor.getShape(); const auto key = triad::favouriteShapes::keyOf (shape);
    juce::File file; for (const auto& e : triad::userShapes::load (true)) if (triad::favouriteShapes::keyOf (e.shape) == key) file = e.file;   // (Save after the check: once is enough)
    if (file == juce::File()) { const juce::String word (typeWords[typeOf (shape)]); int n = 1; while (triad::userShapes::folder (true).getChildFile (word + " " + juce::String (n) + ".triadlfo").exists()) ++n; file = triad::userShapes::save (word + " " + juce::String (n), shape, true); }
    if (host != nullptr) host->setStatus (file == juce::File() ? juce::String ("Could not save the shape") : "Saved \"" + file.getFileNameWithoutExtension() + "\" in Generated");
    if (file != juce::File()) { const auto list = triad::userShapes::load (true); for (int k = 0; k < (int) list.size(); ++k) if (list[(size_t) k].file == file) { if (paletteCategory == generatedFolder && search.isEmpty()) rebuildPalette(); goTo (generatedFolder, k); } }   // 0.29.0: and it is shown there
    return file;
}
void ShapePanel::goTo (int category, int index)
{
    setPaletteCategory (category); setPalettePage (juce::jmax (0, index) / pageSize()); refreshCurrent();
}
bool ShapePanel::goToShown()
{
    if (search.isNotEmpty()) return false; if (const auto w = getWalk(); w.at >= 0 && walkKeys[(size_t) w.at] == gridKey()) { setPalettePage (w.at / pageSize()); refreshCurrent(); return true; }
    // Where each of Triad's own shapes stands, worked out once.
    static std::map<juce::String, std::pair<int, int>> all[2]; const bool time = timeHost(); auto& places = all[time ? 1 : 0];
    if (places.empty()) for (int f = 0; f < (time ? triad::timePresets::numFolders : numTypes); ++f) { const int category = time ? timeFolder + f : f; int i = 0; for (const auto& e : shapesOf (category, 0, 1 << 30)) places.insert ({ triad::favouriteShapes::keyOf (e.shape), { category, i++ } }); }
    const auto it = places.find (gridKey()); if (it == places.end()) return false; goTo (it->second.first, it->second.second); if (onWalk) onWalk(); return true;
}
void ShapePanel::renameShape (const PaletteShape& e, const juce::String& wanted)
{
    const auto name = wanted.trim(); if (name.isEmpty()) return;
    if (e.file != juce::File()) { if (! triad::userShapes::rename (e.file, name)) { if (host != nullptr) host->setStatus ("Could not rename the shape"); return; } }
    else if (e.usual.isNotEmpty()) { if (! triad::shapeNames::set (e.folder, e.usual, name)) { if (host != nullptr) host->setStatus ("Could not rename the shape"); return; } }
    triad::favouriteShapes::rename (e.shape, name); favouritesSeen = triad::favouriteShapes::version(); if (host != nullptr) host->setStatus ("Renamed to \"" + name + "\""); namesChanged();
}
void ShapePanel::showShapeMenu (const PaletteShape& e)
{
    enum { renameId = 1, deleteId, folderId, usualId };
    const auto shown = e.name.fromLastOccurrenceOf (" / ", false, false).isNotEmpty() ? e.name.fromLastOccurrenceOf (" / ", false, false) : e.name;
    juce::PopupMenu menu_; menu_.addSectionHeader (shown); menu_.addItem (renameId, "Rename", askName != nullptr);
    if (e.usual.isNotEmpty() && triad::shapeNames::has (e.folder, e.usual)) menu_.addItem (usualId, "Its own name again");
    if (e.file != juce::File()) { menu_.addItem (deleteId, "Delete"); menu_.addSeparator(); menu_.addItem (folderId, "Show the folder"); }
    juce::Component::SafePointer<ShapePanel> safe (this);
    triad::ink::show (menu_, *this, [safe, e, shown] (int choice)
    {
        if (safe == nullptr) return;
        if (choice == renameId && safe->askName != nullptr) safe->askName ("Rename this shape", shown, [safe, e] (const juce::String& name) { if (safe != nullptr) safe->renameShape (e, name); });
        else if (choice == usualId) safe->renameShape (e, e.usual);
        else if (choice == deleteId) { triad::userShapes::remove (e.file); safe->namesChanged(); }
        else if (choice == folderId) e.file.revealToUser();
    }, true);
}
// ---- The folders' menu (0.26.0, his pick 52) ----------------------------------------------------------------------------------------
struct ShapePanel::Menu final : juce::Component, private juce::Timer
{
    static constexpr int columns = 4, rows = 3, cardW = 91, cardH = 80, gap = 9, left = 214, top = 22, toTime = -1, toShapes = -2;
    explicit Menu (ShapePanel& s) : p (s)
    {
        setWantsKeyboardFocus (true); stitch::setSurface (*this, juce::Colours::black);
        side.size = 13.6f; side.colour = [] { return stitch::accent(); }; side.onPick = [this] (int i) { pick (i); }; side.onOver = [this] (int i) { over = i; since = juce::Time::getMillisecondCounterHiRes(); };
        stitch::setHint (side, "Open this folder"); addAndMakeVisible (side);
        prev.onClick = [this] { turn (-1); }; next.onClick = [this] { turn (1); }; addAndMakeVisible (prev); addAndMakeVisible (next);
    }
    ~Menu() override { stopTimer(); }
    void open (juce::Component& over_, juce::Rectangle<int> from)
    {
        over_.addAndMakeVisible (*this); setBounds (over_.getLocalBounds());
        box = juce::Rectangle<int> (from.getX() - 12, from.getY() - 8 - menuHeight, menuWidth, menuHeight).constrainedWithin (getLocalBounds().reduced (8));
        side.setBounds (box.getX() + 26 - (int) triad::stitch::GrowList::inset, box.getY() + top - 8, left - 26 - 26 + (int) triad::stitch::GrowList::inset, menuHeight - top); const int y = box.getY() + top + rows * (cardH + gap) + 4;
        next.setBounds (box.getRight() - 26 - triad::stitch::StepWord::width, y, triad::stitch::StepWord::width, 28); prev.setBounds (next.getX() - 62 - triad::stitch::StepWord::width, y, triad::stitch::StepWord::width, 28);
        time = p.timeHost() ? p.paletteCategory >= numTypes || p.paletteCategory < 0 : p.isTimeFolder (p.paletteCategory); fill(); show (p.search.isNotEmpty() ? ids.front() : p.paletteCategory, false);
        toFront (false); if (isShowing()) grabKeyboardFocus(); startTimerHz (30);
    }
    void fill()
    {
        const auto counted = [] (int n) { return n < 1000 ? juce::String (n) : juce::String (n / 1000) + "," + juce::String (n % 1000).paddedLeft ('0', 3); };
        std::vector<triad::stitch::GrowList::Item> items; ids.clear(); const auto add = [&] (int id, bool space = false, juce::Colour heart = {}) { items.push_back ({ folderName (id), counted (p.countOf (id)), heart, space }); ids.push_back (id); };
        add (favouritesFolder, false, heartColour); add (userFolder); add (generatedFolder);
        if (time) for (int f = 0; f < triad::timePresets::numFolders; ++f) add (timeFolder + f, f == 0); else for (int c = 0; c < numTypes; ++c) add (c, c == 0);
        int other = 0; if (time) for (int c = 0; c < numTypes; ++c) other += p.countOf (c); else other = triad::timePresets::numPresets;
        items.push_back ({ time ? "LFO shapes" : "Triad Time", counted (other), {}, true }); ids.push_back (time ? toShapes : toTime); add (allFolder); side.setItems (std::move (items));
    }
    // A folder's shapes at the right.
    void show (int id, bool glide = true)
    {
        const auto at = std::find (ids.begin(), ids.end(), id); side.choose (at == ids.end() ? 0 : (int) std::distance (ids.begin(), at), glide);
        folder = id == toTime ? timeFolder : id == toShapes ? 0 : at == ids.end() ? ids.front() : id; chosen = id; page = 0; if (id == p.paletteCategory && p.search.isEmpty()) page = p.palettePage * p.pageSize() / (columns * rows); cards_();
    }
    int pages() const { return juce::jmax (1, (p.countOf (folder) + columns * rows - 1) / (columns * rows)); }
    void turn (int by) { const int q = juce::jlimit (0, pages() - 1, page + by); if (q != page) { page = q; cards_(); } }
    void cards_()
    {
        page = juce::jlimit (0, pages() - 1, page); cards.clear(); int i = 0;
        for (const auto& e : p.shapesOf (folder, page * columns * rows, columns * rows))
        {
            // 0.29.0 (Thomas: "the bottom area doesn't change"): the row under the grid goes to this folder, to the page with this shape.
            auto b = p.makeTile (e, false, [this, in = folder, at = page * columns * rows + i] { p.goTo (in, at); leave(); });
            b->setBounds (box.getX() + left + (i % columns) * (cardW + gap), box.getY() + top + (i / columns) * (cardH + gap), cardW, cardH); addAndMakeVisible (*b); cards.push_back (std::move (b)); ++i;
        }
        const bool more = pages() > 1; prev.setVisible (more); next.setVisible (more); prev.setEnabled (page > 0); next.setEnabled (page < pages() - 1); repaint (box);
    }
    void pick (int i)
    {
        const int id = ids[(size_t) i];
        if (id == toTime || id == toShapes) { time = id == toTime; fill(); show (time ? timeFolder : 0, false); over = -1; return; }   // (the other plug-in's folders)
        p.setPaletteCategory (id); leave();
    }
    // Closed at once, taken away a moment later (what was clicked is still busy).
    void leave()
    {
        stopTimer(); setVisible (false); juce::Component::SafePointer<ShapePanel> safe (&p); const juce::Component* me = this;
        juce::MessageManager::callAsync ([safe, me] { if (safe != nullptr && safe->menu.get() == me && ! safe->isMenuOpen()) safe->closeMenu(); });
    }
    void timerCallback() override
    {
        if (! p.isShowing()) { leave(); return; }   // (another page of the window)
        // The mouse rests on a folder: its shapes. (On its way to them it crosses others: those do not open.)
        if (over >= 0 && over < (int) ids.size() && ids[(size_t) over] != chosen && juce::Time::getMillisecondCounterHiRes() - since > 110.0) show (ids[(size_t) over]);
    }
    bool ownFolder() const { return folder == userFolder || folder == generatedFolder; }
    juce::Rectangle<float> folderWord() const { return { (float) (box.getX() + left), (float) prev.getY(), 104.0f, 28.0f }; }
    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colours::black); g.fillRoundedRectangle (box.toFloat(), 16.0f); const auto quiet = triad::stitch::quiet (0.42f);
        if (pages() > 1) { g.setColour (triad::stitch::quiet (0.6f)); g.setFont (stitch::body (12.5f, true)); g.drawText (juce::String (page + 1) + " / " + juce::String (pages()), juce::Rectangle<int>::leftTopRightBottom (prev.getRight(), prev.getY(), next.getX(), next.getBottom()), juce::Justification::centred, false); }
        if (cards.empty()) { g.setColour (quiet); g.setFont (stitch::body (13.5f, true)); g.drawText (folder == generatedFolder ? "Save under the dice keeps a shape here" : folder == userFolder ? "Save keeps a shape here" : "Click a heart to keep a shape here", box.withTrimmedLeft (left).withTrimmedRight (20).withHeight (menuHeight - 40), juce::Justification::centred, true); }
        if (ownFolder() && ! cards.empty()) lights.draw (g, 0, folderWord(), "Show the folder", stitch::body (12.5f, true), juce::Justification::centredLeft, quiet, stitch::accent().brighter (0.15f), -1);
    }
    void mouseMove (const juce::MouseEvent& e) override { const bool on = ownFolder() && ! cards.empty() && folderWord().contains (e.position); lights.over (on ? 0 : -1); setMouseCursor (on ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseExit (const juce::MouseEvent&) override { lights.over (-1); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (ownFolder() && ! cards.empty() && folderWord().contains (e.position)) { lights.press (0); const auto f = triad::userShapes::folder (folder == generatedFolder); f.createDirectory(); f.revealToUser(); return; }
        if (! box.contains (e.getPosition())) leave();
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { if (! box.contains (e.getEventRelativeTo (this).getPosition())) return; const float d = std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : -w.deltaX; if (std::abs (d) > 0.0f) turn (d < 0.0f ? 1 : -1); }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { leave(); return true; }
        const int n = (int) ids.size(), i = side.getChosen(); if (k == juce::KeyPress::downKey || k == juce::KeyPress::upKey) { over = -1; show (ids[(size_t) ((i + (k == juce::KeyPress::downKey ? 1 : n - 1)) % n)]); return true; }
        if (k == juce::KeyPress::rightKey || k == juce::KeyPress::leftKey) { turn (k == juce::KeyPress::rightKey ? 1 : -1); return true; }
        if (k == juce::KeyPress::returnKey) { pick (i); return true; }
        return false;
    }
    ShapePanel& p; triad::stitch::GrowList side; triad::stitch::StepWord prev { -1, "The page before" }, next { 1, "The page after" }; triad::stitch::LitWords lights { *this, 1 };
    std::vector<std::unique_ptr<juce::Button>> cards; std::vector<int> ids; juce::Rectangle<int> box; int folder = 0, chosen = 0, page = 0, over = -1; bool time = false; double since = 0.0;
};
// After another name: the tiles, the line that walks through them, and the folders' menu if it is open.
void ShapePanel::namesChanged()
{
    walkOf = {}; rebuildPalette(); if (isMenuOpen()) static_cast<Menu*> (menu.get())->cards_();
}
void ShapePanel::showCategoryMenu()
{
    if (isMenuOpen()) { closeMenu(); return; }
    // Over the whole window (in Triad: over its page, which grows and shrinks with it).
    juce::Component* window = this;
    for (auto* c = getParentComponent(); c != nullptr; c = c->getParentComponent()) { window = c; if (dynamic_cast<juce::AudioProcessorEditor*> (c) != nullptr || dynamic_cast<juce::AudioProcessorEditor*> (c->getParentComponent()) != nullptr) break; }
    auto m = std::make_unique<Menu> (*this); auto* shown = m.get(); menu = std::move (m); shown->open (*window, window->getLocalArea (&categoryButton, categoryButton.getLocalBounds()));
}
void ShapePanel::closeMenu() { menu.reset(); }
bool ShapePanel::isMenuOpen() const { return menu != nullptr && menu->isVisible(); }
juce::Component* ShapePanel::getMenu() const { return menu.get(); }
juce::StringArray ShapePanel::getMenuFolders() const { juce::StringArray n; if (menu != nullptr) for (const auto& i : static_cast<Menu*> (menu.get())->side.getItems()) n.add (i.name); return n; }
bool ShapePanel::lookAt (const juce::String& name) { const int i = getMenuFolders().indexOf (name); if (i < 0) return false; auto& m = *static_cast<Menu*> (menu.get()); m.show (m.ids[(size_t) i], false); return true; }
bool ShapePanel::pickFolder (const juce::String& name) { const int i = getMenuFolders().indexOf (name); if (i < 0) return false; static_cast<Menu*> (menu.get())->pick (i); return true; }
juce::Button* ShapePanel::getMenuShape (int i) const { auto* m = static_cast<Menu*> (menu.get()); return m != nullptr && juce::isPositiveAndBelow (i, (int) m->cards.size()) ? m->cards[(size_t) i].get() : nullptr; }
void ShapePanel::updateToolbar()
{
    const auto& list = mod::lengths();
    const int length = host != nullptr ? juce::jlimit (0, (int) list.size() - 1, host->getLength()) : mod::defaultLength();
    lengthButton.setButtonText (juce::String (list[(size_t) length].label));
    gridButton.setButtonText ("GRID 1/" + juce::String (editor.gridDivision) + (editor.triplet ? "T" : ""));
    snapButton.setToggleState (editor.snap, juce::dontSendNotification);
    undoButton.setEnabled (host != nullptr && host->canUndo());
    redoButton.setEnabled (host != nullptr && host->canRedo());
}
namespace
{
// The straight lengths in order of length (1/128 ... 32 bars): the arrows step through them.
std::vector<int> straightLengthsInOrder()
{
    const auto& list = mod::lengths();
    std::vector<int> out;
    for (int i = 0; i < (int) list.size(); ++i) if (list[(size_t) i].column == 1) out.push_back (i);
    std::stable_sort (out.begin(), out.end(), [] (int a, int b) { return mod::lengthInBeats (a, 4.0) < mod::lengthInBeats (b, 4.0); });
    return out;
}

// The length chooser (0.23.0, Thomas: "1 bar, 2 bar, 3 bar ... up to 32 bars", triplets and dotted; on black since 0.27.0):
// Straight, Triplet, Dotted and Hz as words on top, then the note values, then the bars, eight to a row. The chosen
// length lit and framed; a click picks it and closes; a click on a word above shows that kind.
class LengthChooser final : public juce::Component
{
public:
    explicit LengthChooser (ShapeHost& h) : host (h)
    {
        const auto& list = mod::lengths();
        const int current = host.getLength();
        kind = current >= 0 && current < (int) list.size() ? list[(size_t) current].column : 1;
        for (int k = 0; k < 4; ++k)
            for (int i = 0; i < (int) list.size(); ++i)
                if (list[(size_t) i].column == k && host.allowsLength (i)) { kinds[k] = true; break; }
        if (! kinds[kind]) kind = 1;
        int most = 0; const int shown = kind; for (int k = 0; k < 4; ++k) if (kinds[k]) { kind = k; layout(); most = juce::jmax (most, height); }
        kind = shown; layout(); setSize (width, most); setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    std::function<void (int)> onPick;
    void paint (juce::Graphics& g) override
    {
        const auto quiet = [] (float share) { return stitch::paper().withAlpha (share); }; const auto lamp = host.getColour();
        const auto framed = [&] (juce::Rectangle<int> area, const juce::String& t, const juce::Font& f) { triad::ink::drawFrame (g, area.toFloat().withSizeKeepingCentre (juce::GlyphArrangement::getStringWidth (f, t) + 14.0f, 23.0f), lamp, 5.5f, 1.8f); };
        const char* words[] { "Triplet", "Straight", "Dotted", "Hz" }; const auto font = stitch::body (15.0f, true);
        for (int k = 0; k < 4; ++k)
        {
            if (! kinds[k]) continue;
            const bool on = k == kind, over = hoverKind == k;
            g.setColour (on ? lamp : quiet (over ? 1.0f : 0.74f)); g.setFont (font); g.drawText (words[k], kindArea (k), juce::Justification::centred, false); if (on) framed (kindArea (k), words[k], font);
        }
        g.setColour (quiet (0.42f)); g.setFont (stitch::body (12.5f, true));
        if (barTop > 0) g.drawText (kind == 0 ? "Bars, triplet" : kind == 2 ? "Bars, dotted" : "Bars", juce::Rectangle<int> (pad, barTop - 24, 200, 20), juce::Justification::centredLeft, false);
        const int current = host.getLength();
        for (int c = 0; c < (int) cells.size(); ++c)
        {
            const auto& cell = cells[(size_t) c];
            const bool on = cell.index == current, over = c == hoverCell;
            g.setColour (on ? lamp : quiet (over ? 1.0f : 0.80f)); g.setFont (font); g.drawText (cell.text, cell.area, juce::Justification::centred, false); if (on) framed (cell.area, cell.text, font);
        }
    }
    void mouseMove (const juce::MouseEvent& e) override
    {
        int k = -1, c = -1;
        for (int i = 0; i < 4; ++i) if (kinds[i] && kindArea (i).contains (e.getPosition())) k = i;
        for (int i = 0; i < (int) cells.size(); ++i) if (cells[(size_t) i].area.contains (e.getPosition())) c = i;
        if (k != hoverKind || c != hoverCell) { hoverKind = k; hoverCell = c; repaint(); }
    }
    void mouseExit (const juce::MouseEvent&) override { hoverKind = hoverCell = -1; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < 4; ++i)
            if (kinds[i] && kindArea (i).contains (e.getPosition())) { kind = i; layout(); repaint(); return; }
        for (const auto& cell : cells)
            if (cell.area.contains (e.getPosition())) { if (const auto f = onPick) f (cell.index); return; }
    }
private:
    struct Cell { int index; juce::String text; bool bars; juce::Rectangle<int> area; };
    static constexpr int columns = 8, cellW = 52, cellH = 34, pad = 0;
    juce::Rectangle<int> kindArea (int k) const
    {
        int x = pad, shown = 0;
        for (int i = 0; i < k; ++i) if (kinds[i]) ++shown;
        x += shown * 84;
        return { x, 2, 80, 28 };
    }
    void layout()
    {
        cells.clear();
        const auto& list = mod::lengths();
        std::vector<int> notes, bars;
        for (int i = 0; i < (int) list.size(); ++i)
        {
            const auto& l = list[(size_t) i];
            if (l.column != kind || ! host.allowsLength (i)) continue;
            (kind != 3 && (l.bars > 0.0 || l.beats >= 4.0) ? bars : notes).push_back (i);
        }
        auto byLength = [&] (int a, int b) { return kind == 3 ? list[(size_t) a].hz < list[(size_t) b].hz : mod::lengthInBeats (a, 4.0) < mod::lengthInBeats (b, 4.0); };
        std::stable_sort (notes.begin(), notes.end(), byLength);
        std::stable_sort (bars.begin(), bars.end(), byLength);
        // Two entries the same length (3 bars, straight and "2 Bars d"): only one of each kind is listed here anyway.
        int y = 44;
        auto row = [&] (const std::vector<int>& items, bool areBars)
        {
            for (size_t n = 0; n < items.size(); ++n)
            {
                if (n > 0 && n % columns == 0) y += cellH;
                const auto& l = list[(size_t) items[n]];
                juce::String text = juce::String (l.label);
                if (areBars)
                {
                    const double factor = kind == 0 ? 2.0 / 3.0 : kind == 2 ? 1.5 : 1.0;
                    text = juce::String (juce::roundToInt (l.bars / factor));   // the bars before the triplet / dot
                }
                else text = kind == 2 && text == "3/4" ? juce::String ("1/2") : text.replace (" Hz", "").replace ("T", "").replace ("d", "");   // dotted 1/2 is 3/4
                cells.push_back ({ items[n], text, areBars, { pad + (int) (n % columns) * cellW, y, cellW, cellH } });
            }
            if (! items.empty()) y += cellH;
        };
        row (notes, false);
        barTop = 0;
        if (! bars.empty()) { y += 32; barTop = y; row (bars, true); }
        width = pad * 2 + columns * cellW;
        height = y + 4;
    }
    ShapeHost& host;
    int kind = 1, hoverKind = -1, hoverCell = -1, width = 400, height = 200, barTop = 0;
    bool kinds[4] {};
    std::vector<Cell> cells;
};
}
void ShapePanel::stepLength (int direction)
{
    // Steps through the straight lengths (1/128 ... 32 bars), in order of length, as ShaperBox's arrows do.
    if (host == nullptr) return;
    const auto order = straightLengthsInOrder();
    const int current = host->getLength();
    const double now = mod::lengthInBeats (current, 4.0);
    int next = current;
    if (direction > 0) { for (int i : order) if (mod::lengthInBeats (i, 4.0) > now + 1.0e-9 && host->allowsLength (i)) { next = i; break; } }
    else for (auto it = order.rbegin(); it != order.rend(); ++it) if (mod::lengthInBeats (*it, 4.0) < now - 1.0e-9 && host->allowsLength (*it)) { next = *it; break; }
    host->setLength (next);
    editor.repaint();
    updateToolbar();
    if (onChange) onChange();
}
int ShapePanel::lengthFromText (const juce::String& text)
{
    // As the names are written, without minding spaces, capitals or "bar" and "bars"; a number alone: bars.
    const auto plain = [] (juce::String t) { return t.toLowerCase().removeCharacters (" ").replace ("bars", "bar").replaceCharacter (',', '.'); };
    auto wanted = plain (text);
    if (wanted.isEmpty()) return -1;
    if (wanted.containsOnly ("0123456789.")) wanted << "bar";
    if (wanted.endsWith (".") && wanted.contains ("/")) wanted = wanted.dropLastCharacters (1) + "d";   // "1/8.": dotted
    const auto& list = mod::lengths();
    for (int pass = 0; pass < 2; ++pass)   // (the straight ones first: "3 bars" is there twice)
        for (int i = 0; i < (int) list.size(); ++i) if ((list[(size_t) i].column == 1) == (pass == 0) && plain (list[(size_t) i].label) == wanted) return i;
    return -1;
}
void ShapePanel::typeLength()
{
    const LookScope scope (*this);
    if (host == nullptr) return;
    typing.open (*this, lengthButton.getBounds().withSizeKeepingCentre (juce::jmax (76, lengthButton.getWidth()), 24), juce::String (mod::lengths()[(size_t) juce::jlimit (0, (int) mod::lengths().size() - 1, host->getLength())].label), stitch::accent(), juce::Justification::centred,
                 [this] (const juce::String& text)
    {
        const int i = lengthFromText (text);
        if (i < 0 || host == nullptr || ! host->allowsLength (i)) return;
        host->setLength (i); editor.repaint(); updateToolbar(); if (onChange) onChange();
    });
}
void ShapePanel::typeGrid()
{
    const LookScope scope (*this);
    typing.open (*this, gridButton.getBounds().withSizeKeepingCentre (juce::jmax (76, gridButton.getWidth()), 24), "1/" + juce::String (editor.gridDivision) + (editor.triplet ? "T" : ""), stitch::accent(), juce::Justification::centred,
                 [this] (const juce::String& text)
    {
        // "1/16", "16", "1/16T": to the nearest there is
        const int d = text.fromLastOccurrenceOf ("/", false, false).retainCharacters ("0123456789").getIntValue();
        if (d <= 0) return;
        int best = 4; for (int k : { 4, 8, 16, 32, 64 }) if (std::abs (std::log2 ((double) d / k)) < std::abs (std::log2 ((double) d / best))) best = k;
        editor.gridDivision = best; editor.triplet = text.containsIgnoreCase ("t");
        editor.repaint(); updateToolbar();
    });
}
void ShapePanel::showLengthMenu()
{
    if (host == nullptr) return;
    juce::Component::SafePointer<ShapePanel> safe (this);
    auto chooser = std::make_shared<LengthChooser> (*host); triad::ink::Sheet s; s.title = "Length"; s.lamp = host->getColour(); s.body = chooser; s.bodySize = { chooser->getWidth(), chooser->getHeight() };
    chooser->onPick = [safe] (int length)
    {
        if (safe == nullptr || safe->host == nullptr) return;
        safe->host->setLength (length);
        safe->editor.repaint();
        safe->updateToolbar();
        if (safe->onChange) safe->onChange();
        triad::ink::close();
    };
    triad::ink::show (std::move (s), lengthButton, [] (int) {});
}
// The grid's words, as in the wave's menu (567).
static void addGridParts (triad::ink::Sheet& s, const ShapeEditor& editor, bool rule)
{
    using namespace triad::ink; Part grid { Part::words, "Grid", {}, 0 }, more { Part::words, " ", {}, 0 }; grid.rule = rule;
    for (int d : { 4, 8, 16, 32, 64 }) { Entry e; e.id = ShapeEditor::gridItem + d; e.word = "1/" + juce::String (d); e.lit = editor.gridDivision == d; grid.entries.push_back (std::move (e)); }
    { Entry e; e.id = ShapeEditor::snapItem; e.word = "Snap"; e.lit = editor.snap; more.entries.push_back (std::move (e)); } { Entry e; e.id = ShapeEditor::tripletItem; e.word = "Triplet"; e.lit = editor.triplet; more.entries.push_back (std::move (e)); }
    s.parts.push_back (std::move (grid)); s.parts.push_back (std::move (more));
}
bool ShapeEditor::gridChosen (int id)
{
    if (id == tripletItem) triplet = ! triplet; else if (id == snapItem) snap = ! snap; else if (id >= gridItem && id <= gridItem + 64) gridDivision = id - gridItem; else return false;
    repaint(); if (onGrid) onGrid(); return true;
}
void ShapePanel::showGridMenu()
{
    triad::ink::Sheet s; s.lamp = host != nullptr ? host->getColour() : stitch::accent(); addGridParts (s, editor, false);
    juce::Component::SafePointer<ShapePanel> safe (this);
    triad::ink::show (std::move (s), gridButton, [safe] (int choice) { if (safe != nullptr && choice > 0) safe->editor.gridChosen (choice); });
}
// Right-click on the wave (0.28.0, 712): the same little signs as when points are selected, two rows of them, and the grid under them; nothing behind it gets dark.
// It is done to the points selected, or to the whole wave when none are; it is pasted where it was clicked.
void ShapeEditor::showMenu (juce::Point<float> mouse)
{
    using E = stitch::EditSigns; using namespace triad::ink; const LookScope scope (*this); const auto r = plot(); const float at = juce::jlimit (0.0f, 1.0f, snapPoint ({ (mouse.x - r.getX()) / juce::jmax (1.0f, r.getWidth()), 0.5f, 0.0f }, snap).x);
    Sheet s; s.small = true; s.cell = 60.0f; s.lamp = shapeColour(); const auto own = [] (int which) { return [which] (juce::Graphics& g, juce::Point<float> c, juce::Colour ink, juce::Colour, double since) { drawRowSign (g, which, c, 1.12f, ink, since); }; };
    const auto add = [&] (Part& p, int id, const char* word, const char* sign) { Entry e; e.id = id + 1; e.word = word; if (sign != nullptr) e.sign = sign; else e.draw = own (id); e.can = canDo (id) && (id != E::reset || signs.has (id)); p.entries.push_back (std::move (e)); };
    Part all { Part::signs, {}, {}, 0, 6 };
    { Entry e; e.id = cutItem; e.word = "Cut"; e.sign = "cut"; all.entries.push_back (e); e.id = copyItem; e.word = "Copy"; e.sign = "copy"; all.entries.push_back (e); } add (all, E::paste, "Paste", "paste"); add (all, E::remove, "Delete", nullptr); add (all, E::twice, "Double", nullptr); add (all, E::half, "Half", nullptr);
    add (all, E::left, "Left", nullptr); add (all, E::right, "Right", nullptr); add (all, E::flipAcross, "Flip across", nullptr); add (all, E::flipOver, "Flip over", nullptr); add (all, E::toGrid, "To the grid", "grid"); add (all, E::selectAll, "Select all", "all");
    s.parts.push_back (std::move (all)); addGridParts (s, *this, true); s.parts[1].heading = {}; s.parts[2].heading = {}; s.parts[2].column = 1;
    if (signs.has (E::reset)) { Part last { Part::list, {}, {}, 0 }; add (last, E::reset, "Reset the wave", "reset"); last.rule = true; s.parts.push_back (std::move (last)); }
    juce::Component::SafePointer<ShapeEditor> safe (this);
    triad::ink::show (std::move (s), *this, [safe, at] (int choice)
    {
        if (safe == nullptr || choice <= 0 || safe->gridChosen (choice)) return; if (choice == cutItem) safe->cutShape(); else if (choice == copyItem) safe->copyShape(); else { safe->pasteAt = at; safe->doSign (choice - 1); }
        if (safe->isShowing()) safe->grabKeyboardFocus();
    }, false, juce::Rectangle<int> (1, 1).withPosition (mouse.toInt()));
}
void ShapePanel::resized()
{
    auto r = getLocalBounds();
    if (layout == Layout::browser)
    {
        // Triad Time's layout: the grid, then one toolbar (as ShaperBox's): length, grid, snap, SAVE, the window's own
        // boxes, and on the right delete, 2x, 1/2, the move buttons, the flips, undo and redo.
        auto toolbar = r.removeFromBottom (browserToolbarHeight);
        r.removeFromBottom (browserToolbarGap);
        editor.setBounds (gridInsetRight > 0 ? r.withTrimmedRight (gridInsetRight + 12) : r);
        // The signs with a word under them as high as they need, the others beside their pictures.
        auto row = toolbar.withTrimmedTop (8).withHeight (triad::signs::barHeight);
        const auto put = [] (juce::Component& c, juce::Rectangle<int> b) { c.setBounds (c.getProperties().contains ("triadSign") ? b : b.withHeight (30).translated (0, -7)); };
        const auto left = [&row, &put] (juce::Component& c, int w, int gap) { put (c, row.removeFromLeft (w)); row.removeFromLeft (gap); };
        if (oneRow)
        {
            // Everything on one line (0.25.0), in groups with the room left shared between them.
            row.removeFromLeft (10);
            row.removeFromRight (toolbarEnd);
            struct Item { juce::Component* c; int w, gap; };
            const int folder = juce::jlimit (70, 150, juce::roundToInt (juce::GlyphArrangement::getStringWidth (stitch::body (13.0f, true), categoryButton.getButtonText())) + 14);
            std::vector<std::vector<Item>> groups {
                { { &categoryButton, folder, 6 }, { &favouritesButton, 88, 2 }, { &searchBox, 104, 0 } },
                { { &lengthButton, 62, 0 }, { &prevLength, 26, 0 }, { &nextLength, 26, 4 }, { &gridButton, 82, 2 }, { &snapButton, 38, 4 }, { &saveButton, 34, 0 } },
                { { &clearButton, 30, 4 }, { &doubleButton, 28, 4 }, { &halfButton, 28, 4 }, { &moveLeftButton, 30, 0 }, { &moveRightButton, 30, 4 }, { &reverseButton, 30, 0 }, { &flipButton, 30, 4 }, { &undoButton, 30, 0 }, { &redoButton, 30, 0 } },
                { { &prevPage, triad::stitch::StepWord::width, 0 }, { &pageLabel, 64, 0 }, { &nextPage, triad::stitch::StepWord::width, 0 } } };
            if (undoOutside) { auto& third = groups[2]; third.pop_back(); third.pop_back(); }
            int used = 0;
            for (const auto& group : groups) for (const auto& i : group) used += i.w + i.gap;
            const int between = juce::jmax (4, (row.getWidth() - used) / (int) groups.size());
            for (const auto& group : groups) { for (const auto& i : group) left (*i.c, i.w, i.gap); row.removeFromLeft (between); }
            return;
        }
        const auto right = [&row, &put] (juce::Component& c, int w, int gap) { put (c, row.removeFromRight (w)); row.removeFromRight (gap); };
        left (lengthButton, 84, 4);
        left (prevLength, 30, 3);
        left (nextLength, 30, 10);
        left (gridButton, 96, 6);
        left (snapButton, 38, 8);
        left (saveButton, 34, 8);
        right (redoButton, 32, 4);
        right (undoButton, 32, 10);
        right (flipButton, 32, 4);
        right (reverseButton, 32, 10);
        right (moveRightButton, 32, 4);
        right (moveLeftButton, 32, 10);
        right (halfButton, 30, 8);
        right (doubleButton, 30, 8);
        right (clearButton, 32, 12);
        return;
    }
    auto palette = r.removeFromBottom (30);
    r.removeFromBottom (6);
    auto toolbar = r.removeFromBottom (30);
    r.removeFromBottom (6);
    editor.setBounds (r);
    lengthButton.setBounds (toolbar.removeFromLeft (84));
    toolbar.removeFromLeft (3);
    prevLength.setBounds (toolbar.removeFromLeft (26));
    toolbar.removeFromLeft (2);
    nextLength.setBounds (toolbar.removeFromLeft (26));
    toolbar.removeFromLeft (10);
    gridButton.setBounds (toolbar.removeFromLeft (84));
    toolbar.removeFromLeft (3);
    snapButton.setBounds (toolbar.removeFromLeft (52));
    toolbar.removeFromLeft (10);
    saveButton.setBounds (toolbar.removeFromLeft (56));
    redoButton.setBounds (toolbar.removeFromRight (30));
    toolbar.removeFromRight (3);
    undoButton.setBounds (toolbar.removeFromRight (30));
    toolbar.removeFromRight (12);
    flipButton.setBounds (toolbar.removeFromRight (30));
    toolbar.removeFromRight (3);
    reverseButton.setBounds (toolbar.removeFromRight (30));
    toolbar.removeFromRight (12);
    moveRightButton.setBounds (toolbar.removeFromRight (30));
    toolbar.removeFromRight (3);
    moveLeftButton.setBounds (toolbar.removeFromRight (30));
    toolbar.removeFromRight (12);
    halfButton.setBounds (toolbar.removeFromRight (40));
    toolbar.removeFromRight (3);
    doubleButton.setBounds (toolbar.removeFromRight (40));
    toolbar.removeFromRight (3);
    clearButton.setBounds (toolbar.removeFromRight (30));
    paletteArea = palette;
    categoryButton.setBounds (palette.removeFromLeft (132).withTrimmedRight (4));
    prevPage.setBounds (palette.removeFromLeft (24));
    pageLabel.setBounds (palette.removeFromLeft (50));
    nextPage.setBounds (palette.removeFromLeft (24));
    palette.removeFromLeft (6);
    const int width = juce::jmin (52, palette.getWidth() / paletteSize);
    for (auto& b : presetButtons) b->setBounds (palette.removeFromLeft (width).withTrimmedRight (4));
}
void ShapePanel::paint (juce::Graphics& g)
{
    if (layout == Layout::strip && paletteCategory == userFolder && presetButtons.empty() && search.isEmpty())
    {
        g.setColour (dimTextColour);
        g.setFont (juce::FontOptions (11.5f));
        g.drawText ("No saved shapes yet: press SAVE to keep this shape here", paletteArea.withTrimmedLeft (226),
                    juce::Justification::centredLeft);
    }
}

juce::Component& ShapePanel::paletteParent()
{
    if (layout == Layout::browser && browser != nullptr) return *browser;
    return *this;
}
juce::Component& ShapePanel::getBrowser()
{
    if (browser == nullptr) browser = std::make_unique<Browser> (*this);
    return *browser;
}
void ShapePanel::setLayout (Layout l)
{
    if (l == layout) return;
    layout = l;
    if (layout == Layout::browser) getBrowser();
    auto& parent = paletteParent();
    for (auto* c : std::initializer_list<juce::Component*> { &categoryButton, &prevPage, &nextPage, &pageLabel }) parent.addAndMakeVisible (*c);
    if (layout == Layout::browser)
    {
        browser->addAndMakeVisible (favouritesButton);
        browser->addAndMakeVisible (searchBox);
        pageLabel.setEditable (true, false, false);
        pageLabel.setFont (juce::FontOptions (13.5f, juce::Font::bold));
        stitch::setHint (pageLabel, "Click to type a page");
    }
    else
    {
        for (auto* c : std::initializer_list<juce::Component*> { &favouritesButton, &searchBox })
            if (auto* p = c->getParentComponent()) p->removeChildComponent (c);
        pageLabel.setEditable (false, false, false);
        pageLabel.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    }
    palettePage = pageLeftOn (timeHost(), paletteCategory);
    rebuildPalette();
}
void ShapePanel::setOneRow (bool on, int end)
{
    toolbarEnd = end;
    if (on == oneRow) { resized(); return; }
    oneRow = on;
    auto& parent = on ? (juce::Component&) *this : paletteParent();
    for (auto* c : std::initializer_list<juce::Component*> { &categoryButton, &prevPage, &nextPage, &pageLabel, &favouritesButton, &searchBox }) parent.addAndMakeVisible (*c);
    resized();
    layoutBrowser();
}
juce::Rectangle<int> ShapePanel::getToolbarEnd() const { auto r = getLocalBounds().removeFromBottom (browserToolbarHeight).removeFromRight (toolbarEnd); return r.withTrimmedTop (1).withHeight (30); }   // (level with what has no word under it)
void ShapePanel::paintOverChildren (juce::Graphics& g) { if (oneRow) paintGlass (g); }
void ShapePanel::paintGlass (juce::Graphics& g) const
{
    // The search box's magnifying glass.
    const auto box = searchBox.getBounds().toFloat();
    if (box.isEmpty()) return;
    const auto glass = juce::Rectangle<float> (box.getX() + 12.0f, box.getCentreY() - 7.0f, 10.0f, 10.0f);
    g.setColour (triad::stitch::enabled() ? triad::stitch::quiet (0.6f) : accent);
    g.drawEllipse (glass, 2.0f);
    g.drawLine (glass.getRight() - 1.5f, glass.getBottom() - 1.5f, glass.getRight() + 4.0f, glass.getBottom() + 4.0f, 2.2f);
}
void ShapePanel::setGridInsetRight (int width)
{
    gridInsetRight = juce::jmax (0, width);
    resized();
}
void ShapePanel::layoutBrowser()
{
    if (browser == nullptr || layout != Layout::browser) return;
    if (oneRow)
    {
        paletteArea = browser->getLocalBounds().reduced (14, 0).withTrimmedTop (4).withTrimmedBottom (4);
        layoutTiles();
        return;
    }
    auto r = browser->getLocalBounds().reduced (14, 0).withTrimmedTop (4).withTrimmedBottom (6);
    auto top = r.removeFromTop (34);
    top.removeFromRight (browserTopInset);
    categoryButton.setBounds (top.removeFromLeft (juce::jmin (220, top.getWidth() / 4)));
    top.removeFromLeft (10);
    favouritesButton.setBounds (top.removeFromLeft (140));
    top.removeFromLeft (10);
    nextPage.setBounds (top.removeFromRight (triad::stitch::StepWord::width));
    pageLabel.setBounds (top.removeFromRight (84));
    prevPage.setBounds (top.removeFromRight (triad::stitch::StepWord::width));
    top.removeFromRight (14);
    searchBox.setBounds (top.withWidth (juce::jmin (340, top.getWidth())));
    r.removeFromTop (8);
    paletteArea = r;
    layoutTiles();
}
void ShapePanel::layoutTiles()
{
    const auto r = paletteArea;
    const int columns = juce::jmax (1, browserColumns), gap = 12;
    const int w = (r.getWidth() - gap * (columns - 1)) / columns, h = (r.getHeight() - gap) / 2;
    for (int i = 0; i < (int) presetButtons.size(); ++i)
        presetButtons[(size_t) i]->setBounds (r.getX() + (i % columns) * (w + gap), r.getY() + (i / columns) * (h + gap), w, h);
}
void ShapePanel::setBrowserColumns (int columns, int topRightInset)
{
    columns = juce::jlimit (3, 9, columns);
    if (columns == browserColumns && topRightInset == browserTopInset) return;
    const bool rebuild = columns != browserColumns;
    browserColumns = columns;
    browserTopInset = topRightInset;
    if (rebuild) rebuildPalette(); else layoutBrowser();
}
void ShapePanel::setSearch (const juce::String& text)
{
    const auto next = text.trim();
    if (next == search) return;
    search = next;
    if (searchBox.getText().trim() != search) searchBox.setText (text, false);
    palettePage = 0;
    rebuildPalette();
}
void ShapePanel::toggleFavouritesFolder()
{
    if (paletteCategory == favouritesFolder && search.isEmpty()) setPaletteCategory (folderBeforeFavourites);
    else
    {
        if (paletteCategory != favouritesFolder) folderBeforeFavourites = paletteCategory;
        setPaletteCategory (favouritesFolder);
    }
}
bool ShapePanel::isPaletteCurrent (int index) const
{
    auto* b = dynamic_cast<ShapeButton*> (getPaletteButton (index));
    return b != nullptr && b->current;
}
void ShapePanel::refreshCurrent()
{
    if (presetButtons.empty()) return;
    const auto onGrid = gridKey();
    for (auto& button : presetButtons)
        if (auto* b = dynamic_cast<ShapeButton*> (button.get()))
            if (const bool now = triad::favouriteShapes::keyOf (b->getShape()) == onGrid; now != b->current) { b->current = now; b->repaint(); }
}

// ---- Generator ----------------------------------------------------------------------------------------------
GeneratorPanel::GeneratorPanel()
{
    struct SliderSetup { triad::stitch::ValueSlider* slider; double reset; juce::Colour colour; const char* tip; };
    for (const auto& s : { SliderSetup { &angularSlider, 100.0, accent,
                                         "Hard corners" },
                           SliderSetup { &softSlider, 0.0, juce::Colour (0xff67c6b8),
                                         "Curves and waves" },
                           SliderSetup { &chaosSlider, 35.0, juce::Colour (0xffe0a85a),
                                         "More points, less regular" } })
    {
        s.slider->setSliderStyle (juce::Slider::LinearHorizontal);
        s.slider->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.slider->setRange (0.0, 100.0, 1.0);
        s.slider->setDoubleClickReturnValue (true, s.reset);
        s.slider->setColour (juce::Slider::trackColourId, s.colour);
        stitch::setHint (*s.slider, s.tip);
        s.slider->typeArea = [this, slider = s.slider] { return juce::Rectangle<int> (getWidth() - 62, slider->getBounds().getCentreY() - 11, 62, 22); };   // over its value
        s.slider->onDragStart = [this, slider = s.slider] { letGo (*slider); };
        s.slider->onValueChange = [this, slider = s.slider]
        {
            letGo (*slider); repaint();
            if (! slider->isMouseButtonDown()) saveStyle();
        };
        s.slider->onDragEnd = [this] { saveStyle(); };
        addAndMakeVisible (*s.slider);
    }
    {
        float angular = 1.0f, soft = 0.0f, chaos = 0.35f;
        settings->getGenerator (angular, soft, chaos);
        angularSlider.setValue (angular * 100.0, juce::dontSendNotification);
        softSlider.setValue (soft * 100.0, juce::dontSendNotification);
        chaosSlider.setValue (chaos * 100.0, juce::dontSendNotification);
    }
    stitch::setHint (hardStyleButton, "Only corners"); stitch::setHint (mixStyleButton, "Corners into curves"); stitch::setHint (softStyleButton, "Only curves");
    hardStyleButton.onClick = [this] { setStyle (1.0f, 0.0f, (float) chaosSlider.getValue() * 0.01f); };
    mixStyleButton.onClick = [this] { setStyle (1.0f, 0.6f, (float) chaosSlider.getValue() * 0.01f); };
    softStyleButton.onClick = [this] { setStyle (0.0f, 1.0f, (float) chaosSlider.getValue() * 0.01f); };
    for (auto* b : { &hardStyleButton, &mixStyleButton, &softStyleButton }) addAndMakeVisible (*b);
    { using triad::signs::Sign; triad::signs::setSign (hardStyleButton, Sign::hard, "Hard"); triad::signs::setSign (mixStyleButton, Sign::mix, "Mix"); triad::signs::setSign (softStyleButton, Sign::soft, "Soft"); }
    generateButton = std::make_unique<GenerateButton>();
    generateButton->onClick = [this] { generate(); };
    addAndMakeVisible (*generateButton);
    likeButton = std::make_unique<RateButton> (true);
    dislikeButton = std::make_unique<RateButton> (false);
    stitch::setHint (*likeButton, "Save it");
    stitch::setHint (*dislikeButton, "Not this one");
    likeButton->onClick = [this] { rate (true); if (settings->getCheckKeeps()) keep(); };   // (the settings: a shape I check is saved, or only teaches the dice)
    keepButton = std::make_unique<KeepButton>();
    keepButton->onClick = [this] { keep(); };
    stitch::setHint (*keepButton, "Keep this shape");
    addAndMakeVisible (*keepButton);
    dislikeButton->onClick = [this] { rate (false); };
    for (auto* b : { likeButton.get(), dislikeButton.get() })
    {
        b->addMouseListener (this, false);
        addAndMakeVisible (*b);
    }
    updateRatingButtons();
}
juce::File GeneratorPanel::tasteFile (const juce::String& key)
{
    juce::PropertiesFile::Options o;
    o.applicationName = "Triad";
    o.filenameSuffix = ".settings";
    o.folderName = "Triad";
    o.osxLibrarySubFolder = "Application Support";
    return o.getDefaultFile().getParentDirectory().getChildFile ("Generator taste - " + key + ".txt");
}
triad::mod::Taste GeneratorPanel::getTaste() const
{
    const auto file = tasteFile (tasteKey);
    return file.existsAsFile() ? triad::mod::Taste::fromText (file.loadFileAsString()) : triad::mod::Taste();
}
void GeneratorPanel::setTasteKey (const juce::String& key)
{
    if (key == tasteKey) return;
    tasteKey = key;
    updateRatingButtons();
}
void GeneratorPanel::setSources (const std::vector<mod::Source>& list)
{
    sources = list.empty() ? std::vector<mod::Source> { mod::Source::infiltrator } : list;
    for (auto& b : sourceButtons) removeChildComponent (b.get());
    sourceButtons.clear();
    for (const auto s : sources)
    {
        // 0.23.0 (Thomas: "for legal reasons ... let's just put set A and set B"): the sets by their place, no names.
        const bool first = sourceButtons.empty();
        auto b = std::make_unique<juce::TextButton> (first ? "Set A" : "Set B");
        b->setClickingTogglesState (false);
        stitch::setHint (*b, s == mod::Source::infiltrator ? "Gates, steps and stairs" : s == mod::Source::shaperBox ? "Motifs that repeat" : s == mod::Source::grossBeatTime ? "Octaves, reverse, tape stops"
                              : s == mod::Source::timePresets ? "Parts of the Time presets" : "Gates that repeat");
        b->onClick = [this, s] { setSource (s); };
        addAndMakeVisible (*b);
        sourceButtons.push_back (std::move (b));
    }
    const int saved = settings->getDiceSource (tasteKey, (int) sources.front());
    source = std::find (sources.begin(), sources.end(), (mod::Source) saved) != sources.end() ? (mod::Source) saved : sources.front();
    updateSourceButtons();
    resized();
}
void GeneratorPanel::setSource (mod::Source s)
{
    if (std::find (sources.begin(), sources.end(), s) == sources.end()) return;
    source = s;
    settings->setDiceSource (tasteKey, (int) s);
    updateSourceButtons();
}
void GeneratorPanel::updateSourceButtons()
{
    const LookScope scope (*this);
    for (size_t i = 0; i < sourceButtons.size(); ++i)
    {
        const bool on = sources[i] == source;
        sourceButtons[i]->setToggleState (on, juce::dontSendNotification);
        sourceButtons[i]->setColour (juce::TextButton::buttonOnColourId, accent.withAlpha (0.85f));
        sourceButtons[i]->setColour (juce::TextButton::textColourOnId, inkColour);
    }
}
void GeneratorPanel::updateRatingButtons()
{
    const auto taste = getTaste();
    static_cast<RateButton*> (likeButton.get())->setCount (taste.countLiked());
    static_cast<RateButton*> (dislikeButton.get())->setCount (taste.countDisliked());
    const bool canRate = target != nullptr;
    likeButton->setEnabled (canRate);
    dislikeButton->setEnabled (canRate);
}
void GeneratorPanel::keep()
{
    if (onKeep) onKeep();
    static_cast<KeepButton*> (keepButton.get())->done();
}
void GeneratorPanel::rate (bool liked)
{
    if (target == nullptr || target->getHost() == nullptr) return;
    auto taste = getTaste();
    taste.add (target->getShape(), getStyle(), liked);
    const auto file = tasteFile (tasteKey);
    file.getParentDirectory().createDirectory();
    file.replaceWithText (taste.toText());
    static_cast<RateButton*> (liked ? likeButton.get() : dislikeButton.get())->flash();
    if (! liked) generate();
    updateRatingButtons();
}
void GeneratorPanel::forgetTaste()
{
    tasteFile (tasteKey).deleteFile();
    updateRatingButtons();
}
void GeneratorPanel::showTasteMenu()
{
    const auto taste = getTaste();
    triad::ink::Sheet s; s.title = "Your taste"; s.side = juce::String (taste.countLiked()) + " liked, " + juce::String (taste.countDisliked()) + " disliked";
    { triad::ink::Entry e; e.id = 1; e.word = "Forget what I liked and disliked"; e.sign = "reset"; e.can = ! taste.empty(); triad::ink::Part p; p.entries.push_back (std::move (e)); s.parts.push_back (std::move (p)); }
    juce::Component::SafePointer<GeneratorPanel> safe (this);
    triad::ink::show (std::move (s), *likeButton, [safe] (int choice)
    {
        if (safe != nullptr && choice == 1) safe->forgetTaste();
    });
}
void GeneratorPanel::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() && (e.eventComponent == likeButton.get() || e.eventComponent == dislikeButton.get())) showTasteMenu();
}
triad::mod::Style GeneratorPanel::getStyle() const
{
    return { (float) angularSlider.getValue() * 0.01f, (float) softSlider.getValue() * 0.01f, (float) chaosSlider.getValue() * 0.01f, source,
             tasteKey == "lfo" };   // Triad's LFOs: Chaos adds triangles, squares and points (not Triad Time's dice)
}
void GeneratorPanel::setStyle (float angular, float soft, float chaos)
{
    // The values are there at once (the next roll of the dice uses them); what one sees drives there.
    const float to[] { angular, soft, chaos }; const bool seen = isShowing();
    for (size_t i = 0; i < 3; ++i)
    {
        auto& s = *faders()[i]; const double from = triad::stitch::drawnAt (s); s.setValue (juce::jlimit (0.0f, 1.0f, to[i]) * 100.0, juce::dontSendNotification);
        const double place = s.valueToProportionOfLength (s.getValue()); if (seen && std::abs (place - from) > 0.001) { motors[i].send (from, place); triad::stitch::drawAt (s, from); } else { motors[i].stop(); triad::stitch::drawAt (s, -1.0); }
    }
    saveStyle();
    repaint();
}
void GeneratorPanel::letGo (juce::Slider& s) { for (size_t i = 0; i < 3; ++i) if (faders()[i] == &s) { motors[i].stop(); triad::stitch::drawAt (s, -1.0); } }
void GeneratorPanel::drive()
{
    for (size_t i = 0; i < 3; ++i)
    {
        if (! motors[i].wasSent()) continue; auto& s = *faders()[i];
        if (motors[i].isDriving()) triad::stitch::drawAt (s, motors[i].at()); else { motors[i].stop(); triad::stitch::drawAt (s, -1.0); }
        repaint (s.getBounds().withX (s.getRight()).withRight (getWidth()));   // its number goes with it
    }
}
void GeneratorPanel::saveStyle()
{
    const auto style = getStyle();
    settings->setGenerator (style.angular, style.soft, style.chaos);
}
void GeneratorPanel::generate()
{
    if (target == nullptr) return;
    mod::GridInfo grid;
    grid.columns = target->columns();
    grid.rows = 16;
    grid.aspect = target->plotAspect();
    // Never the shape that is there already, nor one of the last few the dice drew; with ratings (the check and the X),
    // one of the best of a batch for your taste.
    const auto current = target->getShape();
    const auto shape = getTaste().pick (getStyle(), grid, random, [this, &current] (const mod::Shape& s)
    {
        return ! (s == current) && ! recentShapes.contains (mod::toText (s));
    });
    recentShapes.add (mod::toText (shape));
    while (recentShapes.size() > 16) recentShapes.remove (0);
    target->apply ([shape] (const mod::Shape&) { return shape; }); if (onDrawn) onDrawn();
}
void GeneratorPanel::resized()
{
    // 0.25.0 (Thomas: "a lot cleaner"): the dice between the check and the X, the three faders, then the few words.
    auto gen = getLocalBounds().reduced (10, 8);
    auto top = gen.removeFromTop (62);
    const auto middle = top.getCentre();
    if (generateButton != nullptr) generateButton->setBounds (juce::Rectangle<int> (76, 70).withCentre (middle));   // (0.26.0: a tenth smaller, Thomas)
    const int foot = middle.y + 22;   // (the marks level with the dice, room above them)
    if (likeButton != nullptr) likeButton->setBounds (juce::Rectangle<int> (middle.x - 78 - 25, 0, 50, foot));
    if (dislikeButton != nullptr) dislikeButton->setBounds (juce::Rectangle<int> (middle.x + 78 - 25, 0, 50, foot));
    gen.removeFromTop (6); if (keepButton != nullptr) keepButton->setBounds (gen.removeFromTop (36).withSizeKeepingCentre (64, 36)); gen.removeFromTop (4);
    for (auto* slider : { &angularSlider, &softSlider, &chaosSlider })
        slider->setBounds (gen.removeFromTop (26).withTrimmedLeft (58).withTrimmedRight (42));
    gen.removeFromTop (8);
    auto words = gen.removeFromTop (triad::signs::signHeight);
    for (auto* b : { &hardStyleButton, &mixStyleButton, &softStyleButton }) b->setBounds (words.removeFromLeft (44));
    for (size_t i = sourceButtons.size(); i-- > 0;) sourceButtons[i]->setBounds (words.removeFromRight (46).withSizeKeepingCentre (46, 22));
}
void GeneratorPanel::paint (juce::Graphics& g)
{
    auto gen = getLocalBounds().reduced (10, 8).withTrimmedTop (62 + 46);
    g.setFont (stitch::body (12.0f));
    for (const auto& [name, slider] : { std::pair { "Angular", &angularSlider }, std::pair { "Soft", &softSlider }, std::pair { "Chaos", &chaosSlider } })
    {
        auto line = gen.removeFromTop (26);
        g.setColour (triad::stitch::quiet (0.5f));
        g.drawText (name, line.removeFromLeft (56), juce::Justification::centredLeft, false);
        g.setColour (triad::stitch::quiet (0.95f));
        g.drawText (juce::String (juce::roundToInt (slider->proportionOfLengthToValue (triad::stitch::drawnAt (*slider)))) + "%", line.removeFromRight (40), juce::Justification::centredRight, false);
    }
}

// ---- Generate in a drawer (0.23.0 mock-up) ---------------------------------------------------------------------------
GenerateDrawer::GenerateDrawer()
{
    setInterceptsMouseClicks (true, true);
    stitch::setSurface (*this, juce::Colours::black);
    button.onClick = [this] { setOpen (! isOpen()); };
    setVisible (false);
}
void GenerateDrawer::setContent (juce::Component& c)
{
    content = &c;
    addAndMakeVisible (c);
    resized();
}
void GenerateDrawer::setOpenArea (juce::Rectangle<int> area) { openArea = area; place(); }
void GenerateDrawer::setOpen (bool open, bool animate)
{
    target = open ? 1.0f : 0.0f;
    button.setVisible (! open || icon == Icon::routing);   // open, the panel's own caret closes it (the routing's icon stays in sight: it shows it is open)
    button.repaint();
    if (open) { toFront (false); if (onOpen) onOpen(); }   // (over the icons and the line it covers)
    if (! animate) { amount = target; place(); return; }
    startTimerHz (30);            // (only in case the screen's frames do not come)
}
void GenerateDrawer::frame (double time)
{
    // With every frame of the screen (0.25.0), in a fifth of a second.
    const float step = (float) juce::jlimit (0.0, 0.05, time - lastFrame) / 0.20f;
    lastFrame = time;
    if (std::abs (amount - target) < 1.0e-4f) { stopTimer(); return; }
    amount = target > amount ? juce::jmin (target, amount + step) : juce::jmax (target, amount - step);
    place();
}
void GenerateDrawer::timerCallback() { if (! triad::moving::filming && juce::Time::getMillisecondCounterHiRes() * 0.001 - lastFrame > 0.1 && ! juce::approximatelyEqual (amount, target)) frame (juce::jmax (lastFrame, juce::Time::getMillisecondCounterHiRes() * 0.001)); }
void GenerateDrawer::place()
{
    // In from the right, eased; out of sight (and clicks) when closed.
    const float t = amount * amount * (3.0f - 2.0f * amount);
    const int hidden = openArea.getWidth() + 24;
    setBounds (openArea.withLeft (openArea.getX() - melt).withTop (openArea.getY() - melt).withBottom (openArea.getBottom() + melt).translated (juce::roundToInt ((1.0f - t) * (float) (hidden + melt)), 0));
    setVisible (amount > 0.001f);
}
void GenerateDrawer::paint (juce::Graphics& g)
{
    // Black as every menu since 0.27.0 (Thomas: "I just don't love like the gray thing behind it"), with a fine line round it (700). Down its left side a caret pointing back the way it
    // came (a click there slides it away).
    const auto r = card().toFloat(); const auto body = r.withTrimmedLeft (8.0f);
    if (style == 0) for (int i = 0; i < 2; ++i) juce::DropShadow (juce::Colours::black, 38, {}).drawForRectangle (g, body.reduced (6.0f).toNearestInt());
    g.setColour (juce::Colours::black); g.fillRoundedRectangle (body, 18.0f);
    if (style == 2) { g.setColour (triad::stitch::quiet (0.16f)); g.drawRoundedRectangle (body.reduced (0.6f), 18.0f, 1.2f); }
    if (style == 3) { const auto b = body.reduced (7.0f); juce::Path p; constexpr float len = 16.0f, k = 2.6f; for (int x : { 0, 1 }) for (int y : { 0, 1 }) { const float X = x ? b.getRight() : b.getX(), Y = y ? b.getBottom() : b.getY(), dx = x ? -1.0f : 1.0f, dy = y ? -1.0f : 1.0f; p.startNewSubPath (X + len * dx, Y); p.lineTo (X + k * dx, Y); p.quadraticTo (X, Y, X, Y + k * dy); p.lineTo (X, Y + len * dy); } g.setColour (stitch::menuLit (stitch::accent())); g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    const float cx = r.getX() + 8.0f + handleWidth * 0.5f, cy = r.getCentreY();
    juce::Path caret;
    caret.startNewSubPath (cx - 3.0f, cy - 6.0f); caret.lineTo (cx + 3.0f, cy); caret.lineTo (cx - 3.0f, cy + 6.0f);
    g.setColour (triad::stitch::quiet (overHandle ? 0.97f : 0.5f));
    g.strokePath (caret, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void GenerateDrawer::resized()
{
    if (content != nullptr) content->setBounds (card().withTrimmedLeft (8 + (int) handleWidth).reduced (4, 6));
}
void GenerateDrawer::mouseMove (const juce::MouseEvent& e)
{
    const bool over = e.x < melt + 8 + (int) handleWidth;
    if (over != overHandle) { overHandle = over; repaint(); }
}
void GenerateDrawer::mouseExit (const juce::MouseEvent&) { if (overHandle) { overHandle = false; repaint(); } }
void GenerateDrawer::mouseUp (const juce::MouseEvent& e) { if (e.x < melt + 8 + (int) handleWidth) setOpen (false); }
bool GenerateDrawer::hitTest (int x, int y) { return card().contains (x, y); }
double GenerateDrawer::Toggle::period() const { return drawer.icon == Icon::mix ? triad::moving::ringsPeriod : triad::moving::routingPeriod; }
void GenerateDrawer::Toggle::step()
{
    const bool open = drawer.isOpen();
    if (open != wasOpen) { wasOpen = open; openFrom = opened; turned = now; }
    const float t = (float) juce::jlimit (0.0, 1.0, now - turned), u = juce::jmin (1.0f, t / 0.42f) - 1.0f, v = juce::jmin (1.0f, t / 0.26f);
    opened = open ? openFrom + (1.0f - openFrom) * (1.0f + u * u * (2.3f * u + 1.3f)) : openFrom * (1.0f - v * v * (3.0f - 2.0f * v));   // out with a little spring, straight back
}
void GenerateDrawer::Toggle::paintButton (juce::Graphics& g, bool over, bool down)
{
    // The dice and a caret: pointing left (it opens that way), right while open (it closes that way).
    const bool open = drawer.isOpen();
    const auto ink = open ? stitch::accent() : over || down ? triad::stitch::quiet (0.97f) : triad::stitch::quiet (0.62f);
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    const auto caretArea = r.removeFromLeft (10.0f);
    const float cx = caretArea.getCentreX(), cy = caretArea.getCentreY();
    juce::Path caret;
    if (open) { caret.startNewSubPath (cx - 2.5f, cy - 5.0f); caret.lineTo (cx + 2.5f, cy); caret.lineTo (cx - 2.5f, cy + 5.0f); }
    else      { caret.startNewSubPath (cx + 2.5f, cy - 5.0f); caret.lineTo (cx - 2.5f, cy); caret.lineTo (cx + 2.5f, cy + 5.0f); }
    g.setColour (ink);
    g.strokePath (caret, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float size = drawer.icon == Icon::dice ? 0.82f * (juce::jmin (r.getWidth(), r.getHeight()) - 9.0f) : juce::jmin (r.getWidth(), r.getHeight()) - 6.0f;   // (0.26.0, Thomas: the dice 15 to 20 % smaller, as large as the signs beside it)
    if (drawer.icon == Icon::dice)
    {
        paintDice (g, r.withSizeKeepingCentre (size, size));   // (0.25.0: it rolls under the mouse)
        return;
    }
    if (drawer.icon == Icon::mix)
    {
        triad::moving::drawTimeAndVolume (g, r.withSizeKeepingCentre (r.getWidth(), triad::moving::buttonRingsHigh), seconds(), currentPalette.timeLine, currentPalette.volumeLine, lit, triad::moving::buttonRings, triad::moving::buttonRingsApart);
        return;
    }
    // Trigger and routing (0.25.0): the LFO's wave runs into three knobs, which become sliders when the drawer opens.
    const float tall = juce::jmin (r.getWidth() / 1.5f, r.getHeight() - 2.0f);
    triad::moving::drawRouting (g, r.withSizeKeepingCentre (tall * 1.5f, tall), { seconds(), now - turned < 1.0 ? now - turned : -1.0, opened, lit }, triad::stitch::quiet (0.72f + 0.25f * lit), stitch::accent().brighter (0.15f + 0.2f * lit));
}
