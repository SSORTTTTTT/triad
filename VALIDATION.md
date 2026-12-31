# Validation — Triad

## Triad v32 (0.32.0), Triad Time and Triad Split on macOS (Apple Silicon) — 2026-12-31

Commit `a01bae2`, run 52887031399 (macos-15 runner). New in 0.32.0: see ROADMAP.md (Sound Stitch V20: the Delay's Pitch, its new page).

| Check | Result |
| --- | --- |
| Installer `Triad-v32-0.32.0-macOS-AppleSilicon.pkg` (sha256 `b80ad829...4c29ff9`): one for all three | Built and installed: six plug-ins (AU and VST3), signatures OK (ad-hoc) |
| Apple's auval | AU VALIDATION SUCCEEDED for all three |
| pluginval | SUCCESS for all six |
| Integration tests | PASS: all integration tests |
| Stress | PASS, no crashes, no NaN/Inf output |
| Stress with other companies' effects, every LFO on | PASS; one run of random edits ended inside ChowMatrix (its own message queue), and passes without the Chowdhury plug-ins |
| Songs from 0.29.0 (534 states, on Linux) | 1068 comparisons, 0 different, furthest -148.5 dB |

On the updater's page since 31 December; what it offers was fetched back and is the same file. Not checked here: a real DAW and a real screen.

## Triad v31 (0.31.0), Triad Time and Triad Split on macOS (Apple Silicon) — 2026-12-31

Commit `371a0c2`, run 52888105263 (macos-15 runner). New in 0.31.0: see ROADMAP.md (the bands' new look, the Matrix tab in the same look, forty-one lights).

| Check | Result |
| --- | --- |
| Installer `Triad-v31-0.31.0-macOS-AppleSilicon.pkg` (sha256 `6e36f1bf...65ef653`): one for all three | Built and installed: six plug-ins (AU and VST3), signatures OK (ad-hoc) |
| Apple's auval | AU VALIDATION SUCCEEDED for all three |
| pluginval | SUCCESS for all six |
| Integration tests | PASS: all integration tests |
| Stress | PASS, no crashes, no NaN/Inf output |
| Stress with other companies' effects, every LFO on | PASS |
| Songs from 0.29.0 (534 states, on Linux) | 1068 comparisons, 0 different, furthest -148.5 dB |

On the updater's page since 31 December; what it offers was fetched back and is the same file. Not checked here: a real DAW and a real screen.

## Triad v30 (0.30.0), Triad Time and Triad Split on macOS (Apple Silicon) — 2026-12-30

Commit `98f44e1`, run 52687722201 (macos-15 runner). New in 0.30.0: see ROADMAP.md (Sound Stitch V19's effects; Everything, My presets and Delete in the preset menu).

| Check | Result |
| --- | --- |
| Installer `Triad-v30-0.30.0-macOS-AppleSilicon.pkg` (sha256 `c236f6a8...0599e3f`): one for all three | Built and installed: six plug-ins (AU and VST3), signatures OK (ad-hoc) |
| Apple's auval | AU VALIDATION SUCCEEDED for all three |
| pluginval | SUCCESS for all six |
| Integration tests | PASS: all integration tests |
| Stress | PASS, no crashes, no NaN/Inf output |
| Stress with other companies' effects, every LFO on | PASS |
| Songs from 0.29.0 (534 states, on Linux) | 1068 comparisons, 0 different, furthest -148.5 dB |

On the updater's page since 30 December; what it offers was fetched back and is the same file. Not checked here: a real DAW and a real screen.

## Triad v29 (0.29.0), Triad Time and Triad Split on macOS (Apple Silicon) — 2026-12-30

Commit `be55fae`, run 52630152782 (macos-15 runner). New in 0.29.0: see ROADMAP.md (MUTATE; Sound Stitch V18's effects).

| Check | Result |
| --- | --- |
| Installer `Triad-v29-0.29.0-macOS-AppleSilicon.pkg` (sha256 `dd1b3286...7410e6`): one for all three | Built and installed: six plug-ins (AU and VST3), signatures OK (ad-hoc) |
| Apple's auval | AU VALIDATION SUCCEEDED for all three |
| pluginval | SUCCESS for all six |
| Integration tests | PASS: all integration tests |
| Stress | PASS, no crashes, no NaN/Inf output |
| Stress with other companies' effects, every LFO on | PASS, no crashes, no NaN/Inf output |

On the updater's page since 30 December; what it offers was fetched back and is the same file. Not checked here: a real DAW and a real screen.

## Triad v28 (0.28.0), Triad Time and Triad Split on macOS (Apple Silicon) — 2026-12-29

Commit `37810dc`, run 52414162950 (macos-15 runner). New in 0.28.0: see ROADMAP.md.

| Check | Result |
| --- | --- |
| Installer `Triad-v28-0.28.0-macOS-AppleSilicon.pkg` (sha256 `48ada325...08c645`): one for all three | Built and installed over simulated older Triads (v27 too, all removed): six plug-ins (AU and VST3), signatures OK (ad-hoc) |
| Apple's auval | AU VALIDATION SUCCEEDED for all three |
| pluginval | SUCCESS for all six |
| Integration tests | PASS: all integration tests |
| Stress | PASS, no crashes, no NaN/Inf output |
| Stress with other companies' effects | PASS, no crashes, no NaN/Inf output |

Runs before it found one fault in the plug-in: a press held longer than 0.3 s on a name, an arrow, a preset or a slot was no click (JUCE's mouseWasClicked()); it is one now (Source/Stitch/WasClick.h).
The others were the tests': GitHub's Macs have a screen 1024 wide, and clicks beside it are ignored (Tests/RealMouse.h moves the window now).
Not checked here: a real DAW and a real screen.

## Triad v28 (0.28.0), Triad Time and Triad Split on Windows (x64) — 2026-12-29

Commit `c4b1158`, run 52403089114 (windows-2022); the plug-ins' source is the same as in `37810dc`.

| Check | Result |
| --- | --- |
| Installer `Triad-v28-0.28.0-Windows-x64-Setup.exe` (sha256 `438c39eb...0bef54`): one for all three | Built, installed over the three of 0.22.0 |
| pluginval, integration tests, stress | All passed |

## Triad v27 (0.27.0), Triad Time and Triad Split on macOS (Apple Silicon) — 2026-12-28

Commit `35275ce`, run 52229842825 (macos-15 runner, Apple M1). New in 0.27.0: see ROADMAP.md.

| Check | Result |
| --- | --- |
| Installer `Triad-v27-0.27.0-macOS-AppleSilicon.pkg` (sha256 `0aa57074...712ae2`): one for all three | Built and installed: six plug-ins (AU and VST3), signatures OK (ad-hoc) |
| Apple's auval | AU VALIDATION SUCCEEDED for all three |
| pluginval | SUCCESS for all six |
| Integration tests | PASS: all integration tests |
| Stress | random edits while audio plays, with plug-ins that crash when loaded: PASS, no crashes, no NaN/Inf output |
| Stress with other companies' 71 effects, every LFO on | PASS, no crashes, no NaN/Inf output |

The first two runs (52221098179, 52225655264) failed in the tests only, not in the plug-ins: some waited a fixed time for an animation and the runner drew too few pictures in it;
one judged the angles of the dice's lines by 24 shapes (94 to 97 in 100 lines are right over thousands of seeds, 24 shapes can be under 80 by chance). Since then the tests wait
until enough timer ticks have come (Tests/Waiting.h), and 400 shapes are looked at. Nothing in Source or SoundStitch changed between 4714ecf and 35275ce.
Not checked here: a real DAW and a real screen.

## Triad v27 (0.27.0), Triad Time and Triad Split for Intel Macs — 2026-12-28

Commit `35275ce`, run 52229862586 (macos-15-intel runner, then the same package on macos-15, Apple Silicon). The same 0.27.0, compiled for both chips.

| Check | Result |
| --- | --- |
| Installer `Triad-v27-0.27.0-macOS-Intel-and-AppleSilicon.pkg` (sha256 `55573cd1...9ee623`): one for all three, one for both chips | Built and installed on the Intel Mac: all six plug-ins hold x86_64 and arm64, signatures OK; AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six |
| The same file on Apple Silicon | Installed; AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six (second attempt: at the first GitHub had no Mac free) |
| Integration tests (on the Intel Mac) | PASS: all integration tests |
| Stress (on the Intel Mac) | PASS, no crashes, no NaN/Inf output |
| Stress with other companies' real plug-ins, every LFO on | **Not passed with the Chowdhury plug-ins loaded**: three of five random sequences crashed (777 and 779: SIGSEGV on the message thread in REEV-R's own message queue; 780: an exception nobody caught, std::bad_function_call, just after ChowMultiTool, ChowCentaur and ChowMatrix were deleted), and "24 Triads" ended with "Pure virtual function called!". The three sequences passed without the Chowdhury plug-ins. 0.26.0 did the same in two sequences (779, 780) |
| The same without the Chowdhury plug-ins (run 52245621632) | PASS in every section, "24 Triads" too: no crashes, no NaN/Inf output, all checks held |

Whether these crashes are only the Chowdhury plug-ins' is likely, not proven: they stop when those plug-ins are left out, and on Apple Silicon the test passes with them.
Not checked here: a real DAW on a real Intel Mac and screen, and macOS older than 15.

## Triad v27 (0.27.0), Triad Time and Triad Split on Windows — 2026-12-28

Commit `4714ecf`, run 52221102526 (windows-2022 runner, Clang 19, x64): every step passed (results and installer on the branch `ci-results-windows-27`).

| Check | Result |
| --- | --- |
| Installer `Triad-v27-0.27.0-Windows-x64-Setup.exe` (sha256 `d829aa4f...9a9259`): one for all three | Installed over the three real 0.22.0 installers: Triad v22 removed, one entry left in Windows' list of apps; uninstalled (all three gone) and installed again |
| Integration tests | PASS: all integration tests |
| Stress | PASS, no crashes, no NaN/Inf output |
| pluginval (strictness 5) | SUCCESS for all three |

Not checked here: a real DAW on Windows and a real screen. Not code-signed: SmartScreen warns the first time.

## Triad v26 (0.26.0), Triad Time and Triad Split for Intel Macs — 2026-12-27

Commit `cc148bf` (branch v26-intel), run 52093106092 (macos-15-intel runner, then the same package on macos-15, Apple Silicon). The same
0.26.0, compiled for both chips; macOS 10.15 or later.

| Check | Result |
| --- | --- |
| Installer `Triad-v26-0.26.0-macOS-Intel-and-AppleSilicon.pkg` (sha256 `e8937bdf...b1ff1`): one for all three, one for both chips | Built and installed on the Intel Mac: all six plug-ins hold x86_64 and arm64, signatures OK; AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six |
| The same file on Apple Silicon | Installed; AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six |
| Integration tests (on the Intel Mac) | PASS: all integration tests |
| Stress (on the Intel Mac) | 3,000 random edits while audio plays, 60 plug-ins with 20 that crash when loaded: PASS, no crashes, no NaN/Inf output |
| Stress with other companies' real plug-ins, every LFO on | **Not passed with the Chowdhury plug-ins loaded**: two of five random sequences crashed (779, 780: SIGSEGV on the message thread, in FILT-R's own message queue), and "24 Triads" ended with "Pure virtual function called!" (no call stack; ChowMatrix is known to do that when it is deleted). The two sequences passed without the Chowdhury plug-ins |
| The same without the Chowdhury plug-ins (run 52106757173, commit `b5b2868`, 56 effects) | No crash, no NaN/Inf output in any section, "24 Triads" too. One check failed in one of five sequences and passed when that sequence was run again unchanged: 777, removed effects deleted 3 s late or more (up to 291, the limit is 100). In that sequence 33 edits a second ran on a slow virtual Mac; memory stayed level and the waiting effects were deleted |

On Apple Silicon the test with every real plug-in, Chowdhury's too, passes. Whether the Chowdhury crashes are only theirs is likely, not proven: they stop
when those plug-ins are left out (`TriadStress ... --real --without-chow`; workflow input quick = stress).
Not checked here: a real DAW on a real Intel Mac and screen, and macOS older than 15.

## Triad v26 (0.26.0), Triad Time and Triad Split on Windows — 2026-12-27

Commit `613b1a3` (branch v26-windows), run 52088008918 (windows-2022 runner, Clang 19 with Visual Studio 2022's libraries, x64): every step
passed. The same 0.26.0 as on the Mac, as 64-bit VST3s, in one installer (results and installer on the branch `ci-results-windows-26`).

| Check | Result |
| --- | --- |
| Installer `Triad-v26-0.26.0-Windows-x64-Setup.exe` (sha256 `c357550d...a9e6ce`): one for all three | Installed over the three real 0.22.0 installers: Triad v22 removed, one entry left in Windows' list of apps; uninstalled (all three gone) and installed again |
| Dependencies | Only Windows' own DLLs (C++ runtime built in, checked with dumpbin) |
| Integration tests | PASS: all integration tests (the same suite as the Mac's, the pictures drawn on Windows and looked at) |
| Stress | 3,000 random edits while audio plays, 60 plug-ins with 20 that crash when loaded: PASS, no crashes, no NaN/Inf output |
| pluginval (strictness 5) | SUCCESS for all three |

Built with Clang since 0.26.0: Sound Stitch's files are shared as they are, and Microsoft's compiler refuses some of their lambdas. Ninja
instead of Visual Studio's own build, so the test programs' files are linked before Triad's library.
Not checked here: a real DAW on Windows and a real screen. Not code-signed: SmartScreen warns the first time.

## Triad v26 (0.26.0), Triad Time and Triad Split on macOS — 2026-12-27

Commit `5e1ecae`, run 52021484252 (macos-15 runner, Apple Silicon). New in 0.26.0: see ROADMAP.md.

| Check | Result |
| --- | --- |
| Installer `Triad-v26-0.26.0-macOS-AppleSilicon.pkg`: one for all three (since 0.26.0) | Built, its six packages checked, installed: Triad v26, Triad Time and Triad Split there as AU and VST3, signatures OK, "Triad" to "Triad v25" removed; AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| Everything new (Tests/New26Tests.h) | The marks, the settings' three pages, shapes by type, the signs, Triad Split alone, Time and Volume's icons (526, 534), Triad and Triad Time side by side each in its own colours (to the pixel as when both have them), faders with motors, what a sound's loudness lights |
| Stress | Random edits while audio plays, and real plug-ins with every LFO on: both PASS, no crashes, no NaN/Inf output, all checks held |

Earlier run: 52011644161 on `4eb5960` passed clean too (before the icons for Time and Volume, the colours, the faders and the one installer; not delivered).
Not checked here: a real DAW on a real Mac and screen.

## Triad v25 (0.25.0), Triad Time and Triad Split on macOS — 2026-12-26

Commit `3d73ac7`, run 51877965305 (macos-15 runner, Apple Silicon). New in 0.25.0: see ROADMAP.md.

| Check | Result |
| --- | --- |
| Installers `Triad-v25-0.25.0`, `Triad-Time-0.25.0`, `Triad-Split-0.25.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed; AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| The picks of 26 December (Tests/PickTests.h) | 584 things to click in the three plug-ins and the effects' windows, each with a hint of at most 34 letters; no TooltipWindow anywhere; 25 knobs and sliders, a split's frequency and slope, the length and the grid typed into; the preset menu's folders; all 16 Distortion pictures move with a hit |
| Drawing (Tests/LookTests.h) | On the Mac: the grid with the spectrum 7.3 ms, the whole waveform 16.4 ms (twice a second, else only the part at the playhead), the bands' picture 5.1 ms |
| Stress | Random edits while audio plays, and real plug-ins: both PASS, no crashes, no NaN/Inf output, all checks held |

Earlier run: 51815683105 on `e782ae2` passed clean too (before the picks of 26 December; not delivered).
Not checked here: a real DAW on a real Mac and screen.

## Triad v24 (0.24.0), Triad Time and Triad Split on macOS — 2026-12-25

Commit `19fcb5a`, run 51742792920 (macos-15 runner, Apple Silicon). New in 0.24.0: Sound Stitch's 16 effects built in.

| Check | Result |
| --- | --- |
| Installers `Triad-v24-0.24.0`, `Triad-Time-0.24.0`, `Triad-Split-0.24.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (over simulated Triad ... v23 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| Built-in effects (Tests/FxTests.h) | Every one loads, plays, reopens as saved, is moved by an LFO, keeps its knobs from the DAW, and its window works; 12 Convolves load in 13 ms |
| Stress | 3,000 random edits while audio plays, the built-in effects among them: PASS; real plug-ins (71 effects with the built-in ones), five random sequences: PASS, no crashes, no NaN/Inf output, all checks held |
| Against Sound Stitch (Tests/LiveFxTests.cpp, on Linux) | Each live effect compared with the original: passed; address and undefined-behaviour sanitizers clean |

Earlier runs: 51727835258 stopped at a test helper that did not compile on the Mac. 51730827057 passed everything but one real
plug-ins sequence (seed 779: a crash in ChowMatrix's message queue, none of Triad's code in the call that crashed; it passed
again without the Chowdhury plug-ins), and its times showed Convolve holding up the window while it made its space (saving and
reopening a project 1.5 s on average, 4.3 s at worst): fixed in `19fcb5a`, no longer among the slowest edits.
Not checked here: a real DAW on a real Mac and screen; how the effects sound to a person.

## Triad v23 (0.23.0), Triad Time and Triad Split on macOS — 2026-12-25

Commit `dc9a077`, run 51727825561 (macos-15 runner, Apple Silicon). New in 0.23.0: Sound Stitch's look, the raised frequency
picture, the LFO page's drop-downs and drawers, Generate in a drawer, Triad Time's lengths to 32 bars.

| Check | Result |
| --- | --- |
| Installers `Triad-v23-0.23.0`, `Triad-Time-0.23.0`, `Triad-Split-0.23.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (over simulated Triad ... v22 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| Stress | 3,000 random edits while audio plays: PASS; real plug-ins (55), five random sequences: PASS, no crashes, no NaN/Inf output, all checks held |

Run 51716931779 (same commit) passed everything but two of the five random sequences with real plug-ins: seed 778 crashed in
REEV-R's message queue and seed 779 in ChowMatrix's, both on the message thread with none of Triad's code in the call that
crashed; both passed again without the Chowdhury plug-ins, and the re-run above passed clean. The workflow shows that step
green either way (continue-on-error): the logs' last lines are what counts. Run 51725862353 never got a Mac.
Not checked here: a real DAW on a real Mac and screen.

## Triad v22 (0.22.0), Triad Time and Triad Split on Windows — 2026-11-12

Commit `ba4d4ae` (branch windows), run 43327814181 (windows-2022 runner, Visual Studio 2022, x64). The same 0.22.0 as
on the Mac, as 64-bit VST3s with Inno Setup installers. Mac run 43327817686 on the same commit passed too (the shared
changes: the Init preset's template Triad made on the heap instead of the stack, test-only fixes).

| Check | Result |
| --- | --- |
| Installers `Triad-v22-0.22.0`, `Triad-Time-0.22.0`, `Triad-Split-0.22.0` (`-Windows-x64-Setup.exe`) | All three built and installed silently (over a simulated `Triad v21.vst3`, removed); plug-ins and `Triad Scanner.exe` in place |
| Dependencies | The three plug-ins and Triad Scanner need only Windows' own DLLs (C++ runtime built in, checked with dumpbin) |
| Integration tests | PASS: all integration tests (the same suite as the Mac's, the screenshots drawn on Windows) |
| Stress | 3,000 random edits while audio plays, 60-plug-in list with 20 that crash when loaded (only Triad Scanner went down): PASS, no crashes, no NaN/Inf output |
| pluginval (strictness 5) | SUCCESS for Triad v22, Triad Time and Triad Split |

Found on the way: the test programs needed more than Windows' 1 MB of stack (64 MB given to them), and one generator
check's margin was within the difference between the Mac's and Windows' pow/exp rounding (11% vs 6.5%; now 3%).
Not checked here: a real DAW on Windows (FL Studio, Ableton) and a real screen; the friends' testing will be the first.

## Triad v22 (0.22.0), Triad Time and Triad Split on macOS — 2026-10-30

Commit `eb4a0ba`, run 41031517398 (macos-15 runner, virtual Apple M1). New in 0.22.0: BAND NOW at the top of the LFO
tab for every LFO, a small TRIGGER beside it with ROUTING a third thinner from just under it (option A, from mock-ups
drawn by the code), and removing the bands + BAND added (in any order) puts the dividers back.

| Check | Result |
| --- | --- |
| Installers `Triad-v22-0.22.0`, `Triad-Time-0.22.0`, `Triad-Split-0.22.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (over simulated Triad ... v21 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| 0.22.0 | 1 to 7 bands added, removed left, right, middle or at random first, and with the added dividers moved by hand: the dividers back where they were; bands with effects, projects and undo as before; BAND NOW, TRIGGER and ROUTING placed for knob, edge and POST LFOs |
| Stress | 3,000 random edits while audio plays: PASS; real plug-ins (55), five random sequences: PASS, no crashes, no NaN/Inf output, all checks held |

Run 41025611557 (same commit): with real plug-ins, one sequence crashed inside Graillon 3's own audio code (its phase
vocoder) and one had 109 removed effects deleted 3 s late (limit 100) on the virtual runner; both passed again without
the Chowdhury plug-ins, and the re-run passed clean.

## Triad v21 (0.21.0), Triad Time and Triad Split on macOS — 2026-10-30

Commit `374d58d`, run 41010941690 (macos-15 runner, virtual Apple M1). Triad v20's fixes renamed so the v number
matches the version (vN = 0.N.0), plus: the BANDS tab's range lane with ends to drag (the LFO's wave stretched to
match; taller, thicker, with grips), SPECTRUM on every LFO's grid, and FULL SPECTRUM beside it.

| Check | Result |
| --- | --- |
| Installers `Triad-v21-0.21.0`, `Triad-Time-0.21.0`, `Triad-Split-0.21.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (over simulated Triad ... v20 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| 0.21.0 range lane and spectrum | A high cut's range dragged by its top end to 10 kHz (peak moved, low points and curve kept), by its bottom end to 1 kHz, never past the other end; inverted and locked (inside the band) too; one undo step; with the mouse on the panel to 8 kHz; SPECTRUM and FULL SPECTRUM on edge and knob LFOs, kept in the settings |
| Stress | 3,000 random edits while audio plays (range ends dragged among them): PASS; real plug-ins (55), five random sequences: PASS, no crashes, no NaN/Inf output, all checks held |

## Triad v20 (0.21.0), Triad Time and Triad Split on macOS — 2026-10-29

Commit `47fcfcf`, run 40999214790 (macos-15 runner, virtual Apple M1). New in 0.21.0: Triad Time installed as its own
plug-in is loaded as Triad's built-in Triad Time (its window always opens; the installed copy is no longer listed;
projects holding it switch over with their settings), and removing an empty band straight after + BAND puts the
dividers back where they were.

| Check | Result |
| --- | --- |
| Installers `Triad-v20-0.21.0`, `Triad-Time-0.21.0`, `Triad-Split-0.21.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (over simulated Triad ... v19 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| 0.21.0 | An installed Triad Time (VST3 and AU descriptions) loads as the built-in; its VST3 state (VST3PluginState / IComponent) and AU state carry over; + BAND then removing an empty band restores the dividers; a band with an effect, or after the dividers moved, is removed as before |
| Stress | 3,000 random edits while audio plays: PASS; real plug-ins (55: the installed Triad Time is now the built-in), five random sequences: PASS, no crashes, no NaN/Inf output, all checks held |

Run 40996829789 (same commit) failed one timing check: monitoring at 96 kHz / 64 samples, Triad silenced 1 block of
7,500 while working in its window (as once before in v15); passed on the re-run.

## Triad v19 (0.20.0), Triad Time and Triad Split on macOS — 2026-10-29

Commit `99ea614`, run 40870888255 (macos-15 runner, virtual Apple M1). New in 0.20.0: Reset band state, an LFO switched
on / off from its tab's light and a tab menu, Reset wave, SOLO on one band alone (Cmd-click adds), Ghost movement in
the band menu, SLOPE for the edges a band-edge LFO moves, the lit spectrum fading with the band's slopes, and an
8192-point spectrum.

| Check | Result |
| --- | --- |
| Installers `Triad-v19-0.20.0`, `Triad-Time-0.20.0`, `Triad-Split-0.20.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (over simulated Triad ... v18 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| 0.20.0 | Reset band state (effects, LFOs and band-edge LFOs gone, mix and volume as new; crossovers and MUTE kept); an LFO off puts its edge back where it is set, on again moves it; Reset wave leaves the edges where they are set (locked and inverted too); SOLO from the strips: band 3 after band 1 is band 3 alone; SLOPE shows and follows the divider it moves |
| Stress | 3,000 random edits while audio plays (SOLO alone, LFO on / off, Reset wave, SLOPE and Reset band state among them): PASS; real plug-ins (57), five random sequences: PASS, no crashes, no NaN/Inf output, all checks held |

## Triad v18 (0.19.0), Triad Time and Triad Split on macOS — 2026-10-28

Commit `0c06358`, run 40813688263 (macos-15 runner, virtual Apple M1). New in 0.19.0: the frequency panel's dividers
stay where they are set while LFOs move the band edges; Ghost movement behind them (a smaller, see-through band with
dotted slopes, the spectrum lit where the band is now; gear menu on / off); LOCK, keeping a band-edge LFO inside its
band (routing card, band menu, the LFO tab in the band's range); the LFO grid redraws its Hz when a divider moves.

| Check | Result |
| --- | --- |
| Installers `Triad-v18-0.19.0`, `Triad-Time-0.19.0`, `Triad-Split-0.19.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (over simulated Triad ... v17 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| Dividers and ghost | While LFOs move the edges, every divider stays where it is set; the panel knows where the edges are set and where they are now; drawn with Ghost movement on and off; the setting is kept |
| LOCK | Band 3's low cut, locked, through 12 random shapes (inverted or not, fast): stayed between 2.76 and 19.4 kHz, the band from 2.5 kHz, band 2's own low edge never moved; locking leaves the edge where it was; the range follows the divider (4 kHz); saved; Sweep the band cannot be locked; the band menu locks and unlocks all |
| Stress | 3,000 random edits while audio plays (LOCK and Ghost movement switched among them): PASS; real plug-ins (57), five random sequences: PASS, no crashes, no NaN/Inf output, all checks held |

Runs 40797321356, 40802907736 and 40808581717 (same commit) each had one or two random sequences with real plug-ins
crash inside a third-party plug-in's own code on the message thread (ChowMatrix's and REEV-R's message queues,
FILT-R's editor), each passing again without the Chowdhury plug-ins; Triad's code was in none of them.

## Triad v17 (0.18.0), Triad Time and Triad Split on macOS — 2026-10-28

Commit `e23d57f`, run 40767244479 (macos-15 runner, virtual Apple M1). New in 0.18.0: SOLO on every band, LFOs on the
band edges (sweep the band, widen / narrow, low cut, high cut) with the Auto Filter style LFO tab, the Hz scale with
the covered range, BAND NOW in the routing card, mute / solo shown in the panel's colours (style C), compact band
footers and a 1.5 times taller frequency panel with a range lane.

| Check | Result |
| --- | --- |
| Installers `Triad-v17-0.18.0`, `Triad-Time-0.18.0`, `Triad-Split-0.18.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (over simulated older Triad installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| SOLO | Band 2 soloed = bands 1 and 3 muted (difference 0); saved; follows moved bands; the panel shows only heard bands lit |
| Band edges | A 9 kHz tone through a band moved up to it: -0.022 dB, blocked -48.6 dB when moved away; closed -33.7 dB, open -0.0002 dB; fast LFOs on every edge stay bounded (peak 0.39); saved; menus; a divider shows an LFO only when it moves it; BAND NOW shows for band-edge LFOs only |
| Stress | 3,000 random edits while audio plays (64 of them band-edge LFO edits): PASS; real plug-ins (57), five random sequences: PASS, no crashes, no NaN/Inf output, all checks held |

GitHub had no Apple Silicon runner free from 7:47 to 13:53 (Pacific): 15 runs were cancelled before they started
("not acquired by Runner of type hosted"); the workflow can now be started on macos-26 as well. The first run of this
release (`a86e9eb`) was cancelled for the divider fix.

## Triad v16 (0.17.0), Triad Time and Triad Split on macOS — 2026-10-27

Commit `8f8f555`, run 40467466418 (macos-15 runner, virtual Apple M1). New in 0.17.0: Triad Time's new layout (PATTERN
menu and its heart, MIX AND SMOOTHING boxes, the shapes browser with search and pages, move-the-wave arrows, selecting
points), VOLUME before TIME by dragging the tabs, the LFO tab in the same layout with ROUTING beside the grid, and
Triad's window 80 taller (1000 x 700).

| Check | Result |
| --- | --- |
| Installers `Triad-v16-0.17.0`, `Triad-Time-0.17.0`, `Triad-Split-0.17.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (Triad v16 over simulated Triad ... v15 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| TIME / VOLUME order | TIME plays first by default and in projects saved before the swap existed; the second half of a bar gated by VOLUME: 0.231 with TIME then VOLUME, 0 with VOLUME then TIME; saved and reopened |
| LFO tab | Grid 660 x 202 beside ROUTING; the dice's straight lines at 30/45/60/75 degrees on it: 81 of 82; the shapes browser shows whole pages, every shape in a folder once, the mouse wheel turns pages |
| Stress | 3,000 random edits while audio plays: PASS; real plug-ins (56): PASS, no crashes, no NaN/Inf output, all checks held |

The first full run of this release (`08566f5`, run 40460787986) passed everything but one random-edit sequence with
real plug-ins (seed 777): a crash inside Graillon 3's own pitch code on the audio thread; the sequence passed without
the Chowdhury plug-ins (the known intermittent third-party crash). Run 40459227622 (`98484c4`) failed one test that
still expected the LFO grid's old 1.87 : 1 shape; it now checks the dice's angles on the grid as shown.

## Triad v15 (0.16.0), Triad Time and Triad Split on macOS — 2026-10-26

Commit `f8bf808`, run 40458528536 (macos-15 runner, virtual Apple M1). New in 0.16.0: every menu in Triad's own look
(no grey menus), knobs as value boxes, the cleaner colour editor (square swatches, hue bar beside the square), the
compact matrix, the LFO selection in the band's colour, and LEARN opening the effect's window (an open one left as it is).

| Check | Result |
| --- | --- |
| Installers `Triad-v15-0.16.0`, `Triad-Time-0.16.0`, `Triad-Split-0.16.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (Triad v15 over simulated Triad ... v14 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| Menus | The gear, plug-in and band menus open in the theme's colours (photographed as they open); the theme's swatches, the chosen item's fill, the value boxes' meters checked pixel by pixel |
| Stress | 3,000 random edits while audio plays: PASS; real plug-ins (56): PASS, no crashes, no NaN/Inf output, all checks held |

Runs 40456516617 (`5b7e4df`) and an earlier one failed on test timing, not on Triad: the plug-in search test looked
50 ms after typing, too soon on a busy runner (now it waits for the search to catch up); before that, one recording
check at 96 kHz / 64 samples silenced 1 block of 7,500 once (passed on the re-run).

## Triad v14 (0.15.0), Triad Time and Triad Split on macOS — 2026-10-22

Commit `8d9ac54`, run 39888064388 attempt 2 (macos-15 runner, virtual Apple M1). New in 0.15.0: favorites with hearts
(shapes, Triad Time's patterns, the FAVORITES folder, plug-ins in the search), the sound behind the grid (waveform or
spectrum, in Triad's LFO tab and Triad Time) and 10,000 TIME patterns.

| Check | Result |
| --- | --- |
| Installers `Triad-v14-0.15.0`, `Triad-Time-0.15.0`, `Triad-Split-0.15.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (Triad v14 over simulated Triad ... v13 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| Favorites | The heart marks and unmarks a shape (the shape stays on the grid), FAVORITES lists them newest first and a heart there takes one out, other folders and other windows show them; Triad Time's pattern hearts put the pattern as drawn in FAVORITES (shared with Triad); plug-in hearts in the search, FAVORITES only, the same favourites as the effect menu |
| The sound behind the grid | SONG: a tone in the first half of each cycle traced there (quiet half 0, 400 of 400 steps this cycle); AUDIO: nothing traced while waiting, a new trace from the left at each restart; Triad Time traces its input across the pattern; spectrum in Triad's LFO tab and Triad Time; defaults: waveform with AUDIO, off with SONG, off in Triad Time |
| TIME patterns | 10,000 (2,000 a folder), all on the grid, in range, each with what its folder is named for, all different; the first 3,000 unchanged; 20 of 20 octave / reverse lines bend 440 Hz as labelled; ALL: 11,049 presets, 1,005 pages |
| Real plug-ins (57) | 5 x 3,000 random edits (each in its own process) all passed: PASS, no crashes, no NaN/Inf output, all checks held |

Attempt 1 failed one check: recording through Triad at 96 kHz / 64 samples, 1 block of 7,500 silenced (the audio thread
found its lock taken for an instant; the check allows none). Every other check passed; none of 0.15.0's new code takes
that lock (the trigger, the trace, the spectrum and the favourites are lock-free). Attempt 2: 0 silenced in every case.
The first v14 run (39886806669) was cancelled to add Triad Time's spectrum.

## Triad v13 (0.14.0), Triad Time and Triad Split on macOS — 2026-10-22

Commit `7915886`, run 39804911083 attempt 4 (macos-15 runner, virtual Apple M1; GitHub is retiring macos-14 and gave
no runner to the four earlier attempts or to run 39782245668, so they never started). New in 0.14.0: plug-in search in
the add / replace effect menu (no Cmd+F), TRIGGER: SONG / AUDIO for each band's LFOs, and 2,000 more TIME patterns
(3,000).

| Check | Result |
| --- | --- |
| Installers `Triad-v13-0.14.0`, `Triad-Time-0.14.0`, `Triad-Split-0.14.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (Triad v13 over simulated Triad ... v12 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| Plug-in search | Names starting with what is typed, then a word in the name, then anywhere (spaces and dashes ignored: "proq3" finds Pro-Q 3), the maker, several words; favourites first among equals; crashed plug-ins left out; in Triad's window it narrows as you type, Down / Return load the chosen one into a new slot, no match loads nothing |
| Audio trigger | Waits at the start until sound comes in; starts within the band filter's delay (a 60 Hz tone in band 1) and on the very sample with LISTEN: FULL (1300 for 1300); plays at the song's tempo; restarts after 100 ms of quiet; back to waiting after two bars of quiet; a square LFO on the band's volume switches it off an eighth after the sound (RMS 0.354 / 0.001 / 0.354); LISTEN BAND / FULL, every hit (8 of 8) / after a pause (1), the threshold; saved with the project, undo and redo |
| TIME patterns | 3,000 (600 a folder), all on the grid and within a bar back, each with what its folder is named for, all different; the first 1,000 unchanged; 20 of 20 octave / reverse lines bend 440 Hz as labelled; ALL: 4,049 presets, 369 pages |
| Real plug-ins (43) | 5 x 3,000 random edits (each in its own process; now also switching bands between SONG and AUDIO) all passed: PASS, no crashes, no NaN/Inf output, all checks held. Fewer effects than before (43, was 57): GitHub's API gave no release list for six free plug-ins in this run (Surge XT, Dragonfly, ChowCentaur, GATE-12, TIME-12, REEV-R); the install script now asks up to 4 times |

## Triad v12 (0.13.0), Triad Time and Triad Split on macOS — 2026-10-21

Commit `2f0ca59`, run 39701905878 (macos-14 runner, virtual Apple M1), passed on its first attempt. New in 0.13.0:
1,000 TIME patterns trained on Thomas's Gross Beat banks (five TIME folders), the ALL folder (2,049 presets), page
jump, the dice's sources (Triad: INFILTRATOR / SHAPERBOX; Triad Time TIME: GROSS BEAT / TIME PRESETS; VOLUME: GROSS
BEAT / INFILTRATOR) and Chaos adding triangles, squares and points on Triad's LFO dice only.

| Check | Result |
| --- | --- |
| Installers `Triad-v12-0.13.0`, `Triad-Time-0.13.0`, `Triad-Split-0.13.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (Triad v12 over simulated Triad ... v11 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| TIME folders and ALL | 1,000 patterns, 200 per folder, all on the grid and all different, none a copy of a bank pattern; their octave and reverse lines bend a 440 Hz tone as labelled; ALL: 2,049 presets, 187 pages |
| Dice sources | GROSS BEAT (TIME): every pattern bends, chops or tape-stops; lines octave down 456, reverse 545, octave up 35, other 41 (500 patterns); TIME PRESETS: the patterns themselves at Chaos 0, none at Chaos 100; GROSS BEAT (VOLUME): 98% gates; SHAPERBOX: repeats cells as the presets do (74% at Chaos 0, 50% at 100), 400 different of 400 |
| Chaos on Triad's LFO dice | Chaos 10 to 100 (100 shapes): INFILTRATOR peaks 251 to 1,471, squares 391 to 1,683, points 1,508 to 5,369; SHAPERBOX peaks 131 to 393, squares 619 to 1,370, points 1,644 to 3,364; never a flat line; Triad Time's dice gives the same shapes as before, seed for seed |
| Real plug-ins | 5 x 3,000 random edits (each in its own process) all passed: PASS, no crashes, no NaN/Inf output, all checks held |

## Triad v11 (0.12.0), Triad Time and Triad Split on macOS — 2026-10-21

Commit `8c0a318`, run 39596029864 (macos-14 runner, virtual Apple M1), passed on its first attempt. New in 0.12.0:
colour themes (six ready-made, custom, saved by name, random colourways) in all three plug-ins, the Edit colours panel
with a colour picker, and theme colours kept clear of the ten band colours.

| Check | Result |
| --- | --- |
| Installers `Triad-v11-0.12.0`, `Triad-Time-0.12.0`, `Triad-Split-0.12.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (Triad v11 over simulated Triad ... v10 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| Themes | Ready-made themes readable, their colours at least 23.6 (delta E) from every band colour (the bands are 18.1 apart), every band at contrast 4.4 or more on their panels, grids and buttons; Triad's own theme drawn exactly as before; a band's own colour picked for a theme colour is moved clear of it; open windows of Triad, Triad Time and Triad Split follow a theme change at once, and one made in another plug-in through Triad.settings; Custom and saved themes read back the same; CANCEL restores the previous theme |
| Random colourways | 300 rolls: all readable, all at least 20 from every band colour, accent and lines at least 27 apart, 297 different backgrounds |
| Real plug-ins (57) | 5 x 3,000 random edits (each in its own process) all passed: PASS, no crashes, no NaN/Inf output, all checks held |

## Triad v10 (0.11.0), Triad Time and Triad Split on macOS — 2026-10-20

Commit `73de26a`, run 39518825780 attempt 2 (macos-14 runner, virtual Apple M1). New in 0.11.0: Triad Time's grid with
ShaperBox's proportions (3.48 : 1 across the whole window, knobs underneath; ShaperBox's labels and diagonal stripes)
and pitch labels on the TIME lines (FWD / REV and semitones, FREEZE; Off / While dragging / Always in the settings).

| Check | Result |
| --- | --- |
| Installers `Triad-v10-0.11.0`, `Triad-Time-0.11.0`, `Triad-Split-0.11.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (Triad v10 over simulated Triad ... v9 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| Triad Time grid and pitch | Grid 1020 x 293 (aspect 3.481, ShaperBox 3.48); a cut from 0 to -1/16 over 1/8: 440 Hz in, 219.98 Hz out (-12 st); labels FWD -12 / -5 / -24 / +12 / +24 st, REV 0 / -12 / +12 st, FREEZE; the setting reaches an open window; Triad's LFO tab unchanged |
| Real plug-ins (57) | 5 x 3,000 random edits (each in its own process) all passed: PASS, no crashes, no NaN/Inf output, all checks held |

Sequence 779 crashed in two earlier runs of this release (0e82182 attempt 1: inside REEV-R's own message handling;
73de26a attempt 1: the allocator found the heap damaged while Triad deleted a Dragonfly Hall Reverb, just after
ChowMatrix and other Chowdhury plug-ins went); both times the sequence passed without the Chowdhury plug-ins, and the
whole run passed when repeated. 0e82182 attempt 2 failed one new test (an open window took over 1.3 s to pick up a
changed pitch-label setting); windows now check twice a second and the test allows 5 s.

## Triad v9 (0.10.0), Triad Time and Triad Split on macOS — 2026-10-20

Commit `bda7754`, run 39484490130 attempt 2 (macos-14 runner, virtual Apple M1). New in 0.10.0: Triad Time's grid laid
out as ShaperBox's (64 columns and 16 rows for a 1-bar pattern, TIME reaching one pattern length back, labels 0 ...
-4/4) and training the generator with the green check and the red X.

| Check | Result |
| --- | --- |
| Installers `Triad-v9-0.10.0`, `Triad-Time-0.10.0`, `Triad-Split-0.10.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (Triad v9 over simulated Triad ... v8 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six; integration tests passed |
| Triad Time grid | 64 x 16 at GRID 1/64 for 1 bar, snapping to every line; Triad's LFO grid unchanged (8 rows, 16 steps); Thomas's ShaperBox teeth (0 to -1/16 over a 1/16) hold the sound still; half speed 440 Hz in, 220.003 Hz out; patterns saved before 0.10 keep their delays |
| Generator training | Liking straight shapes and disliking curvy ones (40 ratings, Angular 100 / Soft 60): curvy segments 48% untrained, 6% trained; a disliked shape never comes back; ratings saved and read back |
| Real plug-ins (57) | 5 x 3,000 random edits (each in its own process) all passed: PASS, no crashes, no NaN/Inf output, all checks held |

The first attempt of this run (and run 39434712987) had sequence 779 crash inside a third-party plug-in's own message
handling (REEV-R; ChowMatrix before, in `juce::MessageQueue::runLoopSourceCallback`), at the same edit; the sequence
passed without the Chowdhury plug-ins and the whole run passed when repeated.

## Triad v8 (0.9.0), Triad Split and Triad Time on macOS — 2026-10-19

Commit `7b927f6`, run 39372839847 (macos-14 runner, virtual Apple M1). New in 0.9.0: Triad Split (split mode, its own
VST3 / AU with its own installer: link groups, PLAY, band outputs), the frequency panel shared by Triad and Triad
Split, and a smoother, sharper interface (up to 120 frames a second, stepping down to 60 under load; automation and
playheads move on every frame; cached pictures drawn pixel for pixel).

| Check | Result |
| --- | --- |
| Installers `Triad-v8-0.9.0`, `Triad-Time-0.9.0`, `Triad-Split-0.9.0` (`-macOS-AppleSilicon.pkg`) | All three built and installed (Triad v8 over simulated Triad ... v7 installs, all removed); AU VALIDATION SUCCEEDED for all three; pluginval SUCCESS for all six (VST3 and AU each); integration tests passed |
| Triad Split sound | Three Triad Splits playing band 1, 2 and 3 add up to one playing ALL with a difference of 0; ALL vs Triad with 3 empty bands: 1.2e-7; a tone comes out of its own band at full level and at least 24 dB down in the others; band outputs equal the bands |
| Triad Split links | A divider moved on one moves the sound of the others within a block and their windows on the next tick; bands added or removed follow, PLAY moves with its band (a removed band's track plays NONE), a linked track stays silent while its band moves; joining a group takes its bands; saved and reopened with or without the others; the installed VST3 and AU link with each other and with a third build in the same process |
| Frame rate | 120 frames a second while drawing is quick, 60 when frames take too long or the audio is busy, back to 120 afterwards; playheads carry on between audio blocks; spectrum frame 1.3 ms at 1x / 3.3 ms at 2x (a frame at 120 fps has 8.3 ms) |
| Real plug-ins (57, with Triad Split VST3 and Triad Time VST3 / AU / built in) | 5 x 3,000 random edits (each in its own process) all passed: no crash, no NaN/Inf from Triad; up to 110 effects loaded at once; memory up to 3.4 GB. The Triad Split AU is not loaded inside Triad (its 10 band outputs cannot be switched off as an Audio Unit; inside Triad it has no use) |

An earlier run of the same code (1e463f2) had one of five random-edit sequences crash inside ChowMatrix's own message
handling (`juce::MessageQueue::runLoopSourceCallback`, "pure virtual function called"), the known intermittent
third-party issue; that sequence passed without the Chowdhury plug-ins, and the whole run passed when repeated.

## Triad v7 (0.8.0) and Triad Time on macOS — 2026-10-19

Commit `8de47bc`, run 39350295768 (macos-14 runner, virtual Apple M1). New in 0.8.0: Triad Time (built into Triad, and its
own VST3 / AU with its own installer), MUTE on every band, the song position for effects played in pieces, the shared
shape panel.

| Check | Result |
| --- | --- |
| Installers `Triad-v7-0.8.0-macOS-AppleSilicon.pkg`, `Triad-Time-0.8.0-macOS-AppleSilicon.pkg` | Both built and installed (Triad v7 over simulated Triad ... v6 installs, all removed); AU VALIDATION SUCCEEDED for both; pluginval SUCCESS for all four (Triad v7 VST3 / AU, Triad Time VST3 / AU); integration tests passed |
| Triad Time sound | Untouched: identical to the input, 0 latency; one beat back: exactly 24,000 samples late at 120 bpm; half speed: 440 Hz in, 220.003 Hz out; reverse: backwards at normal speed; 1/16 repeats: biggest step 0.036 with 8 ms smoothing vs 0.38 without (the tone's own: 0.029); gates follow 120 and 90 bpm exactly; attack / release without clicks; inside Triad with a knob link (played in 64-sample pieces): within 6e-8 of Triad Time alone |
| Band MUTE | All muted: silence; band 2 muted: 7% of white noise's energy taken out, the rest plays; mutes stay with their bands when bands are added or removed |
| Real plug-ins (56, with Triad Time VST3, AU and built in) | 56 of 56 removed and deleted 14 times each without a problem; Triad Time's 9 knobs link to LFOs, LEARN and undo work in all three; 5 x 3,000 random edits (each in its own process) all passed, no NaN/Inf, 0 removed effects late; recording and pitch-correction sections passed |

## Triad v6 (0.7.0) on macOS — 2026-10-19

Commit `e1b9db7`, run 39326757744 (macos-14 runner, virtual Apple M1). New in 0.7.0: PRE and POST chains (also in
the LFO and MATRIX tabs), all dividers in one click, slope timing, faster latency follow, effects prepared and
released outside the audio lock, removed effects deleted in steps (window first, effect 0.4 s later, at least 1.5 s
after removal, a few copies per tick), recording and pitch-correction stress tests with Graillon 3 Free.

| Check | Result |
| --- | --- |
| Installer `Triad-v6-0.7.0-macOS-AppleSilicon.pkg` | Built and installed over simulated Triad, v2 ... v5 installs; AU VALIDATION SUCCEEDED; pluginval SUCCESS (VST3 and AU); integration tests passed (incl. live vocals with an Auto-Tune stand-in, PRE / POST, LFO and MATRIX panels, all dividers) |
| Removing effects, each of the 53 real effects on its own process | 53 of 53 loaded, played, window opened, removed and deleted 14 times each without a problem |
| Random edits, real effects (5 x 3,000, each in its own process, one format per plug-in, VST3 / AU alternating) | All passed, no NaN/Inf; up to 113 effects loaded at once; removed effects waiting to be deleted at most 277 (6 of them 3 s late, once); memory up to 3.4 GB |
| Recording through Triad (Graillon 3 in PRE, 3 bands at 250 Hz / 2.5 kHz, real effects, every LFO on, window open, save every second) | 32 / 64 / 128 samples at 48 kHz, 64 at 44.1 and 96 kHz: 0 blocks silenced by Triad, 1 dropout in 13,781 blocks (44.1 kHz), 0 not-a-number; Triad's work 4-11% of the buffer on average. Layout changes while recording: undo silenced 4.6 ms on average (worst 8 ms), redo 1.4 ms, add / remove band, LIVE, bypass, load 0.1 ms (worst 1.3 ms), dividers, drag, remove 0 |
| Pitch correction, sung take A2-G3 (20 cents off, vibrato), Graillon 3 VST3 and AU at 48 kHz | Reports 22.4 ms; heard 15.0 ms on a plain track and in Triad with one band (identical sample for sample), 16.0 ms in PRE with 3 bands at 24 dB/oct (0.3 dB from the plain track), 24 ms with a copy in each band at 24 dB/oct (4.2 dB different), 32 ms at 96 dB/oct (6.8 dB different); notes 8.9 cents off after correction (7.0-9.4 split) |
| Live monitoring, Triad alone and a real vocal chain | 0 samples latency at every slope and band count; 0 silenced blocks |
| Knob linking, real effects | 53 of 53 have knobs to link; knobs followed in 49, the sound in 51, LEARN and undo worked in 53 |

Earlier v6 runs, all fixed or explained before this one:
- `1d77d05`: crash in ChowMatrix's own message queue ("pure virtual function called") after a project reload
  retired about 50 effects at once.
- `e9c9b1c`, `157dfce`: removed effects piled up (deleted one per tick; 3,794 waiting and 2.8 GB locally) and the
  runner killed the test; deletion was made to keep up.
- `1b4bec6`, `3a341d5`, `701d75d`, `20a406c`: the same kind of crash inside ChowMatrix's or FILT-R's own message
  queue during the second or third 3,000-edit sequence, with every effect fine on its own (section 0) and, once,
  nothing deleted for 1.6 s before it. Sequences now run one per process with one format of each plug-in. Seed 779
  crashed once that way (in ChowMatrix, 90 ms after a batch of deletions) and passed in the final run: an
  intermittent crash inside third-party JUCE plug-ins under thousands of fast edits remains possible.

## Triad v5 (0.6.0) on macOS — 2026-10-18

Commit `3042036`, run 39105684238 (macos-14 runner, virtual Apple M1, 3 cores; the run before it, `a3c5ba1` /
39103531873, also passed and found the undo issue fixed in `3042036`). New in 0.6.0: LFOs on the knobs inside
effects (list and LEARN), undo / redo arrows, Copy / Paste plugin state, dragging effects up and down, the LAT
tooltip breakdown, the "Triad v5" name.

| Check | Result |
| --- | --- |
| Installer `Triad-v5-0.6.0-macOS-AppleSilicon.pkg` | Built and installed over simulated Triad, v2, v3 and v4 installs (all removed); AU VALIDATION SUCCEEDED; pluginval SUCCESS (VST3 and AU); integration tests passed (incl. knob linking, undo / redo, plugin clipboard, slot dragging) |
| Knob linking with the 51 real effects (each in its own process) | 51 of 51 have knobs to link (median 15, up to 666); an LFO on up to 4 knobs each: the knobs followed in 47 (BYOD, GATE-12 and ChowMatrix AU step or limit them), the sound followed in 49; LEARN linked a knob in 51 of 51; none crashed (AUPitch crashed in 0.5.0's probe, which moved knobs every 128 samples from outside Triad) |
| Undo with the 51 real effects | A knob turned (as in its window) and undone came back in 51 of 51 (45 before `3042036`: three Chowdhury effects keep a knob out of their saved settings; undo now also keeps knob positions) |
| Undo, 200 effects in one Triad | Snapshot 72 ms with real effects (13 ms with the test effect); undoing a removed effect 56 ms (it is loaded again, the other 199 stay loaded); undoing a slot mix 52 ms; redoing both 107 ms |
| Stress tests (test effects; 51 real effects, 5 x 3,000 random edits) | All passed, no NaN/Inf output; each real sequence had 121-141 undo / redo clicks, 58-65 copy / paste plugin state, 43-69 slot drags, 65-92 knob links / LEARN; live monitoring: 0 silenced blocks |
| Drawing, whole window at 1x / 2x | BANDS 4.0 / 11.4 ms; LFO 1.5 / 4.0 ms; MATRIX 1.7 / 5.8 ms; crossover display per frame 1.8 / 3.3 ms |

## Triad v4 (0.5.0) on macOS — 2026-10-17

Commit `479315b`, run 39096363512 (macos-14 runner, virtual Apple M1). New in 0.5.0: latency and CPU meters, LIVE,
startup preset and Initialize, 60 fps animation with cached drawing, close-up fixes.

| Check | Result |
| --- | --- |
| Installer `Triad-v4-0.5.0-macOS-AppleSilicon.pkg` | Built and installed; AU VALIDATION SUCCEEDED; pluginval SUCCESS (VST3 and AU); integration tests passed (incl. startup preset, Initialize, latency/CPU meters, LIVE, GUI stress) |
| Stress tests (test effects; 51 real effects, 5 x 3,000 edits incl. LIVE on/off) | All passed; no NaN/Inf output; live monitoring: 0 silenced blocks |
| Drawing, whole window at 1x / 2x (Retina) | BANDS 9.2 / 13.0 ms; LFO 2.2 / 3.9 ms (0.4.3: 10.0 / 31.9); MATRIX 1.6 / 7.1 ms |
| Drawing per frame (what moves) at 2x | Crossover display 3.8 ms (was 9.0, the whole display); LFO grid playhead strip under 0.1 ms (was the whole grid, 24.7 ms); band meter and knob dot about 0.1 ms |
| LFOs on parameters inside effects (feasibility) | 50 of 51 effects expose automatable parameters (median 15, up to 666); moved from the audio thread every 128 samples for 2 s: the sound followed in 48, values read back exactly in 42 (the rest step or limit them, e.g. AU versions of chowdsp and Tilr effects); 1 crashed inside its own code: Apple's AUPitch (its Rate) |

## Triad v4 (0.4.3) on macOS — 2026-10-17

Commit `801c304`, run 39027201610 (macos-14 runner, virtual Apple M1, 3 cores). New in 0.4.3: no dropouts from
Triad's latency timer or from saving; the live vocal monitoring test (TriadStress section 4).

| Check | Result |
| --- | --- |
| Installer `Triad-v4-0.4.3-macOS-AppleSilicon.pkg` | Built and installed; AU VALIDATION SUCCEEDED; pluginval SUCCESS (VST3 and AU); integration tests passed |
| Stress tests (test effects; 51 real effects, 5 x 3,000 edits) | All passed; no NaN/Inf output |
| Latency Triad adds | 0 samples at every slope (6-96 dB/oct) and band count (3 and 10 bands); measured with an impulse |
| Effects that add latency (11 of 51) | BYOD 4 samples, CHOWTapeModel 39, FILT-R 49, AUPeakLimiter 96, AUDynamicsProcessor and AUMultibandCompressor 256, AUPitch 3,719, AUNewPitch 4,096; Triad reports exactly the largest band total (measured: AUNewPitch, 4,096) |
| Crossover phase (group delay of the bands added back) | 24 dB/oct: 2.0 ms at 250 Hz, 0.3 ms at 1 kHz; 96 dB/oct: 12.3 ms at 250 Hz, 1.1 ms at 1 kHz; 6 dB/oct: none |
| Real-time, 48 kHz, window open, autosave every second | Default 3 bands: 0.5-1.5% of each buffer's time at 32-256 samples; 5-effect vocal chain with LFOs: 2-6%; 10 bands at 96 dB/oct: 11-35%. Silenced blocks (dropouts): 0 in every case (before 0.4.3: about 1 in 4,500 with the window open) |

## Triad v4 (0.4.2) on macOS — 2026-10-17

Commit `d60948b`, run 39010733817 (macos-14 runner; same plug-in as `bd68d52`, run 39010122678, which also passed). New in 0.4.2: EXTRA and USER folders in the LFO palette.

| Check | Result |
| --- | --- |
| Installer `Triad-v4-0.4.2-macOS-AppleSilicon.pkg` | Built and installed; AU VALIDATION SUCCEEDED; pluginval SUCCESS (VST3 and AU) |
| LFO presets | 1,049 shapes in 14 folders (EXTRA: 355, each also filed under its type); every page reachable |
| USER folder | Save, same-name save, recall exact shape, rename, delete; folder lists the saved shapes a page at a time |
| Stress test, test effects | Passed; 94 LFO palette edits (folders, pages, USER save/delete, dice) while audio plays |
| Stress test, real plug-ins (51 effects) | All passed: 5 x 3,000 random edits incl. 82-105 palette edits each, 25-38 copy/paste band state, 42-58 slope changes; no NaN/Inf output |

## Triad v4 (0.4.1) on macOS — 2026-10-16

Commit `20119a3`, run 39006301559 (macos-14 runner). New in 0.4.1: LFO generator, preset folders with pages, slopes up to 96 dB/oct, copy / paste band state.

| Check | Result |
| --- | --- |
| Installer `Triad-v4-0.4.1-macOS-AppleSilicon.pkg` | Built and installed; AU VALIDATION SUCCEEDED; pluginval SUCCESS (VST3 and AU) |
| Every slope, 6 to 96 dB/oct | Bands add back flat (max error 3e-5); shapes match Butterworth / Linkwitz-Riley (max 2.5e-5); 96 dB/oct: -96.5 dB one octave away |
| Ten bands with mixed slopes (up to 96 dB/oct) | Flat (max error 7.9e-5) |
| Copy / paste band state | Same effects with the same settings, slot mixes, LFOs, band mix and volume; source unchanged; across two Triads; band menu items |
| LFO presets | 339 shapes in 13 folders (75 hand-made, 6 x 44 generated); every page reachable, mouse wheel turns pages |
| Stress tests (test effects; 20 real VST3s and Apple AUs) | All passed, including 35-45 random copy/paste band state edits and slopes up to 96 dB/oct; no NaN/Inf output |

## Triad v4 (0.4.0) on macOS — 2026-10-16

Commit `6da619b`, run 38988111461 (macos-14 runner). New in 0.4.0: crossover slope dot, 6–48 dB/oct.

| Check | Result |
| --- | --- |
| Installer `Triad-v4-0.4.0-macOS-AppleSilicon.pkg`, removes Triad / v2 / v3 | Built and installed; AU VALIDATION SUCCEEDED; pluginval SUCCESS (VST3 and AU) |
| Every slope, 6 to 48 dB/oct | Bands add back flat (max error 3e-5); low/high shapes match Butterworth / Linkwitz-Riley (max 2.4e-5); two octaves away: -12.5 dB at 6 dB/oct ... -97.6 dB at 48 dB/oct |
| Ten bands with mixed slopes | Flat (max error 4.5e-5) |
| Slopes changed 30 times while playing | No clicks (largest sample step = the input sines' own) |
| Slope parameters | Saved and recalled; earlier projects open at 24 dB/oct; slopes move with their crossovers |
| Slope dot UI | Drag up/down, readout list, double-click reset, arrow keys, host gestures balanced |
| Real plug-ins (51 effects), 5 x 3,000 random edits incl. slope changes | All passed; FILT-R and AUNewPitch produced NaN at times, silenced by Triad |

## Triad v3 (0.3.2) on macOS — 2026-10-16

Same runner; commit `02ebf2d`, run 38953057961. 0.3.2 keeps one idle copy of each third-party effect loaded for the session (see 0.3.1, "Still open").

| Check | Result |
| --- | --- |
| Installer `Triad-v3-0.3.2-macOS-AppleSilicon.pkg`, auval, pluginval (VST3 + AU) | Built; AU VALIDATION SUCCEEDED; pluginval SUCCESS for both |
| Integration tests, standard stress test | All passed (including: removed effects deleted after their pending messages, one idle copy kept per effect) |
| Real plug-ins (51 effects) | All sections passed: 200 effects with every LFO on (LFO cost 1.3%), reopened in 6.1 s; **all five 3,000-edit sequences passed** (15,000 edits, up to 69 effects at once); 24 instances; plug-in list |
| Invalid audio caught | FILT-R (VST3 and AU), and Apple's AUDistortion and AUPitch, produced NaN/Inf at times during the random edits (sample-rate changes, automation); Triad silenced it each time and no NaN/Inf reached the output |

## Triad v3 (0.3.1) on macOS — 2026-10-16

GitHub Actions `macos-14` runner (Apple M1, virtualised, 3 cores, no GPU), macOS 14.8, JUCE 8.0.12; commit `c03321e`, run 38902310830.

| Check | Result |
| --- | --- |
| AU and VST3 build, installer `Triad-v3-0.3.1-macOS-AppleSilicon.pkg` | Built; 3.2 MB per format, helper 326 KB, package 3.2 MB |
| Apple `auval -v aufx Trid Tsrt` | AU VALIDATION SUCCEEDED |
| pluginval, strictness 5 (GUI tests skipped) | VST3: SUCCESS; AU: SUCCESS |
| Integration tests | All passed, including: an effect whose sidechain input cannot be switched off (fed silence), an effect that outputs NaN (silenced, restarted 3 times, bypassed), effects and windows deleted only after their own pending messages (removed, or Triad closed) |
| Standard stress test (test effect + Apple AUs) | Passed: 200 effects with all 220 LFO routes on (LFO cost 5%), 3,000 random edits while playing, 24 instances, 60-plug-in scan with 20 crashing |
| Real third-party plug-ins | 51 effects (VST3 + AU): Surge XT Effects, BYOD, ChowCentaur, ChowMatrix, ChowMultiTool, ChowPhaser Mono/Stereo, CHOW Tape Model, Dragonfly ER/Plate/Room/Hall, Airwindows Consolidated, GATE-12, TIME-12, FILT-R, REEV-R, wolf-shaper, 16 Apple AUs. Every one loaded and opened its window on top of Triad |
| Real plug-ins: big project | 200 effects, all LFOs on: no NaN; saved (3 MB) and reopened in 5.8 s |
| Real plug-ins: 5 x 3,000 random edits | Run 38898025628: all five sequences passed (15,000 edits). Run 38902310830: four passed; the fifth crashed once inside FILT-R's own message handling (see below) |
| Real plug-ins: 24 instances, plug-in list | Passed (run 38898025628) |

Problems found with real plug-ins and fixed in 0.3.1:

- Surge XT Effects (AU) was refused: its sidechain input cannot be switched off. It now loads; the sidechain is fed silence.
- ChowMatrix crashed (pure virtual call) when deleted before a message it had posted to itself arrived — after loading, playing, or when a whole Triad was closed. Removed effects, closed effect windows and the effects of a closed Triad now go to a shared "graveyard" and are deleted about a second later.
- FILT-R sometimes outputs NaN. Triad now silences invalid audio from any effect, restarts the effect up to three times, then bypasses it with a message.
- The integration test process crashed at exit when the graveyard was deleted after singletons it needs; an empty graveyard now deletes itself so the next one is made after them.

Still open:

- Rare crash inside FILT-R / REEV-R (tiagolr) message handling (`juce::MessageQueue::runLoopSourceCallback`, SIGSEGV), seen twice in about 30,000 machine-speed edits, right after the last instance of the plug-in was deleted. It looks like the plug-in shutting its own JUCE copy down while one of its messages is being delivered. Possible Triad-side workaround: keep one idle instance of each plug-in loaded for the session.
- Plug-in windows drawn with OpenGL (Dragonfly) are opened but not left on screen on the CI Mac, which has no GPU (software OpenGL stalls for minutes).

## Triad v2 (0.2.2) on macOS — 2026-10-15

GitHub Actions `macos-14` runner (Apple M1, virtualised, 3 cores), macOS 14.8, Xcode 15.4, JUCE 8.0.12; `Build-Mac.command` run unmodified (commit `8f6a818`). Also built and tested on Linux (debug) before the Mac run.

| Check | Result |
| --- | --- |
| AU and VST3 build (arm64, Release, macOS 12.0+) | Built; each bundle contains `Contents/Helpers/Triad Scanner` |
| Shipped binary size (stripped) | 2.9 MB per format; Triad Scanner helper 326 KB |
| Installer `Triad-v2-0.2.2-macOS-AppleSilicon.pkg` | 2.9 MB; installs over an earlier "Triad"; signatures valid; installed helper runs |
| Apple `auval -v aufx Trid Tsrt` | AU VALIDATION SUCCEEDED |
| pluginval, strictness 5 (GUI tests skipped) | VST3: SUCCESS; AU: SUCCESS |
| All earlier audio, recall and UI checks | Passed (max error ≤ 6e-8) |
| Slots | Bands start with one slot; slots added and removed; 16-effect chain on one band (1,168 samples) recalled exactly |
| Triad 0.2.0/0.2.1 project | Slot positions and slot mixes recalled; old slot parameters dropped |
| Effects-only list | Nothing loaded inside Triad: plug-ins read from moduleinfo.json, Audio Unit registry, or Triad Scanner. A plug-in that aborts on load and one that hangs (stopped after 2 s) only affect the helper |
| Stress: 200 effects in one Triad (VST3 + 20 Apple AUs, 10 bands × 20 slots) | Loaded in 0.1 s; 20 s of audio at 4.7 ms per 256-sample block (89% of one core); saved and reopened complete |
| Stress: 3,000 random edits while audio plays on another thread | Bands, slots, effects, mixes, windows, project reloads, sample-rate changes: no crash, no NaN/Inf |
| Stress: 24 instances, 288 hosted effects | Created in 0.3 s; closed cleanly; 40 open/close cycles |
| Stress: plug-in list of 60, 20 of which crash | 4.9 s first scan, 0.2 s from cache; Triad unaffected |

The CPU figures above come from a shared virtual Mac with Apple's reverbs and dynamics processors in every chain; real projects depend on the effects used, and DAWs spread tracks across cores.

## Triad v2 (0.2.1) on macOS — 2026-10-15

GitHub Actions `macos-14` runner (Apple M1, virtualised), macOS 14.8, Xcode 15.4, CMake 4.4, JUCE 8.0.12; `Build-Mac.command` run unmodified (commit `384f566`). 0.2.1 renames the installed plug-in to "Triad v2"; the audio code is the same as 0.2.0.

| Check | Result |
| --- | --- |
| AU and VST3 build (arm64, Release, macOS 12.0+) | Built |
| Shipped binary size (stripped) | 2.9 MB per format |
| Installer `Triad-v2-0.2.1-macOS-AppleSilicon.pkg` | 2.6 MB; AU and VST3 choices; arm64, ad-hoc signed, not relocatable |
| Upgrade over an earlier "Triad" | Old `Triad.vst3` / `Triad.component` removed; `Triad v2` installed; auval lists "Triad v2" |
| Installed with `sudo installer` | Both bundles in `/Library/Audio/Plug-Ins`; signatures valid |
| Apple `auval -v aufx Trid Tsrt` | AU VALIDATION SUCCEEDED |
| pluginval, strictness 5 (GUI tests skipped) | VST3: SUCCESS; AU: SUCCESS |
| Crossover reconstruction, 1–10 bands | Max error 2.7e-7 against a cascade of JUCE all-pass filters |
| Built-in Linkwitz–Riley filter vs JUCE | Max error 0 at 44.1, 48 and 96 kHz |
| One effect per band, band mix 0/50/100% | Max error ≤ 3e-8 |
| Slot mix 50%, slot + band mix together | Max error ≤ 6e-8 |
| Three-effect chain on one band, other bands latency-aligned (219 samples) | Max error 2.2e-8 |
| Bypassed slot (latency and processing removed), slot at 0%, moving a slot | Max error 1.5e-8; mix knob travels with the effect |
| Add a band at 1 kHz with effects loaded; remove a band | Effects and mixes stay with their bands; max error ≤ 3e-8 |
| Ten bands with a ten-effect chain (730 samples), save and recall | Max error 3e-8 |
| Project recall with edited hosted state; outer Triad VST3 with nested effects | Max error ≤ 6e-8 |
| Triad 0.1 project opened in 0.2 | Effect in band 2, crossovers 300 Hz / 3 kHz; max error 3e-8 |
| Missing plug-ins | Reported; slots pass audio; stored state preserved |
| Effects-only list | Test effect listed; test instrument and a metadata-less instrument excluded; crash-marked plug-in skipped; cache reused |
| Audio Unit hosting | Apple AUDelay listed as an effect and hosted in a slot |
| Effect windows | Open on load and on click; close cleanly |
| Interface | Rendered with 3, 5 and 10 bands, live spectrum visible |

## Triad 0.1.1 on macOS — 2026-10-15

GitHub Actions `macos-14` runner (Apple M1, virtualised), macOS 14.8, Xcode 15.4 / Apple clang 15, CMake 4.4, JUCE 8.0.12 at the pinned commit; `Build-Mac.command` run unmodified, commit `443b180`.

| Check | Result |
| --- | --- |
| AU and VST3 build (arm64, Release, macOS 12.0+) | Built |
| Shipped binary size (stripped) | 2.6 MB per format (was 3.5 MB before the size work) |
| Installer `Triad-0.1.1-macOS-AppleSilicon.pkg` | 2.4 MB; AU and VST3 choices; payload verified arm64, ad-hoc signed, not relocatable |
| `sudo installer -pkg ... -target /` | Installed to `/Library/Audio/Plug-Ins/Components` and `/Library/Audio/Plug-Ins/VST3`; signatures valid |
| Apple `auval -v aufx Trid Tsrt` | AU VALIDATION SUCCEEDED |
| pluginval, strictness 5 (GUI tests skipped) | VST3: SUCCESS; AU: SUCCESS |
| Integration tests (native arm64) | All passed, including the native hosted-effect editor window, which is skipped on headless Linux |
| Built-in Linkwitz–Riley filter vs JUCE `dsp::LinkwitzRileyFilter` | Max error 0 at 44.1, 48 and 96 kHz |

Still to check by hand: Ableton Live and FL Studio scanning, playback, automation, project recall and offline rendering with your own third-party effects. The installer is ad hoc signed, not Developer ID signed or notarized.

## Triad 0.1.1 source validation (Linux)

Completed 2026-09-29 (Los Angeles time) / 2026-09-30 UTC.

### Built successfully

Ubuntu x86-64; GCC 13.3; CMake 3.28.3; JUCE 8.0.12 at commit `29396c22c93392d6738e021b83196283d6e4d850`; Release configuration.

- Triad VST3 plugin bundle
- Triad standalone executable
- Triad Test Effect VST3 bundle
- TriadTests integration-test executable
- Updated draggable-crossover UI compiled into the VST3 and standalone targets
- Mac helper scripts passed shell syntax validation

The source archive deliberately omits Linux binaries: they cannot be installed into the user's Mac DAWs.

### Passed

| Check | Result |
| --- | --- |
| Logarithmic frequency-to-position mapping | Round-trip checks passed across the display range |
| Actual handle mouse callbacks | Move the crossover, preserve click offset, and notify host parameter listeners |
| Automation gesture lifecycle | Begin/end balanced, including closing the view during a drag |
| Band ordering and sample-rate guard | No crossover crossing; cutoff limited below Nyquist |
| Narrow-band hit areas | Both handles remain reachable when their hit rectangles overlap |
| Keyboard, fine adjustment, and double-click reset | Passed |
| External automation and project recall | Handle positions and crossover values update correctly |
| Empty slots with a block larger than the prepared size | Exact reference match |
| Three-band sum against an independent pair of all-pass filters | Maximum sample error 1.20e-7 |
| One delayed effect and two dry bands | Maximum sample error below 3e-8 |
| All three bands fully wet | Maximum sample error below 1.5e-8 |
| Mix at 0%, with plugin latency retained | Exact reference match |
| Mix at 50% | Maximum sample error below 3e-8 |
| Recall of changed hosted-plugin state and mix | Maximum sample error below 3e-8 |
| Loading Triad itself as VST3, saving, destroying, recreating, and restoring nested effects | Maximum sample error below 3e-8 |
| Missing plugins | Clear status; dry audio; opaque child state preserved |
| Attempted self-hosting | Rejected; existing effect preserved |
| Removing effects | Dry reference match; latency returns to zero |
| Headless editor-open request | Handled without crashing |
| Main interface | Rendered and visually inspected at default and very narrow crossover spacing |

Audio tests exercised 44.1, 48, and 96 kHz; crossover controls were also checked at 8 kHz for their sample-rate guard. Mouse interaction was tested by dispatching JUCE mouse callbacks; native pointer interaction in a Mac DAW is still pending. The fixture is a real stereo VST3 effect with stored gain and 73 samples of latency. Test output is in `test-results.txt`.

The 0.1.1 snapshots have since been replaced by 0.2.0 ones (`Triad-preview.png`, `Tests/UI/`). These were rendered by the compiled JUCE editor, not generated as mockups.

## Not yet validated

- Ableton Live and FL Studio scanning, playback, automation (including after adding/removing bands), bypass, project recall, and offline rendering on the user's Mac.
- The effect list against the user's full plug-in collection (hundreds of VST3/AU effects and instruments).
- Native hosted-plugin editor windows. This environment cannot create a display-server socket; the native-window test explicitly skipped. The main plugin interface was rendered and inspected offscreen.
- Compatibility with specific commercial third-party plugins, shell bundles, license managers, or plugins that change latency dynamically.
- Realtime stress testing, very large plugin states, and long sessions.

This is a tested source prototype, not a certified production release. The next practical step is to build it on the user's Mac and test a few of the actual effects they want to host.
