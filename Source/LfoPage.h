#pragma once
#include "Widgets.h"
#include "ShapePanel.h"

class LfoPage;

// An LFO of one of Triad's bands (or PRE / POST), as the shape panel edits it.
struct LfoShapeHost final : ShapeHost
{
    LfoShapeHost (TriadProcessor& p, LfoPage& o) : processor (p), page (o) {}
    TriadProcessor& processor;
    LfoPage& page;
    int band = 0, lfo = 0;
    bool hasBackdrop() const override;
    bool backdropFollowsPlayhead() const override;
    void paintBackdrop (juce::Graphics&, juce::Rectangle<float> plot) override;
    triad::mod::Shape getShape() const override { return processor.getLfoInfo (band, lfo).shape; }
    void setShape (const triad::mod::Shape& s, bool undoable) override { processor.setLfoShape (band, lfo, s, undoable); }
    void beginEdit() override { processor.beginLfoEdit (band, lfo); }
    bool canUndo() const override { return processor.getLfoInfo (band, lfo).canUndo; }
    bool canRedo() const override { return processor.getLfoInfo (band, lfo).canRedo; }
    bool undo() override { return processor.undoLfo (band, lfo); }
    bool redo() override { return processor.redoLfo (band, lfo); }
    int getLength() const override { return processor.getLfoInfo (band, lfo).length; }
    bool canResetShape() const override { return true; }
    void resetShape() override { processor.resetLfoShape (band, lfo); }
    void setLength (int index) override { processor.setLfoLength (band, lfo, index); }
    float getPhase() const override { return processor.getLfoPhase (band, lfo); }
    float getPhaseNow() const override { return processor.getLfoPhaseNow (band, lfo); }
    juce::Colour getColour() const override { return triad::ui::bandColour (band); }
    juce::String valueLabel (int percent) const override;   // Hz for an LFO on one band edge (0.18.0)
    // Design (band-edge LFOs): the frequency at each point and how far each line moves it.
    juce::String pointLabel (const triad::mod::Point&) const override;
    juce::String segmentLabel (const triad::mod::Point& from, const triad::mod::Point& to) const override;
    int segmentLabelMode() const override;
    bool fillsUnderLine() const override;
    std::vector<std::pair<float, juce::String>> valueMarks() const override;
    void setStatus (const juce::String& text) override { processor.setStatus (text); }
};

