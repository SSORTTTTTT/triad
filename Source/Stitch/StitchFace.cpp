// Compiled with SoundStitch/Source on the include path: Sound Stitch's knobs, pictures and icons, unchanged.
#include "FxEditor.h"
#include "FxViews.h"
#include "FxArt.h"
#include "Effects.h"
#include "Impulse.h"
#include "Tones.h"
#include "StitchFace.h"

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
void drawFxIcon (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& type, juce::Colour c) { ss::ui::fxart::drawIcon (g, r, type, c); }
}
