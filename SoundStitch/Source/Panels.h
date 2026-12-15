#pragma once
#include "Ui.h"
#include "PluginProcessor.h"

// The panels of Sound Stitch's window (the mockups): Sound A (the hit), the combined sound, Sound B (the body), the
// export bar, the effects chains with their + menu and effect cards, and the Splitter, Trim and Settings screens.
namespace ss::ui
{
class EditorShell;

// What the panels need from the window.
struct Context
{
    SoundStitchProcessor& proc;
    std::function<void()> refresh;                                  // everything re-reads the model
    std::function<void (Chain*, int effectIndex, juce::String title, juce::Colour)> openSplitter;
    std::function<void()> openTrim;
    std::function<void()> openSettings;
    std::shared_ptr<const SoundStitchProcessor::Rendered> rendered;  // the latest result
    void edit (const std::function<void (Settings&)>& fn) { proc.edit (fn); }
};

// ---- An effects chain: a row per effect (on/off dot, name, drag to reorder), the splitter's bands as curves, and +.
class ChainView final : public juce::Component
{
public:
    ChainView (Context&, std::function<Chain*()> chain, juce::Colour);
    ~ChainView() override;
    void rebuild();
    int getIdealHeight() const;
    int selected = 0;
    std::function<void()> onSelectionChanged, onLayoutChanged;
    juce::String splitterTitle;
    juce::Colour colour;
    void resized() override;
    void showAddMenu();
    Chain* chain() const { return getChain(); }
private:
    struct Row;
    Context& ctx;
    std::function<Chain*()> getChain;
    std::vector<std::unique_ptr<Row>> rows;
    FlatButton plus { "+" };
    void moveEffect (int from, int to);
};

// ---- The selected effect's controls: its mode, its knobs; the EQ's graph and bands; the splitter's crossovers.
class EffectCard final : public juce::Component
{
public:
    EffectCard (Context&, juce::Colour);
    void show (Chain*, int index);
    int getIdealHeight() const;
    void paint (juce::Graphics&) override;
    void resized() override;
    juce::Colour colour;
    std::function<void()> onLayoutChanged;
private:
    Effect* effect() const;
    void build();
    void refreshEqControls();
    Context& ctx;
    Chain* chain = nullptr;
    int index = -1;
    juce::ComboBox modeBox;
    FlatButton onButton { "On" }, editBands { "Edit bands" };
    std::vector<std::unique_ptr<ArcKnob>> knobs;
    EqGraph eqGraph;
    std::vector<std::unique_ptr<FlatButton>> bandTabs;
    juce::ComboBox bandType;
    FlatButton bandOn { "Band on" };
};

// A chain and the card of its selected effect, scrolling together.
class ChainArea final : public juce::Component
{
public:
    ChainArea (Context&, std::function<Chain*()>, juce::Colour, const juce::String& label);
    void rebuild();
    void resized() override;
    void paint (juce::Graphics&) override;
    ChainView chainView;
    EffectCard card;
    void selectEffect (int i);
private:
    void layoutContent();
    juce::String label;
    juce::Viewport viewport;
    juce::Component content;
};

// ---- Sound A (the hit) or Sound B (the body) ----
class SoundPanel final : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    SoundPanel (Context&, int role);   // 0 = the hit (left), 1 = the body (right)
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
    void browse();
    int soundIndex() const;
    ChainArea& chainArea() { return chains; }
private:
    Context& ctx;
    const int role;
    bool dragOver = false;
    WaveView wave;
    FlatButton loadButton { "Replace..." }, zoomOut { "-" }, zoomIn { "+" }, trim { "Trim" }, autoTag { "AUTO-CUT" };
    ArcKnob k1, k2, k3;
    ChainArea chains;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> waveBox, dropZone;
    void updateMarkers();
};

