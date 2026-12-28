// V17, mock-ups from 1510 on (his notes of 28 Dec 2026, 17:26): the real pages, and on them only what would be new. Films: <exe> <folder> <which> [still]
#include "../../Source/PluginEditor.h"
#include "../../Source/Panels.h"
#include "../../Source/Presets.h"
#include "../../Source/FxLive.h"
#include "../../Source/FxArt.h"
#include "../../Source/Filters.h"
#include "../../Source/Tones.h"
#include <map>
#include <cstdio>
#include <iostream>
#include <functional>
using namespace ss::ui;
namespace
{
using R = juce::Rectangle<float>; using P = juce::Point<float>; using G = juce::Graphics; using C = juce::Colour; using S = juce::String; using St = juce::PathStrokeType; using J = juce::Justification;
void pump (int ms = 30) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
template <class T> T* find (juce::Component& c) { if (auto* t = dynamic_cast<T*> (&c)) return t; for (auto* k : c.getChildren()) if (auto* t = find<T> (*k)) return t; return nullptr; }
template <class T> void every (juce::Component& c, std::vector<T*>& v) { if (auto* t = dynamic_cast<T*> (&c)) v.push_back (t); for (auto* k : c.getChildren()) every<T> (*k, v); }
ss::Sound made (int which) { ss::Sound s; const double sr = 44100; const int n = (int) (sr * (which ? 1.7 : 0.35)); s.audio.setSize (2, n); juce::Random r (9); double ph = 0; for (int i = 0; i < n; ++i) { const double t = i / sr, f = which ? 55 : 48 + 160 * std::exp (-t * 40); ph += f / sr; const float v = (float) ((which ? 0.8 * std::exp (-t * 1.6) : 0.9 * std::exp (-t * 7)) * (std::sin (6.2831853 * ph) + .18 * std::sin (18.8495559 * ph)) + (t < 0.004 ? 0.4 * (r.nextDouble() - 0.5) : 0)); s.audio.setSample (0, i, v * .9f); s.audio.setSample (1, i, v * .9f); } s.name = which ? "808" : "Kick"; s.sampleRate = sr; s.analysis = ss::analyse (s.audio, sr); return s; }
struct Win
{
    SoundStitchProcessor p; std::unique_ptr<juce::AudioProcessorEditor> ed; SoundStitchEditor* e = nullptr;
    Win() { p.setSoundForTests (0, made (0)); p.setSoundForTests (1, made (1)); p.prepareToPlay (44100.0, 512); p.renderNow(); ed.reset (p.createEditor()); e = dynamic_cast<SoundStitchEditor*> (ed.get()); ed->setVisible (true); ed->addToDesktop (0); e->setUiScale (1.0f); setLook (4); soundColours().a = C (0xffe4574e); soundColours().b = C (0xff5fb3d9); soundColours().c = C (0xffb466e0); e->lookChangedForTests(); pump(); e->syncForTests(); pump(); e->setSimpleForTests (true); }
    ss::Chain& chain (int c) { auto& s = p.editSettings(); return c == 0 ? s.chainA : c == 1 ? s.chainB : s.chainC; }
    ss::Effect& add (int c, const S& n) { chain (c).effects.push_back (ss::createEffect (n)); return *chain (c).effects.back(); }
    void sync() { p.settingsChanged(); e->syncForTests(); pump(); }
    void mode (int m) { p.editSettings().mode = m; p.renderNow(); sync(); }
    EffectsPage& page() { return *find<EffectsPage> (*e); }
    juce::Image shot (R r) { return ed->createComponentSnapshot (r.toNearestInt(), true, 1.0f); }
    R at (juce::Component& c) { return ed->getLocalArea (&c, c.getLocalBounds()).toFloat(); }
};
C lit() { return menuLit (soundColours().c); }
C W (float a) { return juce::Colours::white.withAlpha (juce::jlimit (0.0f, 1.0f, a)); }
float ease (double t, double a, double b) { const double q = juce::jlimit (0.0, 1.0, (t - a) / (b - a)); return (float) (q * q * (3 - 2 * q)); }
float out (double t, double a, double b) { const double q = juce::jlimit (0.0, 1.0, (t - a) / (b - a)); return (float) (1 - std::pow (1 - q, 3)); }
float wide (const juce::Font& f, const S& s) { return juce::GlyphArrangement::getStringWidth (f, s); }
void put (G& g, const S& s, float x, float y, const juce::Font& f, C c, J j = J::centredLeft) { if (c.getAlpha() < 2) return; const float w = wide (f, s) + 8; g.setFont (f); g.setColour (c); g.drawText (s, R (j == J::centred ? x - w * .5f : j == J::centredRight ? x - w : x, y - 24, w, 48), j, false); }
void corners (G& g, R r, C c, float len, float w) { const float k = w * 1.2f; juce::Path p; for (const int x : { 0, 1 }) for (const int y : { 0, 1 }) { const float X = x ? r.getRight() : r.getX(), Y = y ? r.getBottom() : r.getY(), dx = x ? -1.0f : 1.0f, dy = y ? -1.0f : 1.0f; p.startNewSubPath (X + len * dx, Y); p.lineTo (X + k * dx, Y); p.quadraticTo (X, Y, X, Y + k * dy); p.lineTo (X, Y + len * dy); } g.setColour (c); g.strokePath (p, St (w, St::curved, St::rounded)); }
R mix (R a, R b, float k) { return { a.getX() + (b.getX() - a.getX()) * k, a.getY() + (b.getY() - a.getY()) * k, a.getWidth() + (b.getWidth() - a.getWidth()) * k, a.getHeight() + (b.getHeight() - a.getHeight()) * k }; }
void mouse (G& g, P p, float a = 1.0f) { juce::Path q; const float k = 1.25f; const P v[] { { 0, 0 }, { 0, 16 }, { 3.8f, 12.4f }, { 6.4f, 18.4f }, { 9.0f, 17.3f }, { 6.5f, 11.5f }, { 11.6f, 11.2f } }; for (int i = 0; i < 7; ++i) { const P z = p + v[i] * k; i ? q.lineTo (z) : q.startNewSubPath (z); } q.closeSubPath(); g.setColour (juce::Colours::black.withAlpha (.9f * a)); g.strokePath (q, St (2.6f)); g.setColour (W (a)); g.fillPath (q); }
struct Way { double t; P p; }; P along (const std::vector<Way>& w, double t) { for (size_t i = 1; i < w.size(); ++i) if (t < w[i].t) { const float k = ease (t, w[i - 1].t, w[i].t); return w[i - 1].p + (w[i].p - w[i - 1].p) * k; } return w.back().p; }
void label (G& g, float x, float y, int no, const S& s) { if (no == 0) { put (g, s, x, y, body (20.0f), W (.40f)); return; } const auto f = body (20.0f, true); put (g, S (no), x, y, f, W (.95f)); put (g, s, x + wide (f, S (no)) + 16, y, body (20.0f), W (.55f)); }

// ---- films ----
juce::File dir; bool stillsOnly = false; FILE* joint = nullptr; double jointSecs = 0;   // joint: one film out of several
void film (const S& name, int w, int h, float scale, double secs, const std::vector<double>& stills, const std::function<void (G&, double)>& draw, int colours = 64)
{
    if (joint != nullptr) scale = .62f; const int Wd = (int) (w * scale) / 2 * 2, Hd = (int) (h * scale) / 2 * 2; const double fps = 50.0 / 3.0; auto frame = [&] (double t) { juce::Image im (juce::Image::RGB, Wd, Hd, true); G g (im); g.fillAll (juce::Colours::black); g.addTransform (juce::AffineTransform::scale (scale)); g.setImageResamplingQuality (G::highResamplingQuality); draw (g, t); return im; };
    if (joint != nullptr) { std::vector<unsigned char> raw ((size_t) (Wd * Hd * 3)); for (int n = 0; n < (int) std::round (secs * fps); ++n) { const auto im = frame (n / fps); const juce::Image::BitmapData b (im, juce::Image::BitmapData::readOnly); size_t o = 0; for (int y = 0; y < Hd; ++y) for (int x = 0; x < Wd; ++x) { const auto c = b.getPixelColour (x, y); raw[o++] = c.getRed(); raw[o++] = c.getGreen(); raw[o++] = c.getBlue(); } fwrite (raw.data(), 1, raw.size(), joint); } jointSecs += secs; std::cout << "  + " << name << std::endl; return; }
    if (stillsOnly) { int n = 0; for (double t : stills) { const auto f = dir.getChildFile (name + "_" + S (n++) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (frame (t), o); } std::cout << name << std::endl; return; }
    const auto f = dir.getChildFile (name + ".gif"); f.deleteFile(); auto* ff = popen (("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s " + std::to_string (Wd) + "x" + std::to_string (Hd) + " -r 50/3 -i - -filter_complex \"[0:v]split[a][b];[a]palettegen=max_colors=" + std::to_string (colours) + ":stats_mode=full[p];[b][p]paletteuse=dither=none:diff_mode=rectangle\" -loop 0 \"" + f.getFullPathName().toStdString() + "\"").c_str(), "w"); std::vector<unsigned char> raw ((size_t) (Wd * Hd * 3));
    for (int n = 0; n < (int) std::round (secs * fps); ++n) { const auto im = frame (n / fps); const juce::Image::BitmapData b (im, juce::Image::BitmapData::readOnly); size_t o = 0; for (int y = 0; y < Hd; ++y) for (int x = 0; x < Wd; ++x) { const auto c = b.getPixelColour (x, y); raw[o++] = c.getRed(); raw[o++] = c.getGreen(); raw[o++] = c.getBlue(); } fwrite (raw.data(), 1, raw.size(), ff); }
    pclose (ff); std::cout << name << "  " << f.getSize() / 1000 << " kB" << std::endl;
}
double loudAt (double t) { if (t < 0) return 0; const double q = std::fmod (t, 0.6); return juce::jlimit (0.0, 1.0, (0.80 * std::exp (-q / 0.11) + 0.2 * std::exp (-q / 0.45)) * (1 - std::exp (-q / .004))); }
void picture (G& g, R b, const S& type, int mode, double t, float a = 1.0f, bool round = true, C colour = {})
{
    auto e = ss::createEffect (type); e->mode = mode; fxart::Live l; l.v = fxart::liveValues (*e); l.mode = mode; l.T = 5.0 + t; const double q = std::fmod (t, 0.6); for (int i = 0; i < 4; ++i) l.age[i] = q + i * 0.6; l.hits = 6 + (int) (t / 0.6); l.level = loudAt (t + 6); l.way = fxart::distortionWay (mode); l.alpha = a; for (int i = 129; i >= 0; --i) l.past.push_back ((float) loudAt (t + 6 - i / 60.0)); if (type == "Filter") { static std::map<int, std::vector<float>> kept; auto& k = kept[mode]; if (k.empty()) { using F = ss::FilterEffect; k = ss::filters::isDiffuser (mode) ? ss::filters::diffuserHill (e->p (0), e->p (1), e->p (F::shape), e->p (F::wet), 301) : ss::filters::response (mode, e->p (0), e->p (1), e->p (F::shape), e->p (F::wet), 301); } if (! ss::filters::isDiffuser (mode)) l.resp = k; for (int i = 0; i < ss::Tones::count; ++i) { const double u = std::log10 (ss::Tones::hertz (i) / 20.0) / 3.0, w = i / 7.0; l.tones.push_back (.62 * (1 - .35 * w) * juce::jlimit (0.0, 1.0, (double) k[(size_t) (u * (double) (k.size() - 1))]) * std::exp (-q / (.52 - .36 * w))); } l.rush = t * 1.4; }
    G::ScopedSaveState s (g); juce::Path c; c.addRoundedRectangle (b, round ? 14.0f : 7.0f); g.reduceClipRegion (c); g.setColour (C (0xff050507)); g.fillRect (b); fxart::drawLive (g, b, type, colour.isTransparent() ? soundColours().c : colour, l);
}

// ---- 1510 to 1512: the modes on the top line ----
void turning (G& g, R r, const juce::StringArray& names, double at, C colour, bool boxed, int beside, float bigSize = 25.0f)
{
    const int n = names.size(); const float half = r.getWidth() * .5f, cx = r.getCentreX(), y = r.getCentreY(), edge = half - 26; const int chosen = ((juce::roundToInt (at) % n) + n) % n; auto nearest = [&] (double d) { return n == 2 ? d : d - n * std::round (d / n); }; const float step = beside == 2 ? r.getWidth() * .19f : r.getWidth() * .31f;
    for (int i = 0; i < n; ++i)
    {
        const double d = nearest (i - at); if (std::abs (d) > beside + .95) continue; const float near = std::exp (-(float) (d * d) * 2.4f), size = 15 + (bigSize - 15) * near; const auto f = light (size); const float w = wide (f, names[i]), x = cx + (float) d * step, in = juce::jlimit (0.0f, 1.0f, (edge - std::abs (x - cx) + w * .5f) / juce::jmax (1.0f, w)), far = std::abs (d) > 1.2 ? .62f : 1.0f;
        put (g, names[i], x, y, f, W (.5f * far).interpolatedWith (colour, juce::jlimit (0.0f, 1.0f, near * 1.25f - .2f)).withMultipliedAlpha (in * in * in), J::centred);
    }
    if (boxed) { const float a = std::floor ((float) at), k = (float) at - a; auto w = [&] (int i) { return wide (light (bigSize), names[((i % n) + n) % n]); }; const float ww = k < .5f ? w ((int) a) : w ((int) a + 1), near = std::pow (std::abs (2 * k - 1), 1.6f), wider = 14 * (1 - near); corners (g, R (ww + 26 + wider * 2, 34 + wider * .5f).withCentre ({ cx, y }), colour.withMultipliedAlpha (near), 8.5f, 2.0f); }
    for (int d : { -1, 1 }) { const bool end = n == 2 && ! juce::isPositiveAndBelow (chosen + d, 2); const float f = (float) d, x = cx + (half - 8) * f; juce::Path p; p.startNewSubPath (x - 3.4f * f, y - 7); p.lineTo (x + 3.4f * f, y); p.lineTo (x - 3.4f * f, y + 7); g.setColour (W (end ? .18f : .75f)); g.strokePath (p, St (2.0f, St::curved, St::rounded)); }
}
void modesFilm()
{
    struct Step { const char* type; int mode; }; const std::vector<Step> steps { { "Clipper", 0 }, { "Clipper", 1 }, { "Clipper", 2 }, { "Compressor", 1 }, { "Compressor", 2 }, { "Flanger", 0 }, { "Flanger", 1 }, { "Distortion", 0 }, { "Distortion", 1 }, { "Distortion", 2 } }; const double each = 1.5; std::vector<juce::Image> cards; std::vector<juce::StringArray> names; R pic, wave;
    { Win w; w.e->showTab (2); for (auto& s : steps) { w.chain (2).effects.clear(); w.add (2, s.type).mode = s.mode; w.p.renderNow(); w.sync(); w.page().select (2, 0); pump (500); auto& card = w.page().cardForTests(); card.waveForTests().waitForTests(); pump (60); cards.push_back (card.createComponentSnapshot (card.getLocalBounds(), true, 1.0f)); names.push_back (w.chain (2).effects[0]->modes); pic = card.animForTests().getBounds().toFloat(); wave = card.waveForTests().getBounds().toFloat(); } }
    std::cout << "picture " << pic.toString() << "  wave " << wave.toString() << "  card " << cards[0].getWidth() << " x " << cards[0].getHeight() << std::endl;
    const float rowH = 372, m = 34; const char* const says[] { "Over the picture, like Triad", "Over the picture, with the corner box", "Over both pictures: two names on each side" };
    film ("1510 to 1512 modes on the top line", 1372 + 68, (int) (rowH * 3 + 14), .70f, each * (double) steps.size(), { .3, 1.52, 1.62, 5.0, 9.6, 12.4 }, [&] (G& g, double t)
    {
        const int k = juce::jmin ((int) steps.size() - 1, (int) (t / each)); const double q = t - k * each; const auto& s = steps[(size_t) k]; const bool same = k > 0 && S (steps[(size_t) k - 1].type) == s.type; const double at = same ? s.mode - 1 + out (q, 0, .34) : s.mode; const float in = same ? out (q, 0, .22) : 1.0f;
        for (int row = 0; row < 3; ++row)
        {
            G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::translation (m, 14 + rowH * (float) row)); g.setOpacity (1.0f); g.drawImageAt (cards[(size_t) k], 0, 0); g.setColour (juce::Colours::black); g.fillRect (R (pic.getX() - 40, 0, 1372 - pic.getX() + 60, pic.getY() - 2)); if (row != 2) put (g, "On", 1372 - 14, 17, body (15.0f, true), lit(), J::centredRight);
            g.setColour (juce::Colours::black); g.fillRect (pic.expanded (2)); if (in < 1) picture (g, pic, s.type, steps[(size_t) k - 1].mode, t); { G::ScopedSaveState s2 (g); g.beginTransparencyLayer (in); picture (g, pic, s.type, s.mode, t); g.endTransparencyLayer(); }
            const R line = row == 2 ? R (pic.getX(), 0, wave.getRight() - pic.getX() - 56, 34) : R (pic.getX(), 0, pic.getWidth(), 34); if (row == 2) put (g, "On", 1372 - 14, 17, body (15.0f, true), lit(), J::centredRight);
            turning (g, line, names[(size_t) k], at, lit(), row == 1, row == 2 ? 2 : 1); mouse (g, { line.getRight() - 6, line.getCentreY() + 10 }); label (g, 0, rowH - 40, 1510 + row, says[row]);
        }
    }, 56);
}
// ---- 1513, 1514: a click on the name shows them all ----
void listFilm()
{
    Win w; w.e->showTab (2); w.add (2, "Distortion"); w.sync(); w.page().select (2, 0); pump (600); const auto page = w.shot (w.ed->getLocalBounds().toFloat()); auto& card = w.page().cardForTests(); const R pic = w.at (card.animForTests()); const auto names = w.chain (2).effects[0]->modes; const int n = names.size(); std::cout << names.joinIntoString (", ") << std::endl;
    for (const bool pictures : { false, true })
        film (S (pictures ? "1514 all modes with pictures" : "1513 all modes as words"), 1440, 996 + 50, pictures ? .66f : .66f, 7.2, { .5, 1.15, 2.6, 4.4, 5.4 }, [&] (G& g, double t)
        {
            g.drawImageAt (page, 0, 0); g.setColour (ss::ui::page()); const R line (pic.getX(), pic.getY() - 39, pic.getWidth(), 34); g.fillRect (line.expanded (30, 4).withRight (1440)); put (g, "On", 1440 - 48, line.getCentreY(), body (15.0f, true), lit(), J::centredRight); const int old = 0, neu = 5; const float open = out (t, .9, 1.2) * (1 - ease (t, 4.9, 5.1)); const int chosen = t < 4.8 ? old : neu;
            picture (g, pic, "Distortion", chosen, t); turning (g, line, names, chosen, lit(), true, 1);
            const int cols = 4, rows = (n + cols - 1) / cols; const float cw = pictures ? 178.0f : 150.0f, ch = pictures ? 126.0f : 46.0f; const R b = R (cols * cw + 44, (float) rows * ch + 40).withCentre ({ pic.getCentreX(), 0 }).withBottomY (line.getY() - 10); auto cell = [&] (int i) { return R (b.getX() + 22 + cw * (float) (i % cols), b.getY() + 20 + ch * (float) (i / cols), cw, ch); };
            if (open > 0)
            {
                g.setColour (juce::Colours::black.withAlpha (.62f * open)); g.fillRect (R (0, 0, 1440, 996).withBottom (line.getY() - 4)); g.setColour (juce::Colours::black.withAlpha (open)); g.fillRoundedRectangle (b, 18); const int over = t > 1.6 && t < 2.4 ? 2 : t >= 2.4 && t < 3.3 ? 6 : t >= 3.3 && t < 4.9 ? neu : -1;
                for (int i = 0; i < n; ++i)
                {
                    const float a = juce::jlimit (0.0f, 1.0f, (float) ((t - .95 - .012 * i) / .22)) * (t > 4.8 ? open : 1.0f); if (a <= 0) continue; const R c = cell (i); const bool on = i == chosen, ov = i == over; const C ink = on ? lit() : W (ov ? 1.0f : .66f);
                    if (pictures) { const R pc = R (146, 82).withCentre ({ c.getCentreX(), c.getY() + 47 }); G::ScopedSaveState s2 (g); g.beginTransparencyLayer (a * (on || ov ? 1.0f : .62f)); picture (g, pc, "Distortion", i, t, 1, false); g.endTransparencyLayer(); if (on) corners (g, pc.expanded (7), lit().withAlpha (a), 9, 2); put (g, names[i], c.getCentreX(), c.getY() + 105, body (14.5f, true), ink.withMultipliedAlpha (a), J::centred); }
                    else { const auto f = body (17.0f, true); put (g, names[i], c.getCentreX(), c.getCentreY(), f, ink.withMultipliedAlpha (a), J::centred); if (on) corners (g, R (wide (f, names[i]) + 22, 30).withCentre (c.getCentre()), lit().withAlpha (a), 7, 2); }
                }
            }
            const P nameAt { pic.getCentreX() + 20, line.getCentreY() + 12 }; auto on = [&] (int i) { return P (cell (i).getCentreX() + 34, cell (i).getBottom() - (pictures ? 12 : 12)); }; mouse (g, along ({ { 0, nameAt + P (90, 60) }, { .8, nameAt }, { 1.25, nameAt }, { 1.7, on (2) }, { 2.2, on (2) }, { 2.6, on (6) }, { 3.1, on (6) }, { 3.5, on (neu) }, { 5.2, on (neu) }, { 6.4, nameAt + P (90, 60) }, { 7.2, nameAt + P (90, 60) } }, t));
            label (g, 34, 996 + 22, pictures ? 1514 : 1513, pictures ? "Click on the name: every mode, each with its moving picture" : "Click on the name: every mode, the chosen one in the corner box");
        }, 56);
}

// ---- 1515 to 1518: the tools of a selection ----
const char* const tools[] { "Cut", "Copy", "Paste", "Duplicate", "Delete", "Silence", "Fade in", "Fade out" };
S msOf (double ms) { return S (ms, ms < 100 ? 2 : 1) + " ms"; }
void foot (G& g, R r, float x0, float x1, double from, double to, C own)
{
    const float top = r.getBottom() - 54; { juce::ColourGradient z (juce::Colours::transparentBlack, 0, top - 24, juce::Colours::black.withAlpha (.95f), 0, top + 8, false); g.setGradientFill (z); g.fillRect (r.withTop (top - 24)); } const char* const head[] { "From", "To", "Length", "Samples" }; const S what[] { msOf (from), msOf (to), msOf (to - from), S (juce::roundToInt ((to - from) * 44.1)) }; const auto small = body (13.0f), big = body (14.5f, true); float w[4], all = 0; for (int i = 0; i < 4; ++i) { w[i] = juce::jmax (i < 3 ? 56.0f : 46.0f, juce::jmax (wide (small, head[i]), wide (big, what[i]))); all += w[i]; } const float gap = 22, total = all + 66; float x = juce::jlimit (r.getX() + 12, r.getRight() - 12 - total, .5f * (x0 + x1) - .5f * total);
    for (int i = 0; i < 4; ++i) { put (g, head[i], x, r.getBottom() - 36, small, W (.5f)); put (g, what[i], x, r.getBottom() - 16, big, i == 2 ? own : W (.95f)); x += w[i] + gap; }
}
struct Bar { int cols; int side; };   // side -1: left of the selection, 1: right of it, 0: always at the panel's left edge
R place (R r, float x0, float x1, Bar b, float& cw, float& ch) { const int rows = 8 / b.cols; const float avail = r.getHeight() - 54 - 20; ch = juce::jmin (b.cols == 1 ? 46.0f : 78.0f, avail / (float) rows); cw = b.cols == 1 ? 74.0f : 80.0f; const float w = cw * (float) b.cols, h = ch * (float) rows, y = r.getY() + 8 + .5f * juce::jmax (0.0f, avail - h), gap = 10; float x = b.side == 0 ? r.getX() + 6 : b.side < 0 ? x0 - gap - w : x1 + gap; if (b.side < 0 && x < r.getX() + 2) x = x1 + gap; if (b.side > 0 && x + w > r.getRight() - 2) x = x0 - gap - w; return { x, y, w, h }; }
void column (G& g, R box, Bar b, float cw, float ch, C part, double t0, int over, double since, float al = 1.0f)
{
    { juce::ColourGradient z (juce::Colours::black.withAlpha (.0f), box.getX() - 14, 0, juce::Colours::black.withAlpha (.0f), box.getRight() + 14, 0, false); z.addColour (.16, juce::Colours::black.withAlpha (.80f * al * out (t0, 0, .25))); z.addColour (.84, juce::Colours::black.withAlpha (.80f * al * out (t0, 0, .25))); g.setGradientFill (z); g.fillRect (box.expanded (14, 8)); }
    const float sign = b.cols == 1 ? juce::jlimit (15.0f, 25.0f, ch * .47f) : juce::jlimit (22.0f, 36.0f, ch * .47f), fs = b.cols == 1 ? juce::jlimit (10.5f, 13.0f, ch * .29f) : juce::jlimit (12.0f, 14.5f, ch * .19f);
    for (int i = 0; i < 8; ++i) { const float a = al * out (t0, .035 * i, .035 * i + .24); if (a <= 0) continue; const R c (box.getX() + cw * (float) (i % b.cols), box.getY() + ch * (float) (i / b.cols), cw, ch); const bool ov = i == over, can = i != 2; const float dy = 5 * (1 - a), mid = c.getCentreY(); const float lead = b.cols == 1 ? 0.5f : 3.0f, tot = sign + lead + fs, y0 = mid - tot * .5f; drawEditSign (g, i, { c.getCentreX(), y0 + sign * .5f + dy }, sign * (ov ? 1.12f : 1.0f), W (a * (can ? ov ? 1.0f : .86f : .30f)), part.withAlpha (a * (can ? .95f : .36f)), ov ? (float) juce::jlimit (0.0, 1.0, (since - .05) / .45) : 1.0f); put (g, tools[i], c.getCentreX(), y0 + sign + lead + fs * .5f + dy + 1, body (fs, true), W (a * (can ? ov ? 1.0f : .80f : .30f)), J::centred); }
}
void toolsFilm (int no, Bar b, const S& says)
{
    Win w; w.e->showTab (0); w.e->syncForTests(); pump (300); WaveView* v[3] { &w.e->soundWaveForTests (0), &w.e->soundWaveForTests (1), &w.e->combinedWaveForTests() }; const double sr = 44100; v[0]->setView (.030 * sr, .100 * sr); v[1]->setView (.0 * sr, .125 * sr); v[2]->setView (0, .42 * sr); v[0]->setSelection (.067 * sr, .0885 * sr); v[1]->setSelection (.044 * sr, .097 * sr);
    const C own[] { menuLit (soundColours().a), menuLit (soundColours().b), lit() }; const double sel[2][2] { { .067, .0885 }, { .044, .097 } }, view[3][2] { { .030, .100 }, { 0, .125 }, { 0, .42 } };
    film (S (no) + " " + says, 1440, 996 + 50, .66f, 9.0, { .5, 1.3, 2.7, 5.6, 7.0 }, [&] (G& g, double t)
    {
        const double go = ease (t, 4.4, 5.6) - ease (t, 7.4, 8.4), from = .150 + (.012 - .150) * go, to = from + .110; v[2]->setSelection (from * sr, to * sr); for (auto* x : v) x->editBarForTests().setVisible (false); g.drawImageAt (w.shot (w.ed->getLocalBounds().toFloat()), 0, 0);
        const double stop[] { .9, 1.7, 2.4, 3.1, 3.8 }; const int which[] { 0, 1, 3, 6 }; int over = -1; double since = 0; for (int i = 0; i < 4; ++i) if (t >= stop[i] && t < stop[i + 1]) { over = which[i]; since = t - stop[i]; } P m { 700, 560 }; std::vector<Way> way { { 0, m } };
        for (int k = 0; k < 3; ++k)
        {
            const R r = w.at (*v[k]).withTrimmedBottom (28.0f); const double f = k < 2 ? sel[k][0] : from, e = k < 2 ? sel[k][1] : to; auto X = [&] (double s) { return r.getX() + r.getWidth() * (float) ((s - view[k][0]) / (view[k][1] - view[k][0])); }; const float x0 = X (f), x1 = X (e); foot (g, r, x0, x1, f * 1000, e * 1000, own[k]); float cw, ch; const R box = place (r, x0, x1, b, cw, ch);
            column (g, box, b, cw, ch, own[k], t < .15 ? 0 : t - .15, k == 0 ? over : -1, since);
            if (k == 0) { for (int i = 0; i < 4; ++i) { const int q = which[i]; const P at (box.getX() + cw * ((float) (q % b.cols) + .5f) + cw * .36f, box.getY() + ch * ((float) (q / b.cols) + 1.0f) - 6); way.push_back ({ stop[i], at }); way.push_back ({ stop[i] + .45, at }); } way.push_back ({ 4.4, { 700, 560 } }); way.push_back ({ 9, { 700, 560 } }); }
        }
        mouse (g, along (way, t)); label (g, 34, 996 + 22, no, says);
    }, 64);
}

// ---- 1519 to 1521: the right-click menu ----
void moreSign (G& g, int which, P c, float size, C ink, C part, float act)   // 8 Reverse, 9 Select all, 10 Zoom in, 11 Show all
{
    const float s = size / 20.0f, e = 1 - std::pow (1 - juce::jlimit (0.0f, 1.0f, act), 3.0f); juce::Path q, p; auto at = [&] (float x, float y) { return P (c.x + x * s, c.y + y * s); }; auto ln = [&] (juce::Path& z, float a, float b, float x, float y) { z.startNewSubPath (at (a, b)); z.lineTo (at (x, y)); }; auto wave = [&] (juce::Path& z, float x0, float x1, float y0, float per, auto high) { for (int i = 0; i <= 90; ++i) { const float v = (float) i / 90, x = x0 + (x1 - x0) * v; const P u = at (x, y0 - high (v) * std::sin (juce::MathConstants<float>::twoPi * (x - x0) / per)); i ? z.lineTo (u) : z.startNewSubPath (u); } };
    if (which == 8) { const float k = -1 + 2 * e; wave (q, -10, 10, 2.5f, 4.0f, [&] (float v) { const float a = std::exp (-2.6f * v), b = std::exp (-2.6f * (1 - v)); return 7.0f * (a + (b - a) * (k + 1) * .5f); }); ln (p, 8 - 14 * e, -8.4f, 8, -8.4f); ln (p, 8 - 14 * e + 3, -11, 8 - 14 * e, -8.4f); p.lineTo (at (8 - 14 * e + 3, -5.8f)); }
    if (which == 9) { wave (p, -7, 7, 0, 4.66f, [] (float) { return 5.0f; }); const float w = 5 + 6 * e, h = 4 + 6 * e; for (int x : { -1, 1 }) for (int y : { -1, 1 }) { const float X = w * (float) x, Y = h * (float) y; q.startNewSubPath (at (X - 4 * (float) x, Y)); q.lineTo (at (X, Y)); q.lineTo (at (X, Y - 4 * (float) y)); } }
    if (which == 10) { const float h = 4 + 5 * e, w = 3 + 4 * e; wave (p, -w, w, 0, w, [&] (float) { return h * .8f; }); ln (q, -w - 2.6f, -9, -w - 2.6f, 9); ln (q, w + 2.6f, -9, w + 2.6f, 9); }
    if (which == 11) { const float w = 6 - 1.6f * e; wave (p, -w, w, 0, w * .5f, [] (float v) { return 6.4f * std::exp (-1.8f * v); }); const float x = 7 + 3 * e; ln (q, -x + 2.8f, -3, -x, 0); q.lineTo (at (-x + 2.8f, 3)); ln (q, x - 2.8f, -3, x, 0); q.lineTo (at (x - 2.8f, 3)); }
    const St pen (1.6f * s, St::curved, St::rounded); g.setColour (ink); g.strokePath (q, pen); g.setColour (part); g.strokePath (p, pen);
}
struct Tile { const char* word; int sign; bool needs; };   // needs a selection
const Tile tiles[] { { "Cut", 0, true }, { "Copy", 1, true }, { "Paste", 2, false }, { "Delete", 4, true }, { "Duplicate", 3, true }, { "Silence", 5, true }, { "Reverse", 8, true }, { "Select all", 9, false }, { "Fade in", 6, true }, { "Fade out", 7, true }, { "Zoom in", 10, true }, { "Show all", 11, false } };
void menuFilm()
{
    Win w; w.e->showTab (0); w.e->syncForTests(); pump (300); auto& v = w.e->soundWaveForTests (0); v.setView (.0 * 44100, .110 * 44100); const R r = w.at (v); const R crop (r.getX() - 4, r.getY() - 6, 640, 452); juce::Image with, without; without = w.shot (crop); v.setSelection (.030 * 44100, .070 * 44100); v.editBarForTests().setVisible (false); with = w.shot (crop);
    const C own = menuLit (soundColours().a); const float gx = 24, cw = 640, ch = 452, lab = 52; const char* const says[] { "Icons in a grid, like Triad", "In three rows", "Only what works right now", "V16, as it is now" };
    film ("1519 to 1521 right-click menu", (int) (gx * 3 + cw * 2), (int) (20 + 2 * (ch + lab)), .74f, 8.0, { .3, 1.1, 2.3, 5.0, 6.0 }, [&] (G& g, double t)
    {
        const bool selected = t < 4.0; const double q = selected ? t : t - 4.0; const float open = out (q, .5, .72) * (1 - ease (q, 3.5, 3.7)); for (int k = 0; k < 4; ++k)
        {
            G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::translation (gx + (float) (k % 2) * (cw + gx), 14 + (float) (k / 2) * (ch + lab))); { G::ScopedSaveState s2 (g); g.reduceClipRegion (juce::Rectangle<int> (0, 0, (int) cw, (int) ch)); g.setOpacity (1.0f); g.drawImageAt (selected ? with : without, 0, 0);
            const P click { selected ? 250.0f : 330.0f, 120.0f }; struct Spot { R r; Tile t; }; std::vector<Spot> spots; R b; std::vector<std::pair<S, float>> heads;
            if (k == 0) { const float x = 108, y = 88; b = R (4 * x + 44, 3 * y + 40); for (int i = 0; i < 12; ++i) spots.push_back ({ { 22 + x * (float) (i % 4), 20 + y * (float) (i / 4), x, y }, tiles[i] }); }
            if (k == 1) { const int rowsOf[3][5] { { 0, 1, 2, 4, 3 }, { 5, 6, 8, 9, -1 }, { 7, 10, 11, -1, -1 } }; const char* const h[] { "Edit", "Shape", "View" }; const float x = 92, y = 88; b = R (5 * x + 108, 3 * y + 36); for (int j = 0; j < 3; ++j) { heads.push_back ({ h[j], 18 + y * ((float) j + .5f) }); for (int i = 0; i < 5; ++i) if (rowsOf[j][i] >= 0) spots.push_back ({ { 88 + x * (float) i, 18 + y * (float) j, x, y }, tiles[rowsOf[j][i]] }); } }
            if (k == 2) { std::vector<int> now; for (int i : { 0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 7, 11 }) if (selected ? i != 7 && i != 11 : ! tiles[i].needs) now.push_back (i); const int cols = selected ? 5 : 3; const float x = 100, y = 88; b = R ((float) cols * x + 40, (float) ((int) now.size() + cols - 1) / cols * 0 + (float) (((int) now.size() + cols - 1) / cols) * y + 36); for (int i = 0; i < (int) now.size(); ++i) spots.push_back ({ { 20 + x * (float) (i % cols), 18 + y * (float) (i / cols), x, y }, tiles[now[(size_t) i]] }); }
            if (k == 3) b = R (198, 420);
            b.setPosition (juce::jlimit (8.0f, cw - 8 - b.getWidth(), click.x + 6), juce::jlimit (8.0f, ch - 8 - b.getHeight(), click.y + 6)); if (open > 0)
            {
                g.setColour (juce::Colours::black.withAlpha ((k == 3 ? 0.0f : .55f) * open)); g.fillRect (R (0, 0, cw, ch)); g.setColour (juce::Colours::black.withAlpha (open)); g.fillRoundedRectangle (b, 18); int over = -1; double since = 0; const double when[] { 1.1, 1.9, 2.7, 3.6 }; const int which[] { selected ? 1 : k == 2 ? 0 : k == 1 ? 9 : 7, selected ? (k == 2 ? 7 : k == 1 ? 6 : 8) : k == 2 ? 1 : k == 1 ? 11 : 11, selected ? (k == 2 ? 6 : k == 1 ? 8 : 6) : k == 2 ? 2 : k == 1 ? 2 : 2 }; for (int i = 0; i < 3; ++i) if (q >= when[i] && q < when[i + 1] && k < 3) { over = juce::jmin (which[i], (int) spots.size() - 1); since = q - when[i]; }
                for (auto& h : heads) put (g, h.first, b.getX() + 26, b.getY() + h.second, body (14.0f), W (.42f * open));
                for (int i = 0; i < (int) spots.size(); ++i) { const auto& s = spots[(size_t) i]; const float a = open * out (q, .55 + .012 * i, .80 + .012 * i); const bool ov = i == over, can = selected || ! s.t.needs; const R c = s.r + b.getPosition(); const P m (c.getCentreX(), c.getY() + 34 + 4 * (1 - a)); const C ink = W (a * (can ? ov ? 1.0f : .84f : .24f)), part = own.withAlpha (a * (can ? .95f : .26f)); const float act = ov ? (float) juce::jlimit (0.0, 1.0, (since - .05) / .45) : 1.0f, z = ov ? 33.0f : 30.0f; if (s.t.sign < 8) drawEditSign (g, s.t.sign, m, z, ink, part, act); else moreSign (g, s.t.sign, m, z, ink, part, act); put (g, s.t.word, c.getCentreX(), c.getY() + 69 + 4 * (1 - a), body (14.0f, true), W (a * (can ? ov ? 1.0f : .78f : .26f)), J::centred); }
                if (k == 3) { const char* const l[] { "Cut", "Copy", "Paste at the cursor", "Duplicate", "Delete", nullptr, "Silence", "Fade in", "Fade out", "Reverse", nullptr, "Select all", "Zoom to the selection", "Show all" }; float y = b.getY() + 26; int n = 0; for (auto* s : l) { if (s == nullptr) { y += 10; continue; } const bool can = selected || n == 2 || n == 9 || n == 11; put (g, s, b.getX() + 20, y, body (14.5f, true), W ((can ? .92f : .26f) * open)); y += 32; ++n; } }
                std::vector<Way> way { { 0, click + P (-60, 60) }, { .45, click }, { .8, click } }; if (k < 3) for (int i = 0; i < 3; ++i) { const auto c = spots[(size_t) juce::jmin (which[i], (int) spots.size() - 1)].r + b.getPosition(); const P at (c.getCentreX() + 33, c.getBottom() - 12); way.push_back ({ when[i], at }); way.push_back ({ when[i] + .5, at }); } way.push_back ({ 4.0, click + P (-60, 60) }); mouse (g, along (way, q));
            }
            else mouse (g, q < 1 ? along ({ { 0, click + P (-60, 60) }, { .45, click }, { .8, click } }, q) : click + P (-60, 60)); }
            label (g, 4, ch + 24, k == 3 ? 0 : 1519 + k, says[k]);
        }
    }, 64);
}

