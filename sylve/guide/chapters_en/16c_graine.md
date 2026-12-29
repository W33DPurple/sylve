# GRAINE — the sampler

**What it is.** Eight **slots**, one file each (WAV, AIFF, MP3, FLAC, OGG, M4A; six minutes of it at most). GRAINE finds the tempo, the attacks and the key of the file by itself. Each slot can be played on the pads, set, sequenced (1 to 128 steps) and launched at the right moment, at Core's tempo. **By genre**: the break loop, the chopped voice, the stretched pad sound, resampling the rack.

A slot plays in a **MODE** (SOURCE 1/9, encoder 1):

- **ONE**: the file as one sound; its 16 start points on the pads.
- **LOOP**: a loop at Core's tempo; its 16 start points jump inside it.
- **SLICES**: its slices on the pads (CUT: ATTACKS, EQUAL, BEAT, HAND; up to 64 slices, Octave = slices 33-64).
- **NOTES**: played in Core's scale, eight voices, GLIDE.

Time (SOURCE 1/9, encoder 4): FREE, REPITCH (the speed, like a record), BEATS (the attacks on the tempo), TONES (the pitch kept, with no audible grain on a voice), TEXTURE (long wandering windows: pad sounds, noises).

**At the start**: empty slots; Shift + Browse opens the files, or drop files with the mouse: one on a slot, several from that slot on, or a folder (its first eight sounds by name). One Undo takes the whole drop back. A file GRAINE cannot read says why (`S3: damaged, or not music`) and the slot keeps what it had.

## On its page

Click **LOAD A FILE** in an empty slot or the name of the loaded file. To receive a sound from ATELIER, select GRAINE and the slot beside **SEND** in ATELIER. The WAV lands in that slot.

- **Three views**: WAVE, STEPS and NOTES. **YOUR SLOTS** is at the right of the first line.
- **The eight slots**, at the left: a click opens one, the triangle plays it. Right click an empty one to load a file, or drop a file on the slot you want.
- **WAVE**: a click hears the file from there; a double click puts a cut; right click chooses the part. Over it: ONE, LOOP, SLICES or NOTES, how it starts, how it follows the tempo, REVERSE, GRAIN.
- **STEPS**: a click writes the file at the last note played; Ctrl + drag copies a step; Shift + wheel = the next slice.
- **At the top**: the length of the slot (128 steps at most) and what GEN makes: the sounds, the sequence, or all.
- **RECORD**, under the wave: what it records, and for how many bars. LOCK keeps the slot away from GEN and MUTATE.
- **The eight big knobs**: Tune, Start, End, Cutoff, Resonance, Attack, Decay, Slot Level.
- **The tabs**: SOURCE (the play mode, the tempo and the loop, the slices, the grains, the files), FILTER, AMP, FX, MOD, SEQ, SETUP.
- Drop a file on the slot you want. In **AMP > ENVELOPE**, set Hold, Attack and Decay. Hold a note or play a loop to hear Sustain and Release. **FILTER** offers GRAINE and 26 filters including LP 24. Positive **How Far** opens the filter and negative values close it. **How Fast** sets the decay. Attack, Sustain and Release complete the envelope.
- In **FILTER > DIRT + EQ**, choose the Drive Type and Place. ITS OWN keeps the original processing, PRE comes before the filter and POST after it. In **FILTER > FOLD**, choose Type and Place and raise Amount. **FX > INSERTS** gives each slot two effects with Family, Effect and Mix.

## The buttons

**Note** (row 8 at the top):

| Pads | Role |
| --- | --- |
| Row 8 | The eight slots: tap = play / launch on its grid (LAUNCH: NOW, 1/16, BEAT, BAR, 2 or 4 BARS) |
| Row 7 | Choose a slot, without playing it |
| Row 5 | Stop the slot (on the same grid) |
| Rows 1-2 | The 16 start points or slices of the chosen slot; NOTES: rows 1-4 = the keyboard |
| Shift + slot | Lock it (the GEN skips it) |
| Delete + slot | The file goes away |
| Duplicate + slot + slot | Its settings copied (not its file) |

**PAD** (SOURCE 1/9, encoder 2): ONESHOT, GATE (as long as held), LOOP (loops as long as held), TOGGLE (one tap starts the loop, one tap stops it). **CHOKE**: the slots of a group cut each other off. **FOLLOW**: after F.BARS bars, AGAIN, NEXT, RANDOM or STOP.

**Encoders** (Note): TUNE, START, END, CUTOFF, RESO, HOLD, DECAY, LEVEL of the chosen slot. In / Out or ◄ ► = previous / next slot.

