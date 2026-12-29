# What is the same everywhere

One page of grammar, then the table of what changes from one machine to the next. The machine chapters do not repeat what is here.

**Vocabulary.** _Top button row_ = the 8 buttons under the screen (it chooses the machine). _Bottom button row_ = the 8 buttons above the pads. _Row 1_ of the pads = the bottom one, _row 8_ = the top one. _Scene buttons_ = the 8 to the right of the pads. Names in `code type` are those on the screen.

## Connect and hear

- Nothing to wire: Sylve itself connects each machine to Core, and Core to the sound card (SETTINGS, first line).
- **Fixed channels** on a new Core: 1 FORÊT, 2 RACINE, 3 CANOPÉE, 4 CHANT, 5 ROSÉE, 6 BRUME, 7 ORAGE, 8 RÉCOLTE; the others take the channel of an absent machine, otherwise 9 to 16.
- **22 machines**: FORÊT, RACINE, CANOPÉE, CHANT, ROSÉE, BRUME, ORAGE, RÉCOLTE, ÉCORCE, SPORE, FRICHE, POLLEN, SOURCE, SENTIER, SÈVE, LIANE, ÉPINE, GRAINE, ATELIER, LISIÈRE, **LUCIOLE** (the picture, no sound) and **CONFLUENCE** (the DJ table). SENTIER, SÈVE and LUCIOLE make no sound; LIANE hardly any.
- ORAGE and ÉCORCE place themselves on the master. CHANT plays CANOPÉE to start with, and up to twelve machines (its chapter).

### The guests

Chords, Knobs, Turing, Keys, Steps, Chance, Grain and Keybed are small machines that go with another one (14 hosts: all except SENTIER, ÉPINE, SÈVE and LUCIOLE). With the mouse: right click the machine, "Add a guest", or its tab SETUP, page MACHINE, **Add It**. On the Push they have no button of their own: the machine's button then **Out / In** (or **Shift + In / Out** on a machine that uses In / Out) = the next / previous guest; **Note** = back. Turing and Steps feed MOD 1-4 with no cable; Keys plays its machine; Grain records its machine (New). Chance only acts with a cable.

## Choosing the machine

| Gesture                      | Effect                                                                |
| ---------------------------- | --------------------------------------------------------------------- |
| Button of the top button row | That machine takes the Push, on the page where you left it            |
| Up / Down                    | Previous / next machine                                               |
| ◄ ► (no page open)           | Machines 1-8 / 9-16 (except a machine that takes the arrows: LUCIOLE) |
| Mute / Solo + machine button | Mute / solo, on the bar (Shift = right away)                          |
| Delete + button              | Stops the machine on the bar; again = it resumes                      |
| Shift + Solo + button        | CUE: the machine in the headphones                                    |
| Hold Pan & Send              | ORAGE on top of any machine                                           |

Colours: green = in front; full = it is sounding; dim = silent; red = muted; blinking = waiting for the bar. **When you arrive on a machine**, line 4 of the screen shows for 4 s what Accent, Repeat, Octave, Record, Double, Quantize and Shift + encoder do here (the table further down). A button of the bottom button row, Shift or Select clears it.

## The grammar

**Modes.** Note = play; Clip = write (steps, except BRUME: the journey, ORAGE: the transitions, RÉCOLTE: the capture); Track = the machine's console; Device = the settings; Browse = the sounds; User = your own bank (saves on release, if nothing else was touched).

**Device.** Eight tabs on the bottom button row (SOURCE, FILTER, AMP, FX, MOD, SEQ, MACHINE, and an 8th specific to the machine). Device = the last tab seen, then the next page; Shift + Device = the previous one; tab button = that tab, again = next page; **hold tab + scene button n = page n** (beyond the 8th page of a tab: repeated Device only). Note, Clip, Track close Device. The pads stay those of the previous mode.

**TEMP.** Hold User + encoders = twist the sound for a moment; release User, everything comes back in 50 ms, nothing is written.

**Browse.** Encoder 1 = the list; scene buttons = its pages; button of the bottom button row = load that sound; Browse again = close, and load the line if you moved in the list (opening then closing without turning anything loads nothing; nor does closing while holding Shift). Note, Clip, Track or Device close the list without loading anything. **Encoder 8 = GENRE** (ALL, PSY, FOREST, DARK, GOA, PSYCHILL, AMBIENT, DUB, DOWNTMPO, TECHNO, MENTAL, CLUB: only those the machine has); the filtered list starts with `? DICE` (a random sound of the genre) and the genre becomes the GEN style. User (list open) = factory / own bank. **User** alone stores under `USER 01`…; **Shift + User** = the name. A sound taken from Browse arrives at the level of the machine's other sounds.

