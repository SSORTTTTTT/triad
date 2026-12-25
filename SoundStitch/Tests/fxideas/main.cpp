#include <map>
#include <cstring>
#include "kit.h"
#include "../../Source/NightIcons.h"
#include <iostream>
int fxIdeas (const juce::String& outDir, int from, int to, bool still)
{
    using namespace fxi; using namespace ss::ui;
    auto amt = [] (d x) { return x < .08 ? 0 : x < .42 ? sm ((x - .08) / .34) : x < .6 ? 1 : x < .94 ? 1 - sm ((x - .6) / .34) : 0; };
    auto acc = [&] (d x) { d s = 0; for (int i = 0; i < 400; ++i) s += amt (x * (i + .5) / 400) * x / 400; return s; }; const d whole = acc (1);
    juce::ScopedJuceInitialiser_GUI gui;
    nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4);
    col = juce::Colour (0xffb466e0).brighter (0.12f);
    const auto W = juce::Colours::white;
    std::vector<Set> sets { distortion(), saturation(), waveshaper(), clipper(), filter(), compressor(), hyper(), chorus(), flanger(), phaser(), bode(), delay(), reverb(), convolve(), singles() };
    juce::File dir (outDir); dir.createDirectory();
    const int nf = 80, cols = 4, cw = 246, ch = 168, st = 138;
    for (int e = from; e < juce::jmin (to, (int) sets.size()); ++e)
    {
        const auto& s = sets[(size_t) e]; const int n = (int) s.v.size(), cl2 = juce::jmin (cols, n), rows = (n + cols - 1) / cols;
        std::cout << e << " " << s.name << " " << n << std::endl;
        const int Wd = 16 + cl2 * (cw + 8) + 8, Hd = 96 + rows * (ch + 8) + 8;
        auto fd = dir.getChildFile ("s" + juce::String (e).paddedLeft ('0', 2)); fd.createDirectory();
        // the parts that never change are drawn once
        juce::Image bg (juce::Image::RGB, Wd, Hd, true);
        {
            juce::Graphics g (bg); g.fillAll (juce::Colour (0xff050506));
            g.setColour (W); g.setFont (heading (24.0f)); g.drawText (s.name, 18, 8, 600, 30, juce::Justification::left);
            g.setColour (W.withAlpha (0.72f)); g.setFont (body (14.0f)); g.drawFittedText (s.how, 18, 38, Wd - 36, 36, juce::Justification::topLeft, 2);
            g.setColour (col.brighter (0.3f)); g.drawText ((n > 3 ? "Turning it up: " : "") + juce::String (s.turn), 18, 73, Wd - 36, 16, juce::Justification::left);
            for (int i = 0; i < n; ++i)
            {
                const auto c = juce::Rectangle<float> (16.0f + (i % cols) * (cw + 8), 96.0f + (i / cols) * (ch + 8), (float) cw, (float) ch);
                g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (c, 12.0f);
                g.setColour (W.withAlpha (0.86f)); g.setFont (body (13.0f, true));
                g.drawText ((n > 3 ? juce::String (i + 1) + "  " : juce::String()) + s.v[(size_t) i].name, c.withTop (c.getY() + st).reduced (12, 0), juce::Justification::centredLeft);
            }
        }
        for (int f = 0; f < nf; ++f)
        {
            if (still && f != 14 && f != 41) continue;
            p = (d) f / nf; a = amt (p); J = acc (p) / whole;
            auto im = bg.createCopy(); juce::Graphics g (im); G = &g;
            nightui::drawKnob (g, { (float) Wd - 74, 23 }, 8.0f, (float) a, juce::Colour (0xffb466e0), 0.0f, (float) (PI * 1.25), (float) (PI * 2.75));
            g.setColour (W.withAlpha (0.85f)); g.setFont (body (12.0f, true)); g.drawText (juce::String (juce::roundToInt (a * 100)) + "%", Wd - 58, 15, 46, 16, juce::Justification::left);
            for (int i = 0; i < n; ++i)
            {
                const auto c = juce::Rectangle<int> (16 + (i % cols) * (cw + 8), 96 + (i / cols) * (ch + 8), cw, st);
                juce::Graphics::ScopedSaveState ss2 (g); g.reduceClipRegion (c.reduced (3)); g.addTransform (juce::AffineTransform::translation (c.getCentreX() + 0.0f, c.getCentreY() + 2.0f));
                s.v[(size_t) i].draw();
            }
            auto file = fd.getChildFile ("f_" + juce::String (f).paddedLeft ('0', 4) + ".png"); file.deleteFile(); juce::FileOutputStream o (file); juce::PNGImageFormat png; png.writeImageToStream (im, o);
        }
    }
    return 0;
}

