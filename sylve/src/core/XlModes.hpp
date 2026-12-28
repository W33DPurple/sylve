#pragma once
// (lot 0612, xlultime) The LAUNCH CONTROL XL, the whole machine: a TEMPLATE of
// the XL = a MODE of its knobs (user 1-8 = modes 1-8; factory 1-8 = the same
// modes, so that the XL plays out of its box), a second PLANE under Device,
// and every control of every mode given to any control of any machine
// (LEARN). Pure C++17, no Rack header (tests/test_launch_xl.cpp); Core applies
// it (core/PushCore.cpp, the XL's block).
//
//   mode       knobs, top / middle / bottom (plane 1)   plane 2 (Device held, or tapped = latched)
//   1 JEU      the 3 controls of the column's machine    send A / send B / pan (the MIX of lcxl)
//              (core/XlPlay.hpp)
//   2 MIX      send A / send B / pan (Send Select: C/D)  the other two sends / width
//   3 FILTRES  DJ filter / drive / comp of the strip     EQ high / mid / low of the strip
//   4 ESPACE   send to the reverb / to the echo / width  top row 1-4: the returns A-D;
//                                                        (lot2012 rack) middle: GROOVE SWING,
//                                                        bottom: NUDGE of each channel
//   5 LIVE     LIVE encoders 1 / 2 / 3 of the machine    LIVE 4 / 5 / 6
//   6 ORAGE    24 controls of ORAGE (kOrage)             -
//   7 MACROS   top: the 8 rack macros, middle: their     -
//              RACK LFO depth; (corr2 surface, S17 / T7) bottom buttons 1-4 =
//              the rack FILL (held), GEN, MUTATE, Undo of the selected channel's
//              machine (5-8 SOLO); fader 8 = the rack crossfader
//   8 LIBRE    nothing: every knob waits for a LEARN     -
//   9 DECKS    CONFLUENCE (kDecks): columns 1-4 its decks, 5   the gain, the key, the resonance; 5-8 the
//              the session: high / mid / low, the volume;      stems of A and B, cut by the bottom buttons
//              6-8 the filters, the headphones, the level;
//              fader 6-7 the tempo of A and B, 8 its
//              crossfader; buttons: the headphones, 6-8 SYNC
//              A B, the split; below: the low cut out, KEY LOCK A B
// Every mode: faders = the channels' levels, top buttons = MUTE, bottom =
// SOLO (Record Arm held = now), Device held + a top button = that channel
// selected (its machine on the Push). (corr2 console, U2) A MUTE pressed twice
// within 300 ms = the dry cut, only when nothing waits for the bar (a mute
// waiting: the second press takes it back); the same for FORET's TRACKS.
// (lot 0812C live, ANALYSE_0712 D4) Every mode, plane 2 (Device held or
// latched), the bottom buttons = the TRACKS of FORET (its 8 mutes, on its bar;
// Record Arm held = now): the selected channel's machine when it has tracks,
// else the first FORET of the rack. Side Solo held (out of LEARN) + a bottom
// button = the rack scene of that column on the page Session shows (on the
// bar, as its scene button; Record Arm held = now).
#include "../machines/confluence/Params.hpp"
#include "../machines/orage/Params.hpp"
#include "LaunchXl.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace xlmode {

enum Mode : uint8_t { M_JEU, M_MIX, M_FILTRES, M_ESPACE, M_LIVE, M_ORAGE, M_MACROS, M_LIBRE, M_DECKS, kModes };
constexpr const char* kModeNames[kModes] = {"PLAY", "MIX", "FILTERS", "SPACE", "LIVE", "ORAGE", "MACROS", "FREE", "DECKS"};
constexpr int kOwnModes = 8;  // a template plays one of the first eight by itself; DECKS is asked for
constexpr int kTemplates = 16;
constexpr int kPlanes = 2;

