# LUCIOLE — the image of the music

**What it is.** An image machine: a full-screen visual that follows the music of the rack (kick, bass, ENERGY, scenes), for streaming or projection. It has no sound. It has a button in the top row, visual scenes, GENs and MUTATEs like the others. It always follows the ENERGY of the rack.

## On its page

- **Three views**: SCENES, PICTURES and LOOP. **MY IMAGES** is at the right of the first line.
- **The twenty-five scenes** are small pictures: a click chooses one, another click = its next variation, right click = laid over the other one.
- **The image, in the middle**: drag it up and down = the zoom, sideways = the twist, the wheel = the scene before or after.
- **WHAT THE MUSIC MOVES**: a grid. Drag a square = how much; click = put it or take it off; right click = what moves it. The name at the head of a line is what it listens to: click it for the list.
- **The gestures**: FLASH, INVERT, FREEZE, ZOOM, STROBE, SHAKE, NOIR and MIROIR, held; right click = it stays.
- **Where it shows**: the list SHOWN (on this page only, in a window, on the second screen), and COPY FOR OBS.
- **The eight big knobs**: Zoom, Speed, Warp, Detail, Hue, Feedback, Beat Sync, Reaction.
- **The tabs**: IMAGE, COLOR, MOTION, MOD (what it listens to), MACHINE (the screen, GEN), SETUP (the pictures, OBS).
- To mix two scenes, open **IMAGE > TWO SCENES**. Use **MOTION > LOOP** and **LOOP MIX** to feed the previous image back in.

## The buttons

**Note**: the pads set the image; the tabs (bottom row) are 1 SCENE, 2 REACT, 3 COLOR (color), 4 LIGHT (light; 2/2 MIX: a second scene), 5 MOD, 6 MOTION (movement), 7 MACHINE (1/2 IMAGE, 2/2 LINK), 8 +IMAGE (your pictures and the loop). The destinations on the screen: ZOOM, SPEED, WARP, HUE, BRIGHT, SYM, FEEDBACK, SHAKE.

| Gesture | Effect |
| --- | --- |
| ◄ ► | Previous / next visual scene |
| Row 8 | The scene; on the lit scene = its next variant (4) |
| **Shift + row 8** | The scene **behind** this pad, again = the next one, again = the first |
| Row 7, held | FLASH INVERT FREEZE ZOOM STROBE SHAKE NOIR (black) MIROIR (mirror); Shift = stays on |
| Row 6; **Shift + row 6** | The 8 palettes; the 8 behind |
| Row 5 | Symmetry, 1 to 12 |
| Rows 1-4 | What four sources of the sound move. On +IMAGE 1/7: your pictures. On +IMAGE 2/7 to 7/7: what those sources move in the loop. On LIGHT 2/2: scene B |
| New | MUTATE of the image |
| Hold New + row 1 | GEN in that style; hold New + row 3 = the 8 other styles |
| Delete + New | The anchor |
| Scene buttons | Visual scenes (press = on the bar) |
| Undo | 10 levels |
| Track, Accent, Repeat, Quantize, Record | Nothing |

GEN and MUTATE land on the bar. GEN draws a scene, a palette, a relief and a movement of the style; **MUTATE keeps the scene and the palette** and changes the rest. **REACT** says what the image reacts to; **MOD** has two pages: 1/2 CV IN (encoders 1-4 = what the MOD 1-4 jacks move, 5-8 = how much; row 8 pads 1-4 = LEARN, Delete + pad = cleared), 2/2 CV OUT (what CV OUT 1-2 give). Hold MOD (Add Track) + encoder = a route of the LFO (a one-bar sine); **Shift + MOD = the CV IN page** (LUCIOLE has no LFO page; the screen says so: `Shift+MOD = CV IN`).

On the Push, the MACHINE tab has CAPTURE and the screen (`Screen`; on the page of the machine, **Shown**). No dedicated channel on the Launch Control XL (LEARN only).

## The 25 scenes

Each pad of row 8 carries three scenes, the first one four. Hold Shift: the screen writes the name of the one that would come. Each has 4 variants.

