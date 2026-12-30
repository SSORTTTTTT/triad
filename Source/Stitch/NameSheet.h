#pragma once
#include "../InkMenu.h"
#include "WasClick.h"
#include "StitchWidgets.h"

namespace triad::stitch
{
// Naming something, as Sound Stitch names a sound (0.28.0, his picks 720 and 721): the page goes dark, one large name in the middle to type into, a pen beside it; under it the folder it goes into, to choose,
// and two words. Enter does it, Esc or Cancel leaves everything as it was.
class NameSheet final : public juce::Component, private juce::Timer
{
public:
    struct Ask
    {
        juce::String title, empty, text, go; juce::StringArray folders; int folder = -1;   // folders: as they are said ("Drums / 808s"); folder: which one now (-1: no such line)
        std::function<juce::String (const juce::String& name, int in, juce::StringArray& folders, int& now)> addFolder;   // (0.29.0, Thomas: "a button that says add folder") a new one inside `in`: the folders as they are then, and which one it is; gives back what is wrong
        bool question = false; juce::String note;   // (0.30.0, Sound Stitch V18) a plain question: `text` stands there, nothing is typed; `note` says what happens
        std::function<juce::String (const juce::String& name, int folder, bool sure)> done;   // gives back what is wrong ("": done). One that ends with a question mark: the next click is sure
    };
    NameSheet()
    {
        setVisible (false); setWantsKeyboardFocus (true); setTitle ("Name"); addAndMakeVisible (typed); typed.setTitle ("Its name"); typed.setInputRestrictions (80); typed.onReturnKey = [this] { finish(); }; typed.onEscapeKey = [this] { if (listed) { listed = false; repaint(); } else if (making) back(); else leave(); }; typed.onTextChange = [this] { wrong.clear(); sure = false; repaint(); };
    }
    ~NameSheet() override { stopTimer(); }
    void show (Ask a)
    {
        const triad::ui::LookScope scope (*this); ask = std::move (a); making = false; wrong.clear(); sure = listed = false; down = 0; over = overRow = -1; gone = -1.0; born = clock(); typeLook (typed, lamp(), juce::Justification::centred); typed.setColour (juce::TextEditor::textColourId, lamp()); typed.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack); typed.setColour (juce::TextEditor::highlightedTextColourId, lamp()); typed.setFont (light (31.0f)); typed.setText (ask.text, false); typed.applyColourToAllText (lamp()); typed.setAlpha (0.0f); typed.setVisible (! ask.question); resized(); setVisible (true); toFront (false); if (isShowing()) { if (ask.question) grabKeyboardFocus(); else { typed.grabKeyboardFocus(); typed.selectAll(); } } startTimerHz (60);
    }
    bool isOpen() const { return isVisible() && gone < 0.0; }
    void leave() { if (gone < 0.0) { gone = clock(); startTimerHz (60); if (typed.hasKeyboardFocus (true)) typed.giveAwayKeyboardFocus(); } }
    void finish()
    {
        if (gone >= 0.0) return;
        if (making)
        {
            auto folders = ask.folders; int now = ask.folder; wrong = ask.addFolder ? ask.addFolder (typed.getText().trim(), ask.folder, folders, now) : juce::String(); if (wrong.isEmpty()) { ask.folders = folders; kept.folder = now; back(); } repaint(); return;
        }
        wrong = ask.done ? ask.done (ask.question ? ask.text : typed.getText().trim(), ask.folder, sure) : juce::String(); sure = wrong.endsWithChar ('?'); if (wrong.isEmpty()) leave(); repaint(); }
    // The page for a new folder, from the list of folders, and back to the name one was typing.
    void makeOne() { if (! ask.addFolder || making) return; kept = { ask.title, ask.empty, typed.getText(), ask.go, ask.folder }; making = true; listed = false; wrong.clear(); sure = false; ask.title = "New folder"; ask.empty = "Name this folder"; ask.go = "Create"; typed.setText ({}, false); if (isShowing()) typed.grabKeyboardFocus(); repaint(); }
    void back() { if (! making) return; making = false; wrong.clear(); sure = false; ask.title = kept.title; ask.empty = kept.empty; ask.go = kept.go; ask.folder = kept.folder; typed.setText (kept.text, false); typed.applyColourToAllText (lamp()); if (isShowing()) { typed.grabKeyboardFocus(); typed.setCaretPosition (typed.getTotalNumChars()); } repaint(); }
    bool isMakingFolder() const { return making; }
    juce::TextEditor& box() { return typed; }
    juce::String getWrong() const { return wrong; }
    // (where things are, for a real mouse in the tests)
    juce::Rectangle<float> goArea() const { return word (1); }
    juce::Rectangle<float> cancelArea() const { return word (0); }
    juce::Rectangle<float> folderArea() const { const auto c = middle(); const float w = wide (where(), body (14.0f, true)) + 74.0f; return { c.x - w * 0.5f - 8.0f, c.y + 3.0f, w + 16.0f, 28.0f }; }
    juce::Rectangle<float> addArea() const { const auto l = list(); return ask.addFolder && ! making ? juce::Rectangle<float> (l.getX() + 6.0f, l.getBottom() - 34.0f, l.getWidth() - 12.0f, 28.0f) : juce::Rectangle<float>(); }   // "Add folder", under them
    juce::Rectangle<float> rowArea (int i) const { const auto l = list(); return { l.getX() + 6.0f, l.getY() + 5.0f + 27.5f * (float) (i - down), l.getWidth() - 12.0f, 26.0f }; }
    void resized() override { const auto c = middle(); typed.setBounds (juce::Rectangle<float> (juce::jmin (700.0f, (float) getWidth() - 60.0f), 46.0f).withCentre ({ c.x, c.y - 26.0f }).toNearestInt()); }
    void paint (juce::Graphics& g) override
    {
        const triad::ui::LookScope scope (*this); const float a = shown(); if (a <= 0.0f) return; g.fillAll (juce::Colours::black.withAlpha (0.90f * a)); const auto c = middle(); const auto line = [&] (const juce::String& t, float x, float y, const juce::Font& f, juce::Colour ink, juce::Justification j) { g.setColour (ink.withMultipliedAlpha (a)); g.setFont (f); g.drawText (t, juce::Rectangle<float> (900.0f, 40.0f).withCentre ({ j.testFlags (juce::Justification::left) ? x + 450.0f : x, y }), j, false); };
        line (ask.title, c.x, c.y - 72.0f, body (13.0f, true), paper().withAlpha (0.62f), juce::Justification::centred);
        if (ask.folder >= 0 && ask.folder < ask.folders.size())
        {
            const auto r = folderArea(); const float x = r.getX() + 8.0f, y = r.getCentreY(); const auto f = body (14.0f, true); line ("In", x, y, f, paper().withAlpha (0.45f), juce::Justification::centredLeft); const float in = wide ("In", f); folderSign (g, { x + in + 18.0f, y }, paper().withAlpha ((over == 2 || listed ? 1.0f : 0.7f) * a)); line (where(), x + in + 33.0f, y, f, paper().withAlpha (over == 2 || listed ? 1.0f : 0.9f), juce::Justification::centredLeft);
            juce::Path p; const float X = x + in + 33.0f + wide (where(), f) + 14.0f; p.startNewSubPath (X - 3.5f, y - 1.7f); p.lineTo (X, y + 1.8f); p.lineTo (X + 3.5f, y - 1.7f); g.setColour (paper().withAlpha (0.6f * a)); g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        for (int i = 0; i < 2; ++i) { const auto r = word (i); line (i == 0 ? juce::String ("Cancel") : go(), r.getCentreX(), r.getCentreY(), body (13.5f, true), i == 0 ? paper().withAlpha (over == 0 ? 1.0f : 0.62f) : over == 1 ? lamp().brighter (0.35f) : lamp(), juce::Justification::centred); }
        if (wrong.isNotEmpty()) line (wrong, c.x, c.y + 98.0f, body (13.0f, true), paper().withAlpha (0.75f), juce::Justification::centred);
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        const triad::ui::LookScope scope (*this); const float a = shown(); if (a <= 0.0f) return; const auto c = middle(); const auto f = light (31.0f);
        if (ask.question) { g.setColour (paper().withAlpha (0.95f * a)); g.setFont (f); g.drawText (ask.text, juce::Rectangle<float> (juce::jmin (900.0f, (float) getWidth() - 60.0f), 44.0f).withCentre ({ c.x, c.y - 26.0f }), juce::Justification::centred, true); g.setColour (paper().withAlpha (0.55f * a)); g.setFont (body (13.0f, true)); g.drawText (ask.note, juce::Rectangle<float> (900.0f, 24.0f).withCentre ({ c.x, c.y + 14.0f }), juce::Justification::centred, false); return; }
        const bool none = typed.isEmpty(); const auto t = none ? ask.empty : typed.getText(); const float w = juce::jmin (wide (t, f), (float) typed.getWidth() - 20.0f);
        if (none) { g.setColour (paper().withAlpha (0.28f * a)); g.setFont (f); g.drawText (t, juce::Rectangle<float> (900.0f, 44.0f).withCentre ({ c.x, c.y - 26.0f }), juce::Justification::centred, false); } g.setOpacity (a); triad::ink::drawSign (g, "pencil", { c.x + w * 0.5f + 32.0f, c.y - 25.0f }, lamp(), lamp(), 0.95f); g.setOpacity (1.0f);
        if (! listed) return; const auto l = list(); juce::DropShadow (juce::Colours::black.withAlpha (0.8f), 20, { 0, 4 }).drawForRectangle (g, l.toNearestInt()); g.setColour (juce::Colours::black); g.fillRoundedRectangle (l, 12.0f); g.setColour (paper().withAlpha (0.12f)); g.drawRoundedRectangle (l, 12.0f, 1.0f);
        for (int i = down; i < juce::jmin (ask.folders.size(), down + rows()); ++i)
        {
            const auto r = rowArea (i); const bool on = i == ask.folder, hot = i == overRow; if (hot) { g.setColour (paper().withAlpha (0.085f)); g.fillRoundedRectangle (r, 8.0f); } folderSign (g, { r.getX() + 18.0f, r.getCentreY() }, paper().withAlpha (hot ? 0.9f : 0.55f)); g.setColour (on ? lamp() : paper().withAlpha (hot ? 1.0f : 0.78f)); g.setFont (body (13.0f, true)); g.drawText (ask.folders[i], r.withTrimmedLeft (36.0f), juce::Justification::centredLeft, true);
        }
        if (const auto r = addArea(); ! r.isEmpty()) { const bool hot = over == 3; g.setColour (paper().withAlpha (0.12f)); g.fillRect (r.getX() + 8.0f, r.getY() - 4.0f, r.getWidth() - 16.0f, 1.0f); if (hot) { g.setColour (paper().withAlpha (0.085f)); g.fillRoundedRectangle (r, 8.0f); } folderSign (g, { r.getX() + 18.0f, r.getCentreY() }, paper().withAlpha (hot ? 1.0f : 0.75f), lamp()); g.setColour (paper().withAlpha (hot ? 1.0f : 0.85f)); g.setFont (body (13.0f, true)); g.drawText ("Add folder", r.withTrimmedLeft (36.0f), juce::Justification::centredLeft, true); }
        if (ask.folders.size() > rows()) { const float all = 27.5f * (float) rows() - 4.0f, len = all * (float) rows() / (float) ask.folders.size(); g.setColour (paper().withAlpha (0.2f)); g.fillRoundedRectangle (l.getRight() - 6.0f, l.getY() + 7.0f + (all - len) * (float) down / (float) (ask.folders.size() - rows()), 3.0f, len, 1.5f); }
    }
    void mouseMove (const juce::MouseEvent& e) override
    {
        const int was = over, wasRow = overRow; over = overRow = -1; if (listed && list().contains (e.position)) { if (addArea().contains (e.position)) over = 3; for (int i = down; i < juce::jmin (ask.folders.size(), down + rows()); ++i) if (rowArea (i).contains (e.position)) overRow = i; } else { for (int i = 0; i < 2; ++i) if (word (i).contains (e.position)) over = i; if (ask.folder >= 0 && folderArea().contains (e.position)) over = 2; }
        setMouseCursor (over >= 0 || overRow >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); if (over != was || overRow != wasRow) repaint();
    }
    void mouseExit (const juce::MouseEvent&) override { over = overRow = -1; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (gone >= 0.0 || ! ::triad::wasClick (e)) return; mouseMove (e); if (listed && over == 3) { makeOne(); return; } if (listed) { if (overRow >= 0) { ask.folder = overRow; wrong.clear(); sure = false; } if (overRow >= 0 || ! list().contains (e.position)) listed = false; repaint(); if (isShowing()) typed.grabKeyboardFocus(); return; } if (over == 0) { if (making) back(); else leave(); } else if (over == 1) finish(); else if (over == 2) { listed = true; down = juce::jlimit (0, juce::jmax (0, ask.folders.size() - rows()), ask.folder - rows() / 2); repaint(); }
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (! listed) return; rolled += w.deltaY * 10.0f; const int by = (int) rolled; rolled -= (float) by; down = juce::jlimit (0, juce::jmax (0, ask.folders.size() - rows()), down - by); repaint(); }
    bool keyPressed (const juce::KeyPress& k) override { if (ask.question && k == juce::KeyPress::returnKey) { finish(); return true; } if (k != juce::KeyPress::escapeKey) return false; if (making) back(); else leave(); return true; }
private:
    static double clock() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
    static float wide (const juce::String& s, const juce::Font& f) { return juce::GlyphArrangement::getStringWidth (f, s); }
    static juce::Colour lamp() { return menuLit (accent()); }
    juce::Point<float> middle() const { return { (float) getWidth() * 0.5f, (float) getHeight() * 0.5f }; }
    juce::String where() const { return juce::isPositiveAndBelow (ask.folder, ask.folders.size()) ? ask.folders[ask.folder] : juce::String(); }
    juce::String go() const { return sure ? juce::String ("Replace it") : ask.go; }
    juce::Rectangle<float> word (int i) const { const auto c = middle(); return juce::Rectangle<float> (i == 0 ? 66.0f : juce::jmax (66.0f, wide (go(), body (13.5f, true)) + 20.0f), 30.0f).withCentre ({ c.x + (i == 0 ? -45.0f : 45.0f), c.y + 64.0f }); }
    int rows() const { return juce::jmin (8, ask.folders.size()); }
    juce::Rectangle<float> list() const { float w = 150.0f; for (const auto& s : ask.folders) w = juce::jmax (w, wide (s, body (13.0f, true)) + 66.0f); w = juce::jmin (w, 420.0f); const auto r = folderArea(); return { r.getCentreX() - w * 0.5f, r.getBottom() + 4.0f, w, 27.5f * (float) rows() + 10.0f + (ask.addFolder && ! making ? 34.0f : 0.0f) }; }
    float shown() const { const auto soft = [] (double u) { const float x = juce::jlimit (0.0f, 1.0f, (float) u); return x * x * (3.0f - 2.0f * x); }; return soft ((clock() - born) / 0.18) * (gone < 0.0 ? 1.0f : 1.0f - soft ((clock() - gone) / 0.16)); }
public:
    static void folderSign (juce::Graphics& g, juce::Point<float> c, juce::Colour ink, juce::Colour plus = {})
    {
        juce::Path f; f.startNewSubPath (c.x - 8.0f, c.y + 6.0f); f.lineTo (c.x - 8.0f, c.y - 6.0f); f.lineTo (c.x - 2.5f, c.y - 6.0f); f.lineTo (c.x - 0.5f, c.y - 3.5f); f.lineTo (c.x + 8.0f, c.y - 3.5f); f.lineTo (c.x + 8.0f, c.y + 6.0f); f.closeSubPath(); g.setColour (ink); g.strokePath (f, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); if (plus.isTransparent()) return; g.setColour (plus); g.fillRect (juce::Rectangle<float> (6.0f, 1.5f).withCentre ({ c.x, c.y + 1.3f })); g.fillRect (juce::Rectangle<float> (1.5f, 6.0f).withCentre ({ c.x, c.y + 1.3f }));
    }
private:
    void timerCallback() override { const float a = shown(); typed.setAlpha (a); if (gone >= 0.0 && clock() - gone > 0.17) { stopTimer(); setVisible (false); return; } repaint(); if (gone < 0.0 && clock() - born > 0.4) stopTimer(); }
    struct Kept { juce::String title, empty, text, go; int folder = -1; } kept; bool making = false;   // the page before "New folder"
    juce::TextEditor typed; Ask ask; juce::String wrong; double born = 0.0, gone = -1.0; int over = -1, overRow = -1, down = 0; float rolled = 0.0f; bool sure = false, listed = false;
};
}
