#pragma once
// 751 on (29 December 2026, 12:28: "GIF and PNG mockups of all these new things"): 0.29.0 filmed as it is. The real windows, the real mouse (XTest), every film with one still picture.
// The windows run at their own speed; a picture that comes late moves the film's clock along (tools/film.sh says how late).
#include "Mock56.h"
#include "../Source/TriadTime.h"
#include "../Source/Stitch/NameSheet.h"
namespace mockpointer { void moveTo (int x, int y); void press (int which, bool down); }
namespace mock57
{
using namespace mock55; namespace ink = triad::ink; namespace stitch_ = triad::stitch;
inline void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
template <class T> void all (juce::Component& c, std::vector<T*>& to) { for (auto* k : c.getChildren()) { if (auto* t = dynamic_cast<T*> (k)) to.push_back (t); all (*k, to); } }
template <class T> T* one (juce::Component& c, std::function<bool (T&)> fits = {}) { std::vector<T*> v; all (c, v); for (auto* t : v) if (t->isShowing() && (! fits || fits (*t))) return t; return nullptr; }
inline P on (juce::Component& c, P at) { return c.localPointToGlobal (at); }
inline P mid (juce::Component& c) { return on (c, c.getLocalBounds().toFloat().getCentre()); }
inline P item (int id) { auto* m = ink::open(); jassert (m != nullptr); return on (*m, ink::boundsOf (id).getCentre()); }

inline S filmDither { "bayer:bayer_scale=4" };   // "none": smaller, for flat pictures
struct Film
{
    // Moves and presses go straight to the window under the mouse (X's own events can wait behind the windows' messages here for ever); the real pointer comes along, for who asks where it is.
    juce::ComponentPeer* pressed = nullptr;
    void tell (juce::ModifierKeys mods) { auto* peer = pressed; if (peer == nullptr) { auto& desk = juce::Desktop::getInstance(); for (int i = desk.getNumComponents(); --i >= 0 && peer == nullptr;) if (auto* c = desk.getComponent (i); c->isVisible() && c->getBounds().toFloat().contains (at)) peer = c->getPeer(); } if (peer != nullptr) peer->handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, peer->globalToLocal (at), mods, 0.0f, 0.0f, juce::Time::currentTimeMillis()); if (mods.isAnyMouseButtonDown()) pressed = peer; else pressed = nullptr; }
    juce::ModifierKeys held; void button (bool down, int which = 1) { held = down ? (which == 3 ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier) : juce::ModifierKeys(); tell (held); }
    static constexpr int fps = 20; juce::File dir; S name; R view; int w, h; float k; FILE* pipe = nullptr; int n = 0; double base = 0, late = 0; P at; std::vector<double> rings; std::vector<unsigned char> row; std::function<void (double)> sound; std::function<void (G&, double)> over; std::function<void()> before; bool bars = false, loud = false, pictured = false; S key; double keyAt = -9;
    Film (const juce::File& d, const S& named, R part, int wide, P start) : dir (d), name (named), view (part), w (wide), h (juce::roundToInt (part.getHeight() * (float) wide / part.getWidth()) / 2 * 2), k ((float) wide / part.getWidth()), at (start)
    {
        dir.createDirectory(); row.resize ((size_t) (w * h * 3));
        const S command = "env -u LD_PRELOAD ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s " + S (w) + "x" + S (h) + " -r " + S (fps) + " -i - -filter_complex \"split[a][b];[a]palettegen=max_colors=255:stats_mode=full[p];[b][p]paletteuse=dither=" + filmDither + ":diff_mode=rectangle\" -loop 0 \"" + dir.getChildFile (name + ".gif").getFullPathName() + "\"";
        pipe = popen (command.toRawUTF8(), "w"); mockpointer::moveTo ((int) at.x, (int) at.y); pump (120); base = juce::Time::getMillisecondCounterHiRes();
    }
    ~Film() { pclose (pipe); const auto f = dir.getChildFile (name + ".gif"); std::cout << "  " << name << ": " << n << " frames, " << f.getSize() / 1024 << " KB, at most " << S (late, 0) << " ms late" << (pictured ? "" : ", NO PICTURE") << std::endl; }
    double t() const { return (double) n / fps; }
    void draw (G& g)
    {
        g.fillAll (juce::Colours::black); g.addTransform (juce::AffineTransform::translation (-view.getX(), -view.getY())); auto& desk = juce::Desktop::getInstance();
        for (int i = 0; i < desk.getNumComponents(); ++i)
        {
            auto* c = desk.getComponent (i); if (! c->isVisible() || c->getWidth() < 8) continue; const auto b = c->getBounds().toFloat(); auto* window = dynamic_cast<juce::DocumentWindow*> (c);
            if (window != nullptr || bars)
            {
                const R bar (b.getX(), b.getY() - 28, b.getWidth(), 28), whole = bar.withBottom (b.getBottom()); juce::DropShadow (juce::Colours::black.withAlpha (.9f), 34, { 0, 10 }).drawForRectangle (g, whole.toNearestInt()); juce::Path top; top.addRoundedRectangle (bar.getX(), bar.getY(), bar.getWidth(), bar.getHeight(), 9, 9, true, true, false, false); g.setColour (C (0xff2a2a2d)); g.fillPath (top); int q = 0; for (juce::uint32 l : { 0xffff5f57u, 0xfffebc2eu, 0xff28c840u }) { g.setColour (C (l)); g.fillEllipse (R (12, 12).withCentre ({ bar.getX() + 18 + 20.0f * (float) q++, bar.getCentreY() })); }
                g.setColour (W (.75f)); g.setFont (stitch::body (13.0f, true)); g.drawText (window != nullptr ? window->getName() : S ("Triad"), bar, juce::Justification::centred, false);
            }
            { G::ScopedSaveState s (g); g.reduceClipRegion (b.toNearestInt()); g.setOrigin (b.getPosition().toInt()); c->paintEntireComponent (g, false); }
            if (window != nullptr) { g.setColour (W (.14f)); g.drawRoundedRectangle (b.withTop (b.getY() - 28).expanded (.5f), 9, 1); }
        }
        if (over) over (g, t()); if (const double s = t() - keyAt; s >= 0 && s < 1.1) { const float a = (float) juce::jmin (1.0, s / .1, (1.1 - s) / .25), down = s < .25 ? 2.0f : 0.0f; const R r (view.getCentreX() - 38, view.getBottom() - 84 + down, 76, 50); g.setColour (juce::Colours::black.withAlpha (a)); g.fillRoundedRectangle (r.expanded (4), 13); g.setColour (C (0xff1d1d20).withAlpha (a)); g.fillRoundedRectangle (r, 10); g.setColour (W (s < .25 ? .95f * a : .45f * a)); g.drawRoundedRectangle (r, 10, 1.4f); g.setFont (stitch::body (18.0f, true)); g.setColour (W (.95f * a)); g.drawText (key, r, juce::Justification::centred, false); }
        hand (g, at, t(), {}); for (double r : rings) mock46::clickRing (g, at, t() - r);
    }
    void frame()
    {
        if (before) before(); const double due = base + 1000.0 * (n + 1) / fps, now = juce::Time::getMillisecondCounterHiRes(); if (sound) sound (1.0 / fps); if (now < due) pump (juce::jmax (1, (int) (due - now))); else { late = juce::jmax (late, now - due); pump (1); if (now - due > 60) base += now - due; }
        juce::Image im (juce::Image::RGB, w, h, true, juce::SoftwareImageType()); { G g (im); g.addTransform (juce::AffineTransform::scale (k)); draw (g); } const juce::Image::BitmapData d (im, juce::Image::BitmapData::readOnly); size_t z = 0; for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const auto* q = d.getPixelPointer (x, y); row[z++] = q[juce::PixelRGB::indexR]; row[z++] = q[juce::PixelRGB::indexG]; row[z++] = q[juce::PixelRGB::indexB]; }
        std::fwrite (row.data(), 1, row.size(), pipe); ++n;
    }
    void hold (double s) { for (int i = juce::roundToInt (s * fps); --i >= 0;) frame(); }
    void to (P p, double s = .55) { const P from = at; const int m = juce::jmax (1, juce::roundToInt (s * fps)); for (int i = 1; i <= m; ++i) { at = from + (p - from) * ez (i, 0, m); mockpointer::moveTo (juce::roundToInt (at.x), juce::roundToInt (at.y)); tell (held); frame(); } }
    void press (bool right = false) { rings.push_back (t()); button (true, right ? 3 : 1); if (loud) std::cout << "  press at " << S (t(), 2) << " " << at.toString() << std::endl; frame(); frame(); button (false, right ? 3 : 1); frame(); }
    void click (P p, double s = .55, bool right = false) { to (p, s); hold (.12); press (right); }
    void drag (P p, double s) { rings.push_back (t()); button (true); frame(); to (p, s); button (false); frame(); }
    void type (juce::TextEditor& box, const S& words) { for (int i = 0; i < words.length(); ++i) { box.insertTextAtCaret (words.substring (i, i + 1)); frame(); if (i % 2) frame(); } }
    void hit (const S& named) { key = named; keyAt = t(); frame(); frame(); }
    void still() { pictured = true; const float s = juce::jmax (2.0f, k); juce::Image im (juce::Image::RGB, juce::roundToInt (view.getWidth() * s), juce::roundToInt (view.getHeight() * s), true, juce::SoftwareImageType()); { G g (im); g.addTransform (juce::AffineTransform::scale (s)); draw (g); } savePng (im, dir.getChildFile (name + ".png")); base = juce::Time::getMillisecondCounterHiRes() - 1000.0 * n / fps; }
    static void savePng (const juce::Image& im, const juce::File& f) { f.deleteFile(); juce::PNGImageFormat png; juce::FileOutputStream o (f); png.writeImageToStream (im, o); }
};
struct Heard final : juce::MouseListener { Heard() { juce::Desktop::getInstance().addGlobalMouseListener (this); } ~Heard() override { juce::Desktop::getInstance().removeGlobalMouseListener (this); } static void say (const char* w, const juce::MouseEvent& e) { std::cout << "    " << w << " " << (e.mods.isRightButtonDown() ? "right " : "") << typeid (*e.eventComponent).name() << " " << e.eventComponent->getName() << " " << e.position.toString() << " after " << e.getLengthOfMousePress() << std::endl; } void mouseDown (const juce::MouseEvent& e) override { say ("down", e); } void mouseUp (const juce::MouseEvent& e) override { say ("up", e); } };
struct Beat { juce::Random r { 3 }; double tone = 0; juce::int64 sample = 0; double owed = 0; void play (juce::AudioProcessor& q, double seconds) { juce::MidiBuffer none; owed += seconds * 48000.0; while (owed > 0) { owed -= 512; juce::AudioBuffer<float> b (juce::jmax (2, q.getTotalNumInputChannels(), q.getTotalNumOutputChannels()), 512); b.clear(); for (int i = 0; i < 512; ++i, ++sample) { const double t = (double) sample / 48000.0, h = std::fmod (t, .5), env = std::exp (-h / .22), hat = std::exp (-std::fmod (t, .25) / .05); tone += 82.0 / 48000.0; const float v = (float) (env * .55 * (2 * (tone - std::floor (tone)) - 1) + hat * .16 * (r.nextFloat() - .5f)); b.setSample (0, i, v); b.setSample (1, i, v * .9f); } q.processBlock (b, none); } } };
// Triad as a DAW has it: open, on the screen, music running.
struct Host
{
    TriadProcessor p; std::unique_ptr<TriadEditor> e; Beat beat;
    Host() { p.prepareToPlay (48000.0, 512); open(); }
    ~Host() { shut(); }
    void open (int x = 0, int y = 0) { e.reset (dynamic_cast<TriadEditor*> (p.createEditorIfNeeded())); e->setTopLeftPosition (x, y); e->addToDesktop (0); e->setVisible (true); pump (300); }
    void shut() { if (e != nullptr) { p.editorBeingDeleted (e.get()); e = nullptr; } }
    void bands (int n) { while (p.getBandCount() < n) p.addBand(); pump (100); e->refreshNow(); }
    void put (int band, int slot, const S& fx) { while (p.getSlotCount (band) <= slot) p.addSlot (band); const auto wrong = p.loadEffect (band, slot, fx == "Triad Time" ? TriadTime::makeDescription() : StitchFx::makeDescription (fx), false); if (wrong.isNotEmpty()) std::cout << fx << ": " << wrong << std::endl; }
    std::function<void (double)> music() { return [this] (double s) { beat.play (p, s); }; }
    R whole() { return e->getBounds().toFloat(); }
    SlotRow* row (int band, int slot) { std::vector<SlotRow*> v; all (*e->getStrip (band), v); std::sort (v.begin(), v.end(), [] (auto* a, auto* b) { return a->getScreenY() < b->getScreenY(); }); return slot < (int) v.size() ? v[(size_t) slot] : nullptr; }
};

