# BRUME — drones and pads

**What it is.** Eight layers, one per column of pads, each holding an engine. Tapping a pad adds a note that stays until you tap it again. The strip is the **breath**. Scenes are **atmospheres** (32, A1-D8) that melt into one another; the **Voyage** (journey) chains them by itself. There is no note sequencer. **By genre**: the bed of psychill and ambient, the dark pad sound of darkpsy, the rumble of the hard styles.

**37 engines** (Engine, by family): Mangrove (3 notes), Easel (2), Solina, PS-3100, SMR (6), Plonk (3), **Resona**, Baschet, Scanned, ANS, DroneCmd, 3Sisters, FM (4), PPG, **Xpander** (6); Nature, **Storm**, Additive, Drones, **Tanpura** (1), **Chaos** (4); Subharm, Feedback, Metal, Shepard, Rumble, Hum, Lyra, **Fourses** (four bouncing slopes; `Lock` = in tune), **Weird** (two squares that hold each other back), Spectral, **Synthi** (2), **Binaural**; Taurus (1); Grains, Tape, Mimeo (`needs a SOURCE`, one column each). The others play 8 notes.

- **Tanpura**: hold the root; four strings pluck themselves on the tempo (Rate, Jawari, String 1 PA / MA / NI, Damp, Symp, Bright, Spread, Drift).
- **Chaos**: Attract (ROSSLER, CHUA, LOGISTIC), Chaos, Lock (1 = in tune).
- **Xpander**: six voices that each breathe; last page of SOURCE = its **matrix** (encoder 1 View MATRIX / LFO / ENV / RAMP, 2 the slot; MATRIX: Source, Dest, Amount, `Used n/20`).
- **Resona**: each held note is a resonator (Model MODAL, SYMPA, STRING, FM, BOWED), struck on the tempo (Strike), blown (Breath; on BOWED, rubbed glass or bell, Breath is the bow), or excited by the layer's SOURCE; Struct, Damping, Wide.
- **Additive**: Scan lets only one band of harmonics through (Center, Span), Travel moves it around by itself, FM twists the whole thing.
- **Tape**: it plays as loud as the other engines from its first pass, and keeps that level as the loop fills.
- **Mimeo** (Hold = PADS): a pad holds the loop once the memory has heard one whole; tapped earlier, it takes hold as soon as the loop is there.
- **Binaural**: on headphones (the beating is between the ears); on speakers, Width 0 or Pulse.
- **Synthi**: 8 patches (DRONE, XMOD, RING, BLEEP, WIND, CHAOS, TRAPEZ, RUN), 4 free pins; TIMBRE / POSITION = the joystick; **one column only**, drawn by GEN in 12 styles out of 20.
- **Lyra**: the 8 rows = the 8 sensors; Hold = a drone without holding anything, Tail = a release of up to 20 s.

**8 factory atmospheres**: Aube, Sousbois, Mycelium, Lagon, Nebula, Cathedra, Breakdwn, Ombre. **At the start**: empty, `EMPTY  Brws=ATMOS` / `Shift+New=GEN`; a tapped pad already sounds. Columns: Mangrove, Solina, PS-3100, SMR, Grains, Plonk, 3Sisters, Tape.

## On its page

Choose a layer and its engine, then click **ITS SOUND** for that engine’s starting sounds. **ATMOSPHERES** changes the whole set of layers.

In ATELIER, click the destination beside **SEND**. Select BRUME and the GRAINS layer. **SEND** loads a WAV of the chosen note there. If no layer plays grains, choose which layer to turn into GRAINS.

