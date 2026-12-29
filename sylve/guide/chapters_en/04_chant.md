# CHANT — the melody

**What it is.** CHANT writes, transforms and plays a phrase of 1 to 64 steps, and derives from it a counter-melody (or an answer: ANSWER) and a bass. It follows CANOPÉE's chords and remembers them. **It has no sound**: it plays other machines, with no cable, CANOPÉE to start with. **By genre**: the psy lead, the goa or acid riff, the slow psychill melody.

| The machine it plays           | What it receives                                             |
| ------------------------------ | ------------------------------------------------------------ |
| Mono synth (Minimoog, SH-101…) | the melody (with `Bass` on: the bass, if there is no RACINE) |
| Poly synth (CANOPÉE, Juno…)    | the melody and the counter-melody                            |
| RACINE                         | the derived bass (`Bass`, ROOT to start with)                |
| SPORE, SOURCE                  | the melody (SPORE screams it, SOURCE sings it)               |

With nothing to play, the Push says `NOSYNTH:add/MACH`: MACHINE, encoder 1 `Plays` chooses the machine. With the mouse, **It plays**, on the first line of its page, opens WHO PLAYS IT: the melody, the counter-melody and the bass each go to the machines you click, twelve in all. **To start with**: 32 empty scenes, `EMPTY  New=GEN` / `Browse=PHRASE`.

## On its page

- **It plays CANOPÉE**, on the first line: a click opens WHO PLAYS IT. One dot for each part (MELODY, COUNTER, BASS) and for each machine; the wheel or the arrows show the other machines.
- **Three views**: SONG, STEPS and PHRASES. MELODY, COUNTER and BASS each have M, S and a level.
- **The row of changes**: VARY, ANSWER, SEQ +, SEQ −, INVERT, RETRO, RHYTHM, THIN, FILL, CONTINUE, KEEP, AGAIN. Changes such as VARY land on the next bar. Drag along the numbers of the steps to choose a part of the phrase: VARY and ANSWER then work there only; a click = the whole phrase again.
- **A step**: a click writes the last note you played, another erases it; the wheel = the note; right click = this step only.
- **The eight big knobs**: Octave, Glide, Vibrato, Late Off-beats, Legato, Counter, Expression, Transpose.
- **The tabs**: SOURCE (the three parts), MOD (how it sings, the touch), GEN (the tune, what it keeps, MUTATE, FLOW), SEQ, SETUP (copy a phrase, save it as a MIDI file).
- If a part is silent, open its destination and load a sound there. **CONTINUE** proposes a continuation. **AGAIN** tries another one. **KEEP** accepts the one you hear.

## The buttons

**Note**: 64 pads = keyboard in the scale (amber = root of the chord, yellow = notes of the chord, sky blue = scale, white = note being played, pink = counter-melody); Shift + pad = ornament; pressure = vibrato or brightness. Bottom button row = 8 transformations, on the bar: VARY, ANSWER, SEQ + (Shift = SEQ -), INVERT, RETRO, RHYTHM, THIN, FILL. Encoders: Octave, Glide, VibRate, Feel, Legato, Counter, Express, Transp (with a paired synth: 2-3 = Cutoff, Reso). Strip = ENERGY; Shift + strip = bend. Hold Repeat + pad = roll.

**Clip**: rows 8-5 = 32 steps per page (2 pages); rows 4-1 = keyboard; encoders with no step held = notes of the row (Shift = octave); Record while stopped = step-by-step entry.

**Track**: columns 1-3 = MELODY, COUNTER, BASS (mute, solo, level; holding Mute or Solo works too). Encoders: Mel Lvl, Counter, BassLvl, Ctr Mode, Synth <, Synth >, Ctr Out, Bass (Shift + 1-3 = octave of the parts).

**Device**

