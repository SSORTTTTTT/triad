// Mock-ups drawn by Triad's own code (Thomas: "mockups first, drawn by the plug-in's own code, then build after my OK").
// TriadMockups <outDir> <what>: the real window in a chosen state, saved as PNG at twice the size (Retina).
// Needs a display (on Linux: Xvfb). No DAW, no plug-ins: the slots show names as a mock-up would.
#include "../Source/PluginEditor.h"
#include "../Source/FactoryPresets.h"
#include "../Source/TriadSplit.h"
#include "../Source/Stitch/StitchFx.h"
#include "../Source/TriadTime.h"
#include "../Source/ShapePanel.h"
#include "../Source/Stitch/StitchBridge.h"
#include "../Source/ViewPanel.h"
#include "Mock26c.h"
#include "Mock42.h"
#include "Mock45.h"
#include "Mock46.h"
#include "Mock47.h"
#include "Mock48.h"
#include "Mock49.h"
#include "Mock50.h"
#include "Mock51.h"
#include "Real27.h"
#include "Film27.h"
#include "Mock54.h"
#include "Mock55.h"
#include "Mock56.h"
#include "Mock57.h"
#include "Mock58.h"
#include "Mock59.h"
#include "Mock60.h"
#include "Mock61.h"
#include "Mock62.h"
#include "Mock63.h"
#include "Mock64.h"
#include "Mock65.h"
#include "Mock66.h"
#include "Mock67.h"
#include "Mock68.h"
#include "Mock69.h"
#include "Mock70.h"
#include "Mock71.h"
#include "Mock72.h"
#include "Mock73.h"
#include "Mock74.h"
#include "StitchMutate.h"
#include "Mock76.h"
#include "Mock77.h"
#include "Mock78.h"
#include "Mock79.h"
#include "Mock80.h"
#include "Mock81.h"
#include "MockLogo.h"
#include <iostream>

namespace mockpointer { bool available(); void moveTo (int x, int y); void button (bool down); }

namespace
{
void pump (int ms = 80) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
// The host: a song at 120 BPM, playing (so the LFOs, BAND NOW and the matrix's pictures move).
struct SongHead final : public juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 120.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setBpm (bpm);
        p.setIsPlaying (true);
        p.setPpqPosition (ppq);
        p.setTimeSignature (TimeSignature { 4, 4 });
        return p;
    }
};
void savePng (const juce::Image& im, const juce::File& f)
{
    f.getParentDirectory().createDirectory();
    f.deleteFile();
    juce::FileOutputStream o (f);
    juce::PNGImageFormat().writeImageToStream (im, o);
    std::cout << "  " << f.getFullPathName() << "  " << im.getWidth() << "x" << im.getHeight() << std::endl;
}
struct Mix   // drums, a bass, wide saw chords and a lead: 120 BPM
{
    double t = 0; juce::Random r { 4 }; float low = 0, soft[2] {}, phases[16] {};
    void fill (juce::AudioBuffer<float>& x)
    {
        static const float roots[] { 55.0f, 43.65f, 65.41f, 49.0f };
        for (int i = 0; i < x.getNumSamples(); ++i)
        {
            t += 1.0 / 48000.0;
            const double beat = std::fmod (t, 0.5), eighth = std::fmod (t, 0.25), sixteenth = std::fmod (t, 0.125), back = std::fmod (t + 0.5, 1.0); const float root = roots[(int) (t / 2.0) % 4], n = r.nextFloat() * 2 - 1;
            low += (n - low) * 0.25f; const float duck = 1.0f - 0.65f * (float) std::exp (-beat * 9);
            float v = 0.8f * (float) (std::exp (-beat * 8) * std::sin (6.2832 * (46 * beat + 6 * (1 - std::exp (-beat * 35)))));
            v += back < 0.45 ? 0.36f * (float) std::exp (-back * 14) * (n * 0.8f + (float) std::sin (t * 1240)) : 0.0f;
            v += 0.12f * (n - low) * (float) std::exp (-sixteenth * (std::fmod (t, 0.25) > 0.125 ? 26 : 55));
            const auto saw = [&] (int k, float hz) { phases[k] += hz / 48000.0f; if (phases[k] >= 1.0f) phases[k] -= 1.0f; return phases[k] * 2 - 1; };
            v += 0.2f * duck * ((float) std::sin (6.2832 * phases[0]) + 0.35f * saw (0, root));
            float chord[2] {}; int k = 1; for (float m : { 4.0f, 4.757f, 5.993f, 8.0f }) { chord[0] += saw (k++, root * m * 1.004f); chord[1] += saw (k++, root * m * 0.996f); }
            const float lead = saw (10, root * (std::fmod (t, 1.0) < 0.5 ? 16.0f : 17.96f)) * (float) std::exp (-eighth * 7);
            for (int c = 0; c < 2; ++c) { soft[c] += (chord[c] * 0.055f * duck + lead * 0.07f - soft[c]) * 0.42f; x.setSample (c, i, juce::jlimit (-1.0f, 1.0f, 0.82f * (v + soft[c]))); }
        }
    }
};
// Something to see in the spectrum: pink-ish noise with a low hum and a few partials, like a mix.
void feed (TriadProcessor& p, double seconds)
{
    juce::AudioBuffer<float> b (2, 512);
    juce::MidiBuffer midi;
    juce::Random r (7);
    double ph1 = 0, ph2 = 0, ph3 = 0;
    float b0 = 0, b1 = 0, b2 = 0;
    for (int block = 0; block < (int) (seconds * 48000 / 512); ++block)
    {
        for (int i = 0; i < 512; ++i)
        {
            const float w = r.nextFloat() * 2 - 1;
            b0 = 0.99765f * b0 + w * 0.0990460f; b1 = 0.96300f * b1 + w * 0.2965164f; b2 = 0.57000f * b2 + w * 1.0526913f;
            const float pink = (b0 + b1 + b2 + w * 0.1848f) * 0.05f;
            ph1 += 55.0 / 48000; ph2 += 220.0 / 48000; ph3 += 1760.0 / 48000;
            const float v = pink + 0.25f * (float) std::sin (juce::MathConstants<double>::twoPi * ph1)
                          + 0.06f * (float) std::sin (juce::MathConstants<double>::twoPi * ph2) + 0.015f * (float) std::sin (juce::MathConstants<double>::twoPi * ph3);
            b.setSample (0, i, v); b.setSample (1, i, v);
        }
        p.processBlock (b, midi);
    }
}
TriadProcessor::SlotInfo slot (const juce::String& name, float mix = 100.0f, int latency = 0, bool modulated = false, bool enabled = true)
{
    TriadProcessor::SlotInfo s;
    s.name = name; s.format = "VST3"; s.loaded = s.hasContent = name.isNotEmpty(); s.enabled = enabled;
    s.reportedLatency = s.latency = latency; s.mix = s.liveMix = mix; s.modulated = modulated;
    return s;
}
// Menus inside the window are drawn with round corners: not opaque, so the window shows round them.
void seeThroughMenus (juce::Component& editor) { for (auto* c : editor.getChildren()) if (c->getName() == "menu") c->setOpaque (false); }
int lfoShape = 14;   // the preset shape on band 1's third slot (mock-ups: one that reads well)
// What a film films: a window, and a song that plays on.
struct Stage
{
    virtual ~Stage() = default;
    virtual juce::Component& editor() = 0;
    virtual void advance (double seconds) = 0;
    virtual juce::Image shot (float scale = 2.0f) = 0;
    juce::Point<float> centre (juce::Component& c) { return editor().getLocalPoint (&c, c.getLocalBounds().getCentre()).toFloat(); }
    juce::Point<float> at (juce::Component& c, juce::Point<float> p) { return editor().getLocalPoint (&c, p.roundToInt()).toFloat(); }
};
struct Window final : public Stage
{
    TriadProcessor p;
    SongHead song;
    std::unique_ptr<TriadEditor> e;
    bool fakeNames = false;
    // The song plays on for `seconds` (the audio runs through Triad, so everything that follows it moves).
    juce::Component& editor() override { return *e; }
    void advance (double seconds) override
    {
        juce::AudioBuffer<float> b (2, 512);
        juce::MidiBuffer midi;
        static juce::Random r (11);
        static double t = 0, bassPhase = 0, chordPhase[6] {};
        static float hiss = 0, hatState = 0;
        constexpr double twoPi = juce::MathConstants<double>::twoPi;
        for (int block = 0; block < juce::jmax (1, (int) (seconds * 48000 / 512)); ++block)
        {
            for (int i = 0; i < 512; ++i)
            {
                // Something like a song at 120 BPM: a kick on each beat, a bass line, a chord that changes every bar,
                // hats between the beats and a little noise, so the bands' pictures move as they would with music.
                const double beats = t * song.bpm / 60.0, inBeat = std::fmod (beats, 1.0);
                const int bar = (int) (beats / 4.0) % 4;
                const float kick = (float) (std::exp (-inBeat * 14.0) * std::sin (twoPi * 50.0 * t * (1.0 + 1.5 * std::exp (-inBeat * 30.0))));
                const double roots[] { 55.0, 43.65, 49.0, 41.2 }, root = roots[bar];
                bassPhase += root / 48000.0;
                const double bp = std::fmod (bassPhase, 1.0);
                const float bass = (float) ((2.0 * bp - 1.0) * 0.5 + std::sin (twoPi * bassPhase)) * 0.18f * (float) (0.6 + 0.4 * std::exp (-std::fmod (beats * 2.0, 1.0) * 6.0));
                const double chord[] { root * 4.0, root * 5.04, root * 6.0, root * 8.0, root * 10.08, root * 12.0 };
                float pad = 0.0f;
                for (int k = 0; k < 6; ++k)
                {
                    chordPhase[k] += chord[k] / 48000.0;
                    pad += (float) (std::sin (twoPi * chordPhase[k]) + 0.35 * std::sin (2.0 * twoPi * chordPhase[k]) + 0.15 * std::sin (3.0 * twoPi * chordPhase[k]));
                }
                pad *= 0.022f;
                const float white = r.nextFloat() * 2 - 1;
                hatState = white - hiss; hiss = white;                                     // a rough high pass
                const float hat = hatState * 0.22f * (float) std::exp (-std::fmod (beats + 0.5, 1.0) * 40.0) + hatState * 0.012f;
                const float v = 0.55f * kick + bass + pad + hat;
                b.setSample (0, i, v); b.setSample (1, i, v);
                t += 1.0 / 48000.0;
            }
            p.processBlock (b, midi);
            song.ppq += 512.0 / 48000.0 * song.bpm / 60.0;
        }
    }
    // Three bands like the CI's preview: 250 Hz and 2.5 kHz, slots with names, band 2's mix at 80 %.
    Window()
    {
        p.setPlayHead (&song);
        p.prepareToPlay (48000, 512);
        for (int s = 1; s < 3; ++s) p.addSlot (0);
        p.addSlot (2);
        p.setSlotMix (0, 1, 65);
        p.setSlotMix (2, 0, 30);
        if (auto* mix = p.parameters.getParameter (TriadProcessor::bandMixID (1))) mix->setValueNotifyingHost (mix->convertTo0to1 (80.0f));
        if (auto* vol = p.parameters.getParameter (TriadProcessor::bandGainID (2))) vol->setValueNotifyingHost (vol->convertTo0to1 (-3.5f));
        // LFOs on band 1's third slot and band 3's first slot (each slot has its LFO, routed, silent until it has a line).
        p.setLfoShape (0, p.getSlotLfo (0, 2), triad::mod::preset (lfoShape), false);
        p.setLfoShape (2, p.getSlotLfo (2, 0), triad::mod::preset (9), false);
        e.reset (dynamic_cast<TriadEditor*> (p.createEditor()));
        e->setVisible (true);
        e->addToDesktop (0);
        pump (200);
        feed (p, 1.5);
        for (int i = 0; i < 12; ++i) { e->refreshNow(); pump (40); }
    }
    // The names a session might have (the mock-up has no plug-ins to load).
    void names()
    {
        const std::vector<std::vector<TriadProcessor::SlotInfo>> bands {
            { slot ("Parametric EQ", 100, 0), slot ("Tape Saturation", 65, 72), slot ("Triad Time", 100, 0, true) },
            { slot ("Plate Reverb", 100, 0) },
            { slot ("De-esser", 30, 128), slot ({}, 100) } };
        for (int b = 0; b < (int) bands.size(); ++b)
            if (auto* strip = e->getStrip (b))
                for (int s = 0; s < (int) bands[(size_t) b].size() && s < strip->getNumRows(); ++s)
                {
                    auto info = bands[(size_t) b][(size_t) s];
                    info.mix = info.liveMix = p.getSlotMix (b, s);   // as turned (the films turn them)
                    strip->getRow (s).update (info, (int) bands[(size_t) b].size());
                }
    }
    juce::Image shot (float scale = 2.0f) override { if (fakeNames) names(); seeThroughMenus (*e); return e->createComponentSnapshot (e->getLocalBounds(), true, scale); }
};
// Triad Time on its own (the plug-in), a drum loop's worth of sound going through it.
struct TimeWindow final : public Stage
{
    TriadTime p;
    SongHead song;
    std::unique_ptr<juce::AudioProcessorEditor> e;
    juce::Component& editor() override { return *e; }
    void advance (double seconds) override
    {
        juce::AudioBuffer<float> b (2, 512);
        juce::MidiBuffer midi;
        static double t = 0;
        for (int block = 0; block < juce::jmax (1, (int) (seconds * 48000 / 512)); ++block)
        {
            for (int i = 0; i < 512; ++i)
            {
                // A kick every beat and a hat between: something with shape to see behind the grid.
                const double beat = std::fmod (t * song.bpm / 60.0, 1.0);
                const float kick = (float) (std::exp (-beat * 18.0) * std::sin (juce::MathConstants<double>::twoPi * 55.0 * t * (1.0 + 2.0 * std::exp (-beat * 30.0))));
                const double half = std::fmod (beat + 0.5, 1.0);
                const float hat = (float) (std::exp (-half * 60.0)) * (juce::Random::getSystemRandom().nextFloat() * 2 - 1) * 0.25f;
                b.setSample (0, i, 0.6f * kick + hat); b.setSample (1, i, 0.6f * kick + hat);
                t += 1.0 / 48000.0;
            }
            p.processBlock (b, midi);
            song.ppq += 512.0 / 48000.0 * song.bpm / 60.0;
        }
    }
    TimeWindow()
    {
        p.setPlayHead (&song);
        p.prepareToPlay (48000, 512);
        e.reset (p.createEditor());
        e->setVisible (true);
        e->addToDesktop (0);
        pump (200);
        advance (2.0);
        pump (200);
    }
    juce::Image shot (float scale = 2.0f) override { seeThroughMenus (*e); return e->createComponentSnapshot (e->getLocalBounds(), true, scale); }
};

// Triad Split on its own.
struct SplitWindow final : public Stage
{
    TriadSplit p; SongHead song; std::unique_ptr<juce::AudioProcessorEditor> e; double t = 0;
    juce::Component& editor() override { return *e; }
    void advance (double seconds) override
    {
        juce::AudioBuffer<float> b (juce::jmax (2, p.getTotalNumOutputChannels()), 512); juce::MidiBuffer midi; auto& r = juce::Random::getSystemRandom();
        for (int block = 0; block < juce::jmax (1, (int) (seconds * 48000 / 512)); ++block) { b.clear(); for (int i = 0; i < 512; ++i) { const double beat = std::fmod (t * 2.0, 1.0); const float v = (float) (0.6 * std::exp (-beat * 14.0) * std::sin (6.2832 * 55.0 * t) + 0.12 * std::sin (6.2832 * 440.0 * t) * std::exp (-std::fmod (t * 4.0, 1.0) * 3.0)) + (r.nextFloat() - 0.5f) * 0.3f * (float) std::exp (-std::fmod (beat + 0.5, 1.0) * 30.0); b.setSample (0, i, v); b.setSample (1, i, v); t += 1.0 / 48000.0; } p.processBlock (b, midi); }
    }
    SplitWindow() { p.setPlayHead (&song); p.prepareToPlay (48000, 512); e.reset (p.createEditor()); e->setVisible (true); e->addToDesktop (0); pump (200); advance (1.0); pump (200); }
    juce::Image shot (float scale = 2.0f) override { return e->createComponentSnapshot (e->getLocalBounds(), true, scale); }
};
template <class T> T* findIn (juce::Component& c, std::function<bool (T&)> ok)
{
    for (auto* child : c.getChildren())
    {
        if (auto* t = dynamic_cast<T*> (child); t != nullptr && ok (*t)) return t;
        if (auto* found = findIn<T> (*child, ok)) return found;
    }
    return nullptr;
}