// ---- 1522, 1523: the presets ----
void heart (G& g, P c, float s, bool on, C ink) { juce::Path p; p.startNewSubPath (0, .30f); p.cubicTo (-.10f, .02f, -.5f, .04f, -.5f, -.18f); p.cubicTo (-.5f, -.48f, -.10f, -.50f, 0, -.22f); p.cubicTo (.10f, -.50f, .5f, -.48f, .5f, -.18f); p.cubicTo (.5f, .04f, .10f, .02f, 0, .30f); p.closeSubPath(); p.applyTransform (juce::AffineTransform::scale (s, s * 1.15f).translated (c.x, c.y)); if (on) { g.setColour (C (0xffff5a5f)); g.fillPath (p); } else { g.setColour (ink); g.strokePath (p, St (1.3f)); } }
void presetFilm (int looks = 2)
{
    Win w; w.e->showTab (0); w.e->syncForTests(); pump (400); const auto page = w.shot (w.ed->getLocalBounds().toFloat()); const auto& all = ss::presets::all(); const auto folders = ss::presets::folders(); juce::StringArray fx; for (const auto& i : ss::effectList()) if (! S (i.name).startsWith ("Splitter")) fx.add (i.name); std::cout << all.size() << " presets, " << folders.joinIntoString (", ") << std::endl;
    juce::StringArray cats { "All" }; cats.addArray (folders); cats.add ("Mine");
    for (int look = 0; look < looks; ++look) film (look == 0 ? "1522 presets like Triad" : "1523 presets, folders on top", 1440, 996 + 50, .66f, 11.0, { .6, 2.3, 3.6, 5.2, 7.4, 9.4 }, [&] (G& g, double t)
    {
        g.setOpacity (1.0f); g.drawImageAt (page, 0, 0); const float a = out (t, .3, .6) * (1 - ease (t, 10.5, 10.8)); if (a > 0)
        {
            const R b = R (980, 740).withCentre ({ 720, 516 }); g.setColour (juce::Colours::black.withAlpha (.74f * a)); g.fillRect (R (0, 48, 1440, 948)); g.setColour (juce::Colours::black.withAlpha (a)); g.fillRoundedRectangle (b, 18); const float in = 40, x0 = b.getX() + in, x1 = b.getRight() - in;
            const double typeAt = 7.2; const S query = S ("wide").substring (0, juce::jlimit (0, 4, (int) ((t - typeAt) / .16) + 1)); const bool typing = t >= typeAt; const bool sat = t >= 2.2 && t < 6.2, dist = t >= 3.4 && t < 6.2, hearted = t >= 5.0; const int cat = t >= 8.9 ? 0 : 0;
            { const P c (x0 + 10, b.getY() + 45); g.setColour (W (.75f * a)); g.drawEllipse (R (15.5f, 15.5f).withCentre (c + P (-2, -2)), 2.2f); g.drawLine (c.x + 4.4f, c.y + 4.4f, c.x + 10.6f, c.y + 10.6f, 2.6f); const auto f = light (25.0f); put (g, typing ? query : S ("Search a preset"), x0 + 38, c.y, f, typing ? lit().withAlpha (a) : W (.34f * a)); if (typing && std::fmod (t, 1.0) < .55) { g.setColour (W (.8f * a)); g.fillRect (R (x0 + 40 + wide (f, query), c.y - 13, 1.8f, 26)); } }
            put (g, "Reset everything", x1 + 6, b.getY() + 46, body (14.0f), W (.5f * a), J::centredRight); put (g, "Init", x1 - 126, b.getY() + 46, body (14.0f), lit().withAlpha (a), J::centredRight);
            std::vector<int> list; for (int i = 0; i < (int) all.size(); ++i) { const auto e = ss::presets::effectsOf (i); auto has = [&] (const char* n) { return std::find (e.begin(), e.end(), S (n)) != e.end(); }; if (sat && ! has ("Distortion")) continue; if (dist && ! has ("EQ")) continue; if (typing && ! all[(size_t) i].name.containsIgnoreCase (query)) continue; list.push_back (i); }
            auto count = [&] (int c) { int n = 0; for (int i : list) if (c == 0 || all[(size_t) i].folder == cats[c]) ++n; return n; }; const auto small = body (12.5f), name = body (15.5f); const double ch = juce::jmin (juce::jmin (std::abs (t - 2.2), std::abs (t - 3.4)), juce::jmin (std::abs (t - 6.2), std::abs (t - typeAt))); const float sw = t > 2 ? out (ch, 0, .25) : 1.0f;
            auto drawRow = [&] (int id, float x, float right, float y, bool ov, bool tag) { const auto& it = all[(size_t) id]; const auto e = ss::presets::effectsOf (id); const float al = a * sw; heart (g, { x + 7, y }, 14, hearted && it.name == all[(size_t) list[0]].name && dist, W ((ov ? .6f : .24f) * al)); put (g, it.name, x + 26, y, name, W ((ov ? 1.0f : .82f) * al)); if (tag) put (g, it.folder, x + 34 + wide (name, it.name), y + 1, small, W (.36f * al)); float xx = right - 9; for (int k = (int) e.size(); --k >= 0; xx -= 28) { const bool wanted = (sat && e[(size_t) k] == "Distortion") || (dist && e[(size_t) k] == "EQ"); fxart::drawIcon (g, R (18, 18).withCentre ({ xx, y }), e[(size_t) k], (wanted ? lit() : W (ov ? .92f : .5f)).withMultipliedAlpha (al)); } };
            P rowOne; const float rowH = 37.0f; if (look == 0)
            {
                const float top = b.getY() + 104; for (int i = 0; i < cats.size(); ++i) { const float y = top + rowH * ((float) i + .5f); const bool on = i == cat; const auto f = light (19.0f); const float ww = wide (f, cats[i]); put (g, cats[i], x0, y, f, (on ? lit() : W (.6f)).withMultipliedAlpha (a)); put (g, i == cats.size() - 1 ? S ("0") : S (count (i)), x0 + ww + (on ? 17.0f : 8.0f), y + 2, small, W (.34f * a)); if (on) corners (g, R (ww + 18, 30).withCentre ({ x0 + ww * .5f + .5f, y }), lit().withAlpha (a), 6.5f, 2); }
                { const auto f = body (14.0f, true); const float ww = wide (f, "Favorites"), y = b.getBottom() - 118; heart (g, { x0 + 8, y }, 17, false, W (.55f * a)); put (g, "Favorites", x0 + 26, y, f, W (.55f * a)); juce::ignoreUnused (ww); }
                const float lx = x0 + 252; rowOne = { lx + 7, top + rowH * .5f }; for (int i = 0; i < juce::jmin (13, (int) list.size()); ++i) drawRow (list[(size_t) i], lx, x1 + 6, top + rowH * ((float) i + .5f), (i == 0 && t > 4.4 && t < 5.6), true); if (list.size() > 13) { g.setColour (W (.2f * a)); g.fillRoundedRectangle (b.getRight() - 14, top + 8, 3, rowH * 13 * 13.0f / (float) list.size(), 1.5f); }
            }
            else
            {
                float x = x0; const float y = b.getY() + 108; const auto f = light (19.0f); for (int i = 0; i < cats.size(); ++i) { const bool on = i == cat; const float ww = wide (f, cats[i]); put (g, cats[i], x, y, f, (on ? lit() : W (.55f)).withMultipliedAlpha (a)); if (on) corners (g, R (ww + 20, 32).withCentre ({ x + ww * .5f, y }), lit().withAlpha (a), 7, 2); x += ww + 30; }
                heart (g, { x1 - 2, y }, 18, false, W (.55f * a)); const float top = b.getY() + 146, colW = (x1 - x0 - 40) * .5f; rowOne = { x0 + 7, top + rowH * .5f }; for (int i = 0; i < juce::jmin (24, (int) list.size()); ++i) drawRow (list[(size_t) i], x0 + (float) (i / 12) * (colW + 40), x0 + (float) (i / 12) * (colW + 40) + colW + 6, top + rowH * ((float) (i % 12) + .5f), i == 0 && t > 4.4 && t < 5.6, false);
            }
            if (list.empty()) put (g, "Nothing like that here", look == 0 ? x0 + 278 : x0 + 26, rowOne.y, name, W (.42f * a));
            g.setColour (W (.09f * a)); g.fillRect (R (x0, b.getBottom() - 92, x1 - x0, 1)); S s ("Only presets with"); if (sat) s << " Distortion"; if (dist) s << " and EQ"; put (g, s, x0, b.getBottom() - 70, body (13.0f), (sat ? W (.8f) : W (.5f)).withMultipliedAlpha (a)); if (sat) put (g, "Clear", x1 + 6, b.getBottom() - 70, body (13.0f), W (.6f * a), J::centredRight);
            const float st = (x1 - x0 + 6) / (float) fx.size(); auto fxAt = [&] (int i) { return P (x0 - 3 + st * ((float) i + .5f), b.getBottom() - 36); }; for (int i = 0; i < fx.size(); ++i) { const bool on = (sat && fx[i] == "Distortion") || (dist && fx[i] == "EQ"); const P c = fxAt (i); fxart::drawIcon (g, R (on ? 22 : 20, on ? 22 : 20).withCentre (c), fx[i], (on ? lit() : W (.56f)).withMultipliedAlpha (a)); if (on) corners (g, R (34, 34).withCentre (c), lit().withAlpha (a), 6.5f, 2); }
            const P off (11, 13), sa = fxAt (fx.indexOf ("Distortion")) + off, di = fxAt (fx.indexOf ("EQ")) + off, h = rowOne + P (3, 7), clear (x1 - 14, b.getBottom() - 62), search (x0 + 190, b.getY() + 56); mouse (g, along ({ { 0, { 1200, 60 } }, { .9, { 1200, 60 } }, { 2.0, sa }, { 2.6, sa }, { 3.2, di }, { 3.8, di }, { 4.7, h }, { 5.4, h }, { 6.0, clear }, { 6.4, clear }, { 7.0, search }, { 10.4, search }, { 11, { 1200, 60 } } }, t));
        }
        else mouse (g, { 1200, 60 });
        label (g, 34, 996 + 22, 1522 + look, look == 0 ? "Search, folders on the left, hearts, and only presets with the effects you click" : "The same, with the folders on top and two columns");
    }, 64);
}

