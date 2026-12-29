# LISIÈRE — four ATELIER sounds to play

**What it is.** ATELIER makes one sound, LISIÈRE plays four together. Each track is a **complete ATELIER sound** (its links, its curves, its USER / DRAWN / GEN tables, its six effects), with its sequence of 1 to 64 steps. **Thirty-two scenes** change the four sounds, the four sequences, the mutes and the volumes all at once.

**At the start it is empty**: four tracks with no sound or notes, silence, no load. It waits for your sounds: on the Push, GEN and MUTATE never invent any in an empty track. With the mouse, GEN gives the open track a sound and its notes when it has none.

**Connecting**: Core hears it without a cable.

## On its page

- **Three views**: TRACKS (the four tracks), NOTES (the open one) and SCENES (the thirty-two scenes). **ATELIER SOUNDS** is at the right of the first line.
- **A track**: a click opens it. **PICK A SOUND** gives it a new one, or one kept in ATELIER; beside it, its volume and its pan (double click = 100 %, or the middle), M, S and its length.
- **A step**: a click writes the last note you played, another erases it; right click = this step only.
- **GEN MAKES**: the notes, the sound, or both, in the style and the family chosen beside it.
- **SCENES**: a click launches one on the bar; right click = keep what plays there, copy, empty, what follows it.
- **The eight big knobs**: Volume, Cutoff, Resonance, Decay, Release, Sound Macro 1, Effects, Pan.
- **The tabs**: SOURCE, FILTER, AMP, FX, MOD, SEQ, PLAY (the four at once), SETUP (take a sound from ATELIER, edit it there, empty the track).
- Both Type lists in **FILTER > FILTERS** end with **LP 24**. In **FILTER > DRIVE**, compare SOFT > FILTER and FILTER > SOFT in **Type and Place**. The first saturates before the filter, the second after it. Raise Drive to hear the difference.
- **AMP > SOUND ENV** shapes volume. In **AMP > FILTER ENV**, lengthen Attack and raise Filter 1 to brighten the note after it starts. Set Filter 2 separately. **SOURCE > FOLD** folds each oscillator or the mix under **FOLD THEM ALL TOGETHER**. Choose Type and Place for the mix and raise Amount.
- **FX** gives each track six effects. **SETUP > SOUND > Edit It In ATELIER** sends the sound back for editing. On the Push, **FILTER 3/3 DRIVE** encoders 7 and 8 set MixType and FoldPos.

## Filling it

1. In ATELIER, beside **SEND** (on the Push: +ATELIER, encoder 5), choose LISIÈRE and its track, 1 to 4, or **First empty**; with two LISIÈRE, 1 or 2.
2. **SEND**: the sound lands there with its effects, in place of the one the track had, whichever track is open here. First empty, and all four are full: nothing is replaced, ATELIER says so.
3. With **ALL** it lands on the track chosen in LISIÈRE (bottom row, buttons 1-4), or on the first empty one if **+LISIERE, encoder 8, SEND to** is EMPTY.
4. Or **Browse** in LISIÈRE: the list is ATELIER's own (`User` stores a sound, on either side).

**Undo** brings back the previous sound. **Shift + track button = RETURN**: the sound goes back to ATELIER to be edited, then SEND brings it back.

## The buttons

| Gesture | What it does |
| --- | --- |
| Bottom row 1-4 | the chosen track |
| Bottom row 5-8 | mute of tracks 1-4, on the bar; Shift: at once; again while it blinks: cancelled |
| Shift + 1-4 | RETURN: the sound goes back to ATELIER |
| Delete + 1-4, Delete + Browse | INIT: the track (the chosen one, with Browse) emptied, sound and notes; one Undo gives everything back |
| Hold Solo + 1-4 | solo of the track, on the bar; Shift: at once. Hold Mute + 1-4: its mute |
| Duplicate + track + track | the first copied onto the second |
| Scene, tap | the scene, on the bar; Shift or clock stopped: at once; again: cancelled |
| Delete + scene | the scene emptied; the one playing keeps its sounds and loses its notes |
| Duplicate + scene | the playing scene copied there; Duplicate + scene + scene: the first onto the second |
| Hold scene + scene | the chain: the first leads to the second; again: undone |
| Hold scene + encoders 1, 2 | its next scene, its number of bars |
| Touch strip | the Filter of PLAY (open in the middle), same pickup as RACINE; it stays where you leave it; Undo |
| Shift + touch strip | bend of the chosen track, two semitones each way; let go = back |
| Note | the keyboard of the track; ◄ ► = previous / next track |
| Note, again | **all four tracks**: two rows of pads each, in its color, track 1 at the top; again: one |
| In / Out | the oscillator, the pair of VLFOs or the effect slot of the page; elsewhere, the track |
| Shift + Delete | ALL OFF: everything held, kept by HOLD or arpeggiated |
| Hold Shift + Accent | FILL |
| Clip | the steps (rows 8-5) and the keyboard (rows 4-1) |
| Clip, encoders | no page open: the note of the eight steps of the last row touched; Shift: the octave |
| Record | the keys are written into the steps; one take = one Undo |
| Double | the sequence twice as long (64 steps at most) |
| New / Shift + New | MUTATE / GEN of the chosen track (a new line: two bars, four in CHILL, DUB and AMBIENT; the sound comes at the level of the three others) |
| Delete + New | the track as at the last SEND, Browse or GEN |
| Undo / Shift + Undo | 16 levels, sounds and notes; Redo |

