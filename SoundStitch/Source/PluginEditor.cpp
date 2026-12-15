#include "PluginEditor.h"

using namespace ss::ui;

// MAIN | EFFECTS
struct TabBar final : public juce::Component
{
    std::function<void (int)> onChange;
    int selected = 0;
    juce::String effectsCount;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (field());
        g.fillRoundedRectangle (r, 7.0f);
        g.setColour (line());
        g.drawRoundedRectangle (r, 7.0f, 1.0f);
        for (int i = 0; i < 2; ++i)
        {
            auto t = tab (i).toFloat();
            if (i == selected)
            {
                g.setColour (control());
                g.fillRoundedRectangle (t, 5.0f);
                g.setColour (soundColours().c);
                g.fillRoundedRectangle (t.removeFromBottom (2.5f).reduced (4.0f, 0.0f), 1.0f);
            }
            g.setColour (i == selected ? text() : dim());
            g.setFont (heading (19.0f));
            g.drawText (i == 0 ? juce::String ("MAIN") : "EFFECTS" + (effectsCount.isNotEmpty() ? "  " + effectsCount : juce::String()), tab (i), juce::Justification::centred);
        }
    }
    juce::Rectangle<int> tab (int i) const
    {
        auto r = getLocalBounds().reduced (3);
        return i == 0 ? r.removeFromLeft (r.getWidth() * 4 / 10) : r.withTrimmedLeft (r.getWidth() * 4 / 10 + 3);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        const int t = tab (1).contains (e.getPosition()) ? 1 : 0;
        if (t != selected) { selected = t; repaint(); if (onChange) onChange (t); }
    }
};

struct SoundStitchEditor::Content final : public juce::Component
{
    explicit Content (Context& c) : hit (c, 0), combined (c), body (c, 1), exportBar (c), effects (c)
    {
        for (auto* p : std::initializer_list<juce::Component*> { &tabs, &hit, &combined, &body, &exportBar, &swap }) addAndMakeVisible (*p);
        addChildComponent (effects);
        for (auto* b : { &presetButton, &savePreset, &hq, &settings, &undoButton, &redoButton }) { b->textSize = 12.0f; addAndMakeVisible (*b); }
        hq.setTooltip ("Render at twice the sample rate: cleaner distortion and clipping (a little slower)");
        undoButton.setTooltip (juce::String::fromUTF8 ("Undo (\xe2\x8c\x98Z: undo / redo the last change, \xe2\x8c\x98\xe2\x8c\xa5Z: step further back)"));
        redoButton.setTooltip (juce::String::fromUTF8 ("Redo (\xe2\x8c\x98\xe2\x87\xa7Z)"));
        swap.bigText = true;
        swap.textSize = 20.0f;
        swap.setTooltip ("Swap A and B: the hit comes from the other sound (each keeps its own effects)");
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (page());
        g.setColour (text());
        g.setFont (heading (40.0f));
        g.drawText ("SOUND STITCH", 22, 12, 260, 46, juce::Justification::centredLeft);
        if (tabs.selected == 0)
        {
            g.setColour (dim());
            g.setFont (mono (10.5f));
            g.drawText ("SWAP", swap.getX() - 10, swap.getBottom() + 4, swap.getWidth() + 20, 14, juce::Justification::centred);
        }
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (22, 0);
        auto top = r.removeFromTop (66).withTrimmedTop (14).withTrimmedBottom (10);
        top.removeFromLeft (262);
        tabs.setBounds (top.removeFromLeft (290).withSizeKeepingCentre (290, 40));
        settings.setBounds (top.removeFromRight (176).withSizeKeepingCentre (176, 32));
        top.removeFromRight (8);
        hq.setBounds (top.removeFromRight (74).withSizeKeepingCentre (74, 32));
        top.removeFromRight (8);
        savePreset.setBounds (top.removeFromRight (100).withSizeKeepingCentre (100, 32));
        top.removeFromRight (8);
        presetButton.setBounds (top.removeFromRight (196).withSizeKeepingCentre (196, 32));
        top.removeFromRight (16);
        redoButton.setBounds (top.removeFromRight (62).withSizeKeepingCentre (62, 32));
        top.removeFromRight (6);
        undoButton.setBounds (top.removeFromRight (62).withSizeKeepingCentre (62, 32));
        r.removeFromBottom (12);
        auto page_ = r;
        exportBar.setBounds (r.removeFromBottom (52));
        r.removeFromBottom (10);
        // A and B side by side on top, the combined sound full width under them
        auto row = r.removeFromTop (r.getHeight() * 47 / 100);
        const int swapW = 44;
        const int side = (row.getWidth() - swapW - 20) / 2;
        hit.setBounds (row.removeFromLeft (side));
        body.setBounds (row.removeFromRight (side));
        swap.setBounds (row.withSizeKeepingCentre (swapW, 44).translated (0, -10));
        r.removeFromTop (10);
        combined.setBounds (r);
        effects.setBounds (page_.withTrimmedBottom (0));
        if (overlay != nullptr) overlay->setBounds (getLocalBounds());
        if (themePanel != nullptr) themePanel->setBounds (getLocalBounds());
    }
    void showTab (int t)
    {
        tabs.selected = t;
        tabs.repaint();
        for (auto* p : std::initializer_list<juce::Component*> { &hit, &combined, &body, &exportBar, &swap }) p->setVisible (t == 0);
        effects.setVisible (t == 1);
        if (t == 1) effects.rebuild();
        repaint();
    }
    TabBar tabs;
    SoundPanel hit;
    CombinedPanel combined;
    SoundPanel body;
    ExportBar exportBar;
    EffectsPage effects;
    FlatButton presetButton { "Preset  Init" }, savePreset { "Save preset" }, hq { "HQ  2x" }, settings { juce::String::fromUTF8 ("\xe2\x9a\x99 Colors & settings") },
               undoButton { juce::String::fromUTF8 ("\xe2\x86\xb6 Undo") }, redoButton { juce::String::fromUTF8 ("\xe2\x86\xb7 Redo") },
               swap { juce::String::fromUTF8 ("\xe2\x87\x84") };
    std::unique_ptr<Overlay> overlay;
    std::unique_ptr<triad::ui::ThemePanel> themePanel;
};

