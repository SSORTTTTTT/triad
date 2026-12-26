#pragma once
#include "Settings.h"
#include "ShapePanel.h"
#include "Stitch/StitchWidgets.h"
#include "Theme.h"

// Gear > Colours and clarity (0.25.0, Thomas): how sharp the grid's lines are and how bright the sound behind them is, and in
// Triad Time the colours of its two lines. Everything shows on the grid as it is moved, in every open window; a click beside
// the panel closes it. Kept in Triad's settings, for Triad and Triad Time alike.
class ViewPanel final : public juce::Component
{
public:
    explicit ViewPanel (bool timeColours) : colours (timeColours),
        grid (stitch::makeFader ("Grid lines", words)), sound (stitch::makeFader ("Sound behind the grid", words))
    {
        for (auto* f : { grid.get(), sound.get() })
        {
            stitch::FaderStyle style; style.colour = triad::stitch::accent(); style.capScale = 0.8f; style.textSize = 12.0f; style.defaultValue = 50.0;
            f->setRange (0.0, 100.0, 1.0);
            stitch::styleFader (*f, style);
            addAndMakeVisible (*f);
        }
        stitch::setSurface (*this, juce::Colour (0xff141414));
        for (auto* f : { grid.get(), sound.get() }) stitch::setSurface (*f, juce::Colour (0xff141414));
        stitch::setHint (*grid, "How sharp the lines are"); stitch::setHint (*sound, "How bright the sound is");
        grid->onValueChange = [this] { settings->setGridStrength ((float) grid->getValue() * 0.01f); follow(); };
        sound->onValueChange = [this] { settings->setSoundStrength ((float) sound->getValue() * 0.01f); follow(); };
        setVisible (false);
    }
    // The settings as they are now, to every grid of this plug-in. True: something changed.
    static bool apply (const TriadSettings& s)
    {
        const float g = ShapeEditor::strengthFor (s.getGridStrength()), b = ShapeEditor::strengthFor (s.getSoundStrength());
        if (juce::approximatelyEqual (g, ShapeEditor::gridStrength) && juce::approximatelyEqual (b, ShapeEditor::soundStrength)) return false;
        ShapeEditor::gridStrength = g; ShapeEditor::soundStrength = b;
        return true;
    }
    std::function<void()> onChange;   // redraw the grid
    void open()
    {
        grid->setValue (settings->getGridStrength() * 100.0, juce::dontSendNotification);
        sound->setValue (settings->getSoundStrength() * 100.0, juce::dontSendNotification);
        setVisible (true);
        toFront (true);
    }
    juce::Slider& getGrid() { return *grid; }
    juce::Slider& getSound() { return *sound; }
    juce::Rectangle<int> box() const { return juce::Rectangle<int> (330, colours ? 268 : 160).withRightX (getWidth() - 16).withY (52); }
    juce::Rectangle<int> swatch (int line, int i) const { const auto b = box(); return { b.getX() + 20 + i * 29, b.getY() + 176 + line * 44, 22, 22 }; }
    static const std::vector<juce::Colour>& choices()
    {
        static const std::vector<juce::Colour> list { juce::Colour (0xff8a63f2), juce::Colour (0xffb466e0), juce::Colour (0xfff06fae), juce::Colour (0xfff2705f), juce::Colour (0xfff5a14b),
                                                      juce::Colour (0xffe9d25a), juce::Colour (0xff9bd85c), juce::Colour (0xff57d3b0), juce::Colour (0xff57b8f0), juce::Colour (0xffe8e6ee) };
        return list;
    }
    void resized() override
    {
        auto b = box().reduced (20, 0);
        b.removeFromTop (48);
        grid->setBounds (b.removeFromTop (46));
        sound->setBounds (b.removeFromTop (46));
    }
    void paint (juce::Graphics& g) override
    {
        const auto b = box();
        juce::Path round; round.addRoundedRectangle (b.toFloat(), 14.0f);
        juce::DropShadow (juce::Colours::black.withAlpha (0.6f), 22, { 0, 8 }).drawForPath (g, round);
        g.setColour (juce::Colour (0xff141414)); g.fillPath (round);
        g.setColour (triad::stitch::quiet (0.95f)); g.setFont (stitch::light (18.0f));
        g.drawText (colours ? "Colours and clarity" : "Clarity", b.getX() + 20, b.getY() + 12, 260, 26, juce::Justification::centredLeft, false);
        if (! colours) return;
        for (int line = 0; line < 2; ++line)
        {
            const auto now = line == 0 ? triad::ui::currentPalette.timeLine : triad::ui::currentPalette.volumeLine;
            g.setColour (triad::stitch::quiet (0.55f)); g.setFont (stitch::body (12.0f));
            g.drawText (line == 0 ? "Time" : "Volume", swatch (line, 0).getX(), swatch (line, 0).getY() - 18, 120, 14, juce::Justification::centredLeft, false);
            for (int i = 0; i < (int) choices().size(); ++i)
            {
                const auto dot = swatch (line, i).toFloat().getCentre();
                const bool on = choices()[(size_t) i] == now, over = hover == line * 100 + i;
                if (on || over) stitch::drawGlow (g, dot, 14.0f, choices()[(size_t) i], on ? 0.75f : 0.4f);
                g.setColour (choices()[(size_t) i]);
                g.fillEllipse (juce::Rectangle<float> (on ? 17.0f : 13.0f, on ? 17.0f : 13.0f).withCentre (dot));
            }
        }
    }
    void mouseMove (const juce::MouseEvent& e) override { const int h = hit (e.getPosition()); if (h != hover) { hover = h; repaint(); stitch::setHint (*this, h < 0 ? "" : h < 100 ? "Colour of Time" : "Colour of Volume"); } setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! box().contains (e.getPosition())) { setVisible (false); return; }
        if (const int h = hit (e.getPosition()); h >= 0) choose (h / 100, h % 100);
    }
    void choose (int line, int i)
    {
        auto theme = triad::ui::currentTheme();
        theme.name = "Custom";
        theme[line == 0 ? triad::ui::Theme::timeLine : triad::ui::Theme::volumeLine] = choices()[(size_t) i];
        triad::ui::applyTheme (theme, true);
        repaint();
    }
