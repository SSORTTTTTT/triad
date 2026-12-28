#pragma once
#include "PickTests.h"
#include "../Source/Updater.h"
#include "../Source/UpdateDot.h"
#include <juce_cryptography/juce_cryptography.h>
#include <csignal>

// 0.27.0: the updater (Thomas: "can we just have an updater change all this in the build"), against a small server of its own.
namespace new27Tests
{
using fxTests::check; using fxTests::findAll; using lookTests::pump; using U = triad::Updater; using Step = U::Step;
// Answers what it was given; can hang up in the middle, dawdle, send on.
struct Server final : juce::Thread
{
    struct Page { juce::MemoryBlock body {}; int status = 200, cutAt = -1, pause = 0; juce::String to {}; };
    std::map<juce::String, Page> pages; juce::CriticalSection lock; std::atomic<int> asked { 0 }; juce::StreamingSocket socket; int port = 0;
    Server() : juce::Thread ("test server")
    {
       #if ! JUCE_WINDOWS
        std::signal (SIGPIPE, SIG_IGN);   // (somebody hanging up is what is tested here)
       #endif
        for (port = 47100; port < 47200; ++port) if (socket.createListener (port, "127.0.0.1")) break; startThread();
    }
    ~Server() override { signalThreadShouldExit(); socket.close(); stopThread (4000); }
    juce::String at (const juce::String& path) const { return "http://127.0.0.1:" + juce::String (port) + "/" + path; }
    void set (const juce::String& path, Page p) { const juce::ScopedLock hold (lock); pages["/" + path] = std::move (p); }
    void text (const juce::String& path, const juce::String& t) { Page p; p.body.append (t.toRawUTF8(), t.getNumBytesAsUTF8()); set (path, std::move (p)); }
    void run() override
    {
        while (! threadShouldExit())
        {
            std::unique_ptr<juce::StreamingSocket> c (socket.waitForNextConnection()); if (c == nullptr) { if (threadShouldExit()) return; wait (5); continue; } ++asked;
            juce::String head; char b[2048]; while (! head.contains ("\r\n\r\n") && c->waitUntilReady (true, 2000) == 1) { const int n = c->read (b, 2047, false); if (n <= 0) break; head += juce::String::fromUTF8 (b, n); }
            Page p; { const juce::ScopedLock hold (lock); const auto it = pages.find (head.fromFirstOccurrenceOf (" ", false, false).upToFirstOccurrenceOf (" ", false, false)); if (it != pages.end()) p = it->second; else p.status = 404; }
            const juce::String h = "HTTP/1.1 " + juce::String (p.status) + " X\r\nContent-Length: " + juce::String ((juce::int64) p.body.getSize()) + (p.to.isNotEmpty() ? "\r\nLocation: " + p.to : juce::String()) + "\r\nConnection: close\r\n\r\n"; c->write (h.toRawUTF8(), (int) h.getNumBytesAsUTF8());
            const int all = p.cutAt >= 0 ? p.cutAt : (int) p.body.getSize(); int refused = 0; for (int i = 0; i < all && ! threadShouldExit();) { if (c->waitUntilReady (false, 3000) != 1) break; const int n = c->write (static_cast<const char*> (p.body.getData()) + i, juce::jmin (16384, all - i)); if (n < 0 && ! c->isConnected()) break; if (n <= 0) { if (++refused > 2000) break; wait (2); continue; } refused = 0; i += n; if (p.pause > 0) wait (p.pause); } c->close();
        }
    }
};
inline juce::String sha (const juce::MemoryBlock& b) { return juce::SHA256 (b).toHexString(); }
inline bool until (std::function<bool()> f, int ms = 8000) { const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) ms; while (! f()) { if (juce::Time::getMillisecondCounter() > end) return false; pump (10); } return true; }
inline void reading()
{
    check (U::isNewer ("0.28.0", "0.27.0") && U::isNewer ("0.27.1", "0.27.0") && U::isNewer ("1.0", "0.99.9") && U::isNewer ("0.100.0", "0.27.0"), "Newer is newer");
    check (! U::isNewer ("0.27.0", "0.27.0") && ! U::isNewer ("0.27", "0.27.0") && ! U::isNewer ("0.26.9", "0.27.0") && ! U::isNewer ("", "0.27.0") && ! U::isNewer ("v28", "0.27.0") && ! U::isNewer ("0.28.0-beta", "0.27.0"), "...and nothing else is");
    const juce::String home = "https://github.com/SSORTTTTTT/triad-downloads/releases/", at = home + "latest/download/latest.json", good = juce::String::repeatedString ("ab", 32);
    const auto json = [&] (const juce::String& url, const juce::String& hash = juce::String::repeatedString ("ab", 32), const juce::String& size = "1000", const juce::String& v = "0.28.0") { return "{\"triad\":{\"version\":\"" + v + "\",\"name\":\"Triad v28\",\"words\":\"Activation\",\"files\":{\"mac-arm\":{\"url\":\"" + url + "\",\"sha256\":\"" + hash + "\",\"size\":" + size + "}}}}"; };
    const auto sees = [&] (const juce::String& j, const juce::String& mine = "0.27.0", const juce::String& on = "mac-arm") { return U::read (j, mine, on, {}, at); };
    { const auto n = sees (json (home + "download/v28/Triad-v28.pkg")); check (n.hasTriad() && n.name == "Triad v28" && n.version == "0.28.0" && n.words == "Activation" && n.installer.size == 1000, "A newer Triad"); }
    check (! sees (json (home + "download/v28/Triad-v28.pkg"), "0.28.0").any() && ! sees (json (home + "download/v28/Triad-v28.pkg"), "0.29.0").any(), "Not for one that has it");
    check (! sees (json (home + "download/v28/Triad-v28.pkg"), "0.27.0", "windows").any(), "Nothing for this computer: nothing offered");
    for (const auto& u : { juce::String ("http://github.com/SSORTTTTTT/triad-downloads/releases/x.pkg"), juce::String ("https://example.com/x.pkg"), juce::String ("https://github.com/somebody/else/releases/x.pkg"), home + "../../../else/x.pkg", juce::String ("file:///x.pkg"), juce::String() }) check (! sees (json (u)).any(), "Only from Triad's own page: " + u);
    check (! sees (json (home + "x.pkg", "abc")).any() && ! sees (json (home + "x.pkg", juce::String::repeatedString ("zz", 32))).any() && ! sees (json (home + "x.pkg", good, "0")).any() && ! sees (json (home + "x.pkg", good, "99999999999")).any(), "...with what it must be");
    for (const auto* rubbish : { "", "{", "[]", "null", "{\"triad\":3}", "{\"triad\":{\"version\":[1]},\"presets\":{}}", "<html>404</html>" }) check (! sees (rubbish).any(), "Rubbish is nothing");
    const auto pack = [&] (const juce::String& id, const juce::String& needs, const juce::String& inside) { return "{\"id\":\"" + id + "\",\"name\":\"More\",\"count\":40,\"needs\":\"" + needs + "\",\"inside\":\"" + inside + "\",\"file\":{\"url\":\"" + home + "download/p/" + id + ".zip\",\"sha256\":\"" + good + "\",\"size\":10}}"; };
    const auto packs = "{\"presets\":[" + pack ("batch-3", "0.27.0", "0.28.0") + "," + pack ("batch-4", "0.27.0", "0.29.0") + "," + pack ("../bad", "0.27.0", "") + "]}";
    check (U::read (packs, "0.27.0", "linux", {}, at).packId == "batch-3" && U::read (packs, "0.27.0", "linux", { "batch-3" }, at).packId == "batch-4" && ! U::read (packs, "0.27.0", "linux", { "batch-3", "batch-4" }, at).any(), "One pack after the other, none twice");
    check (U::read (packs, "0.28.0", "linux", {}, at).packId == "batch-4" && ! U::read (packs, "0.26.0", "linux", {}, at).any() && ! U::read (packs, "0.30.0", "linux", {}, at).any(), "Not those already inside, nor for an older Triad");
}
inline void fetching (const juce::File& pictures)
{
    Server server; check (server.port < 47200, "The test's server"); juce::Random r (5); juce::MemoryBlock installer (3 * 1024 * 1024 + 17); for (size_t i = 0; i < installer.getSize(); ++i) installer[i] = (char) r.nextInt (256);
    const auto was = U::address(); U::setAddressForTests (server.at ("latest.json")); juce::SharedResourcePointer<TriadSettings> settings; settings->setUpdateNews ({}, 0); triad::factoryPresets::addedFolder().deleteRecursively(); triad::factoryPresets::reload(); U::folder().deleteRecursively();
    int opened = 0; juce::File last; U::opener() = [&] (const juce::File& f) { ++opened; last = f; return true; };
    const auto latest = [&] (const juce::String& version, const juce::String& hash, const juce::String& more = {}, const juce::String& url = "Triad-v99.pkg") { server.text ("latest.json", "{\"triad\":{\"version\":\"" + version + "\",\"name\":\"Triad v99\",\"words\":\"More of everything\",\"files\":{\"" + U::platform() + "\":{\"url\":\"" + server.at (url) + "\",\"sha256\":\"" + hash + "\",\"size\":" + juce::String ((juce::int64) installer.getSize()) + "}}}" + more + "}"); };
    TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.addToDesktop (0); e.setVisible (true); pump (80); std::vector<UpdateDot*> dots; findAll (e, dots); check (dots.size() == 1 && ! dots[0]->isVisible(), "Nothing new: no dot"); auto& u = dots[0]->getUpdater(); auto& panel = e.getSettingsPanel();
    check (server.asked == 0, "Outside a DAW it does not look by itself");
    const auto press = [&] (const char* id) { pump (80); return panel.press (id); };   // (the panel sees what is new thirty times a second)
    const auto says = [&] { return " (step " + juce::String ((int) u.getStep()) + ", " + u.getProblem() + ", " + juce::String (u.getProgress(), 3) + ", asked " + juce::String (server.asked.load()) + ", opened " + juce::String (opened) + " " + last.getFullPathName() + ")"; };
    // Nobody there; then nothing new; then a newer one.
    e.openSettings (SettingsPanel::more); pump (40); check (press ("look"), "Look for an update"); check (until ([&] { return u.getStep() == Step::failed; }) && ! dots[0]->isVisible() && (pump (80), panel.spotNames().contains ("look")), "No page there: says so, and can look again");
    latest ("0.1.0", sha (installer)); press ("look"); check (until ([&] { return u.getStep() == Step::newest; }) && ! dots[0]->isVisible(), "The newest already: " + juce::String ((int) u.getStep()) + " " + u.getProblem() + " asked " + juce::String (server.asked.load())); pump (60); check (! panel.spotNames().contains ("update"), "Nothing to get");
    latest ("99.0.0", sha (installer)); u.look(); check (until ([&] { return u.getStep() == Step::available && dots[0]->isVisible(); }) && u.offer() == "Get Triad v99", "A newer one: the dot" + says()); pump (60);
    for (const char* page : { "page:0", "page:1", "page:2" }) { panel.press (page); check (panel.spotNames().contains ("update"), "It can be got on every page"); } check (panel.spotNames().contains ("updateHere"), "...and beside the version");
    if (pictures != juce::File()) { pump (100); themeTests::snapshot (pictures, "Update-settings.png", e); panel.close(); pump (60); themeTests::snapshot (pictures, "Update-dot.png", e); e.openSettings (SettingsPanel::more); }
    // Something else than it should be; half of it; stopped; sent on to another place; right.
    server.set ("Triad-v99.pkg", { juce::MemoryBlock (installer.getSize(), true) }); press ("update"); check (until ([&] { return u.getStep() == Step::failed; }) && opened == 0 && U::folder().findChildFiles (juce::File::findFiles, false).isEmpty(), "Not what it should be: thrown away, not opened"); check (dots[0]->isVisible() && u.offer().contains ("try again"), "It can be tried again");
    { Server::Page half { installer }; half.cutAt = 100000; server.set ("Triad-v99.pkg", half); press ("update"); check (until ([&] { return u.getStep() == Step::failed; }) && opened == 0 && U::folder().findChildFiles (juce::File::findFiles, false).isEmpty(), "The connection lost: nothing is left"); }
    { Server::Page slow { installer }; slow.pause = 20; server.set ("Triad-v99.pkg", slow); u.get(); check (until ([&] { return u.getStep() == Step::loading && u.getProgress() > 0.05; }) && u.offer().startsWith ("Downloading"), "It says how far it is"); const auto from = juce::Time::getMillisecondCounter(); press ("update"); check (u.getStep() == Step::available && juce::Time::getMillisecondCounter() - from < 1500 && opened == 0, "A click stops it at once"); }
    { Server::Page on; on.status = 302; on.to = server.at ("elsewhere/file"); server.set ("Triad-v99.pkg", on); server.set ("elsewhere/file", { installer }); press ("updateHere"); const bool there = until ([&] { return u.getStep() == Step::ready || u.getStep() == Step::failed; }, 20000); check (there && u.getStep() == Step::ready && opened == 1 && last == U::folder().getChildFile ("Triad-v99.pkg"), "Downloaded, checked, opened" + says()); juce::MemoryBlock got; last.loadFileAsData (got); check (got == installer, "...exactly the installer"); check (U::folder().findChildFiles (juce::File::findFiles, false).size() == 1, "...and only that"); }
    pump (60); press ("update"); check (opened == 2 && u.offer() == "Open the installer", "Opened again");
    // The window closed while it downloads: it goes on, and the next window knows. (A second updater: as another DAW, it knows what the first found.)
    panel.press ("updates:1"); check (! settings->getLooksForUpdates(), "By hand"); panel.press ("updates:0"); check (settings->getLooksForUpdates(), "By itself"); panel.press ("updates:1"); panel.close();
    // Presets without an installer.
    {
        const auto& all = triad::factoryPresets::list(); const int before = (int) all.size(); const auto xml = triad::factoryPresets::load (0); check (xml != nullptr, "One of Triad's"); juce::MemoryBlock zip;
        { juce::ZipFile::Builder b; const auto add = [&b] (const juce::String& name, const juce::String& t) { b.addEntry (new juce::MemoryInputStream (t.toRawUTF8(), t.getNumBytesAsUTF8(), true), 9, name, juce::Time()); }; add ("index.txt", "Mix|" + all[0].category + "|A Preset From Afar|EQ\nMix|" + all[0].category + "|" + all[0].name + "|EQ\nMotion|A New Category|Another From Afar|EQ, Delay\n"); add ("Mix/" + all[0].category + "/A Preset From Afar.triadpreset", xml->toString()); add ("Motion/A New Category/Another From Afar.triadpreset", xml->toString()); juce::MemoryOutputStream o (zip, false); b.writeToStream (o, nullptr); }
        const auto offer = ",\"presets\":[{\"id\":\"batch-3\",\"name\":\"Batch 3\",\"count\":2,\"needs\":\"0.1.0\",\"file\":{\"url\":\"" + server.at ("batch-3.zip") + "\",\"sha256\":\"" + sha (zip) + "\",\"size\":" + juce::String ((juce::int64) zip.getSize()) + "}}]"; server.set ("batch-3.zip", { zip });
        latest ("99.0.0", sha (installer), offer); u.look(); check (until ([&] { return u.getStep() == Step::available; }) && u.offer() == "Get Triad v99", "A newer Triad has them in it"); latest ("0.1.0", sha (installer), offer); u.look(); check (until ([&] { return u.getNews().hasPresets() && dots[0]->isVisible(); }) && u.offer() == "Get 2 new presets", "New presets: the dot too");
        const auto name = all[0].name; u.get(); check (until ([&] { return u.getStep() == Step::newest && ! dots[0]->isVisible(); }) && opened == 2, "Added without an installer" + says()); check ((int) triad::factoryPresets::list().size() == before + 2, "Two more, the one that was there already left out");
        check (triad::factoryPresets::list()[0].name == name && triad::factoryPresets::find ("A Preset From Afar") == before, "Triad's own stay where they are"); e.loadFactoryPreset (before); check (p.getPresetName() == "A Preset From Afar", "It opens");
        int places = 0, news = 0; for (const auto& f : e.presetFolders()) { if (f.section == "Mix" && f.name == all[0].category) { ++places; check (f.items.back().name == "A Preset From Afar", "With the others of its category"); } if (f.name == "A New Category") { ++news; check (f.section == "Motion", "In its section"); } } check (places == 1 && news == 1, "One folder of each name");
        juce::String order; for (const auto& f : e.presetFolders()) if (! order.endsWith (f.section + " ")) order << f.section << " "; check (order == "Mix Motion Time Mine ", "The sections stay together: " + order);
        u.look(); check (until ([&] { return u.getStep() == Step::newest; }), "Not offered twice"); p.initialize(); triad::factoryPresets::addedFolder().deleteRecursively(); triad::factoryPresets::reload(); check ((int) triad::factoryPresets::list().size() == before, "Gone again");
    }
    U::opener() = nullptr; U::folder().deleteRecursively(); settings->setUpdateNews ({}, 0); settings->setLooksForUpdates (true); U::setAddressForTests (was);
}
// Closed while it downloads, and all gone while it downloads.
inline void closing()
{
    Server server; juce::MemoryBlock file (2 * 1024 * 1024, true); const auto was = U::address(); U::setAddressForTests (server.at ("latest.json")); juce::SharedResourcePointer<TriadSettings> settings; int opened = 0; U::opener() = [&] (const juce::File&) { ++opened; return true; };
    server.text ("latest.json", "{\"triad\":{\"version\":\"99.0.0\",\"name\":\"Triad v99\",\"files\":{\"" + U::platform() + "\":{\"url\":\"" + server.at ("a.pkg") + "\",\"sha256\":\"" + sha (file) + "\",\"size\":" + juce::String ((juce::int64) file.getSize()) + "}}}}"); Server::Page slow { file }; slow.pause = 4; server.set ("a.pkg", slow);
    { TriadProcessor p; TriadEditor e (p); e.addToDesktop (0); e.setVisible (true); std::vector<UpdateDot*> dots; findAll (e, dots); auto& u = dots[0]->getUpdater(); u.look(); check (until ([&] { return u.getStep() == Step::available; }), "There is one"); u.get(); check (until ([&] { return u.getProgress() > 0.02; }), "On its way"); }
    check (until ([&] { return opened == 1; }), "The window closed: the download goes on, and the installer opens"); pump (60);
    { U u; check (u.hasNews() && u.offer() == "Get Triad v99", "Known the next time, without looking"); }
    { U u; u.get(); pump (60); const auto from = juce::Time::getMillisecondCounter(); juce::ignoreUnused (from); } check (opened == 1 || opened == 2, "Gone in the middle: nothing hangs");
    until ([] { return false; }, 700); U::opener() = nullptr; U::folder().deleteRecursively(); settings->setUpdateNews ({}, 0); U::setAddressForTests (was);
}
// A real page over https, as on GitHub (only where TRIAD_TESTS_NET says which one: the Mac's and Windows's own network code).
inline void net()
{
    const auto page = juce::SystemStats::getEnvironmentVariable ("TRIAD_TESTS_NET", {}); if (page.isEmpty()) return; const auto was = U::address(); U::setAddressForTests (page); { U u; u.look(); check (until ([&] { return u.getStep() != Step::looking; }, 30000) && u.getStep() != Step::failed, "Over https: " + u.getProblem()); }
    juce::SharedResourcePointer<TriadSettings> settings; settings->setUpdateNews ({}, 0); U::setAddressForTests (was); std::cout << "PASS: the updater over https" << std::endl;
}
// Two bands can move the divider between them: each has its ghost on the Bands page (Thomas's video of 28 December: Band 3's was missing).
inline void ghosts (const juce::File& pictures)
{
    TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.addToDesktop (0); e.setVisible (true); pump (60); auto& d = e.getDisplay(); const auto link = [&p] (int band, const char* name) -> bool { for (const auto& q : p.getDestinations (band)) if (q.second.startsWith (name)) { p.setLfoOn (band, 0, true); return p.addRoute (band, 0, q.first) >= 0; } return false; };
    d.refreshIfChanged(); check (d.movingBands().empty(), "Nothing moves: no ghost"); check (link (2, "Widen"), "Band 3 widens"); pump (80); d.refreshIfChanged(); check (d.movingBands() == std::vector<int> { 2 }, "Band 3's ghost alone");
    check (link (1, "High cut"), "Band 2's upper edge too"); pump (80); d.refreshIfChanged(); check (d.movingBands() == std::vector<int> { 1, 2 }, "Both bands' ghosts, on the one divider between them"); if (pictures != juce::File()) themeTests::snapshot (pictures, "Two-ghosts.png", e);
    std::cout << "PASS: the ghosts of two bands" << std::endl;
}
inline void run (const juce::File& pictures) { ghosts (pictures); reading(); fetching (pictures); closing(); net(); std::cout << "PASS: the updater" << std::endl; }
}
