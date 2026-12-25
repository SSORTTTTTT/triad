#include "MacKeys.h"
#if ! JUCE_MAC
namespace ss
{
void* installCommandKeyMonitor (juce::Component&, std::function<bool (const juce::KeyPress&)>) { return nullptr; }
void removeCommandKeyMonitor (void*) {}
}
#endif
