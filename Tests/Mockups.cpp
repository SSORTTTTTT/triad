// Mock-ups drawn by Triad's own code (Thomas: "mockups first, drawn by the plug-in's own code, then build after my OK").
// TriadMockups <outDir> <what>: the real window in a chosen state, saved as PNG at twice the size (Retina).
// Needs a display (on Linux: Xvfb). No DAW, no plug-ins: the slots show names as a mock-up would.
#include "../Source/PluginEditor.h"
#include "../Source/Stitch/StitchBridge.h"
#include <iostream>

namespace
{
void pump (int ms = 80) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
void savePng (const juce::Image& im, const juce::File& f)
{
    f.getParentDirectory().createDirectory();
    f.deleteFile();
    juce::FileOutputStream o (f);
    juce::PNGImageFormat().writeImageToStream (im, o);
    std::cout << "  " << f.getFullPathName() << "  " << im.getWidth() << "x" << im.getHeight() << std::endl;
}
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
struct Window
{
    TriadProcessor p;
    std::unique_ptr<TriadEditor> e;
    // Three bands like the CI's preview: 250 Hz and 2.5 kHz, slots with names, band 2's mix at 80 %.
    Window()
    {
        p.prepareToPlay (48000, 512);
        for (int s = 1; s < 3; ++s) p.addSlot (0);
        p.addSlot (2);
        p.setSlotMix (0, 1, 65);
        p.setSlotMix (2, 0, 30);
        if (auto* mix = p.parameters.getParameter (TriadProcessor::bandMixID (1))) mix->setValueNotifyingHost (mix->convertTo0to1 (80.0f));
        if (auto* vol = p.parameters.getParameter (TriadProcessor::bandGainID (2))) vol->setValueNotifyingHost (vol->convertTo0to1 (-3.5f));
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
                    strip->getRow (s).update (bands[(size_t) b][(size_t) s], (int) bands[(size_t) b].size());
    }
    juce::Image shot (float scale = 2.0f) { return e->createComponentSnapshot (e->getLocalBounds(), true, scale); }
};
}

int main (int argc, char** argv)
{
    if (argc < 3) { std::cout << "TriadMockups <outDir> <what: bands>" << std::endl; return 1; }
    juce::ScopedJuceInitialiser_GUI gui;
    // Sound Stitch's colours as STYLE.md gives them (first, second, together): the accent is "together", purple.
    stitch::setSoundColoursForTests (juce::Colour (0xffe4574e), juce::Colour (0xff5fb3d9), juce::Colour (0xffb466e0));
    const juce::File dir { juce::String (argv[1]) };
    const juce::String what (argv[2]);
    for (int variant : { 0, 1 })
        if (what == "bands" || what == "all" || what == (variant == 0 ? "bandsA" : "bandsB"))
        {
            BandStrip::stitchVariant = variant;
            Window w;
            w.names();
            savePng (w.shot(), dir.getChildFile (variant == 0 ? "1A Bands.png" : "1B Bands.png"));
        }
    return 0;
}
