#pragma once
// 741 to 746 (29 December 2026, what he sent from the Sound Stitch chat): all types of an effect as small moving pictures (Source/Stitch/TypePanel.h, the real one), and the frame round what is chosen in the settings.
#include "Mock55.h"
#include "../Source/Stitch/TurningNames.h"
#include "../Source/Stitch/TypePanel.h"
namespace mock56
{
using namespace mock55; using Panel = triad::stitch::TypePanel;
template <class T> void every (juce::Component& c, std::vector<T*>& to) { for (auto* k : c.getChildren()) { if (auto* t = dynamic_cast<T*> (k)) to.push_back (t); every (*k, to); } }
struct Window
{
    StitchFx fx; std::unique_ptr<juce::AudioProcessorEditor> w; std::vector<Panel::Group> groups; juce::Rectangle<int> line;
    explicit Window (const S& type) : fx (type) { fx.setPlayConfigDetails (2, 2, 48000.0, 512); fx.prepareToPlay (48000.0, 512); w.reset (fx.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); wait (250); std::vector<triad::stitch::TurningNames*> lines; every (*w, lines); for (auto* l : lines) if (l->isShowing() && (line.isEmpty() || l->getY() < line.getY())) line = l->getBounds(); const auto modes = fx.face().modes(); for (const auto& [name, list] : fx.face().modeGroups()) { Panel::Group g; g.name = name; for (int i : list) { g.names.add (modes[i]); g.modes.push_back (i); } groups.push_back (std::move (g)); } if (type == "Convolve") { line = line.withHeight (50); groups.clear(); Panel::Group g; g.names = modes; for (int i = 0; i < modes.size(); ++i) g.modes.push_back (i); groups.push_back (g); } }
    ~Window() { fx.editorBeingDeleted (w.get()); }
    juce::Image shot (int mode) { fx.chooseMode (mode); wait (60); Song song; song.play (fx, 1.4); wait (350); return picture (*w); }
};
inline void move (Panel& q, P at) { const auto now = juce::Time::getCurrentTime(); q.mouseMove (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, {}, 0, 0, 0, 0, 0, &q, &q, now, at, now, 1, false)); }
inline void gifs (const juce::File& dir, const S& only)
{
    triad::stitch::enabled() = true; triad::stitch::applyPalette(); dir.createDirectory(); const auto on = [&] (int n) { return only.isEmpty() || only.contains (S (n)); }; constexpr int wide_ = 900, fps = 20;
    const auto film = [&] (int number, const S& name, float w, float h, double secs, std::function<void (G&, double)> draw) { const float k = (float) wide_ / w; mock27::gif (dir, S (number) + " " + name, wide_, juce::roundToInt (h * k), [&] (G& g, double u) { g.setImageResamplingQuality (G::highResamplingQuality); g.addTransform (juce::AffineTransform::scale (k)); draw (g, u * secs); }, 1.0f, fps, secs); };
    // The page, a click on the type's name, the panel, a click on one of them: `stops`: which are looked at on the way (the last one is taken); group: another group is clicked first.
    struct Part { std::shared_ptr<Panel> q; juce::Image before, after; R size; };
    const auto one = [&] (Window& w, std::vector<int> stops, int start, int goal, int group, double secs, const juce::Image* own = nullptr)
    {
        auto part = std::make_shared<Part>(); part->size = w.w->getLocalBounds().toFloat(); part->before = own != nullptr ? own[0] : w.shot (start); part->after = own != nullptr ? own[1] : w.shot (goal); const auto line = w.line; const auto type = w.fx.type(); const auto groups = w.groups; const C lit = stitch::accent().brighter (.12f);
        return [part, stops, start, group, secs, line, type, groups, lit] (G& g, double t)
        {
            static double now; now = t; const double opens = .75, each = .55, first = group >= 0 ? 2.5 : 1.5, taken = first + each * (double) stops.size(), end = juce::jmin (secs - .1, taken + 1.5); juce::ignoreUnused (end); auto& q = part->q; if (t < opens) q = nullptr; const P name = line.toFloat().getCentre().translated (18, line.getHeight() == 50 && line.getY() < 10 ? -6.0f : 6.0f);
            if (t >= opens && q == nullptr) { q = std::make_shared<Panel> (type, groups, start, lit, line); q->setBounds (part->size.toNearestInt()); q->filmed ([] { return now; }); }
            std::vector<Way> way { { 0, name.translated (120, 190) }, { .6, name }, { 1.0, name } }; if (q != nullptr) { if (group >= 0) { const auto z = q->groupWord (group).getCentre().translated (6, 6); way.push_back ({ 1.7, z }); way.push_back ({ 2.1, z }); if (t > 1.95) q->showGroup (group); } double at = first; for (int i : stops) { const auto c = q->tile (i); const P z (c.getCentreX() + 16, c.getY() + c.getHeight() * .42f); way.push_back ({ at + .28, z }); way.push_back ({ at + each, z }); at += each; } way.push_back ({ taken + .9, way.back().p.translated (60, 40) }); }
            const P m = along (t, way); g.drawImage (t > taken ? part->after : part->before, part->size); if (q != nullptr) { if (t > opens + .15) move (*q, m); q->step(); if (t > taken) q->leave(); q->paint (g); } hand (g, m, t, { opens - .05, group >= 0 ? 1.9 : -9.0, taken - .05 });
        };
    };
    if (on (741)) { Window w ("Distortion"); film (741, "Distortion, all types with pictures", (float) w.w->getWidth(), (float) w.w->getHeight(), 6.0, one (w, { 1, 8, 15, 10 }, 0, w.groups[0].modes[10], -1, 6.0)); }
    if (on (742)) { Window w ("Filter"); std::cout << w.groups.size() << " groups"; for (const auto& g : w.groups) std::cout << ", " << g.name << " " << g.names.size(); std::cout << std::endl; const int g = juce::jmin (2, (int) w.groups.size() - 1), last = juce::jmin (3, w.groups[(size_t) g].names.size() - 1); film (742, "Filter, the groups on top", (float) w.w->getWidth(), (float) w.w->getHeight(), 6.5, one (w, { 0, 1, last }, w.groups[0].modes[0], w.groups[(size_t) g].modes[(size_t) last], g, 6.5)); }
    if (on (743))
    {
        const auto page = [&] (int mode, double t) { juce::Image im (juce::Image::RGB, 1640, 940, true); G g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); multibandAt (g, { (double) mode, (double) mode, (double) mode }, mode, 0, t); return im; };
        std::vector<Panel::Group> all { { {}, { "Clean", "Punchy", "Glue", "Gentle", "OTT" }, { 0, 1, 2, 3, 4 } } }; const juce::Rectangle<int> line (245, 14, 470, 38); std::shared_ptr<Panel> q; static double now; const R size (0, 0, 820, 470); const C lit = stitch::accent().brighter (.12f);
        film (743, "Multiband, its five types with pictures", 820, 470, 7.0, [&] (G& g, double t)
        {
            now = t; if (t < .75) q = nullptr; else if (q == nullptr) { q = std::make_shared<Panel> ("Multiband", all, 0, lit, line); q->setBounds (0, 0, 820, 470); q->filmed ([] { return now; }); } const P name (498, 40); std::vector<Way> way { { 0, { 620, 260 } }, { .6, name }, { 1.0, name } }; double at = 1.4; if (q != nullptr) for (int i : { 1, 2, 3, 4 }) { const auto c = q->tile (i); const P z (c.getCentreX() + 20, c.getY() + c.getHeight() * .42f); way.push_back ({ at + .3, z }); way.push_back ({ at + .75, z }); at += .75; } const double taken = 4.45; way.push_back ({ taken + 1.0, { 640, 330 } });
            const P m = along (t, way); g.drawImage (page (t > taken ? 4 : 0, 6.0 + t), size); if (q != nullptr) { if (t > .9) move (*q, m); q->step(); if (t > taken) q->leave(); q->paint (g); } hand (g, m, t, { .7, taken - .05 });
        });
    }
    if (on (744)) { Window w ("EQ"); film (744, "EQ, Stereo Mid and Side as slices", (float) w.w->getWidth(), (float) w.w->getHeight(), 5.5, one (w, { 1, 2 }, w.groups[0].modes[0], w.groups[0].modes[2], -1, 5.5)); }
    if (on (745))
    {
        std::vector<std::function<void (G&, double)>> parts; std::vector<R> sizes; const double each = 3.2; for (const char* n : { "Saturation", "Clipper", "Compressor", "Hyper / Dimension", "Chorus", "Flanger", "Phaser", "Bode", "Delay", "Reverb", "Convolve" }) { Window w (n); const int count = w.groups[0].names.size(); std::vector<int> stops; for (int i = 1; i < juce::jmin (3, count); ++i) stops.push_back (i); if (stops.empty()) continue; parts.push_back (one (w, stops, w.groups[0].modes[0], w.groups[0].modes[(size_t) stops.back()], -1, each)); sizes.push_back (w.w->getLocalBounds().toFloat()); std::cout << n << " " << count << ", " << sizes.back().toString() << std::endl; }
        float high = 0; for (const auto& r : sizes) high = juce::jmax (high, r.getHeight()); film (745, "Every other effect, one after the other", 820, high, each * (double) parts.size(), [&] (G& g, double t) { const size_t i = (size_t) juce::jmin ((int) parts.size() - 1, (int) (t / each)); g.addTransform (juce::AffineTransform::translation ((820 - sizes[i].getWidth()) * .5f, 0)); parts[i] (g, t - each * (double) i); });
    }
    if (on (746))
    {
        TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); wait (300); e.openSettings ((SettingsPanel::Page) 0); wait (400); auto& s = e.getSettingsPanel(); static double now = 0; s.clockForFilms = [] { return now; }; const auto at = [&] (const S& id) { return s.spot (id).getCentre().translated (6, 6); }; std::vector<std::pair<double, S>> clicks { { 1.0, "behind:2" }, { 1.9, "ghost:1" }, { 2.8, "sort:1" }, { 4.0, "page:2" }, { 5.2, "hints:1" }, { 6.1, "pictures:0" }, { 7.0, "check:1" } }; std::vector<bool> did (clicks.size(), false); std::vector<Way> way { { 0, { 600, 330 } } }; { s.setPage ((SettingsPanel::Page) 0); for (int i = 0; i < 4; ++i) { const P z = at (clicks[(size_t) i].second); way.push_back ({ clicks[(size_t) i].first - .15, z }); way.push_back ({ clicks[(size_t) i].first + .2, z }); } s.setPage ((SettingsPanel::Page) 2); for (size_t i = 4; i < clicks.size(); ++i) { const P z = at (clicks[i].second); way.push_back ({ clicks[i].first - .15, z }); way.push_back ({ clicks[i].first + .2, z }); } s.setPage ((SettingsPanel::Page) 0); way.push_back ({ 8.2, { 620, 420 } }); }
        for (const auto& id : { "behind:1", "ghost:0", "sort:0" }) s.press (id); s.setPage ((SettingsPanel::Page) 2); for (const auto& id : { "hints:0", "pictures:1", "check:0" }) s.press (id); s.setPage ((SettingsPanel::Page) 0);
        const auto f = R (940, 640).withCentre (s.getLocalBounds().toFloat().getCentre()).withY (juce::jmax (0.0f, s.spot ("done").getY() - 34.0f)); film (746, "Settings, a frame round every chosen word", f.getWidth(), f.getHeight(), 8.4, [&] (G& g, double t) { now = t; for (size_t i = 0; i < clicks.size(); ++i) if (t >= clicks[i].first && ! did[i]) { did[i] = true; s.press (clicks[i].second); } g.addTransform (juce::AffineTransform::translation (-f.getX(), -f.getY())); g.fillAll (juce::Colours::black); s.paint (g); std::initializer_list<double> rings { 1.0, 1.9, 2.8, 4.0, 5.2, 6.1, 7.0 }; hand (g, along (t, way), t, rings); });
    }
}
}
