# Core — Session, Scales, the console

Three Core pages go on top of the machine: **Session** (the scenes of the rack and the style of the rack), **Scales** (scale, root, tuning) and **Volume** (the console). **Short press = the page stays; button held = a quick look**, it closes when you let go. Note closes everything.

## On their pages

To move a setting on another machine, press **L**. In **ALL LINKS**, pick a source on the left. Under **Where it goes**, check the machine and track and click the setting. The link appears in **What is linked**. From SÈVE, use **+ LINK A SETTING**.

With the mouse, these are two machines of the list on the left: SESSION and PUSH CORE.

**SESSION**, the scenes of the rack:

- **The grid**: each row is a scene and each column is a machine. Click the arrow on the left to launch a scene on the bar. By default, scene 2 asks for pattern 2. A machine without that pattern keeps playing its current pattern or stays silent. Check its column in SESSION. Click a pattern = play it or stop it; drag it into another scene = it goes there; right click = the rest.
- **At the top**: KEEP WHAT PLAYS NOW (a new scene, in the first empty one), BACK AS STORED, STOP ALL, and a slider that goes by hand from the present sound to another scene. SETS is at the right of the first line.
- **The tabs**: SCENE (who plays, its name, its key), FOLLOWS (what comes next), MAKE (an intro, a build, a drop made from the scene), ALL (how the scenes land, the macros), SETUP.

**PUSH CORE**, the mixer and what counts for everything:

- **Three views**: MIXER, SENDS and EFFECTS. Each of the sixteen channels has H, M, L (the equalizer), F (the filter), its four sends, its pan, its two inserts, M and S. A double click puts a knob back.
- **At the top**: the tempo, SWING, CLICK, the root and the scale of every machine.
- **Drag a name onto another channel**: the two machines share it, with one volume for both.
- **The eight big knobs**: Low, Mid, High, Filter, Drive, Width, Pan, Level.
- **The tabs**: CHANNEL, EFFECTS (the four returns), MASTER, TEMPO, GROUPS, MOVES, SETUP (recording, the macros, the Push and the clock, the Launch Control).
- In **CHANNEL > INSERTS**, set Family, Effect and Mix for INSERT 1 and INSERT 2. Use **SPLIT THEM APART** to separate machines if free channels remain. Dragging names in the bottom **MIXER** drawer swaps channels.
- Set the scale in **TEMPO > SCALE** and sync in **TEMPO > CLOCK**. Open **MOVES > FOLLOWERS** to follow levels.

## Session: the whole rack

Column = a machine (◄ ► = columns 9-16), pad = one of its patterns; scene buttons = the scenes of the rack (A1 … D8). The row above the pads = mute of the column. Device = rack view / RACK MACRO. Tapping the playing pattern again does nothing (Shift = restart it). **Shift + Session = EVERYBODY ON THE BAR** (all the machines realigned on the bar).

**Scenes**: press = on the bar; Shift = at once; hold 0.5 s = store; Delete + scene = its links reset (each machine keeps its patterns; to empty a pattern: Delete + scene on the machine); **Duplicate + scene = a real copy** (Duplicate + Shift + scene = a link); hold scene + User + row above the pads = role name (INTRO, GROOVE, BUILD, DROP, BREAK, PEAK, OUTRO, AMBI); User alone = SETS (chapter "Playing live").

**The style of the rack**: a GEN of the whole rack at once, in one genre.

| Gesture | Effect |
| --- | --- |
| Hold Shift + New + row 1 | FOREST, FULL-ON, GOA, DARKPSY, HI-TECH, PSYCHILL, DOWNTMPO, AMBIENT |
| Hold Shift + New + row 2 | DUB, TECHNO, HRDTECHN, TEKNO, TRIBE, HARDTEK, HARDCORE, ACID |
| Hold Shift + New + row 8 | One of the last 8 GENs of the rack (to go back to a good draw) |
| Hold scene + Shift + New | GEN in this scene, without launching it (prepare the next one) |
| Select + pad of a column | KEEP: this machine no longer moves with the rack's GEN, MUTATE, ANCHOR |
| Undo | `UNDO rack GEN`; the tempo and the METER of the rack too |

