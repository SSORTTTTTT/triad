#include "InkMenu.h"
#include "Widgets.h"
#include "TriadSigns.h"

namespace triad::ui
{
MatrixColumns matrixColumns (int rowWidth)
{
    MatrixColumns c;
    // 0.17.0: narrower source, amount and INV, so DESTINATION has room for "Band Volume" on one line.
    int x = 6;
    const auto take = [&x] (int w) { const juce::Range<int> r (x, x + w); x += w + 4; return r; };
    c.light = take (14);
    c.source = take (52);
    c.amount = take (54);
    c.invert = take (30);
    c.remove = { rowWidth - 6 - 16, rowWidth - 6 };
    c.destination = { x, juce::jmax (x + 20, c.remove.getStart() - 4) };
    return c;
}
// ---- Route row ----------------------------------------------------------------------------------------
void showRouteSourceMenu (TriadProcessor& processor, int band, int route, juce::Component& target, std::function<void (int, int)> onEditLfo)
{
    const auto info = processor.getRouteInfo (band, route);
    using namespace triad::ink; Sheet s; s.title = "From which LFO"; s.lamp = bandColour (band); Part list { Part::large, {}, {}, 0 }, edit { Part::list, {}, {}, 0, 4, true };
    for (int i = 0; i < processor.getLfoCount (band); ++i) { const auto l = processor.getLfoInfo (band, i); Entry e; e.id = i + 1; e.word = l.name; e.note = l.target; e.lit = i == info.lfo; list.entries.push_back (std::move (e)); }
    { Entry e; e.id = 1000; e.word = "Edit this LFO"; e.sign = "bend"; edit.entries.push_back (std::move (e)); } s.parts = { std::move (list), std::move (edit) };
    juce::Component::SafePointer<juce::Component> safe (&target);
    show (std::move (s), target, [safe, &processor, band, route, lfo = info.lfo, onEditLfo] (int choice)
    {
        if (safe == nullptr || choice == 0) return;
        if (choice == 1000) { if (onEditLfo) onEditLfo (band, lfo); return; }
        processor.setRouteSource (band, route, choice - 1);
    });
}
void showRouteDestinationMenu (TriadProcessor& processor, int band, int route, juce::Component& target)
{
    const auto info = processor.getRouteInfo (band, route);
    juce::PopupMenu menu;
    menu.addSectionHeader ("What it moves");
    std::vector<TriadProcessor::Destination> list;
    addDestinationItems (menu, processor, band, &info.destination, list);
    juce::Component::SafePointer<juce::Component> safe (&target);
    auto sheet = triad::ink::sheetOf (menu); sheet.lamp = bandColour (band); triad::ink::show (std::move (sheet), target, [safe, &processor, band, route, list] (int choice)
    {
        if (safe == nullptr || choice < 1 || choice > (int) list.size()) return;
        processor.setRouteDestination (band, route, list[(size_t) choice - 1]);
    });
}
RouteRow::RouteRow (TriadProcessor& p, int b, int r, bool withSource, juce::Colour c)
    : processor (p), band (b), route (r), showSource (withSource), colour (c)
{
    light.onClick = [this] { processor.setRouteMuted (band, route, ! light.getToggleState()); };
    addAndMakeVisible (light);
    if (showSource)
    {
        ::stitch::setHint (source, "Which LFO");
        source.onClick = [this] { showRouteSourceMenu (processor, band, route, source, [this] (int b, int l) { if (onEditLfo) onEditLfo (b, l); }); };
        addAndMakeVisible (source);
    }
    // A small box (the value over a line meter), dragged left or right, a short way for the whole range (0.16.0: the
    // matrix; 0.16.1: the LFO tab's ROUTING cards).
    amount.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    amount.setMouseDragSensitivity (130);
    amount.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    amount.setRange (0.0, 100.0, 0.1);
    amount.setDoubleClickReturnValue (true, 100.0);
    amount.setColour (juce::Slider::trackColourId, colour);
    amount.setColour (juce::Slider::rotarySliderFillColourId, colour);
    ::stitch::setHint (amount, "How far it moves");
    amount.typeSide = juce::Justification::centred;
    amount.typeArea = [this] { return amount.getBounds().withSizeKeepingCentre (juce::jmax (52, amount.getWidth()), 22); };
    amount.onValueChange = [this] { processor.setRouteAmount (band, route, (float) amount.getValue() * 0.01f); repaint(); };
    addAndMakeVisible (amount);
    invert.setClickingTogglesState (true); if (! showSource) { triad::signs::setSign (invert, triad::signs::Sign::invert, "Invert"); triad::signs::setSign (lock, triad::signs::Sign::lock, "Lock"); }
    ::stitch::setHint (invert, "Upside down");
    invert.onClick = [this] { processor.setRouteInvert (band, route, invert.getToggleState()); };
    addAndMakeVisible (invert);
    if (! showSource)
    {
        // LOCK (0.19.0): a band-edge LFO moving the edge only inside the band as set (not for Sweep the band).
        lock.setClickingTogglesState (true);
        ::stitch::setHint (lock, "Stay inside the band");
        lock.onClick = [this] { processor.setRouteLocked (band, route, lock.getToggleState()); };
        addChildComponent (lock);
    }
    ::stitch::setHint (destination, "Which knob it moves");
    destination.onClick = [this] { showRouteDestinationMenu (processor, band, route, destination); };
    addAndMakeVisible (destination);
    ::stitch::setHint (remove, "Remove this route");
    remove.onClick = [this]
    {
        // Deleting this row inside its own callback is unsafe: the owner rebuilds rows on its next refresh.
        juce::MessageManager::callAsync ([&p = processor, b = band, r = route] { p.removeRoute (b, r); });
    };
    addAndMakeVisible (remove);
    lookAndFeelChanged();
    update();
}
void RouteRow::lookAndFeelChanged()
{
    ::stitch::setSurface (*this, slotRow.withAlpha (1.0f));
    const auto pill = currentPalette.grid.interpolatedWith (currentPalette.controls, 0.3f);
    for (auto* b : { &source, &destination })
    {
        b->setColour (juce::TextButton::buttonColourId, pill);
        b->setColour (juce::TextButton::textColourOffId, textColour);
    }
    if (! showSource)
    {
        // An LFO card: where it goes reads as the card's name (a click still picks another).
        destination.getProperties().set ("triadAlign", "left");
        destination.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    }
    invert.getProperties().set ("triadAlign", "centre");
    if (showSource)
    {
        source.getProperties().set ("triadAlign", "arrow");
        destination.getProperties().set ("triadAlign", "arrow");
    }
    invert.setColour (juce::TextButton::buttonColourId, pill);
    invert.setColour (juce::TextButton::buttonOnColourId, accent);
    lock.getProperties().set ("triadAlign", "centre");
    lock.setColour (juce::TextButton::buttonColourId, pill);
    lock.setColour (juce::TextButton::buttonOnColourId, colour);
    lock.setColour (juce::TextButton::textColourOffId, dimTextColour);
    lock.setColour (juce::TextButton::textColourOnId, inkColour);
    invert.setColour (juce::TextButton::textColourOffId, dimTextColour);
    invert.setColour (juce::TextButton::textColourOnId, inkColour);
    remove.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    remove.setColour (juce::TextButton::textColourOffId, dimTextColour);
}
void RouteRow::update()
{
    const auto next = processor.getRouteInfo (band, route);
    // Only what changed is redrawn (this runs several times a second; the screen's frames go to what moves).
    const bool changed = ! juce::exactlyEqual (next.amount, info.amount) || next.muted != info.muted || next.invert != info.invert
                         || next.sourceName != info.sourceName || next.destinationName != info.destinationName || next.locked != info.locked
                         || TriadProcessor::canLock (next.destination) != lock.isVisible() || ! shown;
    info = next;
    if (! changed) return;
    shown = true;
    light.setToggleState (! info.muted, juce::dontSendNotification);
    if (! amount.isMouseButtonDown()) amount.setValue (info.amount * 100.0, juce::dontSendNotification);
    invert.setToggleState (info.invert, juce::dontSendNotification);
    if (! showSource && TriadProcessor::canLock (info.destination) != lock.isVisible()) { lock.setVisible (! lock.isVisible()); resized(); }
    lock.setToggleState (info.locked, juce::dontSendNotification);
    source.setButtonText (info.sourceName);
    destination.setButtonText (info.destinationName);
    setAlpha (info.muted ? 0.62f : 1.0f);
    repaint();
}
void RouteRow::resized()
{
    if (showSource)
    {
        const auto c = matrixColumns (getWidth());
        const auto at = [this] (juce::Range<int> x, int h) { return juce::Rectangle<int> (x.getStart(), (getHeight() - h) / 2, x.getLength(), h); };
        light.setBounds (at (c.light, 14));
        source.setBounds (at (c.source, 28));
        amount.setBounds (at (c.amount, getHeight() - 8));
        invert.setBounds (at (c.invert, 24));
        destination.setBounds (at (c.destination, 28));
        remove.setBounds (at (c.remove, 20));
        return;
    }
    // A ROUTING card (0.16.1): the light, where it goes and remove on top; the amount box and INV under them.
    if (triad::stitch::enabled())   // (0.26.0: Lock and Invert as signs with their words, as high as the card; the light, where it goes and how far beside them)
    {
        auto card = getLocalBounds().reduced (8, 5); remove.setBounds (card.removeFromRight (16).removeFromTop (18)); card.removeFromRight (2);
        auto signs = card.withSizeKeepingCentre (card.getWidth(), triad::signs::signHeight); invert.setBounds (signs.removeFromRight (42)); if (lock.isVisible()) lock.setBounds (signs.removeFromRight (38)); card.setRight (signs.getRight() - 8);
        auto name = card.removeFromTop (18); light.setBounds (name.removeFromLeft (16).withSizeKeepingCentre (16, 16)); name.removeFromLeft (4); destination.setBounds (name); amount.setBounds (card.withTrimmedLeft (4)); return;
    }
    auto r = getLocalBounds().reduced (8, 5);
    auto top = r.removeFromTop (18);
    light.setBounds (top.removeFromLeft (16).withSizeKeepingCentre (16, 16));
    top.removeFromLeft (4);
    remove.setBounds (top.removeFromRight (18));
    top.removeFromRight (4);
    destination.setBounds (top);
    r.removeFromTop (3);
    if (getHeight() >= 70)
    {
        // A narrow card (0.22.0, the LFO tab's thinner ROUTING): the amount box across, LOCK and INV under it.
        amount.setBounds (r.removeFromTop (20));
        r.removeFromTop (3);
        auto row = r.removeFromTop (20);
        if (lock.isVisible()) { lock.setBounds (row.removeFromLeft ((row.getWidth() - 6) / 2)); row.removeFromLeft (6); }
        invert.setBounds (row);
        return;
    }
    invert.setBounds (r.removeFromRight (40));
    r.removeFromRight (6);
    if (lock.isVisible()) { lock.setBounds (r.removeFromRight (48)); r.removeFromRight (6); }
    amount.setBounds (r);
}
void RouteRow::paint (juce::Graphics& g)
{
    g.setColour (slotRow);
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 8.0f);
    if (showSource || amount.isRotary()) return;   // the amount box shows its own value
    g.setColour (textColour);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText (juce::String (juce::roundToInt (amount.getValue())) + "%", amount.getRight() + 2, amount.getY(), 38, amount.getHeight(),
                juce::Justification::centred);
}
void RouteRow::paintOverChildren (juce::Graphics& g)
{
    // SOURCE and DESTINATION open menus: a small arrow says so.
    g.setColour (dimTextColour);
    for (auto* b : { &source, &destination })
    {
        juce::Path arrow;
        const float x = (float) b->getRight() - 11.0f, y = (float) b->getBounds().getCentreY();
        arrow.addTriangle (x, y - 2.0f, x + 6.0f, y - 2.0f, x + 3.0f, y + 2.5f);
        g.fillPath (arrow);
    }
}
}

