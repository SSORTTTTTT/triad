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

## The picks of 26 December 2026: all final, for Triad v25 as well
Built and tested in Sound Stitch V14 (branch `sound-stitch`; first called V13, renamed on 26 December 2026). Triad compiles these files as they are, so it takes them over by
merging, not by copying. **Three new files go into Triad's `CMakeLists.txt`:** `Source/Signs.cpp`, `Source/Hints.cpp`,
`Source/PresetBox.cpp` (`Ui.cpp` needs the first two to link).

| What | His pick | Where it is |
|---|---|---|
| Undo and redo, **everywhere there is one** (top bar, LFO page, shapes) | 350 "Big tip, short tail"; the light runs through the line, purple once on a click, nothing glows behind it | `nightui::drawSign (g, centre, true, -1 undo / 1 redo, scale, hover, tHover, tClick, alpha)` in `Signs.cpp`; how it is driven: `NightButton` in `Ui.cpp` (60 pictures a second only while it moves; 0.5 opacity when there is nothing to undo) |
| Previous and next preset | 372: the words **Prev** and **Next**, no arrows. A little smaller than the preset's name (13.5 to 17). Hovered: slides a little its way, 13 % bigger, a light runs through the letters. Clicked: purple | `nightui::drawStepWord` in `Signs.cpp`, driven by `NightPresetBar` in `Ui.cpp`. There the new name also slides in and the dot glides over (`show`) |
| Preset menu | 300 "Folders beside the presets": folders left, their presets right, icons of what is in them at the end of each row, the page behind goes darker | `PresetBox` (`open (folders, current)`, `onPick`). It knows nothing about Sound Stitch: give it any folders and names. Icons are names for `fxart::drawIcon` |
| Hints, over anything one can click and over waveforms | 304 "Only the word": two to five words, no sentence, no frame; keys in grey beside it; behind it the same black as the area it is on | `Hints` (one component over the whole window), `setHint (component, "Undo", "Cmd Z")`. The old tooltips stay in the code: `inFewWords` turns each into its short form, so **add Triad's own sentences to that table**. The JUCE tooltip window is switched off with `Tips`. **The black behind it is the area's own:** the page's by default, the menus' slightly lighter one inside anything marked with `onMenu (component)` (the settings are); mark Triad's settings and pop-up windows the same way. Over something large (a waveform) it waits 0.9 s, stands at the mouse and is said once |
| Typing in a value, on every knob, slider and arrow | the same letters as the hints, no frame, the same black behind, the number takes its colour while it is chosen | `typeLook (editor, colour, justification, behind)` in `Hints.cpp`; `ArcKnob` and `Fader` do it already. Do it for every `juce::TextEditor` in Triad too (names, search, BPM, Hz) |
| How a hit moves the Distortion's picture | Tube, Soft Clip, Hard Clip 10; Diode 1 9; Diode 2 5; Linear Fold 9; Sin Fold 7; Zero-Square 6; Downsample 7; Asym 9; Rectify 86; Sine Shaper 16; Stomp Box 53; Tape Sat. 22; Overdrive 42; Soft Sat 26 | built into `FxLive.cpp` (`distortionWay`). **Triad has to say how loud it is**: set `FxAnim::loudness` (0 to 1) next to `notesPlayed`, otherwise 10, 42 and 26 only move on their own now and then |
| Every effect on the page while none is open | 297: icons in rows, dragged onto a plus sign; a click on the plus still opens the list | `FxShelf`, `EffectsPage` in `Panels.h`. A model for Triad's Matrix or for the effects of a band; it is tied to `ChainView` |
| Before anything is loaded | 295: light from above, slowly brighter and dimmer | `OpeningLight` (needs only a colour and a word) |

Not wanted: metal arrows, objects (crystals, thorns, stars) in Rectify, any box with a sentence in it.
**Next, not decided yet:** one new font for Triad and Sound Stitch, the Sound Stitch logo, the icon of Stitch.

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
- Double-click: back to default. Right-click: type the value (looks like the hints, see above).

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

