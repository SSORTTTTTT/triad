#include "NewDot.h"
#include "PluginEditor.h"
#include <map>
#include "MacKeys.h"
#include "NightIcons.h"
#include "Presets.h"

using namespace ss::ui;

// STITCH | BLEND | FX
struct TabBar final : public juce::Component
{
    std::function<void (int)> onChange;
    int selected = 0;
    juce::String effectsCount;
    void paint (juce::Graphics& g) override
    {
        if (lookId() != 0) { paintLook (g); return; }
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (field());
        g.fillRoundedRectangle (r, 7.0f);
        g.setColour (line());
        g.drawRoundedRectangle (r, 7.0f, 1.0f);
        for (int i = 0; i < 3; ++i)
        {
            auto t = tab (i).toFloat();
            if (i == selected)
            {
                g.setColour (control());
                g.fillRoundedRectangle (t, 5.0f);
                g.setColour (soundColours().c);
                g.fillRoundedRectangle (t.removeFromBottom (2.5f).reduced (4.0f, 0.0f), 1.0f);
            }
            g.setColour (i == selected ? text() : dim());
            g.setFont (heading (19.0f));
            g.drawText (i == 0 ? juce::String ("STITCH") : (i == 1 ? juce::String ("BLEND") : "FX" + (effectsCount.isNotEmpty() ? "  " + effectsCount : juce::String())),
                        tab (i), juce::Justification::centred);
        }
    }
    void paintLook (juce::Graphics& g)
    {
        const auto& l = ss::ui::look();
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        const float rad = 10.0f;   // the same corner as the buttons beside it (not a pill)
        g.setColour (l.light ? juce::Colour (0xffdcdee2) : field());
        g.fillRoundedRectangle (r, rad);
        g.setColour (l.light ? juce::Colours::black.withAlpha (0.05f) : juce::Colours::white.withAlpha (0.06f));
        g.drawRoundedRectangle (r, rad, 1.0f);
        for (int i = 0; i < 3; ++i)
        {
            auto t = tab (i).toFloat();
            const bool on = i == selected;
            if (on)
            {
                if (l.light) { g.setColour (juce::Colours::black.withAlpha (0.08f)); g.fillRoundedRectangle (t.translated (0.0f, 1.0f), 8.0f); }
                juce::ColourGradient cg (l.light ? juce::Colours::white : control().brighter (0.14f), t.getX(), t.getY(),
                                         l.light ? juce::Colour (0xfff3f3f5) : control(), t.getX(), t.getBottom(), false);
                g.setGradientFill (cg);
                g.fillRoundedRectangle (t, 8.0f);
                if (! l.light) { g.setColour (juce::Colours::white.withAlpha (0.1f)); g.drawRoundedRectangle (t.reduced (0.5f), 8.0f, 1.0f); }
                const auto dot = lookColour (soundColours().c);
                if (l.glow) drawGlow (g, { t.getX() + 19.0f, t.getCentreY() }, 9.0f, dot, 0.6f);
                g.setColour (dot);
                g.fillEllipse (t.getX() + 16.0f, t.getCentreY() - 3.0f, 6.0f, 6.0f);
            }
            g.setColour (on ? text() : dim());
            g.setFont (ss::ui::body (15.0f, true));
            g.drawText (i == 0 ? juce::String ("Stitch") : (i == 1 ? juce::String ("Blend") : "Effects" + (effectsCount.isNotEmpty() ? "  " + effectsCount : juce::String())),
                        tab (i), juce::Justification::centred);
        }
    }
    juce::Rectangle<int> tab (int i) const
    {
        auto r = getLocalBounds().reduced (3);
        const int w = (r.getWidth() - 6) / 3;
        return juce::Rectangle<int> (r.getX() + i * (w + 3), r.getY(), w, r.getHeight());
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        const int t = tab (2).contains (e.getPosition()) ? 2 : (tab (1).contains (e.getPosition()) ? 1 : 0);
        if (t != selected) { selected = t; repaint(); if (onChange) onChange (t); }
    }
};

// night (V11): the pages' heights. Stitch and Blend: 996 (the taller combined window); Instrument: 1052 (its faders and strip);
// Advanced adds a row of knobs under each sound and a row under the combined sound
static int nightPageHeight (int tab, bool simple) { return tab == 3 ? 1128 : (simple || tab == 2 ? 996 : 996 + ss::ui::AdvancedStrip::height); }
static int advancedExtra (int tab) { return tab == 0 ? 52 + 64 : (tab == 1 ? 94 + 74 : (tab == 3 ? 52 + 96 : 0)); }   // tab 3: INSTRUMENT (cards' ADSR rows + its strip)

