#include "LfoPage.h"
#include "CrossoverDisplay.h"
#include "Stitch/StitchWidgets.h"
#include "TriadSigns.h"
#include <set>

using namespace triad::ui;
namespace mod = triad::mod;

namespace
{
// A tab per LFO: "LFO 2" over the name of what it moves, with a light when it is switched on.
class LfoTab final : public juce::Button
{
public:
    LfoTab (juce::String top, juce::String bottom, bool on, juce::Colour c)
        : Button (bottom), line1 (std::move (top)), line2 (std::move (bottom)), active (on), colour (c)
    {
        setRadioGroupId (4711);
        setClickingTogglesState (false);
        stitch::setHint (*this, "Which LFO, right-click for more");
    }
    // 0.20.0 (Thomas): the light switches the LFO on and off; right-click for its menu.
    std::function<void()> onLight, onMenu;
    juce::Rectangle<float> lightArea() const { return { (float) getWidth() - 26.0f, 0.0f, 26.0f, 22.0f }; }
    void mouseDown (const juce::MouseEvent& e) override
    {
        handled = e.mods.isPopupMenu() || lightArea().contains (e.position);
        if (! handled) { Button::mouseDown (e); return; }
        // Later (either may rebuild the tabs, this one too).
        auto call = e.mods.isPopupMenu() ? onMenu : onLight;
        if (call) juce::MessageManager::callAsync (call);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (! handled) Button::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (handled) { handled = false; return; }
        Button::mouseUp (e);
    }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        if (triad::stitch::enabled())
        {
            // Sound Stitch's look: no box. Its name small and quiet, where it goes under it; the chosen one in the band's
            // colour; the on / off dot with its soft light.
            const bool on = getToggleState();
            auto area = getLocalBounds().reduced (6, 4).withTrimmedRight (18);
            g.setColour (on ? colour : triad::stitch::quiet (0.42f));
            g.setFont (stitch::body (10.5f));
            g.drawText (line1, area.removeFromTop (14), juce::Justification::centredLeft, false);
            g.setColour (on ? colour.brighter (0.3f) : triad::stitch::quiet (over ? 1.0f : 0.8f));
            g.setFont (stitch::body (14.0f, on));
            g.drawFittedText (line2, area, juce::Justification::centredLeft, 1, 0.8f);
            const auto dot = juce::Point<float> ((float) getWidth() - 12.0f, 11.0f);
            triad::ui::drawOnLight (g, dot, colour, active, false, 0.75f);
            return;
        }
        g.setColour (getToggleState() ? colour.withAlpha (0.22f) : over ? slotRowHover : slotRow);
        g.fillRoundedRectangle (r, 5.0f);
        if (getToggleState()) { g.setColour (colour); g.fillRoundedRectangle (r.removeFromBottom (3.0f), 1.5f); }
        auto area = getLocalBounds().reduced (10, 4).withTrimmedRight (16);
        g.setColour (getToggleState() ? colour : dimTextColour);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.drawText (line1, area.removeFromTop (14), juce::Justification::centredLeft);
        g.setColour (textColour);
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.drawFittedText (line2, area, juce::Justification::centredLeft, 1, 0.8f);
        const auto light = juce::Rectangle<float> ((float) getWidth() - 16.0f, 7.0f, 8.0f, 8.0f);
        g.setColour (active ? ledColour : currentPalette.ledOff);
        g.fillEllipse (light);
    }
private:
    juce::String line1, line2;
    bool active;
    juce::Colour colour;
    bool handled = false;
};

}