| Tab / page                       | Encoders 1 to 8                                                                               |
| -------------------------------- | --------------------------------------------------------------------------------------------- |
| SOURCE 1/3 PHRASE                | Octave, Transp, Fit (OFF / STRONG / ALL), Follow, From, Vowel, Sing, Energy                   |
| SOURCE 2/3 PARTS                 | Mel Lvl, Counter, **Ctr Mode**, Ctr Oct, Bass (OFF / ROOT / LINE), BassLvl, Bass Oct, Ctr Out |
| **SOURCE 3/3 ANSWER**            | Answer, Intrval, Delay, Silence, Chance, CtrSide                                              |
| FILTER, AMP, FX | Those of the synth being played (the tab jumps to the paired machine)                         |
| MOD (3 pages)                    | Press, VibRate, Express, Bend, Glide, Ornamnt, OrnSpeed, VelCurve; CV IN; CV OUT              |
| SEQ 1/3                  | Length, Divisn, Feel, Rotate, Legato, StepOrn, Next, Times                                    |
| SEQ 2/3 CLIP, 3/3 STEP           | PAGE, LEN, REST, TIE, OCT, Layout, Rows; the held step                                        |
| MACHINE                          | Plays, Synth <, Synth >, CtrSide, Twin, MORPH, Rate, AutoStor                                 |
| + STYLE 1/5                      | Style, Density, Keep, Seed, Mut Kind, Length, Divisn, Mutate                                  |
| + STYLE 2/5 AUTO                 | Every, Chance, Mode, Trig, Mut Kind, Leash, Home, Chaos                                       |
| **+ STYLE 3/5 GEN**              | Hook, Repeat, Motion, Range, Space, Tension, Groove, Liberte                                  |
| **+ STYLE 4/5 KEEP**             | RHYTHM, NOTES, HOOK, FORM, ENDING, -, -, History                                              |
| **+ STYLE 5/5 FLOW**             | Flow, Lock, Steps, Fill, Spread, Bias, Chord, Jump                                            |

## Setting up the GEN before you draw it

**+ STYLE 3/5 GEN** (the + STYLE tab, then ► twice). The page stays open: set, Shift + New, listen, set again. Turning never changes the phrase that is playing: the next GEN is what hears it. **FREEDOM = encoder 8, on its own** (the same value as hold Shift + New + encoder 8).

| Encoder   | From … to …   | What it changes at the next GEN                                                           |
| --------- | ------------- | ----------------------------------------------------------------------------------------- |
| 1 Hook    | short … long  | the length of the hook: a quarter of a section, up to two sections that answer each other |
| 2 Repeat  | new … same    | new material in every section, or the hook repeated as is                                 |
| 3 Motion  | steps … leaps | the line moves by scale steps, or by leaps                                                |
| 4 Range   | small … wide  | the distance between the lowest and the highest note                                      |
| 5 Space   | full … airy   | number of notes, silences, breaths, note lengths                                          |
| 6 Tension | calm … tense  | the strong notes inside the chord, or beside it                                           |
| 7 Groove  | strt … sync   | the notes on the beat, or syncopated                                                      |
| 8 Liberte | 0 to 100 %    | FREEDOM                                                                                   |

One click = 5 %, with Shift 1 %; the encoder stops on `normal`. Everything at `normal`: the style and its recipe as they are.

**+ STYLE 4/5 KEEP**: what stays at the next GEN, and at MUTATE. RHYTHM or NOTES: the same setting as Keep (page 1), one or the other. **HOOK**: the first quarter of the phrase stays note for note (including what you played or corrected by hand), and GEN writes the rest with it. **FORM**: the order of the sections of the last GEN. **ENDING**: the last quarter stays. HOOK and ENDING also keep the length and the division.

**History** (KEEP, encoder 8): the last 32 phrases from GEN and MUTATE, `3/12`; turning plays the one before or after again, on the bar, with the GEN and KEEP settings it had. A phrase played or corrected by hand goes in before it is replaced; Undo also comes back. The history is not in the patch, the GEN and KEEP pages are. Each setting of the GEN and KEEP pages has its own Undo: it comes back alone, the phrase stays.

**How GEN writes**: a hook (a whole rhythm from the recipe and a shape of notes), repeated with its notes, accents and slides, moved as a block onto the current chord. The other sections are made with it: same start and another ending, up one degree, head repeated, contrast drawn from the hook (delayed, inverted, stretched), turnaround of a riff or cadence of a song. GEN writes 24 phrases (up to 56) and keeps one of the best four; those that have no hook, wander, have a hole or end in mid-air are discarded. **CANOPÉE or played chords**: the phrase follows their progression. **With no chord**: it stays on the root chord, like the counter-melody and the derived bass.

