// What the buttons and the settings of a page do on the real machine, and where the state of a setting is read. Loaded
// before pont.js. Every way here is checked against the code by maquettes/clic_droit.py actes: do not add one without it.
//
// ACTES: machine (`all`: every one) -> id of a button of SETUP, "SOUNDS/<line>", "PATTERN/<line>", "WHO/<line>" or the name
// of a button -> what it does; " || " = else, the first that works.
//   press:GEN      a button of the panel                    line:A > B     a line of the right-click menu
//   open:A         the lines under A, in a list of the page  pattern:copy   the whole pattern (copy, paste, double, clear)
//   track:copy     the pattern of the element shown          scene:clear    the scene that plays (copy, paste, clear)
//   freeze:4       its loop in the place of the machine, 4 bars; 0 = alive again
//   on:A, off:A    a line with a check, clicked only when it is not so yet
//   all8:A * > B   the same line for 1 to 8 in the place of the *
//   gen:GEN        the machine makes a new one, or gen:MUTATE a near one (Instrument::askRack), when no panel button does it
//   cell:KEY       a button among the settings of the machine (core/AppMore.hpp)
//   do:VERB words  a word of the machine itself (appcore::Does, appDo of its widget), on the element shown
// A way may begin with a door, another menu than its right click: "app:" the menu of its name in Sylve (Shell.cpp,
// machineMenu), "core:" the right click of PUSH CORE, "panel:USER > " what that button of its panel opens, "sound:" the
// menu of the sound of a track of FORET (voiceMenu), "section 3:" and "song 1:" those of SENTIER, "source 2:" the one of a
// source of SEVE; the number is the element, 1...
// Between { }: {n} the element shown, 1..; {song} the song shown; {tranche} the slice played last; {A|B} one word for each element; {SuKit} the words of that setting;
// {SuTakes:a|b} one word for each of its positions. A setting that has one is read after it changed.
const ACTES_DIT = "What was just played, the order of the steps > ", ACTES_GARDE = "line:panel:USER > Save || press:USER", ACTES_ACCORD = "Tuning (micro-tonality)";
const ACTES = {
  all: {
    Player: "cell:HUMAN_NEW",
    SuKeep: "line:app:Keep this sound", "SOUNDS/Keep this one": "line:app:Keep this sound",
    SuMine: "line:app:Its sounds, in a list", "SOUNDS/Mine": "line:app:Its sounds, in a list", "SOUNDS/Browse": "line:app:Its sounds, in a list",
    SuHelp: "line:app:Help, with examples to try", SuFind: "line:Find a sound...",
    SuDup: "line:Duplicate", SuFact: "line:Initialize", SuGone: "line:app:Remove the machine",
    SuHush: "line:app:Silence it now", SuAlone: "line:app:Record this machine only", SuAdd: "line:app:Add a guest > {SuGuest}",
    SuFreeze: "freeze:{SuFreeze:0|1|2|4|8|16}",
    SuScale: "line:core:" + ACTES_ACCORD + " > {SuScale:Equal|Just|Just|Just|EDO|EDO|EDO|Maqam|Maqam|Maqam|Maqam|Maqam|Makam|Makam|Makam|Raga|Raga|Raga|Raga|Raga|Raga|Gamelan|Gamelan} > {SuScale}",
    SuScl: "line:core:" + ACTES_ACCORD + " > Open the Scales folder", SuScls: "line:core:" + ACTES_ACCORD + " > Rescan",
    "Keep what I just played": "line:app:" + ACTES_DIT + "Keep what I just played", "Write down what chance chose": "line:app:" + ACTES_DIT + "Write down what chance chose",
    "PATTERN/Copy": "pattern:copy", "PATTERN/Paste": "pattern:paste", "PATTERN/Double": "pattern:double", "PATTERN/Clear": "pattern:clear",
  },
  foret: {
    SuGenOne: "line:panel:STYLE > GEN track {n}",
    SuKeep: ACTES_GARDE, SuMine: "press:USER", "SOUNDS/Keep this one": ACTES_GARDE, "SOUNDS/Mine": "press:USER", "SOUNDS/Browse": "press:KIT",
    "SOUNDS/Start again": "line:Factory kit (sound only) > BREAKS/DNB > INIT",
    SuLoad: "line:Factory kit ({SuTakes:sound and pattern|sound only}) > {SuFam} > {SuKit}", SuScan: "line:Rescan samples",
    SuKeepV: "line:sound {n}:Save this sound", SuFile: "line:sound {n}:Load a sample file", SuFind: "line:sound {n}:Find a sound...",
    SuTune: "line:sound {n}:Tune the sample", SuBare: "open:sound {n}:The voice alone", SuVideP: "line:sound {n}:EMPTY",
  },
  racine: {
    SuKeep: ACTES_GARDE, SuMine: "press:USER", "SOUNDS/Keep this one": ACTES_GARDE, "SOUNDS/Mine": "press:USER", "SOUNDS/Browse": "press:PATCH", "SOUNDS/Start again": "press:FAM INIT",
    "PATTERN/Quantize": "press:QUANT", "PATTERN/Play a ready-made line...": "press:LINES", "PATTERN/Stop that line": "press:STOP", "PATTERN/Write that line in the pattern": "press:COPY", "PATTERN/That line comes in on the beat, or the bar": "press:SYNC",
    SuLoad: "line:{SuTakes:Factory patch|Factory patch with its line} > {SuBank}  (", SuInit: "press:FAM INIT", SuCopy: "press:{A>B|B>A}", SuSwap: "line:The two sounds change places",
    SuTable: "line:Wavetables > Factory wavetables > {SuTable:01|02|03|04|05|06|07|08|09|10|11|12} > for sound {A|B}",
    SuWav: "line:Wavetables > USER {SuSlot} > Load a WAV...", SuVide: "line:Wavetables > USER {SuSlot} > Empty this slot",
  },
  canopee: {
    SuKeep: ACTES_GARDE, SuMine: "press:USER", "SOUNDS/Keep this one": ACTES_GARDE, "SOUNDS/Mine": "press:USER", "SOUNDS/Start again": "line:Init (the starting sound",
    SuInit: "line:Init (the starting sound", SuCopy: "press:{S1>S2|S2>S1}", SuSwap: "line:The two sounds change places", SuSolo: "press:SOLO", SuMute: "press:MUTE", SuWav: "line:SOUND {n}: load a WAV into GRAINS", SuPhrase: "do:phrase {SuPhrase}", SuWords: "do:words {SuPhrase}",
    SuSave: "line:Preset > Save as", SuOpen: "line:Preset > Open", Quantize: "line:app:" + ACTES_DIT + "Put it on the grid",
  },
  chant: {
    SuKeep: ACTES_GARDE, SuMine: "press:USER", SuLoad: "line:Factory phrase > {SuPhr}", SuCopyP: "line:Copy the phrase", SuPasteP: "line:Paste a phrase copied from CHANT",
    SuMidi: "line:Save the phrase as a MIDI file", "PATTERN/Quantize": "press:QUANT",
  },
  rosee: {
    SuKeep: ACTES_GARDE, SuMine: "press:USER", "SOUNDS/Keep this climate": ACTES_GARDE, "SOUNDS/My climates": "press:USER",
    GEN: "gen:GEN || press:NEW ALL", MUTATE: "gen:MUTATE || press:NEW", "PATTERN/Another seed for this voice": "do:seed", "PATTERN/Another seed for every voice": "do:seeds", "PATTERN/Double its steps": "do:double",
    "PATTERN/Copy it to the next voice": "do:copy", "PATTERN/Its last bar into its steps": "do:caught", "PATTERN/Clear its steps": "do:clear",
  },
  brume: {
    SuKeep: ACTES_GARDE, SuMine: "press:USER", "SOUNDS/Keep this one": ACTES_GARDE, "SOUNDS/My atmospheres": "press:USER",
    SuWav: "line:Grains: load a WAV", SuLive: "line:Grains: back to the living capture",
    GEN: "do:gen", "PATTERN/A new chord": "press:CHORD", "PATTERN/Clear its notes": "press:CLEAR", "PATTERN/Empty it: silent": "line:panel:SOUND > EMPTY || press:SOUND",
    "PATTERN/Copy it to the next layer": "do:tonext",
    "PATTERN/Back to the sound before MUTATE": "press:ANCHOR", "PATTERN/Grains: load a WAV": "line:Grains: load a WAV", "PATTERN/Grains: back to what it hears": "line:Grains: back to the living capture",
  },
  liane: {
    SuKeep: "press:SAVE", SuMine: "open:Load from the bank", "SOUNDS/Keep this sound": "press:SAVE", "SOUNDS/My sounds": "open:Load from the bank",
    GEN: "line:GEN in a style > {Style}", "PATTERN/Copy its steps": "track:copy", "PATTERN/Paste steps here": "track:paste",
    "PATTERN/Every step on": "do:allon", "PATTERN/Every step off": "do:alloff", "PATTERN/Turn it one step later": "do:turn", "PATTERN/Copy it to the next liane": "do:tonext", "PATTERN/Unlock every step": "do:unlock",
  },
  epine: {
    SuKeep: "press:SAVE", SuMine: "open:Load from the bank", "SOUNDS/Save the kit in your bank": "press:SAVE", "SOUNDS/Load a kit of your bank": "open:Load from the bank",
    GEN: "line:GEN in a style > {Style}", SuFile: "line:Load a sound file on the pad chosen", SuDice: "press:DICE", SuPadC: "do:copypad", SuPadP: "do:pastepad",
    SuChop: "do:choprow", SuChop2: "do:chopabove", "SOUNDS/Load a file on this pad…": "line:Load a sound file on the pad chosen",
    "SOUNDS/Cut its file over the row": "do:choprow", "SOUNDS/Cut its file over the rows above": "do:chopabove",
    "PATTERN/Copy the pattern": "pattern:copy", "PATTERN/Clear this row": "do:clearrow", "PATTERN/Clear the eight rows": "pattern:clear", "SOUNDS/Empty the 64 pads": "do:emptykit",
  },
  graine: {
    SuKeep: ACTES_GARDE, SuMine: "press:USER", "SOUNDS/Save the eight slots": ACTES_GARDE, "SOUNDS/Load eight slots…": "press:USER",
    SuFile: "line:Load a sound file into a slot > Slot {n}", SuLayer: "line:Add a layer to a slot > Slot {n}", SuBare: "do:bare", SuOut: "do:empty", "SOUNDS/Load a sound file…": "line:Load a sound file into a slot > Slot {n}",
    SuDirG: "line:Sample bank", "SOUNDS/Choose your sample folder…": "line:Sample bank", SuScan: "line:Read the files again", "SOUNDS/Read the files again": "line:Read the files again",
    "PATTERN/Copy the eight slots": "pattern:copy", "PATTERN/Clear this slot": "track:clear", "PATTERN/Clear the eight slots": "pattern:clear", "PATTERN/Back to the last GEN": "press:ANCHOR",
  },
  recolte: {
    SuKeep: ACTES_GARDE, SuMine: "press:USER", "SOUNDS/Save the eight loops": ACTES_GARDE, "SOUNDS/Load eight loops…": "press:USER",
    SuFile: "line:Load a WAV into a track... > Track {n}", "SOUNDS/Load a WAV into this loop…": "line:Load a WAV into a track... > Track {n}", SuWavS: "line:Save a track's loop as a WAV file... > Track {n}",
    SuBreak: "line:A track's loop as a break for FORET > Track {n}", SuCut: "line:All 8 slices of a track for FORET > Track {n}", SuOne: "do:give {tranche}",
    SuOpenS: "line:Open the folder of the slices", SuClean: "line:Clean the folder of the slices", "SOUNDS/Open the folder of the slices": "line:Open the folder of the slices",
    "SOUNDS/Clean that folder: keep the 64 newest": "line:Clean the folder of the slices",
    GEN: "gen:GEN", MUTATE: "gen:MUTATE", "PATTERN/Copy the steps of this loop": "track:copy", "PATTERN/Paste them on this loop": "track:paste", "PATTERN/Copy the steps of the eight loops": "pattern:copy",
    "PATTERN/Paste them all": "pattern:paste", "PATTERN/Clear the steps of this loop": "track:clear", "PATTERN/Clear all the steps": "pattern:clear",
  },
  atelier: {
    SuKeep: ACTES_GARDE, SuMine: "press:USER", "SOUNDS/Save the sound that plays": ACTES_GARDE, "SOUNDS/Load one of yours": "press:USER",
    SuInit: "line:INIT: one saw", "SOUNDS/Init: one saw, nothing else": "line:INIT: one saw", SuSample: "line:Load a sample: a table of it", "SOUNDS/Load a sample as a table...": "line:Load a sample: a table of it",
    SuRack: "line:BLEND: two sounds melted into one > A, whose wave leads > Take what the rack plays next",
    SuTableA: "line:Wavetables USER 1-8 > USER {SuSlot} > Factory wavetables > {SuTableA:01|02|03|04|05|06|07|08|09|10|11|12}",
    SuWav: "line:Wavetables USER 1-8 > USER {SuSlot} > Load a WAV...", SuVide: "line:Wavetables USER 1-8 > USER {SuSlot} > Empty this slot",
    SuDir: "line:Wavetables USER 1-8 > Open the folder", "SOUNDS/Open the folder of the WAVs": "line:Wavetables USER 1-8 > Open the folder",
    SuRend: "line:Open the folder of the renders", "LOAD ONE...": "line:IMAGE: a picture becomes a sound > Load a PNG or a JPG",
  },
  lisiere: {
    SuAt: "press:BROWSE", SuEdit: "press:RETURN", SuVide: "press:INIT", "SOUNDS/Edit it in ATELIER": "press:RETURN", "SOUNDS/Back to the sound as it came": "press:BACK", "SOUNDS/Empty this track": "press:INIT",
    "PATTERN/Copy the four tracks": "pattern:copy", "PATTERN/Copy this track": "track:copy", "PATTERN/Paste on this track": "track:paste", "PATTERN/Clear this track": "track:clear", "PATTERN/Clear the four tracks": "pattern:clear",
  },
  orage: {
    SuKeep: ACTES_GARDE, SuMine: "press:USER", "SOUNDS/Save this set": ACTES_GARDE, "SOUNDS/My sets...": "press:USER", SuLoad: "line:Factory presets > {SuPre}", SuInitO: "line:Init ORAGE", MUTATE: "gen:MUTATE", "PATTERN/Clear it": "press:CLEAR",
    "PATTERN/Copy it to...": "open:Copy the transition shown to", "PATTERN/Every curve twice as long": "do:twice",
    Reset: "do:reset", M1: "do:model 1", M2: "do:model 2", M3: "do:model 3", M4: "do:model 4",
    "WHO/On the master": "on:Master insert", "WHO/Send A > Return A": "line:On a send bus of Push Core > Send A", "WHO/Send B > Return B": "line:On a send bus of Push Core > Send B",
    "WHO/Send C > Return C": "line:On a send bus of Push Core > Send C", "WHO/Send D > Return D": "line:On a send bus of Push Core > Send D", "WHO/Send C, fed by each machine": "on:Push Core's Send C",
  },
  ecorce: {
    SuKeep: "press:SAVE", SuMine: "open:Load from the bank", "SOUNDS/Save this one": "press:SAVE", "SOUNDS/Open...": "open:Load from the bank", "SOUNDS/Delete...": "open:Delete", SuRef: "line:Reference: open a WAV or AIFF",
    "PATTERN/Start it again": "scene:now", "PATTERN/Clear it": "scene:clear", "PATTERN/Copy it to...": "open:Copy the master that plays to", "PATTERN/Rename it...": "do:name", Apprend: "do:learn", "WHO/On the master, after ORAGE": "on:Master insert, after ORAGE", "WHO/Not on the master": "off:Master insert, after ORAGE",
  },
  luciole: {
    SuKeep: "press:SAVE", SuMine: "open:Load from the bank", "SOUNDS/Save this one...": "press:SAVE", GEN: "line:GEN in a style > {Style}",
    SuPic: "line:Pictures > Add a picture...", SuPics: "line:Pictures > Open a folder of pictures...", SuNone: "line:Pictures > Remove them all",
    SuObsA: "line:The image in OBS > Copy the address: the image alone", SuObsB: "line:The image in OBS > Copy the address: over the rest",
    SuObs: "line:The image in OBS > {SuObs:Close it|Copy the address: the image alone}", "PATTERN/Copy": "scene:copy", "PATTERN/Paste": "scene:paste", "PATTERN/Clear": "scene:clear",
    "PATTERN/Back to the last GEN": "do:anchor", "SOUNDS/Rename it...": "open:Rename...",
  },
  seve: { GEN: "line:GEN in a style > {Style}", MUTATE: "line:MUTATE", "PATTERN/All new": "do:other", "PATTERN/Vary it": "do:vary", "PATTERN/Dice": "do:dice", "PATTERN/Copy": "do:copy", "PATTERN/Paste": "do:paste", "PATTERN/Clear": "do:clear" },
  sentier: {
    GEN: "line:song {song}:GEN in a style > {Style}", MUTATE: "line:song {song}:MUTATE", "PATTERN/Back to the last GEN": "line:song {song}:Back to the anchor", "PATTERN/Clear it": "line:song {song}:Clear",
    SuGoBar: "line:section {n}:Go there (next bar)", SuGoNow: "line:section {n}:Go there now", SuAfter: "line:section {n}:Insert a copy after", SuCutS: "line:section {n}:Remove",
    SuLong: "do:double {song}", SuSplit: "do:split {song}", SuNewS: "do:add {song}", "PATTERN/Copy it": "do:copy {song}", "PATTERN/Paste here": "do:paste {song}", "PATTERN/Rename it": "do:name {song}",
  },
  knobs: {
    Learn: "do:learn", Forget: "do:forget", Clear: "do:clear", Keep: "do:keep",
    "PATTERN/Forget them all": "do:forgetall", "PATTERN/Clear every movement": "do:clearall", "PATTERN/Take the eight best of the next machine": "do:take",
  },
  grain: {
    SuFile: "line:Slot {n} > Import WAV...", SuExp: "line:Slot {n} > Export WAV...", SuVide: "do:clear", SuExpK: "line:Slot {n} > Export the slices as WAVs",
    SuSlice: "line:Slot {n} > Auto-slice on transients", "SOUNDS/Find a sound…": "line:Find a sound...", "PATTERN/Open a file…": "line:Slot {n} > Import WAV...",
    "PATTERN/Export as WAV…": "line:Slot {n} > Export WAV...", "PATTERN/Export the slices as a kit…": "line:Slot {n} > Export the slices as WAVs", "PATTERN/Clear": "do:clear", "PATTERN/Copy": "do:copy", "PATTERN/Paste": "do:paste",
  },
  keybed: {
    SuInstr: "line:Slot {n} > Load SFZ", SuDirK: "line:Slot {n} > Load a folder of WAVs", SuFindI: "line:Find a sound...", SuVide: "line:Slot {n} > Clear",
    "SOUNDS/Find an instrument…": "line:Find a sound...", "PATTERN/Open SFZ, DecentSampler or WAV…": "line:Slot {n} > Load SFZ", "PATTERN/Open a folder of WAV…": "line:Slot {n} > Load a folder of WAVs",
    "PATTERN/All notes off": "do:off", "PATTERN/Clear": "line:Slot {n} > Clear", "WHO/A layer of CANOPÉE": "on:Play as a layer of CANOPEE", "WHO/Its own keys": "off:Play as a layer of CANOPEE",
  },
  keys: { "PATTERN/All notes off": "do:off" },
  chance: { "PATTERN/All the same as this one": "do:same", "PATTERN/All always": "do:always", "PATTERN/Other dice": "do:dice", "PATTERN/Start again": "do:reset" },
  chords: { GEN: "do:gen", MUTATE: "do:mutate", "PATTERN/Copy": "do:copy", "PATTERN/Paste": "do:paste", "PATTERN/Clear these chords": "do:clear", "PATTERN/Clear all eight": "do:clearall" },
  steps: { GEN: "do:gen", MUTATE: "do:mutate", "PATTERN/Copy": "do:copy", "PATTERN/Paste": "do:paste", "PATTERN/Double": "do:double", "PATTERN/Turn it by one step": "do:turn", "PATTERN/Clear this line": "do:clear", "PATTERN/Clear all": "do:clearall" },
  turing: { "PATTERN/New loop": "do:new", "PATTERN/Clear": "do:clear", "PATTERN/Turn every bead over": "do:turn", "PATTERN/Keep it in the next free place": "do:keep" },
  pushcore: {
    SuRec: "line:{SuRec:Stop recording|Start recording the master to WAV}", SuRecDir: "line:Open recordings folder", SuSetDir: "line:Open sets folder",
    SuMacL: "line:Rack macros > {SuMac}  > Learn with the mouse", SuMacE: "line:Rack macros > {SuMac}  > Clear its controls", SuXlClr: "line:Clear every XL LEARN",
    SuMacN: "do:macroname {SuMac}", "PATTERN/Copy this channel": "do:copychannel", "PATTERN/Paste on this one": "do:pastechannel", "PATTERN/Back to flat": "do:flat",
    "PATTERN/Let go of all the solos": "do:nosolo", "PATTERN/Let go of all the mutes": "do:nomute",
    "SOUNDS/Sylve gives the tempo": "line:SYNC > Off", "SOUNDS/MIDI: Sylve leads": "line:SYNC > MIDI lead", "SOUNDS/MIDI: Sylve follows": "line:SYNC > MIDI follow", "SOUNDS/Ableton Link": "line:SYNC > Ableton Link",
  },
  session: {
    "PATTERN/Copy": "do:copy {tag}", "PATTERN/Paste": "do:paste {tag}", "PATTERN/Double all its patterns": "do:double {tag}", "PATTERN/Everything on the same row": "do:samerow {tag}",
    "PATTERN/Empty it": "do:empty {tag}", "SOUNDS/Keep the whole rack as a set": "do:keepset", "SOUNDS/My sets...": "open:Sets of the whole rack",
    Snap: "do:keepnew", SuCalled: "do:called", DoINTRO: "do:makefrom 0", DoGROOVE: "do:makefrom 1", DoBUILD: "do:makefrom 2", DoDROP: "do:makefrom 3", DoBREAK: "do:makefrom 4", DoPEAK: "do:makefrom 5", DoOUTRO: "do:makefrom 6", DoAMBI: "do:makefrom 7",
    BpmNow: "line:core:Rack scenes: key & tempo > {tag} > Tempo > The tempo now", AllKeep: "line:core:Rack scenes: key & tempo > {tag} > All back to KEEP" },
};
ACTES.pollen = ACTES.source = ACTES.canopee; ACTES.spore = ACTES.racine; ACTES.friche = { ...ACTES.brume, "PATTERN/Empty its gate": "do:gatenone", "PATTERN/Its gate on every layer that plays": "do:gateall" };
["Aube", "Sousbois", "Mycelium", "Lagon", "Nebula", "Cathedra", "Breakdwn", "Ombre"].forEach((t, i) => { ACTES.brume["SOUNDS/" + t] = "line:panel:ATMOS > " + (i + 1) + "  || press:ATMOS"; });
["Factory", "Hangar", "Foundry", "Night", "Circuit", "Rust", "Void", "Workshop"].forEach((t, i) => { ACTES.friche["SOUNDS/" + t] = "line:panel:ATMOS > " + (i + 1) + "  || press:ATMOS"; });
["Morning dew", "Cave", "Tin roof", "Night swamp", "Greenhouse", "Tropical", "Under canopy", "Bamboo", "Min dots", "Min wood", "Min glass"].forEach((t, i) => { ACTES.rosee["SOUNDS/" + t] = "line:panel:CLIMATE > " + (i + 1) + "  || press:CLIMATE"; });
["DUB ECHO", "LO-FI", "TELEPHON", "PUMPING", "BIG HALL", "SHIMMER", "SPRINGS", "TAPE", "GATE 16", "HALFTIME", "NIGHT", "PHASE 90", "ROBOT", "WIDE OFF", "DESERT", "SCREAMER", "BUILD303", "TRANCEGT", "PRE DROP", "DUB END", "RPT SHUF"].forEach((t) => { ACTES.orage["SOUNDS/" + t] = "line:Factory presets > " + t; });

