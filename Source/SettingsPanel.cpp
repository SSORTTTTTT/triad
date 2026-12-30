#include "InkMenu.h"
#include "SettingsPanel.h"
#include "CountIn.h"
#include "CrossoverDisplay.h"
#include "ShapePanel.h"
#include "SoundPicture.h"
#include "TriadSigns.h"
#include "TriadTime.h"
#include "ViewPanel.h"

using namespace triad::ui;
namespace
{
using R = juce::Rectangle<float>; using P = juce::Point<float>; using S = juce::String;
juce::Colour ink (float a) { return stitch::paper().withAlpha (a); }
juce::Colour lit() { return stitch::accent().brighter (0.15f); }
float widthOf (const S& t, float size) { return juce::GlyphArrangement::getStringWidth (stitch::body (size, true), t); }
constexpr float inner = 820.0f, column = 283.0f, barWidth = 254.0f, rowStep = 56.0f, optionsAt = 400.0f;
constexpr float largeFoot = 172.0f, largeHigh = 98.0f, smallFoot = 236.0f, smallHigh = 38.0f;   // the bands' mountains: where they stand, from the box's top
const int sizes[] { 75, 90, 100, 125, 150 };

// A sound for the small pictures: how loud it is at u (0: 20 Hz, 1: 20 kHz), a beat, a bass, a chord and hats.
float sound (float u, double t)
{
    const double beat = std::fmod (t * 2.0, 1.0), kick = std::exp (-beat * 5.0), hat = std::exp (-std::fmod (t * 4.0 + 0.5, 1.0) * 6.0); double v = 0.36 + 0.12 * std::sin (u * 9.0 + 0.7) - 0.22 * u;
    const auto hill = [u] (double at, double w) { const double d = (u - at) / w; return std::exp (-d * d); };
    v += (0.34 * kick + 0.10) * hill (0.155, 0.045) + 0.24 * hill (0.27, 0.03) * (0.7 + 0.3 * std::sin (t * 3.0)) + 0.18 * hat * hill (0.86, 0.11);
    for (int k = 1; k < 11; ++k) v += (0.20 / std::sqrt ((double) k)) * hill (0.30 + std::log2 ((double) k) * 0.1003, 0.0075) * (0.75 + 0.25 * std::sin (t * 2.1 + k * 1.7));
    v += 0.035 * std::sin (u * 311.0 + t * 7.0) + 0.028 * std::sin (u * 523.0 - t * 9.0) + 0.02 * std::sin (u * 977.0 + t * 5.0);
    return juce::jlimit (0.0f, 0.98f, (float) v * 0.93f);
}
float share (float u, float lo, float hi) { const auto edge = [] (float d) { return 1.0f / (1.0f + std::exp (-d / 0.028f * 1.6f)); }; return (lo <= 0.0f ? 1.0f : edge (u - lo)) * (hi >= 1.0f ? 1.0f : edge (hi - u)); }
// Three bands and the sound in them, tall or short: what the choice looks like.
void drawLooks (juce::Graphics& g, R r, double t, bool tall, float strength)
{
    juce::Graphics::ScopedSaveState keep (g); juce::Path round; round.addRoundedRectangle (r, 12.0f); g.reduceClipRegion (round); g.setColour (stitch::display()); g.fillRect (r);
    const float base = r.getBottom() - 1.0f, high = r.getHeight() - 16.0f, cuts[] { 0.0f, 0.366f, 0.70f, 1.0f }; constexpr int n = 260;
    g.setColour (stitch::gridInk().withAlpha (0.05f)); for (float u : { 0.1326f, 0.2330f, 0.3333f, 0.4660f, 0.5663f, 0.6667f, 0.7993f, 0.8997f }) g.fillRect (r.getX() + u * r.getWidth(), r.getY(), 1.0f, r.getHeight());
    for (int pass = 0; pass < 2; ++pass)
        for (int b = 0; b < 3; ++b)
        {
            const auto c = bandColour (b).withMultipliedAlpha (strength); juce::Path fill, line; fill.startNewSubPath (r.getX(), base); bool down = false;
            for (int i = 0; i <= n; ++i)
            {
                const float u = (float) i / n, s = share (u, cuts[b], cuts[b + 1]), x = r.getX() + u * r.getWidth();
                float up = juce::jlimit (0.0f, 1.0f, 1.0f + std::log10 (s + 1.0e-5f) * 20.0f / 42.0f) * 0.98f;
                if (pass == 1) { const float v = tall ? sound (u, t) : 0.25f * (sound (u - 0.004f, t) + 2.0f * sound (u, t) + sound (u + 0.004f, t)); up = (tall ? peakHeight (v) : v * 0.93f / 0.96f) * std::pow (s, 0.35f) * 0.96f; }
                const P z (x, base - up * high); fill.lineTo (z); if (pass == 0 || s > 0.06f) { if (down) line.lineTo (z); else line.startNewSubPath (z); down = true; } else down = false;
            }
            fill.lineTo (r.getRight(), base); fill.closeSubPath();
            if (pass == 0) { g.setColour (c.withMultipliedAlpha (0.10f)); g.fillPath (fill); g.setColour (c.withMultipliedAlpha (0.45f)); g.strokePath (line, juce::PathStrokeType (1.1f)); continue; }
            const auto l = c.brighter (0.15f); g.setGradientFill (juce::ColourGradient (l.withMultipliedAlpha (0.62f), 0, base - high, l.withMultipliedAlpha (0.16f), 0, base, false)); g.fillPath (fill); g.setColour (c.brighter (0.2f)); g.strokePath (line, juce::PathStrokeType (1.25f));
        }
}
}
void SettingsPanel::apply (const TriadSettings& s)
{
    applyDrawing (s); ViewPanel::apply (s);
}
SettingsPanel::SettingsPanel (For what) : owner (what == For::time ? LookOwner::time : what == For::split ? LookOwner::split : LookOwner::triad), forTime (what != For::triad), forSplit (what == For::split)
{
    setWantsKeyboardFocus (true); stitch::setSurface (*this, juce::Colours::black);
    addChildComponent (scanSkip); scanSkip.all = [this] { return window.bundles ? window.bundles() : std::vector<PluginCatalog::Bundle>(); }; scanSkip.onChange = [this] (const juce::StringArray& n) { settings->setSkipped (n); if (window.skip) window.skip (n); layout(); repaint(); };
    addChildComponent (schemes); schemes.takePicture = [this] (const LookColours& l, int w, int h) { return pictureIn (l, w, h); }; schemes.onChoose = [this] (const SchemeChooser::Item& i) { use (i.look, true); chooseColour (getChosen()); }; schemes.onRename = [this] (const S& from, const S& to) { const auto now = renameLookPreset (from, to); if (window.changed) window.changed(); layout(); repaint(); return now; }; schemes.onRemove = [this] (const S& n) { removeLookPreset (n); schemes.remove (n); layout(); repaint(); };
    addChildComponent (mutateLights); mutateLights.onChoose = [this] (int light) { settings->setMutationLight (triad::mutate::lightName (light)); layout(); repaint(); };
    stitch::setHint (die, "New colors by chance"); die.onClick = [this] { press ("random"); }; addChildComponent (die); folderSign->onClick = [this] { if (window.addFolder) window.addFolder(); if (window.changed) window.changed(); layout(); repaint(); }; addChildComponent (*folderSign);
    // The metronome's sound (716): it turns like the types of an effect, and each is heard once.
    clickNames.setSizes (15.0f, 14.0f, 11.0f, true); clickNames.onChoose = [this] (int i) { settings->setClickSound (i); if (window.hearClick) window.hearClick (i); layout(); repaint(); }; clickNames.onAll = [this] { if (window.hearClick) window.hearClick (settings->getClickSound()); }; addChildComponent (clickNames);
}
void SettingsPanel::open (Page p) { sure = false; keptAt = -10.0; asOpened = settings->allSettings(); if (forTime && ! forSplit && p == bands) p = colours; setVisible (true); toFront (false); setPage (p); if (isShowing()) grabKeyboardFocus(); startTimerHz (30); }
void SettingsPanel::close() { typing.close(); mutateLights.setVisible (false); schemes.setVisible (false); scanSkip.setVisible (false); stopTimer(); setVisible (false); if (window.changed) window.changed(); }
void SettingsPanel::setPage (Page p) { page = p; sure = false; typing.close(); chooseColour (page == colours ? role : band); }
void SettingsPanel::chooseColour (int i)
{
    (page == colours ? role : band) = juce::jlimit (0, page == colours ? LookColours::numRoles - 1 : 9, i);
    chosenColour().getHSB (hue, strength, bright); layout(); repaint();
}
juce::Colour SettingsPanel::chosenColour() const { const LookScope scope (owner); const auto& l = currentLook(); if (page != colours) return l.bands[(size_t) band]; const auto c = l.role (role); return c.isTransparent() ? stitch::accent() : c; }
void SettingsPanel::setColour (juce::Colour c, bool finished) { const LookScope scope (owner); auto l = currentLook(); (page == colours ? l.role (role) : l.bands[(size_t) band]) = c; l.name = "Custom"; use (l, finished); }
void SettingsPanel::use (const LookColours& l, bool finished) { const LookScope scope (owner); applyLook (l, finished); if (window.changed) window.changed(); layout(); repaint(); }
R SettingsPanel::frame() const { return R (boxWidth, juce::jmin (boxHeight, (float) getHeight() - 12.0f)).withCentre (getLocalBounds().toFloat().getCentre()).withY (juce::jmax (8.0f, juce::jmin (56.0f, (float) getHeight() - boxHeight - 8.0f))); }

