#include "MatrixPage.h"
#include "TriadSigns.h"
#include "InkMenu.h"
#include "Stitch/WasClick.h"

using namespace triad::ui;
using triad::stitch::quiet;

namespace
{
constexpr int panelGap = BandStrip::gap, rowHeight = RouteItem::high, listHeight = 268, titleHeight = 59;
juce::String sentence (const juce::String& s)   // "Band Mix" as "Band mix"; a plug-in's own name stays as its maker writes it: "2 \xc2\xb7 KHS Distortion mix"
{
    if (s.contains (u8 (" \xc2\xb7 "))) return s.endsWith (" Mix") ? s.dropLastCharacters (3) + "mix" : s;
    return s.isEmpty() ? s : s.substring (0, 1) + s.substring (1).toLowerCase();
}
}

// ---- A route in the list ---------------------------------------------------------------------------------------
RouteItem::RouteItem (MatrixPage& m, TriadProcessor& p, int b, int r, juce::Colour c) : page (m), processor (p), band (b), route (r), colour (c)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    fader.setSliderStyle (juce::Slider::LinearHorizontal); fader.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0); fader.setRange (0.0, 100.0, 0.1); fader.setDoubleClickReturnValue (true, 100.0); fader.setLookAndFeel (&triad::stitch::lineLook()); fader.setPopupDisplayEnabled (false, false, nullptr); fader.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    fader.setTitle ("Route " + juce::String (route + 1) + " amount"); stitch::setHint (fader, "How far it moves");
    fader.pressed = [this] (const juce::MouseEvent& e) { const float x = 8.0f + ((float) fader.getWidth() - 16.0f) * (float) (shownAmount() * 0.01); fader.setSliderSnapsToMousePosition (std::abs (e.position.x - x) > 9.0f); motor.stop(); page.select (band, route); };
    fader.typeSide = juce::Justification::centredRight; fader.typeArea = [this] { return juce::Rectangle<int> (getWidth() - 62, 0, 60, 23); };
    fader.onValueChange = [this] { processor.setRouteAmount (band, route, (float) fader.getValue() * 0.01f); if (page.getSelectedBand() == band && page.getSelectedRoute() == route) page.getCard().update(); repaint(); };
    addAndMakeVisible (fader); fader.addMouseListener (this, false);   // over its fader is over the row, too
    update();
}
void RouteItem::resized() { fader.setBounds (0, lineAt - 7, getWidth(), 14); fader.setMouseDragSensitivity (juce::jmax (40, getWidth() - 16)); }
double RouteItem::shownAmount() const { return motor.isDriving() ? motor.at() * 100.0 : fader.getValue(); }
void RouteItem::update()
{
    const auto next = processor.getRouteInfo (band, route);
    const bool changed = ! shown || ! juce::exactlyEqual (next.amount, info.amount) || next.muted != info.muted || next.invert != info.invert || next.locked != info.locked
                         || next.sourceName != info.sourceName || next.destinationName != info.destinationName;
    if (! fader.isMouseButtonDown() && std::abs (fader.getValue() - next.amount * 100.0) > 0.05) { if (shown && isShowing() && ! page.getCard().getAmountKnob().isMouseButtonDown()) motor.send (shownAmount() * 0.01, next.amount); fader.setValue (next.amount * 100.0, juce::dontSendNotification); }
    info = next;
    shown = true;
    if (changed) repaint();
}
void RouteItem::animate (double dt)
{
    const float to = juce::jlimit (0.0f, 1.0f, in + (float) dt * (hover ? 7.0f : -6.0f)); if (! juce::exactlyEqual (to, in) || motor.isDriving()) { in = to; repaint(); }
}
void RouteItem::paint (juce::Graphics& g)
{
    // As a plug-in's row in a band: the dot, what it moves in large light letters, the LFO that moves it under that, how much on the right, and the line with its small fader.
    const float w = (float) getWidth(), q = in * in * (3.0f - 2.0f * in), right = w - 2.0f, moved = 38.0f * q, left = 20.0f; const bool on = ! info.muted, chosen = page.getSelectedBand() == band && page.getSelectedRoute() == route; const float dim = on ? 1.0f : 0.45f; const auto lit = on ? colour : quiet (0.32f);
    if (chosen || in > 0.01f) { g.setColour (chosen ? colour.withAlpha (0.10f) : stitch::paper().withAlpha (0.035f * q)); g.fillRoundedRectangle (getLocalBounds().toFloat().withTrimmedBottom (1.0f), 8.0f); }
    const auto dot = juce::Point<float> (6.0f, 13.0f); if (on) { g.setColour (colour); g.fillEllipse (juce::Rectangle<float> (7.6f, 7.6f).withCentre (dot)); } else { g.setColour (quiet (0.40f)); g.drawEllipse (juce::Rectangle<float> (6.8f, 6.8f).withCentre (dot), 1.2f); }
    g.setFont (stitch::light (16.5f)); g.setColour (on ? colour.brighter (0.2f) : quiet (0.36f)); g.drawText (juce::String (juce::roundToInt (shownAmount())) + "%", juce::Rectangle<float> (right - moved - 60.0f, -2.0f, 60.0f, 22.0f), juce::Justification::centredRight, false);
    triad::stitch::drawLitName (g, triad::stitch::lightOf (*this), { left, -3.0f, juce::jmax (10.0f, right - moved - 48.0f - left), 24.0f }, sentence (info.destinationName), stitch::light (18.0f), quiet (1.0f).withMultipliedAlpha (dim), colour);
    g.setFont (stitch::body (11.0f, true)); g.setColour ((chosen ? colour.brighter (0.2f) : quiet (0.46f)).withMultipliedAlpha (dim)); g.drawText (info.sourceName + (info.invert ? ", upside down" : "") + (info.locked ? ", locked" : ""), juce::Rectangle<float> (left + 1.0f, 14.5f, right - moved - 48.0f - left, 13.0f), juce::Justification::centredLeft, true);
    if (q > 0.02f)   // under the mouse: draw its LFO
    {
        const auto r = lfoArea().toFloat().reduced (1.0f, 0.0f).translated (18.0f * (1.0f - q), 0.0f); const bool over = lfoArea().toFloat().contains (at); g.setColour (colour.withAlpha ((over ? 0.30f : 0.12f) * q)); g.fillRoundedRectangle (r, 7.5f);
        IconButton::drawIcon (g, IconButton::Icon::lfo, juce::Rectangle<float> (17.5f, 11.0f).withCentre (r.getCentre()), colour.brighter (over ? 0.4f : 0.1f).withMultipliedAlpha (q));
    }
    const auto line = juce::Rectangle<float> (8.0f, (float) lineAt - 0.9f, w - 16.0f, 1.8f); const float v = (float) juce::jlimit (0.0, 1.0, shownAmount() * 0.01); g.setColour (stitch::paper().withAlpha (0.11f)); g.fillRoundedRectangle (line, 0.9f); g.setColour (lit); g.fillRoundedRectangle (line.withWidth (line.getWidth() * v), 0.9f);
    { juce::Graphics::ScopedSaveState keep (g); if (! on) g.setOpacity (0.55f); stitch::drawFaderCap (g, { line.getX() + line.getWidth() * v, line.getCentreY() }, 0.52f, fader.isMouseOverOrDragging() ? stitch::capGrow : 0.0f); }
}
void RouteItem::mouseMove (const juce::MouseEvent& e) { hover = true; if (e.eventComponent != this) return; at = e.position; stitch::setHint (*this, dotArea().toFloat().contains (e.position) ? "On or off" : lfoArea().toFloat().contains (e.position) ? "Draw this LFO" : ""); repaint(); }
void RouteItem::mouseUp (const juce::MouseEvent& e)
{
    if (e.eventComponent != this || ! ::triad::wasClick (e)) return;
    if (dotArea().contains (e.getPosition())) { processor.setRouteMuted (band, route, ! info.muted); update(); return; }
    page.select (band, route); if (lfoArea().contains (e.getPosition()) && page.onEditLfo) page.onEditLfo (band, info.lfo);
}
void RouteItem::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.eventComponent == this && page.onEditLfo && ! dotArea().contains (e.getPosition())) page.onEditLfo (band, info.lfo);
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
        const auto cuts = processor.effectiveCrossovers(); if (band > (int) cuts.size()) return;   // (its band is gone, the page follows in a moment)
        range << (band == 0 ? 0.0f : cuts[(size_t) juce::jmin (band, (int) cuts.size()) - 1]) << "/"
              << (band < (int) cuts.size() ? cuts[(size_t) band] : processor.nyquistFrequency());
    }
    if (range != shownRange) { shownRange = range; repaint (0, 0, getWidth(), titleHeight); }
}
void BandMatrix::resized()
{
    const int inset = BandStrip::inset(); view.setBounds (inset, titleHeight, getWidth() - 2 * inset, getHeight() - titleHeight - (inset > 4 ? 8 : 2));
    const int all = (int) rows.size() * rowHeight + 24, width = view.getWidth() - (all > view.getHeight() ? 8 : 0);
    int y = 0;
    for (auto& row : rows) { row->setBounds (0, y, width, rowHeight); y += rowHeight; }
    addButton.setBounds (-5, y, 24, 24);   // under the dots
    holder.setSize (width, y + 24);
}
void BandMatrix::paint (juce::Graphics& g)
{
    // As the band itself: its corners, its large number, the range beside it, how many routes on the right.
    const bool extra = TriadProcessor::isExtraChain (band); const int x = BandStrip::inset() + 1, right = getWidth() - BandStrip::inset() - 2; if (x > 5) triad::ink::drawFrame (g, getLocalBounds().toFloat().reduced (1.5f), colour.withAlpha (0.80f), 20.0f, 2.0f); BandStrip::paintNumber (g, band, x, colour);
    juce::String range;
    if (extra) range = band == TriadProcessor::preBand ? "Before the bands" : "After the bands";
    else
    {
        const auto cuts = processor.effectiveCrossovers(); if (band > (int) cuts.size()) return;   // drawn between the band's going and the next refresh
        const float lo = band == 0 ? 0.0f : cuts[(size_t) band - 1];
        const float hi = band < (int) cuts.size() ? cuts[(size_t) band] : processor.nyquistFrequency();
        range = formatHz (lo) + u8 (" \xe2\x80\x93 ") + formatHz (hi);
    }
    g.setColour (quiet (0.84f)); g.setFont (stitch::light (extra && getWidth() < 290 ? 14.0f : 16.0f)); g.drawText (range, extra ? juce::Rectangle<int> (80, 4, right - 80, 22) : juce::Rectangle<int> (x + 47, 4, right - x - 47, 22), extra ? juce::Justification::centredRight : juce::Justification::centredLeft, false);
    const int n = (int) rows.size(); g.setColour (quiet (0.46f)); g.setFont (stitch::body (12.0f, true)); g.drawText (juce::String (n) + (n == 1 ? " route" : " routes"), extra ? juce::Rectangle<int> (80, 26, right - 80, 20) : juce::Rectangle<int> (x + 47, 26, right - x - 47, 20), extra ? juce::Justification::centredRight : juce::Justification::centredLeft, false);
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
    for (auto* b : { &source, &destination }) { b->getProperties().set ("triadAlign", "left"); b->setLookAndFeel (&triad::stitch::largeWords()); addAndMakeVisible (*b); }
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
    for (auto* b : { &source, &destination }) { b->setBounds (204, y, 128, 28); y += 36; }
    invert.setBounds (156, y + 4, 46, triad::signs::signHeight);
    lock.setBounds (208, y + 4, 46, triad::signs::signHeight);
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
    g.setFont (stitch::light (30.0f));
    g.drawText (info.sourceName, 42, 4, 190, 38, juce::Justification::centredLeft, false);
    const float w = juce::GlyphArrangement::getStringWidth (stitch::light (30.0f), info.sourceName);
    g.setColour (quiet (0.72f));
    g.setFont (stitch::light (16.0f));
    const auto where = TriadProcessor::isExtraChain (band) ? sentence (TriadProcessor::chainName (band)) : "Band " + juce::String (band + 1);
    g.drawText ("in " + where, juce::Rectangle<float> (42.0f + w + 12.0f, 13.0f, 200.0f, 24.0f), juce::Justification::centredLeft, false);
    // The words before the two choosers.
    g.setColour (quiet (0.42f));
    g.setFont (stitch::body (12.0f));
    g.drawText ("From", source.getBounds().withX (162).withWidth (40), juce::Justification::centredLeft, false);
    g.drawText ("To", destination.getBounds().withX (162).withWidth (40), juce::Justification::centredLeft, false);
    paintLine (g, pictureArea (0), false);
    paintLine (g, pictureArea (1), true);
}

