#pragma once
#include <vector>
// V18 (his 29 Dec, 18:31): the Waveshaper's shapes, sixteen of a kind. All of them written for Sound Stitch. The first sixteen (Basic) are the Waveshaper's own (Effects.h): the eight curves people know by name, the seven to draw on from, Lift.
// The number of a shape is saved in songs: new ones only at the end, sixteen at a time
namespace ss::shapes
{
constexpr int perGroup = 16;
enum Group { basic, soft, hard, fold, steps, uneven, numGroups };
constexpr int count = numGroups * perGroup;
const char* groupName (int group);
const char* name (int shape);                 // from 16 on
float at (int shape, float x);                // what comes out for x, any x; never over 1; 0 at 0
float wide (int shape);                       // how far a small picture shows it (1: from -1 to 1)
inline bool isUneven (int shape) { return shape / perGroup == uneven; }   // not the same on both sides: even harmonics too
}