## V15 (26 December 2026, for later; Triad v25 stays with what is above)
- Every word one can click behaves like Prev and Next (`Source/WordLight.h`, drawn by `drawLitWord` in `Signs.cpp`): a bit larger under the mouse, a light through its letters, its colour once on a click. In the left half of the window it goes to the left, in the right half to the right.
- Every control has a hint of a few words (`hintByName` in `Hints.cpp`; `Tests/V15Ui.cpp` fails if one has none).
- An effect dropped on a plus opens its page when it has landed. Right click: Remove this effect, Reset effects. The word Reset stands beside how many effects there are.
- Sound A, Sound B and Stitch in the strip: thin letters (`heading`), 32 high, the chosen one grows to 46 and the others make room (395 and 396 together: 792. 52 looked too large and cartoonish to him). Over the lists on the FX page: the same letters, 30.
- **The louder, the brighter, every picture** (`LoudLight` in `FxLive`, `LiveView::light` for the Multiband, the Splitter, the EQ and the Waveshaper): from -40 dB to -3 dB every percent of loudness is a percent of light, the knobs that matter (Mix, Drive, Feedback ...) decide how bright the loudest is, and over 1 the colour goes towards white. Quiet: white turns into the colour first, then all of it gets darker. Nothing plays: a middle light.
- A hit moves every picture, his picks: Flanger 432 (a lens bulges out), Phaser 453 (solid rays), Chorus 462 (the waves swell), Hyper 493 (every line splits into three; nothing in the middle), Bode 517 (light runs from left to right), Compressor 565 (a press comes down), Multiband 581 (the sound runs through), Saturation Tape 604 (the tape rushes on), Clipper 629 (one wave, pressed flat), Saturation Tube 655 (its spots bend out of shape), Transformer 674 (the field runs on), Chorus Wide 772 (the same waves pulled out long; Classic keeps 462). The EQ gets none: its picture is the sound itself. The Delay's Stereo stays as it is.
- The Filter's light (733) comes up from below with the sound: the lows at the left, the highs at the right (`Tones`: eight places from 45 Hz to 11 kHz, measured on the audio thread), the louder the higher and the brighter. In its corner the sound itself comes in.
- Over a selection (710 and 401): eight signs that do what they stand for under the mouse (`drawEditSign`), the name under each (18 high), lit like Prev and Next; no box, the wave steps back behind them. What is cut, copied or new is in the colour of the sound one edits: Sound A's, Sound B's, the combined sound's (781 to 783; always purple is out).
- The Delay's Ping-pong (757): a ball of light jumps from wall to wall. Its Stereo keeps the squares.
- Export is white and takes its colour only under the mouse. The gear turns to the right a little, the polarity's wave swings over and back. Names of sounds and the title: letters drawn by hand (`drawLitWordAt`), as fine as Prev, Next and Swap. Marks on a waveform: 12.5, sentence case, bright, on a dark field, over every line.
- **For Triad v26, once V15 is final:** `main` and `sound-stitch` merge without a conflict (looked at on 26 Dec). What Triad has to hook up by itself: `FxAnim::tone` (the Filter's light: run `ss::Tones` over what the band puts out) and `LiveView::loudness` (EQ, Waveshaper, Multiband, Splitter follow the loudness); `notesPlayed` and `loudness` are there already.
- What is selected (903): From, To, Length (in the sound's colour) and Samples, four small columns at the foot of the waveform (`WaveView::drawSelected`). The title (862): no box, "Name this sound" until it has a name, a pen comes up under the mouse. Save (891) rises and slides down onto a line.
- A choice is a sign with its word under it (`drawChoiceSign` and `drawSignWord` in `Signs.cpp`, the pen in `SignPen.h`), all as large as Poly, Mono and Legato: 36 wide, words 18 (16.5 in Blend, where there is more to show). Poly 851, Mono one single line with the same light, Legato runs by like notes with that light in it (1017), Auto tuning is the tuning fork (811), Pitch bend 831. A waveform inside a sign looks like 872: a thin outline, a little light under it, a line through its middle (`Pen::look`).
- Off is called Export as is. Percussive is gone: Auto tuning or As loaded; an old song with Percussive opens As loaded (it sounds the same). New sounds: the same two in the settings. MPE has no box; Pitch bend beside it is lit when all notes bend together. A click on Glide turns it off and back on.
- To be picked, sent on 26 Dec at 19:05: the Stitch sign 921 to 950 (872, 878, 871, 873, 880 stay in the running), the folder 951 to 960, Soft clip / Normalize / Export as is 961 to 970, the size of the menu over a selection 971 to 980 (`WaveView::editBarSize`), As loaded 981 to 990, Glide 991 to 1000 (and 821, 829), Ring / AM / A x |B| 1001 to 1010 (and 844, 849), MPE 1011 to 1016, Poly / Mono / Legato 1017 and 1018, the header 1021 to 1023 (the beams stay at the left and move, his figure comes out, larger, under the mouse: the company's logo). Until then the plugin shows 961, 981, 821, 844, 1011. All in `Tests/fxideas/v15j.cpp` and `v15k.cpp`.

(The mockup films are made with `--v12 <folder> "v15|Flanger|film|0"`, `"v15edit|film|0"`, `"v15names|film"`, `"v15icons|sets|film|0"`, `"v15icons|menu|film"`, `"v15signs|level|film"`, `"v15place|title|film"`, `"v15icons|grow|film"`, `"v15filter|film"`, `"v15loud|film|0"` and `"v15more|stitch|film|0"`; the menu's sizes: `--tour <folder> <wav> size`, every page: `... pages`.)
