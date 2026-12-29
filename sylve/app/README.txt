SYLVE: machines to play live, with the mouse or an Ableton Push
===============================================================

GETTING STARTED
  You need Windows 10 or 11 (64-bit) and a processor from 2013 or newer (AVX2).
  Unzip the whole folder, then open Sylve.exe. Nothing to install.
  Windows may warn that the publisher is unknown (the program is not signed).
  No sound: SETTINGS, first two lines, choose your sound card.
  "Opened from inside its zip file", or folders missing: right click the zip, Extract all, open Sylve.exe there.
  No controller is required. Recognised: Ableton Push 1, Novation Launch Control XL 3, about a hundred DJ controllers.
  Any MIDI controller can be taught (below). Push 2 and Push 3: a trial, SETTINGS > "Push 2 and 3 (trial)".

YOUR FIRST SOUND, WITH THE MOUSE
  The first time, Sylve asks. "Play something now": drums, a bass, chords and a lead start together,
  and you turn what you want. "Start empty": the same machines with nothing in them.
  Five hints then show the main commands. Both come back from the session menu.
  Starting empty (pressing play gives silence):
  1. Click FORÊT on the left, then GEN at the top of its page, then press Space. The drums play.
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

TOP        PLAY, PANIC, tempo (drag, wheel, TAP), CLICK, the key of every machine, session, FIND (a sound),
           ARRANGEMENT, SÈVE, LINKS, MACHINE / WHOLE RACK, REC, FEEDBACK, sound card, CPU
LEFT       one card per machine: level, share of a core, M, S, red dot = armed
           click: show it    right click: everything else
MIDDLE     the page of the machine: the steps at the top, the tabs on the left, eight big knobs always in sight
           it follows the machine chosen on the Push (SETTINGS to stop that)
BOTTOM     MIXER, NOTES, SOUNDS, XL AND MACROS, MIDI, RECORDING, SETTINGS, KEYBOARD
           HIDE folds it to its tabs, SHOW opens it again; its top edge is dragged

THE PAGE OF A MACHINE, THE SAME EVERYWHERE
  Click a step: it writes the last note or chord you played. Again: erased. Up to 128 steps.
  Drag a step up or down: it changes what is chosen beside the steps. Wheel: its note.
  Right click a step: a knob, an effect, repeats for that step only.
  GEN writes a pattern, MUTATE a variation of it. SETUP, the last tab: files, outputs, options.
  A knob: drag it, or turn the wheel. Double click: back to its start. Click its number: type a value.
  Right click a knob: what moves it. LINKS: choose a source, click a setting; any machine can move another.
  A file dropped on the page goes to that machine.
  The panels of before: right click the machine, on the left > "The old panels in place of the pages".

STUCK? Press H and ask in your own words: the answer lights the place to click.

THE MIXER
  To move a channel, drag the handle with its number to another place: the two channels exchange all they have.
  Up to four machines on one channel, one after the other or together, as the scenes say: tab SETUP, page OUTPUT.

SESSIONS SAVE THEMSELVES
  Press Ctrl+S once; after that the file is written every minute
  and when you close, if something changed (session menu to turn it off).
  A VCV Rack patch opened here is never overwritten: Ctrl+S puts it in Sessions.
  To go back: session menu > "Find an automatic copy".

LAUNCH CONTROL XL AND MACROS
  XL AND MACROS tab: the 8 modes, the 2 layers, what each control does.
  Click a control, then turn a setting (mouse or Push): it is learnt.
  Macros: LEARN, turn the settings you want, LEARN again to finish.  Esc stops.

ANY OTHER MIDI CONTROLLER: THE MIDI TAB (at the bottom)
  Plug it in. LEARN, turn a setting (mouse or Push), then move a knob, a fader or a button of the
  controller; or the knob first. LEARN again, or Esc, to finish.
  It takes any setting of a machine, the levels, pan, mute, solo and sends of the MIXER, the macros,
  the tempo; the four buttons of the tab give play, record and the scenes.
  A knob does not jump: the setting leaves from where it is. Right click on a control: what it sends.
  What is learnt stays for every session. The controller must send CC messages, not notes.

THE ARRANGEMENT (key A)
  What you play is kept by itself (last 20 minutes): patterns, scenes, mutes,
  levels, macros, tempo, and every knob you turn (Push, XL, mouse).
  Replay it, or "Put everything into the song" to edit it.
  Curves: each knob that moves has a line under its machine. In SONG, right click
  a machine > "Add a curve": the last knob turned comes first, then its settings, page by page.
    click          puts a point       drag a point   moves it (Shift: off the grid)
    double click   removes a point    Alt + drag     bends the line
    "Steps"        drag from left to right: one held value a step (1/4 to 1/32)
    right click    rise or fall over the zone, copy the Push loop here, remove the curve
  A knob you turn while its curve plays is yours until "Take back".
  A loop recorded on the Push waits while a curve says something of the same knob.
  The song and the take come back with the session.

AUDIO TRACKS (in the SONG of the arrangement)
  "+ Audio track", or drop a WAV or AIFF on the page: up to eight tracks.
  A file follows the tempo, its pitch kept: its tempo is read in its name (loop_128bpm.wav), else found.
  Not the right one: right click > "The file's tempo", or "The whole file lasts" 4 bars.
    drag           moves it, on the bars (Shift: on the grid chosen), to another audio track too; Ctrl copies
    its ends       pull them; past the end of the file, it loops
    its two dots   the fades
    right click    cut it in two, gain, loop, own speed, muted, another file
  To record a guitar, a voice, a synth: press the red dot of the track, choose its input ("in 1"),
  then "Record". It starts on the bar with the song; "End" stops on the next bar line, "Stop" at once.
  You hear the input only with "Hear it while its dot is red" (use headphones with a microphone).
  A track goes to a channel of the mixer ("ch 3"): its level, its sends and its effects are there.
  What you record is in a folder beside the session, "<name> sounds"; before the first Save, in "Audio tracks"
  in the folder of the recordings. A file you drop stays where it is: do not move it, or copy it beside the session first.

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

THE SONG TO A FILE, FASTER THAN IT PLAYS
  Session menu > "Write the song to a WAV", or Export in the arrangement (the song, or what you played):
  all of it with its tail, the zone chosen, or a loop cut to the bar;
  the master alone, or a file for each machine too. Same folder and format as REC.
  No sound meanwhile; leave the Push alone. Esc cancels and leaves no file.
  With Ableton Link or a MIDI clock: switch it off first.
  A film: Export in the arrangement > "A film", an MP4 with the sound and the picture of LUCIOLE.

KEEPING A SOUND
  SOUNDS tab > "Keep this sound": a full snapshot of the machine.

KEYS
  Space play    R record    Tab next machine    F4 whole rack (every machine at once; click one to open it)
  H help    P panic (silences the held notes, the echoes, the reverbs)    Ctrl+F find a sound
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
