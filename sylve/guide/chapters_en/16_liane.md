# LIANE — the polyrhythm that links the machines

**What it is.** LIANE makes the others play. Four **lianes** (lanes) count Core's pulses and hit every _n_ (one in 3, in 4, in 5, in 7: the rack rolls in polyrhythm, like the Subharmonicon). Each liane has **eight steps** (on or off, one note each); **CHAOS** flips and moves some of them on every pass, then returns to what you wrote. **By genre**: tribal percussion that crosses, the subharmonic bass, the hard techno roll, the slow psychill polyrhythm.

**Connecting, with no cable**: the **target** of each liane = FORÊT (`Lane` = the track), RACINE, CANOPÉE, ROSÉE (`Lane` = the voice), BRUME, SPORE, FRICHE, or **OWN** (two Subharmonicon VCOs, subharmonics, ladder); CV = its GATE and PITCH jacks. **To start with**: empty, `EMPTY  Brws=STYLES` / `Shift+New=GEN`.

## The buttons

**Note**: rows 8-5 = the four lianes (row 8 = liane 1): tap = the step plays (**on press**) / is silent (**on release**); Shift + tap = length; **Delete + step = cleared**; **hold step + encoder = lock** (FILTER 1-3, AMP 2-3, FX 1/4 1-4, SEQ 1/3 7-8; Delete + hold step + encoder = lock removed; hold step + Accent = accent of the step, VEL lock at 100 %; hold step + **Shift + Accent** = SLIDE). Row 4: 1-4 = choose the liane, 5-8 = mute it. Row 3 = the target (Shift = CV). Rows 2-1 = the division (1 to 16; Shift = offset). Encoders = the eight notes of the liane (`+2 B` = degree and name). Strip = ENERGY. ◄ ► = liane. Scenes = 32 patterns, common gestures.

**Device** (the tabs of all machines: SOURCE = the voice, FILTER, AMP, FX = the sends, MOD, SEQ = the lianes, MACHINE, +LIANES; names prefixed with the liane, `1:Div`)

| Tab / page                | Encoders 1 to 8                                                                                                                                    |
| ------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| SOURCE 1/2                | Wave, Sub 1, Sub 2, Intrval, SubMix, Glide, Transp                                                                                                 |
| SOURCE 2/2 BRASS | Cuivre, Level, Brill, Swell, Attack, Detune, Chorus, Chord (5TH, TRIAD, 7TH, SUS4)                                                                 |
| FILTER / AMP            | Cutoff, Reso, Env Amt, attack and decay, 6 Model / Attack, Decay, Drive, Type, Master                                                              |
| AMP 2/2                 | The filter's envelope (F.Atk, FDecay, Env Amt) and the attack of the BRASS                                                                         |
| FX 1/4                    | The OWN voice only: 1-4 = its Send A-D; 5-8 = the dose of the chosen liane in each                                                                 |
| FX 2/4, 3/4               | INSERT, INSERT 2 (locks on encoders 2 and 4-8; LIVE, MOD, CV OUT take them: `INS_…`)                                                               |
| FX 4/4 DUCK               | 4 Duck, 7 Duck Shape: the OWN voice ducks under the kick                                                                                           |
| MOD (3 pages)             | Energy, Nrg>Den, Nrg>Cha; CV IN; CV OUT                                                                                                            |
| SEQ 1/3                   | Div, Shift, Length, Density, Octave, Mode (SCALE / SUB / FIX / MUSE: the 8 steps become the 8 sliders of a register that composes), Gate, velocity |
| SEQ 2/3, 3/3              | Target, Lane, Bits, Mute, Pulses, Rotate, L.Rate, AutoStor; Next, Bars, **Link**, GEN Target (enc. 7), FREEDOM (freedom, enc. 8)                   |
| MACHINE                   | Rate (1/4 … 1/16T), Reset, Chaos, Transp                                                                                                           |
| +LIANES                   | 1-4 Div of the lianes; 5-8 their Density                                                                                                           |

