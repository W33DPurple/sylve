# Playing live — sets, sync, recording

**What it is.** Core's **SETS** page: keep the whole rack, go from one set to another without stopping the music, play with Ableton Live or a MIDI machine, record to WAV. Session, then **User** (User again = back; Note closes). **A set = the whole rack** (patterns, sounds, MOD, LIVE, inserts, all of Core), **except RÉCOLTE** (`RECOLTE keeps its loops`). Advice: **two songs per set** (one in scenes A-B, the other in C-D), and one set per pair of songs.

## The buttons

| Row of pads               | Role                                                                                                       |
| ------------------------- | ---------------------------------------------------------------------------------------------------------- |
| Top 4                     | 32 sets                                                                                                    |
| 4th from the bottom       | QUANT: NOW, BEAT, 1 BAR, 2, 4, 8, 16 BARS (encoder 1)                                                      |
| 3rd                       | SYNC: OFF, LEAD, FOLLOW, LINK (encoder 2)                                                                  |
| 2nd                       | REC: 1 = record, 2 = STEMS, 3 / 4 = 24 bits / 32 float                                                     |
| 1st (bottom)              | Pads 1-5 = **SONG RAMP** (how long the move from one set to the next takes); pad 8 = **LAUNCH ON RELEASE** |
| Button row above the pads | **HOLD ON SET**                                                                                            |

| Gesture                                   | Effect                                                                                    |
| ----------------------------------------- | ----------------------------------------------------------------------------------------- |
| Duplicate + pad                           | Kept (`SET 03 SAVED`); a set already in use asks for a 2nd press within 2 s               |
| Pad                                       | Arrives on QUANT (blinks; again = cancelled; the set that is playing: 2nd press = reload) |
| Shift + pad / Delete + pad / Select + pad | Right away / deleted (`.trash`) / its name                                                |
| Record (on SETS)                          | Record                                                                                    |
| **Hold Delete + hold Stop 1 s**           | **PANIC**: everything goes silent                                                         |

The screen: `> SET 05 in 1.3`, `REC 02:31`, `LINK 128.0 2p`, `FOLLOW 127.9`; Session shows the countdown of the set that is waiting. From 70 % processor, an indicator `CPU xx% NAME` tells you which machine costs the most. **Nothing stops** when a set arrives: clock, recording, sync, Master volume carry on; Undo is not emptied.

**On the Session side, for playing live**: hold scene + User + button row above the pads = a role name (INTRO, GROOVE, BUILD, DROP, BREAK, PEAK, OUTRO, AMBI: SENTIER uses them); Duplicate + scene = a real copy (Duplicate + Shift + scene = a link). With the Launch Control XL: Device + bottom button = FORÊT tracks; side Solo + bottom button = a scene of the rack (XL chapter).

## Playing with others

- **LINK**: tempo and bar shared with Live; Play waits for Link's bar; Core joins the bar by speeding up or slowing down (25 % at most). Windows may ask for network permission.
- **FOLLOW**: Core follows a MIDI clock. **LEAD**: Core sends it. With the mouse: PUSH CORE, tab TEMPO, page CLOCK chooses who leads; tab SETUP, page PUSH + CLOCK chooses the MIDI ports.

## Recording

Red pad (or Record on SETS): a dated WAV in `%LOCALAPPDATA%\Sylve\PushRack\recordings`; **STEMS** = one WAV per machine and per return, same length. A file is never overwritten. The song of the ARRANGEMENT is written to a file faster than it plays: see “The song to a file” in “Play with the mouse”.

## The arrangement and its curves

In Sylve, key **A**. **WHAT I PLAY** keeps the last 20 minutes by itself: patterns, scenes, mutes, levels, macros, tempo, and **every knob you turn**, on the Push, the Launch Control XL or a page. Each knob that moved has a line of its own under its machine; the small arrow beside the machine's name folds them. Click **Put everything into the song**, or drag a range and click **Put the zone into the song**. Edit it in **SONG**. Select bars and click **Loop** to repeat them. **Replay** starts playback.

- **Add a curve**: right click a machine. The last knob you turned comes first, then all its settings page by page, then its level. In an empty song you get 8 bars to start with. Right click SCENES or TEMPO for a macro.
- **Lines**: a click puts a point, a double click removes it, a drag moves it (on the grid chosen, Shift: anywhere). Alt + drag bends the line; choose **Straight**, **Slow, fast**, **Fast, slow** or **Held** under **TO THE NEXT POINT**.
- **Steps**: drag from left to right and each step of the grid (1/4, 1/8, 1/16, 1/32) holds the value you draw; drag inside one step to change its height.
- **Over a zone** (drag on empty space to choose it): Rise, Fall, The value now, Fewer points, and the same Copy, Paste and Repeat as the blocks. A block you move takes the curves of its machine with it.
- **Where a curve says nothing**, the knob is left alone: the pattern plays with its own sound. "What I play" stops a curve by itself when another pattern brings its own value.
- **The hand wins**: turn a knob whose curve plays and it is yours, "by hand", until **Take back**.
- **Loops of the Push** (Record or Automation) stay as they are, but wait while a curve says something of the same knob. "Copy the Push loop here" writes the loop into the curve.