// ---- 1524 to 1526: Sound A, Sound B, Blended Sound ----
void roleSign (G& g, P c, float k, int which, C ink, double t)   // 0 the carrier, 1 the modulator, 2 after the blend, 3 the hit, 4 the body, 5 after the stitch. 46 x 26
{
    juce::Path p, q; const float pi2 = juce::MathConstants<float>::twoPi; auto env = [&] (float u) { const float s = std::sin (pi2 * (u - (float) std::fmod (t * .22, 1.0))); return .22f + .78f * s * s; }; auto hit = [] (float u) { return std::exp (-5.0f * u); };
    auto high = [&] (float u) -> float { const float run = (float) (t * .9); switch (which) { case 0: return .74f * std::sin (pi2 * (4 * u - run)); case 2: return env (u) * std::sin (pi2 * (5 * u - run)); case 3: return hit (u) * std::sin (pi2 * 4.4f * std::pow (u, .8f)); case 4: return .80f * std::exp (-.9f * u) * std::sin (pi2 * 4 * u); case 5: return u < .34f ? std::exp (-6.0f * u) * std::sin (pi2 * 6.2f * u) : .66f * std::exp (-.8f * (u - .34f)) * std::sin (pi2 * 4 * (u - .34f)); default: return 0; } };
    if (which == 1) { for (int s : { -1, 1 }) for (int i = 0; i <= 80; ++i) { const float u = (float) i / 80; const P z (c.x + k * (-22 + 44 * u), c.y + k * 10.5f * env (u) * (float) s); i ? p.lineTo (z) : p.startNewSubPath (z); } juce::Path f; for (int i = 0; i <= 80; ++i) { const float u = (float) i / 80; const P z (c.x + k * (-22 + 44 * u), c.y - k * 10.5f * env (u)); i ? f.lineTo (z) : f.startNewSubPath (z); } for (int i = 80; i >= 0; --i) { const float u = (float) i / 80; f.lineTo (c.x + k * (-22 + 44 * u), c.y + k * 10.5f * env (u)); } f.closeSubPath(); g.setColour (ink.withMultipliedAlpha (.22f)); g.fillPath (f); }
    else for (int i = 0; i <= 140; ++i) { const float u = (float) i / 140; const P z (c.x + k * (-22 + 44 * u), c.y - k * 11.5f * high (u)); i ? p.lineTo (z) : p.startNewSubPath (z); }
    g.setColour (ink.withMultipliedAlpha (which > 2 ? .55f : 1.0f)); g.strokePath (p, St (1.9f * k, St::curved, St::rounded)); if (which == 5) { g.setColour (W (.85f)); g.fillRect (R (1.6f, 24 * k).withCentre ({ c.x + k * (-22 + 44 * .34f), c.y })); }
    if (which > 2) { const float at = (float) std::fmod (t / 1.6, 1.0) * 1.5f - .25f; juce::ColourGradient z (ink.withAlpha (0.0f), c.x - 22 * k, 0, ink.withAlpha (0.0f), c.x + 22 * k, 0, false); for (int i = 0; i <= 20; ++i) { const float u = (float) i / 20; z.addColour (u, ink.withAlpha (std::exp (-std::pow ((u - at) / .16f, 2.0f)))); } g.setGradientFill (z); g.strokePath (p, St (2.2f * k, St::curved, St::rounded)); }
}
void titleFilm()
{
    Win w; w.e->showTab (2); w.add (0, "Distortion"); w.add (0, "Saturation"); w.add (1, "Filter"); w.add (2, "Compressor"); w.add (2, "Reverb"); w.sync(); w.page().select (2, 1); juce::Image im[2]; R name[2][3]; R crop; for (int m = 0; m < 2; ++m) { w.mode (m == 0 ? 1 : 0); w.e->showTab (2); w.page().select (2, 1); pump (500); for (int i = 0; i < 3; ++i) name[m][i] = w.at (w.page().nameForTests (i)); crop = R (0, name[m][0].getY() - 22, 1440, 176); im[m] = w.shot (crop); std::cout << name[m][0].toString() << " | " << name[m][2].toString() << std::endl; }
    const char* const role[2][3] { { "The carrier", "The modulator", "After the blend" }, { "The hit", "The body", "After the stitch" } }; const char* const word[2][3] { { "Sound A", "Sound B", "Blended Sound" }, { "Sound A", "Sound B", "Combined Sound" } }; const char* const says[] { "The corner box, no icons", "The corner box and moving icons", "Icons for all, the box only round the one you are in" }; const C own[] { menuLit (soundColours().a), menuLit (soundColours().b), lit() };
    film ("1524 to 1526 titles", 1440, (int) (3 * 236 + 8), .70f, 8.0, { 1.0, 2.6, 5.5 }, [&] (G& g, double t)
    {
        const int m = t < 4 ? 0 : 1; const float in = out (t - 4 * m, 0, .35); const int open = std::fmod (t, 4.0) < 2 ? 2 : std::fmod (t, 4.0) < 3 ? 0 : 1; for (int k = 0; k < 3; ++k)
        {
            G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::translation (0, 8 + 236.0f * (float) k)); g.setOpacity (1.0f); g.drawImageAt (im[m], 0, 0);
            for (int i = 0; i < 3; ++i)
            {
                const R n = name[m][i].translated (0, -crop.getY()); g.setColour (ss::ui::page()); g.fillRect (R (n.getX() - 14, n.getY() - 4, 300, n.getHeight() + 8)); const auto f = light (25.0f); const float y = n.getCentreY(), sg = k == 0 ? 0.0f : 72.0f, x = n.getX() + sg, ww = wide (f, word[m][i]); if (k > 0) roleSign (g, { n.getX() + 23, y }, 1.0f, m * 3 + i, own[i].withAlpha (in), t); put (g, word[m][i], x, y, f, own[i]); if (k < 2) corners (g, R (ww + 24, 36).withCentre ({ x + ww * .5f, y }), own[i].withAlpha (.95f), 9, 2);
                put (g, role[m][i], x + ww + (k < 2 ? 26.0f : 14.0f) + (k == 2 && open == i ? 12.0f : 0.0f), y + 2, body (13.0f), W (.5f * in)); if (k == 2 && open == i) corners (g, R (ww + 24, 36).withCentre ({ x + ww * .5f, y }), own[i].withAlpha (.95f), 9, 2);
            }
            label (g, 34, 200, 1524 + k, says[k]);
        }
    }, 64);
}

