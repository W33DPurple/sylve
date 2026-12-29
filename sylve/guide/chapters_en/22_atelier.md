# ATELIER — the ONDE sound made on the Push

**What it is.** A sound workshop in the manner of Serum or Vital, on the ONDE engine: **one sound**, made by **GEN** (a style and a family), moved by **MUTATE**, thrown at random by **FREEDOM**, set page by page, wired with **links** (a held source + an encoder), drawn on the pads, played by its sequencer or its arpeggiator, then **sent** to another machine or **rendered** to a sample. No factory presets: every sound comes from a gesture, and the history replays them; your own bank (User) keeps the ones you want.

**The engine.** Three oscillators on 42 tables (16 of them new, and 2 **GEN** tables: additive, formants, FM, harmonic, or the sound itself frozen), your own tables (**USER 1-8**) and a drawn table (**DRAWN**), a **MORPH** between two tables, unison modes (chord, fifth, octave, random, center), eight VLFOs (delay, smoothing), four envelopes, two drawn **curves** (A and B, 16 points), a matrix of 16 links, the **RACINE circuits** as filters (303, LADDER, MS-20, POLIVOKS, SEM, WASP, JUPITER, PROPHET, POLYSIX, ODYSSEY, LPG, FORMANT, HP24, BP, BELGRAD), six effects in any order, 8 or 16 voices.

**Connecting**: Core hears it without a cable. At the start: a sound drawn by GEN.

## On its page

- **Six views**: SOUND, NOTES, CURVES, DRAW, BLEND and IMAGE. **YOUR SOUNDS** is at the right of the first line.
- **SOUND**: twenty-four families, a click on one makes a new sound of it. Beside them, the whole sound: three oscillators, the filters, the envelopes, the effects. A click on a part opens its knobs. Drag an oscillator up = its place in the table; the wheel = the next table.
- **KEEP**: GEN and FREEDOM leave this part of the sound alone. **HISTORY**: a click goes back to a sound made before.
- Click the destination beside **SEND**. In **SEND GOES TO**, choose a machine and a place, then click SEND. For **GRAIN**, choose its slot. SEND renders a WAV and loads it there. Select the slot in GRAIN. Open **SOUND > REGION**, play a note and adjust Start and Length to shorten the sound. To pick a different file, open **SAMPLES > Find a sound…**. **RENDER** writes a WAV to the renders folder.
- **NOTES**: a click in an empty place writes a note at that pitch; right click = this step only. **CURVES** and **DRAW** are drawn with the mouse, from one side to the other. **IMAGE** reads a picture as a sound: low notes at the bottom, bright is loud.
- **The eight big knobs**: Table, Position, Warp Amount, Unison Voices, Unison Detune, Cutoff, Resonance, Sound Macro 1.
- **The tabs**: SOURCE, FILTER, AMP (the envelopes, the drive), FX (six effects), MOD (the sixteen links, the LFOs, the macros), SEQ, GEN, SETUP.
- In **FILTER > FILTERS**, both Type lists end with **LP 24**. Lower Cutoff to trim the highs. **AMP > SOUND ENV** shapes volume. Lengthen Attack in **AMP > FILTER ENV** for a gradual rise in brightness. Set Filter 1 and Filter 2 separately.
- In **AMP > DRIVE**, use **Type and Place** for each filter. SOFT > FILTER comes before the filter, FILTER > SOFT after it. Raise Drive to compare. **SOURCE > OSC > FOLD IT** folds one oscillator. **SOURCE > SUB + NOISE > FOLD THEM ALL TOGETHER** folds the mix. Set Type, Place, Amount, Symmetry, Envelope and Velocity. **FX** groups the six effects in pairs. Set Note and Length for WAV files in **GEN > SEND + RENDER**.

## The buttons