SoundStitchEditor::SoundStitchEditor (SoundStitchProcessor& p)
    : juce::AudioProcessorEditor (p), proc (p), ctx { p, {}, {}, {}, {}, {} }
{
    setLookAndFeel (&look);
    ctx.rendered = proc.getRenderedResult();
    ctx.refresh = [this] { refreshAll(); };
    ctx.openSplitter = [this] (ss::Chain* chain, int index, juce::String t, juce::Colour c)
    {
        openOverlay (std::make_unique<SplitterOverlay> (ctx, chain, index, t, c));
    };
    ctx.openTrim = [this] { openOverlay (std::make_unique<TrimOverlay> (ctx)); };
    ctx.openSettings = [this]
    {
        openOverlay (std::make_unique<SettingsOverlay> (ctx, [this] (float s) { setUiScale (s); }, [this] { openThemeEditor(); }));
    };
    content = std::make_unique<Content> (ctx);
    addAndMakeVisible (*content);
    content->settings.onClick = [this] { ctx.openSettings(); };
    content->presetButton.onClick = [this] { showPresetMenu(); };
    content->savePreset.onClick = [this]
    {
        auto* w = new juce::AlertWindow ("Save preset", "The settings and effects (not the sounds), to use again.", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", proc.currentPreset.isNotEmpty() ? proc.currentPreset : "My stitch");
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r) { if (r == 1) proc.savePreset (w->getTextEditorContents ("name")); refreshAll(); }), true);
    };
    content->hq.onClick = [this] { proc.hq = ! proc.hq.load(); proc.settingsChanged(); refreshAll(); };
    content->undoButton.onClick = [this] { proc.undo(); };
    content->redoButton.onClick = [this] { proc.redo(); };
    content->swap.onClick = [this] { proc.swapSounds(); };
    content->tabs.onChange = [this] (int t) { showTab (t); };
    setWantsKeyboardFocus (true);
    themeWatcher = std::make_unique<triad::ui::ThemeWatcher> ([this]
    {
        look.applyTheme();
        sendLookAndFeelChange();
        refreshAll();
    });
    proc.addChangeListener (this);
    scale = (float) prefs().getDoubleValue ("scale", 0.85);
    setUiScale (scale);
    refreshAll();
}

SoundStitchEditor::~SoundStitchEditor()
{
    proc.removeChangeListener (this);
    content.reset();
    setLookAndFeel (nullptr);
}

void SoundStitchEditor::setUiScale (float s)
{
    scale = juce::jlimit (0.6f, 1.6f, s);
    content->setBounds (0, 0, baseWidth, baseHeight);
    content->setTransform (juce::AffineTransform::scale (scale));
    setSize (juce::roundToInt (baseWidth * scale), juce::roundToInt (baseHeight * scale));
}

void SoundStitchEditor::paint (juce::Graphics& g) { g.fillAll (page()); }
void SoundStitchEditor::resized() {}

void SoundStitchEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    ctx.rendered = proc.getRenderedResult();
    refreshAll();
}

