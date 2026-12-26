// Compiled with SoundStitch/Source on the include path (CMakeLists.txt): Sound Stitch's own widgets and drawing, unchanged.
#include "Ui.h"
#include "Hints.h"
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
void setPresetBar (juce::Component& c, const juce::String& name, int index)
{
    if (auto* b = dynamic_cast<NightPresetBar*> (&c)) { b->count = 5; b->show (name, index % 5); }   // (five dots, round and round, as in Sound Stitch)
}

std::unique_ptr<juce::Button> makeUndo (bool redo)
{
    init();
    auto b = std::make_unique<NightButton> (redo ? "Redo" : "Undo", redo ? nightui::redo : nightui::undo);
    b->showWord = false;
    b->setMouseCursor (juce::MouseCursor::PointingHandCursor);
    return b;
}
void drawSign (juce::Graphics& g, juce::Rectangle<float> r, bool redo, bool lit, float alpha)
{
    init();
    nightui::drawSign (g, r.getCentre(), true, redo ? 1 : -1, juce::jmin (r.getWidth(), r.getHeight() * 1.2f) / 27.0f, lit ? 1.0f : 0.0f, 0.0, -1.0, alpha);
}
void drawStepWord (juce::Graphics& g, juce::Point<float> c, const juce::String& word, float size, int dir, float hover, double tHover, double tClick)
{
    init();
    nightui::drawStepWord (g, c, word, ss::ui::body (size, true), dir, hover, juce::jmax (0.0, tHover), tClick);
}

// ---- Hints ----
static const juce::Identifier surfaceId ("stitchSurface");
void setHint (juce::Component& c, const juce::String& word, const juce::String& keys)
{
    if (hintOf (c) != word || word.isEmpty()) { ss::ui::setHint (c, word, keys); if (auto* t = dynamic_cast<juce::SettableTooltipClient*> (&c)) t->setTooltip (word); }   // (the tooltip: for screen readers)
}
juce::String hintOf (juce::Component& c)
{
    if (const auto own = c.getProperties()["ssHint"].toString(); own.isNotEmpty()) return own;
    auto* t = dynamic_cast<juce::TooltipClient*> (&c); return t != nullptr ? inFewWords (t->getTooltip()) : juce::String();
}
void setSurface (juce::Component& c, juce::Colour colour)
{
    c.getProperties().set (surfaceId, (int) colour.getARGB());
    // A value typed into one of Sound Stitch's knobs or faders lies on the page's black: here on this one.
    struct Follow final : juce::ComponentListener
    {
        void componentChildrenChanged (juce::Component& c) override
        {
            for (auto* k : c.getChildren()) if (auto* t = dynamic_cast<juce::TextEditor*> (k)) t->setColour (juce::TextEditor::backgroundColourId, surfaceOf (&c));
        }
    };
    static Follow follow;
    if (dynamic_cast<ArcKnob*> (&c) != nullptr || dynamic_cast<Fader*> (&c) != nullptr) { c.removeComponentListener (&follow); c.addComponentListener (&follow); }
}
juce::Colour surfaceOf (const juce::Component* c)
{
    for (; c != nullptr; c = c->getParentComponent()) if (const auto* v = c->getProperties().getVarPointer (surfaceId)) return juce::Colour ((juce::uint32) (int) *v);
    return page();
}
namespace
{
// Sound Stitch's own hints do everything but the painting (they are there, unseen); painted here, they lie on the black of
// what the mouse is on instead of always the page's.
class HintLayer final : public Hints
{
public:
    explicit HintLayer (juce::Component& window)
    {
        setInterceptsMouseClicks (false, false); setAlwaysOnTop (true); words.setAlpha (0.0f);
        window.addAndMakeVisible (words); window.addAndMakeVisible (*this);
    }
    void resized() override { words.setBounds (getBounds()); }
    void moved() override { words.setBounds (getBounds()); }
    void look (juce::Component* under, double dt) override { forced = under; words.look (under, dt); }
    juce::String shown() const override { return words.shown(); }
    float strength() const override { return words.strength(); }
    void paint (juce::Graphics& g) override
    {
        if (words.strength() <= 0.0f) { fresh = true; return; }
        if (fresh || words.shown() != word) { fresh = false; word = words.shown(); behind = surfaceOf (forced != nullptr ? forced.getComponent() : juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse()); }
        auto& ground = nightColours()[NightColours::background]; const auto was = ground; ground = behind; words.paint (g); ground = was;
    }
private:
    ss::ui::Hints words; juce::Component::SafePointer<juce::Component> forced; juce::String word; juce::Colour behind; bool fresh = true;
};
}
std::unique_ptr<Hints> makeHints (juce::Component& window) { init(); return std::make_unique<HintLayer> (window); }

// ---- Typing ----
void typeLook (juce::TextEditor& t, juce::Colour colour, juce::Justification j, juce::Colour behind) { init(); ss::ui::typeLook (t, colour, j, behind.isTransparent() ? surfaceOf (&t) : behind); }
void TypeBox::open (juce::Component& parent, juce::Rectangle<int> area, const juce::String& now, juce::Colour colour, juce::Justification j, std::function<void (const juce::String&)> done)
{
    close();
    editor = std::make_unique<juce::TextEditor>(); onDone = std::move (done); typing = true;
    parent.addAndMakeVisible (*editor); editor->setBounds (area); editor->toFront (false);
    typeLook (*editor, colour, j, surfaceOf (&parent));
    editor->setText (now, false); editor->setSelectAllWhenFocused (true);
    editor->onReturnKey = [this] { finish (true); }; editor->onEscapeKey = [this] { finish (false); }; editor->onFocusLost = [this] { finish (true); };
    if (parent.isShowing()) editor->grabKeyboardFocus();
    editor->selectAll();
}
void TypeBox::close() { typing = false; if (editor != nullptr) editor->setVisible (false); }
void TypeBox::finish (bool use)
{
    // (the box itself goes the next time one opens: it is calling this)
    if (! typing) return;
    const auto text = editor->getText().trim(); auto done = std::move (onDone); close();
    if (use && text.isNotEmpty() && done) done (text);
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