// V15 (1023): the mark, the name and the version. The light in the two beams keeps running; under the mouse Thomas's figure pops up in their place and the name moves over a little
struct HeaderMark final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
    HeaderMark() { setName ("Sound Stitch"); setInterceptsMouseClicks (true, false); }
    static constexpr float unit = 0.60f, inset = 18.0f; static float middle() { return inset + nightui::markWidth (unit) * 0.5f; }     // (the figure pops up in its middle)
    double since = -1.0, left = -1.0; bool calm = false; WordLight word; static double clock() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
    void visibilityChanged() override { isVisible() ? startTimerHz (60) : stopTimer(); }
    void mouseEnter (const juce::MouseEvent&) override { since = clock(); left = -1.0; word.hover (true); }
    void mouseExit (const juce::MouseEvent&) override { left = clock(); word.hover (false); }
    void timerCallback() override { if (! isShowing()) return; word.step (getTimerInterval() * 0.001); if (left >= 0.0 && clock() - left > 0.6) left = since = -1.0; const double q = std::fmod (clock(), nightui::markPeriod()) - nightui::markStar(); if (since < 0.0 && word.quiet() && (q < -0.1 || q > 0.9) && (calm = ! calm)) return; repaint(); }     // (60 pictures a second while the star bursts out or the mouse is here, 30 else)
    float pop() const { if (since < 0.0) return 0.0f; const double t = clock() - since, up = 1.0 - std::exp (-6.5 * t) * std::cos (9.0 * t); if (left < 0.0) return (float) up; const double u = juce::jlimit (0.0, 1.0, (clock() - left) / 0.25); return (float) (up * (1.0 - u * u * (3.0 - 2.0 * u))); }
    void paint (juce::Graphics& g) override
    {
        const float h = (float) getHeight(), cy = h * 0.5f, p = pop(), x = middle(); nightui::drawMark (g, { inset + 40.0f * unit, cy }, unit, clock(), 1.0f - juce::jlimit (0.0f, 1.0f, p), cy - 1.0f);
        if (p > 0.02f) { juce::Graphics::ScopedSaveState k (g); const juce::Point<float> c (x, cy); g.addTransform (juce::AffineTransform::scale (p, p, c.x, c.y + 16.0f)); nightui::drawFigure (g, juce::Rectangle<float> (48.0f, 46.0f).withCentre (c), 1.55f); }
        const auto f = ss::ui::body (20.0f, true); const float at = inset + nightui::markWidth (unit) + 11.0f, w = juce::GlyphArrangement::getStringWidth (f, "Sound Stitch"), o = 0.35f * word.on; drawLitWordAt (g, onLine ({ at, 0.0f, w + 6.0f, h }, f, h * 0.5f + 5.4f), "Sound Stitch", f, juce::Justification::centredLeft, text(), menuLit (soundColours().c), 1, o, sinceOver (word), 99.0);
       #ifdef SS_GEN
        g.setColour (dim()); g.setFont (ss::ui::body (11.0f)); g.drawText ("V" + juce::String (SS_GEN), onLine ({ at + w + 12.0f, 0.0f, 40.0f, h }, ss::ui::body (11.0f), h * 0.5f + 5.4f), juce::Justification::centredLeft, false);
       #endif
    }
};
struct SoundStitchEditor::Content final : public juce::Component
{
    explicit Content (Context& c) : ctx (c), hit (c, 0), combined (c), body (c, 1), blendA (c, 0, true), blendB (c, 1, true), blendPanel (c), exportBar (c), effects (c),
                                    instA (c, 0, true), instB (c, 1, true), instStrip (c, instA, instB), advStitch (c, hit, body, &combined, nullptr), advBlend (c, blendA, blendB, nullptr, &blendPanel)
    {
        instA.instrument = instB.instrument = true;
        for (auto* p : std::initializer_list<juce::Component*> { &instA, &instB, &instStrip, &advStitch, &advBlend }) addChildComponent (*p);
        for (auto* p : std::initializer_list<juce::Component*> { &tabs, &hit, &combined, &body, &exportBar, &swap }) addAndMakeVisible (*p);
        for (auto* p : std::initializer_list<juce::Component*> { &blendA, &blendB, &blendPanel, &times, &effects }) addChildComponent (*p);
        times.bigText = true;
        times.textSize = 22.0f;
        times.setTooltip ("Swap the carrier and the modulator (A x B <-> B x A). You can also drag one sound's card onto the other");
        for (auto* b : { &presetButton, &savePreset, &hq, &settings, &undoButton, &redoButton, &advanced }) { b->textSize = 12.0f; addAndMakeVisible (*b); }
        settings.setTooltip ("Colours & settings");
        settings.icon = FlatButton::gear;   settings.bare = true; addChildComponent (newDot); newDot.setVisible (newDot.getVersions().hasNews());
        savePreset.icon = FlatButton::floppy; savePreset.bare = true; savePreset.setTooltip ("Save preset");
        undoButton.icon = FlatButton::undo; undoButton.bare = true; undoButton.setTooltip ("Undo (" SS_CMD "+Z)");
        redoButton.icon = FlatButton::redo; redoButton.bare = true; redoButton.setTooltip ("Redo (" SS_CMD "+Shift+Z)");
        advanced.setTooltip ("Advanced: every control (the window grows). Off: the Simple view, just the main ones");
        hq.setTooltip ("Render at twice the sample rate: cleaner distortion and clipping (a little slower)");
        undoButton.setTooltip (juce::String::fromUTF8 ("Undo (\xe2\x8c\x98Z: undo / redo the last change, \xe2\x8c\x98\xe2\x8c\xa5Z: step further back)"));
        redoButton.setTooltip (juce::String::fromUTF8 ("Redo (\xe2\x8c\x98\xe2\x87\xa7Z)"));
        swap.bigText = true;
        swap.textSize = 20.0f;
        swap.setTooltip ("Swap A and B: the hit comes from the other sound (each keeps its own effects)");
        for (auto* b : { &tabStitch, &tabBlend, &tabFx, &tabInst, &advancedN, &swapN, &undoN, &redoN }) addChildComponent (*b); addChildComponent (mark);
        addChildComponent (helix); addChildComponent (lights); addChildComponent (mutated); addChildComponent (mutateMenu); mutateMenu.icon = &helix;   // V19
        addChildComponent (presetBar); addChildComponent (presetBox); addChildComponent (presetNamer);
        tabInst.later = true; tabInst.setEnabled (false); tabInst.setTooltip ("The instrument: coming soon");
        advancedN.fontSize = 17.0f; advancedN.iconW = advancedN.iconH = 28.0f;
        advancedN.setTooltip ("Advanced: every control (the window grows). Click again for the Simple view");
        swapN.under = true; swapN.fontSize = 18.0f; swapN.iconW = 54.0f; swapN.iconH = 40.0f;   // V20: larger, in the bottom bar
        swapN.setTooltip ("Swap A and B");
        for (auto* b : { &undoN, &redoN }) { b->showWord = false; b->iconW = b->iconH = 32.0f; }
        undoN.setTooltip (undoButton.getTooltip()); redoN.setTooltip (redoButton.getTooltip());
        presetBar.setTooltip ("Presets: the arrows step through them, click the name for the list");
        setHint (undoN, "Undo", SS_CMD " Z"); setHint (redoN, "Redo", SS_CMD " Shift Z"); setHint (savePreset, "Save preset"); setHint (settings, "Settings"); addAndMakeVisible (hints);
    }
    void paintLookPage (juce::Graphics& g)
    {
        const auto& l = ss::ui::look();
        // the room: dark, with a soft light from the top left (Porcelain: daylight from above)
        if (ss::ui::nightMode())   // the black theme: one flat black, no lamp, no shadows, no light behind buttons
        {
            g.fillAll (l.page);
            ss::ui::backlight (g, *this);   // the halos behind the chosen tab and Advanced
            paintTitle (g);
            return;
        }
        juce::ColourGradient bg (l.page.brighter (l.light ? 0.04f : 0.06f), 0.0f, 0.0f, l.page.darker (l.light ? 0.06f : 0.2f), 0.0f, (float) getHeight(), false);
        g.setGradientFill (bg);
        g.fillAll();
        if (! l.light)
        {
            const auto lightCol = colourLight() ? lookColour (soundColours().c) : juce::Colours::white;
            juce::ColourGradient lamp (lightCol.withAlpha (colourLight() ? 0.06f : 0.05f), getWidth() * 0.3f, 0.0f,
                                       lightCol.withAlpha (0.0f), getWidth() * 0.3f + getWidth() * 0.7f, 0.0f, true);
            g.setGradientFill (lamp);
            g.fillAll();
        }
        // soft shadows under the panels
        for (auto* p : std::initializer_list<juce::Component*> { &hit, &body, &combined, &blendA, &blendB, &blendPanel, &exportBar, &effects })
        {
            if (! p->isVisible() || p == &effects) continue;
            auto b = p->getBounds().toFloat();
            for (int i = 1; i <= 6; ++i)
            {
                g.setColour (juce::Colours::black.withAlpha ((l.light ? 0.035f : 0.06f) / (float) i * 2.0f));
                g.fillRoundedRectangle (b.expanded ((float) i * 1.6f).translated (0.0f, (float) i * 1.2f + 1.0f), l.radius + (float) i * 1.6f);
            }
        }
        ss::ui::backlight (g, *this);   // soft light behind the header buttons and the swap button
        paintTitle (g);
    }
    void paintTitle (juce::Graphics& g)
    {
        if (ss::ui::night())
        {
            return;
        }
        const auto& l = ss::ui::look();
        // the mark: two short strokes meeting (a stitch), then the name
        const auto ca = lookColour (soundColours().a), cb = lookColour (soundColours().b);
        if (l.glow) { drawGlow (g, { 34.0f, 33.0f }, 16.0f, ca, 0.35f); drawGlow (g, { 46.0f, 40.0f }, 16.0f, cb, 0.35f); }
        g.setColour (ca); g.fillRoundedRectangle (26.0f, 30.0f, 15.0f, 5.0f, 2.5f);
        g.setColour (cb); g.fillRoundedRectangle (38.0f, 37.0f, 15.0f, 5.0f, 2.5f);
        g.setColour (text());
        g.setFont (ss::ui::body (21.0f, true));
        g.drawText ("Sound Stitch", 64, 14, 190, 42, juce::Justification::centredLeft);
       #ifdef SS_GEN
        g.setColour (dim());
        g.setFont (ss::ui::body (12.0f));
        g.drawText ("V" + juce::String (SS_GEN), 64 + juce::GlyphArrangement::getStringWidthInt (ss::ui::body (21.0f, true), "Sound Stitch") + 8, 18, 40, 38, juce::Justification::centredLeft);
       #endif
        g.setColour (dim());
        g.setFont (ss::ui::body (11.0f));
        if (tabs.selected == 0 && ! swap.getBounds().isEmpty()) g.drawText ("Swap", swap.getX() - 10, swap.getBottom() + 4, swap.getWidth() + 20, 14, juce::Justification::centred);
        if (tabs.selected == 1) g.drawText (blendSwappedForLabel() ? "B x A" : "A x B", times.getX() - 10, times.getBottom() + 4, times.getWidth() + 20, 14, juce::Justification::centred);
    }
    void paint (juce::Graphics& g) override
    {
        if (lookId() != 0) { paintLookPage (g); return; }
        g.fillAll (page());
        g.setColour (text());
        g.setFont (heading (40.0f));
        g.drawText ("SOUND STITCH", 22, 12, 260, 46, juce::Justification::centredLeft);
       #ifdef SS_GEN
        g.setColour (soundColours().c);
        g.setFont (heading (20.0f));
        g.drawText ("V" + juce::String (SS_GEN), 236, 14, 40, 22, juce::Justification::centredLeft);
       #endif
        g.setColour (dim());
        g.setFont (mono (10.5f));
        if (tabs.selected == 0) g.drawText ("SWAP", swap.getX() - 10, swap.getBottom() + 4, swap.getWidth() + 20, 14, juce::Justification::centred);
        if (tabs.selected == 1) g.drawText (blendSwappedForLabel() ? "B x A" : "A x B", times.getX() - 10, times.getBottom() + 4, times.getWidth() + 20, 14, juce::Justification::centred);
    }
    void resized() override
    {
        const bool lk = lookId() != 0;
        const bool nt = ss::ui::night();
        auto r = getLocalBounds().reduced (lk ? 18 : 22, 0);
        auto top = r.removeFromTop (nt ? 52 : (lk ? 62 : 66)).withTrimmedTop (lk ? 12 : 14).withTrimmedBottom (lk ? 10 : 10);
        for (auto* c : std::initializer_list<juce::Component*> { &tabs, &presetButton, &hq, &undoButton, &redoButton, &advanced }) c->setVisible (! nt);
        for (auto* c : std::initializer_list<juce::Component*> { &tabStitch, &tabBlend, &tabFx, &tabInst, &advancedN, &swapN, &undoN, &redoN, &presetBar, &mark, &helix, &lights }) c->setVisible (nt);
        if (nt) layoutNightBar();
        else {
        top.removeFromLeft (262);
        tabs.setBounds (top.removeFromLeft (330).withSizeKeepingCentre (330, 40));
        // icons where everyone knows them: a large gear (colours & settings), a floppy (save preset), bowed arrows (undo / redo)
        settings.setBounds (top.removeFromRight (36).withSizeKeepingCentre (36, 36)); newDot.follow (settings);
        top.removeFromRight (10);
        hq.setBounds (top.removeFromRight (62).withSizeKeepingCentre (62, 30));
        top.removeFromRight (10);
        savePreset.setBounds (top.removeFromRight (34).withSizeKeepingCentre (34, 34));
        top.removeFromRight (6);
        presetButton.setBounds (top.removeFromRight (140).withSizeKeepingCentre (140, 30));
        top.removeFromRight (16);
        redoButton.setBounds (top.removeFromRight (34).withSizeKeepingCentre (34, 34));
        top.removeFromRight (6);
        undoButton.setBounds (top.removeFromRight (34).withSizeKeepingCentre (34, 34));
        top.removeFromRight (16);
        advanced.setBounds (top.removeFromRight (92).withSizeKeepingCentre (92, 30));
        }
        if (nt) { layoutNightPages(); return; }
        const bool tight = ss::ui::nightMode() && lookId() == 4;
        r.removeFromBottom (tight ? 4 : (lk ? 14 : 12));
        auto page_ = r;
        exportBar.setBounds (r.removeFromBottom (lk ? 50 : 52));
        r.removeFromBottom (tight ? 2 : (lk ? 12 : 10));
        // A and B side by side on top, the combined sound full width under them
        const int extraAdv = (ss::ui::night() && (! ctx.simple || tabs.selected == 3)) ? advancedExtra (tabs.selected) : 0;
        const int cardExtra = tabs.selected == 0 ? 52 : (tabs.selected == 1 ? 94 : (tabs.selected == 3 ? 52 : 0));
        auto row = extraAdv > 0 ? r.removeFromTop ((r.getHeight() - extraAdv) * 58 / 100 + cardExtra)   // night Advanced: Simple's split + the knob rows
                                : r.removeFromTop (r.getHeight() * (ctx.simple ? 58 : (lk ? 48 : 47)) / 100);   // Simple: A and B taller, the combined sound shorter
        const bool swapUp = ss::ui::nightMode() && lookId() == 4;   // the black theme: swap moves up to the top bar, A and B sit close
        const int swapW = swapUp ? 0 : (lk ? 34 : 44);
        const int side = (row.getWidth() - swapW - (swapUp ? 4 : (lk ? 16 : 20))) / 2;   // night: A and B close (just room to grab what sits at their edges)
        hit.setBounds (row.removeFromLeft (side));
        blendA.setBounds (hit.getBounds());
        body.setBounds (row.removeFromRight (side));
        blendB.setBounds (body.getBounds());
        instA.setBounds (hit.getBounds());
        instB.setBounds (body.getBounds());
        swap.setBounds (swapUp ? juce::Rectangle<int>() : row.withSizeKeepingCentre (swapW, lk ? 34 : 44).translated (0, -10));
        if (nt)   // Advanced sits in the middle of the bar, over where Sound B starts
        {
            const int w = (int) advancedN.idealWidth();
            advancedN.setBounds (body.getX() + 4, 9, w, 52 - 18);
        }
        times.setBounds (swap.getBounds());
        r.removeFromTop (tight ? 4 : (lk ? 12 : 10));
        if (tabs.selected == 3) instStrip.setBounds (r.removeFromBottom (92));
        combined.setBounds (r);
        blendPanel.setBounds (r);
        effects.setBounds (page_.withTrimmedBottom (0));
        if (overlay != nullptr) overlay->setBounds (getLocalBounds()); hints.setBounds (getLocalBounds()); presetNamer.setBounds (getLocalBounds());
        if (themePanel != nullptr) themePanel->setBounds (getLocalBounds());
    }
    void placeLargeSwap()   // V20 (16:05): on the FX page a large one, left of the waveform, in the middle of its height; where a tall effect leaves it no room, a small one in a line
    {
        const auto s = effects.stripFrame(); const bool low = s.getHeight() < 150; const int top = s.getY() + (int) most (low ? 24.0f : 44.0f), bottom = effects.previewBox().getY(), room = bottom - top; swapN.under = room > 110; const int X = 20 - effects.getX();
        if (swapN.under) { swapN.iconW = 135.0f; swapN.iconH = 94.0f;   /* (31 Dec: 10 % smaller) */ swapN.iconDown = 40.0f; const int h = 112; swapN.setBounds (X, juce::jlimit (top, juce::jmax (top, bottom - h), s.getCentreY() - h / 2), 150, h); }
        else { swapN.iconW = 40.0f; swapN.iconH = 29.0f; swapN.setBounds (X + 8, bottom - 30, (int) std::ceil (swapN.idealWidth()), 30); }
    }
    void placeSwap()   // V20: in the bottom bar, between Leave as is and Drag to DAW; on the FX page, which has none, over Preview
    {
        const int t = tabs.selected; swapN.under = t != 2; swapN.fontSize = t == 2 ? most (18.0f) : barWord; swapN.iconW = 70.0f; swapN.iconH = 62.0f; swapN.iconDown = signAt; swapN.solid = true;
        if (t != 3) instStrip.openDrop (0);
        if (t == 2) { if (swapN.getParentComponent() != &effects) effects.addAndMakeVisible (swapN, effects.previewIndex()); placeLargeSwap(); return; }
        if (swapN.getParentComponent() != this || getIndexOfChildComponent (&swapN) != getIndexOfChildComponent (&exportBar) + 1) { if (auto* p = swapN.getParentComponent()) p->removeChildComponent (&swapN); addAndMakeVisible (swapN, getIndexOfChildComponent (&exportBar) + 1); }   // (right over the bar, under every menu)
        swapN.setBounds (exportBar.swapPlace() + exportBar.getPosition());
    }
    void layoutNightPages()
    {
        const int W = getWidth(), t = tabs.selected;
        const bool inst = t == 3, adv = ! ctx.simple && (t == 0 || t == 1);
        auto r = juce::Rectangle<int> (18, 52, W - 36, getHeight() - 52);
        effects.setBounds (r.withTrimmedBottom (4));
        exportBar.setBounds (r.removeFromBottom (90).withX (0).withWidth (W));
        placeSwap();
        const int cards = 452;
        auto row = r.removeFromTop (cards);
        const int side = (row.getWidth() - 4) / 2;
        hit.setBounds (row.removeFromLeft (side)); body.setBounds (row.removeFromRight (side));
        blendA.setBounds (hit.getBounds()); blendB.setBounds (body.getBounds());
        instA.setBounds (hit.getBounds()); instB.setBounds (body.getBounds());
        swap.setBounds ({}); times.setBounds ({});
        r.removeFromTop (8);
        if (inst) { instStrip.setBounds (r.withX (0).withWidth (W).withTop (r.getBottom() - AdvancedStrip::height)); r.removeFromBottom (AdvancedStrip::height); }   // V20 (23:33): as large as Advanced, so that nothing moves from page to page
        if (adv) for (auto* s : { &advStitch, &advBlend }) s->setBounds (r.withX (0).withWidth (W).withTop (r.getBottom() - AdvancedStrip::height));
        if (adv) r.removeFromBottom (AdvancedStrip::height);
        advStitch.setVisible (adv && t == 0); advBlend.setVisible (adv && t == 1);
        combined.setBounds (r); blendPanel.setBounds (r);
        if (overlay != nullptr) overlay->setBounds (getLocalBounds()); hints.setBounds (getLocalBounds()); presetNamer.setBounds (getLocalBounds());
        if (themePanel != nullptr) themePanel->setBounds (getLocalBounds());
    }
    void layoutNightBar()
    {
        const int barH = 52, W = getWidth(); mark.setBounds (0, 0, 258, barH);
        int x = 262;
        for (auto* b : { &tabStitch, &tabBlend, &tabFx, &tabInst, &advancedN })
        {
            b->fontSize = 18.0f; b->iconW = b == &tabStitch ? 52.0f : 36.0f; b->iconH = b == &tabStitch ? 34.0f : 28.0f; b->gap = b == &tabStitch ? 11.0f : 7.0f;   // (the Stitch sign needs room to come apart)
            const int w = (int) b->idealWidth();
            b->setBounds (x, 9, w, barH - 18);
            x += w + 14;
        }
        // right to left: gear (a third smaller), floppy, the preset bar, redo, undo, Swap
        int rx = W - 22;
        settings.setBounds (rx - 23, (barH - 23) / 2, 23, 23); newDot.follow (settings); rx -= 23 + 16;
        savePreset.setBounds (rx - 26, (barH - 26) / 2, 26, 26); rx -= 26 + 14;
        helix.setBounds (rx + 14 - 7 - ss::mutate::Icon::wide, barH / 2 - ss::mutate::Icon::high / 2, ss::mutate::Icon::wide, ss::mutate::Icon::high); mutateMenu.setBounds (W - 22 - 17 - ss::mutate::Menu::wide - ss::mutate::Menu::side, 58 + 8 - ss::mutate::Menu::above, ss::mutate::Menu::wide + 2 * ss::mutate::Menu::side, ss::mutate::Menu::high + 2 * ss::mutate::Menu::above); lights.setBounds (getLocalBounds()); placeNote(); rx -= 46;   // V19: the helix left of Save, its arrow left of it
        const int left = x + 8 + 34 + 4 + 34 + 10, wide = juce::jmin (420, rx - left); presetBar.setBounds (rx - wide, barH / 2 - 25, wide, 50); rx -= wide + 10;   // V20: as wide as there is room, since Swap has moved to the bottom bar
        redoN.setBounds (rx - 34, (barH - 34) / 2, 34, 34); rx -= 34 + 4;
        undoN.setBounds (rx - 34, (barH - 34) / 2, 34, 34); rx -= 34 + 6;
    }
    void placeNote() { const int w = mutated.wide() + 2 * ss::mutate::Note::pad; mutated.setBounds (getWidth() - 14 + ss::mutate::Note::pad - w, 54 - ss::mutate::Note::pad, w, ss::mutate::Note::high + 2 * ss::mutate::Note::pad); }
    void showTab (int t)
    {
        tabs.selected = t;
        tabs.repaint();
        tabStitch.selected = t == 0; tabBlend.selected = t == 1; tabFx.selected = t == 2;
        for (auto* b : { &tabStitch, &tabBlend, &tabFx }) b->repaint();
        if (nightMode()) placeSwap();   // (from FX to Stitch the window keeps its size: nothing else would lay it out again)
        swapN.setTooltip (t == 1 ? "Swap the carrier and the modulator (A x B <-> B x A)" : "Swap A and B: the hit comes from the other sound");
        const int mode = ctx.proc.getSettings().mode;
        ctx.instrument = t == 3;
        for (auto* p : std::initializer_list<juce::Component*> { &hit, &body, &swap }) p->setVisible (t == 0);
        combined.setVisible (t == 0 || (t == 3 && mode == 0));
        for (auto* p : std::initializer_list<juce::Component*> { &blendA, &blendB, &times }) p->setVisible (t == 1);
        blendPanel.setVisible (t == 1 || (t == 3 && mode == 1));
        for (auto* p : std::initializer_list<juce::Component*> { &instA, &instB, &instStrip }) p->setVisible (t == 3);
        advStitch.setVisible (night() && ! ctx.simple && t == 0); advBlend.setVisible (night() && ! ctx.simple && t == 1); advStitch.refresh(); advBlend.refresh();
        tabInst.selected = t == 3; tabInst.repaint();
        exportBar.setVisible (t != 2);
        effects.setVisible (t == 2);
        if (t == 2) effects.rebuild();
        exportBar.refresh(); exportBar.resized();
        if (t == 3) instStrip.refresh();
        repaint();
    }
    Context& ctx;
    TabBar tabs;
    SoundPanel hit;
    CombinedPanel combined;
    SoundPanel body;
    SoundPanel blendA, blendB;
    BlendPanel blendPanel;
    ExportBar exportBar;
    EffectsPage effects;
    SoundPanel instA, instB;        // the INSTRUMENT tab: Sound A and Sound B with their envelopes
    InstrumentStrip instStrip; HeaderMark mark;
    AdvancedStrip advStitch, advBlend;     // night, Advanced: under the combined sound
    FlatButton presetButton { "Preset  Init" }, savePreset { "Save preset" }, hq { "HQ  2x" }, settings { juce::String::fromUTF8 ("\xe2\x9a\x99") },
               undoButton { juce::String::fromUTF8 ("\xe2\x86\xb6 Undo") }, redoButton { juce::String::fromUTF8 ("\xe2\x86\xb7 Redo") },
               swap { juce::String::fromUTF8 ("\xe2\x87\x84") }, times { juce::String::fromUTF8 ("\xe2\x87\x84") }, advanced { "Advanced" };
    // night: the top bar picked in the mockups (icons with their words beside them, Advanced over Sound B, Swap by undo)
    NightButton tabStitch { "Stitch", nightui::stitch }, tabBlend { "Blend", nightui::blend }, tabFx { "FX", nightui::fx }, tabInst { "Instrument", nightui::instrument },
                advancedN { "Advanced", nightui::advanced }, swapN { "Swap", nightui::swap }, undoN { "Undo", nightui::undo }, redoN { "Redo", nightui::redo };
    ss::mutate::Icon helix; ss::mutate::Lights lights; ss::mutate::Note mutated; ss::mutate::Menu mutateMenu { { [this] { if (onMutate) onMutate(); }, [this] { if (onMutateBack) onMutateBack(); }, [this] { return ctx.proc.mutateOriginal(); }, [this] { return ctx.proc.getSettings().mode == 1; }, [this] (int i) { return ctx.proc.mutateLeaves (i, mutateMenu.getChoice()); }, [this] (const ss::mutation::Choice& c) { if (onChoice) onChoice (c); } } }; std::function<void()> onMutate, onMutateBack; std::function<void (const ss::mutation::Choice&)> onChoice;   // V19
    NightPresetBar presetBar; PresetBox presetBox; PresetNamer presetNamer; Hints hints; NewDot newDot;   // (V16: there is a newer Sound Stitch)
    std::function<bool()> blendSwappedForLabel = [] { return false; };
    std::unique_ptr<Overlay> overlay;
    std::unique_ptr<triad::ui::ThemePanel> themePanel;
};

