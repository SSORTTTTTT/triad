#pragma once
#include <juce_events/juce_events.h>
#include <algorithm>

// How the tests wait for the windows: so many ms, and until a 60 Hz timer has ticked as often as it does in that time on a computer that has time
// (GitHub's Macs sometimes draw a few pictures a second: an animation needs its ticks, not only its time). At most 10 s more.
namespace waiting
{
inline void pump (int ms)
{
    struct Beat final : juce::Timer { int ticks = 0; void timerCallback() override { ++ticks; } } beat;
    beat.startTimer (17); auto* messages = juce::MessageManager::getInstance(); messages->runDispatchLoopUntil (ms);
    const auto last = juce::Time::getMillisecondCounterHiRes() + 10000.0;
    while (beat.ticks < ms / 25 && juce::Time::getMillisecondCounterHiRes() < last) messages->runDispatchLoopUntil (5);
}
}