/// The mode of template `tpl` (0-7 user, 8-15 factory): its own (`over` >= 0,
/// Send Select / Device + Send Select there), else user N and factory N = mode N.
inline int modeOf(int tpl, const int8_t* over) {
	if (tpl < 0 || tpl >= kTemplates)
		tpl = lcxl::kDefaultTemplate;
	int m = over ? over[tpl] : -1;
	return m >= 0 && m < kModes ? m : tpl % kOwnModes;
}
inline int modeStep(int mode, int dir) { return ((mode + dir) % kModes + kModes) % kModes; }

// --- the 48 controls -----------------------------------------------------------------
constexpr int kKnobs = 24;     // 0-7 top, 8-15 middle, 16-23 bottom
constexpr int kFader0 = 24;    // 24-31
constexpr int kFocus0 = 32;    // 32-39 the top row of buttons (Track Focus)
constexpr int kControl0 = 40;  // 40-47 the bottom row (Track Control)
constexpr int kControls = 48;

/// The control of an action of the XL, -1 = none of the 48 (Device, arrows...).
inline int controlOf(const lcxl::Action& a) {
	using K = lcxl::Kind;
	if (a.col < 0 || a.col >= lcxl::kCols)
		return -1;
	switch (a.kind) {
		case K::SendA: return a.col;
		case K::SendB: return 8 + a.col;
		case K::Pan: return 16 + a.col;
		case K::Fader: return kFader0 + a.col;
		case K::Mute: return kFocus0 + a.col;
		case K::Solo: return kControl0 + a.col;
		default: return -1;
	}
}
inline bool isButton(int control) { return control >= kFocus0 && control < kControls; }
inline int colOf(int control) { return control & 7; }
inline int rowOf(int control) { return control >> 3; }  // 0-2 knobs, 3 faders, 4-5 buttons
/// "K3", "F5", "B12": a control on one short word (the display).
inline void controlName(int control, char* out, size_t size) {
	if (control < 0 || control >= kControls)
		std::snprintf(out, size, "-");
	else if (control < kKnobs)
		std::snprintf(out, size, "%s%d", control < 8 ? "Top" : control < 16 ? "Mid" : "Low", colOf(control) + 1);
	else if (control < kFocus0)
		std::snprintf(out, size, "Fader%d", colOf(control) + 1);
	else
		std::snprintf(out, size, "%s%d", control < kControl0 ? "BtnUp" : "BtnLo", colOf(control) + 1);
}

// --- what a control does by itself ------------------------------------------------------
enum What : uint8_t {
	B_NONE,
	B_LEVEL,       // the channel's level (arg -)
	B_SEND,        // send `arg` (0-3 = A-D)
	B_PAN,
	B_WIDTH,       // the strip's WIDTH (-1..1)
	B_FILTER,      // the strip's DJ filter (-1 LP .. 0 off .. +1 HP)
	B_DRIVE,
	B_COMP,
	B_EQ,          // band `arg` (0 low, 1 mid, 2 high), -1..1
	B_SPACE,       // the send to the bus that is a reverb (`arg` 0) / an echo (1)
	B_RETURN,      // return `arg` (0-3)
	B_PLAY,        // knob `arg` (0-2) of the machine's line (core/XlPlay.hpp)
	B_LIVE,        // LIVE encoder `arg` of the machine (relative)
	B_ORAGE,       // kOrage[arg]
	B_DECK,        // kDecks[plane][arg]
	B_MACRO,       // rack macro `arg`
	B_MACRO_LFO,   // its RACK LFO depth (-1..1)
	B_MUTE,
	B_SOLO,
	B_SELECT,      // the channel selected, its machine on the Push
	B_TRACK,       // (lot 0812C live) track `col` of FORET muted / back (plane 2, bottom row)
	// (corr2 surface, S17 / T7) MACROS, plane 1: the bottom buttons 1-4, fader 8
	B_FILL,        // the rack FILL while held
	B_GEN,         // GEN of the selected channel's machine (as its Shift + New)
	B_MUTATE,      // MUTATE of it (as its New)
	B_UNDO,        // Undo of it (Record Arm held = Redo)
	B_XFADE,       // the rack crossfader (A at the bottom, B at the top)
	B_GSWING,      // (lot2012 rack) ESPACE plane 2, middle: the channel's GROOVE SWING (-100..+100 %)
	B_GNUDGE,      // (lot2012 rack) ESPACE plane 2, bottom: its NUDGE (-30..+30 ms)
};
struct Builtin {
	uint8_t what = B_NONE;
	int8_t arg = -1;
	int8_t col = -1;  // the column (a channel of the bank), -1 = none (ORAGE, a macro)
};
/// Bipolar targets: the knob's middle (64) is their exact middle.
inline bool bipolar(uint8_t w) {
	return w == B_PAN || w == B_WIDTH || w == B_FILTER || w == B_EQ || w == B_MACRO_LFO || w == B_GSWING || w == B_GNUDGE;
}

