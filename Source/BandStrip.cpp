#include "BandStrip.h"
#include "TriadSigns.h"
#include "InkMenu.h"
#include "Stitch/WasClick.h"
#include "Settings.h"
#include "PluginCatalog.h"
#include "Stitch/StitchWidgets.h"

using namespace triad::ui;

namespace
{
constexpr int rowHeight = 32, rowGap = 0, addHeight = 28;   // Sound Stitch's look: rows apart by space alone
int footerHeight() { return BandStrip::stitchVariant == 1 ? 44 : 82; }   // A: the band mix as a large knob; B: compact
using triad::stitch::quiet;
}

// ---- Slot row -------------------------------------------------------------------------------
SlotRow::SlotRow (TriadProcessor& p, StripHost& h, int b, int s, juce::Colour c)
    : processor (p), host (h), band (b), slot (s), colour (c)
{
    knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    knob.setRange (0.0, 100.0, 0.1);
    knob.setValue (p.getSlotMix (b, s), juce::dontSendNotification);
    knob.setDoubleClickReturnValue (true, 100.0);
    knob.setColour (juce::Slider::rotarySliderFillColourId, colour);
    knob.setLookAndFeel (&triad::stitch::knobLook());   // Sound Stitch's knob (its value is written beside it)
    knob.getProperties().set ("stitchOwnerPaints", true);
    knob.addMouseListener (&knobWatch, false);
    knob.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    knob.setTitle ("Band " + juce::String (band + 1) + " slot " + juce::String (slot + 1) + " mix");
    knob.setPopupDisplayEnabled (false, false, nullptr);
    // The slot mix is saved with the project (it is not a DAW automation parameter).
    knob.onValueChange = [this] { processor.setSlotMix (band, slot, (float) knob.getValue()); repaint(); };
    for (auto* p : { &lightPart, &namePart, &wavePart, &gripPart }) addAndMakeVisible (*p);
    stitch::setHint (lightPart, "On or off"); stitch::setHint (wavePart, "Its LFO"); stitch::setHint (gripPart, "Drag to move, click for more"); stitch::setHint (knob, "How much of it you hear");
    knob.typeSide = juce::Justification::centredRight;
    knob.typeArea = [this] { return juce::Rectangle<int> (knob.getX() - 40, (getHeight() - 22) / 2, 40, 22); };   // over its value
    addAndMakeVisible (knob);
    setTitle ("Band " + juce::String (band + 1) + " slot " + juce::String (slot + 1));
}
void SlotRow::recolour (juce::Colour c) { colour = c; knob.setColour (juce::Slider::rotarySliderFillColourId, c); repaint(); }
double SlotRow::latencyMs (int samples) const { return 1000.0 * samples / juce::jmax (1.0, processor.getSampleRateForDisplay()); }
juce::String SlotRow::latencyText (int samples) const
{
    const double ms = latencyMs (samples);
    return formatMs (ms);
}
void SlotRow::update (const TriadProcessor::SlotInfo& next, int slotCount)
{
    if (! knob.isMouseButtonDown() && std::abs (knob.getValue() - next.mix) > 0.001)
        knob.setValue (next.mix, juce::dontSendNotification);
    const bool liveChanged = std::abs (next.liveMix - info.liveMix) > 0.2f || next.modulated != info.modulated;
    if (! first && slotCount == count && next.name == info.name && next.status == info.status && next.loaded == info.loaded
        && next.enabled == info.enabled && next.pending == info.pending && next.hasContent == info.hasContent && next.format == info.format
        && next.reportedLatency == info.reportedLatency && next.liveBypassed == info.liveBypassed && next.latency == info.latency)
    {
        if (liveChanged) { info.liveMix = next.liveMix; info.modulated = next.modulated; }   // the knob itself turns in animate()
        return;
    }
    first = false;
    count = slotCount;
    info = next;
    stitch::setHint (namePart, info.liveBypassed ? "Off while Live is on" : info.loaded ? (info.reportedLatency > 0 ? "Open its window, " + latencyText (info.reportedLatency) + " late" : juce::String ("Open its window")) : info.pending ? "Still loading" : info.hasContent ? "Did not load" : "Choose an effect");
    knob.setAlpha (info.loaded && info.enabled ? 1.0f : 0.55f);
    repaint();
}
double SlotRow::shownValue() const
{
    return info.modulated && shownMix >= 0.0f && ! knob.isMouseButtonDown() ? juce::jlimit (0.0, 100.0, (double) shownMix) : knob.getValue();
}
void SlotRow::resized()
{
    // From the right: the grip (drag; click for the menu), the mix knob, its value, the LFO wave, the latency.
    knob.setBounds (getWidth() - 24 - 26, (getHeight() - 26) / 2, 26, 26);
    lightPart.setBounds (ledArea()); gripPart.setBounds (arrowArea()); wavePart.setBounds (lfoArea());
    namePart.setBounds (ledArea().getRight(), 0, juce::jmax (0, lfoArea().getX() - ledArea().getRight()), getHeight());
}
void SlotRow::paint (juce::Graphics& g)
{
    // Sound Stitch's look (its effect list): the on / off dot, the name, quiet words on the right, the six grip dots.
    // No box round the row; under the mouse the name and the grip light up.
    const float h = (float) getHeight(), y = h * 0.5f, w = (float) getWidth();
    const bool on = info.enabled && ! info.liveBypassed;
    const float dim = info.hasContent && on ? 1.0f : 0.5f;
    const auto dot = juce::Point<float> (17.0f, y);
    triad::ui::drawOnLight (g, dot, colour, info.hasContent && info.enabled);
    // Right side, from the knob leftwards.
    const auto valueArea = juce::Rectangle<float> ((float) knob.getX() - 38.0f, 0.0f, 36.0f, h);
    g.setColour (quiet (hover ? 0.75f : 0.5f).withMultipliedAlpha (dim));
    g.setFont (stitch::body (11.5f));
    g.drawText (juce::String (juce::roundToInt (shownValue())) + "%", valueArea, juce::Justification::centredRight, false);
    IconButton::drawIcon (g, IconButton::Icon::lfo, lfoArea().toFloat().withSizeKeepingCentre (14.0f, 9.0f),
                          info.modulated ? colour : quiet (hover ? 0.55f : 0.3f));
    float right = (float) lfoArea().getX() - 4.0f;
    // (0.29.0: the name comes first; how late the effect is stands there only when the whole name has room beside it. The hint says it too.)
    const auto nameFont = stitch::body (14.0f); const float nameWide = juce::GlyphArrangement::getStringWidth (nameFont, info.name) + 8.0f;
    if (info.loaded && info.reportedLatency > 0 && nameWide + juce::GlyphArrangement::getStringWidth (stitch::body (11.0f), info.liveBypassed ? juce::String ("Live off") : latencyText (info.reportedLatency)) + 10.0f <= right - 32.0f)
    {
        const auto text = info.liveBypassed ? juce::String ("Live off") : latencyText (info.reportedLatency);
        g.setFont (stitch::body (11.0f));
        const float tw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), text) + 4.0f;
        g.setColour (latencyMs (info.reportedLatency) >= 10.0 && ! info.liveBypassed ? juce::Colour (0xffe8705c) : quiet (0.45f));
        g.drawText (text, juce::Rectangle<float> (right - tw, 0.0f, tw, h), juce::Justification::centredRight, false);
        right -= tw + 6.0f;
    }
    const auto nameArea = juce::Rectangle<float> (32.0f, 0.0f, juce::jmax (10.0f, right - 32.0f), h);
    if (info.name.isNotEmpty())
    {
        auto ink = info.status.isNotEmpty() ? juce::Colour (0xffe8a15c) : quiet (hover ? 1.0f : 0.9f);
        const auto area = nameArea.withTrimmedRight (2.0f);
        if (slid > 0.0f && nameWide > area.getWidth())   // too long, and the mouse is on it: it slides along (as the preset's name on top)
        {
            juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (area.toNearestInt()); g.setColour (ink.withMultipliedAlpha (dim)); g.setFont (nameFont); g.drawText (info.name, juce::Rectangle<float> (area.getX() - slid, area.getY(), nameWide + 4.0f, area.getHeight()), juce::Justification::centredLeft, false);
        }
        else triad::stitch::drawLitName (g, triad::stitch::lightOf (namePart), area, info.name + (info.pending ? juce::String (" ...") : juce::String()), nameFont, ink.withMultipliedAlpha (dim), colour);
    }
    else
    {
        triad::stitch::drawLitName (g, triad::stitch::lightOf (namePart), nameArea, "Empty", stitch::body (14.0f), quiet (hover ? 0.6f : 0.35f), colour);
    }
    triad::stitch::drawGrip (g, { w - 12.0f, y }, quiet (lifted ? 0.95f : hover ? 0.8f : 0.4f));
    // The mix knob (Sound Stitch's): a little larger and brighter under the mouse.
    const float hv = knob.isMouseOverOrDragging() ? 1.0f : 0.0f;
    stitch::drawKnob (g, knob.getBounds().toFloat().getCentre(), 9.5f * (1.0f + stitch::knobGrow * hv),
                      (float) knob.valueToProportionOfLength (shownValue()), info.hasContent && on ? colour : quiet (0.4f), hv);
}
void SlotRow::animate (double dt)
{
    bool modulated = false;
    const float live = processor.getSlotLiveMix (band, slot, modulated);
    // The audio updates the value once a block (about 90 times a second); the knob glides to it (a few ms behind)
    // so it turns on every frame of the screen instead of in steps. Let go of, it glides back to the LFO.
    const float before = shownMix;
    if (knob.isMouseButtonDown()) { shownMix = (float) knob.getValue(); sinceHeld = 0.0; }
    else sinceHeld += dt;
    if (! modulated || shownMix < 0.0f) shownMix = live;
    else if (! knob.isMouseButtonDown()) shownMix += (live - shownMix) * (float) (1.0 - std::exp (-dt / (0.008 + 0.12 * std::exp (-sinceHeld / 0.12))));
    const bool changed = modulated != info.modulated || std::abs (shownMix - before) >= 0.02f;
    info.modulated = modulated;
    info.liveMix = live;
    if (changed) repaint (knob.getX() - 40, 0, 40 + knob.getWidth() + 14, getHeight());   // its number, and the light round it
    // A name too long for its row: under the mouse it waits half a second, slides to its end, holds, and comes back.
    const float over = info.name.isEmpty() ? 0.0f : juce::jmax (0.0f, juce::GlyphArrangement::getStringWidth (stitch::body (14.0f), info.name) + 8.0f - ((float) lfoArea().getX() - 38.0f)); hoverFor = hover && over > 0.0f ? hoverFor + dt : 0.0;
    float to = 0.0f; if (hoverFor > 0.5) { const double run = over / 40.0, u = std::fmod (hoverFor - 0.5, 2.0 * run + 2.4); to = (float) (u < run ? u * 40.0 : u < run + 1.2 ? over : u < 2.0 * run + 1.2 ? over - (u - run - 1.2) * 40.0 : 0.0); }
    if (std::abs (to - slid) > 0.05f || (to <= 0.0f && slid > 0.0f)) { slid = to; repaint (30, 0, lfoArea().getX() - 30, getHeight()); }
}
void SlotRow::paintOverChildren (juce::Graphics& g)
{
    if (lifted)
    {
        g.setColour (quiet (0.25f));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.75f), 9.0f, 1.0f);
    }
}
void SlotRow::mouseDown (const juce::MouseEvent& e)
{
    if (auto* strip = findParentComponentOfClass<BandStrip>()) strip->slotDrag (slot, e, 0);
}
void SlotRow::mouseDrag (const juce::MouseEvent& e)
{
    if (auto* strip = findParentComponentOfClass<BandStrip>()) strip->slotDrag (slot, e, 1);
}
void SlotRow::mouseUp (const juce::MouseEvent& e)
{
    if (auto* strip = findParentComponentOfClass<BandStrip>(); strip != nullptr && strip->slotDrag (slot, e, 2)) return;   // dropped
    if (! ::triad::wasClick (e)) return;
    if (e.mods.isPopupMenu() || arrowArea().contains (e.getPosition())) { showMenu(); return; }
    if (ledArea().contains (e.getPosition())) { processor.setSlotEnabled (band, slot, ! info.enabled); return; }
    if (lfoArea().contains (e.getPosition())) { host.showLfo (band, slot); return; }
    if (info.loaded) processor.showEffect (band, slot);   // one click opens the effect
    else host.chooseEffect (band, slot, *this);
}
void SlotRow::showMenu()
{
    // A band's only, empty slot has nothing to manage: go straight to the effect list (unless a plug-in was
    // copied, which can be pasted into it).
    const auto copied = TriadProcessor::copiedEffectName();
    if (! info.hasContent && count <= 1 && copied.isEmpty()) { host.chooseEffect (band, slot, *this); return; }
    enum { menuOpen = 1, menuReplace, menuUp, menuDown, menuToggle, menuRemove, menuLfo, menuFavourite, menuCopyEffect, menuPasteEffect,
           menuTypeBase = 100, menuBandBase = 500, menuMoveBase = 600 };
    using namespace triad::ink; using Part = triad::ink::Part; Sheet s; s.title = info.name.isNotEmpty() ? info.name : "Slot " + juce::String (slot + 1); s.effect = triad::ink::effectOf (info.format, info.name);
    const auto entry = [] (int id, const juce::String& word, const char* sign, bool can = true) { Entry e; e.id = id; e.word = word; e.sign = sign; e.can = can; return e; };
    const bool favourite = info.loaded && host.isFavourite (info.format, info.name);
    Part effect { Part::list, "This effect", {}, 0 }, chain { Part::list, TriadProcessor::isExtraChain (band) ? "In " + TriadProcessor::chainName (band).substring (0, 1) + TriadProcessor::chainName (band).substring (1).toLowerCase() : juce::String ("In the band"), {}, 1 }, foot { Part::across, {}, {}, 2, 2, true };
    if (info.hasContent) effect.entries.push_back (entry (menuOpen, "Open window", "open", info.loaded));
    effect.entries.push_back (entry (menuReplace, info.hasContent ? "Replace" : "Load an effect", info.hasContent ? "swap" : "plus"));
    // Copy: the effect with every knob as it is now, to paste into a slot of any band.
    effect.entries.push_back (entry (menuCopyEffect, "Copy", "copy", info.loaded && ! info.pending));
    { auto paste = entry (menuPasteEffect, "Paste", "paste", copied.isNotEmpty()); paste.note = copied; effect.entries.push_back (std::move (paste)); }
    // 0.29.0 (Thomas: "a button that says add to band and you can choose which band to send it to"): the same effect with the same settings at the end of another band; this one stays.
    Entry moveTo; bool movable = false;
    if (info.loaded && ! info.pending)
    {
        const auto choose = [&] (const char* title, int base) {
        auto bands = std::make_shared<Sheet>(); bands->title = title; Part p;
        const auto to = [&] (int b, const juce::String& word) { auto e = entry (base + b, word, "right", b != band); e.colour = TriadProcessor::isExtraChain (b) ? juce::Colour() : bandColour (b); if (b == band) e.note = "is in here"; p.entries.push_back (std::move (e)); };
        to (TriadProcessor::preBand, "Pre"); for (int b = 0; b < processor.getBandCount(); ++b) to (b, "Band " + juce::String (b + 1)); to (TriadProcessor::postBand, "Post"); bands->parts.push_back (std::move (p));
        return bands; };
        { auto e = entry (-1, "Add to band", "right"); e.more = choose ("Add to band", menuBandBase); effect.entries.push_back (std::move (e)); }
        moveTo = entry (-1, "Move to band", "send"); moveTo.more = choose ("Move to band", menuMoveBase); movable = true;   // (0.31.0) it leaves this band
    }
    chain.entries.push_back (entry (menuUp, "Move up", "up", slot > 0)); chain.entries.push_back (entry (menuDown, "Move down", "down", slot < count - 1));
    if (info.hasContent) chain.entries.push_back (entry (menuToggle, info.enabled ? "Bypass" : "Turn on", "power"));
    chain.entries.push_back (entry (menuRemove, info.hasContent && count <= 1 ? "Remove effect" : "Remove", "trash")); if (movable) chain.entries.push_back (std::move (moveTo));
    foot.entries.push_back (entry (menuLfo, "Edit LFO for its mix", "bend"));
    if (info.loaded) foot.entries.push_back (entry (menuFavourite, favourite ? "Remove from favorites" : "Add to favorites", favourite ? "hearted" : "heart"));
    // A favorite can be listed under another type in Favorites (the plug-in says Delay; you hear it as Rhythm).
    if (const auto type = favourite ? host.getFavouriteType (info.format, info.name) : juce::String(); type.isNotEmpty())
    {
        auto types = std::make_shared<Sheet>(); types->title = "List it in Favorites under"; Part p; for (int i = 0; i < triad::effectTypes().size(); ++i) { auto e = entry (menuTypeBase + i, triad::effectTypes()[i], ""); e.lit = triad::effectTypes()[i] == type; p.entries.push_back (std::move (e)); } types->parts.push_back (std::move (p));
        auto e = entry (-1, "Listed under", "all"); e.note = type; e.more = std::move (types); foot.entries.push_back (std::move (e));
    }
    s.parts = { std::move (effect), std::move (chain), std::move (foot) };
    juce::Component::SafePointer<SlotRow> safe (this);
    triad::ink::show (std::move (s), *this, [safe, favourite] (int choice)
    {
        if (safe == nullptr) return;
        auto& self = *safe;
        // Rows are rebuilt from the editor's timer, never inside these calls.
        switch (choice)
        {
            case menuOpen:      self.processor.showEffect (self.band, self.slot); break;
            case menuReplace:   self.host.chooseEffect (self.band, self.slot, self); break;
            case menuUp:        self.processor.moveSlot (self.band, self.slot, -1); break;
            case menuDown:      self.processor.moveSlot (self.band, self.slot, 1); break;
            case menuToggle:    self.processor.setSlotEnabled (self.band, self.slot, ! self.info.enabled); break;
            case menuRemove:    self.processor.removeSlot (self.band, self.slot); break;
            case menuLfo:       self.host.showLfo (self.band, self.slot); break;
            case menuFavourite: self.host.setFavourite (self.info.format, self.info.name, ! favourite); break;
            case menuCopyEffect: self.processor.copyEffectState (self.band, self.slot); break;
            case menuPasteEffect: self.processor.pasteEffectState (self.band, self.slot); break;
            default:
                if (choice >= menuMoveBase) { self.processor.moveEffectToBand (self.band, self.slot, choice - menuMoveBase); break; }
                if (choice >= menuBandBase) { self.processor.addEffectToBand (self.band, self.slot, choice - menuBandBase); break; }
                if (choice >= menuTypeBase && choice < menuTypeBase + triad::effectTypes().size())
                    self.host.setFavouriteType (self.info.format, self.info.name, triad::effectTypes()[choice - menuTypeBase]);
                break;
        }
    });
}

