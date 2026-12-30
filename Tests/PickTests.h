#pragma once
#include "../Source/FactoryPresets.h"
#include "../Source/TriadTime.h"
#include <set>
#include "LookTests.h"
#include "../Source/MatrixPage.h"
#include "../Source/BandStrip.h"
#include "../Source/TriadSplit.h"
#include "../Source/Stitch/StitchFace.h"

// Thomas's picks of 26 December 2026 (SoundStitch/STYLE.md), in every window of Triad, Triad Time and Triad Split: hints of a few
// words over everything, values typed in the same letters, undo and redo's sign, Prev and Next, the preset menu, and the
// Distortion's pictures, which move with the sound.
namespace pickTests
{
using fxTests::check; using fxTests::findAll; using lookTests::pump; using lookTests::soon; using lookTests::apart; using lookTests::light;
inline juce::String nameOf (juce::Component& c)
{
    juce::String s (typeid (c).name()); if (auto* b = dynamic_cast<juce::TextButton*> (&c)) s << " \"" << b->getButtonText() << "\""; else if (c.getName().isNotEmpty()) s << " (" << c.getName() << ")";
    return s + " " + c.getBounds().toString();
}
// The word the mouse finds on `c` in the window: its own, or what it lies in (a slider's inner parts, a button on a card).
inline juce::String wordOn (juce::Component* c, juce::Component& window)
{
    for (; c != nullptr && c != &window; c = c->getParentComponent()) { if (dynamic_cast<juce::TextEditor*> (c) != nullptr) return "(typing)"; if (const auto w = stitch::hintOf (*c); w.isNotEmpty()) return w; }
    return {};
}
// Everything to click in a window says what it does, in at most 34 letters; there is no box with a sentence anywhere.
inline int everywhere (juce::Component& window, const juce::String& where)
{
    int found = 0; std::vector<juce::Component*> all; findAll (window, all);
    juce::StringArray missing;
    for (auto* c : all)
    {
        check (dynamic_cast<juce::TooltipWindow*> (c) == nullptr, where + ": no window for sentences");
        if (auto* t = dynamic_cast<juce::TooltipClient*> (c)) check (t->getTooltip().length() <= 34 && ! t->getTooltip().containsChar ('\n'), where + ": only a few words: " + t->getTooltip());
        if (! c->isShowing() || c->getWidth() < 1 || c->getHeight() < 1) continue;
        const bool worked = dynamic_cast<juce::Button*> (c) != nullptr || dynamic_cast<juce::Slider*> (c) != nullptr || dynamic_cast<juce::ComboBox*> (c) != nullptr
                            || (dynamic_cast<juce::Label*> (c) != nullptr && dynamic_cast<juce::Label*> (c)->isEditable());
        if (! worked) continue;
        ++found; if (wordOn (c, window).isEmpty()) missing.addIfNotAlreadyThere (nameOf (*c));
    }
    for (const auto& m : missing) std::cout << "  no hint in " << where << ": " << m << std::endl;
    check (missing.isEmpty(), where + ": a hint over everything that can be clicked");
    std::vector<stitch::Hints*> layers; findAll (window, layers); check (layers.size() == 1 && layers.front()->getBounds() == layers.front()->getParentComponent()->getLocalBounds(), where + ": one layer for the hints, over all of it");
    return found;
}
// The word fades in under the control, on the same black as round it.
inline void shows (juce::Component& window, juce::Component& on, const juce::String& word, juce::Colour ground, const juce::String& where)
{
    std::vector<stitch::Hints*> layers; findAll (window, layers); auto& h = *layers.front(); auto& parent = *h.getParentComponent();
    const auto shot = [&] { return h.createComponentSnapshot (h.getLocalBounds(), false, 1.0f); };
    h.look (nullptr, 0.1); for (int k = 0; k < 30; ++k) h.look (nullptr, 0.1); check (h.strength() <= 0.0f && light (shot()) < 0.01, where + ": nothing without the mouse");
    h.look (&on, 0.1); check (h.strength() <= 0.0f, where + ": not at once"); for (int k = 0; k < 20; ++k) h.look (&on, 0.1);
    check (h.strength() >= 1.0f && h.shown() == word, where + ": \"" + word + "\", not \"" + h.shown() + "\"");
    if (on.getWidth() <= 300 && on.getHeight() <= 96)   // (over something large it stands by the mouse, which may be anywhere here)
    {
    const auto im = shot(); int same = 0, bright = 0, seen = 0;
    for (int y = 0; y < im.getHeight(); ++y) for (int x = 0; x < im.getWidth(); ++x) if (const auto c = im.getPixelAt (x, y); c.getAlpha() > 250) { ++seen; same += std::abs (c.getRed() - ground.getRed()) + std::abs (c.getGreen() - ground.getGreen()) + std::abs (c.getBlue() - ground.getBlue()) <= 3; bright += c.getBrightness() > 0.7f; }
    check (seen > 400 && same > seen * 0.6 && bright > 40, where + ": white letters on the black round them (" + juce::String (seen) + ", " + juce::String (same) + ", " + juce::String (bright) + ")");
    }
    h.look (nullptr, 0.1); for (int k = 0; k < 10; ++k) h.look (nullptr, 0.1); check (h.strength() <= 0.0f, where + ": gone again"); juce::ignoreUnused (parent);
}
inline void type (juce::TextEditor* box, const juce::String& text, const juce::String& what)
{
    check (box != nullptr && box->isVisible() && box->getWidth() >= 40, what + ": a box to type into"); if (box == nullptr) return;
    check (box->findColour (juce::TextEditor::outlineColourId).isTransparent() && box->findColour (juce::TextEditor::highlightColourId).isTransparent() && std::abs (box->getFont().getHeight() - stitch::body (14.0f, true).getHeight()) < 0.01f, what + ": in the hints' letters, without a frame (" + juce::String (box->getFont().getHeight(), 2) + ", " + box->findColour (juce::TextEditor::outlineColourId).toString() + ", " + box->findColour (juce::TextEditor::highlightColourId).toString() + ")");
    box->setText (text, false); if (box->onReturnKey) box->onReturnKey();
}

inline void hints()
{
    TriadProcessor p; p.prepareToPlay (48000.0, 512); p.loadEffect (0, 0, StitchFx::makeDescription ("Reverb"), false); p.loadEffect (0, 1, StitchFx::makeDescription ("Delay"), false); p.loadEffect (1, 0, StitchFx::makeDescription ("Distortion"), false);
    p.linkEdgesToLfo (0, 1);
    TriadEditor e (p); juce::Component daw; daw.setSize (1500, 1000); daw.addAndMakeVisible (e); daw.addToDesktop (0); daw.setVisible (true); pump (60); e.refreshNow();
    int n = everywhere (e, "Triad's bands"); e.togglePre(); e.togglePost(); pump (60); e.refreshNow(); n += everywhere (e, "Triad with PRE and POST");
    shows (e, e.getUndoButton(), "Undo", stitch::page(), "Undo in a DAW's window");
    std::vector<CrossoverDisplay*> displays; findAll (e, displays); auto& d = *displays.front();
    std::vector<SlotRow*> rows; findAll (e, rows); check (! rows.empty(), "Rows of effects");
    for (const int tab : { 1, 2 })
    {
        e.setTab (tab == 1 ? TriadEditor::Tab::lfo : TriadEditor::Tab::matrix); pump (80); n += everywhere (e, tab == 1 ? "The LFO page" : "The Matrix");
        if (tab == 1)
        {
            std::vector<GenerateDrawer*> drawers; findAll (e, drawers);
            for (auto* x : drawers) { x->setOpen (true, false); pump (60); n += everywhere (e, "The LFO page with a drawer open"); x->setOpen (false, false); }
            pump (30); auto& grid = e.getLfoPage().getEditor(); shows (e, grid, "Double-click for a point", stitch::display(), "Over the grid");
        }
    }
    for (int k = 0; k < SettingsPanel::numPages; ++k) { e.openSettings ((SettingsPanel::Page) k); pump (30); n += everywhere (e, "The settings, page " + juce::String (k + 1)); } e.getSettingsPanel().close();
    e.setTab (TriadEditor::Tab::bands); e.openPluginSearch (0, 0); pump (40); n += everywhere (e, "The search"); e.getPluginSearch().close();
    daw.removeChildComponent (&e); juce::ignoreUnused (d);

    TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->addToDesktop (0); w->setVisible (true); pump (60); n += everywhere (*w, "Triad Time");
    std::vector<GenerateDrawer*> drawers; findAll (*w, drawers); for (auto* x : drawers) { x->setOpen (true, false); pump (60); n += everywhere (*w, "Triad Time with a drawer open"); x->setOpen (false, false); }
    TriadSplit s; std::unique_ptr<juce::AudioProcessorEditor> sw (s.createEditorIfNeeded()); sw->addToDesktop (0); sw->setVisible (true); pump (60); n += everywhere (*sw, "Triad Split");
    juce::StringArray listed; for (const auto& g : StitchFx::groups()) listed.addArray (g.second);
    for (const auto& name : listed)
    {
        StitchFx fx (name); fx.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> f (fx.createEditorIfNeeded()); f->addToDesktop (0); f->setVisible (true); pump (10); n += everywhere (*f, name);
        fx.editorBeingDeleted (f.get());
    }
    std::cout << "  " << n << " things to click, each with its few words" << std::endl;
}

inline void typing()
{
    TriadProcessor p; p.prepareToPlay (48000.0, 512); p.loadEffect (0, 0, StitchFx::makeDescription ("Reverb"), false);
    TriadEditor e (p); e.addToDesktop (0); e.setVisible (true); pump (60); e.refreshNow();
    std::vector<CrossoverDisplay*> displays; findAll (e, displays); auto& d = *displays.front();
    // The split's frequency and its slope.
    d.typeFrequency (0); type (d.getTypingBox(), "320", "A split's frequency"); check (std::abs (p.effectiveCrossovers()[0] - 320.0f) < 1.0f, "...320 Hz");
    d.typeFrequency (1); type (d.getTypingBox(), "3.1k", "...with a k"); check (std::abs (p.effectiveCrossovers()[1] - 3100.0f) < 10.0f, "...3.1 kHz");
    d.typeFrequency (0); if (auto* box = d.getTypingBox()) { box->setText ("900", false); box->onEscapeKey(); } check (std::abs (p.effectiveCrossovers()[0] - 320.0f) < 1.0f && d.getTypingBox() == nullptr, "Escape leaves it");
    d.typeFrequency (0); type (d.getTypingBox(), "what", "...no number"); check (std::abs (p.effectiveCrossovers()[0] - 320.0f) < 1.0f, "...changes nothing");
    d.typeSlope (0); type (d.getTypingBox(), "48 dB", "A slope"); check (triad::CrossoverFilter::dbPerOctave (p.getCrossoverSlope (0)) == 48, "...48 dB");
    d.typeSlope (0); type (d.getTypingBox(), "500", "A slope too steep"); check (p.getCrossoverSlope (0) == triad::CrossoverFilter::maxOrder, "...as steep as it goes");
    // Every plain slider, on every page.
    int typed = 0; const auto sliders = [&typed] (juce::Component& window, const juce::String& where)
    {
        std::vector<triad::stitch::ValueSlider*> all; findAll (window, all);
        for (auto* s : all) if (s->isShowing() && s->isEnabled())
        {
            const double was = s->getValue(), to = std::round (s->getMinimum() + (s->getMaximum() - s->getMinimum()) * (was > (s->getMinimum() + s->getMaximum()) * 0.5 ? 0.25 : 0.75));
            int begun = 0, ended = 0; juce::Slider::Listener* none = nullptr; juce::ignoreUnused (none);
            const auto start = s->onDragStart, end = s->onDragEnd; s->onDragStart = [&] { ++begun; if (start) start(); }; s->onDragEnd = [&] { ++ended; if (end) end(); };
            s->startTyping(); auto* box = s->typingBox(); check (box != nullptr && box->getParentComponent()->getLocalBounds().contains (box->getBounds()), where + ": the box is in sight for " + nameOf (*s));
            type (box, juce::String (to) + " %", where); check (std::abs (s->getValue() - to) <= 1.01 && begun == 1 && ended == 1, where + ": typed " + juce::String (to) + ", it is " + juce::String (s->getValue()) + " in " + nameOf (*s));
            s->onDragStart = start; s->onDragEnd = end; ++typed;
        }
        // Sound Stitch's knobs and faders type on a right-click too.
        std::vector<juce::Slider*> any; findAll (window, any);
        for (auto* s : any) if (s->isShowing() && s->isEnabled() && dynamic_cast<triad::stitch::ValueSlider*> (s) == nullptr)
        {
            const auto at = s->getLocalBounds().getCentre().toFloat(); const auto now = juce::Time::getCurrentTime();
            s->mouseDown ({ juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys (juce::ModifierKeys::rightButtonModifier), 1, 0, 0, 0, 0, s, s, now, at, now, 1, false });
            juce::TextEditor* box = nullptr; std::vector<juce::TextEditor*> boxes; findAll (*s, boxes); for (auto* b : boxes) if (b->isVisible()) box = b;
            check (box != nullptr, where + ": a right-click types into " + nameOf (*s)); ++typed; if (box != nullptr && box->onEscapeKey) box->onEscapeKey(); pump (2);
        }
    };
    sliders (e, "The bands");
    e.setTab (TriadEditor::Tab::lfo); pump (80); std::vector<GenerateDrawer*> drawers; findAll (e, drawers);
    std::vector<ShapePanel*> panels; findAll (e, panels); auto& shapes = *panels.front();
    for (auto* x : drawers) { x->setOpen (true, false); pump (60); sliders (e, "The LFO page"); x->setOpen (false, false); }
    // How long and how fine.
    const auto& lengths = triad::mod::lengths();
    for (int i = 0; i < (int) lengths.size(); ++i) { const int back = ShapePanel::lengthFromText (lengths[(size_t) i].label); check (back >= 0 && juce::String (lengths[(size_t) back].label) == lengths[(size_t) i].label, juce::String ("A length can be typed as it is written: ") + lengths[(size_t) i].label); }
    check (ShapePanel::lengthFromText ("nothing") < 0 && ShapePanel::lengthFromText ("") < 0 && juce::String (lengths[(size_t) juce::jmax (0, ShapePanel::lengthFromText ("2"))].label).startsWithIgnoreCase ("2 bar"), "...a number alone: bars");
    shapes.typeLength(); type (shapes.getTypingBox(), "1/8", "A length"); check (juce::String (lengths[(size_t) p.getLfoInfo (e.getLfoPage().getBand(), 0).length].label) == "1/8", "...1/8");
    shapes.typeLength(); type (shapes.getTypingBox(), "seven", "...no length"); check (juce::String (lengths[(size_t) p.getLfoInfo (e.getLfoPage().getBand(), 0).length].label) == "1/8", "...changes nothing");
    shapes.typeGrid(); type (shapes.getTypingBox(), "1/32T", "The grid"); check (e.getLfoPage().getEditor().gridDivision == 32 && e.getLfoPage().getEditor().triplet, "...1/32T");
    shapes.typeGrid(); type (shapes.getTypingBox(), "8", "The grid"); check (e.getLfoPage().getEditor().gridDivision == 8 && ! e.getLfoPage().getEditor().triplet, "...8");
    e.setTab (TriadEditor::Tab::matrix); pump (80); sliders (e, "The Matrix");
    TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->addToDesktop (0); w->setVisible (true); pump (60);
    drawers.clear(); findAll (*w, drawers); for (auto* x : drawers) { x->setOpen (true, false); pump (60); sliders (*w, "Triad Time"); x->setOpen (false, false); }
    { StitchFx fx ("Delay"); fx.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> f (fx.createEditorIfNeeded()); f->addToDesktop (0); f->setVisible (true); pump (10); sliders (*f, "The Delay"); fx.editorBeingDeleted (f.get()); }
    std::cout << "  " << typed << " knobs and sliders typed into" << std::endl;
}

inline void presets()
{
    const auto root = TriadSettings::presetFolder(); const auto a = root.getChildFile ("Aa Pick Test"), b = root.getChildFile ("Ab Pick Test"); a.deleteRecursively(); b.deleteRecursively(); a.createDirectory(); b.createDirectory();
    {
        TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.addToDesktop (0); e.setVisible (true);
        const auto save = [&] (const juce::File& folder, const juce::String& name, const juce::String& fx, float hz) { TriadProcessor q; q.prepareToPlay (48000.0, 512); if (fx.isNotEmpty()) q.loadEffect (0, 0, StitchFx::makeDescription (fx), false); { auto* cut = q.crossoverParameter (0); cut->setValueNotifyingHost (cut->convertTo0to1 (hz)); } check (q.createPresetXml()->writeTo (folder.getChildFile (name + ".triadpreset")), "A preset is written"); };
        save (a, "One", "Reverb", 101.0f); save (a, "Two", "Distortion", 102.0f); save (b, "One", {}, 103.0f);
        const auto every = e.presetFolders(); std::vector<stitch::PresetFolder> folders; for (const auto& f : every) if (f.section == "User") folders.push_back (f); std::rotate (folders.begin(), folders.begin() + 1, folders.end());   // (here: the two folders, then one's own)
        check (folders.size() >= 3 && folders[0].name == "Aa Pick Test" && folders[1].name == "Ab Pick Test" && folders.back().name == "My presets", "One's own presets, and the folders beside them");
        check (folders[0].items.size() == 2 && folders[0].items[0].name == "One" && folders[0].items[0].effects == std::vector<juce::String> { "Reverb" } && folders[0].items[1].effects == std::vector<juce::String> { "Distortion" } && folders[1].items[0].effects.empty(), "...with their presets, and which effects are in each");
        const auto hz = [&] { return (int) std::lround (p.effectiveCrossovers()[0]); };
        e.presetPicked (folders[0].items[1].id); check (p.getPresetName() == "Two" && hz() == 102, "Picking one loads it");
        e.stepPreset (1); check (p.getPresetName() == "One" && hz() == 103, "Next: the folder after it (" + juce::String (hz()) + ")"); e.stepPreset (-1); check (hz() == 102, "Prev: back"); e.stepPreset (-1); check (hz() == 101, "...and again");
        const auto& own = triad::factoryPresets::list(); e.stepPreset (-1); check (own.size() >= 46 && p.getPresetName() == own.back().name, "Before one's own: the last of Triad's"); e.stepPreset (1); check (hz() == 101, "...and on"); e.presetPicked (1); check (p.getPresetName() == "Init", "Init"); e.stepPreset (1); check (p.getPresetName() == own.front().name, "After Init: the first of Triad's"); e.stepPreset (-1); check (p.getPresetName() == "Init", "...and back"); e.presetPicked (folders[0].items[0].id); check (hz() == 101, "One's own again");
        // The menu itself: opened by the name, folders on the left, a click on one shows its presets, a click on one of those loads it.
        pump (30); auto& menu = e.getPresetMenu(); stitch::openPresetMenu (menu, e.presetFolders(), "One"); check (soon (500, [&] { return stitch::isPresetMenuOpen (menu) && menu.isVisible(); }), "The menu is open");
        everywhere (e, "Triad with the preset menu");
        const auto click = [&] (juce::Point<float> at) { const auto now = juce::Time::getCurrentTime(); const auto source = juce::Desktop::getInstance().getMainMouseSource(); const juce::MouseEvent down (source, at, juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier), 1, 0, 0, 0, 0, &menu, &menu, now, at, now, 1, false), move (source, at, juce::ModifierKeys(), 0, 0, 0, 0, 0, &menu, &menu, now, at, now, 0, false); menu.mouseMove (move); pump (40); menu.mouseDown (down); menu.mouseUp (down); pump (400); };
        click (stitch::presetMenuFolder (menu, "Ab Pick Test", false).getCentre()); check (stitch::isPresetMenuOpen (menu) && hz() == 101, "A click on a folder shows it and loads nothing");
        click (stitch::presetMenuSpot (menu, -1, 0)); check (hz() == 103, "...a click on a preset loads it (" + juce::String (hz()) + ")");
        stitch::closePresetMenu (menu); check (soon (400, [&] { return ! stitch::isPresetMenuOpen (menu); }), "...and it closes");
        // Undo and redo do what they did.
        e.undo(); check (hz() != 103 || p.getPresetName() != "One", "Undo"); e.redo(); check (hz() == 103, "Redo");
        // The sections: Mix, Motion, Time, User; a click on one shows its categories, a preset of Triad's is loaded from there.
        stitch::openPresetMenu (menu, every, {}); pump (500); { const auto box = stitch::presetMenuBox (menu); check (menu.getLocalBounds().toFloat().contains (box), "The menu is in the window"); for (int k = 0; k < 4; ++k) check (box.contains (stitch::presetMenuSpot (menu, -1, 0, k)), "Four sections"); }
        click (stitch::presetMenuSpot (menu, -1, 0, 1)); check (stitch::isPresetMenuOpen (menu), "A click on a section loads nothing"); click (stitch::presetMenuSpot (menu, 3, 0)); click (stitch::presetMenuSpot (menu, -1, 1)); check (p.getPresetName() == "Neon Stairs", "Motion, Arps, the second: " + p.getPresetName()); stitch::closePresetMenu (menu); pump (400);
        // The effects at its foot, clicked on and off, and the search: what is left has them all, or that name, wherever it stands (647).
        stitch::openPresetMenu (menu, every, {}); pump (500); const auto names = [&] { return stitch::presetMenuNames (menu); }; const int whole = names().size(); const auto effectsOf = [&] (const juce::String& n) { for (const auto& f : every) for (const auto& i : f.items) if (i.name == n) return i.effects; return std::vector<juce::String>(); }; const auto hasIt = [&] (const juce::String& n, const juce::String& fx) { const auto e2 = effectsOf (n); return std::find (e2.begin(), e2.end(), fx) != e2.end(); };
        check (whole > 40 && names()[0] == own.front().name, "All of the first section stands there first"); click (stitch::presetMenuSpot (menu, -1, 0, 100 + 8)); click (stitch::presetMenuSpot (menu, -1, 0, 100 + 14)); check (names().size() < whole, "Chorus and Reverb clicked on: fewer (" + juce::String (names().size()) + ")"); for (const auto& n : names()) { check (hasIt (n, "Chorus") && hasIt (n, "Reverb"), n + " has both"); for (const auto& x : effectsOf (n)) check (x == "Chorus" || x == "Reverb", n + " has no other (0.31.0)"); }
        check (stitch::isPresetMenuOpen (menu), "...and it stays open"); click (stitch::presetMenuSpot (menu, -1, 0, 100 + 8)); click (stitch::presetMenuSpot (menu, -1, 0, 100 + 14)); check (names().size() == whole, "Clicked off: all of them again");
        stitch::siftPresetMenu (menu, {}, "neon st"); pump (100); check (names().contains ("Neon Stairs"), "Typed: found, in another section"); stitch::siftPresetMenu (menu, { "Triad Time" }, {}); pump (100); for (const auto& n : names()) check (hasIt (n, "Triad Time") && effectsOf (n).size() == 1, n + " has only that"); stitch::siftPresetMenu (menu, { "Triad Volume" }, "zzzz"); pump (100); check (names().isEmpty(), "Nothing like that"); stitch::closePresetMenu (menu); pump (400);
    }
    a.deleteRecursively(); b.deleteRecursively();
}
// Every preset Triad comes with opens, with nothing missing, and keeps the rules (docs/V27-PRESETS.md).
inline void factory()
{
    const auto& all = triad::factoryPresets::list(); std::set<juce::String> names; juce::StringArray sections; check (all.size() >= 230, "They are in the plug-in: " + juce::String ((int) all.size()));
    for (int i = 0; i < (int) all.size(); ++i)
    {
        const auto& e = all[(size_t) i]; sections.addIfNotAlreadyThere (e.section); check (names.insert (e.name).second, "One name, one preset: " + e.name); check (! e.effects.empty() && triad::factoryPresets::find (e.name) == i, "...found by it"); const auto xml = triad::factoryPresets::load (i); check (xml != nullptr, "It is there: " + e.name);
        TriadProcessor p; p.prepareToPlay (48000.0, 512); p.loadPresetXml (*xml); check (p.getPresetName() == e.name && p.getBandCount() == 3, "Three bands: " + e.name); std::set<juce::String> seen; int moving = 0;
        for (int b : { TriadProcessor::preBand, 0, 1, 2, TriadProcessor::postBand })
        {
            for (int s = 0; s < p.getSlotCount (b); ++s) if (const auto info = p.getSlotInfo (b, s); info.hasContent) { check (info.loaded && info.format == "Triad", "Triad's own effects: " + e.name + ", " + info.name); seen.insert (info.name); if (auto* t = dynamic_cast<TriadTime*> (p.getHostedEffect (b, s)); t != nullptr && ! TriadProcessor::isExtraChain (b)) for (const auto& q : t->getShape (0, t->getSlot (0))) check (q.y > 0.999f, "Time only in Pre or Post: " + e.name); }
            for (int l = 0; l < p.getLfoCount (b); ++l) if (p.isLfoOn (b, l)) { ++moving; const double bars = triad::mod::lengthInBeats (p.getLfoInfo (b, l).length, 4.0) / 4.0; check (bars == 2.0 || bars == 4.0 || bars == 8.0, "2, 4 or 8 bars: " + e.name); }
        }
        check (seen == std::set<juce::String> (e.effects.begin(), e.effects.end()), "Its icons are its effects: " + e.name); if (e.section == "Mix") check (moving == 0, "Mix: nothing on the LFOs: " + e.name); if (e.section == "Motion") check (moving > 0, "Motion moves: " + e.name);
        juce::AudioBuffer<float> x (2, 512); juce::MidiBuffer m; juce::Random r (i); float most = 0; for (int k = 0; k < 60; ++k) { for (int c = 0; c < 2; ++c) for (int n = 0; n < 512; ++n) x.setSample (c, n, 0.2f * (r.nextFloat() * 2 - 1)); p.processBlock (x, m); most = juce::jmax (most, x.getMagnitude (0, 512)); } check (std::isfinite (most) && most < 8.0f, "It sounds: " + e.name);
    }
    check (sections == juce::StringArray { "Mix", "Motion", "Time" }, "Mix, Motion, Time"); std::cout << "PASS: " << all.size() << " presets in the plug-in" << std::endl;
}

