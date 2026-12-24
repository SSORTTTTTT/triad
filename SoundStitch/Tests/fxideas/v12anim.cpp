#include "v12.h"
#include "../../Source/FxArt.h"
namespace v12
{
using namespace ss::ui;
// ---- Distortion: ridges coming at you from the floor and the ceiling. DRIVE makes them jagged, TONE takes the colour out, MIX sets how fast they come.
// The outline is a hilly line sent through the type's own curve, so every type has its own ridges ----
namespace
{
d hill (d x, d s) { return .62 * sin (TAU * (x * 1.1 + hs (s))) + .38 * sin (TAU * (x * 2.3 + hs (s + 3))); }
d teeth (d x, d s) { return tri (3 * x + hs (s + 5)) * .5 + tri (7 * x + hs (s + 6)) * .36 + tri (15 * x + hs (s + 7)) * .24; }
d shaped (int type, d x, d s, const Dist& q)
{
    const d jag = q.drive * (type == 0 ? .52 : type == 2 ? .8 : .55), in = hill (x, s) * (1 - .25 * jag) + teeth (x, s) * jag, g = 1 + 3.2 * q.drive;
    switch (type)
    {
        case 0:  return .92 * tanh (in * g * .9 + .3) + .12 * q.drive * teeth (2.3 * x, s + 9);                                                       // tube: round shoulders
        case 1:  return cl (in * g * 1.05, -.62, .62) / .62;                                                                                            // hard: flat tops, sharp corners
        case 2:  return in > 0 ? pow (cl (in * (.75 + .35 * q.drive)), mix (.9, 1.7, q.drive)) * 1.75 - .55 : -.55 + .3 * in;                            // diode: only one side gets through, as spikes
        case 3:  return sin (in * (1.4 + 5.2 * q.drive));                                                                                              // fold: every peak folds back down on itself
        default: return abs (in) * (1.7 + .5 * q.drive) - .72;                                                                                          // rectify: what was below is flipped up, sharp notches in between
    }
}
}
void distortion (const Dist& q)
{
    const int fl = (int) floor (q.travel); const d ft = q.travel - fl, t = cl (q.tone); const auto keep = col;
    col = keep.withMultipliedSaturation ((float) mix (.10, 1.05, pow (t, .8))).withMultipliedBrightness ((float) mix (.62, 1.0, t));
    const d glow = mix (.42, 1, t);
    for (int side = 1; side >= -1; side -= 2)
        for (int k = 6; k >= -2; --k)
        {
            const d z = 1 - (k + 1 - ft) / 7; if (z < .015) continue; const int id = k + fl; const d s = id * 1.37 + (side < 0 ? 40 : 0);
            const d small = q.type == 2 && side < 0 ? .45 : q.type == 4 && side < 0 ? .8 : 1;
            const d y0 = side * (5 + 58 * z * z), A = (4 + 26 * z) * .66 * small; const bool front = ((id % 4) + 4) % 4 == 0;
            auto f = [&, y0, A, s, z, side] (d u) { return y0 - side * A * (.35 + shaped (q.type, .8 * (u - .5) / (.45 + .55 * z), s, q)); };
            const int n = q.type == 0 ? 220 : 420; und (-124, 124, f, side * 72, 1, 2, n);
            switch (q.type)
            {
                case 0: und (-124, 124, f, side * 72, (.10 + .26 * z) * glow, 0, n); plt (-124, 124, f, (.03 + .09 * z) * glow, 3 + 5 * z, 0, n, false); plt (-124, 124, f, (.2 + .8 * z) * glow, .9 + 1.3 * z, front && t > .35, n, false); break;
                case 1: for (int i = 0; i < 124; ++i) { const d x = -124 + 2 * i, y = f (i / 124.0); ln (x, y, x, side * 72, (.05 + .34 * z * z) * glow, .7 + .5 * z); } plt (-124, 124, f, (.2 + .8 * z) * glow, 1 + 1.4 * z, front && t > .35, n, false); break;
                case 2: und (-124, 124, f, side * 72, .12 * z * glow, 0, n); plt (-124, 124, f, (.2 + .8 * z) * glow, .8 + 1.1 * z, 0, n, false);
                    for (int i = 1; i < 140; ++i) { const d u = i / 140.0, h = side * (y0 - f (u)); if (h > A * 1.0 && side * (y0 - f (u - .007)) <= h && side * (y0 - f (u + .007)) < h) { hal (-124 + 248 * u, f (u), 4 + 10 * z, z * glow * .8); dt (-124 + 248 * u, f (u), .7 + 1.7 * z, z * glow, t > .35); } } break;
                case 3: for (int m = 3; m >= 0; --m) plt (-124, 124, [&, m] (d u) { return f (u) + side * m * (1.6 + 4.2 * z); }, (m ? .5 - .13 * m : 1) * (.15 + .85 * z) * glow, m ? .9 : 1 + 1.2 * z, m == 0 && front && t > .35, n, false); break;
                default: und (-124, 124, f, side * 72, (id & 1 ? .78 : .16) * cl (z * 1.5) * glow, 0, n); plt (-124, 124, f, (.2 + .8 * z) * glow, .9 + 1.3 * z, !(id & 1) && t > .35, n, false);
            }
        }
    col = keep;
}
// ---- Delay: every repeat is one blink. PERIOD: how far apart. FEEDBACK: how many, and how long each one stays. MIX: how bright they are ----
void delayLook (int look, const std::vector<Tap>& taps, d period, d fb, d m)
{
    auto level = [&] (const Tap& q, d late) { const d t = q.age - late; if (t < 0) return 0.0; const d stay = q.note ? .09 : cl (period * mix (.22, .75, fb), .03, .7); return q.amp * exp (-t / stay) * cl (t / .012); };
    if (look == 0)          // the tiles you have now: each repeat opens from the middle and fades
        for (int i = 0; i < 25; ++i) for (int j = 0; j < 14; ++j)
        {
            const d x = (i - 12) * 10.2, y = (j - 6.5) * 10.2, r = sqrt (x * x + y * y * 1.4) / 124; d v = 0, w = 0;
            for (auto& q : taps) { const d reach = q.note ? .5 : .35 + .75 * q.amp, e = level (q, r * mn (.12, period * .4)) * cl ((reach - r) * 4 + .35); (q.note ? w : v) = mx (q.note ? w : v, e); }
            rc (x, y, 7.6, 7.6, .05 + .95 * v * mix (.12, 1, m), 0, true, 1.6); if (w > .04) rc (x, y, 7.6, 7.6, .55 * w, 1, true, 1.6);
        }
    else if (look == 1)     // steps: the echo walks to the right, one column for each repeat, lower every time
        for (int k = 0; k < 14; ++k)
        {
            d v = 0; for (size_t n = 0; n < taps.size(); ++n) { const int step = taps[n].note ? 0 : (int) juce::roundToInt (std::log (mx (taps[n].amp, 1e-4)) / std::log (cl (fb, .05, .97))); if (step == k) v = mx (v, level ({ taps[n].age, 1, taps[n].note }, 0)); }
            const d h = (k == 0 ? 1 : pow (fb, k)), x = -110 + k * 17, H = 7 + 92 * h; const d br = k == 0 ? 1 : mix (.15, 1, m);
            rc (x, 0, 11, H, .07 + .10 * h, 0, true, 3); rc (x, 0, 11, H, v * br, k == 0, true, 3); if (v > .05) hal (x, 0, 16 + H * .35, v * br * .3, k == 0);
        }
    else                    // frames: every repeat is the same frame, further away
        for (int k = 13; k >= 0; --k)
        {
            d v = 0; for (auto& q : taps) { const int step = q.note ? 0 : (int) juce::roundToInt (std::log (mx (q.amp, 1e-4)) / std::log (cl (fb, .05, .97))); if (step == k) v = mx (v, level ({ q.age, 1, q.note }, 0)); }
            const d s = pow (.80, k), h = k == 0 ? 1 : pow (fb, k * .6), br = k == 0 ? 1 : mix (.15, 1, m); if (k && pow (fb, k) < .004) continue;
            rc (0, 0, 236 * s, 128 * s, .10 + .16 * h, 0, false, 9 * s, 1); if (v > .02) { rc (0, 0, 236 * s, 128 * s, v * br * .26 * h, k == 0, true, 9 * s); rc (0, 0, 236 * s, 128 * s, v * br, k == 0, false, 9 * s, 1.2 + 2 * s); }
        }
}
// ---- Diffuser: the phase, once down for every stage, over solid colour ----
void diffuserLook (int look, d fc, d res, d shape, d t)
{
    const int n = 2400; const d sr = 48000, Q = exp (5.26 * res * res) / 32, w0 = TAU * fc / sr, al = sin (w0) / (2 * Q); const int stages = ss::filters::diffuserStages ((float) shape);
    std::vector<d> y ((size_t) n + 1); std::vector<bool> jump ((size_t) n + 1, false); d prev = 0, turns = 0, lastV = 0;
    for (int i = 0; i <= n; ++i)
    {
        const d f = 20 * pow (1000.0, (d) i / n), w = TAU * f / sr; const std::complex<d> z = std::polar (1.0, -w); const auto h = ((1 - al) - 2 * cos (w0) * z + (1 + al) * z * z) / ((1 + al) - 2 * cos (w0) * z + (1 - al) * z * z);
        d ph = -std::arg (h); if (i == 0) { if (ph < 0) ph += TAU; turns = ph; } else { d dd = ph - prev; while (dd < -PI) dd += TAU; while (dd > PI) dd -= TAU; turns += dd; } prev = ph;
        const d v = fr (turns * stages / TAU); jump[(size_t) i] = i > 0 && v < lastV - .5; lastV = v; y[(size_t) i] = v;
    }
    const d top = -50, bot = look == 1 ? 40 : 52, X0 = -124, X1 = 124; auto X = [&] (int i) { return mix (X0, X1, (d) i / n); }; auto Y = [&] (d v) { return mix (top, bot, v); };
    juce::Path line, fill; fill.startNewSubPath (pt (X0, 71)); int lines = 0;
    for (int i = 0; i <= n; ++i) { if (jump[(size_t) i]) { ++lines; fill.lineTo (pt (X (i), Y (1))); line.lineTo (pt (X (i), Y (1))); line.lineTo (pt (X (i), Y (0))); fill.lineTo (pt (X (i), Y (0))); } const P q = pt (X (i), Y (y[(size_t) i])); i ? line.lineTo (q) : line.startNewSubPath (q); fill.lineTo (q); }
    fill.lineTo (pt (X1, 71)); fill.closeSubPath(); const d many = cl (lines / 45.0);
    if (look == 1) { G->setGradientFill (juce::ColourGradient (C (.85, 0), pt (0, top), C (.12, 0), pt (0, 71), false)); G->fillPath (fill); } else { G->setColour (C (.72, 0)); G->fillPath (fill); }
    { juce::Graphics::ScopedSaveState k (*G); G->reduceClipRegion (fill); for (int s = -1; s <= 1; s += 2) { const d u = fr (t), at = cl (std::log (fc / 20) / std::log (1000.0)) * 248 - 124 + s * 200 * u; juce::ColourGradient g (C (0, 1), pt (at - 55, 0), C (0, 1), pt (at + 55, 0), false); g.addColour (.5, C (.13 * sin (PI * u), 1)); G->setGradientFill (g); G->fillRect (R ((float) at - 55, -70, 110, 142)); } }
    stk (line, 1 - .35 * many, 1.7 - .8 * many, 1, many < .4);
}
// ---------------------------------------------------------------------------------------------------------------------------------------------------------------
namespace
{
struct Turn { const char* name; const char* says; };
d updown (d u) { return u < .42 ? sm (u / .42) : u < .55 ? 1 : 1 - sm ((u - .55) / .45); }
}
int anims (const juce::File& out, const juce::String& what)
{
    const d fps = 25;
    if (what == "anim-dist")
    {   // one knob after the other, the others stay where they are
        const int w = 1120, h = 440; Frames fr_ { out.getChildFile ("dist") }; const auto c = cA; d travel = 0; const d rest[] { .35, .8, .35 }; const char* nm[] { "Drive", "Tone", "Mix" };
        const char* say[] { "Drive: the ridges get jagged", "Tone down: the colour fades away", "Mix: it comes at you faster" };
        for (int k = 0; k < 3; ++k) for (int f = 0; f < 95; ++f)
        {
            d v[] { rest[0], rest[1], rest[2] }; const d u = f / 95.0, e = updown (cl ((u - .08) / .9)); v[k] = k == 0 ? mix (.0, 1, e) : k == 1 ? mix (1, 0, e) : mix (0, 1, e);
            if (k != 0) v[0] = .55; if (k == 2) v[1] = .85; travel += (.22 + 2.6 * v[2] * v[2]) / fps;
            auto im = canvas (w, h, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black);
            for (int q = 0; q < 3; ++q) knob (g, 78 + q * 112, 236, 27, nm[q], q == 1 ? (v[1] > .5 ? juce::String (18.0 * pow (1000 / 18000.0, 1 - v[1]), 1) + " kHz" : juce::String (juce::roundToInt (18000 * pow (500 / 18000.0, 1 - v[1]))) + " Hz") : juce::String (juce::roundToInt (v[q] * 100)) + "%", v[q], c, q == k ? 1 : 0);
            word (g, "Distortion", R (32, 24, 300, 34), hf (26), lit (c)); word (g, say[k], R (32, 58, 340, 22), bf (14), W (.62));
            inBox (g, R (376, 24, 720, 392), c, [&] { distortion ({ 0, v[0], v[1], v[2], travel }); });
            fr_.add (im);
        }
        return 0;
    }
    if (what == "anim-types")
    {
        const int w = 1200, h = 585; Frames fr_ { out.getChildFile ("types") }; d travel = 0; const char* nm[] { "Tube", "Hard", "Diode", "Fold", "Rectify" }; const char* say[] { "round and warm", "flat tops, sharp corners", "spikes on one side", "peaks fold back down", "everything flipped up" };
        for (int f = 0; f < 150; ++f)
        {
            const d dr = .12 + .88 * (.5 - .5 * cos (TAU * f / 150.0)); travel += 1.0 * 4 / 150.0 * 2;
            auto im = canvas (w, h, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black);
            for (int i = 0; i < 5; ++i)
            {
                const float cw = 380, x = i < 3 ? 15 + i * 395.0f : 212 + (i - 3) * 395.0f, y = i < 3 ? 15.0f : 300.0f;
                inBox (g, R (x, y, cw, 213), cA, [&] { distortion ({ i, dr, .85, .5, travel }); }); word (g, nm[i], R (x + 6, y + 219, 200, 24), bf (17, true), lit (cA)); word (g, say[i], R (x + 6, y + 219, cw - 12, 24), bf (14), W (.6), Rt); word (g, "Drive " + juce::String (juce::roundToInt (dr * 100)) + "%", R (x + 6, y + 241, 200, 20), bf (12.5), W (.5));
            }
            fr_.add (im);
        }
        return 0;
    }
    if (what == "anim-delay")
    {   // 120 BPM: a note every two seconds. Then each knob
        const int w = 1200, h = 430; Frames fr_ { out.getChildFile ("delay") }; struct St { const char* t; d per; const char* nt; d fb0, fb1, m0, m1; };
        const std::vector<St> st { { "Time 1/4", .5, "1/4", .6, .6, .8, .8 }, { "Time 1/8", .25, "1/8", .6, .6, .8, .8 }, { "Time 1/16", .125, "1/16", .6, .6, .8, .8 }, { "Feedback up: more repeats, each stays lit longer", .25, "1/8", .15, .88, .8, .8 }, { "Mix up: the repeats get brighter", .25, "1/8", .6, .6, .05, 1 } };
        const char* nl[] { "1  Tiles, each repeat opens and fades", "2  Steps, walking away", "3  Frames, further away each time" };
        for (size_t s = 0; s < st.size(); ++s)
        {
            const int reps = s < 3 ? 2 : 3; const int nf = (int) (reps * 1.8 * fps);
            for (int f = 0; f < nf; ++f)
            {
                const auto& q = st[s]; const d t = f / fps, u = (d) f / nf, fb = mix (q.fb0, q.fb1, floor (u * reps + 1e-6) / mx (1, reps - 1)), m = mix (q.m0, q.m1, floor (u * reps + 1e-6) / mx (1, reps - 1));
                std::vector<Tap> taps; const d nt = std::fmod (t, 1.8); taps.push_back ({ nt, 1, true }); for (int k = 1; k < 40; ++k) { const d age = nt - k * q.per, am = pow (fb, k); if (age < 0 || am < .012) break; taps.push_back ({ age, am, false }); }
                auto im = canvas (w, h, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black);
                for (int i = 0; i < 3; ++i) { const float x = 15 + i * 395.0f; inBox (g, R (x, 15, 380, 213), cC, [&] { delayLook (i, taps, q.per, fb, m); }); word (g, nl[i], R (x + 6, 234, 370, 24), bf (14.5, true), W (.9)); }
                word (g, q.t, R (40, 326, 460, 28), bf (18, true), lit (cC));
                knob (g, 660, 342, 24, "Time", q.nt, q.per == .5 ? .75 : q.per == .25 ? .55 : .35, cC, s < 3); knob (g, 790, 342, 24, "Feedback", juce::String (juce::roundToInt (fb * 100)) + "%", fb / .95, cC, s == 3); knob (g, 920, 342, 24, "Mix", juce::String (juce::roundToInt (m * 100)) + "%", m, cC, s == 4);
                fr_.add (im);
            }
        }
        return 0;
    }
    if (what == "anim-diff")
    {
        const int w = 1200, h = 470; Frames fr_ { out.getChildFile ("diff") }; const int nf = 200;
        for (int f = 0; f < nf; ++f)
        {
            const d u = (d) f / nf; const int k = u < .5 ? 0 : u < .75 ? 1 : 2; d stg = .25, fc = 150, rs = .15; if (k == 0) stg = 1.0 * updown (u / .5) + .02; if (k == 1) fc = 150 * pow (12.0, updown ((u - .5) / .25)); if (k == 2) rs = .15 + .6 * updown ((u - .75) / .25); if (k) stg = .22;
            auto im = canvas (w, h, 1); juce::Graphics g (im); g.fillAll (juce::Colours::black);
            for (int i = 0; i < 2; ++i) { const float x = 15 + i * 592.0f; inBox (g, R (x, 15, 578, 300), cC, [&] { diffuserLook (i, fc, rs, stg, u * 4); }); word (g, i ? "2  Colour fading down" : "1  One solid colour", R (x + 6, 320, 370, 24), bf (14.5, true), W (.9)); }
            word (g, k == 0 ? "Stages up: more and more lines" : k == 1 ? "Cutoff: they move along" : "Res: they gather at the cutoff", R (40, 388, 460, 28), bf (18, true), lit (cC));
            knob (g, 660, 402, 24, "Cutoff", fc >= 1000 ? juce::String (fc / 1000, 1) + " kHz" : juce::String (juce::roundToInt (fc)) + " Hz", std::log (fc / 8) / std::log (2500.0), cC, k == 1); knob (g, 790, 402, 24, "Res", juce::String (juce::roundToInt (rs * 100)) + "%", rs, cC, k == 2); knob (g, 920, 402, 24, "Stages", juce::String (ss::filters::diffuserStages ((float) stg)), stg, cC, k == 0);
            fr_.add (im);
        }
        return 0;
    }
    return 1;
}
}