// ---- The page ---------------------------------------------------------------------------------------------------
MatrixPage::MatrixPage (TriadProcessor& p) : processor (p), card (*this, p)
{
    setTitle ("Matrix");
    view.setViewedComponent (&holder, false);
    view.setScrollBarsShown (false, true);
    view.setScrollBarThickness (10);
    view.getHorizontalScrollBar().setLookAndFeel (&bandScroll);   // (the bands' own)
    bandScroll.columns = [this] { std::vector<BandScroll::Column> all; const float whole = (float) juce::jmax (1, holder.getWidth()), half = 0.5f * (float) panelGap; for (auto& p : panels) all.push_back ({ juce::jmax (0.0f, ((float) p->getX() - half) / whole), juce::jmin (1.0f, ((float) p->getRight() + half) / whole), TriadProcessor::isExtraChain (p->getBand()) ? quiet (0.75f) : bandColour (p->getBand()) }); return all; };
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
    // The same columns as the bands have, Pre and Post left and right of them.
    view.setBounds (getLocalBounds().withHeight (listHeight)); const int bands = juce::jmax (1, builtCount), width = BandStrip::columnWidth (getWidth(), bands), step_ = width + panelGap, sight = BandStrip::inSight (bands), height = listHeight - 12;
    const double column = startedAtBands && holder.getWidth() > getWidth() && ! panels.empty() && panels.front()->getWidth() > 0 ? (double) view.getViewPositionX() / (double) (panels.front()->getWidth() + panelGap) : 1.0;
    for (int i = 0; i < (int) panels.size(); ++i) panels[(size_t) i]->setBounds (i * step_, 0, width, height);
    holder.setSize (bands == 1 ? getWidth() : (int) panels.size() * step_ - panelGap + juce::jmax (0, getWidth() - (sight * step_ - panelGap)), height);
    if (getWidth() > 60 && panels.size() > 2) { startedAtBands = true; view.setViewPosition (juce::roundToInt (column * step_), 0); }
    card.setBounds (getLocalBounds().withTrimmedTop (listHeight + 10));
}
