#include "PlatformWindows.h"

#if JUCE_MAC
// PlatformWindowsMac.mm
void triadMacKeepAbove (void* childView, void* parentView);
bool triadMacSendCurrentKey (void* targetView);
void triadMacRelease (void* childView);
void* triadMacWatchEscape (bool (*pressed) (void* context, void* window, void* view), void* context);
void triadMacStopWatching (void* monitor);
void* triadMacWindowOf (void* view);
#endif

namespace triad::platform
{
void keepAbove (juce::Component& window, juce::Component* owner)
{
   #if JUCE_MAC
    if (owner != nullptr)
        if (auto* child = window.getPeer())
            if (auto* parent = owner->getPeer())
            {
                triadMacKeepAbove (child->getNativeHandle(), parent->getNativeHandle());
                return;
            }
   #else
    juce::ignoreUnused (owner);
   #endif
    window.setAlwaysOnTop (true);
}
void release (juce::Component& window)
{
   #if JUCE_MAC
    if (auto* peer = window.getPeer()) triadMacRelease (peer->getNativeHandle());
   #else
    juce::ignoreUnused (window);
   #endif
}
bool sendKeyToHost (juce::Component& owner)
{
   #if JUCE_MAC
    if (auto* peer = owner.getPeer()) return triadMacSendCurrentKey (peer->getNativeHandle());
   #else
    juce::ignoreUnused (owner);
   #endif
    return false;
}
EscapeWatch::EscapeWatch (std::function<bool (void*, void*)> f) : pressed (std::move (f))
{
   #if JUCE_MAC
    monitor = triadMacWatchEscape ([] (void* me, void* window, void* view) { auto& self = *static_cast<EscapeWatch*> (me); return self.pressed != nullptr && self.pressed (window, view); }, this);
   #endif
}
EscapeWatch::~EscapeWatch()
{
   #if JUCE_MAC
    if (monitor != nullptr) triadMacStopWatching (monitor);
   #endif
}
void* nativeWindowOf (juce::Component& c)
{
   #if JUCE_MAC
    if (auto* peer = c.getPeer()) return triadMacWindowOf (peer->getNativeHandle());
   #else
    juce::ignoreUnused (c);
   #endif
    return nullptr;
}
}
