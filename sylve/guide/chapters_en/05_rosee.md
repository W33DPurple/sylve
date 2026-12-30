# ROSÉE — eight voices that play by themselves

**What it is.** Eight "West Coast" voices, one per column of pads, each led by a **brain** that decides when it strikes: drops, bubbles, small bells, wood, glass, always in the scale. Shared echo and reverb. One scene = one **climate**. **By genre**: forest and psychill rain, dub drops, ambient bells, hi-tech ratchets.

**6 brains**: STEPS (written pattern, 32 steps), UNCERT (a pattern that drifts), RAIN (drops that bounce), FIREFLY (flashes that can synchronize), CELLS (a line of cells that gives birth to the next one: a phrase never quite the same, always the child of the previous one), PARROT (it plays nothing of its own: it repeats what another voice, or your hand, plays, later and lower).

1. Select a voice and open **SOURCE > SOUND**. Pick a row to hear a strike. Try STRUCK / BAMBOO, then WATER / RISE.
2. **Blend** sets separate levels for the oscillator, struck body, water, noise, grains and received sound. EXT needs an input signal.
3. Write steps or choose a climate. Choosing a new SOURCE row turns down the other layers. **Undo** restores the mix.

**Sources** (SOURCE > SOUND (sound), encoder 1, by families; Shift = the next family; Select = all eight voices): 259, FM 2OP, FORMANT, 808, SINE, PPG, SUPERSAW, CZ, SYNC, NOISE, ADDITIVE, DRONES, DPO, BIA (SKIN / LIQUID / METAL), RING, EXT, CHAOS (ROSSLER / CHUA / LOGISTIC), ONDE (an ONDE table, received from ATELIER), LYRA (cross-FM pairs; SOURCE 2/7: Delay enc. 4, Dist enc. 6, Hyper enc. 7, fully left = `off`), RESONA (a struck resonator: Bright, Model by quarters MODAL / SYMPA / STRING / FM, Breath, Struct, Damping). The encoder names follow the source (`(Ratio) --` when the source does not hear it). `? SOUND` never draws EXT.

**EXT**: the voice makes a sound from elsewhere ring in its body, tuned to the note. `From` (SOUND enc. 4): AUTO, IN (EXT jack), FORET, RACINE, CANOPEE, CHANT, BRUME, ORAGE, RECOLTE, VOX, SPORE, SLOT 1-16. SOUND: Excite, From, Mallet, Input, Dry.

**6 bodies**: WOOD, METAL, GLASS, SKIN, WATER, STRING, and **7 tuned ones** beside them (BodyKind). **9 starting sounds**: drop, bubble, blop, bip, bell, pluck, cricket, glitch, texture. **11 factory climates**: Morning dew, Cave, Tin roof, Night swamp, Greenhouse, Tropical, Under canopy, Bamboo, Min dots, Min wood, Min glass.

**KINDS+PLACE** (SOURCE 7/7): what each voice is made of, and where its strikes land. Everything at its default = the ROSÉE of before.

- **DropKind**: BUBBLE (the first one), PLOP (an impact, then its bubbles), GLUG (a bottle that fills), RILL (a brook), LEAF (rain on a leaf). Drop sets how much of it.
- **GateKind**: 292 (the first one), GLOW (a gate lit by a lamp that remembers: strikes close together open it further and longer; `Memory`), BONGO (a gate that rings on the note; `Ring`), VCA (a plain amplifier, nothing dulled: the one for LPG Mode OPEN, where the 292 lets very little through unless it is struck hard). Decay, Attack and LPG Mode act on all four. Also Shift + the LPG Mode encoder.
- **BodyKind**: PLONK (BodyType, the six), then BOWL, HANDPAN, BELL, GONG, KALIMBA, CUP, BAMBOO, tuned on the note: B Decay, B Pos, B Tone, B Inharm, B Hard and B Tune act on them. Struck again, a body goes on ringing. Also Shift + the BodyType encoder.
- **Width**: the voice gets wide; in mono it stays what it was. **Scatter**: each strike lands somewhere else, left or right of Pan. **Distance**: some strikes fall farther: quieter, duller, more reverb.
- **Vary**: no two strikes the same: strength, tone, length, a few cents.

All of them lock on a step, take a MOD, are kept by the climates, and are drawn by GEN, MUTATE (SOUND, ALL) and `? SOUND`; MUTATE and `? SOUND` leave the place to you. A GEN picks two kinds of drop and two tuned bodies for the climate: its voices share them.

