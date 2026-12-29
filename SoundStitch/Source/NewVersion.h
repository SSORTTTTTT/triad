#pragma once
#include <juce_events/juce_events.h>
#include <juce_data_structures/juce_data_structures.h>

// V16: looks whether there is a newer Sound Stitch, and fetches it, as Triad does (its Updater, 0.27.0): a dot on the gear; one click downloads the installer, checks its size and
// SHA-256 and opens it. What there is stands in one small file, latest.json (the address: SS_UPDATE_ADDRESS, CMakeLists.txt; it never changes). Nothing is sent but the request for
// that file. One of these for all of Sound Stitch's windows in a DAW. Everything here belongs to the message thread; the network has a thread of its own.
// (Names of its own throughout: Triad compiles some of Sound Stitch's files.)
namespace ss
{
class NewVersion final : public juce::ChangeBroadcaster, private juce::Thread, private juce::AsyncUpdater
{
public:
    NewVersion();
    ~NewVersion() override;
    enum class Step { quiet, looking, newest, available, loading, ready, failed };   // quiet: not looked yet
    struct Installer { juce::String url, sha256; juce::int64 size = 0; bool isValid() const { return url.isNotEmpty() && sha256.length() == 64 && size > 0; } };
    struct News
    {
        juce::String version, name, words; Installer installer;                      // empty: none newer
        bool isHere = false;                                                         // it is on this computer already, beside this one (every V is a plug-in of its own)
        bool any() const { return installer.isValid() && ! isHere; }
    };
    static bool isOn();                                                              // there is an address to look at
    void windowOpened();                                                             // looks by itself, if it may (the settings) and has not for half a day; only as a plug-in in a DAW
    void look();                                                                     // now
    void get();                                                                      // the one click: downloads, checks, opens the installer
    void openInstaller();                                                            // again
    void stop();                                                                     // lets go of a download
    Step getStep() const noexcept { return step; }
    const News& getNews() const noexcept { return news; }
    bool hasNews() const noexcept { return news.any(); }                             // the dot
    double getProgress() const noexcept { return progress.load(); }                  // 0..1
    juce::String getProblem() const { return problem; }                              // failed: what
    juce::String offer() const;                                                      // "Get Sound Stitch V17", "Downloading 43 %", "Open the installer" ... "": nothing to say
    juce::String hint() const;                                                       // what a click on that does
    static bool looksByItself(); static void setLooksByItself (bool);
    static bool testVersions(); static void setTestVersions (bool); void startOver();   // V17.0.1: also what is still being tried out. After changing it: startOver
    static juce::String mine();                                                      // "V16", "V16.0.1"
    // The parts, on their own (tests).
    static News read (const juce::String& json, const juce::String& myVersion, const juce::String& platform, const juce::String& address);
    static bool isNewer (const juce::String& version, const juce::String& thanThis);
    static juce::String platform();                                                  // "mac-arm", "mac-both", "windows", "linux"
    static juce::String address(); static void setAddressForTests (const juce::String&);
    static juce::File folder();                                                      // Music / Sound Stitch / Updates: where installers are kept
    static juce::String installed (const juce::String& name);                        // the version of the plug-in with this name on this computer; empty: not here
    static std::function<bool (const juce::File&)>& openerForTests();                // instead of opening it
    static std::function<juce::String (const juce::String&)>& installedForTests();
    static void forgetForTests (const juce::String& news = {}, juce::int64 lookedAt = 0);
    static void pretendInDawForTests (bool);
private:
    juce::String asked;                                                              // the address of the look that is under way
    enum class Job { none, look, load };
    void run() override; void handleAsyncUpdate() override;
    void begin (Job); void setStep (Step); void know (const juce::String& json);
    bool fetch (const juce::String& url, juce::OutputStream&, juce::int64 expected, juce::String& what);
    Step step = Step::quiet; News news; juce::String problem; juce::File fetched; juce::int64 lookedAt = 0;
    // between the two threads
    Job job = Job::none; Installer wanted; juce::File target; std::atomic<double> progress { 0.0 };
    juce::CriticalSection lock; std::unique_ptr<juce::WebInputStream> stream; bool done = false, fine = false; juce::String answer;
    JUCE_DECLARE_NON_COPYABLE (NewVersion)
};
}