// ---- where everything is, and what a click does -------------------------------------------------------------------------------------------
void SettingsPanel::layout()
{
    mutateLights.setBounds (getLocalBounds()); schemes.setBounds (getLocalBounds()); scanSkip.setBounds (getLocalBounds()); const LookScope scope (owner);
    spots.clear(); words.clear(); arrows.clear(); bars.clear(); blocks.clear(); schemeDots = {}; if (getWidth() <= 0) return;
    const auto f = frame(); const float x = f.getCentreX() - inner * 0.5f, top = f.getY();
    words.push_back ({ "Settings", { x, top + 21.0f, 150.0f, 40.0f }, 27.0f, 4, -1, false });
    float at = x + 136.0f; static const char* const pages[] { "Bands", "Additional colors", "More settings" }; static const char* const what[] { "A color for each band", "The page and Triad Time", "Everything else" };
    for (int i = forTime && ! forSplit ? 1 : 0; i < numPages; ++i) { const float w = widthOf (pages[i], 15.0f); spots.push_back ({ "page:" + S (i), { at - 8.0f, top + 28.0f, w + 16.0f, 30.0f }, [this, i] { setPage ((Page) i); }, what[i] }); words.push_back ({ pages[i], { at, top + 28.0f, w + 4.0f, 30.0f }, 15.0f, i == page ? 2 : 1, (int) spots.size() - 1, false }); at += w + 30.0f; }
    { const float w = widthOf ("Done", 15.0f); spots.push_back ({ "done", { x + inner - w - 8.0f, top + 28.0f, w + 16.0f, 30.0f }, [this] { close(); }, forSplit ? "Back to Triad Split" : forTime ? "Back to Triad Time" : "Back to Triad" }); words.push_back ({ "Done", { x + inner - w - 4.0f, top + 28.0f, w + 4.0f, 30.0f }, 15.0f, 2, (int) spots.size() - 1, true }); }
    // A newer Triad or new presets: the word that gets them, left of Save, on every page (0.27.0). Under More settings also what there is when there is nothing new.
    shownOffer = updater->offer(); shownStep = (int) updater->getStep(); using U = triad::Updater; layoutKeep (x + inner - widthOf ("Done", 15.0f) - 34.0f, top + 43.0f);
    ruleY = top + 370.0f; hexArea = {}; if (page == more) layoutMore (x, top); else layoutColours (x, top); sendBars();
    die.setVisible (page != more); folderSign->setVisible (page == more && ! forTime); clickNames.setVisible (page == more && ! forTime); if (hot >= (int) spots.size()) hot = -1;
}
// Save settings, Revert, Initialize: at the right of the top line, each with its sign (716). While there is an update to get, the three are only signs and the word for it stands beside them.
void SettingsPanel::layoutKeep (float right, float y)
{
    using U = triad::Updater; const auto step = updater->getStep(); const bool offer = shownOffer.isNotEmpty() && step != U::Step::looking && ! (step == U::Step::failed && ! updater->getNews().any()), plain = ! offer; shownKept = clock() - keptAt < 1.6; float x = right;
    const auto kept = settings->getSavedSettings(), to = kept.isNotEmpty() ? kept : asOpened; const bool back = to.isNotEmpty() && to != settings->allSettings();
    struct One { const char* id; S word, hint; int style; std::function<void()> click; }; const One all[] {
        { "init", sure ? "Click again" : "Initialize", sure ? "Everything as it came" : "As they came, saved things stay", sure ? 2 : 3, [this] { if (! sure) { sure = true; layout(); repaint(); return; } sure = false; putBack ("<Settings/>"); } },
        { "revert", "Revert", kept.isNotEmpty() ? "Back to what you saved" : "Back to how they were", back ? 3 : 1, [this, to, back] { sure = false; if (back) putBack (to); } },
        { "keep", shownKept ? "Saved" : "Save settings", "Revert brings them back", shownKept ? 2 : 3, [this] { sure = false; settings->saveSettings(); keptAt = clock(); layout(); repaint(); } } };
    for (const auto& o : all)
    {
        const float w = plain ? widthOf (o.word, 12.5f) : 0.0f; spots.push_back ({ o.id, { x - w - 26.0f, y - 14.0f, w + 32.0f, 28.0f }, o.click, plain ? o.hint : o.word + ": " + o.hint.toLowerCase() }); if (plain) words.push_back ({ o.word, { x - w, y - 14.0f, w + 4.0f, 28.0f }, 12.5f, o.style, (int) spots.size() - 1, false }); x -= w + (plain ? 46.0f : 32.0f);
    }
    if (offer) { x -= 16.0f; const float w = widthOf (shownOffer, 15.0f); spots.push_back ({ "update", { x - w - 4.0f, y - 15.0f, w + 16.0f, 30.0f }, [this] { useUpdater(); }, updateHint() }); words.push_back ({ shownOffer, { x - w, y - 15.0f, w + 4.0f, 30.0f }, 15.0f, step == U::Step::loading ? 1 : 3, (int) spots.size() - 1, true }); }
}
// All settings as they were: kept in the file, then everything that shows them.
void SettingsPanel::putBack (const S& all)
{
    typing.close(); settings->setAllSettings (all); syncLook (true); apply (*settings); CrossoverDisplay::ghostMovement = settings->getGhostMovement(); if (window.setScale) window.setScale (settings->getScale()); if (window.configureList) window.configureList(); if (window.changed) window.changed(); chooseColour (getChosen()); layout(); repaint();
}
void SettingsPanel::layoutColours (float x, float top)
{
    const int n = page == bands ? 10 : LookColours::numRoles; constexpr float gap = 9.0f; const float w = (inner - gap * (float) (n - 1)) / (float) n;
    for (int i = 0; i < n; ++i)
    {
        // The first three, which Triad opens with, large; the seven one can add small under them.
        const float wide = inner / (i < 3 ? 3.0f : 7.0f); const R r = page == bands ? R (x + wide * (float) (i < 3 ? i : i - 3), top + (i < 3 ? 74.0f : 199.0f), wide, i < 3 ? 97.0f : 30.0f) : R (x + (w + gap) * (float) i, top + 82.0f, w, 138.0f); spots.push_back ({ "colour:" + S (i), r.withBottom (r.getBottom() + 28.0f), [this, i] { chooseColour (i); }, page == bands ? "Band " + S (i + 1) + "'s color" : S() }); blocks.push_back ({ r, (int) spots.size() - 1 });
    }
    const float y = top + 298.0f; const auto c = chosenColour(); juce::ColourGradient wheel; for (int k = 0; k <= 12; ++k) wheel.addColour (k / 12.0, juce::Colour::fromHSV ((float) (k % 12) / 12.0f, 0.7f, 0.9f, 1.0f));
    const auto now = [this] { return juce::Colour::fromHSV (juce::jlimit (0.0f, 0.999f, hue), strength, bright, 1.0f); };
    bars.push_back ({ { x, y, barWidth, 0.0f }, wheel, hue, [this, now] (double v, bool f) { hue = (float) v; setColour (now(), f); }, "Color" });
    bars.push_back ({ { x + column, y, barWidth, 0.0f }, juce::ColourGradient (juce::Colour::fromHSV (hue, 0.0f, bright, 1.0f), 0, 0, juce::Colour::fromHSV (hue, 1.0f, bright, 1.0f), 1, 0, false), strength, [this, now] (double v, bool f) { strength = (float) v; setColour (now(), f); }, "Strength" });
    bars.push_back ({ { x + column * 2.0f, y, barWidth, 0.0f }, juce::ColourGradient (juce::Colours::black, 0, 0, juce::Colour::fromHSV (hue, strength, 1.0f, 1.0f), 1, 0, false), bright, [this, now] (double v, bool f) { bright = (float) v; setColour (now(), f); }, "Brightness" });
    { const auto t = "#" + c.toDisplayString (false); const float ww = widthOf (t, 12.5f); hexArea = { x + inner - ww - 6.0f, y - 32.0f, ww + 10.0f, 22.0f }; spots.push_back ({ "hex", hexArea, [this] { typeHex(); }, "Type a color" }); words.push_back ({ t, hexArea.withTrimmedRight (4.0f), 12.5f, 1, (int) spots.size() - 1, true }); }
    // the presets, then what makes new ones
    const float py = top + 329.0f; float end = x + inner; const char* const names[] { "Save as preset", "Make legible", "Randomize" }; const char* const ids[] { "save", "legible", "random" }; const char* const tips[] { "Keep these colors", "Easier to read", "New colors by chance" };
    const std::function<void()> does[] { [this] { typeName(); },
                                         [this] { use (legibleLook (currentLook(), page == bands), true); chooseColour (getChosen()); }, [this] { die.play(); use (randomLook (currentLook(), page == bands, juce::Random::getSystemRandom()), true); chooseColour (getChosen()); } };
    for (int k = 0; k < 3; ++k) { const float ww = widthOf (names[k], 14.0f); spots.push_back ({ ids[k], { end - ww - 7.0f, py, ww + 14.0f, 28.0f }, does[k], tips[k] }); words.push_back ({ names[k], { end - ww - 4.0f, py, ww + 4.0f, 28.0f }, 14.0f, 3, (int) spots.size() - 1, true }); end -= ww + 24.0f; }
    die.setBounds (juce::Rectangle<int> (30, 28).withCentre ({ juce::roundToInt (end + 5.0f), juce::roundToInt (py + 13.0f) })); end -= 28.0f;
    const bool own = hasOwnLook (owner); float at = x;
    if (owner != LookOwner::triad)   // Triad Time and Triad Split go with Triad until they are given colours of their own
    {
        const float ww = widthOf ("Match Triad", 14.0f); spots.push_back ({ "same", { at - 7.0f, py, ww + 14.0f, 28.0f }, [this] { shareLook (owner); if (window.changed) window.changed(); chooseColour (getChosen()); }, "Back to Triad's colors" }); words.push_back ({ "Match Triad", { at, py, ww + 4.0f, 28.0f }, 14.0f, own ? 1 : 2, (int) spots.size() - 1, false }); at += ww + 20.0f;
    }
    // (0.31.0, 958) the color scheme: its first three colours, its name, a small arrow; a click opens the panel with all of them.
    { const auto name_ = currentLook().name.isNotEmpty() ? currentLook().name : S ("Custom"); const float ww = juce::jmin (widthOf (name_, 14.0f), end - at - 120.0f); schemeDots = { at, py, 36.0f, 28.0f }; spots.push_back ({ "schemes", { at - 7.0f, py, ww + 74.0f, 28.0f }, [this] { openSchemes(); }, "See all of them" }); words.push_back ({ name_, { at + 42.0f, py, ww + 4.0f, 28.0f }, 14.0f, own ? 3 : 1, (int) spots.size() - 1, false }); arrows.push_back ({ R (26.0f, 28.0f).withCentre ({ at + 42.0f + ww + 14.0f, py + 14.5f }), 0, (int) spots.size() - 1 }); }
    layoutOptions (x, top + optionsAt);
}
void SettingsPanel::layoutOptions (float x, float y)
{
    auto& s = *settings; const float c2 = x + column, c3 = x + column * 2.0f, dy = rowStep;
    const auto name = [&] (const S& t, float X, float Y) { words.push_back ({ t, { X, Y - 12.0f, 260.0f, 24.0f }, 12.0f, 0, -1, false }); };
    const auto choice = [&] (const S& id, float X, float Y, const S& title, const juce::StringArray& t, int on, std::function<void (int)> f, const juce::StringArray& tips = {})
    { name (title, X, Y); for (int i = 0; i < t.size(); ++i) { const float ww = widthOf (t[i], 14.0f); spots.push_back ({ id + ":" + S (i), { X - 7.0f, Y + 7.0f, ww + 14.0f, 28.0f }, [this, f, i] { f (i); if (window.changed) window.changed(); layout(); repaint(); }, tips[i] }); words.push_back ({ t[i], { X, Y + 7.0f, ww + 4.0f, 28.0f }, 14.0f, i == on ? 2 : 1, (int) spots.size() - 1, false }); X += ww + 18.0f; } };
    const auto stepper = [&] (const S& id, float X, float Y, const S& title, const S& value, float ww, std::function<void (int)> step, std::function<void()> press_, const S& tip)
    {
        name (title, X, Y); const auto go = [this, step] (int d) { step (d); if (window.changed) window.changed(); layout(); repaint(); };
        for (int side : { -1, 1 }) { const R r (side < 0 ? X - 9.0f : X + ww - 17.0f, Y + 7.0f, 26.0f, 28.0f); spots.push_back ({ id + (side < 0 ? ":back" : ":next"), r, [go, side] { go (side); }, side < 0 ? "The one before" : "The one after" }); arrows.push_back ({ r, side, (int) spots.size() - 1 }); }
        const R r (X + 17.0f, Y + 7.0f, ww - 34.0f, 28.0f); spots.push_back ({ id, r, std::move (press_), tip }); const float t = widthOf (value, 14.0f); words.push_back ({ value, { r.getCentreX() - t * 0.5f, r.getY(), t + 4.0f, 28.0f }, 14.0f, 3, (int) spots.size() - 1, false });
    };
    if (forSplit)
    {
        choice ("waveforms", x, y, "Waveform view", { "Tall", "Short" }, s.getTallSound() ? 0 : 1, [this] (int i) { settings->setTallSound (i == 0); apply (*settings); }, { "Tall, detailed peaks", "As in the splitter" });
        choice ("hints", c2, y, "Hints", { "On", "Off" }, s.getHints() ? 0 : 1, [this] (int i) { settings->setHints (i == 0); apply (*settings); }); choice ("pictures", c3, y, "Pictures a second", { "60", "120" }, s.getFastPictures() ? 1 : 0, [this] (int i) { settings->setFastPictures (i == 1); apply (*settings); }); return;
    }
    const float up = forTime ? -2.0f * dy : 0.0f;   // (Triad Time has no window size and no start preset: its rows begin here)
    if (! forTime)
    {
    int size = 2; for (int i = 0; i < 5; ++i) if (std::abs (sizes[i] - s.getScale() * 100.0) < std::abs (sizes[size] - s.getScale() * 100.0)) size = i;
    const auto toSize = [this] (int i) { settings->setScale (sizes[juce::jlimit (0, 4, i)] / 100.0); if (window.setScale) window.setScale (settings->getScale()); };
    stepper ("window", x, y, "Window", S (sizes[size]) + " %", 118.0f, [toSize, size] (int d) { toSize (size + d); }, [this, toSize, size]
    {
        juce::PopupMenu m; for (int i = 0; i < 5; ++i) m.addItem (i + 1, S (sizes[i]) + " %", true, i == size); juce::Component::SafePointer<SettingsPanel> safe (this);
        triad::ink::show (m, *this, [safe, toSize] (int k) { if (safe != nullptr && k > 0) { toSize (k - 1); safe->layout(); safe->repaint(); } }, false, spot ("window").toNearestInt());
    }, "How large the window is");
    {
        const auto start = s.getStartupPreset(); juce::StringArray t { "Init", "My settings" }; int on = start.isEmpty() ? 0 : 1; if (start.isNotEmpty() && start != TriadSettings::currentSettings) { t.add (start.length() > 14 ? start.substring (0, 13).trim() + juce::String::fromUTF8 ("\xe2\x80\xa6") : start); on = 2; }
        choice ("opens", x, y + dy, "Opens with", t, on, [this, start] (int i) { if (i == 0) settings->setStartupPreset ({}); if (i == 1) { if (window.keepAsStart && (! TriadSettings::startupSettingsFile().existsAsFile() || settings->getStartupPreset() == TriadSettings::currentSettings)) window.keepAsStart(); else settings->setStartupPreset (TriadSettings::currentSettings); } if (i == 2) settings->setStartupPreset (start); },
                { "Empty", start == TriadSettings::currentSettings ? "Take what is open now" : TriadSettings::startupSettingsFile().existsAsFile() ? "What you kept" : "Take what is open now", "This preset" });
    }
    }
    const auto getStart = [this] { return forTime ? settings->getTimeStart() : settings->getLfoStart(); }; const auto setStart = [this] (TriadSettings::TimeStart b) { if (forTime) settings->setTimeStart (b); else settings->setLfoStart (b); };
    const auto begin = getStart(); const auto& lengths = triad::mod::lengths(); const int len = juce::jlimit (0, (int) lengths.size() - 1, begin.length);
    // (the lengths by how long they are; the arrows go to the next longer or shorter one)
    const auto stepLength = [this, len, getStart, setStart] (int d) { const auto& l = triad::mod::lengths(); int best = -1; for (int i = 0; i < (int) l.size(); ++i) { const double a = triad::mod::lengthInBeats (i, 4.0), now = triad::mod::lengthInBeats (len, 4.0); if (a <= 0.0 || (forTime && ! TriadTime::isTimeLength (i))) continue; if ((d > 0 ? a > now + 1.0e-6 : a < now - 1.0e-6) && (best < 0 || (d > 0 ? a < triad::mod::lengthInBeats (best, 4.0) : a > triad::mod::lengthInBeats (best, 4.0)))) best = i; } if (best >= 0) { auto b = getStart(); b.length = best; setStart (b); } };
    stepper ("length", x, y + dy * 2.0f + up, forTime ? "New ones last" : "New LFOs last", lengths[(size_t) len].label, 118.0f, stepLength, [this, len, getStart, setStart]
    { typing.open (*this, spot ("length").toNearestInt().reduced (0, 2), triad::mod::lengths()[(size_t) len].label, lit(), juce::Justification::centred, [this, getStart, setStart] (const S& t) { if (const int i = ShapePanel::lengthFromText (t); i >= 0 && (! forTime || TriadTime::isTimeLength (i))) { auto b = getStart(); b.length = i; setStart (b); layout(); repaint(); } }); }, "Click to type");
    const auto grids = [] { std::vector<std::pair<int, bool>> g; for (int d : { 4, 8, 16, 32, 64 }) { g.push_back ({ d, false }); g.push_back ({ d, true }); } return g; }();
    int gridNow = 4; for (int i = 0; i < (int) grids.size(); ++i) if (grids[(size_t) i] == std::pair { begin.grid, begin.triplet }) gridNow = i;
    const auto toGrid = [getStart, setStart] (std::pair<int, bool> g) { auto b = getStart(); b.grid = g.first; b.triplet = g.second; setStart (b); };
    stepper ("grid", x, y + dy * 3.0f + up, "Their grid size", "1/" + S (begin.grid) + (begin.triplet ? "T" : ""), 118.0f, [toGrid, grids, gridNow] (int d) { toGrid (grids[(size_t) juce::jlimit (0, (int) grids.size() - 1, gridNow + d)]); }, [this, begin, toGrid]
    { typing.open (*this, spot ("grid").toNearestInt().reduced (0, 2), "1/" + S (begin.grid) + (begin.triplet ? "T" : ""), lit(), juce::Justification::centred, [this, toGrid] (const S& t) { const int d = t.fromLastOccurrenceOf ("/", false, false).retainCharacters ("0123456789").getIntValue(); if (d <= 0) return; int best = 4; for (int k : { 4, 8, 16, 32, 64 }) if (std::abs (std::log2 ((double) d / k)) < std::abs (std::log2 ((double) d / best))) best = k; toGrid ({ best, t.containsIgnoreCase ("t") }); if (window.changed) window.changed(); layout(); repaint(); }); }, "Click to type");
    const juce::StringArray behind { "Nothing", "Waveform", "Spectrum" }; using B = TriadSettings::Backdrop;
    choice ("waveforms", c2, y, "Waveform view", { "Tall", "Short" }, s.getTallSound() ? 0 : 1, [this] (int i) { settings->setTallSound (i == 0); apply (*settings); }, { "Tall, detailed peaks", "As in the splitter" });
    if (forTime) { choice ("pitch", c3, y, "Pitch on its lines", { "Off", "While dragging", "Always" }, (int) s.getPitchLabels(), [this] (int i) { settings->setPitchLabels ((TriadSettings::PitchLabels) i); }); return; }
    choice ("behind", c2, y + dy, "Behind an LFO", behind, (int) s.getLfoBackdrop (false), [this] (int i) { settings->setLfoBackdrop (false, (B) i); });
    choice ("behindAudio", c2, y + dy * 2.0f, "When a sound starts it", behind, (int) s.getLfoBackdrop (true), [this] (int i) { settings->setLfoBackdrop (true, (B) i); });
    choice ("ghost", c2, y + dy * 3.0f, "Bands that move light up", { "On", "Off" }, s.getGhostMovement() ? 0 : 1, [this] (int i) { settings->setGhostMovement (i == 0); CrossoverDisplay::ghostMovement = i == 0; });
    choice ("behindTime", c3, y, "Behind Triad Time", behind, (int) s.getTimeBackdrop(), [this] (int i) { settings->setTimeBackdrop ((B) i); });
    choice ("pitch", c3, y + dy, "Pitch on Triad Time's lines", { "Off", "While dragging", "Always" }, (int) s.getPitchLabels(), [this] (int i) { settings->setPitchLabels ((TriadSettings::PitchLabels) i); });
    {
        using O = TriadSettings::Sort; const auto o = s.getSort(); static const O order[] { O::favourites, O::alphabetical, O::company, O::type }; int on = 0; for (int i = 0; i < 4; ++i) if (order[i] == o) on = i;
        choice ("sort", c3, y + dy * 2.0f, "Plug-ins", { "Favorites", "A to Z", "Company", "Type" }, on, [this] (int i) { static const O all[] { O::favourites, O::alphabetical, O::company, O::type }; settings->setSort (all[i]); }, { "Favorites first", "By name", "By who made them", "Delays, reverbs ..." });
    }
    name ("Presets", c3, y + dy * 3.0f); { const S t = "Triad / Presets"; const float ww = widthOf (t, 14.0f); spots.push_back ({ "presetFolder", { c3 - 7.0f, y + dy * 3.0f + 7.0f, ww + 14.0f, 28.0f }, [] { TriadSettings::presetFolder().createDirectory(); TriadSettings::presetFolder().revealToUser(); }, "Show the folder" }); words.push_back ({ t, { c3, y + dy * 3.0f + 7.0f, ww + 4.0f, 28.0f }, 14.0f, 3, (int) spots.size() - 1, false }); }
}
void SettingsPanel::layoutMore (float x, float top)
{
    auto& s = *settings; const float y = top + optionsAt, dy = rowStep, c2 = x + column, c3 = x + column * 2.0f;
    for (int i = 0; i < 2; ++i) { const R r (x + 420.0f * (float) i, top + 82.0f, 400.0f, 176.0f); spots.push_back ({ i == 0 ? "tall" : "short", r.withBottom (r.getBottom() + 28.0f), [this, i] { settings->setTallSound (i == 0); apply (*settings); if (window.changed) window.changed(); layout(); repaint(); }, i == 0 ? "Tall, detailed peaks" : "As in the splitter" }); blocks.push_back ({ r, (int) spots.size() - 1 }); }
    const juce::ColourGradient quiet (ink (0.15f), 0, 0, stitch::accent(), 1, 0, false); const float by = top + 335.0f;
    bars.push_back ({ { x, by, barWidth, 0.0f }, quiet, s.getGridStrength(), [this] (double v, bool) { settings->setGridStrength ((float) v); apply (*settings); if (window.changed) window.changed(); }, "Grid lines" });
    bars.push_back ({ { x + column, by, barWidth, 0.0f }, quiet, s.getSoundStrength(), [this] (double v, bool) { settings->setSoundStrength ((float) v); apply (*settings); if (window.changed) window.changed(); }, "Sound behind the grid" });
    bars.push_back ({ { x + column * 2.0f, by, barWidth, 0.0f }, quiet, s.getSoundFall(), [this] (double v, bool) { settings->setSoundFall ((float) v); apply (*settings); }, "How fast it falls" });
    const auto name = [&] (const S& t, float X, float Y) { words.push_back ({ t, { X, Y - 12.0f, 260.0f, 24.0f }, 12.0f, 0, -1, false }); };
    const auto word = [&] (const S& id, const S& t, float X, float Y, int style, std::function<void()> f, const S& tip) { const float ww = widthOf (t, 14.0f); spots.push_back ({ id, { X - 7.0f, Y - 14.0f, ww + 14.0f, 28.0f }, [this, f] { f(); if (window.changed) window.changed(); if (isVisible()) { layout(); repaint(); } }, tip }); words.push_back ({ t, { X, Y - 14.0f, ww + 4.0f, 28.0f }, 14.0f, style, (int) spots.size() - 1, false }); return X + ww + 18.0f; };
    const auto onOff = [&] (const S& id, float X, float Y, const S& title, bool on, std::function<void (bool)> set, const juce::StringArray& t = { "On", "Off" }) { name (title, X, Y); float at = X; for (int i = 0; i < 2; ++i) at = word (id + ":" + S (i), t[i], at, Y + 21.0f, (i == 0) == on ? 2 : 1, [set, i] { set (i == 0); }, {}); };
    if (forTime) { onOff ("hints", x, y, "Hints", s.getHints(), [this] (bool on) { settings->setHints (on); apply (*settings); }); if (! forSplit) onOff ("frames", x + 116.0f, y, "Frame around selection", s.getSelectionFrame(), [this] (bool on) { settings->setSelectionFrame (on); apply (*settings); }); onOff ("pictures", c2, y, "Pictures a second", ! s.getFastPictures(), [this] (bool sixty) { settings->setFastPictures (! sixty); apply (*settings); }, { "60", "120" }); if (! forSplit) { onOff ("check", c3, y, "A shape I check", s.getCheckKeeps(), [this] (bool on) { settings->setCheckKeeps (on); }, { "Is saved", "Only teaches the dice" }); name ("Behind the grid", c3, y + dy); float at = c3; static const char* const what[] { "Nothing", "Waveform", "Spectrum" }; for (int i = 0; i < 3; ++i) at = word ("behindTime:" + S (i), what[i], at, y + dy + 21.0f, (int) s.getTimeBackdrop() == i ? 2 : 1, [this, i] { settings->setTimeBackdrop ((TriadSettings::Backdrop) i); }, i == 0 ? "Only the grid" : i == 1 ? "The sound as a wave" : "Which frequencies"); } if (forSplit) layoutUpdates (-1.0f, 0.0f, c3, y); else layoutUpdates (x, y + dy, c2, y + dy); return; }   // (Triad Split's window has room for one row: whether to look by itself is set in Triad)
    onOff ("look", x, y, "New plug-ins", s.getAutoCheck(), [this] (bool on) { settings->setAutoCheck (on); if (on && window.configureList) window.configureList(); }, { "Look when Triad opens", "By hand" });
    name (shownProgress.isNotEmpty() ? shownProgress : S ("The list"), x, y + dy);
    word ("rescan", "Rescan everything", word ("refresh", "Look for new", x, y + dy + 21.0f, 1, [this] { if (window.lookForPlugins) window.lookForPlugins(); }, "Only what is new"), y + dy + 21.0f, 1, [this] { if (window.rescanPlugins) window.rescanPlugins(); }, "Every plug-in again");
    onOff ("types", x, y + dy * 2.0f, "Favorites in types", s.getFavouritesByType(), [this] (bool on) { settings->setFavouritesByType (on); });
    // (0.29.0) the light of a mutation: its name, a small arrow; a click opens the panel with all of them.
    name ("Lights when mutating", x + 116.0f, y + dy * 2.0f); { const int now = triad::mutate::lightNamed (s.getMutationLight()); const auto n = now == triad::mutate::glowLights ? S ("With underglow") : triad::mutate::lightName (now); const float at_ = word ("mutationLight", n, x + 116.0f, y + dy * 2.0f + 21.0f, 3, [this, now] { mutateLights.open (now); }, "See all of them"); arrows.push_back ({ R (26.0f, 28.0f).withCentre ({ at_ - 6.0f, y + dy * 2.0f + 21.5f }), 0, (int) spots.size() - 1 }); }
    onOff ("hints", x, y + dy * 3.0f, "Hints", s.getHints(), [this] (bool on) { settings->setHints (on); apply (*settings); });
    onOff ("frames", x + 116.0f, y + dy * 3.0f, "Frame around selection", s.getSelectionFrame(), [this] (bool on) { settings->setSelectionFrame (on); apply (*settings); });   // (0.29.0, Thomas: "framing around selection, so you can turn it on and off")
    name ("Folders with plug-ins", c2, y); float at = y + 21.0f;
    // (0.31.0) those that are left alone when it looks: how many, a small arrow; a click opens the panel to choose them.
    if (window.bundles) { const int n = s.getSkipped().size(); const float sx = c2 + 152.0f; name ("Don't rescan", sx, y); const float after = word ("skipScan", n == 0 ? S ("None") : S (n) + (n == 1 ? " plug-in" : " plug-ins"), sx, at, 3, [this] { scanSkip.open (settings->getSkipped()); }, "Plug-ins Triad never opens to look at them"); arrows.push_back ({ R (26.0f, 28.0f).withCentre ({ after - 6.0f, at + .5f }), 0, (int) spots.size() - 1 }); }
    word ("folder:vst3", "VST3", c2, at, 3, [] { juce::File ("/Library/Audio/Plug-Ins/VST3").revealToUser(); }, "Show the folder"); word ("folder:au", "Audio Units", c2 + widthOf ("VST3", 14.0f) + 18.0f, at, 3, [] { juce::File ("/Library/Audio/Plug-Ins/Components").revealToUser(); }, "Show the folder"); at += 25.0f;
    const auto folders = s.getFolders(); for (int i = 0; i < juce::jmin (2, folders.size()); ++i) { const auto f = folders[i]; word ("folder:" + S (i), juce::File (f).getFileName(), c2, at, 3, [this, f] { auto l = settings->getFolders(); l.removeString (f); settings->setFolders (l); if (window.configureList) window.configureList(); }, "Click: not this one any more"); at += 25.0f; }
    word ("addFolder", "Add a folder", c2, at, 1, [this] { if (window.addFolder) window.addFolder(); }, "Plug-ins kept elsewhere"); folderSign->setBounds (juce::Rectangle<int> (38, 34).withCentre ({ juce::roundToInt (c2 + widthOf ("Add a folder", 14.0f) + 28.0f), juce::roundToInt (at - 2.0f) }));
    onOff ("pictures", c2, y + dy * 3.0f, "Pictures a second", ! s.getFastPictures(), [this] (bool sixty) { settings->setFastPictures (! sixty); apply (*settings); }, { "60", "120" });
    onOff ("corners", c2 + 152.0f, y + dy * 3.0f, "Corners on bands", s.getBandCorners(), [this] (bool on) { settings->setBandCorners (on); apply (*settings); });   // (0.31.0)
    onOff ("check", c3, y, "A shape I check", s.getCheckKeeps(), [this] (bool on) { settings->setCheckKeeps (on); }, { "Is saved", "Only teaches the dice" });
    name ("Metronome sound", c3, y + dy); { juce::StringArray all; for (const char* n : triad::clicks::names) all.add (n); clickNames.colour = lit(); clickNames.set (all, s.getClickSound()); clickNames.setBounds (juce::Rectangle<float> (208.0f, 28.0f).withPosition (c3 - 14.0f, y + dy + 7.0f).toNearestInt()); }
    name ("Chains", c3, y + dy * 2.0f); word ("chainFolder", "Triad / Chains", c3, y + dy * 2.0f + 21.0f, 3, [] { TriadSettings::chainFolder().createDirectory(); TriadSettings::chainFolder().revealToUser(); }, "Show the folder");
    layoutUpdates (c2, y + dy * 2.0f, c3, y + dy * 3.0f);
}
// Whether Triad looks for updates, which one this is, and looking now (0.27.0).
void SettingsPanel::layoutUpdates (float ax, float ay, float bx, float by)
{
    using U = triad::Updater; const auto name = [&] (const S& t, float X, float Y) { words.push_back ({ t, { X, Y - 12.0f, 260.0f, 24.0f }, 12.0f, 0, -1, false }); };
    const auto word = [&] (const S& id, const S& t, float X, float Y, int style, std::function<void()> f, const S& tip) { const float ww = widthOf (t, 14.0f); if (f) spots.push_back ({ id, { X - 7.0f, Y - 14.0f, ww + 14.0f, 28.0f }, [this, f] { f(); layout(); repaint(); }, tip }); words.push_back ({ t, { X, Y - 14.0f, ww + 4.0f, 28.0f }, 14.0f, style, f ? (int) spots.size() - 1 : -1, false }); return X + ww + 18.0f; };
    if (U::isOn() && ax >= 0.0f)
    {
        const bool on = settings->getLooksForUpdates(); name ("Updates", ax, ay); const float at = word ("updates:0", "Look by itself", ax, ay + 21.0f, on ? 2 : 1, [this] { settings->setLooksForUpdates (true); updater->windowOpened(); }, "Nothing is sent"); word ("updates:1", "By hand", at, ay + 21.0f, on ? 1 : 2, [this] { settings->setLooksForUpdates (false); }, "Only when you click");
    }
    name (forSplit ? "This Triad Split" : forTime ? "This Triad Time" : "This Triad", bx, by); const float at = word ({}, TRIAD_VERSION, bx, by + 21.0f, 3, nullptr, {}); if (! U::isOn()) return;
    if (U::waiting().isNotEmpty()) { word ({}, updater->offer(), at, by + 21.0f, 2, nullptr, {}); return; }   // (installed already: this copy is only still in memory)
    const auto s = updater->getStep(); const bool plain = ! updater->getNews().any() && s != U::Step::looking && s != U::Step::loading && s != U::Step::ready;
    if (s == U::Step::newest) word ({}, "The newest", at, by + 21.0f, 0, nullptr, {});
    else if (s == U::Step::looking) word ({}, "Looking", at, by + 21.0f, 0, nullptr, {});
    else if (plain) word ("look", s == U::Step::failed ? updater->offer() : S ("Look for an update"), at, by + 21.0f, 1, [this] { updater->look(); }, "Is there a newer one");
    else word ("updateHere", updater->offer(), at, by + 21.0f, s == U::Step::loading ? 1 : 2, [this] { useUpdater(); }, updateHint());
}
void SettingsPanel::useUpdater()
{
    using U = triad::Updater; const auto s = updater->getStep(); if (s == U::Step::loading) { updater->stop(); return; } if (updater->getNews().any()) updater->get(); else updater->look();
}
S SettingsPanel::updateHint() const
{
    using U = triad::Updater; const auto s = updater->getStep(); const auto& n = updater->getNews(); if (U::waiting().isNotEmpty()) return "It is installed, a rescan is not enough"; if (s == U::Step::loading) return "Click to stop"; if (s == U::Step::ready) return "Close your DAW, then install";
    if (n.hasTriad()) return n.words.isNotEmpty() ? n.words : S ("Downloads and opens it"); return "No installer needed";
}
// ---- painting ------------------------------------------------------------------------------------------------------------------------------
void SettingsPanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.74f)); const auto f = frame(); g.setColour (juce::Colours::black); g.fillRoundedRectangle (f, 18.0f); const double t = clock(); const auto accent_ = lit(); const float top_ = f.getY();
    if (g.getClipBounds().toFloat().getY() < ruleY)
        for (size_t i = 0; i < blocks.size(); ++i)
        {
            const auto [r, at] = blocks[i]; const float over = hot == at ? 1.0f : 0.0f; const int k = (int) i;
            if (page == more) { const bool on = (k == 0) == settings->getTallSound(); drawLooks (g, r, t, k == 0, on ? 1.0f : 0.5f + 0.35f * over); g.setColour (on ? accent_ : ink (0.5f + 0.45f * over)); g.setFont (stitch::body (14.0f, true)); g.drawText (k == 0 ? "Tall" : "Short", R (r.getX(), r.getBottom() + 4.0f, r.getWidth(), 26.0f), juce::Justification::centred, false); if (on) triad::ink::drawFrame (g, R (widthOf (k == 0 ? "Tall" : "Short", 14.0f) + 12.0f, 22.0f).withCentre ({ r.getCentreX(), r.getBottom() + 17.5f }), accent_, 5.5f, 1.7f); continue; }
            const bool on = k == getChosen();
            if (page == bands)
            {
                if (k == 0) paintBands (g, t);
                const bool large = k < 3; g.setColour (on ? bandColour (k).brighter (0.25f) : ink (large ? 0.88f : 0.5f + 0.45f * over)); g.setFont (large ? stitch::light (19.0f) : stitch::body (13.0f, true)); g.drawText (S (k + 1), R (large ? r.getX() + 33.3f * (float) (1 - k) : r.getX(), top_ + (large ? largeFoot + 3.0f : smallFoot + 1.0f), r.getWidth(), 24.0f), juce::Justification::centred, false); continue;
            }
            { juce::Graphics::ScopedSaveState keep (g); juce::Path round; round.addRoundedRectangle (r, 12.0f); g.reduceClipRegion (round); paintRole (g, r, k, on, over, t); }
            g.setColour (ink (on ? 0.95f : 0.5f + 0.45f * over)); g.setFont (stitch::body (12.5f, true)); g.drawText (LookColours::roleName (k), R (r.getX() - 4.0f, r.getBottom() + 4.0f, r.getWidth() + 8.0f, 26.0f), juce::Justification::centred, false);
        }
    for (int i = 0; i < (int) bars.size(); ++i)
    {
        const auto& b = bars[(size_t) i]; const float x = b.line.getX(), y = b.line.getY(), w = b.line.getWidth(), cx = x + w * (float) (i < 3 && motors[(size_t) i].wasSent() ? places[(size_t) i] : b.value); g.setColour (ink (0.42f)); g.setFont (stitch::body (12.0f, true)); g.drawText (b.name, R (x, y - 33.0f, 200.0f, 24.0f), juce::Justification::centredLeft, false);
        auto c = b.colours; c.point1 = { x, y }; c.point2 = { x + w, y }; g.setGradientFill (c); if (cx - 15.0f > x + 2.0f) g.fillRoundedRectangle (x, y - 1.5f, cx - 15.0f - x, 3.0f, 1.5f); if (cx + 15.0f < x + w - 2.0f) g.fillRoundedRectangle (cx + 15.0f, y - 1.5f, x + w - cx - 15.0f, 3.0f, 1.5f); stitch::drawFaderCap (g, { cx, y }, 1.0f, held == i ? 1.0f : 0.0f);
    }
    g.setColour (ink (0.09f)); g.fillRect (f.getCentreX() - inner * 0.5f, ruleY, inner, 1.0f);
    for (const auto& w : words)
    {
        if (w.spot >= 0 && typing.box() != nullptr && spots[(size_t) w.spot].area.intersects (typing.box()->getBounds().toFloat())) continue;   // (typed over)
        const auto font = w.style == 4 ? stitch::light (w.size) : stitch::body (w.size, true); const auto just = w.right ? juce::Justification::centredRight : juce::Justification::centredLeft; const auto rest = w.style == 0 ? ink (0.42f) : w.style == 1 ? ink (0.6f) : w.style == 2 ? accent_ : ink (0.92f);
        if (w.spot < 0) { g.setColour (rest); g.setFont (font); g.drawText (w.text, w.area, just, false); } else lights.draw (g, w.spot, w.area, w.text, font, just, rest, accent_, w.area.getCentreX() < (float) getWidth() * 0.5f ? -1 : 1);
    }
    // Four corners round every word that is chosen (0.28.0, after Sound Stitch's 1529); not round what one clicks to do something.
    for (const auto& w : words) if (w.style == 2 && w.spot >= 0) { const auto& id = spots[(size_t) w.spot].id; if (id == "done" || id == "update" || id == "updateHere" || id == "keep" || id == "init") continue; if (typing.box() != nullptr && spots[(size_t) w.spot].area.intersects (typing.box()->getBounds().toFloat())) continue; const float ww = widthOf (w.text, w.size) * (hot == w.spot ? 1.08f : 1.0f); triad::ink::drawFrame (g, R (ww + 12.0f, w.size + 8.0f).withCentre ({ w.area.getX() + ww * 0.5f, w.area.getCentreY() + 0.5f }), accent_, 5.5f, 1.7f); }
    if (const auto r = spot ("update"); ! r.isEmpty() && updater->hasNews() && updater->getStep() == triad::Updater::Step::available) { const float breath = 0.5f + 0.5f * (float) std::sin (t * juce::MathConstants<double>::twoPi / 2.8); const P c (r.getX() - 5.0f, r.getCentreY() + 0.5f); stitch::drawGlow (g, c, 9.0f, accent_.brighter (0.2f), 0.30f + 0.35f * breath); g.setColour (accent_.brighter (0.2f)); g.fillEllipse (R (6.0f, 6.0f).withCentre (c)); }
    if (! schemeDots.isEmpty()) for (int i = 0; i < 3; ++i) { g.setColour (page == colours && forTime && ! forSplit ? (i == 0 ? currentLook().time : i == 1 ? currentLook().volume : stitch::accent()) : currentLook().bands[(size_t) i]); g.fillEllipse (R (9.0f, 9.0f).withCentre ({ schemeDots.getX() + 5.0f + 12.0f * (float) i, schemeDots.getCentreY() + 0.5f })); }
    // The three signs of the top line: a disk, an arrow back, a circle that is not quite closed.
    for (const auto& [id, kind] : { std::pair<const char*, int> { "keep", 0 }, { "revert", 1 }, { "init", 2 } }) if (const auto r = spot (id); ! r.isEmpty())
    {
        const P c (r.getX() + 12.0f, r.getCentreY()); const bool over = hot >= 0 && spots[(size_t) hot].id == id, able = kind != 1 || [&] { for (const auto& w : words) if (w.spot >= 0 && spots[(size_t) w.spot].id == "revert") return w.style == 3; return true; }(); juce::Path q; const juce::PathStrokeType line (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); g.setColour (kind == 0 && shownKept ? accent_ : ink (over ? 1.0f : able ? 0.8f : 0.4f));
        if (kind == 0) { q.addRoundedRectangle (c.x - 5.5f, c.y - 5.5f, 11.0f, 11.0f, 2.0f); q.startNewSubPath (c.x - 2.5f, c.y - 5.5f); q.lineTo (c.x - 2.5f, c.y - 2.0f); q.lineTo (c.x + 2.5f, c.y - 2.0f); q.lineTo (c.x + 2.5f, c.y - 5.5f); g.strokePath (q, line); }
        else if (kind == 1) { q.startNewSubPath (c.x - 1.0f, c.y - 5.5f); q.lineTo (c.x - 5.0f, c.y - 2.0f); q.lineTo (c.x - 1.0f, c.y + 1.5f); q.startNewSubPath (c.x - 5.0f, c.y - 2.0f); q.lineTo (c.x + 1.5f, c.y - 2.0f); q.cubicTo (c.x + 7.0f, c.y - 2.0f, c.x + 7.0f, c.y + 5.0f, c.x + 1.5f, c.y + 5.0f); g.strokePath (q, line); }
        else triad::ink::drawSign (g, "reset", c, ink (over ? 1.0f : 0.8f), accent_, 0.62f);
    }
    if (naming && typing.box() != nullptr) { const auto b = typing.box()->getBounds().toFloat(); stitch::drawPen (g, { b.getX() - 9.0f, b.getCentreY() }, accent_, 1.0f, -1.0); }
    for (const auto& a : arrows) { const auto c = a.area.getCentre(); const float d = (float) a.way * 2.6f; juce::Path p; if (a.way == 0) { p.startNewSubPath (c.x - 4.0f, c.y - 2.0f); p.lineTo (c.x, c.y + 2.0f); p.lineTo (c.x + 4.0f, c.y - 2.0f); } else { p.startNewSubPath (c.x - d, c.y - 5.0f); p.lineTo (c.x + d, c.y); p.lineTo (c.x - d, c.y + 5.0f); } g.setColour (ink (hot == a.spot ? 0.95f : 0.55f)); g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
}
// The first three large, side by side as they are in the window, the seven others small under them; each breathes on its own.
void SettingsPanel::paintBands (juce::Graphics& g, double t) const
{
    const auto f = frame(); const float x = f.getCentreX() - inner * 0.5f, top = f.getY(); std::vector<triad::signs::Mound> large, small;
    for (int i = 0; i < 10; ++i)
    {
        const bool main = i < 3, on = i == band; const float over = hot >= 0 && spots[(size_t) hot].id == "colour:" + S (i) ? 1.0f : 0.0f, high = main ? largeHigh : smallHigh; auto& to = main ? large : small;
        const float light = on ? 0.95f : main ? 0.62f + 0.18f * over : 0.46f + 0.24f * over; to.push_back ({ main ? x + 50.0f + 720.0f * ((float) i + 0.5f) / 3.0f : x + inner * ((float) i - 2.5f) / 7.0f, main ? 215.0f : 100.0f, high * (0.80f + 0.16f * (float) std::sin (t * 2.6 - i * 1.1)), bandColour (i), light, light * 0.09f, on ? 0.95f : 0.0f });
    }
    triad::signs::drawMounds (g, R::leftTopRightBottom (f.getX() + 4.0f, top + largeFoot - largeHigh - 2.0f, f.getRight() - 4.0f, top + largeFoot), large); triad::signs::drawMounds (g, R::leftTopRightBottom (f.getX() + 4.0f, top + smallFoot - smallHigh - 2.0f, f.getRight() - 4.0f, top + smallFoot), small);
}
void SettingsPanel::paintRole (juce::Graphics& g, R r, int i, bool on, float over, double) const
{
    const auto& l = currentLook(); const auto m = r.getCentre(); const auto acc = stitch::accent(); g.setColour (i == 0 ? l.page[0] : i == 3 || i == 4 || i > 6 ? stitch::display() : juce::Colour (0xff0b0b0e)); g.fillRect (r); g.setColour (ink (on ? 0.06f : 0.035f * over)); g.fillRect (r);
    const auto wave = [&] (float y, juce::Colour c, float h, float w) { juce::Path p; for (int k = 0; k <= 60; ++k) { const float u = (float) k / 60.0f; const P z (r.getX() + 12.0f + u * (r.getWidth() - 24.0f), y - h * std::exp (-u * 1.5f) * std::sin (u * 24.0f)); if (k) p.lineTo (z); else p.startNewSubPath (z); } g.setColour (c); g.strokePath (p, juce::PathStrokeType (w)); };
    const auto word = [&] (const char* t, float y, float size, juce::Colour c, bool thin) { g.setColour (c); g.setFont (thin ? stitch::light (size) : stitch::body (size, true)); g.drawText (t, R (r.getWidth(), size * 1.6f).withCentre ({ m.x, y }), juce::Justification::centred, false); };
    if (i == 0) for (int k = 0; k < 3; ++k) wave (r.getY() + 28.0f + 28.0f * (float) k, bandColour (k), 11.0f, 1.3f);
    if (i == 1) { const auto q = R (r.getWidth() - 26.0f, 66.0f).withCentre (m); g.setColour (l.page[1]); g.fillRoundedRectangle (q, 8.0f); for (int k = 0; k < 3; ++k) { g.setColour (k == 1 ? acc : ink (0.8f)); g.fillRoundedRectangle (q.getX() + 10.0f, q.getY() + 15.0f + 16.0f * (float) k, k == 1 ? 36.0f : 28.0f, 4.0f, 2.0f); } }
    if (i == 2) { stitch::drawKnob (g, { m.x, m.y - 12.0f }, 17.0f, 0.62f, acc, 0.0f); stitch::drawFaderCap (g, { m.x, r.getBottom() - 20.0f }, 0.8f, 0.0f); }
    if (i == 3) wave (m.y, acc.brighter (0.2f), 26.0f, 1.6f);
    if (i == 4) { g.setColour (stitch::gridInk().withAlpha (0.16f)); for (int k = 1; k < 4; ++k) { g.fillRect (r.getX() + r.getWidth() * (float) k / 4.0f, r.getY(), 1.0f, r.getHeight()); g.fillRect (r.getX(), r.getY() + r.getHeight() * (float) k / 4.0f, r.getWidth(), 1.0f); } wave (m.y, ink (0.9f), 0.0f, 1.5f); }
    if (i == 5) { word ("Aa", m.y - 10.0f, 34.0f, ink (0.95f), true); word ("Mix", m.y + 24.0f, 12.0f, ink (0.95f), false); }
    if (i == 6) { word ("Bands", m.y - 22.0f, 13.0f, acc.brighter (0.15f), false); word ("LFO", m.y, 13.0f, ink (0.5f), false); word ("Matrix", m.y + 22.0f, 13.0f, ink (0.5f), false); }
    if (i > 6)
    {
        juce::Path p; const float x = r.getX() + 12.0f, w = r.getWidth() - 24.0f, top = r.getY() + 26.0f, low = r.getBottom() - 26.0f; p.startNewSubPath (x, top);
        if (i == 7) { p.lineTo (x + w * 0.5f, low); p.lineTo (x + w * 0.5f, top); p.lineTo (x + w, low); } else { p.lineTo (x + w * 0.4f, top); p.lineTo (x + w * 0.4f, low); p.lineTo (x + w * 0.6f, low); p.lineTo (x + w * 0.6f, top); p.lineTo (x + w, top); }
        g.setColour (l.role (i)); g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}
// ---- the mouse, the keys --------------------------------------------------------------------------------------------------------------------
int SettingsPanel::find (P p) const { for (int i = 0; i < (int) spots.size(); ++i) if (spots[(size_t) i].area.contains (p)) return i; return -1; }
int SettingsPanel::barAt (P p) const { for (int i = 0; i < (int) bars.size(); ++i) if (bars[(size_t) i].line.withSizeKeepingCentre (barWidth + 30.0f, 26.0f).contains (p)) return i; return -1; }
R SettingsPanel::spot (const S& id) const { for (const auto& s : spots) if (s.id == id) return s.area; return {}; }
juce::StringArray SettingsPanel::spotNames() const { juce::StringArray n; for (const auto& s : spots) n.add (s.id); return n; }
bool SettingsPanel::press (const S& id) { const LookScope scope (owner); if (id != "init") sure = false; for (const auto& s : spots) if (s.id == id) { const auto f = s.click; if (f) f(); return true; } if (id.startsWith ("preset:") && lookPresetNames().contains (id.substring (7))) { use (lookPreset (id.substring (7)), true); chooseColour (getChosen()); return true; } return false; }   // (a scheme by its name, as a click in the panel)
void SettingsPanel::setBar (int i, double v, bool finished) { const LookScope scope (owner); if (! juce::isPositiveAndBelow (i, (int) bars.size())) return; const auto f = bars[(size_t) i].set; f (juce::jlimit (0.0, 1.0, v), finished); layout(); repaint(); }
void SettingsPanel::mouseMove (const juce::MouseEvent& e)
{
    const int i = find (e.position), b = barAt (e.position); setMouseCursor (i >= 0 || b >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (i != hot) { hot = i; lights.over (i); repaint(); } stitch::setHint (*this, i >= 0 ? spots[(size_t) i].hint : b >= 0 ? S ("Drag, right-click to type") : S());
}
void SettingsPanel::mouseExit (const juce::MouseEvent&) { if (hot >= 0) { hot = -1; lights.over (-1); repaint(); } }
void SettingsPanel::mouseDown (const juce::MouseEvent& e)
{
    const LookScope scope (owner);
    typing.close(); naming = false; if (const int b = barAt (e.position); b >= 0)
    {
        if (e.mods.isPopupMenu()) { const auto& r = bars[(size_t) b]; typing.open (*this, juce::Rectangle<int> (60, 22).withCentre ({ juce::roundToInt (r.line.getRight() - 30.0f), juce::roundToInt (r.line.getY() - 22.0f) }), S (juce::roundToInt (r.value * 100.0)), lit(), juce::Justification::centredRight, [this, b] (const S& t) { double v = 0.0; if (triad::stitch::typedNumber (t, v)) setBar (b, v / 100.0, true); }); return; }
        held = b; mouseDrag (e); return;
    }
    const int i = find (e.position);
    if (i < 0) { if (! frame().contains (e.position)) close(); return; }
    lights.press (i); press (S (spots[(size_t) i].id));
}
void SettingsPanel::mouseDrag (const juce::MouseEvent& e) { if (held >= 0) setBar (held, (e.position.x - bars[(size_t) held].line.getX()) / barWidth, false); }
void SettingsPanel::mouseUp (const juce::MouseEvent&) { if (held < 0) return; const int b = held; held = -1; setBar (b, bars[(size_t) b].value, true); }
bool SettingsPanel::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey) { close(); return true; }
    if (k == juce::KeyPress::tabKey) { setPage (page == more ? (forTime && ! forSplit ? colours : bands) : (Page) (page + 1)); return true; }
    return false;
}
// The panel with every color scheme (0.31.0): Triad's, then one's own; what is mixed by hand and not saved stands there too, so that one can go back to it.
void SettingsPanel::openSchemes()
{
    const LookScope scope (owner); const auto now = currentLook(); SchemeChooser::Part triads { "Triad", {} }, mine { "My schemes", {} }; auto worn = now.name; for (const auto& n : lookPresetNames()) (isOwnLookPreset (n) ? mine : triads).items.push_back ({ n, lookPreset (n), isOwnLookPreset (n) }); bool known = false; for (const auto* p : { &triads, &mine }) for (const auto& i : p->items) known = known || i.name == now.name; if (! known) for (const auto* p : { &triads, &mine }) for (const auto& i : p->items) if (! known && i.look.sameColours (now)) { known = true; worn = i.name; }   // (renamed or saved under another name since: it is still this one)
    if (! known) { auto l = now; l.name = "Custom"; mine.items.insert (mine.items.begin(), { "Custom", l, false }); } typing.close(); schemes.open ({ triads, mine }, known ? worn : S ("Custom"));
}
// The window behind the settings, in other colours: everything that stands under this panel is drawn once, small.
juce::Image SettingsPanel::pictureIn (const LookColours& l, int width, int height)
{
    auto* behind = getParentComponent(); if (behind == nullptr || behind->getWidth() <= 0 || width < 8 || height < 8) return {}; juce::Image im (juce::Image::RGB, width, height, true); const LookScope scope (owner);
    {
        const TryLook other (l); if (window.takeColours) window.takeColours(); juce::Graphics g (im); g.fillAll (currentPalette.background); g.addTransform (juce::AffineTransform::scale ((float) width / (float) behind->getWidth(), (float) height / (float) behind->getHeight())); behind->paint (g);
        for (auto* c : behind->getChildren()) { if (c == this) break; if (! c->isVisible() || c->getProperties().contains ("notInPictures")) continue; juce::Graphics::ScopedSaveState keep (g); if (c->isTransformed()) g.addTransform (c->getTransform()); g.setOrigin (c->getPosition()); g.reduceClipRegion (c->getLocalBounds()); c->paintEntireComponent (g, false); }
    }
    if (window.takeColours) window.takeColours(); return im;
}
void SettingsPanel::typeName()
{
    const LookScope scope (owner);
    naming = true;
    // (right where the word was: a name, Return, saved)
    const auto now = currentLook().name; const auto r = spot ("save");
    typing.open (*this, r.withLeft (r.getX() - 40.0f).toNearestInt().reduced (0, 2), isOwnLookPreset (now) ? now : S ("My colors"), lit(), juce::Justification::centredRight, [this] (const S& t) { const LookScope mine (owner); if (t.trim().isNotEmpty() && saveLookPreset (t.trim(), currentLook())) { auto l = currentLook(); l.name = t.trim(); use (l, true); } });
}
void SettingsPanel::typeHex()
{
    const LookScope scope (owner);
    naming = false;
    typing.open (*this, hexArea.expanded (6.0f, 0.0f).toNearestInt(), chosenColour().toDisplayString (false), lit(), juce::Justification::centredRight, [this] (const S& t) { const auto h = t.retainCharacters ("0123456789abcdefABCDEF"); if (h.length() == 6) { setColour (juce::Colour::fromString ("ff" + h), true); chooseColour (getChosen()); } });
}
void SettingsPanel::sendBars()
{
    S which; for (const auto& b : bars) which << b.name << "/"; const bool same = which == goalsOf && isShowing(); goalsOf = which;
    for (size_t i = 0; i < 3 && i < bars.size(); ++i)
    {
        const double to = bars[i].value; if (! same || held >= 0) { motors[i].stop(); goals[i] = places[i] = to; continue; }   // (another page, or in the hand)
        if (std::abs (to - goals[i]) < 1.0e-4) continue; const double from = motors[i].wasSent() ? places[i] : goals[i]; goals[i] = to; places[i] = from; motors[i].send (from, to);
    }
}
void SettingsPanel::drive()
{
    bool any = false; for (size_t i = 0; i < 3; ++i) if (motors[i].wasSent()) { any = true; if (motors[i].isDriving()) places[i] = motors[i].at(); else { motors[i].stop(); places[i] = goals[i]; } }
    if (any && ! bars.empty()) { const float y = bars[0].line.getY(); const auto f = frame(); repaint (f.withTop (y - 18.0f).withBottom (y + 18.0f).getSmallestIntegerContainer()); }
}
void SettingsPanel::timerCallback()
{
    if (! isShowing()) return; if (shownKept && clock() - keptAt >= 1.6) { layout(); repaint(); } if (shownStep != (int) updater->getStep() || shownOffer != updater->offer()) { layout(); repaint(); }
    const auto f = frame(); if (held < 0) repaint (f.withBottom (f.getY() + (page == more ? 292.0f : 262.0f)).withTrimmedTop (70.0f).getSmallestIntegerContainer());
    if (updater->hasNews()) if (const auto r = spot ("update"); ! r.isEmpty()) repaint (r.expanded (16.0f, 6.0f).getSmallestIntegerContainer());
    if (page == more && window.progress && ++progressAt > 15.0) { progressAt = 0.0; if (const auto p = window.progress(); p != shownProgress) { shownProgress = p; layout(); repaint(); } }
}