Each machine gets the style closest to the genre, on the bar.

**The genre in Browse**: on any machine, Browse, **encoder 8 = the genre**; the list narrows to the sounds of the genre, `? DICE` draws within the genre, and the genre becomes the style of the machine's GEN.

## Scales: scale and key

| Pads / encoders | Role |
| --- | --- |
| Row 8 | The scale (6 pages with ◄ ►: 48 scales) |
| Row 7 | Tuning families: EQUAL, JUST, EDO, MAQAM, MAKAM, RAGA, GAMELAN, SCALA (Shift = with its scale) |
| Rows 4-5 | Display only (the notes of the scale) |
| Rows 1-2 | The root (white / black keys) |
| Encoders | 1 scale, 2 root, 3 TUNING (Delete = 12-TET), 4 HUMAN of the rack, 5 HUMAN of the machine |
| Scene buttons | Key memories: tap = recall, hold 0.5 s = store |
| Undo | The previous key |

The whole rack follows, on the bar. CANOPÉE transposes its lines by the shortest way; BRUME glides its notes.

## The time signature of the rack

- **Hold Tap Tempo + TEMPO encoder** = the time signature: 4/4, 3/4, 6/8, 12/8, 5/4, 7/8, then back to the start (to the left: the previous one). The screen shows it next to the tempo; `>3/4` = it is waiting for the bar (`METER 3/4   on the next bar`). With the clock running, it changes on the next bar; stopped, at once. Kept in the patch (absent = 4/4) and in the sets. A single press on Tap does not change the tempo, unless it follows another press by less than 2 s: holding Tap to turn therefore does not upset the tempo.
- **The time signature of a scene**: Session, hold a scene + Scales (the scene's KEY & TEMPO page: 1 ROOT, 2 MOOD, 3 TEMPO, 4 RAMP, 5 TUNING), **encoder 6 METER**: `keep`, then 4/4 … 7/8; Delete + encoder 6 (touch or turn) = `keep`. The scene changes the time signature on the bar where it lands (clock stopped: at once). A scene launched off the bar (Shift + scene) takes its time signature on the next bar.
- These follow the time signature: scenes and chains on the bar, transitions, sets, mutes, recordings, the bar number, the metronome (one click per beat, higher on the 1). The rule for the machines is in "What is the same everywhere".

## Volume: the console

Pages (◄ ►): VOLUME, SENDS, SENDS, PAN. Encoder = the channel; row 8 pressed = boost up to +6 dB. Octave = banks of channels. Hold machine button + encoder = its channel; + scene = its scene level. **Shift + Solo + button = CUE** (headphones). Add Effect = INSERT of the channel. Undo 16 levels.

**Groove per channel**: Volume > Device > SENDS, encoder 5 **GROOVE** (GLOBAL, STRAIGHT, MPC 54 / 58 / 62 %, SWING 8, SHUFFLE), 6 **SWING** (−100 to +100 %, relative to the template or to the global swing; Shift = 1 %), 7 **NUDGE** (−30 to +30 ms). The machine on this channel plays on its own clock: a straight bass under a swinging hi-hat. The micro-timing written by the machine adds to the groove; a NUDGE also shifts its scene change. Stop, with the clock stopped = clears the reverb and echo tails.

| Device tab | Contents |
| --- | --- |
| EQ 1/2, 2/2 | EQ of the channel (encoder 6 = WIDTH); KILL |
| COMP, DUCK | Compressor; the duck of the channel, its gate, and SC BUS (see Ducking below) |
| SENDS, BUSES, RETURNS | Sends, the 4 buses (A REVERB, B ECHO, C GRAINS, D SHIMMER; TYPE in BUSES), their returns |
| MASTER 1/3, 2/3, 3/3 | The master; CEILING in 2/3 |
| MIX 1/2 | 1 MUTE QUANT, 2 GLIDE, 3 ORDER, 4 **RACK NRG** (EACH / ALL / NONE) |

**A machine keeps its channel.** Adding, removing or moving a machine does not change the channel of the others: a new one takes the first free channel. With **ORDER** (RACK / FIXED), the machines are arranged again, and volume, pan, sends, mute, solo, inserts, EQ, duck, groove and group follow each one. **The DJ filter of a channel** is here: Volume, Device, EQ tab, encoder 4 FILTER (or XL, FILTERS mode).

**Ducking.** The Duck of every machine and the DUCK of every channel have the same travel: 25 % = -3 dB, 50 % = -8, 75 % = -15, 100 % = -24. The dip begins and ends without a click.

- **What it dips under.** Volume, Device, DUCK tab, press it again up to **SC BUS**. Encoder 1 **KEY**: the kick of FORÊT, a channel (CH 1 to 16), or CLOCK, one hit a beat. The key follows its machine when the channels are arranged again. **DUCK+**, encoder 1 SOURCE: the same choice for one channel alone.
- **How long it lasts.** SC BUS, encoder 3 **LENGTH**: KEY = as long as the kick rings; OWN = the hit alone, then the RELEASE of each machine; 1/32 to 1/4 = on the tempo, back in time for the next hit. A new session starts on OWN, an older one keeps KEY.
- **Which part.** DUCK+, encoder 7 **BAND**: FULL; LOW, under 250 Hz; SUB, under 120 Hz (the bass leaves room for the kick, its growl stays); MID, 250 Hz to 2.5 kHz (a pad leaves room for a voice).
- A machine that has its own Duck and a channel that has one too dip twice. The MIXER, with the mouse, says "its machine ducks too".

With Device open, line 4 **always** names the eight tabs (the 5th is called **REV BUS**); holding Select does not change it. **Changing the reverb**: Volume, Device, 5th button **REV BUS**, encoder 1 = **TYPE**; Left / Right = buses B, C, D.

**RACK NRG**: ALL = all the machines follow the ENERGY of the rack (Session strip); EACH = each its own; NONE = none. A new machine follows the ENERGY of the rack; LUCIOLE always follows it.

## The rack GEN in detail, scene copies, transitions

**The rack GEN, target and seed**

| Gesture (Session) | Effect |
| --- | --- |
| Hold Shift + New + row 7, pads 1-3 | Target: NOTES / SOUND / ALL (white pad; `TARGET ALL`). ALL = default = each machine its own TARGET |
| Hold Shift + New + encoders 1-4 | The 4 digits of a seed (`next seed #4F2A`); the next rack GEN takes it, once |
| Hold Shift + New + encoders 5-8 | Forget the seed (Core's dice) |

- NOTES / SOUND: the machines that cannot do only one of them are left alone and counted (`GEN A3 #4F2A FOREST NOTES: 4 machines  (2 not NOTES)`). CHANT = NOTES; DX7, CZ, PPG = SOUND. An empty machine is filled completely.
- The target is saved and replayed with the history (row 8).

**GEN in a scene that is not playing** (hold scene + Shift + New): all the machines with scenes write this scene without launching it, **including ROSÉE, BRUME (without Voyage), ÉPINE, SÈVE, LUCIOLE**. ORAGE and RÉCOLTE are skipped (`(n play only)`). RACINE and SPORE avoid the FORÊT kick **of that scene**. In a scene that is not playing, FORÊT, RACINE, SPORE, CANOPÉE, CHANT write only the notes.

**ORAGE and SENTIER follow the style of the rack** (transition of the style; closest song style).

**Hold Duplicate + scene + another scene** = the 2nd becomes a real copy of the 1st (`SCENE A6: a copy of scene A2`) on FORÊT, RACINE, SPORE, BRUME, ORAGE, ÉCORCE, ÉPINE, LIANE, LUCIOLE, RÉCOLTE (Undo on each). CANOPÉE, CHANT, ROSÉE, SÈVE: the map only.

**Transitions**:

- tap the target scene (released before 0.35 s) = transition cancelled; **held** = edit that scene while the build-up goes on (pads, New; menu open + a genre = change genre, `REPL`);
- Select + scene, or the crossfader taken during the build-up = the transition is cancelled, your hand wins (`…, transition off`);
- Shift + scene lands at once, with no transition menu (`TRANSITION: Shift + scene landed at once (none to it)`);
- during a transition, scene chains wait; a scene restarted by the transition is counted properly;
- long messages move to line 4 instead of being cut.
- The ENERGY dropping back on the strip at the drop is intended.

**The Browse genre is saved** with the patch, per machine.

**CEIL**: finger on the Master encoder, ceiling on = the line also says how much it takes off (`CEIL -1.2dB`).

## Inputs, guitar, genre pads

- **External input**: a strip that receives an input of the card (SETTINGS > "Card inputs to channels") is called "IN Audio"; on the Volume page, its line 3 shows "IN -12dB", "IN CLIP" or "IN --". **Shift + Add Effect** = INPUT view: pads 1-6 = tuner (±1.3 cents measured), row 8 = level, encoder 1 = **IN GAIN** (−∞..+24 dB, kept in the patch), Left / Right = another connected input. Full recipe: "Recipes", guitar or microphone.
- **Guitar inserts** (last family, encoder 1): GTR AMP (CLEAN / CRUNCH / LEAD, GAIN BASS MID TREBLE VOLUME, CAB and GATE inside), GTR CAB (1X12 / 2X12 / 4X12, NEAR / FAR), GTR GATE.
- **Genre pad** (hold Shift + New, rows 1-5, 35 genres: row 1 FOREST FULL-ON GOA DARKPSY HI-TECH PSYCHILL DOWNTMPO AMBIENT; 2 DUB TECHNO HRDTECHN TEKNO TRIBE HARDTEK HARDCORE ACID; 3 MENTAL ACIDCORE PROG DUBTECH HOUSE MINIMAL TRANCE TRIPHOP; 4 FUNK DISCO DNB BREAKS HIPHOP AFRO IDM WORLD; 5 JAZZ SWING CLASSIC; fixed legend, the row of the held pad): the style of the rack without generating, and the tempo of the genre (FOREST 155, FULL-ON 146, PSYCHILL 105, TECHNO 130, MENTAL 170, ACIDCORE 180…) if the tempo has not been set by hand; otherwise Tap Tempo, New still held. **Shift + Tap Tempo** = half tempo, again = double.
- **Shift + Duplicate + scene + scene**: links (the second plays the patterns of the first); without Shift: copy.
- The rack Undo also clears the staggered GENs that have not started yet; hold Shift + New is released if you leave Session.
- **Scales, encoder 8**: QUANT OUT on the sounding chord (CHORD) or on the scale (SCALE, default).

## Scenes, mutes and console, continued

**Scenes with mutes**

| Gesture (Session) | Effect |
| --- | --- |
| Hold Mute + scene | The scene stores the mutes and solos of the 16 channels; again = forgotten |
| Shift + Mute + scene | SCENE MUTES ON / OFF (with the mouse: SESSION, tab ALL, **Bring Mutes Back**) |
| Duplicate + scene | Stores the mutes too, when SCENE MUTES is ON |

The mutes come back with the scene, on its bar (by hand, chain or SENTIER); they are musical mutes. New rack: ON; a patch without this setting: OFF.

**Scene chain with two outcomes**: hold a scene on Session, **encoder 6 = B** (none, then the scenes), **encoder 7 = chance of A** (in 5 % steps; 50 % at the first B; 100 % = A alone). The draw happens at the start of the last pass. A B clears the "?".

**DICE of the rack macros**: RACK MACRO page, **New** = the macros that have targets are drawn between 5 and 95 %, on the bar (clock stopped: at once; New again = cancelled; Undo of the page = back).

**Rack crossfader** (Shift + Session strip; XL MACROS fader 8): all the machines with scenes glide to their scene B; only SENTIER does not glide.

## Test run

1. **Quick look.** Hold Scales, let go. _Expected:_ the page closes; short press = it stays.
2. **Rack style.** Session, hold Shift + New + FOREST. _Expected:_ the whole rack changes on the bar.
3. **Go back.** Hold Shift + New + row 8, pad 2. _Expected:_ the previous GEN comes back.
4. **KEEP.** Select + RACINE pad, then GEN TECHNO. _Expected:_ RACINE does not move.
5. **Prepare a scene.** Hold scene B1 + Shift + New. _Expected:_ B1 fills without starting.
6. **Undo.** _Expected:_ `UNDO rack GEN`.
7. **Genre in Browse.** FORÊT, Browse, encoder 8 DARKPSY, `? DICE`.
8. **Scale.** Scales, row 8, a scale from another page; Undo.
9. **Tuning.** Row 7 MAQAM with Shift. _Expected:_ an Arabic scale and tuning.
10. **Key memory.** Store the key on scene 1, change it, tap 1.
11. **HUMAN.** Encoder 4. _Expected:_ the rack less stiff.
12. **CUE.** Volume, Shift + Solo + BRUME button. _Expected:_ BRUME in the headphones.
13. **Boost.** Press hard on row 8 under a channel. _Expected:_ up to +6 dB as long as you press.
14. **RACK NRG.** MIX 1/2 encoder 4 ALL, Session strip. _Expected:_ all the machines rise together.
15. **EVERYBODY ON THE BAR.** Shift + Session. _Expected:_ everything realigns.
16. **Scene copy.** Duplicate + A1 + A2, change A2. _Expected:_ A1 does not change.
17. **NOTES target.** Hold Shift + New + row 7 pad 1, then rack GEN. _Expected:_ the lines change, the sounds of FORÊT, RACINE, CANOPÉE, ROSÉE, BRUME stay.
18. **Seed.** Note the `#....` of a good GEN; later hold Shift + New + encoders 1-4 on these digits, then scene + Shift + New. _Expected:_ the same GEN (if the rack is in the same state).
19. **GEN in another scene.** A1 plays; hold A3 + Shift + New. _Expected:_ nothing moves; A3 launched = all the machines new, ROSÉE and BRUME included.
20. **Copy from scene to scene.** Hold Duplicate + A2 + A6, edit RACINE in A6. _Expected:_ `SCENE A6: a copy of scene A2`; A2 untouched.
21. **Transition cancelled.** Launch a transition to A5, tap A5. _Expected:_ cancelled.
22. **Edit the target scene.** Transition to A5, hold A5 and touch a pad. _Expected:_ the build-up goes on, scene A5 is edited.
23. **Genre saved.** FORÊT's Browse, genre DARKPSY; save, reopen. _Expected:_ Browse comes back on DARKPSY.
24. **CEIL.** CEILING on, loud rack, finger on Master. _Expected:_ `CEIL -x.xdB`.
25. **Scene mutes.** Mute RACINE, hold Mute + A2; unmute RACINE; launch A2. _Expected:_ RACINE mutes on the bar.
26. **Two outcomes.** Hold A1, encoder 6 on A3, encoder 7 at 50 %, A1 chained to A2. _Expected:_ after A1, sometimes A2, sometimes A3.
27. **Groove per channel.** Volume > Device > SENDS, FORÊT channel, GROOVE MPC 58 %. _Expected:_ FORÊT swings, RACINE stays straight.
28. **DICE of the macros.** RACK MACRO, New. _Expected:_ the macros move on the bar; Undo gives them back.

## Pitfalls

- On top of Session, Volume or Scales, most buttons no longer go to the machine.
- A rack GEN, MUTATE or ANCHOR changes all the machines except those on KEEP (the screen says how many are kept).
- Duplicate + scene copies; for a link, Duplicate + Shift + scene.

## Envelope followers on Core

Volume > Device > **RETURNS 3/3 = AMP**: encoder 1 chooses AMP 1-4, 2 From (a machine, VOX, INPUT, MASTER, a bus),
3 Attack, 4 Release, 5 Gain, 6 Thresh, 7 Band, 8 Curve (the "-" curves turn down). Then **hold MOD on Volume +
pad 1-4 of row 7 + turn a return, a send or a bus setting** = this setting follows AMP n (e.g. the reverb
return dropping under the FORÊT kick, without a cable). Nothing set = nothing runs.
