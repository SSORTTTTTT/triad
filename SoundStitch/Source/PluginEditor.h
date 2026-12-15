#pragma once
#include "Panels.h"

// Sound Stitch's window: the top bar, Sound A (the hit), the combined sound, Sound B (the body), the export bar, and
// the screens laid over them (Splitter, Trim, Colors & settings, the Triad theme editor).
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
    std::vector<std::pair<juce::String, std::function<void()>>> snapshotViewsForTests();

    static constexpr int baseWidth = 1360, baseHeight = 880;
private:
    struct Content;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void refreshAll();
    void openOverlay (std::unique_ptr<ss::ui::Overlay>);
    void closeOverlay();
    void openThemeEditor();
    void showPresetMenu();

    SoundStitchProcessor& proc;
    triad::ui::TriadLook look;
    std::unique_ptr<triad::ui::ThemeWatcher> themeWatcher;
    ss::ui::Context ctx;
    std::unique_ptr<Content> content;
    float scale = 0.85f;
    juce::TooltipWindow tooltips { this, 600 };
};