- **Three views**: LAYERS (the eight layers together), MOVES (what each one does by itself) and VOYAGE (the stages of the journey). **ATMOSPHERES**, at the right of the first line, has the sounds.
- **A layer**: its engine in a list, M, S, and its wave. Drag the wave up or down = its level, sideways = its pan.
- **Its eight circles are notes**: click one = it sounds and stays, click again = it stops; the wheel or a right click chooses another note. The row C2 to C5, under the layers, plays the open one.
- **The picture is the energy**: drag it up, all opens and moves; down, all calms down. HOLD, TRAVEL, FREEZE, ABSORB and TAPE are over the layers.
- **MOVES**: drag a layer up = it goes further, sideways = faster. **VOYAGE**: click a stage = go there; its bars are dragged sideways.
- **The eight big knobs**: Layer Level, Timbre, Tone, Swell, Release, Space, Move, Pan.
- **The tabs**: SOURCE (the engine and its settings), FILTER, AMP (the swell), FX (reverb, echo, ABSORB, inserts, sends, duck), MOD, SEQ (VOYAGE, GEN), SETUP (load a WAV, ten seconds of it at most).
- **AMP > SWELL** shapes the layer. Lengthen Swell for a slower entrance. Decay leads to Sustain. Release extends the tail. In **FILTER > FILTER**, use TONE or one of 26 models. Try CLEAN 24 and lower Tone. Raise Amount to open the filter at each note. Attack, Decay, Sustain and Release shape that opening. **Follows Its Level** tracks the level.
- In **FILTER > DRIVE + FOLD**, raise Drive or Amount. Choose Type and Place for each, PRE before the filter or POST after it. **FX > INSERTS** affects the layer, **WHOLE MACHINE** the mix. Set Family, Effect, Place and Mix for each pair.

On the Push, select the layer. **Device** goes forward one page. **Shift + Device** goes back. Read the encoders from left to right.

- **FILTER 3/4 ENVDRV** · F.Amt, F.Atk, F.Dec, F.Sus, F.Rel, Drive, DrvType, DrvPos.
- **FILTER 4/4 FOLD** · Fold, Symm, FoldEnv, FoldVel, FoldTyp, FoldPos.
- **AMP VOLUME** · Decay, Sustain. VOLUME ends AMP on 2/2, 3/3 or 4/4 depending on the engine. Swell and Release stay on AMP 1, encoders 2 and 3. With PS-3100 and Plonk, ENVDRV and FOLD move to 4/5 and 5/5. Locks apply to voyage stages.

## The buttons

**Note, the field**: column = layer; row = added note (root, fifth, octave, tenth, twelfth, fourteenth, 2 octaves, ninth). Tap = the note comes in and stays; a short tap on a note that is sounding = it goes out; the screen says `L2 Solina: C5  min 10th`. Pressure = the note swells. A pad struck harder makes its layer louder and brighter, a soft one darker (a BRUME of 1.6). Bottom button row = choose the layer (Shift = mute, **hold Mute + button** = mute too, hold Solo + button = solo, Delete + button = its notes go away). Encoders: Level, Timbre, Tone, Swell, Release, **Space**, Move, Pan of the layer (touch an encoder = the pads show that setting for all 8; Shift + encoder n = layer n). Strip = breath (50 % neutral). **Repeat = FREEZE** (tap = toggle, held = as long as you press); **Delete + Repeat = TAILS**. **Accent = ABSORB** (held + enc. 1 / 2 = source / level). Record = the Tape column records. Pedal 1 = hold all the notes.

**Note a 2nd time: KEYS.** A keyboard in the scale for the chosen layer (bottom left = root; to the right = next degree; one row = three degrees). 8 notes per layer, shared with the field (`L2: 8 notes, take one away`). **Shift + Note = IN KEY / CHROMATIC** (`KEYS CHROMATIC: lit = in key`); the view is kept in the patch.

**Note a 3rd time: GATE**, FRICHE's pulse: row = layer, pad = step; encoder 8 FILL and its templates; Shift + step = the step's level; the gates follow Core's swing. **In the time signature of the rack**: the gates run on the bar (a gate in 1/16 has 12 steps in 3/4 and 6/8, 14 in 7/8; in 12/8, a half bar of 12); FILL, its templates, the Euclidean pattern, the psy roll, GEN and MUTATE are read by role (in 6/8, the bass rolls on the triplet 8th notes after the kick); the accents fall on the beats of the bar. Note again = back to the field. Also in Device, + 4/4 PULSE.

**Clip, time**: row 8 = the Voyage's 8 steps (tap = choose; held + encoder = lock; **Delete + step = its locks erased**); row 7 = the step's atmosphere; row 6 = 8 modulators; row 5 = targets (LEVEL, TIMBRE, TONE, PAN, SEND, PITCH, POSITN, all); rows 4-1 = the bottom of the field. Encoders = lengths of the steps (1-64 bars) or the modulator's settings. **Shift + Clip = Voyage on / off.**

**Track**: column = layer; encoders = levels (Shift = sends).

**Device**

