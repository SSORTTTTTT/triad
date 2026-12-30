#include "FxViews.h"
#include "Modes.h"
#include "FxArt.h"
#include "Hints.h"
#include "MultiLanesArt.h"
#include <complex>
namespace ss::ui
{
namespace
{
using R = juce::Rectangle<float>; using P = juce::Point<float>; 
#define boxC display()
juce::Colour W (float a = 1.0f) { return (a < 0.2f ? gridInk() : paper()).withAlpha (a); }
void word (juce::Graphics& g, const juce::String& t, R r, juce::Font f, juce::Colour c, juce::Justification j = juce::Justification::centredLeft) { g.setColour (c); g.setFont (f); g.drawText (t, r, j, false); }
void box (juce::Graphics& g, R r, float rad = 14.0f) { g.setColour (boxC); g.fillRoundedRectangle (r, rad); juce::Path q; q.addRoundedRectangle (r, rad); g.reduceClipRegion (q); }
void stroke (juce::Graphics& g, const juce::Path& p, float w) { g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
float cl (float v, float a = 0, float b = 1) { return juce::jlimit (a, b, v); }
}
juce::Colour bandTint (int b, int bands, juce::Colour c)
{
    if (bands == 2) b = b == 0 ? 0 : 2;
    return b == 1 ? c : c.withRotatedHue (b == 0 ? -0.115f : 0.115f).brighter (b == 0 ? 0.05f : 0.12f);
}
// ---- SpectrumFeed -----------------------------------------------------------------------------------------------------------
std::vector<float> SpectrumFeed::at (const juce::AudioBuffer<float>& b, double sr, double t)
{
    static constexpr int order = 12, n = 1 << order; static juce::dsp::FFT fft (order); static const std::vector<float> win = [] { std::vector<float> w ((size_t) n); for (int i = 0; i < n; ++i) w[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) n); return w; }();
    static thread_local std::vector<float> a; a.assign ((size_t) n * 2, 0.0f); const int from = (int) (t * sr) - n / 2, chans = b.getNumChannels();
    for (int i = 0; i < n; ++i) { const int k = from + i; if (k < 0 || k >= b.getNumSamples()) continue; float v = 0; for (int c = 0; c < chans; ++c) v += b.getSample (c, k); a[(size_t) i] = v / (float) juce::jmax (1, chans) * win[(size_t) i]; }
    fft.performFrequencyOnlyForwardTransform (a.data()); std::vector<float> o ((size_t) points);
    for (int i = 0; i < points; ++i)
    {
        const double f0 = 20.0 * std::pow (1000.0, (i - 0.5) / (points - 1)), f1 = 20.0 * std::pow (1000.0, (i + 0.5) / (points - 1)), x0 = f0 / sr * n, x1 = f1 / sr * n; float v = 0;
        if (x1 - x0 < 1.5) { const double x = juce::jlimit (0.0, n / 2 - 2.0, (x0 + x1) * 0.5); const int k = (int) x; v = a[(size_t) k] + (a[(size_t) k + 1] - a[(size_t) k]) * (float) (x - k); } else for (int k = (int) x0; k <= (int) x1 && k < n / 2; ++k) v = juce::jmax (v, a[(size_t) k]);
        o[(size_t) i] = (float) juce::jlimit (0.0, 1.0, (20.0 * std::log10 (v / (n / 4) + 1.0e-6) + 2.7 * std::log2 ((f0 + 1.0) / 1000.0) + 66.0) / 66.0);
    }
    for (int r = 0; r < 2; ++r) { const auto w = o; for (size_t i = 1; i + 1 < o.size(); ++i) o[i] = (w[i - 1] + 2.0f * w[i] + w[i + 1]) * 0.25f; }
    return o;
}
void SpectrumFeed::sound (std::shared_ptr<const juce::AudioBuffer<float>> b, double rate)
{
    if (b == buf) return;
    buf = b; sr = rate; rest.assign ((size_t) points, 0.0f);
    if (buf != nullptr && buf->getNumSamples() > 0) for (double t : { 0.02, 0.06, 0.14, 0.3 }) { const auto s = at (*buf, sr, t); for (size_t i = 0; i < rest.size(); ++i) rest[i] = juce::jmax (rest[i], s[i] * 0.92f); }
}
bool SpectrumFeed::step (double play, double dt)
{
    if (buf == nullptr) return false;
    const bool live = play >= 0.0; std::vector<float> to = rest; if (live) to = play < buf->getNumSamples() / sr ? at (*buf, sr, play) : std::vector<float> ((size_t) points, 0.0f);
    const float up = (float) (1.0 - std::exp (-dt * (live ? 60.0 : 5.0))), down = (float) (1.0 - std::exp (-dt * (live ? 9.0 : 5.0))); bool moving = false;
    for (size_t i = 0; i < now.size(); ++i) { const float d = to[i] - now[i]; if (std::abs (d) > 0.0015f) moving = true; now[i] += d * (d > 0 ? up : down); }
    return moving || live;
}
// ---- BandsView (Multiband). V17 (722 to 726): three lanes, each with its own mode and that mode's picture (MultiLanesArt.h, shared with Triad): Clean, Punchy and Glue move as the Compressor does ----
namespace { using multiband::gain0; using multiband::lift0; using multiband::hold0; const double floorDb = -54.0; }
BandsView::BandsView()
{
    for (int b = 0; b < 3; ++b) { auto& l = lines[(size_t) b]; l.setSizes (15.5f, 13.5f, 11.5f, true); juce::StringArray n; for (auto* m : multilanes::names) n.add (m); l.set (n, 0); l.onChoose = [this, b] (int m) { if (fx != nullptr) change ([this, b, m] { multiband::setLane (*fx, b, m); }); }; setHint (l, b == 0 ? "How the highs are held" : b == 1 ? "How the mids are held" : "How the lows are held"); addAndMakeVisible (l); }
}
void BandsView::resized() { for (int b = 0; b < 3; ++b) { const auto r = band (b); const float w = juce::jlimit (150.0f, 270.0f, r.getWidth() - (small ? 110.0f : 260.0f)); lines[(size_t) b].setBounds (R (w, foot()).withCentre ({ r.getCentreX(), r.getBottom() + foot() * 0.5f }).toNearestInt()); } }
juce::Rectangle<float> BandsView::band (int b) const { const float gap = small ? 3.0f : 6.0f, h = ((float) getHeight() - 2 * gap) / 3.0f; return { 0.0f, (float) b * (h + gap), (float) getWidth(), juce::jmax (10.0f, h - foot()) }; }
float BandsView::yOf (int b, double db) const { return (float) multilanes::heightOf (db) * band (b).getHeight() * 0.5f * 0.93f; }   // (where the pictures have them)
void BandsView::levels()
{
    for (auto& l : level) l.clear();
    if (buf == nullptr || buf->getNumSamples() == 0) return;
    const double secs = juce::jmin (1.6, buf->getNumSamples() / sr); const int n = (int) (secs * sr), per = juce::jmax (1, (int) (0.0125 * sr));
    for (int b = 0; b < 3; ++b)
    {
        juce::AudioBuffer<float> t (1, n); t.clear(); for (int c = 0; c < buf->getNumChannels(); ++c) t.addFrom (0, 0, *buf, c, 0, n, 1.0f / (float) buf->getNumChannels());
        if (b < 2) crossoverFilter (t, true, b == 0 ? 2500.0 : 120.0, sr); if (b > 0) crossoverFilter (t, false, b == 1 ? 2500.0 : 120.0, sr);
        for (int i = 0; i < n; i += per) level[b].push_back (juce::Decibels::gainToDecibels (t.getMagnitude (0, i, juce::jmin (per, n - i)), -100.0f)); for (int i = 0; i < 22; ++i) level[b].push_back (-100.0f);   // (a breath before it comes round again)
    }
}
void BandsView::show (Effect* e, std::shared_ptr<const juce::AudioBuffer<float>> b, double rate)
{
    fx = e; if (b != buf) { buf = b; sr = rate; levels(); fill(); } if (fx != nullptr) for (int k = 0; k < 3; ++k) { auto& l = lines[(size_t) k]; l.colour = colour; l.set (l.all(), multiband::laneMode (*fx, k)); } repaint();
}
float BandsView::loop (int b, long c) const { const auto& L = level[b]; const long n = (long) L.size(); return n == 0 ? -100.0f : L[(size_t) (((c % n) + n) % n)]; }
void BandsView::fill() { for (int b = 0; b < 3; ++b) { auto& q = seen[b]; q.db.assign (kept, -100.0f); for (size_t i = 0; i < kept; ++i) q.db[i] = loop (b, (long) std::floor (place - (double) (kept - 1 - i) * 22.0 / 60.0)); q.before = q.db.back(); } }
void BandsView::tick (double dt)
{
    const double now = playing ? playing() : -1.0; const bool on = now >= 0.0; if (seen[0].db.empty()) fill(); if (! on) place += dt * 22.0;
    for (int b = 0; b < 3; ++b) { auto& q = seen[b]; q.live.T += dt; q.fresh = juce::jmin (1.0, q.fresh + dt / 0.34); for (auto& a : q.live.age) a += dt; if (fx != nullptr) if (const int m = multiband::laneMode (*fx, b); m != q.was) { if (q.was >= 0) q.fresh = 0.0; q.was = m; } }
    int steps = 0; for (slide += dt * 60.0; slide >= 1.0; slide -= 1.0) ++steps;
    for (int s = 0; s < steps; ++s) for (int b = 0; b < 3; ++b)
    {
        auto& q = seen[b]; const double back = (double) (steps - 1 - s) / 60.0; float v = -100.0f; if (on) { const auto& L = level[b]; const int at = (int) ((now - back) / 0.0125); for (int i = juce::jmax (0, at - 1); i <= at && i < (int) L.size(); ++i) v = juce::jmax (v, L[(size_t) i]); } else v = loop (b, (long) std::floor (place - back * 22.0));
        q.db.erase (q.db.begin()); q.db.push_back (v); if (v > q.before + 7.0f && v > -42.0f && q.live.age[0] > 0.09) { for (int i = 3; i > 0; --i) q.live.age[i] = q.live.age[i - 1]; q.live.age[0] = back; ++q.live.hits; } q.before = juce::jmax (v, q.before - 1.6f);
    }
    repaint();
}
void BandsView::paint (juce::Graphics& g)
{
    if (fx == nullptr) return; const auto knobs = multiband::knobs (*fx); const double in = fx->p (3), out = fx->p (4); const auto c = colour.brighter (0.12f);
    for (int b = 0; b < 3; ++b)
    {
        const auto r = band (b); const int m = multiband::laneMode (*fx, b); const bool lifts = multilanes::lifts (m); const float cy = r.getCentreY(); const double hi = fx->p (hold0 + b), lo = juce::jmin ((double) fx->p (lift0 + b), hi); g.setColour (boxC); g.fillRoundedRectangle (r, 14.0f);
        auto l = seen[b].live; l.light = light; l.past.clear(); for (float v : seen[b].db) l.past.push_back ((float) multilanes::heightOf (v + in)); l.pastAt = slide; l.level = l.past.empty() ? 0.0 : (double) l.past.back(); const auto ink = ! lifts ? c : light >= 1.0 ? c.interpolatedWith (juce::Colours::white, (float) juce::jmin (0.35, (light - 1.0) * 0.55)) : c.interpolatedWith (boxC, (float) juce::jlimit (0.0, 0.45, (1.0 - light) * 1.1));
        const float all = (float) seen[b].fresh; if (all < 0.99f) g.beginTransparencyLayer (all); multilanes::drawLane (g, r, ink, l, { m, knobs, hi, lo, fx->p (gain0 + b) + out }); if (all < 0.99f) g.endTransparencyLayer();
        const bool h0 = hot == b * 2 || held == b * 2, h1 = lifts && (hot == b * 2 + 1 || held == b * 2 + 1);     // the two lines are dragged; HOLD everywhere, LIFT where something is lifted
        for (int q = -1; q <= 1; q += 2)
        {
            const float y0 = cy + (float) q * yOf (b, hi), y1 = cy + (float) q * yOf (b, lo); if (h0) { g.setColour (W (0.95f)); g.fillRect (r.getX(), y0 - 1.0f, r.getWidth(), 2.0f); } if (h1) { g.setColour (c.brighter (0.6f).withAlpha (0.9f)); g.fillRect (r.getX(), y1 - 0.8f, r.getWidth(), 1.6f); }
            g.setColour (W (h0 ? 1.0f : 0.85f)); g.fillEllipse (R (h0 ? 10.0f : 7.5f, h0 ? 10.0f : 7.5f).withCentre ({ r.getRight() - 16.0f, y0 })); if (lifts) { g.setColour (c.brighter (0.6f)); g.fillEllipse (R (h1 ? 10.0f : 7.5f, h1 ? 10.0f : 7.5f).withCentre ({ r.getRight() - 34.0f, y1 })); }
        }
        const char* const who[] { "High", "Mid", "Low" }; const char* const hears[] { "over 2.5 kHz", "120 Hz to 2.5 kHz", "under 120 Hz" }; const R f (r.getX() + 4.0f, r.getBottom(), r.getWidth() - 8.0f, foot()); word (g, who[b], f, body (small ? 12.0f : 13.5f, true), W (0.95f)); if (! small) word (g, hears[b], f, body (11.5f), W (0.42f), juce::Justification::centredRight);
        if (const int w = held >= 0 ? held : hot; w >= 0 && w / 2 == b) { const double v = w % 2 ? lo : hi; const juce::String t = (w % 2 ? "Quieter than " : "Louder than ") + juce::String (v, 1) + " dB is " + (w % 2 ? "lifted" : "held down"); const float tw = juce::GlyphArrangement::getStringWidth (body (12.0f, true), t) + 20.0f; const R p (r.getX() + 10.0f, r.getY() + 5.0f, tw, 21.0f); g.setColour (boxC.withAlpha (0.92f)); g.fillRoundedRectangle (p, 7.0f); word (g, t, p, body (12.0f, true), W (0.95f), juce::Justification::centred); }
    }
}
int BandsView::find (P p) const
{
    if (fx == nullptr) return -1; int best = -1; float d = 9.0f;
    for (int b = 0; b < 3; ++b) if (band (b).contains (p)) for (int k = 0; k < (multilanes::lifts (multiband::laneMode (*fx, b)) ? 2 : 1); ++k) { const double hi = fx->p (hold0 + b), v = k ? juce::jmin ((double) fx->p (lift0 + b), hi) : hi; const float e = std::abs (std::abs (p.y - band (b).getCentreY()) - yOf (b, v)); if (e < d) { d = e; best = b * 2 + k; } }
    return best;
}
void BandsView::mouseMove (const juce::MouseEvent& e) { const int h = find (e.position); if (h != hot) { hot = h; repaint(); } setMouseCursor (h >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor); }
void BandsView::mouseExit (const juce::MouseEvent&) { hot = -1; repaint(); }
void BandsView::mouseDown (const juce::MouseEvent& e) { held = find (e.position); repaint(); }
void BandsView::mouseDrag (const juce::MouseEvent& e)
{
    if (held < 0 || fx == nullptr) return;
    const int b = held / 2; const double db = floorDb * (1.0 - juce::jlimit (0.0f, 1.0f, std::abs (e.position.y - band (b).getCentreY()) / (band (b).getHeight() * 0.5f * 0.93f))); const bool lift = held % 2;
    change ([this, b, db, lift] { auto& hi = fx->params[(size_t) (hold0 + b)]; auto& lo = fx->params[(size_t) (lift0 + b)]; if (lift) lo.value = juce::jlimit (lo.min, juce::jmin (lo.max, hi.value - 1.0f), (float) db); else { hi.value = juce::jlimit (hi.min, hi.max, (float) db); lo.value = juce::jmin (lo.value, hi.value - 1.0f); } });
}
void BandsView::mouseUp (const juce::MouseEvent&) { held = -1; repaint(); }
void BandsView::mouseDoubleClick (const juce::MouseEvent& e) { const int h = find (e.position); if (h >= 0) change ([this, h] { auto& q = fx->params[(size_t) ((h % 2 ? lift0 : hold0) + h / 2)]; q.value = q.def; }); }
// ---- SplitView --------------------------------------------------------------------------------------------------------------
float SplitView::xOf (double hz) const { return (float) (std::log (hz / 20.0) / std::log (1000.0)) * (float) getWidth(); }
double SplitView::hzAt (float x) const { return 20.0 * std::pow (1000.0, (double) x / juce::jmax (1, getWidth())); }
void SplitView::show (SplitterEffect* s, std::shared_ptr<const juce::AudioBuffer<float>> b, double rate) { fx = s; if (fx != nullptr && shownFor != fx) { shownFor = fx; for (int k = 0; k < 2; ++k) shown[k] = fx->slopes[(size_t) k]; } feed.sound (b, rate); repaint(); }
void SplitView::tick (double dt)
{
    bool moving = feed.step (playing ? playing() : -1.0, dt); if (fx == nullptr) return;
    for (int k = 0; k < 2; ++k) { const double to = fx->slopes[(size_t) k], d = to - shown[k]; if (std::abs (d) > 0.004) { shown[k] = std::abs (d) < 0.03 ? to : shown[k] + d * (1 - std::exp (-dt * 20)); moving = true; } }
    if (const double to = heldPart == slope ? 1 : 0, d = to - lit; std::abs (d) > 0.004) { lit = std::abs (d) < 0.02 ? to : lit + d * (1 - std::exp (-dt * 14)); moving = true; }
    if (moving) repaint();
}
double SplitView::freq (int k) const { const double f1 = fx->crossover (0); return k ? juce::jmax (f1 * 1.2, (double) fx->crossover (1)) : f1; }
// between two steps of 6 dB the picture glides
double SplitView::shareOf (int k, bool high, double hz) const { const double s = juce::jlimit (1.0, 16.0, shown[k]), at = freq (k); const int a = (int) s, b = juce::jmin (16, a + 1); auto one = [&] (int n) { return high ? Slope::highShare (n, hz, at) : Slope::lowShare (n, hz, at); }; const double x = one (a); return x + (one (b) - x) * (s - a); }
// the dot stands high on a soft divider, low on a hard one
P SplitView::dot (int k) const { if (fx == nullptr) return {}; const float top = 46.0f, bottom = juce::jmax (top + 30.0f, (float) getHeight() * 0.58f); return { xOf (freq (k)), top + (bottom - top) * (float) ((shown[k] - 1) / 15.0) }; }
R SplitView::words (int k) const { const auto p = dot (k); const float w = 84.0f; const bool left = p.x + 14 + w > (float) getWidth() - 4 || (k == 0 && fx != nullptr && fx->three && xOf (freq (1)) - p.x < w + 26.0f); return { left ? p.x - 14 - w : p.x + 14, p.y - 11, w, 22 }; }
void SplitView::paint (juce::Graphics& g)
{
    if (fx == nullptr) return;
    const auto r = getLocalBounds().toFloat(); juce::Graphics::ScopedSaveState keep (g); box (g, r); const int nb = fx->numBands(); const double f1 = freq (0), f2 = freq (1);
    const float base = r.getBottom() - 26.0f, H = base - r.getY() - 34.0f; auto X = [&] (double u) { return r.getX() + (float) u * r.getWidth(); };
    g.setColour (W (0.05f)); for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 }) g.fillRect (xOf (f), r.getY(), 1.0f, base - r.getY());
    auto part = [&] (int b, double f) { return nb == 2 ? shareOf (0, b == 1, f) : b == 0 ? shareOf (0, false, f) : b == 1 ? shareOf (0, true, f) * shareOf (1, false, f) : shareOf (0, true, f) * shareOf (1, true, f); };
    auto near_ = [&] (int b) { return (float) (litAt < 0 || lit <= 0 ? 0.0 : b == litAt || b == litAt + 1 ? lit : -lit); };   // while a dot is pulled, the two bands beside it light up and the third steps back
    for (int b = 0; b < nb; ++b)
    {
        const bool off = fx->mute[(size_t) b]; const float q0 = near_ (b); const auto bc = bandTint (b, nb, colour).withMultipliedAlpha ((off ? 0.35f : 1.0f) * (q0 < 0 ? 1.0f + 0.5f * q0 : 1.0f)); juce::Path q, e; q.startNewSubPath (X (0), base); constexpr int n = 460;
        for (int i = 0; i <= n; ++i) { const double u = (double) i / n, v = juce::jlimit (0.0, 1.0, 1.0 + std::log10 (part (b, 20.0 * std::pow (1000.0, u)) + 1.0e-5) * 20.0 / 42.0); const P z (X (u), base - (float) v * H); q.lineTo (z); if (i) e.lineTo (z); else e.startNewSubPath (z); }
        q.lineTo (X (1), base); q.closeSubPath(); g.setColour (bc.withMultipliedAlpha (0.12f + 0.14f * juce::jmax (0.0f, q0))); g.fillPath (q); g.setColour (bc.withMultipliedAlpha (0.55f + 0.3f * juce::jmax (0.0f, q0))); stroke (g, e, 1.2f);
    }
    for (int b = 0; b < nb; ++b)   // the sound: each band's share of it in the band's colour
    {
        const bool off = fx->mute[(size_t) b]; const auto bc = bandTint (b, nb, colour).brighter (0.15f).withMultipliedAlpha (off ? 0.25f : 1.0f); const int m = SpectrumFeed::points; juce::Path q, e; q.startNewSubPath (X (0), base); bool down = false;
        for (int i = 0; i < m; ++i) { const double u = (double) i / (m - 1), pt_ = part (b, 20.0 * std::pow (1000.0, u)); const P z (X (u), base - (float) (feed.now[(size_t) i] * std::pow (pt_, 0.35)) * H * 0.93f); q.lineTo (z); if (pt_ > 0.06) { if (down) e.lineTo (z); else e.startNewSubPath (z); down = true; } else down = false; }
        q.lineTo (X (1), base); q.closeSubPath(); g.setGradientFill (juce::ColourGradient (shineOn (bc, 0.72f), 0, base - H, shineOn (bc, 0.18f), 0, base, false)); g.fillPath (q); g.setColour (shineOn (bc, 1.0f)); stroke (g, e, 1.3f);
    }
    auto at = [] (double f) { return std::log (f / 20.0) / std::log (1000.0); }; const char* n3[] { "Low", "Mid", "High" }; const char* n2[] { "Low", "High" }; const double mid3[] { at (f1) / 2, (at (f1) + at (f2)) / 2, (1 + at (f2)) / 2 }, mid2[] { at (f1) / 2, (1 + at (f1)) / 2 };
    for (int b = 0; b < nb; ++b) word (g, nb == 3 ? n3[b] : n2[b], R (120, 22).withCentre ({ X (nb == 3 ? mid3[b] : mid2[b]), r.getY() + 18.0f }), body (14.0f, true), bandTint (b, nb, colour).brighter (0.2f), juce::Justification::centred);
    for (auto [f, t] : std::initializer_list<std::pair<double, const char*>> { { 50, "50" }, { 100, "100" }, { 500, "500" }, { 1000, "1 kHz" }, { 5000, "5 kHz" }, { 10000, "10 kHz" } }) word (g, t, R (60, 16).withCentre ({ xOf (f), base + 14.0f }), body (11.0f), W (0.42f), juce::Justification::centred);
    for (int k = 0; k < nb - 1; ++k)
    {
        const bool mine = held >= 0 ? held == k : hot == k; const auto what = held >= 0 ? heldPart : hotPart; const float x = xOf (freq (k)), big = mine && what == line ? 1.5f : 0.0f; g.setColour (W (mine ? 0.85f : 0.55f)); for (float y = r.getY() + 34.0f; y < base; y += 7.0f) g.fillRect (x - 0.65f, y, 1.3f, 3.6f);
        g.setColour (W()); g.fillEllipse (R (12 + big * 2, 12 + big * 2).withCentre ({ x, base }));
        const auto d = dot (k); const bool on = mine && what == slope; const float rr = on ? 6.2f : 5.0f; const auto tint = bandTint (k + 1, nb, colour).brighter (0.55f); g.setColour (juce::Colour (0xff0b0b0e)); g.fillEllipse (R (rr * 2 + 2, rr * 2 + 2).withCentre (d)); g.setColour (on ? tint : W()); g.drawEllipse (R (rr * 2, rr * 2).withCentre (d), 2.0f);
        const R pill = R (70, 22).withCentre ({ x, base - 24.0f }); g.setColour (juce::Colour (0xf0101014)); g.fillRoundedRectangle (pill, 6.0f); word (g, formatHz (freq (k)), pill, body (12.5f, true), W (0.95f), juce::Justification::centred);
        const auto w = words (k); const bool left = w.getX() < d.x; const auto t = juce::String (Slope::db (fx->slopes[(size_t) k])) + " dB/oct"; const auto ink = mine && (what == slope || what == list) ? tint : W (0.62f); const auto f = body (11.5f, mine); const float tw = juce::GlyphArrangement::getStringWidth (f, t); const float tx = left ? w.getRight() - 14 - tw : w.getX(); word (g, t, R (tx, w.getY(), tw + 2, w.getHeight()), f, ink, juce::Justification::centredLeft);
        juce::Path c; const float cx = tx + tw + 10, cy = w.getCentreY(); c.startNewSubPath (cx - 3.2f, cy - 1.6f); c.lineTo (cx, cy + 1.6f); c.lineTo (cx + 3.2f, cy - 1.6f); g.setColour (ink.withMultipliedAlpha (0.8f)); stroke (g, c, 1.3f);
    }
}
int SplitView::find (P p) const
{
    if (fx == nullptr) return -1; const int n = fx->numBands() - 1; for (int k = 0; k < n; ++k) if (dot (k).getDistanceFrom (p) < 15.0f) return k; for (int k = 0; k < n; ++k) if (words (k).contains (p)) return k;
    const float a = std::abs (p.x - xOf (freq (0))), b = fx->three ? std::abs (p.x - xOf (freq (1))) : 1.0e9f; return juce::jmin (a, b) > 40.0f ? -1 : (a <= b ? 0 : 1);
}
SplitView::Part SplitView::partAt (P p, int k) const { return k < 0 ? none : dot (k).getDistanceFrom (p) < 15.0f ? slope : words (k).contains (p) ? list : line; }
void SplitView::mouseMove (const juce::MouseEvent& e)
{
    const int h = find (e.position); const auto q = partAt (e.position, h); if (h != hot || q != hotPart) { hot = h; hotPart = q; repaint(); }
    setMouseCursor (q == slope ? juce::MouseCursor::UpDownResizeCursor : q == list ? juce::MouseCursor::PointingHandCursor : q == line ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
}
void SplitView::mouseExit (const juce::MouseEvent&) { hot = -1; hotPart = none; repaint(); }
void SplitView::mouseDown (const juce::MouseEvent& e)
{
    held = find (e.position); heldPart = partAt (e.position, held); if (held < 0) return; if (e.mods.isPopupMenu()) heldPart = list; grabY = e.position.y; grabSlope = fx->slopes[(size_t) held]; if (heldPart == slope) litAt = held;
    if (heldPart == list) { const int k = held; held = -1; heldPart = none; menuColour() = colour; juce::Component::SafePointer<SplitView> me (this); menu (k).showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (words (k).toNearestInt())).withMinimumWidth (150), [me, k] (int res) { if (me != nullptr && res > 0) me->picked (k, res); }); }
    repaint();
}
void SplitView::mouseDrag (const juce::MouseEvent& e)
{
    if (held < 0 || fx == nullptr) return;
    if (heldPart == slope) { const int s = Slope::fit (grabSlope + juce::roundToInt ((e.position.y - grabY) / 6.0f)); if (s != fx->slopes[(size_t) held]) change ([this, s] { fx->setSlope (held, s); }); return; }   // down is harder, 6 pixels a step, as in Triad
    double f = juce::jlimit (30.0, 16000.0, hzAt (e.position.x)); if (fx->three) f = held == 0 ? juce::jmin (f, (double) fx->crossover (1) / 1.25) : juce::jmax (f, (double) fx->crossover (0) * 1.25);
    change ([this, f] { fx->params[(size_t) held].value = (float) f; });
}
void SplitView::mouseUp (const juce::MouseEvent& e) { held = -1; heldPart = none; hot = find (e.position); hotPart = partAt (e.position, hot); repaint(); }
void SplitView::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int h = find (e.position); if (h < 0) return; const auto q = partAt (e.position, h); if (q == slope) change ([this, h] { fx->setSlope (h, Slope::usual); }); else if (q == line) change ([this, h] { auto& v = fx->params[(size_t) h]; v.value = v.def; });
}
juce::PopupMenu SplitView::menu (int k) const
{
    juce::PopupMenu m; if (fx == nullptr) return m; for (int s = Slope::softest; s <= Slope::hardest; ++s) { if (s == 9) m.addColumnBreak(); m.addItem (s, juce::String (Slope::db (s)) + " dB/oct" + (s == 1 ? "  soft" : s == Slope::usual ? "  usual" : s == Slope::hardest ? "  wall" : ""), true, fx->slopes[(size_t) k] == s); }
    if (fx->three) { m.addSeparator(); m.addItem (50, "Same for both", fx->slopes[0] != fx->slopes[1]); } return m;
}
void SplitView::picked (int k, int res) { if (fx == nullptr) return; change ([this, k, res] { if (res == 50) fx->setSlope (1 - k, fx->slopes[(size_t) k]); else if (res <= Slope::hardest) fx->setSlope (k, res); }); }
// ---- EqView -----------------------------------------------------------------------------------------------------------------
juce::Colour EqView::bandColourFor (int b) { const juce::uint32 c[] { 0xffe07a5f, 0xffb466e0, 0xff6c8cf0, 0xff4fc3c7, 0xffe879b9, 0xffe8b15c, 0xff8fce6a, 0xffc9ccd4 }; return juce::Colour (c[(size_t) juce::jlimit (0, 7, b)]); }
float EqView::xOf (double hz) const { return (float) (std::log (hz / 20.0) / std::log (1000.0)) * (float) getWidth(); }
double EqView::hzAt (float x) const { return 20.0 * std::pow (1000.0, (double) x / juce::jmax (1, getWidth())); }
float EqView::yOf (double db) const { return (float) getHeight() * 0.5f - (float) (db / 18.0) * ((float) getHeight() * 0.5f - 16.0f); }
double EqView::dbAt (float y) const { return ((float) getHeight() * 0.5f - y) / ((float) getHeight() * 0.5f - 16.0f) * 18.0; }
P EqView::node (int i) const { const auto& b = fx->bands[(size_t) i]; return { xOf (b.freq), yOf (juce::jlimit (-19.0, 19.0, fx->responseDb (b.freq, 48000.0))) }; }
void EqView::show (EqEffect* e, std::shared_ptr<const juce::AudioBuffer<float>> b, double rate) { fx = e; feed.sound (b, rate); repaint(); }
void EqView::tick (double dt) { if (feed.step (playing ? playing() : -1.0, dt)) repaint(); }
void EqView::paint (juce::Graphics& g)
{
    if (fx == nullptr) return;
    const auto r = getLocalBounds().toFloat(); { juce::Graphics::ScopedSaveState keep (g); box (g, r); const double rate = 48000.0;
    for (int i = -12; i <= 12; i += 6) { g.setColour (W (i ? 0.05f : 0.14f)); g.fillRect (0.0f, yOf (i), r.getWidth(), 1.0f); if (i) word (g, (i > 0 ? "+" : "") + juce::String (i), R (r.getRight() - 40, yOf (i) - 8, 32, 16), body (11.0f), W (0.35f), juce::Justification::centredRight); }
    for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 }) { g.setColour (W (0.05f)); g.fillRect (xOf (f), 0.0f, 1.0f, r.getHeight()); word (g, f >= 1000 ? juce::String (juce::roundToInt (f / 1000)) + "k" : juce::String (juce::roundToInt (f)), R (40, 14).withCentre ({ xOf (f), r.getBottom() - 10 }), body (11.0f), W (0.4f), juce::Justification::centred); }
    const int m = SpectrumFeed::points; std::vector<double> total ((size_t) m); for (int i = 0; i < m; ++i) total[(size_t) i] = fx->responseDb (20.0 * std::pow (1000.0, (double) i / (m - 1)), rate);
    for (int pass = 0; pass < 2; ++pass)   // the sound: as it comes in, and as it goes out
    {
        juce::Path q, e; q.startNewSubPath (0, r.getBottom()); for (int i = 0; i < m; ++i) { const float s = feed.now[(size_t) i], v = cl (s + (pass ? (float) total[(size_t) i] / 66.0f * cl (s * 12.0f) : 0.0f)); const P z ((float) i / (float) (m - 1) * r.getWidth(), r.getBottom() - v * r.getHeight() * 0.84f); q.lineTo (z); if (i) e.lineTo (z); else e.startNewSubPath (z); } q.lineTo (r.getRight(), r.getBottom()); q.closeSubPath();
        if (pass) { g.setGradientFill (juce::ColourGradient (shineOn (colour, 0.52f), 0, 40.0f, shineOn (colour, 0.07f), 0, r.getBottom(), false)); g.fillPath (q); g.setColour (shineOn (colour, 0.75f)); } else { g.setColour (W (0.05f)); g.fillPath (q); g.setColour (W (0.22f)); } g.strokePath (e, juce::PathStrokeType (1.0f));
    }
    for (int b = 0; b < 8; ++b) if (fx->bands[(size_t) b].on) { juce::Path q; q.startNewSubPath (0, yOf (0)); for (int k = 0; k <= 200; ++k) { const double u = k / 200.0; q.lineTo ((float) u * r.getWidth(), yOf (juce::jlimit (-20.0, 20.0, fx->bands[(size_t) b].magnitudeDb (20.0 * std::pow (1000.0, u), rate)))); } q.lineTo (r.getRight(), yOf (0)); q.closeSubPath(); g.setColour (bandColourFor (b).withAlpha (b == hot || b == held || (hot < 0 && b == fx->selected) ? 0.32f : 0.12f)); g.fillPath (q); }
    juce::Path q; for (int k = 0; k <= 500; ++k) { const double u = k / 500.0; const P z ((float) u * r.getWidth(), yOf (juce::jlimit (-22.0, 22.0, fx->responseDb (20.0 * std::pow (1000.0, u), rate)))); if (k) q.lineTo (z); else q.startNewSubPath (z); } g.setColour (W (0.16f)); stroke (g, q, 6.0f); g.setColour (W()); stroke (g, q, 2.2f); }
    for (int b = 0; b < 8; ++b)
    {
        if (! fx->bands[(size_t) b].on) continue; const P z = node (b); const bool h = b == hot || b == held; g.setColour (bandColourFor (b)); g.fillEllipse (R (h ? 22.0f : 17.0f, h ? 22.0f : 17.0f).withCentre (z)); if (b == fx->selected) { g.setColour (W (0.9f)); g.drawEllipse (R (h ? 27.0f : 22.0f, h ? 27.0f : 22.0f).withCentre (z), 1.3f); } word (g, juce::String (b + 1), R (20, 16).withCentre (z), body (11.0f, true), juce::Colours::black, juce::Justification::centred);
    }
    if (const int b = held >= 0 ? held : hot; b >= 0 && fx->bands[(size_t) b].on)
    {
        const auto& d = fx->bands[(size_t) b]; const P z = node (b); const bool cut = d.type == EqBand::lowCut || d.type == EqBand::highCut || d.type == EqBand::notch; R t = R (176, 52).withCentre ({ z.x + 40.0f, z.y < 74.0f ? z.y + 52.0f : z.y - 50.0f }); t.setX (juce::jlimit (6.0f, r.getRight() - 182.0f, t.getX())); g.setColour (juce::Colour (0xf2121217)); g.fillRoundedRectangle (t, 9.0f);
        word (g, formatHz (d.freq), R (t.getX() + 12, t.getY() + 7, 80, 18), body (14.0f, true), W (0.96f)); if (! cut) word (g, (d.gain > 0.05f ? "+" : "") + juce::String (d.gain, 1) + " dB", R (t.getX() + 84, t.getY() + 7, 80, 18), body (14.0f, true), bandColourFor (b).brighter (0.3f), juce::Justification::centredRight); word (g, EqBand::typeName (d.type), R (t.getX() + 12, t.getY() + 28, 80, 16), body (12.0f), W (0.6f)); word (g, "Q " + juce::String (d.q, 2), R (t.getX() + 84, t.getY() + 28, 80, 16), body (12.0f), W (0.6f), juce::Justification::centredRight);
    }
}
int EqView::find (P p) const { if (fx == nullptr) return -1; int best = -1; float d = 16.0f; for (int b = 0; b < 8; ++b) if (fx->bands[(size_t) b].on) { const float e = node (b).getDistanceFrom (p); if (e < d) { d = e; best = b; } } return best; }
void EqView::mouseMove (const juce::MouseEvent& e) { const int h = find (e.position); if (h != hot) { hot = h; repaint(); } setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void EqView::mouseExit (const juce::MouseEvent&) { hot = -1; repaint(); }
void EqView::mouseDown (const juce::MouseEvent& e)
{
    held = find (e.position); moved = false; if (held < 0) return; const int b = held; if (e.mods.isPopupMenu()) { held = hot = -1; change ([this, b] { fx->bands[(size_t) b].on = false; }); return; }
    if (fx->selected != b) { fx->selected = b; if (onSelect) onSelect(); } repaint();
}
void EqView::mouseDrag (const juce::MouseEvent& e)
{
    if (held < 0 || fx == nullptr || (! moved && e.getDistanceFromDragStart() < 3)) return; moved = true; const int b = held; const double f = juce::jlimit (20.0, 20000.0, hzAt (e.position.x)), db = juce::jlimit (-18.0, 18.0, dbAt (e.position.y));
    change ([this, b, f, db] { auto& q = fx->bands[(size_t) b]; q.freq = (float) f; if (q.type == EqBand::bell || q.type == EqBand::lowShelf || q.type == EqBand::highShelf) q.gain = std::abs (db) < 0.35 ? 0.0f : (float) db; });
}
void EqView::mouseUp (const juce::MouseEvent&) { held = -1; repaint(); }
void EqView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (fx == nullptr) return; if (const int h = find (e.position); h >= 0) { change ([this, h] { fx->bands[(size_t) h].gain = 0.0f; }); return; }
    for (int i = 0; i < 8; ++i) if (! fx->bands[(size_t) i].on) { const double f = hzAt (e.position.x), db = juce::jlimit (-18.0, 18.0, dbAt (e.position.y)); change ([this, i, f, db] { auto& b = fx->bands[(size_t) i]; b.on = true; b.type = EqBand::bell; b.freq = (float) f; b.gain = (float) db; b.q = 1.0f; fx->selected = i; }); if (onSelect) onSelect(); return; }
}
void EqView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (fx == nullptr) return; const int h = find (e.position), b = h >= 0 ? h : fx->selected; change ([this, b, w] { auto& q = fx->bands[(size_t) b].q; q = juce::jlimit (0.1f, 18.0f, q * (float) std::exp (juce::jlimit (-0.3, 0.3, (double) w.deltaY * 0.9))); }); }
// ---- ShaperView -------------------------------------------------------------------------------------------------------------
using Node = WaveshaperEffect::Node;
float ShaperView::push() const { return fx == nullptr || first || fx->mode != WaveshaperEffect::drawn ? 1.0f : fx->driven(); }   // (V18: DRIVE squeezes the curve together: what stands here is what happens to the sound)
P ShaperView::toScreen (float x, float y) const { const auto f = getLocalBounds().toFloat().reduced (20.0f); return { f.getX() + (x + 1) * 0.5f * f.getWidth(), f.getBottom() - (y + 1) * 0.5f * f.getHeight() }; }
P ShaperView::toCurve (P p) const { const auto f = getLocalBounds().toFloat().reduced (20.0f); return { cl ((p.x - f.getX()) / f.getWidth() * 2 - 1, -1, 1), cl ((f.getBottom() - p.y) / f.getHeight() * 2 - 1, -1, 1) }; }
void ShaperView::show (WaveshaperEffect* w, std::shared_ptr<const juce::AudioBuffer<float>> b, double rate) { fx = w; buf = b; sr = rate; repaint(); }
void ShaperView::tick (double dt)
{
    double to = 0; const double t = playing ? playing() : -1.0; if (t >= 0 && buf != nullptr) { const int n = (int) (0.02 * sr), a = (int) (t * sr); if (a < buf->getNumSamples()) to = buf->getMagnitude (a, juce::jmin (n, buf->getNumSamples() - a)); }
    const double was = level; level += (to - level) * (1.0 - std::exp (-dt * (to > level ? 60.0 : 9.0))); if (std::abs (level - was) > 0.0008) repaint();
}
void ShaperView::paint (juce::Graphics& g)
{
    if (fx == nullptr) return;
    juce::Graphics::ScopedSaveState keep (g); box (g, getLocalBounds().toFloat()); const auto f = getLocalBounds().toFloat().reduced (20.0f); const auto v = fx->shapeAt (first); const bool mine = first || fx->mode == WaveshaperEffect::drawn; auto X = [&] (float x) { return toScreen (x, 0).x; }; auto Y = [&] (float y) { return toScreen (0, y).y; }; const float dr = push(); const bool named = ! first && fx->kind >= 0 && fx->mode == WaveshaperEffect::drawn; auto at = [&] (float x) { return named ? juce::jlimit (-1.0f, 1.0f, fx->curveAt (fx->kind, x * dr)) : mine ? WaveshaperEffect::along (v, juce::jlimit (-1.0f, 1.0f, x * dr)) : juce::jlimit (-1.0f, 1.0f, fx->transfer (x)); };
    for (int i = 0; i <= 8; ++i) { g.setColour (W (i == 4 ? 0.16f : 0.055f)); g.fillRect (f.getX() + f.getWidth() * (float) i / 8 - 0.5f, f.getY(), 1.0f, f.getHeight()); g.fillRect (f.getX(), f.getY() + f.getHeight() * (float) i / 8 - 0.5f, f.getWidth(), 1.0f); }
    { juce::Path q, dq; q.startNewSubPath (X (-1), Y (-1)); q.lineTo (X (1), Y (1)); const float da[] { 5, 5 }; juce::PathStrokeType (1.2f).createDashedStroke (dq, q, da, 2); g.setColour (W (0.28f)); g.fillPath (dq); }
    juce::Path q, u; u.startNewSubPath (X (-1), Y (0)); for (int i = 0; i <= 1200; ++i) { const float x = -1 + (float) i / 600.0f; const P z (X (x), Y (at (x))); if (i) q.lineTo (z); else q.startNewSubPath (z); u.lineTo (z); } u.lineTo (X (1), Y (0)); u.closeSubPath();
    g.setColour (shineOn (colour, 0.26f)); g.fillPath (u); if (level > 0.004) { juce::Graphics::ScopedSaveState s (g); const float l = cl ((float) level); g.reduceClipRegion (R (X (-l), f.getY() - 4, X (l) - X (-l), f.getHeight() + 8).toNearestInt()); g.setColour (colour.withAlpha (0.30f)); g.fillPath (u); }   // (how much of the curve the sound uses right now)
    if (first || ! fx->from.empty())   // the other shape, quietly, and what AMOUNT makes of the two right now
    {
        const auto o = fx->shapeAt (! first); juce::Path oq, now, od; for (int i = 0; i <= 200; ++i) { const float x = -1 + (float) i / 100.0f; const P z (X (x), Y (cl (WaveshaperEffect::along (o, x), -1, 1))), n (X (x), Y (cl (fx->transfer (x), -1, 1))); if (i) { oq.lineTo (z); now.lineTo (n); } else { oq.startNewSubPath (z); now.startNewSubPath (n); } }
        const float da[] { 3, 5 }; juce::PathStrokeType (1.6f).createDashedStroke (od, oq, da, 2); g.setColour (colour.withAlpha (0.65f)); g.fillPath (od); g.setColour (W (0.85f)); stroke (g, now, 1.4f);
    }
    g.setColour (shineOn (colour, 0.24f)); stroke (g, q, 7.0f); g.setColour (shineOn (colour.brighter (0.2f), 1.12f)); stroke (g, q, 2.6f);
    const bool many = v.size() > 20; const float dot = many ? 7.0f : 10.0f;   // (a shape with many points: smaller ones)
    for (size_t i = 0; i < v.size(); ++i)
    {
        if (i + 1 < v.size() && (v[i + 1].x - v[i].x) / dr > (many ? 0.06f : 0.03f) && std::abs ((v[i].x + v[i + 1].x) * 0.5f / dr) < 1.0f) { const float m = (v[i].x + v[i + 1].x) * 0.5f / dr; const bool h = (int) i == (held >= 0 ? (heldBend ? held : -1) : (hotBend ? hot : -1)); const R b = R (h ? 10.0f : 7.0f, h ? 10.0f : 7.0f).withCentre ({ X (m), Y (at (m)) }); g.setColour (juce::Colour (0xff0b0b0e)); g.fillEllipse (b); g.setColour (colour.brighter (0.4f)); g.drawEllipse (b, 1.4f); }
        if ((dr > 6 && named && v.size() > 9 && (i + 1) % 2 == 0) || std::abs (v[i].x / dr) > 1.001f) continue; const P z (X (v[i].x / dr), Y (v[i].y)); const bool h = (int) i == (held >= 0 ? (heldBend ? -1 : held) : (hotBend ? -1 : hot)); g.setColour (W()); g.fillEllipse (R (h ? 14.0f : dot, h ? 14.0f : dot).withCentre (z)); g.setColour (colour); g.fillEllipse (R (dot * 0.5f, dot * 0.5f).withCentre (z));
    }
    word (g, "in", R (30, 14).withCentre ({ f.getRight() - 12, Y (0) + 11 }), body (11.0f), W (0.45f), juce::Justification::centred); word (g, "out", R (30, 14).withCentre ({ X (0) + 17, f.getY() + 8 }), body (11.0f), W (0.45f), juce::Justification::centred);
}
int ShaperView::find (P p, bool& bend) const
{
    bend = false; if (fx == nullptr) return -1; const auto v = fx->shapeAt (first); int best = -1; float d = 14.0f; for (size_t i = 0; i < v.size(); ++i) { const float e = toScreen (v[i].x / push(), v[i].y).getDistanceFrom (p); if (e < d) { d = e; best = (int) i; } } if (best >= 0) return best;
    const bool mine = first || fx->mode == WaveshaperEffect::drawn; d = 11.0f; for (size_t i = 0; i + 1 < v.size(); ++i) { if ((v[i + 1].x - v[i].x) / push() <= 0.03f) continue; const float m = (v[i].x + v[i + 1].x) * 0.5f, e = toScreen (m / push(), mine ? WaveshaperEffect::along (v, m) : fx->transfer (m)).getDistanceFrom (p); if (e < d) { d = e; best = (int) i; bend = true; } } return best;
}
void ShaperView::put (std::vector<Node> v)
{
    if (alike && held >= 0 && held < (int) v.size() && v[(size_t) held].x < -0.001f) { std::vector<Node> w; for (size_t i = v.size(); i-- > 0;) w.push_back ({ -v[i].x, -v[i].y, i > 0 ? -v[i - 1].bend : 0.0f }); v = w; }
    if (alike) { std::vector<Node> up; for (auto& n : v) if (n.x > 0.001f) up.push_back (n); std::vector<Node> o; for (size_t i = up.size(); i-- > 0;) o.push_back ({ -up[i].x, -up[i].y, i > 0 ? -up[i - 1].bend : 0.0f }); float mid = 0; for (size_t i = 0; i + 1 < v.size(); ++i) if (v[i].x <= 0.001f && v[i + 1].x > 0.001f) mid = v[i].bend; if (! o.empty()) o.back().bend = -mid; o.push_back ({ 0, 0, mid }); for (auto& n : up) o.push_back (n); v = o; }
    change ([this, v] { fx->setShape (first, v); });
}
void ShaperView::mouseMove (const juce::MouseEvent& e) { bool b; const int h = find (e.position, b); if (h != hot || b != hotBend) { hot = h; hotBend = b; repaint(); } setMouseCursor (h < 0 ? juce::MouseCursor::NormalCursor : b ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::PointingHandCursor); }
void ShaperView::mouseExit (const juce::MouseEvent&) { hot = -1; repaint(); }
void ShaperView::mouseDown (const juce::MouseEvent& e) { held = find (e.position, heldBend); if (held >= 0) { bendFrom = fx->shapeAt (first)[(size_t) held].bend; yFrom = e.position.y; } repaint(); }
void ShaperView::mouseDrag (const juce::MouseEvent& e)
{
    if (held < 0 || fx == nullptr) return; auto v = fx->shapeAt (first); if (held >= (int) v.size()) return; const auto h = (size_t) held;
    if (heldBend) { const float way = v[h + 1].y >= v[h].y ? 1.0f : -1.0f; v[h].bend = cl (bendFrom + way * (e.position.y - yFrom) / 110.0f, -1, 1); put (v); return; }
    auto p = toCurve (e.position); p.x = cl (p.x * push(), -1, 1); if (snap && ! e.mods.isShiftDown()) { auto s = [] (float q) { const float k = std::round (q * 8) / 8; return std::abs (q - k) < 0.035f ? k : q; }; p = { s (p.x), s (p.y) }; }
    const bool end = h == 0 || h + 1 == v.size(); v[h].x = end ? v[h].x : juce::jlimit (v[h - 1].x + 0.004f, v[h + 1].x - 0.004f, p.x); v[h].y = p.y; put (v);
}
void ShaperView::mouseUp (const juce::MouseEvent&) { held = -1; repaint(); }
void ShaperView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (fx == nullptr) return; bool b; const int h = find (e.position, b); auto v = fx->shapeAt (first);
    if (h >= 0 && b) { v[(size_t) h].bend = 0; put (v); return; } if (h >= 0) { if (h > 0 && h + 1 < (int) v.size()) { v.erase (v.begin() + h); put (v); } return; }
    const auto p = toCurve (e.position); v.push_back ({ cl (p.x * push(), -1, 1), p.y, 0 }); std::stable_sort (v.begin(), v.end(), [] (auto& q, auto& w) { return q.x < w.x; }); put (v);
}
void ShaperView::flip() { if (fx == nullptr) return; auto v = fx->shapeAt (first); for (auto& n : v) n.y = -n.y; change ([this, v] { fx->setShape (first, v); }); }
void ShaperView::reset() { if (fx != nullptr) change ([this] { if (first) fx->from.clear(); else fx->setNodes (WaveshaperEffect::startShape (6)); }); }
// ---- ColourView -------------------------------------------------------------------------------------------------------------
using WS = WaveshaperEffect;
float ColourView::xOf (double hz) const { return (float) (std::log (hz / 20.0) / std::log (1000.0)) * (float) getWidth(); }
double ColourView::hzAt (float x) const { return 20.0 * std::pow (1000.0, (double) x / juce::jmax (1, getWidth())); }
float ColourView::yOf (double db) const { return (float) getHeight() * 0.5f - (float) (db / WS::mostColour) * ((float) getHeight() * 0.5f - 13.0f); }
P ColourView::node (int k) const { if (fx == nullptr) return {}; const double hz = k == 0 ? 62.0 : (double) fx->p (WS::hertz); return { xOf (hz), yOf (juce::jlimit (-WS::mostColour, WS::mostColour, fx->colourDb (hz))) }; }
void ColourView::show (WS* w, std::shared_ptr<const juce::AudioBuffer<float>> b, double rate) { fx = w; feed.sound (b, rate); repaint(); }
void ColourView::tick (double dt) { if (feed.step (playing ? playing() : -1.0, dt)) repaint(); }
void ColourView::paint (juce::Graphics& g)
{
    if (fx == nullptr) return; const auto r = getLocalBounds().toFloat(); const bool on = fx->p (WS::colour) > 0.5f; const float dim = on ? 1.0f : 0.4f;
    {
        juce::Graphics::ScopedSaveState keep (g); box (g, r); for (double f : { 100.0, 1000.0, 10000.0 }) { g.setColour (W (0.06f)); g.fillRect (xOf (f), 0.0f, 1.0f, r.getHeight()); word (g, f >= 1000 ? juce::String (juce::roundToInt (f / 1000)) + "k" : juce::String (juce::roundToInt (f)), R (40, 14).withCentre ({ xOf (f) + 14, r.getBottom() - 9 }), body (10.5f), W (0.38f), juce::Justification::centred); } g.setColour (W (0.14f)); g.fillRect (0.0f, yOf (0), r.getWidth(), 1.0f);
        const int m = SpectrumFeed::points; juce::Path in, got; in.startNewSubPath (0, r.getBottom()); got.startNewSubPath (0, r.getBottom()); for (int i = 0; i < m; ++i) { const float u = (float) i / (float) (m - 1), s = feed.now[(size_t) i], up = on ? (float) fx->colourDb (20.0 * std::pow (1000.0, (double) u)) / 66.0f * cl (s * 12.0f) : 0.0f; in.lineTo (u * r.getWidth(), r.getBottom() - s * r.getHeight() * 0.86f); got.lineTo (u * r.getWidth(), r.getBottom() - cl (s + up) * r.getHeight() * 0.86f); }
        for (auto* p : { &in, &got }) { p->lineTo (r.getRight(), r.getBottom()); p->closeSubPath(); } g.setColour (W (0.10f)); g.fillPath (in); g.setColour (shineOn (colour, 0.30f * dim)); g.fillPath (got);   // (grey: the sound; colour: what the curve gets)
        juce::Path q; for (int k = 0; k <= 400; ++k) { const double u = k / 400.0; const P z ((float) u * r.getWidth(), yOf (juce::jlimit (-WS::mostColour * 1.1, WS::mostColour * 1.1, fx->colourDb (20.0 * std::pow (1000.0, u))))); if (k) q.lineTo (z); else q.startNewSubPath (z); }
        { juce::Path f = q; f.lineTo (r.getRight(), yOf (0)); f.lineTo (0, yOf (0)); f.closeSubPath(); g.setColour (shineOn (colour, 0.20f * dim)); g.fillPath (f); } g.setColour (shineOn (colour.brighter (0.2f), 1.1f * dim)); stroke (g, q, 2.4f);
    }
    for (int k = 0; k < 2; ++k)
    {
        const P z = node (k); const bool h = k == (held >= 0 ? held : hot); g.setColour (W (dim)); g.fillEllipse (R (h ? 15.0f : 11.0f, h ? 15.0f : 11.0f).withCentre (z)); g.setColour (colour); g.fillEllipse (R (5, 5).withCentre (z));
        const auto& a = fx->params[(size_t) (k ? WS::highs : WS::lows)]; const auto t = (k ? formatHz (fx->p (WS::hertz)) + "   " : "Lows   ") + (a.value > 0.004f ? "+" : "") + a.text(); const float w = juce::GlyphArrangement::getStringWidth (body (11.5f, true), t) + 8.0f; const bool left = z.x > r.getRight() - w - 24.0f; word (g, t, R (w, 16).withCentre ({ left ? z.x - 14 - w * 0.5f : z.x + 14 + w * 0.5f, juce::jlimit (12.0f, r.getBottom() - 12.0f, z.y + (z.y < 24.0f ? 12.0f : -12.0f)) }), body (11.5f, true), W (h ? 0.95f : 0.6f * dim), left ? juce::Justification::centredRight : juce::Justification::centredLeft);
    }
}
int ColourView::find (P p) const { int best = -1; float d = 18.0f; for (int k = 0; k < 2; ++k) if (const float e = node (k).getDistanceFrom (p); e < d) { d = e; best = k; } return best; }
void ColourView::mouseMove (const juce::MouseEvent& e) { const int h = find (e.position); if (h != hot) { hot = h; repaint(); } setMouseCursor (h == 0 ? juce::MouseCursor::UpDownResizeCursor : h == 1 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void ColourView::mouseExit (const juce::MouseEvent&) { hot = -1; repaint(); }
void ColourView::mouseDown (const juce::MouseEvent& e) { held = find (e.position); repaint(); }
void ColourView::mouseUp (const juce::MouseEvent&) { held = -1; repaint(); }
void ColourView::mouseDrag (const juce::MouseEvent& e)
{
    if (held < 0 || fx == nullptr || e.getDistanceFromDragStart() < 2) return; const int k = held; const float v = cl (((float) getHeight() * 0.5f - e.position.y) / ((float) getHeight() * 0.5f - 13.0f), -1, 1), amount = std::abs (v) < 0.03f ? 0.0f : v; const double hz = hzAt (e.position.x);
    change ([this, k, amount, hz] { fx->params[WS::colour].value = 1.0f; if (k == 0) fx->params[WS::lows].value = amount; else { auto& f = fx->params[WS::hertz]; f.value = juce::jlimit (f.min, f.max, (float) hz); fx->params[WS::highs].value = juce::jlimit (-1.0f, 1.0f, amount); } });
}
void ColourView::mouseDoubleClick (const juce::MouseEvent& e) { if (const int k = find (e.position); k >= 0 && fx != nullptr) change ([this, k] { fx->params[(size_t) (k ? WS::highs : WS::lows)].value = 0.0f; }); }
void ColourView::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { if (fx != nullptr) change ([this, w] { auto& v = fx->params[WS::width].value; v = cl (v + w.deltaY * 0.4f); }); }
// ---- ShapePicker
R ShapePicker::cell (int i) const { const float w = ((float) getWidth() + 6.0f) / 8.0f, h = ((float) getHeight() + 6.0f) / 2.0f; return { (float) (i % 8) * w, (float) (i / 8) * h, w - 6.0f, h - 6.0f }; }
int ShapePicker::at (P p) const { for (int i = 0; i < count(); ++i) if (cell (i).contains (p)) return i; return -1; }
void ShapePicker::paint (juce::Graphics& g)
{
    static const WS plain; const int now = fx != nullptr && fx->named() ? fx->kind : -1;
    for (int i = 0; i < count(); ++i)
    {
        const int which = group * count() + i; const auto b = cell (i); const bool on = i == over, chosen = which == now; g.setColour (slab (on ? 0.5f : 0.0f)); g.fillRoundedRectangle (b, 8.0f); juce::Path q; const float far = WS::wideOf (which);
        for (int k = 0; k <= 240; ++k) { const float x = -1 + (float) k / 120.0f; const P z (b.getCentreX() + x * 27.0f, b.getCentreY() - 7.0f - plain.curveAt (which, x * far) * 11.5f); if (k) q.lineTo (z); else q.startNewSubPath (z); }
        const auto ink = chosen ? menuLit (colour) : on ? colour.brighter (0.25f) : W (0.62f); g.setColour (ink); stroke (g, q, 1.6f); word (g, WS::shapeName (which), b.withTop (b.getBottom() - 17.0f), body (10.4f, on || chosen), ink, juce::Justification::centred);
        if (chosen && framesOn()) drawCorners (g, b.reduced (1.0f), ink, 7.0f, 2.0f);
    }
}
void ShapePicker::mouseMove (const juce::MouseEvent& e) { const int o = at (e.position); if (o != over) { over = o; repaint(); } setMouseCursor (o >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void ShapePicker::mouseUp (const juce::MouseEvent& e) { if (const int i = at (e.position); i >= 0 && onPick) onPick (group * count() + i); }
// ---- the time menu ----------------------------------------------------------------------------------------------------------
namespace
{
struct NoteGrid final : public juce::PopupMenu::CustomComponent
{
    NoteGrid (int note_, juce::Colour c, double b, bool speed_, std::function<void (int)> p) : juce::PopupMenu::CustomComponent (false), note (note_), bpm (b), speed (speed_), colour (c), pick (std::move (p)) {}
    void getIdealSize (int& w, int& h) override { w = 300; h = 84 + Param::numDivisions * 27; }
    R cell (int row, int col) const { return { 18.0f + (float) col * 90.0f, 68.0f + (float) row * 27.0f, 88.0f, 25.0f }; }
    R ms() const { return { 18, 10, 110, 26 }; }
    void paint (juce::Graphics& g) override
    {
        const auto lit = menuLit (colour); word (g, speed ? "Hertz" : "Milliseconds", ms(), body (15.0f, true), note == 0 || over == 100 ? lit : W (0.9f)); word (g, "Notes", R (142, 10, 60, 26), body (15.0f, true), note > 0 ? lit : W (0.42f)); word (g, juce::String (juce::roundToInt (bpm)) + " BPM", R (200, 10, 84, 26), body (11.5f), W (0.4f), juce::Justification::centredRight);
        const char* kd[] { "Straight", "Dotted", "Triplet" }; for (int k = 0; k < 3; ++k) word (g, kd[k], R (18.0f + (float) k * 90.0f, 44, 84, 18), body (11.5f), W (0.42f));
        for (int i = 0; i < Param::numDivisions; ++i) for (int k = 0; k < 3; ++k) { const int n = Param::noteFrom (i, k); const auto d = Param::noteName (n).upToFirstOccurrenceOf (" ", false, false); word (g, d + (k == 1 ? " ." : k == 2 ? " T" : ""), cell (i, k), body (15.0f, true), n == note || n == over ? lit : W (0.9f)); }
    }
    int at (P p) const { if (ms().contains (p)) return 100; for (int i = 0; i < Param::numDivisions; ++i) for (int k = 0; k < 3; ++k) if (cell (i, k).contains (p)) return Param::noteFrom (i, k); return -1; }
    void mouseMove (const juce::MouseEvent& e) override { const int o = at (e.position); if (o != over) { over = o; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { const int o = at (e.position); if (o < 0) return; if (pick) pick (o == 100 ? 0 : o); triggerMenuItem(); }
    int note, over = -1; double bpm; bool speed; juce::Colour colour; std::function<void (int)> pick;
};
}
void showNoteMenu (juce::Component& target, const Param& p, juce::Colour c, double bpm, std::function<void (int)> done)
{
    juce::PopupMenu m; m.addCustomItem (1, std::make_unique<NoteGrid> (p.note, c, bpm, p.unit == Unit::hz, std::move (done)), nullptr, "Time"); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target));
}
juce::Image noteMenuForTests (const Param& p, juce::Colour c, int over) { NoteGrid n (p.note, c, 120, p.unit == Unit::hz, {}); n.over = over; int w = 0, h = 0; n.getIdealSize (w, h); n.setSize (w, h); juce::Image im (juce::Image::RGB, w * 2, h * 2, true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.fillAll (juce::Colour (0xff131318)); n.paint (g); return im; }
}
