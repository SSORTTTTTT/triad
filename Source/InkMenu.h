#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <memory>
#include <vector>

// Triad's menus (0.27.0; Thomas, 28 December: "I just don't want any of that weird gray backlighting at all", "that looks great" of 593): the page goes dark, and on pure black, without a box, the words come in one
// after the other, each with its sign, in groups with a small heading. A click beside it closes it. One component over the plug-in's own window: no window of its own, so nothing gray and nothing behind the DAW.
namespace triad::ink
{
struct Sheet;
// How a sign is drawn: its middle, the ink, its light, and how long the mouse has been on it (under 0: it is not).
using Drawing = std::function<void (juce::Graphics&, juce::Point<float> centre, juce::Colour ink, juce::Colour lamp, double since)>;
struct Entry
{
    int id = 0; juce::String word, sign, note;                  // sign: one of drawSign's; note: quiet, at the right
    bool can = true, lit = false; juce::Colour colour;          // can: else it is there, but faint; lit: what is chosen; colour: its own (a band's)
    Drawing draw; std::shared_ptr<Sheet> more;                  // draw: instead of a sign; more: a click opens this one in its place
    std::function<bool()> flip;                                 // a switch: a click turns it (it gives back whether it is on now) and the menu stays; On or Off stands at its right
};
struct Part
{
    enum Kind { list, large, signs, words, across, tall, table, tiles };   // table: words in `each` columns, `heads` over them (569); tiles: a picture, its word and its sign under it (552); tall: a larger sign and word, its note under it. list: a sign and its word to a row. large: only words, the chosen one grown (576). signs: a grid of signs over their words (567). words: side by side, the chosen one framed. across: signs with their words side by side
    Kind kind = list; juce::String heading; std::vector<Entry> entries; int column = 0;   // column 0 left, 1 right, 2 the whole width, under both
    int each = 4;                                               // signs, across: how many to a row
    bool rule = false;                                          // a fine line over it
    juce::StringArray heads;
};
struct Sheet
{
    juce::String title, side, effect; juce::Colour tint, lamp;  // side: quiet, at the right of the title; effect: this effect's icon before it; lamp: the light of what is chosen (else the plug-in's accent)
    std::vector<Part> parts; float width = 0.0f;
    float foot = 26.0f;                                         // the room under everything
    std::shared_ptr<juce::Component> body; juce::Point<int> bodySize;   // something of one's own under the title
    bool edge = false;                                          // a small one over black: a fine line round it
    bool small = false; float cell = 51.0f;                     // 0.28.0 (his picks 704 "genuinely perfect" and 712): little, at the mouse, and nothing behind it gets dark. It knows signs, list and words (column 1: at the right, on the line of the words before)
};
// Opens it over the window `from` is in: under `area` (of `from`; empty: all of it), or where the mouse is. done: with what was chosen, 0 when it was closed. Only one is open at a time.
void show (Sheet, juce::Component& from, std::function<void (int)> done, bool atMouse = false, juce::Rectangle<int> area = {});
void show (const juce::PopupMenu&, juce::Component& from, std::function<void (int)> done, bool atMouse = false, juce::Rectangle<int> area = {});   // any other menu, in the same look
Sheet sheetOf (const juce::PopupMenu&);
juce::String signFor (const juce::String& word);                // "Copy wave": copy
void drawSign (juce::Graphics&, const juce::String& sign, juce::Point<float> centre, juce::Colour ink, juce::Colour lamp, float size = 1.0f);   // about 28 by 20
void drawShown (juce::Graphics&, juce::Point<float> centre, juce::Colour ink, juce::Colour lamp, float size, double time);   // "Show its movement" (706 b): a hill, where it goes, and an eye; time: it moves (under 0: it stands)
void drawFrame (juce::Graphics&, juce::Rectangle<float>, juce::Colour, float length, float thickness);   // four corners round what is chosen
std::function<juce::String (const juce::String& format, const juce::String& name)>& effectOfHook(); inline juce::String effectOf (const juce::String& format, const juce::String& name) { return effectOfHook() ? effectOfHook() (format, name) : juce::String(); }   // the icon an effect has (nothing: another maker's)
std::function<void (juce::Graphics&, juce::Rectangle<float>, const juce::String& type, juce::Colour)>& effectIcon();   // how an effect's icon is drawn (Triad says it: only Triad has them)
juce::Component* open();                                        // the one that is open (nullptr: none)
void close();
bool choose (int id);                                           // as if it had been clicked (tests, films)
juce::Rectangle<float> boundsOf (const juce::String& name);
juce::Rectangle<float> boundsOf (int id);                       // where it stands, in the open one
juce::Rectangle<float> sheetBounds();
void settle();                                                  // all of it is there at once (films)
}