// --- CONFLUENCE: its mixer, the 48 controls ------------------------------------------
struct DeckKnob {
	int16_t param;      // -1: nothing there
	const char* label;  // <= 8 characters
};
#define DK_ROW(P, S, n) {confluence::deckParam(0, confluence::P), n " A"}, {confluence::deckParam(1, confluence::P), n " B"}, {confluence::deckParam(2, confluence::P), n " C"}, {confluence::deckParam(3, confluence::P), n " D"}, {confluence::sessionParam(confluence::S), n " S"}
#define DK_ONE(d, P, n) {confluence::deckParam(d, confluence::P), n}
#define DK_ALL(P, n) {confluence::globalParam(confluence::P), n}
#define DK_FADERS DK_ROW(D_FADER, S_FADER, "Vol"), DK_ONE(0, D_TEMPO, "Tempo A"), DK_ONE(1, D_TEMPO, "Tempo B"), DK_ALL(G_XFADE, "X-Fade")
#define DK_STEMS(d, P, a, b, c, e) {confluence::stemParam(d, confluence::P), a}, {confluence::stemParam(d, confluence::P + 1), b}, {confluence::stemParam(d, confluence::P + 2), c}, {confluence::stemParam(d, confluence::P + 3), e}
#define DK_PHONES DK_ROW(D_CUE, S_CUE, "Phone"), DK_ONE(0, D_SYNC, "Sync A"), DK_ONE(1, D_SYNC, "Sync B"), DK_ALL(G_SPLIT, "Split")
#define DK_BUTTONS DK_PHONES, \
	DK_ONE(0, D_KLOW, "LowOut A"), DK_ONE(1, D_KLOW, "LowOut B"), DK_ONE(2, D_KLOW, "LowOut C"), DK_ONE(3, D_KLOW, "LowOut D"), {-1, ""}, DK_ONE(0, D_KEYLOCK, "KeyLck A"), DK_ONE(1, D_KEYLOCK, "KeyLck B"), {-1, ""}
constexpr DeckKnob kDecks[kPlanes][kControls] = {
	{DK_ROW(D_HIGH, S_HIGH, "High"), DK_ONE(0, D_FILTER, "Filter A"), DK_ONE(1, D_FILTER, "Filter B"), {confluence::sessionParam(confluence::S_FILTER), "Filter S"},
	 DK_ROW(D_MID, S_MID, "Mid"), DK_ONE(2, D_FILTER, "Filter C"), DK_ONE(3, D_FILTER, "Filter D"), DK_ALL(G_MASTER, "Level"),
	 DK_ROW(D_LOW, S_LOW, "Low"), DK_ALL(G_CUEMIX, "Cue/Mix"), DK_ALL(G_CUELEVEL, "Phones"), DK_ALL(G_CURVE, "X-Curve"),
	 DK_FADERS, DK_BUTTONS},
	// second layer: the stems of A and of B to the right of the keys and the resonances, their cuts on the bottom buttons
	{DK_ROW(D_TRIM, S_TRIM, "Gain"), {-1, ""}, {-1, ""}, {-1, ""},
	 DK_ONE(0, D_KEY, "Key A"), DK_ONE(1, D_KEY, "Key B"), DK_ONE(2, D_KEY, "Key C"), DK_ONE(3, D_KEY, "Key D"), DK_STEMS(0, T_VOICE, "Voice A", "Drums A", "Bass A", "Rest A"),
	 DK_ONE(0, D_RESO, "Reso A"), DK_ONE(1, D_RESO, "Reso B"), DK_ONE(2, D_RESO, "Reso C"), DK_ONE(3, D_RESO, "Reso D"), DK_STEMS(1, T_VOICE, "Voice B", "Drums B", "Bass B", "Rest B"),
	 DK_FADERS, DK_PHONES, DK_STEMS(0, T_XVOICE, "VoiceX A", "DrumsX A", "BassX A", "RestX A"), DK_STEMS(1, T_XVOICE, "VoiceX B", "DrumsX B", "BassX B", "RestX B")},
};
#undef DK_ROW
#undef DK_ONE
#undef DK_ALL
#undef DK_FADERS
#undef DK_BUTTONS
#undef DK_PHONES
#undef DK_STEMS

