#pragma once
#include "Engine.h"
// V19 (30 Dec, 07:28, "Yes"): the sounds that come with Sound Stitch: made from scratch, here, by a few formulas, so nothing has to be loaded and nobody else's sound is in them. Never change one that is there: mutations keep only its name. New ones go to the end
// V20 (30 Dec, 14:00, "everything new in C"): the 808s start from C1 now. One that a mutation of V19 keeps by its name is still the one on G1: only the new ones say in="C" where they are kept
namespace ss::soundset
{
enum Kind { kick, low, oneShot, numKinds };                 // low: an 808
struct Info { juce::String name; Kind kind; };
const std::vector<Info>& all();
int find (const juce::String& name);                        // -1: none of these
Sound make (int index, bool inC = true);                    // with its analysis; its `set` is its name. inC: an 808 on C1 (false: on G1, as V19 made it); the kicks are the same either way
Kind kindOf (const Sound&);                                 // what a sound is: by its name where that says it, by its sound where it does not
Kind kindOfName (const juce::String&, bool& says);
bool untouched (const Sound&);                              // it is one of these, just as it came (not cut or changed in the window)
}
