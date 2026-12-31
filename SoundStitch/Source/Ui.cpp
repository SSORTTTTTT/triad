#include "Ui.h"
#include "Hints.h"
#include "NightIcons.h"
#include "BinaryData.h"

namespace ss::ui
{
// ---- Fonts ---------------------------------------------------------------------------------------------------------------
namespace
{
juce::Typeface::Ptr face (const void* data, int size)
{
    return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
}
const juce::Typeface::Ptr& boldFace()   { static auto f = face (BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize); return f; }
const juce::Typeface::Ptr& mediumFace() { static auto f = face (BinaryData::FiraSansMedium_ttf, BinaryData::FiraSansMedium_ttfSize); return f; }
const juce::Typeface::Ptr& regularFace(){ static auto f = face (BinaryData::FiraSansRegular_ttf, BinaryData::FiraSansRegular_ttfSize); return f; }
const juce::Typeface::Ptr& monoFace()   { static auto f = face (BinaryData::AnonymousProRegular_ttf, BinaryData::AnonymousProRegular_ttfSize); return f; }
const juce::Typeface::Ptr& monoBold()   { static auto f = face (BinaryData::AnonymousProBold_ttf, BinaryData::AnonymousProBold_ttfSize); return f; }
const juce::Typeface::Ptr& iLight()     { static auto f = face (BinaryData::InterLight_otf, BinaryData::InterLight_otfSize); return f; }
const juce::Typeface::Ptr& iRegular()   { static auto f = face (BinaryData::InterRegular_otf, BinaryData::InterRegular_otfSize); return f; }
const juce::Typeface::Ptr& iMedium()    { static auto f = face (BinaryData::InterMedium_otf, BinaryData::InterMedium_otfSize); return f; }
const juce::Typeface::Ptr& iSemi()      { static auto f = face (BinaryData::InterSemiBold_otf, BinaryData::InterSemiBold_otfSize); return f; }
const juce::Typeface::Ptr& pLight()     { static auto f = face (BinaryData::PoppinsLight_ttf, BinaryData::PoppinsLight_ttfSize); return f; }
const juce::Typeface::Ptr& pRegular()   { static auto f = face (BinaryData::PoppinsRegular_ttf, BinaryData::PoppinsRegular_ttfSize); return f; }
const juce::Typeface::Ptr& pMedium()    { static auto f = face (BinaryData::PoppinsMedium_ttf, BinaryData::PoppinsMedium_ttfSize); return f; }
std::array<juce::Typeface::Ptr, 3> tried; float triedSize = 1.0f;     // (tests: another font in place of Inter)
juce::Font f (const juce::Typeface::Ptr& t, float h) { for (int i = 0; i < 3; ++i) if (tried[(size_t) i] != nullptr && t == (i == 0 ? iLight() : i == 1 ? iRegular() : iMedium())) return juce::Font (juce::FontOptions (tried[(size_t) i]).withHeight (h * triedSize)); return juce::Font (juce::FontOptions (t).withHeight (h)); }
}
void tryFontForTests (const juce::File& light, const juce::File& regular, const juce::File& medium, float size) { int i = 0; for (auto* q : { &light, &regular, &medium }) { juce::MemoryBlock m; tried[(size_t) i++] = q->existsAsFile() && q->loadFileAsData (m) ? juce::Typeface::createSystemTypefaceFor (m.getData(), m.getSize()) : nullptr; } triedSize = size; }
// Classic: Fira Sans (headings narrowed) and Anonymous Pro. Graphite and Porcelain: Inter. Halo: Poppins.
juce::Font heading (float h)
{
    switch (lookId())
    {
        case 1: case 4: return f (iLight(), h * 0.86f);
        case 2:  return f (pRegular(), h * 0.8f);
        case 3:  return f (iMedium(), h * 0.82f);
        default: return juce::Font (juce::FontOptions (boldFace()).withHeight (h).withHorizontalScale (0.86f));
    }
}
juce::Font body (float h, bool medium)
{
    switch (lookId())
    {
        case 1: case 3: case 4: return f (medium ? iMedium() : iRegular(), h * 0.92f);
        case 2:         return f (medium ? pMedium() : pRegular(), h * 0.9f);
        default:        return f (medium ? mediumFace() : regularFace(), h);
    }
}
juce::Font mono (float h, bool bold)
{
    switch (lookId())
    {
        case 1: case 3: case 4: return f (bold ? iMedium() : iRegular(), h * 0.9f);
        case 2:         return f (bold ? pMedium() : pRegular(), h * 0.88f);
        default:        return f (bold ? monoBold() : monoFace(), h);
    }
}
juce::Font light (float h)
{
    switch (lookId())
    {
        case 1: case 3: case 4: return f (iLight(), h);
        case 2:         return f (pLight(), h);
        default:        return f (regularFace(), h);
    }
}

// ---- Looks -----------------------------------------------------------------------------------------------------------
namespace
{
int& lookRef() { static int l = -1; return l; }
const LookSpec* specs()
{
    static const LookSpec s[] {
        { "Classic" },
        { "Graphite", juce::Colour (0xff0e0e0f), juce::Colour (0xff171718), juce::Colour (0xff1f1f21), juce::Colour (0xff222224), juce::Colour (0xff0b0b0c),
          juce::Colour (0xff2b2b2e), juce::Colour (0xffeeeeec), juce::Colour (0xff8b8c90), juce::Colour (0xff0e0e0f), 20.0f, true, true, false, 0.22f },
        { "Halo", juce::Colour (0xff06080c), juce::Colour (0xff0d1118), juce::Colour (0xff131924), juce::Colour (0xff171d28), juce::Colour (0xff05070b),
          juce::Colour (0xff222a37), juce::Colour (0xffe8eef7), juce::Colour (0xff7e8899), juce::Colour (0xff06080c), 18.0f, true, true, false, 1.0f },
        { "Porcelain", juce::Colour (0xffd3d5d9), juce::Colour (0xffe9eaed), juce::Colour (0xfff5f6f7), juce::Colour (0xfff7f7f8), juce::Colour (0xfff4f5f6),
          juce::Colour (0xffc8cad0), juce::Colour (0xff1b1c1f), juce::Colour (0xff6a6d74), juce::Colour (0xffffffff), 18.0f, false, false, true, 1.0f },
        // Studio (V5's own): Graphite's rounded pills, particles and type, lit by each sound's colour like Halo
        { "Studio", juce::Colour (0xff090a0d), juce::Colour (0xff111318), juce::Colour (0xff181b22), juce::Colour (0xff1a1e26), juce::Colour (0xff07080b),
          juce::Colour (0xff252a33), juce::Colour (0xffedeef1), juce::Colour (0xff868c97), juce::Colour (0xff090a0d), 20.0f, true, true, false, 0.8f },
    };
    return s;
}
}
int lookId()
{
    auto& l = lookRef();
    if (l < 0) l = juce::jlimit (0, 4, prefs().getIntValue ("look", 4));   // Studio unless chosen otherwise
    return l;
}
void setLook (int i)
{
    lookRef() = juce::jlimit (0, 4, i);
    prefs().setValue ("look", lookRef());
    prefs().saveIfNeeded();
}
juce::StringArray lookNames() { return { "Classic", "Graphite", "Halo", "Porcelain", "Studio" }; }
bool colourLight() { return lookId() == 2 || lookId() == 4; }   // panels, knobs and the room lit by the sounds' colours
bool whitePills()  { return lookId() == 1 || lookId() == 4; }   // selected switches as white pills
bool& nightMode() { static bool n = true; return n; }   // the black theme: the design picked in the mockups (V10)
bool& nightOldWidgetsForMockups() { static bool b = false; return b; }
bool night() { return nightMode() && lookId() == 4 && ! nightOldWidgetsForMockups(); }
const LookSpec& look()
{
    if (nightMode() && lookId() == 4)
    {
        // the black theme (mockups first): one deep black, cards barely lifted, no outlines; the sounds' light does the separating
        static LookSpec night; static NightColours from; const auto& n = nightColours();
        if (night.name.isEmpty() || ! (from == n))
        {
            const auto std_ = standardNight(); from = n; night = specs()[4]; night.name = "Night"; const auto was = [&] (int r) { return n[r] == std_[r]; };
            night.page = n[NightColours::background]; night.card = was (NightColours::background) ? juce::Colour (0xff070709) : night.page.interpolatedWith (n[NightColours::text], 0.008f); night.cardTop = was (NightColours::background) ? juce::Colour (0xff0a0b0e) : night.page.interpolatedWith (n[NightColours::text], 0.02f);
            night.field = was (NightColours::background) && was (NightColours::displays) ? juce::Colour (0xff040405) : n[NightColours::displays].interpolatedWith (night.page, 0.5f); night.line = juce::Colours::transparentBlack; night.ink = night.page;
            if (! was (NightColours::knobs)) night.control = n[NightColours::knobs];
            if (! was (NightColours::text)) { night.text = n[NightColours::text]; night.dim = n[NightColours::text].interpolatedWith (night.page, 0.46f); }
        }
        return night;
    }
    return specs()[lookId()];
}
juce::Colour lookColour (juce::Colour c)
{
    const auto& l = look();
    if (lookId() == 0) return c;
    // the built-in accent (the stock orange) becomes the third colour chosen in Colors & settings
    if (c == juce::Colour (0xffe8b15c)) c = soundColours().c;
    if (l.light) return c.withMultipliedSaturation (1.25f).withMultipliedBrightness (0.62f);
    return juce::Colour (0xfff2f2f0).interpolatedWith (c, l.tint);
}
juce::String lookText (const juce::String& s)
{
    if (lookId() == 0 || s.isEmpty() || s != s.toUpperCase()) return s;
    juce::StringArray w; w.addTokens (s, " ", "");
    for (int i = 0; i < w.size(); ++i)
    {
        const auto& t = w[i];
        static const juce::StringArray keep { "FX", "HQ", "DB", "ADSR", "AM", "XF", "LFO", "EQ", "MS", "ST", "OK", "DAW", "WAV", "AU", "VST3" };
        if (t.length() == 1 || keep.contains (t) || t.containsAnyOf ("0123456789()<>/")) continue;
        w.set (i, i == 0 ? t.substring (0, 1) + t.substring (1).toLowerCase() : t.toLowerCase());
    }
    return w.joinIntoString (" ");
}
namespace
{
// RGB hue (degrees) <-> red-yellow-blue hue: red 0, orange 60, yellow 120, green 180, blue 240, purple 300
constexpr float rgbH[] { 0, 30, 60, 120, 180, 240, 280, 330, 360 };
constexpr float rybH[] { 0, 60, 120, 180, 215, 240, 285, 330, 360 };
float mapHue (float h, const float* from, const float* to)
{
    h = std::fmod (h + 360.0f, 360.0f);
    for (int i = 0; i < 8; ++i)
        if (h <= from[i + 1]) return to[i] + (h - from[i]) / (from[i + 1] - from[i]) * (to[i + 1] - to[i]);
    return h;
}
}
void backlight (juce::Graphics& g, juce::Component& parent)
{
    if (night())
    {
        if (nightMode()) return;   // V11: nothing is lit from behind; only the words and icons themselves light up
        for (auto* ch : parent.getChildren())
        {
            if (! ch->isVisible()) continue;
            const auto b = ch->getBounds().toFloat();
            if (auto* sg = dynamic_cast<Segmented*> (ch))
            {
                const auto seg = sg->nightSegment (sg->getSelected()).translated (b.getX(), b.getY());
                if (! seg.isEmpty()) drawGlow (g, seg.getCentre(), juce::jmax (46.0f, seg.getWidth() * 0.62f), lookColour (sg->colour), 0.22f);
            }
            else if (auto* fb = dynamic_cast<FlatButton*> (ch))
            {
                if (! fb->bare && fb->icon == FlatButton::noIcon && (fb->glowPill || fb->lit || fb->tinted))
                    drawGlow (g, b.getCentre(), juce::jmax (40.0f, b.getWidth() * 0.62f), lookColour (fb->litColour), 0.2f);
            }
            else if (auto* nb = dynamic_cast<NightButton*> (ch))
            {
                const auto C = lookColour (soundColours().c);
                if (nb->selected) drawGlow (g, b.getCentre(), juce::jmax (70.0f, b.getWidth() * 0.62f), C, 0.2f);
                else if (nb->lit) drawGlow (g, b.getCentre(), b.getWidth() * 0.75f, C, 0.28f);
            }
        }
        return;
    }
    // the looks: a soft light behind each button, switch and box (stronger behind a lit one, in its colour)
    if (lookId() == 0 || look().light) return;
    for (auto* ch : parent.getChildren())
    {
        if (! ch->isVisible() || ch->getWidth() < 8) continue;
        juce::Colour col = juce::Colours::white;
        float a = 0.05f;
        if (auto* fb = dynamic_cast<FlatButton*> (ch))
        {
            if (fb->lit) { col = lookColour (fb->litColour); a = 0.3f; }
            else if (fb->tinted) { col = lookColour (fb->litColour); a = 0.14f; }
            else if (fb->dashed || fb->bare) continue;   // (bare icons: no light box behind them)
        }
        else if (auto* pb = dynamic_cast<PolarityButton*> (ch)) { if (pb->flipped) { col = lookColour (pb->litColour); a = 0.24f; } }
        else if (auto* sg = dynamic_cast<Segmented*> (ch)) { col = whitePills() ? juce::Colours::white : lookColour (sg->colour); a = 0.06f; }
        else if (dynamic_cast<juce::ComboBox*> (ch) == nullptr) continue;
        const auto b = ch->getBounds().toFloat();
        for (int i = 1; i <= 5; ++i)
        {
            g.setColour (col.withAlpha (a / (float) (i + 1)));
            g.fillRoundedRectangle (b.expanded ((float) i * 2.2f).translated (0.0f, 1.0f), juce::jmin (12.0f, b.getHeight() * 0.5f) + (float) i * 2.2f);
        }
    }
}
juce::Colour paintMix (juce::Colour a, juce::Colour b, float t)
{
    t = juce::jlimit (0.0f, 1.0f, t);
    if (t <= 0.0f) return a;
    if (t >= 1.0f) return b;
    const float ha = mapHue (a.getHue() * 360.0f, rgbH, rybH), hb = mapHue (b.getHue() * 360.0f, rgbH, rybH);
    float d = hb - ha;
    if (d > 180.0f) d -= 360.0f;
    if (d < -180.0f) d += 360.0f;
    const float h = mapHue (ha + d * t, rybH, rgbH) / 360.0f;
    // in the middle the mix stays vivid (paint does not go grey): keep the saturation up, brightness in between
    const float sat = juce::jmax (a.getSaturation() + (b.getSaturation() - a.getSaturation()) * t, 0.9f * juce::jmax (a.getSaturation(), b.getSaturation()));
    const float bri = a.getBrightness() + (b.getBrightness() - a.getBrightness()) * t;
    return juce::Colour::fromHSV (std::fmod (h + 1.0f, 1.0f), juce::jlimit (0.0f, 1.0f, sat), juce::jlimit (0.0f, 1.0f, bri), 1.0f);
}
void relayoutAll (juce::Component& c)
{
    c.resized();
    c.repaint();
    for (auto* ch : c.getChildren()) relayoutAll (*ch);
}
void drawGlow (juce::Graphics& g, juce::Point<float> c, float radius, juce::Colour col, float alpha)
{
    juce::ColourGradient gr (col.withAlpha (alpha), c.x, c.y, col.withAlpha (0.0f), c.x + radius, c.y, true);
    g.setGradientFill (gr);
    g.fillEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f);
}

// ---- Colours -------------------------------------------------------------------------------------------------------------
juce::PropertiesFile& prefs()
{
    static std::unique_ptr<juce::PropertiesFile> file = []
    {
        juce::PropertiesFile::Options o;
        o.applicationName = "SoundStitch";
        o.folderName = "Sound Stitch";
        o.filenameSuffix = "settings";
        o.osxLibrarySubFolder = "Application Support";
        o.storageFormat = juce::PropertiesFile::storeAsXML;
        return std::make_unique<juce::PropertiesFile> (o);
    }();
    return *file;
}
namespace
{
juce::String coloursToText (const SoundColours& c)
{
    return "#" + c.a.toDisplayString (false) + ",#" + c.b.toDisplayString (false) + ",#" + c.c.toDisplayString (false);
}
SoundColours coloursFromText (const juce::String& t, SoundColours fallback = {})
{
    juce::StringArray parts;
    parts.addTokens (t, ",", "");
    if (parts.size() != 3) return fallback;
    auto parse = [] (juce::String s) { return juce::Colour::fromString ("ff" + s.trim().removeCharacters ("#")); };
    return { parse (parts[0]), parse (parts[1]), parse (parts[2]) };
}
const std::vector<std::pair<juce::String, SoundColours>>& builtIn()
{
    static const std::vector<std::pair<juce::String, SoundColours>> list {
        { "Sound Blend", { juce::Colour (0xffe4574e), juce::Colour (0xff5fb3d9), juce::Colour (0xffb466e0) } },     // the standard: red, blue, purple (27 December; green, teal, gold until then)
        { "Neon",        { juce::Colour (0xff7ff05a), juce::Colour (0xff5ab8f0), juce::Colour (0xfff05ad0) } },
        { "Ice",         { juce::Colour (0xffa8e6f0), juce::Colour (0xff6aa8e8), juce::Colour (0xffe7eae5) } },
        { "Ember",       { juce::Colour (0xfff0c35a), juce::Colour (0xffe8836a), juce::Colour (0xffe85a5a) } } };
    return list;
}
}
SoundColours& soundColours()
{
    static SoundColours c = [] { const auto saved = prefs().getValue ("colours"); return coloursFromText (saved.equalsIgnoreCase ("#9BD85C,#67C6B8,#E8B15C") ? juce::String() : saved, builtIn()[0].second); }();     // (the old standard, never changed: the new one)
    return c;
}
juce::StringArray colourPresetNames()
{
    juce::StringArray names;
    for (const auto& b : builtIn()) names.add (b.first);
    juce::StringArray saved;
    saved.addTokens (prefs().getValue ("colourPresets"), "\n", "");
    saved.removeEmptyStrings();
    names.addArray (saved);
    return names;
}
SoundColours colourPreset (const juce::String& name)
{
    for (const auto& b : builtIn()) if (b.first == name) return b.second;
    return coloursFromText (prefs().getValue ("colourPreset:" + name), soundColours());
}
namespace { NightColours nightFromText (const juce::String&); juce::String nightToText (const NightColours&); }
NightColours nightPreset (const juce::String& name) { return nightFromText (prefs().getValue ("colourPresetNight:" + name)); }
juce::String currentColourPreset() { return prefs().getValue ("colourPresetName", "Sound Blend"); }
void applyColours (const SoundColours& c, const juce::String& name)
{
    soundColours() = c;
    prefs().setValue ("colours", coloursToText (c));
    prefs().setValue ("colourPresetName", name);
    prefs().saveIfNeeded();
}
bool saveColourPreset (const juce::String& rawName)
{
    const auto name = rawName.trim().removeCharacters ("\n");
    if (name.isEmpty()) return false;
    for (const auto& b : builtIn()) if (b.first == name) return false;   // built-ins stay as they are
    juce::StringArray saved;
    saved.addTokens (prefs().getValue ("colourPresets"), "\n", "");
    saved.removeEmptyStrings();
    saved.addIfNotAlreadyThere (name);
    prefs().setValue ("colourPresets", saved.joinIntoString ("\n"));
    prefs().setValue ("colourPreset:" + name, coloursToText (soundColours()));
    if (nightColours() == standardNight()) prefs().removeValue ("colourPresetNight:" + name); else prefs().setValue ("colourPresetNight:" + name, nightToText (nightColours()));
    prefs().setValue ("colourPresetName", name);
    prefs().saveIfNeeded();
    return true;
}
bool deleteColourPreset (const juce::String& name)
{
    juce::StringArray saved;
    saved.addTokens (prefs().getValue ("colourPresets"), "\n", "");
    if (! saved.contains (name)) return false;
    saved.removeString (name);
    prefs().setValue ("colourPresets", saved.joinIntoString ("\n"));
    prefs().removeValue ("colourPreset:" + name); prefs().removeValue ("colourPresetNight:" + name);
    prefs().saveIfNeeded();
    return true;
}

// ---- everything that is not a sound ----
const char* nightRoleName (int r) { static const char* n[] { "Background", "Panels and menus", "Knobs and sliders", "Displays", "Grid lines", "Text", "Accent" }; return n[juce::jlimit (0, (int) NightColours::count - 1, r)]; }
NightColours standardNight() { return { { juce::Colour (0xff050506), juce::Colour (0xff131318), juce::Colour (0xff1a1e26), juce::Colour (0xff08080a), juce::Colours::white, juce::Colours::white, juce::Colours::transparentBlack } }; }
namespace
{
juce::String nightToText (const NightColours& n) { juce::StringArray a; for (auto& c : n.c) a.add (c.isTransparent() ? "-" : c.toDisplayString (false)); return a.joinIntoString (","); }
NightColours nightFromText (const juce::String& t) { auto n = standardNight(); juce::StringArray a; a.addTokens (t, ",", ""); if (a.size() == NightColours::count) for (int i = 0; i < a.size(); ++i) { const auto s = a[i].trim(); if (s == "-") { if (i == NightColours::accent) n[i] = juce::Colours::transparentBlack; } else if (s.length() == 6) n[i] = juce::Colour::fromString ("ff" + s); } return n; }
}
NightColours& nightColours() { static NightColours n = nightFromText (prefs().getValue ("nightColours")); return n; }
void applyNight (const NightColours& n, bool save) { nightColours() = n; if (save) { if (n == standardNight()) prefs().removeValue ("nightColours"); else prefs().setValue ("nightColours", nightToText (n)); prefs().saveIfNeeded(); } }
juce::Colour paper()   { return nightMode() ? nightColours()[NightColours::text] : juce::Colours::white; }
juce::Colour gridInk() { return nightMode() ? nightColours()[NightColours::gridLines] : juce::Colours::white; }
juce::Colour accent()  { const auto a = nightColours()[NightColours::accent]; return ! nightMode() || a.isTransparent() ? soundColours().c : a; }
juce::Colour display() { return nightColours()[NightColours::displays]; }
juce::Colour slab (float up) { const auto n = nightColours(); if (n[NightColours::panels] == standardNight()[NightColours::panels]) return juce::Colour (0xff0b0b0e).interpolatedWith (juce::Colour (0xff1a1a20), up); return n[NightColours::background].interpolatedWith (n[NightColours::panels], 0.55f).interpolatedWith (n[NightColours::panels].interpolatedWith (n[NightColours::text], 0.05f), up); }
juce::Colour menuBack() { return nightColours()[NightColours::panels]; }
float contrastOf (juce::Colour a, juce::Colour b)
{
    const auto lum = [] (juce::Colour c) { const auto f = [] (float v) { return v <= 0.04045f ? v / 12.92f : std::pow ((v + 0.055f) / 1.055f, 2.4f); }; return 0.2126f * f (c.getFloatRed()) + 0.7152f * f (c.getFloatGreen()) + 0.0722f * f (c.getFloatBlue()); };
    const float x = lum (a), y = lum (b); return (juce::jmax (x, y) + 0.05f) / (juce::jmin (x, y) + 0.05f);
}
namespace
{
// the same colour, brighter (or, on a light page, darker) until it stands out enough from everything behind it
juce::Colour standOut (juce::Colour c, std::initializer_list<juce::Colour> behind, float needed)
{
    const auto worst = [&] (juce::Colour x) { float w = 99.0f; for (auto b : behind) w = juce::jmin (w, contrastOf (x, b)); return w; };
    if (worst (c) >= needed) return c; float h, s, v; c.getHSB (h, s, v); auto best = c;
    const bool up = worst (juce::Colours::white) >= worst (juce::Colours::black);
    for (int i = 0; i < 60 && worst (best) < needed; ++i) { if (up) { if (v < 1.0f) v = juce::jmin (1.0f, v + 0.04f); else s = juce::jmax (0.0f, s - 0.04f); } else v = juce::jmax (0.0f, v - 0.04f); best = juce::Colour::fromHSV (h, s, v, 1.0f); }
    return best;
}
float hueGap (juce::Colour a, juce::Colour b) { const float d = std::abs (a.getHue() - b.getHue()); return juce::jmin (d, 1.0f - d); }
float apart (juce::Colour a, juce::Colour b) { const float sat = juce::jmin (a.getSaturation(), b.getSaturation()); return hueGap (a, b) * 2.0f * sat + 0.5f * std::abs (a.getSaturation() - b.getSaturation()) + 0.4f * std::abs (a.getBrightness() - b.getBrightness()); }
}
void makeLegible (SoundColours& s, NightColours& n, bool sounds, bool rest)
{
    using N = NightColours; const auto std_ = standardNight();
    if (rest)
    {
        n[N::text] = standOut (n[N::text], { n[N::background], n[N::panels], n[N::displays] }, 7.0f);
        n[N::gridLines] = standOut (n[N::gridLines], { n[N::background], n[N::displays] }, 5.0f);          // (drawn faintly, so the full colour has to be far away)
        if (! n[N::accent].isTransparent()) n[N::accent] = standOut (n[N::accent], { n[N::background], n[N::panels] }, 4.0f);
        // a panel, a knob: just visible against the page, and the word on it still easy to read
        for (int r : { (int) N::panels, (int) N::knobs }) { const float want = r == N::knobs ? 1.16f : 1.07f; const auto to = n[N::text]; for (int i = 0; i < 40 && contrastOf (n[r], n[N::background]) < want; ++i) n[r] = n[r].interpolatedWith (to, 0.02f); }
        juce::ignoreUnused (std_);
    }
    if (sounds)
    {
        juce::Colour* c[] { &s.a, &s.b, &s.c }; for (auto* x : c) *x = standOut (*x, { n[N::background], n[N::displays], n[N::panels] }, 4.0f);
        // and no two sounds alike: the second one's colour turns until they are told apart
        for (int i = 1; i < 3; ++i) for (int t = 0; t < 24; ++t) { bool ok = true; for (int j = 0; j < i; ++j) ok = ok && apart (*c[i], *c[j]) > 0.22f; if (ok) break; float h, sa, v; c[i]->getHSB (h, sa, v); *c[i] = standOut (juce::Colour::fromHSV (h + 0.045f, juce::jmax (0.45f, sa), v, 1.0f), { n[N::background], n[N::displays], n[N::panels] }, 4.0f); }
    }
}
SoundColours randomSounds (juce::Random& r)
{
    // three hues round the wheel: a third apart, a quarter apart, close together with one opposite
    static const float turns[][2] { { 0.33f, 0.67f }, { 0.42f, 0.58f }, { 0.25f, 0.6f }, { 0.12f, 0.55f }, { 0.5f, 0.17f }, { 0.08f, 0.83f } }; const auto& t = turns[r.nextInt ((int) std::size (turns))]; const float h = r.nextFloat();
    auto one = [&] (float turn) { float x = h + turn + 0.03f * (r.nextFloat() - 0.5f); x -= std::floor (x); return juce::Colour::fromHSV (x, 0.42f + 0.38f * r.nextFloat(), 0.80f + 0.18f * r.nextFloat(), 1.0f); };
    SoundColours s { one (0), one (t[0]), one (t[1]) }; auto n = nightColours(); makeLegible (s, n, true, false); return s;
}
NightColours randomNight (juce::Random& r)
{
    using N = NightColours; const float h = r.nextFloat(), tint = 0.15f + 0.45f * r.nextFloat(), deep = 0.03f + 0.07f * r.nextFloat(); auto hsv = [] (float a, float b, float c) { a -= std::floor (a); return juce::Colour::fromHSV (a, juce::jlimit (0.0f, 1.0f, b), juce::jlimit (0.0f, 1.0f, c), 1.0f); };
    NightColours n; n[N::background] = hsv (h, tint, deep); n[N::panels] = hsv (h, tint * 0.9f, deep * 1.7f + 0.03f); n[N::knobs] = hsv (h + 0.02f, tint * 0.8f, deep * 2.2f + 0.07f); n[N::displays] = hsv (h, tint * 1.05f, deep * 0.7f); n[N::gridLines] = hsv (h, 0.10f, 0.95f); n[N::text] = hsv (h, 0.03f + 0.06f * r.nextFloat(), 0.97f); n[N::accent] = hsv (h + (r.nextBool() ? 0.5f : 0.33f), 0.45f + 0.3f * r.nextFloat(), 0.92f);
    auto s = soundColours(); makeLegible (s, n, false, true); return n;
}

juce::Colour page()    { return lookId() ? look().page : triad::ui::currentPalette.panel; }
juce::Colour card()    { return lookId() ? look().card : triad::ui::currentPalette.background; }
juce::Colour control() { return lookId() ? look().control : triad::ui::currentPalette.controls; }
juce::Colour field()   { return lookId() ? look().field : triad::ui::currentPalette.grid; }
juce::Colour line()    { return lookId() ? look().line : triad::ui::currentPalette.separator; }
juce::Colour text()    { return lookId() ? look().text : triad::ui::currentPalette.text; }
juce::Colour dim()     { return lookId() ? look().dim : triad::ui::currentPalette.dimText; }
juce::Colour ink()     { return lookId() ? look().ink : triad::ui::inkColour; }
juce::Colour bandColour (int band) { return triad::ui::bandColour (band); }
juce::String formatHz (double hz) { return triad::ui::formatHz ((float) hz); }