// The menu open in the window (menus open inside it for the films), or null.
juce::Component* openMenu (juce::Component& editor)
{
    juce::Component* found = nullptr;
    for (auto* c : editor.getChildren()) if (c->getName() == "menu" && c->isVisible()) found = c;
    return found;
}
// A film: the real mouse (the X pointer) moves, presses and drags over the window while the song plays; every frame
// is the window as Triad draws it, with the pointer drawn on (no circle where it presses: Thomas took that for part of
// the design). Saved as a GIF, and chosen frames as PNGs.
struct Film
{
    Stage& w;
    juce::File dir;
    juce::String name;
    float scale = 1.0f;
    static constexpr int fps = 20;
    juce::File frameDir;
    int count = 0;
    juce::Point<float> mouse { 500.0f, 300.0f };
    Film (Stage& win, const juce::File& d, const juce::String& n, float s = 1.0f) : w (win), dir (d), name (n), scale (s)
    {
        frameDir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("triad-film-" + n.replaceCharacter (' ', '-'));
        frameDir.deleteRecursively();
        frameDir.createDirectory();
        put (mouse);
    }
    void put (juce::Point<float> p)
    {
        mouse = p;
        const auto screen = w.editor().localPointToGlobal (p.roundToInt());
        mockpointer::moveTo (screen.x, screen.y);
    }
    juce::Image capture()
    {
        auto im = w.shot (scale);
        juce::Graphics g (im);
        g.addTransform (juce::AffineTransform::scale (scale));
        // The pointer: an arrow, white with a dark edge.
        juce::Path arrow;
        const float x = mouse.x, y = mouse.y;
        arrow.startNewSubPath (x, y); arrow.lineTo (x, y + 17.0f); arrow.lineTo (x + 4.2f, y + 13.2f); arrow.lineTo (x + 7.0f, y + 19.5f);
        arrow.lineTo (x + 9.6f, y + 18.4f); arrow.lineTo (x + 6.8f, y + 12.2f); arrow.lineTo (x + 12.2f, y + 12.2f); arrow.closeSubPath();
        g.setColour (juce::Colours::white); g.fillPath (arrow);
        g.setColour (juce::Colours::black); g.strokePath (arrow, juce::PathStrokeType (1.1f));
        return im;
    }
    void frame (int n = 1)
    {
        for (int i = 0; i < n; ++i)
        {
            w.advance (1.0 / fps);
            pump (1000 / fps);
            auto im = capture();
            juce::FileOutputStream o (frameDir.getChildFile (juce::String::formatted ("f%04d.png", count++)));
            juce::PNGImageFormat().writeImageToStream (im, o);
        }
    }
    void glide (juce::Point<float> to, int frames)
    {
        const auto from = mouse;
        for (int i = 1; i <= frames; ++i)
        {
            const float t = (float) i / (float) frames, e = t * t * (3.0f - 2.0f * t);
            put (from + (to - from) * e);
            frame();
        }
    }
    void click (int holdFrames = 2) { mockpointer::button (true); frame (holdFrames); mockpointer::button (false); frame(); }
    void drag (juce::Point<float> to, int frames) { mockpointer::button (true); frame(); glide (to, frames); mockpointer::button (false); frame(); }
    void still (const juce::String& file) { const auto keep = scale; scale = 2.0f; const auto im = capture(); scale = keep; savePng (im, dir.getChildFile (file)); }
    void save()
    {
        const auto gif = dir.getChildFile (name + ".gif");
        gif.deleteFile();
        juce::ChildProcess ff;
        juce::StringArray args { "ffmpeg", "-loglevel", "error", "-y", "-framerate", juce::String (fps), "-i", frameDir.getChildFile ("f%04d.png").getFullPathName(),
                                 "-vf", "split[a][b];[a]palettegen=max_colors=256:stats_mode=full[p];[b][p]paletteuse=dither=sierra2_4a",
                                 gif.getFullPathName() };
        if (ff.start (args)) ff.waitForProcessToFinish (600000);
        std::cout << "  " << gif.getFullPathName() << "  " << count << " frames, " << gif.getSize() / 1024 << " KB" << std::endl;
        frameDir.deleteRecursively();
    }
};
}