**INIT (start from nothing).** Hold Delete + Browse = the edited sound stripped bare (all machines with sound: the sound in front, the track, the pad, the slot, the voice, the layer; ÉCORCE: the chain; ORAGE: the effect shown; LUCIOLE: the picture; CHANT: expression and ornaments): engine or sample, level and notes kept, the rest at neutral, its MOD links gone; Undo gives everything back. RACINE, SPORE: also row 6 pad 7, FAM INIT. ATELIER: also Delete + GEN (bottom button row).

**Generating (New).**

| Gesture                                   | Effect                                                                                  |
| ----------------------------------------- | --------------------------------------------------------------------------------------- |
| New                                       | MUTATE: a variation around the anchor                                                   |
| Shift + New (released)                    | GEN in the chosen style                                                                 |
| Hold Shift + New + pad of row 1           | GEN in that style (◄ ► = page of styles)                                                |
| Hold Shift + New + pad of row 2           | MUTATE of one kind (pad 1 = ALL)                                                        |
| Delete + New                              | Back to the anchor (set by the GEN), everywhere                                         |
| Duplicate + New / Duplicate + Shift + New | PAGE MUTATE / PAGE DICE of the 8 settings shown (ÉCORCE: no); Select + New does nothing |
| Undo / Shift + Undo                       | Undo / redo (16 levels; 10 on FORÊT, CANOPÉE, POLLEN, SOURCE, BRUME, FRICHE, LUCIOLE)   |

- Play running: GEN and MUTATE **land on the bar**, New blinks; Undo before the bar cancels what is waiting (`GEN cancelled`).
- The GEN page = Device > SEQ, 2nd page: `Style`, density, `Target` (NOTES / SOUND / ALL), `Mutate`. Row 8 of the pads on this page = KEEP per element.
- **An empty machine** draws everything at the first GEN (notes and sound). **Another style** (hold Shift + New + pad of another style) also draws the sound on RACINE, SPORE and ROSÉE. The same style generated again follows `Target`: with NOTES, **the sound does not move**. A GEN does not touch ENERGY, the levels or the sends.
- Loading a factory sound in Browse also sets the GEN style (`GEN style: TRIBE`).
- Exceptions: RÉCOLTE (New = capture), ORAGE (New = MUTATE of the held effect, Shift + New = a favourite), LIANE, SÈVE, LUCIOLE, ÉCORCE (hold New + row 1, without Shift).

**The scenes of a machine: 32 patterns.** The scene buttons show the page chosen on Session (A1-A8 … D1-D8; Shift + Up / Down on Session).

| Gesture                             | Effect                                                                                                                       |
| ----------------------------------- | ---------------------------------------------------------------------------------------------------------------------------- |
| Scene button                        | That pattern on the bar; Shift = right away (on the one playing: restart)                                                    |
| Hold 0.5 s                          | Stores what is playing (empty or current scene)                                                                              |
| Select / Delete / Duplicate + scene | Version stored by hand / clear / copy what is playing                                                                        |
| Hold scene + another scene          | Chain; + Shift = "?" chain (a scene drawn at random; its LED blinks amber before it arrives)                                 |
| Hold scene + encoder 1 / 2          | To which scene / after how many passes                                                                                       |
| Hold Double + scene                 | Speed: 1/4 TIME … NORMAL … QUAD (step machines)                                                                              |
| Hold Double + bottom button 1-4     | Direction: FORWARD, REVERSE, PENDULUM, RANDOM (step machines, including ÉPINE, GRAINE, ATELIER, LISIÈRE, LIANE; not ROSÉE) |

**ALL SCENES (hold Shift + tap Select, or the ALL SCENES button on the screen; the same gesture turns it off)**: lit, Select blinks and a sound setting you turn changes in every filled scene of the machine, by the same distance for a knob, to the same value for a choice; one Undo gives all the scenes back, and Select + scene still recalls the version stored by hand (FORÊT, RACINE, SPORE, CANOPÉE, POLLEN, SOURCE, ROSÉE, BRUME, FRICHE, ORAGE, ÉPINE, ÉCORCE, LIANE, GRAINE; the others answer `not on this machine`).

