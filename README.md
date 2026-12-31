# Triad — multiband effects host

Version 0.15.0 ("Triad v14") for Thomas Ross. Split your sound into up to 10 bands and run a chain of as many VST3 or Audio Unit effects as you like on each band, FL Studio mixer style, with a mix knob on every slot, a mix and volume on every band, and LFOs you draw on a grid to move them in time with your song.

**This package is source code.** `Build-Mac.command` compiles the Apple Silicon AU and VST3 of **Triad**, **Triad Time** (its time / volume gate as a plug-in of its own) and **Triad Split** (split mode: one band per mixer insert or track) and wraps them in one standard macOS installer package (`Installer/Triad-v32-0.32.0-macOS-AppleSilicon.pkg`). DAW validation on your Mac is still required.

## What it does

Three tabs at the top: **BANDS**, **LFO** and **MATRIX**.

### BANDS

- **Bands you can add while working.** Triad opens with 3 bands (crossovers at 250 Hz and 2.5 kHz). Press **+ BAND** or double-click the frequency display to split a band right there, up to 10 bands. Remove a band with the **×** on its strip, or right-click its area (or a divider) on the display.
- **Live spectrum** behind the bands, with **IN** and **OUT** level meters beside it.
- **Up to 120 frames a second** (new in 0.9.0): everything that moves (meters, spectrum, the LFO playhead, the knobs' LFO dots, and dividers, slopes and band edges your DAW automates) follows the screen: 120 frames a second on a ProMotion screen while the computer keeps up, stepping down to 60 when frames come late, drawing takes long or Triad's CPU meter is above 75% (and trying 120 again a few seconds later). Playheads and LFO dots glide between the audio's updates instead of stepping. The cached parts of the display and the LFO grid are drawn pixel for pixel, so they stay sharp at every window size.
- **Latency and CPU meters** (new in 0.5.0), beside IN and OUT. **LAT** shows the delay Triad reports to your DAW: green at 0 ms (safe to sing or play through), amber when an effect adds latency, red above 10 ms; hover it to see each band's latency and the effects in it, and all of them added up. Bands play side by side, so the slowest band sets the total (two effects in one band add up; effects in different bands do not). **CPU** shows how much of each audio buffer's time Triad needs. Each band strip shows its own latency, and each effect that adds latency gets a small badge on its slot (e.g. "1.5ms").
- **LIVE** (new in 0.5.0, above the meters): for recording through Triad. Every effect that adds latency is passed by (its slot shows "LIVE OFF") so Triad adds none; switch it off again for mixing. Saved with the project.
- **Draggable crossovers.** Drag any divider; double-click one to reset it; arrow keys adjust a focused divider. Click a strip's start/end frequency to type one (`250`, `2.5k`).
- **Slope dot on every divider** (new in v4): drag it **up for a soft slope**, where the effect blends into the neighbouring bands, or **down for a hard cut** right at the crossover. Its readout shows the slope, from **6 dB/oct** (softest) to **96 dB/oct** (hardest), 24 by default. 54 to 96 dB/oct (new in 0.4.1) are near-brickwall cuts: at 96 dB/oct a band is already about 96 dB down one octave past its edge, so it barely touches the next band (steeper cuts ring a little more around the crossover, as any steep filter does). Click the readout to pick from a list (6–48, then the harder cuts), double-click the dot to reset, or use the up/down arrow keys. Each band is drawn as its own coloured curve, so you can see how far each band reaches into the next. With no effects loaded the bands still add back to your original sound at every slope. Slopes are DAW-automatable and saved with projects and presets.
- **Copy band state / Paste band state** (new in 0.4.1): in a band's **...** menu, or right-click anywhere on the band (its strip, or its area on the display). Copy takes the band's whole chain — effects with their settings, slot mixes, LFOs and routes, Band Mix and Volume; Paste puts it on another band (replacing that band's chain), also in another Triad in the same project. The band's frequency range stays as it is.
- **The bands' look** (new in 0.31.0): each band has a large number with its range beside it, then **Mute**, **Solo**, the lock and the three dots. Every effect is a line: the dot turns it on and off, its name with who made it, how much of it one hears, and a small fader. A light stretch on the line shows how far an LFO moves it. With the mouse on the line the LFO's button slides in. The corners round a band can be turned off: Settings, More settings, **Corners on bands**.
- **PRE** (new in 0.7.0): a chain of effects on the whole sound **before** it is split into bands, for effects that need the whole voice: pitch correction (Auto-Tune), a de-esser, a gate, a first EQ. Its strip always stands left of the bands (since 0.31.0): press **Pre** to go there and press it again to come back, or pull the bar under the bands; it works like a band's chain (slots, mix knobs, LFOs, links to knobs, copy / paste plugin state, drag to reorder) without band mix or volume. Its latency comes first and adds to every band's. A small number beside the word says how many effects are in there.
- **POST** (new in 0.7.0): the same, **after** the bands come back together: a limiter, a bus compressor, a final EQ or reverb on the whole sound. Its strip comes last, right of the bands: press **Post**, or pull the bar. Total latency = PRE + the slowest band + POST.
- **PRE and POST in the LFO and MATRIX tabs** (new in 0.7.0): the LFO tab has a **PRE** chip before band 1 and a **POST** chip after the last band, with the same LFOs, shapes, lengths, **+ ROUTE TO...** (slot mixes and every knob inside their effects) and **LEARN** as any band; the MATRIX tab shows a PRE panel first and a POST panel last.
- **All dividers at once** (new in 0.7.0): in any slope list (click a slope readout) or a band's right-click menu: **All dividers: hard wall (96 dB/oct)**, **default (24)** or **soft (6)**. Each slope in the list also shows how much later the sound right at that divider comes out (the crossover's phase): at 250 Hz about 11.6 ms at 96 dB/oct and 1.8 ms at 24; at 2.5 kHz 1.2 ms and 0.2 ms. For singing through Triad, keep dividers that sit in the voice's lower notes at 24 dB/oct or softer.
- **MUTE on every band** (new in 0.8.0): the button at the bottom of each band strip silences that band, so you hear only the others (its effects keep running, so unmuting is instant). Automatable in your DAW ("Band N Mute"), saved with projects; a band keeps its mute when bands are added, removed or moved.
- **Triad Time, built in** (new in 0.8.0): Triad's own effect, at the top of the effect list (**BUILT IN: Triad Time - Thomas Ross**). See *Triad Time* below.
- **Copy plugin state / Paste plugin state** (new in 0.6.0): in an effect's arrow menu. Copy takes the effect with every knob as it is (and its slot mix); Paste puts it into another slot, in any band or another Triad: onto the same effect only its settings change, onto another effect or an empty slot the copied effect is loaded there. The band's **...** menu has "Paste plugin (name) into a new slot".
- **Drag effects up and down** (new in 0.6.0): press an effect's row and drag it to another place in its band; the others make room. Its mix knob, LFO and links go with it.
- **Undo / Redo** (new in 0.6.0): the two arrows left of the settings gear step back and forward through your changes: effects loaded, replaced, removed, moved or pasted, mixes, volumes, crossovers and slopes, bands, LFOs and links, presets, and knobs you turn inside the effects' own windows (up to 100 steps). Effects that are still there stay loaded and keep their windows open; only their settings go back. A project opened by your DAW starts a fresh history; LIVE is not an undo step.
- **Move a band's effects to another band:** press and hold a band's header and drag it left or right. The frequency ranges stay put; the chain (effects, knobs, LFOs, mix, volume) moves. The **...** menu on each band does the same one step at a time.
- **Effect slots per band, as many as you need**, in processing order (Slot 1 runs first). Each band starts with one slot; **+ ADD SLOT** adds another and picks its effect in one go.
  - **Click an empty slot** to choose an effect. The list shows **effects only** (no instruments), with your **favourites** at the top, then VST3 and Audio Units by company (or A-Z, in settings).
  - **Plug-in favorites with a heart** (new in 0.15.0): every row of the search has a heart: click it (it fills red) to
    make that plug-in a favourite; **♥ FAVORITES** in the search shows only them. The same favourites as the effect
    menu's **♥ FAVORITES** section and the slot menu's **♡ Add to FAVORITES**.
  - **Search plug-ins** (new in 0.14.0): the magnifying glass at the top of the add / replace effect menu (or just start typing while that menu is open) opens a search box over Triad's window. Type part of a plug-in's name (or its maker): the list narrows as you type, best matches first (names starting with what you typed, then a word in the name, then anywhere in it; spaces and dashes don't matter, so "proq3" finds Pro-Q 3), favourites first among equals, VST3 and AU tagged. **Up / Down** to choose, **Return** (or a double-click) loads it into the slot, **Esc** closes. No Cmd+F, so it never gets in the way of your DAW's own search.
  - **The effect's window opens as soon as it loads, in front of Triad.** Keys the effect does not use (the spacebar for play/stop) go back to your DAW.
  - **Each effect's small fader** is its dry/wet mix (double-click: 100%, right-click: type it). The wave beside the number, there while the mouse is on the line, opens its LFO; it is lit while an LFO moves the fader.
  - **The green light** bypasses the slot. **The ▸ arrow (or right-click)**: open, replace, edit LFO, add to favourites, copy / paste plugin state, move, bypass, remove. Drag a slot up or down to move it.
- **Band Mix** blends the dry band with its whole chain; **Volume** (−36 to +12 dB) sets the band's level, with a level meter. Both are DAW-automatable.

### Triad Split: split mode (new in 0.9.0)

Triad's band split as a plug-in of its own, by Thomas Ross, so each band can go to its own mixer insert or track and your
DAW's own plug-ins can work on one band: Gross Beat or a Fruity plug-in on the highs in FL Studio, Saturator or EQ Eight on
the mids in Ableton. Installed with Triad, in the same installer (**Triad Split**, VST3 and AU).

- **The same split as Triad**: the same display (live spectrum, draggable dividers, slope dots, double-click or **+ BAND** to
  add a band, right-click to remove one), the same crossovers (6 to 96 dB/oct), up to 10 bands. With nothing after them,
  the band tracks add back up exactly to the original sound (the same flat all-pass sum as Triad's).
- **PLAY**: which band this track hears: **ALL**, **1**, **2**, **3** ... or **NONE**. Automatable ("Play").
- **LINK** (A to H, top right): every Triad Split in the same group shares its bands. Drag a divider (or add a band) on any of
  them and every other one follows, on every track, live. A new Triad Split joins group A and takes that group's bands.
  The VST3 and the AU link with each other too. **OFF**: this one keeps its own bands.
  Adding or removing a band moves every linked track's PLAY along with it (the track playing the highs keeps playing the highs).
  The small number on a PLAY button shows how many other linked tracks play that band, and the text underneath says if a band
  is on no track yet, or on two (it would be louder in the sum).
- **Band outputs**: every band also comes out on its own output (Band 1 = outputs 3-4, Band 2 = 5-6 ...), whatever PLAY is,
  for FL Studio's Patcher or for sending a plug-in's outputs to mixer inserts. With PLAY on **NONE** the main output is silent.
- No latency; mono or stereo.

**FL Studio (mixer):** route the sound's insert (say insert 3) with sends to three new inserts (4, 5, 6) instead of the master;
put a Triad Split on each (PLAY 1, 2, 3; all in LINK A) and any FL plug-ins after it; route 4, 5 and 6 to the master or a bus.
**FL Studio (Patcher):** one Triad Split in Patcher, its Band 1 / Band 2 / Band 3 outputs wired to FL effects and back out.
**Ableton Live:** an Audio Effect Rack with one chain per band, each starting with a Triad Split (PLAY 1, 2, 3; LINK A),
then any Live devices; the rack adds the chains back up. Save it as a rack preset to reuse it.

### Mutate (new in 0.29.0)

The helix left of Save. A click makes a new version of the preset that is open, and saves it by itself: "Airy Keys [Mutated 1]", in the preset menu under **Mutations**, a folder for every day. Each one starts from the original,
so they never drift away; "Back to Airy Keys" is in the note under the icon. The arrow beside the icon (or a right-click) opens its menu:

- **Amount**: how far it may go. **Soft to Harsh**: gentler or harder settings. **Chaos**: what may change; to 25 % only the knobs, to 50 % the LFO shapes too, to 75 % the effects' modes too, over that also the effects themselves.
- **Knobs, LFO shapes, Modes, New FX**: pick them by hand; they stay as you picked them, and Chaos only says how strongly ("Follow Chaos" gives them back).
- **Mutate bands**: which of Pre, the bands and Post it may touch; the same as the **lock** beside Mute in each band. A locked band stays exactly as it sounds now.
- **Mutate Triad Time as well**, **Mutate Triad Volume as well**: its two patterns.

It never moves the crossovers or anything inside other companies' plug-ins (only their mix), and a band's volume by 3 dB at most. What changed lights up: which light, or none, is chosen under More settings > Lights when mutating. There are forty-one of them: the thirty-six of 0.30.0 in the bands' new look, and Sparkles, Dust, Comets, Light trails and Through the names (0.31.0).

### Triad Time (new in 0.8.0)

A time and volume gate in the spirit of Gross Beat, by Thomas Ross: built into Triad (load it into any band, PRE or POST)
and also installed as a plug-in of its own (**Triad Time**, VST3 and AU) for any track in any DAW.

- **TIME** (blue): how far back it plays from a rolling 12-second buffer, on a grid laid out as ShaperBox's (new in
  0.10.0): 0 at the top (live), one pattern length back at the bottom (-4/4, ShaperBox's "As LFO Length"); 4 x 4 big
  squares; across, each quarter divided in 4 by bright lines and in 4 again by faint ones (GRID 1/64: 64 columns for a
  1-bar pattern), down each quarter in 4 (16 rows); points snap to all of them, so the same small repeats as in
  ShaperBox can be drawn (a 1/16 repeat one 1/16 back, or smaller). A flat line plays late by that much, a step repeats,
  the corner-to-corner diagonal holds the sound still, half as steep plays it at half speed, twice as steep backwards,
  and a curve that slows to a stop is a tape stop. Patterns saved with 0.8 / 0.9 (whose grid reached twice as far
  back) open with the same delays. Triad's own LFO tab grid is unchanged.
  Since 0.11.0 the grid also has ShaperBox's proportions (3.48 times as wide as tall, across the whole window, the knobs
  under it), so a line drawn at ShaperBox's angle bends the pitch as much: from 0 down to -1/16 over 1/8 is an octave
  down (-12 st). As in ShaperBox, the triangle under the corner-to-corner diagonal is striped.
- **TIME folders** (new in 0.13.0): with TIME shown, the palette opens Triad Time's own folders (first in its folder
  menu): **OCTAVE DOWN**, **OCTAVE UP**, **REVERSE**, **CHOPS** and **PITCH + CHOPS**, 2,000 patterns each (10,000 in
  all: 1,000 in 0.13.0, 2,000 more in 0.14.0, 7,000 more in 0.15.0, the earlier ones as they were). They come from a generator trained on the time envelopes of Thomas's Gross Beat banks (2,183 different
  patterns from 220 banks), leaning on what Triad Time does best: repitching forwards or backwards by an octave or
  two, and 90-degree chops. Every pattern is new (none is a copy of a bank pattern, no two the same), on the grid and
  within one bar back; each is named for what its lines do ("Down 001: FWD -12, TAPE"). VOLUME and Triad's LFOs list
  the TIME folders too (after Triad's own); each envelope remembers its folder.
- **ALL** (new in 0.13.0, top of the folder menu, in Triad and Triad Time): every preset together, Triad's shapes and
  the 10,000 TIME patterns (11,049). Click the page number to jump to a page, or in ALL to where a folder starts.
- **The dice's sources** (new in 0.13.0, the FROM chips under NEW SHAPE): each dice draws from one set of presets at a
  time, kept apart so they don't blur together. TIME: **GROSS BEAT** (trained on the Gross Beat banks' time patterns:
  octave and reverse lines, tape stops and chops; Chaos adds runs and jumps) or **TIME PRESETS** (the 10,000 TIME
  patterns; Chaos splices in parts of others, further from them as it goes up). VOLUME: **GROSS BEAT** (the banks'
  volume gates) or **INFILTRATOR**. Each dice remembers its source.