**Pulses** (SEQ 2/3, encoder 5) spreads the hits of the liane in Euclidean fashion over its length; **Rotate** (6) turns the steps around; **L.Rate** (7) puts the liane on its own pulse (MACH = the machine's). **Model** (FILTER, encoder 6): SUBH = the Subharmonicon ladder, then the 19 common models, same cutoff and same Reso.

**Link** (SEQ 3/3, encoder 3): what the chosen liane does with the previous one. FREE = on its own; WITH = hits only with it; GAPS = only in its gaps; BAR 1/2, 2/2, 4/4 = one bar in two, the other one, the fourth (question, answer); TUNE = takes its note; MIRROR = its note upside down around the root; ADD = its note added to its own; PASS = the note the other one held just before: from liane to liane the note goes down, each at its own pace. **GEN Target** (encoder 7): LINES (rhythms, notes and links), SOUND (LIANE's voice and its filter), ALL. LINES leaves the voice and its filter alone. GEN leaves a mute liane mute, unless all four are.

Add Effect = INSERT or FX 1/4. The bank keeps locks and insert. 16 levels of Undo.

**The time signature of the rack**: **Reset** (MACHINE) counts bars of Core's time signature, from the bar line where it changed: in 3/4, Reset 1 sends the lianes back to the start every 3 beats. LIANE's BOUNCE also lasts whole bars of the time signature. The divisions (one in 3, in 5…) do not change: they count pulses, not bars.

**BRASS** (off to start with): a CS-80 brass chord drawn from the lianes (the lowest SCALE note, stacked according to `Chord`), changed only at the bar line. **Hold a pad 1-4 of row 4 and press** = it swells (the most pressed pad decides; Swell sets the amount).

**Generating**: New = MUTATE (on release, on the bar); Shift + New = GEN; hold New + row 1 = that style (4 pages); Delete + New = the anchor; FREEDOM = SEQ 3/3 encoder 8, or hold Shift + New + encoder 8. Page 1: POLY, TRIBE, TEKNO, PSY, DARKPSY, CHILL, LABY, EUCLID; 2: HARDCORE, HI-TECH, GOA, FOREST, AMBIENT, DOWNTMPO, HARDTEK, FULL-ON; 3: DUB, INDUS, HARDTECH, PSYCHILL, TECHNO, MENTAL, ACIDCORE, FREE; 4: HOUSE, DISCO, FUNK, JAZZ, SWING, LATIN, AFRO, CLASSIC (JAZZ, SWING and AFRO switch the machine to 1/8T: the swing and the 12/8 are written in the steps; LATIN lays down the clave, AFRO the bell, on lianes 1 and 2: put them on the same track). Each style draws one of its 4 sets of divisors (two TEKNO GENs do not always give 1 : 2 : 3 : 6). GEN writes in degrees of the scale, keeps your RATE and your offsets. **Browse** = the styles, then the 32 patterns.

**Rack crossfader** (Session, Shift + strip; XL MACROS fader 8): LIANE glides to its scene B.

## Sliding locks and pattern copy

- **SLIDE of the locks**: **hold step + Shift + Accent** (Accent alone = the accent of the step, as everywhere) = `L1 S3: SLIDE LOCK ON` / `OFF`; the locks of the step slide to the next step that is on. Gate, velocity, insert and stepped settings do not slide. Button card: `STEP+SH+ACC=SLIDE LOCK`.
- **Duplicate + scene + another scene** makes a real copy of the pattern.

## Test run

You need: Play.

1. **Alone.** _Expected:_ `EMPTY…`; a tap on a step makes it play.
2. **GEN.** POLY.
3. **Division.** Liane 2, rows 1-2.
4. **To FORÊT.** Liane 1 → FORÊT track 3 div 3; liane 2 → track 5 div 5.
5. **To RACINE.** SUB, div 2.
6. **ENERGY.**
7. **DUB.**
8. **Refusal.** Machine already played by CHANT. _Expected:_ `L1>CANOPEE: taken by another`.
9. **HARDTECH, PSYCHILL.**
10. **RESO and DRIVE.** No jump or click.
11. **BRASS.** SOURCE 2/2 ON, pad 1 of row 4 pressed.
12. **Brass chord.** 7TH, SUS4.
13. **Step lock.** Hold step 3 of liane 1 + FILTER Cutoff. _Expected:_ only that hit is more open.
14. **Lock removed.** Delete + hold step 3 + Cutoff. _Expected:_ the lock goes away.
15. **Sends of the voice.** Liane on OWN, FX 1/4 encoder 1. _Expected:_ LIANE's voice goes into the reverb; encoder 5 sets its dose for that liane alone.
16. **Insert.** Add Effect, an effect, lock on encoder 4 of a step.
17. **Tap.** An off step lights up on press; a lit step goes off on release. While it plays, it is heard from the next pulse.
18. **SLIDE LOCK.** Step 1 Cutoff lock low, step 3 high; hold step 1 + Shift + Accent. _Expected:_ `L1 S1: SLIDE LOCK ON`; the filter slides to step 3. Does the Accent gesture feel natural?
19. **Euclid.** Liane 1, SEQ 2/3 Pulses 5 on Length 8, then Rotate. _Expected:_ 5 hits spread out, going round.
20. **LATIN.** Hold New, page 4, LATIN; lianes 1 and 2 to the same FORÊT track. _Expected:_ the clave.
21. **Model.** FILTER encoder 6 on MS-20, OWN voice. _Expected:_ the voice changes circuit, with no click.

## Pitfalls

- Only one driver per machine: if CHANT is playing it, LIANE is refused; `not in rack` if the target is missing.
- LIANE only holds the link while Core is running.
- With two FORÊT, only the first one plays.
- Two lianes on OWN: the lock of 1 drops when 2 plays.
- FORÊT and ROSÉE cannot be frozen as long as LIANE is in the rack.
