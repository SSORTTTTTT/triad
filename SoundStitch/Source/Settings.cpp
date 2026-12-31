// V12: the settings. A box in front of the plug-in; everything on it is a word that lights up, a slider or a picture (no boxes, no buttons)
#include "Panels.h"
#include "Hints.h"
#include "PluginProcessor.h"
#include "NightIcons.h"
#include "NewDot.h"

namespace ss::ui
{
namespace
{
using R = juce::Rectangle<float>; using P = juce::Point<float>; using S = juce::String;
const juce::StringArray keys { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
constexpr int sizesPct[] { 75, 85, 100, 125, 150 };
double clock_() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
constexpr float boxW = 1060.0f, boxH = 900.0f;
int sizeNow() { const int p = juce::roundToInt (prefs().getDoubleValue ("scale", 0.85) * 100.0); int best = 0; for (int i = 0; i < 5; ++i) if (std::abs (sizesPct[i] - p) < std::abs (sizesPct[best] - p)) best = i; return best; }
void pref (const char* name, const juce::var& v) { prefs().setValue (name, v); prefs().saveIfNeeded(); }
juce::Colour hsvC (float h, float s, float v) { return juce::Colour::fromHSV (h, s, v, 1.0f); }
}
int newSounds() { return prefs().getBoolValue ("tuneNew", true) ? 0 : 1; }

SettingsOverlay::SettingsOverlay (Context& c, std::function<void (float)> s) : ctx (c), setScale (std::move (s))
{
    onMenu (*this); addChildComponent (lightsPanel); lightsPanel.onChoose = [this] (int k) { pref ("mutateLight", mutate::lightName (k)); layout(); repaint(); };
    done.setVisible (false); soundsBefore = soundColours(); nightBefore = nightColours(); presetBefore = currentColourPreset();
    signature.setFont (body (15.0f, true)); signature.setText (prefs().getValue ("signature"), false); signature.setTextToShowWhenEmpty ("Type it", paper().withAlpha (0.35f)); signature.setIndents (0, 3); signature.setBorder ({});
    for (auto id : { juce::TextEditor::backgroundColourId, juce::TextEditor::outlineColourId, juce::TextEditor::focusedOutlineColourId, juce::TextEditor::shadowColourId }) signature.setColour (id, juce::Colours::transparentBlack);
    signature.onTextChange = [this] { pref ("signature", signature.getText()); layout(); repaint(); }; signature.onReturnKey = signature.onEscapeKey = [this] { grabKeyboardFocus(); };
    signature.setTooltip ("Goes on the end of every exported name, exactly as typed: (SSORT), Thomas Ross ..."); addAndMakeVisible (signature); setWantsKeyboardFocus (true); versions->addChangeListener (this); choose (0);
}
SettingsOverlay::~SettingsOverlay() { versions->removeChangeListener (this); stopTimer(); if (dirty) prefs().saveIfNeeded(); }
juce::Rectangle<float> SettingsOverlay::frame() const { return R (boxW, boxH).withCentre (getLocalBounds().toFloat().getCentre()).withY (juce::jmax (8.0f, std::round (((float) getHeight() - boxH) * 0.5f + 18.0f))); }
juce::Colour SettingsOverlay::chosenColour() const { if (! more) return soundColours()[chosenSound]; const auto c = nightColours()[chosenRest]; return c.isTransparent() ? accent() : c; }
void SettingsOverlay::choose (int i) { if (more) chosenRest = i; else chosenSound = i; hex.reset(); chosenColour().getHSB (hsv[0], hsv[1], hsv[2]); if (getWidth() > 0) layout(); repaint(); }
void SettingsOverlay::setChosen (juce::Colour c, bool finished)
{
    if (more) { auto n = nightColours(); n[chosenRest] = c; applyNight (n, false); }
    else { auto s = soundColours(); (chosenSound == 0 ? s.a : chosenSound == 1 ? s.b : s.c) = c; soundColours() = s; }
    colourChanged (finished);
}
// every step of a drag is seen at once; it is written down, and the whole page told, when the drag is over
void SettingsOverlay::colourChanged (bool finished)
{
    if (finished) { applyColours (soundColours(), dirty || currentColourPreset().isEmpty() ? S ("Custom") : currentColourPreset()); applyNight (nightColours()); if (auto* lf = dynamic_cast<StitchLook*> (&getLookAndFeel())) lf->applyLook(); if (auto* top = getTopLevelComponent()) top->sendLookAndFeelChange(); }
    signature.applyColourToAllText (paper().withAlpha (0.92f)); if (ctx.refresh) ctx.refresh(); layout(); if (auto* p = getParentComponent()) p->repaint(); else repaint();
}
void SettingsOverlay::menu (juce::StringArray items, int ticked, juce::Rectangle<float> under, std::function<void (int)> then)
{
    juce::PopupMenu m; menuColour() = accent(); for (int i = 0; i < items.size(); ++i) m.addItem (i + 1, items[i], true, i == ticked); const auto at = under.toNearestInt(); if (menuForTests) { menuForTests (m, at, then); return; }
    juce::Component::SafePointer<SettingsOverlay> safe (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (at)).withMinimumWidth (juce::jmax (120, at.getWidth())), [safe, then] (int r) { if (safe != nullptr && r > 0) then (r - 1); });
}
void SettingsOverlay::savePreset()
{
    auto* w = question (*this, "Save colours", "All the colours, to use again."); w->addTextEditor ("name", colourPresetNames().contains (currentColourPreset()) && ! S ("Sound Blend Neon Ice Ember").contains (currentColourPreset()) ? currentColourPreset() : S ("My colours")); if (night()) typeLook (*w->getTextEditor ("name"), soundColours().c, juce::Justification::centredLeft, menuBack()); w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<SettingsOverlay> safe (this); w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r) { if (r != 1 || safe == nullptr) return; const auto n = w->getTextEditorContents ("name").trim(); if (n.isNotEmpty() && ! saveColourPreset (n)) say (*safe, "That name belongs to a preset that comes with Sound Stitch. Choose another one."); safe->dirty = false; safe->layout(); safe->repaint(); }), true);
}
void SettingsOverlay::typeHex()
{
    int k = -1; for (size_t i = 0; i < spots.size(); ++i) if (spots[i].id == "hex") k = (int) i; if (k < 0) return; hex = std::make_unique<juce::TextEditor>(); hex->setFont (body (13.0f, true)); if (night()) typeLook (*hex, soundColours().c, juce::Justification::centredRight, display()); hex->setJustification (juce::Justification::centredRight); hex->setText ("#" + chosenColour().toDisplayString (false), false); hex->setBorder ({}); hex->setIndents (2, 3);
    hex->setColour (juce::TextEditor::backgroundColourId, display()); for (auto id : { juce::TextEditor::outlineColourId, juce::TextEditor::focusedOutlineColourId, juce::TextEditor::shadowColourId }) hex->setColour (id, juce::Colours::transparentBlack);
    addAndMakeVisible (*hex); hex->setBounds (spots[(size_t) k].r.toNearestInt()); hex->grabKeyboardFocus(); hex->selectAll(); juce::Component::SafePointer<SettingsOverlay> safe (this);
    auto finish = [safe] (bool use) { juce::MessageManager::callAsync ([safe, use] { if (safe == nullptr || safe->hex == nullptr) return; const auto t = safe->hex->getText().retainCharacters ("0123456789abcdefABCDEF"); safe->hex.reset(); if (use && t.length() == 6) { const auto c = juce::Colour::fromString ("ff" + t); if (c != safe->chosenColour()) { c.getHSB (safe->hsv[0], safe->hsv[1], safe->hsv[2]); safe->dirty = true; safe->setChosen (c, true); } } safe->repaint(); }); };
    hex->onReturnKey = [finish] { finish (true); }; hex->onFocusLost = [finish] { finish (true); }; hex->onEscapeKey = [finish] { finish (false); };
}

