// The factory presets' workshop (0.27.0; Thomas, 2026-12-27: "presets made with the in house effects where some are just basic mixers
// presets on each band and some incorporate the lfos being assigned to certain parameters in the effects"). Development only.
//   Triad Preset Kit list                              every built-in effect with its types and knobs
#include "../Source/PluginProcessor.h"
#include "../Source/Stitch/StitchFx.h"
#include <iostream>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 2 || juce::String (argv[1]) == "list")
    {
        for (const auto& group : StitchFx::groups())
            for (const auto& type : group.second)
            {
                StitchFx fx (type); fx.prepareToPlay (48000.0, 512); auto& face = fx.face();
                std::cout << "== " << type << " (" << group.first << "), types: " << face.modes().joinIntoString (", ").substring (0, 700) << "; default " << face.defaultMode() << "\n";
                for (int i = 0; i < fx.numKnobs(); ++i)
                {
                    std::cout << "   " << i << " " << face.fixedName (i) << (face.knobUsed (i) ? "" : " (not used)") << (face.knobTimed (i) ? " (timed)" : "") << ":";
                    for (float v : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f }) std::cout << " " << face.knobText (i, v);
                    std::cout << " | default " << face.knobText (i, face.defaultNormalised (i)) << " (" << juce::String (face.defaultNormalised (i), 3) << ")\n";
                }
                if (! face.spaces().isEmpty()) std::cout << "   spaces: " << face.spaces().joinIntoString (", ") << "\n";
                if (! face.extraWords().isEmpty()) std::cout << "   extra: " << face.extraWords().joinIntoString (", ") << "\n";
            }
        return 0;
    }
    return 0;
}