**At the start**: a new ROSÉE is **empty and silent** (the screen says `EMPTY`): Shift + New or Browse fills it. The brains only run with Play.

## On its page

To change just one voice, select it and click **ITS SOUND**. Try BELL or PLUCK. The voice keeps its brain and steps.

- **Three views**: VOICES (the eight voices together), STEPS and LINE (the open one). **CLIMATES**, at the right of the first line, has the factory climates and yours.
- **A card a voice**: click = hear it and open it; drag up or down = its level, sideways = its pan; right click = copy, double, empty. On the card: M, S and the list of its brain.
- **The picture of the weather**: drag it up and every voice plays more.
- **A step written by hand**: a click in STEPS; that voice then plays its steps, not its brain. **CATCH** loops what was just played, again = let go; with **FREEZE ALL**, the eight voices stay on their last bar until the next click.
- **The eight big knobs**: Density, Octave, Timbre, Decay, Body, Drop, To Its Echo, To Its Reverb.
- **The tabs**: SOURCE (the sound, the body, DROP + NOISE), FILTER (the gate, the filter), AMP (the envelope, the place, DRIVE + FOLD), FX (its echo, its reverb, the inserts, the whole machine), MOD (DAY + NIGHT, the LFO), SEQ (the brain, the step, CATCH, GEN), SETUP.
- Choose the engine in **SOURCE > SOUND**. In **AMP > ENVELOPE**, Attack, Hold and Decay shape the gate. Under **OVER THE WHOLE VOICE**, lengthen Fade In to soften the entire voice. Fall, Sustain and Release shape the rest.
- In **FILTER > FILTER**, Model offers ORIG and 26 filters. Try CLEAN 24, lower Cutoff and raise Amount under **FILTER ENVELOPE** to bring out the start of the note. Attack, Decay, Sustain and Release work independently of volume.
- **AMP > DRIVE + FOLD** gives each effect a Type and Place. PRE comes before the filter, POST after it. Raise Drive or Amount. **Into The Gate** feeds the gate.
- **FX > INSERTS** affects this voice. **WHOLE MACHINE** affects all eight. Choose Family, Effect, Place and Mix for each of the two inserts.

On the Push, select the voice. **Device** goes forward one page. **Shift + Device** goes back. Read the encoders from left to right.

- **FILTER 3/4 ENVDRV** · F.Amt, F.Atk, F.Dec, F.Sus, F.Rel, Drive, DrvType, DrvPos.
- **FILTER 4/4 FOLD** · Fold, Symm, FoldEnv, FoldVel, FoldTyp, FoldPos.
- **AMP 4/4 VOLUME** · Attack, Decay, Sustain, Release. ITS OWN keeps the original release. The gate stays on FILTER 1 and AMP 1. The full page title for ENVDRV is ENV+DRV.

## The buttons

**Note**: column = voice; a press strikes it, the row gives the pitch; pressure = the brain plays more (`Press to`); **Shift + pad** = freeze the voice on its last bar. Bottom button row = choose the voice (Shift = mute; hold the button + scene 1-6 = its brain). Encoders: Density, Octave, Timbre, Decay, Body, Drop, Echo, Space of the voice (Shift + encoder n = that setting for voice n). Strip = ENERGY (dew, drizzle, rain, downpour, storm). In / Out = previous / next voice. **Record = CATCH** (the last bars loop; again = let go). **Octave = the octave of the keyboard** (rows 4-1 of Clip) on every page; **Shift + Octave = the octave of the chosen voice**.

**Clip**: rows 8-5 = 32 steps of the voice; rows 4-1 = keyboard; step held = NOTE, VEL, LENGTH, PROB, **COND**, —, RATCH, SLIDE. A voice that is not in STEPS asks for a 2nd press to switch to STEPS.

**Track**: column = voice (mute, solo, level); encoders = levels (Shift = pans).

**Device** (the 1st press opens +CLIMATE (climate))

