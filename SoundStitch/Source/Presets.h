#pragma once
#include "Engine.h"
// V13: the presets that come with the plugin. Only effects: loading one changes the three lists of effects and nothing else (no sound, no key, no volume)
namespace ss::presets
{
struct Preset { juce::String folder, name; };
const std::vector<Preset>& all();                        // folder after folder
const juce::StringArray& folders();
int find (const juce::String& name);                     // -1: none of these
void load (int index, Settings&);                        // its effects in place of the ones that are there
std::vector<juce::String> effectsOf (int index);         // their names, in order (the menu shows their icons)
}
