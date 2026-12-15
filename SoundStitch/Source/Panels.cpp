#include "Panels.h"

namespace ss::ui
{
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
void setKnob (ArcKnob& k, double v)
{
    if (k.isMouseButtonDown()) return;
    k.setValue (v, juce::dontSendNotification);
    k.repaint();
}
}

// ---- ChainView ---------------------------------------------------------------------------------------------------------------
struct ChainView::Row final : public juce::Component
{
    Row (ChainView& o, int i) : owner (o), index (i)
    {
        if (auto* sp = splitter())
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
    int idealHeight() const { return graph != nullptr ? 34 + 104 : 34; }
    void resized() override
    {
        if (graph != nullptr)
        {
            auto r = getLocalBounds().withTrimmedTop (34).reduced (8, 4);
            spectrum.setBounds (r.removeFromBottom (20).removeFromRight (96));
            graph->setBounds (r.withTrimmedBottom (2));
        }
    }
    void paint (juce::Graphics& g) override
    {
        auto* e = effect();
        if (e == nullptr) return;
        const bool sel = owner.selected == index;
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (sel ? control() : field());
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (sel ? owner.colour : line());
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
        auto top = getLocalBounds().removeFromTop (34);
        g.setColour (e->on ? owner.colour : line());
        g.fillEllipse (top.getX() + 12.0f, top.getCentreY() - 5.0f, 10.0f, 10.0f);
        g.setColour (e->on ? text() : dim());
        g.setFont (heading (17.0f));
        g.drawText (e->type, top.withTrimmedLeft (32).withTrimmedRight (110), juce::Justification::centredLeft);
        g.setColour (dim());
        g.setFont (mono (11.0f));
        if (e->modes.size() > 0 && ! e->isSplitter()) g.drawText (e->modes[e->mode], top.withTrimmedRight (30), juce::Justification::centredRight);
        g.drawText (juce::String::fromUTF8 ("\xe2\x8b\xae\xe2\x8b\xae"), top.removeFromRight (26), juce::Justification::centred);
        if (dragTarget >= 0)
        {
            g.setColour (owner.colour);
            g.fillRect (0.0f, 0.0f, r.getWidth(), 2.0f);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override { dragged = false; downY = e.getScreenY(); juce::ignoreUnused (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (std::abs (e.getScreenY() - downY) > 6) dragged = true;
        if (! dragged) return;
        // where it would land
        const int y = owner.getLocalPoint (this, e.getPosition()).y;
        int target = (int) owner.rows.size() - 1;
        for (size_t i = 0; i < owner.rows.size(); ++i)
            if (y < owner.rows[i]->getBounds().getCentreY()) { target = (int) i; break; }
        dragTarget = target;
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        setMouseCursor (juce::MouseCursor::NormalCursor);
        if (dragged)
        {
            const int t = dragTarget;
            dragTarget = -1;
            if (t >= 0 && t != index) { owner.moveEffect (index, t); return; }
            repaint();
            return;
        }
        if (e.mods.isPopupMenu()) { showMenu(); return; }
        if (e.y < 34 && e.x < 32)
        {
            owner.ctx.edit ([this] (Settings&) { if (auto* fx = effect()) fx->on = ! fx->on; });
            owner.rebuild();
            return;
        }
        if (e.y < 34)
        {
            owner.selected = index;
            for (auto& r : owner.rows) r->repaint();
            if (owner.onSelectionChanged) owner.onSelectionChanged();
        }
    }
    void showMenu()
    {
        juce::PopupMenu m;
        m.addItem (1, "Move up", index > 0);
        m.addItem (2, "Move down", index < (int) owner.rows.size() - 1);
        m.addItem (3, "Duplicate");
        m.addSeparator();
        m.addItem (4, "Remove");
        juce::Component::SafePointer<ChainView> safe (&owner);
        const int idx = index;
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe, idx] (int r)
        {
            if (safe == nullptr || r == 0) return;
            auto& o = *safe;
            if (r == 1) o.moveEffect (idx, idx - 1);
            else if (r == 2) o.moveEffect (idx, idx + 1);
            else if (r == 3)
            {
                o.ctx.edit ([&o, idx] (Settings&) { auto* c = o.chain(); c->effects.insert (c->effects.begin() + idx + 1, c->effects[(size_t) idx]->clone()); });
                o.selected = idx + 1;
                o.rebuild();
            }
            else if (r == 4)
            {
                o.ctx.edit ([&o, idx] (Settings&) { auto* c = o.chain(); c->effects.erase (c->effects.begin() + idx); });
                o.selected = juce::jmax (0, idx - 1);
                o.rebuild();
            }
        });
    }
    ChainView& owner;
    int index;
    std::unique_ptr<SplitterGraph> graph;
    FlatButton spectrum { "See spectrum" };
    bool dragged = false;
    int downY = 0, dragTarget = -1;
};

ChainView::ChainView (Context& c, std::function<Chain*()> ch, juce::Colour col) : colour (col), ctx (c), getChain (std::move (ch))
{
    plus.dashed = true;
    plus.bigText = true;
    plus.textSize = 24.0f;
    plus.setTooltip ("Add an effect");
    plus.onClick = [this] { showAddMenu(); };
    addAndMakeVisible (plus);
}
ChainView::~ChainView() = default;
void ChainView::rebuild()
{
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
int ChainView::getIdealHeight() const
{
    int h = 0;
    for (const auto& r : rows) h += r->idealHeight() + 5;
    return h + 40;
}
void ChainView::resized()
{
    int y = 0;
    for (auto& r : rows)
    {
        r->setBounds (0, y, getWidth(), r->idealHeight());
        y += r->idealHeight() + 5;
    }
    plus.setBounds (0, y, getWidth(), 36);
}
void ChainView::showAddMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("ADD AN EFFECT");
    const auto& list = effectList();
    for (int i = 0; i < (int) list.size(); ++i)
    {
        if (i == 10) m.addColumnBreak();
        triad::ui::addItemWithRight (m, i + 1, list[(size_t) i].name, list[(size_t) i].description);
    }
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
            c->effects.push_back (createEffect (type));
            newIndex = (int) c->effects.size() - 1;
        });
        safe->selected = newIndex;
        safe->rebuild();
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
    selected = to;
    rebuild();
}