AUTO STORE (ON on a new machine) stores the scene you leave. **The finger wins**: an encoder you are touching keeps its value when a scene arrives (`CUTOFF held: hand kept`, hardware Push only). Colours: green = playing, blinking green = waiting, blinking yellow = next in the chain, dim amber = filled.

**The steps** (FORÊT, RACINE, SPORE, CANOPÉE, CHANT, ROSÉE). Tap = place, short tap on a filled step = clear it, Shift + step = soft note. **Hold step + encoders** = NOTE, VEL, LENGTH, PROB, COND, MICRO, RATCH, SLIDE; **hold step + encoder of a Device tab** = lock (Delete + hold step + encoder = removed); **Accent + held step** = accent of the step; Fixed Length + step = last step; Duplicate + step + step = copy; hold step + a later step = tie (not on FORÊT). COND goes from 1:2 to 8:8, FILL, FIRST…; **hold step + Shift + encoder 7** = shape of the ratchet (`x4 BUILD`); **encoder 8 SLIDE** = off / ON / LOCK / ON+LOCK (RACINE, SPORE; FORÊT: off / LOCK): LOCK makes the locks slide to the next step. **Hold step + Fixed Length + encoder of a locked setting** = the condition of that lock (1:2, FILL, PRE…), on the six step machines; Fixed Length + VEL / RATCH = velocity / ratchet of the step as a conditional lock (FORÊT: MICRO too).

**Modulating (Add Track = MOD).** Hold MOD + turn = that setting follows the LFO; hold MOD + pad 1-8 of row 8 then turn = another source (LFO 2, LFO 3, envelope, velocity, random, link, rack LFO, kick); hold MOD + pad 1-4 of row 7 = followers AMP 1-4, pad 5 = pitch envelope P ENV; hold MOD + pad 1-8 of row 6 = macros MAC 1-8; hold MOD + a pad of rows 1 to 5 (or 6-8 of row 7) = pressure; MOD + Delete + turn = removed; Shift + MOD = LFO page. `~` in front of a value = modulated. After the MOD tab: LFO 2, LFO 3, ENV, ROUTES, CURVE, ALL, MACRO, AMP, PITCH, SOUND, FOLLOW. Jacks MOD 1-4: MOD > CV IN, pad of row 8 then turn the setting.

**Modulating each note separately.** Hold MOD + pad 1-6 of row 5 (envelope, LFO, velocity, pitch, pressure, random of the note), let go of everything, then turn the setting within 30 s: each held note has its own. Taken by CANOPÉE (Vector, CS-80, Poly SEM, Eighties, Rarities, Scanned, Terrain, TX81Z) and ROSÉE; elsewhere the screen says `not per note here`. Times of the envelope and the LFO: Device > MOD, then Shift + Device (NOTE page).

**LIVE.** Finger on an encoder of Note + Device, then turn a setting = that Note encoder takes it; Delete + finger = given back.

**Select = help.** Hold Select = the machine's legend; held alone 1 s = the button card on lines 2-4, as long as it is held (another button, a pad or an encoder brings the legend back).

**BOUNCE.** **Hold Select + Record 1 s**: the machine records its loop at the next bar (16 bars at most), then plays it back without computing: same sound, less processor. `BNC WAIT`, `BOUNCE 2/4`, `BOUNCED`. A short press does nothing (`BOUNCE: hold Select+Record 1 s`); the same gesture held 1 s returns it to live (`BOUNCED: back live`). Refused if a live route modulates it or if FM From is on. No BOUNCE on RÉCOLTE, ORAGE, ÉCORCE, CHANT, SENTIER, SÈVE. Select + Record never records. **FREEZE** only means "the held sound".

**BAKE = hold Fixed Length + New** (freeze the dice) on FORÊT, RACINE, SPORE, CHANT, CANOPÉE, POLLEN, SOURCE, ROSÉE, ÉPINE: what the dice decided on the last pass (PROB, A:B, PRE, NEI) is written into the steps; a step that played becomes "always", a silent step is cleared. One Undo entry. `BAKE: N steps written`, `BAKE: play it a pass first`, `BAKE: no dice on this pass`.

