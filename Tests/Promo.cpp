// Films of the real windows for posting (27 December 2026, Thomas: "Film the real plugin in its newest version, not mockups. MP4 (H.264), 2560 x 1440, 60 frames a
// second, with sound. Black around the window. Show the mouse, no circle when it clicks. Move the camera in close on whatever is happening, then back out. No captions.").
//
//   TriadPromo <triad|time> <script.txt> <song.wav> <bpm> <out dir> [every n-th picture: a quick look, small PNGs] [from s] [to s]
//
// The plug-in runs as in a DAW: the song goes through its processBlock, 800 samples a picture, and what comes out is the film's sound. The real (X) pointer moves and presses; the
// windows are drawn again for the camera, sharp at any distance. tools: filmclock.so stops every clock while a picture is drawn. No sounds and no films in the repository.
#include "../Source/PluginEditor.h"
#include "../Source/PluginProcessor.h"
#include "../Source/FactoryPresets.h"
#include "../Source/TriadTime.h"
#include "../Source/ShapePanel.h"
#include "../Source/SettingsPanel.h"
#include "../Source/PluginSearch.h"
#include "../Source/LookColours.h"
#include "../Source/Stitch/StitchFx.h"
#include "../Source/Stitch/StitchBridge.h"
#include "../Source/Stitch/NameSheet.h"
#include "../Source/Stitch/TypePanel.h"
#include "../Source/Stitch/TurningNames.h"
#include "../Source/MutateMenu.h"
#include "../Source/InkMenu.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <dlfcn.h>
#include <iostream>
#include <set>
namespace mockpointer { bool available(); void moveTo (int x, int y); void button (bool down); void press (int which, bool down); }
namespace
{
using P = juce::Point<float>; using S = juce::String;
struct Clock
{
    void (*rate) (double) = (void (*) (double)) dlsym (RTLD_DEFAULT, "filmclock_rate"); void (*stop) (int) = (void (*) (int)) dlsym (RTLD_DEFAULT, "filmclock_stop"); std::int64_t (*now) () = (std::int64_t (*) ()) dlsym (RTLD_DEFAULT, "filmclock_now");
    bool there() const { return rate != nullptr && stop != nullptr && now != nullptr; }
} filmClock;
void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
struct Head final : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 120.0;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setIsPlaying (true); p.setPpqPosition (ppq); p.setPpqPositionOfLastBarStart (std::floor (ppq / 4.0) * 4.0); p.setTimeSignature (TimeSignature { 4, 4 }); return p; }
};
// ---- what is where -------------------------------------------------------------------------------------------------------------------------------
void walk (juce::Component& c, const std::function<void (juce::Component&)>& f) { f (c); for (auto* k : c.getChildren()) if (k->isVisible()) walk (*k, f); }
std::vector<juce::Component*> opened;   // the effects' windows, the last one opened in front
std::vector<juce::Component*> windows() { std::vector<juce::Component*> v; auto& d = juce::Desktop::getInstance(); for (int i = 0; i < d.getNumComponents(); ++i) if (auto* c = d.getComponent (i); c->isVisible() && c->getWidth() > 1) v.push_back (c); const auto rank = [] (juce::Component* c) { const auto i = std::find (opened.begin(), opened.end(), c); return i == opened.end() ? -1 : (int) (i - opened.begin()); }; std::stable_sort (v.begin(), v.end(), [&] (auto* a, auto* b) { return rank (a) < rank (b); }); return v; }
std::vector<juce::Component*> all (const std::function<bool (juce::Component&)>& ok)   // the front window first; in it from the top down
{
    std::vector<juce::Component*> out; auto ws = windows(); std::reverse (ws.begin(), ws.end());
    for (auto* w : ws) { std::vector<juce::Component*> v; walk (*w, [&] (juce::Component& c) { if (c.isShowing() && ok (c)) v.push_back (&c); }); std::stable_sort (v.begin(), v.end(), [] (auto* a, auto* b) { const auto p = a->getScreenPosition(), q = b->getScreenPosition(); return std::abs (p.y - q.y) > 8 ? p.y < q.y : p.x < q.x; }); out.insert (out.end(), v.begin(), v.end()); }
    return out;
}
S textOf (juce::Component& c) { if (auto* b = dynamic_cast<juce::Button*> (&c)) return b->getButtonText().isNotEmpty() ? b->getButtonText() : b->getName(); if (auto* s = dynamic_cast<juce::Slider*> (&c)) return s->getName(); if (auto* l = dynamic_cast<juce::Label*> (&c)) return l->getText(); return c.getName(); }
template <class T> T* firstOf() { for (auto* c : all ([] (juce::Component& k) { return dynamic_cast<T*> (&k) != nullptr; })) return dynamic_cast<T*> (c); return nullptr; }
// hint:words   text:words   (3)hint:words (the third)   ...@0.2,0.8 (where in it)   xy:500,300   spot:preset:Neon   folder:2   row:0.1 (band.slot)   found:1   side:3   menu:4   shape:5
bool place (const S& what, P& out)
{
    S w = what; P part (0.5f, 0.5f); if (w.contains ("@")) { const auto q = juce::StringArray::fromTokens (w.fromLastOccurrenceOf ("@", false, false), ",", ""); part = { q[0].getFloatValue(), q[1].getFloatValue() }; w = w.upToLastOccurrenceOf ("@", false, false); }
    int nth = 0; if (w.startsWith ("(")) { nth = w.fromFirstOccurrenceOf ("(", false, false).getIntValue() - 1; w = w.fromFirstOccurrenceOf (")", false, false); }
    const auto kind = w.upToFirstOccurrenceOf (":", false, false), arg = w.fromFirstOccurrenceOf (":", false, false); const auto inside = [&] (juce::Component& c, juce::Rectangle<float> r) { const auto p = r.getRelativePoint (part.x, part.y); out = c.localPointToGlobal (p); return true; };
    if (kind == "xy") { const auto q = juce::StringArray::fromTokens (arg, ",", ""); out = { q[0].getFloatValue(), q[1].getFloatValue() }; return true; }
    if (kind == "win" || kind == "rel") { const auto q = juce::StringArray::fromTokens (arg, ",", ""); out = P (q[0].getFloatValue(), q[1].getFloatValue()) + (kind == "win" ? P (700, 500) : juce::Desktop::getInstance().getMainMouseSource().getScreenPosition()); return true; }
    if (kind == "spot") { auto* s = firstOf<SettingsPanel>(); return s != nullptr && ! s->spot (arg).isEmpty() && inside (*s, s->spot (arg)); }
    if (kind == "bar") { auto* s = firstOf<SettingsPanel>(); if (s == nullptr) return false; const auto h = s->spot ("hex"); return inside (*s, { (float) s->getWidth() * 0.5f - 410.0f + 283.0f * arg.getFloatValue(), h.getY() + 22.0f, 254.0f, 20.0f }); }
    if (kind == "folder" || kind == "side") for (auto* c : all ([] (juce::Component& k) { return dynamic_cast<triad::stitch::GrowList*> (&k) != nullptr; })) { auto* l = dynamic_cast<triad::stitch::GrowList*> (c); return inside (*l, l->row (arg.getIntValue()).withWidth (70.0f)); }
    if (kind == "found") { auto* s = firstOf<triad::search::Panel>(); return s != nullptr && inside (*s, s->rowArea (arg.getIntValue()).toFloat()); }
    if (kind == "shape") { auto* s = firstOf<ShapePanel>(); auto* b = s != nullptr ? s->getMenuShape (arg.getIntValue()) : nullptr; return b != nullptr && inside (*b, b->getLocalBounds().toFloat()); }
    if (kind == "row") { auto* e = firstOf<TriadEditor>(); if (e == nullptr) return false; auto* strip = e->getStrip (arg.getIntValue()); const int s = arg.fromFirstOccurrenceOf (".", false, false).getIntValue(); if (strip == nullptr || s >= strip->getNumRows()) return false; auto& r = strip->getRow (s); return inside (r, r.getLocalBounds().toFloat()); }
    if (kind == "menu") { juce::Component* m = nullptr; for (auto* t : windows()) walk (*t, [&] (juce::Component& c) { if (c.getName() == "menu" && c.isShowing()) m = &c; }); if (m == nullptr) return false; std::vector<juce::Component*> items; walk (*m, [&] (juce::Component& c) { if (c.getNumChildComponents() == 0 && c.getHeight() > 12 && c.getHeight() < 60) items.push_back (&c); }); const int i = arg.getIntValue(); return i < (int) items.size() && inside (*items[(size_t) i], items[(size_t) i]->getLocalBounds().toFloat()); }
    // (0.30.0) the newer windows. pm: the preset menu (tab:3, row:1, item:0, fx:14, heart:2, pencil:1, close, any, only); ink: an entry of the open menu by its number; mm: the Mutate menu's places and its sliders (slider:0); ns: naming (go, cancel, folder, add, row:1);
    // tp: a small picture of a type's panel (4), or a word on top of it (g2); names: the line of types; mutate: its icon; lock:1: a band's lock
    const auto number = [&] { return arg.fromLastOccurrenceOf (":", false, false).getIntValue(); };
    if (kind == "pm") if (auto* e = firstOf<TriadEditor>())
    {
        auto& m = e->getPresetMenu(); P at; if (arg.startsWith ("tab:")) at = stitch::presetMenuSpot (m, -1, -1, number()); else if (arg.startsWith ("fx:")) at = stitch::presetMenuSpot (m, -1, -1, 100 + number()); else if (arg.startsWith ("row:")) at = stitch::presetMenuSpot (m, number(), -1); else if (arg.startsWith ("item:")) at = stitch::presetMenuSpot (m, -1, number()) + P (-45, 0); else if (arg.startsWith ("heart:")) at = stitch::presetMenuSpot (m, -1, number()) + P (-93, 0);
        else if (arg.startsWith ("pencil:")) at = stitch::presetMenuPencil (m, number()).getCentre(); else if (arg == "close") at = stitch::presetMenuClose (m).getCentre(); else at = stitch::presetMenuWith (m, arg == "only").getCentre(); if (at.isOrigin()) return false; out = m.localPointToGlobal (at); return true;
    }
    if (kind == "ink") { auto* m = triad::ink::open(); if (m == nullptr || triad::ink::boundsOf (arg.getIntValue()).isEmpty()) return false; return inside (*m, triad::ink::boundsOf (arg.getIntValue())); }
    if (kind == "mm") { auto* m = firstOf<triad::mutate::Menu>(); if (m == nullptr) return false; if (arg.startsWith ("slider:")) { auto& s = m->getSlider (number()); out = s.localPointToGlobal (P (s.getLookAndFeel().getSliderLayout (s).sliderBounds.toFloat().getX() + (float) s.getPositionOfValue (s.getValue()) - (float) s.getLookAndFeel().getSliderLayout (s).sliderBounds.getX(), (float) s.getHeight() * 0.5f)); return true; } return ! m->spot (arg).isEmpty() && inside (*m, m->spot (arg)); }
    if (kind == "ns") { auto* s = firstOf<triad::stitch::NameSheet>(); if (s == nullptr) return false; const auto r = arg == "go" ? s->goArea() : arg == "cancel" ? s->cancelArea() : arg == "folder" ? s->folderArea() : arg == "add" ? s->addArea() : s->rowArea (number()); return ! r.isEmpty() && inside (*s, r); }
    if (kind == "tp") { auto* p = firstOf<triad::stitch::TypePanel>(); if (p == nullptr) return false; return inside (*p, arg.startsWith ("g") ? p->groupWord (arg.substring (1).getIntValue()) : p->tile (arg.getIntValue())); }
    if (kind == "names") { std::vector<juce::Component*> v = all ([] (juce::Component& k) { return dynamic_cast<triad::stitch::TurningNames*> (&k) != nullptr; }); if (arg.getIntValue() >= (int) v.size()) return false; return inside (*v[(size_t) arg.getIntValue()], v[(size_t) arg.getIntValue()]->getLocalBounds().toFloat()); }
    if (kind == "light") { auto* l = firstOf<triad::mutate::LightChooser>(); return l != nullptr && inside (*l, l->cell (arg.getIntValue())); }   // light:0: Off, then the lights
    if (kind == "mutate") { auto* e = firstOf<TriadEditor>(); return e != nullptr && inside (e->getMutateIcon(), e->getMutateIcon().getLocalBounds().toFloat()); }
    if (kind == "lock") { auto* e = firstOf<TriadEditor>(); auto* strip = e != nullptr ? e->getStrip (arg.getIntValue()) : nullptr; return strip != nullptr && inside (strip->getLock(), strip->getLock().getLocalBounds().toFloat()); }
    const auto v = all ([&] (juce::Component& c) { return kind == "hint" ? stitch::hintOf (c).startsWithIgnoreCase (arg) : kind == "text" && textOf (c).equalsIgnoreCase (arg) && dynamic_cast<juce::Label*> (&c) == nullptr; });
    if (nth >= (int) v.size()) return false; return inside (*v[(size_t) nth], v[(size_t) nth]->getLocalBounds().toFloat());
}
// The windows are only drawn for the film: when X asks for them (each at another size, which would throw every kept picture away twice a frame) nothing is drawn, so clicks are never late.
bool filmingNow = false;
struct OnlyForTheFilm final : juce::CachedComponentImage
{
    explicit OnlyForTheFilm (juce::Component& c) : component (c) {}
    void paint (juce::Graphics& g) override { if (filmingNow) component.paintEntireComponent (g, false); }
    bool invalidateAll() override { return true; }
    bool invalidate (const juce::Rectangle<int>&) override { return true; }
    void releaseResources() override {}
    juce::Component& component;
};
struct Shell final : juce::Component { void paint (juce::Graphics& g) override { if (filmingNow) g.fillAll (juce::Colours::black); } };
float ease (double u) { u = juce::jlimit (0.0, 1.0, u); return (float) (u * u * (3.0 - 2.0 * u)); }
struct Line { double at; juce::StringArray words; bool done = false; };
}