| Gesture | What it does |
| --- | --- |
| New | MUTATE (its amount: +ATELIER encoder 3) |
| Shift + New | GEN in the style and family of +ATELIER (encoders 1, 2) |
| Delete + New | Back to the anchor: the sound of the last GEN, FREEDOM, INIT or load; Undo cancels |
| FREEDOM (button row) | FREEDOM: style, family, options drawn, everything more likely |
| Undo / Shift + Undo | Undo (16 levels) / Redo; sequence edits are included (a held step and all its settings = one entry) |
| GEN (button row); Shift + GEN | the GEN; its **settings** (GEN page: FREEDOM = encoder 8 alone) |
| Delete + GEN (button row) | **INIT**: a single saw, no filter, no link, no effect |
| Scene, short tap | **pattern** 1-8 of the rack's page, at the end of the one playing (when stopped: at once) |
| Hold scene + encoder | a link from this source to this setting (VLFO 1-4, ENV 2, ENV 3, VEL, SND M1; with Shift: VLFO 5-8, ENV 4, RANDOM, NOTE, RND NOTE) |
| Delete + scene | the pattern emptied (and its sound, except the one playing) |
| Duplicate + scene | the playing pattern copied there, with its sound; Duplicate + scene + scene = the first to the second |
| Delete + encoder | all the links to this setting deleted; the setting does not move |
| Record | the pads are written into the playing pattern; Record again = end; one take = one Undo |
| Double | the pattern twice as long, copied: 16 → 32 → 64 |
| Duplicate + step + step | (SEQ) the first step copied onto the next one, with its locks, COND, SLIDE, TIE |
| In / Out | on the OSC, UNI, VLFO pages: the next oscillator or LFO |
| Shift + encoder | on Table, Tbl B, Dest, Filter, Style and Family: the next group of the list, with its name |
| Octave - / + | the keyboard by octaves |
| Touch strip | amount of Snd M1; it follows once your finger passes over its value, and stays where you leave it; one touch = one Undo |
| Shift + touch strip | bend, two semitones each way; held notes follow; let go = back |
| User / Browse | User stores the sound (`USER nn`); Browse opens this list; a loaded sound can be undone with Undo |
| Device (from ATELIER) | also reaches a Knobs placed next to it, without taking a button in the instrument row |

**Button row under the screen** (no page open): PLAY, SEQ, DRAW, GEN, MUTATE, FREEDOM, SEND, RENDER. With a page open: the eight tabs. **Clip = SEQ** (the open page closes), **Note = PLAY** from SEQ, as on RACINE. An empty step tapped in Clip takes the last note played, brought back into Core's scale if it has changed; nothing played yet = the root.

