# SÈVE — the modulation of the rack

**What it is.** Making the whole rack breathe with the same movements: an LFO that opens RACINE and closes BRUME, an envelope on every bar that makes three machines pump, the kick pushing the pad sounds, a drawn curve. Sixteen sources, several targets each. No sound; one button of the top button row. **By genre**: the psy roll, the tekno pump, the ambient tide, the hardcore strobe.

**Source types** (one column each): **LFO** (in tempo, 4 BAR … 1/16), **FREE** (in Hz), **ENV** (started by TRIG: a pad, a division, a scene landing, the kick, the jack), **RANDOM** (JUMP, SMOOTH), **FOLLOW** (the envelope of a sound: IN, the kick, or a machine), **SEQ** (8 steps; Shift + pad = 1 to 8 pulses within the step), **TURING** (LOCK / CHANCE, LENGTH, and STEPS on encoder 8: the value on stair steps), **CURVE** (drawn), **WOGGLE** (random voltages chasing each other), **FRIENDS** (curves linked together), **DEJAVU** (a randomness that remembers), **MUSE** (a 31-bit register that composes, set by eight sliders), **SHIFT** (reads another source again, `FROM`, 1 to 8 divisions later, `STAGE`: several make a canon), **GRID** (sixteen steps in a square, one clock for the columns, one for the rows), **SLOPE** (another source, its rises and its falls apart). For all: DEPTH, OFFSET, SMOOTH; output −1 to +1.

**TYPE**: encoder 1 turns from type to type; **Shift + encoder 1** jumps from family to family (LFO, ENV, RANDOM, SEQ, FRIENDS, COMBO, CURVE).

**SLOPE**: follows another source (PHASE = **FROM**) with a rise (RATE = **RISE**) and a fall (SHAPE = **FALL**) of their own, from "at once" to 20 s for the whole travel. Encoder 8 = **MODE**: SLOPE (the source slowed that way: kick hits become a rising wave), PEAK (keeps the peaks, RISE becomes **HOLD**), MOVE (only what moves, back to 0 when the source stops), GATE (1 while it rises).

**WOGGLE**: at each division of RATE a value is drawn, and another voltage runs after it, bouncing. SHAPE = **CHAOS** (0 slow and round, 100 % nervous), PHASE = **EGO** (100 % = neighbouring values, the movement stays in one corner), encoder 8 = **OUT**: WOGGLE (the chase), SMOOTH (smoothed), STEPPED (in steps), BURST (bursts, 0 or 1), RING (two beatings that cross, 0 or 1). A pad or TRIG = a new value right away. Another source that moves it (SEVE > SEVE, RATE) pulls its values up or down.

**FRIENDS**: FRIENDS sources **side by side** form a single machine, up to six curves. The first lasts RATE; the second goes 2 times faster, the third 3 times… To add a curve: set the next source to FRIENDS (its TYPE shows `FRIEND 2`, `FRIEND 3`…). The settings are **shared**: turning them from any one changes them for all; only DEPTH and OFFSET stay individual. PHASE = **INTONE** (0: 1 to 6 times faster; in the middle: all together; at full: 2 to 6 times slower), SHAPE = **CURVE** (sine, exponential, straight, logarithmic, square), SMOOTH = **RAMP** (the peak, from the middle to a sharp attack), encoder 8 = **PLAY**: CYCLE (looping), one stroke at each PAD, 1/4 … 8 BAR, SCENE, KICK or TRIG IN (deaf until it has finished), HOLD (rises as long as it is held), 3x or 6x (a burst of strokes at each 1/2, 1, 2, 4 BAR or KICK). A pad on the third starts the first three. For two separate machines, leave another source between them.

**DEJAVU**: at each division of RATE a value, drawn at random or taken again from a loop. SHAPE = **DEJAVU** (0: always new; towards 50 %: the loop changes less and less, then **LOCKED**; beyond: the same loop, out of order), PHASE = **EDGE** (at full: only the two extremes), encoder 8 = **LOOP**: its length (4 to 16) and its rhythm (every step; COIN: about one step in two; BURST: bursts; LATE: late; Shift = next rhythm). A pad, TRIG or DICE = another loop; it is kept with the patch.

**The time signature of the rack**: TRIG = 1 BAR to 8 BAR counts bars of Core's time signature, from its bar line (in 3/4, 1 BAR restarts every 3 beats); TRIG 1/4, 1/2 stay divisions of the clock. SÈVE's SEQ (8 steps, free length) and the "1 BAR" LFOs do not follow the time signature: they stay in 4 beats.