// ---- round 2: the kept ones first (with their old numbers), then 20 new ones numbered from 21 ----
namespace fxi { Set filter2(), compressor2(), hyper2(), flanger2(), delay2(), bode2(), convolve2(), saturation2(), distortion2(), approved2(), filter3(), flanger3(), saturation3(), distortion3(); void multi28(); Set flanger4(), saturation4(), distortion4(); }
static void drawIdea (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& layers, juce::Colour c);
int fxIdeas2 (const juce::String& outDir, int from, int to, bool still, int round)
{
    using namespace fxi; using namespace ss::ui;
    auto amt = [] (d x) { return x < .06 ? 0 : x < .38 ? sm ((x - .06) / .32) : x < .64 ? 1 : x < .96 ? 1 - sm ((x - .64) / .32) : 0; };
    auto acc = [&] (d x) { d s = 0; for (int i = 0; i < 400; ++i) s += amt (x * (i + .5) / 400) * x / 400; return s; }; const d whole = acc (1);
    juce::ScopedJuceInitialiser_GUI gui; nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4);
    col = juce::Colour (0xffb466e0).brighter (0.12f); const auto W = juce::Colours::white;
    struct Cell { int num; Anim an; bool kept; }; struct Page { Set s; std::vector<Cell> cells; bool picks = false; int nf = 80; };
    std::vector<Page> pages;
    auto page = [&] (Set s, Set old, std::vector<int> keep) { Page g { s, {}, false }; for (int k : keep) g.cells.push_back ({ k, old.v[(size_t) (k - 1)], true }); while (g.cells.size() % 4) g.cells.push_back ({ 0, { "", nullptr }, true }); int n = round * 20 - 19; for (auto& v : s.v) g.cells.push_back ({ n++, v, false }); pages.push_back (g); };
    auto both = [] (Set x, Set y) { for (auto& v : y.v) x.v.push_back (v); return x; };      // so a kept one can come from round 1 or 2
    std::map<juce::String, juce::String> icon; { juce::StringArray l; juce::File ("/tmp/approved_icons.txt").readLines (l); for (auto& x : l) icon[x.upToFirstOccurrenceOf ("\t", false, false)] = x.fromFirstOccurrenceOf ("\t", false, false); }   // the approved icons, drawn by their names
    if (round == 5)      // everything that's chosen, with its icon. The loop is twice as long, so the slow one (Saturation) fits; the others go round twice
    {
        const auto a2 = approved2();
        Page g { { "Picked so far", "All 17 effect animations are chosen, and every effect has its icon.", "Multiband is three of the Compressor. Waveshaper: you draw the curve, and the wave takes that shape. The splitters keep their spectrum view.", {
            { "Filter", filter3().v[3].draw }, { "EQ", singles().v[0].draw }, { "Compressor", compressor2().v[7].draw }, { "Multiband", multi28 },
            { "Saturation", saturation4().v[0].draw }, { "Distortion", distortion4().v[1].draw }, { "Clipper", clipper().v[5].draw }, { "Waveshaper", a2.v[6].draw },
            { "Chorus", chorus().v[15].draw }, { "Flanger", flanger4().v[4].draw }, { "Phaser", phaser().v[15].draw }, { "Hyper / Dimension", hyper2().v[17].draw },
            { "Bode", flanger2().v[9].draw }, { "Delay", delay2().v[5].draw }, { "Reverb", a2.v[3].draw }, { "Convolve", convolve2().v[7].draw },
            { "Utility", singles().v[2].draw }, { "Splitter L/H", nullptr }, { "Splitter L/M/H", nullptr } } }, {}, true, 160 };
        for (auto& x : g.s.v) g.cells.push_back ({ 0, x, false }); pages.push_back (g);
    }
    else if (round == 4)
    {
        page (flanger4(), both (both (flanger(), flanger2()), flanger3()), { 48, 49, 50, 52 }); page (saturation4(), both (both (saturation(), saturation2()), saturation3()), { 23, 41, 42, 45 }); pages.back().nf = 140;
        page (distortion4(), both (both (distortion(), distortion2()), distortion3()), { 41, 46, 47 });
        const auto a2 = approved2();
        Page g { { "Picked so far", "14 of the 17 effect animations are chosen. Still choosing: Flanger, Saturation and Distortion. The approved icon sits by the name where there is one.", "Multiband is three of the Compressor. Waveshaper: you draw the curve, and the wave takes that shape.", {
            { "Filter", filter3().v[3].draw }, { "EQ", singles().v[0].draw }, { "Compressor", compressor2().v[7].draw }, { "Multiband", multi28 },
            { "Hyper / Dimension", hyper2().v[17].draw }, { "Chorus", chorus().v[15].draw }, { "Phaser", phaser().v[15].draw }, { "Bode", flanger2().v[9].draw },
            { "Delay", delay2().v[5].draw }, { "Reverb", a2.v[3].draw }, { "Convolve", convolve2().v[7].draw }, { "Clipper", clipper().v[5].draw },
            { "Waveshaper", a2.v[6].draw }, { "Utility", singles().v[2].draw } } }, {}, true };
        for (auto& x : g.s.v) g.cells.push_back ({ 0, x, false }); pages.push_back (g);
    }
    else if (round == 3)
    {
        page (filter3(), filter(), { 8, 12 }); page (flanger3(), both (flanger(), flanger2()), { 23, 24, 34, 35 }); page (saturation3(), both (saturation(), saturation2()), { 23 }); page (distortion3(), both (distortion(), distortion2()), { 14, 23 });
        const auto a2 = approved2();
        Page g { { "Picked so far", "13 of the 17 effect animations are chosen. Still choosing: Filter, Flanger, Saturation and Distortion. Multiband is three of the Compressor, one for each band.", "Bode uses Flanger 30. Waveshaper: you draw the curve, and the wave takes that shape.", {
            { "Compressor", compressor2().v[7].draw }, { "Multiband", multi28 }, { "Hyper / Dimension", hyper2().v[17].draw }, { "Chorus", chorus().v[15].draw },
            { "Phaser", phaser().v[15].draw }, { "Bode", flanger2().v[9].draw }, { "Delay", delay2().v[5].draw }, { "Reverb", a2.v[3].draw },
            { "Convolve", convolve2().v[7].draw }, { "Clipper", clipper().v[5].draw }, { "Waveshaper", a2.v[6].draw }, { "EQ", singles().v[0].draw }, { "Utility", singles().v[2].draw } } }, {}, true };
        for (auto& x : g.s.v) g.cells.push_back ({ 0, x, false }); pages.push_back (g);
    }
    else {
    page (filter2(), filter(), { 1, 8, 12 }); page (compressor2(), compressor(), { 1, 8, 20 }); page (hyper2(), hyper(), { 5, 11, 15 }); page (flanger2(), flanger(), { 6, 10, 20 });
    page (delay2(), delay(), {}); page (bode2(), bode(), {}); page (convolve2(), convolve(), {}); page (saturation2(), saturation(), { 8 }); page (distortion2(), distortion(), { 14 });
    { Page g { approved2(), {}, true }; auto& v = g.s.v; v[0].draw = phaser().v[15].draw; v[1].draw = chorus().v[15].draw; v[2].draw = clipper().v[5].draw; v[4].draw = singles().v[0].draw; v[5].draw = singles().v[2].draw; v[7].draw = hyper().v[1].draw; for (auto& x : v) g.cells.push_back ({ 0, x, false }); pages.push_back (g); } }
    juce::File dir (outDir); dir.createDirectory();
    const int cols = 4, cw = 246, ch = 168, st = 138;
    for (int e = from; e < juce::jmin (to, (int) pages.size()); ++e)
    {
        const auto& pg = pages[(size_t) e]; const int nf = pg.nf; const auto& s = pg.s; const int n = (int) pg.cells.size(), rows = (n + cols - 1) / cols;
        std::cout << e << " " << s.name << " " << s.v.size() << std::endl;
        const int Wd = 16 + cols * (cw + 8) + 8, Hd = 96 + rows * (ch + 8) + 8;
        auto fd = dir.getChildFile ("s" + juce::String (e).paddedLeft ('0', 2)); fd.createDirectory();
        juce::Image bg (juce::Image::RGB, Wd, Hd, true);
        {
            juce::Graphics g (bg); g.fillAll (juce::Colour (0xff050506));
            g.setColour (W); g.setFont (heading (24.0f)); g.drawText (s.name, 18, 8, 600, 30, juce::Justification::left);
            g.setColour (W.withAlpha (0.72f)); g.setFont (body (14.0f)); g.drawFittedText (s.how, 18, 38, Wd - 36, 36, juce::Justification::topLeft, 2);
            g.setColour (col.brighter (0.3f)); g.drawText ((pg.picks ? "" : "Turning it up: ") + juce::String (s.turn), 18, 74, Wd - 36, 16, juce::Justification::left);
            for (int i = 0; i < n; ++i)
            {
                const auto& ce = pg.cells[(size_t) i]; if (ce.an.draw == nullptr && (! pg.picks || ce.an.name[0] == 0)) continue;
                const auto c = juce::Rectangle<float> (16.0f + (i % cols) * (cw + 8), 96.0f + (i / cols) * (ch + 8), (float) cw, (float) ch);
                g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (c, 12.0f);
                if (ce.kept) { g.setColour (col.withAlpha (0.55f)); g.drawRoundedRectangle (c.reduced (0.6f), 12.0f, 1.2f); }
                g.setColour (W.withAlpha (0.86f)); g.setFont (body (13.0f, true));
                auto lab = c.withTop (c.getY() + st).reduced (12, 0); const auto ii = icon.find (ce.an.name);
                if (pg.picks && ii != icon.end()) { drawIdea (g, juce::Rectangle<float> (21, 21).withCentre ({ lab.getX() + 10, lab.getCentreY() }), ii->second, col.brighter (0.25f)); lab.removeFromLeft (29); g.setColour (W.withAlpha (0.86f)); }
                if (pg.picks && nf > 80 && ii == icon.end()) { g.setColour (W.withAlpha (0.42f)); g.setFont (body (11.0f)); g.drawText ("icon: still choosing", lab, juce::Justification::centredRight); g.setColour (W.withAlpha (0.86f)); g.setFont (body (13.0f, true)); }
                if (pg.picks && ce.an.draw == nullptr && ii != icon.end()) { drawIdea (g, juce::Rectangle<float> (72, 72).withCentre ({ c.getCentreX(), c.getY() + st * 0.5f + 4 }), ii->second, col); g.setColour (W.withAlpha (0.86f)); }
                g.drawText ((ce.num ? juce::String (ce.num) + "  " : juce::String()) + (ce.kept ? "kept: " : "") + ce.an.name, lab, juce::Justification::centredLeft);
            }
        }
        for (int f = 0; f < nf; ++f)
        {
            if (still && f != 13 * nf / 80 && f != 43 * nf / 80) continue;
            p = (d) f / nf; a = amt (p); J = acc (p) / whole;
            auto im = bg.createCopy(); juce::Graphics g (im); G = &g;
            nightui::drawKnob (g, { (float) Wd - 74, 23 }, 8.0f, (float) a, juce::Colour (0xffb466e0), 0.0f, (float) (PI * 1.25), (float) (PI * 2.75));
            g.setColour (W.withAlpha (0.85f)); g.setFont (body (12.0f, true)); g.drawText (juce::String (juce::roundToInt (a * 100)) + "%", Wd - 58, 15, 46, 16, juce::Justification::left);
            for (int i = 0; i < n; ++i)
            {
                const auto& ce = pg.cells[(size_t) i]; if (ce.an.draw == nullptr) continue;
                const auto c = juce::Rectangle<int> (16 + (i % cols) * (cw + 8), 96 + (i / cols) * (ch + 8), cw, st);
                juce::Graphics::ScopedSaveState ss2 (g); g.reduceClipRegion (c.reduced (3)); g.addTransform (juce::AffineTransform::translation (c.getCentreX() + 0.0f, c.getCentreY() + 2.0f));
                if (pg.picks && nf > 80) p = std::strcmp (ce.an.name, "Saturation") == 0 ? (d) f / nf : fr (2.0 * f / nf);
                ce.an.draw();
            }
            auto file = fd.getChildFile ("f_" + juce::String (f).paddedLeft ('0', 4) + ".png"); file.deleteFile(); juce::FileOutputStream o (file); juce::PNGImageFormat png; png.writeImageToStream (im, o);
        }
    }
    return 0;
}