**GEN after GEN**: the rhythm of the last four phrases is passed over when the style has another. TECHNO, TEKNO, HARDTEK and DARKPSY put one section an octave up in every other phrase, ORIENT has its ornaments and its lowered second on the way down to the root, LATIN and AFRO a slide now and then. **FREEDOM** (encoder 8 of GEN) also writes notes that do not come at every pass (a chance of 60 to 80 %, or one pass in two), and rolls at the end of a section in FULL-ON, DARKPSY, HI-TECH, HARDTEK and ACIDCORE; at 0 the phrase is the same at every pass.

**New touches the rhythm too**: MUTATE in ALL moves the pitches of the hook and, from 25 % of Mutate, one thing of its rhythm: a note a step away, one cut in two, two tied together; a second touch from 60 %. The same change wherever the hook comes back. One of the last eight phrases does not come again. Your riff has to keep its rhythm: `Mut Kind` on NOTES.

## FLOW: the melody that makes itself

**+ STYLE 5/5 FLOW**: a loop of random draws read by a quantizer, like a Turing Machine. It plays in place of the phrase, in the scale and on the clock, with the rhythms of the style. AUTO (2/5), by contrast, transforms the phrase every N loops.

| Encoder  | From … to …     | What it changes, from the next note                                                               |
| -------- | --------------- | ------------------------------------------------------------------------------------------------- |
| 1 Flow   | OFF, ON, PHRASE | ON: FLOW alone. PHRASE: it starts from the written phrase, which drifts. OFF: the phrase as it is |
| 2 Lock   | 0 to 100 %      | 0: always new. 50 %: about one note changes per pass. 100 %: the loop is frozen                   |
| 3 Steps  | 2 to 64         | the length of the loop (Shift = by 4); 12 or 15 shift the loop against the bar                    |
| 4 Fill   | 0 to 100 %      | the number of notes; 50 % = the figures of the style, 0 = silence, 100 % = every step             |
| 5 Spread | 0 to 100 %      | the range; 0 = a single note. In PHRASE, 50 % = the written intervals                             |
| 6 Bias   | -100 to +100 %  | towards the low or the high notes                                                                 |
| 7 Chord  | 0 to 100 %      | the pull towards the notes of the chord, on the beats first                                       |
| 8 Jump   | 0 to 100 %      | by scale steps, or by leaps up to the octave                                                      |

**Modulating**: all eight are targets like any other (hold MOD + encoder, CV IN, the LINKS tab, LIVE). The loop keeps its draws and remakes its notes at every step: even when frozen, an LFO on Bias, Spread or Fill is heard at once, and the loop comes back when it stops.

**The gestures**: **Shift + New** draws another loop, **New** changes part of it (the amount is Mutate); in ON the written phrase does not move, in PHRASE these gestures transform it as usual. **Shift + Record** (CAPTURE) keeps what FLOW has just played, two bars or the length of the loop, in the phrase of the scene; Undo gives back the old one, which is also in History. If you played the keyboard during the last two bars, CAPTURE takes your playing. Holding FILL adds notes. Division, Feel and Legato (SEQ), swing, Fit, the counter-melody, ANSWER and the derived bass apply to FLOW; Density does not (that is Fill).

**Its randomness for the other machines**: in LINKS, CHANT has two more sources, "FLOW's random" (the voltage of the last note, 0 to 1) and "FLOW's gate"; on the Push, `CHA FLOW` and `CHA FL.G`; on the jacks, CV OUT `FLOW` and `FLOWGATE`.

The settings are in the scenes, the project and Undo. Each scene has its own loop, saved with the project.

**+ STYLE, the pads**: all 31 styles at once, with no arrow or page, in the same place as under Shift + New (a single map). The current style is white, the others have the colour of their family. Touching a pad chooses the style (without writing a phrase) and the screen gives its name and family, e.g. `STYLE: JAZZ (jazz)`.

