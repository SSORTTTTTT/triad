#include "Ui.h"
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
}
juce::Font heading (float h) { return juce::Font (juce::FontOptions (boldFace()).withHeight (h).withHorizontalScale (0.86f)); }
juce::Font body (float h, bool medium) { return juce::Font (juce::FontOptions (medium ? mediumFace() : regularFace()).withHeight (h)); }
juce::Font mono (float h, bool bold) { return juce::Font (juce::FontOptions (bold ? monoBold() : monoFace()).withHeight (h)); }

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
        { "Sound Blend", { juce::Colour (0xff9bd85c), juce::Colour (0xff67c6b8), juce::Colour (0xffe8b15c) } },
        { "Neon",        { juce::Colour (0xff7ff05a), juce::Colour (0xff5ab8f0), juce::Colour (0xfff05ad0) } },
        { "Ice",         { juce::Colour (0xffa8e6f0), juce::Colour (0xff6aa8e8), juce::Colour (0xffe7eae5) } },
        { "Ember",       { juce::Colour (0xfff0c35a), juce::Colour (0xffe8836a), juce::Colour (0xffe85a5a) } } };
    return list;
}
}
SoundColours& soundColours()
{
    static SoundColours c = coloursFromText (prefs().getValue ("colours"), builtIn()[0].second);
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
    prefs().removeValue ("colourPreset:" + name);
    prefs().saveIfNeeded();
    return true;
}

juce::Colour page()    { return triad::ui::currentPalette.panel; }
juce::Colour card()    { return triad::ui::currentPalette.background; }
juce::Colour control() { return triad::ui::currentPalette.controls; }
juce::Colour field()   { return triad::ui::currentPalette.grid; }
juce::Colour line()    { return triad::ui::currentPalette.separator; }
juce::Colour text()    { return triad::ui::currentPalette.text; }
juce::Colour dim()     { return triad::ui::currentPalette.dimText; }
juce::Colour ink()     { return triad::ui::inkColour; }
juce::Colour bandColour (int band) { return triad::ui::bandColour (band); }
juce::String formatHz (double hz) { return triad::ui::formatHz ((float) hz); }

void drawCard (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour stripe, bool strong)
{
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
    auto r = getLocalBounds().toFloat();
    g.setColour (dim());
    g.setFont (mono (10.5f));
    g.drawText (getName(), r.removeFromTop (13.0f), juce::Justification::centred);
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
}
void ArcKnob::mouseDoubleClick (const juce::MouseEvent&) { if (onReset) onReset(); else setValue (defaultValue, juce::sendNotificationSync); }

