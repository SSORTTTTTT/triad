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

// ---- PolarityButton -----------------------------------------------------------------------------------------------------------
void PolarityButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    juce::Colour fill = flipped ? litColour.withAlpha (0.16f).overlaidWith (card().withAlpha (0.0f)) : control();
    if (over) fill = fill.brighter (0.08f);
    if (down) fill = fill.darker (0.1f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (flipped ? litColour.withAlpha (0.8f) : line());
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    // the wave (one cycle), upside down when flipped
    auto icon = r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 16.0f, r.getHeight() * 1.2f), r.getHeight() * 0.5f);
    auto waveBox = icon.removeFromLeft (icon.getWidth() * 0.64f);
    icon.removeFromLeft (icon.getWidth() * 0.12f);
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
    g.strokePath (w, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // the up / down arrow
    const float ax = icon.getCentreX(), top = icon.getY(), bot = icon.getBottom(), hw = icon.getWidth() * 0.45f;
    juce::Path a;
    a.startNewSubPath (ax, top); a.lineTo (ax, bot);
    a.startNewSubPath (ax - hw, top + hw); a.lineTo (ax, top); a.lineTo (ax + hw, top + hw);
    a.startNewSubPath (ax - hw, bot - hw); a.lineTo (ax, bot); a.lineTo (ax + hw, bot - hw);
    g.setColour (flipped ? litColour : dim());
    g.strokePath (a, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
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

// ---- MixBar ---------------------------------------------------------------------------------------------------------------------
MixBar::MixBar() { setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); }
void MixBar::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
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

// The small bar of edit buttons that floats over a selection.
struct WaveView::EditBar final : public juce::Component
{
    explicit EditBar (WaveView& o) : owner (o)
    {
        const std::pair<const char*, int> items[] { { "Cut", cut }, { "Copy", copy }, { "Paste", paste }, { "Duplicate", duplicate },
                                                    { "Delete", remove }, { "Silence", silence }, { "Fade in", fadeIn }, { "Fade out", fadeOut } };
        const char* tips[] { "Cut  (Cmd+X)", "Copy  (Cmd+C)", "Paste over the selection  (Cmd+V)", "Duplicate: a copy right after it  (Cmd+D)",
                             "Delete  (Backspace)", "Silence", "Fade in across the selection", "Fade out across the selection" };
        int k = 0;
        for (auto& it : items)
        {
            auto b = std::make_unique<FlatButton> (it.first);
            b->textSize = 11.0f;
            b->setTooltip (tips[k++]);
            const int cmd = it.second;
            b->onClick = [this, cmd] { owner.editCommand (cmd); };
            addAndMakeVisible (*b);
            buttons.push_back (std::move (b));
        }
    }
    int idealWidth() const
    {
        int w = 8;
        for (auto& b : buttons) w += juce::GlyphArrangement::getStringWidthInt (mono (11.0f), b->getButtonText()) + 18 + 3;
        return w;
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 7.0f);
        g.setColour (control());
        g.fillRoundedRectangle (r.reduced (0.5f), 7.0f);
        g.setColour (line().brighter (0.15f));
        g.drawRoundedRectangle (r.reduced (0.5f), 7.0f, 1.0f);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (4);
        for (auto& b : buttons)
        {
            b->setBounds (r.removeFromLeft (juce::GlyphArrangement::getStringWidthInt (mono (11.0f), b->getButtonText()) + 18));
            r.removeFromLeft (3);
        }
        if (! buttons.empty()) buttons[2]->setEnabled (owner.canPaste != nullptr && owner.canPaste());
    }
    WaveView& owner;
    std::vector<std::unique_ptr<FlatButton>> buttons;
};

