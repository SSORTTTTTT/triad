#include "Updater.h"
#include "TriadIdentity.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_cryptography/juce_cryptography.h>
#if ! (defined (TRIAD_TIME_PLUGIN) || defined (TRIAD_SPLIT_PLUGIN))
 #define TRIAD_TAKES_PRESETS 1   // (Triad Time and Triad Split, on their own, have none of these)
 #include "FactoryPresets.h"
#endif
#ifndef TRIAD_UPDATE_ADDRESS
 #define TRIAD_UPDATE_ADDRESS ""
#endif

namespace triad
{
namespace
{
using S = juce::String;
S& theAddress() { static S a (TRIAD_UPDATE_ADDRESS); return a; }
constexpr juce::int64 halfADay = 12 * 3600 * 1000, largest = 600 * 1024 * 1024;
// The presets that came without an installer.
#if TRIAD_TAKES_PRESETS
juce::StringArray packsHere() { return factoryPresets::addedPacks(); } juce::File packFolder() { return factoryPresets::addedFolder(); } void packsChanged() { factoryPresets::reload(); }
Updater::News known (const S& json) { return Updater::read (json, TRIAD_VERSION, Updater::platform(), packsHere(), theAddress()); }
#else
juce::File packFolder() { return {}; } void packsChanged() {}
Updater::News known (const S& json) { auto n = Updater::read (json, TRIAD_VERSION, Updater::platform(), {}, theAddress()); if (! n.hasTriad()) n = {}; return n; }
#endif
// A download goes on when the window is closed: this holds on to the updater until it is done, or until the last Triad is gone.
struct Keep final : juce::DeletedAtShutdown { static Keep*& it() { static Keep* k = nullptr; return k; } juce::SharedResourcePointer<Updater> updater; ~Keep() override { it() = nullptr; } };
bool isLocal (const S& url) { return url.startsWith ("http://127.0.0.1:"); }   // (the tests' own small server)
// Only from where latest.json itself is: https, the same place on GitHub.
S home (const S& address) { return isLocal (address) ? address.upToLastOccurrenceOf ("/", true, false) : address.contains ("/releases/") ? address.upToFirstOccurrenceOf ("/releases/", true, false) : address.upToLastOccurrenceOf ("/", true, false); }
bool mayFetch (const S& url, const S& address) { return (url.startsWith ("https://") || isLocal (url)) && address.isNotEmpty() && url.startsWith (home (address)) && ! url.contains (".."); }
S fileNameOf (const S& url) { return url.fromLastOccurrenceOf ("/", false, false).retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-"); }
Updater::File_ fileOf (const juce::var& v, const S& address)
{
    Updater::File_ f { v["url"].toString(), v["sha256"].toString().toLowerCase(), (juce::int64) v["size"] };
    if (! mayFetch (f.url, address) || f.size > largest || ! f.sha256.containsOnly ("0123456789abcdef")) return {}; return f;
}
}
bool Updater::isOn() { return theAddress().isNotEmpty(); }
S Updater::address() { return theAddress(); }
void Updater::setAddressForTests (const S& a) { theAddress() = a; }
std::function<bool (const juce::File&)>& Updater::opener() { static std::function<bool (const juce::File&)> f; return f; }
juce::File Updater::folder() { return TriadSettings::presetFolder().getSiblingFile ("Updates"); }
S Updater::platform()
{
   #if JUCE_WINDOWS
    return "windows";
   #elif JUCE_MAC && JUCE_ARM
    return "mac-arm";
   #elif JUCE_MAC
    return "mac-both";
   #else
    return "linux";
   #endif
}
bool Updater::isNewer (const S& a, const S& b)
{
    const auto x = juce::StringArray::fromTokens (a.trim(), ".", ""), y = juce::StringArray::fromTokens (b.trim(), ".", ""); if (a.trim().isEmpty() || ! a.trim().containsOnly ("0123456789.")) return false;
    for (int i = 0; i < juce::jmax (x.size(), y.size()); ++i) if (const int p = x[i].getIntValue(), q = y[i].getIntValue(); p != q) return p > q;
    return false;
}
Updater::News Updater::read (const S& json, const S& mine, const S& platform_, const juce::StringArray& here, const S& address_)
{
    News n; const auto all = juce::JSON::parse (json); const auto t = all["triad"];
    if (const auto v = t["version"].toString(); isNewer (v, mine)) { n.installer = fileOf (t["files"][juce::Identifier (platform_)], address_); if (n.hasTriad()) { n.version = v; n.name = t["name"].toString().substring (0, 40); n.words = t["words"].toString().substring (0, 34); return n; } }
    if (const auto* packs = all["presets"].getArray())
        for (const auto& p : *packs)   // the first that is not here, fits this Triad and is not inside it already
        {
            const auto id = p["id"].toString(); if (id.isEmpty() || ! id.containsOnly ("abcdefghijklmnopqrstuvwxyz0123456789-") || here.contains (id) || isNewer (p["needs"].toString(), mine)) continue;
            if (const auto inside = p["inside"].toString(); inside.isNotEmpty() && ! isNewer (inside, mine)) continue;
            n.pack = fileOf (p["file"], address_); if (! n.hasPresets()) continue; n.packId = id; n.packName = p["name"].toString().substring (0, 40); n.packCount = (int) p["count"]; break;
        }
    return n;
}
Updater::Updater() : juce::Thread ("Triad: updates")
{
    // What was found the last time, so the dot is there at once.
    if (! isOn()) return; lookedAt = settings->getUpdatesLookedAt(); if (const auto last = settings->getUpdateNews(); last.isNotEmpty()) { news = known (last); if (news.any()) step = Step::available; }
}
Updater::~Updater()
{
    signalThreadShouldExit(); { const juce::ScopedLock hold (lock); if (stream != nullptr) stream->cancel(); } stopThread (12000); cancelPendingUpdate();
}
void Updater::stop()
{
    signalThreadShouldExit(); { const juce::ScopedLock hold (lock); if (stream != nullptr) stream->cancel(); }
    stopThread (12000); cancelPendingUpdate(); done = false; job = Job::none; if (step == Step::loading || step == Step::looking) { step = news.any() ? Step::available : Step::quiet; sendChangeMessage(); }
    if (Keep::it() != nullptr) juce::MessageManager::callAsync ([] { delete Keep::it(); });
}
void Updater::setStep (Step s) { step = s; sendChangeMessage(); }
void Updater::windowOpened()
{
    // Only for somebody at the window, in a DAW; never while plug-ins are being scanned or tested.
    if (! isOn() || ! settings->getLooksForUpdates() || juce::PluginHostType::getPluginLoadedAs() == juce::AudioProcessor::wrapperType_Undefined) return;
    if (step == Step::looking || step == Step::loading || step == Step::ready) return;
    if (const auto when = settings->getUpdatesLookedAt(); when > lookedAt) { lookedAt = when; news = known (settings->getUpdateNews()); setStep (news.any() ? Step::available : Step::newest); }   // (another one looked)
    if (juce::Time::currentTimeMillis() - lookedAt < halfADay) return; look();
}
void Updater::look() { if (! isOn() || job != Job::none) return; begin (Job::look); }
void Updater::get()
{
    if (job != Job::none || waiting().isNotEmpty()) return; if (step == Step::ready) { openInstaller(); return; } if (! news.any()) return;
    wanted = news.hasTriad() ? news.installer : news.pack; const auto to = news.hasTriad() ? folder() : packFolder(); const auto name = news.hasTriad() ? fileNameOf (wanted.url) : news.packId + ".zip";
    if (name.isEmpty() || ! to.createDirectory()) { problem = "Could not save it"; setStep (Step::failed); return; }
    target = to.getChildFile (name); if (Keep::it() == nullptr) Keep::it() = new Keep(); begin (Job::load);
}
void Updater::begin (Job j)
{
    stopThread (12000); { const juce::ScopedLock hold (lock); done = fine = false; answer.clear(); } problem.clear(); progress = 0.0; job = j; setStep (j == Job::look ? Step::looking : Step::loading);
    if (! startThread (juce::Thread::Priority::low)) { job = Job::none; problem = "Try again"; setStep (Step::failed); }
}
// ---- the network's thread -----------------------------------------------------------------------------------------------------------------
bool Updater::fetch (const S& url, juce::OutputStream& out, juce::int64 expected, S& what)
{
    { const juce::ScopedLock hold (lock); if (threadShouldExit()) return false; stream = std::make_unique<juce::WebInputStream> (juce::URL (url), false); stream->withConnectionTimeout (10000).withNumRedirectsToFollow (6).withExtraHeaders ("User-Agent: Triad\r\nCache-Control: no-cache"); }
    auto* in = stream.get(); bool ok = in->connect (nullptr) && in->getStatusCode() == 200; if (! ok) what = "No connection";
    juce::HeapBlock<char> piece (65536); juce::int64 have = 0; const juce::int64 most = expected > 0 ? expected : 512 * 1024;
    while (ok && ! threadShouldExit())
    {
        const int n = in->read (piece, 65536); if (n < 0) { ok = in->isExhausted(); break; } if (n == 0) { if (in->isExhausted()) break; wait (5); continue; }
        have += n; if (have > most || ! out.write (piece, (size_t) n)) { ok = false; what = have > most ? "Not what was expected" : "The disk is full"; } if (expected > 0) progress = juce::jlimit (0.0, 1.0, (double) have / (double) expected);
    }
    { const juce::ScopedLock hold (lock); stream.reset(); }
    if (threadShouldExit()) return false; if (ok && expected > 0 && have != expected) { ok = false; what = "The connection was lost"; } if (! ok && what.isEmpty()) what = "The connection was lost"; return ok;
}
void Updater::run()
{
    S what; bool ok = false; S text;
    if (job == Job::look) { juce::MemoryOutputStream m; ok = fetch (address(), m, 0, what); if (ok) { text = m.toUTF8(); if (! juce::JSON::parse (text).isObject()) { ok = false; what = "No connection"; } } }
    else
    {
        // Beside its place first; only what is exactly what it should be gets its name.
        const auto part = target.getSiblingFile (target.getFileName() + ".part"); part.deleteFile();
        { juce::FileOutputStream f (part); if (f.failedToOpen()) what = "Could not save it"; else { ok = fetch (wanted.url, f, wanted.size, what); f.flush(); ok = ok && ! f.getStatus().failed(); } }
        if (ok) { juce::FileInputStream f (part); ok = f.openedOk() && juce::SHA256 (f).toHexString().equalsIgnoreCase (wanted.sha256); if (! ok) what = "Not what was expected"; }
        if (ok) { target.deleteFile(); ok = part.moveFileTo (target); if (! ok) what = "Could not save it"; } if (! ok) part.deleteFile();
    }
    if (threadShouldExit()) return; { const juce::ScopedLock hold (lock); done = true; fine = ok; answer = ok ? text : what; } triggerAsyncUpdate();
}
// ---- back on the message thread -----------------------------------------------------------------------------------------------------------
void Updater::handleAsyncUpdate()
{
    bool ok; S text; { const juce::ScopedLock hold (lock); if (! done) return; done = false; ok = fine; text = answer; } const auto was = job; job = Job::none; if (was == Job::load) juce::MessageManager::callAsync ([] { delete Keep::it(); });
    if (was == Job::look)
    {
        // (no connection: what was known stays, and it is quiet about it unless somebody asked)
        if (! ok) { problem = text; setStep (news.any() ? Step::available : Step::failed); return; }
        lookedAt = juce::Time::currentTimeMillis(); settings->setUpdateNews (text, lookedAt); news = known (text); setStep (news.any() ? Step::available : Step::newest); return;
    }
    if (! ok) { problem = text; setStep (Step::failed); return; }
    if (news.hasTriad()) { fetched = target; setStep (Step::ready); openInstaller(); return; }
    packsChanged(); news = known (settings->getUpdateNews()); setStep (news.any() ? Step::available : Step::newest);
}
void Updater::openInstaller()
{
    if (! fetched.existsAsFile()) { if (news.any()) setStep (Step::available); return; }
    if (const auto& f = opener()) { f (fetched); return; } if (! fetched.startAsProcess()) fetched.revealToUser();
}
S Updater::waitingIn (const juce::File& executable, const S& running)
{
    const auto contents = executable.getParentDirectory().getParentDirectory(); if (executable.getParentDirectory().getFileName() != "MacOS" || contents.getFileName() != "Contents") return {};
    const auto text = contents.getChildFile ("Info.plist").loadFileAsString(); const auto version = text.fromFirstOccurrenceOf ("<key>CFBundleShortVersionString</key>", false, false).fromFirstOccurrenceOf ("<string>", false, false).upToFirstOccurrenceOf ("</string>", false, false).trim(); return isNewer (version, running) ? version : S();
}
S& Updater::waitingForTests() { static S v; return v; }   // (films: there is no DAW with an old copy)
S Updater::waiting()
{
    if (waitingForTests().isNotEmpty()) return waitingForTests();
   #if JUCE_MAC
    static S last; static juce::uint32 looked = 0; const auto now = juce::Time::getMillisecondCounter(); if (looked != 0 && now - looked < 3000) return last; looked = juce::jmax ((juce::uint32) 1, now); return last = waitingIn (juce::File::getSpecialLocation (juce::File::currentExecutableFile), TRIAD_VERSION);
   #else
    return {};
   #endif
}
S Updater::offer() const
{
    if (const auto w = waiting(); w.isNotEmpty()) return "Quit your DAW to get " + w;
    if (step == Step::looking) return "Looking"; if (step == Step::loading) return "Downloading " + S (juce::roundToInt (getProgress() * 100.0)) + " %"; if (step == Step::ready) return "Open the installer"; if (step == Step::failed) return problem + ", try again";
    if (news.hasTriad()) return "Get " + (news.name.isNotEmpty() ? news.name : "Triad " + news.version); if (news.hasPresets()) return "Get " + (news.packCount > 0 ? S (news.packCount) + " new presets" : S ("new presets")); return {};
}
}
