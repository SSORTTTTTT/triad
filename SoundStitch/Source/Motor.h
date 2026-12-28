#pragma once
#include <functional>
#include <juce_gui_extra/juce_gui_extra.h>

// A fader's motor. Copied, line by line, from Triad v26 (branch v26-settings, e852bc5: Source/Stitch/StitchWidgets.h and .cpp),
// so both plug-ins move exactly the same. Change it there first, then here; `SoundStitchTests --v15ui` compares its numbers.
namespace ss::ui
{
// A fader's motor (27 December, Thomas: "slide into place not like teleport into place like a motorized or flying fader"): sent somewhere it is off at once, drives as fast
// as its motor goes however far it is, brakes, runs over by a hair and settles; at an end it just stands. Places are 0..1 along the fader.
class Motor
{
public:
    void send (double from, double to) { a = from; b = juce::jlimit (0.0, 1.0, to); begun = clock(); }
    void stop() { begun = -1.0; }
    bool isDriving() const { return begun >= 0.0 && clock() - begun < seconds (std::abs (b - a)) + settle; }
    bool wasSent() const { return begun >= 0.0; }
    double at() const;
    static double seconds (double way);                          // until it is there: a sixth of a second for a short way, just under half a second for all of it
    static constexpr double settle = 0.10;
    static inline std::function<double()> clockForFilms;
    static double clock() { return clockForFilms ? clockForFilms() : juce::Time::getMillisecondCounterHiRes() * 0.001; }
private:
    static constexpr double fastest = 2.6, start = 0.07, brake = 0.10;   // lengths a second; seconds
    double a = 0.0, b = 0.0, begun = -1.0;
};
inline double Motor::seconds (double way) { const double least = fastest * (start + brake) * 0.5; return start + brake + juce::jmax (0.0, way - least) / fastest; }
inline double Motor::at() const
{
    if (begun < 0.0) return b;
    const double t = clock() - begun, way = std::abs (b - a), whole = seconds (way), over = juce::jmin (0.012, way * 0.05); if (way <= 0.0 || t >= whole + settle) return b;
    const double sign = b > a ? 1.0 : -1.0; const auto ease = [] (double x) { x = juce::jlimit (0.0, 1.0, x); return x * x * (3.0 - 2.0 * x); };
    if (t >= whole) return juce::jlimit (0.0, 1.0, b + sign * over * (1.0 - ease ((t - whole) / settle)));
    // Faster and faster, at full speed, slower and slower: the area under its speed is the way.
    const double far_ = way + over, cruise = whole - start - brake, speed = far_ / (0.5 * start + cruise + 0.5 * brake), left = whole - t;
    const double gone = t < start ? speed * t * t / (2.0 * start) : left > brake ? speed * (0.5 * start + t - start) : far_ - speed * left * left / (2.0 * brake);
    return juce::jlimit (0.0, 1.0, a + sign * gone);
}
}
