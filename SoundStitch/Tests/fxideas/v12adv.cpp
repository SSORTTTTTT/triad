// Mockups (25 Dec, 00:14): Advanced on Stitch and on Blend, and the Settings, five of each, with the plugin's own sliders
#include "v12.h"
#include "../../Source/Ui.h"
namespace v12
{
namespace
{
#include "v12advkit.h"
juce::Image advanced (bool blend, int k)
{
    const S s = blend ? "Blend" : "Stitch", v = blend ? "2 Blend - Advanced" : "1 Stitch - Advanced"; const auto stc = juce::Colour (0xffb466e0);
    auto toggles = [&] (juce::Graphics& g, d x, d y, d dy, d dx = 0) { if (blend) { toggle (g, x, y, "Show envelope", true, stc); toggle (g, x + dx, y + dy, "Loop", false, stc); } else { toggle (g, x, y, "Match levels", true, stc); toggle (g, x + dx, y + dy, "Align phase", true, stc); toggle (g, x + 2 * dx, y + 2 * dy, "Snap to zero", true, stc); if (dx > 0 && x + 3 * dx < 1400) toggle (g, x + 3 * dx, y, "Loop", false, stc); } };
    if (k == 0)
    {   // 1: the sliders right under what they change
        Page p (s, v, blend ? 66 : 118, 66); auto& g = *p.g; const d y = 506 + 36;
        if (blend) { grid (g, xa, y, wab, blA, cA, 5, 0); grid (g, xb, y, wab, blB, cB, 5, 0); } else { grid (g, xa, y, wab, stA, cA, 4, 54); grid (g, xb, y, wab, stB, cB, 4, 54); }
        const d y2 = 906 + p.h1 + 34; if (blend) { grid (g, xa, y2, 900, env, stc, 5, 0); toggles (g, 1000, y2 - 4, 0, 160); } else { slide (g, xa, y2, 200, { "Crossfade", "4.0 ms", .3 }, stc); ab (g, 280, y2, 270, "Low end", "50 / 50", .5); ab (g, 596, y2, 270, "Mids", "50 / 50", .5); toggles (g, 910, y2 - 4, 0, 142); } return p.im;
    }
    if (k == 1)
    {   // 2: three columns, like the FX page
        Page p (s, v, 0, blend ? 226 : 286); auto& g = *p.g; const d y = 906 + 30, w3 = 424, x2 = 508, x3 = 982; const auto n = [&] (d x, const char* t, const char* sub, juce::Colour c) { head (g, x, y, t, c); word (g, sub, R ((float) (x + wordW (t, ss::ui::light (22)) + 14), (float) y - 11, 200, 24), bf (12), W (.42)); };
        n (xa, "Sound A", blend ? "" : "The hit", cA); n (x2, "Sound B", blend ? "" : "The body", cB); n (x3, blend ? "Blended Sound" : "Stitch", "", stc);
        if (blend) { grid (g, xa, y + 58, w3, blA, cA, 2, 54); grid (g, x2, y + 58, w3, blB, cB, 2, 54); grid (g, x3, y + 58, w3, env, stc, 2, 54); toggles (g, x3 + 226, y + 58 + 104, 0, 0); }
        else { grid (g, xa, y + 58, w3, stA, cA, 2, 54); grid (g, x2, y + 58, w3, stB, cB, 2, 54); slide (g, x3, y + 58, w3, { "Crossfade", "4.0 ms", .3 }, stc); ab (g, x3, y + 112, w3, "Low end", "50 / 50", .5); ab (g, x3, y + 166, w3, "Mids", "50 / 50", .5); toggles (g, x3, y + 216, 0, 122); }
        if (blend) { g.setColour (load1 ("Blend").getPixelAt (20, 1100)); g.fillRect (R ((float) x3 + 220, (float) y + 150, 220, 40)); toggle (g, x3 + 226, y + 162, "Show envelope", true, stc); toggle (g, x3 + 368, y + 162, "Loop", false, stc); } return p.im;
    }
    if (k == 2)
    {   // 3: only names and numbers
        Page p (s, v, 52, 52); auto& g = *p.g; const d y = 506 + 26, y2 = 906 + p.h1 + 28; auto row = [&] (const auto& c, d x, d w, juce::Colour col) { const d n = (d) std::size (c), cw = w / n; for (size_t i = 0; i < std::size (c); ++i) number (g, x + cw * (d) i, y, cw, c[i], col, i == 3 && col == cA); };
        if (blend) { row (blA, xa, wab, cA); row (blB, xb, wab, cB); for (int i = 0; i < 5; ++i) number (g, xa + 128 * i, y2, 128, env[i], stc); toggles (g, 760, y2 + 2, 0, 170); }
        else { row (stA, xa, wab, cA); row (stB, xb, wab, cB); number (g, xa, y2, 110, { "Crossfade", "4.0 ms", 0 }, stc); number (g, xa + 130, y2, 110, { "Low end", "50 A  50 B", 0 }, stc); number (g, xa + 260, y2, 110, { "Mids", "50 A  50 B", 0 }, stc); toggles (g, 520, y2 + 2, 0, 160); } return p.im;
    }
    if (k == 3)
    {   // 4: one strip: choose the sound, its sliders appear
        Page p (s, v, 0, blend ? 106 : 132); auto& g = *p.g; const d y = 906 + 34; const char* n[] { "Sound A", "Sound B", blend ? "Blended" : "Stitch" }; const juce::Colour c[] { cA, cB, stc }; const int on = blend ? 2 : 0; const d dy = blend ? 28 : 34;
        for (int i = 0; i < 3; ++i) word (g, n[i], R ((float) xa, (float) (y - 14 + dy * i), 160, 26), bf (17, i == on), i == on ? lit (c[i]) : W (.45)); g.setColour (W (.08)); g.fillRect (R (180, (float) y - 14, 1, (float) (dy * 3 - 4)));
        if (blend) { shape (g, R (214, (float) y - 20, 300, 92), stc); grid (g, 556, y + 38, 620, env, stc, 5, 0); toggles (g, 1230, y + 14, 34, 0); } else grid (g, 220, y + 14, 1186, stA, cA, 4, 56, 40); return p.im;
    }
    // 5: the FX page's knobs
    Page p (s, v, blend ? 112 : 112, blend ? 112 : 112); auto& g = *p.g; auto kn = [&] (const auto& c, d x, d w, juce::Colour col, d y) { const d n = (d) std::size (c), cw = w / n; for (size_t i = 0; i < std::size (c); ++i) knob (g, x + cw * ((d) i + .5), y, 13, c[i].name, c[i].value, c[i].v, col); }; const d y = 506 + 54, y2 = 906 + p.h1 + 54;
    if (blend) { kn (blA, xa, wab, cA, y); kn (blB, xb, wab, cB, y); shape (g, R (34, (float) y2 - 44, 300, 90), stc); kn (env, 360, 640, stc, y2); toggles (g, 1080, y2 - 14, 34, 0); }
    else { kn (stA, xa, wab, cA, y); kn (stB, xb, wab, cB, y); const Ctl m[] { { "Crossfade", "4.0 ms", .3 } }; kn (m, xa, 110, stc, y2); ab (g, 210, y2 + 8, 330, "Low end", "50 / 50", .5); ab (g, 600, y2 + 8, 330, "Mids", "50 / 50", .5); toggles (g, 1000, y2 - 28, 30, 0); } return p.im;
}
juce::Image settings (int k)
{
    auto im = canvas (1440, 996, 2); juce::Graphics g (im); const auto stc = cC; const auto page = load1 ("Stitch"); g.fillAll (page.getPixelAt (20, 1100)); g.addTransform (juce::AffineTransform::scale (2)); auto top = [&] { g.drawImageTransformed (page.getClippedImage ({ 0, 0, 2880, 104 }), juce::AffineTransform::scale (.5f)); }; auto under = [&] (d a) { g.drawImageTransformed (page, juce::AffineTransform::scale (.5f)); if (a > 0) { g.setColour (juce::Colours::black.withAlpha ((float) a)); g.fillRect (0, 52, 1440, 944); } }; const auto box = juce::Colour (0xff131318);
    auto done = [&] (d x, d y) { word (g, "Done", R ((float) x - 60, (float) y - 14, 60, 28), bf (16, true), lit (stc), Rt); };
    if (k == 0)
    {   // 1: three columns, like the FX page
        top(); head (g, 34, 104, "Settings", W (.92), 30); done (1406, 104); const d x1 = 34, x2 = 508, x3 = 982, y = 184; head (g, x1, y, "Colours", cA); head (g, x2, y, "Playing", cB); head (g, x3, y, "Export", stc);
        words (g, x1, y + 48, { "Sound Blend", "Neon", "Ice", "Ember" }, { 0 }, stc, 14.5, 26); const char* n[] { "Sound A", "Sound B", "Combined" }; const juce::Colour c[] { cA, cB, stc }; for (int i = 0; i < 3; ++i) { const d Y = y + 106 + 190 * i; word (g, n[i], R ((float) x1, (float) Y - 12, 200, 24), bf (16, true), lit (c[i])); hues (g, x1, Y + 48, 400, c[i]); } words (g, x1, y + 686, { "Save as preset", "Reset" }, {}, stc, 14, 30);
        auto L1 = [&] (d x, int r, const char* a, const std::function<void (d, d)>& f) { const d Y = y + 60 + 74 * r; word (g, a, R ((float) x, (float) Y - 14, 300, 22), bf (12.5), W (.5)); f (x, Y + 18); };
        L1 (x2, 0, "New sounds", [&] (d x, d Y) { words (g, x, Y, { "Tune to the key", "As loaded" }, { 0 }, cB, 15); }); L1 (x2, 1, "Key", [&] (d x, d Y) { step (g, x - 8, Y, 130, "C"); }); L1 (x2, 2, "Octave", [&] (d x, d Y) { words (g, x, Y, { "Nearest", "C1", "C2" }, { 0 }, cB, 15); }); L1 (x2, 3, "Tuning", [&] (d x, d Y) { words (g, x, Y, { "To the cent", "Whole semitones" }, { 0 }, cB, 15); }); L1 (x2, 4, "A note plays", [&] (d x, d Y) { words (g, x, Y, { "While held", "To the end" }, { 0 }, cB, 15); }); L1 (x2, 5, "Cuts", [&] (d x, d Y) { words (g, x, Y, { "Snap to zero", "Free" }, { 0 }, cB, 15); }); L1 (x2, 6, "Output of a new sound", [&] (d x, d Y) { words (g, x, Y, { "Soft clip", "Normalize", "Off" }, { 2 }, cB, 15); });
        L1 (x3, 0, "Folder", [&] (d x, d Y) { word (g, "Music / Sound Stitch / Exports", R ((float) x, (float) Y - 12, 300, 24), bf (15, true), W (.92)); word (g, "Change", R ((float) x + 330, (float) Y - 12, 94, 24), bf (14), W (.55), Rt); }); L1 (x3, 1, "Quality", [&] (d x, d Y) { step (g, x - 8, Y, 250, "WAV  24-bit  44.1 kHz"); }); L1 (x3, 2, "Double quality while rendering", [&] (d x, d Y) { words (g, x, Y, { "On", "Off" }, { 1 }, stc, 15); }); L1 (x3, 3, "Names", [&] (d x, d Y) { words (g, x, Y, { "Sound A x Sound B", "Typed" }, { 0 }, stc, 15); }); L1 (x3, 4, "Signature", [&] (d x, d Y) { word (g, "(SSORT)", R ((float) x, (float) Y - 12, 200, 24), bf (15, true), W (.92)); words (g, x + 200, Y, { "On", "Off" }, { 1 }, stc, 15); }); L1 (x3, 5, "Window", [&] (d x, d Y) { step (g, x - 8, Y, 120, "85 %"); }); L1 (x3, 6, "Opens in", [&] (d x, d Y) { words (g, x, Y, { "Simple", "Advanced" }, { 0 }, stc, 15); });
    }
    if (k == 1)
    {   // 2: chapters on the left
        top(); head (g, 34, 104, "Settings", W (.92), 30); done (1406, 104); const char* t[] { "Colours", "Playing", "Tuning", "Export", "Window" }; for (int i = 0; i < 5; ++i) word (g, t[i], R (34, 190.0f + 58 * (float) i, 220, 34), bf (20, i == 0), i == 0 ? lit (stc) : W (.45)); g.setColour (W (.08)); g.fillRect (R (270, 180, 1, 740));
        const d x = 330; words (g, x, 206, { "Sound Blend", "Neon", "Ice", "Ember" }, { 0 }, stc, 17, 34); words (g, 1160, 206, { "Save as preset", "Reset" }, {}, stc, 15, 30); const char* n[] { "Sound A", "Sound B", "Combined" }; const juce::Colour c[] { cA, cB, stc }; for (int i = 0; i < 3; ++i) { const float Y = 262 + 222 * (float) i; g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (R ((float) x, Y, 460, 188), 14); wavy (g, R ((float) x + 14, Y + 14, 432, 160), c[i], i); word (g, n[i], R (840, Y - 4, 300, 28), bf (18, true), lit (c[i])); hues (g, 840, Y + 72, 566, c[i], true, 52); }
    }
    if (k == 2)
    {   // 3: one quiet box in front of the plugin
        under (.62); const R b (400, 120, 640, 800); g.setColour (box); g.fillRoundedRectangle (b, 16); const d x = b.getX() + 36, x9 = b.getRight() - 36; head (g, x, 160, "Settings", W (.92), 26); done (x9, 160); const char* n[] { "Sound A", "Sound B", "Combined" }; const juce::Colour c[] { cA, cB, stc }; for (int i = 0; i < 3; ++i) { const d X = x + 192 * i; g.setColour (c[i]); g.fillRoundedRectangle (R ((float) X, 206, 176, 54), 10); word (g, n[i], R ((float) X, 264, 176, 24), bf (13, i == 0), i == 0 ? W (.95) : W (.5), M); } hues (g, x, 330, x9 - x, cA, false, 28);
        d Y = 434; auto row = [&] (const char* a, const std::function<void (d)>& f) { word (g, a, R ((float) x, (float) Y - 12, 260, 24), bf (15), W (.62)); f (Y); Y += 41; }; auto right = [&] (std::initializer_list<const char*> t, int on) { return [&g, x9, t, on, stc] (d y) { d w = 0; int i = 0; for (auto* q : t) w += wordW (q, bf (15, i++ == on)) + 22; words (g, x9 - w + 22, y, t, { on }, stc, 15, 22); }; };
        row ("Preset", right ({ "Sound Blend", "Neon", "Ice", "Ember" }, 0)); row ("New sounds", right ({ "Tune to the key", "As loaded" }, 0)); row ("Key", [&] (d y) { step (g, x9 - 110, y, 118, "C"); }); row ("Octave", right ({ "Nearest", "C1", "C2" }, 0)); row ("A note plays", right ({ "While held", "To the end" }, 0)); row ("Output of a new sound", right ({ "Soft clip", "Normalize", "Off" }, 2)); row ("Quality", [&] (d y) { step (g, x9 - 230, y, 238, "WAV  24-bit  44.1 kHz"); }); row ("Folder", right ({ "Music / Sound Stitch / Exports" }, 0)); row ("Names", right ({ "Sound A x Sound B", "Typed" }, 0)); row ("Signature", right ({ "(SSORT)", "Off" }, 1)); row ("Window", [&] (d y) { step (g, x9 - 110, y, 118, "85 %"); }); row ("Opens in", right ({ "Simple", "Advanced" }, 0));
    }
    if (k == 3)
    {   // 4: a menu under the gear, a step through each setting
        under (0); const R b (1024, 58, 392, 634); juce::DropShadow (juce::Colours::black, 30, { 0, 10 }).drawForRectangle (g, b.toNearestInt()); g.setColour (box); g.fillRoundedRectangle (b, 11); const d x = b.getX() + 22, x9 = b.getRight() - 12; d Y = 90; auto row = [&] (const char* a, const char* v, bool on = false) { word (g, a, R ((float) x, (float) Y - 12, 170, 24), bf (15, true), on ? lit (stc) : W (.9)); step (g, x9 - 190, Y, 190, v, on ? lit (stc) : W (.75)); Y += 38; };
        row ("Colours", "Sound Blend"); const juce::Colour c[] { cA, cB, stc }; const char* n[] { "Sound A", "Sound B", "Combined" }; for (int i = 0; i < 3; ++i) { word (g, n[i], R ((float) x, (float) Y - 12, 120, 24), bf (15, true), lit (c[i])); float h, s, br; c[i].getHSB (h, s, br); juce::ColourGradient gr (hsv (0, .75f, .9f, 1), pt (x9 - 186, Y), hsv (1, .75f, .9f, 1), pt (x9 - 12, Y), false); for (int q = 1; q < 6; ++q) gr.addColour (q / 6.0, hsv (q / 6.0f, .75f, .9f, 1)); g.setGradientFill (gr); g.fillRoundedRectangle (R ((float) x9 - 186, (float) Y - 1.5f, 174, 3), 1.5f); ss::ui::drawFaderCap (g, pt (x9 - 186 + 174 * h, Y), c[i], 1, 0); Y += 38; }
        Y += 8; row ("New sounds", "Tune to the key", true); row ("Key", "C"); row ("Octave", "Nearest"); row ("A note plays", "While held"); row ("Output", "Off"); Y += 8; row ("Quality", "WAV 24-bit 44.1"); row ("Folder", "Exports"); row ("Names", "A x B"); row ("Signature", "Off"); Y += 8; row ("Window", "85 %"); row ("Opens in", "Simple"); cursor (g, x + 104, 90 + 38 * 4 + 12, 1.15);
    }
    if (k == 4)
    {   // 5: the three sounds in their colours, everything else in two quiet rows
        top(); head (g, 34, 104, "Settings", W (.92), 30); done (1406, 104); words (g, 560, 105, { "Sound Blend", "Neon", "Ice", "Ember" }, { 0 }, stc, 16, 34); const char* n[] { "Sound A", "Sound B", "Combined" }; const juce::Colour c[] { cA, cB, stc }; for (int i = 0; i < 3; ++i) { const float X = 34 + 474 * (float) i; g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (R (X, 156, 424, 240), 14); wavy (g, R (X + 16, 176, 392, 200), c[i], i); word (g, n[i], R (X, 412, 424, 28), bf (17, true), lit (c[i])); hues (g, X, 484, 424, c[i], true, 48); }
        auto cell = [&] (int col, int row, const char* a, const std::function<void (d, d)>& f) { const d X = 34 + 474 * col, Y = 676 + 78 * row; word (g, a, R ((float) X, (float) Y - 14, 300, 22), bf (12.5), W (.5)); f (X, Y + 18); };
        cell (0, 0, "New sounds", [&] (d x, d y) { words (g, x, y, { "Tune to the key", "As loaded" }, { 0 }, cA, 15); }); cell (0, 1, "Key and octave", [&] (d x, d y) { step (g, x - 8, y, 100, "C"); words (g, x + 130, y, { "Nearest", "C1", "C2" }, { 0 }, cA, 15); }); cell (0, 2, "A note plays", [&] (d x, d y) { words (g, x, y, { "While held", "To the end" }, { 0 }, cA, 15); });
        cell (1, 0, "Quality", [&] (d x, d y) { step (g, x - 8, y, 250, "WAV  24-bit  44.1 kHz"); }); cell (1, 1, "Folder", [&] (d x, d y) { word (g, "Music / Sound Stitch / Exports", R ((float) x, (float) y - 12, 300, 24), bf (15, true), W (.92)); }); cell (1, 2, "Names", [&] (d x, d y) { words (g, x, y, { "Sound A x Sound B", "Typed" }, { 0 }, cB, 15); });
        cell (2, 0, "Output of a new sound", [&] (d x, d y) { words (g, x, y, { "Soft clip", "Normalize", "Off" }, { 2 }, stc, 15); }); cell (2, 1, "Window", [&] (d x, d y) { step (g, x - 8, y, 120, "85 %"); }); cell (2, 2, "Opens in", [&] (d x, d y) { words (g, x, y, { "Simple", "Advanced" }, { 0 }, stc, 15); });
    }
    return im;
}
}
int advs2 (const juce::File& out, const juce::String& what);
int advs (const juce::File& out, const juce::String& what)
{
    if (what.startsWith ("adv2")) return advs2 (out, what);
    const char* a[] { "Sliders under each sound", "Three columns like FX", "Only names and numbers", "One strip, choose the sound", "Knobs like FX" }; const char* b[] { "Three columns", "Chapters on the left", "One box in front", "A menu under the gear", "Three sounds in their colours" }; ss::ui::soundColours().a = cA; ss::ui::soundColours().b = cB; ss::ui::soundColours().c = cC;
    for (int k = 0; k < 5; ++k) { const S n (k + 1); if (what == "adv" || what == "adv-stitch") savePng (advanced (false, k), out.getChildFile ("Stitch Advanced " + n + " - " + a[k] + ".png")); if (what == "adv" || what == "adv-blend") savePng (advanced (true, k), out.getChildFile ("Blend Advanced " + n + " - " + a[k] + ".png")); if (what == "adv" || what == "adv-settings") savePng (settings (k), out.getChildFile ("Settings " + n + " - " + b[k] + ".png")); } return 0;
}
}
