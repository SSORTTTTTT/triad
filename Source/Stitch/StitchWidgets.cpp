#include "StitchWidgets.h"
#include "../TriadSigns.h"
#include "../InkMenu.h"
#include <map>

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
    triad::ui::nextGeneration();
}

int sideOf (const juce::Component& c, float x)
{
    const auto* top = c.getTopLevelComponent(); return top == nullptr || top->getLocalPoint (&c, juce::Point<float> (x, 0.0f)).x < (float) top->getWidth() * 0.5f ? -1 : 1;
}
namespace
{
// Every word one can click behaves like Prev and Next (Sound Stitch V15): each button in this look gets its light the first time it is drawn.
struct ButtonLight final : juce::MouseListener, juce::ComponentListener
{
    explicit ButtonLight (juce::Component& b) : button (b), light (b, 1) { b.addMouseListener (this, false); b.addComponentListener (this); if (b.isMouseOver()) light.over (0); }
    void mouseEnter (const juce::MouseEvent&) override { if (button.isEnabled()) light.over (0); }
    void mouseExit (const juce::MouseEvent&) override { light.over (-1); }
    void mouseDown (const juce::MouseEvent& e) override { if (button.isEnabled() && ! e.mods.isPopupMenu()) light.press (0); }
    void componentBeingDeleted (juce::Component&) override { button.removeMouseListener (this); all().erase (&button); }   // (the last line: it is gone after it)
    static std::map<juce::Component*, std::unique_ptr<ButtonLight>>& all() { static std::map<juce::Component*, std::unique_ptr<ButtonLight>> m; return m; }
    static LitWords& of (juce::Component& b) { auto& p = all()[&b]; if (p == nullptr) p = std::make_unique<ButtonLight> (b); return p->light; }
    juce::Component& button; LitWords light;
};
}
LitWords& lightOf (juce::Component& c) { return ButtonLight::of (c); }
void drawLitName (juce::Graphics& g, LitWords& light, juce::Rectangle<float> r, const juce::String& name, juce::Font font, juce::Colour rest, juce::Colour click)
{
    auto word = name; const auto wide = [&] { return juce::GlyphArrangement::getStringWidth (font, word); };
    if (const float w = wide(); w > r.getWidth()) font.setHorizontalScale (juce::jmax (0.85f, r.getWidth() / w));
    for (int n = name.length() - 1; n > 0 && wide() > r.getWidth() + 0.5f; --n) word = name.substring (0, n).trimEnd() + juce::String::fromUTF8 ("\xe2\x80\xa6");
    light.draw (g, 0, r, word, font, juce::Justification::centredLeft, rest, click, 1);
}
// ---- Names side by side ----
juce::Font NameWord::font() const { const float e = grown * grown * (3.0f - 2.0f * grown); return stitch::light (size * (1.0f + (GrowList::ratio - 1.0f) * e)); }
juce::String NameWord::word() const { const auto t = getButtonText(); return t.substring (0, 1) + t.substring (1).toLowerCase(); }
int NameWord::width() const { return juce::roundToInt (wordAt() + juce::GlyphArrangement::getStringWidth (font(), word())) + 6; }
void NameWord::mouseEnter (const juce::MouseEvent& e) { juce::TextButton::mouseEnter (e); if (! sign) return; if (moved < 0.0) moved = 0.0; begin(); }
void NameWord::timerCallback()
{
    const double t = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.05, (t - last) * 0.001); last = t; const auto towards = [dt] (float& v, float to, double seconds) { const float step = (float) (dt / seconds); v = v < to ? juce::jmin (to, v + step) : juce::jmax (to, v - step); return ! juce::exactlyEqual (v, to); };
    if (const float to = getToggleState() ? 1.0f : 0.0f; ! juce::exactlyEqual (grown, to)) { towards (grown, to, 0.22); if (onGrow) onGrow(); }
    bool busy = ! juce::exactlyEqual (grown, getToggleState() ? 1.0f : 0.0f);
    if (sign) { busy = towards (lit, isOver() ? 1.0f : 0.0f, 0.12) || busy; const bool stays = getToggleState() && isShowing() && ! off; if (moved < 0.0 && stays) moved = 0.0;   // (0.28.0, 733 and 734: the icon of the page one is in always moves)
        if (moved >= 0.0) { const double next = moved + dt; moved = ! isOver() && ! stays && std::floor (next / signPeriod) > std::floor (moved / signPeriod) ? -1.0 : next; } busy = busy || moved >= 0.0; }
    if (! busy) stopTimer(); repaint();
}
void NameWord::paintButton (juce::Graphics& g, bool, bool)
{
    const auto ink = off ? quiet (0.40f + 0.10f * grown) : colour;
    auto r = getLocalBounds().toFloat(); if (sign) { sign (g, r.removeFromLeft (signSize.x).withSizeKeepingCentre (signSize.x, signSize.y), moved, off ? colour.withMultipliedSaturation (0.0f) : colour, off ? 0.0f : lit, off ? 0.34f + 0.12f * lit : 0.62f + 0.38f * juce::jmax (grown, lit)); r = getLocalBounds().toFloat().withTrimmedLeft (wordAt()); }
    ButtonLight::of (*this).draw (g, 0, r, word(), font(), juce::Justification::centredLeft, quiet (off ? 0.32f : 0.55f).interpolatedWith (ink, grown), ink, 1);
}
void WordsLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool on = b.getToggleState();
    const auto lit = b.findColour (juce::TextButton::buttonOnColourId);
    if (triad::signs::paintSign (g, b, lit.getSaturation() > 0.2f ? lit.withAlpha (1.0f) : accent())) return;
    if (! b.isEnabled()) { g.setColour (quiet (0.25f)); g.setFont (thin ? light (fontSize) : body (fontSize, on)); g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false); return; }
    ButtonLight::of (b).draw (g, 0, b.getLocalBounds().toFloat(), b.getButtonText(), thin ? light (fontSize) : body (fontSize, on), b.getProperties().getWithDefault ("triadAlign", {}).toString() == "left" ? juce::Justification::centredLeft : juce::Justification::centred, on ? lit : quiet (thin ? 0.72f : 0.55f), on ? lit : accent(), sideOf (b, (float) b.getWidth() * 0.5f));
}
WordsLook& words() { static WordsLook l; return l; }
WordsLook& smallWords() { static WordsLook l; l.fontSize = 11.5f; return l; }
WordsLook& largeWords() { static WordsLook l; l.fontSize = 17.0f; l.thin = true; return l; }
void PillLook::pill (juce::Graphics& g, juce::Rectangle<float> r, bool over, juce::Colour on)
{
    g.setColour (on.isTransparent() ? paper().withAlpha (over ? 0.15f : 0.065f) : on.withMultipliedAlpha (over ? 1.0f : 0.90f)); g.fillRoundedRectangle (r, r.getHeight() * 0.32f);
}
void PillLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool) { pill (g, b.getLocalBounds().toFloat(), over, b.getToggleState() ? b.findColour (juce::TextButton::buttonOnColourId) : juce::Colour()); }
void PillLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool)
{
    const auto r = b.getLocalBounds().toFloat(); const auto ink = b.getToggleState() ? b.findColour (juce::TextButton::textColourOnId) : quiet (over ? 1.0f : 0.78f); g.setColour (ink);
    if (b.getButtonText() == "...") { for (int i = -1; i < 2; ++i) g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (r.getCentre().translated (7.5f * (float) i, 0.0f))); return; }
    g.setFont (body (14.5f, true)); g.drawText (b.getButtonText(), r, juce::Justification::centred, false);
}
PillLook& pills() { static PillLook l; return l; }
LineLook& lineLook() { static LineLook l; return l; }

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
double Motor::seconds (double way) { const double least = fastest * (start + brake) * 0.5; return start + brake + juce::jmax (0.0, way - least) / fastest; }
double Motor::at() const { return begun < 0.0 ? b : place (a, b, clock() - begun); }
double Motor::place (double a, double b, double t)
{
    if (t <= 0.0) return a; const double way = std::abs (b - a), whole = seconds (way), over = juce::jmin (0.012, way * 0.05); if (way <= 0.0 || t >= whole + settle) return b;
    const double sign = b > a ? 1.0 : -1.0; const auto ease = [] (double x) { x = juce::jlimit (0.0, 1.0, x); return x * x * (3.0 - 2.0 * x); };
    if (t >= whole) return juce::jlimit (0.0, 1.0, b + sign * over * (1.0 - ease ((t - whole) / settle)));
    // Faster and faster, at full speed, slower and slower: the area under its speed is the way.
    const double far_ = way + over, cruise = whole - start - brake, speed = far_ / (0.5 * start + cruise + 0.5 * brake), left = whole - t;
    const double gone = t < start ? speed * t * t / (2.0 * start) : left > brake ? speed * (0.5 * start + t - start) : far_ - speed * left * left / (2.0 * brake);
    return juce::jlimit (0.0, 1.0, a + sign * gone);
}
double drawnAt (juce::Slider& s) { if (const auto* v = s.getProperties().getVarPointer ("motorAt")) return (double) *v; return s.valueToProportionOfLength (s.getValue()); }
void drawAt (juce::Slider& s, double place) { if (place < 0.0) { if (! s.getProperties().contains ("motorAt")) return; s.getProperties().remove ("motorAt"); } else s.getProperties().set ("motorAt", place); s.repaint(); }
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

