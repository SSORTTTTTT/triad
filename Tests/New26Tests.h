#pragma once
#include "PickTests.h"
#include "ThemeTests.h"
#include "../Source/SettingsPanel.h"

// 0.26.0: the settings (three pages), the colours of the bands and the page, the shapes' folders with their menu, what the dice's Save keeps,
// and the dots that say what an LFO moves.
namespace new26Tests
{
using fxTests::check; using fxTests::findAll; using lookTests::pump;
inline juce::Image shot (juce::Component& c) { return c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f); }
inline int near (const juce::Image& im, juce::Colour c)   // how many pixels are of about that hue
{
    int n = 0; for (int y = 0; y < im.getHeight(); ++y) for (int x = 0; x < im.getWidth(); ++x) { const auto p = im.getPixelAt (x, y); const float d = std::abs (p.getHue() - c.getHue()); n += p.getSaturation() > 0.35f && p.getBrightness() > 0.2f && juce::jmin (d, 1.0f - d) < 0.035f; } return n;
}
inline void settings (const juce::File& pictures)
{
    juce::SharedResourcePointer<TriadSettings> s; const auto look = triad::ui::currentLook(); const auto start = s->getStartupPreset(); const auto lfo = s->getLfoStart(); const auto sort = s->getSort();
    TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.addToDesktop (0); e.setVisible (true); pump (80); e.refreshNow(); auto& panel = e.getSettingsPanel(); panel.clockForFilms = [] { return 0.4; };
    TriadSplit split; std::unique_ptr<juce::AudioProcessorEditor> other (split.createEditorIfNeeded()); other->addToDesktop (0); other->setVisible (true); pump (60);
    e.openSettings(); check (panel.isVisible() && panel.getPage() == SettingsPanel::bands && panel.getBounds() == panel.getParentComponent()->getLocalBounds(), "The gear opens the settings, over the whole window");
    // Everything is in the box, nothing lies on anything else, on every page.
    for (int page = 0; page < SettingsPanel::numPages; ++page)
    {
        panel.press ("page:" + juce::String (page)); check (panel.getPage() == page, "The pages"); const auto names = panel.spotNames(); const auto box = panel.getLocalBounds().toFloat().withSizeKeepingCentre (SettingsPanel::boxWidth, (float) panel.getHeight());
        for (int i = 0; i < names.size(); ++i) { const auto a = panel.spot (names[i]); check (a.getWidth() > 10.0f && box.contains (a) && a.getBottom() < 682.0f, "In the box: " + names[i]); for (int k = 0; k < i; ++k) check (a.reduced (7.0f, 3.0f).getIntersection (panel.spot (names[k]).reduced (7.0f, 3.0f)).isEmpty(), names[i] + " does not lie on " + names[k]); }
        if (pictures != juce::File()) themeTests::snapshot (pictures, "Settings-" + juce::String (page + 1) + ".png", e);
    }
    // A band's colour: seen at once, everywhere; kept.
    panel.press ("page:0"); panel.press ("preset:Triad"); panel.press ("colour:0"); check (panel.getChosen() == 0, "Band 1 chosen"); const auto before = triad::ui::bandColour (0);
    panel.setBar (0, 0.95, false); check (triad::ui::bandColour (0) != before && std::abs (triad::ui::bandColour (0).getHue() - 0.95f) < 0.01f, "Dragging Colour changes it at once"); panel.setBar (1, 0.8, false); panel.setBar (2, 0.9, true); const auto pink = triad::ui::bandColour (0);
    check (s->getColours().contains (pink.toDisplayString (false)), "...and it is kept when the slider is let go"); panel.close(); pump (700); e.refreshNow();
    { const int now = near (shot (e), pink), old = near (shot (e), before); check (now > 300 && old < 20, "Triad's window has the new colour, and nowhere the old one (" + juce::String (now) + ", " + juce::String (old) + ")"); }
    { const int now = near (shot (*other), pink); check (now > 200, "...and so does Triad Split's (" + juce::String (now) + ")"); }
    // Typed, by chance, made legible, presets.
    e.openSettings(); panel.press ("colour:2"); panel.press ("hex"); if (auto* box = panel.getTypingBox()) { box->setText ("#3060F0", false); box->onReturnKey(); } check (triad::ui::bandColour (2) == juce::Colour (0xff3060f0), "A colour typed");
    for (int k = 0; k < 60; ++k)
    {
        panel.press ("random"); float least = 1000.0f; for (int i = 0; i < 10; ++i) for (int j = 0; j < i; ++j) least = juce::jmin (least, triad::ui::colourDistance (triad::ui::bandColour (i), triad::ui::bandColour (j)));
        float quiet = 1.0f; for (int i = 0; i < 10; ++i) quiet = juce::jmin (quiet, triad::ui::bandColour (i).getPerceivedBrightness()); check (least > 8.0f && quiet > 0.3f, "By chance, but every band can be told from the others (" + juce::String (least, 1) + ", " + juce::String (quiet, 2) + ")");
    }
    const auto lucky = triad::ui::currentLook(); panel.press ("save"); if (auto* box = panel.getTypingBox()) { box->setText ("Triad test colours", false); box->onReturnKey(); } check (triad::ui::isOwnLookPreset ("Triad test colours") && triad::ui::lookPresetNames().contains ("Triad test colours"), "Saved as a preset");
    panel.press ("preset:Triad"); check (triad::ui::currentLook().sameColours (triad::ui::standardLook()), "Triad's own again"); triad::ui::applyLook (triad::ui::lookPreset ("Triad test colours"), true); check (triad::ui::currentLook().sameColours (lucky), "The preset brings them back exactly"); triad::ui::removeLookPreset ("Triad test colours"); check (! triad::ui::lookPresetNames().contains ("Triad test colours"), "...and can be taken away");
    // The page's colours and Triad Time's lines.
    panel.press ("preset:Triad"); panel.press ("page:1"); panel.press ("colour:0"); panel.setBar (1, 0.9, false); panel.setBar (2, 0.45, true); check (std::abs (stitch::page().getBrightness() - 0.45f) < 0.02f, "The background"); panel.press ("colour:8"); panel.setBar (0, 0.5, true); check (std::abs (triad::ui::currentPalette.volumeLine.getHue() - 0.5f) < 0.02f, "The Volume line"); panel.press ("preset:Triad");
    // More settings.
    panel.press ("page:2"); panel.press ("tall"); check (s->getTallSound() && ! triad::ui::shortSound(), "Tall"); panel.press ("short"); check (! s->getTallSound() && triad::ui::shortSound(), "Short"); panel.press ("page:0"); panel.press ("waveforms:0"); check (s->getTallSound(), "Waveform view: Tall"); panel.press ("waveforms:1");
    panel.press ("page:2"); panel.setBar (2, 1.0, true); check (triad::ui::soundFall() > 30.0f, "How fast it falls"); panel.setBar (2, 0.5, true); check (std::abs (triad::ui::soundFall() - 9.0f) < 0.1f, "...as before in the middle");
    panel.press ("hints:1"); check (! stitch::hintsOn(), "No hints"); panel.press ("hints:0"); check (stitch::hintsOn(), "Hints"); panel.press ("pictures:0"); check (! triad::ui::FramePacer::allowFast, "60 pictures a second"); panel.press ("pictures:1"); check (triad::ui::FramePacer::allowFast, "120"); panel.press ("check:1"); check (! s->getCheckKeeps(), "The check only teaches"); panel.press ("check:0");
    // The options under the colours.
    panel.press ("page:0"); const auto scale = s->getScale(); panel.press ("window:next"); check (s->getScale() > scale - 0.001 && std::abs (e.getWidth() - 1000 * s->getScale()) < 2, "The window's size"); panel.press ("window:back"); while (std::abs (s->getScale() - scale) > 0.01) { const auto was = s->getScale(); panel.press (s->getScale() > scale ? "window:back" : "window:next"); if (s->getScale() == was) break; }
    s->setLfoStart ({ triad::mod::defaultLength(), 16, false }); e.openSettings(); double length = triad::mod::lengthInBeats (s->getLfoStart().length, 4.0); for (int k = 0; k < 4; ++k) { panel.press ("length:next"); const double now = triad::mod::lengthInBeats (s->getLfoStart().length, 4.0); check (now > length, "Every arrow is longer"); length = now; } for (int k = 0; k < 60; ++k) panel.press ("length:back"); check (triad::mod::lengthInBeats (s->getLfoStart().length, 4.0) > 0.0, "The shortest is still a length");
    panel.press ("length"); if (auto* box = panel.getTypingBox()) { box->setText ("2 bars", false); box->onReturnKey(); } check (std::abs (triad::mod::lengthInBeats (s->getLfoStart().length, 4.0) - 8.0) < 1.0e-6, "A length typed"); panel.press ("grid:next"); check (s->getLfoStart().grid == 16 && s->getLfoStart().triplet, "1/16T"); panel.press ("grid:next"); check (s->getLfoStart().grid == 32 && ! s->getLfoStart().triplet, "1/32"); check (e.getLfoPage().getEditor().gridDivision == 32, "...and the LFO page has it at once");
    panel.press ("grid"); if (auto* box = panel.getTypingBox()) { box->setText ("1/8T", false); box->onReturnKey(); } check (s->getLfoStart().grid == 8 && s->getLfoStart().triplet, "A grid typed");
    for (int i = 0; i < 3; ++i) { panel.press ("behind:" + juce::String (i)); check ((int) s->getLfoBackdrop (false) == i, "Behind an LFO"); panel.press ("behindAudio:" + juce::String (i)); check ((int) s->getLfoBackdrop (true) == i, "When a sound starts it"); panel.press ("behindTime:" + juce::String (i)); check ((int) s->getTimeBackdrop() == i, "Behind Triad Time"); panel.press ("pitch:" + juce::String (i)); check ((int) s->getPitchLabels() == i, "Pitch on its lines"); }
    panel.press ("sort:3"); check (s->getSort() == TriadSettings::Sort::type, "By type"); panel.press ("opens:1"); check (s->getStartupPreset() == TriadSettings::currentSettings && TriadSettings::startupSettingsFile().existsAsFile(), "Opens with my settings"); panel.press ("opens:0"); check (s->getStartupPreset().isEmpty(), "Opens with Init"); TriadSettings::startupSettingsFile().deleteFile();
    // Back to how they came: asks once more.
    panel.press ("colour:1"); panel.setBar (0, 0.0, true); panel.press ("page:2"); panel.press ("reset"); check (! triad::ui::currentLook().sameColours (triad::ui::standardLook()), "One click only asks"); panel.press ("hints:0"); panel.press ("reset"); check (! triad::ui::currentLook().sameColours (triad::ui::standardLook()), "...and again after anything else"); panel.press ("reset"); check (triad::ui::currentLook().sameColours (triad::ui::standardLook()) && s->getSort() == TriadSettings::Sort::favourites && ! s->getTallSound(), "Twice: as they came");
    panel.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); check (! panel.isVisible(), "Esc closes it");
    // Triad Time has what belongs to it.
    TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->addToDesktop (0); w->setVisible (true); pump (60); std::vector<SettingsPanel*> found; findAll (*w, found); check (found.size() == 1, "Triad Time's settings"); auto& tp = *found.front(); tp.open();
    check (tp.getPage() == SettingsPanel::colours && ! tp.spotNames().contains ("page:0") && ! tp.spotNames().contains ("window"), "Only what Triad Time has"); tp.press ("behindTime:1"); check (s->getTimeBackdrop() == TriadSettings::Backdrop::waveform, "Behind the grid"); tp.press ("page:2"); check (! tp.spotNames().contains ("rescan") && tp.spotNames().contains ("hints:0"), "...no plug-in list there"); tp.close();
    triad::ui::applyLook (look, true); s->setStartupPreset (start); s->setLfoStart (lfo); s->setSort (sort); std::cout << "PASS: the settings" << std::endl;
}
inline void shapes (const juce::File& pictures)
{
    // The kinds.
    using triad::mod::Shape; check (ShapePanel::typeOf ({ { 0, 1, 0 }, { 0.5f, 1, 0 }, { 0.5f, 0, 0 }, { 1, 0, 0 } }) == 1 && ShapePanel::typeOf ({ { 0, 0, 0 }, { 0.3f, 0, 0 }, { 0.3f, 0.5f, 0 }, { 0.6f, 0.5f, 0 }, { 0.6f, 1, 0 }, { 1, 1, 0 } }) == 2 && ShapePanel::typeOf ({ { 0, 0, 0 }, { 0.5f, 1, 0 }, { 1, 0, 0 } }) == 3 && ShapePanel::typeOf ({ { 0, 0, 0 }, { 0.5f, 1, 0 }, { 0.5f, 0, 0 }, { 1, 1, 0 } }) == 4 && ShapePanel::typeOf ({ { 0, 1, -3 }, { 0.5f, 0, 0 }, { 0.5f, 1, 0 }, { 1, 1, 0 } }) == 5 && ShapePanel::typeOf ({ { 0, 0, 2 }, { 0.5f, 1, -2 }, { 1, 0, 0 } }) == 6, "Each kind of shape");
    TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.addToDesktop (0); e.setVisible (true); e.setTab (TriadEditor::Tab::lfo); pump (80); e.refreshNow(); auto& sp = e.getLfoPage().getShapePanel();
    std::set<juce::String> had; for (const auto& f : triad::userShapes::load (true)) had.insert (f.file.getFullPathName()); const auto mine = [&had] { std::vector<triad::userShapes::Entry> l; for (auto& f : triad::userShapes::load (true)) if (had.count (f.file.getFullPathName()) == 0) l.push_back (f); return l; };
    // The menu: over the window, no taller than it, the folders, what is in them.
    sp.showCategoryMenu(); check (sp.isMenuOpen() && sp.getMenu() != nullptr, "The menu opens"); const auto names = sp.getMenuFolders(); check (names.joinIntoString (", ") == "Favorites, Saved, Generated, Basic, Squares, Steps, Triangles, Angles, Hard + curve, Soft, Triad Time, Everything", names.joinIntoString (", ") + ": the folders, no \"Extra\"");
    for (const auto& n : names) { sp.lookAt (n); if (sp.isMenuOpen()) for (int i = 0; i < 12; ++i) if (auto* b = sp.getMenuShape (i)) { const auto area = sp.getMenu()->getLocalArea (b, b->getLocalBounds()); check (sp.getMenu()->getLocalBounds().contains (area) && stitch::hintOf (*b).isNotEmpty(), "Every shape in the window, with its hint"); } }
    if (pictures != juce::File()) { sp.lookAt ("Hard + curve"); themeTests::snapshot (pictures, "Shapes-menu.png", e); }
    sp.lookAt ("Soft"); auto* use = sp.getMenuShape (3); check (use != nullptr, "Twelve of them"); use->onClick(); check (p.getLfoInfo (0, e.getLfoPage().getLfo()).shape == triad::mod::preset (ShapePanel::presetsOf (6)[3]) && ! sp.isMenuOpen(), "A click uses the shape, and the menu goes"); pump (30); check (sp.getMenu() == nullptr, "...altogether");
    sp.showCategoryMenu(); sp.pickFolder ("Triangles"); check (sp.getPaletteCategory() == 3 && ! sp.isMenuOpen(), "A folder clicked is the one under the grid"); pump (30);
    sp.showCategoryMenu(); sp.pickFolder ("Triad Time"); check (sp.isMenuOpen() && sp.getMenuFolders().contains ("Reverse") && sp.getMenuFolders().contains ("LFO shapes"), "Triad Time: its folders"); sp.pickFolder ("Reverse"); check (sp.getPaletteCategory() == ShapePanel::timeFolder + 2, "...one of them"); pump (30); sp.showCategoryMenu(); check (sp.getMenuFolders().contains ("LFO shapes"), "It opens where one is"); sp.pickFolder ("LFO shapes"); check (sp.getMenuFolders().contains ("Squares"), "...and back"); sp.showCategoryMenu(); check (! sp.isMenuOpen(), "The word again closes it"); pump (30);
    sp.showCategoryMenu(); e.setTab (TriadEditor::Tab::bands); pump (120); check (! sp.isMenuOpen(), "On another page it goes"); e.setTab (TriadEditor::Tab::lfo); pump (60);
    // The dice's Save, and the check.
    juce::SharedResourcePointer<TriadSettings> s; std::vector<GenerateDrawer*> drawers; findAll (e, drawers); GeneratorPanel* dice = nullptr; std::vector<GeneratorPanel*> panels; findAll (e, panels); if (! panels.empty()) dice = panels.front(); check (dice != nullptr, "The dice");
    s->setCheckKeeps (true); dice->generate(); const auto one = p.getLfoInfo (0, e.getLfoPage().getLfo()).shape; dice->getKeepButton().onClick(); check (mine().size() == 1 && mine()[0].shape == one, "Save keeps the dice's shape in Generated"); dice->getKeepButton().onClick(); dice->rate (true); check (mine().size() == 1, "The same one once");
    std::vector<juce::Button*> buttons; findAll (*dice, buttons); juce::Button* yes = nullptr; for (auto* b : buttons) if (stitch::hintOf (*b) == "Save it") yes = b; check (yes != nullptr, "The check"); dice->generate(); yes->onClick(); check (mine().size() == 2, "The check saves it"); s->setCheckKeeps (false); dice->generate(); yes->onClick(); check (mine().size() == 2, "...or only teaches the dice, as set"); s->setCheckKeeps (true);
    sp.showCategoryMenu(); sp.pickFolder ("Generated"); check (sp.getPaletteCategory() == ShapePanel::generatedFolder && sp.getNumPaletteButtons() >= 2, "They are in Generated"); pump (30); const int shown = sp.getNumPaletteButtons(); dice->generate(); dice->getKeepButton().onClick(); check (sp.getNumPaletteButtons() == shown + 1 || shown == sp.pageSize(), "...and a new one shows there at once");
    for (const auto& f : mine()) triad::userShapes::remove (f.file); sp.setPaletteCategory (0); std::cout << "PASS: shapes by type, the folders' menu, Generated" << std::endl;
}
inline void routed()
{
    TriadProcessor p; p.prepareToPlay (48000.0, 512); p.loadEffect (0, 0, StitchFx::makeDescription ("Reverb"), false); const int free = p.addLfo (0); check (LfoPage::whatItMoves (p, 0, free).on == 0 && LfoPage::whatItMoves (p, 0, free).words == "Nothing yet", "A new LFO moves nothing yet");
    const auto band = LfoPage::whatItMoves (p, 0, p.getBandLfo (0)); check (band.on == 0 && band.words == "Band Mix", "The band's own, off: what it would move"); p.setLfoOn (0, p.getBandLfo (0), true); check (LfoPage::whatItMoves (p, 0, p.getBandLfo (0)).on == 1, "...on: one dot");
    TriadEditor e (p); e.addToDesktop (0); e.setVisible (true); e.setTab (TriadEditor::Tab::lfo); e.getLfoPage().select (0, p.getBandLfo (0)); pump (80); e.refreshNow(); const auto c = triad::ui::bandColour (0);
    const auto dots = [&c] (const LfoPage::Moved& m) { juce::Image im (juce::Image::RGB, 80, 30, true); { juce::Graphics g (im); g.fillAll (juce::Colours::black); LfoPage::drawMoved (g, { 4.0f, 15.0f }, 20.0f, m, c); } int lit = 0; for (int i = 0; i < 3; ++i) { const auto q = im.getPixelAt (4 + 6 + 13 * i, 15); lit += q.getSaturation() > 0.3f; } return lit; };
    LfoPage::Moved m; for (int n = 0; n < 6; ++n) { m.on = n; check (dots (m) == juce::jmin (3, n), "As many dots as things it moves, three at most"); }
    m.on = 1; m.value[0] = 0.0f; const auto low = [&] { juce::Image im (juce::Image::RGB, 80, 30, true); { juce::Graphics g (im); LfoPage::drawMoved (g, { 4.0f, 15.0f }, 20.0f, m, c); } return lookTests::light (im); }; const double small = low(); m.value[0] = 1.0f; check (low() > small * 1.2, "A dot is as large as the LFO is high");
    std::cout << "PASS: what an LFO moves" << std::endl;
}
// The signs over points that are selected.
inline void signs()
{
    using triad::mod::Shape; using E = stitch::EditSigns; const Shape z { { 0, 0, 0 }, { .12f, .8f, 0 }, { .25f, .3f, 0 }, { .25f, .7f, 0 }, { .4f, .55f, 0 }, { .5f, .9f, 0 }, { .62f, .35f, 0 }, { .75f, .6f, 0 }, { 1, 0, 0 } };
    TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.addToDesktop (0); e.setVisible (true); e.setTab (TriadEditor::Tab::lfo); pump (80); e.refreshNow(); auto& grid = e.getLfoPage().getEditor(); auto& bar = grid.getSigns(); const auto r = grid.plot(); const auto now = juce::Time::getCurrentTime();
    const auto event = [&] (juce::Component& c, juce::Point<float> a, juce::Point<float> b, bool drag) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), b, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, &c, &c, now, a, now, 1, drag); };
    const auto select = [&] (float x0, float x1) { const juce::Point<float> a (r.getX() + x0 * r.getWidth(), r.getY() + 1), b (r.getX() + x1 * r.getWidth(), r.getBottom() - 1); grid.mouseDown (event (grid, a, a, false)); check (! bar.isShown(), "Out of the way while one drags"); grid.mouseDrag (event (grid, a, b, true)); grid.mouseUp (event (grid, a, b, true)); };
    const auto put = [&] { grid.apply ([z] (const Shape&) { return z; }); }; const auto press = [&] (int k) { const auto c = bar.spot (k).getCentre(); check (bar.hitTest ((int) c.x, (int) c.y), "The sign takes the mouse: " + juce::String (k) + ", " + juce::String (grid.numSelected()) + " points, " + (bar.isShown() ? "shown" : "not shown")); bar.mouseMove (event (bar, c, c, false)); check (stitch::hintOf (bar).isNotEmpty(), "...with its hint"); bar.mouseDown (event (bar, c, c, false)); bar.mouseUp (event (bar, c, c, false)); };
    put(); check (! bar.isShown(), "Nothing selected: no signs"); select (.2f, .66f); check (grid.numSelected() == 5 && bar.isShown(), "Points selected: the signs"); check (bar.foot.size() == 4 && bar.foot[0].second == "25 %" && bar.foot[2].second == "37 %" && bar.foot[3].second == "5", "From, to, length, how many");
    for (int k = 0; k < E::count; ++k) { check (r.contains (bar.spot (k).reduced (3.0f)), "In the grid"); for (const auto& q : z) check (! bar.spot (k).reduced (4.0f).contains (grid.toScreen (q)), "No sign over a point where there is room"); } { const auto c = r.getCentre(); check (! bar.hitTest ((int) r.getX() + 4, (int) c.y), "Beside them the grid has the mouse"); }
    press (E::copy); press (E::remove); check (grid.getShape().size() == 4 && ! bar.isShown(), "Delete, and they go"); grid.undo(); check (grid.getShape() == z, "Undo brings the points back"); select (.7f, .8f); check (! bar.isShown(), "One point alone: none");
    select (.2f, .66f); press (E::duplicate); check (std::abs (triad::mod::evaluate (grid.getShape(), .62f + .15f) - triad::mod::evaluate (z, .4f)) < 0.01f && std::abs (triad::mod::evaluate (grid.getShape(), .4f) - .55f) < 1.0e-3f && bar.isShown(), "Duplicate: once more right after it, that selected");
    put(); select (.2f, .66f); press (E::fadeIn); check (std::abs (triad::mod::evaluate (grid.getShape(), .62f) - .35f) < 1.0e-3f && triad::mod::evaluate (grid.getShape(), .2501f) < 0.01f && std::abs (triad::mod::evaluate (grid.getShape(), .12f) - .8f) < 1.0e-3f, "Fade in: from nothing, the rest untouched"); put(); select (.2f, .66f); press (E::fadeOut); check (triad::mod::evaluate (grid.getShape(), .62f) < 0.01f, "Fade out");
    put(); select (.2f, .66f); press (E::cut); check (grid.getShape().size() == 4, "Cut"); select (.05f, .8f); press (E::paste); check (std::abs (triad::mod::evaluate (grid.getShape(), .27f) - triad::mod::evaluate (z, .4f)) < 0.01f, "Paste: there instead");
    for (int k = 0; k < 400; ++k) { juce::Random q (k); if (k % 9 == 0) put(); const float a = q.nextFloat() * .9f; select (a, a + .04f + q.nextFloat() * .8f); if (bar.isShown()) { const int w = q.nextInt (E::count); if (bar.can (w)) bar.onDo (w); } const auto s = grid.getShape(); bool fine = s.size() >= 2 && s.front().x == 0.0f && s.back().x == 1.0f; for (size_t i = 0; i + 1 < s.size(); ++i) fine = fine && s[i].x <= s[i + 1].x && s[i].y >= 0.0f && s[i].y <= 1.0f; check (fine, "Whatever is pressed, a line that can be played"); }
    // Triad Time's TIME line has no fades.
    TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->addToDesktop (0); w->setVisible (true); pump (60); std::vector<ShapeEditor*> grids; findAll (*w, grids); grids.front()->apply ([z] (const Shape&) { return z; }); grids.front()->selectAll(); check (grids.front()->getSigns().isShown() && ! grids.front()->getSigns().can (E::fadeIn) && grids.front()->getSigns().can (E::cut), "Triad Time: a place in the song does not fade");
    std::cout << "PASS: signs over what is selected" << std::endl;
}
// The light under the Filter's line follows what comes out of it.
inline void heard()
{
    StitchFx fx ("Filter"); fx.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (fx.createEditorIfNeeded()); w->addToDesktop (0); w->setVisible (true); juce::MidiBuffer midi; juce::AudioBuffer<float> b (2, 512); double at = 0;
    const auto play = [&] (double hz, float gain) { for (int k = 0; k < 60; ++k) { for (int i = 0; i < 512; ++i) { const float v = gain * (float) std::sin (6.283185307 * hz * at++ / 48000.0); b.setSample (0, i, v); b.setSample (1, i, v); } fx.processBlock (b, midi); } };
    play (100.0, 0.4f); const float low = fx.face().tone (1), high = fx.face().tone (7); check (low > 0.02f && low > high * 4.0f, "A low note lights the lows (" + juce::String (low, 3) + ", " + juce::String (high, 4) + ")"); play (100.0, 0.0f); for (int k = 0; k < 4; ++k) play (100.0, 0.0f); check (fx.face().tone (1) < low * 0.2f, "Silence: it goes out"); fx.editorBeingDeleted (w.get()); std::cout << "PASS: the pictures hear what comes out" << std::endl;
}
inline void run (const juce::File& pictures) { settings (pictures); shapes (pictures); routed(); signs(); heard(); }
}
