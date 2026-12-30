#pragma once
#include "Widgets.h"
#include "Stitch/StitchWidgets.h"

// Implemented by the editor: the plug-in chooser, menus and crossover edits live there.
class StripHost
{
public:
    virtual ~StripHost() = default;
    // `slot` may equal the band's slot count: the chosen effect then goes into a new slot.
    virtual void chooseEffect (int band, int slot, juce::Component& target) = 0;
    virtual void setCrossoverFrequency (int index, float hz) = 0;
    virtual void showLfo (int band, int slot) = 0;                     // slot -1: the Band Mix LFO
    // Copy/paste band state, chain presets, move, remove. atMouse: at the mouse (a right-click) rather than under `target`.
    virtual void showBandMenu (int band, juce::Component& target, bool atMouse = false) = 0;
    virtual void bandDrag (int band, const juce::MouseEvent&, int phase) = 0;   // 0 down, 1 drag, 2 up
    virtual bool isFavourite (const juce::String& format, const juce::String& name) = 0;
    virtual void setFavourite (const juce::String& format, const juce::String& name, bool) = 0;
    // The FAVORITES type a favorite is listed under (DELAY, REVERB ...; 0.16.0): the plug-in's own, or one set by hand.
    virtual juce::String getFavouriteType (const juce::String& format, const juce::String& name) { juce::ignoreUnused (format, name); return {}; }
    virtual void setFavouriteType (const juce::String& format, const juce::String& name, const juce::String& type) { juce::ignoreUnused (format, name, type); }
};

// One effect slot (0.31.0, his picks 970 to 980): a dot that turns it on and off, its name in large light letters, who made it under it (Triad's own with their icon), how much of it one hears on the right,
// and under all of it a line with a small fader: the mix. Where an LFO moves the mix, a shadow shows how far it goes. The LFO's button and the grip come in from the right while the mouse is on the row.
// Click the name: open the loaded effect's window, or choose an effect for an empty slot.
// Click the arrow (or right-click): replace, copy / paste plugin state, move, bypass, LFO, favourite or remove.
// Press and drag a row up or down to move the effect to another slot of its band.
class SlotRow final : public juce::Component
{
public:
    SlotRow (TriadProcessor&, StripHost&, int band, int slot, juce::Colour);
    void update (const TriadProcessor::SlotInfo&, int slotCount);
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
    void showMenu();
    void recolour (juce::Colour);   // (the band has another colour)
    void setLifted (bool on) { lifted = on; setAlpha (on ? 0.92f : 1.0f); repaint(); }   // drawn as picked up while dragged
    double latencyMs (int samples) const;
    void animate (double dt = 1.0 / 60.0);   // every frame: an LFO turns the knob (it glides between audio blocks)
    float hovered() const noexcept { return in; }                          // 0..1: how far the LFO's button and the grip have come in
    void driveLater (double fromPercent, double seconds) { if (! info.modulated && std::abs (fromPercent - knob.getValue()) > 0.05) { motor.send (fromPercent * 0.01, knob.getValue() * 0.01, seconds); shownMix = (float) fromPercent; repaint(); } }   // a mutation: its fader waits for the light
    bool isModulated() const noexcept { return info.modulated; } juce::Point<float> dotAt() const { return own() ? juce::Point<float> { 29.0f, 13.0f } : juce::Point<float> { 6.0f, 13.0f }; }
    std::pair<float, float> getSweep() const noexcept { return sweep; }     // how far something moves its mix, 0..1
    double shownValue() const;               // what the fader and its number show: where the LFO has it; in the hand, what is being set
    juce::String latencyText (int samples) const;
    triad::stitch::ValueSlider knob;
    static constexpr int high = 38, lineAt = 31;   // its height, and where the line runs
    juce::Rectangle<int> ledArea() const { return { 0, 0, 22, 27 }; }
    juce::Rectangle<int> arrowArea() const { return { getWidth() - 20, 0, 20, 23 }; }
    juce::Rectangle<int> lfoArea() const { return { getWidth() - 56, 0, 34, 23 }; }
private:
    TriadProcessor& processor;
    StripHost& host;
    int band, slot, count = 1;
    juce::Colour colour;
    TriadProcessor::SlotInfo info;
    float shownMix = -1.0f;   // where an LFO has the fader now (follows info.liveMix smoothly), or its motor
    float in = 0.0f; std::pair<float, float> sweep; triad::stitch::Motor motor; bool own() const; int nameLeft() const; float grown() const { return in * in * (3.0f - 2.0f * in); }
    float slid = 0.0f; double hoverFor = 0.0;   // (0.29.0) a name too long for its row: how far it has slid under the mouse, and for how long that has been there
    double sinceHeld = 1.0;   // seconds since the hand let go: it glides back to the LFO
    bool hover = false, first = true, lifted = false;
    // The fader is drawn by the row (its shadow and its cap reach over it): the row redraws when the mouse comes onto it, leaves it or moves it.
    struct KnobWatch final : public juce::MouseListener
    {
        explicit KnobWatch (SlotRow& r) : row (r) {}
        void mouseEnter (const juce::MouseEvent&) override { row.repaint(); }
        void mouseExit (const juce::MouseEvent&) override { row.repaint(); }
        void mouseDown (const juce::MouseEvent&) override { row.repaint(); }
        void mouseUp (const juce::MouseEvent&) override { row.repaint(); }
        SlotRow& row;
    } knobWatch { *this };
    // The row's parts, each with its own hint (0.25.0): what is pressed in them the row takes, as ever.
    struct Part final : public juce::Component
    {
        explicit Part (SlotRow& r) : row (r) { setAccessible (false); }
        void mouseDown (const juce::MouseEvent& e) override { row.mouseDown (e.getEventRelativeTo (&row)); }
        void mouseDrag (const juce::MouseEvent& e) override { row.mouseDrag (e.getEventRelativeTo (&row)); }
        void mouseUp (const juce::MouseEvent& e) override { row.mouseUp (e.getEventRelativeTo (&row)); }
        void mouseEnter (const juce::MouseEvent& e) override { row.mouseEnter (e.getEventRelativeTo (&row)); }
        void mouseExit (const juce::MouseEvent& e) override { row.mouseExit (e.getEventRelativeTo (&row)); }
        SlotRow& row;
    };
    Part lightPart { *this }, namePart { *this }, wavePart { *this }, gripPart { *this };
};