// ---- Band-edge LFOs: what the grid's height means ------------------------------------------------------------------
namespace
{
using D = TriadProcessor::Destination;
float uOf (float hz) { return juce::jlimit (0.0f, 1.0f, std::log (juce::jmax (1.0f, hz) / 20.0f) / std::log (1000.0f)); }
float hzOf (float u) { return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, u)); }
juce::String shortHz (float hz)
{
    if (hz >= 9950.0f) return juce::String (juce::roundToInt (hz / 1000.0f)) + "k";
    if (hz >= 1000.0f) return juce::String (hz / 1000.0f, 1) + "k";
    return juce::String (juce::roundToInt (hz));
}
// The band's edges (0..1 in octaves from 20 Hz) and what a line height v (0..1) takes them to, at 100%.
struct EdgeMap
{
    int edge = -1;
    float uL = 0.0f, uH = 1.0f;
    bool locked = false;   // design: kept inside the band as set (the grid's height is the band's range)
    float c() const { return 0.5f * (uL + uH); }
    float w() const { return uH - uL; }
    std::pair<float, float> at (float v) const   // the low and high edge (u)
    {
        if (locked && edge == D::lowEdge) return { uL + v * w(), uH };
        if (locked && edge == D::highEdge) return { uL, uL + v * w() };
        if (locked && edge == D::openEdges) { const float half = 0.5f * v * w(); return { c() - half, c() + half }; }
        if (edge == D::lowEdge) return { v, uH };
        if (edge == D::highEdge) return { uL, v };
        if (edge == D::moveEdges) { const float m = 0.5f * w() + v * (1.0f - w()); return { m - 0.5f * w(), m + 0.5f * w() }; }
        const float half = v * juce::jmax (c(), 1.0f - c());
        return { juce::jmax (0.0f, c() - half), juce::jmin (1.0f, c() + half) };
    }
    float mainHz (float v) const   // what the line stands for: the edge, or the band's middle when it sweeps
    {
        const auto [lo, hi] = at (v);
        return edge == D::lowEdge ? hzOf (lo) : edge == D::highEdge ? hzOf (hi) : hzOf (0.5f * (lo + hi));
    }
};
EdgeMap edgeMap (TriadProcessor& p, int band, int lfo)
{
    EdgeMap m;
    m.edge = p.getLfoInfo (band, lfo).edge;
    if (m.edge < 0 || TriadProcessor::isExtraChain (band)) { m.edge = -1; return m; }
    const auto cuts = p.effectiveCrossovers();
    if (band > 0 && band - 1 < (int) cuts.size()) m.uL = uOf (cuts[(size_t) band - 1]);
    if (band < (int) cuts.size()) m.uH = uOf (cuts[(size_t) band]);
    m.locked = m.edge != D::moveEdges && p.isEdgeLfoLocked (band, lfo);
    return m;
}
juce::String hzText (float hz) { return triad::ui::formatHz (hz); }
// The frequencies at the spectrum's two ends, small, in the grid's bottom corners (0.21.0).
void paintSpectrumEnds (juce::Graphics& g, juce::Rectangle<float> plot, std::pair<float, float> view, const stitch::EditSigns& signs)
{
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    for (const bool right : { false, true })
    {
        const auto text = triad::ui::formatHz (right ? view.second : view.first);
        const float w = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), text) + 10.0f;
        const auto tag = juce::Rectangle<float> (right ? plot.getRight() - w - 4.0f : plot.getX() + 4.0f, plot.getBottom() - 18.0f, w, 14.0f);
        if (signs.covers (tag)) continue;   // aside for the signs over a selection
        if (! triad::stitch::enabled()) { g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (tag, 3.0f); }
        else g.setFont (stitch::body (10.5f));   // Sound Stitch's look: the word alone
        g.setColour (triad::ui::dimTextColour); g.drawText (text, tag, juce::Justification::centred);
    }
}
juce::String changeText (float from, float to)
{
    const float d = to - from;
    if (std::abs (d) < 0.5f) return {};
    return (d > 0.0f ? "+" : juce::String::fromUTF8 ("\xe2\x88\x92")) + triad::ui::formatHz (std::abs (d));
}
}
// ---- BAND NOW: the band's curve as it is right now, and where the LFO takes it --------------------------------------
class LfoPage::EdgeNow final : public juce::Component, private juce::Timer
{
public:
    explicit EdgeNow (TriadProcessor& p) : processor (p) { setInterceptsMouseClicks (false, false); }
    void show (int b, int l) { band = b; lfo = l; key.clear(); repaint(); }
    // (0.25.0: with every frame of the screen; the timer only looks for changes where no frames come.)
    void visibilityChanged() override { if (isVisible()) startTimerHz (30); else stopTimer(); }
    void frame (double time) { if (large && isShowing() && pacer->due (lastFrame, time)) repaint(); }
    static inline bool large = false;   // (0.23.0 mock-up: larger, with the sound, in the room ROUTING leaves)
    void paint (juce::Graphics& g) override
    {
        if (large) { paintLarge (g); return; }
        auto r = getLocalBounds().toFloat();
        g.setColour (currentPalette.controls.withAlpha (0.55f));
        g.fillRoundedRectangle (r, 6.0f);
        r.reduce (10.0f, 7.0f);
        const int count = processor.getBandCount();
        const auto cuts = processor.heardCrossovers();
        // PRE and POST (0.22.0: BAND NOW for every LFO): the whole sound, every band.
        const bool whole = TriadProcessor::isExtraChain (band);
        if ((! whole && (band < 0 || band >= count)) || (int) cuts.size() < count - 1) return;
        const auto colour = whole ? accent : bandColour (band);
        const float top = processor.nyquistFrequency();
        const float lo = whole || band == 0 ? 0.0f : cuts[(size_t) band - 1], hi = whole || band == count - 1 ? top : cuts[(size_t) band];
        auto head = r.removeFromTop (16.0f);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.setColour (dimTextColour);
        if (triad::stitch::enabled()) { g.setColour (triad::stitch::quiet (0.5f)); g.setFont (stitch::body (11.0f)); }
        g.drawText (triad::stitch::enabled() ? (whole ? TriadProcessor::chainName (band).substring (0, 1) + TriadProcessor::chainName (band).substring (1).toLowerCase() + ": every band" : "Band " + juce::String (band + 1) + " now")
                                             : whole ? TriadProcessor::chainName (band) + juce::String (": EVERY BAND") : "BAND " + juce::String (band + 1) + " NOW", head, juce::Justification::centredLeft);
        g.setColour (colour);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawFittedText (formatHz (lo) + juce::String::fromUTF8 (" \xe2\x80\x93 ") + formatHz (hi), head.withTrimmedLeft (78.0f).toNearestInt(),
                          juce::Justification::centredRight, 1, 0.8f);
        const auto plot = r.withTrimmedTop (4.0f);
        // 20 Hz .. 20 kHz across, 0 .. -36 dB down; a faint line at 100 Hz, 1 kHz and 10 kHz.
        const auto xOf = [&] (float hz) { return plot.getX() + plot.getWidth() * uOf (hz); };
        g.setColour (currentPalette.gridLines.withAlpha (0.12f));
        for (float hz : { 100.0f, 1000.0f, 10000.0f }) g.drawVerticalLine (juce::roundToInt (xOf (hz)), plot.getY(), plot.getBottom());
        std::vector<int> slopes;
        for (int j = 0; j + 1 < count; ++j) slopes.push_back (processor.getCrossoverSlope (j));
        const double sr = processor.getSampleRateForDisplay();
        const auto curve = [&] (int b, const std::vector<float>& at, bool floor = true)
        {
            juce::Path p;
            bool started = false;
            for (int i = 0; i <= 120; ++i)
            {
                const float f = hzOf ((float) i / 120.0f);
                float m = 1.0f;
                if (b > 0) m *= triad::CrossoverFilter::highMagnitude (slopes[(size_t) b - 1], f, at[(size_t) b - 1], sr);
                if (b < count - 1) m *= triad::CrossoverFilter::lowMagnitude (slopes[(size_t) b], f, at[(size_t) b], sr);
                const float db = juce::jlimit (-36.0f, 0.0f, juce::Decibels::gainToDecibels (m, -100.0f));
                const auto pt = juce::Point<float> (plot.getX() + plot.getWidth() * (float) i / 120.0f, plot.getY() + plot.getHeight() * (-db / 36.0f));
                if (! floor && db <= -35.9f) { started = false; continue; }   // a line: not along the floor
                if (! started) { p.startNewSubPath (pt); started = true; } else p.lineTo (pt);
            }
            return p;
        };
        const auto filled = [&] (const juce::Path& line)
        {
            juce::Path fill (line);
            fill.lineTo (plot.getRight(), plot.getBottom()); fill.lineTo (plot.getX(), plot.getBottom()); fill.closeSubPath();
            return fill;
        };
        // The other bands, faint; this band, lit (PRE / POST: every band, lit).
        if (whole)
        {
            for (int b = 0; b < count; ++b)
            {
                g.setColour (bandColour (b).withAlpha (0.2f)); g.fillPath (filled (curve (b, cuts)));
                g.setColour (bandColour (b)); g.strokePath (curve (b, cuts, false), juce::PathStrokeType (1.3f));
            }
            return;
        }
        for (int b = 0; b < count; ++b)
            if (b != band) { g.setColour (bandColour (b).withAlpha (0.1f)); g.fillPath (filled (curve (b, cuts))); }
        // Where the LFO takes the band: its lowest and highest (dashed).
        for (const auto& at : extremes (cuts, count))
        {
            juce::Path dashed;
            const float dash[] { 3.0f, 3.0f };
            juce::PathStrokeType (1.0f).createDashedStroke (dashed, curve (band, at, false), dash, 2);
            g.setColour (colour.withAlpha (0.6f));
            g.fillPath (dashed);
        }
        g.setColour (colour.withAlpha (0.24f));
        g.fillPath (filled (curve (band, cuts)));
        g.setColour (colour);
        g.strokePath (curve (band, cuts, false), juce::PathStrokeType (1.6f));
    }
private:
    triad::ui::SpectrumBackdrop sound;
    // Larger (the mock-up): Sound Stitch's picture box; the band's name and range; the sound coming in, this band's part
    // lit; every band's curve outlined, this one filled; where the LFO takes it (dashed); the frequencies under it.
    void paintLarge (juce::Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (stitch::display());
        g.fillRoundedRectangle (r, stitch::displayCorner);
        r.reduce (16.0f, 10.0f);
        const int count = processor.getBandCount();
        const auto cuts = processor.heardCrossovers();
        const bool whole = TriadProcessor::isExtraChain (band);
        if ((! whole && (band < 0 || band >= count)) || (int) cuts.size() < count - 1) return;
        const auto colour = whole ? accent : bandColour (band);
        const float nyquist = processor.nyquistFrequency();
        const float lo = whole || band == 0 ? 0.0f : cuts[(size_t) band - 1], hi = whole || band == count - 1 ? nyquist : cuts[(size_t) band];
        const bool labelled = getHeight() >= 100, slim = getHeight() < 60;   // (small: no frequencies under it; slim: one line, the range beside the picture)
        if (slim) r = getLocalBounds().toFloat().reduced (12.0f, 5.0f);
        auto head = slim ? r.removeFromLeft (124.0f) : r.removeFromTop (labelled ? 20.0f : 16.0f);
        g.setColour (triad::stitch::quiet (0.6f)); g.setFont (stitch::body (12.5f));
        if (! slim) g.drawText (whole ? TriadProcessor::chainName (band).substring (0, 1) + TriadProcessor::chainName (band).substring (1).toLowerCase() + ": every band"
                          : "Band " + juce::String (band + 1) + " now", head, juce::Justification::centredLeft, false);
        g.setColour (colour); g.setFont (stitch::body (slim ? 13.0f : 14.0f, true));
        g.drawText (formatHz (lo) + juce::String::fromUTF8 (" \xe2\x80\x93 ") + formatHz (hi), head, slim ? juce::Justification::centredLeft : juce::Justification::centredRight, false);
        auto labels = labelled ? r.removeFromBottom (14.0f) : juce::Rectangle<float>();
        const auto plot = slim ? r : r.withTrimmedTop (6.0f).withTrimmedBottom (2.0f);
        const auto xOf = [&] (float hz) { return plot.getX() + plot.getWidth() * uOf (hz); };
        g.setColour (currentPalette.gridLines.withAlpha (0.05f));
        for (float hz : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f }) g.drawVerticalLine (juce::roundToInt (xOf (hz)), plot.getY(), plot.getBottom());
        std::vector<int> slopes;
        for (int j = 0; j + 1 < count; ++j) slopes.push_back (processor.getCrossoverSlope (j));
        const int lowOrder = whole || band == 0 ? 0 : slopes[(size_t) band - 1], highOrder = whole || band == count - 1 ? 0 : slopes[(size_t) band];
        sound.paint (g, plot, processor.getSpectrumTap(), processor.getSampleRateForDisplay(), whole ? 20.0f : juce::jmax (20.0f, lo), whole ? 20000.0f : hi, colour, lowOrder, highOrder);
        const double sr = processor.getSampleRateForDisplay();
        const auto curve = [&] (int b, const std::vector<float>& at, bool floor)
        {
            juce::Path p;
            bool started = false;
            for (int i = 0; i <= 200; ++i)
            {
                const float f = hzOf ((float) i / 200.0f);
                float m = 1.0f;
                if (b > 0) m *= triad::CrossoverFilter::highMagnitude (slopes[(size_t) b - 1], f, at[(size_t) b - 1], sr);
                if (b < count - 1) m *= triad::CrossoverFilter::lowMagnitude (slopes[(size_t) b], f, at[(size_t) b], sr);
                const float db = juce::jlimit (-30.0f, 0.0f, juce::Decibels::gainToDecibels (m, -100.0f));
                const auto pt = juce::Point<float> (plot.getX() + plot.getWidth() * (float) i / 200.0f, plot.getY() + plot.getHeight() * (-db / 30.0f));
                if (! floor && db <= -29.9f) { started = false; continue; }
                if (! started) { p.startNewSubPath (pt); started = true; } else p.lineTo (pt);
            }
            return p;
        };
        const auto filled = [&] (const juce::Path& line)
        {
            juce::Path fill (line);
            fill.lineTo (plot.getRight(), plot.getBottom()); fill.lineTo (plot.getX(), plot.getBottom()); fill.closeSubPath();
            return fill;
        };
        for (int b = 0; b < count; ++b)
        {
            const bool mine = whole || b == band;
            g.setColour (bandColour (b).withAlpha (mine ? 0.14f : 0.05f)); g.fillPath (filled (curve (b, cuts, true)));
            g.setColour (bandColour (b).withAlpha (mine ? 0.9f : 0.3f));
            g.strokePath (curve (b, cuts, false), juce::PathStrokeType (mine ? 1.6f : 1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        if (! whole)
            for (const auto& at : extremes (cuts, count))
            {
                juce::Path dashed;
                const float dash[] { 3.0f, 3.0f };
                juce::PathStrokeType (1.2f).createDashedStroke (dashed, curve (band, at, false), dash, 2);
                g.setColour (colour.withAlpha (0.7f));
                g.fillPath (dashed);
            }
        g.setColour (triad::stitch::quiet (0.4f)); g.setFont (stitch::body (10.5f));
        if (labelled)
            for (auto [f, t] : std::initializer_list<std::pair<float, const char*>> { { 50.0f, "50" }, { 100.0f, "100" }, { 500.0f, "500" }, { 1000.0f, "1 kHz" }, { 5000.0f, "5 kHz" }, { 10000.0f, "10 kHz" } })
                g.drawText (t, juce::Rectangle<float> (50.0f, 14.0f).withCentre ({ xOf (f), labels.getCentreY() }), juce::Justification::centred, false);
    }
    // The crossovers with this band's moving edges at the two ends of their sweeps (which ends go together depends on
    // how the LFO moves the band).
    std::vector<std::vector<float>> extremes (const std::vector<float>& cuts, int count) const
    {
        const int edge = processor.getLfoInfo (band, lfo).edge;
        if (edge < 0) return {};
        const auto sweepOf = [&] (int j) -> std::pair<float, float>
        {
            if (j < 0 || j >= count - 1) return {};
            const auto s = processor.crossoverSweep (j);
            return s.second > 0.0f ? s : std::pair<float, float> { cuts[(size_t) j], cuts[(size_t) j] };
        };
        const int low = band - 1, high = band;
        const auto sl = sweepOf (low), sh = sweepOf (high);
        std::vector<std::vector<float>> ends (2, cuts);
        const auto set = [&] (std::vector<float>& at, int j, float hz) { if (j >= 0 && j < count - 1) at[(size_t) j] = hz; };
        if (edge == D::openEdges)
        {
            set (ends[0], low, sl.first); set (ends[0], high, sh.second);   // open
            set (ends[1], low, sl.second); set (ends[1], high, sh.first);   // closed
        }
        else
        {
            if (edge != D::highEdge) { set (ends[0], low, sl.first); set (ends[1], low, sl.second); }
            if (edge != D::lowEdge) { set (ends[0], high, sh.first); set (ends[1], high, sh.second); }
        }
        return ends;
    }
    void timerCallback() override
    {
        if (large) return;   // (the sound moves: frame)
        // Redrawn only when something it shows has changed.
        auto k = processor.heardCrossovers();
        k.push_back ((float) processor.getBandCount());
        for (int j = 0; j + 1 < processor.getBandCount(); ++j) k.push_back ((float) processor.getCrossoverSlope (j));
        for (int j : { band - 1, band }) { const auto s = processor.crossoverSweep (j); k.push_back (s.first); k.push_back (s.second); }
        if (k != key) { key = std::move (k); repaint(); }
    }
    TriadProcessor& processor;
    int band = 0, lfo = 0;
    std::vector<float> key;
    double lastFrame = 0.0;
    juce::SharedResourcePointer<triad::ui::FramePacer> pacer;
    juce::VBlankAttachment frames { this, [this] (double t) { frame (t); } };
};
bool LfoPage::isEdgeNowShowing() const { return edgeNow != nullptr && edgeNow->isVisible(); }
juce::Rectangle<int> LfoPage::getEdgeNowBounds() const { return edgeNow != nullptr ? edgeNow->getBounds() : juce::Rectangle<int>(); }

juce::String LfoShapeHost::valueLabel (int percent) const
{
    // A band-edge LFO: the grid's height is a frequency (the edge, or the band's middle when it sweeps), or how open the
    // band is (widen / narrow).
    const auto m = edgeMap (processor, band, lfo);
    if (m.edge < 0) return ShapeHost::valueLabel (percent);
    if (m.edge == D::openEdges) return percent == 100 ? "open" : percent == 0 ? "closed" : ShapeHost::valueLabel (percent);
    return shortHz (m.mainHz ((float) percent / 100.0f));
}
juce::String LfoShapeHost::pointLabel (const triad::mod::Point& p) const
{
    const auto m = edgeMap (processor, band, lfo);
    if (m.edge < 0) return {};
    if (m.edge == D::openEdges || m.edge == D::moveEdges)
    {
        // Both edges move: the band's range at this point.
        const auto [lo, hi] = m.at (p.y);
        return shortHz (hzOf (lo)) + juce::String::fromUTF8 ("\xe2\x80\x93") + shortHz (hzOf (hi)) + " Hz";
    }
    return hzText (m.mainHz (p.y));
}
juce::String LfoShapeHost::segmentLabel (const triad::mod::Point& from, const triad::mod::Point& to) const
{
    const auto m = edgeMap (processor, band, lfo);
    if (m.edge < 0 || m.edge == D::openEdges) return {};
    if (m.edge == D::moveEdges)
    {
        // Both edges move by the same number of octaves (in Hz each by its own amount).
        const float oct = (m.at (to.y).first - m.at (from.y).first) * std::log2 (1000.0f);
        if (std::abs (oct) < 0.05f) return {};
        return (oct > 0.0f ? juce::String::fromUTF8 ("\xe2\x86\x91 ") : juce::String::fromUTF8 ("\xe2\x86\x93 ")) + juce::String (std::abs (oct), 1) + " oct";
    }
    return changeText (m.mainHz (from.y), m.mainHz (to.y));
}
int LfoShapeHost::segmentLabelMode() const { return edgeMap (processor, band, lfo).edge >= 0 ? 2 : 0; }
bool LfoShapeHost::fillsUnderLine() const { return edgeMap (processor, band, lfo).edge < 0; }
std::vector<std::pair<float, juce::String>> LfoShapeHost::valueMarks() const
{
    // A frequency scale for an edge (or, sweeping, for the band's middle): 20, 50, 100, 200, 500, 1k ... 20k labelled,
    // with an unlabelled tick at every other step of each decade (30, 40, 60 ... 9k).
    const auto m = edgeMap (processor, band, lfo);
    std::vector<std::pair<float, juce::String>> marks;
    if (m.edge < 0 || m.edge == D::openEdges) return marks;
    for (float decade : { 10.0f, 100.0f, 1000.0f, 10000.0f })
        for (int k = 1; k <= 9; ++k)
        {
            const float hz = decade * (float) k;
            if (hz < 19.9f || hz > 20001.0f) continue;
            const float u = uOf (hz);
            const float v = m.locked ? (u - m.uL) / juce::jmax (0.001f, m.w())
                          : m.edge == D::moveEdges ? (u - 0.5f * m.w()) / juce::jmax (0.001f, 1.0f - m.w()) : u;
            const bool labelled = (k == 1 || k == 2 || k == 5) && ! (m.locked && (std::abs (v) < 0.06f || std::abs (v - 1.0f) < 0.06f));
            if (v >= -0.001f && v <= 1.001f) marks.push_back ({ juce::jlimit (0.0f, 1.0f, v), labelled ? shortHz (hz) : juce::String() });
        }
    if (m.locked) { marks.push_back ({ 0.0f, shortHz (hzOf (m.uL)) }); marks.push_back ({ 1.0f, shortHz (hzOf (m.uH)) }); }   // the band's edges
    return marks;
}
// ---- Behind the grid: the sound coming in --------------------------------------------------------------------------
bool LfoShapeHost::hasBackdrop() const { return page.hasBackdrop(); }
bool LfoShapeHost::backdropFollowsPlayhead() const { return page.showsWave(); }
bool LfoPage::showsWave() const { return ! showsEdges() && getBackdrop() == TriadSettings::Backdrop::waveform; }
bool LfoPage::showsEdges() const { return edgeMap (processor, band, lfo).edge >= 0; }
bool LfoPage::hasBackdrop() const { return showsEdges() || getBackdrop() != TriadSettings::Backdrop::off; }
void LfoShapeHost::paintBackdrop (juce::Graphics& g, juce::Rectangle<float> plot) { page.paintBackdrop (g, plot); }

struct LfoPage::Backdrop
{
    std::array<float, triad::WaveTrace::bins> level {};
    std::array<int, triad::WaveTrace::bins> age {};
    triad::ui::SpectrumBackdrop spectrum;
};

TriadSettings::Backdrop LfoPage::getBackdrop() const
{
    // The setting (changed in any Triad's gear menu) is read twice a second, not every frame.
    const bool audio = processor.getTrigger (band).audio;
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (audio != backdropAudio || now - backdropChecked > 500.0)
    {
        backdropAudio = audio;
        backdropChecked = now;
        backdropMode = settings->getLfoBackdrop (audio);
        fullSpectrum = settings->getLfoFullSpectrum();
    }
    return backdropMode;
}
bool LfoPage::spectrumShown() const { return showsEdges() ? edgeSpectrum : getBackdrop() == TriadSettings::Backdrop::spectrum; }
void LfoPage::setSpectrumShown (bool on)
{
    if (showsEdges()) edgeSpectrum = on;
    else
    {
        // The gear menu's choice for this band's TRIGGER: the spectrum, or back to what it was before.
        const bool audio = processor.getTrigger (band).audio;
        auto& before = beforeSpectrum[audio ? 1 : 0];
        const auto now = settings->getLfoBackdrop (audio);
        if (on && now != TriadSettings::Backdrop::spectrum) before = now;
        settings->setLfoBackdrop (audio, on ? TriadSettings::Backdrop::spectrum : before);
        backdropChecked = -1.0;
    }
    updateSpectrumButtons();
    shapes.getEditor().repaint();
}
void LfoPage::updateSpectrumButtons()
{
    const bool shown = spectrumShown();
    spectrumButton.setToggleState (shown, juce::dontSendNotification);
    fullSpectrumButton.setToggleState (fullSpectrum, juce::dontSendNotification);
    fullSpectrumButton.setAlpha (shown ? 1.0f : 0.6f);
}
std::pair<float, float> LfoPage::spectrumView (float lowU, float highU) const
{
    getBackdrop();   // the settings as they are
    if (fullSpectrum) return { 20.0f, 20000.0f };
    lowU = juce::jlimit (0.0f, 1.0f, lowU);
    highU = juce::jlimit (lowU, 1.0f, highU);
    constexpr float octave = 0.1f;   // the 10 octaves from 20 Hz to 20 kHz are 0..1
    if (highU - lowU < octave)
    {
        const float c = juce::jlimit (0.5f * octave, 1.0f - 0.5f * octave, 0.5f * (lowU + highU));
        lowU = c - 0.5f * octave;
        highU = c + 0.5f * octave;
    }
    return { hzOf (lowU), hzOf (highU) };
}
void LfoPage::visibilityChanged()
{
    if (! isVisible()) processor.setTracedLfo (-1, -1);   // nothing traced while the tab is closed
}
void LfoPage::paintBackdrop (juce::Graphics& g, juce::Rectangle<float> plot)
{
    // The band's slopes (0.20.0): the lit range fades as they do.
    const int lowOrder = ! TriadProcessor::isExtraChain (band) && band > 0 ? processor.getCrossoverSlope (band - 1) : 0;
    const int highOrder = ! TriadProcessor::isExtraChain (band) && band < processor.getBandCount() - 1 ? processor.getCrossoverSlope (band) : 0;
    if (backdrop == nullptr) backdrop = std::make_unique<Backdrop>();
    const auto colour = bandColour (band);
    if (const auto m = edgeMap (processor, band, lfo); m.edge >= 0)
    {
        // Design: what passes (lit in the band's colour) and what is cut (darker) across the cycle, as the line moves
        // the edges; then the spectrum, across or turned up the side.
        processor.setTracedLfo (-1, -1);
        const auto shape = processor.getLfoInfo (band, lfo).shape;
        const bool hzScale = m.edge != D::openEdges;
        const float bottomU = m.locked ? m.uL : m.edge == D::moveEdges ? 0.5f * m.w() : 0.0f, topU = m.locked ? m.uH : m.edge == D::moveEdges ? 1.0f - 0.5f * m.w() : 1.0f;
        const auto yForU = [&] (float u) { return plot.getBottom() - plot.getHeight() * (u - bottomU) / juce::jmax (0.001f, topU - bottomU); };
        juce::Path pass;
        std::vector<juce::Point<float>> lows, highs;
        float travelLow = 1.0f, travelHigh = 0.0f;   // where the band's edges go over the cycle
        for (float x = plot.getX(); x <= plot.getRight() + 0.5f; x += 3.0f)
        {
            const float v = triad::mod::evaluate (shape, (x - plot.getX()) / plot.getWidth());
            const auto [lo, hi] = m.at (v);
            travelLow = juce::jmin (travelLow, lo);
            travelHigh = juce::jmax (travelHigh, hi);
            if (hzScale) { lows.push_back ({ x, juce::jlimit (plot.getY(), plot.getBottom(), yForU (lo)) }); highs.push_back ({ x, juce::jlimit (plot.getY(), plot.getBottom(), yForU (hi)) }); }
            else
            {
                // Widen / narrow: the grid's height is how open it is; what passes drawn round the grid's middle, as
                // wide as the line is high (closed: nothing; open: all of it).
                const float mid = plot.getCentreY(), half = 0.5f * plot.getHeight() * juce::jlimit (0.0f, 1.0f, v);
                lows.push_back ({ x, mid + half });
                highs.push_back ({ x, mid - half });
            }
        }
        pass.startNewSubPath (highs.front());
        for (auto& p : highs) pass.lineTo (p);
        for (auto it = lows.rbegin(); it != lows.rend(); ++it) pass.lineTo (*it);
        pass.closeSubPath();
        g.setColour (juce::Colours::black.withAlpha (0.28f));   // cut
        g.fillRect (plot);
        g.setColour (colour.withAlpha (0.13f));                  // passes
        g.fillPath (pass);
        g.setColour (colour.withAlpha (0.55f));
        juce::Path lowLine, highLine;
        for (size_t i = 0; i < lows.size(); ++i)
        {
            if (i == 0) { lowLine.startNewSubPath (lows[i]); highLine.startNewSubPath (highs[i]); }
            else { lowLine.lineTo (lows[i]); highLine.lineTo (highs[i]); }
        }
        const float dash[] { 3.0f, 3.0f };
        juce::PathStrokeType stroke (1.0f);
        juce::Path dashedLow, dashedHigh;
        stroke.createDashedStroke (dashedLow, lowLine, dash, 2);
        stroke.createDashedStroke (dashedHigh, highLine, dash, 2);
        if (m.edge != D::lowEdge) g.fillPath (dashedHigh);
        if (m.edge != D::highEdge) g.fillPath (dashedLow);
        if (edgeSpectrum)
        {
            const auto heard = processor.heardCrossovers();
            const float lowHz = band > 0 && band - 1 < (int) heard.size() ? heard[(size_t) band - 1] : 20.0f;
            const float highHz = band < (int) heard.size() ? heard[(size_t) band] : 20000.0f;
            // Lit where the band is right now: it slides as the LFO moves the edges (Thomas: light up the part of the mix
            // being worked on).
            // Across: the band's range when locked (stretched so it fills the grid), else where the LFO takes its edges;
            // FULL SPECTRUM: 20 Hz to 20 kHz (0.21.0).
            const auto view = spectrumView (m.locked ? m.uL : travelLow, m.locked ? m.uH : travelHigh);
            backdrop->spectrum.paint (g, plot, processor.getSpectrumTap(), processor.getSampleRateForDisplay(), lowHz, highHz, colour, lowOrder, highOrder,
                                      view.first, view.second);
            paintSpectrumEnds (g, plot, view, shapes.getEditor().getSigns());
        }
        if (m.locked)
        {
            // A tag in the corner: what it is locked to.
            const auto text = juce::String::fromUTF8 ("LOCKED TO BAND ") + juce::String (band + 1) + juce::String::fromUTF8 ("  \xc2\xb7  ")
                            + triad::ui::formatHz (hzOf (m.uL)) + juce::String::fromUTF8 (" \xe2\x80\x93 ") + triad::ui::formatHz (hzOf (m.uH));
            g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
            const float tw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), text) + 16.0f;
            const auto tag = juce::Rectangle<float> (plot.getX() + 8.0f, plot.getY() + 22.0f, tw, 17.0f);
            g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (tag, 4.0f);
            g.setColour (colour); g.drawRoundedRectangle (tag.reduced (0.5f), 4.0f, 1.0f);
            g.drawText (text, tag, juce::Justification::centred);
        }
        return;
    }
    if (getBackdrop() != TriadSettings::Backdrop::spectrum)
    {
        processor.setTracedLfo (band, lfo);
        processor.readLfoTrace (backdrop->level, backdrop->age);
        const auto trigger = processor.getTrigger (band);
        triad::ui::drawWaveTrace (g, plot, backdrop->level, backdrop->age, colour, trigger.audio ? trigger.thresholdDb : std::numeric_limits<float>::quiet_NaN());
        return;
    }
    processor.setTracedLfo (-1, -1);
    // The spectrum (as the BANDS tab's): the band's range lit in its colour, the rest faint; across, the band as set
    // (0.21.0: as large as the grid, "you see the area you're affecting"), or 20 Hz to 20 kHz with FULL SPECTRUM.
    float low = 20.0f, high = 20000.0f, viewLow = 0.0f, viewHigh = 1.0f;
    if (! TriadProcessor::isExtraChain (band))
    {
        const auto cuts = processor.heardCrossovers();   // where the band is right now (with its edge LFOs)
        if (band > 0 && band - 1 < (int) cuts.size()) low = cuts[(size_t) band - 1];
        if (band < (int) cuts.size()) high = cuts[(size_t) band];
        const auto set = processor.effectiveCrossovers();
        if (band > 0 && band - 1 < (int) set.size()) viewLow = uOf (set[(size_t) band - 1]);
        if (band < (int) set.size()) viewHigh = uOf (set[(size_t) band]);
    }
    const auto view = spectrumView (viewLow, viewHigh);
    backdrop->spectrum.paint (g, plot, processor.getSpectrumTap(), processor.getSampleRateForDisplay(), low, high, colour, lowOrder, highOrder,
                              view.first, view.second);
    paintSpectrumEnds (g, plot, view, shapes.getEditor().getSigns());
}