void drawCard (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour stripe, bool strong)
{
    if (nightMode()) return;   // the black theme: no card at all, the content sits on the black
    if (lookId() != 0)
    {
        // lit from above: a gradient body, a soft sheen in the top-left, a faint rim and a bright top edge
        const auto& l = look();
        const float rad = l.radius;
        juce::ColourGradient body (l.cardTop, r.getX(), r.getY(), l.card, r.getX(), r.getY() + juce::jmin (r.getHeight(), 260.0f), false);
        g.setGradientFill (body);
        g.fillRoundedRectangle (r, rad);
        g.saveState();
        juce::Path clip; clip.addRoundedRectangle (r, rad);
        g.reduceClipRegion (clip);
        const bool lit = colourLight() && ! stripe.isTransparent();
        const auto sheenCol = l.light ? juce::Colours::white : (lit ? lookColour (stripe) : juce::Colours::white);
        const float sheenA = l.light ? 0.55f : (lit ? (lookId() == 4 ? 0.085f : 0.10f) : 0.045f);
        juce::ColourGradient sheen (sheenCol.withAlpha (sheenA), r.getX() + r.getWidth() * 0.2f, r.getY(),
                                    sheenCol.withAlpha (0.0f), r.getX() + r.getWidth() * 0.2f + r.getWidth() * 0.62f, r.getY(), true);
        g.setGradientFill (sheen);
        g.fillRect (r);
        g.restoreState();
        if (! nightMode())
        {
            g.setColour (l.light ? juce::Colours::black.withAlpha (0.07f) : juce::Colours::white.withAlpha (strong ? 0.16f : 0.06f));
            g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
        }
        // the top edge catches the light (Halo: in the sound's colour)
        const auto rim = lit ? lookColour (stripe) : juce::Colours::white;
        const float rimA = l.light ? 0.9f : (lit ? 0.75f : (lookId() == 4 ? 0.2f : 0.16f));
        juce::ColourGradient edge (rim.withAlpha (0.0f), r.getX() + rad, r.getY(), rim.withAlpha (0.0f), r.getRight() - rad, r.getY(), false);
        edge.addColour (0.3, rim.withAlpha (rimA));
        edge.addColour (0.55, rim.withAlpha (rimA * 0.5f));
        g.setGradientFill (edge);
        g.fillRect (r.getX() + rad, r.getY() + 0.5f, r.getWidth() - rad * 2.0f, 1.0f);
        if (l.light && ! stripe.isTransparent())
        {
            g.setColour (lookColour (stripe));
            g.fillRoundedRectangle (r.getX() + 22.0f, r.getY() + 0.5f, 30.0f, 3.0f, 1.5f);
        }
        return;
    }
    g.setColour (card());
    g.fillRoundedRectangle (r, 9.0f);
    g.setColour (strong ? stripe : line());
    g.drawRoundedRectangle (r.reduced (strong ? 1.0f : 0.5f), 9.0f, strong ? 2.0f : 1.0f);
    juce::Path p;
    p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), 6.0f, 9.0f, 9.0f, true, true, false, false);
    g.setColour (stripe);
    g.fillPath (p);
}
void drawTag (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, juce::Colour c)
{
    if (lookId() != 0)
    {
        const auto lc = lookColour (c);
        g.setColour (lc.withAlpha (look().light ? 0.14f : 0.12f));
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (lc);
        g.setFont (body (11.0f, true));
        g.drawText (lookText (t), r, juce::Justification::centred);
        return;
    }
    g.setColour (c.withAlpha (0.55f));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);
    g.setColour (c);
    g.setFont (mono (10.5f, true));
    g.drawText (t, r, juce::Justification::centred);
}

// ---- ArcKnob -------------------------------------------------------------------------------------------------------------
ArcKnob::ArcKnob (const juce::String& n, std::function<juce::String (double)> f) : format (std::move (f))
{
    setName (n);
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    setMouseDragSensitivity (160);
    setVelocityBasedMode (false);
}
void ArcKnob::paint (juce::Graphics& g)
{
    if (lookId() != 0) { paintLook (g); return; }
    auto r = getLocalBounds().toFloat();
    g.setColour (dim());
    g.setFont (mono (10.5f));
    g.drawText (getName(), r.removeFromTop (13.0f), juce::Justification::centred);
    auto noteArea = note.isNotEmpty() ? r.removeFromBottom (12.0f) : juce::Rectangle<float>();
    auto valueArea = r.removeFromBottom (15.0f);
    const float d = juce::jmin (r.getWidth(), r.getHeight()) - 2.0f;
    auto k = r.withSizeKeepingCentre (d, d);
    const float radius = d * 0.5f - 3.0f;
    const auto c = k.getCentre();
    const float a0 = getRotaryParameters().startAngleRadians, a1 = getRotaryParameters().endAngleRadians;
    const float pos = (float) valueToProportionOfLength (getValue());
    juce::Path track, arc;
    track.addCentredArc (c.x, c.y, radius, radius, 0.0f, a0, a1, true);
    arc.addCentredArc (c.x, c.y, radius, radius, 0.0f, a0, a0 + (a1 - a0) * pos, true);
    const juce::PathStrokeType stroke (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (line());
    g.strokePath (track, stroke);
    g.setColour (isEnabled() ? colour : dim());
    g.strokePath (arc, stroke);
    g.setColour (field());
    g.fillEllipse (k.withSizeKeepingCentre (radius * 1.25f, radius * 1.25f));
    g.setColour (line());
    g.drawEllipse (k.withSizeKeepingCentre (radius * 1.25f, radius * 1.25f), 1.0f);
    const float ang = a0 + (a1 - a0) * pos;
    g.setColour (text());
    g.drawLine (c.x + std::sin (ang) * radius * 0.25f, c.y - std::cos (ang) * radius * 0.25f,
                c.x + std::sin (ang) * radius * 0.6f, c.y - std::cos (ang) * radius * 0.6f, 2.0f);
    g.setColour (text());
    g.setFont (mono (11.5f));
    g.drawText (format ? format (getValue()) : juce::String (getValue(), 2), valueArea, juce::Justification::centred);
    if (note.isNotEmpty())
    {
        g.setColour (noteColour.isTransparent() ? dim() : noteColour);
        g.setFont (mono (10.0f));
        g.drawText (note, noteArea, juce::Justification::centred);
    }
}
float ArcKnob::idealCompactWidth() const
{
    const auto value = format ? format (getValue()) : juce::String (getValue(), 2);
    const float tw = juce::jmax (juce::GlyphArrangement::getStringWidth (body (10.5f), lookText (getName())),
                                 juce::GlyphArrangement::getStringWidth (body (12.5f, true), value));
    return 30.0f + 6.0f + tw + 8.0f;
}
void ArcKnob::paintLook (juce::Graphics& g)
{
    const auto& l = look();
    int id = lookId();
    if (id == 4) id = 2;   // Studio's knobs are Halo's
    auto r = getLocalBounds().toFloat();
    juce::Rectangle<float> k, nameArea, noteArea;
    const juce::String name = lookText (getName());
    const juce::String value = format ? format (getValue()) : juce::String (getValue(), 2);
    const float hv = night() ? hover.shaped() : 0.0f;
    if (large && night())   // the effect page: name, ring, value
    {
        const auto m = r.getCentre();
        const float rr = ring * (1.0f + knobGrow * hv);
        const auto lit = colour.brighter (0.25f), W = paper();
        const float a0_ = getRotaryParameters().startAngleRadians, a1_ = getRotaryParameters().endAngleRadians;
        if (beside)
        {
            const juce::Point<float> c_ (r.getX() + ring * 1.75f + 2.0f, m.y); const float tx = c_.x + ring * 1.75f + 8.0f;
            nightui::drawKnob (g, c_, rr, (float) valueToProportionOfLength (getValue()), colour, hv, a0_, a1_);
            g.setColour (lit); g.setFont (body (15.0f, true)); g.drawText (name, juce::Rectangle<float> (tx, m.y - 21.0f, r.getRight() - tx, 20.0f), juce::Justification::centredLeft);
            valueArea = juce::Rectangle<float> (tx, m.y + 1.0f, r.getRight() - tx, 20.0f); if (typing != nullptr) return;
            g.setColour (W.withAlpha (0.92f)); g.setFont (body (13.0f, true)); g.drawText (value, valueArea, juce::Justification::centredLeft);
            return;
        }
        nightui::drawKnob (g, m, rr, (float) valueToProportionOfLength (getValue()), colour, juce::jmax (hv, leading ? 0.6f : 0.0f), a0_, a1_);
        g.setColour (W.withAlpha (leading ? 0.95f : 0.6f + 0.35f * hv)); g.setFont (body (more (leading ? 13.5f : 12.5f), leading));   // (V20: these 20 % larger too)
        g.drawText (name, juce::Rectangle<float> (r.getWidth() + 20.0f, 21.0f).withCentre ({ m.x, m.y - ring - (ring < 15.0f ? 18.0f : 24.0f) }), juce::Justification::centred);
        valueArea = juce::Rectangle<float> (r.getWidth(), 21.0f).withCentre ({ m.x, m.y + ring + (ring < 15.0f ? 18.0f : 24.0f) });
        if (typing != nullptr) return;
        g.setColour (W.withAlpha (0.92f).interpolatedWith (lit, leading ? 1.0f : hv)); g.setFont (body (more (13.0f) + 0.8f * hv, true));
        g.drawText (value, valueArea, juce::Justification::centred);
        if (onCaret)
        {
            const float x = m.x + juce::GlyphArrangement::getStringWidth (body (more (13.0f) + 0.8f * hv, true), value) * 0.5f + 10.0f, y = valueArea.getCentreY() + 0.5f; juce::Path q; q.startNewSubPath (x - 4.0f, y - 2.0f); q.lineTo (x, y + 2.4f); q.lineTo (x + 4.0f, y - 2.0f);
            g.setColour (W.withAlpha (0.55f + 0.45f * hv)); g.strokePath (q, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        return;
    }
    if (compact)
    {
        // ring on the left; name over value beside it (the note after the value, smaller)
        const float d = juce::jmin (r.getHeight(), 34.0f);
        k = r.removeFromLeft (d).withSizeKeepingCentre (d, d);
        r.removeFromLeft (6.0f);
        auto text = r.withSizeKeepingCentre (r.getWidth(), 30.0f);
        nameArea = text.removeFromTop (13.0f);
        valueArea = text;
    }
    else
    {
        nameArea = r.removeFromTop (15.0f);
        noteArea = note.isNotEmpty() ? r.removeFromBottom (12.0f) : juce::Rectangle<float>();
        valueArea = r.removeFromBottom (17.0f);
        const float d = juce::jmin (r.getWidth(), r.getHeight(), 40.0f) - 4.0f;
        k = r.withSizeKeepingCentre (d, d);
    }
    const float radius = k.getWidth() * 0.5f - 3.0f;
    const auto c = k.getCentre();
    const float a0 = getRotaryParameters().startAngleRadians, a1 = getRotaryParameters().endAngleRadians;
    const float pos = (float) valueToProportionOfLength (getValue());
    const float ang = a0 + (a1 - a0) * pos;
    const auto col = isEnabled() ? lookColour (colour) : dim();
    juce::Path track, arc;
    track.addCentredArc (c.x, c.y, radius, radius, 0.0f, a0, a1, true);
    arc.addCentredArc (c.x, c.y, radius, radius, 0.0f, a0, ang, true);
    auto stroke = [&] (const juce::Path& p, float w, juce::Colour cc) { g.setColour (cc); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
    if (night())   // knob 5: two rows of dots swelling and glowing at the value, the pointer a glowing strip
        nightui::drawKnob (g, c, (k.getWidth() * 0.5f - 3.2f) * (1.0f + knobGrow * hv), pos, col, hv, a0, a1);
    else if (id == 3)
    {
        // Porcelain: a raised white cap with a soft shadow, the arc around it
        stroke (track, 3.0f, juce::Colours::black.withAlpha (0.07f));
        stroke (arc, 3.0f, col);
        const float cr = radius * 0.72f;
        g.setColour (juce::Colours::black.withAlpha (0.08f)); g.fillEllipse (c.x - cr - 1.0f, c.y - cr + 1.5f, cr * 2.0f + 2.0f, cr * 2.0f + 2.0f);
        juce::ColourGradient cap (juce::Colours::white, c.x, c.y - cr, juce::Colour (0xffe3e4e8), c.x, c.y + cr, false);
        g.setGradientFill (cap); g.fillEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);
        g.setColour (text());
        g.drawLine (c.x + std::sin (ang) * cr * 0.3f, c.y - std::cos (ang) * cr * 0.3f, c.x + std::sin (ang) * cr * 0.78f, c.y - std::cos (ang) * cr * 0.78f, 1.8f);
    }
    else
    {
        // lit from behind: a soft light under the ring (stronger the further it is turned), the arc glowing, a dark cap
        // with a short pointer. No dot at the end of the arc.
        if (l.glow) drawGlow (g, c, radius * 1.9f, col, 0.05f + 0.13f * pos);
        stroke (track, id == 1 ? 1.4f : 2.2f, id == 1 ? juce::Colours::white.withAlpha (0.09f) : col.withAlpha (0.13f));
        if (l.glow) { stroke (arc, id == 1 ? 5.0f : 7.0f, col.withAlpha (id == 1 ? 0.07f : 0.15f)); }
        stroke (arc, id == 1 ? 1.6f : 2.3f, col.withAlpha (id == 1 ? 0.85f : 1.0f));
        const float cr = radius * 0.64f;
        juce::ColourGradient cap (card().brighter (0.28f), c.x, c.y - cr, field(), c.x, c.y + cr, false);
        g.setGradientFill (cap); g.fillEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.09f)); g.drawEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f, 1.0f);
        g.setColour (text().withAlpha (0.9f));
        g.drawLine (c.x + std::sin (ang) * cr * 0.25f, c.y - std::cos (ang) * cr * 0.25f, c.x + std::sin (ang) * cr * 0.78f, c.y - std::cos (ang) * cr * 0.78f, 1.6f);
    }
    g.setColour (dim().interpolatedWith (paper(), 0.85f * hv));
    g.setFont (body (compact ? 10.5f : 11.0f));
    g.drawText (name, nameArea, compact ? juce::Justification::centredLeft : juce::Justification::centred, true);
    if (typing != nullptr) return;
    g.setColour (text().interpolatedWith (lookColour (colour).brighter (0.3f), hv));
    g.setFont (body (12.5f, true));
    if (compact)
    {
        const int vw = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), value);
        g.drawText (value, valueArea, juce::Justification::centredLeft, true);
        if (note.isNotEmpty() && ! night() && valueArea.getWidth() - (float) vw > 24.0f)   // (night: no small print)
        {
            g.setColour (noteColour.isTransparent() ? dim() : lookColour (noteColour));
            g.setFont (body (9.5f));
            g.drawText (note, valueArea.withTrimmedLeft ((float) vw + 5.0f), juce::Justification::centredLeft, true);
        }
    }
    else
    {
        g.drawText (value, valueArea, juce::Justification::centred);
        if (note.isNotEmpty())
        {
            g.setColour (noteColour.isTransparent() ? dim() : lookColour (noteColour));
            g.setFont (body (10.0f));
            g.drawText (note, noteArea, juce::Justification::centred);
        }
    }
}
void ArcKnob::mouseEnter (const juce::MouseEvent& e) { juce::Slider::mouseEnter (e); hover.to (isEnabled() ? 1.0f : 0.0f); }
void ArcKnob::mouseExit (const juce::MouseEvent& e) { juce::Slider::mouseExit (e); if (! isMouseButtonDown()) hover.to (0.0f); }
void ArcKnob::mouseUp (const juce::MouseEvent& e) { juce::Slider::mouseUp (e); if (! isMouseOver()) hover.to (0.0f); }
void ArcKnob::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { startTyping(); return; }
    if (onCaret && large && night() && valueArea.expanded (0.0f, 4.0f).contains (e.position) && e.position.x > valueArea.getCentreX()) { onCaret(); return; }   // (the caret, and the half of the value next to it)
    juce::Slider::mouseDown (e);
}
void ArcKnob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int n = stops ? stops() : 0; if (n < 1 || ! isEnabled()) { juce::Slider::mouseWheelMove (e, w); return; } if (e.mods.isAnyMouseButtonDown() || w.isInertial) return;
    // one note value, one voice at a time: a wheel's click is a step, on a trackpad a short way of the fingers is
    float v = std::abs (w.deltaX) > std::abs (w.deltaY) ? -w.deltaX : w.deltaY; if (w.isReversed) v = -v; const double now = juce::Time::getMillisecondCounterHiRes(); if (now - rolledAt > 400.0 || v * rolled < 0) rolled = 0; rolledAt = now; rolled += v; const float need = w.isSmooth ? 0.10f : 0.001f; if (std::abs (rolled) < need) return;
    const int way = rolled > 0 ? 1 : -1; rolled = 0; const double at = std::round (valueToProportionOfLength (getValue()) * n) + way; setValue (proportionOfLengthToValue (juce::jlimit (0.0, 1.0, at / n)), juce::sendNotificationSync);
}
void ArcKnob::startTyping()
{
    if (typing != nullptr) return;
    if (valueArea.isEmpty()) valueArea = getLocalBounds().toFloat().removeFromBottom (18.0f);
    typing = std::make_unique<juce::TextEditor>();
    auto& t = *typing;
    t.setFont (body (12.5f, true));
    t.setJustification (compact ? juce::Justification::centredLeft : juce::Justification::centred);
    t.setColour (juce::TextEditor::backgroundColourId, field());
    t.setColour (juce::TextEditor::textColourId, text());
    t.setColour (juce::TextEditor::outlineColourId, lookColour (colour).withAlpha (0.6f));
    t.setColour (juce::TextEditor::focusedOutlineColourId, lookColour (colour));
    t.setColour (juce::TextEditor::highlightColourId, lookColour (colour).withAlpha (0.35f));
    t.setIndents (4, 0); if (night()) typeLook (t, colour, compact ? juce::Justification::centredLeft : juce::Justification::centred);
    t.setText (format ? format (getValue()) : juce::String (getValue(), 2), false);
    t.setSelectAllWhenFocused (true);
    t.onReturnKey = [this] { finishTyping (true); };
    t.onEscapeKey = [this] { finishTyping (false); };
    t.onFocusLost = [this] { finishTyping (true); };
    addAndMakeVisible (t);
    if (night()) t.setBounds (valueArea.toNearestInt().expanded (compact ? 2 : 6, 0).withSizeKeepingCentre (valueArea.toNearestInt().getWidth() + (compact ? 4 : 12), 22).translated (0, -2)); else
    t.setBounds (valueArea.toNearestInt().expanded (compact ? 2 : 4, 1).withHeight (juce::jmax (18, valueArea.toNearestInt().getHeight() + 2)));
    t.grabKeyboardFocus();
    t.selectAll();
    repaint();
}
void ArcKnob::finishTyping (bool apply)
{
    if (typing == nullptr) return;
    const auto txt = typing->getText().trim().toLowerCase();
    // the box is removed after this callback returns (it is the one calling)
    juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<ArcKnob> (this)]
    {
        if (safe != nullptr) { safe->typing.reset(); safe->repaint(); }
    });
    typing->setVisible (false);
    if (! apply || txt.isEmpty()) return; if (onTyped) { onTyped (txt); return; }
    if (txt.startsWith ("auto") || txt == "a") { if (onReset) onReset(); else setValue (defaultValue, juce::sendNotificationSync); return; }
    if (txt == "off" || txt == "all") { setValue (txt == "off" ? getMinimum() : getMaximum(), juce::sendNotificationSync); return; }
    const auto shown = (format ? format (getValue()) : juce::String()).toLowerCase();
    double v = txt.retainCharacters ("0123456789.-+").getDoubleValue();
    // read it in the knob's own units: "70" on a 0..1 knob shown in % is 70 %; "s" vs "ms"
    if (shown.contains ("%") && getMaximum() <= 1.0001) v /= 100.0;
    if (txt.endsWith ("ms") && shown.endsWith (" s")) v /= 1000.0;
    else if (txt.endsWith ("s") && ! txt.endsWith ("ms") && shown.endsWith ("ms")) v *= 1000.0;
    if (txt.endsWith ("k") || txt.endsWith ("khz")) v *= 1000.0;
    setValue (juce::jlimit (getMinimum(), getMaximum(), v), juce::sendNotificationSync);
}
void ArcKnob::mouseDoubleClick (const juce::MouseEvent& e) { if (onCaret && large && night() && valueArea.expanded (6.0f).contains (e.position)) { onCaret(); return; } if (onReset) onReset(); else setValue (defaultValue, juce::sendNotificationSync); }

