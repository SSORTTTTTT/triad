// Triad v26's presets: Sound Stitch's 42, each loaded into V26's own effects and saved the way its save button does.
//   TriadPresetMaker make <folder>            writes <folder>/<category>/<name>.triadpreset
//   TriadPresetMaker check <folder>           opens each with V26 again and listens
//   TriadPresetMaker window <pngdir>          the real window with the preset menu (presets from ~/Music/Triad/Presets)
#include "PluginEditor.h"
#include "Stitch/StitchFx.h"
#include "Stitch/StitchBridge.h"
#include "Chains.h"
#include <iostream>
#include <dlfcn.h>
namespace
{
void pump (int ms = 40) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
struct SongHead final : public juce::AudioPlayHead
{
    double ppq = 0;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (120.0); p.setIsPlaying (true); p.setPpqPosition (ppq); p.setTimeSignature (TimeSignature { 4, 4 }); return p; }
};
// What each category is for: hits, kicks, an 808 line, chords. Peaks at -6 dB.
juce::AudioBuffer<float> sound (const juce::String& folder, double seconds)
{
    const int n = (int) (seconds * 48000); juce::AudioBuffer<float> b (2, n); juce::Random r (3); double ph[12] {}; float lp = 0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / 48000.0, beat = std::fmod (t, 0.5), bar = std::fmod (t, 2.0); const float w = r.nextFloat() * 2 - 1; lp += (w - lp) * 0.3f; float L = 0, R = 0;
        const auto saw = [&] (int k, double hz) { ph[k] += hz / 48000.0; if (ph[k] >= 1) ph[k] -= 1; return (float) (ph[k] * 2 - 1); };
        const float kick = (float) (std::exp (-beat * 9) * std::sin (6.28318 * (48 * beat + 7 * (1 - std::exp (-beat * 40)))));
        if (folder == "Kick") L = R = kick;
        else if (folder == "Percussion") L = R = (float) std::exp (-std::fmod (t, 0.25) * 22) * (w - lp * 0.5f + 0.5f * (float) std::sin (6.28318 * 220 * t)) * 0.8f;
        else if (folder == "808 and Bass") { const double hz = bar < 1 ? 49.0 : 41.2; ph[0] += hz / 48000; const double u = std::fmod (t, 1.0); L = R = (float) (std::tanh (1.6 * std::sin (6.28318 * ph[0])) * std::exp (-u * 1.4)) + 0.3f * (w - lp) * (float) std::exp (-u * 60); }
        else { const float g = (float) std::exp (-std::fmod (t, 1.0) * 1.6); int k = 1; for (double hz : { 130.8, 196.0, 311.1, 392.0 }) { L += saw (k++, hz * 1.003); R += saw (k++, hz * 0.997); } L = L * 0.25f * g; R = R * 0.25f * g; if (folder == "Lo-fi") { L += kick * 0.6f; R += kick * 0.6f; } }
        b.setSample (0, i, L); b.setSample (1, i, R);
    }
    b.applyGain (0.5f / juce::jmax (0.01f, b.getMagnitude (0, n))); return b;
}
// How loud it sounds: energy with the ear's weighting (the K filter), the quiet parts left out.
double loud (const juce::AudioBuffer<float>& b)
{
    double sum = 0; int blocks = 0; const int len = 19200; std::vector<double> e;
    juce::AudioBuffer<float> x (b);
    for (int ch = 0; ch < x.getNumChannels(); ++ch)
    {
        const double f[2][5] { { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 }, { 1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621 } };
        for (const auto& c : f) { double x1 = 0, x2 = 0, y1 = 0, y2 = 0; for (int i = 0; i < x.getNumSamples(); ++i) { const double v = x.getSample (ch, i), y = c[0] * v + c[1] * x1 + c[2] * x2 - c[3] * y1 - c[4] * y2; x2 = x1; x1 = v; y2 = y1; y1 = y; x.setSample (ch, i, (float) y); } }
    }
    for (int at = 0; at + len <= x.getNumSamples(); at += len / 4) { double s = 0; for (int ch = 0; ch < 2; ++ch) { const auto m = x.getRMSLevel (ch, at, len); s += (double) m * m; } e.push_back (s); }
    double top = 0; for (auto v : e) top = juce::jmax (top, v); for (auto v : e) if (v > top * 0.01) { sum += v; ++blocks; }
    return 10.0 * std::log10 (juce::jmax (1.0e-9, sum / juce::jmax (1, blocks)));
}
struct Heard { double loudness = 0, peak = 0; bool fine = true; };
Heard play (TriadProcessor& p, const juce::String& folder)
{
    SongHead head; p.setPlayHead (&head); p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); pump (300);   // (a Convolve makes its space outside the audio)
    const auto dry = sound (folder, 6.0); juce::AudioBuffer<float> out (2, dry.getNumSamples()), b (2, 512); juce::MidiBuffer m; out.clear();
    for (int pass = 0; pass < 2; ++pass)
        for (int at = 0; at + 512 <= dry.getNumSamples(); at += 512)
        {
            for (int ch = 0; ch < 2; ++ch) b.copyFrom (ch, 0, dry, ch, at, 512);
            p.processBlock (b, m); head.ppq += 512 / 24000.0; if (at % 25600 == 0) pump (2);
            for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, at, b, ch, 0, 512);
        }
    Heard h; h.loudness = loud (out) - loud (dry); h.peak = juce::Decibels::gainToDecibels (out.getMagnitude (0, out.getNumSamples()));
    for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < out.getNumSamples(); ++i) if (! std::isfinite (out.getSample (ch, i))) h.fine = false;
    p.setPlayHead (nullptr); return h;
}
void add (TriadProcessor& p, int band, const std::vector<Step>& steps)
{
    int slot = 0;
    for (const auto& s : steps)
    {
        auto fx = std::make_unique<StitchFx> (s.type);
        juce::XmlElement x ("TriadFx"); x.setAttribute ("version", 1); x.setAttribute ("type", s.type); x.setAttribute ("mode", s.mode); x.createNewChildElement ("Effect")->addChildElement (s.tree.createXml().release());
        juce::MemoryBlock d; juce::AudioProcessor::copyXmlToBinary (x, d); fx->setStateInformation (d.getData(), (int) d.getSize());
        for (const auto& n : s.notes) fx->setNote (n.first, n.second);
        const auto why = p.loadInstance (band, slot++, std::move (fx)); if (why.isNotEmpty()) std::cout << "!! " << why << std::endl;
    }
}
void setParameter (TriadProcessor& p, const juce::String& id, float v) { auto* q = p.parameters.getParameter (id); jassert (q); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
void savePng (const juce::Image& im, const juce::File& f) { f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); std::cout << f.getFullPathName() << " " << im.getWidth() << "x" << im.getHeight() << std::endl; }
int effectsIn (TriadProcessor& p, juce::StringArray& names)
{
    int n = 0; auto each = [&] (int b) { for (int s = 0; s < p.getSlotCount (b); ++s) if (const auto i = p.getSlotInfo (b, s); i.hasContent) { ++n; names.add (i.name + (i.loaded ? "" : " NOT LOADED")); } };
    each (TriadProcessor::preBand); for (int b = 0; b < p.getBandCount(); ++b) each (b); each (TriadProcessor::postBand); return n;
}
}
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::String what (argc > 1 ? argv[1] : ""); const juce::File dir (argc > 2 ? juce::String (argv[2]) : juce::String ("/tmp/triadpresets")); int bad = 0;
    if (what == "make") for (const auto& r : recipes())
    {
        auto p = std::make_unique<TriadProcessor>(); p->initialize(); pump (20);
        const bool two = r.split > 0; while (p->getBandCount() > (two ? 2 : 1)) if (! p->removeBand (p->getBandCount() - 1)) break;
        if (two) { setParameter (*p, TriadProcessor::crossoverID (0), r.split); add (*p, 0, r.low); add (*p, 1, r.high); add (*p, TriadProcessor::postBand, r.after); }
        else add (*p, 0, r.all);
        pump (60);
        // As loud as without it, so going through them never jumps (at most 12 dB down, 6 up); on every band alike.
        double trim = 0; Heard h; for (int go = 0; go < 3; ++go) { h = play (*p, r.folder); trim = juce::jlimit (-12.0, 6.0, trim - h.loudness); for (int b = 0; b < p->getBandCount(); ++b) setParameter (*p, TriadProcessor::bandGainID (b), (float) (std::round (trim * 10) / 10)); if (std::abs (h.loudness) < 0.3) break; }
        h = play (*p, r.folder);
        p->setPresetName (r.name); const auto f = dir.getChildFile (r.folder).getChildFile (r.name + ".triadpreset"); f.getParentDirectory().createDirectory();
        if (! p->createPresetXml()->writeTo (f)) { ++bad; std::cout << "!! not written" << std::endl; }
        std::cout << r.folder << " / " << r.name << ": trim " << juce::String (trim, 1) << " dB, loudness " << juce::String (h.loudness, 1) << ", peak " << juce::String (h.peak, 1) << " dB, " << (h.fine ? "" : "NOT FINITE ") << f.getSize() << " bytes" << std::endl;
    }
    if (what == "check")
    {
        auto files = dir.findChildFiles (juce::File::findFiles, true, "*.triadpreset"); files.sort(); const auto rs = recipes(); int right = 0;
        for (const auto& r : rs)
        {
            const auto f = dir.getChildFile (r.folder).getChildFile (r.name + ".triadpreset"); auto p = std::make_unique<TriadProcessor>(); auto xml = juce::XmlDocument::parse (f); if (xml == nullptr) { ++bad; std::cout << "MISSING " << f.getFullPathName() << std::endl; continue; }
            p->loadPresetXml (*xml); pump (150);
            juce::StringArray names, wanted; for (auto* c : { &r.all, &r.low, &r.high, &r.after }) for (const auto& s : *c) wanted.add (s.type); effectsIn (*p, names);
            const auto h = play (*p, r.folder); juce::String wrong;
            if (names != wanted) wrong << " effects: " << names.joinIntoString (", ") << " instead of " << wanted.joinIntoString (", ");
            if (! h.fine || h.loudness < -8 || h.loudness > 1.5 || h.peak > 6) wrong << " sound: " << juce::String (h.loudness, 1) << " dB, peak " << juce::String (h.peak, 1);
            // saved again: every effect's settings come back the same
            auto again = p->createPresetXml(); std::function<void (const juce::XmlElement&, juce::StringArray&)> states = [&] (const juce::XmlElement& x, juce::StringArray& o) { for (auto* c : x.getChildIterator()) { if (c->hasTagName ("State")) o.add (c->getAllSubText().trim()); states (*c, o); } };
            juce::StringArray a, b; states (*xml, a); states (*again, b); if (a != b) wrong << " settings differ after opening";
            if (wrong.isEmpty()) ++right; else { ++bad; std::cout << r.folder << " / " << r.name << ":" << wrong << std::endl; }
        }
        std::cout << right << " of " << rs.size() << " right; files " << files.size() << std::endl;
    }
    if (what == "window")
    {
        using Handler = int (*) (void*, void*); if (void* x = dlopen ("libX11.so.6", RTLD_LAZY | RTLD_GLOBAL)) if (auto set = (Handler (*) (Handler)) dlsym (x, "XSetErrorHandler")) set ([] (void*, void*) { return 0; });   // a bare screen without a window manager
        auto p = std::make_unique<TriadProcessor>(); p->initialize(); p->setPlayConfigDetails (2, 2, 48000, 512); p->prepareToPlay (48000, 512);
        std::unique_ptr<juce::AudioProcessorEditor> made (p->createEditor()); auto& e = *dynamic_cast<TriadEditor*> (made.get()); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); pump (500);
        auto shot = [&] (const juce::String& n) { savePng (e.createComponentSnapshot (e.getLocalBounds(), true, 2.0f), dir.getChildFile (n + ".png")); };
        const auto root = TriadSettings::presetFolder(); std::cout << root.getFullPathName() << std::endl;
        for (const auto& pick : { std::pair<const char*, const char*> { "808 and Bass", "Growl Low" }, { "Space", "Dub Tank" }, { "Percussion", "Wood Room" } })
        {
            e.loadPreset (root.getChildFile (pick.first).getChildFile (juce::String (pick.second) + ".triadpreset")); pump (300); shot (juce::String (pick.second));
            stitch::openPresetMenu (e.getPresetMenu(), e.presetFolders(), pick.second); pump (900); shot (juce::String (pick.second) + " menu"); stitch::closePresetMenu (e.getPresetMenu()); pump (500);
        }
        made.reset();
    }
    return bad;
}