**Bottom row** (buttons under the screen): button = choose the slot (Shift + button too: it does not mute); **hold Mute + button** = mute the slot on the bar; hold Solo + button = solo; **Shift + Mute + button** = dry cut, at once (`S3 CUT dry`).

**Clip = the launcher**: one column = one slot, one row = one pattern of the page (◄ ►: A, B, C, D). Tap = the slot takes its settings from this pattern and starts on its grid; tap what is playing = stopped. **Clip again = STEPS**: rows 8-5 = 32 steps of the track of the chosen slot (◄ ► = pages of 32, up to 128); row 4 = the track; row 3 = the mutes; rows 1-2 = the 16 start points (the pen). Clip again = back to the launcher. **Track** = the console of the slots.

**Hold a step** + encoder: CUE, VEL, LENGTH, PROB, COND, **MICRO** (6), RATCH, **SLIDE** (8). MICRO: ±12/24 of a step, 1/24 per click (Shift: 1/240). SLIDE: the pitch slides from the slot's previous note (60 ms at least, in all modes). **Hold step + an encoder of a Device tab** = a lock; **six locks per step**, the seventh replaces the oldest (`LOCKS 3/6`).

**Scenes**: the 32 patterns (A1-D8: slot settings, sequence, slots playing). Tap = on the bar; Shift + tap = at once; hold = store; Delete + tap = empty; Duplicate + tap = copy; hold one + another = chain. A loop that the new scene does not play fades out in 1 s; hits already played ring to the end.

## Record and resampling

- **Record** (clock running): pad hits are written into the sequence of the slot played, on the nearest step, with their velocity and their offset (MICRO). In 16 LEVELS, the level played becomes a lock of the step (PITCH: the exact pitch). Record again = end. One take = one Undo. Loops (LOOP) and quantized launches are not written.
- **Shift + Record = RESAMPLE**, at the next bar (`RESAMPLE > S2: next bar`). Shift + Record again before it starts = it starts when the sound comes in (`on the sound`). **Record alone stops or cancels it.**
- **Hold Record + scene** = BOUNCE; **hold Record + bottom button** = TAKE: what the machine of this button plays is captured without a cable, at the next bar (Shift: slots 9-16).
- Resampling settings: MACHINE, encoders 2-5 (source, destination, length, mute of the captured machine).

## Device

Tabs SOURCE (9 pages), FILTER (2), AMP (3), FX (4), MOD (5), SEQ (3), MACHINE, +SLICE.

| Tab / page | Encoders 1 to 8 |
| --- | --- |
| SOURCE 1/9 | Mode, Pad, Launch, Tempo, Tune, Start, End, Reverse |
| SOURCE 2/9 | Cut, Slices, Choke, Follow, F.Bars, Glide, Fine, Key (OFF / TO CORE) |
| SOURCE 3/9 GRAIN | On, G.Size, G.Dens, G.Spray, Pitch, Speed (0 = frozen), G.Sprd, Mix |
| SOURCE 4/9 | Window, spacing and direction of the grains; attack threshold; 16 LEVELS; layers; role |
| SOURCE 5/9 LOOP | Direction (FORWARD / PINGPONG), start, loop crossfade, mode of the points |
| SOURCE 6/9 VOICE | Voice (OFF, TRANSWAV, TAPE, CMI, LM-1, **SP1200**, **DISC**, **ELASTIC**), then TRANSWAV: W.Pos, W.Scan, W.Smth, W.Even |
| SOURCE 7/9 | TAPE: T.Soft, T.Wow, T.Tone, T.Len; CMI, LM-1, SP1200: C.Rate, C.In, C.Filt, C.Track |
| SOURCE 8/9 DISC | D.Move, D.Time, D.Span, D.Weight, D.Fader, D.Hand |
| SOURCE 9/9 ELASTIC | E.Form, E.Time, E.Size, E.Flat, E.Track |
| FILTER 1/2 | Cutoff, Reso, Env Amt (positive or negative), F.Decay, Low Cut, Drive, Crush, Vel>Flt |
| FILTER 2/2 | Type, Drv Type, Downsmp, Low, High, DrvPos, Fold, FoldTyp |
| AMP 1/3 | Attack, Hold (on the tempo), Decay, Level, Pan, Vel, `Sl REV`, `Sl ECHO` |
| AMP 2/3 | FDecay, EnvAmt (the filter); P.Dec, P.Env (the pitch); M.Att, M.Dec, M.Amt, M.To |
| AMP 3/3 | **Sustain**, **Release**, **Vary**, F.Att, F.Sus, F.Rel |
| FX 1/4 SENDS (sends) | Master, `REVERB`, `ECHO`, `GRAINS`, `SHIMMER` |
| FX 2/4, 3/4 | INSERT, INSERT 2 of the slot (Add Effect goes there) |
| FX 4/4 SEND/DUCK | `REVERB`, `ECHO`, Duck, DuckRel |
| MOD (5 pages) | ENERGY; LFO (2); ENV (including **P ENV**, encoders 7-8); CV IN; CV OUT |
| SEQ 1/3 | Sequence, track length, mute, **Pulses**; scene fade (Xfade, A, B); **Rotate** |
| SEQ 2/3 GEN | Style, Density, Gen.File, —, —, **FREEDOM**, Target, Mutate |
| SEQ 3/3 CHAIN | Next, Bars |
| MACHINE | Master, source, destination, length and mute of the RESAMPLE |
| +SLICE | Cut, Slices, Start, End, the slice and its edge (cutting by hand) |

