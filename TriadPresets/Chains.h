#pragma once
#include <juce_data_structures/juce_data_structures.h>
struct Step { juce::String type; juce::ValueTree tree; int mode = 0; std::vector<std::pair<int, int>> notes; };   // notes: knob, note value
struct Recipe { juce::String folder, name; std::vector<Step> all, low, high, after; float split = 0.0f; };          // split > 0: two bands, then "after"
std::vector<Recipe> recipes();
