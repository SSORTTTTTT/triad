#include "PluginEditor.h"
#include "PresetTree.h"
#include "InkMenu.h"
#include "MoveMenu.h"
#include "FactoryPresets.h"
#include "TriadTime.h"
#include "Stitch/StitchFx.h"
#include <map>

using namespace triad::ui;

namespace
{
constexpr int margin = 24, headerHeight = 52, stripGap = BandStrip::gap;
// 0.18.0 (Thomas): the frequency panel 1.5 times as tall (was 210); the band footers take half the room they did.
constexpr int displayHeight = 315;
juce::Array<juce::File> filesIn (const juce::File& folder, const juce::String& pattern)
{
    auto files = folder.findChildFiles (juce::File::findFiles, false, pattern);
    files.sort();
    return files;
}
}

// ---- Triad's bands, for the frequency panel -------------------------------------------------------
namespace
{
class TriadCrossoverHost final : public CrossoverHost
{
public:
    explicit TriadCrossoverHost (TriadProcessor& p) : processor (p) {}
    juce::String getProductName() const override { return "Triad"; }
    int getBandCount() const override { return processor.getBandCount(); }
    std::vector<float> effectiveCrossovers() const override { return processor.effectiveCrossovers(); }   // as set (0.19.0)
    std::vector<float> heardCrossovers() const override { return processor.heardCrossovers(); }   // with their LFOs
    int getCrossoverSlope (int index) const override { return processor.getCrossoverSlope (index); }
    juce::RangedAudioParameter* crossoverParameter (int index) const override { return processor.crossoverParameter (index); }
    juce::RangedAudioParameter* slopeParameter (int index) const override { return processor.slopeParameter (index); }
    double getSampleRateForDisplay() const override { return processor.getSampleRateForDisplay(); }
    void setAllCrossoverSlopes (int order) override { processor.setAllCrossoverSlopes (order); }
    bool addBand (float hz) override { return processor.addBand (hz); }
    bool removeBand (int band) override { return processor.removeBand (band); }
    triad::SpectrumTap& getSpectrum() override { return processor.spectrum; }
    bool hasChains() const override { return true; }
    bool hasLiveMode() const override { return true; }
    bool isLiveMode() const override { return processor.isLiveMode(); }
    void setLiveMode (bool on) override { processor.setLiveMode (on); }
    bool hasBandState() const override { return true; }
    void copyBandState (int band) override { processor.copyBandState (band); }
    void pasteBandState (int band) override { processor.pasteBandState (band); }
    void resetBandState (int band) override { processor.resetBandState (band); }
    void setGhostMovement (bool on) override { juce::SharedResourcePointer<TriadSettings> settings; settings->setGhostMovement (on); }
    bool canPasteBandState() const override { return TriadProcessor::hasCopiedBand(); }
    juce::String pasteBandDescription() const override { return TriadProcessor::copiedBandDescription(); }
    bool canLinkToLfo() const override { return true; }
    bool isBandHeard (int band) const override
    {
        return ! processor.isBandMuted (band) && (! processor.isAnyBandSoloed() || processor.isBandSoloed (band));
    }
    std::pair<float, float> crossoverSweep (int index) const override { return processor.crossoverSweep (index); }
    int edgeLfo (int band, int edge) const override { return processor.findEdgeLfo (band, edge); }
    int edgeLockState (int band) const override { return processor.getBandEdgeLock (band); }
    bool isMovementShown (int band) const override { return ! processor.getTrigger (band).hideMove; }
    void setMovementShown (int band, bool on) override { auto t = processor.getTrigger (band); t.hideMove = ! on; processor.setTrigger (band, t); if (on) { setGhostMovement (true); CrossoverDisplay::ghostMovement = true; } }
    void setEdgesLocked (int band, bool on) override { processor.setBandEdgesLocked (band, on); }
    bool beginSweepDrag (int divider, bool highEnd) override { return processor.beginSweepDrag (divider, highEnd); }
    void dragSweepTo (float hz) override { processor.dragSweepTo (hz); }
    void endSweepDrag() override { processor.endSweepDrag(); }
    juce::String sweepDescription (int divider) const override
    {
        // Which LFO a range belongs to (for the lane's tooltip).
        for (int b : { divider, divider + 1 })
            for (int edge : { b == divider ? 1 : 0, 2, 3 })
                if (const int lfo = processor.findEdgeLfo (b, edge); lfo >= 0)
                    return "LFO " + juce::String (lfo + 1) + " of band " + juce::String (b + 1) + " (" + TriadProcessor::edgeName (edge).toLowerCase() + ")";
        return {};
    }
private:
    TriadProcessor& processor;
};
}
std::unique_ptr<CrossoverHost> makeCrossoverHost (TriadProcessor& p) { return std::make_unique<TriadCrossoverHost> (p); }

// ---- Name prompt ----------------------------------------------------------------------------------
NamePrompt::NamePrompt()
{
    setInterceptsMouseClicks (true, true);
    text.onReturnKey = [this] { finish (true); };
    text.onEscapeKey = [this] { finish (false); };
    text.onTextChange = [this] { repaint (text.getBounds()); };   // (the pen goes along)
    addAndMakeVisible (text);
    saveButton.onClick = [this] { finish (true); };
    cancelButton.onClick = [this] { finish (false); };
    addAndMakeVisible (saveButton);
    addAndMakeVisible (cancelButton);
    stitch::setHint (saveButton, "Keep it"); stitch::setHint (cancelButton, "Leave it");
}
void NamePrompt::show (const juce::String& t, const juce::String& initial, std::function<void (const juce::String&)> onSave)
{
    title = t;
    callback = std::move (onSave);
    lookAndFeelChanged();
    text.setText (initial, false);
    text.setCaretPosition (0); text.setHighlightedRegion ({ 0, initial.length() });
    setVisible (true);
    toFront (true);
    if (isShowing()) text.grabKeyboardFocus();
    repaint();
}
void NamePrompt::finish (bool save)
{
    const auto name = juce::File::createLegalFileName (text.getText().trim());
    setVisible (false);
    if (save && name.isNotEmpty() && callback) callback (name);
}
void NamePrompt::paint (juce::Graphics& g)
{
    // As Sound Stitch asks for a name (862): no box, a quiet question, the name in large thin letters.
    g.fillAll (juce::Colours::black.withAlpha (0.88f));
    g.setColour (triad::stitch::quiet (0.5f)); g.setFont (stitch::body (14.0f, true));
    g.drawText (title, text.getBounds().translated (0, -34).withHeight (24), juce::Justification::centred, false);
}
// The pen (862): lit while the name is being typed, there under the mouse too; it nods when the mouse comes.
juce::Point<float> NamePrompt::penPlace() const
{
    const auto r = text.getBounds().toFloat(); const float w = juce::jmin (r.getWidth() - 60.0f, juce::GlyphArrangement::getStringWidth (stitch::light (34.0f), text.getText()));
    return { r.getCentreX() + w * 0.5f + 26.0f, r.getCentreY() };
}
void NamePrompt::timerCallback()
{
    const bool in = text.isMouseOver (true); const float was = penShown(); if (in && over <= 0.0f) overSince = juce::Time::getMillisecondCounterHiRes() * 0.001;
    over = juce::jlimit (0.0f, 1.0f, over + (in ? 1.0f : -1.0f) / (60.0f * 0.18f)); if (over > 0.0f || ! juce::exactlyEqual (was, penShown())) repaint (text.getBounds());
}
void NamePrompt::paintOverChildren (juce::Graphics& g)
{
    const bool typing = text.hasKeyboardFocus (true); stitch::drawPen (g, penPlace(), typing ? stitch::accent() : triad::stitch::quiet (0.97f), penShown(), over > 0.0f ? juce::Time::getMillisecondCounterHiRes() * 0.001 - overSince : -1.0);
}
void NamePrompt::resized()
{
    text.setBounds (getLocalBounds().withSizeKeepingCentre (juce::jmin (720, getWidth() - 60), 54).translated (0, -14));
    const int y = text.getBottom() + 14, middle = getWidth() / 2; cancelButton.setBounds (middle - 76, y, 70, 30); saveButton.setBounds (middle + 10, y, 60, 30);
}
void NamePrompt::lookAndFeelChanged()
{
    stitch::setSurface (*this, juce::Colours::black);
    for (auto* b : { &saveButton, &cancelButton }) { b->setLookAndFeel (&triad::stitch::words()); b->setColour (juce::TextButton::buttonOnColourId, stitch::accent()); }
    saveButton.setToggleState (true, juce::dontSendNotification);   // (the one Return presses: lit)
    stitch::typeLook (text, stitch::accent(), juce::Justification::centred, juce::Colours::black);
    text.applyFontToAllText (stitch::light (34.0f), true); text.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
}

// ---- Header buttons ---------------------------------------------------------------------------------
void TriadEditor::PresetButton::paintButton (juce::Graphics& g, bool over, bool)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (over ? currentPalette.paletteButton.interpolatedWith (currentPalette.text, 0.02f) : currentPalette.paletteButton);
    g.fillRoundedRectangle (r, 5.0f);
    auto area = getLocalBounds().reduced (10, 0);
    g.setColour (dimTextColour);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("PRESET", area.removeFromLeft (52), juce::Justification::centredLeft);
    juce::Path arrow;
    const float ax = (float) getWidth() - 18.0f, ay = (float) getHeight() * 0.5f;
    arrow.addTriangle (ax - 5.0f, ay - 2.5f, ax + 5.0f, ay - 2.5f, ax, ay + 3.5f);
    g.fillPath (arrow);
    g.setColour (textColour);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawFittedText (presetName.isNotEmpty() ? presetName : "Init", area.withTrimmedRight (20), juce::Justification::centredLeft, 1, 0.8f);
}