struct timeTestsHead final : juce::AudioPlayHead   // a song playing at 120 BPM
{
    juce::int64 at = 0;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo q; q.setBpm (120.0); q.setIsPlaying (true); q.setTimeInSamples (at); q.setTimeInSeconds (at / 48000.0); q.setPpqPosition (at / 24000.0); q.setTimeSignature (TimeSignature { 4, 4 }); return q; }
};
int main (int argc, char** argv)
{
    if (argc < 3) { std::cout << "TriadMockups <outDir> <what: bands>" << std::endl; return 1; }
    juce::ScopedJuceInitialiser_GUI gui;
    // Sound Stitch's colours as STYLE.md gives them (first, second, together): the accent is "together", purple.
    stitch::setSoundColoursForTests (juce::Colour (0xffe4574e), juce::Colour (0xff5fb3d9), juce::Colour (0xffb466e0));
    const juce::File dir { juce::String (argv[1]) };
    const juce::String what (argv[2]);
    if (what == "list of knobs")   // every built-in effect: its knobs (name, default, what it is) and its modes
    {
        for (const auto& group : StitchFx::groups()) for (const auto& n : group.second) { auto f = triad::live::Face::make (n); std::cout << n << ": "; for (int i = 0; i < f->numKnobs(); ++i) std::cout << f->fixedName (i) << (f->knobUsed (i) ? "" : "-") << (f->knobToggle (i) ? "!" : "") << (f->knobTimed (i) ? "~" : "") << "=" << juce::String (f->defaultNormalised (i), 2) << " "; std::cout << "| main " << f->mainKnob() << " | modes " << f->modes().joinIntoString (", ") << " | spaces " << f->spaces().size() << " lanes " << f->lanes() << std::endl; }
        return 0;
    }
    if (what.startsWith ("81:") || what == "81") { mock81::films (juce::File (argv[1]), what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("80:") || what == "80") { mock80::films (juce::File (argv[1]), what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("79:") || what == "79") { mock79::films (juce::File (argv[1]), what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("78:") || what == "78") { mock78::films (juce::File (argv[1]), what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("77:") || what == "77") { mock77::films (juce::File (argv[1]), what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("76:") || what == "76") { mock76::films (juce::File (argv[1]), what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what == "76m") { mock76::menuStills (juce::File (argv[1])); return 0; }
    if (what == "76s") { mock76::stills (juce::File (argv[1])); return 0; }
    if (what.startsWith ("75:") || what == "75") { stitchMutate::films (juce::File (argv[1]), what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("74:") || what == "74") { mock74::gifs (juce::File (argv[1]), what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("73:") || what == "73") { mock73::gifs (juce::File (argv[1]), what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("72:") || what == "72") { mock72::gifs (juce::File (argv[1]), what.fromFirstOccurrenceOf (":", false, false)); return 0; }

    if (what.startsWith ("fx"))   // the windows of the built-in effects (fx: all; fx:Name or fx:Name:type)
    {
        const auto one = what.fromFirstOccurrenceOf (":", false, false).upToFirstOccurrenceOf (":", false, false), kind = what.fromFirstOccurrenceOf (":", false, false).fromFirstOccurrenceOf (":", false, false);
        int number = 0;
        for (const auto& group : StitchFx::groups())
            for (const auto& name : group.second)
            {
                ++number;
                if (one.isNotEmpty() && one != name) continue;
                StitchFx fx (name);
                if (kind.isNotEmpty()) fx.chooseMode (fx.face().modes().indexOf (kind));
                fx.setRateAndBufferSizeDetails (48000.0, 512); fx.prepareToPlay (48000.0, 512);
                std::unique_ptr<juce::AudioProcessorEditor> window (fx.createEditorIfNeeded());
                window->setTopLeftPosition (20, 20); window->addToDesktop (0); window->setVisible (true);
                juce::Random r (3); juce::MidiBuffer none; float z = 0;
                for (int k = 0; k < 75; ++k)
                {
                    for (int b = 0; b < 2; ++b)
                    {
                        juce::AudioBuffer<float> x (2, 512);
                        for (int i = 0; i < 512; ++i) { const int t = (k * 1024 + b * 512 + i) % 24000; z = 0.97f * z + 0.06f * (r.nextFloat() * 2 - 1); const float v = (z + 0.12f * std::sin ((float) (k * 1024 + b * 512 + i) * 0.0144f)) * std::exp (-(float) t / 9000.0f) * 1.6f; x.setSample (0, i, v); x.setSample (1, i, v); }
                        fx.processBlock (x, none);
                    }
                    juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
                }
                savePng (window->createComponentSnapshot (window->getLocalBounds(), true, 2.0f), dir.getChildFile (juce::String (number).paddedLeft ('0', 2) + " " + name.replace (" / ", " ") + (kind.isEmpty() ? juce::String() : " - " + kind) + ".png"));
                window.reset();
            }
    }
    if (what == "v25")   // 0.25.0's pages (Thomas's drawings of 25 Dec, 14:24 to 16:13), playing a full mix
    {
        juce::SharedResourcePointer<TriadSettings> settings; const auto was = triad::ui::currentTheme();
        settings->setPitchLabels (TriadSettings::PitchLabels::always); settings->setTimeStart ({ 11, 64, false });
        const auto drawersIn = [] (juce::Component& window)
        {
            std::vector<GenerateDrawer*> all; std::function<void (juce::Component&)> find = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { if (auto* d = dynamic_cast<GenerateDrawer*> (k)) all.push_back (d); find (*k); } }; find (window); return all;
        };
        {
            TriadProcessor p; p.prepareToPlay (48000.0, 800); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true);
            const std::vector<std::vector<juce::String>> names { { "Saturation", "Compressor" }, { "Distortion", "Reverb", "Filter" }, { "Chorus", "Delay" } };
            for (int b = 0; b < 3; ++b) for (int k = 0; k < (int) names[(size_t) b].size(); ++k) { if (k > 0) p.addSlot (b); p.loadEffect (b, k, StitchFx::makeDescription (names[(size_t) b][(size_t) k]), false); p.setSlotMix (b, k, 60.0f); }
            timeTestsHead head; p.setPlayHead (&head); juce::MidiBuffer midi; juce::AudioBuffer<float> x (2, 800); Mix mix;
            const auto run = [&] (int blocks) { for (int k = 0; k < blocks; ++k) { mix.fill (x); p.processBlock (x, midi); head.at += 800; juce::MessageManager::getInstance()->runDispatchLoopUntil (14); } };
            const auto shot = [&] (const juce::String& n) { savePng (e.createComponentSnapshot (e.getLocalBounds(), true, 2.0f), dir.getChildFile (n + ".png")); };
            run (214); shot ("1 Triad bands");
            p.addSlot (0); p.addSlot (0); while (p.getBandCount() < 5) p.addBand (-1.0f); run (30); shot ("1b Triad five bands");
            while (p.getBandCount() > 3) p.removeBand (p.getBandCount() - 1);
            const int lfo = p.linkEdgesToLfo (0, 1); if (lfo >= 0) { run (30); shot ("1c Triad with a moving edge"); }
            e.setTab (TriadEditor::Tab::lfo); e.getLfoPage().select (0, 0); p.setLfoShape (0, 0, { { 0.0f, 0.0f, 0.0f }, { 0.25f, 1.0f, 0.0f }, { 0.25f, 0.2f, 0.0f }, { 0.5f, 0.8f, 0.0f }, { 0.75f, 0.8f, 0.0f }, { 1.0f, 0.0f, 0.0f } }, false); e.getLfoPage().refresh(); e.getLfoPage().getEditor().reload();
            run (60); shot ("2 Triad LFO");
            for (auto* d : drawersIn (e)) if (d->getIcon() == GenerateDrawer::Icon::dice) d->setOpen (true, false);
            run (10); shot ("2b Triad LFO, Generate open");
            for (auto* d : drawersIn (e)) d->setOpen (false, false);
            {
                triad::ui::menusInsideWindow = true; e.toFront (true);
                juce::Button* gear = nullptr; std::function<void (juce::Component&)> find = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { if (auto* b = dynamic_cast<juce::Button*> (k); b != nullptr && stitch::hintOf (*b) == "Settings") gear = b; find (*k); } }; find (e);
                if (gear != nullptr) { gear->onClick(); juce::MessageManager::getInstance()->runDispatchLoopUntil (200); shot ("2c Triad settings"); }
                juce::PopupMenu::dismissAllActiveMenus(); triad::ui::menusInsideWindow = false;
            }
            p.setPlayHead (nullptr);
        }
        for (const bool spectrum : { false, true })
        {
            settings->setTimeBackdrop (spectrum ? TriadSettings::Backdrop::spectrum : TriadSettings::Backdrop::waveform);
            TriadTime t; t.setRateAndBufferSizeDetails (48000.0, 800); t.prepareToPlay (48000.0, 800);
            t.setShape (0, 0, { { 0.0f, 0.5f, 0.0f }, { 0.25f, 0.75f, 0.0f }, { 0.25f, 1.0f, 0.0f }, { 0.75f, 1.0f, 0.0f }, { 0.75f, 0.9375f, 0.0f }, { 1.0f, 0.9375f, 0.0f } }, false);
            std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true);
            ViewPanel* view = nullptr; std::function<void (juce::Component&)> find = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { if (auto* v = dynamic_cast<ViewPanel*> (k)) view = v; find (*k); } }; find (*w);
            if (view != nullptr) { view->choose (0, 0); view->choose (1, 3); }
            timeTestsHead head; t.setPlayHead (&head); juce::MidiBuffer midi; juce::AudioBuffer<float> x (2, 800); Mix mix;
            const auto run = [&] (int blocks) { for (int k = 0; k < blocks; ++k) { mix.fill (x); t.processBlock (x, midi); head.at += 800; juce::MessageManager::getInstance()->runDispatchLoopUntil (14); } };
            const auto shot = [&] (const juce::String& n) { savePng (w->createComponentSnapshot (w->getLocalBounds(), true, 2.0f), dir.getChildFile (n + ".png")); };
            run (214); shot (spectrum ? "4 Triad Time spectrum" : "3 Triad Time waveform");
            for (auto* d : drawersIn (*w)) if (d->getIcon() == (spectrum ? GenerateDrawer::Icon::mix : GenerateDrawer::Icon::dice)) d->setOpen (true, false);
            run (10); shot (spectrum ? "4b Triad Time, Time and Volume open" : "3b Triad Time, Generate open");
            t.setPlayHead (nullptr);
        }
        triad::ui::applyTheme (was, true);
    }
    if (what.startsWith ("26"))   // the mock-ups for v26 (26, or 26:stills)
    {
        using namespace mock26; const bool films = ! what.contains ("stills"); const auto part = what.fromFirstOccurrenceOf (":", false, false).replace ("stills", "").trim();
        juce::Image bands, after, lfo, matrix; P folder; { Window w; w.fakeNames = true; w.advance (1.0); pump (100); bands = w.shot (2.0f); w.e->setTab (TriadEditor::Tab::lfo); w.advance (1.0); pump (200); lfo = w.shot (2.0f); if (auto* f = findIn<juce::Button> (*w.e, [] (juce::Button& b) { return b.isShowing() && stitch::hintOf (b) == "Another folder"; })) folder = w.centre (*f);  w.e->setTab (TriadEditor::Tab::matrix); w.advance (0.5); pump (200); matrix = w.shot (2.0f); w.e->setTab (TriadEditor::Tab::bands); w.p.addSlot (1); pump (100); w.e->refreshNow(); w.advance (0.3); w.names(); if (auto* strip = w.e->getStrip (1)) if (strip->getNumRows() > 1) strip->getRow (1).update (slot ("Delay TAPE-201"), 2); w.fakeNames = false; after = w.shot (2.0f); }
        std::cout << "folder " << folder.x << " " << folder.y << std::endl;
        if (films && part.isNotEmpty()) mock26::films (dir, part, bands, after, lfo, matrix);
        if (part.isEmpty() || part.contains ("settings"))
        {
            Settings z; z.window = bands; for (int page = 0; page < 3; ++page) { z.page = page; z.tall = page == 1; still (dir, S (45 + page) + " Settings " + S (page == 0 ? "Bands" : page == 1 ? "Additional colors" : "More"), 1000, 700, [&] (G& g) { z.paint (g, 1.37); }); }
        }
        if (part.isEmpty() || part.contains ("search")) for (int k = 0; k < 3; ++k) for (const char* q : { "", "del" }) { Search z; z.window = bands; z.kind = k; z.typed = q; still (dir, S (48 + k) + " Search" + (*q ? " typed" : ""), 1000, 700, [&] (G& g) { z.paint (g); }); }
        if (part.isEmpty() || part.contains ("shapes")) for (int k = 0; k < 3; ++k) { Shapes z; z.window = lfo; z.kind = k; z.at = { 44, folder.y - 8 }; still (dir, S (51 + k) + " Shapes", 1000, 700, [&] (G& g) { z.paint (g); }); }
        if (part.isEmpty() || part.contains ("signs")) { still (dir, "1-24 Tabs", 1080, 660, [] (G& g) { tabSheet (g, -1); }); still (dir, "25-32 Routed", 1080, 880, [] (G& g) { routeSheet (g, 0.9); }); still (dir, "33-44 Logo", 1080, 830, [] (G& g) { logoSheet (g, -1); }); }
        if (films && part.contains ("signs")) { film (dir, "1-24 Tabs", 1080, 660, 10, [] (G& g, double t) { tabSheet (g, t < 0.8 ? -1 : t - 0.8); }); film (dir, "25-32 Routed", 1080, 880, 9, [] (G& g, double t) { routeSheet (g, t); }); film (dir, "33-44 Logo", 1080, 830, 9, [] (G& g, double t) { logoSheet (g, t); }); }
    }
    if (what.startsWith ("look26"))   // the real windows with a full mix, tall or short (look26:tall, look26:short): the same sound in both
    {
        juce::SharedResourcePointer<TriadSettings> settings; const bool shortOne = what.endsWith ("short"); triad::ui::shortSound() = shortOne; const auto wasSong = settings->getLfoBackdrop (false);
        TriadProcessor p; p.prepareToPlay (48000.0, 1600); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true);
        const std::vector<std::vector<juce::String>> names { { "Saturation", "Compressor" }, { "Distortion", "Reverb", "Filter" }, { "Chorus", "Delay" } };
        for (int b = 0; b < 3; ++b) for (int k = 0; k < (int) names[(size_t) b].size(); ++k) { if (k > 0) p.addSlot (b); p.loadEffect (b, k, StitchFx::makeDescription (names[(size_t) b][(size_t) k]), false); p.setSlotMix (b, k, 40.0f); }
        timeTestsHead head; p.setPlayHead (&head); juce::MidiBuffer midi; juce::AudioBuffer<float> x (2, 1600); Mix mix; const auto go = [&] (int n) { for (int k = 0; k < n; ++k) { mix.fill (x); p.processBlock (x, midi); head.at += 1600; juce::MessageManager::getInstance()->runDispatchLoopUntil (33); } };
        p.setLfoShape (1, 0, { { 0.0f, 0.0f, 0.0f }, { 0.25f, 1.0f, 0.0f }, { 0.25f, 0.2f, 0.0f }, { 0.5f, 0.8f, 0.0f }, { 0.75f, 0.8f, 0.0f }, { 1.0f, 0.0f, 0.0f } }, false);
        const auto film = [&] (const juce::String& n, juce::Rectangle<int> part, int frames)
        {
            const int w = part.getWidth() * 3 / 2 / 2 * 2, h = part.getHeight() * 3 / 2 / 2 * 2; auto* pipe = popen (("ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s " + juce::String (w) + "x" + juce::String (h) + " -r 30 -i - -c:v libx264 -preset medium -crf 15 -pix_fmt yuv420p \"" + dir.getChildFile (n + ".mp4").getFullPathName() + "\"").toRawUTF8(), "w"); std::vector<unsigned char> row ((size_t) w * 3);
            for (int i = 0; i < frames; ++i) { go (1); const auto im = e.createComponentSnapshot (part, true, 1.5f).convertedToFormat (juce::Image::RGB); const juce::Image::BitmapData d (im, juce::Image::BitmapData::readOnly); for (int j = 0; j < h; ++j) { for (int k = 0; k < w; ++k) { const auto c = d.getPixelColour (juce::jmin (k, d.width - 1), juce::jmin (j, d.height - 1)); row[(size_t) k * 3] = c.getRed(); row[(size_t) k * 3 + 1] = c.getGreen(); row[(size_t) k * 3 + 2] = c.getBlue(); } fwrite (row.data(), 1, row.size(), pipe); } if (i == frames / 2) savePng (e.createComponentSnapshot (e.getLocalBounds(), true, 2.0f), dir.getChildFile (n + ".png")); }
            pclose (pipe);
        };
        const juce::String kind (shortOne ? "short" : "tall"); go (90); film ("bands " + kind, { 20, 62, 960, 350 }, 150);
        settings->setLfoBackdrop (false, TriadSettings::Backdrop::spectrum); e.setTab (TriadEditor::Tab::lfo); e.getLfoPage().select (1, 0); go (60); film ("lfo " + kind, { 20, 100, 960, 350 }, 120);
        settings->setLfoBackdrop (false, TriadSettings::Backdrop::waveform); go (100); film ("wave " + kind, { 20, 100, 960, 350 }, 120); settings->setLfoBackdrop (false, wasSong); p.setPlayHead (nullptr); triad::ui::shortSound() = false;
    }
    if (what == "picks")   // the picks of 26 December: hints, typed values, undo and redo, Prev and Next, the preset menu
    {
        const auto look = [] (juce::Component& window, juce::Component* on) { std::function<stitch::Hints* (juce::Component&)> find = [&] (juce::Component& c) -> stitch::Hints* { for (auto* k : c.getChildren()) { if (auto* h = dynamic_cast<stitch::Hints*> (k)) return h; if (auto* h = find (*k)) return h; } return nullptr; }; auto* h = find (window); if (on != nullptr && (on->getWidth() > 300 || on->getHeight() > 96)) { { const auto at = on->localPointToGlobal (on->getLocalBounds().getCentre()); mockpointer::moveTo (at.x, at.y); } juce::MessageManager::getInstance()->runDispatchLoopUntil (120); } for (int i = 0; i < 12; ++i) h->look (nullptr, 0.1); if (on != nullptr) for (int i = 0; i < 25; ++i) h->look (on, 0.1); };
        const auto shot = [&] (juce::Component& w, const juce::String& n) { savePng (w.createComponentSnapshot (w.getLocalBounds(), true, 2.0f), dir.getChildFile (n + ".png")); };
        const auto wait = [] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); };
        const auto byHint = [] (juce::Component& w, const juce::String& start) { return findIn<juce::Component> (w, [&] (juce::Component& c) { return c.isShowing() && stitch::hintOf (c).startsWith (start); }); };
        const auto root = TriadSettings::presetFolder(); juce::Array<juce::File> made;
        {
            const std::vector<std::pair<const char*, std::vector<std::pair<const char*, std::vector<const char*>>>>> folders { { "Bass", { { "Deep and dirty", { "Distortion", "Compressor" } }, { "Wobble", { "Filter", "Saturation" } }, { "Slow growl", { "Distortion", "Filter", "Chorus" } } } }, { "Drums", { { "Hard hats", { "Clipper" } }, { "Room kit", { "Reverb", "Compressor" } } } }, { "", { { "Vocal wide", { "Chorus", "Delay", "Reverb" } } } } };
            for (const auto& f : folders) { const auto folder = f.first[0] == 0 ? root : root.getChildFile (f.first); folder.createDirectory(); for (const auto& q : f.second) { TriadProcessor p; p.prepareToPlay (48000.0, 512); int k = 0; for (auto* fx : q.second) { p.loadEffect (0, k, StitchFx::makeDescription (fx), false); ++k; } const auto file = folder.getChildFile (juce::String (q.first) + ".triadpreset"); p.createPresetXml()->writeTo (file); made.add (file); } }
        }
        {
            TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true);
            p.loadEffect (0, 0, StitchFx::makeDescription ("Distortion"), false); p.loadEffect (1, 0, StitchFx::makeDescription ("Reverb"), false); p.linkEdgesToLfo (0, 1); wait (80); e.refreshNow();
            look (e, &e.getUndoButton()); shot (e, "1 undo"); look (e, byHint (e, "Which LFO, ")); 
            for (const char* h : { "How much of it you hear", "Drag to move the split", "Open its window", "Hear only this band", "How loud this band", "Effects before", "The delay it adds", "Another band" }) { if (auto* c = byHint (e, h)) { look (e, c); shot (e, "1 hint " + juce::String (h)); } else std::cout << "not found: " << h << std::endl; }
            look (e, nullptr); auto* d = findIn<CrossoverDisplay> (e, [] (CrossoverDisplay&) { return true; }); d->typeFrequency (0); shot (e, "2 typing a frequency"); d->getTypingBox()->onEscapeKey(); d->typeSlope (1); shot (e, "2 typing a slope"); d->getTypingBox()->onEscapeKey();
            if (auto* k = findIn<triad::stitch::ValueSlider> (e, [] (triad::stitch::ValueSlider& c) { return c.isShowing(); })) { k->startTyping(); shot (e, "2 typing an effect's share"); k->typingBox()->onEscapeKey(); }
            if (auto* l = dynamic_cast<juce::Label*> (byHint (e, "Type where it ends"))) { l->showEditor(); wait (40); shot (e, "2 typing a band's end"); l->hideEditor (true); }
            if (auto* k = dynamic_cast<juce::Slider*> (byHint (e, "How loud this band"))) { const auto now = juce::Time::getCurrentTime(); const auto at = k->getLocalBounds().getCentre().toFloat(); k->mouseDown ({ juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys (juce::ModifierKeys::rightButtonModifier), 1, 0, 0, 0, 0, k, k, now, at, now, 1, false }); wait (40); shot (e, "2 typing a volume"); e.grabKeyboardFocus(); wait (40); }
            e.loadPreset (root.getChildFile ("Bass").getChildFile ("Wobble.triadpreset")); wait (60); e.refreshNow(); stitch::openPresetMenu (e.getPresetMenu(), e.presetFolders(), "Wobble"); wait (900); shot (e, "3 preset menu"); stitch::closePresetMenu (e.getPresetMenu()); wait (500);
            if (auto* save = dynamic_cast<juce::Button*> (byHint (e, "Save preset"))) { save->onClick(); wait (60); shot (e, "3 saving a preset"); }
        }
        {
            TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); p.linkEdgesToLfo (0, 1); e.setTab (TriadEditor::Tab::lfo); wait (100); e.refreshNow();
            for (const char* h : { "How long, ", "Twice in", "Which band", "Double-click", "The page after", "Use this shape", "Another folder" }) { if (auto* c = byHint (e, h)) { look (e, c); shot (e, "4 LFO " + juce::String (h).trim().removeCharacters (",")); } else std::cout << "not found: " << h << std::endl; }
            look (e, nullptr); auto* shapes = findIn<ShapePanel> (e, [] (ShapePanel&) { return true; }); shapes->typeLength(); shot (e, "4 typing a length"); shapes->getTypingBox()->onEscapeKey();
            if (auto* l = dynamic_cast<juce::Label*> (byHint (e, "Click to type a page"))) { l->showEditor(); wait (40); shot (e, "4 typing a page"); l->hideEditor (true); } else std::cout << "no page label" << std::endl;
            for (auto icon : { GenerateDrawer::Icon::dice })
                if (auto* x = findIn<GenerateDrawer> (e, [&] (GenerateDrawer& g) { return g.getIcon() == icon; }))
                {
                    x->setOpen (true, false); wait (80); const bool dice = icon == GenerateDrawer::Icon::dice; look (e, byHint (*x, dice ? "Curves and" : "What starts")); shot (e, dice ? "5 Generate" : "5 Routing"); look (e, nullptr);
                    if (auto* k = findIn<triad::stitch::ValueSlider> (*x, [] (triad::stitch::ValueSlider& c) { return c.isShowing(); })) { k->startTyping(); shot (e, dice ? "5 Generate, typing" : "5 Routing, typing"); k->typingBox()->onEscapeKey(); } x->setOpen (false, false);
                }
            e.setTab (TriadEditor::Tab::matrix); wait (100); look (e, byHint (e, "How far")); shot (e, "6 Matrix"); e.setTab (TriadEditor::Tab::bands); e.openPluginSearch (0, 0); wait (60); shot (e, "7 search"); e.getPluginSearch().close(); e.openSettings(); wait (80); shot (e, "7 colours"); e.getSettingsPanel().close();
        }
        {
            TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); wait (100);
            for (const char* h : { "How far back", "Which of 12", "How long, " }) { look (*w, byHint (*w, h)); shot (*w, "8 Time " + juce::String (h).trim().removeCharacters (",")); }
            TriadSplit s; std::unique_ptr<juce::AudioProcessorEditor> sw (s.createEditorIfNeeded()); sw->setTopLeftPosition (0, 0); sw->addToDesktop (0); sw->setVisible (true); wait (100); look (*sw, byHint (*sw, "Share its")); shot (*sw, "9 Split");
            for (const char* n : { "Distortion", "EQ" }) { StitchFx fx (n); fx.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> f (fx.createEditorIfNeeded()); f->setTopLeftPosition (0, 0); f->addToDesktop (0); f->setVisible (true); wait (100); if (auto* k = byHint (*f, "Drag, right")) { look (*f, k); shot (*f, "9 " + juce::String (n) + " knob"); } look (*f, byHint (*f, "Another type") != nullptr ? byHint (*f, "Another type") : byHint (*f, "What this")); shot (*f, "9 " + juce::String (n)); fx.editorBeingDeleted (f.get()); }
        }
        for (const auto& f : made) f.deleteFile();
    }
    if (what.startsWith ("43"))   // the real panels: the faders drive there
    {
        using triad::stitch::Motor; triad::stitch::enabled() = true; triad::stitch::applyPalette(); const auto look = triad::ui::currentLook(); triad::ui::applyLook (triad::ui::lookPreset ("Triad"), false); double t = 0.0; Motor::clockForFilms = [&t] { return 50.0 + t; }; const auto wait = [] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); };
        TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); e.setTab (TriadEditor::Tab::lfo); wait (100); auto* d = findIn<GenerateDrawer> (e, [] (GenerateDrawer& g) { return g.getIcon() == GenerateDrawer::Icon::dice; }); d->setOpen (true, false); auto* dice = findIn<GeneratorPanel> (*d, [] (GeneratorPanel&) { return true; }); dice->setStyle (1.0f, 0.0f, 0.2f);
        TriadTime tt; std::unique_ptr<juce::AudioProcessorEditor> w (tt.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); auto* set = findIn<SettingsPanel> (*w, [] (SettingsPanel&) { return true; }); const triad::ui::LookScope alone (triad::ui::LookOwner::time); set->open (SettingsPanel::colours); t = -5.0; wait (100); t = 0.0; wait (100);
        struct Step { double at; int what; juce::String id; }; const std::vector<Step> steps { { 0.6, 0, "Only curves" }, { 1.8, 0, "Corners into curves" }, { 3.0, 0, "Only corners" }, { 4.4, 1, "preset:Neon" }, { 5.6, 1, "preset:Ember" }, { 6.8, 1, "random" }, { 8.0, 1, "same" } };
        const float s1 = 1.55f, s2 = 0.86f; const auto hex = set->spot ("hex"); const juce::Rectangle<int> strip { (set->getWidth() - 850) / 2, juce::roundToInt (hex.getY()) - 6, 850, 110 }; const juce::Point<float> o1 ((760.0f - (float) d->getWidth() * s1) * 0.5f, 10.0f), o2 ((760.0f - 850.0f * s2) * 0.5f, 30.0f + (float) d->getHeight() * s1);
        std::vector<juce::Point<float>> places; for (const auto& s : steps) if (s.what == 0) { auto* b = findIn<juce::Button> (*dice, [&] (juce::Button& c) { return stitch::hintOf (c) == s.id; }); places.push_back (d->getLocalArea (b, b->getLocalBounds()).toFloat().getCentre() * s1 + o1 + juce::Point<float> (4, 4)); } else places.push_back ((set->spot (s.id).getCentre() - strip.getPosition().toFloat()) * s2 + o2 + juce::Point<float> (4, 4));
        std::vector<bool> done (steps.size(), false);
        mock27::gif (dir, "Flying faders", 760, juce::roundToInt (o2.y + 110.0f * s2 + 14.0f), [&] (juce::Graphics& g, double u)
        {
            t = u * 9.6; for (size_t i = 0; i < steps.size(); ++i) if (! done[i] && t >= steps[i].at) { done[i] = true; if (steps[i].what == 0) findIn<juce::Button> (*dice, [&] (juce::Button& c) { return stitch::hintOf (c) == steps[i].id; })->onClick(); else set->press (steps[i].id); } wait (24);
            const auto a = d->createComponentSnapshot (d->getLocalBounds(), true, s1), b = set->createComponentSnapshot (strip, true, s2); g.setOpacity (1.0f); g.drawImageAt (a, juce::roundToInt (o1.x), juce::roundToInt (o1.y)); g.drawImageAt (b, juce::roundToInt (o2.x), juce::roundToInt (o2.y));
            size_t k = 0; while (k + 1 < steps.size() && t > steps[k].at + 0.35) ++k; const auto from = k == 0 ? places[0].translated (120, 60) : places[k - 1]; const float v = (float) juce::jlimit (0.0, 1.0, (t - (steps[k].at - 0.5)) / 0.4), m = v * v * (3 - 2 * v); const auto at = from + (places[k] - from) * m;
            juce::Path arrow; arrow.startNewSubPath (at.x, at.y); for (auto q : { juce::Point<float> (0, 17), { 4.2f, 13.2f }, { 7, 19.5f }, { 9.6f, 18.4f }, { 6.8f, 12.2f }, { 12.2f, 12.2f } }) arrow.lineTo (at + q); arrow.closeSubPath(); g.setColour (juce::Colours::white); g.fillPath (arrow); g.setColour (juce::Colours::black); g.strokePath (arrow, juce::PathStrokeType (1.1f));
        }, 1.0f, 25, 9.6);
        Motor::clockForFilms = nullptr; triad::ui::applyLook (look, false);
    }
    if (what.startsWith ("43"))   // 27 December, 18:42: the bar over selected points with the icons of the row under the grid, in four sizes; and the bands' colours everywhere
    {
        const auto wait = [] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }; const auto part = what.fromFirstOccurrenceOf (":", false, false);
        const auto shot = [&] (juce::Component& c, const juce::String& n) { savePng (c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f), dir.getChildFile (n + ".png")); };
        TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); wait (100); e.refreshNow();
        if (part.contains ("bar"))
        {
            const triad::mod::Shape z { { 0, .78f, 0 }, { .25f, 0, 0 }, { .25f, .5f, 0 }, { .375f, .82f, 0 }, { .4375f, .30f, 0 }, { .5f, .62f, 0 }, { .625f, .18f, 0 }, { 1, .70f, 0 } };
            e.setTab (TriadEditor::Tab::lfo); p.setLfoOn (0, 0, true); wait (80); e.refreshNow(); auto& grid = e.getLfoPage().getEditor(); grid.apply ([z] (const triad::mod::Shape&) { return z; }); const auto r = grid.plot(); const auto now = juce::Time::getCurrentTime();
            const auto mouse = [&] (juce::Point<float> a, juce::Point<float> b, bool drag, bool rightButton = false) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), b, rightButton ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, &grid, &grid, now, a, now, 1, drag); };
            const juce::Point<float> a (r.getX() + .31f * r.getWidth(), r.getY() + 2), b (r.getX() + .55f * r.getWidth(), r.getBottom() - 2); int n = 541;
            for (float size : { 0.8f, 1.0f, 1.25f, 1.55f }) { grid.getSigns().size = size; grid.mouseDown (mouse (a, a, false)); grid.mouseDrag (mouse (a, b, true)); grid.mouseUp (mouse (a, b, true)); grid.getSigns().settle(); wait (30); shot (e, juce::String (n++)); }
            grid.getSigns().size = 0.8f; grid.mouseDown (mouse (a, a, false)); grid.mouseUp (mouse (a, a, false)); const juce::Point<float> c (r.getX() + .5f * r.getWidth(), r.getCentreY()); grid.mouseDown (mouse (c, c, false, true)); grid.mouseUp (mouse (c, c, false, true)); grid.getSigns().settle(); wait (30); shot (e, "Right-click");
        }
        if (part.contains ("time"))   // Triad Time: the bar, and its colours changed while the button of the mouse is held (as a preset in the settings is)
        {
            using namespace triad::ui; juce::SharedResourcePointer<TriadSettings> settings; const triad::mod::Shape z { { 0, 0, 0 }, { .25f, .5f, 0 }, { .25f, .25f, 0 }, { .375f, .375f, 0 }, { .4375f, .10f, 0 }, { .5f, .5f, 0 }, { .625f, .625f, 0 }, { 1, 1, 0 } };
            TriadTime t; t.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); juce::Component holder; holder.setSize (w->getWidth(), w->getHeight()); holder.addAndMakeVisible (*w); holder.setTopLeftPosition (0, 0); holder.addToDesktop (0); holder.setVisible (true); wait (200); std::vector<ShapeEditor*> grids; std::function<void (juce::Component&)> find = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { if (auto* q = dynamic_cast<ShapeEditor*> (k)) grids.push_back (q); find (*k); } }; find (*w); auto& grid = *grids.front();
            const auto now = juce::Time::getCurrentTime(); const auto mouse = [&] (juce::Point<float> a, juce::Point<float> b, bool drag) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), b, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, &grid, &grid, now, a, now, 1, drag); };
            const auto pick = [&] { const auto r = grid.plot(); const juce::Point<float> a (r.getX() + .31f * r.getWidth(), r.getY() + 2), b (r.getX() + .55f * r.getWidth(), r.getBottom() - 2); grid.mouseDown (mouse (a, a, false)); grid.mouseDrag (mouse (a, b, true)); grid.mouseUp (mouse (a, b, true)); grid.getSigns().settle(); wait (60); };
            grid.apply ([z] (const triad::mod::Shape&) { return z; }); pick(); shot (holder, "Time bar"); auto* volume = findIn<juce::TextButton> (*w, [] (juce::TextButton& b) { return b.getButtonText().equalsIgnoreCase ("volume"); }); if (volume != nullptr) { volume->onClick(); wait (100); grid.apply ([z] (const triad::mod::Shape&) { return z; }); pick(); } shot (holder, "Volume bar");
            const auto held = juce::ModifierKeys::currentModifiers; juce::ModifierKeys::currentModifiers = held.withFlags (juce::ModifierKeys::leftButtonModifier); { const LookScope scope (LookOwner::time); applyLook (lookPreset ("Neon"), false); } wait (60); juce::ModifierKeys::currentModifiers = held; wait (300); shot (holder, "Volume Neon"); auto* time = findIn<juce::TextButton> (*w, [] (juce::TextButton& b) { return b.getButtonText().equalsIgnoreCase ("time"); }); if (time != nullptr) { time->onClick(); wait (200); } shot (holder, "Time Neon");
        }
        if (part.contains ("colours"))
        {
            using namespace triad::ui; e.setTab (TriadEditor::Tab::bands); p.loadEffect (0, 0, StitchFx::makeDescription ("Saturation"), false); p.loadEffect (1, 0, StitchFx::makeDescription ("Reverb"), false); p.loadEffect (2, 0, StitchFx::makeDescription ("Chorus"), false); wait (1500); e.refreshNow(); shot (e, "Colors before");
            auto l = lookPreset ("Neon"); l.bands[0] = juce::Colour (0xffd8504c); l.bands[1] = juce::Colour (0xff7cc4ec); l.bands[2] = juce::Colour (0xff9a48c0); l.name = "Custom"; applyLook (l, false); wait (300); shot (e, "Colors after"); e.setTab (TriadEditor::Tab::lfo); wait (200); shot (e, "Colors LFO"); e.setTab (TriadEditor::Tab::matrix); wait (200); shot (e, "Colors Matrix"); applyLook (standardLook(), false);
        }
    }
    if (what.startsWith ("44"))   // 27 December, 20:30: the preset menu with its sections
    {
        const auto wait = [] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }; TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); wait (100);
        const auto shot = [&] (const juce::String& n) { savePng (e.createComponentSnapshot (e.getLocalBounds(), true, 2.0f), dir.getChildFile (n + ".png")); };
        for (const char* name : { "Chrome Edge", "Swamp Talker", "Rewind Room" }) { e.loadFactoryPreset (triad::factoryPresets::find (name)); wait (200); e.refreshNow(); stitch::openPresetMenu (e.getPresetMenu(), e.presetFolders(), name); wait (1500); shot (juce::String ("Menu ") + name); stitch::closePresetMenu (e.getPresetMenu()); wait (500); }
        stitch::openPresetMenu (e.getPresetMenu(), e.presetFolders(), {}); wait (900); stitch::siftPresetMenu (e.getPresetMenu(), { "Chorus", "Reverb" }, {}); wait (900); shot ("Menu Chorus and Reverb"); stitch::siftPresetMenu (e.getPresetMenu(), {}, "room"); wait (900); shot ("Menu typed");
    }
    if (what.startsWith ("53")) { film27::make (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("52")) { real27::menus (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what == "logo") { mocklogo::run (dir); return 0; }
    if (what.startsWith ("69")) { mock69::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("70")) { mock70::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("71:") || what == "71") { mock71::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("68")) { mock68::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("67")) { mock67::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("66")) { mock66::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("65")) { mock65::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("64")) { mock64::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("63")) { mock63::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("62")) { mock62::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("61")) { mock61::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("60")) { mock60::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("59")) { mock59::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("58")) { mock58::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("57")) { mock57::films (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("56")) { mock56::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("55")) { mock55::gifs (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("54")) { mock54::make (dir, what.fromFirstOccurrenceOf (":", false, false)); return 0; }
    if (what.startsWith ("51dice"))   // the dice's drawer, black: in the LFO tab and in Triad Time
    {
        triad::stitch::enabled() = true; triad::stitch::applyPalette(); const auto wait = [] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }; TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); p.loadEffect (0, 0, StitchFx::makeDescription ("Filter"), false); wait (300); e.setTab (TriadEditor::Tab::lfo); e.getLfoPage().select (0, 0); wait (200); { triad::mod::Shape s { { 0, .9f, -2 }, { .25f, 0, 0 }, { .25f, .5f, 0 }, { .5f, .9f, 0 }, { .5f, .15f, 1.5f }, { .8f, .75f, 0 }, { 1, .35f, 0 } }; p.setLfoShape (0, 0, s, false); } wait (200); e.refreshNow();
        TriadTime t; t.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); wait (200); const char* const names[] { "Melts into the page", "A plain black card", "With a fine line", "Framed" };
        for (int i = 0; i < 4; ++i)
        {
            GenerateDrawer::style = i; juce::Image parts[2]; int k = 0; for (juce::Component* c : { static_cast<juce::Component*> (&e), static_cast<juce::Component*> (w.get()) }) { auto* x = findIn<GenerateDrawer> (*c, [] (GenerateDrawer& g) { return g.getIcon() == GenerateDrawer::Icon::dice; }); if (x == nullptr) { std::cout << "no dice" << std::endl; continue; } x->setOpen (true, false); wait (100); const auto im = c->createComponentSnapshot (c->getLocalBounds(), true, 2.0f); const auto at = c->getLocalArea (x, x->getLocalBounds()).toFloat(); juce::Rectangle<int> cut ((int) (2 * at.getRight()) - 900 + 40, (int) (2 * at.getBottom()) - 900, 900, 860); parts[k++] = im.getClippedImage (cut.constrainedWithin (im.getBounds())); x->setOpen (false, false); }
            juce::Image out (juce::Image::RGB, 1830, 1000, true); { juce::Graphics g (out); g.fillAll (juce::Colours::black); g.setColour (juce::Colours::white); g.setFont (stitch::body (32.0f, true)); g.drawText (juce::String (698 + i) + "  " + names[i], 30, 14, 900, 50, juce::Justification::centredLeft, false); g.setFont (stitch::light (30.0f)); g.setColour (stitch::menuLit (stitch::accent())); g.drawText ("LFO tab", 30, 70, 400, 50, juce::Justification::centredLeft, false); g.drawText ("Triad Time", 960, 70, 400, 50, juce::Justification::centredLeft, false); g.drawImageAt (parts[0], 0, 130); g.drawImageAt (parts[1], 930, 130); } savePng (out, dir.getChildFile (juce::String (698 + i) + " Dice " + names[i] + ".png"));
        }
        GenerateDrawer::style = 2; return 0;
    }
    if (what.startsWith ("51time"))
    {
        triad::stitch::enabled() = true; triad::stitch::applyPalette(); const auto wait = [] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }; const triad::mod::Shape z { { 0, 0, 0 }, { .3125f, .25f, 0 }, { .3125f, .625f, 0 }, { .625f, .25f, 0 }, { .625f, .5f, 0 }, { .75f, .125f, 0 }, { .75f, .75f, 0 }, { 1, .5f, 0 } };
        TriadTime t; t.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); wait (200); std::vector<ShapeEditor*> grids; std::function<void (juce::Component&)> find = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { if (auto* q = dynamic_cast<ShapeEditor*> (k)) grids.push_back (q); find (*k); } }; find (*w); grids.front()->apply ([z] (const triad::mod::Shape&) { return z; }); wait (300);
        mock51::timeMenu (dir, w->createComponentSnapshot (w->getLocalBounds(), true, 2.0f), triad::ui::currentLook().time, { (float) w->getWidth() * .40f, (float) w->getHeight() * .30f }); return 0;
    }
    if (what.startsWith ("51fx")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock51::clippers (dir, what.contains ("check")); return 0; }
    if (what.startsWith ("49fx")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock49::pictures (dir, what.contains ("check")); return 0; }
    if (what.startsWith ("48:modes")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock48::make (dir, what.fromFirstOccurrenceOf ("only=", false, false)); }
    if (what.startsWith ("46") || what.startsWith ("47") || what.startsWith ("48:menus") || what.startsWith ("49"))   // 28 December, 03:02: the second round of menus
    {
        const auto wait = [] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }; TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); wait (100);
        triad::ui::applyLook (triad::ui::standardLook(), false);
        int slot = 0; for (const char* f : { "Filter", "Distortion", "Delay" }) { while (p.getSlotCount (1) <= slot) p.addSlot (1); p.loadEffect (1, slot++, StitchFx::makeDescription (f), false); } wait (600); for (const auto& q : p.getEffectParameters (1, 0)) if (q.second.contains ("Cutoff")) { p.setLfoOn (1, 0, true); p.addRoute (1, 0, q.first); break; }
        e.setTab (TriadEditor::Tab::lfo); e.getLfoPage().select (1, 0); wait (200); { triad::mod::Shape s; for (const auto& q : { std::array<float, 3> { 0, .95f, -2 }, { .25f, 0, 0 }, { .25f, .5f, 0 }, { .5f, .9f, 0 }, { .5f, .15f, 1.5f }, { .8f, .75f, 0 }, { 1, .35f, 0 } }) s.push_back ({ q[0], q[1], q[2] }); p.setLfoShape (1, 0, s, false); } wait (300); e.refreshNow();
        mock46::Look k; k.page = e.createComponentSnapshot (e.getLocalBounds(), true, 2.0f); k.band = triad::ui::bandColour (1); k.parts = mock45::parts (p, 1); if (auto* f = dynamic_cast<StitchFx*> (p.getHostedEffect (1, 1))) { std::unique_ptr<juce::AudioProcessorEditor> w (f->createEditorIfNeeded()); w->addToDesktop (0); w->setVisible (true); wait (700); k.effect = w->createComponentSnapshot (w->getLocalBounds(), true, 2.0f); std::cout << "effect " << w->getWidth() << " x " << w->getHeight() << std::endl; f->editorBeingDeleted (w.get()); w.reset(); }
        if (what.startsWith ("49:light")) mock51::lightOrNot (dir, k); else if (what.startsWith ("49:last")) mock51::lastLearn (dir, k, what.contains ("check")); else if (what.startsWith ("49:again")) mock50::learnAgain (dir, k, what.contains ("check"), what.fromFirstOccurrenceOf ("only=", false, false)); else if (what.startsWith ("49:learn")) mock49::learnAll (dir, k, what); else if (what.startsWith ("47") || what.startsWith ("48") || what.startsWith ("49")) { e.setTab (TriadEditor::Tab::bands); wait (300); e.refreshNow(); const auto bands = e.createComponentSnapshot (e.getLocalBounds(), true, 2.0f); if (what.startsWith ("49")) { mock49::side() = [] (juce::Graphics& g2, double t2) { mock50::film50 (g2, mock50::ways50()[0], t2); }; mock49::restAll (dir, k, bands, what.contains ("check")); } else if (what.startsWith ("48")) mock48::menus (dir, k, bands); else mock47::make (dir, k, bands, what.fromFirstOccurrenceOf (":", false, false)); } else
        mock46::make (dir, k, what.fromFirstOccurrenceOf (":", false, false));
    }
    if (what.startsWith ("45"))   // 27 December, 22:05: the drop-down menus that are left
    {
        const auto wait = [] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }; TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); wait (100);
        triad::ui::applyLook (triad::ui::standardLook(), false);
        int slot = 0; for (const char* f : { "Filter", "Distortion", "Delay" }) { while (p.getSlotCount (1) <= slot) p.addSlot (1); p.loadEffect (1, slot++, StitchFx::makeDescription (f), false); } wait (600); for (const auto& q : p.getEffectParameters (1, 0)) if (q.second.contains ("Cutoff")) { p.setLfoOn (1, 0, true); p.addRoute (1, 0, q.first); break; }
        e.setTab (TriadEditor::Tab::lfo); e.getLfoPage().select (1, 0); wait (200); e.refreshNow(); mock45::make (dir, e.createComponentSnapshot (e.getLocalBounds(), true, 2.0f), p, 1, triad::ui::bandColour (1));
    }
    if (what.startsWith ("42")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock42::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    if (what.startsWith ("41")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock41::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    if (what.startsWith ("40")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock40::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    if (what.startsWith ("39")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock39::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    if (what.startsWith ("38")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock38::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    if (what.startsWith ("37")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock37::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    if (what.startsWith ("36")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock36::make (dir); }
    if (what.startsWith ("35")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock35::make (dir, juce::File ("/home/claude/work/r27"), juce::File ("/home/claude/work/r28")); }
    if (what.startsWith ("34")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock34::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    if (what.startsWith ("33")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock33::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    if (what.startsWith ("32")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock32::make (dir, juce::File ("/home/claude/work/r27"), juce::File ("/home/claude/work/r28")); }
    if (what.startsWith ("31")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock31::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    if (what.startsWith ("30")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock30::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    if (what.startsWith ("29")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock29::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    if (what.startsWith ("28")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock28::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    if (what.startsWith ("27")) { triad::stitch::enabled() = true; triad::stitch::applyPalette(); mock27::make (dir, what.fromFirstOccurrenceOf (":", false, false)); }
    const auto fakePlugins = [] (const std::vector<EffectEntry>& base) { auto many = std::make_shared<std::vector<EffectEntry>> (base); static const char* const all[][3] { { "Pro-Q 3", "FabFilter", "Fx|EQ" }, { "Pro-L 2", "FabFilter", "Fx|Dynamics" }, { "Pro-R 2", "FabFilter", "Fx|Reverb" }, { "Pro-C 2", "FabFilter", "Fx|Dynamics" }, { "Timeless 3", "FabFilter", "Fx|Delay" }, { "Saturn 2", "FabFilter", "Fx|Distortion" }, { "EchoBoy", "Soundtoys", "Fx|Delay" }, { "Crystallizer", "Soundtoys", "Fx|Delay" }, { "Decapitator", "Soundtoys", "Fx|Distortion" }, { "Little AlterBoy", "Soundtoys", "Fx" }, { "Valhalla Room", "Valhalla DSP", "Fx|Reverb" }, { "ValhallaDelay", "Valhalla DSP", "Fx|Delay" }, { "Valhalla VintageVerb", "Valhalla DSP", "Fx|Reverb" }, { "RC-20 Retro Color", "XLN Audio", "Fx|Distortion" }, { "Portal", "Output", "Fx|Modulation" }, { "Movement", "Output", "Fx|Modulation" }, { "Replika XT", "Native Instruments", "Fx|Delay" }, { "Raum", "Native Instruments", "Fx|Reverb" }, { "Guitar Rig 7", "Native Instruments", "Fx" }, { "OTT", "Xfer Records", "Fx|Dynamics" }, { "Soothe2", "oeksound", "Fx|EQ" }, { "Gullfoss", "Soundtheory", "Fx|EQ" }, { "Ozone 11 Imager", "iZotope", "Fx|Spatial" }, { "Trash", "iZotope", "Fx|Distortion" }, { "H-Delay", "Waves", "Fx|Delay" }, { "CLA-2A", "Waves", "Fx|Dynamics" }, { "ShaperBox 3", "Cableguys", "Fx" }, { "Gross Beat", "Image-Line", "Fx" }, { "Fruity Delay 3", "Image-Line", "Fx|Delay" }, { "Echorus", "Minimal Audio", "Fx|Delay" }, { "UAD Studer A800", "Universal Audio", "Fx|Distortion" } };
                for (const auto& q : all) for (const char* fmt : { "VST3", "AU" }) { EffectEntry x; x.name = q[0]; x.manufacturer = q[1]; x.format = fmt; x.description.category = q[2]; x.verified = true; if (fmt[0] == 'A' && many->size() % 3 != 0) continue; many->push_back (x); } return many; };
    if (what == "film26:time" || what == "film26:split")
    {
        const auto play = [&] (Stage& w, const char* name, std::function<void (Film&, juce::Component&, std::function<void (juce::Component*, int, bool)>)> script) { auto& e = w.editor(); Film f (w, dir, name, 0.8f); f.put ({ 620, 330 }); f.frame (8); script (f, e, [&] (juce::Component* c, int hold, bool press) { if (c == nullptr) return; f.glide (e.getLocalArea (c, c->getLocalBounds()).toFloat().getCentre(), 9); f.frame (hold); if (press) { f.click(); f.frame (8); } }); f.save(); };
        const auto hinted = [] (juce::Component& in, const char* h) -> juce::Component* { return findIn<juce::Component> (in, [h] (juce::Component& c) { return c.isShowing() && stitch::hintOf (c).startsWithIgnoreCase (h); }); };
        if (what == "film26:time") { const triad::ui::LookScope alone (triad::ui::LookOwner::time);   // (as the plug-in on its own)
            TimeWindow w; play (w, "Triad v26 Triad Time", [&] (Film& f, juce::Component& e, auto go)
        {
            go (hinted (e, "How loud it is"), 34, true); go (hinted (e, "How far back"), 34, true); go (hinted (e, "Points stick"), 14, false); go (hinted (e, "Twice in"), 14, false); go (hinted (e, "Time and Volume"), 34, true); f.frame (14); f.click(); f.frame (10);
            go (hinted (e, "Settings"), 8, true); f.frame (8); if (auto* s = findIn<SettingsPanel> (e, [] (SettingsPanel& c) { return c.isShowing(); })) for (const char* id : { "preset:Neon", "preset:Ember", "same", "done" }) { f.glide (e.getLocalArea (s, s->spot (id)).getCentre(), 9); f.frame (6); f.click(); f.frame (16); } f.frame (10);
        }); triad::ui::shareLook (triad::ui::LookOwner::time); }
        else { SplitWindow w; play (w, "Triad v26 Triad Split", [&] (Film& f, juce::Component& e, auto go) { for (const char* h : { "Only band 1", "Only band 2", "Only band 3", "Only the separate", "Every band together" }) go (hinted (e, h), 14, true); go (hinted (e, "Share its bands"), 26, false); go (hinted (e, "Settings"), 8, true); f.frame (24); }); }
    }
    else if (what.startsWith ("film26"))   // the real window with the real mouse, as a GIF
    {
        const auto one = what.fromFirstOccurrenceOf (":", false, false); Window w; w.fakeNames = true; w.p.setLfoOn (0, 0, true); w.advance (1.0); pump (1900); auto& e = *w.e; Film f (w, dir, one == "menus" ? "Triad v26 menus" : one == "bands" ? "Triad v26 Bands page" : one == "lfo" ? "Triad v26 LFO page" : one == "dice" ? "Triad v26 dice" : one == "matrix" ? "Triad v26 Matrix" : "Triad v26 header", 0.9f); const auto mid = [&] (juce::Component& c) { return w.centre (c); };
        const auto at = [&] (juce::Component& c, juce::Rectangle<float> r) { return e.getLocalArea (&c, r).getCentre(); };
        const auto hinted = [&] (juce::Component& in, const char* h) -> juce::Component* { return findIn<juce::Component> (in, [h] (juce::Component& c) { return c.isShowing() && stitch::hintOf (c).startsWithIgnoreCase (h); }); };
        const auto go = [&] (juce::Component* c, int hold = 10, bool press = false) { if (c == nullptr) return; f.glide (mid (*c), 9); f.frame (hold); if (press) { f.click(); f.frame (8); } };
        if (one == "bands") { f.put ({ 620, 330 }); f.frame (16); go (hinted (e, "Effects before"), 6, true); go (hinted (e, "Another band"), 6, true); if (auto* row = e.getStrip (1)) { go (&row->getRow (0), 10); } f.glide ({ 500, 200 }, 10); f.frame (26); }
        if (one == "lfo") { e.setTab (TriadEditor::Tab::lfo); f.put ({ 620, 330 }); f.frame (10); auto& page = e.getLfoPage(); for (const char* h : { "Points stick", "Keep this shape", "See the sound", "The whole sound", "Twice in", "Only its first" }) go (hinted (page, h), 16); f.frame (8); }
        if (one == "dice") { e.setTab (TriadEditor::Tab::lfo); f.put ({ 620, 330 }); f.frame (6); auto* d = findIn<GenerateDrawer> (e, [] (GenerateDrawer& g) { return g.getIcon() == GenerateDrawer::Icon::dice; }); if (d != nullptr) { go (&d->getButton(), 8, true); for (const char* h : { "Only corners", "Corners into", "Only curves" }) go (hinted (*d, h), 16, true); go (hinted (*d, "Keep this shape"), 6, true); f.frame (24); } }
        if (one == "matrix") { e.setTab (TriadEditor::Tab::matrix); f.put ({ 620, 330 }); f.frame (10); go (hinted (e, "Choose, double"), 6, true); go (hinted (e, "Upside down"), 26, true); go (hinted (e, "How far"), 14); f.frame (10); }
        if (one == "header")
        {
            f.put ({ 560, 330 }); f.frame (6); f.glide ({ 44, 28 }, 10); f.frame (18); f.glide (mid (e.getTabButton (0)), 10); f.frame (24); f.glide (mid (e.getTabButton (1)), 8); f.frame (24); f.click(); f.frame (12); f.glide (mid (e.getTabButton (2)), 8); f.frame (26); f.click(); f.frame (12); f.glide (mid (e.getTabButton (0)), 10); f.click(); f.glide ({ 560, 330 }, 10); f.frame (16);
        }
        if (one == "menus")
        {
            f.put ({ 700, 330 }); f.frame (4); auto* gear = findIn<juce::Button> (e, [] (juce::Button& b) { return b.isShowing() && stitch::hintOf (b) == "Settings"; }); f.glide (mid (*gear), 10); f.frame (6); f.click(); f.frame (12); auto& s = e.getSettingsPanel(); const auto to = [&] (const char* id) { f.glide (at (s, s.spot (id)), 10); f.frame (3); f.click(); f.frame (10); };
            to ("colour:1"); f.glide (at (s, s.spot ("colour:1")).translated (-120, 90), 2); to ("random"); f.frame (12); to ("preset:Triad"); to ("page:1"); to ("page:2"); to ("tall"); to ("short"); to ("done"); f.frame (4);
            auto* plus = findIn<juce::Button> (e, [] (juce::Button& b) { return b.isShowing() && stitch::hintOf (b).startsWithIgnoreCase ("Add"); }); if (plus != nullptr) { f.glide (mid (*plus), 10); f.frame (4); } f.click(); auto& q = e.getPluginSearch(); const juce::StringArray hearts { "Pro-Q 3", "ValhallaDelay", "Decapitator", "OTT", "Raum", "EchoBoy", "Gross Beat", "RC-20 Retro Color", "Portal" }; auto many = fakePlugins (*e.effectList()); q.close(); e.openPluginSearch (1, 9); q.tint = triad::ui::bandColour (1);
            q.open (many, "Band 2", {}, [hearts] (const EffectEntry& x) { return x.format != "AU" && hearts.contains (x.name); }, [] (int) {}, [] (const EffectEntry&, bool) {}); f.frame (14); f.glide (at (q, q.getSide().row (3).translated ((float) q.getSide().getX(), (float) q.getSide().getY()).withWidth (60)), 10); f.click(); f.frame (12); for (const char* t : { "d", "de", "del" }) { q.setQuery (t); f.frame (5); } f.frame (6); f.glide (q.rowArea (2).toFloat().getCentre().translated (-120, 0) + e.getLocalPoint (&q, juce::Point<float>()), 8); f.frame (8); q.close(); f.frame (2);
            f.glide (mid (e.getTabButton (1)), 10); f.click(); f.frame (8); auto& sp = e.getLfoPage().getShapePanel(); auto* folder = findIn<juce::Button> (e, [] (juce::Button& b) { return b.isShowing() && stitch::hintOf (b) == "Another folder"; }); f.glide (mid (*folder), 10); f.click(); f.frame (10); auto* menu = sp.getMenu(); triad::stitch::GrowList* list = menu != nullptr ? findIn<triad::stitch::GrowList> (*menu, [] (triad::stitch::GrowList&) { return true; }) : nullptr;
            if (list != nullptr) for (int k : { 9, 7, 5 }) { f.glide (at (*list, list->row (k).withWidth (60)), 9); f.frame (12); } if (auto* b = sp.getMenuShape (5)) { f.glide (mid (*b), 10); f.frame (4); f.click(); } f.frame (24);
        }
        f.save();
    }
    if (what.startsWith ("real26"))   // the menus of 0.26.0 as they are in the plug-ins
    {
        const auto one = what.fromFirstOccurrenceOf (":", false, false); const auto want = [&] (const char* n) { return one.isEmpty() || one.containsIgnoreCase (n); };
        const auto wait = [] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); };
        const auto shot = [&] (juce::Component& c, const juce::String& n) { savePng (c.createComponentSnapshot (c.getLocalBounds(), true, 1.5f), dir.getChildFile (n + ".png")); };
        const auto byHint = [] (juce::Component& w, const juce::String& start) { return findIn<juce::Component> (w, [&] (juce::Component& c) { return c.isShowing() && stitch::hintOf (c).startsWith (start); }); };
        juce::SharedResourcePointer<TriadSettings> settings; std::vector<juce::File> made;
        TriadProcessor p; p.prepareToPlay (48000.0, 512); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true); p.linkEdgesToLfo (0, 1); wait (100); e.refreshNow();
        if (want ("search"))
        {
            auto many = fakePlugins (*e.effectList());
            e.openPluginSearch (1, p.getSlotCount (1)); auto& s = e.getPluginSearch(); const juce::StringArray hearts { "Pro-Q 3", "ValhallaDelay", "Decapitator", "OTT", "Raum", "EchoBoy", "Gross Beat", "RC-20 Retro Color", "Portal" };
            const auto open = [&] { s.open (many, "Band 2", {}, [hearts] (const EffectEntry& x) { return x.format != "AU" && hearts.contains (x.name); }, [] (int) {}, [] (const EffectEntry&, bool) {}); wait (60); };
            const auto was = settings->getSort(); settings->setSort (TriadSettings::Sort::favourites); open(); shot (e, "11 The +"); s.openFolder ("Delay"); s.getSide().finishForTests(); wait (30); shot (e, "12 A folder"); s.setQuery ("del"); s.getSide().finishForTests(); wait (30); shot (e, "13 Typed"); s.setQuery (""); s.press ("Company"); s.openFolder ("Everything"); s.getSide().finishForTests(); wait (30); shot (e, "14 Company"); s.press ("Type"); s.openFolder ("Favorites"); s.getSide().finishForTests(); shot (e, "15 Type"); s.close(); settings->setSort (was);
        }
        if (want ("shapes"))
        {
            e.setTab (TriadEditor::Tab::lfo); wait (80); auto& sp = e.getLfoPage().getShapePanel(); sp.setPaletteCategory (4); sp.showCategoryMenu(); wait (60); shot (e, "21 The folders"); sp.lookAt ("Soft"); wait (30); shot (e, "22 Soft"); sp.lookAt ("Triad Time"); wait (30); shot (e, "23 Triad Time"); sp.lookAt ("Generated"); wait (30); shot (e, "24 Nothing generated");
            sp.closeMenu(); for (int k = 0; k < 5; ++k) { sp.getEditor().apply ([k] (const triad::mod::Shape&) { return triad::mod::preset (ShapePanel::presetsOf (5)[(size_t) (40 + k)]); }); made.push_back (sp.keepGenerated()); } sp.showCategoryMenu(); sp.lookAt ("Generated"); wait (30); shot (e, "25 Generated"); sp.closeMenu(); wait (30);
            if (auto* x = findIn<GenerateDrawer> (e, [] (GenerateDrawer& g) { return g.getIcon() == GenerateDrawer::Icon::dice; })) { x->setOpen (true, false); wait (60); shot (e, "26 The drawer"); x->setOpen (false, false); }
            TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); wait (100); if (auto* tp = findIn<ShapePanel> (*w, [] (ShapePanel&) { return true; })) { tp->showCategoryMenu(); wait (60); shot (*w, "27 Triad Time"); tp->closeMenu(); }
            for (const auto& f : made) f.deleteFile(); e.setTab (TriadEditor::Tab::bands);
        }
        if (want ("windows"))
        {
            e.setTab (TriadEditor::Tab::lfo); wait (80); if (auto* x = findIn<GenerateDrawer> (e, [] (GenerateDrawer& g) { return g.getIcon() == GenerateDrawer::Icon::routing; })) { x->setOpen (true, false); p.setLfoOn (0, 0, true); wait (80); e.refreshNow(); wait (40); shot (e, "51 Routing"); { auto t = p.getTrigger (1); t.audio = true; p.setTrigger (1, t); for (const auto& d : p.getDestinations (1)) if (TriadProcessor::canLock (d.first)) { p.addRoute (1, 0, d.first); break; } e.getLfoPage().select (1, 0); wait (120); e.refreshNow(); shot (e, "56 Audio"); e.getLfoPage().select (0, 0); } x->setOpen (false, false); }
            e.setTab (TriadEditor::Tab::matrix); wait (80); shot (e, "52 Matrix"); e.setTab (TriadEditor::Tab::bands); e.togglePre(); e.togglePost(); wait (100); e.refreshNow(); shot (e, "53 Pre and post"); e.togglePre(); e.togglePost();
            TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); wait (100); if (auto* x = findIn<GenerateDrawer> (*w, [] (GenerateDrawer& g) { return g.getIcon() == GenerateDrawer::Icon::mix; })) { x->setOpen (true, false); wait (60); shot (*w, "54 Triad Time"); }
            TriadSplit sp; std::unique_ptr<juce::AudioProcessorEditor> sw (sp.createEditorIfNeeded()); sw->setTopLeftPosition (0, 0); sw->addToDesktop (0); sw->setVisible (true); wait (100); shot (*sw, "55 Triad Split");
        }
        if (want ("header"))
        {
            wait (1800); shot (e, "41 The header"); e.setTab (TriadEditor::Tab::lfo); for (int i = 0; i < 3; ++i) e.getTabButton (i).lookForTests (1.0f, 0.7); shot (e, "42 The signs moving"); e.getMark().hear ({ 0.9f, 0.2f, 0.5f }); for (int k = 0; k < 20; ++k) { e.getMark().hear ({ 0.9f, 0.2f, 0.5f }); wait (20); } shot (e, "43 Loud"); for (int i = 0; i < 3; ++i) e.getTabButton (i).lookForTests (0.0f, 0.0); e.setTab (TriadEditor::Tab::bands);
            TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); wait (1800); shot (*w, "44 Triad Time");
        }
        if (want ("own"))   // Triad and Triad Time in different colours
        {
            using namespace triad::ui; const auto before = currentLook(); applyLook (lookPreset ("Triad"), false); e.setTab (TriadEditor::Tab::bands); wait (300); shot (e, "61 Triad");
            for (const char* n : { "Same", "Neon", "Ice", "Ember" })
            {
                TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); juce::Component holder; holder.setSize (w->getWidth(), w->getHeight()); holder.addAndMakeVisible (*w); holder.setTopLeftPosition (0, 0); holder.addToDesktop (0); holder.setVisible (true); auto* set = findIn<SettingsPanel> (*w, [] (SettingsPanel&) { return true; });
                if (juce::String (n) != "Same") { const LookScope scope (LookOwner::time); applyLook (lookPreset (n), false); } wait (400); shot (holder, "62 Time " + juce::String (n)); set->open (SettingsPanel::colours); wait (300); shot (holder, "63 Time settings " + juce::String (n)); shareLook (LookOwner::time); holder.removeChildComponent (w.get());
            }
            applyLook (before, false);
        }
        if (want ("signs"))
        {
            const triad::mod::Shape z { { 0, 0, 0 }, { .12f, .8f, 0 }, { .25f, .3f, 0 }, { .25f, .7f, 0 }, { .4f, .55f, 0 }, { .5f, .9f, 0 }, { .62f, .35f, 0 }, { .75f, .6f, 0 }, { 1, 0, 0 } };
            e.setTab (TriadEditor::Tab::lfo); p.setLfoOn (0, 0, true); wait (80); e.refreshNow(); auto& grid = e.getLfoPage().getEditor(); grid.apply ([z] (const triad::mod::Shape&) { return z; }); const auto r = grid.plot(); const auto now = juce::Time::getCurrentTime();
            const auto mouse = [&] (juce::Point<float> a, juce::Point<float> b, bool drag) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), b, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, &grid, &grid, now, a, now, 1, drag); };
            const juce::Point<float> a (r.getX() + .2f * r.getWidth(), r.getY() + 2), b (r.getX() + .66f * r.getWidth(), r.getBottom() - 2); grid.mouseDown (mouse (a, a, false)); grid.mouseDrag (mouse (a, b, true)); grid.mouseUp (mouse (a, b, true)); grid.getSigns().settle(); wait (30); shot (e, "31 Points selected");
            if (auto* save = dynamic_cast<juce::Button*> (byHint (e, "Save preset"))) { save->onClick(); wait (60); shot (e, "34 A preset's name"); } e.setTab (TriadEditor::Tab::bands);
            StitchFx fx ("Convolve"); fx.prepareToPlay (48000.0, 512); std::unique_ptr<juce::AudioProcessorEditor> f (fx.createEditorIfNeeded()); f->setTopLeftPosition (0, 0); f->addToDesktop (0); f->setVisible (true); wait (60); shot (*f, "35 Convolve"); f.reset();
        }
        if (want ("settings"))
        {
            auto& s = e.getSettingsPanel(); s.clockForFilms = [] { return 0.32; };
            e.openSettings(); wait (60); shot (e, "1 Bands"); s.press ("colour:3"); s.setBar (0, 0.9, false); wait (30); shot (e, "2 Bands, another colour"); s.press ("random"); wait (900); shot (e, "3 Bands, by chance");
            s.press ("legible"); s.press ("save"); wait (40); shot (e, "4 Saving"); if (auto* b = s.getTypingBox()) if (b->onEscapeKey) b->onEscapeKey();
            s.press ("preset:Triad"); s.press ("page:1"); wait (40); shot (e, "5 Additional colours"); s.press ("page:2"); wait (40); shot (e, "6 More settings"); s.press ("tall"); wait (40); shot (e, "7 More settings, tall"); s.press ("short"); s.close(); wait (40); shot (e, "8 Bands page after");
            TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); wait (100);
            if (auto* sp = findIn<SettingsPanel> (*w, [] (SettingsPanel&) { return true; })) { sp->clockForFilms = [] { return 0.32; }; sp->open(); wait (60); shot (*w, "9 Triad Time"); sp->press ("page:2"); wait (40); shot (*w, "10 Triad Time, more"); sp->close(); }
        }
    }
    if (what == "split")   // Triad Split alone, as it is in a DAW (no Triad window opened before it), a hint over one of its buttons
    {
        TriadSplit s; std::unique_ptr<juce::AudioProcessorEditor> w (s.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); juce::MessageManager::getInstance()->runDispatchLoopUntil (150);
        auto* h = findIn<stitch::Hints> (*w, [] (stitch::Hints&) { return true; }); auto* b = findIn<juce::Button> (*w, [] (juce::Button& c) { return stitch::hintOf (c) == "Only band 2"; });
        for (int i = 0; i < 20; ++i) h->look (b, 0.1); savePng (w->createComponentSnapshot (w->getLocalBounds(), true, 2.0f), dir.getChildFile ("1 Split.png"));
        auto* d = findIn<CrossoverDisplay> (*w, [] (CrossoverDisplay&) { return true; }); for (int i = 0; i < 9; ++i) h->look (nullptr, 0.1); d->typeFrequency (1); savePng (w->createComponentSnapshot (w->getLocalBounds(), true, 2.0f), dir.getChildFile ("2 Split typing.png")); d->getTypingBox()->onEscapeKey();
    }
    if (what.startsWith ("generate"))   // a film of the LFO page's right side: the mouse over the icons, in the Generate menu, on its faders
    {
        juce::SharedResourcePointer<TriadSettings> settings; const auto was = triad::ui::currentTheme();
        {
            TriadProcessor p; p.prepareToPlay (48000.0, 800); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true);
            const std::vector<std::vector<juce::String>> names { { "Saturation", "Compressor" }, { "Distortion", "Reverb", "Filter" }, { "Chorus", "Delay" } };
            for (int b = 0; b < 3; ++b) for (int k = 0; k < (int) names[(size_t) b].size(); ++k) { if (k > 0) p.addSlot (b); p.loadEffect (b, k, StitchFx::makeDescription (names[(size_t) b][(size_t) k]), false); p.setSlotMix (b, k, 60.0f); }
            timeTestsHead head; p.setPlayHead (&head); juce::MidiBuffer midi; juce::AudioBuffer<float> x (2, 800); Mix mix;
            e.setTab (TriadEditor::Tab::lfo); e.getLfoPage().select (0, 0);
            p.setLfoShape (0, 0, { { 0.0f, 0.0f, 0.0f }, { 0.25f, 1.0f, 0.0f }, { 0.25f, 0.2f, 0.0f }, { 0.5f, 0.8f, 0.0f }, { 0.75f, 0.8f, 0.0f }, { 1.0f, 0.0f, 0.0f } }, false); e.getLfoPage().refresh(); e.getLfoPage().getEditor().reload();
            std::vector<GenerateDrawer*> drawers; std::vector<triad::moving::MovingButton*> icons; GeneratorPanel* panel = nullptr;
            const std::function<void (juce::Component&)> find = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { if (auto* d = dynamic_cast<GenerateDrawer*> (k)) drawers.push_back (d); if (auto* m = dynamic_cast<triad::moving::MovingButton*> (k)) icons.push_back (m); if (auto* g = dynamic_cast<GeneratorPanel*> (k)) panel = g; find (*k); } }; find (e);
            GenerateDrawer *dice = nullptr, *side = nullptr; for (auto* d : drawers) (d->getIcon() == GenerateDrawer::Icon::dice ? dice : side) = d;
            jassert (panel != nullptr && dice != nullptr && side != nullptr);
            panel->setStyle (0.10f, 0.85f, 0.20f); panel->setSeed (argc > 3 ? juce::String (argv[3]).getLargeIntValue() : 4);
            std::vector<juce::Slider*> faders; std::vector<juce::TextButton*> words; for (auto* c : panel->getChildren()) { if (auto* f = dynamic_cast<juce::Slider*> (c)) faders.push_back (f); if (auto* w = dynamic_cast<juce::TextButton*> (c)) words.push_back (w); }
            std::sort (faders.begin(), faders.end(), [] (auto* a, auto* b) { return a->getY() < b->getY(); }); std::sort (words.begin(), words.end(), [] (auto* a, auto* b) { return a->getX() < b->getX(); });
            if (words.size() > 3 && words[3]->onClick) words[3]->onClick();   // from Set A
            for (int k = 0; k < 200; ++k) { mix.fill (x); p.processBlock (x, midi); head.at += 800; juce::MessageManager::getInstance()->runDispatchLoopUntil (8); }
            triad::moving::filming = true; e.toFront (true);
            const juce::Rectangle<int> part (500, 50, 500, 650); const float big = 2.0f; const int w = part.getWidth() * 2, h = part.getHeight() * 2;
            auto* pipe = popen (("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s " + juce::String (w) + "x" + juce::String (h) + " -r 60 -i - -vf \"scale=out_color_matrix=bt709:out_range=tv,format=yuv420p\" -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:v libx264 -preset veryfast -crf 14 -movflags +faststart \"" + dir.getChildFile ("Generate menu.mp4").getFullPathName() + "\"").toRawUTF8(), "w");
            std::vector<unsigned char> row ((size_t) w * 3); juce::Point<float> mouse { 700.0f, 330.0f }; int count = 0; const double t0 = juce::Time::getMillisecondCounterHiRes() * 0.001 + 1000.0;
            const auto put = [&] (juce::Point<float> to) { mouse = to; const auto s = e.localPointToGlobal (to.roundToInt()); mockpointer::moveTo (s.x, s.y); };
            const auto frame = [&] (int n)
            {
                for (int i = 0; i < n; ++i)
                {
                    mix.fill (x); p.processBlock (x, midi); head.at += 800; juce::MessageManager::getInstance()->runDispatchLoopUntil (12);
                    const double t = t0 + count++ / 60.0; for (auto* m : icons) m->frame (t); for (auto* d : drawers) d->frame (t); e.getLfoPage().getEditor().frame (t);
                    seeThroughMenus (e); auto im = e.createComponentSnapshot (part, true, big);
                    {
                        juce::Graphics g (im); g.addTransform (juce::AffineTransform::translation ((float) -part.getX(), (float) -part.getY()).scaled (big));
                        juce::Path arrow; const float X = mouse.x, Y = mouse.y; arrow.startNewSubPath (X, Y); arrow.lineTo (X, Y + 17.0f); arrow.lineTo (X + 4.2f, Y + 13.2f); arrow.lineTo (X + 7.0f, Y + 19.5f); arrow.lineTo (X + 9.6f, Y + 18.4f); arrow.lineTo (X + 6.8f, Y + 12.2f); arrow.lineTo (X + 12.2f, Y + 12.2f); arrow.closeSubPath();
                        g.setColour (juce::Colours::white); g.fillPath (arrow); g.setColour (juce::Colours::black); g.strokePath (arrow, juce::PathStrokeType (1.1f));
                    }
                    const juce::Image::BitmapData d (im, juce::Image::BitmapData::readOnly);
                    for (int j = 0; j < h; ++j) { for (int k = 0; k < w; ++k) { const auto c = d.getPixelColour (k, j); row[(size_t) k * 3] = c.getRed(); row[(size_t) k * 3 + 1] = c.getGreen(); row[(size_t) k * 3 + 2] = c.getBlue(); } fwrite (row.data(), 1, row.size(), pipe); }
                }
            };
            const auto glide = [&] (juce::Point<float> to, double seconds) { const auto from = mouse; const int n = juce::jmax (1, juce::roundToInt (seconds * 60)); for (int i = 1; i <= n; ++i) { const float u = (float) i / (float) n, k = u * u * (3 - 2 * u); put (from + (to - from) * k); frame (1); } };
            const auto on = [&] (juce::Component& c, float dx = 0, float dy = 0) { return e.getLocalPoint (&c, c.getLocalBounds().toFloat().getCentre()) + juce::Point<float> (dx, dy); };
            const auto wait = [&] (double seconds) { frame (juce::roundToInt (seconds * 60)); };
            const auto nudge = [&] { const auto at = mouse; put (at + juce::Point<float> (1.0f, 0.0f)); frame (1); put (at); frame (1); };   // (Linux may keep the last mouse event until another comes)
            const auto click = [&] { mockpointer::button (true); nudge(); frame (3); mockpointer::button (false); nudge(); };
            const auto slide = [&] (juce::Slider& f, double value, double seconds)   // take the cap and move it there
            {
                const auto place = [&] (double v) { return e.getLocalPoint (&f, juce::Point<float> ((float) f.getPositionOfValue (v), (float) f.getHeight() * 0.5f)); };
                glide (place (f.getValue()), 0.45); mockpointer::button (true); frame (6); glide (place (value), seconds); frame (6); mockpointer::button (false); frame (4);
            };
            if (what == "generate26")   // the smaller dice, Save under it, and the check that saves as well
            {
                put (mouse); wait (0.3); glide (on (dice->getButton(), 6), 0.6); wait (0.4); click(); wait (0.6); savePng (e.createComponentSnapshot (part, true, 2.0f), dir.getChildFile ("56 Generate.png"));
                glide (on (panel->getGenerateButton()), 0.5); wait (0.3); click(); wait (1.3); glide (on (panel->getKeepButton()), 0.5); wait (0.8); click(); wait (2.2);
                glide (on (panel->getGenerateButton()), 0.5); wait (0.1); click(); wait (1.2); glide (on (panel->getLikeButton(), 0, 12), 0.5); wait (0.4); click(); wait (0.6); savePng (e.createComponentSnapshot (part, true, 2.0f), dir.getChildFile ("56 Generate saved.png")); wait (1.6); glide ({ 700.0f, 330.0f }, 0.6); wait (0.4); pclose (pipe); triad::moving::filming = false; p.setPlayHead (nullptr); return 0;
            }
            put (mouse); wait (0.4);
            glide (on (side->getButton(), 4), 0.7); wait (1.9);                                         // what the side menu does
            click(); wait (1.9); click(); wait (0.7);   // its knobs become sliders, and back
            glide (on (dice->getButton(), 6), 0.8); wait (1.6);                                         // the dice rolls and says what it does
            click(); wait (0.45);
            glide (on (panel->getGenerateButton()), 0.5); wait (0.75); click(); wait (1.15); click(); wait (1.15);
            slide (*faders[1], 0.15 * faders[1]->getMaximum(), 0.8); slide (*faders[0], 0.80 * faders[0]->getMaximum(), 0.8); slide (*faders[2], 0.65 * faders[2]->getMaximum(), 0.7);
            glide (on (panel->getGenerateButton()), 0.45); wait (0.3); click(); wait (1.15);
            glide (on (panel->getLikeButton(), 0, 12), 0.4); wait (0.6); click(); wait (1.1);
            glide (on (panel->getDislikeButton(), 0, 12), 0.6); wait (0.6); click(); wait (1.2);
            glide (on (*words[2]), 0.5); wait (0.1); click(); wait (0.4); glide (on (*words[4]), 0.4); wait (0.1); click(); wait (0.4);
            glide (on (panel->getGenerateButton()), 0.45); wait (0.2); click(); wait (1.2);
            glide (e.getLocalPoint (dice, juce::Point<float> (19.0f, (float) dice->getHeight() * 0.5f)), 0.6); wait (0.15); click(); wait (0.4); glide ({ 760.0f, 330.0f }, 0.6); wait (0.5);
            pclose (pipe); std::cout << "  " << count << " frames, " << words.size() << " words, " << faders.size() << " faders" << std::endl;
            triad::moving::filming = false; p.setPlayHead (nullptr);
        }
        triad::ui::applyTheme (was, true);
    }
    if (what == "hq")   // large, sharp pictures (3x) of the windows playing a full mix, and the frames of a film (2x)
    {
        juce::SharedResourcePointer<TriadSettings> settings; const auto was = triad::ui::currentTheme();
        settings->setPitchLabels (TriadSettings::PitchLabels::always); settings->setTimeStart ({ 11, 64, false });
        const triad::mod::Shape up { { 0.0f, 0.5f, 0.0f }, { 0.25f, 0.75f, 0.0f }, { 0.25f, 1.0f, 0.0f }, { 0.75f, 1.0f, 0.0f }, { 0.75f, 0.9375f, 0.0f }, { 1.0f, 0.9375f, 0.0f } };
        const auto playing = [&] (TriadSettings::Backdrop b, const juce::String& name, bool film)
        {
            settings->setTimeBackdrop (b);
            TriadTime t; t.setRateAndBufferSizeDetails (48000.0, 800); t.prepareToPlay (48000.0, 800); t.setShape (0, 0, up, false);
            std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true);
            ShapeEditor* grid = nullptr; ViewPanel* view = nullptr; std::function<void (juce::Component&)> find = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { if (auto* e = dynamic_cast<ShapeEditor*> (k)) grid = e; if (auto* v = dynamic_cast<ViewPanel*> (k)) view = v; find (*k); } }; find (*w);
            if (view != nullptr) { view->choose (0, 0); view->choose (1, 3); }   // the violet and coral of Thomas's own
            timeTestsHead head; t.setPlayHead (&head); juce::MidiBuffer midi; juce::AudioBuffer<float> x (2, 800); Mix mix; int shot = 0;
            for (int k = 0; k < (film ? 600 : 214); ++k)
            {
                juce::MessageManager::getInstance()->runDispatchLoopUntil (film ? 3 : 15);
                mix.fill (x); t.processBlock (x, midi); head.at += 800;
                if (film && k >= 240 && k < 420 && k % 10 == 0) grid->moveWave (1, false);
                if (film && k >= 450 && k < 540 && k % 5 == 0) grid->moveWave (-1, false);
                if (film) grid->frame (juce::Time::getMillisecondCounterHiRes() * 0.001 + k + 1.0);   // the playhead where the sound is, however slow the filming
                if (film && k >= 120) { juce::FileOutputStream out (dir.getChildFile (name + juce::String (shot++).paddedLeft ('0', 4) + ".jpg")); juce::JPEGImageFormat jpeg; jpeg.setQuality (0.97f); jpeg.writeImageToStream (w->createComponentSnapshot (w->getLocalBounds(), true, 2.0f), out); }
            }
            if (! film) savePng (w->createComponentSnapshot (w->getLocalBounds(), true, 3.0f), dir.getChildFile (name + ".png"));
            t.setPlayHead (nullptr);
        };
        playing (TriadSettings::Backdrop::waveform, "HQ Triad Time waveform", false);
        playing (TriadSettings::Backdrop::spectrum, "HQ Triad Time spectrum", false);
        playing (TriadSettings::Backdrop::waveform, "hqfilm", true);
        {
            TriadProcessor p; p.prepareToPlay (48000.0, 800); TriadEditor e (p); e.setTopLeftPosition (0, 0); e.addToDesktop (0); e.setVisible (true);
            const std::vector<std::vector<juce::String>> names { { "Saturation", "Compressor" }, { "Distortion", "Reverb", "Filter" }, { "Chorus", "Delay" } };
            for (int b = 0; b < 3; ++b) for (int k = 0; k < (int) names[(size_t) b].size(); ++k) { if (k > 0) p.addSlot (b); p.loadEffect (b, k, StitchFx::makeDescription (names[(size_t) b][(size_t) k]), false); p.setSlotMix (b, k, 60.0f); }
            timeTestsHead head; p.setPlayHead (&head); juce::MidiBuffer midi; juce::AudioBuffer<float> x (2, 800); Mix mix;
            for (int k = 0; k < 214; ++k) { mix.fill (x); p.processBlock (x, midi); head.at += 800; juce::MessageManager::getInstance()->runDispatchLoopUntil (14); }
            savePng (e.createComponentSnapshot (e.getLocalBounds(), true, 3.0f), dir.getChildFile ("HQ Triad bands.png")); p.setPlayHead (nullptr);
        }
        triad::ui::applyTheme (was, true);
    }
    if (what == "time25")   // Triad Time 0.25.0: the larger grid with sound behind it, the arrows, the clarity panel
    {
        juce::SharedResourcePointer<TriadSettings> settings;
        const auto look = [&] (TriadSettings::Backdrop b, const juce::String& name, bool panel, bool film)
        {
            settings->setTimeBackdrop (b); settings->setTimeStart ({ 11, 64, false }); settings->setPitchLabels (TriadSettings::PitchLabels::always);
            TriadTime t; t.setRateAndBufferSizeDetails (48000.0, 800); t.prepareToPlay (48000.0, 800);
            t.setShape (0, 0, { { 0.0f, 0.5f, 0.0f }, { 0.25f, 0.75f, 0.0f }, { 0.25f, 1.0f, 0.0f }, { 0.75f, 1.0f, 0.0f }, { 0.75f, 0.9375f, 0.0f }, { 1.0f, 0.9375f, 0.0f } }, false);
            std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true);
            std::vector<ShapeEditor*> grids; std::vector<ViewPanel*> views; std::function<void (juce::Component&)> find = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { if (auto* e = dynamic_cast<ShapeEditor*> (k)) grids.push_back (e); if (auto* v = dynamic_cast<ViewPanel*> (k)) views.push_back (v); find (*k); } }; find (*w);
            timeTestsHead head; t.setPlayHead (&head); juce::MidiBuffer midi; juce::AudioBuffer<float> x (2, 800); juce::Random r (4); double at = 0; float low = 0, hats = 0;
            const int frames = film ? 330 : 190; int shot = 0;
            for (int k = 0; k < frames; ++k)
            {
                for (int i = 0; i < 800; ++i)
                {
                    at += 1.0 / 48000.0; const double beat = std::fmod (at, 0.5), eighth = std::fmod (at, 0.25), back = std::fmod (at + 0.5, 1.0);
                    const float n = r.nextFloat() * 2 - 1; low += (n - low) * 0.2f; hats = n - low;
                    const float v = (float) (0.75 * std::exp (-beat * 9) * std::sin (6.2832 * (48 * beat + 9 * (1 - std::exp (-beat * 30)))) + (back < 0.4 ? 0.42 * std::exp (-back * 16) : 0) * (n * 0.6 + std::sin (at * 1240)) + 0.13 * std::exp (-eighth * 40) * hats
                                              + 0.1 * (std::sin (at * 1382) + std::sin (at * 1741) + std::sin (at * 2071)) * (0.4 + 0.6 * std::exp (-std::fmod (at, 1.0) * 2)));
                    x.setSample (0, i, v); x.setSample (1, i, v);
                }
                t.processBlock (x, midi); head.at += 800; juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
                if (film && k >= 130 && k % 5 == 0) { if (k % 10 == 0) grids[0]->moveWave (1, false); savePng (w->createComponentSnapshot (w->getLocalBounds().withHeight (500), true, 1.0f), dir.getChildFile (name + juce::String (shot++).paddedLeft ('0', 3) + ".png")); }
            }
            if (panel && ! views.empty()) { views[0]->open(); }
            if (! film) savePng (w->createComponentSnapshot (w->getLocalBounds(), true, 2.0f), dir.getChildFile (name + ".png"));
            t.setPlayHead (nullptr);
        };
        look (TriadSettings::Backdrop::waveform, "time waveform", false, false);
        look (TriadSettings::Backdrop::spectrum, "time spectrum", false, false);
        look (TriadSettings::Backdrop::waveform, "time panel", true, false);
        look (TriadSettings::Backdrop::waveform, "slide", false, true);
        // The gear's menu, open in the window.
        triad::ui::menusInsideWindow = true;
        settings->setTimeStart ({});
        TriadTime t; std::unique_ptr<juce::AudioProcessorEditor> w (t.createEditorIfNeeded()); w->setTopLeftPosition (0, 0); w->addToDesktop (0); w->setVisible (true); w->toFront (true);
        juce::Button* gear = nullptr; std::function<void (juce::Component&)> find = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { if (auto* b = dynamic_cast<juce::Button*> (k); b != nullptr && stitch::hintOf (*b) == "Settings") gear = b; find (*k); } }; find (*w);
        if (gear != nullptr) { juce::MessageManager::getInstance()->runDispatchLoopUntil (300); gear->onClick(); juce::MessageManager::getInstance()->runDispatchLoopUntil (120); }
        savePng (w->createComponentSnapshot (w->getLocalBounds(), true, 2.0f), dir.getChildFile ("time menu.png"));
        juce::PopupMenu::dismissAllActiveMenus(); triad::ui::menusInsideWindow = false;
    }
    if (what == "knobs")   // LFOs turning the knobs of the bands (0.25.0): the real window, playing
    {
        TriadProcessor p; p.prepareToPlay (48000.0, 800);
        const std::vector<std::vector<juce::String>> names { { "Saturation", "Compressor" }, { "Distortion", "Reverb", "Filter" }, { "Chorus", "Delay" } };
        for (int b = 0; b < 3; ++b) for (int k = 0; k < (int) names[(size_t) b].size(); ++k) { if (k > 0) p.addSlot (b); p.loadEffect (b, k, StitchFx::makeDescription (names[(size_t) b][(size_t) k]), false); }
        const auto link = [&] (int b, TriadProcessor::Destination::Kind kind, int nth, const triad::mod::Shape& shape, float amount)
        {
            const int lfo = p.addLfo (b); p.setLfoShape (b, lfo, shape, false); int seen = 0;
            for (const auto& [d, n] : p.getDestinations (b)) if (d.kind == kind && seen++ == nth) p.setRouteAmount (b, p.addRoute (b, lfo, d), amount);
        };
        using D = TriadProcessor::Destination; const triad::mod::Shape up { { 0.0f, 0.1f, 0.0f }, { 1.0f, 1.0f, 0.0f } }, down { { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } }, peak { { 0.0f, 0.0f, 0.0f }, { 0.5f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } };
        link (0, D::slotMix, 0, peak, 1.0f); link (1, D::slotMix, 0, down, 1.0f); link (1, D::slotMix, 1, peak, 1.0f); link (2, D::slotMix, 1, up, 1.0f); link (2, D::bandMix, 0, peak, 1.0f); link (1, D::bandVolume, 0, down, 0.9f);
        TriadEditor e (p); e.setTopLeftPosition (10, 10); e.addToDesktop (0); e.setVisible (true); for (int k = 0; k < 10; ++k) { e.refreshNow(); juce::MessageManager::getInstance()->runDispatchLoopUntil (20); }
        timeTestsHead head; p.setPlayHead (&head); juce::MidiBuffer midi; juce::AudioBuffer<float> x (2, 800); juce::Random r (4); double t = 0;
        const auto area = e.getLocalArea (e.getStrip (0), e.getStrip (0)->getLocalBounds()).getUnion (e.getLocalArea (e.getStrip (2), e.getStrip (2)->getLocalBounds()));
        for (int k = 0; k < 170; ++k)
        {
            for (int i = 0; i < 800; ++i) { t += 1.0 / 48000.0; const float v = (float) (0.16 * std::sin (t * 440) + 0.1 * std::sin (t * 2764) + 0.12 * (r.nextFloat() - 0.5f) * std::exp (-std::fmod (t, 0.25) * 14)); x.setSample (0, i, v); x.setSample (1, i, v); }
            p.processBlock (x, midi); head.at += 800; e.refreshNow(); juce::MessageManager::getInstance()->runDispatchLoopUntil (4);
            if (k >= 20 && k % 3 == 0) savePng (e.createComponentSnapshot (area, true, 1.5f), dir.getChildFile ("knobs" + juce::String (k).paddedLeft ('0', 4) + ".png"));
        }
        savePng (e.createComponentSnapshot (e.getLocalBounds(), true, 2.0f), dir.getChildFile ("knobs whole.png"));
        p.setPlayHead (nullptr);
    }
    if (what == "menusfx")   // the effect menu with the built-in effects, and menus in their windows
    {
        triad::ui::menusInsideWindow = true;
        Window w;
        Film f (w, dir, "Effects menu");
        auto& row = w.e->getStrip (0)->getRow (0);
        f.glide (w.centre (row) + juce::Point<float> (-40.0f, 0.0f), 4); f.click(); f.frame (6);
        if (openMenu (*w.e) == nullptr) for (auto* c : w.e->getChildren()) std::cout << c->getName() << " " << c->isVisible() << std::endl;
        if (auto* menu = openMenu (*w.e))
        {
            juce::Component* item = nullptr;
            for (int y = 10; y < menu->getHeight(); y += 8) { f.put (w.at (*menu, { 90.0f, (float) y })); pump (60); if (menu != nullptr && w.e->getNumChildComponents() > 0) { int menus = 0; for (auto* c : w.e->getChildren()) menus += c->getName() == "menu" && c->isVisible() ? 1 : 0; if (menus > 1) { item = menu; break; } } pump (40); }
            juce::ignoreUnused (item); pump (600);
            f.still ("0 Effects menu.png");
        }
    }
    for (int variant : { 0, 1 })
        if (what == "bands" || what == "all" || what == (variant == 0 ? "bandsA" : "bandsB"))
        {
            BandStrip::stitchVariant = variant;
            Window w;
            w.names();
            savePng (w.shot(), dir.getChildFile (variant == 0 ? "1A Bands.png" : "1B Bands.png"));
        }
    if (what == "films" || what == "filmbands")
    {
        triad::ui::menusInsideWindow = true;   // the menus open inside the window, so the frames show them
        Window w;
        w.fakeNames = true;
        Film f (w, dir, "1 Bands - moving around");
        auto& s1 = *w.e->getStrip (0);
        auto& s2 = *w.e->getStrip (1);
        auto& s3 = *w.e->getStrip (2);
        f.frame (8);
        f.glide (w.centre (s1.getRow (0)) + juce::Point<float> (-30.0f, 0.0f), 14); f.frame (5);   // over a row: its name lights up
        f.glide (w.centre (s1.getRow (1)) + juce::Point<float> (-30.0f, 0.0f), 7); f.frame (4);
        f.glide (w.centre (s1.getRow (1).knob), 9); f.frame (6);                                // the knob grows a little
        f.drag (w.centre (s1.getRow (1).knob) + juce::Point<float> (0.0f, -40.0f), 16); f.frame (6);
        auto capOf = [&] (juce::Slider& v)
        {
            const float l = 15.0f * 0.8f, prop = (float) v.valueToProportionOfLength (v.getValue());
            return w.at (v, { l + ((float) v.getWidth() - 2.0f * l) * prop, (float) v.getHeight() - 13.0f * 0.8f - 1.0f });
        };
        f.glide (capOf (s2.getVolumeSlider()), 14); f.frame (5);                                  // the fader's cap grows
        f.drag (capOf (s2.getVolumeSlider()) + juce::Point<float> (-46.0f, 0.0f), 16); f.frame (5);
        f.glide (w.centre (s2.getMixKnob()) + juce::Point<float> (-28.0f, 0.0f), 12); f.frame (4);
        f.drag (w.centre (s2.getMixKnob()) + juce::Point<float> (-28.0f, 30.0f), 12); f.frame (4);
        f.glide (w.centre (s3.getSoloButton()), 14); f.frame (3);
        f.click(); f.frame (10);                                                                  // Solo: lit, the others greyed
        f.click(); f.frame (4);
        auto& row = s1.getRow (2);
        f.glide (w.at (row, { (float) row.getWidth() - 12.0f, (float) row.getHeight() * 0.5f }), 16); f.frame (3);
        f.click(); f.frame (4);                                                                   // the slot's menu
        if (auto* menu = openMenu (*w.e))   // its items: under its heading, 32 apart
            for (int i : { 0, 1, 2, 4 }) { f.glide (w.at (*menu, { 90.0f, 6.0f + 28.0f + 16.0f + 32.0f * (float) i }), 6); f.frame (3); }
        f.still ("1 Bands - a slot's menu.png");
        f.glide ({ 40.0f, 30.0f }, 12); f.click(); f.frame (4);
        auto* handle = w.e->getDisplay().getHandle (0);
        const auto capPoint = w.at (*handle, { (float) handle->getWidth() * 0.5f, (float) handle->getHeight() - 10.0f });
        f.glide (capPoint, 14); f.frame (4);
        f.drag (capPoint + juce::Point<float> (60.0f, 0.0f), 18); f.frame (8);                   // a divider: the bands follow
        f.save();
    }
    if (what == "films" || what == "filmmenus")
    {
        triad::ui::menusInsideWindow = true;
        Window w;
        w.fakeNames = true;
        Film f (w, dir, "4 Menus");
        auto open = [&] (juce::Point<float> at, juce::Point<float> firstItem, int hovers, const juce::String& still)
        {
            f.glide (at, 14); f.frame (3);
            f.click(); f.frame (5);
            juce::ignoreUnused (firstItem);
            if (auto* menu = openMenu (*w.e))
                for (int i = 0; i < hovers; ++i) { f.glide (w.at (*menu, { 80.0f, 6.0f + 28.0f + 16.0f + 32.0f * (float) i }), 6); f.frame (3); }
            f.still (still);
            f.frame (4);
            f.glide ({ 40.0f, 30.0f }, 10); f.click(); f.frame (4);
        };
        f.frame (4);
        if (auto* bar = findIn<juce::Component> (*w.e, [] (juce::Component& c) { return c.getTitle() == "Presets"; }))
            open (w.centre (*bar), w.at (*bar, { 40.0f, (float) bar->getHeight() + 56.0f }), 3, "4a Menu - presets.png");
        auto& display = w.e->getDisplay();
        const auto slope = display.slopeReadoutBounds (0);
        open (w.at (display, slope.getCentre()), w.at (display, { slope.getX() + 40.0f, slope.getBottom() + 50.0f }), 4, "4b Menu - slope.png");
        auto& s2 = *w.e->getStrip (1);
        if (auto* dots = findIn<juce::TextButton> (s2, [] (juce::TextButton& b) { return b.getButtonText() == juce::String::fromUTF8 ("\xc2\xb7\xc2\xb7\xc2\xb7"); }))
            open (w.centre (*dots), w.at (*dots, { -60.0f, (float) dots->getHeight() + 56.0f }), 4, "4c Menu - a band.png");
        if (auto* gear = findIn<juce::Button> (*w.e, [] (juce::Button& b) { return b.getName().startsWith ("Settings"); }))
            open (w.centre (*gear), w.at (*gear, { -120.0f, (float) gear->getHeight() + 56.0f }), 4, "4d Menu - settings.png");
        f.save();
    }
    if (what == "films" || what == "filmlfo")
    {
        triad::ui::menusInsideWindow = true;
        Window w;
        w.fakeNames = true;
        w.e->setTab (TriadEditor::Tab::lfo);
        auto& page = w.e->getLfoPage();
        page.select (0, w.p.getSlotLfo (0, 2));
        for (int i = 0; i < 6; ++i) { w.e->refreshNow(); pump (40); }
        Film f (w, dir, "2 LFO");
        f.frame (12);                                                                             // the LFO plays
        std::vector<juce::Button*> tabs;
        std::function<void (juce::Component&)> collect = [&] (juce::Component& c)
        {
            for (auto* child : c.getChildren())
            {
                if (auto* b = dynamic_cast<juce::Button*> (child); b != nullptr && b->getRadioGroupId() == 4711 && b->isShowing()) tabs.push_back (b);
                collect (*child);
            }
        };
        collect (page);
        if (tabs.size() >= 3)
        {
            f.glide (w.centre (*tabs[1]) + juce::Point<float> (-14.0f, 0.0f), 14); f.frame (4);  // another tab lights up under the mouse
            f.glide (w.centre (*tabs[2]) + juce::Point<float> (-14.0f, 0.0f), 8); f.frame (3);
            f.click(); f.frame (14);                                                              // band 1's third LFO
        }
        auto& shapes = page.getShapePanel();
        auto& grid = shapes.getEditor();
        {
            // Double-click the flat line: a new point; drag it down: the LFO gets its shape as you watch.
            const auto at = w.at (grid, grid.toScreen ({ 0.5f, 1.0f, 0.0f }));
            f.glide (at, 16); f.frame (4);
            mockpointer::button (true); pump (30); mockpointer::button (false); pump (60);
            mockpointer::button (true); pump (30); mockpointer::button (false); f.frame (6);
            f.drag (w.at (grid, grid.toScreen ({ 0.625f, 0.125f, 0.0f })), 18); f.frame (12);
        }
        if (auto* dice = findIn<juce::Button> (*w.e, [] (juce::Button& b) { return b.getName() == "New shape" && b.isShowing(); }))
        {
            f.glide (w.centre (*dice), 16); f.frame (4);
            f.click(); f.frame (12);                                                              // a new shape
            f.click(); f.frame (12);
        }
        if (auto* length = findIn<juce::TextButton> (shapes, [&] (juce::TextButton& b) { return stitch::hintOf (b).startsWith ("How long, ") && b.isShowing(); }))
        {
            f.glide (w.centre (*length), 14); f.frame (3);
            f.click(); f.frame (6);
            if (auto* menu = openMenu (*w.e))
            {
                auto kindWord = [&] (int k) { return w.at (*menu, { 6.0f + 14.0f + 40.0f + 84.0f * (float) k, 6.0f + 22.0f }); };
                for (int c : { 1, 3, 5 }) { f.glide (w.at (*menu, { 6.0f + 14.0f + 25.0f + 50.0f * (float) c, 6.0f + 46.0f + 15.0f }), 7); f.frame (3); }
                f.glide (kindWord (3), 10); f.frame (2); f.click(); f.frame (6);                // Hz
                f.still ("2b LFO - lengths in Hz.png");
                f.glide (kindWord (1), 8); f.frame (2); f.click(); f.frame (6);
                f.still ("2a LFO - lengths.png");
                f.glide ({ 40.0f, 30.0f }, 10); f.click(); f.frame (4);
            }
        }
        if (auto* gridMenu = findIn<juce::TextButton> (shapes, [] (juce::TextButton& b) { return b.getButtonText().startsWith ("GRID") && b.isShowing(); }))
        {
            f.glide (w.centre (*gridMenu), 14); f.frame (3);
            f.click(); f.frame (5);
            if (auto* menu = openMenu (*w.e))
                for (int i = 0; i < 3; ++i) { f.glide (w.at (*menu, { 70.0f, 6.0f + 28.0f + 16.0f + 32.0f * (float) i }), 6); f.frame (3); }
            f.still ("2c LFO - grid menu.png");
            f.glide ({ 40.0f, 30.0f }, 10); f.click(); f.frame (4);
        }
        f.frame (10);
        f.save();
    }
    if (what == "films" || what == "filmmatrix")
    {
        triad::ui::menusInsideWindow = true;
        Window w;
        w.fakeNames = true;
        w.e->setTab (TriadEditor::Tab::matrix);
        for (int i = 0; i < 6; ++i) { w.e->refreshNow(); pump (40); }
        auto& page = w.e->getMatrixPage();
        Film f (w, dir, "3 Matrix");
        f.frame (12);                                                                             // the pictures move with the song
        if (auto* band1 = page.getPanel (0))
            for (int r : { 2, 3 })   // ends on LFO 4, the one with a line, so the pictures move
                if (auto* row = band1->getRow (r))
                {
                    f.glide (w.at (*row, { 80.0f, (float) row->getHeight() * 0.5f }), 14); f.frame (3);
                    f.click(); f.frame (12);                                                      // the route below: its knob and pictures
                }
        auto& card = page.getCard();
        auto& amount = card.getAmountKnob();
        f.glide (w.centre (amount), 14); f.frame (4);
        f.drag (w.centre (amount) + juce::Point<float> (0.0f, 60.0f), 18); f.frame (12);          // less: the second picture moves less
        std::vector<juce::TextButton*> words;
        std::function<void (juce::Component&)> collect = [&] (juce::Component& c)
        {
            for (auto* child : c.getChildren()) { if (auto* b = dynamic_cast<juce::TextButton*> (child); b != nullptr && b->isShowing()) words.push_back (b); collect (*child); }
        };
        collect (card);
        auto word = [&] (const juce::String& text) -> juce::TextButton* { for (auto* b : words) if (b->getButtonText() == text) return b; return nullptr; };
        if (auto* inv = word ("Inv")) { f.glide (w.centre (*inv), 14); f.frame (3); f.click(); f.frame (14); f.click(); f.frame (6); }
        const juce::StringArray known { "Inv", "Lock", "Edit LFO", "Remove" };
        int menus = 0;
        for (auto* b : words)
        {
            if (known.contains (b->getButtonText()) || menus >= 2) continue;
            f.glide (w.at (*b, { 40.0f, (float) b->getHeight() * 0.5f }), 14); f.frame (3);
            f.click(); f.frame (5);
            if (auto* menu = openMenu (*w.e))
                for (int i = 0; i < 4; ++i) { f.glide (w.at (*menu, { 80.0f, 6.0f + 28.0f + 16.0f + 32.0f * (float) i }), 6); f.frame (3); }
            f.still (menus == 0 ? "3a Matrix - from menu.png" : "3b Matrix - to menu.png");
            f.glide ({ 40.0f, 30.0f }, 10); f.click(); f.frame (4);
            ++menus;
        }
        if (auto* band3 = page.getPanel (2))
            if (auto* row = band3->getRow (0)) { f.glide (w.at (*row, { 80.0f, (float) row->getHeight() * 0.5f }), 16); f.frame (3); f.click(); f.frame (14); }
        f.save();
    }
    if (what == "splitter" || what == "filmsplitter")
    {
        // Triad's bands with Sound Stitch's splitter picture (Thomas, 25 Dec: "I would like a PNG mockup of the way the
        // splitter looks in SoundStitch ... maybe just the peaks aren't tall enough").
        triad::ui::menusInsideWindow = true;
        CrossoverDisplay::splitterStyle = true;
        BandStrip::stitchVariant = 1;
        BandStrip::streamlined = true;
        Window w;
        w.fakeNames = true;
        for (int i = 0; i < 20; ++i) { w.advance (0.05); w.e->refreshNow(); pump (30); }
        if (what == "splitter")
        {
            savePng (w.shot(), dir.getChildFile ("6 Bands - Sound Stitch splitter.png"));
            CrossoverDisplay::splitterColours = 1;   // Sound Stitch's colours, to compare
            w.e->getDisplay().repaint();
            for (int i = 0; i < 6; ++i) { w.advance (0.05); w.e->refreshNow(); pump (30); }
            savePng (w.shot(), dir.getChildFile ("6b Bands - Sound Stitch splitter, its colours.png"));
            CrossoverDisplay::splitterColours = 0;
        }
        else
        {
            Film f (w, dir, "6 Bands - Sound Stitch splitter");
            auto& display = w.e->getDisplay();
            auto floorDot = [&] (int j)
            {
                auto* h = display.getHandle (j);
                return w.at (*h, { (float) h->getWidth() * 0.5f, display.plotBounds().getBottom() - 1.0f - (float) h->getY() });
            };
            auto slopeDot = [&] (int j)
            {
                auto* h = display.getHandle (j);
                return w.at (*h, { (float) h->getWidth() * 0.5f, display.slopeY (w.p.getCrossoverSlope (j)) - (float) h->getY() });
            };
            f.frame (14);                                                                        // the sound moves through the bands
            f.glide (floorDot (0), 16); f.frame (4);                                             // the dot grows under the mouse
            f.drag (floorDot (0) + juce::Point<float> (-70.0f, 0.0f), 22); f.frame (8);          // band 1 narrower: its share of the sound follows
            f.drag (floorDot (0) + juce::Point<float> (50.0f, 0.0f), 18); f.frame (8);
            f.glide (slopeDot (1), 16); f.frame (4);
            f.drag (slopeDot (1) + juce::Point<float> (0.0f, 70.0f), 20); f.frame (10);          // the slope ring down: a harder cut, the curves steeper
            f.still ("6a Bands - Sound Stitch splitter, a hard cut.png");
            f.drag (slopeDot (1) + juce::Point<float> (0.0f, -60.0f), 18); f.frame (10);         // up: softer, the bands overlap
            f.glide (floorDot (1), 14); f.frame (3);
            f.drag (floorDot (1) + juce::Point<float> (-80.0f, 0.0f), 20); f.frame (12);
            f.glide ({ 500.0f, 420.0f }, 14); f.frame (10);
            f.save();
            // The same in Sound Stitch's colours, the song playing on.
            CrossoverDisplay::splitterColours = 1;
            Film g2 (w, dir, "6b Bands - Sound Stitch splitter, its colours");
            g2.frame (60);
            g2.save();
            CrossoverDisplay::splitterColours = 0;
        }
        CrossoverDisplay::splitterStyle = true;
    }
    if (what == "drawer" || what == "filmdrawer")
    {
        // Generate in a drawer (Thomas, 25 Dec: "a little generate button ... it slides over top ... and you can just slide
        // it back"), the presets 7 across: Triad Time, then Triad's LFO page.
        triad::ui::menusInsideWindow = true;
        GenerateDrawer::enabled = true;
        {
            TimeWindow w;
            for (int i = 0; i < 6; ++i) pump (40);
            auto* drawer = findIn<GenerateDrawer> (*w.e, [] (GenerateDrawer&) { return true; });
            if (what == "drawer")
            {
                savePng (w.shot(), dir.getChildFile ("7 Triad Time - Generate closed.png"));
                if (drawer != nullptr) { drawer->setOpen (true, false); pump (60); }
                savePng (w.shot(), dir.getChildFile ("7a Triad Time - Generate open.png"));
            }
            else if (drawer != nullptr)
            {
                Film f (w, dir, "7 Triad Time - Generate drawer");
                auto& toggle = drawer->getButton();
                f.frame (8);
                f.glide (w.centre (toggle), 16); f.frame (4);
                f.click(); f.frame (16);                                                  // slides in over the presets
                if (auto* dice = findIn<juce::Button> (*w.e, [] (juce::Button& b) { return b.getName() == "New shape" && b.isShowing(); }))
                {
                    f.glide (w.centre (*dice), 14); f.frame (3);
                    f.click(); f.frame (10);                                              // a new pattern on the grid
                    f.click(); f.frame (10);
                }
                f.glide (w.at (*drawer, { 19.0f, (float) drawer->getHeight() * 0.5f }), 14); f.frame (4);   // the caret on its left side
                f.click(); f.frame (16);                                                  // and back out of the way
                f.glide ({ 700.0f, 560.0f }, 14); f.frame (8);
                f.save();
            }
        }
        {
            Window w;
            w.fakeNames = true;
            w.e->setTab (TriadEditor::Tab::lfo);
            w.e->getLfoPage().select (0, w.p.getSlotLfo (0, 2));
            for (int i = 0; i < 6; ++i) { w.e->refreshNow(); pump (40); }
            auto* drawer = findIn<GenerateDrawer> (*w.e, [] (GenerateDrawer&) { return true; });
            if (what == "drawer")
            {
                savePng (w.shot(), dir.getChildFile ("8 LFO - Generate closed.png"));
                if (drawer != nullptr) { drawer->setOpen (true, false); pump (60); }
                savePng (w.shot(), dir.getChildFile ("8a LFO - Generate open.png"));
            }
            else if (drawer != nullptr)
            {
                Film f (w, dir, "8 LFO - Generate drawer");
                auto& toggle = drawer->getButton();
                f.frame (8);
                f.glide (w.centre (toggle), 16); f.frame (4);
                f.click(); f.frame (16);
                if (auto* dice = findIn<juce::Button> (*w.e, [] (juce::Button& b) { return b.getName() == "New shape" && b.isShowing(); }))
                {
                    f.glide (w.centre (*dice), 14); f.frame (3);
                    f.click(); f.frame (12);
                }
                f.glide (w.at (*drawer, { 19.0f, (float) drawer->getHeight() * 0.5f }), 14); f.frame (4);   // the caret on its left side
                f.click(); f.frame (16);
                f.glide ({ 700.0f, 560.0f }, 14); f.frame (8);
                f.save();
            }
        }
        GenerateDrawer::enabled = true;
    }
    if (what == "lfodrawers" || what == "filmlfodrawers")
    {
        // The LFO page with TRIGGER and ROUTING in a drawer and BAND NOW larger (Thomas, 25 Dec).
        triad::ui::menusInsideWindow = true;
        GenerateDrawer::enabled = true;
        Window w;
        w.fakeNames = true;
        w.e->setTab (TriadEditor::Tab::lfo);
        w.e->getLfoPage().select (0, w.p.getSlotLfo (0, 2));
        for (int i = 0; i < 10; ++i) { w.advance (0.05); w.e->refreshNow(); pump (40); }
        std::vector<GenerateDrawer*> drawers;
        std::function<void (juce::Component&)> collect = [&] (juce::Component& c)
        {
            for (auto* child : c.getChildren()) { if (auto* d = dynamic_cast<GenerateDrawer*> (child)) drawers.push_back (d); collect (*child); }
        };
        collect (*w.e);
        GenerateDrawer* routing = nullptr;
        for (auto* d : drawers) if (d->getIcon() == GenerateDrawer::Icon::routing) routing = d;
        if (what == "lfodrawers")
        {
            savePng (w.shot(), dir.getChildFile ("9 LFO - drawers closed.png"));
            if (routing != nullptr) { routing->setOpen (true, false); for (int i = 0; i < 4; ++i) { w.advance (0.05); pump (40); } }
            savePng (w.shot(), dir.getChildFile ("9a LFO - routing open.png"));
        }
        else if (routing != nullptr)
        {
            Film f (w, dir, "9 LFO - routing drawer");
            f.frame (10);
            // The band and the LFO: two drop-downs.
            auto* bandWord = findIn<juce::Button> (*w.e, [] (juce::Button& b) { return stitch::hintOf (b) == "Which band"; });
            auto* lfoWord = findIn<juce::Button> (*w.e, [] (juce::Button& b) { return stitch::hintOf (b).startsWith ("Which LFO"); });
            if (bandWord != nullptr && lfoWord != nullptr)
            {
                f.glide (w.centre (*bandWord), 14); f.frame (3);
                f.click(); f.frame (5);
                if (auto* menu = openMenu (*w.e))
                    for (int i = 0; i < 4; ++i) { f.glide (w.at (*menu, { 70.0f, 6.0f + 16.0f + 32.0f * (float) i }), 6); f.frame (3); }
                f.still ("9b LFO - the band menu.png");
                f.glide ({ 40.0f, 30.0f }, 10); f.click(); f.frame (4);
                f.glide (w.centre (*lfoWord), 14); f.frame (3);
                f.click(); f.frame (5);
                if (auto* menu = openMenu (*w.e))
                    for (int i = 0; i < 4; ++i) { f.glide (w.at (*menu, { 90.0f, 6.0f + 16.0f + 32.0f * (float) i }), 6); f.frame (3); }
                f.still ("9c LFO - the LFO menu.png");
                f.glide ({ 40.0f, 30.0f }, 10); f.click(); f.frame (6);
            }
            f.glide (w.centre (routing->getButton()), 18); f.frame (4);
            f.click(); f.frame (16);                                                              // TRIGGER and ROUTING slide in
            f.glide (w.at (*routing, { 150.0f, 130.0f }), 12); f.frame (8);
            f.glide (w.at (*routing, { 19.0f, (float) routing->getHeight() * 0.5f }), 14); f.frame (4);
            f.click(); f.frame (16);                                                              // and away
            f.glide ({ 700.0f, 380.0f }, 14); f.frame (8);
            f.save();
        }
        GenerateDrawer::enabled = true;
    }
    if (what == "lfo" || what == "all")
    {
        Window w;
        w.e->setTab (TriadEditor::Tab::lfo);
        w.e->getLfoPage().select (0, w.p.getSlotLfo (0, 2));
        for (int i = 0; i < 6; ++i) { w.e->refreshNow(); pump (40); }
        savePng (w.shot(), dir.getChildFile ("2 LFO.png"));
    }
    if (what == "matrix" || what == "all")
    {
        Window w;
        w.e->setTab (TriadEditor::Tab::matrix);
        for (int i = 0; i < 6; ++i) { w.e->refreshNow(); pump (40); }
        savePng (w.shot(), dir.getChildFile ("3 Matrix.png"));
    }
    if (what == "time" || what == "all" || what == "films" || what == "filmtime")
    {
        triad::ui::menusInsideWindow = true;
        TimeWindow w;
        const bool film = what == "films" || what == "filmtime";
        if (! film) savePng (w.shot(), dir.getChildFile ("5 Triad Time.png"));
        auto* length = findIn<juce::TextButton> (*w.e, [] (juce::TextButton& b) { return stitch::hintOf (b).startsWith ("How long, "); });
        if (! film && length != nullptr)
        {
            // A real click (the X pointer), so the window has the focus a menu needs to stay open.
            const auto at = w.e->localPointToGlobal (w.centre (*length).roundToInt());
            mockpointer::moveTo (at.x, at.y); pump (100);
            mockpointer::button (true); pump (60); mockpointer::button (false);
            for (int i = 0; i < 8; ++i) pump (40);
            if (auto* menu = openMenu (*w.e))   // the mouse over "4" bars
            {
                const auto over = w.e->localPointToGlobal (w.at (*menu, { 6.0f + 14.0f + 25.0f + 50.0f * 3.0f, 6.0f + 46.0f + 30.0f + 24.0f + 15.0f }).roundToInt());
                mockpointer::moveTo (over.x, over.y);
                for (int i = 0; i < 6; ++i) pump (40);
            }
            savePng (w.shot(), dir.getChildFile ("5a Triad Time - lengths.png"));
        }
        if (film && length != nullptr)
        {
            Film f (w, dir, "5 Triad Time");
            f.frame (10);
            auto* volume = findIn<juce::TextButton> (*w.e, [] (juce::TextButton& b) { return b.getButtonText() == "VOLUME"; });
            auto* timeTab = findIn<juce::TextButton> (*w.e, [] (juce::TextButton& b) { return b.getButtonText() == "TIME"; });
            if (volume != nullptr && timeTab != nullptr)
            {
                f.glide (w.centre (*volume), 14); f.frame (4);
                f.click(); f.frame (14);                                   // the VOLUME pattern, in its colour
                f.glide (w.centre (*timeTab), 10); f.frame (3);
                f.click(); f.frame (8);
            }
            f.glide (w.centre (*length), 16); f.frame (3);
            f.click(); f.frame (6);                                        // the length chooser
            if (auto* menu = openMenu (*w.e))
            {
                // Bars: 3, 5, 8, then Triplet and Dotted, back to Straight, and 4 bars.
                auto cell = [&] (int column, int row) { return w.at (*menu, { 6.0f + 14.0f + 25.0f + 50.0f * (float) column, 6.0f + 46.0f + 30.0f + 24.0f + 15.0f + 30.0f * (float) row }); };
                auto kindWord = [&] (int k) { return w.at (*menu, { 6.0f + 14.0f + 40.0f + 84.0f * (float) k, 6.0f + 22.0f }); };
                for (auto c : { std::pair { 2, 0 }, std::pair { 4, 0 }, std::pair { 7, 0 }, std::pair { 7, 1 }, std::pair { 3, 3 } }) { f.glide (cell (c.first, c.second), 7); f.frame (3); }
                f.glide (kindWord (0), 10); f.frame (2); f.click(); f.frame (6);
                f.still ("5b Triad Time - triplet bars.png");
                f.glide (kindWord (2), 8); f.frame (2); f.click(); f.frame (6);
                f.glide (kindWord (1), 8); f.frame (2); f.click(); f.frame (4);
                f.glide (cell (3, 0), 10); f.frame (3);
                f.still ("5a Triad Time - lengths.png");
                f.click(); f.frame (12);                                   // 4 bars: the grid now spans 4 bars
            }
            f.still ("5 Triad Time - 4 bars.png");
            f.glide ({ 600.0f, 200.0f }, 16); f.frame (12);
            f.save();
        }
    }
    return 0;
}
