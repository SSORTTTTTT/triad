#include "InkMenu.h"
#include "Stitch/StitchWidgets.h"

namespace triad::ink
{
namespace
{
using G = juce::Graphics; using P = juce::Point<float>; using R = juce::Rectangle<float>; using C = juce::Colour; using S = juce::String; using Gl = juce::PathStrokeType; using J = juce::Justification;
C white (float a) { return stitch::paper().withAlpha (a); }
float soft (double u) { const float x = juce::jlimit (0.0f, 1.0f, (float) u); return x * x * (3.0f - 2.0f * x); }
float wide (const S& t, const juce::Font& f) { return juce::GlyphArrangement::getStringWidth (f, t); }
void line (G& g, std::initializer_list<P> q, C c, float w) { juce::Path p; bool on = false; for (auto z : q) { if (on) p.lineTo (z); else p.startNewSubPath (z); on = true; } g.setColour (c); g.strokePath (p, Gl (w, Gl::curved, Gl::rounded)); }
void write (G& g, const S& t, float x, float y, float w, const juce::Font& f, C c, J j = J::centredLeft) { if (c.getAlpha() < 2) return; g.setFont (f); g.setColour (c); g.drawText (t, R (j.testFlags (J::horizontallyCentred) ? x - w * 0.5f : j.testFlags (J::right) ? x - w : x, y - 16.0f, w, 32.0f), j, true); }
juce::Font words() { return stitch::body (15.0f, true); } juce::Font small() { return stitch::body (12.5f, true); }
constexpr float rowH = 37.0f, pad = 32.0f, corner = 18.0f;
}
void drawFrame (G& g, R r, C c, float len, float w)
{
    const float k = w * 1.2f; juce::Path p; for (const int x : { 0, 1 }) for (const int y : { 0, 1 }) { const float X = x ? r.getRight() : r.getX(), Y = y ? r.getBottom() : r.getY(), dx = x ? -1.0f : 1.0f, dy = y ? -1.0f : 1.0f; p.startNewSubPath (X + len * dx, Y); p.lineTo (X + k * dx, Y); p.quadraticTo (X, Y, X, Y + k * dy); p.lineTo (X, Y + len * dy); }
    g.setColour (c); g.strokePath (p, Gl (w, Gl::curved, Gl::rounded));
}
void drawShown (G& g, P c, C pen, C light, float k, double time)
{
    G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale (k).translated (c.x, c.y)); const Gl thick (1.7f, Gl::curved, Gl::rounded); const float go = time < 0 ? 0.0f : std::sin ((float) time * juce::MathConstants<float>::twoPi / 2.4f), dots[] { 0.01f, 3.1f };
    const auto bump = [] (float x) { juce::Path p; p.startNewSubPath (x - 8, 7); p.cubicTo (x - 3.6f, 7, x - 4, -6, x, -6); p.cubicTo (x + 4, -6, x + 3.6f, 7, x + 8, 7); return p; };
    g.setColour (pen); g.strokePath (bump (-5 + 4 * go), thick); juce::Path d; thick.createDashedStroke (d, bump (4 + 3 * go), dots, 2); g.setColour (pen.withMultipliedAlpha (0.8f)); g.fillPath (d);
    juce::Path eye; const P o (9, -6); eye.startNewSubPath (o.x - 6, o.y); eye.quadraticTo (o.x, o.y - 6, o.x + 6, o.y); eye.quadraticTo (o.x, o.y + 6, o.x - 6, o.y); g.setColour (juce::Colours::black); g.strokePath (eye, Gl (4)); g.fillPath (eye); g.setColour (light); g.strokePath (eye, Gl (1.5f, Gl::curved)); g.fillEllipse (R (3.2f, 3.2f).withCentre (o));
}
// The little signs (565 to 568, 591, 593), in two lights: the ink, and what matters in them in the lamp's.
void drawSign (G& g, const S& id, P at, C ink, C lamp, float size)
{
    G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale (size).translated (at.x, at.y)); const P c; const auto faint = [&] (float a) { return ink.withMultipliedAlpha (a); };
    const auto hill = [&] (float w, float top, float x, C z) { juce::Path p; for (int i = 0; i <= 30; ++i) { const float q = -1.0f + 2.0f * (float) i / 30.0f; const P a (x + q * w, 5.0f - top * std::pow (juce::jmax (0.0f, std::cos (q * 1.5708f)), 1.3f)); if (i) p.lineTo (a); else p.startNewSubPath (a); } g.setColour (z); g.strokePath (p, Gl (1.7f, Gl::curved, Gl::rounded)); };
    const auto box = [&] (R r, float k, C z, float w) { g.setColour (z); g.drawRoundedRectangle (r, k, w); }; const auto dot = [&] (P p, float s, C z) { g.setColour (z); g.fillEllipse (R (s, s).withCentre (p)); };
    if (id == "copy") { box ({ -9, -9, 13, 14 }, 2.5f, faint (0.5f), 1.6f); g.setColour (juce::Colours::black); g.fillRoundedRectangle ({ -4, -5, 13, 14 }, 2.5f); box ({ -4, -5, 13, 14 }, 2.5f, ink, 1.7f); }
    else if (id == "paste") { box ({ -8, -8, 16, 18 }, 2.5f, ink, 1.7f); g.setColour (lamp); g.fillRoundedRectangle ({ -4, -10.5f, 8, 4.6f }, 1.8f); line (g, { { -4, 0 }, { 4, 0 } }, faint (0.6f), 1.5f); line (g, { { -4, 4.5f }, { 2, 4.5f } }, faint (0.6f), 1.5f); }
    else if (id == "cut") for (int s : { -1, 1 }) { const C z = s > 0 ? lamp : ink; g.setColour (z); g.drawEllipse (R (6.4f, 6.4f).withCentre ({ 5.0f * (float) s, 7 }), 1.7f); line (g, { { 3.4f * (float) s, 4.2f }, { -5.0f * (float) s, -9.5f } }, z, 1.7f); }
    else if (id == "reset") { juce::Path p; p.addCentredArc (0, 1, 8.6f, 8.6f, 0, 0.75f, 5.6f, true); g.setColour (ink); g.strokePath (p, Gl (1.8f, Gl::curved, Gl::rounded)); const P e (8.6f * std::sin (0.75f), 1 - 8.6f * std::cos (0.75f)); line (g, { e + P (-6, -1), e + P (0.5f, 0.3f), e + P (0, -6.4f) }, lamp, 1.7f); }
    else if (id == "trash") { line (g, { { -8, -6 }, { 8, -6 } }, lamp, 1.8f); line (g, { { -3, -6 }, { -2.4f, -9 }, { 2.4f, -9 }, { 3, -6 } }, lamp, 1.5f); line (g, { { -6.2f, -6 }, { -5.2f, 9 }, { 5.2f, 9 }, { 6.2f, -6 } }, ink, 1.8f); for (int s : { -1, 1 }) line (g, { { 2.0f * (float) s, -2 }, { 1.8f * (float) s, 5 } }, faint (0.6f), 1.4f); }
    else if (id == "add") { hill (9, 13, -4, ink); line (g, { { 10, -8 }, { 10, 0 } }, lamp, 1.8f); line (g, { { 6, -4 }, { 14, -4 } }, lamp, 1.8f); }
    else if (id == "remove") { hill (9, 13, -4, faint (0.6f)); line (g, { { 6, -4 }, { 14, -4 } }, lamp, 1.8f); }
    else if (id == "ghost") for (int i = 2; i >= 0; --i) hill (9, 14, -5 + 5.0f * (float) (2 - i), (i == 0 ? lamp : ink).withMultipliedAlpha (i == 0 ? 1.0f : i == 1 ? 0.5f : 0.25f));
    else if (id == "lfo" || id == "addlfo" || id == "removelfo") { const bool more = id != "lfo"; const float x0 = more ? -14.0f : -12.0f, w = more ? 20.0f : 24.0f; juce::Path p; for (int i = 0; i <= 30; ++i) { const float q = (float) i / 30.0f; const P a (x0 + w * q, -7 * std::sin (q * 6.283f)); if (i) p.lineTo (a); else p.startNewSubPath (a); } g.setColour (ink); g.strokePath (p, Gl (1.9f, Gl::curved, Gl::rounded)); if (! more) dot ({ -6, -7 }, 5.6f, lamp); else { line (g, { { 9, -5 }, { 17, -5 } }, lamp, 1.9f); if (id == "addlfo") line (g, { { 13, -9 }, { 13, -1 } }, lamp, 1.9f); } }
    else if (id == "hard" || id == "default" || id == "soft") { const float s = id == "hard" ? 1.2f : id == "default" ? 6.0f : 12.0f; line (g, { { -13, -8 }, { -s, -8 }, { s, 8 }, { 13, 8 } }, ink, 1.9f); }
    else if (id == "fliph" || id == "flipv") { const bool h = id == "fliph"; const auto q = [&] (float x, float y) { return h ? P (x, y) : P (y, x); }; for (int s : { -1, 1 }) { const float f = (float) s; const C z = s > 0 ? lamp : ink; line (g, { q (-9 * f, 4.2f * f), q (9 * f, 4.2f * f) }, z, 1.8f); line (g, { q (5 * f, 4.2f * f - 3.6f), q (9.4f * f, 4.2f * f), q (5 * f, 4.2f * f + 3.6f) }, z, 1.8f); } }
    else if (id == "grid") { for (int i = -1; i <= 1; ++i) line (g, { { 8.0f * (float) i, -9 }, { 8.0f * (float) i, 9 } }, faint (0.45f), 1.4f); line (g, { { -12, 6 }, { 0, -4 }, { 12, 3 } }, ink, 1.7f); dot ({ 0, -4 }, 7, lamp); }
    else if (id == "all") { const float dash[] { 3.0f, 2.6f }; juce::Path b, q; b.addRoundedRectangle (R (24, 18).withCentre (c), 3); Gl (1.4f).createDashedStroke (q, b, dash, 2); g.setColour (faint (0.5f)); g.fillPath (q); for (auto z : { P (-6, 3), P (0, -4), P (6, 2) }) dot (z, 5.4f, lamp); }
    else if (id == "open") { box (R (20, 16).withCentre (c), 3, ink, 1.8f); line (g, { { -10, -2.4f }, { 10, -2.4f } }, lamp, 1.6f); }
    else if (id == "swap") for (int s : { -1, 1 }) { const float f = (float) s, y = 4.6f * f; const C z = s > 0 ? lamp : ink; line (g, { { -9 * f, y }, { 9 * f, y } }, z, 1.8f); line (g, { { 5 * f, y - 3.8f }, { 9.2f * f, y }, { 5 * f, y + 3.8f } }, z, 1.8f); }
    else if (id == "send") { line (g, { { -1, -8 }, { -9, -8 }, { -9, 8 }, { -1, 8 } }, ink, 1.8f); line (g, { { -4, 0 }, { 9, 0 } }, lamp, 1.8f); line (g, { { 5, -3.8f }, { 9.2f, 0 }, { 5, 3.8f } }, lamp, 1.8f); }   // out of here (0.31.0)
    else if (id == "up" || id == "down" || id == "left" || id == "right") { const bool side = id == "left" || id == "right"; const float f = id == "up" || id == "left" ? 1.0f : -1.0f; const auto q = [&] (float x, float y) { return side ? P (y, x) : P (x, y); }; line (g, { q (0, 8 * f), q (0, -8 * f) }, ink, 1.8f); line (g, { q (-5.6f, -2.6f * f), q (0, -8.4f * f), q (5.6f, -2.6f * f) }, lamp, 1.8f); }
    else if (id == "power") { juce::Path p; p.addCentredArc (0, 0.6f, 8.2f, 8.2f, 0, 0.62f, 5.66f, true); g.setColour (ink); g.strokePath (p, Gl (1.8f, Gl::curved, Gl::rounded)); line (g, { { 0, -9.4f }, { 0, -1.4f } }, lamp, 1.9f); }
    else if (id == "heart" || id == "hearted") { juce::Path p; p.startNewSubPath (0, 8.6f); p.cubicTo (-14, -1, -8, -11, 0, -4.4f); p.cubicTo (8, -11, 14, -1, 0, 8.6f); g.setColour (id == "hearted" ? C (0xffe0574f).withMultipliedAlpha (lamp.getFloatAlpha()) : lamp); if (id == "hearted") g.fillPath (p); else g.strokePath (p, Gl (1.8f, Gl::curved, Gl::rounded)); }
    else if (id == "bend") { const P a[] { { -14, 7 }, { -4, -8 }, { 5, 6 }, { 14, -5 } }; line (g, { a[0], a[1], a[2], a[3] }, ink, 1.8f); for (int i = 0; i < 4; ++i) dot (a[i], i == 1 ? 6.4f : 4.2f, i == 1 ? lamp : ink); }
    else if (id == "newfolder") { juce::Path p; p.startNewSubPath (-10, 7); p.lineTo (-10, -7); p.lineTo (-3, -7); p.lineTo (-1, -4); p.lineTo (10, -4); p.lineTo (10, 7); p.closeSubPath(); g.setColour (ink); g.strokePath (p, Gl (1.8f, Gl::curved, Gl::rounded)); line (g, { { -3, 1.7f }, { 3, 1.7f } }, lamp, 1.7f); line (g, { { 0, -1.3f }, { 0, 4.7f } }, lamp, 1.7f); }
    else if (id == "folder") { juce::Path p; p.startNewSubPath (-10, 7); p.lineTo (-10, -7); p.lineTo (-3, -7); p.lineTo (-1, -4); p.lineTo (10, -4); p.lineTo (10, 7); p.closeSubPath(); g.setColour (ink); g.strokePath (p, Gl (1.8f, Gl::curved, Gl::rounded)); line (g, { { -10, -0.5f }, { 10, -0.5f } }, lamp, 1.5f); }
    else if (id == "save") { box (R (17, 17).withCentre (c), 3, ink, 1.8f); g.setColour (lamp); g.fillRoundedRectangle (R (8.4f, 4.6f).withCentre ({ 0, -5 }), 1); box (R (9, 6).withCentre ({ 0, 4.6f }), 1, faint (0.7f), 1.4f); }
    else if (id == "pencil") { G::ScopedSaveState k (g); g.addTransform (juce::AffineTransform::rotation (0.785f)); box ({ -3.2f, -10, 6.4f, 14 }, 1.5f, ink, 1.7f); line (g, { { -3.2f, 4 }, { 0, 10 }, { 3.2f, 4 } }, lamp, 1.7f); }
    else if (id == "plus") { line (g, { { -7, 0 }, { 7, 0 } }, lamp, 1.9f); line (g, { { 0, -7 }, { 0, 7 } }, lamp, 1.9f); }
    else if (id == "again") { juce::Path p; for (int s : { 0, 1 }) p.addCentredArc (0, 0, 8.2f, 8.2f, 0, 0.35f + 3.1416f * (float) s, 2.7f + 3.1416f * (float) s, true); g.setColour (ink); g.strokePath (p, Gl (1.8f, Gl::curved, Gl::rounded)); for (int s : { 0, 1 }) { const float a = 2.7f + 3.1416f * (float) s; const P e (8.2f * std::sin (a), -8.2f * std::cos (a)); const float f = s ? -1.0f : 1.0f; line (g, { e + P (5 * f, -1.6f * f), e, e + P (0.6f * f, -5.4f * f) }, lamp, 1.7f); } }
    else if (id == "link") for (int s : { -1, 1 }) box (R (13, 8).withCentre ({ 4.6f * (float) s, 0 }), 4, s > 0 ? lamp : ink, 1.8f);
    else if (id == "ghostrec") { for (int i = 2; i >= 0; --i) hill (9, 14, -5 + 5.0f * (float) (2 - i), (i == 0 ? lamp : ink).withMultipliedAlpha (i == 0 ? 1.0f : i == 1 ? 0.5f : 0.25f)); g.setColour (C (0xffe5564f).withMultipliedAlpha (ink.getFloatAlpha())); g.fillEllipse (R (5.6f, 5.6f).withCentre ({ 13, -9 })); }
    else if (id == "triplet") { for (int i = -1; i <= 1; ++i) dot ({ 6.0f * (float) i, 5 }, 4.6f, ink); juce::Path p; p.addCentredArc (0, 2, 9, 9, 0, -0.9f, 0.9f, true); g.setColour (lamp); g.strokePath (p, Gl (1.6f, Gl::curved, Gl::rounded)); }
}
std::function<void (juce::Graphics&, juce::Rectangle<float>, const juce::String&, juce::Colour)>& effectIcon() { static std::function<void (juce::Graphics&, juce::Rectangle<float>, const juce::String&, juce::Colour)> f; return f; }
std::function<juce::String (const juce::String&, const juce::String&)>& effectOfHook() { static std::function<juce::String (const juce::String&, const juce::String&)> f; return f; }
S signFor (const S& word)
{
    const auto w = word.toLowerCase(); static const std::pair<const char*, const char*> known[] { { "copy", "copy" }, { "cut", "cut" }, { "paste", "paste" }, { "reset", "reset" }, { "rename", "pencil" }, { "remove band", "remove" }, { "remove lfo", "removelfo" }, { "remove", "trash" }, { "delete", "trash" }, { "show", "folder" }, { "save", "save" }, { "load", "folder" }, { "edit", "bend" }, { "add an lfo", "addlfo" }, { "add a band", "add" }, { "add", "plus" }, { "move up", "up" }, { "move down", "down" }, { "move effects to band", "right" }, { "bypass", "power" }, { "enable", "power" }, { "open", "open" }, { "replace", "swap" }, { "hide", "power" }, { "forget", "reset" }, { "choose", "folder" }, { "rescan", "again" }, { "link", "link" }, { "your own", "folder" }, { "the length and grid", "grid" } };
    for (const auto& k : known) if (w.startsWith (k.first)) return k.second; return {};
}
// A menu made for JUCE's own windows: its first title is the title, lines and other titles begin a group, and beside each other when there are many.
Sheet sheetOf (const juce::PopupMenu& menu)
{
    Sheet s; s.parts.push_back ({}); bool any = false; int total = 0;
    for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
    {
        const auto& i = it.getItem(); if (i.isSectionHeader) { const auto t = i.text.trim(); const S plain = t == t.toUpperCase() ? t.substring (0, 1) + t.substring (1).toLowerCase() : t; if (! any && s.title.isEmpty()) s.title = plain; else { if (! s.parts.back().entries.empty()) s.parts.push_back ({}); s.parts.back().heading = plain; } continue; }
        if (i.isSeparator) { if (! s.parts.back().entries.empty()) s.parts.push_back ({}); continue; } if (i.customComponent != nullptr && i.text.isEmpty()) continue;
        Entry e; e.id = i.itemID; e.word = i.text.trim(); while (e.word.isNotEmpty() && (juce::juce_wchar) e.word[0] >= 0xe000 && (juce::juce_wchar) e.word[0] < 0xf8ff) e.word = e.word.substring (1); if (const int br = e.word.lastIndexOf (" ("); br > 0 && e.word.endsWithChar (')') && i.shortcutKeyDescription.isEmpty()) { e.note = e.word.substring (br + 2).dropLastCharacters (1).trim(); e.word = e.word.substring (0, br).trim(); } else e.note = i.shortcutKeyDescription.trim();
        e.word = e.word.trimCharactersAtEnd (".").trim(); e.can = i.isEnabled; e.lit = i.isTicked; e.sign = signFor (e.word); if (i.colour != juce::Colour()) e.colour = i.colour; if (i.subMenu != nullptr) { e.more = std::make_shared<Sheet> (sheetOf (*i.subMenu)); if (e.more->title.isEmpty()) e.more->title = e.word; } s.parts.back().entries.push_back (std::move (e)); any = true; ++total;
    }
    if (s.parts.back().entries.empty()) s.parts.pop_back(); if (total > 9 && s.parts.size() > 1) { int left = 0; for (auto& p : s.parts) { p.column = left >= (total + 1) / 2 ? 1 : 0; left += (int) p.entries.size(); } } return s;
}
namespace
{
class Overlay final : public juce::Component, private juce::Timer, private juce::ComponentListener
{
public:
    Overlay (juce::Component& on, Sheet s, R from_, std::function<void (int)> d) : page (on), anchor (from_), done (std::move (d)) { setWantsKeyboardFocus (true); setTitle ("Menu"); page.addComponentListener (this); page.addAndMakeVisible (this); setBounds (page.getLocalBounds()); toFront (false); stitch::setSurface (*this, juce::Colours::black); use (std::move (s)); last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); }
    ~Overlay() override { stopTimer(); page.removeComponentListener (this); if (sheet.body != nullptr) removeChildComponent (sheet.body.get()); }
    void finish (int id) { if (closing) return; closing = true; setInterceptsMouseClicks (false, false); auto d = std::move (done); done = nullptr; startTimerHz (60); juce::Component::SafePointer<Overlay> safe (this); if (d) d (id); juce::ignoreUnused (safe); }
    bool isClosing() const { return closing; }
    bool pick (int id) { for (size_t i = 0; i < cells.size(); ++i) if (cells[i].entry->id == id && cells[i].entry->can) { press ((int) i); return true; } for (const auto& c : cells) if (c.entry->more != nullptr && holds (*c.entry->more, id)) { finish (id); return true; } return false; }
    R where (int id) const { for (const auto& c : cells) if (c.entry->id == id) return c.area.translated (box.getX(), box.getY()); return {}; }
    R where (const juce::String& name) const { for (const auto& c : cells) if (c.entry->word == name) return c.area.translated (box.getX(), box.getY()); return {}; }
    R sheetBox() const { return box; }
    void settleNow() { t = 9.0; if (sheet.body != nullptr) sheet.body->setAlpha (1.0f); for (size_t i = 0; i < glow.size(); ++i) glow[i] = 0.0f; repaint(); }
    void paint (G& g) override
    {
        if (sheet.small) { paintSmall (g); return; }
        const float op = soft (t / 0.16) * (1.0f - soft (gone)); if (op < 0.004f) return; g.fillAll (juce::Colours::black.withAlpha (0.74f * op)); g.setColour (juce::Colours::black.withAlpha (op)); g.fillRoundedRectangle (box, corner);
        const auto in = [&] (double i) { return juce::jlimit (0.0f, 1.0f, (float) ((t - 0.04 - 0.020 * i) / 0.24)) * (1.0f - soft (gone)); }; const C lamp = lampOf(); G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale (scale).translated (box.getX(), box.getY())); const float W = size.x; double n = 0;
        if (titleHigh > 0.0f) { float x = pad; if (sheet.effect.isNotEmpty() && effectIcon()) { effectIcon() (g, R (30, 30).withCentre ({ x + 15, 44 }), sheet.effect, lamp.withMultipliedAlpha (in (0))); x += 42; } if (back.size() > 0) { line (g, { { x + 7, 36 }, { x, 44 }, { x + 7, 52 } }, white ((0.6f + 0.4f * backLit) * in (0)), 2.0f); x += 24; } write (g, sheet.title, x, 43, W - x - 20, stitch::light (25.0f), (sheet.tint.isTransparent() ? white (0.96f) : sheet.tint).withMultipliedAlpha (in (0))); if (sheet.side.isNotEmpty()) write (g, sheet.side, W - pad, 44, 240, stitch::body (13.0f, true), white (0.50f * in (0)), J::centredRight); n = 1; }
        for (const auto& h : heads) write (g, h.word, h.at.x, h.at.y, W - h.at.x, small(), white (0.42f * in (n + h.order))); for (const float y : rules) { g.setColour (white (0.08f * in (n + 2))); g.fillRect (R (pad, y, W - 2 * pad, 1)); }
        for (size_t i = 0; i < cells.size(); ++i)
        {
            const auto& c = cells[i]; const auto& e = *c.entry; const float a = in (n + c.order) * (e.can ? 1.0f : 0.27f), o = glow[i]; if (a < 0.004f) continue; const auto r = c.area; const C own = e.colour.isTransparent() ? lamp : e.colour, ink = (e.lit ? own : white (0.88f + 0.12f * o).interpolatedWith (own, 0.0f)).withMultipliedAlpha (a), lit = (e.can ? own : white (0.9f)).withMultipliedAlpha (a); const double since = (int) i == over && e.can ? (juce::Time::getMillisecondCounterHiRes() - overSince) * 0.001 : -1.0;
            const auto sign = [&] (P at, float k) { if (e.draw) { G::ScopedSaveState s (g); e.draw (g, at, ink, lit, since); } else if (e.sign.isNotEmpty()) drawSign (g, e.sign, at, ink, lit, k * (1.0f + 0.07f * o)); };
            const auto arrow = [&] (float x, float y) { line (g, { { x - 6, y - 4.5f }, { x - 1.5f, y }, { x - 6, y + 4.5f } }, white ((0.35f + 0.5f * o) * a), 1.7f); };
            switch (c.kind)
            {
                case Part::list:
                {
                    if (o > 0.01f && e.can) { g.setColour (white (0.055f * o * a)); g.fillRoundedRectangle (r.expanded (9.0f, -3.0f), 9.0f); } const float y = r.getCentreY(); float x = r.getX(); if (c.signs) { sign ({ x + 13, y }, 0.86f); x += 39; } const auto f = words(); const float w = wide (e.word, f), right = r.getRight() - (e.more != nullptr ? 14.0f : 0.0f); write (g, e.word, x, y, right - x, f, ink); if (e.lit) drawFrame (g, { x - 8.0f, y - 11.5f, w + 16.0f, 23.0f }, own.withMultipliedAlpha (a), 5.5f, 1.8f); if (e.note.isNotEmpty()) { const float left = x + w + 14; if (left < right - 12) write (g, e.note, right, y, right - left, small(), white ((0.40f + 0.25f * o) * a), J::centredRight); } if (e.more != nullptr) arrow (r.getRight(), y); break;
                }
                case Part::large: { const float big = e.lit ? 25.0f : 18.0f; const C z = e.lit ? (e.colour.isTransparent() ? own : e.colour) : white (0.66f + 0.34f * o); float x = r.getX(); if (e.sign.isNotEmpty() || e.draw) { sign ({ x + 13, r.getCentreY() }, 0.86f); x += 39; } write (g, e.word, x, r.getCentreY(), r.getRight() - x, stitch::light (big), z.withMultipliedAlpha (a)); if (e.note.isNotEmpty()) write (g, e.note, r.getRight(), r.getCentreY(), 200, small(), white (0.42f * a), J::centredRight); break; }
                case Part::signs: { const P at (r.getCentreX(), r.getY() + 20); sign (at, 1.0f); write (g, e.word, at.x, r.getY() + 49, r.getWidth(), small(), (e.lit ? own : white (0.80f + 0.20f * o)).withMultipliedAlpha (a), J::centred); break; }
                case Part::table: { const auto f = stitch::body (16.0f, true); write (g, e.word, r.getCentreX(), r.getCentreY(), r.getWidth(), f, (e.lit ? own : white (0.82f + 0.18f * o)).withMultipliedAlpha (a), J::centred); if (e.lit) drawFrame (g, r.withSizeKeepingCentre (wide (e.word, f) + 18.0f, 25.0f), own.withMultipliedAlpha (a), 5.5f, 1.8f); break; }
                case Part::tiles: { const C z = (e.lit ? own : white (0.62f + 0.38f * o)).withMultipliedAlpha (a); if (e.draw) { G::ScopedSaveState s (g); e.draw (g, { r.getCentreX(), r.getY() + 34.0f }, z, lit, since); } write (g, e.word, r.getX() + 14, r.getBottom() - 19, 60, stitch::body (14.0f, true), z); if (e.sign.isNotEmpty()) drawSign (g, e.sign, { r.getRight() - 22, r.getBottom() - 19 }, z, lit, 0.62f); if (e.lit) drawFrame (g, r.reduced (4.0f), own.withMultipliedAlpha (a), 9.0f, 2.0f); break; }
                case Part::tall: { const float x = r.getX() + 48; sign ({ r.getX() + 18, r.getCentreY() }, 1.0f); write (g, e.word, x, r.getCentreY() - (e.note.isNotEmpty() ? 11.0f : 0.0f), r.getRight() - x, stitch::body (16.5f, true), ink); if (e.note.isNotEmpty()) write (g, e.note, x, r.getCentreY() + 11.0f, r.getRight() - x, stitch::body (13.0f, true), white ((0.50f + 0.2f * o) * a)); break; }
                case Part::words: { const auto f = words(); write (g, e.word, r.getCentreX(), r.getCentreY(), r.getWidth() + 8, f, (e.lit ? own : white (0.74f + 0.26f * o)).withMultipliedAlpha (a), J::centred); if (e.lit) drawFrame (g, r.reduced (1.0f, 6.0f), own.withMultipliedAlpha (a), 5.5f, 1.8f); break; }
                case Part::across: { const float y = r.getCentreY(); sign ({ r.getX() + 14, y }, 1.0f); const auto f = words(); write (g, e.word, r.getX() + 42, y, r.getWidth() - 42, f, ink); if (e.lit) drawFrame (g, { r.getX() + 34.0f, y - 11.5f, wide (e.word, f) + 16.0f, 23.0f }, own.withMultipliedAlpha (a), 5.5f, 1.8f); if (e.note.isNotEmpty()) write (g, e.note, r.getX() + 42 + wide (e.word, f) + (e.lit ? 15.0f : 9.0f), y, 120, small(), white (0.42f * a)); break; }
            }
        }
    }
    // The small one (704, 712): all of it at once, on black with a soft edge.
    void paintSmall (G& g)
    {
        const float op = soft (t / 0.12) * (1.0f - soft (gone)); if (op < 0.004f) return; if (! shade.isValid() || shadeFor != box) { shadeFor = box; const auto r = box.expanded (34.0f).toNearestInt(); shade = juce::Image (juce::Image::ARGB, juce::jmax (1, r.getWidth()), juce::jmax (1, r.getHeight()), true); G q (shade); juce::DropShadow (juce::Colours::black.withAlpha (0.8f), 20, { 0, 4 }).drawForRectangle (q, box.toNearestInt() - r.getPosition()); }
        g.setOpacity (op); g.drawImageAt (shade, juce::roundToInt (box.getX() - 34.0f), juce::roundToInt (box.getY() - 34.0f)); g.setColour (juce::Colours::black.withAlpha (op)); g.fillRoundedRectangle (box, 12.0f); if (sheet.edge) { g.setColour (white (0.14f * op)); g.drawRoundedRectangle (box, 12.0f, 1.0f); } const C lamp = lampOf(); G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale (scale).translated (box.getX(), box.getY())); const float W = size.x;
        if (titleHigh > 0.0f) { write (g, sheet.title, 18, 24, W - 36, stitch::light (21.0f), (sheet.tint.isTransparent() ? white (0.96f) : sheet.tint).withMultipliedAlpha (op)); if (sheet.side.isNotEmpty()) write (g, sheet.side, W - 18, 25, 200, stitch::body (11.0f, true), white (0.50f * op), J::centredRight); }
        for (const float y : rules) { g.setColour (white (0.10f * op)); g.fillRect (R (18, y, W - 36, 1)); } for (const auto& h : heads) write (g, h.word, h.at.x, h.at.y, 120, stitch::body (11.0f, true), white (0.45f * op));
        for (size_t i = 0; i < cells.size(); ++i)
        {
            const auto& c = cells[i]; const auto& e = *c.entry; const float o = glow[i], a = op * (e.can ? 1.0f : 0.28f); const auto r = c.area; const C own = e.colour.isTransparent() ? lamp : e.colour, ink = white (0.92f).withMultipliedAlpha (a), lit = (e.can ? own : white (0.92f)).withMultipliedAlpha (a); const double now = juce::Time::getMillisecondCounterHiRes(), since = (int) i == over && e.can ? (now - overSince) * 0.001 : -1.0;
            const auto sign = [&] (P at, float k) { if (e.draw) { G::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::scale (k, k, at.x, at.y)); e.draw (g, at, ink, lit, e.flip && e.lit ? now * 0.001 : since); } else if (e.sign.isNotEmpty()) drawSign (g, e.sign, at, ink, lit, k); };
            if (o > 0.01f && e.can && c.kind != Part::words) { g.setColour (white (0.085f * o * a)); g.fillRoundedRectangle (c.kind == Part::signs ? r.reduced (2.0f, 1.0f) : r.expanded (6.0f, 0.0f), c.kind == Part::signs ? 9.0f : 8.0f); }
            if (c.kind == Part::signs) { sign ({ r.getCentreX(), r.getY() + 21.0f }, 0.92f); write (g, e.word, r.getCentreX(), r.getY() + 42.0f, r.getWidth() + 6, stitch::body (10.0f, true), (e.lit ? own : white (0.80f + 0.20f * o)).withMultipliedAlpha (a), J::centred); }
            else if (c.kind == Part::words) { const auto f = stitch::body (12.5f, true); write (g, e.word, r.getCentreX(), r.getCentreY(), r.getWidth() + 8, f, (e.lit ? own : white (0.78f + 0.22f * o)).withMultipliedAlpha (a), J::centred); if (e.lit) drawFrame (g, r.withSizeKeepingCentre (wide (e.word, f) + 12.0f, 21.0f), own.withMultipliedAlpha (a), 5.5f, 1.7f); }
            else { const float y = r.getCentreY(); if (c.signs) sign ({ r.getX() + 14.0f, y - 1.0f }, 0.85f); write (g, e.word, r.getX() + (c.signs ? 38.0f : 0.0f), y, r.getWidth(), stitch::body (13.0f, true), white (0.94f).withMultipliedAlpha (a)); if (e.flip || e.note.isNotEmpty()) write (g, e.flip ? S (e.lit ? "On" : "Off") : e.note, r.getRight() - 2.0f, y, 120, stitch::body (12.5f, true), (e.flip && e.lit ? own : white (0.50f)).withMultipliedAlpha (a), J::centredRight); }
        }
    }
    void mouseMove (const juce::MouseEvent& e) override { hoverAt (e.position); }
    void mouseDrag (const juce::MouseEvent& e) override { hoverAt (e.position); }
    void mouseExit (const juce::MouseEvent&) override { hover (-1); }
    void mouseDown (const juce::MouseEvent& e) override { down = true; if (! box.contains (e.position)) finish (0); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (closing || ! down) return; down = false; if (! box.contains (e.position)) return; if (! back.empty() && inside (e.position).y < 66 && inside (e.position).x < 200) { auto s = std::move (back.back()); back.pop_back(); use (std::move (s)); return; }
        if (const int i = at (e.position); i >= 0) press (i);
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}   // (what lies under it stays as it is)
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { finish (0); return true; } return false; }
    void parentSizeChanged() override { setBounds (page.getLocalBounds()); place(); }
