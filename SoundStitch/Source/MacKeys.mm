#import <Cocoa/Cocoa.h>
#include "MacKeys.h"

namespace ss
{
void* installCommandKeyMonitor (juce::Component& editor, std::function<bool (const juce::KeyPress&)> handler)
{
    juce::Component::SafePointer<juce::Component> safe (&editor);
    id monitor = [NSEvent addLocalMonitorForEventsMatchingMask: NSEventMaskKeyDown
                                                      handler: ^NSEvent* (NSEvent* ev)
    {
        auto* ed = safe.getComponent();
        if (ed == nullptr || ! ed->isShowing() || handler == nullptr) return ev;
        const NSEventModifierFlags f = [ev modifierFlags];
        if ((f & NSEventModifierFlagCommand) == 0) return ev;
        auto* view = (NSView*) ed->getWindowHandle();
        if (view == nil || [ev window] == nil || [ev window] != [view window]) return ev;
        if (dynamic_cast<juce::TextEditor*> (juce::Component::getCurrentlyFocusedComponent()) != nullptr) return ev;
        NSString* chars = [ev charactersIgnoringModifiers];
        if (chars == nil || [chars length] == 0) return ev;
        const juce::juce_wchar ch = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) [chars characterAtIndex: 0]);
        int mods = juce::ModifierKeys::commandModifier;
        if ((f & NSEventModifierFlagShift) != 0) mods |= juce::ModifierKeys::shiftModifier;
        if ((f & NSEventModifierFlagOption) != 0) mods |= juce::ModifierKeys::altModifier;
        const juce::KeyPress k ((int) ch, juce::ModifierKeys (mods), ch);
        return handler (k) ? nil : ev;
    }];
    return monitor != nil ? (void*) CFBridgingRetain (monitor) : nullptr;
}
void removeCommandKeyMonitor (void* monitor)
{
    if (monitor != nullptr) [NSEvent removeMonitor: (id) CFBridgingRelease (monitor)];
}
}
