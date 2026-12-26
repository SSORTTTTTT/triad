#include "LookColours.h"
#include "Settings.h"
#include "SoundPicture.h"
#include "Theme.h"

namespace triad::ui
{
namespace
{
struct State { LookColours now; juce::String text; bool loaded = false; juce::Time seen; };
State& state() { static State s; return s; }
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
void put (const LookColours& l) { state().now = l; bandPalette() = l.bands; stitch::setPageColours (l.page); }
}
void applyDrawing (const TriadSettings& s)
{
    shortSound().store (! s.getTallSound()); soundFall().store (9.0f * std::pow (4.0f, (s.getSoundFall() - 0.5f) * 2.0f)); stitch::hintsOn().store (s.getHints()); FramePacer::allowFast.store (s.getFastPictures());
}
const LookColours& currentLook() { if (! state().loaded) syncLook(); return state().now; }
void applyLook (const LookColours& l, bool save)
{
    auto& s = state(); put (l); s.loaded = true;
    if (save) { juce::SharedResourcePointer<TriadSettings> settings; s.text = l.toText(); settings->setColours (s.text); s.seen = settings->lastChange(); }
    setLines (l, save);
}
void syncLook()
{
    juce::SharedResourcePointer<TriadSettings> settings; auto& s = state(); const auto changed = settings->lastChange();
    if (s.loaded && changed == s.seen) return;
    s.seen = changed; applyDrawing (*settings); const auto text = settings->getColours(); if (s.loaded && text == s.text) return;
    const bool first = ! s.loaded; s.loaded = true; s.text = text; const auto l = text.isEmpty() ? untouched() : LookColours::fromText (text);
    if (first && l.sameColours (s.now)) { put (l); return; }
    put (l); setLines (l, false);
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
    auto l = standardLook(); std::array<juce::Colour, 3> three; stitch::soundPreset (name, three, l.page); l.bands = tenFrom (three); l.name = name; return l;
}
bool saveLookPreset (const juce::String& raw, const LookColours& look)
{
    const auto name = raw.trim(); if (name.isEmpty() || name == "Triad" || juce::File::createLegalFileName (name).isEmpty()) return false;
    if (! isOwnLookPreset (name) && stitch::soundPresetNames().contains (name)) return false;   // (Sound Stitch's stay as they are)
    if (! TriadSettings::themeFolder().createDirectory()) return false;
    auto l = look; l.name = name; return presetFile (name).replaceWithText (l.toText() + "\n");
}
void removeLookPreset (const juce::String& name) { if (isOwnLookPreset (name)) presetFile (name).deleteFile(); }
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
