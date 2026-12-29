// A real Escape on macOS (Tests/New29Tests.h): posted as the keyboard posts it, to the window that `view` is in.
#import <Cocoa/Cocoa.h>
bool triadTestsPressEscape (void* view)
{
    NSWindow* window = [(NSView*) view window]; if (window == nil) return false;
    const NSEventType both[] { NSEventTypeKeyDown, NSEventTypeKeyUp };
    for (const NSEventType type : both)
    {
        NSEvent* event = [NSEvent keyEventWithType: type location: NSZeroPoint modifierFlags: 0 timestamp: [[NSProcessInfo processInfo] systemUptime] windowNumber: [window windowNumber] context: nil
                                        characters: @"\033" charactersIgnoringModifiers: @"\033" isARepeat: NO keyCode: 53];
        if (event == nil) return false; [NSApp postEvent: event atStart: NO];
    }
    return true;
}
// What else is in front of the keyboard: a view that is not JUCE's gets it, as a third-party plug-in's.
@interface TriadTestsForeignView : NSView
@end
@implementation TriadTestsForeignView
- (BOOL) acceptsFirstResponder { return YES; }
- (void) keyDown: (NSEvent*) event { (void) event; }   // (swallows every key)
@end
bool triadTestsForeignFocus (void* view)
{
    NSView* in = (NSView*) view; if ([in window] == nil) return false; TriadTestsForeignView* v = [[[TriadTestsForeignView alloc] initWithFrame: NSMakeRect (0, 0, 40, 40)] autorelease]; [in addSubview: v]; return [[in window] makeFirstResponder: v];
}
