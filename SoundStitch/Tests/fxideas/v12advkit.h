// The kit of the Advanced and Settings mockups (included inside a namespace by v12adv and v12adv2)
using ss::ui::Fader; using S = juce::String;
juce::Colour hsv (d h, d s, d v, d a) { return juce::Colour::fromHSV ((float) h, (float) s, (float) v, (float) a); }
struct Ctl { const char* name; const char* value; d v; };
const Ctl stA[] { { "Start", "1.1 ms", .06 }, { "Keep", "34.4 ms", .34 }, { "Fade", "6.0 ms", .30 }, { "Pitch", "-9.3 st", .31 }, { "Hit rise", "1.0 ms", .12 }, { "Hit ends", "6.0 ms", .26 }, { "Sense", "70 %", .70 }, { "Width", "100 %", .50 } };
const Ctl stB[] { { "Start", "15.1 ms", .22 }, { "Length", "All", 1 }, { "Pitch", "-0.1 st", .50 }, { "Hit rise", "1.0 ms", .12 }, { "Hit ends", "11.0 ms", .36 }, { "Sense", "70 %", .70 }, { "Width", "100 %", .50 } };
const Ctl blA[] { { "Start", "0.0 ms", 0 }, { "Length", "All", 1 }, { "Pitch", "+2.7 st", .56 }, { "Dry", "50 %", .5 }, { "Width", "100 %", .5 } };
const Ctl blB[] { { "Start", "0.0 ms", 0 }, { "Length", "All", 1 }, { "Pitch", "+11.9 st", .75 }, { "Dry", "50 %", .5 }, { "Width", "100 %", .5 } };
const Ctl env[] { { "Attack", "6.0 ms", .14 }, { "Decay", "120 ms", .42 }, { "Sustain", "45 %", .45 }, { "Release", "300 ms", .52 }, { "Tone", "8 kHz", .74 } };
// the plugin's own slider: x, the line's height, how wide
void slide (juce::Graphics& g, d x, d y, d w, const Ctl& c, juce::Colour col, d text = 12.5) { Fader f (c.name, [&c] (double) { return S (c.value); }); f.setRange (0, 1); f.setValue (c.v, juce::dontSendNotification); f.colour = col; f.textSize = (float) text; f.setSize ((int) w, 44); juce::Graphics::ScopedSaveState k (g); g.addTransform (juce::AffineTransform::translation ((float) x, (float) (y - 30))); f.paint (g); }
void number (juce::Graphics& g, d x, d y, d w, const Ctl& c, juce::Colour col, bool on = false) { word (g, c.name, R ((float) x, (float) y - 17, (float) w, 16), bf (12.5), W (.50), M); word (g, c.value, R ((float) x, (float) y, (float) w, 20), bf (15, true), on ? lit (col) : W (.92), M); }
// from A to B, with a mark in the middle
void ab (juce::Graphics& g, d x, d y, d w, const char* name, const char* value, d v, juce::Colour a = cA, juce::Colour b = cB, const char* l = "A", const char* r = "B") { Fader f (name, [value] (double) { return S (value); }); f.setRange (0, 1); f.setValue (v, juce::dontSendNotification); f.from = a; f.to = b; f.middleMark = true; f.leftEnd = l; f.rightEnd = r; f.leftColour = a; f.rightColour = b; f.textSize = 12.5f; f.setSize ((int) w, 44); juce::Graphics::ScopedSaveState k (g); g.addTransform (juce::AffineTransform::translation ((float) x, (float) (y - 30))); f.paint (g); }
d words (juce::Graphics& g, d x, d y, std::initializer_list<const char*> t, std::initializer_list<int> on, juce::Colour c, d size = 14, d gap = 24) { int i = 0; for (auto* s : t) { bool l = false; for (int o : on) l = l || o == i; const auto f = bf (size, l); const d w = wordW (s, f); word (g, s, R ((float) x, (float) y - 12, (float) w + 4, 24), f, l ? lit (c) : W (.55)); x += w + gap; ++i; } return x; }
void dot (juce::Graphics& g, d x, d y, bool on, juce::Colour c) { if (on) { g.setColour (c.withAlpha (.22f)); g.fillEllipse (R (15, 15).withCentre (pt (x, y))); g.setColour (lit (c)); g.fillEllipse (R (9, 9).withCentre (pt (x, y))); } else { g.setColour (W (.35)); g.drawEllipse (R (8.4f, 8.4f).withCentre (pt (x, y)), 1.3f); } }
void toggle (juce::Graphics& g, d x, d y, const char* t, bool on, juce::Colour c, d size = 14) { dot (g, x + 5, y, on, c); word (g, t, R ((float) x + 20, (float) y - 12, 260, 24), bf (size, on), W (on ? .92 : .5)); }
void head (juce::Graphics& g, d x, d y, const char* t, juce::Colour c, d size = 22) { word (g, t, R ((float) x, (float) y - 16, 400, 32), ss::ui::light ((float) size), c); }
void step (juce::Graphics& g, d x, d y, d w, const char* t, juce::Colour c = W (.92)) { auto ar = [&] (d X, d s) { juce::Path p; p.startNewSubPath (pt (X - 2.8 * s, y - 5.5)); p.lineTo (pt (X + 2.8 * s, y)); p.lineTo (pt (X - 2.8 * s, y + 5.5)); g.setColour (W (.55)); g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }; ar (x + 8, -1); ar (x + w - 8, 1); word (g, t, R ((float) x + 14, (float) y - 12, (float) w - 28, 24), bf (15, true), c, M); }
// the envelope, drawn as on the Instrument page
void shape (juce::Graphics& g, R b, juce::Colour c, bool box = true) { if (box) { g.setColour (juce::Colour (0xff0b0b0e)); g.fillRoundedRectangle (b, 12); } const auto i = b.reduced (16, 14); const P p[] { { i.getX(), i.getBottom() }, { i.getX() + i.getWidth() * .10f, i.getY() }, { i.getX() + i.getWidth() * .38f, i.getY() + i.getHeight() * .55f }, { i.getX() + i.getWidth() * .70f, i.getY() + i.getHeight() * .55f }, { i.getRight(), i.getBottom() } };
    juce::Path q; q.startNewSubPath (p[0]); q.lineTo (p[1]); q.quadraticTo ({ p[1].x + (p[2].x - p[1].x) * .25f, p[2].y }, p[2]); q.lineTo (p[3]); q.quadraticTo ({ p[3].x + (p[4].x - p[3].x) * .22f, p[4].y - 2 }, p[4]); auto f = q; f.closeSubPath(); g.setColour (c.withAlpha (.26f)); g.fillPath (f); g.setColour (lit (c)); g.strokePath (q, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved)); for (int k = 1; k < 5; ++k) { g.setColour (juce::Colours::white); g.fillEllipse (R (8, 8).withCentre (p[k])); } }
