// macOS window helpers (kept free of JUCE headers).
#import <Cocoa/Cocoa.h>

// Makes the effect window a child of the DAW window that shows Triad: it stays in front of it,
// moves with it and is not left floating over other apps.
void triadMacKeepAbove (void* childView, void* parentView)
{
    NSWindow* child = [(NSView*) childView window];
    NSWindow* parent = [(NSView*) parentView window];
    if (child == nil || parent == nil || child == parent) return;
    if ([child parentWindow] == parent) { [child orderFront: nil]; return; }
    if ([child parentWindow] != nil) [[child parentWindow] removeChildWindow: child];
    [parent addChildWindow: child ordered: NSWindowAbove];
}

// Detaches the window from the DAW window again (before it is hidden).
void triadMacRelease (void* childView)
{
    NSWindow* child = [(NSView*) childView window];
    if (child != nil && [child parentWindow] != nil) [[child parentWindow] removeChildWindow: child];
}

// Re-sends the key press being handled to the DAW window, and gives that window the keyboard.
bool triadMacSendCurrentKey (void* targetView)
{
    NSEvent* event = [NSApp currentEvent];
    if (event == nil || [event type] != NSEventTypeKeyDown) return false;
    NSWindow* window = [(NSView*) targetView window];
    if (window == nil || [event window] == window) return false;
    [window makeKeyWindow];
    [window sendEvent: event];
    return true;
}

// Escape, before anything else in the DAW hears it (0.29.0): FL Studio closes Triad's whole window on it. `pressed` is asked with the window it went to and the view that has the keyboard there;
// true: it was for Triad, and nobody else gets it. Held down, it counts once.
void* triadMacWatchEscape (bool (*pressed) (void* context, void* window, void* view), void* context)
{
    __block bool taken = false;
    id monitor = [NSEvent addLocalMonitorForEventsMatchingMask: NSEventMaskKeyDown handler: ^NSEvent* (NSEvent* event)
    {
        const NSEventModifierFlags others = NSEventModifierFlagCommand | NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagShift;
        if ([event keyCode] != 53 || ([event modifierFlags] & others) != 0) return event;
        if ([event isARepeat]) return taken ? nil : event;
        NSWindow* window = [event window]; taken = false; if (window == nil) return event;
        NSResponder* first = [window firstResponder]; if ([first isKindOfClass: [NSText class]]) return event;   // something is being typed there
        taken = pressed (context, (void*) window, (void*) first); return taken ? nil : event;
    }];
    return (void*) [monitor retain];
}
void triadMacStopWatching (void* monitor) { [NSEvent removeMonitor: (id) monitor]; [(id) monitor release]; }
void* triadMacWindowOf (void* view) { return (void*) [(NSView*) view window]; }
