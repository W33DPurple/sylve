# CANOPÉE — chords and pads

**What it is.** 83 instruments in the `Engine` list, played by 41 polyphonic engines, one or two sounds at a time (SOUND 1, SOUND 2: sound 1, sound 2), as chords, on the keyboard, as an arpeggio or in a sequence of up to 128 steps. It publishes its chords (CHANT, RACINE, SPORE, BRUME follow them). **By genre**: psychill and ambient pad sounds, tekno and hard stabs, full-on chords. POLLEN and SOURCE are the same module with another engine in the foreground.

**Choosing the instrument** (SOURCE, encoder 3 `Engine`): **turn = the next instrument**, **Shift + turn = the next family**. Each instrument goes by its own name, in the family of its sound:

- **ANALOG**: Juno-106, Prophet5, Jupiter8, Polysix, PS-3100, MonoPoly, Poly SEM, CS-80, CROSS PW, MEMORY, VOX HUM, TRIDENT
- **VIRTUAL**: Virus B, JP-8000, NordLd 2, Hoover, GRUNGE
- **FM PD**: DX7, CZ-101, TX81Z, FORMANT, HYBRID, FM DAC
- **WAVES**: PPG Wave, Vector, Additive, Terrain, Onde, Grains, Scanned, LINEAR, WAVE SEQ, PARTIALS
- **CHIPS**: Chiptune, TRACKER, RASP, BUZZER, WAVE RAM, 1 BIT, GENDY, CHAIN
- **KEYS**: Tine EP, Wurli EP, Organ, Piano, Farfisa, Mallet, NOVA, ONDIO, HOUSE
- **TOYS**: VAL TONE, ADD 8BIT, STYLO, OPTI, OMNI
- **STRINGS**: Solina, Bowed, Pluck, BANJO, ENSEMBLE
- **WINDS**: Winds, Drones, DUDUK, SHAKU, BANSURI, NEY, ZURNA
- **WORLD**: SITAR, OUD, KOTO, ERHU, KORA, GUZHENG, PIPA, SHAMISEN, SANTUR, BOUZOUKI, MANDOLIN, SAZ
- **VOICES**: Choir, VP-330, Speak, Harmo

It loads when you let go, with a first sound you can hear; one press of **Undo** brings the old one back, settings included. The mouse has the same list: **Engine**, in the tab SOURCE, page SOUND. `Model` stays on the engine's page: turning it also changes the name shown. Each instrument comes in at the level of the others, its held notes too.

**A setting that does nothing says so.** Turn an encoder whose setting has no effect on the sound you have (an LFO rate while its depth is at 0, Decay while Sustain is at the top, a setting this instrument does not have): the screen gives the reason, `Decay: no effect, …`, `Vib Rate: no effect, …`.

