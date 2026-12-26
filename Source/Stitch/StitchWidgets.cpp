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

StepWord::StepWord (int d, const juce::String& hint, float s) : juce::Button (d < 0 ? "Prev" : "Next"), dir (d), size (s)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setHint (*this, hint);
}
void StepWord::paintButton (juce::Graphics& g, bool, bool)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    if (! isEnabled()) { g.setColour (quiet (0.25f)); g.setFont (body (size, true)); g.drawText (getName(), getLocalBounds(), juce::Justification::centred, false); return; }
    const double t = now();
    drawStepWord (g, c, getName(), size, dir, hover, came < 0.0 ? 0.0 : t - came, pressed < 0.0 ? -1.0 : t - pressed);
}
void StepWord::mouseEnter (const juce::MouseEvent& e) { juce::Button::mouseEnter (e); over = true; came = now(); startTimerHz (60); }
void StepWord::mouseExit (const juce::MouseEvent& e) { juce::Button::mouseExit (e); over = false; startTimerHz (60); }
void StepWord::clicked() { pressed = now(); startTimerHz (60); }
void StepWord::timerCallback()
{
    const float to = over && isEnabled() ? 1.0f : 0.0f;
    hover += (to - hover) * 0.17f; if (std::abs (to - hover) < 0.01f) hover = to;
    repaint();
    if (! over && hover <= 0.0f && (pressed < 0.0 || now() - pressed > 1.8)) stopTimer();
}
bool typedNumber (const juce::String& text, double& number)
{
    const auto t = text.trim().toLowerCase().replaceCharacter (',', '.');
    const auto digits = t.retainCharacters ("0123456789.-");
    if (! digits.containsAnyOf ("0123456789")) return false;
    number = digits.getDoubleValue() * (t.contains ("k") ? 1000.0 : 1.0);
    return true;
}
void ValueSlider::startTyping()
{
    auto* parent = getParentComponent();
    if (parent == nullptr || ! isEnabled()) return;
    const auto area = typeArea ? typeArea() : getBounds().withSizeKeepingCentre (juce::jmax (52, getWidth()), 22);
    const double v = getValue();
    const auto colour = findColour (isRotary() ? juce::Slider::rotarySliderFillColourId : juce::Slider::trackColourId);
    box.open (*parent, area, juce::String (v, std::abs (v - std::round (v)) < 0.05 ? 0 : 1), colour, typeSide, [this] (const juce::String& text)
    {
        double value = 0.0;
        if (typedNumber (text, value)) { const ScopedDragNotification asOne (*this); setValue (value, juce::sendNotificationSync); }   // (one step to undo, as a drag is)
    });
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
