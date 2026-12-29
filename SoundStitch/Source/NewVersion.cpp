#include "NewVersion.h"
#include "Ui.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_cryptography/juce_cryptography.h>
#ifndef SS_UPDATE_ADDRESS
 #define SS_UPDATE_ADDRESS ""
#endif

namespace ss
{
namespace
{
using S = juce::String;
S& theAddress() { static S a (SS_UPDATE_ADDRESS); return a; }
bool inDawForTests = false;
constexpr juce::int64 halfADay = 12 * 3600 * 1000, largest = 300 * 1024 * 1024; constexpr int largestNews = 64 * 1024;
juce::PropertiesFile& file() { return ui::prefs(); }
S savedNews() { return file().getValue ("updateNews"); } juce::int64 savedWhen() { return file().getValue ("updateLookedAt").getLargeIntValue(); }
void save (const S& news, juce::int64 when) { file().setValue ("updateNews", news); file().setValue ("updateLookedAt", S (when)); file().saveIfNeeded(); }
// A download goes on when the window is closed: this holds on to it until it is done, or until the last Sound Stitch is gone.
struct Hold final : juce::DeletedAtShutdown { static Hold*& it() { static Hold* k = nullptr; return k; } juce::SharedResourcePointer<NewVersion> versions; ~Hold() override { it() = nullptr; } };
bool isLocal (const S& url) { return url.startsWith ("http://127.0.0.1:"); }   // (the tests' own small server)
// An installer comes from the page latest.json is on, from the place of exactly that version, and is an installer.
bool mayFetch (const S& url, const S& version, const S& platform, const S& address)
{
    if (address.isEmpty() || url.contains ("..") || url.containsAnyOf ("?#%\\ ")) return false; if (isLocal (address)) return url.startsWith (address.upToLastOccurrenceOf ("/", true, false));
    const auto page = address.upToFirstOccurrenceOf ("/releases/", true, false); return address.startsWith ("https://") && page.endsWith ("/releases/") && url.startsWith (page + "download/sound-stitch-v" + version + "/") && url.endsWith (platform == "windows" ? ".exe" : ".pkg");
}
S fileNameOf (const S& url) { return url.fromLastOccurrenceOf ("/", false, false).retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-"); }
}
bool NewVersion::isOn() { return theAddress().isNotEmpty(); }
// V17.0.1: who tries out versions before everybody else has them reads another latest.json on the same page ("sound-stitch-test"); off for everybody at first
bool NewVersion::testVersions() { return file().getBoolValue ("updatesTest", false); }
void NewVersion::setTestVersions (bool b) { if (b == testVersions()) return; file().setValue ("updatesTest", b); save ({}, 0); }
S NewVersion::address() { return testVersions() ? theAddress().replace ("/download/sound-stitch/", "/download/sound-stitch-test/") : theAddress(); }
void NewVersion::setAddressForTests (const S& a) { theAddress() = a; }
std::function<bool (const juce::File&)>& NewVersion::openerForTests() { static std::function<bool (const juce::File&)> f; return f; }
std::function<S (const S&)>& NewVersion::installedForTests() { static std::function<S (const S&)> f; return f; }
void NewVersion::forgetForTests (const S& n, juce::int64 when) { save (n, when); }
void NewVersion::pretendInDawForTests (bool b) { inDawForTests = b; }
juce::File NewVersion::folder() { return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Sound Stitch").getChildFile ("Updates"); }
bool NewVersion::looksByItself() { return ! file().getBoolValue ("updatesByHand", false); }
void NewVersion::setLooksByItself (bool b) { file().setValue ("updatesByHand", ! b); file().saveIfNeeded(); }
S NewVersion::mine() { S v (SS_VERSION); while (v.endsWith (".0")) v = v.dropLastCharacters (2); return "V" + v; }
S NewVersion::platform()
{
   #if JUCE_WINDOWS
    return "windows";
   #elif JUCE_MAC && JUCE_ARM
    return juce::SystemStats::getOperatingSystemType() >= juce::SystemStats::MacOS_12 ? "mac-arm" : "mac-both";   // (the one for Apple chips alone needs macOS 12)
   #elif JUCE_MAC
    return "mac-both";
   #else
    return "linux";
   #endif
}
bool NewVersion::isNewer (const S& a, const S& b)
{
    const auto x = juce::StringArray::fromTokens (a.trim(), ".", ""), y = juce::StringArray::fromTokens (b.trim(), ".", ""); if (a.trim().isEmpty() || ! a.trim().containsOnly ("0123456789.")) return false;
    for (int i = 0; i < juce::jmax (x.size(), y.size()); ++i) if (const int p = x[i].getIntValue(), q = y[i].getIntValue(); p != q) return p > q;
    return false;
}
NewVersion::News NewVersion::read (const S& json, const S& mine_, const S& platform_, const S& address_)
{
    const auto t = juce::JSON::parse (json)["soundstitch"]; const auto v = t["version"].toString().trim(); if (! isNewer (v, mine_)) return {};
    const auto f = t["files"][juce::Identifier (platform_)]; News n; n.installer = { f["url"].toString(), f["sha256"].toString().toLowerCase(), (juce::int64) f["size"] };
    if (! n.installer.isValid() || n.installer.size > largest || ! n.installer.sha256.containsOnly ("0123456789abcdef") || ! mayFetch (n.installer.url, v, platform_, address_)) return {};
    n.version = v; n.name = t["name"].toString().substring (0, 40); n.words = t["words"].toString().substring (0, 34); if (n.name.isEmpty()) n.name = "Sound Stitch V" + v; return n;
}
S NewVersion::installed (const S& name)
{
    if (const auto& f = installedForTests()) return f (name); if (! name.startsWith ("Sound Stitch ") || ! name.containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .") || name.contains ("..")) return {};
   #if JUCE_MAC
    for (const auto* place : { "/Library/Audio/Plug-Ins/VST3/", "/Library/Audio/Plug-Ins/Components/", "~/Library/Audio/Plug-Ins/VST3/", "~/Library/Audio/Plug-Ins/Components/" })
        if (const juce::File p (S (place) + name + (S (place).contains ("VST3") ? ".vst3" : ".component") + "/Contents/Info.plist"); p.existsAsFile())
            if (const auto v = p.loadFileAsString().fromFirstOccurrenceOf ("<key>CFBundleShortVersionString</key>", false, false).fromFirstOccurrenceOf ("<string>", false, false).upToFirstOccurrenceOf ("</string>", false, false).trim(); v.isNotEmpty()) return v;
   #elif JUCE_WINDOWS
    if (const auto p = juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory).getChildFile ("Common Files\\VST3").getChildFile (name + ".vst3").getChildFile ("Contents\\x86_64-win").getChildFile (name + ".vst3"); p.existsAsFile()) return p.getVersion();
   #endif
    return {};
}
void NewVersion::know (const S& json) { news = read (json, SS_VERSION, platform(), address()); if (news.any()) if (const auto v = installed (news.name.upToFirstOccurrenceOf (".", false, false)); v.isNotEmpty()) news.isHere = ! isNewer (news.version, v); }   // (V17.0.1 is installed as "Sound Stitch V17")
NewVersion::NewVersion() : juce::Thread ("Sound Stitch: updates")
{
    // What was found the last time, so the dot is there at once.
    if (! isOn()) return; lookedAt = savedWhen(); if (const auto last = savedNews(); last.isNotEmpty()) { know (last); if (news.any()) step = Step::available; }
}
NewVersion::~NewVersion()
{
    signalThreadShouldExit(); { const juce::ScopedLock hold (lock); if (stream != nullptr) stream->cancel(); } stopThread (12000); cancelPendingUpdate();
}
void NewVersion::stop()
{
    signalThreadShouldExit(); { const juce::ScopedLock hold (lock); if (stream != nullptr) stream->cancel(); }
    stopThread (12000); cancelPendingUpdate(); done = false; job = Job::none; if (step == Step::loading || step == Step::looking) setStep (news.any() ? Step::available : Step::quiet);
    if (Hold::it() != nullptr) juce::MessageManager::callAsync ([] { delete Hold::it(); });
}
void NewVersion::setStep (Step s) { step = s; sendChangeMessage(); }
void NewVersion::windowOpened()
{
    // Only for somebody at the window, in a DAW; never while plug-ins are being scanned or tested.
    if (! isOn() || step == Step::looking || step == Step::loading) return;
    if (news.any()) { know (savedNews()); if (! news.any()) setStep (Step::newest); }   // (it was installed in the meantime)
    if (! looksByItself() || (juce::PluginHostType::getPluginLoadedAs() == juce::AudioProcessor::wrapperType_Undefined && ! inDawForTests) || step == Step::ready) return;
    const auto since = juce::Time::currentTimeMillis() - lookedAt; if (since >= 0 && since < halfADay) return; look();   // (a clock that was wrong does not stop it for ever)
}
void NewVersion::look() { if (! isOn() || job != Job::none) return; begin (Job::look); }
void NewVersion::startOver() { stop(); news = {}; lookedAt = 0; look(); }
void NewVersion::get()
{
    if (job != Job::none) return; if (step == Step::ready) { openInstaller(); return; } if (! news.any()) return;
    wanted = news.installer; const auto name = fileNameOf (wanted.url); if (name.isEmpty() || ! folder().createDirectory()) { problem = "Could not save it"; setStep (Step::failed); return; }
    target = folder().getChildFile (name); if (Hold::it() == nullptr) Hold::it() = new Hold(); begin (Job::load);
}
void NewVersion::begin (Job j)
{
    stopThread (12000); { const juce::ScopedLock hold (lock); done = fine = false; answer.clear(); } problem.clear(); progress = 0.0; job = j; asked = address(); setStep (j == Job::look ? Step::looking : Step::loading);
    if (! startThread (juce::Thread::Priority::low)) { job = Job::none; problem = "Not now"; setStep (Step::failed); }
}
// ---- the network's thread ----
bool NewVersion::fetch (const S& url, juce::OutputStream& out, juce::int64 expected, S& what)
{
    { const juce::ScopedLock hold (lock); if (threadShouldExit()) return false; stream = std::make_unique<juce::WebInputStream> (juce::URL (url), false); stream->withConnectionTimeout (10000).withNumRedirectsToFollow (6).withExtraHeaders ("User-Agent: SoundStitch\r\nCache-Control: no-cache"); }
    auto* in = stream.get(); bool ok = in->connect (nullptr) && in->getStatusCode() == 200; if (! ok) what = "No connection";
    juce::HeapBlock<char> piece (65536); juce::int64 have = 0; const juce::int64 most = expected > 0 ? expected : largestNews;
    while (ok && ! threadShouldExit())
    {
        const int n = in->read (piece, 65536); if (n < 0) { ok = in->isExhausted(); break; } if (n == 0) { if (in->isExhausted()) break; wait (5); continue; }
        have += n; if (have > most || ! out.write (piece, (size_t) n)) { ok = false; what = have > most ? "Not what was expected" : "The disk is full"; } if (expected > 0) progress = juce::jlimit (0.0, 1.0, (double) have / (double) expected);
    }
    { const juce::ScopedLock hold (lock); stream.reset(); }
    if (threadShouldExit()) return false; if (ok && expected > 0 && have != expected) ok = false; if (! ok && what.isEmpty()) what = "The connection was lost"; return ok;
}
void NewVersion::run()
{
    S what, text; bool ok = false;
    if (job == Job::look) { juce::MemoryOutputStream m; ok = fetch (asked, m, 0, what); if (ok) { text = m.toUTF8(); if (! juce::JSON::parse (text).isObject()) { ok = false; what = "No connection"; } } }
    else
    {
        // Beside its place first; only what is exactly what it should be gets its name.
        const auto part = target.getSiblingFile (target.getFileName() + ".part"); part.deleteFile();
        { juce::FileOutputStream f (part); if (f.failedToOpen()) what = "Could not save it"; else { ok = fetch (wanted.url, f, wanted.size, what); f.flush(); if (ok && f.getStatus().failed()) { ok = false; what = "The disk is full"; } } }
        if (ok) { juce::FileInputStream f (part); ok = f.openedOk() && juce::SHA256 (f).toHexString().equalsIgnoreCase (wanted.sha256); if (! ok) what = "Not what was expected"; }
        if (ok) { target.deleteFile(); ok = part.moveFileTo (target); if (! ok) what = "Could not save it"; } if (! ok) part.deleteFile();
    }
    if (threadShouldExit()) return; { const juce::ScopedLock hold (lock); done = true; fine = ok; answer = ok ? text : what; } triggerAsyncUpdate();
}
// ---- back on the message thread ----
void NewVersion::handleAsyncUpdate()
{
    bool ok; S text; { const juce::ScopedLock hold (lock); if (! done) return; done = false; ok = fine; text = answer; } const auto was = job; job = Job::none; if (was == Job::load) juce::MessageManager::callAsync ([] { delete Hold::it(); });
    if (was == Job::look)
    {
        // (no connection: what was known stays; by itself it tries again after an hour)
        if (! ok) { lookedAt = juce::Time::currentTimeMillis() - halfADay + 3600 * 1000; problem = text; setStep (news.any() ? Step::available : Step::failed); return; }
        lookedAt = juce::Time::currentTimeMillis(); save (text, lookedAt); know (text); setStep (news.any() ? Step::available : Step::newest); return;
    }
    if (! ok) { problem = text; setStep (Step::failed); return; } fetched = target; setStep (Step::ready); openInstaller();
}
void NewVersion::openInstaller()
{
    if (! fetched.existsAsFile()) { if (news.any()) setStep (Step::available); return; }
    if (const auto& f = openerForTests()) { f (fetched); return; } if (! fetched.startAsProcess()) fetched.revealToUser();
}
S NewVersion::offer() const
{
    if (step == Step::looking) return "Looking"; if (step == Step::loading) return "Downloading " + S (juce::roundToInt (getProgress() * 100.0)) + " %"; if (step == Step::ready) return "Open the installer"; if (step == Step::failed) return problem + ", try again";
    return news.any() ? "Get " + news.name : S();
}
S NewVersion::hint() const
{
    if (step == Step::loading) return "Click to stop"; if (step == Step::ready) return "Close your DAW, then install"; if (! news.any()) return "Is there a newer one?"; return news.words.isNotEmpty() ? news.words : S ("Downloads and opens it");
}
}
