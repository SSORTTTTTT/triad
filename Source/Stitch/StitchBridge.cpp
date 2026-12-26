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

PageColours pageColours() { init(); return nightColours().c; }
void setPageColours (const PageColours& c) { sharedPageColours(); NightColours n; n.c = c; applyNight (n, false); }
PageColours standardPageColours() { return standardNight().c; }
PageColours sharedPageColours()
{
    init();
    static const auto first = nightColours().c;   // (read from Sound Stitch's settings before anything was changed here)
    return first;
}
juce::StringArray soundPresetNames() { init(); return colourPresetNames(); }
void soundPreset (const juce::String& name, std::array<juce::Colour, 3>& sounds, PageColours& p) { init(); const auto s = colourPreset (name); sounds = { s.a, s.b, s.c }; p = nightPreset (name).c; }
PageColours randomPageColours (juce::Random& r) { init(); return randomNight (r).c; }
void makeLegible (std::vector<juce::Colour>& sounds, PageColours& p, bool changeSounds, bool changePage)
{
    init(); NightColours n; n.c = p; SoundColours none; if (changePage) ss::ui::makeLegible (none, n, false, true); p = n.c;
    if (changeSounds) for (size_t i = 0; i < sounds.size(); i += 3) { SoundColours s { sounds[i], sounds[juce::jmin (i + 1, sounds.size() - 1)], sounds[juce::jmin (i + 2, sounds.size() - 1)] }; ss::ui::makeLegible (s, n, true, false); for (size_t k = 0; k < 3 && i + k < sounds.size(); ++k) sounds[i + k] = s[(int) k]; }
}
struct LitWords::Lights { WordLights all; Lights (juce::Component& c, int n) : all (c, n) {} };
LitWords::LitWords (juce::Component& c, int n) : lights (std::make_unique<Lights> (c, n)) { init(); lights->all.area = [this, &c] { return area ? area() : c.getLocalBounds(); }; }
LitWords::~LitWords() = default;
void LitWords::over (int i) { lights->all.over (i); }
void LitWords::press (int i) { lights->all.press (i); }
float LitWords::strength (int i) const { return lights->all[i].on; }
double LitWords::since (int i) const { const auto& l = lights->all[i]; return l.over ? sinceOver (l) : -1.0; }
void LitWords::drawSoftly (juce::Graphics& g, int i, juce::Rectangle<float> r, const juce::String& w, const juce::Font& f, juce::Colour rest, juce::Colour click, float share) const { const auto& l = lights->all[i]; drawLitWordAt (g, r, w, f, juce::Justification::centredLeft, rest, click, 1, share * l.on, sinceOver (l), 99.0); }
void LitWords::advanceForTests (double dt) { lights->all.advanceForTests (dt); }
void LitWords::draw (juce::Graphics& g, int i, juce::Rectangle<float> r, const juce::String& w, const juce::Font& f, juce::Justification j, juce::Colour rest, juce::Colour click, int side) const { drawLitWord (g, r, w, f, j, rest, click, side, lights->all[i]); }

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