**FILTER 2/2, Type**: GRAINE (its own low-pass, the default), LP 12, HP 12, BP, LP 24, HP 24, MS-20, SEM, NOTCH, LADDER, 303, POLIVOKS, WASP, COMB, VOWEL, then **JUPITER, PROPHET, POLYSIX, ODYSSEY, LOPASS G, FORMANT, BANDPASS, BELGRAD**, then SCREAM, SYNTHI, MORPH and COMB-. JUPITER through BELGRAD play in mono on the slot (a panned slot stays in its place, a wide file gets narrower). Can be locked per step.

**Voice SP1200** (SOURCE 6/9): 12 bits at 26 kHz; pitch is made by skipping or repeating the stored samples. Turn TUNE down: the grain gets coarser. C.Track to the right = fixed filter, to the left = it closes with the sound (F.Decay says how fast). Lower C.Rate = the record sampled too fast.

**Voice DISC** (SOURCE 6/9, settings in 8/9): the file as a record. A hit or a step = a move locked to the tempo: BABY, CHIRP, STAB, TEAR, FLARE, TRANSFRM, SCRIBBLE, TAPESTOP, BACKSPIN, START, DICE (random draw). PAD on GATE or LOOP: the move repeats as long as you hold. **The strip = your hand on the record** (nothing else to hold; Shift + strip = ENERGY); D.Hand does the same with the encoder. D.Fader cuts on the tempo (1/9 to 1/32) or at the changes of direction (TURNS). D.Weight = the weight of the record. D.Move can be locked per step: a different move on each step.

**Voice ELASTIC** (SOURCE 6/9, settings in 9/9): pitch, time and formants separated, like the V-Synth. Play notes: the voice keeps its size. `E.Form` makes it smaller or bigger without changing the note; `E.Time` slows down, stops (0) or goes backward; `E.Flat` to the right = the melody of the file on a single note, the one you play; `E.Size` to the left = more bite, to the right = cloud; `E.Track` = the formants follow the note, like a tape. Made for a single voice or instrument; a chord or a noise goes to grains.

**Sustain and Release** (AMP 3/3): for a note or a pad that is held, and for loops. DECAY falls to `Sustain` and stays there; let go, the sound fades in `Release` (at the far left it says `DECAY`: the same time as DECAY). At 100 % and `DECAY`, nothing changes. A hit played once always falls to silence.

**Vary** (AMP 3/3): no two hits alike. Each one is a little higher or lower (0.6 of a semitone at most) and a little weaker (6 dB at most), the weak ones darker. OFF by default; GEN sets some on the drums and the slices, very little on a kick or on notes, none on a loop.

**Vel>Flt** (FILTER 1/2, encoder 8): soft hits are darker, not only quieter. 50 % on a new slot; hits above half velocity keep their highs.

**P ENV** (MOD page 3 ENV, encoders 7-8): a pitch envelope on each note, in free playback (not on the grains).

## Files and bank

**Shift + Browse = FILES**: encoder 1 = the file, encoder 2 = the family; **a bottom button = this file into this slot**; Browse = closed. The scene buttons: **1 LIBRARY**, **2 BANK** (your folder: tab SETUP, page SOUND, **Choose It**), **3 ATELIER** (the latest ATELIER render; they are at the top of LIBRARY, family "ATELIER"; read again each time it opens), **4 PREVIEW**, **8 REREAD**. The screen numbers them. The pads keep playing.

**User** = the eight slots stored in your bank.

## Generating

New = MUTATE (on the bar); Shift + New = GEN; hold New + ◄ ► = style pages, hold New + row 1 = that style; Delete + New = the anchor. **FREEDOM**: SEQ 2/3 encoder 6, or Select + encoder 1, or hold Shift + New + encoder 8.

