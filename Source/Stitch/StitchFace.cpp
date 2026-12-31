// Compiled with SoundStitch/Source on the include path: Sound Stitch's knobs, pictures and icons, unchanged.
#include <map>
#include "FxEditor.h"
#include "FxViews.h"
#include "FxArt.h"
#include "Effects.h"
#include "Impulse.h"
#include "Tones.h"
#include "StitchFace.h"
#include "FxLive.h"
#include "FxKit.h"
#include "Modes.h"
#include "PresetBox.h"
#include <set>
#include "Filters.h"
#include "MultiLanesArt.h"
#include "MultiEffect.h"
#include "StitchBridge.h"
#include <deque>

// Modes.cpp's panel of spaces can show folders with it (a folder of one's own; Triad has none there). It stands in PresetBox.cpp, which Triad does not take.
void ss::ui::drawFolder (juce::Graphics& g, juce::Point<float> c, juce::Colour ink, juce::Colour)
{
    juce::Path f; f.startNewSubPath (c.x - 8.0f, c.y + 6.0f); f.lineTo (c.x - 8.0f, c.y - 6.0f); f.lineTo (c.x - 2.5f, c.y - 6.0f); f.lineTo (c.x - 0.5f, c.y - 3.5f); f.lineTo (c.x + 8.0f, c.y - 3.5f); f.lineTo (c.x + 8.0f, c.y + 6.0f); f.closeSubPath(); g.setColour (ink); g.strokePath (f, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

namespace triad::live
{
namespace
{
using ss::Param; using ss::Unit;
// The Multiband's page (722 to 726): High, Mid and Low over each other, each with the pictures of its own type. HOLD, the white line, is dragged in every lane; LIFT, the dotted one, where
// there is one (Gentle, OTT). A double-click puts a line back. Under each lane there is room for the switch of its type.
class LanesView final : public juce::Component, private juce::Timer
{
public:
    static constexpr int high = 100, under = 33;
    explicit LanesView (LaneMultiband& f) : fx (f) { for (int k = 0; k < 3; ++k) { live[k].past.assign (132, 0.0f); live[k].T = 5.0 + 0.7 * k; shown[k] = before[k] = fx.lane (k); } last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); }
    ~LanesView() override { stopTimer(); }
    juce::Colour colour; std::function<void()> onEdit; std::function<int (float*, int)> levels;
    juce::Rectangle<int> lane (int k) const { return { 0, k * (high + under), getWidth(), high }; }
    void paint (juce::Graphics& g) override
    {
        const double from = juce::Time::getMillisecondCounterHiRes(); static const char* const names[] { "High", "Mid", "Low" }; static const char* const where[] { "over 2.5 kHz", "120 Hz to 2.5 kHz", "under 120 Hz" };
        for (int k = 0; k < 3; ++k)
        {
            const auto r = lane (k).toFloat(); if (! g.getClipBounds().toFloat().intersects (r.withBottom (r.getBottom() + (float) under))) continue; g.setColour (juce::Colour (0xff0a0a0d)); g.fillRoundedRectangle (r, 14.0f);
            if (fade[k] < 1.0f) { g.beginTransparencyLayer (1.0f - fade[k]); multilanes::drawLane (g, r, colour, live[k], look (k, before[k])); g.endTransparencyLayer(); g.beginTransparencyLayer (fade[k]); multilanes::drawLane (g, r, colour, live[k], look (k, shown[k])); g.endTransparencyLayer(); } else multilanes::drawLane (g, r, colour, live[k], look (k, shown[k]));
            if (const int w = held >= 0 ? held : hot; w >= 0 && w / 2 == k)
            {
                const bool lift = w % 2 != 0; const double db = lift ? liftOf (k) : fx.p (LaneMultiband::hold0 + k); const float y = lineAt (k, db); g.setColour (juce::Colours::white.withAlpha (lift ? 0.0f : 0.95f)); for (float s : { -1.0f, 1.0f }) g.fillRect (r.getX() + 8.0f, r.getCentreY() + s * y - 1.0f, r.getWidth() - 16.0f, 2.0f);
                g.setColour (juce::Colours::white); for (float s : { -1.0f, 1.0f }) g.fillEllipse (juce::Rectangle<float> (11.0f, 11.0f).withCentre ({ r.getRight() - 18.0f, r.getCentreY() + s * y })); const juce::String t = (lift ? "Quieter than " : "Louder than ") + juce::String (db, 1) + " dB is " + (lift ? "lifted" : "held down"); const auto f = stitch::body (12.0f, true); const float tw = juce::GlyphArrangement::getStringWidth (f, t) + 20.0f; const auto tag = juce::Rectangle<float> (tw, 22.0f).withCentre (r.getCentre()); g.setColour (juce::Colours::black.withAlpha (0.88f)); g.fillRoundedRectangle (tag, 8.0f); g.setColour (juce::Colours::white); g.setFont (f); g.drawText (t, tag, juce::Justification::centred, false);
            }
            const auto foot = juce::Rectangle<float> (r.getX() + 4.0f, r.getBottom() + 2.0f, r.getWidth() - 8.0f, 24.0f); g.setColour (stitch::paper().withAlpha (0.95f)); g.setFont (stitch::body (13.0f, true)); g.drawText (names[k], foot, juce::Justification::centredLeft, false); g.setColour (stitch::paper().withAlpha (0.40f)); g.setFont (stitch::body (11.0f, true)); g.drawText (where[k], foot, juce::Justification::centredRight, false);
        }
        const double took = juce::Time::getMillisecondCounterHiRes() - from; paintMs = paintMs <= 0.0 ? took : paintMs * 0.9 + took * 0.1;
    }
    void mouseMove (const juce::MouseEvent& e) override { const int h = find (e.position); if (h != hot) { hot = h; repaint(); } setMouseCursor (h >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor); }
    void mouseExit (const juce::MouseEvent&) override { hot = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { held = find (e.position); repaint(); }
    void mouseUp (const juce::MouseEvent&) override { held = -1; repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (held < 0) return; const int k = held / 2; const auto r = lane (k).toFloat(); const double db = 54.0 * juce::jlimit (0.0, 1.0, (double) std::abs (e.position.y - r.getCentreY()) / (r.getHeight() * 0.5 * 0.93)) - 54.0; auto& hi = fx.params[(size_t) (LaneMultiband::hold0 + k)]; auto& lo = fx.params[(size_t) (LaneMultiband::lift0 + k)];
        if (held % 2) lo.value = juce::jlimit (lo.min, juce::jmin (lo.max, hi.value - 1.0f), (float) db); else { hi.value = juce::jlimit (hi.min, hi.max, (float) db); lo.value = juce::jmax (lo.min, juce::jmin (lo.value, hi.value - 1.0f)); } if (onEdit) onEdit(); repaint();
    }
    void mouseDoubleClick (const juce::MouseEvent& e) override { const int h = find (e.position); if (h < 0) return; auto& q = fx.params[(size_t) ((h % 2 ? LaneMultiband::lift0 : LaneMultiband::hold0) + h / 2)]; const int k = h / 2, m = fx.lane (k); q.value = h % 2 ? ss::multiband::liftFor (m) : ss::multiband::holdFor (k, m); if (onEdit) onEdit(); repaint(); }   // (OTT's stand lower)
    // How far from the middle of its lane a level is.
    float lineAt (int k, double db) const { return (float) lane (k).getHeight() * 0.5f * 0.93f * (float) multilanes::heightOf (db); }
    void advance (double dt)
    {
        float in[3 * 32]; const int n = levels ? levels (in, 32) : 0; for (int i = 0; i < n; ++i) waiting.push_back ({ in[3 * i], in[3 * i + 1], in[3 * i + 2] }); while (waiting.size() > 24) waiting.pop_front();
        const double quicker = waiting.size() > 8 ? 1.6 : waiting.size() > 4 ? 1.15 : 1.0; still = n > 0 && loudest (in, n) > 0.003f ? 0.0 : still + dt; const bool resting = still > 1.2;
        for (int k = 0; k < 3; ++k)
        {
            auto& l = live[k]; l.T += dt; for (auto& a : l.age) a += dt; l.pastAt += dt * 60.0 * quicker; l.light += ((resting ? 0.80 : 1.12) - l.light) * (1.0 - std::exp (-dt * 4.0));
            if (const int m = fx.lane (k); m != shown[k]) { before[k] = shown[k]; shown[k] = m; fade[k] = 0.0f; } fade[k] = juce::jmin (1.0f, fade[k] + (float) dt / 0.22f);
        }
        while (live[0].pastAt >= 1.0)
        {
            std::array<float, 3> now { 0, 0, 0 }; if (! waiting.empty()) { now = waiting.front(); waiting.pop_front(); } else if (resting) { rest += 1.0 / 60.0; for (int k = 0; k < 3; ++k) { const double every = k == 0 ? 0.6 : 1.2, since = std::fmod (rest + 0.1 * k, every), fall = k == 0 ? 0.05 : k == 1 ? 0.14 : 0.26; now[(size_t) k] = (float) ((k == 0 ? 0.14 : k == 1 ? 0.20 : 0.28) * std::exp (-since / fall) * (1.0 - std::exp (-since / 0.004))); } }   // (nothing plays: a soft beat, as the other pictures have one)
            for (int k = 0; k < 3; ++k)
            {
                auto& l = live[k]; l.pastAt = juce::jmax (0.0, l.pastAt - 1.0); const float h = (float) multilanes::heightOf (juce::Decibels::gainToDecibels (now[(size_t) k], -100.0f)), was = l.past.back(); l.past.erase (l.past.begin()); l.past.push_back (h); l.level = h;
                if (h > 0.18f && h > was + 0.10f && l.age[0] > 0.09) { for (int i = 3; i > 0; --i) l.age[i] = l.age[i - 1]; l.age[0] = 0.0; ++l.hits; }
            }
        }
    }
private:
    static float loudest (const float* v, int n) { float m = 0; for (int i = 0; i < 3 * n; ++i) m = juce::jmax (m, v[i]); return m; }
    double liftOf (int k) const { return juce::jmin ((double) fx.p (LaneMultiband::lift0 + k), (double) fx.p (LaneMultiband::hold0 + k)); }
    multilanes::Look look (int k, int m) const { multilanes::Look q; q.mode = m; q.knobs = fx.knobs(); q.hold = fx.p (LaneMultiband::hold0 + k); q.lift = liftOf (k); q.gain = fx.p (LaneMultiband::gain0 + k); return q; }
    int find (juce::Point<float> p) const { int best = -1; float d = 9.0f; for (int k = 0; k < 3; ++k) if (lane (k).toFloat().expanded (0.0f, 3.0f).contains (p)) for (int i = 0; i < (multilanes::lifts (fx.lane (k)) ? 2 : 1); ++i) if (const float e = std::abs (std::abs (p.y - lane (k).toFloat().getCentreY()) - lineAt (k, i ? liftOf (k) : fx.p (LaneMultiband::hold0 + k))); e < d) { d = e; best = 2 * k + i; } return best; }
    void timerCallback() override { const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.25, (now - last) * 0.001); last = now; if (! isShowing()) return; advance (dt); const int hz = paintMs < 6.0 ? 60 : paintMs < 16.0 ? 30 : 20; if (std::abs (getTimerInterval() - 1000 / hz) > 2) startTimerHz (hz); repaint(); }
    LaneMultiband& fx; ss::ui::fxart::Live live[3]; int shown[3] {}, before[3] {}, hot = -1, held = -1; float fade[3] { 1, 1, 1 }; std::deque<std::array<float, 3>> waiting; double last = 0, still = 9, rest = 0, paintMs = 0;
};
class StitchFace final : public Face
{
public:
    explicit StitchFace (const juce::String& type) : fx (type == "Multiband" ? std::unique_ptr<ss::Effect> (std::make_unique<LaneMultiband>()) : ss::createEffect (type))
    {
        multi = dynamic_cast<LaneMultiband*> (fx.get());
        eq = dynamic_cast<ss::EqEffect*> (fx.get()); delay = dynamic_cast<ss::DelayEffect*> (fx.get()); shaper = dynamic_cast<ss::WaveshaperEffect*> (fx.get()); conv = dynamic_cast<ss::ConvolveEffect*> (fx.get());
        if (eq != nullptr)
            for (int i = 0; i < 8; ++i)
            {
                const auto& b = eq->bands[(size_t) i]; const auto n = "Band " + juce::String (i + 1) + " ";
                add (n + "freq", 20, 20000, b.freq, Unit::hz, true); add (n + "gain", -24, 24, b.gain, Unit::db, false); add (n + "Q", 0.1f, 18, b.q, Unit::q, true);
            }
        else ranges = fx->params;
        firstMode = fx->mode;
    }
    int numKnobs() const override { return (int) ranges.size(); }
    juce::String knobName (int i) const override { return eq != nullptr ? at (i).name : nice (fx->knobName (i)); }
    juce::String fixedName (int i) const override { return eq != nullptr ? at (i).name : nice (at (i).name); }
    juce::String knobText (int i, float n) const override { auto q = at (i); q.setNormalised (n); if (i == 0 && fx->type == "Chorus" && fx->mode >= 2 && fx->mode <= 4) { const float hz = q.value * times(); return juce::String (hz, hz < 9.995f ? 2 : 1) + " Hz"; } return eq != nullptr ? q.text() : fx->knobText (i, q); }
    bool knobUsed (int i) const override { return eq != nullptr || (fx->knobUsed (i) && ! (shaper != nullptr && i == ss::WaveshaperEffect::clip)); }
    bool knobHidden (int i) const override { return eq != nullptr || at (i).hidden || (delay != nullptr && i >= ss::DelayEffect::place && i != ss::DelayEffect::pitch) || (shaper != nullptr && i == ss::WaveshaperEffect::colour); }
    bool knobToggle (int i) const override { return at (i).toggle; }
    bool knobTimed (int i) const override { return at (i).timed; }
    float notePlace (int i, int note) const override { auto q = at (i); q.note = note; return q.normalised(); }
    int noteAt (int i, float place, int like) const override { auto q = at (i); q.note = like; q.setNormalised (juce::jlimit (0.0f, 1.0f, place)); return q.note; }
    bool typed (int i, const juce::String& text, int& note, float& place) const override { auto q = at (i); const float k = i == 0 ? times() : 1.0f; q.min *= k; q.max *= k; q.note = 0; if (! q.read (text)) return false; note = q.note; q.note = 0; place = q.normalised(); return true; }   // (the Chorus's 60s: the speed one hears is typed)
    int steps (int i) const override { return at (i).steps; }
    float defaultNormalised (int i) const override { auto q = at (i); q.value = q.def; return q.normalised(); }
    float plain (int i, float n, int note, double bpm) const override
    {
        auto q = at (i); q.setNormalised (n);
        if (note > 0 && q.timed) { q.note = note; q.followTempo (bpm); }
        return juce::jlimit (q.min, q.max, q.value);
    }
    float normalise (int i, float v) const override { auto q = at (i); q.value = juce::jlimit (q.min, q.max, v); return q.normalised(); }
    std::vector<int> knobOrder() const override
    {
        if (! fx->knobOrder.empty() && eq == nullptr) return fx->knobOrder;
        std::vector<int> o; for (int i = 0; i < numKnobs(); ++i) o.push_back (i); return o;
    }
    int mainKnob() const override { return eq != nullptr ? -1 : fx->mainKnob; }
    juce::StringArray modes() const override { return fx->modes; }
    std::vector<std::pair<juce::String, std::vector<int>>> modeGroups() const override
    {
        std::vector<std::pair<juce::String, std::vector<int>>> out;
        for (const auto& g : fx->modeGroups()) { std::vector<int> v; for (int i = 0; i < g.second.second; ++i) v.push_back (g.second.first + i); out.push_back ({ g.first, v }); }
        if (out.empty()) { auto v = fx->modeOrder; if (v.empty()) for (int i = 0; i < fx->modes.size(); ++i) v.push_back (i); out.push_back ({ {}, v }); }
        return out;
    }
    int mode() const override { return fx->mode; }
    int defaultMode() const override { return firstMode; }
    void chooseMode (int m) override
    {
        // The Chorus (0.31.0, his list of 31 December: "changing the type must not move any knob"): only the type changes. What the three 60s have of their own is their speed, see times().
        const bool other = m != fx->mode; const auto stays = fx->params; asIn29 = false; fx->typeChosen (m); if (fx->type == "Chorus") { for (size_t i = 0; i < stays.size(); ++i) { fx->params[i].value = stays[i].value; fx->params[i].note = stays[i].note; } if (other) asIn30 = false; } refreshPicture();
    }
    // 60 I, 60 II and 60 I+II go at their own speed, 0.513, 0.863 and 9.75 times a second, where RATE stands at 0.8 (as it does to start with), and from there with it. What was made up to 0.30.0 has the speed itself on the knob ("asIn30") until another type is chosen.
    float times() const override { static constexpr float own[] { 0.513f / 0.8f, 0.863f / 0.8f, 9.75f / 0.8f }; return fx->type == "Chorus" && ! asIn30 && fx->mode >= 2 && fx->mode <= 4 ? own[fx->mode - 2] : 1.0f; }
    int defaultNote (int i) const override { static const int quarter = Face::noteNames().indexOf ("1/4") + 1; return delay != nullptr && i == ss::DelayEffect::time ? quarter : 0; }
    void set (int i, float n) override
    {
        auto q = at (i); q.setNormalised (n);
        if (eq != nullptr) { auto& b = eq->bands[(size_t) (i / 3)]; (i % 3 == 0 ? b.freq : i % 3 == 1 ? b.gain : b.q) = q.value; }
        else fx->params[(size_t) i].value = q.value;
    }
    float get (int i) const override
    {
        if (eq == nullptr) return fx->params[(size_t) i].normalised();
        const auto& b = eq->bands[(size_t) (i / 3)]; return normalise (i, i % 3 == 0 ? b.freq : i % 3 == 1 ? b.gain : b.q);
    }
    // The Chorus's three 60s and the Waveshaper sounded a little different up to 0.29.0. What was made there keeps that ("asIn29") until a type or a shape is chosen.
    juce::ValueTree save() const override { auto t = fx->toTree(); if (marked()) { if (asIn29) t.setProperty ("asIn29", true, nullptr); else t.setProperty ("triad", asIn30 ? 30 : 31, nullptr); } return t; }
    // (0.32.0: Sound Stitch V20 has a mark of its own, "made" 20, and works out the speed of what has none. Here the older songs keep it on the knob, so it is told that nothing is to be done.)
    void load (const juce::ValueTree& tree) override
    {
        auto t = tree.createCopy(); const bool theirs = (int) t.getProperty ("made", 0) >= 20 && ! t.hasProperty ("triad") && ! t.hasProperty ("asIn29"); if (fx->type == "Chorus") t.setProperty ("made", 20, nullptr); fx->fromTree (t); const int made = theirs ? 31 : (int) t.getProperty ("triad", 0);
        asIn29 = marked() && made < 30; asIn30 = fx->type == "Chorus" && made < 31 && fx->mode >= 2 && fx->mode <= 4; refreshPicture();
    }
    bool marked() const { return shaper != nullptr || fx->type == "Chorus"; }

    void comesOut (const juce::AudioBuffer<float>& b, int n, double sr) noexcept override { tones.process (b, n, sr); }
    float tone (int i) const noexcept override { return tones.get (i); }
    juce::Component* picture (juce::Colour c) override
    {
        colour = c;
        auto wire = [this] (ss::ui::LiveView& v) { v.colour = colour; v.onChange = [this] { if (onEdit) onEdit(); }; v.playing = [this] { return heardAt; }; v.loudness = [this] { return loudness ? loudness() : 0.0f; }; };
        if (eq != nullptr) { if (eqView == nullptr) { eqView = std::make_unique<ss::ui::EqView>(); wire (*eqView); eqView->onSelect = [this] { if (onEdit) onEdit(); }; } refreshPicture(); return eqView.get(); }
        if (shaper != nullptr) { if (shaperView == nullptr) { shaperView = std::make_unique<ss::ui::ShaperView>(); wire (*shaperView); } refreshPicture(); return shaperView.get(); }
        if (fx->type == "Utility") return nullptr;
        if (multi != nullptr) { if (lanesView == nullptr) { lanesView = std::make_unique<LanesView> (*multi); lanesView->colour = colour.brighter (0.12f); lanesView->onEdit = [this] { if (onEdit) onEdit(); }; lanesView->levels = [this] (float* to, int most) { return laneLevels ? laneLevels (to, most) : 0; }; } return lanesView.get(); }
        if (anim == nullptr) { anim = std::make_unique<ss::ui::FxAnim>(); anim->notesPlayed = [this] { return notesHeard ? notesHeard() : 0; }; anim->loudness = [this] { return loudness ? loudness() : 0.0f; }; anim->tone = [this] (int i) { return tone (i); }; }
        refreshPicture();
        return anim.get();
    }
    void stepPicture (double dt) override { if (anim != nullptr) { anim->steppedForTests = true; anim->advance (dt); anim->repaint(); } }
    void refreshPicture() override
    {
        if (eqView != nullptr) { eqView->show (eq, sound, rate); eqView->repaint(); }
        if (shaperView != nullptr) { shaperView->show (shaper, sound, rate); shaperView->repaint(); }
        if (colourView != nullptr) { colourView->show (shaper, sound, rate); colourView->repaint(); }
        if (anim != nullptr)
        {
            // (Sound Stitch's picture takes RATE as the knob has it since V20; an older song has the speed itself there)
            if (const float k = asIn30 && fx->type == "Chorus" && fx->mode >= 2 && fx->mode <= 4 ? 0.8f / (fx->mode == 2 ? 0.513f : fx->mode == 3 ? 0.863f : 9.75f) : 1.0f; ! juce::exactlyEqual (k, 1.0f)) { if (faster == nullptr) faster = ss::createEffect (fx->type); faster->mode = fx->mode; faster->params = fx->params; faster->params[0].value *= k; anim->show (faster.get(), colour); }
            else anim->show (fx.get(), colour);
        }
        if (lanesView != nullptr) lanesView->repaint();
    }
    void hear (const juce::AudioBuffer<float>& latest, double sr) override
    {
        // One buffer, written over: the pictures read the moment in its middle.
        if (sound == nullptr || sound->getNumSamples() != latest.getNumSamples()) { sound = std::make_shared<juce::AudioBuffer<float>> (latest); rate = sr; refreshPicture(); }
        else for (int ch = 0; ch < juce::jmin (sound->getNumChannels(), latest.getNumChannels()); ++ch) sound->copyFrom (ch, 0, latest, ch, 0, latest.getNumSamples());
        heardAt = 0.5 * latest.getNumSamples() / sr;
    }
    juce::StringArray extraWords() const override
    {
        juce::StringArray w;
        if (eq != nullptr) for (int t = 0; t < ss::EqBand::numTypes; ++t) w.add (ss::EqBand::typeName (t));
        if (shaper != nullptr) for (int k = 0; k < ss::shapes::numGroups; ++k) w.add (ss::shapes::groupName (k));
        return w;
    }
    int extraLit() const override { return eq != nullptr ? eq->bands[(size_t) eq->selected].type : shape() >= 0 ? shape() / ss::shapes::perGroup : -1; }
    juce::String extraTitle() const override { return eq != nullptr ? "Band " + juce::String (eq->selected + 1) : juce::String(); }
    void extraChosen (int k) override
    {
        if (eq != nullptr) { auto& b = eq->bands[(size_t) eq->selected]; b.type = k; b.on = true; }
        if (shaper != nullptr) { asIn29 = false; shaper->setCurve (k * ss::shapes::perGroup); }
        refreshPicture(); if (onEdit) onEdit();
    }
    juce::Colour extraColour (juce::Colour otherwise) const override { return eq != nullptr ? ss::ui::EqView::bandColourFor (eq->selected) : otherwise; }
    int option (int i) const override { if (eq == nullptr || i < 0 || i >= 8) return -1; const auto& b = eq->bands[(size_t) i]; return (b.on ? 1 : 0) | (b.type << 1); }
    juce::StringArray spaces() const override { juce::StringArray n; if (conv != nullptr) for (const auto& s : ss::impulse::list (conv->mode)) n.add (s.name); return n; }
    int space() const override { return conv != nullptr && ! conv->hasOwn() ? conv->preset() : -1; }
    juce::String spaceName() const override { return conv != nullptr ? conv->soundName() : juce::String(); }
    void chooseSpace (int k) override { if (conv != nullptr) { conv->choose (k); refreshPicture(); if (onEdit) onEdit(); } }
    bool loadFile (const juce::File& f, juce::String& why) override { if (conv == nullptr || ! conv->load (f, why)) return false; refreshPicture(); if (onEdit) onEdit(); return true; }
    juce::StringArray pages() const override { return delay != nullptr ? juce::StringArray { "Echo", "Sound" } : shaper != nullptr ? juce::StringArray { "Curve", "Color", "Output" } : juce::StringArray(); }
    bool onPage (int i, int page) const override { if (delay != nullptr) return ss::DelayEffect::pageOf (i) == page; if (shaper == nullptr) return true; const int on = ss::WaveshaperEffect::pageOf (i); return on < 0 ? page != 1 : on == page; }
    std::vector<Words> wordsOn (int page) const override
    {
        using D = ss::DelayEffect; using W = ss::WaveshaperEffect; std::vector<Words> v;
        if (delay != nullptr && delay->mode == D::tape) v.push_back ({ "Heads", {}, { "1", "2", "3" }, { "The first head: one time away", "The second head: twice as late", "The third head: three times as late" }, { D::head1, D::head2, D::head3 }, Words::heads });
        if (delay != nullptr && page == 1) { v.push_back ({ "Drive modes", {}, { "Warm", "Grit", "Hard" }, { "Rounds it off", "Bites and folds a little", "Cuts it off" }, { D::dirt }, Words::dirt }); v.push_back ({ "Drive position", {}, { "Before echo", "After echo" }, { "Driven once, going in", "Driven again with every echo" }, { D::place }, Words::place }); }
        if (shaper != nullptr && page == 1) v.push_back ({ "Color", {}, { "On" }, { "Color on or off" }, { W::colour } });
        if (shaper != nullptr && page == 2) v.push_back ({ "Clip", {}, { "Off", "Soft", "Hard" }, { "Nothing holds it", "Rounds off what is louder than Output", "Cuts off what is louder than Output" }, { W::clip } });
        return v;
    }
    juce::Component* pagePicture (int page, juce::Colour c) override
    {
        auto* first = picture (c); if (shaper == nullptr || page != 1) return first;
        if (colourView == nullptr) { colourView = std::make_unique<ss::ui::ColourView>(); colourView->colour = c; colourView->onChange = [this] { if (onEdit) onEdit(); }; colourView->playing = [this] { return heardAt; }; colourView->loudness = [this] { return loudness ? loudness() : 0.0f; }; } refreshPicture(); return colourView.get();
    }
    std::vector<std::pair<juce::String, juce::StringArray>> shapes() const override
    {
        std::vector<std::pair<juce::String, juce::StringArray>> v; if (shaper == nullptr) return v; for (int k = 0; k < ss::shapes::numGroups; ++k) { juce::StringArray n; for (int i = 0; i < ss::shapes::perGroup; ++i) n.add (ss::WaveshaperEffect::shapeName (k * ss::shapes::perGroup + i)); v.push_back ({ ss::shapes::groupName (k), n }); } return v;
    }
    int shape() const override { return shaper != nullptr && shaper->named() ? shaper->kind : -1; }
    void chooseShape (int k) override { if (shaper != nullptr) { asIn29 = false; shaper->setCurve (k); refreshPicture(); } }
    juce::String shapeWord() const override { return shaper != nullptr ? shaper->typeWord() : juce::String(); }
    int lanes() const override { return multi != nullptr ? 3 : 0; }
    int laneMode (int k) const override { return multi != nullptr ? multi->lane (k) : 0; }
    void chooseLane (int k, int m) override { if (multi != nullptr) multi->laneChosen (k, m); refreshPicture(); }
    int switchOf (int i) const override { return delay != nullptr && i == ss::DelayEffect::pitch ? (int) ss::DelayEffect::pitchOn : -1; }
    double pictureTime() const override { return anim != nullptr ? anim->liveNow().T : 0.0; }
    float headHit (int k) const override   // every note comes past it again and again, each time softer (Sound Stitch's headHit, Panels.cpp)
    {
        if (anim == nullptr || delay == nullptr) return 0.0f; const auto& l = anim->liveNow(); if (l.v.size() < 10) return 0.0f; const double T = juce::jmax (0.05, l.v[0]) * (k + 1), keep = juce::jlimit (0.0, 0.97, l.v[9]); double best = 0; for (double a : l.age) if (a > T && a < 60.0) { const int n = (int) std::floor (a / T); best = juce::jmax (best, std::pow (keep, n - 1) * std::exp (-(a - n * T) / 0.16)); } return (float) best;
    }
    bool knobQuiet (int i) const override { return (delay != nullptr && fx->knobQuiet (i)) || (multi != nullptr && i == LaneMultiband::upward && ! multi->lifts()); }
    juce::Rectangle<int> laneArea (int k) const override { return lanesView != nullptr ? lanesView->lane (k) : juce::Rectangle<int>(); }
private:
    const Param& at (int i) const { return ranges[(size_t) i]; }
    static juce::String nice (const juce::String& n) { return n.isEmpty() ? n : n.substring (0, 1) + n.substring (1).toLowerCase(); }   // "FEEDBACK": "Feedback"
    void add (const juce::String& n, float lo, float hi, float def, Unit u, bool log) { Param q; q.name = n; q.min = lo; q.max = hi; q.def = q.value = def; q.unit = u; q.logScale = log; ranges.push_back (q); }
    std::unique_ptr<ss::Effect> fx;
    ss::EqEffect* eq = nullptr; ss::DelayEffect* delay = nullptr; ss::WaveshaperEffect* shaper = nullptr; std::unique_ptr<ss::ui::ColourView> colourView; ss::ConvolveEffect* conv = nullptr; LaneMultiband* multi = nullptr; std::unique_ptr<LanesView> lanesView;
    std::vector<Param> ranges;   // never changed after the constructor: the audio thread reads them
    int firstMode = 0; bool asIn29 = false, asIn30 = false; std::unique_ptr<ss::Effect> faster;   // faster: the Chorus for its picture, at the speed one hears
    juce::Colour colour;
    std::unique_ptr<ss::ui::FxAnim> anim; std::unique_ptr<ss::ui::EqView> eqView; std::unique_ptr<ss::ui::ShaperView> shaperView;
    ss::Tones tones;
    std::shared_ptr<juce::AudioBuffer<float>> sound; double rate = 48000.0, heardAt = -1.0;
};
}
std::unique_ptr<Face> Face::make (const juce::String& type) { return std::make_unique<StitchFace> (type); }
juce::StringArray Face::noteNames() { juce::StringArray n; for (int i = 1; i <= Param::numNotes; ++i) n.add (Param::noteName (i)); return n; }
namespace
{
double madeUp (double t) { if (t < 0) return 0; const double q = std::fmod (t, 0.6); return juce::jlimit (0.0, 1.0, (0.80 * std::exp (-q / 0.11) + 0.2 * std::exp (-q / 0.45)) * (1.0 - std::exp (-q / 0.004))); }   // a beat
// EQ (his 1544): slices of what is heard, from left to right; Mid lights the middle ones, Side the outer ones
void eqSlices (juce::Graphics& g, juce::Rectangle<float> b, int mode, juce::Colour c, double t)
{
    const juce::Point<float> o (b.getCentreX(), b.getBottom() - b.getHeight() * 0.08f); const float h = b.getHeight() * 0.86f, pi = juce::MathConstants<float>::pi; constexpr int n = 9; const auto white = juce::Colours::white;
    const auto smooth = [] (float x, float a, float z) { const float u = juce::jlimit (0.0f, 1.0f, (x - a) / (z - a)); return u * u * (3.0f - 2.0f * u); };
    for (int i = 0; i < n; ++i)
    {
        const float a = -1.0f + 2.0f * (float) i / (float) (n - 1), in = 1.0f - smooth (std::abs (a * 0.94f), 0.20f, 0.42f), on = mode == 0 ? 1.0f : mode == 1 ? in : 1.0f - in, an = a * pi * 0.40f, w = pi * 0.040f;
        const float loud = 0.42f + 0.30f * std::abs (std::sin ((float) (a * 5.3 + t * 1.9))) + 0.24f * std::abs (std::sin ((float) (a * 11.0 - t * 2.6))) * (0.45f + 0.55f * (float) std::exp (-std::fmod (t, 0.6) / 0.2)), r = h * (on > 0.5f ? 0.46f + 0.54f * loud : 0.42f);
        juce::Path p; p.addPieSegment (juce::Rectangle<float> (2.0f * r, 2.0f * r).withCentre (o), an - w, an + w, 0.20f * h / r); g.setGradientFill (juce::ColourGradient (white.withAlpha (0.05f).interpolatedWith (c.withAlpha (0.25f), on), o, white.withAlpha (0.14f).interpolatedWith (c, on), o.translated (r * std::sin (an), -r * std::cos (an)), false)); g.fillPath (p);
    }
}
}
void drawTypePicture (juce::Graphics& g, juce::Rectangle<float> b, const juce::String& type, int mode, juce::Colour c, double t, bool beside)
{
    using namespace ss::ui; if (beside) ss::ui::live::painter = true;   // (Sound Stitch V17.0.1: everything a picture keeps while it is drawn belongs to its thread; one of these threads does its picture alone)
    juce::Graphics::ScopedSaveState keep (g); { juce::Path round; round.addRoundedRectangle (b, 7.0f); g.reduceClipRegion (round); } g.setColour (juce::Colour (0xff050507)); g.fillRect (b);
    const double q = std::fmod (t, 0.6); fxart::Live l; l.mode = mode; l.T = 5.0 + t; for (int i = 0; i < 4; ++i) l.age[i] = q + i * 0.6; l.hits = 6 + (int) (t / 0.6); l.level = madeUp (t + 6.0);
    if (type == "EQ") { eqSlices (g, b, mode, c, t); return; }
    if (type == "Multiband")   // its three lanes, all in this mode
    {
        const float gap = 4.0f, h = (b.getHeight() - 2.0f * gap) / 3.0f; for (int k = 0; k < 3; ++k)
        {
            const double every = k == 0 ? 0.3 : 0.6, fall = k == 0 ? 0.05 : k == 1 ? 0.14 : 0.24, most = k == 0 ? 0.42 : k == 1 ? 0.62 : 0.80; auto z = l; z.past.clear(); for (int i = 131; i >= 0; --i) { const double at = t + 6.0 - i / 60.0, since = std::fmod (at + 0.07 * k, every); z.past.push_back ((float) multilanes::heightOf (juce::Decibels::gainToDecibels (most * std::exp (-since / fall) * (1.0 - std::exp (-since / 0.004)) + 0.006, -100.0))); }
            for (int i = 0; i < 4; ++i) z.age[i] = std::fmod (t + 0.07 * k, every) + i * every; multilanes::Look look; look.mode = mode; multilanes::drawLane (g, { b.getX(), b.getY() + (float) k * (h + gap), b.getWidth(), h }, c, z, look);
        }
        return;
    }
    if (type == "Waveshaper") { drawModePicture (g, b, type, mode, c, t); return; }   // (the shape, and DRIVE turned up and down: 1692)
    const auto e = ss::createEffect (type); e->typeChosen (mode); if (type == "Compressor" && mode > 2) e->params[0].value = -31.0f;   /* (small: so that one sees what holds it) */ l.v = fxart::liveValues (*e); l.way = fxart::distortionWay (mode); for (int i = 129; i >= 0; --i) l.past.push_back ((float) madeUp (t + 6.0 - i / 60.0));
    if (type == "Filter")
    {
        using F = ss::FilterEffect; static thread_local std::map<int, std::vector<float>> kept; auto& k = kept[mode]; if (k.empty()) k = ss::filters::isDiffuser (mode) ? ss::filters::diffuserHill (e->p (0), e->p (1), e->p (F::shape), e->p (F::wet), 301) : ss::filters::response (mode, e->p (0), e->p (1), e->p (F::shape), e->p (F::wet), 301);
        if (! ss::filters::isDiffuser (mode))   // small: its line, clear, and the sound under it that it lets through
        {
            const int n = (int) k.size(); float most = 0.05f; for (float v : k) most = juce::jmax (most, v); const float foot = b.getBottom(), high = b.getHeight() * 0.80f; const auto y = [&] (float v) { return foot - high * std::pow (juce::jlimit (0.0f, 1.0f, v / most), 0.62f) - 2.0f; };
            juce::Path line, light; light.startNewSubPath (b.getX(), foot + 2.0f); for (int i = 0; i < n; ++i) { const float u = (float) i / (float) (n - 1), x = b.getX() + b.getWidth() * u; if (i) line.lineTo (x, y (k[(size_t) i])); else line.startNewSubPath (x, y (k[0])); const float loud = (float) ((1.0 - 0.35 * u) * std::exp (-q / (0.52 - 0.36 * u))) * (0.80f + 0.20f * (float) std::sin (u * 23.0 + t * 5.0)); light.lineTo (x, foot + 2.0f - (foot - y (k[(size_t) i])) * (0.25f + 0.70f * loud)); }
            light.lineTo (b.getRight(), foot + 2.0f); light.closeSubPath(); g.setGradientFill (juce::ColourGradient (c.withAlpha (0.85f), 0.0f, b.getY() + b.getHeight() * 0.2f, c.withAlpha (0.25f), 0.0f, foot, false)); g.fillPath (light); g.setColour (juce::Colours::white.withAlpha (0.95f)); g.strokePath (line, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); return;
        }
    }
    fxart::drawLive (g, b, type, c, l);
}
bool drawsBeside (const juce::String&) { return true; }
namespace
{
// The outline of every built-in space, each worked out once, beside the window's thread.
struct SpaceOutlines
{
    ~SpaceOutlines() { pool.removeAllJobs (true, 6000); }
    std::vector<float> get (int mode, int i)
    {
        const juce::ScopedLock hold (lock); const int key = mode * 100 + i; if (const auto k = kept.find (key); k != kept.end()) return k->second;
        if (wanted.insert (key).second) pool.addJob ([this, mode, i, key] { ss::ConvolveEffect fresh; fresh.typeChosen (mode); fresh.choose (i); auto v = fresh.outline (64); const juce::ScopedLock in (lock); kept[key] = std::move (v); }); return {};
    }
    int size() const { const juce::ScopedLock hold (lock); return (int) kept.size(); }
    juce::CriticalSection lock; std::map<int, std::vector<float>> kept; std::set<int> wanted; juce::ThreadPool pool { juce::ThreadPoolOptions().withThreadName ("Triad spaces").withNumberOfThreads (1).withDesiredThreadPriority (juce::Thread::Priority::low) };
};
class SpacePanel final : public juce::Component
{
public:
    SpacePanel (Face& f, std::function<void (int)> pick) : face (f)
    {
        setInterceptsMouseClicks (false, true); addChildComponent (menu);
        menu.fill = [this]
        {
            std::vector<ss::ui::SpaceMenu::Item> v; const auto names = face.spaces(); for (int i = 0; i < names.size(); ++i) { ss::ui::SpaceMenu::Item e; e.id = i + 1; e.word = names[i]; e.chosen = i == face.space(); v.push_back (std::move (e)); }
            if (face.space() < 0 && face.spaceName().isNotEmpty()) { ss::ui::SpaceMenu::Item e; e.id = 903; e.word = face.spaceName(); e.chosen = true; v.push_back (std::move (e)); } ss::ui::SpaceMenu::Item own; own.id = 900; own.word = "Load your own"; v.push_back (std::move (own)); return v;
        };
        menu.onPick = [pick = std::move (pick)] (int id) { if (id == 900) pick (-1); else if (id < 900) pick (id - 1); };
        menu.curve = [this] (int id) { return id >= 1 && id < 900 ? outlines->get (face.mode(), id - 1) : std::vector<float>(); };
        menu.length = [this] (int id) { const auto& all = ss::impulse::list (face.mode()); return id >= 1 && id <= (int) all.size() ? all[(size_t) id - 1].seconds : 1.5f; };
    }
    void resized() override { menu.setBounds (getLocalBounds()); }
    ss::ui::SpaceMenu menu; Face& face; juce::SharedResourcePointer<SpaceOutlines> outlines;
};
}
std::unique_ptr<juce::Component> makeSpacePanel (Face& f, std::function<void (int)> pick) { return std::make_unique<SpacePanel> (f, std::move (pick)); }
void openSpacePanel (juce::Component& c, juce::Rectangle<float> line, juce::Colour colour) { if (auto* p = dynamic_cast<SpacePanel*> (&c)) p->menu.open (line, colour); }
bool isSpacePanelOpen (const juce::Component& c) { const auto* p = dynamic_cast<const SpacePanel*> (&c); return p != nullptr && p->menu.isOpen(); }
void closeSpacePanel (juce::Component& c) { if (auto* p = dynamic_cast<SpacePanel*> (&c)) p->menu.close(); }
juce::Rectangle<float> spacePanelCell (const juce::Component& c, int i) { const auto* p = dynamic_cast<const SpacePanel*> (&c); return p == nullptr ? juce::Rectangle<float>() : i < 0 ? p->menu.foot (0) : p->menu.cell (i); }
int numSpaceOutlines() { return juce::SharedResourcePointer<SpaceOutlines>()->size(); }
void drawFxIcon (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& type, juce::Colour c) { ss::ui::fxart::drawIcon (g, r, type, c); }
}
