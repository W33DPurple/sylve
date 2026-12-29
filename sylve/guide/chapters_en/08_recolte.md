# RÉCOLTE — capture the rack in loops

**What it is.** A looper with 8 stereo tracks. It captures what the rack plays, with no cable, in loops aligned to the bars, then replays them, cuts them into 8 to 64 slices, stutters them, slows them down, reverses them, transposes them, scratches them or turns them into grains. **By genre**: freezing a good passage to play over it, the chopped break, the transition stutter, the supplied tekno loop.

**Source** of each track: MAST-REC (at the start: the whole rack without RÉCOLTE), MASTER (with RÉCOLTE), slot 1 to 16 (a machine whose outputs are not cabled), IN L/R. A loop taken from MASTER or MAST-REC comes back at the level you heard it, even if the faders are not at full.

**At the start**: 8 empty tracks, `EMPTY  New=REC` / `Shift+Rec=RETRO`. **Without Play, no capture.**

## On its page

To replace one loop, select its row and open **SOURCE > SPEED + PITCH**. Click **LOAD A WAV…** for a file up to five minutes long. **YOUR LOOPS** loads or saves all eight loops together.

In ATELIER, click the destination beside **SEND**. Select RÉCOLTE and the track. **SEND** loads a WAV of the chosen note there.

- **Two views**: LOOPS (the eight loops together) and STEPS (the slices of the open one, step by step). **YOUR LOOPS** is at the right of the first line.
- **A line a loop**: play, where it listens, its number of bars, then **REC** (from the next bar; a second click cancels), **RETRO** (what has just been played), **DUB**, **CLEAR**, its wave, M, S and LEVEL.
- **Double click on a wave** puts a mark; GENES chooses between two marks.
- **SLICES or KEYS**, under the loops: the eight keys play the slices of the loop, or its pitches. STUTTER and SCRATCH are at the top, each with its list, and the slider SWEEP.
- **The eight big knobs**: Loop Level, Pan, Filter, Resonance, Transpose, Wear, To Reverb, To Echo.
- **The tabs**: SOURCE (how it records, speed, grain, GENES), FILTER (with the damage), AMP, FX, MOD, SEQ (the slices, the steps, STUTTER + SCRATCH, the scenes), SETUP.
- **SETUP, page SOUND**: load a WAV into the loop, save it as a WAV, send its slices to FORÊT.
- In **AMP > LEVEL**, shorten Hold and Decay to separate slices. Attack softens the start. In **FILTER > FILTER**, choose ORIG or one of 26 models. Try CLEAN 24, lower Filter and raise Amount. Attack, Decay and Sustain shape the opening at each slice. **Follows Its Level** tracks the loop level.
- In **FILTER > DRIVE + FOLD**, choose Type and Place for each effect, PRE before the filter or POST after it. Raise Drive or Amount. In **FX > INSERTS**, set Family, Effect and Mix for each of the two effects on the loop.

On the Push, select the track. **Device** goes forward one page. **Shift + Device** goes back. Read the encoders from left to right.

- **FILTER 2/3 ENVDRV** · F.Amt, F.Atk, F.Dec, F.Sus, 5 unused, Drive, DrvType, DrvPos.
- **FILTER 3/3 FOLD** · Fold, Symm, FoldEnv, FoldVel, FoldTyp, FoldPos.
- **AMP 2/2 VOLUME** · Attack, Hold, Decay. FREE leaves Hold open. Only Level and Filter can be locked per step. These new pages affect the whole track.

## The buttons

**Note**: column = track; row 8 = slice 1 … row 1 = slice 8 (beyond 8 slices, the 64 pads play the slices of the chosen track, 8 per row from the top left; the bottom button row still chooses the track); tap = jump on the next 16th note, then back in phase; pad held = the slice loops. **Hold Note + pad = KEYS** (the slice at every pitch). Bottom button row = track (Shift = mute; **hold Mute / Solo + button**). Encoders: Level, Pan, Filter, Reso, Half, Rev, Keep, Start (Shift + n = the last setting touched, for track n). Strip = SWEEP (filter of the whole output). Octave Down / Up = HALF / REV. **Hold Repeat = STUTTER** (scene = speed; Shift while releasing = it stays). **Shift + Repeat = SCRATCH** (8 gestures; turntable on Shift + strip). Accent = listen to IN L/R.

**Clip**: column = track, row 8 = bar 1 … 1 = bar 8; ◄ ► = next bars; tap = choose, then play / stop on the bar; hold Fixed Length + pad = length (1-16); encoders = `Source` of each track.

