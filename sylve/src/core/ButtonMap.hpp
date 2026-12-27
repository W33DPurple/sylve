#pragma once
// (lot 0812C, gestes, E1) The map of the buttons of a machine, on line 4 of the
// display for a few seconds when the Push arrives on it (lot 0812I, gestes2:
// and its three lines while Select is held alone a second) (ANALYSE_0712 a_push
// § 3: Accent, Repeat, Octave, Record, Double, Quantize, Shift + encoder do
// something else from one machine to the next; the first cause of "I get lost
// in the buttons"). It says, before a press, what those buttons do HERE; no
// gesture changes. Pure C++17, nothing allocated (tests/test_lot0812c_gestes_map.cpp).
//
// Words: ACC Accent, REP Repeat (held), OCT Octave - / +, REC Record, DBL
// Double, QNT Quantize, SH+ENC Shift + an encoder on Note, TRK Track, FL Fixed
// Length (lot 0812F: FL+NEW = BAKE, the dice written in the steps; FREEZE
// before the lot 0812I), SEL Select, DUP Duplicate, DEL Delete, < > the arrows. A button
// that does nothing on the machine is not named.
#include <cctype>
#include <cstddef>

namespace core {

/// Line 4 holds 68 characters (push::kDisplayWidth).
constexpr int kButtonMapLen = 68;
/// How long it stays after the Push arrives (any button of the lower row, a
/// tab held, Select or Shift take line 4 back before).
constexpr float kButtonMapSeconds = 4.f;

/// (lot 0812I, gestes2) Three lines a machine: the first one shows 4 s when
/// the Push arrives; the three show while Select is held alone a second
/// (core/SelectHelp.hpp), on display lines 2-4. Line 1 of the display then
/// says what is common (BOUNCE, PAGE MUTATE: Instrument::selectMapTitle).
constexpr int kButtonMapLines = 3;

struct ButtonMapEntry {
	const char* name;  // the machine's pushName() (case and the end ignored: "Canopee", "Friche")
	const char* line[kButtonMapLines];
};

// Read from the code at 544a197 (ANALYSE_0912 g_gestes § 3-8, each checked in
// its button function in the lot). Words of one meaning (charter, rule live
// 11): FREEZE = the sound held (BRUME / FRICHE Repeat), BAKE = Fixed Length +
// New (the dice written in the steps), HOLD = SEVE's lower button 4, BOUNCE =
// Select + Record held (the machine plays a tape of itself). (lot 1512, verrous)
// FL+ENC=IF = a step held + Fixed Length + the encoder of a locked setting: the
// condition of that lock (IF = on which passes it plays).
constexpr ButtonMapEntry kButtonMaps[] = {
    {"FORET", {"ACC=ALL REP=ROLL REC=TAKE SH+REC=CAPTURE DBL=x2 QNT=TRACK GRID",
               "IN/OUT=TRACK SH+ENC=TRACKS TRK+ENC=ALL FL+DBL=x2 SH+QNT=REC GRID",
               "FL+NEW=BAKE FL+</>=LEN(SH=ROTATE) SH+</>=FOLLOW SH+NEW=GEN FL+ENC=IF"}},  // (lot1512 surface, verrous)
    {"RACINE", {"ACC=ALL REP=ROLL SH+REP=ROLL STAYS OCT=KEYS REC=TAKE DBL=x2",
                "QNT=MICRO TO 0  IN/OUT=SOUND A/B  TRK=PATTERNS  SH+REC=CAPTURE",
                "FL+NEW=BAKE NEW on +SOUND=SOUND DICE NEW=MUT SH+NEW=GEN FL+ENC=IF"}},
    {"SPORE", {"ACC=ALL REP=ROLL SH+REP=ROLL STAYS OCT=KEYS REC=TAKE DBL=x2",
               "QNT=MICRO TO 0  IN/OUT=SOUND A/B  TRK=PATTERNS  SH+REC=CAPTURE",
               "FL+NEW=BAKE NEW on +SOUND=SOUND DICE NEW=MUT SH+NEW=GEN FL+ENC=IF"}},
    {"CANOPEE", {"REP=ROLL OCT=KEYS  REC=NOTES INTO STEPS  SH+REC=CAPTURE LOOP",
                 "CLIP: REC=STEP REC  QNT=LINE (SH=BOTH)  STEP+ACC=ACCENT  FL+ENC=IF",
                 "IN/OUT=SOUND 1/2  FL+NEW=BAKE  SH+DEL=ALL OFF  TRK: SH+ENC=SET 2"}},
    {"POLLEN", {"REP=ROLL OCT=KEYS STRIP=ENGINE REC=INTO STEPS SH+REC=LOOP",
                "CLIP: REC=STEP REC  QNT=LINE (SH=BOTH)  STEP+ACC=ACCENT",
                "IN/OUT=SOUND 1/2  FL+NEW=BAKE  SH+DEL=ALL OFF  TRK: SH+ENC=SET 2"}},
    {"SOURCE", {"REP=ROLL OCT=KEYS STRIP=ENGINE REC=INTO STEPS SH+REC=LOOP",
                "CLIP: REC=STEP REC  QNT=LINE (SH=BOTH)  STEP+ACC=ACCENT",
                "IN/OUT=SOUND 1/2  FL+NEW=BAKE  SH+DEL=ALL OFF  TRK: SH+ENC=SET 2"}},
    {"CHANT", {"ACC=ALL REP=ROLL OCT=KEYS REC=PHRASE SH+REC=CAPTURE DBL=x2",
               "QNT=PHRASE FL+NEW=BAKE NEW=MUT SH+NEW=GEN DEL+NEW=ANCHOR FL+ENC=IF",
               "TRK: ROW 1-3=PARTS (SH or MUTE+ROW=MUTE, SOLO+ROW=SOLO)"}},
    {"ROSEE", {"ACC=ALL REP=ROLL REC=CATCH SH+REC=CAPTURE DBL=x2 QNT=VOICE GRID",
               "OCT=KEYS  SH+OCT=VOICE OCT  IN/OUT=VOICE  SH+QNT=8 VOICES",  // (lot1512 surface)
               "SH+ENC=VOICES FL+NEW=BAKE DEL+REC=FORGET DUP+REC=EXPORT FL+ENC=IF"}},  // (lot1512 verrous)
    {"FRICHE", {"ACC=ABSORB REP=FREEZE DEL+REP=TAILS OCT=LAYER/GATE PAGE REC=TAPE",
                "NOTE x2=GATE (GATE: OCT and </>=PAGE)  IN/OUT=LAYER  SH+ENC=LAYERS",
                "SH+CLIP=VOYAGE ON/OFF  SH+REC=SCENE FROM PLAY  SH+NEW=GEN"}},
    {"BRUME", {"ACC=ABSORB REP=FREEZE DEL+REP=TAILS OCT=LAYER REC=TAPE",
               "NOTE x2=KEYS  SH+NOTE=KEYS CHROMA  IN/OUT=LAYER  SH+ENC=LAYERS",
               "SH+CLIP=VOYAGE ON/OFF  SH+REC=SCENE FROM PLAY  SH+NEW=GEN"}},
    {"ORAGE", {"PAD=EFFECT ACC=ALL 100% REP=ROLL DEL+REP=TAILS DBL=XY REC=SLOT",
               "NEW=MUTATE  SH+NEW=GEN  FL+NEW=SHOT  PAD+SH tap=KEEP  SH+REC=CAPTURE",  // (lot1512 surface)
               "FL+</>=LEN  SH+STRIP=XFADE  SEL+WAH/VOWEL/RADIO=LOW KEEP"}},
    {"RECOLTE", {"NEW=CAPT  SH+NEW=GEN (STEPS)  SH+REC=RETRO  (STEPS view: NEW=MUTATE)",  // (lot1512 surface)
                 "ACC=INPUTS REP=STUT SH+REP/CLIP=SCRATCH/STEPS OCT=HALF/REV",
                 "REC=CAPT REC+ROW=TAKE SH+REC=RETRO IN/OUT=TRK FL+</>=LEN </>=BARS"}},  // (lot 0812G recolte2) Shift + Clip = STEPS; (lot1512 resample) REC+ROW
    {"ECORCE", {"NO STEPS (CLIP=NOTE)  TRK=8 FADERS  NEW=MUTATE  SH+NEW=GEN MASTER",
                "NEW+PAD=STYLE  NEW+</>=STYLE PAGE  DEL+NEW=ANCHOR  SH+UNDO=REDO",
                "ACCENT, REPEAT, OCTAVE, RECORD: nothing here"}},
    {"LIANE", {"ROWS 8-5=LIANES  SH+TAP=LENGTH  DEL+TAP=CLEAR  ENC=NOTES  </>=LIANE",
               "STEP+ACC=ACCENT  STEP+SH+ACC=SLIDE LOCK  STEP+ENC=LOCK  SH+NEW=GEN",  // (lot1512 surface)
               "NEW+ROW 1=STYLE  NEW+</>=STYLE PAGE  DEL+NEW=ANCHOR  REC=LOOP"}},  // (lot 0812F) step held + Accent; (corrlis) REC
    {"EPINE", {"PAD+NEW=MUTATE PAD  PAD+SH+NEW=DICE PAD  SH+PAD=LOCK  </>=PAD",
               "REC=TAKE PAD+REC=SAMPLE CLIP=SEQ (</>=PAGE FL+</>=LEN DBL=x2)",  // (lot2012 epine64)
               "FL+NEW=BAKE  STEP held+ENC 5=COND  DEL+NEW=ANCHOR  SH+NEW=GEN"}},
    {"GRAINE", {"ROW8=PLAY SLOT 7=CHOOSE 5=STOP 1-2=CUES  </>=SLOT  SH+SLOT=LOCK",
                "REC=WRITE SH+REC=RESAMPLE CLIP=LAUNCH NEW=MUTATE DEL+NEW=ANCHOR",  // (lot2012 graine3)
                "SH+BROWSE=FILES  DEL+SLOT=FILE OUT  DUP+SLOT+SLOT=COPY  NEW+ROW1=GEN"}},  // (lot 1212)
    // (corrjeu) read in their button() (PushAtelier.hpp, PushLisiere.hpp).
    {"ATELIER", {"SCENES: tap=PATTERN  held+ENC=LINK (SH: other sources)  CLIP=SEQ",
                 "REC=KEYS INTO STEPS  DBL=x2  IN/OUT=OSC, LFO, FX  OCT=KEYS",
                 "NEW=MUTATE  SH+NEW=GEN  DEL+NEW=ANCHOR  DEL+GEN=INIT  SH+GEN=SET"}},
    {"LISIERE", {"1-4=TRACK (SH=RETURN TO ATELIER)  5-8=MUTE  NOTE x2=4 TRACKS",
                 "REC=KEYS INTO STEPS  DBL=x2  SH+ACC=FILL  SH+DEL=ALL OFF",
                 "SCENE+SCENE=CHAIN  </>=TRACK  NEW=MUTATE  SH+NEW=GEN  SH+UNDO=REDO"}},
    {"CONFLUENCE", {"1-4=DECK 5-8=PHONES  8-7=CUES 6=ROLL 5=LOOP 4=JUMP 3=KILL 2=SYNC 1=PLAY",
                "BROWSE=PIECES (ENC 1, ROW 1=LOAD)  DEL+CUE=GONE  </>=JUMP",
                "OCT=DECKS A B / C D  STRIP=RECORD  SH+STRIP=PUSH IT  SH+ENC=FINE"}},
    {"LUCIOLE", {"ROW 8=SCENE 7=EVENT 6=PALETTE 5=SYM  </>=SCENE",
                 "NEW=MUTATE  SH+NEW=GEN  NEW+ROW 1=STYLE GEN  DEL+NEW=ANCHOR",
                 "SH+UNDO=REDO"}},
    {"SEVE", {"TOP PAD=SOURCE  IN/OUT=SOURCE  NEW=MUTATE  SH+NEW=GEN",
              "NEW+ROW 1=STYLE GEN  NEW+</>=STYLE PAGE  </>=CURVE VIEW",
              "LOWER 4=HOLD  DEL+NEW=ANCHOR  SH+TYPE=NEXT FAMILY OF TYPES"}},
    {"SENTIER", {"NEW=MUTATE  SH+NEW=GEN  SH+PAD=SECTION NOW  REC=REC  OCT=SONGS A-D",
                 "SEL+PAD=EDIT ONLY  DEL+PAD=REMOVE  DUP+2 PADS=COPY  DEL+NEW=ANCHOR",
                 "SH+UNDO=REDO  PAD=SECTION + ITS TRANSITION  SH+SONG=NEXT BAR"}},  // (corr genres, T42 / G30)
    {"TB-303", {"ACC=ALL  REC=KEYS INTO STEPS  DBL=x2  SCENES=PATTERNS 1-8",
                "FL+STEP=LAST STEP  NEW=MUTATE  SH+NEW=GEN  DEL+NEW=ANCHOR",
                "SH+NEW held+PAD 1-4 (bottom row)=STYLE  UNDO"}},
    // (corr surface, B16) The replicas with their own Record (RecordMode::Own), read in
    // their button functions (Push*.hpp, onButton) at 2fa1d602.
    {"PRO-ONE", {"OCT=KEYS  REC=KEYS INTO SEQ 1/2  DBL=SEQUENCE x2  UNDO",
                 "FL+STEP=LAST STEP  PEDAL 1=ARP LATCH (ARP on)",
                 ""}},
    {"SH-101", {"OCT=TRANSPOSE  REC=KEYS INTO THE SEQUENCE  UNDO",
                "FL+STEP=LAST STEP  PLAY (button 2) runs the sequence",
                ""}},
    {"CR-78", {"ACC=ACCENT LATCH  REC=PROGRAMMER ON MEMORY  UNDO",
               "REC then a scene 1-4 = the memory written",
               ""}},
    {"TR-606", {"ACC=ACCENT LATCH  REC=HITS WRITTEN  DBL=PATTERN x2  UNDO",
                "FL+STEP=LAST STEP  DEL / DUP held + a step",
                ""}},
    {"TR-1000", {"ACC=ACCENT LATCH  REC=HITS WRITTEN  DBL=x2  REP=LOOP (held)",
                 "MUTE / SOLO held + a track  FL+STEP=LAST STEP  UNDO",
                 "STRIP=MORPH  DEL / DUP held + a step"}},
    {"METROPOL", {"REP=STEP DIVISION 1-4  OCT=KEYS  UNDO",
                  "DEL / DUP held + a step",
                  ""}},
    // (corr surface, B16) The utilities, read in their button functions
    // (instruments/<Name>.cpp, onEvent) at 2fa1d602.
    {"DRUMS", {"ACC=ACCENT LATCH  REC=HITS WRITTEN  DBL=PATTERN x2  UNDO",
               "REP held + a sound pad=NOTE REPEAT  FL+STEP=LAST STEP",
               "DEL held + a step or pad=CLEAR"}},
    {"CHORDS", {"OCT=KEYS  DEL=SILENCE NOW (a rest)  UNDO", "", ""}},
    {"EUCLID", {"DEL held + a pad=TRACK CLEARED  DUP held + a pad=TRACK COPIED", "UNDO", ""}},
    {"GENERATE", {"NEW=RE-ROLL  DEL=SILENT  OCT=-2..+2  UNDO", "", ""}},
    {"MOTION", {"NEW=NEW TARGETS  OCT=MORPH - / +  UNDO", "DEL held + a pad=SCENE CLEARED", ""}},
    {"KEYS", {"OCT=KEYS  REP=NOTE REPEAT (held)  DEL=ALL NOTES OFF", "", ""}},
    {"STEPS", {"DBL=LANE x2  FL+STEP=LAST STEP  UNDO", "DEL held + a step=CLEAR  DEL / DUP held + a lane button", ""}},
    {"LIFE", {"NEW=NEW GRID  DEL=CLEAR  REP=ONE GENERATION  UNDO", "", ""}},
    {"TURING", {"NEW=RANDOM LOOP  DEL=LOOP CLEARED  UNDO", "", ""}},
    {"CHANCE", {"REP held + a pad=DIVISION (row=channel)  DEL=CHANNELS RESET", "REP held + enc n=DIVISION of channel n  UNDO", ""}},
    {"LOOP", {"NEW / REC=RECORD  DBL=LOOP x2  UNDO", "DEL held + a pad=LOOP CLEARED  DUP held + a pad=LOOP COPIED", ""}},
    {"GRAIN", {"NEW / REC=RECORD  ACC=MONITOR  OCT=-2..+2  UNDO", "DEL / DUP held + a slot button", ""}},
    {"KEYBED", {"OCT=KEYS  DEL=ALL NOTES OFF", "", ""}},
    {"KNOBS", {"NEW=AUTOMATION  DEL held + a lower button", "", ""}},
};

/// (lot 0812I, gestes2) The synth replicas whose Record is Core's note loop
/// (RecordMode::Loop): one map for all, true on each (their Octave is the
/// keyboard; Record, Quantize, Double and Fixed Length the loop, PlayWrite).
constexpr const char* kLoopReplicas[] = {"ARP 2600", "CZ-101", "DX7", "EASEL", "JP-8000", "JUNO-106", "JUPITER8",
                                         "MS-20", "MINIMOOG", "MONOPOLY", "NORDLEAD", "ODYSSEY", "PS-3100", "POLYSIX",
                                         "PROPHET5", "SEM", "SOLINA", "TAURUS", "VIRUS B", "WASP", "PPG WAVE"};
constexpr ButtonMapEntry kLoopReplicaMap = {
    "REPLICA", {"OCT=KEYS  REC=NOTE LOOP  SH+REC=CAPTURE  QNT=LOOP GRID  DBL=LOOP x2",
                "FL+SCENE=LOOP BARS  QNT held+SCENE=GRID  DEL+AUTOMATION=CLEAR",
                "SH+DBL=AUTOMATION x2  the rest: the Select legend"}};

namespace detail {
/// `name` starts with `entry` (case of `name` ignored; `entry` is in capitals).
inline bool mapNameIs(const char* entry, const char* name) {
	size_t i = 0;
	while (entry[i] && name[i] && std::toupper(static_cast<unsigned char>(name[i])) == entry[i])
		i++;
	return !entry[i];
}
}  // namespace detail

/// The three lines of the machine called `name` (nullptr: none written).
inline const ButtonMapEntry* buttonMapLines(const char* name) {
	if (!name)
		return nullptr;
	for (const ButtonMapEntry& m : kButtonMaps)
		if (detail::mapNameIs(m.name, name))
			return &m;
	for (const char* r : kLoopReplicas)
		if (detail::mapNameIs(r, name))
			return &kLoopReplicaMap;
	return nullptr;
}

/// The first line (the one shown 4 s at the arrival; nullptr: none written).
inline const char* buttonMapOf(const char* name) {
	const ButtonMapEntry* m = buttonMapLines(name);
	return m ? m->line[0] : nullptr;
}

/// One of the three lines (0..2), "" past them; nullptr: no map.
inline const char* buttonMapLine(const char* name, int line) {
	const ButtonMapEntry* m = buttonMapLines(name);
	if (!m)
		return nullptr;
	return line >= 0 && line < kButtonMapLines && m->line[line] ? m->line[line] : "";
}

/// The few seconds it shows: arrive() when the Push comes, advance() at each
/// frame drawn, drop() at a press that takes line 4.
struct ButtonMapShow {
	float left = 0.f;
	void arrive() { left = kButtonMapSeconds; }
	void drop() { left = 0.f; }
	void advance(float dt) { left = left > dt ? left - dt : 0.f; }
	bool shown() const { return left > 0.f; }
};

}  // namespace core
