#include "PluginEditor.h"

using namespace ss::ui;

struct SoundStitchEditor::Content final : public juce::Component
{
    explicit Content (Context& c) : hit (c, 0), combined (c), body (c, 1), exportBar (c)
    {
        for (auto* p : std::initializer_list<juce::Component*> { &hit, &combined, &body, &exportBar }) addAndMakeVisible (*p);
        for (auto* b : { &presetButton, &savePreset, &hq, &settings }) { b->textSize = 12.0f; addAndMakeVisible (*b); }
        hq.setTooltip ("Render at twice the sample rate: cleaner distortion and clipping (a little slower)");
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (page());
        g.setColour (text());
        g.setFont (heading (42.0f));
        g.drawText ("SOUND STITCH", 24, 18, 300, 46, juce::Justification::centredLeft);
        g.setColour (dim());
        g.setFont (ss::ui::body (15.0f));
        g.drawText ("The hit from one sound, the body from another, stitched in the middle.", 268, 30, 560, 26, juce::Justification::centredLeft);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (24, 0);
        auto top = r.removeFromTop (78).withTrimmedTop (24).withTrimmedBottom (20);
        settings.setBounds (top.removeFromRight (160));
        top.removeFromRight (8);
        hq.setBounds (top.removeFromRight (106));
        top.removeFromRight (8);
        savePreset.setBounds (top.removeFromRight (100));
        top.removeFromRight (8);
        presetButton.setBounds (top.removeFromRight (190));
        r.removeFromBottom (16);
        exportBar.setBounds (r.removeFromBottom (78));
        r.removeFromBottom (14);
        const int side = 392;
        hit.setBounds (r.removeFromLeft (side));
        body.setBounds (r.removeFromRight (side));
        combined.setBounds (r.reduced (14, 0));
        if (overlay != nullptr) overlay->setBounds (getLocalBounds());
        if (themePanel != nullptr) themePanel->setBounds (getLocalBounds());
    }
    SoundPanel hit;
    CombinedPanel combined;
    SoundPanel body;
    ExportBar exportBar;
    FlatButton presetButton { "Preset  Init" }, savePreset { "Save preset" }, hq { "HQ  2x" }, settings { juce::String::fromUTF8 ("\xe2\x9a\x99 Colors & settings") };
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
    content->hit.chainArea().rebuild();
    content->body.chainArea().rebuild();
    content->combined.chainArea().rebuild();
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
        content->hit.chainArea().rebuild();
        content->body.chainArea().rebuild();
        content->combined.chainArea().rebuild();
    });
}

void SoundStitchEditor::selectEffectForTests (int panel, int index)
{
    auto& area = panel == 0 ? content->hit.chainArea() : (panel == 1 ? content->body.chainArea() : content->combined.chainArea());
    area.selectEffect (index);
}

std::vector<std::pair<juce::String, std::function<void()>>> SoundStitchEditor::snapshotViewsForTests()
{
    return {
        { "eq", [this] { closeOverlay(); selectEffectForTests (1, 1); selectEffectForTests (0, 1); } },
        { "trim", [this] { ctx.openTrim(); } },
        { "splitter", [this] { closeOverlay(); ctx.openSplitter (&proc.editSettings().chainA, 1, "SPLITTER  SOUND A", soundColours().a); } },
        { "settings", [this] { closeOverlay(); ctx.openSettings(); } },
        { "empty", [this] { closeOverlay(); proc.clearSound (0); proc.clearSound (1); proc.renderNow(); ctx.rendered = proc.getRenderedResult(); refreshAll(); } }
    };
}
