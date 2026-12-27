#include "v12.h"
namespace v12
{
using namespace ss::ui;
Snd load (const juce::String& f, double seconds)
{
    juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (juce::File (f))); Snd s;
    if (r) { s.sr = r->sampleRate; s.b.setSize (2, (int) juce::jmin ((juce::int64) (r->sampleRate * seconds), r->lengthInSamples)); s.b.clear(); r->read (&s.b, 0, s.b.getNumSamples(), 0, true, true); } return s;
}
juce::Font bf (d size, bool bold) { return body ((float) size, bold); }  juce::Font hf (d size) { return heading ((float) size); }
void word (juce::Graphics& g, const juce::String& t, R r, juce::Font f, juce::Colour c, juce::Justification j) { g.setFont (f); g.setColour (c); g.drawText (t, r, j, false); }
float wordW (const juce::String& t, juce::Font f) { return juce::GlyphArrangement::getStringWidth (f, t); }
void knob (juce::Graphics& g, d x, d y, d rad, const juce::String& name, const juce::String& value, d v, juce::Colour c, d hover)
{
    rad *= 1 + .07 * hover;
    nightui::drawKnob (g, pt (x, y), (float) rad, (float) v, c, (float) hover, (float) (PI * 1.25), (float) (PI * 2.75));
    word (g, name, R (160, 18).withCentre (pt (x, y - rad * 1.75 - 11)), bf (13, hover > .4), W (.6 + .38 * hover), M);
    word (g, value, R (160, 18).withCentre (pt (x, y + rad * 1.75 + 9)), bf (13, true), hover > .4 ? lit (c) : W (.92), M);
}
void fader (juce::Graphics& g, R r, const juce::String& name, const juce::String& value, d v, juce::Colour c)
{
    word (g, name, r.withHeight (14), bf (12), W (.6)); word (g, value, r.withHeight (14), bf (12, true), W (.92), Rt);
    const float y = r.getY() + 27, x = r.getX() + 6 + (float) v * (r.getWidth() - 12);
    g.setColour (W (.11)); g.fillRoundedRectangle (r.getX(), y - 1.5f, r.getWidth(), 3, 1.5f); g.setColour (c); g.fillRoundedRectangle (r.getX(), y - 1, x - r.getX(), 2.2f, 1.1f);
    const R cap = R (11, 19).withCentre (pt (x, y)); g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb9babd), cap.getTopLeft(), juce::Colour (0xff6c6d71), cap.getBottomLeft(), false)); g.fillRoundedRectangle (cap, 2.4f);
    g.setColour (juce::Colour (0xff3a3b3e)); for (int i = -1; i <= 1; i += 2) g.fillRect (cap.getX() + 2, y + i * 5 - .5f, 7.0f, 1.0f); g.setColour (c.brighter (.6f)); g.fillRect (cap.getX() + 1, y - .8f, 9.0f, 1.7f);
}
void chevron (juce::Graphics& g, d x, d y, juce::Colour c, bool down) { juce::Path q; q.startNewSubPath (pt (x - 5, y - (down ? 2.5 : -2.5))); q.lineTo (pt (x, y + (down ? 3 : -3))); q.lineTo (pt (x + 5, y - (down ? 2.5 : -2.5))); g.setColour (c); g.strokePath (q, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
void cursor (juce::Graphics& g, d x, d y, d s)
{
    juce::Path q; q.startNewSubPath (0, 0); for (auto z : { pt (0, 16.5), pt (3.9, 12.9), pt (6.6, 19), pt (9.3, 17.8), pt (6.7, 11.9), pt (11.8, 11.9) }) q.lineTo (z); q.closeSubPath();
    q.applyTransform (juce::AffineTransform::scale ((float) s).translated ((float) x, (float) y)); g.setColour (juce::Colours::white); g.fillPath (q); g.setColour (juce::Colours::black); g.strokePath (q, juce::PathStrokeType (1.1f));
}
void wave (juce::Graphics& g, R r, const juce::AudioBuffer<float>& b, d sr, d from, d secs, d scale, juce::Colour c, bool on, d alpha)
{
    const int n = (int) (r.getWidth() * 2), off = (int) (from * sr), N = (int) (secs * sr); std::vector<float> lo ((size_t) n), hi ((size_t) n); float carry = 0;
    for (int i = 0; i < n; ++i)
    {
        const int a0 = off + (int) ((juce::int64) N * i / n), a1 = juce::jmax (a0 + 1, off + (int) ((juce::int64) N * (i + 1) / n)); float l = carry, h = carry;
        for (int k = a0; k < a1 && k < b.getNumSamples(); ++k) { const float v = b.getSample (0, k); l = juce::jmin (l, v); h = juce::jmax (h, v); carry = v; } if (a0 >= b.getNumSamples()) l = h = carry = 0;
        lo[(size_t) i] = l; hi[(size_t) i] = h;
    }
    auto y = [&] (float v) { return r.getCentreY() - (float) (juce::jlimit (-1.0, 1.0, v * scale) * r.getHeight() * .48); };
    juce::Path body, up; body.startNewSubPath (r.getX(), r.getCentreY()); for (int i = 0; i < n; ++i) body.lineTo (r.getX() + i * .5f, y (juce::jmax (0.0f, hi[(size_t) i]))); body.lineTo (r.getRight(), r.getCentreY()); for (int i = n; --i >= 0;) body.lineTo (r.getX() + i * .5f, y (juce::jmin (0.0f, lo[(size_t) i]))); body.closeSubPath();
    g.setColour (c.withMultipliedAlpha ((float) ((on ? .30 : .16) * alpha))); g.fillPath (body);
    for (int i = 0; i < n; ++i) { const float a0 = y (hi[(size_t) i]), z = y (lo[(size_t) i]); i ? up.lineTo (r.getX() + i * .5f, a0) : up.startNewSubPath (r.getX(), a0); up.lineTo (r.getX() + i * .5f, z); }
    if (on) { g.setColour (c.withMultipliedAlpha ((float) (.14 * alpha))); g.strokePath (up, juce::PathStrokeType (3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    g.setColour (c.withMultipliedAlpha ((float) ((on ? .95 : .34) * alpha))); g.strokePath (up, juce::PathStrokeType (on ? 1.2f : 1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
std::vector<float> spectrum (const Snd& s, d at, int points)
{
    constexpr int order = 13, n = 1 << order; static juce::dsp::FFT fft (order); std::vector<float> a ((size_t) n * 2, 0.0f); const int off = (int) (at * s.sr) - n / 2;
    for (int i = 0; i < n; ++i) { const int k = off + i; if (k >= 0 && k < s.b.getNumSamples()) a[(size_t) i] = (float) (s.b.getSample (0, k) * (.5 - .5 * cos (TAU * i / n))); }
    fft.performFrequencyOnlyForwardTransform (a.data()); std::vector<float> o;
    for (int i = 0; i < points; ++i)
    {
        const d f0 = 20 * pow (1000.0, (i - .5) / (points - 1)), f1 = 20 * pow (1000.0, (i + .5) / (points - 1)), x0 = f0 / s.sr * n, x1 = f1 / s.sr * n; d v = 0;
        if (x1 - x0 < 1.5) { const d x = (x0 + x1) / 2; const int k = (int) x; v = mix (a[(size_t) k], a[(size_t) k + 1], x - k); } else for (int k = (int) x0; k <= (int) x1 && k < n / 2; ++k) v = mx (v, a[(size_t) k]);
        o.push_back ((float) cl ((20 * std::log10 (v / (n / 4) + 1e-6) + 4.5 * std::log2 ((f0 + 1) / 1000) * .6 + 66) / 66));
    }
    for (int k = 0; k < 2; ++k) { auto w = o; for (size_t i = 1; i + 1 < o.size(); ++i) o[i] = (w[i - 1] + 2 * w[i] + w[i + 1]) / 4; }
    return o;
}
void savePng (const juce::Image& im, const juce::File& f) { f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat png; png.writeImageToStream (im, o); }
void Frames::add (const juce::Image& im) { savePng (im, dir.getChildFile (juce::String (n++).paddedLeft ('0', 4) + ".png")); }
juce::Image canvas (int w, int h, d s) { return juce::Image (juce::Image::RGB, juce::roundToInt (w * s), juce::roundToInt (h * s), true); }
void inBox (juce::Graphics& g, R b, juce::Colour c, const std::function<void()>& draw, d rad, d zoom)
{
    g.setColour (boxC); g.fillRoundedRectangle (b, (float) rad); juce::Graphics::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (b, (float) rad); g.reduceClipRegion (clip);
    G = &g; col = c.brighter (0.12f); g.addTransform (juce::AffineTransform::scale ((float) (juce::jmax (b.getWidth() / 246.0f, b.getHeight() / 138.0f) * zoom)).translated (b.getCentreX(), b.getCentreY())); draw();
}
}
namespace v15 { int films (const juce::File& out, const juce::String& what); int others (const juce::File& out, const juce::String& what); int more (const juce::File&, const juce::StringArray&); int signs (const juce::File&, const juce::StringArray&), places (const juce::File&, const juce::StringArray&); int icons (const juce::File&, const juce::StringArray&), plumes (const juce::File&, const juce::StringArray&), louder (const juce::File&, const juce::StringArray&); }
int v12Mock (const juce::String& outDir, const juce::String& what)
{
    juce::ScopedJuceInitialiser_GUI gui; ss::ui::nightMode() = true; ss::ui::nightOldWidgetsForMockups() = false; ss::ui::setLook (4);
    const juce::File out (outDir); out.createDirectory();
    if (what.startsWith ("v15edit|") || what.startsWith ("v15names|")) return v15::others (out, what);
    if (what.startsWith ("v15more|")) return v15::more (out, juce::StringArray::fromTokens (what, "|", ""));
    if (what.startsWith ("v15signs|")) return v15::signs (out, juce::StringArray::fromTokens (what, "|", "")); if (what.startsWith ("v15place|")) return v15::places (out, juce::StringArray::fromTokens (what, "|", ""));
    if (what.startsWith ("v15icons|")) return v15::icons (out, juce::StringArray::fromTokens (what, "|", "")); if (what.startsWith ("v15filter|")) return v15::plumes (out, juce::StringArray::fromTokens (what, "|", "")); if (what.startsWith ("v15loud|")) return v15::louder (out, juce::StringArray::fromTokens (what, "|", ""));
    if (what.startsWith ("v15|")) return v15::films (out, what);
    if (what.startsWith ("icons|")) return v12::icons14 (out, what); if (what.startsWith ("metal|")) return v12::metal14 (out, what); if (what.startsWith ("words|")) return v12::words14 (out, what); if (what.startsWith ("pages|")) return v12::pages14 (out, what); if (what.startsWith ("arrows|")) return v12::arrows14 (out, what); if (what.startsWith ("hits|")) return v12::hits14 (out, what); if (what.startsWith ("adv")) return v12::advs (out, what); if (what.startsWith ("again")) return v12::rooms13b (out, what); if (what.startsWith ("third")) return v12::rooms13c (out, what); if (what.startsWith ("fourth")) return v12::rooms13d (out, what); if (what.startsWith ("satur")) return v12::satur (out, what); if (what.startsWith ("rooms")) return v12::rooms13 (out, what); if (what.startsWith ("ambient")) return v12::ambients (out, what); if (what.startsWith ("water")) return v12::waters (out, what); if (what.startsWith ("moves")) return v12::moves (out, what); if (what.startsWith ("caps")) return v12::caps (out, what); if (what.startsWith ("knobs20")) return v12::knobs20 (out, what); if (what.startsWith ("modes")) return v12::distModes (out, what); if (what.startsWith ("fire")) return v12::fires (out, what); if (what.startsWith ("rooms")) return v12::rooms (out, what); if (what.startsWith ("multi") || what.startsWith ("util")) return v12::multis (out, what); if (what.startsWith ("react")) return v12::reacts (out, what); if (what.startsWith ("base")) return v12::dists (out, what); if (what == "delay2") return v12::delays (out); if (what.startsWith ("light") || what == "pool") return v12::lights (out, what); if (what.startsWith ("verb")) return v12::verbs (out, what); if (what.startsWith ("anim")) return v12::anims (out, what); return v12::pages (out, what);
}