SoundStitchEditor::SoundStitchEditor (SoundStitchProcessor& p)
    : juce::AudioProcessorEditor (p), proc (p), ctx { p, {}, {}, {}, {}, {} }
{
    look.applyLook();
    setLookAndFeel (&look); tooltips.setOpaque (false);      // (round corners)
    ctx.rendered = proc.getRenderedResult();
    ctx.refresh = [this] { refreshAll(); };
    ctx.openSplitter = [this] (ss::Chain* chain, int index, juce::String t, juce::Colour c)
    {
        openOverlay (std::make_unique<SplitterOverlay> (ctx, chain, index, t, c));
    };
    ctx.openTrim = [this] { openOverlay (std::make_unique<TrimOverlay> (ctx)); };
    ctx.openSettings = [this]
    {
        openOverlay (std::make_unique<SettingsOverlay> (ctx, [this] (float s) { setUiScale (s); }));
    };
    content = std::make_unique<Content> (ctx);
    addAndMakeVisible (*content);
    content->settings.onClick = [this] { ctx.openSettings(); };
    content->presetButton.onClick = [this] { showPresetMenu(); };
    content->savePreset.onClick = [this]
    {
        if (ss::ui::night()) { askSave(); return; }
        auto* w = question (*this, "Save preset", "Only the effects, to use again.");
        w->addTextEditor ("name", proc.currentPreset.isNotEmpty() ? proc.currentPreset : "My stitch"); if (ss::ui::night()) ss::ui::typeLook (*w->getTextEditor ("name"), ss::ui::soundColours().c, juce::Justification::centredLeft, ss::ui::menuBack());
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r) { if (r == 1) proc.savePreset (w->getTextEditorContents ("name")); refreshAll(); }), true);
    };
    content->hq.onClick = [this] { proc.hq = ! proc.hq.load(); proc.settingsChanged(); refreshAll(); };
    content->undoButton.onClick = [this] { proc.undo(); };
    content->redoButton.onClick = [this] { proc.redo(); };
    content->swap.onClick = [this] { proc.swapSounds(); };
    content->times.onClick = [this] { proc.swapBlend(); };
    ctx.setSimple = [this] (bool s) { setSimple (s); };
    content->advanced.onClick = [this] { setSimple (! ctx.simple); };
    // night: the top bar's buttons
    content->tabStitch.onClick = [this] { showTab (0); };
    content->tabBlend.onClick = [this] { showTab (1); };
    content->tabFx.onClick = [this] { showTab (2); };
    content->tabInst.later = false; content->tabInst.setEnabled (true);
    content->tabInst.setTooltip ("The instrument: each sound's envelope, the played note's envelope, Poly / Mono / Legato, glide, 808 slides, pitch bend and MPE");
    content->tabInst.onClick = [this] { showTab (3); };
    content->advancedN.onClick = [this] { setSimple (! ctx.simple); };
    content->undoN.onClick = [this] { proc.undo(); };
    content->redoN.onClick = [this] { proc.redo(); };
    content->swapN.onClick = [this] { const int t = content->tabs.selected; if (t == 1 || (t == 3 && proc.getSettings().mode == 1)) proc.swapBlend(); else proc.swapSounds(); };
    content->presetBar.onStep = [this] (int d) { stepPreset (d); };
    content->presetBar.onName = [this] { showPresetMenu(); }; content->presetBox.bar = &content->presetBar;
    content->presetBox.onPick = [this] (int id) { presetPicked (id, ownPresets (false)); }; content->presetBox.above = &content->presetNamer;
    // V17: hearts, folded folders, a new folder, another name or another folder for a preset
    content->presetBox.whose = juce::jlimit (0, 2, prefs().getIntValue ("presetsWhose", 0)); content->presetBox.onWhose = [] (int k) { prefs().setValue ("presetsWhose", k); prefs().saveIfNeeded(); }; content->presetBox.any = prefs().getBoolValue ("presetsWithAny", false); content->presetBox.onAny = [] (bool a) { prefs().setValue ("presetsWithAny", a); prefs().saveIfNeeded(); };
    content->presetBox.onHeart = [] (const juce::String& key, bool on) { auto k = juce::StringArray::fromLines (prefs().getValue ("presetHearts")); k.removeEmptyStrings(); k.removeString (key); if (on) k.add (key); prefs().setValue ("presetHearts", k.joinIntoString ("\n")); prefs().saveIfNeeded(); };
    content->presetBox.onFold = [this] (const juce::File& dir, bool folded) { const bool usual = dir != SoundStitchProcessor::presetFolder(); auto k = juce::StringArray::fromLines (prefs().getValue ("presetFolds")); k.removeEmptyStrings(); k.removeString (presetKey (dir)); if (folded != usual) k.add (presetKey (dir)); prefs().setValue ("presetFolds", k.joinIntoString ("\n")); prefs().saveIfNeeded(); };
    content->presetBox.onNewFolder = [this] (const juce::File& in) { askNewFolder (in); }; content->presetBox.onName = [this] (const juce::File& f) { askName (f); }; content->presetBox.onDrop = [this] (const juce::File& what, const juce::File& into) { dropPreset (what, into); };
    content->exportBar.onLaid = [this] { if (nightMode() && content->tabs.selected != 2) content->placeSwap(); };
    content->effects.onLaid = [this] { if (nightMode() && content->tabs.selected == 2) content->placeSwap(); };
    content->ctx.chainsChanged = [this] { refreshAll(); content->effects.rebuild(); };   // V20
    // V19: MUTATE
    mutateChoice = ss::mutation::Choice::fromText (prefs().getValue ("mutate")); content->onChoice = [this] (const ss::mutation::Choice& c) { mutateChoice = c; if (const auto t = c.toText(); t != prefs().getValue ("mutate")) { prefs().setValue ("mutate", t); prefs().saveIfNeeded(); } }; content->onMutate = content->helix.onMutate = [this] { content->helix.hit(); juce::Component::SafePointer<SoundStitchEditor> me (this); proc.mutateLater (mutateChoice, [me] (const SoundStitchProcessor::Mutated& r) { if (me != nullptr) me->mutatedNow (r); }); }; content->onMutateBack = content->mutated.onBack = [this] { mutateBack(); }; content->helix.onMenu = [this] { openMutateMenu(); }; content->mutateMenu.onClose = [this] { content->helix.setOpen (false); };
    ctx.simple = prefs().getBoolValue ("simpleDefault", true);
    content->blendSwappedForLabel = [this] { return proc.getSettings().blendSwapped; };
    content->tabs.onChange = [this] (int t) { showTab (t); };
    setWantsKeyboardFocus (true);
    themeWatcher = std::make_unique<triad::ui::ThemeWatcher> ([this]
    {
        look.applyLook();
        sendLookAndFeelChange();
        refreshAll();
    });
    proc.addChangeListener (this);
    scale = (float) prefs().getDoubleValue ("scale", 0.85);
    if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay(); d != nullptr && ss::ui::nightMode())   // V11's window is taller: on a small screen it opens a little smaller, so all of it fits
        scale = juce::jmin (scale, juce::jmax (0.6f, (float) d->userArea.getHeight() / (float) nightPageHeight (3, true)));
    setSimple (ctx.simple);   // the view chosen in the settings (Advanced unless set to Simple)
    content->showTab (proc.getSettings().mode);
    refreshAll();
    keyMonitor = ss::installCommandKeyMonitor (*this, [this] (const juce::KeyPress& k) { return commandKey (k); });
    content->newDot.getVersions().windowOpened();
}

