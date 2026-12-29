#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace triad::platform
{
// Keeps `window` in front of the window that contains `owner` (Triad's window in the DAW).
// macOS: it becomes a child window that stays above Triad and moves with it; elsewhere it is
// kept on top.
void keepAbove (juce::Component& window, juce::Component* owner);
// Passes the key press being handled right now to the DAW window that contains `owner`, so the
// DAW's own shortcuts (spacebar play/stop) work while an effect window is focused. macOS only.
bool sendKeyToHost (juce::Component& owner);
// Undoes keepAbove before the window is hidden, so the DAW window does not bring it back.
void release (juce::Component& window);
// Hears Escape before the DAW does (0.29.0, macOS; elsewhere it never calls back). pressed: the native window it went to and the view with the keyboard in it; true: nobody else gets it.
class EscapeWatch
{
public:
    explicit EscapeWatch (std::function<bool (void* window, void* view)>);
    ~EscapeWatch();
private:
    std::function<bool (void*, void*)> pressed; void* monitor = nullptr;
    JUCE_DECLARE_NON_COPYABLE (EscapeWatch)
};
void* nativeWindowOf (juce::Component&);   // nullptr where there is none (or not on macOS)
}