**Recording.** Record in an empty pattern (FORÊT, RACINE, SPORE; CANOPÉE): what you play becomes steps, the loop grows to 1, 2 or 4 bars. **Shift + Record = CAPTURE**: what you have just played without recording becomes the pattern. **Automation** = arms the recording of the encoders; Delete + Automation = clear everything; **hold Fixed Length + scene** = length of this automation pass (1-32 bars): it is not the length of a take (except RÉCOLTE and ORAGE). Hold Shift + Accent = FILL of the machine.

## The time signature of the rack

**The gesture.** Hold Tap Tempo + TEMPO encoder: 4/4, 3/4, 6/8, 12/8, 5/4, 7/8. The screen shows it beside the tempo (`>3/4` = it is waiting for the bar line). With the clock running, it changes on the next bar line; stopped, right away. A scene can also carry its own time signature (Session, hold scene + Scales, encoder 6 METER; see Core). No other gesture: each machine reads Core's time signature.

**The rule.**

- A **GEN** writes one bar of the current time signature: 12 steps in 3/4 and 6/8, 24 in 12/8, 20 in 5/4, 14 in 7/8; 2 or 4 bars if the pattern had 2 or 4. Step 1 falls on every bar line.
- An existing pattern **keeps its length**: 16 steps against a 3/4 run as polymetre. Do a GEN again to line it up. A cleared pattern is one bar long.
- Grids and lines written in 4/4 are read **by role**: each step of the bar takes the step that has the same role (strong beat, beat, off-beat, triplet 8th note), not the one with the same number.
- In 4/4, nothing changes.

**What you hear.**

- **3/4**, the waltz: kick on the 1, snare on the 2 and the 3 (in psy and techno, the kick on all 3 beats); the basses keep beats 1, 2 and the pickup at the end of the bar; a walking bass walks on 1, 2, 3; the chords change at the bar line.
- **6/8**, two dotted beats: the kick on each, the hi-hats in triplet 8th notes; the rolling basses roll kick - bass - bass (`Density` sets the amount of 8th notes); AFRO and LATIN: the African bell, over two bars.
- **12/8**, four dotted beats: the shuffle, the slow blues, the bell `x.x.xx.x.x.x`. No swing added inside a dotted beat (it swings by itself).
- **5/4, 7/8** go through the same reading by role, with no figure written by hand. The rack's 7/8 counts 2 + 2 + 3; ORIENT (FORÊT) keeps its aksak 3 + 2 + 2.
- These also follow the time signature: scenes, chains, transitions, sets, mutes, recordings, BOUNCE (whole bars), the bar number, the metronome (one click per beat, higher on the 1), a Chords placed against a machine (a recorded chord lasts one bar, lands on the beat).

**What stays in 4 beats**: the "1 BAR" of ORAGE's STUTTER, HALF, TAPESTOP, SUBDROP and the "1 BAR" LFOs (whole notes); SÈVE's SEQ; a WAV loaded into RÉCOLTE; a break placed as is in FORÊT.

The details are in each chapter.

## What Core takes before the machine

- **Double**: a tap only arrives on release. **Shift + Double** = doubles the automation lanes, on all machines.
- **Delete + an encoder that has an automation lane** clears the lane (not the lock or the LIVE).
- **Double touch of an encoder** (clock stopped) = default value.
- **Add Effect on the REVERB/ECHO/DUCK page** = the insert of the Core channel (Shift = INSERT 2). Elsewhere, Add Effect = the insert of the chosen track, layer or sound.
- **Pressure per note** needs a setting of PUSH CORE, with the mouse: tab SETUP, page PUSH + CLOCK, **Pressure Pad By Pad** (unverified). Without it, the Push 1 sends a single pressure for all held notes.

## Table of exceptions, machine × button