// Trigger, on top of the side menu (0.26.0): what starts the band's LFOs, every choice in sight as a sign with its word: Song or Audio; with Audio which sound it listens to,
// what starts it again, and the threshold: the level runs under its line, the light flashes when the LFOs start again (dim while they wait for sound).
class LfoPage::TriggerPanel final : public juce::Component, private juce::Timer
{
public:
    enum Choice { song = 0, audio, thisBand, fullSound, everyHit, afterPause, numChoices };
    explicit TriggerPanel (LfoPage& p) : page (p)
    {
        using triad::signs::Sign; static const std::tuple<Sign, const char*, const char*> what[] { { Sign::song, "Song", "Runs with the song" }, { Sign::audio, "Audio", "Starts when sound comes in" }, { Sign::thisBand, "This band", "Listens to its own sound" }, { Sign::fullSound, "Full sound", "Listens to everything" }, { Sign::everyHit, "Every hit", "Each hit starts it again" }, { Sign::afterPause, "After a pause", "Again after a beat of quiet" } };
        for (int i = 0; i < numChoices; ++i)
        {
            auto& b = buttons[(size_t) i]; const auto& [sign, word, hint] = what[i]; b.setName (word); b.setButtonText (word); triad::signs::setSign (b, sign, word); b.getProperties().set ("signChoice", true); stitch::setHint (b, hint); b.setLookAndFeel (&triad::stitch::words());
            b.onClick = [this, i] { choose (i); }; addAndMakeVisible (b);
        }
        threshold.setSliderStyle (juce::Slider::LinearHorizontal); threshold.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0); threshold.setRange (TriadProcessor::minTriggerDb, TriadProcessor::maxTriggerDb, 1.0); threshold.setDoubleClickReturnValue (true, -24.0);
        stitch::setHint (threshold, "How loud a sound has to be"); threshold.typeArea = [this] { return juce::Rectangle<int> (getWidth() - 56, threshold.getBounds().getCentreY() - 11, 56, 22); };
        threshold.onValueChange = [this] { auto t = page.processor.getTrigger (page.band); t.thresholdDb = (float) threshold.getValue(); page.processor.setTrigger (page.band, t); repaint(); }; addAndMakeVisible (threshold); startTimerHz (60);
    }
    ~TriggerPanel() override { stopTimer(); for (auto& b : buttons) b.setLookAndFeel (nullptr); }
    int neededHeight() const { return page.processor.getTrigger (page.band).audio ? 130 : 64; }
    juce::Button& getChoice (int i) { return buttons[(size_t) juce::jlimit (0, (int) numChoices - 1, i)]; }
    juce::Slider& getThreshold() { return threshold; }
    void refresh()
    {
        const auto t = page.processor.getTrigger (page.band); const bool extra = TriadProcessor::isExtraChain (page.band); const auto colour = extra ? accent : bandColour (page.band);
        const bool on[] { ! t.audio, t.audio, ! t.listenFull, t.listenFull, ! t.afterPause, t.afterPause };
        for (int i = 0; i < numChoices; ++i) { auto& b = buttons[(size_t) i]; b.setToggleState (on[i], juce::dontSendNotification); b.setColour (juce::TextButton::buttonOnColourId, colour); b.setVisible (i < thisBand || t.audio); triad::signs::setSignBand (b, extra ? -1 : page.band); }
        threshold.setVisible (t.audio); threshold.setColour (juce::Slider::trackColourId, colour); if (! threshold.isMouseButtonDown()) threshold.setValue (t.thresholdDb, juce::dontSendNotification); repaint();
    }
    void resized() override
    {
        int x = 0; for (int i : { 0, 1 }) { buttons[(size_t) i].setBounds (x, 24, 58, triad::signs::signHeight); x += 62; } x = 0;
        for (int i = thisBand; i < numChoices; ++i) { const int w = i == afterPause ? 78 : i == fullSound ? 62 : 56; buttons[(size_t) i].setBounds (x, 65, w, triad::signs::signHeight); x += w; }
        threshold.setBounds (62, 105, juce::jmax (20, getWidth() - 62 - 52), 22);
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (triad::stitch::quiet (0.85f)); g.setFont (stitch::light (16.0f)); g.drawText ("Trigger", 0, 0, 120, 20, juce::Justification::centredLeft, false); if (! threshold.isVisible()) return;
        const auto r = threshold.getBounds().toFloat(); const float flash = juce::jlimit (0.0f, 1.0f, 1.0f - (float) (juce::Time::getMillisecondCounterHiRes() - lastHit) / 250.0f);
        g.setFont (stitch::body (12.0f)); g.setColour (triad::stitch::quiet (0.5f)); g.drawText ("Threshold", 0, (int) r.getY(), 62, (int) r.getHeight(), juce::Justification::centredLeft, false);
        g.setColour (triad::stitch::quiet (0.95f)); g.drawText (juce::String (juce::roundToInt (threshold.getValue())) + " dB", getWidth() - 56, (int) r.getY(), 56, (int) r.getHeight(), juce::Justification::centredRight, false);
        // The level under the line; its light at the word, at every restart.
        const auto toX = [&r] (float db) { return r.getX() + 8.0f + (r.getWidth() - 16.0f) * juce::jlimit (0.0f, 1.0f, (db - TriadProcessor::minTriggerDb) / (TriadProcessor::maxTriggerDb - TriadProcessor::minTriggerDb)); }; const float x = toX (shownLevel); const auto colour = threshold.findColour (juce::Slider::trackColourId);
        if (x > toX (-60.0f) + 1.0f) { g.setColour (shownLevel >= (float) threshold.getValue() ? colour.brighter (0.5f) : triad::stitch::quiet (0.35f)); g.fillRoundedRectangle (toX (-60.0f), r.getBottom() - 3.0f, x - toX (-60.0f), 2.0f, 1.0f); }
        if (flash > 0.0f || ! waiting) { g.setColour (colour.brighter (0.4f).withAlpha (0.35f + 0.65f * flash)); g.fillEllipse (juce::Rectangle<float> (4.0f + 2.5f * flash, 4.0f + 2.5f * flash).withCentre ({ 57.0f, r.getCentreY() + 1.0f })); }
    }