// ---- FlatButton -------------------------------------------------------------------------------------------------------------
FlatButton::FlatButton (const juce::String& t, juce::Colour c) : juce::Button (t), litColour (c)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}
static void drawIcon (juce::Graphics& g, juce::Rectangle<float> a, int icon, juce::Colour c)
{
    const float s = juce::jmin (a.getWidth(), a.getHeight());
    auto b = a.withSizeKeepingCentre (s, s);
    const float w = juce::jmax (1.4f, s * 0.085f);   // line weight
    juce::PathStrokeType stroke (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (c);
    juce::Path p;
    switch (icon)
    {
        case FlatButton::gear:
        {
            const auto cx = b.getCentreX(), cy = b.getCentreY();
            const float ro = s * 0.46f, ri = s * 0.34f;
            const int teeth = 8;
            for (int i = 0; i < teeth * 4; ++i)
            {
                const float ang = juce::MathConstants<float>::twoPi * (float) i / (float) (teeth * 4);
                const float rr = (i % 4 == 0 || i % 4 == 1) ? ro : ri;
                const auto pt = juce::Point<float> (cx + rr * std::sin (ang), cy - rr * std::cos (ang));
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            p.closeSubPath();
            g.strokePath (p, stroke);
            g.drawEllipse (b.withSizeKeepingCentre (s * 0.32f, s * 0.32f), w);
            break;
        }
        case FlatButton::floppy:
        {
            auto r = b.reduced (s * 0.12f);
            p.startNewSubPath (r.getX(), r.getY());
            p.lineTo (r.getRight() - r.getWidth() * 0.2f, r.getY());
            p.lineTo (r.getRight(), r.getY() + r.getHeight() * 0.2f);
            p.lineTo (r.getRight(), r.getBottom());
            p.lineTo (r.getX(), r.getBottom());
            p.closeSubPath();
            g.strokePath (p, stroke);
            g.drawRect (juce::Rectangle<float> (r.getX() + r.getWidth() * 0.22f, r.getY(), r.getWidth() * 0.46f, r.getHeight() * 0.3f), w * 0.8f);
            g.drawRoundedRectangle (juce::Rectangle<float> (r.getX() + r.getWidth() * 0.16f, r.getY() + r.getHeight() * 0.56f, r.getWidth() * 0.68f, r.getHeight() * 0.44f), 1.5f, w * 0.8f);
            break;
        }
        case FlatButton::undo:
        case FlatButton::redo:
        {
            const bool flip = icon == FlatButton::redo;
            auto r = b.reduced (s * 0.14f);
            // a bowed arrow: from the right, over the top, to an arrowhead on the left (mirrored for redo)
            auto X = [&] (float fx) { return flip ? r.getRight() - fx * r.getWidth() : r.getX() + fx * r.getWidth(); };
            p.startNewSubPath (X (0.92f), r.getY() + r.getHeight() * 0.86f);
            p.cubicTo (X (1.02f), r.getY() + r.getHeight() * 0.22f, X (0.42f), r.getY() + r.getHeight() * 0.10f, X (0.12f), r.getY() + r.getHeight() * 0.42f);
            g.strokePath (p, stroke);
            juce::Path head;
            head.startNewSubPath (X (0.10f), r.getY() + r.getHeight() * 0.08f);
            head.lineTo (X (0.10f), r.getY() + r.getHeight() * 0.48f);
            head.lineTo (X (0.48f), r.getY() + r.getHeight() * 0.50f);
            g.strokePath (head, stroke);
            break;
        }
        case FlatButton::load:
        {
            // a drive / folder with a little waveform in it: load a sound from the disk
            auto r = b.reduced (s * 0.08f, s * 0.16f);
            g.drawRoundedRectangle (r, s * 0.12f, w);
            const float y = r.getCentreY(), x0 = r.getX() + r.getWidth() * 0.16f, x1 = r.getRight() - r.getWidth() * 0.16f;
            p.startNewSubPath (x0, y);
            for (int i = 1; i <= 24; ++i)
            {
                const float t = (float) i / 24.0f;
                p.lineTo (x0 + (x1 - x0) * t, y - std::sin (t * juce::MathConstants<float>::twoPi * 2.0f) * r.getHeight() * 0.28f * (1.0f - t * 0.6f));
            }
            g.strokePath (p, juce::PathStrokeType (w * 0.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            break;
        }
        case FlatButton::minus:
        case FlatButton::plus:
        {
            const float h = s * 0.32f;
            g.drawLine (b.getCentreX() - h, b.getCentreY(), b.getCentreX() + h, b.getCentreY(), w * 1.15f);
            if (icon == FlatButton::plus) g.drawLine (b.getCentreX(), b.getCentreY() - h, b.getCentreX(), b.getCentreY() + h, w * 1.15f);
            break;
        }
        default: break;
    }
}
// A small waveform (a few cycles, fading) from x0 to x1 around y
static juce::Path squiggle (float x0, float x1, float y, float amp, float cycles = 2.0f, bool fade = true, bool flip = false)
{
    juce::Path p;
    p.startNewSubPath (x0, y);
    for (int i = 1; i <= 48; ++i)
    {
        const float t = (float) i / 48.0f;
        const float v = std::sin (t * juce::MathConstants<float>::twoPi * cycles) * amp * (fade ? 1.0f - t * 0.55f : 1.0f);
        p.lineTo (x0 + (x1 - x0) * t, y - (flip ? -v : v));
    }
    return p;
}
static void drawOptionIcon (juce::Graphics& g, juce::Rectangle<float> a, int icon, juce::Colour c, bool flipped)
{
    const float s = juce::jmin (a.getWidth(), a.getHeight());
    auto b = a.withSizeKeepingCentre (s, s);
    const float w = juce::jmax (1.4f, s * 0.08f);
    juce::PathStrokeType stroke (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (c);
    auto arrowUp = [&] (float x, float y0, float y1)   // a shaft with a head at y1 (y1 above y0)
    {
        juce::Path p; p.startNewSubPath (x, y0); p.lineTo (x, y1);
        const float h = s * 0.12f;
        p.startNewSubPath (x - h, y1 + h); p.lineTo (x, y1); p.lineTo (x + h, y1 + h);
        g.strokePath (p, stroke);
    };
    switch (icon)
    {
        case FlatButton::loadWave:   // just the waveform, bold, no box
            g.strokePath (squiggle (b.getX() + s * 0.08f, b.getRight() - s * 0.08f, b.getCentreY(), s * 0.3f, 2.5f), juce::PathStrokeType (w * 1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            break;
        case FlatButton::loadTray:   // Thomas's sketch: a flat-bottomed tray, an arrow up out of it, a small wave on the arrow
        {
            juce::Path t;
            t.startNewSubPath (b.getX() + s * 0.1f, b.getY() + s * 0.58f);
            t.lineTo (b.getX() + s * 0.1f, b.getBottom() - s * 0.12f);
            t.lineTo (b.getRight() - s * 0.1f, b.getBottom() - s * 0.12f);
            t.lineTo (b.getRight() - s * 0.1f, b.getY() + s * 0.58f);
            g.strokePath (t, stroke);
            arrowUp (b.getCentreX(), b.getY() + s * 0.72f, b.getY() + s * 0.12f);
            g.strokePath (squiggle (b.getX() + s * 0.24f, b.getRight() - s * 0.24f, b.getY() + s * 0.72f, s * 0.07f, 2.0f, false), juce::PathStrokeType (w * 0.8f));
            break;
        }
        case FlatButton::loadFolder:   // a folder with a wave on it
        {
            auto r = b.reduced (s * 0.08f, s * 0.16f);
            juce::Path f;
            f.startNewSubPath (r.getX(), r.getBottom());
            f.lineTo (r.getX(), r.getY());
            f.lineTo (r.getX() + r.getWidth() * 0.36f, r.getY());
            f.lineTo (r.getX() + r.getWidth() * 0.46f, r.getY() + r.getHeight() * 0.16f);
            f.lineTo (r.getRight(), r.getY() + r.getHeight() * 0.16f);
            f.lineTo (r.getRight(), r.getBottom());
            f.closeSubPath();
            g.strokePath (f, stroke);
            g.strokePath (squiggle (r.getX() + r.getWidth() * 0.18f, r.getRight() - r.getWidth() * 0.18f, r.getY() + r.getHeight() * 0.6f, r.getHeight() * 0.18f, 2.0f), juce::PathStrokeType (w * 0.9f));
            break;
        }
        case FlatButton::loadFile:   // a sound file: a page with a folded corner and a wave
        {
            auto r = b.reduced (s * 0.2f, s * 0.08f);
            const float fold = r.getWidth() * 0.3f;
            juce::Path f;
            f.startNewSubPath (r.getX(), r.getY());
            f.lineTo (r.getRight() - fold, r.getY());
            f.lineTo (r.getRight(), r.getY() + fold);
            f.lineTo (r.getRight(), r.getBottom());
            f.lineTo (r.getX(), r.getBottom());
            f.closeSubPath();
            f.startNewSubPath (r.getRight() - fold, r.getY()); f.lineTo (r.getRight() - fold, r.getY() + fold); f.lineTo (r.getRight(), r.getY() + fold);
            g.strokePath (f, stroke);
            g.strokePath (squiggle (r.getX() + r.getWidth() * 0.14f, r.getRight() - r.getWidth() * 0.14f, r.getY() + r.getHeight() * 0.64f, r.getHeight() * 0.13f, 2.0f), juce::PathStrokeType (w * 0.9f));
            break;
        }
        case FlatButton::loadInto:   // a wave dropping into a tray (load in)
        {
            juce::Path t;
            t.startNewSubPath (b.getX() + s * 0.1f, b.getY() + s * 0.62f);
            t.lineTo (b.getX() + s * 0.1f, b.getBottom() - s * 0.1f);
            t.lineTo (b.getRight() - s * 0.1f, b.getBottom() - s * 0.1f);
            t.lineTo (b.getRight() - s * 0.1f, b.getY() + s * 0.62f);
            g.strokePath (t, stroke);
            juce::Path d; const float x = b.getCentreX(), h = s * 0.12f;
            d.startNewSubPath (x, b.getY() + s * 0.32f); d.lineTo (x, b.getY() + s * 0.72f);
            d.startNewSubPath (x - h, b.getY() + s * 0.72f - h); d.lineTo (x, b.getY() + s * 0.72f); d.lineTo (x + h, b.getY() + s * 0.72f - h);
            g.strokePath (d, stroke);
            g.strokePath (squiggle (b.getX() + s * 0.2f, b.getRight() - s * 0.2f, b.getY() + s * 0.16f, s * 0.08f, 2.0f, false), juce::PathStrokeType (w * 0.85f));
            break;
        }
        case FlatButton::loadStack:   // a little stack of sound files (a library)
        {
            for (int k = 2; k >= 0; --k)
            {
                auto r = b.reduced (s * 0.16f, s * 0.24f).translated (s * 0.06f * (float) k, -s * 0.08f * (float) k);
                g.setColour (c.withAlpha (k == 0 ? 1.0f : 0.45f));
                g.drawRoundedRectangle (r, s * 0.06f, w * (k == 0 ? 1.0f : 0.8f));
                if (k == 0) g.strokePath (squiggle (r.getX() + r.getWidth() * 0.12f, r.getRight() - r.getWidth() * 0.12f, r.getCentreY(), r.getHeight() * 0.28f, 2.0f), juce::PathStrokeType (w * 0.9f));
            }
            break;
        }
        case FlatButton::polSine:   // one sine cycle: left half up, right half down; flipped it turns over
            g.strokePath (squiggle (b.getX() + s * 0.06f, b.getRight() - s * 0.06f, b.getCentreY(), s * 0.3f, 1.0f, false, flipped), juce::PathStrokeType (w * 1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            break;
        case FlatButton::polSineBar:   // the sine on a centre line (the zero line), flips over it
            g.setColour (c.withAlpha (0.45f));
            g.drawLine (b.getX() + s * 0.04f, b.getCentreY(), b.getRight() - s * 0.04f, b.getCentreY(), w * 0.6f);
            g.setColour (c);
            g.strokePath (squiggle (b.getX() + s * 0.1f, b.getRight() - s * 0.1f, b.getCentreY(), s * 0.3f, 1.0f, false, flipped), juce::PathStrokeType (w * 1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            break;
        case FlatButton::polMirror:   // the sine and a faint mirror of it; flipped, the bright one is the mirror
            g.setColour (c.withAlpha (0.28f));
            g.strokePath (squiggle (b.getX() + s * 0.08f, b.getRight() - s * 0.08f, b.getCentreY(), s * 0.3f, 1.0f, false, ! flipped), juce::PathStrokeType (w));
            g.setColour (c);
            g.strokePath (squiggle (b.getX() + s * 0.08f, b.getRight() - s * 0.08f, b.getCentreY(), s * 0.3f, 1.0f, false, flipped), juce::PathStrokeType (w * 1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            break;
        case FlatButton::polPhi:   // the studio symbol for phase / polarity (a circle with a slash), the sine through it
        {
            g.drawEllipse (b.reduced (s * 0.2f), w);
            g.drawLine (b.getX() + s * 0.26f, b.getBottom() - s * 0.16f, b.getRight() - s * 0.26f, b.getY() + s * 0.16f, w);
            break;
        }
        default: drawIcon (g, a, icon, c); break;
    }
}
void drawIconForSheet (juce::Graphics& g, juce::Rectangle<float> a, int icon, juce::Colour c, bool flipped) { drawOptionIcon (g, a, icon, c, flipped); }
void drawBasicIcon (juce::Graphics& g, juce::Rectangle<float> a, int icon, juce::Colour c) { drawIcon (g, a, icon, c); }
void FlatButton::buttonStateChanged() { if (night() && icon == gear) turn.to (isOver() && isEnabled() ? 1.0f : 0.0f); if (night() && (isWord() || icon == load)) light.over ((isOver() || isDown()) && isEnabled() ? 0 : -1); }
void FlatButton::clicked() { if (night() && isWord() && isEnabled()) light.press (0); }
void FlatButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    if (night() && drawOwn) { drawOwn (g, getLocalBounds().toFloat(), over || down); return; }
    if (night() && ! bare)
    {
        // night: no boxes. Icons plain (a soft light on hover); words plain, or lit (halo + quiet fill + colour) when on
        auto r = getLocalBounds().toFloat();
        if (icon != noIcon)
        {
            const auto ic = isEnabled() ? (over ? ss::ui::text() : ss::ui::text().withAlpha (0.88f)) : dim();
            if (icon == load) drawOptionIcon (g, r.withSizeKeepingCentre (r.getHeight() * 0.82f, r.getHeight() * 0.82f), loadFolder, ic, false);
            else drawIcon (g, r.reduced (r.getHeight() * 0.22f), icon, ic);
            return;
        }
        if (leftAlign)
        {
            drawLitWord (g, r, lookText (getButtonText()), body (textSize, true), juce::Justification::centredLeft, ! isEnabled() ? dim().withMultipliedAlpha (0.6f) : lit || tinted ? lookColour (litColour).brighter (0.3f) : paper().withAlpha (0.42f), menuLit (litColour), wordSide (*this, r.getCentreX()), light[0]);
            return;
        }
        drawLitWord (g, r.reduced (0.5f), lookText (getButtonText()), body (glowPill ? 14.0f : textSize + 2.0f, true), juce::Justification::centred, lit || tinted || glowPill ? lookColour (litColour).brighter (0.35f) : paper().withAlpha (0.5f), menuLit (litColour), wordSide (*this, r.getCentreX()), light[0]);
        return;
    }
    if (lookId() != 0 && bare)   // just the icon (a soft glow behind it on hover)
    {
        auto r = getLocalBounds().toFloat();
        if (night())
        {
            const auto W = paper();
            if (icon == load) { drawFolderSign (g, r.getCentre().translated (0.0f, 4.0f), 0.74f, W.withAlpha (isEnabled() ? 0.88f + 0.12f * light[0].on : 0.3f), over && isEnabled() ? sinceOver (light[0]) : -1.0); return; }   // V15 (956)
            const auto c = tinted ? lookColour (litColour) : W.withAlpha (! isEnabled() ? 0.3f : (over || down ? 1.0f : (icon == minus || icon == plus ? 0.66f : 0.82f)));
            if (icon == minus || icon == plus)
            {
                const auto m = r.getCentre();
                g.setColour (c); g.fillRoundedRectangle (juce::Rectangle<float> (12.5f, 1.6f).withCentre (m), 0.8f);
                if (icon == plus) g.fillRoundedRectangle (juce::Rectangle<float> (1.6f, 12.5f).withCentre (m), 0.8f);
                return;
            }
            if (icon == gear)   // V15: it turns to the right a little and stays there while the mouse is on it
            {
                turn.to (over && isEnabled() ? 1.0f : 0.0f); const float v = turn.value, a = over ? (v >= 1.0f ? 1.0f : 1.0f - std::exp (-5.2f * v) * std::cos (5.0f * v)) : turn.shaped(); juce::Graphics::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::rotation (a * juce::MathConstants<float>::pi * 0.25f, r.getCentreX(), r.getCentreY())); drawIcon (g, r.reduced (r.getHeight() * 0.12f), icon, c); return;
            }
            if (icon == floppy)   // V15 (891): it rises a little and slides down onto a line
            {
                if (over && isEnabled()) land.to (1.0f); else if (land.goal() > 0.0f) land.jump (0.0f); const float q = land.value * 0.95f, k = r.getHeight() * 0.031f; auto ease = [] (float u) { u = juce::jlimit (0.0f, 1.0f, u); return u * u * (3.0f - 2.0f * u); };
                const float dy = ! over ? 0.0f : q < 0.25f ? -5.0f * ease (q / 0.25f) : -5.0f * (1.0f - ease ((q - 0.30f) / 0.18f)), hit = std::exp (-std::pow ((q - 0.52f) / 0.20f, 2.0f)); auto at = [&] (float x, float y) { return juce::Point<float> (r.getCentreX() + x * k, r.getCentreY() + (y + dy) * k); }; const juce::PathStrokeType pen (2.0f * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), fine (1.8f * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
                juce::Path f; f.startNewSubPath (at (-10, -8)); f.quadraticTo (at (-10, -10), at (-8, -10)); f.lineTo (at (6, -10)); f.lineTo (at (10, -6)); f.lineTo (at (10, 8)); f.quadraticTo (at (10, 10), at (8, 10)); f.lineTo (at (-8, 10)); f.quadraticTo (at (-10, 10), at (-10, 8)); f.closeSubPath(); g.setColour (c); g.strokePath (f, pen);
                juce::Path in; in.startNewSubPath (at (-5, -10)); in.lineTo (at (-5, -4.6f)); in.lineTo (at (4, -4.6f)); in.lineTo (at (4, -10)); in.startNewSubPath (at (-6, 10)); in.lineTo (at (-6, 2.4f)); in.lineTo (at (6, 2.4f)); in.lineTo (at (6, 10)); g.strokePath (in, fine);
                if (over) { const float y = r.getCentreY() + 14.5f * k; juce::Path l; l.startNewSubPath (r.getCentreX() - 12.0f * k, y); l.lineTo (r.getCentreX() + 12.0f * k, y); g.setColour (c.withMultipliedAlpha (ease (q / 0.12f) * (0.30f + 0.70f * hit))); g.strokePath (l, pen); }
                return;
            }
            drawIcon (g, r.reduced (r.getHeight() * 0.12f), icon, c);
            return;
        }
        if (over || down) drawGlow (g, r.getCentre(), r.getWidth() * 0.6f, lookColour (litColour), 0.22f);
        const auto c = tinted ? lookColour (litColour) : (isEnabled() ? (over ? ss::ui::text() : ss::ui::text().withAlpha (0.82f)) : dim());
        drawIcon (g, r.reduced (r.getHeight() * 0.12f), icon, c);
        return;
    }
    if (lookId() != 0)
    {
        const auto& l = look();
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        const float rad = juce::jmin (10.0f, r.getHeight() * 0.5f);
        const auto lc = lookId() == 1 ? juce::Colour (0xffeeeeec) : lookColour (litColour);
        if (dashed)
        {
            juce::Path p; p.addRoundedRectangle (r, rad);
            juce::Path d; const float dash[] { 4.0f, 3.0f };
            juce::PathStrokeType (1.0f).createDashedStroke (d, p, dash, 2);
            g.setColour (over ? ss::ui::text() : dim()); g.fillPath (d);
        }
        else if (lit)
        {
            if (l.glow) drawGlow (g, r.getCentre(), r.getWidth() * 0.7f, lc, 0.0f);
            juce::ColourGradient fill (lc.brighter (0.15f), r.getX(), r.getY(), lc.darker (0.08f), r.getX(), r.getBottom(), false);
            g.setGradientFill (fill); g.fillRoundedRectangle (r, rad);
        }
        else
        {
            auto base = tinted ? lc.withAlpha (0.14f).overlaidWith (control().withAlpha (0.0f)) : control();
            if (over) base = l.light ? base.darker (0.03f) : base.brighter (0.1f);
            if (down) base = base.darker (0.1f);
            juce::ColourGradient fill (l.light ? juce::Colours::white : base.brighter (0.06f), r.getX(), r.getY(), base, r.getX(), r.getBottom(), false);
            g.setGradientFill (fill); g.fillRoundedRectangle (r, rad);
            g.setColour (tinted ? lc.withAlpha (0.5f) : (l.light ? juce::Colours::black.withAlpha (0.08f) : juce::Colours::white.withAlpha (0.07f)));
            g.drawRoundedRectangle (r, rad, 1.0f);
        }
        g.setColour (lit ? ink() : (tinted ? lc : (isEnabled() ? ss::ui::text() : dim())));
        if (icon != noIcon) { drawIcon (g, getLocalBounds().toFloat().reduced (getHeight() * 0.22f), icon, lit ? ink() : (tinted ? lc : (isEnabled() ? ss::ui::text() : dim()))); return; }
        g.setFont (bigText ? heading (textSize) : body (textSize + 0.5f, true));
        g.drawText (lookText (getButtonText()), getLocalBounds().reduced (4, 0), juce::Justification::centred);
        return;
    }
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    juce::Colour fill = lit ? litColour : (tinted ? litColour.withAlpha (0.16f).overlaidWith (card().withAlpha (0.0f)) : control());
    if (! lit && over) fill = fill.brighter (0.08f);
    if (down) fill = fill.darker (0.1f);
    if (! dashed)
    {
        g.setColour (fill);
        g.fillRoundedRectangle (r, 5.0f);
    }
    g.setColour (lit ? litColour : (tinted ? litColour.withAlpha (0.55f) : line()));
    if (dashed)
    {
        juce::Path p;
        p.addRoundedRectangle (r, 6.0f);
        juce::Path d;
        const float dash[] { 4.0f, 3.0f };
        juce::PathStrokeType (1.0f).createDashedStroke (d, p, dash, 2);
        g.setColour (over ? ss::ui::text() : dim());
        g.fillPath (d);
    }
    else
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
    g.setColour (lit ? ink() : (tinted ? litColour : (isEnabled() ? ss::ui::text() : dim())));
    g.setFont (bigText ? heading (textSize) : mono (textSize));
    g.drawText (getButtonText(), getLocalBounds().reduced (4, 0), juce::Justification::centred);
}

// ---- PolarityButton -----------------------------------------------------------------------------------------------------------
// V15: under the mouse the wave swings over and back, the same movement as on a click; it always ends the way it stands
float PolarityButton::swing() const
{
    if (since < 0.0) return 1.0f; const double q = std::fmod ((juce::Time::getMillisecondCounterHiRes() - since) * 0.001, 1.6); auto s = [] (double x) { x = juce::jlimit (0.0, 1.0, x); return x * x * (3.0 - 2.0 * x); }; return (float) std::cos (juce::MathConstants<double>::pi * (s (q / 0.45) - s ((q - 0.85) / 0.45)));
}
void MatchButton::paintButton (juce::Graphics& g, bool, bool)   // 1795: the two bars, the quieter one grows as tall as the other, and the word under them
{
    auto r = getLocalBounds().toFloat(); const float q = near.shaped(), f = juce::jmax (q, flash.value), k = 1.62f, w = 5.0f * k, low = 7.0f * k, high = 17.0f * k, h1 = low + (high - low) * f; const auto W = paper(); g.setFont (body (size, true)); g.setColour (W.withAlpha (0.82f + 0.18f * q)); g.drawText ("Match", onLine (r, body (size, true), r.getBottom() - signFoot), juce::Justification::centred, false);
    const juce::Point<float> c (r.getCentreX(), signAt); const juce::Colour a = W.withAlpha (0.82f).interpolatedWith (mine.brighter (0.35f), f), b = W.withAlpha (0.82f).interpolatedWith (theirs.brighter (0.35f), f); const float foot = c.y + 10.5f * k;
    auto bar = [&] (float x, float h, juce::Colour col) { g.setColour (col); g.fillRoundedRectangle (x - w * 0.5f, foot - h, w, h, 1.6f * k); }; bar (c.x - 5.6f * k, leftMine ? h1 : high, a); bar (c.x + 5.6f * k, leftMine ? high : h1, b);
    g.setColour (W.withAlpha (0.30f + 0.60f * q)); for (float x = -11.0f * k; x < 11.0f * k; x += 5.6f * k) g.fillRoundedRectangle (c.x + x, foot - high - 3.4f * k, 3.2f * k, 1.4f * k, 0.7f * k);
}
void LinkButton::paintButton (juce::Graphics& g, bool, bool)
{
    shut.to (on ? 1.0f : 0.0f); const float q = near.shaped(), s = shut.shaped(); const auto c = getLocalBounds().toFloat().getCentre(); const auto ink = paper().withAlpha (0.45f + 0.5f * q).interpolatedWith (colour.brighter (0.3f), s); juce::Graphics::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::rotation (-0.62f, c.x, c.y));
    // two links: open they stand apart, closed they run through each other
    const float apart = 1.9f * (1.0f - s) - 0.6f * q * (1.0f - s), w = 10.4f, h = 6.2f, off = 4.0f + apart; const juce::PathStrokeType st (1.75f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); for (int e = -1; e <= 1; e += 2) { juce::Path p; p.addRoundedRectangle (juce::Rectangle<float> (w, h).withCentre ({ c.x + (float) e * off, c.y }), h * 0.5f); g.setColour (ink); g.strokePath (p, st); }
    if (s > 0.02f) { g.setColour (ink.withMultipliedAlpha (s)); g.drawLine (c.x - 3.2f, c.y, c.x + 3.2f, c.y, 1.75f); }
}
void PolarityButton::buttonStateChanged() { if (night() && isOver() && isEnabled() && since < 0.0) { since = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); } }
void PolarityButton::timerCallback() { const double q = std::fmod ((juce::Time::getMillisecondCounterHiRes() - since) * 0.001, 1.6); if ((! isOver() && q > 1.3) || ! isShowing()) { since = -1.0; stopTimer(); } repaint(); }
void PolarityButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    if (night())   // a sine with its faint mirror; flipped, lit
    {
        auto r = getLocalBounds().toFloat();
        flip.to (flipped ? 1.0f : 0.0f);
        const float k = flip.shaped(), h = juce::jmin (20.0f, r.getHeight());
        const auto box = juce::Rectangle<float> (h * 1.4f, h).withCentre (r.getCentre());
        const auto c = paper().withAlpha (over || down ? 1.0f : 0.88f).interpolatedWith (lookColour (litColour).brighter (0.3f), k);
        const float up = swing(); juce::Graphics::ScopedSaveState keep (g); if (up < 0.999f) g.addTransform (juce::AffineTransform::scale (1.0f, std::abs (up) < 0.04f ? 0.04f : up, box.getCentreX(), box.getCentreY()));
        if (k < 1.0f) drawOptionIcon (g, box, FlatButton::polMirror, c.withMultipliedAlpha (1.0f - k), false);
        if (k > 0.0f) drawOptionIcon (g, box, FlatButton::polMirror, c.withMultipliedAlpha (k), true);
        return;
    }
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    juce::Colour fill = flipped ? litColour.withAlpha (0.16f).overlaidWith (card().withAlpha (0.0f)) : control();
    if (over) fill = fill.brighter (0.08f);
    if (down) fill = fill.darker (0.1f);
    const float rad = lookId() ? juce::jmin (10.0f, r.getHeight() * 0.5f) : 5.0f;
    g.setColour (fill);
    g.fillRoundedRectangle (r, rad);
    g.setColour (flipped ? litColour.withAlpha (0.8f) : (lookId() ? (look().light ? juce::Colours::black.withAlpha (0.08f) : juce::Colours::white.withAlpha (0.07f)) : line()));
    g.drawRoundedRectangle (r, rad, 1.0f);
    // the wave (one cycle), upside down when flipped
    // the looks: a smaller, finer sign (a short wave and a slim arrow), centred
    const bool lk = lookId() != 0;
    auto icon = lk ? r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 22.0f, r.getHeight() * 0.82f), r.getHeight() * 0.34f)
                   : r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 16.0f, r.getHeight() * 1.2f), r.getHeight() * 0.5f);
    auto waveBox = icon.removeFromLeft (icon.getWidth() * (lk ? 0.66f : 0.64f));
    icon.removeFromLeft (icon.getWidth() * (lk ? 0.2f : 0.12f));
    juce::Path w;
    for (int i = 0; i <= 40; ++i)
    {
        const float t = (float) i / 40.0f;
        const float y = waveBox.getCentreY() - (flipped ? -1.0f : 1.0f) * std::sin (t * juce::MathConstants<float>::twoPi) * waveBox.getHeight() * 0.42f;
        const float x = waveBox.getX() + t * waveBox.getWidth();
        if (i == 0) w.startNewSubPath (x, y); else w.lineTo (x, y);
    }
    const auto col = flipped ? litColour : ss::ui::text();
    g.setColour (col);
    g.strokePath (w, juce::PathStrokeType (lk ? 1.5f : 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // the up / down arrow
    const float ax = icon.getCentreX(), top = icon.getY() - (lk ? 1.5f : 0.0f), bot = icon.getBottom() + (lk ? 1.5f : 0.0f), hw = lk ? 2.6f : icon.getWidth() * 0.45f;
    juce::Path a;
    a.startNewSubPath (ax, top); a.lineTo (ax, bot);
    a.startNewSubPath (ax - hw, top + hw); a.lineTo (ax, top); a.lineTo (ax + hw, top + hw);
    a.startNewSubPath (ax - hw, bot - hw); a.lineTo (ax, bot); a.lineTo (ax + hw, bot - hw);
    g.setColour (flipped ? litColour : dim());
    g.strokePath (a, juce::PathStrokeType (lk ? 1.3f : 1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// ---- Segmented ----------------------------------------------------------------------------------------------------------------
Segmented::Segmented (juce::StringArray o, juce::Colour c) : colour (c), options (std::move (o)) {}
void Segmented::paint (juce::Graphics& g)
{
    if (night())   // the chosen one lit, the rest plain words (no box)
    {
        if (column)
        {
            for (int i = 0; i < options.size(); ++i)
            {
                const auto s = nightSegment (i); drawLitWord (g, s, i < shown.size() ? shown[i] : lookText (options[i]), body (nightFont, true), juce::Justification::centredLeft, i == selected ? lookColour (colour).brighter (0.3f) : paper().withAlpha (0.42f), menuLit (colour), wordSide (*this, s.getCentreX()), light[i]);
            }
            return;
        }
        if (! signs.empty()) { for (int i = 0; i < juce::jmin (options.size(), (int) signs.size()); ++i) { const auto s = nightSegment (i); drawSignWord (g, signs[(size_t) i], s, i < shown.size() ? shown[i] : lookText (options[i]), nightFont, i == selected ? lookColour (colour).brighter (0.4f) : paper().withAlpha (0.48f), menuLit (colour), wordSide (*this, s.getCentreX()), light[i], signSize); } return; }
        if (aboveH > 0.0f)   // V20: a small picture over every word
        {
            for (int i = 0; i < options.size(); ++i) { const auto all = nightSegment (i); const auto ink = i == selected ? lookColour (colour).brighter (0.35f) : paper().withAlpha (0.56f + 0.34f * light[i].on); if (before) { const double t = sinceOver (light[i]); before (g, all.withHeight (aboveH), i, ink, light[i].on > 0.02f && t < 90.0 ? t : -1.0); } drawLitWord (g, all.withTrimmedTop (aboveH), i < shown.size() ? shown[i] : lookText (options[i]), body (nightFont, true), juce::Justification::centred, ink, menuLit (colour), wordSide (*this, all.getCentreX()), light[i]); }
            return;
        }
        if (beforeW > 0.0f)
        {
            for (int i = 0; i < options.size(); ++i) { const auto all = nightSegment (i), s = all.withTrimmedLeft (beforeW); const auto ink = i == selected ? lookColour (colour).brighter (0.35f) : paper().withAlpha (0.70f + 0.28f * light[i].on); if (before) { const double t = sinceOver (light[i]); before (g, all.withWidth (beforeW), i, ink, light[i].on > 0.02f && t < 90.0 ? t : -1.0); } drawLitWord (g, s, i < shown.size() ? shown[i] : lookText (options[i]), body (nightFont, true), juce::Justification::centredLeft, ink, menuLit (colour), wordSide (*this, s.getCentreX()), light[i]); }
            return;
        }
        for (int i = 0; i < options.size(); ++i)
            { const auto s = nightSegment (i); drawLitWord (g, s, i < shown.size() ? shown[i] : lookText (options[i]), body (nightFont, true), juce::Justification::centred, i == selected ? lookColour (colour).brighter (0.35f) : paper().withAlpha (0.5f), menuLit (colour), wordSide (*this, s.getCentreX()), light[i]); }
        return;
    }
    if (lookId() != 0)
    {
        const auto& l = look();
        auto r = getLocalBounds().toFloat();
        const float rad = juce::jmin (10.0f, r.getHeight() * 0.5f);
        g.setColour (l.light ? juce::Colour (0xffdcdee2) : field());
        g.fillRoundedRectangle (r, rad);
        g.setColour (l.light ? juce::Colours::black.withAlpha (0.05f) : juce::Colours::white.withAlpha (0.06f));
        g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
        const float w = (r.getWidth() - 6.0f) / (float) juce::jmax (1, options.size());
        const auto lc = whitePills() ? juce::Colour (0xffeeeeec) : lookColour (colour);
        for (int i = 0; i < options.size(); ++i)
        {
            auto b = juce::Rectangle<float> (r.getX() + 3.0f + w * (float) i, r.getY() + 3.0f, w, r.getHeight() - 6.0f);
            const bool on = i == selected;
            if (on)
            {
                if (l.light)
                {
                    g.setColour (juce::Colours::black.withAlpha (0.08f)); g.fillRoundedRectangle (b.translated (0.0f, 1.0f), rad - 3.0f);
                    g.setColour (juce::Colours::white); g.fillRoundedRectangle (b, rad - 3.0f);
                }
                else if (lookId() == 2)
                {
                    g.setColour (lc.withAlpha (0.2f)); g.fillRoundedRectangle (b, rad - 3.0f);
                    g.setColour (lc.withAlpha (0.55f)); g.drawRoundedRectangle (b.reduced (0.5f), rad - 3.0f, 1.0f);
                }
                else
                {
                    juce::ColourGradient fill (lc, b.getX(), b.getY(), lc.darker (0.12f), b.getX(), b.getBottom(), false);
                    g.setGradientFill (fill); g.fillRoundedRectangle (b, rad - 3.0f);
                }
            }
            g.setColour (on ? (l.light ? text() : (lookId() == 2 ? lc.brighter (0.3f) : ink())) : dim());
            g.setFont (body (12.0f, on));
            g.drawText (lookText (options[i]), b, juce::Justification::centred);
        }
        return;
    }
    auto r = getLocalBounds().toFloat();
    g.setColour (field());
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (line());
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    const float w = (r.getWidth() - 4.0f) / (float) juce::jmax (1, options.size());
    for (int i = 0; i < options.size(); ++i)
    {
        auto b = juce::Rectangle<float> (r.getX() + 2.0f + w * (float) i, r.getY() + 2.0f, w, r.getHeight() - 4.0f);
        if (i == selected) { g.setColour (colour); g.fillRoundedRectangle (b, 4.0f); }
        g.setColour (i == selected ? ink() : dim());
        g.setFont (mono (12.0f));
        g.drawText (options[i], b, juce::Justification::centred);
    }
}
void Segmented::mouseUp (const juce::MouseEvent& e)
{
    if (night())
    {
        for (int i = 0; i < options.size(); ++i) if (nightSegment (i).contains (e.position)) { light.press (i); setSelected (i, true); return; }
        return;
    }
    const float w = (float) getWidth() / (float) juce::jmax (1, options.size());
    setSelected (juce::jlimit (0, options.size() - 1, (int) ((float) e.x / w)), true);
}
void Segmented::setSelected (int s, bool notify)
{
    if (s == selected) return;
    if (night() && getParentComponent() != nullptr) getParentComponent()->repaint (getBounds().expanded (70));   // its halo is drawn by the parent
    selected = s;
    repaint();
    if (notify && onChange) onChange (s);
}

// ---- MixBar ---------------------------------------------------------------------------------------------------------------------
MixBar::MixBar() { setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); }
void MixBar::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    if (lookId() != 0)
    {
        const float rad = juce::jmin (10.0f, r.getHeight() * 0.5f);
        g.setColour (look().light ? juce::Colour (0xffdcdee2) : field());
        g.fillRoundedRectangle (r, rad);
        auto fillA = r.withWidth (r.getWidth() * (1.0f - value));
        g.setColour (lookColour (a).withAlpha (0.24f)); g.fillRoundedRectangle (fillA, rad);
        g.setColour (lookColour (b).withAlpha (0.24f)); g.fillRoundedRectangle (r.withLeft (fillA.getRight()), rad);
        g.setColour (text()); g.fillRoundedRectangle (fillA.getRight() - 1.0f, r.getY() + 4.0f, 2.0f, r.getHeight() - 8.0f, 1.0f);
        g.setFont (body (11.5f, true));
        const int pb = juce::roundToInt (value * 100.0f);
        g.drawText ("A " + juce::String (100 - pb) + "  /  " + juce::String (pb) + " B", getLocalBounds(), juce::Justification::centred);
        return;
    }
    g.setColour (field());
    g.fillRoundedRectangle (r, 5.0f);
    auto fillA = r.withWidth (r.getWidth() * (1.0f - value));
    g.setColour (a.withAlpha (0.35f));
    g.fillRoundedRectangle (fillA, 5.0f);
    g.setColour (b.withAlpha (0.35f));
    g.fillRoundedRectangle (r.withLeft (fillA.getRight()), 5.0f);
    g.setColour (line());
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    g.setColour (text());
    g.fillRect (fillA.getRight() - 1.0f, r.getY() + 2.0f, 2.0f, r.getHeight() - 4.0f);
    g.setFont (mono (11.0f));
    const int pb = juce::roundToInt (value * 100.0f);
    g.drawText ("A " + juce::String (100 - pb) + " / " + juce::String (pb) + " B", getLocalBounds(), juce::Justification::centred);
}
void MixBar::mouseDrag (const juce::MouseEvent&)
{
    const auto p = getMouseXYRelative();
    value = juce::jlimit (0.0f, 1.0f, (float) p.x / (float) juce::jmax (1, getWidth()));
    repaint();
    if (onChange) onChange (value);
}

// ---- SwitchCard ------------------------------------------------------------------------------------------------------------------
SwitchCard::SwitchCard (const juce::String& t, juce::Colour c) : title (t), colour (c) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
void SwitchCard::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (on ? colour.withAlpha (0.12f).overlaidWith (juce::Colours::transparentBlack) : control());
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (on ? colour.withAlpha (0.55f) : line());
    g.drawRoundedRectangle (r, 8.0f, 1.0f);
    auto sw = juce::Rectangle<float> (r.getX() + 12.0f, r.getCentreY() - 10.0f, 36.0f, 20.0f);
    g.setColour (on ? colour : line());
    g.fillRoundedRectangle (sw, 10.0f);
    g.setColour (ink());
    g.fillEllipse (on ? sw.getRight() - 17.0f : sw.getX() + 3.0f, sw.getY() + 3.0f, 14.0f, 14.0f);
    auto t = r.withTrimmedLeft (58.0f).reduced (0.0f, 6.0f);
    g.setColour (text());
    g.setFont (body (14.0f, true));
    g.drawText (title, t.removeFromTop (t.getHeight() * 0.55f), juce::Justification::bottomLeft);
    g.setColour (dim());
    g.setFont (mono (11.0f));
    g.drawText (detail, t, juce::Justification::topLeft);
}
void SwitchCard::mouseUp (const juce::MouseEvent& e)
{
    if (! getLocalBounds().contains (e.getPosition())) return;
    on = ! on;
    repaint();
    if (onChange) onChange (on);
}

// ---- WaveView ------------------------------------------------------------------------------------------------------------------
namespace
{
juce::Colour mixTo (juce::Colour c, juce::Colour to, float amount) { return c.interpolatedWith (to, amount); }
juce::String msLabel (double ms)
{
    const double a = std::abs (ms);
    return juce::String (ms, a < 10 ? 3 : (a < 100 ? 2 : 1)) + " ms";
}
}

// The tools of a selection (V17, his pick 1585): two columns of five beside it, on the side chosen in the settings (on the other one where there is no room), an arrow under them that rolls them up.
// The signs do what they stand for under the mouse. It lies over the whole waveform, but only the signs take the mouse. The right-click on a selection opens these same tools, no second menu.
struct WaveView::EditBar final : public juce::Component, public juce::SettableTooltipClient, public juce::Timer
{
    static constexpr int count = 10, fold = 10;
    struct Tool { const char* name; int sign, command; const char* tip; };
    static const Tool& tool (int i)
    {
        static const Tool t[count] { { "Cut", 0, cut, "Cut  (Cmd+X)" }, { "Copy", 1, copy, "Copy  (Cmd+C)" }, { "Paste", 2, paste, "Paste over the selection  (Cmd+V)" }, { "Duplicate", 3, duplicate, "Duplicate: a copy right after it  (Cmd+D)" }, { "Delete", 4, remove, "Delete  (Backspace)" },
                                     { "Silence", 5, silence, "Silence" }, { "Reverse", 8, reverse, "Reverse: it plays backwards" }, { "Fade in", 6, fadeIn, "Fade in across the selection" }, { "Fade out", 7, fadeOut, "Fade out across the selection" }, { "Zoom in", 10, zoomToSelection, "Zoom in on the selection" } }; return t[i];
    }
    static juce::Array<EditBar*>& all() { static juce::Array<EditBar*> a; return a; }
    explicit EditBar (WaveView& o) : owner (o) { setPaintingIsUnclipped (true); lights.area = [this] { return rows.getSmallestIntegerContainer().expanded (18, 8).getIntersection (getLocalBounds()); }; all().add (this); roll = rolled() ? 0.0f : 1.0f; }
    ~EditBar() override { all().removeFirstMatchingValue (this); }
    // rolled up: the same for all three waveforms, and next time too. peek: the right-click opened them, for this selection only
    static bool rolled() { return prefs().getBoolValue ("toolsHidden", false); }
    bool isOpen() const { return ! rolled() || peek; }
    static void setRolled (bool r) { prefs().setValue ("toolsHidden", r); prefs().saveIfNeeded(); for (auto* b : all()) { b->peek = false; b->go(); } }
    void setPeek (bool p) { if (peek == p) return; peek = p; go(); }
    void rightClicked() { if (! isOpen()) setPeek (true); else { shownOff = juce::Time::getMillisecondCounterHiRes() * 0.001; go(); } }     // (they are there already: every sign shows once what it does)
    void go() { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); }
    bool can (int i) const { return i == fold || tool (i).command != paste || (owner.canPaste != nullptr && owner.canPaste()); }
    void place()
    {
        const auto r = owner.plotArea(); const float k = editBarSize, h = r.getHeight() - 10.0f, foot = r.getHeight() >= 90.0f ? 54.0f : 4.0f; cw = 68.0f * k; foldH = 42.0f * k; ch = juce::jmax (16.0f, juce::jmin (k * juce::jmin (62.0f, (h - 54.0f) / 5.0f), (r.getHeight() - 8.0f - foot - foldH) / 5.0f)); names = ch >= 33.0f; size = 12.0f * k; sign = juce::jmin (27.0f * k, names ? ch * 0.46f : ch * 0.80f);
        const float x0 = owner.sampleToX (owner.selStart), x1 = owner.sampleToX (owner.selEnd), wide = 2.0f * cw, left = juce::jmin (x0, r.getWidth()) - 12.0f - wide, right = juce::jmax (x1, 0.0f) + 12.0f; const bool goesLeft = left >= 2.0f, goesRight = right + wide <= r.getWidth() - 2.0f, wantsRight = prefs().getBoolValue ("toolsRight", false);
        const float x = wantsRight ? goesRight ? right : goesLeft ? left : juce::jmin (r.getWidth(), x1) - 10.0f - wide : goesLeft ? left : goesRight ? right : juce::jmax (0.0f, x0) + 10.0f;     // (no room beside it: just inside it)
        for (int i = 0; i < count; ++i) cell[i] = { x + cw * (float) (i / 5), r.getY() + 8.0f + ch * (float) (i % 5), cw, ch }; cell[fold] = { x, r.getY() + 8.0f + ch * 5.0f, wide, foldH }; rows = cell[0].getUnion (cell[fold]);
    }
    float lifted() const { const float t = roll * roll * (3.0f - 2.0f * roll); return -ch * 5.0f * (1.0f - t); }
    juce::Font font() const { return body (size, true); }
    void appear (bool now) { if (now == shown) return; shown = now; if (now) { setVisible (true); over = -1; } else { peek = false; setOver (-1); } go(); }
    void timerCallback() override
    {
        const double n = juce::Time::getMillisecondCounterHiRes(); const float d = (float) juce::jlimit (0.0, 0.05, (n - last) * 0.001); last = n; in = juce::jlimit (0.0f, 1.0f, in + (shown ? d / 0.34f : -d / 0.18f)); const float want = isOpen() ? 1.0f : 0.0f; roll = want > roll ? juce::jmin (want, roll + d / 0.42f) : juce::jmax (want, roll - d / 0.42f); if (! shown && in <= 0.0f) roll = want;
        if (in <= 0.0f && ! shown) setVisible (false); if (((shown && in >= 1.0f) || (! shown && in <= 0.0f)) && juce::approximatelyEqual (roll, want) && n * 0.001 - shownOff > 1.2) stopTimer(); repaint(); if (auto* p = getParentComponent()) p->repaint();
    }
    void settle() { in = shown ? 1.0f : 0.0f; roll = isOpen() ? 1.0f : 0.0f; shownOff = -10.0; setVisible (shown); stopTimer(); repaint(); }
    juce::Colour tint() const { return owner.signColour.isTransparent() ? owner.colour : owner.signColour; }   // (781 to 783) Sound A: its colour, Sound B: its, the combined or blended sound: that one's
    static void paintTool (juce::Graphics& g, juce::Component& c, juce::Rectangle<float> r, const char* name, int which, float sign, float size, bool names, juce::Colour part, bool ok, const WordLight& l, float late, float act)
    {
        const float o = ok ? l.on * l.on * (3.0f - 2.0f * l.on) : 0.0f, flash = ok ? std::exp ((float) -sinceClick (l) / 0.40f) : 0.0f, all = names ? sign + 2.0f + size : sign, top = r.getCentreY() - 0.5f * all; const auto ink = paper().withAlpha (late * (ok ? 0.86f + 0.14f * o : 0.30f)).interpolatedWith (part.withAlpha (late), flash), z = part.withAlpha (late * (ok ? 0.95f : 0.36f));
        drawEditSign (g, which, { r.getCentreX(), top + 0.5f * sign }, sign * (1.0f + 0.10f * o), ink, z, ok && l.over ? (float) juce::jlimit (0.0, 1.0, (sinceOver (l) - 0.05) / 0.45) : act); if (! names) return;
        const auto wordAt = juce::Rectangle<float> (r.getWidth() + 8.0f, size * 1.5f).withCentre ({ r.getCentreX(), top + all - 0.5f * size + 1.0f }); if (ok) drawLitWord (g, wordAt, name, body (size, true), juce::Justification::centred, paper().withAlpha (0.82f * late), part.withAlpha (late), wordSide (c, r.getCentreX()), l); else { g.setFont (body (size, true)); g.setColour (paper().withAlpha (0.30f * late)); g.drawText (name, wordAt, juce::Justification::centred, false); }
    }
    static void behind (juce::Graphics& g, juce::Rectangle<float> r, float a)   // the wave steps back behind them, softly at both sides
    {
        const auto dark = display(); const float e = 14.0f / (r.getWidth() + 28.0f); juce::ColourGradient z (dark.withAlpha (0.0f), r.getX() - 14.0f, 0, dark.withAlpha (0.0f), r.getRight() + 14.0f, 0, false); z.addColour (e, dark.withAlpha (0.90f * a)); z.addColour (1.0f - e, dark.withAlpha (0.90f * a)); g.setGradientFill (z); g.fillRect (r.expanded (14.0f, 0));
    }
    void paint (juce::Graphics& g) override
    {
        const float a = in * in * (3.0f - 2.0f * in), t = roll * roll * (3.0f - 2.0f * roll), drop = 1.0f - std::pow (1.0f - in, 3.0f); owner.drawSelected (g, a); const auto see = rows.withHeight ((ch * 5.0f * t + foldH) * drop); behind (g, see, a);
        juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (see.expanded (14.0f, 0).withTop (see.getY() - 4.0f).getSmallestIntegerContainer()); const float up = lifted() - (ch * 5.0f + foldH) * (1.0f - drop); const auto part = menuLit (tint()); const double off = juce::Time::getMillisecondCounterHiRes() * 0.001 - shownOff;
        if (t > 0.0f) for (int i = 0; i < count; ++i) paintTool (g, *this, cell[i].translated (0, up), tool (i).name, tool (i).sign, sign, size, names, part, can (i), lights[i], a, (float) juce::jlimit (0.0, 1.0, (off - 0.03 * i) / 0.45));
        const auto f = cell[fold].translated (0, up); const auto& l = lights[fold]; const float o = l.on * l.on * (3.0f - 2.0f * l.on), k = 1.2f * editBarSize * (1.0f + 0.12f * o), way = 2.0f * t - 1.0f, y = f.getY() + 14.0f * editBarSize; juce::Path p; p.startNewSubPath (f.getCentreX() - 6.0f * k, y + 3.2f * k * way); p.lineTo (f.getCentreX(), y - 3.2f * k * way); p.lineTo (f.getCentreX() + 6.0f * k, y + 3.2f * k * way);
        g.setColour (paper().withAlpha (0.92f * a)); g.strokePath (p, juce::PathStrokeType (1.9f * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); drawLitWord (g, juce::Rectangle<float> (f.getWidth(), size * 1.6f).withCentre ({ f.getCentreX(), y + 17.0f * editBarSize }), roll > 0.5f ? "Hide" : "Show", font(), juce::Justification::centred, paper().withAlpha (0.82f * a), part.withAlpha (a), wordSide (*this, f.getCentreX()), l);
    }
    int itemAt (juce::Point<float> p) const { p.y -= lifted(); if (cell[fold].contains (p)) return fold; if (roll > 0.9f) for (int i = 0; i < count; ++i) if (cell[i].contains (p)) return i; return -1; }
    bool hitTest (int x, int y) override { return shown && itemAt ({ (float) x, (float) y }) >= 0; }
    void setOver (int i) { if (i == over) return; over = i; lights.over (i >= 0 && can (i) ? i : -1); setTooltip (i == fold ? isOpen() ? "Roll the tools up. A right-click on the selection brings them back" : "Show the tools" : i >= 0 ? tool (i).tip : ""); setMouseCursor (i >= 0 && can (i) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseMove (const juce::MouseEvent& e) override { setOver (itemAt (e.position)); }
    void mouseExit (const juce::MouseEvent&) override { setOver (-1); }
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { owner.showMenu(); return; } pressed = itemAt (e.position); if (pressed >= 0 && can (pressed)) lights.press (pressed); }
    void mouseUp (const juce::MouseEvent& e) override { const int i = itemAt (e.position), was = std::exchange (pressed, -1); if (i < 0 || i != was || ! can (i)) return; if (i < fold) owner.editCommand (tool (i).command); else { setRolled (isOpen()); setOver (-1); } }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { owner.mouseWheelMove (e.getEventRelativeTo (&owner), w); }
    void mouseMagnify (const juce::MouseEvent& e, float s) override { owner.mouseMagnify (e.getEventRelativeTo (&owner), s); }
    WaveView& owner; WordLights lights { *this, count + 1 }; juce::Rectangle<float> cell[count + 1], rows; float cw = 54.0f, ch = 50.0f, foldH = 34.0f, size = 9.6f, sign = 21.0f, in = 0.0f, roll = 1.0f; bool names = true, shown = false, peek = false; int over = -1, pressed = -1; double last = 0.0, shownOff = -10.0;
};
// The right-click where nothing is selected (V17, 1585): the few things that work there, small, in one column at the mouse
struct WaveView::QuickBar final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
    struct Item { juce::String name; int sign; bool can; std::function<void()> run; juce::String tip; };
    explicit QuickBar (WaveView& o) : owner (o) { setPaintingIsUnclipped (true); setWantsKeyboardFocus (false); }
    ~QuickBar() override { stopTimer(); }
    void open (juce::Point<float> at, std::vector<Item> list)
    {
        items = std::move (list); const float k = WaveView::editBarSize; cw = 82.0f * k; ch = 58.0f * k; const auto r = owner.plotArea(); const float w = cw, h = ch * (float) items.size(); float x = at.x + 10.0f, y = at.y + 4.0f; if (x + w > r.getRight() - 14.0f) x = at.x - 12.0f - w; if (y + h > r.getBottom() - 6.0f) y = r.getBottom() - 6.0f - h;
        box = { juce::jmax (r.getX() + 14.0f, x), juce::jmax (r.getY() + 6.0f, y), w, h }; closing = false; over = pressed = -1; setBounds (owner.getLocalBounds()); setVisible (true); toFront (false); lights.over (-1); last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); repaint();
    }
    void close() { if (! isVisible() || closing) return; closing = true; last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); }
    juce::StringArray names() const { juce::StringArray n; for (auto& i : items) n.add (i.name); return n; }
    bool isOpen() const { return isVisible() && ! closing; }
    juce::Rectangle<float> cell (int i) const { return { box.getX(), box.getY() + ch * (float) i, cw, ch }; }
    int itemAt (juce::Point<float> p) const { for (int i = 0; i < (int) items.size(); ++i) if (cell (i).contains (p)) return i; return -1; }
    void timerCallback() override
    {
        const double n = juce::Time::getMillisecondCounterHiRes(); const float d = (float) juce::jlimit (0.0, 0.05, (n - last) * 0.001); last = n; in = juce::jlimit (0.0f, 1.0f, in + (closing ? -d / 0.14f : d / 0.22f)); if (closing && in <= 0.0f) { stopTimer(); setVisible (false); closing = false; return; }
        if (in >= 1.0f && ! closing) stopTimer(); repaint();
    }
    void settle() { if (! closing) in = 1.0f; repaint(); }
    void paint (juce::Graphics& g) override
    {
        const float a = in * in * (3.0f - 2.0f * in); EditBar::behind (g, box.expanded (0, 5), a); const auto part = menuLit (owner.editBar->tint()); const float k = WaveView::editBarSize; for (int i = 0; i < (int) items.size(); ++i) EditBar::paintTool (g, *this, cell (i), items[(size_t) i].name.toRawUTF8(), items[(size_t) i].sign, 26.0f * k, 12.0f * k, true, part, items[(size_t) i].can, lights[i], a, 1.0f);
    }
    void setOver (int i) { if (i == over) return; over = i; const bool ok = i >= 0 && items[(size_t) i].can; lights.over (ok ? i : -1); setTooltip (i >= 0 ? items[(size_t) i].tip : ""); setMouseCursor (ok ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseMove (const juce::MouseEvent& e) override { setOver (itemAt (e.position)); if (! box.expanded (110.0f).contains (e.position)) close(); }     // (the mouse has gone somewhere else)
    void mouseExit (const juce::MouseEvent& e) override { setOver (-1); if (! getLocalBounds().contains (e.getPosition())) close(); }
    void mouseDown (const juce::MouseEvent& e) override { pressed = itemAt (e.position); if (pressed < 0) { close(); if (e.mods.isPopupMenu()) owner.mouseDown (e.getEventRelativeTo (&owner)); } else if (items[(size_t) pressed].can) lights.press (pressed); }
    void mouseUp (const juce::MouseEvent& e) override { const int i = itemAt (e.position); if (i < 0 || i != std::exchange (pressed, -1) || ! items[(size_t) i].can) return; const auto run = items[(size_t) i].run; close(); if (run) run(); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { close(); owner.mouseWheelMove (e.getEventRelativeTo (&owner), w); }
    WaveView& owner; WordLights lights { *this, 5 }; std::vector<Item> items; juce::Rectangle<float> box; float cw = 66.0f, ch = 46.0f, in = 0.0f; bool closing = false; int over = -1, pressed = -1; double last = 0.0;
};
// (903) four small columns: From, To, Length (in the sound's colour) and Samples, on the foot of the waveform, which steps back for them. V17: always in the middle of the view, wherever the selection and its tools are
juce::Rectangle<float> WaveView::foldBox() const
{
    const auto r = plotArea(); if (! hasSelection() || r.getHeight() < 90.0f) return {}; 
    const juce::String what[] { msLabel (selStart / rate * 1000.0), msLabel (selEnd / rate * 1000.0), msLabel ((selEnd - selStart) / rate * 1000.0), juce::String (juce::roundToInt (selEnd - selStart)) }; float all = 0.0f; for (int i = 0; i < 4; ++i) all += juce::jmax (i < 3 ? 64.0f : 50.0f, juce::GlyphArrangement::getStringWidth (body (14.5f, true), what[i])); const float wide = all + 3.0f * juce::jlimit (8.0f, 22.0f, (r.getWidth() - 24.0f - all) / 3.0f);
    return { juce::jmax (12.0f, 0.5f * (r.getWidth() - wide)) - 44.0f, r.getBottom() - (folded ? 30.0f : 50.0f), 34.0f, folded ? 30.0f : 50.0f };
}
void WaveView::drawSelected (juce::Graphics& g, float a) const
{
    if (! hasSelection() || a <= 0.0f) return; const auto r = plotArea(); if (r.getHeight() < 90.0f) return; const auto dark = display(); const float top = r.getBottom() - 54.0f;
    const float x0 = sampleToX (selStart), x1 = sampleToX (selEnd);
    const char* const head[] { "From", "To", "Length", "Samples" }; const juce::String what[] { msLabel (selStart / rate * 1000.0), msLabel (selEnd / rate * 1000.0), msLabel ((selEnd - selStart) / rate * 1000.0), juce::String (juce::roundToInt (selEnd - selStart)) }; const auto small = body (13.0f), big = body (14.5f, true); float w[4], all = 0.0f;
    for (int i = 0; i < 4; ++i) { w[i] = juce::jmax (i < 3 ? 64.0f : 50.0f, juce::jmax (juce::GlyphArrangement::getStringWidth (small, head[i]), juce::GlyphArrangement::getStringWidth (big, what[i]))); all += w[i]; } const float gap = juce::jlimit (8.0f, 22.0f, (r.getWidth() - 24.0f - all) / 3.0f), wide = all + 3.0f * gap;
    const auto fold = foldBox(); auto arrow = [&] (bool up) { const auto c = fold.getCentre(); const float d = up ? -1.0f : 1.0f; juce::Path p; p.startNewSubPath (c.x - 6.0f, c.y - 3.0f * d); p.lineTo (c.x, c.y + 3.0f * d); p.lineTo (c.x + 6.0f, c.y - 3.0f * d); g.setColour (paper().withAlpha (0.80f * a)); g.strokePath (p, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
    if (folded) { g.setColour (dark.withAlpha (0.94f * a)); g.fillRoundedRectangle (fold, 8.0f); arrow (true); return; }
    float x = juce::jmax (12.0f, 0.5f * (r.getWidth() - wide)); const auto own = menuLit (signColour.isTransparent() ? colour : signColour);
    { const auto box = juce::Rectangle<float> (x - 48.0f, r.getBottom() - 50.0f, wide + 60.0f, 50.0f); g.setColour (dark.withAlpha (0.94f * a)); g.fillRoundedRectangle (box, 9.0f); arrow (false); }   // (V20: only as wide as the words, the waveform goes on beside it)
    for (const float e : { x0, x1 }) { g.setColour (paper().withAlpha (0.95f * a)); g.fillRect (juce::Rectangle<float> (e - 1.0f, top - 24.0f, 2.0f, 28.0f).getIntersection (r)); }   // (its two edges end over the words)
    for (int i = 0; i < 4; ++i) { g.setFont (small); g.setColour (paper().withAlpha (0.50f * a)); g.drawText (head[i], juce::Rectangle<float> (x, r.getBottom() - 45.0f, w[i] + 6.0f, 18.0f), juce::Justification::centredLeft, false); g.setFont (big); g.setColour ((i == 2 ? own : paper().withAlpha (0.95f)).withMultipliedAlpha (a)); g.drawText (what[i], juce::Rectangle<float> (x, r.getBottom() - 27.0f, w[i] + 8.0f, 21.0f), juce::Justification::centredLeft, false); x += w[i] + gap; }
}
float WaveView::editBarSize = 0.80f;   // (1585: 20 % smaller than in the first drawing)
 juce::Component& WaveView::editBarForTests() { editBar->place(); editBar->settle(); return *editBar; }
juce::Rectangle<float> WaveView::editSignForTests (int i) const { return editBar->cell[juce::jlimit (0, 10, i)].translated (0, editBar->lifted()); }
juce::Component& WaveView::quickBarForTests() { quickBar->settle(); return *quickBar; }
bool WaveView::isQuickBarOpen() const { return quickBar != nullptr && quickBar->isOpen(); }
juce::Rectangle<float> WaveView::quickItemForTests (int i) const { return quickBar->cell (i); } juce::StringArray WaveView::quickNamesForTests() const { return quickBar->names(); }
bool WaveView::toolsOpen() const { return editBar->isOpen(); }
void WaveView::setToolsHidden (bool h) { EditBar::setRolled (h); }

WaveView::WaveView()
{
    setMouseCursor (juce::MouseCursor::IBeamCursor);
    setWantsKeyboardFocus (true);
    editBar = std::make_unique<EditBar> (*this);
    addChildComponent (*editBar); quickBar = std::make_unique<QuickBar> (*this); addChildComponent (*quickBar);
    setTooltip ("Drag to select  |  scroll or pinch to zoom  |  Option + scroll: taller  |  Cmd + drag or the ruler: move  |  click a line, then arrow keys: next zero crossing  |  right-click for edits");
    vblank = std::make_unique<juce::VBlankAttachment> (this, [this] (double t) { frame (t); });
}
void WaveView::syncGlide()
{
    // a list that changed length starts where it is (nothing to glide from)
    auto sync = [] (std::vector<double>& g, size_t n, auto target) { if (g.size() != n) { g.resize (n); for (size_t i = 0; i < n; ++i) g[i] = target (i); } };
    sync (gMarker, markers.size(), [this] (size_t i) { return markers[i].pos; });
    sync (gShadeFrom, shades.size(), [this] (size_t i) { return shades[i].from; });
    sync (gShadeTo, shades.size(), [this] (size_t i) { return shades[i].to; });
    sync (gFadeFrom, fades.size(), [this] (size_t i) { return fades[i].from; });
    sync (gFadeTo, fades.size(), [this] (size_t i) { return fades[i].to; });
    if (isInteracting())   // a drag follows the mouse exactly
    {
        for (size_t i = 0; i < markers.size(); ++i) gMarker[i] = markers[i].pos;
        for (size_t i = 0; i < shades.size(); ++i) { gShadeFrom[i] = shades[i].from; gShadeTo[i] = shades[i].to; }
        for (size_t i = 0; i < fades.size(); ++i) { gFadeFrom[i] = fades[i].from; gFadeTo[i] = fades[i].to; }
    }
}
bool WaveView::glideMoving() const
{
    const double eps = (viewEnd - viewStart) / juce::jmax (1, getWidth()) * 0.15;   // a sixth of a pixel
    for (size_t i = 0; i < gMarker.size() && i < markers.size(); ++i) if (std::abs (gMarker[i] - markers[i].pos) > eps) return true;
    for (size_t i = 0; i < gShadeFrom.size() && i < shades.size(); ++i) if (std::abs (gShadeFrom[i] - shades[i].from) > eps || std::abs (gShadeTo[i] - shades[i].to) > eps) return true;
    for (size_t i = 0; i < gFadeFrom.size() && i < fades.size(); ++i) if (std::abs (gFadeFrom[i] - fades[i].from) > eps || std::abs (gFadeTo[i] - fades[i].to) > eps) return true;
    return false;
}
void WaveView::frame (double t)
{
    const double dt = lastFrame > 0 ? juce::jlimit (0.0, 0.1, t - lastFrame) : 1.0 / 60.0;
    lastFrame = t;
    syncGlide();
    if (glideMoving())
    {
        const double k = 1.0 - std::exp (-dt * 24.0);   // most of the way in ~90 ms, eased
        for (size_t i = 0; i < markers.size(); ++i) gMarker[i] += (markers[i].pos - gMarker[i]) * k;
        for (size_t i = 0; i < shades.size(); ++i) { gShadeFrom[i] += (shades[i].from - gShadeFrom[i]) * k; gShadeTo[i] += (shades[i].to - gShadeTo[i]) * k; }
        for (size_t i = 0; i < fades.size(); ++i) { gFadeFrom[i] += (fades[i].from - gFadeFrom[i]) * k; gFadeTo[i] += (fades[i].to - gFadeTo[i]) * k; }
        repaint();
    }
    if (gGain != gain) { gGain += (gain - gGain) * (float) (1.0 - std::exp (-dt * 14.0)); if (std::abs (gGain - gain) < 0.002f * juce::jmax (0.05f, gain)) gGain = gain; repaint(); }
    if (prevAlpha > 0.0f)
    {
        prevAlpha = juce::jmax (0.0f, prevAlpha - (float) (dt / 0.1));   // the old waveform fades out over 100 ms
        if (prevAlpha <= 0.0f) prevLayer = {};
        repaint();
    }
    if (animating)
    {
        const double k = 1.0 - std::exp (-dt * 22.0);
        const double s = viewStart + (animStart - viewStart) * k, e = viewEnd + (animEnd - viewEnd) * k;
        const double span = juce::jmax (1.0, animEnd - animStart);
        if (std::abs (s - animStart) < span * 0.002 && std::abs (e - animEnd) < span * 0.002) { animating = false; setView (animStart, animEnd); }
        else setView (s, e);
    }
    if (onFrame) onFrame();
}
void WaveView::zoomStep (double factor)
{
    const double from = animating ? animStart : viewStart, to = animating ? animEnd : viewEnd;
    const double centre = hasSelection() && factor < 1.0 ? (selStart + selEnd) * 0.5 : (from + to) * 0.5;
    const double span = (to - from) * factor;
    setViewAnimated (centre - span * 0.5, centre + span * 0.5);
}
void WaveView::stepMarker (int direction)
{
    if (selectedMarker < 0 || selectedMarker >= (int) markers.size() || monoData.size() < 2) return;
    auto& m = markers[(size_t) selectedMarker];
    const int n = (int) monoData.size();
    int i = juce::jlimit (0, n - 2, (int) std::round (m.pos) + direction);
    for (; i > 0 && i < n - 1; i += direction)
    {
        const float a = monoData[(size_t) i], b = monoData[(size_t) i + 1];
        if ((a <= 0.0f && b > 0.0f) || (a >= 0.0f && b < 0.0f)) { i = std::abs (a) <= std::abs (b) ? i : i + 1; break; }
    }
    if (std::abs (i - m.pos) < 0.5) i = juce::jlimit (0, n - 1, i + direction);
    m.pos = i;
    if (sampleToX (i) < 0 || sampleToX (i) > getWidth()) { const double span = viewEnd - viewStart; setViewAnimated (i - span * 0.5, i + span * 0.5); }
    repaint();
    if (onMarkerMoved) onMarkerMoved (selectedMarker, i);
}
void WaveView::setMix (std::shared_ptr<const std::vector<float>> w, juce::Colour a, juce::Colour b)
{
    if (w == mixWeights && a == mixA && b == mixB) return;
    mixWeights = std::move (w);
    mixA = a; mixB = b;
    mixPrefix.clear();
    if (mixWeights != nullptr)
    {
        mixPrefix.resize (mixWeights->size() + 1, 0.0);
        for (size_t i = 0; i < mixWeights->size(); ++i) mixPrefix[i + 1] = mixPrefix[i] + (*mixWeights)[i];
    }
    ++dataVersion;
    repaint();
}
float WaveView::mixAt (double from, double to) const
{
    if (mixPrefix.size() < 2 || audio == nullptr) return 0.5f;
    // the weights may be at another length than the audio (edits): stretch to fit
    const double k = (double) (mixPrefix.size() - 1) / juce::jmax (1, audio->getNumSamples());
    const int i0 = juce::jlimit (0, (int) mixPrefix.size() - 2, (int) (from * k));
    const int i1 = juce::jlimit (i0 + 1, (int) mixPrefix.size() - 1, (int) std::ceil (to * k));
    return (float) ((mixPrefix[(size_t) i1] - mixPrefix[(size_t) i0]) / (i1 - i0));
}
void WaveView::setViewAnimated (double s, double e)
{
    const double total = audio != nullptr ? (double) audio->getNumSamples() : 1.0;
    const double span = juce::jlimit (6.0, juce::jmax (6.0, total), e - s);
    s = juce::jlimit (0.0, juce::jmax (0.0, total - span), s);
    animStart = s; animEnd = s + span;
    animating = true;
}
WaveView::~WaveView() = default;

void WaveView::setAudio (const juce::AudioBuffer<float>* a, double sr)
{
    const bool wasEmpty = audio == nullptr || audio->getNumSamples() == 0;
    // the peaks are rebuilt only when the buffer is another one, or its length or content changed
    auto monoAt = [] (const juce::AudioBuffer<float>* b, int i)
    {
        float v = 0.0f;
        for (int ch = 0; ch < b->getNumChannels(); ++ch) v += b->getSample (ch, i) / (float) juce::jmax (1, b->getNumChannels());
        return v;
    };
    bool same = a == audio && a != nullptr && ! monoData.empty() && (int) monoData.size() == a->getNumSamples();
    if (same)
        for (int k = 1; k < 8 && same; ++k)
        {
            const int i = (int) ((juce::int64) a->getNumSamples() * k / 8);
            same = monoData[(size_t) i] == monoAt (a, i);
        }
    audio = a;
    rate = sr;
    if (! same) rebuildPeaks();
    const double total = audio != nullptr ? (double) audio->getNumSamples() : 0.0;
    if (audio == nullptr || total <= 0) { clearSelection(); repaint(); return; }
    if (wasEmpty) showAll();
    else setView (viewStart, viewEnd);   // kept, inside the new length
    if (selEnd > total) { selEnd = total; if (selStart >= selEnd) clearSelection(); }
    repaint();
}
void WaveView::rebuildPeaks()
{
    ++dataVersion;
    monoData.clear(); peaks.clear();
    if (audio == nullptr || audio->getNumSamples() == 0) return;
    const int n = audio->getNumSamples(), chans = juce::jmax (1, audio->getNumChannels());
    monoData.assign ((size_t) n, 0.0f);
    for (int ch = 0; ch < audio->getNumChannels(); ++ch)
    {
        const auto* d = audio->getReadPointer (ch);
        for (int i = 0; i < n; ++i) monoData[(size_t) i] += d[i] / (float) chans;
    }
    peaks.reserve ((size_t) (n / 64 + 1));
    for (int b = 0; b < n; b += 64)
    {
        Peak p { 1.0e9f, -1.0e9f, 0.0f };
        for (int i = b; i < juce::jmin (n, b + 64); ++i) { const float v = monoData[(size_t) i]; p.lo = juce::jmin (p.lo, v); p.hi = juce::jmax (p.hi, v); p.sq += v * v; }
        peaks.push_back (p);
    }
}
float WaveView::sampleAt (int i) const
{
    return (i < 0 || i >= (int) monoData.size()) ? 0.0f : monoData[(size_t) i];
}
float WaveView::sincAt (double pos) const
{
    // a band-limited value between samples (Blackman-windowed sinc, 9 taps each side): the smooth line a DAW draws
    const int i = (int) std::floor (pos);
    const double f = pos - i;
    if (f < 1.0e-7) return sampleAt (i);
    double s = 0;
    for (int k = -8; k <= 9; ++k)
    {
        const double x = f - k;
        const double w = 0.42 + 0.5 * std::cos (juce::MathConstants<double>::pi * x / 9.5) + 0.08 * std::cos (2.0 * juce::MathConstants<double>::pi * x / 9.5);
        s += sampleAt (i + k) * std::sin (juce::MathConstants<double>::pi * x) / (juce::MathConstants<double>::pi * x) * w;
    }
    return (float) s;
}
void WaveView::showAll()
{
    animating = false;
    viewStart = 0;
    viewEnd = audio != nullptr ? juce::jmax (64, audio->getNumSamples()) : 1;
    placeEditBar();
    repaint();
    if (onViewChanged) onViewChanged();
}
void WaveView::setView (double s, double e)
{
    const double total = audio != nullptr ? (double) audio->getNumSamples() : 1.0;
    double span = juce::jlimit (6.0, juce::jmax (6.0, total), e - s);   // down to a few samples across the whole width
    s = juce::jlimit (0.0, juce::jmax (0.0, total - span), s);
    viewStart = s;
    viewEnd = s + span;
    placeEditBar();
    repaint();
    if (onViewChanged) onViewChanged();
}
void WaveView::zoomAround (double centre, double factor)
{
    animating = false;
    const double span = (viewEnd - viewStart) * factor;
    const double t = (centre - viewStart) / juce::jmax (1.0e-9, viewEnd - viewStart);
    setView (centre - span * t, centre - span * t + span);
}
juce::String WaveView::zoomText() const
{
    if (audio == nullptr) return {};
    const double spp = (viewEnd - viewStart) / juce::jmax (1, getWidth());
    juce::String t = spp >= 1.0 ? juce::String (juce::roundToInt (spp)) + " samples / px" : juce::String (juce::roundToInt (1.0 / spp)) + " px / sample";
    if (vZoom > 1.05f) t << "  |  height " << juce::String (vZoom, vZoom < 10 ? 1 : 0) << "x";
    return t;
}
juce::String WaveView::rangeText() const
{
    if (audio == nullptr) return {};
    return msLabel (viewStart / rate * 1000.0).upToLastOccurrenceOf (" ms", false, false) + " - " + msLabel (viewEnd / rate * 1000.0);
}
juce::Rectangle<float> WaveView::plotArea() const
{
    return getLocalBounds().toFloat().withTrimmedBottom (showRuler ? 18.0f : 0.0f);
}
double WaveView::xToSample (float x) const { return viewStart + (viewEnd - viewStart) * (double) x / juce::jmax (1, getWidth()); }
float WaveView::sampleToX (double s) const { return (float) ((s - viewStart) / juce::jmax (1.0e-9, viewEnd - viewStart) * getWidth()); }
int WaveView::markerAt (float x) const
{
    for (int i = (int) markers.size() - 1; i >= 0; --i)
        if (markers[(size_t) i].draggable && ! markers[(size_t) i].ghost && std::abs (sampleToX (markers[(size_t) i].pos) - x) < 7.0f) return i;
    return -1;
}
juce::Point<float> WaveView::envToXY (const EnvPoint& p) const
{
    const auto r = plotArea();
    const float x = sampleToX (p.pos);
    return { x, r.getY() + 16.0f + (1.0f - p.level) * (r.getHeight() - 30.0f) };
}
juce::Point<float> WaveView::handleXY (const EnvPoint& p) const   // night: a point at the very edge stays whole, so it can be seen and grabbed
{
    auto q = envToXY (p);
    if (night() && q.x > -2.0f && q.x < (float) getWidth() + 2.0f) q.x = juce::jlimit (9.5f, (float) getWidth() - 9.5f, q.x);
    return q;
}
int WaveView::envPointAt (juce::Point<float> pt) const
{
    for (int i = (int) envelope.size() - 1; i >= 0; --i)
        if (envelope[(size_t) i].draggable && handleXY (envelope[(size_t) i]).getDistanceFrom (pt) < 10.0f) return i;
    return -1;
}
double WaveView::snapped (double s, bool freely) const
{
    if (audio == nullptr) return s;
    s = juce::jlimit (0.0, (double) audio->getNumSamples(), s);
    if (! snapToZero || freely) return std::round (s);
    // the sample nearest zero at the closest zero crossing (Option / Alt: place freely)
    const int c = (int) std::round (s), radius = (int) juce::jmax (4.0, (viewEnd - viewStart) / juce::jmax (1, getWidth()) * 14.0);
    for (int d = 0; d < radius; ++d)
        for (int i : { c - d, c + d - 1 })
        {
            const float a = sampleAt (i), b = sampleAt (i + 1);
            if ((a <= 0.0f && b > 0.0f) || (a >= 0.0f && b < 0.0f)) return std::abs (a) <= std::abs (b) ? i : i + 1;
        }
    return std::round (s);
}

void WaveView::drawLayer (juce::Graphics& g, float scale)
{
    const auto r = plotArea();
    const float px = 1.0f / scale;                 // one physical pixel
    const float mid = r.getCentreY(), half = r.getHeight() * 0.47f * vZoom * gGain;
    auto yOf = [&] (float v) { return mid - v * half; };

    if (lookId() != 0)
    {
        // the grid as fine dots (time steps across, dB steps down), the zero line as a hairline
        double step = 0.001;
        const double spanMs = (viewEnd - viewStart) / rate * 1000.0;
        for (double s : { 0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0 })
            if (spanMs / s <= juce::jmax (4.0, getWidth() / 90.0)) { step = s; break; } else step = s;
        const double firstMs = std::ceil (viewStart / rate * 1000.0 / (step / 4.0)) * (step / 4.0);
        const auto dotCol = look().light ? juce::Colours::black.withAlpha (0.13f) : gridInk().withAlpha (0.11f);
        const float rowGap = 14.0f;
        juce::RectangleList<float> dots;
        for (double ms = firstMs; ms < viewEnd / rate * 1000.0; ms += step / 4.0)
        {
            const float x = std::round (sampleToX (ms * rate / 1000.0) * scale) / scale;
            const bool major = std::abs (std::fmod (ms + 1.0e-9, step)) < step * 0.01;
            for (float y = mid - rowGap; y > r.getY() + 4.0f; y -= rowGap) dots.addWithoutMerging ({ x, std::round (y * scale) / scale, px * (major ? 2.0f : 1.0f), px * (major ? 2.0f : 1.0f) });
            for (float y = mid + rowGap; y < r.getBottom() - 4.0f; y += rowGap) dots.addWithoutMerging ({ x, std::round (y * scale) / scale, px * (major ? 2.0f : 1.0f), px * (major ? 2.0f : 1.0f) });
        }
        g.setColour (dotCol);
        g.fillRectList (dots);
        g.setColour (look().light ? juce::Colours::black.withAlpha (0.12f) : gridInk().withAlpha (0.1f));
        g.fillRect (r.getX(), std::round (mid * scale) / scale, r.getWidth(), px);
    }
    else
    {
    // the grid: dB lines and time lines
    for (float db : { -3.0f, -6.0f, -12.0f, -24.0f })
    {
        const float a = juce::Decibels::decibelsToGain (db) * half;
        if (a > r.getHeight() * 0.5f) continue;
        g.setColour (line().withAlpha (db == -6.0f ? 0.55f : 0.3f));
        g.fillRect (r.getX(), std::round ((mid - a) * scale) / scale, r.getWidth(), px);
        g.fillRect (r.getX(), std::round ((mid + a) * scale) / scale, r.getWidth(), px);
    }
    double step = 0.001;
    const double spanMs = (viewEnd - viewStart) / rate * 1000.0;
    for (double s : { 0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0 })
        if (spanMs / s <= juce::jmax (4.0, getWidth() / 90.0)) { step = s; break; } else step = s;
    const double firstMs = std::ceil (viewStart / rate * 1000.0 / step) * step;
    g.setColour (line().withAlpha (0.28f));
    for (double ms = firstMs; ms < viewEnd / rate * 1000.0; ms += step)
        g.fillRect (std::round (sampleToX (ms * rate / 1000.0) * scale) / scale, r.getY(), px, r.getHeight());

    g.setColour (line());
    g.fillRect (r.getX(), std::round (mid * scale) / scale, r.getWidth(), px);

    }
    if (audio != nullptr && ! monoData.empty())
    {
        const int cols = (int) std::ceil (r.getWidth() * scale);
        const double spp = (viewEnd - viewStart) / juce::jmax (1, cols);     // samples per physical pixel
        const auto after = colourAfter.isTransparent() ? colour : colourAfter;
        const bool mixed = mixWeights != nullptr && ! mixPrefix.empty();
        auto colourAt = [&] (double s)
        {
            if (mixed)
            {
                // the colour of this moment: A's and B's mixed like paint, by how much of each it holds (48 steps)
                const float t = std::round (mixAt (s, s + juce::jmax (1.0, spp)) * 48.0f) / 48.0f;
                return paintMix (lookColour (mixA), lookColour (mixB), t);
            }
            return lookColour ((dimFrom >= 0 && s >= dimFrom && ! colourDim.isTransparent()) ? colourDim : ((split >= 0 && s >= split) ? after : colour));
        };
        const juce::Colour bg = field();
        if (look().particles && spp >= 1.0)
        {
            // a cloud of fine particles, one physical pixel each, densest where the sound is loudest, under a lit outline
            std::vector<float> hiA ((size_t) cols, 0.0f), loA ((size_t) cols, 0.0f), rmsA ((size_t) cols, 0.0f);
            std::vector<juce::uint32> colA ((size_t) cols, 0);
            int used = 0;
            for (int c = 0; c < cols; ++c)
            {
                const double a = viewStart + c * spp, b = viewStart + (c + 1) * spp;
                const int i0 = juce::jmax (0, (int) a), i1 = juce::jmin ((int) monoData.size(), juce::jmax (i0 + 1, (int) std::ceil (b)));
                if (i0 >= (int) monoData.size()) break;
                float lo = 1.0e9f, hi = -1.0e9f; double sq = 0; int cnt = 0;
                int i = i0;
                while (i < i1)
                {
                    if ((i & 63) == 0 && i + 64 <= i1 && (size_t) (i >> 6) < peaks.size())
                    { const auto& p = peaks[(size_t) (i >> 6)]; lo = juce::jmin (lo, p.lo); hi = juce::jmax (hi, p.hi); sq += p.sq; cnt += 64; i += 64; }
                    else { const float v = monoData[(size_t) i]; lo = juce::jmin (lo, v); hi = juce::jmax (hi, v); sq += v * v; ++cnt; ++i; }
                }
                hiA[(size_t) c] = juce::jmax (0.0f, hi); loA[(size_t) c] = juce::jmin (0.0f, lo);
                rmsA[(size_t) c] = (float) std::sqrt (sq / juce::jmax (1, cnt));
                colA[(size_t) c] = colourAt (a).getARGB();
                used = c + 1;
            }
            if (spp > 8.0)
            {
                std::vector<float> o;
                for (auto* v : { &hiA, &loA, &rmsA })
                {
                    o = *v;
                    for (int c = 1; c < used - 1; ++c) o[(size_t) c] = 0.25f * (*v)[(size_t) c - 1] + 0.5f * (*v)[(size_t) c] + 0.25f * (*v)[(size_t) c + 1];
                    *v = o;
                }
            }
            const int rows = juce::jmax (1, (int) std::ceil (r.getHeight() * scale));
            std::vector<float> acc ((size_t) used * (size_t) rows, 0.0f);
            const float midP = (mid - r.getY()) * scale, halfP = half * scale;
            const long long first = (long long) std::floor (viewStart / juce::jmax (1.0e-9, spp));   // particles stay put while scrolling
            for (int c = 0; c < used; ++c)
            {
                const float yHi = juce::jlimit (0.0f, (float) rows - 1.0f, midP - hiA[(size_t) c] * halfP);
                const float yLo = juce::jlimit (0.0f, (float) rows - 1.0f, midP - loA[(size_t) c] * halfP);
                const float h = yLo - yHi;
                const float sigma = juce::jmax (1.5f, rmsA[(size_t) c] * halfP * 1.05f);
                const int n = juce::jlimit (3, 1400, (int) (h * 0.62f) + 3);
                juce::uint64 s = (juce::uint64) (first + c) * 0xD1B54A32D192ED03ull;   // each column its own stream
                s ^= s >> 31; s *= 0x94D049BB133111EBull; s ^= s >> 29; s *= 0xBF58476D1CE4E5B9ull; s ^= s >> 32;
                auto next = [&s]
                {
                    s += 0x9E3779B97F4A7C15ull;
                    juce::uint64 z = s;
                    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
                    return (float) ((z ^ (z >> 31)) >> 40) / (float) (1ull << 24);
                };
                for (int k = 0; k < n; ++k)
                {
                    float y;
                    if (next() < 0.42f) y = yHi + next() * h;
                    else
                    {
                        // a gaussian around the zero line, as wide as the loudness (Box-Muller)
                        const float u1 = juce::jmax (1.0e-6f, next()), u2 = next();
                        y = midP + std::sqrt (-2.0f * std::log (u1)) * std::cos (6.2831853f * u2) * sigma;
                        if (y < yHi || y > yLo) y = yHi + next() * h;
                    }
                    acc[(size_t) c * (size_t) rows + (size_t) juce::jlimit (0, rows - 1, (int) y)] += 1.0f;
                }
            }
            juce::Image cloud (juce::Image::ARGB, used, rows, true);
            {
                juce::Image::BitmapData bd (cloud, juce::Image::BitmapData::writeOnly);
                for (int c = 0; c < used; ++c)
                {
                    const juce::Colour col (colA[(size_t) c]);
                    for (int y = 0; y < rows; ++y)
                    {
                        const float v = acc[(size_t) c * (size_t) rows + (size_t) y];
                        if (v <= 0.0f) continue;
                        const float a = 1.0f - std::exp (-v * 0.85f);
                        bd.setPixelColour (c, y, col.interpolatedWith (juce::Colours::white, juce::jmin (0.5f, v * 0.06f)).withAlpha (a));
                    }
                }
            }
            // a faint body under the grain, the cloud, then the outline (with light around it)
            for (int pass = 0; pass < 2; ++pass)
            {
                int c0 = 0;
                while (c0 < used)
                {
                    int c1 = c0;
                    while (c1 < used && colA[(size_t) c1] == colA[(size_t) c0]) ++c1;
                    const int last = juce::jmin (used - 1, c1);
                    juce::Path body, top, bottom;
                    for (int c = c0; c <= last; ++c)
                    {
                        const float x = r.getX() + (float) c * px;
                        if (c == c0) { body.startNewSubPath (x, yOf (hiA[(size_t) c])); top.startNewSubPath (x, yOf (hiA[(size_t) c])); bottom.startNewSubPath (x, yOf (loA[(size_t) c])); }
                        else { body.lineTo (x, yOf (hiA[(size_t) c])); top.lineTo (x, yOf (hiA[(size_t) c])); bottom.lineTo (x, yOf (loA[(size_t) c])); }
                    }
                    for (int c = last; c >= c0; --c) body.lineTo (r.getX() + (float) c * px, yOf (loA[(size_t) c]));
                    body.closeSubPath();
                    const juce::Colour col (colA[(size_t) c0]);
                    if (pass == 0) { g.setColour (col.withAlpha (0.07f)); g.fillPath (body); }
                    else
                    {
                        if (look().glow)
                        {
                            const juce::PathStrokeType wide (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
                            g.setColour (col.withAlpha (0.08f)); g.strokePath (top, wide); g.strokePath (bottom, wide);
                        }
                        const juce::PathStrokeType edge (spp > 8.0 ? 1.0f : 0.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
                        g.setColour (col.withAlpha (0.75f)); g.strokePath (top, edge); g.strokePath (bottom, edge);
                    }
                    c0 = c1;
                }
                if (pass == 0) g.drawImageTransformed (cloud, juce::AffineTransform::scale (1.0f / scale).translated (r.getX(), r.getY()));
            }
        }
        else if (spp > 8.0)
        {
            // far out: the whole shape as one smooth, solid body (a soft outline, the loudness as a brighter core)
            std::vector<float> hiA ((size_t) cols, 0.0f), loA ((size_t) cols, 0.0f), rmsA ((size_t) cols, 0.0f);
            std::vector<juce::uint32> colA ((size_t) cols, 0);
            int used = 0;
            for (int c = 0; c < cols; ++c)
            {
                const double a = viewStart + c * spp, b = viewStart + (c + 1) * spp;
                const int i0 = juce::jmax (0, (int) a), i1 = juce::jmin ((int) monoData.size(), juce::jmax (i0 + 1, (int) std::ceil (b)));
                if (i0 >= (int) monoData.size()) break;
                float lo = 1.0e9f, hi = -1.0e9f; double sq = 0; int cnt = 0;
                int i = i0;
                while (i < i1)
                {
                    if ((i & 63) == 0 && i + 64 <= i1 && (size_t) (i >> 6) < peaks.size())
                    { const auto& p = peaks[(size_t) (i >> 6)]; lo = juce::jmin (lo, p.lo); hi = juce::jmax (hi, p.hi); sq += p.sq; cnt += 64; i += 64; }
                    else { const float v = monoData[(size_t) i]; lo = juce::jmin (lo, v); hi = juce::jmax (hi, v); sq += v * v; ++cnt; ++i; }
                }
                hiA[(size_t) c] = juce::jmax (0.0f, hi); loA[(size_t) c] = juce::jmin (0.0f, lo);
                rmsA[(size_t) c] = (float) std::sqrt (sq / juce::jmax (1, cnt));
                colA[(size_t) c] = colourAt (a).getARGB();
                used = c + 1;
            }
            auto smooth = [used] (std::vector<float>& v)
            {
                if (used < 3) return;
                std::vector<float> o (v);
                for (int c = 1; c < used - 1; ++c) o[(size_t) c] = 0.25f * v[(size_t) c - 1] + 0.5f * v[(size_t) c] + 0.25f * v[(size_t) c + 1];
                v = o;
            };
            smooth (hiA); smooth (loA); smooth (rmsA);
            int c0 = 0;
            while (c0 < used)
            {
                int c1 = c0;
                while (c1 < used && colA[(size_t) c1] == colA[(size_t) c0]) ++c1;
                const int last = juce::jmin (used - 1, c1);   // overlap one column so runs join
                juce::Path body, core, top, bottom;
                for (int c = c0; c <= last; ++c)
                {
                    const float x = r.getX() + (float) c * px;
                    if (c == c0) { body.startNewSubPath (x, yOf (hiA[(size_t) c])); core.startNewSubPath (x, yOf (rmsA[(size_t) c])); top.startNewSubPath (x, yOf (hiA[(size_t) c])); bottom.startNewSubPath (x, yOf (loA[(size_t) c])); }
                    else { body.lineTo (x, yOf (hiA[(size_t) c])); core.lineTo (x, yOf (rmsA[(size_t) c])); top.lineTo (x, yOf (hiA[(size_t) c])); bottom.lineTo (x, yOf (loA[(size_t) c])); }
                }
                for (int c = last; c >= c0; --c)
                {
                    const float x = r.getX() + (float) c * px;
                    body.lineTo (x, yOf (loA[(size_t) c]));
                    core.lineTo (x, yOf (-rmsA[(size_t) c]));
                }
                body.closeSubPath(); core.closeSubPath();
                const juce::Colour col (colA[(size_t) c0]);
                g.setColour (mixTo (col, bg, 0.48f)); g.fillPath (body);
                g.setColour (mixTo (col, bg, 0.12f)); g.fillPath (core);
                g.setColour (mixTo (col, juce::Colours::white, 0.06f).withAlpha (0.9f));
                const juce::PathStrokeType edge (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
                g.strokePath (top, edge); g.strokePath (bottom, edge);
                c0 = c1;
            }
        }
        else if (spp >= 1.0)
        {
            // zoomed out: every sample under each physical pixel, min / max, filled from the zero line
            std::map<juce::uint32, std::array<juce::RectangleList<float>, 3>> lists;   // per colour: body, core, edge
            for (int c = 0; c < cols; ++c)
            {
                const double a = viewStart + c * spp, b = viewStart + (c + 1) * spp;
                const int i0 = juce::jmax (0, (int) a), i1 = juce::jmin ((int) monoData.size(), juce::jmax (i0 + 1, (int) std::ceil (b)));
                if (i0 >= (int) monoData.size()) break;
                float lo = 1.0e9f, hi = -1.0e9f; double sq = 0; int cnt = 0;
                int i = i0;
                while (i < i1)
                {
                    if ((i & 63) == 0 && i + 64 <= i1 && (size_t) (i >> 6) < peaks.size())
                    { const auto& p = peaks[(size_t) (i >> 6)]; lo = juce::jmin (lo, p.lo); hi = juce::jmax (hi, p.hi); sq += p.sq; cnt += 64; i += 64; }
                    else { const float v = monoData[(size_t) i]; lo = juce::jmin (lo, v); hi = juce::jmax (hi, v); sq += v * v; ++cnt; ++i; }
                }
                const float x = r.getX() + (float) c * px;
                const float y1 = yOf (hi), y2 = yOf (lo);
                auto& l = lists[colourAt (a).getARGB()];
                const float f1 = juce::jmin (y1, mid), f2 = juce::jmax (y2, mid);
                l[0].addWithoutMerging ({ x, f1, px, f2 - f1 });
                if (spp > 40.0)
                {
                    const float rr = (float) std::sqrt (sq / juce::jmax (1, cnt)) * half;
                    const float c1 = juce::jmax (y1, mid - rr), c2 = juce::jmin (y2, mid + rr);
                    if (c2 > c1) l[1].addWithoutMerging ({ x, c1, px, c2 - c1 });
                    l[2].addWithoutMerging ({ x, y1 - 0.6f, px, 1.2f });
                    l[2].addWithoutMerging ({ x, y2 - 0.6f, px, 1.2f });
                }
                else
                    l[2].addWithoutMerging ({ x, y1 - 0.7f, px, (y2 - y1) + 1.4f });   // the edge: a sharp line at least 1.4 px thick
            }
            for (auto& [argb, l] : lists)
            {
                const juce::Colour col (argb);
                g.setColour (mixTo (col, bg, 0.5f)); g.fillRectList (l[0]);
                g.setColour (mixTo (col, bg, 0.2f)); g.fillRectList (l[1]);
                g.setColour (mixTo (col, juce::Colours::white, 0.12f)); g.fillRectList (l[2]);
            }
        }
        else
        {
            // zoomed in: the smooth line between the samples, filled from the zero line
            std::map<juce::uint32, juce::RectangleList<float>> fills;
            std::map<juce::uint32, juce::Path> linesByColour;
            juce::uint32 last = 0;
            juce::Point<float> prev;
            for (int c = 0; c <= cols; ++c)
            {
                const double pos = viewStart + c * spp;
                const float x = r.getX() + (float) c * px, y = yOf (sincAt (pos));
                const auto argb = colourAt (pos).getARGB();
                if (c < cols) fills[argb].addWithoutMerging ({ x, juce::jmin (y, mid), px, std::abs (y - mid) });
                auto& p = linesByColour[argb];
                if (c == 0 || argb != last) { p.startNewSubPath (c == 0 ? juce::Point<float> (x, y) : prev); }
                p.lineTo (x, y);
                prev = { x, y };
                last = argb;
            }
            for (auto& [argb, l] : fills) { g.setColour (mixTo (juce::Colour (argb), bg, 0.5f)); g.fillRectList (l); }
            for (auto& [argb, p] : linesByColour)
            {
                if (look().glow)
                {
                    g.setColour (juce::Colour (argb).withAlpha (0.07f));
                    g.strokePath (p, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    g.setColour (juce::Colour (argb).withAlpha (0.14f));
                    g.strokePath (p, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }
                g.setColour (juce::Colour (argb));
                g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            // every sample as a dot once there is room
            const double pxPerSample = 1.0 / (spp * scale);
            if (pxPerSample > 5.0)
            {
                const float dot = pxPerSample > 14.0 ? 3.2f : 2.3f;
                for (int i = juce::jmax (0, (int) viewStart); i <= juce::jmin ((int) monoData.size() - 1, (int) viewEnd + 1); ++i)
                {
                    const float x = sampleToX (i), y = yOf (monoData[(size_t) i]);
                    const auto col = colourAt (i);
                    g.setColour (mixTo (col, bg, 0.45f));
                    g.fillRect (x - px * 0.5f, juce::jmin (y, mid), px, std::abs (y - mid));
                    g.setColour (bg);
                    g.fillEllipse (x - dot, y - dot, dot * 2.0f, dot * 2.0f);
                    g.setColour (col);
                    g.drawEllipse (x - dot, y - dot, dot * 2.0f, dot * 2.0f, 1.4f);
                }
            }
        }
        // zero crossings: small diamonds on the zero line, once close enough to see them
        if (spp * scale < 12.0)
        {
            juce::Path dia;
            int count = 0;
            for (int i = juce::jmax (0, (int) viewStart); i < juce::jmin ((int) monoData.size() - 1, (int) viewEnd + 1) && count < 300; ++i)
            {
                const float a = monoData[(size_t) i], b = monoData[(size_t) i + 1];
                if ((a <= 0.0f && b > 0.0f) || (a >= 0.0f && b < 0.0f))
                {
                    const float x = sampleToX (i + std::abs (a) / juce::jmax (1.0e-9f, std::abs (a) + std::abs (b)));
                    dia.addQuadrilateral (x, mid - 4.0f, x + 3.0f, mid, x, mid + 4.0f, x - 3.0f, mid);
                    ++count;
                }
            }
            if (lookId() != 0)
            {
                // the looks: small points of light on the zero line instead of diamonds
                juce::Path pts;
                for (int i = juce::jmax (0, (int) viewStart); i < juce::jmin ((int) monoData.size() - 1, (int) viewEnd + 1) && count > 0; ++i)
                {
                    const float a = monoData[(size_t) i], b = monoData[(size_t) i + 1];
                    if ((a <= 0.0f && b > 0.0f) || (a >= 0.0f && b < 0.0f))
                    {
                        const float x = sampleToX (i + std::abs (a) / juce::jmax (1.0e-9f, std::abs (a) + std::abs (b)));
                        pts.addEllipse (x - 1.6f, mid - 1.6f, 3.2f, 3.2f);
                    }
                }
                g.setColour (text().withAlpha (0.55f));
                g.fillPath (pts);
            }
            else
            {
                g.setColour (text().withAlpha (0.9f));
                g.fillPath (dia);
            }
        }
    }

    if (showRuler && audio != nullptr)
    {
        auto ruler = getLocalBounds().toFloat().removeFromBottom (18.0f);
        double step = 0.001;
        const double spanMs = (viewEnd - viewStart) / rate * 1000.0;
        for (double s : { 0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0 })
            if (spanMs / s <= juce::jmax (4.0, getWidth() / 90.0)) { step = s; break; } else step = s;
        const double firstMs = std::ceil (viewStart / rate * 1000.0 / step) * step;
        g.setColour (line());
        g.fillRect (ruler.getX(), ruler.getY(), ruler.getWidth(), px);
        g.setFont (mono (10.5f));
        for (double ms = firstMs; ms < viewEnd / rate * 1000.0; ms += step)
        {
            const float x = sampleToX (ms * rate / 1000.0);
            g.setColour (line().brighter (0.2f));
            g.fillRect (x, ruler.getY(), px, 5.0f);
            g.setColour (dim());
            const juce::String t = step < 0.1 ? juce::String (ms, 2) : (step < 1 ? juce::String (ms, 1) : juce::String (juce::roundToInt (ms)));
            g.drawText (t + " ms", (int) x + 3, (int) ruler.getY() + 2, 80, 15, juce::Justification::left);
        }
    }
}

void WaveView::paint (juce::Graphics& g)
{
    const auto r = plotArea();
    const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const float mid = r.getCentreY(), half = r.getHeight() * 0.47f * vZoom * gGain;
    syncGlide();
    for (size_t si = 0; si < shades.size(); ++si)
    {
        const auto& s = shades[si];
        const float x0 = juce::jmax (0.0f, sampleToX (gShadeFrom[si])), x1 = juce::jmin (r.getWidth(), sampleToX (gShadeTo[si]));
        if (x1 > x0) { g.setColour (s.colour); g.fillRect (x0, r.getY(), x1 - x0, r.getHeight()); }
    }
    if (ghost != nullptr && ghost->getNumSamples() > 0)   // the sound before its envelope, faint behind
    {
        const auto* d = ghost->getReadPointer (0);
        juce::Path p; bool open = false;
        for (float x = 0.0f; x < r.getWidth(); x += 1.0f)
        {
            const int a = (int) xToSample (x), b = juce::jmin (ghost->getNumSamples(), juce::jmax (a + 1, (int) xToSample (x + 1.0f)));
            if (a < 0 || a >= b) continue;
            float lo = 1.0e9f, hi = -1.0e9f;
            for (int i = a; i < b; ++i) { lo = juce::jmin (lo, d[i]); hi = juce::jmax (hi, d[i]); }
            if (! open) { p.startNewSubPath (x, mid - hi * half); open = true; }
            p.lineTo (x, mid - hi * half); p.lineTo (x, mid - lo * half);
        }
        g.setColour (lookColour (colour).withAlpha (0.13f)); g.strokePath (p, juce::PathStrokeType (1.0f));
    }
    // the waveform layer, drawn again only when something it shows has changed
    const juce::String key = juce::String (viewStart, 3) + "|" + juce::String (viewEnd, 3) + "|" + juce::String (getWidth()) + "x" + juce::String (getHeight())
        + "|" + juce::String (scale, 3) + "|" + juce::String (vZoom * gGain, 4) + "|" + juce::String ((juce::int64) dataVersion) + "|" + juce::String ((juce::int64) (juce::pointer_sized_int) audio)
        + "|" + juce::String::toHexString ((int) colour.getARGB()) + juce::String::toHexString ((int) colourAfter.getARGB()) + juce::String::toHexString ((int) colourDim.getARGB())
        + "|" + juce::String (split, 1) + "|" + juce::String (dimFrom, 1) + "|" + (showRuler ? "r" : "") + juce::String::toHexString ((int) field().getARGB()) + juce::String::toHexString ((int) line().getARGB());
    const juce::String viewKey = juce::String (viewStart, 3) + "|" + juce::String (viewEnd, 3) + "|" + juce::String (getWidth()) + "x" + juce::String (getHeight()) + "|" + juce::String (scale, 3) + "|" + juce::String (vZoom * gGain, 4);
    if (key != layerKey || layer.isNull())
    {
        // the same view with new data (the sound changed): the old picture fades out over the new one
        const juce::String colours = juce::String::toHexString ((int) colour.getARGB()) + juce::String::toHexString ((int) colourAfter.getARGB());   // V18: another colour is another sound (Swap): that one is simply there, two of them never lie over each other
        if (lookId() != 0 && ! layer.isNull() && viewKey == layerViewKey && colours == layerColours && juce::Time::getMillisecondCounterHiRes() * 0.001 > noFadeUntil && ! isInteracting() && ! instantSwap) { prevLayer = layer; prevAlpha = 1.0f; prevSince = juce::Time::getMillisecondCounterHiRes() * 0.001; juce::Timer::callAfterDelay (130, [safe = juce::Component::SafePointer<WaveView> (this)] { if (safe != nullptr) safe->repaint(); }); }
        else { prevLayer = {}; prevAlpha = 0.0f; }
        instantSwap = false; layerColours = colours;
        layerViewKey = viewKey;
        const int w = juce::jmax (1, juce::roundToInt (getWidth() * scale)), hh = juce::jmax (1, juce::roundToInt (getHeight() * scale));
        layer = juce::Image (juce::Image::ARGB, w, hh, true);
        juce::Graphics lg (layer);
        lg.addTransform (juce::AffineTransform::scale (scale));
        drawLayer (lg, scale);
        layerKey = key;
    }
    g.setOpacity (1.0f);   // (an image is drawn with the alpha of the last colour set: the shades are faint)
    g.drawImageTransformed (layer, juce::AffineTransform::scale (1.0f / scale));
    if (prevAlpha > 0.0f && ! prevLayer.isNull() && (prevLayer.getWidth() != layer.getWidth() || prevLayer.getHeight() != layer.getHeight())) { prevLayer = {}; prevAlpha = 0.0f; }   // resized: no old picture to fade
    if (prevAlpha > 0.0f) { prevAlpha = juce::jmin (prevAlpha, (float) (1.0 - (juce::Time::getMillisecondCounterHiRes() * 0.001 - prevSince) / 0.12)); if (prevAlpha <= 0.0f) { prevAlpha = 0.0f; prevLayer = {}; } }   // (V18: by the clock as well: where no pictures of the screen come, the old one is gone all the same)
    if (prevAlpha > 0.0f && ! prevLayer.isNull())
    {
        g.setOpacity (prevAlpha * prevAlpha * (3.0f - 2.0f * prevAlpha));   // eased
        g.drawImageTransformed (prevLayer, juce::AffineTransform::scale (1.0f / scale));
        g.setOpacity (1.0f);
    }
    juce::ignoreUnused (mid);

    // fades (dashed)
    for (size_t fi = 0; fi < fades.size(); ++fi)
    {
        const auto& f = fades[fi];
        const double ff = gFadeFrom[fi], ft = gFadeTo[fi];
        juce::Path p;
        for (int k = 0; k <= 32; ++k)
        {
            const double t = k / 32.0;
            const float x = sampleToX (ff + (ft - ff) * t);
            const float gain = (float) (f.out ? 0.5 * (1 + std::cos (juce::MathConstants<double>::pi * t)) : 0.5 * (1 - std::cos (juce::MathConstants<double>::pi * t)));
            const float y = r.getBottom() - 3.0f - gain * (r.getHeight() - 6.0f);
            if (k == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        juce::Path d;
        const float dash[] { 4.0f, 3.0f };
        juce::PathStrokeType (1.5f).createDashedStroke (d, p, dash, 2);
        g.setColour (f.colour.isTransparent() ? text().withAlpha (0.8f) : f.colour);
        g.fillPath (d);
    }

    // the envelope (BLEND's ADSR)
    if (envelope.size() > 1)
    {
        juce::Path p, fill;
        for (size_t i = 0; i < envelope.size(); ++i)
        {
            const auto q = envToXY (envelope[i]);
            if (i == 0) { p.startNewSubPath (q); fill.startNewSubPath (q.x, r.getBottom() - 10.0f); }
            if (envCurved && i > 1 && i + 1 == envelope.size())   // the release: fast, then easing out (as it sounds)
            {
                const auto q0 = envToXY (envelope[i - 1]);
                for (int k = 1; k < 28; ++k) { const float u = (float) k / 28.0f; const juce::Point<float> c (q0.x + (q.x - q0.x) * u, q.y + (q0.y - q.y) * (1.0f - u) * (1.0f - u)); p.lineTo (c); fill.lineTo (c); }
            }
            p.lineTo (q); fill.lineTo (q);
        }
        fill.lineTo (envToXY (envelope.back()).x, r.getBottom() - 10.0f);
        fill.closeSubPath();
        if (envDotted)
        {
            juce::Path dashed;
            const float dashes[] { 3.0f, 4.0f };
            juce::PathStrokeType (1.3f).createDashedStroke (dashed, p, dashes, 2);
            g.setColour (envColour.withAlpha (0.85f));
            g.fillPath (dashed);
        }
        else
        {
            g.setColour (envColour.withAlpha (lookId() != 0 && mixWeights != nullptr ? 0.025f : 0.09f));   // faint over a coloured blend, so its colours read true
            g.fillPath (fill);
            g.setColour (envColour);
            g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        const float hr = envDotted ? 5.5f : (night() ? 7.5f : 8.0f);   // handle radius
        float lastX = -100.0f;
        for (const auto& e : envelope)
        {
            if (e.label.isEmpty()) continue;
            const auto q = handleXY (e);
            if (q.x - lastX < 14.0f && &e != &envelope.back()) continue;   // points on top of each other: one handle
            lastX = q.x;
            g.setColour (field());
            g.fillEllipse (q.x - hr, q.y - hr, hr * 2.0f, hr * 2.0f);
            g.setColour (envColour);
            g.drawEllipse (q.x - hr, q.y - hr, hr * 2.0f, hr * 2.0f, envDotted ? 1.3f : 2.0f);
            if (envDotted)   // the letter beside the small handle
            {
                g.setFont (mono (9.5f, true));
                g.drawText (e.label, juce::Rectangle<float> (q.x + hr + 2.0f, q.y - 12.0f - hr, 14.0f, 12.0f), juce::Justification::centredLeft);
                continue;
            }
            g.setFont (mono (night() ? 9.5f : 11.0f, true));
            if (night()) g.setColour (juce::Colours::white);
            g.drawText (e.label, juce::Rectangle<float> (q.x - 8.0f, q.y - 8.0f, 16.0f, 16.0f), juce::Justification::centred);
            if (e.note.isNotEmpty())
            {
                g.setColour (envColour.brighter (0.2f)); g.setFont (body (11.0f, true));
                const float w = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), e.note) + 4.0f, x = q.x + 14.0f + w > r.getRight() ? q.x - 14.0f - w : q.x + 14.0f;
                g.drawText (e.note, juce::Rectangle<float> (x, q.y - 28.0f, w, 14.0f), juce::Justification::centredLeft, false);
            }
        }
        if (envCaption.isNotEmpty() && envelope.size() > 2 && ! envDotted)
        {
            const auto q = envToXY (envelope[2]);
            g.setFont (mono (11.0f, true));
            g.drawText (envCaption, (int) q.x + 14, (int) q.y - 20, 400, 14, juce::Justification::left);
        }
    }

    // the selection
    if (hasSelection())
    {
        const float x0 = sampleToX (selStart), x1 = sampleToX (selEnd);
        g.setColour (text().withAlpha (0.11f));
        g.fillRect (juce::jmax (0.0f, x0), r.getY(), juce::jmin (r.getWidth(), x1) - juce::jmax (0.0f, x0), r.getHeight());
        g.setColour (text());
        g.fillRect (x0 - 1.0f, r.getY(), 2.0f, r.getHeight());
        g.fillRect (x1 - 1.0f, r.getY(), 2.0f, r.getHeight());
        if (night()) drawSelected (g, 1.0f);
        else
        {
            const juce::String t = "selected " + msLabel (selStart / rate * 1000.0).upToLastOccurrenceOf (" ms", false, false) + " - " + msLabel (selEnd / rate * 1000.0)
                                 + "  |  " + msLabel ((selEnd - selStart) / rate * 1000.0) + "  |  " + juce::String (juce::roundToInt (selEnd - selStart)) + " samples";
            g.setFont (mono (11.0f));
            const float w = (float) juce::GlyphArrangement::getStringWidthInt (mono (11.0f), t) + 10.0f;
            auto box = juce::Rectangle<float> (juce::jlimit (2.0f, juce::jmax (2.0f, r.getWidth() - w - 2.0f), x0 + 4.0f), r.getBottom() - 20.0f, w, 16.0f);
            g.setColour (field().withAlpha (0.85f));
            g.fillRoundedRectangle (box, 3.0f);
            g.setColour (text());
            g.drawText (t, box, juce::Justification::centred);
        }
    }
    else if (cursorPos >= 0 && editable)
    {
        juce::Path p, d;
        const float x = sampleToX (cursorPos);
        p.startNewSubPath (x, r.getY()); p.lineTo (x, r.getBottom());
        const float dash[] { 3.0f, 3.0f };
        juce::PathStrokeType (1.2f).createDashedStroke (d, p, dash, 2);
        g.setColour (text().withAlpha (0.7f));
        g.fillPath (d);
    }

    // markers: a line, a handle at the top and a label
    for (int pass = 0; pass < (night() ? 2 : 1); ++pass) for (size_t mi = 0; mi < markers.size(); ++mi)   // (night: first every line, then every label, so no line cuts one)
    {
        const auto& m = markers[mi];
        const float x = (float) (sampleToX (gMarker[mi]) * 1.0);   // gliding: sub-pixel, so the motion is smooth
        if (x < -10 || x > r.getWidth() + 10) continue;
        g.setColour (m.colour.withMultipliedAlpha (m.ghost ? 0.65f : 1.0f));
        if (pass == 1) {}
        else if (m.ghost)
        {
            juce::Path p, d;
            p.startNewSubPath (x, r.getY()); p.lineTo (x, r.getBottom());
            const float dash[] { 3.0f, 3.0f };
            juce::PathStrokeType (1.5f).createDashedStroke (d, p, dash, 2);
            g.fillPath (d);
        }
        else
        {
            g.fillRect (x - 1.0f, r.getY(), 2.0f, r.getHeight());
            juce::Path tri;
            tri.addTriangle (x - 6.0f, r.getY(), x + 6.0f, r.getY(), x, r.getY() + 8.0f);
            g.fillPath (tri);
            if (&m - markers.data() == selectedMarker && hasKeyboardFocus (false))
            {
                g.setColour (m.colour.withAlpha (0.35f));
                g.fillRect (x - 3.0f, r.getY(), 6.0f, r.getHeight());
            }
        }
        if (m.label.isNotEmpty() && (pass == 1 || ! night()))
        {
            if (night())   // V15: larger, bright on every ground, an own dark field so a line behind it doesn't cut it
            {
                juce::String s = m.label.replace (" | ", "   ").replace ("|", "  "); const auto first = s.initialSectionContainingOnly ("ABCDEFGHIJKLMNOPQRSTUVWXYZ "); if (first.trim().length() > 1) s = first.substring (0, 1) + first.substring (1).toLowerCase() + s.substring (first.length()); else s = s.substring (0, 1).toUpperCase() + s.substring (1);
                const auto f = body (more (15.0f), true); const float w = juce::GlyphArrangement::getStringWidth (f, s) + 16.0f; const bool left = x + 8.0f + w > r.getWidth(); const auto box = juce::Rectangle<float> (left ? x - w - 8.0f : x + 8.0f, r.getY() + 4.0f + (float) m.row * more (25.0f), w, more (23.0f));   // (V20: larger)
               
                const float here = editBar != nullptr ? 1.0f - editBar->in : 1.0f; if (here < 0.02f) continue;   // (they make room for the signs over a selection)
                g.setColour (display().withAlpha (0.90f * here)); g.fillRoundedRectangle (box, 6.0f); drawLitWordAt (g, box, s, f, juce::Justification::centred, m.colour.interpolatedWith (paper(), 0.42f).withAlpha ((m.ghost ? 0.7f : 1.0f) * here), m.colour, 1, 0.0f, 0.0, 99.0); continue;
            }
            const auto f = mono (11.0f, ! m.ghost);
            g.setFont (f);
            const float w = (float) juce::GlyphArrangement::getStringWidthInt (f, m.label) + 8.0f;
            const bool left = x + 6.0f + w > r.getWidth();
            auto box = juce::Rectangle<float> (left ? x - w - 6.0f : x + 6.0f, r.getY() + 2.0f + (float) m.row * 17.0f, w, 15.0f);
            g.setColour (field().withAlpha (0.82f));
            g.fillRect (box);
            g.setColour (m.colour.withMultipliedAlpha (m.ghost ? 0.8f : 1.0f));
            g.drawText (m.label, box, juce::Justification::centred);
        }
    }
    if (playhead >= 0)
    {
        g.setColour (text());
        g.fillRect (sampleToX (playhead) - 0.75f, r.getY(), 1.5f, r.getHeight());
    }
}

void WaveView::resized() { placeEditBar(); }
void WaveView::placeEditBar()
{
    if (editBar == nullptr) return;
    const bool show = editable && hasSelection() && dragMode == 0 && onApplyEdit != nullptr;
    if (show) { editBar->setBounds (getLocalBounds()); editBar->place(); }
    editBar->appear (show); if (show) editBar->repaint();
}
void WaveView::setSelection (double from, double to)
{
    selStart = juce::jmin (from, to);
    selEnd = juce::jmax (from, to);
    placeEditBar();
    repaint();
}
void WaveView::clearSelection()
{
    selStart = selEnd = 0;
    placeEditBar();
    repaint();
}

void WaveView::editCommand (int command)
{
    if (audio == nullptr || monoData.empty()) return;
    const double total = (double) audio->getNumSamples();
    const double a = hasSelection() ? selStart : juce::jmax (0.0, cursorPos), b = hasSelection() ? selEnd : a;
    auto apply = [&] (int type, double from, double to)
    {
        ss::Edit e;
        e.type = type; e.a = from / rate; e.b = to / rate;
        if (onApplyEdit) onApplyEdit (e);
    };
    switch (command)
    {
        case selectAll: setSelection (0, total); return;
        case zoomToSelection: if (hasSelection()) setViewAnimated (selStart - (selEnd - selStart) * 0.05, selEnd + (selEnd - selStart) * 0.05); return;
        case copy: if (hasSelection() && onCopy) onCopy (a / rate, b / rate); return;
        case cut:
            if (! hasSelection()) return;
            if (onCopy) onCopy (a / rate, b / rate);
            apply (ss::Edit::remove, a, b);
            clearSelection(); cursorPos = a; return;
        case remove:
            if (! hasSelection()) return;
            apply (ss::Edit::remove, a, b);
            clearSelection(); cursorPos = a; return;
        case paste:
        {
            if (canPaste == nullptr || ! canPaste() || makePaste == nullptr || ! onApplyEdit) return;
            // Edison: the clip goes in at the start of the selection (or the cursor) and pushes the rest along;
            // the selection stays where it is, so pressing it again keeps adding copies (one cycle -> many)
            const bool hadSel = hasSelection();
            auto e = makePaste (a / rate, a / rate);
            const double len = e.clip != nullptr ? e.clip->getNumSamples() * rate / e.clipRate : 0.0;
            onApplyEdit (e);
            if (hadSel) setSelection (a, b);
            else { cursorPos = a + len; repaint(); }
            return;
        }
        case duplicate:
        {
            if (! hasSelection() || ! onApplyEdit) return;
            const int i0 = (int) std::round (a), i1 = (int) std::round (b);
            auto clip = std::make_shared<juce::AudioBuffer<float>> (2, i1 - i0);
            for (int ch = 0; ch < 2; ++ch) clip->copyFrom (ch, 0, *audio, juce::jmin (ch, audio->getNumChannels() - 1), i0, i1 - i0);
            ss::Edit e;
            e.type = ss::Edit::insert; e.a = e.b = b / rate; e.clip = clip; e.clipRate = rate;
            onApplyEdit (e);
            setSelection (b, b + (b - a));   // the copy is selected, ready to duplicate again
            return;
        }
        case silence: if (hasSelection()) apply (ss::Edit::silence, a, b); return;
        case fadeIn:  if (hasSelection()) apply (ss::Edit::fadeIn, a, b); return;
        case fadeOut: if (hasSelection()) apply (ss::Edit::fadeOut, a, b); return;
        case reverse: if (hasSelection()) apply (ss::Edit::reverse, a, b); return;
        default: return;
    }
}
// The right-click: on a selection its own tools (they open if they were rolled up); with nothing selected only what works there
void WaveView::showMenu()
{
    if (quickBar->isVisible()) quickBar->close(); const bool ed = editable && onApplyEdit != nullptr; if (ed && hasSelection()) { editBar->rightClicked(); return; }
    std::vector<QuickBar::Item> v; auto run = [this] (int c) { return [this, c] { editCommand (c); }; };
    if (ed) v.push_back ({ "Paste", 2, canPaste != nullptr && canPaste(), run (paste), "Paste at the cursor  (Cmd+V)" }); if (hasSelection()) { if (onCopy) v.push_back ({ "Copy", 1, true, run (copy), "Copy  (Cmd+C)" }); v.push_back ({ "Zoom in", 10, true, run (zoomToSelection), "Zoom in on the selection" }); }
    v.push_back ({ "Select all", 9, true, run (selectAll), "Select all  (Cmd+A)" }); v.push_back ({ "Show all", 11, true, [this] { showAll(); }, "See the whole sound" }); if (onZoomToSeam) v.push_back ({ "The seam", 12, true, [this] { if (onZoomToSeam) onZoomToSeam(); }, "Zoom right in on where the two sounds meet" }); if (onDelete) v.push_back ({ "Delete sound", 13, true, [this] { if (onDelete) onDelete(); }, "Take this sound out. The other one plays on its own  (undo brings it back)" });
    quickBar->open (menuAt, std::move (v));
}
bool WaveView::keyPressed (const juce::KeyPress& k)
{
    const auto mods = k.getModifiers();
    const bool cmd = mods.isCommandDown() && ! mods.isAltDown() && ! mods.isShiftDown();
    const int c = juce::CharacterFunctions::toLowerCase (k.getTextCharacter() != 0 ? k.getTextCharacter() : (juce::juce_wchar) k.getKeyCode());
    if (cmd && c == 'c') { editCommand (copy); return true; }
    if (cmd && c == 'x' && editable) { editCommand (cut); return true; }
    if (cmd && c == 'v' && editable) { editCommand (paste); return true; }
    if (cmd && c == 'd' && editable) { editCommand (duplicate); return true; }
    if (cmd && c == 'a') { editCommand (selectAll); return true; }
    if ((k.getKeyCode() == juce::KeyPress::backspaceKey || k.getKeyCode() == juce::KeyPress::deleteKey) && editable && hasSelection()) { editCommand (remove); return true; }
    if (k.getKeyCode() == juce::KeyPress::escapeKey && quickBar->isOpen()) { quickBar->close(); return true; }
    if (k.getKeyCode() == juce::KeyPress::escapeKey && hasSelection()) { clearSelection(); return true; }
    // a line you clicked: the arrow keys move it to the next / previous zero crossing
    if (selectedMarker >= 0 && (k.getKeyCode() == juce::KeyPress::leftKey || k.getKeyCode() == juce::KeyPress::rightKey))
    { stepMarker (k.getKeyCode() == juce::KeyPress::rightKey ? 1 : -1); return true; }
    return false;   // Cmd+Z and the rest go to the window
}

static juce::Component::SafePointer<WaveView> lastClickedWave;
WaveView* WaveView::lastClicked() { return lastClickedWave.getComponent(); }
void WaveView::mouseDown (const juce::MouseEvent& e)
{
    lastClickedWave = this;
    grabKeyboardFocus();
    moved = false;
    if (audio == nullptr) return;
    foldPress = night() && ! e.mods.isPopupMenu() && foldBox().contains (e.position); if (foldPress) { folded = ! folded; repaint(); return; }   // V20
    menuAt = e.position; if (e.mods.isPopupMenu()) { showMenu(); return; }
    if (quickBar->isVisible()) quickBar->close();
    const float x = (float) e.x;
    panAnchor = e.x;
    panStart = viewStart;
    if ((dragging = envPointAt (e.position)) >= 0) { dragMode = 6; return; }
    if ((dragging = markerAt (x)) >= 0) { dragMode = 1; selectedMarker = dragging; repaint(); return; }
    selectedMarker = -1;
    if (e.mods.isCommandDown() || (showRuler && e.y > getHeight() - 18)) { dragMode = 5; setMouseCursor (juce::MouseCursor::DraggingHandCursor); return; }
    if (hasSelection() && std::abs (sampleToX (selStart) - x) < 5.0f) { dragMode = 3; return; }
    if (hasSelection() && std::abs (sampleToX (selEnd) - x) < 5.0f) { dragMode = 4; return; }
    dragMode = 2; editBar->setPeek (false);
    anchor = snapped (xToSample (x), e.mods.isAltDown());
}
void WaveView::mouseDrag (const juce::MouseEvent& e)
{
    if (audio == nullptr || foldPress) return;
    if (e.getDistanceFromDragStart() > 2) moved = true;
    const double here = xToSample ((float) e.x);
    switch (dragMode)
    {
        case 1:
        {
            const double s = snapped (here, e.mods.isAltDown());
            markers[(size_t) dragging].pos = s;
            repaint();
            if (onMarkerMoved) onMarkerMoved (dragging, s);
            return;
        }
        case 2: if (moved) { selStart = juce::jmin (anchor, snapped (here, e.mods.isAltDown())); selEnd = juce::jmax (anchor, snapped (here, e.mods.isAltDown())); repaint(); } return;
        case 3: { const double s = snapped (here, e.mods.isAltDown()); selStart = juce::jmin (s, selEnd); repaint(); return; }
        case 4: { const double s = snapped (here, e.mods.isAltDown()); selEnd = juce::jmax (s, selStart); repaint(); return; }
        case 6:
        {
            const auto r = plotArea();
            auto& p = envelope[(size_t) dragging];
            p.pos = juce::jlimit (0.0, audio != nullptr ? (double) audio->getNumSamples() : 1.0, here);
            p.level = juce::jlimit (0.0f, 1.0f, 1.0f - ((float) e.y - r.getY() - 16.0f) / juce::jmax (1.0f, r.getHeight() - 30.0f));
            repaint();
            if (onEnvMoved) onEnvMoved (dragging, p.pos, p.level);
            return;
        }
        case 5:
        {
            const double perPixel = (viewEnd - viewStart) / juce::jmax (1, getWidth());
            setView (panStart - (e.x - panAnchor) * perPixel, panStart - (e.x - panAnchor) * perPixel + (viewEnd - viewStart));
            return;
        }
        default: return;
    }
}
void WaveView::mouseUp (const juce::MouseEvent& e)
{
    if (foldPress) { foldPress = false; return; }
    if (dragMode == 2 && ! moved)
    {
        // a click: the cursor goes here (paste lands here), the selection is cleared
        cursorPos = snapped (xToSample ((float) e.x), e.mods.isAltDown());
        clearSelection();
    }
    dragMode = 0;
    dragging = -1;
    setMouseCursor (juce::MouseCursor::IBeamCursor);
    placeEditBar();
    repaint();
}
void WaveView::mouseMove (const juce::MouseEvent& e)
{
    const float x = (float) e.x; if (night() && foldBox().contains (e.position)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); return; }
    if (envPointAt (e.position) >= 0) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); return; }
    if (markerAt (x) >= 0 || (hasSelection() && (std::abs (sampleToX (selStart) - x) < 5.0f || std::abs (sampleToX (selEnd) - x) < 5.0f)))
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    else if (showRuler && e.y > getHeight() - 18) setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    else setMouseCursor (juce::MouseCursor::IBeamCursor);
}
void WaveView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (e.mods.isAltDown())
    {
        // taller / shorter (vertical zoom)
        vZoom = juce::jlimit (1.0f, 32.0f, vZoom * (w.deltaY > 0 ? 1.15f : 1.0f / 1.15f));
        repaint();
        return;
    }
    if (std::abs (w.deltaX) > std::abs (w.deltaY) || e.mods.isShiftDown())
    {
        const double span = viewEnd - viewStart;
        const double move = -(std::abs (w.deltaX) > 0 ? w.deltaX : w.deltaY) * span * 0.5;
        setView (viewStart + move, viewStart + move + span);
        return;
    }
    zoomAround (xToSample ((float) e.x), w.isSmooth ? std::exp (-w.deltaY * 2.5) : (w.deltaY > 0 ? 0.8 : 1.25));
}
void WaveView::fitHeight (double from, double to)
{
    if (from < 0) { from = viewStart; to = viewEnd; }
    float pk = 0.0f;
    for (int i = juce::jmax (0, (int) from); i < juce::jmin ((int) monoData.size(), (int) to + 1); ++i) pk = juce::jmax (pk, std::abs (monoData[(size_t) i]));
    vZoom = pk > 1.0e-6f ? juce::jlimit (1.0f, 64.0f, 0.8f / pk) : 1.0f;
    repaint();
}
void WaveView::mouseMagnify (const juce::MouseEvent& e, float scale) { zoomAround (xToSample ((float) e.x), 1.0 / juce::jmax (0.1f, scale)); }
void WaveView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (onMarkerReset) if (const int m = markerAt ((float) e.x); m >= 0) { onMarkerReset (m); return; }
    if (onDoubleClick) onDoubleClick();
    else { vZoom = 1.0f; showAll(); }
}


// ---- EqGraph ---------------------------------------------------------------------------------------------------------------------
EqGraph::EqGraph() {}
float EqGraph::freqToX (double f) const { return (float) (std::log10 (f / 20.0) / 3.0 * getWidth()); }
double EqGraph::xToFreq (float x) const { return 20.0 * std::pow (10.0, 3.0 * x / juce::jmax (1, getWidth())); }
float EqGraph::dbToY (double db) const { return (float) (getHeight() * 0.5 - db / 18.0 * getHeight() * 0.42); }
double EqGraph::yToDb (float y) const { return (getHeight() * 0.5 - y) / (getHeight() * 0.42) * 18.0; }
juce::Point<float> EqGraph::nodePos (int i) const
{
    const auto& b = eq->bands[(size_t) i];
    const bool cut = b.type == EqBand::lowCut || b.type == EqBand::highCut || b.type == EqBand::notch;
    return { freqToX (b.freq), dbToY (cut ? -3.0 : b.gain) };
}
void EqGraph::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (field());
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (line());
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    if (eq == nullptr) return;
    g.setFont (mono (9.5f));
    for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
    {
        const float x = freqToX (f);
        g.setColour (line().withAlpha (0.5f));
        g.drawVerticalLine ((int) x, 2.0f, r.getBottom() - 2.0f);
        if (! compact)
        {
            g.setColour (dim());
            g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), (int) x - 15, (int) r.getBottom() - 13, 30, 11, juce::Justification::centred);
        }
    }
    g.setColour (line());
    g.drawHorizontalLine ((int) dbToY (0), 0, r.getWidth());
    const double sr = 48000.0;
    juce::Path curve, sel;
    for (int x = 0; x <= getWidth(); x += 2)
    {
        const double f = xToFreq ((float) x);
        const float y = juce::jlimit (0.0f, r.getHeight(), dbToY (juce::jlimit (-24.0, 24.0, eq->responseDb (f, sr))));
        if (x == 0) curve.startNewSubPath ((float) x, y); else curve.lineTo ((float) x, y);
        const auto& b = eq->bands[(size_t) eq->selected];
        const float ys = juce::jlimit (0.0f, r.getHeight(), dbToY (juce::jlimit (-24.0, 24.0, b.magnitudeDb (f, sr))));
        if (x == 0) sel.startNewSubPath ((float) x, ys); else sel.lineTo ((float) x, ys);
    }
    juce::Path fill (curve);
    fill.lineTo (r.getRight(), dbToY (0));
    fill.lineTo (0, dbToY (0));
    fill.closeSubPath();
    g.setColour (colour.withAlpha (0.16f));
    g.fillPath (fill);
    if (eq->bands[(size_t) eq->selected].on)
    {
        juce::Path d;
        const float dash[] { 4.0f, 3.0f };
        juce::PathStrokeType (1.2f).createDashedStroke (d, sel, dash, 2);
        g.setColour (text().withAlpha (0.35f));
        g.fillPath (d);
    }
    g.setColour (colour);
    g.strokePath (curve, juce::PathStrokeType (2.0f));
    const float size = compact ? 16.0f : 20.0f;
    for (int i = 0; i < 8; ++i)
    {
        if (! eq->bands[(size_t) i].on) continue;
        const auto p = nodePos (i);
        const bool s = i == eq->selected;
        g.setColour (s ? colour : control());
        g.fillEllipse (p.x - size / 2, p.y - size / 2, size, size);
        g.setColour (colour);
        g.drawEllipse (p.x - size / 2, p.y - size / 2, size, size, 2.0f);
        g.setColour (s ? ink() : text());
        g.setFont (mono (compact ? 10.0f : 11.5f, true));
        g.drawText (juce::String (i + 1), juce::Rectangle<float> (p.x - size / 2, p.y - size / 2, size, size), juce::Justification::centred);
    }
}
void EqGraph::mouseDown (const juce::MouseEvent& e)
{
    if (eq == nullptr) return;
    dragging = -1;
    float best = 14.0f;
    for (int i = 0; i < 8; ++i)
    {
        if (! eq->bands[(size_t) i].on) continue;
        const float d = nodePos (i).getDistanceFrom (e.position);
        if (d < best) { best = d; dragging = i; }
    }
    if (dragging >= 0) { eq->selected = dragging; if (onSelect) onSelect(); repaint(); }
}
void EqGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (eq == nullptr || dragging < 0) return;
    auto& b = eq->bands[(size_t) dragging];
    b.freq = (float) juce::jlimit (20.0, 20000.0, xToFreq ((float) e.x));
    if (b.type == EqBand::bell || b.type == EqBand::lowShelf || b.type == EqBand::highShelf)
        b.gain = (float) juce::jlimit (-18.0, 18.0, yToDb ((float) e.y));
    repaint();
    if (onChange) onChange();
}
void EqGraph::mouseUp (const juce::MouseEvent&) { dragging = -1; }
void EqGraph::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (eq == nullptr) return;
    auto& b = eq->bands[(size_t) eq->selected];
    b.q = juce::jlimit (0.1f, 18.0f, b.q * (w.deltaY > 0 ? 1.12f : 0.89f));
    repaint();
    if (onChange) onChange();
}
void EqGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (eq == nullptr) return;
    for (int i = 0; i < 8; ++i)
        if (! eq->bands[(size_t) i].on)
        {
            auto& b = eq->bands[(size_t) i];
            b.on = true;
            b.type = EqBand::bell;
            b.freq = (float) xToFreq ((float) e.x);
            b.gain = (float) juce::jlimit (-18.0, 18.0, yToDb ((float) e.y));
            b.q = 1.0f;
            eq->selected = i;
            repaint();
            if (onSelect) onSelect();
            if (onChange) onChange();
            return;
        }
}

// ---- SplitterGraph -----------------------------------------------------------------------------------------------------------------
SplitterGraph::SplitterGraph() { setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); }
juce::Rectangle<float> SplitterGraph::plot() const
{
    auto r = getLocalBounds().toFloat();
    return large ? r.withTrimmedBottom (18.0f).withTrimmedTop (22.0f) : r.withTrimmedBottom (16.0f);
}
float SplitterGraph::freqToX (double f) const { auto p = plot(); return p.getX() + (float) (std::log10 (f / 20.0) / 3.0) * p.getWidth(); }
double SplitterGraph::xToFreq (float x) const { auto p = plot(); return 20.0 * std::pow (10.0, 3.0 * (x - p.getX()) / juce::jmax (1.0f, p.getWidth())); }
void SplitterGraph::paint (juce::Graphics& g)
{
    if (splitter == nullptr) return;
    const auto p = plot();
    g.setColour (field());
    g.fillRoundedRectangle (p, 4.0f);
    const int nb = splitter->numBands();
    const double f1 = splitter->crossover (0), f2 = juce::jmax (f1 * 1.2, (double) splitter->crossover (1));
    auto dbY = [&] (double db) { return p.getY() + 6.0f + (float) (juce::jmin (36.0, -db) / 36.0) * (p.getHeight() - 6.0f); };
    auto lp = [] (double f, double fc) { return 1.0 / (1.0 + std::pow (f / fc, 4.0)); };
    auto hp = [] (double f, double fc) { const double x = std::pow (f / fc, 4.0); return x / (1.0 + x); };
    if (large)
    {
        g.setFont (mono (10.0f));
        for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
        {
            g.setColour (line().withAlpha (0.5f));
            g.drawVerticalLine ((int) freqToX (f), p.getY(), p.getBottom());
            g.setColour (dim());
            g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), (int) freqToX (f) - 15, (int) p.getBottom() + 3, 30, 12, juce::Justification::centred);
        }
        for (double db : { 0.0, -12.0, -24.0 })
        {
            g.setColour (line().withAlpha (0.6f));
            g.drawHorizontalLine ((int) dbY (db), p.getX(), p.getRight());
        }
    }
    for (int b = 0; b < nb; ++b)
    {
        juce::Path curve;
        for (int k = 0; k <= 160; ++k)
        {
            const double f = 20.0 * std::pow (10.0, 3.0 * k / 160.0);
            double m;
            if (nb == 2) m = b == 0 ? lp (f, f1) : hp (f, f1);
            else m = b == 0 ? lp (f, f1) : (b == 1 ? hp (f, f1) * lp (f, f2) : hp (f, f2));
            const float y = dbY (20.0 * std::log10 (juce::jmax (1.0e-5, m)));
            if (k == 0) curve.startNewSubPath (freqToX (f), y); else curve.lineTo (freqToX (f), y);
        }
        juce::Path fill (curve);
        fill.lineTo (p.getRight(), p.getBottom());
        fill.lineTo (p.getX(), p.getBottom());
        fill.closeSubPath();
        const auto c = bandColour (nb == 2 && b == 1 ? 2 : b);
        g.setColour (c.withAlpha (0.18f));
        g.fillPath (fill);
        g.setColour (c);
        g.strokePath (curve, juce::PathStrokeType (large ? 2.2f : 1.6f));
        const double lo = b == 0 ? 20.0 : (b == 1 ? f1 : f2), hi = b == nb - 1 ? 20000.0 : (b == 0 ? f1 : f2);
        const float cx = (freqToX (lo) + freqToX (hi)) * 0.5f;
        const juce::String names[] { "LOW", nb == 2 ? "HIGH" : "MID", "HIGH" };
        g.setFont (heading (large ? 17.0f : 12.5f));
        g.drawText (names[b] + (large ? juce::String() : juce::String::fromUTF8 (" \xc2\xb7 ") + juce::String (splitter->bandChains[(size_t) b].countOn())),
                    juce::Rectangle<float> (cx - 50, p.getY() + (large ? 6.0f : p.getHeight() * 0.32f), 100, 16), juce::Justification::centred);
    }
    for (int i = 0; i < nb - 1; ++i)
    {
        const double f = i == 0 ? f1 : f2;
        const float x = freqToX (f), y = dbY (-6.0);
        const float s = large ? 16.0f : 10.0f;
        g.setColour (text());
        g.fillEllipse (x - s / 2, y - s / 2, s, s);
        g.setFont (mono (large ? 12.0f : 10.0f, true));
        const auto label = formatHz (f);
        if (large)
        {
            const float w = (float) juce::GlyphArrangement::getStringWidthInt (mono (12.0f, true), label) + 12.0f;
            auto box = juce::Rectangle<float> (x - w / 2, 2.0f, w, 17.0f);
            g.setColour (text());
            g.fillRoundedRectangle (box, 4.0f);
            g.setColour (ink());
            g.drawText (label, box, juce::Justification::centred);
        }
        else
        {
            g.setColour (text());
            g.drawText (label, juce::Rectangle<float> (x - 40, p.getBottom() + 2.0f, 80, 13), juce::Justification::centred);
        }
    }
}
void SplitterGraph::mouseDown (const juce::MouseEvent& e)
{
    if (splitter == nullptr) return;
    dragging = 0;
    if (splitter->numBands() == 3 && std::abs (e.position.x - freqToX (splitter->crossover (1))) < std::abs (e.position.x - freqToX (splitter->crossover (0))))
        dragging = 1;
}
void SplitterGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (splitter == nullptr || dragging < 0) return;
    double f = juce::jlimit (30.0, 16000.0, xToFreq (e.position.x));
    if (splitter->numBands() == 3)
    {
        if (dragging == 0) f = juce::jmin (f, (double) splitter->crossover (1) / 1.25);
        else f = juce::jmax (f, (double) splitter->crossover (0) * 1.25);
    }
    splitter->params[(size_t) dragging].value = (float) f;
    repaint();
    if (onChange) onChange();
}

// ---- StitchLook: menus in the chosen look -------------------------------------------------------------------------------
namespace
{
// fades a menu window in over a few display frames (and slides it 6 px into place)
struct MenuFade final : public juce::ComponentListener
{
    explicit MenuFade (juce::Component& c) : comp (&c), vb (&c, [this] { step(); })
    {
        c.setAlpha (0.0f);
        c.addComponentListener (this);
    }
    void step()
    {
        if (comp == nullptr || done) return;
        if (start == 0.0) start = juce::Time::getMillisecondCounterHiRes();
        const float t = juce::jlimit (0.0f, 1.0f, (float) ((juce::Time::getMillisecondCounterHiRes() - start) / 140.0));
        comp->setAlpha (1.0f - std::pow (1.0f - t, 3.0f));
        done = t >= 1.0f;
    }
    // lives as long as its menu. The display link has to go while the menu is still there: a menu closed before it had faded in used to leave it pointing at nothing
    void componentBeingDeleted (juce::Component& c) override { c.removeComponentListener (this); comp = nullptr; vb = {}; juce::MessageManager::callAsync ([this] { delete this; }); }
    juce::Component* comp;
    bool done = false;
    juce::VBlankAttachment vb;
    double start = 0.0;
};
}
void StepArrow::paint (juce::Graphics& g)
{
    const auto c = getLocalBounds().toFloat().getCentre(); const float d = (float) dir; juce::Path p; p.startNewSubPath (c.x - 2.8f * d, c.y - 5.5f); p.lineTo (c.x + 2.8f * d, c.y); p.lineTo (c.x - 2.8f * d, c.y + 5.5f);
    const bool on = isMouseOver(); g.setColour (on ? menuLit (colour) : paper().withAlpha (0.55f)); g.strokePath (p, juce::PathStrokeType (isMouseButtonDown() ? 2.1f : 1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void StitchLook::positionComboBoxText (juce::ComboBox& box, juce::Label& l)
{
    if (nightMode() && box.getProperties().contains ("arrows")) { l.setBounds (box.getLocalBounds()); l.setFont (getComboBoxFont (box)); return; }
    TriadLook::positionComboBoxText (box, l);
}
juce::Colour& menuColour() { static juce::Colour c = accent(); return c; }
juce::Colour menuLit (juce::Colour c) { return c.brighter (0.25f); }
juce::Component*& menuHostForTests() { static juce::Component* c = nullptr; return c; }
juce::Component* StitchLook::getParentComponentForMenuOptions (const juce::PopupMenu::Options& o) { return menuHostForTests() != nullptr ? menuHostForTests() : TriadLook::getParentComponentForMenuOptions (o); }
int StitchLook::getMenuWindowFlags() { return nightMode() ? 0 : TriadLook::getMenuWindowFlags(); }      // (the system's own shadow puts a light edge round the box)
int StitchLook::getPopupMenuColumnSeparatorWidthWithOptions (const juce::PopupMenu::Options& o) { return nightMode() ? 0 : TriadLook::getPopupMenuColumnSeparatorWidthWithOptions (o); }
void StitchLook::drawPopupMenuColumnSeparatorWithOptions (juce::Graphics& g, const juce::Rectangle<int>& r, const juce::PopupMenu::Options& o) { if (! nightMode()) TriadLook::drawPopupMenuColumnSeparatorWithOptions (g, r, o); }
void StitchLook::getIdealPopupMenuSectionHeaderSizeWithOptions (const juce::String& t, int standard, int& w, int& h, const juce::PopupMenu::Options& o)
{
    TriadLook::getIdealPopupMenuSectionHeaderSizeWithOptions (t, standard, w, h, o); if (nightMode()) h = 28;
}
juce::PopupMenu::Options StitchLook::getOptionsForComboBoxPopupMenu (juce::ComboBox& box, juce::Label& label)
{
    const auto& p = box.getProperties(); menuColour() = p.contains ("menuColour") ? juce::Colour ((juce::uint32) (juce::int64) p["menuColour"]) : soundColours().c;
    return TriadLook::getOptionsForComboBoxPopupMenu (box, label);
}
void StitchLook::drawLabel (juce::Graphics& g, juce::Label& l)
{
    auto* box = nightMode() ? dynamic_cast<juce::ComboBox*> (l.getParentComponent()) : nullptr; if (box == nullptr || l.isBeingEdited()) { TriadLook::drawLabel (g, l); return; }
    const auto& p = box->getProperties(); const auto c = p.contains ("menuColour") ? juce::Colour ((juce::uint32) (juce::int64) p["menuColour"]) : soundColours().c;   // over it: the word lights up, as in the menus
    g.setColour (! box->isEnabled() ? paper().withAlpha (0.3f) : box->isMouseOver (true) || box->isPopupActive() ? menuLit (c) : l.findColour (juce::Label::textColourId)); g.setFont (getLabelFont (l));
    const auto a = getLabelBorderSize (l).subtractedFrom (l.getLocalBounds()); g.drawFittedText (l.getText(), a, l.getJustificationType(), 1, l.getMinimumHorizontalScale());
}
// ---- questions and messages: the same box, their buttons are words
juce::Font StitchLook::getAlertWindowTitleFont() { return nightMode() ? body (17.0f, true) : TriadLook::getAlertWindowTitleFont(); }
juce::Font StitchLook::getAlertWindowMessageFont() { return nightMode() ? body (13.5f) : TriadLook::getAlertWindowMessageFont(); }
juce::Font StitchLook::getAlertWindowFont() { return nightMode() ? body (13.5f) : TriadLook::getAlertWindowFont(); }
int StitchLook::getAlertWindowButtonHeight() { return nightMode() ? 32 : TriadLook::getAlertWindowButtonHeight(); }
void StitchLook::drawAlertBox (juce::Graphics& g, juce::AlertWindow& w, const juce::Rectangle<int>& area, juce::TextLayout& layout)
{
    if (! nightMode()) { TriadLook::drawAlertBox (g, w, area, layout); return; }
    g.setColour (menuBack()); g.fillRoundedRectangle (w.getLocalBounds().toFloat(), 14.0f); layout.draw (g, area.toFloat());
}
void StitchLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& c, bool over, bool down)
{
    if (nightMode() && dynamic_cast<juce::AlertWindow*> (b.getParentComponent()) != nullptr) return;
    TriadLook::drawButtonBackground (g, b, c, over, down);
}
void StitchLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool down)
{
    if (! nightMode() || dynamic_cast<juce::AlertWindow*> (b.getParentComponent()) == nullptr) { TriadLook::drawButtonText (g, b, over, down); return; }
    g.setColour (over || down ? menuLit (accent()) : paper().withAlpha (0.9f)); g.setFont (body (15.0f, true)); g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}
juce::AlertWindow* question (juce::Component& from, const juce::String& title, const juce::String& message)
{
    auto* w = new juce::AlertWindow (title, message, juce::MessageBoxIconType::NoIcon, &from); if (nightMode()) { w->setLookAndFeel (&from.getLookAndFeel()); w->setDropShadowEnabled (false); w->setOpaque (false); } return w;
}
void say (juce::Component& from, const juce::String& message)
{
    auto* w = question (from, "Sound Stitch", message); w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey), juce::KeyPress (juce::KeyPress::escapeKey)); w->enterModalState (true, nullptr, true);
}
juce::Font StitchLook::getPopupMenuFont() { return lookId() ? body (14.0f) : TriadLook::getPopupMenuFont(); }
int StitchLook::getPopupMenuBorderSizeWithOptions (const juce::PopupMenu::Options& o) { return nightMode() ? 11 : lookId() ? 8 : TriadLook::getPopupMenuBorderSizeWithOptions (o); }
void StitchLook::preparePopupMenuWindow (juce::Component& w)
{
    if (lookId() != 0) new MenuFade (w);   // deletes itself once the menu is in, or goes
}
void StitchLook::drawPopupMenuBackgroundWithOptions (juce::Graphics& g, int width, int height, const juce::PopupMenu::Options& o)
{
    if (lookId() == 0) { TriadLook::drawPopupMenuBackgroundWithOptions (g, width, height, o); return; }
    const auto& l = look();
    if (nightMode()) { if (! juce::Desktop::canUseSemiTransparentWindows() && menuHostForTests() == nullptr) g.fillAll (menuBack()); g.setColour (menuBack()); g.fillRoundedRectangle (juce::Rectangle<float> ((float) width, (float) height), 11.0f); return; }
    const auto r = juce::Rectangle<float> ((float) width, (float) height).reduced (0.5f);
    if (! juce::Desktop::canUseSemiTransparentWindows()) g.fillAll (l.card);
    juce::ColourGradient body (l.light ? juce::Colours::white : l.cardTop.brighter (0.05f).withAlpha (1.0f), 0.0f, 0.0f, l.card.withAlpha (1.0f), 0.0f, (float) height, false);
    g.setGradientFill (body);
    g.fillRoundedRectangle (r, 14.0f);
    if (! l.light)
    {
        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.05f), (float) width * 0.25f, 0.0f, juce::Colours::white.withAlpha (0.0f), (float) width * 0.25f + (float) width * 0.8f, 0.0f, true);
        g.setGradientFill (sheen);
        g.fillRoundedRectangle (r, 14.0f);
    }
    g.setColour (l.light ? juce::Colours::black.withAlpha (0.1f) : juce::Colours::white.withAlpha (0.09f));
    g.drawRoundedRectangle (r, 14.0f, 1.0f);
}
void StitchLook::drawPopupMenuItemWithOptions (juce::Graphics& g, const juce::Rectangle<int>& area, bool isHighlighted,
                                               const juce::PopupMenu::Item& item, const juce::PopupMenu::Options& o)
{
    if (lookId() == 0) { TriadLook::drawPopupMenuItemWithOptions (g, area, isHighlighted, item, o); return; }
    const auto& l = look();
    if (nightMode())
    {
        if (item.isSeparator) return;      // a little room, no line
        const auto W = paper(); const auto lit = menuLit (item.colour.isTransparent() ? menuColour() : item.colour); const bool on = isHighlighted && item.isEnabled;
        const auto ink = ! item.isEnabled ? W.withAlpha (0.28f) : on || item.isTicked ? lit : W.withAlpha (0.9f); auto t = area.toFloat().withTrimmedLeft (18.0f).withTrimmedRight (18.0f);
        if (item.subMenu != nullptr) { juce::Path p; const float ax = (float) area.getRight() - 20.0f, y = area.toFloat().getCentreY(); p.startNewSubPath (ax - 2.5f, y - 5.0f); p.lineTo (ax + 2.5f, y); p.lineTo (ax - 2.5f, y + 5.0f); g.setColour (on ? lit : W.withAlpha (0.6f)); g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); t.removeFromRight (14.0f); }
        if (item.shortcutKeyDescription.isNotEmpty()) { g.setColour (W.withAlpha (0.42f)); g.setFont (body (12.0f)); g.drawText (item.shortcutKeyDescription, t, juce::Justification::centredRight, true); }
        g.setColour (ink); g.setFont (body (15.0f, true)); g.drawText (item.text, t, juce::Justification::centredLeft, true); return;
    }
    if (item.isSeparator)
    {
        g.setColour (l.light ? juce::Colours::black.withAlpha (0.07f) : juce::Colours::white.withAlpha (0.06f));
        g.fillRect (juce::Rectangle<float> ((float) area.getX() + 14.0f, (float) area.getCentreY() - 0.5f, (float) area.getWidth() - 28.0f, 1.0f));
        return;
    }
    const auto row = area.toFloat().reduced (4.0f, 1.5f);
    const auto accent = lookId() == 1 ? juce::Colours::white : lookColour (soundColours().c);
    if (isHighlighted && item.isEnabled && ! nightMode())   // (night: only the words light up)
    {
        g.setColour (l.light ? juce::Colours::black.withAlpha (0.05f) : juce::Colours::white.withAlpha (0.07f));
        g.fillRoundedRectangle (row, 9.0f);
    }
    float x = row.getX() + 14.0f;
    const float cy = row.getCentreY();
    if (item.isTicked)
    {
        if (l.glow) drawGlow (g, { x + 2.5f, cy }, 9.0f, accent, 0.55f);
        g.setColour (accent);
        g.fillEllipse (x, cy - 2.5f, 5.0f, 5.0f);
    }
    x += 16.0f;
    auto ink = item.colour.isTransparent() ? (isHighlighted && nightMode() ? accent.brighter (0.35f) : item.isTicked || isHighlighted ? text() : text().withAlpha (0.82f)) : lookColour (item.colour);
    if (! item.isEnabled) ink = dim().withMultipliedAlpha (0.7f);
    g.setColour (ink);
    g.setFont (body (14.0f, item.isTicked));
    auto t = row.withLeft (x).withTrimmedRight (14.0f);
    if (item.subMenu != nullptr)
    {
        juce::Path arrow;
        const float ax = row.getRight() - 16.0f;
        arrow.startNewSubPath (ax - 3.0f, cy - 4.0f); arrow.lineTo (ax + 1.0f, cy); arrow.lineTo (ax - 3.0f, cy + 4.0f);
        g.setColour (dim());
        g.strokePath (arrow, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (ink);
        t.removeFromRight (16.0f);
    }
    if (item.shortcutKeyDescription.isNotEmpty())
    {
        g.setColour (dim());
        g.setFont (body (12.5f));
        g.drawText (item.shortcutKeyDescription, t, juce::Justification::centredRight, true);
        g.setColour (ink);
        g.setFont (body (14.0f, item.isTicked));
    }
    g.drawText (item.text, t, juce::Justification::centredLeft, true);
}
void StitchLook::drawPopupMenuSectionHeaderWithOptions (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& t, const juce::PopupMenu::Options& o)
{
    if (lookId() == 0) { TriadLook::drawPopupMenuSectionHeaderWithOptions (g, area, t, o); return; }
    if (nightMode()) { g.setColour (paper().withAlpha (0.42f)); g.setFont (body (12.0f)); g.drawText (lookText (t), area.withTrimmedLeft (18), juce::Justification::centredLeft); return; }
    g.setColour (dim());
    g.setFont (body (11.5f, true));
    g.drawText (lookText (t), area.reduced (18, 0).withTrimmedTop (6), juce::Justification::centredLeft);
}
void StitchLook::getIdealPopupMenuItemSizeWithOptions (const juce::String& t, bool sep, int standard, int& w, int& h, const juce::PopupMenu::Options& o)
{
    if (lookId() == 0) { TriadLook::getIdealPopupMenuItemSizeWithOptions (t, sep, standard, w, h, o); return; }
    if (nightMode()) { h = sep ? 9 : 32; w = sep ? 60 : juce::jmax (120, juce::GlyphArrangement::getStringWidthInt (body (15.0f, true), t) + 58); return; }
    h = sep ? 11 : 32;
    w = juce::GlyphArrangement::getStringWidthInt (body (14.0f, true), t) + 74;
}
void StitchLook::drawComboBox (juce::Graphics& g, int width, int height, bool down, int bx, int by, int bw, int bh, juce::ComboBox& box)
{
    if (lookId() == 0) { TriadLook::drawComboBox (g, width, height, down, bx, by, bw, bh, box); return; }
    if (night())   // the word and a small chevron, no box (a soft light on hover)
    {
        if (box.getProperties().contains ("arrows")) return;       // (its arrows are beside it)
        auto r = juce::Rectangle<float> ((float) width, (float) height);
        juce::Path chev; const float cx = r.getRight() - 12.0f, cy = r.getCentreY();
        chev.startNewSubPath (cx - 5.0f, cy - 2.5f); chev.lineTo (cx, cy + 2.5f); chev.lineTo (cx + 5.0f, cy - 2.5f);
        const auto& mp = box.getProperties(); g.setColour (box.isEnabled() && (box.isMouseOver (true) || box.isPopupActive()) ? menuLit (mp.contains ("menuColour") ? juce::Colour ((juce::uint32) (juce::int64) mp["menuColour"]) : soundColours().c) : text().withAlpha (0.7f));
        g.strokePath (chev, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        return;
    }
    const auto& l = look();
    auto r = juce::Rectangle<float> ((float) width, (float) height).reduced (0.5f);
    const float rad = juce::jmin (10.0f, r.getHeight() * 0.5f);
    juce::ColourGradient fill (l.light ? juce::Colours::white : l.control.brighter (0.06f), 0.0f, 0.0f, l.control, 0.0f, (float) height, false);
    g.setGradientFill (fill);
    g.fillRoundedRectangle (r, rad);
    g.setColour (l.light ? juce::Colours::black.withAlpha (0.08f) : juce::Colours::white.withAlpha (box.isMouseOver (true) ? 0.14f : 0.07f));
    g.drawRoundedRectangle (r, rad, 1.0f);
    juce::Path chev;
    const float cx = r.getRight() - 18.0f, cy = r.getCentreY();
    chev.startNewSubPath (cx - 4.0f, cy - 2.0f); chev.lineTo (cx, cy + 2.0f); chev.lineTo (cx + 4.0f, cy - 2.0f);
    g.setColour (dim());
    g.strokePath (chev, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
juce::Font StitchLook::getComboBoxFont (juce::ComboBox& b) { return night() ? body (b.getProperties().contains ("size") ? (float) b.getProperties()["size"] : 15.0f, true) : (lookId() ? body (14.0f, true) : TriadLook::getComboBoxFont (b)); }
void StitchLook::drawTooltip (juce::Graphics& g, const juce::String& t, int width, int height)
{
    if (lookId() == 0) { TriadLook::drawTooltip (g, t, width, height); return; }
    drawPopupMenuBackgroundWithOptions (g, width, height, {});
    g.setColour (text());
    g.setFont (body (13.0f));
    g.drawFittedText (t, juce::Rectangle<int> (width, height).reduced (12, 6), juce::Justification::centredLeft, 6);
}
void StitchLook::applyLook()
{
    applyTheme();
    if (lookId() == 0) return;
    const auto& l = look();
    setColour (juce::ComboBox::textColourId, l.text);
    setColour (juce::ComboBox::backgroundColourId, l.control);
    setColour (juce::ComboBox::arrowColourId, l.dim);
    setColour (juce::ComboBox::outlineColourId, l.line);
    setColour (juce::TextEditor::backgroundColourId, l.light ? juce::Colours::white : l.field);
    setColour (juce::TextEditor::textColourId, l.text);
    setColour (juce::TextEditor::outlineColourId, l.light ? juce::Colours::black.withAlpha (0.1f) : juce::Colours::white.withAlpha (0.08f));
    setColour (juce::TextEditor::focusedOutlineColourId, lookColour (soundColours().c));
    setColour (juce::CaretComponent::caretColourId, l.text);
    setColour (juce::Label::textColourId, l.text);
    setColour (juce::PopupMenu::backgroundColourId, nightMode() ? menuBack().withAlpha ((juce::uint8) 254) : l.card);     // not quite solid: a solid one gets white corners from JUCE
    if (nightMode()) { setColour (juce::AlertWindow::textColourId, paper().withAlpha (0.9f)); setColour (juce::AlertWindow::backgroundColourId, menuBack()); setColour (juce::AlertWindow::outlineColourId, juce::Colours::transparentBlack); }
    setColour (juce::PopupMenu::textColourId, l.text);
    setColour (juce::PopupMenu::highlightedTextColourId, l.text);
    setColour (juce::TooltipWindow::textColourId, l.text);
    setColour (juce::ListBox::backgroundColourId, l.field);
}
juce::Image menuPicture (juce::LookAndFeel& lf, const juce::PopupMenu& menu, int width, float scale, int highlighted)
{
    juce::PopupMenu::Options o;
    std::vector<std::pair<juce::PopupMenu::Item, int>> rows;
    const int border = lf.getPopupMenuBorderSizeWithOptions (o);
    int h = border * 2;
    for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
    {
        int iw = 0, ih = 0;
        auto& item = it.getItem();
        if (item.isSectionHeader) lf.getIdealPopupMenuSectionHeaderSizeWithOptions (item.text, 24, iw, ih, o);
        else lf.getIdealPopupMenuItemSizeWithOptions (item.text, item.isSeparator, 24, iw, ih, o);
        rows.push_back ({ item, ih });
        h += ih;
    }
    juce::Image img (juce::Image::ARGB, juce::roundToInt ((float) width * scale), juce::roundToInt ((float) h * scale), true);
    juce::Graphics g (img);
    g.addTransform (juce::AffineTransform::scale (scale));
    lf.drawPopupMenuBackgroundWithOptions (g, width, h, o);
    int y = border, i = 0;
    for (auto& [item, ih] : rows)
    {
        const juce::Rectangle<int> area (0, y, width, ih);
        if (item.isSectionHeader) lf.drawPopupMenuSectionHeaderWithOptions (g, area, item.text, o);
        else lf.drawPopupMenuItemWithOptions (g, area, i == highlighted, item, o);
        y += ih; ++i;
    }
    return img;
}
}

namespace ss::ui
{
void Segmented::mouseMove (const juce::MouseEvent& e)
{
    int h = -1;
    for (int i = 0; i < options.size(); ++i) if (nightSegment (i).contains (e.position)) h = i;
    if (h != hovered) { hovered = h; if (night()) light.over (h); repaint(); }
}
void Segmented::mouseExit (const juce::MouseEvent&) { if (hovered != -1) { hovered = -1; if (night()) light.over (-1); repaint(); } }
float Segmented::idealNightWidth() const
{
    if (column)
    {
        float w = 0.0f;
        for (int i = 0; i < options.size(); ++i) w = juce::jmax (w, juce::GlyphArrangement::getStringWidth (body (nightFont, true), i < shown.size() ? shown[i] : lookText (options[i])));
        return w + 4.0f;
    }
    float w = 0.0f;
    const float least = signs.empty() ? (aboveH > 0.0f ? 40.0f : 0.0f) : 44.0f * signSize * nightFont / 18.0f; if (tight > 0.0f) { for (int i = 0; i < options.size(); ++i) w += juce::jmax (least, juce::GlyphArrangement::getStringWidth (body (nightFont, true), i < shown.size() ? shown[i] : lookText (options[i]))) + beforeW + (i > 0 ? tight : 0.0f); return w + 2.0f; }
    for (int i = 0; i < options.size(); ++i) w += nightui::choiceWidth (i < shown.size() ? shown[i] : lookText (options[i]), nightFont) + (i > 0 ? 6.0f : 0.0f);
    return w;
}
juce::Rectangle<float> Segmented::nightSegment (int index) const
{
    if (column)
    {
        const float y0 = ((float) getHeight() - columnStep * (float) options.size()) * 0.5f;
        return index < 0 || index >= options.size() ? juce::Rectangle<float>() : juce::Rectangle<float> (0.0f, y0 + columnStep * (float) index, (float) getWidth(), columnStep);
    }
    if (tight > 0.0f)
    {
        const float least = signs.empty() ? (aboveH > 0.0f ? 40.0f : 0.0f) : 44.0f * signSize * nightFont / 18.0f; float x = 0.0f; for (int i = 0; i < options.size(); ++i) { const float w = juce::jmax (least, juce::GlyphArrangement::getStringWidth (body (nightFont, true), i < shown.size() ? shown[i] : lookText (options[i]))) + beforeW + 2.0f; if (i == index) return { x, 0.0f, w, (float) getHeight() }; x += w - 2.0f + tight; } return {};
    }
    const float ideal = idealNightWidth(), k = ideal > (float) getWidth() ? (float) getWidth() / ideal : 1.0f;
    float x = 0.0f;
    for (int i = 0; i < options.size(); ++i)
    {
        const float w = nightui::choiceWidth (i < shown.size() ? shown[i] : lookText (options[i]), nightFont) * k;
        if (i == index) return { x, 0.0f, w, (float) getHeight() };
        x += w + 6.0f * k;
    }
    return {};
}
}

// ---- Night widgets ------------------------------------------------------------------------------------------------------------
namespace ss::ui
{
static double nowSeconds() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }

NightButton::NightButton (const juce::String& word, int ic) : juce::Button (word), icon (ic)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}
float NightButton::idealWidth() const
{
    const float tw = showWord ? juce::GlyphArrangement::getStringWidth (body (fontSize, true), getButtonText()) : 0.0f;
    return (icon >= 0 ? iconW + (showWord ? gap : 0.0f) : 0.0f) + tw + (showWord ? 14.0f : 6.0f) + (lit ? 18.0f : 0.0f);
}
double NightButton::hoverTime() const { return hoverStart < 0.0 ? 0.0 : juce::jmax (0.0001, nowSeconds() - hoverStart); }
void NightButton::mouseEnter (const juce::MouseEvent& e) { juce::Button::mouseEnter (e); hoverStart = nowSeconds(); if (showWord && isEnabled() && ! later) light.over (0); startTimerHz (icon == nightui::undo || icon == nightui::redo ? 60 : 30); }
void NightButton::mouseExit (const juce::MouseEvent& e) { juce::Button::mouseExit (e); hoverStart = -1.0; light.over (-1); repaint(); }
void NightButton::clicked() { if (showWord && ! later) light.press (0); clickAt = nowSeconds(); startTimerHz (icon == nightui::undo || icon == nightui::redo ? 60 : 30); }
void NightButton::timerCallback()
{
    if (selected && ! isShowing()) return;
    repaint(); const bool sign = icon == nightui::undo || icon == nightui::redo;
    if (sign) { const float to = hoverStart >= 0.0 && isEnabled() ? 1.0f : 0.0f; signHover += (to - signHover) * 0.17f; if (std::abs (to - signHover) < 0.01f) signHover = to; if (hoverStart < 0.0 && signHover > 0.0f) return; }
    if (! selected && hoverStart < 0.0 && (clickAt < 0.0 || nowSeconds() - clickAt > (sign ? 1.8 : 0.4))) stopTimer();
}
void NightButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat();
    const auto C = accent(), W = paper();
    const bool enabled = isEnabled() && ! later;
    if (icon == nightui::undo || icon == nightui::redo) { nightui::drawSign (g, r.getCentre().translated (0.0f, 1.0f), true, icon == nightui::undo ? -1 : 1, 0.80f, signHover, hoverTime(), clickAt < 0.0 ? -1.0 : nowSeconds() - clickAt, enabled ? 1.0f : 0.5f); return; }
    // nothing is lit from behind: hovered the word turns white, chosen it lights in its colour; a chosen tab's icon keeps moving
    if (selected && chosenAt < 0.0) { chosenAt = nowSeconds(); startTimerHz (30); }
    if (! selected) chosenAt = -1.0;
    const float warm = light[0].on * light[0].on * (3.0f - 2.0f * light[0].on);   // (V15: Export is white, its colour comes with the mouse)
    const auto word = ! enabled ? W.withAlpha (0.33f) : lit ? W.withAlpha (0.92f).interpolatedWith (C.brighter (0.35f), warm) : selected ? C.brighter (0.35f) : W.withAlpha (0.62f);
    const auto pic = ! enabled ? W.withAlpha (0.33f) : lit ? W.withAlpha (0.92f).interpolatedWith (C.brighter (0.3f), warm) : (selected || over ? W : W.withAlpha (showWord ? 0.55f : 0.8f));
    const auto white = W.withAlpha (0.82f + 0.18f * light[0].on).interpolatedWith (C.brighter (0.35f), warm);   /* (31 Dec: as bright as the signs beside the preset) */ const auto word2 = solid && enabled ? white : word, pic2 = solid && enabled ? white : pic;
    double t = enabled ? hoverTime() : 0.0;
    if (selected && t <= 0.0) t = nowSeconds() - chosenAt + 0.001;
    if (icon == nightui::advanced && t > 0.0) t = std::fmod (t, 9.0) + 0.3;
    if (under && icon >= 0)
    {
        const float o = light[0].on * light[0].on * (3.0f - 2.0f * light[0].on); nightui::drawIcon (g, juce::Rectangle<float> (iconW, iconH).withCentre ({ r.getCentreX(), r.getY() + iconDown }), icon, pic2.withMultipliedAlpha ((down ? 0.8f : 1.0f) * (solid ? 1.0f : 0.85f + 0.15f * o)), t);
        drawLitWord (g, onLine (r, body (fontSize, true), r.getBottom() - signFoot), getButtonText(), body (fontSize, true), juce::Justification::centred, word2, menuLit (C), wordSide (*this, r.getCentreX()), light[0]); return;
    }
    juce::Rectangle<float> ir;
    if (showWord) ir = juce::Rectangle<float> (iconW, iconH).withCentre ({ r.getX() + 4.0f + iconW * 0.5f, r.getCentreY() });
    else ir = juce::Rectangle<float> (iconW, iconH).withCentre (r.getCentre());
    if (icon >= 0) nightui::drawIcon (g, ir, icon, pic.withMultipliedAlpha (down ? 0.8f : 1.0f), t);
    if (showWord)
    {
        const auto at = r.withLeft (icon >= 0 ? ir.getRight() + gap : r.getX() + 4.0f); drawLitWord (g, at, getButtonText(), body (fontSize, true), juce::Justification::centredLeft, word, menuLit (C), wordSide (*this, at.getCentreX()), light[0]);
    }
}

