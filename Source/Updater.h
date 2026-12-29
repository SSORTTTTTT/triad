#pragma once
#include <juce_events/juce_events.h>
#include <juce_data_structures/juce_data_structures.h>
#include "Settings.h"

// Looks whether there is a newer Triad, and fetches it (0.27.0, Thomas: "can we just have an updater change all this in the build"): a dot on the gear, one click downloads the
// installer, checks it and opens it. New presets can come without an installer (FactoryPresets shows them with Triad's own).
// What there is stands in one small file, latest.json, beside the installers (the address: TRIAD_UPDATE_ADDRESS, CMakeLists.txt; how it is made: tools/release/latest.py). Nothing is sent
// but the request for that file. One of these for all of Triad's windows in a DAW; everything here belongs to the message thread, the network has a thread of its own.
namespace triad
{
class Updater final : public juce::ChangeBroadcaster, private juce::Thread, private juce::AsyncUpdater
{
public:
    Updater();
    ~Updater() override;
    enum class Step { quiet, looking, newest, available, loading, ready, failed };   // quiet: not looked yet
    struct File_ { juce::String url, sha256; juce::int64 size = 0; bool isValid() const { return url.isNotEmpty() && sha256.length() == 64 && size > 0; } };
    struct News
    {
        juce::String version, name, words; File_ installer;                          // empty: none newer
        juce::String packId, packName; int packCount = 0; File_ pack;                // presets to add to this Triad (only when there is no newer Triad: that one has them in it)
        bool hasTriad() const { return installer.isValid(); } bool hasPresets() const { return pack.isValid(); } bool any() const { return hasTriad() || hasPresets(); }
    };
    static bool isOn();                                                              // there is an address to look at
    void windowOpened();                                                             // looks by itself, if it may (the settings) and has not for half a day; only as a plug-in in a DAW
    void look();                                                                     // now
    void get();                                                                      // the one click: downloads, checks, opens the installer (or adds the presets)
    void openInstaller();                                                            // again
    void stop();                                                                     // lets go of a download
    Step getStep() const noexcept { return step; }
    const News& getNews() const noexcept { return news; }
    bool hasNews() const noexcept { return news.any() && step != Step::newest; }     // the dot
    double getProgress() const noexcept { return progress.load(); }                  // 0..1
    juce::String getProblem() const { return problem; }                              // failed: what
    juce::String offer() const;                                                      // "Get Triad v28", "Get 40 new presets", "Downloading 43 %", "Open the installer" ... "": nothing to say
    juce::File getInstallerFile() const { return fetched; }
    // The parts, on their own (tests).
    static News read (const juce::String& json, const juce::String& myVersion, const juce::String& platform, const juce::StringArray& packsHere, const juce::String& address);
    static bool isNewer (const juce::String& version, const juce::String& thanThis);
    static juce::String platform();                                                  // "mac-arm", "mac-both", "windows", "linux"
    static juce::String address(); static void setAddressForTests (const juce::String&);
    static juce::File folder();                                                      // ~/Music/Triad/Updates: where installers are kept
    // The version that is installed when it is newer than the one that is running (0.29.0): FL Studio keeps Triad Time in memory until it is quit, a rescan does not change that (Thomas: "the
    // updater doesn't update triad time when i re-scan"). "": this is the one that is installed. Known on macOS, from the plug-in's own bundle.
    static juce::String waiting(); static juce::String& waitingForTests(); static juce::String waitingIn (const juce::File& executable, const juce::String& running);
    static std::function<bool (const juce::File&)>& opener();                        // tests: instead of opening it
    void lookedLongAgoForTests() { lookedAt = 0; }
private:
    enum class Job { none, look, load };
    void run() override; void handleAsyncUpdate() override;
    void begin (Job); void setStep (Step);
    bool fetch (const juce::String& url, juce::OutputStream&, juce::int64 expected, juce::String& what);
    juce::SharedResourcePointer<TriadSettings> settings;
    Step step = Step::quiet; News news; juce::String problem; juce::File fetched; juce::int64 lookedAt = 0;
    // between the two threads
    Job job = Job::none; File_ wanted; juce::File target; std::atomic<double> progress { 0.0 };
    juce::CriticalSection lock; std::unique_ptr<juce::WebInputStream> stream; bool done = false, fine = false; juce::String answer;
    JUCE_DECLARE_NON_COPYABLE (Updater)
};
}