private:
    void choose (int i)
    {
        auto t = page.processor.getTrigger (page.band); const bool was = t.audio; if (i <= audio) t.audio = i == audio; else if (i <= fullSound) t.listenFull = i == fullSound; else t.afterPause = i == afterPause; page.processor.setTrigger (page.band, t);
        page.processor.setStatus ((TriadProcessor::isExtraChain (page.band) ? TriadProcessor::chainName (page.band) : "Band " + juce::String (page.band + 1)) + (t.audio ? "'s LFOs start when sound comes in" : "'s LFOs run with the song"));
        refresh(); if (was != t.audio) page.resized(); page.getEditor().repaint();
    }
    void timerCallback() override
    {
        if (! isShowing()) return;
        const auto now = page.processor.getTrigger (page.band); if (! (now == seen) || page.band != seenBand) { const bool taller = now.audio != seen.audio || page.band != seenBand; seen = now; seenBand = page.band; refresh(); if (taller) page.resized(); }   // (undone, a preset, another band)
        const auto status = page.processor.getTriggerStatus (page.band); const float before = shownLevel; shownLevel = juce::jmax (status.levelDb, shownLevel - 1.0f);   // (falls back smoothly)
        if (status.count != lastCount) { lastCount = status.count; lastHit = juce::Time::getMillisecondCounterHiRes(); } waiting = status.waiting;
        if (now.audio && (! juce::approximatelyEqual (before, juce::jmax (-100.0f, shownLevel)) || juce::Time::getMillisecondCounterHiRes() - lastHit < 400.0)) repaint (0, 102, getWidth(), 28);
    }
    LfoPage& page; std::array<juce::TextButton, numChoices> buttons; triad::stitch::ValueSlider threshold; TriadProcessor::TriggerSettings seen; int seenBand = -100;
    float shownLevel = -100.0f; int lastCount = 0; double lastHit = 0.0; bool waiting = true;
};