/// What `control` does in `mode` on `plane` (0 / 1), `pair` the sends the MIX's
/// first two rows play (0 = A/B, 1 = C/D: Send Select).
inline Builtin builtin(int mode, int plane, int control, int pair) {
	Builtin b;
	if (control < 0 || control >= kControls)
		return b;
	const int col = colOf(control), row = rowOf(control);
	b.col = static_cast<int8_t>(col);
	auto make = [&](uint8_t w, int arg) {
		b.what = w;
		b.arg = static_cast<int8_t>(arg);
		return b;
	};
	// (corr2 surface, S17 / T7) MACROS, plane 1: fader 8 = the crossfader, bottom 1-4 = the hands of the rack
	if (mode == M_MACROS && !plane) {
		if (row == 3 && col == 7) {
			make(B_XFADE, -1);
			b.col = -1;
			return b;
		}
		if (row == 5 && col < 4) {
			static const uint8_t kHands[4] = {B_FILL, B_GEN, B_MUTATE, B_UNDO};
			make(kHands[col], -1);
			b.col = -1;
			return b;
		}
	}
	if (mode == M_DECKS) {
		if (kDecks[plane ? 1 : 0][control].param >= 0)
			make(B_DECK, control);
		b.col = -1;
		return b;
	}
	if (row == 3)
		return make(B_LEVEL, -1);
	if (row == 4)
		return make(plane ? B_SELECT : B_MUTE, -1);
	if (row == 5)  // (lot 0812C live) plane 2: FORET's tracks
		return plane ? make(B_TRACK, -1) : make(B_SOLO, -1);
	pair = pair ? 1 : 0;
	switch (mode) {
		case M_JEU:
			if (!plane)
				return make(B_PLAY, row);
			return row < 2 ? make(B_SEND, row) : make(B_PAN, -1);
		case M_MIX: {
			const int p = plane ? 1 - pair : pair;
			if (row < 2)
				return make(B_SEND, 2 * p + row);
			return plane ? make(B_WIDTH, -1) : make(B_PAN, -1);
		}
		case M_FILTRES:
			if (plane)
				return make(B_EQ, 2 - row);
			return make(row == 0 ? B_FILTER : row == 1 ? B_DRIVE : B_COMP, -1);
		case M_ESPACE:
			if (plane) {
				if (row == 0 && col < 4) {
					make(B_RETURN, col);
					b.col = -1;
				}
				else if (row == 1)
					make(B_GSWING, -1);  // (lot2012 rack) the GROOVE of the column's channel
				else if (row == 2)
					make(B_GNUDGE, -1);
				return b;
			}
			return row < 2 ? make(B_SPACE, row) : make(B_WIDTH, -1);
		case M_LIVE: return make(B_LIVE, row + (plane ? 3 : 0));
		case M_ORAGE:
			if (plane)
				return b;
			make(B_ORAGE, control);
			b.col = -1;
			return b;
		case M_MACROS:
			if (plane || row == 2)
				return b;
			make(row == 0 ? B_MACRO : B_MACRO_LFO, col);
			b.col = -1;
			return b;
		default: return b;
	}
}

