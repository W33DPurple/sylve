SYLVE: machines to play live, with the mouse or an Ableton Push
===============================================================

GETTING STARTED
  You need Windows 10 or 11 (64-bit) and a processor from 2013 or newer (AVX2).
  Unzip the whole folder, then open Sylve.exe. Nothing to install.
  Windows may warn that the publisher is unknown (the program is not signed).
  No sound: SETTINGS, first two lines, choose your sound card.
  "Opened from inside its zip file", or folders missing: right click the zip, Extract all, open Sylve.exe there.
  No controller is required. Recognised: Ableton Push 1, Novation Launch Control XL 3.

YOUR FIRST SOUND, WITH THE MOUSE
  The first time, Sylve asks. "Play something now": drums, a bass, chords and a lead start together,
  and you turn what you want. "Start empty": the same machines with nothing in them.
  Five hints then show the main commands. Both come back from the session menu.
  Starting empty (pressing play gives silence):
  1. Click FORÊT on the left, then GEN on its panel, then press Space. The drums play.
  2. Click RACINE (the bass), GEN: a bass line. Again = another one. MUTATE changes a few notes only.
  3. Click CANOPÉE, GEN: chords. CHANT, GEN: a melody.
  Undo (or Ctrl+Z) takes back what you did not like. Guide.html explains every machine.

PLAYING NOTES YOURSELF: THE KEYBOARD TAB (at the bottom)
  It plays the machine shown, in the scale of the session: no wrong note.
  Computer: the four rows of letters and digits. Left and right arrows: octave. Up and down: which rows.
  Mouse: click the pads, slide from one to the next.
  MIDI keyboard: plug it in, it is found by itself and plays even when the tab is closed.
  "RECORD WHAT I PLAY" writes it into the pattern while Sylve plays.
  While the tab is open the letters play: R, L, S, A, K and G are shortcuts again when it is closed.

A PROBLEM, AN IDEA?
  FEEDBACK button at the top (or session menu > Feedback). Write, click SEND: no browser, no account.
  Your words, the version and the machine on screen go to a Google form the author reads.
  Sylve sends nothing by itself.

IF YOU HAVE VCV RACK
  On the first launch, Sylve copies your PushRack banks, if there are any.
  Your last rack: session menu > "Import my rack from VCV Rack".
  Rack and its files are never changed. Close Rack before you open Sylve:
  only one of them can hold the Push and the XL 3.

TOP        play, tempo (drag, wheel, TAP), click, session, view, REC, sound card, CPU
LEFT       one card per machine: level, share of a core, M, S, red dot = armed
           click: show it    right click: everything else
MIDDLE     the panel of the machine (right click: its menus)
           it follows the machine chosen on the Push (SETTINGS to stop that)
BOTTOM     MIXER, SOUNDS, XL AND MACROS, RECORDING, SETTINGS, KEYBOARD

SESSIONS SAVE THEMSELVES
  Press Ctrl+S once; after that the file is written every minute
  and when you close, if something changed (session menu to turn it off).
  A VCV Rack patch opened here is never overwritten: Ctrl+S puts it in Sessions.
  To go back: session menu > "Find an automatic copy".

LAUNCH CONTROL XL AND MACROS
  XL AND MACROS tab: the 8 modes, the 2 layers, what each control does.
  Click a control, then turn a setting (mouse or Push): it is learnt.
  Macros: LEARN, turn the settings you want, LEARN again to finish.  Esc stops.

THE ARRANGEMENT (key A)
  What you play is kept by itself (last 20 minutes): patterns, scenes, mutes,
  levels, macros, tempo. Replay it, or "Put everything into the song" to edit it.
  The song and the take come back with the session.

ONE MODULATION PER NOTE
  On the Push: hold MOD (Add Track) + a pad of row 5 (ENV, LFO, VEL, KEY, PRES, RND),
  let go, then turn the setting within 30 seconds. Each note has its own.
  CANOPÉE (Vector, CS-80, Poly SEM, Scanned, Terrain, TX81Z, FORMANT to OPTI, LINEAR to OMNI) and ROSÉE;
  elsewhere the screen says "not per note here". Its times: Device > MOD, then Shift + Device.

GUESTS (Turing, Chords, Keys, Steps, Chance, Grain, Keybed, Knobs)
  right click on a machine > "Add a guest": it attaches to it.

RECORDING ONE MACHINE ONLY
  right click on its card > "Record this machine only"
  or: the red dot of the machines you want, then REC: one WAV each, lined up.
  Files go to %LOCALAPPDATA%\Sylve\Recordings (can be changed).
  A machine is taken before its mixer channel; the master, as you hear it.
  "REC by itself on play": the master, from Play to ten seconds after Stop.
  Forgot to record: K catches the last minutes (5 at first, 15 at most).

KEEPING A SOUND
  SOUNDS tab > "Keep this sound": a full snapshot of the machine.

KEYS
  Space play    R record    Tab next machine    F4 whole rack
  L links    S SÈVE    A arrangement    K catch what was just played
  G freeze the machine shown (it plays in a loop and no longer computes), G again gives it back
  Ctrl+S / Ctrl+O session    Ctrl+Z undo    F11 full screen    Ctrl+wheel zoom

PUSH ENCODERS TOO FAST OR TOO SLOW
  SETTINGS > "Encoders": 80 % at first, 100 % = full speed.

IF IT CRACKLES
  SETTINGS: raise the Buffer, or set the Internal block to 64.

Files: %LOCALAPPDATA%\Sylve (Sessions, Sounds, Recordings, log.txt)
What is new: CHANGES.txt
In French: LISEZMOI-FR.txt and Guide-FR.html (the app itself is in English).
Free software under the GNU GPL version 3, with no warranty (licences folder).
Made from the code of VCV Rack, not affiliated with VCV. The instrument brands named
belong to their owners. ASIO is a trademark of Steinberg Media Technologies GmbH.