| Machine                              | Accent                     | Hold Repeat                      | Octave                                  | Record                      | Double / Quantize        | Shift + encoder                                        | Strip / Shift + strip            |
| ------------------------------------ | -------------------------- | -------------------------------- | --------------------------------------- | --------------------------- | ------------------------ | ------------------------------------------------------ | -------------------------------- |
| FORÊT                                | everything full            | roll                             | —                                       | take                        | x2 / grid                | Note, Clip: console (enc. n = track n); elsewhere fine | ENERGY / —                       |
| RACINE, SPORE                        | everything accented        | roll                             | keyboard                                | take                        | x2 / micro to 0          | fine; Clip with no step: octave                        | A<>B amount / bend               |
| CANOPÉE, POLLEN, SOURCE              | —                          | roll                             | keyboard                                | take into the sequence      | CAPTURE, a free loop     | fine; Track: 2nd set                                   | ENERGY or MORPH / engine gesture |
| CHANT                                | everything accented        | roll                             | keyboard                                | phrase / overdub            | x2 / tightens the phrase | fine; Track 1-3: octave                                | ENERGY / bend                    |
| ROSÉE                                | everything accented        | roll                             | octave of the voice                     | CATCH                       | x2 / Grid 100 %          | Note, Track: voice console; Source: all                | ENERGY / —                       |
| BRUME, FRICHE                        | ABSORB                     | FREEZE (Delete + Repeat = TAILS) | octave of the layer (FRICHE GATE: page) | tape                        | —                        | Note: layer console                                    | ENERGY / —                       |
| ORAGE                                | held = everything at 100 % | buffer roll                      | —                                       | transition slot             | XY pad / —               | fine                                                   | TENSION or amount / crossfader   |
| RÉCOLTE                              | listen to the inputs       | STUTTER (Shift = SCRATCH)        | HALF / REV                              | capture / overdub           | —                        | Note: console                                          | SWEEP / turntable                |
| ÉCORCE                               | —                          | —                                | —                                       | —                           | —                        | fine                                                   | ENERGY / —                       |
| ATELIER, LISIÈRE                     | see their chapter          | —                                | keyboard                                | take                        | x2 / —                   | fine                                                   | Snd M1 (LISIÈRE: Filter) / bend  |
| LIANE, ÉPINE, LUCIOLE, SÈVE, SENTIER | see their chapter          |                                  |                                         |                             |                          |                                                        |                                  |

**Delete + pad does not mean the same thing everywhere** (Note view): FORÊT clears the **steps** of the track, ÉPINE empties the **sound** of the pad, GRAINE removes the **file** from the slot. Undo gives everything back in all three cases.

**Shift + pad**: soft step (Clip, everywhere), ornament (CHANT Note), freezes the voice (ROSÉE Note), latches the effect (ORAGE), pad lock (ÉPINE). **Track**: console everywhere, except RACINE and SPORE (PATTERNS) and ÉCORCE (faders for 8 settings).

## Sends and insert

- **Four buses for the whole rack**, in Core: A REVERB, B ECHO, C GRAINS, D SHIMMER (their TYPE: Volume > Device > BUSES). On screen, the sends are called **`REVERB`**, **`ECHO`**, **`GRAINS`**, **`SHIMMER`**.
- Last page of the FX tab: **REVERB/ECHO/DUCK** (`REVERB`, `ECHO`, Duck Src, `Depth`, Attack, Hold, `Release`, Curve); Device again = **CORE BUSES** (TYPE and return of the 4 buses). BRUME, ROSÉE, CANOPÉE have **FX SENDS A-D** before it (the 4 sends of the chosen element); FORÊT and RACINE send to C and D in DYN > SENDS.
- **Duck** has the same travel on every machine: 25 % = -3 dB, 50 % = -8, 75 % = -15, 100 % = -24. What it listens to and how long it lasts are set once for the whole rack: chapter Core, "Ducking".
- FORÊT, CANOPÉE, ROSÉE, BRUME keep their **own** echo and reverb: `Own Echo`, `Own Rvb`.
- **Insert** (FX > INSERT): encoder 1 = the effect (Shift = family), 2 = MIX, 3 = PRE / POST (Shift + 3 = **slot B**, a 2nd effect after it), 4-8 = its settings; INSERT 2 = its 8 settings. Slot B can be neither locked nor modulated; the same effect in A and B shares its settings.
- **Cutting an insert live: MIX to 0.** It then costs nothing (except echoes and reverbs, which keep their tail).

**The 79 insert effects**, in the order of encoder 1:

