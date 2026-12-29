# SENTIER — song mode

**What it is.** Playing a whole song without having to work the scene buttons: SENTIER chains the scenes of the rack (A1 … D8) with their lengths, repeats and ORAGE transitions; you remain free to jump, hold or loop. No sound: it asks Core for the scenes. **By genre**: the 7-minute psy track with its long breakdown, the psychill tide, the tekno set that keeps rolling.

**The song** = a series of **sections**: a scene, 1 to 64 bars, x1 to x16, an entry (`NONE`, CUT, BUILD, `BREAKDWN`, FADE over 1-16 bars, with or without an ENERGY curve). End: STOP, LOOP or NEXT. TEMPO of its own or RACK. 32 songs.

## On its page

- **Two views**: SONG (the sections of the open song, on one line) and SET (the thirty-two songs).
- **At the top**: PLAY THE SONG, HOLD, LOOP IT, PREVIOUS, NEXT, FROM THE TOP, RECORD.
- **To write the song**: take a scene in the row SCENES and drop it on the line = a new section. **+ SECTION** adds one at the end, eight bars of the last scene. A click on a scene = the chosen section plays it.
- **A section**: click = its settings; double click = go there at the next bar; drag = move it; the wheel, or a drag of its edge = its length; right click = the rest.
- **SET**: a click shows a song, a double click plays it after the section; right click = copy, clear.
- **The eight big knobs**: Scene, Bars, Repeats, Coming In, Over, Takes Out, Drum Fill, Chance.
- **The tabs**: SECTION, SONG, GEN, SETUP.
- **HOLD** keeps the current section playing. **PREVIOUS** and **NEXT** change sections. **FROM THE TOP** restarts the song. **LOOP IT** repeats it.

## The buttons

**Note**: 64 pads = sections (colour = page of the scene; the one playing pulses, the next one blinks, the edited one is bright; the pad after the last one adds one). Tap = go there on the bar (or by its transition if it fits in the section that plays; a section already requested is replaced); Shift + tap = right away; **Select + section or section held 0.4 s = edit it without going there**. Hold section + encoders: 1 SCENE, 2 BARS (in jumps), 3 REPEAT, 4 TRANSIT, 5 OVER, 6 CURVE, 7 END, 8 TEMPO. Delete + pad / Duplicate + pad + pad. Scene buttons = the 8 songs of the page (Octave = pages A-D; tap during another = after the current section; Delete / Duplicate).

Bottom button row: PLAY (again = HOLD; **Shift = PLAY SEL**, from the edited section), < SEC / SEC > (on the song that is playing; **when stopped: the edited section**), LOOP, REC (**Record too**: the scenes launched by hand are added), INSERT, CLEAR (**Delete + CLEAR**; alone, it does not clear), RESTART (**Shift = TOP NOW**).

**Device**: SECTION 1/3 (as with a held section); SECTION 2/3 GEN (1 STYLE, 2 Scenes: ALL, A, B, C, D, A-B, C-D; 3 LENGTH: PLAN, 10, 20, 30 MIN; 4 Derive; 5 Tempo: RACK / AUTO (the tempo of the rack's genre) / STY (the style's own); 8 MUTATE); SECTION 3/3 VARY (1 Out: none, KICK, BASS, KICK+BAS; 2 WHEN; 3 FILL: off, LAST 1, 2, 4; 4 Scene; 5 BARS; 6 **JUMP**); SONG (End, Tempo, LENGTH, Section, letter of the name, the letter).

**A set that renews itself**: SONG, `End` has two more endings: **EVOLVE** (the set loops and its sections are mutated on every pass) and **FRESH** (a new set of the same style on every pass). SONG, encoder 8 = **Odds**, the chance (10 to 100 %) that the chosen section is played when the set reaches it; otherwise it moves on to the next. A JUMP that returns to the start renews nothing. GEN does not give the same form every time: two GENs out of three take one to three detours (false breakdown, drop in two waves, break skipped or doubled, air before the build, short opening); the intro stays at the start, the outro at the end.

**JUMP** (VARY, encoder 6): at the end of the section, back to the chosen section (`S2: JUMP > S1 x2 at its end`); **Shift + encoder 6** = how many times (x1 to x16), then the song goes on. This is the Octatrack loop: sections 1 2 3 4, JUMP from 3 to 1 x2 = 1 2 3 1 2 3 1 2 3 4.