// ---- 1527, 1528: Sound A, Sound B, Blended at the bottom ----
void chooserFilm()
{
    Win w; w.mode (1); w.e->setSimpleForTests (false); w.e->showTab (1); w.e->syncForTests(); pump (500); std::vector<AdvancedStrip*> all; every<AdvancedStrip> (*w.e, all); AdvancedStrip* s = nullptr; for (auto* a : all) if (a->isShowing()) s = a; if (s == nullptr && ! all.empty()) s = all.back(); const R at = w.at (*s); const R crop (0, at.getY() - 6, 1440, at.getHeight() + 12); juce::Image im[3]; for (int i = 0; i < 3; ++i) { s->choose (i); s->settleForTests(); pump (700); im[i] = w.shot (crop); } std::cout << at.toString() << std::endl;
    const char* const word[] { "Sound A", "Sound B", "Blended" }; const C own[] { menuLit (soundColours().a), menuLit (soundColours().b), lit() }; const char* const says[] { "The chosen one large, the corner box slides to it", "All the same size, only the box moves" };
    film ("1527 1528 Sound A, Sound B, Blended", 1440, (int) (2 * (crop.getHeight() + 62) + 8), .70f, 6.6, { 1.0, 2.3, 2.4, 4.0 }, [&] (G& g, double t)
    {
        const int k = juce::jmin (2, (int) (t / 2.2)), before = (k + 2) % 3; const float q = out (t - 2.2 * k, 0, .36); for (int row = 0; row < 2; ++row)
        {
            G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::translation (0, 8 + (crop.getHeight() + 62) * (float) row)); g.setOpacity (1.0f); g.drawImageAt (im[before], 0, 0); g.setOpacity (q); g.drawImageAt (im[k], 0, 0); g.setOpacity (1.0f); g.setColour (ss::ui::page()); g.fillRect (R (0, 0, at.getX() + 196, crop.getHeight())); const float x = at.getX() + 34; R box[3]; float sizes[3], mid[3]; const float h = at.getHeight(), y0 = 6; auto lay = [&] (int c, float* sz, float* md) { float y = y0 + (row == 0 ? 1.0f : 4.0f); for (int i = 0; i < 3; ++i) { sz[i] = row == 0 ? (i == c ? 34.0f : 22.0f) : 25.0f; const float hh = row == 0 ? (i == c ? 54.0f : 38.0f) : (h - 8) / 3; md[i] = y + hh * .5f; y += hh; } }; float sa[3], ma[3], sb[3], mb[3]; lay (before, sa, ma); lay (k, sb, mb); for (int i = 0; i < 3; ++i) { sizes[i] = sa[i] + (sb[i] - sa[i]) * q; mid[i] = ma[i] + (mb[i] - ma[i]) * q; const auto f = light (sizes[i]); const float ww = wide (f, word[i]); box[i] = R (ww + 26, sizes[i] * 1.36f + 4).withCentre ({ x + ww * .5f, mid[i] }); const float on = i == k ? q : i == before ? 1 - q : 0.0f; put (g, word[i], x, mid[i], f, W (.5f).interpolatedWith (own[i], on)); }
            corners (g, mix (box[before], box[k], q), own[before].interpolatedWith (own[k], q), 9, 2); const int next = (k + 1) % 3; auto tip = [&] (int i, float* md, float* sz) { return P (x + wide (light (sz[i]), word[i]) + 24, md[i] + 6); }; const P from = tip (k, mb, sb), to = tip (next, mb, sb); mouse (g, from + (to - from) * ease (t - 2.2 * k, 1.2, 2.0)); label (g, 34, crop.getHeight() + 26, 1527 + row, says[row]);
        }
    }, 64);
}