- **Favorites** (new in 0.15.0): every preset button (in Triad's LFO tab and Triad Time) has a small heart outline in its
  lower left corner: click it and it fills red, and the shape is in **FAVORITES** (in the folder menu, next to ALL;
  newest first). Click it again to take it out. Clicking the rest of the button still puts the shape on the grid.
  Triad Time's numbered patterns (1-12) have a heart too: it puts the pattern, as it is drawn now, in FAVORITES. One
  list for every Triad and Triad Time on the computer (`~/Music/Triad/Favorites.triadfavs`).
- **Behind the grid** (new in 0.15.0, Triad Time's gear, or Triad's under TRIAD TIME): **the waveform** of the sound
  coming in, across the pattern, or **the spectrum** (as Triad's, Pro-Q style, in the TIME or VOLUME colour), under the
  TIME and VOLUME lines; the waveform to start with (since 0.29.0).
- **Pitch labels** (new in 0.11.0): each straight TIME line can read which way it plays and how far the pitch moves:
  "FWD -12 st" (half speed), "FWD -24 st" (a quarter speed), "FWD +12 st" (double), "REV 0 st" (backwards at normal
  speed), "REV -12 st" (backwards at half speed), "FREEZE" (the diagonal). The gear at the top right of Triad Time's
  window (or Triad's gear menu, under TRIAD TIME) sets when they show: Off, While dragging a point (the default), or
  Always, on every line. The setting is shared by every Triad and Triad Time on the computer.
- **VOLUME** (orange): the gate. Top = 100%, bottom = silence.
- **12 patterns each** (the numbered buttons): TIME starts with Off, Half speed, tape stops, 1/16, 1/8 and beat repeats,
  reverses, a scratch and a 1/32 roll; VOLUME with gates (1/8, 1/16, triplet, trance), a 1/4 pump, off-beats, fades and
  stutters. Switch patterns while playing (they are automatable: "Time pattern" and "Volume pattern"), and draw your own.
- **Triad's whole LFO system** on both envelopes: the grid (points, curves, snap, grid size), 2x, 1/2, flip, reverse,
  undo / redo, every preset folder and page, the USER folder (SAVE; shared with Triad's LFO tab) and the generator
  (Angular / Soft / Chaos, HARD / MIX / SOFT and the dice).
- **Length** per envelope, synced to the song (TIME up to 2 bars; VOLUME any synced length).
- **SMOOTHING** (0-50 ms): every jump in time is crossfaded, so repeats and returns to live do not click.
  **ATTACK** (0-500 ms) and **RELEASE** (0-1000 ms) smooth the gate. **TIME MIX** and **VOLUME MIX** blend in the dry sound.
- No latency; follows the DAW's tempo and position (when the song is stopped it keeps going at the last tempo).
  Inside Triad, its knobs can be moved by Triad's LFOs like any effect's.

### LFO

- Every effect's mix knob, and every Band Mix, already has its own LFO, linked and waiting: it switches on as soon as you draw on it. More LFOs can be added (**+**) and sent anywhere in the band.
- Pick a band, then an LFO tab (each is labelled with the effect it moves).
- **Behind the grid** (new in 0.15.0): the sound coming into the band, live, under the grid lines and the LFO's line.
  With TRIGGER: AUDIO, **the waveform** (to start with): the sound drawn across the LFO's cycle, a new trace starting at
  the left edge every time a sound restarts the LFO (so a clap shows its hit at the start and its tail across), what is
  left of the trace before it faded behind, and the threshold as two dashed lines. With TRIGGER: SONG, nothing to start
  with; in the gear menu (**LFO TAB: BEHIND THE GRID**) each can be **the waveform** (the sound across the cycle, like a
  clip in the playlist), **the spectrum** (as on the BANDS tab, Pro-Q style, the band's range lit in its colour) or
  nothing. It listens to what the band's TRIGGER listens to (its own sound, or the full sound), and costs nothing while
  the LFO tab is closed.
- **TRIGGER: SONG / AUDIO** (new in 0.14.0, right of the LFO tabs; for all of a band's LFOs, in every band, PRE and POST):
  **SONG** (the default) runs the LFOs with the song, as before. **AUDIO** makes them wait at their start until sound
  comes in, then play from their start at the song's tempo for their length (1/4, 1 bar, 2 bars ...; they loop while the
  sound goes on), whether the song is playing or not, as ShaperBox's audio trigger does. In its menu: **LISTEN TO** the
  band's own sound (before its effects, so a kick in the low band restarts only that band's LFOs) or **the full sound**;
  **a new sound restarts them** on every hit (after 30 ms of quiet) or only after a pause (a beat of quiet); and the
  **threshold** (-60 to -3 dB, -24 by default). The button shows the level, the threshold and a light that flashes at
  each restart (dim while waiting). After two bars of quiet the LFOs go back to their start and wait. Saved with the
  project, presets, chains and copy / paste band; undoable. MIDI triggering is not included.
- **The grid** (in the spirit of ShaperBox, Gross Beat and Serum): top is 100%, bottom 0%. Double-click to add a point, drag to move (snaps to the grid; hold Alt or Cmd to place freely), double-click a point to delete it, drag the small dot in a line to curve it, drag in empty space to select several. Right-click: select all, move points to grid, flip horizontal/vertical, copy/paste wave, triplet grid, snap.
- **Toolbar:** length (triplet / straight / dotted, 1/128 to 32 bars, or free-running Hz), grid size, snap, **SAVE** (keep this shape in your USER folder), clear, **2x** (repeat the pattern twice; Shift-click for 3x), **1/2** (the opposite), reverse, flip, undo/redo.
- **Preset shapes**, under the grid, in folders: the folder button opens the list, **<** and **>** (or the mouse wheel over the shapes) turn its pages, and a click replaces the LFO's shape (undoable). About 1,000 shapes:
  - **By type:** BASIC, SQUARES, STEPS, TRIANGLES, ANGLES (30°/45°/60° lines with hard 90° steps), HARD + CURVE (a hard jump into a slope or a wave), SOFT. Each starts with its hand-made shapes (page 1) and continues with every EXTRA shape of that type (new in 0.4.2).
  - **Generated** by the dice, sorted by what they are made of: GEN: SQUARES, GEN: ANGLES, GEN: HARD+CURVE, GEN: SOFT, GEN: TRIPLETS, GEN: CHAOS — 44 shapes each, 4 pages, plainest on page 1 and busiest on page 4.
  - **EXTRA** (new in 0.4.2): all 355 shapes from the generator's preview sheets, 33 pages, sorted by type.
  - **USER** (new in 0.4.2): the shapes you saved with **SAVE** (or "Save this LFO's shape to USER..." in the folder list). They are files in `~/Music/Triad/LFO Shapes`, so every Triad and every project sees them. Right-click one to rename or delete it.
- **Dice sources and Chaos** (new in 0.13.0): Triad's LFO dice has two sources (the FROM chips): **INFILTRATOR** (the
  dice as it was: hard gates, steps, stairs and angles) and **SHAPERBOX** (the ShaperBox presets' motifs and how they
  repeat them, AAAB, ABAB ...), each trained on its own set. In Triad's LFO tab, **Chaos** also makes more triangles
  (runs of them, saw and triangle teeth) and more squares (trains of gates, more stairs), each with more points, and
  plays some cells two or four times in their place; it never draws a flat line. Triad Time's dice keeps its own
  training (the Gross Beat banks; see Triad Time).
- **GENERATE** (new in 0.4.1, right of the grid): **NEW SHAPE** (the dice) draws a new shape on the current grid. **Angular** = hard 90° steps, squares, triangles and 30/45/60° lines; **Soft** = curves and waves (with Angular too: hard jumps into curves); **Chaos** = more points and less regular rhythm (low Chaos repeats a simple pattern, so it is never too random). **HARD / MIX / SOFT** set the first two in one click. Studied from Thomas's Infiltrator favourites (how often they step, hold, ramp and curve, and where), never copied from them.
- **Train the dice** (new in 0.10.0): under **NEW SHAPE**, the **green check** says you like the shape on the grid and the **red X** says you don't (and draws a new one). From then on the dice draws a batch of shapes and offers one of the best for your taste: closer to the shapes you liked, away from the ones you disliked made with similar Angular / Soft / Chaos settings, and never one nearly the same as a shape you disliked. Each shows how many you rated; right-click either to forget. Triad's LFOs, Triad Time's TIME and its VOLUME each learn their own taste (the newest 400 ratings are kept, next to Triad's settings).
- LFOs follow the song position while the DAW plays (and keep running at its tempo when stopped).
- **Routing** (right): where this LFO goes, with an on/off light, an amount and an invert switch. At 100% the knob follows the line exactly.
- **Knobs inside your effects** (new in 0.6.0): **+ ROUTE TO...** lists every knob inside the band's effects (a submenu per effect, with the plug-in's own names), or choose **LEARN** and turn a knob in the effect's window: it is linked to this LFO. The knob moves from where you set it, by the route's amount; switch the link off (or remove it) and the knob goes back. Links are saved with the project and presets, and come along with Copy band state.

### MATRIX

- One matrix per band, in the same columns and the same look as the bands, Pre and Post left and right of them. A line for each route: the dot turns it on and off, what it moves, which LFO, and a small fader for how much. The **+** adds one. The chosen route stands below with its amount, where it comes from and goes to, **Invert**, and two pictures: the LFO's line and what it does.

### Colour themes (new in 0.12.0)

The gear menu of Triad, Triad Time and Triad Split has a **THEME** section: Triad (its own dark look, the default),
Midnight, Graphite, Black, Plum and Forest, your saved themes (**My themes**), and **Edit colours...**. Edit colours
lays a panel over the window with a row for each colour (background, panels, buttons and slots, grids and displays,
grid lines, text, accent, and Triad Time's TIME and VOLUME lines): a swatch, its hex code (type one and press Return)
and a button back to Triad's own colour; click a row and pick its colour with the picker. Every change shows at once
in every open window; **Start from** loads a ready-made or saved theme, **RANDOM COLOURWAY** rolls a new colour scheme
(readable, clear of the band colours, roll as often as you like), **MAKE READABLE** fixes text and lines that are hard
to read, and **SAVE AS** keeps the colours as a theme of your own under the name you type (in `~/Music/Triad/Themes`,
listed in every Triad's gear menu under My themes). **DONE** keeps the theme for every Triad, Triad Time and Triad
Split on the computer (new windows open in it too); **CANCEL** goes back to the theme you had.

- **The ten band colours never change**, and in Triad the LFO lines keep their band's colour. In Triad Time the lines
  can be any colour.
- **Theme colours keep clear of the band colours**: a colour picked too close to one (closer than the bands are to
  each other) is moved just far enough away, and the panel says which band it was near; backgrounds are kept dark
  enough for every band colour to show on them. The ten band colours are shown in the panel for reference. Triad's
  own theme is left as it always was (its green accent is Band 1's green).

### Everything else

- **Startup preset** (new in 0.5.0): gear menu → **Change startup preset** chooses what every new Triad opens with: Init (an empty Triad), any saved preset, or your own settings saved with **Use the current settings as the startup preset**. Projects that already have Triad keep their own settings. The PRESET menu's **Initialize** turns the current Triad back into an empty one.
- **Presets:** the **PRESET** menu saves and loads the whole Triad (`~/Music/Triad/Presets`). Each band's **...** menu saves or loads a **chain preset** (that band's effects with their settings, LFOs, mix and volume; `~/Music/Triad/Chains`).
- **Settings (gear):** sort the effect list by company or A-Z, look for new plug-ins each time Triad opens (or only when you press Rescan), add your own plug-in folders, window size (75-150%).
- Hosts **VST3 and Audio Unit** effects. Triad installs as AU and VST3, named **Triad v14**; projects made with Triad, Triad v2 ... v13 open in it. Each new release gets the next name (v14, v15, ...) and replaces the earlier ones.
- Compensates each effect's latency, aligns all bands to the slowest chain, and reports the total to the DAW.
- **Recording vocals through Triad:** Triad itself adds no latency (0 samples at every slope and band count), so it
  is safe to monitor through while recording; put a pitch corrector in **PRE** (once, on the whole voice) in its low-latency mode, not in each band.
  When an effect changes its latency (Auto-Tune's Low Latency switch), Triad lines the bands up again within about 35 ms.
  Otherwise the only delay is your audio interface's buffer, plus any effect in
  Triad that reports latency (lookahead compressors and limiters, pitch shifters, linear-phase EQs). Triad then
  reports exactly that to the DAW. Its CPU use is small (the default 3 bands: about 1% of the time a buffer allows,
  even at 32 samples), and since 0.4.3 Triad's window, its timer and project saves/autosaves never cause a dropout.
  Very steep crossovers shift the phase of the sound right around each crossover: at 96 dB/oct the sound near a
  250 Hz divider comes out about 12 ms later (17 ms at 170 Hz), at the default 24 dB/oct under 2 ms (the slope list
  shows the number for each divider); the attack of the voice still comes through at once.
- Saves everything with your DAW project: bands, crossovers, every knob, LFO shapes and lengths, the matrix, effects and their states.

## Build the installer on your M3 Mac

1. Extract the whole `Triad` folder from the ZIP.
2. Install Apple's command-line tools if needed: open Terminal and run `xcode-select --install`. (The build script offers this automatically if they are missing.) These are Apple's compiler tools, needed only to build; Apple's installer asks for several GB of free disk space. Triad itself is only a few MB. Once you have the `.pkg`, you can remove the tools with `sudo rm -rf /Library/Developer/CommandLineTools` to get that space back.
3. Open `Build-Mac.command`. It checks the tools, downloads what the build needs, builds the AU and VST3 for Apple Silicon, and creates the installer:
   - **CMake 3.22+**: uses one from Homebrew or `/Applications/CMake.app` if present; otherwise it downloads the official CMake 3.31.9 into `deps/` (checksum-verified) for this build only.
   - **JUCE 8.0.12**: downloaded into `deps/JUCE` at the pinned commit on the first run.
   - An internet connection is needed for the first run. A full log is written to `build-mac.log`.
4. When it finishes, Finder shows `Installer/Triad-v32-0.32.0-macOS-AppleSilicon.pkg`: one installer for Triad, Triad Time and Triad Split (since 0.26.0). Quit your DAWs, double-click the package and follow the installer. It installs, for all users:
   - `/Library/Audio/Plug-Ins/Components/Triad v14.component` (AU)
   - `/Library/Audio/Plug-Ins/VST3/Triad v14.vst3` (VST3)

   It shows up in your DAW as **Triad v14**. It replaces an earlier "Triad", "Triad v2" ... "Triad v14" (the installer removes those bundles first, so hosts never see two copies of the same plug-in), and projects made with them open in Triad v14. The Triad Time and Triad Split packages install `Triad Time.component` / `Triad Time.vst3` and `Triad Split.component` / `Triad Split.vst3` the same way. Quit your DAW completely before installing: macOS keeps an already-loaded plug-in running until the app quits.

   Use **Customize** in the installer to leave one of the three plug-ins out.

   **Size.** Triad is built to stay small: it links only the JUCE modules it uses (plugin hosting and UI; no audio-device or audio-file-codec code), uses its own compact Linkwitz–Riley crossover instead of the `juce_dsp` module, compiles framework/UI code for size with link-time optimisation while the audio path stays at full `-O3` speed, and dead-strips and symbol-strips the shipped binaries. `cmake -DTRIAD_SIZE_OPTIMISED=OFF` restores a plain `-O3` build.

   After building, the `build-mac` and `deps` folders (roughly 1 GB) can be deleted to free space; they are recreated by the next build.
5. Reopen your DAW and rescan plugins. Load **Triad v14** on a stereo track or mixer insert.

`Install-Mac.command` is still included as an alternative: it copies the built bundles into your *user* plugin folders (`~/Library/Audio/Plug-Ins/...`) without an installer, backing up any previous copy to `~/Library/Application Support/Triad/Backups/`. Use one method or the other so your DAW does not find two copies of Triad.

If macOS refuses to launch a `.command` file or the ZIP extractor loses its executable bit, open Terminal, type `bash `, drag `Build-Mac.command` into the window, and press Return.

The package and plugins are signed ad hoc on the Mac that built them (no Apple Developer ID, no notarization). That is fine on your own Mac. A copy downloaded onto another Mac will be blocked by Gatekeeper until it is allowed under System Settings > Privacy & Security > Open Anyway, or until it is signed with a Developer ID Installer certificate (`productsign`) and notarized.

To uninstall, quit your DAWs and delete the two Triad v14 bundles listed above, then run `sudo pkgutil --forget audio.thomasross.triad.au` and `sudo pkgutil --forget audio.thomasross.triad.vst3` in Terminal.

For Macs with an Intel chip: `TRIAD_ARCHS="arm64;x86_64" bash Build-Mac.command` in Terminal makes `Installer/Triad-v32-0.32.0-macOS-Intel-and-AppleSilicon.pkg`, which runs on both (macOS 10.15 or later).

Your hosted effects must be for the same chip as Triad (on Apple Silicon: native Apple Silicon VST3 versions). Triad does not bridge the other chip's. Their existing licenses/authorizations still apply.

## Cloud build (GitHub Actions)

If you would rather not install Apple's developer tools, push this folder to a GitHub repository. `.github/workflows/build-mac.yml` runs `Build-Mac.command` on GitHub's Apple Silicon Mac runner, uploads the `.pkg` as the **Triad-macOS-AppleSilicon-pkg** artifact, then installs it on the runner and checks it with `auval`, the integration tests and pluginval. A downloaded package is quarantined by macOS: Control-click it and choose **Open**, or allow it under System Settings > Privacy & Security.

## Use

1. Load **Triad v14** on a stereo track or mixer insert. It starts with 3 bands.
2. Drag the dividers to set the band edges, or click a strip's start/end frequency to type one. Need another band? Double-click the display where you want the split, or press **+ BAND**.
3. Click **Slot 1** in a band and choose an effect. Its window opens straight away. Click **+ ADD SLOT** to add more effects; they run top to bottom. The arrow on a slot moves, bypasses or removes it.
4. Use each effect's small fader for its dry/wet, the dot before its name to bypass it, **Band Mix** and **Volume** for the whole band.
5. To move a knob over time, click its **~** (or the **LFO** tab), pick a shape from the palette or draw one, and set the length (1 Bar, 1/4, ...). Press play in your DAW.
6. Save your Ableton or FL Studio project to keep everything, or save a **PRESET**.

The first time you open Triad, it sorts your plug-ins into effects and instruments in the background (the status line shows progress). It never loads a plug-in inside your DAW to do this: Audio Units and most modern VST3s are recognised from their files, and the rest are checked by **Triad Scanner**, a small helper inside Triad's bundle that opens each one in its own process, the way a DAW's plug-in scanner does. If a plug-in crashes or hangs there, only the helper is affected; the plug-in is marked and Triad and your DAW carry on. Plug-ins that could not be checked are listed separately under **Not checked**. Results are cached, so later sessions are instant. Use **Refresh plug-in list** after installing new plug-ins, or **Rescan all plug-ins** to start over.

For a delay or reverb, setting the hosted plugin's own mix to fully wet usually makes Triad's small fader the easiest way to control the blend.

Suggested first DAW check: an EQ and a compressor chained on the low band, distortion on the mids, a delay on the highs. Try slot mixes and band mixes at 0%, 50% and 100%; add a band and remove one; save, close and reopen; then compare playback and an offline export.

## Build manually

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DTRIAD_BUILD_TESTS=OFF
cmake --build build --config Release --parallel 4
```

On Apple Silicon add `-DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0` to the first command. For both chips use `"arm64;x86_64"` and `10.15`.

For an existing JUCE 8.0.12 checkout, add `-DJUCE_SOURCE_DIR=/absolute/path/to/JUCE`. The fallback download pins commit `29396c22c93392d6738e021b83196283d6e4d850`.

A standalone app is no longer built by default (it pulls in audio-device code a plugin does not need); add `-DTRIAD_BUILD_STANDALONE=ON` for development use.

Linux build dependencies: a C++17 compiler, CMake, Ninja or Make, pkg-config, ALSA, X11/Xext/Xinerama/Xrandr/Xcursor development libraries, FreeType/fontconfig, and OpenGL development libraries. Linux builds are for development/testing, not for installation into Mac DAWs.

The point-based mix LFO is deferred until after testing the multiband host; see `ROADMAP.md`. There is no LFO tab in this version.

## Implementation and limits

- Crossovers for 1–10 bands with a slope per crossover from 6 to 96 dB/octave in 6 dB steps; 54–96 are the near-brickwall cuts added in 0.4.1 (odd steps Butterworth, even steps Linkwitz–Riley; 24 dB/oct, the default, is Linkwitz–Riley 4th order). For every slope the low and high outputs add up to an all-pass, so the bands sum to flat magnitude. Changing a slope crossfades to a second set of filters over 30 ms, so it does not click. Each band's low-pass output is followed by all-pass filters at every higher crossover, so the dry bands sum to a flat-magnitude, phase-rotated signal. This is a minimum-phase crossover, not a linear-phase or bit-identical dry bypass.
- Crossover transitions are smoothed over 35 ms, mix transitions over 20 ms. Adding or removing a band restarts the filters with a 10 ms fade-in.
- Bands, crossovers and their parameters are positional (Band 1 is always the lowest). Adding a band in the middle shifts the bands above it up by one, and their mix values move with them; DAW automation lanes stay attached to positions, so re-check automation after changing the band layout.
- Frequencies are kept in order in the DSP. If typed values or automation cross, the higher crossover keeps priority and lower ones are limited 1% below it; the display shows the effective frequencies. The top crossover is limited to 45% of the sample rate.
- The spectrum shows the input (before the bands are split), with a +3 dB/octave tilt so typical music reads level.
- Stereo effects only. No VST2, instruments, MIDI routing or mono layouts; hosted effects' parameters are not re-exposed for DAW automation. An effect whose sidechain input cannot be switched off (some Audio Units, e.g. Surge XT Effects) is hosted with that input fed silence.
- Protection against misbehaving effects: if an effect outputs invalid audio (NaN/Inf), Triad silences it, restarts it (up to three times) and then bypasses it with a message, so it cannot break the DAW's mix. Removed effects, closed effect windows and the effects of a closed Triad are deleted about a second later, after messages the plug-ins posted to themselves have arrived (some plug-ins otherwise crash the DAW when removed right after loading or playing). One idle copy of each third-party effect you have used stays loaded in the background while any Triad is open (all are deleted when the last Triad in the session closes): deleting a plug-in's last copy makes it shut itself down, which occasionally crashes some plug-ins (FILT-R, REEV-R). This uses some memory per effect type, not per use.
- Building the effect list is crash-isolated (see above). Effects you load still run inside the DAW process, as in any host: a plug-in that crashes while playing can still take the DAW down. Loading/replacing plugins and opening some plugin editors can briefly interrupt audio. Do initial compatibility checks in a test project.
- Latency compensation assumes each effect reports its latency correctly. Changes are reconciled on the message thread, with a brief silent interval instead of misaligned audio. Up to 262,144 samples per effect and per band chain; beyond that the effect is bypassed with a status message.
- Projects restored from a background thread are instantiated on the message thread; audio stays silent until restoration completes. Missing plugins keep their identity and state for later recovery, and their slots pass audio through.
- The audio callback never waits on a lock or allocates. The editor reads a snapshot of the slots, so redrawing the screen cannot interrupt audio. Third-party plugin realtime behaviour is outside Triad's control.
- AUv3 effects are created asynchronously (the slot shows "..." while loading).
- macOS binaries are locally signed for personal testing. No Developer ID distribution signing/notarization is included.

## Tests

With `TRIAD_BUILD_TESTS=ON` (the default), CMake builds real VST3 fixtures — an effect that applies stored gain with 73 samples of latency, an instrument, and a "plug-in" that crashes (or hangs) the moment it is loaded — plus two programs. `TriadTests` loads, processes and recalls actual plug-ins rather than mocking the host boundary: crossover reconstruction for 1–10 bands, a 16-effect chain on one band, slot and band mixes, bypass, moving/adding/removing slots, adding/removing bands with effects loaded, Triad 0.1 and 0.2 project migration, the effects-only list (instruments excluded; the crashing and hanging fixtures only ever take down Triad Scanner, never the test process), Audio Unit hosting on macOS, editor windows and UI snapshots. `TriadStress` loads 200 effects into one Triad, makes 3,000 random edits while another thread plays audio through it, runs 24 instances at once, and scans 60 plug-ins of which 20 crash; it reports timings and fails on any crash or NaN/Inf output. On the CI Mac it also runs with `--real`: free third-party effects are installed (Surge XT Effects, the Chowdhury DSP effects, Dragonfly reverbs, Airwindows Consolidated, tiagolr's GATE-12, TIME-12, FILT-R and REEV-R, wolf-shaper) and every installed effect is loaded, its window opened, and used in all sections, with five different random-edit sequences. A watchdog names any step that hangs and samples every thread's stack; a crash prints the steps that led to it.

```sh
cmake --build build --config Release --target TriadTests TriadStress TriadScanner TriadCrashFixture \
  TriadTestEffect_VST3 TriadTestSynth_VST3 Triad_VST3 --parallel 3
build/TriadTests_artefacts/Release/TriadTests \
  "$PWD/build/TriadTestEffect_artefacts/Release/VST3/Triad Test Effect.vst3" \
  "$PWD/build/TriadTestSynth_artefacts/Release/VST3/Triad Test Synth.vst3" \
  "$PWD/build/fixtures/Triad Crash Fixture.vst3" \
  "$PWD/build/TriadScanner_artefacts/Release/TriadScanner" \
  "$PWD/Triad-preview.png" \
  "$PWD/build/Triad_artefacts/Release/VST3/Triad v14.vst3" \
  "/Library/Audio/Plug-Ins/VST3/Triad Split.vst3"
build/TriadStress_artefacts/Release/TriadStress \
  "$PWD/build/TriadTestEffect_artefacts/Release/VST3/Triad Test Effect.vst3" \
  "$PWD/build/fixtures/Triad Crash Fixture.vst3" \
  "$PWD/build/TriadScanner_artefacts/Release/TriadScanner" stress-results.txt
```

The fixtures are development-only and are not installed. See `VALIDATION.md` for results.

## Source map

- `Source/AudioEngine.h`: N-band crossover, phase compensation, delay lines, spectrum tap, FFT.
- `Source/PluginProcessor.*`: bands, slot chains, mixing, latency, VST3/AU hosting, state and recall.
- `Source/Theme.*`: colour themes (ready-made, custom, saved), the Edit colours panel, keeping theme colours clear of
  the band colours; `Source/UiCommon.h` holds the palette every window draws with.
- `Source/PluginCatalog.*`, `Source/AudioUnitList.*`: the effects-only plug-in list and its cache.
- `Source/CrossoverDisplay.*`: live spectrum, draggable dividers, adding bands, host gestures and keyboard control (shared by Triad and Triad Split).
- `Source/TriadSplit.*`, `Source/SplitLink.*`: Triad Split (split mode) and its link groups.
- `Source/TriadTime.*`: Triad Time (built in, and its own plug-in).
- `Source/BandStrip.*`: FL-style band strips, slot rows and the + ADD SLOT row.
- `Source/PluginCatalog.*`, `Source/Scanner.cpp`: the effects-only list and the Triad Scanner helper.
- `Source/PluginEditor.*`: main window, knob style, effect chooser.
- `Tests/`: VST3 fixtures and integration tests.
- `Build-Mac.command`: Mac dependency check, AU/VST3 build and `.pkg` installer creation.
- `Install-Mac.command`: optional per-user install without the package.
- `.github/workflows/build-mac.yml`: builds, installs and validates the package on GitHub's Apple Silicon Mac (with runner `macos-15-intel`: the one for both chips, on an Intel Mac and then on Apple Silicon).

JUCE and its included SDKs retain their own upstream licenses. JUCE is fetched as a dependency and is not bundled in this source archive. Consult the pinned checkout's license and <https://juce.com/> before distributing a product built with it.
