#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace ss
{
// macOS: hosts like FL Studio turn Cmd+C / Cmd+V / Cmd+Z into their own menu commands before a plugin sees them.
// This catches Cmd keys pressed in the editor's own window first and gives them to `handler`; when it returns true
// the key is used up, otherwise it goes on to the host as usual. Typing in a text box is left alone.
// Elsewhere it does nothing (returns nullptr).
void* installCommandKeyMonitor (juce::Component& editor, std::function<bool (const juce::KeyPress&)> handler);
void removeCommandKeyMonitor (void* monitor);
}