SoundStitchEditor::~SoundStitchEditor()
{
    ss::removeCommandKeyMonitor (keyMonitor);
    proc.removeChangeListener (this);
    content.reset();
    setLookAndFeel (nullptr);
}

void SoundStitchEditor::setUiScale (float s)
{
    scale = juce::jlimit (0.6f, 1.6f, s);
    const bool instTab = content != nullptr && content->tabs.selected == 3 && ss::ui::night();
    const int h = ss::ui::night() ? nightPageHeight (content != nullptr ? content->tabs.selected : 0, ctx.simple) : instTab ? simpleHeight + advancedExtra (3) : (ctx.simple ? simpleHeight : advancedHeight());   // Advanced and the Instrument tab grow the window down
    content->setBounds (0, 0, baseWidth, h);
    content->setTransform (juce::AffineTransform::scale (scale));
    setSize (juce::roundToInt (baseWidth * scale), juce::roundToInt (h * scale));
}
// Advanced (night): the cards grow by their knob rows and the combined sound by its controls, so every waveform keeps
// the size it has in Simple; the window grows down by that much (the FX tab keeps the Simple height)
int SoundStitchEditor::advancedHeight() const
{
    if (! ss::ui::night()) return baseHeight;
    return simpleHeight + advancedExtra (content != nullptr ? content->tabs.selected : 0);
}
void SoundStitchEditor::setSimple (bool s)
{
    ctx.simple = s;
    content->advanced.tinted = ! s;
    content->advanced.litColour = ss::ui::soundColours().c;
    content->advanced.repaint();
    content->advancedN.selected = ! s;
    content->advancedN.repaint();
    setUiScale (scale);
    // every panel lays itself out again (their sizes may not change, what they show does)
    std::function<void (juce::Component&)> relayout = [&] (juce::Component& c) { c.resized(); for (auto* ch : c.getChildren()) relayout (*ch); };
    refreshAll();
    relayout (*content);
    content->repaint();
}