// ======== his picks of 22:33, and what he asked for next: 1530 to 1536 ========
using Draw = std::function<void (G&, double)>; struct Scene { double secs; Draw draw; };
void say (G& g, int no, const S& s) { g.setColour (juce::Colours::black); g.fillRect (R (0, 996, 1440, 50)); label (g, 34, 996 + 22, no, s); }
// small moving pictures for the effects whose page is a picture of its own (EQ, Multiband, Splitter, Utility)
void ownPicture (G& g, R b, const S& type, int mode, double t)
{
    G::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (b, 7); g.reduceClipRegion (clip); g.setColour (C (0xff050507)); g.fillRect (b); const float w = b.getWidth(), h = b.getHeight(), cx = b.getCentreX(), cy = b.getCentreY(); const C low (0xff7a86f2), high (0xfff07fb0), mid = lit(); const float pi = juce::MathConstants<float>::pi;
    if (type.startsWith ("Splitter")) { const int n = mode + 2; for (int k = 0; k < n; ++k) { const C c = k == 0 ? low : k == n - 1 ? high : mid; const float a = (float) k / (float) n, z = (float) (k + 1) / (float) n; juce::Path p; p.startNewSubPath (b.getX(), b.getBottom()); for (int i = 0; i <= 120; ++i) { const float u = (float) i / 120, up = k == 0 ? 1.0f : ease (u, a - .10, a + .10), dn = k == n - 1 ? 1.0f : 1 - ease (u, z - .10, z + .10), v = up * dn * (.62f + .12f * std::sin (6 * u + (float) t * 1.7f + (float) k)); p.lineTo (b.getX() + w * u, b.getBottom() - h * v); } p.lineTo (b.getRight(), b.getBottom()); p.closeSubPath(); g.setColour (c.withAlpha (.34f)); g.fillPath (p); g.setColour (c); g.strokePath (p, St (1.6f)); } for (int k = 1; k < n; ++k) { g.setColour (W (.85f)); g.fillRect (R (1.4f, h).withCentre ({ b.getX() + w * (float) k / (float) n, cy })); } return; }
    if (type == "Multiband") { for (int k = 0; k < 3; ++k) { const C c = k == 0 ? high : k == 1 ? mid : low; const float y = b.getY() + h * ((float) k + .5f) / 3, lim = h * (mode == 0 ? .085f : .115f); const int n = 34; for (int i = 0; i < n; ++i) { const double q = std::fmod (t * 1.1 + i * .045 + k * .13, .6); const float raw = (float) (std::exp (-q / .16)), v = mode == 0 ? .80f + .20f * raw : .18f + .82f * raw, ph = juce::jmin (h * .125f, h * .11f * v * 1.15f), out_ = juce::jmin (ph, mode == 0 ? lim : ph); g.setColour (c.withAlpha (.9f)); g.fillRect (R (w / (float) n * .5f, out_ * 2).withCentre ({ b.getX() + w * ((float) i + .5f) / (float) n, y })); } g.setColour (W (.8f)); for (int s2 : { -1, 1 }) g.fillRect (R (w, 1.2f).withCentre ({ cx, y + lim * 1.12f * (float) s2 })); } return; }
    if (type == "EQ") { const P o { cx, b.getBottom() - h * .10f }; const float rad = h * .80f; for (int i = 0; i < 41; ++i) { const float a = -1 + 2 * (float) i / 40, in = std::abs (a) < .30f ? 1.0f : 0.0f, on = mode == 0 ? 1.0f : mode == 1 ? in : 1 - in; const float len = rad * (.55f + .40f * std::abs (std::sin (a * 7 + (float) t * 2.1f)) * (.6f + .4f * (float) std::exp (-std::fmod (t, .6) / .2))); const float an = a * pi * .44f; const P d (std::sin (an), -std::cos (an)); juce::Path p; p.startNewSubPath (o + d * (rad * .16f)); p.lineTo (o + d * len); g.setColour (on > 0 ? mid : W (.14f)); g.strokePath (p, St (2.2f, St::curved, St::rounded)); } return; }
    { const float m = mode == 0 ? 1.0f : 0.0f; for (int k = 0; k < 2; ++k) { juce::Path p; for (int i = 0; i <= 120; ++i) { const float u = (float) i / 120, y = cy + (k == 0 ? -1.0f : 1.0f) * h * .17f * m + h * .19f * std::sin (u * pi * (k == 0 || m == 0 ? 6.0f : 8.4f) - (float) t * 3 + (float) k * m) * (m > 0 ? .85f : 1.3f); i ? p.lineTo (b.getX() + w * u, y) : p.startNewSubPath (b.getX() + w * u, y); } g.setColour (k == 0 || m == 0 ? mid : high); g.strokePath (p, St (m > 0 ? 2.0f : 3.0f, St::curved)); } }
}
void small (G& g, R b, const S& type, int mode, double t) { if (type == "EQ" || type == "Multiband" || type == "Utility" || type.startsWith ("Splitter")) ownPicture (g, b, type, mode, t); else picture (g, b, type, mode, t, 1, false); }
struct Grid { int cols; float cw, ch, pw, ph, fs; }; Grid gridFor (int n) { if (n <= 3) return { n, 214, 148, 186, 104, 15.5f }; if (n == 4) return { 4, 196, 138, 170, 95, 15.0f }; if (n <= 6) return { 3, 196, 138, 170, 95, 15.0f }; if (n <= 16) return { 4, 178, 122, 148, 83, 14.5f }; return { 6, 152, 103, 126, 68, 13.0f }; }
struct Listing { R box; Grid k; float top; R cell (int i) const { return { box.getX() + 20 + k.cw * (float) (i % k.cols), box.getY() + top + k.ch * (float) (i / k.cols), k.cw, k.ch }; } };
Listing listing (R line, int n, bool groups) { const auto k = gridFor (n); const int rows = (n + k.cols - 1) / k.cols; const float top = groups ? 62.0f : 20.0f; R b = R (k.cw * (float) k.cols + 40, (float) rows * k.ch + top + 14).withCentre ({ line.getCentreX(), 0 }).withBottomY (line.getY() - 8); if (b.getRight() > 1424) b.setX (1424 - b.getWidth()); if (b.getY() < 56) b.setY (56); return { b, k, top }; }
void drawList (G& g, const Listing& l, const S& type, const juce::StringArray& names, int first, int chosen, int over, double t, double since, float open, const juce::StringArray& groups = {}, int group = 0, const std::vector<int>& real = {})
{
    if (open <= 0) return; g.setColour (juce::Colours::black.withAlpha (open)); g.fillRoundedRectangle (l.box, 18); if (groups.size() > 0) { const auto f = light (18.0f); float all = 0; for (auto& s : groups) all += wide (f, s) + 32; float x = l.box.getCentreX() - (all - 32) * .5f; for (int i = 0; i < groups.size(); ++i) { put (g, groups[i], x, l.box.getY() + 33, f, (i == group ? lit() : W (.52f)).withMultipliedAlpha (open)); x += wide (f, groups[i]) + 32; } }
    for (int i = 0; i < names.size(); ++i) { const float a = open * juce::jlimit (0.0f, 1.0f, (float) ((since - .012 * juce::jmin (i, 16)) / .20)); if (a <= 0) continue; const R c = l.cell (i); const bool on = i == chosen, ov = i == over; const R pc = R (l.k.pw, l.k.ph).withCentre ({ c.getCentreX(), c.getY() + 6 + l.k.ph * .5f }); { G::ScopedSaveState s2 (g); if (ov) g.addTransform (juce::AffineTransform::scale (1.05f, 1.05f, pc.getCentreX(), pc.getCentreY())); g.beginTransparencyLayer (a * (on || ov ? 1.0f : .74f)); small (g, pc, type, real.empty() ? first + i : real[(size_t) i], t); g.endTransparencyLayer(); } put (g, names[i], c.getCentreX(), c.getY() + 6 + l.k.ph + l.k.fs * 1.0f + (ov ? 2.0f : 0.0f), body (l.k.fs, true), (on ? lit() : W (ov ? 1.0f : .68f)).withMultipliedAlpha (a), J::centred); }
}
const char* const withModes[] { "Distortion", "Saturation", "Clipper", "EQ", "Filter", "Compressor", "Multiband", "Hyper / Dimension", "Chorus", "Flanger", "Phaser", "Bode", "Delay", "Reverb", "Convolve", "Utility", "Splitter L/M/H" };
juce::StringArray namesOf (const S& type) { if (type.startsWith ("Splitter")) return { "2 bands", "3 bands" }; return ss::createEffect (type)->modes; }
struct FxShot { S type; juce::Image im; R card, pic, line; juce::StringArray names, groups; std::vector<int> real; int chosen = 0; };
FxShot shotOf (Win& w, const S& type)
{
    FxShot s; s.type = type; w.chain (2).effects.clear(); w.add (2, type); w.p.renderNow(); w.sync(); w.page().select (2, 0); pump (420); auto& card = w.page().cardForTests(); card.waveForTests().waitForTests(); pump (60); s.im = w.shot (w.ed->getLocalBounds().toFloat()); s.card = w.at (card); const bool film = card.animForTests().isVisible() && fxart::isLive (*w.chain (2).effects[0]); s.pic = film ? w.at (card.animForTests()) : R(); s.line = film ? R (s.pic.getX(), s.card.getY(), s.pic.getWidth(), 34) : R (440, 34).withCentre ({ s.card.getCentreX(), s.card.getY() + 17 }); s.names = namesOf (type);
    if (type == "Filter") { const auto& ty = ss::filters::types(); for (auto& x : ty) s.groups.addIfNotAlreadyThere (x.group); s.names.clear(); for (int i = 0; i < (int) ty.size(); ++i) if (ty[(size_t) i].group == s.groups[0]) s.names.add (ty[(size_t) i].name); }
    for (int i = 0; i < s.names.size(); ++i) s.real.push_back (i); if (type == "Convolve") { s.names = { "Room", "Spring", "Plate", "Metal", "Cabs", "Weird" }; s.real = { 1, 0, 2, 3, 4, 5 }; } if (type.startsWith ("Splitter")) s.chosen = 1; if (type == "Multiband") { const R b = w.at (card.bandsForTests()); s.line = R (440, 34).withCentre ({ b.getCentreX(), s.card.getY() + 17 }); }
    return s;
}
void pageWith (G& g, const FxShot& s, double at, int mode, double t, int before = -1, float in = 1.0f)
{
    g.setOpacity (1.0f); g.drawImageAt (s.im, 0, 0); g.setColour (ss::ui::page()); g.fillRect (R (s.card.getX() + 400, s.card.getY() - 1, 1440 - s.card.getX() - 400, 37)); put (g, "On", 1440 - 48, s.line.getCentreY(), body (15.0f, true), lit(), J::centredRight); if (s.type == "Reverb") put (g, "Freeze", 1440 - 88, s.line.getCentreY(), body (15.0f, true), W (.5f), J::centredRight);
    if (! s.pic.isEmpty()) { if (before >= 0 && in < 1) picture (g, s.pic, s.type, s.real[(size_t) before], t); G::ScopedSaveState k (g); g.beginTransparencyLayer (in); picture (g, s.pic, s.type, s.real[(size_t) mode], t); g.endTransparencyLayer(); } turning (g, s.line, s.names, at, lit(), false, 1);
}
void allModes()   // 1535
{
    Win w; w.e->showTab (2); std::vector<FxShot> v; for (auto* n : withModes) v.push_back (shotOf (w, n)); const double each = 1.5; film ("1535 every effect, all modes with pictures", 1440, 996 + 50, .62f, each * (double) v.size(), { .9, 2.4, 3.9, 5.4, 6.9, 8.4, 9.9, 11.4, 12.9, 14.4, 15.9, 17.4, 18.9, 20.4, 21.9, 23.4, 24.9 }, [=] (G& g, double t)
    {
        const int k = juce::jmin ((int) v.size() - 1, (int) (t / each)); const double q = t - k * each; const auto& s = v[(size_t) k]; pageWith (g, s, s.chosen, s.chosen, t); const auto l = listing (s.line, s.names.size(), s.groups.size() > 0); const float open = out (q, .04, .24); g.setColour (juce::Colours::black.withAlpha (.60f * open)); g.fillRect (R (0, 48, 1440, juce::jmax (0.0f, s.line.getY() - 52))); const int over = s.type.startsWith ("Splitter") ? 0 : juce::jmin (1 + (q > .85 ? 1 : 0), s.names.size() - 1); drawList (g, l, s.type, s.names, 0, s.chosen, over, t, q - .05, open, s.groups, 0, s.real); const R c = l.cell (over); mouse (g, { c.getCentreX() + l.k.pw * .5f - 6, c.getY() + l.k.ph + 8 }); say (g, 1535, s.type + "   " + S (s.type == "Filter" ? (int) ss::filters::types().size() : s.names.size()) + " modes");
    }, 128);
}
void smallWindow()   // 1536
{
    Win w; w.e->showTab (2); { auto& sp = static_cast<ss::SplitterEffect&> (w.add (2, "Splitter L/M/H")); sp.bandChains[2].effects.push_back (ss::createEffect ("Distortion")); sp.bandChains[0].effects.push_back (ss::createEffect ("Saturation")); } w.p.renderNow(); w.sync(); w.page().select (2, 0); pump (700); auto& card = w.page().cardForTests(); card.openPopForTests (2, 0); pump (900); auto* pop = card.popForTests(); if (pop == nullptr) { std::cout << "no window" << std::endl; return; } const auto im = w.shot (w.ed->getLocalBounds().toFloat()); const R pr = w.at (*pop), pic = w.at (pop->animForTests()); std::cout << "window " << pr.toString() << "  picture " << pic.toString() << std::endl; const C back = im.getPixelAt ((int) pr.getX() + 12, (int) pr.getCentreY()); const auto names = namesOf ("Distortion"); const R line = R (pic.getX(), pr.getY() + 9, pic.getWidth(), 34).reduced (28, 0); C own = im.getPixelAt ((int) pr.getX() + 24, (int) pr.getY() + 24); { float best = 0; for (int y = 0; y < 60; ++y) for (int x = 0; x < 120; ++x) { const auto c = im.getPixelAt ((int) pr.getX() + x, (int) pr.getY() + y); if (c.getSaturation() * c.getBrightness() > best) { best = c.getSaturation() * c.getBrightness(); own = c; } } }
    film ("1536 the small window in the Splitter", 1440, 996 + 50, .66f, 9.0, { .4, 1.9, 3.6, 5.6, 7.6 }, [=] (G& g, double t)
    {
        g.setOpacity (1.0f); g.drawImageAt (im, 0, 0); const int mode = t < 1.2 ? 0 : t < 5.4 ? 1 : 10; const double at = t < 5.4 ? out (t, 1.2, 1.54) : 10; g.setColour (back); g.fillRect (R (pr.getX() + 190, pr.getY() + 4, pr.getWidth() - 204, 44)); put (g, "On", pr.getX() + 196, line.getCentreY() + 1, body (15.0f, true), own);
        { const P c (pr.getRight() - 17, line.getCentreY()); g.setColour (W (.7f)); for (int k : { -1, 1 }) g.drawLine (c.x - 5, c.y - 5.0f * (float) k, c.x + 5, c.y + 5.0f * (float) k, 1.9f); } picture (g, pic, "Distortion", mode, t, 1, true, own); turning (g, line, names, at, own, false, 1);
        const float open = out (t, 2.6, 2.85) * (1 - ease (t, 5.4, 5.6)); const auto l = listing (line, names.size(), false); g.setColour (juce::Colours::black.withAlpha (.60f * open)); g.fillRect (R (0, 48, 1440, line.getY() - 54)); const int over = t > 3.2 && t < 4.1 ? 5 : t >= 4.4 ? 10 : -1; drawList (g, l, "Distortion", names, 0, mode, over, t, t - 2.62, open);
        auto on = [&] (int i) { const R c = l.cell (i); return P (c.getCentreX() + l.k.pw * .5f - 6, c.getY() + l.k.ph + 8); }; const P arrow (line.getRight() - 6, line.getCentreY() + 10), name (line.getCentreX() + 18, line.getCentreY() + 12); mouse (g, along ({ { 0, arrow }, { 1.5, arrow }, { 2.3, name }, { 2.8, name }, { 3.3, on (5) }, { 3.9, on (5) }, { 4.5, on (10) }, { 5.6, on (10) }, { 6.8, arrow }, { 9, arrow } }, t)); say (g, 1536, "The small window in the Splitter: the same top line, the same list");
    }, 56);
}
// 1530: a kick; a body with a small quiet piece in front, a gap, then it grows into its tail; both together. The same in Stitch and in Blend
void soundSign (G& g, P c, float k, int which, C ink, double t)
{
    const float pi2 = juce::MathConstants<float>::twoPi; std::vector<juce::Path> parts; auto part = [&] (float a, float b, auto high) { juce::Path p; const int n = juce::jmax (30, (int) (180 * (b - a))); for (int i = 0; i <= n; ++i) { const float u = a + (b - a) * (float) i / (float) n; const P z (c.x + k * (-23 + 46 * u), c.y - k * 12 * high ((float) i / (float) n)); i ? p.lineTo (z) : p.startNewSubPath (z); } parts.push_back (p); };
    auto kick = [&] (float turns, float fall, float size) { return [=] (float v) { return size * std::exp (-fall * v) * std::sin (pi2 * turns * std::pow (v, .74f)); }; }; auto grow = [&] (float turns) { return [=] (float v) { const float up = ease (v, -.05, .42); return (.16f + .72f * up) * (1 - .50f * ease (v, .55, 1.0)) * std::sin (pi2 * turns * v); }; };
    if (which == 0) part (0, 1, kick (4.6f, 3.6f, 1.0f)); if (which == 1) { part (0, .20f, kick (2.0f, 2.2f, .40f)); part (.29f, 1, grow (4.0f)); } if (which == 2) { part (0, .32f, kick (2.6f, 2.0f, 1.0f)); part (.36f, 1, grow (4.0f)); }
    const float at = (float) std::fmod (t / 1.9, 1.0) * 1.6f - .3f; juce::ColourGradient z (ink.withMultipliedAlpha (.55f), c.x - 23 * k, 0, ink.withMultipliedAlpha (.55f), c.x + 23 * k, 0, false); for (int i = 0; i <= 24; ++i) { const float u = (float) i / 24, l = std::exp (-std::pow ((u - at) / .17f, 2.0f)); z.addColour (u, ink.interpolatedWith (juce::Colours::white, .55f * l).withMultipliedAlpha (.62f + .38f * l)); } g.setGradientFill (z); for (auto& p : parts) g.strokePath (p, St (1.9f * k, St::curved, St::rounded));
    if (which == 2) { g.setColour (W (.9f)); g.fillRect (R (1.5f * k, 25 * k).withCentre ({ c.x + k * (-23 + 46 * .34f), c.y })); }
}
void signFilm()
{
    Win w; w.e->showTab (2); w.add (0, "Distortion"); w.add (0, "Saturation"); w.add (1, "Filter"); w.add (2, "Compressor"); w.add (2, "Reverb"); w.sync(); juce::Image im[2]; R name[2][3], crop; for (int m = 0; m < 2; ++m) { w.mode (m); w.e->showTab (2); w.page().select (2, 1); pump (500); for (int i = 0; i < 3; ++i) name[m][i] = w.at (w.page().nameForTests (i)); crop = R (0, name[m][0].getY() - 22, 1440, 176); im[m] = w.shot (crop); }
    const char* const role[2][3] { { "The hit", "The body", "After the stitch" }, { "The carrier", "The modulator", "After the blend" } }; const char* const word[2][3] { { "Sound A", "Sound B", "Combined Sound" }, { "Sound A", "Sound B", "Blended Sound" } }; const C own[] { menuLit (soundColours().a), menuLit (soundColours().b), lit() };
    film ("1530 titles with the new icons", 1440, 176 * 2 + 250 + 60, .70f, 5.7, { .5, 1.4 }, [=] (G& g, double t)
    {
        for (int i = 0; i < 3; ++i) soundSign (g, { 240 + 480.0f * (float) i, 118 }, 5.4f, i, own[i], t);
        for (int m = 0; m < 2; ++m) { G::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::translation (0, 240 + 180.0f * (float) m)); g.setOpacity (1.0f); g.drawImageAt (im[m], 0, 0); for (int i = 0; i < 3; ++i) { const R n = name[m][i].translated (0, -crop.getY()); g.setColour (ss::ui::page()); g.fillRect (R (n.getX() - 14, n.getY() - 4, 320, n.getHeight() + 8)); const auto f = light (25.0f); const float y = n.getCentreY(), x = n.getX() + 74, ww = wide (f, word[m][i]); soundSign (g, { n.getX() + 23, y }, 1.0f, i, own[i], t); put (g, word[m][i], x, y, f, own[i]); corners (g, R (ww + 24, 36).withCentre ({ x + ww * .5f, y }), own[i].withAlpha (.95f), 9, 2); put (g, role[m][i], x + ww + 26, y + 2, body (13.0f), W (.5f)); } }
        label (g, 34, 240 + 360 + 26, 1530, "The same icons in Stitch and in Blend (on top: large)");
    }, 64);
}
// 1531 to 1534: one big column, with Hide under it
struct Big { bool beside; int side; };
void footAt (G& g, R r, float x0, float x1, double from, double to, C own, float left, float right) { const float top = r.getBottom() - 54; { juce::ColourGradient z (juce::Colours::transparentBlack, 0, top - 24, juce::Colours::black.withAlpha (.95f), 0, top + 8, false); g.setGradientFill (z); g.fillRect (r.withTop (top - 24)); } const char* const head[] { "From", "To", "Length", "Samples" }; const S what[] { msOf (from), msOf (to), msOf (to - from), S (juce::roundToInt ((to - from) * 44.1)) }; const auto sm = body (13.0f), big = body (14.5f, true); float w[4], all = 0; for (int i = 0; i < 4; ++i) { w[i] = juce::jmax (i < 3 ? 56.0f : 46.0f, juce::jmax (wide (sm, head[i]), wide (big, what[i]))); all += w[i]; } const float total = all + 66; float x = juce::jlimit (juce::jmin (left, right - total), juce::jmax (left, right - total), .5f * (x0 + x1) - .5f * total); for (int i = 0; i < 4; ++i) { put (g, head[i], x, r.getBottom() - 36, sm, W (.5f)); put (g, what[i], x, r.getBottom() - 16, big, i == 2 ? own : W (.95f)); x += w[i] + 22; } }
void bigColumn (G& g, R box, Big b, float ch, C part, double t0, int over, double since, float roll)   // roll 1: open, 0: rolled up, only Show is left
{
    const float cw = box.getWidth(), shown = ch * (8 * roll + 1), a0 = out (t0, 0, .3), first = out (t0, 0, .38); G::ScopedSaveState keep (g); const R see = box.withHeight (shown * first + 2); { juce::ColourGradient z (juce::Colours::black.withAlpha (.0f), box.getX() - 14, 0, juce::Colours::black.withAlpha (.0f), box.getRight() + 14, 0, false); z.addColour (.14, juce::Colours::black.withAlpha (.86f * a0)); z.addColour (.86, juce::Colours::black.withAlpha (.86f * a0)); g.setGradientFill (z); g.fillRect (see.expanded (14, 0)); } g.reduceClipRegion (see.expanded (14, 0).toNearestInt()); g.addTransform (juce::AffineTransform::translation (0, -ch * 8 * (1 - roll) - ch * 9 * (1 - first)));
    const float sign = b.beside ? juce::jlimit (20.0f, 32.0f, ch * .74f) : juce::jlimit (15.0f, 28.0f, ch * .54f), fs = b.beside ? juce::jlimit (12.0f, 15.0f, ch * .36f) : juce::jlimit (10.5f, 13.5f, ch * .27f);
    for (int i = 0; i < 9; ++i)
    {
        const R c (box.getX(), box.getY() + ch * (float) i, cw, ch); const bool ov = i == over, can = i != 2, hide = i == 8; const float tot = sign + 1 + fs, y0 = c.getCentreY() - tot * .5f; const P at = b.beside ? P (c.getX() + 8 + sign * .5f, c.getCentreY()) : P (c.getCentreX(), y0 + sign * .5f); const C ink = W (can ? ov ? 1.0f : .86f : .30f); const S word = hide ? S (roll > .5f ? "Hide" : "Show") : S (tools[i]);
        if (hide) { const float s = sign / 20 * (ov ? 1.12f : 1.0f), f = 1 - 2 * (1 - roll); juce::Path p; p.startNewSubPath (at.x - 6 * s, at.y + 4 * s * f); p.lineTo (at.x, at.y - 2.4f * s * f); p.lineTo (at.x + 6 * s, at.y + 4 * s * f); g.setColour (part); g.strokePath (p, St (1.9f * s, St::curved, St::rounded)); juce::Path q; q.startNewSubPath (at.x - 6 * s, at.y - 7 * s * f); q.lineTo (at.x + 6 * s, at.y - 7 * s * f); g.setColour (ink); g.strokePath (q, St (1.7f * s, St::curved, St::rounded)); }
        else drawEditSign (g, i, at, sign * (ov ? 1.10f : 1.0f), ink, part.withAlpha (can ? .95f : .36f), ov ? (float) juce::jlimit (0.0, 1.0, (since - .05) / .45) : 1.0f);
        if (b.beside) put (g, word, c.getX() + sign + 20, c.getCentreY(), body (fs, true), W (can ? ov ? 1.0f : .82f : .30f)); else put (g, word, c.getCentreX(), y0 + sign + 1 + fs * .5f + 1, body (fs, true), W (can ? ov ? 1.0f : .82f : .30f), J::centred);
    }
}
Scene toolScene (int no, Big b, const S& says)
{
    auto w = std::make_shared<Win>(); w->e->showTab (0); w->e->syncForTests(); pump (300); std::array<WaveView*, 3> v { &w->e->soundWaveForTests (0), &w->e->soundWaveForTests (1), &w->e->combinedWaveForTests() }; const double sr = 44100; v[0]->setView (.030 * sr, .100 * sr); v[1]->setView (.0, .125 * sr); v[2]->setView (0, .42 * sr); v[0]->setSelection (.067 * sr, .0885 * sr); v[1]->setSelection (.052 * sr, .097 * sr); v[2]->setSelection (.150 * sr, .260 * sr); for (auto* x : v) x->editBarForTests().setVisible (false); pump (60); for (auto* x : v) x->editBarForTests().setVisible (false); const auto im = w->shot (w->ed->getLocalBounds().toFloat()); std::array<R, 3> rs; for (int k = 0; k < 3; ++k) rs[(size_t) k] = w->at (*v[(size_t) k]).withTrimmedBottom (28.0f);
    return { 8.4, [=] (G& g, double t)
    {
        const C own[] { menuLit (soundColours().a), menuLit (soundColours().b), lit() }; const double sel[3][2] { { .067, .0885 }, { .052, .097 }, { .150, .260 } }, view[3][2] { { .030, .100 }, { 0, .125 }, { 0, .42 } }; g.setOpacity (1.0f); g.drawImageAt (im, 0, 0); const float roll = 1 - ease (t, 3.7, 4.15) + ease (t, 6.2, 6.65);
        const double stop[] { .9, 1.6, 2.3, 3.1, 4.0 }; const int which[] { 0, 1, 3, 8 }; int over = -1; double since = 0; for (int i = 0; i < 4; ++i) if (t >= stop[i] && t < stop[i + 1]) { over = which[i]; since = t - stop[i]; } if (t > 5.8 && t < 6.7) over = 8; std::vector<Way> way { { 0, { 700, 560 } } };
        for (int k = 0; k < 3; ++k)
        {
            const R r = rs[(size_t) k]; auto X = [&] (double s) { return r.getX() + r.getWidth() * (float) ((s - view[k][0]) / (view[k][1] - view[k][0])); }; const float x0 = X (sel[k][0]), x1 = X (sel[k][1]), ch = juce::jmin (52.0f, (r.getHeight() - 14) / 9), cw = b.beside ? 126.0f : 78.0f; float x = b.side == 0 ? r.getX() + 6 : b.side < 0 ? x0 - 10 - cw : x1 + 10; if (b.side < 0 && x < r.getX() + 2) x = x1 + 10; if (b.side > 0 && x + cw > r.getRight() - 2) x = x0 - 10 - cw; const R box (x, r.getY() + 7, cw, ch * 9);
            const bool left = x < x0; const float gone = 1 - roll; footAt (g, r, x0, x1, sel[k][0] * 1000, sel[k][1] * 1000, own[k], left ? juce::jmin (box.getRight() + 14, x0 + 8) - gone * 200 : r.getX() + 12, left ? r.getRight() - 12 : box.getX() - 14 + gone * 200); bigColumn (g, box, b, ch, own[k], t < .15 ? 0 : t - .15, k == 0 ? over : -1, since, roll);
            if (k == 0) { auto at = [&] (int i) { return P (box.getX() + (b.beside ? cw - 16 : cw * .84f), box.getY() + ch * ((float) i + .82f)); }; for (int i = 0; i < 4; ++i) { way.push_back ({ stop[i], at (which[i]) }); way.push_back ({ stop[i] + (i == 3 ? .7 : .45), at (which[i]) }); } way.push_back ({ 4.8, { box.getRight() + 120, r.getCentreY() + 40 } }); way.push_back ({ 5.4, { box.getRight() + 120, r.getCentreY() + 40 } }); way.push_back ({ 6.0, at (0) }); way.push_back ({ 6.6, at (0) }); way.push_back ({ 8.0, { 700, 560 } }); way.push_back ({ 9, { 700, 560 } }); }
        }
        mouse (g, along (way, t)); say (g, no, says); juce::ignoreUnused (w);
    } };
}