// The LFO tab: band chooser, one tab per LFO (labelled with what it moves), the shape panel (grid, toolbar,
// palette), the routing list (where this LFO goes, how much) and the shape generator.
class LfoPage final : public juce::Component
{
public:
    explicit LfoPage (TriadProcessor&);
    ~LfoPage() override;
    void refresh();
    void select (int band, int lfo);
    int getBand() const noexcept { return band; }
    int getLfo() const noexcept { return lfo; }
    ShapeEditor& getEditor() noexcept { return shapes.getEditor(); }
    ShapePanel& getShapePanel() noexcept { return shapes; }
    // The generator: a new shape in the style of the sliders, on the editor's grid (undoable).
    void generate() { generator.generate(); }
    void setGeneratorStyle (float angular, float soft, float chaos) { generator.setStyle (angular, soft, chaos); }   // 0..1 each
    triad::mod::Style getGeneratorStyle() const { return generator.getStyle(); }
    void setGeneratorSeed (juce::int64 seed) { generator.setSeed (seed); }
    juce::Button& getGenerateButton() noexcept { return generator.getGenerateButton(); }
    juce::Slider& getChaosSlider() noexcept { return generator.getChaosSlider(); }
    // The preset palette (see ShapePanel).
    static constexpr int paletteSize = 14;   // 0.23.0: the browser under the grid, 7 across, 14 a page
    static constexpr int userFolder = ShapePanel::userFolder;
    void setPaletteCategory (int category) { shapes.setPaletteCategory (category); }
    int getPaletteCategory() const noexcept { return shapes.getPaletteCategory(); }
    void setPalettePage (int page) { shapes.setPalettePage (page); }
    int getPalettePage() const noexcept { return shapes.getPalettePage(); }
    int getNumPalettePages() const { return shapes.getNumPalettePages(); }
    // SAVE: keeps this LFO's shape in the USER folder (asks for a name through askName, when set).
    std::function<void (const juce::String& title, const juce::String& initial, std::function<void (const juce::String&)>)> askName;
    juce::File saveShapeToUser (const juce::String& name) { return shapes.saveShapeToUser (name); }
    juce::Button& getSaveButton() noexcept { return shapes.getSaveButton(); }
    void showUserShapeMenu (const juce::File& file) { shapes.showUserShapeMenu (file); }
    void startLearn (int slot);   // LEARN: the next knob moved in one of the band's effect windows is linked to this LFO
                                  // (opens the window of this slot's effect if it is closed)
    juce::Button& getAddRouteButton() noexcept { return addRouteButton; }
    juce::Button& getLearnButton() noexcept { return learnButton; }
    void showLearnMenu();          // LEARN: straight into the effect's window (several effects: pick one)
    // Trigger (0.14.0; 0.26.0: on top of the side menu, every choice in sight): 0 Song, 1 Audio, 2 This band, 3 Full sound, 4 Every hit, 5 After a pause; the threshold.
    juce::Component& getTriggerPanel() noexcept;
    juce::Button& getTriggerChoice (int) noexcept;
    juce::Slider& getTriggerThreshold() noexcept;
    int getNumPaletteButtons() const noexcept { return shapes.getNumPaletteButtons(); }
    juce::Button* getPaletteButton (int i) const { return shapes.getPaletteButton (i); }
    void resized() override;
    // The band / PRE / POST buttons above the grid: narrower when there are many.
    int chipWidth() const noexcept { return juce::jlimit (48, 76, (getWidth() - routingWidth - nowWidth() - 120) / juce::jmax (1, (int) bandButtons.size())); }
    // BAND NOW (0.22.0, Thomas: "a visual display of ... what the band looks like ... to get a better idea of what you're
    // affecting"): for every LFO, at the top beside TRIGGER, as tall as the band and LFO rows.
    int nowWidth() const noexcept { return juce::jlimit (200, 340, getWidth() / 4); }
    void paint (juce::Graphics&) override;
    void lookAndFeelChanged() override { colourBandButtons(); }   // the theme changed
    // Behind the grid (0.15.0, the gear menu's LFO BACKGROUND): nothing, the sound coming in as a waveform across the
    // LFO's cycle (a new trace at each restart with TRIGGER: AUDIO), or the live spectrum with the band's range lit.
    TriadSettings::Backdrop getBackdrop() const;
    bool hasBackdrop() const;
    bool showsWave() const;   // the waveform (not the spectrum, not a band's edges) behind the grid
    void paintBackdrop (juce::Graphics&, juce::Rectangle<float> plot);
    // Design: a band-edge LFO's grid shows what passes and what is cut (as Ableton's Auto Filter), and the spectrum
    // behind it can be switched on and off (SPECTRUM), lit where the band is.
    bool showsEdges() const;
    bool edgeSpectrum = true;
    juce::TextButton spectrumButton { "SPECTRUM" };
    // 0.21.0 (Thomas: "a spectrum button on every LFO ... and full spectrum"): SPECTRUM on every LFO's grid (the band's
    // sound behind it; for an LFO not on the band edges it is the gear menu's LFO TAB: BEHIND THE GRID, switched between
    // the spectrum and what it was), and FULL SPECTRUM beside it: 20 Hz to 20 kHz, or (off) just the range the LFO works
    // in as large as the grid (its band as set; locked, the band; on the band edges, where it takes them).
    juce::TextButton fullSpectrumButton { "FULL SPECTRUM" };
    triad::mod::Shape getEditorShape() { return shapes.getEditor().getShape(); }   // the wave on the grid
    bool spectrumShown() const;
    void setSpectrumShown (bool);
    void updateSpectrumButtons();
    // The frequencies across the grid for a range (0..1 from 20 Hz to 20 kHz, in octaves): at least an octave wide.
    std::pair<float, float> spectrumView (float lowU, float highU) const;
    // 0.20.0 (Thomas: "the slope borders seem so hard cut"): SLOPE beside it, how soft the edges a band-edge LFO moves
    // are (the slope of those dividers, 6 to 96 dB/oct, as on the BANDS tab).
    triad::stitch::TypeButton slopeButton { "SLOPE" };
    stitch::TypeBox slopeTyping;
    void showSlopeMenu();
    std::vector<int> movedDividers() const;
    // Right-click an LFO's tab (0.20.0): on / off, its wave copied, pasted or reset, removed, and the band's state.
    void showLfoMenu (int lfo);
    void visibilityChanged() override;
    // BAND NOW (design, Thomas): in the ROUTING card of a band-edge LFO, the band's curve where its edges are right now
    // (no spectrum), with dashed curves where the LFO takes it at its lowest and highest.
    class EdgeNow;
    bool isEdgeNowShowing() const;
    juce::Rectangle<int> getEdgeNowBounds() const;
    juce::Rectangle<int> getRoutingArea() const noexcept { return routingArea; }
    GenerateDrawer& getRoutingDrawer() noexcept { return routingDrawer; }

private:
    void updateSlopeButton();
    void rebuild();
    void updateToolbar();
    juce::String signature() const;

