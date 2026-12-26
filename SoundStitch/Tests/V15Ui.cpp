// V15: an effect's page opens by itself, Reset, the light in every clickable word, and a hint over everything one can touch
#include "../Source/PluginEditor.h"
#include "../Source/Panels.h"
#include "../Source/Hints.h"
#include "../Source/NightIcons.h"
#include <iostream>
#include <set>
using namespace ss::ui;
namespace
{
int bad = 0; void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl; if (! ok) ++bad; }
void pump (int ms = 30) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
template <class T> T* find (juce::Component& c) { if (auto* t = dynamic_cast<T*> (&c)) return t; for (auto* k : c.getChildren()) if (auto* t = find<T> (*k)) return t; return nullptr; }
void savePng (const juce::Image& i, const juce::File& f) { f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (i, o); }
ss::Sound made (int which) { ss::Sound s; const double sr = 44100; const int n = (int) (sr * (which ? 1.7 : 0.35)); s.audio.setSize (2, n); double ph = 0; for (int i = 0; i < n; ++i) { const double t = i / sr, f = which ? 55 : 48 + 160 * std::exp (-t * 30); ph += juce::MathConstants<double>::twoPi * f / sr; for (int c = 0; c < 2; ++c) s.audio.setSample (c, i, (float) (0.8 * std::sin (ph) * std::exp (-t * (which ? 1.4 : 9)))); } s.sampleRate = sr; s.name = which ? "808" : "Kick"; return s; }
struct Win
{
    SoundStitchProcessor p; std::unique_ptr<juce::AudioProcessorEditor> ed; SoundStitchEditor* e = nullptr;
    Win() { p.setSoundForTests (0, made (0)); p.setSoundForTests (1, made (1)); p.prepareToPlay (44100.0, 512); p.renderNow(); ed.reset (p.createEditor()); e = dynamic_cast<SoundStitchEditor*> (ed.get()); ed->setVisible (true); ed->addToDesktop (0); e->syncForTests(); pump (80); }
    EffectsPage& page() { return *find<EffectsPage> (*e); }
    ss::Chain& chain (int c) { auto& s = p.editSettings(); return c == 0 ? s.chainA : c == 1 ? s.chainB : s.chainC; }
    juce::Image shot (float sc = 1.0f) { return ed->createComponentSnapshot (ed->getLocalBounds(), true, sc); }
};
// everything on this page that can be turned, pushed or clicked, and has no hint
void without (juce::Component& c, const juce::String& where, std::set<juce::String>& out)
{
    if (! c.isVisible() || c.getWidth() < 2 || c.getHeight() < 2) return; const bool thing = dynamic_cast<juce::Slider*> (&c) != nullptr || dynamic_cast<juce::Button*> (&c) != nullptr || dynamic_cast<Segmented*> (&c) != nullptr || dynamic_cast<juce::ComboBox*> (&c) != nullptr;
    if (thing) { juce::String w; for (auto* q = &c; q != nullptr && w.isEmpty(); q = q->getParentComponent()) { w = Hints::of (*q); if (q->getWidth() > 600) break; } if (w.isEmpty()) out.insert (where + ": " + c.getName() + " [" + (dynamic_cast<juce::Slider*> (&c) ? "slider" : dynamic_cast<juce::Button*> (&c) ? "button" : "choice") + "]"); }
    for (auto* k : c.getChildren()) without (*k, where, out);
}
}
int v15UiTests (const juce::String& pictures)
{
    nightMode() = true; bad = 0; std::cout << "V15 page: hints over everything" << std::endl;
    {
        Win w; std::set<juce::String> none; const char* tabs[] { "Stitch", "Blend", "FX", "Instrument" };
        for (int simple = 1; simple >= 0; --simple) { w.e->setSimpleForTests (simple == 1); for (int t = 0; t < 4; ++t) { w.e->showTab (t); w.e->syncForTests(); pump (60); if (auto* a = simple ? nullptr : find<AdvancedStrip> (*w.e)) for (int k = 0; k < 3; ++k) { std::vector<AdvancedStrip*> all; std::function<void (juce::Component&)> go = [&] (juce::Component& c) { if (auto* q = dynamic_cast<AdvancedStrip*> (&c); q != nullptr && q->isShowing()) all.push_back (q); for (auto* z : c.getChildren()) go (*z); }; go (*w.e); for (auto* q : all) q->choose (k); without (*w.e, tabs[t], none); juce::ignoreUnused (a); } without (*w.e, tabs[t], none); } }
        w.e->showTab (2); auto& pg = w.page(); for (auto& e : ss::effectList()) { w.p.edit ([&] (ss::Settings& s) { s.chainC.effects.clear(); s.chainC.effects.push_back (ss::createEffect (e.name)); }); w.e->syncForTests(); pg.select (2, 0); pump (20); without (pg, e.name, none); }
        for (auto& s : none) std::cout << "        without: " << s << std::endl; check (none.empty(), "everything that can be turned or clicked says what it does (" + juce::String ((int) none.size()) + " do not)");
    }
    std::cout << "V15 page: Reset" << std::endl;
    {
        Win w; w.e->showTab (2); auto& pg = w.page(); w.p.edit ([] (ss::Settings& s) { for (auto* n : { "Distortion", "EQ", "Reverb" }) s.chainC.effects.push_back (ss::createEffect (n)); s.chainA.effects.push_back (ss::createEffect ("Clipper")); }); w.e->syncForTests(); pump (600);
        auto has = [] (juce::PopupMenu m, const juce::String& t) { juce::PopupMenu::MenuItemIterator it (m); while (it.next()) if (it.getItem().text == t) return true; return false; }; auto& C = pg.chainForTests (2); auto& A = pg.chainForTests (0); auto& B = pg.chainForTests (1);
        check (has (C.menuFor (1), "Remove this effect") && has (C.menuFor (1), "Reset effects") && has (C.listMenu(), "Reset effects") && ! has (B.listMenu(), "Reset effects"), "the menu says Remove this effect and Reset effects, also under the list; not where there is nothing");
        check (pg.resetForTests (2).isVisible() && pg.resetForTests (0).isVisible() && ! pg.resetForTests (1).isVisible() && ! pg.resetForTests (2).getBounds().intersects (pg.nameForTests (2).getBounds()), "the word Reset stands beside how many there are, only where there are some");
        pg.select (2, 1); pump (30); C.menuPicked (1, 7); pump (60); check (w.chain (2).effects.empty() && w.chain (0).effects.size() == 1 && ! pg.pageOpen(), "Reset effects: all of this sound's are gone, the others stay, and every effect is there again");
        w.p.undo(); w.e->syncForTests(); pump (30); check (w.chain (2).effects.size() == 3 && w.chain (2).effects[1]->type == "EQ", "Undo brings them back"); pump (560); pg.resetForTests (0).triggerClick(); pump (60); check (w.chain (0).effects.empty() && w.chain (2).effects.size() == 3 && ! pg.resetForTests (0).isVisible(), "the word Reset does the same"); juce::ignoreUnused (A);
        if (pictures.isNotEmpty()) savePng (w.shot (2.0f), juce::File (pictures).getChildFile ("V15 FX.png"));
    }
    std::cout << "V15 page: the light in the words" << std::endl;
    {
        Win w; w.e->setSimpleForTests (false); w.e->showTab (0); w.e->syncForTests(); pump (100); if (pictures.isNotEmpty()) savePng (w.shot (2.0f), juce::File (pictures).getChildFile ("V15 Stitch.png"));
        juce::Image im (juce::Image::ARGB, 900, 60, true); juce::Graphics g (im); g.fillAll (juce::Colours::black); WordLight l; auto lit = [&] (int side) { l = {}; l.hover (true); l.on = 1.0f; std::vector<float> xs; for (int k = 0; k < 6; ++k) { l.since = juce::Time::getMillisecondCounterHiRes() * 0.001 - 0.30 - 0.10 * k; g.fillAll (juce::Colours::black); drawLitWord (g, { 300, 10, 300, 40 }, "Combined Sound", body (30.0f, true), juce::Justification::centredLeft, juce::Colours::white.withAlpha (0.3f), juce::Colours::purple, side, l); double s = 0, m = 0; for (int x = 0; x < 900; ++x) for (int y = 0; y < 60; ++y) { const double b = im.getPixelAt (x, y).getBrightness(); if (b > 0.75) { s += b * x; m += b; } } xs.push_back ((float) (s / juce::jmax (1.0, m))); } return xs; };
        const auto a = lit (-1), b = lit (1); check (a[1] > a[4] + 20 && b[4] > b[1] + 20, "on the left the light runs to the left, on the right to the right"); juce::Component top, one; top.setSize (1000, 100); one.setBounds (100, 0, 800, 50); top.addAndMakeVisible (one); check (wordSide (one, 300) == -1 && wordSide (one, 500) == 1, "the window's own middle decides");
    }
    std::cout << (bad == 0 ? "ALL V15 PAGE TESTS PASSED" : juce::String (bad) + " V15 PAGE TESTS FAILED") << std::endl; return bad;
}
