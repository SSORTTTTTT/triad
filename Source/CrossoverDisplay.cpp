#include "CrossoverDisplay.h"
#include "InkMenu.h"
#include "Stitch/WasClick.h"
#include "Stitch/StitchWidgets.h"
#include <optional>
#include "Look.h"

using namespace triad::ui;

CrossoverDisplay::CrossoverDisplay (std::unique_ptr<CrossoverHost> owned) : CrossoverDisplay (*owned)
{
    ownedHost = std::move (owned);
}
CrossoverDisplay::CrossoverDisplay (CrossoverHost& h) : host (h)
{
    setComponentID ("frequencyDisplay");
    setTitle ("Band crossover display");
    stitch::setHint (addButton, "Another band");
    addButton.onClick = [this] { host.addBand(); refresh(); };
    addAndMakeVisible (addButton);
    preButton.setClickingTogglesState (false);
    stitch::setHint (preButton, "Effects before the split");
    preButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffd9dcd6));
    preButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff111312));
    preButton.onClick = [this] { if (onTogglePre) onTogglePre(); };
    addChildComponent (preButton);
    preButton.setVisible (host.hasChains());
    stitch::setHint (postButton, "Effects after the bands");
    postButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffc3cde0));
    postButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff111312));
    postButton.onClick = [this] { if (onTogglePost) onTogglePost(); };
    addChildComponent (postButton);
    postButton.setVisible (host.hasChains());
    liveButton.setClickingTogglesState (true);
    stitch::setHint (liveButton, "No delay, for recording");
    liveButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffc0392b));
    liveButton.onClick = [this] { host.setLiveMode (liveButton.getToggleState()); };
    addChildComponent (liveButton);
    liveButton.setVisible (host.hasLiveMode());
    meterTip.setInterceptsMouseClicks (true, false);
    addAndMakeVisible (meterTip);
    samples.resize ((size_t) fftSize);
    window.resize ((size_t) fftSize);
    bins.resize ((size_t) fftSize);
    levels.assign ((size_t) fftSize / 2 + 1, -200.0f);
    windowSum = 0.0f;
    for (int i = 0; i < fftSize; ++i)
    {
        window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) (fftSize - 1));
        windowSum += window[(size_t) i];
    }
    host.getSpectrum().active.store (true);
    refresh();
}
CrossoverDisplay::~CrossoverDisplay()
{
    host.getSpectrum().active.store (false);
    endCrossoverGesture();
    endSlopeGesture();
}
juce::Component* CrossoverDisplay::getHandle (int index) const
{
    return index >= 0 && index < (int) handles.size() ? handles[(size_t) index].get() : nullptr;
}
juce::Rectangle<float> CrossoverDisplay::plotBounds() const
{
    // Design: a lane under the spectrum for how far LFOs move the dividers (laneHeight), then the frequencies.
    // (Mock-up) the picture the whole width and from the top: the words inside it, the meters under it.
    const bool wide = splitterLook();
    // (0.25.0, Thomas: "extend the waveform window" down to the row of words; the frequencies are inside it.)
    if (wide) return { 20.0f, 12.0f, juce::jmax (1.0f, (float) getWidth() - 40.0f), juce::jmax (1.0f, (float) getHeight() - 56.0f - laneHeight()) };
    return { 20.0f, 38.0f, juce::jmax (1.0f, (float) getWidth() - 40.0f - meterWidth), juce::jmax (1.0f, (float) getHeight() - 70.0f - laneHeight()) };
}
float CrossoverDisplay::xForFrequency (float frequency) const
{
    const auto plot = plotBounds();
    const auto maximum = host.nyquistFrequency();
    return plot.getX() + plot.getWidth() * std::log (juce::jlimit (20.0f, maximum, frequency) / 20.0f) / std::log (maximum / 20.0f);
}
float CrossoverDisplay::frequencyForX (float x) const
{
    const auto plot = plotBounds();
    const auto fraction = juce::jlimit (0.0f, 1.0f, (x - plot.getX()) / plot.getWidth());
    return 20.0f * std::pow (host.nyquistFrequency() / 20.0f, fraction);
}
float CrossoverDisplay::constrainValue (int index, float f) const
{
    const auto current = host.effectiveCrossovers();
    if (index < 0 || index >= (int) current.size()) return f;
    const auto ceiling = juce::jmin (20000.0f, host.nyquistFrequency() * 0.9f);
    const auto lower = index == 0 ? 20.0f : current[(size_t) index - 1] * triad::minCrossoverRatio;
    const auto upper = index == (int) current.size() - 1 ? ceiling : current[(size_t) index + 1] / triad::minCrossoverRatio;
    return juce::jlimit (juce::jmin (lower, upper), upper, f);
}
void CrossoverDisplay::beginCrossoverGesture (int index)
{
    if (index < 0 || index >= (int) handles.size()) return;
    endCrossoverGesture();
    activeHandle = index;
    if (auto* p = host.crossoverParameter (index)) p->beginChangeGesture();
    repaint();
}
void CrossoverDisplay::dragCrossoverTo (float x)
{
    if (activeHandle < 0) return;
    if (auto* parameter = host.crossoverParameter (activeHandle))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (constrainValue (activeHandle, frequencyForX (x))));
    refresh();
}
void CrossoverDisplay::endCrossoverGesture()
{
    if (activeHandle < 0) return;
    const auto ended = activeHandle;
    activeHandle = -1;
    if (auto* p = host.crossoverParameter (ended)) p->endChangeGesture();
    repaint();
}
void CrossoverDisplay::setCrossoverValue (int index, float frequency)
{
    if (index < 0 || index >= host.getBandCount() - 1) return;
    beginCrossoverGesture (index);
    if (auto* parameter = host.crossoverParameter (index))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (constrainValue (index, frequency)));
    refresh();
    endCrossoverGesture();
}
// ---- Slopes ---------------------------------------------------------------------------------
// The slope dot moves on its divider between the soft end (top, 6 dB/oct) and the hardest end (96 dB/oct).
float CrossoverDisplay::slopeY (int order) const
{
    const auto plot = plotBounds();
    const float top = plot.getY() + 36.0f, bottom = plot.getY() + plot.getHeight() * 0.56f;
    return top + (bottom - top) * (float) (order - triad::CrossoverFilter::minOrder)
                                 / (float) (triad::CrossoverFilter::maxOrder - triad::CrossoverFilter::minOrder);
}
int CrossoverDisplay::slopeForY (float y) const
{
    const float top = slopeY (triad::CrossoverFilter::minOrder), bottom = slopeY (triad::CrossoverFilter::maxOrder);
    const auto steps = triad::CrossoverFilter::maxOrder - triad::CrossoverFilter::minOrder;
    return triad::CrossoverFilter::minOrder + juce::jlimit (0, steps, juce::roundToInt ((y - top) / juce::jmax (1.0f, bottom - top) * (float) steps));
}
void CrossoverDisplay::beginSlopeGesture (int index)
{
    endSlopeGesture();
    if (index < 0 || index >= (int) handles.size()) return;
    activeSlope = index;
    if (auto* p = host.slopeParameter (index)) p->beginChangeGesture();
    repaint();
}
void CrossoverDisplay::dragSlopeTo (int order)
{
    if (activeSlope < 0) return;
    order = juce::jlimit (triad::CrossoverFilter::minOrder, triad::CrossoverFilter::maxOrder, order);
    if (auto* p = host.slopeParameter (activeSlope))
        if (order != host.getCrossoverSlope (activeSlope))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) order));
    repaint();
}
void CrossoverDisplay::endSlopeGesture()
{
    if (activeSlope < 0) return;
    if (auto* p = host.slopeParameter (activeSlope)) p->endChangeGesture();
    activeSlope = -1;
    repaint();
}
void CrossoverDisplay::setSlope (int index, int order)
{
    beginSlopeGesture (index);
    dragSlopeTo (order);
    endSlopeGesture();
}
void CrossoverDisplay::showSlopeMenu (int index)
{
    if (index < 0 || index >= (int) cuts.size()) return;
    triad::ink::Sheet s; s.title = "Divider " + juce::String (index + 1); s.side = formatHz (cuts[(size_t) index]); s.parts = slopeParts (host.getCrossoverSlope (index), 0, cuts[(size_t) index], host.getSampleRateForDisplay()); s.parts.push_back (everyDivider());
    juce::Component::SafePointer<CrossoverDisplay> safe (this);
    triad::ink::show (std::move (s), *this, [safe, index] (int choice)
    {
        if (safe == nullptr || choice <= 0) return;
        if (choice > allDividersBase) { safe->host.setAllCrossoverSlopes (choice - allDividersBase); safe->refresh(); }
        else safe->setSlope (index, choice);
    }, true);
}
// Every slope: 6 to 48 dB/oct, then the steeper, near-brickwall cuts up to 96. Beside each: how much later the sound right at this divider comes
// out (the phase of the bands added back; it matters for the timing of a voice when the divider sits in its lower notes).
std::vector<triad::ink::Part> CrossoverDisplay::slopeParts (int current, int idBase, float hz, double sampleRate)
{
    using namespace triad::ink; Part soft { Part::list, "Softer", {}, 0 }, hard { Part::list, "Nearly a wall", {}, 1 };
    for (int order = triad::CrossoverFilter::minOrder; order <= triad::CrossoverFilter::maxOrder; ++order)
    {
        Entry e; e.id = idBase + order; e.word = juce::String (triad::CrossoverFilter::dbPerOctave (order)) + " dB"; e.lit = order == current; if (hz > 0.0f) e.note = formatMs (triad::crossoverGroupDelayMs (order, hz, sampleRate)) + " later";
        (order <= triad::CrossoverFilter::steepestClassic ? soft : hard).entries.push_back (std::move (e));
    }
    return { std::move (soft), std::move (hard) };
}
// Hard, Default or Soft, for every divider at once (582); lit: the one they all have.
triad::ink::Part CrossoverDisplay::everyDivider() const
{
    using namespace triad::ink; using F = triad::CrossoverFilter; Part p { Part::across, "How steep, every divider", {}, 2, 3 }; const int count = host.getBandCount() - 1;
    for (const auto& [word, order] : { std::pair<const char*, int> { "Hard", F::maxOrder }, { "Default", F::defaultOrder }, { "Soft", F::minOrder } }) { Entry e; e.id = allDividersBase + order; e.word = word; e.sign = juce::String (word).toLowerCase(); e.note = juce::String (F::dbPerOctave (order)) + " dB"; e.lit = count > 0; for (int i = 0; i < count; ++i) e.lit = e.lit && host.getCrossoverSlope (i) == order; p.entries.push_back (std::move (e)); }
    return p;
}
void CrossoverDisplay::applyStitchLook()
{
    for (auto* b : { &addButton, &preButton, &postButton, &liveButton }) { b->setLookAndFeel (&triad::stitch::words()); stitch::setSurface (*b, stitch::page()); }
    stitch::setSurface (*this, stitch::display());   // (the hints and what is typed lie on the picture's black)
    stitch::setSurface (meterTip, stitch::page());
    addButton.setButtonText ("+ Band");
    liveButton.setButtonText ("Live");
    preButton.setColour (juce::TextButton::buttonOnColourId, triad::stitch::accent().brighter (0.2f));   // (0.31.0: lit while one is there)
    postButton.setColour (juce::TextButton::buttonOnColourId, triad::stitch::accent().brighter (0.2f));
    liveButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe8705c));
    setPreState (preButton.getToggleState(), 0);
    setPostState (postButton.getToggleState(), 0);
    resized();
    repaint();
}
void CrossoverDisplay::setChainState (juce::TextButton& button, const juce::String& upper, bool shown, int effects)
{
    const auto name = triad::stitch::enabled() ? upper.substring (0, 1) + upper.substring (1).toLowerCase() : upper;   // Pre, Post
    const auto text = effects > 0 ? name + " " + juce::String (effects) : name;
    if (button.getButtonText() != text) { button.setButtonText (text); if (auto* p = button.getParentComponent()) p->resized(); }
    button.setToggleState (shown, juce::dontSendNotification);
}
// Each slope readout sits beside its dot: to the right, else to the left, else a compact one ("24") on
// either side, whichever does not cover another readout or a frequency pill.
juce::Rectangle<float> CrossoverDisplay::readoutBoundsFor (int index, const std::vector<juce::Rectangle<float>>& taken) const
{
    const auto plot = plotBounds();
    constexpr float full = 70.0f, compact = 38.0f, height = 18.0f;
    const float line = xForFrequency (cuts[(size_t) index]);
    const float y = slopeY (host.getCrossoverSlope (index)) - height * 0.5f;
    // Besides the pills and earlier readouts, keep clear of the other dividers' lines and slope dots.
    auto obstacles = taken;
    for (int j = 0; j < (int) cuts.size(); ++j)
        if (j != index)
        {
            const float x = xForFrequency (cuts[(size_t) j]);
            obstacles.push_back ({ x - 1.5f, plot.getY(), 3.0f, plot.getHeight() });
            obstacles.push_back (juce::Rectangle<float> (20.0f, 20.0f).withCentre ({ x, slopeY (host.getCrossoverSlope (j)) }));
        }
    auto fits = [&] (juce::Rectangle<float> r)
    {
        if (r.getX() < plot.getX() || r.getRight() > plot.getRight()) return false;
        for (const auto& t : obstacles) if (t.intersects (r.expanded (2.0f, 0.0f))) return false;
        return true;
    };
    for (float width : { full, compact })
        for (const auto& r : { juce::Rectangle<float> (line + 11.0f, y, width, height), juce::Rectangle<float> (line - 11.0f - width, y, width, height) })
            if (fits (r)) return r;
    const float x = juce::jlimit (plot.getX(), juce::jmax (plot.getX(), plot.getRight() - compact), line + 11.0f);
    return { x, y, compact, height };
}
juce::Rectangle<float> CrossoverDisplay::slopeReadoutBounds (int index) const
{
    if (index < 0 || index >= (int) cuts.size()) return {};
    auto taken = pillRects();
    juce::Rectangle<float> r;
    for (int i = 0; i <= index; ++i)
    {
        r = readoutBoundsFor (i, taken);
        taken.push_back (r);
    }
    return r;
}
void CrossoverDisplay::paintSlopeReadouts (juce::Graphics& g)
{
    auto taken = pillRects();
    for (int i = 0; i < (int) cuts.size(); ++i)
    {
        const auto r = readoutBoundsFor (i, taken);
        taken.push_back (r);
        const bool active = activeSlope == i || (i < (int) handles.size() && handles[(size_t) i]->isMouseOverOrDragging());
        if (triad::stitch::enabled())
        {
            // The word alone (no box): quiet, in the band's colour while its divider is under the mouse.
            g.setColour (active ? bandColour (i) : triad::stitch::quiet (0.62f));
            g.setFont (stitch::body (11.0f, active));
            const int order = host.getCrossoverSlope (i);
            g.drawText (r.getWidth() < 60.0f ? juce::String (triad::CrossoverFilter::dbPerOctave (order)) : triad::slopeText (order),
                        r.withTrimmedRight (12.0f), juce::Justification::centred, false);
            juce::Path chevron;
            const float cx = r.getRight() - 9.0f, cy = r.getCentreY();
            chevron.startNewSubPath (cx - 3.0f, cy - 1.5f); chevron.lineTo (cx, cy + 1.5f); chevron.lineTo (cx + 3.0f, cy - 1.5f);
            g.strokePath (chevron, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            continue;
        }
        g.setColour (currentPalette.pill.withAlpha (0.91f)); g.fillRoundedRectangle (r, 4.0f);
        if (active) { g.setColour (bandColour (i).withAlpha (0.8f)); g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f); }
        g.setColour (active ? bandColour (i) : currentPalette.text.interpolatedWith (currentPalette.softText, 0.35f));
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        const int order = host.getCrossoverSlope (i);
        g.drawText (r.getWidth() < 60.0f ? juce::String (triad::CrossoverFilter::dbPerOctave (order)) : triad::slopeText (order),
                    r.withTrimmedRight (12.0f), juce::Justification::centred);
        // A small chevron: click for the list of slopes.
        juce::Path chevron;
        const float cx = r.getRight() - 9.0f, cy = r.getCentreY();
        chevron.startNewSubPath (cx - 3.0f, cy - 1.5f); chevron.lineTo (cx, cy + 1.5f); chevron.lineTo (cx + 3.0f, cy - 1.5f);
        g.strokePath (chevron, juce::PathStrokeType (1.2f));
    }
}
// ---- Ghost movement (0.19.0): an LFO on the band edges shown behind the dividers, which stay where they are set ----
juce::ColourGradient CrossoverDisplay::litGradient (int b, const std::vector<float>& at, juce::Colour colour, float alpha) const
{
    // Across the plot: `colour` as strong as the band's response there (its filters at the crossovers `at`), so its
    // edges fade as its slopes do: soft (6 dB/oct) over octaves, a hard wall (96 dB/oct) in a quarter of one.
    const auto plot = plotBounds();
    juce::ColourGradient gradient (colour.withAlpha (0.0f), plot.getX(), 0.0f, colour.withAlpha (0.0f), plot.getRight(), 0.0f, false);
    gradient.clearColours();
    const int count = host.getBandCount();
    const double sr = host.getSampleRateForDisplay();
    constexpr int steps = 160;
    for (int i = 0; i <= steps; ++i)
    {
        const float f = frequencyForX (plot.getX() + plot.getWidth() * (float) i / (float) steps);
        float m = 1.0f;
        if (b > 0 && b - 1 < (int) at.size()) m *= triad::CrossoverFilter::highMagnitude (host.getCrossoverSlope (b - 1), f, at[(size_t) b - 1], sr);
        if (b < count - 1 && b < (int) at.size()) m *= triad::CrossoverFilter::lowMagnitude (host.getCrossoverSlope (b), f, at[(size_t) b], sr);
        gradient.addColour ((double) i / steps, colour.withAlpha (alpha * std::pow (juce::jlimit (0.0f, 1.0f, m), 0.8f)));
    }
    return gradient;
}
int CrossoverDisplay::lfoBandOf (int j) const
{
    if (j < 0 || j >= (int) sweeps.size() || sweeps[(size_t) j].second <= 0.0f) return -1;
    const bool fromBelow = host.edgeLfo (j, 1) >= 0 || host.edgeLfo (j, 2) >= 0 || host.edgeLfo (j, 3) >= 0;
    return fromBelow ? j : j + 1;
}
std::vector<int> CrossoverDisplay::movingBands() const
{
    std::vector<int> all; const auto add = [&all] (int b) { if (std::find (all.begin(), all.end(), b) == all.end()) all.push_back (b); };
    for (int j = 0; j < (int) sweeps.size() && j < (int) cuts.size(); ++j)
    {
        if (sweeps[(size_t) j].second <= 0.0f) continue; bool any = false;
        if (host.edgeLfo (j, 1) >= 0 || host.edgeLfo (j, 2) >= 0 || host.edgeLfo (j, 3) >= 0) { add (j); any = true; }           // its upper edge
        if (host.edgeLfo (j + 1, 0) >= 0 || host.edgeLfo (j + 1, 2) >= 0 || host.edgeLfo (j + 1, 3) >= 0) { add (j + 1); any = true; }   // its lower edge
        if (! any) add (j + 1);
    }
    all.erase (std::remove_if (all.begin(), all.end(), [this] (int b) { return ! host.isMovementShown (b); }), all.end()); std::sort (all.begin(), all.end()); return all;
}
juce::Path CrossoverDisplay::bandResponse (int b, const std::vector<float>& at, bool fill, bool floor, float height) const
{
    // As paintBandCurves draws a band, at the crossovers `at` (height < 1: a smaller one, from the floor up).
    const auto plot = plotBounds();
    const int count = host.getBandCount();
    const double sr = host.getSampleRateForDisplay();
    const float bottom = plot.getBottom() - 3.0f, top = bottom - (bottom - (plot.getY() + 30.0f)) * height;
    constexpr float rangeDb = 30.0f;
    juce::Path p;
    bool started = false;
    if (fill) { p.startNewSubPath (plot.getX(), bottom); started = true; }
    for (float x = plot.getX(); x <= plot.getRight() + 0.5f; x += 2.0f)
    {
        const float f = frequencyForX (x);
        float magnitude = 1.0f;
        if (b > 0 && b - 1 < (int) at.size()) magnitude *= triad::CrossoverFilter::highMagnitude (host.getCrossoverSlope (b - 1), f, at[(size_t) b - 1], sr);
        if (b < count - 1 && b < (int) at.size()) magnitude *= triad::CrossoverFilter::lowMagnitude (host.getCrossoverSlope (b), f, at[(size_t) b], sr);
        const float db = juce::jlimit (-rangeDb, 0.0f, juce::Decibels::gainToDecibels (magnitude, -100.0f));
        if (! fill && ! floor && db <= -rangeDb + 0.05f) { started = false; continue; }
        const juce::Point<float> pt (x, top + (bottom - top) * (-db / rangeDb));
        if (! started) { p.startNewSubPath (pt); started = true; } else p.lineTo (pt);
    }
    if (fill) { p.lineTo (plot.getRight(), bottom); p.closeSubPath(); }
    return p;
}
void CrossoverDisplay::paintGhost (juce::Graphics& g, const std::vector<float>& heard)
{
    const auto plot = plotBounds();
    const int count = host.getBandCount();
    if ((int) heard.size() != (int) cuts.size()) return;
    const auto moving = movingBands(); if (moving.empty()) return;
    const float dash[] { 4.0f, 4.0f };
    juce::ignoreUnused (dash);
    // Thomas: the band as set stays as it is; the ghost is the quiet one, smaller, more see-through, its slopes dotted.
    constexpr float size = 0.62f;   // of the bands' height
    for (int b : moving)
    {
        const auto colour = bandColour (b);
        g.setColour (colour.withAlpha (0.1f));
        g.fillPath (bandResponse (b, heard, true, true, size));
        juce::Path dots;
        const float dotted[] { 0.01f, 4.5f };
        juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createDashedStroke (dots, bandResponse (b, heard, false, false, size), dotted, 2);
        g.setColour (colour.withAlpha (0.85f));
        g.fillPath (dots);
    }
    if (oneLine()) { paintOneLine (g, heard, moving); return; }
    // On the lane under the spectrum: a dot where each moved divider is right now.
    for (const auto& lane : laneRanges())
    {
        if (lane.divider >= (int) heard.size()) continue;
        const float x = juce::jlimit (lane.x1, lane.x2, xForFrequency (heard[(size_t) lane.divider]));
        const int b = lfoBandOf (lane.divider);
        g.setColour (currentPalette.text);
        g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ x, lane.y }));
        g.setColour (bandColour (juce::jmax (0, b)));
        g.drawEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ x, lane.y }), 1.5f);
        if (laneLabelBounds (lane).expanded (4.0f, 0.0f).contains (x, lane.y)) paintLaneLabel (g, lane);   // the dot passes behind its numbers
    }
}
// 740: a thin line where each moving band is, a dot at both ends of its way, and its number over it.
void CrossoverDisplay::paintOneLine (juce::Graphics& g, const std::vector<float>& heard, const std::vector<int>& moving)
{
    const auto plot = plotBounds(); struct Name { int band; float x, w; }; std::vector<Name> names; const auto font = stitch::body (14.0f, true); const int count = host.getBandCount();
    for (const auto& lane : laneRanges())
    {
        const auto colour = bandColour (laneBand (lane.divider)); for (const bool high : { false, true }) { const bool quiet = high ? lane.quietHigh : lane.quietLow; if (quiet && ! laneNear && laneDrag.divider < 0) continue; g.setColour (colour.withAlpha (quiet ? 0.45f : 0.85f)); g.fillEllipse (juce::Rectangle<float> (3.6f, 3.6f).withCentre ({ high ? lane.x2 : lane.x1, lane.y })); }
    }
    for (int b : moving)
    {
        const float a = b > 0 ? xForFrequency (heard[(size_t) b - 1]) : plot.getX(), e = b < count - 1 ? xForFrequency (heard[(size_t) b]) : plot.getRight(), y = lineY() + laneOffset (b); g.setColour (bandColour (b)); g.fillRoundedRectangle (a, y - 1.1f, juce::jmax (2.0f, e - a), 2.2f, 1.1f);
        names.push_back ({ b, (a + e) * 0.5f, juce::GlyphArrangement::getStringWidth (font, juce::String (b + 1)) + 7.0f });
    }
    // Numbers that would lie on each other make room.
    std::sort (names.begin(), names.end(), [] (const Name& p, const Name& q) { return p.x < q.x; }); for (int pass = 0; pass < 4; ++pass) for (size_t i = 1; i < names.size(); ++i) if (const float gap = (names[i].w + names[i - 1].w) * 0.5f - (names[i].x - names[i - 1].x); gap > 0) { names[i].x += gap * 0.5f; names[i - 1].x -= gap * 0.5f; }
    g.setFont (font); for (const auto& n : names) { g.setColour (host.isBandHeard (n.band) ? pictureColour (n.band).brighter (0.2f) : currentPalette.faintText.withAlpha (0.6f)); g.drawText (juce::String (n.band + 1), juce::Rectangle<float> (40.0f, 22.0f).withCentre ({ juce::jlimit (plot.getX() + 8.0f, plot.getRight() - 8.0f, n.x), plot.getY() + 16.0f }), juce::Justification::centred, false); }
}
// Each band's response (the product of its low- and high-pass) as a filled curve in its colour.
void CrossoverDisplay::paintBandCurves (juce::Graphics& g)
{
    const auto plot = plotBounds();
    const int count = host.getBandCount();
    const double sr = host.getSampleRateForDisplay();
    std::vector<int> slopes;
    for (int j = 0; j + 1 < count; ++j) slopes.push_back (host.getCrossoverSlope (j));
    std::vector<float> key { (float) count, plot.getWidth(), plot.getHeight(), (float) sr, (float) activeSlope };
    key.insert (key.end(), cuts.begin(), cuts.end());
    for (auto o : slopes) key.push_back ((float) o);
    if (key != curveKey)
    {
        curveKey = key;
        curveFills.assign ((size_t) count, {});
        curveLines.assign ((size_t) count, {});
        const float top = plot.getY() + 30.0f, bottom = plot.getBottom() - 3.0f;
        constexpr float rangeDb = 30.0f;
        for (int b = 0; b < count; ++b)
        {
            auto& fill = curveFills[(size_t) b];
            auto& line = curveLines[(size_t) b];
            fill.startNewSubPath (plot.getX(), bottom);
            for (float x = plot.getX(); x <= plot.getRight() + 0.5f; x += 2.0f)
            {
                const float f = frequencyForX (x);
                float magnitude = 1.0f;
                if (b > 0 && b - 1 < (int) cuts.size())
                    magnitude *= triad::CrossoverFilter::highMagnitude (slopes[(size_t) b - 1], f, cuts[(size_t) b - 1], sr);
                if (b < (int) cuts.size())
                    magnitude *= triad::CrossoverFilter::lowMagnitude (slopes[(size_t) b], f, cuts[(size_t) b], sr);
                const float db = juce::jlimit (-rangeDb, 0.0f, juce::Decibels::gainToDecibels (magnitude, -100.0f));
                const float y = top + (bottom - top) * (-db / rangeDb);
                fill.lineTo (x, y);
                if (line.isEmpty()) line.startNewSubPath (x, y); else line.lineTo (x, y);
            }
            fill.lineTo (plot.getRight(), bottom);
            fill.closeSubPath();
        }
    }
    // The bands as see-through colours crossing, without outlines (0.16.0, Thomas: "no outline on the band colours").
    // While a slope is being set, the two bands it joins stand out.
    for (int b = 0; b < count && b < (int) curveFills.size(); ++b)
    {
        const bool joined = activeSlope >= 0 && (b == activeSlope || b == activeSlope + 1);
        const bool dimmed = activeSlope >= 0 && ! joined;
        if (! host.isBandHeard (b))
        {
            // Not heard (muted, or another band soloed): its colour drops out, a faint grey outline stays.
            g.setColour (currentPalette.gridLines.withAlpha (0.10f));
            g.strokePath (curveLines[(size_t) b], juce::PathStrokeType (1.0f, juce::PathStrokeType::curved));
            continue;
        }
        if (splitterLook())
        {
            // Sound Stitch's splitter: a faint fill and a thin outline in the band's colour.
            g.setColour (pictureColour (b).withAlpha (joined ? 0.22f : dimmed ? 0.05f : 0.12f));
            g.fillPath (curveFills[(size_t) b]);
            g.setColour (pictureColour (b).withAlpha (joined ? 0.8f : dimmed ? 0.2f : 0.55f));
            g.strokePath (curveLines[(size_t) b], juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            continue;
        }
        g.setColour (bandColour (b).withAlpha (joined ? 0.3f : dimmed ? 0.07f : 0.17f));
        g.fillPath (curveFills[(size_t) b]);
    }
}

void CrossoverDisplay::mouseDoubleClick (const juce::MouseEvent& e)
{
    for (int i = 0; i < (int) cuts.size(); ++i)
        if (slopeReadoutBounds (i).contains (e.position)) return;
    if (! plotBounds().contains (e.position) || e.mods.isPopupMenu()) return;
    host.addBand (frequencyForX (e.position.x));
    refresh();
}
int CrossoverDisplay::bandAt (float x) const
{
    int band = 0;
    for (size_t i = 0; i < cuts.size(); ++i) if (x > xForFrequency (cuts[i])) band = (int) i + 1;
    return band;
}
void CrossoverDisplay::mouseDown (const juce::MouseEvent& e)
{
    // A slope readout: pick the slope from a list, or type it (a right-click); a frequency's tag: type it.
    if (const int i = slopeReadoutAt (e.position); i >= 0) { if (e.mods.isPopupMenu()) typeSlope (i); else showSlopeMenu (i); return; }
    if (const int i = frequencyTagAt (e.position); i >= 0 && e.mods.isPopupMenu()) { typeFrequency (i); return; }
    // Right-click a band's area: remove it (or add a band right there).
    if (e.mods.isPopupMenu() && plotBounds().contains (e.position)) { showBandMenu (bandAt (e.position.x), frequencyForX (e.position.x)); return; }
    // An end of a range on the lane: drag it to change where the LFO takes the divider (0.21.0).
    if (! e.mods.isPopupMenu())
        if (const auto end = laneEndAt (e.position); end.divider >= 0 && host.beginSweepDrag (end.divider, end.high))
        {
            laneDrag = end;
            laneHover = {};
            repaint();
        }
}
void CrossoverDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (laneDrag.divider < 0) return;
    host.dragSweepTo (frequencyForX (e.position.x));
    for (int j = 0; j < (int) cuts.size() && j < (int) sweeps.size(); ++j) sweeps[(size_t) j] = host.crossoverSweep (j);
    repaint();
}
void CrossoverDisplay::mouseUp (const juce::MouseEvent& e)
{
    if (laneDrag.divider < 0) return;
    host.endSweepDrag();
    laneDrag = {};
    refresh();
    mouseMove (e);
}
void CrossoverDisplay::mouseMove (const juce::MouseEvent& e)
{
    const auto end = laneEndAt (e.position);
    if (end.divider != laneHover.divider || end.high != laneHover.high)
    {
        laneHover = end;
        setMouseCursor (end.divider >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
    laneNear = oneLine() && std::abs (e.position.y - lineY()) < 18.0f;
}
void CrossoverDisplay::mouseExit (const juce::MouseEvent&)
{
    laneNear = false; if (laneHover.divider < 0) return;
    laneHover = {};
    setMouseCursor (juce::MouseCursor::NormalCursor);
    repaint();
}
juce::String CrossoverDisplay::getTooltip()
{
    // The words for what the mouse is on (a hint: SoundStitch/STYLE.md, 304).
    if (laneHover.divider >= 0)
    {
        const auto who = host.sweepDescription (laneHover.divider).upToFirstOccurrenceOf (" of ", false, false);
        return (who.isEmpty() ? juce::String ("Its LFO") : who) + (laneHover.high ? " takes it up to here" : " takes it down to here");
    }
    const auto p = getMouseXYRelative().toFloat();
    if (slopeReadoutAt (p) >= 0) return "How steep, right-click to type";
    if (frequencyTagAt (p) >= 0) return "Right-click to type";
    return plotBounds().contains (p) ? "Double-click for another band" : juce::String();
}
juce::Rectangle<float> CrossoverDisplay::frequencyTag (int i) const
{
    const auto pills = pillRects();
    return i >= 0 && i < (int) pills.size() ? juce::Rectangle<float> (70.0f, 22.0f).withCentre (pills[(size_t) i].getCentre()) : juce::Rectangle<float>();
}
int CrossoverDisplay::frequencyTagAt (juce::Point<float> p) const { for (int i = 0; i < (int) cuts.size(); ++i) if (frequencyTag (i).contains (p)) return i; return -1; }
int CrossoverDisplay::slopeReadoutAt (juce::Point<float> p) const { for (int i = 0; i < (int) cuts.size(); ++i) if (slopeReadoutBounds (i).contains (p)) return i; return -1; }
void CrossoverDisplay::typeFrequency (int i)
{
    if (i < 0 || i >= (int) cuts.size()) return;
    typing.open (*this, frequencyTag (i).toNearestInt(), formatHz (cuts[(size_t) i]), bandColour (i), juce::Justification::centred, [this, i] (const juce::String& text)
    {
        if (const float hz = parseHz (text); hz > 0.0f && i < (int) cuts.size()) { setCrossoverValue (i, hz); refresh(); }
    });
}
void CrossoverDisplay::typeSlope (int i)
{
    if (i < 0 || i >= (int) cuts.size()) return;
    typing.open (*this, slopeReadoutBounds (i).expanded (2.0f, 2.0f).toNearestInt(), juce::String (triad::CrossoverFilter::dbPerOctave (host.getCrossoverSlope (i))), bandColour (i), juce::Justification::centred, [this, i] (const juce::String& text)
    {
        double db = 0.0;   // (to the nearest there is: every 6 dB)
        if (triad::stitch::typedNumber (text, db) && i < (int) cuts.size())
            setSlope (i, juce::jlimit (triad::CrossoverFilter::minOrder, triad::CrossoverFilter::maxOrder, juce::roundToInt (std::abs (db) / 6.0)));
    });
}
juce::String CrossoverDisplay::Tip::getTooltip()
{
    if (! CrossoverDisplay::splitterLook()) return "Delay and computer load";
    static const char* const words[] { "How loud it comes in", "How loud it goes out", "The delay it adds", "How busy the computer is" };
    return cell() == 2 && owner.latencyList.isNotEmpty() ? juce::String ("Its delay, click for which") : juce::String (words[cell()]);
}
void CrossoverDisplay::Tip::mouseUp (const juce::MouseEvent& e)
{
    if (! ::triad::wasClick (e) || owner.latencyList.isEmpty() || (CrossoverDisplay::splitterLook() && cell() != 2)) return;
    using namespace triad::ink; Sheet s; s.title = "Delay"; Part p; for (const auto& line : juce::StringArray::fromLines (owner.latencyList)) if (line.trim().isNotEmpty()) { Entry e; const int at = line.indexOf ("  "); e.word = at > 0 ? line.substring (0, at).trim() : line.trim(); if (at > 0) e.note = line.substring (at).trim(); p.entries.push_back (std::move (e)); }
    s.parts.push_back (std::move (p)); show (std::move (s), *this, [] (int) {}, true);
}
juce::Rectangle<float> CrossoverDisplay::laneLabelBounds (const LaneRange& lane) const
{
    if (lane.x2 - lane.x1 <= lane.labelWidth + 20.0f) return {};   // no room: none
    return juce::Rectangle<float> (lane.labelWidth, 14.0f).withCentre ({ (lane.x1 + lane.x2) * 0.5f, lane.y });
}
void CrossoverDisplay::paintLaneLabel (juce::Graphics& g, const LaneRange& lane) const
{
    const auto pill = laneLabelBounds (lane);
    if (pill.isEmpty()) return;
    const int j = lane.divider;
    const bool fromBelow = host.edgeLfo (j, 1) >= 0 || host.edgeLfo (j, 2) >= 0 || host.edgeLfo (j, 3) >= 0;
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.setColour (currentPalette.grid); g.fillRoundedRectangle (pill, 4.0f);
    g.setColour (bandColour (fromBelow ? j : j + 1)); g.drawText (lane.label, pill, juce::Justification::centred);
}
std::vector<CrossoverDisplay::LaneRange> CrossoverDisplay::laneRanges() const
{
    // As drawn: overlapping ranges (with their labels) take a second row.
    std::vector<LaneRange> lanes;
    const auto plot = plotBounds();
    const juce::Font font (juce::FontOptions (10.5f, juce::Font::bold));
    std::array<float, 2> rowRight { -1.0e9f, -1.0e9f };
    for (int j = 0; j < (int) sweeps.size(); ++j)
    {
        const auto [low, high] = sweeps[(size_t) j];
        if (high <= 0.0f) continue;
        LaneRange lane;
        lane.divider = j;
        if (oneLine())
        {
            const int b = laneBand (j); if (! ghostMovement || ! host.isMovementShown (b)) continue; const bool both = host.edgeLfo (b, 2) >= 0 || host.edgeLfo (b, 3) >= 0 || (host.edgeLfo (b, 0) >= 0 && host.edgeLfo (b, 1) >= 0); lane.x1 = xForFrequency (low); lane.x2 = juce::jmax (lane.x1 + 3.0f, xForFrequency (high)); lane.y = lineY() + laneOffset (b); lane.quietHigh = both && j == b - 1; lane.quietLow = both && j == b; lanes.push_back (lane); continue;
        }
        lane.x1 = xForFrequency (low);
        lane.x2 = juce::jmax (lane.x1 + 3.0f, xForFrequency (high));
        lane.label = formatHz (low) + juce::String::fromUTF8 (" \xe2\x86\x94 ") + formatHz (high);
        lane.labelWidth = juce::GlyphArrangement::getStringWidth (font, lane.label) + 12.0f;
        const int row = lane.x1 - 8.0f > rowRight[0] ? 0 : 1;
        lane.y = plot.getBottom() + 9.0f + (float) row * 14.0f;
        rowRight[(size_t) row] = juce::jmax (lane.x2, (lane.x1 + lane.x2) * 0.5f + lane.labelWidth * 0.5f);
        lanes.push_back (lane);
    }
    return lanes;
}
CrossoverDisplay::LaneEnd CrossoverDisplay::laneEndAt (juce::Point<float> p) const
{
    const auto plot = plotBounds();
    if (! oneLine() && (p.y < plot.getBottom() + 1.0f || p.y > plot.getBottom() + laneHeight() + 2.0f)) return {};
    LaneEnd best;
    float bestDistance = 9.0f;   // pixels from a cap
    for (const auto& lane : laneRanges())
    {
        if (std::abs (p.y - lane.y) > 8.0f) continue;
        for (const bool high : { false, true })
            if (const float d = std::abs (p.x - (high ? lane.x2 : lane.x1)); d < bestDistance || (d <= bestDistance && high == (p.x > (lane.x1 + lane.x2) * 0.5f)))
            { bestDistance = d; best = { lane.divider, high }; }
    }
    return best;
}
juce::Point<float> CrossoverDisplay::laneEndPosition (LaneEnd end) const
{
    for (const auto& lane : laneRanges())
        if (lane.divider == end.divider) return { end.high ? lane.x2 : lane.x1, lane.y };
    return {};
}
// The band's menu (582, 591): only what is needed. What moves its range was here as four links until 0.26.0 (Sweep, Widen, Low cut, High cut); a band that has
// one of them keeps it, and finds it here.
triad::ink::Sheet CrossoverDisplay::bandSheet (int band, float hz)
{
    // 704 (0.28.0, "genuinely perfect"): little, at the mouse, nothing behind it gets dark.
    using namespace triad::ink; const int count = host.getBandCount(); const auto cuts_ = host.effectiveCrossovers(); Sheet s; s.small = true; s.width = 318.0f; s.title = "Band " + juce::String (band + 1); s.tint = bandColour (band); juce::Component::SafePointer<CrossoverDisplay> safe (this);
    s.side = (band > 0 && band - 1 < (int) cuts_.size() ? formatHz (cuts_[(size_t) band - 1]) : juce::String ("0 Hz")) + " to " + (band < (int) cuts_.size() ? formatHz (cuts_[(size_t) band]) : formatHz (host.nyquistFrequency()));
    const auto entry = [] (int id, const juce::String& word, const char* sign, bool can = true, const juce::String& note = {}) { Entry e; e.id = id; e.word = word; e.sign = sign; e.can = can; e.note = note; return e; }; juce::ignoreUnused (hz);
    Part icons { Part::signs, {}, {}, 0 }, moves { Part::list, {}, {}, 0 };
    if (host.hasBandState()) icons.entries = { entry (bandCopy, "Copy", "copy"), entry (bandPaste, "Paste", "paste", host.canPasteBandState()), entry (bandReset, "Reset", "reset") };
    icons.entries.push_back (entry (bandAdd, "Add", "add", count < triad::maxBands)); icons.entries.push_back (entry (bandRemove, "Remove", "remove", count > 1)); if (host.hasBandState()) icons.entries.push_back (entry (bandLfo, "Its LFO", "lfo")); icons.each = (int) icons.entries.size(); s.parts.push_back (std::move (icons));
    if (host.canLinkToLfo() && count > 1)
    {
        if (onDrawMove) moves.entries.push_back (entry (bandDraw, "Draw its movement", "ghostrec"));
        { auto e = entry (bandShow, "Show its movement", ""); e.draw = [] (juce::Graphics& g, juce::Point<float> c, juce::Colour ink_, juce::Colour lamp, double since) { drawShown (g, c, ink_, lamp, 1.0f, since); }; e.lit = ghostMovement && host.isMovementShown (band); e.flip = [safe, band] { if (safe == nullptr) return false; const bool on = ! (ghostMovement && safe->host.isMovementShown (band)); safe->host.setMovementShown (band, on); safe->refresh(); safe->repaint(); return on; }; moves.entries.push_back (std::move (e)); }
        static const char* const names[] { "Low cut", "High cut", "Sweep", "Widen" };
        for (int edge : { 2, 3, 0, 1 }) if (const int lfo = host.edgeLfo (band, edge); lfo >= 0) moves.entries.push_back (entry (linkBase + edge, "Open LFO " + juce::String (lfo + 1), "lfo", true, names[edge]));
        if (const int is = host.edgeLockState (band); is >= 0) { auto e = entry (linkBase + lockItem, "Stay inside the band", "link"); e.lit = is == 1; e.flip = [safe, band] { if (safe == nullptr) return false; const bool on = safe->host.edgeLockState (band) != 1; safe->host.setEdgesLocked (band, on); safe->refresh(); return on; }; moves.entries.push_back (std::move (e)); }
        moves.rule = true; s.parts.push_back (std::move (moves));
    }
    if (count > 1) { auto steep = everyDivider(); steep.kind = Part::words; steep.heading = "Steep"; steep.column = 0; steep.rule = s.parts.size() < 2; for (auto& e : steep.entries) { e.sign = {}; e.draw = nullptr; e.note = {}; } s.parts.push_back (std::move (steep)); }
    return s;
}
void CrossoverDisplay::showBandMenu (int band, float hz)
{
    juce::Component::SafePointer<CrossoverDisplay> safe (this);
    triad::ink::show (bandSheet (band, hz), *this, [safe, band, hz] (int choice)
    {
        if (safe == nullptr) return;
        if (choice > allDividersBase) { safe->host.setAllCrossoverSlopes (choice - allDividersBase); safe->refresh(); return; }
        if (choice >= linkBase && choice < linkBase + 4) { if (safe->onLinkEdges) safe->onLinkEdges (band, choice - linkBase); return; }
        if (choice == bandCopy) { safe->host.copyBandState (band); return; }
        if (choice == bandDraw) { if (safe->onDrawMove) safe->onDrawMove (band); return; }
        if (choice == bandLfo) { if (safe->onEditBandLfo) safe->onEditBandLfo (band); return; }
        if (choice == bandReset) safe->host.resetBandState (band); else if (choice == bandPaste) safe->host.pasteBandState (band); else if (choice == bandRemove) safe->host.removeBand (band); else if (choice == bandAdd) safe->host.addBand (hz);
        safe->refresh();
    }, true);
}
void CrossoverDisplay::showCrossoverMenu (int index)
{
    enum { removeBelow = 1, removeAbove, resetId, linkId, slopeBase = 100 };
    using namespace triad::ink; Sheet s; const float hz = index < (int) cuts.size() ? cuts[(size_t) index] : 0.0f; const int current = host.getCrossoverSlope (index); s.title = "Divider " + juce::String (index + 1); if (hz > 0.0f) s.side = formatHz (hz);
    const auto entry = [] (int id, const juce::String& word, const char* sign, const juce::String& note = {}) { Entry e; e.id = id; e.word = word; e.sign = sign; e.note = note; return e; };
    Part here { Part::list, "This divider", {}, 0 }, bands { Part::list, "Bands", {}, 1 };
    { auto steep = entry (-1, "How steep", current >= triad::CrossoverFilter::steepestClassic + 1 ? "hard" : current >= 3 ? "default" : "soft", juce::String (triad::CrossoverFilter::dbPerOctave (current)) + " dB"); steep.more = std::make_shared<Sheet>(); steep.more->title = "How steep"; steep.more->side = s.side; steep.more->parts = slopeParts (current, slopeBase, hz, host.getSampleRateForDisplay()); here.entries.push_back (std::move (steep)); }
    // This divider is band index's high edge (and the next band's low edge): its LFO is one of band index's.
    if (host.canLinkToLfo()) { const int lfo = host.edgeLfo (index, 1); here.entries.push_back (entry (linkId, lfo >= 0 ? "Open LFO " + juce::String (lfo + 1) : juce::String ("Move it with an LFO"), lfo >= 0 ? "lfo" : "addlfo")); }
    here.entries.push_back (entry (resetId, "Reset", "reset")); bands.entries = { entry (removeBelow, "Remove band " + juce::String (index + 1), "remove"), entry (removeAbove, "Remove band " + juce::String (index + 2), "remove") };
    s.parts = { std::move (here), std::move (bands), everyDivider() };
    juce::Component::SafePointer<CrossoverDisplay> safe (this);
    triad::ink::show (std::move (s), *this, [safe, index] (int choice)
    {
        if (safe == nullptr) return;
        if (choice > allDividersBase) { safe->host.setAllCrossoverSlopes (choice - allDividersBase); safe->refresh(); return; }
        if (choice > slopeBase) { safe->setSlope (index, choice - slopeBase); return; }
        if (choice == linkId) { if (safe->onLinkEdges) safe->onLinkEdges (index, 1); return; }
        if (choice == removeBelow) safe->host.removeBand (index);
        else if (choice == removeAbove) safe->host.removeBand (index + 1);
        else if (choice == resetId)
        {
            safe->setCrossoverValue (index, triad::defaultCrossover (index, safe->host.getBandCount()));
            safe->setSlope (index, triad::CrossoverFilter::defaultOrder);
        }
        safe->refresh();
    }, true);
}
void CrossoverDisplay::Meter::push (float v, double dt)
{
    // Timed by the frame clock: about -50 dB a second fall, peak held for 1.5 s.
    level = juce::jmax (v, level * (float) std::pow (0.82, dt * 30.0));
    if (v >= hold) { hold = v; holdTime = 1.5; }
    else if ((holdTime -= dt) < 0.0) hold *= (float) std::pow (0.9, dt * 30.0);
}
void CrossoverDisplay::setMeters (float input, float output, float cpu, double dt)
{
    inputMeter.push (input, dt);
    outputMeter.push (output, dt);
    // The CPU reading glides (rises within about 0.1 s, falls over about half a second).
    const float k = (float) (1.0 - std::exp (-dt / (cpu > cpuShown ? 0.08 : 0.4)));
    cpuShown += k * (cpu - cpuShown);
    if (host.hasLiveMode()) liveButton.setToggleState (host.isLiveMode(), juce::dontSendNotification);
}
void CrossoverDisplay::setLatency (int latency, double sampleRate, const juce::String& breakdown)
{
    if (latency != latencySamples || ! juce::exactlyEqual (sampleRate, latencyRate)) repaint();
    latencySamples = latency;
    latencyRate = sampleRate > 0.0 ? sampleRate : 48000.0;
    latencyList = breakdown;
}
juce::String CrossoverDisplay::getLatencyText() const
{
    const double ms = 1000.0 * latencySamples / latencyRate;
    return latencySamples == 0 ? juce::String ("0 ms") : triad::ui::formatMs (ms);
}
juce::Rectangle<float> CrossoverDisplay::pictureBox() const
{
    const auto plot = plotBounds();
    return { plot.getX() - 10.0f, plot.getY() - 6.0f, plot.getWidth() + 20.0f, plot.getHeight() + laneHeight() + 12.0f };
}
// Sound Stitch's look: each meter a thin line of light, its name and value quiet words; no boxes, no dividing line.
void CrossoverDisplay::paintStitchMeters (juce::Graphics& g)
{
    const auto plot = plotBounds();
    const float top = plot.getY() + 8.0f, bottom = plot.getBottom();
    const float x0 = (float) getWidth() - 18.0f - meterWidth + 14.0f;
    auto yFor = [&] (float gain)
    {
        const float db = juce::jlimit (-60.0f, 6.0f, juce::Decibels::gainToDecibels (gain, -60.0f));
        return bottom - (bottom - top) * (db + 60.0f) / 66.0f;
    };
    const auto red = juce::Colour (0xffe8705c), amber = juce::Colour (0xffe8b35c), green = juce::Colour (0xff9bd85c);
    auto slot = [&] (float x) { const auto r = juce::Rectangle<float> (x - 1.5f, top, 3.0f, bottom - top); g.setColour (stitch::gridInk().withAlpha (0.10f)); g.fillRoundedRectangle (r, 1.5f); return r; };
    auto label = [&] (float x, const juce::String& name, const juce::String& value, juce::Colour valueColour)
    {
        g.setColour (triad::stitch::quiet (0.45f)); g.setFont (stitch::body (10.0f));
        g.drawText (name, juce::Rectangle<float> (x - 16.0f, top - 20.0f, 32.0f, 14.0f), juce::Justification::centred, false);
        g.setColour (valueColour); g.setFont (stitch::body (9.5f));
        g.drawText (value, juce::Rectangle<float> (x - 18.0f, bottom + 8.0f, 36.0f, 14.0f), juce::Justification::centred, false);
    };
    const char* names[] { "In", "Out" };
    const Meter* meters[] { &inputMeter, &outputMeter };
    for (int i = 0; i < 2; ++i)
    {
        const float x = x0 + (float) i * 26.0f;
        const auto bar = slot (x);
        const auto& m = *meters[i];
        if (m.level > 0.001f)
        {
            g.setGradientFill (juce::ColourGradient (triad::stitch::quiet (0.35f), 0.0f, bottom, triad::stitch::quiet (0.95f), 0.0f, yFor (1.0f), false));
            g.fillRoundedRectangle (bar.withTop (yFor (juce::jmin (m.level, 1.0f))), 1.5f);
            if (m.level > 1.0f) { g.setColour (red); g.fillRoundedRectangle (bar.withTop (yFor (m.level)).withBottom (yFor (1.0f)), 1.5f); }
        }
        if (m.hold > 0.001f) { g.setColour (m.hold > 1.0f ? red : triad::stitch::quiet (0.95f)); g.fillRect (x - 3.0f, yFor (m.hold) - 0.75f, 6.0f, 1.5f); }
        label (x, names[i], m.hold < 1.0e-4f ? juce::String ("-inf") : juce::String (juce::Decibels::gainToDecibels (m.hold), 1), triad::stitch::quiet (0.45f));
    }
    // Latency: nothing lit at zero (safe to record through), amber, red above 10 ms; CPU: the share of each buffer.
    const double ms = 1000.0 * latencySamples / latencyRate;
    const auto latColour = latencySamples == 0 ? green : ms > 10.0 ? red : amber;
    {
        const float x = x0 + 56.0f;
        const auto bar = slot (x);
        if (latencySamples > 0)
        {
            const float f = std::sqrt ((float) juce::jmin (1.0, ms / 20.0));
            g.setColour (latColour); g.fillRoundedRectangle (bar.withTop (bottom - (bottom - top) * juce::jmax (0.04f, f)), 1.5f);
        }
        label (x, "Lat", latencySamples == 0 ? juce::String ("0 ms") : triad::ui::formatMs (ms), latencySamples == 0 ? triad::stitch::quiet (0.45f) : latColour);
    }
    {
        const float x = x0 + 84.0f;
        const auto bar = slot (x);
        const float load = juce::jlimit (0.0f, 1.0f, cpuShown);
        if (load > 0.002f) { g.setColour (load < 0.5f ? triad::stitch::quiet (0.8f) : load < 0.8f ? amber : red); g.fillRoundedRectangle (bar.withTop (bottom - (bottom - top) * juce::jmax (0.02f, load)), 1.5f); }
        label (x, "CPU", juce::String (juce::roundToInt (cpuShown * 100.0f)) + "%", triad::stitch::quiet (0.45f));
    }
}
juce::Rectangle<float> CrossoverDisplay::wideMeterRow() const
{
    // Under the picture on the right (Thomas: "put it somewhere underneath on the right ... visually a little bit larger").
    if (host.hasChains()) return { (float) getWidth() - 336.0f, (float) getHeight() - 29.0f, 336.0f, 24.0f };
    return { (float) getWidth() - 20.0f - 380.0f, (float) getHeight() - 29.0f, 380.0f, 24.0f };
}
void CrossoverDisplay::paintWideMeters (juce::Graphics& g)
{
    // Numbers only (Thomas: "we can just say in is -2 and then out is this number"): In, Out (the peak held), Lat, CPU.
    const auto red = juce::Colour (0xffe8705c), amber = juce::Colour (0xffe8b35c);
    struct Item { juce::String name, value; juce::Colour colour; };
    auto peak = [] (const Meter& m) { return m.hold < 1.0e-4f ? juce::String ("-inf") : juce::String (juce::Decibels::gainToDecibels (m.hold), 1); };
    const double ms = 1000.0 * latencySamples / latencyRate;
    const Item items[] {
        { "In", peak (inputMeter), inputMeter.hold > 1.0f ? red : triad::stitch::quiet (0.85f) },
        { "Out", peak (outputMeter), outputMeter.hold > 1.0f ? red : triad::stitch::quiet (0.85f) },
        { "Lat", latencySamples == 0 ? juce::String ("0 ms") : triad::ui::formatMs (ms), latencySamples == 0 ? triad::stitch::quiet (0.85f) : ms > 10.0 ? red : amber },
        { "CPU", juce::String (juce::roundToInt (cpuShown * 100.0f)) + "%", cpuShown < 0.5f ? triad::stitch::quiet (0.85f) : cpuShown < 0.8f ? amber : red } };
    auto row = wideMeterRow();
    const bool large = host.hasChains(); const auto nameFont = stitch::body (large ? 12.0f : 12.5f, large), valueFont = large ? stitch::light (17.0f) : stitch::body (13.5f, true);
    if (large)   // each as wide as its number, from the right; a number has room for "-24.8", so that nothing jumps
    {
        const float wide[] { 38.0f, 38.0f, 54.0f, 36.0f }; float x = row.getRight();
        for (int i = 4; --i >= 0;)
        {
            const float w = juce::jmax (wide[i], juce::GlyphArrangement::getStringWidth (valueFont, items[i].value) + 2.0f), name = juce::GlyphArrangement::getStringWidth (nameFont, items[i].name) + 2.0f; g.setColour (items[i].colour); g.setFont (valueFont); g.drawText (items[i].value, juce::Rectangle<float> (x - w, row.getY(), w, row.getHeight()), juce::Justification::centredRight, false); x -= w + 6.0f;
            g.setColour (triad::stitch::quiet (0.45f)); g.setFont (nameFont); g.drawText (items[i].name, juce::Rectangle<float> (x - name, row.getY() + 1.0f, name, row.getHeight()), juce::Justification::centredRight, false); x -= name + 20.0f;
        }
        return;
    }
    for (const auto& item : items)
    {
        auto cell = row.removeFromLeft (row.getWidth() / (float) (&items[3] - &item + 1));
        const float nameWidth = juce::GlyphArrangement::getStringWidth (nameFont, item.name) + 8.0f;
        g.setColour (triad::stitch::quiet (0.45f)); g.setFont (nameFont);
        g.drawText (item.name, cell.removeFromLeft (nameWidth), juce::Justification::centredLeft, false);
        g.setColour (item.colour); g.setFont (valueFont);
        g.drawText (item.value, cell, juce::Justification::centredLeft, false);
    }
}
void CrossoverDisplay::paintMeters (juce::Graphics& g)
{
    if (splitterLook()) { paintWideMeters (g); return; }
    if (triad::stitch::enabled()) { paintStitchMeters (g); return; }
    const auto plot = plotBounds();
    const float top = plot.getY() + 8.0f, bottom = plot.getBottom();
    const float x0 = (float) getWidth() - 18.0f - meterWidth + 12.0f;
    auto yFor = [&] (float gain)
    {
        const float db = juce::jlimit (-60.0f, 6.0f, juce::Decibels::gainToDecibels (gain, -60.0f));
        return bottom - (bottom - top) * (db + 60.0f) / 66.0f;
    };
    // Latency (LAT) and CPU, beside IN and OUT. Latency: green at zero (safe to record through), amber,
    // red above 10 ms (too late to sing through); the bar grows on a square-root scale up to 20 ms.
    {
        const double ms = 1000.0 * latencySamples / latencyRate;
        const auto lat = juce::Rectangle<float> (x0 + 56.0f, top, 12.0f, bottom - top);
        const auto green = juce::Colour (0xff9bd85c), amber = juce::Colour (0xffe8b35c), red = juce::Colour (0xffe8705c);
        const auto latColour = latencySamples == 0 ? green : ms > 10.0 ? red : amber;
        g.setColour (currentPalette.meterBack); g.fillRoundedRectangle (lat, 2.0f);
        if (latencySamples == 0)
        {
            g.setColour (green.withAlpha (0.35f)); g.drawRoundedRectangle (lat.reduced (0.5f), 2.0f, 1.0f);
            g.setColour (green); g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ lat.getCentreX(), bottom - 6.0f }));
        }
        else
        {
            const float f = std::sqrt ((float) juce::jmin (1.0, ms / 20.0));
            g.setColour (latColour); g.fillRoundedRectangle (lat.withTop (bottom - (bottom - top) * juce::jmax (0.04f, f)), 2.0f);
        }
        const auto cpuBar = juce::Rectangle<float> (x0 + 84.0f, top, 12.0f, bottom - top);
        const float load = juce::jlimit (0.0f, 1.0f, cpuShown);
        g.setColour (currentPalette.meterBack); g.fillRoundedRectangle (cpuBar, 2.0f);
        if (load > 0.002f)
        {
            g.setColour (load < 0.5f ? green.withAlpha (0.8f) : load < 0.8f ? amber : red);
            g.fillRoundedRectangle (cpuBar.withTop (bottom - (bottom - top) * juce::jmax (0.02f, load)), 2.0f);
        }
        g.setColour (currentPalette.softText); g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.drawText ("LAT", juce::Rectangle<float> (lat.getX() - 8.0f, top - 18.0f, 28.0f, 14.0f), juce::Justification::centred);
        g.drawText ("CPU", juce::Rectangle<float> (cpuBar.getX() - 8.0f, top - 18.0f, 28.0f, 14.0f), juce::Justification::centred);
        g.setFont (juce::FontOptions (9.0f));
        g.setColour (latColour);
        g.drawText (latencySamples == 0 ? juce::String ("0ms") : triad::ui::formatMs (ms).removeCharacters (" "),
                    juce::Rectangle<float> (lat.getX() - 11.0f, bottom + 10.0f, 34.0f, 14.0f), juce::Justification::centred);
        g.setColour (dimTextColour);
        g.drawText (juce::String (juce::roundToInt (cpuShown * 100.0f)) + "%", juce::Rectangle<float> (cpuBar.getX() - 11.0f, bottom + 10.0f, 34.0f, 14.0f),
                    juce::Justification::centred);
    }
    const char* labels[] { "IN", "OUT" };
    const Meter* meters[] { &inputMeter, &outputMeter };
    for (int i = 0; i < 2; ++i)
    {
        const float x = x0 + (float) i * 28.0f;
        const auto bar = juce::Rectangle<float> (x, top, 12.0f, bottom - top);
        g.setColour (currentPalette.meterBack); g.fillRoundedRectangle (bar, 2.0f);
        const auto& m = *meters[i];
        if (m.level > 0.001f)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff9bd85c), 0.0f, bottom, juce::Colour (0xffe8705c), 0.0f, yFor (1.0f), false));
            g.fillRoundedRectangle (bar.withTop (yFor (m.level)), 2.0f);
        }
        if (m.hold > 0.001f)
        {
            g.setColour (m.hold > 1.0f ? juce::Colour (0xffe8705c) : textColour);
            g.fillRect (x, yFor (m.hold) - 1.0f, 12.0f, 2.0f);
        }
        g.setColour (currentPalette.softText); g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.drawText (labels[i], juce::Rectangle<float> (x - 8.0f, top - 18.0f, 28.0f, 14.0f), juce::Justification::centred);
        g.setColour (dimTextColour); g.setFont (juce::FontOptions (9.0f));
        const auto text = m.hold < 1.0e-4f ? juce::String ("-inf") : juce::String (juce::Decibels::gainToDecibels (m.hold), 1);
        g.drawText (text, juce::Rectangle<float> (x - 9.0f, bottom + 10.0f, 30.0f, 14.0f), juce::Justification::centred);
    }
    g.setColour (currentPalette.separator);
    g.drawVerticalLine (juce::roundToInt (x0 - 10.0f), top - 18.0f, bottom + 22.0f);
}
void CrossoverDisplay::refreshIfChanged()
{
    std::vector<float> key { (float) host.getBandCount(), host.nyquistFrequency() };
    for (auto c : host.effectiveCrossovers()) key.push_back (c);
    for (int j = 0; j + 1 < host.getBandCount(); ++j) key.push_back ((float) host.getCrossoverSlope (j));
    for (int j = 0; j + 1 < host.getBandCount(); ++j) { const auto r = host.crossoverSweep (j); key.push_back (r.first); key.push_back (r.second); }
    for (int b = 0; b < host.getBandCount(); ++b) key.push_back (host.isBandHeard (b) ? 1.0f : 0.0f);
    if (key == refreshKey) return;
    refreshKey = key;
    refresh();
}
void CrossoverDisplay::refresh()
{
    const int wanted = juce::jmax (0, host.getBandCount() - 1);
    if ((int) handles.size() != wanted)
    {
        endCrossoverGesture();
        endSlopeGesture();
        handles.clear();
        for (int i = 0; i < wanted; ++i)
        {
            handles.push_back (std::make_unique<Handle> (*this, i));
            addAndMakeVisible (*handles.back());
        }
    }
    addButton.setEnabled (host.getBandCount() < triad::maxBands);
    resized();
    repaint();
}
void CrossoverDisplay::layoutPills()
{
    // Readouts that would overlap are stacked on up to three rows.
    pillRows.assign (cuts.size(), 0);
    std::array<float, 3> rowRight { -1.0e9f, -1.0e9f, -1.0e9f };
    const auto plot = plotBounds();
    for (size_t i = 0; i < cuts.size(); ++i)
    {
        const auto left = juce::jlimit (plot.getX(), juce::jmax (plot.getX(), plot.getRight() - pillWidth), xForFrequency (cuts[i]) - pillWidth * 0.5f);
        int row = 0;
        while (row < 2 && left < rowRight[(size_t) row] + 4.0f) ++row;
        pillRows[i] = row;
        rowRight[(size_t) row] = left + pillWidth;
    }
}
float CrossoverDisplay::pillTop (int index) const
{
    const auto row = index >= 0 && index < (int) pillRows.size() ? pillRows[(size_t) index] : 0;
    return plotBounds().getBottom() - (splitterLook() ? 47.0f : 37.0f) - (float) row * 28.0f;   // (Triad's picture: over the frequencies)
}
void CrossoverDisplay::resized()
{
    addButton.setBounds (getWidth() - 96 - (int) meterWidth, 7, 78, 24);
    postButton.setBounds (addButton.getX() - 70, 7, 64, 24);
    preButton.setBounds (postButton.getX() - 64, 7, 58, 24);
    if (triad::stitch::enabled())   // words, close together over the picture's right end
    {
        const auto plot = plotBounds();
        addButton.setBounds ((int) plot.getRight() - 64, 4, 64, 26);
        postButton.setBounds (addButton.getX() - 52, 4, 50, 26);
        preButton.setBounds (postButton.getX() - 46, 4, 44, 26);
    }
    {
        const int x0 = getWidth() - 18 - (int) meterWidth + 12;
        liveButton.setBounds (x0 + 50, 6, 52, 20);
        const auto plot = plotBounds();
        meterTip.setBounds (x0 + 46, (int) plot.getY() - 12, 56, (int) plot.getHeight() + 40);
    }
    if (splitterLook())
    {
        // The picture the whole width; the words inside it, top right under the bands' names; the meters in a row under it.
        // (Thomas, 25 Dec: Pre / Post / + Band / Live under the picture on the left; In, Out, Lat and CPU as numbers on the right.)
        const int y = getHeight() - 30;
        if (host.hasChains())   // Triad's window (0.31.0, his 968 to 980): in large light words
        {
            int x = -2; for (auto* b : { &preButton, &postButton, &addButton, &liveButton }) { b->setLookAndFeel (&triad::stitch::largeWords()); const int wide = juce::roundToInt (juce::GlyphArrangement::getStringWidth (stitch::light (17.0f), b->getButtonText())) + 20; b->setBounds (x, y, wide, 26); x += wide + 14; }
        }
        else
        {
        preButton.setBounds (14, y, 44, 26);
        postButton.setBounds (preButton.getRight() + 6, y, 50, 26);
        addButton.setBounds (postButton.getRight() + 8, y, 64, 26);
        liveButton.setBounds (addButton.getRight() + 10, y, 44, 26);
        }
        meterTip.setBounds (wideMeterRow().toNearestInt());
    }
    cuts = host.effectiveCrossovers();
    sweeps.clear();
    for (int j = 0; j < (int) cuts.size(); ++j) sweeps.push_back (host.crossoverSweep (j));
    layoutPills();
    const auto plot = plotBounds();
    for (size_t i = 0; i < handles.size() && i < cuts.size(); ++i)
    {
        const auto f = cuts[i];
        const int half = triad::stitch::enabled() ? 20 : 12;   // Sound Stitch's fader cap is wider than the old dot
        handles[i]->setBounds (juce::roundToInt (xForFrequency (f)) - half, juce::roundToInt (plot.getY()), 2 * half, juce::roundToInt (plot.getHeight()) + 10);
        handles[i]->setDescription ("Crossover " + juce::String ((int) i + 1) + ": " + formatHz (f) + ", slope "
                                    + triad::slopeText (host.getCrossoverSlope ((int) i))
                                    + ". Drag left or right; left/right arrows adjust (Shift: finer). Drag the upper dot, or up/down arrows, for the slope.");
    }
    // The selected handle stays reachable even when two boundaries are close.
    if (activeHandle >= 0 && activeHandle < (int) handles.size()) handles[(size_t) activeHandle]->toFront (false);
}

