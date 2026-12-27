// Triad's preset menu (0.27.0): Sound Stitch's (PresetBox, his pick 300: folders on the left, their presets on the right, each with the icons of its effects) with a line over it for
// Triad's sections, Mix, Motion, Time and one's own (Thomas: "make a separate section in the presets with routing to the LFOs"), and room for hundreds in a folder. Compiled with
// SoundStitch/Source on the include path, for its colours, type and the effects' icons (FxArt). Only Triad has it.
#include "Ui.h"
#include "FxArt.h"
#include "StitchBridge.h"

namespace stitch
{
namespace
{
using namespace ss::ui; using R = juce::Rectangle<float>; using P = juce::Point<float>;
constexpr float rowH = 42.0f, topH = 58.0f, footH = 44.0f, boxWide = 640.0f, leftWide = 232.0f, iconStep = 27.0f; constexpr int rowsShown = 9, mostIcons = 6;
float soft (double u) { const float x = juce::jlimit (0.0f, 1.0f, (float) u); return x * x * (3.0f - 2.0f * x); }
float easeOut (double u) { const float x = 1.0f - juce::jlimit (0.0f, 1.0f, (float) u); return 1.0f - x * x * x; }
class PresetMenu final : public juce::Component, private juce::Timer
{
public:
    PresetMenu() { setVisible (false); }
    ~PresetMenu() override { juce::Desktop::getInstance().removeGlobalMouseListener (this); }
    juce::Component* bar = nullptr;             // the top bar's name: a click there is its own business
    std::function<void (int)> onPick;           // an item's id; 1: Init, 2: show my folder, 3: reset everything
    void open (std::vector<PresetFolder> f, const juce::String& now)
    {
        all = std::move (f); current = now; sections.clear(); for (const auto& x : all) sections.addIfNotAlreadyThere (x.section);
        section = 0; int in = -1; for (size_t i = 0; i < all.size(); ++i) for (const auto& p : all[i].items) if (in < 0 && p.name == now) { in = (int) i; section = sections.indexOf (all[i].section); }
        rows(); chosen = 0; for (size_t i = 0; i < folders.size(); ++i) if (folders[i] == in) chosen = (int) i;
        before = -1; sw = 1; t = 0; gone = 0; closing = false; over = {}; waiting = -1; scroll = scrollTo = 0; words.assign ((size_t) sections.size(), 0.0f); litItems.clear(); down = juce::jlimit (0, juce::jmax (0, (int) folders.size() - rowsShown), chosen - 4); foot = { 0.0f, 0.0f };
        if (auto* x = shown()) for (size_t i = 0; i < x->items.size(); ++i) if (x->items[i].name == now) scroll = scrollTo = juce::jlimit (0.0, most(), (double) i - 3);
        setVisible (true); toFront (false); juce::Desktop::getInstance().addGlobalMouseListener (this); run();
    }
    void close() { if (! isVisible() || closing) return; closing = true; juce::Desktop::getInstance().removeGlobalMouseListener (this); run(); }
    bool isOpen() const { return isVisible() && ! closing; }
    void setCurrent (const juce::String& n) { current = n; repaint(); }
    R box() const { return { (float) getWidth() - boxWide - 18.0f, 8.0f, boxWide, topH + rowH * (float) rowsShown + footH + 8.0f }; }
    P sectionAt (int i) const { const auto b = box(); float x = b.getX() + 34.0f; const auto f = light (21.0f); for (int k = 0; k < i; ++k) x += wide (f, sections[k]) + 34.0f; return { x + wide (f, sections[i]) * 0.5f, b.getY() + 33.0f }; }
    P folderAt (int i) const { const auto b = box(); return { b.getX() + leftWide * 0.5f, b.getY() + topH + rowH * ((float) (i - down) + 0.5f) }; }
    P itemAt (int i) const { const auto b = box(); return { b.getX() + leftWide + 120.0f, b.getY() + topH + rowH * ((float) (i - scroll) + 0.5f) }; }
    int numSections() const { return sections.size(); }
    void paint (juce::Graphics& g) override
    {
        const float op = easeOut (t / 0.38) * (1.0f - soft (gone)); if (op < 0.01f || all.empty()) return; g.fillAll (juce::Colours::black.withAlpha (0.55f * op));
        const auto b = box(), m = b.translated (0.0f, -10.0f * (1.0f - op)); juce::DropShadow (juce::Colours::black.withAlpha (0.75f * op), 34, { 0, 12 }).drawForRectangle (g, m.toNearestInt()); g.setColour (ss::ui::menuBack().withAlpha (op)); g.fillRoundedRectangle (m, 16.0f);
        const auto W = ss::ui::paper(), lit = ss::ui::menuLit (ss::ui::accent()); const float up = m.getY() - b.getY(); const auto in = [&] (double i) { return juce::jlimit (0.0f, 1.0f, (float) ((t - 0.05 - 0.022 * i) / 0.28)) * (1.0f - soft (gone)); };
        const auto put = [&] (const juce::String& s, float x, float y, float w, const juce::Font& f, float h, float al, float rest) { g.setColour (W.withAlpha (rest).interpolatedWith (lit, h).withMultipliedAlpha (al)); g.setFont (f); g.drawText (s, R (x, y - 15.0f + up, w, 30.0f), juce::Justification::centredLeft, true); };
        for (int i = 0; i < sections.size(); ++i) { const auto f = light (21.0f); const float w = wide (f, sections[i]); put (sections[i], sectionAt (i).x - w * 0.5f, sectionAt (i).y, w + 6.0f, f, words[(size_t) i], in (i), 0.60f); }
        const auto name = ss::ui::body (15.0f);
        for (int i = down; i < (int) folders.size() && i < down + rowsShown; ++i) put (all[(size_t) folders[(size_t) i]].name, b.getX() + 34.0f, folderAt (i).y, leftWide - 34.0f, name, juce::isPositiveAndBelow (i, (int) glow.size()) ? glow[(size_t) i] : 0.0f, in (2 + i - down), 0.82f);
        {
            juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (R (b.getX() + leftWide - 6.0f, m.getY() + topH, boxWide - leftWide, rowH * (float) rowsShown + 1.0f).toNearestInt());
            for (int pass = 0; pass < 2; ++pass)
            {
                const int f = pass ? (shown() != nullptr ? folders[(size_t) chosen] : -1) : before; const float q = pass ? soft (sw) : 1.0f - soft (sw); if (f < 0 || q < 0.01f || f >= (int) all.size()) continue; const auto& items = all[(size_t) f].items; const double off = pass ? scroll : 0.0;
                for (int i = juce::jmax (0, (int) off); i < (int) items.size() && (double) i < off + rowsShown + 1; ++i)
                {
                    const auto& it = items[(size_t) i]; const float y = b.getY() + topH + rowH * ((float) (i - off) + 0.5f), h = pass ? juce::jmax (lightOf (i), it.name == current ? 1.0f : 0.0f) : 0.0f, al = q * in (4 + i - off) * (pass && before >= 0 ? juce::jlimit (0.0f, 1.0f, (float) (sw - 0.12 * (i - off) * 0.3) * 1.6f) : 1.0f);
                    const int n = juce::jmin (mostIcons, (int) it.effects.size()); put (it.name, b.getX() + leftWide + 8.0f * (1.0f - q), y, boxWide - leftWide - 34.0f - iconStep * (float) n, name, h, al, 0.82f);
                    float x = b.getRight() - 38.0f; for (int e = n; --e >= 0; x -= iconStep) sign (g, { x, y + up }, it.effects[(size_t) e], W.withAlpha (0.42f).interpolatedWith (lit, h).withMultipliedAlpha (al));
                }
                if (items.empty()) put ("Nothing here yet", b.getX() + leftWide, b.getY() + topH + rowH * 0.5f, 250.0f, name, 0.0f, q * in (4), 0.42f);
            }
        }
        if (most() > 0)   // where one is among them: a thin line at the edge
        {
            const float track = rowH * (float) rowsShown - 16.0f, count = (float) shown()->items.size(), len = juce::jmax (26.0f, track * (float) rowsShown / count), at = (track - len) * (float) (scroll / most()); g.setColour (W.withAlpha (0.20f * op * soft (sw))); g.fillRoundedRectangle (b.getRight() - 12.0f, m.getY() + topH + 8.0f + at, 3.0f, len, 1.5f);
        }
        const float y = b.getY() + topH + rowH * (float) rowsShown + footH * 0.5f; const auto small = ss::ui::body (14.0f); put ("Init", b.getX() + leftWide, y, 80.0f, small, juce::jmax (foot[0], current.isEmpty() ? 1.0f : 0.0f), in (10), 0.50f);
        const juce::String s = last_(); const float w = wide (small, s); put (s, b.getRight() - 30.0f - w, y, w + 4.0f, small, foot[1], in (11), 0.50f);
    }
    void mouseMove (const juce::MouseEvent& ev) override
    {
        const auto p = ev.getEventRelativeTo (this).position; const auto s = spotAt (p); const auto d = p - was; was = p;
        if (s.folder >= 0 && s.folder != chosen) { if (waiting != s.folder || d.x > std::abs (d.y) * 0.25f + 0.5f) held = 0; waiting = s.folder; } else waiting = -1;
        over = s; setMouseCursor (s.item >= 0 || s.foot >= 0 || s.folder >= 0 || s.section >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); run();
    }
    void mouseDown (const juce::MouseEvent& e) override   // (hears every click in the window: one beside it closes it)
    {
        if (closing || t < 0.05) return; if (bar != nullptr && (e.eventComponent == bar || bar->isParentOf (e.eventComponent))) return; if (! box().contains (e.getEventRelativeTo (this).position)) close();
    }
    void mouseUp (const juce::MouseEvent& ev) override
    {
        if (ev.eventComponent != this || closing || ! ev.mouseWasClicked()) return; const auto s = spotAt (ev.position); if (s.section >= 0) { toSection (s.section); return; } if (s.folder >= 0) { choose (s.folder); return; }
        int id = 0; if (s.item >= 0) id = shown()->items[(size_t) s.item].id; else if (s.foot == 0) id = 1; else if (s.foot == 1) id = mine() ? 2 : 3;
        if (id > 0) { close(); if (onPick) onPick (id); }
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { if (e.eventComponent != this || shown() == nullptr) return;
        if (e.position.x < box().getX() + leftWide - 10.0f) { rest += w.deltaY * 5.0; const int by = (int) rest; rest -= by; const int now = juce::jlimit (0, juce::jmax (0, (int) folders.size() - rowsShown), down - by); if (now != down) { down = now; waiting = -1; over = spotAt (e.position); run(); } return; }   // (one's own folders can be more than there is room for)
        scrollTo = juce::jlimit (0.0, most(), scrollTo - (double) w.deltaY * 7.0); run(); }
    void toSection (int i) { if (i == section || ! juce::isPositiveAndBelow (i, sections.size())) return; before = shown() != nullptr ? folders[(size_t) chosen] : -1; section = i; rows(); chosen = 0; waiting = -1; sw = 0; scroll = scrollTo = 0; litItems.clear(); run(); }
private:
    struct Spot { int section = -1, folder = -1, item = -1, foot = -1; };
    static float wide (const juce::Font& f, const juce::String& s) { return juce::GlyphArrangement::getStringWidth (f, s); }
    static juce::Font light (float h) { return ss::ui::light (h); }
    // An effect's icon; Triad Time's is the half circle of its Time and Volume button (534; Thomas: "that like half circle thing").
    static void sign (juce::Graphics& g, P c, const juce::String& type, juce::Colour ink)
    {
        if (type != "Triad Time") { fxart::drawIcon (g, R (18.0f, 18.0f).withCentre (c), type, ink); return; }
        // (at this size three rings are left of its six, and a slit between Time and Volume)
        const float foot_ = c.y + 5.6f; juce::Path arcs; for (const float r : { 3.4f, 6.7f, 10.0f }) for (const int side : { -1, 1 }) for (int k = 0; k <= 16; ++k) { const float a = juce::MathConstants<float>::halfPi * (float) k / 16.0f; const P z (c.x + (float) side * (1.1f + r * std::sin (a)), foot_ - r * std::cos (a)); if (k == 0) arcs.startNewSubPath (z); else arcs.lineTo (z); }
        g.setColour (ink); g.strokePath (arcs, juce::PathStrokeType (1.7f));
    }
    const PresetFolder* shown() const { return juce::isPositiveAndBelow (chosen, (int) folders.size()) ? &all[(size_t) folders[(size_t) chosen]] : nullptr; }
    double most() const { return shown() != nullptr ? juce::jmax (0, (int) shown()->items.size() - rowsShown) : 0; }
    bool mine() const { return section == sections.size() - 1; }
    juce::String last_() const { return mine() ? "Show my folder" : "Reset everything"; }
    void rows() { folders.clear(); down = 0; rest = 0; for (size_t i = 0; i < all.size(); ++i) if (all[i].section == sections[section]) folders.push_back ((int) i); glow.assign (folders.size(), 0.0f); }
    float lightOf (int i) const { for (const auto& l : litItems) if (l.first == i) return l.second; return 0.0f; }
    void run() { if (! isTimerRunning()) { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); } }
    void timerCallback() override { const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.08, (now - last) * 0.001); last = now; if (! step (dt)) stopTimer(); }
    void choose (int i) { waiting = -1; if (i == chosen || ! juce::isPositiveAndBelow (i, (int) folders.size())) return; before = folders[(size_t) chosen]; chosen = i; sw = 0.001; scroll = scrollTo = 0; litItems.clear(); run(); }
    bool step (double dt)
    {
        bool busy = false; const auto to = [&] (float& v, bool on) { const float want = on ? 1.0f : 0.0f; if (std::abs (want - v) < 0.01f) { v = want; return; } v += (want - v) * (float) (1.0 - std::exp (-dt * 18.0)); busy = true; };
        if (t < 1.2) { t += dt; busy = true; } if (sw < 1.6) { sw += dt / 0.20; busy = true; }
        if (closing) { gone += dt / 0.22; if (gone >= 1) { setVisible (false); closing = false; return false; } busy = true; }
        if (waiting >= 0) { held += dt; busy = true; if (held > 0.09) choose (waiting); }   // resting on it for a moment: on the way to a preset one crosses other folders
        for (size_t i = 0; i < words.size(); ++i) to (words[i], (int) i == section || (int) i == over.section); for (size_t i = 0; i < glow.size(); ++i) to (glow[i], (int) i == chosen || (int) i == over.folder); for (int i = 0; i < 2; ++i) to (foot[(size_t) i], over.foot == i);
        if (over.item >= 0 && std::none_of (litItems.begin(), litItems.end(), [this] (const auto& l) { return l.first == over.item; })) litItems.push_back ({ over.item, 0.0f });
        for (auto& l : litItems) to (l.second, l.first == over.item); litItems.erase (std::remove_if (litItems.begin(), litItems.end(), [this] (const auto& l) { return l.second <= 0.0f && l.first != over.item; }), litItems.end());
        if (std::abs (scrollTo - scroll) > 0.004) { scroll += (scrollTo - scroll) * (1.0 - std::exp (-dt * 16.0)); busy = true; } else scroll = scrollTo;
        repaint(); return busy;
    }
    Spot spotAt (P p) const
    {
        Spot s; const auto b = box(); if (! b.contains (p)) return s; const float y = p.y - b.getY() - topH; if (y < 0) { for (int i = 0; i < sections.size(); ++i) if (std::abs (p.x - sectionAt (i).x) < wide (light (21.0f), sections[i]) * 0.5f + 14.0f) s.section = i; return s; }
        const int row = (int) std::floor (y / rowH); if (p.x < b.getX() + leftWide - 10.0f) { if (row < rowsShown && juce::isPositiveAndBelow (row + down, (int) folders.size())) s.folder = row + down; return s; }
        if (row < rowsShown) { const int i = (int) std::floor (y / rowH + scroll); if (shown() != nullptr && juce::isPositiveAndBelow (i, (int) shown()->items.size())) s.item = i; }
        else s.foot = p.x < b.getX() + leftWide + 100.0f ? 0 : 1;
        return s;
    }
    std::vector<PresetFolder> all; std::vector<int> folders; juce::StringArray sections; juce::String current; Spot over; P was;
    int section = 0, chosen = 0, before = -1, waiting = -1, down = 0; double rest = 0, t = 0, sw = 1, gone = 0, held = 0, last = 0, scroll = 0, scrollTo = 0; bool closing = false; std::vector<float> words, glow, foot { 0, 0 }; std::vector<std::pair<int, float>> litItems;
};
}
std::unique_ptr<juce::Component> makePresetMenu (juce::Component& bar, std::function<void (int)> onPick) { init(); auto b = std::make_unique<PresetMenu>(); b->bar = &bar; b->onPick = std::move (onPick); return b; }
void openPresetMenu (juce::Component& c, const std::vector<PresetFolder>& folders, const juce::String& current) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->open (folders, current); }
void closePresetMenu (juce::Component& c) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->close(); }
bool isPresetMenuOpen (const juce::Component& c) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr && b->isOpen(); }
void setPresetMenuCurrent (juce::Component& c, const juce::String& name) { if (auto* b = dynamic_cast<PresetMenu*> (&c)) b->setCurrent (name); }
juce::Point<float> presetMenuSpot (const juce::Component& c, int folder, int item, int section) { auto* b = dynamic_cast<const PresetMenu*> (&c); if (b == nullptr) return {}; return section >= 0 ? b->sectionAt (section) : folder >= 0 ? b->folderAt (folder) : b->itemAt (item); }
juce::Rectangle<float> presetMenuBox (const juce::Component& c) { auto* b = dynamic_cast<const PresetMenu*> (&c); return b != nullptr ? b->box() : juce::Rectangle<float>(); }
}
