#include "Panels.h"
#include "Hints.h"

namespace ss::ui
{
static juce::StringArray ringNames (bool turned) { const juce::String x = juce::String::fromUTF8 (" \xc3\x97 "), a = turned ? "B" : "A", b = turned ? "A" : "B"; return { "Ring " + a + x + b, "AM", a + x + "|" + b + "|" }; }   // (swapped, B is the carrier)
namespace
{
juce::String msText (double ms) { return ms >= 100 ? juce::String (juce::roundToInt (ms)) + " ms" : juce::String (ms, 1) + " ms"; }
juce::String semisText (double s) { return (s > 0.04 ? "+" : (s < -0.04 ? "-" : "")) + juce::String (std::abs (s), 1) + " st"; }
juce::String chainSignature (const Chain* c)
{
    if (c == nullptr) return {};
    juce::String s;
    for (const auto& e : c->effects)
    {
        s << e->type << (e->on ? "1" : "0") << e->mode << ";";
        if (auto* sp = dynamic_cast<SplitterEffect*> (e.get()))
            for (int b = 0; b < 3; ++b) s << sp->bandChains[(size_t) b].effects.size() << sp->bandChains[(size_t) b].countOn() << ",";
    }
    return s;
}
// The Simple view's copies of Sound A's / Sound B's VOLUME, in the row under the combined sound
static void setupVolumeKnob (ArcKnob& k, Context& ctx, int idx)
{
    k.setRange (-24.0, 12.0, 0.1);
    k.defaultValue = 0.0;
    k.onValueChange = [&k, &ctx, idx] { const float v = (float) k.getValue(); ctx.edit ([v, idx] (Settings& s) { (idx == 0 ? s.volDbA : s.volDbB) = v; }); };
    k.setVisible (false);
}
void setKnob (ArcKnob& k, double v)
{
    if (k.isMouseButtonDown() || k.heldForTests) return;   // while a hand is on it, it follows the hand
    k.setValue (v, juce::dontSendNotification);
    k.repaint();
}
}

// ---- ChainView ---------------------------------------------------------------------------------------------------------------
struct ChainView::Row final : public juce::Component
{
    Row (ChainView& o, int i) : owner (o), index (i)
    {
        setRepaintsOnMouseActivity (true);
        if (auto* sp = splitter(); sp != nullptr && ! (owner.plainRows && night()))
        {
            graph = std::make_unique<SplitterGraph>();
            graph->splitter = sp;
            graph->onChange = [this] { owner.ctx.proc.settingsChanged(); };
            addAndMakeVisible (*graph);
            spectrum.textSize = 10.5f;
            spectrum.onClick = [this] { if (owner.ctx.openSplitter) owner.ctx.openSplitter (owner.chain(), index, owner.splitterTitle, owner.colour); };
            addAndMakeVisible (spectrum);
        }
    }
    Effect* effect() const
    {
        auto* c = owner.chain();
        return c != nullptr && index < (int) c->effects.size() ? c->effects[(size_t) index].get() : nullptr;
    }
    SplitterEffect* splitter() const { return dynamic_cast<SplitterEffect*> (effect()); }
    int idealHeight() const { return graph != nullptr ? 34 + 104 : owner.rowH; }
    void resized() override
    {
        if (graph != nullptr)
        {
            auto r = getLocalBounds().withTrimmedTop (34).reduced (8, 4);
            spectrum.setBounds (r.removeFromBottom (20).removeFromRight (96));
            graph->setBounds (r.withTrimmedBottom (2));
        }
    }
    // the on / off dot, the effect's icon, its name, its mode, the drag dots. The chosen one: only its icon and name light up. Lifted: on a small plate with a shadow
    static void drawNight (juce::Graphics& g, const Effect& e, juce::Colour c, float w, float h, bool sel, bool over, float lift, float alpha, float arrive = 1.0f, const WordLight* light = nullptr, int side = 1)
    {
        const float whole = alpha; alpha *= juce::jmin (1.0f, arrive * 1.2f); const float named = arrive >= 1.0f ? 1.0f : juce::jlimit (0.0f, 1.0f, (arrive - 0.28f) / 0.72f); const auto W = paper(); const float y = h * 0.5f, dimmed = (e.on ? 1.0f : 0.45f) * alpha; const bool up = lift > 0.3f;
        if (lift > 0.01f)
        {
            const juce::Rectangle<float> b (1.0f, -1.0f - lift, w - 2.0f, h + 2.0f + 2.0f * lift);
            juce::DropShadow (juce::Colours::black.withAlpha (0.9f * lift), 18, { 0, 8 }).drawForRectangle (g, b.toNearestInt());
            g.setColour (slab (lift)); g.fillRoundedRectangle (b, 9.0f);
        }
        if (e.on) drawGlow (g, { 17.0f, y }, 10.0f, c, 0.4f * alpha);
        g.setColour ((e.on ? c : W.withAlpha (0.22f)).withMultipliedAlpha (alpha)); g.fillEllipse (12.0f, y - 5.0f, 10.0f, 10.0f);
        const auto ink = (sel || up ? c.brighter (0.35f) : W.withAlpha (over ? 1.0f : 0.9f)).withMultipliedAlpha (dimmed);
        if (arrive >= 1.0f) fxart::drawIcon (g, juce::Rectangle<float> (31.0f, 31.0f).withCentre ({ 49.0f, y }), e.type, ink.withMultipliedAlpha (sel || over || up ? 1.0f : 0.88f));
        { static const WordLight still; drawLitWord (g, onLine (juce::Rectangle<float> (76.0f, 0, w - 76.0f - 150.0f, 10), heading (most (17.0f)), y + 7.0f), e.type, heading (most (17.0f)), juce::Justification::centredLeft, (sel || up ? c.brighter (0.35f) : W.withAlpha (0.9f)).withMultipliedAlpha (dimmed * (whole > 0.0f ? named : 1.0f)), menuLit (c), side, light != nullptr ? *light : still); }
        g.setColour (W.withAlpha (0.50f * dimmed)); g.setFont (body (most (13.0f)));
        g.drawText (e.isSplitter() ? juce::String (static_cast<const SplitterEffect&> (e).numBands()) + " bands" : e.typeWord(), onLine (juce::Rectangle<float> (w - 190.0f, 0, 160.0f, 10), body (most (13.0f)), y + 7.0f), juce::Justification::centredRight);
        g.setColour (W.withAlpha ((up ? 0.95f : over ? 0.8f : 0.45f) * alpha)); for (int q = 0; q < 6; ++q) g.fillEllipse (w - 17.0f + (float) (q % 2) * 6.0f, y - 6.0f + (float) (q / 2) * 5.0f, 1.8f, 1.8f);
    }
    void paint (juce::Graphics& g) override
    {
        auto* e = effect();
        if (e == nullptr) return;
        const bool sel = owner.showSelection && owner.selected == index;
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        if (night())
        {
            if (owner.dragRow == index) return;   // it is drawn on top of the others
            drawNight (g, *e, owner.colour, (float) getWidth(), (float) juce::jmin (34, getHeight()), sel, isMouseOver (true) && owner.dragRow < 0, 0.0f, index == owner.freshRow && owner.arrive >= 1.0f ? 1.0f - 0.7f * owner.fresh : 1.0f, index == owner.freshRow ? owner.arrive : 1.0f, &light[0], wordSide (*this, 100.0f));
            return;
        }
        else
        {
            g.setColour (sel ? control() : field());
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (sel ? owner.colour : line());
            g.drawRoundedRectangle (r, 6.0f, 1.0f);
        }
        auto top = getLocalBounds().removeFromTop (34);
        if (night() && e->on) drawGlow (g, { top.getX() + 17.0f, (float) top.getCentreY() }, 10.0f, lookColour (owner.colour), 0.4f);
        g.setColour (e->on ? owner.colour : (night() ? dim() : line()));
        g.fillEllipse (top.getX() + 12.0f, top.getCentreY() - 5.0f, 10.0f, 10.0f);
        g.setColour (e->on ? text() : dim());
        g.setFont (heading (17.0f));
        g.drawText (e->type, top.withTrimmedLeft (32).withTrimmedRight (110), juce::Justification::centredLeft);
        g.setColour (dim());
        g.setFont (mono (11.0f));
        if (e->modes.size() > 0 && ! e->isSplitter()) g.drawText (e->typeWord(), top.withTrimmedRight (30), juce::Justification::centredRight);
        g.drawText (juce::String::fromUTF8 ("\xe2\x8b\xae\xe2\x8b\xae"), top.removeFromRight (26), juce::Justification::centred);
    }
    void mouseEnter (const juce::MouseEvent&) override { if (night() && owner.dragRow < 0) light.over (0); }
    void mouseExit (const juce::MouseEvent&) override { light.over (-1); }
    void mouseDown (const juce::MouseEvent& e) override { dragged = false; grabbed = e.position; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return;
        if (std::abs (e.getDistanceFromDragStartY()) > 5 || std::abs (e.getDistanceFromDragStartX()) > 9) dragged = true;
        if (! dragged) return;
        owner.dragOut (index, grabbed, owner.getLocalPoint (this, e.position), e.mods.isAltDown()); setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        setMouseCursor (juce::MouseCursor::NormalCursor);
        if (dragged) { dragged = false; owner.drop(); return; }
        if (e.mods.isPopupMenu()) { showMenu(); return; }
        if (e.y < 34 && e.x < 32)
        {
            owner.ctx.edit ([this] (Settings&) { if (auto* fx = effect()) fx->on = ! fx->on; });
            owner.rebuild();
            return;
        }
        if (e.y < 34)
        {
            const bool again = owner.showSelection && owner.selected == index && e.getNumberOfClicks() == 1; owner.selected = index; if (night()) light.press (0);
            for (auto& r : owner.rows) r->repaint();
            if (owner.onOpen) { owner.onOpen (again); return; }
            if (owner.onUserSelect) owner.onUserSelect();
            if (owner.onSelectionChanged) owner.onSelectionChanged();
        }
    }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (! (owner.plainRows && night()) && splitter() != nullptr && owner.ctx.openSplitter) owner.ctx.openSplitter (owner.chain(), index, owner.splitterTitle, owner.colour);
    }
    void showMenu()
    {
        juce::Component::SafePointer<ChainView> safe (&owner); const int idx = index;
        const auto picked = [safe, idx] (int r) { if (safe != nullptr && r > 0) safe->menuPicked (idx, r); }; if (owner.showRow (owner.menuFor (index), picked, this)) return;
        menuColour() = owner.colour; owner.menuFor (index).showMenuAsync (juce::PopupMenu::Options().withMousePosition(), picked);
    }
    ChainView& owner;
    int index;
    std::unique_ptr<SplitterGraph> graph;
    FlatButton spectrum { "See spectrum" };
    bool dragged = false; juce::Point<float> grabbed; WordLights light { *this };
};
struct ChainView::Mover final : public juce::Timer
{
    explicit Mover (ChainView& o) : owner (o) {}
    void timerCallback() override { if (! owner.stepRows()) stopTimer(); }
    ChainView& owner;
};

ChainView::ChainView (Context& c, std::function<Chain*()> ch, juce::Colour col) : colour (col), ctx (c), getChain (std::move (ch))
{
    plus.dashed = true;
    plus.bigText = true;
    plus.textSize = 24.0f;
    plus.setTooltip ("Add an effect"); setHint (plus, "Add an effect");
    plus.onClick = [this] { showAddMenu(); };
    plus.drawOwn = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool over)
    {
        const float up = juce::jmax (plusUp, over ? 1.0f : 0.0f), half = 6.0f * (1.0f + 0.55f * up); g.setColour (paper().withAlpha (0.62f).interpolatedWith (menuLit (colour), up).withMultipliedAlpha (1.0f - 0.9f * plusGone));
        g.fillRoundedRectangle (juce::Rectangle<float> (2.0f * half, 2.0f).withCentre (r.getCentre()), 1.0f); g.fillRoundedRectangle (juce::Rectangle<float> (2.0f, 2.0f * half).withCentre (r.getCentre()), 1.0f);
    };
    addAndMakeVisible (plus);
}
int ChainView::slotAt (float y) const { const float step = (float) rowH + 5.0f; const int n = (int) rows.size(); return y > step * (float) n - 0.35f * step ? n : juce::jlimit (0, n, juce::roundToInt ((y - 0.5f * (float) rowH) / step)); }
void ChainView::offer (bool carried, int slot)
{
    lightPlus = carried; offerSlot = slot; const int n = (int) rows.size(); setGap (carried && slot >= 0 && slot < n ? slot : -1); ensureMover();
}
void ChainView::beckon() { beckonTill = juce::Time::getMillisecondCounterHiRes() + 420.0; ensureMover(); }
void ChainView::arriving (float u) { arrive = u; if (juce::isPositiveAndBelow (freshRow, (int) rows.size())) rows[(size_t) freshRow]->repaint(); }
// What is held between two lists: the row, in the colour of the list it is over. A small plus: a copy goes
struct ChainView::Ghost final : public juce::Component
{
    Ghost (std::unique_ptr<Effect> f, juce::Colour c) : fx (std::move (f)), from (c), to (c) { setInterceptsMouseClicks (false, false); setAlwaysOnTop (true); }
    void paint (juce::Graphics& g) override
    {
        juce::Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation ((float) room, (float) room)); const float w = (float) (getWidth() - 2 * room), h = (float) (getHeight() - 2 * room), a = target ? 1.0f : 0.72f;
        Row::drawNight (g, *fx, from.interpolatedWith (to, blend), w, h, true, true, 1.0f, a);
        if (plus > 0.01f) { const auto c = from.interpolatedWith (to, blend).brighter (0.25f).withAlpha (plus); const juce::Point<float> p (hold.x + 24.0f, hold.y + 26.0f); g.setColour (c); g.fillEllipse (juce::Rectangle<float> (17, 17).withCentre (p)); g.setColour (juce::Colour (0xff050506).withAlpha (plus)); g.fillRect (juce::Rectangle<float> (8, 1.8f).withCentre (p)); g.fillRect (juce::Rectangle<float> (1.8f, 8).withCentre (p)); }
    }
    static constexpr int room = 34; std::unique_ptr<Effect> fx; juce::Colour from, to; float blend = 1, plus = 0; bool target = false; juce::Point<float> hold;
};
static juce::ValueTree& copiedEffect() { static juce::ValueTree t; return t; }   // Copy and Paste: also from one window to another
ChainView::~ChainView() { if (target != nullptr) target->setGap (-1); }
juce::Component* ChainView::ghostForTests() const { return ghost.get(); }
void ChainView::ensureMover() { if (mover == nullptr) mover = std::make_unique<Mover> (*this); if (! mover->isTimerRunning()) mover->startTimerHz (60); }
bool ChainView::takes (const Effect& e) const { return ! (inBand && e.isSplitter()); }
void ChainView::setGap (int g) { if (gapAt == g) return; gapAt = g; if (g < 0 && dragRow < 0) resized(); ensureMover(); }
ChainView* ChainView::listAt (juce::Point<float> m)
{
    for (auto& q : siblings) if (q.second != nullptr && q.second != this && q.second->isShowing() && q.second->getLocalBounds().expanded (8, 0).withTrimmedTop (-40).toFloat().contains (q.second->getLocalPoint (this, m))) return q.second;
    juce::Component* top = this; while (top->getParentComponent() != nullptr) top = top->getParentComponent(); auto* c = top->getComponentAt (top->getLocalPoint (this, m).roundToInt()); while (c != nullptr) { if (auto* v = dynamic_cast<ChainView*> (c)) return v == this ? nullptr : v; c = c->getParentComponent(); } return nullptr;
}
void ChainView::dragOut (int row, juce::Point<float> grabbed, juce::Point<float> m, bool copy)
{
    auto* c = chain(); if (c == nullptr || ! juce::isPositiveAndBelow (row, (int) rows.size()) || row >= (int) c->effects.size()) return;
    const bool away = ! getLocalBounds().toFloat().expanded (26.0f, 60.0f).contains (m) || listAt (m) != nullptr;
    if (! away) { if (ghost != nullptr) { ghost = nullptr; if (target != nullptr) target->setGap (-1); target = nullptr; } copying = false; dragTo (row, m.y - grabbed.y); return; }
    if (ghost == nullptr)
    {
        ghost = std::make_unique<Ghost> (c->effects[(size_t) row]->clone(), colour); ghost->hold = grabbed; juce::Component* top = this; while (top->getParentComponent() != nullptr && ! top->isTransformed()) top = top->getParentComponent(); top->addAndMakeVisible (*ghost); ghost->setSize (getWidth() + 2 * Ghost::room, rowH + 2 * Ghost::room); dragRow = row; dropping = false; landAt = -1;
    }
    auto* t = listAt (m); if (t != nullptr && ! t->takes (*ghost->fx)) t = nullptr; if (t != target) { if (target != nullptr) target->setGap (-1); target = t; ghost->from = ghost->from.interpolatedWith (ghost->to, ghost->blend); ghost->to = t != nullptr ? t->colour : colour; ghost->blend = 0; }
    ghost->target = t != nullptr; copying = copy; if (t != nullptr) t->setGap (juce::jlimit (0, (int) t->rows.size(), juce::roundToInt ((t->getLocalPoint (this, m).y - grabbed.y) / ((float) t->rowH + 5.0f))));
    ghost->setTopLeftPosition ((ghost->getParentComponent()->getLocalPoint (this, m) - grabbed).roundToInt() - juce::Point<int> (Ghost::room, Ghost::room)); ensureMover(); repaint();
}
void ChainView::endDrag()
{
    auto* t = target; auto* c = chain(); const int row = dragRow, slot = t != nullptr ? t->gapAt : -1; const bool keep = copying; ghost = nullptr; target = nullptr; copying = false; if (t == nullptr || c == nullptr || t->chain() == nullptr || slot < 0 || ! juce::isPositiveAndBelow (row, (int) c->effects.size())) { if (t != nullptr) t->setGap (-1); dragRow = landAt = -1; lift = 0; resized(); repaint(); return; }
    t->gapAt = -1; dragRow = landAt = -1; lift = 0; auto* to = t->chain(); int at = juce::jlimit (0, (int) to->effects.size(), slot);
    ctx.edit ([&] (Settings&) { auto e = keep ? c->effects[(size_t) row]->clone() : std::move (c->effects[(size_t) row]); if (! keep) c->effects.erase (c->effects.begin() + row); to->effects.insert (to->effects.begin() + at, std::move (e)); });
    juce::Component::SafePointer<ChainView> there (t); if (! keep && selected >= row) selected = juce::jmax (0, selected - 1); t->selected = t->freshRow = at; rebuild(); if (there == nullptr) return; t->fresh = 0.6f; t->ensureMover(); t->rebuild(); if (! t->inBand && t->onUserSelect) t->onUserSelect(); if (there != nullptr) t->selected = at;
}
void ChainView::putAt (int slot, std::unique_ptr<Effect> e)
{
    auto* c = chain(); if (c == nullptr || e == nullptr || ! takes (*e)) return; const int at = juce::jlimit (0, (int) c->effects.size(), slot); ctx.edit ([&] (Settings&) { c->effects.insert (c->effects.begin() + at, std::move (e)); });
    selected = freshRow = at; fresh = 1.0f; ensureMover(); rebuild(); if (! inBand && onUserSelect) onUserSelect();
}
void ChainView::mouseUp (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) { if (wasClick (e) && onEmptyClick) onEmptyClick(); return; }
    showListMenu();
}
juce::PopupMenu ChainView::listMenu()
{
    juce::PopupMenu m; if (copiedEffect().isValid()) if (auto f = createEffect (copiedEffect().getProperty ("type").toString())) m.addItem (6, "Paste " + f->type, takes (*f));
    if (auto* c = chain(); c != nullptr && ! c->effects.empty()) m.addItem (7, "Reset effects"); return m;
}
void ChainView::showListMenu()
{
    auto m = listMenu(); if (m.getNumItems() == 0) { beckon(); return; }   // (nothing here yet: its plus lights up)
    juce::Component::SafePointer<ChainView> safe (this); const auto picked = [safe] (int r) { if (safe != nullptr && r > 0) safe->menuPicked (-1, r); }; if (showRow (m, picked, nullptr)) return;
    menuColour() = colour; m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), picked);
}
// the same menu as a row of signs over the page (1604)
bool ChainView::showRow (const juce::PopupMenu& m, std::function<void (int)> picked, juce::Component* row)
{
    auto* page = findParentComponentOfClass<EffectsPage>(); if (! night() || page == nullptr) return false; auto at = page->getMouseXYRelative().toFloat(); if (row != nullptr) { const auto r = page->getLocalArea (row, row->getLocalBounds().withHeight (39)).toFloat(); if (! r.expanded (3).contains (at)) at = { r.getX() + 86.0f, r.getCentreY() }; at.y = r.getY() + 6.0f; }
    page->rowMenu().open (RowMenu::from (m), at, colour, std::move (picked)); return true;
}
void ChainView::clearEffects()
{
    auto* c = chain(); if (c == nullptr || c->effects.empty()) return; ctx.edit ([c] (Settings&) { c->effects.clear(); }); selected = 0; freshRow = -1; juce::Component::SafePointer<ChainView> me (this); rebuild(); if (me != nullptr && onCleared) onCleared();
}
juce::Rectangle<int> ChainView::rowBounds (int r) const { return juce::isPositiveAndBelow (r, (int) rows.size()) ? rows[(size_t) r]->getBounds() : juce::Rectangle<int>(); }
void ChainView::dragTo (int row, float y)
{
    if (! juce::isPositiveAndBelow (row, (int) rows.size())) return;
    dragRow = row; dropping = false; const float step = (float) rowH + 5.0f; dragY = juce::jlimit (0.0f, step * (float) (rows.size() - 1), y);
    landAt = juce::jlimit (0, (int) rows.size() - 1, juce::roundToInt (dragY / step)); if (mover == nullptr) mover = std::make_unique<Mover> (*this); if (! mover->isTimerRunning()) mover->startTimerHz (60); repaint();
}
void ChainView::drop() { if (ghost != nullptr) { juce::Component::SafePointer<ChainView> me (this); juce::MessageManager::callAsync ([me] { if (me != nullptr && me->ghost != nullptr) me->endDrag(); }); return; } if (dragRow >= 0) dropping = true; }
bool ChainView::stepRows()
{
    bool busy = false; const float step = (float) rowH + 5.0f;
    if (fresh > 0.0f) { fresh = fresh < 0.02f ? 0.0f : fresh * 0.88f; if (juce::isPositiveAndBelow (freshRow, (int) rows.size())) rows[(size_t) freshRow]->repaint(); busy = fresh > 0.0f; }
    auto glideTo = [] (Row& r, float want) { const float y = (float) r.getY(), at = std::abs (want - y) < 1.6f ? want : y + (want - y) * 0.24f + (want > y ? 0.5f : -0.5f); const int to = juce::roundToInt (at); if (to == r.getY()) return false; r.setTopLeftPosition (0, to); return true; };
    { const float a = offerSlot >= 0 ? 1.0f : lightPlus || juce::Time::getMillisecondCounterHiRes() < beckonTill ? 0.62f : 0.0f, b = lightPlus && offerSlot == (int) rows.size() ? 1.0f : 0.0f, u0 = plusUp, g0 = plusGone; plusUp += (a - plusUp) * 0.22f; plusGone += (b - plusGone) * 0.26f; if (std::abs (a - plusUp) < 0.01f) plusUp = a; if (std::abs (b - plusGone) < 0.01f) plusGone = b; if (u0 != plusUp || g0 != plusGone) plus.repaint(); busy = busy || plusUp != a || plusGone != b || beckonTill > juce::Time::getMillisecondCounterHiRes(); }
    if (gapAt >= 0 && dragRow < 0) { bool moved = false; for (int i = 0; i < (int) rows.size(); ++i) moved = glideTo (*rows[(size_t) i], step * (float) (i + (i >= gapAt ? 1 : 0))) || moved; plus.setTopLeftPosition (0, juce::jmin ((int) (step * (float) (rows.size() + 1)), juce::jmax (plus.getY(), getHeight() - 36))); return moved || busy; }
    if (ghost != nullptr)   // held over another list: here the others close up, unless it is a copy that goes
    {
        copying = juce::ModifierKeys::currentModifiers.isAltDown() || copyForTests; ghost->blend = juce::jmin (1.0f, ghost->blend + 0.12f); ghost->plus += ((copying && target != nullptr ? 1.0f : 0.0f) - ghost->plus) * 0.3f; ghost->repaint();
        for (int i = 0; i < (int) rows.size(); ++i) if (i != dragRow) glideTo (*rows[(size_t) i], step * (float) (i - (i > dragRow && ! copying ? 1 : 0))); repaint(); return true;
    }
    if (dragRow < 0) return busy;
    lift += ((dropping ? 0.0f : 1.0f) - lift) * 0.28f; if (dropping) dragY += (step * (float) landAt - dragY) * 0.34f;
    for (int i = 0; i < (int) rows.size(); ++i)
    {
        auto& r = *rows[(size_t) i]; if (i == dragRow) continue; const int slot = i - (i > dragRow ? 1 : 0), at = slot + (slot >= landAt ? 1 : 0); const float want = step * (float) at, y = (float) r.getY();
        const float to = std::abs (want - y) < 1.6f ? want : y + (want - y) * 0.24f + (want > y ? 0.5f : -0.5f); r.setTopLeftPosition (0, juce::roundToInt (to));
    }
    repaint();
    if (dropping && lift < 0.04f && std::abs (dragY - step * (float) landAt) < 1.0f) { const int from = dragRow, to = landAt; dragRow = landAt = -1; dropping = false; lift = 0; if (from != to) moveEffect (from, to); else { resized(); repaint(); } return fresh > 0.0f; }
    return true;
}
void ChainView::paintOverChildren (juce::Graphics& g)
{
    const auto* c = chain(); if (dragRow < 0 || c == nullptr || dragRow >= (int) c->effects.size()) return;
    if (ghost != nullptr) { if (copying) { juce::Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (0.0f, ((float) rowH + 5.0f) * (float) dragRow)); Row::drawNight (g, *c->effects[(size_t) dragRow], colour, (float) getWidth(), (float) rowH, showSelection && selected == dragRow, false, 0.0f, 1.0f); } return; }
    juce::Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::translation (0.0f, dragY)); Row::drawNight (g, *c->effects[(size_t) dragRow], colour, (float) getWidth(), (float) rowH, showSelection && selected == dragRow, true, lift, 1.0f);
}
void ChainView::menuForTests (int row) { rows[(size_t) row]->showMenu(); }
juce::PopupMenu ChainView::menuFor (int row)
{
    juce::PopupMenu m; m.addSubMenu ("Replace", effectsMenu (100)); m.addItem (1, "Duplicate"); m.addItem (5, "Copy"); { auto f = copiedEffect().isValid() ? createEffect (copiedEffect().getProperty ("type").toString()) : nullptr; m.addItem (6, f != nullptr ? "Paste " + f->type : juce::String ("Paste"), f != nullptr && takes (*f)); }
    {   // V20 (30 Dec, 14:00): to the other sounds, and to every band of every splitter there is
        juce::PopupMenu to; int k = 0; const auto* me = chain(); const bool split = me != nullptr && juce::isPositiveAndBelow (row, (int) me->effects.size()) && me->effects[(size_t) row]->isSplitter(); auto& s = ctx.proc.editSettings(); Chain* all[] { &s.chainA, &s.chainB, &s.chainC }; const char* const words[] { "Sound A", "Sound B", "Combined Sound" };
        for (int i = 0; i < 3; ++i) if (all[i] != me) { to.addItem (50 + i, words[i]); ++k; }
        if (! split) for (int i = 0; i < 3; ++i) for (int e = 0; e < juce::jmin (99, (int) all[i]->effects.size()); ++e) if (auto* sp = dynamic_cast<SplitterEffect*> (all[i]->effects[(size_t) e].get())) for (int b = 0; b < sp->numBands(); ++b) { const char* n3[] { "Low", "Mid", "High" }; const char* n2[] { "Low", "High" }; to.addItem (bandId (i, e, b), sp->type + "|" + (sp->numBands() == 3 ? n3[b] : n2[b]), &sp->bandChains[(size_t) b] != me); ++k; }
        if (k > 0) m.addSubMenu ("Copy to", to);
    }
    m.addItem (2, "Move up", row > 0); m.addItem (3, "Move down", row < (int) rows.size() - 1); m.addSeparator(); m.addItem (4, "Remove this effect"); m.addItem (7, "Reset effects"); return m;
}
void ChainView::menuPicked (int row, int r)
{
    if (r == 6) { if (copiedEffect().isValid()) if (auto e = createEffect (copiedEffect().getProperty ("type").toString())) { e->fromTree (copiedEffect()); putAt (row < 0 ? 1000 : row + 1, std::move (e)); if (onOpen) onOpen (false); } return; }
    if (r == 7) { clearEffects(); return; }
    auto* c = chain(); if (c == nullptr || ! juce::isPositiveAndBelow (row, (int) c->effects.size())) return;
    if (r == 5) { copiedEffect() = c->effects[(size_t) row]->toTree(); return; } if (r >= 50 && r < 50 + (int) siblings.size()) { if (auto* v = siblings[(size_t) r - 50].second) v->putAt (1000, c->effects[(size_t) row]->clone()); return; }
    if ((r >= 50 && r < 53) || r >= 500)   // a list that is not on the page: a splitter's band, or a sound's from inside one
    {
        const int side = r < 53 ? r - 50 : (r - 500) / 400, at = r < 53 ? 0 : ((r - 500) % 400) / 4, band = r < 53 ? 0 : (r - 500) % 4; if (side > 2) return; std::shared_ptr<Effect> copy (c->effects[(size_t) row]->clone());
        ctx.edit ([&] (Settings& s) { Chain& to = side == 0 ? s.chainA : side == 1 ? s.chainB : s.chainC; if (r < 53) { to.effects.push_back (copy->clone()); return; } if (at < (int) to.effects.size()) if (auto* sp = dynamic_cast<SplitterEffect*> (to.effects[(size_t) at].get())) if (band < sp->numBands() && ! copy->isSplitter()) sp->bandChains[(size_t) band].effects.push_back (copy->clone()); });
        if (ctx.chainsChanged) ctx.chainsChanged(); return;
    }

    if (r == 2) { moveEffect (row, row - 1); return; } if (r == 3) { moveEffect (row, row + 1); return; }
    if (r == 1) { ctx.edit ([c, row] (Settings&) { c->effects.insert (c->effects.begin() + row + 1, c->effects[(size_t) row]->clone()); }); selected = freshRow = row + 1; }
    else if (r == 4) { ctx.edit ([c, row] (Settings&) { c->effects.erase (c->effects.begin() + row); }); selected = juce::jmax (0, row - 1); }
    else if (r >= 100 && r - 100 < (int) effectList().size())
    {
        const auto type = effectList()[(size_t) r - 100].name; ctx.edit ([c, row, type] (Settings&) { auto e = freshEffect (type); e->on = c->effects[(size_t) row]->on; c->effects[(size_t) row] = std::move (e); }); selected = freshRow = row;
    }
    else return;
    if (r != 4) { fresh = 1.0f; if (mover == nullptr) mover = std::make_unique<Mover> (*this); mover->startTimerHz (60); }
    rebuild(); if (! inBand && onUserSelect) onUserSelect();
}
void ChainView::rebuild()
{
    dragRow = landAt = -1; dropping = false; lift = 0; ghost = nullptr; if (target != nullptr) { auto* t = target; target = nullptr; t->setGap (-1); } gapAt = -1;
    rows.clear();
    if (auto* c = chain())
        for (int i = 0; i < (int) c->effects.size(); ++i)
        {
            rows.push_back (std::make_unique<Row> (*this, i));
            addAndMakeVisible (*rows.back());
        }
    selected = juce::jlimit (0, juce::jmax (0, (int) rows.size() - 1), selected);
    resized();
    repaint();
    if (onLayoutChanged) onLayoutChanged();
    if (onSelectionChanged) onSelectionChanged();
}
// night: an effect in the + and Replace menus: its icon and its name. Under the mouse both light up
// V17.0.1 (from Triad): and the name grows a little while the four corners come round it
struct FxMenuItem final : public juce::PopupMenu::CustomComponent, private juce::Timer
{
    FxMenuItem (const EffectInfo& i, juce::Colour c) : juce::PopupMenu::CustomComponent (true), info (i), colour (c) {}
    ~FxMenuItem() override { stopTimer(); }
    void timerCallback() override { const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.05, (now - last) * 0.001); last = now; const float to = isItemHighlighted() ? 1.0f : 0.0f; if (std::abs (to - up) < 0.01f) { up = to; stopTimer(); } else up += (to - up) * (float) (1.0 - std::exp (-dt * 16.0)); repaint(); }
    void settle() { up = isItemHighlighted() ? 1.0f : 0.0f; }   // (the pictures for tests)
    void getIdealSize (int& w, int& h) override { w = 178; h = 44; }
    void paint (juce::Graphics& g) override
    {
        const bool on = isItemHighlighted(); if (up != (on ? 1.0f : 0.0f) && ! isTimerRunning() && isShowing()) { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); }
        const auto W = paper(), lit = menuLit (colour); const float y = (float) getHeight() * 0.5f, z = 14.5f + 1.1f * up;
        fxart::drawIcon (g, juce::Rectangle<float> (24.0f, 24.0f).withCentre ({ 32.0f, y }), info.name, on ? lit : W.withAlpha (0.85f));
        const auto word = info.name == "Hyper / Dimension" ? juce::String ("Hyper / Dim.") : info.name; const auto f = body (z, true); const float x = 60.0f; g.setColour (on ? lit : W.withAlpha (0.92f)); g.setFont (f); g.drawText (word, juce::Rectangle<float> (x, y - 12.0f, (float) getWidth() - x, 24.0f), juce::Justification::centredLeft, false);
        drawWordFrame (g, juce::Rectangle<float> (x, y - z * 0.5f, juce::GlyphArrangement::getStringWidth (f, word), z), z, lit, up);
    }
    float up = 0.0f; double last = 0.0;
    const EffectInfo info;
    const juce::Colour colour;
};
juce::Image addEffectMenuForTests (juce::Colour c, int highlighted)
{
    const auto& list = effectList(); const int rows = ((int) list.size() + 2) / 3;
    juce::Image im (juce::Image::RGB, 534 * 2, (rows * 44 + 22) * 2, true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.fillAll (menuBox);
    for (int i = 0; i < (int) list.size(); ++i)
    {
        FxMenuItem m (list[(size_t) i], c); int w = 0, h = 0; m.getIdealSize (w, h); m.setSize (w, h);
        if (i == highlighted) { m.setHighlighted (true); m.settle(); }
        juce::Graphics::ScopedSaveState ss_ (g); g.setOrigin ((i % 3) * 178, 11 + (i / 3) * 44); m.paint (g);
    }
    return im;
}
int ChainView::getIdealHeight() const
{
    int h = 0;
    for (const auto& r : rows) h += r->idealHeight() + 5;
    return h + 40;
}
void ChainView::resized()
{
    rowH = 34;
    if (plainRows && night() && ! rows.empty())   // many effects: the rows move closer together, so all of them (and the +) stay in view
        rowH = juce::jlimit (20, 35, (getHeight() - 36) / (int) rows.size() - 5);
    int y = 0;
    for (auto& r : rows)
    {
        r->setBounds (0, y, getWidth(), r->idealHeight());
        y += r->idealHeight() + 5;
    }
    plus.setBounds (0, y, getWidth(), 36);
}
juce::PopupMenu ChainView::effectsMenu (int firstId) const
{
    juce::PopupMenu m; const auto& list = effectList(); if (! night() && firstId == 1) m.addSectionHeader ("ADD AN EFFECT");
    std::vector<int> all; for (int i = 0; i < (int) list.size(); ++i) if (! (inBand && list[(size_t) i].name.startsWith ("Splitter"))) all.push_back (i);
    if (night())   // three columns, read from left to right
    {
        for (size_t c = 0; c < 3; ++c) { for (size_t k = c; k < all.size(); k += 3) { const int i = all[k]; m.addCustomItem (firstId + i, std::make_unique<FxMenuItem> (list[(size_t) i], colour), nullptr, list[(size_t) i].name); } if (c < 2) m.addColumnBreak(); }
        return m;
    }
    for (size_t k = 0; k < all.size(); ++k) { if (k == 10) m.addColumnBreak(); triad::ui::addItemWithRight (m, firstId + all[k], list[(size_t) all[k]].name, list[(size_t) all[k]].description); }
    return m;
}
void ChainView::showAddMenu()
{
    auto m = effectsMenu (1); menuColour() = colour;
    juce::Component::SafePointer<ChainView> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&plus).withMinimumWidth (getWidth()), [safe] (int r)
    {
        if (safe == nullptr || r <= 0) return;
        const auto type = effectList()[(size_t) r - 1].name;
        int newIndex = 0;
        safe->ctx.edit ([&] (Settings&)
        {
            auto* c = safe->chain();
            if (c == nullptr) return;
            c->effects.push_back (freshEffect (type));
            newIndex = (int) c->effects.size() - 1;
        });
        safe->selected = newIndex;
        safe->rebuild();
        if (safe->onOpen) safe->onOpen (false); else if (safe->onUserSelect) safe->onUserSelect();   // (its page opens)
    });
}
void ChainView::moveEffect (int from, int to)
{
    auto* c = chain();
    if (c == nullptr || from == to || from < 0 || to < 0 || from >= (int) c->effects.size() || to >= (int) c->effects.size()) return;
    ctx.edit ([c, from, to] (Settings&)
    {
        auto e = std::move (c->effects[(size_t) from]);
        c->effects.erase (c->effects.begin() + from);
        c->effects.insert (c->effects.begin() + to, std::move (e));
    });
    // what was open stays open: the editor doesn't change because something was moved
    if (selected == from) selected = to; else if (from < selected && to >= selected) --selected; else if (from > selected && to <= selected) ++selected;
    rebuild();
}

// ---- EffectCard ------------------------------------------------------------------------------------------------------------------
// V12: a band of the splitter: its name and range, Mute and Solo, its effects with a plus under them, its level
struct EffectCard::Lane final : public juce::Component
{
    Lane (EffectCard& o, int b, juce::Colour c) : owner (o), band (b), tint (c), view (o.ctx, [&o, b]() -> Chain* { auto* sp = dynamic_cast<SplitterEffect*> (o.effect()); return sp != nullptr ? &sp->bandChains[(size_t) b] : nullptr; }, c),
                                                  level ("Level", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; })
    {
        view.plainRows = true; view.inBand = true; view.showSelection = false; view.onUserSelect = [this] { owner.openPop (band, view.selected); }; addAndMakeVisible (view); view.rebuild();
        for (auto* q : { &mute, &solo }) { q->leftAlign = true; q->textSize = 12.0f; q->litColour = tint; addAndMakeVisible (*q); }
        mute.onClick = [this] { if (auto* s = splitter()) { owner.ctx.edit ([s, this] (Settings&) { auto& m = s->mute[(size_t) band]; m = ! m; }); sync(); owner.refreshPictures(); } };
        solo.onClick = [this] { if (auto* s = splitter()) { owner.ctx.edit ([s, this] (Settings&) { auto& m = s->solo[(size_t) band]; m = ! m; }); sync(); owner.refreshPictures(); } };
        level.showText = false; level.onDrive = [this] { repaint(); }; level.colour = tint; level.setRange (-24.0, 12.0, 0.1); level.defaultValue = 0.0; level.onValueChange = [this] { const float v = (float) level.getValue(); if (auto* s = splitter()) owner.ctx.edit ([s, v, this] (Settings&) { s->bandLevelDb[(size_t) band] = v; }); repaint(); }; addAndMakeVisible (level);
        sync();
    }
    SplitterEffect* splitter() const { return dynamic_cast<SplitterEffect*> (owner.effect()); }
    void follow() { if (auto* s = splitter()) level.place (s->bandLevelDb[(size_t) band]); repaint(); }     // (undo, a preset)
    void sync()
    {
        auto* s = splitter(); if (s == nullptr) return;
        mute.lit = s->mute[(size_t) band]; solo.lit = s->solo[(size_t) band]; mute.repaint(); solo.repaint(); level.place (s->bandLevelDb[(size_t) band]);
        if (const auto now = chainSignature (&s->bandChains[(size_t) band]) + juce::String::toHexString ((juce::pointer_sized_int) (s->bandChains[(size_t) band].effects.empty() ? nullptr : s->bandChains[(size_t) band].effects.front().get())); now != was) { was = now; view.rebuild(); }
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        auto* s = splitter(); if (s == nullptr) return;
        const int nb = s->numBands(); const float w = (float) getWidth(), h = (float) getHeight(); const char* n3[] { "Low", "Mid", "High" }; const char* n2[] { "Low", "High" };
        g.setColour (tint.withAlpha (0.8f)); g.fillRoundedRectangle (0.0f, 0.0f, w, 2.2f, 1.1f); g.setColour (tint.brighter (0.2f)); g.setFont (body (15.0f, true)); g.drawText (nb == 3 ? n3[band] : n2[band], juce::Rectangle<float> (2, 9, 60, 22), juce::Justification::centredLeft, false);
        const double f1 = s->crossover (0), f2 = s->crossover (1); const juce::String range = band == 0 ? "20 Hz - " + formatHz (f1) : band == nb - 1 ? formatHz (nb == 3 ? f2 : f1) + " - 20 kHz" : formatHz (f1) + " - " + formatHz (f2);
        g.setColour (paper().withAlpha (0.5f)); g.setFont (body (12.0f)); g.drawText (range, juce::Rectangle<float> (48, 9, 170, 22), juce::Justification::centredLeft, false);
        g.setColour (paper().withAlpha (0.85f)); g.setFont (body (12.0f, true)); g.drawText (level.format (level.drawnValue()), juce::Rectangle<float> (w - 64, h - 22, 62, 20), juce::Justification::centredRight, false);
    }
    void resized() override { const int w = getWidth(), h = getHeight(); solo.setBounds (w - 36, 9, 34, 22); mute.setBounds (w - 78, 9, 36, 22); level.setBounds (0, h - 24, w - 72, 24); view.setBounds (-6, 34, w + 6, h - 34 - 26); }
    EffectCard& owner; int band; juce::Colour tint; ChainView view; Fader level; FlatButton mute { "Mute" }, solo { "Solo" }; juce::String was;
};
// Utility: Stereo two rings, Mono one (1601)
struct EffectCard::RingSwitch final : public juce::Button
{
    RingSwitch (bool m) : juce::Button (m ? "Mono" : "Stereo"), mono (m) { setMouseCursor (juce::MouseCursor::PointingHandCursor); setHint (*this, m ? "Both sides the same" : "Left and right as they are"); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        lit.to (on ? 1.0f : 0.0f); grow.to (over ? 1.0f : 0.0f); const auto r = getLocalBounds().toFloat(); const float k = lit.shaped(), h = grow.shaped(); const auto ink = paper().withAlpha (0.5f + 0.34f * h).interpolatedWith (menuLit (colour), k);
        const auto c = small ? juce::Point<float> (r.getX() + 18.0f, r.getCentreY()) : r.getCentre(); { juce::Graphics::ScopedSaveState keep (g); const float z = (small ? 0.72f : 1.0f) * (1.0f + 0.08f * h); g.addTransform (juce::AffineTransform::scale (z, z, c.x, c.y)); drawRings (g, c, mono, 6.5f + 1.5f * h, ink); }
        g.setColour (ink); g.setFont (body (13.0f, true)); g.drawText (getName(), small ? r.withTrimmedLeft (mono ? 34.0f : 38.0f) : r.withHeight (18.0f).withY (r.getCentreY() + 29.0f), small ? juce::Justification::centredLeft : juce::Justification::centred, false);
    }
    const bool mono; bool on = false, small = false; juce::Colour colour; Ease lit { [this] { repaint(); } }, grow { [this] { repaint(); } };
};
// Utility: one side as it is, or turned over. The little wave turns with it
struct EffectCard::FlipSwitch final : public juce::Button
{
    FlipSwitch (const juce::String& n, juce::Colour c) : juce::Button (n), side (n), colour (c) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        turn.to (on ? 1.0f : 0.0f); const auto r = getLocalBounds().toFloat(); const auto m = r.getCentre(); const float k = 1.0f - 2.0f * turn.shaped(); const auto W = paper(); const auto c = W.withAlpha (over ? 0.8f : 0.55f).interpolatedWith (colour.brighter (0.25f), turn.shaped());
        juce::Path q; for (int i = 0; i <= 40; ++i) { const float u = (float) i / 40.0f; const juce::Point<float> z (m.x + (u - 0.5f) * 48.0f, m.y - k * 12.0f * std::sin (juce::MathConstants<float>::twoPi * u)); if (i) q.lineTo (z); else q.startNewSubPath (z); }
        g.setColour (W.withAlpha (0.18f)); g.fillRect (m.x - 24.0f, m.y - 0.5f, 48.0f, 1.0f); g.setColour (c); g.strokePath (q, juce::PathStrokeType (2.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (W.withAlpha (over ? 0.95f : 0.6f)); g.setFont (body (13.0f)); g.drawText (side, r.withHeight (18.0f).withY (m.y - 47.0f), juce::Justification::centred, false); g.setColour (on ? colour.brighter (0.25f) : W.withAlpha (0.92f)); g.setFont (body (13.0f, true)); g.drawText (on ? "Flipped" : "Normal", r.withHeight (18.0f).withY (m.y + 29.0f), juce::Justification::centred, false);
    }
    juce::String side; juce::Colour colour; bool on = false; Ease turn { [this] { repaint(); } };
};
struct EffectCard::Dim final : public juce::Component { std::function<void()> onClick; void paint (juce::Graphics& g) override { g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 14.0f); } void mouseUp (const juce::MouseEvent&) override { if (onClick) onClick(); } };
EffectCard::~EffectCard() = default;
bool EffectCard::wantsRoom() const { auto* e = effect(); return e != nullptr && (e->isSplitter() || e->isEq() || e->type == "Waveshaper" || e->type == "Multiband"); }
std::vector<ArcKnob*> EffectCard::usedKnobs() { std::vector<ArcKnob*> v; auto* e = effect(); for (size_t i = 0; i < knobs.size(); ++i) if (e != nullptr && (i >= knobParam.size() || knobShown (knobParam[i]))) v.push_back (knobs[i].get()); return v; }
bool EffectCard::knobShown (int i) const { auto* e = effect(); if (e == nullptr || ! e->knobUsed (i)) return false; if (! paged()) return true; if (isDelay()) return DelayEffect::pageOf (i) == knobPage; const int on = WaveshaperEffect::pageOf (i); return on < 0 ? knobPage != 1 : on == knobPage; }
bool EffectCard::isDelay() const { auto* e = effect(); return e != nullptr && e->type == "Delay"; }
bool EffectCard::paged() const { auto* e = effect(); return e != nullptr && (e->type == "Waveshaper" || e->type == "Delay") && onPage && night(); }
void EffectCard::showDelayWords()
{
    auto* d = dynamic_cast<DelayEffect*> (effect()); const bool here = d != nullptr && paged(); dirtWords.setVisible (here && knobPage == 1); placeWords.setVisible (here && knobPage == 1); pitchSwitch.setVisible (here && knobPage == 1); for (int k = 0; k < 3; ++k) { auto& h = *headWords[(size_t) k]; h.setVisible (here && d->mode == DelayEffect::tape && (! popped || knobPage == 0)); if (d == nullptr) continue; h.litColour = colour; if (const bool on = d->p (DelayEffect::head1 + k) > .5f; h.lit != on) { h.lit = on; h.repaint(); } }
    if (d != nullptr) { dirtWords.colour = placeWords.colour = colour; dirtWords.setSelected (juce::roundToInt (d->p (DelayEffect::dirt))); placeWords.setSelected (d->p (DelayEffect::place) > .5f ? 1 : 0); }
}
void EffectCard::turnTo (int page) { knobPage = juce::jlimit (0, isDelay() ? 1 : 2, page); showDelayWords(); pageWords.setSelected (knobPage); followKnobs(); const bool ws = effect() != nullptr && effect()->type == "Waveshaper" && onPage && night(); colourView.setVisible (ws && knobPage == 1); colourWord.setVisible (ws && knobPage == 1); clipWords.setVisible (ws && knobPage == 2); if (ws && ! popped) wave.setVisible (knobPage != 1); if (ws && popped) shaper.setVisible (knobPage != 1); refreshPictures(); resized(); repaint(); }
void EffectCard::pickShape (int i)
{
    auto* w = dynamic_cast<WaveshaperEffect*> (effect()); if (w == nullptr) return;
    ctx.edit ([this, w, i] (Settings&) { if (shaper.first) w->setShape (true, w->pointsOn (i)); else w->setCurve (i); }); if (ctx.refresh) ctx.refresh(); refreshPictures(); repaint();
}
juce::String EffectCard::laneSignature() const { auto* e = effect(); return e == nullptr || ! e->isSplitter() ? juce::String() : juce::String::toHexString ((juce::pointer_sized_int) e) + juce::String (static_cast<SplitterEffect*> (e)->numBands()); }
void EffectCard::closePop() { if (pop == nullptr) return; popBand = -1; dimmer->setVisible (false); juce::Component::SafePointer<EffectCard> me (this); pop->setVisible (false); juce::MessageManager::callAsync ([me] { if (me != nullptr && me->popBand < 0) me->pop = nullptr; }); }
void EffectCard::openPop (int band, int i)
{
    auto* sp = dynamic_cast<SplitterEffect*> (effect()); if (sp == nullptr || i < 0 || i >= (int) sp->bandChains[(size_t) band].effects.size()) { closePop(); return; }
    const auto tint = bandTint (band, sp->numBands(), colour); const char* n3[] { "Low", "Mid", "High" }; const char* n2[] { "Low", "High" };
    if (dimmer == nullptr) { dimmer = std::make_unique<Dim>(); dimmer->onClick = [this] { closePop(); }; addAndMakeVisible (*dimmer); }
    pop = std::make_unique<EffectCard> (ctx, tint); popBand = band; pop->popped = true; pop->onPage = true; pop->soundName = sp->numBands() == 3 ? n3[band] : n2[band]; pop->soundIn = soundIn; pop->soundRate = soundRate; pop->onClose = [this] { closePop(); }; pop->onLayoutChanged = [this] { if (pop != nullptr) pop->resized(); refreshPictures(); };
    addAndMakeVisible (*pop); dimmer->setVisible (true); resizedNight(); dimmer->toFront (false); pop->toFront (false); pop->show (&sp->bandChains[(size_t) band], i); pop->resized();
}
void EffectCard::setBandCount (int n)
{
    auto* old = dynamic_cast<SplitterEffect*> (effect()); if (old == nullptr || old->numBands() == n) return;
    closePop(); lanes.clear();
    ctx.edit ([&] (Settings&)
    {
        auto fresh = createEffect (n == 3 ? "Splitter L/M/H" : "Splitter L/H"); auto& f = static_cast<SplitterEffect&> (*fresh); f.on = old->on; f.mode = old->mode; f.slopes = old->slopes; f.params[0].value = n == 3 ? juce::jmin (old->crossover (0), 400.0f) : old->crossover (0); if (n == 3) f.params[1].value = 1500.0f;
        const int a = n == 3 ? 2 : 1, b = n == 3 ? 1 : 2; f.bandChains[0] = old->bandChains[0]; f.bandChains[(size_t) a] = old->bandChains[(size_t) b]; f.bandLevelDb[0] = old->bandLevelDb[0]; f.bandLevelDb[(size_t) a] = old->bandLevelDb[(size_t) b]; f.mute[0] = old->mute[0]; f.mute[(size_t) a] = old->mute[(size_t) b]; f.solo[0] = old->solo[0]; f.solo[(size_t) a] = old->solo[(size_t) b];
        if (n == 2) for (auto& e : old->bandChains[1].effects) f.bandChains[1].effects.push_back (e->clone());   // (the middle band's effects go on in the high one)
        chain->effects[(size_t) index] = std::move (fresh);
    });
    build(); if (onLayoutChanged) onLayoutChanged();
}
void EffectCard::stepMode (int by)
{
    if (auto* e = effect(); e != nullptr && e->modes.size() > 1) { const int n = e->modes.size(); modeBox.setSelectedId ((e->mode + by + n) % n + 1, juce::sendNotificationSync); }
}
void EffectCard::timePicked (int param)
{
    auto* e = effect(); if (e == nullptr || param >= (int) e->params.size()) return; ArcKnob* k = nullptr; for (size_t i = 0; i < knobParam.size(); ++i) if (knobParam[i] == param) k = knobs[i].get(); if (k == nullptr) return;
    juce::Component::SafePointer<EffectCard> me (this);
    showNoteMenu (*k, e->params[(size_t) param], colour, ctx.proc.getBpm(), [me, param] (int note)
    {
        auto* fx = me != nullptr ? me->effect() : nullptr; if (fx == nullptr || param >= (int) fx->params.size()) return;
        me->ctx.edit ([&] (Settings&) { auto& q = fx->params[(size_t) param]; q.note = note; if (note == 0) q.value = juce::jlimit (q.min, q.max, q.value); else q.followTempo (me->ctx.proc.getBpm()); });
        me->refreshPictures(); for (auto& kk : me->knobs) { kk->updateText(); kk->repaint(); }
    });
}
// V17: the names on the top line over the picture; a click on the chosen one: all of them with their pictures
void EffectCard::chooseMode (int m)
{
    auto* e = effect(); if (e == nullptr) return;
    if (e->isSplitter()) { juce::Component::SafePointer<EffectCard> me (this); juce::MessageManager::callAsync ([me, m] { if (me != nullptr) me->setBandCount (m + 2); }); return; }
    ctx.edit ([this, m] (Settings&) { if (auto* q = effect()) q->typeChosen (juce::jmax (0, m)); }); modeBox.setSelectedId (e->mode + 1, juce::dontSendNotification); modeWords.setSelected (wordFor (e->mode)); followKnobs(); refreshPictures(); resized(); repaint();
}
void EffectCard::showModes()
{
    auto* e = effect(); auto* page = findParentComponentOfClass<EffectsPage>(); if (e == nullptr || page == nullptr || ! hasModePictures (e->type)) return; std::vector<ModeSheet::Group> gs; const auto* ws = dynamic_cast<WaveshaperEffect*> (e);
    if (ws != nullptr) for (int k = 0; k < shapes::numGroups; ++k) { ModeSheet::Group g; g.name = shapes::groupName (k); for (int i = 0; i < shapes::perGroup; ++i) g.items.push_back ({ WaveshaperEffect::shapeName (k * shapes::perGroup + i), k * shapes::perGroup + i }); gs.push_back (std::move (g)); }
    if (ws != nullptr) {} else if (const auto groups = e->modeGroups(); groups.empty()) { ModeSheet::Group g; const auto& n = modeLine.all(); for (int w = 0; w < n.size(); ++w) g.items.push_back ({ n[w], e->isSplitter() ? w : modeFor (w) }); gs.push_back (std::move (g)); }
    else for (const auto& gr : groups) { ModeSheet::Group g; g.name = gr.first; for (int k = 0; k < gr.second.second; ++k) g.items.push_back ({ e->modes[gr.second.first + k], gr.second.first + k }); gs.push_back (std::move (g)); }
    if (modeSheet == nullptr) { modeSheet = std::make_unique<ModeSheet>(); modeSheet->onPick = [this] (int m) { if (auto* q = effect(); q != nullptr && q->type == "Waveshaper") pickShape (m); else chooseMode (m); }; } page->addChildComponent (*modeSheet); modeSheet->setBounds (page->getLocalBounds());
    modeSheet->open (e->type, std::move (gs), ws != nullptr ? (ws->named() ? ws->kind : -1) : e->isSplitter() ? static_cast<SplitterEffect*> (e)->numBands() - 2 : e->mode, colour, page->getLocalArea (&modeLine, modeLine.getLocalBounds()).toFloat());
}
void EffectCard::followSpaces()
{
    auto* e = dynamic_cast<ConvolveEffect*> (effect()); if (e == nullptr) return; juce::StringArray n; int at = 0; const auto own = e->hasOwn() ? e->ownPath() : juce::String();
    if (own.isNotEmpty())   // a file of one's own: the ones beside it in its folder
    {
        const juce::File f (own); if (ownSpacesOf != own) { ownSpacesOf = own; ownSpaces.clear(); if (f.getParentDirectory().isDirectory()) for (auto& q : SpaceBox::soundsIn (f.getParentDirectory())) ownSpaces.push_back (q); if (std::find (ownSpaces.begin(), ownSpaces.end(), f) == ownSpaces.end()) { ownSpaces.clear(); ownSpaces.push_back (f); } }
        for (size_t i = 0; i < ownSpaces.size(); ++i) { n.add (ownSpaces[i] == f ? e->soundName() : ownSpaces[i].getFileNameWithoutExtension()); if (ownSpaces[i] == f) at = (int) i; }
    }
    else { ownSpaces.clear(); ownSpacesOf.clear(); for (auto& q : impulse::list (e->mode)) n.add (q.name); at = e->preset(); if (e->asBefore || e->hasOwn() || ! juce::isPositiveAndBelow (at, n.size())) { n.add (e->soundName()); at = n.size() - 1; } }
    presetLine.colour = colour; presetLine.set (n, at);
}
int EffectCard::wordFor (int m) const { auto* e = effect(); if (e != nullptr) for (int i = 0; i < (int) e->modeOrder.size(); ++i) if (e->modeOrder[(size_t) i] == m) return i; return m; }
int EffectCard::modeFor (int w) const { auto* e = effect(); return e != nullptr && juce::isPositiveAndBelow (w, (int) e->modeOrder.size()) ? e->modeOrder[(size_t) w] : w; }
EffectCard::EffectCard (Context& c, juce::Colour col) : colour (col), space (c), ctx (c)
{
    addChildComponent (space); space.effect = [this] { return dynamic_cast<ConvolveEffect*> (effect()); }; space.onChange = [this] { followKnobs(); refreshPictures(); repaint(); };
    for (auto* p : std::initializer_list<juce::Component*> { &anim, &wave, &splitGraph, &bands, &splitView, &shaper, &shapes, &eqView, &modeWords, &bandWords, &snapWord, &alikeWord, &flipWord, &resetWord, &closeWord, &shapeAB, &modeLine, &presetLine, &colourView, &kindWords, &pageWords, &clipWords, &colourWord, &dirtWords, &placeWords, &head1, &head2, &head3 }) addChildComponent (*p);
    presetLine.setSizes (15.5f, 13.5f, 11.5f, true); setHint (presetLine, "Another space"); presetLine.onAll = [this] { space.openMenu (presetLine); };     // V17 (739): the Convolve's second line: the spaces of its mode, or the files beside one's own
    presetLine.onChoose = [this] (int i)
    {
        auto* e = dynamic_cast<ConvolveEffect*> (effect()); if (e == nullptr) return; if (! ownSpaces.empty()) { if (i < (int) ownSpaces.size()) space.loadFile (ownSpaces[(size_t) i]); return; }
        if (i < (int) impulse::list (e->mode).size()) { ctx.edit ([e, i] (Settings&) { e->choose (i); }); if (space.onChange) space.onChange(); }
    };
    modeLine.onChoose = [this] (int w) { auto* e = effect(); if (e != nullptr && e->type == "Waveshaper") pickShape (w); else if (e != nullptr) chooseMode (e->isSplitter() ? w : modeFor (w)); };
    shapeAB.shown = { "Shape A", "Shape B" }; shapeAB.nightFont = 14.0f; shapeAB.tight = 18.0f; shapeAB.setSelected (1); shapeAB.setTooltip ("SHAPE A: the curve with Amount at 0 %.  SHAPE B: the curve at 100 %.  In between, one slides into the other"); shapeAB.onChange = [this] (int k) { shaper.first = k == 0; refreshPictures(); repaint(); };
    anim.onStep = [this] { if (! isDelay() || popped) return; if (const int f = (int) std::fmod (signTime() * 12.0, 1.0e6); f != signStep) { signStep = f; pageWords.repaint(); if (pitchSwitch.isVisible()) pitchSwitch.repaint(); if (head1.isVisible()) for (auto* h : headWords) h->repaint(); } };   // (twelve pictures a second)
    anim.notesPlayed = [this] { return ctx.proc.notesPlayed.load(); }; anim.loudness = [this] { return ctx.proc.loudness.load(); }; anim.tone = [this] (int i) { return ctx.proc.tones.get (i); };
    for (auto* v : std::initializer_list<LiveView*> { &bands, &splitView, &shaper, &eqView, &colourView })
    {
        v->playing = [this] { return ctx.proc.getPlayPosition(); }; v->loudness = [this] { return ctx.proc.loudness.load(); };
        v->edit = [this] (const std::function<void()>& f) { ctx.edit ([&f] (Settings&) { f(); }); };
        v->onChange = [this] { refreshPictures(); };
    }
    eqView.onSelect = [this] { refreshEqControls(); };
    shapes.onPick = [this] (int i) { pickShape (i); };
    for (int k = 0; k < shapes::numGroups; ++k) kindWords.options.add (shapes::groupName (k)); kindWords.shown = kindWords.options; setHint (kindWords, "Another kind of shapes"); kindWords.nightFont = 13.5f; kindWords.tight = 20.0f; kindWords.onChange = [this] (int k) { shapes.group = k; shapes.repaint(); };
    pageWords.shown = pageWords.options; pageWords.nightFont = 14.0f; pageWords.tight = 22.0f; pageWords.onChange = [this] (int k) { turnTo (k); }; setHint (pageWords, "Which knobs are shown");
    clipWords.shown = clipWords.options; clipWords.nightFont = 14.0f; clipWords.tight = 22.0f; setHint (clipWords, "Never louder than Output"); clipWords.onChange = [this] (int k) { ctx.edit ([this, k] (Settings&) { if (auto* q = dynamic_cast<WaveshaperEffect*> (effect())) q->params[WaveshaperEffect::clip].value = (float) k; }); refreshPictures(); };
    for (auto* w : { &dirtWords, &placeWords }) { w->shown = w->options; w->nightFont = 14.0f; w->tight = 20.0f; } setHint (dirtWords, "What kind of drive"); setHint (placeWords, "Before the echo, or on every echo"); auto word = [this] (int which, float v) { ctx.edit ([this, which, v] (Settings&) { if (auto* q = dynamic_cast<DelayEffect*> (effect())) q->params[(size_t) which].value = v; }); refreshPictures(); };
    addChildComponent (pitchSwitch); setHint (pitchSwitch, "Switches the pitch of the echoes on and off"); pitchSwitch.onClick = [this, word] { if (auto* q = dynamic_cast<DelayEffect*> (effect())) word (DelayEffect::pitchOn, q->p (DelayEffect::pitchOn) > .5f ? 0.0f : 1.0f); followKnobs(); };
    pitchSwitch.drawOwn = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool isOver) { auto* q = dynamic_cast<DelayEffect*> (effect()); const bool on = q != nullptr && q->p (DelayEffect::pitchOn) > .5f; pitchFlip.to (on ? 1.0f : 0.0f); drawPitchSign (g, r, pitchFlip.value, q != nullptr ? q->p (DelayEffect::pitch) / 24.0f : 0.0f, paper().withAlpha (isOver ? 1.0f : 0.72f), colour.brighter (isOver ? 0.65f : 0.4f), signTime()); };
    dirtWords.onChange = [word] (int k) { word (DelayEffect::dirt, (float) k); }; placeWords.onChange = [word] (int k) { word (DelayEffect::place, (float) k); };
    for (int k = 0; k < 3; ++k) { auto& h = *headWords[(size_t) k]; h.leftAlign = false; h.textSize = 15.0f; setHint (h, k == 0 ? "The first head: one time away" : k == 1 ? "The second head: twice as late" : "The third head: three times as late"); h.onClick = [this, word, k] { if (auto* q = dynamic_cast<DelayEffect*> (effect())) word (DelayEffect::head1 + k, q->p (DelayEffect::head1 + k) > .5f ? 0.0f : 1.0f); }; }
    colourWord.leftAlign = false; colourWord.textSize = 13.5f; setHint (colourWord, "Color on or off"); colourWord.onClick = [this] { ctx.edit ([this] (Settings&) { if (auto* q = dynamic_cast<WaveshaperEffect*> (effect())) { auto& v = q->params[WaveshaperEffect::colour].value; v = v > 0.5f ? 0.0f : 1.0f; } }); refreshPictures(); };
    for (auto* w : { &snapWord, &alikeWord, &flipWord, &resetWord }) { w->leftAlign = true; w->textSize = 13.5f; }
    snapWord.onClick = [this] { shaper.snap = ! shaper.snap; snapWord.lit = shaper.snap; snapWord.repaint(); }; alikeWord.onClick = [this] { shaper.alike = ! shaper.alike; alikeWord.lit = shaper.alike; alikeWord.repaint(); };
    flipWord.onClick = [this] { shaper.flip(); }; resetWord.onClick = [this] { shaper.reset(); }; closeWord.onClick = [this] { if (onClose) onClose(); };
    modeWords.nightFont = 14.0f; bandWords.nightFont = 14.0f;
    modeWords.onChange = [this] (int w) { auto* e = effect(); if (e != nullptr) chooseMode (e->isSplitter() ? w : modeFor (w)); };
    bandWords.onChange = [this] (int t) { if (auto* q = dynamic_cast<EqEffect*> (effect())) { ctx.edit ([q, t] (Settings&) { q->bands[(size_t) q->selected].type = t; }); refreshPictures(); } };
    anim.onDraw = [this] (float x0, float y0, float x1, float y1)
    {
        if (dynamic_cast<WaveshaperEffect*> (effect()) == nullptr) return;
        ctx.edit ([=] (Settings&) { static_cast<WaveshaperEffect*> (effect())->draw (x0, y0, x1, y1); });
        modeBox.setSelectedId (effect()->mode + 1, juce::dontSendNotification);
        refreshPictures();
    };
    splitGraph.onChange = [this] { ctx.proc.settingsChanged(); refreshPictures(); };
    addChildComponent (modeBox); for (auto* a : { &modeBack, &modeNext }) { addChildComponent (*a); a->onStep = [this] (int d) { stepMode (d); }; }
    modeBox.onChange = [this]
    {
        const int m = modeBox.getSelectedId() - 1;
        ctx.edit ([this, m] (Settings&) { if (auto* e = effect()) e->typeChosen (juce::jmax (0, m)); });
        followKnobs();
        refreshPictures();
    };
    onButton.textSize = 11.5f;
    onButton.onClick = [this]
    {
        ctx.edit ([this] (Settings&) { if (auto* e = effect()) e->on = ! e->on; });
        build();
        if (onLayoutChanged) onLayoutChanged();
    };
    addChildComponent (onButton);
    editBands.onClick = [this] { if (ctx.openSplitter && effect() != nullptr) ctx.openSplitter (chain, index, "SPLITTER", colour); };
    addChildComponent (editBands);
    eqGraph.onChange = [this] { ctx.proc.settingsChanged(); refreshEqControls(); refreshPictures(); };
    eqGraph.onSelect = [this] { refreshEqControls(); };
    addChildComponent (eqGraph);
    for (int t = 0; t < EqBand::numTypes; ++t) bandType.addItem (EqBand::typeName (t), t + 1);
    bandType.onChange = [this]
    {
        if (auto* eq = dynamic_cast<EqEffect*> (effect()))
        {
            const int t = bandType.getSelectedItemIndex();
            ctx.edit ([eq, t] (Settings&) { eq->bands[(size_t) eq->selected].type = juce::jmax (0, t); });
            eqGraph.repaint();
            refreshPictures();
        }
    };
    addChildComponent (bandType);
    bandOn.textSize = 11.0f;
    bandOn.onClick = [this]
    {
        if (auto* eq = dynamic_cast<EqEffect*> (effect()))
        {
            ctx.edit ([eq] (Settings&) { auto& b = eq->bands[(size_t) eq->selected]; b.on = ! b.on; });
            refreshEqControls();
            refreshPictures();
        }
    };
    addChildComponent (bandOn);
}
Effect* EffectCard::effect() const
{
    return chain != nullptr && index >= 0 && index < (int) chain->effects.size() ? chain->effects[(size_t) index].get() : nullptr;
}
void EffectCard::show (Chain* c, int i)
{
    const bool same = c == chain && i == index; chain = c; index = i;
    if (same && night() && onPage && ! lanes.empty() && laneSignature() == lanesFor)
    {
        for (auto& l : lanes) l->sync();
        if (auto* sp = static_cast<SplitterEffect*> (effect()); pop != nullptr && popBand >= 0 && (pop->index >= (int) sp->bandChains[(size_t) popBand].effects.size() || pop->knobs.empty())) closePop(); else if (pop != nullptr) pop->show (pop->chain, pop->index);
        refreshPictures(); return;
    }
    build();
}
int EffectCard::getIdealHeight() const
{
    auto* e = effect();
    if (e == nullptr) return 0;
    if (e->isEq()) return 36 + 124 + 6 + 26 + 6 + 78 + 10;
    int knobCount = 0, words = 0; for (const auto& q : e->params) ++(q.toggle ? words : knobCount);
    return 36 + (knobCount > 4 ? 78 * 2 + 6 : 78) + 12 + (words > 0 ? 30 : 0);
}
void EffectCard::build()
{
    knobs.clear();
    knobParam.clear();
    toggles.clear();
    flips.clear(); lanes.clear(); pop = nullptr; popBand = -1; if (dimmer != nullptr) dimmer->setVisible (false);
    bandTabs.clear();
    auto* e = effect();
    setVisible (e != nullptr);
    if (e == nullptr) { anim.show (nullptr, colour); wave.show (nullptr, 44100.0, nullptr, -1, colour); return; }
    setKind (*this, e->type); setHint (modeBox, "Pick its kind"); setHint (modeWords, e->isSplitter() ? "How many parts" : "Pick its kind"); setHint (bandWords, "What this band does");
    modeBox.clear (juce::dontSendNotification);
    if (const auto groups = e->modeGroups(); groups.empty())
        for (int w = 0; w < e->modes.size(); ++w) { const int m = modeFor (w); if (e->modes.size() > 10 && m == (e->modes.size() + 1) / 2) modeBox.getRootMenu()->addColumnBreak(); modeBox.addItem (e->modes[m], m + 1); }
    else
        for (const auto& gr : groups)   // many types: one menu for each kind of them
        {
            juce::PopupMenu sub;
            const auto [first, count] = gr.second;
            for (int k = 0; k < count; ++k)
            {
                if (count > 14 && k == (count + 1) / 2) sub.addColumnBreak();
                sub.addItem (first + k + 1, e->modes[first + k]);
            }
            modeBox.getRootMenu()->addSubMenu (gr.first, sub);
        }
    modeBox.setSelectedId (e->mode + 1, juce::dontSendNotification);
    if (modeSheet != nullptr) modeSheet->close();
    const bool arrows = onPage && night(); if (arrows) modeBox.getProperties().set ("arrows", true); else modeBox.getProperties().remove ("arrows"); for (auto* a : { &modeBack, &modeNext }) { a->colour = colour; a->setVisible (arrows && e->modes.size() > 1); }
    modeBox.setVisible (e->modes.size() > 1); for (auto* b : { &modeBox, &bandType }) b->getProperties().set ("menuColour", (juce::int64) colour.getARGB());
    onButton.setButtonText (e->on ? "On" : "Off");
    onButton.tinted = e->on;
    onButton.litColour = colour;
    onButton.setVisible (true);
    editBands.setVisible (e->isSplitter());
    const bool isEq = e->isEq();
    eqGraph.setVisible (isEq);
    bandType.setVisible (isEq);
    bandOn.setVisible (isEq);
    if (isEq)
    {
        auto* eq = static_cast<EqEffect*> (e);
        eqGraph.eq = eq;
        eqGraph.colour = colour;
        eqGraph.compact = false;
        for (int b = 0; b < 8; ++b)
        {
            auto t = std::make_unique<FlatButton> (juce::String (b + 1), colour);
            t->textSize = 11.0f;
            t->onClick = [this, b, eq] { eq->selected = b; refreshEqControls(); eqGraph.repaint(); };
            addAndMakeVisible (*t);
            bandTabs.push_back (std::move (t));
        }
        auto add = [this] (const juce::String& n, double lo, double hi, double skew, std::function<juce::String (double)> f, std::function<void (EqBand&, double)> set)
        {
            auto k = std::make_unique<ArcKnob> (n, std::move (f));
            k->colour = colour;
            k->setRange (lo, hi);
            if (skew > 0) k->setSkewFactorFromMidPoint (skew);
            k->onValueChange = [this, kk = k.get(), set]
            {
                if (auto* eqp = dynamic_cast<EqEffect*> (effect()))
                {
                    const double v = kk->getValue();
                    ctx.edit ([eqp, set, v] (Settings&) { set (eqp->bands[(size_t) eqp->selected], v); });
                    eqGraph.repaint();
                    refreshPictures();
                }
            };
            addAndMakeVisible (*k);
            knobs.push_back (std::move (k));
        };
        add ("FREQ", 20, 20000, 1000, [] (double v) { return formatHz (v); }, [] (EqBand& b, double v) { b.freq = (float) v; });
        add ("GAIN", -18, 18, 0, [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }, [] (EqBand& b, double v) { b.gain = (float) v; });
        add ("Q", 0.1, 18, 1.0, [] (double v) { return juce::String (v, 2); }, [] (EqBand& b, double v) { b.q = (float) v; });
        refreshEqControls();
    }
    else
    {
        std::vector<int> order = e->knobOrder;
        if (order.empty()) for (int i = 0; i < (int) e->params.size(); ++i) order.push_back (i);
        for (const int i : order)
        {
            if (e->isSplitter() && i == 1 && ! static_cast<SplitterEffect*> (e)->three) break;
            auto prm = e->params[(size_t) i];
            if (prm.hidden) continue;
            if (prm.toggle && onPage && night() && e->type == "Utility")
            {
                auto t = std::make_unique<FlipSwitch> (prm.name.contains ("LEFT") ? "Left" : "Right", colour); t->on = prm.value > 0.5f; t->turn.jump (t->on ? 1.0f : 0.0f);
                t->onClick = [this, i, b = t.get()] { ctx.edit ([this, i] (Settings&) { if (auto* fx = effect()) { auto& v = fx->params[(size_t) i].value; v = v > 0.5f ? 0.0f : 1.0f; } }); if (auto* fx = effect()) b->on = fx->p (i) > 0.5f; b->repaint(); };
                addAndMakeVisible (*t); flips.emplace_back (i, std::move (t)); continue;
            }
            if (prm.toggle && onPage && night() && e->type == "Waveshaper") continue;   // (Color: its word stands beside the pages)
            if (prm.toggle)
            {
                auto t = std::make_unique<FlatButton> (prm.name.substring (0, 1) + prm.name.substring (1).toLowerCase(), colour);
                t->textSize = 13.0f; t->lit = prm.value > 0.5f;
                t->onClick = [this, i, b = t.get()]
                {
                    ctx.edit ([this, i] (Settings&) { if (auto* fx = effect()) if (i < (int) fx->params.size()) { auto& v = fx->params[(size_t) i].value; v = v > 0.5f ? 0.0f : 1.0f; } });
                    if (auto* fx = effect()) b->lit = fx->p (i) > 0.5f;
                    b->repaint();
                    refreshPictures();
                };
                addAndMakeVisible (*t);
                t->setVisible (e->knobUsed (i)); toggles.emplace_back (i, std::move (t));
                continue;
            }
            auto k = std::make_unique<ArcKnob> (e->knobName (i), [this, i, prm] (double v) mutable { const auto* fx = effect(); if (fx != nullptr && i < (int) fx->params.size()) prm.note = fx->params[(size_t) i].note; prm.setNormalised ((float) v); return fx != nullptr && i < (int) fx->params.size() ? fx->knobText (i, prm) : prm.text(); });
            k->colour = colour;
            k->setRange (0.0, 1.0);
            k->setValue (prm.normalised(), juce::dontSendNotification);
            { auto d = prm; d.value = d.def; k->defaultValue = d.normalised(); }
            k->onValueChange = [this, i, kk = k.get()]
            {
                const double v = kk->getValue();
                ctx.edit ([this, i, v] (Settings&) { if (auto* fx = effect()) if (i < (int) fx->params.size()) { auto& q = fx->params[(size_t) i]; q.setNormalised ((float) v); q.followTempo (ctx.proc.getBpm()); if (fx->type == "Delay" && i == DelayEffect::pitch) fx->params[DelayEffect::pitchOn].value = 1; } });   // (turning PITCH switches it on)
                if (isDelay() && i == DelayEffect::pitch) { kk->setAlpha (1.0f); pitchSwitch.repaint(); }
                refreshPictures();
            };
            if (prm.timed && night()) k->onCaret = [this, i] { timePicked (i); };
            k->stops = [this, i] { const auto* fx = effect(); return fx != nullptr && i < (int) fx->params.size() ? fx->params[(size_t) i].stops() : 0; };
            k->onTyped = [this, i, kk = k.get()] (const juce::String& s) { auto* fx = effect(); if (fx == nullptr || i >= (int) fx->params.size()) return false; auto q = fx->params[(size_t) i]; if (! fx->readKnob (i, q, s)) return false; ctx.edit ([this, i, q] (Settings&) { if (auto* f = effect()) if (i < (int) f->params.size()) { auto& to = f->params[(size_t) i]; to.value = q.value; to.note = q.note; to.followTempo (ctx.proc.getBpm()); } }); if (auto* f = effect()) setKnob (*kk, f->params[(size_t) i].normalised()); kk->repaint(); refreshPictures(); return true; };
            k->leading = ! e->isSplitter() && i == e->mainKnob;
            addChildComponent (*k);
            k->setVisible (knobShown (i));
            knobs.push_back (std::move (k));
            knobParam.push_back (i);
        }
    }
    if (isEq && knobs.size() == 3) knobs[1]->leading = true;
    for (auto& k : knobs) k->large = onPage && night();
    splitGraph.splitter = dynamic_cast<SplitterEffect*> (e);
    splitGraph.large = true;
    const bool big = onPage && night(), isWs = e->type == "Waveshaper", isMb = e->type == "Multiband";
    splitGraph.setVisible (false); wave.setVisible (big && ! popped && ! isEq && ! e->isSplitter() && ! isMb && e->type != "Utility");
    if (! big) anim.show (nullptr, colour);
    if (big)
    {
        eqGraph.setVisible (false); bandType.setVisible (false); bandOn.setVisible (false); editBands.setVisible (false); for (auto& t : bandTabs) t->setVisible (false); if (isEq || e->isSplitter()) for (auto& k : knobs) k->setVisible (false);
        for (size_t q = 0; q < knobs.size() && isMb; ++q) if (knobParam[q] >= 6) { knobs[q]->beside = true; knobs[q]->setName ("Gain"); }
        // the modes as words, the chosen one lit (many types: a menu)
        const bool words = e->isSplitter() || (e->modeGroups().empty() && e->modes.size() > 1 && (e->modes.size() <= 5 || e->type == "Convolve" || ! e->modeOrder.empty()) && ! isWs);
        modeWords.colour = colour; modeWords.options = e->isSplitter() ? juce::StringArray { "2 bands", "3 bands" } : e->modes; if (! e->modeOrder.empty()) { modeWords.options.clear(); for (int m : e->modeOrder) modeWords.options.add (e->modes[m]); } modeWords.shown = modeWords.options; modeWords.setSelected (e->isSplitter() ? static_cast<SplitterEffect*> (e)->numBands() - 2 : wordFor (e->mode)); modeWords.setVisible (false); for (auto* c : std::initializer_list<juce::Component*> { &modeBox, &modeBack, &modeNext }) c->setVisible (false);   // (they keep the order and the choice; V17 shows the line instead)
        const bool line = words || e->modes.size() > 1; modeLine.setVisible (line); if (isWs) { setHint (modeLine, "Pick a shape"); modeLine.onAll = [this] { showModes(); }; } else if (line) { modeLine.colour = colour; modeLine.set (e->isSplitter() || words ? modeWords.options : e->modes, words ? modeWords.getSelected() : e->mode); setHint (modeLine, e->isSplitter() ? "How many parts" : "Pick its kind"); if (hasModePictures (e->type)) modeLine.onAll = [this] { showModes(); }; else modeLine.onAll = nullptr; }
        bandWords.options.clear(); for (int t = 0; t < EqBand::numTypes; ++t) bandWords.options.add (EqBand::typeName (t)); bandWords.shown = bandWords.options; bandWords.setVisible (isEq);
        if (e->isSplitter()) { auto* sp = static_cast<SplitterEffect*> (e); for (int b = 0; b < sp->numBands(); ++b) { lanes.push_back (std::make_unique<Lane> (*this, b, bandTint (b, sp->numBands(), colour))); addAndMakeVisible (*lanes.back()); } }
        lanesFor = laneSignature(); onButton.setVisible (true);
    }
    else { modeWords.setVisible (false); bandWords.setVisible (false); modeLine.setVisible (false); }
    for (int i = 0; i < 2; ++i)   // Utility: Stereo and Mono are two buttons beside Left and Right, no line on top (1601)
    {
        auto& q = rings[(size_t) i]; if (! big || e->type != "Utility") { q.reset(); continue; } if (q == nullptr) { q = std::make_unique<RingSwitch> (i == 1); static_cast<RingSwitch&> (*q).lit.jump (e->mode == i ? 1.0f : 0.0f); q->onClick = [this, i] { if (auto* fx = effect(); fx != nullptr && fx->mode != i) chooseMode (i); }; addAndMakeVisible (*q); }
        auto& b = static_cast<RingSwitch&> (*q); b.colour = colour; b.small = popped; b.on = e->mode == i; b.repaint(); modeLine.setVisible (false);
    }
    const bool isCv = e->type == "Convolve"; space.setVisible (big && isCv && ! popped); presetLine.setVisible (big && isCv); if (big && isCv) modeLine.setSizes (15.5f, 13.5f, 11.5f, true); else modeLine.setSizes (25.0f, 20.0f, 15.0f, false); space.curve = ! popped; bands.setVisible (big && isMb); bands.setSmall (popped); splitView.setVisible (big && e->isSplitter()); eqView.setVisible (big && isEq); shaper.setVisible (big && isWs); shapes.setVisible (big && isWs && ! popped); shapeAB.setVisible (big && isWs && ! popped); shapeAB.colour = colour; if (! isWs || popped) { shaper.first = false; shapeAB.setSelected (1); } closeWord.setVisible (big && popped);
    for (auto* w : { &snapWord, &alikeWord, &flipWord, &resetWord }) { w->setVisible (big && isWs && ! popped); w->litColour = colour; } kindWords.setVisible (big && isWs && ! popped); pageWords.setVisible (big && (isWs || isDelay())); if (big && (isWs || isDelay())) { pageWords.options = isWs ? juce::StringArray { "Curve", "Color", "Output" } : juce::StringArray { "Echo", "Sound" }; pageWords.shown = pageWords.options; } for (auto* w : { &kindWords, &pageWords, &clipWords }) w->colour = colour; colourWord.litColour = colour; kindSeen = -2; if (! isWs && ! isDelay()) knobPage = 0; if (isDelay()) knobPage = juce::jmin (knobPage, 1); pageWords.setSelected (knobPage); showDelayWords(); colourView.setVisible (big && isWs && knobPage == 1); colourWord.setVisible (big && isWs && knobPage == 1); clipWords.setVisible (big && isWs && knobPage == 2); if (big && isWs && knobPage == 1) { if (popped) shaper.setVisible (false); else wave.setVisible (false); } snapWord.lit = shaper.snap; alikeWord.lit = shaper.alike;
    refreshPictures();
    resized();
    repaint();
}
juce::Component* EffectCard::ringForTests (int k) { return rings[(size_t) k].get(); }
juce::Component* EffectCard::flipForTests (int k) { return k < (int) flips.size() ? flips[(size_t) k].second.get() : nullptr; }
void EffectCard::refreshPictures()
{
    auto* e = effect();
    if (! onPage || ! night() || e == nullptr) return;
    if (e->usesTempo()) e->followTempo (ctx.proc.getBpm());
    const bool ws = e->type == "Waveshaper"; anim.show (e->isEq() || e->isSplitter() || ws ? nullptr : e, colour);
    if (wave.isVisible()) wave.show (soundIn, soundRate, chain, index, colour);
    for (auto* v : std::initializer_list<LiveView*> { &bands, &splitView, &shaper, &eqView, &colourView }) v->colour = colour;
    if (bands.isVisible()) bands.show (e, soundIn, soundRate);
    if (splitView.isVisible()) { splitView.show (static_cast<SplitterEffect*> (e), soundIn, soundRate); for (auto& l : lanes) l->follow(); }
    if (eqView.isVisible()) { auto* q = static_cast<EqEffect*> (e); eqView.show (q, soundIn, soundRate); bandWords.colour = EqView::bandColourFor (q->selected); bandWords.setSelected (q->bands[(size_t) q->selected].type); bandWords.repaint(); }
    if (isDelay()) showDelayWords();
    if (ws || isDelay()) for (size_t i = 0; i < knobs.size() && i < knobParam.size(); ++i) if (knobs[i]->isVisible() != knobShown (knobParam[i])) { followKnobs(); if (! ws) resized(); break; }   // (V18: another curve, other knobs; also after Undo)
    if (ws)
    {
        auto* w = static_cast<WaveshaperEffect*> (e); const int now = w->named() ? w->kind : -1; if (now != kindSeen) { kindSeen = now; if (now >= 0) shapes.group = now / shapes::perGroup; } kindWords.setSelected (shapes.group); shapes.colour = colour; shapes.fx = w; shapes.repaint(); if (shaper.isVisible()) shaper.show (w, soundIn, soundRate); if (colourView.isVisible()) colourView.show (w, soundIn, soundRate);
        clipWords.setSelected (juce::roundToInt (w->p (WaveshaperEffect::clip))); { const bool on = w->p (WaveshaperEffect::colour) > 0.5f; colourWord.lit = on; colourWord.setButtonText (on ? "On" : "Off"); colourWord.repaint(); }
        if (modeLine.isVisible()) { static const auto names = [] { juce::StringArray n; for (int i = 0; i < WaveshaperEffect::numShapes; ++i) n.add (WaveshaperEffect::shapeName (i)); return n; }(); modeLine.colour = colour; modeLine.set (names, now >= 0 ? now : modeLine.all().size() == names.size() ? modeLine.chosen() : 0); modeLine.setInstead (now >= 0 ? juce::String() : w->typeWord()); }
    }
    for (int i = 0; i < 2; ++i) if (rings[(size_t) i] != nullptr) { auto& b = static_cast<RingSwitch&> (*rings[(size_t) i]); b.on = e->mode == i; b.colour = colour; b.repaint(); }
    if (modeLine.isVisible() && ! e->isSplitter() && ! ws) { modeWords.setSelected (wordFor (e->mode)); modeLine.colour = colour; modeLine.set (modeLine.all(), wordFor (e->mode)); }
    if (e->type == "Multiband") { modeLine.setInstead (multiband::differ (*e) ? multilanes::mixed : ""); for (size_t i = 0; i < knobs.size() && i < knobParam.size(); ++i) knobs[i]->setAlpha (e->knobQuiet (knobParam[i]) ? 0.34f : 1.0f); } else if (! ws) modeLine.setInstead ({}); if (e->type == "Delay") for (size_t i = 0; i < knobs.size() && i < knobParam.size(); ++i) knobs[i]->setAlpha (e->knobQuiet (knobParam[i]) ? 0.40f : 1.0f);
    if (presetLine.isVisible()) { space.show (dynamic_cast<ConvolveEffect*> (e), colour); followSpaces(); }
    for (auto& f : flips) if (const bool on = e->p (f.first) > 0.5f; f.second->on != on) { f.second->on = on; f.second->repaint(); }
    if (pop != nullptr) { pop->soundIn = soundIn; pop->soundRate = soundRate; pop->refreshPictures(); }
    // the knobs follow (undo, a preset, the graph dragged)
    if (! e->isEq())
        for (size_t i = 0; i < knobs.size() && i < knobParam.size(); ++i)
            if (const auto q = (size_t) knobParam[i]; q < e->params.size())
                if (const float at = e->params[q].normalised(); std::abs (at - (float) knobs[i]->getValue()) > 0.0005f) setKnob (*knobs[i], at);
    for (auto& t : toggles) if (t.first < (int) e->params.size() && t.second->lit != (e->p (t.first) > 0.5f)) { t.second->lit = ! t.second->lit; t.second->repaint(); }
}
// another type chosen: a knob may be something else now (the diffuser's STAGES), or not needed
void EffectCard::followKnobs()
{
    auto* e = effect();
    if (e == nullptr || e->isEq()) return;
    for (size_t i = 0; i < knobs.size() && i < knobParam.size(); ++i)
    {
        const int q = knobParam[i];
        if (q >= (int) e->params.size()) continue;
        auto& k = *knobs[i];
        k.setName (e->knobName (q)); k.setVisible (knobShown (q));
        if (const auto* f = dynamic_cast<FilterEffect*> (e); f != nullptr && q == FilterEffect::shape) k.defaultValue = filters::types()[(size_t) f->mode].shapeDefault;
        setKnob (k, e->params[(size_t) q].normalised());
        k.updateText(); k.repaint();
    }
    for (auto& t : toggles) t.second->setVisible (e->knobUsed (t.first));
    if (onPage && night()) resized();
}
void EffectCard::refreshEqControls()
{
    if (eqView.isVisible()) { refreshPictures(); return; }
    auto* eq = dynamic_cast<EqEffect*> (effect());
    if (eq == nullptr) return;
    const auto& b = eq->bands[(size_t) eq->selected];
    for (int i = 0; i < (int) bandTabs.size(); ++i)
    {
        bandTabs[(size_t) i]->lit = i == eq->selected;
        bandTabs[(size_t) i]->tinted = eq->bands[(size_t) i].on && i != eq->selected;
        bandTabs[(size_t) i]->repaint();
    }
    bandType.setSelectedItemIndex (b.type, juce::dontSendNotification);
    bandOn.setButtonText (b.on ? "Band on" : "Band off");
    bandOn.tinted = b.on;
    bandOn.litColour = colour;
    bandOn.repaint();
    if (knobs.size() == 3)
    {
        setKnob (*knobs[0], b.freq);
        setKnob (*knobs[1], b.gain);
        setKnob (*knobs[2], b.q);
    }
    eqGraph.repaint();
}
void EffectCard::paint (juce::Graphics& g)
{
    auto* e = effect();
    if (e == nullptr) return;
    if (onPage && night()) { paintNight (g); return; }
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    if (! night())   // (night: no box, the controls sit on the black)
    {
        g.setColour (control());
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (line());
        g.drawRoundedRectangle (r, 8.0f, 1.0f);
    }
    g.setColour (text());
    g.setFont (heading (20.0f));
    g.drawText (e->type, getLocalBounds().reduced (12, 0).removeFromTop (36), juce::Justification::centredLeft);
}
// night, the effect page: the icon and the name in the sound's colour, its modes and On on the right. Under it, a third each: the knobs,
// the picture, the start of the sound before (grey) and after (its colour). Many knobs: underneath, the two pictures over them
void EffectCard::paintNight (juce::Graphics& g)
{
    auto* e = effect();
    const auto W = paper(), lit = colour.brighter (0.25f).withMultipliedAlpha (e->on ? 1.0f : 0.5f);
    if (popped)
    {
        const auto r = getLocalBounds().toFloat(); g.setColour (juce::Colour (0xff101014)); g.fillRoundedRectangle (r, 16.0f);
        fxart::drawIcon (g, juce::Rectangle<float> (27.0f, 27.0f).withCentre ({ 32.0f, 29.0f }), e->type, lit); g.setColour (lit); g.setFont (heading (22.0f)); g.drawText (e->type, juce::Rectangle<float> (56, 12, 260, 34), juce::Justification::centredLeft);
        const float nw = juce::GlyphArrangement::getStringWidth (heading (22.0f), e->type); g.setColour (W.withAlpha (0.45f)); g.setFont (body (12.5f)); g.drawText ("on " + soundName, juce::Rectangle<float> (56 + nw + 12, 14, 120, 34), juce::Justification::centredLeft); if (clipWords.isVisible()) { g.setColour (W.withAlpha (0.62f)); g.setFont (body (12.0f, true)); g.drawText ("Clip", clipWords.getBounds().translated (0, -26), juce::Justification::centred, false); } delayLabels (g, W); return;
    }
    delayLabels (g, W); const auto top = getLocalBounds().toFloat().withHeight (40.0f);
    fxart::drawIcon (g, juce::Rectangle<float> (33.0f, 33.0f).withCentre ({ 18.0f, top.getCentreY() }), e->type, lit);
    g.setColour (lit); g.setFont (heading (27.0f));
    g.drawText (e->type, top.withTrimmedLeft (50.0f), juce::Justification::centredLeft);
    const float nw = juce::GlyphArrangement::getStringWidth (heading (27.0f), e->type);
    g.setColour (W.withAlpha (0.45f)); g.setFont (body (13.0f));
    if (e->type != "Delay") g.drawText ("on " + soundName, top.withTrimmedLeft (50.0f + nw + 14.0f).translated (0.0f, 3.0f), juce::Justification::centredLeft);   // (the Delay: Echo and Sound stand there)
    if (presetLine.isVisible()) { g.setColour (W.withAlpha (0.42f)); g.setFont (body (11.5f, true)); for (const auto* l : { &modeLine, &presetLine }) g.drawText (l == &modeLine ? "Mode" : "Preset", juce::Rectangle<int> (l->getX() - 74, l->getY(), 62, l->getHeight()), juce::Justification::centredRight, false); }
    if (clipWords.isVisible()) { g.setColour (W.withAlpha (0.62f)); g.setFont (body (13.0f, true)); g.drawText ("Clip", clipWords.getBounds().translated (0, -34), juce::Justification::centred, false); }
    if (e->type == "Multiband") { g.setColour (W.withAlpha (0.42f)); g.setFont (body (11.5f, true)); g.drawText ("All three", modeLine.getBounds().withX (modeLine.getRight() + 14).withWidth (90), juce::Justification::centredLeft, false); }
    if (e->isEq()) { g.setFont (body (12.0f)); g.setColour (W.withAlpha (0.42f)); g.drawText ("Double-click: add a band     Scroll on a dot: narrower or wider     Right-click: take it away", juce::Rectangle<int> (getWidth() - 720, bandWords.getY(), 720, bandWords.getHeight()), juce::Justification::centredRight); }
}
namespace
{
void placeKnob (ArcKnob& k, float cx, float cy, float ring, float wide = 124.0f) { k.ring = ring; const float h = (ring + 36.0f) * 2.0f; k.setBounds (juce::Rectangle<float> (wide, h).withCentre ({ cx, cy }).toNearestInt()); }
}
void EffectCard::resizedNight()
{
    auto* e = effect();
    auto r = getLocalBounds();
    pageWords.nightFont = 14.0f; pageWords.tight = 22.0f; pageWords.beforeW = 0.0f; if (popped) { resizedPopped(); return; }
    auto top = r.removeFromTop (40);
    onButton.setBounds (top.removeFromRight (44).withSizeKeepingCentre (44, 30)); top.removeFromRight (18);
    if (! toggles.empty()) { top.removeFromRight (26); for (size_t i = toggles.size(); i-- > 0;) { const int tw = (int) std::ceil (juce::GlyphArrangement::getStringWidth (body (14.0f, true), toggles[i].second->getButtonText())) + 10; toggles[i].second->setBounds (top.removeFromRight (tw).withSizeKeepingCentre (tw, 28)); } }     // Freeze
    r.removeFromTop (4);
    if (e == nullptr) return;
    layoutNight (r);
    if (modeLine.isVisible() && e->type != "Waveshaper") { const bool own = anim.isVisible() && ! anim.getBounds().isEmpty() && fxart::isLive (*e); const auto over = e->type == "Multiband" ? bands.getBounds() : own ? anim.getBounds().withTrimmedLeft (head1.isVisible() && ! popped ? -88 : 0) : getLocalBounds(); modeLine.setBounds (juce::Rectangle<int> (own && e->type != "Multiband" ? over.getWidth() : 440, 34).withCentre ({ over.getCentreX(), 17 })); if (presetLine.isVisible()) { const auto two = juce::Rectangle<int> (juce::jmin (470, over.getWidth()), 21).withCentre ({ over.getCentreX(), 9 }); modeLine.setBounds (two); presetLine.setBounds (two.translated (0, 21)); } }
}
// V20 (30 Dec, 23:33: "more noticeable"; 31 Dec, 02:10): Echo and Sound large in the title's row, each with its sign out of squares, twelve pictures a second, as on an old screen. Both go on by themselves. t: seconds; under 0: at rest
void drawPageSign (juce::Graphics& g, juce::Rectangle<float> r, int i, juce::Colour ink, double t)
{
    const float cy = r.getCentreY(), x = r.getX() + 2.0f; const auto rnd = [] (int n) { const double q = std::sin (n * 12.9898 + 4.1) * 43758.5453; return (float) (q - std::floor (q)); };
    if (i == 0)   // Echo (1872): one after the other the bars bloop up, to the right, and blink away to the right
    {
        const float u = 2.9f, a[] { 1.0f, .76f, .56f, .40f }; static const int cols[] { 2, 2, 1, 1 }, high[] { 8, 6, 4, 2 }, from[] { 0, 3, 6, 8 }; const int f = t < 0 ? -1 : (int) (std::fmod (t, 2.75) * 12.0);
        for (int k = 0; k < 4; ++k)
        {
            const int on = f < 0 ? 9 : f - 2 * k; if (on < 0) continue; const int rows = on == 0 ? 2 : on == 1 ? juce::jmax (2, high[k] - 2) : high[k], late = f < 0 ? -1 : on - 20; if (late > 5) continue; float al = juce::jmin (1.0f, a[k] + (f >= 0 && on == 2 ? 0.25f : 0.0f)), dx = 0.3f; if (late >= 0) { dx += (float) (late / 2) * u; al *= late % 2 ? 0.22f : 1.0f - 0.16f * (float) late; }
            g.setColour (ink.withMultipliedAlpha (al)); for (int c = 0; c < cols[k]; ++c) for (int q = 0; q < rows; ++q) g.fillRect (x + dx + (float) (from[k] + c) * u, cy + ((float) q - 0.5f * (float) rows) * u + 0.3f, 2.35f, 2.35f);
        }
        return;
    }
    const float T = t < 0 ? 0.0f : (float) std::fmod (t, 3600.0); const double tau = juce::MathConstants<double>::twoPi;
    // Sound (1867): a worn wave loads, block by block, and turns into a field of squares that two waves run through; and back
    const float u = 2.0f; const int f = t < 0 ? 0 : (int) (T * 12.0f); const float Q = (float) f / 12.0f, c = std::fmod (Q, 5.0f); const float e = t < 0 ? 0.0f : c < 1.4f ? 0.0f : c < 2.4f ? c - 1.4f : c < 4.0f ? 1.0f : 5.0f - c;
    std::vector<juce::Point<float>> w; { int before = 0; for (int i = 0; i < 11; ++i) { const int j = juce::roundToInt (-4.4f * std::sin ((float) tau * (float) i / 10.0f)); for (int k = juce::jmin (j, i ? before : j); k <= juce::jmax (j, i ? before : j); ++k) w.push_back ({ x + 2.2f + (float) i * u, cy + (float) k * u }); before = j; } }
    const float tear = t < 0 ? 2.0f : std::fmod (Q * 9.0f, 13.0f) - 6.0f; const auto sq = [&] (float X, float Y, float d, float al) { if (al < 0.02f || d < 0.2f) return; g.setColour (ink.withMultipliedAlpha (juce::jmin (1.0f, al))); g.fillRect (X - d * 0.5f, Y - d * 0.5f, d, d); };
    const auto worn = [&] (juce::Point<float> q, float much, float al) { const float dx = std::abs ((q.y - cy) / u - tear) < 1.2f ? 1.6f * u * much : 0.0f; sq (q.x - 1.4f * u + dx, q.y, u, 0.24f * al * much); sq (q.x + 1.4f * u + dx, q.y, u, 0.38f * al * much); sq (q.x + dx, q.y, u, al); };
    const auto field = [&] (int i, int j, float& X, float& Y, float& d, float& al) { const float q = juce::jlimit (0.0f, 1.0f, 0.5f + 0.34f * std::sin (1.15f * (float) i - 4.2f * Q) + 0.34f * std::sin (1.25f * (float) j + 0.55f * (float) i + 3.0f * Q)); X = x + 1.8f + 4.1f * (float) i; Y = cy - 10.2f + 4.1f * (float) j; d = 0.8f + 3.0f * q; al = 0.25f + 0.75f * q; };
    const auto shows = [&] (float X, float Y) { const int i = juce::jlimit (0, 6, (int) ((X - x) / 4.1f)), j = juce::jlimit (0, 5, (int) ((Y - cy + 12.2f) / 4.1f)); return rnd (i * 13 + j * 29 + 5) < e; };
    for (auto& q : w) if (! shows (q.x, q.y)) worn (q, 1.0f, 1.0f); for (int i = 0; i < 7; ++i) for (int j = 0; j < 6; ++j) { float X, Y, d, al; field (i, j, X, Y, d, al); if (shows (X, Y)) { const float fresh = juce::jlimit (0.0f, 1.0f, (e - rnd (i * 13 + j * 29 + 5)) * 6.0f); sq (X, Y, e < 1.0f && fresh < 1.0f ? 3.9f : d, e < 1.0f && fresh < 1.0f ? 1.0f : al); } }
}
// The switch of PITCH (1875; 31 Dec, 02:36). Off: the squares of the Delay's own sign, straight across, a light runs along them and they blink away. on: lit; the further the knob, the steeper they climb, or fall under 0. far: -1 .. 1
void drawPitchSign (juce::Graphics& g, juce::Rectangle<float> r, float on, float far, juce::Colour rest, juce::Colour lit, double t)
{
    const auto c = r.getCentre(); constexpr int many = 7; const float s = 5.5f, dx = 7.4f, q = juce::jlimit (0.0f, 1.0f, on), slope = -5.6f * q * (far < 0 ? -1.0f : 1.0f) * std::pow (juce::jmin (1.0f, std::abs (far)), 0.72f); const int at = t < 0 ? -1 : (int) std::fmod (t * 10.0, 16.0);
    for (int i = 0; i < many; ++i)
    {
        const float k = (float) i - 3.0f, base = 1.0f - 0.115f * (float) i; const int gone = at - i; float al = base * (t < 0 ? 1.0f : 0.70f), white = 0.0f; if (t >= 0) { if (gone == 0) { al = 1.0f; white = 0.6f; } else if (gone == 1) { al = juce::jmax (al, 0.85f); white = 0.2f; } else if (gone >= 5 && gone <= 8) al *= gone % 2 ? 0.18f : 0.55f; }   // (it lights up, then it blinks away)
        g.setColour (rest.interpolatedWith (lit, q).interpolatedWith (juce::Colours::white, white * q).withMultipliedAlpha (al)); g.fillRect (c.x + k * dx - s * 0.5f, c.y + std::round (k * slope * 2.0f) * 0.5f - s * 0.5f, s, s);
    }
}
// Warm, Grit, Hard (1862), on a grid of squares: a line, a line that crumbles, blocks
void drawDirtSign (juce::Graphics& g, juce::Rectangle<float> r, int k, juce::Colour ink, double)
{
    const auto c = r.getCentre(); const float tau = juce::MathConstants<float>::twoPi; const auto rnd = [] (int n) { const double q = std::sin (n * 12.9898 + 4.1) * 43758.5453; return (float) (q - std::floor (q)); };
    const float u = 2.5f; const int n = 14; int before = 0; const auto px = [&] (int i, int j, float al) { g.setColour (ink.withMultipliedAlpha (al)); g.fillRect (c.x + ((float) i - 7.0f) * u, c.y + ((float) j - 0.5f) * u, u * 0.94f, u * 0.94f); };
    for (int i = 0; i < n; ++i) { const float s = std::sin (tau * ((float) i + 0.5f) / (float) n); int j = juce::roundToInt (-4.0f * s); if (k == 2) j = s > 0 ? -4 : 4; if (k == 1) j += juce::roundToInt (2.6f * (rnd (i * 3 + 1) - 0.5f)); if (k == 2) { for (int q = 0; q <= 4; ++q) px (i, s > 0 ? -q : q, q == 4 ? 1.0f : 0.34f); } else { for (int q = juce::jmin (j, i && k == 0 ? before : j); q <= juce::jmax (j, i && k == 0 ? before : j); ++q) px (i, q, 1.0f); if (k == 1) { px (i, j + (rnd (i + 60) > 0.5f ? 1 : -1), 0.75f); if (rnd (i * 5) > 0.45f) px (i, j + (rnd (i + 90) > 0.5f ? 3 : -3), 0.45f); } } before = j; }
}
// where the drive is: grains before clean echoes; echoes with the grains on every one of them
void drawPlaceSign (juce::Graphics& g, juce::Rectangle<float> r, int k, juce::Colour ink, double)
{
    const auto c = r.getCentre(); const float h[] { 20, 14, 9 }; const auto grains = [&] (float x, float y, float z) { static const float d[][3] { { -3.4f, -3.2f, 2.8f }, { 2.6f, -3.8f, 2.1f }, { -0.4f, 1.0f, 3.2f }, { 4.0f, 2.4f, 2.0f }, { -4.2f, 3.9f, 2.0f } }; for (auto& q : d) g.fillRect (x + q[0] * z - q[2] * 0.5f, y + q[1] * z - q[2] * 0.5f, q[2], q[2]); };
    if (k == 0) { g.setColour (ink); grains (c.x - 15.0f, c.y, 1.15f); for (int i = 0; i < 3; ++i) { g.setColour (ink.withMultipliedAlpha (1.0f - 0.26f * (float) i)); g.fillRoundedRectangle (c.x - 2.0f + 8.0f * (float) i, c.y - h[i] * 0.5f, 4.0f, h[i], 2.0f); } return; }
    for (int i = 0; i < 3; ++i) { const float x = c.x - 17.0f + 15.0f * (float) i; g.setColour (ink.withMultipliedAlpha (1.0f - 0.24f * (float) i)); g.fillRoundedRectangle (x, c.y - h[i] * 0.5f, 4.0f, h[i], 2.0f); static const float d[][2] { { 7.2f, -5.0f }, { 8.6f, 1.0f }, { 6.8f, 5.6f }, { 10.2f, -2.2f } }; for (int q = 0; q < 4; ++q) g.fillRect (x + d[q][0] - 1.1f, c.y + d[q][1] * h[i] / 16.0f - 1.1f, 2.2f, 2.2f); }
}
// 1, 2, 3 as an old screen writes them
static void pixelNumber (juce::Graphics& g, int k, juce::Point<float> centre, float u) { static const char* const d[] { "010110010010111", "111001111100111", "111001011001111" }; for (int i = 0; i < 15; ++i) if (d[juce::jlimit (0, 2, k)][i] == '1') g.fillRect (centre.x + ((float) (i % 3) - 1.5f) * u, centre.y + ((float) (i / 3) - 2.5f) * u, u * 0.96f, u * 0.96f); }
// The Tape's three heads, each at the beginning of its own line: a click switches it on or off; when its echo comes, it lights up and sends it off again
static void drawTapeHead (juce::Graphics& g, juce::Rectangle<float> r, int k, bool on, bool over, juce::Colour colour, float hit, double T)
{
    // 1868: a reel as an old game draws it, out of squares; it turns in steps while it is on; its number before it
    const auto lit = colour.brighter (0.4f), W = paper(); const float cy = r.getCentreY(), R = r.getRight(), tau = juce::MathConstants<float>::twoPi, cx = R - 32.0f, u = 3.5f, a = on ? (float) std::floor (std::fmod (T * 0.75, 1.0) * 24.0) / 24.0f * tau : 0.35f; constexpr int size = 6; const float out = (float) size + 0.35f; juce::Point<int> holes[3]; for (int q = 0; q < 3; ++q) { const float b = a + tau * (float) q / 3.0f; holes[q] = { juce::roundToInt (3.5f * std::cos (b)), juce::roundToInt (3.5f * std::sin (b)) }; }
    for (int i = -size; i <= size; ++i) for (int j = -size; j <= size; ++j)
    {
        const float q = std::sqrt ((float) (i * i + j * j)); if (q > out || (i == 0 && j == 0)) continue; bool open = false; for (auto& h : holes) open = open || (std::abs (i - h.x) <= 1 && std::abs (j - h.y) <= 1); if (open) continue; const bool rim = q > out - 1.15f;
        g.setColour (on ? (rim ? lit : colour.interpolatedWith (lit, 0.25f)).interpolatedWith (juce::Colours::white, (rim ? 0.85f : 0.45f) * hit).withMultipliedAlpha (rim ? 1.0f : 0.66f + 0.34f * hit) : W.withAlpha ((rim ? 0.36f : 0.12f) + (over ? 0.20f : 0.0f))); g.fillRect (cx + ((float) i - 0.5f) * u, cy + ((float) j - 0.5f) * u, u * 0.93f, u * 0.93f);
    }
    g.setColour (on ? juce::Colours::white.withAlpha (0.80f + 0.20f * hit) : W.withAlpha (over ? 0.62f : 0.36f)); pixelNumber (g, k, { R - 71.0f, cy }, 5.0f);
}
// how brightly head k is lit right now: every note comes past it again and again, each time softer
static float headHit (const fxart::Live& l, int k)
{
    if (l.v.size() < 10) return 0.0f; const double T = juce::jmax (0.05, l.v[0]) * (k + 1), keep = juce::jlimit (0.0, 0.97, l.v[9]); double best = 0; for (double a : l.age) if (a > T && a < 60.0) { const int n = (int) std::floor (a / T); best = juce::jmax (best, std::pow (keep, n - 1) * std::exp (-(a - n * T) / 0.16)); } return (float) best;
}
void EffectCard::delayLabels (juce::Graphics& g, juce::Colour W) const
{
    if (popped) { delayLabelsSmall (g, W); return; }
    if (dirtWords.isVisible()) { g.setFont (body (18.0f, true)); g.setColour (W.withAlpha (0.72f)); g.drawText ("Drive modes", juce::Rectangle<int> (dirtWords.getX(), dirtWords.getY() - 32, 160, 26), juce::Justification::centredLeft, false); g.drawText ("Drive position", juce::Rectangle<int> (placeWords.getX(), dirtWords.getY() - 32, 190, 26), juce::Justification::centredLeft, false); }
}
void EffectCard::delayLabelsSmall (juce::Graphics& g, juce::Colour W) const { g.setColour (W.withAlpha (0.45f)); g.setFont (body (12.5f, true)); if (head1.isVisible()) g.drawText ("Heads", juce::Rectangle<int> (head1.getX() - 66, head1.getY(), 58, head1.getHeight()), juce::Justification::centredRight, false); if (dirtWords.isVisible() && ! popped) g.drawText ("Drive", juce::Rectangle<int> (dirtWords.getX() - 52, dirtWords.getY(), 40, dirtWords.getHeight()), juce::Justification::centredRight, false); }
void EffectCard::placeHeads (juce::Rectangle<int> line) { for (int k = 0; k < 3; ++k) { auto& h = *headWords[(size_t) k]; if (popped) h.drawOwn = nullptr; else h.drawOwn = [this, k] (juce::Graphics& g, juce::Rectangle<float> r, bool o) { const bool on = headWords[(size_t) k]->lit; drawTapeHead (g, r, k, on, o, colour, on ? headHit (anim.liveNow(), k) : 0.0f, anim.liveNow().T); }; } if (! popped) { const float cell = (float) line.getHeight() / 138.0f * 10.6f; for (int k = 0; k < 3; ++k) headWords[(size_t) k]->setBounds (juce::Rectangle<float> ((float) line.getX(), (float) line.getCentreY() + cell * 4.0f * (float) (k - 1) - 29.0f, (float) line.getWidth(), 58.0f).toNearestInt()); return; }   /* (31 Dec, 00:23: one under the other, each at the end of its own line) */ int x = line.getRight() - 8; for (int k = 3; --k >= 0;) { x -= 26; headWords[(size_t) k]->setBounds (x, line.getY(), 26, 24); x -= 6; } }   // "Heads" stands before them
void EffectCard::layoutNight (juce::Rectangle<int> r)
{
    auto* e = effect();
    const float X = (float) r.getX(), Y = (float) r.getY(), H = (float) r.getHeight(); const int W_ = r.getWidth(), gap = 18, third = (W_ - gap * 2) / 3;
    if (e->isEq()) { eqView.setBounds (r.withTrimmedBottom (38)); bandWords.setBounds (r.getX(), r.getBottom() - 32, (int) std::ceil (bandWords.idealNightWidth()) + 4, 30); return; }
    if (e->isSplitter())
    {
        const int sh = juce::jmin (214, r.getHeight() * 54 / 100); splitView.setBounds (r.removeFromTop (sh)); r.removeFromTop (10); const int n = (int) lanes.size(), lw = (W_ - gap * (n - 1)) / juce::jmax (1, n);
        for (int i = 0; i < n; ++i) lanes[(size_t) i]->setBounds (r.getX() + i * (lw + gap), r.getY(), lw, r.getHeight());
        if (dimmer != nullptr) dimmer->setBounds (splitView.getBounds());
        if (pop != nullptr) pop->setBounds (juce::Rectangle<int> (juce::jmin (940, W_ - 40), 232).withCentre ({ getWidth() / 2, splitView.getBounds().getCentreY() + 10 }));
        return;
    }
    if (e->type == "Waveshaper")
    {
        shaper.setBounds (r.removeFromLeft (560)); shapeAB.setBounds (shaper.getX() + 28, shaper.getY() + 24, (int) std::ceil (shapeAB.idealNightWidth()) + 2, 24); shapeAB.toFront (false); r.removeFromLeft (28); modeLine.setBounds (juce::Rectangle<int> (440, 34).withCentre ({ r.getCentreX(), 17 }));
        { auto line = r.removeFromTop (26); int x = line.getRight(); for (auto* w : { &resetWord, &flipWord, &alikeWord, &snapWord }) { const int ww = (int) juce::GlyphArrangement::getStringWidth (body (13.5f, true), w->getButtonText()) + 6; w->setBounds (x - ww, line.getY() - 4, ww, 24); x -= ww + 20; } kindWords.setBounds (line.getX(), line.getY() - 4, (int) std::ceil (kindWords.idealNightWidth()) + 4, 24); }
        shapes.setBounds (r.removeFromTop (114)); r.removeFromTop (10); auto low = r.removeFromBottom (120); { auto line = r.removeFromBottom (30); pageWords.setBounds (line.getX(), line.getY() + 6, (int) std::ceil (pageWords.idealNightWidth()) + 4, 24); colourWord.setBounds (line.getRight() - 40, line.getY() + 6, 40, 24); } wave.setBounds (r); colourView.setBounds (r);
        const auto used = usedKnobs(); float left = (float) low.getX(); if (knobPage == 2) { const float cw = clipWords.idealNightWidth() + 4.0f; clipWords.setBounds (juce::Rectangle<float> (left + 24.0f, (float) low.getCentreY() - 2.0f, cw, 28.0f).toNearestInt()); left += cw + 64.0f; }
        const float step = juce::jmin (132.0f, ((float) low.getRight() - left - 20.0f) / (float) juce::jmax (1, (int) used.size())); for (size_t i = 0; i < used.size(); ++i) placeKnob (*used[i], left + step * ((float) i + 0.5f), (float) low.getCentreY(), i == 0 ? 25.0f : 22.0f, juce::jmin (124.0f, step));
        return;
    }
    if (e->type == "Utility")
    {
        const auto used = usedKnobs(); const float step = 0.885f * juce::jmin (156.0f, ((float) W_ - 250.0f) / (float) juce::jmax (1, (int) used.size())); for (size_t i = 0; i < used.size(); ++i) placeKnob (*used[i], X + 82.0f + (float) i * step, Y + H * 0.5f + 4.0f, i == 0 ? 38.0f : 32.0f, 140.0f);
        const float mix = X + 82.0f + step * (float) (juce::jmax (1, (int) used.size()) - 1) + 32.0f, to = (float) r.getRight() - 60.0f, d = (to - mix) / 4.0f, y = Y + H * 0.5f + 4.0f; auto at = [&] (int i) { return juce::Rectangle<float> (juce::jmin (100.0f, d), 110).withCentre ({ mix + d * (float) i, y }).toNearestInt(); };
        for (size_t i = 0; i < flips.size(); ++i) flips[i].second->setBounds (at (3 + (int) i)); for (int i = 0; i < 2; ++i) if (rings[(size_t) i] != nullptr) rings[(size_t) i]->setBounds (at (1 + i));
        return;
    }
    if (e->type == "Multiband")
    {
        const int bx = r.getX() + 476; bands.setBounds (bx, r.getY() + 2, juce::jmax (300, W_ - 476 - 136), r.getHeight() - 4);
        for (size_t i = 0; i < knobs.size(); ++i)
        {
            const int q = knobParam[i]; if (q < 6) placeKnob (*knobs[i], X + 66.0f + (float) (q % 3) * 140.0f, Y + (q < 3 ? H * 0.25f : H * 0.76f), 21.0f);
            else { const auto b = bands.band (q - 6); knobs[i]->ring = 19.0f; knobs[i]->setBounds (bands.getRight() + 10, bands.getY() + (int) b.getY(), r.getRight() - bands.getRight() - 10, (int) b.getHeight()); }
        }
        return;
    }
    const auto used = usedKnobs(); const int n = (int) used.size();
    if (e->type == "Convolve")   // V13: the three that matter most, the space under them, the rest below
    {
        anim.setBounds (r.getX() + third + gap, r.getY(), third, r.getHeight()); wave.setBounds (r.getX() + 2 * (third + gap), r.getY(), third, r.getHeight()); const float mid = X + (float) third * 0.5f, k = juce::jlimit (0.8f, 1.15f, H / 252.0f); const int low = n - 3;
        for (int i = 0; i < juce::jmin (3, n); ++i) placeKnob (*used[(size_t) i], mid + (float) (i - 1) * 122.0f, Y + H * (low > 0 ? 0.18f : 0.27f), (low > 0 ? 20.0f : 24.0f) * k, 120.0f); space.setBounds (juce::Rectangle<float> (300.0f, 46.0f).withCentre ({ mid, Y + H * (low > 0 ? 0.485f : 0.76f) }).toNearestInt()); for (int i = 0; i < low; ++i) placeKnob (*used[(size_t) i + 3], mid + ((float) i - 2.0f) * 84.0f, Y + H * 0.80f, 15.0f * k, 84.0f); space.toFront (false); return;
    }
    if (e->type == "Delay")   // V18: two pages. Echo: up to seven knobs, and the Tape's heads; Sound: four, and under them what kind of drive and where
    {
        const bool heads3 = head1.isVisible(); const int hw = heads3 ? 88 : 0; anim.setBounds (r.getX() + third + gap + hw, r.getY(), third - hw, r.getHeight()); if (heads3) placeHeads ({ anim.getX() - hw, r.getY(), hw, r.getHeight() }); wave.setBounds (r.getX() + 2 * (third + gap), r.getY(), third, r.getHeight()); const float h = H - 6.0f;
        pageWords.nightFont = 23.0f; pageWords.tight = 34.0f; pageWords.beforeW = 36.0f; pageWords.before = [this] (juce::Graphics& g, juce::Rectangle<float> q, int k, juce::Colour ink, double) { drawPageSign (g, q, k, ink, signTime()); }; { const int w = (int) std::ceil (pageWords.idealNightWidth()) + 4; pageWords.setBounds (r.getX() + third - w, 2, w, 38); }
        dirtWords.nightFont = placeWords.nightFont = 19.0f; dirtWords.tight = placeWords.tight = 18.0f;
        if (knobPage == 1) { const float w = (float) third / (float) juce::jmax (1, n); for (int i = 0; i < n; ++i) placeKnob (*used[(size_t) i], X + w * ((float) i + 0.5f), Y + h * 0.24f, 21.0f, w); if (n > 0) { const float px = X + w * ((float) n - 0.5f), py = Y + h * 0.24f + 76.0f; pitchSwitch.setBounds (juce::Rectangle<float> (64.0f, 42.0f).withCentre ({ px, py }).toNearestInt()); pitchSwitch.toFront (false); } dirtWords.aboveH = 34.0f; dirtWords.tight = 26.0f; dirtWords.before = [] (juce::Graphics& g, juce::Rectangle<float> q, int k, juce::Colour ink, double t) { drawDirtSign (g, q, k, ink, t); }; placeWords.aboveH = 34.0f; placeWords.tight = 22.0f; placeWords.before = [] (juce::Graphics& g, juce::Rectangle<float> q, int k, juce::Colour ink, double t) { drawPlaceSign (g, q, k, ink, t); }; placeWords.shown = { "Before echo", "After echo" }; const int a = (int) std::ceil (dirtWords.idealNightWidth()) + 4, b = (int) std::ceil (placeWords.idealNightWidth()) + 4, y = r.getBottom() - 66; dirtWords.setBounds (r.getX() + 8, y, a, 60); placeWords.setBounds (r.getX() + third - b - 4, y, b, 60); return; }   // (31 Dec, 01:32: "Drive modes", its three small signs under it)
        if (n <= 4) { const float w = (float) third / (float) n; for (int i = 0; i < n; ++i) placeKnob (*used[(size_t) i], X + w * ((float) i + 0.5f), Y + h * 0.5f, used[(size_t) i]->leading ? 27.0f : 23.0f, w); return; }
        const int per = n <= 6 ? 3 : 4; for (int i = 0; i < n; ++i) { const int row = i / per, in = row == 0 ? per : n - per; const float w = (float) third / (float) per; placeKnob (*used[(size_t) i], X + w * ((float) (i % per) + 0.5f) + (row == 0 || in == per ? 0.0f : w * 0.5f * (float) (per - in)), Y + H * (row == 0 ? 0.26f : 0.77f), 19.0f, w); } return;
    }
    if (e->type == "Hyper / Dimension" && n == 6)   // the Hyper's four on top, the Dimension's two under them
    {
        anim.setBounds (r.getX() + third + gap, r.getY(), third, r.getHeight()); wave.setBounds (r.getX() + 2 * (third + gap), r.getY(), third, r.getHeight()); const float w = (float) third / 4.0f; for (int i = 0; i < 6; ++i) placeKnob (*used[(size_t) i], X + w * (i < 4 ? (float) i + 0.5f : (float) (i - 4) + 1.5f), Y + H * (i < 4 ? 0.26f : 0.77f), 19.0f, w); return;
    }
    if (e->type == "Hyper / Dimension" && n == 9)   // Vintage: the Hyper's four on top; the Dimension's two and Drift, Wobble, Warmth under them
    {
        anim.setBounds (r.getX() + third + gap, r.getY(), third, r.getHeight()); wave.setBounds (r.getX() + 2 * (third + gap), r.getY(), third, r.getHeight()); for (int i = 0; i < 9; ++i) { const float w = (float) third / (i < 4 ? 4.0f : 5.0f); placeKnob (*used[(size_t) i], X + w * ((float) (i < 4 ? i : i - 4) + 0.5f), Y + H * (i < 4 ? 0.26f : 0.77f), 19.0f, w); } return;
    }
    // V12: every effect's two pictures have the same size and the same place; many knobs stand in two rows beside them
    if (n > 5 || ! toggles.empty())
    {
        anim.setBounds (r.getX() + third + gap, r.getY(), third, r.getHeight()); wave.setBounds (r.getX() + 2 * (third + gap), r.getY(), third, r.getHeight()); const int per = (n + 1) / 2; const float w = (float) third / (float) per;
        for (int i = 0; i < n; ++i) { const int row = i / per, in = row == 0 ? per : n - per; placeKnob (*used[(size_t) i], X + w * ((float) (i % per) + 0.5f) + (row == 0 || in == per ? 0.0f : w * 0.5f * (float) (per - in)), Y + H * (row == 0 ? 0.26f : 0.77f), 19.0f, w); } return;
    }
    anim.setBounds (r.getX() + third + gap, r.getY(), third, r.getHeight()); wave.setBounds (r.getX() + 2 * (third + gap), r.getY(), third, r.getHeight());
    if (n <= 3) { const float at[3][3] { { 0.5f, 0, 0 }, { 0.28f, 0.72f, 0 }, { 0.14f, 0.476f, 0.79f } }; for (int i = 0; i < n; ++i) { const float c = at[n - 1][i], lo = i > 0 ? (c - at[n - 1][i - 1]) * 0.5f : c, hi = i < n - 1 ? (at[n - 1][i + 1] - c) * 0.5f : 1.0f - c; placeKnob (*used[(size_t) i], X + c * (float) third, Y + H * 0.5f, used[(size_t) i]->leading ? 30.0f : 25.0f, juce::jmin (156.0f, 2.0f * juce::jmin (lo, hi) * (float) third)); } return; }
    const int per = 3; for (int i = 0; i < n; ++i) { const int row = i / per, in = row == 0 ? per : n - per; const float w = (float) third / (float) per; placeKnob (*used[(size_t) i], X + w * ((float) (i % per) + 0.5f) + (row == 0 || in == per ? 0.0f : w * 0.5f * (float) (per - in)), Y + H * (row == 0 ? 0.27f : 0.77f), 21.0f, w); }
}
// opened from a band: its knobs on the left, its picture on the right
void EffectCard::resizedPopped()
{
    auto* e = effect(); if (e == nullptr) return;
    auto r = getLocalBounds().reduced (20, 0).withTrimmedBottom (14); auto top = r.removeFromTop (48); closeWord.setBounds (getWidth() - 34, 9, 34, 34);
    { const float nw = juce::GlyphArrangement::getStringWidth (heading (22.0f), e->type), sw = juce::GlyphArrangement::getStringWidth (body (12.5f), "on " + soundName); onButton.setBounds (juce::roundToInt (56.0f + nw + 12.0f + sw + 14.0f), 12, 40, 30); }   // V17 (1536): On beside the title, a cross to close, the modes over the picture
    if (modeLine.isVisible()) { const auto half = getLocalBounds().reduced (20, 0); modeLine.setBounds (half.withLeft (half.getCentreX() + 8).reduced (28, 0).withY (9).withHeight (34)); if (presetLine.isVisible()) { const auto two = modeLine.getBounds().withHeight (20).withY (5); modeLine.setBounds (two); presetLine.setBounds (two.translated (0, 20)); } }
    for (int i = 0; i < 2; ++i) if (rings[(size_t) i] != nullptr) rings[(size_t) i]->setBounds (getWidth() / 2 + 20 + i * 104, 9, 96, 34);
    r.removeFromTop (4); if (e->isEq()) { eqView.setBounds (r.withTrimmedBottom (26)); bandWords.nightFont = 12.5f; bandWords.setBounds (r.getX(), r.getBottom() - 24, (int) std::ceil (bandWords.idealNightWidth()) + 4, 24); return; }
    const bool wide = e->type != "Utility"; auto pic = wide ? r.removeFromRight (r.getWidth() / 2) : juce::Rectangle<int>(); if (wide) r.removeFromRight (16); if (space.isVisible()) space.setBounds (pic.removeFromBottom (30).withSizeKeepingCentre (260, 26)); anim.setBounds (pic); shaper.setBounds (pic.withSizeKeepingCentre (juce::jmin (pic.getWidth(), pic.getHeight() * 3 / 2), pic.getHeight())); colourView.setBounds (pic);
    if (e->type == "Waveshaper") { auto line = r.removeFromBottom (26); pageWords.setBounds (line.getX() + 4, line.getY() + 2, (int) std::ceil (pageWords.idealNightWidth()) + 4, 24); if (knobPage == 1) colourWord.setBounds (line.getRight() - 44, line.getY() + 2, 40, 24); if (knobPage == 2) { const int cw = (int) std::ceil (clipWords.idealNightWidth()) + 4; clipWords.setBounds (juce::Rectangle<int> (cw, 26).withCentre ({ r.getX() + r.getWidth() / 4, r.getCentreY() })); r.removeFromLeft (r.getWidth() / 2); } }
    if (e->type == "Delay") { dirtWords.aboveH = placeWords.aboveH = 0.0f; dirtWords.before = placeWords.before = nullptr; placeWords.shown = placeWords.options; pageWords.beforeW = 0.0f; dirtWords.nightFont = placeWords.nightFont = 14.0f; dirtWords.tight = placeWords.tight = 20.0f; auto line = r.removeFromBottom (22); line.setHeight (24); r.removeFromTop (-6); pageWords.setBounds (line.getX() + 4, line.getY() + 2, (int) std::ceil (pageWords.idealNightWidth()) + 4, 24); placeHeads (line.translated (0, 2)); int x = line.getRight() - 4; for (auto* w : { &placeWords, &dirtWords }) { const int ww = (int) std::ceil (w->idealNightWidth()) + 4; w->setBounds (x - ww, line.getY() + 2, ww, 24); x -= ww + 26; } }
    std::vector<ArcKnob*> used; for (auto* k : usedKnobs()) if (! k->beside) used.push_back (k); else { k->ring = 13.0f; }
    if (e->type == "Multiband") { bands.setBounds (pic.withTrimmedRight (104).withTrimmedBottom (-6)); for (size_t i = 0; i < knobs.size(); ++i) if (knobParam[i] >= 6) { const auto b = bands.band (knobParam[i] - 6); knobs[i]->setBounds (bands.getRight() + 6, bands.getY() + (int) b.getY() - 2, 98, (int) (b.getHeight() + bands.foot())); } }
    const int n = (int) used.size(), rows = n > 4 ? 2 : 1, per = juce::jmax (1, (n + rows - 1) / rows); const float w = (float) r.getWidth() / (float) (per + (flips.empty() ? 0 : 1));
    for (int i = 0; i < n; ++i) placeKnob (*used[(size_t) i], (float) r.getX() + w * ((float) (i % per) + 0.5f), (float) r.getY() + (float) r.getHeight() * (rows == 1 ? 0.5f : i < per ? 0.25f : 0.75f), rows == 1 ? 23.0f : 12.0f, w);
    for (size_t i = 0; i < flips.size(); ++i) flips[i].second->setBounds (r.getRight() - (int) w + (int) i * (int) (w * 0.5f), r.getCentreY() - 55, (int) (w * 0.5f), 110);   // (side by side: under each other their words met)
    for (size_t i = 0; i < toggles.size(); ++i) toggles[i].second->setBounds (getWidth() / 2 - 100, 14, 84, 26);
}
void EffectCard::resized()
{
    if (onPage && night()) { resizedNight(); return; }
    auto r = getLocalBounds().reduced (10, 6);
    auto top = r.removeFromTop (26);
    onButton.setBounds (top.removeFromRight (44));
    top.removeFromRight (6);
    if (modeBox.isVisible()) modeBox.setBounds (top.removeFromRight (110));
    r.removeFromTop (6);
    auto* e = effect();
    if (e == nullptr) return;
    if (e->isEq())
    {
        eqGraph.setBounds (r.removeFromTop (juce::jmax (124, r.getHeight() - (6 + 26 + 6 + 78))));
        r.removeFromTop (6);
        auto tabs = r.removeFromTop (26);
        const int w = tabs.getWidth() / 8;
        for (auto& t : bandTabs) t->setBounds (tabs.removeFromLeft (w).reduced (2, 0));
        r.removeFromTop (6);
        auto row = r.removeFromTop (78);
        auto left = row.removeFromLeft (row.getWidth() / 4 + 10);
        bandType.setBounds (left.removeFromTop (34).reduced (0, 4));
        bandOn.setBounds (left.removeFromTop (30).reduced (0, 3));
        const int kw = row.getWidth() / 3;
        for (auto& k : knobs) k->setBounds (row.removeFromLeft (kw).reduced (2, 0));
        return;
    }
    if (! toggles.empty()) { auto words = r.removeFromBottom (24); const int w = juce::jmin (100, words.getWidth() / (int) toggles.size()); words = words.withSizeKeepingCentre (w * (int) toggles.size(), 24); for (auto& t : toggles) t.second->setBounds (words.removeFromLeft (w)); }
    auto row = r.removeFromTop (78);
    if (e->isSplitter()) editBands.setBounds (row.removeFromRight (96).withSizeKeepingCentre (96, 28));
    const int n = juce::jmax (1, (int) knobs.size());
    if (n > 4)   // two rows
    {
        const int per = (n + 1) / 2, w = juce::jmin (100, row.getWidth() / per);
        auto second = r.withTrimmedTop (6).withHeight (78);
        for (int i = 0; i < n; ++i)
        {
            const auto line_ = (i < per ? row : second).withSizeKeepingCentre (w * per, 78);
            knobs[(size_t) i]->setBounds (juce::Rectangle<int> (line_.getX() + (i % per) * w, line_.getY(), w, 78).reduced (2, 0));
        }
        return;
    }
    const int kw = juce::jmin (100, row.getWidth() / n);
    auto knobsArea = row.withSizeKeepingCentre (kw * n, row.getHeight());
    for (auto& k : knobs) k->setBounds (knobsArea.removeFromLeft (kw).reduced (2, 0));
}

// ---- ChainArea -------------------------------------------------------------------------------------------------------------------
ChainArea::ChainArea (Context& c, std::function<Chain*()> ch, juce::Colour col, const juce::String& l)
    : chainView (c, std::move (ch), col), card (c, col), label (l)
{
    viewport.setViewedComponent (&content, false);
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollBarThickness (6);
    content.addAndMakeVisible (chainView);
    content.addAndMakeVisible (card);
    addAndMakeVisible (viewport);
    chainView.onSelectionChanged = [this] { card.show (chainView.chain(), chainView.selected); layoutContent(); };
    chainView.onLayoutChanged = [this] { layoutContent(); };
    card.onLayoutChanged = [this] { layoutContent(); };
}
void ChainArea::rebuild() { chainView.rebuild(); }
void ChainArea::selectEffect (int i) { chainView.selected = i; chainView.rebuild(); }
void ChainArea::paint (juce::Graphics& g)
{
    g.setColour (dim());
    g.setFont (mono (11.0f));
    g.drawText (label, getLocalBounds().removeFromTop (16), juce::Justification::centredLeft);
}
void ChainArea::resized()
{
    viewport.setBounds (getLocalBounds().withTrimmedTop (20));
    layoutContent();
}
void ChainArea::layoutContent()
{
    const int w = viewport.getWidth() - (viewport.getHeight() > 0 ? 8 : 0);
    const int ch = chainView.getIdealHeight(), cardH = card.getIdealHeight();
    chainView.setBounds (0, 0, w, ch);
    card.setBounds (0, ch + 4, w, cardH);
    content.setSize (w, ch + 4 + cardH + 4);
}

// ---- SoundPanel -------------------------------------------------------------------------------------------------------------------
// V13: a waveform comes up out of the floor of light (at: how far down that is)
static void riseFrom (WaveView& w, float u, float at) { w.setTransform (u >= 0.999f ? juce::AffineTransform() : juce::AffineTransform::scale (1.0f, juce::jmax (0.02f, u), 0.0f, (float) w.getY() + (float) w.getHeight() * (at + (0.5f - at) * u))); w.setAlpha (juce::jmin (1.0f, u * 1.6f)); }
SoundPanel::SoundPanel (Context& c, int r, bool bl)
    : ctx (c), role (r), blend (bl), light (true, r == 0 ? 0.15 : 0.45, r == 0 ? 0.0 : -1.3),
      k1 (r == 0 && ! bl ? "KEEP" : "START", [] (double v) { return msText (v); }),
      k2 (r == 0 && ! bl ? "FADE" : "LENGTH", r == 0 && ! bl ? std::function<juce::String (double)> ([] (double v) { return v < 0.05 ? juce::String ("off") : msText (v); })
                                             : std::function<juce::String (double)> ([this] (double v) { return v >= lengthAll - 0.006 ? juce::String ("all") : juce::String (v, 2) + " s"; })),
      k3 ("SEMITONES", [] (double v) { return semisText (v); }),
      startKnob ("START", [] (double v) { return msText (v); }),
      volume ("VOLUME", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }),
      attack (bl ? "DRY" : "ATTACK", bl ? std::function<juce::String (double)> ([] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; })
                                       : std::function<juce::String (double)> ([] (double v) { return juce::String (v, v < 10 ? 1 : 0) + " ms"; })),
      release ("RELEASE", [] (double v) { return msText (v); }),
      sensitivity ("SENSITIVITY", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }),
      envA ("ATTACK", [] (double v) { return msText (v); }), envD ("DECAY", [] (double v) { return msText (v); }),
      envS ("SUSTAIN", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }), envR ("RELEASE", [] (double v) { return msText (v); }),
      volF ("VOLUME", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }),
      fadA ("ATTACK", [] (double v) { return msText (v); }), fadD ("DECAY", [] (double v) { return msText (v); }),
      fadS ("SUSTAIN", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }), fadR ("RELEASE", [] (double v) { return msText (v); }),
      width ("WIDTH", [] (double v) { return v < 0.005 ? juce::String ("mono") : juce::String (juce::roundToInt (v * 100.0)) + " %"; })
{
    volF.setRange (-24.0, 12.0, 0.1); volF.defaultValue = 0.0; volF.showText = false; volF.capScale = 0.88f; volF.under = true; volF.valueSize = 16.0f;   // (V20: its number under it, larger)
    volF.setTooltip ("Volume. Double-click: 0 dB");
    volF.onValueChange = [this] { const float v = (float) volF.getValue(); const int idx = soundIndex(); ctx.edit ([v, idx] (Settings& s) { (idx == 0 ? s.volDbA : s.volDbB) = v; }); wave.setGain (juce::Decibels::decibelsToGain (v)); repaint (header); };
    addChildComponent (volF);
    auto fader = [this] (Fader& f, double lo, double hi, double mid, double def, std::function<void (Adsr&, float)> set)
    {
        f.setRange (lo, hi, 0.01);
        if (mid > 0) f.setSkewFactorFromMidPoint (mid);
        f.defaultValue = def; f.capScale = 0.72f; f.textSize = 10.5f;
        f.onValueChange = [this, &f, set] { const float v = (float) f.getValue(); ctx.edit ([this, set, v] (Settings& s) { set (envFor (s), v); }); updateMarkers(); shapeWave(); };
        addChildComponent (f);
    };
    fader (fadA, 0.0, 2000.0, 60.0, 0.0, [] (Adsr& e, float v) { e.a = v; });
    fader (fadD, 0.0, 4000.0, 400.0, 0.0, [] (Adsr& e, float v) { e.d = v; });
    fader (fadS, 0.0, 1.0, 0.0, 1.0, [] (Adsr& e, float v) { e.s = v; });
    fader (fadR, 0.0, 6000.0, 400.0, 0.0, [] (Adsr& e, float v) { e.r = v; if (v <= 0.01f) e.len = 0.0f; });
    fadR.setTooltip ("How long the sound takes to fade out. Drag the R point on the waveform to end the sound earlier");
    width.setRange (0.0, 2.0, 0.01); width.defaultValue = 1.0; width.compact = true;
    width.setTooltip ("Stereo width of this sound: all the way down is mono, 100 % is as loaded, 200 % is twice as wide");
    width.onValueChange = [this] { const float v = (float) width.getValue(); const int idx = soundIndex(); ctx.edit ([v, idx] (Settings& s) { if (s.widthLinked) s.widthA = s.widthB = v; else (idx == 0 ? s.widthA : s.widthB) = v; }); };
    addChildComponent (width);
    wave.onMarkerReset = [this] (int m)
    {
        if (m < 0 || m >= (int) wave.markers.size()) return;
        const auto l = wave.markers[(size_t) m].label;
        if (blend) { ctx.edit ([this, l] (Settings& s) { if (l.startsWith ("START")) (isA() ? s.blStartMsA : s.blStartMsB) = 0.0f; else if (l.startsWith ("END")) (isA() ? s.blLenA : s.blLenB) = 0.0f; }); return; }
        ctx.edit ([this, l] (Settings& s) { if (l.startsWith ("hit ends")) detect (s).releaseMs = -1.0f; else if (l.startsWith ("START")) s.hitStartMs = -1.0f; else if (l.startsWith ("KEEP")) s.keepMs = -1.0f; else if (l.startsWith ("BODY")) s.bodyStartMs = -1.0f; });
    };
    addAndMakeVisible (wave);
    addChildComponent (light); light.onRise = [this] (float u) { riseFrom (wave, u, 0.80f); };
    addChildComponent (nameLabel);
    wave.showRuler = true;
    wave.onMarkerMoved = [this] (int m, double pos)
    {
        const auto& snd = ctx.proc.getSound (soundIndex());
        const auto& info = ctx.rendered != nullptr ? ctx.rendered->info : RenderInfo();
        const auto& s = ctx.proc.getSettings();
        const auto hit = hitFor (snd, soundIndex() == 0 ? s.detA : s.detB);
        const auto& mk = wave.markers[(size_t) m];
        if (blend)
        {
            const double whole = juce::jmax (0.0, (snd.audio.getNumSamples() - snd.analysis.onset) / snd.sampleRate * 1000.0); const float ms = (float) juce::jlimit (0.0, whole, (pos - snd.analysis.onset) / snd.sampleRate * 1000.0);
            if (mk.label.startsWith ("START")) ctx.edit ([this, ms, whole] (Settings& st) { (isA() ? st.blStartMsA : st.blStartMsB) = juce::jmin (ms, (float) juce::jmax (0.0, whole - 20.0)); });
            else if (mk.label.startsWith ("END"))
            {
                const float startMs = isA() ? s.blStartMsA : s.blStartMsB;
                const double speed = std::pow (2.0, (isA() ? info.shiftA : info.shiftB) / 12.0); const float lenS = (float) juce::jmax (0.02, (ms - startMs) / 1000.0 / speed);
                const bool all = ms >= whole - 1.0; ctx.edit ([this, lenS, all] (Settings& st) { (isA() ? st.blLenA : st.blLenB) = all ? 0.0f : lenS; });
            }
            return;
        }
        if (usesHitStart() && mk.label.startsWith ("START"))
        {
            const float ms = (float) juce::jlimit (0.0, 500.0, pos / snd.sampleRate * 1000.0);
            ctx.edit ([ms] (Settings& st) { st.hitStartMs = ms; });
            if (! wave.shades.empty()) wave.shades[0].from = pos;   // the kept part starts at the line
            wave.repaint();
            return;
        }
        if (mk.label.startsWith ("hit ends"))
        {
            const float ms = (float) juce::jlimit (0.5, 250.0, (pos - hit.onset) / snd.sampleRate * 1000.0);
            ctx.edit ([this, ms] (Settings& st) { detect (st).releaseMs = ms; });
        }
        else if (role == 0)
        {
            const double speed = std::pow (2.0, info.hitShift / 12.0);
            const float ms = (float) juce::jlimit (1.0, 500.0, (pos - hit.onset) / snd.sampleRate / speed * 1000.0);
            ctx.edit ([ms] (Settings& st) { st.keepMs = ms; });
            // while the line is dragged, the kept part, its fade-out and the dimmed rest move with it
            const double sr = snd.sampleRate, half = s.xfadeMs / 2000.0 * sr * speed, fade = s.fadeMs / 1000.0 * sr * speed;
            if (! wave.shades.empty()) wave.shades[0].to = pos;
            if (! wave.fades.empty()) { wave.fades[0].from = pos + half - fade; wave.fades[0].to = pos + half; }
            wave.dimFrom = pos + half;
            wave.repaint();
        }
        else
        {
            const float ms = (float) juce::jmax (0.0, (pos - hit.onset) / snd.sampleRate * 1000.0);
            ctx.edit ([ms] (Settings& st) { st.bodyStartMs = ms; });
            // the unused start and the crossfade-in move with the line
            if (! wave.shades.empty()) wave.shades[0].to = pos;
            if (! wave.fades.empty()) { const double x = wave.fades[0].to - wave.fades[0].from; wave.fades[0].from = pos; wave.fades[0].to = pos + x; }
            wave.repaint();
        }
    };
    // Edison-style editing on this sound
    wave.onApplyEdit = [this] (const ss::Edit& e) { ctx.proc.applyWaveEdit (soundIndex(), e); };
    wave.onDelete = [this] { ctx.proc.clearSound (soundIndex()); if (ctx.refresh) ctx.refresh(); };   // V20 (31 Dec, 02:10)
    wave.onCopy = [this] (double a, double b) { ctx.proc.copyToClipboard (soundIndex(), a, b); };
    wave.canPaste = [this] { return ctx.proc.hasClipboard(); };
    wave.makePaste = [this] (double a, double b) { return ctx.proc.makePaste (a, b); };
    wave.onViewChanged = [this] { repaint (header); };

    for (auto* b : { &loadButton, &zoomOut, &zoomIn, &autoTag }) { b->textSize = 11.5f; addAndMakeVisible (*b); }
    zoomOut.icon = FlatButton::minus; zoomOut.bare = true; zoomOut.setTooltip ("Zoom out");
    zoomIn.icon = FlatButton::plus;   zoomIn.bare = true;  zoomIn.setTooltip ("Zoom in");
    loadButton.icon = FlatButton::load; loadButton.bare = true; loadButton.setTooltip ("Replace this sound (or drop a file on the card)");
    setHint (zoomOut, "Zoom out"); setHint (zoomIn, "Zoom in"); setHint (loadButton, "Another sound"); setHint (polarity, "Flip upside down");
    polarity.onClick = [this] { const int idx = soundIndex(); ctx.edit ([idx] (Settings& s) { (idx == 0 ? s.invA : s.invB) = ! (idx == 0 ? s.invA : s.invB); }); };
    addAndMakeVisible (polarity);
    loadButton.onClick = [this] { browse(); };
    zoomIn.onClick = [this] { wave.zoomIn(); };
    zoomOut.onClick = [this] { wave.zoomOut(); };
    zoomIn.setTooltip ("Zoom in (or scroll / pinch on the waveform)");
    autoTag.onClick = [this]
    {
        if (blend) { ctx.edit ([this] (Settings& s) { (isA() ? s.blStartMsA : s.blStartMsB) = 0.0f; (isA() ? s.blLenA : s.blLenB) = 0.0f; }); return; }
        ctx.edit ([this] (Settings& s) { if (role == 0) { s.keepMs = -1.0f; s.hitStartMs = -1.0f; } else s.bodyStartMs = -1.0f; detect (s) = Detect(); });
    };
    autoTag.setTooltip ("Back to the automatic cut and hit detection");
    for (auto* k : { &k1, &k2, &k3, &volume, &attack, &release, &sensitivity }) addAndMakeVisible (*k);
    if (usesHitStart()) addAndMakeVisible (startKnob);
    if (role == 0)
    {
        k1.setRange (1.0, 500.0, 0.1);          // the same range as dragging the KEEP marker
        k1.setSkewFactorFromMidPoint (50.0);
        k1.onValueChange = [this] { const float v = (float) k1.getValue(); ctx.edit ([v] (Settings& s) { s.keepMs = v; }); };
        k1.onReset = [this] { ctx.edit ([] (Settings& s) { s.keepMs = -1.0f; }); };
        // where the kick starts in its file: auto (detected) until it is dragged or turned
        startKnob.setRange (0.0, 500.0, 0.1);
        startKnob.setSkewFactorFromMidPoint (40.0);
        startKnob.onValueChange = [this] { const float v = (float) startKnob.getValue(); ctx.edit ([v] (Settings& s) { s.hitStartMs = v; }); };
        startKnob.onReset = [this] { ctx.edit ([] (Settings& s) { s.hitStartMs = -1.0f; }); };
        startKnob.setTooltip ("Where the hit starts in its file. Drag the start line or turn this; double-click: back to auto");
        k2.setRange (0.0, 250.0, 0.1);
        k2.setSkewFactorFromMidPoint (30.0);
        k2.defaultValue = 6.0;
        k2.note = "0-250 ms";
        k2.onValueChange = [this] { const float v = (float) k2.getValue(); ctx.edit ([v] (Settings& s) { s.fadeMs = v; }); };
    }
    else
    {
        k1.setRange (0.0, 250.0, 0.1);
        k1.setSkewFactorFromMidPoint (40.0);
        k1.onValueChange = [this] { const float v = (float) k1.getValue(); ctx.edit ([v] (Settings& s) { s.bodyStartMs = v; }); };
        k1.onReset = [this] { ctx.edit ([] (Settings& s) { s.bodyStartMs = -1.0f; }); };
        k2.setRange (0.1, 4.0, 0.01);
        k2.defaultValue = 4.0;
        k2.onValueChange = [this] { const float v = (float) k2.getValue(); const bool all = v >= lengthAll - 0.006; ctx.edit ([v, all] (Settings& s) { s.bodyLengthS = all ? 0.0f : v; }); };
    }
    k3.setRange (-24.0, 24.0, 0.1);
    k3.onValueChange = [this]
    {
        const float v = (float) k3.getValue();
        const int idx = soundIndex();
        ctx.edit ([v, idx] (Settings& s)
        {
            if (s.keyAuto) s.keyAuto = false;   // moving a sound's own pitch switches the key to Manual
            (idx == 0 ? s.semisA : s.semisB) = v;
        });
    };
    k3.onReset = [this] { const int idx = soundIndex(); ctx.edit ([idx] (Settings& s) { (idx == 0 ? s.semisA : s.semisB) = 0.0f; }); };
    volume.setRange (-24.0, 12.0, 0.1);
    volume.defaultValue = 0.0;
    volume.onValueChange = [this] { const float v = (float) volume.getValue(); const int idx = soundIndex(); ctx.edit ([v, idx] (Settings& s) { (idx == 0 ? s.volDbA : s.volDbB) = v; }); };
    attack.setRange (0.0, 20.0, 0.1);
    attack.setSkewFactorFromMidPoint (3.0);
    attack.defaultValue = 1.0;
    attack.setTooltip ("How fast a rise counts as the hit. Longer: a soft, slow 808 attack is read as one hit");
    attack.onValueChange = [this] { const float v = (float) attack.getValue(); ctx.edit ([this, v] (Settings& s) { detect (s).attackMs = v; }); };
    release.setRange (0.5, 250.0, 0.1);
    release.setSkewFactorFromMidPoint (25.0);
    release.setTooltip ("Where the hit ends (the body starts after it). Double-click: back to auto");
    release.onValueChange = [this] { const float v = (float) release.getValue(); ctx.edit ([this, v] (Settings& s) { detect (s).releaseMs = v; }); };
    release.onReset = [this] { ctx.edit ([this] (Settings& s) { detect (s).releaseMs = -1.0f; }); };
    sensitivity.setRange (0.0, 1.0, 0.01);
    sensitivity.defaultValue = 0.7;
    sensitivity.setTooltip ("How quiet a start still counts as the hit");
    sensitivity.onValueChange = [this] { const float v = (float) sensitivity.getValue(); ctx.edit ([this, v] (Settings& s) { detect (s).sensitivity = v; }); };
    if (blend)
    {
        // the BLEND tab: where each sound starts, how long, its tune, its level and how much of it is in the dry part
        k1.setRange (0.0, 1000.0, 0.1);
        k1.setSkewFactorFromMidPoint (80.0);
        k1.defaultValue = 0.0;
        k1.onReset = nullptr;
        k1.onValueChange = [this] { const float v = (float) k1.getValue(); ctx.edit ([this, v] (Settings& s) { (isA() ? s.blStartMsA : s.blStartMsB) = v; }); };
        k2.setRange (0.05, 4.0, 0.01);
        k2.defaultValue = 4.0;
        k2.note = {};
        k2.onValueChange = [this] { const float v = (float) k2.getValue(); const bool all = v >= lengthAll - 0.006; ctx.edit ([this, v, all] (Settings& s) { (isA() ? s.blLenA : s.blLenB) = all ? 0.0f : v; }); };
        attack.setRange (0.0, 1.0, 0.01);
        attack.setSkewFactor (1.0);
        attack.defaultValue = 0.5;
        attack.setTooltip ("How much of this sound is in the dry part of the blend");
        attack.onValueChange = [this] { const float v = (float) attack.getValue(); ctx.edit ([this, v] (Settings& s) { (isA() ? s.dryA : s.dryB) = v; }); };
        release.setVisible (false);
        sensitivity.setVisible (false);
        autoTag.setVisible (false);
        auto envKnob = [this] (ArcKnob& k, double lo, double hi, double mid, double def, std::function<void (Adsr&, float)> set)
        {
            k.setRange (lo, hi, 0.01);
            if (mid > 0) k.setSkewFactorFromMidPoint (mid);
            k.defaultValue = def;
            k.onValueChange = [this, &k, set] { const float v = (float) k.getValue(); ctx.edit ([this, set, v] (Settings& s) { set (envFor (s), v); }); };
            addAndMakeVisible (k);
        };
        envKnob (envA, 0.0, 2000.0, 40.0, 0.0, [] (Adsr& e, float v) { e.a = v; });
        envKnob (envD, 0.0, 4000.0, 300.0, 0.0, [] (Adsr& e, float v) { e.d = v; });
        envKnob (envS, 0.0, 1.0, 0.0, 1.0, [] (Adsr& e, float v) { e.s = v; });
        envKnob (envR, 0.0, 6000.0, 300.0, 20.0, [] (Adsr& e, float v) { e.r = v; });
        envA.setTooltip ("This sound's ADSR in the blend (drag the points on its waveform too)");
        wave.envCaption = {};
        wave.onEnvMoved = [this] (int i, double pos, float level)
        {
            const auto& snd = ctx.proc.getSound (soundIndex());
            const auto& s = ctx.proc.getSettings();
            const double start = envStart, speed = envSpeed;
            juce::ignoreUnused (s, snd);
            const float ms = (float) juce::jmax (0.0, (pos - start) / snd.sampleRate / speed * 1000.0);
            const auto e = envFor (s);
            const float lenMs = envLengthMs;
            ctx.edit ([this, i, ms, level, e, lenMs] (Settings& st)
            {
                auto& x = envFor (st);
                const float end = (float) e.endFor (lenMs), rel = (float) e.releaseFrom (lenMs);
                if (i == 1) x.a = juce::jlimit (0.0f, 2000.0f, ms);
                else if (i == 2) { x.d = juce::jlimit (0.0f, 4000.0f, ms - e.a); x.s = level; }
                else if (i == 3) { x.r = juce::jlimit (0.0f, 6000.0f, end - juce::jlimit (e.a + e.d, end, ms)); x.s = level; }
                else if (i == 4)   // V11: the end of the release: earlier ends the sound sooner, all the way right is the whole sound again
                {
                    const float to = juce::jlimit (juce::jmin (lenMs, e.a + e.d + 2.0f), lenMs, ms);
                    x.len = to >= lenMs * 0.996f ? 0.0f : to;
                    // S stays where it is while R moves; pushed into, it moves along, a short fade always left between them (no click)
                    const float fade = x.len > 0.0f ? juce::jmin (40.0f, to * 0.25f) : 0.0f, from = juce::jmin (rel, to - fade);
                    x.r = juce::jlimit (0.0f, 6000.0f, (x.len > 0.0f ? to : lenMs) - from);
                }
            });
            updateMarkers();
            shapeWave();
        };
    }
}
const ss::Analysis& SoundPanel::hitFor (const ss::Sound& snd, const ss::Detect& det)
{
    const juce::String key = juce::String (soundIndex()) + "|" + juce::String (ctx.proc.getSoundVersion (soundIndex())) + "|" + juce::String (det.attackMs, 3)
                           + "|" + juce::String (det.releaseMs, 3) + "|" + juce::String (det.sensitivity, 3) + "|" + juce::String (snd.audio.getNumSamples())
                           + "|" + juce::String (usesHitStart() ? ctx.proc.getSettings().hitStartMs : -1.0f, 3) + (ctx.proc.getSettings().snapZero ? "z" : "");
    if (key != hitKey)
    {
        hitKey = key;
        hitCache = ss::detectHit (snd.audio, snd.sampleRate, det, snd.analysis);
        if (usesHitStart()) ss::applyHitStart (snd.audio, snd.sampleRate, ctx.proc.getSettings().hitStartMs, ctx.proc.getSettings().snapZero, hitCache);
        autoRelCache = snd.loaded() ? ss::autoReleaseMs (snd.audio, snd.sampleRate, det) : 0.0f;
    }
    return hitCache;
}
ss::Detect& SoundPanel::detect (Settings& s) const { return soundIndex() == 0 ? s.detA : s.detB; }
int SoundPanel::soundIndex() const
{
    return ctx.proc.getSettings().turned() ? 1 - role : role;   // (swapped: the same way round on every page)
}
ss::Adsr& SoundPanel::envFor (Settings& s) const
{
    const int idx = soundIndex();
    if (instrument && s.mode == 0) return idx == 0 ? s.stEnvA : s.stEnvB;
    return isA() ? s.adsrA : s.adsrB;
}
const ss::Adsr& SoundPanel::envFor (const Settings& s) const { return envFor (const_cast<Settings&> (s)); }
// START and LENGTH go as far as the sound does (they stopped at 1 second and 4 seconds, whatever was loaded)
void SoundPanel::fitRanges()
{
    if (role == 0 && ! blend) return;                 // Stitch's first sound: KEEP and FADE
    if (k1.isMouseButtonDown() || k2.isMouseButtonDown() || k1.heldForTests || k2.heldForTests) return;
    const auto& snd = ctx.proc.getSound (soundIndex()); const auto& s = ctx.proc.getSettings(); const auto& info = ctx.rendered != nullptr ? ctx.rendered->info : RenderInfo();
    const double sr = juce::jmax (1.0, snd.sampleRate), whole = snd.loaded() ? juce::jmax (0.05, (snd.audio.getNumSamples() - snd.analysis.onset) / sr) : 4.0;
    const double startMax = std::floor (juce::jmax (30.0, whole * 1000.0 - 20.0) * 10.0) / 10.0;
    if (! juce::approximatelyEqual (k1.getMaximum(), startMax)) { k1.setRange (0.0, startMax, 0.1); k1.setSkewFactorFromMidPoint (juce::jlimit (startMax * 0.08, startMax * 0.3, 60.0 + startMax * 0.1)); }     // short times stay easy to set
    const double from = blend ? (isA() ? s.blStartMsA : s.blStartMsB) : info.bodyStartMs, shift = blend ? (isA() ? info.shiftA : info.shiftB) : info.bodyShift;
    const double all = std::ceil (juce::jmax (0.12, (whole - from * 0.001) / std::pow (2.0, shift / 12.0)) * 100.0) / 100.0;
    if (! juce::approximatelyEqual (lengthAll, all)) { lengthAll = all; k2.setRange (blend ? 0.05 : 0.1, all, 0.01); k2.defaultValue = all; }
}
void SoundPanel::refresh()
{
    const int idx = soundIndex();
    const auto& snd = ctx.proc.getSound (idx);
    const auto col = soundColours()[idx];
    const auto& s = ctx.proc.getSettings();
    const auto& det = idx == 0 ? s.detA : s.detB;
    const auto& info = ctx.rendered != nullptr ? ctx.rendered->info : RenderInfo();
    // a new sound (not an edit of the same one): start zoomed in on the cut
    const auto id = snd.name + "|" + snd.path + "|" + juce::String (idx);
    const bool newSound = lastSoundId != id;
    lastSoundId = id;
    wave.setAudio (snd.loaded() ? &snd.audio : nullptr, snd.sampleRate);
    wave.colour = col;
    wave.colourDim = col.interpolatedWith (field(), 0.55f);
    wave.snapToZero = s.snapZero;
    if (newSound && snd.loaded())
    {
        const double on = snd.analysis.onset;
        if (blend) wave.showAll();   // BLEND uses the whole sound: show all of it (and its ADSR)
        else wave.setView (on - 0.002 * snd.sampleRate, on + 0.12 * snd.sampleRate);
    }
    if (! wave.isInteracting()) updateMarkers();   // while a line is dragged it stays under the mouse
    for (auto* k : { &k1, &k2, &k3, &startKnob, &volume, &attack, &release, &sensitivity, &width }) k->colour = col;
    for (auto* f : { &volF, &fadA, &fadD, &fadS, &fadR }) f->colour = col;
    fitRanges();
    auto setFader = [] (Fader& f, double v) { f.place (v); f.repaint(); };
    setFader (volF, idx == 0 ? s.volDbA : s.volDbB); wave.setGain (juce::Decibels::decibelsToGain (idx == 0 ? s.volDbA : s.volDbB), ! isShowing());   // V20
    setKnob (width, idx == 0 ? s.widthA : s.widthB);
    if (instrument) { const auto& e = envFor (s); setFader (fadA, e.a); setFader (fadD, e.d); setFader (fadS, e.s); setFader (fadR, e.r); }
    if (blend)
    {
        setKnob (k1, isA() ? s.blStartMsA : s.blStartMsB);
        const float len = isA() ? s.blLenA : s.blLenB;
        setKnob (k2, len <= 0.01f ? lengthAll : juce::jmin (lengthAll, (double) len));
        setKnob (k3, s.keyAuto ? (isA() ? info.shiftA : info.shiftB) : (idx == 0 ? s.semisA : s.semisB));
        k1.note = {};
    }
    else if (role == 0)
    {
        setKnob (startKnob, hitFor (snd, det).onset * 1000.0 / juce::jmax (1.0, snd.sampleRate));   // where it really starts (on its zero crossing)
        startKnob.note = s.hitStartMs >= 0 ? juce::String ("set by hand") : juce::String ("auto");
        setKnob (k1, info.keepMs);   // where the hit is really cut (on its zero crossing): the same point the KEEP marker shows
        setKnob (k2, s.fadeMs);
        setKnob (k3, s.keyAuto ? info.hitShift : (idx == 0 ? s.semisA : s.semisB));
    }
    else
    {
        setKnob (k1, info.bodyStartMs);   // where the body really starts: the same point its marker shows
        setKnob (k2, s.bodyLengthS <= 0.01f ? lengthAll : juce::jmin (lengthAll, (double) s.bodyLengthS));
        setKnob (k3, s.keyAuto ? info.bodyShift : (idx == 0 ? s.semisA : s.semisB));
        k1.note = s.bodyStartMs >= 0 ? juce::String ("set by hand") : juce::String ("auto");
    }
    if (role == 0 && ! blend) k1.note = s.keepMs > 0 ? juce::String ("set by hand") : juce::String ("auto");
    k3.note = s.keyAuto ? juce::String ("auto key") : juce::String ("as loaded");
    setKnob (volume, idx == 0 ? s.volDbA : s.volDbB);
    setKnob (attack, blend ? (isA() ? s.dryA : s.dryB) : det.attackMs);
    setKnob (sensitivity, det.sensitivity);
    hitFor (snd, det);
    const float autoRel = autoRelCache;
    setKnob (release, det.releaseMs > 0 ? det.releaseMs : autoRel);
    const auto amber = soundColours().c;
    release.note = det.releaseMs > 0 ? "auto " + msText (autoRel) : juce::String ("auto");
    release.noteColour = det.releaseMs > 0 ? amber : juce::Colour();
    release.colour = det.releaseMs > 0 ? amber : col;
    attack.note = blend ? juce::String ("in the mix") : (std::abs (det.attackMs - 1.0f) > 0.01f ? juce::String ("edited") : juce::String ("auto"));
    attack.colour = ! blend && std::abs (det.attackMs - 1.0f) > 0.01f ? amber : col;
    sensitivity.colour = std::abs (det.sensitivity - 0.7f) > 0.005f ? amber : col;
    polarity.flipped = idx == 0 ? s.invA : s.invB;
    polarity.litColour = night() ? col : amber;   // (night: flipped, it lights in its sound's colour)
    polarity.repaint();
    const bool detEdited = ! blend && ! det.isDefault();
    const bool cutAuto = blend ? ((isA() ? s.blStartMsA : s.blStartMsB) <= 0.0f && (isA() ? s.blLenA : s.blLenB) <= 0.01f)
                               : (role == 0 ? s.keepMs < 0 && s.hitStartMs < 0 : s.bodyStartMs < 0);
    autoTag.tinted = true;
    autoTag.litColour = detEdited || ! cutAuto ? amber : col;
    // AUTO until something is moved by hand, then SET BY HAND (click it to go back to auto)
    autoTag.setButtonText (detEdited ? "DETECT  EDITED" : (cutAuto ? "AUTO" : "SET BY HAND"));
    loadButton.setButtonText (snd.loaded() ? "Replace..." : "Load...");
    {
        const auto& nm = snd.name;
        const bool ext = nm.endsWithIgnoreCase (".wav") || nm.endsWithIgnoreCase (".aif") || nm.endsWithIgnoreCase (".aiff") || nm.endsWithIgnoreCase (".flac") || nm.endsWithIgnoreCase (".mp3");
        nameLabel.setText (ext ? nm.upToLastOccurrenceOf (".", false, false) : nm);
    }
    for (auto* c : std::initializer_list<juce::Component*> { &wave, &k1, &k2, &k3, &volume, &attack, &release, &sensitivity, &zoomIn, &zoomOut, &autoTag, &polarity })
        c->setVisible (snd.loaded());
    startKnob.setVisible (usesHitStart() && snd.loaded());
    if (ctx.simpleView())   // the Simple view: the sound's header, its waveform and its volume
        for (auto* c : std::initializer_list<juce::Component*> { &k1, &k2, &k3, &startKnob, &release, &sensitivity })
            c->setVisible (false);

    if (blend) for (auto* c : std::initializer_list<juce::Component*> { &release, &sensitivity }) c->setVisible (false);
    if (blend && ! ctx.simpleView()) autoTag.setVisible (false);
    if (ctx.simpleView()) attack.setVisible (false);   // Simple: Volume is the only knob (DRY is in Advanced)
    for (auto* k : { &envA, &envD, &envS, &envR }) { k->setVisible ((blend && snd.loaded() && ! ctx.simpleView()) || (instrument && snd.loaded())); k->colour = col; }
    if (instrument)
    {
        for (auto* c : std::initializer_list<juce::Component*> { &k1, &k2, &k3, &startKnob, &attack, &release, &sensitivity }) c->setVisible (false);
        const auto& e = envFor (s);
        setKnob (envA, e.a); setKnob (envD, e.d); setKnob (envS, e.s); setKnob (envR, e.r);
        if (s.mode == 0) autoTag.setVisible (false);   // (Stitch: the blend's cut doesn't apply here)
    }
    if (blend)
    {
        const auto& e = envFor (s);
        setKnob (envA, e.a); setKnob (envD, e.d); setKnob (envS, e.s); setKnob (envR, e.r);
    }
    shapeWave();
    resized();
    repaint();
}
// the Instrument tab: the waveform is drawn with the envelope on it (the untouched sound faint behind)
void SoundPanel::shapeWave()
{
    const auto& snd = ctx.proc.getSound (soundIndex());
    wave.ghost = nullptr;
    if (! instrument || ! night() || ! snd.loaded()) return;
    const auto e = envFor (ctx.proc.getSettings());
    if (e.flat()) { wave.setAudio (&snd.audio, snd.sampleRate); return; }
    shaped.makeCopyOf (snd.audio, true);
    const double msPer = 1000.0 / (snd.sampleRate * envSpeed);
    const int n = shaped.getNumSamples(), from = juce::jmax (0, (int) envStart);
    float g0 = from < n ? e.at (0.0, envLengthMs) : 0.0f;
    for (int i = from; i < n; i += 16)   // (the gain every 16 samples, straight between: the same picture, 16 times the speed)
    {
        const int m = juce::jmin (16, n - i);
        const double t1 = (i + m - envStart) * msPer;
        const float g1 = t1 >= e.endFor (envLengthMs) ? 0.0f : e.at (t1, envLengthMs);
        for (int ch = 0; ch < shaped.getNumChannels(); ++ch) shaped.applyGainRamp (ch, i, m, g0, g1);
        g0 = g1;
    }
    wave.instantSwap = true;
    wave.ghost = &snd.audio;
    wave.setAudio (&shaped, snd.sampleRate);
}
void SoundPanel::updateMarkers()
{
    const auto& snd = ctx.proc.getSound (soundIndex());
    wave.markers.clear(); wave.shades.clear(); wave.fades.clear();
    wave.dimFrom = -1;
    if (! snd.loaded()) return;
    const int idx = soundIndex();
    const auto col = soundColours()[idx];
    const auto amber = soundColours().c;
    const auto& info = ctx.rendered != nullptr ? ctx.rendered->info : RenderInfo();
    const auto& s = ctx.proc.getSettings();
    const auto& det = idx == 0 ? s.detA : s.detB;
    if (instrument && s.mode == 0)
    {
        // INSTRUMENT, Stitch: the sound's envelope from its onset to its end (in its own time, as the render shapes it)
        const double sr = snd.sampleRate, start = snd.analysis.onset, end = (double) snd.audio.getNumSamples();
        const bool isHit = (idx == 0) != s.swapped;
        const double speed = std::pow (2.0, (isHit ? info.hitShift : info.bodyShift) / 12.0);
        const auto& e = envFor (s);
        envStart = start; envSpeed = speed;
        envLengthMs = (float) ((end - start) / sr / speed * 1000.0);
        auto at = [&] (double ms) { return start + ms / 1000.0 * sr * speed; };
        const double relStart = e.releaseFrom (envLengthMs);
        wave.envColour = col;
        wave.envCaption = night() ? "" : idx == 0 ? "Sound A envelope" : "Sound B envelope";
        wave.envDotted = false;
        if (! wave.isInteracting() || night())
            wave.envelope = { { start, 0.0f, false, {}, {} }, { at (e.a), 1.0f, true, "A", {} }, { at (e.a + e.d), e.s, true, "D", {} }, { at (relStart), e.s, true, "S", {} }, { at (e.endFor (envLengthMs)), 0.0f, true, "R", e.r > 0.5f ? "Release " + msText (e.endFor (envLengthMs) - relStart) : juce::String() } };
        wave.envCurved = true;
        if (e.len > 0.0f) wave.shades.push_back ({ at (e.endFor (envLengthMs)), end, juce::Colours::black.withAlpha (0.55f) });
        return;
    }
    if (blend)
    {
        const double on = snd.analysis.onset, sr = snd.sampleRate;
        const double start = on + (isA() ? s.blStartMsA : s.blStartMsB) / 1000.0 * sr;
        const float len = isA() ? s.blLenA : s.blLenB;
        if (start - on > sr * 0.002) wave.markers.push_back ({ on, text(), "start", false, 0 });
        wave.markers.push_back ({ start, col, "START " + msText ((start - on) / sr * 1000.0), true, 1 });
        wave.shades.push_back ({ 0, start, field().withAlpha (0.5f) });
        const double speed = std::pow (2.0, (isA() ? info.shiftA : info.shiftB) / 12.0);
        double end = (double) snd.audio.getNumSamples();
        if (len > 0.01f)
        {
            end = juce::jmin (end, start + len * sr * speed);
            wave.markers.push_back ({ end, col, "END " + juce::String (len, 2) + " s", true, 2 });
            wave.shades.push_back ({ end, (double) snd.audio.getNumSamples(), field().withAlpha (0.5f) });
        }
        // this sound's ADSR, drawn on its own waveform (in its own time)
        const auto& e = envFor (s);
        envStart = start; envSpeed = speed;
        if (instrument) { wave.envCaption = night() ? "" : idx == 0 ? "Sound A envelope" : "Sound B envelope"; wave.envDotted = false; }
        envLengthMs = (float) ((end - start) / sr / speed * 1000.0);
        auto at = [&] (double ms) { return start + ms / 1000.0 * sr * speed; };
        const double relStart = e.releaseFrom (envLengthMs);
        wave.envColour = col;
        if (! instrument) { wave.envelope.clear(); return; }   // V11: the Blend page shows no ADSR lines; the envelopes live on the Instrument page
        if (! wave.isInteracting() || night())
            wave.envelope = { { start, 0.0f, false, {}, {} }, { at (e.a), 1.0f, true, "A", {} }, { at (e.a + e.d), e.s, true, "D", {} }, { at (relStart), e.s, true, "S", {} }, { at (e.endFor (envLengthMs)), 0.0f, true, "R", e.r > 0.5f ? "Release " + msText (e.endFor (envLengthMs) - relStart) : juce::String() } };
        wave.envCurved = true;
        if (e.len > 0.0f) wave.shades.push_back ({ at (e.endFor (envLengthMs)), end, juce::Colours::black.withAlpha (0.55f) });
        return;
    }
    wave.envelope.clear();
    const auto hit = hitFor (snd, det);
    const double on = hit.onset, sr = snd.sampleRate;
    const double hitEndMs = (hit.transientEnd - on) / sr * 1000.0;
    wave.markers.push_back ({ on, text(), usesHitStart() ? "START " + msText (on / sr * 1000.0) : juce::String ("start"), usesHitStart(), 0 });
    wave.markers.push_back ({ (double) hit.transientEnd, amber, "hit ends " + msText (hitEndMs) + (det.releaseMs > 0 ? " (RELEASE)" : ""), true, 1 });
    if (det.releaseMs > 0 || ! det.isDefault())
        wave.markers.push_back ({ (double) snd.analysis.transientEnd, amber, "auto: " + msText ((snd.analysis.transientEnd - snd.analysis.onset) / sr * 1000.0), false, 3, true });
    if (role == 0)
    {
        const double speed = std::pow (2.0, info.hitShift / 12.0);
        const double cut = on + info.keepMs / 1000.0 * sr * speed;
        const double fade = s.fadeMs / 1000.0 * sr * speed, half = s.xfadeMs / 2000.0 * sr * speed;
        wave.shades.push_back ({ on, cut, col.withAlpha (0.13f) });
        if (fade > 0) wave.fades.push_back ({ cut + half - fade, cut + half, true, col });
        wave.dimFrom = cut + half;
        wave.markers.push_back ({ cut, col, "KEEP " + msText (info.keepMs), true, 2 });
    }
    else
    {
        const double start = on + info.bodyStartMs / 1000.0 * sr;
        wave.shades.push_back ({ on, start, amber.withAlpha (0.09f) });
        if (s.xfadeMs > 0.05f) wave.fades.push_back ({ start, start + s.xfadeMs / 1000.0 * sr, false, col });
        wave.markers.push_back ({ start, col, "BODY STARTS " + msText (info.bodyStartMs), true, 2 });
        // before the body starts, the sound is drawn dimmer (it is not used)
        wave.colourDim = col.interpolatedWith (field(), 0.55f);
        wave.dimFrom = -1;
        wave.shades.push_back ({ 0, on, field().withAlpha (0.4f) });
    }
}
void SoundPanel::paint (juce::Graphics& g)
{
    const int idx = soundIndex();
    const auto col = soundColours()[idx];
    const auto& snd = ctx.proc.getSound (idx);
    if (night()) { paintNight (g); return; }
    drawCard (g, getLocalBounds().toFloat(), col, draggingCard);
    backlight (g, *this);
    if (draggingCard)
    {
        // where it is being dragged: an arrow toward the other card
        g.setColour (lookColour (col).withAlpha (0.9f));
        g.setFont (body (13.0f, true));
        g.drawText (role == 0 ? juce::String::fromUTF8 ("drop on the other sound to swap \xe2\x86\x92") : juce::String::fromUTF8 ("\xe2\x86\x90 drop on the other sound to swap"),
                    header.translated (0, 46), juce::Justification::centred);
    }
    auto r = header;
    auto left = r.removeFromLeft (150);
    const juce::String roleText = lookText (blend ? (role == 0 ? "CARRIER" : "MODULATOR") : (role == 0 ? "THE HIT" : "THE BODY"));
    if (lookId() != 0)
    {
        // one line: the name, then its role, small and dim, beside it
        const juce::String title = idx == 0 ? "Sound A" : "Sound B";
        g.setColour (lookColour (col));
        g.setFont (heading (26.0f));
        const int tw = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), title);
        g.drawText (title, left, juce::Justification::centredLeft);
        g.setColour (dim());
        g.setFont (body (11.0f));
        if (! ctx.simpleView()) g.drawText (roleText.toLowerCase(), left.withTrimmedLeft (tw + 8).withTrimmedTop (3), juce::Justification::centredLeft);
    }
    else
    {
        g.setColour (dim());
        g.setFont (mono (11.0f));
        g.drawText (roleText, left.removeFromTop (14), juce::Justification::centredLeft);
        g.setColour (col);
        g.setFont (heading (29.0f));
        g.drawText (lookText (idx == 0 ? "SOUND A" : "SOUND B"), left, juce::Justification::centredLeft);
    }
    if (! snd.loaded())
    {
        auto z = dropZone.toFloat();
        g.setColour (col.withAlpha (dragOver ? 0.16f : 0.06f));
        g.fillRoundedRectangle (z, 10.0f);
        juce::Path p;
        p.addRoundedRectangle (z.reduced (1.0f), 10.0f);
        juce::Path d;
        const float dash[] { 6.0f, 4.0f };
        juce::PathStrokeType (2.0f).createDashedStroke (d, p, dash, 2);
        g.setColour (col);
        g.fillPath (d);
        auto t = z.withSizeKeepingCentre (z.getWidth(), 120.0f);
        g.setFont (heading (30.0f));
        g.drawText (idx == 0 ? "DROP SOUND A" : "DROP SOUND B", t.removeFromTop (40), juce::Justification::centred);
        g.setColour (dim());
        g.setFont (body (14.0f));
        g.drawText (blend ? (role == 0 ? "The carrier: multiplied by the other one." : "The modulator: ring-modding the other one.")
                          : (role == 0 ? "We keep the hit from the front of it." : "We keep the body and drop its own click."), t.removeFromTop (24), juce::Justification::centred);
        g.setFont (mono (11.0f));
        g.drawText ("or click to browse  .wav .aif .flac .mp3", t.removeFromTop (20), juce::Justification::centred);
        return;
    }
    // file name and note, between the tag and the buttons
    const juce::String note = keyNote();
    auto nameBox = juce::Rectangle<int> (autoTag.getRight() + 10, header.getY(), polarity.getX() - autoTag.getRight() - 16, header.getHeight());
    juce::Rectangle<int> simpleName;
    if (ctx.simpleView() && lookId() != 0)   // Simple: the key between the tag and the polarity; the name, larger, after the title
    {
        nameBox = juce::Rectangle<int> (autoTag.getRight() + 4, header.getY(), polarity.getX() - autoTag.getRight() - 10, header.getHeight());
        const int titleW = juce::GlyphArrangement::getStringWidthInt (heading (26.0f), idx == 0 ? "Sound A" : "Sound B") + 16;
        simpleName = juce::Rectangle<int> (header.getX() + titleW, header.getY(), volume.getX() - header.getX() - titleW - 8, header.getHeight());
    }
    const int noteW = keyWidth();
    keyRect = nameBox.removeFromRight (noteW);
    if (! nightKey.isEmpty()) keyRect = nightKey.withWidth (noteW);
    if (lookId() != 0 && note.isNotEmpty())   // the key on top, how far it is moved from the original under it
    {
        g.setColour (text().withAlpha (0.85f));
        g.setFont (mono (12.0f, true));
        g.drawText (note, keyRect.withHeight (keyRect.getHeight() / 2 + 2).withTrimmedTop (2), juce::Justification::centredRight);
        g.setColour (dim());
        g.setFont (mono (10.5f));
        g.drawText (semisText (currentSemis()), keyRect.withTrimmedTop (keyRect.getHeight() / 2), juce::Justification::centredRight);
    }
    else
    {
        g.setColour (dim());
        g.setFont (mono (12.0f));
        g.drawText (note, keyRect, juce::Justification::centredRight);
    }
    g.setColour (text());
    g.setFont (body (14.5f));
    if (nameLabel.isVisible()) {}   // night: the name is its own label (it slides)
    else if (! simpleName.isEmpty())
    {
        g.setFont (body (16.5f, true));
        const auto shown_ = snd.name.endsWithIgnoreCase (".wav") || snd.name.endsWithIgnoreCase (".aif") || snd.name.endsWithIgnoreCase (".aiff") || snd.name.endsWithIgnoreCase (".flac")
                              ? snd.name.upToLastOccurrenceOf (".", false, false) : snd.name;
        g.drawText (shown_, simpleName, juce::Justification::centredLeft, true);
    }
    else
        g.drawText (snd.name, nameBox, juce::Justification::centredLeft, true);
    // the waveform box
    auto wb = waveBox.toFloat();
    g.setColour (field());
    g.fillRoundedRectangle (wb, 6.0f);
    g.setColour (line());
    g.drawRoundedRectangle (wb.reduced (0.5f), 6.0f, 1.0f);
    g.setColour (dim());
    g.setFont (mono (10.5f));
    g.drawText (wave.zoomText(), waveBox.getRight() - 160, waveBox.getY() - 15, 156, 13, juce::Justification::centredRight);
    // knob groups
    auto kr = knobRow;
    g.setFont (mono (10.5f));
    const bool lk = lookId() != 0;
    for (const auto& gr : groups)
    {
        g.setColour (dim());
        // the looks: each group's name just above its own knobs (BLEND cards have two rows)
        g.drawText (lookText (gr.first), gr.second.getX(), lk ? gr.second.getY() - 15 : kr.getY(), gr.second.getWidth(), 13, juce::Justification::centredLeft);
    }
    g.setColour (line());
    for (size_t i = 1; i < groups.size(); ++i)
    {
        if (groups[i].second.getX() < groups[i - 1].second.getX()) continue;   // a new row starts
        if (lk) g.fillRect (groups[i].second.getX() - 7, groups[i].second.getY() - 12, 1, groups[i].second.getHeight() + 10);
        else    g.fillRect (groups[i].second.getX() - 9, kr.getY() + 6, 1, kr.getHeight() - 12);
    }
}
// night: the name in its colour; its key, small and raised; its volume and shift under that; the fader; the icons. No titles, no boxes
static constexpr float rowUp = 18.0f, rowLow = 39.0f;   // V20 (30 Dec, 16:49): the two lines of the row under a waveform
void SoundPanel::paintNight (juce::Graphics& g)
{
    const int idx = soundIndex();
    const auto col = soundColours()[idx], W = paper();
    const auto& snd = ctx.proc.getSound (idx);
    if (draggingCard)
    {
        g.setColour (col.withAlpha (0.9f)); g.setFont (body (13.0f, true));
        g.drawText (role == 0 ? juce::String::fromUTF8 ("drop on the other sound to swap \xe2\x86\x92") : juce::String::fromUTF8 ("\xe2\x86\x90 drop on the other sound to swap"), header.translated (0, -72), juce::Justification::centred);
    }
    if (! snd.loaded())
    {
        return;
    }
    const float x = (float) keyRect.getX(), cy = (float) header.getCentreY(), w = (float) keyRect.getWidth() + 4.0f;
    // V20 (30 Dec, 14:00): its note and how far it is moved, large enough to read and to take hold of; the volume's number is under its slider
    g.setColour (W.withAlpha (overKey ? 1.0f : 0.78f)); const float up = (float) header.getY() + rowUp, low = (float) header.getY() + rowLow; const auto f = body (more (15.5f)); g.setFont (f); g.drawText (keyNote(), onLine ({ x, 0, w, 10 }, f, up), juce::Justification::centredLeft, false);
    g.setColour (W.withAlpha (overKey ? 0.92f : 0.62f)); g.drawText (semisText (currentSemis()), onLine ({ x, 0, w, 10 }, f, low), juce::Justification::centredLeft, false); juce::ignoreUnused (cy);
}
void SoundPanel::resizedNight()
{
    auto r = role == 0 ? getLocalBounds().withTrimmedLeft (14).withTrimmedRight (6) : getLocalBounds().withTrimmedLeft (6).withTrimmedRight (14);   // the edge facing the other card is slim
    // V17 (1586 to 1590): the waveform right under the top bar, its name, volume and signs under it (on the Instrument page the envelope below them), then the combined sound
    r.removeFromTop (5); header = r.removeFromBottom (51);
    const auto& snd = ctx.proc.getSound (soundIndex());
    const bool loaded = snd.loaded();
    const int L = header.getX() + 1, R = header.getRight() - 1, cy = header.getCentreY();
    for (auto* c : std::initializer_list<juce::Component*> { &k1, &k2, &k3, &startKnob, &volume, &attack, &release, &sensitivity, &envA, &envD, &envS, &envR, &autoTag, &width, &fadA, &fadD, &fadS, &fadR }) c->setVisible (false);
    volF.setVisible (loaded); for (auto* c : std::initializer_list<juce::Component*> { &polarity, &zoomOut, &zoomIn, &loadButton, &wave }) c->setVisible (loaded);
    nameLabel.setVisible (loaded); light.colour = soundColours()[soundIndex()]; light.word = soundIndex() == 0 ? "Drop Sound A" : "Drop Sound B"; light.setBounds (getLocalBounds()); light.want (! loaded);
    // the icons, at their own size with room between them: polarity, zoom out, zoom in, the folder
    int ix = R - 130;
    for (auto* c : std::initializer_list<juce::Component*> { &polarity, &zoomOut, &zoomIn, &loadButton }) { c->setBounds (juce::Rectangle<int> (36, c == &loadButton ? 44 : 32).withCentre ({ ix, header.getY() + (int) rowLow - 8 - (c == &loadButton ? 4 : 0) })); ix += 40; }
    nameLabel.font = body (23.0f, true);
    nameLabel.colour = soundColours()[soundIndex()];
    nameLabel.fitJustification = juce::Justification::centredLeft;
    const float kw = juce::jmax (juce::GlyphArrangement::getStringWidth (body (more (15.5f)), keyNote()), juce::GlyphArrangement::getStringWidth (body (more (15.5f)), juce::String ("-24.0 st")));
    // V20 (30 Dec, 16:05): the note and the semitones stand right beside the volume; the name has everything left of them
    const int fr = R - 130 - 18 - 4, fx = fr - 176, top = header.getY() - 2; volF.valueSize = more (18.0f); volF.lines = { 0.0f, 14.0f, rowLow + 2.0f }; volF.setBounds (fx, top, fr - fx, 52);
    keyRect = loaded ? juce::Rectangle<int> (fx - 10 - (int) std::ceil (kw), header.getY() + 1, (int) std::ceil (kw), 46) : juce::Rectangle<int>(); nightKey = keyRect;
    nameLabel.setBounds (L, juce::roundToInt (middleOn (nameLabel.font, (float) header.getY() + rowLow)) - 16, juce::jmax (60, (loaded ? keyRect.getX() - 14 : fx) - L), 32);
    if (! loaded) { dropZone = getLocalBounds(); waveBox = {}; return; }
    knobRow = {}; groups.clear();
    if (role != 0 || blend) k1.setName ("START");       // (Advanced: the strip under the combined sound shows them, by these names)
    k3.setName ("PITCH"); if (! blend) { attack.setName ("HIT RISE"); release.setName ("HIT ENDS"); sensitivity.setName ("SENSE"); }
    waveBox = r;
    wave.setBounds (waveBox.reduced (1));
}
int SoundPanel::keyWidth() const
{
    const auto note = keyNote();
    int w = juce::GlyphArrangement::getStringWidthInt (mono (12.0f, true), note);
    if (lookId() != 0 && note.isNotEmpty()) w = juce::jmax (w, juce::GlyphArrangement::getStringWidthInt (mono (10.5f), semisText (currentSemis())));
    return juce::jmax (38, w + 8);
}
juce::String SoundPanel::keyNote() const
{
    // the sound's own key, and the key it is tuned to when that differs ("D#1 -> C1")
    const auto& snd = ctx.proc.getSound (soundIndex());
    const auto& info = ctx.rendered != nullptr ? ctx.rendered->info : RenderInfo();
    const double hz = ctx.proc.getSettings().percussive ? 0.0 : snd.analysis.pitchHz;   // (Percussive: no pitch is read or shown)
    const float shift = blend ? (isA() ? info.shiftA : info.shiftB) : role == 0 ? info.hitShift : info.bodyShift;
    if (hz <= 0) return {};
    return noteName (hz) + (std::abs (shift) > 0.05f ? juce::String (juce::String::fromUTF8 (" \xe2\x86\x92 ")) + noteName (hz * std::pow (2.0, shift / 12.0)) : juce::String());
}
void SoundPanel::resized()
{
    if (night()) { resizedNight(); return; }
    wave.setVisible (true); light.setVisible (false);
    for (auto* c : std::initializer_list<juce::Component*> { &volF, &fadA, &fadD, &fadS, &fadR, &width }) c->setVisible (false);
    const bool lk = lookId() != 0;
    auto r = getLocalBounds().reduced (lk ? 14 : 16, 0).withTrimmedTop (lk ? 8 : 14).withTrimmedBottom (lk ? 6 : 10);
    if (nightMode() && lookId() == 4)   // night: the edge facing the other card is slim, so A and B sit close in the middle
        r = role == 0 ? getLocalBounds().withTrimmedLeft (14).withTrimmedRight (6).withTrimmedTop (8).withTrimmedBottom (6)
                      : getLocalBounds().withTrimmedLeft (6).withTrimmedRight (14).withTrimmedTop (8).withTrimmedBottom (6);
    header = r.removeFromTop (lk ? 32 : 46);
    const int bh = lk ? 26 : 28;
    auto hb = header;
    loadButton.setBounds (hb.removeFromRight (lk ? 38 : 92).withSizeKeepingCentre (lk ? 38 : 92, lk ? 30 : bh));
    hb.removeFromRight (lk ? 6 : 8);
    zoomIn.setBounds (hb.removeFromRight (lk ? 22 : 30).withSizeKeepingCentre (lk ? 22 : 30, lk ? 22 : bh));
    hb.removeFromRight (lk ? 2 : 6);
    zoomOut.setBounds (hb.removeFromRight (lk ? 22 : 30).withSizeKeepingCentre (lk ? 22 : 30, lk ? 22 : bh));
    hb.removeFromRight (lk ? 8 : 10);
    polarity.setBounds (hb.removeFromRight (lk ? 44 : 52).withSizeKeepingCentre (lk ? 44 : 52, lk ? 26 : 34));
    hb.removeFromLeft (150);
    const int tagW = juce::GlyphArrangement::getStringWidthInt (mono (11.5f), autoTag.getButtonText()) + 18;
    autoTag.glowPill = false;
    nightKey = {};
    const bool nightHeader = night();   // (Simple and Advanced: the same header; Advanced keeps Volume in its knob row)
    nameLabel.setVisible (nightHeader && ctx.proc.getSound (soundIndex()).loaded());
    if (nightHeader)
    {
        // night (the mockups): the title, the volume, the Auto / Set by hand tag, then the key, which stays put whichever the tag
        // says; the file name on the right, next to the icons (a long one fades and slides when hovered)
        int titleW = juce::GlyphArrangement::getStringWidthInt (heading (26.0f), soundIndex() == 0 ? "Sound A" : "Sound B") + 14;
        if (! ctx.simpleView()) titleW += 90;   // (Advanced: its role, small, after the title)
        auto hl = header.withTrimmedLeft (titleW);
        if (ctx.simpleView())
        {
            volume.compact = true;
            const int w = (int) volume.idealCompactWidth() + 10;
            volume.setBounds (hl.removeFromLeft (w).withSizeKeepingCentre (w, 32));
            hl.removeFromLeft (12);
        }
        autoTag.glowPill = true;
        const int tagW = (int) nightui::choiceWidth (lookText (autoTag.getButtonText()), 14.0f);
        const int maxW = (int) juce::jmax (nightui::choiceWidth ("Set by hand", 14.0f), nightui::choiceWidth (lookText ("DETECT  EDITED"), 14.0f));
        autoTag.setBounds (hl.getX(), header.getCentreY() - 15, tagW, 30);
        nightKey = juce::Rectangle<int> (hl.getX() + maxW + 10, header.getY(), keyWidth(), header.getHeight());
        const int nameX = nightKey.getRight() + 24;
        nameLabel.font = body (16.5f, true);
        nameLabel.colour = text();
        nameLabel.setBounds (nameX, header.getY(), juce::jmax (0, polarity.getX() - 12 - nameX), header.getHeight());
    }
    else if (ctx.simpleView() && lk)
    {
        // the Simple view, right to left from the polarity: the key, the AUTO / SET BY HAND tag, the volume; the name gets the rest
        hb.removeFromRight (keyWidth() + 6);   // (the key, drawn: as wide as "D#1 -> C1" and "-7.4 st" need)
        autoTag.setBounds (hb.removeFromRight (tagW).withSizeKeepingCentre (tagW, 22));
        hb.removeFromRight (8);
        volume.compact = true;
        const int w = (int) volume.idealCompactWidth() + 10;
        volume.setBounds (hb.removeFromRight (w).withSizeKeepingCentre (w, 32));
    }
    else
        autoTag.setBounds (hb.removeFromLeft (tagW).withSizeKeepingCentre (tagW, 22));
    r.removeFromTop (lk ? 16 : 14);   // (the zoom readout sits in this gap)
    const bool loaded = ctx.proc.getSound (soundIndex()).loaded();
    if (! loaded)
    {
        dropZone = r;
        return;
    }
    if (instrument && lk)   // the INSTRUMENT tab: the waveform (its envelope drawn on it), then the ADSR in one slim row
    {
        knobRow = r.removeFromBottom (46);
        r.removeFromBottom (6);
        waveBox = r;
        wave.setBounds (waveBox.reduced (1));
        groups.clear();
        auto kr = knobRow.withTrimmedTop (14).withHeight (30);
        groups.push_back ({ "ENVELOPE (ADSR)", kr });
        const int kw = juce::jmin (132, kr.getWidth() / 4);
        for (auto* k : { &envA, &envD, &envS, &envR }) { k->compact = true; k->setBounds (kr.removeFromLeft (kw).reduced (1, 0)); }
        return;
    }
    if (ctx.simpleView() && lk)   // the Simple view: the header (with the knobs) and the waveform, as tall as the card
    {
        knobRow = {};
        groups.clear();
        waveBox = r;
        wave.setBounds (waveBox.reduced (1));
        return;
    }
    // the looks: one slim row of compact knobs (ring + name + value), so the waveform gets the height
    knobRow = r.removeFromBottom (lk ? (blend && ! ctx.simpleView() ? 88 : 46) : 100);   // BLEND cards: two slim rows (9 knobs)
    r.removeFromBottom (lk ? 6 : 8);
    waveBox = r;
    wave.setBounds (waveBox.reduced (1));
    for (auto* k : { &k1, &k2, &k3, &startKnob, &volume, &attack, &release, &sensitivity, &envA, &envD, &envS, &envR }) k->compact = lk;
    // CUT | LEVEL | HIT DETECT
    auto kr = knobRow.withTrimmedTop (lk ? 14 : 14);
    if (lk) kr = kr.withHeight (30);
    const int gaps = blend ? 3 : 2;
    const int kmax = lk ? 96 : 84;
    const int kw = blend ? (lk ? juce::jmin (kmax + 30, (kr.getWidth() - 12 * 2) / 5) : juce::jmin (kmax, (kr.getWidth() - 18 * gaps) / 9))
                         : juce::jmin (kmax, (kr.getWidth() - (lk ? 12 : 18) * gaps) / (usesHitStart() ? 8 : 7));
    groups.clear();
    auto group = [&] (const juce::String& name, std::initializer_list<ArcKnob*> ks)
    {
        auto g = kr.removeFromLeft (kw * (int) ks.size());
        groups.push_back ({ name, g });
        for (auto* k : ks) k->setBounds (g.removeFromLeft (kw).reduced (2, 0));
        kr.removeFromLeft (lk ? 12 : 18);
    };
    if (blend)
    {
        group ("PART USED", { &k1, &k2 });
        group ("TUNE", { &k3 });
        group ("LEVEL", { &volume, &attack });
        if (lk) kr = knobRow.withTrimmedTop (14 + 44).withHeight (30);   // the second row
        group ("ENVELOPE (ADSR)", { &envA, &envD, &envS, &envR });
        return;
    }
    std::vector<std::pair<juce::String, std::vector<ArcKnob*>>> gs;
    if (usesHitStart()) gs.push_back ({ "CUT", { &startKnob, &k1, &k2, &k3 } });
    else gs.push_back ({ "CUT", { &k1, &k2, &k3 } });
    gs.push_back ({ "LEVEL", { &volume } });
    gs.push_back ({ "HIT DETECT", { &attack, &release, &sensitivity } });
    if (! lk)
    {
        for (auto& [name, ks] : gs)
        {
            auto g = kr.removeFromLeft (kw * (int) ks.size());
            groups.push_back ({ name, g });
            for (auto* k : ks) k->setBounds (g.removeFromLeft (kw).reduced (2, 0));
            kr.removeFromLeft (18);
        }
        return;
    }
    // the looks: each knob as wide as its own name / value needs, the room left over shared out evenly
    std::vector<float> need;
    float total = 0.0f;
    int count = 0;
    for (auto& [name, ks] : gs) for (auto* k : ks) { need.push_back (k->idealCompactWidth()); total += need.back(); ++count; }
    const float avail = (float) (kr.getWidth() - 12 * ((int) gs.size() - 1));
    const float extra = (avail - total) / (float) juce::jmax (1, count);
    const float squeeze = total > avail ? avail / total : 1.0f;
    size_t ni = 0;
    for (auto& [name, ks] : gs)
    {
        int gw = 0;
        std::vector<int> ws;
        for (size_t j = 0; j < ks.size(); ++j, ++ni)
        {
            const float w = squeeze < 1.0f ? need[ni] * squeeze : need[ni] + juce::jmin (extra, 40.0f);
            ws.push_back ((int) w); gw += (int) w;
        }
        auto g = kr.removeFromLeft (gw);
        groups.push_back ({ name, g });
        for (size_t j = 0; j < ks.size(); ++j) ks[j]->setBounds (g.removeFromLeft (ws[j]).reduced (1, 0));
        kr.removeFromLeft (12);
    }
}
void SoundPanel::mouseDrag (const juce::MouseEvent& e)
{
    if (draggingKey)   // 14 px a semitone, from where it was (whole steps; the sound's own cents kept)
    {
        const int steps = juce::roundToInt (-e.getDistanceFromDragStartY() / 14.0f);
        if (const float want = keyDragStart + (float) steps; std::abs (want - currentSemis()) > 0.001f) setSemis (want);
        return;
    }
    // BLEND: drag a card by its header onto the other one to swap the carrier and the modulator
    if (! blend || ! header.contains (e.getMouseDownPosition()) || e.getDistanceFromDragStart() < 12) return;
    if (! draggingCard) { draggingCard = true; setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    dragOffset = e.getOffsetFromDragStart();
    repaint();
}
bool SoundPanel::applyKeyTarget (const juce::String& typed)
{
    // a semitone amount ("-3", "+2", "1.5", "-12 st"): that many semitones from the sound as loaded
    {
        auto t = typed.trim().toLowerCase();
        for (auto suffix : { "semitones", "semis", "st" }) if (t.endsWith (suffix)) t = t.dropLastCharacters ((int) strlen (suffix)).trim();
        if (t.isNotEmpty() && t.trimCharactersAtStart ("+-").containsOnly ("0123456789.") && t.trimCharactersAtStart ("+-").isNotEmpty())
        {
            const float semis = (float) juce::jlimit (-24.0, 24.0, t.getDoubleValue());
            const int idx = soundIndex();
            ctx.edit ([idx, semis] (Settings& s) { s.keyAuto = false; (idx == 0 ? s.semisA : s.semisB) = semis; });
            return true;
        }
    }
    const auto& snd = ctx.proc.getSound (soundIndex());
    const double target = ss::noteToMidi (typed), own = ss::hzToMidi (snd.analysis.pitchHz);
    if (target < -100.0 || snd.analysis.pitchHz <= 0) return false;
    const double by = target - own; const float semis = (float) juce::jlimit (-24.0, 24.0, ctx.proc.getSettings().wholeSemis ? std::round (by) : by);   // (V18: whole semitones here too, when that is how sounds are tuned)
    const int idx = soundIndex();
    ctx.edit ([idx, semis] (Settings& s) { s.keyAuto = false; (idx == 0 ? s.semisA : s.semisB) = semis; });
    return true;
}
bool SoundPanel::setKeyTargetForTests (const juce::String& note) { return applyKeyTarget (note); }
float SoundPanel::currentSemis() const
{
    const auto& s = ctx.proc.getSettings();
    const auto& info = ctx.rendered != nullptr ? ctx.rendered->info : RenderInfo();
    if (! s.keyAuto) return soundIndex() == 0 ? s.semisA : s.semisB;
    return blend ? (isA() ? info.shiftA : info.shiftB) : role == 0 ? info.hitShift : info.bodyShift;
}
void SoundPanel::setSemis (float semis)
{
    semis = juce::jlimit (-24.0f, 24.0f, semis);
    const int idx = soundIndex();
    ctx.edit ([idx, semis] (Settings& s) { s.keyAuto = false; (idx == 0 ? s.semisA : s.semisB) = semis; });
    repaint();
}
void SoundPanel::mouseDown (const juce::MouseEvent& e)
{
    draggingKey = false;
    if (! e.mods.isPopupMenu() && ! keyRect.isEmpty() && keyRect.expanded (6, 4).contains (e.getPosition()))
    {
        draggingKey = true;
        keyDragStart = currentSemis();
    }
}
void SoundPanel::mouseExit (const juce::MouseEvent&) { nameLabel.setHovered (false); if (overKey) { overKey = false; repaint (header); } }
void SoundPanel::mouseMove (const juce::MouseEvent& e)
{
    nameLabel.setHovered (nameLabel.isVisible() && nameLabel.getBounds().contains (e.getPosition()));
    const bool wasOver = overKey;
    overKey = ! keyRect.isEmpty() && keyRect.expanded (6, 4).contains (e.getPosition());
    if (overKey != wasOver) repaint (header);
    setMouseCursor (overKey ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
    if (overKey) setTooltip ("Drag up / down or scroll: semitones. Double-click or right-click: type a note (C1) or semitones (-3, +2)");
    else setTooltip ({});
}
void SoundPanel::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! keyRect.isEmpty() && keyRect.expanded (6, 4).contains (e.getPosition())) { draggingKey = false; startKeyTyping(); }
}
void SoundPanel::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (keyRect.isEmpty() || ! keyRect.expanded (6, 4).contains (e.getPosition()) || w.deltaY == 0.0f) { Component::mouseWheelMove (e, w); return; }
    setSemis (std::round (currentSemis()) + (w.deltaY > 0 ? 1.0f : -1.0f));   // one semitone a notch
}
void SoundPanel::startKeyTyping()
{
    keyTyping = std::make_unique<juce::TextEditor>();
    auto& t = *keyTyping;
    t.setFont (mono (13.0f, true));
    t.setJustification (juce::Justification::centred);
    t.setColour (juce::TextEditor::backgroundColourId, field());
    t.setColour (juce::TextEditor::textColourId, text());
    t.setColour (juce::TextEditor::outlineColourId, soundColours()[soundIndex()]);
    t.setColour (juce::TextEditor::focusedOutlineColourId, soundColours()[soundIndex()]);
    t.setTextToShowWhenEmpty ("C1", dim()); if (night()) typeLook (t, soundColours()[soundIndex()]);
    t.setTooltip ("Type a note (C1, F#2, Db1) or semitones (-3, +2, 1.5). Enter: tune it (AS LOADED). Esc: cancel");
    const auto cur = keyNote().fromLastOccurrenceOf (" ", false, false);
    t.setText (cur.isNotEmpty() ? cur : keyNote(), false);
    t.selectAll();
    t.setBounds (keyRect.withSizeKeepingCentre (juce::jmax (64, keyRect.getWidth() + 10), 26));
    addAndMakeVisible (t);
    t.grabKeyboardFocus();
    juce::Component::SafePointer<SoundPanel> safe (this);
    auto finish = [safe] (bool apply)
    {
        if (safe == nullptr || safe->keyTyping == nullptr) return;
        const auto typed = safe->keyTyping->getText();
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->keyTyping.reset(); });
        if (apply) safe->applyKeyTarget (typed);
    };
    t.onReturnKey = [finish] { finish (true); };
    t.onEscapeKey = [finish] { finish (false); };
    t.onFocusLost = [finish] { finish (false); };
}
void SoundPanel::mouseUp (const juce::MouseEvent& e)
{
    draggingKey = false;
    if (e.mods.isPopupMenu() && ! keyRect.isEmpty() && keyRect.expanded (6, 4).contains (e.getPosition())) { startKeyTyping(); return; }
    if (draggingCard)
    {
        draggingCard = false;
        dragOffset = {};
        setMouseCursor (juce::MouseCursor::NormalCursor);
        repaint();
        if (auto* parent = getParentComponent())
        {
            const auto p = e.getEventRelativeTo (parent).getPosition();
            for (auto* other : parent->getChildren())
                if (auto* sp = dynamic_cast<SoundPanel*> (other))
                    if (sp != this && sp->blend && sp->isVisible() && sp->getBounds().contains (p)) { ctx.proc.swapBlend(); break; }
        }
        return;
    }
    if (! ctx.proc.getSound (soundIndex()).loaded() && dropZone.contains (e.getPosition())) browse();
}
bool SoundPanel::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;m4a")) return true;
    return false;
}
// how a sound that has just been loaded is treated (the settings: Auto tuning, As loaded)
static void newSoundArrived (Context& ctx)
{
    const auto& s = ctx.proc.getSettings(); const int how = newSounds(); if (how == 1 && (s.keyAuto || s.percussive)) ctx.edit ([] (Settings& x) { x.keyAuto = false; x.percussive = false; }); 
}
void SoundPanel::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false; light.hold (false);
    for (const auto& f : files)
    {
        juce::String err;
        if (ctx.proc.loadSound (soundIndex(), juce::File (f), err))
        {
            newSoundArrived (ctx);
            break;
        }
        say (*this, err);
    }
    repaint();
}
void SoundPanel::browse()
{
    chooser = std::make_unique<juce::FileChooser> ("Choose Sound " + juce::String (soundIndex() == 0 ? "A" : "B"),
                                                   juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.mp3");
    juce::Component::SafePointer<SoundPanel> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr || fc.getResult() == juce::File()) return;
        juce::String err;
        if (! safe->ctx.proc.loadSound (safe->soundIndex(), fc.getResult(), err))
            say (*safe, err);
        else newSoundArrived (safe->ctx);
    });
}

// ---- CombinedPanel --------------------------------------------------------------------------------------------------------------------
// INSTRUMENT: the played note's envelope, drawn on the combined (or blended) sound as if the key were held through it
static void showAmpEnvelope (WaveView& w, const Settings& s, double sr, double L)
{
    const double lenMs = L / sr * 1000.0;
    auto at = [&] (double ms) { return juce::jlimit (0.0, L, ms / 1000.0 * sr); };
    const auto& e = s.amp;
    const double relStart = juce::jmax ((double) e.a + e.d, lenMs - e.r);
    w.envColour = soundColours().c;
    w.envCaption = night() ? juce::String() : juce::String ("amp envelope  |  drag the points");
    w.envDotted = false;
    if (! w.isInteracting())
        w.envelope = { { 0.0, 0.0f, false, {} }, { at (e.a), 1.0f, true, "A" }, { at (e.a + e.d), e.s, true, "D" }, { at (relStart), e.s, true, "S" }, { L, 0.0f, false, "R" } };
}
static void moveAmpEnvelope (Context& ctx, int i, double pos, float level, double sr, double L)
{
    const float ms = (float) juce::jmax (0.0, pos / sr * 1000.0), lenMs = (float) (L / sr * 1000.0);
    ctx.edit ([i, ms, level, lenMs] (Settings& st)
    {
        auto& x = st.amp;
        if (i == 1) x.a = juce::jlimit (0.0f, 2000.0f, ms);
        else if (i == 2) { x.d = juce::jlimit (0.0f, 4000.0f, ms - x.a); x.s = juce::jlimit (0.0f, 1.0f, level); }
        else if (i == 3) { x.r = juce::jlimit (0.0f, 6000.0f, lenMs - ms); x.s = juce::jlimit (0.0f, 1.0f, level); }
    });
}
CombinedPanel::CombinedPanel (Context& c)
    : ctx (c),
      xfade ("CROSSFADE", [] (double v) { return v < 0.05 ? juce::String ("off") : msText (v); }),
      balance ("BALANCE", [] (double v) { const int h = juce::roundToInt (50.0 - v * 50.0); return juce::String (h) + " / " + juce::String (100 - h); }),
      output ("OUTPUT", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }),
      volA ("VOLUME A", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }),
      volB ("VOLUME B", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; })
{
    addAndMakeVisible (wave); addChildComponent (light); light.onRise = [this] (float u) { riseFrom (wave, u, 0.55f); };
    wave.onEnvMoved = [this] (int i, double pos, float level) { if (ctx.instrument && shown != nullptr) moveAmpEnvelope (ctx, i, pos, level, shown->sampleRate, shown->audio.getNumSamples()); };
    wave.showRuler = true;
    wave.onMarkerMoved = [this] (int, double pos)
    {
        if (shown == nullptr) return;
        const float ms = (float) juce::jlimit (1.0, 500.0, pos / shown->sampleRate * 1000.0);
        ctx.edit ([ms] (Settings& s) { s.keepMs = ms; });
    };
    wave.onApplyEdit = [this] (const ss::Edit& e) { ctx.proc.applyWaveEdit (2, e); };
    wave.onCopy = [this] (double a, double b) { ctx.proc.copyToClipboard (2, a, b); };
    wave.canPaste = [this] { return ctx.proc.hasClipboard(); };
    wave.makePaste = [this] (double a, double b) { return ctx.proc.makePaste (a, b); };
    wave.onViewChanged = [this] { repaint (header); };
    wave.onFrame = [this]
    {
        if (shown == nullptr) return;
        const double pp = ctx.proc.getPlayPosition();
        const double ph = pp >= 0 ? pp * shown->sampleRate : -1.0;
        if (! juce::approximatelyEqual (ph, wave.playhead)) { wave.playhead = ph; wave.repaint(); }
    };
    for (auto* b : { &zoomOut, &zoomIn, &zoomSeam, &fit, &playButton, &loopButton, &clearEdits, &matchButton, &alignButton, &snapButton })
    { b->textSize = 11.5f; addAndMakeVisible (*b); }
    zoomIn.onClick = [this] { wave.zoomIn(); };
    zoomOut.onClick = [this] { wave.zoomOut(); };
    fit.onClick = [this] { wave.vZoom = 1.0f; wave.setViewAnimated (0.0, 1.0e12); };
    zoomSeam.onClick = [this]
    {
        if (shown == nullptr) return;
        const double k = shown->info.stitchSample, sr = shown->sampleRate;
        const double half = juce::jmax (0.012, ctx.proc.getSettings().xfadeMs / 1000.0 * 0.75 + 0.006);
        wave.setViewAnimated (k - half * sr, k + half * sr);
        wave.fitHeight (k - half * sr, k + half * sr);
    };
    setHint (zoomSeam, "Zoom to where they meet"); setHint (zoomOut, "Zoom out"); setHint (zoomIn, "Zoom in");
    zoomSeam.setTooltip ("Zoom right in on where A meets B"); wave.onZoomToSeam = [this] { zoomSeam.onClick(); };
    playButton.onClick = [this] { ctx.proc.preview (! (ctx.proc.isPreviewing() || ctx.proc.getPlayPosition() >= 0)); };
    loopButton.onClick = [this] { ctx.proc.loop = ! ctx.proc.loop.load(); refresh(); };
    clearEdits.onClick = [this] { ctx.proc.clearCombinedEdits(); };
    clearEdits.setTooltip ("Remove every cut / paste made on the combined sound");
    matchButton.onClick = [this] { ctx.edit ([] (Settings& s) { s.autoMatch = ! s.autoMatch; }); };
    alignButton.onClick = [this] { ctx.edit ([] (Settings& s) { s.phaseAlign = ! s.phaseAlign; }); };
    snapButton.onClick = [this] { ctx.edit ([] (Settings& s) { s.snapZero = ! s.snapZero; }); };
    matchButton.setTooltip ("Level A and B to each other at the seam");
    alignButton.setTooltip ("Slide B so its wave lines up with A's at the seam");
    snapButton.setTooltip ("Cuts and selections land on zero crossings (hold " SS_ALT " to place freely)");
    addAndMakeVisible (keyMode);
    keyMode.onChange = [this] (int m) { ctx.edit ([m] (Settings& s) { s.keyAuto = m == 0; }); };
    static const char* notes[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i) keyBox.addItem (juce::String ("Tune to ") + notes[i], i + 1);
    keyBox.onChange = [this] { const int k = keyBox.getSelectedItemIndex(); ctx.edit ([k] (Settings& s) { s.keyNote = juce::jmax (0, k); }); };
    addAndMakeVisible (keyBox);
    keyMode.setTooltip ("AUTO: both sounds are detected and tuned to the key. AS LOADED: nothing is retuned (drums, percussion)");
    xfade.setRange (0.0, 250.0, 0.1);
    xfade.setSkewFactorFromMidPoint (25.0);
    xfade.defaultValue = 4.0;
    xfade.note = "0 = off";
    xfade.setTooltip ("Crossfade A into B. All the way down: off, a hard splice from zero to zero");
    xfade.onValueChange = [this] { const float v = (float) xfade.getValue(); ctx.edit ([v] (Settings& s) { s.xfadeMs = v < 0.3f ? 0.0f : v; }); };
    balance.setRange (-1.0, 1.0, 0.01);
    balance.defaultValue = 0.0;
    balance.onValueChange = [this] { const float v = (float) balance.getValue(); ctx.edit ([v] (Settings& s) { s.balance = v; }); };
    output.setRange (-24.0, 6.0, 0.1);
    output.defaultValue = -0.8;
    output.onValueChange = [this] { const float v = (float) output.getValue(); ctx.edit ([v] (Settings& s) { s.outputDb = v; }); };
    for (auto* k : { &xfade, &balance, &output }) addAndMakeVisible (*k);
    setupVolumeKnob (volA, ctx, 0); setupVolumeKnob (volB, ctx, 1);
    addChildComponent (volA); addChildComponent (volB);
    addAndMakeVisible (subFrom);
    subFrom.onChange = [this] (int v) { const int from = v == 0 ? 0 : (v == 1 ? 2 : 1); ctx.edit ([from] (Settings& s) { s.subFrom = from; }); };
    addAndMakeVisible (midFrom);
    midFrom.onChange = [this] (int v) { const int from = v == 0 ? 0 : (v == 1 ? 2 : 1); ctx.edit ([from] (Settings& s) { s.midFrom = from; }); };
    addAndMakeVisible (subMix);
    subMix.onChange = [this] (float v) { ctx.edit ([v] (Settings& s) { s.subMix = v; }); };
    addAndMakeVisible (midMix);
    midMix.onChange = [this] (float v) { ctx.edit ([v] (Settings& s) { s.midMix = v; }); };
    subFrom.setTooltip ("Below 120 Hz during the hit: from A, B, or both blended");
    midFrom.setTooltip ("120 Hz - 1.5 kHz during the hit: from A, B, or both blended");
    startTimerHz (15);
}
void CombinedPanel::wakeLight() { const bool none = shown == nullptr || shown->audio.getNumSamples() == 0; wave.setVisible (! none || ! night()); light.want (night() && none); }
void CombinedPanel::refresh()
{
    const auto& s = ctx.proc.getSettings();
    const auto amber = soundColours().c;
    shown = ctx.rendered; wakeLight(); wave.setOrder (s.turned());
    const int hitIdx = s.swapped ? 1 : 0;
    if (shown != nullptr && shown->audio.getNumSamples() > 0)
    {
        wave.setAudio (&shown->audio, shown->sampleRate);
        const double sr = shown->sampleRate, k = shown->info.stitchSample;
        wave.split = k;
        wave.signColour = soundColours().c; wave.colour = soundColours()[hitIdx];
        wave.colourAfter = soundColours()[1 - hitIdx];
        wave.snapToZero = s.snapZero;
        if (! wave.isInteracting())
        {
        wave.markers.clear();
        wave.shades.clear();
        wave.fades.clear();
        }
        if (! wave.isInteracting() && ctx.proc.getSound (0).loaded() && ctx.proc.getSound (1).loaded())
        {
            const double x = s.xfadeMs / 1000.0 * sr;
            wave.shades.push_back ({ 0, k - x / 2, soundColours()[hitIdx].withAlpha (0.07f) });
            if (x > 0)
            {
                wave.shades.push_back ({ k - x / 2, k + x / 2, amber.withAlpha (0.11f) });
                wave.fades.push_back ({ k - x / 2, k + x / 2, false, soundColours()[1 - hitIdx] });
                wave.fades.push_back ({ k + x / 2 - juce::jmax ((double) s.fadeMs, (double) s.xfadeMs) / 1000.0 * sr, k + x / 2, true, soundColours()[hitIdx] });
            }
            wave.markers.push_back ({ k, amber, "SEAM " + msText (shown->info.keepMs) + (x > 0 ? "  |  crossfade " + msText (s.xfadeMs) : juce::String ("  |  hard splice, zero to zero")), true, 0 });
        }
        if (! zoomedOnce) { wave.setView (0, juce::jmin ((double) shown->audio.getNumSamples(), 0.7 * sr)); zoomedOnce = true; }
    }
    else
    {
        wave.setAudio (nullptr, 44100.0);
        wave.markers.clear(); wave.shades.clear(); wave.fades.clear();
        zoomedOnce = false;
    }
    keyMode.setSelected (s.keyAuto ? 0 : 1);
    keyBox.setSelectedItemIndex (s.keyNote, juce::dontSendNotification);
    keyBox.setEnabled (s.keyAuto);
    auto lit = [&] (FlatButton& b, bool on) { b.tinted = on; b.litColour = amber; b.repaint(); };
    lit (matchButton, s.autoMatch); lit (alignButton, s.phaseAlign); lit (snapButton, s.snapZero);
    setKnob (xfade, s.xfadeMs);
    setKnob (balance, s.balance);
    setKnob (output, s.outputDb);
    setKnob (volA, s.volDbA); setKnob (volB, s.volDbB);
    volA.colour = soundColours().a; volB.colour = soundColours().b;
    for (auto* k : { &xfade, &balance, &output }) k->colour = amber;
    subFrom.setSelected (s.subFrom == 0 ? 0 : (s.subFrom == 2 ? 1 : 2));
    midFrom.setSelected (s.midFrom == 0 ? 0 : (s.midFrom == 2 ? 1 : 2));
    subFrom.colour = s.subFrom == 0 ? soundColours().a : (s.subFrom == 1 ? soundColours().b : text());
    midFrom.colour = s.midFrom == 0 ? soundColours().a : (s.midFrom == 1 ? soundColours().b : text());
    subMix.value = s.subMix; midMix.value = s.midMix;
    subMix.a = midMix.a = soundColours().a; subMix.b = midMix.b = soundColours().b;
    subMix.setVisible (s.subFrom == 2); midMix.setVisible (s.midFrom == 2);
    subMix.repaint(); midMix.repaint(); subFrom.repaint(); midFrom.repaint();
    loopButton.tinted = ctx.proc.loop.load();
    loopButton.litColour = amber;
    const auto nEdits = ctx.proc.getCombinedEdits().size();
    clearEdits.setVisible (nEdits > 0);
    clearEdits.setButtonText ("Clear " + juce::String ((int) nEdits) + (nEdits == 1 ? " edit" : " edits"));
    if (ctx.instrument && shown != nullptr && shown->audio.getNumSamples() > 0) showAmpEnvelope (wave, s, shown->sampleRate, shown->audio.getNumSamples());
    else wave.envelope.clear();
    resized();
    repaint();
}
void CombinedPanel::timerCallback()
{
    const bool playing = ctx.proc.isPreviewing() || ctx.proc.getPlayPosition() >= 0;
    const auto label = juce::String::fromUTF8 (playing ? "\xe2\x96\xa0 Stop" : "\xe2\x96\xb6 Preview");
    if (playButton.getButtonText() != label) { playButton.setButtonText (label); playButton.tinted = playing; playButton.repaint(); }
}
// night, both results: one line of small facts under the ruler
static void paintFacts (juce::Graphics& g, juce::Rectangle<int> r, const juce::StringArray& facts)
{
    g.setColour (paper().withAlpha (0.36f)); g.setFont (body (10.0f));
    g.drawText (facts.joinIntoString (juce::String::fromUTF8 ("   \xc2\xb7   ")), r, juce::Justification::centredLeft, true);
}
static const char* noteNames12[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static juce::String keyFact (const Settings& s) { return s.keyAuto && ! s.percussive ? "Key " + juce::String (noteNames12[juce::jlimit (0, 11, s.keyNote)]) : (s.percussive ? juce::String ("Percussive") : juce::String ("As loaded")); }
void CombinedPanel::paint (juce::Graphics& g)
{
    if (night())
    {
        const auto& s = ctx.proc.getSettings();
        if (shown == nullptr || shown->audio.getNumSamples() == 0)
        {
            return;
        }
        const auto& in = shown->info;
        juce::StringArray f { keyFact (s) };
        if (! s.percussive) { f.add ("A " + semisText (in.shiftA)); f.add ("B " + semisText (in.shiftB)); }
        f.add ("seam " + msText (in.keepMs)); f.add ("peak " + juce::String (in.peakDb, 1) + " dB"); f.add (juce::String (in.lengthS, 2) + " s");
        paintFacts (g, factsLine, f);
        return;
    }
    const auto amber = soundColours().c;
    const int hitIdx = ctx.proc.getSettings().swapped ? 1 : 0;
    drawCard (g, getLocalBounds().toFloat(), juce::Colours::transparentBlack, lookId() == 0);
    backlight (g, *this);
    // the stripe: A's colour into B's (the looks: a short lit edge from A's colour to B's)
    if (night())
    {
        // night: a short lit edge from the left (A's colour fading out), not a line across
        const auto r = getLocalBounds().toFloat();
        juce::ColourGradient grad (lookColour (soundColours()[hitIdx]).withAlpha (0.5f), r.getX() + 20.0f, 0.0f, lookColour (soundColours()[hitIdx]).withAlpha (0.0f), r.getX() + 400.0f, 0.0f, false);
        g.setGradientFill (grad);
        g.fillRect (r.getX() + 20.0f, r.getY() + 0.5f, 380.0f, 1.2f);
    }
    else if (lookId() != 0)
    {
        const auto r = getLocalBounds().toFloat();
        juce::ColourGradient grad (lookColour (soundColours()[hitIdx]).withAlpha (0.0f), r.getX() + 20.0f, 0.0f, lookColour (soundColours()[1 - hitIdx]).withAlpha (0.0f), r.getRight() - 20.0f, 0.0f, false);
        grad.addColour (0.3, lookColour (soundColours()[hitIdx]).withAlpha (look().light ? 0.9f : 0.6f));
        grad.addColour (0.6, lookColour (soundColours()[1 - hitIdx]).withAlpha (look().light ? 0.9f : 0.6f));
        g.setGradientFill (grad);
        g.fillRect (r.getX() + 20.0f, r.getY() + 0.5f, r.getWidth() - 40.0f, 1.2f);
    }
    else
    {
        auto top = getLocalBounds().toFloat().removeFromTop (4.0f);
        juce::ColourGradient grad (soundColours()[hitIdx], top.getX() + top.getWidth() * 0.45f, 0.0f, soundColours()[1 - hitIdx], top.getX() + top.getWidth() * 0.55f, 0.0f, false);
        g.setGradientFill (grad);
        juce::Path p;
        p.addRoundedRectangle (top.getX(), top.getY(), top.getWidth(), top.getHeight(), 4.0f, 4.0f, true, true, false, false);
        g.fillPath (p);
    }
    auto h = header;
    g.setColour (text());
    g.setFont (heading (29.0f));
    g.drawText (lookId() ? juce::String ("Combined Sound") : juce::String ("COMBINED SOUND"), h.removeFromLeft (230), juce::Justification::centredLeft);
    const auto& s = ctx.proc.getSettings();
    juce::String info;
    if (shown != nullptr && shown->audio.getNumSamples() > 0)
    {
        static const char* notes[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const float aSh = s.swapped ? shown->info.bodyShift : shown->info.hitShift, bSh = s.swapped ? shown->info.hitShift : shown->info.bodyShift;
        info << "Key " << (s.keyAuto ? notes[s.keyNote] : "manual") << "  |  A " << semisText (aSh) << "  |  B " << semisText (bSh)
             << "  |  seam " << msText (shown->info.keepMs) << "  |  peak " << juce::String (shown->info.peakDb, 1) << " dB  |  "
             << juce::String (shown->info.lengthS, 2) << " s";
        if (ctx.proc.isRendering()) info << "  |  rendering...";
    }
    g.setColour (dim());
    g.setFont (mono (11.5f));
    const auto zoomInfo = wave.rangeText() + "  |  " + wave.zoomText();
    const int zw = juce::GlyphArrangement::getStringWidthInt (mono (11.5f), zoomInfo) + 8;
    if (infoLeft >= 0) g.drawText (night() ? info.replace ("  |  ", "   ") : info, h.withLeft (infoLeft).withRight (infoRight), juce::Justification::centredLeft, true);   // Simple: between the knobs and the key
    else
    {
        g.drawText (zoomInfo, zoomOut.getX() - zw - 8, h.getY(), zw, h.getHeight(), juce::Justification::centredRight);
        g.drawText (info, h.withRight (zoomOut.getX() - zw - 24), juce::Justification::centredLeft, true);
    }
    auto wb = wave.getBounds().expanded (1).toFloat();
    g.setColour (field());
    g.fillRoundedRectangle (wb, 6.0f);
    g.setColour (line());
    g.drawRoundedRectangle (wb.reduced (0.5f), 6.0f, 1.0f);
    if (shown == nullptr || shown->audio.getNumSamples() == 0)
    {
        g.setColour (dim());
        g.setFont (body (14.0f));
        g.drawText ("Load Sound A and Sound B: they are cut, tuned, matched and stitched here.", wb, juce::Justification::centred);
    }
    // control groups
    g.setFont (mono (10.5f));
    for (const auto& gr : groups)
    {
        g.setColour (dim());
        g.drawText (lookText (gr.first), gr.second.getX(), controls.getY(), gr.second.getWidth() + 120, 13, juce::Justification::centredLeft);
    }
    g.setColour (line());
    for (size_t i = 1; i < groups.size(); ++i) g.fillRect (groups[i].second.getX() - 11, controls.getY() + 6, 1, controls.getHeight() - 12);
    // the sub / mid rows' labels (Advanced only)
    if (! subFrom.isVisible()) return;
    g.setColour (text());
    g.setFont (mono (11.5f));
    if (lookId() != 0)
    {
        // compact: the name, then its range in a smaller, dimmer line beside it
        for (auto [ctl, n, hz] : { std::tuple<juce::Component*, const char*, const char*> { &subFrom, "Sub", "< 120 Hz" }, { &midFrom, "Mid", "120 - 1.5k" } })
        {
            g.setColour (text());
            g.setFont (body (11.5f, true));
            g.drawText (n, ctl->getX() - 62, ctl->getY(), 30, ctl->getHeight(), juce::Justification::centredLeft);
            g.setColour (dim());
            g.setFont (body (9.5f));
            g.drawFittedText (hz, ctl->getX() - 36, ctl->getY(), 34, ctl->getHeight(), juce::Justification::centredLeft, 2, 0.8f);
        }
    }
    else
    {
        g.drawText ("SUB  < 120 Hz", subFrom.getX() - 118, subFrom.getY(), 112, subFrom.getHeight(), juce::Justification::centredLeft);
        g.drawText ("MID  120 - 1.5k", midFrom.getX() - 118, midFrom.getY(), 112, midFrom.getHeight(), juce::Justification::centredLeft);
    }
    g.setColour (dim());
    if (! midMix.isVisible()) g.drawText ("highs: always the hit", midFrom.getRight() + 10, midFrom.getY(), 200, midFrom.getHeight(), juce::Justification::centredLeft);
    juce::ignoreUnused (amber);
}
void CombinedPanel::resizedNight()
{
    // no title, no boxes: the waveform, its facts, and in Advanced one row of controls
    auto r = getLocalBounds().withTrimmedLeft (14).withTrimmedRight (14);
    for (auto* c : getChildren()) if (c != &wave && c != &clearEdits && c != &light) c->setVisible (false);
    light.colour = soundColours().c; light.setBounds (getLocalBounds()); wakeLight();
    factsLine = r.removeFromBottom (16).withTrimmedLeft (2);
    wave.setBounds (r.reduced (1).withTrimmedBottom (1));
    clearEdits.setBounds (wave.getRight() - 120, wave.getY() + 6, 112, 24);
}
void CombinedPanel::resized()
{
    if (night()) { resizedNight(); return; }
    const bool lk = lookId() != 0;
    auto r = getLocalBounds().reduced (lk ? 14 : 16, 0).withTrimmedTop (lk ? 8 : 12).withTrimmedBottom (lk ? 6 : 10);
    header = r.removeFromTop (lk ? 32 : 40);
    auto hb = header;
    const int bh = lk ? 26 : 28;
    loopButton.setBounds (hb.removeFromRight (64).withSizeKeepingCentre (64, bh)); hb.removeFromRight (8);
    playButton.setBounds (hb.removeFromRight (104).withSizeKeepingCentre (104, bh)); hb.removeFromRight (14);
    fit.setBounds (hb.removeFromRight (44).withSizeKeepingCentre (44, bh)); hb.removeFromRight (6);
    zoomSeam.setBounds (hb.removeFromRight (116).withSizeKeepingCentre (116, bh)); hb.removeFromRight (6);
    zoomIn.setBounds (hb.removeFromRight (lk ? 26 : 30).withSizeKeepingCentre (lk ? 26 : 30, bh)); hb.removeFromRight (6);
    zoomOut.setBounds (hb.removeFromRight (lk ? 26 : 30).withSizeKeepingCentre (lk ? 26 : 30, bh));
    r.removeFromTop (lk ? 6 : 8);
    controls = r.removeFromBottom (lk ? 58 : 102);
    r.removeFromBottom (lk ? 6 : 8);
    wave.setBounds (r.reduced (1));
    if (clearEdits.isVisible())
        clearEdits.setBounds (wave.getRight() - 120, wave.getY() + 6, 112, 24);
    for (auto* c : std::initializer_list<juce::Component*> { &xfade, &subFrom, &subMix, &midFrom, &midMix, &matchButton, &alignButton, &snapButton,
                                                             &zoomSeam, &zoomIn, &zoomOut, &fit, &loopButton })
        c->setVisible (! ctx.simpleView());
    volA.setVisible (false); volB.setVisible (false);   // (each sound's volume sits on its own card)
    infoLeft = infoRight = -1;
    balance.setVisible (true); output.setVisible (true);
    if (ctx.simpleView() && night())
    {
        // night (the mockups): Balance and Output go to the bottom bar; the info, then Auto / As loaded, tune to C and Preview
        wave.setBounds (r.withTrimmedBottom (-(controls.getHeight() + 6)).reduced (1));
        controls = {};
        groups.clear();
        balance.setVisible (false); output.setVisible (false);
        auto hb2 = header.withTrimmedLeft (230);
        playButton.setBounds (hb2.removeFromRight (104).withSizeKeepingCentre (104, 32)); hb2.removeFromRight (18);
        keyBox.setBounds (hb2.removeFromRight (104).withSizeKeepingCentre (104, 32)); hb2.removeFromRight (28);
        keyBox.setJustificationType (juce::Justification::centredRight);   // the word right by its chevron
        const int kw = (int) keyMode.idealNightWidth() + 2;
        keyMode.setBounds (hb2.removeFromRight (kw).withSizeKeepingCentre (kw, 32));
        infoLeft = hb2.getX() + 4; infoRight = hb2.getRight() - 16;
        return;
    }
    if (ctx.simpleView() && lk)
    {
        // the Simple view: Balance and Output beside the title, the key beside Preview; the waveform takes the rest
        wave.setBounds (r.withTrimmedBottom (-(controls.getHeight() + 6)).reduced (1));
        controls = {};
        groups.clear();
        auto hb2 = header.withTrimmedLeft (230).withRight (playButton.getX() - 12);
        for (auto* k : { &balance, &output }) { k->compact = true; const int w = (int) k->idealCompactWidth() + 12; k->setBounds (hb2.removeFromLeft (w).withSizeKeepingCentre (w, 32)); }
        keyBox.setBounds (hb2.removeFromRight (120).withSizeKeepingCentre (120, 24));
        hb2.removeFromRight (6);
        keyMode.setBounds (hb2.removeFromRight (170).withSizeKeepingCentre (170, 24));
        infoLeft = hb2.getX() + 16; infoRight = hb2.getRight() - 16;
        return;
    }
    if (lk) { layoutCompact(); return; }
    // SEAM | KEY | DURING THE HIT | MATCH
    auto c = controls.withTrimmedTop (14);
    groups.clear();
    const int kw = 84;
    auto seam = c.removeFromLeft (kw * 3);
    groups.push_back ({ "SEAM", seam });
    for (auto* k : { &xfade, &balance, &output }) k->setBounds (seam.removeFromLeft (kw).reduced (2, 0));
    c.removeFromLeft (22);
    auto key = c.removeFromLeft (190);
    groups.push_back ({ "KEY", key });
    keyMode.setBounds (key.removeFromTop (34).reduced (0, 4));
    key.removeFromTop (6);
    keyBox.setBounds (key.removeFromTop (30).withWidth (130));
    c.removeFromLeft (22);
    auto hit = c.removeFromLeft (470);
    groups.push_back ({ "DURING THE HIT (before the seam)", hit });
    auto row1 = hit.withTrimmedTop (4).removeFromTop (34).withTrimmedLeft (118);
    subFrom.setBounds (row1.removeFromLeft (170).reduced (0, 3));
    row1.removeFromLeft (10);
    subMix.setBounds (row1.removeFromLeft (150).reduced (0, 5));
    auto row2 = hit.withTrimmedTop (44).removeFromTop (34).withTrimmedLeft (118);
    midFrom.setBounds (row2.removeFromLeft (170).reduced (0, 3));
    row2.removeFromLeft (10);
    midMix.setBounds (row2.removeFromLeft (150).reduced (0, 5));
    c.removeFromLeft (22);
    auto match = c;
    groups.push_back ({ "MATCH", match });
    auto m1 = match.withTrimmedTop (4).removeFromTop (30);
    matchButton.setBounds (m1.removeFromLeft (juce::jmin (180, m1.getWidth())));
    auto m2 = match.withTrimmedTop (42).removeFromTop (30);
    alignButton.setBounds (m2.removeFromLeft (juce::jmin (130, m2.getWidth())));
    m2.removeFromLeft (8);
    snapButton.setBounds (m2.removeFromLeft (juce::jmin (140, m2.getWidth())));
}
void CombinedPanel::layoutCompact()
{
    // the looks: everything in one slim strip, labels on top, two short rows for SUB and MID
    auto c = controls.withTrimmedTop (15);
    groups.clear();
    for (auto* k : { &xfade, &balance, &output }) k->compact = true;
    const int kw = 104;
    auto seam = c.removeFromLeft (kw * 3);
    groups.push_back ({ "SEAM", seam });
    for (auto* k : { &xfade, &balance, &output }) k->setBounds (seam.removeFromLeft (kw).withHeight (32).reduced (2, 0));
    c.removeFromLeft (20);
    auto key = c.removeFromLeft (180);
    groups.push_back ({ "KEY", key });
    keyMode.setBounds (key.removeFromTop (20));
    key.removeFromTop (3);
    keyBox.setBounds (key.removeFromTop (20).withWidth (120));
    c.removeFromLeft (20);
    auto hit = c.removeFromLeft (360);
    groups.push_back ({ "DURING THE HIT", hit });
    auto row1 = hit.removeFromTop (20).withTrimmedLeft (62);
    subFrom.setBounds (row1.removeFromLeft (150));
    row1.removeFromLeft (8);
    subMix.setBounds (row1.removeFromLeft (130));
    hit.removeFromTop (3);
    auto row2 = hit.removeFromTop (20).withTrimmedLeft (62);
    midFrom.setBounds (row2.removeFromLeft (150));
    row2.removeFromLeft (8);
    midMix.setBounds (row2.removeFromLeft (130));
    c.removeFromLeft (20);
    auto match = c;
    groups.push_back ({ "MATCH", match });
    auto m1 = match.removeFromTop (20);
    matchButton.setBounds (m1.removeFromLeft (juce::jmin (150, m1.getWidth())));
    match.removeFromTop (3);
    auto m2 = match.removeFromTop (20);
    alignButton.setBounds (m2.removeFromLeft (juce::jmin (110, m2.getWidth())));
    m2.removeFromLeft (6);
    snapButton.setBounds (m2.removeFromLeft (juce::jmin (110, m2.getWidth())));
}

// ---- BlendPanel ------------------------------------------------------------------------------------------------------------------------
BlendPanel::BlendPanel (Context& c)
    : ctx (c),
      attack ("ATTACK", [] (double v) { return msText (v); }),
      decay ("DECAY", [] (double v) { return msText (v); }),
      sustain ("SUSTAIN", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }),
      release ("RELEASE", [] (double v) { return msText (v); }),
      mix ("MIX", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }),
      tone ("TONE", [] (double v) { return v >= 19000 ? juce::String ("open") : formatHz (v); }),
      output ("OUTPUT", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }),
      volA ("VOLUME A", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }),
      volB ("VOLUME B", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }),
      dryA ("DRY A", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }),
      dryB ("DRY B", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; })
{
    addAndMakeVisible (wave); addChildComponent (light); light.onRise = [this] (float u) { riseFrom (wave, u, 0.55f); };
    wave.showRuler = true;
    wave.envCaption = "ring mod amount  |  drag the points";
    wave.envDotted = true;
    showEnvelope = prefs().getBoolValue ("blendEnvelope", false);
    envButton.setTooltip ("Show the ring mod envelope (ADSR) on the blended sound, as dotted lines you can drag");
    envButton.onClick = [this]
    {
        showEnvelope = ! showEnvelope;
        prefs().setValue ("blendEnvelope", showEnvelope); prefs().saveIfNeeded();
        showWave();
    };
    addAndMakeVisible (envButton);
    wave.onApplyEdit = [this] (const ss::Edit& e) { ctx.proc.applyWaveEdit (2, e); };
    wave.onCopy = [this] (double a, double b) { ctx.proc.copyToClipboard (2, a, b); };
    wave.canPaste = [this] { return ctx.proc.hasClipboard(); };
    wave.makePaste = [this] (double a, double b) { return ctx.proc.makePaste (a, b); };
    wave.onViewChanged = [this] { repaint (header); };
    wave.onFrame = [this]
    {
        if (shown == nullptr) return;
        const double pp = ctx.proc.getPlayPosition();
        const double ph = pp >= 0 ? pp * shown->sampleRate : -1.0;
        if (! juce::approximatelyEqual (ph, wave.playhead)) { wave.playhead = ph; wave.repaint(); }
    };
    wave.onEnvMoved = [this] (int i, double pos, float level)
    {
        if (shown == nullptr) return;
        const double sr = shown->sampleRate, L = shown->audio.getNumSamples();
        if (ctx.instrument) { moveAmpEnvelope (ctx, i, pos, level, sr, L); return; }
        const auto& s = ctx.proc.getSettings();
        // start from the times as drawn (squeezed to fit a short blend), move the one handle, and store all three as
        // drawn: then what is stored is exactly what is seen, short sound or long
        double aS, dS, relStart;
        ss::ringEnvelopeSamples (s, sr, L, aS, dS, relStart);
        double rS = L - relStart;
        if (i == 1) aS = juce::jlimit (0.0001 * sr, 2.0 * sr, pos);
        else if (i == 2) dS = juce::jlimit (0.001 * sr, 4.0 * sr, pos - aS);
        else if (i == 3) rS = juce::jlimit (0.001 * sr, 6.0 * sr, L - pos);
        else return;
        const float a = (float) (aS / sr * 1000.0), d = (float) (dS / sr * 1000.0), r = (float) (rS / sr * 1000.0);
        ctx.edit ([a, d, r, i, level] (Settings& st) { st.envA = a; st.envD = d; st.envR = r; if (i > 1) st.envS = level; });
    };
    for (auto* b : { &zoomOut, &zoomIn, &fit, &playButton, &loopButton, &clearEdits }) { b->textSize = 11.5f; addAndMakeVisible (*b); }
    zoomIn.onClick = [this] { wave.zoomIn(); };
    zoomOut.onClick = [this] { wave.zoomOut(); };
    fit.onClick = [this] { wave.vZoom = 1.0f; wave.setViewAnimated (0.0, 1.0e12); };
    playButton.onClick = [this] { ctx.proc.preview (! (ctx.proc.isPreviewing() || ctx.proc.getPlayPosition() >= 0)); };
    loopButton.onClick = [this] { ctx.proc.loop = ! ctx.proc.loop.load(); refresh(); };
    clearEdits.onClick = [this] { ctx.proc.clearCombinedEdits(); };
    addAndMakeVisible (keyMode);
    keyMode.onChange = [this] (int m) { ctx.edit ([m] (Settings& s) { s.keyAuto = m == 0; }); };
    keyMode.setTooltip ("AUTO: both sounds are detected and tuned to the key. AS LOADED: nothing is retuned");
    static const char* notes[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i) keyBox.addItem (juce::String ("Tune to ") + notes[i], i + 1);
    keyBox.onChange = [this] { const int k = keyBox.getSelectedItemIndex(); ctx.edit ([k] (Settings& s) { s.keyNote = juce::jmax (0, k); }); };
    addAndMakeVisible (keyBox);
    addAndMakeVisible (how);
    how.onChange = [this] (int v) { ctx.edit ([v] (Settings& s) { s.ringHow = v; }); };
    auto setup = [this] (ArcKnob& k, double lo, double hi, double mid, double def, std::function<void (Settings&, float)> set)
    {
        k.setRange (lo, hi, 0.01);
        if (mid > 0) k.setSkewFactorFromMidPoint (mid);
        k.defaultValue = def;
        k.onValueChange = [this, &k, set] { const float v = (float) k.getValue(); ctx.edit ([set, v] (Settings& s) { set (s, v); }); showWave(); };
        addAndMakeVisible (k);
    };
    setup (attack, 0.1, 2000.0, 40.0, 6.0, [] (Settings& s, float v) { s.envA = v; });
    setup (decay, 1.0, 4000.0, 300.0, 120.0, [] (Settings& s, float v) { s.envD = v; });
    setup (sustain, 0.0, 1.0, 0.0, 0.45, [] (Settings& s, float v) { s.envS = v; });
    setup (release, 1.0, 6000.0, 400.0, 300.0, [] (Settings& s, float v) { s.envR = v; });
    setup (mix, 0.0, 1.0, 0.0, 0.65, [] (Settings& s, float v) { s.ringMix = v; });
    setup (tone, 200.0, 20000.0, 3000.0, 8000.0, [] (Settings& s, float v) { s.toneHz = v; });
    setup (output, -24.0, 6.0, 0.0, -0.8, [] (Settings& s, float v) { s.outputDb = v; });
    mix.note = "dry -> ring";
    setupVolumeKnob (volA, ctx, 0); setupVolumeKnob (volB, ctx, 1);
    addChildComponent (volA); addChildComponent (volB);
    for (int i = 0; i < 2; ++i)   // the Simple view's copies of each card's DRY (how much of the sound is in the dry part)
    {
        auto& k = i == 0 ? dryA : dryB;
        k.setRange (0.0, 1.0, 0.01);
        k.defaultValue = 0.5;
        k.onValueChange = [this, &k, i] { const float v = (float) k.getValue(); ctx.edit ([v, i] (Settings& s) { (i == 0 ? s.dryA : s.dryB) = v; }); };
        addChildComponent (k);
    }
    tone.setTooltip ("A low-pass on the ring mod: tames the fizz");
    startTimerHz (15);
}
void BlendPanel::wakeLight() { const bool none = shown == nullptr || shown->audio.getNumSamples() == 0; wave.setVisible (! none || ! night()); light.want (night() && none); }
void BlendPanel::refresh()
{
    const auto& s = ctx.proc.getSettings();
    const auto amber = soundColours().c;
    shown = ctx.rendered; wakeLight();
    wave.envColour = amber;
    showWave();
    keyMode.setSelected (s.keyAuto ? 0 : 1);
    keyBox.setSelectedItemIndex (s.keyNote, juce::dontSendNotification);
    keyBox.setEnabled (s.keyAuto);
    how.setSelected (s.ringHow);
    setKnob (attack, s.envA); setKnob (decay, s.envD); setKnob (sustain, s.envS); setKnob (release, s.envR);
    setKnob (mix, s.ringMix); setKnob (tone, s.toneHz); setKnob (output, s.outputDb);
    setKnob (volA, s.volDbA); setKnob (volB, s.volDbB);
    setKnob (dryA, s.dryA); setKnob (dryB, s.dryB);
    dryA.colour = soundColours().a; dryB.colour = soundColours().b;
    for (auto* k : { &attack, &decay, &sustain, &release, &mix, &tone, &output }) k->colour = amber;
    volA.colour = soundColours().a; volB.colour = soundColours().b;
    loopButton.tinted = ctx.proc.loop.load();
    loopButton.litColour = amber;
    const auto nEdits = ctx.proc.getCombinedEdits().size();
    clearEdits.setVisible (nEdits > 0);
    clearEdits.setButtonText ("Clear " + juce::String ((int) nEdits) + (nEdits == 1 ? " edit" : " edits"));
    resized();
    repaint();
}
void BlendPanel::showWave()
{
    const auto& s = ctx.proc.getSettings(); wave.setOrder (s.turned());
    if (shown == nullptr || shown->audio.getNumSamples() == 0 || s.mode != 1)
    {
        wave.setAudio (nullptr, 44100.0);
        wave.setMix (nullptr, {}, {});
        wave.envelope.clear();
        zoomedOnce = false;
        showingPreview = false;
        return;
    }
    const double sr = shown->sampleRate, L = shown->audio.getNumSamples();
    const auto* parts = shown->info.blendParts.get();
    if (parts != nullptr && ! parts->usedFor (s))
    {
        // the render for these settings isn't here yet: mix the parts now, every frame, so the waveform morphs with the knob
        std::vector<float> mono;
        auto w = std::make_shared<std::vector<float>>();
        blendPreview (*parts, s, mono, *w);
        preview.setSize (1, (int) mono.size(), false, false, true);
        std::copy (mono.begin(), mono.end(), preview.getWritePointer (0));
        wave.instantSwap = true;
        wave.setAudio (&preview, sr);
        wave.setMix (w, soundColours().a, soundColours().b);
        showingPreview = true;
    }
    else
    {
        if (showingPreview) wave.instantSwap = false;   // the real render fades in over the preview
        wave.setAudio (&shown->audio, sr);
        wave.setMix (shown->info.mixB, soundColours().a, soundColours().b);
        showingPreview = false;
    }
    wave.signColour = soundColours().c; wave.colour = paintMix (soundColours().a, soundColours().b, 0.5f);
    wave.colourAfter = {};
    wave.split = -1;
    wave.snapToZero = s.snapZero;
    double aS, dS, relStart;
    ss::ringEnvelopeSamples (s, sr, (double) L, aS, dS, relStart);
    envButton.tinted = showEnvelope;
    envButton.litColour = soundColours().c;
    envButton.repaint();
    if (ctx.instrument) showAmpEnvelope (wave, s, sr, (double) L);
    else if (! showEnvelope || ctx.simpleView()) wave.envelope.clear();   // off until asked for, and never in the Simple view
    else if (! wave.isInteracting())
        wave.envelope = { { 0.0, 0.0f, false, {} }, { aS, 1.0f, true, "A" }, { aS + dS, s.envS, true, "D" }, { relStart, s.envS, true, "S" }, { L, 0.0f, false, "R" } };
    if (! zoomedOnce) { wave.showAll(); wave.fitHeight(); zoomedOnce = true; }
    wave.repaint();
}
void BlendPanel::timerCallback()
{
    const bool playing = ctx.proc.isPreviewing() || ctx.proc.getPlayPosition() >= 0;
    const auto label = juce::String::fromUTF8 (playing ? "\xe2\x96\xa0 Stop" : "\xe2\x96\xb6 Preview");
    if (playButton.getButtonText() != label) { playButton.setButtonText (label); playButton.tinted = playing; playButton.litColour = soundColours().c; playButton.repaint(); }
}
void BlendPanel::paint (juce::Graphics& g)
{
    if (night())
    {
        const auto& s = ctx.proc.getSettings();
        if (shown == nullptr || shown->audio.getNumSamples() == 0)
        {
            return;
        }
        juce::StringArray f { keyFact (s) };
        if (! s.percussive) { f.add ("A " + semisText (shown->info.shiftA)); f.add ("B " + semisText (shown->info.shiftB)); }
        f.add (juce::String::fromUTF8 (s.blendSwapped ? "B \xc3\x97 A over the whole sound" : "A \xc3\x97 B over the whole sound"));
        f.add (juce::String (shown->info.lengthS, 2) + " s"); f.add ("peak " + juce::String (shown->info.peakDb, 1) + " dB");
        paintFacts (g, factsLine, f);
        return;
    }
    drawCard (g, getLocalBounds().toFloat(), juce::Colours::transparentBlack, true);
    backlight (g, *this);
    if (! night())   // (night: no coloured line across the top, no borders)
    {
        auto top = getLocalBounds().toFloat().removeFromTop (4.0f);
        juce::ColourGradient grad (soundColours().a, top.getX(), 0.0f, soundColours().b, top.getRight(), 0.0f, false);
        grad.addColour (0.5, soundColours().c);
        g.setGradientFill (grad);
        juce::Path p;
        p.addRoundedRectangle (top.getX(), top.getY(), top.getWidth(), top.getHeight(), 4.0f, 4.0f, true, true, false, false);
        g.fillPath (p);
    }
    auto h = header;
    g.setColour (text());
    g.setFont (heading (29.0f));
    g.drawText (lookId() ? juce::String ("Blended Sound") : juce::String ("BLENDED SOUND"), h.removeFromLeft (230), juce::Justification::centredLeft);
    const auto& s = ctx.proc.getSettings();
    juce::String info;
    if (shown != nullptr && shown->audio.getNumSamples() > 0)
    {
        static const char* notes[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        info << "Key " << (s.keyAuto ? notes[s.keyNote] : "as loaded") << "  |  A " << semisText (shown->info.shiftA) << "  |  B " << semisText (shown->info.shiftB)
             << "  |  A x B over the whole sound  |  " << juce::String (shown->info.lengthS, 2) << " s  |  peak " << juce::String (shown->info.peakDb, 1) << " dB";
        if (ctx.proc.isRendering()) info << "  |  rendering...";
    }
    const auto zoomInfo = wave.rangeText() + "  |  " + wave.zoomText();
    const int zw = juce::GlyphArrangement::getStringWidthInt (mono (11.5f), zoomInfo) + 8;
    g.setColour (dim());
    g.setFont (mono (11.5f));
    if (infoLeft >= 0) g.drawText (night() ? info.replace ("  |  ", "   ") : info, h.withLeft (infoLeft).withRight (infoRight), juce::Justification::centredLeft, true);   // Simple: between the knobs and the key
    else
    {
        g.drawText (zoomInfo, zoomOut.getX() - zw - 8, h.getY(), zw, h.getHeight(), juce::Justification::centredRight);
        g.drawText (info, h.withRight (zoomOut.getX() - zw - 24), juce::Justification::centredLeft, true);
    }
    auto wb = wave.getBounds().expanded (1).toFloat();
    g.setColour (field());
    g.fillRoundedRectangle (wb, 6.0f);
    g.setColour (line());
    g.drawRoundedRectangle (wb.reduced (0.5f), 6.0f, 1.0f);
    if (shown == nullptr || shown->audio.getNumSamples() == 0)
    {
        g.setColour (dim());
        g.setFont (body (14.0f));
        g.drawText ("Load Sound A and Sound B: they are tuned and ring-modded together here.", wb, juce::Justification::centred);
    }
    g.setFont (mono (10.5f));
    for (const auto& gr : groups)
    {
        g.setColour (dim());
        g.drawText (lookText (gr.first), gr.second.getX(), controls.getY(), gr.second.getWidth() + 60, 13, juce::Justification::centredLeft);
    }
    g.setColour (line());
    for (size_t i = 1; i < groups.size(); ++i) g.fillRect (groups[i].second.getX() - 11, controls.getY() + 6, 1, controls.getHeight() - 12);
    const juce::String desc[] { "Both sounds multiplied: sum and difference tones, metallic and wide.",
                                "AM: keeps more of A's own note, B moves its level.",
                                "A x |B|: B folded, a grittier, octave-up bite." };
    g.setColour (dim());
    g.setFont (mono (11.0f));
    if (infoLeft < 0) g.drawFittedText (desc[juce::jlimit (0, 2, s.ringHow)], how.getX(), how.getBottom() + 6, how.getWidth(), 30, juce::Justification::topLeft, 2);
}
void BlendPanel::resizedNight()
{
    auto r = getLocalBounds().withTrimmedLeft (14).withTrimmedRight (14);
    for (auto* c : getChildren()) if (c != &wave && c != &clearEdits && c != &light) c->setVisible (false);
    light.colour = soundColours().c; light.setBounds (getLocalBounds()); wakeLight();
    factsLine = r.removeFromBottom (16).withTrimmedLeft (2);
    wave.setBounds (r.reduced (1).withTrimmedBottom (1));
    clearEdits.setBounds (wave.getRight() - 120, wave.getY() + 6, 112, 24);
}
void BlendPanel::resized()
{
    if (night()) { resizedNight(); return; }
    auto r = getLocalBounds().reduced (16, 0).withTrimmedTop (12).withTrimmedBottom (10);
    header = r.removeFromTop (40);
    auto hb = header;
    loopButton.setBounds (hb.removeFromRight (64).withSizeKeepingCentre (64, 28)); hb.removeFromRight (8);
    playButton.setBounds (hb.removeFromRight (104).withSizeKeepingCentre (104, 28)); hb.removeFromRight (14);
    envButton.setBounds (hb.removeFromRight (92).withSizeKeepingCentre (92, 28)); hb.removeFromRight (8);
    fit.setBounds (hb.removeFromRight (44).withSizeKeepingCentre (44, 28)); hb.removeFromRight (6);
    zoomIn.setBounds (hb.removeFromRight (30).withSizeKeepingCentre (30, 28)); hb.removeFromRight (6);
    zoomOut.setBounds (hb.removeFromRight (30).withSizeKeepingCentre (30, 28));
    envButton.setVisible (! ctx.simpleView());
    r.removeFromTop (8);
    const bool lk = lookId() != 0;
    controls = r.removeFromBottom (ctx.simpleView() ? (lk ? 66 : 102) : (lk ? 66 : 102));
    r.removeFromBottom (8);
    wave.setBounds (r.reduced (1));
    if (clearEdits.isVisible()) clearEdits.setBounds (wave.getRight() - 120, wave.getY() + 6, 112, 24);
    auto c = controls.withTrimmedTop (lk ? 16 : 14);
    groups.clear();
    for (auto* k : { &attack, &decay, &sustain, &release, &mix, &tone, &output }) k->compact = lk;
    if (lk) c = c.withHeight (40);
    for (auto* cc : std::initializer_list<juce::Component*> { &attack, &decay, &sustain, &release, &tone, &zoomIn, &zoomOut, &fit, &loopButton })
        cc->setVisible (! ctx.simpleView());
    for (auto* k : { &volA, &volB, &dryA, &dryB }) k->setVisible (false);   // (on the sound cards in Simple)
    infoLeft = infoRight = -1;
    mix.setVisible (true); output.setVisible (true);
    if (ctx.simpleView() && night())
    {
        // night (the mockups): Mix and Output go to the bottom bar; the info, the ring mode, Auto / As loaded, tune to C, Preview
        wave.setBounds (wave.getBounds().withBottom (controls.getBottom()));
        controls = {};
        mix.setVisible (false); output.setVisible (false);
        auto hb2 = header.withTrimmedLeft (230);
        playButton.setBounds (hb2.removeFromRight (104).withSizeKeepingCentre (104, 32)); hb2.removeFromRight (18);
        keyBox.setBounds (hb2.removeFromRight (104).withSizeKeepingCentre (104, 32)); hb2.removeFromRight (28);
        keyBox.setJustificationType (juce::Justification::centredRight);   // the word right by its chevron
        const int kw = (int) keyMode.idealNightWidth() + 2;
        keyMode.setBounds (hb2.removeFromRight (kw).withSizeKeepingCentre (kw, 32)); hb2.removeFromRight (40);
        how.shown = ringNames (ctx.proc.getSettings().blendSwapped);
        const int hw = (int) how.idealNightWidth() + 2;
        how.setBounds (hb2.removeFromRight (hw).withSizeKeepingCentre (hw, 32));
        infoLeft = hb2.getX() + 4; infoRight = hb2.getRight() - 16;
        return;
    }
    if (ctx.simpleView() && lk)
    {
        // the Simple view: Mix and Output beside the title; how they are combined and the key beside Preview; the waveform takes the rest
        wave.setBounds (wave.getBounds().withBottom (controls.getBottom()));
        controls = {};
        auto hb2 = header.withTrimmedLeft (230).withRight (playButton.getX() - 12);
        for (auto* k : { &mix, &output }) { k->compact = true; const int w = (int) k->idealCompactWidth() + 12; k->setBounds (hb2.removeFromLeft (w).withSizeKeepingCentre (w, 32)); }
        keyBox.setBounds (hb2.removeFromRight (120).withSizeKeepingCentre (120, 24));
        hb2.removeFromRight (6);
        keyMode.setBounds (hb2.removeFromRight (150).withSizeKeepingCentre (150, 24));
        hb2.removeFromRight (12);
        how.setBounds (hb2.removeFromRight (270).withSizeKeepingCentre (270, 24));
        infoLeft = hb2.getX() + 12; infoRight = hb2.getRight() - 12;
        return;
    }
    const int kw = lk ? 100 : 80;
    auto env = c.removeFromLeft (kw * 4);
    groups.push_back ({ "RING MOD ENVELOPE (ADSR)", env });
    for (auto* k : { &attack, &decay, &sustain, &release }) k->setBounds (env.removeFromLeft (kw).reduced (2, 0));
    c.removeFromLeft (22);
    auto bl = c.removeFromLeft (kw * 3);
    groups.push_back ({ "BLEND", bl });
    for (auto* k : { &mix, &tone, &output }) k->setBounds (bl.removeFromLeft (kw).reduced (2, 0));
    c.removeFromLeft (22);
    auto hw = c.removeFromLeft (330);
    groups.push_back ({ "HOW", hw });
    how.setBounds (lk ? hw.removeFromTop (24) : hw.withTrimmedTop (4).removeFromTop (30));
    c.removeFromLeft (22);
    auto key = c.removeFromLeft (200);
    groups.push_back ({ "KEY", key });
    if (lk)
    {
        keyMode.setBounds (key.removeFromTop (24));
        key.removeFromTop (4);
        keyBox.setBounds (key.removeFromTop (22).withWidth (120));
        return;
    }
    keyMode.setBounds (key.removeFromTop (34).reduced (0, 4));
    key.removeFromTop (6);
    keyBox.setBounds (key.removeFromTop (30).withWidth (130));
}

// ---- EffectsPage --------------------------------------------------------------------------------------------------------------------
EffectsPage::EffectsPage (Context& c) : ctx (c), card (c, juce::Colour (0xff9bd85c))
{
    card.onPage = true; for (int i = 0; i < 3; ++i) { signs[(size_t) i] = std::make_unique<SoundSign> (i); addChildComponent (*signs[(size_t) i]); }
    addAndMakeVisible (strip);
    strip.showRuler = true;
    strip.editable = false;
    playButton.textSize = 12.0f;
    playButton.onClick = [this] { ctx.proc.preview (! (ctx.proc.isPreviewing() || ctx.proc.getPlayPosition() >= 0)); };
    addAndMakeVisible (playButton);
    for (int i = 0; i < 3; ++i)
    {
        chains[(size_t) i] = std::make_unique<ChainView> (ctx, [this, i]() -> Chain*
        {
            auto& s = ctx.proc.editSettings();
            return i == 0 ? &s.chainA : (i == 1 ? &s.chainB : &s.chainC);
        }, soundColours()[i]);
        auto& cv = *chains[(size_t) i];
        cv.splitterTitle = i == 0 ? "SPLITTER  SOUND A" : (i == 1 ? "SPLITTER  SOUND B" : "SPLITTER  COMBINED SOUND");
        cv.showSelection = i == 0;
        cv.plainRows = true;
        cv.onUserSelect = [this, i] { active = i; showCard(); };
        cv.onOpen = [this, i] (bool again) { active = i; openPage (! again); };
        cv.onEmptyClick = [this] { openPage (false); };
        cv.onCleared = [this] { openPage (false); };
        cv.onSelectionChanged = [this, i] { if (i == active) showCard(); };
        cv.onLayoutChanged = [this] { resized(); repaint(); };
        addAndMakeVisible (cv);
    }
    for (auto& c1 : chains) c1->siblings = { { "Sound A", chains[0].get() }, { "Sound B", chains[1].get() }, { "Combined Sound", chains[2].get() } };
    cardView.setViewedComponent (&cardHolder, false);
    cardView.setScrollBarsShown (true, false);
    cardView.setScrollBarThickness (6);
    cardHolder.addAndMakeVisible (card);
    addAndMakeVisible (cardView);
    card.onLayoutChanged = [this] { resized(); };
    for (int i = 0; i < 3; ++i) shelf.chains[(size_t) i] = chains[(size_t) i].get();
    shelf.onAway = [this] (float a) { cardView.setAlpha (a); cardView.setVisible (a > 0.001f || pageOpen()); if (a <= 0.001f && ! pageOpen()) card.show (nullptr, -1); };
    shelf.onLanded = [this] (ChainView& v) { for (int i = 0; i < 3; ++i) if (chains[(size_t) i].get() == &v) { active = i; openPage (true); } };   // V15: it floats in, and its page opens: no click more
    for (int i = 0; i < 3; ++i)
    {
        auto& n = names[(size_t) i]; auto& q = resets[(size_t) i]; auto* v = chains[(size_t) i].get(); for (auto* b : { &n, &q }) addChildComponent (*b); n.font = heading (30.0f); q.font = body (12.0f); q.just = juce::Justification::centredRight;
        n.onClick = n.onMenu = [v] { v->showListMenu(); }; q.onClick = [v] { v->clearEffects(); }; setHint (n, "Reset or paste"); setHint (q, "Takes all its effects off");
    }
    addAndMakeVisible (shelf); shelf.toBack(); cardView.addMouseListener (this, true); cardView.setVisible (! night());
}
void EffectsPage::visibilityChanged() { if (isVisible()) shelf.begin(); }
void EffectsPage::openPage (bool o)
{
    if (! night()) { showCard(); return; }
    if (open != o) { open = o; shelf.setAway (o); }
    showCard();
}
void EffectsPage::mouseUp (const juce::MouseEvent& e)
{
    if (night() && e.mods.isPopupMenu() && wasClick (e))   // V15: anywhere under the sound: what can be done with this list, or on a page with its effect
    {
        if (e.eventComponent == this) { if (e.y > stripBox.getBottom()) for (int k = 2; k >= 0; --k) if (const int i = seat (k); e.x >= columns[(size_t) i].getX() - 9 || k == 0) { chains[(size_t) i]->showListMenu(); break; } }
        else if (auto& v = *chains[(size_t) active]; open && (e.eventComponent == &card || e.eventComponent == &cardHolder || dynamic_cast<FxAnim*> (e.eventComponent) != nullptr) && v.rowBounds (v.selected) != juce::Rectangle<int>()) v.showMenuFor (v.selected);
        return;
    }
    if (! night() || ! open || ! wasClick (e) || e.mods.isPopupMenu()) return;
    if (e.eventComponent != this)   // on the effect's own page: not if it was only a near miss of one of its controls
    {
        if (e.eventComponent != &card && e.eventComponent != &cardHolder) return; const auto p = e.getEventRelativeTo (&card).getPosition();
        for (auto* c : card.getChildren()) if (c->isVisible() && c->getBounds().expanded (12).contains (p)) return;
    }
    openPage (false);
}
int EffectsPage::effectCount() const
{
    const auto& s = ctx.proc.getSettings();
    return (int) (s.chainA.effects.size() + s.chainB.effects.size() + s.chainC.effects.size());
}
void EffectsPage::select (int column, int effectIndex)
{
    active = juce::jlimit (0, 2, column);
    chains[(size_t) active]->selected = effectIndex;
    open = true; shelf.setAway (true, true); cardView.setVisible (true); cardView.setAlpha (1.0f);
    chains[(size_t) active]->rebuild();
    showCard();
}
void EffectsPage::showCard()
{
    if (night() && (chains[(size_t) active]->chain() == nullptr || chains[(size_t) active]->chain()->effects.empty()))   // nothing here: show the first sound that has effects
        for (int i = 0; i < 3; ++i) if (auto* c = chains[(size_t) i]->chain(); c != nullptr && ! c->effects.empty()) { active = i; break; }
    if (open && effectCount() == 0) { open = false; shelf.setAway (false); card.show (nullptr, -1); }   // the last one is gone: every effect again
    for (int i = 0; i < 3; ++i)
    {
        chains[(size_t) i]->showSelection = i == active && pageOpen();
        chains[(size_t) i]->repaint();
        for (auto* ch : chains[(size_t) i]->getChildren()) ch->repaint();
    }
    auto& cv = *chains[(size_t) active];
    card.colour = soundColours()[active];
    card.soundName = active == 0 ? "Sound A" : (active == 1 ? "Sound B" : (ctx.proc.getSettings().mode == 1 ? "Blended Sound" : "Combined Sound"));
    if (shown != nullptr) { card.soundIn = shown->info.beforeFx[(size_t) active]; card.soundRate = shown->sampleRate; } else card.soundIn = nullptr;
    if (pageOpen()) { cardView.setVisible (true); card.show (cv.chain(), cv.selected); }
    resized();
    repaint();
}
void EffectsPage::rebuild()
{
    for (auto& c : chains) c->rebuild();
    showCard();
}
void EffectsPage::refresh()
{
    shown = ctx.rendered;
    const auto& s = ctx.proc.getSettings();
    const int hitIdx = s.swapped ? 1 : 0;
    if (shown != nullptr && shown->audio.getNumSamples() > 0)
    {
        const bool first = strip.getViewEnd() <= 1.0;
        strip.setAudio (&shown->audio, shown->sampleRate);
        if (first) strip.showAll();
        strip.split = s.mode == 1 ? -1.0 : shown->info.stitchSample;
        strip.colour = s.mode == 1 ? paintMix (soundColours().a, soundColours().b, 0.5f) : soundColours()[hitIdx];
        strip.setMix (s.mode == 1 ? shown->info.mixB : nullptr, soundColours().a, soundColours().b);   // BLEND: coloured by what it is made of
        strip.colourAfter = s.mode == 1 ? juce::Colour() : soundColours()[1 - hitIdx];
    }
    else strip.setAudio (nullptr, 44100.0);
    const Chain* cs[] { &s.chainA, &s.chainB, &s.chainC };
    bool changed = false;
    for (int i = 0; i < 3; ++i)
    {
        chains[(size_t) i]->colour = soundColours()[i];
        const auto sig = chainSignature (cs[i]);
        if (signatures[(size_t) i] != sig) { signatures[(size_t) i] = sig; chains[(size_t) i]->rebuild(); changed = true; }
        else for (auto* cmp : chains[(size_t) i]->getChildren()) cmp->repaint();
    }
    if (s.turned() != turnedWas) { turnedWas = s.turned(); resized(); } placeHeads(); if (changed) showCard();
    else
    {
        if (shown != nullptr) { card.soundIn = shown->info.beforeFx[(size_t) active]; card.soundRate = shown->sampleRate; } else card.soundIn = nullptr;
        if (pageOpen()) card.refreshPictures();
    }
    const bool playing = ctx.proc.isPreviewing() || ctx.proc.getPlayPosition() >= 0;
    playButton.setButtonText (juce::String::fromUTF8 (playing ? "\xe2\x96\xa0 Stop" : "\xe2\x96\xb6 Preview"));
    playButton.tinted = playing;
    playButton.litColour = soundColours().c;
    repaint();
}
static constexpr float headH = 44.0f, headS = 78.0f, headL = 31.0f;   // V20: the three titles: how high, and where the word starts
void EffectsPage::paint (juce::Graphics& g)
{
    if (night())
    {
        const auto& s = ctx.proc.getSettings(); const auto W = paper(); const bool blend = s.mode == 1; auto tx = stripBox.reduced (16, 0).withTrimmedTop (4).withWidth (160);
        g.setColour (W.withAlpha (0.62f)); g.setFont (body (most (14.0f))); g.drawText (blend ? "Blended Sound" : "Combined Sound", tx.removeFromTop (juce::roundToInt (most (19.0f))), juce::Justification::centredLeft);
        g.setColour (W.withAlpha (0.45f)); g.setFont (body (most (12.0f))); if (stripBox.getHeight() > 150 && shown != nullptr && shown->audio.getNumSamples() > 0) g.drawText (juce::String (shown->info.lengthS, 2) + " s   " + juce::String::fromUTF8 ("\xc2\xb7") + "   " + juce::String (shown->info.peakDb, 1) + " dB", tx.removeFromTop (juce::roundToInt (most (17.0f))), juce::Justification::centredLeft);
        const char* roles[] { blend ? (s.blendSwapped ? "The modulator" : "The carrier") : (s.swapped ? "The body" : "The hit"), blend ? (s.blendSwapped ? "The carrier" : "The modulator") : (s.swapped ? "The hit" : "The body"), blend ? "After the blend" : "After the stitch" }; const size_t counts[] { s.chainA.effects.size(), s.chainB.effects.size(), s.chainC.effects.size() };
        for (int i = 0; i < 3; ++i)
        {
            const auto c = columns[(size_t) i].toFloat().withHeight (headH); const float nw = names[(size_t) i].idealWidth(), after = headS + nw + 12.0f, roleW = juce::GlyphArrangement::getStringWidth (body (most (14.0f)), roles[i]), roleTo = counts[i] > 0 ? (float) resets[(size_t) i].getX() : c.getRight();
            g.setColour (W.withAlpha (0.55f)); g.setFont (body (most (14.0f))); if (c.getX() + after + roleW + 4.0f < roleTo) g.drawText (roles[i], onLine (c.withTrimmedLeft (after), body (most (14.0f)), c.getY() + headL), juce::Justification::centredLeft); if (counts[i] > 0) g.drawText (juce::String ((int) counts[i]) + (counts[i] == 1 ? " effect" : " effects"), onLine (c, body (most (14.0f)), c.getY() + headL), juce::Justification::centredRight);
        }
        return;
    }
    // the combined strip
    drawCard (g, stripBox.toFloat(), juce::Colours::transparentBlack, false);
    g.setColour (dim());
    g.setFont (mono (11.0f));
    auto sb = stripBox.reduced (14, 10).removeFromLeft (150);
    g.drawText (lookId() ? (ctx.proc.getSettings().mode == 1 ? "Blended Sound" : "Combined Sound") : (ctx.proc.getSettings().mode == 1 ? "BLENDED SOUND" : "COMBINED SOUND"), sb.removeFromTop (16), juce::Justification::centredLeft);
    if (shown != nullptr) g.drawText (juce::String (shown->info.lengthS, 2) + " s  |  peak " + juce::String (shown->info.peakDb, 1) + " dB", sb.removeFromTop (16), juce::Justification::centredLeft);
    auto wb = strip.getBounds().expanded (1).toFloat();
    g.setColour (field());
    g.fillRoundedRectangle (wb, 6.0f);
    // the three columns
    const auto& s = ctx.proc.getSettings();
    const char* roles[] { s.mode == 1 ? (s.blendSwapped ? "MODULATOR" : "CARRIER") : (s.swapped ? "THE BODY" : "THE HIT"), s.mode == 1 ? (s.blendSwapped ? "CARRIER" : "MODULATOR") : (s.swapped ? "THE HIT" : "THE BODY"),
                          s.mode == 1 ? "AFTER THE BLEND" : "AFTER THE STITCH" };
    const char* names[] { "SOUND A", "SOUND B", "COMBINED SOUND" };
    const size_t counts[] { s.chainA.effects.size(), s.chainB.effects.size(), s.chainC.effects.size() };
    for (int i = 0; i < 3; ++i)
    {
        const auto col = soundColours()[i];
        auto c = columns[(size_t) i];
        drawCard (g, c.toFloat(), col, false);
        auto t = c.reduced (16, 0).withTrimmedTop (14).removeFromTop (44);
        g.setColour (dim());
        g.setFont (mono (11.0f));
        g.drawText (lookText (roles[i]), t.removeFromTop (14), juce::Justification::centredLeft);
        g.drawText (juce::String ((int) counts[i]) + (counts[i] == 1 ? " effect" : " effects"), t, juce::Justification::bottomRight);
        g.setColour (col);
        g.setFont (heading (26.0f));
        g.drawText (lookId() ? juce::String (i == 0 ? "Sound A" : (i == 1 ? "Sound B" : (s.mode == 1 ? "Blended Sound" : "Combined Sound"))) : juce::String (names[i]), t, juce::Justification::centredLeft);
        if (night()) continue;
        g.setColour (dim());
        g.setFont (mono (10.5f));
        g.drawText ("Drag to reorder  |  right-click: duplicate, remove", c.reduced (16, 8).removeFromBottom (14), juce::Justification::centredLeft);
    }
    // the editor
    if (night())   // (the editor draws itself; nothing chosen: a quiet hint)
    {
        const auto* c = chains[(size_t) active]->chain();
        if (c == nullptr || c->effects.empty())
        {
            g.setColour (paper().withAlpha (0.35f)); g.setFont (body (14.0f));
            g.drawText ("Add an effect with +", cardBox, juce::Justification::centred);
        }
        return;
    }
    drawCard (g, cardBox.toFloat(), soundColours()[active], false);
    auto eh = cardBox.reduced (16, 0).withTrimmedTop (12).removeFromTop (30);
    g.setColour (dim());
    g.setFont (mono (11.0f));
    g.drawText (lookText ("EDITING"), eh.removeFromLeft (70), juce::Justification::centredLeft);
    auto& cv = *chains[(size_t) active];
    const auto* ch = cv.chain();
    g.setColour (soundColours()[active]);
    g.setFont (heading (24.0f));
    juce::String what = lookId() ? juce::String (active == 0 ? "Sound A" : (active == 1 ? "Sound B" : (s.mode == 1 ? "Blended Sound" : "Combined Sound"))) : juce::String (names[active]);
    if (ch != nullptr && cv.selected >= 0 && cv.selected < (int) ch->effects.size()) what << juce::String::fromUTF8 (" \xc2\xb7 ") << ch->effects[(size_t) cv.selected]->type;
    else what << "  (add an effect with +)";
    g.drawText (what, eh, juce::Justification::centredLeft);
}
void EffectsPage::placeHeads()
{
    const auto& s = ctx.proc.getSettings(); const size_t counts[] { s.chainA.effects.size(), s.chainB.effects.size(), s.chainC.effects.size() };
    for (int i = 0; i < 3; ++i)
    {
        auto& n = names[(size_t) i]; auto& q = resets[(size_t) i]; const auto c = columns[(size_t) i].withHeight ((int) headH); n.font = heading (most (30.0f)); q.font = body (most (14.0f)); n.setButtonText (i == 0 ? "Sound A" : i == 1 ? "Sound B" : s.mode == 1 ? "Blended Sound" : "Combined Sound"); n.rest = soundColours()[i]; n.click = q.click = menuLit (soundColours()[i]); q.rest = paper().withAlpha (0.62f);
        n.setVisible (night()); signs[(size_t) i]->setWhich (i < 2 && ctx.proc.getSettings().turned() ? 1 - i : i); signs[(size_t) i]->colour = menuLit (soundColours()[i]); signs[(size_t) i]->setVisible (night()); signs[(size_t) i]->setBounds (c.getX(), c.getY(), 66, 44); n.setBounds (c.withY (juce::roundToInt (middleOn (n.font, (float) c.getY() + headL)) - 20).withHeight (40).withTrimmedLeft ((int) headS).withWidth ((int) std::ceil (n.idealWidth()) + 4)); const juce::String many = juce::String ((int) counts[i]) + (counts[i] == 1 ? " effect" : " effects"); const int w = (int) std::ceil (q.idealWidth()) + 6, right = c.getRight() - (int) std::ceil (juce::GlyphArrangement::getStringWidth (body (most (14.0f)), many)) - 14;
        q.setVisible (night() && counts[i] > 0); q.setBounds (right - w, juce::roundToInt (middleOn (q.font, (float) c.getY() + headL)) - 14, w, 28); n.repaint(); q.repaint();
    }
}
void EffectsPage::resized()
{
    if (night())
    {
        // V12: three areas of the same height: the sound, the chains, the effect. The splitter, the EQ and the waveshaper need more: the sound folds up for them
        // V13: with no effect's page open, every effect is there instead: the chains are as tall as they need, and the effects move down for them
        auto r = getLocalBounds(); const bool room = open && card.wantsRoom(); const int H = r.getHeight(), top = room ? 118 : (H - 12) / 3; int many = 0; for (auto& c : chains) if (auto* q = c->chain()) many = juce::jmax (many, (int) q->effects.size());
        const int rest = H - top - (room ? 6 : 8), mid = room ? 338 : open ? top : juce::jlimit (top, juce::jmax (top, rest - 250), 50 + (many + 1) * 39 + 20);   // V20 (31 Dec, 00:23): thirds: the sound, what is in the three lists, every effect; the lowest third moves down only for a long list
        stripBox = r.removeFromTop (top); auto sb = stripBox.reduced (16, 0); auto left = sb.removeFromLeft (162); playButton.textSize = most (14.0f); playButton.setBounds (left.removeFromBottom (room ? 40 : 58).removeFromTop (34).withWidth (130).translated (-4, 0)); if (onLaid) onLaid(); strip.setBounds (sb.withTrimmedTop (2).withTrimmedBottom (2)); r.removeFromTop (room ? 6 : 8);
        auto cols = r.removeFromTop (mid); const int w = (cols.getWidth() - 32 - 36) / 3; for (int i = 0; i < 3; ++i) { columns[(size_t) i] = { cols.getX() + 16 + seat (i) * (w + 18), cols.getY(), w, cols.getHeight() }; chains[(size_t) i]->setBounds (columns[(size_t) i].withTrimmedTop (48).withTrimmedBottom (2)); } placeHeads();
        shelf.setBounds (getLocalBounds()); if (! open) { shelf.place ((float) r.getY(), (float) r.getHeight()); if (cardView.isVisible() && ! cardBox.isEmpty()) return; }   // (a page on its way out stays where it was)
        r.removeFromTop (4); cardBox = r; cardView.setBounds (cardBox.reduced (16, 0).withTrimmedBottom (8)); cardView.setScrollBarsShown (false, false); card.setBounds (0, 0, cardView.getWidth(), cardView.getHeight()); cardHolder.setSize (cardView.getWidth(), cardView.getHeight());
        return;
    }
    auto r = getLocalBounds();
    stripBox = r.removeFromTop (100);
    auto sb = stripBox.reduced (14, 10);
    auto left = sb.removeFromLeft (160);
    playButton.setBounds (left.removeFromBottom (30).withWidth (110));
    strip.setBounds (sb.reduced (1));
    r.removeFromTop (12);
    // the looks: the chains get the room (more slots in view); the editor below is as tall as the effect needs
    const int editorH = night() ? 322 : lookId() ? juce::jlimit (210, r.getHeight() * 58 / 100, card.getIdealHeight() + 74) : 0;
    auto cols = r.removeFromTop (lookId() ? r.getHeight() - editorH - 12 : juce::jmax (220, r.getHeight() * 44 / 100));
    const int w = (cols.getWidth() - 24) / 3;
    for (int i = 0; i < 3; ++i)
    {
        columns[(size_t) i] = cols.removeFromLeft (w);
        cols.removeFromLeft (12);
        chains[(size_t) i]->setBounds (columns[(size_t) i].reduced (16, 0).withTrimmedTop (66).withTrimmedBottom (night() ? 4 : 28));
    }
    r.removeFromTop (12);
    cardBox = r;
    if (night())
    {
        cardView.setBounds (cardBox.reduced (16, 0).withTrimmedBottom (12));
        cardView.setScrollBarsShown (false, false);
        card.setBounds (0, 0, cardView.getWidth(), cardView.getHeight());
        cardHolder.setSize (cardView.getWidth(), cardView.getHeight());
        return;
    }
    cardView.setBounds (cardBox.reduced (16, 0).withTrimmedTop (46).withTrimmedBottom (12));
    const int cw = cardView.getWidth() - 8;
    const int ch = juce::jmax (card.getIdealHeight(), cardView.getHeight());
    card.setBounds (0, 0, cw, ch);
    cardHolder.setSize (cw, ch);
}

// ---- ExportBar -------------------------------------------------------------------------------------------------------------------------
// ---- InstrumentStrip -----------------------------------------------------------------------------------------------------------
// Poly, Mono and Legato: three small drawings of what the notes do, each with its name (V15: 1017, a light runs through them, Legato runs by like notes)
struct InstrumentStrip::VoicePick final : public juce::Component, public juce::SettableTooltipClient
{
    VoicePick() { setMouseCursor (juce::MouseCursor::PointingHandCursor); setTooltip ("POLY: every note sounds.  MONO: one note at a time, a new one restarts the sound.  LEGATO: one at a time, an overlapping note doesn't restart it, the pitch moves"); }
    std::function<void (int)> onPick; juce::Colour colour; int chosen = 0, over = -1; WordLights light { *this, 3 };
    static juce::Rectangle<float> cell (int k) { static const char* const n[] { "Poly", "Mono", "Legato" }; float x = 0.0f; for (int i = 0;; ++i) { const float w = juce::jmax (40.0f, juce::GlyphArrangement::getStringWidth (body (barWord, true), n[i]) + 2.0f); if (i == k) return { x, 0.0f, w, signHigh }; x += w + 26.0f; } }
    int which (juce::Point<float> p) const { for (int k = 2; k >= 0; --k) if (p.x >= cell (k).getX() - 14.0f) return k; return 0; }
    void mouseMove (const juce::MouseEvent& e) override { const int o = which (e.position); if (o != over) { over = o; light.over (o); repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { over = -1; light.over (-1); repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { light.press (which (e.position)); if (onPick) onPick (which (e.position)); }
    void paint (juce::Graphics& g) override
    {
        static const char* const names[] { "Poly", "Mono", "Legato" };
        for (int k = 0; k < 3; ++k) { const auto c = cell (k); drawSignWord (g, (ChoiceSign) k, c, names[k], barWord, k == chosen ? colour.brighter (0.4f) : paper().withAlpha (0.48f), menuLit (colour), wordSide (*this, c.getCentreX()), light[k]); }
    }
};
// The played note's envelope as one small drawing: drag its points (Attack, Decay and Sustain, Sustain, Release)
// Attack, Decay, Sustain, Release as a shape with points to drag (it moves the four sliders)
struct EnvShape : public juce::Component, public juce::SettableTooltipClient
{
    EnvShape (Fader& a, Fader& d, Fader& s, Fader& r) : fA (a), fD (d), fS (s), fR (r) { setTooltip ("The envelope: drag the points. Double-click a point to set it back"); }
    Fader &fA, &fD, &fS, &fR; int over = -1, held = -1; double was[2] {}; bool moved = false;
    static double part (Fader& f) { return f.valueToProportionOfLength (f.getValue()); }
    juce::Point<float> point (int k) const      // 0 start, 1 attack, 2 decay, 3 sustain ends, 4 release
    {
        const float w = (float) getWidth(), h = (float) getHeight(), b = h - 8.0f, top = 10.0f, k0 = w / 250.0f, x1 = 14.0f + 46.0f * (float) part (fA), x2 = x1 + 8.0f + 58.0f * (float) part (fD), y = b - (b - top) * (float) fS.getValue();
        return k == 0 ? juce::Point<float> (10.0f * k0, b) : k == 1 ? juce::Point<float> (x1 * k0, top) : k == 2 ? juce::Point<float> (x2 * k0, y) : k == 3 ? juce::Point<float> (168.0f * k0, y) : juce::Point<float> ((180.0f + 60.0f * (float) part (fR)) * k0, b);
    }
    int nearest (juce::Point<float> p) const { int best = 1; float d0 = 1e9f; for (int k = 4; k >= 1; --k) { const auto q = point (k); const float d = std::abs (q.x - p.x) + 0.45f * std::abs (q.y - p.y); if (d < d0) { d0 = d; best = k; } } return best; }
    void paint (juce::Graphics& g) override
    {
        g.setColour (display().interpolatedWith (gridInk(), 0.02f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 9.0f); const auto c = fA.colour, lit = c.brighter (0.4f); juce::Path l;
        const auto a = point (0), p1 = point (1), p2 = point (2), p3 = point (3), p4 = point (4); l.startNewSubPath (a); l.lineTo (p1); l.quadraticTo (p1.x + (p2.x - p1.x) * 0.25f, p2.y - (p2.y - p1.y) * 0.08f, p2.x, p2.y); l.lineTo (p3); l.quadraticTo (p3.x + (p4.x - p3.x) * 0.24f, p4.y - (p4.y - p3.y) * 0.13f, p4.x, p4.y);
        auto f = l; f.closeSubPath(); g.setColour (c.withAlpha (0.24f)); g.fillPath (f); g.setColour (lit); g.strokePath (l, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        for (int k = 1; k < 5; ++k) { const bool on = k == held || (held < 0 && k == over); const float r = on ? 5.2f : 4.0f; g.setColour (on ? lit : paper()); g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (point (k))); }
    }
    void mouseMove (const juce::MouseEvent& e) override { const int o = nearest (e.position); if (o != over) { over = o; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    Fader* across (int k) const { return k == 1 ? &fA : k == 2 ? &fD : k == 4 ? &fR : nullptr; }
    void mouseDown (const juce::MouseEvent& e) override { held = nearest (e.position); if (auto* f = across (held)) was[0] = part (*f); was[1] = fS.getValue(); for (auto* f : { across (held), &fS }) if (f != nullptr) f->heldForTests = true; repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const double k0 = getWidth() / 250.0, fine = e.mods.isShiftDown() ? 0.2 : 1.0, px = held == 1 ? 46.0 : held == 2 ? 58.0 : 60.0;
        if (auto* f = across (held)) f->setValue (f->proportionOfLengthToValue (juce::jlimit (0.0, 1.0, was[0] + fine * e.getDistanceFromDragStartX() / (px * k0))), juce::sendNotificationSync);
        if (held == 2 || held == 3) fS.setValue (juce::jlimit (0.0, 1.0, was[1] - fine * e.getDistanceFromDragStartY() / (double) (getHeight() - 18)), juce::sendNotificationSync);
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { letGo(); }
    void letGo() { for (auto* f : { &fA, &fD, &fS, &fR }) f->heldForTests = false; held = -1; repaint(); }
    void mouseDoubleClick (const juce::MouseEvent& e) override { const int k = nearest (e.position); letGo(); if (auto* f = across (k)) f->go (f->defaultValue); if (k == 2 || k == 3) fS.go (fS.defaultValue); repaint(); }
};
// V20 (30 Dec, 23:33: "a similar format ... where it has like Sound A, Sound B, Stitch"): the three names on the left, as in Advanced; the chosen one's envelope beside them
struct InstrumentStrip::Names final : public juce::Component
{
    Names() { grow.jump (1.0f); lights.area = [this] { return getLocalBounds(); }; }
    static constexpr float small = 22.0f, large = 34.0f; int chosen = 0, before = -1, over = -1; float from[3] { large, small, small }; juce::Rectangle<float> boxFrom; Ease grow { [this] { repaint(); }, 0.36f }; WordLights lights { *this, 3 }; std::function<void (int)> onPick; std::function<juce::String (int)> nameOf; std::function<juce::Colour (int)> own;
    float swing() const { return 1.0f - std::pow (1.0f - juce::jlimit (0.0f, 1.0f, grow.value), 3.0f); } float size (int i) const { return from[i] + ((i == chosen ? large : small) - from[i]) * swing(); } static float line (int i) { return 29.0f + 30.0f * (float) i; }
    juce::Rectangle<float> word (int i) const { return { 34.0f, line (i) - 22.0f, (float) getWidth() - 40.0f, 30.0f }; }
    juce::Rectangle<float> box (int i) const { const float s = size (i), w = juce::GlyphArrangement::getStringWidth (light (s), nameOf (i)); return juce::Rectangle<float> (w + 26.0f, s + 5.0f).withCentre ({ 34.0f + w * 0.5f, line (i) - s * 0.29f }); }
    juce::Rectangle<float> corner() const { const auto to = box (chosen); if (boxFrom.isEmpty() || grow.value >= 1.0f) return to; const float q = swing(); auto m = [q] (float a, float b) { return a + (b - a) * q; }; return { m (boxFrom.getX(), to.getX()), m (boxFrom.getY(), to.getY()), m (boxFrom.getWidth(), to.getWidth()), m (boxFrom.getHeight(), to.getHeight()) }; }
    void choose (int i) { if (i == chosen) return; boxFrom = corner(); before = chosen; const float now[] { size (0), size (1), size (2) }; for (int j = 0; j < 3; ++j) from[j] = now[j]; chosen = i; grow.jump (0.0f); grow.to (1.0f); }
    void paint (juce::Graphics& g) override
    {
        const float q = grow.value >= 1.0f ? 1.0f : swing(); for (int i = 0; i < 3; ++i) { const float on = i == chosen ? q : i == before ? 1.0f - q : 0.0f; const auto f = light (size (i)); const auto c = menuLit (own (i)); drawLitWord (g, onLine (word (i), f, line (i)), nameOf (i), f, juce::Justification::centredLeft, paper().withAlpha (0.5f).interpolatedWith (c, on), c, wordSide (*this, word (i).getCentreX()), lights[i]); }
        if (framesOn()) drawCorners (g, corner(), menuLit (own (juce::jmax (0, before))).interpolatedWith (menuLit (own (chosen)), before < 0 ? 1.0f : q)); g.setColour (gridInk().withAlpha (0.08f)); g.fillRect (getWidth() - 1, 14, 1, 106);
    }
    int at (juce::Point<float> p) const { for (int i = 0; i < 3; ++i) if (word (i).contains (p)) return i; return -1; }
    void mouseMove (const juce::MouseEvent& e) override { const int o = at (e.position); setMouseCursor (o >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); if (o != over) { over = o; lights.over (o); } }
    void mouseExit (const juce::MouseEvent&) override { over = -1; lights.over (-1); } void mouseDown (const juce::MouseEvent& e) override { if (const int o = at (e.position); o >= 0) { lights.press (o); if (onPick) onPick (o); } }
};
// Auto tuning, As loaded and the key
struct InstrumentStrip::KeySign final : public juce::Component, public juce::SettableTooltipClient
{
    explicit KeySign (InstrumentStrip& o) : owner (o) { setMouseCursor (juce::MouseCursor::PointingHandCursor); setTooltip ("The key both sounds are tuned to"); } InstrumentStrip& owner; WordLights light { *this }; void mouseEnter (const juce::MouseEvent&) override { light.over (0); } void mouseExit (const juce::MouseEvent&) override { light.over (-1); } void mouseDown (const juce::MouseEvent&) override { if (owner.keyBox.isEnabled()) owner.keyBox.showPopup(); }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat(); const bool on = owner.keyBox.isEnabled(); const auto c = soundColours().c, ink = on ? c.brighter (0.4f) : paper().withAlpha (0.30f); const auto f = body (30.0f, true); const juce::String n (noteNames12[juce::jlimit (0, 11, owner.keyBox.getSelectedItemIndex())]); const float w = juce::GlyphArrangement::getStringWidth (f, n), x = r.getCentreX() - 0.5f * (w + 15.0f);
        g.setFont (f); g.setColour (ink); g.drawText (n, onLine ({ x, 0, w + 4.0f, 10 }, f, signAt + 10.0f), juce::Justification::centredLeft, false); juce::Path p; p.startNewSubPath (x + w + 6.0f, signAt - 2.0f); p.lineTo (x + w + 11.0f, signAt + 3.0f); p.lineTo (x + w + 16.0f, signAt - 2.0f); g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const auto wf = body (barWord, true); drawLitWord (g, onLine (r, wf, r.getBottom() - signFoot), "Key", wf, juce::Justification::centred, ink, menuLit (c), wordSide (*this, r.getCentreX()), light[0]);
    }
};
// a small arrow that opens something
struct InstrumentStrip::Caret final : public juce::Button
{
    explicit Caret (const juce::String& tip) : juce::Button ("") { setTooltip (tip); setMouseCursor (juce::MouseCursor::PointingHandCursor); } Ease open { [this] { repaint(); }, 0.22f };
    void paintButton (juce::Graphics& g, bool over, bool) override { const auto c = getLocalBounds().toFloat().getCentre(); const float q = open.shaped(); juce::Path p; p.startNewSubPath (-6.0f, -3.0f); p.lineTo (0.0f, 3.0f); p.lineTo (6.0f, -3.0f); g.setColour (paper().withAlpha (over ? 1.0f : 0.70f).interpolatedWith (soundColours().c.brighter (0.4f), q)); g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::rotation (juce::MathConstants<float>::pi * q).translated (c)); }
};
struct InstrumentStrip::Drop final : public juce::Component
{
    std::vector<float> lines, rules; void paint (juce::Graphics& g) override { const auto r = getLocalBounds().toFloat().reduced (0.5f); g.setColour (juce::Colour (0xff0d0c11)); g.fillRoundedRectangle (r, 14.0f); g.setColour (paper().withAlpha (0.13f)); g.drawRoundedRectangle (r, 14.0f, 1.0f); g.setColour (gridInk().withAlpha (0.10f)); for (float x : rules) g.fillRect (x, 22.0f, 1.0f, (float) getHeight() - 44.0f); }
};
// a sound's own envelope: the same four values and the same drawing as the played note's
struct InstrumentStrip::Own
{
    Fader a { "Attack", [] (double v) { return msText (v); } }, d { "Decay", [] (double v) { return msText (v); } }, s { "Sustain", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; } }, r { "Release", [] (double v) { return msText (v); } }; EnvShape shape { a, d, s, r }; std::array<Fader*, 4> all { &a, &d, &s, &r };
};
struct InstrumentStrip::EnvDraw final : public EnvShape { explicit EnvDraw (InstrumentStrip& o) : EnvShape (o.fA, o.fD, o.fS, o.fR) { setTooltip ("The played note's envelope: drag the points. Double-click a point to set it back"); } };
// V15: a sign with its word that can be clicked: Glide, MPE, Pitch bend (no box behind it)
struct InstrumentStrip::SignButton final : public juce::Button
{
    bool plain = false; SignButton (const juce::String& word, ChoiceSign s, const juce::String& tip) : juce::Button (word), sign (s) { setMouseCursor (juce::MouseCursor::PointingHandCursor); setTooltip (tip); }
    ChoiceSign sign; bool on = false; juce::Colour colour; WordLights light { *this };
    void buttonStateChanged() override { light.over (isOver() || isDown() ? 0 : -1); } void clicked() override { light.press (0); }
    int ideal() const { return (int) std::ceil (juce::jmax (40.0f, juce::GlyphArrangement::getStringWidth (body (barWord, true), getButtonText()) + 2.0f)); }
    void paintButton (juce::Graphics& g, bool, bool) override { const auto r = getLocalBounds().toFloat(); if (plain) { drawLitWord (g, r, getButtonText(), body (more (16.0f), true), juce::Justification::centredLeft, on ? colour.brighter (0.4f) : paper().withAlpha (0.48f), menuLit (colour), wordSide (*this, r.getCentreX()), light[0]); return; } drawSignWord (g, sign, r, getButtonText(), barWord, on ? colour.brighter (0.4f) : paper().withAlpha (0.48f), menuLit (colour), wordSide (*this, r.getCentreX()), light[0]); }
};
// ---- V12, Advanced: one strip under the combined sound. Three words on the left (Sound A, Sound B, Stitch or Blended) and what belongs to
// the chosen one on the right. The sliders move the cards' and the panel's own controls, so everything works exactly as it did ----
struct AdvancedStrip::Dot final : public juce::Button
{
    Dot (const juce::String& word, std::function<bool()> is, std::function<void()> flip) : juce::Button (word), on (std::move (is)) { onClick = [this, flip] { flip(); repaint(); }; setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    std::function<bool()> on; juce::Colour colour; WordLights light { *this }; void buttonStateChanged() override { light.over (isOver() || isDown() ? 0 : -1); } void clicked() override { light.press (0); }
    // V20 (30 Dec, 16:05: "a little bit larger, better icons to show that they're a button"): every one has its own small picture of what it does, and the picture shows whether it does it
    static constexpr float signW = 42.0f, signH = 25.0f; float words() const { return more (17.0f); } Ease state { [this] { repaint(); }, 0.34f }; float wordW() const { return juce::GlyphArrangement::getStringWidth (body (words(), true), getButtonText()); } int ideal() const { return (int) std::ceil (signW + 11.0f + wordW() + 6.0f); }
    // t: 0 off, 1 on; between the two it is on its way
    void sign (juce::Graphics& g, juce::Rectangle<float> r, float t, juce::Colour ink) const
    {
        const auto n = getButtonText(); const float cy = r.getCentreY(), w = r.getWidth(), h = r.getHeight(), a = h * .42f; const auto quiet = ink.withMultipliedAlpha (0.45f); const juce::PathStrokeType st (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), thin (1.2f); auto mix = [t] (float p, float q) { return p + (q - p) * t; };
        auto wave = [&] (float x0, float x1, float turns, float from, float high) { juce::Path p; for (int k = 0; k <= 40; ++k) { const float u = (float) k / 40.0f, x = x0 + (x1 - x0) * u, y = cy - high * std::sin (juce::MathConstants<float>::twoPi * (turns * u + from)); if (k == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); } return p; };
        g.setColour (ink);
        if (n == "Match levels")        // the smaller one comes up to the other
        {
const float bw = 6.0f, high = 19.0f, foot = cy + 10.5f, c0 = r.getX() + w * .5f, h1 = high * mix (.42f, 1.0f); g.fillRoundedRectangle (c0 - 7.0f - bw * .5f, foot - h1, bw, h1, 1.8f); g.fillRoundedRectangle (c0 + 7.0f - bw * .5f, foot - high, bw, high, 1.8f); g.setColour (ink.withMultipliedAlpha (0.35f + 0.45f * t)); for (float x = -14.0f; x < 13.0f; x += 7.0f) g.fillRoundedRectangle (c0 + x + 1.2f, foot - high - 4.6f, 4.4f, 1.8f, 0.9f);   // (31 Dec, 01:44: the same sign as Match in the bar)
        }
        else if (n == "Align phase")    // the second wave slides until it lies on the first
        {
            if (t < 1.0f) { g.setColour (ink.withMultipliedAlpha (0.60f)); g.strokePath (wave (r.getX(), r.getRight(), 1.5f, 0.30f * (1.0f - t), a), st); } g.setColour (ink); g.strokePath (wave (r.getX(), r.getRight(), 1.5f, 0.0f, a), juce::PathStrokeType (mix (2.0f, 3.0f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        else if (n == "Snap to zero")   // the cut jumps to where the wave crosses zero
        {
            g.setColour (quiet); g.fillRect (r.getX(), cy - .6f, w, 1.2f); g.setColour (ink); g.strokePath (wave (r.getX(), r.getRight(), 1.0f, 0.0f, a), st); const float x = r.getX() + w * mix (.30f, .5f), d = 9.0f * juce::jlimit (0.0f, 1.0f, (t - .55f) / .45f); g.fillRect (x - .9f, r.getY() - 1.0f, 1.8f, h + 2.0f); if (d > 0.5f) g.fillEllipse (juce::Rectangle<float> (d, d).withCentre ({ x, cy }));
        }
        else if (n == "Loop")           // the line runs round once and closes
        {
            const auto b = r.reduced (4.0f, 3.0f); const float q = b.getHeight() * .5f; juce::Path p; p.startNewSubPath (b.getCentreX() + 5.0f, b.getY()); p.lineTo (b.getRight() - q, b.getY()); p.addCentredArc (b.getRight() - q, cy, q, q, 0, 0, juce::MathConstants<float>::pi); p.lineTo (b.getX() + q, b.getBottom()); p.addCentredArc (b.getX() + q, cy, q, q, 0, juce::MathConstants<float>::pi, juce::MathConstants<float>::twoPi); p.lineTo (b.getCentreX() - 6.0f, b.getY());
            g.strokePath (p, st); juce::Path k; k.startNewSubPath (b.getCentreX() - 10.0f, b.getY() - 4.5f); k.lineTo (b.getCentreX() - 4.5f, b.getY()); k.lineTo (b.getCentreX() - 10.0f, b.getY() + 4.5f); g.strokePath (k, st); if (t > 0.0f && t < 1.0f) { const auto at = p.getPointAlongPath (p.getLength() * t); g.setColour (juce::Colours::white); g.fillEllipse (juce::Rectangle<float> (7, 7).withCentre (at)); }
        }
        else                            // its points come out
        {
            juce::Path p; p.startNewSubPath (r.getX() + 1.0f, r.getBottom()); p.lineTo (r.getX() + w * .20f, r.getY() + 1.0f); p.quadraticTo (r.getX() + w * .28f, cy - 1.0f, r.getX() + w * .42f, cy); p.lineTo (r.getX() + w * .68f, cy); p.quadraticTo (r.getX() + w * .78f, r.getBottom() - 1.0f, r.getRight(), r.getBottom()); g.strokePath (p, st);
            if (t > 0.05f) for (const auto q : { juce::Point<float> (r.getX() + w * .20f, r.getY() + 1.0f), juce::Point<float> (r.getX() + w * .68f, cy) }) g.fillEllipse (juce::Rectangle<float> (7.0f * t, 7.0f * t).withCentre (q));
        }
    }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const float goal = on() ? 1.0f : 0.0f; if (first) { first = false; state.jump (goal); } else state.to (goal); const float t = state.shaped();
        const auto ink = paper().withAlpha (over ? 0.75f : 0.48f).interpolatedWith (colour.brighter (0.4f), t); const auto r = getLocalBounds().toFloat(); const auto f = body (words(), true); const float line = r.getCentreY() + words() * 0.3f;
        sign (g, juce::Rectangle<float> (signW, signH).withCentre ({ r.getX() + signW * .5f + 1.0f, r.getCentreY() }), t, ink);
        const auto at = onLine (r.withTrimmedLeft (signW + 11.0f).withWidth (wordW() + 4.0f), f, line); drawLitWord (g, at, getButtonText(), f, juce::Justification::centredLeft, ink, menuLit (colour), wordSide (*this, at.getCentreX()), light[0]);
    }
    bool first = true;
};
AdvancedStrip::~AdvancedStrip() = default;
AdvancedStrip::AdvancedStrip (Context& c, SoundPanel& a, SoundPanel& b, CombinedPanel* stitch, BlendPanel* blended) : ctx (c), cards { &a, &b }, together (stitch), blend (blended)
{
    addChildComponent (link); setHint (link, "Both sounds together"); link.onClick = [this] { const int i = cards[juce::jlimit (0, 1, chosen)]->soundIndex(); ctx.edit ([i] (Settings& s) { s.widthLinked = ! s.widthLinked; if (s.widthLinked) (i == 0 ? s.widthB : s.widthA) = i == 0 ? s.widthA : s.widthB; }); if (ctx.refresh) ctx.refresh(); refresh(); };
    const bool bl = blend != nullptr; in.jump (1.0f); grow.jump (1.0f); lights.area = [this] { return word (0).getUnion (word (2)); };
    auto mirror = [this] (int page, ArcKnob& k, const char* name)
    {
        auto f = std::make_unique<Fader> (name, k.format); f->setNormalisableRange (k.getNormalisableRange()); f->textSize = 18.0f; f->valueSize = 16.0f; f->defaultValue = k.defaultValue; f->setTooltip (k.getTooltip()); auto* kp = &k; auto* fp = f.get();
        f->onValueChange = [kp, fp] { kp->setValue (fp->getValue(), juce::sendNotificationSync); }; f->onDragStart = [kp] { kp->heldForTests = true; if (kp->onDragStart) kp->onDragStart(); }; f->onDragEnd = [kp] { kp->heldForTests = false; if (kp->onDragEnd) kp->onDragEnd(); };
        f->onReset = [this, kp, fp] { if (kp->onReset) kp->onReset(); else kp->setValue (kp->defaultValue, juce::sendNotificationSync); fp->place (kp->getValue()); refresh(); };
        addChildComponent (*f); sliders.push_back ({ std::move (f), &k, page });
    };
    for (int i = 0; i < 2; ++i)
    {
        auto& s = *cards[i];
        if (bl) { mirror (i, s.k1, "Start"); mirror (i, s.k2, "Length"); mirror (i, s.k3, "Pitch"); mirror (i, s.attack, "Dry"); mirror (i, s.width, "Width"); }
        else { if (i == 0) { mirror (i, s.startKnob, "Start"); mirror (i, s.k1, "Keep"); mirror (i, s.k2, "Fade"); } else { mirror (i, s.k1, "Start"); mirror (i, s.k2, "Length"); } mirror (i, s.k3, "Pitch"); mirror (i, s.attack, "Hit rise"); mirror (i, s.release, "Hit ends"); mirror (i, s.sensitivity, "Sense"); mirror (i, s.width, "Width"); }
    }
    auto dot = [this] (const char* word, const char* tip, std::function<bool()> is, std::function<void()> flip) { auto d = std::make_unique<Dot> (word, std::move (is), std::move (flip)); d->setTooltip (tip); addChildComponent (*d); dots.push_back (std::move (d)); };
    if (bl)
    {
        for (auto [k, n] : { std::pair<ArcKnob*, const char*> { &blend->attack, "Attack" }, { &blend->decay, "Decay" }, { &blend->sustain, "Sustain" }, { &blend->release, "Release" }, { &blend->tone, "Tone" } }) mirror (2, *k, n);
        auto at = [this] (size_t i) -> Fader& { return *sliders[sliders.size() - 5 + i].fader; }; shape = std::make_unique<EnvShape> (at (0), at (1), at (2), at (3)); addChildComponent (*shape);
        dot ("Envelope", "Show the envelope on the blended sound: its points can be dragged there too", [this] { return blend->showEnvelope; }, [this] { blend->envButton.onClick(); });
    }
    else
    {
        mirror (2, together->xfade, "Crossfade");
        auto share = [this] (Fader& f, const char* tip, int Settings::* from, float Settings::* part)
        {
            f.setRange (0.0, 1.0, 0.01); f.defaultValue = 0.0; f.textSize = 18.0f; f.valueSize = 16.0f; f.middleMark = true; f.leftEnd = "A"; f.rightEnd = "B"; f.setTooltip (tip); addChildComponent (f);
            f.onValueChange = [this, &f, from, part] { const float v = (float) f.getValue(); ctx.edit ([v, from, part] (Settings& s) { s.*from = v <= 0.0f ? 0 : v >= 1.0f ? 1 : 2; if (v > 0.0f && v < 1.0f) s.*part = v; }); };
        };
        share (low, "Everything below 120 Hz during the hit: from A, from B, or both", &Settings::subFrom, &Settings::subMix); share (mids, "120 Hz to 1.5 kHz during the hit: from A, from B, or both", &Settings::midFrom, &Settings::midMix);
        dot ("Match levels", "Level A and B to each other at the seam", [this] { return ctx.proc.getSettings().autoMatch; }, [this] { ctx.edit ([] (Settings& s) { s.autoMatch = ! s.autoMatch; }); });
        dot ("Align phase", "Slide B so its wave lines up with A's at the seam", [this] { return ctx.proc.getSettings().phaseAlign; }, [this] { ctx.edit ([] (Settings& s) { s.phaseAlign = ! s.phaseAlign; }); });
        dot ("Snap to zero", "Cuts and selections land where the wave crosses zero (hold " SS_ALT " to place them freely)", [this] { return ctx.proc.getSettings().snapZero; }, [this] { ctx.edit ([] (Settings& s) { s.snapZero = ! s.snapZero; }); });
    }
    dot ("Loop", "Play it round and round", [this] { return ctx.proc.loop.load(); }, [this] { ctx.proc.loop = ! ctx.proc.loop.load(); if (ctx.refresh) ctx.refresh(); });
}
// V15 (395 and 396 together): thin letters, the chosen one grows, the others make room. V17 (1527): the corner box round it slides along
float AdvancedStrip::size (int i) const { return wordFrom[i] + ((i == chosen ? wordLarge : wordSmall) - wordFrom[i]) * swing(); }
float AdvancedStrip::swing() const { const float t = grow.value; return 1.0f - std::pow (1.0f - juce::jlimit (0.0f, 1.0f, t), 3.0f); }
// V20 (16:49): the three words stand on the lines of the sliders beside them: the first on the upper row's names, the last on the lower row's (in Stitch: on the names, the numbers and the switches)
static constexpr float stripUp = 29.0f, stripRow = 61.0f, stripTrack = 17.0f; static constexpr float stitchLines[] { stripUp, 74.0f, 113.0f };
float AdvancedStrip::lineOf (int i) const { auto at = [this, i] (int page) { return page == 2 && blend == nullptr ? stitchLines[i] : stripUp + stripRow * 0.5f * (float) i; }; const float to = at (chosen); return before < 0 ? to : at (before) + (to - at (before)) * swing(); }
juce::Rectangle<int> AdvancedStrip::word (int i) const { return juce::Rectangle<float> (26.0f, lineOf (i) - 22.0f, (float) wordsEnd - 32.0f, 30.0f).toNearestInt(); }
juce::String AdvancedStrip::nameOf (int i) const { return i == 2 ? (blend != nullptr ? "Blended" : "Stitch") : cards[i]->soundIndex() == 0 ? "Sound A" : "Sound B"; }
juce::Rectangle<float> AdvancedStrip::boxOf (int i) const { const float s = size (i), w = juce::GlyphArrangement::getStringWidth (light (s), nameOf (i)); return juce::Rectangle<float> (w + 26.0f, s * 1.0f + 4.0f).withCentre ({ 34.0f + w * 0.5f, lineOf (i) - s * 0.29f }); }
juce::Rectangle<float> AdvancedStrip::cornerBox() const { const auto to = boxOf (chosen); if (boxFrom.isEmpty() || grow.value >= 1.0f) return to; const float q = swing(); auto m = [q] (float a, float b) { return a + (b - a) * q; }; return { m (boxFrom.getX(), to.getX()), m (boxFrom.getY(), to.getY()), m (boxFrom.getWidth(), to.getWidth()), m (boxFrom.getHeight(), to.getHeight()) }; }
void AdvancedStrip::choose (int i)
{
    if (i == chosen) return; boxFrom = cornerBox(); before = chosen; const float now[] { size (0), size (1), size (2) }; for (int j = 0; j < 3; ++j) wordFrom[j] = now[j]; chosen = i; grow.jump (0.0f); grow.to (1.0f); in.jump (0.0f); in.to (1.0f); resized(); refresh(); repaint();
}
void AdvancedStrip::refresh()
{
    if (! isVisible()) return; const auto& s = ctx.proc.getSettings(); const auto C = soundColours();
    for (auto& m : sliders)
    {
        auto& f = *m.fader; f.colour = m.page < 2 ? C[cards[m.page]->soundIndex()] : C.c; f.setEnabled (m.page == 2 || ctx.proc.getSound (cards[m.page]->soundIndex()).loaded());
        if (! f.isMouseButtonDown() && ! f.heldForTests) { const double was = f.drawnAt(); if (f.getNormalisableRange().end != m.knob->getNormalisableRange().end) { f.setNormalisableRange (m.knob->getNormalisableRange()); f.defaultValue = m.knob->defaultValue; } f.place (m.knob->getValue(), was); } if (m.page < 2 && m.knob == &cards[m.page]->width) { const bool two = s.widthLinked; f.from = two ? C.a : juce::Colour(); f.to = two ? C.b : juce::Colour(); f.setName (two ? "Width A + B" : "Width"); if (m.page == chosen) { const float ww = juce::GlyphArrangement::getStringWidth (body (f.textSize), f.getName()); link.on = s.widthLinked; link.colour = C.c; const float nx = (float) f.getBounds().getCentreX() - 0.5f * (ww + 14.0f + juce::GlyphArrangement::getStringWidth (body (f.valueSize, true), f.format (f.getValue()))) - 21.0f; link.setBounds (juce::Rectangle<int> (30, 26).withCentre ({ (int) nx, f.getY() + (int) (f.lines.name - f.textSize * 0.29f) })); link.toFront (false); link.repaint(); } } f.repaint();
    }
    auto share = [&] (Fader& f, int from, float part) { f.from = f.leftColour = C.a; f.to = f.rightColour = C.b; f.colour = C.c; f.place (from == 0 ? 0.0 : from == 1 ? 1.0 : (double) part); f.repaint(); }; if (blend == nullptr) { share (low, s.subFrom, s.subMix); share (mids, s.midFrom, s.midMix); }
    for (auto& d : dots) { d->colour = C.c; d->repaint(); } if (shape != nullptr) shape->repaint(); repaint();
}
void AdvancedStrip::resized()
{
    const int h = 62, top = 0, line = (int) stripRow;   // (V20: names as large as Soft clip and more, their numbers with them)
    for (auto& m : sliders) { auto& f = *m.fader; f.textSize = more (18.0f); f.valueSize = more (16.0f); f.lines = { stripUp, stripUp + stripTrack, 0.0f }; f.together = true; } for (auto* f : { &low, &mids }) { f->textSize = more (18.0f); f->valueSize = more (16.0f); f->under = false; f->centred = f->together = true; f->lines = { stripUp, stripUp + stripTrack, 0.0f }; }   // (1827: the name and its number together, in the middle over the line)
    std::vector<Fader*> fs; for (auto& m : sliders) { m.fader->setVisible (m.page == chosen); if (m.page == chosen) fs.push_back (m.fader.get()); }
    auto place = [&] (juce::Component& c, float x, int yy, float w, int high = 62) { c.setVisible (true); c.setBounds (juce::roundToInt (x), yy, juce::roundToInt (w), high); }; const bool last = chosen == 2, bl = blend != nullptr; const float x0 = (float) wordsEnd + 32.0f, w0 = (float) getWidth() - 34.0f - x0; const int first = wordsEnd + 24; juce::ignoreUnused (h);
    link.setVisible (! last); for (juce::Component* c : { (juce::Component*) &low, (juce::Component*) &mids }) c->setVisible (last && ! bl); for (auto& d : dots) d->setVisible (last); if (shape != nullptr) shape->setVisible (last);
    auto onDot = [] (float l) { return juce::roundToInt (l - more (17.0f) * 0.3f) - 21; };   // (a switch 42 high whose word stands on this line)
    if (! last) { const int per = bl ? 3 : 4; const float gap = bl ? 50.0f : 40.0f, w = (w0 - gap * (float) (per - 1)) / (float) per; for (size_t i = 0; i < fs.size(); ++i) place (*fs[i], x0 + (w + gap) * (float) (i % (size_t) per), top + line * (int) (i / (size_t) per), w); }
    else if (bl)
    {
        int dw = 0; for (auto& d : dots) dw = juce::jmax (dw, d->ideal()); const float dx = (float) getWidth() - 26.0f - (float) dw, sx = (float) first, sw = 270.0f, fx = sx + sw + 34.0f, gap = 30.0f, w = (dx - 34.0f - fx - 2.0f * gap) / 3.0f;
        shape->setBounds ((int) sx, 12, (int) sw, 106); for (size_t i = 0; i < fs.size(); ++i) place (*fs[i], fx + (w + gap) * (float) (i % 3), top + line * (int) (i / 3), w); for (size_t i = 0; i < dots.size(); ++i) dots[i]->setBounds ((int) dx, onDot (stripUp + stripRow * (float) i), dots[i]->ideal(), 42);
    }
    else
    {
        const float w = (w0 - 130.0f) / 3.0f; place (*fs[0], x0, top, w, 84); place (low, x0 + w + 65.0f, top, w, 84); place (mids, x0 + (w + 65.0f) * 2.0f, top, w, 84);
        float all = 0.0f; for (auto& d : dots) all += (float) d->ideal(); const float room = juce::jmin (70.0f, (w0 - all) / (float) (dots.size() - 1)); float x = x0 - 2.0f; for (auto& d : dots) { d->setBounds (juce::roundToInt (x), onDot (stitchLines[2]), d->ideal(), 42); x += (float) d->ideal() + room; }
    }
    fade();
}
void AdvancedStrip::fade() { const float a = in.shaped(); for (auto* c : getChildren()) c->setAlpha (a); }
void AdvancedStrip::paint (juce::Graphics& g)
{
    const auto C = soundColours(); auto own = [&] (int i) { return menuLit (i < 2 ? C[cards[i]->soundIndex()] : C.c); }; const float q = grow.value >= 1.0f ? 1.0f : swing(), rest = 0.5f;
    for (int i = 0; i < 3; ++i) { const float on = i == chosen ? q : i == before ? 1.0f - q : 0.0f; if (i == chosen) { g.setColour (paper().withAlpha (rest).interpolatedWith (own (i), on)); g.setFont (light (size (i))); g.drawText (nameOf (i), onLine (word (i).withTrimmedLeft (8).toFloat(), light (size (i)), lineOf (i)), juce::Justification::centredLeft, false); continue; } drawLitWord (g, onLine (word (i).withTrimmedLeft (8).toFloat(), light (size (i)), lineOf (i)), nameOf (i), light (size (i)), juce::Justification::centredLeft, paper().withAlpha (rest).interpolatedWith (own (i), on), own (i), wordSide (*this, (float) word (i).getCentreX()), lights[i]); }
    if (framesOn()) drawCorners (g, cornerBox(), own (juce::jmax (0, before)).interpolatedWith (own (chosen), before < 0 ? 1.0f : q));
    g.setColour (gridInk().withAlpha (0.08f)); g.fillRect (wordsEnd, 20, 1, 98);
}
void AdvancedStrip::mouseMove (const juce::MouseEvent& e) { int o = -1; for (int i = 0; i < 3; ++i) if (word (i).contains (e.getPosition())) o = i; setMouseCursor (o >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); if (o != over) { over = o; lights.over (o); } }
void AdvancedStrip::mouseExit (const juce::MouseEvent&) { if (over >= 0) { over = -1; lights.over (-1); } }
void AdvancedStrip::mouseDown (const juce::MouseEvent& e) { for (int i = 0; i < 3; ++i) if (word (i).contains (e.getPosition())) { lights.press (i); choose (i); } }
juce::Component* AdvancedStrip::controlForTests (const juce::String& name) { for (auto& m : sliders) if (m.page == chosen && m.fader->getName() == name) return m.fader.get(); if (name == "Low end") return &low; if (name == "Mids") return &mids; for (auto& d : dots) if (d->getButtonText() == name) return d.get(); return name == "Shape" ? shape.get() : nullptr; }
InstrumentStrip::~InstrumentStrip() = default;
juce::Button& InstrumentStrip::glideForTests() { return *glideButton; } juce::Component& InstrumentStrip::voicePickForTests() { return *voicePick; } juce::Component& InstrumentStrip::envelopeForTests() { return *envDraw; } juce::Button& InstrumentStrip::mpeForTests() { return *mpeButton; } juce::Point<float> InstrumentStrip::envelopePointForTests (int k) const { return envDraw->point (k); }
InstrumentStrip::InstrumentStrip (Context& c, SoundPanel& a, SoundPanel& b) : ctx (c), cards { &a, &b },
    ampA ("ATTACK", [] (double v) { return msText (v); }), ampD ("DECAY", [] (double v) { return msText (v); }),
    ampS ("SUSTAIN", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }), ampR ("RELEASE", [] (double v) { return msText (v); }),
    glide ("TIME", [] (double v) { return v < 0.5 ? juce::String ("off") : msText (v); }),
    bend ("BEND RANGE", [] (double v) { return juce::String::fromUTF8 ("\xc2\xb1") + juce::String (juce::roundToInt (v)) + " st"; }),
    mpeRange ("PITCH BEND", [] (double v) { return juce::String (juce::roundToInt (v)) + " st"; }),
    fA ("ATTACK", [] (double v) { return msText (v); }), fD ("DECAY", [] (double v) { return msText (v); }), fS ("SUSTAIN", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }), fR ("RELEASE", [] (double v) { return msText (v); }),
    fGlide ("TIME", [] (double v) { return v < 0.5 ? juce::String ("off") : msText (v); }),
    fBend ("ALL NOTES", [] (double v) { return juce::String::fromUTF8 ("\xc2\xb1") + juce::String (juce::roundToInt (v)) + " st"; }), fMpe ("EACH NOTE", [] (double v) { return juce::String (juce::roundToInt (v)) + " st"; })
{
    auto fader = [this] (Fader& f, double lo, double hi, double mid, double def, double step, std::function<void (Settings&, float)> set, const juce::String& tip)
    {
        f.setRange (lo, hi, step);
        if (mid > 0) f.setSkewFactorFromMidPoint (mid);
        f.defaultValue = def; f.capScale = 0.75f; f.textSize = 10.5f; f.setTooltip (tip);
        f.onValueChange = [this, &f, set] { const float v = (float) f.getValue(); ctx.edit ([set, v] (Settings& s) { set (s, v); }); };
        addChildComponent (f);
    };
    fader (fA, 0.0, 2000.0, 60.0, 0.0, 0.01, [] (Settings& s, float v) { s.amp.a = v; }, "How fast a played note comes in");
    fader (fD, 0.0, 4000.0, 400.0, 0.0, 0.01, [] (Settings& s, float v) { s.amp.d = v; }, "How fast it falls to the sustain level");
    fader (fS, 0.0, 1.0, 0.0, 1.0, 0.01, [] (Settings& s, float v) { s.amp.s = v; }, "The level while the key is held");
    fader (fR, 0.0, 6000.0, 400.0, 30.0, 0.01, [] (Settings& s, float v) { s.amp.r = v; }, "How long it fades after the key is let go");
    fader (fGlide, 0.0, 2000.0, 150.0, 0.0, 1.0, [] (Settings& s, float v) { s.glideMs = v; }, "Glide (portamento): how long the pitch takes to reach a new note");
    fader (fBend, 0.0, 48.0, 0.0, 2.0, 1.0, [] (Settings& s, float v) { s.bendRange = v; }, "How far the pitch wheel, or your DAW's pitch, moves the note");
    fader (fMpe, 1.0, 96.0, 0.0, 48.0, 1.0, [] (Settings& s, float v) { s.mpeRange = v; }, "MPE: how far each note's own bend reaches (Ableton Live sends 48)");
    const char* evn[] { "Attack", "Decay", "Sustain", "Release" }; int en = 0; for (auto* f : { &fA, &fD, &fS, &fR }) { f->words = true; f->setName (evn[en++]); }
    setHint (keyBox, "The key");
    voicePick = std::make_unique<VoicePick>(); envDraw = std::make_unique<EnvDraw> (*this); mpeButton = std::make_unique<SignButton> ("MPE", ChoiceSign::mpe, "MPE: each note bends on its own. In Ableton Live: right-click the plugin's title, Enable MPE Mode, then turn this on"); bendButton = std::make_unique<SignButton> ("Pitch bend", ChoiceSign::bend, "One bend for all notes: the pitch wheel, or your DAW's pitch"); glideButton = std::make_unique<SignButton> ("Glide", ChoiceSign::glide, "Glide: the pitch slides from note to note. Click: off and on");
    for (auto* q : std::initializer_list<juce::Component*> { voicePick.get(), envDraw.get(), mpeButton.get(), bendButton.get(), glideButton.get(), &after, &pitch, &keyBox }) addChildComponent (*q);
    names = std::make_unique<Names>(); addChildComponent (*names); names->nameOf = [this] (int i) { return i == 0 ? juce::String ("Sound A") : i == 1 ? juce::String ("Sound B") : ctx.proc.getSettings().mode == 1 ? juce::String ("Blended") : juce::String ("Stitch"); }; names->own = [] (int i) { return soundColours()[i]; }; names->onPick = [this] (int i) { names->choose (i); resized(); if (dropped == 3) openDrop (3); };
    for (int k = 0; k < 2; ++k)
    {
        own[(size_t) k] = std::make_unique<Own>(); auto& o = *own[(size_t) k]; auto one = [this, k, &o] (Fader& f, double lo, double hi, double mid, double def, float ss::Adsr::* part, const char* tip) { f.setRange (lo, hi, 0.01); if (mid > 0) f.setSkewFactorFromMidPoint (mid); f.defaultValue = def; f.words = true; f.setTooltip (tip); f.onValueChange = [this, k, &f, &o, part] { const float v = (float) f.getValue(); ctx.edit ([this, k, v, part] (Settings& s) { auto& e = cards[k]->envFor (s); e.*part = v; if (part == &ss::Adsr::r && v <= 0.01f) e.len = 0.0f; }); o.shape.repaint(); if (ctx.refresh) ctx.refresh(); }; addChildComponent (f); };
        one (o.a, 0.0, 2000.0, 60.0, 0.0, &ss::Adsr::a, "How fast this sound comes in"); one (o.d, 0.0, 4000.0, 400.0, 0.0, &ss::Adsr::d, "How fast it falls to the sustain level"); one (o.s, 0.0, 1.0, 0.0, 1.0, &ss::Adsr::s, "The level it stays at"); one (o.r, 0.0, 6000.0, 400.0, 0.0, &ss::Adsr::r, "How long the sound takes to fade out"); o.shape.setTooltip ("This sound's envelope: drag the points. Double-click a point to set it back"); addChildComponent (o.shape);
    }
    valueCaret = std::make_unique<Caret> ("The four values"); glideCaret = std::make_unique<Caret> ("How long it slides, and when"); for (auto* q : std::initializer_list<juce::Component*> { valueCaret.get(), glideCaret.get() }) addChildComponent (*q); addChildComponent (glideMode); valueCaret->onClick = [this] { openDrop (dropped == 3 ? 0 : 3); }; glideCaret->onClick = [this] { openDrop (dropped == 1 ? 0 : 1); };
    voicePick->onPick = [this] (int m) { const float ms = glideWas; ctx.edit ([m, ms] (Settings& s) { s.voiceMode = m; if (m == 2 && s.glideMs <= 0.0f) s.glideMs = ms; }); refresh(); };   // (V18: Legato switches Glide on; Glide leaves Poly, Mono or Legato as it is)
    mpeButton->onClick = [this] { ctx.edit ([] (Settings& s) { s.mpe = ! s.mpe; }); refresh(); }; bendButton->onClick = [this] { ctx.edit ([] (Settings& s) { s.mpe = false; }); refresh(); };
    glideButton->onClick = [this] { const float now = ctx.proc.getSettings().glideMs, back = now > 0.0f ? 0.0f : glideWas; if (now > 0.0f) glideWas = now; ctx.edit ([back] (Settings& s) { s.glideMs = back; }); refresh(); };
    after.shown = { "Cut off", "Fade out" }; after.signs = { ChoiceSign::tailCut, ChoiceSign::tailRing }; after.setTooltip ("When a note is let go: CUT OFF stops its reverb and echoes with it, FADE OUT lets them ring on");
    after.onChange = [this] (int m) { ctx.edit ([m] (Settings& s) { s.playOut = m == 1; }); };
    pitch.shown = { "Auto tuning", "As loaded" }; pitch.signs = { ChoiceSign::fork, ChoiceSign::asLoaded }; pitch.setTooltip ("AUTO TUNING: both sounds are tuned to the key.  AS LOADED: nothing is retuned");
    pitch.onChange = [this] (int m) { ctx.edit ([m] (Settings& s) { s.keyAuto = m == 0; s.percussive = false; }); };
    for (int k = 0; k < 12; ++k) keyBox.addItem (juce::String ("Tune to ") + noteNames12[k], k + 1);
    keyBox.onChange = [this] { const int k = keyBox.getSelectedItemIndex(); ctx.edit ([k] (Settings& s) { s.keyNote = juce::jmax (0, k); }); };
    auto knob = [this] (ArcKnob& k, double lo, double hi, double mid, double def, double step, std::function<void (Settings&, float)> set, const juce::String& tip)
    {
        k.setRange (lo, hi, step);
        if (mid > 0) k.setSkewFactorFromMidPoint (mid);
        k.defaultValue = def;
        k.compact = true;
        k.setTooltip (tip);
        k.onValueChange = [this, &k, set] { const float v = (float) k.getValue(); ctx.edit ([set, v] (Settings& s) { set (s, v); }); };
        addAndMakeVisible (k);
    };
    knob (ampA, 0.0, 2000.0, 40.0, 0.0, 0.01, [] (Settings& s, float v) { s.amp.a = v; }, "Attack: how fast a played note comes in");
    knob (ampD, 0.0, 4000.0, 300.0, 0.0, 0.01, [] (Settings& s, float v) { s.amp.d = v; }, "Decay: how fast it falls to the sustain level");
    knob (ampS, 0.0, 1.0, 0.0, 1.0, 0.01, [] (Settings& s, float v) { s.amp.s = v; }, "Sustain: the level while the key is held");
    knob (ampR, 0.0, 6000.0, 300.0, 30.0, 0.01, [] (Settings& s, float v) { s.amp.r = v; }, "Release: how long it fades after the key is let go (with Notes: hold to play)");
    knob (glide, 0.0, 2000.0, 150.0, 0.0, 1.0, [] (Settings& s, float v) { s.glideMs = v; }, "Glide (portamento): how long the pitch takes to move to a new note. 808 slides take this long too (off: 70 ms)");
    knob (bend, 0.0, 48.0, 0.0, 2.0, 1.0, [] (Settings& s, float v) { s.bendRange = v; }, "Pitch bend range: how far the pitch wheel, or your DAW's pitch (FL Studio's channel pitch), moves the note");
    knob (mpeRange, 1.0, 96.0, 0.0, 48.0, 1.0, [] (Settings& s, float v) { s.mpeRange = v; }, "MPE pitch bend range: each note's own bend (48 st, as Ableton Live sends it)");
    voices.onChange = [this] (int m) { ctx.edit ([m] (Settings& s) { s.voiceMode = m; }); };
    voices.setTooltip ("POLY: every note sounds.  MONO: one note at a time, a new one restarts the sound.  LEGATO: one at a time, an overlapping note doesn't restart it, the pitch moves");
    glideMode.onChange = [this] (int m) { ctx.edit ([m] (Settings& s) { s.glideMode = m; }); };
    glideMode.setTooltip ("ALWAYS: every note glides from the last one.  LEGATO ONLY: only notes that overlap glide");
    mpeSel.onChange = [this] (int m) { ctx.edit ([m] (Settings& s) { s.mpe = m == 1; }); };
    mpeSel.setTooltip ("MPE: each note on its own MIDI channel, with its own pitch bend and pressure. In Ableton Live: right-click the plugin's title, Enable MPE Mode, then turn this on");
    slide.onClick = [this] { ctx.edit ([] (Settings& s) { s.slide808 = ! s.slide808; }); };
    slide.setTooltip ("808 slide: an overlapping note slides into the next one instead of starting again. In FL Studio, overlap the notes in the piano roll (FL's own slide notes only reach Image-Line's plugins)");
    for (auto* c : std::initializer_list<juce::Component*> { &voices, &glideMode, &mpeSel, &slide }) addAndMakeVisible (*c);
}
void InstrumentStrip::refresh()
{
    const auto& s = ctx.proc.getSettings();
    setKnob (ampA, s.amp.a); setKnob (ampD, s.amp.d); setKnob (ampS, s.amp.s); setKnob (ampR, s.amp.r);
    setKnob (glide, s.glideMs); setKnob (bend, s.bendRange); setKnob (mpeRange, s.mpeRange);
    voices.setSelected (s.voiceMode); glideMode.setSelected (s.glideMode); mpeSel.setSelected (s.mpe ? 1 : 0);
    slide.tinted = s.slide808;
    slide.litColour = soundColours().c;
    for (auto* k : { &ampA, &ampD, &ampS, &ampR, &glide, &bend, &mpeRange }) k->colour = soundColours().c;
    for (auto* sg : { &voices, &glideMode, &mpeSel }) sg->colour = soundColours().c;
    mpeRange.setEnabled (s.mpe);
    {
        const auto col = soundColours().c;
        auto put = [col] (Fader& f, double v) { f.colour = col; f.place (v); f.repaint(); };
        put (fA, s.amp.a); put (fD, s.amp.d); put (fS, s.amp.s); put (fR, s.amp.r); put (fGlide, s.glideMs); put (fBend, s.bendRange); put (fMpe, s.mpeRange);
        voicePick->colour = mpeButton->colour = bendButton->colour = glideButton->colour = after.colour = pitch.colour = col; voicePick->chosen = s.voiceMode; mpeButton->on = s.mpe; bendButton->on = ! s.mpe; glideButton->on = s.glideMs > 0.0f; after.setSelected (s.playOut ? 1 : 0); pitch.setSelected (s.keyAuto && ! s.percussive ? 0 : 1); for (auto* q : std::initializer_list<juce::Component*> { voicePick.get(), envDraw.get(), mpeButton.get(), bendButton.get(), glideButton.get() }) q->repaint();
        for (int k = 0; k < 2; ++k) { auto& o = *own[(size_t) k]; const auto& e = cards[k]->envFor (s); const float v[] { e.a, e.d, e.s, e.r }; int i = 0; for (auto* f : o.all) { f->colour = soundColours()[k]; f->setEnabled (ctx.proc.getSound (k).loaded()); if (! f->isMouseButtonDown() && ! f->heldForTests) f->place (v[i]); ++i; f->repaint(); } o.shape.repaint(); } names->repaint();
        keyBox.setSelectedItemIndex (s.keyNote, juce::dontSendNotification); keyBox.setEnabled (s.keyAuto && ! s.percussive); if (keySign != nullptr) keySign->repaint(); if (night()) resized();
    }
    repaint();
}
void InstrumentStrip::paint (juce::Graphics& g)
{
    if (night()) { g.setColour (gridInk().withAlpha (0.08f)); for (float x : rules) g.fillRect (x, 14.0f, 1.0f, 106.0f); return; }
    backlight (g, *this);
    g.setFont (body (11.0f));
    for (size_t i = 0; i < groups.size(); ++i)
    {
        g.setColour (dim());
        g.drawText (groups[i].first, groups[i].second.getX(), groups[i].second.getY() - 18, 300, 14, juce::Justification::centredLeft);
        if (i > 0) { g.setColour (gridInk().withAlpha (0.06f)); g.fillRect (groups[i].second.getX() - 14, groups[i].second.getY() - 16, 1, 50); }
    }
    if (! groups.empty() && voices.getSelected() != 0)
    {
        g.setColour (dim()); g.setFont (body (10.5f));
        g.drawText (voices.getSelected() == 2 ? "overlapping notes keep the sound going, the pitch moves" : "one note at a time",
                    voices.getX(), voices.getBottom() + 2, 300, 14, juce::Justification::centredLeft);
    }
}
void InstrumentStrip::resized()
{
    groups.clear();
    const bool nt = night();
    for (auto* c : std::initializer_list<juce::Component*> { &ampA, &ampD, &ampS, &ampR, &glide, &bend, &mpeRange, &mpeSel, &slide }) c->setVisible (! nt);
    for (auto* c : std::initializer_list<juce::Component*> { &fA, &fD, &fS, &fR, &fGlide, &fBend, &fMpe, voicePick.get(), envDraw.get(), mpeButton.get(), bendButton.get(), glideButton.get(), &after, names.get() }) c->setVisible (nt);
    voices.setVisible (! nt); glideMode.shown = nt ? juce::StringArray { "Always", "Legato" } : juce::StringArray(); glideMode.nightFont = more (16.0f); glideMode.tight = nt ? 14.0f : 0.0f; after.nightFont = barWord; after.tight = 22.0f; pitch.nightFont = barWord; pitch.tight = 22.0f;
    if (nt)
    {
        // V20 (31 Dec, 00:23): one row: every word stands on the line of the third name. What is not needed all the time is under a caret. (1816, 1828. Pitch bend always works; its range and MPE are in Settings)
        static constexpr float word = 89.0f; const int sy = (int) (word + signFoot - signHigh), sh = (int) signHigh; const float ts = more (16.0f), vs = more (15.0f), W = (float) getWidth(); names->setBounds (0, 0, 205, getHeight());
        const int ex = 230, ew = 330; juce::ignoreUnused (ts, vs); auto four = [&] (std::array<Fader*, 4> f, juce::Component& drawing, bool here) { drawing.setVisible (here); drawing.setBounds (ex, 10, ew, 112); if (dropped != 3) for (auto* q : f) q->setVisible (false); }; for (int k = 0; k < 2; ++k) four (own[(size_t) k]->all, own[(size_t) k]->shape, names->chosen == k); four ({ &fA, &fD, &fS, &fR }, *envDraw, names->chosen == 2);
        valueCaret->setVisible (true); valueCaret->setBounds (ex + ew - 32, 14, 28, 28); valueCaret->toFront (false);
        const int vw = (int) std::ceil (VoicePick::cell (2).getRight()) + 4, gw = glideButton->ideal(), cw = (int) std::ceil (after.idealNightWidth()) + 2, tw = tuneWidth(); for (auto* c : std::initializer_list<juce::Component*> { mpeButton.get(), bendButton.get(), &fBend, &fMpe }) c->setVisible (false); fGlide.setVisible (dropped == 1); glideMode.setVisible (dropped == 1);
        glideCaret->setVisible (true); after.setVisible (true); const float from = (float) (ex + ew), till = W - 32.0f; const int one = vw + 26 + gw + 30; rules.clear();
        auto voicesAt = [&] (float x) { const int q = juce::roundToInt (x); voicePick->setBounds (q, sy, vw, sh); glideButton->setBounds (q + vw + 26, sy, gw, sh); glideCaret->setBounds (q + vw + 26 + gw + 2, sy + (int) signAt - 13, 28, 28); };
            const float gap = (till - from - (float) (one + cw + tw)) / 3.0f; float x = from + gap; voicesAt (x); rules.push_back (x - gap * 0.5f); x += (float) one + gap; rules.push_back (x - gap * 0.5f - 7.0f); if (after.getParentComponent() != this) addAndMakeVisible (after); after.setBounds (juce::roundToInt (x), sy, cw, sh); x += (float) cw + gap; rules.push_back (x - gap * 0.5f); placeTuning (*this, { (int) till - tw, sy, tw, sh });
        return;
    }
    const int cy = getHeight() / 2 + 8;
    int x = 22;
    auto group = [&] (const juce::String& name, std::function<void()> lay) { const int x0 = x; lay(); groups.push_back ({ name, juce::Rectangle<int> (x0, cy - 16, x - x0, 32) }); x += 22; };
    auto placeKnob = [&] (ArcKnob& k, int w) { k.setBounds (x, cy - 16, w, 32); x += w + 4; };
    auto placeSeg = [&] (Segmented& sg) { const int w = (int) sg.idealNightWidth() + 2; sg.setBounds (x, cy - 16, w, 32); x += w + 6; };
    group ("Combined envelope (ADSR)", [&] { for (auto* k : { &ampA, &ampD, &ampS, &ampR }) placeKnob (*k, 94); });
    group ("Voices", [&] { placeSeg (voices); });
    group ("Glide (portamento)", [&] { placeKnob (glide, 86); placeSeg (glideMode); });
    group ("Slide notes", [&] { placeKnob (bend, 104); const int w = (int) nightui::choiceWidth ("808 slide", 14.0f); slide.setBounds (x, cy - 15, w, 30); x += w + 6; });
    group ("MPE", [&] { placeSeg (mpeSel); placeKnob (mpeRange, juce::jmax (96, getWidth() - x - 4)); });
}

void InstrumentStrip::chooseEnvelope (int i) { names->onPick (i); } juce::Component* InstrumentStrip::sheetForTests() const { return drop.get(); }
int InstrumentStrip::tuneWidth() { pitch.signs = { ChoiceSign::fork, ChoiceSign::asLoaded }; pitch.nightFont = barWord; pitch.tight = 22.0f; return (int) std::ceil (pitch.idealNightWidth()) + 2 + 12 + 54; }
void InstrumentStrip::placeTuning (juce::Component& where, juce::Rectangle<int> r)
{
    if (keySign == nullptr) keySign = std::make_unique<KeySign> (*this); for (auto* c : std::initializer_list<juce::Component*> { &pitch, &keyBox, keySign.get() }) { if (c->getParentComponent() != &where) where.addAndMakeVisible (c); c->setVisible (true); }
    pitch.setBounds (r.withTrimmedRight (54 + 12)); keySign->setBounds (r.removeFromRight (54)); keyBox.setAlpha (0.0f); keyBox.setInterceptsMouseClicks (false, false); keyBox.setBounds (keySign->getBounds().withTrimmedTop (8).withHeight (34)); keySign->toFront (false);
}
// what is under a caret: a small sheet over the waveform. 1: how Glide slides; 3: the four values of the envelope
void InstrumentStrip::openDrop (int which)
{
    if (dropped == 3 || which == 3) { for (int k = 0; k < 3; ++k) { const std::array<Fader*, 4> all = k < 2 ? own[(size_t) k]->all : std::array<Fader*, 4> { &fA, &fD, &fS, &fR }; for (auto* f : all) { f->words = ! (which == 3 && names->chosen == k); f->setVisible (false); if (f->words && f->getParentComponent() != this) addChildComponent (f); } } } valueCaret->open.to (which == 3 ? 1.0f : 0.0f); dropped = which; glideCaret->open.to (which == 1 ? 1.0f : 0.0f); auto* top = getParentComponent(); if (which == 0 || top == nullptr) { if (drop != nullptr) drop->setVisible (false); if (night()) resized(); return; }
    if (drop == nullptr) drop = std::make_unique<Drop>(); if (drop->getParentComponent() != top) top->addAndMakeVisible (*drop); drop->setVisible (true); drop->lines.clear(); drop->rules.clear(); const float ts = more (16.0f), vs = more (15.0f); auto wide = [] (const Segmented& q) { return (int) std::ceil (q.idealNightWidth()) + 2; };
    auto slider = [&] (Fader& f, int x, int y, int w) { if (f.getParentComponent() != drop.get()) drop->addAndMakeVisible (f); f.setVisible (true); f.textSize = ts; f.valueSize = vs; f.lines = { 20.0f, 37.0f, 0.0f }; f.setBounds (x, y - 20, w, 52); }; auto words = [&] (Segmented& q, int x, int y) { if (q.getParentComponent() != drop.get()) drop->addAndMakeVisible (q); q.setVisible (true); q.setBounds (x, juce::roundToInt (middleOn (body (q.nightFont, true), (float) y)) - 15, wide (q), 30); };
    const auto at = getPosition(); for (auto* c : drop->getChildren()) c->setVisible (false);
    if (which == 3) { const int w = 236, h = 4 * 48 + 34; drop->setBounds (at.x + valueCaret->getRight() - w + 10, at.y - h + 8, w, h); const auto all = names->chosen < 2 ? own[(size_t) names->chosen]->all : std::array<Fader*, 4> { &fA, &fD, &fS, &fR }; int k = 0; for (auto* f : all) slider (*f, 20, 34 + 48 * k++, w - 40); }
    else if (which == 1) { const int w = 212, h = 124; drop->setBounds (at.x + juce::jmin (getWidth() - w - 24, glideCaret->getRight() - w + 22), at.y - h + 20, w, h); slider (fGlide, 20, 36, w - 40); words (glideMode, 20, 98); }
    drop->toFront (false); drop->repaint();
}
struct ExportBar::DragTile final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
    explicit DragTile (ExportBar& o) : owner (o) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTooltip ("Drag the sound onto a track in your DAW"); }
    float size = 18.0f; double hoverAt = -1.0; WordLights light { *this }; void mouseDown (const juce::MouseEvent&) override { light.press (0); }
    void mouseEnter (const juce::MouseEvent&) override { light.over (0); hoverAt = juce::Time::getMillisecondCounterHiRes() * 0.001; startTimerHz (30); }
    void mouseExit (const juce::MouseEvent&) override { hoverAt = -1.0; light.over (-1); stopTimer(); repaint(); }
    void timerCallback() override { repaint(); }
    void paint (juce::Graphics& g) override
    {
        if (night())   // the cursor drops a clip into the lanes (hovered, it moves), and the words
        {
            auto r = getLocalBounds().toFloat(); { const double tt = hoverAt < 0.0 ? 0.0 : juce::jmax (0.0001, juce::Time::getMillisecondCounterHiRes() * 0.001 - hoverAt); const float o = light[0].on * light[0].on * (3.0f - 2.0f * light[0].on); nightui::drawIcon (g, juce::Rectangle<float> (49.0f, 49.0f).withCentre ({ r.getCentreX() + 1.0f, r.getY() + signAt - 2.0f }), nightui::dragDaw, paper().withAlpha (0.82f + 0.18f * o), tt); drawLitWord (g, onLine (r, body (size, true), r.getBottom() - signFoot), "Drag to DAW", body (size, true), juce::Justification::centred, paper().withAlpha (0.82f), menuLit (soundColours().c), wordSide (*this, r.getCentreX()), light[0]); return; }   // (V15: the word under it, as large as the others)
            const double t = hoverAt < 0.0 ? 0.0 : juce::jmax (0.0001, juce::Time::getMillisecondCounterHiRes() * 0.001 - hoverAt);
            nightui::drawIcon (g, juce::Rectangle<float> (30.0f, 30.0f).withCentre ({ r.getX() + 14.0f, r.getCentreY() }), nightui::dragDaw, paper().withAlpha (0.85f), t);
            const auto at = r.withTrimmedLeft (34.0f); drawLitWord (g, at, "Drag to DAW", body (14.0f, true), juce::Justification::centredLeft, paper().withAlpha (0.9f), menuLit (soundColours().c), wordSide (*this, at.getCentreX()), light[0]);
            return;
        }
        const auto col = soundColours().c;
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (col.withAlpha (0.1f));
        g.fillRoundedRectangle (r, 8.0f);
        juce::Path p;
        p.addRoundedRectangle (r, 8.0f);
        juce::Path d;
        const float dash[] { 4.0f, 3.0f };
        juce::PathStrokeType (1.2f).createDashedStroke (d, p, dash, 2);
        g.setColour (col);
        g.fillPath (d);
        g.setFont (mono (18.0f, true));
        g.drawText (juce::String::fromUTF8 ("\xe2\xa0\xbf"), getLocalBounds().removeFromLeft (34), juce::Justification::centred);
        auto t = getLocalBounds().withTrimmedLeft (34).reduced (0, 8);
        g.setColour (text());
        g.setFont (body (14.0f, true));
        g.drawText ("Drag to DAW", t.removeFromTop (t.getHeight() / 2), juce::Justification::bottomLeft);
        g.setColour (dim());
        g.setFont (mono (11.0f));
        g.drawText ("drop it on any track", t, juce::Justification::topLeft);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (started || e.getDistanceFromDragStart() < 5) return;
        started = true;
        const auto f = owner.renderToFile();
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
    }
    void mouseUp (const juce::MouseEvent&) override { started = false; }
    ExportBar& owner;
    bool started = false;
};

// Where Save sound opens (set in the settings; the Sound Stitch exports folder until then)
juce::File saveFolder()
{
    const auto p = prefs().getValue ("saveFolder");
    if (p.isNotEmpty() && juce::File::isAbsolutePath (p) && juce::File (p).isDirectory()) return juce::File (p);
    return SoundStitchProcessor::exportFolder();
}
// The export name, with the signature on the end when that is switched on (once: never twice)
juce::String signedName (juce::String n)
{
    n = n.trim();
    if (n.isEmpty()) n = "Sound Stitch";
    if (prefs().getBoolValue ("signOn", false))
    {
        const auto sig = prefs().getValue ("signature").trim();
        if (sig.isNotEmpty() && ! n.endsWithIgnoreCase (sig)) n << " " << sig;
    }
    return n;
}
// A file name not used yet in that folder: "name.wav", then "name_2.wav", "name_3.wav" ... (never overwrites an earlier sound)
static juce::File uniqueFile (const juce::File& folder, const juce::String& name)
{
    const auto base = juce::File::createLegalFileName (name);
    auto f = folder.getChildFile (base + ".wav");
    for (int n = 2; f.exists() && n < 10000; ++n) f = folder.getChildFile (base + "_" + juce::String (n) + ".wav");
    return f;
}
void applyExportFormat (SoundStitchProcessor&, int formatId);
ExportBar::ExportBar (Context& c) : ctx (c),
    knobL ("BALANCE", [] (double v) { const int h = juce::roundToInt (50.0 - v * 50.0); return juce::String (h) + " / " + juce::String (100 - h); }),
    knobR ("OUTPUT", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }),
    fadL ("BALANCE", {}), fadR ("OUTPUT", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; })
{
    for (auto* f : { &fadL, &fadR }) addChildComponent (*f);
    fadR.setRange (-24.0, 6.0, 0.1); fadR.defaultValue = -0.8;
    fadR.onValueChange = [this] { const float v = (float) fadR.getValue(); ctx.edit ([v] (Settings& s) { s.outputDb = v; }); };
    for (auto* sg : { &how, &pitch }) { sg->column = true; sg->nightFont = 11.5f; addChildComponent (*sg); }
    how.shown = ringNames (false);
    how.setTooltip ("How the two are blended.  RING: both multiplied, metallic and wide.  AM: keeps more of A's own note.  A x |B|: grittier, an octave-up bite");
    how.onChange = [this] (int v) { ctx.edit ([v] (Settings& s) { s.ringHow = v; }); };
    how.signs = { ChoiceSign::ring, ChoiceSign::am, ChoiceSign::ringAbs }; level.signs = { ChoiceSign::softClip, ChoiceSign::normalize, ChoiceSign::asIs }; level.shown = { "Soft clip", "Normalize", "Leave as is" };
    pitch.shown = { "Auto tuning", "As loaded" };
    pitch.setTooltip ("AUTO TUNING: both sounds are tuned to the key.  AS LOADED: nothing is retuned");
    pitch.onChange = [this] (int m) { ctx.edit ([m] (Settings& s) { s.keyAuto = m == 0; s.percussive = false; }); };
    for (int i = 0; i < 12; ++i) keyBox.addItem (juce::String ("Tune to ") + noteNames12[i], i + 1);
    keyBox.onChange = [this] { const int k = keyBox.getSelectedItemIndex(); ctx.edit ([k] (Settings& s) { s.keyNote = juce::jmax (0, k); }); };
    addChildComponent (keyBox);
    dragTile = std::make_unique<DragTile> (*this);
    addAndMakeVisible (*dragTile);
    name.setFont (body (14.0f));
    name.setColour (juce::TextEditor::backgroundColourId, field());
    name.setColour (juce::TextEditor::outlineColourId, line());
    name.setColour (juce::TextEditor::textColourId, text());
    name.onTextChange = [this] { ctx.proc.exportName = name.getText(); showName(); repaint (name.getBounds().expanded (30, 6)); };
    addAndMakeVisible (name);
    // night: the name is shown by a label over the box (it slides when long); typing in the box shows the box's own text
    addChildComponent (nameLabel);
    name.addMouseListener (this, true);
    name.onFocus = [this] (bool on)
    {
        if (night() && on && ! named()) name.setText ({}, false);                                  // (862: "Name this sound" gives way to what he types)
        if (! on && ctx.proc.exportName.trim().isEmpty()) { ctx.proc.exportName = unnamed(); name.setText (ctx.proc.exportName, false); }
        nameLabel.setVisible (night() && ! on); name.applyColourToAllText (night() && ! on ? juce::Colours::transparentBlack : text()); showName(); repaint();
    };
    addChildComponent (exportN); addChildComponent (match); match.onClick = [this] { ctx.proc.matchLoudness(); }; setHint (match, "The quieter sound comes up to the louder one");
    exportN.lit = true; exportN.fontSize = 14.0f; exportN.iconW = 60.0f; exportN.iconH = 34.0f; exportN.gap = 6.0f;
    exportN.setTooltip ("Export the sound as a WAV (the quality is set in the settings)");
    for (auto* k : { &knobL, &knobR }) { k->compact = true; addChildComponent (*k); }
    knobR.setRange (-24.0, 6.0, 0.1); knobR.defaultValue = -0.8;
    knobR.onValueChange = [this] { const float v = (float) knobR.getValue(); ctx.edit ([v] (Settings& s) { s.outputDb = v; }); };
    // Auto: "<Sound A's file> x <Sound B's file>", without the extensions
    // V20 (31 Dec, 00:23): on or off. On: what is exported or dragged out is named after the two sounds, always
    autoName.setTooltip ("On: an export is named after the two sounds: Sound A x Sound B");
    autoName.onClick = [this] { autoLight.press (0); const bool on = ! prefs().getBoolValue ("autoNameAlways", false); prefs().setValue ("autoNameAlways", on); if (! on) ctx.proc.exportName = {}; refresh(); };
    autoName.drawOwn = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool isOver)
    {
        autoLight.over (isOver ? 0 : -1); const auto f = body (barWord, true); const auto C = menuLit (soundColours().c), ink = autoName.tinted ? soundColours().c.brighter (0.4f) : paper().withAlpha (0.5f); const float line = r.getBottom() - signFoot; const int side = wordSide (autoName, r.getCentreX());
        for (int k = 0; k < 2; ++k) drawLitWord (g, onLine (r, f, line - 25.0f * (float) (1 - k)), k == 0 ? "Auto" : "name", f, juce::Justification::centred, ink, C, side, autoLight[0]);
    };
    addAndMakeVisible (autoName);
    format.addItem ("WAV  24-bit  project rate", 1);
    format.addItem ("WAV  16-bit  44.1 kHz", 2);
    format.addItem ("WAV  24-bit  44.1 kHz", 3);
    format.addItem ("WAV  24-bit  48 kHz", 4);
    format.addItem ("WAV  24-bit  96 kHz", 5);
    format.addItem ("WAV  32-bit float  48 kHz", 6); format.addItem ("WAV  32-bit float  project rate", 7);
    format.onChange = [this] { applyFormat(); };
    addAndMakeVisible (format);
    if (const int saved = prefs().getIntValue ("exportFormat", 6); saved >= 1 && saved <= 7) applyExportFormat (ctx.proc, saved);   // the standard quality
    level.onChange = [this] (int m) { ctx.edit ([m] (Settings& s) { s.level = m; }); };
    level.setTooltip ("The last stage, on what you hear and what you export.  SOFT CLIP: untouched up to -6 dB, then rounded off so nothing passes -0.1 dB.  "
                      "NORMALIZE: one volume change that puts the peak at -0.3 dB.  LEAVE AS IS: nothing is changed (a 24-bit file cuts off anything over 0 dB)");
    addAndMakeVisible (level);
    for (auto* b : { &savePreset, &saveSound }) addAndMakeVisible (*b);
    saveSound.lit = true;
    saveSound.litColour = juce::Colour (0xffe8b15c);
    saveSound.textSize = 13.0f;
    savePreset.onClick = [this]
    {
        auto* w = question (*this, "Save preset", "Only the effects, to use again.");
        w->addTextEditor ("name", ctx.proc.currentPreset.isNotEmpty() ? ctx.proc.currentPreset : "My stitch"); if (night()) typeLook (*w->getTextEditor ("name"), soundColours().c, juce::Justification::centredLeft, menuBack());
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r)
        {
            if (r == 1) ctx.proc.savePreset (w->getTextEditorContents ("name"));
            if (ctx.refresh) ctx.refresh();
        }), true);
    };
    exportN.onClick = [this] { saveSound.onClick(); };
    saveSound.onClick = [this]
    {
        saveFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Save the stitched sound",
            uniqueFile (saveFolder(), signedName (ctx.proc.exportName)), "*.wav");
        juce::Component::SafePointer<ExportBar> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [safe] (const juce::FileChooser& fc)
        {
            if (safe == nullptr || fc.getResult() == juce::File()) return;
            auto& p = safe->ctx.proc;
            const double rate = p.exportRate > 0 ? p.exportRate : p.getHostRate();
            auto audio = p.renderForExport (rate); if (const float top = audio.getMagnitude (0, audio.getNumSamples()); p.exportBits < 32 && top > 1.0f) audio.applyGain (0.9999f / top);   // (16 and 24 bit end at 0 dB: a louder sound is turned down as a whole, its peaks are not cut off)
            if (! writeWav (fc.getResult().withFileExtension ("wav"), audio, rate, p.exportBits))
                say (*safe, "Couldn't write " + fc.getResult().getFullPathName());
        });
    };
}
ExportBar::~ExportBar() = default; juce::Component& ExportBar::dragForTests() { return *dragTile; }
// The export formats (1..6): WAV 24-bit at the project rate, 16-bit 44.1, 24-bit 44.1 / 48 / 96, 32-bit float 48.
// The one chosen in the settings is the standard export quality (kept for every Sound Stitch).
const char* const exportFormatNames[] { "WAV  24-bit  project rate", "WAV  16-bit  44.1 kHz", "WAV  24-bit  44.1 kHz", "WAV  24-bit  48 kHz", "WAV  24-bit  96 kHz", "WAV  32-bit float  48 kHz", "WAV  32-bit float  project rate" };
void applyExportFormat (SoundStitchProcessor& p, int i)
{
    const int bits[] { 24, 24, 16, 24, 24, 24, 32, 32 };
    const double rates[] { 0, 0, 44100, 44100, 48000, 96000, 48000, 0 };
    p.exportBits = bits[juce::jlimit (0, 7, i)];
    p.exportRate = rates[juce::jlimit (0, 7, i)];
}
int exportFormatId (const SoundStitchProcessor& p)
{
    const int b = p.exportBits; const double r = p.exportRate;
    if (b == 16) return 2;
    if (b == 32) return r > 0 ? 6 : 7;
    if (juce::approximatelyEqual (r, 44100.0)) return 3;
    if (juce::approximatelyEqual (r, 48000.0)) return 4;
    if (juce::approximatelyEqual (r, 96000.0)) return 5;
    return 1;
}
void ExportBar::applyFormat()
{
    applyExportFormat (ctx.proc, format.getSelectedId());
    prefs().setValue ("exportFormat", format.getSelectedId()); prefs().saveIfNeeded();
}
juce::String signedNameForTests (const juce::String& n) { return signedName (n); }
juce::File uniqueFileForTests (const juce::File& folder, const juce::String& n) { return uniqueFile (folder, n); }
juce::File ExportBar::renderToFile()
{
    auto folder = SoundStitchProcessor::exportFolder();
    folder.createDirectory();
    auto f = uniqueFile (folder, signedName (ctx.proc.exportName));
    const double rate = ctx.proc.getHostRate(); const auto audio = ctx.proc.renderForExport (rate);   // (what the plug-in plays, as it is)
    if (audio.getNumSamples() == 0 || ! writeWav (f, audio, rate, 32)) return {};
    return f;
}
juce::String ExportBar::autoNameText (bool otherWay) const
{
    // "<the first sound's file> x <the second one's>", without the extensions: as they stand on the pages (swapped: Sound B first)
    const bool turned = ctx.proc.getSettings().turned() != otherWay;
    auto stem = [] (const juce::String& n) { return n.containsChar ('.') ? n.upToLastOccurrenceOf (".", false, false).trim() : n.trim(); };
    juce::StringArray parts;
    for (int k = 0; k < 2; ++k)
        if (const int i = turned ? 1 - k : k; ctx.proc.getSound (i).loaded() && stem (ctx.proc.getSound (i).name).isNotEmpty()) parts.add (stem (ctx.proc.getSound (i).name));
    return parts.joinIntoString (" x ");
}
void ExportBar::refresh()
{
    if (night() && match.isVisible() != (ctx.proc.getSound (0).loaded() && ctx.proc.getSound (1).loaded())) resized();   // V20: Match only stands there with two sounds
    // Auto name always (a setting): the name follows the two sounds, every time one is loaded or swapped
    if (prefs().getBoolValue ("autoNameAlways", false) && ! name.hasKeyboardFocus (true))
        if (const auto n = autoNameText(); n.isNotEmpty() && n != ctx.proc.exportName) ctx.proc.exportName = n;
    // made with Auto and swapped after that: the name turns round too
    if (! name.hasKeyboardFocus (true) && ctx.proc.exportName.isNotEmpty() && ctx.proc.exportName == autoNameText (true)) if (const auto n = autoNameText(); n.isNotEmpty() && n != ctx.proc.exportName) ctx.proc.exportName = n;
    autoName.tinted = prefs().getBoolValue ("autoNameAlways", false);
    if (! name.hasKeyboardFocus (true)) name.setText (ctx.proc.exportName, false);
    if (lookId() != 0 || name.findColour (juce::TextEditor::backgroundColourId) != field())
    {
        // the look may have changed: the box takes its colours and type again
        name.setColour (juce::TextEditor::backgroundColourId, night() ? juce::Colours::transparentBlack : (look().light ? juce::Colours::white : field()));
        name.setColour (juce::TextEditor::outlineColourId, night() ? juce::Colours::transparentBlack : (lookId() ? (look().light ? juce::Colours::black.withAlpha (0.1f) : juce::Colours::white.withAlpha (0.08f)) : line()));
        name.setColour (juce::TextEditor::textColourId, text());
        name.applyFontToAllText (body (14.0f));
        name.applyColourToAllText (text());
    }
    level.setSelected (ctx.proc.getSettings().level);
    {
        // night: Balance between the two sounds (Stitch) or Mix (Blend: from A + B to A x B), and Output
        const auto& s = ctx.proc.getSettings();
        const bool bl = s.mode == 1;
        const auto C = soundColours();
        fadL.onValueChange = nullptr;
        if (fadLMode != (bl ? 1 : 0))
        {
            fadLMode = bl ? 1 : 0; fadL.firstLook();   // (another page: Balance is Mix now, or back)
            fadL.setName (bl ? "MIX" : "BALANCE");
            if (bl) { fadL.format = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }; fadL.setRange (0.0, 1.0, 0.01); fadL.defaultValue = 0.65; }
            else    { fadL.format = [] (double v) { const int h = juce::roundToInt (50.0 - v * 50.0); return juce::String (h) + " / " + juce::String (100 - h); }; fadL.setRange (-1.0, 1.0, 0.01); fadL.defaultValue = 0.0; }
            fadL.middleMark = ! bl;
            fadL.leftEnd = bl ? juce::String ("A+B") : juce::String ("A");
            fadL.rightEnd = bl ? juce::String::fromUTF8 ("A\xc3\x97" "B") : juce::String ("B");
            resized();
        }
        const int hitIdx = s.turned() ? 1 : 0;   // (Balance runs from the hit to the body: swapped, that is from B to A)
        if (! bl) { fadL.leftEnd = hitIdx == 0 ? "A" : "B"; fadL.rightEnd = hitIdx == 0 ? "B" : "A"; }
        fadL.colour = C.c;
        fadL.from = C[hitIdx]; fadL.to = C[1 - hitIdx];      // (red on the left, blue on the right: Balance and Mix alike)
        fadL.leftColour = C[hitIdx]; fadL.rightColour = C[1 - hitIdx];
        fadR.colour = C.c;
        auto put = [] (Fader& f, double v) { f.place (v); f.repaint(); };
        put (fadL, bl ? s.ringMix : s.balance); put (fadR, s.outputDb);
        if (bl) fadL.onValueChange = [this] { const float v = (float) fadL.getValue(); ctx.edit ([v] (Settings& st) { st.ringMix = v; }); };
        else    fadL.onValueChange = [this] { const float v = (float) fadL.getValue(); ctx.edit ([v] (Settings& st) { st.balance = v; }); };
        how.colour = pitch.colour = C.c; if (const auto q = ringNames (s.blendSwapped); how.shown != q) { how.shown = q; how.repaint(); }
        how.setSelected (s.ringHow);
        pitch.setSelected (s.keyAuto && ! s.percussive ? 0 : 1);
        keyBox.setSelectedItemIndex (s.keyNote, juce::dontSendNotification);
        keyBox.setEnabled (s.keyAuto && ! s.percussive);
    }
    {
        // night: Balance (Stitch) or Mix (Blend), and Output
        const auto& s = ctx.proc.getSettings();
        const bool bl = s.mode == 1;
        if (knobL.getName() != (bl ? "MIX" : "BALANCE") || ! knobLReady)
        {
            // (V11 fix: the first refresh used to skip this, leaving the knob on the default 0..10 range with no callback, so
            //  Balance could read -500. And the callback is cleared first so a range change can't write one mode's value into the other.)
            knobLReady = true;
            knobL.onValueChange = nullptr;
            knobL.setName (bl ? "MIX" : "BALANCE");
            if (bl) { knobL.format = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }; knobL.setRange (0.0, 1.0, 0.01); knobL.defaultValue = 0.65;
                      knobL.onValueChange = [this] { const float v = (float) knobL.getValue(); ctx.edit ([v] (Settings& st) { st.ringMix = v; }); }; }
            else    { knobL.format = [] (double v) { const int h = juce::roundToInt (50.0 - v * 50.0); return juce::String (h) + " / " + juce::String (100 - h); }; knobL.setRange (-1.0, 1.0, 0.01); knobL.defaultValue = 0.0;
                      knobL.onValueChange = [this] { const float v = (float) knobL.getValue(); ctx.edit ([v] (Settings& st) { st.balance = v; }); }; }
            resized();
        }
        setKnob (knobL, bl ? s.ringMix : s.balance);
        setKnob (knobR, s.outputDb);
        for (auto* k : { &knobL, &knobR }) k->colour = soundColours().c;
        showName();
        if (night() && ! name.hasKeyboardFocus (true)) name.applyColourToAllText (juce::Colours::transparentBlack);
    }
    int id = 1;
    const int b = ctx.proc.exportBits; const double r = ctx.proc.exportRate;
    if (b == 16) id = 2; else if (b == 32) id = r > 0 ? 6 : 7;
    else if (juce::approximatelyEqual (r, 44100.0)) id = 3; else if (juce::approximatelyEqual (r, 48000.0)) id = 4; else if (juce::approximatelyEqual (r, 96000.0)) id = 5;
    format.setSelectedId (id, juce::dontSendNotification);
    repaint();
}
static double nowS() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
juce::String ExportBar::unnamed() { return "Sound Stitch 01"; }
bool ExportBar::named() const { const auto n = ctx.proc.exportName.trim(); return n.isNotEmpty() && n != unnamed(); }
void ExportBar::showName()
{
    if (! night()) { nameLabel.setText (ctx.proc.exportName.isNotEmpty() ? ctx.proc.exportName : juce::String ("Sound Stitch")); return; }
    const bool has = named(); nameLabel.setText (has ? ctx.proc.exportName : juce::String ("Name this sound")); nameLabel.colour = paper().withAlpha (has ? 0.92f : 0.44f + 0.30f * over.shaped()); nameLabel.glow = over.shaped(); nameLabel.glowSince = nowS() - overAt; nameLabel.repaint();
}
void ExportBar::hoverName (bool in)
{
    nameLabel.setHovered (nameLabel.isVisible() && in); if (in == (over.goal() > 0.5f)) return; if (in) { overAt = nowS(); startTimerHz (60); } over.to (in ? 1.0f : 0.0f);
}
void ExportBar::timerCallback() { if (over.goal() < 0.5f && over.value <= 0.0f) stopTimer(); showName(); repaint (name.getBounds().expanded (30, 6)); }   // (the light in its letters and the pen)
void ExportBar::mouseMove (const juce::MouseEvent& e)
{
    const auto p = e.getEventRelativeTo (this).getPosition();
    hoverName (name.getBounds().contains (p));
}
void ExportBar::mouseExit (const juce::MouseEvent& e)
{
    const auto p = e.getEventRelativeTo (this).getPosition();
    if (! name.getBounds().contains (p)) hoverName (false);
}
void ExportBar::paint (juce::Graphics& g)
{
    if (night())   // the same black as the top bar, and no box behind the name (862): under the mouse a pen comes up behind it
    {
        const bool typing = name.hasKeyboardFocus (true); const float a = typing ? 1.0f : over.shaped(); if (a <= 0.0f) return; const auto r = name.getBounds().toFloat(); const float w = juce::jmin (r.getWidth() - 34.0f, typing ? juce::GlyphArrangement::getStringWidth (nameLabel.font, name.getText()) : nameLabel.textWidth());
        const double t = nowS() - overAt; const float dy = typing ? 0.0f : (float) (2.4 * std::sin (juce::MathConstants<double>::twoPi * t * 1.1) * std::exp (-t * 1.2)); const juce::Point<float> c (r.getX() + w + 17.0f + 6.0f * (1.0f - a), r.getCentreY() - dy); const float k = 0.74f; auto at = [&] (float x, float y) { return juce::Point<float> (c.x + x * k, c.y + y * k); };
        juce::Path q; q.startNewSubPath (at (-8, 8)); q.lineTo (at (-6, 2)); q.lineTo (at (4, -8)); q.lineTo (at (8, -4)); q.lineTo (at (-2, 6)); q.closeSubPath(); g.setColour ((typing ? menuLit (soundColours().c) : paper()).withAlpha (0.92f * a)); g.strokePath (q, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); return;
    }
    if (nightMode())
    {
        // a soft light behind the bar (strongest toward Export), no boxes
        const auto r = getLocalBounds().toFloat();
        const auto C = lookColour (soundColours().c);
        juce::ColourGradient lamp (C.withAlpha (0.10f), r.getWidth() * 0.62f, r.getCentreY(), C.withAlpha (0.0f), r.getWidth() * 0.62f + r.getWidth() * 0.42f, r.getCentreY(), true);
        g.setGradientFill (lamp);
        g.fillRect (r);
        backlight (g, *this);
        g.setColour (field());
        g.fillRoundedRectangle (name.getBounds().toFloat(), 10.0f);
        return;
    }
    drawCard (g, getLocalBounds().toFloat(), juce::Colours::transparentBlack, false);
    backlight (g, *this);
    g.setColour (dim());
    g.setFont (mono (11.0f));
    g.drawText (lookText ("EXPORT"), getLocalBounds().reduced (16, 0).removeFromLeft (70), juce::Justification::centredLeft);
    if (ctx.rendered != nullptr && ctx.rendered->audio.getNumSamples() > 0)
    {
        static const char* notes[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        juce::ignoreUnused (notes);
        const auto& inf = ctx.rendered->info;
        const int lv = ctx.proc.getSettings().level;
        const juce::String info = juce::String (inf.lengthS, 2) + " s  |  peak " + juce::String (inf.peakDb, 1) + " dB";
        juce::String note;
        if (lv == 0 && inf.rawPeakDb > -6.0f) note = "soft clip -" + juce::String (inf.rawPeakDb - inf.peakDb, 1) + " dB";
        else if (lv == 1) note = "normalized " + juce::String (inf.levelDb >= 0 ? "+" : "") + juce::String (inf.levelDb, 1) + " dB";
        else if (lv == 2 && inf.peakDb > 0.0f) note = "over 0 dB: clips in 24-bit";
        const int x = autoName.getRight() + 12;
        g.drawText (info, x, name.getY(), 200, name.getHeight(), juce::Justification::centredLeft);
        if (note.isNotEmpty())
        {
            const int w = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), info + "  ");
            g.setColour (lv == 2 ? juce::Colour (0xffff5a4e) : lookColour (juce::Colour (0xffe8b15c)));
            g.drawText (note, x + w, name.getY(), juce::jmax (0, level.getX() - 8 - x - w), name.getHeight(), juce::Justification::centredLeft, true);
        }
    }

}
void ExportBar::resizedNight()
{
    for (auto* c : std::initializer_list<juce::Component*> { &format, &savePreset, &saveSound, &knobL, &knobR }) c->setVisible (false);
    const bool inst = ctx.instrument, bl = fadLMode == 1;
    exportN.setVisible (true); fadR.setVisible (true);
    fadL.setVisible (! inst); how.setVisible (! inst && bl); pitch.setVisible (false); keyBox.setVisible (false);   // (the tuning is on the Instrument page now)
    nameLabel.setVisible (! name.hasKeyboardFocus (true));
    const float word = barWord; level.column = false; level.tight = 16.0f; level.nightFont = word; how.column = false; how.tight = 16.0f; how.signSize = level.signSize = 1.08f; how.nightFont = word;   // (V15: as large as Poly, Mono and Legato; in Blend there is more to show)
    const int cy = getHeight() / 2;
    // V20 (30 Dec, 16:49): the name, Auto, Export and Drag to DAW | Balance or Mix, and Output, as much in the middle as there is room | Match, Swap, what it does with the level. Every word and every number stands on one line
    const float line = 76.0f; const auto wf = body (word, true); const int foot = (int) (line + signFoot), signY = foot - (int) signHigh, high = (int) signHigh, mid = juce::roundToInt (middleOn (wf, line)); juce::ignoreUnused (cy);
    struct Item { int w; std::function<void (int)> place; }; auto wideOf = [&] (const juce::String& q) { return juce::GlyphArrangement::getStringWidthInt (wf, q); };
    const bool pair = ctx.proc.getSound (0).loaded() && ctx.proc.getSound (1).loaded(); const bool tight = inst || bl; const int nameW = tight ? wideOf ("Name this sound") + 2 : 164, autoW = wideOf ("name") + 4, dragW = wideOf ("Drag to DAW") + 4, expW = juce::jmax (70, wideOf (exportN.getButtonText()) + 4), swW = juce::jmax (60, wideOf ("Swap") + 6), maW = juce::jmax (60, wideOf ("Match") + 4);
    exportN.under = true; exportN.fontSize = dragTile->size = word; exportN.iconDown = signAt; exportN.solid = true; exportN.iconW = 70.0f; exportN.iconH = 40.0f; match.size = word; match.mine = soundColours().a; match.theirs = soundColours().b; match.setVisible (pair);
    name.setVisible (false); nameLabel.setVisible (false); juce::ignoreUnused (nameW, mid);
    // V20 (31 Dec, 00:23): only what is needed, in groups with the same room between them. Auto name, Drag to DAW and Export always in this order (1814)
    using Group = std::vector<Item>; Group out { { autoW, [&, autoW, signY, high] (int x) { autoName.setBounds (x, signY, autoW, high); } }, { dragW, [&, dragW, signY, high] (int x) { dragTile->setBounds (x, signY, dragW, high); } }, { expW, [&, expW, signY, high] (int x) { exportN.setBounds (x, signY, expW, high); } } };
    for (auto* f : { &fadL, &fadR }) { f->under = f->centred = true; f->textSize = 24.0f * barLarge; f->valueSize = more (18.0f); f->lines = { 26.0f, 46.0f, line }; }
    auto fader = [&] (Fader& f, int w) { return Item { w, [&f, w] (int x) { f.setBounds (x, 0, w, 90); } }; };
    Group two; if (pair) two.push_back ({ maW, [&, maW, signY, high] (int x) { match.setBounds (x, signY, maW, high); } }); two.push_back ({ swW, [&, swW, signY, high] (int x) { swapSlot = { x, signY, swW, high }; } });
    auto col = [&] (Segmented& sg) { const int w = (int) std::ceil (sg.idealNightWidth()) + 2; return Item { w, [&sg, w, signY, high] (int x) { sg.setBounds (x, signY, w, high); } }; };
    std::vector<Group> all; all.push_back (two); if (! inst) all.push_back ({ fader (fadL, bl ? 190 : 250) }); all.push_back ({ fader (fadR, inst ? 300 : bl ? 140 : 190) }); if (! inst && bl) all.push_back ({ col (how) }); all.push_back ({ col (level) }); all.push_back (out);
    const float x0 = 28.0f, x1 = (float) getWidth() - 28.0f, inner = 22.0f; float sum = 0.0f; for (auto& q : all) { for (auto& m : q) sum += (float) m.w; sum += inner * (float) (q.size() - 1); } const float gap = (x1 - x0 - sum) / (float) juce::jmax (1, (int) all.size() - 1); float x = x0; for (auto& q : all) { for (auto& m : q) { m.place (juce::roundToInt (x)); x += (float) m.w + inner; } x += gap - inner; }
    name.setJustification (juce::Justification::centredLeft); name.setBorder ({}); name.setIndents (0, 0);
    for (auto id : { juce::TextEditor::backgroundColourId, juce::TextEditor::outlineColourId, juce::TextEditor::focusedOutlineColourId }) name.setColour (id, juce::Colours::transparentBlack);
    nameLabel.font = body (word, true); name.applyFontToAllText (nameLabel.font); name.setColour (juce::CaretComponent::caretColourId, menuLit (soundColours().c)); showName();
    nameLabel.fitJustification = juce::Justification::centredLeft;
    nameLabel.lead = 16.0f; nameLabel.setBounds (name.getBounds().withLeft (name.getX() - 16));
    if (onLaid) onLaid();
}
void ExportBar::resized()
{
    if (night()) { resizedNight(); return; }
    for (auto* c : std::initializer_list<juce::Component*> { &fadL, &fadR, &how, &pitch, &keyBox }) c->setVisible (false);
    level.column = false; level.nightFont = 14.5f;
    const bool nt = night();
    for (auto* c : std::initializer_list<juce::Component*> { &format, &savePreset, &saveSound }) c->setVisible (! nt);
    for (auto* c : std::initializer_list<juce::Component*> { &knobL, &knobR }) c->setVisible (nt && ctx.simpleView());   // (Advanced has them in the panel)
    exportN.setVisible (nt);
    nameLabel.setVisible (nt && ! name.hasKeyboardFocus (true));
    if (nt)
    {
        // the mockups: Balance (or Mix) and Output on the left, Soft clip / Normalize / Off; on the right the name and Auto,
        // Drag to DAW, Export (the main action, lit)
        const int cy = getHeight() / 2;
        int x = 4;
        if (ctx.simpleView()) for (auto* k : { &knobL, &knobR })
        {
            const int w = juce::jmax (100, (int) k->idealCompactWidth() + 12);
            k->setBounds (x, cy - 16, w, 32);
            x += w + 8;
        }
        x += 14;
        const int lw = (int) level.idealNightWidth() + 2;
        level.setBounds (x, cy - 16, lw, 32);
        int rx = getWidth() - 8;
        exportN.setBounds (rx - 176, cy - 20, 176, 40); rx -= 176 + 30;
        dragTile->setBounds (rx - 150, cy - 19, 150, 38); rx -= 150 + 12;
        autoName.setBounds (rx - 50, cy - 12, 50, 24); rx -= 50 + 8;
        name.setBounds (rx - 176, cy - 17, 176, 34);
        name.setJustification (juce::Justification::centred);
        name.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
        name.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        name.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
        nameLabel.font = body (15.0f, true);
        nameLabel.colour = text();
        nameLabel.fitJustification = juce::Justification::centred;
        nameLabel.setBounds (name.getBounds().reduced (14, 0));
        nameLabel.toFront (false);
        return;
    }
    auto row = getLocalBounds().reduced (16, 0).withSizeKeepingCentre (getWidth() - 32, 32);
    row.removeFromLeft (70);
    name.setBounds (row.removeFromLeft (200));
    row.removeFromLeft (6);
    autoName.setBounds (row.removeFromLeft (52));
    saveSound.setBounds (row.removeFromRight (120));
    row.removeFromRight (8);
    dragTile->setBounds (row.removeFromRight (190).withSizeKeepingCentre (190, 38));
    row.removeFromRight (8);
    savePreset.setBounds (row.removeFromRight (100));
    row.removeFromRight (8);
    format.setBounds (row.removeFromRight (190));
    row.removeFromRight (8);
    level.setBounds (row.removeFromRight (226));
}

// ---- Overlays -------------------------------------------------------------------------------------------------------------------------
Overlay::Overlay()
{
    done.lit = true;
    done.litColour = juce::Colour (0xffe7eae5);
    done.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (done);
}
juce::Rectangle<int> Overlay::box() const { return getLocalBounds().reduced (40, 34); }
void Overlay::paint (juce::Graphics& g)
{
    // V11: night has no card behind an overlay, so it gets a solid black page (the plug-in no longer shows through the text)
    g.fillAll (nightMode() ? page() : juce::Colours::black.withAlpha (0.55f));
    drawCard (g, box().toFloat(), colour, true);
    g.setColour (text());
    g.setFont (heading (30.0f));
    g.drawText (title, box().reduced (20, 0).withTrimmedTop (18).removeFromTop (34), juce::Justification::centredLeft);
}
void Overlay::mouseUp (const juce::MouseEvent&) {}

// Splitter screen: the bands as a strip (or the full spectrum), each band's own effects underneath.
struct SplitterOverlay::Strip final : public juce::Component
{
    explicit Strip (SplitterOverlay& o) : owner (o) { setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); }
    float x (double f) const { return (float) (std::log10 (f / 20.0) / 3.0) * (float) getWidth(); }
    void paint (juce::Graphics& g) override
    {
        auto* sp = owner.splitter();
        if (sp == nullptr) return;
        const int nb = sp->numBands();
        const double edges[] { 20.0, sp->crossover (0), nb == 3 ? (double) sp->crossover (1) : 20000.0, 20000.0 };
        for (int b = 0; b < nb; ++b)
        {
            const auto c = bandColour (nb == 2 && b == 1 ? 2 : b);
            auto r = juce::Rectangle<float> (x (edges[b]), 8.0f, x (edges[b + 1]) - x (edges[b]), 32.0f);
            g.setColour (c.withAlpha (0.2f));
            g.fillRect (r);
            g.setColour (c);
            if (! night()) g.drawRect (r, 1.0f);
            g.setFont (heading (17.0f));
            const juce::String names[] { "LOW", nb == 2 ? "HIGH" : "MID", "HIGH" };
            g.drawText (names[b], r.reduced (10, 0), juce::Justification::centredLeft);
        }
        for (int i = 0; i < nb - 1; ++i)
        {
            const float px = x (sp->crossover (i));
            g.setColour (text());
            g.fillRect (px - 1.5f, 0.0f, 3.0f, 48.0f);
            const auto label = formatHz (sp->crossover (i));
            auto box = juce::Rectangle<float> (px - 36.0f, 47.0f, 72.0f, 17.0f);
            g.setColour (control());
            g.fillRoundedRectangle (box, 4.0f);
            g.setColour (text());
            g.setFont (mono (12.0f));
            g.drawText (label, box, juce::Justification::centred);
        }
        g.setColour (dim());
        g.setFont (mono (10.5f));
        g.drawText ("20 Hz", 0, 50, 60, 14, juce::Justification::left);
        g.drawText ("20 kHz", getWidth() - 60, 50, 60, 14, juce::Justification::right);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        auto* sp = owner.splitter();
        dragging = 0;
        if (sp != nullptr && sp->numBands() == 3 && std::abs (e.position.x - x (sp->crossover (1))) < std::abs (e.position.x - x (sp->crossover (0)))) dragging = 1;
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        auto* sp = owner.splitter();
        if (sp == nullptr) return;
        double f = juce::jlimit (30.0, 16000.0, 20.0 * std::pow (10.0, 3.0 * e.position.x / juce::jmax (1, getWidth())));
        if (sp->numBands() == 3) f = dragging == 0 ? juce::jmin (f, (double) sp->crossover (1) / 1.25) : juce::jmax (f, (double) sp->crossover (0) * 1.25);
        const int d = dragging;
        owner.ctx.edit ([sp, d, f] (Settings&) { sp->params[(size_t) d].value = (float) f; });
        repaint();
        owner.graph.repaint();
    }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        // type the Hz
        auto* sp = owner.splitter();
        if (sp == nullptr) return;
        mouseDown (e);
        const int d = dragging;
        auto* w = question (*this, "Crossover", "Type the frequency (e.g. 120, 1.5k)");
        w->addTextEditor ("hz", formatHz (sp->crossover (d))); if (night()) typeLook (*w->getTextEditor ("hz"), soundColours().c, juce::Justification::centredLeft, menuBack());
        w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<Strip> safe (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w, sp, d] (int r)
        {
            if (safe == nullptr || r != 1) return;
            const float hz = triad::ui::parseHz (w->getTextEditorContents ("hz"));
            if (hz > 0) safe->owner.ctx.edit ([sp, d, hz] (Settings&) { sp->params[(size_t) d].value = juce::jlimit (30.0f, 16000.0f, hz); });
            safe->repaint();
        }), true);
    }
    SplitterOverlay& owner;
    int dragging = 0;
};

struct SplitterOverlay::Lane final : public juce::Component
{
    Lane (SplitterOverlay& o, int b)
        : owner (o), band (b),
          level ("LEVEL", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }),
          area (o.ctx, [&o, b]() -> Chain* { auto* sp = o.splitter(); return sp != nullptr ? &sp->bandChains[(size_t) b] : nullptr; }, colourFor (o, b), "")
    {
        auto* sp = o.splitter();
        level.setRange (-24.0, 12.0, 0.1);
        level.colour = colourFor (o, b);
        if (sp != nullptr) level.setValue (sp->bandLevelDb[(size_t) b], juce::dontSendNotification);
        level.onValueChange = [this] { const float v = (float) level.getValue(); auto* s = owner.splitter(); owner.ctx.edit ([s, v, this] (Settings&) { if (s) s->bandLevelDb[(size_t) band] = v; }); };
        addAndMakeVisible (level);
        for (auto* btn : { &mute, &solo }) { btn->textSize = 11.0f; addAndMakeVisible (*btn); }
        mute.onClick = [this] { auto* s = owner.splitter(); owner.ctx.edit ([s, this] (Settings&) { if (s) s->mute[(size_t) band] = ! s->mute[(size_t) band]; }); update(); };
        solo.onClick = [this] { auto* s = owner.splitter(); owner.ctx.edit ([s, this] (Settings&) { if (s) s->solo[(size_t) band] = ! s->solo[(size_t) band]; }); update(); };
        area.chainView.colour = colourFor (o, b);
        area.card.colour = colourFor (o, b);
        addAndMakeVisible (area);
        area.rebuild();
        update();
    }
    static juce::Colour colourFor (SplitterOverlay& o, int b)
    {
        auto* sp = o.splitter();
        return bandColour (sp != nullptr && sp->numBands() == 2 && b == 1 ? 2 : b);
    }
    void update()
    {
        auto* sp = owner.splitter();
        if (sp == nullptr) return;
        mute.lit = sp->mute[(size_t) band]; mute.litColour = juce::Colour (0xffe8705c);
        solo.lit = sp->solo[(size_t) band]; solo.litColour = triad::ui::soloColour;
        mute.repaint(); solo.repaint();
    }
    void paint (juce::Graphics& g) override
    {
        auto* sp = owner.splitter();
        if (sp == nullptr) return;
        const auto c = colourFor (owner, band);
        auto r = getLocalBounds().toFloat();
        g.setColour (night() ? slab() : control());   // (night: no borders, no coloured bar: the name is lit)
        g.fillRoundedRectangle (r, night() ? 14.0f : 8.0f);
        if (! night()) { g.setColour (line()); g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f); }
        g.setColour (c);
        if (! night()) g.fillRoundedRectangle (r.getX(), r.getY(), r.getWidth(), 4.0f, 2.0f);
        const int nb = sp->numBands();
        const juce::String names[] { "LOW", nb == 2 ? "HIGH" : "MID", "HIGH" };
        g.setFont (heading (24.0f));
        g.drawText (names[band], 12, 12, 120, 26, juce::Justification::centredLeft);
        g.setColour (dim());
        g.setFont (mono (11.0f));
        juce::String range;
        if (band == 0) range = "20 Hz - " + formatHz (sp->crossover (0));
        else if (band == nb - 1) range = "above " + formatHz (sp->crossover (nb - 2));
        else range = formatHz (sp->crossover (0)) + " - " + formatHz (sp->crossover (1));
        g.drawText (range, 12, 38, 160, 14, juce::Justification::centredLeft);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (10, 8);
        auto top = r.removeFromTop (58);
        level.setBounds (top.removeFromRight (64));
        top.removeFromRight (4);
        solo.setBounds (top.removeFromRight (28).withSizeKeepingCentre (28, 26));
        top.removeFromRight (4);
        mute.setBounds (top.removeFromRight (28).withSizeKeepingCentre (28, 26));
        area.setBounds (r);
    }
    SplitterOverlay& owner;
    int band;
    ArcKnob level;
    FlatButton mute { "M" }, solo { "S" };
    ChainArea area;
};

SplitterOverlay::SplitterOverlay (Context& c, Chain* ch, int i, const juce::String& t, juce::Colour col) : ctx (c), chain (ch), index (i)
{
    title = t;
    colour = col;
    strip = std::make_unique<Strip> (*this);
    addAndMakeVisible (*strip);
    graph.large = true;
    graph.splitter = splitter();
    graph.onChange = [this] { ctx.proc.settingsChanged(); strip->repaint(); for (auto& l : lanes) l->repaint(); };
    addChildComponent (graph);
    addAndMakeVisible (bands);
    bands.setSelected (splitter() != nullptr && splitter()->three ? 1 : 0);
    bands.onChange = [this] (int sel)
    {
        auto* old = splitter();
        if (old == nullptr || (sel == 1) == old->three) return;
        ctx.edit ([this, old, sel] (Settings&)
        {
            auto n = std::make_unique<SplitterEffect> (sel == 1);
            n->on = old->on; n->mode = old->mode; n->slopes = old->slopes;
            if (sel == 1) { n->params[0].value = juce::jmin (old->crossover (0), 400.0f); n->params[1].value = 1500.0f; n->bandChains[0] = old->bandChains[0]; n->bandChains[2] = old->bandChains[1]; }
            else { n->params[0].value = old->crossover (0); n->bandChains[0] = old->bandChains[0]; n->bandChains[1] = old->bandChains[2]; }
            chain->effects[(size_t) index] = std::move (n);
        });
        graph.splitter = splitter();
        rebuild();
    };
    for (auto* b : { &spectrumButton, &slope }) { b->textSize = 12.0f; addAndMakeVisible (*b); }
    spectrumButton.onClick = [this]
    {
        spectrum = ! spectrum;
        spectrumButton.setButtonText (spectrum ? "Hide spectrum" : "See spectrum");
        graph.setVisible (spectrum);
        strip->setVisible (! spectrum);
        resized();
    };
    slope.onClick = [this]
    {
        auto* sp = splitter();
        ctx.edit ([sp] (Settings&) { if (sp) { const int to = sp->slopes[0] == 8 ? 4 : 8; sp->setSlope (0, to); sp->setSlope (1, to); } });
        slope.setButtonText (juce::String (Slope::db (sp != nullptr ? sp->slopes[0] : 4)) + " dB/oct");
    };
    if (auto* sp = splitter()) slope.setButtonText (juce::String (Slope::db (sp->slopes[0])) + " dB/oct");
    rebuild();
}
SplitterOverlay::~SplitterOverlay() = default;
SplitterEffect* SplitterOverlay::splitter() const
{
    return chain != nullptr && index >= 0 && index < (int) chain->effects.size() ? dynamic_cast<SplitterEffect*> (chain->effects[(size_t) index].get()) : nullptr;
}
void SplitterOverlay::rebuild()
{
    lanes.clear();
    if (auto* sp = splitter())
        for (int b = 0; b < sp->numBands(); ++b)
        {
            lanes.push_back (std::make_unique<Lane> (*this, b));
            addAndMakeVisible (*lanes.back());
        }
    resized();
    repaint();
}
void SplitterOverlay::paint (juce::Graphics& g)
{
    Overlay::paint (g);
    g.setColour (dim());
    g.setFont (mono (11.0f));
    auto bx = box().reduced (20, 0);
    if (! spectrum) g.drawText ("CROSSOVER  drag a divider, double-click to type the Hz", bx.getX(), strip->getY() - 18, 420, 14, juce::Justification::left);
    else g.drawText ("CROSSOVER  drag a node", bx.getX(), graph.getY() - 18, 300, 14, juce::Justification::left);
    g.drawText (lookText ("BANDS"), bands.getX() - 52, bands.getY(), 48, bands.getHeight(), juce::Justification::centredRight);
}
void SplitterOverlay::resized()
{
    auto r = box().reduced (20, 0).withTrimmedTop (18);
    auto top = r.removeFromTop (34);
    done.setBounds (top.removeFromRight (70));
    top.removeFromRight (8);
    spectrumButton.setBounds (top.removeFromRight (118));
    top.removeFromRight (8);
    slope.setBounds (top.removeFromRight (92));
    top.removeFromRight (8);
    bands.setBounds (top.removeFromRight (290).reduced (0, 2));
    r.removeFromTop (30);
    if (spectrum) graph.setBounds (r.removeFromTop (230));
    else strip->setBounds (r.removeFromTop (68));
    r.removeFromTop (14);
    r.removeFromBottom (18);
    const int n = juce::jmax (1, (int) lanes.size());
    const int w = (r.getWidth() - (n - 1) * 12) / n;
    for (auto& l : lanes) { l->setBounds (r.removeFromLeft (w)); r.removeFromLeft (12); }
}

// Trim screen: both cuts zoomed in to the sample, and the seam.
TrimOverlay::TrimOverlay (Context& c) : ctx (c)
{
    title = "TRIM  ZOOMED IN";
    for (auto* w : { &hitWave, &bodyWave, &seamWave }) { w->showRuler = true; addAndMakeVisible (*w); }
    for (auto* b : { &hitIn, &hitOut, &bodyIn, &bodyOut, &resetHit, &resetBody, &snap }) { b->textSize = 11.5f; addAndMakeVisible (*b); }
    hitIn.onClick = [this] { hitWave.zoomIn(); repaint(); };     hitOut.onClick = [this] { hitWave.zoomOut(); repaint(); };
    bodyIn.onClick = [this] { bodyWave.zoomIn(); repaint(); };   bodyOut.onClick = [this] { bodyWave.zoomOut(); repaint(); };
    resetHit.onClick = [this] { ctx.edit ([] (Settings& s) { s.keepMs = -1.0f; }); };
    resetBody.onClick = [this] { ctx.edit ([] (Settings& s) { s.bodyStartMs = -1.0f; }); };
    snap.onClick = [this] { ctx.edit ([] (Settings& s) { s.snapZero = ! s.snapZero; }); refresh(); };
    hitWave.onMarkerMoved = [this] (int, double pos)
    {
        const auto& s = ctx.proc.getSettings();
        const auto& snd = ctx.proc.getSound (s.swapped ? 1 : 0);
        const double speed = std::pow (2.0, (shown != nullptr ? shown->info.hitShift : 0.0f) / 12.0);
        const float ms = (float) juce::jlimit (1.0, 500.0, (pos - snd.analysis.onset) / snd.sampleRate / speed * 1000.0);
        ctx.edit ([ms] (Settings& st) { st.keepMs = ms; });
    };
    bodyWave.onMarkerMoved = [this] (int, double pos)
    {
        const auto& s = ctx.proc.getSettings();
        const auto& snd = ctx.proc.getSound (s.swapped ? 0 : 1);
        const float ms = (float) juce::jmax (0.0, (pos - snd.analysis.onset) / snd.sampleRate * 1000.0);
        ctx.edit ([ms] (Settings& st) { st.bodyStartMs = ms; });
    };
    seamWave.onMarkerMoved = [this] (int, double pos)
    {
        if (shown == nullptr) return;
        const float ms = (float) juce::jlimit (1.0, 500.0, pos / shown->sampleRate * 1000.0);
        ctx.edit ([ms] (Settings& st) { st.keepMs = ms; });
    };
    refresh();
    const auto& s = ctx.proc.getSettings();
    const auto& hit = ctx.proc.getSound (s.swapped ? 1 : 0);
    const auto& body = ctx.proc.getSound (s.swapped ? 0 : 1);
    if (hit.loaded()) hitWave.setView (hit.analysis.onset - 0.001 * hit.sampleRate, hit.analysis.onset + 0.06 * hit.sampleRate);
    if (body.loaded()) bodyWave.setView (body.analysis.onset - 0.001 * body.sampleRate, body.analysis.onset + 0.06 * body.sampleRate);
    if (shown != nullptr) seamWave.setView (shown->info.stitchSample - 0.02 * shown->sampleRate, shown->info.stitchSample + 0.02 * shown->sampleRate);
    startTimerHz (10);
}
void TrimOverlay::timerCallback()
{
    if (ctx.rendered != shown) refresh();
}
void TrimOverlay::refresh()
{
    shown = ctx.rendered;
    const auto& s = ctx.proc.getSettings();
    const int hi = s.swapped ? 1 : 0, bi = 1 - hi;
    const auto& hit = ctx.proc.getSound (hi);
    const auto& body = ctx.proc.getSound (bi);
    hitWave.setAudio (hit.loaded() ? &hit.audio : nullptr, hit.sampleRate);
    bodyWave.setAudio (body.loaded() ? &body.audio : nullptr, body.sampleRate);
    hitWave.colour = soundColours()[hi];
    bodyWave.colour = soundColours()[bi];
    for (auto* w : { &hitWave, &bodyWave, &seamWave }) w->snapToZero = s.snapZero;
    snap.tinted = s.snapZero;
    snap.litColour = soundColours().c;
    snap.setButtonText (s.snapZero ? juce::String::fromUTF8 ("Snap to zero crossing \xe2\x9c\x93") : "Snap to zero crossing (off)");
    setupMarkers();
    if (shown != nullptr && shown->audio.getNumSamples() > 0)
    {
        seamWave.setAudio (&shown->audio, shown->sampleRate);
        seamWave.split = shown->info.stitchSample;
        seamWave.colour = soundColours()[hi];
        seamWave.colourAfter = soundColours()[bi];
        seamWave.markers = { { (double) shown->info.stitchSample, soundColours().c, "stitch " + msText (shown->info.keepMs), true } };
        const double x = s.xfadeMs / 1000.0 * shown->sampleRate;
        seamWave.shades = { { shown->info.stitchSample - x / 2, shown->info.stitchSample + x / 2, soundColours().c.withAlpha (0.18f) } };
    }
    repaint();
}
void TrimOverlay::setupMarkers()
{
    const auto& s = ctx.proc.getSettings();
    const auto& info = shown != nullptr ? shown->info : RenderInfo();
    const auto& hit = ctx.proc.getSound (s.swapped ? 1 : 0);
    const auto& body = ctx.proc.getSound (s.swapped ? 0 : 1);
    hitWave.markers.clear(); hitWave.shades.clear(); hitWave.fades.clear();
    bodyWave.markers.clear(); bodyWave.shades.clear(); bodyWave.fades.clear();
    if (hit.loaded())
    {
        const double speed = std::pow (2.0, info.hitShift / 12.0);
        const double cut = hit.analysis.onset + info.keepMs / 1000.0 * hit.sampleRate * speed;
        hitWave.shades.push_back ({ (double) hit.analysis.onset, cut, hitWave.colour.withAlpha (0.14f) });
        const double f = juce::jmax (s.fadeMs, s.xfadeMs) / 1000.0 * hit.sampleRate * speed, half = s.xfadeMs / 2000.0 * hit.sampleRate * speed;
        hitWave.fades.push_back ({ cut + half - f, cut + half, true });
        hitWave.markers.push_back ({ cut, text(), "keep " + msText (info.keepMs), true });
    }
    if (body.loaded())
    {
        const double start = body.analysis.onset + info.bodyStartMs / 1000.0 * body.sampleRate;
        bodyWave.shades.push_back ({ 0, start, field().withAlpha (0.7f) });
        const double x = s.xfadeMs / 1000.0 * body.sampleRate;
        bodyWave.fades.push_back ({ start - x / 2, start + x / 2, false });
        bodyWave.markers.push_back ({ start, text(), "start " + msText (info.bodyStartMs), true });
    }
}
void TrimOverlay::paint (juce::Graphics& g)
{
    Overlay::paint (g);
    const auto& s = ctx.proc.getSettings();
    const int hi = s.swapped ? 1 : 0;
    auto label = [&] (WaveView& w, const juce::String& t, juce::Colour c, FlatButton& outB)
    {
        auto box = w.getBounds().expanded (10, 40).withTrimmedBottom (34).toFloat();
        g.setColour (field());
        g.fillRoundedRectangle (w.getBounds().expanded (8, 6).toFloat(), 6.0f);
        g.setColour (c);
        g.setFont (heading (22.0f));
        g.drawText (t, (int) box.getX(), (int) box.getY(), 420, 28, juce::Justification::centredLeft);
        g.setColour (dim());
        g.setFont (mono (11.0f));
        g.drawText ("ZOOM " + w.zoomText(), outB.getX() - 110, outB.getY(), 104, outB.getHeight(), juce::Justification::centredRight);
    };
    label (hitWave, "SOUND " + juce::String (hi == 0 ? "A" : "B") + "  KEEP THE HIT", soundColours()[hi], hitOut);
    label (bodyWave, "SOUND " + juce::String (hi == 0 ? "B" : "A") + "  DROP ITS CLICK", soundColours()[1 - hi], bodyOut);
    g.setColour (field());
    g.fillRoundedRectangle (seamWave.getBounds().expanded (8, 6).toFloat(), 6.0f);
    g.setColour (soundColours().c);
    g.setFont (heading (22.0f));
    g.drawText (lookText ("THE SEAM  NO CLICK, NO CLIP"), seamWave.getX() - 2, seamWave.getY() - 36, 500, 28, juce::Justification::centredLeft);
    g.setColour (dim());
    g.setFont (mono (11.0f));
    g.drawText ("Scroll or pinch to zoom, drag to move. Lines snap to zero crossings (hold " SS_ALT " to place them freely).",
                seamWave.getX(), seamWave.getBottom() + 10, seamWave.getWidth(), 14, juce::Justification::left);
}
void TrimOverlay::resized()
{
    auto r = box().reduced (24, 0).withTrimmedTop (18);
    done.setBounds (r.removeFromTop (34).removeFromRight (70));
    r.removeFromTop (16);
    auto top = r.removeFromTop ((r.getHeight() - 60) / 2);
    auto left = top.removeFromLeft (top.getWidth() / 2 - 8);
    top.removeFromLeft (16);
    auto layout = [] (juce::Rectangle<int> a, WaveView& w, FlatButton& out, FlatButton& in, FlatButton& reset)
    {
        auto head = a.removeFromTop (30);
        in.setBounds (head.removeFromRight (26).withSizeKeepingCentre (26, 24));
        head.removeFromRight (4);
        out.setBounds (head.removeFromRight (26).withSizeKeepingCentre (26, 24));
        auto foot = a.removeFromBottom (30);
        reset.setBounds (foot.removeFromRight (150).withSizeKeepingCentre (150, 26));
        w.setBounds (a.reduced (8, 10));
    };
    layout (left, hitWave, hitOut, hitIn, resetHit);
    layout (top, bodyWave, bodyOut, bodyIn, resetBody);
    snap.setBounds (resetHit.getX() - 200, resetHit.getY(), 190, 26);
    r.removeFromTop (44);
    seamWave.setBounds (r.withTrimmedBottom (40).reduced (8, 6));
}

}
