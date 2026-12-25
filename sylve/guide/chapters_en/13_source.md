# SOURCE — the voice

**What it is.** SOURCE makes the rack talk, sing and sound like a choir. Four voices (Engine, its own first), two at a time with SON 1 and SON 2. Built on CANOPÉE (sequencer, arpeggio, patterns, FREEZE, MOD, inserts, sends). **By genre**: "tekno free party" said by a toy, the goa vocoder, the psychill choir, the voice that counts before the drop.

**At the start**: empty; Shift + New, Browse, or Engine. **Sound** slot (SOURCE 1): each notch draws a sound from the engine for the style (`DRAW >`).

## The four voices

**VP-330** (vocoder, `+VP33` tab). **MOD** = who speaks: SPEAK, VOWELS, a machine (the drums that talk), VOX IN. **CARRIER** = who sings: VP-330 (its saws on the keys), another machine (the keys open the voice, the machine gives the notes), NOISE; not VOX IN. With a machine in MOD **and** a machine in CARRIER, the keys no longer have any effect. BANDS, FORMANT, SIBIL, REACT, WIDTH, HOLD, HUMAN, ENSEMBLE; the strip = the VOWEL.

**SPEAK** (Speak & Spell, `+SPK`). Each key says a word of the PHRASE at its pitch: DIGITS, COUNT, TEKNO, ACID, PSY, RAVE, ROBOT, SPELL, ELEMENTS, PLUR, BOOM, VOWELS, TRIBE, DARK, UP, YESNO. MODE WORD / LOOP (one word per 8th note as long as you hold) / ONE (`Word` only acts in ONE). SPEED, INFLECT, OCTAVE, FORMANT, BUZZ, WHISPER, LO-FI, BITS. **CHIP** (TOY page) = who speaks: FORMANT, SPELL, MOUTH; **BEND** throws the last two off.

**CHOIR** (`+CHOR`). CANOPÉE's choir; the strip does aah > ooh. **The gestures of the top row do nothing on it.**

**HARMO** (harmoniser, `+HRM`). What comes from **FROM** (the spoken voice, a machine, VOX IN) taken to each key. TUNE = brought to the pitch of the key; SHIFT = one interval per key. DRY, WINDOW, DETUNE, SPREAD, GLIDE. A FROM machine that is missing: SOURCE says its phrase; **a machine that is there but stopped: silence**.

## The buttons

**Note**: rows 1-7 = keyboard. **Hold row 8**: AAH, OOH, ROBOT (no effect on VP-330), OCT+, WHISPER, FREEZE, STUTTER, TALK (the next word without a key); Shift = it stays. Pressure per voice (with Core's Poly aftertouch option). Strip = VOWEL (VP-330), aah > ooh (CHOIR), FORMANT (SPEAK), DRY (HARMO). Encoders = the engine's first settings.

**Device**: CANOPÉE's common pages; the voices' pages in SOURCE, FILTRE (filter), AMPLI (amp) and their own tab:

| Voice / page                       | Encoders                                                                                                                             |
| ---------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------ |
| VP-330 VOCODER, BANK, CARRIER, AMP | Mod, Carrier, Phrase, Speed, Vowel, Human, Ensemble, Hold; Bands, Formant, Sibil, React, Width; Wave, Sub, Cutoff, Tune, Level; ADSR |
| SPEAK WORDS, VOICE, TOY            | Phrase, Mode, Word, Speed, Inflect, Octave, Glide; Formant, Buzz, Whisper, Attack, Release, Tune, Level; Lo-Fi, Bits, Tone           |
| HARMO HARMONY, INPUT, AMP          | From, Mode, Dry, Window, Detune, Spread, Glide; In Gain, Phrase, Speed, Cutoff, Tune, Level; ADSR                                    |
| CHOIR                              | MOUTH, SINGERS, ENVELOPE                                                                                                             |

**Generating** (CANOPÉE's 31 styles): hard ones = SPEAK and vocoder, words of the style, dirty toy; PSYCHILL, AMBIENT = choir and vowels; GOA, DARKPSY, FULL-ON = vocoder and harmonies. **GEN never changes MOD, CARRIER or FROM.**

**With the others**: under CHANT, it sings its melody (SPEAK: one word per note); the vocoder takes CANOPÉE as CARRIER while SPEAK talks; MOD and SÈVE can listen to it.

**What comes from CANOPÉE** (same module): **Record** writes the sequence (in Note as in Clip; Shift + Record = the free loop); the **layer filter** (FILTRE, last page LAYER FILTER: Model, Cutoff, Reso, KeyTrk, Env); Onde's **FILT DRIVE** page; with `Target` NOTES, Shift + New never touches the sound; a sound drawn by GEN stays at its level (`GEN: -3 LU (crests)` if it is still low). The **SEND from ATELIER** has its target **SOURCE**: the sound lands on the edited sound of the layer in hand, which switches to Onde (`ONDE: … from ATELIER`), Undo takes it back. The instrument drawn by CHANT's GEN does not touch SOURCE.

**The time signature of the rack** (as on CANOPÉE): GEN, MUTATE, the chords, LOWER and +MELO write one bar in Core's time signature (12 steps in 3/4 and 6/8, 24 in 12/8), placed by role. An existing sequence keeps its length; when the time signature changes while playing, it starts again from step 1 on the bar line; at a RATE other than NORMAL, SOURCE realigns itself on the bar line.

## MENTAL and ACIDCORE

- **MENTAL and ACIDCORE**: page 3 of the styles, pads 1-2; SOURCE makes SPEAK and the vocoder talk.

## Test run

You need: Play, a CANOPÉE playing chords.

1. **Generate.** TEKNO. _Expected:_ tekno words, a dirty toy.
2. **SPEAK.** DIGITS. _Expected:_ "one", "two"… at the pitch of the keys.
3. **LOOP.**
4. **The toy.** LO-FI, BITS.
5. **Vocoder on CANOPÉE.** MOD = SPEAK, CARRIER = CANOPEE.
6. **Vowel.** CARRIER = VP-330, MOD = VOWELS, the strip.
7. **Gestures.** ROBOT (on SPEAK), WHISPER, FREEZE, TALK.
8. **Harmoniser.** HARMO, spoken voice, TUNE.
9. **CHOIR.** The strip.
10. **DRAW.** `DRAW >`.
11. **Under CHANT.**
12. **HARMO without a machine.** FROM on a machine that is not in the rack. _Expected:_ SOURCE sings its phrase. (A machine that is there but stopped: silence.)
13. **CS-80 and Terrain in SOURCE.**
14. **Machine × machine.** VP-330, MOD = FORÊT, CARRIER = CANOPÉE. _Expected:_ the drums make the chords talk; the keys change nothing.
15. **CHOIR without gestures.** CHOIR, hold AAH. _Expected:_ nothing changes.
16. **The tabs.** Engine HARMO. _Expected:_ last tab `+HRM`.
17. **MENTAL.** ►►, pad 1. _Expected:_ SPEAK or the vocoder, acid words.

## Pitfalls

- Speech is made of hand-built formants: whether it is intelligible is for you to judge.
- Harmoniser beyond a fifth = "chipmunk" effect.
- Very low BITS can crush a soft voice down to silence.
- Volume varies from one style to another (FOREST lower, TRIBE louder).
- The links by number (MOD, CARRIER) do not see FRICHE, POLLEN, SOURCE or LIANE.