/// (lot 1612, xlecran) What the three rows of knobs do in `mode` on `plane`, as
/// the first column says it, on one short line of the screen: "Jeu Jeu Jeu"
/// (the machine's three), "SndA SndB Pan", "Filt Drv Comp", "Ret - -"...
inline void rowsText(int mode, int plane, int pair, char* out, size_t size) {
	if (!out || !size)
		return;
	out[0] = 0;
	if (mode == M_ORAGE && !plane) {  // 24 controls of their own, no rows
		std::snprintf(out, size, "ORAGE x24");
		return;
	}
	if (mode == M_DECKS) {
		std::snprintf(out, size, "%s", plane ? "Gain Key+StA Res+StB" : "High Mid Low");
		return;
	}
	size_t n = 0;
	for (int row = 0; row < 3; row++) {
		const Builtin b = builtin(mode, plane, row * 8, pair);
		char w[8];
		switch (b.what) {
			case B_PLAY: std::snprintf(w, sizeof(w), "Jeu%d", b.arg + 1); break;
			case B_SEND: std::snprintf(w, sizeof(w), "Snd%c", 'A' + (b.arg & 3)); break;
			case B_PAN: std::snprintf(w, sizeof(w), "Pan"); break;
			case B_WIDTH: std::snprintf(w, sizeof(w), "Larg"); break;
			case B_FILTER: std::snprintf(w, sizeof(w), "Filt"); break;
			case B_DRIVE: std::snprintf(w, sizeof(w), "Drv"); break;
			case B_COMP: std::snprintf(w, sizeof(w), "Comp"); break;
			case B_EQ: std::snprintf(w, sizeof(w), "%s", b.arg == 2 ? "EQhi" : b.arg == 1 ? "EQmd" : "EQlo"); break;
			case B_SPACE: std::snprintf(w, sizeof(w), "%s", b.arg ? "Echo" : "Rvb"); break;
			case B_RETURN: std::snprintf(w, sizeof(w), "Ret"); break;
			case B_LIVE: std::snprintf(w, sizeof(w), "Lv%d", b.arg + 1); break;
			case B_ORAGE: std::snprintf(w, sizeof(w), "Orage"); break;
			case B_MACRO: std::snprintf(w, sizeof(w), "Macro"); break;
			case B_MACRO_LFO: std::snprintf(w, sizeof(w), "LFO"); break;
			default: std::snprintf(w, sizeof(w), "-"); break;
		}
		const int k = std::snprintf(out + n, size - n, "%s%s", row ? " " : "", w);
		if (k < 0 || static_cast<size_t>(k) >= size - n)
			break;
		n += static_cast<size_t>(k);
	}
}

// --- ORAGE FX: 24 of its controls, the table of the XL ------------------------------
// Top: the hand controls (its DJ filter, the throw, the tension, the duck, the
// transitions, the 224's character); middle: how much of each family, the
// depth of a light pad, the 224's chorus; bottom: the controls of the effects
// played most (LP / HP, REVERB, DELAY, DRIVE, CRUSH).
struct OrageKnob {
	int16_t param;
	const char* label;  // <= 8 characters
};
constexpr OrageKnob kOrage[kKnobs] = {
	{orage::G_COLOR, "Color"},
	{orage::G_ECHO, "Echo"},
	{orage::G_ENERGY, "Tension"},
	{orage::G_DUCK, "Duck"},
	{orage::G_DUCK_REL, "Duck Rel"},
	{orage::G_TRANS_AMT, "TransAmt"},
	{orage::G_LEX_BASS, "Lex Bass"},
	{orage::G_LEX_DIFF, "Lex Diff"},
	{orage::G_LEVEL + orage::F_FILTER, "Filters"},
	{orage::G_LEVEL + orage::F_REPEAT, "Repeats"},
	{orage::G_LEVEL + orage::F_SPACE, "Space"},
	{orage::G_LEVEL + orage::F_DESTROY, "Destroy"},
	{orage::G_LEVEL + orage::F_RISER, "Risers"},
	{orage::G_LEVEL + orage::F_CUT, "Cuts"},
	{orage::G_BASE, "Base"},
	{orage::G_LEX_MOD, "Lex Mod"},
	{orage::fxParam(orage::E_LP, 0), "LP Up to"},
	{orage::fxParam(orage::E_HP, 0), "HP Up to"},
	{orage::fxParam(orage::E_REVERB, 0), "Rvb Time"},
	{orage::fxParam(orage::E_REVERB, 3), "Rvb Levl"},
	{orage::fxParam(orage::E_DELAY, 1), "Dly Fdbk"},
	{orage::fxParam(orage::E_DELAY, 3), "Dly Levl"},
	{orage::fxParam(orage::E_DRIVE, 0), "Drv Gain"},
	{orage::fxParam(orage::E_CRUSH, 0), "Cr Bits"},
};