What New and Shift + New touch is chosen on **SEQ, encoder 4**: `NOTES` (at the start), `SOUND` or `ALL`.

## The encoders

No page open, for the chosen track: **Volume, Cutoff, Reso, Decay, Release, Snd M1, FX MIX, Pan** (LIVE lets you replace some).

On the Push, the first page of **PLAY** controls all four tracks. MIX and DUCK follow. Everything is neutral at the start; **Delete + encoder** goes back to it. The sounds kept in the scenes do not move.

| Enc. | Name | Effect |
| --- | --- | --- |
| 1 | Filter | DJ filter: to the left it cuts the highs, to the right the lows |
| 2 | Space | a reverb on the mix (MIX, not the track outputs) |
| 3 | Drive | saturation, volume partly compensated |
| 4 | Density | to the left the weak steps drop out, to the right the last note comes back on the empty ones |
| 5 | Length | length of the sequence notes, from /8 to x8 |
| 6 | Bright | the cutoff of the four sounds |
| 7 | Tail | their releases |
| 8 | Octave | the sequences, -2 to +2 octaves |

Next page, **MIX**: the four volumes, the four pans.

**The other pages** have the ATELIER names, for the chosen track: SOURCE (levels and positions; one oscillator; its unison; SUB NOISE), FILTER (1, 2, DRIVE), AMP (AMP ENV, FILTER ENV, MOD ENV 3, MOD ENV 4), FX (slot, effect, mix, FX MIX, then its settings), MOD (VLFO, macros Snd M1-8, CV IN, CV OUT), SEQ (the sequence; **ARP**: arpeggiator of the track, HOLD on 6, **chord under one finger** on 8), +LISIERE (ECO, voices, legato, glide, SEND to). The matrix, the curves and the tables are set in ATELIER. An empty track does not show fake settings: it says what to do.

**Clip** works as in ATELIER: tap an empty step = the last note played, in Core's scale (nothing played yet = the root); hold step + keys = its notes; hold step + encoders = NOTE, VEL, GATE, PROB, COND, SLIDE (with a page open: the locks); hold step + a later step = TIE.

## The scenes

- **Same sound** in both scenes: the held note and the echo carry on.
- **Same sound, different settings**: it glides in 40 ms.
- **Another sound**: it comes in while the old one fades out (0.35 s).
- **Empty scene**: same sounds, no notes. This is the way to start a new part.

The rack drives it like the other machines: Session (scenes, sequence stop), GEN / MUTATE / ANCHOR, energy, fill, transitions, freeze, panic, crossfader, copying steps from one machine to another. The mutes are also on the Launch Control.

## The load

An empty or muted track costs nothing once its tail has ended. Four complete sounds cost a lot: mainly the effects (six per track is too many for four tracks) and the circuit filters played in chords. Keep two or three effects per track. LISIÈRE's GEN draws only light effects, 8 voices at most, and neither MS-20 nor WASP; a sound from ATELIER (SEND, Browse) keeps everything.

**ECO** (+LISIERE, encoder 1), for all four tracks at once: 4 voices per track at most, the first 3 effects of the chain (the others show "ECO cut" on the FX page), circuit filters in mono within each voice (the unison loses its width, the effects keep theirs), MS-20 and WASP played by the SEM filter, the old sound of a scene change faded out in 0.12 s. The sounds kept in the scenes do not change: with ECO off, they are as in ATELIER.
