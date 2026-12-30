#include "Shapes.h"
#include <algorithm>
#include <cmath>
namespace ss::shapes
{
namespace
{
constexpr float pi = 3.14159265358979f;
float lim (float v) { return std::min (1.0f, std::max (-1.0f, v)); }
float mix (float a, float b, float t) { return a + (b - a) * t; }
float ramp (float x, float a, float b) { return std::min (1.0f, std::max (0.0f, (x - a) / (b - a))); }
float ease (float x, float a, float b) { const float t = ramp (x, a, b); return t * t * (3 - 2 * t); }
float zig (float u) { return 2.0f / pi * std::asin (std::sin (0.5f * pi * u)); }                      // up to 1 at u = 1, back down, again and again
struct Line { float x, y; }; template <size_t n> float along (const Line (&p)[n], float a) { if (a >= p[n - 1].x) return p[n - 1].y; for (size_t i = 1; i < n; ++i) if (a <= p[i].x) return mix (p[i - 1].y, p[i].y, (a - p[i - 1].x) / std::max (1.0e-6f, p[i].x - p[i - 1].x)); return p[n - 1].y; }   // straight from point to point

// ---- the ones that are the same on both sides: written for a >= 0, turned round for the other side ----
float softOne (int i, float a)
{
    switch (i)
    {
        case 0:  return std::tanh (2 * a);                                                              // Warm
        case 1:  return 2 / pi * std::atan (2.6f * a);                                                  // Silk: never quite there
        case 2:  return 1.8f * a / std::sqrt (1 + 3.24f * a * a);                                       // Butter
        case 3:  return 3 * a / (1 + 3 * a);                                                            // Velvet: gives way from the first moment
        case 4:  return a >= 1 ? 1 : 1.5f * a - 0.5f * a * a * a;                                       // Pillow
        case 5:  { const float q = a * a; return a >= 1 ? 1 : a * (15 - 10 * q + 3 * q * q) / 8; }      // Cushion
        case 6:  return std::min (1.0f, std::log1p (4 * a) / std::log (5.0f));                          // Glow
        case 7:  return std::min (1.0f, std::log1p (30 * a) / std::log (31.0f));                        // Loud: what is quiet comes up a lot
        case 8:  return a >= 1 ? 1 : std::sqrt (a + 0.0016f) - 0.04f * (1 - a);                         // Bloom
        case 9:  return a < 0.7f ? a : 0.7f + 0.3f * std::tanh ((a - 0.7f) / 0.3f);                     // Late: only the peaks
        case 10: return a < 0.2f ? 1.35f * a : 0.27f + 0.55f * std::tanh ((a - 0.2f) * 1.35f / 0.55f);  // Early: low ceiling, long bend
        case 11: return a >= 1 ? 1 : a * a * (3 - 2 * a);                                               // Breath: the quiet gets quieter
        case 12: return 0.5f * std::tanh (7 * a) + 0.5f * (0.5f + 0.5f * std::tanh (10 * (a - 0.6f)));  // Terrace: two soft levels
        case 13: return std::tanh (3.6f * a) * (1 - 0.42f * ease (a, 0.35f, 1.0f));                     // Sag: sinks when it gets loud
        case 14: return std::min (1.0f, 0.45f * a + 0.55f * std::tanh (6 * a));                         // Half: half straight, half full
        default: return a >= 1 ? 1 : std::sqrt (std::max (0.0f, 1 - (1 - a) * (1 - a)) + 0.0009f) - 0.03f * (1 - a);   // Circle
    }
}
float hardOne (int i, float a)
{
    switch (i)
    {
        case 0:  return std::min (1.0f, 3 * a);                                                                                            // Brick
        case 1:  return std::min (1.0f, 14 * a);                                                                                           // Square
        case 2:  { static const Line p[] { { 0, 0 }, { 0.3f, 0.7f }, { 1, 1 } }; return along (p, a); }                                    // Knee
        case 3:  { static const Line p[] { { 0, 0 }, { 0.65f, 0.25f }, { 1, 1 } }; return along (p, a); }                                  // Lever
        case 4:  { static const Line p[] { { 0, 0 }, { 0.16f, 1 }, { 1, 0.5f } }; return along (p, a); }                                   // Hammer
        case 5:  { static const Line p[] { { 0, 0 }, { 0.16f, 0.5f }, { 0.6f, 0.5f }, { 0.78f, 1 }, { 1, 1 } }; return along (p, a); }     // Shelf
        case 6:  { static const Line p[] { { 0, 0 }, { 0.44f, 0.12f }, { 0.54f, 1 }, { 1, 1 } }; return along (p, a); }                    // Zap
        case 7:  return std::min (1.0f, std::max (0.0f, a - 0.18f) / 0.82f);                                                               // Gate: silence in the middle
        case 8:  { static const Line p[] { { 0, 0 }, { 0.28f, 0 }, { 0.36f, 0.85f }, { 1, 1 } }; return along (p, a); }                    // Gap
        case 9:  { static const Line p[] { { 0, 0 }, { 0.02f, 0.34f }, { 1, 1 } }; return along (p, a); }                                  // Spark: a jump in the middle
        case 10: { static const Line p[] { { 0, 0 }, { 0.5f, 0.38f }, { 0.505f, 1 }, { 1, 1 } }; return along (p, a); }                    // Razor
        case 11: { static const Line p[] { { 0, 0 }, { 0.58f, 1 }, { 0.585f, 0.3f }, { 1, 0.3f } }; return along (p, a); }                 // Cliff
        case 12: { static const Line p[] { { 0, 0 }, { 0.42f, 1 }, { 0.425f, 0.25f }, { 1, 1 } }; return along (p, a); }                   // Drop
        case 13: { const float u = 3 * a; return u >= 2.999f ? 1 : u - std::floor (u); }                                                   // Teeth
        case 14: { const float u = 1.9f * a + 1; return u - 2 * std::floor (u / 2) - 1; }                                                  // Wrap: over the ceiling it comes in again from below
        default: return std::min (1.0f, 1.12f * (std::pow (a + 0.0004f, 0.28f) - 0.1118f * std::max (0.0f, 1 - 4 * a)));                  // Fuzz
    }
}
float foldOne (int i, float a)
{
    switch (i)
    {
        case 0:  return zig (2 * a);                                                                    // Tent
        case 1:  return zig (3 * a);                                                                    // Zigzag
        case 2:  return zig (7 * a);                                                                    // Many zigzags
        case 3:  return std::sin (2.5f * pi * a);                                                       // Waves
        case 4:  return std::sin (5.5f * pi * a);                                                       // Many waves
        case 5:  return std::sin (4.5f * pi * a) * (1 - 0.75f * ramp (a, 0, 1));                        // Fading
        case 6:  return std::sin (4.5f * pi * a) * (0.2f + 0.8f * ramp (a, 0, 1));                      // Growing
        case 7:  return std::sin (4.5f * pi * a * a);                                                   // Rushing: the waves get closer
        case 8:  return std::sin (4.5f * pi * (std::sqrt (a + 0.01f) - 0.1f) / 0.905f);                 // Slowing
        case 9:  return std::tanh (3.2f * std::sin (2.5f * pi * a)) / 0.9967f;                          // Blocks
        case 10: { const float z = zig (3 * a); return z * z * z; }                                     // Needles
        case 11: { const float u = 1.9f * a; return u < 1 ? u : 1 - 0.3f * (1 - zig (2 * (u - 1) + 1)); }   // Bounce: between the ceiling and a little under it
        case 12: return lim (0.72f * a + 0.28f * zig (8 * a));                                          // Climb
        case 13: return 0.62f * std::sin (2.5f * pi * a) + 0.38f * std::sin (7.5f * pi * a + 0.0f);     // Twin
        case 14: return std::sin (2.2f * pi * a + 1.7f * std::sin (3.6f * pi * a));                     // Metal
        default: { const float u = std::min (1.0f, a); return u + 0.34f * std::sin (6 * pi * u) * (1 - u * 0.4f) * (u < 0.86f ? 1 : 1 - (u - 0.86f) / 0.14f); }   // Ripple
    }
}
float stair (float a, float n) { return std::round (a * n) / n; }
float stepOne (int i, float a)
{
    const float u = std::min (1.0f, a); switch (i)
    {
        case 0:  return u < 0.25f ? 0 : u < 0.75f ? 0.5f : 1;                                           // Two
        case 1:  return stair (u, 3);                                                                   // Three
        case 2:  return stair (u, 5);                                                                   // Five
        case 3:  return stair (u, 8);                                                                   // Eight
        case 4:  return stair (u, 16);                                                                  // Sixteen
        case 5:  return u - std::sin (2 * pi * 4 * u) / (2 * pi * 4);                                   // Round steps
        case 6:  return std::min (1.0f, u - 2.6f * std::sin (2 * pi * 4 * u) / (2 * pi * 4));           // Back and forth
        case 7:  { const float q = std::round (std::sqrt (u) * 5) / 5; return q * q; }                  // Growing steps
        case 8:  return std::sqrt (std::round (u * u * 5) / 5);                                         // Shrinking steps
        case 9:  return 0.5f * u + 0.5f * stair (u, 4);                                                 // Slanted
        case 10: { const float s = stair (u, 4); return std::max (0.0f, s - 0.75f * (u - s)); }         // Falling steps
        case 11: { const int k = (int) std::round (u * 7); return k % 2 ? (float) k / 7 : 0.0f; }       // Broken
        case 12: { const int k = (int) std::floor (u * 7.999f); return k % 2 ? 0.45f * u : u; }         // Fence
        case 13: { const float v = u * 4, k = std::floor (v); return std::min (1.0f, (k + ramp (v - k, 0.0f, 0.3f)) / 4); }   // Ledges
        case 14: { const float v = std::min (1.0f, std::log1p (30 * u) / std::log (31.0f)); return stair (v, 5); }            // Loud steps
        default: { const int k = (int) std::round (u * 6); static const float y[] { 0, 0.5f, 0.2f, 0.75f, 0.45f, 1, 0.7f }; return y[std::min (6, k)]; }      // Up and down
    }
}
// ---- the ones that are not: even harmonics ----
float unevenOne (int i, float x)
{
    const float a = std::abs (x), q = lim (x); const bool up = x >= 0; switch (i)
    {
        case 0:  return up ? std::min (1.0f, a) : 0.0f;                                                 // Top only
        case 1:  return std::min (1.0f, a);                                                             // Mirror: an octave up
        case 2:  return q * q;                                                                          // Round mirror
        case 3:  return 0.5f * (q + q * q);                                                             // Second: exactly one more tone, the octave
        case 4:  return up ? std::tanh (2.8f * a) : -0.55f * std::tanh (1.6f * a);                      // Tube
        case 5:  return up ? 1 - std::exp (-2.6f * a) : -std::min (1.0f, 0.8f * a);                     // Old tube
        case 6:  return (std::tanh (2.4f * x + 0.7f) - 0.6044f) / 1.6044f;                              // Leaning
        case 7:  return (std::tanh (4.2f * x + 1.6f) - 0.9217f) / 1.9217f;                              // Leaning far
        case 8:  return up ? std::min (0.3f, a) : -std::min (1.0f, a);                                  // Low ceiling
        case 9:  return up ? (a >= 1 ? 1 : 1 - (1 - a) * (1 - a)) : -std::min (1.0f, 2.6f * a);         // Round and hard
        case 10: return up ? std::sin (2.5f * pi * a) : -std::min (1.0f, a);                            // Fold on top
        case 11: return up ? stair (std::min (1.0f, a), 4) : -std::min (1.0f, a);                       // Steps on top
        case 12: return up ? std::max (0.0f, std::min (1.0f, a) - 0.3f) / 0.7f : -std::min (1.0f, a);   // Gate on top
        case 13: return up ? std::min (1.0f, a) : -std::min (0.35f, 0.35f * a);                         // Quiet below
        case 14: return up ? std::sqrt (std::min (1.0f, a) + 0.0025f) - 0.05f * (1 - std::min (1.0f, a)) : -std::min (1.0f, a) * std::min (1.0f, a);   // Tilt
        default: return lim (0.72f * q + 0.28f * (1 - std::cos (3 * pi * q)) * 0.5f);                   // Swing
    }
}
const char* const names[] {
    "Warm", "Silk", "Butter", "Velvet", "Pillow", "Cushion", "Glow", "Loud", "Bloom", "Late", "Early", "Breath", "Terrace", "Sag", "Half", "Circle",
    "Brick", "Square", "Knee", "Lever", "Hammer", "Shelf", "Zap", "Gate", "Gap", "Spark", "Razor", "Cliff", "Drop", "Teeth", "Wrap", "Fuzz",
    "Tent", "Zigzag", "Many zigzags", "Waves", "Many waves", "Fading", "Growing", "Rushing", "Slowing", "Blocks", "Needles", "Bounce", "Climb", "Twin", "Metal", "Ripple",
    "2 steps", "3 steps", "5 steps", "8 steps", "16 steps", "Round steps", "Back and forth", "Growing steps", "Shrinking steps", "Slanted", "Falling steps", "Broken", "Fence", "Ledges", "Loud steps", "Up and down",
    "Top only", "Mirror", "Round mirror", "Second", "Tube", "Old tube", "Leaning", "Leaning far", "Low ceiling", "Round and hard", "Fold on top", "Steps on top", "Gate on top", "Quiet below", "Tilt", "Swing" };
static_assert (sizeof (names) / sizeof (names[0]) == (size_t) (count - perGroup), "sixteen of each");
}
const char* groupName (int g) { static const char* const n[] { "Basic", "Soft", "Hard", "Fold", "Steps", "Uneven" }; return n[std::min ((int) numGroups - 1, std::max (0, g))]; }
const char* name (int s) { return s >= perGroup && s < count ? names[s - perGroup] : ""; }
float at (int s, float x)
{
    const int i = s % perGroup; const float a = std::abs (x), way = x < 0 ? -1.0f : 1.0f; switch (s / perGroup)
    {
        case soft: return way * lim (softOne (i, a));
        case hard: return way * lim (hardOne (i, a));
        case fold: return way * lim (foldOne (i, a));
        case steps: return way * lim (stepOne (i, a));
        case uneven: return lim (unevenOne (i, x));
        default: return x;
    }
}
float wide (int s)
{
    if (s == soft * perGroup + 9) return 1.6f; if (s == hard * perGroup + 14) return 1.5f; return 1.0f;
}
}
