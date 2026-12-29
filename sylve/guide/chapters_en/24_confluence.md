# CONFLUENCE — the DJ table

**What it is.** Four decks and their mixer. It plays music files (WAV, AIFF, MP3, FLAC, OGG, M4A), finds their tempo, their beats, their key and their loudness, and keeps them in step with each other and with your session. **Your session has its own strip in the mixer**, between the decks: you go from a finished track to the machines you play, and back.

**For it to act**: add it from the list of machines, choose it: its page takes the whole window. It has its own channel of Core like the other machines, and goes through ORAGE and ÉCORCE with them. The files stay where they are and are never changed: what is found or set by hand (tempo, cues, stars, lists) is kept apart, in the folder `Confluence` of your Sylve folder.

## The page

Click **2 decks** or **4 decks** to change the number of decks shown.

**The pictures that run** (top): one line a deck, the red line in the middle is what you hear. Low sounds in the colour of the deck, high ones nearly white. Red marks are the bars. Take a picture with the mouse: you hold the record. The wheel shows more or less of it.

**A deck**: its letter (click: the menu of the deck), the title, the tempo as it plays, the key, the time left. Click in the whole picture to go there. Then:

| Button | What it does |
| --- | --- |
| CUE | Stopped: puts the main cue here and plays while it is held. Playing: back to the cue, stopped |
| PLAY | Starts, stops. `Start` in the top bar: at once, on the next beat, on the next bar |
| SYNC | The deck takes the common tempo and stays on its beat |
| ‹ loop 4 › | The loop: half as long, on or off, twice as long |
| ‹‹ 4 ›› | Jumps back or on by that many beats, always in step |
| 1 to 8 | The cues: an empty one keeps this place, a full one goes there. Right click: its name, or take it away |
| VOICE DRUMS BASS REST | The parts of the piece, once it is taken apart (below): click cuts or gives back, slide sideways sets the level, right click leaves that one alone (again: all of them) |
| notes | What the piece plays, as MIDI (below) |
| ROLL | Held: a short loop. Let go: the piece is where it would have been. `back`: the same, backwards |
| EFFECT | One of Sylve's effects on this deck, after its volume |
| KEY | KEY LOCK (the tempo leaves the pitch alone), the key by semitones, MATCH KEY: the smallest change that agrees with the other deck |
| GRID | When the beats found are not the right ones: BAR HERE, shift, half, twice |

The slider at the right is the tempo by hand: ±4, 8, 16 or 50 %. The menu of the deck changes the range, and has QUANTIZE and SLIP.

**The mixer**: for each deck Gain, High, Mid, Low (all the way down, the band is gone; right click cuts it at once), Filter (left: only the lows; right: only the highs), the volume with its meter, the headphones, the side of the crossfader. In the middle, SESSION: the same for everything the other machines play.

**The files** (bottom). **Big list** gives them the place of the decks, **Decks** brings these back. In a low window the list is one line: it opens by itself when you search or turn the browse knob of a DJ controller, and closes when a piece is taken. **+ Add a folder**: it is read, then listened to in the background. Or drop files on a deck. The search reads names, and more:

| You write | You get |
| --- | --- |
| `bpm:138-144` | between two tempos |
| `key:8A` or `key:Am` | the key |
| `genre:psy`, `artist:x`, `year:2015-2020` | what the file says of itself |
| `stars:4` | four stars and more |
| `new`, `unplayed` | added in the last thirty days; never played |
| `-word` | without that word |

**What mixes now** sorts everything by how well it follows what plays: the tempo, the key, how hard it hits. Click a column to sort by it. Drag a line onto a deck, or double click: the first free deck. Right click: stars, lists, the key, the tempo twice or half. **Genres…** shows one genre. **+ Keep this search** makes a list of what is in the search box: it fills itself when files come. The number at the top right counts the files not listened to yet: a click makes them wait. They wait by themselves while a deck plays and the computer is busy. **From Traktor, rekordbox, M3U** brings your lists, cues and grids.

## The stems

A piece can be taken apart into four: the voice, the drums, the bass, and the rest. Cut the drums of one deck and put those of the other under it, keep a voice alone over your session, take the bass out before yours comes in.

**The first time**, press `Stems: voice, drums, bass, rest…` on the deck. Sylve needs a model that is not part of it: Spleeter, made and given away by Deezer. It takes it from Deezer's page (github.com), 146 MB, once. If the line drops, it goes on from where it was. If you have the file `4stems.tar.gz` already, choose it.

**Then**: **Stems: take this piece apart** takes the piece of the deck apart, or right click on a piece of the list. On a recent computer, a piece of six minutes takes some ten seconds. Others can wait in line; it goes on while you play, and stops by itself when the sound needs the computer. The parts are kept on your disk (about 50 MB a piece, `Confluence/Stems`), so it is done once. Four small bars after a title in the list say that a piece has them. Right click, `Throw its stems away`, gives the room back.

All four open, you hear the piece itself, to the last bit: nothing is lost by taking it apart. A cut takes 5 ms. Tempo, KEY LOCK, loops, record and effects act on the parts as on the piece. A new piece on the deck starts with its four parts open.