| Row (from the bottom) | Pads                                                                                                                                                                            |
| --------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 1                     | SONG, PSY LEAD, TECHNO, ARPEGGIO, AMBIENT, DEEP, LO-FI, DOWNTMPO                                                                                                                |
| 2                     | The kind of MUTATE that New will do (Mut Kind, like encoder 5): ALL, NOTES, RHYTHM, ACCENTS, FILL, OCTAVES, ORNAMENT (an older patch: ALL comes last); the current one in white |
| 3                     | GOA, ACID, TEKNO, HRDTECHN, FULL-ON, DARKPSY, HI-TECH, PSYCHILL                                                                                                                 |
| 4                     | TRIBE, HARDTEK, HARDCORE, FOREST, MENTAL, ACIDCORE, FREE, FUNK                                                                                                                  |
| 5                     | Pads 1-2: JAZZ, CLASSIC; pads 3-8: AGAIN, GEN, COUNTER, FIT, PRESS, ORNAMENT                                                                                                    |
| 6                     | The mode of the counter-melody                                                                                                                                                  |
| 7                     | The chain of phrases                                                                                                                                                            |
| 8                     | Pads 1-2: CONTINUE, KEEP; pads 3-7: SWING, DNB, LATIN, AFRO, ORIENT (under Shift + New: row 5, pads 3-7)                                                                        |

Families: **chill** blue (SONG, AMBIENT, DEEP, LO-FI, DOWNTMPO, PSYCHILL), **psy** green (PSY LEAD, ARPEGGIO, GOA, FULL-ON, DARKPSY, HI-TECH, FOREST), **techno** red (TECHNO, TEKNO, HRDTECHN, TRIBE, HARDTEK, HARDCORE), **acid** yellow (ACID, MENTAL, ACIDCORE), **jazz** mauve (FREE, FUNK, JAZZ, CLASSIC, SWING). On this page, rows 1-4 are no longer a keyboard.

## ANSWER: the reply in the silences

With **Ctr Mode = ANSWER** (SOURCE 2/3 encoder 3, or Track encoder 4), the counter-voice is silent during the melody and **answers in its silences**.

| Encoder (SOURCE 3/3) | Values               | Effect                                                                                                            |
| -------------------- | -------------------- | ----------------------------------------------------------------------------------------------------------------- |
| 1 Answer             | ECHO, PHRASE, TONIC  | ECHO = repeats what has just been sung; PHRASE = 3-4 notes of its own; TONIC = goes down to the root of the chord |
| 2 Intrval            | 11 values            | The interval from the melody                                                                                      |
| 3 Delay              | 3 values (ECHO only) | How far back the echo reaches                                                                                     |
| 4 Silence            | 1/2 BEAT, 1 BEAT…    | **The shortest silence it answers**                                                                               |
| 5 Chance             | 0-100 %              | The chance that it answers                                                                                        |
| 6 CtrSide            | SAME / OTHER         | Which side the answer comes out of (the same setting as MACHINE enc. 4)                                           |

- **A new CHANT** is set to PHRASE and Silence 1/2 BEAT: as soon as Ctr Mode = ANSWER, it answers.
- **A CHANT from an older patch** keeps ECHO and 1 BEAT: it **hardly ever** answers (silent on 17 styles out of 20, the silences of the GEN last half a beat). Set `Silence` to 1/2 BEAT.
- Turning these settings outside ANSWER mode: `Intrval: heard in Ctr Mode ANSWER`.
- ANSWER cannot be locked on a step, has no automation lane, and PAGE MUTATE / DICE does not touch it; MOD and LIVE take it.

