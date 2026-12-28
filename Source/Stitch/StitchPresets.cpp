// Triad's preset menu (0.27.0; Thomas's picks 575, 646 and 647): black as the plug-in search, the words fading in one after the other. On top the search, under it Mix, Motion, Time and User, each with how many
// there are; on the left the section's categories with All first, beside them their presets with the icons of everything in them; at the foot every effect, to click on and off ("only presets with"). What is
// chosen is lit and framed ("have the text be highlighted and be framed simultaneously"). Compiled with SoundStitch/Source on the include path, for its colours, type and the effects' icons (FxArt).
#include "Ui.h"
#include "FxArt.h"
#include "StitchBridge.h"
#include "../MovingIcons.h"

namespace stitch
{
namespace
{
using namespace ss::ui; using R = juce::Rectangle<float>; using P = juce::Point<float>;
constexpr float boxWide = 780.0f, boxHigh = 620.0f, inset = 40.0f, listLeft = 306.0f, listTop = 161.0f, rowH = 37.5f, footRule = 92.0f, iconStep = 27.0f, tabSize = 23.0f, rowSize = 17.0f; constexpr int rowsShown = 9, mostIcons = 9;
const juce::StringArray& everyEffect() { static const juce::StringArray n { "EQ", "Compressor", "Multiband", "Saturation", "Distortion", "Waveshaper", "Clipper", "Filter", "Chorus", "Flanger", "Phaser", "Hyper / Dimension", "Bode", "Delay", "Reverb", "Convolve", "Utility", "Triad Time", "Triad Volume" }; return n; }
float soft (double u) { const float x = juce::jlimit (0.0f, 1.0f, (float) u); return x * x * (3.0f - 2.0f * x); }
float easeOut (double u) { const float x = 1.0f - juce::jlimit (0.0f, 1.0f, (float) u); return 1.0f - x * x * x; }
float wide (const juce::Font& f, const juce::String& s) { return juce::GlyphArrangement::getStringWidth (f, s); }
// The frame's four corners.
void corners (juce::Graphics& g, R r, juce::Colour c, float len, float w)
{
    const float k = w * 1.2f; juce::Path p; for (const int x : { 0, 1 }) for (const int y : { 0, 1 }) { const float X = x ? r.getRight() : r.getX(), Y = y ? r.getBottom() : r.getY(), dx = x ? -1.0f : 1.0f, dy = y ? -1.0f : 1.0f; p.startNewSubPath (X + len * dx, Y); p.lineTo (X + k * dx, Y); p.quadraticTo (X, Y, X, Y + k * dy); p.lineTo (X, Y + len * dy); }
    g.setColour (c); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
class PresetMenu final : public juce::Component, private juce::Timer
{
public:
    PresetMenu()
    {
        setVisible (false); addAndMakeVisible (typed); typed.setSelectAllWhenFocused (false); typed.setTitle ("Search a preset"); typed.setMouseCursor (juce::MouseCursor::IBeamCursor);
        typed.onTextChange = [this] { const auto q = typed.getText().trim(); if (q == query) return; query = q; sift (true); }; typed.onEscapeKey = [this] { if (typed.isEmpty()) close(); else typed.setText ({}); };
        typed.onReturnKey = [this] { if (! list.empty()) pick (list[(size_t) juce::jlimit (0, (int) list.size() - 1, juce::jmax (0, over.item))].id); };
    }
    ~PresetMenu() override { juce::Desktop::getInstance().removeGlobalMouseListener (&beside); }
    juce::Component* bar = nullptr;             // the top bar's name: a click there is its own business
    std::function<void (int)> onPick;           // an item's id; 1: Init, 2: show my folder, 3: reset everything
    std::function<void (int, bool)> onHeart;
    void open (std::vector<PresetFolder> f, const juce::String& now)
    {
        all = std::move (f); current = now; sections.clear(); for (const auto& x : all) sections.addIfNotAlreadyThere (x.section); with.clear(); query.clear(); hearts = false; typed.setText ({}, false);
        section = 0; juce::String in; for (const auto& x : all) for (const auto& p : x.items) if (in.isEmpty() && now.isNotEmpty() && p.name == now) { in = x.name; section = sections.indexOf (x.section); }
        tabs.assign ((size_t) sections.size(), 0.0f); signs.assign ((size_t) everyEffect().size(), 0.0f); chosen = "All"; old.clear(); sift (false); if (in.isNotEmpty() && has (in)) { chosen = in; sift (false); }
        sw = 1; t = 0; gone = 0; closing = false; over = {}; waiting = -1; litItems.clear(); down = juce::jlimit (0, juce::jmax (0, (int) cats.size() - rowsShown), at() - 4); tabFrame = catFrame = {}; for (size_t i = 0; i < list.size(); ++i) if (list[i].name == now) scroll = scrollTo = juce::jlimit (0.0, most(), (double) i - 3);
        typeLook (typed, menuLit (accent()), juce::Justification::centredLeft, juce::Colours::black); typed.setFont (light (25.0f)); resized(); typed.setAlpha (0.0f);
        setVisible (true); toFront (false); juce::Desktop::getInstance().addGlobalMouseListener (&beside); run();
    }
    void close() { if (! isVisible() || closing) return; closing = true; if (typed.hasKeyboardFocus (true)) typed.giveAwayKeyboardFocus(); juce::Desktop::getInstance().removeGlobalMouseListener (&beside); run(); }
    bool isOpen() const { return isVisible() && ! closing; }
    void setCurrent (const juce::String& n) { current = n; repaint(); }
    R box() const { return R (juce::jmin (boxWide, (float) getWidth() - 16.0f), juce::jmin (boxHigh, (float) getHeight() - 16.0f)).withCentre ({ (float) getWidth() * 0.5f, (float) getHeight() * 0.5f - 2.0f }); }
    void resized() override { const auto b = box(); typed.setBounds (R (b.getX() + inset + 36.0f, b.getY() + 26.0f, 380.0f, 40.0f).toNearestInt()); }
    // (where things are, for the tests and the films too)
    R tabAt (int i) const { const auto b = box(); const auto f = light (tabSize), small = body (12.5f); float x = b.getX() + inset; for (int k = 0; k < i; ++k) x += wide (f, sections[k]) + 18.0f + wide (small, juce::String (counts[(size_t) k])) + 34.0f; return { x, b.getY() + 114.0f - 18.0f, wide (f, sections[i]), 36.0f }; }
    P sectionAt (int i) const { return tabAt (i).getCentre(); }
    P rowAt (int i) const { const auto b = box(); return { b.getX() + inset + 60.0f, b.getY() + listTop + rowH * ((float) (i - down) + 0.5f) }; }
    P folderAt (int i) const { return rowAt (i + 1); }   // (All stands before the categories)
    P itemAt (int i) const { const auto b = box(); return { b.getX() + listLeft + 100.0f, b.getY() + listTop + rowH * ((float) (i - scroll) + 0.5f) }; }
    P effectAt (int i) const { const auto b = box(); const float s = (b.getWidth() - 2.0f * inset + 6.0f) / (float) everyEffect().size(); return { b.getX() + inset - 3.0f + s * ((float) i + 0.5f), b.getBottom() - 36.0f }; }
    R wordAt (int i) const { const auto b = box(); const auto f = body (14.0f); const float last = wide (f, last_()), first = wide (f, "Init"), e = b.getRight() - inset + 6.0f; return i == 1 ? R (e - last, b.getY() + 34.0f, last, 24.0f) : R (e - last - 28.0f - first, b.getY() + 34.0f, first, 24.0f); }
    R clearAt() const { const auto b = box(); const float w = wide (body (13.0f), "Clear"); return { b.getRight() - inset + 6.0f - w, b.getBottom() - 81.0f, w, 22.0f }; }
    R heartsAt() const { const auto b = box(); const float w = wide (body (14.0f, true), "Favorites"); return { b.getRight() - inset + 6.0f - w - 24.0f, b.getY() + 114.0f - 13.0f, w + 24.0f, 28.0f }; }
    void setHearts (bool h) { hearts = h; sift (true); }
    void heart (int i) { if (! juce::isPositiveAndBelow (i, (int) list.size())) return; const int id = list[(size_t) i].id; bool now = false; for (auto& f : all) for (auto& x : f.items) if (x.id == id) now = x.heart = ! x.heart; for (auto* l : { &list, &old }) for (auto& x : *l) if (x.id == id) x.heart = now; if (onHeart) onHeart (id, now); if (hearts) { const double was_ = scroll; sift (true); scroll = scrollTo = juce::jlimit (0.0, most(), was_); } repaint(); }
    void setWith (const juce::StringArray& w) { with = w; sift (true); }
    void setQuery (const juce::String& q) { typed.setText (q); }
    juce::StringArray names() const { juce::StringArray n; for (const auto& x : list) n.add (x.name); return n; }
    void paint (juce::Graphics& g) override
    {
        const float op = easeOut (t / 0.30) * (1.0f - soft (gone)); if (op < 0.01f) return; g.fillAll (juce::Colours::black.withAlpha (0.74f * op)); const auto b = box(); g.setColour (juce::Colours::black.withAlpha (op)); g.fillRoundedRectangle (b, 18.0f);
        const auto W = paper(), lit = menuLit (accent()); const auto in = [&] (double i) { return juce::jlimit (0.0f, 1.0f, (float) ((t - 0.05 - 0.018 * i) / 0.28)) * (1.0f - soft (gone)); };
        const auto put = [&] (const juce::String& s, float x, float y, float w, const juce::Font& f, float h, float al, float rest) { if (al < 0.004f) return; g.setColour (W.withAlpha (rest).interpolatedWith (lit, h).withMultipliedAlpha (al)); g.setFont (f); g.drawText (s, R (x, y - 18.0f, w, 36.0f), juce::Justification::centredLeft, true); };
        const auto small = body (12.5f), name = body (15.5f), tab = light (tabSize), row = light (rowSize);
        {   // the search
            const P c (b.getX() + inset + 10.0f, b.getY() + 45.0f); g.setColour (W.withAlpha (0.75f * in (0))); g.drawEllipse (R (15.5f, 15.5f).withCentre (c + P (-2.0f, -2.0f)), 2.2f); g.drawLine (c.x + 4.4f, c.y + 4.4f, c.x + 10.6f, c.y + 10.6f, 2.6f);
        }
        for (int i = 0; i < 2; ++i) { const auto r = wordAt (i); put (i == 0 ? juce::String ("Init") : last_(), r.getX(), r.getCentreY(), r.getWidth() + 4.0f, body (14.0f), juce::jmax (foot[(size_t) i], i == 0 && current.isEmpty() ? 1.0f : 0.0f), in (1), 0.50f); }
        // the sections
        for (int i = 0; i < sections.size(); ++i) { const auto r = tabAt (i); put (sections[i], r.getX(), r.getCentreY(), r.getWidth() + 6.0f, tab, juce::jmax (i == section ? 1.0f : 0.0f, tabs[(size_t) i] * 0.6f), in (2 + i), 0.55f); put (juce::String (counts[(size_t) i]), r.getRight() + 7.0f + 11.0f * juce::jlimit (0.0f, 1.0f, i == section ? 1.0f : 0.0f), r.getCentreY() + 3.0f, 60.0f, small, 0.0f, in (2 + i), 0.38f); }
        if (tabFrame.getWidth() > 1.0f) corners (g, tabFrame, lit.withMultipliedAlpha (in (3 + section)), 9.0f, 2.0f);
        {   // only the favorites
            const auto r = heartsAt(); const float a = in (6), h = foot[3]; triad::ui::drawHeart (g, R (17.0f, 15.0f).withCentre ({ r.getX() + 8.5f, r.getCentreY() + 0.5f }), hearts, false, W.withAlpha ((0.55f + 0.4f * h) * a)); g.setColour (W.withAlpha (0.55f + 0.4f * h).interpolatedWith (lit, hearts ? 1.0f : 0.0f).withMultipliedAlpha (a)); g.setFont (body (14.0f, true)); g.drawText ("Favorites", r.withTrimmedLeft (24.0f), juce::Justification::centredLeft, false); if (hearts) corners (g, r.expanded (9.0f, 1.0f), lit.withMultipliedAlpha (a), 7.0f, 2.0f);
        }
        // the categories
        for (int i = down; i < (int) cats.size() && i < down + rowsShown; ++i) { const float y = rowAt (i).y; const bool on = i == at(); const float w = wide (row, cats[(size_t) i].name); put (cats[(size_t) i].name, b.getX() + inset, y, juce::jmin (w + 6.0f, listLeft - inset - 44.0f), row, juce::jmax (on ? 1.0f : 0.0f, juce::isPositiveAndBelow (i, (int) glow.size()) ? glow[(size_t) i] * 0.6f : 0.0f), in (6 + i - down), 0.60f); put (juce::String (cats[(size_t) i].count), b.getX() + inset + juce::jmin (w, listLeft - inset - 50.0f) + (on ? 17.0f : 8.0f), y + 2.0f, 50.0f, small, 0.0f, in (6 + i - down), 0.34f); }
        if (catFrame.getWidth() > 1.0f && at() >= down && at() < down + rowsShown) corners (g, catFrame, lit.withMultipliedAlpha (in (6 + at() - down)), 6.5f, 2.0f);
        {
            juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (R (b.getX() + listLeft - 6.0f, b.getY() + listTop, b.getWidth() - listLeft, rowH * (float) rowsShown + 1.0f).toNearestInt());
            for (int pass = 0; pass < 2; ++pass)
            {
                const auto& items = pass ? list : old; const float q = pass ? soft (sw) : 1.0f - soft (sw); if (q < 0.01f) continue; const double off = pass ? scroll : oldScroll; const bool tags = pass ? tagged : oldTagged;
                for (int i = juce::jmax (0, (int) off); i < (int) items.size() && (double) i < off + rowsShown + 1; ++i)
                {
                    const auto& it = items[(size_t) i]; const float y = b.getY() + listTop + rowH * ((float) (i - off) + 0.5f), h = pass ? lightOf (i) : 0.0f, now = it.name == current ? 1.0f : 0.0f, al = q * in (7 + i - off); const int n = juce::jmin (mostIcons, (int) it.effects.size()); const float x0 = b.getX() + listLeft, right = b.getRight() - inset + 6.0f - 9.0f, room = right - iconStep * (float) n - x0 - 26.0f;
                    { const bool on = pass && over.item == i && over.heart; triad::ui::drawHeart (g, R (14.0f, 12.5f).withCentre ({ x0 + 7.0f, y + 0.5f }), it.heart, on, W.withAlpha ((0.24f + 0.40f * h) * al)); }
                    put (it.name, x0 + 26.0f, y, room, name, now, al, 0.80f + 0.20f * h); if (tags) { const float w = wide (name, it.name) + 10.0f; if (w + 30.0f < room) put (it.tag, x0 + 26.0f + w, y + 1.0f, room - w, small, 0.0f, al, 0.36f); }
                    float x = right; for (int e = n; --e >= 0; x -= iconStep) sign (g, { x, y }, it.effects[(size_t) e], (with.contains (it.effects[(size_t) e]) || now > 0.5f ? lit : W.withAlpha (0.50f + 0.42f * h)).withMultipliedAlpha (al), 18.0f);
                }
                if (items.empty() && pass) put (query.isEmpty() && with.isEmpty() ? (hearts ? "No favorites here yet" : "Nothing here yet") : "Nothing like that here", b.getX() + listLeft, b.getY() + listTop + rowH * 0.5f, 300.0f, name, 0.0f, q * in (7), 0.42f);
            }
        }
        if (most() > 0) { const float track = rowH * (float) rowsShown - 16.0f, count = (float) list.size(), len = juce::jmax (26.0f, track * (float) rowsShown / count), y = (track - len) * (float) (scroll / most()); g.setColour (W.withAlpha (0.20f * op * soft (sw))); g.fillRoundedRectangle (b.getRight() - 14.0f, b.getY() + listTop + 8.0f + y, 3.0f, len, 1.5f); }
        // the effects, to click on and off
        g.setColour (W.withAlpha (0.09f * op)); g.fillRect (R (b.getX() + inset, b.getBottom() - footRule, b.getWidth() - 2.0f * inset, 1.0f)); const float a = in (12); { const float y = b.getBottom() - 70.0f; const auto f = body (13.0f); juce::String s ("Only presets with"); if (! with.isEmpty()) s << " " << with.joinIntoString (" and "); put (s, b.getX() + inset, y, 520.0f, f, with.isEmpty() ? 0.0f : 1.0f, a, 0.50f); if (over.effect >= 0 && ! with.contains (everyEffect()[over.effect])) put (everyEffect()[over.effect], b.getX() + inset + wide (f, s) + 8.0f, y, 200.0f, f, 0.0f, a * signs[(size_t) over.effect], 0.80f); if (! with.isEmpty()) put ("Clear", clearAt().getX(), y, 60.0f, f, foot[2], a, 0.60f); }
        for (int i = 0; i < everyEffect().size(); ++i) { const bool on = with.contains (everyEffect()[i]); const auto c = effectAt (i); sign (g, c, everyEffect()[i], (on ? lit : W.withAlpha (0.52f + 0.42f * signs[(size_t) i])).withMultipliedAlpha (in (12 + i * 0.4)), on ? 22.0f : 20.0f); if (on) corners (g, R (34.0f, 34.0f).withCentre (c), lit.withMultipliedAlpha (a), 6.5f, 2.0f); }
    }
    void paintOverChildren (juce::Graphics& g) override { if (! typed.isEmpty()) return; const float a = juce::jlimit (0.0f, 1.0f, (float) ((t - 0.05) / 0.28)) * (1.0f - soft (gone)); if (a < 0.01f) return; const auto b = box(); g.setColour (paper().withAlpha (0.34f * a)); g.setFont (light (25.0f)); g.drawText ("Search a preset", R (b.getX() + inset + 44.0f, b.getY() + 28.0f, 320.0f, 36.0f), juce::Justification::centredLeft, false); }
    void mouseMove (const juce::MouseEvent& ev) override
    {
        const auto p = ev.getEventRelativeTo (this).position; const auto s = spotAt (p); const auto d = p - was; was = p; if (s.cat >= 0 && s.cat != at()) { if (waiting != s.cat || d.x > std::abs (d.y) * 0.25f + 0.5f) held = 0; waiting = s.cat; } else waiting = -1;
        over = s; setMouseCursor (s.any() ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); run();
    }
    // Every click in the window: one beside it closes it. (Apart from the menu itself: a component that is also a listener for the whole window hears its own clicks twice)
    struct Beside final : juce::MouseListener { PresetMenu& menu; explicit Beside (PresetMenu& m) : menu (m) {} void mouseDown (const juce::MouseEvent& e) override { menu.pressed (e); } } beside { *this };
    void pressed (const juce::MouseEvent& e)
    {
        if (closing || t < 0.05) return; if (bar != nullptr && (e.eventComponent == bar || bar->isParentOf (e.eventComponent))) return; const auto p = e.getEventRelativeTo (this).position; if (! box().contains (p)) { close(); return; } if (e.eventComponent == this && typed.hasKeyboardFocus (true)) typed.giveAwayKeyboardFocus();
    }
    void mouseUp (const juce::MouseEvent& ev) override
    {
        if (ev.eventComponent != this || closing || ! ev.mouseWasClicked()) return; const auto s = spotAt (ev.position); if (s.search) { if (isShowing()) typed.grabKeyboardFocus(); return; } if (s.section >= 0) { toSection (s.section); return; } if (s.cat >= 0) { choose (s.cat); return; }
        if (s.effect >= 0) { const auto& n = everyEffect()[s.effect]; if (with.contains (n)) with.removeString (n); else with.add (n); sift (true); return; } if (s.foot == 2) { with.clear(); sift (true); return; }
        if (s.foot == 3) { setHearts (! hearts); return; } if (s.item >= 0 && s.heart) { heart (s.item); return; }
        int id = 0; if (s.item >= 0) id = list[(size_t) s.item].id; else if (s.foot == 0) id = 1; else if (s.foot == 1) id = mine() ? 2 : 3; if (id > 0) pick (id);
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (e.eventComponent != this) return; if (e.position.x < box().getX() + listLeft - 16.0f) { rest += w.deltaY * 10.0; const int by = (int) rest; rest -= by; const int now = juce::jlimit (0, juce::jmax (0, (int) cats.size() - rowsShown), down - by); if (now != down) { down = now; waiting = -1; catFrame = {}; over = spotAt (e.position); run(); } return; }   // (one's own folders can be more than there is room for)
        scrollTo = juce::jlimit (0.0, most(), scrollTo - (double) w.deltaY * 14.0); run();
    }
    void toSection (int i) { if (i == section || ! juce::isPositiveAndBelow (i, sections.size())) return; section = i; chosen = "All"; waiting = -1; down = 0; rest = 0; catFrame = {}; sift (true); }
    void choose (int i) { waiting = -1; if (i == at() || ! juce::isPositiveAndBelow (i, (int) cats.size())) return; chosen = cats[(size_t) i].name; sift (true); }
private:
    struct Row { juce::String name, tag; std::vector<juce::String> effects; int id = 0; bool heart = false; };
    struct Cat { juce::String name; int count = 0; };
    struct Spot { int section = -1, cat = -1, item = -1, effect = -1, foot = -1; bool search = false, heart = false; bool any() const { return section >= 0 || cat >= 0 || item >= 0 || effect >= 0 || foot >= 0; } };
    // An effect's icon; Triad Time's and Triad Volume's are the rings of their button (526).
    static void sign (juce::Graphics& g, P c, const juce::String& type, juce::Colour ink, float size)
    {
        if (type == "Triad Time" || type == "Triad Volume") triad::moving::drawRings (g, R (size * 1.25f, size * 0.86f).withCentre (c), 0.0, ink, type == "Triad Volume", 1.0f, 1.0f, 1.2f); else fxart::drawIcon (g, R (size, size).withCentre (c), type, ink);
    }
    bool fits (const PresetFolder& f, const PresetFolder::Item& x) const
    {
        if (hearts && ! x.heart) return false; for (const auto& w : with) if (std::find (x.effects.begin(), x.effects.end(), w) == x.effects.end()) return false; juce::StringArray q; q.addTokens (query, " ", ""); for (const auto& w : q) if (w.isNotEmpty() && ! x.name.containsIgnoreCase (w) && ! f.name.containsIgnoreCase (w)) return false; return true;
    }
    int at() const { for (size_t i = 0; i < cats.size(); ++i) if (cats[i].name == chosen) return (int) i; return 0; }
    bool has (const juce::String& cat) const { return std::any_of (cats.begin(), cats.end(), [&cat] (const Cat& c) { return c.name == cat; }); }
    // What is shown, from the section, the category, what is typed and which effects are on.
    void sift (bool softly)
    {
        old = list; oldScroll = scroll; oldTagged = tagged; const auto count = [this] { counts.assign ((size_t) sections.size(), 0); for (const auto& f : all) for (const auto& x : f.items) if (fits (f, x)) ++counts[(size_t) juce::jmax (0, sections.indexOf (f.section))]; }; count(); const bool sifted = query.isNotEmpty() || ! with.isEmpty() || hearts;
        if (sifted && juce::isPositiveAndBelow (section, (int) counts.size()) && counts[(size_t) section] == 0) for (size_t i = 0; i < counts.size(); ++i) if (counts[i] > 0) { section = (int) i; chosen = "All"; catFrame = {}; break; }   // nothing here, but there: go there
        cats.assign (1, { "All", juce::isPositiveAndBelow (section, (int) counts.size()) ? counts[(size_t) section] : 0 }); for (const auto& f : all) if (f.section == sections[section]) { int n = 0; for (const auto& x : f.items) n += fits (f, x); if (n > 0 || ! sifted) cats.push_back ({ f.name, n }); } if (! has (chosen)) chosen = "All";
        tagged = chosen == "All" && cats.size() > 2; list.clear(); for (const auto& f : all) if (f.section == sections[section] && (chosen == "All" || f.name == chosen)) for (const auto& x : f.items) if (fits (f, x)) list.push_back ({ x.name, f.name, x.effects, x.id, x.heart });
        glow.resize (cats.size(), 0.0f); down = juce::jlimit (0, juce::jmax (0, (int) cats.size() - rowsShown), down); scroll = scrollTo = 0; litItems.clear(); if (softly) { sw = 0; over.item = -1; run(); }
    }
    void pick (int id) { close(); if (onPick) onPick (id); }
    double most() const { return juce::jmax (0, (int) list.size() - rowsShown); }
    bool mine() const { return section == sections.size() - 1; }
    juce::String last_() const { return mine() ? "Show my folder" : "Reset everything"; }
    float lightOf (int i) const { for (const auto& l : litItems) if (l.first == i) return l.second; return 0.0f; }
    void run() { if (! isTimerRunning()) { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); } }
    void timerCallback() override { const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.08, (now - last) * 0.001); last = now; if (! step (dt)) stopTimer(); }
    bool step (double dt)
    {
        bool busy = false; const auto to = [&] (float& v, bool on) { const float want = on ? 1.0f : 0.0f; if (std::abs (want - v) < 0.01f) { v = want; return; } v += (want - v) * (float) (1.0 - std::exp (-dt * 18.0)); busy = true; };
        // the frames glide to what is chosen
        const auto glide = [&] (R& r, R want) { if (r.getWidth() < 1.0f) { r = want; return; } const float k = (float) (1.0 - std::exp (-dt * 20.0)); const auto go = [&] (float a, float b) { return std::abs (b - a) < 0.2f ? b : a + (b - a) * k; }; const R n (go (r.getX(), want.getX()), go (r.getY(), want.getY()), go (r.getWidth(), want.getWidth()), go (r.getHeight(), want.getHeight())); if (n != want) busy = true; r = n; };
        if (juce::isPositiveAndBelow (section, sections.size())) glide (tabFrame, tabAt (section).expanded (11.0f, 1.0f)); if (! cats.empty()) { const float w = juce::jmin (wide (light (rowSize), chosen), listLeft - inset - 50.0f), y = rowAt (at()).y; glide (catFrame, R (box().getX() + inset - 9.0f, y - 14.0f, w + 18.0f, 29.0f)); }
        if (t < 1.2) { t += dt; busy = true; } if (sw < 1.0) { sw = juce::jmin (1.0, sw + dt / 0.20); busy = true; }
        typed.setAlpha (juce::jlimit (0.0f, 1.0f, (float) (t / 0.3)) * (1.0f - soft (gone))); if (closing) { gone += dt / 0.22; if (gone >= 1) { setVisible (false); closing = false; return false; } busy = true; }
        if (waiting >= 0) { held += dt; busy = true; if (held > 0.09) choose (waiting); }   // resting on it for a moment: on the way to a preset one crosses other categories
        for (size_t i = 0; i < tabs.size(); ++i) to (tabs[i], (int) i == over.section); for (size_t i = 0; i < glow.size(); ++i) to (glow[i], (int) i == over.cat); for (int i = 0; i < 4; ++i) to (foot[(size_t) i], over.foot == i); for (size_t i = 0; i < signs.size(); ++i) to (signs[i], (int) i == over.effect);
        if (over.item >= 0 && std::none_of (litItems.begin(), litItems.end(), [this] (const auto& l) { return l.first == over.item; })) litItems.push_back ({ over.item, 0.0f });
        for (auto& l : litItems) to (l.second, l.first == over.item); litItems.erase (std::remove_if (litItems.begin(), litItems.end(), [this] (const auto& l) { return l.second <= 0.0f && l.first != over.item; }), litItems.end());
        if (std::abs (scrollTo - scroll) > 0.004) { scroll += (scrollTo - scroll) * (1.0 - std::exp (-dt * 16.0)); busy = true; } else scroll = scrollTo;
        repaint(); return busy;
    }
    Spot spotAt (P p) const
    {
        Spot s; const auto b = box(); if (! b.contains (p)) return s; for (int i = 0; i < 2; ++i) if (wordAt (i).expanded (10.0f, 6.0f).contains (p)) { s.foot = i; return s; } const float y = p.y - b.getY();
        if (y < 80.0f) { s.search = p.x < b.getX() + 460.0f; return s; } if (y < listTop - 8.0f) { if (heartsAt().expanded (10.0f, 6.0f).contains (p)) { s.foot = 3; return s; } for (int i = 0; i < sections.size(); ++i) if (tabAt (i).expanded (14.0f, 8.0f).contains (p)) s.section = i; return s; }
        if (p.y > b.getBottom() - footRule) { if (! with.isEmpty() && clearAt().expanded (12.0f, 5.0f).contains (p)) { s.foot = 2; return s; } for (int i = 0; i < everyEffect().size(); ++i) if (R (38.0f, 44.0f).withCentre (effectAt (i)).contains (p)) s.effect = i; return s; }
        const int row = (int) std::floor ((y - listTop) / rowH); if (row < 0 || row >= rowsShown) return s; if (p.x < b.getX() + listLeft - 16.0f) { if (juce::isPositiveAndBelow (row + down, (int) cats.size())) s.cat = row + down; return s; }
        const int i = (int) std::floor ((y - listTop) / rowH + scroll); if (juce::isPositiveAndBelow (i, (int) list.size())) { s.item = i; s.heart = p.x < b.getX() + listLeft + 20.0f; } return s;
    }
    juce::TextEditor typed; std::vector<PresetFolder> all; juce::StringArray sections, with; juce::String current, query, chosen { "All" }; std::vector<int> counts; std::vector<Cat> cats; std::vector<Row> list, old; Spot over; P was; R tabFrame, catFrame;
    int section = 0, waiting = -1, down = 0; double rest = 0, t = 0, sw = 1, gone = 0, held = 0, last = 0, scroll = 0, scrollTo = 0, oldScroll = 0; bool closing = false, hearts = false, tagged = false, oldTagged = false; std::vector<float> tabs, glow, signs, foot { 0, 0, 0, 0 }; std::vector<std::pair<int, float>> litItems;
};
}
void siftPresetMenuHearts (juce::Component& c, bool only) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->setHearts (only); }
void heartPresetMenu (juce::Component& c, int item) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->heart (item); }
std::unique_ptr<juce::Component> makePresetMenu (juce::Component& bar, std::function<void (int)> onPick, std::function<void (int, bool)> onHeart) { init(); auto b = std::make_unique<PresetMenu>(); b->bar = &bar; b->onPick = std::move (onPick); b->onHeart = std::move (onHeart); return b; }
void openPresetMenu (juce::Component& c, const std::vector<PresetFolder>& folders, const juce::String& current) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->open (folders, current); }
void closePresetMenu (juce::Component& c) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->close(); }
bool isPresetMenuOpen (const juce::Component& c) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr && b->isOpen(); }
void setPresetMenuCurrent (juce::Component& c, const juce::String& name) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->setCurrent (name); }
juce::Point<float> presetMenuSpot (const juce::Component& c, int folder, int item, int section) { auto* b = dynamic_cast<const PresetMenu*> (&c); if (b == nullptr) return {}; return section >= 100 ? b->effectAt (section - 100) : section >= 0 ? b->sectionAt (section) : folder >= 0 ? b->folderAt (folder) : b->itemAt (item); }
void siftPresetMenu (juce::Component& c, const juce::StringArray& effects, const juce::String& typed) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) { b->setQuery (typed); b->setWith (effects); } }
juce::StringArray presetMenuNames (const juce::Component& c) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr ? b->names() : juce::StringArray(); }
juce::Rectangle<float> presetMenuBox (const juce::Component& c) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr ? b->box() : juce::Rectangle<float>(); }
}