| Tab / page                        | Encoders 1 to 8                                                                                                                    |
| --------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------- |
| SOURCE 1/7 BRAIN (brain)        | Brain, Density, then the brain's 6 settings                                                                                        |
| SOURCE 2/7 OSC                    | Octave, Tune, Osc, ModRat, ModIndx, ModDest, ModShape, Symmtry                                                                     |
| SOURCE 3/7 BODY                   | BodyType, B Decay, B Pos, B Tone, B Inharm, B Hard, B Noise, B Tune                                                                |
| SOURCE 4/7 AIR                    | Rise, DropSz, Noise, NoisTon, NoiseDec, Grains, GrainRat, GrainSiz                                                                 |
| SOURCE 5/7 SOUND, 6/7 SOUND+          | Source, Octave, Timbre, ModRat, ModIndx, Symmtry, Order, Osc; settings of the source, Filter, Cutoff, Reso                         |
| SOURCE 7/7 KINDS+PLACE            | DropKind, GateKind, GateAmt (`Memory`, `Ring`), BodyKind, Width, Scatter, Distance, Vary                                           |
| FILTER 1/4               | LPG Mode (BLOP / PLUCK / OPEN), Decay, Strike, Attack, Hold (Shift = Glide), Tails (Shift = Voices), Timbre, Order                 |
| FILTER 2/4                        | Model, Filter (OFF / LP / BP / HP), Cutoff, Reso, Fold, Symm, F.Env of the chosen voice                                            |
| AMP 1/4 AMP ENV           | Attack, Decay, Hold, Tails, LPG Mode, Strike, Level, Velocity                                                                      |
| AMP 2/4 MIX               | Level, Pan, Velocity, Drive, Body, Drop, Source                                                                                    |
| AMP 3/4 DROP+NOISE ENV    | Drop, Rise, DropSz, Noise, NoiseDec, Body, B Decay                                                                                 |
| FX 1/9                            | Own Echo, Space, Duck, DuckRel, EchoRet, Rvb Ret, `REVERB`, `ECHO`                                                                 |
| FX 2/9 OWN ECHO, 3/9 OWN VERB     | Zone, EchoTim, EchoFbk, Color, Halo, Ec Ping, Sync, Ec Hold; Program, RvDecay, Predelay, Rv Tone, Diffusn, Rvb Ret, Rv Bass, Ec>Rv |
| FX 4/9, 5/9                       | INSERT, INSERT 2 (all eight voices)                                                                                                |
| FX 6/9, 7/9                       | V INSERT, V INSERT 2 (the chosen voice)                                                                                            |
| FX 8/9 SENDS A-D                  | `REVERB`, `ECHO`, `GRAINS`, `SHIMMER`, Fold, Symm, F.Env of the voice                                                              |
| FX 9/9 REVERB/ECHO/DUCK           | `REVERB`, `ECHO`, DuckSrc, `Depth`, Attack, Hold, `Release`, Curve                                                                 |
| MOD page 1                        | Press to, PrsAmt, Vel to, DayNite, Day Len, DayDpth, Link to, RackNrg                                                              |
| MOD, the next ones                | CV IN, CV OUT, LFO (Device = LFO 2, LFO 3, ENV, ROUTES)                                                                            |
| SEQ 1/5                   | Length, Rate, Dir, Gate, Transp, Spread, Grid, Mod st                                                                              |
| SEQ 2/5 GEN                       | Style, Density, Grid, Sources, Space, Voices, **Target**, Mutate; row 8 = KEEP per voice                                           |
| SEQ 3/5 CLIP, 4/5 STEP, 5/5 CHAIN | PAGE, LEN, REST, TIE, OCT, Written, GridRate; the held step; Next, Times                                                           |
| MACHINE 1/2, 2/2                  | Master, MORPH, Energy, RATE, Grid all, Catch, Link, AutoStor; SETUP: Chords, New, DayNite, Day Len, DayDpth, Catch, FX Cut, InsMIX |
| +CLIMATE                           | Density, Octave, Timbre, Decay, Body, Drop, Grid, Space                                                                            |

Settings of the brains: STEPS Length, Rate, Dir, Gate, Transp, Spread; UNCERT Mutate, Bits, PitchSrc, Range, Fluct, Rate; RAIN Drops, Gravity, Bounce, Leaves, Splash, Spread; FIREFLY Rate, Coupling, Detune, Flies, Startle; CELLS Rule (R30 wild, R54 braids, R110 gliders, R150 lace), Width (cells per line), Range, Flip, Rate; PARROT Listen (LEFT, RIGHT, ALL, HAND), Delay (in units: 1/16s on the grid), Transp, Times, Vary, Rate. GEN gives CELLS or PARROT to one or two voices, in two climates out of five.

**+CLIMATE, the pads**: row 8 = 8 climates; 7 = starting sounds; 6 pad 1 = texture; 5 pads 1-6 = brain, 7 = `? SOUND`, 8 = `? CLIMATE`; 4-1 = keyboard.