// ---- where everything is, and what a click does ----
void SettingsOverlay::layout()
{
    spots.clear(); words.clear(); arrows.clear(); blocks.clear(); diceSpot = undoSpot = -1; const auto b = frame(); const float x = b.getX() + 40.0f, w = boxW - 80.0f, top = b.getY(), col = 334.0f;
    auto width = [] (const S& t, float size) { return juce::GlyphArrangement::getStringWidth (body (size, true), t); };
    auto spot = [&] (S id, R r, std::function<void()> f, S tip = {}) { spots.push_back ({ id, r, std::move (f), tip }); return (int) spots.size() - 1; };
    auto say_ = [&] (const S& t, float X, float y, float size, int style, int sp = -1) { const float ww = style == 5 ? 200.0f : width (t, size) + 6.0f; words.push_back ({ t, R (X, y - 14.0f, ww, 28.0f), size, style, sp }); return X + ww; };
    // a row of words to choose from
    auto choice = [&] (const S& id, float X, float y, const juce::StringArray& t, int on, std::function<void (int)> f, const juce::StringArray& tips = {}, float size = 15.0f, float gap = 18.0f)
    { for (int i = 0; i < t.size(); ++i) { const float ww = width (t[i], size); const int sp = spot (id + ":" + S (i), R (X - 7.0f, y - 14.0f, ww + 14.0f, 28.0f), [this, f, i] { f (i); layout(); repaint(); }, tips[i]); say_ (t[i], X, y, size, i == on ? 2 : 1, sp); X += ww + 6.0f + gap; } return X; };
    // one word with an arrow on each side; a click on the word opens the list
    auto stepper = [&] (const S& id, float X, float y, float ww, const juce::StringArray& t, int on, std::function<void (int)> f, const S& tip) { const int n = t.size(); auto go = [this, f] (int i) { f (i); layout(); repaint(); }; arrows.push_back ({ R (X, y - 14, 26, 28), -1.0f, spot (id + ":back", R (X, y - 14, 26, 28), [go, on, n] { go ((on + n - 1) % n); }, tip) }); arrows.push_back ({ R (X + ww - 26, y - 14, 26, 28), 1.0f, spot (id + ":next", R (X + ww - 26, y - 14, 26, 28), [go, on, n] { go ((on + 1) % n); }, tip) }); const R m (X + 28, y - 14, ww - 56, 28); words.push_back ({ t[on], m, 15.0f, 3, spot (id, m, [this, t, on, m, go] { menu (t, on, m, go); }, tip), juce::Justification::centred }); };
    auto name = [&] (const S& t, float X, float y) { say_ (t, X, y, 12.5f, 0); };
    // ---- the head: which colours ----
    say_ ("Settings", x, top + 42.0f, 27.0f, 5); choice ("tab", x + 150.0f, top + 45.0f, { "Sounds", "Additional colours" }, more ? 1 : 0, [this] (int i) { if (more == (i == 1)) return; more = i == 1; choose (more ? chosenRest : chosenSound); }, { "The colours of Sound A, Sound B and the combined sound", "The page, the menus, the knobs, the text ..." }, 15.0f, 20.0f);
    float left = x + w; { const float ww = width ("Done", 16.0f); const R r (x + w - ww - 8.0f, top + 26.0f, ww + 14.0f, 32.0f); words.push_back ({ "Done", r, 16.0f, 2, spot ("done", r, [this] { if (onClose) onClose(); }), juce::Justification::centred }); left = r.getX(); }
    // V16: which one this is and, left of Done, the word that gets a newer one (or looks for one)
    newDotAt = {}; shownOffer = versions->offer(); if (NewVersion::isOn())
    {
        using V = NewVersion; const auto s = versions->getStep(); const auto& n = versions->getNews(); const float y = top + 42.0f; const bool plain = s == V::Step::looking || s == V::Step::newest;
        const S t = s == V::Step::newest ? (n.isHere ? n.name + " is installed" : S ("The newest")) : shownOffer.isEmpty() ? S ("Look for an update") : shownOffer; const float ww = width (t, 14.5f), X = left - 26.0f - ww;
        say_ (t, X, y, 14.5f, plain ? 0 : ! n.any() ? 1 : s == V::Step::loading ? 4 : 2, plain ? -1 : spot ("update", R (X - 7.0f, y - 14.0f, ww + 14.0f, 28.0f), [this] { useNewVersion(); }, versions->hint()));
        if (n.any() && s == V::Step::available) newDotAt = { X - 12.0f, y + 0.5f }; else if (! n.any()) { const auto v = V::mine(); say_ (v, X - 14.0f - width (v, 14.5f), y, 14.5f, 0); }
    }
    const float by = top + 76.0f; const int n = more ? (int) NightColours::count : 3; const float gp = more ? 14.0f : 22.0f, bw = (w - gp * (float) (n - 1)) / (float) n, bh = more ? 176.0f : 206.0f;
    for (int i = 0; i < n; ++i) { static const char* sn[] { "Sound A", "Sound B", "Combined" }; const R r (x + (bw + gp) * (float) i, by, bw, bh); const S t = more ? nightRoleName (i) : sn[i]; const int sp = spot ("colour:" + S (i), r.withBottom (r.getBottom() + 32.0f), [this, i] { choose (i); }); blocks.push_back ({ r, sp }); words.push_back ({ t, R (r.getX() - 6, r.getBottom() + 3.0f, bw + 12, 26), more ? 13.0f : 15.0f, i == (more ? chosenRest : chosenSound) ? 6 : 1, sp, juce::Justification::centred }); }
    // ---- one colour in three sliders ----
    const float sy = top + 306.0f + 62.0f; static const char* cn[] { "Colour", "Strength", "Brightness" }; for (int k = 0; k < 3; ++k) { bars[(size_t) k] = R (x + col * (float) k, sy - 11.0f, 312.0f, 22.0f); name (cn[k], x + col * (float) k, sy - 22.0f); spot ("bar:" + S (k), bars[(size_t) k].expanded (8, 4), nullptr, k == 0 ? "Which colour" : k == 1 ? "How strong it is" : "How bright it is"); }
    { const S t = "#" + chosenColour().toDisplayString (false); const float ww = width (t, 13.0f) + 10.0f; R r (x + w - ww, sy - 37.0f, ww, 21.0f); words.push_back ({ t, r, 13.0f, 1, spot ("hex", r, [this] { typeHex(); }, "Click to type a colour, e.g. #E4574E"), juce::Justification::centredRight });
      const auto was = more ? nightBefore[chosenRest] : soundsBefore[chosenSound]; if (was != (more ? nightColours()[chosenRest] : soundColours()[chosenSound])) { undoAt = R (22, 22).withCentre ({ r.getX() - 14.0f, r.getCentreY() }); undoSpot = spot ("undo", undoAt.expanded (3), [this] { if (more) { auto q = nightColours(); q[chosenRest] = nightBefore[chosenRest]; applyNight (q, false); } else { auto q = soundsBefore[chosenSound]; auto a = soundColours(); (chosenSound == 0 ? a.a : chosenSound == 1 ? a.b : a.c) = q; soundColours() = a; } chosenColour().getHSB (hsv[0], hsv[1], hsv[2]); colourChanged (true); }, "Back to how it was when you opened the settings"); } }
    // ---- presets, Randomize, Make legible, Save as preset ----
    const float py = top + 364.0f + 62.0f; float tx = x + w; const char* tn[] { "Save as preset", "Make legible", "Randomize" }; const char* tips[] { "Keep all the colours under a name", "So everything can be read: colours move away from what is behind them, only as far as needed", "Three new colours that go together" };
    const std::function<void()> tf[] { [this] { savePreset(); }, [this] { auto s = soundColours(); auto q = nightColours(); makeLegible (s, q, ! more, more); if (s.a == soundColours().a && s.b == soundColours().b && s.c == soundColours().c && q == nightColours()) return; soundColours() = s; applyNight (q, false); dirty = true; chosenColour().getHSB (hsv[0], hsv[1], hsv[2]); colourChanged (true); },
                                       [this] { spinFrom = clock_(); startTimerHz (30); auto& r = juce::Random::getSystemRandom(); if (more) applyNight (randomNight (r), false); else soundColours() = randomSounds (r); dirty = true; chosenColour().getHSB (hsv[0], hsv[1], hsv[2]); colourChanged (true); } };
    for (int k = 0; k < 3; ++k) { const float ww = width (tn[k], 14.5f), lead = k == 2 ? 26.0f : 0.0f; tx -= ww + lead; const R r (tx - 7, py - 14, ww + lead + 14, 28); const int sp = spot (k == 0 ? "save" : k == 1 ? "legible" : "random", r, tf[k], k == 2 && more ? S ("New colours for the page that go together") : S (tips[k])); say_ (tn[k], tx + lead, py, 14.5f, 4, sp); if (k == 2) { dice = R (15, 15).withCentre ({ tx + 8.0f, py }); diceSpot = sp; } tx -= 28.0f; }
    {
        auto all = colourPresetNames(); const auto now = currentColourPreset(); float X = x; const float end = tx - 40.0f; auto use = [this] (const S& q) { applyColours (colourPreset (q), q); applyNight (nightPreset (q), false); dirty = false; chosenColour().getHSB (hsv[0], hsv[1], hsv[2]); colourChanged (true); };
        int shown = 0; for (float at = x; shown < all.size(); ++shown) { at += width (all[shown], 14.5f) + 22.0f; if (at > end) break; } if (shown < all.size()) shown = juce::jmax (1, shown - 1);
        for (int i = 0; i < shown; ++i) { const S q = all[i]; const float ww = width (q, 14.5f); say_ (q, X, py, 14.5f, q == now ? 2 : 1, spot ("preset:" + q, R (X - 7, py - 14, ww + 14, 28), [use, q] { use (q); }, i > 3 ? S ("Right-click to take it away") : S())); X += ww + 22.0f; }
        if (shown < all.size()) { juce::StringArray rest; for (int i = shown; i < all.size(); ++i) rest.add (all[i]); const R r (X - 7, py - 14, width ("More", 14.5f) + 14, 28); say_ ("More", X, py, 14.5f, rest.contains (now) ? 2 : 1, spot ("presets", r, [this, rest, now, r, use] { menu (rest, rest.indexOf (now), r, [rest, use] (int i) { use (rest[i]); }); })); }
    }
    // ---- the options ----
    auto& pr = ctx.proc; const auto& st = pr.getSettings(); auto row = [&] (int i, float off = 0) { return top + 497.0f + 54.0f * (float) i + off; }; const float c1 = x, c2 = x + col, c3 = x + col * 2.0f, dy = 21.0f;
    name ("New sounds", c1, row (0)); choice ("new", c1, row (0, dy), { "Auto tuning", "As loaded" }, newSounds(), [] (int i) { pref ("tuneNew", i == 0); }, { "Every sound you load is tuned to the key", "Sounds load as they are" });
    if (NewVersion::isOn()) { name ("Updates", c1, row (1)); choice ("updates", c1, row (1, dy), { "Look by itself", "By hand" }, NewVersion::looksByItself() ? 0 : 1, [this] (int k) { NewVersion::setLooksByItself (k == 0); if (k == 0) versions->windowOpened(); }, { "At most twice a day", "Only when you click" }); }
    name ("Key", c1, row (2)); stepper ("key", c1 - 8, row (2, dy), 110, keys, st.keyNote, [this] (int k) { ctx.edit ([k] (Settings& q) { q.keyNote = k; }); }, "The key sounds are tuned to");
    name ("Octave", c1, row (3)); choice ("octave", c1, row (3, dy), { "Nearest", "C1", "C2" }, st.octave, [this] (int k) { ctx.edit ([k] (Settings& q) { q.octave = k; }); }, { "The octave nearest to the sound", "Always round C1", "Always round C2" });
    name ("Tuning", c1, row (4)); choice ("tuning", c1, row (4, dy), { "To the cent", "Whole semitones" }, st.wholeSemis ? 1 : 0, [this] (int k) { pref ("wholeSemis", k == 1); ctx.edit ([k] (Settings& q) { q.wholeSemis = k == 1; }); }, { "Exactly on the key", "Only whole steps: a sound that is in tune stays as it is" });
    name ("A note plays", c2, row (0)); choice ("note", c2, row (0, dy), { "While held", "To the end" }, pr.gate.load() ? 0 : 1, [this] (int k) { ctx.proc.gate = k == 0; });
    name ("Cuts", c2, row (1)); choice ("cuts", c2, row (1, dy), { "Snap to zero", "Free" }, st.snapZero ? 0 : 1, [this] (int k) { ctx.edit ([k] (Settings& q) { q.snapZero = k == 0; }); }, { "Cuts land where the wave crosses zero: no clicks", "Cuts land exactly where you put them" });
    name ("Output of a new sound", c2, row (2)); choice ("output", c2, row (2, dy), { "Soft clip", "Normalize", "Leave as is" }, juce::jlimit (0, 2, prefs().getIntValue ("defaultLevel", 2)), [] (int k) { pref ("defaultLevel", k); }, { "Peaks are rounded off below 0 dB", "The loudest point is put just below 0 dB", "Nothing is changed" });
    name ("Opens in", c2, row (3)); choice ("opens", c2, row (3, dy), { "Simple", "Advanced" }, prefs().getBoolValue ("simpleDefault", true) ? 0 : 1, [this] (int k) { pref ("simpleDefault", k == 0); if (ctx.setSimple) ctx.setSimple (k == 0); });
    { juce::StringArray sz; for (int z : sizesPct) sz.add (S (z) + " %"); name ("Window", c2, row (4)); stepper ("window", c2 - 8, row (4, dy), 120, sz, sizeNow(), [this] (int k) { pref ("scale", sizesPct[k] / 100.0); if (setScale) setScale ((float) sizesPct[k] / 100.0f); }, "How big the window is"); }
    {
        const auto f = saveFolder(); const bool custom = prefs().getValue ("saveFolder").isNotEmpty(); name ("Folder", c3, row (0)); float X = c3 + 312.0f; auto word = [&] (const S& t, const S& id, std::function<void()> fn, const S& tip) { const float ww = width (t, 14.0f); X -= ww; say_ (t, X, row (0, dy), 14.0f, 1, spot (id, R (X - 7, row (0, dy) - 14, ww + 14, 28), std::move (fn), tip)); X -= 20.0f; };
        word ("Change", "folder", [this] { chooser = std::make_unique<juce::FileChooser> ("Where Save sound opens", saveFolder()); juce::Component::SafePointer<SettingsOverlay> safe (this); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [safe] (const juce::FileChooser& fc) { if (safe == nullptr || fc.getResult() == juce::File()) return; pref ("saveFolder", fc.getResult().getFullPathName()); safe->layout(); safe->repaint(); }); }, "Choose where Save sound opens"); if (custom) word ("Reset", "folderReset", [this] { prefs().removeValue ("saveFolder"); prefs().saveIfNeeded(); layout(); repaint(); }, "Back to Music / Sound Stitch / Exports");
        words.push_back ({ f.getParentDirectory().getFileName() + " / " + f.getFileName(), R (c3, row (0, dy) - 14, X + 6.0f - c3, 28), 15.0f, 3, spot ("path", R (c3, row (0, dy) - 14, X + 6.0f - c3, 28), [f] { f.createDirectory(); f.revealToUser(); }, f.getFullPathName()) });
    }
    { juce::StringArray q; for (auto* z : exportFormatNames) q.add (z); name ("Quality", c3, row (1)); stepper ("quality", c3 - 8, row (1, dy), 256, q, juce::jlimit (0, 6, exportFormatId (pr) - 1), [this] (int k) { applyExportFormat (ctx.proc, k + 1); pref ("exportFormat", k + 1); if (ctx.refresh) ctx.refresh(); }, "How Export writes it. What you drag is always exactly what you hear"); }
    name ("Double quality while rendering", c3, row (2)); choice ("double", c3, row (2, dy), { "On", "Off" }, pr.hq.load() ? 0 : 1, [this] (int k) { if (ctx.proc.hq.load() == (k == 0)) return; ctx.proc.hq = k == 0; ctx.proc.settingsChanged(); if (ctx.refresh) ctx.refresh(); }, { "Cleaner distortion and clipping, a little slower", {} });
    name ("Names", c3, row (3)); choice ("names", c3, row (3, dy), { "Sound A x Sound B", "Typed" }, prefs().getBoolValue ("autoNameAlways", false) ? 0 : 1, [this] (int k) { pref ("autoNameAlways", k == 0); if (ctx.refresh) ctx.refresh(); }, { "The export is always named after the two sounds", "You name it yourself (Auto does it once)" });
    name ("Signature", c3, row (4)); signature.setBounds (R (c3, row (4, dy) - 10, 200, 26).toNearestInt()); choice ("signature", c3 + 216.0f, row (4, dy), { "On", "Off" }, prefs().getBoolValue ("signOn", false) ? 0 : 1, [] (int k) { pref ("signOn", k == 0); }, { "Every exported name ends with your signature", {} });
    name ("Tools of a selection", c1, row (5)); choice ("tools", c1, row (5, dy), { "Left", "Right" }, prefs().getBoolValue ("toolsRight", false) ? 1 : 0, [this] (int k) { pref ("toolsRight", k == 1); if (ctx.refresh) ctx.refresh(); }, { "Fade, reverse, cut and the rest stand left of what you selected", "They stand right of it" });
    if (NewVersion::isOn()) { name ("Test versions", c2, row (5)); choice ("tests", c2, row (5, dy), { "On", "Off" }, NewVersion::testVersions() ? 0 : 1, [this] (int k) { if (NewVersion::testVersions() == (k == 0)) return; NewVersion::setTestVersions (k == 0); versions->startOver(); }, { "Versions still being tested", "Only finished versions" }); }
    name ("Frame around selection", c3, row (5)); choice ("frames", c3, row (5, dy), { "On", "Off" }, framesOn() ? 0 : 1, [this] (int k) { setFrames (k == 0); if (auto* top = getTopLevelComponent()) top->repaint(); }, { "What is chosen has a corner frame", "What is chosen only has its colour" });   // (V17.0.1)
    {   // V20 (31 Dec, 00:23): from the Instrument page
        static const int steps[] { 0, 1, 2, 3, 4, 5, 7, 12, 24, 36, 48 }, reach[] { 0, 12, 24, 48, 96 }; juce::StringArray far, each; int at = 0, on = 0; const S pm = juce::String::fromUTF8 ("\xc2\xb1"); for (int i = 0; i < 11; ++i) { far.add (i == 0 ? S ("Off") : pm + S (steps[i]) + " st"); if (std::abs ((float) steps[i] - st.bendRange) < std::abs ((float) steps[at] - st.bendRange)) at = i; } for (int i = 0; i < 5; ++i) { each.add (i == 0 ? S ("Off") : pm + S (reach[i]) + " st"); if (i > 0 && st.mpe && (on == 0 || std::abs ((float) reach[i] - st.mpeRange) < std::abs ((float) reach[on] - st.mpeRange))) on = i; }
        name ("Pitch bend", c2, row (6)); stepper ("bend", c2 - 8, row (6, dy), 110, far, at, [this] (int k) { ctx.edit ([k] (Settings& q) { q.bendRange = (float) steps[k]; }); }, "How far the pitch wheel, or your DAW's pitch, moves the notes"); name ("MPE", c3, row (6)); stepper ("mpe", c3 - 8, row (6, dy), 110, each, on, [this] (int k) { ctx.edit ([k] (Settings& q) { q.mpe = k > 0; if (k > 0) q.mpeRange = (float) reach[k]; }); }, "Every note bends on its own. In Ableton Live: right-click the plug-in's title, Enable MPE Mode, and take 48 here");
    }
    { const int now = mutate::lightNamed (prefs().getValue ("mutateLight")); const S t = mutate::lightName (now); name ("Lights when mutating", c1, row (6)); const float ww = width (t, 15.0f), wc = width ("Choose", 14.0f); const auto open_ = [this, now] { lightsPanel.setBounds (getLocalBounds()); lightsPanel.open (now); }; say_ (t, c1, row (6, dy), 15.0f, 3, spot ("light", R (c1 - 7.0f, row (6, dy) - 14, ww + 14, 28), open_, "What lights up when you click Mutate")); say_ ("Choose", c1 + ww + 24.0f, row (6, dy), 14.0f, 1, spot ("lights", R (c1 + ww + 17.0f, row (6, dy) - 14, wc + 14, 28), open_, "All of them, moving")); }   // (V19)
    if (hot >= (int) spots.size()) hot = -1; sendBars();
    // V17 (1529): the corner box round every chosen word
    const bool still = cornersIn == b && isShowing(); cornersIn = b; std::vector<Corner> fresh;
    for (const auto& w_ : words) if (w_.style == 2 && w_.spot >= 0) { const auto& id = spots[(size_t) w_.spot].id; if (id == "done" || id == "update") continue; const S group = id == "presets" ? S ("preset") : id.upToFirstOccurrenceOf (":", false, false); const float ww = width (w_.text, w_.size); const R to (w_.r.getX() - 10.0f, w_.r.getCentreY() - 11.0f, ww + 20.0f, 22.5f); Corner c { group, to, to }; if (still) for (auto& q : corners) if (q.id == group) c.now = q.now; fresh.push_back (c); }
    corners = std::move (fresh);
}
// ---- the motors of the three sliders ----
void SettingsOverlay::sendBars()
{
    const bool seen = sentBefore && isShowing(); sentBefore = true;      // (when the settings open they are simply there)
    for (size_t i = 0; i < 3; ++i)
    {
        const double to = hsv[i]; if (! seen || held == (int) i) { motors[i].stop(); goals[i] = to; continue; }
        if (std::abs (to - goals[i]) < 1.0e-4) continue; const double from = motors[i].wasSent() ? motors[i].at() : goals[i]; goals[i] = to; motors[i].send (from, to);
    }
}
void SettingsOverlay::drive()
{
    bool any = false; for (size_t i = 0; i < 3; ++i) if (motors[i].wasSent()) { any = true; if (! motors[i].isDriving()) motors[i].stop(); }
    if (any) repaint (bars[0].getUnion (bars[2]).expanded (20.0f, 8.0f).getSmallestIntegerContainer());
    const double t = clock_(), dt = juce::jlimit (0.0, 0.05, t - cornersAt); cornersAt = t; const float q = (float) (1.0 - std::exp (-dt * 14.0));
    for (auto& c : corners) if (c.now != c.goal) { const auto was = c.now; auto to = [q] (float a, float z) { return std::abs (z - a) < 0.2f ? z : a + (z - a) * q; }; c.now = { to (was.getX(), c.goal.getX()), to (was.getY(), c.goal.getY()), to (was.getWidth(), c.goal.getWidth()), to (was.getHeight(), c.goal.getHeight()) }; repaint (was.getUnion (c.now).expanded (3.0f).getSmallestIntegerContainer()); }
    if (shownOffer != versions->offer()) newsMoved(); if (! newDotAt.isOrigin()) repaint (R (12.0f, 12.0f).withCentre (newDotAt).getSmallestIntegerContainer());
}
// ---- a newer Sound Stitch ----
void SettingsOverlay::useNewVersion() { if (versions->getStep() == NewVersion::Step::loading) versions->stop(); else if (versions->hasNews()) versions->get(); else versions->look(); }
void SettingsOverlay::newsMoved() { if (held >= 0) return; layout(); repaint (R (frame()).withHeight (76.0f).getSmallestIntegerContainer()); }
void SettingsOverlay::changeListenerCallback (juce::ChangeBroadcaster*) { newsMoved(); }
juce::StringArray SettingsOverlay::wordsForTests() const { juce::StringArray a; for (auto& w : words) a.add (w.text); return a; }
void SettingsOverlay::clickForTests (const S& id) { for (auto& s : spots) if (s.id == id) { const auto f = s.click; if (f) f(); return; } }
void SettingsOverlay::resized() { lightsPanel.setBounds (getLocalBounds()); lights.area = [this] { juce::Rectangle<int> r; for (size_t i = 0; i < spots.size(); ++i) if (! lights[(int) i].quiet()) r = r.getUnion (spots[i].r.getSmallestIntegerContainer()); return r; }; hex.reset(); layout(); }

