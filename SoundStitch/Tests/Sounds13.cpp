// V13: what the new sounds do, as files to listen to (the sounds that go in stay on this computer)
#include "../Source/Effects.h"
#include <juce_audio_formats/juce_audio_formats.h>
static juce::AudioBuffer<float> wavIn (const juce::File& f, double& sr) { juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f)); juce::AudioBuffer<float> b (2, 1); if (! r) return b; sr = r->sampleRate; b.setSize (2, (int) r->lengthInSamples); r->read (&b, 0, (int) r->lengthInSamples, 0, true, true); return b; }
static void wavOut (const juce::File& f, const juce::AudioBuffer<float>& b, double sr) { f.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> o (w.createWriterFor (new juce::FileOutputStream (f), sr, (unsigned) b.getNumChannels(), 24, {}, 0)); if (o) o->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
// --sounds13 <dir> <effect> <in.wav> : lines on stdin "name|mode|knob=value,knob=value"
int sounds13 (const juce::File& dir, const juce::String& effect, const juce::File& in)
{
    double sr = 44100; const auto src = wavIn (in, sr); std::string line; dir.createDirectory();
    while (std::getline (std::cin, line))
    {
        auto q = juce::StringArray::fromTokens (juce::String (line), "|", ""); if (q.size() < 2) continue; auto fx = ss::createEffect (effect); auto b = src; fx->typeChosen (q[1].getIntValue());
        if (q[1].endsWith ("old")) { auto t = fx->toTree(); t.removeProperty ("made", nullptr); fx->fromTree (t); }
        for (auto& kv : juce::StringArray::fromTokens (q[2], ",", "")) { const int k = kv.upToFirstOccurrenceOf ("=", false, false).getIntValue(); if (kv.contains ("=")) fx->params[(size_t) k].value = kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue(); }
        const auto t0 = juce::Time::getMillisecondCounterHiRes(); fx->process (b, sr); std::cout << q[0] << "  " << juce::String (juce::Time::getMillisecondCounterHiRes() - t0, 1) << " ms\n"; wavOut (dir.getChildFile (q[0] + ".wav"), b, sr);
    }
    return 0;
}
