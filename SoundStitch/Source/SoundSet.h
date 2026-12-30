#pragma once
#include "Engine.h"
// V19 (30 Dec, 07:28, "Yes"): the sounds that come with Sound Stitch: made from scratch, here, by a few formulas, so nothing has to be loaded and nobody else's sound is in them. Never change one that is there: mutations keep only its name. New ones go to the end
namespace ss::soundset
{
enum Kind { kick, low, oneShot, numKinds };                 // low: an 808
struct Info { juce::String name; Kind kind; };
const std::vector<Info>& all();
int find (const juce::String& name);                        // -1: none of these
Sound make (int index);                                     // with its analysis; its `set` is its name
Kind kindOf (const Sound&);                                 // what a sound is: by its name where that says it, by its sound where it does not
Kind kindOfName (const juce::String&, bool& says);
bool untouched (const Sound&);                              // it is one of these, just as it came (not cut or changed in the window)
}
