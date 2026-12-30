#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "SchemeChooser.h"
#include <array>
#include <functional>
#include <vector>

// 0.31.0: made for the bands as they look now. Every band whose plug-ins changed lights up its large number, the small faders run when the light reaches them; what used to stand behind a bar (rays, eclipse, backlight ...) stands behind and in
// the whole box of the band ("the whole squared area"). Five more: Sparkles, Dust from the numbers, Comets, Light trails, Through the names (989 to 993).
// The lights of a mutation (0.29.0; 0.30.0: thirty-six of them, the ones Thomas kept of 873 to 943, 30 December 2026); one is chosen under More settings, "Lights when mutating". Everything is worked out from the time since the click, so the same code draws
// them over the window and, small, in the panel one chooses from. Only what changed lights up: the plug-ins, and the part of the band they stand in.
namespace triad::mutate
{
enum Light { noLight = -1, flying, sparks, fireworks, branches, stardust, pixels, cells, underglow, glowLights, softBranches, dividing, embers, orbit, constellation, glimmer, underline, reading, roundOnce, twoLines, openLine, barGlow, breathing, edgeLight, halo, glowWave, ownFloor, silk, glimmerGlow, cornersLit, barDust, eclipse, rays, twinkles, aurora, echoes, raysAndDust, sparkles, dustOut, comets, trails, throughNames, numLights };
bool standsBehindTheBox (int light);                        // it lights the whole box of a band, not each row
constexpr int stockLight = glimmer;
juce::String lightName (int);                               // "Off" for noLight
int lightNamed (const juce::String&);                       // unknown: the stock one
struct Goal { juce::Rectangle<float> r; int band; double when = 0; juce::Image text {}; mutable juce::Image lit {}, made {}; mutable juce::Colour litWith {};
    juce::Point<float> dot {}; juce::Rectangle<float> line {}; float from = 0, to = 0; };   // dot: what turns it on and off; line: its fader's way; from, to: where on it the small fader was and where it goes        // a plug-in's row; when: seconds after the click; text: its letters, to be lit (the others: those in a colour, kept from one picture to the next)
struct Area { juce::Rectangle<float> r; int band; double when = 0; juce::Rectangle<float> floor {}, box {}; std::shared_ptr<Goal> number {}; };   // box: the band's, as the corners go round it; number: its large one   // where a band's plug-ins stand; floor: all of it, down to its volume
struct Scene { juce::Point<float> me; juce::Rectangle<float> room; std::vector<Goal> goals; std::vector<Area> bands; juce::Colour lamp; float k = 1; };   // me: the icon; k: 1 as in the window
void plan (Scene&, int light);                              // when the light reaches each
double first (const Scene&); double last (const Scene&);
double lasts (const Scene&, int light);                     // when all of it is over
void draw (juce::Graphics&, const Scene&, int light, double seconds);
void miniature (juce::Graphics&, juce::Rectangle<float>, int light, double seconds, juce::Colour lamp);
juce::Image lettersOf (juce::Component& window, juce::Rectangle<int> row);   // what is written there, as light
// The panel in the settings: the lights as small moving pictures (893).
class LightChooser final : public juce::Component
{
public:
    LightChooser();
    std::function<void (int)> onChoose;
    void open (int chosen); void close();
    bool isOpen() const noexcept { return isVisible() && ! closing; }
    juce::Rectangle<float> cell (int i) const; juce::Rectangle<float> box() const;   // 0: Off, then the lights
    static constexpr int count = numLights + 1, columns = 5;
    void reveal (int i); juce::Rectangle<float> view() const; const triad::ui::Rolling& getRolling() const noexcept { return rolling; } void resized() override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;   // (0.31.0, 959: larger, and the wheel scrolls it)
    void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; bool keyPressed (const juce::KeyPress&) override;
private:
    void step (double); int at (juce::Point<float>) const;
    float seen() const; juce::Rectangle<float> rail() const; triad::ui::Rolling rolling;
    int chosen = 0, hot = -1; float in = 0; bool closing = false, dragging = false; double now = 0, last = 0; std::array<float, (size_t) count> bright {}; juce::VBlankAttachment frames { this, [this] (double t) { step (t); } };
};
}
