// V15 mockups: the words over a selection (Cut, Copy, Paste ...) without the grey box, and how large Sound A, Sound B and Stitch are
#include "v15.h"
#include "../../Source/WordLight.h"
#include <cstdio>
namespace v15
{
namespace
{
using juce::Graphics; const juce::Colour ground (0xff050506); d ease (d u) { u = 1 - cl (u); return 1 - u * u * u; }
struct Out   // frames to a GIF, or stills
{
    juce::File dir; juce::String name; int W0, H0; FILE* ff = nullptr; std::vector<unsigned char> raw; juce::Image im; int n = 0;
    Out (const juce::File& o, const juce::String& nm, int w, int h, int delay, bool film) : dir (o), name (nm), W0 (w), H0 (h), raw ((size_t) (w * h * 3)), im (juce::Image::RGB, w, h, true) { o.createDirectory(); if (film) ff = popen (("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s " + juce::String (w) + "x" + juce::String (h) + " -r 100/" + juce::String (delay) + " -i - -filter_complex \"split[a][b];[a]palettegen=max_colors=128:stats_mode=full[p];[b][p]paletteuse=dither=none:diff_mode=rectangle\" '" + o.getChildFile (nm + ".gif").getFullPathName() + "'").toRawUTF8(), "w"); }
    void add() { if (ff == nullptr) { v12::savePng (im, dir.getChildFile (name + "_" + juce::String (n++) + ".png")); return; } const juce::Image::BitmapData b (im, juce::Image::BitmapData::readOnly); size_t o = 0; for (int y = 0; y < H0; ++y) { const auto* s = b.getLinePointer (y); for (int x = 0; x < W0; ++x, s += b.pixelStride) { raw[o++] = s[2]; raw[o++] = s[1]; raw[o++] = s[0]; } } fwrite (raw.data(), 1, raw.size(), ff); }
    ~Out() { if (ff) pclose (ff); }
};
const char* const words[] { "Cut", "Copy", "Paste", "Duplicate", "Delete", "Silence", "Fade in", "Fade out" }; const char* const editNames[] { "Only the words, the wave steps back behind them", "At the top edge, a fine line down to the selection", "Every word on its own black, like the hints", "Under the wave, where the times are", "In a column beside the selection",
    "The words come out of the edge, one after the other", "Small signs, the word only under the mouse", "In the selection itself", "In the sound's colour, thin line under them", "Three first, the rest when you go on" };
void sign (Graphics& g, int k, P c, d s, juce::Colour ink)
{
    juce::Path q; auto M = [&] (d x, d y) { q.startNewSubPath (pt (c.x + x * s, c.y + y * s)); }; auto N = [&] (d x, d y) { q.lineTo (pt (c.x + x * s, c.y + y * s)); }; auto box = [&] (d x, d y, d w, d h) { q.addRoundedRectangle ((float) (c.x + x * s), (float) (c.y + y * s), (float) (w * s), (float) (h * s), (float) (1.6 * s)); };
    switch (k)
    {
        case 0: M (-6, -8); N (4, 5); M (6, -8); N (-4, 5); q.addEllipse ((float) (c.x - 7.5 * s), (float) (c.y + 4 * s), (float) (5 * s), (float) (5 * s)); q.addEllipse ((float) (c.x + 2.5 * s), (float) (c.y + 4 * s), (float) (5 * s), (float) (5 * s)); break;
        case 1: box (-7, -4, 10, 11); M (-3, -7.5); N (7, -7.5); N (7, 3.5); break; case 2: box (-6, -6, 12, 14); M (-3, -8); N (3, -8); M (-3, 1); N (3, 1); M (0, -2); N (0, 4); break; case 3: M (-9, 0); N (-7, -5); N (-4, 5); N (-1, 0); M (1, 0); N (3, -5); N (6, 5); N (9, 0); break;
        case 4: M (-5.5, -5.5); N (5.5, 5.5); M (5.5, -5.5); N (-5.5, 5.5); break; case 5: M (-9, 0); N (-3, 0); M (3, 0); N (9, 0); M (-1, 0); N (1, 0); break; case 6: M (-8, 6); N (8, -6); N (8, 6); N (-8, 6); break; default: M (8, 6); N (-8, -6); N (-8, 6); N (8, 6); break;
    }
    g.setColour (ink); g.strokePath (q, juce::PathStrokeType ((float) (1.5 * mn (1.2, s)), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void editTile (Graphics& g, R b, int k, d t)
{
    const juce::Colour red = v12::cA; const float cy = b.getCentreY(), H = b.getHeight() * .5f; const d s0 = b.getX() + b.getWidth() * .30, s1 = s0 + 236 * ease ((t - .45) / .70); const d on = sm (cl ((t - 1.10) / .22)), out = sm (cl ((t - 4.25) / .25)), a = on * (1 - out); const bool sel = t > .45 && t < 4.4;
    juce::Graphics::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (b, 10); g.reduceClipRegion (clip); g.setColour (juce::Colour (0xff070708)); g.fillRect (b);
    const float foot = k == 4 ? 34.0f : 0.0f, mid = cy - foot * .5f, amp = (H - foot * .5f) * .90f; auto y = [&] (d x) { const d u = (x - b.getX()) / b.getWidth(), p1 = TAU * (8.2 * u + .28 * exp (-u * 9)); return mid - amp * (float) cl (1.5 * exp (-.55 * u) * sin (p1), -1, 1); };
    auto wave = [&] (d al) { juce::Path q, e; q.startNewSubPath (b.getX(), mid); for (float x = b.getX(); x <= b.getRight(); x += 1.0f) { q.lineTo (x, y (x)); x == b.getX() ? e.startNewSubPath (x, y (x)) : e.lineTo (x, y (x)); } q.lineTo (b.getRight(), mid); q.closeSubPath(); g.setColour (red.withAlpha ((float) (.13 * al))); g.fillPath (q); g.setColour (red.withAlpha ((float) (.62 * al))); g.strokePath (e, juce::PathStrokeType (1.3f)); g.fillRect (b.getX(), mid - .5f, b.getWidth(), 1.0f); };
    wave (k == 1 || k == 8 ? 1 - .45 * a : 1); if (sel) { const d fade = 1 - out; if (k == 1 || k == 8) { juce::Graphics::ScopedSaveState z (g); g.reduceClipRegion (R ((float) s0, b.getY(), (float) (s1 - s0), b.getHeight()).toNearestInt()); wave (.5 * a); } g.setColour (juce::Colours::white.withAlpha ((float) (.10 * fade))); g.fillRect ((float) s0, b.getY(), (float) (s1 - s0), b.getHeight() - foot); g.setColour (juce::Colours::white.withAlpha ((float) (.95 * fade))); g.fillRect ((float) s0 - 1, b.getY(), 2.0f, b.getHeight() - foot); g.fillRect ((float) s1 - 1, b.getY(), 2.0f, b.getHeight() - foot); }
    if (foot > 0) { g.setColour (juce::Colour (0xff070708)); g.fillRect (b.getX(), b.getBottom() - foot, b.getWidth(), foot); for (int i = 0; i < 8; ++i) v12::word (g, juce::String (40 + 20 * i) + " ms", R (b.getX() + 40 + 112.0f * i, b.getBottom() - 25, 60, 16), v12::bf (11), v12::W (.42 * (1 - a)), v12::M); }
    // where the words are
    const auto f = v12::bf (15, true); float w[8], all = 0; const float gap = 26; for (int i = 0; i < 8; ++i) { w[i] = v12::wordW (words[i], f); all += w[i] + (i ? gap : 0); } R at[8]; float x0 = juce::jlimit (b.getX() + 22, b.getRight() - 22 - all, (float) ((s0 + s1) / 2) - all / 2), yy = b.getY() + 34; if (k == 2) yy = b.getY() + 20; if (k == 4) yy = b.getBottom() - 17; if (k == 6) x0 = (float) s1 + 20;
    if (k == 6) { float x = x0; for (int i = 0; i < 8; ++i) { const int col_ = i % 4; if (col_ == 0) x = x0; at[i] = R (x, b.getY() + (i < 4 ? 40.0f : 72.0f) - 12, w[i] + 4, 24); x += w[i] + gap; } } else { float x = x0; for (int i = 0; i < 8; ++i) { at[i] = R (x, yy - 12, w[i] + 4, 24); x += w[i] + gap; } }
    if (k == 5) for (int i = 0; i < 8; ++i) at[i] = R ((float) s1 + 20 + (i / 8) * 90, b.getY() + 14 + i * 22.6f, w[i] + 4, 22); if (k == 7) for (int i = 0; i < 8; ++i) at[i] = R ((float) ((s0 + s1) / 2) - 8 * 23 + i * 46, b.getY() + 22, 46, 30);
    if (k == 8) { const float cx = (float) ((s0 + s1) / 2); for (int i = 0; i < 8; ++i) at[i] = R (cx + (i % 2 ? 8.0f : -88.0f), mid - 52 + (i / 2) * 27, w[i] + 4, 24); }
    if (k == 10) { const d more = sm (cl ((t - 1.75) / .30)) * (1 - out); float x = juce::jlimit (b.getX() + 22, b.getRight() - 22 - all, (float) s0); for (int i = 0; i < 8; ++i) { at[i] = R (x - (float) (i > 2 ? (1 - more) * 26 : 0), yy - 12, w[i] + 4, 24); x += w[i] + gap; } }
    const int over = 3; const d in = 2.05, click = 3.15, hov = sm (cl ((t - in) / .20)) * (1 - sm (cl ((t - 4.0) / .20)));
    if (k == 1 || k == 9) { const R z = at[0].getUnion (at[7]).withX (b.getX()).withWidth (b.getWidth()).expanded (0, 22); g.setGradientFill (juce::ColourGradient (juce::Colour (0xff070708).withAlpha ((float) (.90 * a)), 0, z.getCentreY(), juce::Colour (0xff070708).withAlpha (0.0f), 0, z.getBottom() + 14, false)); g.fillRect (z.withTop (z.getCentreY())); g.setGradientFill (juce::ColourGradient (juce::Colour (0xff070708).withAlpha ((float) (.90 * a)), 0, z.getCentreY(), juce::Colour (0xff070708).withAlpha (0.0f), 0, z.getY() - 14, false)); g.fillRect (z.withBottom (z.getCentreY())); }
    if (k == 2) { g.setColour (juce::Colour (0xff070708).withAlpha ((float) a)); g.fillRect (b.withHeight (40)); g.setColour (juce::Colours::white.withAlpha ((float) (.55 * a))); g.fillRect ((float) s0, b.getY() + 40, (float) ((s1 - s0) * a), 1.0f); g.fillRect (at[0].getX(), b.getY() + 40, (float) ((at[7].getRight() - at[0].getX()) * a), 1.0f); }
    if (k == 4) { g.setColour (juce::Colours::white.withAlpha ((float) (.5 * a))); g.fillRect ((float) s0, b.getBottom() - foot, (float) (s1 - s0), 1.0f); } if (k == 9) { g.setColour (v12::lit (red).withAlpha ((float) (.8 * a))); g.fillRect (at[0].getX(), at[0].getBottom() + 3, (float) ((at[7].getRight() - at[0].getX()) * ease ((t - 1.15) / .4)), 1.2f); }
    for (int i = 0; i < 8; ++i)
    {
        d al = a, dx = 0, dy = 0; const d late = sm (cl ((t - 1.10 - .035 * i) / .20)) * (1 - out); if (k == 5 || k == 6) { al = late; dx = -14 * (1 - late); } if (k == 1 || k == 9 || k == 3) { al = late; dy = 6 * (1 - late); } if (k == 10 && i > 2) al = sm (cl ((t - 1.75 - .04 * (i - 2)) / .20)) * (1 - out); if (al < .01) continue; const bool mine = i == over; const auto r = at[i].translated ((float) dx, (float) dy);
        const int side = r.getCentreX() < b.getCentreX() ? -1 : 1; const auto rest = (k == 9 ? v12::lit (red) : juce::Colours::white).withAlpha ((float) (al * (i == 2 ? .34 : k == 9 ? .95 : .82)));
        if (k == 3 || k == 5 || k == 6 || k == 10 || k == 8) { g.setColour (juce::Colour (0xff070708).withAlpha ((float) (k == 8 ? .62 * al : al))); g.fillRoundedRectangle (r.expanded (9, 1).withTrimmedRight (2), 7); }
        if (k == 7)
        {
            g.setColour (juce::Colour (0xff070708).withAlpha ((float) al)); g.fillRoundedRectangle (r.expanded (-3, 0), 8); const d u = fr ((t - in) / 1.25) * 1.8 - .4, light = mine ? hov * gau (.5 - u, .5) : 0, pc = mine && t > click ? exp (-(t - click) / .38) : 0; sign (g, i, r.getCentre(), 1.0 + .16 * (mine ? hov : 0), juce::Colours::white.withAlpha ((float) (al * (i == 2 ? .34 : .74 + .26 * light))).interpolatedWith (v12::lit (v12::cC), (float) pc));
            if (mine && hov > .02) { const float ww = v12::wordW (words[i], v12::bf (14, true)); const R z = R (ww + 20, 25).withCentre ({ r.getCentreX(), r.getBottom() + 17 }); g.setColour (juce::Colour (0xff070708).withAlpha ((float) hov)); g.fillRoundedRectangle (z, 8); v12::word (g, words[i], z, v12::bf (14, true), v12::W (.92 * hov), v12::M); } continue;
        }
        ss::ui::drawLitWordAt (g, r, words[i], f, v12::L, rest, v12::lit (v12::cC).withAlpha ((float) al), side, mine ? (float) hov : 0.0f, t - in, mine && t >= click ? t - click : 99.0);
    }
    { d mx_ = s0, my = mid + 26; auto go = [&] (d a0, d b0, d x, d yy_) { const d v = sm (cl ((t - a0) / (b0 - a0))); mx_ = mix (mx_, x, v); my = mix (my, yy_, v); }; if (t > .45) mx_ = s1; else mx_ = mix (s0 - 60, s0, sm (t / .4)); go (1.5, 2.05, at[over].getCentreX() + 4, at[over].getCentreY() + 6); go (4.0, 4.6, b.getCentreX() + 240, mid + 60); v12::cursor (g, mx_, my, 1); }
}
struct Size { const char* name; float chosen, others; bool light; }; const Size sizes[] { { "A little larger (20)", 20, 20, false }, { "Larger (24), in V15 so far", 24, 24, false }, { "Much larger (28)", 28, 28, false }, { "As large as it goes (32)", 32, 32, false }, { "The chosen one grows (32), the others stay smaller", 32, 20, false }, { "Thin letters, like on the FX page (28)", 28, 28, true } };
void sizeTile (Graphics& g, R b, int k, d t)
{
    g.setColour (juce::Colour (0xff070708)); g.fillRoundedRectangle (b, 10); const auto& z = sizes[k]; const juce::Colour C_[] { v12::cA, v12::cB, v12::cC }; const char* n[] { "Sound A", "Sound B", "Stitch" }; const d in1 = .8, c1 = 1.8, in2 = 2.5, c2 = 3.4, back = 4.3; const int now_ = t < c1 ? 0 : t < c2 ? 1 : t < back ? 2 : 0;
    const float rowH = juce::jmax (31.0f, juce::jmax (z.chosen, z.others) * 1.30f), y0 = b.getCentreY() - rowH;
    for (int i = 0; i < 3; ++i)
    {
        const d was = i == 0 ? 1 - sm (cl ((t - c1) / .22)) + sm (cl ((t - back) / .22)) : i == 1 ? sm (cl ((t - c1) / .22)) * (1 - sm (cl ((t - c2) / .22))) : sm (cl ((t - c2) / .22)) * (1 - sm (cl ((t - back) / .22))); const float size = mix (z.others, z.chosen, was); const auto f = z.light ? v12::hf (size) : v12::bf (size, true); const auto rest = v12::W (.42).interpolatedWith (v12::lit (C_[i]), (float) was);
        const d hov = i == 1 ? sm (cl ((t - in1) / .20)) * (1 - sm (cl ((t - 2.25) / .20))) : i == 2 ? sm (cl ((t - in2) / .20)) * (1 - sm (cl ((t - 4.0) / .20))) : 0, tc = i == 1 ? t - c1 : i == 2 ? t - c2 : -1; ss::ui::drawLitWordAt (g, R (b.getX() + 26, y0 + rowH * i - 20, 200, 40), n[i], f, v12::L, rest, v12::lit (C_[i]), -1, (float) hov, t - (i == 1 ? in1 : in2), tc >= 0 ? tc : 99.0);
    }
    g.setColour (v12::W (.08)); g.fillRect (b.getX() + 178, b.getY() + 22, 1.0f, b.getHeight() - 44); const char* sl[3][2] { { "Start", "Hit rise" }, { "Start", "Hit rise" }, { "Crossfade", "Low end" } }; const char* va[3][2] { { "22.7 ms", "1.0 ms" }, { "9.0 ms", "2.4 ms" }, { "4.0 ms", "70 / 30" } }; const float vv[3][2] { { .42f, .32f }, { .30f, .44f }, { .36f, .30f } };
    for (int i = 0; i < 2; ++i) { const float y = b.getCentreY() - 34 + i * 56, x = b.getX() + 206, w = b.getWidth() - 232; v12::word (g, sl[now_][i], R (x, y - 14, w, 16), v12::bf (12.5), v12::W (.55)); v12::word (g, va[now_][i], R (x, y - 14, w, 16), v12::bf (12.5), v12::W (.85), v12::Rt); const R tr (x + 6, y + 12, w - 12, 4); ss::ui::drawFaderLine (g, tr, vv[now_][i], C_[now_], C_[now_], false, 0, 1); ss::ui::drawFaderCap (g, { tr.getX() + tr.getWidth() * vv[now_][i], tr.getCentreY() }, C_[now_], 1, 0); }
    d cx = b.getX() + 150, cy = b.getBottom() - 14; auto go = [&] (d a0, d b0, d x, d y) { const d v = sm (cl ((t - a0) / (b0 - a0))); cx = mix (cx, x, v); cy = mix (cy, y, v); }; go (.3, .8, b.getX() + 92, y0 + rowH + 5); go (2.1, 2.5, b.getX() + 86, y0 + rowH * 2 + 5); go (4.0, 4.6, b.getX() + 150, b.getBottom() - 14); v12::cursor (g, cx, cy, 1);
}
}
int others (const juce::File& out, const juce::String& what)   // v15edit|film or a time|0 or 5, v15names|film or a time
{
    const auto args = juce::StringArray::fromTokens (what, "|", ""); const bool film = args[1] == "film"; const int delay = 5; const d secs = 5.0; const int frames = film ? (int) (secs * 100 / delay) : 1; const bool edit = args[0] == "v15edit"; const int from = edit ? args[2].getIntValue() : 0;
    const int cw = edit ? 920 : 452, ch = edit ? 214 : 158, W0 = edit ? cw + 28 : 2 * cw + 42, rowH = ch + 38, H0 = 8 + (edit ? 5 : 3) * rowH + 4; Out o (out, edit ? "Cut Copy Paste " + juce::String (401 + from) + " to " + juce::String (405 + from) : juce::String ("Sound A Sound B Stitch 391 to 396"), W0, H0, delay, film);
    for (int m = 0; m < frames; ++m)
    {
        const d t = film ? m * delay / 100.0 : args[1].getDoubleValue(); { Graphics g (o.im); g.fillAll (ground); for (int i = 0; i < (edit ? 5 : 6); ++i) { const R b (edit ? 14.0f : (float) (14 + (i % 2) * (cw + 14)), (float) (8 + (edit ? i : i / 2) * rowH), (float) cw, (float) ch); if (edit) editTile (g, b, from + i + 1, t); else sizeTile (g, b, i, t); const int no = (edit ? 401 + from : 391) + i; v12::word (g, juce::String (no), R (b.getX() + 4, b.getBottom() + 5, 44, 24), v12::bf (17, true), v12::W (.97)); v12::word (g, edit ? editNames[from + i] : sizes[i].name, R (b.getX() + 46, b.getBottom() + 5, 600, 24), v12::bf (16), v12::W (.66)); } } o.add();
    }
    return 0;
}
}