// --- LEARN: a control given to any control of a machine ------------------------------
struct Assign {
	int64_t module = -1;  // the machine's module id (Core's own id: a setting of Core's effects)
	int32_t target = -1;  // its autoTarget (kind 0) or Rack param (kind 1); Core: a core::corefx target
	uint8_t kind = 0;     // xlfree::Kind
	char who[9] = {};     // "RACINE"
	char name[17] = {};   // "CUTOFF"
	bool used() const { return module >= 0 && target >= 0; }
};
/// Every mode x plane x control (saved "assign": only the used ones).
struct Assigns {
	Assign a[kModes][kPlanes][kControls];
	static bool valid(int mode, int plane, int control) {
		return mode >= 0 && mode < kModes && plane >= 0 && plane < kPlanes && control >= 0 && control < kControls;
	}
	const Assign* at(int mode, int plane, int control) const {
		return valid(mode, plane, control) && a[mode][plane][control].used() ? &a[mode][plane][control] : nullptr;
	}
	/// True = it changed.
	bool set(int mode, int plane, int control, int64_t module, int target, int kind, const char* who, const char* name) {
		if (!valid(mode, plane, control) || module < 0 || target < 0)
			return false;
		Assign& x = a[mode][plane][control];
		if (x.module == module && x.target == target && x.kind == kind)
			return false;
		x = Assign();
		x.module = module;
		x.target = target;
		x.kind = static_cast<uint8_t>(kind);
		std::snprintf(x.who, sizeof(x.who), "%s", who ? who : "");
		std::snprintf(x.name, sizeof(x.name), "%s", name ? name : "");
		return true;
	}
	bool clear(int mode, int plane, int control) {
		if (!valid(mode, plane, control) || !a[mode][plane][control].used())
			return false;
		a[mode][plane][control] = Assign();
		return true;
	}
	int count() const {
		int n = 0;
		for (const auto& m : a)
			for (const auto& p : m)
				for (const Assign& x : p)
					n += x.used() ? 1 : 0;
		return n;
	}
};

/// (lot 0712, xl3) LEARN on Core's CONSOLE: the level, the pan or a send of
/// one channel (a Push encoder turned on Volume's pages while the XL learns).
/// Saved as a target of Core's own id, far above core::corefx's (< 100000):
/// + channel * 16 + what (PushCore's XlChTarget: 0 level, 1-4 sends A-D, 5 pan...).
constexpr int kConsoleBase = 900000;
constexpr int kConsoleStride = 16;
constexpr int kConsoleChannels = 16;
inline int consoleTarget(int ch, int what) { return kConsoleBase + ch * kConsoleStride + what; }
inline bool consoleOf(int target, int& ch, int& what) {
	if (target < kConsoleBase || target >= kConsoleBase + kConsoleChannels * kConsoleStride)
		return false;
	ch = (target - kConsoleBase) / kConsoleStride;
	what = (target - kConsoleBase) % kConsoleStride;
	return true;
}

