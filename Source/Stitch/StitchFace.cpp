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
#include "Filters.h"
#include "MultiLanesArt.h"

namespace triad::live
{
namespace
{
using ss::Param; using ss::Unit;
class StitchFace final : public Face
{
public:
    explicit StitchFace (const juce::String& type) : fx (ss::createEffect (type))
    {
        eq = dynamic_cast<ss::EqEffect*> (fx.get()); shaper = dynamic_cast<ss::WaveshaperEffect*> (fx.get()); conv = dynamic_cast<ss::ConvolveEffect*> (fx.get());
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
    juce::String knobText (int i, float n) const override { auto q = at (i); q.setNormalised (n); return eq != nullptr ? q.text() : fx->knobText (i, q); }
    bool knobUsed (int i) const override { return eq != nullptr || fx->knobUsed (i); }
    bool knobHidden (int i) const override { return eq != nullptr || at (i).hidden; }
    bool knobToggle (int i) const override { return at (i).toggle; }
    bool knobTimed (int i) const override { return at (i).timed; }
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
    void chooseMode (int m) override { fx->typeChosen (m); refreshPicture(); }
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
    juce::ValueTree save() const override { return fx->toTree(); }
    void load (const juce::ValueTree& t) override { fx->fromTree (t); refreshPicture(); }

    void comesOut (const juce::AudioBuffer<float>& b, int n, double sr) noexcept override { tones.process (b, n, sr); }
    float tone (int i) const noexcept override { return tones.get (i); }
    juce::Component* picture (juce::Colour c) override
    {
        colour = c;
        auto wire = [this] (ss::ui::LiveView& v) { v.colour = colour; v.onChange = [this] { if (onEdit) onEdit(); }; v.playing = [this] { return heardAt; }; v.loudness = [this] { return loudness ? loudness() : 0.0f; }; };
        if (eq != nullptr) { if (eqView == nullptr) { eqView = std::make_unique<ss::ui::EqView>(); wire (*eqView); eqView->onSelect = [this] { if (onEdit) onEdit(); }; } refreshPicture(); return eqView.get(); }
        if (shaper != nullptr) { if (shaperView == nullptr) { shaperView = std::make_unique<ss::ui::ShaperView>(); wire (*shaperView); } refreshPicture(); return shaperView.get(); }
        if (fx->type == "Utility") return nullptr;
        if (anim == nullptr) { anim = std::make_unique<ss::ui::FxAnim>(); anim->notesPlayed = [this] { return notesHeard ? notesHeard() : 0; }; anim->loudness = [this] { return loudness ? loudness() : 0.0f; }; anim->tone = [this] (int i) { return tone (i); }; }
        refreshPicture();
        return anim.get();
    }
    void refreshPicture() override
    {
        if (eqView != nullptr) { eqView->show (eq, sound, rate); eqView->repaint(); }
        if (shaperView != nullptr) { shaperView->show (shaper, sound, rate); shaperView->repaint(); }
        if (anim != nullptr) anim->show (fx.get(), colour);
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
        if (shaper != nullptr) w = ss::WaveshaperEffect::startNames();
        return w;
    }
    int extraLit() const override { return eq != nullptr ? eq->bands[(size_t) eq->selected].type : -1; }
    juce::String extraTitle() const override { return eq != nullptr ? "Band " + juce::String (eq->selected + 1) : shaper != nullptr ? juce::String ("Start from") : juce::String(); }
    void extraChosen (int k) override
    {
        if (eq != nullptr) { auto& b = eq->bands[(size_t) eq->selected]; b.type = k; b.on = true; }
        if (shaper != nullptr) shaper->setShape (false, ss::WaveshaperEffect::startShape (k));
        refreshPicture(); if (onEdit) onEdit();
    }
    juce::Colour extraColour (juce::Colour otherwise) const override { return eq != nullptr ? ss::ui::EqView::bandColourFor (eq->selected) : otherwise; }
    int option (int i) const override { if (eq == nullptr || i < 0 || i >= 8) return -1; const auto& b = eq->bands[(size_t) i]; return (b.on ? 1 : 0) | (b.type << 1); }
    juce::StringArray spaces() const override { juce::StringArray n; if (conv != nullptr) for (const auto& s : ss::impulse::list (conv->mode)) n.add (s.name); return n; }
    int space() const override { return conv != nullptr && ! conv->hasOwn() ? conv->preset() : -1; }
    juce::String spaceName() const override { return conv != nullptr ? conv->soundName() : juce::String(); }
    void chooseSpace (int k) override { if (conv != nullptr) { conv->choose (k); refreshPicture(); if (onEdit) onEdit(); } }
    bool loadFile (const juce::File& f, juce::String& why) override { if (conv == nullptr || ! conv->load (f, why)) return false; refreshPicture(); if (onEdit) onEdit(); return true; }
private:
    const Param& at (int i) const { return ranges[(size_t) i]; }
    static juce::String nice (const juce::String& n) { return n.isEmpty() ? n : n.substring (0, 1) + n.substring (1).toLowerCase(); }   // "FEEDBACK": "Feedback"
    void add (const juce::String& n, float lo, float hi, float def, Unit u, bool log) { Param q; q.name = n; q.min = lo; q.max = hi; q.def = q.value = def; q.unit = u; q.logScale = log; ranges.push_back (q); }
    std::unique_ptr<ss::Effect> fx;
    ss::EqEffect* eq = nullptr; ss::WaveshaperEffect* shaper = nullptr; ss::ConvolveEffect* conv = nullptr;
    std::vector<Param> ranges;   // never changed after the constructor: the audio thread reads them
    int firstMode = 0;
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
void drawTypePicture (juce::Graphics& g, juce::Rectangle<float> b, const juce::String& type, int mode, juce::Colour c, double t)
{
    using namespace ss::ui; juce::Graphics::ScopedSaveState keep (g); { juce::Path round; round.addRoundedRectangle (b, 7.0f); g.reduceClipRegion (round); } g.setColour (juce::Colour (0xff050507)); g.fillRect (b);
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
    const auto e = ss::createEffect (type); e->mode = mode; l.v = fxart::liveValues (*e); l.way = fxart::distortionWay (mode); for (int i = 129; i >= 0; --i) l.past.push_back ((float) madeUp (t + 6.0 - i / 60.0));
    if (type == "Filter")
    {
        using F = ss::FilterEffect; static std::map<int, std::vector<float>> kept; auto& k = kept[mode]; if (k.empty()) k = ss::filters::isDiffuser (mode) ? ss::filters::diffuserHill (e->p (0), e->p (1), e->p (F::shape), e->p (F::wet), 301) : ss::filters::response (mode, e->p (0), e->p (1), e->p (F::shape), e->p (F::wet), 301);
        if (! ss::filters::isDiffuser (mode))   // small: its line, clear, and the sound under it that it lets through
        {
            const int n = (int) k.size(); float most = 0.05f; for (float v : k) most = juce::jmax (most, v); const float foot = b.getBottom(), high = b.getHeight() * 0.80f; const auto y = [&] (float v) { return foot - high * std::pow (juce::jlimit (0.0f, 1.0f, v / most), 0.62f) - 2.0f; };
            juce::Path line, light; light.startNewSubPath (b.getX(), foot + 2.0f); for (int i = 0; i < n; ++i) { const float u = (float) i / (float) (n - 1), x = b.getX() + b.getWidth() * u; if (i) line.lineTo (x, y (k[(size_t) i])); else line.startNewSubPath (x, y (k[0])); const float loud = (float) ((1.0 - 0.35 * u) * std::exp (-q / (0.52 - 0.36 * u))) * (0.80f + 0.20f * (float) std::sin (u * 23.0 + t * 5.0)); light.lineTo (x, foot + 2.0f - (foot - y (k[(size_t) i])) * (0.25f + 0.70f * loud)); }
            light.lineTo (b.getRight(), foot + 2.0f); light.closeSubPath(); g.setGradientFill (juce::ColourGradient (c.withAlpha (0.85f), 0.0f, b.getY() + b.getHeight() * 0.2f, c.withAlpha (0.25f), 0.0f, foot, false)); g.fillPath (light); g.setColour (juce::Colours::white.withAlpha (0.95f)); g.strokePath (line, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); return;
        }
    }
    fxart::drawLive (g, b, type, c, l);
}
void drawFxIcon (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& type, juce::Colour c) { ss::ui::fxart::drawIcon (g, r, type, c); }
}