- **PLAY**: the 64 pads as a keyboard in Core's scale (three degrees per row, like Keys). With the arpeggio on (SEQ 2/2), the held keys play the arpeggio.
- **SEQ**: rows 8-5 = 32 steps (◄ ► = page), rows 4-1 = keyboard. Tap an empty step = the last note played; hold step + keys = its notes (up to 4, a chord); hold step + encoders 1-5 = NOTE, VEL, GATE, PROB, **COND** (1:2, 2:2, 1ST, PRE…, the common list); **hold step + encoder 8 = SLIDE** (ON: the note slides to the next step's note without a new attack, with ONDE's Glide, 80 ms if it is at 0); **hold step + tap a later step = TIE** up to there (the note holds without striking again; same gesture = untied); short tap on a filled step = erased; Delete + step = erased. It plays when Core is running.
- **Record**: with the clock running, play the pads (PLAY or rows 4-1 of SEQ): each note goes to the nearest step, with its velocity and its length; up to 4 notes per step (a fifth is refused, the screen says so). A note longer than four steps carries on as TIE over the empty steps. You hear what you play, once only: the pattern does not replay the note you have just written. The pattern length does not change: set it beforehand (SEQ, or Double). Stopping the clock ends the take, Record stays armed; leaving ATELIER turns it off. When stopped, Record waits for Play. Undo gives back the pattern from before the take; another gesture on the steps in the middle splits the take into two entries.
- **Double**: the second half is the exact copy of the first (notes, locks, COND, SLIDE, TIE); at 64 it refuses. **Hold Duplicate, one step, another step** = copy; keep tapping to copy elsewhere, ◄ ► changes page in between; each copy = one Undo. Duplicate + scene is still the pattern copy: the two do not mix.
- **Sequence locks**: hold step + an encoder of an open Device page = this setting locked on this step (8 per step, "L" before the value, the step changes shade), released at the next step; Delete + same gesture = lock removed; Fixed Length + same gesture = condition of the lock. A lock holds even when ATELIER publishes a setting in the middle of a step.
- **DRAW**: curve A (DRAW again = B); one column = one point, one row = its value; ◄ ► = points 1-8 / 9-16. The curves serve as a VLFO shape, as an envelope (ENV 3, ENV 4) and as a link curve.
- **DRAW a 3rd time = TABLE**: the **DRAWN** table (last choice of Table). Frames A-D along Pos (encoder 1 FRAME, 2 FRAMES = how many). Encoder 3 VIEW switches the frame to WAVE (16 or 32 points, encoder 4; ◄ ► = the pages of 8) or HARM (harmonics 1-32, one row = 6 dB, bottom row = off). Encoder 5 COPY > = the frame to the next one; 6 FROM = the current shape of OSC 1 at its position; 7, 8 = Table and Pos of OSC 1. You hear it while you draw (OSC 1 moves to DRAWN if it is not there); Undo, the patch and the history keep it.
- **SEND**: the sound goes to the place chosen, a machine of the session and where in it. On the page: the list beside SEND, a line for each machine, a key for each place with what it holds; the choice stays, so SEND again goes back there. On the Push: +ATELIER encoder 5 (`Send to`) goes through the same list, with Shift one machine at a time. Two machines of a kind have a number, from the top left: LISIERE 1, LISIERE 2. The screen says `SENT > LISIERE 2, TRACK 1` once the machine has the sound, `NOT TAKEN` if it is switched off, `IS GONE` if it has left the session: nothing goes anywhere else.
  - **The sound itself.** LISIÈRE: a track, or the first empty one; it takes everything, the effects too. Another ATELIER: in place of its sound. CANOPÉE, POLLEN, SOURCE: SOUND 1 or 2, which becomes ONDE; it comes at the level of a sound drawn there: the machine hears it once, apart, then evens it out over its first notes. RACINE, SPORE: SOUND A or B, reduced: the bass keeps its filter, its envelope and its glide, and is brought back to the level of its style. ROSÉE: a voice, which takes the table, the position, the fold and the symmetry of OSC 1 only. A USER or DRAWN table travels with the sound (one table per machine, kept in the patch). What the machine does not have (RACINE's circuits as filters, the GEN tables, ATELIER's effects) plays its substitute (LADDER, ANALOG, nothing).
  - **A WAV**, made then loaded there, for the machines that play files: a track of FORÊT or RÉCOLTE, a slot of GRAINE, GRAIN or KEYBED, a pad of ÉPINE, the GRAINS layer of BRUME or FRICHE (they have none: the layer chosen becomes GRAINS). Its note and its length are those of RENDER (`Rnd Key`, `Rnd Len`): for a kick, choose a low note and one second. The file stays in the folder of the renders.
  - **ALL**: every machine that plays the sound itself takes it, each on the sound or the track open there, as before. A session made before keeps its target.
  - Undo on the machine that received brings back what it had.
