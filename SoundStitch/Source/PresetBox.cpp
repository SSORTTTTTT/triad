#include "PresetBox.h"
#include "Modes.h"
#include "Hints.h"
#include "FxArt.h"
#include "Effects.h"
#include <utility>

namespace ss::ui
{
namespace
{
using R = juce::Rectangle<float>; using P = juce::Point<float>; using S = juce::String; using St = juce::PathStrokeType;
constexpr float boxWide = 980.0f, boxHigh = 740.0f, inset = 40.0f, listLeft = 292.0f, top = 136.0f, rowH = 37.0f, inner = 26.0f, iconStep = 28.0f, headSize = 19.0f;
float soft (double u) { const float x = juce::jlimit (0.0f, 1.0f, (float) u); return x * x * (3.0f - 2.0f * x); }
float easeOut (double u) { const float x = 1.0f - juce::jlimit (0.0f, 1.0f, (float) u); return 1.0f - x * x * x; }
float wide (const juce::Font& f, const S& s) { return juce::GlyphArrangement::getStringWidth (f, s); }
juce::Font folderFont (int deep) { return light (juce::jmax (15.0f, headSize - 1.7f * (float) deep)); }
void put (juce::Graphics& g, const S& s, float x, float y, float w, const juce::Font& f, juce::Colour c, juce::Justification j = juce::Justification::centredLeft) { if (c.getAlpha() < 2) return; g.setColour (c); g.setFont (f); g.drawText (s, R (x, y - 18.0f, w, 36.0f), j, true); }
void chevron (juce::Graphics& g, P c, float open, juce::Colour ink) { juce::Path a; a.startNewSubPath (-1.7f, -3.5f); a.lineTo (1.8f, 0); a.lineTo (-1.7f, 3.5f); g.setColour (ink); g.strokePath (a, St (1.6f, St::curved, St::rounded), juce::AffineTransform::rotation (open * juce::MathConstants<float>::halfPi).translated (c.x, c.y)); }
}
void drawHeart (juce::Graphics& g, P c, float s, bool on, juce::Colour ink)
{
    juce::Path p; p.startNewSubPath (0, .30f); p.cubicTo (-.10f, .02f, -.5f, .04f, -.5f, -.18f); p.cubicTo (-.5f, -.48f, -.10f, -.50f, 0, -.22f); p.cubicTo (.10f, -.50f, .5f, -.48f, .5f, -.18f); p.cubicTo (.5f, .04f, .10f, .02f, 0, .30f); p.closeSubPath(); p.applyTransform (juce::AffineTransform::scale (s, s * 1.15f).translated (c.x, c.y));
    if (on) { g.setColour (juce::Colour (0xffff5a5f).withMultipliedAlpha (juce::jmin (1.0f, ink.getFloatAlpha() * 4.0f))); g.fillPath (p); } else { g.setColour (ink); g.strokePath (p, St (1.3f)); }
}
void drawFolder (juce::Graphics& g, P c, juce::Colour ink, juce::Colour plus)
{
    juce::Path f; f.startNewSubPath (c.x - 8, c.y + 6); f.lineTo (c.x - 8, c.y - 6); f.lineTo (c.x - 2.5f, c.y - 6); f.lineTo (c.x - .5f, c.y - 3.5f); f.lineTo (c.x + 8, c.y - 3.5f); f.lineTo (c.x + 8, c.y + 6); f.closeSubPath(); g.setColour (ink); g.strokePath (f, St (1.5f, St::curved, St::rounded));
    if (! plus.isTransparent()) { g.setColour (plus); g.fillRect (R (6, 1.5f).withCentre ({ c.x, c.y + 1.3f })); g.fillRect (R (1.5f, 6).withCentre ({ c.x, c.y + 1.3f })); }
}
void drawPencil (juce::Graphics& g, P c, float s, juce::Colour ink)
{
    juce::Path p; p.startNewSubPath (-.50f, .50f); p.lineTo (-.42f, .20f); p.lineTo (.26f, -.48f); p.lineTo (.48f, -.26f); p.lineTo (-.20f, .42f); p.closeSubPath(); p.startNewSubPath (.10f, -.32f); p.lineTo (.32f, -.10f); g.setColour (ink); g.strokePath (p, St (1.5f / s, St::curved, St::rounded), juce::AffineTransform::scale (s).translated (c.x, c.y));
}
const juce::StringArray& PresetBox::everyEffect() { static const juce::StringArray n = [] { juce::StringArray a; for (const auto& i : effectList()) if (! S (i.name).startsWith ("Splitter")) a.add (i.name); return a; }(); return n; }
PresetBox::PresetBox()
{
    setVisible (false); addAndMakeVisible (typed); typed.setSelectAllWhenFocused (false); typed.setTitle ("Search a preset"); typed.setMouseCursor (juce::MouseCursor::IBeamCursor);
    typed.onTextChange = [this] { const auto q = typed.getText().trim(); if (q == query) return; query = q; sift (true); }; typed.onEscapeKey = [this] { if (typed.isEmpty()) close(); else typed.setText ({}); };
    typed.onReturnKey = [this] { if (! list.empty()) pick (at (list[(size_t) juce::jlimit (0, (int) list.size() - 1, juce::jmax (0, over.item))]).id); };
}
PresetBox::~PresetBox() { juce::Desktop::getInstance().removeGlobalMouseListener (&beside); }
// ---- where everything is ----
R PresetBox::box() const { return R (juce::jmin (boxWide, (float) getWidth() - 16.0f), juce::jmin (boxHigh, (float) getHeight() - 16.0f)).withCentre ({ (float) getWidth() * 0.5f, (float) getHeight() * 0.5f - 11.0f }); }
void PresetBox::resized() { const auto b = box(); typed.setBounds (R (b.getX() + inset + 34.0f, b.getY() + 25.0f, 420.0f, 40.0f).toNearestInt()); }
float PresetBox::listBottom() const { return box().getBottom() - 92.0f - 26.0f; }
float PresetBox::leftHigh() const { return favoritesAt().getY() - 46.0f - (box().getY() + top); }
int PresetBox::parentOf (int f) const { if (f >= 0) for (int i = f; --i >= 0;) if (folders[(size_t) i].deep < folders[(size_t) f].deep) return folders[(size_t) f].deep > 0 ? i : -1; return -1; }
bool PresetBox::inside (int f, int of) const { if (of < 0) return true; if (f == of) return true; for (int p = parentOf (f); p >= 0; p = parentOf (p)) if (p == of) return true; return false; }
bool PresetBox::hasFolders (int f) const { return f >= 0 && f + 1 < (int) folders.size() && folders[(size_t) f + 1].deep > folders[(size_t) f].deep; }
float PresetBox::standing (int f) const { float a = 1.0f; for (int p = parentOf (f); p >= 0; p = parentOf (p)) a *= soft (openness[(size_t) p]); return a; }     // 1: there, 0: folded away
float PresetBox::rowY (int f) const { float y = box().getY() + top + rowH * 0.5f - (float) left; if (f < 0) return y; y += rowH; for (int i = 0; i < f; ++i) y += rowH * standing (i); return y; }
P PresetBox::folderAt (int f) const { return { box().getX() + inset + inner * (float) (f < 0 ? 0 : folders[(size_t) f].deep) + 18.0f, rowY (f) }; }
P PresetBox::foldAt (int f) const { const auto& q = folders[(size_t) f]; return { box().getX() + inset + inner * (float) q.deep + juce::jmin (listLeft - inset - 76.0f - inner * (float) q.deep, wide (folderFont (q.deep), q.name)) + 46.0f, rowY (f) }; }
P PresetBox::itemAt (int i) const { const auto b = box(); return { b.getX() + listLeft + 100.0f, b.getY() + top + rowH * ((float) (i - scroll) + 0.5f) }; }
P PresetBox::heartAt (int i) const { return { box().getX() + listLeft + 7.0f, itemAt (i).y }; }
P PresetBox::pencilAt (int i) const { const auto& x = at (list[(size_t) i]); const float n = (float) juce::jmin (9, (int) x.effects.size()); return { box().getRight() - inset - 3.0f - iconStep * n - 10.0f, itemAt (i).y }; }
P PresetBox::effectAt (int i) const { const auto b = box(); const float s = (b.getWidth() - 2.0f * inset + 6.0f) / (float) everyEffect().size(); return { b.getX() + inset - 3.0f + s * ((float) i + 0.5f), b.getBottom() - 36.0f }; }
R PresetBox::favoritesAt() const { const auto b = box(); return { b.getX() + inset - 2.0f, b.getBottom() - 132.0f, wide (body (14.0f, true), "Favorites") + 28.0f, 28.0f }; }
R PresetBox::newFolderAt() const { return favoritesAt().translated (0, -35.0f).withWidth (wide (body (14.0f, true), "New folder") + 28.0f); }
R PresetBox::clearAt() const { const auto b = box(); const float w = wide (body (13.0f), "Clear"); return { b.getRight() - inset + 6.0f - w, b.getBottom() - 81.0f, w, 22.0f }; }
static const char* headWord (int i, bool own) { return i == 0 ? "Init" : i == 2 ? "Close" : own ? "Show my folder" : "Reset everything"; }
R PresetBox::wordAt (int i) const { const auto b = box(); const auto f = body (14.0f); float x = b.getRight() - inset + 6.0f; for (int k = 2;; --k) { const float w = wide (f, headWord (k, mine())); x -= w; if (k == i || k == 0) return { x, b.getY() + 34.0f, w, 24.0f }; x -= 30.0f; } }   // (Close on the outside, as in Triad: V17.0.1)
double PresetBox::most() const { return juce::jmax (0.0, (double) list.size() - (double) ((listBottom() - box().getY() - top) / rowH)); }
double PresetBox::mostLeft() const { float h = rowH; for (int i = 0; i < (int) folders.size(); ++i) h += rowH * standing (i); return juce::jmax (0.0f, h - leftHigh()); }
S PresetBox::pathOf (int f, int from) const { S s = folders[(size_t) f].name; for (int p = parentOf (f); p >= 0 && p != from; p = parentOf (p)) s = folders[(size_t) p].name + " / " + s; return s; }
juce::StringArray PresetBox::names() const { juce::StringArray n; for (auto& r : list) n.add (at (r).name); return n; }
// ---- what is shown ----
bool PresetBox::fits (const Folder& f, const Item& x) const
{
    if (hearts && ! x.heart) return false; if (whose == 2 && kind != 0 && x.files != (kind == 1)) return false; int has = 0; for (const auto& w : with) has += std::find (x.effects.begin(), x.effects.end(), w) != x.effects.end(); if (any ? has == 0 && ! with.isEmpty() : has < with.size()) return false;   // only with: all of them are in it; with: at least one of them
    juce::StringArray q; q.addTokens (query, " ", ""); for (const auto& w : q) if (w.isNotEmpty() && ! x.name.containsIgnoreCase (w) && ! f.name.containsIgnoreCase (w)) return false; return true;
}
int PresetBox::count (int f) const { int n = 0; for (int i = juce::jmax (0, f); i < (int) folders.size(); ++i) if (inside (i, f)) for (auto& x : folders[(size_t) i].items) n += fits (folders[(size_t) i], x); return n; }
void PresetBox::sift (bool softly)
{
    old = list; oldScroll = scroll; oldChosen = chosen; if (chosen >= 0 && (query.isNotEmpty() || ! with.isEmpty() || hearts) && count (chosen) == 0 && count (-1) > 0) chosen = -1;   // nothing like that here, but elsewhere: all of them
    list.clear(); for (int i = 0; i < (int) folders.size(); ++i) if (inside (i, chosen)) for (int k = 0; k < (int) folders[(size_t) i].items.size(); ++k) if (fits (folders[(size_t) i], folders[(size_t) i].items[(size_t) k])) list.push_back ({ i, k });
    litItems.assign (list.size(), 0.0f); scroll = scrollTo = 0; if (softly) { sw = 0; over.item = -1; run(); }
}
void PresetBox::open (std::vector<Folder> f, const S& now)
{
    everything = std::move (f); current = now; chosen = -1; with.clear(); query.clear(); hearts = false; kind = 0; typed.setText ({}, false); { auto has = [&] (const std::vector<Folder>& v) { for (auto& x : v) for (auto& p : x.items) if (p.name == now) return true; return false; }; folders = theirs(); const auto one = [&] { for (auto& x : everything) if (x.mutated) for (auto& p : x.items) if (p.name == now) return true; return false; }; if (whose == 3 && total (3) == 0) { whose = 0; folders = theirs(); } if (whose != 0 && now.isNotEmpty() && ! has (folders) && has (everything)) { whose = one() ? 3 : 0; folders = theirs(); } }   // (the one that is loaded is always there to see)
    settle (now); sw = 1; t = 0; gone = 0; closing = false; over = {}; waiting = -2; frame = {}; foot.assign (15, 0.0f); typeLook (typed, menuLit (soundColours().c), juce::Justification::centredLeft, juce::Colours::black); typed.setFont (light (25.0f)); resized(); typed.setAlpha (0.0f);
    setVisible (true); toFront (false); juce::Desktop::getInstance().addGlobalMouseListener (&beside); run(); if (isShowing()) grabKeyboardFocus();   // (so Escape gets here)
}
// which folders there are to see. (V19: the mutations are a folder beside one's own.) One's own, alone: the folders stand at the front, and what lies in none of them has a line of its own
std::vector<PresetBox::Folder> PresetBox::theirs() const { std::vector<Folder> v; for (auto x : everything) if (whose == 0 ? ! x.mutated || total (3) > 0 : whose == 3 ? x.mutated && (x.deep > 1 || ! x.items.empty()) : x.own == (whose == 2) && ! x.mutated) { if (whose == 2) { if (x.deep == 0) x.name = "No folder"; else --x.deep; } if (whose == 3) x.deep = juce::jmax (0, x.deep - 2); if (whose == 0 && x.mutated) --x.deep; v.push_back (std::move (x)); } return v; }
int PresetBox::total (int k) const { int n = 0; for (auto& x : everything) if (k == 0 || (k == 3 ? x.mutated : x.own == (k == 2) && ! x.mutated)) n += (int) x.items.size(); return n; }
void PresetBox::setWhose (int k) { k = juce::jlimit (0, 3, k); if (k == 3 && total (3) == 0) k = 0; if (k == whose) return; whose = k; if (onWhose) onWhose (k); folders = theirs(); settle (current); old.clear(); scroll = scrollTo = juce::jmin (scroll, most()); frame = {}; sw = 0; over = {}; waiting = -2; run(); repaint(); }
void PresetBox::setKind (int k) { k = juce::jlimit (0, 2, k); if (k == kind) return; kind = k; sift (true); }
namespace { const char* const whoseWords[] { "Everything", "Sound Stitch", "My presets", "Mutations" }; const char* const kindWords[] { "All", "With files", "Without files" }; R inRow (const char* const* w, int i, float x, float y) { const auto f = body (14.5f, true); for (int k = 0; k < i; ++k) x += wide (f, w[k]) + 34.0f; return { x, y - 13.0f, wide (f, w[i]), 26.0f }; } }
R PresetBox::whoseAt (int i) const { const auto b = box(); if (i == 3 && total (3) == 0) return {}; const auto f = body (14.5f, true), s = body (12.5f); float x = b.getX() + inset; for (int k = 0; k < i; ++k) x += wide (f, whoseWords[k]) + wide (s, S (total (k))) + 39.0f; return { x, b.getY() + 83.0f, wide (f, whoseWords[i]), 26.0f }; }   // (V19: with how many there are)
R PresetBox::kindAt (int i) const { const auto b = box(); if (whose != 2) return {}; float w = 68.0f; for (auto* q : kindWords) w += wide (body (14.5f, true), q); return inRow (kindWords, i, b.getRight() - inset - w, b.getY() + 96.0f); }
void PresetBox::settle (const S& now)
{
    chosen = -1; openness.clear(); for (auto& x : folders) openness.push_back (x.folded ? 0.0f : 1.0f); glow.assign (folders.size() + 1, 0.0f); signs.assign ((size_t) everyEffect().size(), 0.0f);
    if (now.isNotEmpty()) for (int i = 0; i < (int) folders.size() && chosen < 0; ++i) for (auto& p : folders[(size_t) i].items) if (p.name == now) { chosen = i; break; }
    for (int p = parentOf (chosen); p >= 0; p = parentOf (p)) { folders[(size_t) p].folded = false; openness[(size_t) p] = 1.0f; } old.clear(); left = leftTo = 0; sift (false); for (int i = 0; i < (int) list.size(); ++i) if (at (list[(size_t) i]).name == now) scroll = scrollTo = juce::jlimit (0.0, most(), (double) i - 4);
    if (chosen >= 0) { const float y = rowY (chosen) - box().getY() - top; if (y > leftHigh() - rowH) left = leftTo = juce::jlimit (0.0, mostLeft(), (double) (y - leftHigh() * 0.5f)); }
}
void PresetBox::refill (std::vector<Folder> f, const juce::File& goTo)
{
    const auto was_ = chosen >= 0 ? folders[(size_t) chosen] : Folder(); const double s = scroll; everything = std::move (f); if (whose == 3 && total (3) == 0) { whose = 0; if (onWhose) onWhose (0); } if (goTo != juce::File() && (whose == 1 || whose == 3)) { whose = 2; if (onWhose) onWhose (2); } folders = theirs(); openness.clear(); for (auto& x : folders) openness.push_back (x.folded ? 0.0f : 1.0f); glow.assign (folders.size() + 1, 0.0f); old.clear(); const int before = chosen; chosen = -1;
    for (int i = 0; i < (int) folders.size(); ++i) { auto& x = folders[(size_t) i]; if (goTo != juce::File() ? x.own && x.dir == goTo : before >= 0 && x.own == was_.own && (x.own ? x.dir == was_.dir : x.name == was_.name)) chosen = i; }
    for (int p = parentOf (chosen); p >= 0; p = parentOf (p)) { folders[(size_t) p].folded = false; openness[(size_t) p] = 1.0f; if (onFold) onFold (folders[(size_t) p].dir, false); }
    sift (false); scroll = scrollTo = juce::jlimit (0.0, most(), s); leftTo = juce::jlimit (0.0, mostLeft(), leftTo); if (chosen >= 0) { const float y = rowY (chosen) + (float) (left - leftTo) - box().getY() - top; if (y > leftHigh() - rowH || y < 0) leftTo = juce::jlimit (0.0, mostLeft(), leftTo + y - leftHigh() * 0.5f); } over = {}; run(); repaint();
}
void PresetBox::close() { if (! isVisible() || closing) return; closing = true; if (hasKeyboardFocus (true)) giveAwayKeyboardFocus(); juce::Desktop::getInstance().removeGlobalMouseListener (&beside); run(); }
void PresetBox::choose (int f) { waiting = -2; if (f == chosen || f < -1 || f >= (int) folders.size()) return; const auto l = list; const double s = scroll; const int c = chosen; chosen = f; sift (true); old = l; oldScroll = s; oldChosen = c; }
void PresetBox::setFolded (int f, bool b) { if (! juce::isPositiveAndBelow (f, (int) folders.size())) return; auto& q = folders[(size_t) f]; if (q.folded == b) return; q.folded = b; if (onFold) onFold (q.dir, b); if (b && chosen != f && inside (chosen, f) && chosen >= 0) choose (f); run(); }
void PresetBox::setQuery (const S& q) { typed.setText (q); } void PresetBox::setWith (const juce::StringArray& w) { with = w; sift (true); } void PresetBox::setHearts (bool h) { hearts = h; sift (true); } void PresetBox::setAny (bool a) { if (any == a) return; any = a; if (onAny) onAny (a); if (with.isEmpty()) run(); else sift (true); }
namespace { const char* const footWords[] { "Presets only with", "Presets with" }; }
R PresetBox::footWordAt (int i) const { const auto b = box(); const auto f = body (13.0f); const float w0 = wide (f, footWords[0]); return R (b.getX() + inset + (i == 1 ? w0 + 22.0f : 0.0f), b.getBottom() - 81.0f, i == 1 ? wide (f, footWords[1]) : w0, 22.0f); }
void PresetBox::pick (int id) { if (id == 2) close(); if (onPick) onPick (id); }   // (2: the folder opens in the Finder)
void PresetBox::setCurrent (const S& n)
{
    if (current == n) return; current = n; run(); repaint(); for (int i = 0; i < (int) list.size(); ++i) if (at (list[(size_t) i]).name == n) { const double rows = (double) ((listBottom() - box().getY() - top) / rowH); if ((double) i < scrollTo) scrollTo = juce::jmax (0.0, (double) i - 1); else if ((double) i + 1 > scrollTo + rows) scrollTo = juce::jlimit (0.0, most(), (double) i + 2 - rows); return; }
}
bool PresetBox::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey && ! closing) { if (! typed.isEmpty()) typed.setText ({}); else close(); return true; } return false; }
// ---- it moves ----
void PresetBox::run() { if (! isTimerRunning()) { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); } }
void PresetBox::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.08, (now - last) * 0.001); last = now; if (! step (dt)) stopTimer(); }
bool PresetBox::step (double dt)
{
    bool busy = false; auto to = [&] (float& v, float want, double speed = 18.0) { if (std::abs (want - v) < 0.008f) { v = want; return; } v += (want - v) * (float) (1.0 - std::exp (-dt * speed)); busy = true; };
    if (t < 1.2) { t += dt; busy = true; } if (sw < 1.0) { sw = juce::jmin (1.0, sw + dt / 0.20); busy = true; } typed.setAlpha (juce::jlimit (0.0f, 1.0f, (float) (t / 0.3)) * (1.0f - soft (gone)));
    if (closing) { gone += dt / 0.22; if (gone >= 1) { setVisible (false); closing = false; return false; } busy = true; }
    if (waiting >= -1) { held += dt; busy = true; if (held > 0.11) choose (waiting); }   // resting on it for a moment: on the way to a preset one crosses other folders
    if (carrying)   // over a folded folder for a moment: it opens. At the edge of the list: it goes on
    {
        busy = true; if (goal >= 0 && (goalSince += dt) > 0.6 && folders[(size_t) goal].folded) { folders[(size_t) goal].folded = false; if (onFold) onFold (folders[(size_t) goal].dir, false); } if (hand.x < box().getX() + listLeft) { const float y = hand.y - box().getY() - top; if (y < 26.0f) leftTo -= dt * 260.0; else if (y > leftHigh() - 26.0f) leftTo += dt * 260.0; } if (const int g = dropAt (hand); g != goal) { goal = g; goalSince = 0; }
    }
    for (size_t i = 0; i < openness.size(); ++i) { auto& v = openness[i]; const float want = folders[i].folded ? 0.0f : 1.0f; if (v != want) { v = want > v ? juce::jmin (want, v + (float) dt / 0.26f) : juce::jmax (want, v - (float) dt / 0.26f); busy = true; } }
    for (int i = 0; i < (int) glow.size(); ++i) to (glow[(size_t) i], over.folder == i - 1 ? 1.0f : 0.0f); for (int i = 0; i < (int) foot.size(); ++i) to (foot[(size_t) i], over.foot == i ? 1.0f : 0.0f); for (int i = 0; i < (int) signs.size(); ++i) to (signs[(size_t) i], over.effect == i ? 1.0f : 0.0f); for (int i = 0; i < (int) litItems.size(); ++i) to (litItems[(size_t) i], over.item == i ? 1.0f : 0.0f);
    leftTo = juce::jlimit (0.0, mostLeft(), leftTo); auto glide = [&] (double& v, double want) { if (std::abs (want - v) > 0.004) { v += (want - v) * (1.0 - std::exp (-dt * 16.0)); busy = true; } else v = want; }; glide (scroll, scrollTo); glide (left, leftTo);
    {   // the corner box glides to the chosen folder
        const int deep = chosen < 0 ? 0 : folders[(size_t) chosen].deep; const S n = chosen < 0 ? S ("All") : folders[(size_t) chosen].name; const float w = juce::jmin (listLeft - inset - 76.0f - inner * (float) deep, wide (folderFont (deep), n)); const R want (box().getX() + inset + inner * (float) deep - 9.0f, rowY (chosen) - 15.0f, w + 18.0f, 30.0f);
        if (frame.isEmpty()) frame = want; else { const float k = (float) (1.0 - std::exp (-dt * 20.0)); auto go = [&] (float a, float b) { return std::abs (b - a) < 0.2f ? b : a + (b - a) * k; }; const R f (go (frame.getX(), want.getX()), go (frame.getY(), want.getY()), go (frame.getWidth(), want.getWidth()), go (frame.getHeight(), want.getHeight())); if (f != frame) { frame = f; busy = true; } }
    }
    {   // the corners round the chosen preset; and how long the mouse has been on this one (a long name slides then)
        int k = -1; for (int i = 0; i < (int) list.size() && k < 0; ++i) if (at (list[(size_t) i]).name == current) k = i; const float w = k < 0 ? 0.0f : nameWidth (k); if (k < 0 || picked.width <= 0 || picked.count != (int) list.size() || picked.folder != chosen) picked = { (double) k, w, (int) list.size(), chosen }; else { const double e = 1.0 - std::exp (-dt * 20.0); if (std::abs (k - picked.row) > 0.004 || std::abs (w - picked.width) > 0.2f) { picked.row += (k - picked.row) * e; picked.width += (w - picked.width) * (float) e; busy = true; } else { picked.row = k; picked.width = w; } }
        clock += dt; if (over.item != overWas || over.folder != folderWas) { overWas = over.item; folderWas = over.folder; overSince = clock; } if ((over.item >= 0 && over.item < (int) list.size() && tooLong (at (list[(size_t) over.item]).name, body (15.5f), roomFor (over.item))) || (over.item < 0 && over.folder >= 0)) busy = true;
    }
    repaint(); return busy;
}
float PresetBox::roomFor (int i) const { const auto b = box(); return b.getRight() - inset - 3.0f - iconStep * (float) juce::jmin (12, (int) at (list[(size_t) i]).effects.size()) - (b.getX() + listLeft) - 64.0f; }
float PresetBox::nameWidth (int i) const { return juce::jmin (roomFor (i), wide (body (15.5f), at (list[(size_t) i]).name)); }
// ---- the mouse ----
PresetBox::Spot PresetBox::spotAt (P p) const
{
    Spot s; const auto b = box(); if (! b.contains (p)) return s; for (int i = 0; i < 3; ++i) if (wordAt (i).expanded (10.0f, 6.0f).contains (p)) { s.foot = i == 2 ? 7 : i; return s; } for (int i = 0; i < 3; ++i) { if (i == 0) for (int k = 0; k < 4; ++k) if (const auto r = whoseAt (k); ! r.isEmpty() && r.withTrimmedRight (-22.0f).expanded (9.0f, 6.0f).contains (p)) { s.foot = k < 3 ? 8 + k : 14; return s; } if (whose == 2 && kindAt (i).expanded (12.0f, 6.0f).contains (p)) { s.foot = 11 + i; return s; } } const float y = p.y - b.getY(); if (y < 80.0f) { s.search = p.x < b.getX() + 500.0f; return s; }
    if (p.y > b.getBottom() - 92.0f) { if (! with.isEmpty() && clearAt().expanded (12.0f, 5.0f).contains (p)) { s.foot = 2; return s; } for (int i = 0; i < 2; ++i) if (footWordAt (i).expanded (10.0f, 5.0f).contains (p)) { s.foot = 5 + i; return s; } for (int i = 0; i < everyEffect().size(); ++i) if (R (42.0f, 44.0f).withCentre (effectAt (i)).contains (p)) s.effect = i; return s; }
    if (p.x < b.getX() + listLeft - 14.0f)
    {
        if (favoritesAt().expanded (10.0f, 3.0f).contains (p)) { s.foot = 3; return s; } if (newFolderAt().expanded (10.0f, 3.0f).contains (p)) { s.foot = 4; return s; } if (y < top || y > top + leftHigh()) return s;
        for (int f = -1; f < (int) folders.size(); ++f) if ((f < 0 || standing (f) > 0.9f) && std::abs (p.y - rowY (f)) < rowH * 0.5f) { s.folder = f; if (f >= 0) { s.fold = hasFolders (f) && std::abs (p.x - foldAt (f).x) < 15.0f; s.pencil = own (f) && folders[(size_t) f].deep > 0 && std::abs (p.x - foldAt (f).x - (hasFolders (f) ? 24.0f : 0.0f)) < 12.0f; } return s; } return s;
    }
    if (p.y < b.getY() + top || p.y > listBottom()) return s; const int i = (int) std::floor ((p.y - b.getY() - top) / rowH + scroll); if (juce::isPositiveAndBelow (i, (int) list.size())) { s.item = i; s.heart = p.x < b.getX() + listLeft + 20.0f; s.pencil = at (list[(size_t) i]).file != juce::File() && std::abs (p.x - pencilAt (i).x) < 13.0f; } return s;
}
void PresetBox::mouseMove (const juce::MouseEvent& ev)
{
    const auto p = ev.getEventRelativeTo (this).position; const auto s = spotAt (p); const auto d = p - was; was = p; if (s.folder >= -1 && s.folder != chosen && ! s.fold && ! s.pencil) { if (waiting != s.folder || d.x > std::abs (d.y) * 0.25f + 0.5f) held = 0; waiting = s.folder; } else waiting = -2;
    if (! (s == over)) over = s; setMouseCursor (s.any() ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); run();
}
// one's own presets and folders are dragged into another folder
int PresetBox::dropAt (P p) const
{
    if (p.x > box().getX() + listLeft - 14.0f || p.y < box().getY() + top || p.y > box().getY() + top + leftHigh()) return -1; for (int f = 0; f < (int) folders.size(); ++f) if (own (f) && standing (f) > 0.9f && std::abs (p.y - rowY (f)) < rowH * 0.5f) { const auto& d = folders[(size_t) f].dir; return d == carried.getParentDirectory() || (carriesFolder && (d == carried || d.isAChildOf (carried))) ? -1 : f; } return -1;
}
void PresetBox::mouseDown (const juce::MouseEvent& e)
{
    carried = juce::File(); carrying = false; goal = -1; if (closing || e.mods.isPopupMenu()) return; const auto s = spotAt (e.position); if (s.heart || s.fold || s.pencil) return; if (s.item >= 0) { carried = at (list[(size_t) s.item]).file; carriedName = at (list[(size_t) s.item]).name; carriesFolder = false; } else if (own (s.folder) && folders[(size_t) s.folder].deep > 0) { carried = folders[(size_t) s.folder].dir; carriedName = folders[(size_t) s.folder].name; carriesFolder = true; }
}
void PresetBox::mouseDrag (const juce::MouseEvent& e)
{
    if (carried == juce::File() || (! carrying && e.getDistanceFromDragStart() < 7)) return; carrying = true; waiting = -2; over = {}; hand = e.position; const int g = dropAt (hand); if (g != goal) { goal = g; goalSince = 0; } setMouseCursor (juce::MouseCursor::DraggingHandCursor); run();
}
void PresetBox::pressed (const juce::MouseEvent& e)
{
    if (closing || t < 0.05 || (above != nullptr && above->isVisible())) return; if (bar != nullptr && (e.eventComponent == bar || bar->isParentOf (e.eventComponent))) return; if (auto* p = getParentComponent(); p == nullptr || ! (p == e.eventComponent || p->isParentOf (e.eventComponent))) return;
    if (! box().contains (e.getEventRelativeTo (this).position)) { close(); return; } if (e.eventComponent == this && typed.hasKeyboardFocus (true)) grabKeyboardFocus();
}
void PresetBox::mouseUp (const juce::MouseEvent& ev)
{
    if (carrying) { carrying = false; const int g = dropAt (ev.position); const auto what = std::exchange (carried, juce::File()); goal = -1; setMouseCursor (juce::MouseCursor::NormalCursor); run(); if (g >= 0 && ! closing && onDrop) onDrop (what, folders[(size_t) g].dir); return; } carried = juce::File();
    if (closing || ! wasClick (ev)) return; const auto s = spotAt (ev.position); if (s.search) { if (isShowing()) typed.grabKeyboardFocus(); return; }
    if (ev.mods.isPopupMenu() || s.pencil) { juce::File f; if (s.item >= 0) f = at (list[(size_t) s.item]).file; else if (own (s.folder) && folders[(size_t) s.folder].deep > 0) f = folders[(size_t) s.folder].dir; if (f != juce::File() && onName) onName (f); return; }
    if (s.folder >= -1) { if (s.fold) setFolded (s.folder, ! folders[(size_t) s.folder].folded); else choose (s.folder); return; }
    if (s.effect >= 0) { const auto& n = everyEffect()[s.effect]; if (with.contains (n)) with.removeString (n); else with.add (n); sift (true); return; }
    if (s.item >= 0 && s.heart) { const auto r = list[(size_t) s.item]; auto& x = folders[(size_t) r.folder].items[(size_t) r.item]; x.heart = ! x.heart; if (onHeart) onHeart (x.key, x.heart); if (hearts) { const double k = scroll; sift (true); scroll = scrollTo = juce::jlimit (0.0, most(), k); } repaint(); return; }
    if (s.item >= 0) { pick (at (list[(size_t) s.item]).id); return; } if (s.foot == 7) close(); else if (s.foot == 0) pick (1); else if (s.foot == 1) pick (mine() ? 2 : 3); else if (s.foot == 2) setWith ({}); else if (s.foot == 3) setHearts (! hearts); else if (s.foot == 14) setWhose (3); else if (s.foot >= 11) setKind (s.foot - 11); else if (s.foot >= 8) setWhose (s.foot - 8); else if (s.foot >= 5) setAny (s.foot == 6); else if (s.foot == 4 && onNewFolder) onNewFolder (own (chosen) ? folders[(size_t) chosen].dir : juce::File());
}
void PresetBox::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (e.position.x < box().getX() + listLeft - 14.0f) leftTo = juce::jlimit (0.0, mostLeft(), leftTo - (double) w.deltaY * 420.0); else scrollTo = juce::jlimit (0.0, most(), scrollTo - (double) w.deltaY * 14.0); waiting = -2; run();
}
// ---- the picture ----
void PresetBox::paint (juce::Graphics& g)
{
    const float op = easeOut (t / 0.30) * (1.0f - soft (gone)); if (op < 0.01f) return; g.fillAll (juce::Colours::black.withAlpha (0.74f * op)); const auto b = box(); g.setColour (juce::Colours::black.withAlpha (op)); g.fillRoundedRectangle (b, 18.0f);
    const auto W = paper(), lit = menuLit (soundColours().c); auto in = [&] (double i) { return juce::jlimit (0.0f, 1.0f, (float) ((t - 0.05 - 0.016 * i) / 0.28)) * (1.0f - soft (gone)); }; const auto small = body (12.5f), name = body (15.5f); const float x0 = b.getX() + inset, x1 = b.getRight() - inset;
    { const P c (x0 + 10.0f, b.getY() + 45.0f); g.setColour (W.withAlpha (0.75f * in (0))); g.drawEllipse (R (15.5f, 15.5f).withCentre (c + P (-2.0f, -2.0f)), 2.2f); g.drawLine (c.x + 4.4f, c.y + 4.4f, c.x + 10.6f, c.y + 10.6f, 2.6f); }
    for (int i = 0; i < 3; ++i) { const auto r = wordAt (i); put (g, headWord (i, mine()), r.getX(), r.getCentreY(), r.getWidth() + 6.0f, body (14.0f), W.withAlpha (0.5f).interpolatedWith (lit, juce::jmax (foot[i == 2 ? 7 : (size_t) i], i == 0 && current.isEmpty() ? 1.0f : 0.0f)).withMultipliedAlpha (in (1))); }
    {   // whose they are, and of one's own: with files or without
        const auto f = body (14.5f, true); auto row = [&] (const char* const* words, int n, int on, auto at_, int first) { for (int i = 0; i < n; ++i) { const auto r = at_ (i); const bool is = on == i; put (g, words[i], r.getX(), r.getCentreY(), r.getWidth() + 6.0f, f, (is ? lit : W.withAlpha (0.55f + 0.40f * foot[(size_t) (first + i)])).withMultipliedAlpha (in (2))); if (is && framesOn()) drawCorners (g, r.expanded (10.0f, 1.5f), lit.withMultipliedAlpha (in (2)), 6.5f); } };
        for (int i = 0; i < (total (3) > 0 ? 4 : 3); ++i) { const auto r = whoseAt (i); const bool is = whose == i; const float h = foot[(size_t) (i < 3 ? 8 + i : 14)]; const S n (total (i)); put (g, whoseWords[i], r.getX(), r.getCentreY(), r.getWidth() + 6.0f, f, (is ? lit : W.withAlpha (0.55f + 0.40f * h)).withMultipliedAlpha (in (2))); put (g, n, r.getRight() + 5.0f, r.getCentreY() + 1.0f, 60.0f, small, (is ? lit.withAlpha (0.60f) : W.withAlpha (0.34f + 0.20f * h)).withMultipliedAlpha (in (2))); if (is && framesOn()) drawCorners (g, R (r.getX(), r.getY(), r.getWidth() + 5.0f + wide (small, n), r.getHeight()).expanded (8.0f, 1.5f), lit.withMultipliedAlpha (in (2)), 6.5f); }
        if (whose == 2) row (kindWords, 3, kind, [this] (int i) { return kindAt (i); }, 11);
    }
    {   // the folders
        juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (R (x0 - 14.0f, b.getY() + top - 2.0f, listLeft - inset + 6.0f, leftHigh() + 4.0f).toNearestInt());
        for (int f = -1; f < (int) folders.size(); ++f)
        {
            const float there = f < 0 ? 1.0f : standing (f); if (there < 0.03f) continue; const float y = rowY (f); if (y < b.getY() + top - rowH || y > b.getY() + top + leftHigh() + rowH) continue; const int deep = f < 0 ? 0 : folders[(size_t) f].deep; const S n = f < 0 ? S ("All") : folders[(size_t) f].name; const bool on = carrying ? f >= 0 && f == goal : f == chosen; const auto font = folderFont (deep);
            const float a = in (3 + f * 0.7) * there, x = x0 + inner * (float) deep, room = listLeft - inset - 76.0f - inner * (float) deep, w = juce::jmin (room, wide (font, n)), h = glow[(size_t) (f + 1)]; if (deep > 0) { const float lx = x - inner + 7.0f, up = f > 0 ? rowY (parentOf (f)) + 14.0f : y; g.setColour (W.withAlpha (0.16f * a)); g.fillRect (R (lx, up, 1.2f, juce::jmax (0.0f, y - up + 1.0f))); g.fillRect (R (lx, y, 10.0f, 1.2f)); }
            drawSlidingName (g, n, R (x, y - 18.0f, w + 1.0f, 36.0f), font, (on ? lit : W.withAlpha (0.60f + 0.32f * h)).withMultipliedAlpha (a), juce::Colours::black, over.folder == f && over.item < 0 ? clock - overSince : -1.0); const float cx = x + w + (on ? 17.0f : 8.0f); const S c (count (f)); put (g, c, cx, y + 2.0f, 40.0f, small, W.withAlpha (0.34f * a)); if (f < 0) continue;
            const auto at_ = foldAt (f); if (hasFolders (f)) chevron (g, at_, soft (openness[(size_t) f]), W.withAlpha ((over.folder == f && over.fold ? 1.0f : 0.62f) * a)); if (own (f) && deep > 0 && h > 0.02f) drawPencil (g, { at_.x + (hasFolders (f) ? 24.0f : 0.0f), at_.y }, 12.0f, (over.pencil ? lit : W.withAlpha (0.7f)).withMultipliedAlpha (a * h));
        }
        if (! carrying) { if (framesOn()) drawCorners (g, frame, lit.withMultipliedAlpha (in (3 + chosen * 0.7)), 6.5f); } else if (goal >= 0) { const auto& q = folders[(size_t) goal]; const float w = juce::jmin (listLeft - inset - 76.0f - inner * (float) q.deep, wide (folderFont (q.deep), q.name)); drawCorners (g, R (x0 + inner * (float) q.deep - 9.0f, rowY (goal) - 15.0f, w + 18.0f, 30.0f), lit.withMultipliedAlpha (op), 6.5f); }
    }
    {
        const auto r = newFolderAt(), h = favoritesAt(); const float a = in (10); g.setColour (W.withAlpha (0.10f * a)); g.fillRect (R (x0, r.getY() - 8.0f, listLeft - inset - 40.0f, 1.0f)); drawFolder (g, { x0 + 8.0f, r.getCentreY() }, W.withAlpha ((0.60f + 0.40f * foot[4]) * a), lit.withMultipliedAlpha (a)); put (g, "New folder", x0 + 26.0f, r.getCentreY() + 0.5f, 120.0f, body (14.0f, true), W.withAlpha ((0.60f + 0.40f * foot[4]) * a));
        drawHeart (g, { x0 + 8.0f, h.getCentreY() }, 17.0f, hearts, W.withAlpha ((0.55f + 0.40f * foot[3]) * a)); put (g, "Favorites", x0 + 26.0f, h.getCentreY(), 120.0f, body (14.0f, true), (hearts ? lit : W.withAlpha (0.55f + 0.40f * foot[3])).withMultipliedAlpha (a)); if (hearts) drawCorners (g, h.expanded (7.0f, 1.0f), lit.withMultipliedAlpha (a), 6.5f);
    }
    {   // the presets
        juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (R (b.getX() + listLeft - 8.0f, b.getY() + top, b.getWidth() - listLeft, listBottom() - b.getY() - top).toNearestInt()); const float rows = (listBottom() - b.getY() - top) / rowH;
        for (int pass = 0; pass < 2; ++pass)
        {
            const auto& items = pass ? list : old; const float q = pass ? soft (sw) : 1.0f - soft (sw); if (q < 0.01f) continue; const double off = pass ? scroll : oldScroll; const int home = pass ? chosen : oldChosen;
            for (int i = juce::jmax (0, (int) off); i < (int) items.size() && (float) i < (float) off + rows + 1.0f; ++i)
            {
                const auto& r = items[(size_t) i]; if (r.folder >= (int) folders.size() || r.item >= (int) folders[(size_t) r.folder].items.size()) continue; const auto& it = at (r); const float y = b.getY() + top + rowH * ((float) (i - off) + 0.5f), h = pass && i < (int) litItems.size() ? litItems[(size_t) i] : 0.0f, now = it.name == current ? 1.0f : 0.0f, a = q * in (5 + i - off); const int n = juce::jmin (12, (int) it.effects.size()); const float x = b.getX() + listLeft, end = x1 - 3.0f, room = end - iconStep * (float) n - x - 64.0f;
                drawHeart (g, { x + 7.0f, y }, 14.0f, it.heart, W.withAlpha ((it.heart ? 1.0f : over.heart && over.item == i ? 0.9f : 0.24f + 0.36f * h) * a)); drawSlidingName (g, it.name, R (x + 30.0f, y - 18.0f, room, 36.0f), name, W.withAlpha (0.82f + 0.18f * h).interpolatedWith (lit, now).withMultipliedAlpha (a), juce::Colours::black, pass && over.item == i ? clock - overSince : -1.0);
                const float files = it.files ? wide (small, "with files") + 14.0f : 0.0f; if (it.files) put (g, "with files", x + wide (name, it.name) + 44.0f + (now > 0.5f && framesOn() ? 11.0f : 0.0f), y + 1.0f, juce::jmax (0.0f, room - wide (name, it.name) - 16.0f), small, (now > 0.5f ? lit : W).withMultipliedAlpha ((0.50f + 0.20f * h) * a));
                if (r.folder != home) { const float w = files + wide (name, it.name) + 38.0f + (now > 0.5f && framesOn() ? 11.0f : 0.0f); put (g, pathOf (r.folder, home), x + w, y + 1.0f, juce::jmax (0.0f, room + 26.0f - w), small, W.withAlpha (0.36f * a)); } if (it.file != juce::File() && h > 0.02f && pass) drawPencil (g, pencilAt (i), 12.0f, (over.pencil && over.item == i ? lit : W.withAlpha (0.7f)).withMultipliedAlpha (a * h));
                float xx = end; for (int e = n; --e >= 0; xx -= iconStep) fxart::drawIcon (g, R (18.0f, 18.0f).withCentre ({ xx, y }), it.effects[(size_t) e], (with.contains (it.effects[(size_t) e]) || now > 0.5f ? lit : W.withAlpha (0.50f + 0.42f * h)).withMultipliedAlpha (a));
            }
            if (framesOn() && pass && picked.width > 0 && op > 0.01f) { const float y = b.getY() + top + rowH * ((float) (picked.row - scroll) + 0.5f); drawWordFrame (g, R (b.getX() + listLeft + 30.0f, y - 8.0f, picked.width, 16.0f), 15.5f, lit.withMultipliedAlpha (q * in (5))); }   // (V17.0.1: the chosen preset has the same corners as its folder; they glide to the next one)
            if (items.empty() && pass) put (g, query.isEmpty() && with.isEmpty() ? hearts ? "No favorites yet" : "Nothing here yet" : "Nothing like that here", b.getX() + listLeft + 26.0f, b.getY() + top + rowH * 0.5f, 300.0f, name, W.withAlpha (0.42f * q * in (5)));
        }
    }
    if (most() > 0) { const float track = listBottom() - b.getY() - top - 16.0f, all = (float) list.size(), len = juce::jmax (26.0f, track * (all - (float) most()) / all); g.setColour (W.withAlpha (0.20f * op * soft (sw))); g.fillRoundedRectangle (b.getRight() - 14.0f, b.getY() + top + 8.0f + (track - len) * (float) (scroll / most()), 3.0f, len, 1.5f); }
    if (carrying) { const auto f = body (15.5f); const float w = wide (f, carriedName), y = goal >= 0 ? rowY (goal) : hand.y + 6.0f; float x = hand.x + 26.0f; if (goal >= 0) { const auto& q = folders[(size_t) goal]; x = juce::jmax (x, box().getX() + inset + inner * (float) q.deep + wide (folderFont (q.deep), q.name) + 74.0f); }   // (beside the folder's name, never over it)
        g.setColour (juce::Colours::black.withAlpha (0.82f * op)); g.fillRoundedRectangle (x - 10.0f, y - 15.0f, w + (carriesFolder ? 44.0f : 20.0f), 30.0f, 9.0f); if (carriesFolder) drawFolder (g, { x + 8.0f, y }, lit.withMultipliedAlpha (op)); put (g, carriedName, x + (carriesFolder ? 24.0f : 0.0f), y, w + 6.0f, f, lit.withMultipliedAlpha (op)); }
    // every effect, to click on and off
    g.setColour (W.withAlpha (0.09f * op)); g.fillRect (R (x0, b.getBottom() - 92.0f, x1 - x0, 1.0f)); const float a = in (12), y = b.getBottom() - 70.0f; const auto f = body (13.0f); for (int i = 0; i < 2; ++i) { const auto r = footWordAt (i); const bool on = any == (i == 1); put (g, footWords[i], r.getX(), y, r.getWidth() + 6.0f, f, (on ? lit : W.withAlpha (0.46f + 0.40f * foot[(size_t) (5 + i)])).withMultipliedAlpha (a)); }   // (his wish of 29 December)
    const float from = footWordAt (1).getRight() + 26.0f; const S s = with.joinIntoString (any ? " or " : " and "); if (s.isNotEmpty()) put (g, s, from, y, clearAt().getX() - from - 16.0f, f, W.withAlpha (0.8f * a));
    if (over.effect >= 0 && ! with.contains (everyEffect()[over.effect])) put (g, everyEffect()[over.effect], from + (s.isEmpty() ? 0.0f : wide (f, s) + 12.0f), y, 200.0f, f, W.withAlpha (0.8f * a * signs[(size_t) over.effect])); if (! with.isEmpty()) put (g, "Clear", clearAt().getX(), y, 60.0f, f, W.withAlpha (0.6f).interpolatedWith (lit, foot[2]).withMultipliedAlpha (a));
    for (int i = 0; i < everyEffect().size(); ++i) { const bool on = with.contains (everyEffect()[i]); const auto c = effectAt (i); const float z = on ? 22.0f : 20.0f; fxart::drawIcon (g, R (z, z).withCentre (c), everyEffect()[i], (on ? lit : W.withAlpha (0.56f + 0.40f * signs[(size_t) i])).withMultipliedAlpha (in (12 + i * 0.4))); if (on) drawCorners (g, R (34.0f, 34.0f).withCentre (c), lit.withMultipliedAlpha (a), 6.5f); }
}
void PresetBox::paintOverChildren (juce::Graphics& g) { if (! typed.isEmpty()) return; const float a = juce::jlimit (0.0f, 1.0f, (float) ((t - 0.05) / 0.28)) * (1.0f - soft (gone)); const auto b = box(); put (g, "Search a preset", b.getX() + inset + 38.0f, b.getY() + 45.0f, 320.0f, light (25.0f), paper().withAlpha (0.34f * a)); }

