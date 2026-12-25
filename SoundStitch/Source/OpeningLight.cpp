// V13: before a sound is loaded (his pick: 295). Light comes on from above and falls on the floor; the longer it is left, the more it gets brighter and dimmer, slowly.
#include "Panels.h"

namespace ss::ui
{
namespace
{
constexpr float tau = juce::MathConstants<float>::twoPi;
float ramp (double t, double a, double b) { const float u = juce::jlimit (0.0f, 1.0f, (float) ((t - a) / (b - a))); return u * u * (3.0f - 2.0f * u); }
float easeOut (double u) { const float v = 1.0f - juce::jlimit (0.0f, 1.0f, (float) u); return 1.0f - v * v * v; }
float mix (float a, float b, float u) { return a + (b - a) * u; }
}
OpeningLight::OpeningLight (bool b, double s, double p) : beam (b), start (s), phase (p) { setInterceptsMouseClicks (false, false); }
void OpeningLight::want (bool w)
{
    if (w == wanted) { if (w && ! isTimerRunning()) run(); return; }
    const bool seen = wanted && t > 0.0 && juce::Time::getMillisecondCounterHiRes() - lastSeen < 300.0;   // (it went away while another tab was open: no need to show that)
    wanted = w; if (w) { left = 0.0; setVisible (true); if (onRise) onRise (1.0f); run(); } else if (! seen || ! isShowing()) { stopTimer(); setVisible (false); left = 1.0; if (onRise) onRise (1.0f); } else { left = 0.0; run(); }
}
void OpeningLight::run() { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (30); }
void OpeningLight::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.07, (now - last) * 0.001); last = now; if (! isShowing()) return; step (dt);
}
void OpeningLight::step (double dt)
{
    lastSeen = juce::Time::getMillisecondCounterHiRes(); t += dt; over += ((held ? 1.0f : 0.0f) - over) * (float) (1.0 - std::exp (-dt * 7.0));
    if (! wanted) { if (left == 0.0 && getTimerInterval() > 20) startTimerHz (60); left += dt / 0.7; if (onRise) onRise (juce::jmin (1.0f, easeOut (left))); if (left >= 1.0) { stopTimer(); setVisible (false); return; } }
    if (wanted) { const int hz = t < 6.5 || std::abs (over - (held ? 1.0f : 0.0f)) > 0.02f ? 30 : 20; if (isTimerRunning() && std::abs (getTimerInterval() - 1000 / hz) > 2) startTimerHz (hz); }   // it only breathes from then on: fewer pictures are enough
    repaint();
}
float OpeningLight::breath (double ph, double per) const
{
    return 1.0f + ramp (t, 2.4, 6.0) * (0.46f * (float) std::sin (tau * (t - 2.4) / per + ph) + 0.05f * (float) std::sin (tau * t / (per * 0.37) + ph * 2.0));
}
// worked out for every second point; everything that moves is a factor for a whole row or a whole column
void OpeningLight::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat(); const int nx = getWidth() / 2, ny = getHeight() / 2; if (nx < 8 || ny < 8) return; const float gone = wanted ? 0.0f : easeOut (left);
    if (! im.isValid() || im.getWidth() != nx || im.getHeight() != ny)
    {
        im = juce::Image (juce::Image::ARGB, nx, ny, true, juce::SoftwareImageType()); still.assign ((size_t) (nx * ny), 0.0f); grain.resize ((size_t) (nx * ny)); juce::Random r (5); for (auto& q : grain) q = r.nextFloat() + r.nextFloat() - 0.5f;
        if (beam) for (int j = 0; j < ny; ++j) { const float v = (float) j / (float) (ny - 1), w = 0.10f + 0.40f * v, down = (0.10f + 0.30f * std::pow (1.0f - v, 0.8f)) * (v < 0.80f ? 1.0f : std::exp (-(v - 0.80f) * 22.0f)) * ramp (v, 0.0, 0.05); for (int i = 0; i < nx; ++i) { const float x = ((float) i / (float) (nx - 1) - 0.5f) * 2.1f; still[(size_t) (j * nx + i)] = down * std::exp (-std::pow (std::abs (x) / w, 2.6f)); } }
        c1.resize ((size_t) nx); c2.resize ((size_t) nx); c3.resize ((size_t) nx);
    }
    const float pool = easeOut (beam ? (t - start - 0.55) / 1.3 : (t - start) / 1.6), front = -0.15f + 1.45f * easeOut ((t - start) / 1.25), rest = ramp (t, 2.4, 6.0), T = (float) t;
    const float br = (beam ? 1.18f * breath (phase, 6.8) * (1.0f + 0.55f * over) * 0.30f : 0.60f * breath (phase, 8.2) * 0.32f) * (1.0f - gone); if (t < start || br < 0.002f) return;
    if (beam)
    {
        const float wide = mix (0.20f, 0.62f, pool) * (1.0f + 0.05f * rest * std::sin (tau * T / 6.8f + (float) phase));
        for (int i = 0; i < nx; ++i) { const float x = ((float) i / (float) (nx - 1) - 0.5f) * 2.1f, d = x / wide; c1[(size_t) i] = std::exp (-d * d) * 0.75f; c2[(size_t) i] = 0.045f * std::exp (-x * x * 3.0f); c3[(size_t) i] = 0.5f * std::sin (x * 9.0f + T * 0.5f); }
    }
    else for (int i = 0; i < nx; ++i) { const float x = ((float) i / (float) (nx - 1) - 0.5f) / mix (0.12f, 0.34f, pool); c1[(size_t) i] = std::exp (-x * x); }
    for (int i = 0; i < nx; ++i) { const float u = (float) i / (float) (nx - 1), soft = ramp (juce::jmin (u, 1.0f - u), 0.0, 0.16); c1[(size_t) i] *= soft; if (beam) c2[(size_t) i] *= soft; }   // no edge at the sides
    const float R = (float) colour.getRed(), G = (float) colour.getGreen(), B = (float) colour.getBlue(), lit = ramp (pool, 0.0, 1.0);
    {
        juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly);
        for (int j = 0; j < ny; ++j)
        {
            const float v = (float) j / (float) (ny - 1), y = beam ? (v - 0.80f) / 0.085f : (v - 0.55f) / 0.15f, fl = std::exp (-y * y) * lit, sweep = beam ? ramp ((front - v) / 0.30f, 0.0, 1.0) : 0.0f, hz = std::sin (v * 7.0f - T * 0.35f);
            auto* p = reinterpret_cast<juce::PixelARGB*> (d.getLinePointer (j)); const float* s = &still[(size_t) (j * nx)]; const float* n = &grain[(size_t) (j * nx)];
            for (int i = 0; i < nx; ++i)
            {
                const float a = juce::jlimit (0.0f, 1.0f, br * (c1[(size_t) i] * fl + (beam ? s[i] * sweep + c2[(size_t) i] * (1.0f + c3[(size_t) i] * hz) * lit : 0.0f))), k = a < 0.0012f ? 0.0f : n[i];
                const int A = juce::jlimit (0, 255, (int) (a * 255.0f + k)); auto q = [&] (float c) { return (juce::uint8) juce::jlimit (0, A, (int) (a * c + k)); }; p[i].setARGB ((juce::uint8) A, q (R), q (G), q (B));
            }
        }
    }
    { juce::Graphics::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (b, 14.0f); g.reduceClipRegion (clip); g.setOpacity (1.0f); g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality); g.drawImage (im, b); }
    if (word.isEmpty()) return;
    const float q = ramp (t, start + 1.0, start + 1.8) * (1.0f - juce::jmin (1.0f, gone * 2.0f)) * (0.90f + 0.10f * (breath (start + 1.0, 6.8) - 1.0f) / 0.36f), h = b.getHeight(); if (q < 0.01f) return;
    g.setColour (menuLit (colour).withAlpha (juce::jlimit (0.0f, 1.0f, 0.9f * q))); g.setFont (heading (31.0f)); g.drawText (word, b.withTrimmedTop (h * 0.516f).withHeight (48.0f), juce::Justification::centred);
    g.setColour (paper().withAlpha (juce::jlimit (0.0f, 1.0f, 0.42f * q))); g.setFont (body (14.0f)); g.drawText ("or click", b.withTrimmedTop (h * 0.516f + 46.0f).withHeight (22.0f), juce::Justification::centred);
}
}