| Family                             | Effects                                                                                |
| ---------------------------------- | -------------------------------------------------------------------------------------- |
| ModFX / Classic FX                 | VIBE, MEMORY / DIM 320, PHASE 90, DELAY 2, PHASER                                      |
| DriveFX / Space Echo               | 808, RAT, LP 101 / RE-201, ECHOREC, EP-3, DUB                                          |
| Filters                            | FILTER, DJ FILT, AUTO WAH, VOWEL, COMB, SMILE, MURF, SHERMAN                           |
| Rhythm FX                          | GATE, PUMP, REPEAT                                                                     |
| Lo-Fi & Color                      | CRUSH, FOLD, RING MOD, SHIFTER, VINYL, RADIO, BODE, BISCUIT                            |
| Chorus & Space / Reverbs           | JUNO CH, ENSEMBLE / EASEL SP, CONV REV, PLATE, 224, GATED, RAINMAKR, GRAMPIAN, SHIMMER |
| Dynamics                           | COMP, EQ, LIMIT, API 550B, LA-2A, 2254, PULTEC, 1176, 670                              |
| Downtempo / Voice / Rotary         | BOUNCE, REVERSE, GROWL / VOCODER / LESLIE                                              |
| Sound Design / Motion / Pitch      | MB DRIVE, SPECTRAL, KEY RES, GRAINS, PANHARM / TREMOLO, FLANGER, ADT / PITCH           |
| Mix Tools / Tape & Amp             | TRANSNT, MULTIBND, WIDTH / TAPE, AMP                                                   |
| Sync Delays / Fuzz & Gate / Glitch | SYNC DLY, GRAINDLY / FUZZ, HARDGATE / SHUFFLE, GLITCH                                  |
| Clip & Shape / Scream & Larsen     | CLIP / SCREAM, LARSEN                                                                  |

Pointers: LARSEN = real feedback howl tuned to the scale; PULTEC = LO BOOST and LO ATTEN together at 60 Hz; 1176 RATIO ALL = the sound that spits; DUB = tempo echo with a filter in the loop; PANHARM = the sound rebuilt from 1 to 33 sines; CLIP has TIGHT (cuts the lows before the saturation). PHASE 90, WAH, VOWEL and RADIO keep the lows.

**Hard drives** (FORÊT AMP enc. 8 `Type`; RACINE / SPORE AMP enc. 8 `DrvType`; insert CLIP): SOFT (the gentle one, default), HARD, RECTIFY (octave), DIGITAL, SHAPER (metallic fold), FUZZ, FOLD, TUBE, STACK. On RACINE and SPORE, `HARD>F` … `STACK>F` saturate **before** the filter; on ACID, MOOG, SH-101 and TAURUS, it is inside the voice: the 303 that screams into its filter (`SOFT>F` = `F>SOFT`, the screen says so).

## Sleep and processor

- On Session, top right: `CPU 74% SPORE` from 70 % (the heaviest machine: the one to bounce first). From 90 %, shown on every page.
- A silenced BRUME (Mute, Solo of another, fader down) sleeps: it stops computing, its meters drop; it starts again as it was. Shift + Solo + its button (CUE) keeps it awake. ÉCORCE sleeps when the rack is silent.
- An insert at MIX 0 costs nothing; a BOUNCE lightens a whole machine.

## Test run

You need: a rack that is playing (at least FORÊT, RACINE, CANOPÉE), Play running.

