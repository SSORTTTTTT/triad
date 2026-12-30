// Do songs from before still sound the same? OldSongs write <dir>, built from the older version: every built-in effect in every type with three settings, its saved state and what it plays. OldSongs compare <dir>, built from the newer one:
// loads those states and plays the same sound through them. (Built by hand: tools/oldsongs.sh.)
#include "../Source/Stitch/StitchFx.h"
#include <iostream>
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; if (argc < 3) return 2; const bool write = juce::String (argv[1]) == "write"; const juce::File dir (juce::String::fromUTF8 (argv[2])); dir.createDirectory(); constexpr int n = 3 * 48000; int files = 0, wrong = 0; double worst = -999; juce::String where;
    juce::AudioBuffer<float> in (2, n); { juce::Random r (5); for (int i = 0; i < n; ++i) { const double t = i / 48000.0; const float hit = (float) std::exp (-std::fmod (t, 0.25) * 12.0), s = 0.35f * (float) std::sin (juce::MathConstants<double>::twoPi * 110.0 * t) + 0.15f * (float) std::sin (juce::MathConstants<double>::twoPi * 1370.0 * t) * hit; in.setSample (0, i, s + 0.05f * (r.nextFloat() * 2 - 1)); in.setSample (1, i, 0.8f * s + 0.05f * (r.nextFloat() * 2 - 1)); } }
    const auto play = [&] (StitchFx& fx) { auto b = in; juce::MidiBuffer m; fx.setNonRealtime (true); fx.setPlayConfigDetails (2, 2, 48000.0, 512); fx.prepareToPlay (48000.0, 512); for (int at = 0; at < n; at += 480) { juce::AudioBuffer<float> part (b.getArrayOfWritePointers(), 2, at, 480); fx.processBlock (part, m); } return b; };
    juce::StringArray types; for (const auto& g : StitchFx::groups()) types.addArray (g.second);
    if (write) for (const auto& type : types)
    {
        const int modes = juce::jmax (1, triad::live::Face::make (type)->modes().size()); for (int mode = 0; mode < modes; ++mode) for (int k = 0; k < 3; ++k)
        {
            StitchFx fx (type); juce::Random r (1000 * mode + k + type.hashCode()); if (modes > 1) fx.chooseMode (mode); if (k > 0) for (int i = 0; i < fx.numKnobs(); ++i) if (! fx.face().knobToggle (i)) fx.moveKnob (i, 0.1f + 0.8f * r.nextFloat()); if (type == "Waveshaper" && k == 2) fx.chooseExtra (mode);
            juce::MemoryBlock state; fx.getStateInformation (state); StitchFx again (type); again.setStateInformation (state.getData(), (int) state.getSize()); const auto b = play (again); const auto name = juce::String (types.indexOf (type)).paddedLeft ('0', 2) + "-" + juce::String (mode).paddedLeft ('0', 3) + "-" + juce::String (k); dir.getChildFile (name + ".state").replaceWithData (state.getData(), state.getSize());
            juce::MemoryBlock d; const int late = again.getLatencySamples(); d.append (&late, 4); for (int c = 0; c < 2; ++c) d.append (b.getReadPointer (c), (size_t) n * 4); dir.getChildFile (name + ".sound").replaceWithData (d.getData(), d.getSize()); dir.getChildFile (name + ".txt").replaceWithText (type + " / " + (fx.face().modes().isEmpty() ? juce::String ("-") : fx.face().modes()[mode]) + " / " + juce::String (k)); ++files;
        }
        std::cout << type << std::endl;
    }
    else for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.state"))
    {
        juce::MemoryBlock state, sound; f.loadFileAsData (state); f.withFileExtension ("sound").loadFileAsData (sound); const auto name = f.withFileExtension ("txt").loadFileAsString(); const auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize()); const auto type = xml->getStringAttribute ("type");
        for (int round = 0; round < 2; ++round)   // as it was saved then; and saved again by this version, and opened once more
        {
            StitchFx fx (type); fx.setStateInformation (state.getData(), (int) state.getSize()); if (round) { juce::MemoryBlock again; fx.getStateInformation (again); state = again; } StitchFx last (type); last.setStateInformation (state.getData(), (int) state.getSize()); const auto b = play (last);
            const auto* d = (const char*) sound.getData(); int late = 0; std::memcpy (&late, d, 4); const auto* x = (const float*) (d + 4); double off = 0, all = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) { const double u = x[c * n + i], v = b.getSample (c, i) - u; off += v * v; all += u * u; } const double db = 10 * std::log10 (juce::jmax (1.0e-20, off / juce::jmax (1.0e-20, all))); ++files; if (db > worst) { worst = db; where = name; }
            if (db > -100 || late != last.getLatencySamples()) { ++wrong; std::cout << "DIFFERENT: " << name << (round ? ", saved again" : "") << ": " << juce::String (db, 1) << " dB, latency " << late << " and " << last.getLatencySamples() << std::endl; }
        }
    }
    std::cout << (write ? "written: " : "compared: ") << files; if (! write) std::cout << ", different: " << wrong << ", the furthest " << juce::String (worst, 1) << " dB (" << where << ")"; std::cout << std::endl; return wrong > 0;
}
