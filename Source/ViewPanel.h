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
        stitch::setSurface (*this, juce::Colour (0xff000000));
        for (auto* f : { grid.get(), sound.get() }) stitch::setSurface (*f, juce::Colour (0xff000000));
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
        g.setColour (juce::Colour (0xff000000)); g.fillPath (round);
        g.setColour (triad::stitch::quiet (0.95f)); g.setFont (stitch::light (18.0f));
        g.drawText (colours ? "Colors and clarity" : "Clarity", b.getX() + 20, b.getY() + 12, 260, 26, juce::Justification::centredLeft, false);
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
    void mouseMove (const juce::MouseEvent& e) override { const int h = hit (e.getPosition()); if (h != hover) { hover = h; repaint(); stitch::setHint (*this, h < 0 ? "" : h < 100 ? "Color of Time" : "Color of Volume"); } setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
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