// ---- Editor -----------------------------------------------------------------------------------------
TriadEditor::TriadEditor (TriadProcessor& p)
    : AudioProcessorEditor (p), processor (p), frequencyDisplay (makeCrossoverHost (p)), lfoPage (p), matrixPage (p)
{
    triad::live::menusKnowEffects();
    // Sound Stitch's look (Thomas, 25 Dec 2026): its colours for everything that reads Triad's palette.
    triad::stitch::enabled() = true;
    triad::stitch::applyPalette();
    look.applyTheme();
    look.setDefaultSansSerifTypeface (stitch::body (13.0f, true).getTypefacePtr());   // Inter for every word drawn with the default font
    setLookAndFeel (&look);
    addAndMakeVisible (content);
    for (int i = 0; i < 3; ++i)
    {
        tabButtons[(size_t) i]->onClick = [this, i] { setTab ((Tab) i); };
        content.addAndMakeVisible (*tabButtons[(size_t) i]);
    }
    content.addAndMakeVisible (mark);
    stitch::setHint (*tabButtons[0], "Split it, add effects");
    stitch::setHint (*tabButtons[1], "Draw how knobs move");
    stitch::setHint (*tabButtons[2], "Which LFO moves what");
    presetButton.onClick = [this] { showPresetMenu(); };
    content.addChildComponent (presetButton);
    presetBar = stitch::makePresetBar ([this] (int step) { stepPreset (step); }, [this] { showPresetMenu(); });
    presetBar->setTitle ("Presets");
    content.addAndMakeVisible (*presetBar);
    stitch::setHint (*presetBar, "All presets");
    presetMenu = stitch::makePresetMenu (*presetBar, [this] (int id) { presetPicked (id); }, [this] (int id, bool on) { settings->setFavouritePreset (presetKey (id), on); }); stitch::setPresetMenuAny (*presetMenu, settings->getPresetsWithAny(), [this] (bool any) { settings->setPresetsWithAny (any); }); stitch::setPresetMenuWish (*presetMenu, [this] (const stitch::PresetWish& w) { presetWish (w); });
    stitch::setHint (undoButton, "Undo");
    stitch::setHint (redoButton, "Redo");
    saveButton.onClick = [this]
    {
        const auto current = processor.getPresetName();
        juce::Component::SafePointer<TriadEditor> safe (this);
        juce::ignoreUnused (safe); askWhereToSave (current.isNotEmpty() && current != "Init" ? current : juce::String());
    };
    content.addAndMakeVisible (saveButton);
    content.addAndMakeVisible (mutateIcon); mutateIcon.onMutate = [this] { mutate(); }; mutateIcon.onMenu = [this] { openMutateMenu(); }; mutateNote.onBack = [this] { mutateBack(); }; mutateNote.onShown = [this] (bool on) { mutateIcon.setQuiet (on); };
    gearButton.onClick = [this] { openSettings(); };
    content.addAndMakeVisible (gearButton); updateDot.over (gearButton);
    undoButton.onClick = [this] { undo(); };
    redoButton.onClick = [this] { redo(); };
    content.addAndMakeVisible (undoButton);
    content.addAndMakeVisible (redoButton);
    content.addAndMakeVisible (bandsPage);
    bandsPage.addAndMakeVisible (frequencyDisplay);
    frequencyDisplay.applyStitchLook();
    frequencyDisplay.onEditBandLfo = [this] (int band) { showLfo (band, -1); };
    frequencyDisplay.onLinkEdges = [this] (int band, int edge) { linkEdgesToLfo (band, edge); };
    frequencyDisplay.onDrawMove = [this] (int band) { drawMove (band); };
    frequencyDisplay.onTogglePre = [this] { togglePre(); };
    frequencyDisplay.onTogglePost = [this] { togglePost(); };
    lfoPage.askName = [this] (const juce::String& title, const juce::String& initial, std::function<void (const juce::String&)> done)
    {
        // (0.29.0: the page a preset is named on, for shapes too)
        triad::stitch::NameSheet::Ask a; a.title = title; a.empty = "Name this shape"; a.text = initial; a.go = title.startsWith ("Rename") ? "Rename" : "Save";
        a.done = [done = std::move (done)] (const juce::String& name, int, bool) -> juce::String { if (name.isEmpty()) return "It needs a name"; done (name); return {}; }; nameSheet.show (std::move (a));
    };
    viewport.setViewedComponent (&stripHolder, false);
    viewport.setScrollBarsShown (false, true);
    viewport.setScrollBarThickness (10);   // easy to take hold of; drawn as a fine line in the middle
    viewport.getHorizontalScrollBar().setLookAndFeel (&bandScroll);
    bandScroll.columns = [this]
    {
        std::vector<BandScroll::Column> all; const float whole = (float) juce::jmax (1, stripHolder.getWidth()), half = 0.5f * (float) stripGap; const auto add = [&] (const BandStrip& s, juce::Colour c) { all.push_back ({ ((float) s.getX() - half) / whole, ((float) s.getRight() + half) / whole, c }); };
        if (preStrip != nullptr) add (*preStrip, triad::stitch::quiet (0.75f)); for (const auto& s : strips) add (*s, triad::ui::bandColour (s->getBand())); if (postStrip != nullptr) add (*postStrip, triad::stitch::quiet (0.75f));
        for (auto& c : all) { c.from = juce::jmax (0.0f, c.from); c.to = juce::jmin (1.0f, c.to); } return all;
    };
    bandsPage.addAndMakeVisible (viewport);
    content.addChildComponent (lfoPage);
    content.addChildComponent (matrixPage);
    matrixPage.onEditLfo = [this] (int band, int lfo) { setTab (Tab::lfo); lfoPage.select (band, lfo); };
    status.setFont (stitch::body (11.5f));
    status.setColour (juce::Label::textColourId, triad::stitch::quiet (0.45f));
    content.addAndMakeVisible (status);
    content.addAndMakeVisible (mutateLights); content.addChildComponent (mutateNote);   // (over the bands, under everything that opens)
    content.addChildComponent (prompt); content.addChildComponent (nameSheet);
    SettingsPanel::apply (*settings);
    startGrid = settings->getLfoStart();
    settingsPanel.window.setScale = [this] (double s) { setScale (s); };
    settingsPanel.window.changed = [this] { settingsChanged(); };
    settingsPanel.window.takeColours = [this] { look.applyTheme(); sendLookAndFeelChange(); };
    settingsPanel.window.hearClick = [this] (int i) { processor.getCountIn().hear (i); };
    settingsPanel.window.keepAsStart = [this] { useCurrentSettingsAtStartup(); };
    settingsPanel.window.lookForPlugins = [this] { catalog->refresh(); };
    settingsPanel.window.rescanPlugins = [this] { catalog->rescanAll(); };
    settingsPanel.window.addFolder = [this] { addPluginFolder(); };
    settingsPanel.window.configureList = [this] { catalog->configure (settings->getFolders(), settings->getAutoCheck()); };
    settingsPanel.window.progress = [this] { return catalog->getProgress(); }; settingsPanel.window.bundles = [this] { return catalog->getBundles(); }; settingsPanel.window.skip = [this] (const juce::StringArray& n) { catalog->setSkipped (n); };
    content.addChildComponent (settingsPanel);
    content.addChildComponent (pluginSearch);
    content.addChildComponent (*presetMenu);
    hints = stitch::makeHints (content);   // (the last: over everything)
    catalog->addChangeListener (this);
    rebuildStrips();
    setTab (Tab::bands);
    setScale (settings->getScale());
    CrossoverDisplay::ghostMovement = settings->getGhostMovement();
    timerCallback();
    startTimerHz (15);   // labels, status, structure; the meters and dots move with the screen (animate)
}
TriadEditor::~TriadEditor()
{
    stopTimer();
    catalog->removeChangeListener (this);
    processor.closeWindows();
    setLookAndFeel (nullptr);
}
void TriadEditor::setScale (double s)
{
    scale = juce::jlimit (0.75, 1.5, s);
    content.setTransform (juce::AffineTransform::scale ((float) scale));
    setSize (juce::roundToInt (logicalWidth * scale), juce::roundToInt (logicalHeight * scale));
}
void TriadEditor::paint (juce::Graphics& g) { g.fillAll (background); }
void TriadEditor::themeChanged()
{
    // A new theme (chosen here, in another Triad, Triad Time or Triad Split): re-colour and redraw everything.
    if (triad::stitch::enabled()) triad::stitch::applyPalette();   // (Sound Stitch's look: its colours)
    look.applyTheme();
    // (The strips and the matrix take the bands' colours in lookAndFeelChanged, at once. The LFO page is made again, once the mouse is let go: a preset
    // in the settings is taken while the button is still down, and until 0.27.0 nothing came back for it.)
    sendLookAndFeelChange();
    bandsRecoloured();
    repaint();
}
void TriadEditor::bandsRecoloured()
{
    if (drawnBands == triad::ui::bandPalette() || builtCount <= 0 || juce::Component::isMouseButtonDownAnywhere()) return;
    drawnBands = triad::ui::bandPalette();
    lfoPage.select (lfoPage.getBand(), lfoPage.getLfo());
}
void TriadEditor::resized()
{
    content.setBounds (0, 0, logicalWidth, logicalHeight);
    layoutContent();
}
void TriadEditor::paintContent (juce::Graphics& g)
{
    g.fillAll (stitch::page());   // (the mark, the name and the version are the HeaderMark's)
}
void TriadEditor::layoutContent()
{
    mark.setBounds (margin - 15, 2, mark.width(), 50);
    int x = juce::jmax (172, mark.getRight() + 2);
    for (auto* t : tabButtons) { t->setBounds (x, 11, t->width(), 32); x += t->width() + 10; }
    presetBar->setBounds (logicalWidth / 2 + 54, 3, 288, 50);   // as wide as in Sound Stitch
    presetButton.setBounds (presetBar->getBounds());
    gearButton.setBounds (logicalWidth - margin - 26, 14, 26, 26); updateDot.follow (gearButton);
    saveButton.setBounds (gearButton.getX() - 36, 14, 26, 26); mutateIcon.setTopLeftPosition (saveButton.getX() - 36 + 13 - (int) mutateIcon.centre().x, 27 - (int) mutateIcon.centre().y); mutateLights.setBounds (0, 0, logicalWidth, logicalHeight);   // (Mutate, Save, Settings)
    redoButton.setBounds (presetBar->getX() - 46, 14, 34, 26);
    undoButton.setBounds (redoButton.getX() - 38, 14, 34, 26);
    const auto page = juce::Rectangle<int> (margin, headerHeight + 8, logicalWidth - 2 * margin, logicalHeight - headerHeight - 8 - 30);
    bandsPage.setBounds (page.withBottom (logicalHeight - 2));   // (0.31.0: down to the edge; what happened is told in the row over the bands)
    lfoPage.setBounds (page);
    matrixPage.setBounds (page);
    // 0.25.0 (Thomas): the picture further down, the bands' effects lower and their volume and mix a little smaller.
    const int pictureHeight = CrossoverDisplay::splitterStyle ? 392 : displayHeight;
    frequencyDisplay.setBounds (0, CrossoverDisplay::splitterStyle ? -6 : 0, page.getWidth(), pictureHeight);
    viewport.setBounds (0, frequencyDisplay.getBottom(), page.getWidth(), bandsPage.getHeight() - frequencyDisplay.getBottom());
    status.setBounds (tab == Tab::bands ? juce::Rectangle<int> (margin + 262, page.getY() + frequencyDisplay.getBottom() - 29, 352, 24) : juce::Rectangle<int> (margin, logicalHeight - 28, logicalWidth - 2 * margin, 24)); status.setJustificationType (tab == Tab::bands ? juce::Justification::centred : juce::Justification::centredLeft);
    prompt.setBounds (0, 0, logicalWidth, logicalHeight); nameSheet.setBounds (0, 0, logicalWidth, logicalHeight);
    settingsPanel.setBounds (0, 0, logicalWidth, logicalHeight); if (settingsPanel.isVisible()) settingsPanel.toFront (false);
    pluginSearch.setBounds (0, 0, logicalWidth, logicalHeight);
    presetMenu->setBounds (0, headerHeight, logicalWidth, logicalHeight - headerHeight);
    hints->setBounds (0, 0, logicalWidth, logicalHeight);
    layoutStrips();
}
void TriadEditor::setTab (Tab t)
{
    tab = t;
    for (int i = 0; i < 3; ++i) tabButtons[(size_t) i]->setToggleState ((int) t == i, juce::dontSendNotification);
    bandsPage.setVisible (t == Tab::bands);
    lfoPage.setVisible (t == Tab::lfo);
    matrixPage.setVisible (t == Tab::matrix);
    if (t == Tab::lfo) lfoPage.refresh();
    if (t == Tab::matrix) matrixPage.refresh();
    if (getWidth() > 0) layoutContent();
}
void TriadEditor::rebuildStrips()
{
    strips.clear();
    builtCount = processor.getBandCount();
    for (int b = 0; b < builtCount; ++b)
    {
        strips.push_back (std::make_unique<BandStrip> (processor, *this, b));
        stripHolder.addAndMakeVisible (*strips.back());
    }
    if (preStrip == nullptr)
    {
        preStrip = std::make_unique<BandStrip> (processor, *this, TriadProcessor::preBand);
        stripHolder.addAndMakeVisible (*preStrip);
        postStrip = std::make_unique<BandStrip> (processor, *this, TriadProcessor::postBand);
        stripHolder.addAndMakeVisible (*postStrip);
    }
    updateChains();
    layoutStrips();
    frequencyDisplay.refresh();
}
void TriadEditor::toggleChain (int band)
{
    // Pre, Post: there; pressed again while one is there: back to the bands.
    const bool pre = band == TriadProcessor::preBand; if (tab != Tab::bands) setTab (Tab::bands); finishGlide();
    showColumn ((pre ? isPreShown() : isPostShown()) ? 1 : pre ? 0 : (int) strips.size() + 1); updateChains();
}
bool TriadEditor::isSeen (const BandStrip* s) const { if (s == nullptr || s->getWidth() <= 0) return false; const auto x = juce::Range<int> (viewport.getViewPositionX(), viewport.getViewPositionX() + viewport.getViewWidth()).getIntersectionWith ({ s->getX(), s->getRight() }); return x.getLength() * 5 > s->getWidth() * 3; }
void TriadEditor::showColumn (int column, bool glide)
{
    const int most = juce::jmax (0, stripHolder.getWidth() - viewport.getViewWidth()), to = juce::jlimit (0, most, column * placedAt);
    if (glide && isShowing()) { glideAt = viewport.getViewPositionX(); glideTo = to; glideSet = viewport.getViewPositionX(); } else { glideTo = -1.0; viewport.setViewPosition (to, 0); }
}
void TriadEditor::updateChains()
{
    for (int band : { TriadProcessor::preBand, TriadProcessor::postBand })
    {
        int effects = 0; for (int s = 0; s < processor.getSlotCount (band); ++s) effects += processor.getSlotInfo (band, s).hasContent ? 1 : 0;
        // Lit while it is the one that was gone to (with one band all three are in sight, and none of them is).
        const bool pre = band == TriadProcessor::preBand, lit = strips.size() > 1 && (pre ? isPreShown() : isPostShown()); if (pre) frequencyDisplay.setPreState (lit, effects); else frequencyDisplay.setPostState (lit, effects);
    }
}
int TriadEditor::stripOrigin() const { return placedAt; }
void TriadEditor::layoutStrips()
{
    // Pre, the bands, Post. As wide as the bands need it (Pre and Post stand outside, left and right); one band: all three of them are in sight.
    // 0.29.0 (Thomas: "can't see what plugins are ... keep the band area size the same when adding a band"): never narrower than with four of them; with more the row is scrolled sideways.
    const int available = viewport.getWidth(), n = juce::jmax (1, (int) strips.size()), seen = BandStrip::inSight (n);
    const int width = BandStrip::columnWidth (available, n), step = width + stripGap, total = n == 1 ? available : (n + 2) * step - stripGap + juce::jmax (0, available - (seen * step - stripGap));   // (at the right end Post stands where the last band stood)
    const double column = placed && placedAt > 0 && stripHolder.getWidth() > available ? (double) viewport.getViewPositionX() / (double) placedAt : 1.0;
    const int height = juce::jmax (100, viewport.getHeight() - 10);
    stripHolder.setSize (total, height); placedAt = step;
    if (preStrip != nullptr) preStrip->setBounds (0, 0, width, height);   // PRE first: it runs before the bands
    if (available > 60) { if (glideTo < 0.0) viewport.setViewPosition (juce::roundToInt (column * step), 0); placed = true; }
    const int origin = step;
    // While a band is dragged, the others make room where it would land.
    int position = 0;
    for (int i = 0; i < (int) strips.size(); ++i)
    {
        if (drag.active && i == drag.band) continue;
        if (drag.active && position == drag.target) ++position;
        strips[(size_t) i]->setBounds (origin + position * (width + stripGap), 0, width, height);
        ++position;
    }
    if (drag.active && drag.band >= 0 && drag.band < (int) strips.size())
        strips[(size_t) drag.band]->setSize (width, height);
    if (postStrip != nullptr) postStrip->setBounds (origin + (int) strips.size() * (width + stripGap), 0, width, height);   // POST last: it runs after them
}
void TriadEditor::timerCallback()
{
    if (processor.getBandCount() != builtCount) rebuildStrips();
    bandsRecoloured();
    {
        // What a click on the latency lists: each band's and the effects in it. Bands play side by side, so the slowest one
        // sets Triad's delay (the others wait for it).
        juce::StringArray lines;
        const double sr = juce::jmax (1.0, processor.getSampleRateForDisplay());
        auto ms = [sr] (int samples) { return triad::ui::formatMs (1000.0 * samples / sr); };
        for (int b = -1; b <= builtCount; ++b)
        {
            const int index = b < 0 ? TriadProcessor::preBand : b == builtCount ? TriadProcessor::postBand : b;
            juce::StringArray effects;
            int chain = 0;
            for (int s = 0; s < processor.getSlotCount (index); ++s)
                if (const auto info = processor.getSlotInfo (index, s); info.latency > 0) { effects.add (info.name + " " + ms (info.latency)); chain += info.latency; }
            if (chain > 0)
                lines.add ((TriadProcessor::isExtraChain (index) ? juce::String (b < 0 ? "Pre" : "Post") : "Band " + juce::String (b + 1)) + "  " + ms (chain) + "  (" + effects.joinIntoString (", ") + ")");
        }
        frequencyDisplay.setLatency (processor.getLatencySamples(), sr, lines.joinIntoString ("\n"));
    }
    if (tab == Tab::bands)
    {
        const auto cuts = processor.effectiveCrossovers();
        for (auto& strip : strips) strip->update (cuts, builtCount, processor.nyquistFrequency());
        updateChains();
        preStrip->update (cuts, builtCount, processor.nyquistFrequency());
        postStrip->update (cuts, builtCount, processor.nyquistFrequency());
        frequencyDisplay.refreshIfChanged();
    }
    else if (tab == Tab::lfo) lfoPage.refresh();
    else matrixPage.refresh();
    if (const auto name = processor.getPresetName(); name != presetButton.presetName) { presetButton.presetName = name; presetButton.repaint(); }
    if (const auto name = processor.getPresetName().isNotEmpty() ? processor.getPresetName() : juce::String ("Init");
        name != shownPreset || ++presetScan >= 30)   // the folder: when the preset changes, else every 2 seconds
    {
        shownPreset = name;
        presetScan = 0;
        stitch::setPresetBar (*presetBar, name, presetIndex());   // Init first, then the presets in the menu's order
        if (stitch::isPresetMenuOpen (*presetMenu)) stitch::setPresetMenuCurrent (*presetMenu, name == "Init" ? juce::String() : name);
    }
    {
        undoButton.setEnabled (processor.canUndo());
        redoButton.setEnabled (processor.canRedo());
    }
    juce::String text;
    for (int b = -1; b <= builtCount && text.isEmpty(); ++b)
    {
        const int index = b < 0 ? TriadProcessor::preBand : b == builtCount ? TriadProcessor::postBand : b;
        for (int s = 0; s < processor.getSlotCount (index); ++s)
            if (auto info = processor.getSlotInfo (index, s); info.status.isNotEmpty())
            {
                text = (TriadProcessor::isExtraChain (index) ? TriadProcessor::chainName (index) : "Band " + juce::String (b + 1)) + " / Slot "
                     + juce::String (s + 1) + ": " + info.status;
                break;
            }
    }
    if (text.isEmpty() && catalog->isScanning()) text = catalog->getProgress();
    if (text.isEmpty()) text = processor.getStatus();
    // (Less text: no standing explanation here; the tooltips have it.)
    status.setText (text, juce::dontSendNotification);
}
void TriadEditor::animate (double frameTime)
{
    // Every frame of the screen: 120 a second on a ProMotion screen while the computer keeps up, else 60 (FramePacer).
    // The meters' ballistics follow the clock. Whatever the DAW automates (dividers, slopes, band edges) moves here too.
    const double dt = lastFrame > 0.0 ? juce::jlimit (0.0, 0.1, frameTime - lastFrame) : 1.0 / 60.0;
    if (! pacer->due (lastFrame, frameTime)) return;
    const FramePacer::Timed timed (*pacer);
    const auto meters = processor.takeMeters();
    {
        // The mark's three mounds: the lows, the middle and the highs (three bands: each its own).
        std::array<float, 3> peaks {}; const int n = juce::jmax (1, processor.getBandCount()); for (int b = 0; b < n; ++b) { auto& p = peaks[(size_t) juce::jlimit (0, 2, n == 1 ? 1 : juce::roundToInt (2.0f * (float) b / (float) (n - 1)))]; p = juce::jmax (p, meters.bands[(size_t) b]); }
        mark.hear (peaks);
    }
    pacer->setAudioLoad (meters.cpu);
    frequencyDisplay.setMeters (meters.input, meters.output, meters.cpu, dt);
    if (tab == Tab::matrix) matrixPage.animate (dt);
    if (tab == Tab::bands)
    {
        bandScroll.follow (viewport.getHorizontalScrollBar(), dt);
        if (processor.getBandCount() == builtCount)
        {
            frequencyDisplay.refreshIfChanged();
            const auto cuts = processor.effectiveCrossovers();   // as set: they stay put while LFOs move the edges (0.19.0)
            for (auto& strip : strips) strip->updateEdges (cuts, builtCount, processor.nyquistFrequency());
        }
        for (auto& strip : strips) strip->animate (meters.bands[(size_t) strip->getBand()], dt);
        preStrip->animate (0.0f, dt); postStrip->animate (0.0f, dt);
        if (glideTo >= 0.0)
        {
            if (viewport.getViewPositionX() != glideSet) glideTo = -1.0;   // scrolled by hand meanwhile
            else { glideAt += (glideTo - glideAt) * (1.0 - std::exp (-dt * 13.0)); const bool there = std::abs (glideTo - glideAt) < 0.6; if (there) glideAt = glideTo; viewport.setViewPosition (juce::roundToInt (glideAt), 0); glideSet = viewport.getViewPositionX(); if (there) glideTo = -1.0; }
            updateChains();
        }
    }
}
void TriadEditor::changeListenerCallback (juce::ChangeBroadcaster*) { timerCallback(); }
void TriadEditor::setCrossoverFrequency (int index, float hz) { frequencyDisplay.setCrossoverValue (index, hz); }

