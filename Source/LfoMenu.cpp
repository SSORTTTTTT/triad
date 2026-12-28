#include "LfoMenu.h"
#include "LearnFilm.h"
#include "TriadSigns.h"
#include "Stitch/StitchWidgets.h"
#include "Stitch/StitchFx.h"
#include "UiCommon.h"

using namespace triad::ui;
namespace
{
juce::Colour paper (float a) { return stitch::paper().withAlpha (juce::jlimit (0.0f, 1.0f, a)); }
float widthOf (const juce::String& t, const juce::Font& f) { return juce::GlyphArrangement::getStringWidth (f, t); }
void say (juce::Graphics& g, const juce::String& t, float x, float y, const juce::Font& f, juce::Colour c, juce::Justification j = juce::Justification::centredLeft, float w = 400.0f) { if (c.getAlpha() < 2) return; g.setFont (f); g.setColour (c); g.drawText (t, juce::Rectangle<float> (j.testFlags (juce::Justification::horizontallyCentred) ? x - w * 0.5f : j.testFlags (juce::Justification::right) ? x - w : x, y - 16.0f, w, 32.0f), j, false); }
juce::Font knobFont() { return stitch::body (15.5f, true); } juce::Font smallFont() { return stitch::body (12.5f, true); }
const char* const edgeWords[] { "Low cut", "High cut", "Sweep", "Widen" };
}
LfoMenu::LfoMenu (TriadProcessor& p, int b, int l) : processor (p), band (b), lfo (l), born (juce::Time::getMillisecondCounterHiRes()), last (born)
{
    setOpaque (false); typed.setTitle ("Search a knob"); typed.setSelectAllWhenFocused (false); ::stitch::typeLook (typed, lamp(), juce::Justification::centredLeft, juce::Colours::black); typed.setFont (stitch::light (25.0f)); typed.setMouseCursor (juce::MouseCursor::IBeamCursor); addAndMakeVisible (typed);
    typed.onTextChange = [this] { query = typed.getText().trim(); scroll = scrollTo = 0.0f; read(); place(); repaint(); }; typed.onEscapeKey = [this] { if (typed.isEmpty()) triad::ink::close(); else typed.setText ({}); };
    typed.onReturnKey = [this] { if (query.isEmpty()) return; for (auto& c : found) for (auto& k : c.knobs) { link (k); return; } };
    read(); setSize (wide, high); place(); startTimerHz (60);
}
LfoMenu::~LfoMenu() { stopTimer(); }
triad::ink::Sheet LfoMenu::sheet (std::shared_ptr<LfoMenu> menu, juce::Colour lamp) { triad::ink::Sheet s; s.lamp = lamp; s.body = menu; s.bodySize = { wide, high }; s.foot = 0.0f; return s; }
juce::Colour LfoMenu::bandInk() const { return TriadProcessor::isExtraChain (band) ? stitch::accent() : bandColour (band); }
juce::Colour LfoMenu::lamp() const { return stitch::accent().brighter (0.05f); }
double LfoMenu::seconds() const { return (juce::Time::getMillisecondCounterHiRes() - born) * 0.001; }
float LfoMenu::in (double order) const { return juce::jlimit (0.0f, 1.0f, (float) ((seconds() - 0.05 - 0.018 * order) / 0.25)); }
juce::String LfoMenu::lfoName() const { return lfo < processor.getLfoCount (band) ? processor.getLfoInfo (band, lfo).name : juce::String ("LFO"); }
juce::String LfoMenu::signature() const
{
    juce::String s; s << band << ":" << lfo << ":" << processor.getLfoCount (band) << ":" << processor.getStructureVersion() << "|"; for (int r : processor.getRoutesFrom (band, lfo)) { const auto i = processor.getRouteInfo (band, r); s << r << i.destination.kind << "." << i.destination.slotId << "." << i.destination.parameter << ","; }
    for (int k = 0; k < processor.getSlotCount (band); ++k) { const auto i = processor.getSlotInfo (band, k); s << i.name << (i.loaded ? "+" : "-"); for (int t : processor.lastTurned (band, k)) s << t << ","; } return s;
}
// The band and its effects, with their knobs. One with many shows the last ones turned, the rest are searched.
void LfoMenu::read()
{
    seen = signature(); columns.clear(); found.clear(); if (lfo >= processor.getLfoCount (band)) return; const auto routes = processor.getRoutesFrom (band, lfo); const auto routeTo = [&] (const D& d) { for (int r : routes) if (processor.getRouteInfo (band, r).destination == d) return r; return -1; };
    if (! TriadProcessor::isExtraChain (band))
    {
        Column c; c.name = "Band " + juce::String (band + 1); c.type = "band"; for (const auto& [kind, word] : { std::pair<D::Kind, const char*> { D::bandVolume, "Volume" }, { D::bandMix, "Mix" } }) { D d { kind, 0 }; c.knobs.push_back ({ d, word, routeTo (d) }); }
        for (int e = 0; e < 4; ++e) { D d { D::bandEdges, e }; if (const int r = routeTo (d); r >= 0) c.knobs.push_back ({ d, edgeWords[e], r }); } c.all = (int) c.knobs.size(); columns.push_back (std::move (c));
    }
    const auto destinations = processor.getDestinations (band); std::vector<D> mixes; for (const auto& [d, n] : destinations) if (d.kind == D::slotMix) mixes.push_back (d);
    for (int s = 0; s < processor.getSlotCount (band); ++s)
    {
        const auto info = processor.getSlotInfo (band, s); if (! info.hasContent) continue; Column c; c.name = info.name; c.slot = s; c.type = triad::ink::effectOf (info.format, info.name); auto* own = dynamic_cast<StitchFx*> (processor.getHostedEffect (band, s)); bool mix = false;
        for (const auto& [d, n] : processor.getEffectParameters (band, s)) { const int r = routeTo (d); if (own != nullptr && r < 0 && d.parameter < own->face().numKnobs() && ! own->face().knobUsed (d.parameter)) continue; mix = mix || n == "Mix"; c.knobs.push_back ({ d, n, r }); }
        if (s < (int) mixes.size()) c.knobs.push_back ({ mixes[(size_t) s], mix ? "Slot mix" : "Mix", routeTo (mixes[(size_t) s]) }); c.all = (int) c.knobs.size();
        if (const auto& q = query; q.isNotEmpty()) { Column f (c); f.knobs.clear(); for (const auto& k : c.knobs) if (k.name.containsIgnoreCase (q) || (q.length() > 1 && c.name.startsWithIgnoreCase (q))) f.knobs.push_back (k); f.all = (int) f.knobs.size(); if (f.all > 0) found.push_back (std::move (f)); continue; }
        if (c.all > 2 * rowsMost)
        {
            std::vector<Knob> few; const auto put = [&] (const Knob& k) { for (const auto& f : few) if (f.to == k.to) return; if ((int) few.size() < rowsMost - 1) few.push_back (k); }; for (const auto& k : c.knobs) if (k.route >= 0) put (k);
            for (int t : processor.lastTurned (band, s)) for (const auto& k : c.knobs) if (k.to.kind == D::effectParameter && k.to.parameter == t) { put (k); c.turnedLast = true; } for (const auto& k : c.knobs) put (k); c.knobs = std::move (few); c.more = true;
        }
        columns.push_back (std::move (c));
    }
    if (const auto& q = query; q.isNotEmpty() && ! columns.empty()) { Column f (columns.front()); f.knobs.clear(); for (const auto& k : columns.front().knobs) if (k.name.containsIgnoreCase (q)) f.knobs.push_back (k); f.all = (int) f.knobs.size(); if (f.all > 0) found.insert (found.begin(), std::move (f)); }
}
void LfoMenu::place()
{
    items.clear(); const auto f = knobFont(); const bool searching = query.isNotEmpty(); auto& list = searching ? found : columns; const auto t = processor.getTrigger (band); double order = 2; float x = 0.0f; const auto item = [&] (What w, R a, const juce::String& word, int c = -1, int k = -1) { Item i { w, a, word, c, k }; i.order = order; items.push_back (std::move (i)); };
    for (size_t c = 0; c < list.size(); ++c)
    {
        const auto& q = list[c]; const int rows = searching ? 4 : rowsMost, subs = juce::jmax (1, ((int) q.knobs.size() + (q.more ? 1 : 0) + rows - 1) / rows); float widest = 0.0f; for (const auto& k : q.knobs) widest = juce::jmax (widest, widthOf (k.name, f) + (k.route >= 0 ? 66.0f : 0.0f)); const float step = juce::jmax (columnStep, widest + 26.0f);
        const float headWide = 31.0f + widthOf (q.name, f) + (q.all > 2 * rowsMost && ! searching ? 9.0f + widthOf (juce::String (q.all) + " knobs", smallFont()) : searching ? 9.0f + widthOf (juce::String (q.all) + " found", smallFont()) : 0.0f); item (What::head, { x, 86.0f - 16.0f, headWide, 32.0f }, q.name, (int) c); order += 0.7;
        const float top = q.turnedLast && ! searching ? rowsTop + 21.0f : rowsTop, each = q.turnedLast && ! searching ? 29.0f : rowStep;
        for (size_t k = 0; k < q.knobs.size(); ++k) { const float X = x + step * (float) ((int) k / rows), Y = top + each * (float) ((int) k % rows), w = widthOf (q.knobs[k].name, f); item (What::knob, { X - 6.0f, Y - 15.0f, w + 12.0f, 30.0f }, q.knobs[k].name, (int) c, (int) k); if (q.knobs[k].route >= 0) item (What::amount, { X + w + 6.0f, Y - 15.0f, 66.0f, 30.0f }, {}, (int) c, (int) k); order += 0.6; }
        if (q.more && ! searching) item (What::rest, { x - 4.0f, top + each * (float) q.knobs.size() - 15.0f, 130.0f, 30.0f }, "Search the rest", (int) c); x += juce::jmax (step * (float) subs, headWide + 26.0f);
    }
    content = juce::jmax (0.0f, x - 26.0f); scrollTo = juce::jlimit (0.0f, juce::jmax (0.0f, content - view + 10.0f), scrollTo); scroll = juce::jmin (scroll, juce::jmax (0.0f, content - view + 10.0f)); order = 9;
    item (What::song, { -8.0f, 326.0f, 56.0f, 64.0f }, "Song"); item (What::audio, { 68.0f, 326.0f, 56.0f, 64.0f }, "Audio"); const auto small = stitch::body (14.0f, true); order = 11;
    if (t.audio) { const auto pair = [&] (float y, What a, const char* one, What b, const char* two) { float X = 226.0f; item (a, { X - 8.0f, y - 13.0f, widthOf (one, small) + 16.0f, 26.0f }, one); X += widthOf (one, small) + 24.0f; item (b, { X - 8.0f, y - 13.0f, widthOf (two, small) + 16.0f, 26.0f }, two); }; pair (312.0f, What::thisBand, "This band", What::fullSound, "Full sound"); pair (344.0f, What::everyHit, "Every hit", What::afterPause, "After a pause"); thresholdLine = { 226.0f, 376.0f, 128.0f, 0.0f }; item (What::threshold, { 218.0f, 364.0f, 200.0f, 24.0f }, "Threshold"); }
    const auto name = lfoName(); const float dx = t.audio ? 176.0f : 0.0f; item (What::add, { 256.0f + dx, 326.0f, 88.0f, 64.0f }, "Add an LFO"); item (What::remove, { 360.0f + dx, 326.0f, 92.0f, 64.0f }, "Remove " + name); learnArea = { 564.0f, 6.0f, 306.0f, 372.0f }; order = 6; item (What::learn, learnArea, "Learn");
    typed.setBounds (32, 0, 500, 40); over = -1;
}
void LfoMenu::resized() { place(); }
float LfoMenu::amountOf (int route) const { const auto i = processor.getRouteInfo (band, route); return i.invert ? -i.amount : i.amount; }
void LfoMenu::setAmount (int route, float v) { v = juce::jlimit (-1.0f, 1.0f, v); const auto i = processor.getRouteInfo (band, route); if (! juce::approximatelyEqual (i.amount, std::abs (v))) processor.setRouteAmount (band, route, std::abs (v)); if (v != 0.0f && i.invert != (v < 0.0f)) processor.setRouteInvert (band, route, v < 0.0f); }
void LfoMenu::link (Knob& k) { if (k.route >= 0) processor.removeRoute (band, k.route); else { processor.addRoute (band, lfo, k.to); linkedAt = seconds(); linkedTo = k.to; } read(); place(); repaint(); }
void LfoMenu::drawKnob (juce::Graphics& g, const Item& i, float a)
{
    const auto& c = (query.isNotEmpty() ? found : columns)[(size_t) i.column]; const auto& k = c.knobs[(size_t) i.knob]; const bool on = k.route >= 0; const auto ink = bandInk().brighter (0.08f); const float x = i.area.getX() + (i.what == What::knob ? 6.0f : 0.0f), y = i.area.getCentreY();
    if (i.what == What::knob)
    {
        const auto f = knobFont(); const auto& q = query; const int from = q.isNotEmpty() ? k.name.toLowerCase().indexOf (q.toLowerCase()) : -1; const auto base = on ? ink : paper (0.74f).interpolatedWith (lamp(), i.light); if (on && processor.getRouteInfo (band, k.route).muted) a *= 0.45f;
        if (from >= 0 && ! on) { const auto one = k.name.substring (0, from), two = k.name.substring (from, from + q.length()), three = k.name.substring (from + q.length()); float X = x; for (const auto& [s, z] : { std::pair<juce::String, juce::Colour> { one, base }, { two, paper (1.0f).interpolatedWith (lamp(), i.light) }, { three, base } }) { say (g, s, X, y, f, z.withMultipliedAlpha (a)); X += widthOf (s, f); } } else say (g, k.name, x, y, f, base.withMultipliedAlpha (a));
        if (on && k.to == linkedTo) if (const double s = seconds() - linkedAt; s >= 0.0 && s < 0.7) { const float e = (float) (s / 0.7); triad::ink::drawFrame (g, i.area.expanded (2.0f + 7.0f * e, -2.0f + 4.0f * e), ink.withMultipliedAlpha ((1.0f - e) * a), 6.0f, 1.9f); }
        return;
    }
    // Its wave, and how much; dragged from -100 to 100 %.
    juce::Path w; for (int n = 0; n <= 24; ++n) { const float u = (float) n / 24.0f; const P z (x + 3.0f + 18.0f * u, y - 4.5f * std::sin (u * 12.566f)); if (n) w.lineTo (z); else w.startNewSubPath (z); } g.setColour (ink.withMultipliedAlpha (a)); g.strokePath (w, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); say (g, juce::String (juce::roundToInt (amountOf (k.route) * 100.0f)) + "%", x + 27.0f, y, stitch::body (12.0f, true), paper (0.5f + 0.5f * i.light).withMultipliedAlpha (a));
}
void LfoMenu::paint (juce::Graphics& g)
{
    using triad::signs::Sign; const bool learning = processor.isLearningParameter(), searching = query.isNotEmpty(); const auto& list = searching ? found : columns; const auto warm = lamp(); const auto trigger = processor.getTrigger (band);
    {   // the search
        const float a = in (0); const P c (11.0f, 20.0f); g.setColour (paper (0.75f * a)); g.drawEllipse (R (16.5f, 16.5f).withCentre (c + P (-2.25f, -2.25f)), 2.5f); juce::Path h; h.startNewSubPath (c + P (4.2f, 4.2f)); h.lineTo (c + P (10.5f, 10.5f)); g.strokePath (h, juce::PathStrokeType (2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    {   // the band, its effects and their knobs
        juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (R (-10.0f, 62.0f, view + 20.0f, 222.0f).toNearestInt()); g.addTransform (juce::AffineTransform::translation (-scroll, 0.0f));
        for (const auto& i : items)
        {
            if (i.column < 0) continue; const float a = in (i.order); const float y = i.area.getCentreY(), x = i.area.getX(); if (i.what == What::knob || i.what == What::amount) { drawKnob (g, i, a); continue; }
            if (i.what == What::rest) { const auto c = warm.withMultipliedAlpha (a * (0.85f + 0.15f * i.light)); g.setColour (c); g.drawEllipse (R (10.0f, 10.0f).withCentre ({ x + 10.6f, y - 1.4f }), 1.6f); juce::Path h; h.startNewSubPath (x + 14.6f, y + 2.6f); h.lineTo (x + 18.4f, y + 6.4f); g.strokePath (h, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); say (g, i.word, x + 26.0f, y, stitch::body (14.0f, true), c); continue; }
            const auto& c = list[(size_t) i.column]; const auto ink = c.type == "band" ? bandInk().brighter (0.08f) : paper (0.75f + 0.25f * i.light); if (c.type == "band") { juce::Path h; for (int n = 0; n <= 40; ++n) { const float q = -1.0f + 2.0f * (float) n / 40.0f; const P z (x + 11.0f + 11.0f * q, y + 7.0f - 14.0f * std::pow (juce::jmax (0.0f, std::cos (q * 1.5708f)), 2.2f)); if (n) h.lineTo (z); else h.startNewSubPath (z); } g.setColour (ink.withMultipliedAlpha (a)); g.strokePath (h, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
            else if (c.type.isNotEmpty() && triad::ink::effectIcon()) triad::ink::effectIcon() (g, R (21.0f, 21.0f).withCentre ({ x + 11.0f, y }), c.type, ink.withMultipliedAlpha (a)); else { g.setColour (ink.withMultipliedAlpha (a)); g.drawRoundedRectangle (R (18.0f, 14.0f).withCentre ({ x + 11.0f, y }), 3.0f, 1.5f); }
            say (g, c.name, x + 31.0f, y, knobFont(), (c.type == "band" ? ink : paper (0.95f)).withMultipliedAlpha (a)); const float e = x + 40.0f + widthOf (c.name, knobFont()); if (searching) say (g, juce::String (c.all) + " found", e, y + 1.0f, smallFont(), paper (0.42f * a)); else if (c.all > 2 * rowsMost) say (g, juce::String (c.all) + " knobs", e, y + 1.0f, smallFont(), paper (0.42f * a)); if (c.turnedLast && ! searching) say (g, "Last turned", x, rowsTop - 3.0f, smallFont(), paper (0.42f * a));
        }
    }
    if (searching && found.empty()) say (g, "Nothing here is called that", 0.0f, 100.0f, stitch::body (15.0f, true), paper (0.42f)); else if (columns.size() <= 1 && ! searching) say (g, columns.empty() ? "No effect here yet" : "Add an effect to move its knobs", columns.empty() ? 0.0f : columnStep, columns.empty() ? 100.0f : 86.0f, stitch::body (14.0f, true), paper (0.42f * in (4)));
    // More than fits: it fades out where it goes on, and the line under it shows where one is.
    const float a9 = in (8); g.setColour (paper (0.08f * a9)); g.fillRect (R (0.0f, foot, 538.0f, 1.0f));
    if (scrolls()) { const float most = juce::jmax (1.0f, content - view + 10.0f), part = juce::jlimit (0.12f, 1.0f, view / content), at_ = scroll / most; const auto fade = [&] (float x, float w, bool right, float a) { if (a < 0.01f) return; g.setGradientFill ({ juce::Colours::black.withAlpha (right ? 0.0f : a), x, 0.0f, juce::Colours::black.withAlpha (right ? a : 0.0f), x + w, 0.0f, false }); g.fillRect (R (x, 62.0f, w, 222.0f)); }; fade (-11.0f, 70.0f, false, juce::jmin (1.0f, scroll / 30.0f)); fade (view - 60.0f, 71.0f, true, juce::jmin (1.0f, (most - scroll) / 30.0f)); g.setColour (warm.withMultipliedAlpha (a9)); g.fillRoundedRectangle (538.0f * (1.0f - part) * at_, foot - 1.0f, 538.0f * part, 3.0f, 1.5f); }
    say (g, "LFO triggered by", 0.0f, 312.0f, stitch::body (13.0f, true), paper (0.5f * a9)); if (trigger.audio) for (const auto& [t, y] : { std::pair<const char*, float> { "Listens to", 312.0f }, { "Starts at", 344.0f }, { "Threshold", 376.0f } }) say (g, t, 146.0f, y, smallFont(), paper (0.42f * in (11)));
    const double now = seconds(); const float dim = 0.6f;
    for (size_t n = 0; n < items.size(); ++n)
    {
        const auto& i = items[n]; if (i.column >= 0) continue; const float a = in (i.order), cx = i.area.getCentreX(); const bool hot = (int) n == over;
        switch (i.what)
        {
            case What::song: case What::audio: { const bool on = (i.what == What::audio) == trigger.audio; const float k = on ? 1.0f : dim + 0.4f * i.light; triad::signs::drawSign (g, i.what == What::song ? Sign::song : Sign::audio, { cx, 348.0f }, 0.84f, paper (0.95f * a * k), (on ? warm : paper (0.95f)).withMultipliedAlpha (a * k), band, on, hot || on ? now : -1.0); say (g, i.word, cx, 376.0f, smallFont(), (on ? warm : paper (0.72f + 0.28f * i.light)).withMultipliedAlpha (a), juce::Justification::centred); break; }
            case What::add: case What::remove: { const bool can = i.what == What::add || (lfo < processor.getLfoCount (band) && ! processor.getLfoInfo (band, lfo).bandLfo && processor.getLfoInfo (band, lfo).slot < 0); const float k = a * (can ? 1.0f : 0.27f); triad::ink::drawSign (g, i.what == What::add ? "addlfo" : "removelfo", { cx, 348.0f }, paper (0.9f * k), (can ? warm : paper (0.9f)).withMultipliedAlpha (k), 1.0f + 0.07f * i.light); say (g, i.word, cx, 376.0f, smallFont(), paper ((0.72f + (can ? 0.28f * i.light : 0.0f)) * k), juce::Justification::centred); break; }
            case What::thisBand: case What::fullSound: case What::everyHit: case What::afterPause: { const bool on = i.what == What::thisBand ? ! trigger.listenFull : i.what == What::fullSound ? trigger.listenFull : i.what == What::everyHit ? ! trigger.afterPause : trigger.afterPause; say (g, i.word, cx, i.area.getCentreY(), stitch::body (14.0f, true), (on ? warm : paper (0.72f + 0.28f * i.light)).withMultipliedAlpha (a), juce::Justification::centred); if (on) triad::ink::drawFrame (g, i.area.reduced (0.0f, 2.0f), warm.withMultipliedAlpha (a), 5.0f, 1.7f); break; }
            case What::threshold:
            {   // its line, the level running under it, and the light when the LFOs start again
                const auto l = thresholdLine; const float lo = TriadProcessor::minTriggerDb, hi = TriadProcessor::maxTriggerDb; const auto x = [&] (float db) { return l.getX() + l.getWidth() * juce::jlimit (0.0f, 1.0f, (db - lo) / (hi - lo)); }; g.setColour (paper (0.16f * a)); g.fillRoundedRectangle (l.getX(), l.getY() - 1.5f, l.getWidth(), 3.0f, 1.5f); const float to = x (level); if (to > l.getX() + 1.0f) { g.setColour ((level >= trigger.thresholdDb ? warm : paper (0.45f)).withMultipliedAlpha (a)); g.fillRoundedRectangle (l.getX(), l.getY() - 1.5f, to - l.getX(), 3.0f, 1.5f); }
                g.setColour (paper (a)); g.fillEllipse (R (11.0f + 2.0f * i.light, 11.0f + 2.0f * i.light).withCentre ({ x (trigger.thresholdDb), l.getY() })); say (g, juce::String (juce::roundToInt (trigger.thresholdDb)) + " dB", l.getRight() + 14.0f, l.getY(), stitch::body (13.0f, true), paper (0.85f * a)); break;
            }
            case What::learn:
            {
                const float k = in (i.order); triad::learnFilm::draw (g, { 566.0f, 14.0f }, filmAt >= 0.0 ? filmAt : juce::jmax (0.0, now - 0.25), warm, k, lfoName()); const auto f = stitch::light (25.0f); const juce::String word = learning ? "Turn a knob" : "Learn"; say (g, word, 716.0f, 316.0f, f, (learning ? warm : paper (0.96f).interpolatedWith (warm, i.light)).withMultipliedAlpha (k), juce::Justification::centred); if (learning || i.light > 0.02f) triad::ink::drawFrame (g, R (widthOf (word, f) + 30.0f, 40.0f).withCentre ({ 716.0f, 316.5f }), warm.withMultipliedAlpha (k * (learning ? 0.65f + 0.35f * (float) std::sin (now * 5.0) : i.light)), 9.0f, 2.0f);
                const auto g1 = stitch::body (13.0f, true); say (g, learning ? "in any plug-in window of this band" : "Turn any knob in a plug-in window", 716.0f, 344.0f, g1, paper (0.58f * k), juce::Justification::centred); say (g, learning ? juce::String ("click here to stop") : "to assign it to " + lfoName(), 716.0f, 362.0f, g1, paper (0.58f * k), juce::Justification::centred); break;
            }
            default: break;
        }
    }
}
void LfoMenu::paintOverChildren (juce::Graphics& g) { if (typed.isEmpty()) say (g, "Search a knob", 42.0f, 20.0f, stitch::light (25.0f), paper (0.34f * in (0))); }
int LfoMenu::at (P p) const { int best = -1; for (size_t n = 0; n < items.size(); ++n) { const auto& i = items[n]; const bool listed = i.column >= 0; if (listed && (p.x > view + 6.0f || p.y > 284.0f)) continue; if (i.area.contains (listed ? p + P (scroll, 0.0f) : p)) best = (int) n; } return best; }
void LfoMenu::mouseMove (const juce::MouseEvent& e)
{
    const int now = at (e.position); if (now != over) { over = now; repaint(); } if (over < 0) { setMouseCursor (juce::MouseCursor::NormalCursor); ::stitch::setHint (*this, {}); return; } const auto& i = items[(size_t) over]; const bool on = i.what == What::knob && (query.isNotEmpty() ? found : columns)[(size_t) i.column].knobs[(size_t) i.knob].route >= 0;
    setMouseCursor (i.what == What::amount || i.what == What::threshold ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::PointingHandCursor); const char* h = ""; switch (i.what) { case What::knob: h = on ? "Click to let it go" : "Click to link it"; break; case What::amount: h = "Drag for how much"; break; case What::rest: h = "All of its knobs"; break; case What::head: h = i.column >= 0 && ! (query.isNotEmpty() ? found : columns)[(size_t) i.column].type.startsWith ("band") ? "Open its window" : ""; break; case What::song: h = "Runs with the song"; break; case What::audio: h = "Starts when sound comes in"; break; case What::thisBand: h = "Listens to its own sound"; break; case What::fullSound: h = "Listens to everything"; break; case What::everyHit: h = "Starts again with every hit"; break; case What::afterPause: h = "Starts again after a beat of quiet"; break; case What::threshold: h = "How loud a sound has to be"; break; case What::add: h = "Another LFO"; break; case What::remove: h = "Remove this LFO"; break; case What::learn: h = "Then turn a knob"; break; } ::stitch::setHint (*this, h);
}
void LfoMenu::mouseExit (const juce::MouseEvent&) { over = -1; repaint(); }
void LfoMenu::mouseDown (const juce::MouseEvent& e)
{
    held = at (e.position); turned = false; slidingList = false; if (held < 0) { slidingList = scrolls() && std::abs (e.position.y - foot) < 9.0f && e.position.x < 548.0f; dragFrom = scrollTo; return; } const auto& i = items[(size_t) held];
    if (i.what == What::amount) dragFrom = amountOf ((query.isNotEmpty() ? found : columns)[(size_t) i.column].knobs[(size_t) i.knob].route); else if (i.what == What::threshold) mouseDrag (e);
}
void LfoMenu::mouseDrag (const juce::MouseEvent& e)
{
    const auto d = e.getOffsetFromDragStart().toFloat(); if (slidingList) { scrollTo = scroll = juce::jlimit (0.0f, juce::jmax (0.0f, content - view + 10.0f), dragFrom + d.x * content / 538.0f); repaint(); return; } if (held < 0 || held >= (int) items.size()) return; const auto& i = items[(size_t) held];
    if (i.what == What::amount) { turned = turned || d.getDistanceFromOrigin() > 2.0f; if (turned) { setAmount ((query.isNotEmpty() ? found : columns)[(size_t) i.column].knobs[(size_t) i.knob].route, dragFrom + (d.x - d.y) / (e.mods.isShiftDown() ? 700.0f : 170.0f)); repaint(); } }
    else if (i.what == What::threshold) { turned = true; auto t = processor.getTrigger (band); const auto l = thresholdLine; t.thresholdDb = (float) juce::roundToInt (TriadProcessor::minTriggerDb + (TriadProcessor::maxTriggerDb - TriadProcessor::minTriggerDb) * juce::jlimit (0.0f, 1.0f, (e.position.x - l.getX()) / l.getWidth())); processor.setTrigger (band, t); repaint(); }
}
void LfoMenu::mouseUp (const juce::MouseEvent& e) { const int was = held; held = -1; if (slidingList || turned || was < 0 || at (e.position) != was) return; doItem (was); }
void LfoMenu::mouseDoubleClick (const juce::MouseEvent& e) { if (const int n = at (e.position); n >= 0 && items[(size_t) n].what == What::amount) { const auto& i = items[(size_t) n]; setAmount ((query.isNotEmpty() ? found : columns)[(size_t) i.column].knobs[(size_t) i.knob].route, 1.0f); repaint(); } else if (n >= 0 && items[(size_t) n].what == What::threshold) { auto t = processor.getTrigger (band); t.thresholdDb = -24.0f; processor.setTrigger (band, t); repaint(); } }
void LfoMenu::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { if (! scrolls()) return; const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY; scrollTo = juce::jlimit (0.0f, juce::jmax (0.0f, content - view + 10.0f), scrollTo - d * 420.0f); repaint(); }
void LfoMenu::doItem (int n)
{
    if (n < 0 || n >= (int) items.size()) return; const auto i = items[(size_t) n]; auto& list = query.isNotEmpty() ? found : columns; auto t = processor.getTrigger (band); const auto trigger = [&] { processor.setTrigger (band, t); place(); repaint(); };
    switch (i.what)
    {
        case What::knob: link (list[(size_t) i.column].knobs[(size_t) i.knob]); break;
        case What::amount: case What::threshold: break;
        case What::head: if (const int s = list[(size_t) i.column].slot; s >= 0) processor.showEffect (band, s); break;
        case What::rest: typed.setText (list[(size_t) i.column].name, true); typed.setCaretPosition (typed.getText().length()); if (typed.isShowing()) { typed.grabKeyboardFocus(); typed.selectAll(); } break;
        case What::song: t.audio = false; trigger(); break; case What::audio: t.audio = true; trigger(); break; case What::thisBand: t.listenFull = false; trigger(); break; case What::fullSound: t.listenFull = true; trigger(); break; case What::everyHit: t.afterPause = false; trigger(); break; case What::afterPause: t.afterPause = true; trigger(); break;
        case What::add: if (const int made = processor.addLfo (band); made >= 0) { lfo = made; if (onShow) onShow (lfo); read(); place(); repaint(); } break;
        case What::remove: if (processor.removeLfo (band, lfo)) { lfo = juce::jmax (0, lfo - 1); if (onShow) onShow (lfo); read(); place(); repaint(); } break;
        case What::learn: if (onLearn) { if (processor.isLearningParameter()) onLearn (-1); else { int first = -1, open_ = -1; for (int s = 0; s < processor.getSlotCount (band); ++s) if (processor.getSlotInfo (band, s).loaded) { if (first < 0) first = s; if (processor.isEffectWindowOpen (band, s)) open_ = s; } onLearn (open_ >= 0 ? open_ : juce::jmax (0, first)); } } repaint(); break;
    }
}
void LfoMenu::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.08, (now - last) * 0.001); last = now; if (! isShowing()) return; if (! focused) { focused = true; typed.grabKeyboardFocus(); }
    if (lfo >= processor.getLfoCount (band)) lfo = juce::jmax (0, processor.getLfoCount (band) - 1); if (held < 0 && signature() != seen) { const auto before = processor.getRoutesFrom (band, lfo); const int most = before.empty() ? -1 : before.back(); bool was = false; for (const auto& c : columns) for (const auto& k : c.knobs) was = was || k.route == most; if (most >= 0 && ! was) { linkedAt = seconds(); linkedTo = processor.getRouteInfo (band, most).destination; } read(); place(); repaint(); }
    bool moves = seconds() < 1.0 || seconds() - linkedAt < 0.8; for (size_t n = 0; n < items.size(); ++n) { const float want = (int) n == over ? 1.0f : 0.0f; auto& l = items[n].light; if (std::abs (want - l) > 0.01f) { l += (want - l) * (float) (1.0 - std::exp (-dt * 18.0)); moves = true; } else l = want; } if (std::abs (scrollTo - scroll) > 0.3f) { scroll += (scrollTo - scroll) * (float) (1.0 - std::exp (-dt * 16.0)); moves = true; }
    if (processor.getTrigger (band).audio) { const float before = level; level = juce::jmax (processor.getTriggerStatus (band).levelDb, level - (float) dt * 60.0f); if (std::abs (level - before) > 0.05f) repaint (210, 362, 220, 30); }
    if (moves) repaint(); else { repaint (learnArea.expanded (24.0f, 10.0f).toNearestInt()); repaint (-8, 326, 150, 40); }
}
juce::StringArray LfoMenu::shownWords() const { juce::StringArray w; for (const auto& i : items) if (i.what == What::knob) w.add (i.word); return w; }
juce::Rectangle<float> LfoMenu::spot (const juce::String& what) const { for (const auto& i : items) if (i.word == what) return i.column >= 0 ? i.area.translated (-scroll, 0.0f) : i.area; return {}; }
bool LfoMenu::press (const juce::String& what) { for (size_t n = 0; n < items.size(); ++n) if (items[n].word == what && items[n].what != What::head) { doItem ((int) n); return true; } return false; }
