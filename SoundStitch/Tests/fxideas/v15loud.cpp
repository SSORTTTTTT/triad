// V15: the louder, the brighter. The plugin's own pictures (FxAnim, as it is on the page) while the same hit comes again and again, a fifth louder every time
#include "v15.h"
#include "../../Source/FxEditor.h"
namespace v15
{
int louder (const juce::File& out, const juce::StringArray& args)   // v15loud|film or times|0 or 6|hundredths|width|colours|knobs 0..1 (-1: as they come)
{
    const char* names[] { "Reverb", "Convolve", "Distortion", "Saturation", "Compressor", "Clipper", "Flanger", "Phaser", "Chorus", "Hyper / Dimension", "Bode", "Delay" }; const bool film = args[1] == "film"; const bool one = args[2].containsAnyOf ("abcdefghijklmnopqrstuvwxyz"); const std::string alone = args[2].toStdString(); if (one) names[0] = alone.c_str(); const int from = one ? 0 : args[2].getIntValue(), n = one ? 1 : 6, delay = args.size() > 3 ? args[3].getIntValue() : 5, cw = args.size() > 4 ? args[4].getIntValue() : 444, ch = juce::roundToInt (cw * 138.0 / 246), rowH = ch + 36, W0 = one ? cw + 28 : 2 * cw + 42, H0 = 74 + (one ? 1 : 3) * rowH + 6; const float knobs = args.size() > 6 ? args[6].getFloatValue() : -1.0f;
    const d gap = .90, secs = 5 * gap; const juce::Colour c = v12::cC; Out o (out, one ? args[2].replaceCharacters ("/", "-") + " in the plugin" : "Louder is brighter " + juce::String (from / 6 + 1), W0, H0, delay, film); std::vector<d> stills; if (! film) for (auto& s : juce::StringArray::fromTokens (args[1], ",", "")) stills.push_back (s.getDoubleValue());
    int notes = 0; d loud = 0, percent = 0; juce::OwnedArray<ss::ui::FxAnim> anims; std::vector<std::unique_ptr<ss::Effect>> fx;
    for (int i = 0; i < n; ++i) { fx.push_back (ss::createEffect (names[from + i])); auto& e = *fx.back(); if (e.type == "Reverb") e.mode = 0; if (e.type == "Distortion") { e.mode = 0; e.params[0].value = .5f; } if (knobs >= 0) for (auto& q : e.params) if (q.name == "MIX" || q.name == "DRIVE" || q.name == "FEEDBACK" || q.name == "DEPTH") q.setNormalised (knobs); auto* a = anims.add (new ss::ui::FxAnim()); a->steppedForTests = true; a->setBounds (0, 0, cw, ch); a->notesPlayed = [&] { return notes; }; a->loudness = [&] { return (float) loud; }; a->show (&e, c); }
    const d step = 1.0 / 60; int frame = 0, lastH = -1; for (d t = -secs; t < secs - 1e-6; t += step)
    {
        const d tt = t < 0 ? t + secs : t; const int h = (int) (tt / gap); const d a0 = tt - h * gap; if (h != lastH) { ++notes; lastH = h; } percent = .2 * (h + 1); const d env = (1 - exp (-a0 / .006)) * exp (-a0 / .30); loud = std::pow (10.0, (-40 + 37 * percent) / 20) * env; for (auto* a : anims) a->advance (step);
        const bool draw = t >= -1e-6 && (film ? tt >= frame * delay / 100.0 - 1e-6 : frame < (int) stills.size() && tt >= stills[(size_t) frame]); if (! draw) continue; ++frame;
        { juce::Graphics g (o.im); g.fillAll (juce::Colour (0xff050506)); v12::word (g, one ? names[0] : "The louder, the brighter", R (16, 12, 400, 42), v12::hf (26), v12::lit (c)); const float x0 = (float) W0 - 420, w = 400; const d l = cl ((juce::Decibels::gainToDecibels (loud, -100.0) + 40) / 37); g.setColour (v12::W (.12)); g.fillRoundedRectangle (x0, 25, w, 6, 3); g.setColour (c.interpolatedWith (juce::Colours::white, (float) (.7 * l))); g.fillRoundedRectangle (x0, 25, (float) mx (3, w * l), 6, 3); for (int i = 1; i <= 5; ++i) v12::word (g, juce::String (i * 20) + " %", R (56, 18).withCentre ({ x0 + w * (float) i / 5 - 12, 48 }), v12::bf (13), v12::W (l > .2 * i - .03 ? .95 : .42), v12::M);
          for (int i = 0; i < n; ++i) { const int bx = 14 + (i % 2) * (cw + 14), by = 74 + i / 2 * rowH; { juce::Graphics::ScopedSaveState keep (g); g.setOrigin (bx, by); anims[i]->paintEntireComponent (g, true); } v12::word (g, one ? "" : names[from + i], R ((float) bx + 4, (float) (by + ch) + 5, 300, 24), v12::bf (16), v12::W (.80)); } } o.add();
    }
    return 0;
}
}
