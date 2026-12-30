#pragma once
#include "StitchFace.h"
#include "StitchWidgets.h"
#include <map>
#include "WasClick.h"

namespace triad::stitch
{
// Draws an effect's small pictures on threads of its own (0.29.0): the Distortion's sixteen need 80 ms together, far too much for the window's thread, and they stood still for a fifth of a second at a time.
class BesidePainter
{
public:
    BesidePainter() : pool (juce::ThreadPoolOptions().withThreadName ("Triad small pictures").withNumberOfThreads (juce::jlimit (2, 4, juce::SystemStats::getNumCpus() / 2 - 1)).withDesiredThreadPriority (juce::Thread::Priority::low)) {}
    ~BesidePainter() { pool.removeAllJobs (true, 4000); }
    struct One { juce::Image front, back; bool busy = false; double asked = -9.0; };
    // The newest picture i there is; a new one is asked for when the last is 25 ms old.
    juce::Image picture (int i, int w, int h, juce::Rectangle<float> area, const juce::String& type, int mode, juce::Colour colour, double t)
    {
        const juce::ScopedLock sl (lock); auto& one = all[key (type, mode)]; juce::ignoreUnused (i);
        if (! one.busy && (t - one.asked > 0.024 || t < one.asked || one.front.getWidth() != w || one.front.getHeight() != h))
        {
            one.busy = true; one.asked = t;
            pool.addJob ([this, w, h, area, type, mode, colour, t]
            {
                juce::Image im; { const juce::ScopedLock in (lock); im = std::exchange (all[key (type, mode)].back, {}); }
                if (im.getWidth() != w || im.getHeight() != h || im.getReferenceCount() > 1) im = juce::Image (juce::Image::ARGB, w, h, true, juce::SoftwareImageType()); else im.clear (im.getBounds());
                { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale ((float) w / area.getWidth(), (float) h / area.getHeight())); triad::live::drawTypePicture (g, area, type, mode, colour, t, true); }
                const juce::ScopedLock in (lock); auto& mine = all[key (type, mode)]; mine.back = std::move (mine.front); mine.front = std::move (im); mine.busy = false; ++drawn;
            });
        }
        return one.front;
    }
    int getDrawn() const { const juce::ScopedLock sl (lock); return drawn; }
private:
    static juce::String key (const juce::String& type, int mode) { return type + juce::String (mode); }
    juce::CriticalSection lock; std::map<juce::String, One> all; int drawn = 0; juce::ThreadPool pool;   // (the pool last: it ends first)
};
// All types of an effect (0.28.0; Thomas, 29 December, after Sound Stitch's 1535): a click on the type's name on the top line opens this on black, one small moving picture for each, its name under it. The
// chosen one is only in colour, without a frame; the one under the mouse is a little larger and brighter. Where there are groups (the Filter's), their names stand on top.
class TypePanel final : public juce::Component, private juce::Timer
{
public:
    struct Group { juce::String name; juce::StringArray names; std::vector<int> modes; };
    TypePanel (juce::String type_, std::vector<Group> all, int chosenMode, juce::Colour c, juce::Rectangle<int> under_) : type (std::move (type_)), groups (std::move (all)), chosen (chosenMode), colour (c), under (under_.toFloat())
    {
        for (int i = 0; i < (int) groups.size(); ++i) if (std::find (groups[(size_t) i].modes.begin(), groups[(size_t) i].modes.end(), chosen) != groups[(size_t) i].modes.end()) group = i;
        setWantsKeyboardFocus (true); setTitle ("Types"); born = last = clock(); startTimerHz (60);
    }
    ~TypePanel() override { stopTimer(); }
    std::function<void (int)> onChoose; std::function<void()> onGone;   // onGone: it has faded out
    std::function<double()> clockForFilms;
    juce::Rectangle<float> box() const { return grid().box; }
    juce::Rectangle<float> tile (int i) const { return grid().cell (i); }
    juce::Rectangle<float> groupWord (int i) const { float all = -34.0f; for (const auto& s : groups) all += wide (s.name) + 34.0f; const auto b = box(); float x = b.getCentreX() - all * 0.5f; for (int k = 0; k < i; ++k) x += wide (groups[(size_t) k].name) + 34.0f; return { x - 12.0f, b.getY() + 14.0f, wide (groups[(size_t) i].name) + 24.0f, 34.0f }; }
    int shownGroup() const { return group; }
    const Group& now() const { return groups[(size_t) group]; }
    void showGroup (int i) { if (i == group || ! juce::isPositiveAndBelow (i, (int) groups.size())) return; group = i; over = -1; glow.clear(); pictures.clear(); born = clock() - 0.12; repaint(); }
    void leave() { if (leaving < 0.0) { leaving = clock(); setInterceptsMouseClicks (false, false); } }
    void paint (juce::Graphics& g) override
    {
        const double t = clock(); const float open = shown (t); if (open <= 0.0f) return; const auto k = grid(); const auto b = k.box.toNearestInt();
        { juce::DropShadow (juce::Colours::black.withAlpha (0.85f * open), 24, { 0, 5 }).drawForRectangle (g, b); g.setColour (juce::Colours::black.withAlpha (open)); g.fillRoundedRectangle (k.box, 18.0f); }
        if (groups.size() > 1) for (int i = 0; i < (int) groups.size(); ++i) { g.setFont (light (18.0f)); g.setColour ((i == group ? colour : paper().withAlpha (i == overGroup ? 0.95f : 0.52f)).withMultipliedAlpha (open)); g.drawText (groups[(size_t) i].name, groupWord (i), juce::Justification::centred, false); }
        const auto& all = now(); glow.resize ((size_t) all.names.size(), 0.0f); pictures.resize ((size_t) all.names.size()); const float px = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); renew (k, t, px);
        for (int i = 0; i < all.names.size(); ++i)
        {
            const float a = open * juce::jlimit (0.0f, 1.0f, (float) ((t - born - 0.05 - 0.012 * juce::jmin (i, 16)) / 0.20)); if (a <= 0.0f) continue; const bool on = all.modes[(size_t) i] == chosen; const float o = glow[(size_t) i]; const auto pic = k.picture (i), big = pic.withSizeKeepingCentre (pic.getWidth() * (1.0f + 0.06f * o), pic.getHeight() * (1.0f + 0.06f * o));
            if (const auto& im = pictures[(size_t) i]; im.isValid())
            {
                // At rest exactly pixel on pixel (0.29.0: it was always squeezed by 6 %, which blurred the fine lines); while it grows under the mouse, enlarged.
                auto at = big; if (o < 0.01f) { at = { std::round (pic.getX() * px) / px, std::round (pic.getY() * px) / px, (float) im.getWidth() / px, (float) im.getHeight() / px }; if (std::abs (at.getWidth() - pic.getWidth()) > 1.5f) at = pic; }
                g.setOpacity (a * (on ? 1.0f : 0.80f + 0.20f * o)); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); g.drawImage (im, at);
            }
            g.setColour ((on ? colour : paper().withAlpha (0.66f + 0.34f * o)).withMultipliedAlpha (a)); g.setFont (body (k.font, true)); g.drawText (all.names[i], juce::Rectangle<float> (k.cw + 8.0f, k.font + 8.0f).withCentre ({ pic.getCentreX(), pic.getBottom() + k.font * 0.5f + (k.cols == 6 ? 5.0f : 7.0f) + 2.0f * o }), juce::Justification::centred, false);
        }
    }
    void mouseMove (const juce::MouseEvent& e) override { hover (e.position); }
    void mouseDrag (const juce::MouseEvent& e) override { hover (e.position); }
    void mouseExit (const juce::MouseEvent&) override { over = overGroup = -1; }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (leaving >= 0.0 || ! ::triad::wasClick (e)) return; hover (e.position); if (overGroup >= 0) { showGroup (overGroup); return; } if (over >= 0) { const int m = now().modes[(size_t) over]; chosen = m; repaint(); if (onChoose) onChoose (m); leave(); return; } if (! box().contains (e.position)) leave();
    }
    bool keyPressed (const juce::KeyPress& k) override { if (k != juce::KeyPress::escapeKey) return false; leave(); return true; }
