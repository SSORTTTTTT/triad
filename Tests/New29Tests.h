#pragma once
#include "New28Tests.h"

// 0.29.0: what Thomas found in v28 (29 December 2026).
#if JUCE_MAC
bool triadTestsPressEscape (void* view); bool triadTestsForeignFocus (void* view);   // PressKeyMac.mm
#endif
namespace new29Tests
{
using namespace new28Tests;
inline void snapshot_ (const juce::File& folder, const char* name, juce::Component& w) { const auto im = w.createComponentSnapshot (w.getLocalBounds(), true, 1.0f); juce::PNGImageFormat png; const auto f = folder.getChildFile (name); f.deleteFile(); juce::FileOutputStream o (f); png.writeImageToStream (im, o); std::cout << "Screenshot: " << f.getFullPathName() << std::endl; }
// How long one small picture of each type takes (TypePanel): sixteen of them have to move at once.
inline void cost()
{
    for (const char* type : { "Distortion", "Compressor", "Multiband", "EQ", "Saturation", "Hyper / Dimension", "Chorus", "Flanger", "Phaser", "Bode", "Delay", "Reverb", "Clipper", "Filter" })
    {
        StitchFx fx (type); const auto names = fx.face().modes(); juce::String line; double all = 0;
        for (int m = 0; m < juce::jmin (16, names.size()); ++m)
        {
            juce::Image im (juce::Image::ARGB, 242, 136, true, juce::SoftwareImageType()); double best = 1e9, sum = 0; for (int k = 0; k < 12; ++k) { const double from = juce::Time::getMillisecondCounterHiRes(); { im.clear (im.getBounds()); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (242.0f / 114.0f)); triad::live::drawTypePicture (g, { 0.0f, 0.0f, 114.0f, 64.0f }, type, m, juce::Colour (0xff8a2be2), 1.0 + 0.1 * k); } const double took = juce::Time::getMillisecondCounterHiRes() - from; best = juce::jmin (best, took); if (k > 1) sum += took; }
            all += sum / 10; line << names[m] << " " << juce::String (sum / 10, 1) << "  ";
        }
        std::cout << type << ": " << juce::String (all, 1) << " ms for all.  " << line << std::endl;
    }
}