// ---- Fader ----
Fader::Fader (const juce::String& n, std::function<juce::String (double)> f) : format (std::move (f))
{
    setName (n);
    setSliderStyle (juce::Slider::LinearHorizontal);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setScrollWheelEnabled (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}
juce::Rectangle<float> Fader::track() const
{
    const float cap = (faderLook().cap + 1.0f) * capScale, l = juce::jmax (cap, leftEnd.isNotEmpty() ? juce::GlyphArrangement::getStringWidth (body (10.5f, true), leftEnd) + 7.0f : 0.0f),
                rr = juce::jmax (cap, rightEnd.isNotEmpty() ? juce::GlyphArrangement::getStringWidth (body (10.5f, true), rightEnd) + 7.0f : 0.0f);
    const float cy = lines.track > 0.0f ? lines.track : under ? (showText ? textSize * (centred ? 1.1f : 1.25f) + (centred ? 0.0f : 3.0f) : 0.0f) + 13.0f * capScale + 1.0f : showText ? (float) getHeight() - 13.0f * capScale - 1.0f : (float) getHeight() * 0.5f;
    return { l, cy - 2.0f, (float) getWidth() - l - rr, 4.0f };
}
// ---- its motor ----
double Fader::drawnAt() const { return isDriving() ? motor.at() : const_cast<Fader*> (this)->valueToProportionOfLength (getValue()); }
double Fader::drawnValue() const { return isDriving() ? getNormalisableRange().snapToLegalValue (const_cast<Fader*> (this)->proportionOfLengthToValue (motor.at())) : getValue(); }
juce::Rectangle<float> Fader::valueArea() const { const auto t = track(); const float z = valueSize > 0.0f ? valueSize : textSize; if (lines.value > 0.0f) return onLine (juce::Rectangle<float> (juce::jmax (t.getWidth(), 90.0f), 10.0f).withCentre (t.getCentre()), body (z, true), lines.value); return juce::Rectangle<float> (juce::jmax (t.getWidth(), 90.0f), z * 1.15f).withCentre ({ t.getCentreX(), t.getCentreY() + 13.0f * capScale + z * 0.575f }); }
void Fader::firstLook() { seen = false; motor.stop(); }
void Fader::valueChanged() { if (! going) motor.stop(); }      // (the hand, or something the hand is on: it follows)
void Fader::sendFrom (double was)
{
    const double to = valueToProportionOfLength (getValue()); if (isDriving() && std::abs (to - goal) < 1.0e-4) return;   // on its way there already
    const auto& mouse = juce::Desktop::getInstance().getMainMouseSource(); const bool led = mouse.isDragging() && mouse.hasMouseMovedSignificantlySincePressed();   // (something else that moves it is being dragged)
    if (seen && isShowing() && ! led && std::abs (to - was) > 0.001) { goal = to; motor.send (was, to); } else motor.stop();
    repaint(); if (onDrive) onDrive();
}
void Fader::place (double v, double from)
{
    if (isMouseButtonDown() || heldForTests) return;           // in the hand
    const double was = from >= 0.0 && ! isDriving() ? from : drawnAt(); setValue (v, juce::dontSendNotification); sendFrom (was);
}
void Fader::go (double v)
{
    const double was = drawnAt(); const juce::Component::SafePointer<Fader> safe (this); going = true; setValue (v, juce::sendNotificationSync); if (safe == nullptr) return; going = false; sendFrom (was);
}
void Fader::drive()
{
    if (! motor.wasSent()) return; if (! motor.isDriving()) motor.stop(); repaint(); if (onDrive) onDrive();
}
void Fader::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { motor.stop(); juce::Slider::mouseWheelMove (e, w); }
void Fader::paint (juce::Graphics& g)
{
    seen = true; if (words && lines.name > 0.0f)   // V20 (16:49): the name left, its number right, on one line
    {
        const float hv = hover.shaped(); const auto W = paper(), c = isEnabled() ? colour : dim(); const auto r = getLocalBounds().toFloat(); const auto f = body (textSize), fv = body (valueSize, true); g.setFont (f); g.setColour (W.withAlpha (0.66f + 0.3f * hv)); g.drawText (getName(), onLine (r, f, lines.name), juce::Justification::centredLeft, false);
        if (typing == nullptr) { g.setFont (fv); g.setColour (W.withAlpha (0.92f).interpolatedWith (c.brighter (0.4f), hv)); g.drawText (format ? format (drawnValue()) : juce::String (drawnValue(), 2), onLine (r, fv, lines.name), juce::Justification::centredRight, false); } return;
    }
    if (words)
    {
        const float hv = hover.shaped(); const auto W = paper(), c = isEnabled() ? colour : dim(); g.setFont (body (textSize)); g.setColour (W.withAlpha (0.66f + 0.3f * hv)); g.drawText (getName(), 0, 0, getWidth(), juce::roundToInt (textSize * 1.2f), juce::Justification::centredLeft, false);
        if (typing == nullptr) { g.setFont (body (valueSize, true)); g.setColour (W.withAlpha (0.92f).interpolatedWith (c.brighter (0.4f), hv)); g.drawText (format ? format (drawnValue()) : juce::String (drawnValue(), 2), 0, juce::roundToInt (textSize * 1.2f), getWidth(), juce::roundToInt (valueSize * 1.2f), juce::Justification::centredLeft, false); } return;
    }
    const auto t = track();
    const float v = (float) drawnAt(), cy = t.getCentreY(), hv = hover.shaped();
    const auto W = paper(), col = isEnabled() ? colour : dim();
    const bool two = ! from.isTransparent(); drawFaderLine (g, t, v, two ? from : col, two ? to : col, two, hv, capScale);
    if (middleMark) { const float m = faderLook().cap * capScale * 0.55f; g.setColour (paper().withAlpha (0.35f)); g.fillRect (t.getCentreX() - 0.5f, cy + m, 1.0f, 3.5f); }
    drawFaderCap (g, { t.getX() + t.getWidth() * v, cy }, col, capScale, hv);
    g.setFont (body (10.5f, true));
    if (leftEnd.isNotEmpty()) { g.setColour (leftColour); g.drawText (leftEnd, juce::Rectangle<float> (0.0f, cy - 7.0f, t.getX() - 7.0f + 3.0f, 14.0f), juce::Justification::centredLeft, false); }
    if (rightEnd.isNotEmpty()) { g.setColour (rightColour); g.drawText (rightEnd, juce::Rectangle<float> (t.getRight() + 7.0f, cy - 7.0f, (float) getWidth() - t.getRight() - 6.0f, 14.0f), juce::Justification::centredLeft, false); }
    const float vz = valueSize > 0.0f ? valueSize : textSize; const auto number = format ? format (drawnValue()) : juce::String (drawnValue(), 2); const auto ink = W.withAlpha (0.85f).interpolatedWith (middleMark ? W : col.brighter (0.4f), hv);
    if (under && typing == nullptr) { g.setFont (body (vz, true)); g.setColour (ink); g.drawText (number, valueArea(), juce::Justification::centred, false); }
    if (! showText) return;
    if (together)
    {
        const auto f = body (textSize), fv = body (vz, true); const float w1 = juce::GlyphArrangement::getStringWidth (f, lookText (getName())), w2 = juce::GlyphArrangement::getStringWidth (fv, number), x = t.getCentreX() - 0.5f * (w1 + 14.0f + w2); g.setFont (f); g.setColour (W.withAlpha (0.66f + 0.32f * hv)); g.drawText (lookText (getName()), onLine ({ x, 0, w1 + 4.0f, 10 }, f, lines.name), juce::Justification::centredLeft, false);
        if (typing == nullptr) { g.setFont (fv); g.setColour (W.withAlpha (0.92f).interpolatedWith (col.brighter (0.4f), hv)); g.drawText (number, onLine ({ x + w1 + 14.0f, 0, w2 + 4.0f, 10 }, fv, lines.name), juce::Justification::centredLeft, false); } return;
    }
    const float l = leftEnd.isNotEmpty() ? t.getX() : 0.0f, rr = rightEnd.isNotEmpty() ? t.getRight() : (float) getWidth();
    const float th = textSize * (centred ? 1.1f : 1.25f); auto line = juce::Rectangle<float> (l, juce::jmax (0.0f, cy - 13.0f * capScale - th), rr - l, th); if (lines.name > 0.0f) line = onLine (line, body (textSize), lines.name); if (centred) line = line.withSizeKeepingCentre ((float) getWidth(), th).withCentre ({ t.getCentreX(), line.getCentreY() }); if (centred) line = line.withSizeKeepingCentre (line.getWidth(), textSize * 1.5f);
    g.setFont (body (textSize)); g.setColour (W.withAlpha (0.66f + 0.32f * hv));
    g.drawText (lookText (getName()), line, centred ? juce::Justification::centred : juce::Justification::centredLeft, false);
    if (typing != nullptr || under) return; g.setFont (body (vz, valueSize > 0.0f));
    g.setColour (W.withAlpha (0.8f).interpolatedWith (middleMark ? W : col.brighter (0.4f), hv));
    g.drawText (number, lines.name > 0.0f ? onLine (line, body (vz, valueSize > 0.0f), lines.name) : line, juce::Justification::centredRight, false);
}
void Fader::mouseEnter (const juce::MouseEvent& e) { juce::Slider::mouseEnter (e); hover.to (isEnabled() ? 1.0f : 0.0f); }
void Fader::mouseExit (const juce::MouseEvent& e) { juce::Slider::mouseExit (e); if (! isMouseButtonDown()) hover.to (0.0f); }
void Fader::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { startTyping(); return; }
    if (! isEnabled()) return;
    // on the cap: it is held where it was taken (on its way somewhere: right there); on the track: it comes to the pointer
    const auto t = track(); const bool moving = isDriving(); const double now = drawnAt(); motor.stop();
    const float cap = t.getX() + t.getWidth() * (float) now;
    startedDragging();
    if (onDragStart) onDragStart();
    if (! words && std::abs (e.position.x - cap) > (faderLook().cap + 1.0f) * capScale) setValue (proportionOfLengthToValue (juce::jlimit (0.0, 1.0, (double) ((e.position.x - t.getX()) / t.getWidth()))), juce::sendNotificationSync);
    else if (moving) { setValue (proportionOfLengthToValue (now), juce::sendNotificationSync); repaint(); }
    downValue = valueToProportionOfLength (getValue());
}
void Fader::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || ! isEnabled()) return;
    const float fine = e.mods.isShiftDown() || e.mods.isCommandDown() ? 0.15f : 1.0f;
    setValue (proportionOfLengthToValue (juce::jlimit (0.0, 1.0, downValue + (double) ((words ? (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) : (float) e.getDistanceFromDragStartX()) * fine / (words ? 190.0f : track().getWidth())))), juce::sendNotificationSync);
}
void Fader::mouseUp (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) { stoppedDragging(); if (onDragEnd) onDragEnd(); }
    if (! isMouseOver()) hover.to (0.0f);
}
void Fader::mouseDoubleClick (const juce::MouseEvent&) { if (onReset) onReset(); else go (defaultValue); }
void Fader::startTyping()
{
    typing = std::make_unique<juce::TextEditor>();
    auto digits = (format ? format (getValue()) : juce::String (getValue(), 2)).retainCharacters ("0123456789.,-+");
    typing->setText (digits.isEmpty() ? juce::String (getValue(), 1) : digits, false);
    typing->setFont (body (12.0f, true));
    typing->setJustification (juce::Justification::centred); if (night()) typeLook (*typing, colour);
    typing->onReturnKey = [this] { finishTyping (true); };
    typing->onEscapeKey = [this] { finishTyping (false); };
    typing->onFocusLost = [this] { finishTyping (true); };
    addAndMakeVisible (*typing);
    const auto t = track();
    if (under) typing->setBounds (valueArea().withSizeKeepingCentre (72.0f, 22.0f).toNearestInt()); else typing->setBounds (juce::Rectangle<int> (64, 20).withCentre ({ juce::roundToInt (showText ? juce::jmin (t.getRight(), (float) getWidth()) - 32.0f : t.getCentreX()), showText ? 10 : getHeight() / 2 }));
    if (words) { typing->setJustification (juce::Justification::centredLeft); typing->setBounds (0, night() ? 9 : 11, juce::jmin (getWidth(), night() ? 74 : 66), night() ? 22 : 19); }
    typing->selectAll();
    typing->grabKeyboardFocus();
    repaint();
}
void Fader::finishTyping (bool apply)
{
    if (typing == nullptr) return;
    const auto txt = typing->getText().trim();
    auto old = std::move (typing);
    old->onFocusLost = nullptr;
    if (apply && txt.isNotEmpty() && txt.containsAnyOf ("0123456789"))
    {
        double v = txt.replaceCharacter (',', '.').retainCharacters ("0123456789.-").getDoubleValue();
        if (middleMark) v = juce::jlimit (-1.0, 1.0, 1.0 - v / 50.0);                    // Balance is typed as A's share ("70" = 70 / 30)
        else if (getMaximum() <= 1.0 && getMinimum() >= 0.0) v *= 0.01;                  // a share is typed in percent
        go (v);
    }
    juce::MessageManager::callAsync ([e = std::shared_ptr<juce::TextEditor> (std::move (old))] {});
    repaint();
}