// ---- the name of a preset or a folder, and where it goes ----
PresetNamer::PresetNamer()
{
    setVisible (false); addAndMakeVisible (typed); typed.setJustification (juce::Justification::centred); typed.setSelectAllWhenFocused (false); typed.setInputRestrictions (64); typed.onTextChange = [this] { look(); }; typed.onReturnKey = [this] { go(); }; typed.onEscapeKey = [this] { if (listing) { listing = false; repaint(); } else if (waiting != nullptr) back ({}); else close(); }; setWantsKeyboardFocus (true);
}
void PresetNamer::open (Job j) { waiting = nullptr; turnTo (std::move (j), true); }
// "Add folder": the page turns into the one that names a folder; done or not, the page before is there again with what was typed, and the new folder is the one it goes into
void PresetNamer::addFolder()
{
    if (! adds() || waiting != nullptr) return; job.text = typed.getText(); auto was = std::make_unique<Job> (job); Job j; j.title = "New folder"; j.empty = "Name this folder"; j.go = "Create"; j.places = job.places; j.in = job.in; j.check = [] (const S& n, const juce::File& d) { return d.getChildFile (n).exists() ? S ("!It is there already") : S(); };
    j.done = [this, make = job.newFolder] (const S& n, const juce::File& d) { back (make (n, d)); }; turnTo (std::move (j), false); waiting = std::move (was);
}
void PresetNamer::back (const juce::File& chosen_) { if (waiting == nullptr) return; Job j = *waiting; waiting = nullptr; if (chosen_ != juce::File()) { if (j.again) j.places = j.again(); j.in = chosen_; } turnTo (std::move (j), false); }
void PresetNamer::turnTo (Job j, bool fresh)
{
    job = std::move (j); if (std::none_of (job.places.begin(), job.places.end(), [this] (const Place& p) { return p.dir == job.in; }) && ! job.places.empty()) job.in = job.places.front().dir; typeLook (typed, menuLit (soundColours().c), juce::Justification::centred, juce::Colours::transparentBlack); typed.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack); typed.setOpaque (false); typed.setFont (light (31.0f)); typed.setText (job.text, false); typed.applyFontToAllText (light (31.0f)); typed.applyColourToAllText (menuLit (soundColours().c)); typed.setReadOnly (job.ask); typed.setCaretVisible (! job.ask); typed.setInterceptsMouseClicks (! job.ask, ! job.ask); listing = closing = false; over = -1; first = 0; gone = listed = 0; if (fresh) t = 0; look(); resized(); setVisible (true); toFront (false); last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); if (isShowing()) { typed.grabKeyboardFocus(); if (job.ask) typed.setHighlightedRegion ({}); else if (fresh) typed.selectAll(); else typed.moveCaretToEnd(); }
}
void PresetNamer::close() { if (! isVisible() || closing) return; closing = true; if (typed.hasKeyboardFocus (true)) typed.giveAwayKeyboardFocus(); startTimerHz (60); }
void PresetNamer::settleForTests() { t = 1; listed = listing ? 1 : 0; if (closing) { setVisible (false); closing = false; } stopTimer(); repaint(); }
void PresetNamer::look() { const auto n = juce::File::createLegalFileName (typed.getText().trim()); word = job.go; can = n.isNotEmpty(); if (can && job.check) if (const auto w = job.check (n, job.in); w.startsWith ("!")) { can = false; word = w.substring (1); } else if (w.isNotEmpty()) word = w; repaint(); }
void PresetNamer::go (bool more) { if (! can || closing) return; const auto n = juce::File::createLegalFileName (typed.getText().trim()); const auto d = more ? job.doMore : job.done; const auto in = job.in; if (waiting == nullptr && ! more) close(); if (d) d (n, in); }
void PresetNamer::resized() { const P c ((float) getWidth() * 0.5f, (float) getHeight() * 0.43f); typed.setBounds (R (juce::jmin (900.0f, (float) getWidth() - 160.0f), 48.0f).withCentre (c).toNearestInt()); }
S PresetNamer::placeName() const
{
    int k = -1; for (int i = 0; i < (int) job.places.size(); ++i) if (job.places[(size_t) i].dir == job.in) k = i; if (k < 0) return {}; S s = job.places[(size_t) k].name; int deep = job.places[(size_t) k].deep; for (int i = k; --i >= 0 && deep > 1;) if (job.places[(size_t) i].deep < deep) { deep = job.places[(size_t) i].deep; s = job.places[(size_t) i].name + " / " + s; } return s;   // (the first, one's presets themselves, only where nothing else is said)
}
R PresetNamer::panel() const { float w = 190.0f; for (auto& p : job.places) w = juce::jmax (w, 72.0f + 18.0f * (float) p.deep + wide (body (13.5f, true), p.name)); const auto r = spot (2); return R (juce::jmin (w, 420.0f), rowH * (float) (shown() + (adds() ? 1 : 0)) + (adds() ? 23.0f : 14.0f)).withCentre ({ r.getCentreX(), 0 }).withY (r.getBottom() + 4.0f); }
R PresetNamer::spot (int k) const
{
    const auto c = typed.getBounds().toFloat().getCentre(); if (k < 2 || k == 4 || k == 7) { const auto f = body (13.5f, true); const float a = wide (f, "Cancel"), b = wide (f, word), m = job.more.isEmpty() ? 0.0f : wide (f, job.more), o = job.also.isEmpty() ? 0.0f : wide (f, job.also) + 44.0f, x = c.x - (a + 44.0f + b + o + (m > 0 ? 44.0f + m : 0.0f)) * 0.5f, y = c.y + (job.ask ? 50.0f : 90.0f) + below(); if (k == 7) return o > 0 ? R (x + a + b + 88.0f, y, o - 44.0f, 28.0f) : R(); if (k == 4) return m > 0 ? R (x + a + b + 88.0f + o, y, m, 28.0f) : R(); return R (k == 0 ? x : x + a + 44.0f, y, k == 0 ? a : b, 28.0f); }
    if (k == 5 || k == 6) { if (job.either.size() < 2) return {}; const auto f = body (14.0f, true); const float n = wide (f, job.eitherName) + 34.0f, a = wide (f, job.either[0]), b = wide (f, job.either[1]), x = c.x - (n + a + 40.0f + b) * 0.5f + n; return R (k == 5 ? x : x + a + 40.0f, c.y + 74.0f, k == 5 ? a : b, 28.0f); }
    if (k == 2 && job.ask) return {};
    if (k == 2) { const auto f = body (14.0f, true); const float w = wide (f, "In") + wide (f, placeName()) + 60.0f; return R (w, 28.0f).withCentre ({ c.x, c.y + 42.0f }); } const auto p = panel(); if (k == 3) return { p.getX() + 6.0f, p.getBottom() - 7.0f - rowH, p.getWidth() - 12.0f, rowH }; return { p.getX() + 6.0f, p.getY() + 7.0f + rowH * (float) (k - 10 - first), p.getWidth() - 12.0f, rowH };
}
int PresetNamer::under (P p) const { if (listing) { if (adds() && spot (3).contains (p)) return 3; for (int i = first; i < juce::jmin ((int) job.places.size(), first + shown()); ++i) if (spot (10 + i).contains (p)) return 10 + i; } for (int k : { 0, 1, 2, 4, 5, 6, 7 }) if (! spot (k).isEmpty() && spot (k).expanded (12.0f, 5.0f).contains (p)) return listing && k != 2 && panel().contains (p) ? -1 : k; return -1; }
void PresetNamer::timerCallback()
{
    const double n = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.0, 0.05, (n - last) * 0.001); last = n; t += dt; if (closing) { gone += dt / 0.18; if (gone >= 1) { stopTimer(); setVisible (false); closing = false; return; } } listed = juce::jlimit (0.0, 1.0, listed + (listing ? dt : -dt) / 0.16); typed.setAlpha (juce::jlimit (0.0f, 1.0f, (float) (t / 0.25)) * (1.0f - soft (gone))); if (t > 0.6 && ! closing && (listed <= 0 || listed >= 1)) stopTimer(); repaint();
}
void PresetNamer::paint (juce::Graphics& g)
{
    const float a = easeOut (t / 0.25) * (1.0f - soft (gone)); g.fillAll (juce::Colours::black.withAlpha (0.90f * a)); if (a < 0.01f) return; const auto W = paper(), lit = menuLit (soundColours().c); const auto c = typed.getBounds().toFloat().getCentre(); const auto big = light (31.0f), f = body (14.0f, true), h = body (13.5f, true);
    put (g, job.title, c.x - 200.0f, c.y - 46.0f, 400.0f, body (13.0f, true), W.withAlpha (0.62f * a), juce::Justification::centred); const bool none = typed.isEmpty(); if (none) put (g, job.empty, c.x - 300.0f, c.y, 600.0f, big, W.withAlpha (0.28f * a), juce::Justification::centred); if (! job.ask) drawPencil (g, { c.x + 0.5f * juce::jmin (typed.getBounds().toFloat().getWidth(), wide (big, none ? job.empty : typed.getText())) + 28.0f, c.y + 1.0f }, 15.0f, lit.withMultipliedAlpha (a));
    if (const auto r = spot (2); ! r.isEmpty()) { const float o = over == 2 || listing ? 1.0f : 0.0f; put (g, "In", r.getX(), r.getCentreY(), 30.0f, f, W.withAlpha (0.45f * a)); const float ix = r.getX() + wide (f, "In") + 18.0f; drawFolder (g, { ix, r.getCentreY() }, W.withAlpha ((0.70f + 0.30f * o) * a)); put (g, placeName(), ix + 16.0f, r.getCentreY(), 500.0f, f, W.withAlpha ((0.90f + 0.10f * o) * a)); chevron (g, { r.getRight() - 4.0f, r.getCentreY() }, 1.0f - 2.0f * soft (listed), W.withAlpha ((0.60f + 0.40f * o) * a)); }
    const float under_ = 1.0f - soft (listed);
    if (job.either.size() > 1)   // what the preset holds: two answers, the chosen one lit and in its corners, and a line that says what that means
    {
        const auto s = spot (5); put (g, job.eitherName, s.getX() - wide (f, job.eitherName) - 34.0f, s.getCentreY(), 300.0f, f, W.withAlpha (0.45f * a * under_)); for (int k = 0; k < 2; ++k) { const auto q = spot (5 + k); const bool on = job.pick == k; put (g, job.either[k], q.getX(), q.getCentreY(), q.getWidth() + 6.0f, f, (on ? lit : W.withAlpha (over == 5 + k ? 1.0f : 0.62f)).withMultipliedAlpha (a * under_)); if (on && framesOn()) drawCorners (g, q.expanded (10.0f, -2.5f), lit.withMultipliedAlpha (a * under_), 6.0f); }
        put (g, job.eitherSays[job.pick], c.x - 300.0f, s.getBottom() + 12.0f, 600.0f, body (13.0f), W.withAlpha (0.55f * a * under_), juce::Justification::centred);
    }
    if (job.note.isNotEmpty() && (job.ask || word != job.go) && can) put (g, job.note, c.x - 300.0f, c.y + (job.ask ? 34.0f : 72.0f) + below(), 600.0f, body (13.0f), W.withAlpha (0.62f * a * (1.0f - soft (listed))), juce::Justification::centred);
    for (int k : { 0, 1, 7, 4 }) { const auto s = spot (k); if (s.isEmpty()) continue; put (g, k == 7 ? job.also : k == 4 ? job.more : k ? word : S ("Cancel"), s.getX(), s.getCentreY(), s.getWidth() + 6.0f, h, (k == 1 ? can ? over == k ? lit.brighter (0.4f) : lit : W.withAlpha (0.35f) : W.withAlpha (over == k ? 1.0f : 0.62f)).withMultipliedAlpha (a * under_)); }
    if (listed > 0)
    {
        const float q = soft (listed) * a; const auto p = panel(); g.setColour (juce::Colours::black.withAlpha (q)); g.fillRoundedRectangle (p, 12.0f); g.setColour (W.withAlpha (0.12f * q)); g.drawRoundedRectangle (p, 12.0f, 1.0f);
        for (int i = first; i < juce::jmin ((int) job.places.size(), first + shown()); ++i) { const auto s = spot (10 + i); const auto& z = job.places[(size_t) i]; const bool hot = over == 10 + i, on = z.dir == job.in; const float x = s.getX() + 16.0f + 18.0f * (float) z.deep; drawFolder (g, { x, s.getCentreY() }, (on ? lit : W.withAlpha (hot ? 1.0f : 0.55f)).withMultipliedAlpha (q)); put (g, z.name, x + 18.0f, s.getCentreY(), s.getRight() - x - 22.0f, h, (on ? lit : W.withAlpha (hot ? 1.0f : 0.78f)).withMultipliedAlpha (q)); }
        if (adds()) { const auto s = spot (3); const bool hot = over == 3; g.setColour (W.withAlpha (0.12f * q)); g.fillRect (R (s.getX() + 8.0f, s.getY() - 5.0f, s.getWidth() - 16.0f, 1.0f)); const float x = s.getX() + 16.0f; drawFolder (g, { x, s.getCentreY() }, W.withAlpha ((hot ? 1.0f : 0.62f) * q), lit.withMultipliedAlpha (q)); put (g, "Add folder", x + 18.0f, s.getCentreY(), s.getRight() - x - 22.0f, h, W.withAlpha ((hot ? 1.0f : 0.78f) * q)); }
    }
}
void PresetNamer::mouseMove (const juce::MouseEvent& e) { const int o = under (e.position); if (o != over) { over = o; repaint(); } setMouseCursor (o >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void PresetNamer::mouseExit (const juce::MouseEvent&) { over = -1; repaint(); }
void PresetNamer::mouseUp (const juce::MouseEvent& e)
{
    if (closing || ! wasClick (e)) return; const int o = under (e.position); if (o >= 10) { job.in = job.places[(size_t) (o - 10)].dir; listing = false; look(); } else if (o == 3) { listing = false; addFolder(); return; } else if (o == 2) { listing = ! listing; int k = 0; for (int i = 0; i < (int) job.places.size(); ++i) if (job.places[(size_t) i].dir == job.in) k = i; first = juce::jlimit (0, juce::jmax (0, (int) job.places.size() - shown()), k - 4); } else if (listing) listing = false; else if (o == 0) { if (waiting != nullptr) { back ({}); return; } close(); } else if (o == 5 || o == 6) { job.pick = o - 5; if (job.onPick) job.onPick (job.pick); } else if (o == 7) { const auto d = job.doAlso; close(); if (d) d(); return; } else if (o == 1 || o == 4) { go (o == 4); if (o == 4) return; } if (! closing && isVisible()) { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); } repaint();
}
void PresetNamer::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { if (! listing) return; rolled -= w.deltaY * 12.0f; const int by = (int) rolled; rolled -= (float) by; first = juce::jlimit (0, juce::jmax (0, (int) job.places.size() - shown()), first + by); over = -1; repaint(); }
bool PresetNamer::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey) { if (listing) { listing = false; startTimerHz (60); } else if (waiting != nullptr) back ({}); else close(); return true; } return false; }
}
