// Flanger, Phaser, Chorus
#include "v15.h"
namespace v15
{
namespace
{
void flanger (int k, d T)
{
    const d A = A1(), L = now.level, m = .74; if (k == 9) T += now.rush * .55; const int rows = 44; const d hit = now.count;
    auto along = [&] (d i, d w)
    {
        const d B = .675 * (k == 10 ? .15 + 1.7 * L : 1), q = k == 15 ? .5 + (w - .5) * (1 + 2.4 * A) : w, a1 = q * .8 - T, a2 = q - T * .5, pointed = k == 8 ? A : 0;
        const d apart = k == 3 ? sg (floor (i) + .3) * 70 * A1 (.02, .22) * exp (-abs (floor (i)) / 6.0) : 0;
        return apart + i * 15 * (1 + .5 * B * mix (sin (TAU * a1), tw (a1 * 2), pointed)) + (12 + 13 * pointed) * B * mix (sin (TAU * a2), tw (a2 * 2), pointed);
    };
    auto place = [&] (d x, d w) -> P
    {
        d y = -69 + 138 * w; const d s = sg (x), r = hypot (x / 124, y / 95);
        switch (k)
        {
            case 1: x += 30 * Ring (r) * s * cl (abs (x) / 14); break;
            case 2: x *= 1 - .60 * Dip (.055, .05) + .42 * Dip (.20, .08); break;
            case 4: x += y * 1.15 * Spr (1.9, .30); break;
            case 5: for (d t : now.age) x += 46 * gau (w - 2.2 * t + .10, .13) * exp (-t * .8); break;
            case 7: { const d strip = floor (w * 11); x += (hs (strip * 3.1 + hit * 7) - .5) * 120 * E (.004, .13); break; }
            case 12: { const d z = 1 + 1.05 * A * gau (r, .55); x *= z; y *= z; break; }
            case 13: x += 26 * Two (r) * s * cl (abs (x) / 14); break;
            case 16: x *= 1 - .84 * A * gau (w - .5, .24); break;
            case 18: x *= 1 + 1.25 * A * w * w; break;
            default: break;
        }
        return pt (x, y);
    };
    std::unique_ptr<Mv> mv; if (k == 20) { const d z = 1.30 + .20 * A; mv = std::make_unique<Mv> (0, 0, .42 * Spr (1.35, .34), z); }
    if (k == 3) hal (0, 0, 60, .55 * A, 0); if (k == 14) hal (0, 0, 40 + 90 * A, .55 * A, 1);
    for (int i = -21; i <= 21; ++i) for (int j = 0; j < rows; ++j)
    {
        const d w0 = (d) j / rows, w1 = (j + 1.05) / rows, x0 = along (i, w0), r = hypot (x0 / 124, (w0 - .5) * 1.45); d wide = .64, wide1 = -1, gl = floor (pow (.5 + .5 * cos (TAU * ((w0 + .02) * 1.2 - T * 1.5 + i * .06)), 2) * 5 + .5) / 5, more = 0;
        switch (k)
        {
            case 1: more = 1.1 * Ring (r); break; case 13: more = Two (r); break; case 2: more = .7 * Dip (.20, .08); break; case 3: more = .9 * A * exp (-abs (i) / 3.0); break; case 4: more = .35 * A; break;
            case 5: for (d t : now.age) more += gau (w0 - 2.2 * t + .10, .13); break;
            case 6: { d q = 0; for (d t : now.age) q += gau (x0 / 248 + .5 - 1.7 * t + .12, .14); wide = .64 * abs (1 - 1.9 * mn (1, q)); more = 1.3 * q; break; }
            case 7: more = .9 * E (.004, .13); break; case 8: more = .55 * A; break; case 9: more = .45 * A; break; case 10: gl *= .25 + 1.1 * L; more = .5 * L * L; break;
            case 11: { const d cut = A1 (.01, .24) * (.25 + .45 * hs (i * 3.7 + hit)); auto rest = [&] (d w) { return i & 1 ? 1 - cut - w : w - cut; }; if (rest (w0) <= 0 && rest (w1) <= 0) continue; wide = (.64 + .10 * A) * cl (rest (w0) / .18); wide1 = (.64 + .10 * A) * cl (rest (w1) / .18); more = .7 * A * exp (-mx (0, rest (w0)) * 6); break; }
            case 12: more = .9 * A * gau (r, .5); break;
            case 14: { d q = 0; for (d t : now.age) q += gau (t - .02, .03); gl = gl * (1 - .85 * mn (1, q)) ; more = 1.5 * A * gau (r, .25 + 1.6 * mn (1, now.age[0])); break; }
            case 15: more = .6 * A * gl; break; case 16: more = 1.2 * A * gau (w0 - .5, .20); break;
            case 17: { auto s = [&] (d w) { const d q = w * 4 + i * .37, p1 = q - floor (q); return p1 < .82 ? p1 / .82 : (1 - p1) / .18; }; wide = .64 * (1 - .62 * A) + 1.5 * A * pow (s (w0), 2.2); wide1 = .64 * (1 - .62 * A) + 1.5 * A * pow (s (w0 + 1.0 / rows), 2.2); more = .55 * A * pow (s (w0), 2); break; }
            case 18: more = .8 * A * w0 * w0; break; case 19: more = .5 * A; break; case 20: more = .4 * A; break; default: break;
        }
        P a1 = place (x0, w0), b1 = place (along (i + wide, w0), w0), c1 = place (along (i + (wide1 >= 0 ? wide1 : wide), w1), w1), d1 = place (along (i, w1), w1);
        if (k == 19) { const d q = E (.01, .20), h1 = hs (i * 5.3 + j * 1.7 + hit), z = 1 - .55 * mn (1, q); const P c = (a1 + b1 + c1 + d1) * .25f, go = pt (c.x * .30 * q + 16 * (h1 - .5) * q, c.y * .34 * q + 10 * (hs (i + j * 9.1 + hit) - .5) * q); if (j % 3 == 2 && q > .05) continue; for (auto* z1 : { &a1, &b1, &c1, &d1 }) *z1 = c + (*z1 - c) * (float) z + go; }
        juce::Path q; q.addQuadrilateral (a1.x, a1.y, b1.x, b1.y, c1.x, c1.y, d1.x, d1.y); const d al = (.16 + .84 * gl) * mix (.30, 1.0, m) * (j % 2 ? .88 : 1) + .10 * m + .5 * more, white = (i % 4 == 0 && gl > .5 ? .62 : 0) + .85 * cl (more - .25);
        G->setColour (col.interpolatedWith (juce::Colours::white, (float) cl (white)).withAlpha ((float) cl (al))); G->fillPath (q);
    }
}
void phaser (int k, d T)
{
    const d A = A1(), L = now.level, m = .8, hit = now.count, t0 = now.age[0]; if (k == 7) T += now.rush * .9; d open = 1.02, ox = 0; const d oy = -60; const int n = 34, segs = 16; d bri = mix (.30, 1, m), lamp = 1;
    if (k == 3) open *= 1 - .80 * Dip (.045, .045) + .55 * Dip (.19, .08); if (k == 8) { open = .28 + 1.05 * L; bri *= .35 + .8 * L; } if (k == 5) ox = 62 * Spr (1.35, .42); if (k == 20) { const d q = mn (1, Dip (.03, .035)); bri *= 1 - .95 * q; lamp = 1 - q; }
    auto notch = [&] (d th) { d w = 1; for (int q = 0; q < 3; ++q) w *= 1 - .93 * exp (-pow ((th - 1.02 * .82 * sin (TAU * (T * .25 + q * .28 + q * .21)) * (k == 2 ? 1 - .2 * A : 1)) / (.085 * (k == 2 ? 1 + 3.2 * A1 (.02, .26) : 1)), 2)); return w; };
    auto at = [&] (d th, d r, int i) -> P
    {
        switch (k)
        {
            case 4: th += .40 * Spr (1.9, .34) * sin (r / 38 - 8 * mn (1.2, t0)); break;
            case 5: { const d x1 = 330 * sin (th), y1 = oy + 330 * cos (th); return pt (mix (ox, x1, r / 330), mix (oy, y1, r / 330)); }
            case 9: if (r > 5) th += (hs (i * 7.7 + floor (r / 18) * 3.1 + hit * 5 + floor (now.t * 16)) - .5) * .34 * E (.006, .15) * mn (1, r / 60); break;
            case 10: th += .26 * Ring (r / 190, 1.7, .07, .6) * sin (i * 1.7 + 1) + sg (th + .001) * .20 * Ring (r / 190, 1.7, .12, .6); break;
            case 16: th += sg (th) * .62 * A1 (.02, .22) * exp (-abs (th) / .42); break;
            case 17: th += 1.35 * Spr (1.1, .36) * r / 190; break;
            default: break;
        }
        return pt (ox + r * sin (th), oy + r * cos (th));
    };
    if (k == 11) for (int i = -n; i <= n; ++i) { const d th = i * open / n; ln (0, 64, 330 * sin (th), 64 - 330 * cos (th), .85 * A * (i % 2 ? .4 : .8), 1.5, i % 6 == 0); }
    if (k == 13) for (int i = -5; i <= 5; ++i) { const d th = i * .185 * open, hw = .055 * (1 + .5 * hs (i + hit)); juce::Path q; q.startNewSubPath (at (th, 0, 0)); q.lineTo (at (th - hw, 330, 0)); q.lineTo (at (th + hw, 330, 0)); q.closeSubPath(); G->setColour (C (.95 * A * (.55 + .45 * hs (i * 3 + hit)), i % 2 == 0)); G->fillPath (q); }
    for (int i = -n; i <= n; ++i)
    {
        const d th = i * open / n, w = notch (th * (k == 3 || k == 8 ? 1.02 / open : 1)); d base = (.07 + .93 * w) * bri, len = 330; int white = i % 9 == 0;
        if (k == 6 && t0 < .34) { const int f = (int) (t0 / .055); if ((i + f + 200) % 3 != 0) base *= .06; else { base = 1; white = 1; } }
        if (k == 14) { d q = 0; for (d t : now.age) q += gau (th / open - 3.0 * t + 1.25, .20); base = base * .55 + 1.1 * q; if (q > .45) white = 1; } if (k == 18) len = 26 + (24 + 150 * hs (i * 3.3 + hit * 1.7)) * (.12 + 1.05 * L);
        if (k == 20) { base += .8 * A * w; if (A > .5) white = 1; } if (k == 16) base += .5 * A * exp (-abs (th) / .3); if (k == 2) base += .5 * A * w; if (k == 3) base += .7 * Dip (.19, .08);
        const bool bent = k == 1 || k == 4 || k == 9 || k == 10 || k == 12 || k == 15 || k == 17 || k == 18;
        if (! bent) { const P z0 = at (th, 0, i), z1 = at (th, len, i); if (k == 19 && z1.y > 40) { const d q = (40 - z0.y) / (z1.y - z0.y); const P f = z0 + (z1 - z0) * (float) q; ln (z0.x, z0.y, f.x, f.y, base, 2.1, white); ln (f.x, f.y, f.x + (z1.x - z0.x) * .55, 40 - 130 * .62, .95 * A * w, 1.5, 1); if (A > .1) dt (f.x, f.y, 2.2 * A, A, 1); } else ln (z0.x, z0.y, z1.x, z1.y, base, 2.1, white); continue; }
        const d R1 = k == 18 ? len : 190; P z0 = at (th, 0, i);
        for (int s = 1; s <= segs; ++s)
        {
            d r = R1 * s / segs, al = base; int wh = white; const d rm = (r - R1 / segs / 2) / 190; if (k == 1 || k == 10 || k == 15) { const d q = k == 15 ? Two (rm, 1.9, .10, .6) : k == 10 ? .8 * Ring (rm, 1.7, .10, .6) : Ring (rm, 1.9, .16, .5); al = base * (k == 1 ? .45 : .75) + (k == 1 ? 1.2 * q * (.3 + w) : 1.3 * q); if (q > .35) wh = 1; }
            P z1 = at (th, r, i); if (k == 12) { const d q = E (.008, .22), go = 60 * q * hs (i * 5.1 + s * 1.3 + hit); if (hs (i * 2.3 + s * 7.7 + hit) < .62 * mn (1, q)) { z0 = z1; continue; } const P dir = pt (sin (th), cos (th)); ln (z0.x + dir.x * go, z0.y + dir.y * go, z1.x + dir.x * go, z1.y + dir.y * go, al + .5 * q, 2.1, q > .3 && hs (i + s * 3) > .6 ? 1 : wh); z0 = z1; continue; }
            ln (z0.x, z0.y, z1.x, z1.y, al, 2.1, wh); z0 = z1;
        }
        if (k == 18) dt (z0.x, z0.y, 1.9, .4 + .6 * L, 1);
    }
    if (k == 19) ln (-124, 40, 124, 40, .15 + .85 * A, 1.4, 1);
    if (lamp > .03) { hal (ox, oy, 15 + 22 * A, (.9 + .3 * A) * lamp, 1); dt (ox, oy, 4.6 + 2.5 * A, lamp, 1); }
}
void chorus (int k, d T)
{
    const d A = A1(), L = now.level, hit = now.count; if (k == 11) T += now.rush * .40; const int N0 = 13; const d sp = 112.0 / (N0 - 1); d dep = .45; if (k == 2) dep += 1.0 * A1 (.02, .24); if (k == 10) dep = .08 + 1.25 * L;
    for (int j = 0; j < N0; ++j)
    {
        const d idx = j - (N0 - 1) / 2, v = j / (N0 - 1.0), base = .55 + .38 * abs (sin (j * .6 + 1)); d al = base, wd = 1.9; int wh = k == 10 ? 0 : 0;
        auto wave = [=] (d u) { return (.8 + 11 * dep) * sin (TAU * (1.7 * u + T) + j * .6) * sin (TAU * (.8 * u - T * .5) + j * .3); };
        auto f = [=] (d u) -> d
        {
            const d x = (u - .5) * 2, y0 = idx * sp; d y = y0 + wave (u);
            switch (k)
            {
                case 1: { const d r = hypot (x, y0 / 62); y -= 24 * Ring (r, 2.0, .22) * (y0 < 0 ? 1 : -1) * cl (abs (y0) / 10 + .4); break; }
                case 3: y += 17 * Spr (3.1, .30) * sin (PI * u * (1 + j % 4)) * (j & 1 ? 1 : -1); break;
                case 4: for (d t : now.age) y -= 26 * gau (u - 1.8 * t + .12, .11) * sin ((u - 1.8 * t) * 34); break;
                case 5: y = y0 + sg (idx + .01) * 34 * A1 (.02, .20) * exp (-abs (idx) / 3.2) * (.55 + .45 * cos (PI * x)) - y0 * .45 * Dip (.30, .10) + wave (u); break;
                case 6: { const d q = mn (1, Dip (.05, .05)), z = Dip (.20, .08); y = y * (1 - .975 * q + .45 * z); break; }
                case 7: y += 15 * A * tw (u * 9 + j * .5); break;
                case 8: { const d st = mix (.2, 15, A1 (.01, .24)); const d q = (idx * sp * .0 + wave (u) + 9 * A * sin (TAU * (u * 2 + j * .13))) / st; y = y0 + st * (floor (q) + sm ((fr (q) - .5) / .08 + .5)); break; }
                case 12: { const d th = TAU * (.42 * Spr (.9, .40)) * (.35 + u); y = y0 * cos (th) + wave (u) * .8; break; }
                case 13: { const d c = floor (u * 26 + j * .37), p1 = fr (u * 26 + j * .37), h1 = hs (c * 3.3 + j * 7.1 + hit * 2.3); y -= (h1 > .78 ? 1 : 0) * 62 * (h1 - .3) * pow (1 - abs (2 * p1 - 1), 1.8) * A1 (.012, .20); break; }
                case 15: { const d r = hypot (x * 1.1, (v - .5) * 1.7); const d z = .30 + .70 * v; y = -40 + 98 * pow (v, 1.25) + wave (u) * .35 * z - 30 * z * (Ring (r, 1.7, .20) - .35 * Ring (r, 1.7, .20, 1, .09)); break; }
                case 16: { d q = 0; for (d t : now.age) { const d s = t - .035 * (N0 - 1 - j); if (s > 0) q += exp (-s / .26) * abs (sin (PI * 2.2 * s)); } y -= 26 * q; break; }
                case 17: y *= 1 - .96 * A1 (.02, .20) * gau (x, .42); break;
                case 19: { const d r = hypot (x, y0 / 62); y -= 20 * Two (r, 2.0, .16) * (y0 < 0 ? 1 : -1) * cl (abs (y0) / 10 + .4); break; }
                default: break;
            }
            return y;
        };
        if (k == 10) { al = base * (.25 + .9 * L); wd = 1.2 + 2.2 * L; } if (k == 2 || k == 3 || k == 7 || k == 11 || k == 13) al = mn (1, base + .35 * A); if (k == 6) { al = mn (1, base + .6 * Dip (.05, .05)); wd = 1.9 - .5 * Dip (.05, .05); if (Dip (.05, .05) > .5) wh = 1; } if (k == 16) al = base;
        if (k == 15) al = .30 + .70 * v; if (k == 15) wd = 1 + 1.4 * v;
        if (k == 9) { const d q = A1 (.02, .26); for (int e = -1; e <= 1; ++e) plt (-124, 124, [=] (d u) { return f (u) + e * 7.5 * q * (.6 + .4 * sin (TAU * (u * 1.3 + j * .2))); }, base * (e ? .75 * q : 1), 1.7, e != 0 && j % 3 == 0, 130, false); continue; }
        if (k == 14) { const d q = A1 (.012, .24); juce::Path a1; for (int s = -1; s <= 1; s += 2) { const d in = 58 * q * (.75 + .5 * hs (j * 3 + hit)); juce::Path z; bool on = false; for (int i = 0; i <= 90; ++i) { const d x = s * (in + (124 - in) * i / 90.0), u = x / 248 + .5; const P e = pt (x, f (u) + 16 * q * exp (-(abs (x) - in) / 12) * sg (idx + .01)); on ? z.lineTo (e) : z.startNewSubPath (e); on = true; } stk (z, base, 1.9, 0, false); dt (s * in, f (s * in / 248 + .5) + 16 * q * sg (idx + .01), 2.4 * q, q, 1); } continue; }
        if (k == 18) { plt (-124, 124, f, base * .38, 1.7, 0, 130, false); for (d t : now.age) for (int s = -1; s <= 1; s += 2) { const d c = 1.9 * t - .06 - .02 * abs (idx); if (c < 0 || c > 1.25) continue; juce::Path z; bool on = false; for (int i = 0; i <= 26; ++i) { const d x = s * (c - .24 * (1 - i / 26.0)) * 124; if (x * s < 0) continue; const P e = pt (x, f (x / 248 + .5)); on ? z.lineTo (e) : z.startNewSubPath (e); on = true; } stk (z, exp (-t * 1.4), 2.6, j % 2, true); } continue; }
        if (k == 20) { const d q = A1 (.01, .26); if (q < .03) { plt (-124, 124, f, al, wd, 0, 130, false); continue; } for (int i = 0; i < 74; ++i) { const d u = (i + .5) / 74, h1 = hs (i * 3.1 + j * 9.7 + hit), h2 = hs (i * 7.3 + j * 2.9 + hit); const d x = -124 + 248 * u + 26 * (h1 - .5) * q, y = f (u) + 30 * (h2 - .5) * q; rc (x, y, 3.4 * (1 - .45 * q), 1.9 + .5 * q, base + .4 * q, h1 > .8, true, .9); } continue; }
        if (k == 1 || k == 4 || k == 19) { plt (-124, 124, f, base * .85, wd, 0, 150, false); for (int i = 0; i < 60; ++i) { const d u0 = i / 60.0, u1 = (i + 1.1) / 60, um = u0 + .008, r = hypot ((um - .5) * 2, idx * sp / 62); d q = k == 1 ? Ring (r, 2.0, .18) : k == 19 ? Two (r, 2.0, .13) : 0; if (k == 4) for (d t : now.age) q += gau (u0 - 1.8 * t + .12, .10); if (q > .08) ln (-124 + 248 * u0, f (u0), -124 + 248 * u1, f (u1), q, 2.4, 1); } continue; }
        plt (-124, 124, f, al, wd, wh, k == 7 || k == 8 || k == 13 ? 420 : 150, false);
    }
    if (k == 17) hal (0, 0, 26, .9 * A1 (.02, .20), 1);
}
}
Look flangerLook() { return { "Flanger", 421, { "Ring from the middle", "Pulled together, lets go", "Opens like a curtain", "Bends and springs back", "A whip from top to bottom", "Blinds turn over", "Torn into strips", "Folds get sharp", "Rushes on", "Follows the loudness", "Teeth bite into each other", "A lens bulges out", "Two rings", "Light from behind", "Waves get tight", "Hourglass", "Grows spikes", "Fans out at the bottom", "Breaks into tiles", "Swings round" }, flanger, .42, 246.0 / 138 }; }
Look phaserLook() { return { "Phaser", 441, { "Light shoots down the beams", "The dark gaps tear open", "Fan claps shut, springs open", "Beams crack like whips", "The lamp swings", "Flickers", "Rushes on", "Follows the loudness", "Lightning", "A shock bends the beams", "Answered from below", "Cut to pieces", "Solid rays burst out", "Searchlight, left to right", "Two rings", "Parts in the middle", "Wound up", "Every beam its own length", "Bounces off the floor", "Dark, then white" }, phaser, .50, 246.0 / 138 }; }
Look chorusLook() { return { "Chorus", 461, { "Ring from the middle", "Waves swell", "Plucked like strings", "A burst from left to right", "Pushed apart in the middle", "Pressed into one, bursts open", "Waves get pointed", "Turns into steps", "Every line splits into three", "Follows the loudness", "Rushes on", "Twists round itself", "Spikes shoot up", "Torn open in the middle", "A sheet with a ring in it", "One after the other jumps", "Tied together in the middle", "Only light runs through", "Two rings", "Falls apart and comes back" }, chorus, .45, 246.0 / 138 }; }
}