void SoundStitchEditor::paint (juce::Graphics& g) { g.fillAll (page()); }
void SoundStitchEditor::resized() {}

void SoundStitchEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    ctx.rendered = proc.getRenderedResult();
    refreshAll();
}

void SoundStitchEditor::refreshAll()
{
    if (content == nullptr) return;
    // undo / a preset can change the mode: the tab follows (unless FX is open)
    const int mode = proc.getSettings().mode;
    if (content->tabs.selected < 2 && content->tabs.selected != mode) content->showTab (mode);
    if (content->tabs.selected == 0) { content->hit.refresh(); content->body.refresh(); content->combined.refresh(); content->advStitch.refresh(); }
    if (content->tabs.selected == 1) { content->blendA.refresh(); content->blendB.refresh(); content->blendPanel.refresh(); content->advBlend.refresh(); }
    if (content->tabs.selected == 3)
    {
        content->showTab (3);   // (the mode may have changed: the combined or the blended sound)
        content->instA.refresh(); content->instB.refresh(); content->instStrip.refresh();
        if (mode == 0) content->combined.refresh(); else content->blendPanel.refresh();
    }
    content->exportBar.refresh();
    if (content->effects.isVisible()) content->effects.refresh();
    const int n = content->effects.effectCount();
    content->tabs.effectsCount = n > 0 ? juce::String (n) : juce::String();
    content->tabs.repaint();
    content->undoButton.setEnabled (proc.canUndo());
    content->redoButton.setEnabled (proc.canRedo());
    content->undoN.setEnabled (proc.canUndo());
    content->redoN.setEnabled (proc.canRedo());
    {
        // night: the preset bar shows the name, and where it sits in the list (Init first)
        const auto files = stepFiles (false);
        content->presetBar.count = 5; content->presetBar.show (proc.currentPreset.isNotEmpty() ? proc.currentPreset : "Init", presetPlace (files) % 5);   // (five dots, round and round: there are too many presets for one each)
        if (content->presetBox.isOpen()) content->presetBox.setCurrent (proc.currentPreset);
    }
    content->presetButton.setButtonText (juce::String ("Preset  ") + (proc.currentPreset.isNotEmpty() ? proc.currentPreset : "Init") + juce::String::fromUTF8 ("  \xe2\x96\xbe"));
    content->hq.tinted = proc.hq.load();
    content->hq.litColour = soundColours().c;
    content->repaint();
}

void SoundStitchEditor::openOverlay (std::unique_ptr<Overlay> o)
{
    content->overlay = std::move (o);
    content->overlay->onClose = [this] { juce::Component::SafePointer<SoundStitchEditor> safe (this); juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->closeOverlay(); }); };
    content->addAndMakeVisible (*content->overlay);
    content->overlay->setBounds (content->getLocalBounds());
}

void SoundStitchEditor::closeOverlay()
{
    content->overlay.reset();
    // a splitter's bands may have changed: the chains rebuild
    refreshAll();
    content->effects.rebuild();
}

void SoundStitchEditor::openThemeEditor()
{
    content->themePanel = std::make_unique<triad::ui::ThemePanel>();
    content->addAndMakeVisible (*content->themePanel);
    content->themePanel->setBounds (content->getLocalBounds());
    content->themePanel->open();
}

