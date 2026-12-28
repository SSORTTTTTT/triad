#pragma once
#include "Stitch/StitchWidgets.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include "AudioEngine.h"
#include "UiCommon.h"
#include "InkMenu.h"
#include "SoundPicture.h"
#include <complex>

// What the frequency panel shows and edits: Triad's bands, or Triad Split's. (No Triad code here, so Triad
// Split draws its bands with exactly the same panel.)
struct CrossoverHost
{
    virtual ~CrossoverHost() = default;
    virtual juce::String getProductName() const = 0;              // "Triad", "Triad Split" (in tooltips)
    virtual int getBandCount() const = 0;
    virtual std::vector<float> effectiveCrossovers() const = 0;   // one per divider, in order, as heard
    virtual int getCrossoverSlope (int index) const = 0;          // slope order (x 6 dB/oct)
    virtual juce::RangedAudioParameter* crossoverParameter (int index) const = 0;
    virtual juce::RangedAudioParameter* slopeParameter (int index) const = 0;
    virtual double getSampleRateForDisplay() const = 0;
    float nyquistFrequency() const { return (float) getSampleRateForDisplay() * 0.5f; }
    virtual void setAllCrossoverSlopes (int order) = 0;
    virtual bool addBand (float hz = -1.0f) = 0;                  // split the band at hz (<= 0: the widest band)
    virtual bool removeBand (int band) = 0;
    virtual triad::SpectrumTap& getSpectrum() = 0;
    // Triad only: the PRE / POST buttons, LIVE, and the band menu's copy / paste / LFO items.
    virtual bool hasChains() const { return false; }
    virtual bool hasLiveMode() const { return false; }
    virtual bool isLiveMode() const { return false; }
    virtual void setLiveMode (bool) {}
    virtual bool hasBandState() const { return false; }
    virtual void copyBandState (int) {}
    virtual void pasteBandState (int) {}
    virtual void resetBandState (int) {}                          // 0.20.0
    virtual bool canPasteBandState() const { return false; }
    virtual juce::String pasteBandDescription() const { return {}; }
    // Triad only (0.18.0): LFOs on the band edges. The range an LFO sweeps a divider across ({0, 0}: none), and the
    // LFO already linked to a band's edge (-1: none).
    virtual bool canLinkToLfo() const { return false; }
    // Whether a band is heard (MUTE and SOLO): a band that is not loses its colour in the panel (0.18.0, Thomas).
    virtual bool isBandHeard (int) const { return true; }
    virtual std::pair<float, float> crossoverSweep (int) const { return {}; }
    virtual int edgeLfo (int /*band*/, int /*edge*/) const { return -1; }
    // Where the dividers are as heard right now, moved by their LFOs (the panel's dividers stay where they are set,
    // so they can be clicked and dragged; the movement is shown behind them as a ghost, 0.19.0).
    virtual std::vector<float> heardCrossovers() const { return effectiveCrossovers(); }
    // LOCK (0.19.0): the band's edge LFOs kept inside the band (-1: none that can be, 0: not all, 1: all locked).
    virtual int edgeLockState (int /*band*/) const { return -1; }
    virtual bool isMovementShown (int /*band*/) const { return true; }   // 0.28.0, "Show its movement" (706 b)
    virtual void setMovementShown (int /*band*/, bool) {}
    // Ghost movement on / off (0.20.0: also in the band menu; kept in the settings by the host).
    virtual void setGhostMovement (bool) {}
    virtual void setEdgesLocked (int /*band*/, bool) {}
    // The range lane (0.21.0, Thomas): an end of a divider's range dragged left or right changes where its LFO takes
    // it (the LFO's wave is stretched to match). begin: false when the range cannot be changed.
    virtual bool beginSweepDrag (int /*divider*/, bool /*highEnd*/) { return false; }
    virtual void dragSweepTo (float /*hz*/) {}
    virtual void endSweepDrag() {}
    virtual juce::String sweepDescription (int /*divider*/) const { return {}; }   // "LFO 3 of band 2 (high cut)"
};