// ---- MarqueeLabel ----
double MarqueeLabel::now() const { return nowSeconds() + clockOffset; }
float MarqueeLabel::overflow() const { return juce::jmax (0.0f, juce::GlyphArrangement::getStringWidth (font, text) - ((float) getWidth() - lead)); }
void MarqueeLabel::setText (const juce::String& t)
{
    if (t == text) return;
    text = t; offset = 0.0f; hoverAt = leaveAt = -1.0;
    stopTimer(); repaint();
}
void MarqueeLabel::setHovered (bool h)
{
    if (h == (hoverAt >= 0.0)) return;
    if (h) { hoverAt = now(); leaveAt = -1.0; }
    else { hoverAt = -1.0; leaveAt = now(); leaveFrom = offset; }
    if (overflow() > 0.0f) startTimerHz (60);
}
void MarqueeLabel::timerCallback()
{
    const float over = overflow();
    const double speed = 40.0, slide = over / speed;
    if (hoverAt >= 0.0)
    {
        // wait 0.5 s, slide to the end at 40 px/s, hold 1.2 s, slide back, hold, again
        const double u = now() - hoverAt - 0.5;
        if (u <= 0.0) offset = 0.0f;
        else
        {
            const double cyc = slide * 2.0 + 2.4, k = std::fmod (u, cyc);
            offset = (float) (k < slide ? k * speed : (k < slide + 1.2 ? over : (k < slide * 2.0 + 1.2 ? over - (k - slide - 1.2) * speed : 0.0)));
        }
    }
    else if (leaveAt >= 0.0)
    {
        const double u = juce::jlimit (0.0, 1.0, (now() - leaveAt) / 0.6);
        offset = leaveFrom * (float) (1.0 - u * u * (3.0 - 2.0 * u));
        if (u >= 1.0) { offset = 0.0f; leaveAt = -1.0; stopTimer(); }
    }
    else stopTimer();
    repaint();
}
void MarqueeLabel::paint (juce::Graphics& g)
{
    const float over = overflow(), w = (float) getWidth(), h = (float) getHeight();
    g.setFont (font);
    g.setColour (colour);
    auto put = [&] (juce::Rectangle<float> at, juce::Justification j) { if (night()) drawLitWordAt (g, at, text, font, j, colour, colour, glow > 0.0f ? wordSide (*this, at.getCentreX()) : 1, glow, glowSince, 99.0); else g.drawText (text, at, j, false); };   // (V15: as letters drawn by hand, as fine as Prev, Next and Swap)
    if (over <= 0.0f) { put (getLocalBounds().toFloat().withTrimmedLeft (lead), fitJustification); return; }
    const float tw = juce::GlyphArrangement::getStringWidth (font, text);
    put (juce::Rectangle<float> (lead - offset, 0.0f, tw + 4.0f, h), juce::Justification::centredLeft);
    // the fades: on the right while more is hidden there, on the left once it has moved (the page is flat black under it)
    const float fw = juce::jmin (34.0f, w * 0.25f);
    const auto bg = page();
    if (offset < over - 0.5f) { juce::ColourGradient fr (bg.withAlpha (0.0f), w - fw, 0.0f, bg, w, 0.0f, false); g.setGradientFill (fr); g.fillRect (w - fw, 0.0f, fw + 1.0f, h); }
    if (offset > 0.5f)        { juce::ColourGradient fl (bg, 0.0f, 0.0f, bg.withAlpha (0.0f), fw, 0.0f, false); g.setGradientFill (fl); g.fillRect (-1.0f, 0.0f, fw + 1.0f, h); }
}