// The "+" under the last slot: adds a slot and picks its effect in one go.
class AddSlotButton final : public juce::Component
{
public:
    AddSlotButton (StripHost&, int band, juce::Colour);
    void setSlotCount (int n) { count = n; }
    void recolour (juce::Colour c) { colour = c; repaint(); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
private:
    StripHost& host;
    int band, count = 1;
    juce::Colour colour;
    bool hover = false;
};

class BandStrip final : public juce::Component
{
public:
    static constexpr int gap = 10, widest = 480;
    // How wide a column is, for so many bands: they fill the width up to four; with one, Pre and Post stand beside it in sight. (The Matrix has the same columns.)
    static int inSight (int bands) { return bands <= 1 ? 3 : juce::jmin (4, bands); }
    static int columnWidth (int available, int bands) { const int n = inSight (bands); return juce::jlimit (60, widest, (available - gap * (n - 1)) / n); }
    static void paintNumber (juce::Graphics&, int band, int x, juce::Colour);   // its large number; Pre and Post by their names
    BandStrip (TriadProcessor&, StripHost&, int band);
    void update (const std::vector<float>& crossovers, int bandCount, float nyquist);   // a few times a second
    void updateEdges (const std::vector<float>& crossovers, int bandCount, float nyquist);   // every frame
    void animate (float level, double dt);                                             // every frame
    juce::Rectangle<int> meterArea() const;
    juce::Rectangle<int> peakTextArea() const;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void lookAndFeelChanged() override;          // other colours: the band's own on everything here, and the frequency labels
    juce::Colour getColour() const noexcept { return colour; }
    void resized() override;
    void placeRange();   // (streamlined) the range under the name
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;   // (its hint: the header can be dragged)
    void setLifted (bool);   // drawn as picked up while being dragged
    // A slot row pressed and dragged (phase 0 down, 1 drag, 2 up): the effect moves to where it is dropped.
    // Returns true while (and when) a drag is under way, so the row does not also take it as a click.
    bool slotDrag (int slot, const juce::MouseEvent&, int phase);
    bool isDraggingSlot() const noexcept { return slotDragState.active; }
    int getNumRows() const noexcept { return (int) rows.size(); }
    SlotRow& getRow (int slot) { return *rows[(size_t) slot]; }
    AddSlotButton& getAddButton() noexcept { return addButton; }
    juce::Slider& getMixKnob() { return mix; }
    juce::Slider& getVolumeSlider() { return volume; }
    juce::Slider& getShownMix() { return mixShown->isVisible() ? *mixShown : mix; }              // the one that is seen
    juce::Slider& getShownVolume() { return volumeShown->isVisible() ? *volumeShown : volume; }
    juce::Button& getMuteButton() { return muteButton; }
    juce::Button& getSoloButton() { return soloButton; }
    juce::Button& getLock() { return lock; }                  // (0.29.0) MUTATE leaves it as it is
    juce::Rectangle<int> getRowsArea() const { return slotView.getBounds(); }   // where its rows are seen
    juce::Rectangle<int> getUpperPart() const;                // all of it but the volume
    int getBand() const noexcept { return band; }
    bool isPre() const noexcept { return band == TriadProcessor::preBand; }     // the PRE chain's strip
    bool isPost() const noexcept { return band == TriadProcessor::postBand; }   // the POST chain's strip
    bool isExtra() const noexcept { return isPre() || isPost(); }
    static constexpr int preferredHeight = 352;   // header, six slot rows before scrolling, volume and band mix
    static int inset() { return stitch::bandCornersOn().load (std::memory_order_relaxed) ? 14 : 4; }   // from its edge to what stands in it
    juce::Button& getMenuButton() noexcept { return menuButton; }
    juce::Rectangle<int> numberArea() const { return { inset() + 1, 0, isExtra() ? 78 : 38, 58 }; }   // (the lights of a mutation)
    static inline bool streamlined = true;         // 0.23.0 (25 Dec): the range compact under the name, no x (remove: the ... menu)
    static inline int stitchVariant = 1;           // the footer: 1 = B, compact (chosen 25 Dec); 0 = A, the band mix a large knob
    // 0.31.0: its number, large; beside it the range, and under that Mute, Solo, the lock and the menu, on the right. Narrow (four bands and more): M and S.
    bool wideHeader() const noexcept { return getWidth() >= 290; }
    int headerHeight() const noexcept { return 59; }
private:
    juce::String title() const;
    juce::Point<int> rangeAt() const;   // where the range's words start
    void rebuildRows (int count);
    void colourFooter();   // the band mix and the volume in the band's colour
    void layoutRows();
    void refreshRows();
    TriadProcessor& processor;
    StripHost& host;
    int band;
    juce::Colour colour;
    juce::TextButton removeButton, menuButton;
    juce::Label startLabel, endLabel;
    juce::Viewport slotView;
    juce::Component slotHolder;
    std::vector<std::unique_ptr<SlotRow>> rows;
    AddSlotButton addButton;
    std::unique_ptr<juce::Slider> mixOwner, volumeOwner;   // Sound Stitch's knob (the band mix) and fader (the volume)
    juce::Slider& mix;
    juce::Slider& volume;
    // An LFO on the band's mix or volume turns the knob, moves the fader: these are seen then, over the real ones, which
    // keep the set value and take the mouse (in the hand, the real one is seen: what is being set).
    std::unique_ptr<juce::Slider> mixShown, volumeShown;
    void follow (juce::Slider& real, juce::Slider& shown, bool moved, double value, double dt);
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment, volumeAttachment;
    juce::TextButton muteButton { "MUTE" }, soloButton { "SOLO" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteAttachment, soloAttachment;
    // Open or shut, always there: a locked band stays exactly as it is while the others mutate (0.29.0, 861).
    struct Lock final : public juce::Button { explicit Lock (BandStrip& s) : juce::Button ("Lock"), strip (s) {} void paintButton (juce::Graphics&, bool, bool) override; BandStrip& strip; } lock { *this };
    bool shownSilent = false;   // another band is soloed: this one is not heard
    float startHz = 0.0f, endHz = 0.0f, level = 0.0f, peakHold = 0.0f;
    int chainLatency = 0;
    double holdTime = 0.0;
    bool lifted = false;
    struct SlotDragState { int slot = -1; float startY = 0.0f; int startTop = 0; bool active = false; int target = -1; } slotDragState;
};