// --- LEDs ------------------------------------------------------------------------------
/// 16 x green + red + 12: green 2, red 1 (lcxl::Led has no low yellow).
constexpr uint8_t kYellowLow = 45;
/// The colour of the knobs of each mode, low (looks for its control) and full
/// (holds it). The XL has red, amber, yellow and green: two modes share a hue,
/// the ones that do not look alike (the machines: JEU, LIVE amber; the
/// effects: FILTRES, ORAGE red; ESPACE, MACROS yellow; MIX, LIBRE green).
inline uint8_t knobLed(int mode, int state) {
	static const uint8_t kLow[kModes] = {lcxl::AmberLow, lcxl::GreenLow, lcxl::RedLow, kYellowLow, lcxl::AmberLow, lcxl::RedLow, kYellowLow, lcxl::GreenLow, lcxl::GreenLow};
	static const uint8_t kFull[kModes] = {lcxl::AmberFull, lcxl::GreenFull, lcxl::RedFull, lcxl::YellowFull, lcxl::AmberFull, lcxl::RedFull, lcxl::YellowFull, lcxl::GreenFull, lcxl::GreenFull};
	if (state <= 0 || mode < 0 || mode >= kModes)
		return lcxl::Off;
	return state >= 2 ? kFull[mode] : kLow[mode];
}
enum KnobState : uint8_t { KS_OFF = 0, KS_LOW = 1, KS_FULL = 2 };

struct View {
	int mode = M_JEU;
	bool plane2 = false;     // the second plane (Device held or latched)
	bool latched = false;    // Device tapped: the second plane stays
	bool learn = false;      // LEARN (side Mute): blinks
	int learnControl = -1;   // the control LEARN gives (blinks fast)
	bool erase = false;      // side Solo held in LEARN
	bool upDown = false;     // Send Select does something here
	uint8_t knob[kKnobs] = {};  // KnobState
	lcxl::Column cols[lcxl::kCols];
	bool selected[lcxl::kCols] = {};  // the channel selected (plane 2: top buttons)
	// (lot 0812C live) plane 2, bottom row: FORET's tracks (has, muted);
	// side Solo held: the rack scenes (has = a scene, playing = lit).
	int tracks = 0;              // how many tracks the machine has (0 = no FORET)
	uint32_t trackMuted = 0;     // a bit a track
	bool scenes = false;         // side Solo held: the bottom row = scenes
	int scenePlaying = -1;       // the column of the scene that plays, -1 none
	bool canLeft = false, canRight = false;
	bool fillHeld = false;  // (corr2 surface, S17) MACROS: the rack FILL held (bottom button 1 full)
};

/// Every LED of the XL. Buttons as lcxl::compute (MUTE / SOLO); plane 2: the
/// top row shows the channels a press selects (yellow = the one selected).
/// Side: Device yellow (latched full, held low), Mute red (LEARN, blinking),
/// Solo amber while LEARN erases; the arrows: Send Select where it acts.
inline lcxl::Leds leds(const View& v, bool blinkOn, bool blinkFast) {
	lcxl::Leds l;
	std::memset(l.v, lcxl::Off, sizeof(l.v));
	for (int i = 0; i < kKnobs; i++) {
		uint8_t c = knobLed(v.mode, v.knob[i]);
		if (v.learn && v.learnControl == i && !blinkFast)
			c = lcxl::Off;
		l.v[lcxl::kLedKnobs + i] = c;
	}
	for (int c = 0; c < lcxl::kCols; c++) {
		const lcxl::Column& k = v.cols[c];
		uint8_t m;
		if (v.plane2 && v.mode != M_DECKS)
			m = v.selected[c] ? lcxl::YellowFull : (k.has ? lcxl::AmberLow : lcxl::Off);
		else {
			m = k.mute ? (k.has ? lcxl::RedFull : lcxl::RedLow) : (k.has ? lcxl::GreenLow : lcxl::Off);
			if (k.mutePending && !blinkOn)
				m = lcxl::Off;
		}
		if (v.learn && v.learnControl == kFocus0 + c && !blinkFast)
			m = lcxl::Off;
		l.v[lcxl::kLedFocus + c] = m;
		uint8_t s = v.plane2 && v.mode != M_DECKS ? lcxl::Off : (k.solo ? lcxl::GreenFull : (k.has ? lcxl::AmberLow : lcxl::Off));
		if (v.plane2 && v.mode != M_DECKS && c < v.tracks)  // (lot 0812C live) FORET's tracks: red muted, green playing
			s = (v.trackMuted >> c) & 1u ? lcxl::RedFull : lcxl::GreenLow;
		if (v.scenes)  // (lot 0812C live) the rack's scenes: the one that plays full
			s = c == v.scenePlaying ? lcxl::GreenFull : lcxl::AmberLow;
		if (!v.plane2 && !v.scenes && k.soloPending && !blinkOn)
			s = lcxl::Off;
		if (v.mode == M_MACROS && !v.plane2 && !v.scenes && c < 4)  // (corr2 surface, S17) the hands of the rack
			s = c == 0 && v.fillHeld ? lcxl::GreenFull : lcxl::AmberFull;
		if (v.learn && v.learnControl == kControl0 + c && !blinkFast)
			s = lcxl::Off;
		l.v[lcxl::kLedControl + c] = s;
	}
	l.v[lcxl::kLedSide] = v.latched ? static_cast<uint8_t>(lcxl::YellowFull) : (v.plane2 ? kYellowLow : static_cast<uint8_t>(lcxl::Off));
	l.v[lcxl::kLedSide + 1] = v.learn ? (blinkOn ? lcxl::RedFull : lcxl::RedLow) : lcxl::Off;
	l.v[lcxl::kLedSide + 2] = v.learn && v.erase ? lcxl::AmberFull : lcxl::Off;
	l.v[lcxl::kLedArrows + 0] = v.upDown ? lcxl::RedFull : lcxl::Off;
	l.v[lcxl::kLedArrows + 1] = v.upDown ? lcxl::RedFull : lcxl::Off;
	l.v[lcxl::kLedArrows + 2] = v.canLeft ? lcxl::RedFull : lcxl::Off;
	l.v[lcxl::kLedArrows + 3] = v.canRight ? lcxl::RedFull : lcxl::Off;
	return l;
}

