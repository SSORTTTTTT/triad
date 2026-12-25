#include "StitchWidgets.h"

namespace triad::stitch
{
void applyPalette()
{
    auto& p = triad::ui::currentPalette;
    const auto pg = page(), box = display();
    p.background = pg;               p.panel = pg;                   p.header = pg;
    p.controls = pg;                 p.controlsHover = pg.interpolatedWith (paper(), 0.035f);
    p.controlsOn = pg.interpolatedWith (paper(), 0.07f);
    p.iconFill = pg;                 p.iconOver = pg.interpolatedWith (paper(), 0.05f);
    p.grid = box;                    p.gridLines = gridInk();
    p.text = quiet (0.92f);          p.dimText = quiet (0.55f);       p.softText = quiet (0.62f);      p.faintText = quiet (0.40f);
    p.accent = accent();             p.led = accent();                p.ledOff = quiet (0.22f);        p.ledOffOver = quiet (0.35f);
    p.knobBody = box;                p.knobTrack = quiet (0.12f);
    p.sliderTrack = box;             p.sliderThumb = quiet (0.85f);   p.sliderThumbLine = quiet (0.45f);
    p.field = box;                   p.fieldOutline = quiet (0.10f);  p.scrollThumb = quiet (0.18f);
    p.marker = paper();              p.spectrum = quiet (0.9f);       p.meterBack = box;               p.separator = pg;
    p.paletteButton = pg;            p.tabOn = pg;                    p.tabOver = pg;                  p.pill = box;
    ++triad::ui::themeGeneration;
}

void WordsLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool down)
{
    const bool on = b.getToggleState();
    const auto lit = b.findColour (juce::TextButton::buttonOnColourId);
    auto colour = on ? lit : over || down ? quiet (0.95f) : quiet (0.55f);
    if (! b.isEnabled()) colour = quiet (0.25f);
    g.setColour (colour);
    g.setFont (body (fontSize, on));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false);
}
WordsLook& words() { static WordsLook l; return l; }
WordsLook& smallWords() { static WordsLook l; l.fontSize = 11.5f; return l; }

void KnobLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider& s)
{
    if (s.getProperties()["stitchOwnerPaints"]) return;   // its owner draws it (the light round it is wider than the knob)
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float hover = s.isMouseOverOrDragging() && s.isEnabled() ? 1.0f : 0.0f;
    const float radius = (juce::jmin (r.getWidth(), r.getHeight()) * 0.5f - 3.0f) * (1.0f + knobGrow * hover);
    drawKnob (g, r.getCentre(), radius, pos, s.findColour (juce::Slider::rotarySliderFillColourId), hover);
}
KnobLook& knobLook() { static KnobLook l; return l; }

void IconButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat();
    const float s = juce::jmin (r.getWidth(), r.getHeight()) * (over || down ? 0.78f : 0.7f);
    drawIcon (g, r.withSizeKeepingCentre (s, s), icon, isEnabled() ? (over || down ? quiet (1.0f) : quiet (0.6f)) : quiet (0.22f));
}

void PlusButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const float arm = over || down ? 6.5f : 5.5f;
    g.setColour (quiet (over || down ? 0.95f : 0.42f));
    g.fillRoundedRectangle (juce::Rectangle<float> (arm * 2.0f, 1.4f).withCentre (c), 0.7f);
    g.fillRoundedRectangle (juce::Rectangle<float> (1.4f, arm * 2.0f).withCentre (c), 0.7f);
}
void drawGrip (juce::Graphics& g, juce::Point<float> c, juce::Colour colour)
{
    g.setColour (colour);
    for (int q = 0; q < 6; ++q) g.fillEllipse (c.x - 3.9f + (float) (q % 2) * 6.0f, c.y - 5.9f + (float) (q / 2) * 5.0f, 1.8f, 1.8f);
}
}
