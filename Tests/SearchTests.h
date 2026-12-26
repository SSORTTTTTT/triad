#pragma once
#include "../Source/PluginSearch.h"
#include "../Source/PluginEditor.h"
#include <iostream>

// Plug-in search (0.14.0): the magnifying glass in the add / replace effect menu, or typing while it is open (no Cmd+F).
namespace searchTests
{
namespace search = triad::search;

inline EffectEntry entry (const char* name, const char* maker, const char* format, bool verified = true, bool crashed = false)
{
    EffectEntry e;
    e.name = name;
    e.manufacturer = maker;
    e.format = format;
    e.verified = verified;
    e.crashed = crashed;
    return e;
}
inline juce::StringArray namesOf (const std::vector<EffectEntry>& list, const std::vector<int>& found)
{
    juce::StringArray out;
    for (int i : found) out.add (list[(size_t) i].name + " (" + list[(size_t) i].format + ")");
    return out;
}

inline void run (const juce::File& screenshots)
{
    {
        const std::vector<EffectEntry> list {
            entry ("Pro-Q 3", "FabFilter", "VST3"), entry ("Pro-Q 3", "FabFilter", "AU"), entry ("Pro-L 2", "FabFilter", "VST3"),
            entry ("ValhallaVintageVerb", "Valhalla DSP, LLC", "VST3"), entry ("ValhallaRoom", "Valhalla DSP, LLC", "VST3"),
            entry ("Decapitator", "Soundtoys", "AU"), entry ("EchoBoy", "Soundtoys", "AU"), entry ("Crashy Effect", "Nobody", "VST3", false, true),
            entry ("Little AlterBoy", "Soundtoys", "VST3"), entry ("RC-20 Retro Color", "XLN Audio", "VST3", false),
            entry ("Triad Time", "Thomas Ross", "Built in") };
        const auto find = [&list] (const char* query, std::function<bool (const EffectEntry&)> favourite = {})
        {
            return namesOf (list, search::match (list, query, favourite)).joinIntoString (", ");
        };
        std::cout << "Search \"pro\": " << find ("pro") << std::endl;
        require (find ("pro") == "Pro-L 2 (VST3), Pro-Q 3 (VST3), Pro-Q 3 (AU)", "Search: names starting with what you type, A to Z, VST3 before AU");
        require (find ("PRO-Q") == "Pro-Q 3 (VST3), Pro-Q 3 (AU)", "...not case-sensitive");
        require (find ("proq3") == find ("pro q 3") && find ("proq3") == "Pro-Q 3 (VST3), Pro-Q 3 (AU)", "...spaces and dashes don't matter (\"proq3\", \"pro q 3\")");
        require (find ("room") == "ValhallaRoom (VST3)" && find ("valhalla room") == "ValhallaRoom (VST3)", "...a part of the name, and several words");
        require (find ("boy") == "Little AlterBoy (VST3), EchoBoy (AU)" || find ("boy") == "EchoBoy (AU), Little AlterBoy (VST3)", "...the end of a name");
        require (find ("alter") == "Little AlterBoy (VST3)", "...a word inside the name");
        require (find ("soundtoys") == "Decapitator (AU), EchoBoy (AU), Little AlterBoy (VST3)", "...or the maker");
        require (find ("e").startsWith ("EchoBoy (AU)"), "...names starting with it before names containing it");
        require (find ("crashy").isEmpty() && find ("xyz").isEmpty(), "...plug-ins that crashed Triad's scanner are not offered; nothing for no match");
        require (find ("rc-20") == "RC-20 Retro Color (VST3)", "...plug-ins Triad could not check are found too");
        require (search::match (list, "").size() == list.size() - 1, "An empty search lists every plug-in");
        require (find ("pro", [] (const EffectEntry& e) { return e.format == "AU"; }) == "Pro-Q 3 (AU), Pro-L 2 (VST3), Pro-Q 3 (VST3)", "...favourites first among equal matches");
        std::cout << "Plug-in search matching: passed" << std::endl;
        if (screenshots != juce::File())
        {
            // A picture with a fuller list (the test computer has few plug-ins).
            TriadProcessor p;
            p.prepareToPlay (48000.0, 512);
            std::unique_ptr<TriadEditor> editor (dynamic_cast<TriadEditor*> (p.createEditor()));
            editor->setVisible (true);
            auto many = std::make_shared<std::vector<EffectEntry>> (list);
            for (const auto& e : { entry ("Pro-R 2", "FabFilter", "VST3"), entry ("Pro-C 2", "FabFilter", "VST3"), entry ("Pro-MB", "FabFilter", "AU"),
                                   entry ("Saturn 2", "FabFilter", "VST3"), entry ("Timeless 3", "FabFilter", "VST3"), entry ("Portal", "Output", "VST3"),
                                   entry ("ProCrusher", "Wavesfactory", "VST3") })
                many->push_back (e);
            editor->getPluginSearch().open (many, "Band 2  /  new slot", "pro", [] (const EffectEntry& e) { return e.name == "Pro-Q 3" && e.format == "VST3"; },
                                            [] (int) {});
            juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
            themeTests::snapshot (screenshots, "Triad-plugin-search-preview.png", *editor);
            editor->getPluginSearch().close();
        }
    }
    {
        // In Triad's window: the effect menu's search, typing, Return loads into the slot.
        TriadProcessor p;
        p.prepareToPlay (48000.0, 512);
        std::unique_ptr<TriadEditor> editor (dynamic_cast<TriadEditor*> (p.createEditor()));
        require (editor != nullptr, "Triad's window");
        editor->setVisible (true);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
        auto& panel = editor->getPluginSearch();
        // Typing reaches the search through the message loop; on a busy machine a window opening (the effect just
        // loaded) can take the 50 ms, so wait for the search to catch up (up to 3 s).
        const auto waitFor = [] (const std::function<bool()>& done)
        {
            for (int i = 0; i < 150 && ! done(); ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
        };
        const int band = 1, slots = p.getSlotCount (band);
        editor->openPluginSearch (band, slots, "t");
        require (panel.isVisible() && panel.getQuery() == "t" && ! panel.getResults().empty(), "Typing in the effect menu opens the search with what was typed");
        panel.getTextBox().insertTextAtCaret ("ime");
        waitFor ([&panel, &editor]
        {
            const auto& results = panel.getResults();
            return ! results.empty() && (*editor->effectList())[(size_t) results.front()].name == "Triad Time";
        });
        require (panel.getQuery() == "time" && panel.getSelectedResult() == 0, "...it narrows as you type, the best match selected");
        const auto list = editor->effectList();
        require ((*list)[(size_t) panel.getResults().front()].name == "Triad Time", "...Triad Time (built in) found by name");
        themeTests::snapshot (screenshots, "Triad-plugin-search.png", *editor);
        panel.handleKey (juce::KeyPress (juce::KeyPress::downKey));
        require (panel.getSelectedResult() == juce::jmin (1, (int) panel.getResults().size() - 1), "Down moves the selection");
        panel.selectResult (0);
        require (panel.chooseSelected() && ! panel.isVisible(), "Return loads the selected plug-in and closes the search");
        juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
        require (p.getSlotCount (band) == slots + 1 && p.getSlotInfo (band, slots).name == "Triad Time", "...into a new slot of the band");
        // Opened again from the menu's magnifying glass (nothing typed yet); Esc closes it.
        editor->openPluginSearch (band, 0);
        const auto offered = std::count_if (list->begin(), list->end(), [] (const EffectEntry& e) { return ! e.crashed; });
        require (panel.isVisible() && panel.getQuery().isEmpty() && (int) panel.getResults().size() == (int) offered, "An empty search lists every plug-in");
        panel.getTextBox().setText ("zzzz-not-a-plugin", true);
        waitFor ([&panel] { return panel.getResults().empty(); });
        require (panel.getResults().empty() && ! panel.chooseSelected() && panel.isVisible(), "No match: nothing loads");
        // 0.26.0 (his pick 48): the + opens it at once; folders, the order, a click loads, nothing typed is lost.
        panel.close();
        require (! panel.isVisible(), "Esc closes the search");
        juce::SharedResourcePointer<TriadSettings> settings; const auto order = settings->getSort(); const bool inTypes = settings->getFavouritesByType();
        editor->chooseEffect (band, p.getSlotCount (band), *editor);
        require (panel.isVisible() && panel.getQuery().isEmpty(), "The + opens the search itself, no menu before it");
        auto fake = std::make_shared<std::vector<EffectEntry>> (std::vector<EffectEntry> { entry ("Pro-Q 3", "FabFilter", "VST3"), entry ("Crashy Effect", "Nobody", "VST3", false, true), entry ("RC-20 Retro Color", "XLN Audio", "VST3", false), entry ("Triad Time", "Thomas Ross", "Built in") }); for (const auto& e : { entry ("EchoBoy", "Soundtoys", "VST3"), entry ("EchoBoy", "Soundtoys", "AU"), entry ("Valhalla Room", "Valhalla DSP", "VST3"), entry ("Amber", "Ace", "VST3"), entry ("Zed Delay", "Ace", "VST3"), entry ("Nameless", "", "VST3") }) fake->push_back (e);
        int chosen = -1; juce::StringArray hearts { "Valhalla Room", "EchoBoy" }; const auto open = [&] { chosen = -1; panel.open (fake, "Band 2", {}, [&hearts] (const EffectEntry& e) { return hearts.contains (e.name) && e.format == "VST3"; }, [&chosen] (int i) { chosen = i; }, [&hearts] (const EffectEntry& e, bool on) { if (on) hearts.add (e.name); else hearts.removeString (e.name); }); };
        const auto names = [&] { juce::StringArray n; for (int i : panel.getResults()) n.add ((*fake)[(size_t) i].name); return n; };
        settings->setSort (TriadSettings::Sort::favourites); settings->setFavouritesByType (false); open();
        require (panel.isFavouritesOnly() && names().joinIntoString (", ") == "EchoBoy, Valhalla Room", "With hearts it opens on the favorites");
        require (panel.openFolder ("Reverb") && names().contains ("Valhalla Room") && ! names().contains ("EchoBoy"), "A folder shows only its own");
        panel.setQuery ("echo"); require (panel.folderName() == "Everything" && names().joinIntoString (", ") == "EchoBoy, EchoBoy", "Typing searches everything");
        panel.setQuery (""); require (panel.folderName() == "Reverb", "...and with nothing typed the folder is back");
        for (int i = 0; i < 40; ++i) { panel.handleKey (juce::KeyPress (juce::KeyPress::tabKey)); require (panel.folderName().isNotEmpty() && (panel.getResults().empty() || panel.getSelectedResult() == 0), "Tab goes from folder to folder"); }
        panel.openFolder ("Everything"); const auto everything = panel.getResults().size(); int crashed = 0; for (const auto& e : *fake) crashed += e.crashed; require ((int) everything == (int) fake->size() - crashed, "Everything is everything");
        panel.press ("A to Z"); auto az = names(); auto sorted = az; sorted.sort (true); require (az == sorted && settings->getSort() == TriadSettings::Sort::alphabetical, "A to Z");
        panel.press ("Company"); { juce::String last; bool rising = true; for (int i : panel.getResults()) { const auto m = (*fake)[(size_t) i].manufacturer.isEmpty() ? juce::String ("zzzz") : (*fake)[(size_t) i].manufacturer; rising = rising && last.compareIgnoreCase (m) <= 0; last = m; } require (rising && panel.getResults().size() == everything, "By company, those without one last"); }
        panel.press ("Type"); { int last = 0; bool rising = true; for (int i : panel.getResults()) { const int t = triad::effectTypes().indexOf (triad::effectType ((*fake)[(size_t) i].description.category, (*fake)[(size_t) i].name)); rising = rising && t >= last; last = t; } require (rising && panel.getResults().size() == everything, "By type"); }
        for (int k = 0; k < (int) everything + 5; ++k) { require (panel.getSelectedResult() == juce::jmin (k, (int) everything - 1), "Down goes over the headings"); panel.handleKey (juce::KeyPress (juce::KeyPress::downKey)); }
        panel.press ("Favorites first"); panel.openFolder ("Everything"); require (names()[0] == "EchoBoy" && names()[1] == "Valhalla Room", "Favorites first");
        // The mouse: a click on the heart, a click on the row.
        const auto click = [&] (juce::Rectangle<int> row, int fromRight) { juce::ListBox* listBox = nullptr; for (auto* c : panel.getChildren()) if (auto* l = dynamic_cast<juce::ListBox*> (c)) listBox = l; const auto at = juce::Point<int> (row.getRight() - fromRight, row.getCentreY()); auto* c = panel.getComponentAt (at); require (listBox != nullptr && c != nullptr && listBox->isParentOf (c), "The row is there"); const auto p0 = c->getLocalPoint (&panel, at).toFloat(); const auto now = juce::Time::getCurrentTime(); const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), p0, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, now, p0, now, 1, false); c->mouseDown (e); c->mouseUp (e); };
        panel.setQuery ("amber"); require (names() == juce::StringArray { "Amber" }, "One found"); click (panel.rowArea (0), 14); require (hearts.contains ("Amber") && panel.isVisible() && panel.getQuery() == "amber" && names() == juce::StringArray { "Amber" }, "The heart keeps it, the search stays as it is");
        click (panel.rowArea (0), 200); require (! panel.isVisible() && chosen >= 0 && (*fake)[(size_t) chosen].name == "Amber", "A click on the row loads it");
        open(); panel.openFolder ("Not checked"); for (int i : panel.getResults()) require (! (*fake)[(size_t) i].verified, "Those not checked are apart"); panel.close();
        open(); panel.press ("Look for new"); panel.close(); juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
        settings->setSort (order); settings->setFavouritesByType (inTypes);
        std::cout << "Plug-in search in Triad's window: passed" << std::endl;
    }
}
}