// ---- EffectCard ------------------------------------------------------------------------------------------------------------------
EffectCard::EffectCard (Context& c, juce::Colour col) : colour (col), ctx (c)
{
    addChildComponent (modeBox);
    modeBox.onChange = [this]
    {
        const int m = modeBox.getSelectedItemIndex();
        ctx.edit ([this, m] (Settings&) { if (auto* e = effect()) e->mode = juce::jmax (0, m); });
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
    eqGraph.onChange = [this] { ctx.proc.settingsChanged(); refreshEqControls(); };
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
    chain = c;
    index = i;
    build();
}
int EffectCard::getIdealHeight() const
{
    auto* e = effect();
    if (e == nullptr) return 0;
    if (e->isEq()) return 36 + 124 + 6 + 26 + 6 + 78 + 10;
    return 36 + 78 + 12;
}
void EffectCard::build()
{
    knobs.clear();
    bandTabs.clear();
    auto* e = effect();
    setVisible (e != nullptr);
    if (e == nullptr) return;
    modeBox.clear (juce::dontSendNotification);
    for (int m = 0; m < e->modes.size(); ++m) modeBox.addItem (e->modes[m], m + 1);
    modeBox.setSelectedItemIndex (e->mode, juce::dontSendNotification);
    modeBox.setVisible (e->modes.size() > 1);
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
        for (int i = 0; i < (int) e->params.size(); ++i)
        {
            if (e->isSplitter() && i == 1 && ! static_cast<SplitterEffect*> (e)->three) break;
            auto prm = e->params[(size_t) i];
            auto k = std::make_unique<ArcKnob> (prm.name, [prm] (double v) mutable { prm.setNormalised ((float) v); return prm.text(); });
            k->colour = colour;
            k->setRange (0.0, 1.0);
            k->setValue (prm.normalised(), juce::dontSendNotification);
            { auto d = prm; d.value = d.def; k->defaultValue = d.normalised(); }
            k->onValueChange = [this, i, kk = k.get()]
            {
                const double v = kk->getValue();
                ctx.edit ([this, i, v] (Settings&) { if (auto* fx = effect()) if (i < (int) fx->params.size()) fx->params[(size_t) i].setNormalised ((float) v); });
            };
            addAndMakeVisible (*k);
            knobs.push_back (std::move (k));
        }
    }
    resized();
    repaint();
}
void EffectCard::refreshEqControls()
{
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
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (control());
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (line());
    g.drawRoundedRectangle (r, 8.0f, 1.0f);
    g.setColour (text());
    g.setFont (heading (20.0f));
    g.drawText (e->type, getLocalBounds().reduced (12, 0).removeFromTop (36), juce::Justification::centredLeft);
}
void EffectCard::resized()
{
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
        eqGraph.setBounds (r.removeFromTop (124));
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
    auto row = r.removeFromTop (78);
    if (e->isSplitter()) editBands.setBounds (row.removeFromRight (96).withSizeKeepingCentre (96, 28));
    const int n = juce::jmax (1, (int) knobs.size());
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
SoundPanel::SoundPanel (Context& c, int r)
    : ctx (c), role (r),
      k1 (r == 0 ? "KEEP" : "START", [] (double v) { return msText (v); }),
      k2 (r == 0 ? "FADE" : "LENGTH", r == 0 ? std::function<juce::String (double)> ([] (double v) { return msText (v); })
                                             : std::function<juce::String (double)> ([] (double v) { return v >= 3.99 ? juce::String ("full") : juce::String (v, 2) + " s"; })),
      k3 ("SEMITONES", [] (double v) { return semisText (v); }),
      chains (c, [this]() -> Chain* { auto& s = ctx.proc.editSettings(); return soundIndex() == 0 ? &s.chainA : &s.chainB; },
              juce::Colour (0xff9bd85c), "FX")
{
    addAndMakeVisible (wave);
    wave.onMarkerMoved = [this] (int, double pos)
    {
        const auto& snd = ctx.proc.getSound (soundIndex());
        const auto& info = ctx.rendered != nullptr ? ctx.rendered->info : RenderInfo();
        if (role == 0)
        {
            const double speed = std::pow (2.0, info.hitShift / 12.0);
            const float ms = (float) juce::jlimit (1.0, 500.0, (pos - snd.analysis.onset) / snd.sampleRate / speed * 1000.0);
            ctx.edit ([ms] (Settings& s) { s.keepMs = ms; });
        }
        else
        {
            const float ms = (float) juce::jmax (0.0, (pos - snd.analysis.onset) / snd.sampleRate * 1000.0);
            ctx.edit ([ms] (Settings& s) { s.bodyStartMs = ms; });
        }
    };
    for (auto* b : { &loadButton, &zoomOut, &zoomIn, &trim, &autoTag }) { b->textSize = 11.0f; addAndMakeVisible (*b); }
    loadButton.onClick = [this] { browse(); };
    zoomIn.onClick = [this] { wave.zoomIn(); };
    zoomOut.onClick = [this] { wave.zoomOut(); };
    zoomIn.setTooltip ("Zoom in (or scroll / pinch on the waveform)");
    trim.onClick = [this] { if (ctx.openTrim) ctx.openTrim(); };
    trim.setTooltip ("Open the big trim view: both cuts, zoomed in to the sample");
    autoTag.onClick = [this]
    {
        ctx.edit ([this] (Settings& s) { if (role == 0) s.keepMs = -1.0f; else s.bodyStartMs = -1.0f; });
    };
    autoTag.setTooltip ("Back to the automatic cut");
    for (auto* k : { &k1, &k2, &k3 }) addAndMakeVisible (*k);
    if (role == 0)
    {
        k1.setRange (2.0, 80.0, 0.1);
        k1.onValueChange = [this] { const float v = (float) k1.getValue(); ctx.edit ([v] (Settings& s) { s.keepMs = v; }); };
        k1.onReset = [this] { ctx.edit ([] (Settings& s) { s.keepMs = -1.0f; }); };
        k2.setRange (1.0, 40.0, 0.1);
        k2.defaultValue = 6.0;
        k2.onValueChange = [this] { const float v = (float) k2.getValue(); ctx.edit ([v] (Settings& s) { s.fadeMs = v; }); };
    }
    else
    {
        k1.setRange (0.0, 60.0, 0.1);
        k1.onValueChange = [this] { const float v = (float) k1.getValue(); ctx.edit ([v] (Settings& s) { s.bodyStartMs = v; }); };
        k1.onReset = [this] { ctx.edit ([] (Settings& s) { s.bodyStartMs = -1.0f; }); };
        k2.setRange (0.1, 4.0, 0.01);
        k2.defaultValue = 4.0;
        k2.onValueChange = [this] { const float v = (float) k2.getValue(); ctx.edit ([v] (Settings& s) { s.bodyLengthS = v >= 3.99f ? 0.0f : v; }); };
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
    addAndMakeVisible (chains);
    chains.chainView.splitterTitle = role == 0 ? "SPLITTER" : "SPLITTER";
}
int SoundPanel::soundIndex() const
{
    const bool swapped = ctx.proc.getSettings().swapped;
    return swapped ? 1 - role : role;
}
void SoundPanel::refresh()
{
    const int idx = soundIndex();
    const auto& snd = ctx.proc.getSound (idx);
    const auto col = soundColours()[idx];
    const auto& s = ctx.proc.getSettings();
    const auto& info = ctx.rendered != nullptr ? ctx.rendered->info : RenderInfo();
    // a new sound: start zoomed in on the cut
    static std::map<const SoundPanel*, juce::String> seen;
    const auto id = snd.name + juce::String (snd.audio.getNumSamples()) + juce::String (idx);
    const bool newSound = seen[this] != id;
    seen[this] = id;
    wave.setAudio (snd.loaded() ? &snd.audio : nullptr, snd.sampleRate);
    wave.colour = col;
    wave.snapToZero = s.snapZero;
    if (newSound && snd.loaded())
    {
        const double on = snd.analysis.onset;
        if (role == 0) wave.setView (on - 0.002 * snd.sampleRate, on + 0.11 * snd.sampleRate);
        else wave.setView (on - 0.002 * snd.sampleRate, on + 0.45 * snd.sampleRate);
    }
    updateMarkers();
    for (auto* k : { &k1, &k2, &k3 }) k->colour = col;
    chains.chainView.colour = col;
    chains.card.colour = col;
    if (role == 0)
    {
        setKnob (k1, s.keepMs > 0 ? s.keepMs : info.keepMs);
        setKnob (k2, s.fadeMs);
        setKnob (k3, s.keyAuto ? info.hitShift : (idx == 0 ? s.semisA : s.semisB));
    }
    else
    {
        setKnob (k1, s.bodyStartMs >= 0 ? s.bodyStartMs : info.bodyStartMs);
        setKnob (k2, s.bodyLengthS <= 0.01f ? 4.0 : s.bodyLengthS);
        setKnob (k3, s.keyAuto ? info.bodyShift : (idx == 0 ? s.semisA : s.semisB));
    }
    k3.format = [auto_ = s.keyAuto] (double v) { return (auto_ ? juce::String ("auto ") : juce::String()) + semisText (v); };
    autoTag.tinted = role == 0 ? s.keepMs < 0 : s.bodyStartMs < 0;
    autoTag.litColour = col;
    autoTag.setButtonText (autoTag.tinted ? "AUTO-CUT" : "SET BY HAND");
    loadButton.setButtonText (snd.loaded() ? "Replace..." : "Load...");
    for (auto* c : std::initializer_list<juce::Component*> { &wave, &k1, &k2, &k3, &zoomIn, &zoomOut, &trim, &autoTag })
        c->setVisible (snd.loaded());
    static std::map<const SoundPanel*, juce::String> sig;
    const auto nowSig = chainSignature (chains.chainView.chain()) + juce::String (idx);
    if (sig[this] != nowSig) { sig[this] = nowSig; chains.rebuild(); }
    else for (auto* cmp : chains.chainView.getChildren()) cmp->repaint();
    resized();
    repaint();
}
void SoundPanel::updateMarkers()
{
    const auto& snd = ctx.proc.getSound (soundIndex());
    wave.markers.clear(); wave.shades.clear(); wave.fades.clear();
    if (! snd.loaded()) return;
    const auto col = soundColours()[soundIndex()];
    const auto& info = ctx.rendered != nullptr ? ctx.rendered->info : RenderInfo();
    const auto& s = ctx.proc.getSettings();
    const double on = snd.analysis.onset;
    if (role == 0)
    {
        const double speed = std::pow (2.0, info.hitShift / 12.0);
        const double cut = on + info.keepMs / 1000.0 * snd.sampleRate * speed;
        wave.shades.push_back ({ on, cut, col.withAlpha (0.14f) });
        wave.shades.push_back ({ cut, (double) snd.audio.getNumSamples(), field().withAlpha (0.55f) });
        const double f = juce::jmax (s.fadeMs, s.xfadeMs) / 1000.0 * snd.sampleRate * speed;
        wave.fades.push_back ({ cut + s.xfadeMs / 2000.0 * snd.sampleRate * speed - f, cut + s.xfadeMs / 2000.0 * snd.sampleRate * speed, true });
        wave.markers.push_back ({ cut, text(), msText (info.keepMs), true });
    }
    else
    {
        const double start = on + info.bodyStartMs / 1000.0 * snd.sampleRate;
        wave.shades.push_back ({ 0, start, field().withAlpha (0.7f) });
        wave.markers.push_back ({ start, text(), msText (info.bodyStartMs), true });
    }
}
void SoundPanel::paint (juce::Graphics& g)
{
    const int idx = soundIndex();
    const auto col = soundColours()[idx];
    const auto& snd = ctx.proc.getSound (idx);
    drawCard (g, getLocalBounds().toFloat(), col, false);
    auto r = getLocalBounds().reduced (16, 0).withTrimmedTop (16);
    g.setColour (dim());
    g.setFont (mono (11.0f));
    g.drawText (role == 0 ? "THE HIT" : "THE BODY", r.removeFromTop (14), juce::Justification::centredLeft);
    g.setColour (col);
    g.setFont (heading (30.0f));
    g.drawText (idx == 0 ? "SOUND A" : "SOUND B", r.removeFromTop (30), juce::Justification::centredLeft);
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
        g.drawText (role == 0 ? "We keep the hit from the front of it." : "We keep the body and drop its own click.", t.removeFromTop (24), juce::Justification::centred);
        g.setFont (mono (11.0f));
        g.drawText ("or click to browse  .wav .aif .flac .mp3", t.removeFromTop (20), juce::Justification::centred);
        return;
    }
    // the waveform box
    auto wb = waveBox.toFloat();
    g.setColour (field());
    g.fillRoundedRectangle (wb, 6.0f);
    g.setColour (line());
    g.drawRoundedRectangle (wb.reduced (0.5f), 6.0f, 1.0f);
    auto head = waveBox.reduced (8, 4).removeFromTop (20);
    head.removeFromLeft (84);
    head.removeFromRight (128);
    g.setColour (text());
    g.setFont (body (13.0f));
    g.drawText (snd.name, head, juce::Justification::centredRight, true);
    const auto& info = ctx.rendered != nullptr ? ctx.rendered->info : RenderInfo();
    g.setColour (col);
    g.setFont (mono (11.0f));
    juce::String caption;
    const double hz = snd.analysis.pitchHz;
    const float shift = role == 0 ? info.hitShift : info.bodyShift;
    const juce::String note = hz > 0 ? noteName (hz) + (std::abs (shift) > 0.05f ? juce::String (juce::String::fromUTF8 (" \xe2\x86\x92 ")) + noteName (hz * std::pow (2.0, shift / 12.0)) : juce::String()) : juce::String();
    if (role == 0) caption = "cut at the transient  " + msText (info.keepMs) + "  " + note;
    else caption = "click cut off  starts " + msText (info.bodyStartMs) + "  " + note;
    g.drawText (caption, waveBox.getX() + 8, waveBox.getBottom() - 18, waveBox.getWidth() - 16, 14, juce::Justification::centredLeft);
    g.setColour (dim());
    g.drawText (wave.zoomText(), zoomOut.getX() - 46, zoomOut.getY(), 42, zoomOut.getHeight(), juce::Justification::centredRight);
}
void SoundPanel::resized()
{
    auto r = getLocalBounds().reduced (16, 0).withTrimmedTop (16);
    auto head = r.removeFromTop (44);
    loadButton.setBounds (head.removeFromRight (92).removeFromBottom (28));
    r.removeFromTop (10);
    const bool loaded = ctx.proc.getSound (soundIndex()).loaded();
    if (! loaded)
    {
        dropZone = r.removeFromTop (juce::jmin (330, r.getHeight() - 140));
        r.removeFromTop (12);
        chains.setBounds (r);
        return;
    }
    waveBox = r.removeFromTop (150);
    auto wh = waveBox.reduced (8, 5).removeFromTop (20);
    autoTag.setBounds (wh.removeFromLeft (84));
    trim.setBounds (wh.removeFromRight (44));
    wh.removeFromRight (4);
    zoomIn.setBounds (wh.removeFromRight (24));
    wh.removeFromRight (3);
    zoomOut.setBounds (wh.removeFromRight (24));
    wave.setBounds (waveBox.reduced (8, 0).withTrimmedTop (30).withTrimmedBottom (22));
    r.removeFromTop (8);
    auto kr = r.removeFromTop (78);
    const int kw = kr.getWidth() / 3;
    k1.setBounds (kr.removeFromLeft (kw).reduced (6, 0));
    k2.setBounds (kr.removeFromLeft (kw).reduced (6, 0));
    k3.setBounds (kr.reduced (6, 0));
    r.removeFromTop (8);
    chains.setBounds (r.withTrimmedBottom (12));
}
void SoundPanel::mouseUp (const juce::MouseEvent& e)
{
    if (! ctx.proc.getSound (soundIndex()).loaded() && dropZone.contains (e.getPosition())) browse();
}
bool SoundPanel::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;m4a")) return true;
    return false;
}
void SoundPanel::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    for (const auto& f : files)
    {
        juce::String err;
        if (ctx.proc.loadSound (soundIndex(), juce::File (f), err)) break;
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Sound Stitch", err);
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
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Sound Stitch", err);
    });
}