// ---- "+" (add slot) -----------------------------------------------------------------------------
AddSlotButton::AddSlotButton (StripHost& h, int b, juce::Colour c) : host (h), band (b), colour (c)
{
    setTitle ("Add a slot to band " + juce::String (band + 1));
    stitch::setHint (*this, "Add an effect");
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}
void AddSlotButton::paint (juce::Graphics& g)
{
    // Sound Stitch's look: a plus, quiet, white under the mouse.
    const auto c = getLocalBounds().toFloat().getCentre();
    const float arm = hover ? 6.5f : 5.5f;
    g.setColour (quiet (hover ? 0.95f : 0.42f));
    g.fillRoundedRectangle (juce::Rectangle<float> (arm * 2.0f, 1.4f).withCentre (c), 0.7f);
    g.fillRoundedRectangle (juce::Rectangle<float> (1.4f, arm * 2.0f).withCentre (c), 0.7f);
}
void AddSlotButton::mouseUp (const juce::MouseEvent& e)
{
    if (::triad::wasClick (e) && getLocalBounds().contains (e.getPosition()))
        host.chooseEffect (band, count, *this);
}

// ---- Band strip -----------------------------------------------------------------------------
static juce::String volumeText (double db) { return db <= -59.9 ? juce::String ("-inf") : (db > 0.05 ? "+" : "") + juce::String (db, 1) + " dB"; }
BandStrip::BandStrip (TriadProcessor& p, StripHost& h, int b)
    : processor (p), host (h), band (b), colour (bandColour (b)), addButton (h, b, bandColour (b)),
      mixOwner (stitch::makeKnob ("Mix", [] (double v) { return juce::String (juce::roundToInt (v)) + "%"; })),
      volumeOwner (stitch::makeFader ("Volume", volumeText)),
      mix (*mixOwner), volume (*volumeOwner),
      mixShown (stitch::makeKnob ("Mix", [] (double v) { return juce::String (juce::roundToInt (v)) + "%"; })),
      volumeShown (stitch::makeFader ("Volume", volumeText))
{
    // Sound Stitch's look: the buttons as words, the range as quiet words.
    for (auto* button : { &removeButton, &menuButton, &muteButton, &soloButton }) button->setLookAndFeel (&triad::stitch::words());
    menuButton.setButtonText (juce::String::fromUTF8 ("\xc2\xb7\xc2\xb7\xc2\xb7"));
    muteButton.setButtonText ("Mute");
    soloButton.setButtonText ("Solo");
    setTitle (isPre() ? juce::String ("PRE") : isPost() ? juce::String ("POST") : "Band " + juce::String (band + 1));
    removeButton.setButtonText (juce::String::fromUTF8 ("\xc3\x97"));
    stitch::setHint (removeButton, "Remove this band");
    // The editor rebuilds strips from its timer, so this strip is not deleted inside its own callback.
    removeButton.onClick = [this] { processor.removeBand (band); };
    if (! isExtra()) addAndMakeVisible (removeButton);
    lock.setTitle ((isPre() ? juce::String ("PRE") : isPost() ? juce::String ("POST") : "Band " + juce::String (band + 1)) + " lock"); lock.setClickingTogglesState (true); lock.setToggleState (processor.isChainKept (band), juce::dontSendNotification); lock.setMouseCursor (juce::MouseCursor::PointingHandCursor); lock.setWantsKeyboardFocus (false);
    stitch::setHint (lock, "Mutate skips it"); lock.onClick = [this] { processor.setChainKept (band, lock.getToggleState()); }; addAndMakeVisible (lock);
    stitch::setHint (menuButton, "Copy, save, remove and more");
    menuButton.onClick = [this] { host.showBandMenu (band, menuButton); };
    addAndMakeVisible (menuButton);
    for (auto* label : { &startLabel, &endLabel })
    {
        label->setFont (stitch::body (12.0f));
        if (! isExtra()) addAndMakeVisible (*label);
    }
    lookAndFeelChanged();
    for (auto* label : { &startLabel, &endLabel })   // typed in the hints' letters, no box
        label->onEditorShow = [this, label]
        {
            if (auto* t = label->getCurrentTextEditor())
            {
                stitch::typeLook (*t, colour, juce::Justification::centredLeft);
                label->setSize (juce::jmax (72, label->getWidth()), label->getHeight());   // (room to type; placeRange puts it back)
                t->setBounds (label->getLocalBounds().withTrimmedLeft (-2)); t->setCaretPosition (0); t->setHighlightedRegion ({ 0, t->getTotalNumChars() });
            }
        };
    for (auto* label : { &startLabel, &endLabel }) label->onEditorHide = [this] { if (streamlined) placeRange(); };
    startLabel.setJustificationType (juce::Justification::centredLeft);
    endLabel.setJustificationType (juce::Justification::centredRight);
    startLabel.onTextChange = [this] { if (auto hz = parseHz (startLabel.getText()); hz > 0.0f && band > 0) host.setCrossoverFrequency (band - 1, hz); };
    endLabel.onTextChange = [this] { if (auto hz = parseHz (endLabel.getText()); hz > 0.0f) host.setCrossoverFrequency (band, hz); };
    slotView.setViewedComponent (&slotHolder, false);
    slotView.setScrollBarsShown (true, false);
    slotView.setScrollBarThickness (6);
    addAndMakeVisible (slotView);
    slotHolder.addAndMakeVisible (addButton);
    slotHolder.addMouseListener (this, false);   // right-click the empty space under the slots: the band menu
    rebuildRows (processor.getSlotCount (band));
    if (isExtra()) return;   // PRE and POST have no band mix or volume: each slot has its own mix
    colourFooter();
    mix.setTitle ("Band " + juce::String (band + 1) + " mix");
    mix.getProperties().set ("triadLabel", "BAND MIX");   // drawn in its box
    stitch::setHint (mix, "How much of its effects");
    addAndMakeVisible (mix);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.parameters, TriadProcessor::bandMixID (band), mix);
    volume.setTitle ("Band " + juce::String (band + 1) + " volume");
    stitch::setHint (volume, "How loud this band is");
    addAndMakeVisible (volume);
    volumeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.parameters, TriadProcessor::bandGainID (band), volume);
    for (auto [real, shown] : { std::pair { &mix, mixShown.get() }, std::pair { &volume, volumeShown.get() } })
    {
        shown->setNormalisableRange (real->getNormalisableRange());
        shown->setInterceptsMouseClicks (false, false); shown->setWantsKeyboardFocus (false); shown->setAccessible (false);
        addChildComponent (*shown);
    }
    if (! isExtra())
    {
        // MUTE: hear only the bands you want (the band's effects keep playing, so unmuting is instant).
        muteButton.setClickingTogglesState (true);
        stitch::setHint (muteButton, "Silence this band");
        muteButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe8705c));
        muteButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff111312));
        muteButton.onStateChange = [this] { repaint(); };
        addAndMakeVisible (muteButton);
        muteAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.parameters, TriadProcessor::bandMuteID (band), muteButton);
        // SOLO (0.18.0, Thomas): hear only this band (and any other soloed one).
        soloButton.setClickingTogglesState (true);
        stitch::setHint (soloButton, "Hear only this band", "Cmd: and others");
        // 0.20.0 (Thomas): a click solos this band alone; Cmd / Ctrl-click keeps the others soloed too.
        soloButton.onClick = [this]
        {
            if (soloButton.getToggleState() && ! juce::ModifierKeys::currentModifiers.isCommandDown()) processor.soloOnly (band);
        };
        soloButton.setColour (juce::TextButton::buttonOnColourId, soloColour);
        soloButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff111312));
        soloButton.onStateChange = [this] { repaint(); };
        addAndMakeVisible (soloButton);
        soloAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.parameters, TriadProcessor::bandSoloID (band), soloButton);
    }
    volume.onValueChange = [this] { repaint (0, getHeight() - footerHeight(), getWidth(), footerHeight()); };
}
void BandStrip::rebuildRows (int count)
{
    const bool grew = count > (int) rows.size() && ! rows.empty();
    rows.clear();
    for (int s = 0; s < count; ++s)
    {
        rows.push_back (std::make_unique<SlotRow> (processor, host, band, s, colour));
        slotHolder.addAndMakeVisible (*rows.back());
    }
    addButton.setSlotCount (count);
    layoutRows();
    repaint();
    if (grew)   // show the slot that was just added
        slotView.setViewPosition (0, juce::jmax (0, slotHolder.getHeight() - slotView.getHeight()));
}
void BandStrip::layoutRows()
{
    const int width = slotView.getWidth() - (slotView.isVerticalScrollBarShown() ? 8 : 0);
    const int step = rowHeight + rowGap;
    // While a slot is dragged, the others make room where it would land.
    const bool dragging = slotDragState.active && slotDragState.slot >= 0 && slotDragState.slot < (int) rows.size();
    int position = 0;
    for (int i = 0; i < (int) rows.size(); ++i)
    {
        if (dragging && i == slotDragState.slot) continue;
        if (dragging && position == slotDragState.target) ++position;
        rows[(size_t) i]->setBounds (0, position * step, juce::jmax (40, width), rowHeight);
        ++position;
    }
    if (dragging) rows[(size_t) slotDragState.slot]->setSize (juce::jmax (40, width), rowHeight);
    const int y = (int) rows.size() * step;
    addButton.setBounds (0, y, juce::jmax (40, width), addHeight);
    slotHolder.setSize (juce::jmax (40, width), y + addHeight + 2);
}
void BandStrip::refreshRows()
{
    const int count = processor.getSlotCount (band);
    for (int s = 0; s < juce::jmin (count, (int) rows.size()); ++s) rows[(size_t) s]->update (processor.getSlotInfo (band, s), count);
}
bool BandStrip::slotDrag (int slot, const juce::MouseEvent& e, int phase)
{
    if (slot < 0 || slot >= (int) rows.size()) return false;
    auto& row = *rows[(size_t) slot];
    const float y = e.getEventRelativeTo (&slotHolder).position.y;
    if (phase == 0)
    {
        slotDragState = {};
        if (! e.mods.isPopupMenu() && e.mods.isLeftButtonDown() && rows.size() > 1)
            slotDragState = { slot, y, row.getY(), false, slot };
        return false;
    }
    if (slotDragState.slot != slot) return false;
    if (phase == 1)
    {
        if (! slotDragState.active && std::abs (y - slotDragState.startY) < 5.0f) return false;
        if (! slotDragState.active) { slotDragState.active = true; row.setLifted (true); row.toFront (false); }
        const int step = rowHeight + rowGap;
        const int top = juce::jlimit (0, ((int) rows.size() - 1) * step, slotDragState.startTop + juce::roundToInt (y - slotDragState.startY));
        row.setTopLeftPosition (0, top);
        slotDragState.target = juce::jlimit (0, (int) rows.size() - 1, juce::roundToInt ((float) top / (float) step));
        layoutRows();
        const auto inView = e.getEventRelativeTo (&slotView).getPosition();
        slotView.autoScroll (inView.x, inView.y, 24, 8);
        return true;
    }
    const bool dropped = slotDragState.active;
    const int from = slotDragState.slot, to = slotDragState.target;
    if (dropped) row.setLifted (false);
    slotDragState = {};
    if (dropped && to != from && to >= 0) processor.moveSlotTo (band, from, to);
    layoutRows();
    if (dropped) refreshRows();   // the rows show the slots in their new order right away
    return dropped;
}
void BandStrip::update (const std::vector<float>& crossovers, int bandCount, float nyquist)
{
    updateEdges (crossovers, bandCount, nyquist);
    removeButton.setVisible (bandCount > 1 && ! isExtra() && ! streamlined);   // (streamlined: in the ... menu)
    if (slotDragState.active) return;   // the rows stay as they are until the dragged slot is dropped
    const int count = processor.getSlotCount (band);
    if (count != (int) rows.size())
    {
        // Keep the scroll position unless rows were added (then the new slot is scrolled into view).
        const auto position = slotView.getViewPosition();
        const bool grew = count > (int) rows.size();
        rebuildRows (count);
        if (! grew) slotView.setViewPosition (position);
    }
    int chain = 0;
    for (int s = 0; s < (int) rows.size(); ++s)
    {
        const auto info = processor.getSlotInfo (band, s);
        chain += info.latency;
        rows[(size_t) s]->update (info, count);
    }
    if (chain != chainLatency) { chainLatency = chain; repaint(); }
    const bool silent = ! isExtra() && processor.isAnyBandSoloed() && ! processor.isBandSoloed (band);
    if (silent != shownSilent) { shownSilent = silent; repaint(); }
    lock.setToggleState (processor.isChainKept (band), juce::dontSendNotification);
}
// The band's edges (they move with the dividers: every frame, so automation moves them smoothly).
void BandStrip::updateEdges (const std::vector<float>& crossovers, int bandCount, float nyquist)
{
    if (! isExtra() && band < (int) crossovers.size() + 1)
    {
        startHz = band == 0 ? 0.0f : crossovers[(size_t) band - 1];
        endHz = band < (int) crossovers.size() ? crossovers[(size_t) band] : nyquist;
    }
    // Only band edges that are real crossovers can be typed in (0 Hz and Nyquist are fixed).
    startLabel.setEditable (band > 0, band > 0, false);
    endLabel.setEditable (band < bandCount - 1, band < bandCount - 1, false);
    const bool changed = formatHz (startHz) != startLabel.getText() || formatHz (endHz) != endLabel.getText();
    if (! startLabel.isBeingEdited()) startLabel.setText (formatHz (startHz), juce::dontSendNotification);
    if (! endLabel.isBeingEdited()) endLabel.setText (formatHz (endHz), juce::dontSendNotification);
    if (streamlined && changed) placeRange();
    stitch::setHint (startLabel, band > 0 ? "Type where it starts" : "It starts at the bottom");
    stitch::setHint (endLabel, band < bandCount - 1 ? "Type where it ends" : "It ends at the top");
}
void BandStrip::follow (juce::Slider& real, juce::Slider& shown, bool moved, double value, double dt)
{
    const bool held = real.isMouseButtonDown() || real.getNumChildComponents() > 0;   // (or a value is being typed into it)
    const bool see = moved && ! held;
    if (see)
    {
        // (Coming from the set value it glides to the LFO; then a few ms behind it, as the slots' knobs.)
        const double from = shown.isVisible() ? shown.valueToProportionOfLength (shown.getValue()) : real.valueToProportionOfLength (real.getValue());
        const double to = real.valueToProportionOfLength (juce::jlimit (real.getMinimum(), real.getMaximum(), value));
        shown.setValue (shown.proportionOfLengthToValue (juce::jlimit (0.0, 1.0, from + (to - from) * (1.0 - std::exp (-dt / 0.012)))), juce::dontSendNotification);
        if (&real == &mix) stitch::setKnobLit (shown, real.isMouseOver());
        if (shown.getBounds() != real.getBounds()) shown.setBounds (real.getBounds());
    }
    if (see != shown.isVisible()) { shown.setVisible (see); real.setAlpha (see ? 0.0f : 1.0f); }
}
// Every frame (up to 120 a second): the level meter, and the knobs the LFOs turn.
void BandStrip::animate (float newLevel, double dt)
{
    // Fast attack, gentle fall (about -30 dB a second), peak hold for 0.75 s, timed by the frame clock.
    if (isExtra()) { for (auto& row : rows) row->animate (dt); return; }   // no band meter
    const auto live = processor.getBandLive (band);
    follow (mix, *mixShown, live.mixMoved, live.mix, dt); follow (volume, *volumeShown, live.volumeMoved, live.volumeDb, dt);
    const float before = level, holdBefore = peakHold;
    level = juce::jmax (newLevel, level * (float) std::pow (0.7, dt * 20.0));
    if (newLevel >= peakHold) { peakHold = newLevel; holdTime = 0.75; }
    else if ((holdTime -= dt) < 0.0) peakHold *= (float) std::pow (0.85, dt * 20.0);
    if (level < 1.0e-4f) level = 0.0f;
    if (peakHold < 1.0e-4f) peakHold = 0.0f;
    if (std::abs (level - before) > 1.0e-5f || std::abs (peakHold - holdBefore) > 1.0e-5f)
        repaint (meterArea().expanded (4).getUnion (peakTextArea()));
    for (auto& row : rows) row->animate (dt);
}
juce::Rectangle<int> BandStrip::meterArea() const
{
    // The band's level: a thin line of light just under the volume fader's line.
    const auto v = volume.getBounds();
    return { v.getX() + 12, v.getBottom() + 3, juce::jmax (10, v.getWidth() - 24), 2 };
}
juce::Rectangle<int> BandStrip::peakTextArea() const { return meterArea(); }   // (no peak words: less text)
void BandStrip::resized()
{
    const int w = getWidth();
    const bool compact = stitchVariant == 1;
    removeButton.setBounds (w - 30, 8, 24, 24);
    menuButton.setBounds (w - 58, 8, 28, 24);
    startLabel.setBounds (8, 32, w / 2 - 12, 20);
    endLabel.setBounds (w / 2 + 4, 32, w / 2 - 12, 20);
    if (streamlined) { lock.setBounds (isExtra() ? w - 64 : w - (compact ? 144 : 64), 7, 28, 26); removeButton.setVisible (false); menuButton.setBounds (w - 34, 8, 28, 24); placeRange(); }
    slotView.setBounds (4, headerHeight(), w - 8, getHeight() - headerHeight() - footerHeight());
    layoutRows();
    layoutRows();   // again, now that the viewport knows whether it needs a scroll bar
    const int footerTop = getHeight() - footerHeight();
    muteButton.setButtonText (w < 230 ? "M" : "Mute");
    soloButton.setButtonText (w < 230 ? "S" : "Solo");
    if (compact)
    {
        // B: Mute and Solo in the header, before the menu; the volume and a small mix knob on one row.
        soloButton.setBounds (menuButton.getX() - 40, 8, 38, 24);
        muteButton.setBounds (soloButton.getX() - 42, 8, 40, 24);
        mix.setBounds (w - 96, footerTop - 2, 92, footerHeight() + 2);
        volume.setBounds (6, footerTop + 2, juce::jmax (40, mix.getX() - 10), 34);
    }
    else
    {
        // A: the volume, Mute and Solo under it; the band mix a large knob on the right.
        mix.setBounds (w - 86, footerTop, 80, footerHeight() - 2);
        volume.setBounds (6, footerTop + 8, juce::jmax (40, mix.getX() - 12), 36);
        muteButton.setBounds (10, footerTop + 50, 40, 24);
        soloButton.setBounds (muteButton.getRight() + 4, footerTop + 50, 38, 24);
    }
}
juce::Rectangle<int> BandStrip::getUpperPart() const { return getLocalBounds().withTrimmedBottom (footerHeight()); }
void BandStrip::Lock::paintButton (juce::Graphics& g, bool over, bool)
{
    const bool on = getToggleState(); const auto k = stitch::paper().withAlpha (over ? 0.82f : 0.42f); triad::signs::drawSign (g, triad::signs::Sign::lock, getLocalBounds().toFloat().getCentre(), 0.50f, on ? strip.colour : k, strip.colour, strip.band, on, -1.0);
}
juce::String BandStrip::title() const { return isPre() ? juce::String ("Pre") : isPost() ? juce::String ("Post") : "Band " + juce::String (band + 1); }
juce::Point<int> BandStrip::rangeAt() const
{
    if (! wideHeader()) return { 12, 32 };
    return { 12 + juce::roundToInt (juce::GlyphArrangement::getStringWidth (stitch::light (18.0f), title())) + 14, 10 };
}
void BandStrip::placeRange()
{
    // (streamlined) "250 Hz - 2.5 kHz" together under the name, each end still typed into with a click.
    auto widthOf = [] (juce::Label& l) { return juce::roundToInt (juce::GlyphArrangement::getStringWidth (l.getFont(), l.getText())) + 8; };
    endLabel.setJustificationType (juce::Justification::centredLeft);
    for (auto* l : { &startLabel, &endLabel }) l->setBorderSize ({ 1, 0, 1, 0 });
    // 0.25.0 (Thomas): beside the name, on its line, when there is room (else under it).
    const auto at = rangeAt();
    if (startLabel.isBeingEdited() || endLabel.isBeingEdited()) return;   // (a value is being typed: it stays where it is)
    // (0.29.0: the lock stands after it. Long numbers, such as 1.25 kHz to 12.5 kHz: a little closer together)
    const bool tight = wideHeader() && at.x + widthOf (startLabel) + 16 + widthOf (endLabel) - 8 > lock.getX() + 6; startLabel.setBounds (at.x - (tight ? 6 : 0), at.y, widthOf (startLabel), 20);
    endLabel.setBounds (startLabel.getRight() + (tight ? 8 : 16), at.y, widthOf (endLabel), 20);
    repaint (0, 0, getWidth(), headerHeight());
}
void BandStrip::colourFooter()
{
    stitch::KnobStyle k;
    k.colour = colour; k.defaultValue = 100.0;
    k.large = true;
    if (stitchVariant == 1) { k.beside = true; k.ring = 11.0f; }   // B: name and value beside it
    else k.ring = 14.0f;                                           // A: name over it, value under it
    stitch::styleKnob (mix, k); stitch::styleKnob (*mixShown, k);
    stitch::FaderStyle f;
    f.colour = colour; f.capScale = 0.8f; f.textSize = 11.0f; f.defaultValue = 0.0;
    stitch::styleFader (volume, f); stitch::styleFader (*volumeShown, f);
}
void BandStrip::lookAndFeelChanged()
{
    // 0.27.0 (Thomas: "when I change the color scheme, I want these ... to change color with that"): at once, also while the mouse
    // is held down on a preset or a slider in the settings.
    if (const auto now = bandColour (band); now != colour)
    {
        colour = now; addButton.recolour (now); for (auto& row : rows) row->recolour (now);
        if (! isExtra()) colourFooter();
        repaint();
    }
    for (auto* label : { &startLabel, &endLabel })
    {
        label->setColour (juce::Label::textColourId, quiet (0.5f));
        label->setColour (juce::Label::textWhenEditingColourId, quiet (0.95f));
        label->setColour (juce::Label::backgroundWhenEditingColourId, stitch::display());
        label->setColour (juce::Label::outlineWhenEditingColourId, colour);
    }
}
void BandStrip::paint (juce::Graphics& g)
{
    // Sound Stitch's look: no panel, no lines. The band's name in its colour, its range in quiet words under it.
    g.setColour (colour);
    g.setFont (stitch::light (18.0f));
    g.drawText (title(), 12, 6, getWidth() - 140, 26,
                juce::Justification::centredLeft, false);
    if (! isExtra() && streamlined)
    {
        g.setColour (quiet (0.4f)); g.setFont (stitch::body (12.0f));
        g.drawText (juce::String::fromUTF8 ("\xe2\x80\x93"), (startLabel.getRight() + endLabel.getX()) / 2 - 12, startLabel.getY(), 16, 20, juce::Justification::centred, false);
    }
    else if (! isExtra())
    {
        g.setColour (quiet (0.32f)); g.setFont (stitch::body (12.0f));
        g.drawText (juce::String::fromUTF8 ("\xe2\x86\x92"), getWidth() / 2 - 10, 32, 20, 20, juce::Justification::centred, false);
    }
    else
    {
        g.setColour (quiet (0.4f)); g.setFont (stitch::body (12.0f));
        g.drawText (isPre() ? "Before the bands" : "After the bands", rangeAt().x, rangeAt().y, getWidth() - rangeAt().x - 68, 20, juce::Justification::centredLeft, false);
    }
    const int footerTop = getHeight() - footerHeight();
    auto latencyWords = [&] (juce::Rectangle<float> area, juce::Justification just)
    {
        if (chainLatency <= 0) return;
        const double ms = 1000.0 * chainLatency / juce::jmax (1.0, processor.getSampleRateForDisplay());
        g.setColour (ms >= 10.0 ? juce::Colour (0xffe8705c) : quiet (0.45f));
        g.setFont (stitch::body (11.0f));
        g.drawText (formatMs (ms), area, just, false);
    };
    if (isExtra()) { latencyWords ({ 12.0f, (float) footerTop + 14.0f, 120.0f, 20.0f }, juce::Justification::centredLeft); return; }
    if (stitchVariant != 1) latencyWords ({ (float) soloButton.getRight() + 10.0f, (float) soloButton.getY(), 70.0f, (float) soloButton.getHeight() }, juce::Justification::centredLeft);
    // The level: a thin line of light in the band's colour, red over 0 dB.
    const auto meter = meterArea().toFloat();
    auto position = [&meter] (float gain)
    {
        const float dbValue = juce::jlimit (-60.0f, 6.0f, juce::Decibels::gainToDecibels (gain, -60.0f));
        return meter.getX() + meter.getWidth() * (dbValue + 60.0f) / 66.0f;
    };
    g.setColour (stitch::gridInk().withAlpha (0.07f));
    g.fillRoundedRectangle (meter, 1.0f);
    if (level > 0.001f)
    {
        g.setColour (level > 1.0f ? juce::Colour (0xffe8705c) : colour.withAlpha (0.55f));
        g.fillRoundedRectangle (meter.withRight (position (level)), 1.0f);
    }
    if (peakHold > 0.001f)
    {
        g.setColour (peakHold > 1.0f ? juce::Colour (0xffe8705c) : colour.brighter (0.3f));
        g.fillRect (position (peakHold) - 0.75f, meter.getY() - 1.0f, 1.5f, meter.getHeight() + 2.0f);
    }
}
void BandStrip::paintOverChildren (juce::Graphics& g)
{
    if (! lifted) return;
    g.setColour (colour.withAlpha (0.6f));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 14.0f, 1.0f);
}
void BandStrip::setLifted (bool on)
{
    lifted = on;
    setAlpha (on ? 0.9f : 1.0f);
    repaint();
}
// Press and drag the header to move this band's chain to another band.
// Right-click anywhere on the band (header, footer or the space under the slots): the band menu.
void BandStrip::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { host.showBandMenu (band, *this, true); return; }
    if (! isExtra() && e.eventComponent == this && e.y < headerHeight() && e.mods.isLeftButtonDown()) host.bandDrag (band, e, 0);
}
void BandStrip::mouseMove (const juce::MouseEvent& e) { stitch::setHint (*this, ! isExtra() && e.eventComponent == this && e.y < headerHeight() ? "Drag onto another band" : ""); }
void BandStrip::mouseDrag (const juce::MouseEvent& e)
{
    if (! isExtra() && e.eventComponent == this && e.mouseDownPosition.y < headerHeight() && ! e.mods.isPopupMenu()) host.bandDrag (band, e, 1);
}
void BandStrip::mouseUp (const juce::MouseEvent& e)
{
    if (! isExtra() && e.eventComponent == this && e.mouseDownPosition.y < headerHeight() && ! e.mods.isPopupMenu()) host.bandDrag (band, e, 2);
}