private:
    // How the pictures stand: as large as they fit, up to six beside each other.
    struct Grid
    {
        juce::Rectangle<float> box; int cols = 1; float cw = 0, ch = 0, pw = 0, ph = 0, font = 14, top = 0;
        juce::Rectangle<float> cell (int i) const { return { box.getX() + 16.0f + cw * (float) (i % cols), box.getY() + top + ch * (float) (i / cols), cw, ch }; }
        juce::Rectangle<float> picture (int i) const { const auto c = cell (i); return juce::Rectangle<float> (pw, ph).withCentre ({ c.getCentreX(), c.getY() + 4.0f + ph * 0.5f }); }
    };
    Grid grid() const
    {
        const int n = juce::jmax (1, now().names.size()); Grid k; const auto r = getLocalBounds().toFloat().reduced (8.0f);
        k.cols = n <= 5 ? n : n == 6 ? 3 : n <= 12 ? 4 : 6; k.top = groups.size() > 1 ? 56.0f : 18.0f; const float y = under.getBottom() + 2.0f, wordHigh = k.cols == 6 ? 27.0f : 34.0f; const int rows = (n + k.cols - 1) / k.cols;
        k.pw = k.cols == 3 && rows == 2 ? 226.0f : k.cols <= 3 ? 188.0f : k.cols == 4 ? 166.0f : k.cols == 5 ? 138.0f : 114.0f; const float room = (r.getBottom() - y - k.top - 10.0f) / (float) rows - wordHigh; k.pw = juce::jmin (k.pw, room * 16.0f / 9.0f, (r.getWidth() - 32.0f) / (float) k.cols - 12.0f); k.ph = k.pw * 9.0f / 16.0f; k.font = k.pw > 130.0f ? 14.5f : 12.5f; k.cw = k.pw + (k.cols >= 5 ? 14.0f : 26.0f); k.ch = k.ph + wordHigh;
        for (const auto& s : now().names) k.cw = juce::jmax (k.cw, juce::jmin (juce::GlyphArrangement::getStringWidth (body (k.font, true), s) + 14.0f, (r.getWidth() - 32.0f) / (float) k.cols));
        float w = k.cw * (float) k.cols + 32.0f; if (groups.size() > 1) { float all = 40.0f; for (const auto& s : groups) all += wide (s.name) + 34.0f; w = juce::jmax (w, all); } w = w > 0.78f * r.getWidth() ? r.getWidth() : w; k.box = juce::Rectangle<float> (w, k.top + k.ch * (float) rows + 10.0f).withCentre ({ under.getCentreX(), 0.0f }).withY (y); k.box.setX (juce::jlimit (r.getX(), juce::jmax (r.getX(), r.getRight() - w), k.box.getX())); k.cw = (w - 32.0f) / (float) k.cols; if (const float under_ = r.getBottom() - k.box.getBottom(); under_ > 0.0f && under_ < 150.0f) k.box.setBottom (r.getBottom()); return k;   // (no strip of the large picture left over below it)
    }
    static float wide (const juce::String& s) { return juce::GlyphArrangement::getStringWidth (light (18.0f), s); }
    double clock() const { return clockForFilms ? clockForFilms() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
    float shown (double t) const { const auto soft = [] (double u) { const float x = juce::jlimit (0.0f, 1.0f, (float) u); return x * x * (3.0f - 2.0f * x); }; return soft ((t - begun) / 0.16) * (leaving < 0.0 ? 1.0f : 1.0f - soft ((t - leaving) / 0.16)); }
    // The pictures are drawn in turns, as many in a frame as there is time for: sixteen of them never hold up the window.
    void renew (const Grid& k, double t, float px)
    {
        const double from = juce::Time::getMillisecondCounterHiRes(); const int n = (int) pictures.size();
        const auto sized = [&] (int i) { const float more = juce::isPositiveAndBelow (i, (int) glow.size()) && glow[(size_t) i] >= 0.01f ? 1.06f : 1.0f; return juce::Point<int> (juce::jmax (8, juce::roundToInt (k.pw * px * more)), juce::jmax (6, juce::roundToInt (k.ph * px * more))); };
        if (! clockForFilms && triad::live::drawsBeside (type))
        {
            if (beside == nullptr) beside = std::make_unique<BesidePainter>();
            for (int i = 0; i < n; ++i) { const auto z = sized (i); if (auto im = beside->picture (i, z.x, z.y, { 0.0f, 0.0f, k.pw, k.ph }, type, now().modes[(size_t) i], colour, t); im.isValid()) pictures[(size_t) i] = im; }
            return;
        }
        for (int done = 0; done < n; ++done)
        {
            auto& im = pictures[(size_t) next % (size_t) n]; const int i = next % n; next = (next + 1) % juce::jmax (1, n); const int w = sized (i).x, h = sized (i).y; if (im.getWidth() != w || im.getHeight() != h) im = juce::Image (juce::Image::ARGB, w, h, true); else im.clear (im.getBounds());
            { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale ((float) w / k.pw, (float) h / k.ph)); triad::live::drawTypePicture (g, { 0.0f, 0.0f, k.pw, k.ph }, type, now().modes[(size_t) i], colour, t); }
            if (! clockForFilms && juce::Time::getMillisecondCounterHiRes() - from > 9.0) break;
        }
    }
    void hover (juce::Point<float> p)
    {
        const auto k = grid(); int o = -1, w = -1; for (int i = 0; i < now().names.size(); ++i) if (k.cell (i).contains (p)) o = i; if (groups.size() > 1) for (int i = 0; i < (int) groups.size(); ++i) if (groupWord (i).contains (p)) w = i; over = w >= 0 ? -1 : o; overGroup = w; setMouseCursor (over >= 0 || overGroup >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }
    void timerCallback() override
    {
        const double t = clock(), dt = juce::jlimit (0.0, 0.1, t - last); last = t; for (size_t i = 0; i < glow.size(); ++i) glow[i] += (((int) i == over ? 1.0f : 0.0f) - glow[i]) * (float) (1.0 - std::exp (-dt * 18.0)); if (leaving >= 0.0 && t - leaving > 0.17) { stopTimer(); if (onGone) juce::MessageManager::callAsync ([f = onGone] { f(); }); return; } repaint (box().expanded (34.0f).toNearestInt());
    }
public:
    int getDrawnBeside() const { return beside != nullptr ? beside->getDrawn() : 0; }   // (tests: how many pictures came from the other threads)
    void step() { timerCallback(); }
    void filmed (std::function<double()> c) { clockForFilms = std::move (c); begun = born = last = clock(); }   // (films)
private:
    juce::String type; std::vector<Group> groups; int chosen = 0, group = 0, over = -1, overGroup = -1, next = 0; juce::Colour colour; juce::Rectangle<float> under; std::vector<float> glow; std::vector<juce::Image> pictures; std::unique_ptr<BesidePainter> beside; double born = 0.0, last = 0.0, leaving = -1.0; double begun = juce::Time::getMillisecondCounterHiRes() * 0.001;
};
}