// ---- LFO page -----------------------------------------------------------------------------------------
LfoPage::LfoPage (TriadProcessor& p) : processor (p)
{
    trigger = std::make_unique<TriggerPanel> (*this);
    addAndMakeVisible (*trigger);
    setTitle ("LFO");
    tabView.setViewedComponent (&tabHolder, false);
    tabView.setScrollBarsShown (false, ! GenerateDrawer::enabled, false, GenerateDrawer::enabled);   // (mock-up: no bar; the wheel and the chosen card scroll it)
    tabView.setScrollBarThickness (5);
    addAndMakeVisible (tabView);
    addLfoButton.onClick = [this]
    {
        const int index = processor.addLfo (band);
        if (index >= 0) select (band, index);
    };
    addAndMakeVisible (addLfoButton);
    shapes.onChange = [this] { refresh(); };
    shapes.askName = [this] (const juce::String& title, const juce::String& initial, std::function<void (const juce::String&)> done)
    {
        if (askName != nullptr) askName (title, initial, std::move (done));
        else done (initial);
    };
    shapes.setLayout (ShapePanel::Layout::browser);   // 0.16.1: as Triad Time's (the browser under the grid)
    shapes.getEditor().getSigns().size = 0.8f;       // 0.27.0: the bar over selected points smaller than in Triad Time (541)
    addAndMakeVisible (shapes);
    addAndMakeVisible (shapes.getBrowser());
    generator.setTarget (&shapes.getEditor());
    generator.onKeep = [this] { shapes.keepGenerated(); };
    generator.setSources ({ triad::mod::Source::infiltrator, triad::mod::Source::shaperBox });   // each trained on its own set
    addAndMakeVisible (generator);
    if (GenerateDrawer::enabled)   // (0.23.0 mock-up: Generate in a drawer, the presets 7 across)
    {
        drawer.setContent (generator);
        addChildComponent (drawer);
        addAndMakeVisible (drawer.getButton());
    }
    stitch::setHint (addRouteButton, "Another knob it moves");
    addRouteButton.onClick = [this]
    {
        if (processor.isLearningParameter()) { processor.cancelParameterLearn(); updateToolbar(); return; }
        enum { learnId = 100000 };   // + the slot whose window LEARN opens
        juce::PopupMenu menu;
        menu.addSectionHeader ("ROUTE " + processor.getLfoInfo (band, lfo).name.toUpperCase() + " TO");
        std::vector<TriadProcessor::Destination> list;
        addDestinationItems (menu, processor, band, nullptr, list);
        menu.addSeparator();
        // LEARN opens the effect's window if it is closed (an open one is left as it is). With several effects,
        // pick the one to open; a knob moved in any of the band's open windows is linked.
        std::vector<int> loaded;
        for (int s = 0; s < processor.getSlotCount (band); ++s)
            if (processor.getSlotInfo (band, s).loaded) loaded.push_back (s);
        if (loaded.size() == 1)
        {
            menu.addItem (learnId + loaded[0], "LEARN: move a knob in " + processor.getSlotInfo (band, loaded[0]).name + "'s window...");
        }
        else if (loaded.size() > 1)
        {
            juce::PopupMenu effects;
            effects.addSectionHeader ("OPEN ITS WINDOW, THEN MOVE A KNOB");
            for (int s : loaded)
                addItemWithRight (effects, learnId + s, juce::String (s + 1) + u8 (" \xc2\xb7 ") + processor.getSlotInfo (band, s).name,
                                  processor.isEffectWindowOpen (band, s) ? "open" : "");
            addSubMenu (menu, "LEARN: move a knob in an effect's window", std::move (effects));
        }
        else
        {
            menu.addItem (learnId, "LEARN: move a knob in an effect's window...", false);
        }
        juce::Component::SafePointer<LfoPage> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&addRouteButton), [safe, list] (int choice)
        {
            if (safe == nullptr) return;
            if (choice >= learnId) { safe->startLearn (choice - learnId); return; }
            if (choice < 1 || choice > (int) list.size()) return;
            safe->processor.addRoute (safe->band, safe->lfo, list[(size_t) choice - 1]);
            safe->refresh();
        });
    };
    addAndMakeVisible (addRouteButton);
    stitch::setHint (learnButton, "Turn a knob to link it");
    learnButton.onClick = [this] { showLearnMenu(); };
    addAndMakeVisible (learnButton);
    routeView.setViewedComponent (&routeHolder, false);
    routeView.setScrollBarsShown (true, false);
    routeView.setScrollBarThickness (5);
    addAndMakeVisible (routeView);
    spectrumButton.setClickingTogglesState (true);
    spectrumButton.setToggleState (edgeSpectrum, juce::dontSendNotification);
    stitch::setHint (spectrumButton, "See the sound behind it"); triad::signs::setSign (spectrumButton, triad::signs::Sign::spectrum, "Spectrum", triad::signs::barScale); triad::signs::setSign (fullSpectrumButton, triad::signs::Sign::fullSpectrum, "Full spectrum", triad::signs::barScale);
    spectrumButton.onClick = [this] { setSpectrumShown (spectrumButton.getToggleState()); };
    spectrumButton.setColour (juce::TextButton::buttonOnColourId, accent.withAlpha (0.85f));
    spectrumButton.setColour (juce::TextButton::textColourOnId, inkColour);
    addAndMakeVisible (spectrumButton);
    fullSpectrumButton.setClickingTogglesState (true);
    stitch::setHint (fullSpectrumButton, "The whole sound behind it");
    fullSpectrumButton.onClick = [this]
    {
        fullSpectrum = fullSpectrumButton.getToggleState();
        settings->setLfoFullSpectrum (fullSpectrum);
        if (! spectrumShown()) setSpectrumShown (true);
        updateSpectrumButtons();
        shapes.getEditor().repaint();
    };
    fullSpectrumButton.setColour (juce::TextButton::buttonOnColourId, accent.withAlpha (0.85f));
    fullSpectrumButton.setColour (juce::TextButton::textColourOnId, inkColour);
    addAndMakeVisible (fullSpectrumButton);
    fullSpectrum = settings->getLfoFullSpectrum();
    { const auto start = settings->getLfoStart(); shapes.getEditor().gridDivision = start.grid; shapes.getEditor().triplet = start.triplet; }   // (0.25.0: the grid it opens with)
    stitch::setHint (slopeButton, "How steep, right-click to type");
    slopeButton.onType = [this]
    {
        const auto dividers = movedDividers(); if (dividers.empty()) return;
        slopeTyping.open (*this, slopeButton.getBounds().withSizeKeepingCentre (juce::jmax (60, slopeButton.getWidth()), 24), juce::String (triad::CrossoverFilter::dbPerOctave (processor.getCrossoverSlope (dividers.front()))), accent, juce::Justification::centred,
                          [this] (const juce::String& text)
        {
            double db = 0.0;
            if (! triad::stitch::typedNumber (text, db)) return;
            const int order = juce::jlimit (triad::CrossoverFilter::minOrder, triad::CrossoverFilter::maxOrder, juce::roundToInt (std::abs (db) / 6.0));
            for (int d : movedDividers()) processor.setCrossoverSlope (d, order);
            updateSlopeButton();
            getEditor().repaint();
        });
    };
    slopeButton.onClick = [this] { showSlopeMenu(); };
    addChildComponent (slopeButton);
    EdgeNow::large = GenerateDrawer::enabled;   // (the mock-up)
    edgeNow = std::make_unique<EdgeNow> (processor);
    addChildComponent (*edgeNow);
    removeLfoButton.onClick = [this]
    {
        if (processor.removeLfo (band, lfo)) select (band, juce::jmax (0, lfo - 1));
    };
    addChildComponent (removeLfoButton);
    if (GenerateDrawer::enabled)
    {
        // TRIGGER and ROUTING move into a drawer (the mock-up).
        routingHolder.onPaint = [this] (juce::Graphics& g) { paintRouting (g, routingHolder.getLocalBounds()); };
        for (auto* c : std::initializer_list<juce::Component*> { trigger.get(), &routeView, &addRouteButton, &learnButton })
            routingHolder.addAndMakeVisible (*c);
        routingHolder.addChildComponent (removeLfoButton);
        routingDrawer.onOpen = [this] { drawer.setOpen (false); };
        drawer.onOpen = [this] { routingDrawer.setOpen (false); };
        routingDrawer.setIcon (GenerateDrawer::Icon::routing, "Trigger and routing");
        routingDrawer.setContent (routingHolder);
        addChildComponent (routingDrawer);
        addAndMakeVisible (routingDrawer.getButton());
        stitch::setHint (bandChooser, "Which band");
        bandChooser.onClick = [this] { showBandChooserMenu(); };
        addAndMakeVisible (bandChooser);
        stitch::setHint (lfoChooser, "Which LFO, right-click for more");
        stitch::setHint (removeLfoButton, "Remove this LFO");
        juce::Component::SafePointer<LfoPage> safe (this);
        lfoChooser.onLight = [safe] { if (safe != nullptr) { safe->processor.setLfoOn (safe->band, safe->lfo, ! safe->processor.isLfoOn (safe->band, safe->lfo)); safe->refresh(); } };
        lfoChooser.onMenu = [safe] { if (safe != nullptr) safe->showLfoMenu (safe->lfo); };
        lfoChooser.onClick = [this] { showLfoChooserMenu(); };
        addAndMakeVisible (lfoChooser);
    }
    select (0, processor.getBandLfo (0));
}
LfoPage::~LfoPage() { processor.setTracedLfo (-1, -1); }
juce::Component& LfoPage::getTriggerPanel() noexcept { return *trigger; }
juce::Button& LfoPage::getTriggerChoice (int i) noexcept { return trigger->getChoice (i); }
juce::Slider& LfoPage::getTriggerThreshold() noexcept { return trigger->getThreshold(); }

