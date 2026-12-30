#include "InkMenu.h"
#include "PluginSearch.h"

namespace triad::search
{
using namespace triad::ui;

namespace
{
juce::String compact (const juce::String& s)
{
    juce::String out;
    for (auto c : s.toLowerCase())
        if (juce::CharacterFunctions::isLetterOrDigit (c)) out += c;
    return out;
}
juce::StringArray wordsOf (const juce::String& s)
{
    juce::StringArray words;
    words.addTokens (s.toLowerCase(), " -_./()[]:", "");
    words.removeEmptyStrings();
    return words;
}
// How well one search word fits a plug-in (lower is better; -1: not at all).
int rankWord (const juce::String& word, const juce::String& name, const juce::StringArray& nameWords, const juce::String& maker,
              const juce::StringArray& makerWords)
{
    if (name == word) return 0;
    if (name.startsWith (word)) return 1;
    for (const auto& w : nameWords) if (w.startsWith (word)) return 2;
    if (name.contains (word)) return 3;
    const auto c = compact (word);
    if (c.isNotEmpty() && compact (name).contains (c)) return 4;
    if (maker.startsWith (word)) return 5;
    for (const auto& w : makerWords) if (w.startsWith (word)) return 5;
    if (maker.contains (word) || (c.isNotEmpty() && compact (maker).contains (c))) return 6;
    return -1;
}
int formatOrder (const juce::String& format) { return format == "VST3" ? 1 : format == "AU" ? 2 : 0; }   // built in first
}

std::vector<int> match (const std::vector<EffectEntry>& entries, const juce::String& query, const std::function<bool (const EffectEntry&)>& isFavourite)
{
    const auto q = query.trim().toLowerCase();
    juce::StringArray words;
    words.addTokens (q, " ", "");
    words.removeEmptyStrings();
    struct Hit { int index, rank; bool favourite; };
    std::vector<Hit> hits;
    for (int i = 0; i < (int) entries.size(); ++i)
    {
        const auto& e = entries[(size_t) i];
        if (e.crashed) continue;
        int rank = 0;
        if (! words.isEmpty())
        {
            const auto name = e.name.toLowerCase(), maker = e.manufacturer.toLowerCase();
            const auto nameWords = wordsOf (e.name), makerWords = wordsOf (e.manufacturer);
            // The whole query first ("pro q" is "Pro-Q 3"), then word by word.
            rank = words.size() > 1 ? rankWord (q, name, nameWords, maker, makerWords) : -1;
            if (rank < 0)
            {
                for (const auto& w : words)
                {
                    const int r = rankWord (w, name, nameWords, maker, makerWords);
                    if (r < 0) { rank = -1; break; }
                    rank = juce::jmax (rank, r);
                }
            }
        }
        if (rank >= 0) hits.push_back ({ i, rank, isFavourite != nullptr && isFavourite (e) });
    }
    std::stable_sort (hits.begin(), hits.end(), [&entries] (const Hit& a, const Hit& b)
    {
        if (a.rank != b.rank) return a.rank < b.rank;
        if (a.favourite != b.favourite) return a.favourite;
        const auto& ea = entries[(size_t) a.index];
        const auto& eb = entries[(size_t) b.index];
        if (const int byName = ea.name.compareIgnoreCase (eb.name); byName != 0) return byName < 0;
        if (ea.verified != eb.verified) return ea.verified;
        return formatOrder (ea.format) < formatOrder (eb.format);
    });
    std::vector<int> out;
    out.reserve (hits.size());
    for (const auto& h : hits) out.push_back (h.index);
    return out;
}

void drawMagnifier (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour colour)
{
    const auto s = juce::jmin (area.getWidth(), area.getHeight());
    const auto r = area.withSizeKeepingCentre (s, s);
    const auto lens = juce::Rectangle<float> (r.getX() + s * 0.08f, r.getY() + s * 0.08f, s * 0.6f, s * 0.6f);
    g.setColour (colour);
    g.drawEllipse (lens, juce::jmax (1.4f, s * 0.11f));
    juce::Path handle;
    const auto c = lens.getCentre();
    const auto a = c + juce::Point<float> (lens.getWidth() * 0.36f, lens.getHeight() * 0.36f);
    handle.startNewSubPath (a);
    handle.lineTo (r.getRight() - s * 0.06f, r.getBottom() - s * 0.06f);
    g.strokePath (handle, juce::PathStrokeType (juce::jmax (1.8f, s * 0.15f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// ---- The panel -------------------------------------------------------------------------------------------
namespace
{
constexpr int rowHeight = 34, sideWidth = 188, listLeft = 236, listTop = 88, margin = 30;
juce::Colour ink (float a) { return stitch::paper().withAlpha (a); }
float widthOf (const juce::String& t, float size) { return juce::GlyphArrangement::getStringWidth (stitch::body (size, true), t); }
// "EQ + FILTER" as one reads it: "EQ + Filter".
juce::String spoken (const juce::String& type)
{
    juce::StringArray w; w.addTokens (type, " ", ""); for (auto& x : w) if (x.length() > 2) x = x.substring (0, 1) + x.substring (1).toLowerCase(); return w.joinIntoString (" ");
}
juce::String counted (int n) { return n < 1000 ? juce::String (n) : juce::String (n / 1000) + "," + juce::String (n % 1000).paddedLeft ('0', 3); }
bool before_ (const EffectEntry& a, const EffectEntry& b)   // A to Z; the same name: checked first, VST3 before AU
{
    if (const int c = a.name.compareIgnoreCase (b.name); c != 0) return c < 0;
    if (a.verified != b.verified) return a.verified;
    return formatOrder (a.format) < formatOrder (b.format);
}
}
Panel::Panel()
{
    setInterceptsMouseClicks (true, true);
    setWantsKeyboardFocus (false);
    box.setSelectAllWhenFocused (false);
    box.onTextChange = [this] { const bool typed = box.getText().trim().isNotEmpty(); if (typed && folderName() != "Everything") { before = folder; folder = side.getItems().empty() ? 0 : getFolders().indexOf ("Everything"); side.choose (folder); } else if (! typed && folder != before) { folder = before; side.choose (folder); } update(); };
    box.onReturnKey = [this] { chooseSelected(); };
    box.onEscapeKey = [this] { close(); };
    box.addKeyListener (this);
    addAndMakeVisible (box);
    rows.setRowHeight (rowHeight);
    rows.setOutlineThickness (0);
    rows.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    rows.setWantsKeyboardFocus (false);
    rows.setMouseMoveSelectsRows (true);   // (what the mouse is on is what Return would load)
    addAndMakeVisible (rows);
    ::stitch::setHint (rows, "Click to load");
    side.colour = [this] { return tint; };
    side.onPick = [this] (int i) { folder = before = i; side.choose (i); update(); box.grabKeyboardFocus(); };
    addAndMakeVisible (side); fileSign->onClick = [this] { const auto w = window; close(); if (w.browse) w.browse(); }; addChildComponent (*fileSign);
    ::stitch::setHint (side, "A folder");
}
Panel::~Panel() { box.removeKeyListener (this); }
void Panel::Watch::timerCallback()
{
    if (! p.isVisible()) { stopTimer(); return; }
    const auto now = p.window.progress ? p.window.progress() : juce::String();
    if (now == p.progressShown) return;
    const bool done = now.isEmpty(); p.progressShown = now; p.layoutWords(); p.repaint();
    if (! done || ! p.window.entriesNow) return;
    // The looking is over: what was found is here at once, the folder and what is typed as they were.
    const auto was = p.folderName(); p.list = p.window.entriesNow(); p.findTypes(); p.makeFolders(); const auto names = p.getFolders(); p.folder = juce::jmax (0, names.contains (was) ? names.indexOf (was) : names.indexOf ("Everything")); p.before = p.folder; p.side.choose (p.folder, false); p.update (true); if (! p.results.empty() && p.getSelectedResult() < 0) p.selectResult (0);
}
void Panel::open (std::shared_ptr<std::vector<EffectEntry>> entries, const juce::String& target, const juce::String& initialText,
                  std::function<bool (const EffectEntry&)> isFavourite_, std::function<void (int)> choose,
                  std::function<void (const EffectEntry&, bool)> setFavourite)
{
    list = std::move (entries);
    targetText = target;
    favourite = std::move (isFavourite_);
    onChoose = std::move (choose);
    markFavourite = std::move (setFavourite);
    findTypes();
    if (auto* parent = getParentComponent()) setBounds (parent->getLocalBounds());
    ::stitch::setSurface (*this, juce::Colours::black);
    ::stitch::typeLook (box, tint, juce::Justification::centredLeft, juce::Colours::black);
    box.setFont (::stitch::light (27.0f));
    box.setText (initialText, false);
    box.moveCaretToEnd();
    makeFolders();
    // The settings' "Plug-ins: Favorites": with the hearts, once there are some; else with everything.
    const auto names = getFolders(); const int all = names.indexOf ("Everything"); bool hearts = false; if (list != nullptr) for (int i = 0; i < (int) list->size() && ! hearts; ++i) hearts = isFavourite (i);
    before = hearts && settings->getSort() == TriadSettings::Sort::favourites ? 0 : all; folder = initialText.trim().isEmpty() ? before : all; side.choose (folder, false);
    progressShown = window.progress ? window.progress() : juce::String();
    update();
    layoutWords();
    setVisible (true);
    toFront (true);
    watch.startTimerHz (4);
    if (isShowing()) box.grabKeyboardFocus();
    repaint();
}
void Panel::close()
{
    watch.stopTimer();
    setVisible (false);
    onChoose = nullptr;
}
void Panel::findTypes() { types.clear(); if (list != nullptr) for (const auto& e : *list) types.push_back (spoken (window.typeOf ? window.typeOf (e) : triad::effectType (e.description.category, e.name))); }
juce::StringArray Panel::getFolders() const { juce::StringArray n; for (const auto& i : side.getItems()) n.add (i.name); return n; }
juce::String Panel::folderName() const { return juce::isPositiveAndBelow (folder, (int) side.getItems().size()) ? side.getItems()[(size_t) folder].name : juce::String(); }
bool Panel::openFolder (const juce::String& name) { const int i = getFolders().indexOf (name); if (i < 0) return false; side.onPick (i); return true; }
void Panel::makeFolders()
{
    std::vector<triad::stitch::GrowList::Item> items; const auto count = [this] (const std::function<bool (int)>& f) { int n = 0; if (list != nullptr) for (int i = 0; i < (int) list->size(); ++i) n += ! (*list)[(size_t) i].crashed && f (i); return n; };
    items.push_back ({ "Favorites", counted (count ([this] (int i) { return isFavourite (i); })), heartColour, false });
    items.push_back ({ "Built in", counted (count ([this] (int i) { return formatOrder ((*list)[(size_t) i].format) == 0; })), {}, false });
    bool first = true; for (const auto& t : triad::effectTypes()) if (const int n = count ([&] (int i) { return types[(size_t) i] == spoken (t); }); n > 0) { items.push_back ({ spoken (t), counted (n), {}, first }); first = false; }
    items.push_back ({ "Everything", counted (count ([] (int) { return true; })), {}, true });
    // Plug-ins Triad could not check (no time, or they crashed its scanner) have a place of their own.
    int unchecked = 0; if (list != nullptr) for (const auto& e : *list) unchecked += ! e.verified; if (unchecked > 0) items.push_back ({ "Not checked", counted (unchecked), {}, false });
    side.setItems (std::move (items)); resized();
}
void Panel::setQuery (const juce::String& text)
{
    box.setText (text, false);
    box.onTextChange();
}
void Panel::update (bool keepPlace)
{
    using O = TriadSettings::Sort; const auto place = rows.getVerticalPosition(); const auto name = folderName(); const auto query = box.getText().trim(); lines.clear(); results.clear(); if (list == nullptr) return;
    const auto& all = *list; const auto order = settings->getSort();
    const auto inside = [&] (int i) { return name == "Everything" || (name == "Not checked" ? ! all[(size_t) i].verified : name == "Favorites" ? isFavourite (i) : name == "Built in" ? formatOrder (all[(size_t) i].format) == 0 : types[(size_t) i] == name); };
    icons = false; for (int i = 0; i < (int) all.size() && ! icons; ++i) icons = triad::ink::effectOf (all[(size_t) i].format, all[(size_t) i].name).isNotEmpty() && inside (i);
    if (name == "Not checked") { for (int i = 0; i < (int) all.size(); ++i) if (! all[(size_t) i].verified) results.push_back (i); std::stable_sort (results.begin(), results.end(), [&all] (int a, int b) { return before_ (all[(size_t) a], all[(size_t) b]); }); }
    else
    {
        results = match (all, query, order == O::favourites ? favourite : std::function<bool (const EffectEntry&)>());
        if (name != "Everything") results.erase (std::remove_if (results.begin(), results.end(), [&] (int i) { return name == "Favorites" ? ! isFavourite (i) : name == "Built in" ? formatOrder (all[(size_t) i].format) != 0 : types[(size_t) i] != name; }), results.end());
    }
    // Groups, each under a quiet word: by who made them, or by what they do (not while one types: the best match comes first).
    const bool typeFolder = name != "Everything" && name != "Favorites" && name != "Built in" && name != "Not checked", byMaker = query.isEmpty() && order == O::company && name != "Built in", byType = query.isEmpty() && ! byMaker && ! typeFolder && (order == O::type || name == "Built in" || (name == "Favorites" && order == O::favourites && settings->getFavouritesByType()));
    const auto group = [&] (int i) { return byMaker ? (all[(size_t) i].manufacturer.trim().isEmpty() ? juce::String ("Other") : all[(size_t) i].manufacturer.trim()) : types[(size_t) i]; };
    if (byMaker || byType)
    {
        juce::StringArray typeOrder; for (const auto& t : triad::effectTypes()) typeOrder.add (spoken (t));
        std::stable_sort (results.begin(), results.end(), [&] (int a, int b) { const auto x = group (a), y = group (b); if (byMaker) { const bool ox = x == "Other", oy = y == "Other"; if (ox != oy) return oy; const int c = x.compareIgnoreCase (y); if (c != 0) return c < 0; } else if (x != y) return typeOrder.indexOf (x) < typeOrder.indexOf (y); return before_ (all[(size_t) a], all[(size_t) b]); });
    }
    juce::String last; for (int i = 0; i < (int) results.size(); ++i) { if (byMaker || byType) if (const auto now = group (results[(size_t) i]); now.compareIgnoreCase (last) != 0 || i == 0) { lines.push_back ({ now, -1 }); last = now; } lines.push_back ({ {}, i }); }
    filling = true; rows.updateContent(); lastResult = -1; filling = false;
    if (keepPlace) rows.setVerticalPosition (place); else { selectResult (results.empty() ? -1 : 0); rows.setVerticalPosition (0.0); }
    if (results.empty()) rows.deselectAllRows();
    rows.repaint(); layoutWords(); repaint();
}
bool Panel::isFavouriteRow (int row) const { return row >= 0 && row < (int) results.size() && isFavourite (results[(size_t) row]); }
void Panel::toggleFavourite (int row)
{
    if (list == nullptr || row < 0 || row >= (int) results.size() || markFavourite == nullptr) return;
    const int index = results[(size_t) row]; const auto was = folderName();
    markFavourite ((*list)[(size_t) index], ! isFavouriteRow (row));
    // The list again, the same plug-in still chosen.
    makeFolders(); folder = juce::jmax (0, getFolders().indexOf (was)); side.choose (folder, false); update (true);
    if (const auto at = std::find (results.begin(), results.end(), index); at != results.end()) selectResult ((int) std::distance (results.begin(), at));
    else if (! results.empty()) selectResult (juce::jmin (row, (int) results.size() - 1));
}
void Panel::setFavouritesOnly (bool on) { openFolder (on ? "Favorites" : "Everything"); }
int Panel::getSelectedResult() const
{
    const int row = rows.getSelectedRow();
    return row >= 0 && row < (int) lines.size() ? lines[(size_t) row].result : -1;
}
void Panel::selectResult (int row)
{
    if (results.empty()) return;
    row = juce::jlimit (0, (int) results.size() - 1, row);
    for (int i = 0; i < (int) lines.size(); ++i) if (lines[(size_t) i].result == row) { rows.selectRow (i); if (row == 0) rows.scrollToEnsureRowIsOnscreen (0); rows.scrollToEnsureRowIsOnscreen (i); return; }
}
void Panel::selectedRowsChanged (int row)
{
    if (filling || row < 0 || row >= (int) lines.size()) return;
    if (lines[(size_t) row].result >= 0) { lastResult = row; return; }
    if (lastResult >= 0 && lastResult < (int) lines.size()) rows.selectRow (lastResult, true); else rows.deselectAllRows();   // (a heading cannot be chosen)
}
bool Panel::chooseSelected()
{
    const int row = getSelectedResult();
    if (row < 0 || list == nullptr) return false;
    const int index = results[(size_t) row];
    if ((*list)[(size_t) index].crashed) return false;
    auto callback = onChoose;
    close();
    if (callback) callback (index);
    return true;
}
bool Panel::keyPressed (const juce::KeyPress& key, juce::Component*)
{
    const int row = getSelectedResult(), n = (int) side.getItems().size();
    const int page = juce::jmax (1, rows.getHeight() / rows.getRowHeight() - 1);
    if (key.isKeyCode (juce::KeyPress::downKey))     { selectResult (row + 1); return true; }
    if (key.isKeyCode (juce::KeyPress::upKey))       { selectResult (row - 1); return true; }
    if (key.isKeyCode (juce::KeyPress::pageDownKey)) { selectResult (row + page); return true; }
    if (key.isKeyCode (juce::KeyPress::pageUpKey))   { selectResult (row - page); return true; }
    if (key.isKeyCode (juce::KeyPress::tabKey) && n > 0) { side.onPick ((folder + (key.getModifiers().isShiftDown() ? n - 1 : 1)) % n); return true; }
    return false;
}
void Panel::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= (int) lines.size() || lines[(size_t) row].result < 0) { box.grabKeyboardFocus(); return; }
    if (e.x > rows.getVisibleRowWidth() - heartColumn && markFavourite != nullptr) { toggleFavourite (lines[(size_t) row].result); box.grabKeyboardFocus(); return; }   // the heart
    rows.selectRow (row);
    if (! chooseSelected()) box.grabKeyboardFocus();
}
juce::Rectangle<int> Panel::rowArea (int result) const
{
    for (int i = 0; i < (int) lines.size(); ++i) if (lines[(size_t) i].result == result) return rows.getRowPosition (i, true).translated (rows.getX(), rows.getY());
    return {};
}
juce::Rectangle<int> Panel::frame() const { return getLocalBounds().withSizeKeepingCentre (juce::jmin (700, getWidth() - 40), juce::jmin (520, getHeight() - 40)); }
// The words at the foot: the order, then what one can do besides.
void Panel::layoutWords()
{
    using O = TriadSettings::Sort; words.clear(); if (getWidth() <= 0) return;
    const auto f = frame().toFloat(); const float y = f.getBottom() - 40.0f; float x = f.getX() + (float) listLeft; const auto now = settings->getSort();
    for (const auto& [name, order] : { std::pair { "Favorites first", O::favourites }, { "A to Z", O::alphabetical }, { "Company", O::company }, { "Type", O::type } })
    {
        const float w = widthOf (name, 12.5f); const auto o = order; words.push_back ({ name, { x, y, w + 4.0f, 26.0f }, now == o, false, [this, o] { settings->setSort (o); update(); box.grabKeyboardFocus(); } }); x += w + 17.0f;
    }
    float e = f.getRight() - (float) margin; const auto right = [&] (const juce::String& t, std::function<void()> click) { const float w = widthOf (t, 12.5f); words.push_back ({ t, { e - w - 2.0f, y, w + 4.0f, 26.0f }, false, true, std::move (click) }); e -= w + 17.0f; };
    fileSign->setVisible (window.browse != nullptr); if (window.browse) { fileSign->setBounds (juce::Rectangle<int> (38, 34).withCentre ({ juce::roundToInt (e - 14.0f), juce::roundToInt (y + 10.0f) })); e -= 48.0f; }
    if (window.browse || window.rescan || window.addEmptySlot) right ("More", [this] { moreMenu(); });
    if (window.lookForNew && progressShown.isEmpty()) right ("Look for new", [this] { window.lookForNew(); progressShown = window.progress ? window.progress() : juce::String(); layoutWords(); repaint(); });
}
void Panel::moreMenu()
{
    juce::PopupMenu m; if (window.addEmptySlot) m.addItem (1, "Add an empty slot"); if (window.browse) m.addItem (2, "Choose a plug-in file"); if (window.rescan) m.addItem (3, "Rescan everything");
    juce::Component::SafePointer<Panel> safe (this);
    triad::ink::show (m, *this, [safe] (int k)
    {
        if (safe == nullptr || k == 0) return;
        const auto w = safe->window; if (k == 3) { w.rescan(); return; }
        safe->close(); if (k == 1) w.addEmptySlot(); if (k == 2) w.browse();
    }, false, spot ("More").toNearestInt());
}
juce::Rectangle<float> Panel::spot (const juce::String& word) const { for (const auto& w : words) if (w.text == word) return w.area; return {}; }
bool Panel::press (const juce::String& word) { for (const auto& w : words) if (w.text == word) { const auto f = w.click; if (f) f(); return true; } return false; }
void Panel::mouseMove (const juce::MouseEvent& e)
{
    int on = -1; for (int i = 0; i < (int) words.size(); ++i) if (words[(size_t) i].area.expanded (6.0f, 0.0f).contains (e.position)) on = i;
    lights.over (on); setMouseCursor (on >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    ::stitch::setHint (*this, on < 0 ? juce::String() : words[(size_t) on].text == "More" ? "An empty slot, a file ..." : words[(size_t) on].right ? "Only what is new" : "The order");
}
void Panel::mouseExit (const juce::MouseEvent&) { lights.over (-1); }
void Panel::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < (int) words.size(); ++i) if (words[(size_t) i].area.expanded (6.0f, 0.0f).contains (e.position)) { lights.press (i); const auto f = words[(size_t) i].click; if (f) f(); return; }
    if (! frame().contains (e.getPosition())) close(); else box.grabKeyboardFocus();
}
void Panel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.74f));
    const auto f = frame().toFloat(); g.setColour (juce::Colours::black); g.fillRoundedRectangle (f, 18.0f);
    drawMagnifier (g, juce::Rectangle<float> (22.0f, 22.0f).withCentre ({ f.getX() + 41.0f, f.getY() + 44.0f }), ink (0.55f));
    g.setFont (::stitch::body (14.0f, true)); g.setColour (tint.brighter (0.15f)); g.drawText (targetText, f.withTrimmedRight ((float) margin).withHeight (88.0f), juce::Justification::centredRight, false);
    for (int i = 0; i < (int) words.size(); ++i) { const auto& w = words[(size_t) i]; lights.draw (g, i, w.area, w.text, ::stitch::body (12.5f, true), w.right ? juce::Justification::centredRight : juce::Justification::centredLeft, w.chosen ? ink (0.92f) : ink (0.42f), tint.brighter (0.15f), w.right ? 1 : -1); }
    if (progressShown.isNotEmpty()) { const auto more = spot ("More"), last = spot ("Type"); g.setFont (::stitch::body (12.0f, true)); g.setColour (ink (0.42f)); g.drawText (progressShown, juce::Rectangle<float>::leftTopRightBottom (last.getRight() + 14.0f, last.getY(), (more.isEmpty() ? f.getRight() - (float) margin : more.getX() - 14.0f), last.getBottom()), juce::Justification::centredRight, true); }
    if (results.empty())
    {
        const auto t = box.getText().trim(); g.setFont (::stitch::body (14.0f, true)); g.setColour (ink (0.42f));
        g.drawText (t.isNotEmpty() ? "Nothing called \"" + t + "\"" : folderName() == "Favorites" ? juce::String ("Click a heart to keep a plug-in here") : juce::String ("Nothing here yet"), rows.getBounds().toFloat().withHeight ((float) rowHeight), juce::Justification::centredLeft, true);
    }
}
void Panel::paintOverChildren (juce::Graphics& g)
{
    if (box.isEmpty()) { g.setFont (::stitch::light (27.0f)); g.setColour (ink (0.28f)); g.drawText ("Search", box.getBounds().toFloat().withTrimmedLeft (9.0f), juce::Justification::centredLeft, false); }
}
void Panel::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (list == nullptr || row < 0 || row >= (int) lines.size()) return;
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).withTrimmedLeft (10.0f); const auto& line = lines[(size_t) row];   // (10: room for the frame)
    if (line.result < 0) { g.setFont (::stitch::body (12.0f, true)); g.setColour (ink (0.40f)); g.drawText (line.heading, r.withTrimmedTop (6.0f), juce::Justification::centredLeft, true); return; }
    const int index = results[(size_t) line.result]; const auto& e = (*list)[(size_t) index]; const bool fav = isFavourite (index); const auto lit = tint.brighter (0.15f);
    // The heart, right: always there for a favourite; the row under the mouse shows where to click.
    if (fav || (selected && markFavourite != nullptr)) drawHeart (g, juce::Rectangle<float> (13.0f, 13.0f).withCentre ({ r.getRight() - 15.0f, r.getCentreY() }), fav, false, ink (0.35f));
    float end = r.getRight() - (float) heartColumn;
    const auto note = [&] (const juce::String& t) { const float w = widthOf (t, 12.0f); g.setFont (::stitch::body (12.0f, true)); g.setColour (ink (0.32f)); g.drawText (t, juce::Rectangle<float> (end - w - 2.0f, 0.0f, w + 4.0f, r.getHeight()), juce::Justification::centredRight, false); end -= w + 12.0f; };
    // VST3 or AU: only where there are both.
    if (formatOrder (e.format) > 0) for (const auto& o : *list) if (&o != &e && o.format != e.format && ! o.crashed && o.name.equalsIgnoreCase (e.name)) { note (e.format); break; }
    if (e.crashed) note ("Crashed when checked"); else if (! e.verified) note ("Not checked");
    // The name, what was typed brighter than the rest of it, and who made it.
    const auto font = ::stitch::body (15.0f, true); const auto query = box.getText().trim(); const int at = query.isNotEmpty() ? e.name.indexOfIgnoreCase (query) : -1; const auto colour = e.crashed ? ink (0.3f) : selected ? lit : ink (0.88f); float x = r.getX();
    // 0.31.0 (Thomas: "for the built-in section, I want the icons of each plugin"): Triad's own have their icon in front, as in the preset menu; where there are some, all names stand in one line.
    if (icons) { if (const auto type = triad::ink::effectOf (e.format, e.name); type.isNotEmpty() && triad::ink::effectIcon()) triad::ink::effectIcon() (g, juce::Rectangle<float> (selected ? 21.0f : 19.0f, selected ? 21.0f : 19.0f).withCentre ({ x + 9.0f, r.getCentreY() }), type, selected ? lit : ink (0.72f)); x += 32.0f; } const float from = x;
    if (selected && ! e.crashed && ::stitch::framesOn().load (std::memory_order_relaxed)) triad::ink::drawFrame (g, juce::Rectangle<float> (from - 9.0f, r.getCentreY() - 12.0f, juce::jmin (juce::GlyphArrangement::getStringWidth (font, e.name) + 18.0f, end - from), 24.0f), lit, 6.0f, 1.8f);   // 0.29.0 (Thomas: "that block thing around it"): framed, as what is chosen everywhere
    const auto word = [&] (const juce::String& t, juce::Colour c) { if (t.isEmpty()) return; const float w = juce::GlyphArrangement::getStringWidth (font, t); g.setFont (font); g.setColour (c); g.drawText (t, juce::Rectangle<float> (x, 0.0f, juce::jmax (0.0f, juce::jmin (w + 4.0f, end - x)), r.getHeight()), juce::Justification::centredLeft, true); x += w; };
    if (at < 0) word (e.name, colour); else { word (e.name.substring (0, at), selected ? colour : ink (0.6f)); word (e.name.substring (at, at + query.length()), selected ? colour : juce::Colours::white); word (e.name.substring (at + query.length()), selected ? colour : ink (0.6f)); }
    if (e.manufacturer.isNotEmpty() && x + 40.0f < end && ! (settings->getSort() == TriadSettings::Sort::company && query.isEmpty())) { g.setFont (::stitch::body (12.5f, true)); g.setColour (ink (0.4f)); g.drawText (e.manufacturer, juce::Rectangle<float>::leftTopRightBottom (x + 14.0f, 1.0f, end, r.getHeight()), juce::Justification::centredLeft, true); }
}
void Panel::resized()
{
    const auto f = frame(); box.setBounds (f.getX() + 60, f.getY() + 22, f.getWidth() - 60 - 190, 44);
    side.size = 17.0f; side.setBounds (f.getX() + margin - (int) triad::stitch::GrowList::inset, f.getY() + listTop, sideWidth + (int) triad::stitch::GrowList::inset, f.getHeight() - listTop - 14);
    for (int k = 0; k < 8 && side.height() > (float) side.getHeight(); ++k) side.size -= 0.4f;
    rows.setBounds (f.getX() + listLeft - 10, f.getY() + listTop, f.getWidth() - listLeft - margin + 24, f.getHeight() - listTop - 48);
    layoutWords();
}
}