// V13: the presets that come with it, folder by folder, then one's own (effects only, all of them)
juce::PopupMenu SoundStitchEditor::presetMenu (juce::Array<juce::File>& files)
{
    juce::PopupMenu m; menuColour() = accent(); if (! ss::ui::night()) m.addSectionHeader ("PRESETS"); m.addItem (1, "Init", true, proc.currentPreset.isEmpty()); m.addSeparator();
    const auto& all = ss::presets::all(); for (const auto& f : ss::presets::folders()) { juce::PopupMenu in; bool here = false; for (int i = 0; i < (int) all.size(); ++i) if (all[(size_t) i].folder == f) { const bool on = all[(size_t) i].name == proc.currentPreset; here = here || on; in.addItem (1000 + i, all[(size_t) i].name, true, on); } m.addSubMenu (f, in, true, nullptr, here); }
    files = ownPresets (true);
    { juce::PopupMenu mine; bool here = false; for (int i = 0; i < files.size(); ++i) { const bool on = files[i].getFileNameWithoutExtension() == proc.currentPreset && ss::presets::find (proc.currentPreset) < 0; here = here || on; mine.addItem (100000 + i, files[i].getFileNameWithoutExtension(), true, on); } m.addSubMenu ("Mine", mine, ! files.isEmpty(), nullptr, here); }
    m.addSeparator(); m.addItem (2, "Show my folder"); m.addItem (3, "Reset everything"); return m;
}
void SoundStitchEditor::presetPicked (int r, const juce::Array<juce::File>& files)
{
    if (r == 1) proc.initPreset(); else if (r == 2) { SoundStitchProcessor::presetFolder().createDirectory(); SoundStitchProcessor::presetFolder().revealToUser(); } else if (r == 3) proc.resetAll();
    else if (r >= 100000 && r - 100000 < files.size()) proc.loadPreset (files[r - 100000]); else if (r >= 1000) proc.loadFactory (r - 1000); else return;
    refreshAll(); content->effects.rebuild();
}
// V19: what MUTATE saves: Mutations / 12-30-26 Mutations / Name [Mutated 1]
static bool isMutation (const juce::File& f) { const auto m = SoundStitchProcessor::mutationFolder(); return f == m || f.isAChildOf (m); }
static int dayOf (const juce::File& f) { const auto n = f.getFileName(); return n.length() > 8 && n[2] == '-' && n[5] == '-' ? n.substring (6, 8).getIntValue() * 10000 + n.substring (0, 2).getIntValue() * 100 + n.substring (3, 5).getIntValue() : 0; }
static juce::String folderWord (const juce::File& f) { const auto n = f.getFileName(); return isMutation (f) && dayOf (f) > 0 ? n.substring (0, 8).replaceCharacter ('-', '/') + n.substring (8) : n; }   // (a day is written 12/30/26; a folder's name can't have that sign)
// V17: one's own presets, in folders as deep as one likes: real ones, so what is made in the Finder is there too. Read again when the menu opens, otherwise every few seconds at most
const std::vector<SoundStitchEditor::OwnFolder>& SoundStitchEditor::ownFolders (bool fresh)
{
    const double now = juce::Time::getMillisecondCounterHiRes(); if (! fresh && now - ownRead < 4000.0) return own; ownRead = now; own.clear(); int files = 0; const auto natural = [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; };
    std::function<void (const juce::File&, int)> read = [&] (const juce::File& dir, int deep)
    {
        OwnFolder f; f.dir = dir; f.deep = deep; f.mutated = isMutation (dir); f.files = dir.findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, false, "*.sspreset"); std::sort (f.files.begin(), f.files.end(), natural); files += f.files.size(); own.push_back (std::move (f)); if (deep >= 24 || files > 20000 || own.size() > 2000) return;
        auto in = dir.findChildFiles (juce::File::findDirectories | juce::File::ignoreHiddenFiles, false); std::sort (in.begin(), in.end(), natural); if (dir == SoundStitchProcessor::mutationFolder()) std::stable_sort (in.begin(), in.end(), [] (const juce::File& a, const juce::File& b) { return dayOf (a) > dayOf (b); }); else std::stable_partition (in.begin(), in.end(), [] (const juce::File& d) { return ! isMutation (d); }); for (auto& d : in) if (! d.isSymbolicLink()) read (d, deep + 1);   // (V19: the mutations at the end, the newest day first)
    };
    read (SoundStitchProcessor::presetFolder(), 0); return own;
}
juce::Array<juce::File> SoundStitchEditor::ownPresets (bool fresh) { juce::Array<juce::File> a; for (auto& f : ownFolders (fresh)) a.addArray (f.files); return a; }
// The ones Prev and Next go through: not the mutations, except when one of them is open
juce::Array<juce::File> SoundStitchEditor::stepFiles (bool fresh) { const bool in = isMutation (proc.currentPresetFile); juce::Array<juce::File> a; for (auto& f : ownFolders (fresh)) if (! f.mutated || in) a.addArray (f.files); return a; }
juce::String SoundStitchEditor::presetKey (const juce::File& f) const { const auto root = SoundStitchProcessor::presetFolder(); return "m:" + (f == root ? juce::String() : f.getRelativePathFrom (root).replaceCharacter ('\\', '/')); }
// A preset with its files is as large as its sounds; for the list only what stands before them is read
static std::unique_ptr<juce::XmlElement> presetWithoutSounds (const juce::File& f)
{
    juce::FileInputStream in (f); if (! in.openedOk()) return {}; juce::MemoryBlock all; constexpr int step = 65536; juce::HeapBlock<char> part (step); static const char mark[] = "<SOUND "; for (size_t from = 0;;) { const int n = in.read (part, step); if (n <= 0) break; all.append (part, (size_t) n); const char* d = static_cast<const char*> (all.getData()); const auto* at = std::search (d + from, d + all.getSize(), mark, mark + 7); if (at != d + all.getSize()) { all.setSize ((size_t) (at - d)); return juce::parseXML (all.toString() + "</SOUNDSTITCH>"); } from = all.getSize() > 8 ? all.getSize() - 8 : 0; } return juce::parseXML (all.toString());
}
std::vector<ss::ui::PresetBox::Folder> SoundStitchEditor::presetFolders()
{
    const auto hearts = juce::StringArray::fromLines (prefs().getValue ("presetHearts")), folds = juce::StringArray::fromLines (prefs().getValue ("presetFolds")); std::vector<ss::ui::PresetBox::Folder> v; const auto& all = ss::presets::all();
    for (const auto& f : ss::presets::folders()) { ss::ui::PresetBox::Folder o; o.name = f; for (int i = 0; i < (int) all.size(); ++i) if (all[(size_t) i].folder == f) { ss::ui::PresetBox::Item it; it.name = all[(size_t) i].name; it.effects = ss::presets::effectsOf (i); it.id = 1000 + i; it.key = "f:" + it.name; it.heart = hearts.contains (it.key); o.items.push_back (std::move (it)); } v.push_back (std::move (o)); }
    static std::map<juce::String, std::pair<juce::int64, std::vector<juce::String>>> known; static std::map<juce::String, bool> withFiles; int n = 0;   // (which effects are in a file: read once, and again when it has changed)
    for (const auto& f : ownFolders (true))
    {
        if (f.mutated && f.deep > 1 && f.files.isEmpty()) continue; ss::ui::PresetBox::Folder o; o.own = true; o.mutated = f.mutated; o.dir = f.dir; o.deep = f.deep; o.name = f.deep == 0 ? juce::String ("My presets") : folderWord (f.dir); o.folded = folds.contains (presetKey (f.dir)) != (f.deep > 0);
        for (const auto& file : f.files)
        {
            ss::ui::PresetBox::Item it; it.name = file.getFileNameWithoutExtension(); it.id = 100000 + n++; it.file = file; it.key = presetKey (file); it.heart = hearts.contains (it.key); auto& k = known[file.getFullPathName()]; auto& filed = withFiles[file.getFullPathName()];
            if (const auto when = file.getLastModificationTime().toMilliseconds(); k.first != when) { k.first = when; k.second.clear(); if (auto xml = presetWithoutSounds (file)) { filed = xml->hasAttribute ("withFiles"); ss::Settings s; s.fromTree (juce::ValueTree::fromXml (*xml).getChildWithName ("SETTINGS")); for (auto* c : { &s.chainA, &s.chainB, &s.chainC }) for (auto& e : c->effects) { k.second.push_back (e->type); if (e->isSplitter()) { std::vector<juce::String> in; for (const auto& band : static_cast<ss::SplitterEffect&> (*e).bandChains) for (const auto& q : band.effects) if (std::find (in.begin(), in.end(), q->type) == in.end()) in.push_back (q->type); k.second.insert (k.second.end(), in.begin(), in.end()); } } }   /* (a splitter: then what is in its bands, each once) */ } it.effects = k.second; it.files = filed; o.items.push_back (std::move (it));
        }
        v.push_back (std::move (o));
    }
    return v;
}
std::vector<ss::ui::PresetNamer::Place> SoundStitchEditor::presetPlaces (const juce::File& without)
{
    std::vector<ss::ui::PresetNamer::Place> v; for (const auto& f : ownFolders (true)) if (! f.mutated && (without == juce::File() || ! (f.dir == without || f.dir.isAChildOf (without)))) v.push_back ({ f.deep == 0 ? juce::String ("My presets") : f.dir.getFileName(), f.dir, f.deep }); return v;
}
void SoundStitchEditor::askSave()
{
    const auto root = SoundStitchProcessor::presetFolder(); const bool mine = proc.currentPresetFile.getFileNameWithoutExtension() == proc.currentPreset && proc.currentPresetFile.existsAsFile(); ss::ui::PresetNamer::Job j; j.title = "Save this preset"; j.empty = "Name this preset"; j.go = "Save"; j.note = "There is one with this name in this folder. Replace it?"; j.text = mine ? proc.currentPreset : juce::String(); j.places = presetPlaces ({}); j.in = mine ? proc.currentPresetFile.getParentDirectory() : root.getChildFile (prefs().getValue ("presetSaveIn"));
    j.check = [] (const juce::String& n, const juce::File& in) { return in.getChildFile (n + ".sspreset").existsAsFile() ? juce::String ("Replace") : juce::String(); };
    auto save = [this, root] (const juce::String& n, const juce::File& in, bool withFiles) { if (! proc.savePreset (n, in, withFiles)) { ss::ui::say (*this, "Couldn't write " + in.getChildFile (n + ".sspreset").getFullPathName()); return; } prefs().setValue ("presetSaveIn", in == root ? juce::String() : in.getRelativePathFrom (root)); prefs().saveIfNeeded(); ownRead = -1.0e9; refreshAll(); if (content->presetBox.isOpen()) content->presetBox.refill (presetFolders()); }; const bool sounds = proc.getSound (0).loaded() || proc.getSound (1).loaded();
    if (sounds)   // V18 (30 Dec, 02:18 and 03:43): with its sounds everything stands as it stood; which of the two it was last time is remembered
    {
        const bool two = proc.getSound (0).loaded() && proc.getSound (1).loaded(); j.eitherName = "Sound files"; j.either = { "Included", "Not included" }; j.eitherSays = { two ? "Both sounds are saved in the preset. It opens exactly as it is now." : "The sound is saved in the preset. It opens exactly as it is now.", "Only the effects are saved, to use them on other sounds." }; j.pick = prefs().getBoolValue ("presetSounds", true) ? 0 : 1; j.onPick = [] (int k) { prefs().setValue ("presetSounds", k == 0); prefs().saveIfNeeded(); };
    }
    j.done = [save, sounds] (const juce::String& n, const juce::File& in) { save (n, in, sounds && prefs().getBoolValue ("presetSounds", true)); };
    addsFolder (j); content->presetNamer.open (std::move (j));
}
void SoundStitchEditor::addsFolder (ss::ui::PresetNamer::Job& j)   // "Add folder" where one says into which folder it goes
{
    j.newFolder = [this] (const juce::String& n, const juce::File& d) { const auto made = d.getChildFile (n); if (const auto r = made.createDirectory(); r.failed()) { ss::ui::say (*this, r.getErrorMessage()); return juce::File(); } ownRead = -1.0e9; if (content->presetBox.isOpen()) content->presetBox.refill (presetFolders()); return made; }; j.again = [this] { return presetPlaces ({}); };
}
void SoundStitchEditor::askNewFolder (const juce::File& in)
{
    ss::ui::PresetNamer::Job j; j.title = "New folder"; j.empty = "Name this folder"; j.go = "Create"; j.places = presetPlaces ({}); j.in = in; j.check = [] (const juce::String& n, const juce::File& d) { return d.getChildFile (n).exists() ? juce::String ("!It is there already") : juce::String(); };
    j.done = [this] (const juce::String& n, const juce::File& d) { const auto made = d.getChildFile (n); if (const auto r = made.createDirectory(); r.failed()) { ss::ui::say (*this, r.getErrorMessage()); return; } ownRead = -1.0e9; content->presetBox.refill (presetFolders(), made); }; content->presetNamer.open (std::move (j));
}
void SoundStitchEditor::askName (const juce::File& what, const juce::File& into)
{
    const bool folder = what.isDirectory(); const juce::String end = folder ? "" : ".sspreset"; ss::ui::PresetNamer::Job j; j.title = folder ? "Name or move this folder" : "Name or move this preset"; j.empty = folder ? "Name this folder" : "Name this preset"; j.go = "Done"; j.text = folder ? what.getFileName() : what.getFileNameWithoutExtension(); j.places = presetPlaces (folder ? what : juce::File()); j.in = into == juce::File() ? what.getParentDirectory() : into; if (isMutation (what)) { const auto day = what.getParentDirectory(); j.places.push_back ({ folderWord (day), day, 0 }); j.title = "Name or move this mutation"; j.also = "Show in its folder"; j.doAlso = [what] { what.revealToUser(); }; }   // (V19: it can go to one's own presets, or stay where it is)
    j.check = [what, end] (const juce::String& n, const juce::File& d) { const auto to = d.getChildFile (n + end); return to != what && to.exists() ? juce::String ("!There is one with this name") : juce::String(); };
    j.done = [this, what, end] (const juce::String& n, const juce::File& d)
    {
        movePreset (what, d.getChildFile (n + end));
    };
    if (! folder) { addsFolder (j); j.more = "Delete"; j.doMore = [this, what] (const juce::String&, const juce::File&) { askDelete (what); }; } content->presetNamer.open (std::move (j));
}
// V18 (30 Dec, 03:43): one of one's own presets goes to the Trash, after a question
void SoundStitchEditor::askDelete (const juce::File& what)
{
    ss::ui::PresetNamer::Job j; j.title = "Delete this preset?"; j.text = what.getFileNameWithoutExtension(); j.note = "It goes to the Trash. You can get it back from there."; j.go = "Delete"; j.ask = true;
    j.done = [this, what] (const juce::String&, const juce::File&) { deletePreset (what); }; content->presetNamer.open (std::move (j));
}
bool SoundStitchEditor::deletePreset (const juce::File& what)
{
    if (! what.existsAsFile() || ! what.hasFileExtension ("sspreset") || ! what.isAChildOf (SoundStitchProcessor::presetFolder())) return false; if (! (trashForTests ? trashForTests (what) : what.moveToTrash())) { ss::ui::say (*this, "Couldn't move it to the Trash: " + what.getFullPathName()); return false; }
    { auto k = juce::StringArray::fromLines (prefs().getValue ("presetHearts")); k.removeEmptyStrings(); k.removeString (presetKey (what)); prefs().setValue ("presetHearts", k.joinIntoString ("\n")); prefs().saveIfNeeded(); } if (proc.currentPresetFile == what) proc.currentPresetFile = juce::File(); ownRead = -1.0e9; refreshAll(); if (content->presetBox.isOpen()) content->presetBox.refill (presetFolders()); return true;   // (what is loaded stays loaded)
}
void SoundStitchEditor::dropPreset (const juce::File& what, const juce::File& into) { const auto to = into.getChildFile (what.getFileName()); if (to.exists()) askName (what, into); else movePreset (what, to); }   // (one with this name is there already: another name, nothing is replaced)
bool SoundStitchEditor::movePreset (const juce::File& what, const juce::File& to)
{
        if (to.getFullPathName() == what.getFullPathName() || (to != what && to.exists())) return false; bool ok = what.exists(); if (ok && to == what) { const auto between = what.getSiblingFile (what.getFileName() + "~"); ok = ! between.exists() && what.moveFileTo (between) && between.moveFileTo (to); } else if (ok) ok = what.moveFileTo (to);   // (only a capital letter: some disks take both for the same file)
        if (! ok) { ss::ui::say (*this, "Couldn't move " + what.getFullPathName()); return false; } presetMoved (what, to); ownRead = -1.0e9; refreshAll(); if (content->presetBox.isOpen()) content->presetBox.refill (presetFolders()); return true;
}
void SoundStitchEditor::presetMoved (const juce::File& from, const juce::File& to)   // its heart, what is folded, and the one that is loaded go along
{
    const auto a = presetKey (from), b = presetKey (to); for (auto* name : { "presetHearts", "presetFolds" }) { auto k = juce::StringArray::fromLines (prefs().getValue (name)); k.removeEmptyStrings(); for (auto& q : k) if (q == a) q = b; else if (q.startsWith (a + "/")) q = b + q.substring (a.length()); prefs().setValue (name, k.joinIntoString ("\n")); } prefs().saveIfNeeded();
    if (proc.currentPresetFile == from) { proc.currentPresetFile = to; proc.currentPreset = to.getFileNameWithoutExtension(); } else if (proc.currentPresetFile.isAChildOf (from)) proc.currentPresetFile = to.getChildFile (proc.currentPresetFile.getRelativePathFrom (from));
}
ss::ui::PresetNamer& SoundStitchEditor::presetNamerForTests() { return content->presetNamer; }
ss::ui::PresetBox& SoundStitchEditor::presetBoxForTests() { return content->presetBox; }
ss::ui::Hints& SoundStitchEditor::hintsForTests() { return content->hints; }
// ---- V19: MUTATE (30 Dec, 07:23) ----
SoundStitchEditor::MutateParts SoundStitchEditor::mutateForTests() { return { content->helix, content->mutated, content->mutateMenu, content->lights }; }
void SoundStitchEditor::openMutateMenu() { auto& m = content->mutateMenu; if (m.isOpen()) { m.close(); return; } if (content->presetBox.isOpen()) content->presetBox.close(); content->mutated.leave(); m.open (mutateChoice); content->helix.setOpen (true); if (isShowing()) m.grabKeyboardFocus(); }
void SoundStitchEditor::mutateNow (juce::int64 seed) { content->helix.hit(); mutatedNow (proc.mutate (mutateChoice, seed)); }
void SoundStitchEditor::mutatedNow (const SoundStitchProcessor::Mutated& r)
{
    auto& c = *content; const bool open = c.mutateMenu.isOpen(); if (! r.any)
    {
        const bool effects = ! (proc.getSettings().chainA.effects.empty() && proc.getSettings().chainB.effects.empty() && proc.getSettings().chainC.effects.empty()), none = ! mutateChoice.knobs && ! mutateChoice.modes && ! mutateChoice.sounds;
        const juce::String why = none ? "Knobs, Modes and Sounds are all off." : ! effects ? (r.own[0] || r.own[1] ? "Your own sounds stay, and there is no effect yet." : "Add an effect or turn on Sounds.") : "What can change is locked."; c.mutated.show ("Nothing to change", why, {}); c.placeNote(); return;
    }
    ownRead = -1.0e9; refreshAll(); c.effects.rebuild(); if (c.presetBox.isOpen()) c.presetBox.refill (presetFolders()); const auto where = r.saved ? "Saved in " + folderWord (SoundStitchProcessor::mutationFolder().getChildFile (r.where)) : juce::String ("It could not be saved"); if (open) c.mutateMenu.mutated (r.name, where); else { c.mutated.show (r.name, where, r.original); c.placeNote(); } lightUp (r);
}
void SoundStitchEditor::mutateBack() { const auto was = proc.mutateOriginal(); if (! proc.mutateBack()) return; content->lights.stop(); refreshAll(); content->effects.rebuild(); if (content->mutateMenu.isOpen()) content->mutateMenu.wentBack(); else content->mutated.leave(); }
// What changed lights up, where it stands: on the FX page the rows of the effects, on the other pages the sound they belong to
void SoundStitchEditor::lightUp (const SoundStitchProcessor::Mutated& r)
{
    using R = juce::Rectangle<float>; auto& c = *content; const int light = ss::mutate::lightNamed (prefs().getValue ("mutateLight")); if (light == ss::mutate::noLight || ! ss::ui::night() || content->overlay != nullptr) return; ss::mutate::Scene s; s.me = c.helix.getBounds().toFloat().getPosition() + c.helix.centre(); s.room = c.getLocalBounds().toFloat(); s.lamp = ss::ui::menuLit (ss::ui::soundColours().c);
    const auto of = [&] (const juce::Component& x) { return c.getLocalArea (&x, x.getLocalBounds()).toFloat(); }; const int t = c.tabs.selected; std::array<bool, 3> any { r.brought[0], r.brought[1], false }; for (auto [side, row] : r.touched) { any[(size_t) side] = true; juce::ignoreUnused (row); }
    if (t == 2) for (int i = 0; i < 3; ++i)
    {
        if (! any[(size_t) i]) continue; auto& v = c.effects.chainAt (i); if (! v.isVisible()) continue; const auto l = of (v), n = of (c.effects.nameAt (i)); float foot = n.getBottom() + 6.0f; const int rows = (int) (i == 0 ? proc.getSettings().chainA : i == 1 ? proc.getSettings().chainB : proc.getSettings().chainC).effects.size(); if (rows > 0) foot = juce::jmin (l.getBottom(), l.getY() + (float) v.rowBounds (rows - 1).getBottom() + 6.0f);
        if (i < 2 && r.brought[(size_t) i]) s.goals.push_back ({ R (l.getX() - 2.0f, n.getY() - 2.0f, juce::jmin (l.getWidth(), 190.0f), n.getHeight() + 4.0f), i }); for (auto [side, row] : r.touched) if (side == i) { const auto b = v.rowBounds (row).toFloat().translated (l.getX(), l.getY()); if (b.getHeight() > 4.0f && b.getBottom() <= l.getBottom() + 2.0f) s.goals.push_back ({ b, i }); }
        const R col (l.getX() - 6.0f, n.getY() - 4.0f, l.getWidth() + 12.0f, foot - n.getY() + 8.0f); s.bands.push_back ({ col, i, 0.0, col });
    }
    else for (int i = 0; i < 3; ++i)
    {
        if (! any[(size_t) i]) continue; const juce::Component& card = i == 2 ? (proc.getSettings().mode == 1 ? static_cast<const juce::Component&> (c.blendPanel) : c.combined) : i == 0 ? (t == 0 ? c.hit : t == 1 ? c.blendA : c.instA) : (t == 0 ? c.body : t == 1 ? c.blendB : c.instB); const auto b = of (card); const auto wave = b.withTrimmedBottom (i == 2 ? 22.0f : 44.0f);
        s.goals.push_back ({ i == 2 ? R (b.getX() + 4.0f, b.getBottom() - 24.0f, 330.0f, 20.0f) : R (b.getX() + 6.0f, b.getBottom() - 42.0f, 230.0f, 34.0f), i }); s.bands.push_back ({ wave, i, 0.0, wave });
    }
    if (! s.goals.empty()) c.lights.start (std::move (s), light, [this] (R q) { content->lights.setVisible (false); auto im = ss::mutate::lettersOf (*content, q.getSmallestIntegerContainer()); content->lights.setVisible (true); return im; });
}
void SoundStitchEditor::showPresetMenu()
{
    if (ss::ui::night()) { content->mutateMenu.close(); auto& b = content->presetBox; if (b.isOpen()) { b.close(); return; } b.setBounds (content->getLocalBounds().withTrimmedTop (58)); b.open (presetFolders(), proc.currentPreset); return; }
    juce::Array<juce::File> files; auto m = presetMenu (files); juce::Component::SafePointer<SoundStitchEditor> me (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (ss::ui::night() ? static_cast<juce::Component*> (&content->presetBar) : &content->presetButton), [me, files] (int r) { if (me != nullptr && r > 0) me->presetPicked (r, files); });
}