1. **Fixed channels.** New Core, Volume. _Expected:_ channel 1 = FORÊT, 2 = RACINE, 3 = CANOPÉE, whatever the order of the rack.
2. **Fader with the mouse.** MIXER tab: drag the fader of channel 2, then double click it. _Expected:_ RACINE goes down then comes back; the VU follows.
3. **LOUD.** Hold Master + Master encoder to -14; then Shift + Master during the loud part. _Expected:_ 8 s of listening, `LOUD MATCH: … trim +x dB`, the rack goes up without clipping.
4. **WIDTH.** Volume > Device > EQ 1/2, encoder 6 (WIDTH) on a channel: 200 %, then MONO. _Expected:_ the channel widens, then narrows to the centre.
5. **PAGE MUTATE.** FORÊT, FILTER page: Duplicate + New. _Expected:_ `PAGE MUTATE: n, on the bar`, the filters move a little, not the level. Duplicate + Shift + New then Undo before the bar: `PAGE DICE cancelled`.
6. **Undo that cancels.** Shift + New, then Undo before the bar. _Expected:_ nothing lands; the previous gesture is not undone.
7. **The finger wins.** Keep your finger on encoder 1 in Note and launch another scene. _Expected:_ `… held: hand kept`.
8. **CAPTURE.** RACINE, Record off: play 2 bars, then Shift + Record. _Expected:_ `CAPTURE: n notes written`, the line loops; Undo removes it.
9. **Play direction.** CANOPÉE in sequence: hold Double + bottom button 2. _Expected:_ `DIRECTION: REVERSE`. Button 1: FORWARD.
10. **"?" chain.** Session: hold scene 1 + Shift + scene 2. _Expected:_ `?>` on screen; the drawn scene blinks amber during the last pass.
11. **ARRANGE.** Session, Record; launch scenes 1, 2, 3; Record; Record again. _Expected:_ `ARRANGE: 3 scenes, n bars`, then the playback; tap a scene: `the hand took over`.
12. **Guest.** Right click CANOPÉE, "Add a guest", Keys. _Expected:_ no button; CANOPÉE then Shift + Out = Keys; Note = back.
13. **32 patterns.** Session, Shift + Down (page B); FORÊT, Shift + New, hold scene 1. _Expected:_ `B1`; Shift + Up: A1 plays the old pattern again.
14. **BOUNCE.** CANOPÉE playing: hold Select + Record 1 s. _Expected:_ `BNC WAIT`, `BOUNCE 2/4`, `BOUNCED`, same sound; a short press: `BOUNCE: hold Select+Record 1 s`, nothing happens.
15. **Pages of styles.** RACINE: hold Shift + New, ►, pad 1 of row 1. _Expected:_ `STYLES 2/6 …`, a FULL-ON line; at the next Shift + New, back to page 1.
16. **CORE BUSES.** FORÊT, Device up to REVERB/ECHO/DUCK, then Device. _Expected:_ `FX:CORE BUSES`, the 4 types and their returns.
17. **SENDS in Volume.** Volume, ►. _Expected:_ `SENDS 2/4  A REVERB  B ECHO`; a `+` after the machines whose tracks already send.
18. **SLOT B.** FORÊT track, Add Effect: encoder 1 = CLIP, Shift + encoder 3, encoder 1 = SCREAM. _Expected:_ `A:CLIP` / `B:SCREAM`, the track saturates then screams.
19. **GEN follows Browse.** FORÊT, Browse, load TRIBE, then Shift + New. _Expected:_ `GEN style: TRIBE`, a tribe pattern; with `Target` = NOTES, the kit stays.
20. **Insert with no click.** On a held pad sound, INSERT page, encoder 1 click by click. _Expected:_ each effect fades in.
21. **LOUD without CEILING.** After a MATCH that goes up: Volume > Device > MASTER 2/3, turn CEILING off, then on again. _Expected:_ `held at 0: CEILING off`, then `back: CEILING on`, with no gap.
22. **Button card.** Go from FORÊT to BRUME. _Expected:_ line 4 shows `ACC=ABSORB REP=FREEZE …` for 4 s; Shift clears it. Then hold Select alone 1 s: the 3 lines of the card, as long as it is held.
23. **Genre in Browse.** RACINE, Browse, encoder 8 on MENTAL. _Expected:_ only the sounds of the genre, `? DICE` in the 1st slot; Shift + New afterwards = a mental GEN.
24. **Another style draws the sound.** RACINE playing, `Target` = NOTES: hold Shift + New + ACID pad. _Expected:_ `… +SND`, the line and a 303 arrive together.
25. **Sliding lock.** RACINE, hold step + encoder 8 on LOCK, then a Cutoff lock on that step. _Expected:_ the filter slides to the next step instead of jumping.
26. **Shaped ratchet.** Hold step + Shift + encoder 7. _Expected:_ `x4 BUILD`; the roll rises within the step.
27. **BAKE.** FORÊT playing: hold Fixed Length + New. _Expected:_ `BAKE: N steps written`: the steps with probability become fixed.
28. **MIX 0.** A RAT insert on a track: MIX to 0. _Expected:_ the exact dry sound; the `CPU` load of Session drops a little.

## Common pitfalls

- Play running: a short press on Play or Stop does not stop. Hold 0.5 s (or Shift).
- Almost everything lands on the bar when Play is running. Shift = right away.
- On top of Session, Volume or Scales, most buttons no longer go to the machine (`X: on the machine (Note = back to it)`): Note.
- Modulations, MOD jacks and LIVE are saved with the patch, not in the scenes or the bank.
- A GEN with `Target` = NOTES does not change the sound: this is intended. For a new sound: `Target` SOUND or ALL, or the pad of another style.
- Pressure "per note": nothing without Core's Poly aftertouch option.
- If a gesture does not match what this guide says, the Push screen is right.
