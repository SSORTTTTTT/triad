// V11's pages: the real window, photographed (--v11shots outDir what), and tests of what is new on them.
#include "../Source/PluginEditor.h"
#include <iostream>
#include <map>
using namespace ss::ui;
namespace
{
template <class T> void findAll (juce::Component& c, std::vector<T*>& out) { for (auto* ch : c.getChildren()) { if (auto* t = dynamic_cast<T*> (ch)) out.push_back (t); findAll (*ch, out); } }
template <class T> T* find (juce::Component& c) { std::vector<T*> v; findAll (c, v); return v.empty() ? nullptr : v.front(); }
template <class T> T* named (juce::Component& c, const juce::String& n) { std::vector<T*> v; findAll (c, v); for (auto* t : v) if (t->getName() == n && t->isShowing()) return t; return nullptr; }
void pump (int ms = 60) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
struct Win
{
    SoundStitchProcessor p;
    std::unique_ptr<juce::AudioProcessorEditor> ed;
    SoundStitchEditor* e = nullptr;
    Win (const juce::String& a, const juce::String& b, bool simple = true)
    {
        juce::String err;
        if (a.isNotEmpty()) p.loadSound (0, juce::File (a), err);
        if (b.isNotEmpty()) p.loadSound (1, juce::File (b), err);
        p.prepareToPlay (44100.0, 512); p.renderNow();
        ed.reset (p.createEditor()); e = dynamic_cast<SoundStitchEditor*> (ed.get());
        ed->setVisible (true); ed->addToDesktop (0);
        e->setUiScale (1.0f); e->setSimple (simple);
        setLook (4);
        soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0);
        e->lookChangedForTests(); pump(); e->syncForTests(); pump();
    }
    void save (const juce::File& f, float sc = 2.0f)
    {
        f.getParentDirectory().createDirectory(); f.deleteFile();
        auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, sc);
        juce::FileOutputStream o (f); juce::PNGImageFormat png; png.writeImageToStream (im, o);
        std::cout << "  " << f.getFileName() << "  " << im.getWidth() << "x" << im.getHeight() << std::endl;
    }
};
const char* sA = "/tmp/mocksnd/F1LTHY LUKRATIVE KICK AVALANCHE.wav";
const char* sB = "/tmp/mocksnd/808 - Spinz 2020.wav";
}
namespace ss::ui { juce::Image addEffectMenuForTests (juce::Colour, int highlighted); }
int v11Shots (const juce::String& outDir, const juce::String& what)
{
    juce::ScopedJuceInitialiser_GUI gui; nightMode() = true;
    juce::File dir (outDir);
    auto on = [&] (const char* w) { return what == "all" || what == w; };
    if (on ("stitch")) { Win w (sA, sB); w.save (dir.getChildFile ("Stitch.png")); }
    if (on ("stitchadv")) { Win w (sA, sB, false); w.save (dir.getChildFile ("Stitch - Advanced.png")); }
    if (on ("blend")) { Win w ("/tmp/mocksnd/808 - SKYCORE EXODiA.wav", sB); w.e->showTab (1); w.p.edit ([] (ss::Settings& s) { s.mode = 1; }); pump(); w.e->syncForTests(); pump(); w.save (dir.getChildFile ("Blend.png")); }
    if (on ("blendadv")) { Win w ("/tmp/mocksnd/808 - SKYCORE EXODiA.wav", sB, false); w.p.edit ([] (ss::Settings& s) { s.mode = 1; }); w.e->showTab (1); pump(); w.e->syncForTests(); pump(); w.save (dir.getChildFile ("Blend - Advanced.png")); }
    if (on ("inst")) { Win w ("/tmp/mocksnd/808 - SKYCORE EXODiA.wav", sB); w.e->showTab (3); pump(); w.e->syncForTests(); pump(); w.save (dir.getChildFile ("Instrument.png")); }
    if (on ("env"))
    {
        Win w ("/tmp/mocksnd/808 - SKYCORE EXODiA.wav", sB); w.e->showTab (3); w.p.edit ([] (ss::Settings& s) { s.stEnvA = { 0.0f, 400.0f, 0.8f, 1360.0f, 4100.0f }; s.stEnvB = { 0.0f, 80.0f, 0.75f, 612.0f, 1425.0f }; }); pump(); w.e->syncForTests(); pump(); w.save (dir.getChildFile ("Instrument - envelopes.png"));
    }
    if (on ("splitter"))
    {
        Win w (sA, sB);
        w.p.edit ([] (ss::Settings& s) { auto f = ss::createEffect ("Splitter L/M/H"); auto& sp = static_cast<ss::SplitterEffect&> (*f); sp.params[0].value = 160; sp.params[1].value = 2400; for (auto n : { "Saturation", "Clipper" }) sp.bandChains[0].effects.push_back (ss::createEffect (n)); sp.bandChains[1].effects.push_back (ss::createEffect ("Bode")); sp.bandChains[2].effects.push_back (ss::createEffect ("EQ")); s.chainC.effects.push_back (std::move (f)); });
        w.e->showTab (2); w.e->syncForTests(); pump(); w.save (dir.getChildFile ("Splitter on the page.png"));
        auto* page = find<EffectsPage> (*w.e); page->select (2, 0); pump();
        w.e->openSplitterForTests(); pump(); w.save (dir.getChildFile ("Splitter bands.png"));
    }
    if (on ("menu")) { auto im = addEffectMenuForTests (juce::Colour (0xffb466e0), 10); auto f = dir.getChildFile ("Add an effect.png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); }
    if (on ("empty")) { Win w ({}, {}); w.save (dir.getChildFile ("Empty.png")); for (int t = 1; t < 4; ++t) { w.e->showTab (t); pump(); w.save (dir.getChildFile ("Empty " + juce::String (t) + ".png")); } }
    if (on ("settings")) { Win w (sA, sB); w.e->openSettingsForTests(); pump(); w.save (dir.getChildFile ("Settings.png")); }
    if (on ("filters"))
    {   // the Bode, the Utility and a few of the filter types, and the menu of types
        Win w (sA, sB); w.e->showTab (2); auto* page = find<EffectsPage> (*w.e); const auto& ts = ss::filters::types();
        const int cw = 1440, ch = 340; juce::StringArray what { "Bode", "Utility", "Low pass", "Diffuser", "Low + High 12", "Comb +", "Phaser 48 -", "Formant 1", "Bell 12", "Ladder low 24", "Band reject", "Ring mod" };
        juce::Image sheet; std::unique_ptr<juce::Graphics> g; int i = 0;
        auto savePng = [&] (const juce::Image& im, const juce::String& n) { auto f = dir.getChildFile (n + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); };
        for (const auto& t : what)
        {
            if (i % 6 == 0) { g.reset(); if (i) savePng (sheet, "Filters 1"); sheet = juce::Image (juce::Image::RGB, cw, ch * 6, true); g = std::make_unique<juce::Graphics> (sheet); }
            w.p.edit ([&] (ss::Settings& s)
            {
                s.chainC.effects.clear(); s.chainC.effects.push_back (ss::createEffect (i < 2 ? t : juce::String ("Filter"))); auto& fx = *s.chainC.effects[0];
                if (i == 1) { fx.params[4].value = 90.0f; fx.params[5].value = 150.0f; fx.params[7].value = 1.0f; }
                if (i > 1) { int m = 0; for (int k = 0; k < (int) ts.size(); ++k) if (ts[(size_t) k].name == t) m = k; fx.typeChosen (m); fx.params[0].value = i % 2 ? 260.0f : 900.0f; fx.params[1].value = 0.45f; }
            });
            w.e->syncForTests(); page->select (2, 0); pump (60);
            auto& c = page->cardForTests(); c.animForTests().phaseForTests = 0.4; c.waveForTests().waitForTests();
            g->drawImageAt (page->createComponentSnapshot (page->getLocalBounds().removeFromBottom (330), true, 1.0f), 0, (i % 6) * ch); ++i;
        }
        g.reset(); savePng (sheet, "Filters 2");
        auto& root = *page->cardForTests().modeForTests().getRootMenu();
        for (juce::PopupMenu::MenuItemIterator it (root, false); it.next();) if (it.getItem().text == "Normal" && it.getItem().subMenu) savePng (menuPicture (page->getLookAndFeel(), *it.getItem().subMenu, 230, 1.5f, 6), "Filter menu - Normal");
        savePng (menuPicture (page->getLookAndFeel(), root, 230, 1.5f, 5), "Filter menu");
    }
    if (what == "filtergif")
    {   // the filter's editor in use: 25 frames a second
        Win w (sA, sB); w.e->showTab (2); auto* page = find<EffectsPage> (*w.e); const auto& ts = ss::filters::types();
        auto type = [&] (const char* n) { for (int k = 0; k < (int) ts.size(); ++k) if (ts[(size_t) k].name == n) return k; return 0; };
        w.p.edit ([&] (ss::Settings& s) { s.chainC.effects.clear(); s.chainC.effects.push_back (ss::createEffect ("Filter")); s.chainC.effects[0]->params[0].value = 9000.0f; s.chainC.effects[0]->params[1].value = 0.4f; });
        w.e->syncForTests(); page->select (2, 0); pump (60);
        auto& c = page->cardForTests(); auto& an = c.animForTests(); an.steppedForTests = true;
        auto fdir = dir.getChildFile ("frames"); fdir.deleteRecursively(); fdir.createDirectory(); int fr = 0;
        auto run = [&] (int frames, std::function<void (float)> at) { for (int i = 0; i < frames; ++i) { at ((float) i / (float) frames); an.advance (0.04); c.waveForTests().waitForTests(); juce::File f = fdir.getChildFile (juce::String (fr++).paddedLeft ('0', 4) + ".png"); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (page->createComponentSnapshot (page->getLocalBounds().removeFromBottom (330), true, 1.0f).convertedToFormat (juce::Image::RGB), o); } };
        auto knob = [&] (const char* n, float v) { if (auto* k = c.knobForTests (n)) k->setValue (v, juce::sendNotificationSync); };
        auto hz = [] (float f) { return std::log (f / 8.0f) / std::log (2500.0f); }; auto ease = [] (float t) { return t * t * (3 - 2 * t); };
        auto choose = [&] (const char* n) { c.modeForTests().setSelectedId (type (n) + 1, juce::sendNotificationSync); an.steppedForTests = true; };
        run (50, [&] (float t) { knob ("CUTOFF", hz (9000.0f * std::pow (350.0f / 9000.0f, ease (t)))); });
        run (10, [] (float) {});
        choose ("Band 12"); run (40, [&] (float t) { knob ("CUTOFF", hz (350.0f * std::pow (6.0f, ease (t)))); });
        choose ("Band reject"); run (45, [&] (float t) { if (t > 0.25f) knob ("WIDTH", 0.4f + 0.45f * std::sin ((t - 0.25f) / 0.75f * 3.1416f)); });
        choose ("Phaser 48 +"); run (40, [&] (float t) { if (t > 0.2f) knob ("RES", 0.4f + 0.4f * ease ((t - 0.2f) / 0.8f)); });
        choose ("Diffuser"); knob ("RES", 0.3f); knob ("CUTOFF", hz (150.0f)); knob ("STAGES", 0.0f); run (60, [&] (float t) { if (t > 0.2f) knob ("STAGES", ease (juce::jmin (1.0f, (t - 0.2f) / 0.6f))); });
        choose ("Low pass"); run (25, [&] (float t) { knob ("CUTOFF", hz (150.0f * std::pow (60.0f, ease (t)))); });
    }
    if (on ("fx") || on ("fxall"))
    {
        Win w (sA, sB);
        auto& st = w.p.editSettings();
        for (auto n : { "Distortion", "Saturation", "Clipper" }) st.chainA.effects.push_back (ss::createEffect (n));
        for (auto n : { "Filter", "Chorus" }) st.chainB.effects.push_back (ss::createEffect (n));
        for (auto n : { "Compressor", "Flanger", "Reverb" }) st.chainC.effects.push_back (ss::createEffect (n));
        st.chainC.effects[1]->params[1].value = 0.8f;
        w.p.settingsChanged(); w.e->syncForTests(); w.e->showTab (2); pump();
        auto* page = find<EffectsPage> (*w.e);
        page->select (2, 1); pump (200); page->cardForTests().animForTests().phaseForTests = 0.53; page->cardForTests().waveForTests().waitForTests();
        w.save (dir.getChildFile ("FX.png"));
        if (on ("fxall"))
        {   // every effect's editor, one under the other
            const auto& list = ss::effectList(); const int cw = 1440, ch = 340; int i = 0;
            juce::Image sheet; std::unique_ptr<juce::Graphics> g;
            for (const auto& info : list)
            {
                if (i % 7 == 0) { if (i) { g.reset(); auto f = dir.getChildFile ("FX editors " + juce::String (i / 7) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (sheet, o); } sheet = juce::Image (juce::Image::RGB, cw, ch * 7, true); g = std::make_unique<juce::Graphics> (sheet); }
                w.p.edit ([&] (ss::Settings& s) { s.chainC.effects.clear(); s.chainC.effects.push_back (ss::createEffect (info.name)); auto& fx = *s.chainC.effects[0]; if (! fx.params.empty() && info.name != "Filter" && info.name != "Compressor") fx.params[(size_t) fx.mainKnob].setNormalised (0.75f); for (auto& q : fx.params) if (q.name == "MIX") q.value = 0.7f; if (fx.type == "EQ") { auto& eq = static_cast<ss::EqEffect&> (fx); eq.bands[2].on = true; eq.bands[2].gain = 7; eq.bands[2].freq = 180; } });
                w.e->syncForTests(); page->select (2, 0); pump (60);
                auto& c = page->cardForTests(); c.animForTests().phaseForTests = 0.4; c.waveForTests().waitForTests();
                auto im = page->createComponentSnapshot (page->getLocalBounds().removeFromBottom (330), true, 1.0f);
                g->drawImageAt (im, 0, (i % 7) * ch); ++i;
            }
            g.reset(); auto f = dir.getChildFile ("FX editors " + juce::String ((i + 6) / 7) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (sheet, o);
        }
    }
    return 0;
}

namespace
{
int bad = 0;
void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl; if (! ok) ++bad; }
juce::MouseEvent mouse (juce::Component& c, juce::Point<float> p, juce::Point<float> down, bool dragged = false, int mods = juce::ModifierKeys::leftButtonModifier)
{
    const auto t = juce::Time::getCurrentTime();
    return { juce::Desktop::getInstance().getMainMouseSource(), p, juce::ModifierKeys (mods), 0.5f, 0, 0, 0, 0, &c, &c, t, down, t, 1, dragged };
}
void drag (juce::Component& c, juce::Point<float> a, juce::Point<float> b)
{
    c.mouseDown (mouse (c, a, a));
    for (int i = 1; i <= 6; ++i) c.mouseDrag (mouse (c, a + (b - a) * ((float) i / 6.0f), a, true));
    c.mouseUp (mouse (c, b, a, true));
}
juce::Image shot (juce::Component& c, float sc = 1.0f) { return c.createComponentSnapshot (c.getLocalBounds(), true, sc); }
double difference (const juce::Image& a, const juce::Image& b)
{
    double d = 0.0; int n = 0;
    for (int y = 0; y < juce::jmin (a.getHeight(), b.getHeight()); y += 2) for (int x = 0; x < juce::jmin (a.getWidth(), b.getWidth()); x += 2, ++n) d += std::abs (a.getPixelAt (x, y).getPerceivedBrightness() - b.getPixelAt (x, y).getPerceivedBrightness());
    return d / juce::jmax (1, n);
}
// every visible control inside its parent, and no two controls on top of each other
juce::StringArray layoutProblems (juce::Component& root)
{
    juce::StringArray out;
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
    {
        std::vector<juce::Component*> v;
        for (auto* ch : c.getChildren()) if (ch->isVisible() && ch->getWidth() > 0 && ch->getHeight() > 0) v.push_back (ch);
        auto name = [] (juce::Component* k) { auto n = k->getName(); if (n.isEmpty()) if (auto* b = dynamic_cast<juce::Button*> (k)) n = b->getButtonText(); return juce::String (typeid (*k).name()).retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz") + ":" + n; };
        for (size_t i = 0; i < v.size(); ++i)
        {
            auto* a = v[i];
            const bool control = dynamic_cast<juce::Slider*> (a) != nullptr || dynamic_cast<juce::Button*> (a) != nullptr || dynamic_cast<Segmented*> (a) != nullptr || dynamic_cast<juce::ComboBox*> (a) != nullptr || dynamic_cast<WaveView*> (a) != nullptr || dynamic_cast<FxAnim*> (a) != nullptr || dynamic_cast<FxWave*> (a) != nullptr;
            if (! control) { if (dynamic_cast<juce::ComboBox*> (a) == nullptr && dynamic_cast<juce::TextEditor*> (a) == nullptr) walk (*a); continue; }
            if (! c.getLocalBounds().expanded (1).contains (a->getBounds())) out.add (name (a) + " sticks out of " + name (&c) + " " + a->getBounds().toString() + " in " + c.getLocalBounds().toString());
            for (size_t j = i + 1; j < v.size(); ++j)
            {
                auto* b = v[j];
                if (dynamic_cast<juce::Slider*> (b) == nullptr && dynamic_cast<juce::Button*> (b) == nullptr && dynamic_cast<Segmented*> (b) == nullptr && dynamic_cast<juce::ComboBox*> (b) == nullptr && dynamic_cast<WaveView*> (b) == nullptr) continue;
                if (dynamic_cast<LinkButton*> (a) != nullptr || dynamic_cast<LinkButton*> (b) != nullptr) continue;   // (V19: the chain stands in the title line of the width, where nothing else is)
                if (a->getBounds().getIntersection (b->getBounds()).getWidth() > 2 && a->getBounds().getIntersection (b->getBounds()).getHeight() > 2) out.add (name (a) + " over " + name (b) + " in " + name (&c));
            }
        }
    };
    walk (root);
    return out;
}
void sineFile (const juce::File& f, double hz, double secs, bool wide = false)
{
    juce::AudioBuffer<float> b (2, (int) (44100 * secs));
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double t = i / 44100.0, e = std::exp (-t * 1.5) * juce::jmin (1.0, i / 40.0);
        b.setSample (0, i, (float) (0.8 * e * std::sin (juce::MathConstants<double>::twoPi * hz * t) + 0.35 * std::exp (-t * 90) * std::sin (juce::MathConstants<double>::twoPi * 900 * t)));
        b.setSample (1, i, wide ? (float) (0.6 * e * std::sin (juce::MathConstants<double>::twoPi * hz * 1.5 * t)) : b.getSample (0, i));
    }
    ss::writeWav (f, b, 44100.0, 24);
}
}
int v11UiTests()
{
    bad = 0;
    juce::ScopedJuceInitialiser_GUI gui; nightMode() = true;
    std::cout << "V11 window" << std::endl;
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("v11tests"); dir.createDirectory();
    const auto fa = dir.getChildFile ("Kick One.wav"), fb = dir.getChildFile ("Eight Oh Eight.wav");
    sineFile (fa, 62.0, 0.6); sineFile (fb, 41.0, 1.6, true);
    Win w (fa.getFullPathName(), fb.getFullPathName());
    auto& e = *w.e; auto& p = w.p;
    auto S = [&]() -> const ss::Settings& { return p.getSettings(); };
    auto sync = [&] { e.syncForTests(); pump (30); };

    // ---- every page, Simple and Advanced: nothing overlaps, nothing sticks out
    for (int adv = 0; adv < 2; ++adv)
        for (int t = 0; t < 4; ++t)
        {
            e.setSimple (adv == 0); e.showTab (t); sync();
            const auto pr = layoutProblems (e);
            const char* n[] { "Stitch", "Blend", "FX", "Instrument" };
            check (pr.isEmpty(), juce::String (n[t]) + (adv ? " (Advanced)" : "") + ": every control has its own place" + (pr.isEmpty() ? juce::String() : "\n          " + pr.joinIntoString ("\n          ")));
        }
    e.setSimple (true); e.showTab (0); sync();

    // ---- the bottom bar
    auto* bar = find<ExportBar> (e); auto* tune = find<InstrumentStrip> (e);
    check (std::abs (bar->leftFaderForTests().getValue() - S().balance) < 0.001 && bar->leftFaderForTests().getMinimum() == -1.0, "Balance starts at 50 / 50 (never -500)");
    { auto& f = bar->leftFaderForTests(); const auto t = f.track(); drag (f, { t.getCentreX(), t.getCentreY() }, { t.getX() + t.getWidth() * 0.25f, t.getCentreY() }); sync(); }
    check (std::abs (S().balance + 0.5f) < 0.02f, "dragging Balance's cap to a quarter: 75 / 25 (" + juce::String (S().balance, 2) + ")");
    { auto& f = bar->outputFaderForTests(); f.setValue (-6.0, juce::sendNotificationSync); sync(); check (std::abs (S().outputDb + 6.0f) < 0.01f, "Output follows its fader"); f.mouseDoubleClick (mouse (f, {}, {})); sync(); check (std::abs (S().outputDb + 0.8f) < 0.01f, "double-click: Output back to -0.8 dB"); }
    { auto& f = bar->outputFaderForTests(); f.startTyping(); f.typingBox()->setText ("-3.5"); f.finishTyping (true); sync(); check (std::abs (S().outputDb + 3.5f) < 0.01f, "a value can be typed into a fader"); }
    p.edit ([] (ss::Settings& s) { s.balance = 0.0f; s.outputDb = -0.8f; });
    check (S().level == 2, "the output stage starts on Off");
    e.showTab (3); sync(); tune->pitchForTests().onChange (0); sync();
    const float autoShift = p.getRenderedResult()->info.shiftA;
    tune->pitchForTests().onChange (1); sync();
    check (! S().percussive && ! S().keyAuto && std::abs (p.getRenderedResult()->info.shiftA) < 0.001f && std::abs (p.getRenderedResult()->info.shiftB) < 0.001f, "As loaded: no pitch is moved (Auto tuning moved A by " + juce::String (autoShift, 2) + " st)");
    check (tune->pitchForTests().getSelected() == 1 && ! tune->keyBoxForTests().isEnabled(), "As loaded is lit, the key is greyed out");
    tune->pitchForTests().onChange (0); sync(); check (S().keyAuto && ! S().percussive, "Auto again"); e.showTab (0); sync();

    // ---- the strips
    auto& pa = e.soundPanelForTests (0);
    { auto& f = pa.volumeFaderForTests(); f.setValue (-7.0, juce::sendNotificationSync); sync(); check (std::abs (S().volDbA + 7.0f) < 0.01f && std::abs (pa.volumeFaderForTests().getValue() + 7.0) < 0.01, "Sound A's fader is its volume"); f.setValue (0.0, juce::sendNotificationSync); }
    { const bool was = S().invA; pa.polarityForTests().onClick(); sync(); check (S().invA != was && pa.polarityForTests().flipped && pa.polarityForTests().litColour == soundColours().a, "polarity flips and lights in the sound's own colour"); pa.polarityForTests().onClick(); sync(); }
    check (pa.nameLabelForTests().getText() == "Kick One" && pa.nameLabelForTests().colour == soundColours().a, "the name, without .wav, in the sound's colour");

    // ---- width (Advanced)
    e.setSimple (false); sync();
    {
        auto side = [&] { const auto r = p.getRenderedResult(); double s = 0, m = 0; const int from = r->audio.getNumSamples() / 4; for (int i = from; i < r->audio.getNumSamples(); ++i) { const double l = r->audio.getSample (0, i), q = r->audio.getSample (1, i); s += (l - q) * (l - q); m += (l + q) * (l + q); } return std::sqrt (s / juce::jmax (1.0e-12, m)); };
        auto& pb = e.soundPanelForTests (1);
        // V12: one strip under the combined sound, its sliders move the cards' own controls
        std::vector<AdvancedStrip*> strips; findAll (e, strips); AdvancedStrip* strip = nullptr; for (auto* q : strips) if (q->isShowing()) strip = q; check (strips.size() == 2 && strip != nullptr, "Advanced: one strip under the combined sound");
        if (strip != nullptr)
        {
            strip->choose (0); strip->settleForTests(); juce::StringArray a; for (auto* n : { "Start", "Keep", "Fade", "Pitch", "Hit rise", "Hit ends", "Sense", "Width" }) if (auto* f = dynamic_cast<Fader*> (strip->controlForTests (n)); f != nullptr && f->isShowing()) a.add (n); check (a.size() == 8, "Sound A: " + a.joinIntoString (", "));
            auto* keep = dynamic_cast<Fader*> (strip->controlForTests ("Keep")); keep->setValue (60.0, juce::sendNotificationSync); sync(); { const double k = e.soundPanelForTests (0).keepKnobForTests().getValue(); check (std::abs (k - 60.0) < 8.0 && std::abs (keep->getValue() - k) < 0.05, "Keep moves the cut (asked for 60 ms, on the wave's nearest zero: " + juce::String (k, 1) + " ms)"); }
            strip->choose (1); strip->settleForTests(); check (strip->controlForTests ("Length") != nullptr && strip->controlForTests ("Keep") == nullptr, "Sound B has Length, not Keep"); check (e.soundPanelForTests (1).widthKnobForTests().isVisible() == false && strip->controlForTests ("Width")->isShowing(), "and its width");
            strip->choose (2); strip->settleForTests(); auto* low = dynamic_cast<Fader*> (strip->controlForTests ("Low end")); low->setValue (0.0, juce::sendNotificationSync); sync(); const int a0 = S().subFrom; low->setValue (1.0, juce::sendNotificationSync); sync(); const int b0 = S().subFrom; low->setValue (0.3, juce::sendNotificationSync); sync(); check (a0 == 0 && b0 == 1 && S().subFrom == 2 && std::abs (S().subMix - 0.3f) < 0.001f, "Low end: from A, from B, or both");
            auto* al = dynamic_cast<juce::Button*> (strip->controlForTests ("Align phase")); const bool was = S().phaseAlign; al->onClick(); sync(); check (S().phaseAlign != was, "Align phase is a switch"); al->onClick(); sync();
            const auto pr = [&] { juce::StringArray bad; auto* c = strip; for (int i = 0; i < c->getNumChildComponents(); ++i) for (int j = i + 1; j < c->getNumChildComponents(); ++j) { auto* x = c->getChildComponent (i); auto* y = c->getChildComponent (j); if (x->isVisible() && y->isVisible() && x->getBounds().intersects (y->getBounds())) bad.add (x->getName() + " / " + y->getName()); } return bad; }; check (pr().isEmpty(), "every control of the strip has its own place " + pr().joinIntoString (", ")); strip->choose (0); strip->settleForTests();
        }
        const double wide = side(); pb.widthKnobForTests().setValue (0.0, juce::sendNotificationSync); sync(); const double mono = side();
        check (wide > 0.05 && mono < 1.0e-4, "width at zero makes the 808 mono (sides " + juce::String (wide, 3) + " -> " + juce::String (mono, 5) + ")");
        pb.widthKnobForTests().setValue (2.0, juce::sendNotificationSync); sync(); check (side() > wide * 1.7, "width at 200 % doubles the sides");
        juce::ValueTree t = S().toTree(); ss::Settings back; back.fromTree (t); check (std::abs (back.widthB - 2.0f) < 0.001f, "the width is saved");
        pb.widthKnobForTests().setValue (1.0, juce::sendNotificationSync); sync();
    }
    e.setSimple (true); sync();

    // ---- START and LENGTH go as far as the loaded sound does (04:52: they stopped at one second)
    {
        const ss::Sound had = p.getSound (1); const int modeWas = S().mode; const bool autoWas = S().keyAuto; const float semisWas = S().semisB; ss::Sound longer; longer.sampleRate = 44100; const int n = (int) (44100 * 7.5); longer.audio.setSize (2, n); for (int i = 0; i < n; ++i) { const double t = i / 44100.0; const float v = (float) (0.6 * std::sin (6.2831853 * 110 * t) * std::exp (-t * 0.25)); longer.audio.setSample (0, i, v); longer.audio.setSample (1, i, v); } longer.name = "Seven and a half seconds"; longer.analysis = ss::analyse (longer.audio, longer.sampleRate);
        p.setSoundForTests (1, longer); p.edit ([] (ss::Settings& q) { q.mode = 1; q.blStartMsB = 0; q.blLenB = 0; q.keyAuto = false; q.semisB = 0; }); e.setSimple (false); e.showTab (1); sync(); sync(); std::vector<AdvancedStrip*> v; findAll (e, v); AdvancedStrip* strip = nullptr; for (auto* q : v) if (q->isShowing()) strip = q; check (strip != nullptr, "Blend, Advanced: the strip");
        if (strip != nullptr)
        {
            strip->choose (1); strip->settleForTests(); sync(); auto* start = dynamic_cast<Fader*> (strip->controlForTests ("Start")); auto* len = dynamic_cast<Fader*> (strip->controlForTests ("Length")); const double whole = (n - longer.analysis.onset) / 44100.0;
            check (std::abs (start->getMaximum() - (whole * 1000 - 20)) < 2, "Start reaches the end of the sound (" + juce::String (start->getMaximum(), 0) + " ms)"); check (std::abs (len->getMaximum() - whole) < 0.03 && std::abs (len->getValue() - len->getMaximum()) < 0.001, "Length too, and stands at all (" + juce::String (len->getMaximum(), 2) + " s)");
            auto total = [&] { const auto r = p.getRenderedResult(); return r->audio.getNumSamples() / r->sampleRate; }; const double all = total();
            start->setValue (4200.0, juce::sendNotificationSync); sync(); sync(); check (std::abs (S().blStartMsB - 4200.0f) < 1 && std::abs (len->getMaximum() - (whole - 4.2)) < 0.03, "Start at 4200 ms: what is left is " + juce::String (len->getMaximum(), 2) + " s"); check (S().blLenB == 0.0f, "and Length still means all of it");
            check (total() < all - 3.0, "the blend is shorter now (" + juce::String (all, 2) + " -> " + juce::String (total(), 2) + " s)"); start->setValue (0.0, juce::sendNotificationSync); sync(); sync(); len->setValue (5.5, juce::sendNotificationSync); sync(); check (std::abs (S().blLenB - 5.5f) < 0.011f, "Length can be 5.5 seconds"); len->setValue (len->getMaximum(), juce::sendNotificationSync); sync(); check (S().blLenB == 0.0f, "all the way right: all");
        }
        p.setSoundForTests (1, had); p.edit ([=] (ss::Settings& q) { q.mode = modeWas; q.blStartMsB = 0; q.blLenB = 0; q.keyAuto = autoWas; q.semisB = semisWas; }); e.showTab (0); e.setSimple (true); sync();
    }
    // ---- the settings: a box in front, every word does what it says
    {
        const auto keepS = soundColours(); const auto keepN = nightColours(); const auto keepP = currentColourPreset(); e.openSettingsForTests(); sync(); std::vector<SettingsOverlay*> so; findAll (e, so); check (so.size() == 1, "the settings open"); auto& st = *so.front();
        auto ev = [&] (juce::Point<float> at, juce::Point<float> down, bool pressed) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, pressed ? juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier) : juce::ModifierKeys(), 1, 0, 0, 0, 0, &st, &st, juce::Time(), down, juce::Time(), 1, at != down); };
        auto click = [&] (const juce::String& id) { const auto c = st.spotForTests (id).toFloat().getCentre(); if (c.isOrigin()) { check (false, "no " + id); return; } st.mouseMove (ev (c, c, false)); st.mouseDown (ev (c, c, true)); st.mouseUp (ev (c, c, false)); sync(); };
        click ("key:next"); const int k1 = S().keyNote; click ("key:back"); check (k1 == (S().keyNote + 1) % 12, "the key steps on and back"); click ("octave:2"); check (S().octave == 2, "Octave C2"); click ("octave:0"); click ("tuning:1"); check (S().wholeSemis, "whole semitones"); click ("tuning:0"); prefs().removeValue ("wholeSemis"); prefs().saveIfNeeded(); const bool z = S().snapZero; click (z ? "cuts:1" : "cuts:0"); check (S().snapZero != z, "cuts: snap or free"); click (z ? "cuts:0" : "cuts:1"); click ("note:1"); check (! p.gate.load(), "a note plays to the end"); click ("note:0"); check (p.gate.load(), "or while it is held");
        click ("new:1"); check (newSounds() == 1, "new sounds: as loaded"); click ("new:0"); check (newSounds() == 0, "new sounds: tuned to the key");
        click ("colour:1"); { const auto r = st.spotForTests ("bar:0").toFloat(); const juce::Point<float> a (r.getX() + r.getWidth() * 0.2f, r.getCentreY()), b (r.getX() + r.getWidth() * 0.35f, r.getCentreY()); st.mouseDown (ev (a, a, true)); st.mouseDrag (ev (b, a, true)); st.mouseUp (ev (b, a, false)); sync(); } check (soundColours().b != keepS.b && soundColours().a == keepS.a, "the slider changes Sound B's colour only"); click ("undo"); check (soundColours().b == keepS.b, "and the arrow brings it back");
        click ("random"); check (soundColours().a != keepS.a, "Randomize"); click ("tab:1"); check (st.spotsForTests().contains ("colour:6"), "Additional colours: seven of them"); click ("random"); check (! (nightColours() == keepN), "Randomize changes the page");
        { auto n = nightColours(); n[NightColours::text] = n[NightColours::background].brighter (0.05f); applyNight (n, false); click ("legible"); check (contrastOf (nightColours()[NightColours::text], nightColours()[NightColours::background]) >= 6.9f, "Make legible: the words can be read again"); }
        int bad = 0; juce::Random rr (3); for (int i = 0; i < 200; ++i) { const auto n = randomNight (rr); if (contrastOf (n[NightColours::text], n[NightColours::panels]) < 6.9f) ++bad; applyNight (n, false); const auto c = randomSounds (rr); for (auto q : { c.a, c.b, c.c }) if (contrastOf (q, n[NightColours::background]) < 3.9f) ++bad; } check (bad == 0, "200 random looks: all of them can be read (" + juce::String (bad) + " can't)");
        click ("preset:Sound Blend"); check (nightColours() == standardNight(), "a preset brings everything back"); { juce::StringArray over; const auto ids = st.spotsForTests(); for (int i = 0; i < ids.size(); ++i) for (int j = i + 1; j < ids.size(); ++j) { const auto a = st.spotForTests (ids[i]).reduced (7, 1), b = st.spotForTests (ids[j]).reduced (7, 1); if (a.intersects (b)) over.add (ids[i] + " / " + ids[j]); if (! st.frame().toNearestInt().contains (a)) over.add (ids[i] + " is outside"); } check (over.isEmpty(), "everything has its own place " + over.joinIntoString (", ")); }
        click ("done"); pump(); so.clear(); findAll (e, so); check (so.empty(), "Done closes them"); applyColours (keepS, keepP); applyNight (keepN); sync();
    }

    // ---- Blend: Mix in the bar
    e.showTab (1); sync();
    check (bar->leftFaderForTests().getName() == "MIX" && bar->leftFaderForTests().getMinimum() == 0.0 && std::abs (bar->leftFaderForTests().getValue() - S().ringMix) < 0.001, "Blend: the same fader is Mix");
    bar->leftFaderForTests().setValue (0.3, juce::sendNotificationSync); sync(); check (std::abs (S().ringMix - 0.3f) < 0.001f && std::abs (S().balance) < 0.001f, "Mix moves the mix, not the balance");
    e.showTab (0); sync(); check (bar->leftFaderForTests().getName() == "BALANCE" && std::abs (bar->leftFaderForTests().getValue()) < 0.001, "back on Stitch: Balance, untouched");

    // ---- Instrument: the movable release, the envelope on the waveform, Off / Slide / MPE
    e.showTab (3); sync();
    {
        std::vector<SoundPanel*> ps; findAll (e, ps); SoundPanel* ib = nullptr;
        for (auto* q : ps) if (q->instrument && q->soundIndex() == 1) ib = q;
        auto& wv = ib->waveView();
        check (wv.envelope.size() == 5 && wv.envelope[4].draggable && wv.envelope[4].label == "R", "the release has its own point to drag");
        const double before = p.getRenderedResult()->info.lengthS;
        const float W2 = (float) wv.getWidth(), H = (float) wv.getHeight();
        drag (wv, wv.handleForTests (4), { W2 * 0.5f, H - 40.0f }); sync();
        const auto env = S().stEnvB; const double after = p.getRenderedResult()->info.lengthS;
        check (env.len > 100.0f && after < before * 0.75, "dragging R to the middle ends the 808 there (" + juce::String (before, 2) + " s -> " + juce::String (after, 2) + " s)");
        check (wv.ghost != nullptr, "the waveform shows the envelope, the untouched sound faint behind it");
        ib->releaseFaderForTests().setValue (300.0, juce::sendNotificationSync); sync();
        check (std::abs (S().stEnvB.r - 300.0f) < 0.5f, "the release fader sets how long it fades");
        ss::Settings back; back.fromTree (S().toTree()); check (std::abs (back.stEnvB.len - S().stEnvB.len) < 0.01f, "the new end is saved");
const float len1 = S().stEnvB.len;
        drag (wv, wv.handleForTests (4), { W2 + 30.0f, H - 32.0f }); sync(); check (len1 > 0.0f && S().stEnvB.len == 0.0f, "dragged all the way right: the whole sound again");
        p.edit ([] (ss::Settings& s) { s.stEnvB = { 0.0f, 0.0f, 1.0f, 0.0f }; });
        auto* st = find<InstrumentStrip> (e);
        // V12: voices, MPE, Cut / Play out, the envelope as a drawing
        check (! S().mpe && ! S().slide808, "MPE is off, and the slides are gone"); st->mpeForTests().onClick(); sync(); check (S().mpe, "a click turns MPE on"); st->mpeForTests().onClick(); sync(); check (! S().mpe, "another one off");
        check (S().playOut && st->afterForTests().getSelected() == 1, "Play out is on"); st->afterForTests().onChange (0); sync(); check (! S().playOut, "Cut"); st->afterForTests().onChange (1); sync();
        { auto& vp = st->voicePickForTests(); for (int k = 0; k < 3; ++k) { vp.mouseDown (mouse (vp, { k == 0 ? 20.0f : k == 1 ? 90.0f : 170.0f, 20 }, { k == 0 ? 20.0f : k == 1 ? 90.0f : 170.0f, 20 })); sync(); check (S().voiceMode == k, juce::String (k == 0 ? "Poly" : k == 1 ? "Mono" : "Legato") + " by clicking its drawing"); } vp.mouseDown (mouse (vp, { 20, 20 }, { 20, 20 })); sync(); }
        {
            auto& ev = st->envelopeForTests(); auto pull = [&] (int k, float dx, float dy) { const auto q = st->envelopePointForTests (k); drag (ev, q, { q.x + dx, q.y + dy }); sync(); };
            pull (1, 22, 0); check (S().amp.a > 5.0f, "dragging the first point: a slower attack (" + juce::String (S().amp.a, 1) + " ms)"); pull (3, 0, 24); check (S().amp.s < 0.85f && S().amp.s > 0.3f, "the third down: a lower sustain (" + juce::String (S().amp.s, 2) + ")"); pull (2, 26, 0); check (S().amp.d > 30.0f, "the second: a longer decay (" + juce::String (S().amp.d, 0) + " ms)"); const float r0 = S().amp.r; pull (4, 20, 0); check (S().amp.r > r0 * 1.5f, "the last: a longer release (" + juce::String (S().amp.r, 0) + " ms)");
            check (std::abs (st->valueForTests (3).getValue() - S().amp.r) < 0.6, "the values beside it follow"); auto& fa_ = st->valueForTests (0); fa_.startTyping(); fa_.typingBox()->setText ("12"); fa_.finishTyping (true); sync(); check (std::abs (S().amp.a - 12.0f) < 0.05f, "a value can be typed");
            for (int k : { 1, 2, 4 }) ev.mouseDoubleClick (mouse (ev, st->envelopePointForTests (k), st->envelopePointForTests (k))); sync(); check (S().amp.a < 0.01f && S().amp.d < 0.01f && S().amp.s > 0.99f && std::abs (S().amp.r - 30.0f) < 0.1f, "double-clicks: back to how it was");
        }
    }

    // ---- the effects page
    e.showTab (2); sync();
    {
        auto* page = find<EffectsPage> (e);
        double worst = 0.0; juce::String worstName;
        for (const auto& info : ss::effectList())
        {
            p.edit ([&] (ss::Settings& s) { s.chainB.effects.clear(); s.chainB.effects.push_back (ss::createEffect (info.name)); });
            sync(); page->select (1, 0); pump (20);
            auto& c = page->cardForTests(); c.waveForTests().waitForTests();
            const auto pr = layoutProblems (c);
            auto& an = c.animForTests();
            const bool special = info.name.startsWith ("Splitter") || info.name == "EQ" || info.name == "Waveshaper" || info.name == "Multiband" || info.name == "Utility";
            bool moves = true;
            if (! special)
            {
                an.steppedForTests = true; for (int k = 0; k < 6; ++k) an.advance (0.05); an.phaseForTests = 0.1; const auto i1 = shot (an); for (int k = 0; k < (info.name == "Filter" ? 60 : 4); ++k) an.advance (0.05);   // (the Filter's clouds drift slowly, as he chose them: 3 s)
                an.phaseForTests = 0.21; const auto i2 = shot (an);
                moves = an.isShowing() && difference (i1, i2) > 0.0005;
                const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int k = 0; k < 5; ++k) { an.phaseForTests = 0.1 * k; an.advance (0.04); shot (an, 2.0f); }
                const double ms = (juce::Time::getMillisecondCounterHiRes() - t0) / 5.0; if (ms > worst) { worst = ms; worstName = info.name; }
                std::cout << "        " << info.name << ": a frame draws in " << juce::String (ms, 1) << " ms" << std::endl;
                an.phaseForTests = -1.0; an.steppedForTests = false;
            }
            check (pr.isEmpty() && moves && (special || an.isVisible()), info.name + ": its editor is in order" + (special ? "" : " and its animation moves") + (pr.isEmpty() ? juce::String() : "  " + pr.joinIntoString (", ")));
        }
        check (worst < 45.0, "no animation is too heavy (the slowest, " + worstName + ", " + juce::String (worst, 1) + " ms at twice the size)");
        // the Bode's blur
        p.edit ([] (ss::Settings& s) { s.chainB.effects.clear(); s.chainB.effects.push_back (ss::createEffect ("Bode")); }); sync(); page->select (1, 0); pump (20);
        auto& c = page->cardForTests(); auto* blur = c.knobForTests ("BLUR");
        check (blur != nullptr && blur->leading, "the Bode's BLUR comes first");
        blur->setValue (0.9, juce::sendNotificationSync); sync(); check (std::abs (S().chainB.effects[0]->params[3].value - 0.9f) < 0.01f, "turning it blurs the sound");
        const auto a1 = shot (c.waveForTests()); blur->setValue (0.1, juce::sendNotificationSync); c.waveForTests().waitForTests(); check (difference (a1, shot (c.waveForTests())) > 0.0005, "and the waveform box shows it straight away");
        // drawing the waveshaper's curve
        p.edit ([] (ss::Settings& s) { s.chainB.effects.clear(); s.chainB.effects.push_back (ss::createEffect ("Waveshaper")); }); sync(); page->select (1, 0); pump (20);
        auto& ws = static_cast<ss::WaveshaperEffect&> (*S().chainB.effects[0]); auto& sv = c.shaperForTests(); sv.snap = false; auto curveAt = [&] (float x) { return ss::WaveshaperEffect::along (ws.nodesNow(), x); }; const auto n0 = ws.nodesNow().size(); const auto at = sv.toScreen (0.3f, curveAt (0.3f)); sv.mouseDoubleClick (mouse (sv, at, at)); sync(); check (ws.nodesNow().size() == n0 + 1, "a double-click on the waveshaper's line adds a point");
        drag (sv, at, sv.toScreen (0.3f, -0.4f)); sync(); check (std::abs (curveAt (0.3f) + 0.4f) < 0.05f, "and dragging it bends the curve (" + juce::String (curveAt (0.3f), 2) + ")");
        c.shapeForTests().setSelected (0, true); sync(); { const auto q = sv.toScreen (0.3f, 0.3f); sv.mouseDoubleClick (mouse (sv, q, q)); drag (sv, q, sv.toScreen (0.3f, 0.9f)); sync(); } auto& w2 = static_cast<ss::WaveshaperEffect&> (*S().chainB.effects[0]); check (! w2.from.empty() && std::abs (ss::WaveshaperEffect::along (w2.from, 0.3f) - 0.9f) < 0.05f && std::abs (ss::WaveshaperEffect::along (w2.nodesNow(), 0.3f) + 0.4f) < 0.05f, "Shape A is drawn on its own, Shape B stays as it was"); c.shapeForTests().setSelected (1, true);
        // undo, on / off, leaving the page
        c.waveForTests().waitForTests();
        p.edit ([] (ss::Settings& s) { s.chainB.effects.clear(); }); sync(); check (! c.isVisible(), "no effect: no editor");
    }
    e.showTab (0); sync();

    // ---- the top bar: the chosen tab's icon keeps moving, its word is lit, nothing glows behind it
    {
        std::vector<NightButton*> nb; findAll (e, nb); NightButton* st = nullptr; NightButton* fxb = nullptr;
        for (auto* b : nb) { if (b->getButtonText() == "Stitch") st = b; if (b->getButtonText() == "FX") fxb = b; }
        const auto a = shot (*st, 2.0f); juce::Thread::sleep (400); const auto b = shot (*st, 2.0f);
        check (st->selected && difference (a, b) > 0.0005, "the chosen tab's icon keeps moving");
        const auto c = shot (*fxb, 2.0f); juce::Thread::sleep (300); check (difference (c, shot (*fxb, 2.0f)) < 0.0001, "the others are still");
        const auto whole = shot (e, 1.0f); const auto r = e.getLocalArea (st, st->getLocalBounds());
        float glow = 0.0f; for (int x = r.getX(); x < r.getRight(); x += 3) glow = juce::jmax (glow, whole.getPixelAt (x, r.getY() - 4).getBrightness());
        check (glow < 0.06f, "no light behind it");
        e.showTab (2); pump (30); check (fxb->selected && ! st->selected, "FX is chosen"); e.showTab (0);
    }
    // ---- the filter's types, and the Utility's words
    {
        e.showTab (2); p.edit ([] (ss::Settings& st) { st.chainC.effects.clear(); st.chainC.effects.push_back (ss::createEffect ("Filter")); st.chainC.effects.push_back (ss::createEffect ("Utility")); st.chainC.effects.push_back (ss::createEffect ("Bode")); }); sync();
        auto* page = find<EffectsPage> (e); page->select (2, 0); sync(); auto& c = page->cardForTests();
        const auto& ts = ss::filters::types(); int diff = 0, bell = 0; for (int k = 0; k < (int) ts.size(); ++k) { if (ts[(size_t) k].name == "Diffuser") diff = k; if (ts[(size_t) k].name == "Bell 12") bell = k; }
        check (c.modeForTests().getRootMenu()->getNumItems() == 7, "the filter's menu has its seven groups");
        check (c.knobForTests ("SHAPE") == nullptr && c.knobForTests ("MIX") != nullptr, "a plain low pass: cutoff, res, drive and mix");
        c.modeForTests().setSelectedId (diff + 1, juce::sendNotificationSync); sync();
        auto* stages = c.knobForTests ("STAGES");
        check (S().chainC.effects[0]->mode == diff && stages != nullptr && stages->isVisible() && c.modeForTests().getText() == "Diffuser", "choosing Diffuser: STAGES appears");
        if (stages != nullptr) { stages->setValue (1.0, juce::sendNotificationSync); sync(); check (stages->format (1.0) == "63" && S().chainC.effects[0]->p (3) > 0.99f, "STAGES goes to 63"); }
        { auto& an = c.animForTests(); an.steppedForTests = true; for (int k = 0; k < 40; ++k) an.advance (0.05); } const auto many = shot (c.animForTests()); stages = c.knobForTests ("STAGES"); if (stages) stages->setValue (0.1, juce::sendNotificationSync); sync(); for (int k = 0; k < 40; ++k) c.animForTests().advance (0.05);
        check (difference (many, shot (c.animForTests())) > 0.002, "its picture follows STAGES");
        c.modeForTests().setSelectedId (bell + 1, juce::sendNotificationSync); sync();
        check (c.knobForTests ("BOOST") != nullptr && c.knobForTests ("STAGES") == nullptr && c.knobForTests ("BOOST")->format (0.75).startsWith ("+9"), "a bell: the same knob is BOOST, +9 dB");
        check (layoutProblems (c).isEmpty(), "the filter's editor: every control has its own place");
        page->select (2, 1); sync();
        if (auto* fl = c.flipForTests (0)) { check (fl->isShowing() && S().chainC.effects[1]->p (7) < 0.5f, "Utility: Left is there, as it is"); const juce::Point<float> m = fl->getLocalBounds().toFloat().getCentre(); juce::ignoreUnused (m); dynamic_cast<juce::Button*> (fl)->onClick(); sync(); check (S().chainC.effects[1]->p (7) > 0.5f, "a click turns the left side over"); if (auto* again = c.flipForTests (0)) dynamic_cast<juce::Button*> (again)->onClick(); sync(); check (S().chainC.effects[1]->p (7) < 0.5f, "another click turns it back"); } else check (false, "Utility: Left is there");
        { const auto pr = layoutProblems (c); check (pr.isEmpty(), "the Utility's editor: every control has its own place" + (pr.isEmpty() ? juce::String() : "\n          " + pr.joinIntoString ("\n          "))); }
        page->select (2, 2); sync(); auto* shift = c.knobForTests ("SHIFT"); check (shift != nullptr && std::abs (shift->getValue() - 0.5) < 0.001, "the Bode's SHIFT stands in the middle at 0 Hz");
        if (shift != nullptr) { shift->setValue (0.75, juce::sendNotificationSync); sync(); check (std::abs (S().chainC.effects[2]->p (0) - 62.5f) < 0.5f, "half way to the right is a gentle +62.5 Hz"); }
        { const auto pr = layoutProblems (c); check (pr.isEmpty(), "the Bode's editor: every control has its own place" + (pr.isEmpty() ? juce::String() : "\n          " + pr.joinIntoString ("\n          "))); }
        p.edit ([] (ss::Settings& st) { st.chainC.effects.clear(); }); sync();
    }
    // ---- V12: moving and replacing effects, the Distortion's menu, note values, bands
    {
        auto fill = [&] (ss::Settings& st) { st.chainC.effects.clear(); for (auto n : { "EQ", "Distortion", "Delay", "Reverb" }) st.chainC.effects.push_back (ss::createEffect (n)); }; p.edit (fill); sync(); e.showTab (2); auto* page = find<EffectsPage> (e); page->select (2, 1); sync(); auto& cv = page->chainForTests (2);
        auto names = [&] { juce::String r; for (auto& f : S().chainC.effects) r << f->type << " "; return r; }; for (int i = 0; i < 30; ++i) { cv.dragTo (0, 82.0f); cv.stepRows(); } check (cv.landing() == 2 && cv.rowBounds (1).getY() == 0 && cv.rowBounds (3).getY() > cv.rowBounds (2).getY() + 60, "while an effect is dragged the others make room"); cv.drop(); int k = 0; while (cv.stepRows() && ++k < 200) {} sync();
        check (names() == "Distortion Delay EQ Reverb " && k < 40, "let go: it is there (" + names() + ")"); check (page->cardForTests().isVisible() && cv.selected == 0, "the effect that was open stays open");
        auto m = cv.menuFor (1); juce::StringArray w; for (juce::PopupMenu::MenuItemIterator it (m); it.next();) if (it.getItem().text.isNotEmpty()) w.add (it.getItem().text); check (w.joinIntoString (", ") == "Replace, Duplicate, Copy, Paste, Copy to, Move up, Move down, Remove this effect, Reset effects", "right-click: " + w.joinIntoString (", "));
        int ph = 0; for (int i = 0; i < (int) ss::effectList().size(); ++i) if (ss::effectList()[(size_t) i].name == "Phaser") ph = i; cv.menuPicked (1, 100 + ph); sync(); check (names() == "Distortion Phaser EQ Reverb ", "Replace: " + names()); cv.menuPicked (0, 1); sync(); check (names() == "Distortion Distortion Phaser EQ Reverb ", "Duplicate"); cv.menuPicked (0, 4); sync(); cv.menuPicked (1, 2); sync(); check (names() == "Phaser Distortion EQ Reverb ", "Remove, Move up"); while (cv.stepRows()) {}
        page->select (2, 1); sync(); auto& c = page->cardForTests(); auto& line = c.modeLineForTests(); check (line.isVisible() && line.all().size() == 16 && ! c.modeForTests().isVisible(), "the Distortion's 16 modes are on the line over its picture"); { struct Arrow { ModeLine& l; void onStep (int by) { l.turn (by); } } l { line }, r { line }; r.onStep (1); r.onStep (1); sync(); check (S().chainC.effects[1]->mode == 2 && c.modeForTests().getText() == "Hard Clip", "the right arrow steps on: " + c.modeForTests().getText()); for (int q = 0; q < 3; ++q) l.onStep (-1); sync(); check (S().chainC.effects[1]->mode == 15, "the left arrow steps back, and round the end"); }
        c.modeForTests().setSelectedId (9, juce::sendNotificationSync); sync(); check (S().chainC.effects[1]->mode == 8, "choosing Downsample"); check (! c.knobForTests ("STACK")->isVisible(), "no STACK there"); c.modeForTests().setSelectedId (15, juce::sendNotificationSync); sync(); check (S().chainC.effects[1]->mode == 14 && c.knobForTests ("STACK")->isVisible() && layoutProblems (c).isEmpty(), "Overdrive has STACK, and every knob its own place"); c.knobForTests ("STACK")->setValue (1.0, juce::sendNotificationSync); sync(); check (std::abs (S().chainC.effects[1]->p (3) - 16.0f) < 0.01f && c.knobForTests ("STACK")->format (1.0) == "16", "STACK goes to 16");
        page->select (2, 3); sync(); { auto& rv = *p.editSettings().chainC.effects[3]; rv.mode = 3; } p.settingsChanged(); sync(); page->select (2, 3); sync(); auto* rate = c.knobForTests ("RATE"); check (rate != nullptr && rate->onCaret != nullptr, "Space: Rate has the caret for the note values"); check ((c.knobForTests ("DECAY") == nullptr || ! c.knobForTests ("DECAY")->isVisible()) && c.knobForTests ("FEEDBACK") != nullptr && c.knobForTests ("FEEDBACK")->isVisible(), "Space has Feedback in place of Decay"); { auto* fz = c.toggleForTests ("Freeze"); check (fz != nullptr && ! fz->isVisible(), "and no Freeze"); } check (layoutProblems (c).isEmpty(), "the reverb's editor: every control has its own place");
        p.edit ([] (ss::Settings& st) { st.chainC.effects.clear(); st.chainC.effects.push_back (ss::createEffect ("Splitter L/M/H")); auto& sp = static_cast<ss::SplitterEffect&> (*st.chainC.effects[0]); sp.bandChains[1].effects.push_back (ss::createEffect ("Distortion")); }); sync(); page->select (2, 0); sync(); c.openPopForTests (1, 0); pump (30); check (c.popForTests() != nullptr && c.popForTests()->isShowing(), "an effect in a band opens in front of the crossover"); if (c.popForTests() != nullptr) { const auto pr = layoutProblems (*c.popForTests()); check (pr.isEmpty(), "and everything in it has its own place " + pr.joinIntoString (", ")); }
        p.edit ([] (ss::Settings& st) { st.chainC.effects.clear(); }); sync();
    }
    dir.deleteRecursively();
    return bad;
}
