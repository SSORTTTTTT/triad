#pragma once
#include "Ui.h"
// V13: what the Convolve shows for every kind of space but the Room (FxLive.cpp). The stage and its colour are set up by drawLive
namespace ss::ui::live::spaces
{
struct Values { float size = .5f, tone = .5f, mix = .3f, attack = 0, decay = .5f, pre = 0, damp = 0, gain = .5f; };   // 0..1
enum class Look { spring, plate, metal, cabs, weird };
void draw (Look, const Values&, double time, const double* ages, int hits, int nx, float wide);   // ages: seconds since the last four notes; hits: how many there have been
}