**22 styles** (3 pages): MINIMAL, AMBIENT, DUB, TECHNO, PSY, FOREST, GLITCH, BELLS; TEKNO, HRDTECHN, GOA, FULL-ON, DARKPSY, HI-TECH, PSYCHILL, DOWNTMPO; TRIBE, HARDTEK, HARDCORE, MENTAL, ACIDCORE, FREE. The hard ones set a light CLIP (a soft GEN removes it, but not one set by hand).

**GEN and the sound.** A GEN **of the same style with `Target` NOTES keeps the sound**: only the patterns change. The pad of **another style**, or `Target` SOUND / ALL, also draws the sources. Browse sets the style (Cave → DUB, Tin roof → GLITCH, Night swamp → DARKPSY, Greenhouse → PSYCHILL…).

**Velocity** (AMP, 70 % on a new voice) is how much the force of a strike counts, for its level and for how far its gate opens: at 70 %, a soft strike (40) comes 11 to 15 dB under the hardest, whatever the LPG Mode. At 0, all strikes are alike. A ROSÉE saved before 1.6 keeps the gate alone (2 to 6 dB).

**MONO, LEGATO and Glide.** **Shift + encoder 6 of FILTER (Tails)** = **Voices** of the chosen voice: POLY (the default, with its Tails), MONO (a single strike sounds, each note strikes again), LEGATO (a note that arrives during the gate of the previous one does not strike again: the strike continues and changes pitch; all the sources and the body follow the new note). Outside POLY, the Tails column shows MONO / LEGATO. **Shift + encoder 5 (Hold)** = **Glide**, 0 to 500 ms (10 ms per click): in LEGATO the tied note glides, in MONO the new strike starts from the note still sounding; 0 = clean jump; in POLY it does nothing (shown in brackets).

**Fold** (FX 8/9, encoders 5-7): Fold, Symm, F.Env of the chosen voice, the same fold as CANOPÉE (thickens without raising the level); 0 = nothing in the path.

**Model filter**: **FILTER 2/4**, encoder 1 = Model of the voice (or SOURCE 6/7 SOUND+, Shift + encoder 6): ORIG (the basic filter), then LADDER, 303, MS-20, POLIVOKS, SEM, WASP, JUPITER, PROPHET, POLYSIX, ODYSSEY, LOPASS G, FORMANT, HP 24, BANDPASS, BELGRAD, CLEAN 12, CLEAN 24, HP 12, BP 12, NOTCH, COMB+, COMB-, VOWEL, MORPH, SCREAM, SYNTHI, crossfaded in 15 ms. It replaces the voice's filter; the Filter cell shows its name; Cutoff and Reso (3-4 of FILTER 2/4) drive it. Lock: hold a step + the encoder; MOD target `3_MODEL`.

**Follow the chords** (MACHINE 2/2 SETUP, encoder 1 **Chords**): OFF (the default), STRONG (the notes on a beat land on a note of the chord played by CANOPÉE or a Push Chords), ALL (every note). The drops stay in the scale, but the chord can be heard; with no published chord, nothing changes.

**ATELIER → ROSÉE**

Choose ROSÉE and a voice in ATELIER and press **SEND**. ALL uses the selected voice. Find the received sounds under **SOURCE > SOUND > ATELIER**. The instrument holds up to 16 sounds. The first load can take a moment. Older sessions keep their ONDE oscillator.

ROSÉE’s steps and brains trigger the ATELIER engine. Sound M1 through M8 follow the assignments of the received sound. Use Note on Push. Custom LIVE assignments take priority. Use Learn on XL. To change one step, open it and set the source, macros or FX Mix.

**FX 1 through FX 6** play in order on the voice, followed by voice inserts A and B and the sends. **FX MIX** blends the six effects together. On Push, encoder 3 on V INSERT moves through 1 to 6, then A and B. V INSERT 2 opens all eight settings of the selected effect. Keep external files accessible after export.

**CHANT**: when ROSÉE follows CHANT (FOLLOW) and CHANT's GEN draws a sax, trumpet or vibraphone, voice V1 takes a close sound (breathy DRONES, BIA METAL), `CHANT > SAX on V1`; a voice in KEEP does not move.

**The time signature of the rack**: CATCH counts bars in Core's time signature (hold Record + scene = 1 to 32 of those bars); Duplicate + Record writes the first bar into the steps, in 16th notes of the time signature (12 steps in 3/4 and 6/8, 24 in 12/8). MORPH glides over bars of the rack, and BOUNCE lasts whole bars. The beats of the bar are marked on the step pads.

