#pragma once
// 0.30.0 (30 December 2026, 05:46: "First show Thomas the pictures of all types in Triad" and "also give a mock up gif and mp4 of everything new in it"): Sound Stitch V19's effects in Triad's own windows, filmed as they are.
// The numbers are the ones he picked in Sound Stitch. Time passes picture by picture (30 a second), whatever a picture costs.
#include "Mock74.h"
namespace mock76
{
using namespace mock74; using juce::TextButton;
struct Stop { S type; int page = 0; S number, says; double seconds = 3.0; std::function<void (StitchFx&, double)> turns; bool panel = false; };   // turns: the knobs while it is shown (0..1)
inline StitchFx* make (const S& type) { triad::live::menusKnowEffects(); return new StitchFx (type); }
inline void word (juce::Component& w, const S& text) { if (auto* b = mock57::one<TextButton> (w, [&] (TextButton& q) { return q.getButtonText() == text; })) b->onClick(); }
inline void put (StitchFx& fx, const S& knob, float plain) { for (int i = 0; i < fx.numKnobs(); ++i) if (fx.face().fixedName (i) == knob) fx.knob (i).setValue (fx.face().normalise (i, plain)); }   // (as an LFO turns it: the window follows)
struct Window
{
    std::unique_ptr<StitchFx> fx; std::unique_ptr<juce::AudioProcessorEditor> w; mock57::Beat beat;
    explicit Window (const S& type) : fx (make (type)) { fx->prepareToPlay (48000.0, 512); w.reset (fx->createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); mock57::pump (120); fx->face().stepPicture (0); }
    ~Window() { w = nullptr; }
    void choose (const S& type) { auto& f = fx->face(); if (const auto groups = f.shapes(); ! groups.empty()) { int k = 0; for (const auto& g : groups) for (const auto& n : g.second) { if (n == type) fx->chooseShape (k); ++k; } } else if (const int m = f.modes().indexOf (type); m >= 0) fx->chooseMode (m); mock57::pump (60); }
    void turnTo (int p) { const auto names = fx->face().pages(); if (juce::isPositiveAndBelow (p, names.size())) word (*w, names[p]); }
    double clock = 0; triad::stitch::TypePanel* panel() { return mock57::one<triad::stitch::TypePanel> (*w); }
    void openPanel() { if (auto* n = mock57::one<triad::stitch::TurningNames> (*w)) if (n->onAll) n->onAll(); mock57::pump (30); if (auto* p = panel()) p->filmed ([this] { return clock; }); }
    void step (double dt) { clock += dt; if (auto* p = panel()) p->step(); beat.play (*fx, dt); fx->face().stepPicture (dt); mock57::pump (4); }
};
inline constexpr float foot = 46.0f;
inline void caption (G& g, float W_, float H, const S& effect, const S& type, const S& number, const S& says)
{
    const R r (0, H, W_, foot); g.setColour (juce::Colour (0xff17171a)); g.fillRect (r); const auto lit = triad::stitch::accent();
    const auto big = triad::stitch::body (17.0f, true), small = triad::stitch::body (14.0f, true); const S name = effect == type || type.isEmpty() ? effect : effect + ", " + type; g.setColour (juce::Colours::white); g.setFont (big); g.drawText (name, r.withTrimmedLeft (26), juce::Justification::centredLeft, false); const float x = 26 + juce::GlyphArrangement::getStringWidth (big, name) + 16; g.setColour (juce::Colours::white.withAlpha (.55f)); g.setFont (small); g.drawText (says, r.withTrimmedLeft (x).withTrimmedRight (90), juce::Justification::centredLeft, false);
    g.setColour (lit); g.setFont (big); g.drawText (number, r.withTrimmedRight (26), juce::Justification::centredRight, false);
}
struct Mp4
{
    FILE* pipe; int w, h; float k; std::vector<unsigned char> row; int n = 0;
    Mp4 (const juce::File& f, int wide, int high, float scale) : w (juce::roundToInt ((float) wide * scale) / 2 * 2), h (juce::roundToInt ((float) high * scale) / 2 * 2), k (scale), row ((size_t) (w * h * 3)) { f.getParentDirectory().createDirectory(); pipe = popen (("env -u LD_PRELOAD ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s " + S (w) + "x" + S (h) + " -r 30 -i - -c:v libx264 -crf 19 -preset veryfast -pix_fmt yuv420p -movflags +faststart \"" + f.getFullPathName() + "\"").toRawUTF8(), "w"); }
    ~Mp4() { pclose (pipe); }
    void add (const std::function<void (G&)>& paint)
    {
        juce::Image im (juce::Image::RGB, w, h, true, juce::SoftwareImageType()); { G g (im); g.addTransform (juce::AffineTransform::scale (k)); paint (g); } const juce::Image::BitmapData d (im, juce::Image::BitmapData::readOnly); size_t z = 0; for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const auto* q = d.getPixelPointer (x, y); row[z++] = q[juce::PixelRGB::indexR]; row[z++] = q[juce::PixelRGB::indexG]; row[z++] = q[juce::PixelRGB::indexB]; } std::fwrite (row.data(), 1, row.size(), pipe); ++n;
    }
};
inline std::vector<std::pair<S, std::vector<Stop>>> plan()
{
    const auto up = [] (double u, double a, double b) { return (float) (a + (b - a) * (.5 - .5 * std::cos (juce::MathConstants<double>::pi * juce::jlimit (0.0, 1.0, u)))); };
    return {
        { "Compressor", { { "Clean", 0, "", "hears a hit a moment before it comes" }, { "Punchy", 0, "", "lets the hit through whole, then clamps down" }, { "Glue", 0, "", "the same hand on everything" }, { "Smooth", 0, "1786", "gives way like a cushion, lets go slowly", 3.6 }, { "Tube", 0, "1790", "the louder, the harder; warm", 3.6 }, { "Fast", 0, "1783", "catches the first wave", 3.6 } } },
        { "Delay", { { "Stereo", 0, "", "as before" }, { "Ping-pong", 0, "", "as before" }, { "Tape", 0, "1770", "three heads on one tape, each on or off", 4 }, { "Reverse", 0, "1755", "every echo backwards" }, { "Cloud", 0, "1759", "melts into a room" }, { "Analog", 0, "1771", "the warm, dark pedal" }, { "Analog", 1, "1772", "Tone turned down", 4, [up] (StitchFx& f, double u) { put (f, "Tone", up (u * 1.6, 1, .12)); } }, { "Tape", 1, "1776", "Sample rate and Bits turned down", 4, [up] (StitchFx& f, double u) { if (u < .02) put (f, "Tone", 1); put (f, "Sample rate", up (u * 1.6, 44100, 4200)); put (f, "Bits", up (u * 1.6, 16, 5)); } } } },
        { "Chorus", { { "Classic", 0, "1687" }, { "Wide", 0, "1687" }, { "Vintage Classic", 0, "1723", "with Drift, Wobble and Warmth" }, { "Vintage Wide", 0, "1740", "with Drift, Wobble and Warmth" }, { "60 I", 0, "1681" }, { "60 II", 0, "1694" }, { "60 I+II", 0, "1695" } } },
        { "Hyper / Dimension", { { "Classic", 0, "1705" }, { "Wide", 0, "1705" }, { "Vintage Classic", 0, "1679", "with Drift, Wobble and Warmth" }, { "Vintage Wide", 0, "1679", "with Drift, Wobble and Warmth" } } },
        { "Phaser", { { "4-stage", 0, "1701" }, { "8-stage", 0, "1701" } } },
        { "Waveshaper", { { "Analog Clip", 0, "1692", "its shape, with Drive", 3, [up] (StitchFx& f, double u) { put (f, "Drive", up (u, 0, 14)); } }, { "Bass Shaper", 0, "1692", "with Threshold", 2.4 }, { "Sinoid Fold", 0, "1692", "folds back over the top", 3, [up] (StitchFx& f, double u) { put (f, "Drive", up (u, 0, 16)); } }, { "Waveshaper", 0, "1692", "with five knobs of its own", 3, [up] (StitchFx& f, double u) { put (f, "Depth", up (u, .1, .8)); put (f, "Drive", 0); } }, { "", 0, "1692", "96 shapes in six groups; Drive goes up and down in each", 12, {}, true }, { "Medium Curve", 1, "1692", "Color: more or less of the curve on the lows and highs", 4, [up] (StitchFx& f, double u) { put (f, "Lows", up (u * 1.5, 0, .7)); put (f, "Highs", up (u * 1.5, 0, -.6)); } }, { "Medium Curve", 2, "1692", "Output: Clip Off, Soft or Hard", 3 } } },
        { "Multiband", { { "Clean", 0, "", "its lines stand where they stood", 2.4 }, { "OTT", 0, "", "only for OTT the lines stand lower: -26, -28, -30 and -41 dB", 4.5 } } },
    };
}
// One film of each effect, all the same size, so that they can stand one after the other in one.
inline void films (const juce::File& dir, const S& only)
{
    constexpr int wide = 820, high = 474; constexpr float k = 1.5f; for (const auto& [type, stops] : plan())
    {
        if (only.isNotEmpty() && ! type.startsWith (only)) continue; Window w (type); const int down = (high - w.w->getHeight()) / 2; Mp4 film (dir.getChildFile (type.retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz") + ".mp4"), wide, high + (int) foot, k); w.choose (stops.front().type); for (int i = 0; i < 75; ++i) w.step (1 / 30.0); const double from = juce::Time::getMillisecondCounterHiRes();
        auto all = stops; if (type != "Waveshaper" && type != "Multiband" && type != "Phaser") all.insert (all.begin(), { {}, 0, {}, "every type at a glance", 3.6, {}, true });
        for (const auto& s : all)
        {
            if (s.panel) w.openPanel(); else { if (auto* p = w.panel()) { p->leave(); for (int i = 0; i < 8; ++i) w.step (1 / 30.0); mock57::pump (40); } w.choose (s.type); w.turnTo (s.page); } const int n = juce::roundToInt (s.seconds * 30); const int groups = s.panel && type == "Waveshaper" ? 6 : 1;
            for (int i = 0; i < n; ++i)
            {
                if (groups > 1) if (auto* p = w.panel()) p->showGroup (juce::jmin (groups - 1, i * groups / n)); if (s.turns) s.turns (*w.fx, (double) i / n); if (s.page == 2 && type == "Waveshaper" && (i == n / 3 || i == 2 * n / 3)) word (*w.w, i == n / 3 ? "Soft" : "Hard"); if (s.page == 1 && s.type == "Tape" && i == n / 2) word (*w.w, "Grit"); if (s.type == "Tape" && s.page == 0 && (i == n / 2 || i == 3 * n / 4)) word (*w.w, i == n / 2 ? "2" : "3"); w.step (1 / 30.0);
                film.add ([&] (G& g) { g.fillAll (juce::Colours::black); { G::ScopedSaveState o (g); g.reduceClipRegion (0, 0, wide, high); g.setOrigin (0, down); w.w->paintEntireComponent (g, false); } caption (g, (float) wide, (float) high, type, s.type, s.number, s.says); });
            }
            if (s.type == "Tape" && s.page == 0) { word (*w.w, "2"); word (*w.w, "3"); }
        }
        std::cout << "  " << type << ": " << film.n << " pictures, " << juce::String ((juce::Time::getMillisecondCounterHiRes() - from) / film.n, 1) << " ms each" << std::endl;
    }
}
inline void stills (const juce::File& dir)
{
    for (const auto& [type, stops] : plan())
    {
        int n = 0; std::unique_ptr<Window> own; for (const auto& s : stops)
        {
            if (own == nullptr) own = std::make_unique<Window> (type); auto& w = *own; w.choose (s.type); w.turnTo (s.page); if (s.turns) for (double u : { 0.0, .5, 1.0 }) s.turns (*w.fx, u); for (int i = 0; i < 40; ++i) w.step (1 / 30.0); mock57::pump (300);
            juce::Image im (juce::Image::RGB, w.w->getWidth(), w.w->getHeight() + (int) foot, true, juce::SoftwareImageType()); { G g (im); g.fillAll (juce::Colours::black); w.w->paintEntireComponent (g, false); caption (g, (float) w.w->getWidth(), (float) w.w->getHeight(), type, s.type, s.number, s.says); } mock57::Film::savePng (im, dir.getChildFile (type.retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz") + "-" + S (n++) + ".png"));
        }
    }
}
// The preset menu with Everything and My presets, the pencil, and the question before a preset goes to the Trash.
inline void menuStills (const juce::File& dir)
{
    const auto root = TriadSettings::presetFolder(), away = root.getSiblingFile ("Presets put away"); away.deleteRecursively(); if (root.exists()) root.moveFileTo (away); root.createDirectory();
    {
        TriadProcessor p; p.prepareToPlay (48000.0, 512); std::unique_ptr<TriadEditor> e (dynamic_cast<TriadEditor*> (p.createEditorIfNeeded())); e->setTopLeftPosition (0, 0); e->addToDesktop (0); e->setVisible (true); mock57::pump (300);
        for (const char* n : { "Glass Keys", "Night Drive", "Low Tide" }) e->savePreset (n); root.getChildFile ("Drums/808s").createDirectory(); for (const char* n : { "Round 808", "Knock" }) e->savePreset (n, "Drums/808s"); e->savePreset ("Room Snare", "Drums");
        const auto shot = [&] (const char* name) { mock57::pump (700); juce::Image im (juce::Image::RGB, e->getWidth(), e->getHeight(), true, juce::SoftwareImageType()); { G g (im); e->paintEntireComponent (g, false); } mock57::Film::savePng (im, dir.getChildFile (S (name) + ".png")); };
        auto& menu = e->getPresetMenu(); P last; const auto tell = [&] (P q, juce::ModifierKeys m) { last = q; mockpointer::moveTo ((int) q.x, (int) q.y); auto* peer = e->getPeer(); peer->handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, peer->globalToLocal (q), m, 0.0f, 0.0f, juce::Time::currentTimeMillis()); }; const auto to = [&] (P at) { tell (menu.localPointToGlobal (at), {}); mock57::pump (250); }; const auto press = [&] { tell (last, juce::ModifierKeys::leftButtonModifier); mock57::pump (40); tell (last, {}); }; stitch::openPresetMenu (menu, e->presetFolders(), {}); to ({ 5, 5 }); shot ("menu-everything"); const auto click = [&] (P at) { to (at); press(); mock57::pump (500); };
        click (stitch::presetMenuSpot (menu, -1, 0, 3)); to (stitch::presetMenuSpot (menu, -1, 1)); shot ("menu-mine"); click (stitch::presetMenuPencil (menu, 1).getCentre()); shot ("menu-pencil"); if (triad::ink::open() != nullptr) { const auto q = triad::ink::open()->localPointToGlobal (triad::ink::boundsOf (4).getCentre()); if (auto* open_ = triad::ink::open()) if (auto* peer = open_->getPeer()) { for (auto mods : { juce::ModifierKeys(), juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier), juce::ModifierKeys() }) { if (triad::ink::open() == nullptr) break; peer->handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, peer->globalToLocal (q), mods, 0.0f, 0.0f, juce::Time::currentTimeMillis()); mock57::pump (60); } } } shot ("menu-delete");
        p.editorBeingDeleted (e.get());
    }
    root.deleteRecursively(); if (away.exists()) away.moveFileTo (root);
}
}