inline void signs()
{
    const auto draw = [] (bool redo, bool lit) { return lookTests::picture (80, 80, [&] (juce::Graphics& g) { stitch::drawSign (g, { 20, 20, 40, 40 }, redo, lit); }); };
    const auto undo = draw (false, false), redo = draw (true, false), lit = draw (false, true); check (light (undo) > 20.0 && apart (lit, undo) > 0.1 * light (undo), "Undo's sign is drawn, and lit under the mouse (" + juce::String (light (undo), 0) + ", " + juce::String (light (lit), 0) + ")");
    // (compared point by point, without the drawing system, so it is the same check on a Mac and on Windows)
    const auto onBlack = [] (const juce::Image& im, bool round) { juce::Image out (juce::Image::ARGB, 80, 80, true, juce::SoftwareImageType()); for (int y = 0; y < 80; ++y) for (int x = 0; x < 80; ++x) out.setPixelAt (x, y, juce::Colours::black.overlaidWith (im.getPixelAt (round ? 79 - x : x, y))); return out; };
    const auto turned = onBlack (undo, true), plain = onBlack (redo, false);
    check (apart (turned, plain) < 0.12 * light (plain), "Redo is undo the other way round (" + juce::String (apart (turned, plain) / light (plain), 3) + ")");
    // Prev and Next: words, and what they do.
    int steps = 0; triad::stitch::StepWord prev (-1, "The page before"), next (1, "The page after"); prev.onClick = [&] { --steps; }; next.onClick = [&] { ++steps; }; prev.setSize (44, 24); next.setSize (44, 24);
    check (prev.getName() == "Prev" && next.getName() == "Next", "The words"); prev.onClick(); next.onClick(); next.onClick(); check (steps == 1, "...and their steps");
    for (auto* b : { &prev, &next }) { check (light (b->createComponentSnapshot (b->getLocalBounds(), true, 2.0f)) > 30.0, "...drawn"); b->setEnabled (false); check (light (b->createComponentSnapshot (b->getLocalBounds(), true, 2.0f)) > 5.0, "...and grey at the last page"); }
}

