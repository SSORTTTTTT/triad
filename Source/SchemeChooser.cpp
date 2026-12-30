#include "SchemeChooser.h"
#include "InkMenu.h"
#include "Stitch/StitchBridge.h"

namespace triad::ui
{
using R = juce::Rectangle<float>; using P = juce::Point<float>; using G = juce::Graphics;
namespace { constexpr float cw = 262, gap = 12, edge = 22, head = 50, foot = 26, heading = 30, between = 14, most = 452; double seconds() { return juce::Time::getMillisecondCounterHiRes() * 0.001; } juce::Colour white (float a) { return juce::Colours::white.withAlpha (a); } }
void Rolling::draw (G& g, R view, R rail, juce::Colour c) const
{
    if (! rolls()) return; const auto black = [] (float a) { return juce::Colours::black.withAlpha (juce::jlimit (0.0f, 1.0f, a)); }; const float more = (most - at) / 40.0f, above = at / 40.0f;
    g.setGradientFill (juce::ColourGradient (black (0), 0, view.getBottom() - 46, black (juce::jmin (.95f, more)), 0, view.getBottom(), false)); g.fillRect (view.withTop (view.getBottom() - 46)); g.setGradientFill (juce::ColourGradient (black (juce::jmin (.95f, above)), 0, view.getY(), black (0), 0, view.getY() + 22, false)); g.fillRect (view.withHeight (22));
    g.setColour (white (.08f)); g.fillRoundedRectangle (rail, rail.getWidth() * .5f); g.setColour (c.withMultipliedAlpha (.9f)); g.fillRoundedRectangle (thumb (rail), rail.getWidth() * .5f);
}
SchemeChooser::SchemeChooser() { setWantsKeyboardFocus (true); setVisible (false); }
float SchemeChooser::shape() const { return getWidth() > 0 ? juce::jlimit (0.42f, 0.80f, (float) getHeight() / (float) getWidth()) : 0.7f; }   // (as the window is)
float SchemeChooser::cellHigh() const { return cw * shape() + foot; }
float SchemeChooser::headings() const { return parts.size() > 1 ? heading : 0.0f; }
int SchemeChooser::columns() const { size_t n = 1; for (const auto& p : parts) n = juce::jmax (n, p.items.size()); return juce::jlimit (1, 3, juce::jmin ((int) std::ceil ((float) n > 4 ? 3.0f : n == 4 ? 2.0f : (float) n), (int) (((float) getWidth() - 40 - 2 * edge + gap) / (cw + gap)))); }
float SchemeChooser::tall() const { float y = 0; const int k = columns(); for (const auto& p : parts) { const int rows = ((int) p.items.size() + k - 1) / k; y += headings() + (float) rows * cellHigh() + (float) (rows - 1) * gap; } return y + (float) (juce::jmax ((size_t) 1, parts.size()) - 1) * between; }
float SchemeChooser::seen() const { return juce::jmin (tall(), juce::jmax (cellHigh(), juce::jmin (most, (float) getHeight() - head - edge - 40))); }
R SchemeChooser::box() const { const int k = columns(); return getLocalBounds().toFloat().withSizeKeepingCentre ((float) k * cw + (float) (k - 1) * gap + 2 * edge, head + seen() + edge); }
R SchemeChooser::view() const { const R b = box(); return { b.getX() + 6, b.getY() + head - (rolling.rolls() ? 0.0f : 8.0f), b.getWidth() - 12, seen() + (rolling.rolls() ? edge - 1 : 12.0f) }; }
R SchemeChooser::rail() const { const R b = box(); return { b.getRight() - 11, b.getY() + head, 3, seen() }; }
R SchemeChooser::pencilOf (R c) const { return R (28, 24).withCentre ({ c.getRight() - 14, c.getBottom() - foot * .5f + 1 }); }
void SchemeChooser::each (const std::function<void (int, int, R)>& f) const
{
    const R b = box(); const int k = columns(); float y = b.getY() + head - rolling.at; for (int p = 0; p < (int) parts.size(); ++p) { const int n = (int) parts[(size_t) p].items.size(), rows = (n + k - 1) / k; if (headings() > 0) f (p, -1, { b.getX() + edge, y, b.getWidth() - 2 * edge, headings() - 6 }); y += headings(); for (int i = 0; i < n; ++i) f (p, i, { b.getX() + edge + (float) (i % k) * (cw + gap), y + (float) (i / k) * (cellHigh() + gap), cw, cellHigh() }); y += (float) rows * cellHigh() + (float) (rows - 1) * gap + between; }
}
R SchemeChooser::cellOf (const juce::String& name) const { R r; each ([&] (int p, int i, R c) { if (i >= 0 && parts[(size_t) p].items[(size_t) i].name == name) r = c; }); return r; }
juce::String SchemeChooser::at (P p) const { juce::String s; if (view().contains (p)) each ([&] (int q, int i, R c) { if (i >= 0 && c.contains (p)) s = parts[(size_t) q].items[(size_t) i].name; }); return s; }
SchemeChooser::Item* SchemeChooser::find (const juce::String& name) { for (auto& p : parts) for (auto& i : p.items) if (i.name == name) return &i; return nullptr; }
bool SchemeChooser::allPictures() const { for (const auto& p : parts) for (const auto& i : p.items) if (! i.picture.isValid()) return false; return true; }
void SchemeChooser::resized() { rolling.size (tall(), seen()); }
void SchemeChooser::open (std::vector<Part> all, const juce::String& now)
{
    parts = std::move (all); parts.erase (std::remove_if (parts.begin(), parts.end(), [] (const Part& p) { return p.items.empty(); }), parts.end()); chosen = now; hot = {}; closing = dragging = onPencil = false; in = 0; last = seconds(); rolling = {}; rolling.size (tall(), seen()); reveal (now); rolling.at = rolling.to; setVisible (true); toFront (true); if (isShowing()) grabKeyboardFocus(); repaint();
}
void SchemeChooser::close() { typing.close(); naming = {}; closing = true; }
// Its name, typed where it stands: Return takes it, Escape leaves it. It goes to its new place in the list, and the panel with it.
void SchemeChooser::rename (const juce::String& name)
{
    auto* i = find (name); if (i == nullptr || ! i->own) return; reveal (name); rolling.at = rolling.to; naming = name; const R c = cellOf (name); const auto colour = (i->look.page[6].isTransparent() ? i->look.bands[2] : i->look.page[6]).brighter (.15f);
    typing.open (*this, R (juce::jmin (200.0f, c.getWidth() - 20), 22).withCentre ({ c.getCentreX(), c.getBottom() - foot * .5f + 1 }).toNearestInt(), name, colour, juce::Justification::centred, [this, name] (const juce::String& t)
    {
        naming = {}; const auto now = onRename && t.trim().isNotEmpty() ? onRename (name, t.trim()) : name; if (auto* it = find (name); it != nullptr && now != name) { it->name = it->look.name = now; if (chosen == name) chosen = now; hot = {}; for (auto& p : parts) if (std::any_of (p.items.begin(), p.items.end(), [] (const Item& k) { return k.own; })) std::stable_sort (p.items.begin(), p.items.end(), [] (const Item& a, const Item& b) { return a.own != b.own ? ! a.own : a.name.compareNatural (b.name) < 0; }); reveal (now); } repaint();
    }); repaint();
}
void SchemeChooser::reveal (const juce::String& name) { const R c = cellOf (name); if (c.isEmpty()) return; const float y = c.getY() - (box().getY() + head) + rolling.at; rolling.show (y - headings() - 4, y + c.getHeight() + 4, seen()); }
void SchemeChooser::remove (const juce::String& name) { for (auto& p : parts) p.items.erase (std::remove_if (p.items.begin(), p.items.end(), [&] (const Item& i) { return i.name == name; }), p.items.end()); parts.erase (std::remove_if (parts.begin(), parts.end(), [] (const Part& p) { return p.items.empty(); }), parts.end()); hot = {}; rolling.size (tall(), seen()); repaint(); }
void SchemeChooser::step()
{
    if (! isVisible()) return; const double t = seconds(), dt = juce::jlimit (0.0, .1, t - last); last = t; bool draw = in < 1 || closing; in = juce::jlimit (0.0f, 1.0f, in + (float) dt * (closing ? -6.0f : 5.0f));
    if (closing && in <= 0) { setVisible (false); for (auto& p : parts) for (auto& i : p.items) i.picture = {}; if (auto* p = getParentComponent(); p != nullptr && p->isShowing()) p->grabKeyboardFocus(); return; }
    if (rolling.step (dt)) draw = true; for (auto& p : parts) for (auto& i : p.items) { const float to = i.name == hot || i.name == chosen ? 1.0f : 0.0f; if (std::abs (to - i.bright) > .004f) { i.bright += (to - i.bright) * (float) (1 - std::exp (-dt * 12)); draw = true; } }
    // One picture at a time, those in sight first: the window stays quick however many there are.
    if (! closing && takePicture) { Item* next = nullptr; const R v = view(); each ([&] (int p, int i, R c) { if (i < 0) return; auto& it = parts[(size_t) p].items[(size_t) i]; if (! it.picture.isValid() && (next == nullptr || (c.intersects (v) && ! cellOf (next->name).intersects (v)))) next = &it; }); if (next != nullptr) { next->picture = takePicture (next->look, juce::roundToInt (cw * 2), juce::roundToInt (cw * shape() * 2)); if (! next->picture.isValid()) next->picture = juce::Image (juce::Image::RGB, 2, 2, true); draw = true; } }
    if (draw) repaint();
}
void SchemeChooser::mouseMove (const juce::MouseEvent& e) { const auto was = hot; const bool pen = onPencil; hot = at (e.position); const auto* i = find (hot); onPencil = i != nullptr && i->own && pencilOf (cellOf (hot)).contains (e.position); setMouseCursor (hot.isNotEmpty() ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); if (hot != was || pen != onPencil) repaint(); }
void SchemeChooser::mouseExit (const juce::MouseEvent&) { hot = {}; onPencil = false; }
void SchemeChooser::mouseDown (const juce::MouseEvent& e)
{
    if (typing.box() != nullptr) { typing.close(); naming = {}; dragging = true; repaint(); return; } if (rolling.rolls() && rail().expanded (8, 4).contains (e.position)) { dragging = true; mouseDrag (e); return; } mouseMove (e);
    if (auto* i = find (hot); i != nullptr && i->own && (e.mods.isPopupMenu() || onPencil)) { juce::PopupMenu m; m.addItem (2, "Rename"); m.addItem (1, "Delete"); const auto name = i->name; juce::Component::SafePointer<SchemeChooser> safe (this); dragging = true; triad::ink::show (m, *this, [safe, name] (int k) { if (safe == nullptr) return; if (k == 1 && safe->onRemove) safe->onRemove (name); if (k == 2) safe->rename (name); }, true); }
}
void SchemeChooser::mouseDrag (const juce::MouseEvent& e) { if (dragging && rolling.rolls() && rail().expanded (60, 40).contains (e.position)) { rolling.dragTo (e.position.y, rail()); repaint(); } }
void SchemeChooser::mouseUp (const juce::MouseEvent& e)
{
    if (std::exchange (dragging, false) || e.mods.isPopupMenu()) return; const auto name = at (e.position); if (auto* i = find (name)) { chosen = name; repaint(); if (onChoose) { const Item copy = *i; onChoose (copy); } } else if (! box().contains (e.position)) close();
}
void SchemeChooser::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (typing.box() != nullptr) return; rolling.wheel (w); mouseMove (e); repaint(); }
bool SchemeChooser::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey || k == juce::KeyPress::returnKey) { close(); return true; } return false; }
void SchemeChooser::paint (G& g)
{
    const float a = in * in * (3 - 2 * in); if (a < .01f) return; g.setColour (juce::Colours::black.withAlpha (.55f * a)); g.fillAll(); G::ScopedSaveState o (g); g.addTransform (juce::AffineTransform::translation (0, 8 * (1 - a))); if (a < .99f) g.beginTransparencyLayer (a); const R b = box(), v = view();
    g.setColour (juce::Colours::black); g.fillRoundedRectangle (b, 14); g.setColour (white (.13f)); g.drawRoundedRectangle (b.reduced (.5f), 14, 1); g.setFont (stitch::light (19.0f)); g.setColour (white (.95f)); g.drawText ("Color schemes", R (b.getX() + edge + 2, b.getY() + 12, 300, 28), juce::Justification::centredLeft, false);
    {
        G::ScopedSaveState z (g); g.reduceClipRegion (v.toNearestInt()); each ([&] (int p, int k, R c)
        {
            if (! c.intersects (v)) return; if (k < 0) { g.setFont (stitch::body (13.0f, true)); g.setColour (white (.50f)); g.drawText (parts[(size_t) p].title, c.translated (2, 0), juce::Justification::centredLeft, false); return; }
            const auto& i = parts[(size_t) p].items[(size_t) k]; const bool on = i.name == chosen; const float q = i.bright; const auto own = (i.look.page[6].isTransparent() ? i.look.bands[2] : i.look.page[6]).brighter (.15f); const R w = c.withTrimmedBottom (foot); g.setColour (white (.05f + .10f * q)); g.fillRoundedRectangle (w.expanded (1.5f), 9.5f);
            { G::ScopedSaveState y (g); juce::Path r; r.addRoundedRectangle (w, 8); g.reduceClipRegion (r); g.setColour (i.look.page[0]); g.fillRect (w); if (i.picture.isValid() && i.picture.getWidth() > 2) { g.setImageResamplingQuality (G::highResamplingQuality); g.setOpacity (.80f + .20f * q); g.drawImage (i.picture, w); g.setOpacity (1); } }
            if (i.name == naming && typing.box() != nullptr) { if (on) triad::ink::drawFrame (g, w.expanded (4), own, 12, 2.0f); return; } g.setFont (stitch::body (13.0f, true)); g.setColour (on ? own : white (.55f + .40f * q)); g.drawText (i.name, R (c.getX() + (i.own ? 28 : 0), w.getBottom() + 4, c.getWidth() - (i.own ? 56 : 0), 20), juce::Justification::centred, true); if (on) triad::ink::drawFrame (g, w.expanded (4), own, 12, 2.0f);
            if (i.own && i.name == hot) { const P m = pencilOf (c).getCentre(); juce::Path t; t.startNewSubPath (m.x - 4.5f, m.y + 4.5f); t.lineTo (m.x - 3.6f, m.y + 1.2f); t.lineTo (m.x + 2.6f, m.y - 5.0f); t.lineTo (m.x + 5.0f, m.y - 2.6f); t.lineTo (m.x - 1.2f, m.y + 3.6f); t.closeSubPath(); g.setColour (white (onPencil ? .95f : .55f)); g.strokePath (t, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        });
    }
    rolling.draw (g, v, rail(), stitch::accent().brighter (.15f)); if (a < .99f) g.endTransparencyLayer();
}
}