private:
    struct Cell { R area; const Entry* entry; Part::Kind kind; bool signs; double order; };
    struct Head { S word; P at; double order; };
    static bool holds (const Sheet& s, int id) { for (const auto& p : s.parts) for (const auto& e : p.entries) if ((e.id == id && e.can) || (e.more != nullptr && holds (*e.more, id))) return true; return false; }
    C lampOf() const { return sheet.lamp.isTransparent() ? stitch::menuLit (triad::stitch::menuInk()).brighter (0.05f) : sheet.lamp; }
    void use (Sheet s)
    {
        if (sheet.body != nullptr) removeChildComponent (sheet.body.get()); sheet = std::move (s); if (sheet.lamp.isTransparent() && ! back.empty()) sheet.lamp = back.front().lamp; if (t > 0.0) t = 0.10; layout(); over = -1; if (sheet.body != nullptr) addAndMakeVisible (*sheet.body); place();
    }
    void layoutSmall()
    {
        cells.clear(); heads.clear(); rules.clear(); titleHigh = sheet.title.isNotEmpty() ? 40.0f : 0.0f; const auto word = stitch::body (13.0f, true), pickable = stitch::body (12.5f, true), quiet = stitch::body (11.0f, true); constexpr float gap = 18.0f;
        const auto lineOf = [&] (const Part& p) { float w = p.heading.isNotEmpty() ? wide (p.heading, quiet) + 14.0f : 0.0f; for (const auto& e : p.entries) w += wide (e.word, pickable) + gap; return w - gap; }; const auto signsIn = [] (const Part& p) { return std::any_of (p.entries.begin(), p.entries.end(), [] (const Entry& e) { return e.sign.isNotEmpty() || e.draw; }); };
        float W = sheet.title.isNotEmpty() ? wide (sheet.title, stitch::light (21.0f)) + wide (sheet.side, quiet) + 60.0f : 60.0f, before = 0.0f; for (const auto& p : sheet.parts) { if (p.kind == Part::signs) W = juce::jmax (W, (float) p.each * sheet.cell + 12.0f); else if (p.kind == Part::words) { const float w = lineOf (p); if (p.column == 1) W = juce::jmax (W, before + w + 40.0f + 34.0f); else W = juce::jmax (W, w + 40.0f); before = w; } else for (const auto& e : p.entries) W = juce::jmax (W, 36.0f + (signsIn (p) ? 38.0f : 0.0f) + wide (e.word, word) + (e.flip ? 46.0f : e.note.isNotEmpty() ? 20.0f + wide (e.note, pickable) : 0.0f)); }
        float y = titleHigh > 0 ? titleHigh : 3.0f; if (sheet.body != nullptr) { W = juce::jmax (W, (float) sheet.bodySize.x + 36.0f); y += 4.0f; bodyAt = { 18.0f, y }; y += (float) sheet.bodySize.y; } float wordsAt = y; for (const auto& p : sheet.parts)
        {
            if (p.rule) { rules.push_back (y + 8.0f); y += 14.0f; } const bool sg = signsIn (p); const int count = (int) p.entries.size();
            if (p.kind == Part::signs) { const float side = (W - (float) p.each * sheet.cell) * 0.5f; for (int i = 0; i < count; ++i) cells.push_back ({ { side + sheet.cell * (float) (i % p.each), y + 50.0f * (float) (i / p.each), sheet.cell, 50.0f }, &p.entries[(size_t) i], p.kind, true, 0.0 }); y += 50.0f * (float) ((count + p.each - 1) / juce::jmax (1, p.each)); }
            else if (p.kind == Part::words) { const bool right = p.column == 1; if (! right) wordsAt = y; float x = right ? W - 20.0f - lineOf (p) : 20.0f; if (p.heading.isNotEmpty()) { heads.push_back ({ p.heading, { x, wordsAt + 14.0f }, 0.0 }); x += wide (p.heading, quiet) + 14.0f; } for (const auto& e : p.entries) { const float w = wide (e.word, pickable); cells.push_back ({ { x - gap * 0.5f, wordsAt, w + gap, 28.0f }, &e, p.kind, false, 0.0 }); x += w + gap; } if (! right) y += 28.0f; }
            else { for (const auto& e : p.entries) { cells.push_back ({ { 18.0f, y, W - 36.0f, 26.0f }, &e, Part::list, sg, 0.0 }); y += 26.0f; } }
        }
        size = { W, y + 5.0f }; glow.assign (cells.size(), 0.0f); shade = {};
    }
    // Where everything stands, in the sheet's own measure.
    void layout()
    {
        if (sheet.small) { layoutSmall(); return; }
        cells.clear(); heads.clear(); rules.clear(); const auto f = words(), sm = small(); titleHigh = sheet.title.isNotEmpty() ? 62.0f : 0.0f; float need[3] { 0, 0, 0 };
        const auto signsIn = [] (const Part& p) { return std::any_of (p.entries.begin(), p.entries.end(), [] (const Entry& e) { return e.sign.isNotEmpty() || e.draw; }); };
        const auto rowWide = [&] (const Part& p, const Entry& e) { return (signsIn (p) ? 39.0f : 0.0f) + wide (e.word, p.kind == Part::large ? stitch::light (e.lit ? 25.0f : 18.0f) : f) + (e.note.isNotEmpty() ? 18.0f + wide (e.note, sm) : 0.0f) + (e.more != nullptr ? 22.0f : 0.0f) + 4.0f; };
        const int rowsMost = juce::jmax (6, (int) (((float) getHeight() - 40.0f - titleHigh) / rowH) - 1);   // (more than fit under each other stand beside each other)
        const auto columnsOf = [&] (const Part& p) { return p.kind == Part::list || p.kind == Part::large ? juce::jmax (1, ((int) p.entries.size() + rowsMost - 1) / rowsMost) : 1; };
        bool two = false; for (const auto& p : sheet.parts) { float w = p.heading.isNotEmpty() ? wide (p.heading, sm) : 0.0f; if (p.kind == Part::list || p.kind == Part::large) { float one = 0; for (const auto& e : p.entries) one = juce::jmax (one, rowWide (p, e)); w = juce::jmax (w, one * (float) columnsOf (p) + 26.0f * (float) (columnsOf (p) - 1)); } else if (p.kind == Part::signs) { float one = 0; for (const auto& e : p.entries) one = juce::jmax (one, wide (e.word, sm)); w = juce::jmax (w, (float) p.each * juce::jmax (84.0f, one + 18.0f)); } else if (p.kind == Part::across) { float one = 0; for (const auto& e : p.entries) one = juce::jmax (one, 42 + wide (e.word, f) + (e.note.isNotEmpty() ? 9 + wide (e.note, sm) : 0.0f) + 26.0f); w = juce::jmax (w, one * (float) juce::jmin (p.each, (int) p.entries.size())); } else if (p.kind == Part::table) w = juce::jmax (w, 122.0f * (float) p.each); else if (p.kind == Part::tiles) w = juce::jmax (w, 150.0f * (float) p.each); else if (p.kind == Part::tall) for (const auto& e : p.entries) w = juce::jmax (w, 52 + wide (e.word, stitch::body (16.5f, true)), 52 + wide (e.note, stitch::body (13.0f, true))); else { float line_ = p.heading.isNotEmpty() ? juce::jmax (54.0f, wide (p.heading, sm) + 18.0f) : 0.0f; for (const auto& e : p.entries) line_ += juce::jmax (34.0f, wide (e.word, f) + 18.0f) + 8.0f; w = juce::jmax (w, juce::jmin (line_ - 14.0f, 520.0f)); } const int c = juce::jlimit (0, 2, p.column); need[c] = juce::jmax (need[c], w); two = two || c == 1; }
        float inner = juce::jmax (two ? need[0] + need[1] + 44.0f : need[0], need[2]); inner = juce::jmax (inner, 130.0f, (float) sheet.bodySize.x, (sheet.title.isNotEmpty() ? wide (sheet.title, stitch::light (25.0f)) + (sheet.effect.isNotEmpty() ? 42.0f : 0.0f) + (back.empty() ? 0.0f : 24.0f) + (sheet.side.isNotEmpty() ? 26.0f + wide (sheet.side, stitch::body (13.0f, true)) : 0.0f) + 6.0f : 0.0f)); if (sheet.width > 0) inner = juce::jmax (inner, sheet.width - 2 * pad);
        const float gap = 44.0f, left = two ? juce::jmax (need[0], juce::jmin ((inner - gap) * 0.5f, inner - gap - need[1])) : inner, right = two ? inner - left - gap : 0.0f; float y[3]; y[0] = y[1] = titleHigh > 0 ? titleHigh + 18.0f : 26.0f; double order[3] { 0, 1.5, 0 };
        const auto put = [&] (const Part& p, float x, float w, float& Y, double& n)
        {
            if (p.rule) { rules.push_back (Y + 2.0f); Y += 16.0f; } const bool lineHead = p.kind == Part::words && p.heading.isNotEmpty(); if (p.heading.isNotEmpty() && ! lineHead) { heads.push_back ({ p.heading, { x, Y + 8.0f }, n }); Y += 25.0f; n += 0.5; } const bool sg = signsIn (p); const int count = (int) p.entries.size();
            if (p.kind == Part::list || p.kind == Part::large) { const int cols = columnsOf (p), rows = (count + cols - 1) / juce::jmax (1, cols); const float cw = (w - 26.0f * (float) (cols - 1)) / (float) cols, h = p.kind == Part::large ? 40.0f : rowH; for (int i = 0; i < count; ++i) cells.push_back ({ { x + (cw + 26.0f) * (float) (i / juce::jmax (1, rows)), Y + h * (float) (i % juce::jmax (1, rows)), cw, h }, &p.entries[(size_t) i], p.kind, sg, n + (double) (i % juce::jmax (1, rows)) + 0.5 * (double) (i / juce::jmax (1, rows)) }); Y += h * (float) rows; n += rows; }
            else if (p.kind == Part::table || p.kind == Part::tiles) { const bool t = p.kind == Part::table; const float cw = w / (float) p.each, h = t ? 34.0f : 92.0f; if (! p.heads.isEmpty()) { for (int i = 0; i < p.heads.size(); ++i) heads.push_back ({ p.heads[i], { x + cw * ((float) i + 0.5f) - 0.5f * wide (p.heads[i], sm), Y + 8.0f }, n }); Y += 30.0f; } for (int i = 0; i < count; ++i) if (p.entries[(size_t) i].word.isNotEmpty()) cells.push_back ({ { x + cw * (float) (i % p.each), Y + h * (float) (i / p.each), cw, h }, &p.entries[(size_t) i], p.kind, false, n + (double) (i / p.each) + 0.3 * (double) (i % p.each) }); Y += h * (float) ((count + p.each - 1) / p.each); n += count / p.each; }
            else if (p.kind == Part::tall) { for (int i = 0; i < count; ++i) cells.push_back ({ { x, Y + 54.0f * (float) i, w, 54.0f }, &p.entries[(size_t) i], p.kind, true, n + i }); Y += 54.0f * (float) count; n += count; }
            else if (p.kind == Part::signs) { const float cw = w / (float) p.each; for (int i = 0; i < count; ++i) cells.push_back ({ { x + cw * (float) (i % p.each), Y + 70.0f * (float) (i / p.each), cw, 66.0f }, &p.entries[(size_t) i], p.kind, true, n + 0.5 * i }); Y += 70.0f * (float) ((count + p.each - 1) / p.each); n += count * 0.5; }
            else if (p.kind == Part::across) { const float cw = w / (float) juce::jmin (p.each, count); const bool halves = two && p.each == 2 && p.column == 2; for (int i = 0; i < count; ++i) cells.push_back ({ { x + (halves ? left + gap : cw) * (float) (i % p.each), Y + rowH * (float) (i / p.each), cw - 10.0f, rowH }, &p.entries[(size_t) i], p.kind, true, n + 0.5 * i }); Y += rowH * (float) ((count + p.each - 1) / p.each); n += count * 0.5; }
            else { float X = x; if (lineHead) { heads.push_back ({ p.heading, { x, Y + 17.0f }, n }); X += juce::jmax (54.0f, wide (p.heading, sm) + 18.0f); } const float X0 = X; for (int i = 0; i < count; ++i) { const float cw = juce::jmax (34.0f, wide (p.entries[(size_t) i].word, f) + 18.0f); if (X + cw > x + w + 6.0f && X > X0) { X = X0; Y += 35.0f; } cells.push_back ({ { X - 9.0f, Y, cw, 34.0f }, &p.entries[(size_t) i], p.kind, false, n + 0.35 * i }); X += cw + 8.0f; } Y += 35.0f; n += count * 0.35; }
        };
        bool begun[3] { false, false, false }; for (const auto& p : sheet.parts) { const int c = juce::jlimit (0, 2, p.column); if (c == 2) continue; if (begun[c]) y[c] += 14.0f; begun[c] = true; put (p, c == 0 ? pad : pad + left + gap, c == 0 ? left : right, y[c], order[c]); }
        y[2] = juce::jmax (y[0], begun[1] ? y[1] : 0.0f); if (sheet.body != nullptr) { bodyAt = { pad, y[2] }; y[2] += (float) sheet.bodySize.y; begun[0] = true; } order[2] = juce::jmax (order[0], order[1]); for (const auto& p : sheet.parts) if (p.column >= 2) { if (begun[0] || begun[2]) y[2] += 14.0f; begun[2] = true; put (p, pad, inner, y[2], order[2]); }
        size = { inner + 2 * pad, y[2] + sheet.foot }; glow.assign (cells.size(), 0.0f);
    }
    void place()
    {
        const auto r = getLocalBounds().toFloat().reduced (8.0f); if (r.isEmpty()) return; scale = juce::jmin (1.0f, r.getWidth() / juce::jmax (1.0f, size.x), r.getHeight() / juce::jmax (1.0f, size.y)); const float w = size.x * scale, h = size.y * scale; const bool point = anchor.isEmpty(); float x = point ? anchor.getX() + 4.0f : anchor.getX() - 22.0f, y = point ? anchor.getY() + 4.0f : anchor.getBottom() + 4.0f;
        if (! point && y + h > r.getBottom() && anchor.getY() - 4.0f - h >= r.getY()) y = anchor.getY() - 4.0f - h; if (centre) { x = r.getCentreX() - w * 0.5f; y = r.getCentreY() - h * 0.5f; } box = { juce::jlimit (r.getX(), juce::jmax (r.getX(), r.getRight() - w), x), juce::jlimit (r.getY(), juce::jmax (r.getY(), r.getBottom() - h), y), w, h };
        if (sheet.body != nullptr) { sheet.body->setTransform (juce::AffineTransform::scale (scale)); sheet.body->setBounds (juce::roundToInt ((box.getX() + bodyAt.x * scale) / scale), juce::roundToInt ((box.getY() + bodyAt.y * scale) / scale), sheet.bodySize.x, sheet.bodySize.y); } repaint();
    }
    P inside (P p) const { return (p - box.getPosition()) / scale; }
    int at (P p) const { if (! box.contains (p)) return -1; const auto q = inside (p); for (size_t i = 0; i < cells.size(); ++i) if (cells[i].area.expanded (cells[i].kind == Part::list ? 9.0f : 2.0f, 0.0f).contains (q)) return (int) i; return -1; }
    void hoverAt (P p) { const bool b = ! back.empty() && box.contains (p) && inside (p).y < 66 && inside (p).x < 200; if (b != overBack) { overBack = b; startTimerHz (60); } hover (at (p)); setMouseCursor (b || (over >= 0 && cells[(size_t) over].entry->can) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    void hover (int i) { if (i == over) return; over = i; overSince = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); }
    void press (int i) { const auto& e = *cells[(size_t) i].entry; if (! e.can) return; if (e.more != nullptr) { auto next = *e.more; back.push_back (std::move (sheet)); sheet = {}; use (std::move (next)); return; } if (e.flip) { auto& own = const_cast<Entry&> (e); own.lit = own.flip(); startTimerHz (60); repaint(); return; } finish (e.id); }
    void timerCallback() override
    {
        const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.08, (now - last) * 0.001); last = now; bool busy = false; if (t < 1.6) { t += dt; busy = true; } for (size_t i = 0; i < glow.size(); ++i) { const float want = (int) i == over ? 1.0f : 0.0f; if (std::abs (want - glow[i]) > 0.01f) { glow[i] += (want - glow[i]) * (float) (1.0 - std::exp (-dt * 20.0)); busy = true; } else glow[i] = want; } if (const float want = overBack ? 1.0f : 0.0f; std::abs (want - backLit) > 0.01f) { backLit += (want - backLit) * (float) (1.0 - std::exp (-dt * 20.0)); busy = true; }
        if (sheet.small) for (const auto& c : cells) if (c.entry->flip && c.entry->lit && c.entry->draw) busy = true;   // (a switch that is on shows it)
        if (over >= 0 && over < (int) cells.size() && cells[(size_t) over].entry->draw) busy = true;   // (a sign that moves under the mouse)
        if (sheet.body != nullptr) sheet.body->setAlpha (juce::jlimit (0.0f, 1.0f, (float) (t / 0.25)) * (1.0f - soft (gone))); if (closing) { gone += dt / 0.13; if (gone >= 1.0) { stopTimer(); juce::Component::SafePointer<Overlay> safe (this); juce::MessageManager::callAsync ([safe] { delete safe.getComponent(); }); return; } busy = true; } repaint(); if (! busy) stopTimer();
    }
    void componentBeingDeleted (juce::Component&) override { done = nullptr; delete this; }
    void componentMovedOrResized (juce::Component&, bool, bool sized) override { if (sized) parentSizeChanged(); }
    juce::Image shade; R shadeFor;
    juce::Component& page; Sheet sheet; std::vector<Sheet> back; R anchor, box; std::function<void (int)> done; std::vector<Cell> cells; std::vector<Head> heads; std::vector<float> rules, glow; P size, bodyAt; float titleHigh = 0, scale = 1, backLit = 0; double t = 0, gone = 0, last = 0, overSince = 0; int over = -1; bool closing = false, down = false, overBack = false;