void SoundStitchEditor::mockInstrumentTabForTests()
{
    content->tabStitch.selected = content->tabBlend.selected = content->tabFx.selected = false;
    content->tabInst.later = false; content->tabInst.setEnabled (true); content->tabInst.selected = true;
    content->repaint();
}
juce::Rectangle<int> SoundStitchEditor::combinedBoundsForTests() const { return getLocalArea (&content->combined, content->combined.getLocalBounds()); }
juce::Rectangle<int> SoundStitchEditor::exportBarBoundsForTests() const { return getLocalArea (&content->exportBar, content->exportBar.getLocalBounds()); }
void SoundStitchEditor::stepPreset (int d)
{
    // the preset bar's arrows: Init, the ones that come with it, then one's own, round and round
    const auto files = stepFiles (true); const int made = (int) ss::presets::all().size(), n = made + files.size() + 1, next = ((presetPlace (files) + d) % n + n) % n;
    if (next == 0) proc.initPreset(); else if (next <= made) proc.loadFactory (next - 1); else proc.loadPreset (files[next - 1 - made]);
    refreshAll();
    content->effects.rebuild();
}
int SoundStitchEditor::presetPlace (const juce::Array<juce::File>& files) const
{
    if (proc.currentPreset.isEmpty()) return 0; if (proc.currentPresetFile.getFileNameWithoutExtension() == proc.currentPreset) if (const int k = files.indexOf (proc.currentPresetFile); k >= 0) return (int) ss::presets::all().size() + 1 + k; if (const int k = ss::presets::find (proc.currentPreset); k >= 0) return k + 1;
    for (int i = 0; i < files.size(); ++i) if (files[i].getFileNameWithoutExtension() == proc.currentPreset) return (int) ss::presets::all().size() + 1 + i; return 0;
}
void SoundStitchEditor::showTab (int t)
{
    // STITCH and BLEND are the two ways the sound is made; FX shows the chains of whichever is in use
    if (t < 2 && proc.getSettings().mode != t) proc.edit ([t] (ss::Settings& s) { s.mode = t; });
    content->showTab (t);
    if (ss::ui::night()) setUiScale (scale);   // Advanced and the Instrument tab: the window fits the tab's knobs
    refreshAll();
}