    TriadProcessor& processor;
    int band = 0, lfo = 0;
    juce::String builtSignature;
    std::vector<std::unique_ptr<juce::TextButton>> bandButtons;
    std::vector<int> bandButtonIndex;   // the band (or PRE / POST) of each
    void colourBandButtons();
    juce::Viewport tabView;
    juce::Component tabHolder;
    std::vector<std::unique_ptr<juce::Button>> tabs;
    triad::ui::IconButton addLfoButton { triad::ui::IconButton::Icon::plus, "Another LFO" };
    class TriggerPanel;
    std::unique_ptr<TriggerPanel> trigger;
    int routingTop = 0;            // where Routing begins, under it
    LfoShapeHost host { processor, *this };
    struct Backdrop;
    std::unique_ptr<Backdrop> backdrop;
    mutable TriadSettings::Backdrop backdropMode = TriadSettings::Backdrop::off;
    mutable bool backdropAudio = false, fullSpectrum = false;
    triad::mod::Shape seenShape;   // the LFO's wave when last looked at (refresh)
    std::array<TriadSettings::Backdrop, 2> beforeSpectrum { TriadSettings::Backdrop::off, TriadSettings::Backdrop::waveform };   // SONG, AUDIO
    mutable double backdropChecked = -1.0;
    juce::SharedResourcePointer<TriadSettings> settings;
    ShapePanel shapes;
    GeneratorPanel generator;
    GenerateDrawer drawer;   // (0.23.0 mock-up)
    // (0.23.0 mock-up, Thomas: "take the routing and the trigger and do the same kind of ... drop in and drop out menus"):
    // TRIGGER and ROUTING in a drawer from an icon at the top right; BAND NOW larger in the room that leaves.
    struct Holder final : public juce::Component
    {
        std::function<void (juce::Graphics&)> onPaint;
        void paint (juce::Graphics& g) override { if (onPaint) onPaint (g); }
    };
    Holder routingHolder;
    GenerateDrawer routingDrawer;
    // What an LFO moves (0.26.0, his pick 31): three dots, as many lit as things it moves, each as large as the LFO is high there and then.
public:
    struct Moved { int on = 0; juce::String words; float value[3] { 0.5f, 0.5f, 0.5f }; };
    static Moved whatItMoves (const TriadProcessor&, int band, int lfo);
    static float drawMoved (juce::Graphics&, juce::Point<float> left, float size, const Moved&, juce::Colour);   // the dots; returns where they end
private:
    // (mock-up) the band and the LFO as two drop-downs in one quiet row, in place of the chips and the cards.
    struct Chooser final : public juce::Button, private juce::Timer
    {
        Chooser() : juce::Button ({}) {}
        ~Chooser() override { stopTimer(); }
        std::function<Moved()> moved;            // an LFO's: what it moves, drawn between its name and that (0.26.0)
        void follow() { if (moved && moved().on > 0) startTimerHz (30); else stopTimer(); repaint(); }
        void timerCallback() override { if (isShowing() && ! dots.isEmpty()) repaint (dots.getSmallestIntegerContainer()); }
        juce::Rectangle<float> dots;
        juce::String name, detail;
        juce::Colour colour;
        bool light = false, showLight = false;
        std::function<void()> onLight, onMenu;   // a click on the light: on / off; a right-click: the LFO's menu
        void paintButton (juce::Graphics&, bool over, bool down) override;
        void mouseDown (const juce::MouseEvent& e) override
        {
            handled = (e.mods.isPopupMenu() && onMenu) || (showLight && onLight && e.x < 26);
            if (! handled) { juce::Button::mouseDown (e); return; }
            auto call = e.mods.isPopupMenu() ? onMenu : onLight;
            juce::MessageManager::callAsync ([call] { if (call) call(); });
        }
        void mouseDrag (const juce::MouseEvent& e) override { if (! handled) juce::Button::mouseDrag (e); }
        void mouseUp (const juce::MouseEvent& e) override { if (! handled) juce::Button::mouseUp (e); }
        void mouseMove (const juce::MouseEvent& e) override { if (showLight) stitch::setHint (*this, e.x < 26 ? "On or off" : "Which LFO, right-click for more"); juce::Button::mouseMove (e); }
        bool handled = false;
    };
    Chooser bandChooser, lfoChooser;
    void showBandChooserMenu();
    void showLfoChooserMenu();
    bool drawers() const noexcept { return GenerateDrawer::enabled; }
    void paintRouting (juce::Graphics&, juce::Rectangle<int> area);
    std::vector<std::unique_ptr<triad::ui::RouteRow>> routeRows;
    juce::TextButton addRouteButton { "+ ROUTE TO..." }, removeLfoButton { "REMOVE LFO" }, learnButton { "LEARN" };
    juce::Viewport routeView;      // the ROUTING cards, scrolling (0.16.1)
    juce::Component routeHolder;
    juce::Rectangle<int> routingArea, generatorArea, hintArea;
    std::unique_ptr<EdgeNow> edgeNow;
    static constexpr int routingWidth = 156;   // 0.22.0 (Thomas: "shave a third off of it"): 232 before; the grid has the rest
};