void TriadEditor::undo()
{
    processor.undo();
    timerCallback();   // the bands, slots and pages as they are now
}
void TriadEditor::redo()
{
    processor.redo();
    timerCallback();
}
void TriadEditor::linkEdgesToLfo (int band, int edge)
{
    // "~ Link to LFO" (0.18.0): the band's edge to an LFO of the band (made the first time), shown in the LFO tab.
    const int lfo = processor.linkEdgesToLfo (band, edge);
    if (lfo < 0) return;
    setTab (Tab::lfo);
    lfoPage.select (band, lfo);
}
void TriadEditor::showLfo (int band, int slot)
{
    setTab (Tab::lfo);
    lfoPage.select (band, slot < 0 ? juce::jmax (0, processor.getBandLfo (band)) : processor.getSlotLfo (band, slot));
}

// ---- Moving bands -------------------------------------------------------------------------------------
void TriadEditor::bandDrag (int band, const juce::MouseEvent& e, int phase)
{
    auto* strip = getStrip (band);
    if (strip == nullptr) return;
    const auto position = e.getEventRelativeTo (&stripHolder).position;
    if (phase == 0)
    {
        drag = Drag { band, position.x, strip->getX(), false, band };
        return;
    }
    if (drag.band != band) return;
    if (phase == 1)
    {
        if (! drag.active && std::abs (position.x - drag.startMouse) < 6.0f) return;
        if (! drag.active) { drag.active = true; strip->setLifted (true); strip->toFront (false); }
        const int origin = stripOrigin();
        const int x = juce::jlimit (origin, juce::jmax (origin, stripHolder.getWidth() - strip->getWidth()),
                                    drag.startX + juce::roundToInt (position.x - drag.startMouse));
        strip->setTopLeftPosition (x, 0);
        drag.target = juce::jlimit (0, (int) strips.size() - 1, juce::roundToInt ((float) (x - origin) / (float) (strip->getWidth() + stripGap)));
        layoutStrips();
        const auto inView = e.getEventRelativeTo (&viewport).getPosition();
        viewport.autoScroll (inView.x, inView.y, 40, 14);
        return;
    }
    const bool moved = drag.active && drag.target != band && drag.target >= 0;
    const int target = drag.target;
    strip->setLifted (false);
    drag = {};
    if (moved) processor.moveBand (band, target);
    layoutStrips();
    timerCallback();
}