What to expect: each part keeps a little of the others, a part played alone lets you hear it, a mix hides most of it. The model is from 2019 and hears nothing above 11 kHz: there, Sylve shares the sound between the parts from what they do just below.

## The notes

`notes`, beside the stems, listens to what a piece plays:

- **Into the steps of a machine**: 1, 2 or 4 bars, from the start of the loop if there is one, else from the bar that plays. The bass into RACINE, the rest into CANOPÉE, the drums on the kick, snare and hats of FORÊT. The notes are moved into the range of the machine, and follow the key of the deck. `Undo` of that machine takes them back.
- **To a MIDI file**: the whole piece, a track a part, with its tempo and its bars. As played, or on the sixteenths.

A piece not taken apart is heard as one thing: say if it is a melody, a bass line or a drum beat. It works for a loop or a single sound too, but on a full mix the notes of everything fall together: take it apart first.

The bass is one note at a time. Drums are kick, snare (claps too), closed and open hats; a fill on the toms goes to the nearest of them, and a snare with a lot of hiss gets a closed hat with it. Bends and slides are not written. A voice is the hardest: listen, then correct.

## The clock

While the session plays, it is the clock: a deck in SYNC takes its tempo and lands on its bars. `Tempo: the deck` turns it round: the session follows the deck that leads. When the session does not play, the deck that has been playing the longest leads the others. If it stops, the tempo stays.

## The headphones

The button with the headphones on a strip sends it to the headphones of Core (`Settings`, sound card outputs 3-4). `Cue / mix` goes from what you prepare to what everyone hears. With a card of two outputs only, **Decks left, mix right** or **SPLIT** (page TABLE on the Push): the cue on the left, the mix on the right, in both ears of the same output.

## The Push

| Row | Left half: deck A, right half: deck B |
| --- | --- |
| 8, 7 | The cues. Delete + a pad: taken away |
| 6 | Rolls: 1/8, 1/4, 1/2, 1 beat |
| 5 | The loop: half, on, twice; backwards while held |
| 4 | Jump back, on; hold back, push |
| 3 | Low, mid, high cut out; the effect |
| 2 | SYNC, KEY LOCK, SLIP, load the piece chosen |
| 1 | CUE, PLAY, the headphones, this deck under the encoders |

On the page STEMS: row 3 is the voice, the drums, the bass and the rest of the deck, cut or back; row 4, that one alone. The encoders are their levels, 1-4 the left deck, 5-8 the right one. If the piece is not taken apart yet, any of these pads asks for it.

**Octave ▲ ▼** goes to C and D. **Scenes 1-4** choose the deck of the encoders and of the strip, **5-8** the headphones. **The strip is the record**: touch it, the deck is in your finger; with Shift you only push it. **Browse**: the pieces, best first; encoder 1 goes through them, the bottom row loads.

Pages: DECK, EQ, MIX, FX (two pages), LOOP, SESSION, TABLE, STEMS. In Note, the encoders are the four volumes, the crossfader, its curve and the headphones.

## The Launch Control XL

Mode **9 DECKS** (page XL, or **Controller > Launch Control XL: the mixer of the decks**). Columns 1 to 4 are the decks, 5 the session: High, Mid, Low, and their volumes on the faders. Columns 6-8: the filters, the level, the headphones. Fader 8 is the crossfader, 6 and 7 the tempo of A and B. Buttons: the headphones, below the lows cut out; 6 and 7 SYNC and KEY LOCK of A and B.

Its second plane (`Device`, held or tapped: page XL): row 1 the gains; row 2 the key of the four decks, then the voice, drums, bass and rest of A; row 3 the resonances, then the same four of B. The bottom row of buttons cuts them: A at the left, B at the right.

## A DJ controller

Plug it in: about a hundred models are known by their name (Pioneer DDJ, Numark, Hercules, Denon, Reloop, Roland, Behringer, Vestax…), from the mappings of the free software Mixxx. Its name lights up in the top bar. Play, cue, sync, platters, tempo, volumes, bands, cues, loops and lights do what they say. The controllers that speak HID only (Traktor S2, S4) are not heard.

Click its name: say which model it is when it has another name, turn its tempo faders round, or **teach** it: choose what a control must do, then touch it. That works with any MIDI controller.

## Test run

1. **Two pieces.** Add a folder, drag a line on A, another on B. _Expected:_ the title, the tempo, the picture.
2. **In step.** PLAY on A, SYNC on B, PLAY on B. _Expected:_ the red marks of the bars are under each other.
3. **A passage.** Low of B all the way down, its volume up; then cut the low of A while you open that of B.
4. **The session comes in.** `Start the session`: it starts on the bar of the deck. Volume of SESSION up, that of the decks down.
5. **Stems.** `Stems` on A, wait for the four names on the deck, cut DRUMS of A while B plays its own. _Expected:_ one drum kit, two pieces.
6. **Headphones.** The headphones on C, a piece on C: only you hear it.
