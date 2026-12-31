// V13: every effect on the FX page while no effect's page is open (his pick: 297). An icon is dragged onto one of the three plus signs; the list stays, so several can be.
#include "Panels.h"
#include "FxArt.h"

namespace ss::ui
{
namespace
{
const char* const shelfNames[] { "Distortion", "Saturation", "Waveshaper", "Clipper", "EQ", "Filter", "Compressor", "Multiband", "Hyper / Dimension", "Chorus", "Flanger", "Phaser", "Bode", "Delay", "Reverb", "Convolve", "Utility", "Splitter L/H", "Splitter L/M/H" };   // V20 (30 Dec, 23:33): 7 across, 3 down, with room for two more
constexpr int shelfCount = (int) std::size (shelfNames), perRow = 7, rowsOfThem = (shelfCount + perRow - 1) / perRow;
juce::String shortName (int i) { return juce::String (shelfNames[i]) == "Hyper / Dimension" ? juce::String ("Hyper / Dim.") : juce::String (shelfNames[i]); }
constexpr float shelfIcon = 48.0f; float shelfWord() { return most (17.0f); }   // V20 (30 Dec, 16:05): the pictures large, the word beside them
float soft (float u) { u = juce::jlimit (0.0f, 1.0f, u); return u * u * (3.0f - 2.0f * u); }
float easeOut (float u) { u = 1.0f - juce::jlimit (0.0f, 1.0f, u); return 1.0f - u * u * u; }
float glide (double dt, double rate) { return (float) (1.0 - std::exp (-dt * rate)); }
}
// what the hand carries: only the icon
struct FxShelf::Carried final : public juce::Component
{
    Carried() { setInterceptsMouseClicks (false, false); setAlwaysOnTop (true); setSize (64, 64); }
    void paint (juce::Graphics& g) override { fxart::drawIcon (g, juce::Rectangle<float> (size, size).withCentre ({ 32.0f, 32.0f }), name, ink); }
    void put (juce::Point<float> centre, float s, juce::Colour c) { setTopLeftPosition ((centre - juce::Point<float> (32.0f, 32.0f)).roundToInt()); if (std::abs (s - size) > 0.05f || c != ink) { size = s; ink = c; repaint(); } }
    juce::String name; float size = 48.0f; juce::Colour ink { juce::Colours::white };
};
FxShelf::FxShelf() { glow.fill (0.0f); setRepaintsOnMouseActivity (false); }
FxShelf::~FxShelf() = default;
int FxShelf::count() { return shelfCount; }
juce::String FxShelf::nameOf (int i) { return shelfNames[juce::jlimit (0, shelfCount - 1, i)]; }
void FxShelf::begin() { age = 0.0; hover = -1; glow.fill (0.0f); shownTop = wantTop; shownPitch = wantPitch; run(); }
void FxShelf::place (float top, float height)
{
    const float pitch = juce::jlimit (70.0f, 92.0f, (height - 104.0f) / (float) (rowsOfThem - 1)); if (std::abs (top - wantTop) < 0.5f && std::abs (pitch - wantPitch) < 0.5f) return;
    wantTop = top; wantPitch = pitch; if (shownTop < 0.0f) { shownTop = top; shownPitch = pitch; } run(); repaint();
}
void FxShelf::setAway (bool a, bool now)
{
    if (away != a) { away = a; hover = -1; run(); }
    if (now && gone != (a ? 1.0f : 0.0f)) { gone = a ? 1.0f : 0.0f; if (onAway) onAway (gone); repaint(); }
}
juce::Point<float> FxShelf::iconAt (int i) const
{
    const float w = (float) getWidth(); return { w * (0.5f + ((float) (i % perRow) - 3.0f) * 180.0f / 1440.0f) - 62.0f * w / 1440.0f, shownTop + 40.0f + juce::jmax (0.0f, (shownPitch - 80.0f) * 1.5f) + (float) (i / perRow) * shownPitch };
}
int FxShelf::itemAt (juce::Point<float> p) const
{
    for (int i = 0; i < shelfCount; ++i) { const auto c = iconAt (i); const float w = juce::GlyphArrangement::getStringWidth (heading (shelfWord()), shortName (i)); if (juce::Rectangle<float> (c.x - 28.0f, c.y - 28.0f, 71.0f + w, 56.0f).contains (p)) return i; }
    return -1;
}
bool FxShelf::hitTest (int x, int y) { return held >= 0 || (! away && gone < 0.5f && itemAt ({ (float) x, (float) y }) >= 0); }
void FxShelf::run() { if (! isTimerRunning()) { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); } }
void FxShelf::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.1, (now - last) * 0.001); last = now; if (! step (dt)) stopTimer();
}
bool FxShelf::step (double dt)
{
    bool busy = false; auto to = [&busy] (float& v, float want, float k) { if (std::abs (want - v) < 0.004f) { v = want; return; } v += (want - v) * k; busy = true; };
    if (age < 1.6) { age += dt; busy = true; }
    const float was = gone; if (away && gone < 1.0f) gone = juce::jmin (1.0f, gone + (float) dt / 0.30f); else if (! away && gone > 0.0f) gone = juce::jmax (0.0f, gone - (float) dt / 0.30f); if (gone != was) { busy = true; if (onAway) onAway (soft (gone)); }
    to (shownTop, wantTop, glide (dt, 13.0)); to (shownPitch, wantPitch, glide (dt, 13.0));
    for (int i = 0; i < shelfCount; ++i) { to (glow[(size_t) i], i == hover && held < 0 ? 1.0f : 0.0f, glide (dt, 16.0)); auto& w = words[(size_t) i]; w.hover (i == hover && held < 0); busy = w.step (dt) || busy; }
    to (lift, held >= 0 && ! flying ? 1.0f : 0.0f, glide (dt, 14.0));
    if (carried != nullptr) { busy = true; if (flying) fly (dt); else carry (dt); }
    repaint(); return busy;
}
void FxShelf::paint (juce::Graphics& g)
{
    const float show = 1.0f - soft (gone); if (show < 0.01f) return; const auto W = paper(), lit = menuLit (soundColours().c);
    for (int i = 0; i < shelfCount; ++i)
    {
        const float in = (float) (age - 0.05 - 0.035 * i), q = soft (in / 0.5f) * show; if (q < 0.01f) continue; const bool mine = i == held; auto c = iconAt (i); c.y += 12.0f * (1.0f - easeOut (in / 0.5f));
        const float a = mine ? 0.82f - 0.58f * lift : 0.82f - 0.36f * lift; const auto& word = words[(size_t) i]; const float tint = word.click < 0.0 ? 0.0f : std::exp ((float) (word.click - juce::Time::getMillisecondCounterHiRes() * 0.001) / 0.38f);
        const auto rest = W.withAlpha (a).withMultipliedAlpha (q), ink = W.withAlpha (a + (1.0f - a) * soft (glow[(size_t) i])).interpolatedWith (lit, juce::jlimit (0.0f, 1.0f, tint)).withMultipliedAlpha (q);
        if (! g.clipRegionIntersects (juce::Rectangle<float> (c.x - 30.0f, c.y - 32.0f, 226.0f, 64.0f).toNearestInt())) continue;
        fxart::drawIcon (g, juce::Rectangle<float> (shelfIcon, shelfIcon).withCentre (c), shelfNames[i], ink); 
        const int side = wordSide (*this, c.x + 60.0f); const auto area = juce::Rectangle<float> (c.x + 35.0f, c.y - 17.0f, 180.0f, 34.0f); drawLitWord (g, area, shortName (i), heading (shelfWord()), juce::Justification::centredLeft, rest, lit.withMultipliedAlpha (q), side, word);   // V15: like Prev and Next
        {   // V17.0.1 (from Triad): the four corners come round the name while it grows and leans over (as much as drawLitWordAt lets it)
            const float h = word.on * word.on * (3.0f - 2.0f * word.on), w = juce::GlyphArrangement::getStringWidth (heading (shelfWord()), shortName (i)), z = 1.0f + juce::jmin (0.13f, 9.0f / juce::jmax (20.0f, w)) * h;
            drawWordFrame (g, juce::Rectangle<float> (w * z, shelfWord()).withCentre ({ area.getX() + w * 0.5f + (float) side * 18.0f * 0.33f * h, c.y }), shelfWord() * z, lit.withMultipliedAlpha (q), h * (1.0f - lift));
        }
    }
}
void FxShelf::mouseMove (const juce::MouseEvent& e) { const int h = itemAt (e.position); if (h != hover) { hover = h; run(); } setMouseCursor (h >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); }
void FxShelf::mouseExit (const juce::MouseEvent&) { if (hover >= 0) { hover = -1; run(); } }
void FxShelf::mouseDown (const juce::MouseEvent& e) { if (carried == nullptr) { pressed = e.mods.isPopupMenu() ? -1 : itemAt (e.position); if (pressed >= 0) { words[(size_t) pressed].press(); run(); } } }
void FxShelf::mouseDrag (const juce::MouseEvent& e)
{
    if (flying || pressed < 0 || away) return; hand = e.position;
    if (carried == nullptr)
    {
        if (e.getDistanceFromDragStart() < 5) return;
        held = pressed; home = iconAt (held); target = nullptr; carried = std::make_unique<Carried>(); carried->name = shelfNames[held]; lift = 0.0f; ink = 0.0f; inkTo = juce::Colours::white;
        juce::Component* top = this; while (top->getParentComponent() != nullptr && ! top->isTransformed()) top = top->getParentComponent(); top->addAndMakeVisible (*carried);
    }
    carry (0.0); run();
}
void FxShelf::carry (double dt)
{
    // the plus sign it would go to: the one in the column under the mouse. Over the effects that are there, they make room
    const auto fx = createEffect (shelfNames[held]); ChainView* now = nullptr; int slot = -1;
    for (auto* v : chains) if (v != nullptr && v->isShowing() && v->takes (*fx)) { const auto p = v->getLocalPoint (this, hand); if (v->getLocalBounds().withTrimmedTop (-40).expanded (8, 0).toFloat().withBottom (juce::jmax ((float) v->getHeight(), (float) v->plusAt().y + 60.0f)).contains (p)) { now = v; slot = v->slotAt (p.y); } }
    for (auto* v : chains) if (v != nullptr) v->offer (true, v == now ? slot : -1); target = now; if (now != nullptr) inkTo = menuLit (now->colour);
    ink += ((now != nullptr ? 1.0f : 0.0f) - ink) * glide (dt, 14.0); const auto c = home + (hand - juce::Point<float> (2.0f, 4.0f) - home) * soft (lift * 1.3f);
    carried->put (carried->getParentComponent()->getLocalPoint (this, c), 30.0f + 8.0f * lift, juce::Colours::white.interpolatedWith (inkTo, ink));
}
void FxShelf::mouseUp (const juce::MouseEvent& e)
{
    if (carried == nullptr) { if (pressed >= 0 && wasClick (e)) for (auto* v : chains) if (v != nullptr) v->beckon(); pressed = -1; return; }   // (only a click: the three plus signs show where it can go)
    if (flying) return; hand = e.position; carry (0.0); pressed = -1; flying = true; flown = 0.0; from = getLocalPoint (carried->getParentComponent(), carried->getBounds().toFloat().getCentre()); fromSize = carried->size; const int slot = target != nullptr ? target->offered() : -1;
    for (auto* v : chains) if (v != nullptr) v->offer (false, -1);
    if (target != nullptr) { landed = juce::jlimit (0, target->chain() != nullptr ? (int) target->chain()->effects.size() : 0, slot); target->putAt (landed, freshEffect (shelfNames[held])); target->arriving (0.0f); }
    run();
}
void FxShelf::fly (double dt)
{
    flown += dt; const float u = easeOut ((float) (flown / 0.30)); auto end = home; float size = 30.0f; auto tone = paper().withAlpha (0.82f);
    if (target != nullptr) { const auto r = target->rowBounds (landed); end = getLocalPoint (target, juce::Point<float> (47.0f, (float) r.getY() + (float) juce::jmin (34, r.getHeight()) * 0.5f)); size = 23.0f; tone = paper().withAlpha (0.88f); target->arriving (juce::jmin (0.999f, (float) (flown / 0.36))); }
    carried->put (carried->getParentComponent()->getLocalPoint (this, from + (end - from) * u), fromSize + (size - fromSize) * u, juce::Colours::white.interpolatedWith (inkTo, ink).interpolatedWith (tone, u));
    if (flown >= 0.36) { auto* there = target; if (there != nullptr) there->arriving (1.0f); carried = nullptr; flying = false; target = nullptr; held = -1; lift = 0.0f; if (there != nullptr && onLanded) onLanded (*there); }
}
}