**The 41 engines**, one by one: Juno-106, Prophet5, Jupiter8, PPG Wave, DX7, Polysix, Solina, Virus B, JP-8000, CZ-101, PS-3100, MonoPoly, NordLd 2; Tine EP, Wurli EP, Organ, Choir; Chiptune, Hoover, Bowed, Winds, Piano, Pluck, Mallet, Drones; Vector, Additive, Poly SEM, CS-80; Grains, VP-330, Speak, Harmo (those of POLLEN and SOURCE); Terrain; Onde (wavetables, modulation matrix); TX81Z (four-operator FM, eight waves); Farfisa (transistor organ: one drawbar per register; `Booster` replaces them, `Knee` or pressure opens it, `Sour` detunes the twelve oscillators); Rarities (ten instruments through `Model`, the last four further down, and the page follows them: FORMANT, voices and vowels in the FS1R's FM; CROSS PW, the Synthex's crossed pulse widths and four-mode filter; NOVA, the tube Novachord; ONDIO, Ondioline and Clavioline; VAL TONE, VL-1; ADD 8BIT, the SK-1's drawbars; `Motion` animates the timbre of each, pressure opens the filter and the vibrato); Scanned (a string of masses and springs moves slowly and its shape is read as a wave: `Hammer` and `Place` its shape, `Tension` its speed, `Stir` or pressure stirs it, `Hit` the velocity); Eighties (seven instruments through `Model`, the last two further down, and the page follows them: LINEAR, D-50, a struck attack in front of a synth body, `Ring` for metal; HOUSE, the M1's organ and piano, `Org>Pno`, `Lo-Fi`; HYBRID, SY99, a sampled sound that modulates an FM, `Depth`; MEMORY, Memorymoog, `V>`: the third oscillator modulates its own voice; WAVE SEQ, Wavestation, a chain of waves at the tempo, `Seq` picks it, `Rate`, `X-Fade`); Digital (eight chips and programs through `Model`, and the page follows them: FM DAC, the Mega Drive's YM2612, `DAC` its converter that crackles as the note dies; TRACKER, the Amiga's Paula, 8-bit samples read without smoothing, `Start`, `Loop`, `Arp` and `Retrig` at the tempo; RASP, Atari's POKEY, shift registers as a wave, `HiPass`; BUZZER, the YM2149's envelope played as a wave, `Sync`; WAVE RAM, 32 values rewritten while they play, `Morph`, `Write`; 1 BIT, the ZX Spectrum's speaker, `Width`; GENDY, Xenakis's stochastic synthesis, `Lock` at 0 lets the pitch wander; CHAIN, the folded wave of Kurzweil's VAST, `Algo`, `Drive`; `Motion` and `Env>Tone` push the main setting of each). `Engine` loads when you let go.

**Played instruments** (inside the engines; Browse has them ready to play):

- **Bowed**, `Body`: GLASS (rubbed glasses), SAW (musical saw), WATERPH (waterphone), DAXO (daxophone, `Position` moves its mouth), INTONA (Russolo's noise machine: `Speed` = the crank, `Rosin` = the notches). `Style` PIZZ taps them.
- **Drones**, `Model`: HARMNICA (harmonica: past a third of the pressure, the held note goes down, two semitones at most; `Mouth` + `Motion` = the hands), ST ORGAN (street organ, `Pump` = the unsteady wind).
- **Pluck**, `Instrum`: DULCIMER and CIMBALOM; note held and pressed = a roll of the hammers (`Bend` at 0 = off).
- **Mallet**, `Instrum`: LOG (log drum): `Hardness` = the pitch drop, `Buzz` = the saturation.
- **Wurli EP**, `Type`: WURLI, PIANET, GUITARET.
- **Choir**, `Type`: TALKBOX (pressure opens the mouth), CHOPS (one syllable per note, picked by `Vowel`; `Motion` moves on to the next ones and chops, `MotRate` = the speed).

**Keyboards and strings of the world** (each has its own name in `Engine`):

- **VOX HUM** (Polymoog, the Vox Humana sound): two layers that each vibrate on their own (`Waver`), then three resonances shared by all the notes (`Low`, `Mid`, `High`, `Shift` moves them).
- **ENSEMBLE**: the string machines other than the Solina. `Type` OMNI (three free lines), LOGAN (nasal, hollow), RS (four lines, wide and bright); `Cello`, `Viola`, `Violin` = the registers.
- **TRIDENT**: brass with a single filter for the whole chord. `Trigger` SINGLE = an added note does not restart the attack, MULTI = it does; `Flange` is its own.
- **STYLO** (Stylophone): `Slide` crosses the plates one by one from the previous note, `Scratch` = the contact of the stylus, `Wah`.
- **OPTI** (Optigan): a worn optical disc, with no attack. Everything comes back at each turn (`Turn`); `Leak` = the neighbouring notes leaking in, `Dust`, `Wow`, `Splice` = the join.
- **OMNI** (Omnichord): hold a chord on the pads, a finger strums the plate and its notes sound from low to high over four octaves. `Finger` = its speed, `Sweep` AGAIN = it starts over. `Chord` MAJ, MIN, 7TH: one key = the chord.
- **ERHU**: the skin and the wide vibrato; `ACCENT` = the note approached from below.
- **NEY** (breath, head vibrato) and **ZURNA** (loud reed; `ORNAMENT` = the trill).
- **KORA, GUZHENG, PIPA, SHAMISEN, SANTUR, BOUZOUKI, MANDOLIN, SAZ**: `Ornament` is the gesture of each one (buzzing plate, pressed note, roll, plectrum on the skin). Note held and **pressed** = roll or tremolo on PIPA, SANTUR, BOUZOUKI, MANDOLIN.

**COMBINE**: 1 SOUND (SOUND 2 ready, silent), ENSEMBLE (both on every note), MORPH (the strip glides from 1 to 2), SPLIT (SOUND 2 below the split point), VELSPLIT (SOUND 2 on the soft notes).

**At the start**: empty and silent (`EMPTY Brws=SOUND`). Shift + New, Browse, or SOURCE encoder 3 `Engine`.

## On its page

- **Four views**: CHORDS (one square a step), LINE (the notes at their pitch), MELODY and DUO (two sequences, one over the other).
- **A click writes the last chord**, another erases it. Drag it sideways: it lasts longer. The wheel = the next chord; right click = this step only. In LINE, a click on an empty place writes the whole chord with its bass at that pitch, and a click on one of its notes takes that note away.
- **To choose the chord**: WRITE, then the seven chord buttons, with the lists for the richness, the inversion and the spread. The buttons at the left (CHORD, TYPE, INVERT, SPREAD, VELOCITY…) choose what a drag changes.
- **The eight big knobs**: Cutoff, Resonance, Filter Envelope, Attack, Release, one setting of the engine, Chorus Amount, Reverb Amount.
- **The tabs**: SOURCE (the engine, its own page, MORE OF IT, the two sounds), FILTER, AMP, FX (echo, reverb, inserts, sends, duck), MOD, SEQ (GEN, the arpeggio, the scenes), SETUP.
- **SETUP, page SOUND**: copy or exchange the two sounds, load a WAV, write the words of SPEAK.
- Click the name of sound 1 or 2. In **AMP > ENVELOPE**, set **Follows** to ENVELOPE where available. ONDE also offers LP 24 in its own filter lists.
- In **AMP > ENVELOPE**, Attack, Decay, Sustain and Release shape the volume. Lengthen Release to let notes ring. In **FILTER > SECOND FILTER, ANY MODEL**, choose OFF or one of 26 models. Try CLEAN 24, lower Cutoff and raise Amount under **SECOND FILTER ENVELOPE**. Its Attack, Decay, Sustain and Release open the filter independently of note length.
- In **AMP > DRIVE + FOLD**, set Type and Place for each effect. PRE comes before the filter, POST after it. Raise Drive, then Amount in FOLD. Velocity adds more fold on louder notes. **FX > INSERTS** has two effects. Set Family, Effect, Place and Mix for each.

## The buttons

**Note**: layout `Chords` (rows 5-8 = chords of the scale by degree: triads, open, sevenths, ninths; rows 1-4 = keyboard), `Keys`, `1Finger`. Bottom button row: 1 LATCH, 2 LAYOUT, 3 VOICING, 4 FLAVOUR, 5 V.LEAD, 6 ARP, 7 SEQ (starts / stops on the bar, blinks while waiting; again = cancelled), 8 FILL. Encoders: Cutoff, Reso, Env Amt, Attack, Decay, Sustain, Release, LFO Rate of the edited sound (on Terrain too: Orbit, Size… are on `+TERR`). Strip: MORPH, opening (1 SOUND) or balance; Shift + strip = the engine's gesture (bend; Vector: the point; CS-80: the ribbon; Terrain: the centre). In / Out = SOUND 1 / SOUND 2; Shift + In / Out = copy. **Shift + Delete = ALL OFF**.

**Record writes the sequence**, in Note as in Clip: with the clock running, **Record**, play the pads, **Record** again. The notes go into the steps of the edited line, on the nearest step, with MICRO, velocity, length (the step's gate, TIE for a held note); a chord falls on a single step. Empty line = a take of 1, 2 or 4 bars (Fixed Length + Record: free length); full line = added on top. The sequence starts playing by itself. To touch it up: Clip, then hold a step + encoders, as for a step written by hand. **Undo** brings back the line from before the take. With the sound in VOICES MONO or LEGATO: a note played while the previous one is held writes a **slide** on the step of the held note (like a 303); detached playing or POLY: no slide. In CH+MEL, with MELODY edited, a chord in the take goes to the CHORDS line; more than 6 notes on a step: the screen says how many are lost. **Shift + Record** in Note = CAPTURE (the free loop of what has just been played). Clock stopped, in Clip: step-by-step entry.

**Clip**: rows 8-5 = 32 steps per page, **4 pages = 128 steps**; rows 1-4 = keyboard (the "pen", note or chord); encoders with no step held = notes of the row (Shift = octave); ◄ ► = page, or SOUND 1's sequence / SOUND 1's melody (S1 Line CH+MEL) / SOUND 2's line; Record while stopped = step-by-step entry. Here Record, Double, Quantize are CANOPÉE's.

**Track**: columns 1-2 = SOUND 1 / SOUND 2 (mute, solo, level); 3-6 = their sends; column 8 row 1 = sequence on / off. Encoders: Level S1, Level S2, Balance, Pan S1, Pan S2, Oct S1, Oct S2, Fine S2; **Shift = the 2nd set** (reverb, echo, chorus of each sound).

**Device**

| Tab / page                     | Encoders 1 to 8                                                                                                        |
| ------------------------------ | ---------------------------------------------------------------------------------------------------------------------- |
| SOURCE                         | Combine, Son, Engine, Sound, On, Octave, Semi, Detune                                                                  |
| FILTER / AMP  | Cutoff, Reso, Env Amt / Attack, Decay, Sustain, Release, Level, InsDose, Pan, Fine                                     |
| AMP 2/n and next | The engine's envelopes, one a page: AMP ENV, FILTER ENV, PITCH ENV, MOD ENV (CZ-101: `Env` chooses which of the six; DX7: `Op` chooses the operator) |
| FILTER, last page LAYER FILTER | Model (OFF, then 26 from LADDER to SYNTHI), Cutoff, Reso, KeyTrk, Env                                         |
| FX 1/6                         | Chorus, ChoMode, `Own Echo`, EchoTim, Feedback, `Own Rvb`, Decay, Duck                                                 |
| FX 2/6, 3/6                    | INSERT, INSERT 2                                                                                                       |
| FX 4/6 OWN ECHO+RVB            | Ec HiCut, EcLoCut, Ec Ping, —, Rv Pre, Rv Damp                                                                         |
| FX 5/6 SENDS A-D               | `REVERB`, `ECHO`, `GRAINS`, `SHIMMER` of the edited sound                                                              |
| FX 6/6 REVERB/ECHO/DUCK        | `REVERB`, `ECHO`, DuckSrc, `Depth`, Attack, Hold, `Release`, Curve                                                     |
| MOD (3 pages)                  | LFO Rate, wheel, Press >, ModRate, ModShape, ModSync; CV IN; CV OUT                                                    |
| SEQ 1                  | Length, Step, Gate, Play (`on>bar`), Lines (1 LINE / +BASS / +ARP / +MELO), S2 Len, S1 Line (CHORDS / MELODY / CH+MEL) |
| SEQ 2 GEN                      | Style, Density, Snd Src, Keep, Natives, Engines, Target, Mutate (`ALL 29`)                                             |
| SEQ 3 ARP                      | Arp, Mode, Rate, Gate, Octaves, Latch, Arp<Lnk (Shift = the 8-step pattern), Strum                                     |
| SEQ 4 CLIP, 5 STEP, 6 CHAIN    | LINE, LEN, REST, TIE, OCT; the held step; Next, Times                                                                  |
| MACHINE 1/3                    | Combine, Split, VelSplit, Balance, SonMorph, MORPH, RATE, Level                                                        |
| MACHINE 2/3                    | AutoStor, Latch, Layout, Voicing, Flavour, V.Lead, RackNrg, Energy                                                     |
| + (`+JUNO`, `+DX7`…)           | All the engine's pages (beyond 8 pages: press Device again)                                                            |

**Engines worth knowing.** **CS-80**: two channels per voice, pages LAYERS+, II ENV, RING+TREM, SUB OSC; a 9th note waits for a free voice. **Vector**: MOTION turns the cross. **Additive**: SPEC ENV. **Poly SEM**: MODE LP > NOTCH > HP, BP. **Terrain**: Orbit (ELLIPSE, LISSAJOU, CHAOS), Size, Terrain (SINES … HYPER), Rotate, Warp, Fold. **Winds**: DUDUK, SHAKU (strip down = the meri), BANSURI; **Drones**: HURDY (the buzzing bridge, the "dog"); **Mallet**: MBIRA. Pressure per note (CS-80, Vector, Poly SEM, Terrain, Duduk…) needs Core's Poly aftertouch option.

**31 styles** (4 pages of 8; row 3 shows the next page): 1 PSYCHILL, FOREST, DUB, AMBIENT, TRANCE, GOA, DOWNTMPO, PROG; 2 TRIBE, TEKNO, HARDTEK, HRDTECHN, HARDCORE, FULL-ON, DARKPSY, HI-TECH; 3 MENTAL, ACIDCORE, TECHNO, FREE, HOUSE, FUNK, DISCO, JAZZ; 4 SWING, LOFI, CLASSIC, WORLD, AFRO, DNB, BREAKS. The hard styles put a CLIP in a free insert; on pad sounds from mono engines GEN adds a chorus (FX 1/6 shows it: turn it and the next GEN leaves it alone). Vector, Additive, Poly SEM, CS-80 invent a new sound for the role of the style. **A style does not guarantee an engine**: AMBIENT can draw almost anything (9 times out of 10 something other than strings).

**GEN for chords.** A line GEN writes for the first time is at least 2 bars long, 4 in the slow styles (DUB, AMBIENT, PSYCHILL, DOWNTMPO); **the length you set by hand is kept**. GEN never gives you one of the four rhythms it just gave. **WORLD** draws an instrument of the world three times in four (WORLD family, NEY, BANSURI, DUDUK, ZURNA, Drones), **AFRO** the kora, the mbira and the wood bars first. Each style draws from 12 to 17 progressions (2, 4 or 8 chords, a line of 32 to 128 steps) and 8 rhythm figures (held, syncopated, stabs, arpeggiated chords): two GENs of the same style have little in common, and a line already written does not move. JAZZ: tritone substitutes, cascading fifths, turnaround, blues; CLASSIC: cadences, Pachelbel, sequence of fifths, Andalusian cadence, chorale, Alberti bass. **JAZZ, HOUSE, FUNK, CLASSIC draw a subgenre** (BEBOP, BALLAD, BOSSA, MODAL, BLUES; DEEP, CHICAGO, GARAGE; JB, SOUL, JAZZFUNK; BAROQUE, ROMANTIC, MINIMAL) and take chords, figures, bass and melody from that one subgenre; the screen says so: `GEN JAZZ BOSSA > chords`. **Chords too wide for the engine** (MonoPoly 4 voices, Prophet-5 5, Juno 6…): GEN and MUTATE reduce the chord themselves (they drop the fifth, then the root, and keep the third, the 7th and the top extension). A LOWER line in **+BASS** draws one of the style's 8 basses (held root, octaves, fifth, walk to the next chord, pedal, offbeat); **MELODY** (S1 Line, or +MELO) writes real phrases, 6 per style, that end settled on a note of the chord; **+ARP** draws an arpeggio with rests, ratchets and a direction. With `Target` **NOTES**, Shift + New never touches the sound, even in another style; for a new sound along with the style: `Target` ALL. A drawn sound stays: it is not drawn again 2 s later; if it is still a little low, the screen says `GEN: -3 LU (crests)`.

**Arpeggio pattern** (SEQ 3 ARP, Shift + encoder 7): 8 steps (`x` a note, `.` a rest, `2` / `3` a ratchet). Seven shapes, then "dice": drawn at random, and drawn again at each GEN. Without Shift, encoder 7 is still Arp<Lnk.

**Layer filter** (FILTER, last page LAYER FILTER): a modelled filter after the sum of the engine's voices, before the insert (paraphonic, not one per voice). Model OFF = nothing in the path; the 26 models crossfade in 15 ms (`S1 FILTER: LADDER`). KeyTrk follows the layer's last note; Env = the layer's level opens or closes the filter. It works with every engine; on an engine with no filter (DX7, CZ-101, Solina), when Model is not OFF, Cutoff and Reso on the common page (and a MOD placed on them) move this filter. Kept in the sound, lockable; GEN can also set its envelope.

**Onde.** ANALOG table: the Pos display gives the shape (SINE, TRI, SAW, SQUARE, PULSE, `SIN>TRI` in between) and the encoder stops on each pure shape. A new sound starts from a pure saw. Page **FILT DRIVE** (the last one of the FILTER tab): encoder 1 DrvTyp1, 2 DrvTyp2 (SOFT>F, F>SOFT, HARD>F, F>HARD, RECT, DIGI, SHAPE, FUZZ, FOLD, TUBE, STACK; `>F` before the filter, `F>` after); Drive goes back to being a percentage, Shift + Drive the fine setting. **SEND from ATELIER** (to SOUND 1 or SOUND 2; with ALL, the one edited): the sound lands on that sound, which switches to Onde; `ONDE: LEAD PSY from ATELIER`; Undo brings the previous sound back. A USER or DRAWN table from ATELIER goes with it (one table per machine, kept in the patch).

**With CHANT alongside.** When CHANT's GEN draws an instrument (JAZZ, FUNK, LO-FI), the CANOPÉE sound that plays its melody becomes a tenor sax or a trumpet (Winds) or a vibraphone (Mallet), at the level of the sound it replaces: `CHANT > SAX on S1`; Undo goes back to the previous sound. Only on CHANT's GEN, once. SEQ 2 GEN, Keep on SOUND keeps your sound.

**Chords.** CANOPÉE publishes the real root of the chord (not the lowest note); the bII is right in minor. **Changing the scene's key transposes the lines**; recalling a scene brings it into the current key.

**The time signature of the rack**: GEN, MUTATE, the +BASS / +ARP / +MELO lines and LOWER write in Core's time signature (a bar of 12 steps in 3/4 and 6/8, 24 in 12/8; half as many for the slow styles in 8th notes). The line is drawn in 4/4 then placed by role: a chord held over the bar holds over the bar; a change on beat 3 of a 4/4 bar falls on the 3rd beat of a waltz; an arpeggio rolls in triplet 8th notes in 6/8 and 12/8. The chords change at the bar line. An emptied sequence is one bar long. An existing sequence keeps its length (16 steps against 3/4 = polymeter); when the time signature changes while playing, it starts again from step 1 on that bar line. At a RATE other than NORMAL, CANOPÉE realigns itself on the bar line. In 4/4, nothing changes.

**Browse**: rows 8-7 = 10 categories (PAD, STRINGS, LEAD, BASS, KEYS, PLUCK, BELL, BRASS, TEXTURE, FX); rows 6-5 = the machines; encoder 2 = category, 3 = machine, 8 = genre; rows 1-4 = listen; `? DICE` at the head of each page. Loading sets GEN's `Style` (except BASS and FX). Shift while loading = `WITH ALL`. Speak, VP-330, CS-80, Additive and the DX7 / PS-3100 basses come in at the level of the others.

**Its own gestures**: hold Shift + New + row 2 = MUTATE ALL, CHORDS, RHYTHM, FILL, VOICING; finger on Split (MACHINE 1 enc. 2) + a key = split point; hold a step + keys = the chord in the step; Accent + held step = accent on the step; hold Repeat = roll of the notes (Repeat + scene = rate).

## Slides, conditions, frozen dice, MENTAL and ACIDCORE

- **SLIDE**: hold a step + encoder 8 = off / ON / LOCK / ON+LOCK; **LOCK = the step's locks glide to those of the next step** (or to the value of the setting); stepped settings do not glide.
- **Conditions**: FILL, !FILL, PRE, !PRE come after the 38 others.
- **Hold Fixed Length + New = freeze the dice**: what the conditions and probabilities decided on the last pass is written into the steps (`BAKE: N steps written`; `BAKE: play it a pass first`; `BAKE: no dice on this pass`). One Undo entry.
- **MENTAL and ACIDCORE**: page 3 of the styles (►►), pads 1-2. MENTAL = a tight minor stab on the 3/16, bII and bVII; ACIDCORE = one chord per half bar struck on every 8th note. Engines POLYSIX, JP-8000, VIRUS, HOOVER, CLIP, no chorus. This also holds for POLLEN and SOURCE.
- Duplicate + scene + another scene: CANOPÉE copies only the map.

## A condition per lock

- **One condition per lock**: hold a step + **Fixed Length** + the encoder of a locked setting = the condition of that lock (the COND list, the same pass counter; "-" = always). Fixed Length + VEL / RATCH (attribute encoders) turns the step's velocity / ratchet into a lock with a condition (the step goes back to its default; returning to "-" gives it back). Line 4: the condition under the encoder ("1:2", "x4 2:2"); the pad blinks. BAKE (Fixed Length + New) freezes the dice of the locks. A setting with no lock: "no lock (turn first)". The conditions are saved separately ("lockCond").

## Test run

You need: Play running. FORÊT with a kick for step 14.

1. **Empty state.** _Expected:_ `EMPTY Brws=SOUND`, silent pads.
2. **Generate.** Shift + New. _Expected:_ `GEN … > chords + S1 sound`, a chord progression with a drawn sound.
3. **Styles.** Pads TRANCE (5), AMBIENT (4). _Expected:_ TRANCE = a lead; AMBIENT = a pad sound, not necessarily strings.
4. **Vary.** New ×n, Delete + New. _Expected:_ variations on the bar, then the original.
5. **Keep the sound.** SEQ 2 Keep SOUND, Shift + New. _Expected:_ new chords, same sound; Keep CHORDS: the opposite.
6. **Sculpt.** Cutoff, Reso, Attack, Release.
7. **Play the chords.** SEQ stopped; rows 5, 7, 8; VOICING.
8. **Load a sound.** Browse PAD, `Forest Dawn`, push the strip up. _Expected:_ DX7 towards a glassy PPG.
9. **Two sounds.** Combine ENSEMBLE, Out, another Engine. _Expected:_ stacked, the strip sets the balance.
10. **Split.** SPLIT, finger on MACHINE 1 enc. 2 + a C. _Expected:_ SOUND 2 below.
11. **VELSPLIT.** _Expected:_ soft = SOUND 2, hard = SOUND 1.
12. **Arpeggio.** SEQ 3 Arp on, UpDown, 1/16, 2 oct, Latch. _Expected:_ the arpeggio carries on.
13. **Effects.** FX 1 `Own Echo` 40 %, 3/16, 55 %, `Own Rvb` 20 %. _Expected:_ a dotted 8th note echo.
14. **Pumping on the kick.** FX 6/6 DuckSrc KICK, `Depth` 70 %. _Expected:_ the pad sound dips on the kick.
15. **Insert.** FX 2/6 PHASE 90, MIX.
16. **Steps.** Clip, a chord then an empty step; PROB, RATCH; a Cutoff lock.
17. **Two lines.** SEQ 1 Lines +BASS. _Expected:_ SOUND 2 plays a bass from the chords.
    17b. **Chords + melody on SOUND 1.** SEQ 1/6 encoder 7 S1 Line = CH+MEL, Shift + New; Clip, ►. _Expected:_ a single sound plays the held chords and a staccato melody above them; ► shows "CLIP: S1's melody", Shift + New there redraws the melody alone, the chords stay.
18. **Engine pages.** `+JUNO`, Device. _Expected:_ the real settings.
19. **FILL.** Hold button 8. _Expected:_ doubled hits, faster arpeggio.
20. **Scenes.** Store three scenes, switch between them. _Expected:_ glides over MORPH.
21. **Modulation.** Hold MOD + Cutoff. _Expected:_ `~`, swings over one bar.
22. **ALL OFF.** Shift + Delete. _Expected:_ immediate silence.
23. **Play direction.** Hold Double + button 2, then 4. _Expected:_ backwards, then a drawn order.
24. **CAPTURE.** SEQ stopped, play, Shift + Record. _Expected:_ `CAPTURE: loop …`.
25. **PAGE DICE.** `+JUNO`, Duplicate + Shift + New. _Expected:_ a new timbre at the same level.
26. **Keybed as a layer** (a patch with a Keybed). _Expected:_ each note doubled by its samples.
27. **Hard styles.** ►, TEKNO, then HARDCORE. _Expected:_ a stab in 3/16; a CLIP in the insert.
28. **CS-80.** Press a pad (Poly aftertouch on). _Expected:_ that note brightens and vibrates; Shift + strip = ribbon.
29. **Vector.** Motion CIRCLE. _Expected:_ the timbre turns by itself.
30. **SEQ on the bar.** Button 7. _Expected:_ stops on the bar; again before that = cancelled.
31. **Sends C and D.** FX 5/6 `GRAINS` 50 %. _Expected:_ the sound goes off into the grains of bus C.
32. **Play that waits.** SEQ 1 `Play` one notch. _Expected:_ `off>bar`.
33. **Gate after a GEN.** `Gate` 30 → 100 %. _Expected:_ short, then held.
34. **Engines at the same level.** Change `Engine` on a chord. _Expected:_ the volume readjusts.
35. **Browse sets GEN.** Load a BELL. _Expected:_ `Style` moves to DOWNTMPO.
36. **CS-80, pressure.** Vangelis Pad, press a pad. _Expected:_ only that note moves (with Poly aftertouch).
37. **CS-80, more pages.** RING+TREM Ring 50 %, Tremolo CHORUS.
38. **Terrain.** Size, Rotate. _Expected:_ round to rich, a sweep.
39. **Shakuhachi.** Strip down. _Expected:_ the meri.
40. **Hurdy-gurdy.** Small jabs of pressure. _Expected:_ the "dog" goes "crrr".
41. **Virus, Forest Squelch.** 16th notes. _Expected:_ the band-pass jumps on every note.
42. **GOA.** Several GENs. _Expected:_ sometimes Terrain or a duduk.
43. **Scene key.** Hold a scene + Scales on Session, another root; launch the scene again. _Expected:_ the lines transposed by the shortest way, with no octave jump.
44. **ALL 29.** SEQ 2 GEN, encoder `Engines`. _Expected:_ `ALL 29`.
45. **GEN's chorus.** GEN PSYCHILL `Target` SOUND on a Prophet-5. _Expected:_ FX 1/6 shows a chorus in place.
46. **Conditions 1:5 to 8:8.** Hold a step + COND. _Expected:_ the list goes up to 8:8.
47. **Free loop.** Note, SEQ stopped, play, Shift + Record. _Expected:_ a loop of Core notes (not Clip steps).
48. **SLIDE LOCK.** Step 1 low Cutoff lock, step 2 high lock; hold step 1 + encoder 8 LOCK. _Expected:_ the filter glides from step 1 to step 2; can you hear a staircase?
49. **FILL condition.** Hold a step + COND FILL, then hold Shift + Accent. _Expected:_ the step plays only during the FILL.
50. **Freeze the dice.** Steps at 50 %, one pass, hold Fixed Length + New. _Expected:_ `BAKE: N steps written`; the pass you heard becomes fixed.
51. **MENTAL.** Hold Shift + New, ►►, pad 1, at 190 bpm. _Expected:_ tight stabs in 3/16, at the level of HARDTEK.
52. **Subgenre.** Hold Shift + New, page 3, pad JAZZ, three times. _Expected:_ `GEN JAZZ BOSSA > chords`, then another subgenre; the chords change colour.
53. **Record in Note.** Empty line, clock running: Record, play 4 chords, Record. _Expected:_ the sequence plays them back by itself; Clip shows the steps; Undo erases the take.
54. **Written slide.** Sound in VOICES LEGATO; Record, play two notes legato, Record. _Expected:_ on playback, the first one glides to the second.
55. **Arpeggio pattern.** SEQ 3 Arp on, Shift + encoder 7. _Expected:_ the pattern written in `x`, `.`, `2`, `3`; you hear the rests and the doubled notes.
56. **Layer filter on a DX7.** FILTER, last page, Model LADDER, then Cutoff on the common page. _Expected:_ `S1 FILTER: LADDER`; the DX7 closes.

## Pitfalls

- `Engine` on the engine already in place does not turn the sound on: pick another engine, or Browse.
- In MORPH, SOUND 2 takes SOUND 1's effects, octave and level; `Lines` is refused.
- A chord wider than the engine, played by hand, loses notes (MonoPoly 4, Prophet5 5); GEN and MUTATE reduce the chord beforehand.
- Solina: no filter (`--`), except the layer filter (LAYER FILTER, Model other than OFF).
- CZ-101 and DX7 have no filter either, but the common page holds what stands for it. CZ-101: Cutoff and Env Amt = how open the DCW is and how far it moves, Attack to Release = the eight-step loudness envelope (DCA); Reso stays `--`, and so does Release when the sound has no SUS step. DX7: Cutoff = the level of the modulators (the brightness), Reso = the feedback, Attack to Release = the carriers; Env Amt stays `--`.
- Engines that lack a stage of the volume envelope: CANOPÉE adds it, on AMP and on the page AMP ENV behind it. Attack and Sustain on Tine EP, Wurli EP, Piano, Pluck and Mallet; Attack and Release on Organ; Decay and Sustain on Drones, Solina and Speak; Sustain on Farfisa; Decay on Winds. As a sound opens, they do nothing: Attack 0, Sustain 100%, Release 0. Sustain is the level the note falls to, in the time of Decay, the engine's own Decay when it has one: at 100% Decay adds nothing. On Winds, Decay makes each breath start louder than Sustain (its breath) and fall to it; with Sustain at the top it does nothing. Solina has one envelope for all its keys, as its Crescendo. GEN and MUTATE never touch what was added.
- "Per note" pressure is the same for all notes without the Poly aftertouch option.
- Record writes into the sequence, in Note too; the free loop is on Shift + Record.
- JP-8000 plucks drawn with Natives can come out silent; GEN draws a silent sound again after 3 s.
- 10 levels of Undo.