// ---- Effect list --------------------------------------------------------------------------------------
bool TriadEditor::isFavourite (const juce::String& format, const juce::String& name)
{
    return settings->isFavourite (TriadSettings::favouriteKey (format, name));
}
void TriadEditor::setFavourite (const juce::String& format, const juce::String& name, bool on)
{
    settings->setFavourite (TriadSettings::favouriteKey (format, name), on);
    processor.setStatus ((on ? "Added to FAVORITES: " : "Removed from FAVORITES: ") + name);
}
juce::String TriadEditor::favouriteTypeOf (const EffectEntry& e, const std::vector<EffectEntry>& all) const
{
    if (const auto set = settings->getFavouriteType (TriadSettings::favouriteKey (e.format, e.name)); triad::effectTypes().contains (set)) return set;
    auto category = e.description.category;
    if (e.format == "AU")
        for (const auto& other : all)
            if (other.format == "VST3" && other.name.equalsIgnoreCase (e.name)) { category = other.description.category; break; }
    return triad::effectType (category, e.name);
}
juce::String TriadEditor::getFavouriteType (const juce::String& format, const juce::String& name)
{
    const auto list = effectList();
    for (const auto& e : *list)
        if (e.format == format && e.name == name) return favouriteTypeOf (e, *list);
    const auto set = settings->getFavouriteType (TriadSettings::favouriteKey (format, name));
    return set.isNotEmpty() ? set : triad::effectType ({}, name);
}
void TriadEditor::setFavouriteType (const juce::String& format, const juce::String& name, const juce::String& type)
{
    const auto key = TriadSettings::favouriteKey (format, name);
    settings->setFavouriteType (key, {});
    if (getFavouriteType (format, name) != type) settings->setFavouriteType (key, type);   // only when it differs from the plug-in's own
    processor.setStatus (name + " is listed under " + type + " in FAVORITES");
}
std::shared_ptr<std::vector<EffectEntry>> TriadEditor::effectList (int* builtIns) const
{
    // Triad's built-in effect first (Triad Time), then everything installed (an installed Triad Time is the same
    // effect: only the built-in one is listed).
    auto list = std::make_shared<std::vector<EffectEntry>>();
    for (const auto& d : TriadBuiltInFormat::effects())
    {
        EffectEntry e;
        e.description = d;
        e.name = d.name;
        e.manufacturer = d.manufacturerName;
        e.format = TriadTime::formatName;
        list->push_back (e);
    }
    if (builtIns != nullptr) *builtIns = (int) list->size();
    for (auto& e : catalog->getEffects())
        if (! (e.name == "Triad Time" && e.manufacturer == "Thomas Ross")) list->push_back (std::move (e));
    return list;
}
void TriadEditor::loadEntry (int band, int slot, const EffectEntry& e)
{
    // Loading opens the effect's window straight away: one less click.
    if (e.loadByFile) processor.loadFile (band, slot, juce::File (e.description.fileOrIdentifier), true, e.name);
    else processor.loadEffect (band, slot, e.description, true);
    timerCallback();
}
void TriadEditor::openPluginSearch (int band, int slot, const juce::String& typed)
{
    if (! TriadProcessor::isExtraChain (band)) band = juce::jlimit (0, juce::jmax (0, processor.getBandCount() - 1), band);
    const bool newSlot = slot >= processor.getSlotCount (band);
    const auto name = TriadProcessor::isExtraChain (band) ? TriadProcessor::chainName (band) : "Band " + juce::String (band + 1);
    auto list = effectList();
    juce::Component::SafePointer<TriadEditor> safe (this);
    // What each does: a VST3 says it itself; an Audio Unit is what its VST3 is.
    auto kinds = std::make_shared<std::map<juce::String, juce::String>>(); for (const auto& e : *list) if (e.format == "VST3") kinds->emplace (e.name.toLowerCase(), e.description.category);
    pluginSearch.window.typeOf = [safe, kinds] (const EffectEntry& e)
    {
        if (safe != nullptr) if (const auto set = safe->settings->getFavouriteType (TriadSettings::favouriteKey (e.format, e.name)); triad::effectTypes().contains (set)) return set;
        const auto same = e.format == "AU" ? kinds->find (e.name.toLowerCase()) : kinds->end(); return triad::effectType (same != kinds->end() ? same->second : e.description.category, e.name);
    };
    pluginSearch.window.lookForNew = [safe] { if (safe != nullptr) safe->catalog->refresh(); };
    pluginSearch.window.rescan = [safe] { if (safe != nullptr) safe->catalog->rescanAll(); };
    pluginSearch.window.browse = [safe, band, slot] { if (safe != nullptr) safe->browse (band, slot); };
    pluginSearch.window.addEmptySlot = nullptr;
    if (newSlot) pluginSearch.window.addEmptySlot = [safe, band] { if (safe != nullptr) { safe->processor.addSlot (band); safe->timerCallback(); } };
    pluginSearch.window.entriesNow = [safe] { return safe != nullptr ? safe->effectList() : std::make_shared<std::vector<EffectEntry>>(); };
    pluginSearch.window.progress = [safe] { return safe != nullptr && safe->catalog->isScanning() ? safe->catalog->getProgress() : juce::String(); };
    pluginSearch.tint = TriadProcessor::isExtraChain (band) ? triad::stitch::accent() : triad::ui::bandColour (band);
    pluginSearch.open (list, newSlot ? name : name + ", slot " + juce::String (slot + 1), typed,
                       [safe] (const EffectEntry& e) { return safe != nullptr && safe->isFavourite (e.format, e.name); },
                       [safe, band, slot] (int index)
                       {
                           if (safe == nullptr) return;
                           if (const auto* e = safe->pluginSearch.getEntry (index)) { const auto entry = *e; safe->loadEntry (band, slot, entry); }
                       },
                       [safe] (const EffectEntry& e, bool on) { if (safe != nullptr) safe->setFavourite (e.format, e.name, on); });
}
// The + (and "Replace"): the search opens at once (0.26.0).
void TriadEditor::chooseEffect (int band, int slot, juce::Component&) { openPluginSearch (band, slot); }
void TriadEditor::browse (int band, int slot)
{
    chooser = std::make_unique<juce::FileChooser> ("Select a VST3 or AU effect", juce::File(), "*.vst3;*.component");
    juce::Component::SafePointer<TriadEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectDirectories,
        [safe, band, slot] (const juce::FileChooser& c)
        {
            if (safe == nullptr || c.getResult() == juce::File()) return;
            safe->processor.loadFile (band, slot, c.getResult(), true);
            safe->timerCallback();
        });
}