// ---- the pictures ----
void SettingsOverlay::paintBlock (juce::Graphics& g, int i, R b, bool chosen, bool over)
{
    juce::Graphics::ScopedSaveState keep (g); juce::Path clip; clip.addRoundedRectangle (b, 14.0f); g.reduceClipRegion (clip); const auto& n = nightColours(); const auto cs = soundColours(); const auto line = [&] (R r, juce::Colour c) { g.setColour (c); g.fillRoundedRectangle (r, r.getHeight() * 0.5f); };
    if (! more)
    {
        const auto c = cs[i]; g.setColour (display()); g.fillRect (b); if (chosen) { g.setColour (c.withAlpha (0.10f)); g.fillRect (b); }
        const auto in = b.reduced (16.0f, 18.0f); auto p = shapes[(size_t) i]; p.applyTransform (juce::AffineTransform::scale (in.getWidth(), in.getHeight() * 0.5f).translated (in.getX(), in.getCentreY())); const auto l = chosen || over ? c.brighter (0.25f) : c; g.setColour (l.withAlpha (0.30f)); g.fillPath (p); g.setColour (l); g.strokePath (p, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved)); return;
    }
    using N = NightColours; const auto ink = n[N::text]; const auto m = b.getCentre(); auto wave = [&] (R r, juce::Colour c, float w) { juce::Path p; for (int k = 0; k <= 60; ++k) { const float u = (float) k / 60.0f; const P q (r.getX() + r.getWidth() * u, r.getCentreY() - r.getHeight() * 0.46f * std::exp (-u * 1.6f) * std::sin (u * 26.0f)); if (k) p.lineTo (q); else p.startNewSubPath (q); } g.setColour (c); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved)); };
    g.setColour (i == N::displays || i == N::gridLines ? n[N::displays] : n[N::background]); g.fillRect (b);
    if (i == N::background) { wave (R (b.getWidth() - 32, 34).withCentre ({ m.x, b.getY() + 42 }), cs.a, 1.4f); wave (R (b.getWidth() - 32, 34).withCentre (m), cs.b, 1.4f); wave (R (b.getWidth() - 32, 34).withCentre ({ m.x, b.getBottom() - 42 }), cs.c, 1.4f); }
    if (i == N::panels) { const auto q = R (b.getWidth() - 34, 104).withCentre (m); g.setColour (n[N::panels]); g.fillRoundedRectangle (q, 9.0f); for (int k = 0; k < 3; ++k) line (R (q.getX() + 14, q.getY() + 23 + 26.0f * (float) k, k == 1 ? 50.0f : k ? 34.0f : 42.0f, 5), k == 1 ? accent().brighter (0.25f) : ink.withAlpha (0.8f)); }
    if (i == N::knobs) { nightui::drawKnob (g, { m.x, m.y - 22 }, 29.0f, 0.62f, cs.c, 0.0f, juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f); g.setColour (gridInk().withAlpha (0.12f)); g.fillRoundedRectangle (R (b.getWidth() - 38, 3).withCentre ({ m.x, b.getBottom() - 34 }), 1.5f); drawFaderCap (g, { m.x + 10, b.getBottom() - 34 }, cs.c, 1.0f, 0.0f); }
    if (i == N::displays) wave (b.reduced (14, 40), cs.c.brighter (0.2f), 1.8f);
    if (i == N::gridLines) { g.setColour (gridInk().withAlpha (0.16f)); for (int k = 1; k < 5; ++k) g.fillRect (b.getX() + b.getWidth() * (float) k / 5.0f, b.getY(), 1.0f, b.getHeight()); for (int k = 1; k < 6; ++k) g.fillRect (b.getX(), b.getY() + b.getHeight() * (float) k / 6.0f, b.getWidth(), 1.0f); juce::Path p; p.startNewSubPath (b.getX(), b.getBottom() - 34); p.quadraticTo (m.x - 24, m.y - 6, m.x + 6, m.y - 4); p.quadraticTo (b.getRight() - 24, m.y - 4, b.getRight(), b.getY() + 40); g.setColour (paper().withAlpha (0.9f)); g.strokePath (p, juce::PathStrokeType (1.6f)); }
    if (i == N::text) { g.setColour (ink.withAlpha (0.95f)); g.setFont (light (46.0f)); g.drawText ("Aa", R (b.getWidth(), 56).withCentre ({ m.x, m.y - 24 }), juce::Justification::centred); g.setFont (body (13.0f, true)); g.drawText ("Drive", R (b.getWidth(), 20).withCentre ({ m.x, m.y + 26 }), juce::Justification::centred); g.setColour (ink.withAlpha (0.5f)); g.setFont (body (12.0f)); g.drawText ("4.6 ms", R (b.getWidth(), 20).withCentre ({ m.x, m.y + 48 }), juce::Justification::centred); }
    if (i == N::accent) { const char* t[] { "Stitch", "Blend", "FX" }; for (int k = 0; k < 3; ++k) { g.setColour (k == 0 ? accent().brighter (0.35f) : ink.withAlpha (0.5f)); g.setFont (body (15.0f, true)); g.drawText (t[k], R (b.getWidth(), 24).withCentre ({ m.x, m.y - 34 + 34.0f * (float) k }), juce::Justification::centred); } }
    if (over && ! chosen) { g.setColour (ink.withAlpha (0.04f)); g.fillRect (b); }
}
void SettingsOverlay::paint (juce::Graphics& g)
{
    // the three sounds themselves (or, with nothing loaded, a plain one)
    const juce::String of = S (ctx.proc.getSoundVersion (0)) + "|" + S (ctx.proc.getSoundVersion (1)) + "|" + S (ctx.rendered != nullptr ? ctx.rendered->version : -1);
    if (of != shapesOf || shapes[0].isEmpty()) { shapesOf = of; for (int i = 0; i < 3; ++i) { const juce::AudioBuffer<float>* a = i < 2 ? &ctx.proc.getSound (i).audio : ctx.rendered != nullptr ? &ctx.rendered->audio : nullptr; const int len = a != nullptr ? a->getNumSamples() : 0; juce::Path p; const int nx = 300; std::vector<P> lo;
        float pk = 1.0e-6f; if (len > 0) pk = juce::jmax (pk, a->getMagnitude (0, 0, len)); for (int k = 0; k < nx; ++k) { const float u = (float) k / (float) (nx - 1); float mn, mx; if (len > nx) { const auto r = juce::FloatVectorOperations::findMinAndMax (a->getReadPointer (0) + (juce::int64) len * k / nx, juce::jmax (1, len / nx)); mn = r.getStart() / pk; mx = r.getEnd() / pk; } else { const float q = std::exp (-u * 2.2f) * (1.0f - std::exp (-u * 70.0f)); mn = -q * (0.55f + 0.45f * std::sin (u * (70.0f + 20.0f * (float) i))); mx = q * (0.55f + 0.45f * std::cos (u * (70.0f + 20.0f * (float) i))); } mx = juce::jmax (mx, mn + 0.012f); if (k) p.lineTo (u, -mx); else p.startNewSubPath (u, -mx); lo.push_back ({ u, -mn }); }
        for (auto q = lo.rbegin(); q != lo.rend(); ++q) p.lineTo (*q); p.closeSubPath(); shapes[(size_t) i] = p; } }
    g.fillAll (page().darker (0.4f).withAlpha (0.66f)); const auto b = frame(); g.setColour (menuBack()); g.fillRoundedRectangle (b, 18.0f); const auto c = accent();
    for (size_t i = 0; i < blocks.size(); ++i) paintBlock (g, (int) i, blocks[i].first, (int) i == (more ? chosenRest : chosenSound), hot == blocks[i].second);
    const auto now = chosenColour(); for (int k = 0; k < 3; ++k)
    {
        const auto r = bars[(size_t) k]; juce::ColourGradient gr (k == 0 ? hsvC (0, 0.75f, 0.9f) : k == 1 ? hsvC (hsv[0], 0, juce::jmax (0.35f, hsv[2])) : juce::Colours::black, r.getX(), 0, k == 0 ? hsvC (0.9999f, 0.75f, 0.9f) : k == 1 ? hsvC (hsv[0], 1, juce::jmax (0.35f, hsv[2])) : hsvC (hsv[0], hsv[1], 1), r.getRight(), 0, false); if (k == 0) for (int i = 1; i < 6; ++i) gr.addColour (i / 6.0, hsvC ((float) i / 6.0f, 0.75f, 0.9f));
        g.setGradientFill (gr); g.fillRoundedRectangle (r.withSizeKeepingCentre (r.getWidth(), 3.0f), 1.5f); const bool in = held == k || (hot >= 0 && hot < (int) spots.size() && spots[(size_t) hot].id == "bar:" + S (k)); drawFaderCap (g, { r.getX() + r.getWidth() * (float) barAt (k), r.getCentreY() }, now, 1.0f, in ? 1.0f : 0.0f);
    }
    g.setColour (paper().withAlpha (0.07f)); g.fillRect (R (b.getX() + 40.0f, b.getY() + 462.0f, boxW - 80.0f, 1.0f));
    for (const auto& w : words)
    {
        constexpr bool over = false; juce::Colour col; switch (w.style) { case 0: col = paper().withAlpha (0.50f); break; case 2: col = menuLit (c); break; case 3: col = over ? menuLit (c) : paper().withAlpha (0.92f); break; case 4: col = over ? menuLit (c) : paper().withAlpha (0.70f); break; case 5: col = paper().withAlpha (0.92f); break; case 6: col = more ? paper().withAlpha (0.95f) : now.brighter (0.25f); break; default: col = over ? menuLit (c) : paper().withAlpha (0.50f); }
        if (hex != nullptr && w.spot >= 0 && spots[(size_t) w.spot].id == "hex") continue; const auto font = w.style == 5 ? light (w.size) : body (w.size, w.style != 0);
        if (w.spot >= 0 && ! lights[w.spot].quiet() && juce::GlyphArrangement::getStringWidth (font, w.text) <= w.r.getWidth() + 2.0f) { drawLitWord (g, w.r, w.text, font, w.just, col, menuLit (c), wordSide (*this, w.r.getCentreX()), lights[w.spot]); continue; }
        g.setColour (w.spot >= 0 && w.spot == hot ? col.interpolatedWith (paper(), 0.6f) : col); g.setFont (font); g.drawText (w.text, w.r, w.just, true);
    }
    if (framesOn()) for (const auto& q : corners) drawCorners (g, q.now, menuLit (c), 6.0f);
    for (const auto& a : arrows) { juce::Path p; const auto m = a.r.getCentre(); p.startNewSubPath (m.x - 2.8f * a.dir, m.y - 5.5f); p.lineTo (m.x + 2.8f * a.dir, m.y); p.lineTo (m.x - 2.8f * a.dir, m.y + 5.5f); g.setColour (a.spot == hot ? menuLit (c) : paper().withAlpha (0.55f)); g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    {
        const double u = juce::jlimit (0.0, 1.0, (clock_() - spinFrom) / 0.5); juce::Graphics::ScopedSaveState k (g); g.addTransform (juce::AffineTransform::rotation ((float) (juce::MathConstants<double>::twoPi * u * u * (3.0 - 2.0 * u)), dice.getCentreX(), dice.getCentreY())); g.setColour (hot == diceSpot ? menuLit (c) : paper().withAlpha (0.70f)); g.drawRoundedRectangle (dice, 3.0f, 1.5f); for (auto f : { P (0.28f, 0.28f), P (0.72f, 0.28f), P (0.5f, 0.5f), P (0.28f, 0.72f), P (0.72f, 0.72f) }) g.fillEllipse (R (2.8f, 2.8f).withCentre ({ dice.getX() + dice.getWidth() * f.x, dice.getY() + dice.getHeight() * f.y }));
    }
    if (! newDotAt.isOrigin()) drawNewDot (g, newDotAt, 6.0f);
    if (undoSpot >= 0) nightui::drawIcon (g, undoAt, nightui::undo, hot == undoSpot ? menuLit (c) : paper().withAlpha (0.55f), 0.0);
}

// ---- the mouse ----
int SettingsOverlay::spotAt (P p) const { for (int i = (int) spots.size(); --i >= 0;) if (spots[(size_t) i].r.contains (p)) return i; return -1; }
void SettingsOverlay::mouseMove (const juce::MouseEvent& e) { const int h = spotAt (e.position); if (h != hot) { hot = h; lights.over (h); setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); repaint(); } }
void SettingsOverlay::mouseExit (const juce::MouseEvent&) { if (hot >= 0) { hot = -1; lights.over (-1); repaint(); } }
void SettingsOverlay::mouseDown (const juce::MouseEvent& e)
{
    if (signature.hasKeyboardFocus (true) || hex != nullptr) grabKeyboardFocus(); mouseMove (e); held = -1; const int s = spotAt (e.position); if (s < 0) return; const auto id = spots[(size_t) s].id;
    if (id.startsWith ("bar:")) { held = id.getLastCharacter() - '0'; hex.reset(); mouseDrag (e); }
    else if (e.mods.isPopupMenu() && id.startsWith ("preset:")) { const auto n = id.fromFirstOccurrenceOf (":", false, false); if (colourPresetNames().indexOf (n) > 3) menu ({ "Take away " + n }, -1, spots[(size_t) s].r, [this, n] (int) { const bool was = currentColourPreset() == n; deleteColourPreset (n); if (was) pref ("colourPresetName", "Custom"); layout(); repaint(); }); }
}
void SettingsOverlay::mouseDrag (const juce::MouseEvent& e)
{
    if (held < 0) return; const auto r = bars[(size_t) held]; hsv[held] = juce::jlimit (0.0f, held == 0 ? 0.9999f : 1.0f, (e.position.x - r.getX()) / r.getWidth()); dirty = true; setChosen (hsvC (hsv[0], hsv[1], hsv[2]), false);
}
void SettingsOverlay::mouseUp (const juce::MouseEvent& e)
{
    if (held >= 0) { held = -1; colourChanged (true); return; } if (e.mods.isPopupMenu()) return; const int s = spotAt (e.position);
    if (s < 0) { if (! frame().contains (e.position) && ! frame().contains (e.mouseDownPosition) && onClose) onClose(); return; }        // a click beside the box closes it
    if (spots[(size_t) s].r.contains (e.mouseDownPosition)) { const auto f = spots[(size_t) s].click; lights.press (s); if (f) f(); }
}
void SettingsOverlay::mouseDoubleClick (const juce::MouseEvent&) {}
juce::String SettingsOverlay::getTooltip() { return hot >= 0 && hot < (int) spots.size() ? spots[(size_t) hot].tip : juce::String(); }
void SettingsOverlay::timerCallback() { repaint (dice.expanded (6).toNearestInt()); if (clock_() - spinFrom > 0.6) stopTimer(); }
juce::Rectangle<int> SettingsOverlay::spotForTests (const juce::String& id) const { for (auto& s : spots) if (s.id == id) return s.r.toNearestInt(); return {}; }
juce::StringArray SettingsOverlay::spotsForTests() const { juce::StringArray a; for (auto& s : spots) a.add (s.id); return a; }
}