WaveView::WaveView()
{
    setMouseCursor (juce::MouseCursor::IBeamCursor);
    setWantsKeyboardFocus (true);
    editBar = std::make_unique<EditBar> (*this);
    addChildComponent (*editBar);
    setTooltip ("Drag to select  |  scroll or pinch to zoom  |  Option + scroll: taller  |  Cmd + drag or the ruler: move  |  click a line, then arrow keys: next zero crossing  |  right-click for edits");
    vblank = std::make_unique<juce::VBlankAttachment> (this, [this] (double t) { frame (t); });
}
void WaveView::frame (double t)
{
    const double dt = lastFrame > 0 ? juce::jlimit (0.0, 0.1, t - lastFrame) : 1.0 / 60.0;
    lastFrame = t;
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
    return { sampleToX (p.pos), r.getY() + 16.0f + (1.0f - p.level) * (r.getHeight() - 30.0f) };
}
int WaveView::envPointAt (juce::Point<float> pt) const
{
    for (int i = (int) envelope.size() - 1; i >= 0; --i)
        if (envelope[(size_t) i].draggable && envToXY (envelope[(size_t) i]).getDistanceFrom (pt) < 10.0f) return i;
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
    const float mid = r.getCentreY(), half = r.getHeight() * 0.47f * vZoom;
    auto yOf = [&] (float v) { return mid - v * half; };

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

    if (audio != nullptr && ! monoData.empty())
    {
        const int cols = (int) std::ceil (r.getWidth() * scale);
        const double spp = (viewEnd - viewStart) / juce::jmax (1, cols);     // samples per physical pixel
        const auto after = colourAfter.isTransparent() ? colour : colourAfter;
        auto colourAt = [&] (double s) { return (dimFrom >= 0 && s >= dimFrom && ! colourDim.isTransparent()) ? colourDim : ((split >= 0 && s >= split) ? after : colour); };
        const juce::Colour bg = field();
        if (spp > 8.0)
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
            g.setColour (text().withAlpha (0.9f));
            g.fillPath (dia);
        }
    }

    if (showRuler && audio != nullptr)
    {
        auto ruler = getLocalBounds().toFloat().removeFromBottom (18.0f);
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
    const float mid = r.getCentreY(), half = r.getHeight() * 0.47f * vZoom;
    juce::ignoreUnused (half);
    for (const auto& s : shades)
    {
        const float x0 = juce::jmax (0.0f, sampleToX (s.from)), x1 = juce::jmin (r.getWidth(), sampleToX (s.to));
        if (x1 > x0) { g.setColour (s.colour); g.fillRect (x0, r.getY(), x1 - x0, r.getHeight()); }
    }
    // the waveform layer, drawn again only when something it shows has changed
    const juce::String key = juce::String (viewStart, 3) + "|" + juce::String (viewEnd, 3) + "|" + juce::String (getWidth()) + "x" + juce::String (getHeight())
        + "|" + juce::String (scale, 3) + "|" + juce::String (vZoom, 4) + "|" + juce::String ((juce::int64) dataVersion) + "|" + juce::String ((juce::int64) (juce::pointer_sized_int) audio)
        + "|" + juce::String::toHexString ((int) colour.getARGB()) + juce::String::toHexString ((int) colourAfter.getARGB()) + juce::String::toHexString ((int) colourDim.getARGB())
        + "|" + juce::String (split, 1) + "|" + juce::String (dimFrom, 1) + "|" + (showRuler ? "r" : "") + juce::String::toHexString ((int) field().getARGB()) + juce::String::toHexString ((int) line().getARGB());
    if (key != layerKey || layer.isNull())
    {
        const int w = juce::jmax (1, juce::roundToInt (getWidth() * scale)), hh = juce::jmax (1, juce::roundToInt (getHeight() * scale));
        layer = juce::Image (juce::Image::ARGB, w, hh, true);
        juce::Graphics lg (layer);
        lg.addTransform (juce::AffineTransform::scale (scale));
        drawLayer (lg, scale);
        layerKey = key;
    }
    g.setOpacity (1.0f);   // (an image is drawn with the alpha of the last colour set: the shades are faint)
    g.drawImageTransformed (layer, juce::AffineTransform::scale (1.0f / scale));
    juce::ignoreUnused (mid);

    // fades (dashed)
    for (const auto& f : fades)
    {
        juce::Path p;
        for (int k = 0; k <= 32; ++k)
        {
            const double t = k / 32.0;
            const float x = sampleToX (f.from + (f.to - f.from) * t);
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
            p.lineTo (q); fill.lineTo (q);
        }
        fill.lineTo (envToXY (envelope.back()).x, r.getBottom() - 10.0f);
        fill.closeSubPath();
        g.setColour (envColour.withAlpha (0.09f));
        g.fillPath (fill);
        g.setColour (envColour);
        g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        float lastX = -100.0f;
        for (const auto& e : envelope)
        {
            if (e.label.isEmpty()) continue;
            const auto q = envToXY (e);
            if (q.x - lastX < 14.0f && &e != &envelope.back()) continue;   // points on top of each other: one handle
            lastX = q.x;
            g.setColour (field());
            g.fillEllipse (q.x - 8.0f, q.y - 8.0f, 16.0f, 16.0f);
            g.setColour (envColour);
            g.drawEllipse (q.x - 8.0f, q.y - 8.0f, 16.0f, 16.0f, 2.0f);
            g.setFont (mono (11.0f, true));
            g.drawText (e.label, juce::Rectangle<float> (q.x - 8.0f, q.y - 8.0f, 16.0f, 16.0f), juce::Justification::centred);
        }
        if (envCaption.isNotEmpty() && envelope.size() > 2)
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
    for (const auto& m : markers)
    {
        const float x = std::round (sampleToX (m.pos) * scale) / scale;
        if (x < -10 || x > r.getWidth() + 10) continue;
        g.setColour (m.colour.withMultipliedAlpha (m.ghost ? 0.65f : 1.0f));
        if (m.ghost)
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
        if (m.label.isNotEmpty())
        {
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
    editBar->setVisible (show);
    if (! show) return;
    const int w = editBar->idealWidth(), h = 32;
    const float x0 = sampleToX (selStart);
    const int x = juce::jlimit (4, juce::jmax (4, getWidth() - w - 4), (int) x0 - 10);
    editBar->setBounds (x, juce::jmin (54, juce::jmax (4, getHeight() / 2 - 60)), w, h);
    editBar->resized();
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
            auto e = makePaste (a / rate, b / rate);
            const double len = e.clip != nullptr ? e.clip->getNumSamples() * rate / e.clipRate : 0.0;
            onApplyEdit (e);
            setSelection (a, a + len);   // the pasted part stays selected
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
void WaveView::showMenu()
{
    juce::PopupMenu m;
    const bool sel = hasSelection(), paste_ = canPaste != nullptr && canPaste();
    const bool ed = editable && onApplyEdit != nullptr;
    m.addItem (cut, "Cut", ed && sel, false);
    m.addItem (copy, "Copy", sel && onCopy != nullptr, false);
    m.addItem (paste, sel ? "Paste over the selection" : "Paste at the cursor", ed && paste_, false);
    m.addItem (duplicate, "Duplicate", ed && sel, false);
    m.addItem (remove, "Delete", ed && sel, false);
    m.addSeparator();
    m.addItem (silence, "Silence", ed && sel, false);
    m.addItem (fadeIn, "Fade in", ed && sel, false);
    m.addItem (fadeOut, "Fade out", ed && sel, false);
    m.addItem (reverse, "Reverse", ed && sel, false);
    m.addSeparator();
    m.addItem (selectAll, "Select all");
    m.addItem (zoomToSelection, "Zoom to the selection", sel);
    m.addItem (100, "Show all");
    juce::Component::SafePointer<WaveView> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [safe] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r == 100) safe->showAll(); else safe->editCommand (r);
    });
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
    if (k.getKeyCode() == juce::KeyPress::escapeKey && hasSelection()) { clearSelection(); return true; }
    // a line you clicked: the arrow keys move it to the next / previous zero crossing
    if (selectedMarker >= 0 && (k.getKeyCode() == juce::KeyPress::leftKey || k.getKeyCode() == juce::KeyPress::rightKey))
    { stepMarker (k.getKeyCode() == juce::KeyPress::rightKey ? 1 : -1); return true; }
    return false;   // Cmd+Z and the rest go to the window
}

void WaveView::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    moved = false;
    if (audio == nullptr) return;
    if (e.mods.isPopupMenu()) { showMenu(); return; }
    const float x = (float) e.x;
    panAnchor = e.x;
    panStart = viewStart;
    if ((dragging = envPointAt (e.position)) >= 0) { dragMode = 6; return; }
    if ((dragging = markerAt (x)) >= 0) { dragMode = 1; selectedMarker = dragging; repaint(); return; }
    selectedMarker = -1;
    if (e.mods.isCommandDown() || (showRuler && e.y > getHeight() - 18)) { dragMode = 5; setMouseCursor (juce::MouseCursor::DraggingHandCursor); return; }
    if (hasSelection() && std::abs (sampleToX (selStart) - x) < 5.0f) { dragMode = 3; return; }
    if (hasSelection() && std::abs (sampleToX (selEnd) - x) < 5.0f) { dragMode = 4; return; }
    dragMode = 2;
    anchor = snapped (xToSample (x), e.mods.isAltDown());
}
void WaveView::mouseDrag (const juce::MouseEvent& e)
{
    if (audio == nullptr) return;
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
    const float x = (float) e.x;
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
void WaveView::mouseDoubleClick (const juce::MouseEvent&)
{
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
}