// The copy for other threads draws the same picture, for less.
inline void smallPictures (const juce::File& pictures)
{
    StitchFx fx ("Distortion"); const auto names = fx.face().modes(); double plain = 0, less = 0; juce::Image sheet (juce::Image::ARGB, 6 * 236, 6 * 136, true, juce::SoftwareImageType()); juce::String line;
    for (int m = 0; m < names.size(); ++m)
    {
        juce::Image im[2]; double took[2] { 1e9, 1e9 }; for (int way = 0; way < 2; ++way) for (int k = 0; k < 6; ++k)
        {
            im[way] = juce::Image (juce::Image::ARGB, 228, 128, true, juce::SoftwareImageType()); const double from = juce::Time::getMillisecondCounterHiRes(); { juce::Graphics g (im[way]); g.addTransform (juce::AffineTransform::scale (2.0f)); triad::live::drawTypePicture (g, { 0.0f, 0.0f, 114.0f, 64.0f }, "Distortion", m, juce::Colour (0xff8a2be2), 1.35, way == 1); } took[way] = juce::jmin (took[way], juce::Time::getMillisecondCounterHiRes() - from);
        }
        double off = 0; for (int y = 0; y < 128; y += 2) for (int x = 0; x < 228; x += 2) off += std::abs (im[0].getPixelAt (x, y).getBrightness() - im[1].getPixelAt (x, y).getBrightness()); off /= 64 * 114; plain += took[0]; less += took[1]; line << names[m] << " " << juce::String (took[0], 1) << ">" << juce::String (took[1], 1) << " (" << juce::String (off, 3) << ")  "; check (off < 0.035, names[m] + ": the same picture (" + juce::String (off, 4) + ")");
        { juce::Graphics g (sheet); for (int way = 0; way < 2; ++way) g.drawImageAt (im[way], (m % 6) * 236, (m / 6) * 272 + way * 136); }
    }
    if (pictures != juce::File()) { juce::PNGImageFormat png; auto f = pictures.getChildFile ("Small-both.png"); f.deleteFile(); juce::FileOutputStream o (f); png.writeImageToStream (sheet, o); }
    std::cout << "Distortion's small pictures: " << juce::String (plain, 1) << " ms, the copy " << juce::String (less, 1) << " ms.  " << line << std::endl;
    // In the panel: every one of them again and again, and the window's thread stays free.
    fx.setPlayConfigDetails (2, 2, 48000.0, 512); fx.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (fx.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); pump (300);
    std::vector<triad::stitch::TurningNames*> lines; findAll (*w, lines); triad::stitch::TurningNames* type = nullptr; for (auto* l : lines) if (l->isShowing()) type = l; check (type != nullptr, "The type's line"); realMouse::click (*type, type->getLocalBounds().getCentre().toFloat()); pump (400);
    auto* panel = first<triad::stitch::TypePanel> (*w, [] (triad::stitch::TypePanel&) { return true; }); check (panel != nullptr, "Its panel"); const int before = panel->getDrawnBeside(); const auto from = juce::Time::getMillisecondCounter(); pump (2000); const double each = (panel->getDrawnBeside() - before) / (16.0 * (juce::Time::getMillisecondCounter() - from) / 1000.0);
    std::cout << "In the panel each picture moves " << juce::String (each, 1) << " times a second" << std::endl; check (each > 11.0, "The pictures move smoothly (" + juce::String (each, 1) + " a second; in v28 5)"); check (panel->box().getBottom() > (float) panel->getHeight() - 12.0f, "Nothing of the large picture is left over under it");
    if (pictures != juce::File()) snapshot_ (pictures, "Small-types.png", *w); realMouse::click (*panel, panel->tile (3).getCentre()); pump (400); check (fx.face().mode() == 3, "A click chooses"); w = nullptr; pump (100); std::cout << "PASS: the Distortion's small pictures" << std::endl;
}
// An effect whose window is opened again at once has its own window, not plain sliders. Escape closes the window in front, one after the other.
inline void effectWindows()
{
    TriadProcessor p; p.prepareToPlay (48000.0, 512); const auto opened = [&p] { return std::unique_ptr<TriadEditor> (dynamic_cast<TriadEditor*> (p.createEditorIfNeeded())); }; auto e = opened(); check (e != nullptr, "Triad's window, as a DAW opens it"); e->setTopLeftPosition (0, 0); e->addToDesktop (0); e->setVisible (true); pump (150);
    check (p.loadEffect (0, 0, TriadTime::makeDescription(), false).isEmpty() && p.loadEffect (1, 0, StitchFx::makeDescription ("Delay"), false).isEmpty(), "Two effects"); const auto own = [&] (int band) { auto* fx = p.getHostedEffect (band, 0); auto* shown = fx != nullptr ? fx->getActiveEditor() : nullptr; return shown != nullptr && shown->isShowing(); };
    const auto plain = [] { for (int i = 0; i < juce::Desktop::getInstance().getNumComponents(); ++i) if (auto* w = dynamic_cast<juce::DocumentWindow*> (juce::Desktop::getInstance().getComponent (i))) if (dynamic_cast<juce::GenericAudioProcessorEditor*> (w->getContentComponent()) != nullptr) return true; return false; };
    p.showEffect (0, 0); pump (200); check (own (0) && ! plain(), "Triad Time's own window"); const auto shut = [&] { p.editorBeingDeleted (e.get()); e = nullptr; };   // (as a DAW does)
    // Closed, and opened again a good while later: its old window has been deleted by then. (In v28 Triad Time never said so, and every later time it had plain sliders.)
    shut(); pump (2600); e = opened(); check (e != nullptr, "Triad opens again"); e->addToDesktop (0); e->setVisible (true); pump (60); p.showEffect (0, 0); pump (200); check (own (0) && ! plain(), "Opened again later: its own window, not plain sliders");
    shut(); pump (60); check (! own (0), "Triad closed: gone");
    e = opened(); check (e != nullptr, "Triad opens again"); e->addToDesktop (0); e->setVisible (true); pump (60); p.showEffect (0, 0); pump (200); check (own (0) && ! plain(), "Opened again at once: its own window, not plain sliders"); pump (2300); check (own (0), "...and it stays, also when the old ones are cleared away"); p.showEffect (0, 0); check (own (0) && ! plain(), "Again");
    p.showEffect (1, 0); pump (150); check (own (0) && own (1), "Two windows"); const juce::KeyPress escape (juce::KeyPress::escapeKey);
    const auto windowOf = [&] (int band) { return dynamic_cast<juce::DocumentWindow*> (p.getHostedEffect (band, 0)->getActiveEditor()->getTopLevelComponent()); }; check (windowOf (1)->keyPressed (escape) && own (0) && ! own (1), "Escape in one: only that one closes"); p.showEffect (1, 0); pump (100);
    e->askWhereToSave ("X"); pump (100); check (e->isSomethingOpen() && ! e->keyPressed (escape) && own (1), "A page of Triad's is open: Escape is for that"); e->getNameSheet().leave(); pump (400); check (! e->isSomethingOpen(), "Closed");
   #if JUCE_MAC
    {   // The real key, heard before the DAW: in one of Triad's own windows, in a third-party plug-in's view, and in Triad's own window.
        const auto press = [&] (juce::Component& c) { check (triadTestsPressEscape (c.getPeer()->getNativeHandle()), "Escape is pressed"); pump (250); };
        press (*windowOf (1)); check (own (0) && ! own (1), "The real Escape in an effect's window: only that one closes"); p.showEffect (1, 0); pump (200); check (triadTestsForeignFocus (windowOf (1)->getPeer()->getNativeHandle()), "A plug-in's own view has the keyboard"); press (*windowOf (1)); check (own (0) && ! own (1), "...there too");
        press (*e); check (! own (0), "The real Escape in Triad's window: the effect's window in front of it"); p.showEffect (0, 0); pump (100); p.showEffect (1, 0); pump (150); check (own (0) && own (1), "Both again");
    }
   #endif
    check (e->keyPressed (escape) && own (0) && ! own (1), "Escape in Triad: the window in front"); check (e->keyPressed (escape) && ! own (0), "...then the next"); check (! e->keyPressed (escape), "None left: the DAW's key again"); std::cout << "PASS: effect windows opened again, and Escape" << std::endl;
}
// Every shape can have another name; a shape from the folders' menu brings its folder along; the dice's shape is shown where it was kept.
inline void shapeNames (const juce::File& pictures)
{
    const auto folder = TriadSettings::lfoShapeFolder(); folder.getChildFile ("Names.xml").deleteFile(); for (const char* n : { "Zz one", "Zz two" }) folder.getChildFile (juce::String (n) + ".triadlfo").deleteFile(); check (triad::userShapes::save ("Zz one", { { 0, .1f, 0 }, { .3f, .9f, 0 }, { 1, .1f, 0 } }).existsAsFile(), "One of his own");
    TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); pump (100); const int lfo = p.addLfo (0); juce::ignoreUnused (lfo); e.showLfo (0, 0); pump (300); auto& panel = e.getLfoPage().getShapePanel(); auto& sheet = e.getNameSheet();
    const auto tile = [&] (const juce::String& name) -> juce::Button* { for (int page = 0; page < panel.getNumPalettePages(); ++page) { panel.setPalettePage (page); for (int i = 0; i < panel.getNumPaletteButtons(); ++i) if (panel.getPaletteButton (i)->getName() == name) return panel.getPaletteButton (i); } return nullptr; };
    const auto rename = [&] (juce::Button* b, const juce::String& to) { check (b != nullptr, "The shape that becomes " + to); realMouse::click (*b, b->getLocalBounds().getCentre().toFloat(), true); ink::settle(); auto* m = ink::open(); check (m != nullptr, "A right-click on a shape opens its menu"); realMouse::click (*m, middle (1)); pump (400); check (sheet.isOpen(), "Rename asks for the name"); sheet.box().setText (to); if (pictures != juce::File() && to == "Zz two") themeTests::snapshot (pictures, "Small-rename.png", e); realMouse::click (sheet, sheet.goArea().getCentre()); pump (400); check (! sheet.isOpen(), "Done"); };
    panel.setPaletteCategory (ShapePanel::userFolder); pump (100); rename (tile ("Zz one"), "Zz two"); check (folder.getChildFile ("Zz two.triadlfo").existsAsFile() && ! folder.getChildFile ("Zz one.triadlfo").existsAsFile() && tile ("Zz two") != nullptr, "His own shape has its new name");
    panel.setPaletteCategory (4); pump (50); panel.setPalettePage (0); const auto usual = panel.getPaletteButton (2)->getName(); rename (panel.getPaletteButton (2), "Zz saw"); check (panel.getPaletteButton (2)->getName() == "Zz saw", "Triad's own shape too"); panel.setSearch ("zz saw"); check (panel.getNumPaletteButtons() == 1, "The search finds it"); panel.setSearch ({}); panel.setPaletteCategory (4); panel.setPalettePage (0);
    { auto* b = panel.getPaletteButton (2); realMouse::click (*b, b->getLocalBounds().getCentre().toFloat(), true); ink::settle(); realMouse::click (*ink::open(), middle (4)); pump (300); check (panel.getPaletteButton (2)->getName() == usual, "Its own name again"); }
    // The folders' menu: a shape from another folder.
    panel.setPaletteCategory (4); panel.showCategoryMenu(); pump (200); check (panel.isMenuOpen() && panel.lookAt ("Hard + curve"), "Another folder in the menu"); pump (50); auto* wanted = panel.getMenuShape (9); check (wanted != nullptr, "A shape in it"); const auto name = wanted->getName(); realMouse::click (*wanted, wanted->getLocalBounds().getCentre().toFloat()); pump (300);
    check (panel.getPaletteCategory() == 5 && ! panel.isMenuOpen(), "The row under the grid goes to that folder"); bool marked = false; for (int i = 0; i < panel.getNumPaletteButtons(); ++i) marked = marked || (panel.isPaletteCurrent (i) && panel.getPaletteButton (i)->getName() == name); check (marked, "...to the page with it, and it is marked");
    // Kept from the dice.
    panel.setPaletteCategory (1); panel.getEditor().apply ([] (const triad::mod::Shape&) { return triad::mod::Shape { { 0, .13f, 0 }, { .37f, .77f, 0 }, { .37f, .2f, 0 }, { 1, .13f, 0 } }; }); const auto kept = panel.keepGenerated(); check (kept.existsAsFile() && panel.getPaletteCategory() == ShapePanel::generatedFolder, "Generated opens"); marked = false; for (int i = 0; i < panel.getNumPaletteButtons(); ++i) marked = marked || panel.isPaletteCurrent (i); check (marked, "...with the new shape marked"); kept.deleteFile(); folder.getChildFile ("Zz two.triadlfo").deleteFile(); folder.getChildFile ("Names.xml").deleteFile(); std::cout << "PASS: names for shapes, and the folder comes along" << std::endl;
}
// Triad Time: Undo and Redo on the top line, and a name for a shape.
inline void timeTop29 (const juce::File& pictures)
{
    TriadTime t; t.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); pump (200); auto* panel = first<ShapePanel> (*w, [] (ShapePanel&) { return true; }); check (panel != nullptr, "Triad Time");
    auto& undo = panel->getUndoButton(); auto& redo = panel->getRedoButton(); check (undo.getParentComponent() == w.get() && undo.getY() < 50 && redo.getX() >= undo.getRight(), "Undo and Redo are on top"); std::vector<triad::stitch::NameWord*> names; findAll (*w, names); std::vector<triad::stitch::TurningNames*> lines; findAll (*w, lines); for (auto* n : names) if (n->isShowing()) check (n->getRight() <= undo.getX(), "...right of Time and Volume"); for (auto* l : lines) if (l->isShowing()) check (l->getX() >= redo.getRight(), "...left of the presets");
    const auto was = triad::favouriteShapes::keyOf (panel->getEditor().getShape()); realMouse::click (*panel->getPaletteButton (3), { 40.0f, 14.0f }); pump (100); check (triad::favouriteShapes::keyOf (panel->getEditor().getShape()) != was, "Another shape"); panel->updateToolbar(); realMouse::click (undo, undo.getLocalBounds().getCentre().toFloat()); pump (100); check (triad::favouriteShapes::keyOf (panel->getEditor().getShape()) == was, "Undo"); realMouse::click (redo, redo.getLocalBounds().getCentre().toFloat()); pump (100); check (triad::favouriteShapes::keyOf (panel->getEditor().getShape()) != was, "Redo");
    auto* b = panel->getPaletteButton (0); realMouse::click (*b, b->getLocalBounds().getCentre().toFloat(), true); ink::settle(); realMouse::click (*ink::open(), middle (1)); pump (400); auto* sheet = first<triad::stitch::NameSheet> (*w, [] (triad::stitch::NameSheet& n) { return n.isOpen(); }); check (sheet != nullptr, "Rename: the page for a name, in Triad Time too"); if (pictures != juce::File()) snapshot_ (pictures, "Small-timerename.png", *w); check (sheet->keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)) && ! sheet->isOpen(), "Escape leaves it"); pump (300);
    if (pictures != juce::File()) snapshot_ (pictures, "Small-timetop.png", *w); std::cout << "PASS: Triad Time's top line with Undo and Redo" << std::endl;
}
// The preset menu stays open; a long name slides; a new folder while saving; the bands keep their width; an effect into another band.
inline void window29 (const juce::File& pictures)
{
    namespace tree = triad::presetTree; const auto root = TriadSettings::presetFolder(); root.getChildFile ("Zz Beats").deleteRecursively(); root.getChildFile ("Zz A preset with a name that is far too long.triadpreset").deleteFile();
    TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); pump (150); auto& menu = e.getPresetMenu(); auto& sheet = e.getNameSheet(); const juce::String longName ("Zz A preset with a name that is far too long");
    // Saving: Add folder in the list.
    e.askWhereToSave (longName); pump (400); realMouse::click (sheet, sheet.folderArea().getCentre()); pump (150); check (! sheet.addArea().isEmpty(), "Add folder stands under the folders"); realMouse::move (sheet, sheet.addArea().getCentre()); if (pictures != juce::File()) themeTests::snapshot (pictures, "Small-addfolder.png", e); realMouse::click (sheet, sheet.addArea().getCentre()); pump (100); check (sheet.isMakingFolder() && sheet.box().isEmpty(), "It asks for the folder's name"); sheet.box().setText ("Zz Beats"); if (pictures != juce::File()) themeTests::snapshot (pictures, "Small-newfolder.png", e);
    realMouse::click (sheet, sheet.goArea().getCentre()); pump (100); check (! sheet.isMakingFolder() && sheet.isOpen() && root.getChildFile ("Zz Beats").isDirectory() && sheet.box().getText() == longName, "Made, and back to the preset's name"); realMouse::click (sheet, sheet.goArea().getCentre()); pump (400); check (! sheet.isOpen() && root.getChildFile ("Zz Beats").getChildFile (longName + ".triadpreset").existsAsFile(), "Saved into it");
    // Its name is too long for the top line: it slides.
    pump (300); check (! stitch::presetBarSliding (e.getPresetBar()).isEmpty(), "A long name"); float most = 0; for (int k = 0; k < 40; ++k) { pump (100); most = juce::jmax (most, stitch::presetBarSlid (e.getPresetBar())); } check (most > 30.0f, "It slides along by itself once (" + juce::String (most) + ")"); if (pictures != juce::File()) themeTests::snapshot (pictures, "Small-longname.png", e);
    // The menu: a click loads, and it stays; Close closes it.
    stitch::openPresetMenu (menu, e.presetFolders(), {}); pump (500); realMouse::click (menu, stitch::presetMenuSpot (menu, -1, -1, 0)); pump (400); const auto names = stitch::presetMenuNames (menu); check (names.size() > 4, "Presets"); realMouse::click (menu, stitch::presetMenuSpot (menu, -1, 2)); pump (300); check (stitch::isPresetMenuOpen (menu) && p.getPresetName() == names[2], "A click loads " + names[2] + " and the menu stays"); check (stitch::presetBarSliding (e.getPresetBar()).isEmpty(), "A short name stands still"); if (pictures != juce::File()) themeTests::snapshot (pictures, "Small-menustays.png", e);
    realMouse::click (menu, stitch::presetMenuSpot (menu, -1, 3)); pump (300); check (stitch::isPresetMenuOpen (menu) && p.getPresetName() == names[3], "The next one"); realMouse::click (menu, stitch::presetMenuClose (menu).getCentre()); pump (400); check (! stitch::isPresetMenuOpen (menu), "Close");
    // The columns.
    p.initialize(); pump (200); e.refreshNow(); const int bands = p.getBandCount(); while (p.getBandCount() < 4) p.addBand(); pump (200); e.refreshNow(); const int wide = e.getStrip (0)->getWidth(); const auto dist = StitchFx::makeDescription ("Distortion"), dim = StitchFx::makeDescription ("Hyper / Dimension"); check (p.loadEffect (0, 0, dist, false).isEmpty() && p.loadEffect (0, 1, dim, false).isEmpty(), "Two effects in band 1"); while (p.getBandCount() < 6) p.addBand(); pump (200); e.refreshNow(); check (e.getStrip (0)->getWidth() == wide && e.getStrip (5)->getRight() > 1000 && wide > 215, "Six bands: as wide as with four (" + juce::String (wide) + "), the row is scrolled"); if (pictures != juce::File()) themeTests::snapshot (pictures, "Small-columns.png", e); juce::ignoreUnused (bands);
    // Into another band.
    if (auto* fx = dynamic_cast<StitchFx*> (p.getHostedEffect (0, 0))) fx->chooseMode (7); p.setSlotMix (0, 0, 42.0f); auto* row = first<SlotRow> (*e.getStrip (0), [] (SlotRow&) { return true; }); check (row != nullptr, "The first row"); realMouse::click (*row, { 60.0f, 16.0f }, true); ink::settle(); check (ink::open() != nullptr, "Its menu"); if (pictures != juce::File()) themeTests::snapshot (pictures, "Small-slotmenu.png", e); realMouse::click (*ink::open(), middle (-1)); pump (300); check (ink::open() != nullptr, "Add to band: which one"); if (pictures != juce::File()) themeTests::snapshot (pictures, "Small-addtoband.png", e);
    realMouse::click (*ink::open(), middle (500 + 2)); pump (300); auto* there = dynamic_cast<StitchFx*> (p.getHostedEffect (2, 0)); check (there != nullptr && there->face().mode() == 7 && std::abs (p.getSlotMix (2, 0) - 42.0f) < 0.1f && p.getHostedEffect (0, 0) != nullptr, "The same effect with the same settings in band 3, and still in band 1"); check (p.addEffectToBand (0, 0, TriadProcessor::postBand).isEmpty() && p.getHostedEffect (TriadProcessor::postBand, 0) != nullptr, "Post too");
    root.getChildFile ("Zz Beats").deleteRecursively(); std::cout << "PASS: the preset menu, long names, folders, columns, Add to band" << std::endl;
}
// The copy a DAW still has in memory, while a newer one is installed.
inline void waitingCopy()
{
    const auto temp = juce::File::createTempFile ("bundle"); const auto exe = temp.getChildFile ("Triad Time.vst3/Contents/MacOS/Triad Time"); exe.create(); const auto plist = temp.getChildFile ("Triad Time.vst3/Contents/Info.plist"); const auto put = [&] (const char* v) { plist.replaceWithText (juce::String ("<plist><dict>\n<key>CFBundleShortVersionString</key>\n\t<string>") + v + "</string>\n</dict></plist>"); };
    using U = triad::Updater; put ("0.30.0"); check (U::waitingIn (exe, "0.29.0") == "0.30.0", "A newer one is installed"); put ("0.29.0"); check (U::waitingIn (exe, "0.29.0").isEmpty(), "This one"); put ("0.28.0"); check (U::waitingIn (exe, "0.29.0").isEmpty(), "An older one"); check (U::waitingIn (temp.getChildFile ("x"), "0.29.0").isEmpty(), "No bundle"); temp.deleteRecursively(); std::cout << "PASS: a copy that waits for the DAW to be quit" << std::endl;
}
inline void run (const juce::File& pictures) { waitingCopy(); effectWindows(); window29 (pictures); shapeNames (pictures); timeTop29 (pictures); smallPictures (pictures); }
}