juce::String LfoPage::signature() const
{
    juce::String s;
    s << processor.getBandCount() << ":" << processor.getStructureVersion() << ":";
    for (int i = 0; i < processor.getLfoCount (band); ++i)
    {
        const auto l = processor.getLfoInfo (band, i);
        s << l.id << l.target << (l.active ? "+" : "-") << (processor.isEdgeLfoLocked (band, i) ? "L" : "") << ";";
    }
    s << "|" << processor.getRouteCount (band);
    for (int r : processor.getRoutesFrom (band, lfo)) s << "," << r;
    return s;
}
void LfoPage::select (int b, int l)
{
    band = TriadProcessor::isExtraChain (b) ? b : juce::jlimit (0, juce::jmax (0, processor.getBandCount() - 1), b);
    lfo = juce::jlimit (0, juce::jmax (0, processor.getLfoCount (band) - 1), l);
    host.band = band; host.lfo = lfo;
    shapes.setHost (&host);
    builtSignature.clear();
    refresh();
}
void LfoPage::startLearn (int slot)
{
    if (! processor.beginParameterLearn (band, lfo))
    {
        processor.setStatus (TriadProcessor::isExtraChain (band) ? "LEARN: " + TriadProcessor::chainName (band) + " has no effect loaded"
                                                                 : juce::String ("LEARN: this band has no effect loaded"));
        return;
    }
    // Open the effect's window to move a knob in. If it is open already it is left exactly as it is: the page
    // it is on and its settings stay (it may have taken a few clicks to get there).
    processor.showEffectIfClosed (band, slot);
    updateToolbar();
}
void LfoPage::refresh()
{
    if (processor.isLearningParameter())
    {
        if (processor.pollParameterLearn() >= 0) rebuild();
        updateToolbar();
    }
    if (! processor.isValidBand (band) || lfo >= processor.getLfoCount (band))
    {
        if (! processor.isValidBand (band)) band = juce::jmin (band, processor.getBandCount() - 1);
        lfo = juce::jlimit (0, juce::jmax (0, processor.getLfoCount (band) - 1), lfo);
        host.band = band; host.lfo = lfo;
        shapes.setHost (&host);
    }
    if (signature() != builtSignature) rebuild();
    for (auto& row : routeRows) row->update();
    updateToolbar();
    updateSlopeButton();
    updateSpectrumButtons();
    // The wave changed elsewhere (0.21.0: an end of its range dragged on the BANDS tab): shown as it is now.
    if (auto now = host.getShape(); now != seenShape)
    {
        if (now.size() >= 2 && now != shapes.getEditor().getShape()) shapes.getEditor().reload();
        seenShape = std::move (now);
    }
}
std::vector<int> LfoPage::movedDividers() const
{
    // The dividers this LFO's band edges are: the low cut is the one below the band, the high cut the one above.
    std::vector<int> out;
    if (TriadProcessor::isExtraChain (band) || lfo >= processor.getLfoCount (band)) return out;
    const int edge = processor.getLfoInfo (band, lfo).edge;
    if (edge < 0) return out;
    if (edge != D::highEdge && band > 0) out.push_back (band - 1);
    if (edge != D::lowEdge && band < processor.getBandCount() - 1) out.push_back (band);
    return out;
}
void LfoPage::updateSlopeButton()
{
    const auto dividers = movedDividers();
    if (slopeButton.isVisible() != ! dividers.empty()) slopeButton.setVisible (! dividers.empty());
    if (dividers.empty()) return;
    std::set<int> orders;
    for (int j : dividers) orders.insert (processor.getCrossoverSlope (j));
    const auto text = orders.size() == 1 ? "Slope " + juce::String (triad::CrossoverFilter::dbPerOctave (*orders.begin())) + " dB" : juce::String ("Slopes differ");
    if (slopeButton.getButtonText() != text) slopeButton.setButtonText (text);
}
void LfoPage::showSlopeMenu()
{
    const auto dividers = movedDividers();
    if (dividers.empty()) return;
    juce::PopupMenu menu;
    menu.addSectionHeader ("HOW SOFT THE EDGES IT MOVES ARE");
    const auto cuts = processor.effectiveCrossovers();
    const int first = dividers.front();
    CrossoverDisplay::addSlopeItems (menu, processor.getCrossoverSlope (first), 0, first < (int) cuts.size() ? cuts[(size_t) first] : 0.0f,
                                     processor.getSampleRateForDisplay());
    juce::Component::SafePointer<LfoPage> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&slopeButton), [safe, dividers] (int choice)
    {
        if (safe == nullptr || choice <= 0) return;
        for (int j : dividers) safe->processor.setCrossoverSlope (j, choice);
        safe->updateSlopeButton();
        safe->getEditor().repaint();
    });
}
void LfoPage::showLfoMenu (int i)
{
    enum { onId = 1, copyId, pasteId, resetId, removeId, bandCopyId, bandPasteId, bandResetId };
    if (i < 0 || i >= processor.getLfoCount (band)) return;
    const auto info = processor.getLfoInfo (band, i);
    juce::PopupMenu menu;
    menu.addSectionHeader (info.name + juce::String::fromUTF8 ("  \xc2\xb7  ") + info.target);
    const bool routed = ! processor.getRoutesFrom (band, i).empty();
    menu.addItem (onId, routed ? juce::String ("On") : juce::String ("On (goes nowhere yet: + ROUTE TO...)"), routed, processor.isLfoOn (band, i));
    menu.addSeparator();
    menu.addItem (copyId, "Copy wave");
    menu.addItem (pasteId, "Paste wave", ShapeEditor::clipboard.size() >= 2 || juce::SystemClipboard::getTextFromClipboard().contains ("TriadLfoShape"));
    menu.addItem (resetId, "Reset wave");
    menu.addItem (removeId, "Remove LFO", ! info.bandLfo && info.slot < 0);
    if (! TriadProcessor::isExtraChain (band))
    {
        menu.addSeparator();
        menu.addSectionHeader ("BAND " + juce::String (band + 1));
        menu.addItem (bandCopyId, "Copy band state");
        menu.addItem (bandPasteId, TriadProcessor::hasCopiedBand() ? "Paste band state (" + TriadProcessor::copiedBandDescription() + ")"
                                                                   : juce::String ("Paste band state"), TriadProcessor::hasCopiedBand());
        menu.addItem (bandResetId, "Reset band state");
    }
    juce::Component::SafePointer<LfoPage> safe (this);
    const int b = band;
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [safe, b, i] (int choice)
    {
        if (safe == nullptr || choice == 0 || safe->band != b) return;
        auto& p = safe->processor;
        switch (choice)
        {
            case onId: p.setLfoOn (b, i, ! p.isLfoOn (b, i)); break;
            case copyId: safe->getEditor().copyShape(); break;
            case pasteId: safe->getEditor().pasteShape(); break;
            case resetId: p.resetLfoShape (b, i); safe->getEditor().reload(); break;
            case removeId: if (p.removeLfo (b, i)) safe->select (b, juce::jmax (0, i - 1)); break;
            case bandCopyId: p.copyBandState (b); break;
            case bandPasteId: p.pasteBandState (b); break;
            case bandResetId: p.resetBandState (b); break;
            default: break;
        }
        safe->refresh();
    });
}
void LfoPage::colourBandButtons()
{
    for (size_t i = 0; i < bandButtons.size() && i < bandButtonIndex.size(); ++i)
    {
        const int index = bandButtonIndex[i];
        bandButtons[i]->setColour (juce::TextButton::buttonColourId, index == band ? bandColour (index).withAlpha (0.85f) : slotRow);
        bandButtons[i]->setColour (juce::TextButton::textColourOffId, index == band ? inkColour : bandColour (index));
    }
}
void LfoPage::rebuild()
{
    builtSignature = signature();
    host.band = band; host.lfo = lfo;
    shapes.setHost (&host);
    bandButtons.clear();
    bandButtonIndex.clear();
    // PRE first, then the bands, then POST: each has its own LFOs, like a band.
    const int count = processor.getBandCount();
    for (int b = -1; b <= count; ++b)
    {
        const int index = b < 0 ? TriadProcessor::preBand : b == count ? TriadProcessor::postBand : b;
        auto button = std::make_unique<juce::TextButton> (TriadProcessor::isExtraChain (index) ? TriadProcessor::chainName (index)
                                                                                              : count > 8 ? "B" + juce::String (b + 1) : "BAND " + juce::String (b + 1));
        button->onClick = [this, index] { select (index, juce::jmax (0, processor.getBandLfo (index))); };
        addAndMakeVisible (*button);
        stitch::setHint (*button, "Its LFOs");
        bandButtons.push_back (std::move (button));
        bandButtonIndex.push_back (index);
    }
    colourBandButtons();
    tabs.clear();
    for (int i = 0; i < processor.getLfoCount (band); ++i)
    {
        const auto info = processor.getLfoInfo (band, i);
        const auto top = info.name + (info.bandLfo ? u8 (" \xc2\xb7 BAND") : info.slot >= 0 ? u8 (" \xc2\xb7 SLOT ") + juce::String (info.slot + 1)
                                      : info.edge >= 0 ? (processor.isEdgeLfoLocked (band, i) ? u8 (" \xc2\xb7 LOCKED RANGE") : u8 (" \xc2\xb7 BAND RANGE")) : juce::String());
        auto tab = std::make_unique<LfoTab> (top, info.target, info.active, bandColour (band));
        tab->setToggleState (i == lfo, juce::dontSendNotification);
        tab->onClick = [this, i] { select (band, i); };
        juce::Component::SafePointer<LfoPage> safe (this);
        const int b = band;
        tab->onLight = [safe, b, i]
        {
            if (safe == nullptr || safe->band != b) return;
            safe->processor.setLfoOn (b, i, ! safe->processor.isLfoOn (b, i));
            safe->refresh();
        };
        tab->onMenu = [safe, b, i]
        {
            if (safe == nullptr || safe->band != b || i >= safe->processor.getLfoCount (b)) return;
            safe->select (b, i);
            safe->showLfoMenu (i);
        };
        tabHolder.addAndMakeVisible (*tab);
        tabs.push_back (std::move (tab));
    }
    routeRows.clear();
    for (int r : processor.getRoutesFrom (band, lfo))
    {
        auto row = std::make_unique<RouteRow> (processor, band, r, false, bandColour (band));
        routeHolder.addAndMakeVisible (*row);
        routeRows.push_back (std::move (row));
    }
    const auto info = processor.getLfoInfo (band, lfo);
    removeLfoButton.setVisible (! info.bandLfo && info.slot < 0);
    updateSpectrumButtons();
    updateSlopeButton();
    edgeNow->show (band, lfo);
    resized();
    repaint();
}
void LfoPage::updateToolbar()
{
    const bool learning = processor.isLearningParameter();
    addRouteButton.setButtonText (learning ? "MOVE A KNOB..." : "+ ROUTE TO...");
    learnButton.setButtonText (learning ? "STOP" : "LEARN");
    if (const juce::String word = learning ? "Turn a knob" : "Route to"; addRouteButton.getProperties()["signWord"].toString() != word) { triad::signs::setSign (addRouteButton, triad::signs::Sign::routeTo, word); triad::signs::setSign (learnButton, triad::signs::Sign::learn, learning ? "Stop" : "Learn"); if (getWidth() > 0) resized(); }
    learnButton.setColour (juce::TextButton::buttonColourId, learning ? accent.withAlpha (0.35f) : addRouteButton.findColour (juce::TextButton::buttonColourId));
    learnButton.setColour (juce::TextButton::textColourOffId, accent);
    shapes.updateToolbar();
}
void LfoPage::showLearnMenu()
{
    if (processor.isLearningParameter()) { processor.cancelParameterLearn(); updateToolbar(); return; }
    std::vector<int> loaded;
    for (int s = 0; s < processor.getSlotCount (band); ++s)
        if (processor.getSlotInfo (band, s).loaded) loaded.push_back (s);
    if (loaded.empty())
    {
        processor.setStatus (TriadProcessor::isExtraChain (band) ? "LEARN: " + TriadProcessor::chainName (band) + " has no effect loaded"
                                                                 : juce::String ("LEARN: this band has no effect loaded"));
        return;
    }
    if (loaded.size() == 1) { startLearn (loaded.front()); return; }
    juce::PopupMenu menu;
    menu.addSectionHeader ("OPEN ITS WINDOW, THEN MOVE A KNOB");
    for (int s : loaded)
        addItemWithRight (menu, s + 1, juce::String (s + 1) + u8 (" \xc2\xb7 ") + processor.getSlotInfo (band, s).name,
                          processor.isEffectWindowOpen (band, s) ? "open" : "");
    juce::Component::SafePointer<LfoPage> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&learnButton), [safe] (int choice)
    {
        if (safe != nullptr && choice > 0) safe->startLearn (choice - 1);
    });
}
void LfoPage::resized()
{
    if (drawers())
    {
        // The mock-up: TRIGGER and ROUTING in a drawer from an icon at the top right; BAND NOW large beside it; the grid
        // the whole width; the presets 7 across with GENERATE in its own drawer.
        auto r = getLocalBounds();
        // 0.25.0 (Thomas): the small picture of the bands as tall as the words beside it, so the grid starts right under them.
        auto top = r.removeFromTop (44);
        routingDrawer.getButton().setBounds (top.getRight() - 62, top.getY() + 5, 62, 34);
        auto nowArea = top.withTrimmedRight (72).removeFromRight (juce::jlimit (300, 420, getWidth() * 2 / 5));
        edgeNow->setBounds (nowArea.reduced (0, 1));
        edgeNow->setVisible (true);
        for (auto& b : bandButtons) b->setVisible (false);
        tabView.setVisible (false);
        hintArea = {};
        // The band and the LFO, words with a chevron; + to add an LFO.
        const auto info = processor.getLfoInfo (band, lfo);
        bandChooser.name = TriadProcessor::isExtraChain (band) ? TriadProcessor::chainName (band).substring (0, 1) + TriadProcessor::chainName (band).substring (1).toLowerCase()
                                                               : "Band " + juce::String (band + 1);
        bandChooser.colour = TriadProcessor::isExtraChain (band) ? accent : bandColour (band);
        lfoChooser.name = info.name;
        { const int b = band, l = lfo; lfoChooser.moved = [this, b, l] { return whatItMoves (processor, b, l); }; lfoChooser.detail = lfoChooser.moved().words; }
        lfoChooser.colour = bandChooser.colour;
        lfoChooser.light = info.active;
        lfoChooser.showLight = true;
        auto row = top.withTrimmedLeft (4).removeFromTop (44);
        bandChooser.setBounds (row.removeFromLeft (130));
        row.removeFromLeft (18);
        lfoChooser.setBounds (row.removeFromLeft (juce::jlimit (240, 330, nowArea.getX() - row.getX() - 60)));
        row.removeFromLeft (6);
        addLfoButton.setBounds (row.removeFromLeft (34).withSizeKeepingCentre (28, 28));
        bandChooser.repaint(); lfoChooser.follow();
        r.removeFromTop (2);
        generatorArea = r.removeFromBottom (176);
        shapes.getBrowser().setBounds (generatorArea);
        shapes.setBrowserColumns (7, 52);
        drawer.getButton().setBounds (generatorArea.getRight() - 12 - 48, generatorArea.getY() + 1, 48, 40);
        // GENERATE needs its own height: open, it reaches up over the toolbar's end.
        drawer.setOpenArea (juce::Rectangle<int> (generatorArea.getRight() - 300, generatorArea.getBottom() - GeneratorPanel::preferredHeight - 12, 300, GeneratorPanel::preferredHeight + 12));
        shapes.setGridInsetRight (0);
        shapes.setBounds (r);
        // The drawer over the grid's right end, down to the toolbar.
        const auto gridArea = r.withTrimmedBottom (ShapePanel::browserToolbarHeight + ShapePanel::browserToolbarGap);
        routingDrawer.setOpenArea (gridArea.withLeft (gridArea.getRight() - 290));
        // Inside it: Trigger on top, as high as its choices need, then Routing, and at the foot what adds a route.
        const int w = 290 - 8 - 22 - 8, tall = gridArea.getHeight() - 16; trigger->setBounds (0, 2, w, trigger->neededHeight()); trigger->refresh();
        routingArea = {}; routingTop = trigger->getBottom() + 4;
        auto panel = juce::Rectangle<int> (0, routingTop + 24, w, tall - routingTop - 24);
        auto buttons = panel.removeFromBottom (triad::signs::signHeight + 2).translated (0, 4);
        addRouteButton.setBounds (buttons.removeFromLeft (triad::signs::signWidth (addRouteButton) + 16)); buttons.removeFromLeft (8);
        learnButton.setBounds (buttons.removeFromLeft (triad::signs::signWidth (learnButton) + 16));
        panel.removeFromBottom (2);
        routeView.setBounds (panel);
        const int cardHeight = 50, cardGap = 5; const bool scrolls = (int) routeRows.size() * (cardHeight + cardGap) - cardGap > panel.getHeight();
        int y = 0;
        for (auto& row : routeRows) { row->setBounds (0, y, panel.getWidth() - (scrolls ? 7 : 0), cardHeight); y += cardHeight + cardGap; }
        routeHolder.setSize (panel.getWidth() - (scrolls ? 7 : 0), juce::jmax (y - cardGap, 1));
        removeLfoButton.setButtonText ("Remove LFO");
        removeLfoButton.setBounds (w - 90, routingTop - 1, 90, 22);
        // On the bar (Thomas's drawing, 27 December): the spectrum's two signs exactly in its middle, always there; the slope, for an LFO on the band's edges, between them and Save.
        const int by = shapes.getBottom() - ShapePanel::browserToolbarHeight + 8, one = triad::signs::signWidth (spectrumButton), full = triad::signs::signWidth (fullSpectrumButton), between = 12, start = shapes.getX() + (shapes.getWidth() - one - between - full) / 2;
        spectrumButton.setBounds (start, by, one, triad::signs::barHeight); fullSpectrumButton.setBounds (start + one + between, by, full, triad::signs::barHeight);
        if (slopeButton.isVisible()) { const int w = juce::roundToInt (juce::GlyphArrangement::getStringWidth (stitch::body (13.0f, true), slopeButton.getButtonText())) + 6, save = shapes.getX() + shapes.getSaveButton().getRight(); slopeButton.setBounds (juce::Rectangle<int> (juce::jmin (w, start - save - 4), 30).withCentre ({ (save + start) / 2, by + 8 })); }
        for (auto* b : { &spectrumButton, &fullSpectrumButton }) { triad::signs::setSignBand (*b, TriadProcessor::isExtraChain (band) ? -1 : band); b->setColour (juce::TextButton::buttonOnColourId, bandChooser.colour); }
        drawer.toFront (false); drawer.getButton().toFront (false);
        routingDrawer.toFront (false);
        return;
    }
    // 0.16.1, Thomas's layout (as Triad Time's): the bands and the tips, the LFOs and TRIGGER, the grid with ROUTING
    // beside it, one toolbar, then the shapes browser and GENERATE.
    // 0.22.0 (Thomas): ROUTING and TRIGGER a third thinner, the grid wider, and BAND NOW at the top for every LFO, left of
    // TRIGGER, as tall as the band and LFO rows.
    auto r = getLocalBounds();
    auto bandRow = r.removeFromTop (32);
    r.removeFromTop (6);
    auto tabRow = r.removeFromTop (44);
    // TRIGGER small at the top of the right column (Thomas: "that tab can just be that small"), ROUTING under it, up to
    // there; BAND NOW beside them, as tall as the band and LFO rows.
    const int topY = bandRow.getY() + 2, bottomY = tabRow.getBottom() - 3;
    trigger->setBounds (tabRow.getRight() - routingWidth, topY, routingWidth, 36);
    tabRow.removeFromRight (routingWidth + 10);
    const auto nowArea = juce::Rectangle<int> (tabRow.getRight() - nowWidth(), topY, nowWidth(), bottomY - topY);
    edgeNow->setBounds (nowArea);
    edgeNow->setVisible (true);
    tabRow.setRight (nowArea.getX() - 10);
    bandRow.setRight (nowArea.getX() - 12);
    for (auto& b : bandButtons) { b->setBounds (bandRow.removeFromLeft (chipWidth()).withTrimmedRight (4)); }
    hintArea = bandRow.withTrimmedLeft (12);
    tabView.setBounds (tabRow.withTrimmedRight (40));
    // Sound Stitch's look: the cards are words (no boxes), so they need less room.
    const int tabWidth = triad::stitch::enabled() ? 112 : 156, tabStep = tabWidth + 4;
    addLfoButton.setBounds (juce::Rectangle<int> (tabRow.getX() + juce::jmin (tabRow.getWidth() - 34, (int) tabs.size() * tabStep), tabRow.getY(), 30, tabRow.getHeight())
                                .withSizeKeepingCentre (28, 28));
    int x = 0;
    for (auto& t : tabs) { t->setBounds (x, 0, tabWidth, 38); x += tabStep; }
    tabHolder.setSize (juce::jmax (x, tabView.getWidth()), 38);
    // The chosen card in view.
    for (auto& t : tabs)
        if (t->getToggleState() && (t->getRight() > tabView.getViewPositionX() + tabView.getWidth() || t->getX() < tabView.getViewPositionX()))
            tabView.setViewPosition (juce::jmax (0, t->getRight() - tabView.getWidth()), 0);
    r.removeFromTop (8);
    generatorArea = r.removeFromBottom (juce::jmax (216, GeneratorPanel::preferredHeight));
    r.removeFromBottom (12);
    if (GenerateDrawer::enabled)
    {
        auto bottom = generatorArea;
        shapes.getBrowser().setBounds (bottom);
        shapes.setBrowserColumns (7, 52);
        drawer.getButton().setBounds (bottom.getRight() - 14 - 40, bottom.getY() + 12, 40, 34);
        drawer.setOpenArea (bottom.removeFromRight (300));
        drawer.toFront (false);
        drawer.getButton().toFront (false);
    }
    else
    {
        generator.setBounds (generatorArea.removeFromRight (270));
        generatorArea.removeFromRight (12);
        shapes.getBrowser().setBounds (generatorArea);
    }
    shapes.setGridInsetRight (routingWidth);
    shapes.setBounds (r);
    // ROUTING from just under TRIGGER (0.22.0, Thomas's option A), down to the toolbar.
    routingArea = juce::Rectangle<int> (r.getRight() - routingWidth, r.getY(), routingWidth, r.getHeight() - ShapePanel::browserToolbarHeight - 8)
                      .withTop (trigger->getBottom() + 8);
    // The header (ROUTING, where from), the cards, then + ROUTE TO and LEARN side by side (0.17.0: room for two cards
    // or more in the default window).
    auto panel = routingArea.reduced (10, 0).withTrimmedTop (48).withTrimmedBottom (10);
    // + ROUTE TO and LEARN, one above the other (side by side when there is room).
    const bool narrow = routingArea.getWidth() < 200;
    auto buttons = panel.removeFromBottom (narrow ? 62 : 28);
    if (narrow)
    {
        learnButton.setBounds (buttons.removeFromBottom (28));
        buttons.removeFromBottom (6);
        addRouteButton.setBounds (buttons);
    }
    else
    {
        learnButton.setBounds (buttons.removeFromRight (juce::jmax (70, buttons.getWidth() * 2 / 5)));
        buttons.removeFromRight (6);
        addRouteButton.setBounds (buttons);
    }
    panel.removeFromBottom (8);
    const int cardHeight = narrow ? 74 : 52, cardGap = 5;   // narrow: the amount across, LOCK and INV under it
    routeView.setBounds (panel);
    const int width = panel.getWidth() - ((int) routeRows.size() * (cardHeight + cardGap) - cardGap > panel.getHeight() ? 7 : 0);
    int y = 0;
    for (auto& row : routeRows) { row->setBounds (0, y, width, cardHeight); y += cardHeight + cardGap; }
    routeHolder.setSize (width, juce::jmax (y, 1));
    removeLfoButton.setButtonText (narrow ? "REMOVE" : "REMOVE LFO");
    removeLfoButton.setBounds (juce::Rectangle<int> (routingArea.getRight() - (narrow ? 72 : 96), routingArea.getY() + 10, narrow ? 62 : 86, 22));
    // Over the grid's top right corner: SLOPE (band-edge LFOs), SPECTRUM and FULL SPECTRUM.
    {
        const auto grid = shapes.getBounds().withWidth (shapes.getWidth() - routingWidth - 8);
        fullSpectrumButton.setBounds (grid.getRight() - 132, grid.getY() + 3, 120, 18);
        spectrumButton.setBounds (fullSpectrumButton.getX() - 84, grid.getY() + 3, 76, 18);
        slopeButton.setBounds (spectrumButton.getX() - 104, grid.getY() + 3, 96, 18);
        if (triad::stitch::enabled())
        {
            // Sound Stitch's look: words, in the toolbar's empty middle (over the grid they ran into the bar numbers).
            const int y = shapes.getBottom() - ShapePanel::browserToolbarHeight + (ShapePanel::browserToolbarHeight - 26) / 2;
            auto widthOf = [] (juce::Button& b) { return juce::roundToInt (juce::GlyphArrangement::getStringWidth (stitch::body (13.0f, true), b.getButtonText())) + 6; };
            int x = shapes.getX() + 402;
            if (slopeButton.isVisible()) { slopeButton.setBounds (x, y, widthOf (slopeButton), 26); x = slopeButton.getRight() + 8; }
            spectrumButton.setBounds (x, y, widthOf (spectrumButton), 26);
            fullSpectrumButton.setBounds (spectrumButton.getRight() + 8, y, widthOf (fullSpectrumButton), 26);
        }
    }
}
void LfoPage::paintRouting (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (triad::stitch::quiet (0.85f)); g.setFont (stitch::light (16.0f)); g.drawText ("Routing", area.getX(), routingTop, 120, 20, juce::Justification::centredLeft, false);
    if (routeRows.empty()) { g.setColour (triad::stitch::quiet (0.45f)); g.setFont (stitch::body (11.5f)); g.drawText ("Not routed yet", routeView.getBounds().removeFromTop (24), juce::Justification::centredLeft, false); }
}
void LfoPage::paint (juce::Graphics& g)
{
    if (drawers()) return;   // (the mock-up: ROUTING is drawn in its drawer)
    g.setColour (panel);
    g.fillRoundedRectangle (routingArea.toFloat(), 12.0f);
    const auto info = processor.getLfoInfo (band, lfo);
    auto header = routingArea.reduced (14, 10);
    if (triad::stitch::enabled())
    {
        // Sound Stitch's look: "Routing" and where from as quiet words; no tips (the tooltips have them).
        g.setColour (triad::stitch::quiet (0.85f));
        g.setFont (stitch::light (16.0f));
        g.drawText ("Routing", header.removeFromTop (20), juce::Justification::centredLeft, false);
        g.setColour (triad::stitch::quiet (0.45f));
        g.setFont (stitch::body (11.5f));
        g.drawText ((TriadProcessor::isExtraChain (band) ? TriadProcessor::chainName (band) : "Band " + juce::String (band + 1)) + u8 (" \xc2\xb7 ") + info.name + u8 (" \xe2\x86\x92"),
                    header.removeFromTop (18), juce::Justification::centredLeft, false);
        if (routeRows.empty())
        {
            g.setFont (stitch::body (11.5f));
            g.drawFittedText ("Not routed yet", routeView.getBounds().reduced (4, 0).removeFromTop (30), juce::Justification::topLeft, 2);
        }
        return;
    }
    g.setColour (accent);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold).withKerningFactor (0.05f));
    g.drawText ("ROUTING", header.removeFromTop (16), juce::Justification::centredLeft);
    g.setColour (dimTextColour);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText ((TriadProcessor::isExtraChain (band) ? TriadProcessor::chainName (band) : "Band " + juce::String (band + 1)) + u8 (" \xc2\xb7 ") + info.name + u8 (" \xe2\x86\x92"),
                header.removeFromTop (18), juce::Justification::centredLeft);
    if (routeRows.empty())
    {
        g.setFont (juce::FontOptions (11.0f));
        g.drawFittedText ("Not routed yet: + ROUTE TO picks a knob, LEARN links the next one you move in an effect.",
                          routeView.getBounds().reduced (4, 0).removeFromTop (60), juce::Justification::topLeft, 4);
    }
    // How to edit, top right (two lines, as Triad Time's).
    // With many bands the room left is narrow: shorter tips, or none (the status line explains each part too).
    g.setColour (dimTextColour);
    const juce::Font tipFont (juce::FontOptions (10.5f));
    g.setFont (tipFont);
    auto tips = hintArea;
    const auto fits = [&] (const juce::String& a, const juce::String& b)
    {
        return juce::GlyphArrangement::getStringWidth (tipFont, a) <= (float) tips.getWidth() && juce::GlyphArrangement::getStringWidth (tipFont, b) <= (float) tips.getWidth();
    };
    juce::String first = u8 ("Double-click: add point \xc2\xb7 Drag: move \xc2\xb7 Double-click a point: delete"),
                 second = u8 ("Drag the small dot: curve \xc2\xb7 Drag across points: select \xc2\xb7 Right-click: more");
    if (! fits (first, second))
    {
        first = u8 ("Double-click: add / delete \xc2\xb7 Drag: move");
        second = u8 ("Drag across: select \xc2\xb7 Right-click: more");
    }
    if (fits (first, second))
    {
        g.drawText (first, tips.removeFromTop (tips.getHeight() / 2), juce::Justification::bottomRight);
        g.drawText (second, tips, juce::Justification::topRight);
    }
}

