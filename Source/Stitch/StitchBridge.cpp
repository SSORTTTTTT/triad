// Compiled with SoundStitch/Source on the include path (CMakeLists.txt): Sound Stitch's own widgets and drawing, unchanged.
#include "Ui.h"
#include "NightIcons.h"
#include "StitchBridge.h"

namespace stitch
{
using namespace ss::ui;

void init()
{
    static const bool done = []
    {
        nightMode() = true;
        if (lookId() != 4) setLook (4);   // Studio: the black look
        return true;
    }();
    juce::ignoreUnused (done);
}

juce::Colour page()     { init(); return ss::ui::page(); }
juce::Colour paper()    { init(); return ss::ui::paper(); }
juce::Colour gridInk()  { init(); return ss::ui::gridInk(); }
juce::Colour accent()   { init(); return ss::ui::accent(); }
juce::Colour display()  { init(); return ss::ui::display(); }
juce::Colour menuBack() { init(); return ss::ui::menuBack(); }
juce::Colour menuLit (juce::Colour c) { return ss::ui::menuLit (c); }

juce::Font light (float h) { init(); return ss::ui::light (h); }
juce::Font body (float h, bool medium) { init(); return ss::ui::body (h, medium); }

std::unique_ptr<juce::Slider> makeKnob (const juce::String& name, std::function<juce::String (double)> format)
{
    init();
    return std::make_unique<ArcKnob> (name, std::move (format));
}
void styleKnob (juce::Slider& s, const KnobStyle& st)
{
    if (auto* k = dynamic_cast<ArcKnob*> (&s))
    {
        k->colour = st.colour; k->ring = st.ring; k->large = st.large; k->compact = st.compact; k->beside = st.beside;
        k->leading = st.leading; k->defaultValue = st.defaultValue;
        k->repaint();
    }
}
void setKnobCaret (juce::Slider& s, std::function<void()> f) { if (auto* k = dynamic_cast<ArcKnob*> (&s)) k->onCaret = std::move (f); }
void setKnobLit (juce::Slider& s, bool on) { if (auto* k = dynamic_cast<ArcKnob*> (&s)) k->hover.to (on ? 1.0f : 0.0f); }
void setKnobHoverForTests (juce::Slider& s, float v) { if (auto* k = dynamic_cast<ArcKnob*> (&s)) { k->hover.jump (v); k->repaint(); } }

void setSoundColoursForTests (juce::Colour a, juce::Colour b, juce::Colour c) { init(); soundColours().a = a; soundColours().b = b; soundColours().c = c; }

std::unique_ptr<juce::Slider> makeFader (const juce::String& name, std::function<juce::String (double)> format)
{
    init();
    return std::make_unique<Fader> (name, std::move (format));
}
void styleFader (juce::Slider& s, const FaderStyle& st)
{
    if (auto* f = dynamic_cast<Fader*> (&s))
    {
        f->colour = st.colour; f->showText = st.showText; f->capScale = st.capScale; f->textSize = st.textSize;
        f->defaultValue = st.defaultValue;
        f->repaint();
    }
}
void setFaderHoverForTests (juce::Slider& s, float v) { if (auto* f = dynamic_cast<Fader*> (&s)) { f->hover.jump (v); f->repaint(); } }

void drawKnob (juce::Graphics& g, juce::Point<float> c, float r, float v, juce::Colour col, float hover)
{
    init();
    nightui::drawKnob (g, c, r, v, col, hover, juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f);
}
void drawFaderCap (juce::Graphics& g, juce::Point<float> c, float scale, float grow) { init(); ss::ui::drawFaderCap (g, c, {}, scale, grow); }
void drawFaderLine (juce::Graphics& g, juce::Rectangle<float> t, float v, juce::Colour c, float hover, float scale)
{
    init();
    ss::ui::drawFaderLine (g, t, v, c, c, false, hover, scale);
}
void drawGlow (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col, float a) { init(); ss::ui::drawGlow (g, c, r, col, a); }
void drawIcon (juce::Graphics& g, juce::Rectangle<float> r, Icon i, juce::Colour c)
{
    init();
    static const int map[] { FlatButton::gear, FlatButton::floppy, FlatButton::undo, FlatButton::redo, FlatButton::load, FlatButton::minus, FlatButton::plus };
    drawBasicIcon (g, r, map[(int) i], c);
}

std::unique_ptr<juce::Component> makePresetBar (std::function<void (int)> onStep, std::function<void()> onName)
{
    init();
    auto bar = std::make_unique<NightPresetBar>();
    bar->onStep = std::move (onStep);
    bar->onName = std::move (onName);
    return bar;
}
void setPresetBar (juce::Component& c, const juce::String& name, int count, int index)
{
    if (auto* b = dynamic_cast<NightPresetBar*> (&c))
    {
        if (b->name != name || b->count != count || b->index != index) { b->name = name; b->count = count; b->index = index; b->repaint(); }
    }
}

std::unique_ptr<juce::LookAndFeel_V4> makeMenuLook()
{
    init();
    auto l = std::make_unique<StitchLook>();
    l->applyLook();
    return l;
}
void setMenuColour (juce::Colour c) { menuColour() = c; }
}