// --- (corr2 surface, S17 / T7) fader 8 of MACROS = the rack crossfader ----------------------
/// A fader has no finger to lift: it begins when it leaves the bottom (> 10 %), takes
/// the scene B at the top (>= 90 %), goes back to A at the bottom; after a take it waits
/// for the bottom again (re-armed) before a new crossfade begins.
enum FaderXfadeOut : uint8_t { FX_NONE = 0, FX_BEGIN = 1, FX_MOVE = 2, FX_TAKE = 4, FX_BACK = 8 };
struct FaderXfade {
	static constexpr float kBack = 0.1f, kTake = 0.9f;  // as core::kXfadeBack / kXfadeTake
	bool armed = true;  // at the bottom since the last take
	bool on = false;    // a crossfade under way
	/// The fader at `x` (0..1): a mask of FaderXfadeOut (FX_BEGIN | FX_MOVE | FX_TAKE...).
	int step(float x) {
		int out = FX_NONE;
		if (!on) {
			if (!armed) {
				if (x <= kBack)
					armed = true;
				return FX_NONE;
			}
			if (x <= kBack)
				return FX_NONE;
			on = true;
			out |= FX_BEGIN;
		}
		if (x >= kTake) {
			on = false;
			armed = false;
			return out | FX_MOVE | FX_TAKE;
		}
		if (x <= kBack) {
			on = false;
			return out | FX_BACK;
		}
		return out | FX_MOVE;
	}
	/// Another launch dropped it: the fader waits for the bottom.
	void drop() {
		on = false;
		armed = false;
	}
};

/// (corr2 surface, S17 / G51) The pickup on the screen: a control that has not caught
/// its value yet says where to go ("PICKUP 70%  here 45%, up"), <= 34 characters.
inline void pickupText(char* out, size_t size, const char* what, float target, float hw) {
	const int t = static_cast<int>(target * 100.f + 0.5f), h = static_cast<int>(hw * 100.f + 0.5f);
	std::snprintf(out, size, "%.10s %d%% here %d%% %s", what && *what ? what : "PICKUP", t, h, h < t ? "up" : "down");
}

/// The knob of a control as a relative turn (LIVE): the steps from `prev` to
/// `hw` (0..1), 127 a turn; `prev` < 0 (not known): none.
inline int liveSteps(float prev, float hw) {
	if (prev < 0.f)
		return 0;
	float d = (hw - prev) * 127.f;
	return static_cast<int>(d < 0.f ? d - 0.5f : d + 0.5f);
}

}  // namespace xlmode