// ---- Presets ------------------------------------------------------------------------------------------
bool TriadEditor::savePreset (const juce::String& name, const juce::String& place)
{
    const auto folder = place.isEmpty() ? TriadSettings::presetFolder() : TriadSettings::presetFolder().getChildFile (place);
    folder.createDirectory();
    processor.setPresetName (name);
    lastPreset = folder.getChildFile (name + ".triadpreset"); lastFactory = -1;
    const bool ok = processor.createPresetXml()->writeTo (lastPreset);
    processor.setStatus (ok ? "Saved preset " + name : "Could not save the preset in " + folder.getFullPathName());
    return ok;
}
// ---- MUTATE (0.29.0) -----------------------------------------------------------------------------------
void TriadEditor::mutate()
{
    namespace tree = triad::presetTree; const auto root = TriadSettings::presetFolder(); const auto place = tree::dayFolder(); const auto folder = root.getChildFile (place); const auto where = "Saved in " + tree::daySpoken (place); const auto menu = mutateMenu.lock();
    if (processor.getOriginalName().isEmpty()) { originalFile = lastPreset; originalFactory = lastFactory; }
    mixesBefore.clear(); for (int c = 0; c < (int) strips.size() + 2; ++c) { const int b = c < (int) strips.size() ? c : c == (int) strips.size() ? TriadProcessor::preBand : TriadProcessor::postBand; if (auto* s = getStrip (b)) for (int k = 0; k < s->getNumRows(); ++k) mixesBefore[{ b, k }] = s->getRow (k).shownValue(); }
    // Its name: the original's, with the next number that is free in the day's folder.
    auto made = processor.mutate (triad::mutation::Choice::fromText (settings->getMutation()), mutationChance, [&] (const juce::String& name)
    {
        const auto base = tree::clean (name).substring (0, 60); int next = 1; for (const auto& f : tree::presetsIn (folder)) { const auto n = f.getFileNameWithoutExtension(); if (n.startsWithIgnoreCase (base + " [Mutated ") && n.endsWithChar (']')) next = juce::jmax (next, n.substring (base.length() + 10).getIntValue() + 1); }
        return base + " [Mutated " + juce::String (next) + "]";
    });
    if (made.name.isEmpty())   // nothing in it may change
    {
        bool open = false; for (int b = 0; b < processor.getBandCount(); ++b) open = open || ! processor.isChainKept (b); const auto line = open ? juce::String ("Add an effect, or turn on New FX") : juce::String ("Every band is locked"); processor.setStatus ("Nothing to mutate. " + line);
        if (menu == nullptr) { mutateNote.show ("Nothing to mutate", line, {}); mutateNote.setBounds (juce::Rectangle<int> (mutateNote.wide(), triad::mutate::Note::high).withPosition (logicalWidth - 12 - mutateNote.wide(), 58).expanded (triad::mutate::Note::pad)); } return;
    }
    folder.createDirectory(); const auto file = folder.getChildFile (made.name + ".triadpreset"); const bool ok = made.file != nullptr && made.file->writeTo (file); if (ok) { lastPreset = file; lastFactory = -1; } processor.setStatus (ok ? where : "Could not save it in " + folder.getFullPathName()); shownPreset.clear();
    mutateIcon.hit(); timerCallback(); lightUp (made.touched); if (stitch::isPresetMenuOpen (*presetMenu)) stitch::refreshPresetMenu (*presetMenu, presetFolders());
    // What stayed: said once under its name, when something is locked.
    juce::StringArray kept; for (int b = 0; b < processor.getBandCount(); ++b) if (processor.isChainKept (b)) kept.add (juce::String (b + 1)); const auto line = ! ok ? juce::String ("It could not be saved") : where; if (menu != nullptr) { menu->mutated (made.name, line + "."); return; }
    mutateNote.show (made.name, kept.isEmpty() || ! ok ? line : where + (kept.size() == 1 ? ", band " + kept[0] + " stayed" : juce::String (", ") + juce::String (kept.size()) + " bands stayed"), processor.getOriginalName());
    mutateNote.setBounds (juce::Rectangle<int> (mutateNote.wide(), triad::mutate::Note::high).withPosition (logicalWidth - 12 - mutateNote.wide(), 58).expanded (triad::mutate::Note::pad));
}
void TriadEditor::mutateBack()
{
    if (! processor.goBackToOriginal()) return; lastPreset = originalFile; lastFactory = originalFactory; shownPreset.clear(); processor.setStatus ("Back to " + processor.getPresetName()); mutateLights.stop(); mutateNote.leave(); if (const auto menu = mutateMenu.lock()) menu->wentBack(); timerCallback();
}
void TriadEditor::openMutateMenu()
{
    if (mutateMenu.lock() != nullptr) { triad::ink::close(); return; } mutateNote.leave(); juce::Component::SafePointer<TriadEditor> safe (this); triad::mutate::Menu::Doors doors; doors.mutate = [safe] { if (safe != nullptr) safe->mutate(); }; doors.back = [safe] { if (safe != nullptr) safe->mutateBack(); }; doors.original = [safe] { return safe != nullptr ? safe->processor.getOriginalName() : juce::String(); };
    auto menu = std::make_shared<triad::mutate::Menu> (processor, *settings, std::move (doors)); mutateMenu = menu; mutateIcon.setOpen (true); triad::ink::show (triad::mutate::Menu::sheet (menu), mutateIcon, [safe] (int) { if (safe != nullptr) { safe->mutateIcon.setOpen (false); safe->timerCallback(); } }, false, mutateIcon.getLocalBounds().withTrimmedBottom (2));
}
// The lights go over what is seen of it: the plug-ins that changed, and the part of their bands they stand in.
void TriadEditor::lightUp (const std::vector<std::pair<int, int>>& touched)
{
    const int light = triad::mutate::lightNamed (settings->getMutationLight()); if (tab != Tab::bands || light == triad::mutate::noLight) { mutateLights.stop(); return; } triad::mutate::Scene scene; scene.me = mutateIcon.getPosition().toFloat() + mutateIcon.centre(); scene.room = content.getLocalBounds().toFloat(); scene.lamp = triad::stitch::menuLit (triad::stitch::accent()); const auto seen = content.getLocalArea (&viewport, viewport.getLocalBounds());
    std::vector<int> chains; chains.push_back (TriadProcessor::preBand); for (int b = 0; b < (int) strips.size(); ++b) chains.push_back (b); chains.push_back (TriadProcessor::postBand);
    for (int chain : chains)
    {
        auto* strip = getStrip (chain); if (strip == nullptr) continue; std::vector<int> slots; for (const auto& [c, s] : touched) if (c == chain && s >= 0 && s < strip->getNumRows() && std::find (slots.begin(), slots.end(), s) == slots.end()) slots.push_back (s); std::sort (slots.begin(), slots.end());
        const auto whole = content.getLocalArea (strip, strip->getUpperPart()).getIntersection (seen), rows = content.getLocalArea (strip, strip->getRowsArea()).getIntersection (seen); bool any = false; int foot = rows.getY();
        for (int s : slots) { auto& row = strip->getRow (s); const auto r = content.getLocalArea (&row, row.getLocalBounds()); if (r.getCentreY() < rows.getY() || r.getCentreY() > rows.getBottom() || ! rows.withHeight (r.getHeight()).withY (r.getY()).contains (r.reduced (r.getWidth() / 4, 0))) continue; triad::mutate::Goal q; q.r = r.toFloat(); q.band = chain; q.dot = r.getPosition().toFloat() + row.dotAt(); q.line = juce::Rectangle<float> (8.0f, (float) SlotRow::lineAt - 1.0f, (float) row.getWidth() - 16.0f, 2.0f) + r.getPosition().toFloat(); const double now = row.isModulated() ? row.shownValue() : processor.getSlotMix (chain, s); const auto before = mixesBefore.find ({ chain, s }); q.from = (float) (row.isModulated() || before == mixesBefore.end() ? now : before->second) * 0.01f; q.to = (float) now * 0.01f; scene.goals.push_back (std::move (q)); any = true; }
        for (int s = 0; s < strip->getNumRows(); ++s) { auto& row = strip->getRow (s); foot = juce::jmax (foot, juce::jmin (rows.getBottom(), content.getLocalArea (&row, row.getLocalBounds()).getBottom() + 4)); }
        if (any)
        {
            triad::mutate::Area b; b.r = whole.withTop (whole.getY() + 56).withBottom (juce::jmax (whole.getY() + 82, foot)).reduced (4, 0).toFloat(); b.band = chain; b.floor = whole.toFloat(); b.box = content.getLocalArea (strip, strip->getLocalBounds()).getIntersection (seen).toFloat();
            const auto number = content.getLocalArea (strip, strip->numberArea()); if (seen.contains (number)) { b.number = std::make_shared<triad::mutate::Goal>(); b.number->r = number.toFloat(); b.number->band = chain; } scene.bands.push_back (std::move (b));
        }
    }
    // The small faders run when the light gets to them.
    { auto when = scene; triad::mutate::plan (when, light); for (const auto& q : when.goals) if (auto* strip = getStrip (q.band)) for (int s = 0; s < strip->getNumRows(); ++s) { auto& row = strip->getRow (s); if (content.getLocalArea (&row, row.getLocalBounds()).toFloat() == q.r) row.driveLater (q.from * 100.0, q.when); } }
    mutateLights.start (std::move (scene), light, [this] (juce::Rectangle<float> r) { return triad::mutate::lettersOf (bandsPage, bandsPage.getLocalArea (&content, r.toNearestInt())); });
}
// ---- One's own folders and presets (0.28.0, 719 to 721). Nothing is ever deleted here, and nothing replaced without a question. ----------------
bool TriadEditor::isSomethingOpen() const
{
    if (nameSheet.isOpen() || prompt.isVisible() || settingsPanel.isVisible() || pluginSearch.isVisible() || stitch::isPresetMenuOpen (*presetMenu) || triad::ink::open() != nullptr || lfoPage.isMenuOpen()) return true;
    auto* focused = juce::Component::getCurrentlyFocusedComponent(); return dynamic_cast<juce::TextEditor*> (focused) != nullptr && isParentOf (focused);
}
bool TriadEditor::keyPressed (const juce::KeyPress& k) { return k == juce::KeyPress::escapeKey && ! isSomethingOpen() && processor.closeFrontEffectWindow(); }
void TriadEditor::askWhereToSave (const juce::String& name)
{
    namespace presetTree = triad::presetTree; const auto root = TriadSettings::presetFolder(); auto places = std::make_shared<juce::StringArray> (juce::StringArray { juce::String() }); places->addArray (presetTree::ownFoldersIn (root)); triad::stitch::NameSheet::Ask a; a.title = "Save this preset"; a.empty = "Name this preset"; a.text = name; a.go = "Save"; for (const auto& f : *places) a.folders.add (presetTree::spoken (f));
    const auto here = lastPreset.existsAsFile() && lastPreset.isAChildOf (root) && lastPreset.getFileNameWithoutExtension() == name ? presetTree::placeOf (root, lastPreset.getParentDirectory()) : savedIn; a.folder = juce::jmax (0, places->indexOf (here));
    juce::Component::SafePointer<TriadEditor> safe (this); a.done = [safe, places, root] (const juce::String& typed, int in, bool sure) -> juce::String
    {
        if (safe == nullptr) return {}; const auto n = presetTree::clean (typed); if (n.isEmpty()) return "It needs a name"; const auto place = (*places)[juce::jmax (0, in)]; const auto file = (place.isEmpty() ? root : root.getChildFile (place)).getChildFile (n + ".triadpreset"); if (file.existsAsFile() && ! sure) return file == safe->lastPreset ? "Save it over the old one?" : "There is another one with this name here. Replace it?";
        if (! safe->savePreset (n, place)) return "It could not be saved there"; safe->savedIn = place; safe->timerCallback(); return {};
    };
    // 0.29.0 (Thomas: "add a button that says add folder"): a new folder from here, inside the one that is chosen.
    a.addFolder = [safe, places, root] (const juce::String& typed, int in, juce::StringArray& folders, int& now) -> juce::String
    {
        if (safe == nullptr) return {}; juce::String made; root.createDirectory(); if (const auto e = presetTree::makeFolder (root, (*places)[juce::jmax (0, in)], typed, made); e.isNotEmpty()) return e;
        *places = juce::StringArray { juce::String() }; places->addArray (presetTree::ownFoldersIn (root)); folders.clear(); for (const auto& f : *places) folders.add (presetTree::spoken (f)); now = juce::jmax (0, places->indexOf (made)); stitch::refreshPresetMenu (*safe->presetMenu, safe->presetFolders()); return {};
    };
    nameSheet.show (std::move (a));
}
void TriadEditor::presetWish (const stitch::PresetWish& w)
{
    namespace presetTree = triad::presetTree; using W = stitch::PresetWish; const auto root = TriadSettings::presetFolder(); const auto folderOf = [root] (const juce::String& p) { return p.isEmpty() ? root : root.getChildFile (p); }; juce::Component::SafePointer<TriadEditor> safe (this); const auto files = presetFiles(); const auto file = w.id >= 1000 && w.id - 1000 < files.size() ? files[w.id - 1000] : juce::File();
    if (w.kind == W::newFolder)
    {
        juce::StringArray places { juce::String() }; places.addArray (presetTree::ownFoldersIn (root)); triad::stitch::NameSheet::Ask a; a.title = "New folder"; a.empty = "Name this folder"; a.go = "Create"; for (const auto& f : places) a.folders.add (presetTree::spoken (f)); a.folder = juce::jmax (0, places.indexOf (w.path));
        a.done = [safe, places, root] (const juce::String& typed, int in, bool) -> juce::String { if (safe == nullptr) return {}; juce::String made; root.createDirectory(); const auto e = presetTree::makeFolder (root, places[juce::jmax (0, in)], typed, made); if (e.isEmpty()) { safe->savedIn = made; stitch::refreshPresetMenu (*safe->presetMenu, safe->presetFolders(), made); } return e; }; nameSheet.show (std::move (a)); return;
    }
    if (w.kind == W::movePreset) { if (file != juce::File()) if (const auto e = movePreset (file, folderOf (w.path)); e.isNotEmpty()) processor.setStatus (e); return; }
    // A right-click, or the pencil: rename it, put it somewhere else, see it on the disk, delete it (0.30.0: a preset only, after a question, and into the Trash).
    using namespace triad::ink; const bool folder = w.kind == W::folderMenu; const auto what = folder ? folderOf (w.path) : file; if (what == juce::File() || ! what.exists() || (folder && w.path.isEmpty())) return; Sheet s; s.small = s.edge = true; s.title = folder ? what.getFileName() : what.getFileNameWithoutExtension(); if (s.title.length() > 30) s.title = s.title.substring (0, 29).trim() + juce::String::fromUTF8 ("\xe2\x80\xa6");
    const auto entry = [] (int id, const juce::String& word, const char* sign) { Entry e; e.id = id; e.word = word; e.sign = sign; return e; }; Part p { Part::list, {}, {}, 0 }; if (folder) p.entries.push_back (entry (1, "New folder in it", "newfolder")); p.entries.push_back (entry (2, "Rename", "pencil"));
    juce::StringArray places { juce::String() }; places.addArray (presetTree::ownFoldersIn (root)); const auto now = presetTree::placeOf (root, what.getParentDirectory()); { auto move = entry (-1, "Move to", "right"); move.more = std::make_shared<Sheet>(); move.more->small = move.more->edge = true; move.more->title = "Move to"; Part q { Part::list, {}, {}, 0 }; for (int i = 0; i < places.size(); ++i) { if (folder && (places[i] == w.path || places[i].startsWith (w.path + "/"))) continue; auto e = entry (100 + i, presetTree::spoken (places[i]), "folder"); e.can = places[i] != now; q.entries.push_back (std::move (e)); } move.can = q.entries.size() > 1; move.more->parts.push_back (std::move (q)); p.entries.push_back (std::move (move)); }
   #if JUCE_MAC
    p.entries.push_back (entry (3, "Show in Finder", "folder"));
   #else
    p.entries.push_back (entry (3, "Show in its folder", "folder"));
   #endif
    if (! folder) p.entries.push_back (entry (4, "Delete", "trash"));
    s.parts.push_back (std::move (p)); triad::ink::show (std::move (s), *presetMenu, [safe, what, folder, places, w, folderOf] (int choice)
    {
        if (safe == nullptr || choice <= 0) return; if (choice == 1) { stitch::PresetWish n; n.path = w.path; safe->presetWish (n); return; } if (choice == 3) { what.revealToUser(); return; } if (choice == 4) { safe->askDelete (what); return; } if (choice >= 100) { const auto e = safe->movePreset (what, folderOf (places[choice - 100])); if (e.isNotEmpty()) safe->processor.setStatus (e); return; }
        triad::stitch::NameSheet::Ask a; a.title = folder ? "Rename this folder" : "Rename this preset"; a.empty = folder ? "Name this folder" : "Name this preset"; a.text = folder ? what.getFileName() : what.getFileNameWithoutExtension(); a.go = "Rename"; a.done = [safe, what] (const juce::String& typed, int, bool) -> juce::String { if (safe == nullptr) return {}; juce::File to; const auto e = presetTree::rename (what, typed, to); if (e.isEmpty()) safe->presetMoved (what, to); return e; }; safe->nameSheet.show (std::move (a));
    }, false, juce::Rectangle<int> (1, 1).withPosition (w.at));
}
// One of one's own presets, or a mutation, goes to the Trash, after a question. What is loaded stays loaded.
void TriadEditor::askDelete (const juce::File& what)
{
    juce::Component::SafePointer<TriadEditor> safe (this); triad::stitch::NameSheet::Ask a; a.question = true; a.title = "Delete this preset?"; a.text = what.getFileNameWithoutExtension(); a.go = "Delete";
   #if JUCE_WINDOWS
    a.note = "It goes to the Recycle Bin. You can get it back from there.";
   #else
    a.note = "It goes to the Trash. You can get it back from there.";
   #endif
    a.done = [safe, what] (const juce::String&, int, bool) -> juce::String { return safe == nullptr ? juce::String() : safe->deletePreset (what); }; nameSheet.show (std::move (a));
}
juce::String TriadEditor::deletePreset (const juce::File& what)
{
    const auto root = TriadSettings::presetFolder(); if (! what.hasFileExtension ("triadpreset") || ! what.isAChildOf (root)) return "Only your own presets can be deleted"; if (! what.existsAsFile()) return "It is not there any more";
    const auto key = "User/" + triad::presetTree::placeOf (root, what).upToLastOccurrenceOf (".", false, false); if (! (trashForTests ? trashForTests (what) : what.moveToTrash())) return "It could not be moved to the Trash";
    settings->setFavouritePreset (key, false); if (lastPreset == what) lastPreset = juce::File(); if (settings->getStartupPreset() == what.getFileNameWithoutExtension() && what.getParentDirectory() == root) settings->setStartupPreset ({}); stitch::refreshPresetMenu (*presetMenu, presetFolders()); timerCallback(); return {};
}
juce::String TriadEditor::movePreset (const juce::File& what, const juce::File& folder) { juce::File to; const auto e = triad::presetTree::moveInto (what, folder, to); if (e.isEmpty() && to != what) presetMoved (what, to); return e; }
// It stands somewhere else now: its heart, the preset that is open, and the one new Triads open with go with it.
void TriadEditor::presetMoved (const juce::File& from, const juce::File& to)
{
    const auto root = TriadSettings::presetFolder(); const bool folder = to.isDirectory(); const auto key = [&] (const juce::File& f) { const auto p = triad::presetTree::placeOf (root, f); return "User/" + (folder ? p : p.upToLastOccurrenceOf (".", false, false)); }; const auto was = key (from), now = key (to);
    for (const auto& h : settings->getFavouritePresets()) if (h == was || (folder && h.startsWith (was + "/"))) { settings->setFavouritePreset (h, false); settings->setFavouritePreset (now + h.substring (was.length()), true); }
    if (lastPreset == from) { lastPreset = to; if (processor.getPresetName() == from.getFileNameWithoutExtension()) processor.setPresetName (to.getFileNameWithoutExtension()); } else if (folder && lastPreset.isAChildOf (from)) lastPreset = to.getChildFile (lastPreset.getRelativePathFrom (from)); if (! folder && settings->getStartupPreset() == from.getFileNameWithoutExtension()) settings->setStartupPreset (to.getFileNameWithoutExtension());
    if (folder) { const auto a = triad::presetTree::placeOf (root, from), b = triad::presetTree::placeOf (root, to); if (savedIn == a || savedIn.startsWith (a + "/")) savedIn = b + savedIn.substring (a.length()); }
    stitch::refreshPresetMenu (*presetMenu, presetFolders(), folder ? triad::presetTree::placeOf (root, to) : juce::String()); timerCallback();
}
void TriadEditor::setStartupPreset (const juce::String& choice)
{
    settings->setStartupPreset (choice);
    processor.setStatus ("New Triads will open with "
                         + (choice.isEmpty() ? juce::String ("Init (an empty Triad)")
                            : choice == TriadSettings::currentSettings ? juce::String ("your startup settings") : "the preset \"" + choice + "\""));
}
bool TriadEditor::useCurrentSettingsAtStartup()
{
    const auto file = TriadSettings::startupSettingsFile();
    file.getParentDirectory().createDirectory();
    auto xml = processor.createPresetXml();
    xml->setAttribute ("preset", "Startup settings");
    if (! xml->writeTo (file)) { processor.setStatus ("Could not save the startup settings in " + file.getFullPathName()); return false; }
    setStartupPreset (TriadSettings::currentSettings);
    return true;
}
bool TriadEditor::loadPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName ("TriadState")) { processor.setStatus ("This is not a Triad preset."); return false; }
    xml->setAttribute ("preset", file.getFileNameWithoutExtension());
    processor.loadPresetXml (*xml);
    lastPreset = file; lastFactory = -1; shownPreset.clear();
    rebuildStrips();
    return true;
}
bool TriadEditor::saveChain (int band, const juce::String& name)
{
    auto xml = processor.createChainXml (band);
    if (xml == nullptr) return false;
    xml->setAttribute ("name", name);
    const auto folder = TriadSettings::chainFolder();
    folder.createDirectory();
    const bool ok = xml->writeTo (folder.getChildFile (name + ".triadchain"));
    processor.setStatus (ok ? "Saved band " + juce::String (band + 1) + " chain as " + name : "Could not save the chain");
    return ok;
}
bool TriadEditor::loadChain (int band, const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    const auto error = xml != nullptr ? processor.loadChainXml (band, *xml) : juce::String ("This is not a Triad chain preset.");
    processor.setStatus (error.isEmpty() ? "Loaded chain " + file.getFileNameWithoutExtension() + " into band " + juce::String (band + 1) : error);
    return error.isEmpty();
}
// The menu: Triad's own presets by section and category (0.27.0: FactoryPresets), then the folders inside the presets folder and what one saved.
juce::Array<juce::File> TriadEditor::presetFiles() const
{
    return triad::presetTree::presets (TriadSettings::presetFolder());
}
bool TriadEditor::loadFactoryPreset (int index)
{
    const auto xml = triad::factoryPresets::load (index); if (xml == nullptr) { processor.setStatus ("This preset could not be read."); return false; }
    processor.loadPresetXml (*xml); lastPreset = juce::File(); lastFactory = index; shownPreset.clear(); rebuildStrips(); return true;
}
namespace
{
// The built-in effects in a preset, for its icons: read once for as long as the file stays as it is.
std::vector<juce::String> effectsIn (const juce::File& file)
{
    struct Read { juce::int64 when = 0; std::vector<juce::String> effects; };
    static std::map<juce::String, Read> known;
    auto& r = known[file.getFullPathName()];
    const auto when = file.getLastModificationTime().toMilliseconds();
    if (r.when == when) return r.effects;
    r = { when, {} };
    if (const auto xml = juce::XmlDocument::parse (file))
        for (auto* band : xml->getChildIterator())
            for (auto* slot : band->getChildWithTagNameIterator ("Slot"))
                if (auto* d = slot->getChildByName ("PLUGIN"))
                    if (const auto id = d->getStringAttribute ("file"), type = id == TriadTime::identifier ? juce::String ("Triad Time") : StitchFx::typeOf (id); type.isNotEmpty() && std::find (r.effects.begin(), r.effects.end(), type) == r.effects.end()) r.effects.push_back (type);
    return r.effects;
}
// Triad Time bends time and volume: which of the two a preset uses, its category says ("Time only", "Volume with Motion"); where it does not, both.
std::vector<juce::String> timeAndVolume (const std::vector<juce::String>& effects, const juce::String& category)
{
    std::vector<juce::String> out; const bool time = category.contains ("Time"), volume = category.contains ("Volume");
    for (const auto& e : effects) { if (e != "Triad Time") { out.push_back (e); continue; } if (time || ! volume) out.push_back ("Triad Time"); if (volume || ! time) out.push_back ("Triad Volume"); }
    return out;
}
}
// What its heart is kept by: the name of one of Triad's, the place in the folder of one's own.
juce::String TriadEditor::presetKey (int id) const
{
    if (id >= firstFactoryId) { const auto& own = triad::factoryPresets::list(); return id - firstFactoryId < (int) own.size() ? "Triad/" + own[(size_t) (id - firstFactoryId)].name : juce::String(); }
    const auto files = presetFiles(); return id >= 1000 && id - 1000 < files.size() ? "User/" + files[id - 1000].getRelativePathFrom (TriadSettings::presetFolder()).replaceCharacter ('\\', '/').upToLastOccurrenceOf (".", false, false) : juce::String();
}
std::vector<stitch::PresetFolder> TriadEditor::presetFolders()
{
    std::vector<stitch::PresetFolder> list; const auto& own = triad::factoryPresets::list();
    for (int i = 0; i < (int) own.size(); ++i)
    {
        const auto& e = own[(size_t) i]; auto to = std::find_if (list.begin(), list.end(), [&e] (const auto& f) { return f.section == e.section && f.name == e.category; });
        if (to == list.end()) { auto last = std::find_if (list.rbegin(), list.rend(), [&e] (const auto& f) { return f.section == e.section; }); to = list.insert (last == list.rend() ? list.end() : last.base(), { e.section, e.category, {} }); }
        to->items.push_back ({ e.name, timeAndVolume (e.effects, e.category), firstFactoryId + i });   // (one that came later stands with the others of its category)
    }
    // The mutations (0.29.0), a category for every day, the last one first.
    const auto root = TriadSettings::presetFolder(); const auto files = presetFiles(); const size_t before = list.size(); const auto days = triad::presetTree::daysIn (root); for (const auto& d : days) list.push_back ({ "Mutations", triad::presetTree::daySpoken (d), {}, {} });
    // One's own (0.28.0): what is in no folder, then the folders, each before those inside it, also the empty ones.
    const size_t first = list.size(); list.push_back ({ "User", "My presets", {}, {} }); for (const auto& f : triad::presetTree::ownFoldersIn (root)) list.push_back ({ "User", f.fromLastOccurrenceOf ("/", false, false), {}, f });
    for (int i = 0; i < files.size(); ++i) { const auto place = triad::presetTree::placeOf (root, files[i].getParentDirectory()); if (const int day = days.indexOf (place); day >= 0) { list[before + (size_t) day].items.push_back ({ files[i].getFileNameWithoutExtension(), timeAndVolume (effectsIn (files[i]), {}), 1000 + i }); continue; } for (size_t k = first; k < list.size(); ++k) if (list[k].path == place) { list[k].items.push_back ({ files[i].getFileNameWithoutExtension(), timeAndVolume (effectsIn (files[i]), {}), 1000 + i }); break; } }
    if (const auto hearts = settings->getFavouritePresets(); ! hearts.isEmpty()) for (auto& f : list) for (auto& x : f.items) x.heart = hearts.contains (presetKey (x.id));
    return list;
}
void TriadEditor::showPresetMenu()
{
    if (stitch::isPresetMenuOpen (*presetMenu)) { stitch::closePresetMenu (*presetMenu); return; }
    const auto name = processor.getPresetName();
    stitch::openPresetMenu (*presetMenu, presetFolders(), name == "Init" ? juce::String() : name);
}
void TriadEditor::presetPicked (int id)
{
    const auto files = presetFiles();
    if (id == 1 || id == 3) { processor.initialize(); rebuildStrips(); }
    else if (id == 4) { mutate(); return; }
    else if (id == 2) { TriadSettings::presetFolder().createDirectory(); TriadSettings::presetFolder().revealToUser(); }
    else if (id >= firstFactoryId) loadFactoryPreset (id - firstFactoryId);
    else if (id >= 1000 && id - 1000 < files.size()) loadPreset (files[id - 1000]);
    timerCallback();
}
// Init (0), Triad's own presets, then the files, in the menu's order. A name that is there twice: the one that was loaded last.
int TriadEditor::presetIndex() const
{
    const auto name = processor.getPresetName(); const auto& own = triad::factoryPresets::list(); const int count = (int) own.size();
    if (juce::isPositiveAndBelow (lastFactory, count) && own[(size_t) lastFactory].name == name) return lastFactory + 1;
    const auto files = presetFiles(); int index = 0; for (int i = 0; i < files.size(); ++i) if (files[i].getFileNameWithoutExtension() == name && (index == 0 || files[i] == lastPreset)) index = count + i + 1;
    return index > 0 ? index : triad::factoryPresets::find (name) + 1;
}
void TriadEditor::stepPreset (int step)
{
    // Prev and Next step through all of them and round.
    const auto files = presetFiles(); const int own = (int) triad::factoryPresets::list().size();
    const int index = presetIndex();
    const int count = own + files.size() + 1, next = ((index + step) % count + count) % count;
    if (next == 0) { processor.initialize(); rebuildStrips(); }
    else if (next <= own) loadFactoryPreset (next - 1);
    else loadPreset (files[next - own - 1]);
    timerCallback();
}
void TriadEditor::showChainMenu (int band, juce::Component& target, bool atMouse)
{
    enum { pastePluginId = 1, lfoId, clearId };
    const auto upper = TriadProcessor::chainName (band), name = upper.substring (0, 1) + upper.substring (1).toLowerCase();
    using namespace triad::ink; Sheet s; s.title = name; s.tint = bandColour (band); s.side = band == TriadProcessor::preBand ? "All the sound, before the bands" : "All the sound, after the bands"; Part p;
    const auto add = [&p] (int id, const juce::String& word, const char* sign, bool can, const juce::String& note = {}) { Entry e; e.id = id; e.word = word; e.sign = sign; e.can = can; e.note = note; p.entries.push_back (std::move (e)); };
    add (pastePluginId, "Paste effect", "paste", TriadProcessor::hasCopiedEffect(), TriadProcessor::copiedEffectName());
    add (lfoId, "Open its LFO", "lfo", processor.getLfoCount (band) > 0);
    add (clearId, "Remove all effects", "trash", processor.hasChainEffects (band));
    s.parts.push_back (std::move (p));
    juce::Component::SafePointer<TriadEditor> safe (this);
    triad::ink::show (std::move (s), target, [safe, band] (int choice)
    {
        if (safe == nullptr || choice == 0) return;
        auto& self = *safe;
        if (choice == pastePluginId) self.processor.pasteEffectState (band, self.processor.getSlotCount (band));
        else if (choice == lfoId) self.showLfo (band, 0);
        else if (choice == clearId)
            for (int s = self.processor.getSlotCount (band); --s >= 0;) self.processor.removeSlot (band, s);
        self.timerCallback();
    }, atMouse);
}
void TriadEditor::showBandMenu (int band, juce::Component& target, bool atMouse)
{
    if (TriadProcessor::isExtraChain (band)) { showChainMenu (band, target, atMouse); return; }
    enum { saveId = 1, lfoId, leftId, rightId, removeId, folderId, copyId, pasteId, pastePluginId, firstChain = 100 };
    const auto files = filesIn (TriadSettings::chainFolder(), "*.triadchain");
    const int count = processor.getBandCount();
    using namespace triad::ink; Sheet s; s.title = "Band " + juce::String (band + 1); s.tint = bandColour (band); { const auto cuts = processor.effectiveCrossovers(); const auto hz = [] (float f) { return formatHz (f); }; s.side = (band > 0 && band - 1 < (int) cuts.size() ? hz (cuts[(size_t) band - 1]) : juce::String ("0 Hz")) + " to " + (band < (int) cuts.size() ? hz (cuts[(size_t) band]) : juce::String ("20 kHz")); }
    const auto entry = [] (int id, const juce::String& word, const char* sign, bool can = true, const juce::String& note = {}) { Entry e; e.id = id; e.word = word; e.sign = sign; e.can = can; e.note = note; return e; };
    Part state { Part::list, "This band", {}, 0 }, bands { Part::list, "Bands", {}, 1 }, chain { Part::list, "Its effects", {}, 2 };
    state.entries = { entry (copyId, "Copy", "copy"), entry (pasteId, "Paste", "paste", TriadProcessor::hasCopiedBand(), TriadProcessor::hasCopiedBand() ? TriadProcessor::copiedBandDescription() : juce::String()), entry (removeId, "Remove", "remove", count > 1) };
    bands.entries = { entry (lfoId, "Open its LFO", "lfo") };
    if (band > 0) bands.entries.push_back (entry (leftId, "Effects to band " + juce::String (band), "left"));            // only the moves there are
    if (band < count - 1) bands.entries.push_back (entry (rightId, "Effects to band " + juce::String (band + 2), "right"));
    chain.entries.push_back (entry (saveId, "Save its effects as a chain", "save"));
    { auto load = entry (-1, "Load a chain", "folder", true, juce::String (files.size())); load.more = std::make_shared<Sheet>(); load.more->title = "Load a chain"; load.more->side = "It replaces this band's effects"; Part p; for (int i = 0; i < files.size(); ++i) p.entries.push_back (entry (firstChain + i, files[i].getFileNameWithoutExtension(), "")); if (files.isEmpty()) p.entries.push_back (entry (-2, "No chains saved yet", "", false)); Part f { Part::list, {}, {}, 0, 4, true }; f.entries.push_back (entry (folderId, "Show the folder", "folder")); load.more->parts = { std::move (p), std::move (f) }; chain.entries.push_back (std::move (load)); }
    if (TriadProcessor::hasCopiedEffect()) chain.entries.push_back (entry (pastePluginId, "Paste effect", "paste", true, TriadProcessor::copiedEffectName()));
    s.parts = { std::move (state), std::move (bands), std::move (chain) };
    juce::Component::SafePointer<TriadEditor> safe (this);
    triad::ink::show (std::move (s), target, [safe, band, files] (int choice)
    {
        if (safe == nullptr || choice == 0) return;
        safe->bandMenuChoice (band, choice, files);
    }, atMouse);
}
void TriadEditor::bandMenuChoice (int band, int choice, const juce::Array<juce::File>& files)
{
    enum { saveId = 1, lfoId, leftId, rightId, removeId, folderId, copyId, pasteId, pastePluginId, firstChain = 100 };
    juce::Component::SafePointer<TriadEditor> safe (this);
    if (choice == copyId) processor.copyBandState (band);
    else if (choice == pasteId) processor.pasteBandState (band);
    else if (choice == pastePluginId) processor.pasteEffectState (band, processor.getSlotCount (band));
    else if (choice == saveId)
        prompt.show ("Save band " + juce::String (band + 1) + " chain", "Band " + juce::String (band + 1) + " chain",
                     [safe, band] (const juce::String& name) { if (safe != nullptr) safe->saveChain (band, name); });
    else if (choice == lfoId) showLfo (band, -1);
    else if (choice == leftId) processor.moveBand (band, band - 1);
    else if (choice == rightId) processor.moveBand (band, band + 1);
    else if (choice == removeId) processor.removeBand (band);
    else if (choice == folderId) { TriadSettings::chainFolder().createDirectory(); TriadSettings::chainFolder().revealToUser(); }
    else if (choice >= firstChain && choice - firstChain < files.size()) loadChain (band, files[choice - firstChain]);
    timerCallback();
}

