#pragma once
#include "Panels.h"
#include "PresetBox.h"
#include "MutateMenu.h"
#include "Hints.h"

// Sound Stitch's window: the top bar (MAIN | EFFECTS, undo, presets), the MAIN page (Sound A and Sound B on top, the
// combined sound under them, the export bar), the EFFECTS page, and the screens laid over them (Splitter, Colors &
// settings, the Triad theme editor). Cmd+Z undo / redo the last change, Cmd+Option+Z step back, Cmd+Shift+Z forward.
class SoundStitchEditor final : public juce::AudioProcessorEditor, private juce::ChangeListener
{
public:
    explicit SoundStitchEditor (SoundStitchProcessor&);
    ~SoundStitchEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void setUiScale (float);

    // tests
    void selectEffectForTests (int panel, int index);
    void showTab (int tab);   // 0 STITCH, 1 BLEND, 2 FX
    void stepPreset (int direction);
    void mockInstrumentTabForTests();   // (mockups: the Instrument tab shown as chosen)
    juce::Rectangle<int> combinedBoundsForTests() const;
    juce::Rectangle<int> exportBarBoundsForTests() const;   // the preset bar's arrows: the previous / next preset
    bool keyPressed (const juce::KeyPress&) override;
    bool commandKey (const juce::KeyPress&);              // Cmd keys, whoever caught them: the last waveform clicked, then undo / redo
    std::vector<std::pair<juce::String, std::function<void()>>> snapshotViewsForTests();
    void showStitchForTests();
    void lookChangedForTests();
    void syncForTests();                                  // render now and let every panel re-read it
    ss::ui::WaveView& combinedWaveForTests();
    ss::ui::ArcKnob& keepKnobForTests();
    ss::ui::WaveView& blendWaveForTests();
    ss::ui::ArcKnob& mixKnobForTests();
    ss::ui::WaveView& soundWaveForTests (int index);
    juce::String autoNameForTests();
    bool blendShowingPreviewForTests() const;
    void blendEnvelopeForTests (bool on);
    bool isSimpleForTests() const { return ctx.simple; } void setSimpleForTests (bool s) { if (s != ctx.simple) setSimple (s); }
    void openSettingsForTests();
    void openPresetMenuForTests() { showPresetMenu(); }
    ss::ui::PresetBox& presetBoxForTests(); ss::ui::PresetNamer& presetNamerForTests(); ss::ui::Hints& hintsForTests(); juce::TooltipWindow& tooltipsForTests() { return tooltips; } std::function<bool (const juce::File&)> trashForTests;
    juce::PopupMenu presetMenuForTests() { juce::Array<juce::File> f; return presetMenu (f); }
    void pickPresetForTests (int r) { juce::Array<juce::File> f; presetMenu (f); presetPicked (r, f); }
    void openSaveForTests();
    void openSplitterForTests();   // the combined sound's first effect
    void refreshAllForTests() { refreshAll(); }
    ss::ui::SoundPanel& soundPanelForTests (int index);
    juce::Rectangle<int> presetButtonBoundsForTests() const;
    struct MutateParts { ss::mutate::Icon& icon; ss::mutate::Note& note; ss::mutate::Menu& menu; ss::mutate::Lights& lights; }; MutateParts mutateForTests(); void mutateNow (juce::int64 seed = 0); void openMutateMenu(); void mutateBack();   // V19
    juce::StringPairArray frameTimesForTests();   // ms: a waveform redraw (first and cached) and one marker drag step

    void* keyMonitor = nullptr;
    static constexpr int baseWidth = 1440, baseHeight = 900, simpleHeight = 900;
    int advancedHeight() const;   // night: the Simple height plus room for the knobs under each waveform (the waveforms keep their size)
    void setSimple (bool simpleView);   // the Simple view (main controls) or Advanced (all of them)
private:
    struct Content;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void refreshAll();
    void openOverlay (std::unique_ptr<ss::ui::Overlay>);
    void closeOverlay();
    void openThemeEditor();
    ss::mutation::Choice mutateChoice; void lightUp (const SoundStitchProcessor::Mutated&), mutatedNow (const SoundStitchProcessor::Mutated&);   // V19
    void showPresetMenu(); std::vector<ss::ui::PresetBox::Folder> presetFolders(); struct OwnFolder { juce::File dir; int deep = 0; juce::Array<juce::File> files; bool mutated = false; }; std::vector<OwnFolder> own; double ownRead = -1.0e9; const std::vector<OwnFolder>& ownFolders (bool fresh); juce::Array<juce::File> ownPresets (bool fresh); juce::Array<juce::File> stepFiles (bool fresh); std::vector<ss::ui::PresetNamer::Place> presetPlaces (const juce::File& without); void addsFolder (ss::ui::PresetNamer::Job&), askSave(), askNewFolder (const juce::File& in), askName (const juce::File&, const juce::File& into = {}), dropPreset (const juce::File& what, const juce::File& into), askDelete (const juce::File&); bool deletePreset (const juce::File&); bool movePreset (const juce::File& what, const juce::File& to); void presetMoved (const juce::File& from, const juce::File& to); juce::String presetKey (const juce::File&) const; juce::PopupMenu presetMenu (juce::Array<juce::File>& files); void presetPicked (int result, const juce::Array<juce::File>& files); int presetPlace (const juce::Array<juce::File>& files) const;

    SoundStitchProcessor& proc;
    ss::ui::StitchLook look;
    std::unique_ptr<triad::ui::ThemeWatcher> themeWatcher;
    ss::ui::Context ctx;
    std::unique_ptr<Content> content;
    float scale = 0.85f;
    ss::ui::Tips tooltips { this, 600 };
};