inline S words (int number, const char* w) { return S (number) + " " + w; }
inline void films (const juce::File& dir, const S& only)
{
    triad::stitch::enabled() = true; triad::stitch::applyPalette(); const auto want = [&] (int n) { return only.isEmpty() || only.contains (S (n)); }; const auto root = TriadSettings::presetFolder(); const auto shapes = TriadSettings::lfoShapeFolder();
    const auto clean = [&] { root.deleteRecursively(); root.createDirectory(); for (const auto& f : shapes.findChildFiles (juce::File::findFilesAndDirectories, false)) f.deleteRecursively(); shapes.createDirectory(); }; clean(); std::unique_ptr<Heard> heard; if (only.contains ("heard")) heard = std::make_unique<Heard>();
    const auto plugin = [] (Host& h) { h.bands (4); h.put (0, 0, "Saturation"); h.put (0, 1, "Compressor"); h.put (1, 0, "Triad Time"); h.put (2, 0, "Hyper / Dimension"); h.put (2, 1, "Delay"); h.put (3, 0, "EQ"); h.put (3, 1, "Reverb"); pump (300); h.e->refreshNow(); };
    struct Time { TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w; ShapePanel* panel; Time() { t.prepareToPlay (48000.0, 512); w.reset (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); pump (300); panel = one<ShapePanel> (*w); panel->setPaletteCategory (ShapePanel::timeFolder); panel->setPalettePage (0); pump (100); } ~Time() { t.editorBeingDeleted (w.get()); w = nullptr; } R whole() { return w->getBounds().toFloat(); } };
    if (want (751))
    {
        Time t; auto& panel = *t.panel; Film f (dir, words (751, "Triad Time - Undo and Redo right of Volume"), t.whole(), 1100, { 700, 420 }); f.hold (.4);
        f.click (mid (*panel.getPaletteButton (4)), .6); f.hold (.5); f.click (mid (*panel.getPaletteButton (8)), .5); f.hold (.5); f.click (mid (panel.getUndoButton()), .8); f.hold (.5); f.still(); f.press(); f.hold (.6); f.click (mid (panel.getRedoButton()), .35); f.hold (.5); f.press(); f.hold (1.0);
    }
    if (want (752))
    {
        clean(); Host h; plugin (h); auto& sheet = h.e->getNameSheet(); auto* save = one<juce::Button> (*h.e, [] (juce::Button& b) { return b.getName() == "Save preset"; }); Film f (dir, words (752, "Add folder while saving a preset"), h.whole(), 1000, { 700, 260 }); f.sound = h.music(); f.hold (.3);
        f.click (mid (*save), .7); f.hold (.5); f.type (sheet.box(), "Night Drive"); f.hold (.3); f.click (on (sheet, sheet.folderArea().getCentre()), .6); f.hold (.3); f.to (on (sheet, sheet.addArea().getCentre()), .5); f.hold (.3); f.still(); f.press(); f.hold (.4); f.type (sheet.box(), "My Beats"); f.hold (.3); f.click (on (sheet, sheet.goArea().getCentre()), .5); f.hold (.9); f.click (on (sheet, sheet.goArea().getCentre()), .3); f.hold (1.6);
        std::cout << "  saved: " << (int) root.getChildFile ("My Beats/Night Drive.triadpreset").existsAsFile() << std::endl;
    }
    if (want (753))
    {
        clean(); Host h; plugin (h); h.e->savePreset ("Night Drive"); h.e->savePreset ("Warm tape keys with a very long name and a slow delay"); pump (100); h.e->loadPreset (root.getChildFile ("Night Drive.triadpreset")); pump (300); h.e->refreshNow(); pump (300); auto& bar = h.e->getPresetBar(); juce::ignoreUnused (bar); const P next (818, 26); Film f (dir, words (753, "Long names slide"), h.whole(), 1000, { 640, 300 }); f.sound = h.music(); f.hold (.3); std::cout << "  " << h.p.getPresetName() << std::endl;
        f.click (next, .7); std::cout << "  " << h.p.getPresetName() << std::endl; f.hold (1.6); f.still(); f.hold (3.6); f.to (on (*h.row (2, 0), { 76, 16 }), .9); f.hold (3.2); f.to ({ 700, 610 }, .5); f.hold (.6);
    }
    if (want (754))
    {
        clean(); Host h; plugin (h); auto& d = h.e->getDisplay(); const auto plot = d.plotBounds().toFloat(); const auto in = [&] (float x) { return on (d, { plot.getX() + x * plot.getWidth(), plot.getY() + .4f * plot.getHeight() }); }; Film f (dir, words (754, "Bands keep their width and scroll"), h.whole(), 1000, { 560, 480 }); f.sound = h.music(); f.hold (.4);
        for (float x : { .27f, .52f }) { f.click (in (x), .6, true); f.hold (.35); f.click (item (CrossoverDisplay::bandAdd), .45); f.hold (.7); }
        auto* s = one<juce::ScrollBar> (*h.e, [] (juce::ScrollBar& b) { return b.getWidth() > 400; }); if (s == nullptr) std::cout << "no bar" << std::endl; else { const float most = (float) s->getWidth(), part = most * (float) (s->getCurrentRangeSize() / s->getRangeLimit().getLength()); const P from = on (*s, { part * .5f, (float) s->getHeight() * .5f }); f.to (from, .7); f.hold (.2); f.drag (from.translated (most - part + 40, 0), 1.3); f.hold (.4); f.still(); f.hold (.7); f.drag (from.translated (-60, 0), 1.1); f.hold (.6); }
    }
    if (want (755))
    {
        clean(); Host h; plugin (h); h.p.addLfo (0); h.e->showLfo (0, 0); pump (400); auto& panel = h.e->getLfoPage().getShapePanel(); auto& sheet = h.e->getNameSheet(); panel.setPaletteCategory (4); panel.setPalettePage (0); pump (200); Film f (dir, words (755, "Rename a shape in the LFO tab"), h.whole(), 1000, { 600, 380 }); f.sound = h.music(); f.hold (.4); auto* tile = panel.getPaletteButton (2);
        f.click (mid (*tile), .7, true); f.hold (.5); f.to (item (1), .45); f.hold (.3); f.still(); f.press(); f.hold (.5); sheet.box().selectAll(); f.hold (.3); f.type (sheet.box(), "My wobble"); f.hold (.4); f.click (on (sheet, sheet.goArea().getCentre()), .5); f.hold (.5); f.to (mid (*panel.getPaletteButton (2)).translated (44, -8), .6); f.hold (1.8);
    }
    if (want (756) || want (757))
    {
        clean(); Time t; auto& panel = *t.panel; auto sheet = [&] { return one<stitch_::NameSheet> (*t.w, [] (stitch_::NameSheet& n) { return n.isOpen(); }); };
        if (want (756)) { Film f (dir, words (756, "Rename a shape in Triad Time"), t.whole(), 1100, { 700, 380 }); f.loud = heard != nullptr; f.hold (.4); auto* tile = panel.getPaletteButton (2); f.click (mid (*tile), .7, true); f.hold (.5); f.to (item (1), .45); f.hold (.3); f.still(); f.press(); f.hold (.5); if (auto* s = sheet()) { s->box().selectAll(); f.hold (.3); f.type (s->box(), "Stutter 1"); f.hold (.4); f.click (on (*s, s->goArea().getCentre()), .5); } f.hold (.5); std::cout << "  tiles " << panel.getNumPaletteButtons() << " " << panel.getPaletteCategory() << std::endl; if (panel.getPaletteButton (2) != nullptr) f.to (mid (*panel.getPaletteButton (2)).translated (58, -8), .5); f.hold (1.2); }
        if (want (757)) { const auto old = shapes.getNumberOfChildFiles (juce::File::findFiles); Film f (dir, words (757, "Save in Triad Time asks for a name"), t.whole(), 1100, { 700, 380 }); f.loud = heard != nullptr; f.hold (.4); f.click (mid (*panel.getPaletteButton (3)), .6); f.hold (.4); f.click (mid (panel.getSaveButton()), .6); f.hold (.7); if (auto* s = sheet()) { s->box().selectAll(); f.type (s->box(), "Tape stop"); f.hold (.4); f.to (on (*s, s->goArea().getCentre()), .5); f.hold (.2); f.still(); f.press(); std::cout << "  open " << (int) s->isOpen() << " " << s->getWrong() << " goes " << s->goArea().toString() << " mouse " << s->getMouseXYRelative().toString() << " under " << (juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse() == s) << std::endl; } else std::cout << "no page" << std::endl; f.hold (2.0); std::cout << "  shapes " << old << " > " << shapes.getNumberOfChildFiles (juce::File::findFiles) << std::endl; }
    }
    if (want (758))
    {
        clean(); Host h; h.bands (4); h.put (0, 0, "Distortion"); h.put (0, 1, "Compressor"); h.put (1, 0, "Triad Time"); h.put (3, 0, "EQ"); if (auto* fx = dynamic_cast<StitchFx*> (h.p.getHostedEffect (0, 0))) fx->chooseMode (7); h.p.setSlotMix (0, 0, 42.0f); pump (300); h.e->refreshNow(); Film f (dir, words (758, "Add to band"), h.whole(), 1000, { 420, 380 }); f.sound = h.music(); f.hold (.4);
        f.click (on (*h.row (0, 0), { 60, 16 }), .7, true); f.hold (.6); f.click (item (-1), .5); f.hold (.5); f.to (item (502), .5); f.hold (.4); f.still(); f.press(); f.hold (.6); f.to (on (*h.row (2, 0), { 90, 34 }), .7); f.hold (1.6);
    }
    if (want (759))
    {
        StitchFx fx ("Distortion"); fx.setPlayConfigDetails (2, 2, 48000.0, 512); fx.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (fx.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); pump (400); auto* line = one<stitch_::TurningNames> (*w); Beat beat;
        { Film f (dir, words (759, "Distortion - the small pictures"), w->getBounds().toFloat(), 860, { 560, 330 }); f.sound = [&] (double s) { beat.play (fx, s); }; f.hold (.3); f.click (mid (*line).translated (10, 0), .6); f.hold (1.2); auto* panel = one<stitch_::TypePanel> (*w); if (panel == nullptr) std::cout << "no panel" << std::endl; else { for (int i : { 1, 6, 9 }) { f.to (on (*panel, panel->tile (i).getCentre()).translated (12, 4), .5); f.hold (.7); if (i == 6) f.still(); } f.press(); } f.hold (1.5); }
        fx.editorBeingDeleted (w.get()); w = nullptr;
    }
    if (want (760))
    {
        clean(); Host h; plugin (h); auto& menu = h.e->getPresetMenu(); auto& bar = h.e->getPresetBar(); Film f (dir, words (760, "The preset menu stays open"), h.whole(), 1000, { 560, 330 }); f.sound = h.music(); f.hold (.3); f.click (mid (bar).translated (0, -4), .7); f.hold (.9); std::cout << "  open " << (int) stitch::isPresetMenuOpen (menu) << std::endl;
        for (int i : { 1, 3, 5 }) { f.click (on (menu, stitch::presetMenuSpot (menu, -1, i)), .5); f.hold (.6); if (i == 3) f.still(); } f.click (on (menu, stitch::presetMenuClose (menu).getCentre()), .8); f.hold (1.2);
    }
    if (want (761))
    {
        clean(); Host h; h.bands (4); h.put (0, 0, "Saturation"); pump (200); h.e->refreshNow(); auto& list = h.e->getPluginSearch(); Film f (dir, words (761, "Plug-in list - the frame"), h.whole(), 1000, { 560, 330 }); f.sound = h.music(); f.hold (.3); f.click (on (*h.row (1, 0), { 70, 16 }), .7); f.hold (.9); if (! list.isShowing()) std::cout << "no list" << std::endl;
        const auto at = [&] (int i) { const auto r = list.rowArea (i).toFloat(); return on (list, { r.getX() + 60, r.getCentreY() }); }; for (int i : { 1, 3, 5, 4 }) { f.to (at (i), .4); f.hold (.4); if (i == 3) f.still(); } f.press(); f.hold (1.8);
    }
    if (want (767))   // 13:41, his drawing: the four corners in the left column too
    {
        clean(); Host h; h.bands (4); h.put (0, 0, "Saturation"); pump (200); h.e->refreshNow(); auto& list = h.e->getPluginSearch(); Film f (dir, words (767, "Plug-in list - the frame on both sides"), h.whole(), 1000, { 560, 330 }); f.sound = h.music(); f.hold (.3); f.click (on (*h.row (1, 0), { 70, 16 }), .7); f.hold (.8);
        const auto at = [&] (int i) { const auto r = list.rowArea (i).toFloat(); return on (list, { r.getX() + 60, r.getCentreY() }); }; auto& side = list.getSide(); const auto folder = [&] (const char* n) { const int i = list.getFolders().indexOf (n); const auto r = side.row (i); return on (side, { r.getX() + 50, r.getCentreY() }); };
        f.to (at (1), .5); f.hold (.6); f.still(); for (const char* n : { "Distortion", "Modulation", "Rhythm + Time", "Favorites", "Everything" }) { f.click (folder (n), .55); f.hold (.75); } f.to (at (3), .6); f.hold (1.0);
    }
    if (want (768))   // his 1598, from the Sound Stitch chat
    {
        clean(); Host h; plugin (h); auto& menu = h.e->getPresetMenu(); auto& bar = h.e->getPresetBar(); Film f (dir, words (768, "Presets only with, Presets with"), h.whole(), 1000, { 560, 330 }); f.sound = h.music(); f.hold (.2); f.click (mid (bar).translated (0, -4), .6); f.hold (.8);
        const auto sign = [&] (int i) { return on (menu, stitch::presetMenuSpot (menu, -1, i, 100)); }; const auto word = [&] (bool only) { return on (menu, stitch::presetMenuWith (menu, only).getCentre()); }; const auto effect = [&] (const char* n) { return sign (stitch::presetMenuEffects().indexOf (n)); }; f.click (effect ("Distortion"), .7); f.hold (.7); f.click (effect ("Chorus"), .5); f.hold (1.3); f.still(); f.click (word (false), .7); f.hold (1.6); f.click (word (true), .5); f.hold (1.2);
    }
    if (want (762) || want (763))
    {
        clean(); Host h; plugin (h); h.p.addLfo (0); h.e->showLfo (0, 0); pump (400); auto& page = h.e->getLfoPage(); auto& panel = page.getShapePanel(); panel.setPaletteCategory (4); panel.setPalettePage (0); pump (200);
        if (want (762)) { Film f (dir, words (762, "The LFO row follows the folder"), h.whole(), 1000, { 700, 380 }); f.sound = h.music(); f.hold (.4); auto* folder = one<juce::Button> (*h.e, [] (juce::Button& b) { return b.getButtonText().startsWith ("Angles"); }); if (folder == nullptr) { std::cout << "no folder" << std::endl; return; } f.click (mid (*folder), .7); f.hold (.6); auto* side = panel.getMenu() != nullptr ? one<stitch_::GrowList> (*panel.getMenu()) : nullptr; if (side == nullptr) { std::cout << "no menu" << std::endl; return; }
            const int at = panel.getMenuFolders().indexOf ("Hard + curve"); f.to (on (*side, { side->row (at).getX() + 40, side->row (at).getCentreY() }), .8); f.hold (.7); if (auto* b = panel.getMenuShape (6)) { f.to (mid (*b), .7); f.hold (.4); f.press(); } f.hold (.8); std::vector<juce::Button*> v; for (int i = 0; i < panel.getNumPaletteButtons(); ++i) if (panel.isPaletteCurrent (i)) v.push_back (panel.getPaletteButton (i)); if (! v.empty()) f.to (mid (*v[0]).translated (46, -6), .7); f.hold (.4); f.still(); f.hold (1.4); }
        if (want (763)) { panel.setPaletteCategory (4); Film f (dir, words (763, "A generated shape opens Generated"), h.whole(), 1000, { 640, 380 }); f.sound = h.music(); f.hold (.4); auto* open = one<juce::Button> (*h.e, [&] (juce::Button& b) { return b.getName() == "Generate"; }); if (open == nullptr) std::cout << "no dice" << std::endl; else { f.click (mid (*open), .7); f.hold (.7); auto* gen = one<GeneratorPanel> (*h.e); if (gen == nullptr) std::cout << "no generator" << std::endl; else { f.click (mid (gen->getGenerateButton()), .5); f.hold (.9); f.press(); f.hold (.9); f.click (mid (gen->getKeepButton()), .5); f.hold (.9); if (auto* drawer = one<GenerateDrawer> (*h.e)) f.click (on (*drawer, { 20, (float) drawer->getHeight() * .5f }), .6); f.hold (.7); f.to ({ 470, 560 }, .5); f.still(); f.hold (1.2); } } }
    }
    if (want (764) || want (765))
    {
        clean(); Host h; h.shut(); h.open (110, 40); plugin (h); const auto windowOf = [&] (int band, int slot) { auto* x = h.p.getHostedEffect (band, slot); auto* a = x != nullptr ? x->getActiveEditor() : nullptr; return a != nullptr ? dynamic_cast<juce::DocumentWindow*> (a->getTopLevelComponent()) : nullptr; };
        const R screen (0, 0, 1220, 760), wide (0, 0, 1500, 840);
        if (want (764)) { h.p.showEffect (2, 1); pump (200); if (auto* w = windowOf (2, 1)) w->setTopLeftPosition (330, 250); h.p.showEffect (3, 1); pump (200); if (auto* w = windowOf (3, 1)) w->setTopLeftPosition (150, 160); pump (200); Film f (dir, words (764, "Escape closes only the window in front"), screen, 1100, { 56, 560 }); f.bars = true; f.sound = h.music(); f.hold (1.0); f.still(); for (int i = 0; i < 2; ++i) { f.hit ("esc"); h.e->keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); f.hold (1.5); } f.hold (.6); }
        if (want (765)) { h.shut(); h.open (20, 40); const auto place = [&] { if (auto* w = windowOf (1, 0)) w->setTopLeftPosition (180, 140); }; h.p.showEffect (1, 0); pump (300); place(); if (auto* z = one<ShapePanel> (*windowOf (1, 0))) { z->setPaletteCategory (ShapePanel::timeFolder); z->setPalettePage (0); z->getPaletteButton (11)->onClick(); } pump (300); Film f (dir, words (765, "Triad Time after closing and opening Triad"), wide, 1200, { 760, 400 }); f.bars = true; f.before = place; f.sound = h.music(); f.hold (1.0); f.to ({ 38, 26 }, .8); f.hold (.2); f.rings.push_back (f.t()); f.frame(); f.frame(); h.shut(); f.hold (1.0); h.open (20, 40); f.hold (.6); f.click (on (*h.row (1, 0), { 70, 16 }), .8); f.hold (.6); std::cout << "  its own window: " << (int) (windowOf (1, 0) != nullptr) << std::endl; f.still(); f.hold (1.8); }
    }
    if (want (766))
    {
        clean(); Host h; plugin (h); triad::Updater::setAddressForTests ("http://127.0.0.1:9/latest.json"); triad::Updater::waitingForTests() = "0.30.0"; auto* gear = one<juce::Button> (*h.e, [] (juce::Button& b) { return b.getName() == "Settings"; }); Film f (dir, words (766, "Quit your DAW to get the new version"), h.whole(), 1000, { 640, 330 }); f.sound = h.music(); f.hold (.3); f.click (mid (*gear), .7); f.hold (.8); auto& s = h.e->getSettingsPanel(); f.click (on (s, s.spot ("page:2").getCentre()), .7); f.hold (.7); f.to ({ 742, 672 }, .8); f.hold (.6); f.still(); f.hold (2.0);
    }
    clean();
}
}