// ---- The combined sound ----
class CombinedPanel final : public juce::Component, private juce::Timer
{
public:
    explicit CombinedPanel (Context&);
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    ChainArea& chainArea() { return chains; }
private:
    void timerCallback() override;
    Context& ctx;
    WaveView wave;
    FlatButton swap { juce::String::fromUTF8 ("\xe2\x87\x84 Swap A / B") }, loopButton { "Loop" }, playButton { "" };
    Segmented keyMode { { "Auto", "Manual" }, juce::Colour (0xffe8b15c) };
    juce::ComboBox keyBox;
    FlatButton aDown { "-" }, aUp { "+" }, bDown { "-" }, bUp { "+" };
    SwitchCard autoMatch { "Auto-match volume", juce::Colour (0xffe8b15c) }, phaseAlign { juce::String::fromUTF8 ("Phase align"), juce::Colour (0xffe8b15c) };
    ArcKnob stitch, xfade, balance, output;
    Segmented subFrom { { "A", "B" }, juce::Colour (0xffe7eae5) }, midFrom { { "A", "B" }, juce::Colour (0xffe7eae5) };
    ChainArea chains;
    juce::Rectangle<int> headerArea, keyRow, subRow;
    std::shared_ptr<const SoundStitchProcessor::Rendered> shown;
};

// ---- Export ----
class ExportBar final : public juce::Component
{
public:
    explicit ExportBar (Context&);
    ~ExportBar() override;
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct DragTile;
    Context& ctx;
    juce::TextEditor name;
    juce::ComboBox format;
    FlatButton savePreset { "Save preset" }, saveSound { "Save sound..." };
    std::unique_ptr<DragTile> dragTile;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::File renderToFile();
    void applyFormat();
};

// ---- Screens laid over the window ----
class Overlay : public juce::Component
{
public:
    Overlay();
    std::function<void()> onClose;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::Rectangle<int> box() const;
protected:
    FlatButton done { "Done" };
    juce::String title;
    juce::Colour colour { 0xffe7eae5 };
};

class SplitterOverlay final : public Overlay
{
public:
    SplitterOverlay (Context&, Chain*, int index, const juce::String& title, juce::Colour);
    ~SplitterOverlay() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct Lane;
    SplitterEffect* splitter() const;
    void rebuild();
    Context& ctx;
    Chain* chain;
    int index;
    Segmented bands { { "2  Low / High", "3  Low / Mid / High" }, juce::Colour (0xffe7eae5) };
    FlatButton spectrumButton { "See spectrum" }, slope { "24 dB/oct" };
    SplitterGraph graph;
    struct Strip;
    std::unique_ptr<Strip> strip;
    std::vector<std::unique_ptr<Lane>> lanes;
    bool spectrum = false;
};

class TrimOverlay final : public Overlay, private juce::Timer
{
public:
    explicit TrimOverlay (Context&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
private:
    void timerCallback() override;
    Context& ctx;
    WaveView hitWave, bodyWave, seamWave;
    FlatButton hitIn { "+" }, hitOut { "-" }, bodyIn { "+" }, bodyOut { "-" }, resetHit { "Reset to auto-cut" }, resetBody { "Reset to auto-cut" },
               snap { "Snap to zero crossing" };
    std::shared_ptr<const SoundStitchProcessor::Rendered> shown;
    void setupMarkers();
};

class SettingsOverlay final : public Overlay
{
public:
    SettingsOverlay (Context&, std::function<void (float)> setScale, std::function<void()> openThemeEditor);
    ~SettingsOverlay() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    void refreshPresets();
    Context& ctx;
    std::function<void (float)> setScale;
    std::function<void()> openThemeEditor;
    std::vector<std::unique_ptr<FlatButton>> presetButtons, sizeButtons;
    juce::TextEditor presetName;
    FlatButton savePreset { "Save preset" }, deletePreset { "Delete" }, themeMenu { "Interface theme" }, editTheme { "Edit interface colours..." },
               gate { "Notes: hold to play" }, snap { "Snap cuts to zero crossings" }, reset { "Reset to default" };
    juce::ColourSelector picker { juce::ColourSelector::showColourspace | juce::ColourSelector::showSliders };
    int selectedRole = 0;
    std::array<juce::Rectangle<int>, 3> roleRows;
    struct PickerListener;
    std::unique_ptr<PickerListener> pickerListener;
};
}
