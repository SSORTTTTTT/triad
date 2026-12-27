#pragma once
// Mock-ups for v26, part one: the tools, the settings, the plug-in search, the menu of shapes.
#include "../Source/PluginEditor.h"
#include "../Source/SoundPicture.h"
#include "../Source/Stitch/StitchBridge.h"
#include "../Source/Stitch/StitchFace.h"
#include "../SoundStitch/Source/SignPen.h"
#include <cstdio>
#include <functional>
#include <iostream>
namespace mock26
{
using G = juce::Graphics; using R = juce::Rectangle<float>; using P = juce::Point<float>; using S = juce::String; using C = juce::Colour; using J = juce::Justification;
inline C W (float a) { return stitch::paper().withAlpha (a); }
inline C violet() { return stitch::accent(); }
inline float cl (float v, float a = 0, float b = 1) { return juce::jlimit (a, b, v); }
inline C hsv (double h, double s, double v) { return C::fromHSV ((float) h, (float) s, (float) v, 1.0f); }
inline float ease (float v) { v = cl (v); return v * v * (3 - 2 * v); }
inline float textWidth (const S& t, const juce::Font& f) { return juce::GlyphArrangement::getStringWidth (f, t); }
// a word: x is its left edge, its middle or its right edge, y its middle. Returns where it ends
inline float say (G& g, const S& t, float x, float y, float size, C c, J just = J::centredLeft, bool thin = false)
{
    const auto f = thin ? stitch::light (size) : stitch::body (size, true); const float w = textWidth (t, f) + 2.0f; g.setFont (f); g.setColour (c);
    const float left = just.testFlags (J::horizontallyCentred) ? x - w * 0.5f : just.testFlags (J::right) ? x - w : x; g.drawText (t, R (left, y - size, w + 4, size * 2), J::centredLeft, false); return left + w;
}
inline void pointer (G& g, P p)
{
    juce::Path a; a.startNewSubPath (p); for (P q : { P (0, 17), P (4.2f, 13.2f), P (7, 19.5f), P (9.6f, 18.4f), P (6.8f, 12.2f), P (12.2f, 12.2f) }) a.lineTo (p + q); a.closeSubPath(); g.setColour (juce::Colours::white); g.fillPath (a); g.setColour (juce::Colours::black); g.strokePath (a, juce::PathStrokeType (1.1f));
}
inline void png (const juce::Image& im, const juce::File& f) { f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); std::cout << "  " << f.getFileName() << " " << im.getWidth() << "x" << im.getHeight() << std::endl; }
inline void still (const juce::File& dir, const S& name, int w, int h, std::function<void (G&)> draw, float scale = 2.0f)
{
    juce::Image im (juce::Image::RGB, (int) (w * scale), (int) (h * scale), true); { G g (im); g.addTransform (juce::AffineTransform::scale (scale)); g.fillAll (stitch::page()); draw (g); } png (im, dir.getChildFile (name + ".png"));
}
inline void film (const juce::File& dir, const S& name, int w, int h, double seconds, std::function<void (G&, double)> draw, float scale = 1.5f, int fps = 30)
{
    dir.createDirectory(); const auto out = dir.getChildFile (name + ".mp4"); const int pw = (int) (w * scale) / 2 * 2, ph = (int) (h * scale) / 2 * 2;
    const S command = "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s " + S (pw) + "x" + S (ph) + " -r " + S (fps) + " -i - -c:v libx264 -preset medium -crf 17 -pix_fmt yuv420p -movflags +faststart \"" + out.getFullPathName() + "\"";
    auto* pipe = popen (command.toRawUTF8(), "w"); if (pipe == nullptr) return; std::vector<unsigned char> row ((size_t) (pw * ph * 3)); const int n = (int) (seconds * fps); juce::Image im (juce::Image::RGB, pw, ph, true);
    for (int i = 0; i < n; ++i)
    {
        { G g (im); g.addTransform (juce::AffineTransform::scale (scale)); g.fillAll (stitch::page()); draw (g, (double) i / fps); }
        const juce::Image::BitmapData d (im, juce::Image::BitmapData::readOnly); size_t k = 0; for (int y = 0; y < ph; ++y) for (int x = 0; x < pw; ++x) { const auto* q = d.getPixelPointer (x, y); row[k++] = q[juce::PixelRGB::indexR]; row[k++] = q[juce::PixelRGB::indexG]; row[k++] = q[juce::PixelRGB::indexB]; }
        std::fwrite (row.data(), 1, row.size(), pipe);
    }
    pclose (pipe); std::cout << "  " << out.getFileName() << " " << n << " frames, " << out.getSize() / 1024 << " KB" << std::endl;
}
// ---- a sound for the small pictures: how loud it is at u (0: 20 Hz, 1: 20 kHz) --------------------------------------------------
inline float sound (float u, double t)
{
    const double beat = std::fmod (t * 2.0, 1.0), kick = std::exp (-beat * 5.0), hat = std::exp (-std::fmod (t * 4.0 + 0.5, 1.0) * 6.0); double v = 0.36 + 0.12 * std::sin (u * 9.0 + 0.7) - 0.22 * u;
    v += (0.34 * kick + 0.10) * std::exp (-std::pow ((u - 0.155) / 0.045, 2.0)) + 0.24 * std::exp (-std::pow ((u - 0.27) / 0.03, 2.0)) * (0.7 + 0.3 * std::sin (t * 3.0)) + 0.18 * hat * std::exp (-std::pow ((u - 0.86) / 0.11, 2.0));
    for (int k = 1; k < 11; ++k) { const double at = 0.30 + std::log2 ((double) k) * 0.1003; v += (0.20 / std::sqrt ((double) k)) * std::exp (-std::pow ((u - at) / 0.0075, 2.0)) * (0.75 + 0.25 * std::sin (t * 2.1 + k * 1.7)); }
    v += 0.035 * std::sin (u * 311.0 + t * 7.0) + 0.028 * std::sin (u * 523.0 - t * 9.0) + 0.02 * std::sin (u * 977.0 + t * 5.0); return cl ((float) v * 0.93f, 0.0f, 0.98f);
}
inline float tallOf (float v) { return triad::ui::eased (1.6f * v - 0.05f); }
// how much of the sound at u a band takes (three bands, or one of ten)
inline float share (float u, float lo, float hi) { const float w = 0.028f; return (lo <= 0.0f ? 1.0f : 1.0f / (1.0f + std::exp (-(u - lo) / w * 1.6f))) * (hi >= 1.0f ? 1.0f : 1.0f / (1.0f + std::exp ((u - hi) / w * 1.6f))); }
inline void bandsPicture (G& g, R r, double t, bool tall, std::vector<float> cuts, bool lines = true, float strength = 1.0f)
{
    G::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (r, 12.0f); g.reduceClipRegion (clip); g.setColour (stitch::display()); g.fillRect (r); const float base = r.getBottom() - 1.0f, H = r.getHeight() - 16.0f; const int nb = (int) cuts.size() + 1, n = 420;
    if (lines) { g.setColour (W (0.05f)); for (float u : { 0.1326f, 0.2330f, 0.3333f, 0.4660f, 0.5663f, 0.6667f, 0.7993f, 0.8997f }) g.fillRect (r.getX() + u * r.getWidth(), r.getY(), 1.0f, r.getHeight()); }
    for (int pass = 0; pass < 2; ++pass) for (int b = 0; b < nb; ++b)
    {
        const float lo = b == 0 ? 0.0f : cuts[(size_t) b - 1], hi = b == nb - 1 ? 1.0f : cuts[(size_t) b]; const auto c = triad::ui::bandColour (b).withMultipliedAlpha (strength); juce::Path fill, line; fill.startNewSubPath (r.getX(), base); bool down = false;
        for (int i = 0; i <= n; ++i)
        {
            const float u = (float) i / n, s = share (u, lo, hi); float y;
            if (pass == 0) y = base - cl (1.0f + std::log10 (s + 1.0e-5f) * 20.0f / 42.0f) * H * 0.98f; else { const float v = sound (u, t); y = base - (tall ? tallOf (v) : v) * std::pow (s, 0.35f) * H * 0.93f; }
            const float x = r.getX() + u * r.getWidth(); fill.lineTo (x, y); if (pass == 0 || s > 0.06f) { if (down) line.lineTo (x, y); else line.startNewSubPath (x, y); down = true; } else down = false;
        }
        fill.lineTo (r.getRight(), base); fill.closeSubPath();
        if (pass == 0) { g.setColour (c.withMultipliedAlpha (0.10f)); g.fillPath (fill); g.setColour (c.withMultipliedAlpha (0.45f)); g.strokePath (line, juce::PathStrokeType (1.1f)); }
        else { g.setGradientFill (juce::ColourGradient (c.brighter (0.15f).withMultipliedAlpha (0.62f), 0, base - H, c.brighter (0.15f).withMultipliedAlpha (0.14f), 0, base, false)); g.fillPath (fill); g.setColour (c.brighter (0.2f)); g.strokePath (line, juce::PathStrokeType (1.25f)); }
    }
}
// ---- the settings ---------------------------------------------------------------------------------------------------------------
struct Settings
{
    juce::Image window; int page = 0, chosen = 1, rest = 6; bool tall = false; P mouse { -99, -99 }; 
    static constexpr float bx = 40, by = 56, bw = 920, bh = 626, x0 = 90, w = 820;
    R tab (int i) const { static const char* n[] { "Bands", "Additional colours", "More settings" }; float x = x0 + 136; for (int k = 0; k < i; ++k) x += textWidth (n[k], stitch::body (15.0f, true)) + 30; return { x - 8, by + 26, textWidth (n[i], stitch::body (15.0f, true)) + 16, 30 }; }
    R block (int i) const { const int n = page == 0 ? 10 : page == 1 ? 9 : 2; const float gap = page == 2 ? 20.0f : 9.0f, ww = (w - gap * (float) (n - 1)) / (float) n; return { x0 + (ww + gap) * (float) i, by + 82, ww, page == 2 ? 148.0f : 112.0f }; }
    void option (G& g, float x, float y, const S& name, const juce::StringArray& words, int on) const { say (g, name, x, y, 12.0f, W (0.42f)); float at = x; for (int i = 0; i < words.size(); ++i) { const float ww = textWidth (words[i], stitch::body (14.0f, true)); const bool over = R (at - 6, y + 8, ww + 12, 26).contains (mouse); at = say (g, words[i], at, y + 21, 14.0f, i == on ? violet().brighter (0.15f) : W (over ? 0.95f : 0.62f)) + 18.0f; } }
    void stepper (G& g, float x, float y, const S& name, const S& value, float ww) const { say (g, name, x, y, 12.0f, W (0.42f)); const auto arrow = [&] (float ax, float d) { juce::Path p; p.startNewSubPath (ax - d * 2.5f, y + 16); p.lineTo (ax + d * 2.5f, y + 21); p.lineTo (ax - d * 2.5f, y + 26); g.setColour (W (0.6f)); g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }; arrow (x + 4, -1); arrow (x + ww - 4, 1); say (g, value, x + ww * 0.5f, y + 21, 14.0f, W (0.95f), J::centred); }
    void slider (G& g, float x, float y, float ww, const S& name, const juce::ColourGradient& c, float v) const
    {
        say (g, name, x, y - 21, 12.0f, W (0.42f)); const float cx = x + ww * v; auto part = [&] (float a, float b) { if (b - a > 2) { auto k = c; k.point1 = { x, y }; k.point2 = { x + ww, y }; g.setGradientFill (k); g.fillRoundedRectangle (a, y - 1.5f, b - a, 3.0f, 1.5f); } }; part (x, cx - 15); part (cx + 15, x + ww); stitch::drawFaderCap (g, { cx, y }, 1.0f, 0.0f);
    }
    void paint (G& g, double t) const
    {
        g.drawImage (window, R (0, 0, 1000, 700)); g.setColour (juce::Colours::black.withAlpha (0.74f)); g.fillRect (0, 0, 1000, 700); const R b (bx, by, bw, bh); g.setColour (juce::Colours::black); g.fillRoundedRectangle (b, 18.0f);
        say (g, "Settings", x0, by + 41, 27.0f, W (0.95f), J::centredLeft, true); static const char* tabs[] { "Bands", "Additional colours", "More settings" }; for (int i = 0; i < 3; ++i) say (g, tabs[i], tab (i).getX() + 8, by + 43, 15.0f, i == page ? violet().brighter (0.15f) : W (tab (i).contains (mouse) ? 0.95f : 0.6f)); say (g, "Done", x0 + w, by + 41, 15.0f, violet().brighter (0.15f), J::centredRight);
        if (page < 2)
        {
            static const char* roles[] { "Background", "Panels", "Buttons", "Displays", "Grid lines", "Text", "Accent", "Time line", "Volume line" }; const int n = page == 0 ? 10 : 9, now = page == 0 ? chosen : rest; const C cur = page == 0 ? triad::ui::bandColour (now) : violet();
            for (int i = 0; i < n; ++i)
            {
                const auto r = block (i); const bool on = i == now, over = r.withBottom (r.getBottom() + 26).contains (mouse); { G::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (r, 12.0f); g.reduceClipRegion (clip); if (page == 0) band (g, r, i, on, over, t); else role (g, r, i, on, over, t); }
                say (g, page == 0 ? S (i + 1) : S (roles[i]), r.getCentreX(), r.getBottom() + 17, page == 0 ? 14.0f : 12.5f, page == 0 ? (on ? triad::ui::bandColour (i).brighter (0.25f) : W (over ? 0.95f : 0.5f)) : W (on ? 0.95f : over ? 0.95f : 0.5f), J::centred);
            }
            const float sy = by + 268; juce::ColourGradient hue; hue.addColour (0, hsv (0, 0.7, 0.9)); for (int k = 1; k < 12; ++k) hue.addColour (k / 12.0, hsv (k / 12.0, 0.7, 0.9)); hue.addColour (1, hsv (1, 0.7, 0.9)); float h, s, v; cur.getHSB (h, s, v);
            slider (g, x0, sy, 254, "Colour", hue, h); slider (g, x0 + 283, sy, 254, "Strength", juce::ColourGradient (hsv (h, 0, v), 0, 0, hsv (h, 1, v), 1, 0, false), s); slider (g, x0 + 566, sy, 254, "Brightness", juce::ColourGradient (juce::Colours::black, 0, 0, hsv (h, s, 1), 1, 0, false), v); say (g, "#" + cur.toDisplayString (false), x0 + w, sy - 21, 12.5f, W (0.6f), J::centredRight);
            const float py = by + 314; float x = x0; for (const char* q : { "Triad", "Neon", "Ice", "Ember", "SSORT 1", "SSORT 3" }) x = say (g, q, x, py, 14.0f, S (q) == "Triad" ? violet().brighter (0.15f) : W (0.6f)) + 20; float e = x0 + w; for (const char* q : { "Save as preset", "Make legible", "Randomize" }) { say (g, q, e, py, 14.0f, W (0.88f), J::centredRight); e -= textWidth (q, stitch::body (14.0f, true)) + 24; }
            g.setColour (W (0.09f)); g.fillRect (x0, by + 342.0f, w, 1.0f); const float y = by + 374, dy = 58, c2 = x0 + 283, c3 = x0 + 566;
            stepper (g, x0, y, "Window", "100 %", 118); option (g, x0, y + dy, "Opens with", { "Init", "My settings" }, 0); stepper (g, x0, y + dy * 2, "New LFOs last", "1 bar", 118); stepper (g, x0, y + dy * 3, "Their grid", "1/16", 118);
            option (g, c2, y, "Waveforms", { "Tall", "Short" }, tall ? 0 : 1); option (g, c2, y + dy, "Behind an LFO", { "Nothing", "Waveform", "Spectrum" }, 2); option (g, c2, y + dy * 2, "When a sound starts it", { "Nothing", "Waveform", "Spectrum" }, 1); option (g, c2, y + dy * 3, "Bands that move light up", { "On", "Off" }, 0);
            option (g, c3, y, "Behind Triad Time", { "Nothing", "Waveform", "Spectrum" }, 1); option (g, c3, y + dy, "Pitch on Time's lines", { "Off", "While dragging", "Always" }, 1); option (g, c3, y + dy * 2, "Plug-ins", { "Favorites", "A to Z", "Company" }, 0); say (g, "Presets", c3, y + dy * 3, 12.0f, W (0.42f)); say (g, "Triad / Presets", c3, y + dy * 3 + 21, 14.0f, W (0.95f)); say (g, "Change", x0 + w, y + dy * 3 + 21, 14.0f, W (0.62f), J::centredRight);
            return;
        }
        for (int i = 0; i < 2; ++i) { const auto r = block (i); const bool on = (i == 0) == tall, over = r.withBottom (r.getBottom() + 26).contains (mouse); bandsPicture (g, r, t, i == 0, { 0.366f, 0.70f }, true, on ? 1.0f : over ? 0.85f : 0.5f); say (g, i == 0 ? "Tall" : "Short", r.getCentreX(), r.getBottom() + 17, 14.0f, on ? violet().brighter (0.15f) : W (over ? 0.95f : 0.5f), J::centred); }
        const float sy = by + 306; const juce::ColourGradient quiet (W (0.15f), 0, 0, violet(), 1, 0, false); slider (g, x0, sy, 254, "Grid lines", quiet, 0.5f); slider (g, x0 + 283, sy, 254, "Sound behind the grid", quiet, 0.62f); slider (g, x0 + 566, sy, 254, "How fast it falls", quiet, 0.45f);
        g.setColour (W (0.09f)); g.fillRect (x0, by + 342.0f, w, 1.0f); const float y = by + 374, dy = 58, c2 = x0 + 283, c3 = x0 + 566;
        option (g, x0, y, "New plug-ins", { "Look when Triad opens", "By hand" }, 0); say (g, "The list", x0, y + dy, 12.0f, W (0.42f)); say (g, "Rescan everything", say (g, "Look for new", x0, y + dy + 21, 14.0f, W (0.62f)) + 18, y + dy + 21, 14.0f, W (0.62f)); option (g, x0, y + dy * 2, "Favorites in types", { "On", "Off" }, 0); option (g, x0, y + dy * 3, "Hints", { "On", "Off" }, 0);
        say (g, "Folders with plug-ins", c2, y, 12.0f, W (0.42f)); say (g, "VST3", c2, y + 21, 14.0f, W (0.95f)); say (g, "Audio Units", c2, y + 46, 14.0f, W (0.95f)); say (g, "Add a folder", c2, y + 71, 14.0f, W (0.62f)); option (g, c2, y + dy * 2, "Pictures a second", { "60", "120" }, 1); 
        option (g, c3, y, "A shape I check", { "Is saved", "Only teaches the dice" }, 0); say (g, "All settings", c3, y + dy, 12.0f, W (0.42f)); say (g, "Back to how they came", c3, y + dy + 21, 14.0f, W (0.62f)); say (g, "This Triad", c3, y + dy * 2, 12.0f, W (0.42f)); say (g, "0.26.0", c3, y + dy * 2 + 21, 14.0f, W (0.95f));
    }
    // ten windows onto one sound, from the lowest band to the highest
    static void band (G& g, R r, int i, bool on, bool over, double t)
    {
        const auto c = triad::ui::bandColour (i); g.setColour (stitch::display()); g.fillRect (r); if (on) { g.setColour (c.withAlpha (0.11f)); g.fillRect (r); } const float base = r.getBottom() - 10, H = r.getHeight() - 26; juce::Path hump, fill, line; const int n = 110; hump.startNewSubPath (r.getX(), base); fill.startNewSubPath (r.getX(), base);
        for (int k = 0; k <= n; ++k) { const float q = (float) k / n, u = 0.08f + 0.86f * ((float) i + q) / 10.0f, s = 1.0f / ((1 + std::exp (-(q - 0.13f) * 24)) * (1 + std::exp ((q - 0.87f) * 24))); const float x = r.getX() + q * r.getWidth(); hump.lineTo (x, base - H * cl (1 + std::log10 (s + 1e-5f) * 20 / 42)); const P z (x, base - H * 0.9f * cl (sound (u, t) * 1.25f + 0.05f) * std::pow (s, 0.5f)); fill.lineTo (z); if (k) line.lineTo (z); else line.startNewSubPath (z); }
        hump.lineTo (r.getRight(), base); fill.lineTo (r.getRight(), base); fill.closeSubPath(); const float a = on ? 1.0f : over ? 0.95f : 0.72f; g.setColour (c.withAlpha (0.10f * a)); g.fillPath (hump); g.setColour (c.withAlpha (0.35f * a)); g.strokePath (hump, juce::PathStrokeType (1.0f)); g.setGradientFill (juce::ColourGradient (c.withAlpha (0.55f * a), 0, base - H, c.withAlpha (0.12f * a), 0, base, false)); g.fillPath (fill); g.setColour ((on ? c.brighter (0.3f) : c).withAlpha (a)); g.strokePath (line, juce::PathStrokeType (1.3f));
    }
    static void role (G& g, R r, int i, bool on, bool over, double t)
    {
        const auto m = r.getCentre(); g.setColour (i == 0 ? stitch::page() : i == 3 || i == 4 || i > 6 ? stitch::display() : C (0xff0b0b0e)); g.fillRect (r); if (on || over) { g.setColour (W (on ? 0.05f : 0.03f)); g.fillRect (r); }
        auto wave = [&] (float y, C c, float h, float ww = 1.3f) { juce::Path p; for (int k = 0; k <= 60; ++k) { const float u = k / 60.0f; const P z (r.getX() + 12 + u * (r.getWidth() - 24), y - h * std::exp (-u * 1.5f) * std::sin (u * 24.0f)); if (k) p.lineTo (z); else p.startNewSubPath (z); } g.setColour (c); g.strokePath (p, juce::PathStrokeType (ww)); };
        if (i == 0) for (int k = 0; k < 3; ++k) wave (r.getY() + 28 + 28.0f * (float) k, triad::ui::bandColour (k), 11);
        if (i == 1) { const R q = R (r.getWidth() - 26, 66).withCentre (m); g.setColour (juce::Colours::black); g.fillRoundedRectangle (q, 8); for (int k = 0; k < 3; ++k) { g.setColour (k == 1 ? violet() : W (0.8f)); g.fillRoundedRectangle (q.getX() + 10, q.getY() + 15 + 16.0f * (float) k, k == 1 ? 36.0f : 28.0f, 4, 2); } }
        if (i == 2) { stitch::drawKnob (g, { m.x, m.y - 12 }, 17, 0.62f, violet(), 0); stitch::drawFaderCap (g, { m.x + 6, r.getBottom() - 20 }, 0.8f, 0); }
        if (i == 3) wave (m.y, violet().brighter (0.2f), 26, 1.6f);
        if (i == 4) { g.setColour (W (0.16f)); for (int k = 1; k < 4; ++k) { g.fillRect (r.getX() + r.getWidth() * k / 4, r.getY(), 1.0f, r.getHeight()); g.fillRect (r.getX(), r.getY() + r.getHeight() * k / 4, r.getWidth(), 1.0f); } wave (m.y, W (0.9f), 0, 1.5f); }
        if (i == 5) { say (g, "Aa", m.x, m.y - 10, 34, W (0.95f), J::centred, true); say (g, "Mix", m.x, m.y + 24, 12, W (0.95f), J::centred); }
        if (i == 6) { say (g, "Bands", m.x, m.y - 22, 13, violet().brighter (0.15f), J::centred); say (g, "LFO", m.x, m.y, 13, W (0.5f), J::centred); say (g, "Matrix", m.x, m.y + 22, 13, W (0.5f), J::centred); }
        if (i > 6) { const C c = i == 7 ? C (0xffffb347) : C (0xff5fd3ff); juce::Path p; const float L = r.getX() + 12, w_ = r.getWidth() - 24, top = r.getY() + 26, bot = r.getBottom() - 26; if (i == 7) { p.startNewSubPath (L, top); p.lineTo (L + w_ * 0.5f, bot); p.lineTo (L + w_ * 0.5f, top); p.lineTo (L + w_, bot); } else { p.startNewSubPath (L, top); p.lineTo (L + w_ * 0.4f, top); p.lineTo (L + w_ * 0.4f, bot); p.lineTo (L + w_ * 0.6f, bot); p.lineTo (L + w_ * 0.6f, top); p.lineTo (L + w_, top); } g.setColour (c); g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } juce::ignoreUnused (t);
    }
};
// ---- the plug-in search ---------------------------------------------------------------------------------------------------------
struct Plug { const char* name; const char* maker; const char* type; bool heart; };
inline const std::vector<Plug>& plugs()
{
    static const std::vector<Plug> p { { "Bite", "Native Instruments", "Distortion", true }, { "Cluster Delay", "Minimal", "Delay", true }, { "Delay BRIGADE", "Arturia", "Delay", true }, { "Delay ETERNITY", "Arturia", "Delay", true }, { "Delay TAPE-201", "Arturia", "Delay", true }, { "Dirt", "Native Instruments", "Distortion", true }, { "Dist COLDFIRE", "Arturia", "Distortion", true }, { "Dist OPAMP-21", "Arturia", "Distortion", true }, { "Dist TUBE-CULTURE", "Arturia", "Distortion", true }, { "FKFX Dyna Pro", "FKFX Audio", "Dynamics", true }, { "FKFX Influx Pro", "FKFX Audio", "Reverb", true },
        { "Delay", "Built in", "Delay", false }, { "Delay Lama", "AudioNerdz", "Other", false }, { "EchoBoy", "Soundtoys", "Delay", false }, { "Replika Delay", "Native Instruments", "Delay", false }, { "ValhallaDelay", "Valhalla DSP", "Delay", false }, { "Model Delay", "Softube", "Delay", false }, { "Tape Delay", "Softube", "Delay", false }, { "Distortion", "Built in", "Distortion", false }, { "Reverb", "Built in", "Reverb", false } };
    return p;
}
inline std::vector<Plug> found (const S& typed, bool hearts)
{
    std::vector<Plug> r; for (int pass = 0; pass < 3; ++pass) for (const auto& p : plugs()) { const S n (p.name); const bool starts = n.startsWithIgnoreCase (typed), has = n.containsIgnoreCase (typed); if (typed.isEmpty() ? pass == 0 && (p.heart || ! hearts) : pass == 0 ? starts && p.heart : pass == 1 ? starts && ! p.heart : has && ! starts) r.push_back (p); } return r;
}
inline void heart (G& g, P c, float s, C k) { juce::Path p; p.startNewSubPath (c.x, c.y + s * 0.9f); p.cubicTo (c.x - s * 1.6f, c.y - s * 0.1f, c.x - s * 0.8f, c.y - s * 1.2f, c.x, c.y - s * 0.35f); p.cubicTo (c.x + s * 0.8f, c.y - s * 1.2f, c.x + s * 1.6f, c.y - s * 0.1f, c.x, c.y + s * 0.9f); g.setColour (k); g.fillPath (p); }
inline void lens (G& g, P c, float s, C k) { g.setColour (k); g.drawEllipse (R (s * 1.3f, s * 1.3f).withCentre ({ c.x - s * 0.2f, c.y - s * 0.2f }), s * 0.16f); juce::Path p; p.startNewSubPath (c.x + s * 0.3f, c.y + s * 0.3f); p.lineTo (c.x + s * 0.85f, c.y + s * 0.85f); g.strokePath (p, juce::PathStrokeType (s * 0.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
struct Search
{
    juce::Image window; int kind = 0; S typed; int row = 0, folder = 0; P mouse { -99, -99 }; float in = 1.0f; double t = 0;
    C tint() const { return triad::ui::bandColour (1); }
    void typing (G& g, float x, float y, float size, const S& empty) const { float e = x; if (typed.isEmpty()) say (g, empty, x + 4, y, size, W (0.28f), J::centredLeft, true); else e = say (g, typed, x, y, size, W (0.96f), J::centredLeft, true); if (std::fmod (t, 1.0) < 0.6) { g.setColour (tint()); g.fillRoundedRectangle (e, y - size * 0.55f, 1.8f, size * 1.1f, 0.9f); } }
    void line (G& g, R r, const Plug& p, bool on) const
    {
        const bool over = r.contains (mouse); const S n (p.name); const float y = r.getCentreY(); float x = r.getX(); const auto f = stitch::body (15.0f, true); const int at = typed.isEmpty() ? -1 : n.indexOfIgnoreCase (typed); const C ink = on ? tint().brighter (0.15f) : W (over ? 1.0f : 0.86f);
        if (at < 0) x = say (g, n, x, y, 15.0f, ink); else { const S a = n.substring (0, at), b = n.substring (at, at + typed.length()), c = n.substring (at + typed.length()); float q = x; g.setFont (f); g.setColour (ink.withMultipliedAlpha (on ? 1.0f : 0.62f)); g.drawText (a, R (q, y - 14, 300, 28), J::centredLeft, false); q += textWidth (a, f); g.setColour (on ? ink : juce::Colours::white); g.drawText (b, R (q, y - 14, 300, 28), J::centredLeft, false); q += textWidth (b, f); g.setColour (ink.withMultipliedAlpha (on ? 1.0f : 0.62f)); g.drawText (c, R (q, y - 14, 300, 28), J::centredLeft, false); x = q + textWidth (c, f); }
        say (g, p.maker, x + 14, y, 12.5f, W (0.4f)); if (p.heart || over || on) heart (g, { r.getRight() - 8, y }, 6.0f, p.heart ? C (0xffe4574e) : W (0.22f));
    }
    R panel() const { return kind == 0 ? R (150, 96, 700, 508) : kind == 1 ? R (306, 322, 400, 352) : R (220, 150, 560, typed.isEmpty() ? 66.0f : 66.0f + 14 + 36.0f * (float) juce::jmin (6, (int) found (typed, false).size())); }
    R folderRow (int i) const { const auto b = panel(); return { b.getX() + 30, b.getY() + 92 + 30.0f * (float) i, 150, 30 }; }
    void paint (G& g) const
    {
        g.drawImage (window, R (0, 0, 1000, 700)); if (in <= 0) return; g.setColour (juce::Colours::black.withAlpha ((kind == 1 ? 0.35f : 0.6f) * in)); g.fillRect (0, 0, 1000, 700); const auto b = panel(); g.saveState(); g.addTransform (juce::AffineTransform::translation (0, (1 - in) * 10)); g.beginTransparencyLayer (in); g.setColour (juce::Colours::black); g.fillRoundedRectangle (b, 18.0f);
        const auto list = found (typed, folder == 0);
        if (kind == 0)
        {
            lens (g, { b.getX() + 40, b.getY() + 44 }, 11, W (0.55f)); typing (g, b.getX() + 66, b.getY() + 42, 27.0f, "Search"); say (g, "Band 2", b.getRight() - 32, b.getY() + 43, 14.0f, tint(), J::centredRight);
            static const char* names[] { "Favorites", "Built in", "Delay", "Distortion", "Dynamics", "EQ", "Filter", "Modulation", "Pitch", "Reverb", "Other", "Everything" }; static const char* counts[] { "57", "16", "141", "203", "188", "121", "74", "96", "61", "158", "634", "1692" }; const int nowIn = typed.isEmpty() ? folder : 11;
            for (int i = 0; i < 12; ++i) { const auto r = folderRow (i); const bool on = i == nowIn, over = r.contains (mouse); say (g, names[i], r.getX(), r.getCentreY(), 14.5f, on ? tint().brighter (0.15f) : W (over ? 0.95f : 0.58f)); if (over || on) say (g, counts[i], r.getRight(), r.getCentreY(), 12.0f, W (0.35f), J::centredRight); }
            for (int i = 0; i < juce::jmin (10, (int) list.size()); ++i) line (g, R (b.getX() + 222, b.getY() + 90 + 34.0f * (float) i, b.getWidth() - 254, 34), list[(size_t) i], i == row);
            const float y = b.getBottom() - 28; float x = b.getX() + 222; for (const char* q : { "Favorites first", "A to Z", "Company" }) x = say (g, q, x, y, 12.5f, S (q) == "Favorites first" ? W (0.9f) : W (0.42f)) + 18; say (g, "Look for new", b.getRight() - 32, y, 12.5f, W (0.42f), J::centredRight);
        }
        if (kind == 1)
        {
            lens (g, { b.getX() + 30, b.getY() + 33 }, 9, W (0.55f)); typing (g, b.getX() + 50, b.getY() + 32, 20.0f, "Search"); float x = b.getX() + 24; int i = 0; for (const char* q : { "Favorites", "Built in", "Delay", "Distortion", "Reverb", "All" }) { x = say (g, q, x, b.getY() + 70, 13.0f, (typed.isEmpty() ? i == 0 : i == 5) ? tint().brighter (0.15f) : W (0.5f)) + 15; ++i; }
            for (int k = 0; k < juce::jmin (8, (int) list.size()); ++k) line (g, R (b.getX() + 24, b.getY() + 90 + 31.0f * (float) k, b.getWidth() - 48, 31), list[(size_t) k], k == row);
        }
        if (kind == 2)
        {
            lens (g, { b.getX() + 36, b.getY() + 34 }, 11, W (0.55f)); typing (g, b.getX() + 62, b.getY() + 33, 27.0f, "Search"); say (g, "Band 2", b.getRight() - 28, b.getY() + 34, 14.0f, tint(), J::centredRight);
            if (typed.isNotEmpty()) for (int k = 0; k < juce::jmin (6, (int) list.size()); ++k) line (g, R (b.getX() + 62, b.getY() + 68 + 36.0f * (float) k, b.getWidth() - 90, 36), list[(size_t) k], k == row);
        }
        g.endTransparencyLayer(); g.restoreState();
    }
};
// ---- the shapes' menu -----------------------------------------------------------------------------------------------------------
inline void curve (G& g, R r, int kind, C c, float w = 1.7f)
{
    juce::Path p; const auto y = [&] (float v) { return r.getBottom() - v * r.getHeight(); }; const auto x = [&] (float u) { return r.getX() + u * r.getWidth(); }; auto go = [&] (std::initializer_list<P> q) { bool on = false; for (auto z : q) { const P s (x (z.x), y (z.y)); if (on) p.lineTo (s); else p.startNewSubPath (s); on = true; } };
    if (kind == 0) for (int k = 0; k <= 60; ++k) { const float u = k / 60.0f, v = 0.5f + 0.5f * std::sin (u * 6.283f); if (k) p.lineTo (x (u), y (v)); else p.startNewSubPath (x (u), y (v)); }
    if (kind == 1) go ({ { 0, 1 }, { .5f, 1 }, { .5f, 0 }, { 1, 0 } }); if (kind == 2) go ({ { 0, 0 }, { .25f, 0 }, { .25f, .33f }, { .5f, .33f }, { .5f, .66f }, { .75f, .66f }, { .75f, 1 }, { 1, 1 } }); if (kind == 3) go ({ { 0, 0 }, { .5f, 1 }, { 1, 0 } }); if (kind == 4) go ({ { 0, 1 }, { .3f, .2f }, { .45f, .7f }, { .7f, .1f }, { 1, 1 } });
    if (kind == 5) { go ({ { 0, 0 }, { 0, 1 } }); p.quadraticTo (x (.12f), y (.05f), x (.5f), y (0)); p.lineTo (x (.5f), y (1)); p.quadraticTo (x (.62f), y (.05f), x (1), y (0)); } if (kind == 6) { p.startNewSubPath (x (0), y (0)); p.cubicTo (x (.35f), y (0), x (.3f), y (1), x (.55f), y (1)); p.cubicTo (x (.8f), y (1), x (.75f), y (0), x (1), y (0)); }
    if (kind == 7) go ({ { 0, 1 }, { .08f, 1 }, { .08f, 0 }, { .33f, 0 }, { .33f, 1 }, { .41f, 1 }, { .41f, 0 }, { .66f, 0 }, { .66f, 1 }, { .74f, 1 }, { .74f, 0 }, { 1, 0 } }); if (kind == 8) go ({ { 0, .4f }, { .1f, 1 }, { .18f, .1f }, { .3f, .8f }, { .38f, .3f }, { .52f, .9f }, { .6f, 0 }, { .75f, .7f }, { .85f, .2f }, { 1, .6f } });
    if (kind == 9) go ({ { 0, 1 }, { .5f, 0 }, { .5f, 1 }, { 1, 0 } });
    g.setColour (c); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
struct Shapes
{
    juce::Image window; int kind = 0; P mouse { -99, -99 }; P at { 44, 500 };
    void row (G& g, R r, const S& n, const S& count, bool on, C mark = {}) const { const bool over = r.contains (mouse); float x = r.getX(); if (! mark.isTransparent()) { heart (g, { x + 6, r.getCentreY() }, 5.5f, mark); x += 20; } say (g, n, x, r.getCentreY(), 14.0f, on ? violet().brighter (0.15f) : W (over ? 1.0f : 0.84f)); say (g, count, r.getRight(), r.getCentreY(), 12.0f, W (0.35f), J::centredRight); }
    R panel() const { return kind == 0 ? R (at.x, at.y - 268, 560, 262) : kind == 1 ? R (at.x, at.y - 318, 620, 312) : R (at.x, at.y - 268, 640, 262); }
    void paint (G& g) const
    {
        g.drawImage (window, R (0, 0, 1000, 700)); const auto b = panel(); g.setColour (juce::Colours::black); g.fillRoundedRectangle (b, 16.0f); const float x = b.getX() + 26, y = b.getY() + 24; const C red (0xffe4574e); auto head = [&] (const S& t, float X, float Y) { say (g, t, X, Y, 12.0f, W (0.4f)); };
        static const char* types[] { "Basic", "Squares", "Steps", "Triangles", "Angles", "Hard + curve", "Soft" }; static const char* many[] { "14", "118", "183", "97", "214", "93", "71" }; static const int pic[] { 0, 1, 2, 3, 4, 5, 6 };
        if (kind == 0)
        {
            head ("Triad's", x, y); for (int i = 0; i < 7; ++i) row (g, R (x, y + 14 + 28.0f * (float) i, 150, 28), types[i], many[i], i == 4); const float x2 = x + 188; head ("From the dice", x2, y); { static const char* n[] { "Squares", "Angles", "Hard + curve", "Soft", "Triplets", "Chaos" }; for (int i = 0; i < 6; ++i) row (g, R (x2, y + 14 + 28.0f * (float) i, 140, 28), n[i], "44", false); }
            const float x3 = x2 + 178; head ("Yours", x3, y); row (g, R (x3, y + 14, 142, 28), "Favorites", "17", false, red); row (g, R (x3, y + 42, 142, 28), "Saved", "18", false); row (g, R (x3, y + 70, 142, 28), "Generated", "6", false); head ("Also", x3, y + 124); row (g, R (x3, y + 138, 142, 28), "Triad Time", "10,000", false); row (g, R (x3, y + 166, 142, 28), "All of them", "11,049", false);
        }
        if (kind == 1)
        {
            static const char* n[] { "Favorites", "Saved", "Generated", "Basic", "Squares", "Steps", "Triangles", "Angles", "Hard + curve", "Soft", "Triad Time" }; static const char* q[] { "17", "18", "6", "14", "118", "183", "97", "214", "93", "71", "10,000" }; for (int i = 0; i < 11; ++i) row (g, R (x, y - 8 + 25.0f * (float) i, 146, 25), n[i], q[i], i == 7, i == 0 ? red : C());
            for (int i = 0; i < 12; ++i) { const R c (x + 184 + 98.0f * (float) (i % 4), y - 6 + 92.0f * (float) (i / 4), 88, 82); const bool over = c.contains (mouse); g.setColour (over ? C (0xff17171c) : C (0xff0c0c0f)); g.fillRoundedRectangle (c, 10); static const int k[] { 4, 9, 3, 8, 7, 2, 4, 9, 1, 3, 8, 4 }; juce::Graphics::ScopedSaveState keep (g); if (i % 3 == 1) g.addTransform (juce::AffineTransform::scale (-1, 1, c.getCentreX(), 0)); curve (g, c.reduced (13, 19), k[i], over ? violet().brighter (0.2f) : W (0.75f)); }
        }
        if (kind == 2)
        {
            static const char* n[] { "Basic", "Squares", "Steps", "Triangles", "Angles", "Hard + curve", "Soft", "Triplets", "Chaos", "Triad Time", "Favorites", "Saved", "Generated", "All" }; static const char* q[] { "14", "162", "183", "97", "258", "137", "115", "44", "44", "10,000", "17", "18", "6", "11,049" }; static const int k[] { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -1, 6, 8, -2 };
            for (int i = 0; i < 14; ++i) { const R c (x + 85.0f * (float) (i % 7), y - 4 + 112.0f * (float) (i / 7), 78, 104); const bool over = c.contains (mouse), on = i == 4; const C ink = on ? violet().brighter (0.15f) : W (over ? 1.0f : 0.75f); const R p = c.withHeight (50).reduced (12, 9); if (k[i] == -1) heart (g, p.getCentre(), 11, red); else if (k[i] == -2) for (int z = 0; z < 6; ++z) { g.setColour (ink); g.fillRoundedRectangle (R (11, 11).withCentre ({ p.getCentreX() - 17 + 17.0f * (float) (z % 3), p.getCentreY() - 8 + 16.0f * (float) (z / 3) }), 3); } else curve (g, p, k[i], ink, 1.9f); say (g, n[i], c.getCentreX(), c.getY() + 62, 12.5f, on ? ink : W (over ? 1.0f : 0.8f), J::centred); say (g, q[i], c.getCentreX(), c.getY() + 79, 11.0f, W (0.35f), J::centred); }
        }
        juce::ignoreUnused (pic);
    }
};
}