std::unique_ptr<juce::Button> makeSignButton (SignButton which, const juce::String& hint)
{
    init();
    auto b = std::make_unique<FlatButton> (hint); b->icon = which == SignButton::gear ? FlatButton::gear : which == SignButton::save ? FlatButton::floppy : FlatButton::load; b->bare = true;
    b->setMouseCursor (juce::MouseCursor::PointingHandCursor); stitch::setHint (*b, hint, {}); return b;
}
void drawPen (juce::Graphics& g, juce::Point<float> c, juce::Colour colour, float a, double t)   // (as ExportBar::paint draws it)
{
    if (a <= 0.0f) return; constexpr float k = 0.74f; c = c.translated (6.0f * (1.0f - a), t < 0.0 ? 0.0f : -(float) (2.4 * std::sin (juce::MathConstants<double>::twoPi * t * 1.1) * std::exp (-t * 1.2))); const auto at = [&] (float x, float y) { return juce::Point<float> (c.x + x * k, c.y + y * k); };
    juce::Path q; q.startNewSubPath (at (-8, 8)); q.lineTo (at (-6, 2)); q.lineTo (at (4, -8)); q.lineTo (at (8, -4)); q.lineTo (at (-2, 6)); q.closeSubPath(); g.setColour (colour.withMultipliedAlpha (0.92f * a)); g.strokePath (q, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void drawFigure (juce::Graphics& g, juce::Rectangle<float> r, float thick) { init(); nightui::drawFigure (g, r, thick); }
// ---- Signs over what is selected ----
namespace { const char* const editNames[] { "Cut", "Copy", "Paste", "Duplicate", "Delete", "Fade in", "Fade out" }; constexpr int editSign[] { 0, 1, 2, 3, 4, 6, 7 }; constexpr float editSize = 11.8f, editPicture = 22.0f; }
EditSigns::EditSigns() : lights (std::make_unique<LitWords> (*this, count)) { init(); setPaintingIsUnclipped (true); lights->area = [this] { return rows.getSmallestIntegerContainer().expanded (12, 8).getIntersection (getLocalBounds()); }; setVisible (false); }
EditSigns::~EditSigns() { stopTimer(); }
juce::Rectangle<float> EditSigns::spot (int i) const { return cell[juce::jlimit (0, (int) count - 1, i)]; }
void EditSigns::show (juce::Rectangle<float> p, float x0, float x1, const std::vector<juce::Point<float>>& points)
{
    const auto font = body (editSize, true); float w[count], all = 0; for (int i = 0; i < count; ++i) { w[i] = juce::jmax (editSize * 1.9f, juce::GlyphArrangement::getStringWidth (font, editNames[i])); all += w[i]; }
    const float room = p.getWidth() - 20.0f, gap = juce::jlimit (5.0f, 17.0f, (room - all) / (float) (count - 1)), wide = all + gap * (float) (count - 1), high = editPicture + editSize * 1.45f + 12.0f;
    float x = juce::jlimit (p.getX() + 10.0f, juce::jmax (p.getX() + 10.0f, p.getRight() - 10.0f - wide), 0.5f * (x0 + x1) - 0.5f * wide);
    const auto yAt = [&] (int k) { return k == 0 ? p.getY() + 8.0f : k == 1 ? p.getBottom() - high - 6.0f : p.getCentreY() - 0.5f * high; }; const auto under = [&] (int k) { int n = 0; const auto r = juce::Rectangle<float> (x, yAt (k), wide, high).expanded (9.0f, 7.0f); for (auto q : points) n += r.contains (q); return n; };
    place = 0; for (int k : { 1, 2 }) if (under (k) < under (place)) place = k; const float y = yAt (place);
    // The numbers at another place, where they cover no point (else none).
    footY = -1.0f; for (float fy : { place == 1 ? p.getY() + 8.0f : p.getBottom() - 46.0f, place == 1 ? p.getCentreY() - 19.0f : p.getY() + 8.0f, p.getCentreY() - 19.0f }) { const auto r = juce::Rectangle<float> (x, fy, wide, 38.0f).expanded (6.0f, 6.0f); bool free = ! r.intersects (juce::Rectangle<float> (x, y, wide, high)); for (auto q : points) free = free && ! r.contains (q); if (free) { footY = fy; break; } }
    for (int i = 0; i < count; ++i) { cell[i] = { x - gap * 0.5f, y, w[i] + gap, high }; x += w[i] + gap; }
    rows = cell[0].getUnion (cell[count - 1]); plot = p; from = x0; to = x1; if (! shown) { shown = true; on = -1; setVisible (true); last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); } repaint();
}
bool EditSigns::covers (juce::Rectangle<float> r) const { return shown && (rows.expanded (10.0f, 2.0f).intersects (r) || (footY >= 0.0f && ! foot.empty() && plot.getHeight() >= 150.0f && juce::Rectangle<float> (rows.getX(), footY, rows.getWidth(), 38.0f).expanded (6.0f, 2.0f).intersects (r))); }
void EditSigns::hide() { if (! shown) return; shown = false; over (-1); pressed = -1; last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); }
void EditSigns::settle() { in = shown ? 1.0f : 0.0f; setVisible (shown); stopTimer(); repaint(); }
void EditSigns::timerCallback()
{
    const double n = juce::Time::getMillisecondCounterHiRes(); const float d = (float) juce::jlimit (0.0, 0.05, (n - last) * 0.001); last = n; in = juce::jlimit (0.0f, 1.0f, in + (shown ? d / 0.30f : -d / 0.16f)); if (in <= 0.0f && ! shown) setVisible (false); if ((shown && in >= 1.0f) || (! shown && in <= 0.0f)) stopTimer(); repaint();
}
void EditSigns::paint (juce::Graphics& g)
{
    const float a = in * in * (3.0f - 2.0f * in); if (a <= 0.0f) return; const auto dark = display(); const auto warm = menuLit (colour);
    // The picture steps back behind them, softly (no box).
    const auto back = [&] (juce::Rectangle<float> r, float much) { juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (plot.getSmallestIntegerContainer()); for (int side = 0; side < 14; ++side) { const float e = 2.6f * (float) (13 - side); g.setColour (dark.withAlpha (much * a * 0.17f)); g.fillRoundedRectangle (r.expanded (e, e * 0.7f), 8.0f + e); } };
    back (rows.expanded (2.0f, -4.0f), 1.0f);
    for (int i = 0; i < count; ++i)
    {
        const float t = juce::jlimit (0.0f, 1.0f, in * 1.45f - 0.07f * (float) i), late = shown ? t * t * (3.0f - 2.0f * t) : a; if (late <= 0.0f) continue; const bool ok = ! can || can (i); const auto c = cell[i]; const float o = ok ? lights->strength (i) : 0.0f;
        drawEditSign (g, editSign[i], { c.getCentreX(), c.getY() + 4.0f + editPicture * 0.5f + 4.0f * (1.0f - late) }, editPicture * (1.0f + 0.12f * o), paper().withAlpha (late * (ok ? 0.80f + 0.20f * o : 0.30f)), warm.withAlpha (late * (ok ? 0.92f : 0.36f)), ok && i == on ? juce::jlimit (0.0f, 1.0f, o * 1.1f) : 1.0f);
        const auto word = juce::Rectangle<float> (c.getWidth(), editSize * 1.5f).withCentre ({ c.getCentreX(), c.getBottom() - editSize * 0.9f }); if (ok) lights->draw (g, i, word, editNames[i], body (editSize, true), juce::Justification::centred, paper().withAlpha (0.82f * late), warm.withAlpha (late), c.getCentreX() < plot.getCentreX() ? -1 : 1);
        else { g.setFont (body (editSize, true)); g.setColour (paper().withAlpha (0.30f * late)); g.drawText (editNames[i], word, juce::Justification::centred, false); }
    }
    if (foot.empty() || plot.getHeight() < 150.0f || footY < 0.0f) return;
    // Small columns at the other end: a quiet word, its value under it.
    const auto quietFont = body (11.5f), big = body (13.0f, true); std::vector<float> w; float all = 0; for (const auto& f : foot) { w.push_back (juce::jmax (44.0f, juce::GlyphArrangement::getStringWidth (quietFont, f.first), juce::GlyphArrangement::getStringWidth (big, f.second)) + 4.0f); all += w.back(); }
    const float gap = 16.0f, wide = all + gap * (float) (foot.size() - 1), y = footY; float x = juce::jlimit (plot.getX() + 12.0f, juce::jmax (plot.getX() + 12.0f, plot.getRight() - 12.0f - wide), 0.5f * (from + to) - 0.5f * wide); back ({ x - 2.0f, y + 5.0f, wide + 2.0f, 28.0f }, 0.8f);
    for (size_t i = 0; i < foot.size(); ++i) { g.setFont (quietFont); g.setColour (paper().withAlpha (0.50f * a)); g.drawText (foot[i].first, juce::Rectangle<float> (x, y + 2.0f, w[i] + 4.0f, 16.0f), juce::Justification::centredLeft, false); g.setFont (big); g.setColour ((i == 2 ? warm : paper().withAlpha (0.95f)).withMultipliedAlpha (a)); g.drawText (foot[i].second, juce::Rectangle<float> (x, y + 18.0f, w[i] + 4.0f, 18.0f), juce::Justification::centredLeft, false); x += w[i] + gap; }
}
int EditSigns::at (juce::Point<float> p) const { for (int i = 0; i < count; ++i) if (cell[i].contains (p)) return i; return -1; }
bool EditSigns::hitTest (int x, int y) { return shown && at ({ (float) x, (float) y }) >= 0; }
void EditSigns::over (int i)
{
    if (i == on) return; on = i; const bool ok = i >= 0 && (! can || can (i)); lights->over (ok ? i : -1); setMouseCursor (ok ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    static const char* const tips[] { "Take it out", "Keep a copy", "Put it here instead", "Once more, right after it", "Gone", "Rise from nothing", "Sink to nothing" }; stitch::setHint (*this, i >= 0 ? tips[i] : "", {});
}
void EditSigns::mouseMove (const juce::MouseEvent& e) { over (at (e.position)); }
void EditSigns::mouseExit (const juce::MouseEvent&) { over (-1); }
void EditSigns::mouseDown (const juce::MouseEvent& e) { pressed = at (e.position); if (pressed >= 0 && (! can || can (pressed))) lights->press (pressed); }
void EditSigns::mouseUp (const juce::MouseEvent& e) { const int i = at (e.position), was = pressed; pressed = -1; if (i >= 0 && i == was && (! can || can (i)) && onDo) onDo (i); }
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
class HintLayer final : public Hints, private juce::Timer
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
        if (words.strength() <= 0.0f || measuring || ! hintsOn().load (std::memory_order_relaxed)) { fresh = fresh || ! measuring; return; }
        if (fresh || words.shown() != word) { word = words.shown(); on = forced != nullptr ? forced.getComponent() : juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse(); behind = surfaceOf (on); while (on != nullptr && hintOf (*on) != word) on = on->getParentComponent(); fresh = ! place(); if (! fresh) startTimerHz (60); }
        juce::Graphics::ScopedSaveState keep (g); g.setOrigin (shift); draw (g);
    }