**With the mouse.** Every page of a voice is in the tabs of its page. A lock is set there as anywhere: right click on a step, then turn the knob.

**Browse**: page 1 = climates F1-F8; 2 = F9-F11 and `? DICE`; 3 = the scenes; 4-5 = starting sounds; 6+ = Plonk bodies. **User** = the climate that is playing; it also keeps, voice by voice, the filter (FILTER, MODEL), VOICES, FOLD / SYMM / F.ENV and the source's own settings.

**Its own gestures**

| Gesture                                               | Effect                                                 |
| ----------------------------------------------------- | ------------------------------------------------------ |
| Hold Shift + New + row 2                              | MUTATE: ALL, NOTES, RHYTHM, ACCENTS, FILL, SEED, SOUND |
| New / Delete + New                                    | MUTATE of the chosen voice / its return                |
| Hold Record + scene                                   | Length of the CATCH (1-32 bars)                        |
| Shift + Record / Duplicate + Record / Delete + Record | New CATCH / written into the steps / forgotten         |
| Delete / Duplicate + voice button                     | Clear its steps / copy the chosen voice to it          |
| Hold a scene + Shift + another scene                  | "?" chain                                              |

## Slides, frozen dice and GEN in another scene

- **SLIDE** (step held + encoder 8): LOCK makes the locks that are read continuously (cutoff and resonance of the voice's filter, `REVERB` / `ECHO`) glide to the next step; not the settings read at the strike, nor the filter type, nor the inserts. ON: the note still ringing goes to the step's pitch without a new strike (at once, or sliding with Glide when Voices is not POLY); if nothing rings, the step strikes. No glide in RANDOM mode.
- **Hold Fixed Length + New = freeze the dice**: what the conditions and probabilities decided on the last pass is written into the steps (`BAKE: N steps written`; `BAKE: play it a pass first`; `BAKE: no dice on this pass`). One Undo entry. On ROSÉE the probability counts too; a silent step is switched off.
- **MENTAL and ACIDCORE**: page 3 of the styles, pads 4-5. MENTAL: CZ, SYNC, RING, degrees 0-3-7-b2; ACIDCORE: CZ, NOISE, RING, rolls, the driest.
- **GEN in a scene that is not playing** (Session, hold a scene + Shift + New): ROSÉE writes that climate without launching it, with its target and its KEPT voices, its ENERGY kept.

## Conditions on locks

- **One condition per lock**: hold a step + **Fixed Length** + the encoder of a locked setting = the condition of that lock (the COND list, the same pass counter as the sequence; "-" = always). Fixed Length + VEL / RATCH (attribute encoders) turns the step's velocity / ratchet into a conditional lock (the step goes back to its default; returning to "-" gives it back). Line 4: the condition under the encoder ("1:2", "x4 2:2"); the pad blinks. BAKE (Fixed Length + New) freezes the dice of the locks. A setting with no lock: "no lock (turn first)". Steps mode only; saved with the patch.

## Test run

Prerequisite: Play running.

1. **Starting state.** _Expected:_ `EMPTY`, nothing plays; Shift + New or Browse brings a climate.
2. **Factory climate.** Browse, F1 `Morning dew`. _Expected:_ rain, bubbles, bell, fireflies.
3. **The weather.** Strip `dew` then `storm`.
4. **Other climates.** `Tin roof`, `Min dots`.
5. **Generate.** Shift + New; TECHNO, BELLS.
6. **Vary a voice.** New ×n, Delete + New.
7. **Adjust a voice.** Density, Timbre, Decay, Body, Drop, Echo, Space.
8. **All at once.** Select + encoder 1.
9. **Change brain.** Hold a voice + scene 3, then 4; FIREFLY `Coupling` 90 %. _Expected:_ one shared pulse.
10. **Source.** SOUND 808, Octave -1, Order at full. _Expected:_ a deep boom.
11. **The body.** WOOD, METAL, GLASS, SKIN, `Body` high.
12. **The gate.** BLOP, PLUCK, OPEN; `Tails` 0.
13. **Grid.** +CLIMATE `Grid` 0 → 100 %.
14. **Steps.** Voice in STEPS, PROB, RATCH, SLIDE.
15. **Lock.** Hold a step + FX 9/9 `REVERB` 80 %. _Expected:_ that step alone in the reverb.
16. **Freeze.** Shift + pad of a voice.
17. **CATCH.** Record, then Record.
18. **FILL.** Hold Shift + Accent.
19. **Dice.** `? SOUND`.
20. **Voice filter.** SOUND+ LP, Cutoff low; `Ec Hold`.
21. **Scenes.** Store, alternate (glides over 4 bars), chain.
22. **Console.** Track.
23. **Export the CATCH.** Duplicate + Record. _Expected:_ `CATCH: written into Steps`.
24. **CAPTURE.** Shift + Record.
25. **MUTATE at the same level.**
26. **Play direction.** Double + button 2. _Expected:_ the message points to `Dir`.
27. **Resonators.** Shift + SOUND enc. 1 up to EXT, CANOPÉE playing chords. _Expected:_ the chords in the bodies.
28. **SPORE in the resonators.** From = SPORE.
29. **Voice insert.** V INSERT SCREAM on voice 3.
30. **Hard climate.** TRIBE. _Expected:_ `STYLES 3/3 …`.
31. **BIA, RING.**
32. **Settings after a GEN.** Timbre, ModIndx on a 259 voice.
33. **Climate and style.** `Cave`, Shift + New. _Expected:_ `GEN style: DUB`.
34. **CLIP removed.** TEKNO then AMBIENT.
35. **Ec Hold and Stop.** _Expected:_ the echo dies away little by little.
36. **LYRA.** Shift up to LYRA, ModIndx. _Expected:_ the pairs grind.
37. **CHAOS.** Timbre high, CHUA.
38. **LYRA, Delay.** `off` → 60 %, then `off` = exactly the earlier sound.
39. **LYRA, Dist and Hyper.** _Expected:_ more bite, not louder; chopped FM.
40. **GEN that keeps the sound.** Climate in FOREST, Shift + New ×3. _Expected:_ the patterns change, the sources stay.
41. **Another style = another sound.** DUB pad. _Expected:_ new patterns and sources.
42. **Conditions.** Hold a step + COND 1:4. _Expected:_ it only plays one bar out of four.
43. **"?" chain.** Hold scene 1 + Shift + scene 2, scene 3 filled. _Expected:_ after 1, either 2 or 3.
44. **New ROSÉE.** Add a ROSÉE, Play. _Expected:_ `EMPTY`, silence; Shift + New = a climate.
45. **SLIDE LOCK.** Step 1 Cutoff lock low, step 2 high; hold step 1 + encoder 8 LOCK. _Expected:_ the filter glides from one to the other.
46. **Freeze the dice.** Steps at PROB 50 %, one pass, hold Fixed Length + New. _Expected:_ `BAKE: N steps written`; the silent steps are switched off.
47. **MENTAL.** ►►, pad 4, at 190 bpm. _Expected:_ a hard, accented climate, at the level of HARDTEK.
48. **GEN in another scene.** A1 plays; Session, hold A3 + Shift + New. _Expected:_ nothing changes; launch A3 = the new climate.
49. **LEGATO and Glide.** Voice 1 in STEPS, FILTER Shift + encoder 6 on LEGATO, Shift + encoder 5 on 120 ms. _Expected:_ the tied notes glide without striking again.
50. **Chords.** CANOPÉE playing chords; MACHINE 2/2 Chords ALL. _Expected:_ the drops outline the chord.
51. **Model.** SOUND+, Shift + encoder 6 on 303, Reso high. _Expected:_ the Filter cell says 303; a squealing drop.
52. **Tuned bodies.** SOURCE 7/7, Body high, BodyKind from BOWL to BAMBOO. _Expected:_ each one is on the note; struck again it goes on ringing.
53. **The gate that remembers.** GateKind GLOW, Memory at 80 %, Density up, then down. _Expected:_ it opens and lasts longer when the strikes come close together.
54. **Place.** Scatter and Distance at 60 %. _Expected:_ on the lanes, the rings land left and right, some small and pale; it is heard the same way.

## Pitfalls

- Both mutes (the bottom button row and Track) wait for the bar.
- Record = CATCH, not a recording of the pads; Quantize sets the Grid of the voice to 100 %, again = the Grid of before, Shift = the eight voices.
- Shift + New on the same style keeps the sound: to change sound, use another style or `Target` SOUND.
- A scene stored by hand takes the name of what plays (7 letters), followed by `*`.
- EXT stays silent without its external sound.
- Delay, Dist, Hyper of LYRA cannot be locked or modulated.
- After a GEN, the small level correction (at about 12 s) is made slowly (1.5 dB at most, over 8 s).
- WASP as Model costs 15 to 20 % of a core per voice: one or two at a time.
