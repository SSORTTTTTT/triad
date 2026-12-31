#include "Hints.h"
#include <map>

namespace ss::ui
{
static const juce::Identifier hintWord ("ssHint"), hintKeys ("ssHintKeys"), menuShade ("ssMenuShade");
void onMenu (juce::Component& c) { c.getProperties().set (menuShade, true); }
void setHint (juce::Component& c, const juce::String& w, const juce::String& k) { c.getProperties().set (hintWord, w); c.getProperties().set (hintKeys, k); }
static const juce::Identifier kindOf ("ssKind");
void setKind (juce::Component& c, const juce::String& e) { c.getProperties().set (kindOf, e); }
juce::String hintByName (const juce::String& kind, const juce::String& name)
{
    static const std::map<juce::String, const char*> words {
        { "Saturation|color", "Darker or brighter" }, { "Saturation|stereo", "Left and right apart" }, { "Clipper|gain", "Pushes it into the ceiling" }, { "Compressor|gain", "Louder again" }, { "Multiband|time", "Faster or slower" }, { "Multiband|depth", "How much it does" }, { "Multiband|in", "Louder going in" }, { "Multiband|out", "Louder coming out" },
        { "Multiband|high", "How loud the highs are" }, { "Multiband|mid", "How loud the mids are" }, { "Multiband|low", "How loud the lows are" }, { "Bode|feedback", "How many repeats" }, { "Delay|feedback", "How many echoes" }, { "Delay|time", "Time between echoes" }, { "Delay|tone", "Darker with every echo" }, { "Delay|drive", "Dirt on the echoes" }, { "Delay|sample rate", "Coarser, more metallic" }, { "Delay|bits", "Fewer steps, more grit" }, { "Delay|pitch", "The echoes higher or lower" }, { "Delay|width", "How far to the sides" }, { "Delay|spring", "A spring reverb on the echoes" }, { "Delay|wobble", "Like a tape that runs unevenly" }, { "Delay|noise", "Tape hiss" }, { "Delay|diffusion", "How soon they melt together" }, { "Reverb|feedback", "How much comes back" }, { "Hyper / Dimension|size", "How wide it gets" },
        { "Convolve|attack", "How softly it comes in" }, { "Convolve|decay", "How long it rings" }, { "Reverb|decay", "How long it rings" }, { "Convolve|gain", "How loud the space is" }, { "Waveshaper|reset", "A straight line again" }, { "Waveshaper|drive", "Pushes it into the curve" }, { "Waveshaper|threshold", "Where it begins to bend" }, { "Waveshaper|curve", "Bends it: a third harmonic" }, { "Waveshaper|depth", "Lays a sine over the curve" }, { "Waveshaper|linear", "How steep the straight part is" }, { "Waveshaper|damp", "Holds down what is quiet" }, { "Hyper / Dimension|drift", "The pitch wanders slowly" }, { "Hyper / Dimension|wobble", "Like a tape that runs unevenly" }, { "Hyper / Dimension|warmth", "Fuller below, softer on top" }, { "Chorus|drift", "The pitch wanders slowly" }, { "Chorus|wobble", "Like a tape that runs unevenly" }, { "Chorus|warmth", "Fuller below, softer on top" }, { "Waveshaper|period", "How close the waves are" }, { "Waveshaper|lows", "More or less curve on the lows" }, { "Waveshaper|highs", "The same around Frequency" }, { "Waveshaper|frequency", "Where Highs works" }, { "Waveshaper|width", "How far around it" }, { "Waveshaper|output", "Turns it down at the very end" },
        { "drive", "How hard it is driven" }, { "tone", "Darker or brighter" }, { "mix", "How much of it you hear" }, { "stack", "How many in a row" }, { "warmth", "Warmer and fuller" }, { "fuzz", "Rough and crackling" }, { "ceiling", "The loudest it can get" }, { "knee", "Hard or soft edge" }, { "gain", "Louder or quieter" }, { "thresh", "Louder than this is held down" }, { "ratio", "How hard it is held down" },
        { "upward", "Lifts the quiet parts" }, { "downward", "Holds the loud parts" }, { "rate", "How fast it moves" }, { "depth", "How far it moves" }, { "feedback", "Sharper, more metallic" }, { "detune", "Voices further apart" }, { "size", "How big the space is" }, { "shift", "All of it up or down" }, { "spread", "Left and right apart" }, { "blur", "Smears it" }, { "delay", "Time between repeats" }, { "drift", "Lets it wander" },
        { "pre-delay", "Waits before it rings" }, { "diffusion", "Smoother or grainier" }, { "movement", "How much it moves" }, { "low cut", "Takes the lows out" }, { "high cut", "Takes the highs out" }, { "freeze", "Holds it" }, { "width", "Narrow or wide" }, { "pan", "Left or right" }, { "low pass", "Takes the highs off" }, { "high pass", "Takes the lows off" }, { "mono bass", "Below this it is mono" },
        { "left", "Turns the left side over" }, { "right", "Turns the right side over" }, { "damp", "Softer highs" }, { "unison", "How many copies there are" }, { "hyper mix", "How much of the copies" }, { "dimension mix", "How much of the width" }, { "cutoff", "Where it cuts" }, { "res", "Louder where it cuts" }, { "shape", "Changes its shape" }, { "amount", "How much it bends" }, { "symmetry", "Leans up or down" }, { "both sides alike", "One half mirrors the other" }, { "flip", "Turns the curve over" }, { "snap", "Points stick to the grid" },
        { "level", "How loud this part is" }, { "mute", "Silent" }, { "solo", "Only this one" }, { "on", "On or off" }, { "off", "On or off" }, { "preview", "Listen to it" }, { "stop", "Stop" }, { "stitch", "A's hit, B's body" }, { "blend", "Both at once" }, { "fx", "Effects for each sound" }, { "envelope", "Its envelope" },
        { "start", "Where it starts" }, { "keep", "How much of the hit stays" }, { "fade", "How long it fades into B" }, { "length", "How long it lasts" }, { "pitch", "Tune it up or down" }, { "low end", "Who has the lows" }, { "mids", "Who has the mids" }, { "balance", "More of A, or more of B" }, { "output", "How loud it comes out" },
        { "attack", "How fast it comes in" }, { "decay", "Down to the sustain" }, { "sustain", "While it is held" }, { "release", "How long it fades out" } };
    auto n = name.toLowerCase().trim(); if (n.containsChar (0x25b6) || n.containsChar (0x25a0)) n = n.substring (1).trim();   // (Preview and Stop with their sign)
    if (auto i = words.find (kind + "|" + n); i != words.end()) return i->second; if (auto i = words.find (n); i != words.end()) return i->second; return {};
}
juce::String inFewWords (const juce::String& t)
{
    static const std::pair<const char*, const char*> v[] {   // how the sentence starts, what is said instead
        // the sounds
        { "Volume.", "Volume" }, { "Drag to select", "Drag to select, scroll to zoom" }, { "Replace this sound", "Another sound" }, { "Zoom in", "Zoom in" }, { "Flip polarity", "Flip upside down" }, { "Drag up / down or scroll: semitones", "Drag to tune" }, { "Type a note", "C1, F#2 or -3" },
        { "Where the hit starts", "Where the hit starts" }, { "How fast a rise counts", "How fast it has to rise" }, { "Where the hit ends", "Where the hit ends" }, { "How quiet a start", "How quiet it may start" }, { "Stereo width", "Stereo width" }, { "How long the sound takes to fade", "Fade out" }, { "Back to the automatic", "Automatic again" },
        { "How much of this sound is in the dry", "How much of it stays dry" }, { "This sound's ADSR", "Its envelope" }, { "This sound's envelope", "Drag the points" }, { "On: an export is named", "Names the export: A x B" }, { "Below 120 Hz", "Who has the lows" }, { "120 Hz - 1.5 kHz", "Who has the mids" }, { "Crossfade A into B", "Crossfade" }, { "Zoom right in", "Where they meet" }, { "Remove every cut", "Undo every cut" },
        { "Level A and B", "Same loudness" }, { "Slide B so", "Line the waves up" }, { "Cuts and selections land", "Cut at zero" }, { "Show the ring mod", "Its envelope" }, { "A low-pass on the ring", "Less fizz" }, { "How the two are blended", "How they are blended" },
        // the bar below
        { "Drag the sound onto", "Drag it into your song" }, { "Export the sound", "Save it as a WAV" }, { "Name it after", "Name it for me" }, { "The last stage", "What happens to the peaks" },
        // the bar above
        { "Swap", "Swap A and B" }, { "Save preset", "Save preset" }, { "Colours & settings", "Settings" }, { "The instrument", "Play it on the keys" }, { "Advanced:", "Every control" }, { "Undo", "Undo" }, { "Redo", "Redo" }, { "Presets:", "All presets" }, { "Render at twice", "Cleaner, a little slower" },
        // the instrument
        { "How fast a played", "How fast it comes in" }, { "How fast it falls", "Down to the sustain" }, { "The level while", "While the key is held" }, { "How long it fades after", "After the key is let go" }, { "Glide (portamento)", "How long it slides" }, { "How far the pitch wheel", "How far the wheel bends it" }, { "POLY:", "How many notes at once" },
        { "The envelope:", "Drag the points" }, { "The played note's envelope", "Drag the points" }, { "MPE", "Each note bends alone" }, { "When a note is let go", "What rings on" }, { "AUTO TUNING:", "How it is tuned" }, { "Glide: the pitch", "Slides from note to note" }, { "One bend for all", "All notes bend together" }, { "ALWAYS:", "When it slides" }, { "808 slide", "Overlapping notes slide" }, { "SHAPE A:", "Slides from A to B" },
        // the settings
        { "Back to how it was", "As it was" }, { "Choose where", "Choose a folder" }, { "Click to type a colour", "Type a colour" }, { "Cuts land exactly", "Exactly where you cut" }, { "Cuts land where", "No clicks" }, { "Every exported name", "Ends every name" }, { "Goes on the end", "Ends every name" }, { "Every sound you load", "Tuned to the key" },
        { "How big the window", "Window size" }, { "How every sound", "How it is saved" }, { "Keep all the colours", "Keep these colours" }, { "New colours for the page", "New page colours" }, { "Output of a new", "For every new sound" }, { "Peaks are rounded", "Rounds the peaks off" }, { "Right-click to take", "Right-click: remove" }, { "So everything can", "Easier to read" },
        { "Sounds load as", "As loaded" }, { "The colours of Sound A", "Colours of the sounds" }, { "The export is always", "Always both names" }, { "The key sounds", "The key" }, { "The loudest point", "As loud as it goes" }, { "The octave nearest", "The nearest octave" }, { "The page, the menus", "Colours of the page" }, { "Three new colours", "Three new colours" }, { "Where Save sound", "Where it opens" }, { "You name it", "You name it" }, { "Double quality", "Cleaner, a little slower" }, { "Cleaner distortion", "Cleaner, a little slower" } };
    for (auto& q : v) if (t.startsWith (q.first)) return q.second;
    return t.length() <= 34 ? t : juce::String();
}
void typeLook (juce::TextEditor& t, juce::Colour accent, juce::Justification j, juce::Colour behind)
{
    const auto c = lookColour (accent); t.setFont (body (14.0f, true)); t.setJustification (j); t.setIndents (2, 0); t.setBorder ({});
    t.setColour (juce::TextEditor::backgroundColourId, behind.isTransparent() ? page() : behind); t.setColour (juce::TextEditor::textColourId, paper().withAlpha (0.92f)); t.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack); t.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack); t.setColour (juce::TextEditor::shadowColourId, juce::Colours::transparentBlack);
    t.setColour (juce::TextEditor::highlightColourId, juce::Colours::transparentBlack); t.setColour (juce::TextEditor::highlightedTextColourId, c.interpolatedWith (juce::Colours::white, 0.25f));   // chosen: the letters take the colour, there is no box behind them
    t.setColour (juce::CaretComponent::caretColourId, menuLit (accent)); t.applyFontToAllText (t.getFont()); t.applyColourToAllText (paper().withAlpha (0.92f));
}
Hints::Hints() { setInterceptsMouseClicks (false, false); setAlwaysOnTop (true); startTimerHz (15); }
juce::String Hints::of (juce::Component& c)
{
    const auto own = c.getProperties()[hintWord].toString(); if (own.isNotEmpty()) return own; if (auto* t = dynamic_cast<juce::TooltipClient*> (&c)) if (const auto w = inFewWords (t->getTooltip()); w.isNotEmpty()) return w;
    if (dynamic_cast<juce::Slider*> (&c) == nullptr && dynamic_cast<juce::Button*> (&c) == nullptr) return {};   // V15: nothing of its own: by its name
    juce::String kind; for (auto* p = &c; p != nullptr && kind.isEmpty(); p = p->getParentComponent()) kind = p->getProperties()[kindOf].toString(); auto* b = dynamic_cast<juce::Button*> (&c); return hintByName (kind, b != nullptr ? b->getButtonText() : c.getName());
}
void Hints::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.1, (now - last) * 0.001); last = now; if (! night() || ! isShowing() || stepped) return;
    const auto m = juce::Desktop::getInstance().getMainMouseSource(); mouse = getLocalPoint (nullptr, m.getScreenPosition()).roundToInt(); look (m.isDragging() ? nullptr : m.getComponentUnderMouse(), dt);
    const bool busy = leaving || (on > 0.0f && on < 1.0f) || (at != nullptr && on < 1.0f && rest < 1.2); if (const int hz = busy ? 60 : 15; std::abs (getTimerInterval() - 1000 / hz) > 2) startTimerHz (hz);
}
void Hints::look (juce::Component* under, double dt)
{
    auto* top = getParentComponent(); juce::Component* c = under; juce::String w; while (c != nullptr && c != top && dynamic_cast<juce::TextEditor*> (c) == nullptr && (w = of (*c)).isEmpty()) c = c->getParentComponent();
    if (c == nullptr || c == top || top == nullptr || ! top->isParentOf (c) || w.isEmpty()) { c = nullptr; w.clear(); }
    if (done != nullptr && (done.getComponent() != c || doneWord != w)) done = nullptr;   // (over something large it is said once, not again and again)
    if (c != at.getComponent() || w != next || (large && on > 0.0f && mouse.getDistanceFrom (from) > 26)) { if (on > 0.0f) leaving = true; else { at = c; next = w; rest = 0; leaving = false; from = mouse; } }
    if (c == nullptr || c == done.getComponent()) { if (on <= 0.0f) { at = c; next = w; rest = 0; return; } if (c == nullptr) leaving = true; }
    const float before = on;
    if (leaving) { on = juce::jmax (0.0f, on - (float) dt / 0.12f); if (on <= 0.0f) { leaving = false; if (large && c == at.getComponent() && w == next) { done = c; doneWord = w; } at = c; next = w; rest = 0; from = mouse; } }
    else if (at != nullptr)
    {
        const auto r = getLocalArea (at, at->getLocalBounds()); large = r.getWidth() > 300 || r.getHeight() > 96; if (mouse.getDistanceFrom (from) > 4 && on <= 0.0f) { from = mouse; if (large) rest = 0; } rest += dt;
        if (rest > (large ? 0.9 : 0.35)) { if (on <= 0.0f) { word = next; behind = page(); for (juce::Component* p = at; p != nullptr && p != top; p = p->getParentComponent()) if (p->getProperties()[menuShade]) behind = menuBack(); keys = at->getProperties()[hintKeys].toString(); area = large ? juce::Rectangle<int> (24, 26).withCentre (mouse.translated (6, 6)) : r; } on = juce::jmin (1.0f, on + (float) dt / 0.16f); }
    }
    if (on != before) repaint (area.expanded (200, 50));
}
void Hints::paint (juce::Graphics& g)
{
    if (on <= 0.0f || word.isEmpty()) return; const auto f = body (14.0f, true), k = body (12.5f); const float q = on * on * (3.0f - 2.0f * on), w = juce::GlyphArrangement::getStringWidth (f, word), kw = keys.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (k, keys) + 12.0f;
    const float x = juce::jlimit (14.0f, juce::jmax (14.0f, (float) getWidth() - 18.0f - w - kw), (float) area.getCentreX() - (w + kw) * 0.5f); float y = (float) area.getBottom() + (large ? 4.0f : 9.0f); const bool above = y > (float) getHeight() - 30.0f; if (above) y = (float) area.getY() - 31.0f; y += (above ? -6.0f : 6.0f) * (1.0f - q);
    const auto box = juce::Rectangle<float> (x - 10.0f, y - 3.0f, w + kw + 20.0f, 26.0f); g.setColour (behind.withAlpha (q)); g.fillRoundedRectangle (box, 8.0f);   // the same black as round it: on the page nobody sees it, on a waveform it keeps the word readable
    g.setColour (paper().withAlpha (0.92f * q)); g.setFont (f); g.drawText (word, juce::Rectangle<float> (x, y, w + 4.0f, 22.0f), juce::Justification::centredLeft, false); if (keys.isNotEmpty()) { g.setColour (paper().withAlpha (0.45f * q)); g.setFont (k); g.drawText (keys, juce::Rectangle<float> (x + w + 12.0f, y, kw, 22.0f), juce::Justification::centredLeft, false); }
}
}