// ---- What an LFO moves (0.26.0) -----------------------------------------------------------------------------------------
LfoPage::Moved LfoPage::whatItMoves (const TriadProcessor& p, int band, int lfo)
{
    Moved m; juce::StringArray names; bool any = false;
    for (int r : p.getRoutesFrom (band, lfo)) { const auto route = p.getRouteInfo (band, r); any = true; if (route.muted) continue; ++m.on; names.addIfNotAlreadyThere (route.destinationName); }
    const auto info = p.getLfoInfo (band, lfo);
    m.words = names.isEmpty() ? (any ? info.target : juce::String ("Nothing yet")) : names.joinIntoString (", ");
    if (const float at = p.getLfoPhaseNow (band, lfo); at >= 0.0f) for (int i = 0; i < 3; ++i) m.value[i] = triad::mod::evaluate (info.shape, at - 0.07f * (float) i - std::floor (at - 0.07f * (float) i));
    return m;
}
float LfoPage::drawMoved (juce::Graphics& g, juce::Point<float> left, float size, const Moved& m, juce::Colour colour)
{
    const float z = size / 20.0f; float x = left.x + 6.0f * z;
    for (int i = 0; i < 3; ++i)
    {
        const bool on = i < m.on; const float v = juce::jlimit (0.0f, 1.0f, m.value[i]), r = (on ? 2.6f + 2.0f * v : 2.4f) * z;
        g.setColour (on ? colour.withMultipliedAlpha (0.55f + 0.45f * v) : triad::stitch::quiet (0.2f)); g.fillEllipse (juce::Rectangle<float> (2.0f * r, 2.0f * r).withCentre ({ x, left.y })); x += 13.0f * z;
    }
    return x + 4.0f * z - 6.0f * z;
}
namespace
{
// Names one chooses between: thin letters, the chosen one grown (46 to 32).
juce::Font nameOf (bool chosen) { return stitch::light (chosen ? 17.0f * triad::stitch::GrowList::ratio : 17.0f); }
struct RowLight { explicit RowLight (juce::Component& c) : words (c, 1) {} void follow (bool over) { if (over != lit) { lit = over; words.over (over ? 0 : -1); } } stitch::LitWords words; bool lit = false; };   // a menu's row lights up while it is the one under the mouse
// One LFO in the menu: its name, the dots, what it moves.
class LfoRow final : public juce::PopupMenu::CustomComponent, private juce::Timer
{
public:
    LfoRow (TriadProcessor& pr, int b, int l, bool c) : p (pr), band (b), lfo (l), chosen (c) { if (LfoPage::whatItMoves (p, band, lfo).on > 0) startTimerHz (30); }
    ~LfoRow() override { stopTimer(); }
    void getIdealSize (int& w, int& h) override { h = 38; w = 170 + juce::jmin (260, juce::roundToInt (juce::GlyphArrangement::getStringWidth (stitch::body (13.0f, true), LfoPage::whatItMoves (p, band, lfo).words))); }
    void paint (juce::Graphics& g) override
    {
        const auto m = LfoPage::whatItMoves (p, band, lfo); const auto colour = TriadProcessor::isExtraChain (band) ? accent : bandColour (band); const bool over = isItemHighlighted(); const auto r = getLocalBounds().toFloat().withTrimmedLeft (18.0f).withTrimmedRight (16.0f);
        light.follow (over); light.words.draw (g, 0, r.withWidth (72.0f), p.getLfoInfo (band, lfo).name, nameOf (chosen), juce::Justification::centredLeft, chosen ? colour : triad::stitch::quiet (m.on > 0 || over ? 0.92f : 0.45f), colour, 1);
        const float x = LfoPage::drawMoved (g, { r.getX() + 80.0f, r.getCentreY() + 0.5f }, 15.5f, m, colour);
        g.setFont (stitch::body (13.0f, true)); g.setColour (triad::stitch::quiet (over ? 0.85f : m.on > 0 ? 0.62f : 0.32f)); g.drawText (m.words, r.withLeft (x + 6.0f), juce::Justification::centredLeft, true);
    }
private:
    void timerCallback() override { repaint (94, 0, 40, getHeight()); }
    TriadProcessor& p; int band, lfo; bool chosen; RowLight light { *this };
};
// A band in the menu: its name in thin letters, the chosen one grown, in its colour.
class BandRow final : public juce::PopupMenu::CustomComponent
{
public:
    BandRow (juce::String n, juce::Colour c, bool on) : name (std::move (n)), colour (c), chosen (on) {}
    void getIdealSize (int& w, int& h) override { h = chosen ? 40 : 34; w = 128; }
    void paint (juce::Graphics& g) override { const bool over = isItemHighlighted(); light.follow (over); light.words.draw (g, 0, getLocalBounds().toFloat().withTrimmedLeft (18.0f), name, nameOf (chosen), juce::Justification::centredLeft, chosen ? colour : triad::stitch::quiet (over ? 0.95f : 0.75f), colour, 1); }
private:
    juce::String name; juce::Colour colour; bool chosen; RowLight light { *this };
};
}
// ---- (mock-up) the band and LFO drop-downs ------------------------------------------------------------------------------
void LfoPage::Chooser::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat();
    if (showLight)
    {
        const auto dot = r.removeFromLeft (22.0f).withSizeKeepingCentre (9.0f, 9.0f);
        g.setColour (light ? colour : triad::stitch::quiet (0.3f));
        g.fillEllipse (dot);
        r.removeFromLeft (6.0f);
    }
    const auto nameFont = stitch::light (23.0f), detailFont = stitch::body (13.0f);
    const float nameWidth = juce::GlyphArrangement::getStringWidth (nameFont, name);
    juce::ignoreUnused (down); triad::stitch::drawLitName (g, triad::stitch::lightOf (*this), r.removeFromLeft (nameWidth + 2.0f), name, nameFont, colour, colour.brighter (0.6f)); r.removeFromLeft (4.0f);
    if (detail.isNotEmpty())
    {
        const auto what = moved ? moved() : Moved();
        if (moved) { const float from = r.getX() + 12.0f, to = drawMoved (g, { from, r.getCentreY() + 1.0f }, 20.0f, what, colour); dots = { from - 6.0f, r.getY(), to - from + 6.0f, r.getHeight() }; r.setLeft (to + 6.0f); }
        const float w = juce::jmin (juce::GlyphArrangement::getStringWidth (detailFont, detail) + 3.0f, r.getWidth() - 24.0f);
        g.setColour (triad::stitch::quiet (over ? 0.8f : what.on > 0 ? 0.62f : 0.38f));
        g.setFont (detailFont);
        g.drawText (detail, r.removeFromLeft (w), juce::Justification::centredLeft, true);
    }
    const float cx = r.getX() + 10.0f, cy = r.getCentreY() + 1.0f;
    juce::Path chevron;
    chevron.startNewSubPath (cx - 4.0f, cy - 2.0f); chevron.lineTo (cx, cy + 2.0f); chevron.lineTo (cx + 4.0f, cy - 2.0f);
    g.setColour (triad::stitch::quiet (over ? 0.9f : 0.5f));
    g.strokePath (chevron, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void LfoPage::showBandChooserMenu()
{
    juce::PopupMenu menu;
    const int count = processor.getBandCount();
    std::vector<int> indices;
    for (int b = -1; b <= count; ++b)
    {
        const int index = b < 0 ? TriadProcessor::preBand : b == count ? TriadProcessor::postBand : b;
        const auto name = TriadProcessor::isExtraChain (index) ? TriadProcessor::chainName (index).substring (0, 1) + TriadProcessor::chainName (index).substring (1).toLowerCase()
                                                               : "Band " + juce::String (b + 1);
        menu.addCustomItem ((int) indices.size() + 1, std::make_unique<BandRow> (name, TriadProcessor::isExtraChain (index) ? stitch::accent() : bandColour (index), index == band), nullptr, name);
        indices.push_back (index);
    }
    juce::Component::SafePointer<LfoPage> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&bandChooser), [safe, indices] (int choice)
    {
        if (safe == nullptr || choice < 1 || choice > (int) indices.size()) return;
        const int index = indices[(size_t) choice - 1];
        safe->select (index, juce::jmax (0, safe->processor.getBandLfo (index)));
        safe->resized();
    });
}
void LfoPage::showLfoChooserMenu()
{
    juce::PopupMenu menu;
    for (int i = 0; i < processor.getLfoCount (band); ++i)
    {
        menu.addCustomItem (i + 1, std::make_unique<LfoRow> (processor, band, i, i == lfo), nullptr, processor.getLfoInfo (band, i).name);
    }
    menu.addSeparator();
    menu.addItem (1000, "Add an LFO");
    juce::Component::SafePointer<LfoPage> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&lfoChooser), [safe] (int choice)
    {
        if (safe == nullptr || choice < 1) return;
        if (choice == 1000) { if (safe->addLfoButton.onClick) safe->addLfoButton.onClick(); return; }
        safe->select (safe->band, choice - 1);
        safe->resized();
    });
}
