#include "MatrixPage.h"
#include "TriadSigns.h"
#include "Stitch/WasClick.h"

using namespace triad::ui;
using triad::stitch::quiet;

namespace
{
constexpr int panelGap = 16, rowHeight = 32, listHeight = 262, titleHeight = 38;
juce::String sentence (const juce::String& s) { return s.isEmpty() ? s : s.substring (0, 1) + s.substring (1).toLowerCase(); }
}

// ---- A route in the list ---------------------------------------------------------------------------------------
RouteItem::RouteItem (MatrixPage& m, TriadProcessor& p, int b, int r, juce::Colour c) : page (m), processor (p), band (b), route (r), colour (c)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    stitch::setHint (*this, "Choose, double-click to draw");
    update();
}
void RouteItem::update()
{
    const auto next = processor.getRouteInfo (band, route);
    const bool changed = ! shown || ! juce::exactlyEqual (next.amount, info.amount) || next.muted != info.muted || next.invert != info.invert
                         || next.sourceName != info.sourceName || next.destinationName != info.destinationName;
    info = next;
    shown = true;
    if (changed) repaint();
}
void RouteItem::paint (juce::Graphics& g)
{
    // Sound Stitch's effect list: the on / off dot, the LFO's wave and name, where it goes and how much (quiet), the grip.
    const float h = (float) getHeight(), y = h * 0.5f, w = (float) getWidth();
    const bool on = ! info.muted, chosen = page.getSelectedBand() == band && page.getSelectedRoute() == route, over = isMouseOver (true);
    const float dim = on ? 1.0f : 0.45f;
    triad::ui::drawOnLight (g, { 17.0f, y }, colour, on);
    const auto ink = (chosen ? colour.brighter (0.35f) : quiet (over ? 1.0f : 0.9f)).withMultipliedAlpha (dim);
    IconButton::drawIcon (g, IconButton::Icon::lfo, { 32.0f, y - 4.5f, 16.0f, 9.0f }, ink);
    triad::stitch::drawLitName (g, triad::stitch::lightOf (*this), { 56.0f, 0.0f, 70.0f, h }, info.sourceName, stitch::body (14.0f), ink, colour);
    g.setColour (quiet (0.45f).withMultipliedAlpha (dim));
    g.setFont (stitch::body (11.5f));
    const auto amountText = juce::String (juce::roundToInt (info.amount * 100.0f)) + "%" + (info.invert ? juce::String (" inv") : juce::String());
    g.drawText (amountText, juce::Rectangle<float> (w - 82.0f, 0.0f, 56.0f, h), juce::Justification::centredRight, false);
    g.drawFittedText (sentence (info.destinationName), juce::Rectangle<float> (124.0f, 0.0f, w - 82.0f - 130.0f, h).toNearestInt(), juce::Justification::centredRight, 1, 0.85f);
    triad::stitch::drawGrip (g, { w - 12.0f, y }, quiet (over ? 0.8f : 0.4f));
}
void RouteItem::mouseMove (const juce::MouseEvent& e) { stitch::setHint (*this, e.position.x < 30.0f ? "On or off" : "Choose, double-click to draw"); }
void RouteItem::mouseUp (const juce::MouseEvent& e)
{
    if (! ::triad::wasClick (e)) return;
    if (e.position.x < 30.0f) { processor.setRouteMuted (band, route, ! info.muted); update(); return; }
    page.select (band, route);
}
void RouteItem::mouseDoubleClick (const juce::MouseEvent&)
{
    if (page.onEditLfo) page.onEditLfo (band, info.lfo);
}