## On its page

On a machine page, open **MOD > LINKS + SÈVE**. In **BY SOURCE**, choose a source and click the knob to link it. Drag up or down to set the amount. Click again to remove the link. Right-click a knob for **BY SETTING** and all its sources.

- **To open it**: SÈVE at the top of the window, or the key S. CLOSE, S or Escape goes back to the machine.
- **The chosen curve** is drawn in large, with its type over it: LFO, FREE, GRID, RANDOM, ENVELOPE, FOLLOWER and the others. A click on another curve chooses it, a double click opens it. **MAP** shows the sixteen curves and all they move.
- Click **+ LINK A SETTING**. Choose the machine and click a setting in the middle to link it. Click again to remove the link. Click **DONE**, then drag the amount. Try an LFO on Cutoff to hear the filter open and close.
- **DRAW IT** makes an editable copy of the current motion. Use **FREEHAND**, **POINTS** or **ERASER**. A click puts a point, a drag moves it, the wheel bends the part, a double click or a right click takes it away.
- **DICE** (the same type, drawn again), **START** (it starts now), **HOLD** (every curve stops where it is), **RESYNC** (they all start again).
- **The tabs**: CURVE (the settings of the chosen one), GEN, SCENES, SETUP.
- Press **L** and choose **ALL LINKS**. Choose the source on the left and the setting under **Where it goes** on the right. **What is linked** lists the connections. **Link on the knobs** lets you choose on the machine itself.

## The buttons

**Note**: top pad of a column = choose the source (the 7 below show what it gives; on an ENV, they play it). Encoders: 1 TYPE, 2 RATE, 3 SHAPE, 4 DEPTH, 5 OFFSET, 6 SMOOTH, 7 PHASE / TRIG / LENGTH, 8 HEARS (FOLLOW), **NOTES** (ENV), STEPS (TURING), SYNC (CURVE) or **PACE** (LFO, RANDOM, SEQ: x1, x2, x4, /2, /4, /8; FREE: two speeds). **NOTES**: the notes of the chosen machine (CHANT, RACINE…) restart the ENV, in addition to its TRIG. Delete + top pad = its targets removed. In / Out = previous / next source (`SEVE 3: CURVE`). Scene buttons = 32 SÈVE scenes.

Bottom button row: LEARN, TARGETS (encoders = depths), SEQ (pads = 8 steps, or the drawing sheet of the CURVE), HOLD, SYNC, DICE, TRIG, AUTOST.

**Device**: SOURCE (as in Note); SEQ/GEN 1/2 (STEP 1-8), 2/2 (1 STYLE, 6 FREEDOM (freedom, 1 % per click), 7 WHICH: ALL 8 / CHOSEN, 8 MUTATE); TARGETS.

**CURVE**: TYPE = CURVE, then SEQ. A column = an eighth of the curve, a row = a value. Pad = the point of that column at that height; Shift + pad = END; Delete + pad = point removed; ◄ ► = the whole curve / one half. Encoders: POINT, POS, VALUE, SHAPE (LINE, FAST, SLOW, HOLD), GRID, RATE, PLAY (LOOP / ONCE>END), TRIG. Hold New + row 2 = starting shapes (PLUCK, BOUNCE, SWELL, STAIRS, GATE, WOBBLE, RANDOM, VARY; row 3 pad 1 = LINE).

**LEARN**: hold top pad + Device (or LEARN); go to a machine, **turn** its settings: each becomes a target (depth = how far you turned; Delete + turn = removed); come back to SÈVE = done. On the PushRack machines, the target is a **MOD route** (`~`, no drift). On a replica: the setting of its Device page; with the mouse: **+ LINK A SETTING**, then drag a knob of any machine.

**Generating**: New = MUTATE; Shift + New = GEN; hold New + row 1 = that character (3 pages); Delete + New = the anchor. **New acts on release** and, as everywhere, on the bar. Page 1: PSY ROLL, TEK PUMP, ACID WOB, DUBDRIFT, AMB TIDE, HCSTROBE, GLITCH, BREATH; 2: HI-TECH, GOA, FOREST, DARK, TRIBE, HARDTEK, HRDTECHN, DOWNTMPO; 3: PSYCHILL, MENTAL, ACIDCORE, FREE, **SWING** (pump on the triplets), **HOUSE** (gentle pump on the quarter note), **CLASSIC** (slow crescendo); HOUSE and CLASSIC each have four frames drawn by the seed. Genres of the rack: FUNK takes HOUSE; IDM, BREAKS, DNB take GLITCH. **A GEN can change the type of a source and erases a drawn curve** (Undo gives it back; WHICH = CHOSEN on another source to protect it).