void triad::ui::addDestinationItems (juce::PopupMenu& menu, TriadProcessor& processor, int band, const TriadProcessor::Destination* current,
                                     std::vector<TriadProcessor::Destination>& chosen)
{
    bool edgesHeader = false;
    for (const auto& [destination, name] : processor.getDestinations (band))
    {
        // The band's edges (0.18.0) under their own title.
        if (destination.kind == TriadProcessor::Destination::bandEdges && ! edgesHeader) { menu.addSectionHeader ("The band's edges"); edgesHeader = true; }
        else if (destination.kind != TriadProcessor::Destination::bandEdges && edgesHeader) { menu.addSectionHeader ("Effects"); edgesHeader = false; }
        chosen.push_back (destination);
        menu.addItem ((int) chosen.size(), name, true, current != nullptr && destination == *current);
    }
    bool header = false;
    for (int slot = 0; slot < processor.getSlotCount (band); ++slot)
    {
        const auto knobs = processor.getEffectParameters (band, slot);
        if (knobs.empty()) continue;
        if (! header) { menu.addSectionHeader ("Knobs inside effects"); header = true; }
        const auto info = processor.getSlotInfo (band, slot);
        juce::PopupMenu effectMenu;
        effectMenu.addSectionHeader (info.name.toUpperCase());
        constexpr int page = 40;
        auto addRange = [&] (juce::PopupMenu& m, int from, int to)
        {
            for (int k = from; k < to; ++k)
            {
                chosen.push_back (knobs[(size_t) k].first);
                m.addItem ((int) chosen.size(), knobs[(size_t) k].second, true, current != nullptr && knobs[(size_t) k].first == *current);
            }
        };
        if ((int) knobs.size() <= page) addRange (effectMenu, 0, (int) knobs.size());
        else
            for (int from = 0; from < (int) knobs.size(); from += page)
            {
                juce::PopupMenu part;
                const int to = juce::jmin ((int) knobs.size(), from + page);
                const auto range = knobs[(size_t) from].second + juce::String::fromUTF8 (" \xe2\x80\xa6 ") + knobs[(size_t) to - 1].second;
                part.addSectionHeader (range.toUpperCase());
                addRange (part, from, to);
                addSubMenu (effectMenu, range, std::move (part), juce::String (to - from));
            }
        addSubMenu (menu, juce::String (slot + 1) + juce::String::fromUTF8 (" \xc2\xb7 ") + info.name, std::move (effectMenu), juce::String ((int) knobs.size()));
    }
}
