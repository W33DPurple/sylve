# POLLEN — the grain cloud

**What it is.** POLLEN plays a sound as grains (5 ms to one second) replayed as a cloud, or **stretches** it into a pad sound (STRETCH). Each key = a cloud at its pitch (C4 = as is). Built on CANOPÉE (SOUND 1 / SOUND 2, sequencer, arpeggio, patterns, FREEZE, MOD, inserts, sends); Engine: GRAINS first, then all of CANOPÉE's engines. **By genre**: rhythmic tekno granular (SYNC 1/16), the stretched psychill and ambient pad sound, the voice turned to dust.

**At the start**: empty; Shift + New, Browse (GRAINS sounds) or Engine. The default seed is CHOIR.

## On its page

- **Five views**: CLOUD, CHORDS, LINE, MELODY and DUO. The last four are those of CANOPÉE.
- **CLOUD** shows the wave it reads. Click it or drag sideways = the place it reads; drag up = more scattered; the wheel = the size of the grains. At its left, where the sound comes from, and GRAINS or STRETCH.
- **The gestures**: FREEZE, SWARM, DUST, STRETCH, REVERSE, SHIMMER, SCATTER and STUTTER. They last while you hold them; right click = it stays. THEY STAY makes every click hold.
- **A step**: a click writes the last chord, another erases it; the wheel = the next chord; right click = this step only.
- **The eight big knobs**: Position, Spray, Grain Size, Density, Pitch, Scan, Cutoff, Reverb Amount.
- **The tabs**: SOURCE (CLOUD, WHAT IT EATS, GESTURES, SOUND + PITCH, TWO SOUNDS), FILTER, AMP, FX, MOD, SEQ, SETUP.
- Open **SOURCE > WHAT IT EATS** to change what feeds the cloud. Use **SOURCE > TWO SOUNDS** to combine the two sounds.
- In **AMP > ENVELOPE**, Attack, Decay, Sustain and Release shape the volume. Lengthen Release to let notes ring. In **FILTER > SECOND FILTER, ANY MODEL**, choose OFF or one of 26 models. Try CLEAN 24, lower Cutoff and raise Amount under **SECOND FILTER ENVELOPE**. Its Attack, Decay, Sustain and Release open the filter independently of note length.
- In **AMP > DRIVE + FOLD**, set Type and Place for each effect. PRE comes before the filter, POST after it. Raise Drive, then Amount in FOLD. Velocity adds more fold on louder notes. **FX > INSERTS** has two effects. Set Family, Effect, Place and Mix for each.

## What it eats

**FROM** (SOURCE, or the `+GRN` tab):