private:
    static juce::String words (double v) { return v < 0.5 ? juce::String ("Faintest") : juce::String (juce::roundToInt (v)) + "%"; }
    int hit (juce::Point<int> p) const
    {
        if (colours) for (int line = 0; line < 2; ++line) for (int i = 0; i < (int) choices().size(); ++i) if (swatch (line, i).expanded (3).contains (p)) return line * 100 + i;
        return -1;
    }
    void follow() { apply (*settings); if (onChange) onChange(); }
    const bool colours;
    int hover = -1;
    juce::SharedResourcePointer<TriadSettings> settings;
    std::unique_ptr<juce::Slider> grid, sound;
};

// Gear > what a new one opens with (0.25.0, Thomas: "choose in the settings what it loads up as ... what bar and grid"): the
// length and the grid of a new Triad Time, and of the LFOs of a new Triad (one copy for both).
class StartMenu
{
public:
    StartMenu (int firstId, juce::String title, juce::String lengthName, std::function<bool (int)> allowed, std::function<juce::Colour()> colour)
        : base (firstId), heading (std::move (title)), word (std::move (lengthName)) { host.allowed = std::move (allowed); host.colour = std::move (colour); }
    void add (juce::PopupMenu& menu, TriadSettings::TimeStart start)
    {
        menu.addSectionHeader (heading);
        juce::PopupMenu lengths, grids;
        picked = std::make_shared<int> (-1);
        host.length = start.length;
        lengths.addCustomItem (base, ShapePanel::makeLengthChooser (host, picked), nullptr, word);
        triad::ui::addSubMenu (menu, word, std::move (lengths), triad::mod::lengths()[(size_t) juce::jlimit (0, (int) triad::mod::lengths().size() - 1, start.length)].label);
        for (int t = 0; t < 2; ++t)
        {
            if (t == 1) grids.addSeparator();
            for (int d : { 4, 8, 16, 32, 64 }) grids.addItem (base + 100 + d + t * 100, "1/" + juce::String (d) + (t == 1 ? " triplet" : ""), true, start.grid == d && start.triplet == (t == 1));
        }
        triad::ui::addSubMenu (menu, "Grid", std::move (grids), "1/" + juce::String (start.grid) + (start.triplet ? " triplet" : ""));
        menu.addItem (base + 1, "The length and grid on screen now");
    }
    // Was it one of these? Then `start` is what was chosen (lengthNow and the grid: what is on the screen).
    bool chosen (int id, TriadSettings::TimeStart& start, int lengthNow, const ShapeEditor& grid) const
    {
        if (id < base || id >= base + 300) return false;
        if (id == base) { if (picked != nullptr && *picked >= 0) start.length = *picked; }
        else if (id == base + 1) { start.length = lengthNow; start.grid = grid.gridDivision; start.triplet = grid.triplet; }
        else { const int d = id - base - 100; start.triplet = d > 100; start.grid = d % 100; }
        return true;
    }
private:
    // Only for the length chooser: which one is ticked, and which there are.
    struct Host final : ShapeHost
    {
        int length = 12;
        std::function<bool (int)> allowed;
        std::function<juce::Colour()> colour;
        triad::mod::Shape getShape() const override { return triad::mod::flat(); }
        void setShape (const triad::mod::Shape&, bool) override {}
        void beginEdit() override {}
        bool canUndo() const override { return false; }
        bool canRedo() const override { return false; }
        bool undo() override { return false; }
        bool redo() override { return false; }
        int getLength() const override { return length; }
        void setLength (int l) override { length = l; }
        bool allowsLength (int i) const override { return allowed (i); }
        float getPhase() const override { return -1.0f; }
        juce::Colour getColour() const override { return colour(); }
    } host;
    int base;
    juce::String heading, word;
    std::shared_ptr<int> picked;
};
