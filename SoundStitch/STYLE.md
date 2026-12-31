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
- What is selected (903): From, To, Length (in the sound's colour) and Samples, four small columns at the foot of the waveform (`WaveView::drawSelected`). The title (862): no box, "Name this sound" until it has a name, a pen comes up under the mouse. Save (891) rises and slides down onto a line.
- A choice is a sign with its word under it (`drawChoiceSign` and `drawSignWord` in `Signs.cpp`, the pen in `SignPen.h`), all as large as Poly, Mono and Legato: 36 wide, words 18 (16.5 in Blend, where there is more to show). A waveform inside a sign: a thin outline, a little light under it, a line through its middle (`Pen::look`). All final, 26 Dec, 20:47:
  Poly / Mono / Legato 1018 (a light runs through, Mono is one line, Legato is a block, up, flat, down, standing still and chosen too, and runs by like notes under the mouse, slowly, with two lights) | Glide 1031 (two lines) | Cut off / Fade out 1063 (a cliff, a slope: what the echoes do when a note is let go) | MPE 1011, Pitch bend 831 | Auto tuning 811 (the tuning fork), As loaded 987 (it lands and bounces) | Soft clip, Normalize 966, Leave as is 1087 with the light of 1081 (the two lines fade away, the wave stays, light runs along it) | Ring A x B, AM, A x |B| 1009.
- In the bar below every word stands under its picture, Drag to DAW and Export too (`NightButton::under`). The main action is just called Export (1071).
- Off is called Leave as is. Percussive is gone: Auto tuning or As loaded; an old song with Percussive opens As loaded (it sounds the same). New sounds: the same two in the settings. MPE has no box; Pitch bend beside it is lit when all notes bend together, one slider under both. A click on Glide turns it off and back on.
- The menu over a selection is 35 % smaller than at first (977, `WaveView::editBarSize`); the marks on the waveform step aside for it.
- Loading a sound (956, `drawFolderSign`): a folder with an arrow; under the mouse it opens, the arrow bounces into it and the light with it.
- The Stitch sign (1052, `stitchIcon`): a kick and an 808, white; they come together, a dot of light joins them, a zap; the ripple and the sparks throw red and blue over them, slowly they turn purple, that stays, then they part.
- The logo (27 December, 1477 and 1475 in one; `nightui::drawMark`, `HeaderMark`): two beams meet in a ring of bars, the light runs in, the ring is empty until it is there, then a star bursts out of it like an explosion (440 thin rays, 74 long ones) and glows on for long, the light goes on as one beam with fine rays in it; by itself, every eight seconds. Always purple (`#dcb2fb` above, `#8240c2` below, `#bd73ea` together), whatever the colours are. No small ring, no dust, no equal beams. Its rays go as high as the bar. Under the mouse Thomas's figure pops up in its place.
- The standard colours are red, blue, purple (27 December); green, teal and gold are gone.

- Faders with motors (27 December, copied from Triad v26: `Source/Motor.h`, change it in Triad first): anything but the hand on it changes a fader (undo, redo, a preset, Randomize, Make legible, another colour, a double-click, a typed number), the value is there at once and the cap drives there, its number with it: a sixth of a second for a little, just under half a second for all of it, over by a hair. Taken on its way it stops in the hand; sent somewhere else it turns round where it is. A page that opens: they are simply there. In code: `Fader::place()` for a refresh, `go()` for a new value from here, `firstLook()` when it means something else now. The film: `--tour <folder> <wav> win8`.

- Windows (27 December): the same plug-in as a VST3, built by Visual Studio on GitHub (`build-sound-stitch-windows.yml`, on a push to the branch `sound-stitch-windows`; results on `ci-results-ss-windows`), its installer in `Windows/SoundStitch.iss`. Small letters must look as on the Mac: `Windows/PlainText.inc` goes into JUCE's text drawing while configuring. Keys are called Ctrl and Alt there (`SS_CMD`, `SS_ALT` in Ui.h). `--window <folder>` opens the real window and takes pictures of the screen.

## What goes over to Triad v26 (26 December 2026, his wish: every sign and every motif the two share looks the same)
`main` and `sound-stitch` merge without a conflict (tried on 26 Dec). No new `.cpp` file for Triad's `CMakeLists.txt`, only the header `SignPen.h`, which `Signs.cpp` and `NightIcons.cpp` include. What Triad already has since v25 and only gets better by merging: undo and redo, Prev and Next, the preset menu, the hints, typed values.

| In Triad | What it becomes |
|---|---|
| Effects' pictures | everything of V15 by merging; **hook up by hand** `FxAnim::tone` (the Filter's light: run `ss::Tones` over what the band puts out) and `LiveView::loudness` (EQ, Waveshaper, Multiband, Splitter follow the loudness) |
| Save preset (`saveButton`), the gear (Triad, Triad Time, Triad Split) | 891 and the turning gear: `ss::ui::FlatButton` with `icon = floppy` or `gear`, `bare = true`, instead of Triad's own `IconButton` |
| Loading a file (Convolve's My folder and Load your own, any folder) | 956: `drawFolderSign`, or `FlatButton` with `icon = load` |
| Any polarity or flip | `PolarityButton`, it swings over and back |
| Points or a stretch selected on the LFO page | the signs Cut, Copy, Paste, Duplicate, Delete, Fade in, Fade out over it (`drawEditSign`), in the colour of the band, small as in Sound Stitch; the right-click menu stays |
| What is selected or dragged (band edges, points) | small columns, a quiet word over its value, the important one in colour (903, `WaveView::drawSelected`) |
| Every word one can click (Bands, LFO, Matrix, Trigger, Inv, Lock ...) | lit like Prev and Next: `WordLights` and `drawLitWord` |
| Names one chooses between (the bands, the LFOs, the pages) | thin letters, 32, the chosen one grows to 46 and the others make room (792), smaller where there is no room |
| Two or three choices beside each other (triggers, routing, modes) | a sign with its word under it (`Segmented::signs`); new signs are mockups first |
| Names typed in (presets, LFO shapes) | no box; a quiet question until there is a name, a pen under the mouse (862) |
| Export or anything that is the main action | white, its colour only under the mouse |
| The header | Triad's own mark stays at the left and moves; under the mouse Thomas's figure pops up in its place (`nightui::drawFigure`), the same as in Sound Stitch |

(The mockup films are made with `--v12 <folder> "v15|Flanger|film|0"`, `"v15edit|film|0"`, `"v15names|film"`, `"v15icons|sets|film|0"`, `"v15icons|menu|film"`, `"v15signs|level|film"`, `"v15place|title|film"`, `"v15icons|grow|film"`, `"v15filter|film"`, `"v15loud|film|0"` and `"v15more|stitch|film|0"`; the menu's sizes: `--tour <folder> <wav> size`, every page: `... pages`.)

## V17 (29 December 2026)
| What | His pick | Where it is |
|---|---|---|
| Modes over the picture | 1510: one line, arrows, the one before, the chosen one large in colour, the next; it slides; no corner box. "On" at the far right | `ModeLine` (`Modes.h`) |
| All modes at once | 1514 / 1535: a click on the name, a black panel above it, one small moving picture per type. The chosen one only in colour, no corner box. The Filter's groups on top | `ModeSheet`, `drawModePicture` |
| Pictures of the types | EQ 1544, Splitter 1572, Multiband the five new ones, the Filter's small ones only a line and the sound under it. The little waveform in the corner of the Filter's large picture is gone | `Modes.cpp` |
| Small window in the Splitter | 1536: the same line and panel | `EffectCard` (`popped`) |
| Titles on the FX page, chooser, settings | 1538, 1527, 1529: a corner box round what is chosen | `drawCorners`, `SoundSign` |
| Tools of a selection | 1585: ten signs in two columns of five, Hide and Show, left or right in the settings. From, To, Length and Samples always in the middle of the waveform. A right-click opens the same tools; with nothing selected only Paste, Select all, Show all | `WaveView::EditBar`, `QuickBar` (`Ui.cpp`) |
| Presets | 1522 and 719 to 721: search, hearts, Favorites, real folders in folders, dragging, New folder, "Save this preset" with its folder. Nothing is deleted; Replace only after asking | `PresetBox`, `PresetNamer` |
| Multiband | 722 to 726: three lanes with a mode each. **Triad has the originals**: `MultiLanes.h` and `MultiLanesArt.h` are exact copies of v28 (01e8314) | `BandsView`, `namespace multiband` |
| Convolve | 739: "Mode" over "Preset", both in colour, own arrows | `EffectCard::followSpaces` |
| Names under the waveforms | 1586 to 1590: on Stitch, Blend, Instrument and in Advanced; the waveforms start right under the top bar | `SoundPanel::resizedNight` |

Trap: `MouseEvent::mouseWasClicked()` is false once the button was held for 0.3 seconds: use `wasClick (e)` (`Modes.h`).

Trap: a list that is also a global mouse listener hears every click twice. `PresetBox` has a small listener of its own (`Beside`), and
`Tests/V17.cpp` clicks with a real mouse (`peer->handleMouseEvent`).

## V18 (29 December 2026)
| What | His pick | Where it is |
|---|---|---|
| Glide and Legato | Legato switches Glide on. Glide leaves Poly and Mono as they are | `InstrumentStrip` |
| Titles on the FX page | 1597: no corner box any more (the settings and the chooser in Advanced keep theirs) | `SoundPanel` |
| Preset menu | 1598: "Presets only with" (all that are chosen) or "Presets with" (at least one); the signs of a preset also show what is in a splitter's bands | `PresetBox` |
| Swap | 1599: one order on every page. Old songs sound as they did | `Settings::turned()` |
| Stereo and Mono | 1601: two buttons of two rings and one ring, between Mix and Left and Right; no line on top | `RingSwitch`, `drawRings` |
| The menu of an effect | 1604: one row of signs; Replace opens every effect as a grid (1606), Copy to the other sounds | `RowMenu`, `drawRowSign` (`Modes.h`) |
| Dragging and Export | what is dragged is always 32-bit float at the DAW's rate, exactly what is heard. Export converts the same sound; at first WAV 32-bit float 48 kHz; 16 and 24 bit are turned down as a whole when they would clip | `renderForExport`, `atRate` |
| Volumes | matched before the effects, so an effect on one sound never changes the other | `matchDry` (`Engine.h`) |

Trap: a sound over 0 dB was cut when a song was saved (FLAC cannot hold it); such sounds are turned down for the file and up again when it is opened ("loud").
| A time with a note value | turning, dragging or scrolling goes from note value to note value, and stays straight, dotted or triplet (1609) | `Param::stops()`, `ArcKnob::stops` |
| Preset menu | stays open while presets are tried; Escape, the name on top or a click beside it closes it (1610) | `PresetBox` |
| The Convolve's spaces | 1611: the panel of the types, every space with its own small waveform, Load your own and My folder under them | `SpaceMenu` (`Modes.h`) |
| Hyper / Dimension | two effects in one: Rate, Detune, Unison 0 to 7, Hyper mix; Size, Dimension mix. Older songs keep the old one until a type is chosen | `class Hyper` |
| Chorus | 60 I, 60 II, 60 I+II: choosing one sets the knobs as the original goes | `class Chorus` |
| Preset menu | "Close" on the top right, as in Triad; the chosen preset has the same corner frame as its folder, and it glides to the next one | `PresetBox` |
| Picking an effect | in the + menu, in Replace and in the list of effects on the FX page the frame stands round the name under the mouse; the name grows a little and the frame comes in meanwhile. 10 px beside the word, 1.5 letters high, corners 4 + 0.16 letters long, line 2 px | `drawWordFrame` (`Modes.h`) |
| Frame around selection | Settings, On at first: every corner frame of the plug-in, or only the colour | `framesOn()` (`Modes.h`) |
| Long names | the preset's name on top slides by itself when it is too long; in lists it slides under the mouse. Edges fade | `drawSlidingName` (`Ui.h`) |
| Saving a preset | "Add folder" under the folders: names a new one and comes back, with what was typed and the new folder chosen | `PresetNamer::addFolder` |
| Waveshaper | the curves people know by name (Analog Clip, Soft Sine, Bass Shaper, Medium Curve, Hard Curve, Sinoid Fold, Digital Clip, Waveshaper), worked out exactly; DRIVE (-36 to 36 dB) squeezes the curve on show; the chosen one has the frame; a dragged point makes it a drawn one | `WaveshaperEffect::curveAt`, `ShapePicker` |
| Waveshaper: more shapes | 1692: six kinds, sixteen each (Basic, Soft, Hard, Fold, Steps, Uneven), all our own; the words over the grid turn its page; the name on top opens all of them, each small picture shows DRIVE going up and down (3.4 s). A shape's number is saved in songs: new ones only at the end | `Shapes.h`, `ModeSheet`, `drawModePicture` |
| Waveshaper: Curve, Color, Output | three pages of knobs, so there is never more than one row. Color: an EQ before the curve and the same one turned round after it (a shelf at 180 Hz, a bell anywhere, up to 18 dB), two points to drag. Clip Off, Soft, Hard at the very end: never over what Output says | `ColourView`, `WaveshaperEffect::process` |
| Chorus 60 I, 60 II, 60 I+II | 1681, 1694, 1695: wide waves of light on thin lying lines; two, five, two large with four slim quick ones | `sixties` (`FxLive.cpp`) |
| Chorus Classic, Wide | 1687 (moved here 22:28): a few wide waves of light on the thin lines | `lightWaves` (`FxLive.cpp`) |
| Chorus Vintage Classic, Vintage Wide | 1723 and 1740 (23:31, 23:39): a sea of light that comes closer: lines begin far away, thin and with small waves, and grow; Wide has fewer, far apart, with waves longer than the picture | `sea` (`FxLive.cpp`) |
| Every Chorus picture | swells with the sound (1746, 30 Dec 00:07): the louder, the higher the waves and the brighter their light | `swell`, `lit` (`FxLive.cpp`) |
| Hyper / Dimension | Classic and Wide: 1705, walls of light that stream out of an upright slit, on upright thin lines. Vintage Classic and Vintage Wide: 1679, the room of light on lying lines (swapped 22:50). Every knob has its own part | `standingRoom`, `hyper` (`FxLive.cpp`) |
| Phaser | 1701: the fan of light on the thin lines of an old screen, a warm lamp on top | `phaser` (`FxLive.cpp`) |
| Distortion | stays sharp, no lines over it (tried 1713 and 1714, 29 Dec): the types must be easy to tell apart | |
| Vintage (Chorus and Hyper / Dimension) | three knobs of their own: Drift (the pitch wanders), Wobble (an uneven tape), Warmth (fuller below, softer on top). They are also MADE another way than Classic and Wide, so they sound different even with all three at 0. Chorus: three lines a third of a turn apart, a slow and a quick wave at once (`strings`), nothing under 110 Hz is touched. Hyper: copies that are a little out of tune all the time instead of sweeping (`offTune`), and a Dimension of two lines that move against each other | `strings`, `offTune`, `aged` (`Effects.cpp`) |
| Delay | six types. Stereo and Ping-pong as before; Tape 1770 (three snakes on the squares, one for each head, the second twice as slow, the third three times), Reverse 1755 (Stereo's squares, backwards), Cloud 1759 (a ring that scatters), Analog 1771 (squares light up anywhere and blink away; TONE turned down: step by step 1772, lamps that warm the squares around them) | `Board`, `tapeSnakes`, `backwards`, `scatter`, `lamps` (`FxLive.cpp`) |
| Delay: Echo, Sound | two pages of knobs. Echo: Time, Feedback, Mix, Width and what only this type has (Tape: Spring, Wobble, Noise and the words 1 2 3 for its heads; Cloud: Diffusion; Analog: Wobble). Sound: Tone, Drive (Warm, Grit, Hard; Before or After the echo), Sample rate, Bits. With all of the new ones off, Stereo and Ping-pong are the same to the last bit | `DelayEffect` (`Effects.h`), `EffectCard::pageWords` |
| Delay: Sample rate and Bits | turned down, the picture gets coarser too (1776): larger and fewer squares, fewer steps of light, in every type | `Board::show` |
| Compressor | six types, each with a way of its own to listen, a speed and a colour: Clean (hears how loud it is, a moment before), Punchy (the hit comes through whole), Glue, Smooth (leans on the lows, lets go slowly), Tube (the louder, the harder; warm; holds on for seconds), Fast (catches the first wave, bites). Songs saved before V18 keep the old way | `class Compressor` (`Effects.cpp`) |
| Multiband: OTT | choosing it puts a lane's lines lower (hold -26, -28, -30, lift -41), as on the one everybody knows. Lines moved by hand stay. For Triad too: the numbers are in `multiband::holdFor`, `liftFor` (`Effects.h`), not in `MultiLanes.h` | `multiband::standLines` |
| Save preset with files included | a preset can carry its sounds along; the list says "with files"; Undo brings the sounds from before back | `savePreset`, `PresetBox` |
| Compressor: Smooth, Tube, Fast | one waveform for all three, fine needles that are white at the tip where they are held (from 1783). Fast 1783: cut off at once, what is cut flies away as sparks. Smooth 1786: between two cushions that give way. Tube 1790: the waveform inside a row of round tubes that glow and get shorter | `Needles`, `sparks`, `cushions`, `roundTubes` (`FxLive.cpp`) |
| Saving a preset | one word that saves (Save, or Replace). "Sound files: Included / Not included" is a question of its own, with a line that says what the chosen answer means; the last answer is remembered | `PresetNamer::Job::either` |
| Deleting a preset | only one's own: the pencil, Delete, a question, then it goes to the Trash | `askDelete`, `deletePreset` |
| The preset menu | three words: Everything, Sound Stitch, My presets; in My presets also All, With files, Without files. The one that is loaded is always there to see | `PresetBox::setWhose`, `setKind` |
| Tuning | whole semitones unless changed: a new Sound Stitch starts with it, a typed note follows it, no preset changes it, a song keeps its own | `SoundStitchProcessor::wholeSemitones` |
| Swap on the FX page | the sounds change places there too, with their colours, names and effects: the hit is always on the left | `EffectsPage::seat` |
| Order of types | new types are added at the end of `modes` (songs keep the number), `modeOrder` says in which order they are shown | `Effect::modeOrder` |
| Big pictures | painted beside the window's thread too, in step with the screen, sixty a second | `FxAnim::Hand` |
| Swap | each card has only its own waveform at once, nothing fades over anything | `WaveView::setOrder` |
| Small pictures | painted by threads of their own, up to fifty a second | `ModeSheet::Painters` |

Trap: what a picture keeps while it is drawn must be `thread_local`, and a file with such variables needs a `Carries` (`FxKit.h`), or a picture made on several threads loses them.

Trap: never stretch a small finished picture. `fine()` (`FxKit.h`) works the values out between the points and paints on the screen's own points, with a little noise against bands in the dark.


## V19 (30 December 2026)
| What | His pick | Where it is |
|---|---|---|
| Matched loudness | 1793: two bars that come to the same height, in the row of icons under each sound: this one becomes as loud as the other, to the ear and with its effects. Its volume moves, nothing else; one step in Undo | `MatchButton`, `matchLoudness`, `ss::loudness` |
| Linked widths | 1798: a chain at the width in Advanced; closed, both widths move together and the slider has both colours | `LinkButton`, `Settings::widthLinked` |
| MUTATE | 955 and his text of 07:23: the helix left of Save makes a new version of the preset that is open, always from the original or from what was changed by hand since. The same effects, never the cuts, the key or the volumes. Made on a thread of its own, put in as one step in Undo, saved by itself | `mutateLater`, `Mutation.cpp`, `MutateMenu.cpp` |
| How the knobs move | a rule for every knob: how far, where it has to stay, which way Soft to Harsh pulls it. A version that is much louder or quieter than the one before is thrown away and another made | `ruleFor`, `roomFor`, `hardness` |
| New sounds | of the same kind as the one before. One's own files are never replaced or used unless "Use my own files in the set" is on; the line under the buttons says so. An empty side gets one of the set | `anotherSound`, `kindOf` |
| The set | twenty kicks and twenty 808s, made from scratch by formulas: no audio files, nobody else's sounds. Never change one that is there, mutations keep only its name; new ones go to the end | `SoundSet.cpp` |
| The lights | Triad's thirty-six, Glimmer at first, Settings: Lights when mutating. On the FX page the rows that changed, on the other pages the sound they belong to; what is locked never | `lightUp`, `MutateLights.cpp` |
| Mutations | a tab of its own in the preset menu, once there is one, a folder for each day, the newest first; every tab says how many there are. Prev and Next leave them out unless one is open | `PresetBox::setWhose (3)`, `ownFolders` |

Trap: `juce::Random` with seeds that lie close together starts with the same numbers: mix the seed first (`beginMutation`).
Trap: `MutateArt.h`, `MutateStage.h` and `MutateLights` came from Triad (its Source, 0.30.0). A change to the lights belongs there first.


## V20 (30 December 2026)
| What | His pick | Where it is |
|---|---|---|
| Larger words | his five marked pictures (30 Dec, 14:00): the names of every slider as large as "Soft clip" (18), their numbers 16; the words at the lines in the waveforms 15; the tabs 18; a sound's name 23, its note and semitones 16.5 and 15.5, its volume shorter with the dB under it; the names and numbers of Advanced stand together in the middle over their line (1827); Balance, Mix and Output 40 % larger; the words on the knobs of the effect pages 20 % larger | `Fader::valueSize`, `Fader::under`, `SoundPanel`, `AdvancedStrip`, `ExportBar` |
| What stays | "keep everything that doesn't have a modification on it the same size, especially the waveform windows" (14:24): the window is 1440 x 1128 (Advanced) and 1440 x 996 (Simple), as in V19 | `AdvancedStrip::height` |
| Match | 1795: one button in the bottom bar, two bars and its word. The quieter sound comes up to the louder one, never the other way round; by what one sees on the waveforms (the loudest 40 ms). Not there with one sound only | `MatchButton`, `matchLoudness`, `ss::loudest` |
| The waveform and its volume | a sound's waveform is as high as the sound is loud: it grows and shrinks with its volume | `WaveView::setGain` |
| The bottom bar | 1814: Match, Swap; Balance or Mix; Output; Ring A×B, AM, A×\|B\| (in Blend); Soft clip, Normalize, Leave as is; Auto name, Drag to DAW, Export. No name field. Export, Drag, Match and Swap as bright as the preset signs (.82) | `ExportBar`, `NightButton::solid` |
| Auto name | 1825: a switch in two lines, purple when on, a light goes through its letters. Off: "Sound Stitch 01"; Export asks for a name anyway | `autoNameAlways`, `autoLight` |
| Swap on the FX page | over Preview, 10 % smaller than it was | `PluginEditor::placeSwap` |
| Instrument | 1816 and 1828: the names of the sounds, the envelope, Poly to Glide, Cut off and Fade out, the tuning. The four values and how Glide slides are under carets, each a sheet of its own over the waveform. Pitch bend and MPE are in the settings, last row | `InstrumentStrip::openDrop`, `Settings.cpp` |
| The FX page | 1818: in thirds; the shelf 7 x 3, closer together and lower | `EffectsPage`, `FxShelf.cpp` |
| The Delay | Echo 1872 and Sound 1867 (squares, they move by themselves, no frame), the heads of the tape 1868, Drive modes 1862, Drive position 1844. Added by hand it opens at 1/4 | `drawPageSign`, `drawTapeHead`, `drawDirtSign`, `drawPlaceSign`, `freshEffect` |
| Pitch in the Delay | whole semitones, -24 to +24, only the echoes. 1876: its switch is seven squares under the number. Off: the knob dim, the squares straight across, they blink away. On: purple, and the more semitones the steeper they climb, or fall under 0. Turning the knob switches it on | `drawPitchSign`, `pitchedCopy`, `knobQuiet` |
| The Chorus | choosing a type moves no knob. 60: the speed the number shows is the real one. Old songs keep theirs | `ChorusEffect::speedAt` |
| Delete sound | last in the right-click menu of a waveform; Undo brings it back | `WaveView::onDelete`, `clearSound` |
| Copy to | the other sounds, and every band of every splitter there is; from inside a band too. No splitter into a splitter | `ChainView::menuFor`, `RowMenu` |
| From, To, Length, Samples | black only behind the words | `WaveView::drawSelected` |
| The set | the 808s start from C1, the kicks stay as they were (G1). Everything new is made in C. A mutation of V19 keeps its 808 on G1: only the new ones are kept with `in="C"`. In every key an 808 of the set stands between C1 and B1 | `soundset::make`, `keyTarget` |

Trap: from FX to Stitch the window keeps its size, so nothing lays it out again: what moves between pages is placed in `showTab`.
