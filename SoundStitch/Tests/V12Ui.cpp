// V12's pages: the real window, photographed (--v12shots outDir what), how long the pictures take, and tests of what is new on them.
#include "../Source/PluginEditor.h"
#include <iostream>
#include <map>
using namespace ss::ui;
namespace
{
template <class T> void findAll (juce::Component& c, std::vector<T*>& out) { for (auto* ch : c.getChildren()) { if (auto* t = dynamic_cast<T*> (ch)) out.push_back (t); findAll (*ch, out); } }
template <class T> T* find (juce::Component& c) { std::vector<T*> v; findAll (c, v); return v.empty() ? nullptr : v.front(); }
void pump (int ms = 60) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
void savePng (const juce::Image& im, const juce::File& f) { f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); std::cout << "  " << f.getFileName() << "  " << im.getWidth() << "x" << im.getHeight() << std::endl; }
struct Win
{
    SoundStitchProcessor p; std::unique_ptr<juce::AudioProcessorEditor> ed; SoundStitchEditor* e = nullptr;
    Win (const juce::String& a, const juce::String& b, bool simple = true)
    {
        juce::String err; if (juce::File (a).existsAsFile()) p.loadSound (0, juce::File (a), err); else p.setSoundForTests (0, made (0)); if (juce::File (b).existsAsFile()) p.loadSound (1, juce::File (b), err); else p.setSoundForTests (1, made (1));
        p.prepareToPlay (44100.0, 512); p.renderNow(); ed.reset (p.createEditor()); e = dynamic_cast<SoundStitchEditor*> (ed.get()); ed->setVisible (true); ed->addToDesktop (0); e->setUiScale (1.0f); e->setSimple (simple); setLook (4);
        soundColours().a = juce::Colour (0xffe4574e); soundColours().b = juce::Colour (0xff5fb3d9); soundColours().c = juce::Colour (0xffb466e0); e->lookChangedForTests(); pump(); e->syncForTests(); pump();
    }
    static ss::Sound made (int which) { ss::Sound s; const double sr = 44100; const int n = (int) (sr * (which ? 1.7 : 0.35)); s.audio.setSize (2, n); juce::Random r (9); for (int i = 0; i < n; ++i) { const double t = i / sr, f = which ? 55 : 48 + 160 * std::exp (-t * 40); static double ph = 0; if (i == 0) ph = 0; ph += f / sr; const float v = (float) ((which ? 0.8 * std::exp (-t * 1.6) : 0.9 * std::exp (-t * 14)) * std::sin (ph * juce::MathConstants<double>::twoPi) + (which ? 0.02 : 0.25 * std::exp (-t * 120)) * (r.nextDouble() * 2 - 1)); s.audio.setSample (0, i, v); s.audio.setSample (1, i, v); } s.sampleRate = sr; s.name = which ? "body.wav" : "hit.wav"; s.analysis = ss::analyse (s.audio, sr); return s; }
    juce::Image shot (float sc = 2.0f) { return ed->createComponentSnapshot (ed->getLocalBounds(), true, sc); }
    void save (const juce::File& f, float sc = 2.0f) { savePng (shot (sc), f); }
    EffectsPage& page() { return *find<EffectsPage> (*e); }
    ss::Effect& add (int c, const juce::String& n) { auto& s = p.editSettings(); auto& ch = c == 0 ? s.chainA : c == 1 ? s.chainB : s.chainC; ch.effects.push_back (ss::createEffect (n)); return *ch.effects.back(); }
    void sync() { p.settingsChanged(); e->syncForTests(); pump(); }
};
const char* sA = "/tmp/mocksnd/F1LTHY LUKRATIVE KICK AVALANCHE.wav"; const char* sB = "/tmp/mocksnd/808 - Spinz 2020.wav";
void live (EffectCard& c, double secs) { auto& a = c.animForTests(); a.steppedForTests = true; for (int i = 0; i < (int) (secs * 30); ++i) a.advance (1.0 / 30.0); a.repaint(); }
}
int v12Shots (const juce::String& outDir, const juce::String& what)
{
    juce::ScopedJuceInitialiser_GUI gui; nightMode() = true; juce::File dir (outDir); auto on = [&] (const char* w) { return what == "all" || what == w; };
    if (on ("tabs")) { { Win w (sA, sB); w.save (dir.getChildFile ("Stitch.png")); w.e->showTab (3); pump(); w.save (dir.getChildFile ("Instrument.png")); } { Win w ("/tmp/mocksnd/808 - SKYCORE EXODiA.wav", sB); w.p.edit ([] (ss::Settings& s) { s.mode = 1; }); w.e->showTab (1); pump(); w.e->syncForTests(); pump(); w.save (dir.getChildFile ("Blend.png")); } }
    if (on ("fx") || on ("each"))
    {
        Win w (sA, sB); w.add (0, "Distortion").params[0].value = 0.7f; w.add (0, "Clipper"); w.add (1, "Filter"); w.add (1, "Chorus"); w.add (2, "EQ"); w.add (2, "Splitter L/M/H"); w.add (2, "Reverb"); w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); pg.select (0, 0); live (pg.cardForTests(), 2); pg.cardForTests().waveForTests().waitForTests(); w.save (dir.getChildFile ("FX.png"));
        if (on ("each")) for (auto& info : ss::effectList())
        {
            w.p.edit ([&] (ss::Settings& s) { s.chainC.effects.clear(); s.chainC.effects.push_back (ss::createEffect (info.name)); }); w.sync(); pg.select (2, 0); pump (60); auto& c = pg.cardForTests(); live (c, 1.7); c.waveForTests().waitForTests(); for (auto* v : std::initializer_list<LiveView*> { &c.bandsForTests(), &c.splitForTests(), &c.eqForTests(), &c.shaperForTests() }) for (int i = 0; i < 40; ++i) v->tick (0.033);
            savePng (pg.createComponentSnapshot (pg.getLocalBounds().removeFromBottom (c.wantsRoom() ? 480 : 316), true, 1.5f), dir.getChildFile ("each/" + info.name.replaceCharacters ("/", "-") + ".png"));
        }
    }
    if (on ("split"))
    {
        Win w (sA, sB); auto& sp = static_cast<ss::SplitterEffect&> (w.add (2, "Splitter L/M/H")); sp.bandChains[0].effects.push_back (ss::createEffect ("Compressor")); sp.bandChains[1].effects.push_back (ss::createEffect ("Distortion")); sp.bandChains[1].effects.push_back (ss::createEffect ("Chorus")); sp.bandChains[2].effects.push_back (ss::createEffect ("Reverb")); w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); pg.select (2, 0); pump(); auto& c = pg.cardForTests(); for (int i = 0; i < 60; ++i) c.splitForTests().tick (0.033); w.save (dir.getChildFile ("Splitter.png"));
        c.openPopForTests (1, 0); pump(); live (*c.popForTests(), 2); w.save (dir.getChildFile ("Splitter - an effect open.png"));
    }
    if (on ("drag"))
    {
        Win w (sA, sB); for (auto n : { "EQ", "Distortion", "Delay", "Reverb" }) w.add (2, n); w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); pg.select (2, 1); pump(); auto& cv = pg.chainForTests (2); const auto area = pg.getLocalArea (&cv, cv.getLocalBounds().withHeight (210)).expanded (20, 46).withTrimmedBottom (46); juce::Image sheet (juce::Image::RGB, area.getWidth() * 2, area.getHeight() * 4, true); juce::Graphics g (sheet); int k = 0;
        auto snap = [&] { g.drawImageAt (pg.createComponentSnapshot (area, true, 1.0f), (k % 2) * area.getWidth(), (k / 2) * area.getHeight()); ++k; }; snap(); for (int i = 0; i < 10; ++i) { cv.dragTo (0, 0); cv.stepRows(); } snap(); for (int i = 0; i < 12; ++i) { cv.dragTo (0, 62.0f * (float) i / 11.0f); cv.stepRows(); } snap(); for (int i = 0; i < 20; ++i) { cv.dragTo (0, 62.0f + 40.0f * (float) juce::jmin (i, 10) / 10.0f); cv.stepRows(); } snap(); cv.drop(); for (int i = 0; i < 6; ++i) cv.stepRows(); snap(); for (int i = 0; i < 40; ++i) cv.stepRows(); snap();
        int del = 0; for (int i = 0; i < (int) ss::effectList().size(); ++i) if (ss::effectList()[(size_t) i].name == "Phaser") del = i; cv.menuPicked (1, 100 + del); snap(); for (int i = 0; i < 40; ++i) cv.stepRows(); snap(); savePng (sheet, dir.getChildFile ("Dragging.png"));
    }
    if (on ("dist"))
    {
        Win w (sA, sB); w.add (2, "Distortion"); w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); const int H = 316; juce::Image sheet (juce::Image::RGB, 1404 * 2 / 2 * 2, H * 8, true); juce::Graphics g (sheet);
        for (int m = 0; m < 16; ++m) { w.p.edit ([m] (ss::Settings& s) { auto& f = *s.chainC.effects[0]; f.mode = m; f.params[0].value = m == 5 || m == 6 ? 0.25f : 0.7f; f.params[3].value = 6; }); w.sync(); pg.select (2, 0); pump (40); auto& c = pg.cardForTests(); live (c, 2.2); c.waveForTests().waitForTests(); g.drawImageAt (pg.createComponentSnapshot (pg.getLocalBounds().removeFromBottom (H), true, 1.0f), (m % 2) * 1404, (m / 2) * H); } savePng (sheet, dir.getChildFile ("Distortion modes.png"));
    }
    if (what == "ab") for (int k = 0; k < 3; ++k)
    {
        Win w (sA, sB); w.add (1, "Filter"); w.add (2, "Waveshaper"); w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); pg.select (2, 0); pump(); auto& c = pg.cardForTests(); w.p.edit ([&] (ss::Settings& s) { auto& f = static_cast<ss::WaveshaperEffect&> (*s.chainC.effects[0]); f.setShape (true, ss::WaveshaperEffect::startShape (0)); f.setShape (false, { { -1, -1, 0 }, { -0.62f, 0.1f, 0.3f }, { -0.3f, -0.75f, 0 }, { 0, 0, 0 }, { 0.3f, 0.75f, 0.3f }, { 0.62f, -0.1f, 0 }, { 1, 1, 0 } }); f.params[0].value = k == 2 ? 1.0f : 0.4f; }); w.sync(); pg.select (2, 0); c.shapeForTests().setSelected (k == 0 ? 0 : 1, true); pump(); c.waveForTests().waitForTests(); w.save (dir.getChildFile ("Two shapes " + juce::String (k) + ".png"));
    }
    if (on ("space")) for (int m = 0; m < 4; ++m)
    {
        Win w (sA, sB); w.add (0, "Distortion").mode = 1; w.add (1, "Filter"); w.add (2, "EQ"); w.add (2, "Chorus"); auto& rv = w.add (2, "Reverb"); rv.mode = m; if (m == 3) { rv.params[0].value = 0.75f; rv.params[2].value = 0.6f; rv.params[3].value = 250.0f; } w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); pg.select (2, 2); live (pg.cardForTests(), 3.1); pg.cardForTests().waveForTests().waitForTests(); w.save (dir.getChildFile ("Reverb " + rv.modes[m] + ".png"));
    }
    if (on ("times"))   // how long one picture takes, at the size it has on the page and twice the pixels
    {
        for (auto& info : ss::effectList()) { auto fx = ss::createEffect (info.name); for (int m = 0; m < juce::jlimit (1, 16, fx->modes.size()); ++m) { fx->mode = m; if (! fxart::isLive (*fx)) continue; if (info.name == "Reverb") fx->params[0].value = 0.95f; fxart::Live l; l.v = fxart::liveValues (*fx); l.mode = m; l.T = 3; l.age[0] = 0.2; juce::Image im (juce::Image::RGB, 890, 512, true); double best = 1e9; for (int k = 0; k < 5; ++k) { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2)); const double t = juce::Time::getMillisecondCounterHiRes(); fxart::drawLive (g, { 0, 0, 445, 256 }, info.name, juce::Colour (0xffb466e0), l); best = juce::jmin (best, juce::Time::getMillisecondCounterHiRes() - t); l.T += 0.1; } std::cout << "  " << info.name << " " << fx->modes[m] << ": " << juce::String (best, 1) << " ms" << std::endl; } }
    }
    return 0;
}