**Generating.** **Shift + New = a song at the tempo of the rack**; encoder 2 (TEMPO) up = the tempo of the style; Delete on TEMPO = RACK. New = MUTATE; Delete + New = back. 28 styles: TEKNO 175, HARDTEK 180, HARDCORE 190, PSY 138, FULL-ON 146, DARK 150, GOA 148, CHILL 100, AMBIENT 80, DUB 120, TRIBE 175, HRDTECHN 150, FOREST 155, HI-TECH 185, DOWNTMPO 95, PSYCHILL 105, TECHNO 130, MENTAL 170, ACIDCORE 180, CLASSIC, JAZZ, HOUSE, DNB, then **SWING** (the club form of electro swing, plus the JAZZ form), **FUNK** (vamp and chorus, the break in the middle), **DISCO** (long groove, string breakdown, doubled peak), HIPHOP 88 and IDM 120. The SWING or FUNK style of the rack finds them. Derive (GEN, encoder 4): GEN also makes derived scenes (`GEN … +2 scenes derived`): INTRO and OUTRO without RACINE, SPORE or CHANT; BREAK without FORÊT, LIANE or RACINE; AMBI without any of the five; the other machines all play in them. **Undo** of the GEN also takes back these scenes: they become empty again in each machine (the machine's own Undo gives its scene back), even if the song has played. VARY `Out` BASS cuts RACINE and SPORE. If a role leaves no machine (BREAK of a FORÊT + RACINE rack), the scene is a silence and the screen says so: `GEN … BREAK is SILENT`.

- A scene named DROP, BREAK, INTRO, BUILD, OUTRO, PEAK, GROOVE or AMBI (Session: hold scene + User) plays that part; synonyms work (words of 3 letters or fewer as whole words). Without names, BREAK and DROP still find their scene (the calmest, the hottest).
- A GEN on PLAN lasts 4 minutes at least at its style's tempo: a few passes more on the grooves, the drops and the peaks. LENGTH (GEN, encoder 3) for longer.
- A section does not take the scene of the one before when another scene suits its role; else a build lets the bass go on its last 4 bars. A BREAK whose scene has the kick cuts it (VARY `Out`).
- MUTATE always changes something, and brings very long or very short sections back towards 16 to 32 bars. GEN gives none of the last four songs again.
- **The time signature of the rack**: the bars of the sections are those of Core's time signature. LENGTH 10 / 20 / 30 MIN counts bars of that time signature (in 3/4, a bar lasts 3 beats: GEN writes more of them for the same length), and so does the song clock on the screen.

**The hand has priority**: a scene launched by hand puts the song in HOLD (PLAY resumes). HOLD, CLEAR or stopping **take back the scene SENTIER had asked for** (`SENTIER: scene A3 taken back`). During a song, ARRANGE is refused (and the other way round). The song survives the recall of a set.

## Rack style and Record

- **Follows the style of the rack**: when you choose a rack style on Session, SENTIER takes its closest style (`STYLE … (rack)`) and leaves the song in place (loading a patch does not count).
- **Record = REC**: the red button turns on REC of the bottom button row.

## Test run

You need: four or five filled scenes (A1 … A5), one named DROP.

1. **GEN.** STYLE TEKNO, Shift + New. _Expected:_ `GEN TEKNO … bars` at the tempo of the rack; `GEN TEKNO +3 scenes derived` when scenes were missing and it wrote them.
2. **Play.** PLAY. _Expected:_ the scenes chain; a BUILD leads to the drop.
3. **Jump.** Tap; Shift + tap.
4. **Edit.** Hold section, BARS 8, TRANSIT FADE.
5. **LOOP.**
6. **The hand.** Scene launched from Session. _Expected:_ HOLD.
7. **REC.** Delete + CLEAR, REC, scenes by hand, REC.
8. **MUTATE.** New; Delete + New.
9. **Name.** SONG, encoders 5 and 6.
10. **Next song.** END on NEXT.
11. **Tempo of the style.** GEN HARDCORE, encoder 2 up, PLAY. _Expected:_ 190; Delete on TEMPO = RACK.
12. **HOLD takes the scene back.** _Expected:_ `SENTIER: scene … taken back`.
13. **Not during an ARRANGE.** _Expected:_ `ARRANGE plays (Session: Record)`.
14. **Edit without going there.** Select + section 4. _Expected:_ it lights up, nothing jumps.
15. **PLAY SEL.** Clock stopped, section 3 edited, Shift + PLAY. _Expected:_ the song starts from 3.
16. **TOP NOW.** Shift + RESTART. _Expected:_ the top of the song right away.
17. **Synonyms.** A scene named BRK, GEN. _Expected:_ it serves as the breakdown.
18. **MENTAL.** STYLE MENTAL, Shift + New, encoder 2 up. _Expected:_ 170.
19. **Record.** Record instead of REC. _Expected:_ same effect.
20. **Style of the rack.** Session, rack GEN PSYCHILL. _Expected:_ SENTIER shows its closest style `(rack)`; the song is not rewritten; a nuisance in the middle of a song?
21. **JUMP.** Four sections; 3 edited, VARY encoder 6 on S1, Shift + encoder 6 on x2. _Expected:_ `S3: JUMP > S1 x2 at its end`; you hear 1 2 3 1 2 3 1 2 3 4.
22. **FUNK.** STYLE FUNK, Shift + New. _Expected:_ a vamp, a chorus, a break in the middle of the song.

## Pitfalls

- With no filled scenes, there is nothing to chain.
- CLEAR alone does not clear: Delete + CLEAR.
- GEN does not change the tempo of the rack, unless you turn TEMPO.
- On the button card, `REC=REC` means that Record does the same as REC.
- No User bank, LIVE page, FREEZE or guests.
- The rack crossfader does nothing on SENTIER (no sound).