void SoundStitchEditor::refreshAll()
{
    if (content == nullptr) return;
    content->hit.refresh();
    content->body.refresh();
    content->combined.refresh();
    content->exportBar.refresh();
    if (content->effects.isVisible()) content->effects.refresh();
    const int n = content->effects.effectCount();
    content->tabs.effectsCount = n > 0 ? juce::String (n) : juce::String();
    content->tabs.repaint();
    content->undoButton.setEnabled (proc.canUndo());
    content->redoButton.setEnabled (proc.canRedo());
    content->presetButton.setButtonText (juce::String ("Preset  ") + (proc.currentPreset.isNotEmpty() ? proc.currentPreset : "Init") + juce::String::fromUTF8 ("  \xe2\x96\xbe"));
    content->hq.tinted = proc.hq.load();
    content->hq.litColour = soundColours().c;
    content->repaint();
}

void SoundStitchEditor::openOverlay (std::unique_ptr<Overlay> o)
{
    content->overlay = std::move (o);
    content->overlay->onClose = [this] { juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<SoundStitchEditor> (this)] { if (safe) safe->closeOverlay(); }); };
    content->addAndMakeVisible (*content->overlay);
    content->overlay->setBounds (content->getLocalBounds());
}

void SoundStitchEditor::closeOverlay()
{
    content->overlay.reset();
    // a splitter's bands may have changed: the chains rebuild
    refreshAll();
    content->effects.rebuild();
}

void SoundStitchEditor::openThemeEditor()
{
    content->themePanel = std::make_unique<triad::ui::ThemePanel>();
    content->addAndMakeVisible (*content->themePanel);
    content->themePanel->setBounds (content->getLocalBounds());
    content->themePanel->open();
}

void SoundStitchEditor::showPresetMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("PRESETS");
    m.addItem (1, "Init (start fresh)");
    auto files = SoundStitchProcessor::presetFolder().findChildFiles (juce::File::findFiles, false, "*.sspreset");
    files.sort();
    for (int i = 0; i < files.size(); ++i) m.addItem (100 + i, files[i].getFileNameWithoutExtension(), true, files[i].getFileNameWithoutExtension() == proc.currentPreset);
    m.addSeparator();
    m.addItem (2, "Show presets folder");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&content->presetButton), [this, files] (int r)
    {
        if (r == 1) proc.initPreset();
        else if (r == 2) { SoundStitchProcessor::presetFolder().createDirectory(); SoundStitchProcessor::presetFolder().revealToUser(); }
        else if (r >= 100 && r - 100 < files.size()) proc.loadPreset (files[r - 100]);
        refreshAll();
        content->effects.rebuild();
    });
}

void SoundStitchEditor::showTab (int t)
{
    content->showTab (t);
    refreshAll();
}

bool SoundStitchEditor::keyPressed (const juce::KeyPress& k)
{
    // FL Studio style: Cmd+Z undo / redo the last change, Cmd+Option+Z step back, Cmd+Shift+Z step forward
    const auto m = k.getModifiers();
    if (m.isCommandDown() && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z' || juce::CharacterFunctions::toLowerCase (k.getTextCharacter()) == 'z'))
    {
        if (m.isShiftDown()) proc.redo();
        else if (m.isAltDown()) proc.undo();
        else proc.undoToggle();
        return true;
    }
    if (m.isCommandDown() && ! m.isShiftDown() && (k.getKeyCode() == 'Y' || k.getKeyCode() == 'y')) { proc.redo(); return true; }
    return false;
}

void SoundStitchEditor::selectEffectForTests (int panel, int index)
{
    content->effects.select (panel, index);
}

std::vector<std::pair<juce::String, std::function<void()>>> SoundStitchEditor::snapshotViewsForTests()
{
    return {
        { "effects-eq", [this] { closeOverlay(); showTab (1); selectEffectForTests (1, 1); } },
        { "effects-splitter", [this] { closeOverlay(); showTab (1); selectEffectForTests (1, 0); } },
        { "seam", [this] { closeOverlay(); showTab (0); content->combined.waveView().getChildComponent (0); auto& w = content->combined.waveView();
                            if (auto r = proc.getRenderedResult()) { const double k = r->info.stitchSample; w.setView (k - 0.0006 * r->sampleRate, k + 0.0006 * r->sampleRate); w.fitHeight(); } } },
        { "select", [this] { closeOverlay(); showTab (0); auto& w = content->combined.waveView();
                              if (auto r = proc.getRenderedResult()) { w.setView (0, 0.12 * r->sampleRate); w.setSelection (0.058 * r->sampleRate, 0.084 * r->sampleRate); } } },
        { "splitter", [this] { closeOverlay(); ctx.openSplitter (&proc.editSettings().chainA, 1, "SPLITTER  SOUND A", soundColours().a); } },
        { "settings", [this] { closeOverlay(); ctx.openSettings(); } },
        { "empty", [this] { closeOverlay(); showTab (0); proc.clearSound (0); proc.clearSound (1); proc.renderNow(); ctx.rendered = proc.getRenderedResult(); refreshAll(); } }
    };
}