bool SoundStitchEditor::commandKey (const juce::KeyPress& k)
{
    // copy / cut / paste / duplicate / select all: the waveform clicked last, if it is in this window and showing
    if (auto* w = ss::ui::WaveView::lastClicked(); w != nullptr && w->isShowing() && isParentOf (w) && w->keyPressed (k)) return true;
    return keyPressed (k);   // undo / redo
}
bool SoundStitchEditor::keyPressed (const juce::KeyPress& k)
{
    // FL Studio style: Cmd+Z undo / redo the last change, Cmd+Option+Z step back, Cmd+Shift+Z step forward
    const auto m = k.getModifiers();
    if (m.isCommandDown() && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z' || juce::CharacterFunctions::toLowerCase (k.getTextCharacter()) == 'z'))
    {
        if (m.isShiftDown()) proc.redo();
        else if (m.isAltDown()) proc.undo();
        else proc.undoToggle();
        return true;
    }
    if (m.isCommandDown() && ! m.isShiftDown() && (k.getKeyCode() == 'Y' || k.getKeyCode() == 'y')) { proc.redo(); return true; }
    return false;
}

juce::StringPairArray SoundStitchEditor::frameTimesForTests()
{
    juce::StringPairArray out;
    showTab (0);
    auto& w = content->combined.waveView();
    auto timePaint = [&w]
    {
        juce::Image img (juce::Image::ARGB, w.getWidth() * 2, w.getHeight() * 2, true);
        juce::Graphics g (img);
        g.addTransform (juce::AffineTransform::scale (2.0f));
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        w.paintEntireComponent (g, true);
        return juce::Time::getMillisecondCounterHiRes() - t0;
    };
    w.setView (0, 0.7 * proc.getHostRate());
    out.set ("paintFirst", juce::String (timePaint(), 2));
    w.settleForTests();   // (only how long the waveform itself takes, not the old picture fading out over it)
    double cached = 0;
    for (int i = 0; i < 20; ++i) cached += timePaint();
    out.set ("paintCached", juce::String (cached / 20.0, 2));
    // a drag: the settings change and the window refreshes, as on every mouse move
    double step = 0;
    for (int i = 0; i < 30; ++i)
    {
        const float ms = 15.0f + (float) i * 0.2f;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        proc.edit ([ms] (ss::Settings& s) { s.keepMs = ms; });
        refreshAll();
        step += juce::Time::getMillisecondCounterHiRes() - t0 + timePaint();
    }
    out.set ("dragStep", juce::String (step / 30.0, 2));
    return out;
}

void SoundStitchEditor::selectEffectForTests (int panel, int index)
{
    content->effects.select (panel, index);
}

void SoundStitchEditor::syncForTests() { proc.renderNow(); ctx.rendered = proc.getRenderedResult(); refreshAll(); }
ss::ui::WaveView& SoundStitchEditor::combinedWaveForTests() { return content->combined.waveView(); }
ss::ui::ArcKnob& SoundStitchEditor::keepKnobForTests() { return content->hit.keepKnobForTests(); }
ss::ui::WaveView& SoundStitchEditor::blendWaveForTests() { return content->blendPanel.waveView(); }
ss::ui::WaveView& SoundStitchEditor::soundWaveForTests (int index) { return index == 0 ? content->hit.waveView() : content->body.waveView(); }
juce::String SoundStitchEditor::autoNameForTests() { return content->exportBar.autoNameForTests(); }
ss::ui::ArcKnob& SoundStitchEditor::mixKnobForTests() { return content->blendPanel.mixKnobForTests(); }
ss::ui::SoundPanel& SoundStitchEditor::soundPanelForTests (int index) { return index == 0 ? content->hit : content->body; }
void SoundStitchEditor::openSplitterForTests() { ctx.openSplitter (&proc.editSettings().chainC, 0, "SPLITTER  COMBINED SOUND", ss::ui::soundColours().c); }
void SoundStitchEditor::openSaveForTests() { content->savePreset.onClick(); }
void SoundStitchEditor::openSettingsForTests() { content->settings.onClick(); }
void SoundStitchEditor::blendEnvelopeForTests (bool on) { content->blendPanel.showEnvelopeForTests (on); }
bool SoundStitchEditor::blendShowingPreviewForTests() const { return content->blendPanel.showingPreviewForTests(); }
void SoundStitchEditor::lookChangedForTests()
{
    look.applyLook();
    sendLookAndFeelChange();
    ss::ui::relayoutAll (*this);
    refreshAll();
}
void SoundStitchEditor::showStitchForTests() { closeOverlay(); showTab (0); content->combined.zoomToSeamForTests(); }
juce::Rectangle<int> SoundStitchEditor::presetButtonBoundsForTests() const { return getLocalArea (&content->presetButton, content->presetButton.getLocalBounds()); }
std::vector<std::pair<juce::String, std::function<void()>>> SoundStitchEditor::snapshotViewsForTests()
{
    return {
        { "effects-eq", [this] { closeOverlay(); showTab (2); selectEffectForTests (1, 1); } },
        { "effects-splitter", [this] { closeOverlay(); showTab (2); selectEffectForTests (1, 0); } },
        { "seam", [this] { closeOverlay(); showTab (0); content->combined.waveView().getChildComponent (0); auto& w = content->combined.waveView();
                            if (auto r = proc.getRenderedResult()) { const double k = r->info.stitchSample; w.setView (k - 0.0006 * r->sampleRate, k + 0.0006 * r->sampleRate); w.fitHeight(); } } },
        { "select", [this] { closeOverlay(); showTab (0); auto& w = content->combined.waveView();
                              if (auto r = proc.getRenderedResult()) { w.setView (0, 0.12 * r->sampleRate); w.setSelection (0.058 * r->sampleRate, 0.084 * r->sampleRate); } } },
        { "blend", [this] { closeOverlay(); showTab (1); proc.renderNow(); ctx.rendered = proc.getRenderedResult(); refreshAll(); } },
        { "blend-fx", [this] { closeOverlay(); showTab (2); selectEffectForTests (2, 0); } },
        { "splitter", [this] { closeOverlay(); showTab (0); ctx.openSplitter (&proc.editSettings().chainA, 1, "SPLITTER  SOUND A", soundColours().a); } },
        { "settings", [this] { closeOverlay(); ctx.openSettings(); } },
        { "empty", [this] { closeOverlay(); showTab (0); proc.clearSound (0); proc.clearSound (1); proc.renderNow(); ctx.rendered = proc.getRenderedResult(); refreshAll(); } }
    };
}