// ETATS: machine -> id of a setting -> where its state is. A setting that is on or off: the line with the check. A list: the
// submenu, the line checked is the position (when the lines are not as many as the words of the page, their texts replace them).
// "A # B": under A, only the lines after the title B; they are always the words of the setting.
const ETATS = {
  all: { SuPush: "Editor: follow the Push", SuOff: "Bypass", SuDuck: "app:Every duck listens to it", SuArm: "app:Arm for recording", SuChan: "app:Its channel" },
  foret: {
    OpBar: "Options > Mutes and solos on the bar", OpTail: "Options > Mute: lets the tail ring", OpGhost: "Options > Side-chain: a muted kick still pumps", OpVtone: "Options > Vel>Tone",
    OpStrip: "Options > Strip: takes ENERGY", OpGuard: "Options > Note: VOICE / FAMILY", OpLevels: "Options > Voices: each at the level", OpClip: "Options > Bus: a linear zone",
  },
  racine: { SuCycle: "Wavetables > USER {SuSlot} > Cycle", OpLatch: "Your keys > Held notes stay", OpRoll: "Your keys > What you hold repeats", OpAccent: "Your keys > Every note accented" },
  canopee: { OpRoll: "Your keys > What you hold repeats", OpRollRt: "Speed of the roll" },
  chant: { OpLatch: "Your keys > Held notes stay" },
  rosee: { OpAccent: "Your keys > Every strike at full force" },
  recolte: { SuPitch: "Slices of a file take: time-stretch" },
  chords: { SuQuant: "Quantizer always follows the mood" },
  pushcore: {
    SuRecF: "Recording format", SuStems: "Record stems too", SuSetQ: "A set lands on", SuConc: "Concert mode", SuTwin: "Twinned synths",
    SuPuAuto: "Auto-detect User port", SuPuIn: "Push MIDI input # MIDI device", SuPuOut: "Push MIDI output # MIDI device", SuPuPoly: "Poly aftertouch", SuPuUser: "Keep User mode",
    SuSyO: "SYNC: MIDI clock out port # MIDI device", SuSyI: "SYNC: MIDI clock in port # MIDI device",
    SuXlAuto: "Auto-detect Launch Control XL", SuXlMod: "XL model", SuXlUnit: "XL unit", SuXlIn: "XL MIDI input # MIDI device", SuXlOut: "XL MIDI output # MIDI device", SuXlTwo: "XL second plane latched",
  },
};
ETATS.spore = ETATS.racine; ETATS.pollen = ETATS.source = ETATS.canopee;