// The frequency panel: a live spectrum of the incoming audio, the bands, and one draggable divider
// per crossover. Every gesture edits the same crossover parameters as automation and recall.
// Double-click empty space (or press + BAND) to split a band.
// Each divider also has a slope dot higher up: drag it up for a soft slope (bands blend into each
// other), down for a hard cut; its readout shows the slope in dB/octave (click it for a list).
// Each band is drawn as its own coloured response curve, so the overlap between bands is visible.
class CrossoverDisplay final : public juce::Component, public juce::TooltipClient
{
public:
    explicit CrossoverDisplay (CrossoverHost&);
    explicit CrossoverDisplay (std::unique_ptr<CrossoverHost> owned);   // keeps the host
    ~CrossoverDisplay() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    void refresh();
    void refreshIfChanged();   // refresh() only when the bands, crossovers or slopes changed
    static float soundLight (float top) { return 0.55f + 0.85f * juce::jlimit (0.0f, 1.0f, (top - 0.10f) / 0.62f); }   // how bright a band's sound is drawn, from how high it stands (0..1): 1 at the middle
    // Peak levels since the last call (linear) and Triad's CPU share, once a frame (dt: seconds since the last).
    void setMeters (float input, float output, float cpu = 0.0f, double dt = 0.05);
    // Latency meter: what Triad reports to the DAW, and which effects add it (for its tooltip).
    void setLatency (int samples, double sampleRate, const juce::String& breakdown);
    juce::Button& getLiveButton() noexcept { return liveButton; }
    juce::String getLatencyText() const;
    void showBandMenu (int band, float hz);
    void showCrossoverMenu (int index);
    int bandAt (float x) const;
    std::function<void (int band)> onEditBandLfo;
    // "~ Link to LFO": the band's edge (0 low, 1 high, 2 move the band, 3 open / close) to an LFO of that band.
    std::function<void (int band, int edge)> onLinkEdges;
    std::function<void (int band)> onDrawMove;   // "Draw the band's movement" (591, 645)
    enum { bandRemove = 1, bandAdd, bandLfo, bandCopy, bandPaste, bandReset, bandDraw, bandShow, linkBase = 200, lockItem = 9 };   // linkBase + 9: its LFOs stay inside the band (0.19.0)
    triad::ink::Sheet bandSheet (int band, float hz);   // the band's menu
    // Gear menu > BANDS TAB > Ghost movement (0.19.0, Thomas: "you can't click anything because it's moving all the
    // time"): the dividers always stay where they are set; with an LFO on the band edges and this on, the band as it
    // is right now shows behind them, smaller, see-through, its slopes dotted, and the spectrum is lit in its colour
    // where it is now (the rest dimmed, as with SOLO), with a dot on the range lane. Set by the editor (TriadSettings).
    static inline bool ghostMovement = true;
    // Sound Stitch's splitter picture (0.23.0 mock-up, Thomas: "the splitter area looks better in the new one ... maybe
    // just the peaks aren't tall enough"): each band's share of the sound in its colour, taller, the bands' curves
    // outlined, dashed dividers with a white dot below and the frequency on a dark tag. On (0.23.0, his OK) wherever
    // Sound Stitch's look is (Triad); Triad Split keeps the earlier picture.
    static inline bool splitterStyle = true;
    static bool splitterLook() noexcept { return splitterStyle && triad::stitch::enabled(); }
    static inline int splitterColours = 0;   // (mock-up) 0: Triad's band colours; 1: Sound Stitch's (the accent, turned)
    float xForFrequency (float) const;
    float frequencyForX (float) const;
    juce::Rectangle<float> plotBounds() const;
    int getNumHandles() const noexcept { return (int) handles.size(); }
    juce::Component* getHandle (int index) const;
    juce::Button& getAddButton() noexcept { return addButton; }
    void beginCrossoverGesture (int index);
    void dragCrossoverTo (float x);
    void endCrossoverGesture();
    void setCrossoverValue (int index, float hz);
    // Slope dot: the y position for a slope order, and a slope change as one undoable gesture.
    float slopeY (int order) const;
    int slopeForY (float y) const;
    void setSlope (int index, int order);
    void beginSlopeGesture (int index);
    void dragSlopeTo (int order);
    void endSlopeGesture();
    void showSlopeMenu (int index);
    static constexpr float slopeDragStep = 6.0f;   // mouse travel (pixels) per slope step when dragging the dot
    // The slope list; with `hz`, each slope also shows how much later the sound at that divider comes out.
    static std::vector<triad::ink::Part> slopeParts (int current, int idBase, float hz = 0.0f, double sampleRate = 48000.0);
    triad::ink::Part everyDivider() const;       // Hard (96 dB/oct), Default (24) or Soft (6) for all of them: `allDividersBase` + order
    static constexpr int allDividersBase = 1000;
    // PRE: shows or hides the PRE chain's strip (the editor decides; it keeps the button up to date).
    std::function<void()> onTogglePre, onTogglePost;
    void setPreState (bool shown, int effects) { setChainState (preButton, "PRE", shown, effects); }
    void setPostState (bool shown, int effects) { setChainState (postButton, "POST", shown, effects); }
    juce::Button& getPreButton() noexcept { return preButton; }
    // Sound Stitch's look (Triad's window, 25 Dec 2026): the buttons as words, no panel, the picture in a dark box.
    void applyStitchLook();
    juce::Rectangle<float> pictureBox() const;   // (Sound Stitch's look) the dark box round the spectrum and the bands
    juce::Button& getPostButton() noexcept { return postButton; }
    void typeFrequency (int divider);
    void typeSlope (int divider);
    juce::TextEditor* getTypingBox() const { return typing.box(); }
    juce::Rectangle<float> slopeReadoutBounds (int index) const;
    int getActiveSlope() const noexcept { return activeSlope; }
    void updateSpectrum (double dt = 1.0 / 30.0);
    // Called on each frame it draws (up to 120 a second), before the spectrum: what else moves with the screen.
    std::function<void (double dt)> onFrame;
    triad::ui::FramePacer& getPacer() noexcept { return *pacer; }
    int getStaticLayerRenders() const noexcept { return staticRenders; }
    bool isSpectrumVisible() const noexcept { return spectrumVisible; }
    // The range lane under the spectrum (0.18.0; 0.21.0: taller, its ends draggable): where LFOs take each divider.
    // In Triad's picture (0.25.0) it is there only while an LFO moves a divider: else the bands reach down to the row of words.
    // 0.28.0 (740: "all on one line", with the single numbers sliding on top): every moving band on one thin line where the bands' names stand; nothing under the picture any more.
    bool oneLine() const { return splitterLook() && host.canLinkToLfo(); }
    float lineY() const { return plotBounds().getY() + 30.0f; }
    int laneBand (int divider) const { return host.edgeLfo (divider, 1) >= 0 || host.edgeLfo (divider, 2) >= 0 || host.edgeLfo (divider, 3) >= 0 ? divider : divider + 1; }   // whose LFO moves it (the band above, when only its low edge moves)
    float laneOffset (int band) const { const auto all = movingBands(); const auto at = std::find (all.begin(), all.end(), band); return all.size() < 2 || at == all.end() ? 0.0f : ((at - all.begin()) % 2 == 0 ? -2.2f : 2.2f); }
    float laneHeight() const { return ! host.canLinkToLfo() ? 22.0f : oneLine() ? 0.0f : 30.0f; }   // Triad Split (no LFOs) as before
    bool dividersMove() const { return std::any_of (sweeps.begin(), sweeps.end(), [] (const auto& s) { return s.second > 0.0f; }); }
    struct LaneRange { int divider = -1; float x1 = 0.0f, x2 = 0.0f, y = 0.0f; juce::String label; float labelWidth = 0.0f; bool quietLow = false, quietHigh = false; };   // quiet: an end that lies inside the band's way (seen when the mouse is near)
    std::vector<LaneRange> laneRanges() const;
    struct LaneEnd { int divider = -1; bool high = false; };
    LaneEnd laneEndAt (juce::Point<float>) const;          // the range end there ({-1}: none)
    juce::Point<float> laneEndPosition (LaneEnd) const;
    juce::Rectangle<float> laneLabelBounds (const LaneRange&) const;
    void paintLaneLabel (juce::Graphics&, const LaneRange&) const;
    void paintOneLine (juce::Graphics&, const std::vector<float>& heard, const std::vector<int>& moving);
    LaneEnd getLaneDrag() const noexcept { return laneDrag; }

private:
    class Handle final : public juce::Component
    {
    public:
        Handle (CrossoverDisplay&, int);
        void paint (juce::Graphics&) override;
        bool hitTest (int x, int y) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        void focusGained (FocusChangeType) override { repaint(); }
        void focusLost (FocusChangeType) override { repaint(); }
        bool keyPressed (const juce::KeyPress&) override;
        void mouseMove (const juce::MouseEvent&) override;
        bool isOverSlopeDot (juce::Point<float> local) const;
    private:
        CrossoverDisplay& owner;
        int index;
        float grabOffset = 0.0f, slopeGrabY = 0.0f;
        int slopeGrabOrder = 4;
        bool draggingSlope = false;
    };
    void frame (double time);   // every frame of the screen (up to 60 a second): the spectrum
    float constrainValue (int, float) const;
    void paintStaticLayer (juce::Graphics&);
    void paintGhost (juce::Graphics&, const std::vector<float>& heard);   // the dividers as heard, behind the controls
    juce::Path bandResponse (int band, const std::vector<float>& at, bool fill, bool floor, float height = 1.0f) const;
    int lfoBandOf (int divider) const;   // the band whose LFO moves a divider (-1: none; with one from each side: the lower)
public:
    std::vector<int> movingBands() const;   // every band whose LFO moves one of its edges: each has its ghost (0.27.0: two bands can move the divider between them)
private:
    juce::ColourGradient litGradient (int band, const std::vector<float>& at, juce::Colour, float alpha) const;
    juce::Rectangle<float> readoutBoundsFor (int index, const std::vector<juce::Rectangle<float>>& taken) const;
    std::vector<juce::Rectangle<float>> pillRects() const;
    void paintStitchMeters (juce::Graphics&);
    void paintMeters (juce::Graphics&);
    void paintBandCurves (juce::Graphics&);
    void paintSlopeReadouts (juce::Graphics&);
    float pillTop (int index) const;
    void layoutPills();