| Pad | Alone | Shift | Shift again | What you see behind |
| --- | --- | --- | --- | --- |
| 1 | MANDEL | BULBE | KALEIDO, then IMAGE | fractals in 3D; a kaleidoscope: leaves, flower, feathers, stained glass; your pictures |
| 2 | JULIA | ATTRACT | CHLADNI | attractors made of points; the sand of a vibrating plate, on the note played |
| 3 | TUNNEL | GROTTE | GRILLE | a cave, crystals, stalactites; the retro floor and its sun |
| 4 | MYCELIUM | CHAMPIS | CORAIL | a field of mushrooms; a growing reaction-diffusion |
| 5 | LUCIOLES | ETOILES | CELLULE | nebula, jump, galaxy, constellation; cells |
| 6 | SPECTRE | SCOPE | DUNES | the XY oscilloscope of the sound; the last seconds of the spectrum as ridges |
| 7 | PLASMA | ENCRE | MOIRE | ink in water, pushed by the hits; crossing line patterns |
| 8 | FOUGERE | SOUSBOIS | GLITCH | a forest in the mist, the moon; breaking pixels |

LUCIOLES has four nights, one per variant: the moon, a big low moon, an aurora, a crescent over a dense wood.

Each hit has its role: the **kick** pushes or launches a wave, the **snare** lights up lines, the **hi-hat** makes sparks, the **build-up** tightens, the **drop** opens.

## Your pictures, the loop, two scenes (+IMAGE and LIGHT 2/2)

- **Pictures.** Drop PNG or JPG files, or a folder, on the page (or, in the view PICTURES, click an empty place): 32 at most. The session keeps where they are; one that is missing or damaged is named, and the others go on.
- **+IMAGE 1/7.** Rows 1-4 = the pictures; the lit one again = the scene IMAGE (4 variants: alive, kaleidoscope, city, strips). `NextOn` = what goes to the next one: HAND, 1/2 BEAT to 4 BARS, KICK, SNARE, DROP. `ImgFade` = the time between two. In every scene: `ImgLoop` = the picture feeds the loop, `ImgWarp` = it bends the scene, `ImgTint` = it colors it, `ImgPal` = the palette comes from it.
- **The loop, 2/7 and 3/7.** The image goes back into itself. `Feedbck` = how much; `LpZoom`, `LpTurn`, `LpX`, `LpY` = where it goes; `LpWarp` = its own light bends it; `LpEcho` = the image of 1/4 to 2 beats ago; `LpEdge` = past the edges; `LpMix` = how the scene lies on it (MAX, ADD, SCREEN, DIFFER, KEY); `LpHue`, `LpSat`, `LpSharp` = its colors, blur or lines; `LpHold` = it lives on by itself; `LpIn` = how much of the scene enters; `LpSym` = its folds.
- **4/7 to 7/7.** What the sound moves in the loop: tap a pad of rows 1-4, or hold it and turn an encoder for the amount.
- **LIGHT 2/2, two scenes at once.** Rows 1-4 = scene B, the lit one again = its variant, the last pad = off. `A > B` = the fade, `AB Mix` = how they mix (MASK: A only in the lights of B; BEND: B seen through A; COLOR: the light of A, the colors of B), `AB Move` = what moves the fade: HAND, BEAT to SLOW, KICK, SNARE, BASS, RISE.
- **GEN** draws all of this too, with your pictures when there are some; **MUTATE** moves two or three things of it. On its page, the same controls are in the tab IMAGE, pages TWO SCENES and PICTURES, and in the tab MOTION, pages LOOP and LOOP MIX.

## LIGHT and LINK

