#pragma once
#include <juce_core/juce_core.h>
#include <vector>

// The presets Triad comes with (0.27.0, Thomas: "Add these presets into the new build"; what they are: docs/V27-PRESETS.md, the files: Presets/). They are inside the plug-in, so nothing is
// copied into anybody's folder; one's own stay in Music/Triad/Presets.
namespace triad::factoryPresets
{
struct Entry { juce::String section, category, name; std::vector<juce::String> effects; };
const std::vector<Entry>& list();                            // in the menu's order: Mix, Motion, Time, each with its categories
std::unique_ptr<juce::XmlElement> load (int index);          // the preset (its name is set), nullptr when there is none
// Presets that came later, without a new Triad (Updater): zips made like the one inside, in addedFolder(); they follow Triad's own in the list. reload() after one was added.
juce::File addedFolder();
juce::StringArray addedPacks();                              // their names, without .zip
void reload();
int find (const juce::String& name);                         // -1: none of that name
}