**A GEN of the sounds keeps the balance of your slots**: when it closes a filter or adds DRIVE, it sets LEVEL so that the slot is as loud as before, and it never closes a filter so far that the file disappears. MUTATE does the same. The kick, the bass and the loops with a kick in them stay in the middle.

**24 styles** (3 pages): FOREST, PSY, PSYCHILL, DUB, TEKNO, AMBIENT, DOWNTMPO, BREAKS; DARKPSY, FULL-ON, TECHNO, TRIBE, HARDTEK, HARDCORE, FREE, FUNK; DNB, JAZZ, HOUSE, DISCO, SWING, CLASSIC, LATIN, AFRO. The last six have 5 or 6 grids each, drawn by the seed track by track; SWING delays the "and" of the beats through the MICRO of the steps.

**The time signature of the rack**: a GEN writes one bar in Core's time signature (12 steps in 3/4 and 6/8, 24 in 12/8). A track keeps its number of bars: 32 steps written in 4/4 become 24 in 3/4. The grids are read by role (beat, offbeat, triplet 8th notes); in a dotted beat, the 16th notes between the triplet 8th notes stay empty and the swing is not added (the beat swings by itself). A track that exists keeps its length: 16 steps against a 3/4 turn across the bars. The beats of the bar are gray in STEPS.

**Gen.File** (SEQ 2/3, encoder 3): OFF, EMPTY (a file for the empty slots), ALL (for all, except the locked ones). The file GEN knows house, disco, gypsy, brass, orchestra, strings, piano, salsa, bossa, afro…

**Rack crossfader** (Session, Shift + strip): the slots glide to pattern B.

## Test run

Before you start: Play.

1. **A file.** Shift + Browse, encoder 1, bottom button 1. _Expected:_ the file in slot 1.
2. **Play.** Row 8, pad 1; rows 1-2. _Expected:_ the file, then its start points.
3. **Loop.** SOURCE 1/9, Mode LOOP, Tempo BEATS. _Expected:_ the loop at Core's tempo.
4. **Slices.** Mode SLICES, Cut ATTACKS. _Expected:_ one hit per pad.
5. **Notes.** Mode NOTES. _Expected:_ the keyboard in the scale, rows 1-4.
6. **Launcher.** Clip, tap in a column. _Expected:_ the slot starts on its grid.
7. **Steps.** Clip again (STEPS), turn on some steps.
8. **Record.** Record, play the pads for 2 bars, Record. _Expected:_ the hits written in the steps; Undo removes them.
9. **MICRO and SLIDE.** Hold step + encoder 6, then 8. _Expected:_ the hit comes late; the pitch slides from the previous note.
10. **Locks.** Hold step + seven FILTER encoders. _Expected:_ `LOCKS 6/6`, the oldest replaced.
11. **FORÊT filter.** FILTER 2/2 Type JUPITER, high Reso.
12. **Resampling.** Shift + Record. _Expected:_ `RESAMPLE > S… next bar`; Record stops it.
13. **ATELIER.** A render in ATELIER; Shift + Browse, scene 3, bottom button. _Expected:_ the render in the slot.
14. **GEN.** Hold Shift + New, ►, SWING. _Expected:_ the "and" of the beats comes late.
15. **Dry cut.** Shift + Mute + bottom button. _Expected:_ `S1 CUT dry`, at once.
16. **Scene.** A loop in A1, nothing in A2; launch A2. _Expected:_ the loop fades out in 1 s.
17. **Scratch.** SOURCE 6/9 Voice DISC, then the strip. _Expected:_ the file goes forward and backward under your finger, silent when your finger stops moving. Row 8: a move on the tempo.
18. **SP1200.** Voice SP1200, TUNE -12. _Expected:_ a metallic grain that OFF does not have.
19. **Elastic voice.** A voice in the slot, Voice ELASTIC, Mode NOTES, E.Flat to the right. _Expected:_ it sings the note played; E.Form changes its size without changing the note.

## Pitfalls

- The tempo of a file: written in its name (`120BPM`) it is certain. Else GRAINE listens, then checks that the file holds whole bars: a loop cut cleanly on 1, 2, 4, 8 or 16 bars gets its exact tempo, even a short one.
- Key TO CORE does nothing on a file with no key (a noise, a drum loop).
- Slot in DISC: the strip holds the record; ENERGY moves to Shift + strip.
- Shift + bottom button chooses the slot, it does not mute it: to mute = hold Mute + button.
- Record writes the sequence; resampling is on Shift + Record.
- Record only writes if the clock is running.
- The last eight filter types make a stereo file narrower.
- The resampling source is on MACHINE, encoder 2.