**31 styles**: SONG, PSY LEAD, TECHNO, ARPEGGIO, AMBIENT, DEEP, LO-FI, DOWNTMPO; GOA, ACID, TEKNO, HRDTECHN, FULL-ON, DARKPSY, HI-TECH, PSYCHILL; TRIBE, HARDTEK, HARDCORE, FOREST, **MENTAL** (acid phrases that walk and answer each other), **ACIDCORE** (the hammered 303 riff), **FREE** (no genre frame: every rhythm and every interval), **FUNK** (off-beat 16th-note riff, short), **JAZZ** (bebop line: running 8th notes, by scale steps, swing), **CLASSIC** (cantabile: long notes, by scale steps), **SWING** (electro swing: short, syncopated 1930s brass riffs in swung 8th notes, repeated notes, blue notes), **DNB** (a line with gaps, anticipated over the break), **LATIN** (montuno: the broken chord, anticipated on almost every beat), **AFRO** (in 8th-note triplets, a two-beat figure that goes round), **ORIENT** (singing by scale steps, appoggiaturas, trills, slides).

**Sub-genres drawn by the seed**: in every style except FREE, each GEN draws a sub-genre (no setting) and the screen says so (`GEN JAZZ BOSSA`, `GEN JAZZ BALLAD SAX`). JAZZ: BEBOP, BALLAD (quarter and half notes, space), BOSSA (straight, anticipated 8th notes), MODAL (one chord, fourths), BLUES (I-IV-V riff, blue notes). CLASSIC: BAROQUE, ROMANTIC, MINIMAL (arpeggio ostinato). FUNK: RIFF, GHOST, CLAV. DEEP: DEEP, DISCO, PIANO. SWING: RIFF, CLARINET, SHOUT. DNB: LIQUID, JUNGLE, NEURO. LATIN: MONTUNO, SAMBA, BOLERO. AFRO: KORA, HIGHLIFE, AFROBEAT. ORIENT: MAQAM, TAKSIM, DABKE. SONG: VERSE, CHORUS, FOLK. ARPEGGIO: UPDOWN, BROKEN, THREES. AMBIENT: DRIFT, BELLS, CHORALE. HRDTECHN: STOMP, RAVE, SIREN. PSYCHILL: FLOAT, DESERT, DUB. TRIBE: ROUND, CLIMB, DRUMMY. HARDTEK: BOUNCE, SIREN, CHOP. HARDCORE: STAB, ANTHEM, RATTLE. FOREST: TWITCH, CREEP, CALL. MENTAL: WALK, ASK, SPIN. ACIDCORE: HAMMER, SLIDER, OCTAVE. LO-FI: BOOMBAP, JAZZY, SOUL. DOWNTMPO: CHILL, TRIPHOP, CINEMA. TECHNO: HYPNO, DUB, STAB. TEKNO: ROUND, BOUNCE, LEAP. ACID: 303, SQUELCH, JUMP. The psy rolls each have their own figures: PSY LEAD (ROLLING, GALLOP, SPARSE), GOA (RUN, TRIPLET, ACIDIC), FULL-ON (GALLOP, OFFBEAT, OCTAVE: never the figures of PSY LEAD), DARKPSY (STUTTER, CRAWL, TRIPLE), HI-TECH (TRIPLE in three against four, ZAP, SPIRAL).

**Drawn instrument** (JAZZ, FUNK, LO-FI, on a new CHANT): GEN also draws an instrument, the screen says `GEN JAZZ SAX`, `TRUMPET` or `VIBES`, and the phrase is written for it. Sax and trumpet breathe (a silence of at least half a beat every 2 bars for the sax, every bar and a half for the trumpet) and stay in their register; vibraphone: notes of one beat at most, with no ties. **CANOPÉE right against it**: the sound that plays the melody becomes that instrument (Winds for sax and trumpet, Mallet for the vibraphone), at the level of the sound it replaces; CANOPÉE shows `CHANT > SAX on S1`, its Undo returns to the previous sound; its GEN page, Keep on SOUND, keeps your sound. **ROSÉE** following CHANT (FOLLOW): voice V1 takes a close sound (breathy DRONES, or BIA in METAL for the vibraphone), `CHANT > SAX on V1`, except a voice in KEEP. Once per GEN, nothing moves while the phrase plays. POLLEN and SOURCE do not follow.

**Chromatic notes**: depending on the sub-genre, GEN writes semitone approaches (bebop, clarinet, jazzy), blue notes (blues, funk, swing, boom bap) and chromatic appoggiaturas (romantic, baroque), always resolved onto a note of the scale right after. None in the psy, techno and acid styles. Fit ALL brings them back into the chord (that is its job); Fit OFF and STRONG leave them (the pull of beats 1 and 3 does not touch a chromatic note).