- **RENDER**: a WAV of the note of encoder 6, as long as encoder 7, in `%LOCALAPPDATA%\Sylve\PushRack\atelier\`. Renders are at the top of the lists of GRAINE (Shift + Browse, scene 3 ATELIER), FORÊT (Shift + Browse, view by machine, group ATELIER) and RÉCOLTE (Shift + Browse), newest first.

## Set the GEN before drawing it

**Shift + GEN** (bottom row, no page open) opens **+ATELIER 2/6 GEN**. The page stays open: set, Shift + New, listen, set again. **FREEDOM = encoder 8, alone** (hold Shift + New + encoder 8 still works, it is the same value).

| Encoder | From … to … | What it changes in the next GEN |
| --- | --- | --- |
| 1 Mod | 0 to 200 % | number and strength of the modulation links; 0 = no link; above 100, extra links |
| 2 Speed | slow … fast | the speed of the VLFOs (up to three octaves each way, four divisions if they are synced) |
| 3 Length | short … long | the envelopes: short and percussive, or long and held |
| 4 Bright | dark … brt | the filter cutoff |
| 5 Dirt | clean … dirty | drive, fold, warp, amount of the effects that add dirt |
| 6 Rich | plain … rich | oscillators, unison, sub, noise |
| 7 FX | 0 to 200 % | number and MIX of the effects; 0 = none |
| 8 Liberte | 0 to 100 % | FREEDOM |

One click = 5 %, with Shift 1 %; the encoder stops on the normal value. Everything at `normal` and 100 %: the plain GEN, unchanged. The level stays the one set by the GEN. A link to PITCH stays a vibrato of a quarter of a semitone at most.

**+ATELIER 3/6 KEEP**: OSC, FILTER, ENV, MOD, FX on KEEP = this part of the sound stays, the GEN redraws the rest. MOD kept on new oscillators: a link to an oscillator that has become silent moves to OSC 1, a link to its tuning (Semi, Fine) is dropped.

FREEDOM (bottom row) and the GENs from Session follow these two pages. They are in the patch, and each step of the history keeps its own: replaying it gives back the same sound.

**A new line, and force.** GEN of notes in an empty pattern writes **two bars** (four in CHILL, DUB and AMBIENT); a length you chose with Length stays, a pattern that has notes keeps its own, and a rhythm is never one of the last four when the style has others. A sound GEN draws answers how hard you play: a soft note (40) is 5 to 7 dB under a strong one (100), and darker when the filter is a low-pass. Sirens, risers and drones do not follow the force. An older session keeps the draws it had; **Initialize** gives it the new ones. **MUTATE and the type of a filter keep the level** of the sound; a high-pass, which takes nearly everything away from a bass, still makes it quieter.

**INIT** (Delete + Browse, or Delete + GEN of the button row; with the mouse, tab SETUP, page SOUND, **Start From A Saw**): to make a sound from scratch. OSC 1 alone as a pure saw, filters OFF, no link, no effect, Sustain at 100 %, no glide, no drift, no unison. The **step locks** of the playing pattern go too (its notes, velocities, SLIDE, TIE and conditions stay); a single Undo gives back the sound and the locks. The MOD 1-4 inputs and the routes stay connected and the screen counts them (`INIT: one saw  (2 MOD still on)`): remove them in MOD > CV IN. The sequence, the USER and DRAWN tables and the GEN settings stay; Undo brings back the previous sound.

## BLEND: two sounds made one

**+ATELIER 5/6 BLEND** melts a sound **B** into the wave of a sound **A**. It is not a morph (from one to the other) and not two sounds on top of each other: B is read by the wave of A, so its harmonics are A's own, they fall with it, and nothing cancels from one hit to the next. The use it was made for: a sound of ATELIER melted into a kick.

| Encoder | What it does |
| --- | --- |
| 1 `A leads`, 2 `B melts` | The two sounds: SOUND (what ATELIER plays), KICK, KICK LNG, KICK 808, then your files (the renders of ATELIER, `Documents/PushRack/Samples`, the samples of Sylve). Shift = ten at a time |
| 3 `Blend` | How much of B, above the split |
| 4 `Lock` | 100 %: B is read by the wave of A. 0 %: B at its own pitch. `no pitch`: A has none to follow (a noise, a snare), B is then only shaped and placed |
| 5 `Shape` | B takes the loudness of A, its swell and its fall |
| 6 `Split` | Under it, A alone: the weight of the kick stays whole |
| 7 `Room` | 0: the two added. 100 %: band by band, the louder one takes the place, the other makes room |
| 8 `B Pitch` | Locked: an interval over the note of A, always a pure one (12 = an octave, 7 = a fifth). Shift = an octave |

**The pads.** Row 8: **A**, **B**, **BLEND** (heard at once), **WAV**, **TAKE A**, **TAKE B**, **SWAP**, **DICE** (another dose of the same two sounds). **TAKE** waits for the next sound the rack plays, whatever the machine, and keeps it (2.5 s at most): stop the clock, press TAKE A, then hit the kick of FORÊT. Row 7: **USER 1-8**, the blend as a **wavetable** in that slot, and OSC 1 plays it; **Shift + pad** = **the whole sound**: the table going by once, the fall of the pitch and the length of A. The screen says the note to play it on. A place that held SOUND keeps the sound it had, as a file (`SOUND_001`): the next blend is not made of this one.

**With the mouse**: the view **BLEND** shows A, B and the blend one under the other, each with HEAR. The lists of A and B have the sound of ATELIER, three kicks and **A file…**; TAKE WHAT PLAYS NEXT waits for a sound of the session. At the right: SWAP A AND B, ANOTHER DOSE, MAKE A TABLE, MAKE THE SOUND, WRITE A WAV. The amounts are in the tab GEN, page BLEND.

**Where it goes.** The wavetable is a file (`Documents/PushRack/Wavetables`, `BLEND KICK+SOUND 1.wav`, 2048 samples a cycle, 32 cycles at most): **SEND** carries it to the selected ONDE sound. The WAV (`BLEND_…`, beside the renders) goes on a track of FORÊT (Shift + Browse, ATELIER) or in GRAINE. A wavetable keeps the colour of the sound and how it moves, not the click of its attack: for a kick to put in a drum pattern, take the WAV.

## The styles

**+ATELIER, encoder 1 (Style)**: 19 styles. PSY, CHILL, TECHNO, FREE, DARK, AMBIENT each have their color (TECHNO short, dry and tight; DARK low, saturated and long; CHILL warm; AMBIENT slow and wide), then ACID, HOUSE, FUNK, JAZZ, CLASSIC, SWING, LO-FI, TRANCE, DUB, DNB, BREAKS, GARAGE, AMAPIANO. Each style has **4 recipes** that the seed draws at each GEN (JAZZ: FM electric piano, vibraphone, organ, soft brass; CLASSIC: strings, woodwinds, church organ, harp; SWING: clarinet, muted trumpet, double bass, vibraphone…). The family (encoder 2) is still the role (register, envelope); the recipe is the instrument. The screen says `GEN LEAD JAZZ EP`. The rack style (Session, hold Shift + New + a pad) finds its own by name: JAZZ, SWING, CLASSIC, FUNK (and DISCO), HOUSE, ACID, TRANCE, LO-FI (trip hop, hip hop). Other genres take the closest neighbor: HARDTECHNO, HARDTEK and HARDCORE → DARK; IDM → AMBIENT; DOWNTEMPO → LO-FI.

**+ATELIER, encoder 2 (Family)**: 24 families in four groups; **Shift + encoder** jumps from one group to the next. **NOTES**: the ten of always, PAD to FX. The fourteen others have recipes of their own (five to seven each, drawn by the seed); the style puts its color on them, one of its tables, one of its effects.

| Group | Family | What it draws |
| ----- | ------ | ------------- |
| **ONE SHOT** (a tap plays it all) | ZAP | lasers, pews, chirps that rise, ricochets, sync |
| | PERC | blip, tom, wood, metal, glass, shaker, log drum |
| | HIT | boom, impact, film brass, orchestra hit, sub drop, thunder |
| | STAB | a chord on one key: rave, dub, house, voices, glass, backwards |
| | WHOOSH | a breath that passes, one sucked up to the cut, wind, jet, spin |
| **TRIPPY** (held or in rhythm) | GLITCH | stutters, data, modem, broken, tape rewound, skipping disc, 8-bit console |
| | BUBBLE | drops, boil, liquid resonance, frog, sonar |
| | TRIPPY | endless climb, melting notes, phases, voices that change, sitar, kaleidoscope, vortex |
| | ALIEN | robot, unknown language, ghost, insect, beast, hive |
| | SIREN | dub siren, wail, alarm in time, saucer, ray gun |
| **MOTION** (a held note) | RISER, FALLER | a rise or a fall over 1, 2 or 4 bars at the tempo; `Length` on the GEN page changes how many bars; FALLER also has the tape stop |
| | PULSE | one held note makes the rhythm: gate, pump, octaves, wobble, 303, three times at once, sixteen steps drawn at random |
| | DRONE | tanpura, engine, space, throat, deep sea, bowl |

GEN of notes follows the family: RISER and FALLER = one held note as long as the rise; DRONE = one note (and its fifth); PULSE and TRIPPY = a note a bar; HIT and WHOOSH = one hit a bar; the others take the rhythm of the style. LISIÈRE has the same families.

## Device

| Tab | Pages |
| --- | --- |
| SOURCE (8) | OSC and UNI (**In / Out = oscillator 1, 2, 3**, written in the title: `OSC 2`), SUB NOISE, FOLD, MORPH, OSC MORE, GEN TABLES, USER (your own tables: 1 Slot, 2 File, 3 RND, 4 Clear) |
| FILTER (3) | FILTER 1, FILTER 2 (the RACINE circuits among the types; F Morph: LP > BP > HP), FILT DRIVE (DrvTyp1, DrvTyp2) |
| AMP (4) | AMP ENV (ENV 1 and Level), FILTER ENV (ENV 2, both Env Amt), MOD ENV 3, MOD ENV 4: one envelope a page |
| FX (8) | 1: encoders 1-6 = the effect in each slot, one by one (the whole catalog); Shift + encoder = one family at a time; Delete + encoder = slot emptied; 7 = FX MIX; 2: the MIX of each effect; 3 to 8: the settings of effects 1 to 6 |
| MOD (6) | MATRIX, VLFO (**In / Out or encoder 8 = LFO 1 to 8**; Shape, Rate, Mode, Fade, Delay, Smooth), MOD, MOD 2, CV IN, CV OUT |
| SEQ (2) | 1: Length, Rate (1/32 to 1/4), Transp, Pattern (32, A1 to D8, the next one waits for the end); 2 ARP |
| CURVES (8) | A 1-8, A 9-16, B 1-8, B 9-16, then the time of each point (TA 1-8 … TB 9-16) |
| +ATELIER (6) | 1 Style, Family, Mut Amt, History, Send to, Rnd Key, Rnd Len, Cost · 2 GEN · 3 KEEP · 4 OPTIONS (A Timed, B Timed, Oversmp) · 5 BLEND · 6 IMAGE |

Hold tab + scene n = its page n. No page open: the first eight ONDE settings (Table, Pos, WarpAmt, Unison, Detune, Cutoff, Reso, Snd M1).

**Shift + encoder on a long list** = the next group, named on the screen (`Dest > FILTER 1: F1 Cut`); to the left, the start of the group then the previous one; without Shift, one by one. **Table** and **Tbl B**: WAVES, VOICES, METAL, FM, STRINGS, DIGITAL, NOISE, USER, GEN DRAWN. **Dest**: OFF, PITCH, OSC 1, 2, 3, SUB NOISE, FILTER 1, 2, MIX, LFO RATE, LINKS, FOLD, MORPH. **Filter**: OFF, ONDE, CIRCUITS. (Source does it too.) Same when locking a step.

**MATRIX** (MOD, the first page of the tab): 1 Source, 2 the link shown, 3 Dest, 4 Amount, 5 Curve; AUX is on MOD:MOD 2, encoder 5. **Delete + encoder 1, 2, 3 or 4 = the link shown is deleted** (`L5 deleted`), one Undo entry; the links that moved its amount go with it (`L5 deleted, +1 on its amount`). With a SEQ step held: Delete removes the lock. Same gesture on the ONDE MATRIX page of CANOPÉE, POLLEN, SOURCE, RACINE and SPORE.

**Delete + the encoder of a setting** (on any ONDE page, or with no page on the first eight) = all the links to this setting deleted (`Cutoff: 3 links deleted`, or `Cutoff: no link`); the setting does not move, one Undo entry.

**The scene buttons** show the patterns: green = playing, blinking green = waiting, amber = filled, off = empty. Short tap = the pattern and its sound. Held for more than half a second, or as soon as an encoder turns: it is a link, no pattern starts. With Shift: links only. Holding Select shows both (`A3 used`, `VLFO 3`).

**MUTATE and tuning**: a link from a VLFO (or from RANDOM) to PITCH stays a vibrato, a quarter of a semitone at most. A link already set further is neither changed nor increased: turn it down or delete it in MATRIX. Envelopes to PITCH (zaps) stay free.

**USER 1-8** (SOURCE 8): encoder 1 = the slot, 2 = the file (Documents/PushRack/Wavetables folder, then the twelve supplied tables; loaded when the encoder stops), 3 = RND (a random file), 4 = clear. OSC 1 takes the table if no oscillator plays it. With the mouse: tab SOURCE, page MADE TABLES, or tab SETUP, page SOUND (My Slot, Load A WAV). A missing file = ANALOG, with no error.

**+ATELIER 6/6 IMAGE**. From left to right, Reading, Lasts, Contrast, Floor, Outline, Highest, In key and Sides. Row 8 controls playback, loop, GEN, MUTATE, Undo, Redo, clear and WAV. Choose a USER table on row 7. Hold Shift to make the whole sound.

**FILTER 3/3**. Encoders 3 to 5 select the fold type for each oscillator. The next three set the mix fold type, position and envelope amount. Set Velocity with the mouse.

**FILT DRIVE** (FILTER 3/3): encoder 1 = drive type of filter 1, 2 = of filter 2: SOFT>F (the default), F>SOFT, HARD>F, F>HARD, RECT, DIGI, SHAPE, FUZZ, FOLD, TUBE, STACK (`>F` before the filter, `F>` after). Drive (FILTER 1 / 2, encoder 4) is a percentage, Shift + Drive its fine setting. With the mouse: tab AMP, page DRIVE, **Type and Place**.

**ARP** (SEQ 2/2): 1 Arp on/off, 2 Mode (Up, Down, UpDown, Random, Played, and Chord: ATELIER is polyphonic), 3 Rate (1/4 to 1/32T), 4 Gate, 5 Octaves (1 to 3), 6 Hold, 7 Pattern. It runs on Core's clock and swing (clock stopped: on its own, at Core's tempo). Record writes the keys you play, not the notes of the arpeggio. A pattern set to "dice" is redrawn at each GEN. **With ARP on, the sequence also goes through the arpeggio**: a SEQ step sounds like the same key held on the pads. ARP off, the step plays its plain note.

**The time signature of the rack**: an empty pattern is one bar long in Core's time signature, in 1/16 (12 steps in 3/4 and 6/8, 24 in 12/8). A pattern that exists keeps its length; when the time signature changes while playing, it starts again from step 1 on that bar.

**Session**: its 32 patterns are clips; the rack's GEN and MUTATE (hold a scene + New, + Shift + New) ask it for a sound.

**A sample as a table**: a WAV dropped on the page (or tab SETUP, page SOUND, **Load A Sample**) becomes the table GEN SAMPLE. **LIVE page**: as on the other machines, eight settings at hand when no page is open.
