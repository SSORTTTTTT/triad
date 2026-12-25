#include "Panels.h"

// V13: which space the Convolve plays in: one of the built-in ones, or a file of the user's own
namespace ss::ui
{
namespace
{
const char* const kinds = "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg";
bool isSound (const juce::File& f) { return f.hasFileExtension ("wav;aif;aiff;flac;mp3;ogg"); }
juce::ThreadPool& worker() { static juce::ThreadPool p (juce::ThreadPoolOptions{}.withNumberOfThreads (1).withThreadName ("Space outline")); return p; }
}
juce::File SpaceBox::folder() { const auto p = prefs().getValue ("spaceFolder"); return p.isEmpty() ? juce::File() : juce::File (p); }
void SpaceBox::setFolder (const juce::File& f) { prefs().setValue ("spaceFolder", f.getFullPathName()); prefs().saveIfNeeded(); }
juce::Array<juce::File> SpaceBox::soundsIn (const juce::File& dir) { juce::Array<juce::File> a; for (auto& f : dir.findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, false)) if (isSound (f)) a.add (f); std::sort (a.begin(), a.end(), [] (const juce::File& x, const juce::File& y) { return x.getFileName().compareNatural (y.getFileName()) < 0; }); return a; }
SpaceBox::SpaceBox (Context& c) : ctx (c), jobs (std::make_shared<std::atomic<int>> (0))
{
    for (auto* a : { &back, &next }) { addAndMakeVisible (*a); a->onStep = [this] (int d) { step (d); }; }
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}
SpaceBox::~SpaceBox() = default;
void SpaceBox::resized() { const int y = getHeight() - 24; back.setBounds (0, y - 3, 26, 28); next.setBounds (getWidth() - 26, y - 3, 26, 28); }
juce::Rectangle<float> SpaceBox::nameArea() const { return getLocalBounds().toFloat().removeFromBottom (22.0f).reduced (28.0f, 0.0f); }
void SpaceBox::show (ConvolveEffect* e, juce::Colour c)
{
    if (e == nullptr) return; if (c != colour) { colour = c; repaint(); } for (auto* a : { &back, &next }) a->colour = colour; if (const auto n = e->soundName(); n != name) { name = n; repaint(); }
    if (curve) ask();
}
// the outline is worked out off the message thread; while one is being made, only the newest wish counts
void SpaceBox::ask()
{
    auto* e = effect ? effect() : nullptr; if (e == nullptr) return; juce::String s = e->soundName(); s << e->mode << (e->asBefore ? "b" : "n"); for (int i = 0; i < (int) e->params.size(); ++i) if (i != ConvolveEffect::mixKnob && i != ConvolveEffect::gain) s << "," << e->p (i); if (s == asked) return; asked = s;
    const int mine = ++*jobs; auto j = jobs; std::shared_ptr<Effect> copy (e->clone().release()); juce::Component::SafePointer<SpaceBox> me (this);
    worker().addJob ([mine, j, copy, me] { if (*j != mine) return; auto v = static_cast<ConvolveEffect*> (copy.get())->outline (150); juce::MessageManager::callAsync ([me, mine, j, v] { if (me == nullptr || *j != mine) return; me->from = me->now.empty() ? std::vector<float> (v.size(), 0.0f) : me->now; me->to = v; me->glide = 0; me->startTimerHz (60); }); });
}
void SpaceBox::settleForTests() { for (int i = 0; i < 400 && (worker().getNumJobs() > 0 || isTimerRunning() || to.empty()); ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (10); }
void SpaceBox::timerCallback() { glide = juce::jmin (1.0f, glide + 0.09f); const float k = glide * glide * (3.0f - 2.0f * glide); now.resize (to.size()); for (size_t i = 0; i < to.size(); ++i) now[i] = from[i] + (to[i] - from[i]) * k; if (glide >= 1.0f) stopTimer(); repaint(); }
void SpaceBox::paint (juce::Graphics& g)
{
    const auto lit = menuLit (colour); const auto W = paper(); const auto n = nameArea();
    if (curve && ! now.empty())
    {
        const auto r = getLocalBounds().toFloat().withTrimmedBottom (24.0f).reduced (34.0f, 0.0f); juce::Path q; q.startNewSubPath (r.getBottomLeft()); for (size_t i = 0; i < now.size(); ++i) q.lineTo (r.getX() + r.getWidth() * (float) i / (float) (now.size() - 1), r.getBottom() - std::pow (now[i], 1.5f) * r.getHeight()); q.lineTo (r.getBottomRight()); q.closeSubPath(); g.setColour (lit.withAlpha (over || dropping ? 0.55f : 0.32f)); g.fillPath (q);
    }
    const auto f = body (14.5f, true); auto shown = dropping ? juce::String ("Drop it here") : name; const float room = n.getWidth() - 26.0f; g.setFont (f); float w = juce::GlyphArrangement::getStringWidth (f, shown); if (w > room) { while (shown.length() > 4 && juce::GlyphArrangement::getStringWidth (f, shown + "...") > room) shown = shown.dropLastCharacters (1); shown = shown.trimEnd() + "..."; w = juce::GlyphArrangement::getStringWidth (f, shown); }
    g.setColour (over || dropping ? lit : W.withAlpha (0.95f)); g.drawText (shown, n.translated (0.0f, -1.0f), juce::Justification::centred, false); if (dropping) return; juce::Path c; const float x = n.getCentreX() + w * 0.5f + 13.0f, y = n.getCentreY(); c.startNewSubPath (x - 4.0f, y - 2.0f); c.lineTo (x, y + 2.0f); c.lineTo (x + 4.0f, y - 2.0f); g.setColour (over ? lit : W.withAlpha (0.55f)); g.strokePath (c, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void SpaceBox::mouseMove (const juce::MouseEvent&) { if (! over) { over = true; repaint(); } }
void SpaceBox::mouseExit (const juce::MouseEvent&) { if (over) { over = false; repaint(); } }
void SpaceBox::mouseUp (const juce::MouseEvent& e)
{
    if (! getLocalBounds().contains (e.getPosition())) return; juce::Component::SafePointer<SpaceBox> me (this); menuColour() = colour;
    menu().showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (190).withPreferredPopupDirection (juce::PopupMenu::Options::PopupDirection::upwards), [me] (int r) { if (me != nullptr && r > 0) me->picked (r); });
}
// ids: 1 .. the type's own; 900 load; 901 choose the folder; 902 show it; 1000 .. the files in it
juce::PopupMenu SpaceBox::menu()
{
    juce::PopupMenu m; files.clear(); auto* e = effect ? effect() : nullptr; if (e == nullptr) return m; int id = 1; for (auto& q : impulse::list (e->mode)) { m.addItem (id, q.name, true, ! e->hasOwn() && ! e->asBefore && e->preset() == id - 1); ++id; }
    m.addSeparator(); if (e->hasOwn()) { juce::String own = e->soundName(); m.addItem (903, own.length() > 30 ? own.substring (0, 28) + "..." : own, true, true); } m.addItem (900, "Load your own...");
    const auto root = folder(); if (! root.isDirectory()) { m.addItem (901, "My folder..."); return m; }
    const auto until = juce::Time::getMillisecondCounter() + 700u; const auto path = e->ownPath();
    std::function<juce::PopupMenu (const juce::File&, int)> fill = [&] (const juce::File& dir, int depth)
    {
        juce::PopupMenu s; auto dirs = dir.findChildFiles (juce::File::findDirectories | juce::File::ignoreHiddenFiles, false); std::sort (dirs.begin(), dirs.end(), [] (const juce::File& x, const juce::File& y) { return x.getFileName().compareNatural (y.getFileName()) < 0; });
        if (depth < 4) for (auto& q : dirs) { if (juce::Time::getMillisecondCounter() > until || files.size() > 4000) break; auto sub = fill (q, depth + 1); if (sub.getNumItems() > 0) s.addSubMenu (q.getFileName(), sub); }
        int n = 0; for (auto& f : soundsIn (dir)) { if (files.size() > 4000) break; if (n > 0 && n % 26 == 0) s.addColumnBreak(); ++n; auto t = f.getFileNameWithoutExtension(); if (t.length() > 34) t = t.substring (0, 32) + "..."; s.addItem (1000 + (int) files.size(), t, true, f.getFullPathName() == path); files.push_back (f); } return s;
    };
    auto mine = fill (root, 0); if (mine.getNumItems() == 0) mine.addItem (904, "No sounds in it", false); mine.addSeparator(); mine.addItem (902, "Show the folder"); mine.addItem (901, "Choose another folder..."); m.addSubMenu ("My folder", mine); return m;
}
void SpaceBox::picked (int r)
{
    auto* e = effect ? effect() : nullptr; if (e == nullptr) return; juce::Component::SafePointer<SpaceBox> me (this);
    if (r >= 1000) { if (r - 1000 < (int) files.size()) loadFile (files[(size_t) r - 1000]); return; }
    if (r == 900) { const juce::File at (prefs().getValue ("spaceLast")); chooser = std::make_unique<juce::FileChooser> ("Load a space (an impulse response, or any sound)", at.exists() ? at : folder(), kinds); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [me] (const juce::FileChooser& c) { if (me == nullptr || c.getResult() == juce::File()) return; prefs().setValue ("spaceLast", c.getResult().getFullPathName()); prefs().saveIfNeeded(); me->loadFile (c.getResult()); }); return; }
    if (r == 901) { chooser = std::make_unique<juce::FileChooser> ("Your folder of impulse responses", folder()); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [me] (const juce::FileChooser& c) { if (me == nullptr || c.getResult() == juce::File()) return; setFolder (c.getResult()); juce::MessageManager::callAsync ([me] { if (me == nullptr) return; menuColour() = me->colour; me->menu().showMenuAsync (juce::PopupMenu::Options().withTargetComponent (me.getComponent()).withMinimumWidth (190).withPreferredPopupDirection (juce::PopupMenu::Options::PopupDirection::upwards), [me] (int k) { if (me != nullptr && k > 0) me->picked (k); }); }); }); return; }
    if (r == 902) { folder().revealToUser(); return; }
    if (r > (int) impulse::list (e->mode).size()) return; ctx.edit ([e, r] (Settings&) { e->choose (r - 1); }); if (onChange) onChange();
}
void SpaceBox::step (int by)
{
    auto* e = effect ? effect() : nullptr; if (e == nullptr) return;
    if (e->hasOwn()) if (const juce::File f (e->ownPath()); f.getFullPathName().isNotEmpty() && f.getParentDirectory().isDirectory()) { const auto all = soundsIn (f.getParentDirectory()); const int i = all.indexOf (f); if (all.size() > 1 && i >= 0) { loadFile (all[(i + by + all.size()) % all.size()]); return; } }   // through the folder it came from
    ctx.edit ([e, by] (Settings&) { e->step (by); }); if (onChange) onChange();
}
void SpaceBox::loadFile (const juce::File& f)
{
    auto* e = effect ? effect() : nullptr; if (e == nullptr) return; juce::String why; bool ok = false; ctx.edit ([&] (Settings&) { ok = e->load (f, why); }); if (! ok) { say (*this, why); return; } if (onChange) onChange();
}
bool SpaceBox::isInterestedInFileDrag (const juce::StringArray& f) { return f.size() > 0 && isSound (juce::File (f[0])); }
void SpaceBox::fileDragEnter (const juce::StringArray&, int, int) { dropping = true; repaint(); }
void SpaceBox::fileDragExit (const juce::StringArray&) { dropping = false; repaint(); }
void SpaceBox::filesDropped (const juce::StringArray& f, int, int) { dropping = false; repaint(); loadFile (juce::File (f[0])); }
}