**Holding Shift + New**: the screen says `GEN: r1/3/4/5=style r2=kind E8=LIB`. A pad of rows 1, 3, 4 or 5 (pads 1-2) = GEN in that style (the map in the table above); row 2 = a MUTATE of that kind; encoder 8 = FREEDOM. ◄ ► still shift the styles by one row (by 8), but you no longer need them.

**Density** (+ STYLE page, encoder 2): you hear it **at once** on the phrase that is playing, without rewriting anything. At 50 % (neutral point, fixed), the phrase plays as written. Below, the weak notes (off the strong beats, soft) go silent first; at 0 % the strongest quarter is left. Above, repeats and passing notes fill the gaps, strong places first; at 100 %, every step plays. At the **GEN**, it also sets how many notes the phrase gets; from 75 %, the 8th-note styles (AMBIENT, PSYCHILL, JAZZ, CLASSIC) write in 16th notes. A phrase generated at 20 % and left at 20 % is therefore thinned twice. An older patch whose Density was not at 50 % keeps the old behaviour (Density for the next GEN only) until you turn it.

**GEN writes in the format of Length and Divisn**: turn them, then GEN. The riff styles loop with a turnaround in the 4th bar. The strong beats follow the division (1/8, 1/8T, 1/32).

**The time signature of the rack**: GEN, RHYTHM and CONTINUE count in beats of Core's time signature; no note is placed between two triplet 8th notes. The four sections of a phrase last whole beats: in 3/4 (and 5/4, 7/8) the phrase is 4 bars long, in 6/8 two. **3/4**: the cadence falls on the 1 of the last bar. **6/8, 12/8**: the beat is a dotted quarter; the triplet or quarter-note styles and the rolls (psy, acid, techno, funk) write in 8th notes, three per beat, never in 16th notes; swing is not added (a 6/8 already swings); the cadence goes on the 2nd dotted beat (6/8) or the 3rd beat (12/8). The metronome and the strength of the beats follow the time signature.

**Browse**: up to 20 pages, one phrase per style (including MENTAL and ACIDCORE); `? DICE` at the end of the page. **User** = the current phrase (Density is not kept with it: its neutral point stays 50 %).

**Its own gestures**

| Gesture                                           | Effect                                                       |
| ------------------------------------------------- | ------------------------------------------------------------ |
| New (empty phrase)                                | GEN                                                          |
| Hold Shift + New + row 2                          | MUTATE: ALL, NOTES, RHYTHM, ACCENTS, FILL, OCTAVES, ORNAMENT |
| Record (Play running)                             | Records; the 1st note makes the start; overdub afterwards    |
| Hold Record + scene                               | Records into that scene                                      |
| Quantize / hold Quantize + scene                  | Tightens the phrase to the grid / grid of the Quantize       |
| Double                                            | Doubles the phrase                                           |
| Hold step + a later step / + Shift + another step | Tie / range that the bottom button row transforms alone      |
| Accent + held step                                | Accent of the step                                           |
| Duplicate + Clip                                  | Copies the steps to another machine                          |
| Hold Shift + Accent                               | FILL heard, never written                                    |

## Answers on dense phrases, sliding locks, frozen dice

- **ANSWER on 22 styles out of 22**: on a dense phrase (no silence long enough), the answer plays on the last beat of every other bar, on top of the melody, at 85 % velocity, with Chance. ECHO takes the note from one bar earlier. Phrases with silences answer in those silences. An older patch therefore answers at least on dense phrases; for the others, `Silence` 1/2 BEAT.
- **SLIDE**: hold step + encoder 8 = off / ON / LOCK / ON+LOCK; **LOCK = the locks of the step slide to those of the next step** (or to the value of the setting), stepped settings do not slide. The slide stops at the end of the note.
- **Conditions**: FILL, !FILL, PRE, !PRE come after the others.
- **Hold Fixed Length + New = freeze the dice**: what the conditions and probabilities decided on the last pass is written into the steps (`BAKE: N steps written`; `BAKE: play it a pass first`; `BAKE: no dice on this pass`). One Undo entry.
- Duplicate + scene + another scene: CHANT copies only the map.