// ---- CombinedPanel --------------------------------------------------------------------------------------------------------------------
CombinedPanel::CombinedPanel (Context& c)
    : ctx (c),
      stitch ("STITCH", [] (double v) { return msText (v); }),
      xfade ("XFADE", [] (double v) { return msText (v); }),
      balance (juce::String::fromUTF8 ("HIT \xe2\x86\x94 BODY"), [] (double v) { const int h = juce::roundToInt (50.0 - v * 50.0); return juce::String (h) + " / " + juce::String (100 - h); }),
      output ("OUTPUT", [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }),
      chains (c, [this]() -> Chain* { return &ctx.proc.editSettings().chainC; }, juce::Colour (0xffe8b15c), "FX  COMBINED SOUND")
{
    addAndMakeVisible (wave);
    wave.showRuler = false;
    wave.onMarkerMoved = [this] (int, double pos)
    {
        if (shown == nullptr) return;
        const float ms = (float) juce::jlimit (1.0, 500.0, pos / shown->sampleRate * 1000.0);
        ctx.edit ([ms] (Settings& s) { s.keepMs = ms; });
    };
    for (auto* b : { &swap, &loopButton }) { b->textSize = 11.5f; addAndMakeVisible (*b); }
    swap.onClick = [this] { ctx.proc.swapSounds(); };
    swap.setTooltip ("Swap the sounds: the hit comes from the other one (each keeps its own effects)");
    loopButton.onClick = [this] { ctx.proc.loop = ! ctx.proc.loop.load(); refresh(); };
    addAndMakeVisible (keyMode);
    keyMode.onChange = [this] (int m) { ctx.edit ([m] (Settings& s) { s.keyAuto = m == 0; }); };
    static const char* notes[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i) keyBox.addItem (juce::String ("Key: ") + notes[i], i + 1);
    keyBox.onChange = [this] { const int k = keyBox.getSelectedItemIndex(); ctx.edit ([k] (Settings& s) { s.keyNote = juce::jmax (0, k); }); };
    addAndMakeVisible (keyBox);
    auto step = [this] (bool a, float d) { ctx.edit ([a, d] (Settings& s) { (a ? s.semisA : s.semisB) = juce::jlimit (-24.0f, 24.0f, std::round ((a ? s.semisA : s.semisB) + d)); }); };
    aDown.onClick = [step] { step (true, -1); };  aUp.onClick = [step] { step (true, 1); };
    bDown.onClick = [step] { step (false, -1); }; bUp.onClick = [step] { step (false, 1); };
    for (auto* b : { &aDown, &aUp, &bDown, &bUp }) { b->textSize = 12.0f; addChildComponent (*b); }
    addAndMakeVisible (autoMatch);
    autoMatch.onChange = [this] (bool on) { ctx.edit ([on] (Settings& s) { s.autoMatch = on; }); };
    addAndMakeVisible (phaseAlign);
    phaseAlign.onChange = [this] (bool on) { ctx.edit ([on] (Settings& s) { s.phaseAlign = on; }); };
    phaseAlign.detail = "no click at the seam";
    stitch.setRange (2.0, 80.0, 0.1);
    stitch.onValueChange = [this] { const float v = (float) stitch.getValue(); ctx.edit ([v] (Settings& s) { s.keepMs = v; }); };
    stitch.onReset = [this] { ctx.edit ([] (Settings& s) { s.keepMs = -1.0f; }); };
    xfade.setRange (0.5, 20.0, 0.1);
    xfade.defaultValue = 4.0;
    xfade.onValueChange = [this] { const float v = (float) xfade.getValue(); ctx.edit ([v] (Settings& s) { s.xfadeMs = v; }); };
    balance.setRange (-1.0, 1.0, 0.01);
    balance.defaultValue = 0.0;
    balance.onValueChange = [this] { const float v = (float) balance.getValue(); ctx.edit ([v] (Settings& s) { s.balance = v; }); };
    output.setRange (-24.0, 6.0, 0.1);
    output.defaultValue = -0.8;
    output.onValueChange = [this] { const float v = (float) output.getValue(); ctx.edit ([v] (Settings& s) { s.outputDb = v; }); };
    for (auto* k : { &stitch, &xfade, &balance, &output }) { k->colour = juce::Colour (0xffe8b15c); addAndMakeVisible (*k); }
    addAndMakeVisible (subFrom);
    subFrom.onChange = [this] (int v) { ctx.edit ([v] (Settings& s) { s.subFrom = v; }); };
    addAndMakeVisible (midFrom);
    midFrom.onChange = [this] (int v) { ctx.edit ([v] (Settings& s) { s.midFrom = v; }); };
    addAndMakeVisible (chains);
    chains.chainView.splitterTitle = "SPLITTER  COMBINED SOUND";
    startTimerHz (30);
}
void CombinedPanel::refresh()
{
    const auto& s = ctx.proc.getSettings();
    const auto col = soundColours().c;
    shown = ctx.rendered;
    const int hitIdx = s.swapped ? 1 : 0;
    if (shown != nullptr && shown->audio.getNumSamples() > 0)
    {
        wave.setAudio (&shown->audio, shown->sampleRate);
        wave.split = shown->info.stitchSample;
        wave.colour = soundColours()[hitIdx];
        wave.colourAfter = soundColours()[1 - hitIdx];
        wave.markers.clear();
        wave.shades.clear();
        if (ctx.proc.getSound (0).loaded() && ctx.proc.getSound (1).loaded())
        {
            const double x = s.xfadeMs / 1000.0 * shown->sampleRate;
            wave.shades.push_back ({ shown->info.stitchSample - x / 2, shown->info.stitchSample + x / 2, col.withAlpha (0.2f) });
            wave.markers.push_back ({ (double) shown->info.stitchSample, col, "stitch " + msText (shown->info.keepMs), true });
        }
        static double lastLen = -1;
        if (std::abs (lastLen - shown->audio.getNumSamples()) > shown->sampleRate * 0.05) { wave.showAll(); lastLen = shown->audio.getNumSamples(); }
    }
    else
        wave.setAudio (nullptr, 44100.0);
    keyMode.setSelected (s.keyAuto ? 0 : 1);
    keyBox.setSelectedItemIndex (s.keyNote, juce::dontSendNotification);
    keyBox.setVisible (s.keyAuto);
    for (auto* b : { &aDown, &aUp, &bDown, &bUp }) b->setVisible (! s.keyAuto);
    autoMatch.on = s.autoMatch;
    phaseAlign.on = s.phaseAlign;
    if (shown != nullptr)
    {
        const float aDb = s.swapped ? shown->info.bodyGainDb : shown->info.hitGainDb, bDb = s.swapped ? shown->info.hitGainDb : shown->info.bodyGainDb;
        auto db = [] (float v) { return (v > 0.05f ? "+" : (v < -0.05f ? "-" : "")) + juce::String (std::abs (v), 1) + " dB"; };
        autoMatch.detail = s.autoMatch ? "A " + db (aDb) + "  B " + db (bDb) + " to line up" : "off, levels as loaded";
    }
    autoMatch.repaint(); phaseAlign.repaint();
    setKnob (stitch, s.keepMs > 0 ? s.keepMs : (shown != nullptr ? shown->info.keepMs : 20.0f));
    setKnob (xfade, s.xfadeMs);
    setKnob (balance, s.balance);
    setKnob (output, s.outputDb);
    subFrom.setSelected (s.subFrom);
    midFrom.setSelected (s.midFrom);
    loopButton.tinted = ctx.proc.loop.load();
    static juce::String sig;
    const auto nowSig = chainSignature (&ctx.proc.getSettings().chainC);
    if (sig != nowSig) { sig = nowSig; chains.rebuild(); }
    resized();
    repaint();
}
void CombinedPanel::timerCallback()
{
    if (shown == nullptr) return;
    const double p = ctx.proc.getPlayPosition();
    const double ph = p >= 0 ? p * shown->sampleRate : -1.0;
    if (! juce::approximatelyEqual (ph, wave.playhead))
    {
        wave.playhead = ph;
        wave.repaint();
        repaint (headerArea);
    }
}
void CombinedPanel::paint (juce::Graphics& g)
{
    const auto col = soundColours().c;
    drawCard (g, getLocalBounds().toFloat(), col, true);
    // play button
    auto play = headerArea.removeFromLeft (0);
    juce::ignoreUnused (play);
    auto circle = juce::Rectangle<float> ((float) headerArea.getX(), (float) headerArea.getCentreY() - 24.0f, 48.0f, 48.0f);
    g.setColour (col);
    g.fillEllipse (circle);
    g.setColour (ink());
    if (ctx.proc.isPreviewing() || ctx.proc.getPlayPosition() >= 0)
        g.fillRect (circle.withSizeKeepingCentre (14.0f, 14.0f));
    else
    {
        juce::Path tri;
        const auto c = circle.getCentre();
        tri.addTriangle (c.x - 6.0f, c.y - 9.0f, c.x - 6.0f, c.y + 9.0f, c.x + 10.0f, c.y);
        g.fillPath (tri);
    }
    auto t = headerArea.withTrimmedLeft (62).withTrimmedRight (220);
    g.setColour (dim());
    g.setFont (mono (11.0f));
    juce::String sub = "SOUND A + SOUND B";
    if (shown != nullptr && shown->audio.getNumSamples() > 0) sub << "  " << juce::String (shown->audio.getNumSamples() / shown->sampleRate, 2) << " s";
    if (ctx.proc.isRendering()) sub << "  rendering...";
    g.drawText (sub, t.removeFromTop (headerArea.getHeight() / 2 - 2), juce::Justification::bottomLeft);
    g.setColour (col);
    g.setFont (heading (29.0f));
    g.drawText ("COMBINED SOUND", t, juce::Justification::topLeft);
    // the waveform box
    auto wb = wave.getBounds().expanded (8, 6).toFloat();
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
    // key row
    auto kr = keyRow.toFloat();
    g.setColour (control());
    g.fillRoundedRectangle (kr, 8.0f);
    g.setColour (line());
    g.drawRoundedRectangle (kr.reduced (0.5f), 8.0f, 1.0f);
    g.setColour (text());
    g.setFont (mono (11.5f, true));
    g.drawText ("KEY", keyRow.withTrimmedLeft (12), juce::Justification::centredLeft);
    const auto& s = ctx.proc.getSettings();
    g.setColour (dim());
    g.setFont (mono (11.0f));
    if (s.keyAuto)
    {
        static const char* notes[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        g.drawText (juce::String ("both sounds go to ") + notes[s.keyNote], keyRow.withTrimmedLeft (keyBox.getRight() - keyRow.getX() + 10), juce::Justification::centredLeft);
    }
    else
    {
        g.setColour (soundColours().a);
        g.drawText ("A", aDown.getX() - 16, keyRow.getY(), 14, keyRow.getHeight(), juce::Justification::centred);
        g.setColour (text());
        g.drawText (semisText (s.semisA), aDown.getRight(), keyRow.getY(), aUp.getX() - aDown.getRight(), keyRow.getHeight(), juce::Justification::centred);
        g.setColour (soundColours().b);
        g.drawText ("B", bDown.getX() - 16, keyRow.getY(), 14, keyRow.getHeight(), juce::Justification::centred);
        g.setColour (text());
        g.drawText (semisText (s.semisB), bDown.getRight(), keyRow.getY(), bUp.getX() - bDown.getRight(), keyRow.getHeight(), juce::Justification::centred);
    }
    // sub / mid row
    for (auto* seg : { &subFrom, &midFrom })
    {
        auto box = juce::Rectangle<int> (seg->getX() - 90, subRow.getY(), seg->getRight() - seg->getX() + 100, subRow.getHeight()).toFloat();
        g.setColour (control());
        g.fillRoundedRectangle (box, 8.0f);
        g.setColour (line());
        g.drawRoundedRectangle (box.reduced (0.5f), 8.0f, 1.0f);
        g.setColour (text());
        g.setFont (mono (11.5f));
        g.drawText (seg == &subFrom ? "SUB from" : "MID from", box.withTrimmedLeft (10).toNearestInt(), juce::Justification::centredLeft);
    }
}
void CombinedPanel::resized()
{
    auto r = getLocalBounds().reduced (16, 0).withTrimmedTop (16);
    headerArea = r.removeFromTop (56);
    auto hb = headerArea;
    loopButton.setBounds (hb.removeFromRight (56).withSizeKeepingCentre (56, 28));
    hb.removeFromRight (6);
    swap.setBounds (hb.removeFromRight (118).withSizeKeepingCentre (118, 28));
    r.removeFromTop (12);
    wave.setBounds (r.removeFromTop (136).reduced (8, 6));
    r.removeFromTop (10);
    keyRow = r.removeFromTop (40);
    auto k = keyRow.reduced (8, 6).withTrimmedLeft (40);
    keyMode.setBounds (k.removeFromLeft (128));
    k.removeFromLeft (8);
    keyBox.setBounds (k.removeFromLeft (92));
    auto m = keyRow.reduced (8, 7).withTrimmedLeft (190);
    m.removeFromLeft (18);
    aDown.setBounds (m.removeFromLeft (24)); m.removeFromLeft (56); aUp.setBounds (m.removeFromLeft (24));
    m.removeFromLeft (30);
    bDown.setBounds (m.removeFromLeft (24)); m.removeFromLeft (56); bUp.setBounds (m.removeFromLeft (24));
    r.removeFromTop (10);
    auto sw = r.removeFromTop (50);
    autoMatch.setBounds (sw.removeFromLeft (sw.getWidth() * 11 / 20));
    sw.removeFromLeft (10);
    phaseAlign.setBounds (sw);
    r.removeFromTop (8);
    auto kr = r.removeFromTop (78);
    const int kw = kr.getWidth() / 4;
    for (auto* kn : { &stitch, &xfade, &balance, &output }) kn->setBounds (kr.removeFromLeft (kw).reduced (4, 0));
    r.removeFromTop (8);
    subRow = r.removeFromTop (34);
    auto sr = subRow;
    auto half = sr.removeFromLeft (sr.getWidth() / 2 - 5);
    subFrom.setBounds (half.removeFromRight (90).reduced (6, 5));
    sr.removeFromLeft (10);
    midFrom.setBounds (sr.removeFromRight (90).reduced (6, 5));
    r.removeFromTop (10);
    chains.setBounds (r.withTrimmedBottom (12));
}
void CombinedPanel::mouseUp (const juce::MouseEvent& e)
{
    auto circle = juce::Rectangle<float> ((float) headerArea.getX(), (float) headerArea.getCentreY() - 24.0f, 48.0f, 48.0f);
    if (circle.contains (e.position))
    {
        ctx.proc.preview (! (ctx.proc.isPreviewing() || ctx.proc.getPlayPosition() >= 0));
        repaint (headerArea);
    }
}

// ---- ExportBar -------------------------------------------------------------------------------------------------------------------------
struct ExportBar::DragTile final : public juce::Component, public juce::SettableTooltipClient
{
    explicit DragTile (ExportBar& o) : owner (o) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTooltip ("Drag the sound onto a track in your DAW"); }
    void paint (juce::Graphics& g) override
    {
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

ExportBar::ExportBar (Context& c) : ctx (c)
{
    dragTile = std::make_unique<DragTile> (*this);
    addAndMakeVisible (*dragTile);
    name.setFont (body (14.0f));
    name.setColour (juce::TextEditor::backgroundColourId, field());
    name.setColour (juce::TextEditor::outlineColourId, line());
    name.setColour (juce::TextEditor::textColourId, text());
    name.onTextChange = [this] { ctx.proc.exportName = name.getText(); };
    addAndMakeVisible (name);
    format.addItem ("WAV  24-bit  project rate", 1);
    format.addItem ("WAV  16-bit  44.1 kHz", 2);
    format.addItem ("WAV  24-bit  44.1 kHz", 3);
    format.addItem ("WAV  24-bit  48 kHz", 4);
    format.addItem ("WAV  24-bit  96 kHz", 5);
    format.addItem ("WAV  32-bit float  48 kHz", 6);
    format.onChange = [this] { applyFormat(); };
    addAndMakeVisible (format);
    for (auto* b : { &savePreset, &saveSound }) addAndMakeVisible (*b);
    saveSound.lit = true;
    saveSound.litColour = juce::Colour (0xffe8b15c);
    saveSound.textSize = 13.0f;
    savePreset.onClick = [this]
    {
        auto* w = new juce::AlertWindow ("Save preset", "The settings and effects (not the sounds), to use again.", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", ctx.proc.currentPreset.isNotEmpty() ? ctx.proc.currentPreset : "My stitch");
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r)
        {
            if (r == 1) ctx.proc.savePreset (w->getTextEditorContents ("name"));
            if (ctx.refresh) ctx.refresh();
        }), true);
    };
    saveSound.onClick = [this]
    {
        SoundStitchProcessor::exportFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Save the stitched sound",
            SoundStitchProcessor::exportFolder().getChildFile (juce::File::createLegalFileName (ctx.proc.exportName) + ".wav"), "*.wav");
        juce::Component::SafePointer<ExportBar> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [safe] (const juce::FileChooser& fc)
        {
            if (safe == nullptr || fc.getResult() == juce::File()) return;
            auto& p = safe->ctx.proc;
            const double rate = p.exportRate > 0 ? p.exportRate : p.getHostRate();
            const auto audio = p.renderForExport (rate);
            if (! writeWav (fc.getResult().withFileExtension ("wav"), audio, rate, p.exportBits))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Sound Stitch", "Couldn't write " + fc.getResult().getFullPathName());
        });
    };
}
ExportBar::~ExportBar() = default;
void ExportBar::applyFormat()
{
    const int i = format.getSelectedId();
    const int bits[] { 24, 24, 16, 24, 24, 24, 32 };
    const double rates[] { 0, 0, 44100, 44100, 48000, 96000, 48000 };
    ctx.proc.exportBits = bits[juce::jlimit (0, 6, i)];
    ctx.proc.exportRate = rates[juce::jlimit (0, 6, i)];
}
juce::File ExportBar::renderToFile()
{
    auto folder = SoundStitchProcessor::exportFolder();
    folder.createDirectory();
    auto f = folder.getNonexistentChildFile (juce::File::createLegalFileName (ctx.proc.exportName.isNotEmpty() ? ctx.proc.exportName : "Sound Stitch"), ".wav", false);
    const double rate = ctx.proc.exportRate > 0 ? ctx.proc.exportRate : ctx.proc.getHostRate();
    const auto audio = ctx.proc.renderForExport (rate);
    if (audio.getNumSamples() == 0 || ! writeWav (f, audio, rate, ctx.proc.exportBits)) return {};
    return f;
}
void ExportBar::refresh()
{
    if (! name.hasKeyboardFocus (true)) name.setText (ctx.proc.exportName, false);
    int id = 1;
    const int b = ctx.proc.exportBits; const double r = ctx.proc.exportRate;
    if (b == 16) id = 2; else if (b == 32) id = 6;
    else if (juce::approximatelyEqual (r, 44100.0)) id = 3; else if (juce::approximatelyEqual (r, 48000.0)) id = 4; else if (juce::approximatelyEqual (r, 96000.0)) id = 5;
    format.setSelectedId (id, juce::dontSendNotification);
    repaint();
}
void ExportBar::paint (juce::Graphics& g)
{
    drawCard (g, getLocalBounds().toFloat(), soundColours().c, false);
    auto r = getLocalBounds().reduced (16, 0).withTrimmedTop (8);
    g.setColour (dim());
    g.setFont (mono (11.0f));
    g.drawText ("EXPORT", r.removeFromTop (22).removeFromLeft (200), juce::Justification::bottomLeft);
    if (ctx.rendered != nullptr && ctx.rendered->audio.getNumSamples() > 0)
    {
        static const char* notes[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const auto& s = ctx.proc.getSettings();
        juce::String info;
        info << (s.keyAuto ? juce::String ("key ") + notes[s.keyNote] : juce::String ("manual key")) << "  "
             << juce::String (ctx.rendered->info.lengthS, 2) << " s  peak " << juce::String (ctx.rendered->info.peakDb, 1) << " dB";
        g.drawText (info, name.getRight() + 12, name.getY(), 260, name.getHeight(), juce::Justification::centredLeft);
    }
}
void ExportBar::resized()
{
    auto r = getLocalBounds().reduced (16, 0).withTrimmedTop (8);
    r.removeFromTop (22);
    auto row = r.removeFromTop (34);
    name.setBounds (row.removeFromLeft (240));
    saveSound.setBounds (row.removeFromRight (130));
    row.removeFromRight (10);
    dragTile->setBounds (row.removeFromRight (170).withSizeKeepingCentre (170, 46));
    row.removeFromRight (10);
    savePreset.setBounds (row.removeFromRight (104));
    row.removeFromRight (8);
    format.setBounds (row.removeFromRight (210));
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
    g.fillAll (juce::Colours::black.withAlpha (0.55f));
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
            g.drawRect (r, 1.0f);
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
        auto* w = new juce::AlertWindow ("Crossover", "Type the frequency (e.g. 120, 1.5k)", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("hz", formatHz (sp->crossover (d)));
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
        g.setColour (control());
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (line());
        g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
        g.setColour (c);
        g.fillRoundedRectangle (r.getX(), r.getY(), r.getWidth(), 4.0f, 2.0f);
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
            n->on = old->on; n->mode = old->mode;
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
        ctx.edit ([sp] (Settings&) { if (sp) sp->mode = 1 - sp->mode; });
        slope.setButtonText (sp != nullptr && sp->mode == 1 ? "48 dB/oct" : "24 dB/oct");
    };
    if (auto* sp = splitter()) slope.setButtonText (sp->mode == 1 ? "48 dB/oct" : "24 dB/oct");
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
    g.drawText ("BANDS", bands.getX() - 52, bands.getY(), 48, bands.getHeight(), juce::Justification::centredRight);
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
    g.drawText ("THE SEAM  NO CLICK, NO CLIP", seamWave.getX() - 2, seamWave.getY() - 36, 500, 28, juce::Justification::centredLeft);
    g.setColour (dim());
    g.setFont (mono (11.0f));
    g.drawText ("Scroll or pinch to zoom, drag to move. Lines snap to zero crossings (hold Alt / Option to place them freely).",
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

// Settings: Sound A / B / combined colours with presets, the Triad theme for everything else, window size, notes.
struct SettingsOverlay::PickerListener final : public juce::ChangeListener
{
    explicit PickerListener (SettingsOverlay& o) : owner (o) {}
    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        auto c = soundColours();
        const auto picked = owner.picker.getCurrentColour();
        if (owner.selectedRole == 0) c.a = picked; else if (owner.selectedRole == 1) c.b = picked; else c.c = picked;
        applyColours (c, "Custom");
        owner.repaint();
        if (owner.ctx.refresh) owner.ctx.refresh();
    }
    SettingsOverlay& owner;
};

SettingsOverlay::SettingsOverlay (Context& c, std::function<void (float)> s, std::function<void()> te)
    : ctx (c), setScale (std::move (s)), openThemeEditor (std::move (te))
{
    title = "COLORS & SETTINGS";
    pickerListener = std::make_unique<PickerListener> (*this);
    picker.setColour (juce::ColourSelector::backgroundColourId, juce::Colours::transparentBlack);
    picker.setCurrentColour (soundColours().a, juce::dontSendNotification);
    picker.addChangeListener (pickerListener.get());
    addAndMakeVisible (picker);
    presetName.setFont (body (14.0f));
    presetName.setText (currentColourPreset() == "Custom" ? "My colours" : currentColourPreset());
    presetName.setColour (juce::TextEditor::backgroundColourId, field());
    presetName.setColour (juce::TextEditor::outlineColourId, line());
    addAndMakeVisible (presetName);
    for (auto* b : { &savePreset, &deletePreset, &themeMenu, &editTheme, &gate, &snap, &reset }) { b->textSize = 12.0f; addAndMakeVisible (*b); }
    savePreset.lit = true;
    savePreset.litColour = soundColours().c;
    savePreset.onClick = [this] { saveColourPreset (presetName.getText()); refreshPresets(); };
    deletePreset.onClick = [this] { deleteColourPreset (currentColourPreset()); applyColours (colourPreset ("Sound Blend"), "Sound Blend"); refreshPresets(); if (ctx.refresh) ctx.refresh(); };
    reset.onClick = [this] { applyColours (colourPreset ("Sound Blend"), "Sound Blend"); refreshPresets(); if (ctx.refresh) ctx.refresh(); };
    themeMenu.onClick = [this]
    {
        juce::PopupMenu m;
        triad::ui::addThemeItems (m, 1000, true);
        juce::Component::SafePointer<SettingsOverlay> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&themeMenu), [safe] (int r)
        {
            if (safe == nullptr || r == 0) return;
            triad::ui::handleThemeChoice (r, 1000, safe->openThemeEditor);
            if (safe->ctx.refresh) safe->ctx.refresh();
            safe->repaint();
        });
    };
    editTheme.onClick = [this] { if (openThemeEditor) openThemeEditor(); };
    gate.onClick = [this] { ctx.proc.gate = ! ctx.proc.gate.load(); refreshPresets(); };
    snap.onClick = [this] { ctx.edit ([] (Settings& st) { st.snapZero = ! st.snapZero; }); refreshPresets(); };
    for (auto pct : { 75, 85, 100, 125, 150 })
    {
        auto b = std::make_unique<FlatButton> (juce::String (pct) + "%", soundColours().c);
        b->textSize = 12.0f;
        b->onClick = [this, pct] { prefs().setValue ("scale", pct / 100.0); prefs().saveIfNeeded(); if (setScale) setScale (pct / 100.0f); refreshPresets(); };
        addAndMakeVisible (*b);
        sizeButtons.push_back (std::move (b));
    }
    refreshPresets();
}
SettingsOverlay::~SettingsOverlay() { picker.removeChangeListener (pickerListener.get()); }
void SettingsOverlay::refreshPresets()
{
    presetButtons.clear();
    for (const auto& n : colourPresetNames())
    {
        auto b = std::make_unique<FlatButton> (n, soundColours().c);
        b->textSize = 12.0f;
        b->tinted = n == currentColourPreset();
        b->onClick = [this, n]
        {
            applyColours (colourPreset (n), n);
            presetName.setText (n);
            refreshPresets();
            if (ctx.refresh) ctx.refresh();
        };
        addAndMakeVisible (*b);
        presetButtons.push_back (std::move (b));
    }
    gate.setButtonText (ctx.proc.gate.load() ? "Notes: hold to play (gate)" : "Notes: play to the end (one-shot)");
    gate.tinted = ctx.proc.gate.load();
    snap.setButtonText (ctx.proc.getSettings().snapZero ? juce::String::fromUTF8 ("Snap cuts to zero crossings \xe2\x9c\x93") : "Snap cuts to zero crossings (off)");
    snap.tinted = ctx.proc.getSettings().snapZero;
    const float scale = (float) prefs().getDoubleValue ("scale", 0.85);
    const int pcts[] { 75, 85, 100, 125, 150 };
    for (size_t i = 0; i < sizeButtons.size(); ++i) { sizeButtons[i]->lit = std::abs (pcts[i] / 100.0f - scale) < 0.01f; sizeButtons[i]->repaint(); }
    const auto col = selectedRole == 0 ? soundColours().a : (selectedRole == 1 ? soundColours().b : soundColours().c);
    picker.setCurrentColour (col, juce::dontSendNotification);
    resized();
    repaint();
}
void SettingsOverlay::paint (juce::Graphics& g)
{
    Overlay::paint (g);
    auto r = box().reduced (24, 0);
    g.setColour (dim());
    g.setFont (mono (11.0f));
    g.drawText ("SOUND COLOURS  presets", r.getX(), presetButtons.empty() ? 100 : presetButtons[0]->getY() - 20, 400, 14, juce::Justification::left);
    g.drawText ("NAME", presetName.getX() - 50, presetName.getY(), 44, presetName.getHeight(), juce::Justification::centredRight);
    const juce::String names[] { "Sound A", "Sound B", "Combined sound" }, hints[] { "left panel, waveform", "right panel, waveform", "middle panel, stitch line" };
    for (int i = 0; i < 3; ++i)
    {
        auto row = roleRows[(size_t) i].toFloat();
        const bool sel = i == selectedRole;
        g.setColour (sel ? control() : field());
        g.fillRoundedRectangle (row, 8.0f);
        g.setColour (sel ? soundColours()[i] : line());
        g.drawRoundedRectangle (row.reduced (0.5f), 8.0f, 1.0f);
        g.setColour (soundColours()[i]);
        g.fillRoundedRectangle (row.getX() + 12.0f, row.getCentreY() - 13.0f, 26.0f, 26.0f, 5.0f);
        g.setColour (text());
        g.setFont (body (14.0f, true));
        g.drawText (names[i], (int) row.getX() + 50, (int) row.getY() + 6, 200, 18, juce::Justification::left);
        g.setColour (dim());
        g.setFont (mono (11.0f));
        g.drawText (hints[i], (int) row.getX() + 50, (int) row.getY() + 24, 220, 14, juce::Justification::left);
        g.setColour (text());
        g.drawText ("#" + soundColours()[i].toDisplayString (false), row.withTrimmedRight (12).toNearestInt(), juce::Justification::centredRight);
    }
    g.setColour (dim());
    g.drawText ("INTERFACE  the Triad theme (shared with Triad, Triad Time and Triad Split)", themeMenu.getX(), themeMenu.getY() - 20, 600, 14, juce::Justification::left);
    g.drawText ("WINDOW SIZE", sizeButtons[0]->getX(), sizeButtons[0]->getY() - 20, 200, 14, juce::Justification::left);
    g.drawText ("PLAYING", gate.getX(), gate.getY() - 20, 200, 14, juce::Justification::left);
}
void SettingsOverlay::resized()
{
    auto r = box().reduced (24, 0).withTrimmedTop (18);
    done.setBounds (r.removeFromTop (34).removeFromRight (70));
    r.removeFromTop (30);
    auto presets = r.removeFromTop (30);
    for (auto& b : presetButtons)
    {
        const int w = juce::GlyphArrangement::getStringWidthInt (mono (12.0f), b->getButtonText()) + 28;
        b->setBounds (presets.removeFromLeft (w));
        presets.removeFromLeft (6);
    }
    r.removeFromTop (12);
    auto nameRow = r.removeFromTop (32);
    nameRow.removeFromLeft (50);
    presetName.setBounds (nameRow.removeFromLeft (220));
    nameRow.removeFromLeft (8);
    savePreset.setBounds (nameRow.removeFromLeft (110));
    nameRow.removeFromLeft (8);
    deletePreset.setBounds (nameRow.removeFromLeft (80));
    nameRow.removeFromLeft (8);
    reset.setBounds (nameRow.removeFromLeft (140));
    r.removeFromTop (18);
    auto main = r.removeFromTop (240);
    auto rows = main.removeFromLeft (420);
    for (int i = 0; i < 3; ++i) { roleRows[(size_t) i] = rows.removeFromTop (54); rows.removeFromTop (8); }
    main.removeFromLeft (20);
    picker.setBounds (main.removeFromLeft (juce::jmin (420, main.getWidth())));
    r.removeFromTop (34);
    auto bottom = r.removeFromTop (34);
    themeMenu.setBounds (bottom.removeFromLeft (170));
    bottom.removeFromLeft (8);
    editTheme.setBounds (bottom.removeFromLeft (220));
    r.removeFromTop (34);
    auto row2 = r.removeFromTop (32);
    auto sizes = row2.removeFromLeft (360);
    for (auto& b : sizeButtons) { b->setBounds (sizes.removeFromLeft (64)); sizes.removeFromLeft (6); }
    row2.removeFromLeft (30);
    gate.setBounds (row2.removeFromLeft (290));
    row2.removeFromLeft (8);
    snap.setBounds (row2.removeFromLeft (280));
}
void SettingsOverlay::mouseUp (const juce::MouseEvent& e)
{
    for (int i = 0; i < 3; ++i)
        if (roleRows[(size_t) i].contains (e.getPosition()))
        {
            selectedRole = i;
            picker.setCurrentColour (soundColours()[i], juce::dontSendNotification);
            repaint();
        }
}
}