// What is between { } becomes a word; the element shown is M().choisi() when the page keeps its own, else e().ed.
let actesN = -1; // the element of the setting read or set, when its id gives it (pushcore3.Cue: the third)
const actesIci = () => (actesN >= 0 ? actesN : M().choisi ? M().choisi() : e().ed || 0);
const actesMot = (q) => {
  if (q == "n") return String(actesIci() + 1);
  if (q == "song") return String((M().chanson ? M().chanson() : 0) + 1);
  if (q == "tag") return M().tag ? M().tag() : "A" + (actesIci() + 1);
  if (q == "tranche") return String((M().tranche ? M().tranche() : 0) + 1);
  const i = q.indexOf(":"), a = S[m + "." + (i < 0 ? q : q.slice(0, i))];
  if (!a) return q.split("|")[actesIci()] || "";
  const v = Math.round(a.v); return i < 0 ? String(a.o[v]) : q.slice(i + 1).split("|")[v] || "";
};
const actesMots = (t) => t.split("{").map((s, i) => { const j = i ? s.indexOf("}") : -1; return j < 0 ? s : actesMot(s.slice(0, j)) + s.slice(j + 1); }).join("");
/// The lines under a way, and the way to one of them: [text, right, kind, off...]; kind 0 a title, 1 a line, 2 a submenu.
const actesLignes = (voie) => {
  const [v, titre] = voie.split(" # "), l = JSON.parse(sylve.lines(v)) || []; if (!titre) return l;
  const i = l.findIndex((q) => q[2] == 0 && q[0] == titre) + 1, j = i ? l.findIndex((q, k) => k >= i && q[2] != 1) : 0; return i ? l.slice(i, j < 0 ? l.length : j) : [];
};
const actesVers = (voie, texte_) => (voie == "" || voie.slice(-1) == ":" ? voie : voie.split(" # ")[0] + " > ") + texte_.split(" > ")[0];
/// The line at the end of a way, as actesLignes gives it.
const actesLigne = (voie) => {
  const i = voie.lastIndexOf(" > "), p = i < 0 && voie.indexOf("app:") == 0 ? 4 : 0, mot = (i < 0 ? voie.slice(p) : voie.slice(i + 3)).toLowerCase();
  return actesLignes(i < 0 ? voie.slice(0, p) : voie.slice(0, i)).find((z) => z[2] == 1 && z[0].toLowerCase().indexOf(mot) == 0);
};
const actesOuvre = (voie) => {
  const l = actesLignes(voie).filter((q) => q[2] == 1 || q[2] == 2); if (!l.length) return false;
  menu = { x: 700, y: 96, w: 260, o: l.map((q) => q[0]), i: l.findIndex((q) => q[1].indexOf("✔") >= 0), f: (i) => (l[i][2] == 2 ? actesOuvre(actesVers(voie, l[i][0])) : sylve.line(actesVers(voie, l[i][0]), 0)) };
  return true;
};
/// Lines whose way is there only when there is something to do it to: why it is pale (actesPale). The names are those of ACTES.
const PALES = {
  brume: { SuLive: "They already hear what plays", "PATTERN/Grains: back to what it hears": "They already hear what plays" },
  ecorce: { "SOUNDS/Open...": "No master kept yet", "SOUNDS/Delete...": "No master kept yet", SuMine: "No master kept yet" },
  recolte: { SuWavS: "This loop is empty", SuBreak: "This loop is empty", SuCut: "This loop is empty" },
  luciole: { SuNone: "No picture yet", SuMine: "No look kept yet", "SOUNDS/Rename it...": "No look kept yet" },
  sentier: { SuGoBar: "No section here yet", SuGoNow: "No section here yet", SuAfter: "No section here yet", SuCutS: "No section here yet" },
  keybed: { SuVide: "This slot is empty", "PATTERN/Clear": "This slot is empty" },
  grain: { SuExp: "This slot is empty", SuExpK: "This slot is empty", "PATTERN/Export as WAV…": "This slot is empty", "PATTERN/Export the slices as a kit…": "This slot is empty" },
};
PALES.friche = PALES.brume;
/// Whether a code of ACTES finds something to do now: nothing is done to the machine.
const actesPeut = (c) => {
  const i = c.indexOf(":"), q = c.slice(0, i), w = actesMots(c.slice(i + 1));
  if (q == "line" || q == "press") return !sylve.can || !!sylve.can(q, w);
  if (q == "open") return actesLignes(w).some((z) => z[2] == 1 || z[2] == 2);
  if (q == "on" || q == "off") return !!actesLigne(w);
  if (q == "all8") return !sylve.can || !!sylve.can("line", w.split("*").join(1));
  if (q == "cell") return cells.some((z) => z.key == w);
  return true; // a word of the machine: it answers by itself
};
/// Why a button or a line (a name of ACTES) can do nothing now, "" when it can.
const actesPale = (nom_) => { const t = (PALES[m] || {})[nom_], c = t && ((ACTES[m] || {})[nom_] || ACTES.all[nom_]); return c && !c.split(" || ").some(actesPeut) ? t : ""; };
/// The lines of a list of the head that can do nothing now: { its place: why }.
const actesPales = (l) => { const o = {}; l.forEach((t, i) => { const z = String(t).indexOf("NO MACHINE ") == 0 ? "Nobody in this place yet" : actesPale("SOUNDS/" + t) || actesPale("PATTERN/" + t); if (z) o[i] = z; }); return o; };
/// What a code of ACTES does. False: nothing on the machine; actesDit: what the machine says of it.
let actesDit = "";
const agis = (codes) => (actesDit = "", codes || "").split(" || ").some((c) => {
  const i = c.indexOf(":"), q = c.slice(0, i), w = actesMots(c.slice(i + 1));
  if (q == "open") return actesOuvre(w);
  if (q == "track") return !!sylve.pattern(w, -1, actesIci());
  if (q == "do") { const j = w.indexOf(" "), r = sylve.act(j < 0 ? w : w.slice(0, j), j < 0 ? "" : w.slice(j + 1), actesIci()); actesDit = r.slice(1); return r[0] == "1" || actesDit != ""; } // a word of the machine, even "no", is its answer: the page does nothing of its own
  if (q == "cell") { const c = cells.find((z) => z.key == w); if (c) sylve.set(c.n, 1, 1); return !!c; }
  if (q == "gen") return !!(sylve.gen && sylve.gen(w));
  if (q == "all8") { let f = false; for (let k = 1; k < 9; k++) f = sylve.line(w.split("*").join(k), 0) || f; return !!f; }
  if (q == "on" || q == "off") { const l = actesLigne(w); return !!l && ((l[1].indexOf("✔") >= 0) == (q == "on") || !!sylve.line(w, 0)); }
  if (q == "freeze") { sylve.freeze(+w); return true; }
  if (q == "scene") { const z = SCN.ici; if (z < 0) return false; if (w == "copy") SCN.copie = z; else if (w == "clear" || w == "now") sylve.scene(w, z, 0); else if (SCN.copie == null) return false; else sylve.scene("copyTo", SCN.copie, z); return true; }
  return acte(q + ":" + w);
});
/// "pushcore3.Cue": [pushcore, Cue, the element 2]; without a number, the element shown (-1).
const actesCle = (k) => { const [q, c] = k.split("."); let i = q.length; while (i > 0 && "0123456789".indexOf(q[i - 1]) >= 0) i--; return [q.slice(0, i), c, i < q.length ? +q.slice(i) - 1 : c == "Cue" ? 0 : -1]; };
const actesVoie = (k, t) => { actesN = actesCle(k)[2]; const v = actesMots(t); actesN = -1; return v; };
/// The state of a setting of SETUP, taken from the menu of the machine: to call when its page opens, not at each picture
/// (the whole menu is made each time). True: it is one of ETATS.
const litEtat = (k) => {
  const [q, c] = actesCle(k), t = (ETATS[q] || {})[c] || ETATS.all[c], a = S[k]; if (!a || a.lien) return false;
  if (!t) { // a switch whose line changes its words, {SuRec:Stop recording|Start...}: on when the first of the two is there
    const w = (ACTES[q] || {})[c] || ""; if (a.t != "!" || w.indexOf("line:") != 0 || w.indexOf("{" + c + ":") < 0) return false;
    a.v = 0; a.v = actesLigne(actesVoie(k, w.slice(5))) ? 1 : 0; return true;
  }
  const voie = actesVoie(k, t);
  if (a.t == "!") {
    const l = actesLigne(voie); if (l) a.v = l[1].indexOf("✔") >= 0 ? 1 : 0;
  } else {
    const l = actesLignes(voie).filter((z) => z[2] == 1), i = l.findIndex((z) => z[1].indexOf("✔") >= 0);
    if (l.length && (l.length != a.o.length || voie.indexOf(" # ") >= 0)) a.o = l.map((z) => z[0]);
    if (i >= 0) a.v = i;
  }
  return true;
};
/// A setting of SETUP was moved to `v`: the line of the menu is clicked. False: nothing on the machine.
const poseEtat = (k, v) => {
  const [q, c] = actesCle(k), t = (ETATS[q] || {})[c] || ETATS.all[c], a = S[k]; if (!a || a.lien) return false;
  if (!t) { a.v = v; return agis((ACTES[q] || {})[c] || ACTES.all[c]); }
  litEtat(k); if (Math.round(a.v) == v) return true;
  const voie = actesVoie(k, t), l = a.t == "!" ? null : actesLignes(voie).filter((z) => z[2] == 1)[v], fait_ = !!(a.t == "!" ? sylve.line(voie, 0) : l && sylve.line(actesVers(voie, l[0]), 0));
  if (fait_) a.v = v; return fait_;
};