bool tooLong (const juce::String& s, const juce::Font& f, float room) { return juce::GlyphArrangement::getStringWidth (f, s) > room + 0.5f; }
float slidOutForTests (float over, double since)
{
    if (since <= 0 || over <= 0) return 0.0f; const double way = juce::jmax (0.7, over / 38.0), wait = 1.1, all = 2 * (way + wait); double t = std::fmod (since, all); auto ease = [] (double x) { x = juce::jlimit (0.0, 1.0, x); return x - std::sin (juce::MathConstants<double>::twoPi * x) / juce::MathConstants<double>::twoPi * 0.55; };
    return over * (float) (t < wait ? 0.0 : t < wait + way ? ease ((t - wait) / way) : t < 2 * wait + way ? 1.0 : 1.0 - ease ((t - 2 * wait - way) / way));
}
void drawSlidingName (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, const juce::Font& f, juce::Colour c, juce::Colour behind, double since, juce::Justification fits)
{
    if (c.getAlpha() < 2 || r.getWidth() < 4) return; g.setFont (f); g.setColour (c); if (! tooLong (s, f, r.getWidth())) { g.drawText (s, r, fits, false); return; }
    const float over = juce::GlyphArrangement::getStringWidth (f, s) - r.getWidth(), off = slidOutForTests (over, since), fade = juce::jmin (26.0f, r.getWidth() * 0.22f); juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (r.getSmallestIntegerContainer()); g.drawText (s, r.withWidth (r.getWidth() + over + 6.0f).translated (-off, 0.0f), juce::Justification::centredLeft, false);
    auto edge = [&] (float x0, float x1, float much) { if (much < 0.02f) return; juce::ColourGradient q (behind.withMultipliedAlpha (much), x0, 0, behind.withAlpha (0.0f), x1, 0, false); g.setGradientFill (q); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (x0, x1) - 1.0f, r.getY(), juce::jmax (x0, x1) + 1.0f, r.getBottom())); }; edge (r.getRight(), r.getRight() - fade, juce::jlimit (0.0f, 1.0f, (over - off) / 8.0f)); edge (r.getX(), r.getX() + fade, juce::jlimit (0.0f, 1.0f, off / 8.0f));
}