// ---- Live spectrum --------------------------------------------------------------------------
void CrossoverDisplay::frame (double time)
{
    // Every frame of the screen, up to 120 a second while the computer keeps up (see FramePacer).
    const double dt = lastFrame > 0.0 ? juce::jlimit (0.0, 0.1, time - lastFrame) : 1.0 / 60.0;
    if (! pacer->due (lastFrame, time)) return;
    const FramePacer::Timed timed (*pacer);
    if (onFrame) onFrame (dt);
    updateSpectrum (dt);
    auto moving = plotBounds().withHeight (plotBounds().getHeight() + laneHeight());   // the lane's dots move too
    if (splitterLook() && ! dividersMove())
    {
        // Only as high as the sound reaches (0.25.0): nothing moves above it.
        const float top = moving.getBottom() - soundTop * (moving.getHeight() - 34.0f) - 4.0f;
        const float higher = juce::jmin (top, paintedTop);
        paintedTop = top;
        moving = moving.withTop (juce::jmax (moving.getY(), higher));
    }
    repaint (moving.toNearestInt().expanded (2));
    if (splitterLook()) repaint (wideMeterRow().toNearestInt().expanded (4)); else repaint (getWidth() - (int) meterWidth - 24, 0, (int) meterWidth + 24, getHeight());
}
void CrossoverDisplay::updateSpectrum (double dt)
{
    const float decayPerFrame = (float) (36.0 * dt);   // dB: -36 dB a second
    const auto writeIndex = host.getSpectrum().getWriteIndex();
    const bool fresh = writeIndex != lastWriteIndex;
    lastWriteIndex = writeIndex;
    const auto sampleRate = (float) host.getSampleRateForDisplay();
    const auto binHz = sampleRate / (float) fftSize;
    if (fresh && host.getSpectrum().read (samples.data(), fftSize))
    {
        for (size_t i = 0; i < (size_t) fftSize; ++i) bins[i] = { samples[i] * window[i], 0.0f };
        triad::fft (bins);
        if (splitterLook())
        {
            feed.take (bins, windowSum, binHz, 20.0, 20000.0);
        }
        for (size_t k = 1; k < levels.size(); ++k)
        {
            const auto magnitude = std::abs (bins[k]) * 2.0f / windowSum;
            // +3 dB/octave tilt around 1 kHz so typical music reads as roughly level.
            const auto db = 20.0f * std::log10 (magnitude + 1.0e-9f) + 3.0f * std::log2 (juce::jmax (1.0f, (float) k * binHz) / 1000.0f);
            levels[k] = juce::jmax (db, levels[k] - decayPerFrame);
        }
    }
    else
    {
        for (auto& l : levels) l -= decayPerFrame;
    }
    if (splitterLook())
    {
        // No new sound for a fifth of a second (the DAW has stopped): the picture sinks to the floor.
        feedSilence = fresh ? 0.0 : feedSilence + dt;
        if (feedSilence > 0.2) feed.silence();
        const float loudest = feed.move (dt);
        soundTop = loudest;
        spectrumVisible = loudest > 0.02f;
        return;
    }
    const auto plot = plotBounds();
    constexpr float floorDb = -84.0f, topDb = 6.0f;
    auto yFor = [&] (float db) { return juce::jmap (juce::jlimit (floorDb, topDb, db), floorDb, topDb, plot.getBottom(), plot.getY() + 26.0f); };
    auto levelAt = [&] (float binPosition)
    {
        const auto k = juce::jlimit (1.0f, (float) levels.size() - 2.0f, binPosition);
        const auto i = (size_t) k;
        return juce::jmap (k - (float) i, levels[i], levels[i + 1]);
    };
    spectrumLine.clear();
    spectrumFill.clear();
    spectrumVisible = false;
    spectrumFill.startNewSubPath (plot.getX(), plot.getBottom());
    for (float x = plot.getX(); x <= plot.getRight() + 0.5f; x += 2.0f)
    {
        const auto k0 = frequencyForX (x - 1.0f) / binHz, k1 = frequencyForX (x + 1.0f) / binHz;
        float db;
        if (k1 - k0 < 1.0f) db = levelAt (0.5f * (k0 + k1));
        else
        {
            db = -200.0f;
            for (auto k = (size_t) juce::jmax (1.0f, k0); k <= (size_t) k1 && k < levels.size(); ++k) db = juce::jmax (db, levels[k]);
        }
        spectrumVisible |= db > floorDb + 3.0f;
        const auto y = yFor (db);
        if (spectrumLine.isEmpty()) spectrumLine.startNewSubPath (x, y); else spectrumLine.lineTo (x, y);
        spectrumFill.lineTo (x, y);
    }
    spectrumFill.lineTo (plot.getRight(), plot.getBottom());
    spectrumFill.closeSubPath();
}
juce::Colour CrossoverDisplay::pictureColour (int band) const
{
    if (splitterColours != 1) return bandColour (band);
    // Sound Stitch's bands: its accent, turned a little towards blue for the lowest and pink for the highest.
    const int count = juce::jmax (2, host.getBandCount());
    const float t = (float) band / (float) (count - 1) * 2.0f - 1.0f;   // -1 .. 1
    const auto c = stitch::accent();
    return c.withRotatedHue (0.115f * t).brighter (t < 0.0f ? 0.05f * -t : 0.12f * t);
}

