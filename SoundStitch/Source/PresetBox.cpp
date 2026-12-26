#include "PresetBox.h"
#include "FxArt.h"

namespace ss::ui
{
namespace
{
constexpr float rowH = 46.0f; constexpr int rowsShown = 7;
float soft (double u) { const float x = juce::jlimit (0.0f, 1.0f, (float) u); return x * x * (3.0f - 2.0f * x); }
float easeOut (double u) { const float x = 1.0f - juce::jlimit (0.0f, 1.0f, (float) u); return 1.0f - x * x * x; }
}
PresetBox::PresetBox() { setVisible (false); }
PresetBox::~PresetBox() { juce::Desktop::getInstance().removeGlobalMouseListener (this); }
juce::Rectangle<float> PresetBox::box() const { return { (float) getWidth() - 504.0f, 8.0f, 486.0f, 2.0f * 18.0f + rowH * 8.0f }; }
juce::Point<float> PresetBox::folderAt (int i) const { const auto b = box(); return { b.getX() + 100.0f, b.getY() + 40.0f + rowH * (float) i }; }
juce::Point<float> PresetBox::itemAt (int i) const { const auto b = box(); return { b.getX() + 330.0f, b.getY() + 40.0f + rowH * (float) (i - scroll) }; }
void PresetBox::open (std::vector<Folder> f, const juce::String& now)
{
    folders = std::move (f); current = now; chosen = 0; for (size_t i = 0; i < folders.size(); ++i) for (auto& p : folders[i].items) if (p.name == now) chosen = (int) i;
    before = -1; sw = 1; t = 0; gone = 0; closing = false; over = {}; waiting = -1; scroll = scrollTo = 0; glow.assign (folders.size(), 0.0f); litItems.assign (64, 0.0f); foot = { 0.0f, 0.0f };
    setVisible (true); toFront (false); juce::Desktop::getInstance().addGlobalMouseListener (this); run();
}
void PresetBox::close() { if (! isVisible() || closing) return; closing = true; juce::Desktop::getInstance().removeGlobalMouseListener (this); run(); }
void PresetBox::run() { if (! isTimerRunning()) { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); } }
void PresetBox::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.08, (now - last) * 0.001); last = now; if (! step (dt)) stopTimer(); }
void PresetBox::choose (int i)
{
    waiting = -1; if (i == chosen || ! juce::isPositiveAndBelow (i, (int) folders.size())) return; before = chosen; chosen = i; sw = 0; scroll = scrollTo = 0; std::fill (litItems.begin(), litItems.end(), 0.0f); run();
}
bool PresetBox::step (double dt)
{
    bool busy = false; auto to = [&] (float& v, bool on) { const float want = on ? 1.0f : 0.0f; if (std::abs (want - v) < 0.01f) { v = want; return; } v += (want - v) * (float) (1.0 - std::exp (-dt * 18.0)); busy = true; };
    if (t < 1.2) { t += dt; busy = true; } if (sw < 1.6) { sw += dt / 0.20; busy = true; }
    if (closing) { gone += dt / 0.22; if (gone >= 1) { setVisible (false); closing = false; return false; } busy = true; }
    if (waiting >= 0) { held += dt; busy = true; if (held > 0.09) choose (waiting); }   // resting on it for a moment: on the way to a preset one crosses other folders
    for (size_t i = 0; i < glow.size(); ++i) to (glow[i], (int) i == chosen || (int) i == over.folder); for (size_t i = 0; i < litItems.size(); ++i) to (litItems[i], (int) i == over.item); for (int i = 0; i < 2; ++i) to (foot[(size_t) i], over.foot == i);
    if (std::abs (scrollTo - scroll) > 0.004) { scroll += (scrollTo - scroll) * (1.0 - std::exp (-dt * 16.0)); busy = true; } else scroll = scrollTo;
    repaint(); return busy;
}
PresetBox::Spot PresetBox::spotAt (juce::Point<float> p) const
{
    Spot s; const auto b = box(); if (! b.contains (p)) return s; const float y = p.y - b.getY() - 17.0f; const int row = (int) std::floor (y / rowH); if (y < 0) return s;
    if (p.x < b.getX() + 190.0f) { if (juce::isPositiveAndBelow (row, (int) folders.size())) s.folder = row; return s; }
    if (row < rowsShown) { const int i = (int) std::floor (y / rowH + scroll); if (juce::isPositiveAndBelow (i, (int) folders[(size_t) chosen].items.size())) s.item = i; }
    else if (row == rowsShown) s.foot = p.x < b.getX() + 290.0f ? 0 : 1;
    return s;
}
void PresetBox::mouseMove (const juce::MouseEvent& ev)
{
    const auto e = ev.getEventRelativeTo (this); const auto p = e.position; const auto s = spotAt (p); const auto d = p - was; was = p;
    if (s.folder >= 0 && s.folder != chosen) { if (waiting != s.folder || d.x > std::abs (d.y) * 0.25f + 0.5f) held = 0; waiting = s.folder; } else waiting = -1;
    if (! (s == over)) over = s; setMouseCursor (s.item >= 0 || s.foot >= 0 || s.folder >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); run();
}
void PresetBox::mouseDown (const juce::MouseEvent& e)   // (hears every click in the window: one beside it closes it)
{
    if (closing || t < 0.05) return; if (bar != nullptr && (e.eventComponent == bar || bar->isParentOf (e.eventComponent))) return; if (! box().contains (e.getEventRelativeTo (this).position)) close();
}
void PresetBox::mouseUp (const juce::MouseEvent& ev)
{
    if (ev.eventComponent != this || closing || ! ev.mouseWasClicked()) return; const auto s = spotAt (ev.position); if (s.folder >= 0) { choose (s.folder); return; }
    int id = 0; if (s.item >= 0) id = folders[(size_t) chosen].items[(size_t) s.item].id; else if (s.foot == 0) id = 1; else if (s.foot == 1) id = chosen == (int) folders.size() - 1 ? 2 : 3;
    if (id > 0) { close(); if (onPick) onPick (id); }
}
void PresetBox::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (e.eventComponent != this || folders.empty()) return; const double most = juce::jmax (0, (int) folders[(size_t) chosen].items.size() - rowsShown); scrollTo = juce::jlimit (0.0, most, scrollTo - (double) w.deltaY * 6.0); run();
}
void PresetBox::paint (juce::Graphics& g)
{
    const float op = easeOut (t / 0.38) * (1.0f - soft (gone)); if (op < 0.01f || folders.empty()) return; g.fillAll (juce::Colours::black.withAlpha (0.55f * op));
    const auto b = box(), m = b.translated (0.0f, -10.0f * (1.0f - op)); juce::DropShadow (juce::Colours::black.withAlpha (0.75f * op), 34, { 0, 12 }).drawForRectangle (g, m.toNearestInt()); g.setColour (menuBack().withAlpha (op)); g.fillRoundedRectangle (m, 16.0f);
    const auto W = paper(), lit = menuLit (soundColours().c); const float up = m.getY() - b.getY(); auto in = [&] (double i) { return juce::jlimit (0.0f, 1.0f, (float) ((t - 0.05 - 0.028 * i) / 0.28)) * (1.0f - soft (gone)); };
    auto put = [&] (const juce::String& s, float x, float y, float w, float size, float h, float al, float rest = 0.82f) { g.setColour (W.withAlpha (rest).interpolatedWith (lit, h).withMultipliedAlpha (al)); g.setFont (body (size)); g.drawText (s, juce::Rectangle<float> (x, y - 15.0f + up, w, 30.0f), juce::Justification::centredLeft, true); };
    for (int i = 0; i < (int) folders.size(); ++i) put (folders[(size_t) i].name, b.getX() + 26.0f, folderAt (i).y, 164.0f, 16.0f, glow[(size_t) i], in (i));
    {
        juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (juce::Rectangle<float> (b.getX() + 196.0f, m.getY() + 17.0f, 290.0f, rowH * (float) rowsShown + 1.0f).toNearestInt());
        for (int pass = 0; pass < 2; ++pass)
        {
            const int f = pass ? chosen : before; const float q = pass ? soft (sw) : 1.0f - soft (sw); if (f < 0 || q < 0.01f || f >= (int) folders.size()) continue; const auto& items = folders[(size_t) f].items; const double off = pass ? scroll : 0.0;
            for (int i = (int) off; i < (int) items.size() && (double) i < off + rowsShown + 1; ++i)
            {
                const auto& it = items[(size_t) i]; const float y = b.getY() + 40.0f + rowH * (float) (i - off), h = pass ? juce::jmax (i < (int) litItems.size() ? litItems[(size_t) i] : 0.0f, it.name == current ? 1.0f : 0.0f) : 0.0f, al = q * in (4 + i - off) * (pass && before >= 0 ? juce::jlimit (0.0f, 1.0f, (float) (sw - 0.12 * (i - off)) * 1.3f) : 1.0f); if (al < 0.01f) continue;
                const int n = juce::jmin (5, (int) it.effects.size()); put (it.name, b.getX() + 206.0f + 8.0f * (1.0f - q), y, 486.0f - 206.0f - 26.0f - 30.0f * (float) n, 16.0f, h, al); float x = b.getRight() - 32.0f;
                for (int e = n; --e >= 0; x -= 30.0f) fxart::drawIcon (g, juce::Rectangle<float> (19.0f, 19.0f).withCentre ({ x, y + up }), it.effects[(size_t) e], W.withAlpha (0.42f).interpolatedWith (lit, h).withMultipliedAlpha (al));
            }
            if (items.empty()) put ("Nothing here yet", b.getX() + 206.0f, b.getY() + 40.0f, 250.0f, 16.0f, 0.0f, q * in (4), 0.42f);
        }
    }
    const float y = b.getY() + 40.0f + rowH * (float) rowsShown; const bool mine = chosen == (int) folders.size() - 1; put ("Init", b.getX() + 206.0f, y, 80.0f, 14.0f, juce::jmax (foot[0], current.isEmpty() ? 1.0f : 0.0f), in (10), 0.50f);
    { const juce::String s = mine ? "Show my folder" : "Reset everything"; const float w = juce::GlyphArrangement::getStringWidth (body (14.0f), s); put (s, b.getRight() - 23.0f - w, y, w + 4.0f, 14.0f, foot[1], in (11), 0.50f); }
}
}