public:
    bool centre = false;
};
juce::Component::SafePointer<Overlay>& current() { static juce::Component::SafePointer<Overlay> o; return o; }
// The whole of the window it is in: the editor's page (which may be scaled), or the editor itself.
juce::Component& pageOf (juce::Component& from)
{
    auto* c = &from;
    while (auto* up = c->getParentComponent())
    {
        if (dynamic_cast<juce::AudioProcessorEditor*> (c) != nullptr) return *c;
        if (dynamic_cast<juce::AudioProcessorEditor*> (up) != nullptr) { const auto r = up->getLocalArea (c, c->getLocalBounds()); return std::abs (r.getWidth() - up->getWidth()) < 4 && std::abs (r.getHeight() - up->getHeight()) < 4 ? *c : *up; }
        c = up;
    }
    return *c;
}
}
void show (Sheet s, juce::Component& from, std::function<void (int)> done, bool atMouse, juce::Rectangle<int> area)
{
    if (auto* o = current().getComponent()) o->finish (0); auto& page = pageOf (from); R a = atMouse ? R (page.getMouseXYRelative().toFloat(), page.getMouseXYRelative().toFloat()) : page.getLocalArea (&from, (area.isEmpty() ? from.getLocalBounds() : area).toFloat()); if (atMouse && ! page.getLocalBounds().toFloat().contains (a.getPosition())) a = R (page.getLocalArea (&from, from.getLocalBounds().toFloat()).getCentre(), page.getLocalArea (&from, from.getLocalBounds().toFloat()).getCentre());
    auto* o = new Overlay (page, std::move (s), a, std::move (done)); current() = o; if (o->isShowing()) o->grabKeyboardFocus();
}
void show (const juce::PopupMenu& m, juce::Component& from, std::function<void (int)> done, bool atMouse, juce::Rectangle<int> area) { show (sheetOf (m), from, std::move (done), atMouse, area); }
juce::Component* open() { auto* o = current().getComponent(); return o != nullptr && ! o->isClosing() ? o : nullptr; }
void close() { if (auto* o = current().getComponent()) o->finish (0); }
bool choose (int id) { auto* o = current().getComponent(); return o != nullptr && ! o->isClosing() && o->pick (id); }
juce::Rectangle<float> boundsOf (const juce::String& name) { auto* o = current().getComponent(); return o != nullptr ? o->where (name) : R(); }
juce::Rectangle<float> boundsOf (int id) { auto* o = current().getComponent(); return o != nullptr ? o->where (id) : R(); }
juce::Rectangle<float> sheetBounds() { auto* o = current().getComponent(); return o != nullptr ? o->sheetBox() : R(); }
void settle() { if (auto* o = current().getComponent()) o->settleNow(); }
}