| Tab / page                    | Encoders 1 to 8                                                                                                                    |
| ----------------------------- | ---------------------------------------------------------------------------------------------------------------------------------- |
| SOURCE 1                      | Engine, Octave, Partials, Spread, Source, Src Lvl, Position, Timbre (`--` = not heard)                                             |
| SOURCE 2+                     | The engine's settings (Synthi: SOURCE 5/5 MATRIX; Xpander: its matrix)                                                             |
| FILTER / AMP | Tone, Timbre, the engine's filter; model page with Model, Tone, Reso, XFM / Level, Swell, Release, Pan, Mute, Vel to, Press to, RackNrg |
| AMP MOD ENV | The engine's own envelopes when it has some (Mangrove, Solina, PS-3100, Plonk, Taurus, FM, Subharm, Metal, Rumble, Xpander, Synthi): the same settings as on SOURCE |
| FX 1/7                        | `Space`, `REVERB`, `ECHO`, Duck, `Own Rvb`, `EchoRet`, LInsMIX, InsMIX                                                             |
| FX 2/7, 3/7                   | General insert                                                                                                                     |
| FX 4/7, 5/7                   | The layer's insert (Add Effect leads there)                                                                                        |
| FX 6/7                        | `REVERB`, `ECHO`, `GRAINS`, `SHIMMER` of the layer                                                                                 |
| FX 7/7 REVERB/ECHO/DUCK       | `REVERB`, `ECHO`, DuckSrc, `Depth`, Attack, Hold, `Release`, Curve                                                                 |
| MOD (3 pages)                 | Rate, Depth, Shape, Layer, Targets (`LvTn`), Offset, Move, Sync; CV IN; CV OUT                                                     |
| SEQ 1/4 LENGTH, 3/4   | Lengths and atmospheres of the Voyage's steps                                                                                      |
| SEQ 2/4 GEN                   | Style, Density, Engines, GenVoy, Gen Lvl (−25 LUFS), GenBars, Target, Mutate; row 8 = KEEP                                         |
| SEQ 4/4 CLIP                  | PAGE, LEN, VOYAGE, FREEZE, OCT, Next, Bars, **CHORDS** (follow CANOPÉE)                                                            |
| MACHINE                       | Master, MORPH, Breath, Voyage, Glide, Tuning (scale / partials), Notes in, AutoStor                                                |
| +SPACE 1/4 … 4/4     | Decay, Program, Shimmer, Own Rvb, EchoTim, EchoFbk, EchoRet, Low Cut; DETAIL; ABSORB / FREEZE; PULSE                               |

`Source` (SOURCE enc. 5) = what Grains, Tape, Mimeo, SMR, 3Sisters, Spectral listen to: `own`, `L1`-`L8`, `absorb`.

**GrnSync** (Grains layer, last setting of SOURCE): off / 1/4 / 1/8 / 1/16 / 1/8T. Off: a continuous cloud. Otherwise the continuous cloud goes silent and a grain starts on each step of Core's grid, swing included (triplets stay straight): the grains beat at the tempo.

**Layer filter** (FILTER 2/4 or 3/5 for PS-3100 and Plonk): encoder 1 **Model** (TONE = the plain Tone, then LADDER, 303, MS-20, POLIVOKS, SEM, WASP, JUPITER, PROPHET, POLYSIX, ODYSSEY, LOPASS G, FORMANT, HP 24, BANDPASS, BELGRAD, CLEAN 12, CLEAN 24, HP 12, BP 12, NOTCH, COMB+, COMB-, VOWEL, MORPH, SCREAM, SYNTHI), 2 **Tone** (the cutoff, the same as in FILTER 1), 3 **Reso**, 4 **XFM**. The layer goes through the chosen circuit, at the Tone's cutoff (MOD, pressure and breath move it too); the insert stays free. Each atmosphere keeps its filter; a GEN sometimes draws one (never on the lowest layer, never MS-20 or WASP). MS-20 and WASP run in mono on the mid signal (half the cost, same width). Cost: TONE nothing, LADDER ~3 %, WASP ~14 % of a core per layer.

**XFM** (same page, encoder 4): the layer's pitch moves with the sound of another layer, the one chosen in `Source` (SOURCE 1, enc. 5: `L1`-`L8`), otherwise its neighbour (1↔2, 3↔4, 5↔6, 7↔8); that layer must be playing. A little = a metallic shiver; a lot = a grainy, dirty FM (up to ± 2 octaves). At 0, nothing changes. XFM is kept with the filter (atmospheres, MORPH, Undo, bank, patch); a GEN does not change it.