juce::Image load1 (const S& n) { return juce::ImageFileFormat::loadFrom (juce::File ("/home/claude/s12b/" + n + ".png")); }
// the real page, opened up: h1 more points under A and B, h2 more under the combined sound
struct Page
{
    juce::Image im; std::unique_ptr<juce::Graphics> g; int h1, h2;
    Page (const S& simple, const S& adv, int a, int b) : im (canvas (1440, 996 + a + b, 2)), h1 (a), h2 (b)
    {
        g = std::make_unique<juce::Graphics> (im); const auto s = load1 (simple), v = load1 (adv); g->fillAll (s.getPixelAt (20, 1100));
        auto part = [&] (const juce::Image& from, int y0, int y1, int to) { g->drawImageAt (from.getClippedImage ({ 0, y0 * 2, 2880, (y1 - y0) * 2 }), 0, to * 2); }; part (v, 0, 52, 0); part (s, 52, 506, 52); part (s, 506, 906, 506 + a); part (s, 906, 996, 906 + a + b); g->addTransform (juce::AffineTransform::scale (2));
    }
};
const d xa = 34, xb = 730, wab = 676;      // where the two waveforms are
const juce::Colour none;
template <size_t N> void grid (juce::Graphics& g, d x, d y, d w, const Ctl (&c)[N], juce::Colour col, int per, d dy, d gap = 26) { const d cw = (w - gap * (per - 1)) / per; for (size_t i = 0; i < N; ++i) slide (g, x + (cw + gap) * (d) (i % (size_t) per), y + dy * (d) (i / (size_t) per), cw, c[i], col); }
// ---- the Settings ----
void wavy (juce::Graphics& g, R b, juce::Colour c, d seed, bool fill = true) { juce::Path p; const auto m = b.getCentreY(); for (int i = 0; i <= 240; ++i) { const d u = i / 240.0, e = exp (-u * 2.1) * (1 - exp (-u * 60)); const P z (b.getX() + b.getWidth() * (float) u, m - (float) (b.getHeight() * .46 * e * sin (u * (34 + seed * 14) - u * u * 9))); i ? p.lineTo (z) : p.startNewSubPath (z); } if (fill) { auto f = p; f.lineTo (b.getRight(), m); f.lineTo (b.getX(), m); f.closeSubPath(); g.setColour (c.withAlpha (.16f)); g.fillPath (f); } g.setColour (c); g.strokePath (p, juce::PathStrokeType (1.6f)); }
void hues (juce::Graphics& g, d x, d y, d w, juce::Colour c, bool names = true, d gap = 46)
{   // a colour in three sliders: which colour, how strong, how bright
    float h, s, b; c.getHSB (h, s, b); const char* n[] { "Colour", "Strength", "Brightness" }; const d v[] { h, s, b }; for (int k = 0; k < 3; ++k) { const d Y = y + gap * k; juce::ColourGradient gr (k == 0 ? hsv (0, .75f, .9f, 1) : k == 1 ? hsv (h, 0, b, 1) : juce::Colours::black, pt (x, Y), k == 0 ? hsv (1, .75f, .9f, 1) : k == 1 ? hsv (h, 1, b, 1) : hsv (h, s, 1, 1), pt (x + w, Y), false); if (k == 0) for (int i = 1; i < 6; ++i) gr.addColour (i / 6.0, hsv (i / 6.0f, .75f, .9f, 1)); g.setGradientFill (gr); g.fillRoundedRectangle (R ((float) x, (float) Y - 1.5f, (float) w, 3), 1.5f); ss::ui::drawFaderCap (g, pt (x + w * v[k], Y), c, 1, 0); if (names) word (g, n[k], R ((float) x, (float) Y - 28, 140, 16), bf (12.5), W (.5)); }
}
void line (juce::Graphics& g, d x, d y, d w, const char* n, const std::function<void()>& what) { word (g, n, R ((float) x, (float) y - 12, (float) w, 24), bf (14.5), W (.62)); what(); }