// ---- FlatButton -------------------------------------------------------------------------------------------------------------
FlatButton::FlatButton (const juce::String& t, juce::Colour c) : juce::Button (t), litColour (c)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}
void FlatButton::paintButton (juce::Graphics& g, bool over, bool down)
{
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

// ---- Segmented ----------------------------------------------------------------------------------------------------------------
Segmented::Segmented (juce::StringArray o, juce::Colour c) : colour (c), options (std::move (o)) {}
void Segmented::paint (juce::Graphics& g)
{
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
    const float w = (float) getWidth() / (float) juce::jmax (1, options.size());
    setSelected (juce::jlimit (0, options.size() - 1, (int) ((float) e.x / w)), true);
}
void Segmented::setSelected (int s, bool notify)
{
    if (s == selected) return;
    selected = s;
    repaint();
    if (notify && onChange) onChange (s);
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
WaveView::WaveView() { setMouseCursor (juce::MouseCursor::NormalCursor); }
void WaveView::setAudio (const juce::AudioBuffer<float>* a, double sr)
{
    const bool changed = a != audio || (a != nullptr && audio != nullptr && a->getNumSamples() != audio->getNumSamples());
    audio = a;
    rate = sr;
    if (changed) showAll();
    repaint();
}
float WaveView::sampleAt (int i) const
{
    if (audio == nullptr || i < 0 || i >= audio->getNumSamples()) return 0.0f;
    float s = 0;
    for (int ch = 0; ch < audio->getNumChannels(); ++ch) s += audio->getSample (ch, i);
    return s / (float) juce::jmax (1, audio->getNumChannels());
}
void WaveView::showAll()
{
    viewStart = 0;
    viewEnd = audio != nullptr ? juce::jmax (64, audio->getNumSamples()) : 1;
    repaint();
}
void WaveView::setView (double s, double e)
{
    const double total = audio != nullptr ? (double) audio->getNumSamples() : 1.0;
    double span = juce::jlimit (16.0, juce::jmax (16.0, total), e - s);
    s = juce::jlimit (0.0, juce::jmax (0.0, total - span), s);
    viewStart = s;
    viewEnd = s + span;
    repaint();
}
void WaveView::zoomAround (double centre, double factor)
{
    const double span = (viewEnd - viewStart) * factor;
    const double t = (centre - viewStart) / juce::jmax (1.0, viewEnd - viewStart);
    setView (centre - span * t, centre - span * t + span);
}
juce::String WaveView::zoomText() const
{
    if (audio == nullptr) return "1x";
    const double z = audio->getNumSamples() / juce::jmax (1.0, viewEnd - viewStart);
    if (z < 10) return juce::String (z, 1).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + "x";
    return juce::String (juce::roundToInt (z)) + "x";
}
double WaveView::xToSample (float x) const { return viewStart + (viewEnd - viewStart) * (double) x / juce::jmax (1, getWidth()); }
float WaveView::sampleToX (double s) const { return (float) ((s - viewStart) / juce::jmax (1.0e-9, viewEnd - viewStart) * getWidth()); }
int WaveView::markerAt (float x) const
{
    for (int i = (int) markers.size() - 1; i >= 0; --i)
        if (markers[(size_t) i].draggable && std::abs (sampleToX (markers[(size_t) i].pos) - x) < 7.0f) return i;
    return -1;
}

void WaveView::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const float mid = r.getCentreY(), half = r.getHeight() * 0.46f;
    for (const auto& s : shades)
    {
        const float x0 = juce::jmax (0.0f, sampleToX (s.from)), x1 = juce::jmin (r.getWidth(), sampleToX (s.to));
        if (x1 > x0) { g.setColour (s.colour); g.fillRect (x0, 0.0f, x1 - x0, r.getHeight()); }
    }
    g.setColour (line());
    g.drawHorizontalLine ((int) mid, 0.0f, r.getWidth());
    if (audio != nullptr && audio->getNumSamples() > 0)
    {
        const double spp = (viewEnd - viewStart) / juce::jmax (1.0f, r.getWidth());
        const auto after = colourAfter.isTransparent() ? colour : colourAfter;
        if (spp >= 1.0)
        {
            juce::Path pa, pb;
            for (int x = 0; x < (int) r.getWidth(); ++x)
            {
                const int s0 = (int) xToSample ((float) x), s1 = juce::jmax (s0 + 1, (int) xToSample ((float) x + 1.0f));
                float lo = 0, hi = 0;
                for (int i = s0; i < s1; i += juce::jmax (1, (s1 - s0) / 64))
                {
                    const float v = sampleAt (i);
                    lo = juce::jmin (lo, v); hi = juce::jmax (hi, v);
                }
                auto& p = (split >= 0 && s0 >= split) ? pb : pa;
                p.addRectangle ((float) x, mid - hi * half, 1.0f, juce::jmax (1.0f, (hi - lo) * half));
            }
            g.setColour (colour);
            g.fillPath (pa);
            g.setColour (after);
            g.fillPath (pb);
        }
        else
        {
            // close up: the samples themselves, joined; dots on each sample when very close
            const int s0 = juce::jmax (0, (int) viewStart - 1), s1 = juce::jmin (audio->getNumSamples() - 1, (int) viewEnd + 1);
            juce::Path pa, pb;
            bool startedA = false, startedB = false;
            for (int i = s0; i <= s1; ++i)
            {
                const auto pt = juce::Point<float> (sampleToX (i), mid - sampleAt (i) * half);
                const bool isB = split >= 0 && i >= split;
                auto& p = isB ? pb : pa;
                bool& st = isB ? startedB : startedA;
                if (! st) { p.startNewSubPath (pt); st = true; } else p.lineTo (pt);
                if (isB && ! startedA) {}
            }
            g.setColour (colour);
            g.strokePath (pa, juce::PathStrokeType (1.8f));
            g.setColour (after);
            g.strokePath (pb, juce::PathStrokeType (1.8f));
            if (spp < 0.25)
                for (int i = s0; i <= s1; ++i)
                {
                    g.setColour (split >= 0 && i >= split ? after : colour);
                    g.fillEllipse (sampleToX (i) - 2.5f, mid - sampleAt (i) * half - 2.5f, 5.0f, 5.0f);
                }
        }
        // zero crossings: ticks along the bottom once close enough to see them
        if (spp < 40.0)
        {
            g.setColour (dim().withAlpha (0.8f));
            const int s0 = juce::jmax (0, (int) viewStart), s1 = juce::jmin (audio->getNumSamples() - 1, (int) viewEnd);
            for (int i = s0; i < s1; ++i)
            {
                const float a = sampleAt (i), b = sampleAt (i + 1);
                if ((a <= 0.0f && b > 0.0f) || (a >= 0.0f && b < 0.0f))
                {
                    const float x = sampleToX (i + std::abs (a) / juce::jmax (1.0e-9f, std::abs (a) + std::abs (b)));
                    g.drawLine (x, r.getBottom() - 7.0f, x, r.getBottom() - 1.0f, 1.2f);
                }
            }
        }
    }
    // fades (dashed)
    for (const auto& f : fades)
    {
        juce::Path p;
        for (int k = 0; k <= 24; ++k)
        {
            const double t = k / 24.0;
            const float x = sampleToX (f.from + (f.to - f.from) * t);
            const float gain = (float) (f.out ? 0.5 * (1 + std::cos (juce::MathConstants<double>::pi * t)) : 0.5 * (1 - std::cos (juce::MathConstants<double>::pi * t)));
            const float y = r.getBottom() - 4.0f - gain * (r.getHeight() - 8.0f);
            if (k == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        juce::Path d;
        const float dash[] { 4.0f, 3.0f };
        juce::PathStrokeType (1.3f).createDashedStroke (d, p, dash, 2);
        g.setColour (text().withAlpha (0.8f));
        g.fillPath (d);
    }
    for (const auto& m : markers)
    {
        const float x = sampleToX (m.pos);
        if (x < -10 || x > r.getWidth() + 10) continue;
        g.setColour (m.colour);
        g.fillRect (x - 1.0f, 0.0f, 2.5f, r.getHeight());
        if (m.draggable) g.fillRoundedRectangle (x - 6.0f, mid - 10.0f, 12.0f, 20.0f, 3.0f);
        if (m.label.isNotEmpty())
        {
            g.setFont (mono (10.5f, true));
            const float w = (float) juce::GlyphArrangement::getStringWidthInt (mono (10.5f, true), m.label) + 10.0f;
            auto box = juce::Rectangle<float> (juce::jlimit (0.0f, r.getWidth() - w, x - w * 0.5f), 2.0f, w, 15.0f);
            g.setColour (m.colour);
            g.fillRoundedRectangle (box, 3.0f);
            g.setColour (ink());
            g.drawText (m.label, box, juce::Justification::centred);
        }
    }
    if (playhead >= 0)
    {
        g.setColour (text());
        g.fillRect (sampleToX (playhead) - 0.5f, 0.0f, 1.5f, r.getHeight());
    }
    if (showRuler && audio != nullptr)
    {
        g.setFont (mono (10.0f));
        g.setColour (dim());
        const double spanMs = (viewEnd - viewStart) / rate * 1000.0;
        double step = 0.01;
        for (double s : { 0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 20.0, 50.0, 100.0, 200.0, 500.0 })
            if (spanMs / s <= 8.0) { step = s; break; } else step = s;
        const double startMs = std::ceil (viewStart / rate * 1000.0 / step) * step;
        for (double ms = startMs; ms < viewEnd / rate * 1000.0; ms += step)
        {
            const float x = sampleToX (ms * rate / 1000.0);
            g.drawText ((step < 1 ? juce::String (ms, 2) : juce::String (juce::roundToInt (ms))) + " ms", (int) x + 3, (int) r.getBottom() - 24, 70, 12, juce::Justification::left);
        }
    }
}

void WaveView::mouseDown (const juce::MouseEvent& e)
{
    dragging = markerAt ((float) e.x);
    panAnchor = e.x;
    panStart = viewStart;
}
void WaveView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging >= 0 && audio != nullptr)
    {
        double s = juce::jlimit (0.0, (double) audio->getNumSamples() - 1, xToSample ((float) e.x));
        if (snapToZero && ! e.mods.isAltDown())
        {
            // nearest zero crossing (hold Alt / Option to place it freely)
            const int c = (int) s, radius = (int) juce::jmax (4.0, (viewEnd - viewStart) / juce::jmax (1, getWidth()) * 20.0);
            for (int d = 0; d < radius; ++d)
            {
                bool found = false;
                for (int i : { c - d, c + d })
                {
                    const float a = sampleAt (i), b = sampleAt (i + 1);
                    if ((a <= 0.0f && b > 0.0f) || (a >= 0.0f && b < 0.0f)) { s = std::abs (a) <= std::abs (b) ? i : i + 1; found = true; break; }
                }
                if (found) break;
            }
        }
        markers[(size_t) dragging].pos = s;
        repaint();
        if (onMarkerMoved) onMarkerMoved (dragging, s);
        return;
    }
    const double perPixel = (viewEnd - viewStart) / juce::jmax (1, getWidth());
    setView (panStart - (e.x - panAnchor) * perPixel, panStart - (e.x - panAnchor) * perPixel + (viewEnd - viewStart));
}
void WaveView::mouseUp (const juce::MouseEvent&) { dragging = -1; }
void WaveView::mouseMove (const juce::MouseEvent& e)
{
    setMouseCursor (markerAt ((float) e.x) >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor);
}
void WaveView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaX) > std::abs (w.deltaY) || e.mods.isShiftDown())
    {
        const double span = viewEnd - viewStart;
        const double move = -(std::abs (w.deltaX) > 0 ? w.deltaX : w.deltaY) * span * 0.5;
        setView (viewStart + move, viewStart + move + span);
        return;
    }
    zoomAround (xToSample ((float) e.x), w.deltaY > 0 ? 0.8 : 1.25);
}
void WaveView::mouseMagnify (const juce::MouseEvent& e, float scale) { zoomAround (xToSample ((float) e.x), 1.0 / juce::jmax (0.1f, scale)); }
void WaveView::mouseDoubleClick (const juce::MouseEvent&) { if (onDoubleClick) onDoubleClick(); else showAll(); }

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
}
