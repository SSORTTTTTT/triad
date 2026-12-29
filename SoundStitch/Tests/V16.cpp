// V16: 1/64 notes (older songs keep theirs), the Flanger's Through-zero, and the updates: against a small server of its own
#include "../Source/PluginEditor.h"
#include "../Source/Panels.h"
#include "../Source/NewDot.h"
#include "../Source/FxViews.h"
#include "../Source/FxLive.h"
#include <juce_cryptography/juce_cryptography.h>
#include <iostream>
#include <map>
#include <set>
#include <csignal>
using namespace ss::ui; using ss::Param; using ss::Unit; using V = ss::NewVersion; using Step = V::Step;
namespace
{
int bad = 0; void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl; if (! ok) ++bad; }
void pump (int ms = 30) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
template <class T> T* find (juce::Component& c) { if (auto* t = dynamic_cast<T*> (&c)) return t; for (auto* k : c.getChildren()) if (auto* t = find<T> (*k)) return t; return nullptr; }
void savePng (const juce::Image& i, const juce::File& f) { f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (i, o); }
// ---- notes ----
void notes (const juce::File& pictures)
{
    std::cout << "V16: 1/64 notes" << std::endl;
    // what 1..18 meant until V15, as it was written then
    static const char* was[] { "1/32 triplet", "1/32", "1/32 dotted", "1/16 triplet", "1/16", "1/16 dotted", "1/8 triplet", "1/8", "1/8 dotted", "1/4 triplet", "1/4", "1/4 dotted", "1/2 triplet", "1/2", "1/2 dotted", "1/1 triplet", "1/1", "1/1 dotted" }; static const double f[] { 2.0 / 3.0, 1.0, 1.5 };
    bool same = true; for (int n = 1; n <= 18; ++n) for (double bpm : { 60.0, 93.5, 120.0, 174.0 }) { const int k = n - 1; same = same && Param::noteName (n) == was[k] && juce::exactlyEqual (Param::noteMs (n, bpm), 240000.0 / bpm / 32.0 * (1 << (k / 3)) * f[k % 3]); } check (same, "1 to 18 mean exactly what they meant");
    int opened = 0, kept = 0, tried = 0; for (auto& e : ss::effectList()) { const auto fresh = ss::createEffect (e.name); for (size_t i = 0; i < fresh->params.size(); ++i) if (fresh->params[i].timed) for (int n = 1; n <= 18; ++n) { ++tried; auto t = fresh->toTree(); t.setProperty ("n" + juce::String ((int) i), n, nullptr); auto fx = ss::createEffect (e.name); fx->fromTree (t); fx->followTempo (120); opened += fx->params[i].text() == was[n - 1]; kept += (int) fx->toTree().getProperty ("n" + juce::String ((int) i)) == n; } }
    check (tried == 9 * 18 && opened == tried && kept == tried, "every note of an older song opens as it was and is saved with the same number (" + juce::String (opened) + " of " + juce::String (tried) + ")");
    std::set<juce::String> names; bool longer = true, back = true; double last = 0; for (int k = 0; k < Param::numNotes; ++k) { const int n = Param::noteInOrder (k); names.insert (Param::noteName (n)); const double ms = Param::noteMs (n, 120); longer = longer && (k % 3 != 0 || ms > last * 0.49); if (k % 3 == 1) last = ms; back = back && Param::placeOf (n) == k; }
    check (names.size() == 21 && back && longer, "21 notes, from short to long");
    check (Param::noteFrom (6, 0) == 20 && Param::noteName (20) == "1/64" && Param::noteName (Param::noteFrom (6, 2)) == "1/64 triplet" && Param::noteName (Param::noteFrom (6, 1)) == "1/64 dotted" && Param::noteFrom (5, 2) == 1 && Param::noteFrom (0, 1) == 18, "1/64 triplet, straight and dotted are 19, 20 and 21");
    check (std::abs (Param::noteMs (20, 120) - 31.25) < 1e-9 && std::abs (Param::noteMs (19, 120) - 31.25 * 2 / 3) < 1e-9 && std::abs (Param::noteMs (21, 120) - 46.875) < 1e-9, "at 120: 31.25 ms, 20.8 ms, 46.9 ms");
    { Param q; q.timed = true; q.min = 10; q.max = 1000; q.unit = Unit::ms; q.note = 20; bool all = true; for (int kind = 0; kind < 3; ++kind) { q.note = Param::noteInOrder (kind); for (int k = 0; k <= 6; ++k) { q.setNormalised ((float) k / 6.0f); all = all && q.note == Param::noteInOrder (k * 3 + kind) && std::abs (q.normalised() - (float) k / 6.0f) < 1e-5f; } } q.note = Param::noteFrom (2, 2); q.unit = Unit::hz; q.setNormalised (1.0f); check (all && q.text() == "1/64 triplet" && q.stops() == 6, "the knob stops at every one of its kind (straight, dotted, triplet); a speed is fastest at 1/64"); q.unit = Unit::ms; q.note = 0; q.value = 31; check (Param::noteName (q.nearestNote (120)) == "1/64", "31 ms at 120 is nearest to 1/64"); }
    { auto e = ss::createEffect ("Delay"); e->params[0].note = 20; e->followTempo (120); juce::AudioBuffer<float> b (2, 48000); b.clear(); b.setSample (0, 0, 1); b.setSample (1, 0, 1); e->process (b, 48000); int at = 0; for (int i = 200; i < 3000; ++i) if (std::abs (b.getSample (0, i)) > std::abs (b.getSample (0, at)) || at == 0) at = i; check (std::abs (at - 1500) < 40, "a Delay of 1/64 repeats after 31 ms (" + juce::String (at / 48.0, 1) + ")"); }
    for (double bpm : { 60.0, 200.0, 400.0 }) for (auto& e : ss::effectList()) { auto fx = ss::createEffect (e.name); bool timed = false; for (auto& p : fx->params) if (p.timed) { p.note = 19; timed = true; } if (! timed) continue; fx->followTempo (bpm); juce::Random r (4); juce::AudioBuffer<float> b (2, 24000); for (int c = 0; c < 2; ++c) for (int i = 0; i < 24000; ++i) b.setSample (c, i, r.nextFloat() - 0.5f); fx->process (b, 48000); float peak = 0; bool fine = true; for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) { const float v = b.getSample (c, i); fine = fine && std::isfinite (v); peak = juce::jmax (peak, std::abs (v)); } if (! fine || peak > 8) check (false, e.name + " at 1/64 triplet and " + juce::String (bpm, 0) + " BPM: " + juce::String (peak)); }
    check (true, "all of them play with 1/64 triplet at 60, 200 and 400 BPM"); if (pictures != juce::File()) { Param q; q.timed = true; q.note = 20; savePng (noteMenuForTests (q, soundColours().c, -1), pictures.getChildFile ("V16 notes.png")); }
}
// ---- the Flanger ----
juce::AudioBuffer<float> clicks (double sr, int n, int every) { juce::AudioBuffer<float> b (2, n); b.clear(); for (int i = every; i < n; i += every) for (int c = 0; c < 2; ++c) b.setSample (c, i, 1.0f); juce::ignoreUnused (sr); return b; }
void flanger()
{
    std::cout << "V16: the Flanger goes through zero" << std::endl; const double twoPi = juce::MathConstants<double>::twoPi;
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        const int n = (int) sr * 4, every = (int) (sr * 0.02); auto e = ss::createEffect ("Flanger"); e->mode = 1; e->params[0].value = 0.5f; e->params[1].value = 0; e->params[2].value = 1; auto b = clicks (sr, n, every); e->process (b, sr); check (b.getNumSamples() == n, "as long as before");
        // where the copy of each click is, beside the click
        int crossings = 0; double least = 9, most = -9, off = 0, before = 0; bool first = true; for (int at = every; at + every < n; at += every) { double s = 0, w = 0; for (int i = -(int) (sr * 0.004); i <= (int) (sr * 0.004); ++i) { const double v = std::abs (b.getSample (0, at + i)); s += v * i; w += v; } const double ms = w > 0 ? s / w / sr * 1000 : 99, should = 2.0 * std::sin (twoPi * 0.5 * (at + ms * 0.001 * sr + 0.0026 * sr) / sr); off = juce::jmax (off, std::abs (ms - should)); least = juce::jmin (least, ms); most = juce::jmax (most, ms); if (! first && (ms > 0) != (before > 0)) ++crossings; before = ms; first = false; }
        check (least < -1.95 && most > 1.95 && least > -2.05 && most < 2.05, "the copy runs from 2 ms before the original to 2 ms after it (" + juce::String (least, 2) + " .. " + juce::String (most, 2) + ") at " + juce::String (sr / 1000, 1) + " kHz"); check (off < 0.03, "...along the same sway as Classic, off by at most " + juce::String (off, 3) + " ms"); check (crossings == 3 || crossings == 4, "...and passes it twice a turn (" + juce::String (crossings) + " times in two turns)");
        e->params[2].value = 0.5f; auto h = clicks (sr, n, every); e->process (h, sr); bool there = true; int apart = 0; for (int at = every; at + every < n; at += every) { there = there && std::abs (h.getSample (0, at)) > 0.45f; if (std::abs (h.getSample (0, at)) < 0.52f) ++apart; } check (there && apart > 20, "the original stays exactly where it was");
    }
    // Classic, to the last bit as before (the way it was written until V15)
    const double sr = 44100; juce::Random r (9); juce::AudioBuffer<float> in (2, 30000); for (int c = 0; c < 2; ++c) for (int i = 0; i < in.getNumSamples(); ++i) in.setSample (c, i, r.nextFloat() - 0.5f); auto e = ss::createEffect ("Flanger"); e->params[0].value = 0.7f; e->params[1].value = 0.8f; e->params[2].value = 0.4f; auto out = in; e->process (out, sr);
    const int size = (int) (sr * 0.08) + 4; float worst = 0; for (int ch = 0; ch < 2; ++ch) { std::vector<float> line ((size_t) size, 0.0f); int w = 0; float fb = 0; for (int i = 0; i < in.getNumSamples(); ++i) { const float x = in.getSample (ch, i); line[(size_t) w] = x + fb * (float) (e->p (1) * 0.9); const double ph = twoPi * (double) e->p (0) * i / sr + ch * 0.5, dl = juce::jlimit (1.0, (double) size - 2, (0.6 + 2.0 * (1.0 + std::sin (ph))) * 0.001 * sr); double at = w - dl; if (at < 0) at += size; const int a = (int) at; const float fr = (float) (at - a), y = line[(size_t) a] + (line[(size_t) ((a + 1) % size)] - line[(size_t) a]) * fr; fb = y; worst = juce::jmax (worst, std::abs (x + (y - x) * e->p (2) - out.getSample (ch, i))); w = (w + 1) % size; } } check (worst < 2.0e-6f, "Classic is as it was (" + juce::String (worst, 8) + ")");
    check (e->modes == juce::StringArray { "Classic", "Through-zero" }, "the modes are in the same order");
}
// ---- pictures: every mode of these has its own (his picks, 28 Dec) ----
void pictures16()
{
    std::cout << "V16: a picture for every mode" << std::endl; std::vector<float> past (130); for (int i = 0; i < 130; ++i) past[(size_t) i] = (float) std::exp (-std::fmod ((129 - i) / 60.0 + 0.2, 0.6) / 0.15);
    const auto shot = [&] (const char* type, int mode, double T) { auto e = ss::createEffect (type); e->mode = mode; fxart::Live l; l.v = fxart::liveValues (*e); l.mode = mode; l.T = T; l.age[0] = 0.2; l.age[1] = 0.8; l.past = past; juce::Image im (juce::Image::ARGB, 492, 276, true); { juce::Graphics g (im); fxart::drawLive (g, im.getBounds().toFloat(), type, soundColours().c, l); } return im; };
    const auto apart = [] (const juce::Image& a, const juce::Image& b) { double s = 0; for (int y = 0; y < a.getHeight(); y += 2) for (int x = 0; x < a.getWidth(); x += 2) { const auto p = a.getPixelAt (x, y), q = b.getPixelAt (x, y); s += std::abs (p.getBrightness() * p.getFloatAlpha() - q.getBrightness() * q.getFloatAlpha()); } return s / (a.getWidth() * a.getHeight() / 4.0); };
    const auto clean = shot ("Compressor", 0, 3), punchy = shot ("Compressor", 1, 3), glue = shot ("Compressor", 2, 3); check (apart (clean, punchy) > 0.02 && apart (clean, glue) > 0.02 && apart (punchy, glue) > 0.02, "Compressor: Clean, Punchy and Glue"); const auto wide = shot ("Hyper / Dimension", 0, 3), classic = shot ("Hyper / Dimension", 1, 3); check (apart (wide, classic) > 0.02, "Hyper / Dimension: Wide and Classic"); check (apart (shot ("Flanger", 0, 3.12), shot ("Flanger", 1, 3.12)) > 0.02, "Flanger: Classic and Through-zero");
    { auto e = ss::createEffect ("Flanger"); e->mode = 1; e->params[0].value = e->params[0].max; const auto light = [&] (double T) { const auto im = shot ("Flanger", 1, T); double s = 0; for (int y = 2; y < im.getHeight(); y += 3) for (int x = 2; x < im.getWidth(); x += 3) s += im.getPixelAt (x, y).getBrightness() * im.getPixelAt (x, y).getFloatAlpha(); return s; }; check (light (1.0) > light (1.25) * 1.3 && light (1.5) > light (1.75) * 1.3 && 2 * fxart::liveSpeed (*e) < 2.0, "Through-zero lights up at both zeros of a turn, less than twice a second even at the fastest"); }
    {   // the Clipper's three (his picks 650, 685, 692): each its own, all moved by CEILING, GAIN and the loudness; KNEE where it is heard (Hard has none)
        const auto clip = [&] (int mode, int knob, float to, double loud) { auto e = ss::createEffect ("Clipper"); e->mode = mode; if (knob >= 0) e->params[(size_t) knob].value = e->params[(size_t) knob].min + to * (e->params[(size_t) knob].max - e->params[(size_t) knob].min); fxart::Live l; l.v = fxart::liveValues (*e); l.mode = mode; l.T = 3; l.age[0] = 0.1; l.level = loud; l.past = past; juce::Image im (juce::Image::ARGB, 492, 276, true); { juce::Graphics g (im); fxart::drawLive (g, im.getBounds().toFloat(), "Clipper", soundColours().c, l); } return im; };
        check (apart (clip (0, -1, 0, .8), clip (1, -1, 0, .8)) > 0.02 && apart (clip (1, -1, 0, .8), clip (2, -1, 0, .8)) > 0.02 && apart (clip (0, -1, 0, .8), clip (2, -1, 0, .8)) > 0.02, "Clipper: Soft, Hard and Analog"); juce::StringArray still; const auto e = ss::createEffect ("Clipper");
        for (int m = 0; m < 3; ++m) { for (int k = 0; k < 3; ++k) if (! (m == 1 && k == 1) && apart (clip (m, k, .15f, .5), clip (m, k, .85f, .5)) < 0.004) still.add (e->modes[m] + " " + e->params[(size_t) k].name); if (apart (clip (m, -1, 0, .1), clip (m, -1, 0, .9)) < 0.02) still.add (e->modes[m] + " loudness"); } check (still.isEmpty(), "...moved by every knob one hears, and by how loud it is" + (still.isEmpty() ? juce::String() : " (not: " + still.joinIntoString (", ") + ")"));
    }
    juce::Image quiet (juce::Image::ARGB, 492, 276, true); for (const char* t : { "Compressor", "Clipper", "Hyper / Dimension", "Flanger" }) for (int m = 0; m < (juce::String (t).startsWith ("C") ? 3 : 2); ++m) { auto e = ss::createEffect (t); fxart::Live l; l.v = fxart::liveValues (*e); l.mode = m; juce::Graphics g (quiet); fxart::drawLive (g, quiet.getBounds().toFloat(), t, soundColours().c, l); } check (true, "...also before anything has played");
}
// ---- updates ----
struct Server final : juce::Thread   // answers what it was given; can hang up in the middle, dawdle, send on
{
    struct Page { juce::MemoryBlock body {}; int status = 200, cutAt = -1, pause = 0; juce::String to {}; };
    std::map<juce::String, Page> pages; juce::CriticalSection lock; std::atomic<int> asked { 0 }; juce::StreamingSocket socket; int port = 0;
    Server() : juce::Thread ("test server")
    {
       #if ! JUCE_WINDOWS
        std::signal (SIGPIPE, SIG_IGN);
       #endif
        for (port = 47300; port < 47400; ++port) if (socket.createListener (port, "127.0.0.1")) break; startThread();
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
juce::String sha (const juce::MemoryBlock& b) { return juce::SHA256 (b).toHexString(); }
bool until (std::function<bool()> f, int ms = 8000) { const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) ms; while (! f()) { if (juce::Time::getMillisecondCounter() > end) return false; pump (10); } return true; }
juce::String latest (const juce::String& version, const juce::String& url, const juce::String& hash, const juce::String& size, const juce::String& platform, const juce::String& name = "Sound Stitch V99", const juce::String& words = "More of everything") { return "{\"soundstitch\":{\"version\":\"" + version + "\",\"name\":\"" + name + "\",\"words\":\"" + words + "\",\"files\":{\"" + platform + "\":{\"url\":\"" + url + "\",\"sha256\":\"" + hash + "\",\"size\":" + size + "}}},\"presets\":[]}"; }
void reading()
{
    std::cout << "V16: what latest.json says" << std::endl;
    check (V::isNewer ("17.0.0", "16.0.0") && V::isNewer ("16.0.1", "16.0.0") && V::isNewer ("16.1", "16.0.9") && V::isNewer ("100.0.0", "99.0.0"), "newer is newer"); check (! V::isNewer ("16.0.0", "16.0.0") && ! V::isNewer ("16", "16.0.0") && ! V::isNewer ("0.0.1", "16.0.0") && ! V::isNewer ("", "16.0.0") && ! V::isNewer ("v17", "16.0.0") && ! V::isNewer ("17.0.0-beta", "16.0.0"), "...and nothing else is");
    const juce::String at = "https://github.com/SSORTTTTTT/triad-downloads/releases/download/sound-stitch/latest.json", base = "https://github.com/SSORTTTTTT/triad-downloads/releases/download/sound-stitch-v17.0.0/", good = juce::String::repeatedString ("ab", 32), mac = base + "Sound-Stitch-V17-macOS-AppleSilicon.pkg"; check (V::address() == at, "the address it looks at");
    const auto sees = [&] (const juce::String& url, const juce::String& hash, const juce::String& size, const juce::String& mine = "16.0.0", const juce::String& on = "mac-arm", const juce::String& inFile = "mac-arm") { return V::read (latest ("17.0.0", url, hash, size, inFile, "Sound Stitch V17"), mine, on, at); };
    { const auto n = sees (mac, good, "1000"); check (n.any() && n.name == "Sound Stitch V17" && n.version == "17.0.0" && n.words == "More of everything" && n.installer.size == 1000, "a newer one"); } check (sees (base + "Sound-Stitch-V17-Windows-x64-Setup.exe", good, "9", "16.0.0", "windows", "windows").any() && sees (base + "a.pkg", good, "9", "16.0.0", "mac-both", "mac-both").any(), "...for Windows and for every Mac");
    check (! sees (mac, good, "1000", "17.0.0").any() && ! sees (mac, good, "1000", "18.0.0").any(), "not for one that has it"); check (! sees (mac, good, "1000", "16.0.0", "windows").any(), "nothing for this computer: nothing offered");
    juce::StringArray let; for (const auto& u : { mac.replace ("https://", "http://"), juce::String ("https://example.com/x.pkg"), mac.replace ("SSORTTTTTT", "somebody"), mac.replace ("triad-downloads", "triad"), mac.replace ("v17.0.0", "v16.5.0"), mac.replace ("sound-stitch-v17.0.0", "v0.27.0"), base + "../sound-stitch/x.pkg", base + "%2e%2e/x.pkg", mac + "?x=.pkg", base + "x.sh", base + "x.exe", juce::String ("file:///x.pkg"), juce::String ("http://127.0.0.1:47300/x.pkg"), juce::String() }) if (sees (u, good, "10").any()) let.add (u); check (let.isEmpty(), "only an installer from the place of exactly that version " + let.joinIntoString (", "));
    check (! sees (mac, "abc", "10").any() && ! sees (mac, juce::String::repeatedString ("zz", 32), "10").any() && ! sees (mac, good, "0").any() && ! sees (mac, good, "-5").any() && ! sees (mac, good, "99999999999").any(), "...with a size and a SHA-256 that can be right");
    bool quiet = true; for (const auto* rubbish : { "", "{", "[]", "null", "{\"soundstitch\":3}", "{\"soundstitch\":{\"version\":[1]},\"presets\":{}}", "{\"triad\":{\"version\":\"99.0.0\"}}", "<html>404</html>" }) quiet = quiet && ! V::read (rubbish, "16.0.0", "mac-arm", at).any(); check (quiet, "rubbish is nothing");
    {   // a repair: V17.0.0 is offered V17.0.1, V17.0.1 is not; its installer has the whole number
        const juce::String repaired = "https://github.com/SSORTTTTTT/triad-downloads/releases/download/sound-stitch-v17.0.1/Sound-Stitch-V17.0.1-macOS-AppleSilicon.pkg"; const auto j = latest ("17.0.1", repaired, good, "1000", "mac-arm", "Sound Stitch V17.0.1");
        check (V::read (j, "17.0.0", "mac-arm", at).name == "Sound Stitch V17.0.1" && ! V::read (j, "17.0.1", "mac-arm", at).any() && ! V::read (j, "18.0.0", "mac-arm", at).any(), "V17.0.1 is for V17, not for one that has it");
        juce::String asked; V::installedForTests() = [&] (const juce::String& n) { asked = n; return juce::String ("17.0.1"); }; const auto was = V::address(); V::setAddressForTests (at); V::forgetForTests (j.replace ("17.0.1", "99.0.1").replace ("mac-arm", V::platform()).replace (".pkg", V::platform() == "windows" ? ".exe" : ".pkg"), 1); { V u; check (! u.hasNews() || asked == "Sound Stitch V99", "it is looked for under the name it is installed with: " + asked); } V::installedForTests() = nullptr; V::forgetForTests(); V::setAddressForTests (was);
    }
    {   // "Test versions": another latest.json on the same page; everybody else goes on reading the usual one
        const auto was = V::address(); check (! V::testVersions() && was == at, "test versions are off at first"); V::setTestVersions (true); const auto tests = V::address(); check (tests == "https://github.com/SSORTTTTTT/triad-downloads/releases/download/sound-stitch-test/latest.json", "on: it reads " + tests.fromLastOccurrenceOf ("download/", false, false));
        const auto j = latest ("17.0.2", "https://github.com/SSORTTTTTT/triad-downloads/releases/download/sound-stitch-v17.0.2/Sound-Stitch-V17.0.2-macOS-AppleSilicon.pkg", good, "1000", "mac-arm", "Sound Stitch V17.0.2"); check (V::read (j, "17.0.1", "mac-arm", tests).any() && ! V::read (j, "17.0.1", "windows", tests).any(), "a test version with only the Mac's installer: offered on the Mac, nothing for the others"); V::setTestVersions (false); check (V::address() == was, "off again");
    }
    { juce::String number (SS_VERSION); while (number.endsWith (".0")) number = number.dropLastCharacters (2); check (V::mine() == "V" + number && number.upToFirstOccurrenceOf (".", false, false) == juce::String (SS_GEN), "this one is " + V::mine()); }
}
struct Win
{
    SoundStitchProcessor p; std::unique_ptr<juce::AudioProcessorEditor> ed; SoundStitchEditor* e = nullptr;
    Win() { p.prepareToPlay (44100.0, 512); ed.reset (p.createEditor()); e = dynamic_cast<SoundStitchEditor*> (ed.get()); ed->setVisible (true); ed->addToDesktop (0); e->syncForTests(); pump (80); }
    NewDot& dot() { return *find<NewDot> (*e); } SettingsOverlay* settings() { return find<SettingsOverlay> (*e); }
    juce::Image shot (float sc = 1.0f) { return ed->createComponentSnapshot (ed->getLocalBounds(), true, sc); }
};
void fetching (const juce::File& pictures)
{
    std::cout << "V16: looking, downloading, opening" << std::endl; Server server; check (server.port < 47400, "the test's server"); juce::Random r (5); juce::MemoryBlock file (3 * 1024 * 1024 + 17); for (size_t i = 0; i < file.getSize(); ++i) file[i] = (char) r.nextInt (256);
    const auto was = V::address(); V::setAddressForTests (server.at ("latest.json")); V::forgetForTests(); V::setLooksByItself (true); V::folder().deleteRecursively(); juce::String here; V::installedForTests() = [&] (const juce::String&) { return here; }; int opened = 0; juce::File last; V::openerForTests() = [&] (const juce::File& f) { ++opened; last = f; return true; };
    const juce::String size ((juce::int64) file.getSize()), one = V::platform() == "windows" ? "Sound-Stitch-V99.exe" : "Sound-Stitch-V99.pkg"; const auto says = [&] (const juce::String& version, const juce::String& hash) { server.text ("latest.json", latest (version, server.at (one), hash, size, V::platform())); }; const auto left = [] { return V::folder().findChildFiles (juce::File::findFiles, false).size(); };
    {
        Win w; auto& u = w.dot().getVersions(); check (! w.dot().isVisible() && server.asked == 0, "outside a DAW it does not look by itself; no dot"); w.e->openSettingsForTests(); pump (60); auto* s = w.settings(); check (s != nullptr, "the settings"); if (s == nullptr) return; const auto words = [&] { pump (40); return s->wordsForTests(); };
        check (words().contains ("Look for an update") && words().contains (V::mine()) && words().contains ("Look by itself") && words().contains ("By hand"), "which one this is, Look for an update, and the switch"); check (s->spotsForTests().size() <= 80, "every word has its light (" + juce::String (s->spotsForTests().size()) + ")"); if (pictures != juce::File()) savePng (w.shot (2.0f), pictures.getChildFile ("V16 settings.png"));
        s->clickForTests ("update"); check (until ([&] { return u.getStep() == Step::failed; }) && ! w.dot().isVisible() && words().contains ("No connection, try again"), "no page there: it says so"); says ("0.0.1", sha (file)); s->clickForTests ("update"); check (until ([&] { return u.getStep() == Step::newest; }) && words().contains ("The newest") && ! s->spotsForTests().contains ("update"), "an older one there: this is the newest"); check (! w.dot().isVisible(), "...no dot");
        says ("99.0.0", sha (file)); u.look(); check (until ([&] { return u.getStep() == Step::available; }) && until ([&] { return w.dot().isVisible(); }, 1000) && words().contains ("Get Sound Stitch V99"), "a newer one: the dot, and the word that gets it"); check (u.hint() == "More of everything", "its hint says what is new");
        if (pictures != juce::File()) { savePng (w.shot (2.0f), pictures.getChildFile ("V16 settings, a newer one.png")); s->clickForTests ("done"); pump (300); savePng (w.shot (2.0f), pictures.getChildFile ("V16 dot.png")); w.e->openSettingsForTests(); pump (60); s = w.settings(); }
        // something else than it should be; half of it; stopped; sent on to another place; right
        server.set (one, { juce::MemoryBlock (file.getSize(), true) }); s->clickForTests ("update"); check (until ([&] { return u.getStep() == Step::failed; }) && opened == 0 && left() == 0, "not what it should be: thrown away, not opened (" + u.getProblem() + ")"); check (w.dot().isVisible() && u.offer().endsWith ("try again"), "it can be tried again");
        { juce::MemoryBlock more (file); more.append ("x", 1); server.set (one, { more }); s->clickForTests ("update"); check (until ([&] { return u.getStep() == Step::failed; }) && opened == 0 && left() == 0, "larger than it should be: thrown away"); }
        { Server::Page half { file }; half.cutAt = 100000; server.set (one, half); s->clickForTests ("update"); check (until ([&] { return u.getStep() == Step::failed; }) && opened == 0 && left() == 0, "the connection lost: nothing is left"); }
        { Server::Page slow { file }; slow.pause = 20; server.set (one, slow); s->clickForTests ("update"); check (until ([&] { return u.getStep() == Step::loading && u.getProgress() > 0.05; }) && u.offer().startsWith ("Downloading "), "it says how far it is: " + u.offer()); if (pictures != juce::File()) { pump (60); s->resized(); savePng (w.shot (2.0f), pictures.getChildFile ("V16 settings, downloading.png")); } const auto from = juce::Time::getMillisecondCounter(); s->clickForTests ("update"); check (u.getStep() == Step::available && juce::Time::getMillisecondCounter() - from < 1500 && opened == 0, "a click stops it at once"); }
        { Server::Page on; on.status = 302; on.to = server.at ("elsewhere/file"); server.set (one, on); server.set ("elsewhere/file", { file }); s->clickForTests ("update"); check (until ([&] { return u.getStep() == Step::ready || u.getStep() == Step::failed; }, 20000) && u.getStep() == Step::ready && opened == 1 && last == V::folder().getChildFile (one), "one click: downloaded, checked, opened " + u.getProblem()); juce::MemoryBlock got; last.loadFileAsData (got); check (got == file && left() == 1, "...exactly the installer, and only that"); }
        check (words().contains ("Open the installer"), "Open the installer"); s->clickForTests ("update"); check (opened == 2, "...again");
        // the switch
        s->clickForTests ("updates:1"); check (! V::looksByItself(), "By hand"); s->clickForTests ("updates:0"); check (V::looksByItself(), "Look by itself");
        here = "99.0.0"; { Win w2; check (until ([&] { return ! w2.dot().isVisible(); }, 1000) && u.getStep() == Step::newest, "installed in the meantime: no dot any more"); }   /* (the dot hears of it one message later) */ check (words().contains ("Sound Stitch V99 is installed"), "...and the settings say so"); here = "98.0.0"; u.look(); check (until ([&] { return u.getStep() == Step::available; }), "an older one with that name is no reason to be quiet"); here = {};
    }
    pump (100);
    // by itself, in a DAW: at most twice a day
    {
        V::pretendInDawForTests (true); says ("99.0.0", sha (file)); const auto now = juce::Time::currentTimeMillis(); const auto asks = [&] (juce::int64 ago) { V::forgetForTests ("{}", now - ago); const int before = server.asked; { Win w; pump (500); } pump (60); return server.asked.load() - before; };
        check (asks (24LL * 3600 * 1000) == 1, "in a DAW it looks by itself"); check (asks (11LL * 3600 * 1000) == 0 && asks (60 * 1000) == 0, "...not again within half a day"); check (asks (13LL * 3600 * 1000) == 1, "...after that once more"); check (asks (-24LL * 3600 * 1000) == 1, "a clock that was wrong does not stop it");
        V::forgetForTests ("{}", 0); const int before = server.asked; { Win a; pump (300); Win b; pump (300); Win c; pump (300); check (server.asked - before == 1 && a.dot().isVisible() && c.dot().isVisible(), "three windows: asked once, a dot on each"); } pump (60); V::setLooksByItself (false); check (asks (24LL * 3600 * 1000) == 0, "By hand: never by itself"); V::setLooksByItself (true); V::pretendInDawForTests (false);
    }
    // the window closed while it downloads: it goes on; and all gone in the middle
    {
        says ("99.0.0", sha (file)); Server::Page slow { file }; slow.pause = 4; server.set (one, slow); opened = 0; { Win w; auto& u = w.dot().getVersions(); u.look(); until ([&] { return u.getStep() == Step::available; }); u.get(); check (until ([&] { return u.getProgress() > 0.02; }), "on its way"); } check (until ([&] { return opened == 1; }, 20000), "the window closed: the download goes on, and the installer opens"); pump (60);
        { V u; check (u.hasNews() && u.offer() == "Get Sound Stitch V99", "known the next time, without looking"); } { V u; u.get(); pump (60); } check (true, "gone in the middle: nothing hangs"); until ([] { return false; }, 500);
    }
    V::openerForTests() = nullptr; V::installedForTests() = nullptr; V::folder().deleteRecursively(); V::forgetForTests(); V::setAddressForTests (was);
}
}
// Which modes have a picture of their own: every effect in every mode, at the settings it opens with (and what the pictures without a film are)
int v16Modes()
{
    juce::ScopedJuceInitialiser_GUI gui; nightMode() = true; std::vector<float> past (130); for (int i = 0; i < 130; ++i) past[(size_t) i] = (float) std::exp (-std::fmod ((129 - i) / 60.0 + 0.2, 0.6) / 0.15);
    for (auto& info : ss::effectList())
    {
        const auto e0 = ss::createEffect (info.name); if (e0 == nullptr) continue; std::cout << info.name << (fxart::isLive (*e0) ? "" : "  [no film of its own kind]") << std::endl; std::vector<juce::Image> all;
        for (int m = 0; m < juce::jmax (1, e0->modes.size()); ++m)
        {
            auto e = ss::createEffect (info.name); e->mode = m; juce::String same; if (fxart::isLive (*e))
            {
                fxart::Live l; l.v = fxart::liveValues (*e); l.mode = m; l.T = 3.3; l.age[0] = 0.1; l.age[1] = 0.7; l.past = past; l.level = 0.7; l.way = fxart::distortionWay (m); if (info.name == juce::String ("Filter")) for (int i = 0; i < 200; ++i) l.resp.push_back (1.0f); juce::Image im (juce::Image::ARGB, 246, 138, true); { juce::Graphics g (im); fxart::drawLive (g, im.getBounds().toFloat(), info.name, soundColours().c, l); }
                if (info.name != juce::String ("Filter")) for (size_t k = 0; k < all.size(); ++k) { bool eq = true; for (int y = 0; y < 138 && eq; y += 2) for (int x = 0; x < 246 && eq; x += 2) eq = all[k].getPixelAt (x, y) == im.getPixelAt (x, y); if (eq) same << " same as " << e0->modes[(int) k]; } all.push_back (im);
            }
            if (e0->modes.size() > 0) std::cout << "    " << e0->modes[m] << (same.isEmpty() ? "" : "   <<<" + same) << std::endl;
        }
    }
    return 0;
}
int v16Tests (const juce::String& pictures)
{
    nightMode() = true; bad = 0; juce::ScopedJuceInitialiser_GUI gui; const auto dir = pictures.isNotEmpty() ? juce::File (pictures) : juce::File(); notes (dir); flanger(); pictures16(); reading(); fetching (dir); std::cout << (bad == 0 ? "ALL PASSED (V16)" : "FAILED: " + std::to_string (bad)) << std::endl; return bad;
}
// The real page over https, as the plug-in reads it: the Mac's and Windows' own network code.
int v16Net()
{
    juce::ScopedJuceInitialiser_GUI gui; bad = 0; V::forgetForTests(); { V u; u.look(); const bool there = until ([&] { return u.getStep() != Step::looking; }, 40000); check (there && u.getStep() != Step::failed, "over https: " + V::address() + " " + u.getProblem()); check (prefs().getValue ("updateNews").contains ("soundstitch"), "it is Sound Stitch's: " + prefs().getValue ("updateNews").substring (0, 90)); }
    V::forgetForTests(); std::cout << (bad == 0 ? "THE UPDATES WORK OVER HTTPS" : "FAILED") << std::endl; return bad;
}
