// V13, the next edition: the FX page with every effect on it and the dragging, the light before a sound is loaded, how a hit moves the Distortion's pictures. And pictures of them.
#include "../Source/PluginEditor.h"
#include "../Source/Panels.h"
#include <iostream>
using namespace ss::ui;
namespace
{
int bad = 0; void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl; if (! ok) ++bad; }
void pump (int ms = 30) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
template <class T> T* find (juce::Component& c) { if (auto* t = dynamic_cast<T*> (&c)) return t; for (auto* k : c.getChildren()) if (auto* t = find<T> (*k)) return t; return nullptr; }
template <class T> void findAll (juce::Component& c, std::vector<T*>& out) { if (auto* t = dynamic_cast<T*> (&c)) out.push_back (t); for (auto* k : c.getChildren()) findAll<T> (*k, out); }
void savePng (const juce::Image& i, const juce::File& f) { f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (i, o); }
ss::Sound made (int which) { ss::Sound s; const double sr = 44100; const int n = (int) (sr * (which ? 1.7 : 0.35)); s.audio.setSize (2, n); double ph = 0; for (int i = 0; i < n; ++i) { const double t = i / sr, f = which ? 55 : 48 + 160 * std::exp (-t * 30); ph += juce::MathConstants<double>::twoPi * f / sr; for (int c = 0; c < 2; ++c) s.audio.setSample (c, i, (float) (std::sin (ph) * std::exp (-t * (which ? 2.0 : 9.0)) * 0.8)); } s.sampleRate = sr; s.name = which ? "Long one" : "Short one"; s.analysis = ss::analyse (s.audio, sr); return s; }
struct Win
{
    SoundStitchProcessor p; std::unique_ptr<juce::AudioProcessorEditor> ed; SoundStitchEditor* e = nullptr;
    explicit Win (bool sounds = true) { if (sounds) { p.setSoundForTests (0, made (0)); p.setSoundForTests (1, made (1)); } p.prepareToPlay (44100.0, 512); if (sounds) p.renderNow(); ed.reset (p.createEditor()); e = dynamic_cast<SoundStitchEditor*> (ed.get()); ed->setVisible (true); ed->addToDesktop (0); e->syncForTests(); pump(); }
    ss::Chain& chain (int c) { auto& s = p.editSettings(); return c == 0 ? s.chainA : c == 1 ? s.chainB : s.chainC; }
    juce::String names (int c) { juce::StringArray a; for (auto& f : chain (c).effects) a.add (f->type); return a.joinIntoString (" "); }
    ss::Effect& add (int c, const juce::String& n) { chain (c).effects.push_back (ss::createEffect (n)); return *chain (c).effects.back(); }
    void sync() { p.settingsChanged(); e->syncForTests(); pump(); }
    EffectsPage& page() { return *find<EffectsPage> (*e); }
    juce::Image shot (float sc = 1.0f) { return ed->createComponentSnapshot (ed->getLocalBounds(), true, sc); }
};
using P = juce::Point<float>;
juce::MouseEvent mouse (juce::Component& c, P at, P down, bool moved, int clicks = 1) { const auto t = juce::Time::getCurrentTime(); return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier), 1, 0, 0, 0, 0, &c, &c, t, down, t, clicks, moved); }
void steps (FxShelf& s, double secs) { for (int i = 0; i < (int) std::ceil (secs * 60); ++i) s.step (1.0 / 60.0); }
void rows (EffectsPage& pg, int n = 30) { for (int i = 0; i < n; ++i) for (int c = 0; c < 3; ++c) pg.chainForTests (c).stepRows(); }
int numberOf (const juce::String& n) { for (int i = 0; i < FxShelf::count(); ++i) if (FxShelf::nameOf (i) == n) return i; return -1; }
P plusOf (EffectsPage& pg, int c) { auto& v = pg.chainForTests (c); return pg.shelfForTests().getLocalPoint (&v, v.plusAt().toFloat()); }
void lift (EffectsPage& pg, const juce::String& n, P to) { auto& s = pg.shelfForTests(); const P a = s.iconAt (numberOf (n)); s.mouseDown (mouse (s, a, a, false)); for (int i = 1; i <= 8; ++i) { s.mouseDrag (mouse (s, a + (to - a) * (float) i / 8.0f, a, true)); s.step (1.0 / 60); } steps (s, 0.4); rows (pg); }
void let (EffectsPage& pg, P at) { auto& s = pg.shelfForTests(); s.mouseUp (mouse (s, at, at, true)); }
void drag (EffectsPage& pg, const juce::String& n, P to) { lift (pg, n, to); let (pg, to); steps (pg.shelfForTests(), 0.6); rows (pg); }
void clickRow (EffectsPage& pg, int c, int row, int clicks = 1) { auto& v = pg.chainForTests (c); const auto b = v.rowBounds (row); if (auto* r = v.getComponentAt (b.getX() + 100, b.getY() + 15)) { r->mouseDown (mouse (*r, { 100, 15 }, { 100, 15 }, false, clicks)); r->mouseUp (mouse (*r, { 100, 15 }, { 100, 15 }, false, clicks)); } }
}
int v13MoreTests()
{
    nightMode() = true; bad = 0; std::cout << "V13 page: every effect, and dragging one onto a plus sign" << std::endl;
    {
        Win w; w.e->showTab (2); pump(); auto& pg = w.page(); auto& s = pg.shelfForTests(); steps (s, 2.0);
        const auto& list = ss::effectList(); bool all = FxShelf::count() == (int) list.size(); for (auto& e : list) all = all && numberOf (e.name) >= 0; check (all, "all " + juce::String ((int) list.size()) + " effects are there");
        bool hits = true, in = true; for (int i = 0; i < s.count(); ++i) { const auto c = s.iconAt (i); hits = hits && s.itemAt (c) == i && s.hitTest ((int) c.x, (int) c.y); in = in && c.x > 30 && c.x < (float) s.getWidth() - 100 && c.y > (float) pg.chainForTests (0).getBottom() && c.y < (float) s.getHeight() - 30; } check (hits && in && ! s.hitTest (20, 20) && ! pg.pageOpen(), "each can be taken hold of, all below the three lists; no effect's page is open");
        lift (pg, "Distortion", plusOf (pg, 0)); check (s.carriesForTests() && pg.chainForTests (0).offered() == 0 && pg.chainForTests (1).offered() < 0 && w.names (0).isEmpty(), "held over Sound A's plus: nothing is added yet"); let (pg, plusOf (pg, 0)); steps (s, 0.6);
        check (! s.carriesForTests() && w.names (0) == "Distortion" && w.names (1).isEmpty() && w.names (2).isEmpty() && ! pg.pageOpen(), "let go: it is Sound A's, and the list stays"); w.e->syncForTests(); pump();
        drag (pg, "Reverb", plusOf (pg, 2)); drag (pg, "Filter", plusOf (pg, 1)); drag (pg, "Splitter L/M/H", plusOf (pg, 2)); check (w.names (0) == "Distortion" && w.names (1) == "Filter" && w.names (2) == "Reverb Splitter L/M/H", "one after the other: " + w.names (0) + " | " + w.names (1) + " | " + w.names (2));
        pump (560); { auto& v = pg.chainForTests (2); drag (pg, "EQ", s.getLocalPoint (&v, P (150, 42))); check (w.names (2) == "Reverb EQ Splitter L/M/H", "over the effects that are there: it goes between them (" + w.names (2) + ")"); }
        const auto before = w.names (0) + w.names (1) + w.names (2); drag (pg, "Chorus", { (float) s.getWidth() * 0.5f, (float) s.getHeight() - 20 }); check (w.names (0) + w.names (1) + w.names (2) == before && ! s.carriesForTests(), "let go somewhere else: nothing happens");
        w.p.undo(); w.e->syncForTests(); pump(); check (w.names (2) == "Reverb Splitter L/M/H", "undo takes the last one away");
        clickRow (pg, 0, 0); pump (60); steps (s, 0.6); check (pg.pageOpen() && s.isAway() && pg.cardForTests().isShowing() && pg.cardForTests().knobForTests ("DRIVE") != nullptr && ! s.hitTest ((int) s.iconAt (3).x, (int) s.iconAt (3).y), "a click on it in its list: its page, and the others are gone");
        clickRow (pg, 1, 0); pump (60); check (pg.pageOpen() && pg.cardForTests().knobForTests ("CUTOFF") != nullptr, "another one: that one's page");
        { auto& v = pg.chainForTests (0); const P e (200, (float) v.getHeight() - 6); v.mouseUp (mouse (v, e, e, false)); pump (60); steps (s, 0.6); } check (! pg.pageOpen() && ! pg.cardForTests().isShowing(), "a click where nothing is: every effect again");
        clickRow (pg, 1, 0); steps (s, 0.6); clickRow (pg, 1, 0); steps (s, 0.6); check (! pg.pageOpen(), "a second click on the same one closes its page"); clickRow (pg, 1, 0); steps (s, 0.6); clickRow (pg, 1, 0, 2); check (pg.pageOpen(), "a double click does not");
        { auto& c = pg.cardForTests(); auto* k = c.knobForTests ("CUTOFF"); auto pt = [&] (P p) { return mouse (c, p, p, false).getEventRelativeTo (&c); }; const auto near_ = k->getBounds().toFloat().getBottomLeft() + P (-6, 0); pg.mouseUp (pt (near_)); check (pg.pageOpen(), "a near miss of a knob does not close it"); }
        w.p.edit ([] (ss::Settings& st) { st.chainA.effects.clear(); st.chainB.effects.clear(); st.chainC.effects.clear(); }); w.e->syncForTests(); pump (60); check (! pg.pageOpen(), "the last effect is gone: every effect again");
        w.p.edit ([] (ss::Settings& st) { for (int i = 0; i < 7; ++i) st.chainB.effects.push_back (ss::createEffect ("Chorus")); }); w.e->syncForTests(); pump (60); steps (s, 1.5); bool below = true, inside = true; for (int i = 0; i < s.count(); ++i) { below = below && s.iconAt (i).y - 15 > plusOf (pg, 1).y + 10; inside = inside && s.iconAt (i).y + 15 < (float) s.getHeight(); } check (below && inside, "seven effects in one list: the others move down, and all stay in view");
    }
    std::cout << "V13 page: the light before a sound is loaded" << std::endl;
    {
        Win w (false); std::vector<OpeningLight*> all; findAll<OpeningLight> (*w.e, all); int on = 0; for (auto* l : all) on += l->isShowing() && l->wantedForTests(); check (on == 3, "Stitch: three lights (" + juce::String (on) + ")");
        w.e->showTab (1); pump(); on = 0; for (auto* l : all) on += l->isShowing(); check (on == 3, "Blend: three"); w.e->showTab (3); pump(); on = 0; for (auto* l : all) on += l->isShowing(); check (on == 3, "Instrument: three"); w.e->showTab (0); pump (120);
        w.p.setSoundForTests (0, made (0)); w.sync(); on = 0; for (auto* l : all) if (l->isShowing()) { on += l->wantedForTests(); for (int i = 0; i < 60; ++i) l->step (1.0 / 60); } int left = 0; for (auto* l : all) left += l->isShowing(); check (on == 1 && left == 1, "Sound A is loaded: its light and the one under both go out, Sound B's stays (" + juce::String (on) + ", " + juce::String (left) + ")");
        std::vector<SoundPanel*> ps; findAll<SoundPanel> (*w.e, ps); bool plain = true; for (auto* q : ps) if (q->isShowing() && ! q->lightForTests().isShowing()) plain = plain && q->waveView().isVisible() && ! q->waveView().isTransformed(); check (plain, "and its waveform stands where it belongs");
        w.p.setSoundForTests (1, made (1)); w.p.renderNow(); w.sync(); pump (100); for (auto* l : all) if (l->isShowing()) for (int i = 0; i < 60; ++i) l->step (1.0 / 60); left = 0; for (auto* l : all) left += l->isShowing(); check (left == 0, "both loaded: no light is left (" + juce::String (left) + ")");
        Win q; std::vector<OpeningLight*> none; findAll<OpeningLight> (*q.e, none); left = 0; for (auto* l : none) left += l->isShowing(); check (left == 0, "opened with sounds: no light at all");
    }
    std::cout << "V13 page: a hit moves the Distortion's picture" << std::endl;
    {
        Win w; w.add (0, "Distortion"); w.sync(); w.e->showTab (2); pump(); auto& pg = w.page(); pg.select (0, 0); pump (40); auto& a = pg.cardForTests().animForTests(); auto& l = a.liveForTests(); a.steppedForTests = true; const auto& modes = w.chain (0).effects[0]->modes; bool ways = true; juce::StringArray open;
        for (int m = 0; m < modes.size(); ++m) { w.p.edit ([m, &w] (ss::Settings&) { w.chain (0).effects[0]->typeChosen (m); }); w.sync(); ways = ways && l.way == fxart::distortionWay (m); if (l.way == 0) open.add (modes[m]); } check (ways && modes.size() == 16, "every type has its own way" + (open.isEmpty() ? juce::String() : " (not chosen yet: " + open.joinIntoString (", ") + ")"));
        w.p.edit ([&w] (ss::Settings&) { w.chain (0).effects[0]->typeChosen (0); }); w.sync(); for (int i = 0; i < 300; ++i) a.advance (1.0 / 60); const int h0 = l.hits; ++w.p.notesPlayed; a.advance (1.0 / 60); check (l.hits == h0 + 1 && l.age[0] < 0.05, "a note is a hit"); double top = 0; w.p.loudness = 0.2f; for (int i = 0; i < 10; ++i) { a.advance (1.0 / 60); top = juce::jmax (top, l.level); } w.p.loudness = 0.0f; for (int i = 0; i < 120; ++i) a.advance (1.0 / 60); check (top > 0.95 && l.level < 0.05, "it follows how loud it is: " + juce::String (top, 2) + ", then " + juce::String (l.level, 2));
        const int h1 = l.hits; w.p.loudness = 0.2f; for (int i = 0; i < 600; ++i) a.advance (1.0 / 60); check (l.hits == h1, "a long note: no other hits while it sounds"); w.p.loudness = 0.0f; for (int i = 0; i < 600; ++i) a.advance (1.0 / 60); check (l.hits >= h1 + 3, "nothing plays: now and then one, to show it"); check (std::isfinite (l.rush) && l.rush > 0, "rush " + juce::String (l.rush, 1));
        juce::MidiBuffer mb; mb.addEvent (juce::MidiMessage::noteOn (1, 60, 1.0f), 0); juce::AudioBuffer<float> b (2, 512); w.p.processBlock (b, mb); for (int i = 0; i < 4; ++i) { mb.clear(); w.p.processBlock (b, mb); } check (w.p.loudness.load() > 0.01f, "the plugin says how loud it is: " + juce::String (w.p.loudness.load(), 3));
    }
    std::cout << (bad == 0 ? "ALL PAGE TESTS OF THE NEXT EDITION PASSED" : juce::String (bad) + " FAILED") << std::endl; return bad;
}
int v13MoreShots (const juce::File& dir, const juce::String& what)
{
    juce::ScopedJuceInitialiser_GUI gui; nightMode() = true;
    if (what.contains ("light")) { Win w (false); std::vector<OpeningLight*> all; findAll<OpeningLight> (*w.e, all); double t = 0; for (const double at : { 0.6, 1.2, 2.2, 7.4, 10.8 }) { while (t < at) { for (auto* l : all) l->step (1.0 / 60); t += 1.0 / 60; } savePng (w.shot(), dir.getChildFile ("Opening " + juce::String (at, 1) + " s.png")); } for (auto* l : all) l->hold (true); for (int i = 0; i < 60; ++i) for (auto* l : all) l->step (1.0 / 60); savePng (w.shot(), dir.getChildFile ("Opening, a file held over it.png"));
        w.p.setSoundForTests (0, made (0)); w.sync(); for (int i = 0; i < 9; ++i) for (auto* l : all) if (l->isShowing()) l->step (1.0 / 60); savePng (w.shot(), dir.getChildFile ("Opening, a sound comes up.png")); for (int i = 0; i < 60; ++i) for (auto* l : all) if (l->isShowing()) l->step (1.0 / 60); savePng (w.shot(), dir.getChildFile ("Opening, Sound A is there.png")); w.e->showTab (3); pump(); savePng (w.shot(), dir.getChildFile ("Opening, Instrument.png"));
        const double t0 = juce::Time::getMillisecondCounterHiRes(); juce::Image im (juce::Image::ARGB, 1440, 996, true); juce::Graphics g (im); auto* l = all.front(); for (auto* q : all) if (q->wantedForTests() && q->getHeight() > 200) l = q; for (int i = 0; i < 60; ++i) { l->step (1.0 / 60); l->paint (g); } std::cout << "speed: one light " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) / 60, 2) << " ms a picture" << std::endl; }
    if (what.contains ("shelf")) { Win w; w.e->showTab (2); pump(); auto& pg = w.page(); auto& s = pg.shelfForTests(); savePng ((steps (s, 0.35), w.shot()), dir.getChildFile ("FX 1 coming in.png")); steps (s, 2); savePng (w.shot(), dir.getChildFile ("FX 2.png")); lift (pg, "Distortion", (s.iconAt (0) + plusOf (pg, 0)) * 0.5f); savePng (w.shot(), dir.getChildFile ("FX 3 carried.png")); { auto to = plusOf (pg, 0); s.mouseDrag (mouse (s, to, { 0, 0 }, true)); steps (s, .4); rows (pg); savePng (w.shot(), dir.getChildFile ("FX 4 over the plus.png")); let (pg, to); steps (s, .12); savePng (w.shot(), dir.getChildFile ("FX 5 landing.png")); steps (s, .6); rows (pg); }
        drag (pg, "Reverb", plusOf (pg, 2)); drag (pg, "Filter", plusOf (pg, 1)); drag (pg, "EQ", plusOf (pg, 2)); drag (pg, "Delay", plusOf (pg, 2)); steps (s, 1); savePng (w.shot(), dir.getChildFile ("FX 6 some.png")); { auto& v = pg.chainForTests (2); lift (pg, "Chorus", s.getLocalPoint (&v, P (150, 42))); savePng (w.shot(), dir.getChildFile ("FX 7 between.png")); let (pg, { 10, 900 }); steps (s, 1); rows (pg); } clickRow (pg, 0, 0); steps (s, .6); pump (60); savePng (w.shot(), dir.getChildFile ("FX 8 a page.png")); for (int i = 0; i < 6; ++i) w.add (2, "Chorus"); w.sync(); pg.openPage (false); steps (s, 1.5); savePng (w.shot(), dir.getChildFile ("FX 9 many.png")); }
    if (what.contains ("list")) for (auto& i : ss::effectList()) { auto f = ss::createEffect (i.name); std::cout << i.name << " [" << f->modes.joinIntoString (", ") << "] mode " << f->mode << ":"; for (auto& q : f->params) std::cout << " " << q.name << "=" << q.value; if (auto* c = dynamic_cast<ss::ConvolveEffect*> (f.get())) for (int m = 0; m < c->modes.size(); ++m) { c->typeChosen (m); std::cout << std::endl << "   " << c->modes[m] << ":"; for (int k = 0; k < 8; ++k) { c->choose (k); std::cout << " " << c->soundName() << ","; } } std::cout << std::endl; }
    if (what.contains ("hits"))   // the Distortion's sixteen, just after a hit and at rest
        for (const bool rest : { false, true }) { juce::Image im (juce::Image::RGB, 4 * 372, 4 * 246, true); juce::Graphics g (im); g.fillAll (juce::Colour (0xff050506)); auto fx = ss::createEffect ("Distortion"); fx->params[0].setNormalised (0.6f); for (int m = 0; m < 16; ++m) { fx->typeChosen (m); FxAnim a; a.steppedForTests = true; a.setSize (360, 208); a.show (fx.get(), juce::Colour (0xffe4574e)); for (int i = 0; i < 60 * (rest ? 4 : 2) + (rest ? 40 : 28); ++i) a.advance (1.0 / 60); juce::Graphics::ScopedSaveState k (g); g.setOrigin ((m % 4) * 372 + 6, (m / 4) * 246 + 6); a.paint (g); g.setColour (juce::Colours::white); g.setFont (body (13.0f)); g.drawText (fx->modes[m], 4, 212, 300, 20, juce::Justification::centredLeft); } savePng (im, dir.getChildFile (rest ? "Distortion at rest.png" : "Distortion on a hit.png")); }
    return 0;
}
