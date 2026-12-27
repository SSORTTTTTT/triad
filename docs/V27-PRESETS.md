# The presets of 0.27.0: Thomas's rules (27 December 2026)

The first 46, two of each category, are made (27 December 19:23, "Yes start with the 45") and in the plug-in (Presets/, tools/presets/recipes.py, Tests/PresetKit.cpp); the rest once he
has heard them.
Every preset uses only the built-in effects and Triad Time.

## Sections, categories, how many

**MIX**: nothing on the LFOs (770)

| Category | Presets | What |
| --- | --- | --- |
| Vocal Chain | 50 | To record through |
| Leads | 100 | |
| Plucks and Keys | 100 | |
| Pads | 100 | |
| Synth Bass | 100 | 50 with a clean low end, the dirt above it; 50 entirely different, with a dirty low end. Inside: Clean Sub, Dirty Sub, Distorted Sub |
| 808 and Kick | 100 | 50 Clean Sub, 50 Distorted Sub |
| Drums and Loops | 100 | To try; some of them chopped up |
| Lo-fi | 20 | |
| Space | 100 | |

**MOTION**: LFOs on the effects' knobs (800)

| Category | Presets | What |
| --- | --- | --- |
| Moving Leads, Moving Plucks, Moving Pads, Arps, Wobble and Growl, Filter Moves | 100 each | The bass ones: a clean low end, the dirt and the movement above it |
| Moving Drums | 100 | Some chopped up |
| Vocal FX | 100 | Vocal chops: much reverb, delay and distortion |

**TIME**: Triad Time (600)

| Category | Presets |
| --- | --- |
| Time only | 100 |
| Volume only | 100 |
| Time and Volume | 100 |
| Time with LFO motion | 100 |
| Volume with LFO motion | 100 |
| Time and Volume with LFO motion | 100 |

2,170 in all (approved 27 December; "if anything the amount will only increase", so the menu and the folders must take more).

## Rules

1. **Three bands** in every preset, besides Pre and Post.
2. **Triad Time's TIME stands only in Pre or Post**, never in a band. With **VOLUME alone it can stand in any band** (or Pre, Post).
3. **How long whatever moves is**: 2, 4 or 8 bars, a third of each category each. Never 1 bar.
4. **Melodic presets** (Leads, Plucks and Keys, Pads, Arps ...): only very few have anything on band 1, the low end.
5. **TIME's patterns**: of every 100, 20 by chance from each of Triad Time's folders (Octave down, Octave up, Reverse, Chops, Pitch + chops).
6. MIX has nothing on the LFOs at all.
7. The menu shows the icon of every effect in a preset; Triad Time's is the half circle (534).
8. Other companies' presets are not copied. Nothing twice of the 42 presets of the branch `triad-v26-presets`.
9. Every preset is about as loud as the sound without it.
10. Plain names for the categories, names with a picture in them for the presets; no name twice.
11. **None too close to another**: every preset is compared with the others that were heard on the same sound (`tools/presets/alike.py`: the sound in 20 bands, 32nd by 32nd, and the settings), those too alike are made again.

## Batches

- **Batch 1**, 46 (two of each category): "These presets so far are good" (27 December). Left as they are.
- **Batch 2**, 184 (eight more of each): the leaning of this batch, "just for the next batch": distortion in every moving one, all 16 types in turn, drive and mix between 0 and 70 %, moved by the LFOs; one in four with distortion and reverb, one in four with distortion, reverb and delay; Bode on one-note sounds (the top end of basses, 808s, growls, leads), into the distortion or out of it.
- **Next**: Thomas makes presets of his own as models for new versions. His files stay out of this repository unless he says otherwise.

How a batch is made: `grow.py` (recipes by the rules and by chance), `rounds.sh` (builds, listens, compares, makes again), `pack.py` (into `Presets/`).
