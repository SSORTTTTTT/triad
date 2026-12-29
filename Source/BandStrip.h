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

// One effect slot, laid out like an FL Studio mixer slot:
//   [>] Slot 3 / plug-in name ....... (~ LFO) (mix knob with %) (green on/off light)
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
    double shownValue() const;               // what the knob and its number show: where the LFO has it; in the hand, what is being set
    juce::String latencyText (int samples) const;
    triad::stitch::ValueSlider knob;
    // Sound Stitch's look: the on / off dot on the left, the grip (menu) on the right, the LFO wave before the mix value.
    juce::Rectangle<int> ledArea() const { return { 2, 0, 28, getHeight() }; }
    juce::Rectangle<int> arrowArea() const { return { getWidth() - 22, 0, 22, getHeight() }; }
    juce::Rectangle<int> lfoArea() const { return { knob.getX() - 38 - 22, 0, 22, getHeight() }; }
private:
    TriadProcessor& processor;
    StripHost& host;
    int band, slot, count = 1;
    juce::Colour colour;
    TriadProcessor::SlotInfo info;
    float shownMix = -1.0f;   // where an LFO has the knob now (follows info.liveMix smoothly)
    float slid = 0.0f; double hoverFor = 0.0;   // (0.29.0) a name too long for its row: how far it has slid under the mouse, and for how long that has been there
    double sinceHeld = 1.0;   // seconds since the hand let go: it glides back to the LFO
    bool hover = false, first = true, lifted = false;
    // The knob is drawn by the row (Sound Stitch's knob has a soft light round it, wider than the knob): the row
    // redraws when the mouse comes onto the knob, leaves it or turns it.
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
    static inline bool streamlined = true;         // 0.23.0 (25 Dec): the range compact under the name, no x (remove: the ... menu)
    static inline int stitchVariant = 1;           // the footer: 1 = B, compact (chosen 25 Dec); 0 = A, the band mix a large knob
    // 0.25.0 (Thomas: "put the hertz ... near where it says band ... save some of that vertical space"): one line where the
    // strip is wide enough for the name, the range, Mute, Solo and the menu; two in a narrow one (four bands and more).
    bool wideHeader() const noexcept { return getWidth() >= 305; }
    int headerHeight() const noexcept { return wideHeader() ? 38 : 58; }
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
    juce::TextButton removeButton, menuButton { "..." };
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