**Track**: mute, solo, level; encoders = levels (Shift = filters).

**Device**

| Tab / page                    | Encoders 1 to 8                                                                                                                                    |
| ----------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| SOURCE                        | Source, In gain, Monitor, Keep, GRAINS, Gr Size, Gr Dens, Gr Spray                                                                                 |
| FILTER 1/3 · AMP 1/2 | Filter, Reso, Sweep, THRU, MUTED TAKE, **Model** / Level, Pan, Mute, Master, FADE, QUANT                                                           |
| FX 1/4                        | MstRvb, Stutter, Xfade, `REVERB`, `ECHO`, Duck, DuckRel (under FORÊT's kick)                                                                       |
| FX 2/4, 3/4                   | Insert of the track (Add Effect goes there)                                                                                                        |
| FX 4/4                        | `REVERB`, `ECHO`, `GRAINS`, `SHIMMER` of the track; CRUSH, RING, COMB, WOW                                                                         |
| MOD (3 pages)                 | Rate, Shape, Sync; CV IN; CV OUT                                                                                                                   |
| SEQ 1/3               | SlcQuant, Half, Rev, Start, **Pitch** (follows / keeps / stretch), Slices (eighths, onsets, 16, 32, 64, 16 onset…), Transp, Play (loop / one-shot) |
| SEQ 2/3 CLIP, 3/3 CHAIN       | PAGE, LEN, RETRO, DUB, SOURCE, MON, SL GEN, SL AMT; Next, Bars, GRID (loop / bar), STYLE (OWN or a genre of the rack), Vel>Vol                              |
| MACHINE                       | Master, In gain, SlcQuant, Xfade, MstRvb, RackNrg                                                                                                  |

- `Pitch`: follows = the loop follows the tempo in pitch; keeps = keeps its pitch; stretch = keeps pitch and duration.
- **Vel>Vol** (SEQ 3/3, encoder 5): how much the force of a pad moves the level of the slice, the one-shot or the KEYS note it plays. 35% on a new RÉCOLTE, 0 in the sessions of before; at 0 every pad plays alike.
- **SLICES** (SEQ 1/3, encoder 6): after eighths and onsets come 16, 32, 64 (equal parts) and 16 onset… (edges placed on the attacks within ±1 ms).
- **Model** (FILTER 1/3, encoder 6): ORIG = the basic filter, then LADDER, 303, MS-20, POLIVOKS, SEM, WASP, JUPITER, PROPHET, POLYSIX, ODYSSEY, LOPASS G, FORMANT, HP 24, BANDPASS, BELGRAD, CLEAN 12, CLEAN 24, HP 12, BP 12, NOTCH, COMB+, COMB-, VOWEL, MORPH, SCREAM, SYNTHI (15 ms crossfade). With a model, Filter becomes its cutoff over the whole travel (closed on the left, open on the right, the screen gives the Hz); its step locks follow. WASP costs 15 to 20 % of a core per track.
- **FADE** (AMP 1/2, encoder 5): fade in / out over 1 beat to 8 bars (`T3: fade out 2 bars on bar`). **QUANT** (AMP 1/2, encoder 6): on the bar, at the end of the loop, on the phrase.
- **Overdub**: Record on a full track arms it for the next bar (again while waiting = `DUB T1: let go`). `Keep` down to 0 %.
- Recalling a set does not touch RÉCOLTE (`RECOLTE keeps its loops`). 32 scenes.
- **The time signature of the rack**: a capture (New, RETRO, TAKE) counts bars in Core's time signature: 4 bars of 3/4 last 12 beats. Each take keeps the time signature it was recorded in, even if the rack changes later; it is stored with the patch. QUANT "on the bar" falls on the bar line of the rack. A loaded WAV (FILES) stays in 4/4.
- **FILES** (Shift + Browse): encoder 1 = file, 2 = family, bottom button n = load into track n; 66 sounds supplied (loops: indus 140, psy 145, tekno 165, tribe 175). ATELIER's renders (RENDER) come first, newest at the top, marked ATELIER, read again each time it opens.
- **A slice of a FILE take sent to FORÊT** goes at the tempo of the patch: VARI (pitch follows, by default) or STRETCH (pitch kept: Shift + Duplicate with no pad held; with the mouse, **Keep Their Pitch** in the tab SETUP, page SOUND).

**Its own gestures**

| Gesture                                          | Effect                                                      |
| ------------------------------------------------ | ----------------------------------------------------------- |
| New / hold a track button + New                  | Capture from the next bar (`REC T1 4bar MAST-REC next bar`) |
| Shift + Record                                   | RETRO: the bars already played become the loop              |
| Shift + New                                      | GEN of the track's steps, in every view                     |
| Delete + track button, twice                     | Clears the loop                                             |
| Delete + New                                     | The loop comes back intact (slices, order)                  |
| Duplicate + track button                         | Copies the chosen track to it                               |
| Hold a pad + Duplicate / Shift + pad + Duplicate | One slice / all 8 to FORÊT                                  |
| Shift + slice + Duplicate                        | The break                                                   |
| Hold Fixed Length + scene                        | Length of the next capture                                  |
| Delete / Duplicate / Shift + scene               | Clear / copy / right away                                   |

## Steps on the loops

### The STEPS view: 16 steps per track

**Shift + Clip = STEPS view** of the chosen track; Clip alone = back to the clips. GRID `loop` = 16 steps over the loop (one step = 1/16 of the loop); GRID `bar` = 16 steps per bar, 64 at most; a take made in another time signature has 12 (3/4, 6/8) or 24 (12/8) per bar, in 8th notes when that goes over 64 (12/8 over 4 bars = 48), with its beats in grey. GEN's break templates are read by role in that time signature. **Row 5**: pads 1-4 = the pages of 16 steps (the page follows playback; a tap freezes it, a 2nd tap lets it go); pads 5 / 6 = slices 1-8, 9-16… on row 4 (lit amber when the track has more than 8 slices); pad 8 = GRID (also SEQ 3/3, encoder 3). A held step + a pad of row 4 takes any of the 64 slices.

| Pads     | Role                                                                                |
| -------- | ----------------------------------------------------------------------------------- |
| Rows 8-7 | The 16 steps (white playhead; locks = shifted hue; PROB or COND = pulse; CUT = red) |
| Row 6    | Choose the track                                                                    |
| Row 4    | The 8 slices                                                                        |
| Row 3    | REV, HALF, STUT, CUT, LOOP (the loop as it is), 1:2, 2:2, 50 %                      |
| Row 2    | VOL 1/8 … 8/8                                                                       |
| Row 1    | FILTER (4 low-pass on the left, 4 high-pass on the right)                           |

- Rows 4-1 apply to the **held step**; with no step held, they set the **pen** (what a tap on an empty step writes; empty pen = the slice where the step is). Press a lit flag again and it goes out.
- Short tap on a full step = cleared; Delete + step = cleared; Duplicate + step + step = copied.
- **Step held + encoders**: SLICE, VOL, FILTER, PROB, COND, —, —, SLIDE (off / LOCK); Delete + VOL / FILTER = lock removed; in a tab, step held + LEVEL or FILTER = its lock. With no step held: LEVEL, PAN, FILTER, RESO, HALF, REV, STUTTER, SL AMT.
- **Shift + New = GEN of the steps** (the SL GEN draw at SL AMT, a few STUT / HALF / CUT, VOL / FILTER locks; on empty steps and a loop of two bars or more, the first GEN sets GRID on `bar`, so that it cuts at the 16th note; the last bar answers the others; none of the last four draws comes back; with STYLE on a genre, SEQ 3/3 encoder 4, it draws break chops of that genre: chopped jungle, repeated house, lazy hip-hop, long-short swing…, four templates per family; the rack GEN puts its genre there; STYLE comes back with Undo); **New = MUTATE** (one to three steps); **Delete + New = steps removed**. On the bar if the track is playing. In this view, New is no longer the capture (Shift + Record = RETRO still works).
- **VARY: Shift + encoder 8** (STEPS view) = the steps change by themselves. One turn out of four is the one you wrote; the other three move further and further away from it (slice from the same place in another beat, repeat, reverse, half speed, gap), then back. 0 % = as written. Also works on a loop with no steps. Per track, kept in the project and in Undo; Delete + New sets it back to 0.
- A step can start inside its slice (GEN does it): the screen writes `s3+1`, slice 3 and one step on. Turn SLICE, or tap a slice, and it starts at the slice again.
- Two identical steps in a row play the slice in one go. An empty track = the plain loop, nothing computed. Kept in the patch and Undo, **in the scenes and the User bank** (a scene stored without steps leaves the steps as they are), and on its page, in the view **STEPS**: a click writes the slice or clears the step.

**Also**: Duplicate + scene + another scene really copies the scene; PANIC empties the track inserts; a rack GEN in a scene that is not playing writes the steps of its loop tracks without launching it.

## Test run

Prerequisite: a rack that is playing, Play.

1. **Empty state.** _Expected:_ `EMPTY  New=REC`.
2. **Capture.** New. _Expected:_ `REC T1 4bar MAST-REC next bar`, then `T1: 4bar captured, plays`.
3. **Check.** Mute the source machine. _Expected:_ the loop continues.
4. **RETRO.** Track 2, Shift + Record.
5. **Slices.** Tap, hold.
6. **STUTTER.** Hold Repeat; + scene 7.
7. **HALF and REV.**
8. **Filter.** Encoder 3; strip.
9. **A single machine.** Clip, track 3 `3 CANOPEE`, New.
10. **Overdub.** Record, `Keep` 80 %.
11. **Length.** Fixed Length + row 7.
12. **Play / stop.**
13. **Pitch.** `Transp` +12; `Pitch` keeps and tempo.
14. **Onsets.**
15. **Reorder.** `SL GEN`.
16. **Grains.**
17. **KEYS.** Hold Note + pad.
18. **One-shot.**
19. **Insert.** Add Effect.
20. **To FORÊT.** Pad + Duplicate, then Duplicate + Browse on FORÊT.
21. **File.** Shift + Browse, button 4.
22. **Scenes.**
23. **Guest grain** (older patch).
24. **FADE.** 2 bars. _Expected:_ `T1: fade out 2 bars on bar`.
25. **Armed overdub.** _Expected:_ `DUB T1: let go`.
26. **QUANT end of loop.**
27. **Supplied loop.** tekno 165.
28. **No click.**
29. **Loops kept.** _Expected:_ `RECOLTE keeps its loops`.
30. **SCRATCH.** Shift + Repeat, then Shift + strip. _Expected:_ scratch gestures, then the turntable under your finger.
31. **STUTTER that stays.** Hold Repeat, Shift, release Repeat. _Expected:_ the stutter continues; Repeat stops it.
32. **Break.** Shift + slice + Duplicate. _Expected:_ a break made of the slices.
33. **Stretch.** `Pitch` stretch, change the tempo by 10 bpm. _Expected:_ same pitch.
34. **Intact return.** SL GEN, then Delete + New. _Expected:_ the original loop.
35. **Mute held.** Hold Mute + button of track 2. _Expected:_ track 2 goes silent.
36. **STEPS view.** Track 1 full, Shift + Clip. _Expected:_ 16 steps on rows 8-7, the white playhead running; Clip = back.
37. **Pen.** With no step held: row 4 pad 3, row 3 REV; tap an empty step. _Expected:_ that step plays slice 3 backwards.
38. **Locks.** Hold a step + row 2 pad 4 (VOL 4/8), row 1 pad 1. _Expected:_ that step quieter and muffled.
39. **GEN of the steps.** Shift + New, then New ×3. _Expected:_ on the bar, the loop reordered with a few STUT and CUT.
40. **Return.** Delete + New. _Expected:_ the loop as it was.
41. **Seams.** A looped pad sound, steps with different slices. _Expected:_ neither a click nor a gap at the seams: steps that follow each other in the loop play it straight, the others cross in 8 ms, or at once on an attack.

## Pitfalls

- Without Play, New refuses (except one-shot and KEYS).
- Source MASTER: the capture contains RÉCOLTE and overdub is refused; prefer MAST-REC.
- A machine with cabled outputs cannot be captured through its slot (`NO SIGNAL`).
- Changing the Source empties the RETRO memory.
- A scene keeps "who plays, who is muted", not the audio.
- The strip is SWEEP, not ENERGY.
- The track is silent while it captures.
- New = capture (a looper gesture), not GEN. No BOUNCE.

## Resampling in a loop (like the Octatrack)

- **Take a machine in one gesture: hold Record + a bottom button.** Button n = the machine of button n in the top row (Shift: 9-16). It is recorded from the next bar, over LEN bars, with no cable, into the chosen track if it is empty (otherwise the first empty one). Screen: `TAKE CANOPEE>T3 4bar`. The same in GRAINE: the machine goes into the RES.DST slot, over RES.LEN.
- **Replay and record again.** Source `T1 OUT` to `T8 OUT` (at the end of the source list): what a RÉCOLTE track plays, with its grains, its filter and its insert, without its level or its mute. One track takes another, even a muted one; or it takes itself (Source = itself, New): it keeps playing during the take, the new take replaces it on the bar, Undo gives the old one back. Repeat as many times as you like.
- **THRU** (FILTER 1/3, encoder 4): the track plays its source live instead of its loop, through its grains (GRAINS = a cloud on the live sound), its distortions, its filter and its insert. With the source `T1 OUT`, the track processes track 1 (neighbour machine). A THRU track is captured by another one (source `T n OUT`).

### Try it

42. **Take.** A CANOPÉE pad sound playing, Play. In RÉCOLTE: hold Record, bottom button under CANOPÉE. _Expected:_ `TAKE CANOPEE>T1 4bar`, the loop starts on the next bar, in time.
43. **Resample.** T1 with a filter and GRAINS; T2: Source `T1 OUT`, New; mute T1. _Expected:_ T2 plays the filtered and granulated sound of T1, T1 silent.
44. **On itself.** T2: Source `T2 OUT`, a filter, New. _Expected:_ T2 does not go silent during the take; on the bar, the filter is in the loop; Undo = as before.
45. **THRU.** T3: Source the machine, FILTER encoder 4 = on, GRAINS on. _Expected:_ the machine in grains, live; no click when switching on.

### Resampling pitfalls

- Core's musical mute cuts the notes of a machine: a machine muted by Core cannot be taken, except with MUTED TAKE (below).
- DUB of a track onto its own output: refused. MASTER in THRU: silence (RÉCOLTE is in the master).

### More resampling

All these options are off by default.

- **Buses A-D as a source.** Sources `BUS A` to `BUS D` (after `T8 OUT`): the return of Core's bus before its fader (the reverb or the echo alone). A lowered return can still be taken.
- **MUTED TAKE** (FILTER 1/3, encoder 5): a machine that RÉCOLTE takes (the source of the ring, that of a THRU track) keeps playing when Core mutes it. Its channel is cut sharply (5 ms) instead of the musical mute. Off: the usual mute.
- **MORPH** (MACHINE, encoder 7): the rack crossfader (Session, Shift + strip) also slides the continuous settings (level, pan, filter, sends…) from the current settings to those of scene B. A scene keeps its settings when you store it; a scene stored without them has none (nothing slides). Taking B: its settings stay; going back: the previous ones.
- **TAKE of a step** (STEPS view, step held, encoder 6): the step plays another track's loop at that step (or at its SLICE), at that track's speed (the Octatrack's sample lock). `own` = its own loop.
- **AUDIO UNDO** (MACHINE, encoder 8): from 1 (the default) to 4 replaced takes that Undo gives back, one by one. Each extra take reserves 12 MB (64 s at 48 kHz) as soon as the option is raised.
- **GRAINE**: RES.SRC also offers `REC T1` to `REC T8` (RÉCOLTE's tracks, even muted) and `BUS A` to `BUS D`; RES.MUTE (RESAMPLE page, encoder 5) = the machine being taken keeps playing when Core mutes it.

### Try it (continued)

46. **Bus.** A machine with SEND A; T4: Source `BUS A`, New. _Expected:_ T4 plays the reverb alone.
47. **Muted take.** MUTED TAKE on; T1: Source the slot of a machine, mute that machine in Core, New. _Expected:_ the machine is no longer heard, but T1 captures it.
48. **Morph.** Store a scene B with a closed filter; MORPH on; Session, Shift + strip towards B. _Expected:_ the filter closes following your finger; release without taking B: the filter comes back.
49. **Step.** T1 and T2 with different loops; STEPS view of T1, hold step 5, encoder 6 = T2. _Expected:_ at step 5, you hear T2.
50. **Deep undo.** AUDIO UNDO = 4; five takes in a row on T1; Undo four times. _Expected:_ the four takes come back in order; Redo gives them back.
51. **64 slices.** SEQ 1/3 SLICES 32; Note. _Expected:_ the pads play 32 slices, 8 per row.
52. **GRID bar.** 4-bar loop, STEPS view, row 5 pad 8. _Expected:_ `T1 GRID bar: 64 steps`; pads 1-4 of row 5 = the 4 pages.
53. **Break of the genre.** SEQ 3/3 encoder 4 on DNB, Shift + New. _Expected:_ a chopped jungle cut.
54. **Model.** FILTER encoder 6 on 303, then Filter. _Expected:_ the screen gives the Hz; the loop goes through the 303.

### Pitfalls of these options

- MUTED TAKE set after the mute: the machine gets its notes back, its channel closes in 5 ms. MUTED TAKE switched off while the machine is muted: its notes stop again, like the usual mute.
- USER snapshots also keep the scene settings (MORPH) and the TAKEs of the steps.
- MORPH also slides SIZE, DENS, SPRAY of GRAINS and the distortions (CRUSH, RING, COMB, WOW), not GRAINS on / off.
- Two RÉCOLTEs in the rack: the one in the lowest slot supplies `REC T n` to GRAINE.