// ---- NightPresetBar ----
NightPresetBar::NightPresetBar() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
int NightPresetBar::side (juce::Point<int> p) const { return p.x < 58 ? -1 : p.x > getWidth() - 58 ? 1 : 0; }
void NightPresetBar::mouseMove (const juce::MouseEvent& e)
{
    const int s = side (e.getPosition());
    if (s != hoverSide) { hoverSide = s; hoverStart = nowSeconds(); startTimerHz (60); }
}
void NightPresetBar::mouseExit (const juce::MouseEvent&) { hoverSide = 0; startTimerHz (60); }
void NightPresetBar::mouseUp (const juce::MouseEvent& e)
{
    if (! getLocalBounds().contains (e.getPosition())) return;
    const int s = side (e.getPosition());
    if (s != 0) { (s < 0 ? clickL : clickR) = nowSeconds(); startTimerHz (60); if (onStep) onStep (s); }
    else if (onName) onName();
}
void NightPresetBar::show (const juce::String& n, int i)
{
    if (n == name) { if (i != index) { index = i; dot = (float) i; repaint(); } return; }
    const double now = nowSeconds(); way = clickL > 0.0 && now - clickL < 0.6 && clickL > clickR ? -1 : 1; oldName = name; name = n; index = i; nameSince = now + 0.45; if (isShowing()) { changed = now; startTimerHz (60); } else dot = (float) i; repaint();
}
void NightPresetBar::timerCallback()
{
    auto toward = [] (float& v, float target) { v += (target - v) * 0.17f; if (std::abs (v - target) < 0.01f) v = target; };
    toward (hovL, hoverSide == -1 ? 1.0f : 0.0f);
    toward (hovR, hoverSide == 1 ? 1.0f : 0.0f);
    dot += ((float) index - dot) * 0.18f; const bool rest = std::abs (dot - (float) index) < 0.01f; if (rest) dot = (float) index; repaint();
    const double now = nowSeconds(); if (isShowing() && tooLong (name, body (20.0f, true), namePlace().getWidth())) return; if (rest && now - changed > 0.6 && hoverSide == 0 && hovL <= 0.0f && hovR <= 0.0f && now - clickL > 1.8 && now - clickR > 1.8) stopTimer();
}
void NightPresetBar::paint (juce::Graphics& g)
{
    auto bar = getLocalBounds().toFloat();
    const double now = nowSeconds(), t = juce::jmax (0.0, now - hoverStart); const auto c = bar.getCentre().translated (0.0f, -2.0f);
    const auto wf = body (18.0f, true); const float off = bar.getWidth() * 0.5f - 31.0f, line = bar.getCentreY() + 5.4f - 18.0f * 0.36f - c.y;   // V20 (16:49): larger, on the line of the tabs' words
    nightui::drawStepWord (g, c.translated (-off, line), "Prev", wf, -1, hovL, t, clickL < 0.0 ? -1.0 : now - clickL); nightui::drawStepWord (g, c.translated (off, line), "Next", wf, 1, hovR, t, clickR < 0.0 ? -1.0 : now - clickR);
    g.setFont (body (20.0f, true)); const auto nb = namePlace(); const float u = (float) (now - changed); auto ramp = [] (float x) { x = juce::jlimit (0.0f, 1.0f, x); return x * x * (3.0f - 2.0f * x); };
    if (u < 0.45f)
    {
        juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (nb.toNearestInt()); const float r = 1.0f - juce::jlimit (0.0f, 1.0f, u / 0.42f), e = 1.0f - r * r * r;
        drawSlidingName (g, oldName, nb.translated ((float) -way * 34.0f * e, 0.0f), body (20.0f, true), text().withMultipliedAlpha (1.0f - ramp (u / 0.15f)), page(), -1, juce::Justification::centred);
        drawSlidingName (g, name, nb.translated ((float) way * 34.0f * (1.0f - e), 0.0f), body (20.0f, true), text().withMultipliedAlpha (ramp ((u - 0.13f) / 0.2f)), page(), -1, juce::Justification::centred);
    }
    else { drawSlidingName (g, name, nb, body (20.0f, true), text(), page(), now - nameSince, juce::Justification::centred); if (! isTimerRunning() && tooLong (name, body (20.0f, true), nb.getWidth())) startTimerHz (60); }
    nightui::drawPresetDots (g, bar, count, dot);
}
}
