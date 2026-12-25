# Sound Stitch: the look and the rules, for Triad and Bands

Read this first when Triad or Bands get the look of Sound Stitch (Thomas, 25 Dec 2026). Everything named here is code on the
branch `sound-stitch`, folder `SoundStitch/`. No screenshots are needed: `SoundStitchTests --v12shots <folder> tabs` draws
every page, `each` every effect, `menus` the menus, `settings` the settings, `everyknob-Reverb` a film of one effect.

## What Thomas wants, always
- **Less text.** No explanations on the page, no captions that say what is visible anyway.
- **No light behind words or buttons.** Only the word or the icon itself lights up, in the colour it belongs to.
- **No boxes, frames or divider lines** round controls. Space and brightness group things. Boxes only behind pictures and waves.
- **Easy to read.** Quiet words are grey, what is chosen or under the mouse is white or in colour.
- **Nothing copied** from other plug-ins (code, pictures, layout). Others are references for a mood only.
- **Mockups first, then code.** Only the part he asked about, numbered, drawn by the plug-in's own code. Films show the mouse,
  drop-downs open. No white circle where the mouse presses: he took it for part of the design.
- **Pictures**: slow, ambient, sharp at every size, not too bright. No beat behind the filter, no Northern lights, no smoke rings.
- **Installers**: only the newest in his folder, the one before goes to `OLDER VERSIONS`. Nothing is ever deleted.
- His own sample files never go into the repository (it is public).

## Colours
| | |
|---|---|
| Page | `#050506` |
| Box behind a picture or wave | `display()`, about `#08080a`, corners 14 |
| Menus and the settings | `menuBack()`, `#131318`, corners 14 (settings 18) |
| First / second / together | `#e4574e` red, `#5fb3d9` blue, `#b466e0` purple |
| Words | white; quiet words white at 45 to 60 % |

They are chosen in the Settings (`nightColours()`: background, panels, knobs, displays, grid lines, text, accent). Never write a
colour into a page: ask `paper()`, `gridInk()`, `accent()`, `display()`, `menuBack()`, `menuLit (colour)`.
A two-sided slider is red on its left, blue on its right.

## Type
Inter: `light()` for names of effects and headings, `body()` for the rest. (Eleven others were shown on 25 Dec; no choice yet.)

## Controls (`Source/Ui.h`, `Source/Caps.cpp`, `Source/Solid.h`)
- **Knob** = `ArcKnob`, drawn by `nightui::drawKnob`: a turned metal cap seen from slightly above, light round it only as far as the
  value, name above, value below. The cap is rendered once per size and kept; only the light is drawn anew.
- **Slider** = `Fader`: a mixing-board cap with metal ends (`drawFaderCap`) over a thin line of light. Size 3: cap 14, line 3.2.
- **Under the mouse**: a knob grows by 18 %, a cap by 22 %, and lights up only a little (`knobGrow`, `capGrow`). Approved, keep.
- Double-click: back to default. Right-click: menu.

## Menus (`Look`, `question`, `say`, `menuPicture`)
Dark, round corners, no edge, no lines between the items. Only the word under the mouse lights up, in the colour of its sound
(`menuColour()` right before a menu opens). Types of an effect: an arrow left and right of the name, a click on the name opens the list.
All of Sound Stitch's drop-down menus go over to Triad and Bands.

## Effects page (the model for Triad's Matrix)
A list on top (`ChainView`: dot = on/off, icon, name, type, grip to drag, a plus to add), below it the chosen effect (`EffectCard`):
icon, name, "on Sound A", knobs on the left in at most two rows, then two windows of the **same size in every effect**: the picture
and the wave before and after. Icons: `fxart::drawIcon`, 24 x 24 line art as text in `FxArt.cpp`.

## The effects' pictures (`FxLive.cpp`, `FxArt.cpp`)
One small stage of 246 x 138. Every knob does its own thing to the picture. Under about 15 ms a frame. Approved: all 16 distortions,
Reverb (Room, Hall, Plate, Space), Convolve = the pool in a dark room, Delay, Phaser, Flanger, Chorus, Bode, Hyper, Compressor, Saturation, Filter = an even, dark tint with slow
clouds under the line. The line has a soft edge, no steps. Icons: Reverb = only rays, Convolve = a hazy beam onto water that glints
and sparkles.

## Settings (`Settings.cpp`)
Tabs Sounds and Additional colours, New sounds stacked, Random, Make legible, presets.

## The plan for Triad and Bands
1. Triad: mockups of the first page, then the LFO page, then the Matrix laid out like the effects page above. Keep the parts of the
   layout he likes, make them easier to read. Build after his OK.
2. The menus everywhere.
3. The effects as Triad's own. **Mind:** in Sound Stitch an effect gets the whole sound at once (`Effect::process` on the full buffer,
   it may even make it longer). Triad runs live, block by block. So each effect needs a live form first: its memory kept between
   blocks, knobs that may move during a block, no waiting, no new memory while playing. Start with Filter, Distortion, EQ and Delay;
   Convolve and the reverbs are the largest. Compare each with the version here on the same sound.
4. Their knobs can be moved by the LFOs and the Matrix, inside the plug-in only. No automation from the DAW.
5. Bands last. How the bands are seen stays as it is; knobs, menus and effects come over. Icons that move: later.

One copy: move what is shared (`Ui`, `Caps`, `Solid`, `NightIcons`, `FxArt`, `FxLive`, later the live effects) into a folder both use,
rather than copying it. Only one chat at a time changes it.

## Traps
- The Mac's compiler refuses `{ double }` into `float`; g++ lets it through. Check with clang before pushing.
- A commit to the branch builds the Mac installer (about 15 minutes); `[skip ci]` in the message skips it.
- Give new knobs to an effect at the end of `params`, or older presets load the wrong values.