// ---- the icon ideas: one sheet per effect, each icon large (white) and at the size it has in the list (lit) ----
static void drawIdea (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& layers, juce::Colour c)
{
    const float s = r.getWidth() / 24.0f; const auto tf = juce::AffineTransform::scale (s).translated (r.getX(), r.getY());
    for (auto l : juce::StringArray::fromTokens (layers, ";", ""))
    {
        const auto kind = l.upToFirstOccurrenceOf ("|", false, false); auto path = juce::Drawable::parseSVGPath (l.fromFirstOccurrenceOf ("|", false, false)); path.applyTransform (tf);
        float w = 1.7f, al = 1.0f; bool fill = false;
        if (kind == "f") al = 0.42f; else if (kind == "w") w = 3.2f; else if (kind == "t") w = 1.0f; else if (kind == "d") fill = true;
        else if (kind.startsWith ("a")) al = kind.substring (1).getFloatValue() / 100.0f; else if (kind.startsWith ("e")) { al = kind.substring (1).getFloatValue() / 100.0f; fill = true; }
        g.setColour (c.withMultipliedAlpha (al));
        if (fill) g.fillPath (path); else g.strokePath (path, juce::PathStrokeType (w * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}
int fxIconIdeas (const juce::String& dataFile, const juce::String& outDir)
{
    using namespace ss::ui; juce::ScopedJuceInitialiser_GUI gui; nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4);
    const auto W = juce::Colours::white, purple = juce::Colour (0xffb466e0).brighter (0.35f);
    juce::File dir (outDir); dir.createDirectory();
    juce::StringArray lines; juce::File (dataFile).readLines (lines);
    std::map<juce::String, juce::StringArray> by; juce::StringArray order;
    for (auto& l : lines) if (l.isNotEmpty()) { const auto n = l.upToFirstOccurrenceOf ("\t", false, false); order.addIfNotAlreadyThere (n); by[n].add (l.fromFirstOccurrenceOf ("\t", false, false)); }
    for (auto& n : order)
    {
        // a line is "effect<tab>layers", or "effect<tab>number<tab>kept<tab>layers" with the kept ones first
        struct Ic { juce::String num, art; bool kept; }; std::vector<Ic> ics; int kept = 0;
        for (int i = 0; i < by[n].size(); ++i) { auto f = juce::StringArray::fromTokens (by[n][i], "\t", ""); if (f.size() > 2) ics.push_back ({ f[0], f[2], f[1] == "1" }); else ics.push_back ({ juce::String (i + 1), by[n][i], false }); kept += ics.back().kept; }
        const int cols = 5, cw = 190, ch = 132, top = kept ? ch + 8 : 0, Wd = 16 + cols * (cw + 8) + 8, Hd = 62 + top + (((int) ics.size() - kept + cols - 1) / cols) * (ch + 8) + 8;
        juce::Image im (juce::Image::RGB, Wd * 2, Hd * 2, true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.fillAll (juce::Colour (0xff050506));
        g.setColour (W); g.setFont (heading (24.0f)); g.drawText (n.replace ("-", "/").replace ("Hyper D", "Hyper / D"), 18, 14, 500, 30, juce::Justification::left);
        g.setColour (W.withAlpha (0.5f)); g.setFont (body (13.0f)); g.drawText (kept ? "top row: the ones you liked. big, and at list size" : "big, and at the size it has in the list", Wd - 418, 20, 400, 20, juce::Justification::right);
        int k = 0, m = 0;
        for (auto& ic : ics)
        {
            const int i = ic.kept ? k++ : m++; const auto c = juce::Rectangle<float> (16.0f + (i % cols) * (cw + 8), 62.0f + (ic.kept ? 0 : top) + (i / cols) * (ch + 8), (float) cw, (float) ch);
            g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (c, 12.0f);
            if (ic.kept) { g.setColour (purple.withAlpha (0.5f)); g.drawRoundedRectangle (c.reduced (0.6f), 12.0f, 1.2f); }
            drawIdea (g, juce::Rectangle<float> (66, 66).withCentre ({ c.getX() + 72, c.getCentreY() }), ic.art, W.withAlpha (0.92f));
            drawIdea (g, juce::Rectangle<float> (24, 24).withCentre ({ c.getRight() - 38, c.getCentreY() }), ic.art, purple);
            g.setColour (W.withAlpha (0.8f)); g.setFont (body (13.0f, true)); g.drawText (ic.num, c.reduced (11, 8), juce::Justification::topLeft);
        }
        auto f = dir.getChildFile (n + (ics.back().num == "100" ? " - round 5 icons 81-100.png" : ics.back().num == "80" ? " - round 4 icons 61-80.png" : ics.back().num == "60" ? " - round 3 icons 41-60.png" : ics.back().num == "40" ? " - new icons 21-40.png" : n.startsWith ("Approved") ? ".png" : " - 20 icons.png")); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat png; png.writeImageToStream (im, o);
    }
    return 0;
}
void drawFxIcon (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& layers, juce::Colour c) { drawIdea (g, r, layers, c); }