    std::unique_ptr<CrossoverHost> ownedHost;
    CrossoverHost& host;
    std::vector<std::unique_ptr<Handle>> handles;
    juce::TextButton addButton { "+ BAND" }, preButton { "PRE" }, postButton { "POST" };
    static void setChainState (juce::TextButton&, const juce::String& name, bool shown, int effects);
    int activeHandle = -1, activeSlope = -1;
    std::vector<float> cuts;
    std::vector<int> pillRows;
    static constexpr float pillWidth = 78.0f, meterWidth = 120.0f;
    struct Meter { float level = 0.0f, hold = 0.0f; double holdTime = 0.0; void push (float v, double dt); };
    Meter inputMeter, outputMeter;
    int latencySamples = 0;
    double latencyRate = 48000.0;
    float cpuShown = 0.0f;
    juce::TextButton liveButton { "LIVE" };
    // What does not move (background, band curves, grid, labels) is drawn once into an image.
    juce::Image staticLayer;
    std::vector<float> staticKey, refreshKey;
    std::vector<std::pair<float, float>> sweeps;   // per divider: where its LFOs take it (empty: none)
    LaneEnd laneHover, laneDrag; bool laneNear = false;
    int staticRenders = 0;
    double lastFrame = 0.0;
    juce::SharedResourcePointer<triad::ui::FramePacer> pacer;
    juce::VBlankAttachment frames { this, [this] (double t) { frame (t); } };
    // In, Out, the latency and the CPU: each its own hint; a click on the latency lists which effects add it.
    struct Tip final : juce::Component, juce::TooltipClient
    {
        explicit Tip (CrossoverDisplay& o) : owner (o) {}
        int cell() const { return juce::jlimit (0, 3, getMouseXYRelative().x * 4 / juce::jmax (1, getWidth())); }
        juce::String getTooltip() override;
        void mouseUp (const juce::MouseEvent&) override;
        CrossoverDisplay& owner;
    } meterTip { *this };
    juce::String latencyList;
    // The frequency on a divider and its slope, typed (0.25.0: a right-click on either).
    stitch::TypeBox typing;
    juce::Rectangle<float> frequencyTag (int index) const;
    int frequencyTagAt (juce::Point<float>) const;
    int slopeReadoutAt (juce::Point<float>) const;

    static constexpr int fftSize = 8192;   // 0.20.0: twice the detail (5.9 Hz steps at 48 kHz)
    std::vector<float> samples, window, levels;
    std::vector<std::complex<float>> bins;
    float windowSum = 1.0f;
    uint32_t lastWriteIndex = 0;
    bool spectrumVisible = false;
    juce::Path spectrumLine, spectrumFill;
    // (splitter style) the sound from 20 Hz to 20 kHz (SoundPicture.h), and how much of it each band lets through at each
    // point (worked out again only when the bands change).
    static constexpr int feedPoints = triad::ui::SoundFeed::points;
    triad::ui::SoundFeed feed;
    std::vector<std::vector<float>> bandShares;
    std::vector<float> shareKey, feedX;
    float soundTop = 1.0f, paintedTop = 0.0f;   // how high the sound reaches, and where it was drawn last
    void updateShares();
    void paintFrequencies (juce::Graphics&);
    juce::Colour pictureColour (int band) const;
    double feedSilence = 0.0;
    juce::Rectangle<float> wideMeterRow() const;
    void paintWideMeters (juce::Graphics&);
    std::vector<juce::Path> curveFills, curveLines;
    std::vector<float> curveKey;
    friend class Handle;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrossoverDisplay)
};
