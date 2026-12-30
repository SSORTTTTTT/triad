#pragma once
// Sound Stitch's pictures of the effects (SoundStitch/Source/FxLive.h), for tests that have not its folder on their path.
namespace ss::ui::fxart
{
struct Live { std::vector<double> v; int mode = 0; double T = 0.0; double age[4] { 9, 9, 9, 9 }; int hits = 0; double alpha = 1.0; int way = 0; double level = 0.0, rush = 0.0; double light = 1.0; double loud = 0.0; double play = -1.0; std::vector<float> past; double pastAt = 0; std::vector<double> tones; std::vector<float> resp; };
void drawLive (juce::Graphics&, juce::Rectangle<float> box, const juce::String& type, juce::Colour, const Live&);
void drawIcon (juce::Graphics&, juce::Rectangle<float>, const juce::String& type, juce::Colour);
}