// ---- One band's list -------------------------------------------------------------------------------------------
BandMatrix::BandMatrix (MatrixPage& m, TriadProcessor& p, int b) : page (m), processor (p), band (b), colour (bandColour (b))
{
    setTitle ((TriadProcessor::isExtraChain (band) ? TriadProcessor::chainName (band) : "Band " + juce::String (band + 1)) + " matrix");
    view.setViewedComponent (&holder, false);
    view.setScrollBarsShown (true, false);
    view.setScrollBarThickness (5);
    addAndMakeVisible (view);
    addButton.onClick = [this]
    {
        const int lfo = juce::jmax (0, processor.getBandLfo (band));
        int added = -1;
        if (TriadProcessor::isExtraChain (band))
        {
            // PRE and POST have no band volume: the new route starts on the first slot's mix.
            const auto destinations = processor.getDestinations (band);
            if (! destinations.empty()) added = processor.addRoute (band, lfo, destinations.front().first);
        }
        else added = processor.addRoute (band, lfo, TriadProcessor::Destination { TriadProcessor::Destination::bandVolume, 0 });
        refresh();
        if (added >= 0) page.select (band, added);
        view.setViewPosition (0, juce::jmax (0, holder.getHeight() - view.getHeight()));
    };
    holder.addAndMakeVisible (addButton);
    refresh();
}
void BandMatrix::lookAndFeelChanged() { if (const auto now = bandColour (band); now != colour) { colour = now; for (auto& row : rows) row->recolour (now); repaint(); } }
void BandMatrix::rebuild()
{
    rows.clear();
    for (int r = 0; r < processor.getRouteCount (band); ++r)
    {
        rows.push_back (std::make_unique<RouteItem> (page, processor, band, r, colour));
        holder.addAndMakeVisible (*rows.back());
    }
    resized();
    repaint();
}
void BandMatrix::refresh()
{
    juce::String signature;
    signature << processor.getStructureVersion() << ":" << processor.getRouteCount (band) << ":" << processor.getLfoCount (band);
    if (signature != built) { built = signature; rebuild(); }
    for (auto& row : rows) row->update();
    juce::String range;
    if (! TriadProcessor::isExtraChain (band))
    {
        const auto cuts = processor.effectiveCrossovers();
        range << (band == 0 ? 0.0f : cuts[(size_t) juce::jmin (band, (int) cuts.size()) - 1]) << "/"
              << (band < (int) cuts.size() ? cuts[(size_t) band] : processor.nyquistFrequency());
    }
    if (range != shownRange) { shownRange = range; repaint (0, 0, getWidth(), titleHeight); }
}
void BandMatrix::resized()
{
    view.setBounds (getLocalBounds().withTrimmedTop (titleHeight));
    const int width = view.getWidth() - 6;
    int y = 0;
    for (auto& row : rows) { row->setBounds (0, y, width, rowHeight); y += rowHeight; }
    addButton.setBounds (width / 2 - 16, y + 4, 32, 28);
    holder.setSize (width, y + 36);
}
void BandMatrix::paint (juce::Graphics& g)
{
    // Sound Stitch's look: the band's name in its colour, its range and how many routes as quiet words. No panel.
    const bool extra = TriadProcessor::isExtraChain (band);
    const auto name = extra ? sentence (TriadProcessor::chainName (band)) : "Band " + juce::String (band + 1);
    g.setColour (colour);
    g.setFont (stitch::light (18.0f));
    g.drawText (name, 8, 4, 120, 26, juce::Justification::centredLeft, false);
    const float nameWidth = juce::GlyphArrangement::getStringWidth (stitch::light (18.0f), name);
    juce::String range;
    if (extra) range = band == TriadProcessor::preBand ? "Before the bands" : "After the bands";
    else
    {
        const auto cuts = processor.effectiveCrossovers();
        const float lo = band == 0 ? 0.0f : cuts[(size_t) band - 1];
        const float hi = band < (int) cuts.size() ? cuts[(size_t) band] : processor.nyquistFrequency();
        range = formatHz (lo) + u8 ("  \xe2\x86\x92  ") + formatHz (hi);
    }
    g.setColour (quiet (0.42f));
    g.setFont (stitch::body (11.5f));
    g.drawText (range, juce::Rectangle<float> (8.0f + nameWidth + 12.0f, 6.0f, 150.0f, 24.0f), juce::Justification::centredLeft, false);
    const int n = (int) rows.size();
    g.drawText (juce::String (n) + (n == 1 ? " route" : " routes"), getWidth() - 90, 6, 82, 24, juce::Justification::centredRight, false);
}

