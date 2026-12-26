// V15: an effect's page opens by itself, Reset, the light in every clickable word, and a hint over everything one can touch
#include "../Source/PluginEditor.h"
#include "../Source/Panels.h"
#include "../Source/Hints.h"
#include "../Source/NightIcons.h"
#include "../Source/FxEditor.h"
#include "../Source/FxViews.h"
#include "../Source/Tones.h"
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
    std::cout << "V15 page: the signs over a selection" << std::endl;
    for (int simple = 1; simple >= 0; --simple)
    {
        Win w; w.e->setSimpleForTests (simple == 1); w.e->showTab (0); w.e->syncForTests(); pump (100); std::vector<WaveView*> waves; std::function<void (juce::Component&)> go = [&] (juce::Component& c) { if (! c.isVisible()) return; if (auto* v = dynamic_cast<WaveView*> (&c)) waves.push_back (v); for (auto* k : c.getChildren()) go (*k); }; go (*w.e); juce::StringArray wrong; const juce::String how = simple ? "Simple" : "Advanced";
        for (size_t n = 0; n < waves.size(); ++n)
        {
            auto& v = *waves[n]; const double a0 = v.getViewStart(), b0 = v.getViewEnd(); v.setSelection (a0 + (b0 - a0) * 0.30, a0 + (b0 - a0) * 0.62); auto& bar = v.editBarForTests(); float last = -1; for (int i = 0; i < 8; ++i) { const auto c = v.editSignForTests (i); if (c.getX() < last - 0.6f || c.getX() < 0 || c.getRight() > (float) v.getWidth() + 1.0f || c.getBottom() > (float) v.getHeight()) wrong.add (juce::String ((int) n) + ":" + juce::String (i)); last = c.getRight(); if (bar.hitTest ((int) c.getCentreX(), (int) c.getCentreY()) == false) wrong.add ("not clickable " + juce::String (i)); }
            if (bar.hitTest (v.getWidth() / 2, v.getHeight() - 24)) wrong.add ("in the way of the waveform"); auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto at = v.editSignForTests (n == 0 ? 3 : n == 1 ? 5 : 0).getCentre(); const auto now = juce::Time::getCurrentTime(); const juce::MouseEvent e (src, at, {}, 0, 0, 0, 0, 0, &bar, &bar, now, at, now, 1, false); bar.mouseMove (e);
        }
        check (waves.size() >= 3 && wrong.isEmpty(), how + ": eight signs on each of " + juce::String ((int) waves.size()) + " waveforms, side by side, inside it, and the rest of it stays free " + wrong.joinIntoString (", ")); pump (260); if (pictures.isNotEmpty()) savePng (w.shot (2.0f), juce::File (pictures).getChildFile ("V15 Signs " + how + ".png"));
        auto& v = *waves[0]; auto& bar = v.editBarForTests(); auto src = juce::Desktop::getInstance().getMainMouseSource(); auto click = [&] (int i) { const auto at = v.editSignForTests (i).getCentre(); const auto now = juce::Time::getCurrentTime(); const juce::MouseEvent e (src, at, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, &bar, &bar, now, at, now, 1, false); bar.mouseDown (e); bar.mouseUp (e); };
        int done = 0; const auto real = v.onApplyEdit; v.onApplyEdit = [&done, real] (const ss::Edit& q) { ++done; real (q); }; const auto edits = [&] { return done; }; const int before = edits(); click (5); pump (30); const int one = edits(); click (0); pump (400); check (one == before + 1 && edits() == before + 2 && ! v.hasSelection() && ! bar.isVisible(), how + ": Silence and Cut do it, and with the selection the signs go too");
    }
    std::cout << "V15 page: the chosen name grows" << std::endl;
    {
        Win w; w.e->setSimpleForTests (false); w.e->showTab (0); w.e->syncForTests(); pump (100); auto& a = *find<AdvancedStrip> (*w.e); a.settleForTests(); const float big = a.size (0), small = a.size (1); a.choose (1); const float start = a.size (0); a.settleForTests(); bool inside = true; for (int k = 0; k < 3; ++k) { a.choose (k); a.settleForTests(); for (int i = 0; i < 3; ++i) inside = inside && a.word (i).getY() >= 0 && a.word (i).getBottom() <= AdvancedStrip::height && (i == 0 || a.word (i).getY() >= a.word (i - 1).getBottom() - 1); }
        check (small >= 32.0f && big > 45.0f && big < 47.0f && std::abs (start - big) < 0.5f && inside, "from " + juce::String (small, 0) + " to " + juce::String (big, 0) + ", it starts where it was, and all three always fit"); a.choose (1); a.settleForTests(); pump (40); if (pictures.isNotEmpty()) savePng (w.shot (2.0f), juce::File (pictures).getChildFile ("V15 Names.png"));
    }
    std::cout << "V15 page: Export is white, the gear turns, the polarity swings" << std::endl;
    {
        Win w; w.e->showTab (0); w.e->syncForTests(); pump (80); NightButton* ex = nullptr; PolarityButton* po = nullptr; std::vector<FlatButton*> flats; std::function<void (juce::Component&)> go = [&] (juce::Component& c) { if (auto* b = dynamic_cast<NightButton*> (&c); b != nullptr && b->getButtonText() == "Export" && b->isShowing()) ex = b; if (auto* f = dynamic_cast<FlatButton*> (&c); f != nullptr && f->icon == FlatButton::gear && f->isShowing()) flats.push_back (f); if (auto* q = dynamic_cast<PolarityButton*> (&c); q != nullptr && po == nullptr && q->isShowing()) po = q; for (auto* k : c.getChildren()) go (*k); }; go (*w.e);
        auto grey = [] (juce::Component& c) { const auto im = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f); double colour = 0, all = 0; for (int y = 0; y < im.getHeight(); ++y) for (int x = 0; x < im.getWidth(); ++x) { const auto p = im.getPixelAt (x, y); const int hi = juce::jmax (p.getRed(), p.getGreen(), p.getBlue()), lo = juce::jmin (p.getRed(), p.getGreen(), p.getBlue()); colour += hi - lo; all += hi; } return all > 0 ? colour / all : 1.0; };
        check (ex != nullptr && grey (*ex) < 0.12, "Export has no colour of its own (" + juce::String (ex != nullptr ? grey (*ex) : 1.0, 3) + ")");
        auto src = juce::Desktop::getInstance().getMainMouseSource(); auto at = [&] (juce::Component& c) { const auto now = juce::Time::getCurrentTime(); return juce::MouseEvent (src, c.getLocalBounds().getCentre().toFloat(), {}, 0, 0, 0, 0, 0, &c, &c, now, {}, now, 1, false); }; if (ex != nullptr) { ex->mouseEnter (at (*ex)); pump (420); check (grey (*ex) > 0.18, "under the mouse it has (" + juce::String (grey (*ex), 3) + ")"); ex->mouseExit (at (*ex)); }
        const auto still = [] (juce::Component& c) { return c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f); }; auto apart = [] (const juce::Image& a, const juce::Image& b) { double q = 0; for (int y = 0; y < a.getHeight(); ++y) for (int x = 0; x < a.getWidth(); ++x) q += std::abs (a.getPixelAt (x, y).getBrightness() - b.getPixelAt (x, y).getBrightness()); return q; };
        if (po != nullptr) { const auto a = still (*po); po->setState (juce::Button::buttonOver); pump (360); const auto b = still (*po); po->setState (juce::Button::buttonNormal); pump (1900); check (apart (a, b) > 30 && ! po->swinging() && apart (a, still (*po)) < 30, "the polarity swings over and back, and ends as it was (" + juce::String (apart (a, b), 0) + ")"); }
        if (! flats.empty()) { auto& f = *flats.front(); const auto a = still (f); f.setState (juce::Button::buttonOver); pump (70); const auto b = still (f); f.setState (juce::Button::buttonNormal); pump (700); check (apart (a, b) > 30 && apart (a, still (f)) < 30, "the gear turns and comes back (" + juce::String (apart (a, b), 0) + ")"); } else check (false, "the gear is there");
        if (pictures.isNotEmpty()) savePng (w.shot (2.0f), juce::File (pictures).getChildFile ("V15 Stitch Simple.png"));
    }
    std::cout << "V15 page: the louder, the brighter" << std::endl;
    {
        fxart::LoudLight l; for (int i = 0; i < 600; ++i) l.step (0.0, 0.02, false); double was = l.light (1.0), least = 9; for (int pc = 1; pc <= 100; ++pc) { for (int i = 0; i < 60; ++i) l.step (std::pow (10.0, (-40 + 0.37 * pc) / 20), 0.02, false); const double now = l.light (1.0); least = juce::jmin (least, now - was); was = now; } check (least > 0.004 && was > 1.5, "every percent louder is a step brighter (smallest step " + juce::String (least, 4) + "), the loudest " + juce::String (was, 2));
        auto bright = [] (FxAnim& a) { const auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); double q = 0; for (int y = 0; y < im.getHeight(); y += 2) for (int x = 0; x < im.getWidth(); x += 2) { const auto c = im.getPixelAt (x, y); q += c.getRed() + c.getGreen() + c.getBlue(); } return q; };
        // (the same moment of each picture, once with every knob that counts low and once high, at six loudnesses)
        auto at = [&] (const char* type, double percent, float knobs, int mode) { auto e = ss::createEffect (type); e->mode = mode; for (auto& q : e->params) if (q.name == "MIX" || q.name == "DRIVE" || q.name == "FEEDBACK" || q.name == "DEPTH" || q.name == "GAIN") q.setNormalised (knobs); FxAnim a; a.steppedForTests = true; a.setBounds (0, 0, 444, 250); int notes = 0; double loud = 0; a.notesPlayed = [&] { return notes; }; a.loudness = [&] { return (float) loud; }; a.show (e.get(), juce::Colour (0xffb466e0)); for (int i = 0; i < 200; ++i) { if (i == 180) ++notes; loud = percent <= 0 ? 0.0032 : std::pow (10.0, (-40 + 0.37 * percent) / 20); a.advance (1.0 / 60); } return bright (a); };
        juce::StringArray wrong, dull, weak; for (const char* t : { "Saturation", "Distortion", "Compressor", "Clipper", "Hyper / Dimension", "Chorus", "Flanger", "Phaser", "Bode", "Delay", "Reverb", "Convolve" })
        {
            double b0 = 0, first = 0; for (int k = 0; k <= 5; ++k) { const double b = at (t, 20.0 * k, 0.7f, 0); if (k == 0) first = b; else if (b < b0 * 1.02) wrong.add (juce::String (t) + " at " + juce::String (20 * k)); b0 = b; } if (b0 < first * 1.35) dull.add (t); if (at (t, 100, 1.0f, 0) <= at (t, 100, 0.25f, 0)) weak.add (t);
        }
        check (wrong.isEmpty(), "twelve pictures: every fifth louder is brighter " + wrong.joinIntoString (", ")); check (dull.isEmpty(), "loud is much brighter than quiet " + dull.joinIntoString (", ")); check (weak.isEmpty(), "knobs up and loud is brighter than knobs down and loud " + weak.joinIntoString (", "));
        juce::StringArray still; for (const char* t : { "Saturation", "Compressor", "Clipper", "Hyper / Dimension", "Chorus", "Flanger", "Phaser", "Bode" }) if (! fxart::movedByHits (*ss::createEffect (t))) still.add (t); check (still.isEmpty() && ! fxart::movedByHits (*ss::createEffect ("EQ")), "a note moves every picture he picked one for " + still.joinIntoString (", "));
    }
    std::cout << "V15 page: the Filter's light follows the lows and the highs" << std::endl;
    {
        auto heard = [] (double hz, float amp, double rate) { ss::Tones t; juce::AudioBuffer<float> b (2, 512); double ph = 0; for (int k = 0; k < 90; ++k) { for (int i = 0; i < 512; ++i) { const float v = amp * (float) std::sin (ph); ph += juce::MathConstants<double>::twoPi * hz / rate; b.setSample (0, i, v); b.setSample (1, i, v); } t.process (b, 512, rate); } std::array<double, ss::Tones::count> h {}; for (int i = 0; i < ss::Tones::count; ++i) h[(size_t) i] = ss::Tones::height (i, t.get (i)); return h; };
        juce::StringArray off; for (double rate : { 44100.0, 48000.0, 96000.0 }) for (int i = 0; i < ss::Tones::count; ++i) { const auto h = heard (ss::Tones::hertz (i), 0.10f, rate); int best = 0; for (int k = 1; k < ss::Tones::count; ++k) if (h[(size_t) k] > h[(size_t) best] + 1.0e-6) best = k; if (best != i) off.add (juce::String (ss::Tones::hertz (i)) + " Hz at " + juce::String (rate)); } check (off.isEmpty(), "every tone lights its own place " + off.joinIntoString (", "));
        const auto kick = heard (45, 0.7f, 48000), quiet = heard (45, 0.02f, 48000); check (kick[0] > 0.9 && kick[4] < 0.25 && kick[7] < 0.05 && quiet[0] < 0.35 && quiet[0] > 0.0, "a loud low note is all the way up at the left and dark at the right (" + juce::String (kick[0], 2) + ", " + juce::String (kick[4], 2) + ", " + juce::String (kick[7], 2) + "), a quiet one low (" + juce::String (quiet[0], 2) + ")");
        ss::Tones z; juce::AudioBuffer<float> b (2, 64); b.clear(); b.setSample (0, 3, std::numeric_limits<float>::quiet_NaN()); z.process (b, 64, 48000); b.clear(); for (int i = 0; i < 400; ++i) z.process (b, 64, 48000); bool sound = true; for (int i = 0; i < ss::Tones::count; ++i) sound = sound && std::isfinite (z.get (i)) && z.get (i) < 1.0e-3f; check (sound, "nothing broken stays in it");
        auto e = ss::createEffect ("Filter"); FxAnim a; a.steppedForTests = true; a.setBounds (0, 0, 444, 250); int notes = 0; double level[8] {}; double loud = 0; a.notesPlayed = [&] { return notes; }; a.loudness = [&] { return (float) loud; }; a.tone = [&] (int i) { return (float) level[i]; }; e->params[0].value = 18000.0f; a.show (e.get(), juce::Colour (0xffb466e0));
        auto side = [&] (float x0, float x1) { const auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); double q = 0; for (int x = (int) (444 * x0); x < (int) (444 * x1); ++x) for (int y = 150; y < 244; ++y) { const auto c = im.getPixelAt (x, y); q += c.getRed() + c.getGreen() + c.getBlue(); } return q / (x1 - x0); }; auto run = [&] (int from, int to, double v) { for (int i = 0; i < 8; ++i) level[i] = i >= from && i <= to ? v : 0.0; loud = v; for (int i = 0; i < 40; ++i) a.advance (1.0 / 60); };
        run (0, 1, 0.7); const double lowL = side (0.06f, 0.28f), lowR = side (0.60f, 0.85f); run (5, 7, 0.4); const double highL = side (0.06f, 0.28f), highR = side (0.60f, 0.85f); check (lowL > 2.0 * lowR && highR > 2.0 * highL, "lows light the left, highs the right (" + juce::String (lowL / lowR, 1) + ", " + juce::String (highR / highL, 1) + ")");
        double was = 0; bool up = true; for (int k = 0; k <= 5; ++k) { run (0, 7, std::pow (10.0, (-46 + 8.6 * k) / 20)); const double now = side (0.06f, 0.85f); if (k > 0 && now < was * 1.03) up = false; was = now; } check (up, "the louder, the brighter here too"); if (pictures.isNotEmpty()) savePng (a.createComponentSnapshot (a.getLocalBounds(), true, 2.0f), juce::File (pictures).getChildFile ("V15 Filter loud.png"));
    }
    std::cout << "V15 page: the Multiband's sound runs through" << std::endl;
    {
        auto buf = std::make_shared<juce::AudioBuffer<float>> (2, 44100 * 2); buf->clear(); for (int i = 0; i < 44100 / 2; ++i) for (int c = 0; c < 2; ++c) buf->setSample (c, i, 0.8f * (float) std::sin (juce::MathConstants<double>::twoPi * 60.0 * i / 44100.0)); auto e = ss::createEffect ("Multiband"); BandsView v; v.stillForTests = true; v.setBounds (0, 0, 900, 420); v.colour = juce::Colour (0xffb466e0); v.show (e.get(), buf, 44100.0); double t = 0; v.playing = [&] { return t; }; v.light = 1.0;
        for (; t < 1.2; t += 1.0 / 60) v.tick (1.0 / 60); const auto im = v.createComponentSnapshot (v.getLocalBounds(), true, 1.0f); const auto r = v.getLocalBounds().toFloat(); auto column = [&] (float x0, float x1) { double q = 0; for (int x = (int) x0; x < (int) x1; ++x) for (int y = (int) r.getY() + 4; y < (int) r.getBottom() - 4; ++y) { const auto c = im.getPixelAt (x, y); q += c.getRed() + c.getGreen() + c.getBlue(); } return q / (x1 - x0); };
        const double now = column (r.getX() + r.getWidth() * 0.87f, r.getX() + r.getWidth() * 0.94f), was = column (r.getX() + r.getWidth() * 0.74f, r.getX() + r.getWidth() * 0.84f); check (was > now * 2.0, "newest at the right: silent now, the hit has moved on to the left (" + juce::String (now, 0) + " / " + juce::String (was, 0) + ")"); if (pictures.isNotEmpty()) savePng (im, juce::File (pictures).getChildFile ("V15 Multiband.png"));
    }
    std::cout << (bad == 0 ? "ALL V15 PAGE TESTS PASSED" : juce::String (bad) + " V15 PAGE TESTS FAILED") << std::endl; return bad;
}