// The parts that only change when the bands do (background, band curves, band labels, grid) are drawn
// once into an image at the screen's pixel scale; each frame then only draws the spectrum, labels and meters.
void CrossoverDisplay::paintStaticLayer (juce::Graphics& g)
{
    const auto plot = plotBounds();
    const int count = host.getBandCount();
    std::vector<float> xs { plot.getX() };
    for (auto c : cuts) xs.push_back (xForFrequency (c));
    xs.push_back (plot.getRight());
    const bool stitchLook = triad::stitch::enabled();
    std::optional<juce::Graphics::ScopedSaveState> clip;
    if (stitchLook)
    {
        // Sound Stitch's look: no panel and no heading; the picture (spectrum, bands) in a dark box with round corners.
        const auto box = pictureBox();
        g.setColour (stitch::display());
        g.fillRoundedRectangle (box, stitch::displayCorner);
        clip.emplace (g);
        juce::Path round;
        round.addRoundedRectangle (box, stitch::displayCorner);
        g.reduceClipRegion (round);
    }
    else
    {
        g.setColour (currentPalette.grid); g.fillRoundedRectangle (getLocalBounds().toFloat(), 7.0f);
        g.setColour (currentPalette.softText); g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.drawText ("BAND CROSSOVERS", 18, 8, 175, 23, juce::Justification::centredLeft);
        g.setFont (juce::FontOptions (11.0f)); g.setColour (currentPalette.faintText);
        g.drawFittedText ("Drag a divider  /  Upper dot: slope  /  Double-click: add a band  /  Right-click: menu",
                          juce::Rectangle<int> (200, 8, juce::jmax (40, getWidth() - 96 - (int) meterWidth - 134 - 8 - 200), 23),
                          juce::Justification::centredRight, 1, 0.8f);
    }
    paintBandCurves (g);
    const bool splitter = splitterLook(); const auto movingNow = movingBands();
    for (int i = 0; i < count && i + 1 < (int) xs.size(); ++i)
    {
        const bool heard = host.isBandHeard (i);
        const auto colour = heard ? bandColour (i) : currentPalette.faintText.withAlpha (0.6f);
        const auto width = xs[(size_t) i + 1] - xs[(size_t) i];
        if (splitter)
        {
            // Sound Stitch's splitter: the band's name over its middle, no line under it.
            if (width > 26.0f && ! (oneLine() && ghostMovement && std::find (movingNow.begin(), movingNow.end(), i) != movingNow.end()))   // (a moving band's number slides: paintOneLine)
            {
                g.setColour (heard ? pictureColour (i).brighter (0.2f) : colour); g.setFont (stitch::body (14.0f, true));
                g.drawText (width > 70.0f ? "Band " + juce::String (i + 1) : juce::String (i + 1),
                            juce::Rectangle<float> (width, 22.0f).withCentre ({ xs[(size_t) i] + width * 0.5f, plot.getY() + 14.0f }),
                            juce::Justification::centred, false);
            }
            continue;
        }
        g.setColour (colour.withAlpha (heard ? 0.8f : 0.5f));
        g.fillRect (xs[(size_t) i], plot.getBottom() - 2.0f, xs[(size_t) i + 1] - xs[(size_t) i], 3.0f);
        if (width > 26.0f && stitchLook)
        {
            g.setColour (colour); g.setFont (stitch::body (12.5f, true));
            g.drawText (width > 70.0f ? "Band " + juce::String (i + 1) : juce::String (i + 1),
                        juce::Rectangle<float> (xs[(size_t) i] + 10.0f, plot.getY() + 6.0f, width - 14.0f, 20.0f), juce::Justification::centredLeft, false);
        }
        else if (width > 26.0f)
        {
            g.setColour (colour); g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
            g.drawText (width > 78.0f ? "BAND " + juce::String (i + 1) : juce::String (i + 1),
                        juce::Rectangle<float> (xs[(size_t) i] + 8.0f, plot.getY() + 6.0f, width - 12.0f, 20.0f), juce::Justification::centredLeft);
        }
    }
    // Where LFOs take each divider (0.18.0): a faint light across its sweep with thin lines at its ends, and the
    // LFO's wave on a small tag beside the divider's slope dot.
    for (int j = 0; j < (int) sweeps.size() && j + 1 < (int) xs.size(); ++j)
    {
        const auto [low, high] = sweeps[(size_t) j];
        if (high <= 0.0f) continue;
        const float x1 = xForFrequency (low), x2 = juce::jmax (x1 + 2.0f, xForFrequency (high));
        // In the colour of the band whose LFO moves it (the band above, when only its low edge moves).
        const bool fromBelow = host.edgeLfo (j, 1) >= 0 || host.edgeLfo (j, 2) >= 0 || host.edgeLfo (j, 3) >= 0;
        const auto colour = bandColour (fromBelow ? j : j + 1);
        const float top = plot.getY() + 29.0f;
        g.setColour (colour.withAlpha (0.45f));
        const float dash[] { 2.0f, 4.0f };
        if (! oneLine()) for (float x : { x1, x2 }) g.drawDashedLine (juce::Line<float> (x, top, x, plot.getBottom()), dash, 2, 1.0f);
        const float y = slopeY (host.getCrossoverSlope (j));
        const auto tag = juce::Rectangle<float> (xs[(size_t) j + 1] - 38.0f, y - 7.5f, 24.0f, 15.0f);
        if (! triad::stitch::enabled()) { g.setColour (currentPalette.grid.withAlpha (0.92f)); g.fillRoundedRectangle (tag, 4.5f); g.setColour (colour.withAlpha (0.6f)); g.drawRoundedRectangle (tag.reduced (0.5f), 4.5f, 1.0f); }   // (no box round a sign)
        IconButton::drawIcon (g, IconButton::Icon::lfo, tag.reduced (5.0f, 4.0f), colour);
    }
    // The lane under the spectrum (design, Thomas): each moved divider's range as a line with end caps, in the colour of
    // the band whose LFO moves it, with its two frequencies; overlapping ranges take a second row. 0.21.0 (Thomas: "make
    // that slightly more visible and clickable"): a thicker line, and caps to grab (drag them to change the range).
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    if (! oneLine()) for (const auto& lane : laneRanges())
    {
        const int j = lane.divider;
        const bool fromBelow = host.edgeLfo (j, 1) >= 0 || host.edgeLfo (j, 2) >= 0 || host.edgeLfo (j, 3) >= 0;
        const auto colour = bandColour (fromBelow ? j : j + 1);
        const float x1 = lane.x1, x2 = lane.x2, y = lane.y;
        g.setColour (colour.withAlpha (0.22f));
        g.fillRoundedRectangle (juce::Rectangle<float> (x1, y - 4.0f, x2 - x1, 8.0f), 4.0f);   // a soft glow under the line
        g.setColour (colour.withAlpha (0.95f));
        g.fillRoundedRectangle (juce::Rectangle<float> (x1, y - 1.75f, x2 - x1, 3.5f), 1.75f);
        for (float x : { x1, x2 })
        {
            const auto cap = juce::Rectangle<float> (6.0f, 15.0f).withCentre ({ x, y });
            g.setColour (colour); g.fillRoundedRectangle (cap, 3.0f);
            g.setColour (currentPalette.grid.withAlpha (0.9f)); g.fillRoundedRectangle (cap.reduced (2.0f, 4.0f), 1.0f);   // a grip
        }
        paintLaneLabel (g, lane);
    }
    g.setColour (currentPalette.gridLines.withAlpha (splitter ? 0.05f : 0.07f));
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        if (f < host.nyquistFrequency()) g.drawVerticalLine (juce::roundToInt (xForFrequency (f)), plot.getY() + 29.0f, plot.getBottom());
    for (int row = 1; row <= 3 && ! splitter; ++row)
        g.drawHorizontalLine (juce::roundToInt (plot.getY() + plot.getHeight() * (float) row / 4.0f), plot.getX(), plot.getRight());
    if (splitter)
    {
        clip.reset();   // (the frequencies: paintFrequencies, over the sound)
        return;
    }
    g.setFont (juce::FontOptions (10.0f)); g.setColour (currentPalette.faintText);
    if (stitchLook) { clip.reset(); g.setFont (stitch::body (10.0f)); g.setColour (triad::stitch::quiet (0.38f)); }
    for (float f : { 100.0f, 1000.0f, 10000.0f })
        if (f < host.nyquistFrequency() * 0.8f)
            g.drawText (formatHz (f), juce::Rectangle<float> (xForFrequency (f) - 35, plot.getBottom() + laneHeight() + 12.0f, 70, 16), juce::Justification::centred);
    g.drawText ("20 Hz", juce::Rectangle<float> (plot.getX(), plot.getBottom() + laneHeight() + 12.0f, 65, 16), juce::Justification::centredLeft);
    g.drawText (formatHz (host.nyquistFrequency()), juce::Rectangle<float> (plot.getRight() - 90, plot.getBottom() + laneHeight() + 12.0f, 90, 16), juce::Justification::centredRight);
}
void CrossoverDisplay::updateShares()
{
    const auto plot = plotBounds();
    const int count = host.getBandCount();
    const double sr = host.getSampleRateForDisplay();
    std::vector<float> key { (float) count, plot.getX(), plot.getWidth(), (float) sr };
    key.insert (key.end(), cuts.begin(), cuts.end());
    for (int j = 0; j + 1 < count; ++j) key.push_back ((float) host.getCrossoverSlope (j));
    if (key == shareKey) return;
    shareKey = key;
    bandShares.assign ((size_t) count, {});
    feedX.clear();
    for (int i = 0; i < feedPoints; ++i)
    {
        const float f = (float) (20.0 * std::pow (1000.0, (double) i / (feedPoints - 1)));
        if (f > host.nyquistFrequency()) break;
        feedX.push_back (xForFrequency (f));
        for (int b = 0; b < count; ++b)
        {
            float share = 1.0f;
            if (b > 0 && b - 1 < (int) cuts.size()) share *= triad::CrossoverFilter::highMagnitude (host.getCrossoverSlope (b - 1), f, cuts[(size_t) b - 1], sr);
            if (b < (int) cuts.size()) share *= triad::CrossoverFilter::lowMagnitude (host.getCrossoverSlope (b), f, cuts[(size_t) b], sr);
            bandShares[(size_t) b].push_back (std::pow (juce::jlimit (0.0f, 1.0f, share), 0.35f));
        }
    }
}
void CrossoverDisplay::paintFrequencies (juce::Graphics& g)
{
    // Inside the bands, along the floor (0.25.0, Thomas); not where a divider stands (its tag says where it is).
    const auto plot = plotBounds();
    g.setFont (stitch::body (11.0f));
    for (auto [f, t] : std::initializer_list<std::pair<float, const char*>> { { 50.0f, "50" }, { 100.0f, "100" }, { 200.0f, "200" }, { 500.0f, "500" }, { 1000.0f, "1 kHz" }, { 2000.0f, "2 kHz" }, { 5000.0f, "5 kHz" }, { 10000.0f, "10 kHz" } })
    {
        if (f >= host.nyquistFrequency() * 0.8f) continue;
        const float x = xForFrequency (f);
        float nearest = 1000.0f;
        for (auto c : cuts) nearest = juce::jmin (nearest, std::abs (xForFrequency (c) - x));
        if (nearest < 30.0f) continue;
        g.setColour (triad::stitch::quiet (0.72f));
        g.drawText (t, juce::Rectangle<float> (60.0f, 16.0f).withCentre ({ x, plot.getBottom() - 13.0f }), juce::Justification::centred, false);
    }
}
void CrossoverDisplay::paint (juce::Graphics& g)
{
    const FramePacer::Timed timed (*pacer);
    // Bands that went or came since the last frame (undo, a preset, the DAW): the dividers as they are now, before anything is drawn from them.
    if ((int) cuts.size() != juce::jmax (0, host.getBandCount() - 1)) { cuts = host.effectiveCrossovers(); sweeps.clear(); for (int j = 0; j < (int) cuts.size(); ++j) sweeps.push_back (host.crossoverSweep (j)); }
    const auto plot = plotBounds();
    const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    std::vector<float> key { (float) getWidth(), (float) getHeight(), scale, (float) host.getBandCount(), (float) activeSlope,
                             host.nyquistFrequency(), (float) host.getSampleRateForDisplay(), (float) themeGeneration, (float) splitterColours };
    key.insert (key.end(), cuts.begin(), cuts.end());
    for (int j = 0; j + 1 < host.getBandCount(); ++j) key.push_back ((float) host.getCrossoverSlope (j));
    for (const auto& r : sweeps) { key.push_back (r.first); key.push_back (r.second); }
    for (int b = 0; b < host.getBandCount(); ++b) key.push_back (host.isBandHeard (b) ? 1.0f : 0.0f);
    key.push_back (ghostMovement ? 1.0f : 0.0f); for (int b : movingBands()) key.push_back ((float) b);
    if (key != staticKey || ! staticLayer.isValid())
    {
        staticKey = key;
        ++staticRenders;
        staticLayer = juce::Image (juce::Image::ARGB, juce::jmax (1, juce::roundToInt ((float) getWidth() * scale)),
                                   juce::jmax (1, juce::roundToInt ((float) getHeight() * scale)), true);
        juce::Graphics layer (staticLayer);
        layer.addTransform (juce::AffineTransform::scale (scale));
        paintStaticLayer (layer);
    }
    drawPixelExact (g, staticLayer, scale);
    const bool splitter = splitterLook();
    if (spectrumVisible && splitter)
    {
        // Sound Stitch's splitter (FxViews.cpp, SplitView::paint): each band's share of the sound in the band's colour
        // (as loud as its filters let it through), a fill fading down and a bright line where the band has the sound.
        const int count = host.getBandCount();
        updateShares();
        const float bottom = plot.getBottom() - 1.0f, height = bottom - (plot.getY() + 34.0f);
        for (int b = 0; b < count; ++b)
        {
            const bool heard = host.isBandHeard (b);
            const auto colour = heard ? pictureColour (b).brighter (0.15f) : currentPalette.faintText.withAlpha (0.4f);
            const auto& shares = bandShares[(size_t) b];
            const auto& sound = feed.line();
            std::vector<juce::Point<float>> line; std::vector<char> inked; line.reserve (shares.size() + 1); inked.reserve (shares.size() + 1);
            for (int i = 0; i < (int) shares.size(); ++i)
            {
                const float share = shares[(size_t) i];
                line.push_back ({ feedX[(size_t) i], bottom - sound[(size_t) i] * share * height * 0.96f });
                inked.push_back (share > 0.374f ? 1 : 0);   // (0.06 of the sound)
            }
            if (! line.empty() && line.back().x < plot.getRight()) { line.push_back ({ plot.getRight(), line.back().y }); inked.push_back (inked.back()); }   // (20 kHz to the end of the picture: level)
            // The louder, the brighter (0.26.0, as Sound Stitch's V15): from quiet, darker than before, over the middle to loud, where its line goes towards white.
            float top = 0.0f; for (int i = 0; i < (int) shares.size(); ++i) top = juce::jmax (top, sound[(size_t) i] * shares[(size_t) i]); const float light = heard ? soundLight (top) : 1.0f; const auto ink = light > 1.0f ? colour.interpolatedWith (juce::Colours::white, (light - 1.0f) * 0.9f) : colour;
            drawSoundLine (g, this, line, inked, bottom, juce::ColourGradient (ink.withMultipliedAlpha (heard ? juce::jmin (0.85f, 0.62f * light) : 0.3f), 0.0f, bottom - height,
                                                                              colour.withMultipliedAlpha (heard ? 0.16f * light : 0.06f), 0.0f, bottom, false),
                           ink.withMultipliedAlpha (heard ? juce::jmin (1.0f, 0.95f * light) : 0.4f), 1.3f);
        }
    }
    if (splitter) paintFrequencies (g);
    if (spectrumVisible && ! splitter)
    {
        // While a band is muted or another soloed, each band's stretch of the spectrum is drawn in its own colour when
        // it is heard and in grey when it is not; otherwise the spectrum is drawn as one.
        const int count = host.getBandCount();
        bool anySilent = false;
        for (int b = 0; b < count; ++b) anySilent = anySilent || ! host.isBandHeard (b);
        const auto drawSpectrum = [&] (juce::Colour colour, float strength)
        {
            g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.19f * strength), 0.0f, plot.getY() + 26.0f,
                                                     colour.withAlpha (0.024f * strength), 0.0f, plot.getBottom(), false));
            g.fillPath (spectrumFill);
            g.setColour (colour.withAlpha (juce::jmin (1.0f, 0.72f * strength)));
            g.strokePath (spectrumLine, juce::PathStrokeType (1.3f));
        };
        // Ghost movement (0.19.0): the band an LFO moves lights up the spectrum where it is right now, the rest dimmed.
        const auto movingBands = ghostMovement ? this->movingBands() : std::vector<int>();
        // A band lit in its colour fades out as its slopes do (0.20.0, Thomas: "visually be sloped"), where it is as
        // heard (with Ghost movement) or as set.
        const auto litCuts = ghostMovement ? host.heardCrossovers() : cuts;
        const auto drawLit = [&] (int b)
        {
            const auto colour = bandColour (b).brighter (0.2f);
            g.setGradientFill (litGradient (b, litCuts, colour, 0.3f));
            g.fillPath (spectrumFill);
            g.setGradientFill (litGradient (b, litCuts, colour, 1.0f));
            g.strokePath (spectrumLine, juce::PathStrokeType (1.3f));
        };
        if (anySilent)
        {
            drawSpectrum (currentPalette.faintText, 0.45f);   // MUTE / SOLO: the heard bands lit, the rest grey
            for (int b = 0; b < count; ++b) if (host.isBandHeard (b)) drawLit (b);
        }
        else if (! movingBands.empty())
        {
            drawSpectrum (currentPalette.faintText, 0.5f);    // the rest unlit, as with SOLO
            for (int b : movingBands) drawLit (b);
        }
        else
            drawSpectrum (currentPalette.spectrum, 1.0f);
        if (anySilent || ! movingBands.empty())
        {
            // As the plain spectrum, fainter towards the bottom.
            g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.0f), 0.0f, plot.getY() + 26.0f,
                                                     juce::Colours::black.withAlpha (0.3f), 0.0f, plot.getBottom(), false));
            g.fillPath (spectrumFill);
        }
    }
    if (ghostMovement) paintGhost (g, host.heardCrossovers());
    // The range end under the mouse, or being dragged: larger and lit; while dragged, where it is.
    if (const auto end = laneDrag.divider >= 0 ? laneDrag : laneHover; end.divider >= 0)
    {
        const auto at = laneEndPosition (end);
        if (at.x > 0.0f)
        {
            const bool fromBelow = host.edgeLfo (end.divider, 1) >= 0 || host.edgeLfo (end.divider, 2) >= 0 || host.edgeLfo (end.divider, 3) >= 0;
            const auto colour = bandColour (fromBelow ? end.divider : end.divider + 1);
            const bool one = oneLine(); const auto cap = juce::Rectangle<float> (one ? 6.0f : 9.0f, one ? 13.0f : 19.0f).withCentre (at);
            g.setColour (colour.withAlpha (0.35f)); g.fillRoundedRectangle (cap.expanded (3.0f), 6.0f);
            g.setColour (currentPalette.text); g.fillRoundedRectangle (cap, 4.0f);
            g.setColour (colour); g.drawRoundedRectangle (cap.reduced (0.75f), 4.0f, 1.5f);
            if ((laneDrag.divider >= 0 || one) && end.divider < (int) sweeps.size())
            {
                const auto range = sweeps[(size_t) end.divider];
                const auto text = formatHz (end.high ? range.second : range.first);
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                const float w = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), text) + 16.0f;
                const auto tag = juce::Rectangle<float> (w, 20.0f).withCentre ({ juce::jlimit (plot.getX() + w * 0.5f, plot.getRight() - w * 0.5f, at.x), one ? at.y + 24.0f : plot.getBottom() - 16.0f });
                g.setColour (currentPalette.pill.withAlpha (0.96f)); g.fillRoundedRectangle (tag, 4.0f);
                g.setColour (colour); g.drawRoundedRectangle (tag.reduced (0.5f), 4.0f, 1.0f);
                g.setColour (currentPalette.text); g.drawText (text, tag, juce::Justification::centred);
            }
        }
    }
    const auto pills = pillRects();
    for (size_t i = 0; i < cuts.size() && i < pills.size() && splitter; ++i)
    {
        // Sound Stitch's splitter: the frequency on a dark tag over the divider's dot.
        const auto tag = juce::Rectangle<float> (70.0f, 22.0f).withCentre (pills[i].getCentre());
        g.setColour (juce::Colour (0xf0101014)); g.fillRoundedRectangle (tag, 6.0f);
        g.setColour (activeHandle == (int) i ? bandColour ((int) i).brighter (0.3f) : triad::stitch::quiet (0.95f));
        g.setFont (stitch::body (12.5f, true));
        g.drawText (formatHz (cuts[i]), tag, juce::Justification::centred, false);
    }
    for (size_t i = 0; i < cuts.size() && i < pills.size() && triad::stitch::enabled() && ! splitter; ++i)
    {
        // The frequency as a word (no box): white, in the band's colour while its divider is held.
        g.setColour (activeHandle == (int) i ? bandColour ((int) i) : triad::stitch::quiet (0.92f));
        g.setFont (stitch::body (12.5f, true));
        g.drawText (formatHz (cuts[i]), pills[i], juce::Justification::centred, false);
    }
    for (size_t i = 0; i < cuts.size() && i < pills.size() && ! triad::stitch::enabled(); ++i)
    {
        g.setColour (currentPalette.pill.withAlpha (0.94f)); g.fillRoundedRectangle (pills[i], 4.0f);
        g.setColour (activeHandle == (int) i ? bandColour ((int) i) : currentPalette.text);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (formatHz (cuts[i]), pills[i], juce::Justification::centred);
    }
    paintSlopeReadouts (g);
    paintMeters (g);
}
std::vector<juce::Rectangle<float>> CrossoverDisplay::pillRects() const
{
    const auto plot = plotBounds();
    std::vector<juce::Rectangle<float>> rects;
    for (size_t i = 0; i < cuts.size(); ++i)
    {
        const auto x = juce::jlimit (plot.getX(), juce::jmax (plot.getX(), plot.getRight() - pillWidth), xForFrequency (cuts[i]) - pillWidth * 0.5f);
        rects.push_back ({ x, pillTop ((int) i), pillWidth, 24.0f });
    }
    return rects;
}