int main (int argc, char** argv)
{
    if (argc < 6 || ! filmClock.there()) { std::cout << "TriadPromo <triad|time> <script> <song.wav> <bpm> <out dir> [every] [from] [to], with filmclock.so" << std::endl; return 1; }
    juce::ScopedJuceInitialiser_GUI gui; const bool isTime = S (argv[1]) == "time"; const auto dir = juce::File (S (argv[5])); dir.createDirectory(); const int every = argc > 6 ? S (argv[6]).getIntValue() : 1; const double from = argc > 7 ? S (argv[7]).getDoubleValue() : 0.0; double end = argc > 8 ? S (argv[8]).getDoubleValue() : 30.0;
    filmClock.rate (0.25); triad::ui::menusInsideWindow = true;
    stitch::setSoundColoursForTests (juce::Colour (0xffe4574e), juce::Colour (0xff5fb3d9), juce::Colour (0xffb466e0));   // (the colours of his Sound Stitch: the accent is its third)
    // the script
    std::vector<Line> lines; double length = 30.0; { juce::StringArray raw; juce::File (S (argv[2])).readLines (raw); double at = 0; for (auto r : raw) { r = r.upToFirstOccurrenceOf ("#", false, false).trim(); if (r.isEmpty()) continue; auto w = juce::StringArray::fromTokens (r, " ", "\""); w.removeEmptyStrings(); for (auto& q : w) q = q.unquoted(); if (w[0] == "length") { length = w[1].getDoubleValue(); continue; } at = w[0].startsWith ("+") ? at + w[0].substring (1).getDoubleValue() : w[0].getDoubleValue(); w.remove (0); lines.push_back ({ at, w }); } }
    std::stable_sort (lines.begin(), lines.end(), [] (auto& a, auto& b) { return a.at < b.at; }); if (argc <= 8) end = length;
    // the song
    juce::AudioFormatManager formats; formats.registerBasicFormats(); juce::AudioBuffer<float> song; { std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (juce::File (S (argv[3])))); if (r == nullptr || (int) r->sampleRate != 48000) { std::cout << "no song (48 kHz)" << std::endl; return 1; } song.setSize (2, (int) r->lengthInSamples); r->read (&song, 0, song.getNumSamples(), 0, true, true); }
    juce::int64 played = 0; bool quiet = true; Head head; head.bpm = S (argv[4]).getDoubleValue();
    // the plug-in
    std::unique_ptr<juce::AudioProcessor> proc; if (isTime) proc = std::make_unique<TriadTime>(); else proc = std::make_unique<TriadProcessor>(); auto* triad_ = dynamic_cast<TriadProcessor*> (proc.get()); const triad::ui::LookScope whose (isTime ? triad::ui::LookOwner::time : triad::ui::LookOwner::triad);
    proc->setPlayHead (&head); proc->setRateAndBufferSizeDetails (48000.0, 512); proc->prepareToPlay (48000.0, 512); juce::AudioBuffer<float> heard (2, 0), block (juce::jmax (2, proc->getTotalNumOutputChannels(), proc->getTotalNumInputChannels()), 400); juce::MidiBuffer midi; std::vector<float> out[2];
    const auto play = [&] (bool keep) { for (int part = 0; part < 2; ++part) { block.clear(); for (int c = 0; c < 2; ++c) for (int i = 0; i < 400; ++i) if (! quiet) block.setSample (c, i, song.getSample (c, (int) ((played + i) % song.getNumSamples()))); proc->processBlock (block, midi); if (! quiet) played += 400; head.ppq += 400.0 / 48000.0 * head.bpm / 60.0; if (keep) for (int c = 0; c < 2; ++c) for (int i = 0; i < 400; ++i) out[c].push_back (block.getSample (c, i)); } };
    if (triad_ != nullptr) for (auto& l : lines) if (l.words[0] == "load") { triad_->loadEffect (l.words[1].getIntValue(), l.words[2].getIntValue(), l.words[3] == "Triad Time" ? TriadTime::makeDescription() : StitchFx::makeDescription (l.words[3]), false); if (l.words.size() > 4) triad_->setSlotMix (l.words[1].getIntValue(), l.words[2].getIntValue(), l.words[4].getFloatValue()); if (l.words.size() > 5 && l.words[5] == "off") triad_->setSlotEnabled (l.words[1].getIntValue(), l.words[2].getIntValue(), false); l.done = true; pump (30); }
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditorIfNeeded()); Shell shell; ed->setTopLeftPosition (0, 0); shell.setBounds (700, 500, ed->getWidth(), ed->getHeight()); shell.addAndMakeVisible (*ed); shell.addToDesktop (0); shell.setVisible (true); ed->setCachedComponentImage (new OnlyForTheFilm (*ed)); auto* te = dynamic_cast<TriadEditor*> (ed.get()); mockpointer::moveTo (690, 490);
    for (int i = 0; i < 90; ++i) { filmClock.stop (1); play (false); filmClock.stop (0); pump (16); } if (te != nullptr) te->refreshNow();
    { const double ppq = head.ppq; juce::ignoreUnused (ppq); const int beats = (int) std::ceil (head.ppq / 8.0) * 8; while (head.ppq < beats - 1.0e-6) { filmClock.stop (1); play (false); filmClock.stop (0); pump (8); } head.ppq = beats; quiet = false; }   // the film begins on a bar, and the song on its first beat (Thomas: "have the loop start from 1, the first beat"); silence before that
    const auto win = ed->getScreenBounds().toFloat(); const bool quick = every > 1; const int W = quick ? 1280 : 2560, H = W * 9 / 16; const float fit = juce::jmin ((float) W * 0.94f / win.getWidth(), (float) H * 0.94f / win.getHeight());
    // camera and mouse
    P cam = win.getCentre(), camA = cam, camB = cam; float zoom = 1.0f, zoomA = 1.0f, zoomB = 1.0f; double camAt = -9, camFor = 0.7; P mouse = win.getCentre().translated (win.getWidth() * 0.34f, win.getHeight() * 0.36f), mA = mouse, mB = mouse; double mAt = -9, mFor = 0.5; float bend = 0.0f, cap = 1.0f; bool slow = false; juce::Component::SafePointer<juce::Component> dragged; P fxHome (90, 150); std::set<juce::Component*> seen; P fxA, fxB, fxHand; double fxAt = 0, fxFor = 1;
    const S pipeCommand = "env -u LD_PRELOAD ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s " + S (W) + "x" + S (H) + " -r 60 -i - -c:v libx264 -preset veryfast -crf 13 -pix_fmt yuv420p -vf scale=out_color_matrix=bt709:out_range=tv -colorspace bt709 -color_primaries bt709 -color_trc bt709 \"" + dir.getChildFile ("picture.part.mp4").getFullPathName() + "\"";
    FILE* pipe = quick ? nullptr : popen (pipeCommand.toRawUTF8(), "w"); std::vector<unsigned char> row ((size_t) (W * H * 3)); juce::Image im (juce::Image::RGB, W, H, true, juce::SoftwareImageType()); const auto start = filmClock.now(); const int frames = juce::roundToInt (end * 60.0); int missed = 0; double drawn = 0; juce::Random none (3);
    for (int f = 0; f < frames; ++f)
    {
        const double t = f / 60.0; filmClock.stop (1);
        for (auto& l : lines) if (! l.done && l.at <= t + 1.0e-9)
        {
            l.done = true; const auto& w = l.words; P to; const auto find = [&] (const S& what) { if (place (what, to)) return true; std::cout << "  " << S (t, 2) << " s: not found: " << what << std::endl; ++missed; return false; };
            if (w[0] == "go") { if (find (w[2])) { mA = mouse; mB = to; mAt = t; mFor = w[1].getDoubleValue(); bend = (none.nextFloat() - 0.5f) * 0.12f; } }
            else if (w[0] == "click") { mockpointer::moveTo (juce::roundToInt (mouse.x), juce::roundToInt (mouse.y)); mockpointer::button (true); filmClock.rate (0.05); filmClock.stop (0); pump (3); filmClock.stop (1); filmClock.rate (slow ? 0.12 : 0.5); mockpointer::button (false); }   // (short, by the real clock too: X says when it was pressed, and a long press is a drag)
            else if (w[0] == "rclick") { mockpointer::moveTo (juce::roundToInt (mouse.x), juce::roundToInt (mouse.y)); mockpointer::press (3, true); filmClock.rate (0.05); filmClock.stop (0); pump (3); filmClock.stop (1); filmClock.rate (slow ? 0.12 : 0.5); mockpointer::press (3, false); }
            else if (w[0] == "preset" && triad_ != nullptr) { const auto& own = triad::factoryPresets::list(); for (int i = 0; i < (int) own.size(); ++i) if (own[(size_t) i].name == w[1]) if (auto* e = dynamic_cast<TriadEditor*> (ed.get())) e->loadFactoryPreset (i); }
            else if (w[0] == "save") { if (auto* e = dynamic_cast<TriadEditor*> (ed.get())) e->savePreset (w[1], w.size() > 2 ? w[2] : S()); }   // (a preset for a film: with what `load` put there)
            else if (w[0] == "mode") { if (auto* q = dynamic_cast<StitchFx*> (triad_->getHostedEffect (w[1].getIntValue(), w[2].getIntValue()))) { const auto shapes = q->face().shapes(); if (! shapes.empty()) { int k = 0; for (const auto& g : shapes) for (const auto& n : g.second) { if (n == w[3]) q->chooseShape (k); ++k; } } else q->chooseMode (q->face().modes().indexOf (w[3])); } }
            else if (w[0] == "set") { if (auto* q = dynamic_cast<StitchFx*> (triad_->getHostedEffect (w[1].getIntValue(), w[2].getIntValue()))) for (int i = 0; i < q->numKnobs(); ++i) if (q->face().fixedName (i) == w[3]) q->moveKnob (i, q->face().normalise (i, w[4].getFloatValue())); }
            else if (w[0] == "key") { if (auto* p = shell.getPeer()) p->handleKeyPress (juce::KeyPress::createFromDescription (w[1])); }
            else if (w[0] == "down") mockpointer::button (true);
            else if (w[0] == "up") mockpointer::button (false);
            else if (w[0] == "cam") { P c = win.getCentre(); const float z = w[2].getFloatValue(); if (w.size() < 4 || find (w[3])) { if (w.size() >= 4) c = to; if (w.size() >= 5) { const auto q = juce::StringArray::fromTokens (w[4], ",", ""); c += { q[0].getFloatValue(), q[1].getFloatValue() }; } camA = cam; zoomA = zoom; camB = c; zoomB = z; camAt = t; camFor = w[1].getDoubleValue(); } }
            else if (w[0] == "type") { if (auto* c = juce::Component::getCurrentlyFocusedComponent()) if (auto* b = dynamic_cast<juce::TextEditor*> (c)) b->insertTextAtCaret (w[1]); }
            else if (w[0] == "closefx") { auto ws = windows(); juce::Component* newest = ws.empty() ? nullptr : ws.back(); for (auto* c : ws) if (c != &shell && (w.size() < 2 || w[1] != "old" || c != newest)) if (auto* d = dynamic_cast<juce::DocumentWindow*> (c)) d->closeButtonPressed(); }
            else if (w[0] == "openfx" && triad_ != nullptr) triad_->showEffect (w[1].getIntValue(), w[2].getIntValue());   // (only to look round)
            else if (w[0] == "fxto") { if (auto ws = windows(); ws.size() > 1) { dragged = ws.back(); fxA = dragged->getPosition().toFloat(); fxB = win.getPosition() + P (w[2].getFloatValue(), w[3].getFloatValue()); fxAt = t; fxFor = w[1].getDoubleValue(); fxHand = mouse - fxA; } }   // by its title bar
            else if (w[0] == "seed") { std::function<void (juce::Component&)> each = [&] (juce::Component& c) { if (auto* q = dynamic_cast<GeneratorPanel*> (&c)) q->setSeed (w[1].getLargeIntValue()); for (auto* k : c.getChildren()) each (*k); }; each (*ed); }   // (the dice falls the same way in every take)
            else if (w[0] == "fxat") fxHome = P (w[1].getFloatValue(), w[2].getFloatValue());   // where the next effect's window opens
            else if (w[0] == "wins") for (auto* c : windows()) std::cout << "    " << S (t, 2) << "  " << c->getName() << "  " << c->getScreenBounds().toString() << std::endl;
            else if (w[0] == "cap") cap = w[1].getFloatValue();   // no LFO moves a knob inside an effect by more than this (Thomas: "don't make the drive go more than like 50%")
            else if (w[0] == "knob") { for (auto* c : all ([] (juce::Component& k) { return dynamic_cast<juce::Slider*> (&k) != nullptr && stitch::hintOf (k).startsWith ("Drag, right"); })) if (textOf (*c).equalsIgnoreCase (w[1])) { dynamic_cast<juce::Slider*> (c)->setValue (dynamic_cast<juce::Slider*> (c)->proportionOfLengthToValue (w[2].getDoubleValue()), juce::sendNotificationSync); break; } }
            else if (w[0] == "windowat") { for (auto* c : windows()) if (c != &shell) c->setTopLeftPosition (juce::roundToInt (win.getX() + w[1].getFloatValue()), juce::roundToInt (win.getY() + w[2].getFloatValue())); }
            else if (w[0] == "dump") { for (auto* c : all ([] (juce::Component&) { return true; })) { const auto h = stitch::hintOf (*c); const auto x = textOf (*c); if (h.isNotEmpty() || x.isNotEmpty()) std::cout << "    " << c->getScreenBounds().translated (-700, -500).toString() << "  [" << h << "]  {" << x << "}" << std::endl; } }
        }
        if (dragged != nullptr) { const float u = ease ((t - fxAt) / fxFor); const auto at = fxA + (fxB - fxA) * u; if (dragged->isVisible()) dragged->setTopLeftPosition (at.roundToInt()); mA = mB = at + fxHand; mAt = -9; if (u >= 1.0f) dragged = nullptr; }
        const float mu = ease ((t - mAt) / juce::jmax (0.01, mFor)); { const auto d = mB - mA; mouse = mA + d * mu + P (-d.y, d.x) * (bend * 4.0f * mu * (1.0f - mu)); } mockpointer::moveTo (juce::roundToInt (mouse.x), juce::roundToInt (mouse.y));
        if (cap < 1.0f && triad_ != nullptr) for (int b = 0; b < 3; ++b) for (int r = 0; r < triad_->getRouteCount (b); ++r) if (const auto i = triad_->getRouteInfo (b, r); i.amount > cap && i.destinationName.containsIgnoreCase ("drive")) triad_->setRouteAmount (b, r, cap);
        const float cu = ease ((t - camAt) / juce::jmax (0.01, camFor)); cam = camA + (camB - camA) * cu; zoom = zoomA * std::pow (zoomB / zoomA, cu);
        if (const bool click = std::any_of (lines.begin(), lines.end(), [t] (const Line& l) { return t >= l.at - 0.02 && t < l.at + 0.17 && (l.words[0] == "click" || l.words[0] == "rclick" || l.words[0] == "down" || l.words[0] == "up"); }); click != slow) { slow = click; filmClock.rate (slow ? 0.12 : 0.5); }   // time enough for what a click sets off, however busy the computer is
        play (true); filmClock.stop (0); const auto until = start + (std::int64_t) ((f + 1) * 1.0e9 / 60.0); do pump (1); while (filmClock.now() < until); filmClock.stop (1);
        { std::set<juce::Component*> open; for (auto* c : windows()) if (c != &shell) { open.insert (c); if (seen.count (c) == 0) { opened.erase (std::remove (opened.begin(), opened.end(), c), opened.end()); opened.push_back (c); if (auto* w = dynamic_cast<juce::DocumentWindow*> (c); w != nullptr && w->getContentComponent() != nullptr) w->getContentComponent()->setCachedComponentImage (new OnlyForTheFilm (*w->getContentComponent())); } if (seen.count (c) == 0) c->setTopLeftPosition ((win.getPosition() + fxHome).roundToInt()); } seen = open; }
        if (t < from || f % every != 0) continue;
        const auto began = juce::Time::getHighResolutionTicks(); juce::ignoreUnused (began);
        {
            for (auto* w : windows()) walk (*w, [] (juce::Component& c) { if (c.getName() == "menu" && c.isOpaque()) c.setOpaque (false); });   // (round corners, as on the Mac)
            filmingNow = true; juce::Graphics g (im); g.fillAll (juce::Colours::black); const float s = fit * zoom; const auto view = juce::AffineTransform::translation (-cam.x, -cam.y).scaled (s).translated ((float) W * 0.5f, (float) H * 0.5f);
            for (auto* c : windows())
            {
                juce::Graphics::ScopedSaveState keep (g); const auto b = c->getScreenBounds(); g.addTransform (juce::AffineTransform::translation ((float) b.getX(), (float) b.getY()).followedBy (view)); const bool main = c == &shell;
                if (! main)   // an effect's window: in front, its corners round, a shadow under it, as macOS draws it
                {
                    for (int k = 14; k >= 1; --k) { g.setColour (juce::Colours::black.withAlpha (0.085f)); g.fillRoundedRectangle (c->getLocalBounds().toFloat().expanded ((float) k * 2.4f).translated (0, 7), 11.0f + (float) k * 2.0f); }
                    juce::Path r; r.addRoundedRectangle (c->getLocalBounds().toFloat(), 11.0f); { juce::Graphics::ScopedSaveState k2 (g); g.reduceClipRegion (r); c->paintEntireComponent (g, true); } g.setColour (juce::Colours::white.withAlpha (0.14f)); g.strokePath (r, juce::PathStrokeType (0.8f)); continue;
                }
                g.reduceClipRegion (c->getLocalBounds()); c->paintEntireComponent (g, true);
            }
            juce::Graphics::ScopedSaveState keep (g); const auto at = mouse.transformedBy (view); g.addTransform (juce::AffineTransform::scale (fit * std::sqrt (zoom)).translated (at.x, at.y)); juce::Path a; a.startNewSubPath (0, 0); a.lineTo (0, 17.0f); a.lineTo (4.2f, 13.2f); a.lineTo (7.0f, 19.5f); a.lineTo (9.6f, 18.4f); a.lineTo (6.8f, 12.2f); a.lineTo (12.2f, 12.2f); a.closeSubPath();
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillPath (a, juce::AffineTransform::translation (0.8f, 1.2f)); g.setColour (juce::Colours::white); g.fillPath (a); g.setColour (juce::Colours::black); g.strokePath (a, juce::PathStrokeType (1.0f, juce::PathStrokeType::curved));
            const double edge = juce::jmin (t / 0.3, (length - t) / 0.3);   // (30 December: it ends on the bar, so nothing fades for long) if (edge < 1.0) { g.resetToDefaultState(); g.setColour (juce::Colours::black.withAlpha ((float) (1.0 - juce::jmax (0.0, edge)))); g.fillAll(); }
        }
        filmingNow = false; ++drawn;
        if (quick) { juce::File o (dir.getChildFile (S::formatted ("q%05d.jpg", f))); o.deleteFile(); juce::FileOutputStream q (o); juce::JPEGImageFormat j; j.setQuality (0.88f); j.writeImageToStream (im, q); continue; }
        const juce::Image::BitmapData d (im, juce::Image::BitmapData::readOnly); size_t k = 0; for (int y = 0; y < H; ++y) { const auto* p = d.getLinePointer (y); for (int x = 0; x < W; ++x, p += d.pixelStride) { row[k++] = p[juce::PixelRGB::indexR]; row[k++] = p[juce::PixelRGB::indexG]; row[k++] = p[juce::PixelRGB::indexB]; } }
        if (std::fwrite (row.data(), 1, row.size(), pipe) != row.size()) { std::cout << "ffmpeg stopped" << std::endl; return 1; } if (f % 120 == 0) std::cout << "  " << f / 60 << " s" << std::endl;
    }
    if (pipe != nullptr && pclose (pipe) == 0) dir.getChildFile ("picture.part.mp4").moveFileTo (dir.getChildFile ("picture.mp4"));
    { const auto file = dir.getChildFile ("sound.wav"); file.deleteFile(); juce::AudioBuffer<float> b (2, (int) out[0].size()); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, out[c].data(), b.getNumSamples()); juce::WavAudioFormat wav; auto os = std::make_unique<juce::FileOutputStream> (file); std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), 48000.0, 2, 32, {}, 0)); if (w != nullptr) { os.release(); w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); } }
    std::cout << (int) drawn << " pictures, " << missed << " things not found" << std::endl; filmClock.stop (0); filmClock.rate (1.0); shell.removeChildComponent (ed.get()); ed.reset(); proc->releaseResources(); pump (50); proc.reset(); return missed == 0 ? 0 : 2;
}