// ---- The chosen route ------------------------------------------------------------------------------------------
RouteCard::RouteCard (MatrixPage& m, TriadProcessor& p)
    : page (m), processor (p),
      amountOwner (stitch::makeKnob ("Amount", [] (double v) { return juce::String (juce::roundToInt (v)) + "%"; })),
      amount (*amountOwner)
{
    amount.setRange (0.0, 100.0, 0.1);
    stitch::setHint (amount, "How far it moves");
    amount.onValueChange = [this] { if (band >= -1 && route >= 0) processor.setRouteAmount (band, route, (float) amount.getValue() * 0.01f); repaint(); };
    addAndMakeVisible (amount);
    for (auto* b : { &source, &destination }) { b->getProperties().set ("triadAlign", "left"); addAndMakeVisible (*b); }
    stitch::setHint (source, "Which LFO");
    stitch::setHint (destination, "Which knob");
    source.onClick = [this] { if (route >= 0) showRouteSourceMenu (processor, band, route, source, [this] (int b, int l) { if (page.onEditLfo) page.onEditLfo (b, l); }); };
    destination.onClick = [this] { if (route >= 0) showRouteDestinationMenu (processor, band, route, destination); };
    invert.setClickingTogglesState (true);
    stitch::setHint (invert, "Upside down"); triad::signs::setSign (invert, triad::signs::Sign::invert, "Invert"); triad::signs::setSign (lock, triad::signs::Sign::lock, "Lock");
    invert.onClick = [this] { if (route >= 0) processor.setRouteInvert (band, route, invert.getToggleState()); repaint(); };
    lock.setClickingTogglesState (true);
    stitch::setHint (lock, "Stay inside the band");
    lock.onClick = [this] { if (route >= 0) processor.setRouteLocked (band, route, lock.getToggleState()); };
    stitch::setHint (edit, "Draw this LFO");
    edit.onClick = [this] { if (route >= 0 && page.onEditLfo) page.onEditLfo (band, info.lfo); };
    stitch::setHint (remove, "Remove this route"); triad::signs::setSign (edit, triad::signs::Sign::pull, "Edit LFO"); triad::signs::setSign (remove, triad::signs::Sign::lid, "Remove");
    remove.onClick = [this]
    {
        if (route < 0) return;
        juce::MessageManager::callAsync ([&p = processor, b = band, r = route] { p.removeRoute (b, r); });
    };
    for (auto* b : { &invert, &edit, &remove }) addAndMakeVisible (*b);
    addChildComponent (lock);
    startTimerHz (30);   // the playheads in the two pictures
}
RouteCard::~RouteCard() { stopTimer(); }
void RouteCard::show (int b, int r)
{
    band = b; route = r;
    const auto colour = bandColour (band);
    stitch::KnobStyle k;
    k.colour = colour; k.ring = 26.0f; k.large = true; k.leading = true; k.defaultValue = 100.0;
    stitch::styleKnob (amount, k);
    for (auto* button : { &invert, &lock }) button->setColour (juce::TextButton::buttonOnColourId, colour);
    update();
    repaint();
}
void RouteCard::update()
{
    if (route < 0 || route >= processor.getRouteCount (band)) { setVisible (false); return; }
    setVisible (true);
    info = processor.getRouteInfo (band, route);
    if (! amount.isMouseButtonDown()) amount.setValue (info.amount * 100.0, juce::dontSendNotification);
    invert.setToggleState (info.invert, juce::dontSendNotification);
    lock.setVisible (TriadProcessor::canLock (info.destination));
    lock.setToggleState (info.locked, juce::dontSendNotification);
    source.setButtonText (info.sourceName + u8 ("  \xe2\x8c\x84"));
    destination.setButtonText (sentence (info.destinationName) + u8 ("  \xe2\x8c\x84"));
    repaint();
}
juce::Rectangle<float> RouteCard::pictureArea (int which) const
{
    const float left = 330.0f, gap = 16.0f, top = 52.0f;
    const float w = ((float) getWidth() - left - gap) * 0.5f, h = juce::jmax (40.0f, (float) getHeight() - top - 6.0f);
    return { left + (float) which * (w + gap), top, w, h };
}
void RouteCard::resized()
{
    amount.setBounds (10, 60, 150, 190);
    int y = 82;
    for (auto* b : { &source, &destination }) { b->setBounds (230, y, 92, 28); y += 36; }
    invert.setBounds (170, y + 4, 46, triad::signs::signHeight);
    lock.setBounds (222, y + 4, 46, triad::signs::signHeight);
    remove.setBounds (getWidth() - 70, 6, 58, triad::signs::signHeight);
    edit.setBounds (remove.getX() - 74, 6, 62, triad::signs::signHeight);
}
void RouteCard::paintLine (juce::Graphics& g, juce::Rectangle<float> box, bool dest) const
{
    g.setColour (stitch::display());
    g.fillRoundedRectangle (box, stitch::displayCorner);
    if (route < 0 || info.lfo < 0) return;
    const auto colour = bandColour (band);
    const auto lfo = processor.getLfoInfo (band, info.lfo);
    const auto plot = box.reduced (16.0f, 16.0f).withTrimmedTop (16.0f);   // room for its name over it
    // The knob's own value (where it sits without the LFO), as a share of its range.
    float base = 1.0f;
    const auto& d = info.destination;
    if (d.kind == TriadProcessor::Destination::slotMix) base = processor.getSlotMix (band, d.slotId) * 0.01f;
    else if (d.kind == TriadProcessor::Destination::bandMix || d.kind == TriadProcessor::Destination::bandVolume)
    {
        if (auto* param = processor.parameters.getParameter (d.kind == TriadProcessor::Destination::bandMix ? TriadProcessor::bandMixID (band) : TriadProcessor::bandGainID (band)))
            base = param->getValue();
    }
    else base = 0.5f;
    auto valueAt = [&] (float x)
    {
        float y = triad::mod::evaluate (lfo.shape, x);
        if (info.invert) y = 1.0f - y;
        return dest ? base + (y - base) * info.amount : y;   // at 100% it follows the line; at 0% it stays where it is set
    };
    auto yOf = [&] (float v) { return plot.getBottom() - plot.getHeight() * juce::jlimit (0.0f, 1.0f, v); };
    g.setColour (stitch::gridInk().withAlpha (0.06f));
    for (int i = 1; i < 4; ++i) g.drawHorizontalLine (juce::roundToInt (plot.getY() + plot.getHeight() * (float) i / 4.0f), plot.getX(), plot.getRight());
    if (dest)
    {
        const float dash[] { 3.0f, 4.0f };
        g.setColour (quiet (0.25f));
        g.drawDashedLine (juce::Line<float> (plot.getX(), yOf (base), plot.getRight(), yOf (base)), dash, 2, 1.0f);
    }
    juce::Path line, fill;
    const int steps = 240;
    for (int i = 0; i <= steps; ++i)
    {
        const float x = (float) i / (float) steps;
        const juce::Point<float> p (plot.getX() + plot.getWidth() * x, yOf (valueAt (x)));
        if (i == 0) { line.startNewSubPath (p); fill.startNewSubPath (plot.getX(), plot.getBottom()); }
        else line.lineTo (p);
        fill.lineTo (p);
    }
    fill.lineTo (plot.getRight(), plot.getBottom());
    fill.closeSubPath();
    const auto ink = dest ? colour.brighter (0.25f) : colour;
    g.setGradientFill (juce::ColourGradient (ink.withAlpha (0.16f), 0.0f, plot.getY(), ink.withAlpha (0.01f), 0.0f, plot.getBottom(), false));
    g.fillPath (fill);
    g.setColour (ink.withAlpha (info.muted ? 0.4f : 1.0f));
    g.strokePath (line, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // Where it is now.
    if (const float phase = processor.getLfoPhaseNow (band, info.lfo); phase >= 0.0f)
    {
        const float x = plot.getX() + plot.getWidth() * phase;
        g.setColour (quiet (0.2f));
        g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());
        const juce::Point<float> p (x, yOf (valueAt (phase)));
        stitch::drawGlow (g, p, 9.0f, ink, 0.5f);
        g.setColour (quiet (1.0f));
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (p));
    }
    g.setColour (quiet (0.42f));
    g.setFont (stitch::body (11.0f));
    g.drawText (dest ? sentence (info.destinationName) : lfo.name + u8 ("  \xc2\xb7  ") + juce::String (triad::mod::lengths()[(size_t) juce::jlimit (0, (int) triad::mod::lengths().size() - 1, lfo.length)].label),
                box.reduced (14.0f, 6.0f).removeFromTop (16.0f), juce::Justification::centredLeft, false);
}
void RouteCard::paint (juce::Graphics& g)
{
    if (route < 0) return;
    const auto colour = bandColour (band);
    // The LFO's wave, its name in the band's colour, where it is quiet beside it.
    IconButton::drawIcon (g, IconButton::Icon::lfo, { 6.0f, 15.0f, 26.0f, 15.0f }, colour);
    g.setColour (colour);
    g.setFont (stitch::light (24.0f));
    g.drawText (info.sourceName, 42, 6, 160, 34, juce::Justification::centredLeft, false);
    const float w = juce::GlyphArrangement::getStringWidth (stitch::light (24.0f), info.sourceName);
    g.setColour (quiet (0.45f));
    g.setFont (stitch::body (12.5f));
    const auto where = TriadProcessor::isExtraChain (band) ? sentence (TriadProcessor::chainName (band)) : "Band " + juce::String (band + 1);
    g.drawText ("on " + where, juce::Rectangle<float> (42.0f + w + 12.0f, 12.0f, 200.0f, 24.0f), juce::Justification::centredLeft, false);
    // The words before the two choosers.
    g.setColour (quiet (0.42f));
    g.setFont (stitch::body (12.0f));
    g.drawText ("From", source.getBounds().withX (176).withWidth (50), juce::Justification::centredLeft, false);
    g.drawText ("To", destination.getBounds().withX (176).withWidth (50), juce::Justification::centredLeft, false);
    paintLine (g, pictureArea (0), false);
    paintLine (g, pictureArea (1), true);
}