// ---- Handles --------------------------------------------------------------------------------
CrossoverDisplay::Handle::Handle (CrossoverDisplay& display, int which) : owner (display), index (which)
{
    setTitle ("Crossover " + juce::String (which + 1));
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    stitch::setHint (*this, "Drag to move the split");
}
void CrossoverDisplay::Handle::paint (juce::Graphics& g)
{
    const bool highlighted = isMouseOverOrDragging() || hasKeyboardFocus (false) || owner.activeHandle == index;
    const float centre = (float) getWidth() * 0.5f, bottom = (float) getHeight() - 10.0f;
    if (splitterLook())
    {
        // Sound Stitch's splitter: a fine dashed white line, a white dot on the floor (larger in hand), the slope ring
        // (up for soft, down for hard: drag it, and the curves follow).
        const float floorY = owner.plotBounds().getBottom() - 1.0f - (float) getY();
        const float slope = owner.slopeY (owner.host.getCrossoverSlope (index)) - (float) getY();
        const bool slopeActive = owner.activeSlope == index || draggingSlope;
        const float big = highlighted ? 1.5f : 0.0f;
        g.setColour (juce::Colours::white.withAlpha (highlighted ? 0.85f : 0.55f));
        // The line stops at every frequency tag it would run through (its own and a near neighbour's).
        std::vector<juce::Range<float>> gaps;
        for (const auto& pill : owner.pillRects())
        {
            const auto tag = juce::Rectangle<float> (70.0f, 22.0f).withCentre (pill.getCentre()).translated (-(float) getX(), -(float) getY());
            if (centre >= tag.getX() - 1.0f && centre <= tag.getRight() + 1.0f) gaps.push_back ({ tag.getY() - 5.6f, tag.getBottom() + 2.0f });
        }
        for (float y = 34.0f; y < floorY; y += 7.0f)
            if (std::none_of (gaps.begin(), gaps.end(), [y] (const auto& gap) { return gap.contains (y); })) g.fillRect (centre - 0.65f, y, 1.3f, 3.6f);
        g.setColour (juce::Colours::white);
        g.fillEllipse (juce::Rectangle<float> (12.0f + big * 2.0f, 12.0f + big * 2.0f).withCentre ({ centre, floorY }));
        g.setColour (slopeActive ? bandColour (index).brighter (0.3f) : juce::Colours::white);
        g.drawEllipse (centre - 5.0f, slope - 5.0f, 10.0f, 10.0f, 2.0f);
        g.setColour (juce::Colour (0xff0b0b0e));
        g.fillEllipse (centre - 3.6f, slope - 3.6f, 7.2f, 7.2f);
        if (slopeActive) { g.setColour (bandColour (index)); g.fillEllipse (centre - 2.0f, slope - 2.0f, 4.0f, 4.0f); }
        return;
    }
    const float dash[] { 4.0f, 5.0f };
    const auto colour = bandColour (index);
    g.setColour (highlighted ? colour : currentPalette.softText);
    // The dashed line stops at every frequency pill and slope readout it would run through (its own and
    // those of nearby dividers), so their text stays clean.
    {
        std::vector<juce::Range<float>> gaps;
        const float x = (float) getX() + centre;
        auto covers = [&] (juce::Rectangle<float> r)
        {
            if (x >= r.getX() - 1.0f && x <= r.getRight() + 1.0f) gaps.push_back ({ r.getY() - 3.0f - (float) getY(), r.getBottom() + 3.0f - (float) getY() });
        };
        for (const auto& r : owner.pillRects()) covers (r);
        for (int i = 0; i < (int) owner.cuts.size(); ++i) if (i != index) covers (owner.slopeReadoutBounds (i));
        std::sort (gaps.begin(), gaps.end(), [] (auto a, auto b) { return a.getStart() < b.getStart(); });
        float from = 0.0f;
        const float to = bottom - 7.0f;
        for (const auto& gap : gaps)
        {
            if (gap.getStart() > from) g.drawDashedLine (juce::Line<float> (centre, from, centre, juce::jmin (to, gap.getStart())), dash, 2, highlighted ? 2.0f : 1.5f);
            from = juce::jmax (from, gap.getEnd());
            if (from >= to) break;
        }
        if (from < to) g.drawDashedLine (juce::Line<float> (centre, from, centre, to), dash, 2, highlighted ? 2.0f : 1.5f);
    }
    if (triad::stitch::enabled())
    {
        // Sound Stitch's fader cap on the band line: it grows a little under the mouse.
        stitch::drawFaderCap (g, { centre, bottom }, 0.72f, highlighted ? 1.0f : 0.0f);
    }
    else
    {
        g.setColour (currentPalette.grid); g.fillEllipse (centre - 8, bottom - 8, 16, 16);
        g.setColour (highlighted ? colour : currentPalette.text);
        g.fillEllipse (centre - 5.5f, bottom - 5.5f, 11, 11);
    }

    if (hasKeyboardFocus (false)) g.drawEllipse (centre - 9, bottom - 9, 18, 18, 1.0f);
    // The slope dot: a ring, up for soft, down for hard.
    const float slope = owner.slopeY (owner.host.getCrossoverSlope (index)) - (float) getY();
    const bool slopeActive = owner.activeSlope == index || draggingSlope;
    g.setColour (currentPalette.grid); g.fillEllipse (centre - 8, slope - 8, 16, 16);
    g.setColour (slopeActive || highlighted ? colour : currentPalette.text);
    g.drawEllipse (centre - 5.0f, slope - 5.0f, 10.0f, 10.0f, 2.2f);
    if (slopeActive) g.fillEllipse (centre - 2.5f, slope - 2.5f, 5.0f, 5.0f);
}
bool CrossoverDisplay::Handle::isOverSlopeDot (juce::Point<float> local) const
{
    const float slope = owner.slopeY (owner.host.getCrossoverSlope (index)) - (float) getY();
    return local.getDistanceFrom ({ (float) getWidth() * 0.5f, slope }) < 10.0f;
}
void CrossoverDisplay::Handle::mouseMove (const juce::MouseEvent& event)
{
    const bool slope = isOverSlopeDot (event.position);
    setMouseCursor (slope ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::LeftRightResizeCursor);
    stitch::setHint (*this, slope ? "Drag: soft or steep" : owner.frequencyTagAt (event.getEventRelativeTo (&owner).position) >= 0 ? "Drag, right-click to type" : "Drag to move the split");
}
bool CrossoverDisplay::Handle::hitTest (int x, int y)
{
    if (! getLocalBounds().contains (x, y)) return false;
    // The ends of the ranges on the lane are the panel's (0.21.0: dragged to change where an LFO takes a divider).
    if (owner.laneEndAt (getPosition().toFloat() + juce::Point<float> ((float) x, (float) y)).divider >= 0) return false;
    // Overlapping hit areas go to the nearest divider, so no handle is ever unreachable.
    const float position = (float) (getX() + x);
    int nearest = -1;
    float best = 1.0e9f;
    for (size_t i = 0; i < owner.cuts.size(); ++i)
    {
        const auto distance = std::abs (position - owner.xForFrequency (owner.cuts[i]));
        if (distance < best) { best = distance; nearest = (int) i; }
    }
    return nearest == index;
}
void CrossoverDisplay::Handle::mouseDown (const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu())
    {
        if (const int tag = owner.frequencyTagAt (event.getEventRelativeTo (&owner).position); tag >= 0) owner.typeFrequency (tag); else owner.showCrossoverMenu (index);
        return;
    }
    if (! event.mods.isLeftButtonDown()) return;
    if (isOverSlopeDot (event.position))
    {
        draggingSlope = true;
        slopeGrabY = event.getEventRelativeTo (&owner).position.y;
        slopeGrabOrder = owner.host.getCrossoverSlope (index);
        owner.beginSlopeGesture (index);
        return;
    }
    const auto current = owner.host.effectiveCrossovers();
    if (index >= (int) current.size()) return;
    grabOffset = owner.xForFrequency (current[(size_t) index]) - event.getEventRelativeTo (&owner).position.x;
    owner.beginCrossoverGesture (index);
}
void CrossoverDisplay::Handle::mouseDrag (const juce::MouseEvent& event)
{
    if (draggingSlope)
    {
        // Every slopeDragStep pixels of mouse travel is one slope step (6 dB/oct); down is harder. (The
        // dot's own track is shorter, so 6 to 96 dB/oct stays easy to set precisely.)
        const float moved = event.getEventRelativeTo (&owner).position.y - slopeGrabY;
        owner.dragSlopeTo (slopeGrabOrder + juce::roundToInt (moved / slopeDragStep));
        return;
    }
    if (owner.activeHandle == index) owner.dragCrossoverTo (event.getEventRelativeTo (&owner).position.x + grabOffset);
}
void CrossoverDisplay::Handle::mouseUp (const juce::MouseEvent&)
{
    if (draggingSlope) { draggingSlope = false; owner.endSlopeGesture(); return; }
    owner.endCrossoverGesture();
}
void CrossoverDisplay::Handle::mouseDoubleClick (const juce::MouseEvent& event)
{
    if (! event.mods.isLeftButtonDown()) return;
    if (isOverSlopeDot (event.position)) owner.setSlope (index, triad::CrossoverFilter::defaultOrder);   // back to 24 dB/oct
    else owner.setCrossoverValue (index, triad::defaultCrossover (index, owner.host.getBandCount()));
}
bool CrossoverDisplay::Handle::keyPressed (const juce::KeyPress& key)
{
    // Up / down: softer / harder slope.
    if (key.getKeyCode() == juce::KeyPress::upKey || key.getKeyCode() == juce::KeyPress::downKey)
    {
        owner.setSlope (index, owner.host.getCrossoverSlope (index) + (key.getKeyCode() == juce::KeyPress::upKey ? -1 : 1));
        return true;
    }
    const bool left = key.getKeyCode() == juce::KeyPress::leftKey;
    if (! left && key.getKeyCode() != juce::KeyPress::rightKey) return false;
    const auto current = owner.host.effectiveCrossovers();
    if (index >= (int) current.size()) return false;
    const float step = (key.getModifiers().isShiftDown() ? 1.0f / 120.0f : 1.0f / 12.0f) * (left ? -1.0f : 1.0f);
    owner.setCrossoverValue (index, current[(size_t) index] * std::pow (2.0f, step));
    return true;
}