**The Synthi's grid** (SOURCE 5/5, Shift + Device from SOURCE 1): the 64 pads = a quarter of the 16 × 16 matrix (◄ ► = the quarters). Row = source, column = destination (named at the bottom). Tap on a hole = white pin (Shift = green); tap on a pin = removed; hold a pad + encoder = white → red → green; Delete + pad = that hole back to the patch; Delete + Shift + pad = the whole grid. `PINS 14 +2 -1`. The pins belong to the patch selected. A loop is brought back down by itself (feedback guard).

**27 styles** (4 pages): DEEP, FOREST, SHIMMER, DUB, DARK, DAWN, CHOIR, RISE; PSYCHILL, AMBIENT, DOWNTMPO, GOA, FULL-ON, TRIBE, DARKPSY, HI-TECH; TEKNO, HARDTEK, HRDTECHN, HARDCORE (dark bed at the tempo, FRICHE's engines), MENTAL, ACIDCORE, TECHNO, FREE; HOUSE, **JAZZ** (a bed of 7ths / 9ths, organ, soft FM piano), **ORCHESTR** (divisi strings, choir, slow rise). With FREEDOM (freedom: hold Shift + New + encoder 8, or Select + encoder 1 on the GEN page), each column can take any engine the styles give it. A GEN can put a JUNO as the insert of a layer.

**Browse** (6 pages): 1 = the 8 factory ones; 2-5 = the 32 atmospheres A1-D8; 6 = for the layer: `EMPTY`, the 4 sounds of its engine, `? DICE`, `? SOUND`. Browse sets the style (Aube → DAWN, Sousbois → FOREST, Ombre → DARK…). A loaded atmosphere plays outside the scenes: hold a scene for 0.5 s to keep it.

**Its own gestures**

| Gesture                       | Effect                                                      |
| ----------------------------- | ----------------------------------------------------------- |
| Hold Shift + New + row 2      | MUTATE: ALL, HARMONY, LAYERS, VOYAGE, MOTION, SPACE         |
| New / Delete + New            | Slow variation (over MORPH) / return                        |
| Hold Shift + Accent           | FILL, back in 1.5 s                                         |
| Delete / Duplicate + scene    | Clear / copy an atmosphere                                  |
| Shift + scene                 | Right away, no fade                                         |
| Hold a scene + encoders 1 / 2 | Its MORPH / its level                                       |
| Shift + Record                | CAPTURE: the hands stored in the atmosphere that is playing |
| Stop, while stopped           | Empties the space                                           |

## MENTAL and ACIDCORE, LFO FAST, scenes, FM

- **MENTAL and ACIDCORE**: page 3 of the styles, pads 5-6: Rumble, Metal, Feedback, fast modulators on the TONE (the squelch), Synthi in trapezoid (MENTAL), drive as in HARDCORE (ACIDCORE).
- **XPANDER, LFO FAST**: its matrix, LFO view, encoder 7 = FAST (×20 in FREE, a quarter of the division in TEMPO).
- **GEN in a scene that is not playing**: BRUME writes that atmosphere without launching it (target, KEPT layers, the scene's chord); **no Voyage is drawn**.
- **Duplicate + scene + another scene** (Session) really copies the atmosphere. **PANIC** does TAILS.
- **FM sounds**: Glass, Reed and Bell each have their own FM. Only the last quarter of INDEX / BRIGHT does FM.

## Test run

1. **Empty state.** _Expected:_ `EMPTY  Brws=ATMOS`, only the roots glow.
2. **A first note.** Bottom of column 1, then the fifth, then column 2 row 3.
3. **Switch off.** Tap again briefly.
4. **The breath.** Strip up, down.
5. **Set a layer.** Tone, Swell (`0.4s`…), `Space`, Move.
6. **Factory atmosphere.** Browse, `Aube`; hold scene 1 to keep it.
7. **Generate.** SHIMMER, DARK.
8. **Vary.** New ×n, Delete + New.
9. **One thing only.** HARMONY, SPACE.
10. **Engine.** Taurus; Browse page 6, its 4 sounds.
11. **Infinite space.** +SPACE Decay 100 %, Shimmer 55 %; Delete + Repeat.
12. **FREEZE.** Repeat, then Repeat.
13. **Just intonation.** `Tuning` partials. _Expected:_ the 7th harmonic sounds low.
14. **Grains.** Layer 5 `Source` L2.
15. **Tape.** Layer 8, Record.
16. **ABSORB.** Hold Accent + enc. 1 on a machine that is playing.
17. **Modulators.** Clip row 6 pad 1, TONE, Rate, Depth.
18. **Voyage.** Three atmospheres on steps 1-3, 4 bars, Shift + Clip.
19. **Voyage lock.** Hold step 2 + Tone.
20. **FILL.**
21. **Layer insert.** Add Effect.
22. **Key.** Scales. _Expected:_ the notes glide.
23. **CAPTURE.** _Expected:_ the hands kept; with no atmosphere: `CAPTURE: no atmosphere plays`.
24. **MUTATE at the same level.**
25. **Keys as a guest** (a patch that has one).
26. **Units.** Swell in seconds; Targets in letters.
27. **FRICHE's engines.** Rumble, Feedback.
28. **Hard style.** TEKNO.
29. **The level holds.** 8 notes on one layer.
30. **Hand kept during a fade.**
31. **Empty Nebula.** Stop a 2nd time.
32. **Modulators.** Layer 2 Shape.
33. **Note names.** `L2 Solina: C5  min 10th`.
34. **KEYS.** _Expected:_ `L2 Solina: C4  min 3rd`.
35. **Tanpura.**
36. **Binaural on headphones.**
37. **Synthi.** Patch notch by notch.
38. **Xpander.** Six notes that breathe.
39. **Lyra.** Hold.
40. **Chaos.** Lock 0.
41. **The Synthi's grid.** _Expected:_ `SOURCE:MATRIX`, `PINS …`.
42. **Place a pin.**
43. **The quarters and the return.** _Expected:_ `MATRIX: the patch as written`.
44. **A loop on purpose.** _Expected:_ the level is brought back down; listen for pumping.
45. **The Xpander's matrix.** RAMP 1 → CUTOFF +60 %. _Expected:_ `Used 4/20`.
46. **32 atmospheres.** Browse pages 2-5. _Expected:_ A1 to D8.
47. **CHROMATIC.** KEYS, Shift + Note. _Expected:_ `KEYS CHROMATIC: lit = in key`; again = `KEYS IN KEY`.
48. **Scene gestures.** Duplicate + scene, then hold a scene + encoder 1. _Expected:_ copy; MORPH of that atmosphere.
49. **Locks erased.** Clip, Delete + step 2 of the Voyage. _Expected:_ its locks go.
50. **CHORDS.** SEQ 4/4 encoder 8 with CANOPÉE. _Expected:_ the notes follow its chords.
51. **A muted layer sleeps.** Hold Mute + layer button. _Expected:_ silent; the CPU load drops (a layer in CUE stays awake).
52. **MENTAL.** ►►, pad 5. _Expected:_ a bed that creaks at the tempo (squelch of the TONE).
53. **Xpander FAST.** Xpander layer, matrix, LFO 1 FAST to CUTOFF. _Expected:_ a fast grain over six voices.
54. **GEN in another scene.** A1 is playing; Session, hold A3 + Shift + New. _Expected:_ nothing moves; A3 launched = the new atmosphere, without a Voyage.
55. **PANIC.** Nebula (53 s reverb), PANIC. _Expected:_ silence; Play does not bring the tail back.
56. **Grains at the tempo.** Grains layer, SOURCE last page, GrnSync 1/16. _Expected:_ a grain on every 16th note, swung with Core.
57. **The pulse.** Note three times (GATE), FILL on a layer. _Expected:_ the pad sound chopped in rhythm.
58. **Layer filter.** FILTER 2/4 or 3/5, Model LADDER, high Reso, breath. _Expected:_ the model's name; the layer closes and opens with the breath.
59. **JAZZ.** Hold Shift + New, page 4, JAZZ. _Expected:_ 7th / 9th chords on organ and soft piano.

## Pitfalls

- In Clip and on Device, the bottom button row opens the tabs: In / Out for the layer.
- An atmosphere loaded with Browse or User is kept only if you hold a scene.
- GEN writes a Voyage without starting it (Shift + Clip).
- The grains' live take, the tape loop and a held FREEZE are kept as WAV files next to the patch: when you reopen it the tape plays again, FREEZE comes back held, the grains' take carries on over it. Mimeo is not kept: only the grains' take, the tape and FREEZE are written; on reopening, Mimeo starts empty.
- Eight full layers load the processor; muting a layer puts it to sleep.
- 10 levels of Undo.
- `--` = a setting the engine does not hear.
- Synthi takes up only one column; on its grid, the red pins sound like the white ones.