## The audio tracks

In the **SONG** of the arrangement, up to eight tracks of sound files among the machines. **+ Audio track**, or drop a WAV or an AIFF on the page: on an audio track it lands there, elsewhere it makes a track.

- **It follows the tempo**, its pitch kept, even while the tempo is turned or drawn as a curve. Its own tempo is read in its name (`loop_128bpm.wav`), else found by ear; with none found, it plays as it is at the tempo of the song. Wrong by half, or not the right one: right click, **The file's tempo**, or say that the whole file lasts 4 bars. **Follow the tempo** off: it runs at its own speed from where it starts.
- **Move** it by dragging: on the bars, with Shift on the grid chosen, to another audio track too. Ctrl copies. **Its ends** are pulled; past the end of the file it loops. **The two dots** at the top, when the mouse is on it, are the fades.
- **Right click** a piece: cut it in two there, gain, loop, muted, another file in its place. Ctrl+E cuts at the white line. Copy, Paste, Repeat, Remove the bars and a zone dragged over several tracks take the sounds with the machines; a scene takes them too (Alt: the scene alone).
- **Record** a guitar, a voice, another synth: press the red dot of the track, choose its input (**in 1**, or two for stereo), then **● Record**. It starts on the bar with the song, past its end if need be. **● End** stops on the next bar line, **Stop** at once. Several tracks at the same time if several dots are red. The delay of the card is taken out; still late or early: **What is recorded comes**, in the same menu.
- **To hear yourself**: use the card's own monitoring, or **Hear it while its dot is red** (with a microphone, headphones: speakers would howl).
- **Its channel** (**ch 3**) is one of the 16 of the mixer: level, sends, effects. By default the first one with nobody on it; on the channel of a machine, the two are heard together.
- **The files**: what you record is in a folder beside the session, `<name> sounds`, and follows it with Save as. Before the first Save it is in `Audio tracks`, in the folder of the recordings. A file you drop stays where it is. When one is missing, its piece turns red and keeps its place: put the file back, or choose another one.

## What PANIC empties

- **PANIC** (hold Delete + hold Stop 1 s): besides the silence, Core empties its returns and inserts, each machine its tails (FORÊT, RACINE, SPORE, BRUME, CANOPÉE, ROSÉE, ATELIER, ÉPINE, RÉCOLTE), ORAGE lets go of what HOLD was latching. Play brings back no endless tail. Nothing saved is touched.

## Test run

1. **Keep.** Duplicate + SET 01. _Expected:_ `SET 01 SAVED`.
2. **Second set.** Another song, Duplicate + SET 02.
3. **Recall.** SET 01. _Expected:_ switches on the bar, without stopping.
4. **QUANT.** 8 BARS, SET 02; tap again = cancelled.
5. **Name.** Select + SET 01.
6. **Record.** STEMS, then pad 1.
7. **LINK.** _Expected:_ `LINK 128.0 1p`; the Push tempo changes Live's.
8. **RÉCOLTE in the sets.** _Expected:_ `RECOLTE keeps its loops`.
9. **PANIC.** Hold Delete + hold Stop 1 s. _Expected:_ immediate silence.
10. **SONG RAMP.** Pad 3 of the bottom row, SET 01. _Expected:_ the move is spread out instead of landing at once.
11. **LAUNCH ON RELEASE.** Bottom pad 8, hold SET 02, release. _Expected:_ the set starts on release.
12. **Scene role.** Session, hold scene + User + DROP button. _Expected:_ the scene is called DROP.
13. **CPU indicator.** Load the rack heavily (eight BRUME layers). _Expected:_ `CPU xx% BRUME`.
14. **Countdown.** QUANT 8 BARS, SET 02, go back to Session. _Expected:_ the countdown is shown.
15. **PANIC and tails.** A long echo on RACINE, ORAGE FREEZE latched, Nebula on BRUME; PANIC, then Play. _Expected:_ silence, no tail on Play.

## Pitfalls

- Save a set from the rack where it will be played.
- The set arrives a few ticks before the bar.
- No Undo for the recall: recall the previous set with its pad.
