#include "MoveMenu.h"
#include "Stitch/StitchWidgets.h"
#include "Stitch/WasClick.h"
#include "UiCommon.h"

using namespace triad::ui;
namespace
{
using D = TriadProcessor::Destination; const juce::Colour red (0xffe5564f);
juce::Colour paper (float a) { return stitch::paper().withAlpha (juce::jlimit (0.0f, 1.0f, a)); }
float wideOf (const juce::String& t, const juce::Font& f) { return juce::GlyphArrangement::getStringWidth (f, t); }
void say (juce::Graphics& g, const juce::String& t, float x, float y, const juce::Font& f, juce::Colour c, juce::Justification j = juce::Justification::centredLeft) { g.setFont (f); g.setColour (c); g.drawText (t, juce::Rectangle<float> (j.testFlags (juce::Justification::horizontallyCentred) ? x - 250.0f : j.testFlags (juce::Justification::right) ? x - 500.0f : x, y - 16.0f, 500.0f, 32.0f), j, false); }
float uOf (float hz) { return juce::jlimit (0.0f, 1.0f, std::log (juce::jmax (1.0f, hz) / 20.0f) / std::log (1000.0f)); }
float hzOf (float u) { return 20.0f * std::pow (1000.0f, u); }
constexpr int choices[] { 1, 2, 4, 8, 16, 32 };
}
MoveMenu::MoveMenu (TriadProcessor& p, int b) : processor (p), band (b), last (juce::Time::getMillisecondCounterHiRes()), born (last) { setSize (wide, high); words(); startTimerHz (60); }
MoveMenu::~MoveMenu() { stopTimer(); stopCount(); if (state == State::drawing || state == State::armed) drop(); }
triad::ink::Sheet MoveMenu::sheet (std::shared_ptr<MoveMenu> m) { triad::ink::Sheet s; s.body = m; s.bodySize = { wide, high }; return s; }
juce::Colour MoveMenu::ink() const { return bandColour (band); }
int MoveMenu::lengthIndex() const
{
    const auto& all = triad::mod::lengths(); const int column = kind == 0 ? 1 : kind == 1 ? 2 : 0; const double want = bars * (kind == 0 ? 1.0 : kind == 1 ? 1.5 : 2.0 / 3.0); int best = triad::mod::defaultLength(); double off = 1.0e9;
    for (int i = 0; i < (int) all.size(); ++i) { const auto& l = all[(size_t) i]; if (l.column != column) continue; const double b = l.bars > 0.0 ? l.bars : l.beats / 4.0; if (b > 0.0 && std::abs (b - want) < off) { off = std::abs (b - want); best = i; } } return best;
}
double MoveMenu::lengthBeats() const { return juce::jmax (0.25, triad::mod::lengthInBeats (lengthIndex(), processor.getSongPlace().beatsPerBar)); }
std::vector<float> MoveMenu::cuts() const
{
    auto c = processor.effectiveCrossovers(); for (auto& f : c) f = uOf (f); if (edge < 0 || (state != State::drawing && state != State::done && state != State::armed)) return c; const float uL = band > 0 ? c[(size_t) band - 1] : 0.0f, uH = band < (int) c.size() ? c[(size_t) band] : 1.0f, w = uH - uL, v = valueNow();
    if (edge == D::lowEdge) c[(size_t) band - 1] = v; else if (edge == D::highEdge) c[(size_t) band] = v; else { const float lo = v * (1.0f - w); if (band > 0) c[(size_t) band - 1] = lo; if (band < (int) c.size()) c[(size_t) band] = lo + w; } return c;
}
float MoveMenu::resting() const { const auto c = processor.effectiveCrossovers(); const float uL = band > 0 ? uOf (c[(size_t) band - 1]) : 0.0f, uH = band < (int) c.size() ? uOf (c[(size_t) band]) : 1.0f, w = uH - uL; return edge == D::lowEdge ? uL : edge == D::highEdge ? uH : w < 0.999f ? juce::jlimit (0.0f, 1.0f, uL / (1.0f - w)) : 0.5f; }
float MoveMenu::valueNow() const { if (state == State::done && lfo >= 0) { const auto i = processor.getLfoInfo (band, lfo); const float at = processor.getLfoPhaseNow (band, lfo); return triad::mod::evaluate (i.shape, at < 0.0f ? 0.0f : at); } return held; }
void MoveMenu::setBars (int n, int k) { kind = juce::jlimit (0, 2, k); bars = juce::jlimit (1, mostBars(), n); words(); repaint(); }
void MoveMenu::words()
{
    list.clear(); over = -1; const auto big = stitch::light (25.0f), thin = stitch::light (19.0f), small = stitch::body (14.0f, true);
    if (state == State::choosing)
    {
        float x = 126.0f; for (int n : choices) { if (n > mostBars()) continue; const bool on = ! typed && n == bars; const float w = wideOf (juce::String (n), on ? big : thin); list.push_back ({ juce::String (n), { x - 9.0f, 52.0f, w + 18.0f, 36.0f }, [this, n] { typed = false; setBars (n, kind); }, on, true }); x += w + 24.0f; }
        typeArea = { 394.0f, 54.0f, 124.0f, 32.0f }; list.push_back ({ typed ? juce::String (bars) + (bars == 1 ? " bar" : " bars") : juce::String ("Type any number"), typeArea, [this] { typeBars(); }, typed }); x = 560.0f; int k = 0;
        for (const char* n : { "Straight", "Dotted", "Triplet" }) { const float w = wideOf (n, small); list.push_back ({ n, { x - 8.0f, 58.0f, w + 16.0f, 25.0f }, [this, k] { setBars (bars, k); }, k == kind }); x += w + 22.0f; ++k; }
    }
    if (state == State::done) { float x = 740.0f; for (const auto& [n, f] : { std::pair<const char*, std::function<void()>> { "Open the LFO", [this] { const auto open = onOpen; const int b = band, l = lfo; triad::ink::close(); if (open) open (b, l); } }, { "Draw it again", [this] { again(); } } }) { const float w = wideOf (n, small); list.push_back ({ n, { x - w - 8.0f, 6.0f, w + 16.0f, 26.0f }, f }); x -= w + 30.0f; } }
    if (state == State::armed || state == State::drawing) { const float w = wideOf ("Stop", small); list.push_back ({ "Stop", { 740.0f - w - 8.0f, 6.0f, w + 16.0f, 26.0f }, [this] { drop(); } }); }
    if (state == State::armed) { const juce::String t = juce::String ("Click: ") + triad::clicks::names[settings->getClickSound()]; const float w = wideOf (t, small); list.push_back ({ t, { 740.0f - w - 8.0f, 401.0f, w + 16.0f, 24.0f }, [this] { const int next = (settings->getClickSound() + 1) % triad::clicks::count; settings->setClickSound (next); processor.getCountIn().hear (next); words(); repaint(); } }); }
}
// ---- the bar counted in ----
void MoveMenu::setBeat (int b) { if (b == beat) return; beat = b; beatAt = juce::Time::getMillisecondCounterHiRes(); repaint(); }
void MoveMenu::stopCount() { processor.getCountIn().stop(); beat = -1; counted = 0.0; }
void MoveMenu::typeBars()
{
    if (typing != nullptr) return; typing = std::make_unique<juce::TextEditor>(); ::stitch::typeLook (*typing, stitch::menuLit (stitch::accent()), juce::Justification::centredLeft, juce::Colours::black); typing->setFont (stitch::light (20.0f)); typing->setInputRestrictions (2, "0123456789"); typing->setBounds (typeArea.toNearestInt()); typing->setTitle ("How many bars"); addAndMakeVisible (*typing); if (isShowing()) typing->grabKeyboardFocus();
    const auto done = [this] { if (typing == nullptr) return; const int n = typing->getText().getIntValue(); auto old = std::move (typing); juce::MessageManager::callAsync ([o = std::shared_ptr<juce::TextEditor> (std::move (old))] {}); if (n > 0) { typed = true; setBars (n, kind); } repaint(); }; typing->onReturnKey = done; typing->onFocusLost = done; typing->onEscapeKey = [this, done] { if (typing != nullptr) typing->setText ({}, false); done(); }; repaint();
}
void MoveMenu::press()
{
    if (state == State::choosing) { if (typing != nullptr) { const int n = typing->getText().getIntValue(); typing = nullptr; if (n > 0) { typed = true; setBars (n, kind); } } edge = -1; lfo = -1; made = false; drawn.clear(); gone = 0.0; lastPpq = -1.0; state = State::armed; beat = -1; counted = 0.0; blocksAt = 0.0; blocks = processor.getCountIn().getBlocks(); processor.getCountIn().start (settings->getClickSound()); words(); repaint(); } else if (state == State::done) again(); else drop();
}
void MoveMenu::again() { state = State::choosing; press(); }
// Nothing is kept of it: the LFO that was made for it goes, one that was there before is as it was.
void MoveMenu::drop()
{
    stopCount();
    if (lfo >= 0) { if (made) processor.removeLfo (band, lfo); else processor.setLfoShape (band, lfo, before, false); } lfo = -1; edge = -1; made = false; drawn.clear(); state = State::choosing; words(); repaint();
}
void MoveMenu::grab (int what)
{
    if (state != State::armed && state != State::drawing) return; const int count = processor.getBandCount();
    if (edge < 0)
    {
        edge = what == 0 && band > 0 ? D::lowEdge : what == 1 && band < count - 1 ? D::highEdge : band == 0 ? D::highEdge : band == count - 1 ? D::lowEdge : D::moveEdges; const int had = processor.findEdgeLfo (band, edge); held = resting();
        if (had >= 0) before = processor.getLfoInfo (band, had).shape; lfo = processor.linkEdgesToLfo (band, edge); made = had < 0; if (lfo < 0) { edge = -1; return; }
        for (int r : processor.getRoutesFrom (band, lfo)) if (processor.getRouteInfo (band, r).destination.kind == D::bandEdges) { processor.setRouteAmount (band, r, 1.0f); processor.setRouteInvert (band, r, false); processor.setRouteMuted (band, r, false); processor.setRouteLocked (band, r, false); }
        processor.setLfoOn (band, lfo, true); processor.setLfoShape (band, lfo, triad::mod::flat (held), false); drawn.insert (drawn.begin(), { 0.0, held }); if (gone > 0.0) drawn.push_back ({ gone, held });
    }
    from = held; dragging = true;
}
void MoveMenu::moveBy (float octaves)
{
    if (edge < 0 || ! dragging) return; const auto c = processor.effectiveCrossovers(); const float uL = band > 0 ? uOf (c[(size_t) band - 1]) : 0.0f, uH = band < (int) c.size() ? uOf (c[(size_t) band]) : 1.0f, w = uH - uL, du = octaves / std::log2 (1000.0f); const float now = edge == D::moveEdges ? juce::jlimit (0.0f, 1.0f, from + du / juce::jmax (0.001f, 1.0f - w)) : edge == D::lowEdge ? juce::jlimit (0.0f, uH - 0.02f, from + du) : juce::jlimit (uL + 0.02f, 1.0f, from + du);
    if (juce::approximatelyEqual (now, held)) return; held = now; processor.setLfoShape (band, lfo, triad::mod::flat (held), false); repaint();
}
void MoveMenu::begin (double ppq) { stopCount(); state = State::drawing; gone = 0.0; const double beats = lengthBeats(); phase0 = ppq / beats - std::floor (ppq / beats); drawn.clear(); if (edge >= 0) drawn.push_back ({ 0.0, held }); words(); repaint(); }
void MoveMenu::advance (double beats, bool playing, double ppq)
{
    if (state == State::armed)
    {
        // Counted here (no audio runs, or a test): from the song's next bar on, or when a loop begins again (in a pattern of one bar the bar's number never goes up); when the song stands still, at once.
        const double bar = processor.getSongPlace().beatsPerBar; waiting = playing && beat < 0;
        if (playing)
        {
            const bool line = lastPpq >= 0.0 && (ppq < lastPpq - 0.01 || std::floor (ppq / bar) > std::floor (lastPpq / bar)); lastPpq = ppq; if (line && beat >= 0) { begin (std::floor (ppq / bar) * bar); lastPpq = ppq; return; }
            if (line || beat >= 0) setBeat (juce::jmin (triad::CountIn::beatsIn (bar) - 1, (int) std::floor (ppq - std::floor (ppq / bar) * bar + 1.0e-6)));
        }
        else { lastPpq = -1.0; if (beat < 0) counted = 0.0; else counted += beats; setBeat (juce::jmin (triad::CountIn::beatsIn (bar) - 1, (int) std::floor (counted + 1.0e-6))); if (counted >= bar - 1.0e-6) begin (0.0); }
        return;
    }
    if (state != State::drawing) return; double step = beats; if (playing && lastPpq >= 0.0 && ppq >= lastPpq && ppq - lastPpq < 2.0) step = ppq - lastPpq; lastPpq = playing ? ppq : -1.0; gone += step; const double all = lengthBeats(); if (edge >= 0) drawn.push_back ({ juce::jmin (1.0, gone / all), held }); if (gone >= all) finish(); repaint();
}
void MoveMenu::finish()
{
    if (edge < 0 || lfo < 0 || drawn.size() < 2) { drop(); return; }
    processor.setLfoLength (band, lfo, lengthIndex()); processor.setLfoShape (band, lfo, triad::mod::flat (resting()), false); processor.setLfoShape (band, lfo, shapeOf (drawn, phase0), true); state = State::done; dragging = false; words(); repaint();
}
triad::mod::Shape MoveMenu::shapeOf (const std::vector<std::pair<double, float>>& all, double phase)
{
    using namespace triad::mod; std::vector<std::pair<double, float>> in; for (const auto& q : all) if (in.empty() || q.first > in.back().first + 1.0e-6) in.push_back (q); else in.back().second = q.second; if (in.empty()) return flat (0.5f); if (in.front().first > 0.0) in.insert (in.begin(), { 0.0, in.front().second }); if (in.back().first < 1.0) in.push_back ({ 1.0, in.back().second });
    const auto at = [&in] (double x) { size_t i = 1; while (i + 1 < in.size() && in[i].first < x) ++i; const auto &a = in[i - 1], &b = in[i]; const double w = b.first - a.first; return w > 0 ? a.second + (b.second - a.second) * (float) juce::jlimit (0.0, 1.0, (x - a.first) / w) : b.second; };
    // Only the points that matter (within one and a half percent of what was drawn), so it can be worked on by hand.
    std::vector<bool> keep (in.size(), false); keep.front() = keep.back() = true; std::vector<std::pair<size_t, size_t>> todo { { 0, in.size() - 1 } }; while (! todo.empty()) { const auto [a, b] = todo.back(); todo.pop_back(); float worst = 0.015f; size_t where = 0; for (size_t i = a + 1; i < b; ++i) { const double w = in[b].first - in[a].first; const float line = in[a].second + (in[b].second - in[a].second) * (float) ((in[i].first - in[a].first) / w); if (const float d = std::abs (in[i].second - line); d > worst) { worst = d; where = i; } } if (where > 0) { keep[where] = true; todo.push_back ({ a, where }); todo.push_back ({ where, b }); } }
    phase -= std::floor (phase); if (phase < 1.0e-4 || phase > 1.0 - 1.0e-4) { Shape s; for (size_t i = 0; i < in.size(); ++i) if (keep[i]) s.push_back ({ (float) in[i].first, in[i].second, 0.0f }); return s; }
    // Turned: what was drawn first plays where the cycle was then.
    Shape s; const double seam = 1.0 - phase; s.push_back ({ 0.0f, at (seam), 0.0f }); for (size_t i = 0; i < in.size(); ++i) if (keep[i] && in[i].first > seam + 1.0e-4) s.push_back ({ (float) (in[i].first - seam), in[i].second, 0.0f }); if (s.back().x < (float) phase - 1.0e-4f) s.push_back ({ (float) phase, in.back().second, 0.0f }); else s.back().x = (float) phase; for (size_t i = 0; i < in.size(); ++i) if (keep[i] && in[i].first < seam - 1.0e-4) s.push_back ({ (float) (in[i].first + phase), in[i].second, 0.0f }); s.push_back ({ 1.0f, at (seam), 0.0f }); return s;
}
juce::Point<float> MoveMenu::edgeAt (int which) const { const auto c = cuts(); const int i = which == 0 ? band - 1 : band; return { plot.getX() + plot.getWidth() * (juce::isPositiveAndBelow (i, (int) c.size()) ? c[(size_t) i] : which == 0 ? 0.0f : 1.0f), plot.getBottom() }; }
void MoveMenu::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.25, (now - last) * 0.001); last = now; if (! isShowing()) return; if (ownClock && (state == State::armed || state == State::drawing))
    {
        const auto song = processor.getSongPlace(); auto& count = processor.getCountIn(); if (const auto b = count.getBlocks(); b != blocks) { blocks = b; blocksAt = now; }
        if (state == State::armed && now - blocksAt < 250.0)   // the audio counts, on the sample; here it is only shown
        {
            if (count.getState() == triad::CountIn::gone) { const double from_ = song.playing ? count.getGoneAt() : 0.0; begin (from_); lastPpq = song.playing ? from_ : -1.0; advance (0.0, song.playing, song.ppq); }
            else { waiting = count.getState() == triad::CountIn::waiting; setBeat (count.getBeat()); }
        }
        else advance (dt * song.bpm / 60.0, song.playing, song.ppq);
    } if (state != State::choosing || now - born < 600.0) repaint();
}
void MoveMenu::paint (juce::Graphics& g)
{
    const auto lamp = stitch::menuLit (stitch::accent()); const double now = juce::Time::getMillisecondCounterHiRes() * 0.001; const auto title = stitch::light (23.0f), small = stitch::body (14.0f, true); const int count = processor.getBandCount(); const bool live = state == State::armed || state == State::drawing;
    {   // the red dot and what to do
        const float beat = live ? 0.5f + 0.5f * std::cos ((float) now * 9.0f) : 0.0f; if (state == State::done) { juce::Path w; for (int i = 0; i <= 24; ++i) { const float u = (float) i / 24.0f; const P z (5.0f + 18.0f * u, 18.0f - 4.5f * std::sin (u * 12.566f)); if (i) w.lineTo (z); else w.startNewSubPath (z); } g.setColour (ink()); g.strokePath (w, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        else if (state == State::armed) { g.setColour (red); g.drawEllipse (R (15.0f, 15.0f).withCentre ({ 14.0f, 18.0f }), 2.0f); say (g, "It starts after one bar", 48.0f + wideOf ("Ready", title), 20.0f, small, paper (0.5f)); }
        else { g.setColour (live ? red.withAlpha (0.65f + 0.35f * beat) : red); g.fillEllipse (R (16.0f + 2.0f * beat, 16.0f + 2.0f * beat).withCentre ({ 14.0f, 18.0f })); }
        const auto words_ = state == State::choosing ? juce::String ("Draw the band's movement") : state == State::armed ? juce::String ("Ready") : state == State::drawing ? juce::String ("Drag the band while it plays") : "Now it is " + processor.getLfoInfo (band, lfo).name + " of Band " + juce::String (band + 1); say (g, words_, 36.0f, 18.0f, title, paper (0.96f));
    }
    if (state == State::choosing)
    {
        say (g, "How many bars", 4.0f, 70.0f, small, paper (0.5f)); g.setColour (paper (0.14f)); g.fillRect (R (358.0f, 57.0f, 1.0f, 26.0f)); triad::ink::drawSign (g, "pencil", { 378.0f, 70.0f }, paper (typing != nullptr || typed ? 0.95f : 0.6f), lamp, 0.85f); g.setColour (paper (typing != nullptr ? 0.35f : 0.12f)); g.fillRect (R (typeArea.getX(), 87.0f, typeArea.getWidth(), 1.2f));
    }
    else if (state == State::armed)
    {   // the beats that are counted, the one now large and lit
        const auto song = processor.getSongPlace(); const int n = triad::CountIn::beatsIn (song.beatsPerBar); const float pitch = juce::jmin (120.0f, 660.0f / (float) n); const float glow = beat < 0 ? 0.0f : std::exp (-(float) ((juce::Time::getMillisecondCounterHiRes() - beatAt) * 0.001 * song.bpm / 60.0) * 3.0f);
        for (int i = 0; i < n; ++i) { const float x = 370.0f + pitch * ((float) i - 0.5f * (float) (n - 1)); const bool is = i == beat; if (is) { g.setGradientFill (juce::ColourGradient (lamp.withAlpha (0.42f * glow), x, 76.0f, lamp.withAlpha (0.0f), x, 120.0f, true)); g.fillEllipse (R (88.0f, 88.0f).withCentre ({ x, 76.0f })); } say (g, juce::String (i + 1), x, 76.0f, stitch::light (is ? 27.0f + 20.0f * glow : 27.0f), is ? lamp : paper (i < beat ? 0.8f : 0.28f), juce::Justification::centred); }
    }
    else
    {   // the bars, filling
        const float w = (740.0f + 7.0f) / (float) bars, gap = bars > 16 ? 4.0f : 7.0f; const double at = state == State::done ? bars : state == State::drawing ? juce::jlimit (0.0, 1.0, gone / lengthBeats()) * bars : 0.0; const int every = w > 20.0f ? 1 : 4;
        for (int i = 0; i < bars; ++i) { const float x = w * (float) i; g.setColour (paper (0.14f)); g.fillRoundedRectangle (x, 66.0f, w - gap, 6.0f, 3.0f); const float f = juce::jlimit (0.0f, 1.0f, (float) (at - i)); if (f > 0.0f) { g.setColour (state == State::done ? ink() : red); g.fillRoundedRectangle (x, 66.0f, (w - gap) * f, 6.0f, 3.0f); } if ((i + 1) % every == 0 || i == 0) say (g, juce::String (i + 1), x + (w - gap) * 0.5f, 89.0f, stitch::body (12.0f, true), paper (state == State::drawing && i == (int) at ? 0.95f : 0.4f), juce::Justification::centred); }
    }
    for (size_t n = 0; n < list.size(); ++n)
    {
        const auto& w = list[n]; const bool hot = (int) n == over; if (typing != nullptr && w.area == typeArea) continue; const bool field = w.area == typeArea; const auto c = w.lit ? lamp : paper (field ? (hot ? 0.75f : 0.42f) : hot ? 1.0f : 0.62f); const auto f = w.large ? stitch::light (w.lit ? 25.0f : 19.0f) : field && w.lit ? stitch::light (20.0f) : field ? stitch::body (15.0f, true) : small;
        say (g, w.text, field ? w.area.getX() : w.area.getCentreX(), w.area.getCentreY(), f, c, field ? juce::Justification::centredLeft : juce::Justification::centred); if (w.lit && ! field) triad::ink::drawFrame (g, w.large ? w.area.reduced (0.0f, 2.0f) : w.area, lamp, w.large ? 6.5f : 5.5f, 1.8f);
    }
    {   // the bands, this one lit; its edges to take hold of
        const auto c = cuts(); const double sr = processor.getSampleRateForDisplay(); std::vector<int> slopes; for (int j = 0; j + 1 < count; ++j) slopes.push_back (processor.getCrossoverSlope (j)); g.setColour (paper (0.045f)); for (int i = 0; i <= 8; ++i) g.fillRect (R (plot.getX() + plot.getWidth() * (float) i / 8.0f, plot.getY(), 1.0f, plot.getHeight())); const auto xOf = [&] (float u) { return plot.getX() + plot.getWidth() * u; };
        for (int pass = 0; pass < 2; ++pass) for (int b = 0; b < count; ++b)
        {
            if ((b == band) != (pass == 1)) continue; const bool mine = b == band; juce::Path o; for (int i = 0; i <= 240; ++i) { const float u = (float) i / 240.0f, hz = hzOf (u); float m = 1.0f; if (b > 0) m *= triad::CrossoverFilter::highMagnitude (slopes[(size_t) b - 1], hz, hzOf (c[(size_t) b - 1]), sr); if (b < count - 1) m *= triad::CrossoverFilter::lowMagnitude (slopes[(size_t) b], hz, hzOf (c[(size_t) b]), sr); const P z (xOf (u), plot.getBottom() - (plot.getHeight() - 26.0f) * juce::jlimit (0.0f, 1.0f, 1.0f + juce::jmax (-36.0f, juce::Decibels::gainToDecibels (m, -100.0f)) / 36.0f)); if (i) o.lineTo (z); else o.startNewSubPath (z); }
            juce::Path f (o); f.lineTo (plot.getBottomRight()); f.lineTo (plot.getBottomLeft()); f.closeSubPath(); const auto ink_ = bandColour (b); g.setColour (ink_.withAlpha (mine ? 0.22f : 0.08f)); g.fillPath (f); g.setColour (ink_.withAlpha (mine ? 1.0f : 0.45f)); g.strokePath (o, juce::PathStrokeType (mine ? 2.4f : 1.4f)); const float a = b > 0 ? c[(size_t) b - 1] : 0.0f, e = b < count - 1 ? c[(size_t) b] : 1.0f; if ((e - a) * plot.getWidth() > 52.0f) say (g, "Band " + juce::String (b + 1), xOf ((a + e) * 0.5f), plot.getY() + 12.0f, small, ink_.brighter (0.1f), juce::Justification::centred);
        }
        for (int j = 0; j < (int) c.size(); ++j) { const bool mine = j == band - 1 || j == band; const float x = xOf (c[(size_t) j]); g.setColour (paper (mine ? 0.75f : 0.22f)); g.fillRect (R (x - 0.7f, plot.getY() + 28.0f, 1.4f, plot.getHeight() - 28.0f)); if (! mine) continue; g.setColour (juce::Colours::black); g.fillEllipse (R (15.0f, 15.0f).withCentre ({ x, plot.getBottom() })); g.setColour (paper (1.0f)); g.drawEllipse (R (14.0f, 14.0f).withCentre ({ x, plot.getBottom() }), 2.6f); say (g, formatHz (hzOf (c[(size_t) j])), x, plot.getBottom() + 20.0f, stitch::body (12.0f, true), paper (0.6f), juce::Justification::centred); }
    }
    if (state == State::armed) { const double bpm = processor.getSongPlace().bpm; say (g, (std::abs (bpm - std::round (bpm)) < 0.05 ? juce::String (juce::roundToInt (bpm)) : juce::String (bpm, 1)) + " BPM, from your song", 4.0f, 413.0f, stitch::body (13.0f, true), paper (0.5f)); return; }
    // Under it what is drawn.
    g.setColour (paper (0.05f)); g.fillRoundedRectangle (lane, 10.0f); if (state == State::choosing) { const juce::String n (bars); say (g, kind == 0 ? juce::String ("Press the red dot, then drag") : n + (kind == 1 ? " dotted" : " triplet") + (bars == 1 ? " bar, as long as " : " bars, as long as ") + juce::String (bars * (kind == 1 ? 1.5 : 2.0 / 3.0), 1).replace (".0", "") + " straight ones", lane.getCentreX(), lane.getCentreY(), small, paper (0.45f), juce::Justification::centred); return; }
    float lo = 1.0f, hi = 0.0f; for (const auto& q : drawn) { lo = juce::jmin (lo, q.second); hi = juce::jmax (hi, q.second); } if (hi - lo < 0.12f) { const float m = 0.5f * (hi + lo); lo = m - 0.06f; hi = m + 0.06f; } const auto on = [&] (double x, float v) { return P (lane.getX() + 14.0f + (lane.getWidth() - 28.0f) * (float) x, lane.getBottom() - 11.0f - (lane.getHeight() - 22.0f) * (v - lo) / (hi - lo)); };
    if (drawn.empty()) { say (g, "Drag Band " + juce::String (band + 1) + " or one of its dots", lane.getCentreX(), lane.getCentreY(), small, paper (0.45f), juce::Justification::centred); return; } juce::Path m; bool first = true; for (const auto& q : drawn) { const P z = on (q.first, q.second); if (first) m.startNewSubPath (z); else m.lineTo (z); first = false; } g.setColour (state == State::done ? ink() : red); g.strokePath (m, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (paper (1.0f)); P end = on (drawn.back().first, drawn.back().second); if (state == State::done) { double at = juce::jmax (0.0f, processor.getLfoPhaseNow (band, lfo)) - phase0; at -= std::floor (at); size_t i = 1; while (i + 1 < drawn.size() && drawn[i].first < at) ++i; end = on (at, drawn[i].second); } g.fillEllipse (R (9.0f, 9.0f).withCentre (end));
}
void MoveMenu::mouseMove (const juce::MouseEvent& e)
{
    int now = -1; for (size_t n = 0; n < list.size(); ++n) if (list[n].area.contains (e.position)) now = (int) n; if (now != over) { over = now; repaint(); } const bool dot = R (0.0f, 0.0f, 330.0f, 36.0f).contains (e.position) && state != State::done, picture = plot.expanded (0.0f, 14.0f).contains (e.position) && (state == State::armed || state == State::drawing);
    setMouseCursor (now >= 0 || dot ? juce::MouseCursor::PointingHandCursor : picture ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); ::stitch::setHint (*this, dot ? (state == State::choosing ? "Begin" : "Stop") : picture ? "Drag it" : "");
}
void MoveMenu::mouseExit (const juce::MouseEvent&) { over = -1; repaint(); }
void MoveMenu::mouseDown (const juce::MouseEvent& e)
{
    if (typing != nullptr && ! typeArea.contains (e.position)) typing->giveAwayKeyboardFocus(); if (! plot.expanded (0.0f, 14.0f).contains (e.position) || (state != State::armed && state != State::drawing)) return; int what = 2; float best = 16.0f; for (int k : { 0, 1 }) if ((k == 0 ? band > 0 : band < processor.getBandCount() - 1)) if (const float d = std::abs (e.position.x - edgeAt (k).x); d < best) { best = d; what = k; } dragX = e.position.x; grab (what);
}
void MoveMenu::mouseDrag (const juce::MouseEvent& e) { if (dragging) moveBy ((e.position.x - dragX) / plot.getWidth() * std::log2 (1000.0f)); }
void MoveMenu::mouseUp (const juce::MouseEvent& e)
{
    if (dragging) { dragging = false; return; } if (! ::triad::wasClick (e)) return; for (const auto& w : list) if (w.area.contains (e.position)) { const auto f = w.click; if (f) f(); return; } if (R (0.0f, 0.0f, 330.0f, 36.0f).contains (e.position) && state != State::done) press();
}