// ---- names that grow -------------------------------------------------------------------------------------------------------------
GrowList::GrowList() : lights (std::make_unique<LitWords> (*this, 1)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); setRepaintsOnMouseActivity (false); }
void GrowList::setItems (std::vector<Item> i) { items = std::move (i); grown.assign (items.size(), 0.0f); if (juce::isPositiveAndBelow (chosen, (int) items.size())) grown[(size_t) chosen] = 1.0f; else chosen = -1; repaint(); }
void GrowList::choose (int i, bool glide)
{
    if (i == chosen && glide) return;
    chosen = juce::isPositiveAndBelow (i, (int) items.size()) ? i : -1; last = juce::Time::getMillisecondCounterHiRes();
    if (glide && isShowing()) startTimerHz (60); else finishForTests();
}
juce::Rectangle<float> GrowList::row (int i) const
{
    const float h = size * 1.72f, more = size * (ratio - 1.0f) * 1.7f, gap = size * 0.9f; float y = 0.0f;
    for (int k = 0; k < (int) items.size(); ++k) { if (items[(size_t) k].space) y += gap; const float mine = h + more * grown[(size_t) k]; if (k == i) return { 0.0f, y, (float) getWidth(), mine }; y += mine; }
    return {};
}
float GrowList::height() const { float y = 0.0f; for (const auto& i : items) y += size * 1.72f + (i.space ? size * 0.9f : 0.0f); return y + size * (ratio - 1.0f) * 1.7f; }
int GrowList::at (juce::Point<float> p) const { for (int i = 0; i < (int) items.size(); ++i) if (row (i).contains (p)) return i; return -1; }
void GrowList::paint (juce::Graphics& g)
{
    const auto lit = (colour ? colour() : accent()).brighter (0.15f);
    for (int i = 0; i < (int) items.size(); ++i)
    {
        const auto r = row (i); const float up = grown[(size_t) i], z = size * (1.0f + (ratio - 1.0f) * up); const auto& it = items[(size_t) i]; float x = r.getX() + inset; const float from = x;
        if (! it.heart.isTransparent()) { const float s = z * 0.36f; triad::ui::drawHeart (g, juce::Rectangle<float> (s * 2.2f, s * 2.0f).withCentre ({ x + s * 1.1f, r.getCentreY() }), true, false, quiet (0.5f)); x += s * 2.2f + z * 0.42f; }
        const auto f = light (z); const float w = juce::GlyphArrangement::getStringWidth (f, it.name);
        lights->draw (g, i, { x, r.getY(), w + 6.0f, r.getHeight() }, it.name, f, juce::Justification::centredLeft, quiet (0.62f).interpolatedWith (lit, up), lit, 1);   // (to the right: they all begin on one line)
        // 0.29.0 (Thomas's drawing): the four corners round the one that is chosen, as everywhere; they come while it grows.
        if (up > 0.02f && framesOn().load (std::memory_order_relaxed)) { const float high = juce::jmin (r.getHeight() - 1.0f, z * 1.5f); triad::ink::drawFrame (g, juce::Rectangle<float> (from - inset + 1.5f, r.getCentreY() - high * 0.5f, x + w - from + 2.0f * inset - 3.0f, high), lit.withMultipliedAlpha (up), 4.0f + z * 0.16f, 2.0f); }
        const float shown = juce::jmax (up, lights->strength (i));
        if (it.count.isNotEmpty() && shown > 0.01f && x + w + 12.0f + inset * up + juce::GlyphArrangement::getStringWidth (body (12.0f), it.count) < r.getRight()) { g.setColour (quiet (0.42f).withMultipliedAlpha (shown)); g.setFont (body (12.0f)); g.drawText (it.count, r.withTrimmedRight (2.0f), juce::Justification::centredRight, false); }
    }
}
void GrowList::mouseMove (const juce::MouseEvent& e)
{
    const int i = at (e.position); if (i == over) return;
    over = i; lights->over (i); setHint (*this, i >= 0 && hint ? hint (i) : juce::String()); if (onOver) onOver (i);
}
void GrowList::mouseExit (const juce::MouseEvent&) { over = -1; lights->over (-1); if (onOver) onOver (-1); }
void GrowList::mouseDown (const juce::MouseEvent& e) { const int i = at (e.position); if (i < 0) return; lights->press (i); if (onPick) onPick (i); }
void GrowList::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.1, (now - last) * 0.001); last = now; bool moving = false;
    for (size_t i = 0; i < grown.size(); ++i) { const float to = (int) i == chosen ? 1.0f : 0.0f, d = to - grown[i]; if (std::abs (d) > 0.004f) { grown[i] += d * (float) (1.0 - std::exp (-dt * 13.0)); moving = true; } else grown[i] = to; }
    repaint(); if (! moving) stopTimer();
}
}