**GEN and sources 1-8**: about two sources out of five among those that allow it take a cousin of their type (random → DEJAVU, TURING, WOGGLE; sequence → GRID, MUSE, TURING or longer; slow LFO → FRIENDS or another wave). The pumps and the FREE style stay as drawn.

**A GEN no longer leaves a source standing still**: FOLLOW listens to a machine that sounds now (the kick most often, another machine one time in three; with nothing to follow, a slow wave takes its place); an ENV starts on the clock when there is no kick, never on a pad or a change of scene; COMBO and SHIFT read sources that move. A source does not take again what it was in one of the last four GEN.

**Rack crossfader** (Session, Shift + strip; XL MACROS mode, fader 8): SÈVE glides to its scene B.

SÈVE removed: its routes fall back to 0 in half a second.

## Hard styles, and GEN into another scene

- **MENTAL and ACIDCORE**: page 3 of the characters, pads 2-3: SEQ and RANDOM in 16th notes, a sharp ENV on the quarter note, an ENV rise over 8 and 4 bars.
- **GEN in a scene that is not playing**: SÈVE writes its sources into that scene (all, or the chosen one); what is playing does not move.

## Test run

You need: Play, with RACINE and BRUME playing.

1. **An LFO.** Column 1, LFO, 1 BAR, DEPTH 80 %.
2. **LEARN on RACINE.** Cutoff by a quarter turn. _Expected:_ `~`, the filter follows.
3. **Two machines.** BRUME's Tone in the other direction.
4. **ENV on the bar.**
5. **FOLLOW of the kick.**
6. **SEQ.**
7. **GEN.** Hold New + TEK PUMP, release.
8. **HOLD and SYNC.**
9. **TARGETS.**
10. **Remove.** Delete + top pad.
11. **Undo of a target.**
12. **PSYCHILL.**
13. **Draw a CURVE.** SWELL, two points, LEARN Cutoff.
14. **CURVE once.** ONCE>END, TRIG 1 BAR.
15. **In / Out.**
16. **GEN pages.** _Expected:_ `GEN 2/3: pad of row 1`.
17. **GEN on a curve.** CURVE drawn on source 5, Shift + New. _Expected:_ the source may change type, the curve disappears; Undo gives it back.
18. **PACE.** LFO 1/4, encoder 8 on x4. _Expected:_ four times faster, still in sync.
19. **WHICH.** WHICH = CHOSEN, source 1 chosen, Shift + New. _Expected:_ only source 1 changes.
20. **MENTAL.** Hold New, ►►, pad 2, release. _Expected:_ jumping 16th notes, a rise over 8 bars.
21. **GEN in another scene.** Session, hold scene + Shift + New. _Expected:_ SÈVE does not change what is playing; the scene, once launched, has its new sources.
22. **ENV on the notes.** ENV source, encoder 8 NOTES on RACINE, LEARN on BRUME's Cutoff. _Expected:_ BRUME opens at each note of RACINE.
23. **HOUSE.** Hold New, page 3, HOUSE, release. _Expected:_ a gentle pump on the quarter note.

24. **WOGGLE.** RATE 1/8, CHAOS 70 %, LEARN on a Cutoff. _Expected:_ a movement that is never the same, locked to the 8th notes.
25. **FRIENDS.** Sources 1 to 4 on FRIENDS, RATE 2 BAR, one target each; turn INTONE. _Expected:_ four movements that meet every 2 bars, then come closer together.
26. **Bursts.** One FRIENDS, RATE 1/16, PLAY 6x 1 BAR, LEARN on a volume. _Expected:_ six strokes on each bar, then nothing.
27. **DEJAVU.** RATE 1/8, LOOP 8, LEARN on a Cutoff; bring SHAPE to 50 %. _Expected:_ the pattern freezes and repeats; beyond, the same values in another order.

## Pitfalls

- New acts on release.
- A machine modulated by SÈVE cannot be frozen (FREEZE refused, with the reason).
- Prefer LEARN on the PushRack machines (a route, no drift).
- GEN erases a drawn curve if its source is drawn.
- No User bank, LIVE or FREEZE.
