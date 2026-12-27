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
- **FOLLOW**: Core follows a MIDI clock. **LEAD**: Core sends it. Ports: right click on Core > SYNC.

## Recording

Red pad (or Record on SETS): a dated WAV in `%LOCALAPPDATA%\Sylve\PushRack\recordings`; **STEMS** = one WAV per machine and per return, same length. A file is never overwritten.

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
