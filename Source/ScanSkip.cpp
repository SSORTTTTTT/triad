#include "ScanSkip.h"
#include "InkMenu.h"
#include "Stitch/StitchBridge.h"

namespace triad::ui
{
using R = juce::Rectangle<float>; using P = juce::Point<float>; using G = juce::Graphics;
namespace { constexpr float wide = 520, edge = 26, head = 116, rowHigh = 32; double seconds() { return juce::Time::getMillisecondCounterHiRes() * 0.001; } juce::Colour white (float a) { return juce::Colours::white.withAlpha (a); } }
ScanSkip::ScanSkip()
{
    setVisible (false); setWantsKeyboardFocus (true); search.setSelectAllWhenFocused (false); search.onTextChange = [this] { make(); rolling.at = rolling.to = 0; };
    search.onReturnKey = [this] { for (const auto& r : rows) if (r.name.isNotEmpty()) { toggle (r.name); break; } }; search.onEscapeKey = [this] { close(); }; addAndMakeVisible (search);
}
float ScanSkip::seen() const { return juce::jmin (rowHigh * 10, (float) getHeight() - head - 160); }
R ScanSkip::box() const { const float h = head + seen() + 18; return R (juce::jmin (wide, (float) getWidth() - 30), h).withCentre ({ (float) getWidth() * .5f, juce::jmax ((float) getHeight() * .5f, 126 + h * .5f) }); }   // (under the words at the top of the settings)
R ScanSkip::view() const { const R b = box(); return { b.getX() + 8, b.getY() + head, b.getWidth() - 16, seen() + 10 }; }
R ScanSkip::rail() const { const R b = box(); return { b.getRight() - 11, b.getY() + head, 3, seen() }; }
R ScanSkip::rowAt (int i) const { const R b = box(); return { b.getX() + edge - 8, b.getY() + head - rolling.at + rowHigh * (float) i, b.getWidth() - 2 * edge + 16, rowHigh }; }
int ScanSkip::at (P p) const { if (view().contains (p)) for (int i = 0; i < (int) rows.size(); ++i) if (rows[(size_t) i].name.isNotEmpty() && rowAt (i).contains (p)) return i; return -1; }
void ScanSkip::resized() { const R b = box(); search.setBounds (R (b.getX() + edge - 2, b.getY() + 62, b.getWidth() - 2 * edge, 34).toNearestInt()); rolling.size (rowHigh * (float) rows.size(), seen()); }
void ScanSkip::open (const juce::StringArray& now)
{
    skipped = now; found = all ? all() : std::vector<PluginCatalog::Bundle>(); hot = -1; closing = dragging = false; in = 0; last = seconds(); stitch::setSurface (*this, juce::Colours::black); stitch::typeLook (search, stitch::accent(), juce::Justification::centredLeft, juce::Colours::black); search.setFont (stitch::light (21.0f)); search.setText ({}, false); rolling = {}; resized(); make(); setVisible (true); toFront (true); if (isShowing()) search.grabKeyboardFocus(); repaint();
}
void ScanSkip::close() { closing = true; }
void ScanSkip::make()
{
    rows.clear(); const auto t = search.getText().trim(); const auto add = [&] (const juce::String& heading, std::vector<Row> what) { if (what.empty()) return; if (heading.isNotEmpty()) rows.push_back ({ heading, {}, {}, false }); for (auto& r : what) rows.push_back (std::move (r)); };
    const auto hit = [&] (const juce::String& n) { juce::StringArray w; w.addTokens (t, " ", ""); for (const auto& x : w) if (x.isNotEmpty() && ! n.containsIgnoreCase (x)) return false; return true; }; std::vector<Row> on, bad, rest; bool exact = false; auto names = skipped; names.sortNatural();
    for (const auto& n : names) if (hit (n)) { on.push_back ({ {}, n, "Never opened", true }); exact = exact || n.equalsIgnoreCase (t); }
    for (const auto& b : found) if (! skipped.contains (b.name, true) && hit (b.name)) { exact = exact || b.name.equalsIgnoreCase (t); (b.crashed || b.slow ? bad : rest).push_back ({ {}, b.name, b.crashed ? "Crashed when checked" : b.slow ? "Took too long" : "", false }); }
    // Typed, and not one that was found: it can be left alone all the same (one that comes back, or is on another disk).
    if (t.isNotEmpty() && ! exact && on.empty() && bad.empty() && rest.empty()) rest.push_back ({ {}, t, "Not found here. Skip it anyway", false });
    const bool titles = t.isEmpty(); add (titles ? "Skipped" : "", std::move (on)); add (titles ? "Had trouble" : "", std::move (bad)); add (titles && ! rows.empty() ? "All others" : "", std::move (rest)); glow.assign (rows.size(), 0.0f); hot = -1; rolling.size (rowHigh * (float) rows.size(), seen()); repaint();
}
void ScanSkip::toggle (const juce::String& name) { if (const int i = skipped.indexOf (name, true); i >= 0) skipped.remove (i); else skipped.add (name); const float was = rolling.at; make(); rolling.at = rolling.to = juce::jlimit (0.0f, rolling.most, was); if (onChange) onChange (skipped); }
void ScanSkip::step()
{
    if (! isVisible()) return; const double t = seconds(), dt = juce::jlimit (0.0, .1, t - last); last = t; bool draw = in < 1 || closing; in = juce::jlimit (0.0f, 1.0f, in + (float) dt * (closing ? -6.0f : 5.0f)); search.setAlpha (in); if (search.isEmpty() && draw) repaint();
    if (closing && in <= 0) { setVisible (false); if (auto* p = getParentComponent(); p != nullptr && p->isShowing()) p->grabKeyboardFocus(); return; }
    if (rolling.step (dt)) draw = true; for (int i = 0; i < (int) glow.size(); ++i) { const float to = i == hot ? 1.0f : 0.0f; auto& q = glow[(size_t) i]; if (std::abs (to - q) > .004f) { q += (to - q) * (float) (1 - std::exp (-dt * 16)); draw = true; } } if (draw) repaint();
}
void ScanSkip::mouseMove (const juce::MouseEvent& e) { const int was = hot; hot = at (e.position); setMouseCursor (hot >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); if (hot != was) repaint(); }
void ScanSkip::mouseExit (const juce::MouseEvent&) { hot = -1; }
void ScanSkip::mouseDown (const juce::MouseEvent& e) { if (rolling.rolls() && rail().expanded (8, 4).contains (e.position)) { dragging = true; mouseDrag (e); } }
void ScanSkip::mouseDrag (const juce::MouseEvent& e) { if (dragging) { rolling.dragTo (e.position.y, rail()); repaint(); } }
void ScanSkip::mouseUp (const juce::MouseEvent& e) { if (std::exchange (dragging, false)) return; if (const int i = at (e.position); i >= 0) { const auto name = rows[(size_t) i].name; toggle (name); search.grabKeyboardFocus(); } else if (! box().contains (e.position)) close(); }
void ScanSkip::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { rolling.wheel (w); mouseMove (e); repaint(); }
bool ScanSkip::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey) { close(); return true; } return false; }
void ScanSkip::paintOverChildren (G& g) { if (search.isEmpty() && in > .02f) { g.setFont (stitch::light (21.0f)); g.setColour (white (.30f * in)); g.drawText ("Type the name of a plug-in", search.getBounds().toFloat().translated (1.5f, 0), juce::Justification::centredLeft, false); } }
void ScanSkip::paint (G& g)
{
    const float a = in * in * (3 - 2 * in); if (a < .01f) return; g.setColour (juce::Colours::black.withAlpha (.55f * a)); g.fillAll(); if (a < .99f) g.beginTransparencyLayer (a); const R b = box(), v = view(); const auto lit = stitch::accent().brighter (.15f);
    g.setColour (juce::Colours::black); g.fillRoundedRectangle (b, 14); g.setColour (white (.13f)); g.drawRoundedRectangle (b.reduced (.5f), 14, 1); g.setFont (stitch::light (19.0f)); g.setColour (white (.95f)); g.drawText ("Don't rescan these plug-ins", R (b.getX() + edge, b.getY() + 14, b.getWidth() - 60, 28), juce::Justification::centredLeft, false);
    g.setFont (stitch::body (12.5f, true)); g.setColour (white (.45f)); g.drawText ("Triad never opens them, so their windows don't pop up", R (b.getX() + edge, b.getY() + 40, b.getWidth() - 2 * edge, 18), juce::Justification::centredLeft, true);
    {
        G::ScopedSaveState z (g); g.reduceClipRegion (v.toNearestInt());
        for (int i = 0; i < (int) rows.size(); ++i)
        {
            const auto& r = rows[(size_t) i]; const R c = rowAt (i); if (! c.intersects (v)) continue; if (r.name.isEmpty()) { g.setFont (stitch::body (12.0f, true)); g.setColour (white (.42f)); g.drawText (r.heading, c.withTrimmedLeft (8).withTrimmedTop (6), juce::Justification::centredLeft, true); continue; }
            const float q = glow[(size_t) i]; if (q > .01f) { g.setColour (white (.055f * q)); g.fillRoundedRectangle (c.reduced (0, 1), 8); } const P m (c.getX() + 17, c.getCentreY());
            // The sign: a ring; crossed out once it is left alone.
            g.setColour (r.on ? lit : white (.30f + .30f * q)); g.drawEllipse (R (13, 13).withCentre (m), 1.5f); if (r.on) { juce::Path l; l.startNewSubPath (m.x - 4.2f, m.y + 4.2f); l.lineTo (m.x + 4.2f, m.y - 4.2f); g.strokePath (l, juce::PathStrokeType (1.5f)); }
            const float noteWide = r.note.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (stitch::body (12.0f, true), r.note) + 6; g.setFont (stitch::body (14.5f, true)); g.setColour (r.on ? white (.95f) : white (.70f + .25f * q)); g.drawText (r.name, R::leftTopRightBottom (c.getX() + 34, c.getY(), c.getRight() - noteWide - 16, c.getBottom()), juce::Justification::centredLeft, true); if (r.note.isNotEmpty()) { g.setFont (stitch::body (12.0f, true)); g.setColour (r.on ? lit.withMultipliedAlpha (.85f) : white (.34f)); g.drawText (r.note, c.withTrimmedRight (10), juce::Justification::centredRight, false); }
        }
        if (rows.empty()) { g.setFont (stitch::body (14.0f, true)); g.setColour (white (.40f)); g.drawText ("Nothing found yet", v.withTrimmedLeft (edge - 8).withHeight (rowHigh), juce::Justification::centredLeft, false); }
    }
    rolling.draw (g, v, rail(), lit); if (a < .99f) g.endTransparencyLayer();
}
}