inline void distortion()
{
    StitchFx fx ("Distortion"); fx.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (fx.createEditorIfNeeded()); w->addToDesktop (0); w->setVisible (true);
    juce::AudioBuffer<float> audio (2, 512); juce::MidiBuffer midi; const auto play = [&] (float level) { for (int i = 0; i < 512; ++i) for (int c = 0; c < 2; ++c) audio.setSample (c, i, level * std::sin ((float) i * 0.05f)); fx.processBlock (audio, midi); };
    for (int k = 0; k < 40; ++k) play (0.0f); check (fx.getLoudness() < 0.001f, "Silence"); play (0.8f); const float hit = fx.getLoudness(); check (hit > 0.2f, "A hit is loud at once (" + juce::String (hit, 2) + ")");
    for (int k = 0; k < 20; ++k) play (0.0f); const float after = fx.getLoudness(); check (after < 0.3f * hit && after > 0.0f, "...and falls off (" + juce::String (after, 2) + ")");
    fx.editorBeingDeleted (w.get()); w.reset();
    // Each type's picture moves with a hit: the same picture twice while one low note goes on, and once with a hit in it.
    juce::Component stage; stage.setSize (820, 200); stage.addToDesktop (0); stage.setVisible (true); const int modes = triad::live::Face::make ("Distortion")->modes().size(); check (modes == 16, "16 types");
    for (int m = 0; m < modes; ++m)
    {
        double best = 0.0; for (int attempt = 0; attempt < 6 && best < 2.0; ++attempt)
        {
            std::array<std::unique_ptr<triad::live::Face>, 3> faces; std::array<float, 3> loud { 0.02f, 0.02f, 0.02f }; std::array<int, 3> notes {};
            for (size_t k = 0; k < 3; ++k) { auto& f = faces[k]; f = triad::live::Face::make ("Distortion"); f->chooseMode (m); f->set (f->mainKnob(), 0.7f); f->notesHeard = [&notes, k] { return notes[k]; }; f->loudness = [&loud, k] { return loud[k]; }; auto* pic = f->picture (juce::Colour (0xffe4574e)); stage.addAndMakeVisible (pic); pic->setBounds ((int) k * 250, 0, 246, 138); f->refreshPicture(); }
            pump (120); loud[2] = 0.9f; ++notes[2]; pump (70); loud[2] = 0.5f; pump (50);
            std::array<juce::Image, 3> im; for (size_t k = 0; k < 3; ++k) { auto* pic = faces[k]->picture (juce::Colour (0xffe4574e)); im[k] = pic->createComponentSnapshot (pic->getLocalBounds(), true, 1.0f); }
            best = juce::jmax (best, apart (im[2], im[0]) / juce::jmax (1.0, apart (im[1], im[0]), 0.02 * light (im[0]))); stage.removeAllChildren();
        }
        check (best >= 2.0, triad::live::Face::make ("Distortion")->modes()[m] + "'s picture moves with a hit (" + juce::String (best, 1) + ")");
    }
}
inline void run()
{
    signs(); hints(); typing(); presets(); factory(); distortion();
    std::cout << "PASS: hints, typed values, undo and redo, Prev and Next, the preset menu, the Distortion's pictures" << std::endl;
}
}