// ---- The page ---------------------------------------------------------------------------------------------------
MatrixPage::MatrixPage (TriadProcessor& p) : processor (p), card (*this, p)
{
    setTitle ("Matrix");
    view.setViewedComponent (&holder, false);
    view.setScrollBarsShown (false, true);
    view.setScrollBarThickness (5);
    view.getHorizontalScrollBar().setColour (juce::ScrollBar::thumbColourId, triad::stitch::quiet (0.10f));   // quiet: PRE and POST are there
    addAndMakeVisible (view);
    addAndMakeVisible (card);
    refresh();
}
void MatrixPage::select (int band, int route)
{
    selectedBand = band;
    selectedRoute = route;
    for (auto& p : panels) p->repaint();
    for (auto& p : panels) for (int r = 0; r < p->getNumRows(); ++r) p->getRow (r)->repaint();
    card.show (band, route);
}
void MatrixPage::refresh()
{
    if (processor.getBandCount() != builtCount)
    {
        builtCount = processor.getBandCount();
        panels.clear();
        // PRE first, then the bands, then POST.
        for (int b = -1; b <= builtCount; ++b)
        {
            panels.push_back (std::make_unique<BandMatrix> (*this, processor, b < 0 ? TriadProcessor::preBand : b == builtCount ? TriadProcessor::postBand : b));
            panels.back()->onEditLfo = [this] (int band, int lfo) { if (onEditLfo) onEditLfo (band, lfo); };
            holder.addAndMakeVisible (*panels.back());
        }
        resized();
    }
    for (auto& p : panels) p->refresh();
    // The chosen route: kept while it is there; else the first route of the first band that has one.
    if (selectedRoute < 0 || selectedRoute >= processor.getRouteCount (selectedBand))
    {
        int band = selectedBand, route = -1;
        // The first route that is on (its line moves), else the first route there is.
        for (int b = 0; b < builtCount && route < 0; ++b)
            for (int r = 0; r < processor.getRouteCount (b) && route < 0; ++r) if (! processor.getRouteInfo (b, r).muted) { band = b; route = r; }
        for (int b = 0; b < builtCount && route < 0; ++b) if (processor.getRouteCount (b) > 0) { band = b; route = 0; }
        select (band, route);
    }
    else if (card.isVisible()) card.update();
    else select (selectedBand, selectedRoute);   // (the card is shown once the first route is there)
}
void MatrixPage::resized()
{
    view.setBounds (getLocalBounds().withHeight (listHeight));
    const int panelWidth = juce::jmax (280, (getWidth() - 2 * panelGap) / 3);   // three whole lists in view
    const int height = listHeight - 8;
    for (int i = 0; i < (int) panels.size(); ++i) panels[(size_t) i]->setBounds (i * (panelWidth + panelGap), 0, panelWidth, height);
    holder.setSize (juce::jmax (getWidth(), (int) panels.size() * (panelWidth + panelGap) - panelGap), height);
    // Start with the bands in view (PRE is one step to the left), once the page has its width.
    if (! startedAtBands && getWidth() > 0 && panels.size() > 3) { startedAtBands = true; view.setViewPosition (panelWidth + panelGap, 0); }
    card.setBounds (getLocalBounds().withTrimmedTop (listHeight + 12));
}
