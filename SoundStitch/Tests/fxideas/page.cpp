// V11 FX page mockup: the real page underneath, with the icons in the rows and the new editor (icon + name, knobs left, animation, waveform)
#include "kit.h"
#include "../../Source/NightIcons.h"
#include "../../Source/Effects.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <map>
#include <functional>
namespace fxi { Set filter3(), compressor2(), hyper2(), flanger2(), delay2(), convolve2(), saturation4(), distortion4(), flanger4(), approved2(); void multi28(); }
void drawFxIcon (juce::Graphics&, juce::Rectangle<float>, const juce::String& layers, juce::Colour);
namespace
{
using namespace fxi;
std::map<juce::String, juce::String> icons;
std::map<juce::String, std::function<void()>> anims;
struct Snd { juce::AudioBuffer<float> b; double sr = 44100; };
Snd load (const juce::String& f) { juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (juce::File (f))); Snd s; if (r) { s.sr = r->sampleRate; s.b.setSize (2, (int) juce::jmin ((juce::int64) (r->sampleRate * 2.5), r->lengthInSamples)); s.b.clear(); r->read (&s.b, 0, s.b.getNumSamples(), 0, true, true); } return s; }
// which knob the animation follows, and how much of the sound the waveform box shows
int mainKnob (const juce::String& t) { return t == "Clipper" || t == "Convolve" ? 2 : t == "Multiband" || t == "Chorus" || t == "Flanger" || t == "Phaser" || t == "Delay" ? 1 : 0; }
d span (const juce::String& t) { return t == "Reverb" || t == "Convolve" ? 1.1 : t == "Delay" ? 1.4 : t == "Compressor" || t == "Multiband" || t == "Utility" ? .5 : .13; }
void wave (juce::Graphics& g, juce::Rectangle<float> r, const juce::AudioBuffer<float>& b, d sr, d secs, d scale, juce::Colour c, bool lit)
{
    const int n = (int) (r.getWidth() * 2), N = (int) (secs * sr); juce::Path up, body; std::vector<float> lo ((size_t) n), hi ((size_t) n);
    for (int i = 0; i < n; ++i) { float l = 0, h = 0; const int a0 = (int) ((juce::int64) N * i / n), a1 = juce::jmax (a0 + 1, (int) ((juce::int64) N * (i + 1) / n)); bool first = true; for (int k = a0; k < a1 && k < b.getNumSamples(); ++k) { const float v = b.getSample (0, k); if (first) { l = h = v; first = false; } else { l = juce::jmin (l, v); h = juce::jmax (h, v); } } lo[(size_t) i] = l; hi[(size_t) i] = h; }
    auto y = [&] (float v) { return r.getCentreY() - (float) (juce::jlimit (-1.0, 1.0, v * scale) * r.getHeight() * 0.47); };
    body.startNewSubPath (r.getX(), r.getCentreY()); for (int i = 0; i < n; ++i) body.lineTo (r.getX() + i * 0.5f, y (juce::jmax (0.0f, hi[(size_t) i]))); body.lineTo (r.getRight(), r.getCentreY()); for (int i = n; --i >= 0;) body.lineTo (r.getX() + i * 0.5f, y (juce::jmin (0.0f, lo[(size_t) i]))); body.closeSubPath();
    g.setColour (c.withMultipliedAlpha (lit ? 0.30f : 0.16f)); g.fillPath (body);
    for (int i = 0; i < n; ++i) { const float a = y (hi[(size_t) i]), z = y (lo[(size_t) i]); i ? up.lineTo (r.getX() + i * 0.5f, (a + z) * 0.5f) : up.startNewSubPath (r.getX(), (a + z) * 0.5f); if (std::abs (z - a) > 1.2f) { up.startNewSubPath (r.getX() + i * 0.5f, a); up.lineTo (r.getX() + i * 0.5f, z); } }
    if (lit) { g.setColour (c.withMultipliedAlpha (0.16f)); g.strokePath (up, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    g.setColour (c.withMultipliedAlpha (lit ? 0.95f : 0.30f)); g.strokePath (up, juce::PathStrokeType (lit ? 1.3f : 1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
struct Strip { std::unique_ptr<ss::Effect> fx; const Snd* snd; juce::Colour c; juce::String where; juce::AudioBuffer<float> wet; d lastV = -1, scale = 1; };
Strip make (const juce::String& type, const Snd& s, juce::Colour c, const juce::String& where) { Strip x; x.fx = ss::createEffect (type); x.snd = &s; x.c = c; x.where = where; for (auto& q : x.fx->params) if (q.name == "MIX" && q.value < .5f) q.value = .55f; return x; }      // a bit more mix than it loads with, so the change can be seen
// amount 0..1 turns the main knob from its lowest to a strong setting
void setAmount (Strip& s, d amount)
{
    auto& f = *s.fx; if (f.isEq()) { auto& q = static_cast<ss::EqEffect&> (f); q.bands[1].on = true; q.bands[1].type = ss::EqBand::bell; q.bands[1].freq = 90; q.bands[1].gain = (float) (6 * amount); q.bands[1].q = 1.2f; q.bands[3].on = true; q.bands[3].type = ss::EqBand::bell; q.bands[3].freq = 900; q.bands[3].gain = (float) (-9 * amount); q.bands[3].q = 1.0f; q.selected = 1; }
    else if (! f.params.empty()) { const auto t = f.type; const d v = t == "Filter" ? 1 - .72 * amount : t == "Compressor" ? 1 - .8 * amount : .02 + .8 * amount; f.params[(size_t) mainKnob (t)].setNormalised ((float) v); if (t == "Compressor") f.params[2].value = (float) juce::jmin (24.0, 3 + 19 * amount); }
    if (std::abs (amount - s.lastV) < 0.004) return; s.lastV = amount;
    s.wet.makeCopyOf (s.snd->b); f.process (s.wet, s.snd->sr); const d n = span (f.type) * s.snd->sr; const float pk = juce::jmax (s.wet.getMagnitude (0, juce::jmin (s.wet.getNumSamples(), (int) n)), s.snd->b.getMagnitude (0, juce::jmin (s.snd->b.getNumSamples(), (int) n))); s.scale = 1 / juce::jmax (0.05f, pk);
}
// the editor: r is the whole strip; pNow / aNow drive the animation
void editor (juce::Graphics& g, juce::Rectangle<float> r, Strip& s, d pNow, d aNow, d jNow)
{
    using namespace ss::ui; auto& f = *s.fx; const auto W = juce::Colours::white; const auto lit = s.c.brighter (0.25f);
    auto top = r.removeFromTop (44);
    drawFxIcon (g, juce::Rectangle<float> (32, 32).withCentre ({ top.getX() + 18, top.getCentreY() }), icons[f.type], lit);
    g.setColour (lit); g.setFont (heading (26.0f)); g.drawText (f.type, top.withTrimmedLeft (48), juce::Justification::centredLeft);
    const float nw = juce::GlyphArrangement::getStringWidth (heading (26.0f), f.type);
    g.setColour (W.withAlpha (0.45f)); g.setFont (body (13.0f)); g.drawText ("on " + s.where, top.withTrimmedLeft (48 + nw + 14).translated (0, 3), juce::Justification::centredLeft);
    auto right = top; g.setColour (lit); g.setFont (body (14.0f, true)); g.drawText ("On", right.removeFromRight (44), juce::Justification::centred);
    if (f.modes.size() > 1) { auto m = right.removeFromRight (130); juce::Path ch; const float x = m.getRight() - 18, y = m.getCentreY(); ch.startNewSubPath (x - 5, y - 2.5f); ch.lineTo (x, y + 3); ch.lineTo (x + 5, y - 2.5f); g.setColour (W.withAlpha (0.8f)); g.strokePath (ch, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (W.withAlpha (0.92f)); g.drawText (f.modes[f.mode], m.withTrimmedRight (34), juce::Justification::centredRight); }
    r.removeFromTop (8);
    auto wv = r.removeFromRight (r.getHeight() * 1.86f); r.removeFromRight (20); auto an = r.removeFromRight (r.getHeight() * 246 / 138.0f); r.removeFromRight (26);
    // the knobs, on the left
    struct K { juce::String n, t; float v; }; std::vector<K> ks;
    if (f.isEq()) { auto& b = static_cast<ss::EqEffect&> (f).bands[1]; ks = { { "Freq", "90 Hz", .22f }, { "Gain", "+" + juce::String (b.gain, 1) + " dB", .5f + b.gain / 36 }, { "Q", "1.20", .45f } }; }
    else for (auto& pr : f.params) ks.push_back ({ pr.name, pr.text(), pr.normalised() });
    const int n = (int) ks.size(), per = n <= 4 ? n : (n + 1) / 2, rows = n <= 4 ? 1 : 2; const float kw = juce::jmin (112.0f, r.getWidth() / juce::jmax (1, per)), kh = rows == 1 ? 130.0f : r.getHeight() / 2, rad = rows == 1 ? 27.0f : 20.0f;
    for (int i = 0; i < n; ++i)
    {
        const auto c = juce::Rectangle<float> (r.getX() + (i % per) * kw, r.getY() + (rows == 1 ? (r.getHeight() - kh) / 2 : 0) + (i / per) * kh, kw, kh); const bool main = i == (f.isEq() ? 1 : mainKnob (f.type));
        nightui::drawKnob (g, { c.getCentreX(), c.getCentreY() }, rad, ks[(size_t) i].v, s.c, main ? 0.6f : 0.0f, (float) (PI * 1.25), (float) (PI * 2.75));
        g.setColour (W.withAlpha (main ? 0.95f : 0.6f)); g.setFont (body (12.5f, main)); g.drawText (lookText (ks[(size_t) i].n.toUpperCase()), c.withHeight (18).withY (c.getCentreY() - rad - 32), juce::Justification::centred);
        g.setColour (main ? lit : W.withAlpha (0.92f)); g.setFont (body (13.0f, true)); g.drawText (ks[(size_t) i].t, c.withHeight (18).withY (c.getCentreY() + rad + 14), juce::Justification::centred);
    }
    // the animation box
    const juce::Colour box (0xff08080a);
    g.setColour (box); g.fillRoundedRectangle (an, 14.0f);
    { juce::Graphics::ScopedSaveState ss_ (g); juce::Path clip; clip.addRoundedRectangle (an, 14.0f); g.reduceClipRegion (clip); G = &g; col = s.c.brighter (0.12f); p = pNow; a = aNow; J = jNow; g.addTransform (juce::AffineTransform::scale (an.getHeight() / 138.0f).translated (an.getCentreX(), an.getCentreY())); anims[f.type](); }
    // the waveform box: grey = before, colour = after
    g.setColour (box); g.fillRoundedRectangle (wv, 14.0f); auto wr = wv.reduced (14, 16);
    g.setColour (W.withAlpha (0.10f)); g.fillRect (wr.withHeight (1).withY (wr.getCentreY()));
    wave (g, wr, s.snd->b, s.snd->sr, span (f.type), s.scale, W, false); wave (g, wr, s.wet, s.snd->sr, span (f.type), s.scale, s.c.brighter (0.2f), true);
}
}
int fxPageMock (const juce::String& basePng, const juce::String& outDir, const juce::String& what)
{
    using namespace ss::ui; juce::ScopedJuceInitialiser_GUI gui; nightMode() = true; nightOldWidgetsForMockups() = false; setLook (4);
    const auto W = juce::Colours::white; const juce::Colour cA (0xffe4574e), cB (0xff5fb3d9), cC (0xffb466e0);
    { juce::StringArray l; juce::File ("/tmp/approved_icons.txt").readLines (l); for (auto& x : l) icons[x.upToFirstOccurrenceOf ("\t", false, false)] = x.fromFirstOccurrenceOf ("\t", false, false); }
    static const Set f3 = filter3(), c2 = compressor2(), h2 = hyper2(), g2 = flanger2(), d2 = delay2(), v2 = convolve2(), s4 = saturation4(), x4 = distortion4(), g4 = flanger4(), a2 = approved2(), sg_ = singles(), ph = phaser(), cr = chorus(), cp = clipper();
    anims = { { "Filter", f3.v[3].draw }, { "EQ", sg_.v[0].draw }, { "Compressor", c2.v[7].draw }, { "Multiband", multi28 }, { "Saturation", s4.v[0].draw }, { "Distortion", x4.v[1].draw }, { "Clipper", cp.v[5].draw }, { "Waveshaper", a2.v[6].draw }, { "Chorus", cr.v[15].draw },
              { "Flanger", g4.v[4].draw }, { "Phaser", ph.v[15].draw }, { "Hyper / Dimension", h2.v[17].draw }, { "Bode", g2.v[9].draw }, { "Delay", d2.v[5].draw }, { "Reverb", a2.v[3].draw }, { "Convolve", v2.v[7].draw }, { "Utility", sg_.v[2].draw } };
    const Snd A = load ("/tmp/mocksnd/F1LTHY LUKRATIVE KICK AVALANCHE.wav"), B = load ("/tmp/mocksnd/808 - Spinz 2020.wav");
    juce::File dir (outDir); dir.createDirectory(); auto save = [] (const juce::Image& im, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat png; png.writeImageToStream (im, o); };
    if (what == "params") { for (auto& e : ss::effectList()) { auto f = ss::createEffect (e.name); std::cout << e.name << " [" << f->modes.joinIntoString (",") << "]:"; for (auto& q : f->params) std::cout << " " << q.name << "=" << q.text(); std::cout << std::endl; } return 0; }
    if (what == "all")
    {   // every effect's editor, one under the other
        std::vector<juce::String> t; for (auto& e : ss::effectList()) if (! e.name.startsWith ("Splitter")) t.push_back (e.name);
        const int w = 1372, h = 300, per = 9;
        for (int pg = 0; pg * per < (int) t.size(); ++pg)
        {
            const int n = juce::jmin (per, (int) t.size() - pg * per); juce::Image im (juce::Image::RGB, w + 60, n * (h + 34) + 30, true); juce::Graphics g (im); g.fillAll (juce::Colours::black);
            for (int i = 0; i < n; ++i) { auto s = make (t[(size_t) (pg * per + i)], B, cC, "Combined Sound"); setAmount (s, .85); if (i) { g.setColour (W.withAlpha (0.09f)); g.fillRect (30, 14 + i * (h + 34), w, 1); } editor (g, juce::Rectangle<float> (30, 28.0f + i * (h + 34), (float) w, (float) h), s, .53, 1, .55); }
            save (im, dir.getChildFile ("FX editor - every effect " + juce::String (pg + 1) + ".png"));
        }
        return 0;
    }
    if (what == "menu")
    {
        const int WW = 1060, HH = 600; juce::Image im (juce::Image::RGB, WW * 2, HH * 2, true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.fillAll (juce::Colours::black);
        g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (16, 16, WW - 32, HH - 32, 14); g.setColour (W.withAlpha (0.5f)); g.setFont (body (12.0f)); g.drawText ("Add an effect", 40, 30, 200, 16, juce::Justification::left);
        int e = 0; for (auto& x : ss::effectList())
        {
            const int c = e < 10 ? 0 : 1, row = e < 10 ? e : e - 10; const float X = 40.0f + c * 500, Y = 58.0f + row * 52; const bool hov = x.name == "Flanger";
            drawFxIcon (g, juce::Rectangle<float> (30, 30).withCentre ({ X + 15, Y + 14 }), icons[x.name], hov ? cC.brighter (0.4f) : W.withAlpha (0.88f));
            g.setColour (hov ? cC.brighter (0.4f) : W.withAlpha (0.92f)); g.setFont (body (15.5f, true)); g.drawText (x.name, (int) X + 48, (int) Y + 4, 200, 20, juce::Justification::left);
            g.setColour (W.withAlpha (0.45f)); g.setFont (body (12.5f)); g.drawText (x.description, (int) X + 200, (int) Y + 4, 240, 20, juce::Justification::right); ++e;
        }
        save (im, dir.getChildFile ("Add an effect menu.png")); return 0;
    }
    // the page in use: "page" = every frame of the tour, "still" = one frame per effect
    auto base = juce::ImageFileFormat::loadFrom (juce::File (basePng)); const bool still = what == "still"; const float sc = still ? 2.0f : 1.0f; const int top = 62, PW = 1440, PH = 900 - top;
    struct Ro { const char* n; int chain; }; const std::vector<Ro> rows { { "Distortion", 0 }, { "Saturation", 0 }, { "Clipper", 0 }, { "Filter", 1 }, { "Chorus", 1 }, { "Compressor", 2 }, { "Flanger", 2 }, { "Reverb", 2 } };
    const std::vector<int> tour { 0, 1, 3, 5, 6, 7 }; const float colX[] { 34, 506, 978 }; const juce::Colour cs[] { cA, cB, cC }; const char* wh[] { "Sound A", "Sound B", "Combined Sound" };
    auto amt = [] (d x) { return x < .08 ? 0 : x < .5 ? sm ((x - .08) / .42) : x < .84 ? 1 : 1 - .0 * sm ((x - .84) / .16); };
    const int nf = 56; int frame = 0; juce::Image bs = base.rescaled ((int) (PW * sc), (int) (900 * sc), juce::Graphics::highResamplingQuality); const auto bgc = base.getPixelAt (1440, 1000);
    for (int ti : tour)
    {
        const auto& ro = rows[(size_t) ti]; auto s = make (ro.n, ro.chain == 0 ? A : B, cs[ro.chain], wh[ro.chain]); d acc = 0;
        for (int f = 0; f < nf; ++f)
        {
            const d u = (d) f / nf, am = amt (u); acc += am / nf; if (still && f != 40) continue; setAmount (s, still ? .85 : am * .85);
            juce::Image im (juce::Image::RGB, (int) (PW * sc), (int) (PH * sc), true); juce::Graphics g (im); g.drawImageAt (bs, 0, -(int) (top * sc)); g.addTransform (juce::AffineTransform::scale (sc).translated (0, -(top * sc)));
            g.setColour (bgc); g.fillRect (0, 228, PW, 900 - 228);
            int cnt[3] { 0, 0, 0 };
            for (int i = 0; i < (int) rows.size(); ++i)
            {
                const auto& r2 = rows[(size_t) i]; const float X = colX[r2.chain], Y = 247.0f + 40 * cnt[r2.chain]++; const auto c = cs[r2.chain]; const bool sel = i == ti; auto e = ss::createEffect (r2.n);
                drawGlow (g, { X + 17, Y }, 10, c, 0.4f); g.setColour (c); g.fillEllipse (X + 12, Y - 5, 10, 10);
                drawFxIcon (g, juce::Rectangle<float> (23, 23).withCentre ({ X + 47, Y }), icons[r2.n], sel ? c.brighter (0.35f) : W.withAlpha (0.8f));
                g.setColour (sel ? c.brighter (0.35f) : W.withAlpha (0.95f)); g.setFont (heading (17.0f)); g.drawText (r2.n, juce::Rectangle<float> (X + 68, Y - 12, 220, 24), juce::Justification::centredLeft);
                g.setColour (W.withAlpha (0.45f)); g.setFont (body (11.5f)); if (e->modes.size() > 0) g.drawText (e->modes[e->mode], juce::Rectangle<float> (X + 250, Y - 10, 148, 20), juce::Justification::centredRight);
                for (int q = 0; q < 6; ++q) g.fillEllipse (X + 412 + (q % 2) * 6.0f, Y - 6 + (q / 2) * 5.0f, 1.8f, 1.8f);
            }
            for (int c = 0; c < 3; ++c) { const juce::Rectangle<float> r3 (colX[c] + 330, 206, 100, 20); g.setColour (bgc); g.fillRect (r3); g.setColour (W.withAlpha (0.45f)); g.setFont (body (11.5f)); g.drawText (juce::String (cnt[c]) + (cnt[c] == 1 ? " effect" : " effects"), r3.withTrimmedRight (2), juce::Justification::centredRight); }
            for (int c = 0; c < 3; ++c) { const float X = colX[c] + 214, Y = 249.0f + 40 * cnt[c]; g.setColour (W.withAlpha (0.6f)); g.fillRect (X - 5, Y - 1, 11.0f, 2.0f); g.fillRect (X - .5f, Y - 5.5f, 2.0f, 11.0f); }
            editor (g, { 34, 556, 1372, 310 }, s, still ? .53 : fr (u * nf / 80.0), still ? 1 : am, still ? .55 : acc);
            save (im, dir.getChildFile (still ? "FX page - " + juce::String (ro.n) + ".png" : "p_" + juce::String (frame).paddedLeft ('0', 4) + ".png")); ++frame;
        }
    }
    return 0;
}