- **LIGHT** (tab 4): `Glow` = the halo, `Relief`, `LpZoom` and `LpTurn` = the trails that move forward and turn (the loop), `Prism` = the colors separating, `Grain`, `Fade` and `Transit` = the time and the way of going from one scene to another (FADE, MELT, ZOOM, IRIS, PIXEL, RANDOM).
- **LINK** (MACHINE tab, 2/2): `Follow` = a machine of the rack. Its hits become the kick of the image and its note chooses the color, plus the figure of CHLADNI; `FolwAmt` = how much. For FORET, it is its real kick. REACT has four more sources: MACHINE, NOTE, DROP, ENERGY.
- `RackScn`: when the rack launches a scene where LUCIOLE has nothing, OFF = nothing, SCENE = a visual scene of its own, GEN = an image of its own. The same rack scene always gives the same one. An old set opens on OFF.
- `Screen`: WINDOW = the image in a window, SCREEN 2 = full screen on the second screen. Escape or double-click closes it.
- **In OBS, without a window** (Sylve): **COPY FOR OBS**, on its page, copies the address; or tab SETUP, page SOUND, **Copy Its Address**. In OBS: Sources, **+**, **Browser**, paste it in URL, width 1920, height 1080. The second address (**Copy It, See-Through**, on the same page) lays the image over the rest: its black is see-through. The image has the size you give there, at the pace of Sylve's window (**Screen** in the settings, 60 fps for a smooth stream). It goes on when Sylve is behind other windows. Nothing leaves this computer.
- **A film** (Sylve): in the ARRANGEMENT, **Export**, then **A film**: an MP4 with the sound and the image, 60 images a second, wide or upright for a short. The zone chosen, the song, or what you just played. Its sound alone (WAV) stays beside.
- **Rack paused**: no more beat. The image keeps moving gently and reacts only to the sound it still hears.
- `Quality`: AUTO lowers the detail by itself when the graphics card goes over its time; FULL, HALF, LOW fix it.

## Test run

Before you start: a rack that is playing, the LUCIOLE window visible.

1. **It follows.** Let it play. _Expected:_ the image pulses on the kick.
2. **MUTATE.** New, wait for the bar. _Expected:_ the image varies on the bar.
3. **GEN.** Hold New + pad 1 of row 1. _Expected:_ a new image.
4. **Anchor.** Delete + New. _Expected:_ back.
5. **Scenes.** ◄ ►. _Expected:_ previous / next visual scene.
6. **REACT.** Tab 2, change the source. _Expected:_ the image reacts to something else (the bass rather than the kick).
7. **ENERGY.** Session strip upward. _Expected:_ the image gets restless.
8. **Dead buttons.** Track, Repeat. _Expected:_ nothing.
9. **GEN in another scene.** Session, hold a scene that is not playing + Shift + New. _Expected:_ the image does not change; the scene, once launched, has its new image.
10. **Crossfader.** A scene B set; Session, Shift + strip from bottom to top. _Expected:_ the image glides to B; the stepped settings change halfway.

11. **A scene from behind.** Hold Shift: read the names on the screen; Shift + pad 8 of row 8. _Expected:_ SOUSBOIS fades in, pad 8 pulses.
12. **CHLADNI follows the bass.** Shift + pad 2 twice; MACHINE 2/2, `Follow` RACINE. _Expected:_ the figure changes when the note changes.
13. **The real kick.** `Follow` FORET. _Expected:_ the image strikes on FORÊT's kick, no longer on that of the other machines.
14. **A picture.** Drop a JPG on the page; +IMAGE, tap its pad twice. _Expected:_ the scene IMAGE shows it, the kick pushes it.
15. **Two scenes.** LIGHT 2/2, tap a pad of rows 1-4, turn `A > B`. _Expected:_ from one scene to the other, both in the middle.
16. **Second screen.** `Screen` SCREEN 2. _Expected:_ the image in full screen, with no buttons; Escape closes it.

## Pitfalls

- The first time a 3D scene appears can take half a second: the card prepares it, the old one stays on the screen.

- Shift + MOD opens CV IN, not an LFO page as on the other machines.
- A rack GEN in a scene that is not playing also writes LUCIOLE's scene; Duplicate + scene + another scene makes a real copy of it.
- **Rack crossfader** (Session, Shift + strip, or XL MACROS fader 8): the image glides to its scene B instead of cutting on the bar.