// ======== everything he said yes to, in one film ========
void approvedTop()   // 1510 and 1514
{
    Win w; w.e->showTab (2); const auto s = shotOf (w, "Distortion"); film ("1510 1514", 1440, 996 + 50, .62f, 9.4, { 1 }, [=] (G& g, double t)
    {
        const int mode = t < 1.0 ? 0 : t < 2.0 ? 1 : t < 7.0 ? 2 : 10, before = mode == 10 ? 2 : juce::jmax (0, mode - 1); const double from = mode == 0 ? -1 : mode == 1 ? 1.0 : mode == 2 ? 2.0 : 7.0, at = mode == 10 ? 10 : before + (mode > 0 ? out (t, from, from + .34) : 0); pageWith (g, s, at, mode, t, before, out (t, from, from + .22)); const auto l = listing (s.line, s.names.size(), false); const float open = out (t, 3.4, 3.65) * (1 - ease (t, 7.0, 7.2));
        g.setColour (juce::Colours::black.withAlpha (.60f * open)); g.fillRect (R (0, 48, 1440, s.line.getY() - 52)); const int over = t > 4.0 && t < 4.9 ? 5 : t >= 5.0 && t < 5.9 ? 6 : t >= 6.1 ? 10 : -1; drawList (g, l, "Distortion", s.names, 0, mode, over, t, t - 3.42, open); auto on = [&] (int i) { const R c = l.cell (i); return P (c.getCentreX() + l.k.pw * .5f - 6, c.getY() + l.k.ph + 8); }; const P arrow (s.line.getRight() - 6, s.line.getCentreY() + 10), name (s.line.getCentreX() + 20, s.line.getCentreY() + 12);
        mouse (g, along ({ { 0, arrow }, { 2.4, arrow }, { 3.2, name }, { 3.6, name }, { 4.1, on (5) }, { 4.7, on (5) }, { 5.1, on (6) }, { 5.7, on (6) }, { 6.2, on (10) }, { 7.3, on (10) }, { 8.8, arrow }, { 10, arrow } }, t)); if (t < 2.8 || t > 7.6) say (g, 1510, "The modes on the top line, over the picture"); else say (g, 1514, "A click on the name: all modes with their pictures");
    });
}
void approvedChooser()   // 1527
{
    Win w; w.mode (1); w.e->setSimpleForTests (false); w.e->showTab (1); w.e->syncForTests(); pump (500); std::vector<AdvancedStrip*> all; every<AdvancedStrip> (*w.e, all); AdvancedStrip* s = nullptr; for (auto* a : all) if (a->isShowing()) s = a; if (s == nullptr) s = all.back(); const R at = w.at (*s); juce::Image im[3]; for (int i = 0; i < 3; ++i) { s->choose (i); s->settleForTests(); pump (700); im[i] = w.shot (w.ed->getLocalBounds().toFloat()); }
    const char* const word[] { "Sound A", "Sound B", "Blended" }; const C own[] { menuLit (soundColours().a), menuLit (soundColours().b), lit() }; film ("1527", 1440, 996 + 50, .62f, 5.7, { 1 }, [=] (G& g, double t)
    {
        const int k = juce::jmin (2, (int) (t / 1.9)), before = (k + 2) % 3; const float q = out (t - 1.9 * k, 0, .36); G::ScopedSaveState whole (g); const float fit = 996.0f / (float) im[0].getHeight(); g.addTransform (juce::AffineTransform::scale (fit).translated (1440 * (1 - fit) * .5f, 0)); g.setOpacity (1.0f); g.drawImageAt (im[before], 0, 0); g.setOpacity (q); g.drawImageAt (im[k], 0, 0); g.setOpacity (1.0f); g.setColour (ss::ui::page()); g.fillRect (R (0, at.getY(), at.getX() + 196, at.getHeight())); const float x = at.getX() + 34; R box[3]; float sa[3], ma[3], sb[3], mb[3]; auto lay = [&] (int c, float* sz, float* md) { float y = at.getY() + 1; for (int i = 0; i < 3; ++i) { sz[i] = i == c ? 34.0f : 22.0f; const float hh = i == c ? 54.0f : 38.0f; md[i] = y + hh * .5f; y += hh; } }; lay (before, sa, ma); lay (k, sb, mb);
        for (int i = 0; i < 3; ++i) { const float sz = sa[i] + (sb[i] - sa[i]) * q, md = ma[i] + (mb[i] - ma[i]) * q; const auto f = light (sz); const float ww = wide (f, word[i]); box[i] = R (ww + 26, sz * 1.36f + 4).withCentre ({ x + ww * .5f, md }); put (g, word[i], x, md, f, W (.5f).interpolatedWith (own[i], i == k ? q : i == before ? 1 - q : 0.0f)); } corners (g, mix (box[before], box[k], q), own[before].interpolatedWith (own[k], q), 9, 2);
        const int next = (k + 1) % 3; auto tip = [&] (int i) { return P (x + wide (light (sb[i]), word[i]) + 24, mb[i] + 6); }; mouse (g, tip (k) + (tip (next) - tip (k)) * ease (t - 1.9 * k, 1.0, 1.7)); g.addTransform (juce::AffineTransform::scale (fit).translated (1440 * (1 - fit) * .5f, 0).inverted()); say (g, 1527, "The chosen one large, the corner box slides to it");
    });
}
void approvedSettings()   // 1529
{
    const auto im = juce::ImageFileFormat::loadFrom (juce::File ("/home/claude/designer2/Pages/13 Settings.png")); std::vector<R> v; for (const auto& l : juce::StringArray::fromLines (juce::File ("/tmp/m17/bx12.txt").loadFileAsString())) { const auto q = juce::StringArray::fromTokens (l, " ", ""); if (q.size() == 4) v.push_back ({ q[0].getFloatValue(), q[1].getFloatValue(), q[2].getFloatValue(), q[3].getFloatValue() }); }
    film ("1529", 1440, 996 + 50, .62f, 3.6, { 1 }, [=] (G& g, double t) { g.setOpacity (1.0f); g.drawImage (im, R (0, 0, 1440, 996)); for (size_t i = 0; i < v.size(); ++i) { const float a = out (t, .15 + .03 * (double) i, .5 + .03 * (double) i); corners (g, v[i].expanded (6 * (1 - a)), lit().withAlpha (a), 6, 2); } mouse (g, { 1290, 900 }); say (g, 1529, "Settings: the corner box round every chosen word"); });
}
void approvedFilm()
{
    const int Wd = (int) (1440 * .62f) / 2 * 2, Hd = (int) (1046 * .62f) / 2 * 2; const auto f = dir.getChildFile ("Approved so far.gif"); f.deleteFile(); joint = popen (("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s " + std::to_string (Wd) + "x" + std::to_string (Hd) + " -r 50/3 -i - -filter_complex \"[0:v]split[a][b];[a]palettegen=max_colors=192:stats_mode=full[p];[b][p]paletteuse=dither=none:diff_mode=rectangle\" -loop 0 \"" + f.getFullPathName().toStdString() + "\"").c_str(), "w"); approvedTop(); presetFilm (1); approvedChooser(); approvedSettings(); pclose (joint); joint = nullptr; std::cout << jointSecs << " s, " << f.getSize() / 1000 << " kB" << std::endl;
}
}
#ifdef V16_ALONE
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; nightMode() = true; dir = juce::File (argv[1]); dir.createDirectory(); const S what (argc > 2 ? argv[2] : ""); stillsOnly = argc > 3; auto on = [&] (const char* n) { return what == "all" || what.contains (n); };
    if (on ("modes")) modesFilm(); if (on ("list")) listFilm(); if (on ("menu")) menuFilm(); if (on ("presets")) presetFilm(); if (on ("titles")) titleFilm(); if (on ("chooser")) chooserFilm();
    if (on ("tools")) { toolsFilm (1515, { 1, -1 }, "One column on the left"); toolsFilm (1516, { 2, -1 }, "Two columns on the left, larger icons"); toolsFilm (1517, { 1, 1 }, "One column on the right"); toolsFilm (1518, { 1, 0 }, "Always at the left edge of the window"); }
    if (what.contains ("signs")) signFilm(); if (what.contains ("every")) allModes(); if (what.contains ("window")) smallWindow(); if (what.contains ("approved")) approvedFilm();
    if (what.contains ("column")) { struct T { int no; Big b; const char* says; }; for (const auto& x : { T { 1531, { false, -1 }, "One big column on the left, with Hide and Show" }, T { 1532, { true, -1 }, "The same, the names beside larger icons" }, T { 1533, { false, 1 }, "One big column on the right, with Hide and Show" }, T { 1534, { false, 0 }, "At the left edge of the window, with Hide and Show" } }) { const auto sc = toolScene (x.no, x.b, x.says); film (S (x.no) + " " + S (x.says).replaceCharacters (",", " "), 1440, 1046, .66f, sc.secs, { 1.2, 2.6, 3.92, 5.0 }, sc.draw, 64); } }
    return 0;
}
#endif
