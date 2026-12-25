// V12's pages: the real window, photographed (--v12shots outDir what), how long the pictures take, and tests of what is new on them.
#include "../Source/PluginEditor.h"
#include <iostream>
#include <map>
namespace ss::ui { void tryFontForTests (const juce::File&, const juce::File&, const juce::File&, float); }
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
constexpr bool showPress = false;     // (a white circle under the mouse in the films: he took it for part of the plugin)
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
    if (on ("menus"))   // every window and menu that isn't one of the four pages
    {
        auto pic = [&] (juce::LookAndFeel& l, const juce::PopupMenu& m, int w, int lit, const char* n) { savePng (menuPicture (l, m, w, 2.0f, lit), dir.getChildFile (n)); };
        { Win w (sA, sB, false); w.save (dir.getChildFile ("1 Stitch - Advanced.png"), 2.0f); w.e->showTab (1); w.p.edit ([] (ss::Settings& s) { s.mode = 1; }); pump(); w.e->syncForTests(); pump(); w.save (dir.getChildFile ("2 Blend - Advanced.png"), 2.0f); }
        { Win w (sA, sB); w.e->openSaveForTests(); if (auto* m = juce::Component::getCurrentlyModalComponent()) savePng (m->createComponentSnapshot (m->getLocalBounds(), true, 2.0f), dir.getChildFile ("10 Save preset.png")); juce::ModalComponentManager::getInstance()->cancelAllModalComponents(); pump(); say (*w.ed, "Couldn't write /Users/you/Music/Sound Stitch 01.wav"); if (auto* m = juce::Component::getCurrentlyModalComponent()) savePng (m->createComponentSnapshot (m->getLocalBounds(), true, 2.0f), dir.getChildFile ("11 Message.png")); juce::ModalComponentManager::getInstance()->cancelAllModalComponents(); pump(); }
        { Win w (sA, sB); w.e->openSettingsForTests(); pump (200); w.save (dir.getChildFile ("3 Settings.png"), 1.0f); }
        { Win w (sA, sB); for (auto& v : w.e->snapshotViewsForTests()) if (v.first == "empty") v.second(); pump (100); w.save (dir.getChildFile ("4 Nothing loaded.png"), 1.0f); }
        {
            Win w (sA, sB); for (auto n : { "Filter", "Distortion", "Reverb" }) w.add (2, n); w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); auto& l = w.ed->getLookAndFeel(); auto& cv = pg.chainForTests (2);
            pic (l, cv.effectsMenu (1), 320, 5, "5 Add an effect.png"); pic (l, cv.menuFor (1), 220, 2, "6 Right-click an effect.png");
            pg.select (2, 0); pump(); pic (l, *pg.cardForTests().modeForTests().getRootMenu(), 230, 2, "7 Filter types.png"); pg.select (2, 1); pump(); pic (l, *pg.cardForTests().modeForTests().getRootMenu(), 200, 3, "8 Distortion types.png");
            juce::PopupMenu m; m.addSectionHeader ("PRESETS"); m.addItem (1, "Init (start fresh)"); for (auto n : { "Avalanche x Hijack", "Hard 808 splice", "Soft clip demo" }) m.addItem (10, n, true, juce::String (n) == "Hard 808 splice"); m.addSeparator(); m.addItem (2, "Show presets folder"); pic (l, m, 260, 3, "9 Presets.png");
        }
    }
    if (what == "film16" || what == "filmfx")   // every picture at once, moving
    {
        soundColours().c = juce::Colour (0xffb466e0); struct Cell { std::unique_ptr<ss::Effect> fx; juce::String name; }; std::vector<Cell> cells; auto put = [&] (const char* n, int m, const char* label) { Cell c; c.fx = ss::createEffect (n); c.fx->mode = m; c.name = label; cells.push_back (std::move (c)); };
        if (what == "film16") { auto f = ss::createEffect ("Distortion"); for (int m = 0; m < 16; ++m) put ("Distortion", m, f->modes[m].toRawUTF8()); }
        else { put ("Saturation", 0, "Saturation"); put ("Compressor", 0, "Compressor"); put ("Hyper / Dimension", 0, "Hyper / Dimension"); put ("Chorus", 0, "Chorus"); put ("Flanger", 0, "Flanger"); put ("Phaser", 0, "Phaser"); put ("Delay", 0, "Delay"); put ("Convolve", 0, "Convolve"); put ("Bode", 0, "Bode: Shift"); put ("Bode", 1, "Bode: Stereo spread"); put ("Bode", 2, "Bode: Left down, right up"); put ("Filter", 0, "Filter: Diffuser"); for (int m = 0; m < 4; ++m) put ("Reverb", m, m == 0 ? "Reverb: Room" : m == 1 ? "Reverb: Hall" : m == 2 ? "Reverb: Plate" : "Reverb: Space");
               auto& df = *cells[11].fx; for (int m = 0; m < 200; ++m) { df.mode = m; if (fxart::isLive (df)) break; } for (int m = 12; m < 16; ++m) { cells[(size_t) m].fx->params[0].value = 1.0f; } cells[6].fx->params[1].value = 0.6f; cells[6].fx->params[2].value = 0.8f; cells[7].fx->params[0].value = 0.8f; }
        const int bw = 264, bh = 148, gx = 14, gy = 34, W = 4 * bw + 5 * gx, H = 4 * (bh + gy) + 14; auto fd = dir.getChildFile (what); fd.deleteRecursively();
        for (int i = 0; i < 75; ++i)
        {
            juce::Image im (juce::Image::RGB, W, H, true); juce::Graphics g (im); const double t = i / 12.5;
            for (size_t k = 0; k < cells.size(); ++k)
            {
                auto& fx = *cells[k].fx; if (fx.type == "Distortion") { fx.params[0].value = (float) (0.55 - 0.40 * std::cos (t / 6.0 * juce::MathConstants<double>::twoPi)); if (k == 5 || k == 6) fx.params[0].value *= 0.7f; } fxart::Live l; l.v = fxart::liveValues (fx); l.mode = fx.mode; l.T = 5 + t * fxart::liveSpeed (fx) * (fx.type == "Distortion" ? 0.8 : 1); const double ev = fxart::liveEvery (fx); if (ev > 0) for (int a = 0; a < (int) std::size (l.age); ++a) l.age[a] = std::fmod (t, 3.0) + a * 3.0;
                const juce::Rectangle<float> r ((float) (gx + (int) (k % 4) * (bw + gx)), (float) (10 + (int) (k / 4) * (bh + gy)), (float) bw, (float) bh); g.setColour (juce::Colour (0xff08080a)); g.fillRoundedRectangle (r, 12); fxart::drawLive (g, r, fx.type, soundColours().c, l); g.setColour (juce::Colours::white.withAlpha (0.92f)); g.setFont (body (13.0f)); g.drawText (cells[k].name, r.withY (r.getBottom() + 5).withHeight (18).translated (3, 0), juce::Justification::left);
            }
            juce::File f (fd.getChildFile (juce::String (i).paddedLeft ('0', 4) + ".png")); f.getParentDirectory().createDirectory(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o);
        }
    }
    if (what == "fonts")   // the Stitch page in other fonts
    {
        struct Try { const char* file; const char* name; float size; }; const Try all[] { { "", "Inter (now)", 1 }, { "geist-sans", "Geist", 0.968f }, { "manrope", "Manrope", 1.141f }, { "outfit", "Outfit", 1.155f }, { "sora", "Sora", 1.054f }, { "dm-sans", "DM Sans", 1.147f }, { "space-grotesk", "Space Grotesk", 1.149f }, { "figtree", "Figtree", 1.062f }, { "plus-jakarta-sans", "Plus Jakarta Sans", 1.043f }, { "urbanist", "Urbanist", 1.062f }, { "onest", "Onest", 1.089f }, { "hanken-grotesk", "Hanken Grotesk", 1.165f } };
        const juce::File d ("/tmp/fonts/ttf"); int no = 0; for (auto& t : all) { const juce::String n (t.file); tryFontForTests (d.getChildFile (n + "-L.ttf"), d.getChildFile (n + "-R.ttf"), d.getChildFile (n + "-M.ttf"), t.size); Win w (sA, sB); w.save (dir.getChildFile ("font " + juce::String (no) + " stitch.png")); w.e->setSimple (false); std::vector<AdvancedStrip*> st; findAll (*w.e, st); for (auto* q : st) if (q->isShowing()) q->settleForTests(); pump (40); w.save (dir.getChildFile ("font " + juce::String (no) + " adv.png")); w.e->setSimple (true);
            w.add (2, "Reverb"); w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); pg.select (2, 0); live (pg.cardForTests(), 1.5); pump (40); w.save (dir.getChildFile ("font " + juce::String (no) + " fx.png"));
            { juce::Image im (juce::Image::RGB, 1400, 90, true); juce::Graphics g (im); g.fillAll (page()); g.setColour (soundColours().c.brighter (0.25f)); g.setFont (light (44.0f)); g.drawText (juce::String (no) + "   " + t.name, 60, 10, 1300, 70, juce::Justification::centredLeft); savePng (im, dir.getChildFile ("font " + juce::String (no) + " name.png")); } ++no; }
        tryFontForTests ({}, {}, {}, 1); return 0;
    }
    if (what == "oneicon")   // the Convolve's icon as it is in the plugin: large, in the list, next to the name
    {
        const auto cc = juce::Colour (0xffb466e0).brighter (0.25f); juce::Image im (juce::Image::RGB, 1500, 700, true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.fillAll (juce::Colour (0xff050506)); const auto W = juce::Colours::white.withAlpha (0.92f);
        fxart::drawIcon (g, { 50, 55, 240, 240 }, "Convolve", W); fxart::drawIcon (g, { 390, 70, 24, 24 }, "Convolve", W); g.setColour (W); g.setFont (body (15.0f)); g.drawText ("Convolve", 428, 72, 200, 20, juce::Justification::centredLeft); fxart::drawIcon (g, { 384, 125, 36, 36 }, "Convolve", cc); g.setColour (cc); g.setFont (light (26.0f)); g.drawText ("Convolve", 432, 128, 260, 32, juce::Justification::centredLeft); fxart::drawIcon (g, { 380, 195, 92, 92 }, "Convolve", cc);
        savePng (im, dir.getChildFile ("Convolve icon.png")); return 0;
    }
    if (what == "times")   // what a frame of each live picture costs, in the size it has on a 2x screen
    {
        for (const char* n : { "Convolve", "Filter", "Reverb", "Distortion", "Phaser", "Saturation" })
        {
            auto fx = ss::createEffect (n); fx->params.back().value = fx->params.back().max; fxart::Live l; l.v = fxart::liveValues (*fx); l.mode = fx->mode; if (juce::String (n) == "Filter") l.resp = ss::filters::response (0, 900.0f, 0.4f, 0.5f, 1.0f, 301); juce::Image im (juce::Image::RGB, 712, 412, true); double t0 = 0; for (int i = 0; i < 44; ++i) { if (i == 4) t0 = juce::Time::getMillisecondCounterHiRes(); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); l.T = 3 + i * 0.04; fxart::drawLive (g, { 0, 0, 356, 206 }, n, juce::Colour (0xffb466e0), l); }
            std::cout << n << " " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) / 40.0, 1) << " ms\n";
        }
        return 0;
    }
    if (what == "icons")   // forty icons for the four reverbs, next to the picture they stand for
    {
        struct Art { const char* name; const char* art; }; static const Art arts[] {
#include "fxideas/v12reverbicons.inc"
#include "fxideas/v12convolveicons.inc"
#include "fxideas/v12convolveicons2.inc"
#include "fxideas/v12convolveicons3.inc"
        };
        const char* types[] { "Room", "Hall", "Plate", "Space", "Convolve", "Convolve", "Convolve" }; const auto cc = juce::Colour (0xffb466e0); for (int t = 0; t < 7; ++t)
        {
            const juce::String word = t < 4 ? "Reverb" : "Convolve"; const int no0 = t < 4 ? t * 10 : 40 + t * 10; const int cols = t == 6 ? 3 : 5, tw = 252, th = 196, gp = 14, W = cols * tw + (cols + 1) * gp, H = 196 + (t == 6 ? 4 : 2) * (th + gp) + gp; juce::Image im (juce::Image::RGB, W * 2, H * 2, true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.fillAll (juce::Colour (0xff050506));
            auto fx = ss::createEffect (word); if (t < 4) { fx->mode = t; fx->params[0].value = 0.8f; } fx->params[2].value = 0.6f; fxart::Live l; l.v = fxart::liveValues (*fx); l.mode = t & 3; l.T = 9; l.age[0] = 0.25; const juce::Rectangle<float> pic (gp, gp, 302, 170); g.setColour (juce::Colour (0xff08080a)); g.fillRoundedRectangle (pic, 14); fxart::drawLive (g, pic, word, cc, l);
            g.setColour (cc.brighter (0.25f)); g.setFont (light (40.0f)); g.drawText (types[t], 344, 54, 400, 50, juce::Justification::centredLeft); g.setColour (juce::Colours::white.withAlpha (0.55f)); g.setFont (body (15.0f)); g.drawText (t == 6 ? "101 to 106: the same water, hazy rays. 107 to 112: new water with sparkles" : "Ten icons for this picture. Large, in the list, and next to the name.", 346, 106, 700, 24, juce::Justification::centredLeft);
            for (int i = 0; i < (t == 6 ? 12 : 10); ++i)
            {
                const auto& a = arts[t * 10 + i]; const juce::Rectangle<float> b ((float) (gp + (i % cols) * (tw + gp)), (float) (196 + (i / cols) * (th + gp)), tw, th); g.setColour (juce::Colour (0xff0b0b0d)); g.fillRoundedRectangle (b, 14); g.setColour (juce::Colours::white.withAlpha (0.8f)); g.setFont (body (15.0f, true)); g.drawText (juce::String (no0 + i + 1), b.reduced (14, 10).removeFromTop (20), juce::Justification::centredLeft);
                g.setColour (juce::Colours::white.withAlpha (0.45f)); g.setFont (body (12.0f)); g.drawText (a.name, b.reduced (14, 10).removeFromBottom (18), juce::Justification::centredLeft);
                fxart::drawIcon (g, { b.getX() + 24, b.getY() + 48, 92, 92 }, a.art, juce::Colours::white.withAlpha (0.94f)); fxart::drawIcon (g, { b.getX() + 142, b.getY() + 50, 24, 24 }, a.art, juce::Colours::white.withAlpha (0.88f)); g.setColour (juce::Colours::white.withAlpha (0.88f)); g.setFont (body (14.0f)); g.drawText (word, juce::Rectangle<float> (b.getX() + 176, b.getY() + 52, 70, 20), juce::Justification::centredLeft);
                fxart::drawIcon (g, { b.getX() + 138, b.getY() + 100, 33, 33 }, a.art, cc.brighter (0.25f)); g.setColour (cc.brighter (0.25f)); g.setFont (light (t < 4 ? 20.0f : 18.0f)); g.drawText (word, juce::Rectangle<float> (b.getX() + 178, b.getY() + 104, 74, 26), juce::Justification::centredLeft);
            }
            savePng (im, dir.getChildFile (word + " icons " + juce::String (no0 + 1) + "-" + juce::String (no0 + (t == 6 ? 12 : 10)) + " " + types[t] + ".png"));
        }
        return 0;
    }
    if (what == "popfilm" || what == "hoverfilm")   // the small window over the Splitter; and what the mouse does to a knob and a slider
    {
        const bool popF = what == "popfilm"; Win w (sA, sB, popF); if (popF) { auto& sp = static_cast<ss::SplitterEffect&> (w.add (2, "Splitter L/M/H")); for (auto [b, n] : { std::pair { 0, "Compressor" }, { 0, "Saturation" }, { 1, "Distortion" }, { 1, "Chorus" }, { 2, "Reverb" }, { 2, "Delay" } }) sp.bandChains[(size_t) b].effects.push_back (ss::createEffect (n)); } else for (auto n : { "Reverb" }) w.add (2, n);
        w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); pg.select (2, 0); pump(); auto& card = pg.cardForTests(); live (card, 1.5); auto fd = dir.getChildFile (what); fd.deleteRecursively(); fd.createDirectory(); int no = 0; juce::Point<float> at (900, 560);
        const auto ca = w.e->getLocalArea (&card, card.getLocalBounds()); juce::Rectangle<int> crop = popF ? ca.expanded (12, 10).getIntersection (w.e->getLocalBounds()) : ca.withWidth (500).expanded (12, 10);
        auto snap = [&] (juce::Rectangle<int> c, float sc, bool press) { const auto pgIm = w.shot (sc); juce::Image im (juce::Image::RGB, juce::roundToInt ((float) c.getWidth() * sc), juce::roundToInt ((float) c.getHeight() * sc), true); juce::Graphics g (im); g.fillAll (page()); g.drawImageAt (pgIm, -juce::roundToInt ((float) c.getX() * sc), -juce::roundToInt ((float) c.getY() * sc)); const auto o = (at - c.getPosition().toFloat()) * sc; if (press && showPress) { g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillEllipse (juce::Rectangle<float> (26, 26).withCentre (o)); } juce::Path a; a.startNewSubPath (0, 0); a.lineTo (0, 17.5f); a.lineTo (4.2f, 13.6f); a.lineTo (7.0f, 20.0f); a.lineTo (10.0f, 18.7f); a.lineTo (7.2f, 12.5f); a.lineTo (12.8f, 12.3f); a.closeSubPath(); a.applyTransform (juce::AffineTransform::translation (o.x, o.y)); g.setColour (juce::Colours::white); g.fillPath (a); g.setColour (juce::Colours::black); g.strokePath (a, juce::PathStrokeType (1.1f)); juce::FileOutputStream out (fd.getChildFile (juce::String (no++).paddedLeft ('0', 4) + ".png")); juce::PNGImageFormat().writeImageToStream (im, out); };
        std::vector<ArcKnob*> ks; std::vector<Fader*> fs; float sc = popF ? 1.0f : 2.0f; auto over = [&] { for (auto* k : ks) { const auto c = w.e->getLocalPoint (k, k->getLocalBounds().toFloat().getCentre()); k->hover.to (c.getDistanceFrom (at) < k->ring + 9.0f ? 1.0f : 0.0f); } for (auto* f : fs) { const auto t = f->track(); const auto c = w.e->getLocalPoint (f, juce::Point<float> (t.getX() + t.getWidth() * (float) f->valueToProportionOfLength (f->getValue()), t.getCentreY())); f->hover.to (c.getDistanceFrom (at) < 24.0f ? 1.0f : 0.0f); } };
        auto frame = [&] (bool press) { over(); if (popF) { live (card, 0.08); if (auto* p = card.popForTests()) live (*p, 0.08); } pump (popF ? 40 : 60); snap (crop, sc, press); }; auto go = [&] (juce::Point<float> to, int n = 9) { const auto a = at; for (int i = 1; i <= n; ++i) { const float u = (float) i / (float) n; at = a + (to - a) * (u * u * (3 - 2 * u)); frame (false); } }; auto rest = [&] (int n) { for (int i = 0; i < n; ++i) frame (false); };
        auto turn = [&] (ArcKnob& k, double to, int n) { const auto c = w.e->getLocalPoint (&k, k.getLocalBounds().toFloat().getCentre()); go (c + juce::Point<float> (3, 3)); rest (5); k.heldForTests = true; const double v0 = k.valueToProportionOfLength (k.getValue()); const auto a0 = at; for (int d = 0; d < 2; ++d) for (int i = 1; i <= n; ++i) { const double u = (double) i / n, e = u * u * (3 - 2 * u), v = d ? to + (v0 - to) * e : v0 + (to - v0) * e; k.setValue (k.proportionOfLengthToValue (v), juce::sendNotificationSync); at = a0.translated (0, (float) (-34.0 * (v - v0))); w.p.settingsChanged(); frame (true); } k.heldForTests = false; at = a0; rest (2); };
        if (popF)
        {
            std::vector<ChainView*> cv; findAll (card, cv); auto row = [&] (int band, int i) { std::vector<ChainView*> shown; for (auto* c : cv) if (c->isShowing()) shown.push_back (c); auto* c = shown[(size_t) juce::jmin (band, (int) shown.size() - 1)]; return w.e->getLocalPoint (c, juce::Point<float> (110.0f, 20.0f + 40.0f * (float) i)); }; std::cout << cv.size() << " lanes" << std::endl; rest (6);
            auto open = [&] (int band, int i) { go (row (band, i), 10); frame (true); card.openPopForTests (band, i); rest (8); ks.clear(); std::vector<ArcKnob*> all; findAll (*card.popForTests(), all); for (auto* k : all) if (k->isShowing()) ks.push_back (k); };
            open (1, 0); turn (*ks[0], 0.98, 9); if (ks.size() > 2) turn (*ks[2], 0.2, 8); open (2, 0); turn (*ks[2], 0.95, 9); turn (*ks[0], 0.9, 9); open (0, 0); turn (*ks[0], 0.35, 9); rest (5);
        }
        else
        {
            findAll (card, ks); std::vector<ArcKnob*> v; for (auto* k : ks) if (k->isShowing()) v.push_back (k); ks = v; rest (5); for (int i = 0; i < 4 && i < (int) ks.size(); ++i) { go (w.e->getLocalPoint (ks[(size_t) i], ks[(size_t) i]->getLocalBounds().toFloat().getCentre()) + juce::Point<float> (3, 3), 7); rest (7); } turn (*ks[2], 0.95, 8); go ({ (float) crop.getRight() - 20.0f, (float) crop.getBottom() - 16.0f }, 7); rest (6); std::cout << no << " knob frames" << std::endl;
            fd = dir.getChildFile ("hoverfilm2"); fd.deleteRecursively(); fd.createDirectory(); no = 0; ks.clear(); w.e->showTab (1); w.p.edit ([] (ss::Settings& q) { q.mode = 1; }); w.sync(); std::vector<Fader*> all; findAll (*w.e, all); for (auto* f : all) if (f->isShowing() && f->getY() > 0 && (f->getName() == "MIX" || f->getName() == "OUTPUT" || f->getName() == "Dry" || f->getName() == "Width")) fs.push_back (f); std::vector<AdvancedStrip*> st; findAll (*w.e, st); for (auto* q : st) if (q->isShowing()) q->settleForTests(); crop = { 200, 906, 820, 222 }; sc = 1.4f; at = { 640, 1060 }; rest (4);
            for (auto* f : fs) { auto pos = [&] { const auto t = f->track(); return w.e->getLocalPoint (f, juce::Point<float> (t.getX() + t.getWidth() * (float) f->valueToProportionOfLength (f->getValue()), t.getCentreY())); }; go (pos() + juce::Point<float> (2, 2), 8); rest (6); if (f->getName() == "MIX") { const double v0 = f->valueToProportionOfLength (f->getValue()); f->heldForTests = true; for (double to : { 0.05, 0.95, v0 }) { const double a = f->valueToProportionOfLength (f->getValue()); for (int i = 1; i <= 10; ++i) { const double u = i / 10.0; f->setValue (f->proportionOfLengthToValue (a + (to - a) * u * u * (3 - 2 * u)), juce::sendNotificationSync); at = pos() + juce::Point<float> (2, 2); frame (true); } } f->heldForTests = false; } } go ({ 640, 1060 }, 7); rest (5);
        }
        std::cout << no << " frames" << std::endl; return 0;
    }
    if (what == "stripfilm")   // the Advanced strip of Stitch and of Blend, used with the mouse
    {
        for (int bl = 0; bl < 2; ++bl)
        {
            Win w (bl ? "/tmp/mocksnd/808 - SKYCORE EXODiA.wav" : sA, sB, false); if (bl) { w.p.edit ([] (ss::Settings& s) { s.mode = 1; }); w.e->showTab (1); w.e->blendEnvelopeForTests (true); w.sync(); } std::vector<AdvancedStrip*> all; findAll (*w.e, all); AdvancedStrip* st = nullptr; for (auto* q : all) if (q->isShowing()) st = q; if (st == nullptr) return 1; st->settleForTests(); pump();
            auto fd = dir.getChildFile (bl ? "strip-blend" : "strip-stitch"); fd.deleteRecursively(); fd.createDirectory(); int no = 0; const juce::Rectangle<int> crop (0, 512, 1440, 616); juce::Point<float> at (700, 560);
            auto frame = [&] (bool press) { const auto pg = w.shot (1.0f).getClippedImage (crop); juce::Image im (juce::Image::RGB, crop.getWidth(), crop.getHeight(), true); juce::Graphics g (im); g.fillAll (page()); g.drawImageAt (pg, 0, 0); const auto o = at - crop.getPosition().toFloat(); if (press && showPress) { g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillEllipse (juce::Rectangle<float> (26, 26).withCentre (o)); } juce::Path a; a.startNewSubPath (0, 0); a.lineTo (0, 17.5f); a.lineTo (4.2f, 13.6f); a.lineTo (7.0f, 20.0f); a.lineTo (10.0f, 18.7f); a.lineTo (7.2f, 12.5f); a.lineTo (12.8f, 12.3f); a.closeSubPath(); a.applyTransform (juce::AffineTransform::translation (o.x, o.y)); g.setColour (juce::Colours::white); g.fillPath (a); g.setColour (juce::Colours::black); g.strokePath (a, juce::PathStrokeType (1.1f)); juce::FileOutputStream out (fd.getChildFile (juce::String (no++).paddedLeft ('0', 4) + ".png")); juce::PNGImageFormat().writeImageToStream (im, out); };
            auto ev = [&] (juce::Component& c, juce::Point<float> p, juce::Point<float> down, bool pressed) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), p, pressed ? juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier) : juce::ModifierKeys(), 1, 0, 0, 0, 0, &c, &c, juce::Time(), down, juce::Time(), 1, p != down); };
            auto go = [&] (juce::Point<float> to, int n = 9) { const auto a = at; for (int i = 1; i <= n; ++i) { const float u = (float) i / (float) n; at = a + (to - a) * (u * u * (3 - 2 * u)); st->mouseMove (ev (*st, st->getLocalPoint (w.e, at), st->getLocalPoint (w.e, at), false)); frame (false); } };
            auto word = [&] (int i) { go (w.e->getLocalPoint (st, st->word (i).toFloat().getCentre().withX (70.0f))); const auto p = st->getLocalPoint (w.e, at); st->mouseDown (ev (*st, p, p, true)); st->settleForTests(); frame (true); for (int k = 0; k < 6; ++k) { pump (15); frame (false); } };
            auto slide = [&] (const char* n, double to, int frames = 12, bool back = true) { auto* f = dynamic_cast<Fader*> (st->controlForTests (n)); if (f == nullptr) { std::cout << "no " << n << std::endl; return; } const double v0 = f->valueToProportionOfLength (f->getValue()); auto pos = [&] { const auto t = f->track(); return w.e->getLocalPoint (f, juce::Point<float> (t.getX() + t.getWidth() * (float) f->valueToProportionOfLength (f->getValue()), t.getCentreY())); }; go (pos()); f->hover.jump (1.0f); f->heldForTests = true;
                auto run = [&] (double a, double b, int m) { for (int i = 1; i <= m; ++i) { const double u = (double) i / m; f->setValue (f->proportionOfLengthToValue (a + (b - a) * u * u * (3 - 2 * u)), juce::sendNotificationSync); w.e->syncForTests(); pump (8); at = pos(); frame (true); } }; run (v0, to, frames); if (back) run (to, v0, frames); f->heldForTests = false; f->hover.jump (0.0f); for (int k = 0; k < 3; ++k) frame (false); };
            auto dot = [&] (const char* n) { auto* b = dynamic_cast<juce::Button*> (st->controlForTests (n)); if (b == nullptr) return; go (w.e->getLocalPoint (b, juce::Point<float> (9.0f, (float) b->getHeight() * 0.5f))); b->setState (juce::Button::buttonOver); b->onClick(); w.sync(); frame (true); for (int k = 0; k < 6; ++k) { pump (12); frame (false); } b->setState (juce::Button::buttonNormal); };
            for (int i = 0; i < 5; ++i) frame (false);
            if (! bl) { slide ("Keep", 0.62); slide ("Pitch", 0.62); word (1); slide ("Start", 0.55); word (2); slide ("Crossfade", 0.75); slide ("Low end", 0.05); slide ("Mids", 0.95); dot ("Align phase"); dot ("Align phase"); word (0); }
            else { slide ("Pitch", 0.75); word (1); slide ("Dry", 0.9); word (2); slide ("Attack", 0.6); slide ("Decay", 0.8); slide ("Sustain", 0.85); slide ("Release", 0.2); slide ("Tone", 0.35); dot ("Envelope"); dot ("Envelope"); word (0); } std::cout << no << " frames" << std::endl;
        }
        return 0;
    }
    if (what == "faders")   // his slider (16) in three proportions, where it is used: the Advanced strip, the bottom bar, the splitter
    {
        struct Pro { float cap, line; const char* name; }; const Pro ps[] { { 17.5f, 1.8f, "As it is now" }, { 17.5f, 5.0f, "1   The line thicker, to match the cap" }, { 11.0f, 1.8f, "2   The cap smaller, to match the line" }, { 14.0f, 3.2f, "3   Both: the cap a little smaller, the line a little thicker" } };
        auto cursor = [] (juce::Graphics& g, juce::Point<float> at, float k) { juce::Path a; a.startNewSubPath (0, 0); a.lineTo (0, 17.5f); a.lineTo (4.2f, 13.6f); a.lineTo (7.0f, 20.0f); a.lineTo (10.0f, 18.7f); a.lineTo (7.2f, 12.5f); a.lineTo (12.8f, 12.3f); a.closeSubPath(); a.applyTransform (juce::AffineTransform::scale (k).translated (at.x, at.y)); g.setColour (juce::Colours::white); g.fillPath (a); g.setColour (juce::Colours::black); g.strokePath (a, juce::PathStrokeType (1.1f)); };
        for (int k = 0; k < 4; ++k)
        {
            faderLook() = { ps[k].cap, ps[k].line }; Win w (sA, sB, false); auto& st = *find<AdvancedStrip> (*w.e); st.settleForTests(); pump(); const juce::Rectangle<int> low (0, 906, 1440, 222), top (0, 52, 1440, 60);
            juce::Image im (juce::Image::RGB, 2880, 40 * 2 + 120 + 444 + 444, true); juce::Graphics g (im); g.fillAll (juce::Colour (0xff050506)); auto one = [&] (juce::Rectangle<int> r, int y) { const auto s = w.shot (2.0f); g.drawImageAt (s.getClippedImage ({ r.getX() * 2, r.getY() * 2, r.getWidth() * 2, r.getHeight() * 2 }), 0, y); };
            one (top, 80); one (low, 200); st.choose (2); st.settleForTests(); pump(); one (low.withHeight (222), 644); g.setColour (juce::Colours::white.withAlpha (0.8f)); g.setFont (body (30.0f, true)); g.drawText (ps[k].name, 68, 16, 1600, 50, juce::Justification::centredLeft); savePng (im, dir.getChildFile ("fader " + juce::String (k) + ".png"));
            if (k > 0)
            {   // used: Keep, then the low end from A to B
                st.choose (0); st.settleForTests(); auto fd = dir.getChildFile ("fader" + juce::String (k)); fd.deleteRecursively(); fd.createDirectory(); int no = 0; auto shoot = [&] (Fader& f) { const auto page_ = w.shot (1.0f).getClippedImage (low); juce::Image q (juce::Image::RGB, low.getWidth(), low.getHeight() + 34, true); juce::Graphics c (q); c.fillAll (juce::Colour (0xff050506)); c.drawImageAt (page_, 0, 34); c.setColour (juce::Colours::white.withAlpha (0.8f)); c.setFont (body (15.0f, true)); c.drawText (ps[k].name, 34, 8, 800, 24, juce::Justification::centredLeft); const auto t = f.track(); const auto o = w.e->getLocalPoint (&f, juce::Point<float> (t.getX() + t.getWidth() * (float) f.valueToProportionOfLength (f.getValue()), t.getCentreY())); cursor (c, { o.x + 2, o.y - (float) low.getY() + 34 + 2 }, 1.0f); juce::FileOutputStream out (fd.getChildFile (juce::String (no++).paddedLeft ('0', 4) + ".png")); juce::PNGImageFormat().writeImageToStream (q, out); };
                auto slide = [&] (const char* n, double a, double b, int frames) { auto& f = *dynamic_cast<Fader*> (st.controlForTests (n)); f.hover.jump (1.0f); f.heldForTests = true; const double v0 = f.valueToProportionOfLength (f.getValue()); for (int i = 0; i <= frames; ++i) { const double u = (double) i / frames, p = u < 0.25 ? v0 + (a - v0) * (u / 0.25) : u < 0.75 ? a + (b - a) * ((u - 0.25) / 0.5) : b + (v0 - b) * ((u - 0.75) / 0.25); f.setValue (f.proportionOfLengthToValue (p), juce::sendNotificationSync); pump (5); shoot (f); } f.hover.jump (0.0f); f.heldForTests = false; };
                slide ("Keep", 0.05, 0.95, 34); slide ("Width", 0.1, 0.9, 22); st.choose (2); st.settleForTests(); slide ("Low end", 0.0, 1.0, 34); std::cout << no << " frames" << std::endl;
            }
        }
        faderLook() = {}; return 0;
    }
    if (what == "settings" || what == "settingsfilm")   // the settings, used with the mouse: every click is a real one
    {
        const auto keepN = nightColours(); applyNight (standardNight()); Win w (sA, sB); w.p.gate = true; applyColours ({ juce::Colour (0xffe4574e), juce::Colour (0xff5fb3d9), juce::Colour (0xffb466e0) }, "Custom"); w.e->openSettingsForTests(); pump (120); auto& s = *find<SettingsOverlay> (*w.e); using P = juce::Point<float>;
        auto ev = [&] (P at, P down, bool pressed) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, pressed ? juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier) : juce::ModifierKeys(), 1, 0, 0, 0, 0, &s, &s, juce::Time(), down, juce::Time(), 1, at != down); };
        auto click = [&] (const juce::String& id) { const auto c = s.spotForTests (id).toFloat().getCentre(); s.mouseMove (ev (c, c, false)); s.mouseDown (ev (c, c, true)); s.mouseUp (ev (c, c, false)); pump (30); };
        if (what == "settings") { w.save (dir.getChildFile ("Settings 1 - Sounds.png")); click ("tab:1"); w.save (dir.getChildFile ("Settings 2 - Additional colours.png")); juce::Random::getSystemRandom().setSeed (5); for (int k = 0; k < 6; ++k) { click ("tab:0"); click ("random"); click ("tab:1"); click ("random"); click ("legible"); s.mouseExit (ev ({}, {}, false)); w.save (dir.getChildFile ("Settings 3 - random " + juce::String (k + 1) + ".png"), 1.0f); if (k > 2) { s.setVisible (false); w.save (dir.getChildFile ("Settings 4 - page " + juce::String (k + 1) + ".png"), 1.0f); s.setVisible (true); } } }
        else
        {
            auto fd = dir.getChildFile ("settingsfilm"); fd.deleteRecursively(); fd.createDirectory(); int no = 0; P at (900, 40); juce::Random::getSystemRandom().setSeed (11);
            auto frame = [&] (bool press) { auto im = w.shot (1.0f).convertedToFormat (juce::Image::RGB); juce::Graphics g (im); if (press && showPress) { g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillEllipse (juce::Rectangle<float> (26, 26).withCentre (at)); } juce::Path a; a.startNewSubPath (0, 0); a.lineTo (0, 17.5f); a.lineTo (4.2f, 13.6f); a.lineTo (7.0f, 20.0f); a.lineTo (10.0f, 18.7f); a.lineTo (7.2f, 12.5f); a.lineTo (12.8f, 12.3f); a.closeSubPath(); a.applyTransform (juce::AffineTransform::translation (at.x, at.y)); g.setColour (juce::Colours::white); g.fillPath (a); g.setColour (juce::Colours::black); g.strokePath (a, juce::PathStrokeType (1.1f)); juce::FileOutputStream o (fd.getChildFile (juce::String (no++).paddedLeft ('0', 4) + ".png")); juce::PNGImageFormat().writeImageToStream (im, o); };
            auto go = [&] (P to, int n = 8) { const P a = at; for (int i = 1; i <= n; ++i) { const float u = (float) i / (float) n; at = a + (to - a) * (u * u * (3 - 2 * u)); s.mouseMove (ev (at, at, false)); frame (false); } };
            auto spot = [&] (const juce::String& id) { return s.spotForTests (id).toFloat().getCentre(); };
            auto press = [&] (const juce::String& id, int rest = 7, int travel = 8) { go (spot (id), travel); s.mouseDown (ev (at, at, true)); frame (true); s.mouseUp (ev (at, at, false)); s.mouseMove (ev (at, at, false)); for (int i = 0; i < rest; ++i) { pump (15); frame (false); } };
            auto drag = [&] (const juce::String& id, float from, float to, int n = 14) { const auto r = s.spotForTests (id).toFloat().reduced (8, 0); const float y = r.getCentreY(); auto X = [&] (float v) { return r.getX() + r.getWidth() * v; }; go ({ X (from), y }); const P d = at; s.mouseDown (ev (at, at, true)); frame (true); for (int i = 1; i <= n; ++i) { const float u = (float) i / (float) n; at = { X (from + (to - from) * u * u * (3 - 2 * u)), y }; s.mouseDrag (ev (at, d, true)); frame (true); } s.mouseUp (ev (at, d, false)); s.mouseMove (ev (at, at, false)); for (int i = 0; i < 6; ++i) frame (false); };
            for (int i = 0; i < 8; ++i) frame (false); press ("colour:1"); drag ("bar:0", soundColours().b.getHue(), 0.40f); press ("random", 9); press ("random", 9, 2); press ("legible", 9); press ("preset:Neon", 10);
            press ("tab:1", 12); press ("colour:0", 5); drag ("bar:0", nightColours()[0].getHue(), 0.62f, 6); drag ("bar:1", nightColours()[0].getSaturation(), 0.55f, 8); drag ("bar:2", nightColours()[0].getBrightness(), 0.13f, 8); press ("colour:5", 6); press ("random", 10); press ("random", 10, 2); press ("legible", 10); press ("undo", 6);
            press ("new:2", 6); press ("note:1", 5); press ("quality:next", 4); press ("quality:next", 5, 2); press ("signature:0", 6); press ("preset:Sound Blend", 10); press ("tab:0", 12); std::cout << no << " frames" << std::endl;
        }
        applyColours (colourPreset ("Sound Blend"), "Sound Blend"); applyNight (keepN); return 0;
    }
    if (what.startsWith ("everyknob"))   // every effect in the real plugin, each of its knobs turned in turn. everyknob or everyknob-Name
    {
        Win w (sA, sB); w.e->showTab (2); pump(); auto& pg = w.page(); const auto only = what.fromFirstOccurrenceOf ("-", false, false);
        for (auto& info : ss::effectList())
        {
            if (only.isNotEmpty() && ! info.name.startsWith (only)) continue; if (info.name == "Splitter L/H") continue;
            w.p.edit ([&] (ss::Settings& s) { s.chainC.effects.clear(); s.chainC.effects.push_back (ss::createEffect (info.name)); auto& f = *s.chainC.effects[0]; if (info.name == "Distortion") f.params[0].value = 0.6f; if (info.name == "Reverb") f.params[0].value = 0.6f; if (info.name == "Splitter L/M/H") { auto& sp = static_cast<ss::SplitterEffect&> (f); sp.bandChains[0].effects.push_back (ss::createEffect ("Compressor")); sp.bandChains[1].effects.push_back (ss::createEffect ("Distortion")); sp.bandChains[2].effects.push_back (ss::createEffect ("Reverb")); } });
            w.sync(); pg.select (2, 0); pump (60); auto& c = pg.cardForTests(); auto& a = c.animForTests(); a.steppedForTests = true; auto fd = dir.getChildFile ("everyknob/" + info.name.replaceCharacters ("/", "-")); fd.deleteRecursively(); int no = 0; const int H = c.wantsRoom() ? 480 : 316;
            auto frame = [&] { for (int q = 0; q < 2; ++q) a.advance (0.04); a.repaint(); for (auto* v : std::initializer_list<LiveView*> { &c.bandsForTests(), &c.splitForTests(), &c.eqForTests(), &c.shaperForTests() }) if (v->isVisible()) for (int q = 0; q < 2; ++q) v->tick (0.04); if (c.waveForTests().isVisible()) c.waveForTests().waitForTests(); const auto sn = pg.createComponentSnapshot (pg.getLocalBounds().removeFromBottom (H), true, 0.8f); juce::Image im (juce::Image::RGB, sn.getWidth(), sn.getHeight(), true); { juce::Graphics gg (im); gg.fillAll (juce::Colour (0xff050506)); gg.drawImageAt (sn, 0, 0); } juce::File f (fd.getChildFile (juce::String (no++).paddedLeft ('0', 4) + ".png")); f.getParentDirectory().createDirectory(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); };
            auto shape = [] (int i, int n, double v0) { const double u = (double) i / (n - 1); auto sm = [] (double x) { x = juce::jlimit (0.0, 1.0, x); return x * x * (3 - 2 * x); }; return u < 0.3 ? v0 + (0.04 - v0) * sm (u / 0.3) : u < 0.72 ? 0.04 + 0.94 * sm ((u - 0.3) / 0.42) : 0.98 + (v0 - 0.98) * sm ((u - 0.72) / 0.28); };
            for (int i = 0; i < 12; ++i) frame();
            auto& fx = *w.p.editSettings().chainC.effects[0];
            if (auto* eq = dynamic_cast<ss::EqEffect*> (&fx)) { for (int b : { 0, 2 }) for (int i = 0; i < 30; ++i) { const double v = shape (i, 30, 0.5); w.p.edit ([&] (ss::Settings&) { auto& q = eq->bands[(size_t) b]; q.on = true; q.gain = (float) ((v - 0.5) * 24); }); frame(); } continue; }
            if (auto* sp = dynamic_cast<ss::SplitterEffect*> (&fx)) { for (int b : { 0, 1 }) { const float v0 = sp->params[(size_t) b].value; for (int i = 0; i < 30; ++i) { const double v = shape (i, 30, 0.5); w.p.edit ([&] (ss::Settings&) { sp->params[(size_t) b].value = (float) (v0 * std::pow (4.0, v * 2 - 1)); }); frame(); } } continue; }
            std::vector<ArcKnob*> ks; findAll (c, ks); std::vector<ArcKnob*> on_; for (auto* k : ks) if (k->isVisible()) on_.push_back (k); std::sort (on_.begin(), on_.end(), [] (ArcKnob* x, ArcKnob* y) { return std::abs (x->getY() - y->getY()) > 20 ? x->getY() < y->getY() : x->getX() < y->getX(); });
            for (auto* k : on_) { std::vector<bool> led; for (auto* o : on_) { led.push_back (o->leading); o->leading = o == k; o->repaint(); } const double v0 = k->valueToProportionOfLength (k->getValue()); for (int i = 0; i < 24; ++i) { k->setValue (k->proportionOfLengthToValue (shape (i, 24, v0)), juce::sendNotificationSync); frame(); } for (size_t q = 0; q < on_.size(); ++q) on_[q]->leading = led[q]; }
            std::cout << info.name << " " << no << " frames, " << on_.size() << " knobs" << std::endl;
        }
    }
    if (what == "menufilm")   // the real menus, opened and used: the mouse goes over them and clicks something
    {
        auto fd = dir.getChildFile ("menufilm"); fd.deleteRecursively(); int no = 0; auto folder = SoundStitchProcessor::presetFolder(); folder.createDirectory(); for (auto n : { "Hard 808 splice", "Punchy kick, long tail", "Soft clip demo" }) if (! folder.getChildFile (juce::String (n) + ".sspreset").existsAsFile()) folder.getChildFile (juce::String (n) + ".sspreset").replaceWithText ("{}");
        const int W = 900, H = 520; using P = juce::Point<float>;
        struct Pop { juce::Component* c = nullptr; P at; int sel = -1; };
        auto newest = [] { auto* h = menuHostForTests(); juce::Component* m = nullptr; for (auto* c : h->getChildren()) { const auto n = juce::String (typeid (*c).name()); if (n.contains ("MenuWindow")) m = c; } if (m == nullptr) { std::cout << "no menu" << std::endl; std::exit (2); } return m; };
        auto frame = [&] (const juce::Image& page, juce::Rectangle<int> crop, const std::vector<Pop>& pops, P mouse, float alpha, bool press)
        {
            juce::Image im (juce::Image::RGB, W, H, true); juce::Graphics g (im); g.drawImageAt (page.getClippedImage (crop), 0, 0);
            for (auto& q : pops) { g.setOpacity (alpha); g.drawImageAt (q.c->createComponentSnapshot (q.c->getLocalBounds(), true, 1.0f), (int) q.at.x, (int) q.at.y); }
            g.setOpacity (1); if (press && showPress) { g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillEllipse (juce::Rectangle<float> (26, 26).withCentre (mouse)); }
            juce::Path a; a.startNewSubPath (0, 0); a.lineTo (0, 17.5f); a.lineTo (4.2f, 13.6f); a.lineTo (7.0f, 20.0f); a.lineTo (10.0f, 18.7f); a.lineTo (7.2f, 12.5f); a.lineTo (12.8f, 12.3f); a.closeSubPath(); a.applyTransform (juce::AffineTransform::translation (mouse.x, mouse.y)); g.setColour (juce::Colours::black); g.strokePath (a, juce::PathStrokeType (2.4f)); g.setColour (juce::Colours::white); g.fillPath (a);
            juce::File f (fd.getChildFile (juce::String (no++).paddedLeft ('0', 4) + ".png")); f.getParentDirectory().createDirectory(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o);
        };
        // the rows that can be chosen, from top to bottom
        auto rowsOf = [] (juce::Component& m) { std::vector<juce::Component*> v; for (auto* c : m.getChildren()) if (c->getHeight() >= 24) v.push_back (c); if (v.empty()) { std::cout << "empty menu " << m.getNumChildComponents() << std::endl; std::exit (2); } return v; };
        auto over_ = [] (juce::Component& m, P at) { if (! m.getLocalBounds().toFloat().contains (at)) return; const auto now = juce::Time::getCurrentTime(); auto ev = [&] (juce::Component& c, P p) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), p, {}, 0, 0, 0, 0, 0, &c, &c, now, p, now, 1, false); }; m.mouseMove (ev (m, at)); auto* c = m.getComponentAt (at); if (c != nullptr && juce::String (typeid (*c).name()).contains ("NoteGrid")) c->mouseMove (ev (*c, c->getLocalPoint (&m, at))); };
        // a visit to a menu: rows = the ones it goes over (row on screen, and its number among those that can be chosen)
        struct Go { int row, sel; P px { -1, -1 }; };
        auto visit = [&] (Win& w, juce::Rectangle<int> crop, P from, P click, P menuAt, const std::function<void()>& open, const std::vector<Go>& over, bool choose, const std::function<void()>& after, int subRow = -1, P subAt = {}, const std::vector<Go>& subOver = {})
        {
            menuHostForTests() = w.ed.get(); auto page = w.shot (1.0f); auto mv = [&] (P a, P b, int n, const std::vector<Pop>& pops, auto each) { for (int i = 1; i <= n; ++i) { const float u = (float) i / (float) n, e = u * u * (3 - 2 * u); const P m = a + (b - a) * e; each (m); frame (page, crop, pops, m, 1, false); } };
            std::vector<Pop> pops; mv (from, click, 9, pops, [] (P) {}); frame (page, crop, pops, click, 1, true); open(); Pop q; q.c = newest(); q.c->setOpaque (false); q.at = menuAt; pops.push_back (q); frame (page, crop, pops, click, 0.45f, false); frame (page, crop, pops, click, 1, false); frame (page, crop, pops, click, 1, false);
            P at = click; auto rows = rowsOf (*pops[0].c); auto centre = [] (const Pop& p, juce::Component* c, float dx) { return p.at + P ((float) c->getX() + dx, (float) c->getBounds().getCentreY() - 4); };
            auto along = [&] (size_t which, const std::vector<Go>& list) { for (auto& k : list) { auto rs = rowsOf (*pops[which].c); if (k.row >= (int) rs.size()) { std::cout << "row " << k.row << " of " << rs.size() << std::endl; std::exit (2); } const P to = k.px.x >= 0 ? pops[which].at + k.px : centre (pops[which], rs[(size_t) k.row], juce::jmin (112.0f, (float) rs[(size_t) k.row]->getWidth() * 0.72f)); const P a = at; for (int i = 1; i <= 6; ++i) { const float u = (float) i / 6; at = a + (to - a) * (u * u * (3 - 2 * u)); over_ (*pops[which].c, at - pops[which].at); frame (page, crop, pops, at, 1, false); } for (int i = 0; i < 3; ++i) frame (page, crop, pops, at, 1, false); } };
            along (0, over);
            if (subRow >= 0) { pops[0].c->keyPressed (juce::KeyPress (juce::KeyPress::rightKey)); Pop s; s.c = newest(); s.c->setOpaque (false); s.at = subAt.x >= 0 ? subAt : P (pops[0].at.x - (float) s.c->getWidth() + 4, subAt.y); pops.push_back (s); for (int i = 0; i < 2; ++i) frame (page, crop, pops, at, 1, false); along (1, subOver); }
            frame (page, crop, pops, at, 1, choose); frame (page, crop, pops, at, 1, false); if (auto* nc = pops.back().c->getComponentAt (at - pops.back().at); choose && nc != nullptr && juce::String (typeid (*nc).name()).contains ("NoteGrid")) { const P p = nc->getLocalPoint (pops.back().c, at - pops.back().at); const auto now = juce::Time::getCurrentTime(); nc->mouseUp (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), p, {}, 0, 0, 0, 0, 0, nc, nc, now, p, now, 1, false)); } else if (choose) pops.back().c->keyPressed (juce::KeyPress (juce::KeyPress::returnKey)); else juce::PopupMenu::dismissAllActiveMenus(); pump (60); if (after) after(); pump (30); page = w.shot (1.0f); pops.clear(); menuHostForTests() = nullptr; for (int i = 0; i < 9; ++i) frame (page, crop, pops, at, 1, false);
        };
        { Win w (sA, sB); w.e->syncForTests(); visit (w, { 540, 0, W, H }, { 520, 300 }, { 681, 22 }, { 600, 52 }, [&] { w.e->openPresetMenuForTests(); }, { { 0, 0 }, { 1, 1 }, { 2, 2 }, { 3, 3 }, { 2, 2 } }, false, {}); }
        { Win w (sA, sB); auto& wave = w.e->soundWaveForTests (1); wave.setSelection (400, 1400); pump(); visit (w, { 540, 60, W, H }, { 681, 60 }, { 420, 120 }, { 420, 120 }, [&] { wave.showMenuForTests(); }, { { 1, 0 }, { 5, 1 }, { 6, 2 }, { 9, 3 } }, false, {}); }
        {
            Win w (sA, sB); for (auto n : { "Distortion", "Clipper", "Chorus", "Reverb" }) w.add (1, n); for (auto n : { "EQ", "Compressor" }) w.add (2, n); w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); pg.select (1, 0); pump(); auto ready = [&] { live (pg.cardForTests(), 2); pg.cardForTests().waveForTests().waitForTests(); }; ready();
            { auto& cv = pg.chainForTests (1); const auto a = w.ed->getLocalArea (&cv, cv.getLocalBounds()).toFloat(); const juce::Rectangle<int> crop ((int) a.getX() - 40, (int) a.getY() - 70, W, H); const P o ((float) crop.getX(), (float) crop.getY()); const P row = a.getPosition() - o + P (110, 17.0f + 39.0f);
              visit (w, crop, { 600, 460 }, row, row + P (8, 8), [&] { cv.menuForTests (1); }, { { 1, 0 }, { 0, 0 } }, true, [&] { pump (200); ready(); }, 0, row + P (8 + 126, 8), { { 1, 0 }, { 8, 0 }, { 9, 0 }, { 4, 0 } }); }
            { auto& cv = pg.chainForTests (2); const auto a = w.ed->getLocalArea (&cv, cv.getLocalBounds()).toFloat(); const juce::Rectangle<int> crop (540, (int) a.getY() - 70, W, H); const P o ((float) crop.getX(), (float) crop.getY()); const P plus (a.getX() - o.x + a.getWidth() * 0.5f, a.getY() - o.y + 2 * 39.0f + 18);
              visit (w, crop, { 200, 460 }, plus, plus + P (-292, 24), [&] { cv.showAddMenu(); }, { { 8, 0 }, { 10, 0 }, { 17, 0 } }, true, [&] { pump (200); ready(); }); }
        }
        {
            Win w (sA, sB); w.add (2, "Distortion"); w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); pg.select (2, 0); pump(); auto& c = pg.cardForTests(); live (c, 2); c.waveForTests().waitForTests(); auto& box = c.modeForTests(); const auto b = w.ed->getLocalArea (&box, box.getLocalBounds()).toFloat(); const juce::Rectangle<int> crop (540, (int) b.getY() - 90, W, H); const P o ((float) crop.getX(), (float) crop.getY());
            // first with the arrows, then the menu
            auto ready = [&] { pump (200); live (c, 2); c.waveForTests().waitForTests(); }; auto& ar = c.arrowForTests (1); auto& al = c.arrowForTests (-1); const auto ra = w.ed->getLocalArea (&ar, ar.getLocalBounds()).toFloat(), rl = w.ed->getLocalArea (&al, al.getLocalBounds()).toFloat(); P at (400, 430);
            for (auto [area, clicks] : { std::pair { ra, 4 }, std::pair { rl, 1 } }) { const P to = area.getCentre() - o + P (-1, 2), a = at; auto page = w.shot (1.0f); for (int i = 1; i <= 9; ++i) { const float u = (float) i / 9; at = a + (to - a) * (u * u * (3 - 2 * u)); frame (page, crop, {}, at, 1, false); } for (int k = 0; k < clicks; ++k) { frame (page, crop, {}, at, 1, true); (clicks > 1 ? ar : al).onStep (clicks > 1 ? 1 : -1); ready(); page = w.shot (1.0f); for (int i = 0; i < 7; ++i) frame (page, crop, {}, at, 1, i == 0); } }
            visit (w, crop, at, P (b.getCentreX(), b.getCentreY()) - o, P (b.getRight() - 250, b.getBottom() + 4) - o, [&] { box.showPopup(); }, { { 1, 0 }, { 4, 0 }, { 13, 0 } }, true, ready);
        }
        {
            Win w (sA, sB); w.add (2, "Filter"); w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); pg.select (2, 0); pump(); auto& c = pg.cardForTests(); live (c, 2); c.waveForTests().waitForTests(); auto& box = c.modeForTests(); const auto b = w.ed->getLocalArea (&box, box.getLocalBounds()).toFloat(); const juce::Rectangle<int> crop (540, (int) b.getY() - 60, W, H); const P o ((float) crop.getX(), (float) crop.getY());
            visit (w, crop, { 400, 430 }, P (b.getCentreX(), b.getCentreY()) - o, P (b.getRight() - 190, b.getBottom() + 4) - o, [&] { box.showPopup(); }, { { 2, 2 }, { 1, 1 } }, true, [&] { pump (200); live (c, 1); c.waveForTests().waitForTests(); }, 1, P (-1, b.getBottom() + 34 - o.y), { { 2, 2 }, { 4, 4 } });
        }
        {   // milliseconds or a note, by the caret of a time knob
            Win w (sA, sB); w.add (0, "Delay"); w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); pg.select (0, 0); pump(); auto& c = pg.cardForTests(); auto ready = [&] { live (c, 2.2); c.waveForTests().waitForTests(); }; ready(); std::vector<ArcKnob*> ks; findAll (c, ks); ArcKnob* k = nullptr; for (auto* q : ks) if (q->onCaret && k == nullptr) k = q;
            const auto b = w.ed->getLocalArea (k, k->getLocalBounds()).toFloat(); const juce::Rectangle<int> crop (0, w.ed->getHeight() - H, W, H); const P o ((float) crop.getX(), (float) crop.getY()); const P caret = P (b.getCentreX() + 30, b.getBottom() - 14) - o, m (b.getX() - o.x + 4, b.getY() - o.y - 262);
            visit (w, crop, { 560, 440 }, caret, m, [&] { k->onCaret(); }, { { 0, 0, { 128, 190 } }, { 0, 0, { 128, 163 } }, { 0, 0, { 52, 136 } }, { 0, 0, { 142, 136 } } }, true, [&] { pump (200); ready(); });
        }
        std::cout << no << " frames" << std::endl;
    }
    if (on ("times"))   // how long one picture takes, at the size it has on the page and twice the pixels
    {
        for (auto& info : ss::effectList()) { auto fx = ss::createEffect (info.name); for (int m = 0; m < juce::jlimit (1, 16, fx->modes.size()); ++m) { fx->mode = m; if (! fxart::isLive (*fx)) continue; if (info.name == "Reverb") fx->params[0].value = 0.95f; fxart::Live l; l.v = fxart::liveValues (*fx); l.mode = m; l.T = 3; l.age[0] = 0.2; juce::Image im (juce::Image::RGB, 890, 512, true); double best = 1e9; for (int k = 0; k < 5; ++k) { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2)); const double t = juce::Time::getMillisecondCounterHiRes(); fxart::drawLive (g, { 0, 0, 445, 256 }, info.name, juce::Colour (0xffb466e0), l); best = juce::jmin (best, juce::Time::getMillisecondCounterHiRes() - t); l.T += 0.1; } std::cout << "  " << info.name << " " << fx->modes[m] << ": " << juce::String (best, 1) << " ms" << std::endl; } }
    }
    return 0;
}