// "Draw the band's movement" (591, 645).
void TriadEditor::drawMove (int band)
{
    juce::Component::SafePointer<TriadEditor> safe (this); auto menu = std::make_shared<MoveMenu> (processor, band); moveMenu = menu;
    menu->onOpen = [safe] (int b, int l) { if (safe != nullptr) safe->showLfoAt (b, l); };
    triad::ink::show (MoveMenu::sheet (menu), frequencyDisplay, [safe] (int) { if (safe != nullptr) safe->timerCallback(); }, false, juce::Rectangle<int> (juce::jmax (0, (frequencyDisplay.getWidth() - MoveMenu::wide) / 2 - 10), 0, 10, 4));
}
// ---- Settings -----------------------------------------------------------------------------------------
void TriadEditor::addPluginFolder()
{
    chooser = std::make_unique<juce::FileChooser> ("Add a folder with VST3 plug-ins", juce::File());
    juce::Component::SafePointer<TriadEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [safe] (const juce::FileChooser& c)
    {
        if (safe == nullptr || ! c.getResult().isDirectory()) return;
        auto folders = safe->settings->getFolders();
        folders.addIfNotAlreadyThere (c.getResult().getFullPathName());
        safe->settings->setFolders (folders);
        safe->catalog->configure (folders, safe->settings->getAutoCheck());
    });
}
void TriadEditor::openSettings (SettingsPanel::Page page)
{
    settingsPanel.open (page);
}
void TriadEditor::settingsChanged()
{
    // Whatever was chosen shows at once: the grid new LFOs get, the pictures.
    const auto start = settings->getLfoStart(); auto& grid = lfoPage.getEditor();
    if (start.grid != startGrid.grid || start.triplet != startGrid.triplet) { grid.gridDivision = start.grid; grid.triplet = start.triplet; lfoPage.refresh(); }
    startGrid = start; for (auto* s : { preStrip.get(), postStrip.get() }) if (s != nullptr) { s->resized(); s->repaint(); } matrixPage.colourScroll(); for (auto& s : strips) { s->resized(); s->repaint(); }   // (corners round the bands or none)
    repaint();
}
