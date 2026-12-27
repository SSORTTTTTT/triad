#pragma once
#include "FxTests.h"
#include "../Source/ShapePanel.h"
#include "../Source/ViewPanel.h"

// 0.25.0, Triad Time (Thomas, 25 Dec): the arrows move the wave and leave nothing behind; cut, copy and paste of the points
// selected; what a new Triad Time opens with; how sharp the grid and how bright the sound behind it are.
namespace editTests
{
using fxTests::check; namespace mod = triad::mod;
inline float furthest (const mod::Shape& moved, const mod::Shape& start, float by)
{
    float worst = 0;
    for (int i = 0; i < 997; ++i)
    {
        const float x = ((float) i + 0.5f) / 997.0f, from = x - by - std::floor (x - by);
        bool nearStep = false;
        for (size_t k = 0; k + 1 < start.size(); ++k) if (start[k + 1].x - start[k].x < 1.0e-5f && std::abs (from - start[k].x) < 2.0e-3f) nearStep = true;
        if (nearStep || from < 2.0e-3f || from > 1.0f - 2.0e-3f) continue;
        worst = juce::jmax (worst, std::abs (mod::evaluate (moved, x) - mod::evaluate (start, from)));
    }
    return worst;
}
inline void slides()
{
    // The pattern of Thomas's recording, at grid 1/64: every press of the arrow used to leave one more point.
    const mod::Shape up { { 0.0f, 0.5f, 0.0f }, { 0.25f, 0.75f, 0.0f }, { 0.25f, 1.0f, 0.0f }, { 0.75f, 1.0f, 0.0f }, { 0.75f, 0.9375f, 0.0f }, { 1.0f, 0.9375f, 0.0f } };
    std::vector<std::pair<juce::String, mod::Shape>> shapes { { "the recording's", up }, { "a ramp", { { 0, 0, 0 }, { 1, 1, 0 } } }, { "a curve", { { 0, 0.2f, 3.0f }, { 0.6f, 0.9f, -4.0f }, { 1, 0.2f, 0 } } },
                                                              { "a line that runs on", { { 0, 0.5f, 0 }, { 0.25f, 0.75f, 0 }, { 0.75f, 0.25f, 0 }, { 1, 0.5f, 0 } } }, { "flat", mod::flat (0.4f) } };
    juce::Random r (17);
    for (int k = 0; k < 40; ++k)
    {
        mod::Shape s; float x = 0;
        while (x < 1.0f) { s.push_back ({ x, r.nextFloat(), r.nextBool() ? 0.0f : r.nextFloat() * 10 - 5 }); if (r.nextInt (3) == 0) s.push_back ({ x, r.nextFloat(), 0.0f }); x += (float) (1 + r.nextInt (12)) / 64.0f; }
        s.push_back ({ 1.0f, r.nextFloat(), 0.0f }); mod::normalise (s); shapes.push_back ({ "random " + juce::String (k), s });
    }
    for (const auto& [name, start] : shapes)
        for (const int columns : { 64, 24, -16 })   // (to the right, in triplets, to the left)
        {
            auto s = start; size_t most = 0; float worst = 0; const int turns = std::abs (columns); const float step = 1.0f / (float) columns;
            for (int k = 1; k <= turns * 2; ++k)
            {
                s = mod::shifted (s, step); most = juce::jmax (most, s.size());
                if (k % 5 == 0 || k == turns) worst = juce::jmax (worst, furthest (s, start, step * (float) k));
                if (s.size() > start.size() + 2) break;
            }
            check (most <= start.size() + 2, "Moving " + name + " leaves no points behind (" + juce::String (start.size()) + " points, at most " + juce::String (most) + " on the way, " + juce::String (columns) + " columns)");
            check (worst < 0.02f, "...and it is the same line, only moved (" + juce::String (worst, 4) + " apart, " + name + ")");
            check (s.size() <= start.size() + 1, "...and twice round it is back with the points it had (" + juce::String (s.size()) + " of " + juce::String (start.size()) + ", " + name + ")");
        }
    // What is seen: the recording's six points, five steps on (the wrap in the middle of the level line has no dots).
    auto s = up; for (int k = 0; k < 5; ++k) s = mod::shifted (s, 1.0f / 64.0f);
    check (mod::wrapsInOneLine (s) && ! mod::wrapsInOneLine (up) && ! mod::wrapsInOneLine (mod::flat()), "A line running on round the end has no corner at the grid's edges");
}
inline juce::MouseEvent mouseAt (juce::Component& c, juce::Point<float> p, juce::Point<float> down, bool dragged)
{
    return { juce::Desktop::getInstance().getMainMouseSource(), p, juce::ModifierKeys::leftButtonModifier, juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation,
             juce::MouseInputSource::defaultRotation, juce::MouseInputSource::defaultTiltX, juce::MouseInputSource::defaultTiltY, &c, &c, juce::Time::getCurrentTime(), down, juce::Time::getCurrentTime(), 1, dragged };
}
inline void select (ShapeEditor& e, float x0, float x1)   // by dragging across empty space, as by hand
{
    const auto r = e.plot(); const juce::Point<float> a (r.getX() + r.getWidth() * x0, r.getY() - 1.0f), b (r.getX() + r.getWidth() * x1, r.getBottom() + 1.0f);
    e.mouseDown (mouseAt (e, a, a, false)); e.mouseDrag (mouseAt (e, b, a, true)); e.mouseUp (mouseAt (e, b, a, true));
}
inline void run()
{
    slides();
    juce::SharedResourcePointer<TriadSettings> settings; const auto before = settings->getTimeStart();
    // ---- What a new one opens with -------------------------------------------------------------------------------------------
    {
        settings->setTimeStart ({});
        TriadTime made; check (juce::String (mod::lengths()[(size_t) made.getLength (0)].label) == "2 Bars" && made.getLength (1) == made.getLength (0) && made.gridDivision == 16 && ! made.gridTriplet, "A new Triad Time opens with 2 bars and grid 1/16");
        settings->setTimeStart ({ 13, 8, true });
        TriadTime chosen; check (juce::String (mod::lengths()[(size_t) chosen.getLength (0)].label) == "4 Bars" && chosen.gridDivision == 8 && chosen.gridTriplet, "...or with what the settings say (4 bars, 1/8 triplet)");
        juce::MemoryBlock state; chosen.getStateInformation (state);
        settings->setTimeStart ({});
        TriadTime opened; opened.setStateInformation (state.getData(), (int) state.getSize());
        check (opened.getLength (0) == 13 && opened.getLength (1) == 13 && opened.gridDivision == 8 && opened.gridTriplet, "A song keeps its own length and grid");
        // A song saved before 0.25.0 says nothing of the grid: as it always opened. (And a length it lacks is 1 bar.)
        auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        for (auto* a : { "grid", "gridTriplet", "volumeLength" }) xml->removeAttribute (a);
        juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old);
        TriadTime earlier; earlier.setStateInformation (old.getData(), (int) old.getSize());
        check (earlier.gridDivision == 64 && ! earlier.gridTriplet && earlier.getLength (0) == 13 && earlier.getLength (1) == mod::defaultLength(), "A song from before opens as it did (grid 1/64)");
    }
    // ---- Its window -------------------------------------------------------------------------------------------------------------
    settings->setTimeStart ({ 11, 16, false });
    TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> window (t.createEditorIfNeeded()); window->addToDesktop (0); window->setVisible (true);
    std::vector<ShapeEditor*> found; std::vector<SettingsPanel*> views; fxTests::findAll (*window, found); fxTests::findAll (*window, views);
    check (found.size() == 1 && views.size() == 1, "Triad Time's window has its grid and its settings");
    auto& e = *found.front(); auto& view = *views.front();
    check (e.gridDivision == 16 && e.plot().getWidth() * e.plot().getHeight() > 1.35f * 1020.0f * 293.0f, "The grid opens at 1/16, and is much larger than it was (" + juce::String (e.plot().getWidth(), 0) + " x " + juce::String (e.plot().getHeight(), 0) + ")");
    std::cout << "  window " << window->getWidth() << " x " << window->getHeight() << ", grid " << e.plot().getWidth() << " x " << e.plot().getHeight() << std::endl;
    e.gridDivision = 32; juce::MessageManager::getInstance()->runDispatchLoopUntil (300); check (t.gridDivision == 32, "The grid chosen in the window is kept"); e.gridDivision = 16; juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
    const mod::Shape start { { 0.0f, 1.0f, 0.0f }, { 0.25f, 0.5f, 2.0f }, { 0.375f, 0.25f, 0.0f }, { 0.5f, 0.75f, 0.0f }, { 1.0f, 1.0f, 0.0f } };
    const auto put = [&] { t.setShape (0, 0, start, false); e.reload(); };
    const auto press = [&] (char key) { return e.keyPressed (juce::KeyPress (key, juce::ModifierKeys::commandModifier, (juce::juce_wchar) key)); };
    put(); select (e, 0.2f, 0.55f); check (e.numSelected() == 3, "Three points selected");
    check (press ('x') && e.getShape().size() == 2, "Cmd X takes the selected points out");
    check (press ('z') && e.getShape() == start, "...Cmd Z brings them back");
    select (e, 0.2f, 0.55f); press ('x'); press ('v');
    {
        const auto s = e.getShape(); bool same = true;
        for (float x : { 0.26f, 0.3f, 0.37f, 0.42f, 0.49f }) same = same && std::abs (mod::evaluate (s, x + 0.25f) - mod::evaluate (start, x)) < 0.002f;
        check (same && e.numSelected() == 3, "Cmd V lays them down again right after where they were, selected (" + juce::String (e.numSelected()) + " selected; the mouse at " + e.getMouseXYRelative().toString() + (e.isMouseOver() ? ", over it)" : ")"));
        check (std::abs (mod::evaluate (s, 0.2f) - 1.0f) < 1.0e-3f && std::abs (mod::evaluate (s, 0.9f) - 1.0f) < 1.0e-3f, "...the line around them untouched");
        press ('v'); const auto twice = e.getShape(); check (std::abs (mod::evaluate (twice, 0.75f + 0.12f) - mod::evaluate (start, 0.37f)) < 0.002f, "...and once more after that");
    }
    put(); select (e, 0.2f, 0.55f); press ('c'); check (e.getShape() == start, "Cmd C leaves them where they are"); e.pasteShape (0.625f);
    check (std::abs (mod::evaluate (e.getShape(), 0.625f + 0.12f) - mod::evaluate (start, 0.37f)) < 0.002f && std::abs (mod::evaluate (e.getShape(), 0.3f) - mod::evaluate (start, 0.3f)) < 1.0e-4f, "...and they are pasted where the mouse is");
    put(); press ('x'); check (e.getShape() == mod::flat(), "With nothing selected Cmd X takes the whole wave"); press ('v'); check (e.getShape() == start, "...and Cmd V puts it back");
    put(); select (e, 0.24f, 0.26f); check (e.numSelected() == 1, "One point selected"); press ('x'); check (e.getShape().size() == start.size() - 1, "One point can be cut"); e.pasteShape (0.75f); check (e.getShape().size() == start.size() && std::abs (mod::evaluate (e.getShape(), 0.75f) - 0.5f) < 1.0e-4f, "...and put down somewhere else");
    for (int k = 0; k < 300; ++k) { juce::Random r (k); put(); const float a = r.nextFloat() * 0.8f; select (e, a, a + 0.05f + r.nextFloat() * 0.6f); press (r.nextBool() ? 'x' : 'c'); e.pasteShape (r.nextFloat()); e.moveWave (r.nextBool() ? 1 : -1, false); press ('v');
        const auto s = e.getShape(); bool fine = s.size() >= 2 && s.size() < 40 && s.front().x == 0.0f && s.back().x == 1.0f; for (size_t i = 0; i + 1 < s.size(); ++i) fine = fine && s[i].x <= s[i + 1].x && s[i].y >= 0.0f && s[i].y <= 1.0f; check (fine, "Cutting and pasting anything leaves a line that can be played (" + juce::String (k) + ")"); }
    // ---- How clear the grid and the sound are ------------------------------------------------------------------------------------
    {
        const auto energy = [&] { const auto shot = e.createComponentSnapshot (e.getLocalBounds()); double sum = 0; for (int y = 0; y < shot.getHeight(); y += 2) for (int x = 0; x < shot.getWidth(); ++x) sum += shot.getPixelAt (x, y).getBrightness(); return sum; };
        t.setShape (0, 0, mod::flat(), false); e.reload();
        settings->setGridStrength (0.5f); view.open (SettingsPanel::more); check (view.isVisible() && view.getPage() == SettingsPanel::more, "The settings open");
        view.setBar (0, 0.0, true); const double faint = energy(); view.setBar (0, 0.5, true); const double made = energy(); view.setBar (0, 1.0, true); const double sharp = energy();
        check (faint < made * 0.9 && sharp > made * 1.2 && std::abs (settings->getGridStrength() - 1.0f) < 0.01f, "The grid's lines go from faint to sharp, and it is kept (" + juce::String (faint, 0) + ", " + juce::String (made, 0) + ", " + juce::String (sharp, 0) + ")");
        view.setBar (0, 0.5, true);
        const auto look = triad::ui::currentLook(); view.press ("page:1"); view.press ("colour:7"); view.setBar (0, 0.9, true); view.setBar (1, 0.6, true); view.setBar (2, 0.95, true); juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
        { const triad::ui::LookScope scope (triad::ui::LookOwner::time); check (std::abs (triad::ui::currentPalette.timeLine.getHue() - 0.9f) < 0.02f && triad::ui::currentPalette.timeLine == triad::ui::currentLook().time, "The TIME line takes the colour chosen"); triad::ui::shareLook (triad::ui::LookOwner::time); check (triad::ui::currentPalette.timeLine == look.time, "...and goes back"); }
        view.close();
    }
    window.reset(); settings->setTimeStart (before);
    std::cout << "PASS: Triad Time's arrows, cut / copy / paste, start and clarity" << std::endl;
}
}