## Conditions on locks

- **One condition per lock**: held note + **Fixed Length** + encoder of a locked setting = the condition of that lock (the COND list, the same pass counter; "-" = always). Fixed Length + VEL / RATCH (attribute encoders) turns the velocity / ratchet of the note into a conditional lock (the note goes back to its default; going back to "-" returns it). Line 4: the condition under the encoder ("1:2", "x4 2:2"); the pad of the note blinks. BAKE (Fixed Length + New) freezes the dice of the locks. A setting with no lock: "no lock (turn first)". The ratchet decided at the first hit holds for the whole note.

## Test run

You need: CHANT placed to the left of a CANOPÉE with a sound. Play running.

1. **Empty state.** _Expected:_ `EMPTY  New=GEN`, no sound.
2. **Generate.** Shift + New. _Expected:_ a phrase on the bar, played by CANOPÉE.
3. **Style.** Pad 2 (PSY LEAD), pad 5 (AMBIENT). _Expected:_ tight 16th notes; long tied notes.
4. **Vary.** New ×3, Delete + New. _Expected:_ same rhythm, other notes; then the original.
5. **Vary by kind.** Row 2, pad 3 (RHYTHM). _Expected:_ a new rhythm in the 2nd half.
6. **Transform.** RETRO, INVERT, THIN, FILL; Undo after each.
7. **ENERGY.** Strip down, then up. _Expected:_ only the strong beats, then everything comes back.
8. **Play by hand.** Amber and yellow pads; Shift + pad; press hard; Shift + strip.
9. **Record.** Scene 2 empty, Record, 2 bars, Record; Quantize; Double.
10. **Steps.** Clip, VEL, PROB 50 %, RATCH, SLIDE; Delete + step.
11. **Lock.** Hold step + SOURCE enc. 1 to +1. _Expected:_ that note jumps an octave.
12. **Counter-melody.** SOURCE 2/3 Ctr Mode `3RD DN`, Ctr Out ON. _Expected:_ thirds below.
13. **Stick to the chords.** Fit ALL. _Expected:_ fewer clashes.
14. **The synth from CHANT.** FILTER: Cutoff and Reso of CANOPÉE.
15. **Continue.** + STYLE row 8 pad 1. _Expected:_ `CONTINUE: KEEP, AGAIN or UNDO`, then `PROPOSAL: keep?` as long as it plays.
16. **Scenes.** Three phrases, alternate, chain; MORPH 4.
17. **Browse.** PSY LEAD page, 1st button. _Expected:_ `PSYLEAD1`.
18. **Derived bass.** RACINE on the other side. _Expected:_ the root two octaves below; LINE = a bass that follows.
19. **Modulation.** Hold MOD + Cutoff. _Expected:_ oscillates at VibRate.
20. **CAPTURE.** One bar of silence, play, Shift + Record. _Expected:_ the phrase loops.
21. **Play direction.** Double + button 2, then 3.
22. **"?" chain.** Hold 1 + Shift + 2. _Expected:_ 2 or 3 at random.
23. **Empty scene in two presses.** During a phrase, an empty scene. _Expected:_ `empty, press again to go`; Shift + empty scene asks for it too.
24. **Other styles.** + STYLE, row 3 pad 2 (ACID), Shift + New. _Expected:_ slides and octave jumps.
25. **CHANT plays SPORE.** _Expected:_ `plays SPORE`, SPORE screams the phrase.
26. **Riffs.** TRIBE, HARDCORE. _Expected:_ two different riffs.
27. **ANSWER on a new CHANT.** New CHANT, GEN ACID, Ctr Mode ANSWER. _Expected:_ 3-4 notes answer in every breath (too chatty?).
28. **ANSWER of an older patch.** Open an older patch, Ctr Mode ANSWER: nothing; SOURCE 3/3 `Silence` 1/2 BEAT. _Expected:_ the answers arrive.
29. **TONIC.** Answer TONIC while CANOPÉE changes chord. _Expected:_ the answer goes down to the new root.
30. **Chance.** Chance 40 %. _Expected:_ rare, changing answers.
31. **GEN in the format.** SEQ 1/3 Length 32, Divisn 1/8, Shift + New. _Expected:_ a 32-step phrase in 8th notes, accents on the beats.
32. **MENTAL.** + STYLE row 4 pad 5 (MENTAL), at 190 bpm, on a SPORE. _Expected:_ an acid phrase that walks and answers itself.
33. **Chord kept.** CANOPÉE in FOREST, stop it. _Expected:_ CHANT stays on the last chord heard.
34. **Bass to a replica.** Place a Taurus against it, `Bass` ROOT, no RACINE. _Expected:_ the Taurus plays the bass, nothing doubles.
35. **ANSWER on a dense phrase.** GEN HI-TECH, Ctr Mode ANSWER, Silence 1 BEAT. _Expected:_ a note answers at the end of bars 2 and 4, on top of the melody; does it get in the way?
36. **SLIDE LOCK.** Note 1 Cutoff lock low, note 2 high; hold note 1 + encoder 8 LOCK. _Expected:_ the filter slides up to note 2, cut on release; a problem in staccato?
37. **Freeze the dice.** Notes at PROB 50 %, one pass, hold Fixed Length + New. _Expected:_ `BAKE: N steps written`.
38. **JAZZ instrument.** New CHANT against CANOPÉE, + STYLE row 5 pad 1 (JAZZ), Shift + New. _Expected:_ `GEN JAZZ … SAX` (or TRUMPET, VIBES); CANOPÉE says `CHANT > SAX on S1` and plays a sax; breaths in the phrase.
39. **Density live.** + STYLE encoder 2 from 50 to 10 %, then 90 %. _Expected:_ the phrase thins out, then fills up, without being rewritten; at 50 % it comes back as it was.
40. **SWING.** + STYLE row 8 pad 3, Shift + New. _Expected:_ short brass riffs in swung 8th notes.
41. **The hook comes back.** + STYLE, SONG, Shift + New five times. _Expected:_ a start you recognise when it comes back, a rise in the middle, an ending.
42. **GEN page.** + STYLE 3/5, Hook at `short`, Repeat at `same`, Shift + New; then Motion at `leaps`. _Expected:_ nothing moves while turning, the next GEN is more repetitive, then more jumpy.
43. **KEEP HOOK.** A GEN you like, + STYLE 4/5, HOOK on KEEP, Shift + New three times. _Expected:_ the first quarter does not move, the rest changes and picks it up.
44. **History.** + STYLE 4/5, encoder 8 to the left. _Expected:_ `5/8 GEN SONG FOLK`, the previous phrase on the bar.
45. **With CANOPÉE.** Four chords going round, two passes, then GEN on CHANT. _Expected:_ the hook moves with the chords.
46. **FLOW.** + STYLE 5/5, Flow ON, Lock 0, then 50, then 100 %. _Expected:_ never the same twice, then a loop that shifts little by little, then the same one on every pass; OFF gives the phrase back.
47. **FLOW modulated.** Lock 100 %, hold MOD + encoder 6 (Bias) with a slow LFO. _Expected:_ the loop goes up and down without waiting for its start.
48. **Keep.** A FLOW passage you like, Shift + Record, Flow OFF. _Expected:_ `FLOW KEPT in A1: 32 steps`, the phrase plays it again; Undo gives back the old one.

## Pitfalls

- Two synths against it both play the melody: `Synth <` / `Synth >` cut one of them.
- A neighbouring RACINE receives the bass, not the melody, as long as `Bass` is not OFF.
- Pressing the scene that is playing does not stop it (the "nothing" slot of Session does).
- An empty scene asks for a 2nd press within 2 s while a phrase is playing, with or without Shift.
- RETRO turns the phrase around once; REVERSE (Double + button 2) only changes the play direction.
- Energy does not come back with Undo.
- Hold Select + Record 1 s = `BOUNCE: none on CHANT` (it does not arm Record); Fixed Length + New freezes the dice.
