#pragma once
#include "Waiting.h"
#include "../Source/LearnFilm.h"
#include "../Source/InkMenu.h"
#include "FxTests.h"
#include "../Source/PluginEditor.h"
#include "../Source/ViewPanel.h"

// 0.25.0's looks (Thomas's drawings, 25 Dec): the icons that move, the drawers, everything of Triad Time on one line, the
// taller pictures, and what Triad's LFOs start with.
namespace lookTests
{
using fxTests::check; using fxTests::findAll;
inline void pump (int ms) { waiting::pump (ms); }
// An animation that should be done after so many ms: a busy computer (GitHub's Macs) draws few pictures and gets up to 6 s more.
template <typename Done> inline bool soon (int ms, Done&& done) { pump (ms); for (int k = 0; k < 60 && ! done(); ++k) pump (100); return done(); }
inline double light (const juce::Image& im) { double sum = 0; for (int y = 0; y < im.getHeight(); ++y) for (int x = 0; x < im.getWidth(); ++x) { const auto c = im.getPixelAt (x, y); sum += c.getBrightness() * c.getFloatAlpha(); } return sum; }
inline double apart (const juce::Image& a, const juce::Image& b)
{
    double sum = 0;
    for (int y = 0; y < a.getHeight(); ++y) for (int x = 0; x < a.getWidth(); ++x)
    {
        const auto p = a.getPixelAt (x, y), q = b.getPixelAt (x, y); const float u = p.getFloatAlpha(), v = q.getFloatAlpha();
        sum += juce::jmax (std::abs (p.getFloatRed() * u - q.getFloatRed() * v), std::abs (p.getFloatGreen() * u - q.getFloatGreen() * v), std::abs (p.getFloatBlue() * u - q.getFloatBlue() * v));
    }
    return sum;
}
template <typename Draw> juce::Image picture (int w, int h, Draw draw) { juce::Image im (juce::Image::ARGB, w, h, true); juce::Graphics g (im); draw (g); return im; }

inline void icons()
{
    using namespace triad::moving;
    // ---- The dice ----
    DiceRoll roll (5, 7);
    std::set<int> seen; int before = roll.getNumber(); double now = 10.0;
    for (int k = 0; k < 200; ++k)
    {
        roll.roll (now); check (roll.getNumber() != before && roll.getNumber() >= 1 && roll.getNumber() <= 6, "Every roll ends on another number");
        before = roll.getNumber(); seen.insert (before);
        // It turns without a jump, from where it was (also when it is rolled again half way) to where it stays.
        auto was = roll.turn (now); const double stop = now + (k % 3 == 0 ? 0.31 : 1.2);
        for (double t = now; t < stop; t += 1.0 / 120.0)
        {
            const auto q = roll.turn (t); const float same = std::abs (q.w * was.w + q.x * was.x + q.y * was.y + q.z * was.z), size = q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z;
            check (same > 0.965f && std::abs (size - 1.0f) < 1.0e-3f && roll.hop (t) >= -1.0e-3f && roll.hop (t) <= 1.001f, "It turns without a jump (" + juce::String (same, 3) + ")"); was = q;
        }
        now = stop; if (k % 3 != 0) check (! roll.isRolling (now), "...and comes to rest within a second");
    }
    check (seen.size() == 6, "Every number comes up");
    {
        const auto a = picture (60, 60, [&] (juce::Graphics& g) { drawDice (g, { 10, 10, 40, 40 }, roll, now, 0.0f); });
        const auto lit = picture (60, 60, [&] (juce::Graphics& g) { drawDice (g, { 10, 10, 40, 40 }, roll, now, 1.0f); });
        double pinkBefore = 0, pinkLit = 0; for (int y = 0; y < 60; ++y) for (int x = 0; x < 60; ++x) { const auto p = a.getPixelAt (x, y), q = lit.getPixelAt (x, y); pinkBefore += (p.getFloatRed() - p.getFloatGreen()) * p.getFloatAlpha(); pinkLit += (q.getFloatRed() - q.getFloatGreen()) * q.getFloatAlpha(); }
        check (pinkBefore < 1.0 && pinkLit > 60.0, "Black and white at rest, pink when lit (" + juce::String (pinkBefore, 1) + ", " + juce::String (pinkLit, 1) + ")");
        check (light (a) > 40.0, "The dice is drawn");
        for (int k = 0; k < 40; ++k)   // and stays in its room while it rolls
        {
            if (k % 20 == 0) roll.roll (now + k / 40.0);
            const auto b = picture (60, 60, [&] (juce::Graphics& g) { drawDice (g, { 10, 10, 40, 40 }, roll, now + k / 40.0, 1.0f); });
            for (int i = 0; i < 60; ++i) check (b.getPixelAt (i, 0).getAlpha() == 0 && b.getPixelAt (i, 59).getAlpha() == 0 && b.getPixelAt (0, i).getAlpha() == 0 && b.getPixelAt (59, i).getAlpha() == 0, "...inside its room");
        }
        now += 3.0;
    }
    for (int n = 1; n <= 6; ++n)   // the number that shows: count the grey dots on the front (its lines are white, its faces black)
    {
        DiceRoll still (n, 3); const auto a = picture (240, 240, [&] (juce::Graphics& g) { drawDice (g, { 40, 40, 160, 160 }, still, 100.0, 0.0f); });
        std::vector<char> done (240 * 240, 0); int dots = 0;
        const auto white = [&] (int x, int y) { return x >= 0 && y >= 0 && x < 240 && y < 240 && ! done[(size_t) (y * 240 + x)] && a.getPixelAt (x, y).getFloatRed() * a.getPixelAt (x, y).getFloatAlpha() > 0.21f && a.getPixelAt (x, y).getFloatRed() < 0.62f; };
        for (int y = 84; y < 215; ++y) for (int x = 40; x < 150; ++x)
        {
            if (! white (x, y)) continue;
            std::vector<juce::Point<int>> open { { x, y } }; int size = 0; double sx = 0, sy = 0;
            while (! open.empty()) { const auto q = open.back(); open.pop_back(); if (! white (q.x, q.y)) continue; done[(size_t) (q.y * 240 + q.x)] = 1; ++size; sx += q.x; sy += q.y; for (auto d : { juce::Point<int> (1, 0), juce::Point<int> (-1, 0), juce::Point<int> (0, 1), juce::Point<int> (0, -1) }) open.push_back (q + d); }
            if (size > 100 && sx / size < 146 && sy / size > 90) ++dots;
        }
        check (dots == n, "The number it says is the one in front (" + juce::String (n) + ": " + juce::String (dots) + " dots)");
    }
    // ---- The check, the X, Time and Volume's rings: still at rest, moving, and at rest again where they may stop ----
    struct Icon { const char* name; std::function<void (juce::Graphics&, double)> draw; double stops; };
    const Icon list[] { { "The check", [] (juce::Graphics& g, double t) { drawCheck (g, { 12, 40, 40, 40 }, t, juce::Colours::limegreen, 0.0f); }, 2.2 },
                        { "The X", [] (juce::Graphics& g, double t) { drawCross (g, { 12, 40, 40, 40 }, t, juce::Colours::red, 0.0f); }, 2.2 },
                        { "Time and Volume's rings", [] (juce::Graphics& g, double t) { drawTimeAndVolume (g, { 2, 42, 60, 36 }, t, juce::Colour (0xff8b63e8), juce::Colour (0xffe9794f), 0.0f); }, ringsPeriod },
                        { "Trigger and routing", [] (juce::Graphics& g, double t) { drawRouting (g, { 8, 40, 48, 32 }, { t, -1.0, 0.0f, 0.0f }, juce::Colours::white, juce::Colours::violet); }, routingPeriod },
                        { "Trigger and routing, open", [] (juce::Graphics& g, double t) { drawRouting (g, { 8, 40, 48, 32 }, { t, -1.0, 1.0f, 0.0f }, juce::Colours::white, juce::Colours::violet); }, routingPeriod } };
    {
        // Its knobs become sliders: another picture when open, all the way there without leaving its room.
        const auto shot = [] (float open, double since) { return picture (64, 90, [&] (juce::Graphics& g) { drawRouting (g, { 8, 40, 48, 32 }, { 0.4, since, open, 1.0f }, juce::Colours::white, juce::Colours::violet); }); };
        check (apart (shot (0.0f, -1.0), shot (1.0f, -1.0)) > 0.3 * light (shot (0.0f, -1.0)), "Open, the side menu's icon looks open");
        for (float open = 0.0f; open <= 1.09f; open += 0.03f) { const auto im = shot (open, open * 0.4); for (int i = 0; i < 90; ++i) check (im.getPixelAt (2, i).getAlpha() == 0 && im.getPixelAt (61, i).getAlpha() == 0, "...and stays in its room on the way"); }
    }
    for (const auto& icon : list)
    {
        const auto shot = [&] (double t) { return picture (64, 90, [&] (juce::Graphics& g) { icon.draw (g, t); }); };
        const auto rest = shot (-1.0); double most = 0;
        for (double t = 0.0; t < 2.4; t += 0.04)
        {
            const auto now_ = shot (t); most = juce::jmax (most, apart (rest, now_));
            for (int i = 0; i < 64; ++i) check (now_.getPixelAt (i, 0).getAlpha() == 0 && now_.getPixelAt (i, 89).getAlpha() == 0, juce::String (icon.name) + " stays in its room");
        }
        check (light (rest) > 40.0 && most > 0.05 * light (rest), juce::String (icon.name) + " is there at rest and moves");
        check (apart (rest, shot (icon.stops)) < 0.02 * light (rest) && apart (rest, shot (2.0 * icon.stops)) < 0.02 * light (rest), juce::String (icon.name) + " can stop without a jump");
    }
    // ---- The on light: a warm centre, its colour round it, gone before its edge; off, faint and grey ----
    {
        const juce::Colour green (0xffa3d96c);
        const auto shot = [&] (bool on) { return picture (30, 30, [&] (juce::Graphics& g) { g.fillAll (juce::Colours::black); triad::ui::drawOnLight (g, { 15.0f, 15.0f }, green, on); }); };
        const auto lit = shot (true), out = shot (false); const auto middle = lit.getPixelAt (15, 15), beside = lit.getPixelAt (19, 15);
        check (middle.getSaturation() < 0.6f * beside.getSaturation() && middle.getBrightness() > beside.getBrightness() && beside.getHue() - green.getHue() < 0.03f, "The on light is nearly white in the middle, in its colour round it");
        check (out.getPixelAt (15, 15).getSaturation() < 0.12f && light (out) < 0.35 * light (lit) && out.getPixelAt (15, 15).getBrightness() > 0.08f, "Off, it is a faint grey one");
        for (int k = 0; k < 30; ++k) check (lit.getPixelAt (k, 1).getBrightness() < 0.01f && lit.getPixelAt (1, k).getBrightness() < 0.01f, "...with no edge");
    }
    // What a frame costs, while one rolls (only then is it drawn again).
    const auto t0 = juce::Time::getMillisecondCounterHiRes(); roll.roll (now);
    for (int k = 0; k < 60; ++k) picture (142, 142, [&] (juce::Graphics& g) { g.addTransform (juce::AffineTransform::scale (2.0f)); drawDice (g, { 8, 8, 56, 56 }, roll, now + k / 120.0, 1.0f); });
    const double each = (juce::Time::getMillisecondCounterHiRes() - t0) / 60.0; std::cout << "  the large dice, rolling, at twice the size: " << juce::String (each, 2) << " ms a picture" << std::endl;
    check (each < 40.0, "A rolling dice is quick to draw");
}

inline void feed()
{
    // The line of sound (one copy for every picture): a peak stands where its note is, taller than before, never cut off.
    using triad::ui::SoundFeed; constexpr int size = 8192;
    const bool wasShort = triad::ui::shortSound().exchange (false);   // (tall first; short, which Triad opens with, below)
    std::vector<std::complex<float>> bins ((size_t) size); double sum = 0;
    const auto take = [&] (SoundFeed& f, double hz, double gain)
    {
        sum = 0; for (int i = 0; i < size; ++i) { const double w = 0.5 - 0.5 * std::cos (6.283185307 * i / (size - 1)); sum += w; bins[(size_t) i] = { (float) (gain * w * std::sin (6.283185307 * hz * i / 48000.0)), 0.0f }; }
        triad::fft (bins); f.take (bins, (float) sum, 48000.0 / size, 20.0, 20000.0); for (int k = 0; k < 60; ++k) f.move (0.05);
    };
    for (double hz : { 41.0, 110.0, 440.0, 1000.0, 5000.0, 15000.0 })
    {
        SoundFeed f; take (f, hz, 0.25); const auto& l = f.line(); const auto top = std::max_element (l.begin(), l.end());
        const double at = f.hzAt ((double) (top - l.begin())); check (std::abs (std::log2 (at / hz)) < 0.12, "The peak stands at its note: " + juce::String (hz) + " Hz (" + juce::String (at, 1) + ")");
        check (*top > 0.45f && *top < 1.0f, "...tall, and not cut off (" + juce::String (*top, 2) + ")");
        triad::ui::shortSound() = true; SoundFeed low; take (low, hz, 0.25); const auto& m = low.line(); const auto peak = std::max_element (m.begin(), m.end()); const double there = low.hzAt ((double) (peak - m.begin())); triad::ui::shortSound() = false;
        check (std::abs (std::log2 (there / hz)) < 0.2 && *peak > 0.15f && *peak < *top, "Short: at its note too, and lower than tall: " + juce::String (hz) + " Hz (" + juce::String (there, 1) + ", " + juce::String (*peak, 2) + ")");
        // it stands alone: two octaves away there is nothing
        for (int i = 0; i < SoundFeed::points; ++i) if (std::abs (std::log2 (f.hzAt (i) / hz)) > 2.0) check (l[(size_t) i] < 0.12f, "...and nothing two octaves away");
        SoundFeed loud; take (loud, hz, 1.0); check (*std::max_element (loud.line().begin(), loud.line().end()) > *top && *std::max_element (loud.line().begin(), loud.line().end()) <= 1.0f, "Louder is taller, up to the top");
    }
    float last = -1.0f; for (float v = 0.0f; v <= 1.0f; v += 0.01f) { const float h = triad::ui::peakHeight (v); check (h >= last && h <= 1.0f && (v < 0.15f || v > 0.95f || h > v), "Every loudness is as tall as it was or taller, in order"); last = h; }
    SoundFeed quiet; take (quiet, 500.0, 0.3); quiet.silence(); for (int k = 0; k < 40; ++k) quiet.move (0.05); check (*std::max_element (quiet.line().begin(), quiet.line().end()) < 0.01f, "Silence sinks to the floor");
    triad::ui::shortSound() = wasShort;
}

inline bool inside (juce::Component& window, juce::Component& c) { return window.getLocalArea (&c, c.getLocalBounds()).getWidth() > 8 && window.getLocalBounds().contains (window.getLocalArea (&c, c.getLocalBounds())); }
inline void time()
{
    TriadTime t; t.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->addToDesktop (0); w->setVisible (true); pump (60);
    std::vector<ShapePanel*> panels; findAll (*w, panels); check (panels.size() == 1, "Triad Time's panel"); auto& panel = *panels.front();
    // ---- Everything to press on one line, nothing over anything else ----
    std::vector<juce::Component*> line; for (auto* c : panel.getChildren()) if (c->isVisible() && c != &panel.getEditor()) line.push_back (c);
    std::vector<GenerateDrawer*> drawers; findAll (*w, drawers); check (drawers.size() == 2, "Two drawers");
    for (auto* d : drawers) line.push_back (&d->getButton());
    check (line.size() >= 21, "The folder, the search, the pages and the tools are on the line (" + juce::String ((int) line.size()) + ")");
    const auto where = [&] (juce::Component* c) { return w->getLocalArea (c, c->getLocalBounds()); };
    const auto level = [&] (juce::Component* c) { const auto r = where (c); return c->getProperties().contains ("triadSign") ? r.getY() + 8 : r.getCentreY(); };   // (a sign has its word under it: its picture is level with the others)
    for (size_t i = 0; i < line.size(); ++i)
    {
        check (inside (*w, *line[i]) && std::abs (level (line[i]) - level (line[0])) <= 1, "On one line, in the window: " + line[i]->getName());
        for (size_t k = 0; k < i; ++k) check (! where (line[i]).intersects (where (line[k])), "...and beside each other: " + line[i]->getName() + " / " + line[k]->getName());
    }
    const auto tiles = panel.getBrowser().getLocalBounds(); for (int i = 0; i < panel.getNumPaletteButtons(); ++i) check (tiles.contains (panel.getPaletteButton (i)->getBounds()) && panel.getPaletteButton (i)->getHeight() >= 53, "The presets are a tenth taller and whole");
    check (panel.getNumPaletteButtons() == 14, "Two rows of seven");
    // ---- The drawers: one at a time; the five faders are the plug-in's own ----
    GenerateDrawer* mix = nullptr; GenerateDrawer* dice = nullptr; for (auto* d : drawers) (d->getIcon() == GenerateDrawer::Icon::mix ? mix : dice) = d;
    check (mix != nullptr && dice != nullptr && ! mix->isVisible() && ! dice->isVisible(), "Both are away to begin with");
    mix->getButton().onClick(); check (soon (500, [&] { return mix->isOpen() && mix->isVisible() && w->getLocalBounds().contains (w->getLocalArea (mix, mix->card())); }), "A click on the two colours slides Time and Volume in");
    std::vector<juce::Slider*> faders; findAll (*mix, faders); check (faders.size() == 5, "Time, Volume, Smooth, Attack and Release");
    for (auto* f : faders) check (f->isVisible() && inside (*w, *f), "...each in sight");
    faders[0]->setValue (40.0, juce::sendNotificationSync); faders[1]->setValue (30.0, juce::sendNotificationSync); faders[4]->setValue (250.0, juce::sendNotificationSync);
    check (std::abs (t.timeMix->get() - 40.0f) < 0.6f && std::abs (t.volumeMix->get() - 30.0f) < 0.6f && std::abs (t.release->get() - 250.0f) < 1.0f, "They set what they say");
    *t.timeMix = 80.0f; pump (50); check (std::abs (faders[0]->getValue() - 80.0) < 0.6, "...and follow the DAW");
    // no icon lies over the open drawer
    for (auto* d : drawers) if (d->getButton().isVisible()) check (w->getIndexOfChildComponent (mix) > w->getIndexOfChildComponent (&d->getButton()), "The open drawer covers the icons");
    dice->setOpen (true); check (soon (500, [&] { return dice->isOpen() && ! mix->isOpen() && ! mix->isVisible(); }), "Opening Generate puts it away");
    std::vector<GeneratorPanel*> generators; findAll (*w, generators); auto& g = *generators.front();
    for (auto* b : { &g.getLikeButton(), &g.getGenerateButton(), &g.getDislikeButton() }) check (inside (*w, *b), "The check, the dice and the X are in sight");
    check (g.getLikeButton().getRight() < g.getGenerateButton().getX() && g.getGenerateButton().getRight() < g.getDislikeButton().getX(), "...side by side");
    auto* big = dynamic_cast<triad::moving::DiceButton*> (&g.getGenerateButton()); check (big != nullptr, "New shape is the dice");
    const auto shape = panel.getEditor().getShape(); const int number = big->getNumber(); big->triggerClick(); check (soon (300, [&] { return big->getNumber() != number && panel.getEditor().getShape() != shape; }), "A press rolls it and draws a new shape");
    dice->setOpen (false); check (soon (500, [&] { return ! dice->isVisible() && dice->getButton().isVisible(); }), "...and it goes away again");
    // ---- At the screen's own rate: the grid with the sound behind it is drawn with every frame it is given ----
    juce::SharedResourcePointer<TriadSettings> settings; const auto was = settings->getTimeBackdrop(); settings->setTimeBackdrop (TriadSettings::Backdrop::waveform); pump (900);
    juce::SharedResourcePointer<triad::ui::FramePacer> pacer; auto& grid = panel.getEditor();
    int due = 0; double clock = 50000.0, last = 0; for (int k = 0; k < 240; ++k) { clock += 1.0 / 120.0; if (pacer->due (last, clock)) ++due; }
    juce::ignoreUnused (grid); std::cout << "  frames a second given to the grid on a 120 Hz screen: " << due / 2 << std::endl;
    settings->setTimeBackdrop (was);
}

inline void triadWindow()
{
    juce::SharedResourcePointer<TriadSettings> settings; const auto was = settings->getLfoStart();
    settings->setLfoStart ({ 11, 16, false });
    {
        TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.addToDesktop (0); e.setVisible (true); e.refreshNow(); pump (60);
        // ---- The bands' page: one line for the name, the range, Mute, Solo and the menu ----
        std::vector<CrossoverDisplay*> displays; findAll (e, displays); auto& d = *displays.front();
        const auto plot = d.plotBounds(); check (plot.getHeight() > 1.2f * 262.0f, "The picture of the bands is much taller (" + juce::String (plot.getHeight(), 0) + ")");
        check (d.laneHeight() < 1.0f, "...and reaches the row of words while no LFO moves a divider");
        const auto lines = [&] (int bands)
        {
            for (int b = 0; b < bands; ++b)
            {
                auto& s = *e.getStrip (b); std::vector<juce::Label*> words; for (auto* c : s.getChildren()) if (auto* l = dynamic_cast<juce::Label*> (c)) words.push_back (l);
                check (words.size() == 2 && words[0]->getRight() <= words[1]->getX(), "The range of band " + juce::String (b + 1));
                if (s.wideHeader()) check (words[1]->getRight() <= s.getMuteButton().getX() && std::abs (words[1]->getBounds().getCentreY() - s.getMuteButton().getBounds().getCentreY()) <= 2 && words[0]->getX() > 60, "...stands beside its name, before Mute");
                else check (words[0]->getY() >= s.getMuteButton().getBottom() - 2, "...stands under its name where the band is narrow");
                check (s.getMixKnob().getBottom() <= s.getHeight() + 2 && s.getVolumeSlider().getBottom() <= s.getHeight(), "...its volume and mix inside");
            }
        };
        check (e.getStrip (0)->wideHeader(), "Three bands: one line"); lines (3);
        e.setCrossoverFrequency (0, 1234.0f); e.refreshNow(); lines (3);
        while (p.getBandCount() < 5) p.addBand (-1.0f); e.refreshNow(); pump (60); e.refreshNow(); lines (5); check (! e.getStrip (0)->wideHeader(), "Five bands: two lines");
        // ---- A divider an LFO moves: it is on the line over the picture (0.28.0, 740), and nothing takes room under it ----
        check (p.linkEdgesToLfo (0, 1) >= 0, "An LFO on a band's edge"); e.refreshNow(); pump (60); e.refreshNow();
        check (d.laneHeight() < 1.0f && d.laneRanges().size() == 1 && std::abs (d.laneRanges().front().y - d.lineY()) < 4.0f, "An LFO moves a divider: its range on the line over the picture");
        // ---- The LFO page ----
        e.setTab (TriadEditor::Tab::lfo); pump (60); auto& page = e.getLfoPage(); const auto grid = page.getEditor().plot();
        check (grid.getHeight() > 1.3f * 228.0f && inside (e, page.getEditor()), "The LFO's grid is a third taller (" + juce::String (grid.getHeight(), 0) + ")");
        std::vector<GenerateDrawer*> drawers; findAll (e, drawers); check (drawers.size() == 1 && drawers[0]->getIcon() == GenerateDrawer::Icon::dice && dynamic_cast<triad::moving::DiceButton*> (&drawers[0]->getButton()) != nullptr, "The same dice in the LFO page");
        auto* dice = drawers[0]; dice->setOpen (true, false); check (dice->isOpen() && e.getLocalBounds().contains (e.getLocalArea (dice, dice->card())), "...whole in the window"); dice->setOpen (false, false);
        // What the LFO moves stands beside its name and opens the menu (572, 584); nothing on top lies on anything else.
        { auto& routes = page.getRoutesButton(); check (inside (e, routes), "The route sign"); std::vector<juce::Button*> all; findAll (page, all); for (auto* b : all) if (b != &routes && b->isShowing() && b->getParentComponent() == routes.getParentComponent()) check (! b->getBounds().intersects (routes.getBounds()), "Beside it: " + stitch::hintOf (*b)); check (! page.getEdgeNowBounds().intersects (routes.getBounds()), "...and the bands"); routes.onClick(); pump (60); check (triad::ink::open() != nullptr && page.getRoutesMenu() != nullptr, "It opens what the LFO moves"); triad::ink::close(); pump (300); }
        check (page.getEditor().gridDivision == 16 && ! page.getEditor().triplet && p.getLfoInfo (0, 0).length == 11, "As made: 1 bar and 1/16");
    }
    // ---- What a new Triad's LFOs start with; a song keeps its own ----
    TriadProcessor old; const int kept = old.addLfo (1); old.setLfoLength (1, kept, 9); juce::MemoryBlock song; old.getStateInformation (song);
    settings->setLfoStart ({ 13, 8, true });
    {
        TriadProcessor p; TriadEditor e (p); const int made = p.addLfo (0);
        check (p.getLfoInfo (0, 0).length == 13 && p.getLfoInfo (0, made).length == 13, "A new Triad's LFOs are as long as the settings say");
        check (e.getLfoPage().getEditor().gridDivision == 8 && e.getLfoPage().getEditor().triplet, "...and the grid opens as they say");
        TriadProcessor again; again.setStateInformation (song.getData(), (int) song.getSize());
        check (again.getLfoInfo (1, kept).length == 9 && again.getLfoInfo (0, 0).length == 11, "A song keeps the lengths it was saved with");
    }
    settings->setLfoStart (was);
}
// What one frame of each moving picture costs at a Retina screen's size (120 a second leave 8.3 ms for everything).
inline void costs()
{
    {   // Learn's film (696), at twice the size: the whole way through
        juce::Image im (juce::Image::ARGB, 648, 600, true, juce::SoftwareImageType()); double all = 0, worst = 0; int n = 0; for (double t = 0.05; t < triad::learnFilm::length; t += 0.14, ++n) { double ms = 1.0e9; for (int k = 0; k < 3; ++k) { const auto from = juce::Time::getMillisecondCounterHiRes(); { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); triad::learnFilm::draw (g, { 12.0f, 12.0f }, t, juce::Colour (0xffb466e0)); } ms = juce::jmin (ms, juce::Time::getMillisecondCounterHiRes() - from); } all += ms;   /* (the quickest of three: a busy computer interrupts) */ worst = juce::jmax (worst, ms); } std::cout << "  Learn's film at twice the size: " << juce::String (all / n, 2) << " ms a picture, at most " << juce::String (worst, 2) << std::endl; check (all / n < 20.0, "Learn's film is light enough");
    }
    juce::SharedResourcePointer<TriadSettings> settings; const auto was = settings->getTimeBackdrop();
    const auto in = fxTests::music (96000); juce::MidiBuffer midi; juce::AudioBuffer<float> audio (2, 512);
    const auto measure = [] (juce::Component& c, const juce::String& name)
    {
        double best = 1.0e9; for (int k = 0; k < 12; ++k) { juce::Image im (juce::Image::ARGB, c.getWidth() * 2, c.getHeight() * 2, true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); const auto t = juce::Time::getMillisecondCounterHiRes(); c.paint (g); best = juce::jmin (best, juce::Time::getMillisecondCounterHiRes() - t); }
        std::cout << "  one frame of " << name << ": " << juce::String (best, 2) << " ms" << std::endl; check (best < 60.0, name + " is quick to draw");
    };
    for (const auto b : { TriadSettings::Backdrop::waveform, TriadSettings::Backdrop::spectrum })
    {
        settings->setTimeBackdrop (b); TriadTime t; t.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->addToDesktop (0); w->setVisible (true); std::vector<ShapeEditor*> grids; findAll (*w, grids);
        timeTests::Head head; t.setPlayHead (&head);
        for (int k = 0; k < 180; ++k) { for (int i = 0; i < 512; ++i) { audio.setSample (0, i, in[(size_t) (k * 512 + i) % in.size()]); audio.setSample (1, i, in[(size_t) (k * 512 + i) % in.size()]); } t.processBlock (audio, midi); head.advance (512); if (k % 20 == 0) pump (10); }
        measure (*grids.front(), b == TriadSettings::Backdrop::waveform ? "Triad Time's grid with the waveform (whole: twice a second)" : "Triad Time's grid with the spectrum");
        if (b == TriadSettings::Backdrop::waveform)
        {
            // Playing, only the part at the playhead is drawn again; put together, the same picture.
            auto& e = *grids.front(); const auto draw = [&] (juce::Image& im, juce::Rectangle<int> part) { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.reduceClipRegion (part); e.paint (g); };
            juce::Image whole (juce::Image::ARGB, e.getWidth() * 2, e.getHeight() * 2, true), parts (juce::Image::ARGB, e.getWidth() * 2, e.getHeight() * 2, true);
            draw (whole, e.getLocalBounds()); double best = 1.0e9;
            for (int x = 0; x < e.getWidth(); x += 100) { const auto t0 = juce::Time::getMillisecondCounterHiRes(); draw (parts, { x, 0, 100, e.getHeight() }); best = juce::jmin (best, juce::Time::getMillisecondCounterHiRes() - t0); }
            const double off = apart (whole, parts) / juce::jmax (1.0, light (whole)); std::cout << "  ...the part at the playhead: " << juce::String (best, 2) << " ms (put together, " << juce::String (off * 100.0, 3) << "% different)" << std::endl;
            float worst = 0; for (int y = 0; y < whole.getHeight(); ++y) for (int px = 0; px < whole.getWidth(); ++px) worst = juce::jmax (worst, std::abs (whole.getPixelAt (px, y).getBrightness() - parts.getPixelAt (px, y).getBrightness()));
            std::cout << "  ...at most " << juce::String (worst, 3) << " in one point" << std::endl;
            check (off < 0.01 && worst < 0.12f, "Drawn in parts, the waveform is the same picture");   // (macOS rounds a little differently in each part)
        }
        t.setPlayHead (nullptr);
    }
    settings->setTimeBackdrop (was);
    TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.addToDesktop (0); e.setVisible (true); std::vector<CrossoverDisplay*> displays; findAll (e, displays);
    for (int k = 0; k < 180; ++k) { for (int i = 0; i < 512; ++i) { audio.setSample (0, i, in[(size_t) (k * 512 + i) % in.size()]); audio.setSample (1, i, in[(size_t) (k * 512 + i) % in.size()]); } p.processBlock (audio, midi); if (k % 20 == 0) { displays.front()->updateSpectrum (0.02); pump (10); } }
    displays.front()->updateSpectrum (0.02); check (displays.front()->isSpectrumVisible(), "The bands' picture shows the sound"); measure (*displays.front(), "the bands' picture");
    const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int k = 0; k < 20; ++k) { p.processBlock (audio, midi); displays.front()->updateSpectrum (0.008); } std::cout << "  working out the sound for a frame (with a block of audio): " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) / 20.0, 2) << " ms" << std::endl;
}
inline void run()
{
    icons(); feed(); time(); triadWindow(); costs();
    std::cout << "PASS: the moving icons, the drawers, one line in Triad Time, the taller pictures, what new LFOs start with" << std::endl;
}
}
