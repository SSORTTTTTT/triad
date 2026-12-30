// Triad's preset menu (0.27.0; Thomas's picks 575, 646 and 647): black as the plug-in search, the words fading in one after the other. On top the search, under it Mix, Motion, Time and User, each with how many
// there are; on the left the section's categories with All first, beside them their presets with the icons of everything in them; at the foot every effect, to click on and off (0.29.0, 1598, as in Sound Stitch): "Presets only with" (all of the chosen ones are in it) or "Presets with" (at least one of them is). What is
// chosen is lit and framed ("have the text be highlighted and be framed simultaneously"). Compiled with SoundStitch/Source on the include path, for its colours, type and the effects' icons (FxArt).
#include "Ui.h"
#include "FxArt.h"
#include "StitchBridge.h"
#include "../MovingIcons.h"
#include "../InkMenu.h"
#include "WasClick.h"
#include <set>

namespace stitch
{
namespace
{
using namespace ss::ui; using R = juce::Rectangle<float>; using P = juce::Point<float>;
constexpr float boxWide = 860.0f, boxHigh = 620.0f, inset = 40.0f, listLeft = 306.0f, listTop = 161.0f, rowH = 37.5f, footRule = 92.0f, iconStep = 27.0f, tabSize = 23.0f, rowSize = 17.0f; constexpr int rowsShown = 9, mostIcons = 9;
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
void folderSign (juce::Graphics& g, P c, juce::Colour ink, juce::Colour plus)
{
    juce::Path f; f.startNewSubPath (c.x - 8.0f, c.y + 6.0f); f.lineTo (c.x - 8.0f, c.y - 6.0f); f.lineTo (c.x - 2.5f, c.y - 6.0f); f.lineTo (c.x - 0.5f, c.y - 3.5f); f.lineTo (c.x + 8.0f, c.y - 3.5f); f.lineTo (c.x + 8.0f, c.y + 6.0f); f.closeSubPath(); g.setColour (ink); g.strokePath (f, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (plus); g.fillRect (R (6.0f, 1.5f).withCentre ({ c.x, c.y + 1.3f })); g.fillRect (R (1.5f, 6.0f).withCentre ({ c.x, c.y + 1.3f }));
}
class PresetMenu final : public juce::Component, private juce::Timer
{
    // key: its name; a folder of one's own: "/" and its path. deep: how far in; folds: there are folders in it; y, a, turn: where it is on its way to
    struct Cat { juce::String name, key; int count = 0, deep = 0; bool folds = false; float y = -1.0f, a = 0.0f, turn = 0.0f; };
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
    bool any = false; std::function<void (bool)> onAny;   // the effects at the foot: false "Presets only with" (all of the chosen ones and no other), true "Presets with" (at least one of them)
    std::function<void (const PresetWish&)> onWish;   // one's own folders and presets (719)
    void open (std::vector<PresetFolder> f, const juce::String& now)
    {
        all = std::move (f); current = now; currentId = 0; framed = 0.0f; sections.clear(); sections.add (everything); for (const auto& x : all) sections.addIfNotAlreadyThere (x.section); with.clear(); query.clear(); hearts = false; typed.setText ({}, false);
        section = 0; juce::String in; for (const auto& x : all) for (const auto& p : x.items) if (in.isEmpty() && now.isNotEmpty() && p.name == now) { in = keyOf (x); section = sections.indexOf (x.section); if (own (x)) openTo (x.path); }
        if (now.isEmpty() && startsIn >= 0) section = juce::jlimit (0, sections.size() - 1, startsIn); tabs.assign ((size_t) sections.size(), 0.0f); signs.assign ((size_t) everyEffect().size(), 0.0f); chosen = "All"; old.clear(); sift (false); if (in.isNotEmpty() && has (in)) { chosen = in; sift (false); }
        sw = 1; t = 0; gone = 0; closing = false; over = {}; waiting = -1; litItems.clear(); down = juce::jlimit (0, juce::jmax (0, (int) cats.size() - catRows()), at() - 4); dragged = -1; tabFrame = catFrame = {}; for (size_t i = 0; i < list.size(); ++i) if (list[i].name == now) scroll = scrollTo = juce::jlimit (0.0, most(), (double) i - 3);
        typeLook (typed, menuLit (accent()), juce::Justification::centredLeft, juce::Colours::black); typed.setFont (light (25.0f)); resized(); typed.setAlpha (0.0f);
        setVisible (true); toFront (false); juce::Desktop::getInstance().addGlobalMouseListener (&beside); run();
    }
    void close() { if (! isVisible() || closing) return; closing = true; if (typed.hasKeyboardFocus (true)) typed.giveAwayKeyboardFocus(); juce::Desktop::getInstance().removeGlobalMouseListener (&beside); run(); }
    bool isOpen() const { return isVisible() && ! closing; }
    void setCurrent (const juce::String& n) { if (n == current) return; current = n; currentId = 0; framed = 1.0f; run(); }
    R box() const { return R (juce::jmin (boxWide, (float) getWidth() - 16.0f), juce::jmin (boxHigh, (float) getHeight() - 16.0f)).withCentre ({ (float) getWidth() * 0.5f, (float) getHeight() * 0.5f - 2.0f }); }
    void resized() override { const auto b = box(); typed.setBounds (R (b.getX() + inset + 36.0f, b.getY() + 26.0f, 262.0f, 40.0f).toNearestInt()); }
    // (where things are, for the tests and the films too)
    // 0.30.0: Everything stands before Mix, Motion, Time and Mutations, and what is one's own is called My presets. As large as they all fit beside Favorites; where it is very narrow, without how many there are.
    juce::String nameOf (int i) const { return i == sections.size() - 1 ? juce::String ("My presets") : sections[i]; }
    struct Tabs { float size = tabSize, gap = 34.0f; bool count = true; };
    Tabs tabsNow() const
    {
        const float room = heartsAt().getX() - 24.0f - (box().getX() + inset); Tabs z; const auto need = [&] { const auto f = light (z.size), small = body (12.5f); float w = 0; for (int k = 0; k < sections.size(); ++k) w += wide (f, nameOf (k)) + (z.count ? 18.0f + wide (small, juce::String (k < (int) most_.size() ? most_[(size_t) k] : 0)) : 0.0f) + z.gap; return w - z.gap; };
        for (; z.size > 17.0f && need() > room; z.size -= 1.0f) z.gap = juce::jmax (20.0f, z.gap - 2.5f); if (need() > room) { z.count = false; for (z.size = 20.0f; z.size > 14.0f && need() > room;) z.size -= 1.0f; } return z;
    }
    R tabAt (int i) const { const auto b = box(); const auto z = tabsNow(); const auto f = light (z.size), small = body (12.5f); float x = b.getX() + inset; for (int k = 0; k < i; ++k) x += wide (f, nameOf (k)) + (z.count ? 18.0f + wide (small, juce::String (k < (int) most_.size() ? most_[(size_t) k] : 0)) : 0.0f) + z.gap; return { x, b.getY() + 114.0f - 18.0f, wide (f, nameOf (i)), 36.0f }; }
    P sectionAt (int i) const { return tabAt (i).getCentre(); }
    P rowAt (int i) const { const auto b = box(); return { b.getX() + inset + 60.0f, b.getY() + listTop + rowH * ((float) (i - down) + 0.5f) }; }
    // One's own folders (719): how far in a row stands, how wide its name is, its arrow, and the line under them.
    static float inOf (int deep) { return deep <= 0 ? 0.0f : 30.0f + 16.0f * (float) juce::jmin (4, deep - 1); }
    float wideOf (const Cat& c) const { return juce::jmin (wide (light (c.deep > 0 ? 15.5f : rowSize), c.name), listLeft - inset - 62.0f - inOf (c.deep)); }
    P arrowAt (int i) const { const auto& c = cats[(size_t) i]; return { box().getX() + inset + inOf (c.deep) + wideOf (c) + 17.0f + wide (body (12.5f), juce::String (c.count)) + 14.0f, rowAt (i).y }; }
    int catRows() const { return mine() ? rowsShown - 1 : rowsShown; }
    R newFolderAt() const { const auto b = box(); return { b.getX() + inset - 8.0f, b.getY() + listTop + rowH * (float) juce::jlimit (1, rowsShown - 1, (int) cats.size() - down) + 5.0f, 132.0f, 28.0f }; }
    R folderAt (const juce::String& path, bool arrow) const { for (int i = down; i < (int) cats.size() && i < down + catRows(); ++i) if (cats[(size_t) i].key == "/" + path) return arrow ? (cats[(size_t) i].folds ? R (14.0f, 14.0f).withCentre (arrowAt (i)) : R()) : R (wideOf (cats[(size_t) i]), 24.0f).withCentre ({ box().getX() + inset + inOf (cats[(size_t) i].deep) + wideOf (cats[(size_t) i]) * 0.5f, rowAt (i).y }); return {}; }
    const juce::String& chosenKey() const { return chosen; }
    void refresh (std::vector<PresetFolder> f, const juce::String& show, bool go) { all = std::move (f); if (go) { section = sections.size() - 1; openTo (show); chosen = "/" + show; } const double was_ = scroll; sift (go); if (! go) scroll = scrollTo = juce::jlimit (0.0, most(), was_); down = juce::jlimit (0, juce::jmax (0, (int) cats.size() - catRows()), go ? at() - 4 : down); run(); }
    P folderAt (int i) const { return rowAt (i + 1); }   // (All stands before the categories)
    P itemAt (int i) const { const auto b = box(); return { b.getX() + listLeft + 100.0f, b.getY() + listTop + rowH * ((float) (i - scroll) + 0.5f) }; }
    P effectAt (int i) const { const auto b = box(); const float s = (b.getWidth() - 2.0f * inset + 6.0f) / (float) everyEffect().size(); return { b.getX() + inset - 3.0f + s * ((float) i + 0.5f), b.getBottom() - 36.0f }; }
    // Init, "Show my folder" (or "Reset everything") and, in the corner, Close (0.29.0): a click on a preset leaves the menu open now, so one can hear one after the other.
    R wordAt (int i) const   // 0: Init, 1: the one after it, 3: Mutate preset (0.29.0), 2: Close
    {
        const auto b = box(); const auto f = body (14.0f); const float shut = wide (f, "Close"), other = wide (f, "Mutate preset"), last = wide (f, last_()), first = wide (f, "Init"), end = b.getRight() - inset + 6.0f, m = end - shut - 26.0f - other, e = m - 26.0f - last;
        return i == 2 ? R (end - shut, b.getY() + 34.0f, shut, 24.0f) : i == 3 ? R (m, b.getY() + 34.0f, other, 24.0f) : i == 1 ? R (e, b.getY() + 34.0f, last, 24.0f) : R (e - 26.0f - first, b.getY() + 34.0f, first, 24.0f);
    }
    R clearAt() const { const auto b = box(); const float w = wide (body (13.0f), "Clear"); return { b.getRight() - inset + 6.0f - w, b.getBottom() - 81.0f, w, 22.0f }; }
    R withAt (int i) const { const auto b = box(); const auto f = body (13.0f); const float first = wide (f, withWord (0)); return { b.getX() + inset + (i == 0 ? 0.0f : first + 30.0f), b.getBottom() - 80.5f, wide (f, withWord (i)), 21.0f }; }   // 0: all of them, 1: at least one
    static const char* withWord (int i) { return i == 0 ? "Presets only with" : "Presets with"; }
    void setAny (bool e) { if (any == e) return; any = e; if (onAny) onAny (e); if (with.size() < 2) run(); else sift (true); }
    R heartsAt() const { const auto b = box(); const float w = wide (body (14.0f, true), "Favorites"); return { b.getRight() - inset + 6.0f - w - 24.0f, b.getY() + 114.0f - 13.0f, w + 24.0f, 28.0f }; }
    void setHearts (bool h) { hearts = h; sift (true); }
    // The pencil beside a preset of one's own (0.30.0): there while the mouse is on its row.
    float pencils (int i) const { return over.item == i && juce::isPositiveAndBelow (i, (int) list.size()) && list[(size_t) i].file ? lightOf (i) : 0.0f; }
    R pencilAt (int i) const { if (! juce::isPositiveAndBelow (i, (int) list.size()) || ! list[(size_t) i].file) return {}; const auto& it = list[(size_t) i]; const auto b = box(); const float right = b.getRight() - inset - 3.0f, room = right - iconStep * (float) juce::jmin (mostIcons, (int) it.effects.size()) - (b.getX() + listLeft) - 26.0f; return R (22.0f, 24.0f).withCentre ({ b.getX() + listLeft + 26.0f + juce::jmin (room - 22.0f, wide (body (15.5f), it.name)) + (it.name == current ? 24.0f : 17.0f), itemAt (i).y }); }
    int startsIn = -1;   // where it opens while no preset is loaded (-1: Everything)
    void heart (int i) { if (! juce::isPositiveAndBelow (i, (int) list.size())) return; const int id = list[(size_t) i].id; bool now = false; for (auto& f : all) for (auto& x : f.items) if (x.id == id) now = x.heart = ! x.heart; for (auto* l : { &list, &old }) for (auto& x : *l) if (x.id == id) x.heart = now; if (onHeart) onHeart (id, now); if (hearts) { const double was_ = scroll; sift (true); scroll = scrollTo = juce::jlimit (0.0, most(), was_); } repaint(); }
    void setWith (const juce::StringArray& w) { with = w; sift (true); }
    void setQuery (const juce::String& q) { typed.setText (q); }
    juce::StringArray names() const { juce::StringArray n; for (const auto& x : list) n.add (x.name); return n; }
    void paint (juce::Graphics& g) override
    {
        const float op = easeOut (t / 0.30) * (1.0f - soft (gone)); if (op < 0.01f) return; g.fillAll (juce::Colours::black.withAlpha (0.74f * op)); const auto b = box(); g.setColour (juce::Colours::black.withAlpha (op)); g.fillRoundedRectangle (b, 18.0f);
        const auto W = paper(), lit = menuLit (accent()); const auto in = [&] (double i) { return juce::jlimit (0.0f, 1.0f, (float) ((t - 0.05 - 0.018 * i) / 0.28)) * (1.0f - soft (gone)); };
        const auto put = [&] (const juce::String& s, float x, float y, float w, const juce::Font& f, float h, float al, float rest) { if (al < 0.004f) return; g.setColour (W.withAlpha (rest).interpolatedWith (lit, h).withMultipliedAlpha (al)); g.setFont (f); g.drawText (s, R (x, y - 18.0f, w, 36.0f), juce::Justification::centredLeft, true); };
        const auto small = body (12.5f), name = body (15.5f), tab = light (tabsNow().size), row = light (rowSize); const bool counted = tabsNow().count;
        {   // the search
            const P c (b.getX() + inset + 10.0f, b.getY() + 45.0f); g.setColour (W.withAlpha (0.75f * in (0))); g.drawEllipse (R (15.5f, 15.5f).withCentre (c + P (-2.0f, -2.0f)), 2.2f); g.drawLine (c.x + 4.4f, c.y + 4.4f, c.x + 10.6f, c.y + 10.6f, 2.6f);
        }
        for (int i = 0; i < 4; ++i) { const auto r = wordAt (i); put (i == 0 ? juce::String ("Init") : i == 1 ? last_() : i == 2 ? juce::String ("Close") : juce::String ("Mutate preset"), r.getX(), r.getCentreY(), r.getWidth() + 4.0f, body (14.0f), juce::jmax (foot[(size_t) (i == 2 ? 5 : i == 3 ? 8 : i)], i == 0 && current.isEmpty() ? 1.0f : 0.0f), in (1), i == 2 ? 0.80f : 0.50f); }
        // the sections
        for (int i = 0; i < sections.size(); ++i) { const auto r = tabAt (i); put (nameOf (i), r.getX(), r.getCentreY(), r.getWidth() + 6.0f, tab, juce::jmax (i == section ? 1.0f : 0.0f, tabs[(size_t) i] * 0.6f), in (2 + i), 0.55f); if (counted) put (juce::String (counts[(size_t) i]), r.getRight() + 7.0f + 11.0f * juce::jlimit (0.0f, 1.0f, i == section ? 1.0f : 0.0f), r.getCentreY() + 3.0f, 60.0f, small, 0.0f, in (2 + i), 0.38f); }
        if (framesOn().load (std::memory_order_relaxed) && tabFrame.getWidth() > 1.0f) corners (g, tabFrame, lit.withMultipliedAlpha (in (3 + section)), 9.0f, 2.0f);
        {   // only the favorites
            const auto r = heartsAt(); const float a = in (6), h = foot[3]; triad::ui::drawHeart (g, R (17.0f, 15.0f).withCentre ({ r.getX() + 8.5f, r.getCentreY() + 0.5f }), hearts, false, W.withAlpha ((0.55f + 0.4f * h) * a)); g.setColour (W.withAlpha (0.55f + 0.4f * h).interpolatedWith (lit, hearts ? 1.0f : 0.0f).withMultipliedAlpha (a)); g.setFont (body (14.0f, true)); g.drawText ("Favorites", r.withTrimmedLeft (24.0f), juce::Justification::centredLeft, false); if (hearts && framesOn().load (std::memory_order_relaxed)) corners (g, r.expanded (9.0f, 1.0f), lit.withMultipliedAlpha (a), 7.0f, 2.0f);
        }
        // the categories; one's own folders inside each other
        for (int i = down; i < (int) cats.size() && i < down + catRows(); ++i)
        {
            const auto& c = cats[(size_t) i]; const float y = c.y, inX = b.getX() + inset + inOf (c.deep), a = in (6 + i - down) * c.a; const bool on = i == at(), drop = dragged >= 0 && over.cat == i; const float w = wideOf (c), h = juce::isPositiveAndBelow (i, (int) glow.size()) ? glow[(size_t) i] : 0.0f;
            if (c.deep > 0) { g.setColour (W.withAlpha (0.16f * a)); const float X = inX - 21.0f; g.fillRect (R (X, y - 19.0f, 1.2f, 20.0f)); g.fillRect (R (X, y, 9.0f, 1.2f)); }
            put (c.name, inX, y, w + 6.0f, c.deep > 0 ? light (15.5f) : row, juce::jmax (on || drop ? 1.0f : 0.0f, h * 0.6f), a, 0.60f); put (juce::String (c.count), inX + w + (on ? 17.0f : 8.0f), y + 1.0f, 60.0f, small, 0.0f, a, 0.36f); if (drop) corners (g, R (inX - 9.0f, y - 14.0f, w + 18.0f, 29.0f), lit.withMultipliedAlpha (a), 6.5f, 2.0f);
            if (c.folds) { const P m (arrowAt (i).x, y); const bool hot = over.cat == i && over.arrow; juce::Path p; p.startNewSubPath (-1.7f, -3.5f); p.lineTo (1.8f, 0.0f); p.lineTo (-1.7f, 3.5f); g.setColour (W.withAlpha ((hot ? 1.0f : 0.6f) * a)); g.strokePath (p, juce::PathStrokeType (hot ? 2.0f : 1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::rotation (c.turn * juce::MathConstants<float>::halfPi).translated (m.x, m.y)); }
        }
        if (framesOn().load (std::memory_order_relaxed) && catFrame.getWidth() > 1.0f && at() >= down && at() < down + catRows()) corners (g, catFrame, lit.withMultipliedAlpha (in (6 + at() - down)), 6.5f, 2.0f);
        if (mine()) { const auto r = newFolderAt(); const float a = in (9), h = foot[4]; g.setColour (W.withAlpha (0.10f * a)); g.fillRect (R (b.getX() + inset, r.getY() - 6.0f, listLeft - inset - 50.0f, 1.0f)); folderSign (g, { r.getX() + 16.0f, r.getCentreY() }, W.withAlpha ((0.75f + 0.25f * h) * a), lit.withMultipliedAlpha (a)); put ("New folder", r.getX() + 37.0f, r.getCentreY() + 1.0f, 100.0f, body (14.0f, true), 0.0f, a, 0.80f + 0.20f * h); }
        {
            juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (R (b.getX() + listLeft - 6.0f, b.getY() + listTop, b.getWidth() - listLeft, rowH * (float) rowsShown + 1.0f).toNearestInt());
            for (int pass = 0; pass < 2; ++pass)
            {
                const auto& items = pass ? list : old; const float q = pass ? soft (sw) : 1.0f - soft (sw); if (q < 0.01f) continue; const double off = pass ? scroll : oldScroll; const bool tags = pass ? tagged : oldTagged;
                for (int i = juce::jmax (0, (int) off); i < (int) items.size() && (double) i < off + rowsShown + 1; ++i)
                {
                    const auto& it = items[(size_t) i]; const float y = b.getY() + listTop + rowH * ((float) (i - off) + 0.5f), h = pass ? lightOf (i) : 0.0f, now = it.name == current ? 1.0f : 0.0f, al = q * in (7 + i - off); const int n = juce::jmin (mostIcons, (int) it.effects.size()); const float x0 = b.getX() + listLeft, right = b.getRight() - inset + 6.0f - 9.0f, room = right - iconStep * (float) n - x0 - 26.0f;
                    { const bool on = pass && over.item == i && over.heart; triad::ui::drawHeart (g, R (14.0f, 12.5f).withCentre ({ x0 + 7.0f, y + 0.5f }), it.heart, on, W.withAlpha ((0.24f + 0.40f * h) * al)); }
                    if (framesOn().load (std::memory_order_relaxed) && now > 0.5f && (currentId == 0 || currentId == it.id)) corners (g, R (x0 + 17.0f, y - 14.0f, juce::jmin (room, wide (name, it.name)) + 18.0f, 28.0f).expanded (3.0f * framed, 2.0f * framed), lit.withMultipliedAlpha (al * (1.0f - framed)), 6.5f, 2.0f);
                    put (it.name, x0 + 26.0f, y, room, name, now, al, 0.80f + 0.20f * h); if (it.file && pass) if (const float p_ = pencils (i); p_ > 0.01f) { const auto r = pencilAt (i); g.setOpacity (al * p_); triad::ink::drawSign (g, "pencil", r.getCentre(), over.item == i && over.pencil ? lit : W.withAlpha (0.75f), lit, 0.72f); g.setOpacity (1.0f); } if (tags) { const float w = wide (name, it.name) + 10.0f + 10.0f * now + (it.file ? 24.0f * (pass ? pencils (i) : 0.0f) : 0.0f); if (w + 30.0f < room) put (it.tag, x0 + 26.0f + w, y + 1.0f, room - w, small, 0.0f, al, 0.36f); }
                    float x = right; for (int e = n; --e >= 0; x -= iconStep) sign (g, { x, y }, it.effects[(size_t) e], (with.contains (it.effects[(size_t) e]) || now > 0.5f ? lit : W.withAlpha (0.50f + 0.42f * h)).withMultipliedAlpha (al), 18.0f);
                }
                if (items.empty() && pass && ! any && ! with.isEmpty() && query.isEmpty())
                {
                    int more = 0; std::set<juce::String> seen_; for (const auto& f : all) for (const auto& x : f.items) { bool one = false; for (const auto& w : with) one = one || std::find (x.effects.begin(), x.effects.end(), w) != x.effects.end(); if (one && seen_.insert (juce::String (x.id)).second) ++more; }
                    put ("Nothing with only " + with.joinIntoString (" and "), b.getX() + listLeft, b.getY() + listTop + rowH * 0.5f, 520.0f, name, 0.0f, q * in (7), 0.42f); if (more > 0) put (juce::String (more) + (more == 1 ? " preset has" : " presets have") + (with.size() > 1 ? " at least one of them" : " it with other effects") + ": Presets with", b.getX() + listLeft, b.getY() + listTop + rowH * 1.4f, 520.0f, body (13.0f), 0.0f, q * in (7), 0.42f);
                }
                else if (items.empty() && pass) put (query.isEmpty() && with.isEmpty() ? (hearts ? "No favorites here yet" : "Nothing here yet") : "Nothing like that here", b.getX() + listLeft, b.getY() + listTop + rowH * 0.5f, 300.0f, name, 0.0f, q * in (7), 0.42f);
            }
        }
        if (most() > 0) { const float track = rowH * (float) rowsShown - 16.0f, count = (float) list.size(), len = juce::jmax (26.0f, track * (float) rowsShown / count), y = (track - len) * (float) (scroll / most()); g.setColour (W.withAlpha (0.20f * op * soft (sw))); g.fillRoundedRectangle (b.getRight() - 14.0f, b.getY() + listTop + 8.0f + y, 3.0f, len, 1.5f); }
        if (dragged >= 0 && draggedFar) { const auto f = body (14.5f, true); const auto r = R (wide (f, draggedName) + 26.0f, 28.0f).withPosition (was + P (14.0f, 4.0f)); g.setColour (juce::Colours::black.withAlpha (0.92f)); g.fillRoundedRectangle (r, 9.0f); g.setColour (lit); g.setFont (f); g.drawText (draggedName, r, juce::Justification::centred, false); }
        // the effects, to click on and off
        g.setColour (W.withAlpha (0.09f * op)); g.fillRect (R (b.getX() + inset, b.getBottom() - footRule, b.getWidth() - 2.0f * inset, 1.0f)); const float a = in (12); { const float y = b.getBottom() - 70.0f; const auto f = body (13.0f); for (int i = 0; i < 2; ++i) { const auto r = withAt (i); const bool on = any == (i == 1); put (withWord (i), r.getX(), y, r.getWidth() + 4.0f, f, on ? 1.0f : foot[(size_t) (6 + i)] * 0.6f, a, 0.50f); }
            const float from = withAt (1).getRight() + 22.0f, room = clearAt().getX() - 14.0f - from; const auto s = with.joinIntoString (any ? " or " : " and "); if (! with.isEmpty()) put (s, from, y, room, f, 0.0f, a, 0.90f); if (const float x = from + (s.isEmpty() ? 0.0f : wide (f, s) + 10.0f); over.effect >= 0 && ! with.contains (everyEffect()[over.effect]) && x < from + room - 30.0f) put (everyEffect()[over.effect], x, y, from + room - x, f, 0.0f, a * signs[(size_t) over.effect], 0.80f); if (! with.isEmpty()) put ("Clear", clearAt().getX(), y, 60.0f, f, foot[2], a, 0.60f); }
        for (int i = 0; i < everyEffect().size(); ++i) { const bool on = with.contains (everyEffect()[i]); const auto c = effectAt (i); sign (g, c, everyEffect()[i], (on ? lit : W.withAlpha (0.52f + 0.42f * signs[(size_t) i])).withMultipliedAlpha (in (12 + i * 0.4)), on ? 22.0f : 20.0f); if (on && framesOn().load (std::memory_order_relaxed)) corners (g, R (34.0f, 34.0f).withCentre (c), lit.withMultipliedAlpha (a), 6.5f, 2.0f); }
    }
    void paintOverChildren (juce::Graphics& g) override { if (! typed.isEmpty()) return; const float a = juce::jlimit (0.0f, 1.0f, (float) ((t - 0.05) / 0.28)) * (1.0f - soft (gone)); if (a < 0.01f) return; const auto b = box(); g.setColour (paper().withAlpha (0.34f * a)); g.setFont (light (25.0f)); g.drawText ("Search a preset", R (b.getX() + inset + 44.0f, b.getY() + 28.0f, 320.0f, 36.0f), juce::Justification::centredLeft, false); }
    void mouseMove (const juce::MouseEvent& ev) override
    {
        const auto p = ev.getEventRelativeTo (this).position; const auto s = spotAt (p); const auto d = p - was; was = p; if (s.cat >= 0 && ! s.arrow && s.cat != at()) { if (waiting != s.cat || d.x > std::abs (d.y) * 0.25f + 0.5f) held = 0; waiting = s.cat; } else waiting = -1;
        over = s; setMouseCursor (s.any() ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); run();
    }
    // Every click in the window: one beside it closes it. (Apart from the menu itself: a component that is also a listener for the whole window hears its own clicks twice)
    struct Beside final : juce::MouseListener { PresetMenu& menu; explicit Beside (PresetMenu& m) : menu (m) {} void mouseDown (const juce::MouseEvent& e) override { menu.pressed (e); } } beside { *this };
    void pressed (const juce::MouseEvent& e)
    {
        if (closing || t < 0.05 || triad::ink::open() != nullptr) return; if (bar != nullptr && (e.eventComponent == bar || bar->isParentOf (e.eventComponent))) return; const auto p = e.getEventRelativeTo (this).position; if (! box().contains (p)) { close(); return; } if (e.eventComponent == this && typed.hasKeyboardFocus (true)) typed.giveAwayKeyboardFocus();
    }
    // A preset of one's own is dragged into a folder (719); a right-click on it, or on a folder, asks what to do with it.
    void mouseDown (const juce::MouseEvent& ev) override
    {
        dragged = -1; draggedFar = false; if (closing) return; const auto s = spotAt (ev.position); const bool one = s.item >= 0 && list[(size_t) s.item].file; if (! mine() && ! one) return; if (ev.mods.isPopupMenu()) { if (! onWish) return; PresetWish w; w.at = ev.position.toInt(); if (s.item >= 0) { w.kind = PresetWish::presetMenu; w.id = list[(size_t) s.item].id; onWish (w); } else if (s.cat > 0 && mine()) { w.kind = PresetWish::folderMenu; w.path = cats[(size_t) s.cat].key.substring (1); onWish (w); } return; }
        if (mine() && s.item >= 0 && ! s.heart) { dragged = list[(size_t) s.item].id; draggedName = list[(size_t) s.item].name; }
    }
    void mouseDrag (const juce::MouseEvent& ev) override { if (dragged < 0) return; was = ev.position; if (ev.getDistanceFromDragStart() > 6) draggedFar = true; if (! draggedFar) return; over = spotAt (ev.position); if (over.item >= 0) over.item = -1; setMouseCursor (over.cat >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); run(); repaint(); }
    void mouseUp (const juce::MouseEvent& ev) override
    {
        if (const int d = std::exchange (dragged, -1); d >= 0 && draggedFar) { draggedFar = false; const auto s = spotAt (ev.position); if (s.cat >= 0 && onWish) { PresetWish w; w.kind = PresetWish::movePreset; w.id = d; w.path = cats[(size_t) s.cat].key.startsWithChar ('/') ? cats[(size_t) s.cat].key.substring (1) : juce::String(); onWish (w); } repaint(); return; }
        if (ev.eventComponent != this || closing || ! ::triad::wasClick (ev) || ev.mods.isPopupMenu()) return; const auto s = spotAt (ev.position); if (s.item >= 0 && s.pencil) { if (onWish) { PresetWish w; w.at = ev.position.toInt(); w.kind = PresetWish::presetMenu; w.id = list[(size_t) s.item].id; onWish (w); } return; } /* (a click, so that the preset can be dragged from there as well) */ if (s.search) { if (isShowing()) typed.grabKeyboardFocus(); return; } if (s.section >= 0) { toSection (s.section); return; } if (s.cat >= 0) { if (s.arrow) { fold (s.cat); return; } const auto key = cats[(size_t) s.cat].key; if (cats[(size_t) s.cat].folds && opened.count (key) == 0) fold (s.cat); for (int i = 0; i < (int) cats.size(); ++i) if (cats[(size_t) i].key == key) choose (i); return; }
        if (s.foot == 4) { if (onWish) { PresetWish w; w.path = chosen.startsWithChar ('/') ? chosen.substring (1) : juce::String(); onWish (w); } return; }
        if (s.effect >= 0) { const auto& n = everyEffect()[s.effect]; if (with.contains (n)) with.removeString (n); else with.add (n); sift (true); return; } if (s.foot == 2) { with.clear(); sift (true); return; } if (s.foot == 6 || s.foot == 7) { setAny (s.foot == 7); return; }
        if (s.foot == 3) { setHearts (! hearts); return; } if (s.item >= 0 && s.heart) { heart (s.item); return; }
        if (s.foot == 5) { close(); return; } if (s.item >= 0) { load (s.item); return; }
        int id = 0; if (s.foot == 0) id = 1; else if (s.foot == 1) id = mine() ? 2 : 3; else if (s.foot == 8) id = 4; if (id > 0) pick (id);
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (e.eventComponent != this) return; if (e.position.x < box().getX() + listLeft - 16.0f) { rest += w.deltaY * 10.0; const int by = (int) rest; rest -= by; const int now = juce::jlimit (0, juce::jmax (0, (int) cats.size() - catRows()), down - by); if (now != down) { down = now; waiting = -1; catFrame = {}; over = spotAt (e.position); run(); } return; }   // (one's own folders can be more than there is room for)
        scrollTo = juce::jlimit (0.0, most(), scrollTo - (double) w.deltaY * 14.0); run();
    }
    void toSection (int i) { if (i == section || ! juce::isPositiveAndBelow (i, sections.size())) return; section = i; chosen = "All"; waiting = -1; down = 0; rest = 0; catFrame = {}; sift (true); }
    void choose (int i) { waiting = -1; if (i == at() || ! juce::isPositiveAndBelow (i, (int) cats.size())) return; chosen = cats[(size_t) i].key; sift (true); }
    // A folder opens or closes; what is chosen inside a closed one: the folder itself.
    void fold (int i) { if (! juce::isPositiveAndBelow (i, (int) cats.size()) || ! cats[(size_t) i].folds) return; const auto key = cats[(size_t) i].key; if (opened.erase (key) == 0) opened.insert (key); else if (chosen.startsWith (key + "/")) { chosen = key; sift (true); return; } const double was_ = scroll; sift (false); scroll = scrollTo = juce::jlimit (0.0, most(), was_); over = {}; run(); }
private:
    struct Row { juce::String name, tag; std::vector<juce::String> effects; int id = 0; bool heart = false, file = false; };   // file: one of one's own (or a mutation): it can be named, moved and deleted
    struct Spot { int section = -1, cat = -1, item = -1, effect = -1, foot = -1; bool search = false, heart = false, arrow = false, pencil = false; bool any() const { return section >= 0 || cat >= 0 || item >= 0 || effect >= 0 || foot >= 0; } };
    // An effect's icon; Triad Time's and Triad Volume's are the rings of their button (526).
    static void sign (juce::Graphics& g, P c, const juce::String& type, juce::Colour ink, float size)
    {
        if (type == "Triad Time" || type == "Triad Volume") triad::moving::drawRings (g, R (size * 1.25f, size * 0.86f).withCentre (c), 0.0, ink, type == "Triad Volume", 1.0f, 1.0f, 1.2f); else fxart::drawIcon (g, R (size, size).withCentre (c), type, ink);
    }
    bool fits (const PresetFolder& f, const PresetFolder::Item& x) const
    {
        if (hearts && ! x.heart) return false; int there = 0; for (const auto& w : with) there += std::find (x.effects.begin(), x.effects.end(), w) != x.effects.end(); if (any ? there == 0 && ! with.isEmpty() : there < with.size()) return false; if (! any && ! with.isEmpty()) for (const auto& w : x.effects) if (! with.contains (w)) return false; /* (0.31.0: "only with" means it: all of them, and nothing else) */ juce::StringArray q; q.addTokens (query, " ", ""); for (const auto& w : q) if (w.isNotEmpty() && ! x.name.containsIgnoreCase (w) && ! f.name.containsIgnoreCase (w)) return false; return true;
    }
    int at() const { for (size_t i = 0; i < cats.size(); ++i) if (cats[i].key == chosen) return (int) i; return 0; }
    bool has (const juce::String& key) const { return std::any_of (cats.begin(), cats.end(), [&key] (const Cat& c) { return c.key == key; }); }
    bool own (const PresetFolder& f) const { return ! sections.isEmpty() && f.section == sections[sections.size() - 1]; }
    juce::String keyOf (const PresetFolder& f) const { return own (f) ? "/" + f.path : f.name; }
    static bool within (const juce::String& path, const juce::String& key) { return key == "/" ? path.isEmpty() : "/" + path == key || ("/" + path).startsWith (key + "/"); }   // (what is in no folder is only its own row's)
    void openTo (const juce::String& path) { for (auto up = path.upToLastOccurrenceOf ("/", false, false); up.isNotEmpty() && up != path; up = up.containsChar ('/') ? up.upToLastOccurrenceOf ("/", false, false) : juce::String()) opened.insert ("/" + up); }
    // What is shown, from the section, the category, what is typed and which effects are on.
    void sift (bool softly)
    {
        old = list; oldScroll = scroll; oldTagged = tagged; const auto count = [this] { counts.assign ((size_t) sections.size(), 0); most_.assign ((size_t) sections.size(), 0); for (const auto& f : all) for (const auto& x : f.items) { const auto k = (size_t) juce::jmax (0, sections.indexOf (f.section)); ++most_[k]; ++most_[0]; if (fits (f, x)) { ++counts[k]; ++counts[0]; } } }; count(); const bool sifted = query.isNotEmpty() || ! with.isEmpty() || hearts;
        if (sifted && juce::isPositiveAndBelow (section, (int) counts.size()) && counts[(size_t) section] == 0) for (size_t i = 0; i < counts.size(); ++i) if (counts[i] > 0) { section = (int) i; chosen = "All"; catFrame = {}; break; }   // nothing here, but there: go there
        const auto before = cats; cats.clear(); const auto row = [&] (const juce::String& n, const juce::String& key, int count_, int deep, bool folds) { Cat c; c.name = n; c.key = key; c.count = count_; c.deep = deep; c.folds = folds; cats.push_back (c); }; row ("All", "All", juce::isPositiveAndBelow (section, (int) counts.size()) ? counts[(size_t) section] : 0, 0, false);
        if (section == 0) { for (int k = 1; k < sections.size(); ++k) if (counts[(size_t) k] > 0 || ! sifted) row (nameOf (k), sections[k], counts[(size_t) k], 0, false); }
        else if (! mine()) { for (const auto& f : all) if (f.section == sections[section]) { int n = 0; for (const auto& x : f.items) n += fits (f, x); if (n > 0 || ! sifted) row (f.name, f.name, n, 0, false); } }
        else
        {
            // One's own: the folders in each other, those that are open; while something is looked for, all with something in them. What is in no folder has a row of its own when there is any.
            int folders = 0; for (const auto& f : all) folders += own (f) && f.path.isNotEmpty(); for (const auto& f : all) if (own (f))
            {
                const auto key = keyOf (f); int n = 0; bool folds = false; for (const auto& o : all) if (own (o)) { if (within (o.path, key)) for (const auto& x : o.items) n += fits (o, x); folds = folds || (key != "/" && o.path.startsWith (f.path + "/")); } if (key == "/" ? n == 0 && folders > 0 : n == 0 && sifted) continue;
                bool seen = true; if (! sifted) for (auto up = f.path; up.containsChar ('/');) { up = up.upToLastOccurrenceOf ("/", false, false); seen = seen && opened.count ("/" + up) > 0; } if (seen) row (f.name, key, n, juce::StringArray::fromTokens (f.path, "/", "").size() - 1, folds);
            }
        }
        for (auto& c : cats) { bool was_ = false; for (const auto& o : before) if (o.key == c.key) { c.y = o.y; c.a = o.a; c.turn = o.turn; was_ = true; } if (! was_ && c.deep > 0 && ! before.empty()) for (const auto& o : before) if (c.key.startsWith (o.key + "/")) c.y = o.y; }   // (a folder that opens: what is in it comes out of it)
        if (! has (chosen)) chosen = "All";
        tagged = section == 0 || mine() ? cats.size() > 1 : chosen == "All" && cats.size() > 2; list.clear(); for (const auto& f : all) if (section == 0 ? chosen == "All" || f.section == chosen : f.section == sections[section] && (chosen == "All" || (own (f) ? within (f.path, chosen) : f.name == chosen))) for (const auto& x : f.items) if (fits (f, x)) list.push_back ({ x.name, own (f) ? (f.path.isEmpty() && section == 0 ? juce::String ("My presets") : f.path.replace ("/", " / ")) : section == 0 && chosen == "All" ? f.section + ", " + f.name : f.name, x.effects, x.id, x.heart, f.section == "Mutations" || own (f) });
        glow.resize (cats.size(), 0.0f); down = juce::jlimit (0, juce::jmax (0, (int) cats.size() - catRows()), down); scroll = scrollTo = 0; litItems.clear(); if (softly) { sw = 0; over.item = -1; run(); }
    }
    void pick (int id) { close(); if (onPick) onPick (id); }
    // A preset is loaded and the menu stays (0.29.0, Thomas: "when clicking a preset i dont want the dropdown menu to close yet"): it is lit and framed, and the frame glides to it.
    void load (int i) { if (! juce::isPositiveAndBelow (i, (int) list.size())) return; const auto one = list[(size_t) i]; current = one.name; currentId = one.id; framed = 1.0f; run(); juce::Component::SafePointer<PresetMenu> safe (this); if (onPick) onPick (one.id); if (safe != nullptr) { current = one.name; repaint(); } }
    double most() const { return juce::jmax (0, (int) list.size() - rowsShown); }
    bool mine() const { return section == sections.size() - 1; }
    bool looking() const { return query.isNotEmpty() || ! with.isEmpty() || hearts; }
    juce::String last_() const { return mine() ? "Show my folder" : "Reset everything"; }
    float lightOf (int i) const { for (const auto& l : litItems) if (l.first == i) return l.second; return 0.0f; }
    void run() { if (! isTimerRunning()) { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); } }
    void timerCallback() override { const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.08, (now - last) * 0.001); last = now; if (! step (dt)) stopTimer(); }
    bool step (double dt)
    {
        bool busy = false; const auto to = [&] (float& v, bool on) { const float want = on ? 1.0f : 0.0f; if (std::abs (want - v) < 0.01f) { v = want; return; } v += (want - v) * (float) (1.0 - std::exp (-dt * 18.0)); busy = true; };
        // the frames glide to what is chosen
        const auto glide = [&] (R& r, R want) { if (r.getWidth() < 1.0f) { r = want; return; } const float k = (float) (1.0 - std::exp (-dt * 20.0)); const auto go = [&] (float a, float b) { return std::abs (b - a) < 0.2f ? b : a + (b - a) * k; }; const R n (go (r.getX(), want.getX()), go (r.getY(), want.getY()), go (r.getWidth(), want.getWidth()), go (r.getHeight(), want.getHeight())); if (n != want) busy = true; r = n; };
        if (juce::isPositiveAndBelow (section, sections.size())) glide (tabFrame, tabAt (section).expanded (11.0f, 1.0f)); if (! cats.empty()) { const auto& c = cats[(size_t) at()]; glide (catFrame, R (box().getX() + inset + inOf (c.deep) - 9.0f, rowAt (at()).y - 14.0f, wideOf (c) + 18.0f, 29.0f)); }
        for (int i = 0; i < (int) cats.size(); ++i) { auto& c = cats[(size_t) i]; const float want = rowAt (i).y, k = (float) (1.0 - std::exp (-dt * 20.0)), turned = c.folds && (opened.count (c.key) > 0 || looking()) ? 1.0f : 0.0f; if (c.y < 0.0f || (c.deep == 0 && c.a <= 0.0f)) { c.y = want; c.a = 1.0f; } if (std::abs (want - c.y) > 0.3f) { c.y += (want - c.y) * k; busy = true; } else c.y = want; if (c.a < 0.99f) { c.a += (1.0f - c.a) * k; busy = true; } else c.a = 1.0f; if (std::abs (turned - c.turn) > 0.01f) { c.turn += (turned - c.turn) * k; busy = true; } else c.turn = turned; }
        if (framed > 0.0f) { framed = juce::jmax (0.0f, framed - (float) (dt / 0.16)); busy = true; } if (t < 1.2) { t += dt; busy = true; } if (sw < 1.0) { sw = juce::jmin (1.0, sw + dt / 0.20); busy = true; }
        typed.setAlpha (juce::jlimit (0.0f, 1.0f, (float) (t / 0.3)) * (1.0f - soft (gone))); if (closing) { gone += dt / 0.22; if (gone >= 1) { setVisible (false); closing = false; return false; } busy = true; }
        if (waiting >= 0) { held += dt; busy = true; if (held > 0.09) choose (waiting); }   // resting on it for a moment: on the way to a preset one crosses other categories
        for (size_t i = 0; i < tabs.size(); ++i) to (tabs[i], (int) i == over.section); for (size_t i = 0; i < glow.size(); ++i) to (glow[i], (int) i == over.cat); for (int i = 0; i < (int) foot.size(); ++i) to (foot[(size_t) i], over.foot == i); for (size_t i = 0; i < signs.size(); ++i) to (signs[i], (int) i == over.effect);
        if (over.item >= 0 && std::none_of (litItems.begin(), litItems.end(), [this] (const auto& l) { return l.first == over.item; })) litItems.push_back ({ over.item, 0.0f });
        for (auto& l : litItems) to (l.second, l.first == over.item); litItems.erase (std::remove_if (litItems.begin(), litItems.end(), [this] (const auto& l) { return l.second <= 0.0f && l.first != over.item; }), litItems.end());
        if (std::abs (scrollTo - scroll) > 0.004) { scroll += (scrollTo - scroll) * (1.0 - std::exp (-dt * 16.0)); busy = true; } else scroll = scrollTo;
        repaint(); return busy;
    }
    Spot spotAt (P p) const
    {
        Spot s; const auto b = box(); if (! b.contains (p)) return s; for (int i = 0; i < 4; ++i) if (wordAt (i).expanded (10.0f, 6.0f).contains (p)) { s.foot = i == 2 ? 5 : i == 3 ? 8 : i; return s; } const float y = p.y - b.getY();
        if (y < 80.0f) { s.search = p.x < b.getX() + 345.0f; return s; } if (y < listTop - 8.0f) { if (heartsAt().expanded (10.0f, 6.0f).contains (p)) { s.foot = 3; return s; } for (int i = 0; i < sections.size(); ++i) if (tabAt (i).expanded (14.0f, 8.0f).contains (p)) s.section = i; return s; }
        if (p.y > b.getBottom() - footRule) { if (! with.isEmpty() && clearAt().expanded (12.0f, 5.0f).contains (p)) { s.foot = 2; return s; } for (int i = 0; i < 2; ++i) if (withAt (i).expanded (12.0f, 5.0f).contains (p)) { s.foot = 6 + i; return s; } for (int i = 0; i < everyEffect().size(); ++i) if (R (38.0f, 44.0f).withCentre (effectAt (i)).contains (p)) s.effect = i; return s; }
        if (mine() && newFolderAt().contains (p)) { s.foot = 4; return s; } const int row = (int) std::floor ((y - listTop) / rowH); if (row < 0 || row >= rowsShown) return s; if (p.x < b.getX() + listLeft - 16.0f) { if (row < catRows() && juce::isPositiveAndBelow (row + down, (int) cats.size())) { s.cat = row + down; s.arrow = cats[(size_t) s.cat].folds && std::abs (p.x - arrowAt (s.cat).x) < 13.0f; } return s; }
        const int i = (int) std::floor ((y - listTop) / rowH + scroll); if (juce::isPositiveAndBelow (i, (int) list.size())) { s.item = i; s.heart = p.x < b.getX() + listLeft + 20.0f; s.pencil = pencilAt (i).contains (p); } return s;
    }
    juce::TextEditor typed; std::vector<PresetFolder> all; juce::StringArray sections, with; juce::String current, query, chosen { "All" }; std::vector<int> counts, most_; const juce::String everything { "Everything" }; std::vector<Cat> cats; std::set<juce::String> opened; int dragged = -1; bool draggedFar = false; juce::String draggedName; std::vector<Row> list, old; Spot over; P was; R tabFrame, catFrame;
    int section = 0, waiting = -1, down = 0; double rest = 0, t = 0, sw = 1, gone = 0, held = 0, last = 0, scroll = 0, scrollTo = 0, oldScroll = 0; bool closing = false, hearts = false, tagged = false, oldTagged = false; std::vector<float> tabs, glow, signs, foot { 0, 0, 0, 0, 0, 0, 0, 0, 0 }; std::vector<std::pair<int, float>> litItems; int currentId = 0; float framed = 0.0f;   // currentId: which one of that name was clicked (0: any); framed: its frame is on its way in
};
}
void setPresetMenuWish (juce::Component& c, std::function<void (const PresetWish&)> f) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->onWish = std::move (f); }
void refreshPresetMenu (juce::Component& c, const std::vector<PresetFolder>& f, const juce::String& show) { if (auto* b = dynamic_cast<PresetMenu*> (&c); b != nullptr && b->isOpen()) b->refresh (f, show, show.isNotEmpty()); }
juce::Rectangle<float> presetMenuFolder (const juce::Component& c, const juce::String& path, bool arrow) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr ? b->folderAt (path, arrow) : juce::Rectangle<float>(); }
juce::Rectangle<float> presetMenuNewFolder (const juce::Component& c) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr ? b->newFolderAt() : juce::Rectangle<float>(); }
juce::Rectangle<float> presetMenuMutate (const juce::Component& c) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr ? b->wordAt (3) : juce::Rectangle<float>(); }
juce::Rectangle<float> presetMenuPencil (const juce::Component& c, int item) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr ? b->pencilAt (item) : juce::Rectangle<float>(); }
juce::Rectangle<float> presetMenuClose (const juce::Component& c) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr ? b->wordAt (2) : juce::Rectangle<float>(); }
juce::String presetMenuChosen (const juce::Component& c) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr ? b->chosenKey() : juce::String(); }
juce::Rectangle<float> presetMenuWith (const juce::Component& c, bool only) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr ? b->withAt (only ? 0 : 1) : juce::Rectangle<float>(); }
juce::StringArray presetMenuEffects() { return everyEffect(); }
void setPresetMenuAny (juce::Component& c, bool any, std::function<void (bool)> changed) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) { b->any = any; b->onAny = std::move (changed); } }
void siftPresetMenuHearts (juce::Component& c, bool only) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->setHearts (only); }
void heartPresetMenu (juce::Component& c, int item) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->heart (item); }
std::unique_ptr<juce::Component> makePresetMenu (juce::Component& bar, std::function<void (int)> onPick, std::function<void (int, bool)> onHeart) { init(); auto b = std::make_unique<PresetMenu>(); b->bar = &bar; b->onPick = std::move (onPick); b->onHeart = std::move (onHeart); return b; }
void openPresetMenu (juce::Component& c, const std::vector<PresetFolder>& folders, const juce::String& current) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->open (folders, current); }
void closePresetMenu (juce::Component& c) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->close(); }
bool isPresetMenuOpen (const juce::Component& c) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr && b->isOpen(); }
void setPresetMenuCurrent (juce::Component& c, const juce::String& name) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->setCurrent (name); }
juce::Point<float> presetMenuSpot (const juce::Component& c, int folder, int item, int section) { auto* b = dynamic_cast<const PresetMenu*> (&c); if (b == nullptr) return {}; return section >= 100 ? b->effectAt (section - 100) : section == 99 ? b->sectionAt (0) : section >= 0 ? b->sectionAt (section + 1) : folder >= 0 ? b->folderAt (folder) : b->itemAt (item); }
void siftPresetMenu (juce::Component& c, const juce::StringArray& effects, const juce::String& typed) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) { b->setQuery (typed); b->setWith (effects); } }
juce::StringArray presetMenuNames (const juce::Component& c) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr ? b->names() : juce::StringArray(); }
juce::Rectangle<float> presetMenuBox (const juce::Component& c) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr ? b->box() : juce::Rectangle<float>(); }
}