- **SEED**, nine seeds: VOICE, CHOIR, BELLS, STRINGS, GLASS, WIND, METAL, PLUCK, BEATS (syntheses made in-house).
- **A machine of the rack, without a cable**: FORÊT, RACINE, CANOPÉE, CHANT, ROSÉE, BRUME, ORAGE, RÉCOLTE, SPORE, or VOX IN (ORAGE's microphone). Not FRICHE, POLLEN, SOURCE or LIANE. It keeps the last few seconds (about 8 s at 48 kHz, 4 s at 96 kHz); POSITION 0 = now. Above 70 % of IN GAIN, a soft knee rounds off the input.
- **FILE**: a WAV (eight seconds at most), kept with the session. Drop it on the page, or tab SETUP, page SOUND, **Load A WAV**.
- If the machine goes silent for **2 s and at least the length held in memory** (about 8 s), POLLEN plays the style's seed (`NO>SEED`, `NO SIGNL`); it goes back to the machine as soon as it plays again.
- **FREEZE** freezes the memory; the frozen cloud is kept with the patch.

## The buttons

**Note**: rows 1-7 = keyboard in the scale. **Hold row 8 = eight gestures**: FREEZE, SWARM, DUST, STRETCH, REVERSE, SHIMMER, SCATTER, STUTTER; Shift + pad = it stays, **and comes back with the patch** (FREEZE and its cloud included). Pressure = denser, shorter grains. Strip = **POSITION** (it stays); Shift + strip = bend (all engines). Encoders: Position, Size, Density, Spray, Pitch, Scan, Shape, Seed. Bottom button row = CANOPÉE's (2 LAYOUT; 7 SEQ on the bar).

**Device**: the common pages are CANOPÉE's. GRAINS pages (in SOURCE, FILTER, AMP and `+GRN`):

| Page    | Encoders 1 to 8                                                                                          |
| ------- | -------------------------------------------------------------------------------------------------------- |
| CLOUD   | Position, Spray, Size, Density, Pitch, Jitter, Octave, Reverse                                           |
| SOURCE  | From, Seed, Freeze, In Gain, Scan, Drift Rt, Drift, Sync (FREE, 1/8, 1/16, 1/32)                         |
| GRAIN   | Shape, Spread, Cutoff, Reso, Tune, Level                                                                 |
| AMP     | Attack, Decay, Sustain, Release                                                                          |
| STRETCH | Mode (GRAINS / STRETCH), then in STRETCH: Factor (x8-x50), Window, Smear, Pos, Pitch, Spread, Mode, Seed |

**STRETCH**: one second of FORÊT becomes almost a minute of pad sound. Smear 0 = recognisable, 1 = smooth and blurred. Strip = Pos. Gestures: FREEZE = the head stops, REVERSE, STRETCH = x50, SCATTER = Smear 1. Changing Window while playing = a small gap.

**Generating**: CANOPÉE's 31 styles. Seeds by style: TEKNO, TRIBE, HARDTEK, HARDCORE = BEATS, METAL, VOICE, struck; HI-TECH = without VOICE; PSYCHILL = CHOIR, GLASS, STRINGS, long; AMBIENT = without STRINGS; GOA = METAL, BELLS, VOICE; DARKPSY = METAL, WIND, reversed; TECHNO = STRINGS, METAL, chopped; HOUSE and DISCO = STRINGS, CHOIR; FUNK = PLUCK, BEATS; JAZZ, SWING, LOFI = PLUCK, long; CLASSIC = STRINGS, very long; WORLD = PLUCK, BELLS; AFRO = BELLS, PLUCK; DNB = CHOIR, GLASS, long; BREAKS = BEATS, VOICE; FREE = GLASS, METAL, BELLS, at any size. In GRAINS, the grains skip the silences of the seed (VOICE has some between its words). STRETCH often in AMBIENT, PSYCHILL, DARKPSY, DOWNTMPO, DUB, never in the hard styles; a STRETCH drawn by GEN leaves with the next one, one you chose stays. **GEN never changes FROM.** New = MUTATE.

**Pitch far up.** Two or three octaves over C4, the grains stay clean: they read a copy of the sound made for it, without the harsh reflections of before. A key held while you play others keeps its grains. With Sync on, a key you strike between two hits of the clock sounds at once when the hit just went by, else on the next one; however short, it always sounds. Scan at 0 leaves the cloud where it had gone; a GEN brings it back to Position.

**Settings that wait.** Freeze and In Gain act on a machine, VOX IN or a file, not on a SEED; Factor, Window and Smear in STRETCH; Size, Density, Spray, Jitter, Octave, Sync and Shape in GRAINS; Drift Rt once Drift is up. Turned out of their place, the screen says so (`no effect, …`).

**Undo**: 10 levels.

**What comes from CANOPÉE** (same module): **Record** writes the sequence (in Note as in Clip; Shift + Record = the free loop); the **layer filter** (FILTER, last page LAYER FILTER: Model, Cutoff, Reso, KeyTrk, Env); Onde's **FILT DRIVE** page; with `Target` NOTES, Shift + New never touches the sound; a sound drawn by GEN stays at its level (`GEN: -3 LU (crests)` if it is still low). The **SEND from ATELIER** goes to SOUND 1 or SOUND 2 of **POLLEN**, chosen beside SEND: that sound switches to Onde (`ONDE: … from ATELIER`), Undo takes it back. The instrument drawn by CHANT's GEN does not touch POLLEN.

**The time signature of the rack** (as on CANOPÉE): GEN, MUTATE, the chords, LOWER and +MELO write one bar in Core's time signature (12 steps in 3/4 and 6/8, 24 in 12/8), placed by role. An existing sequence keeps its length; when the time signature changes while playing, it starts again from step 1 on the bar line; at a RATE other than NORMAL, POLLEN realigns itself on the bar line.

## MENTAL and ACIDCORE

- **MENTAL and ACIDCORE**: page 3 of the styles (►►), pads 1-2; about 2 LU below the other styles.

## Test run

You need: Play, a CANOPÉE or a FORÊT that is playing.

1. **Seed.** Shift + New.
2. **Eat a machine.** FROM = FORET, one key.
3. **POSITION.** Strip.
4. **Pressure.**
5. **FREEZE.** Hold FREEZE, mutate FORÊT; Shift + FREEZE.
6. **Gestures.** SWARM, DUST, STRETCH, SHIMMER, STUTTER.
7. **SYNC 1/16.**
8. **Hard style.** TEKNO.
9. **Silent machine.** FROM = RACINE, RACINE stopped. _Expected:_ after about 8 s of silence, `NO>SEED`, the seed plays.
10. **File.** Tab SETUP, page SOUND, **Load A WAV**.
11. **SYNC on long grains.** AMBIENT, 1/32. _Expected:_ no jump in volume.
12. **STRETCH.** Factor x20, Smear 0 then 1.
13. **Frozen STRETCH.** Hold FREEZE.
14. **Gesture kept.** Shift + FREEZE, save, reopen the patch. _Expected:_ the frozen cloud comes back, FREEZE lit.
15. **Loud input.** IN GAIN 90 % on FORÊT. _Expected:_ louder without clipping.
16. **GOA seeds.** GEN GOA ×4. _Expected:_ METAL, BELLS or VOICE, never WIND.
17. **Refusal.** FROM: look for FRICHE. _Expected:_ not in the list.
18. **MENTAL.** ►►, pad 1. _Expected:_ a hard cloud at the tempo; a little lower than the other styles.

## Pitfalls

- The strip is the POSITION, not CANOPÉE's morph (MORPH stays in MACHINE).
- The frozen cloud is kept with the patch; the memory is not.
- The seed waits for about 8 s of silence, not 2 s.
- In STRETCH, far from C4 with a low Smear, it can beat a little.
