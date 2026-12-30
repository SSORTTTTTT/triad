#include "LookColours.h"
#include "Settings.h"
#include "SoundPicture.h"
#include "Theme.h"
#include "Stitch/StitchWidgets.h"

namespace triad::ui
{
namespace
{
// All that is changed when another window's colours are put on: kept for each of the three while another's are in use.
struct Clothes { bool made = false; Theme theme; Palette palette; std::array<juce::Colour, 10> bands; stitch::PageColours page {}; int generation = 0; };
struct Wardrobe { LookColours now; juce::String text; bool own = false; Clothes clothes; };
struct State { std::array<Wardrobe, 3> all; bool loaded = false; juce::Time seen; LookOwner asked = homeOwner, worn = LookOwner::triad; Wardrobe& of (LookOwner o) { return all[(size_t) o]; } };
State& state() { static State s; return s; }
juce::String keyOf (LookOwner o) { return o == LookOwner::time ? "Time" : o == LookOwner::split ? "Split" : ""; }
Clothes takeOff() { return { true, themeInUse(), currentPalette, bandPalette(), stitch::pageColours(), themeGeneration }; }
void putOn (const Clothes& c) { themeInUse() = c.theme; currentPalette = c.palette; bandPalette() = c.bands; stitch::setPageColours (c.page); themeGeneration = c.generation; }
// Colours that no window had on yet.
void dress (const LookColours& l)
{
    auto t = themeInUse(); t.name = "Custom"; t[Theme::timeLine] = l.time; t[Theme::volumeLine] = l.volume; themeInUse() = t; currentPalette = paletteFor (t); bandPalette() = l.bands; stitch::setPageColours (l.page); nextGeneration(); if (triad::stitch::enabled()) triad::stitch::applyPalette();
}
void wear (LookOwner asked)
{
    auto& s = state(); s.asked = asked; const auto next = lookWornBy (asked); if (next == s.worn) return;
    s.of (s.worn).clothes = takeOff(); s.worn = next; const auto& c = s.of (next).clothes; if (c.made) putOn (c); else dress (s.of (next).now);
}
// This window's own from now on (they begin as those it had).
void becomeOwn (LookOwner o)
{
    auto& s = state(); auto& mine = s.of (o); if (o == LookOwner::triad || mine.own) return;
    mine.now = s.of (LookOwner::triad).now; mine.own = true; if (s.asked == o) { s.of (s.worn).clothes = takeOff(); mine.clothes = s.of (s.worn).clothes; s.worn = o; }
}
juce::String hex (juce::Colour c) { return c.isTransparent() ? juce::String ("-") : c.toDisplayString (false); }
juce::Colour colourOf (const juce::String& t, juce::Colour otherwise) { return t == "-" ? juce::Colour() : t.length() == 6 && t.containsOnly ("0123456789abcdefABCDEF") ? juce::Colour::fromString ("ff" + t) : otherwise; }
juce::File presetFile (const juce::String& name) { return TriadSettings::themeFolder().getChildFile (juce::File::createLegalFileName (name) + ".triadcolours"); }
// Ten bands from three colours: those first, then the ones of Triad's own ten that are most unlike what is there already.
std::array<juce::Colour, 10> tenFrom (const std::array<juce::Colour, 3>& three)
{
    std::array<juce::Colour, 10> r; std::vector<juce::Colour> left; for (auto c : standardBandColours()) left.push_back (c);
    for (size_t i = 0; i < 3; ++i) r[i] = three[i];
    for (size_t i = 3; i < 10; ++i)
    {
        size_t best = 0; float most = -1.0f;
        for (size_t k = 0; k < left.size(); ++k) { float d = 1000.0f; for (size_t j = 0; j < i; ++j) d = juce::jmin (d, colourDistance (left[k], r[j])); if (d > most) { most = d; best = k; } }
        r[i] = left[best]; left.erase (left.begin() + (std::ptrdiff_t) best);
    }
    return r;
}
// Triad Time's two lines from a preset's three colours, so that a preset is seen in Triad Time as well: the two easiest to tell apart, Time the cooler one.
void linesFrom (const std::array<juce::Colour, 3>& three, LookColours& l)
{
    float most = -1.0f; for (size_t i = 0; i < 3; ++i) for (size_t k = 0; k < i; ++k)
        if (const float v = colourDistance (three[i], three[k]) + 90.0f * juce::jmin (0.4f, three[i].getSaturation(), three[k].getSaturation()); v > most) { most = v; l.time = three[k]; l.volume = three[i]; }
    const auto fromBlue = [] (juce::Colour c) { const float d = std::abs (c.getHue() - 0.58f); return juce::jmin (d, 1.0f - d); }; if (fromBlue (l.volume) < fromBlue (l.time)) std::swap (l.time, l.volume);
}
// The lines of Triad Time are part of the theme (0.25.0): one place for them.
void setLines (const LookColours& l, bool save)
{
    auto t = currentTheme();
    if (t[Theme::timeLine] != l.time || t[Theme::volumeLine] != l.volume) { t.name = "Custom"; t[Theme::timeLine] = l.time; t[Theme::volumeLine] = l.volume; }
    applyTheme (t, save);   // (tells every window)
}
}
juce::String LookColours::roleName (int i)
{
    static const char* const names[] { "Background", "Panels", "Knobs", "Displays", "Grid lines", "Text", "Accent", "Time line", "Volume line" };
    return names[juce::jlimit (0, numRoles - 1, i)];
}
juce::String LookColours::toText() const
{
    juce::StringArray b, p; for (auto c : bands) b.add (hex (c)); for (auto c : page) p.add (hex (c));
    return "name=" + name + ";bands=" + b.joinIntoString (",") + ";page=" + p.joinIntoString (",") + ";time=" + hex (time) + ";volume=" + hex (volume);
}
LookColours LookColours::fromText (const juce::String& text)
{
    auto l = standardLook();
    for (const auto& part : juce::StringArray::fromTokens (text, ";\n", ""))
    {
        const auto key = part.upToFirstOccurrenceOf ("=", false, false).trim(), value = part.fromFirstOccurrenceOf ("=", false, false).trim(); const auto list = juce::StringArray::fromTokens (value, ",", "");
        if (key == "name") l.name = value;
        if (key == "bands") for (int i = 0; i < 10 && i < list.size(); ++i) if (const auto c = colourOf (list[i].trim(), l.bands[(size_t) i]); ! c.isTransparent()) l.bands[(size_t) i] = c;
        if (key == "page") for (int i = 0; i < 7 && i < list.size(); ++i) if (const auto c = colourOf (list[i].trim(), l.page[(size_t) i]); ! c.isTransparent() || i == 6) l.page[(size_t) i] = c;
        if (key == "time") if (const auto c = colourOf (value, l.time); ! c.isTransparent()) l.time = c;
        if (key == "volume") if (const auto c = colourOf (value, l.volume); ! c.isTransparent()) l.volume = c;
    }
    return l;
}
LookColours standardLook()
{
    LookColours l; l.page = stitch::standardPageColours(); l.time = defaultTheme()[Theme::timeLine]; l.volume = defaultTheme()[Theme::volumeLine]; l.name = "Triad"; return l;
}
namespace
{
// Nothing changed here yet: the page as Sound Stitch has it, the bands' own colours, the lines as chosen in 0.25.
LookColours untouched()
{
    auto l = standardLook(); l.page = stitch::sharedPageColours(); l.time = currentTheme()[Theme::timeLine]; l.volume = currentTheme()[Theme::volumeLine]; if (! l.sameColours (standardLook())) l.name = "Custom"; return l;
}
void put (const LookColours& l) { state().of (state().worn).now = l; bandPalette() = l.bands; stitch::setPageColours (l.page); }
}
void applyDrawing (const TriadSettings& s)
{
    shortSound().store (! s.getTallSound()); soundFall().store (9.0f * std::pow (4.0f, (s.getSoundFall() - 0.5f) * 2.0f)); stitch::hintsOn().store (s.getHints()); stitch::framesOn().store (s.getSelectionFrame()); stitch::bandCornersOn().store (s.getBandCorners()); FramePacer::allowFast.store (s.getFastPictures());
}
LookScope::LookScope (LookOwner o) : before (state().asked) { wear (o); }
LookScope::LookScope (const juce::Component& c) : before (state().asked) { for (const auto* p = &c; p != nullptr; p = p->getParentComponent()) if (const auto* v = p->getProperties().getVarPointer ("lookOwner")) { wear ((LookOwner) juce::jlimit (0, 2, (int) *v)); return; } }
LookScope::~LookScope() { wear (before); }
void wearLook (juce::Component& window, LookOwner o)
{
    // Not a picture of the window: only where its drawing begins and ends.
    struct Drawing final : juce::CachedComponentImage
    {
        Drawing (juce::Component& c, LookOwner w) : component (c), whose (w) {}
        void paint (juce::Graphics& g) override { const LookScope scope (whose); component.paintEntireComponent (g, false); }
        bool invalidateAll() override { return true; }
        bool invalidate (const juce::Rectangle<int>&) override { return true; }
        void releaseResources() override {}
        juce::Component& component; const LookOwner whose;
    };
    window.getProperties().set ("lookOwner", (int) o); if (o != homeOwner) window.setCachedComponentImage (new Drawing (window, o));
}
struct TryLook::Before { Clothes clothes; };
TryLook::TryLook (const LookColours& l) : before (new Before { takeOff() }) { dress (l); }
TryLook::~TryLook() { putOn (before->clothes); if (triad::stitch::enabled()) triad::stitch::applyPalette(); }
LookOwner lookWornBy (LookOwner o) { return o != LookOwner::triad && state().of (o).own ? o : LookOwner::triad; }
LookOwner whoseLook() { return state().worn; }
bool hasOwnLook (LookOwner o) { if (! state().loaded) syncLook(); return o == LookOwner::triad || state().of (o).own; }
const LookColours& currentLook() { if (! state().loaded) syncLook(); return state().of (state().worn).now; }
void applyLook (const LookColours& l, bool save)
{
    if (! state().loaded) syncLook(); auto& s = state(); const auto o = s.asked; becomeOwn (o); put (l);
    if (save) { juce::SharedResourcePointer<TriadSettings> settings; s.of (o).text = l.toText(); settings->setColours (s.of (o).text, keyOf (o)); s.seen = settings->lastChange(); }
    setLines (l, save && o == LookOwner::triad);
}
void shareLook (LookOwner o)
{
    auto& s = state(); auto& mine = s.of (o); if (o == LookOwner::triad || ! hasOwnLook (o)) return;
    juce::SharedResourcePointer<TriadSettings> settings; if (settings->getColours (keyOf (o)).isNotEmpty()) { settings->setColours ({}, keyOf (o)); s.seen = settings->lastChange(); }
    mine.own = false; mine.text = {}; if (s.worn == o) { const auto& c = s.of (LookOwner::triad).clothes; s.worn = LookOwner::triad; if (c.made) putOn (c); else dress (s.of (LookOwner::triad).now); }
    const LookScope scope (o); tellWindows (LookOwner::triad);
}
void syncLook (bool evenSo)
{
    juce::SharedResourcePointer<TriadSettings> settings; auto& s = state(); const auto changed = settings->lastChange();
    if (s.loaded && changed == s.seen && ! evenSo) return;
    const bool first = ! s.loaded; s.seen = changed; s.loaded = true; applyDrawing (*settings);
    for (const auto o : { LookOwner::triad, LookOwner::time, LookOwner::split })
    {
        const auto text = settings->getColours (keyOf (o)); auto& it = s.of (o); if (text == it.text && ! (first && o == LookOwner::triad)) continue;
        if (o != LookOwner::triad && text.isEmpty()) { shareLook (o); continue; }
        const LookScope scope (o); becomeOwn (o); it.text = text; const auto l = text.isEmpty() ? untouched() : LookColours::fromText (text); const bool same = first && l.sameColours (it.now); put (l); if (! same) setLines (l, false);
    }
}
juce::StringArray lookPresetNames()
{
    juce::StringArray names { "Triad" }; for (const auto& n : stitch::soundPresetNames()) if (n != "Sound Blend") names.addIfNotAlreadyThere (n);
    juce::StringArray own; for (const auto& f : TriadSettings::themeFolder().findChildFiles (juce::File::findFiles, false, "*.triadcolours")) own.add (f.getFileNameWithoutExtension());
    own.sortNatural(); for (const auto& n : own) names.addIfNotAlreadyThere (n); return names;
}
bool isOwnLookPreset (const juce::String& name) { return presetFile (name).existsAsFile(); }
LookColours lookPreset (const juce::String& name)
{
    if (name == "Triad") return standardLook();
    if (isOwnLookPreset (name)) { auto l = LookColours::fromText (presetFile (name).loadFileAsString()); l.name = name; return l; }
    auto l = standardLook(); std::array<juce::Colour, 3> three; stitch::soundPreset (name, three, l.page); l.bands = tenFrom (three); l.name = name;
    if (l.page[6].isTransparent()) l.page[6] = three[2];   // (as in Sound Stitch: what is chosen is in the third)
    linesFrom (three, l); return l;
}
bool saveLookPreset (const juce::String& raw, const LookColours& look)
{
    const auto name = raw.trim(); if (name.isEmpty() || name == "Triad" || juce::File::createLegalFileName (name).isEmpty()) return false;
    if (! isOwnLookPreset (name) && stitch::soundPresetNames().contains (name)) return false;   // (Sound Stitch's stay as they are)
    if (! TriadSettings::themeFolder().createDirectory()) return false;
    auto l = look; l.name = name; return presetFile (name).replaceWithText (l.toText() + "\n");
}
void removeLookPreset (const juce::String& name) { if (! isOwnLookPreset (name)) return; const auto f = presetFile (name); if (! f.moveToTrash()) f.deleteFile(); }
juce::String renameLookPreset (const juce::String& from, const juce::String& raw)
{
    const auto wanted = juce::File::createLegalFileName (raw.trim()).trim(); if (! isOwnLookPreset (from) || wanted.isEmpty() || wanted == from) return from;
    const auto file = presetFile (from); auto to = wanted; const auto taken = [&] (const juce::String& n) { if (n.equalsIgnoreCase (from)) return false; for (const auto& k : lookPresetNames()) if (k.equalsIgnoreCase (n)) return true; return stitch::soundPresetNames().contains (n, true) || presetFile (n).exists(); }; for (int i = 2; taken (to); ++i) to = wanted + " " + juce::String (i);
    // (By way of a third name: "blue" and "Blue" are the same file on a Mac, and moving a file onto itself would take it away.)
    const auto between = file.getSiblingFile ("." + juce::Uuid().toString() + ".renaming"); if (! file.moveFileTo (between)) return from; if (! between.moveFileTo (presetFile (to))) { between.moveFileTo (file); return from; }
    for (const auto o : { LookOwner::triad, LookOwner::time, LookOwner::split }) { if (o != LookOwner::triad && ! hasOwnLook (o)) continue; const LookScope scope (o); auto l = currentLook(); if (l.name == from) { l.name = to; applyLook (l, true); } }
    return to;
}
LookColours randomLook (const LookColours& from, bool bands, juce::Random& r)
{
    auto l = from; l.name = "Custom";
    if (! bands) { l.page = stitch::randomPageColours (r); const float h = r.nextFloat(); l.time = juce::Colour::fromHSV (h, 0.5f, 0.95f, 1.0f); l.volume = juce::Colour::fromHSV (std::fmod (h + 0.35f + 0.3f * r.nextFloat(), 1.0f), 0.55f, 0.95f, 1.0f); return l; }
    // A few are made: the one whose bands are easiest to tell from each other is taken.
    LookColours best = l; float most = -1.0f;
    for (int tries = 0; tries < 14; ++tries)
    {
        // Round the wheel in steps that never land close to the one before, each a little different in strength.
        const float start = r.nextFloat(), strength = 0.38f + 0.3f * r.nextFloat(); static constexpr int order[] { 0, 4, 7, 2, 9, 5, 1, 6, 3, 8 }; const bool other = r.nextBool();
        for (int i = 0; i < 10; ++i) { float h = start + (other ? (float) order[i] / 10.0f : 0.618034f * (float) i) + 0.02f * (r.nextFloat() - 0.5f); h -= std::floor (h); l.bands[(size_t) i] = juce::Colour::fromHSV (h, juce::jlimit (0.3f, 0.85f, strength + 0.16f * (r.nextFloat() - 0.5f)), 0.82f + 0.13f * r.nextFloat(), 1.0f); }
        const auto now = legibleLook (l, true); float least = 1000.0f; for (size_t i = 0; i < 10; ++i) for (size_t k = 0; k < i; ++k) least = juce::jmin (least, colourDistance (now.bands[i], now.bands[k]));
        if (least > most) { most = least; best = now; }
    }
    best.name = "Custom"; return best;
}
LookColours legibleLook (const LookColours& from, bool bands)
{
    auto l = from; std::vector<juce::Colour> all (l.bands.begin(), l.bands.end()); stitch::makeLegible (all, l.page, bands, ! bands); if (bands) std::copy (all.begin(), all.end(), l.bands.begin()); if (! l.sameColours (from)) l.name = "Custom"; return l;
}
}