private:
    // Sound Stitch's words on the page's black; on anything lighter its black is raised to that, the letters stay as they are.
    void draw (juce::Graphics& g)
    {
        const auto box = (spot - shift).expanded (3); const auto from = page(); if (behind == from || measuring || spot.isEmpty()) { words.paint (g); return; }
        const float scale = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        juce::Image im (juce::Image::ARGB, juce::roundToInt ((float) box.getWidth() * scale), juce::roundToInt ((float) box.getHeight() * scale), true);
        { juce::Graphics small (im); small.addTransform (juce::AffineTransform::translation ((float) -box.getX(), (float) -box.getY()).scaled (scale)); words.paint (small); }
        {
            const juce::Image::BitmapData d (im, juce::Image::BitmapData::readWrite); const int add[] { behind.getRed() - from.getRed(), behind.getGreen() - from.getGreen(), behind.getBlue() - from.getBlue() };
            for (int y = 0; y < d.height; ++y) for (int x = 0; x < d.width; ++x)
            {
                auto& p = *reinterpret_cast<juce::PixelARGB*> (d.getPixelPointer (x, y)); const int a = p.getAlpha(); if (a == 0) continue;
                const int left = juce::jmax (0, a - juce::jmax (p.getRed(), p.getGreen(), p.getBlue()));   // how much of it is the black
                const auto lift = [&] (int c, int by) { return (juce::uint8) juce::jlimit (0, a, c + by * left / 255); };
                p.setARGB ((juce::uint8) a, lift (p.getRed(), add[0]), lift (p.getGreen(), add[1]), lift (p.getBlue(), add[2]));
            }
        }
        g.drawImage (im, box.toFloat());
    }
    void timerCallback() override   // (moved away from where Sound Stitch's own would be: painted again while it comes and goes)
    {
        if (! juce::approximatelyEqual (words.strength(), painted)) { painted = words.strength(); repaint (spot.expanded (4)); }
        if (painted <= 0.0f) stopTimer();
    }
    // Under a knob, not on its value; and a few pixels to a side where its black covers no other word, or at least cuts none
    // in half. False: nothing to be seen of it yet.
    bool place()
    {
        shift = {}; spot = {}; juce::Rectangle<int> box;
        {
            juce::Image im (juce::Image::ARGB, getWidth(), getHeight(), true); { juce::Graphics g (im); draw (g); }
            const juce::Image::BitmapData d (im, juce::Image::BitmapData::readOnly); int x0 = im.getWidth(), y0 = im.getHeight(), x1 = -1, y1 = -1;
            for (int y = 0; y < d.height; ++y) for (int x = 0; x < d.width; ++x) if (reinterpret_cast<const juce::PixelARGB*> (d.getPixelPointer (x, y))->getAlpha() > 0) { x0 = juce::jmin (x0, x); x1 = juce::jmax (x1, x); y0 = juce::jmin (y0, y); y1 = juce::jmax (y1, y); }
            if (x1 < 0) return false;
            box = { x0, y0, x1 - x0 + 1, y1 - y0 + 1 };
        }
        constexpr int side = 40, up = 5, down = 28; auto* window = getParentComponent(); juce::Point<int> base;
        if (dynamic_cast<juce::Slider*> (on.getComponent()) != nullptr && on->getHeight() > 96)
        {
            const auto knob = getLocalArea (on, on->getLocalBounds());
            const auto under = box.withPosition (juce::jlimit (4, juce::jmax (4, getWidth() - box.getWidth() - 4), knob.getCentreX() - box.getWidth() / 2), knob.getBottom() + 2 + box.getHeight() < getHeight() ? knob.getBottom() - 24 : knob.getY() - box.getHeight() - 2);
            base = under.getPosition() - box.getPosition(); box = under;
        }
        shift = base; spot = box;
        const auto area = (box + getPosition()).expanded (side + 2, down + 2).getIntersection (window->getLocalBounds());
        const juce::ScopedValueSetter<bool> busy (measuring, true);
        const auto under = window->createComponentSnapshot (area, true, 1.0f); if (! under.isValid()) return true;
        const int w = under.getWidth(), h = under.getHeight(); std::vector<float> bright ((size_t) (w * h));
        { const juce::Image::BitmapData d (under, juce::Image::BitmapData::readOnly); for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) bright[(size_t) (y * w + x)] = d.getPixelColour (x, y).getPerceivedBrightness(); }
        const auto at = [&] (int x, int y) { return bright[(size_t) (juce::jlimit (0, h - 1, y) * w + juce::jlimit (0, w - 1, x))]; };
        box = box + getPosition() - area.getPosition(); const bool below = box.getCentreY() + area.getY() < window->getHeight() - 40;
        // How much there is to be seen in a part of it: what changes from pixel to pixel is a letter or a line (a smooth picture is not).
        std::vector<float> ink ((size_t) ((w + 1) * (h + 1)), 0.0f);
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) ink[(size_t) ((y + 1) * (w + 1) + x + 1)] = juce::jmax (0.0f, std::abs (at (x + 1, y) - at (x, y)) - 0.03f) + ink[(size_t) (y * (w + 1) + x + 1)] + ink[(size_t) ((y + 1) * (w + 1) + x)] - ink[(size_t) (y * (w + 1) + x)];
        const auto inside = [&] (juce::Rectangle<int> r) { const auto v = [&] (int x, int y) { return ink[(size_t) (y * (w + 1) + x)]; }; return v (r.getRight(), r.getBottom()) - v (r.getX(), r.getBottom()) - v (r.getRight(), r.getY()) + v (r.getX(), r.getY()); };
        float best = 1.0e9f;
        for (int dy = below ? -up : -down; dy <= (below ? down : up); ++dy)
            for (int dx = -side; dx <= side; dx += 2)
            {
                const auto b = box.translated (dx, dy); if (! juce::Rectangle<int> (w, h).contains (b)) continue;
                float cut = 0.03f * inside (b);
                for (int x = b.getX(); x < b.getRight(); ++x) for (const int y : { b.getY(), b.getBottom() - 1 }) cut += juce::jmax (0.0f, std::abs (at (x + 1, y) - at (x, y)) - 0.03f);
                for (int y = b.getY(); y < b.getBottom(); ++y) for (const int x : { b.getX(), b.getRight() - 1 }) cut += juce::jmax (0.0f, std::abs (at (x, y + 1) - at (x, y)) - 0.03f);
                cut += 0.004f * (float) (std::abs (dx) + std::abs (dy));   // (as near to its place as it can)
                if (cut < best) { best = cut; shift = base + juce::Point<int> (dx, dy); spot = b + area.getPosition() - getPosition(); }
            }
        return true;
    }
    juce::Point<int> shift; juce::Rectangle<int> spot; juce::Component::SafePointer<juce::Component> on; bool measuring = false; float painted = 0.0f;
    ss::ui::Hints words; juce::Component::SafePointer<juce::Component> forced; juce::String word; juce::Colour behind; bool fresh = true;
};
}
std::unique_ptr<Hints> makeHints (juce::Component& window) { init(); return std::make_unique<HintLayer> (window); }

// ---- Typing ----
void typeLook (juce::TextEditor& t, juce::Colour colour, juce::Justification j, juce::Colour behind) { init(); ss::ui::typeLook (t, colour, j, behind.isTransparent() ? surfaceOf (&t) : behind); }
void TypeBox::open (juce::Component& parent, juce::Rectangle<int> area, const juce::String& now, juce::Colour colour, juce::Justification j, std::function<void (const juce::String&)> done)
{
    close();
    struct Box final : juce::TextEditor   // round corners, as the hints'
    {
        struct Look final : juce::LookAndFeel_V4
        {
            void fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor& t) override { g.setColour (t.findColour (juce::TextEditor::backgroundColourId)); g.fillRoundedRectangle (0.0f, 0.0f, (float) w, (float) h, 6.0f); }
            void drawTextEditorOutline (juce::Graphics&, int, int, juce::TextEditor&) override {}
        } look;
        Box() { setLookAndFeel (&look); }
        ~Box() override { setLookAndFeel (nullptr); }
        void colourChanged() override { juce::TextEditor::colourChanged(); setOpaque (false); }
    };
    editor = std::make_unique<Box>(); onDone = std::move (done); typing = true;
    parent.addAndMakeVisible (*editor); editor->setBounds (area); editor->toFront (false);
    typeLook (*editor, colour, j, surfaceOf (&parent));
    editor->setText (now, false);
    editor->onReturnKey = [this] { finish (true); }; editor->onEscapeKey = [this] { finish (false); }; editor->onFocusLost = [this] { finish (true); };
    if (parent.isShowing()) editor->grabKeyboardFocus();
    editor->setCaretPosition (0); editor->setHighlightedRegion ({ 0, now.length() });   // all of it, the caret after it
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
