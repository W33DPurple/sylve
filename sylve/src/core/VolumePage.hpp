#pragma once
// (2026-11-20, volume2) The Volume page of Push Core, as the old Push of
// Ableton had it: Volume = the faders, the arrows walk to the sends and the
// pan; the settings of the mix are Device, with the grammar of a machine's
// Device. Rack-free (tests/test_volume2.cpp); Push Core (core/PushCore.cpp)
// does the Rack side.
//
// LEVEL 1, VOLUME (Left / Right = its four pages, the display always names
// the page and the machines):
//   VOLUME 1/4    pads: eight faders (row = level), encoder n = the level
//   SENDS A-B 2/4 pads: rows 5-8 = send A, rows 1-4 = send B (four steps
//                 each), encoder n = send A, Shift + encoder = send B
//   SENDS C-D 3/4 the same for C and D
//   (2026-11-22, console) Line 1 names the two buses ("SENDS 2/4  A REVERB
//   B ECHO"), each column what it sends to ("RV 40%", "EC 12%", "+" when the
//   machine's own tracks / layers / voices send there too).
//   PAN 4/4       pads: eight places left (bottom) to right (top), encoder n = pan
//   The row above the pads = MUTE of each column (red = cut), Shift + it =
//   SOLO, on the four pages. With the clock running a mute / solo lands on the
//   next bar (MUTE QUANT: BAR, BEAT, 2 BARS, FREE; the button blinks until
//   then), the same gesture before = taken back, Shift + Mute held + the
//   button = the dry cut (corr2 console: was "now"; now = MUTE QUANT FREE).
//   The top lit pad of a column only selects it (the machine
//   Device shows), whatever the page. Octave Up / Down: the bank of channels
//   1-8 / 9-16 (9-16 only when a ninth machine is heard).
// LEVEL 2, DEVICE in Volume (Device again = the next sub-page of the tab,
// Volume or Note = back to the faders, the pads stay the faders):
//   the row above the pads = eight tabs, line 4 names them (lot2012
//   reverbes: always, was Select held; BUSES reads "REV BUS" there: the
//   reverb's TYPE is its encoder 1),
//   line 1 "FORET > DUCK 1/2", Left / Right = the machine before / after on
//   the tabs of a machine (EQ, COMP, DUCK, SENDS), the bus before / after on
//   BUSES; Add Effect = the machine's channel insert (INSERT 1/2, 2/2).
//     EQ      1/2 EQ LO, EQ MID, EQ HI, FILTER, DRIVE, WIDTH, PAN, LEVEL
//             2/2 KILL LO, KILL MID, KILL HI
//     COMP    1/2 COMP, RATIO, THRESH, ATTACK, RELEASE, KNEE, MAKEUP, MIX
//             2/2 SC HP
//     DUCK    1/2 SOURCE, DEPTH, ATTACK, HOLD, RELEASE, CURVE, BAND, SHAPE
//             2/2 GATE: THRESH, ATTACK, HOLD, RELEASE, RANGE
//     SENDS   1/1 SEND A, SEND B, SEND C, SEND D, (lot2012 rack) GROOVE, SWING, NUDGE
//     BUSES   A 1/4 .. D 4/4: TYPE, then the type's settings
//     RETURNS 1/2 RET A-D (the levels), DUCK A-D (the returns under the kick)
//             2/2 SC BUS: KEY, GHOST, LENGTH, VEL, AMOUNT
//     MASTER  (lot 2412) 4/4 XONE: FREQ, RESO, TYPE, LFO, RATE (a DJ table's filter on the master)
//             1/3 GLUE, THRESH, RATIO, ATTACK, RELEASE, SC HP, SAT, COLOR
//             2/3 CEILING, CEIL REL, A LOCUT, EL SENDS, B LOCUT, LFO x3
//             3/3 MASTER, CUE LVL, CUE MIX, METRO
//     MIX     1/2 MUTE QUANT, GLIDE, ORDER
//             2/2 LIVE: encoder n = LIVE 1 of the machine of column n
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>

namespace volume {

// --- level 1: the pages --------------------------------------------------------------
enum Page { P_VOLUME, P_SENDS_AB, P_SENDS_CD, P_PAN, kPages };
constexpr const char* kPageNames[kPages] = {"VOLUME", "SENDS A-B", "SENDS C-D", "PAN"};
inline int pageStep(int page, int dir) {
	int p = page + (dir > 0 ? 1 : -1);
	return p < 0 ? 0 : (p >= kPages ? kPages - 1 : p);
}
/// "SENDS A-B 2/4".
inline void pageTitle(char* out, size_t size, int page) {
	page = page < 0 ? 0 : (page >= kPages ? kPages - 1 : page);
	std::snprintf(out, size, "%s %d/%d", kPageNames[page], page + 1, kPages);
}
/// The first bus of a SENDS page (0 = A, 2 = C), -1 for the other pages.
inline int sendsFirstBus(int page) { return page == P_SENDS_AB ? 0 : page == P_SENDS_CD ? 2 : -1; }

// --- (2026-11-22, console) the words of the buses on the pages ------------------------------
// Bus A is the global reverb, B the global echo (their TYPE by default): the
// SENDS pages name them ("SENDS 2/4  A REVERB  B ECHO") and every column says
// what it sends to ("RV 40%", "EC 12%"); a "+" = the machine's own elements
// (its tracks, layers, voices) are sending to that bus right now, on top of the
// channel's send (they were nowhere on Volume before).
/// Line 1 of a SENDS page: "SENDS 2/4  A REVERB  B ECHO" (the words of its two buses).
inline void sendsTitle(char* out, size_t size, int page, const char* first, const char* second) {
	int b = sendsFirstBus(page);
	if (b < 0) {
		pageTitle(out, size, page);
		return;
	}
	std::snprintf(out, size, "SENDS %d/%d  %c %s  %c %s", page + 1, kPages, 'A' + b, first ? first : "", 'B' + b, second ? second : "");
}
/// A column of a SENDS page: "RV 40%", "EC 100%", "RV 0%+" (8 characters at most).
inline void sendCell(char* out, size_t size, const char* tag, float v, bool elements) {
	int pct = static_cast<int>(std::lround((v > 0.f ? (v < 1.f ? v : 1.f) : 0.f) * 100.f));
	std::snprintf(out, size, "%.2s %d%%%s", tag ? tag : "--", pct, elements ? "+" : "");
}
/// The right end of line 1 on a SENDS page.
constexpr const char* kSendsHint = "+ = its own sends";

// --- the pads of SENDS: two buses, four steps each ---------------------------------------
constexpr int kSendSteps = 4;
/// How many pads a send lights (0..4): a send between two steps lights the one under.
inline int sendLit(float v) {
	if (!(v > 0.f))
		return 0;
	int n = static_cast<int>(std::floor(v * kSendSteps + 1e-4f));
	return n < 1 ? 1 : (n > kSendSteps ? kSendSteps : n);
}
/// Pad `row` (0 = bottom) of a SENDS page: which of its two buses (0 = the
/// first, rows 5-8; 1 = the second, rows 1-4) and which step (1..4).
inline void sendPad(int row, int& which, int& step) {
	which = row >= kSendSteps ? 0 : 1;
	step = row >= kSendSteps ? row - kSendSteps + 1 : row + 1;
}
/// A tap of step `step`: that send; the top lit pad again = the send off.
/// True: the send changed.
inline bool sendTap(float& v, int step) {
	float was = v;
	if (sendLit(v) == step && std::fabs(v - static_cast<float>(step) / kSendSteps) < 1e-4f)
		v = 0.f;
	else if (sendLit(v) == step)
		return false;  // between two steps: the pad only selects (no jump)
	else
		v = static_cast<float>(step) / kSendSteps;
	return v != was;
}

// --- the pads of PAN: eight places, left at the bottom ------------------------------------
constexpr float kPanRow[8] = {-1.f, -0.66f, -0.33f, 0.f, 0.f, 0.33f, 0.66f, 1.f};
/// Is pad `row` lit for pan `p` (the centre lights rows 4 and 5)?
inline bool panLit(float p, int row) {
	if (row < 0 || row > 7)
		return false;
	if (std::fabs(p) < 0.08f)
		return row == 3 || row == 4;
	int best = p < 0.f ? 0 : 5;
	for (int r = p < 0.f ? 0 : 5; r <= (p < 0.f ? 2 : 7); r++)
		if (std::fabs(kPanRow[r] - p) < std::fabs(kPanRow[best] - p))
			best = r;
	return row == best;
}

// --- the bank of channels: 1-8, 9-16 ---------------------------------------------------
constexpr int kChannels = 16;
constexpr int kBank = 8;
/// The second bank is seen when one of channels 9-16 has a machine.
inline bool secondBank(const bool* hasSource) {
	for (int c = kBank; c < kChannels; c++)
		if (hasSource[c])
			return true;
	return false;
}

// --- mutes on the bar (MUTE QUANT) ---------------------------------------------------------
enum Quant { Q_BAR, Q_BEAT, Q_2BARS, Q_FREE, kQuants };
constexpr const char* kQuantNames[kQuants] = {"BAR", "BEAT", "2 BARS", "FREE"};
/// The ticks of one step of quant `q` (0 = FREE: at once).
inline int64_t quantTicks(int q, int64_t ticksPerBar, int64_t ticksPerBeat) {
	switch (q) {
		case Q_BEAT: return ticksPerBeat;
		case Q_2BARS: return 2 * ticksPerBar;
		case Q_FREE: return 0;
		default: return ticksPerBar;
	}
}
/// The clock went from `before` to `now` (ticks): did it cross a line of `q`?
inline bool crossed(int q, int64_t before, int64_t now, int64_t ticksPerBar, int64_t ticksPerBeat) {
	int64_t step = quantTicks(q, ticksPerBar, ticksPerBeat);
	if (step <= 0)
		return true;
	if (now < before || before < 0)
		return now % step == 0;
	return now / step != before / step;
}

// --- level 2: Device in Volume ---------------------------------------------------------------
enum Tab { T_EQ, T_COMP, T_DUCK, T_SENDS, T_BUSES, T_RETURNS, T_MASTER, T_MIX, kTabs };
constexpr const char* kTabNames[kTabs] = {"EQ", "COMP", "DUCK", "SENDS", "BUSES", "RETURNS", "MASTER", "MIX"};
/// (lot2012 reverbes) The tab's word on line 4: BUSES says where the reverb is.
inline const char* tabLabel(int t) { return t == T_BUSES ? "REV BUS" : (t >= 0 && t < kTabs ? kTabNames[t] : ""); }
constexpr int kTabSubs[kTabs] = {2, 2, 2, 1, 4, 3, 4, 3};  // (corr console, A16) MIX 3/3 = GROUP; (lot1512 sounddesign) RETURNS 3/3 = AMP
/// The tabs of the machine chosen (Left / Right = the machine).
inline bool machineTab(int t) { return t >= T_EQ && t <= T_SENDS; }

struct Dev {
	bool open = false;
	int tab = T_EQ;
	int sub[kTabs] = {};
	bool insert = false;  // Add Effect: the channel's insert (INSERT 1/2, 2/2)
	int insertSub = 0;

	int subNow() const { return insert ? insertSub : sub[tab] % kTabSubs[tab]; }
	/// A tab of the row: that tab where it was left; the tab shown: its next sub-page.
	void press(int t) {
		if (t < 0 || t >= kTabs)
			return;
		if (t == tab && !insert)
			sub[t] = (sub[t] + 1) % kTabSubs[t];
		tab = t;
		insert = false;
	}
	/// Device again: the next sub-page of the tab shown.
	void next() {
		if (insert)
			insertSub = 1 - insertSub;
		else
			sub[tab] = (sub[tab] + 1) % kTabSubs[tab];
	}
	/// Add Effect: the insert, again = its other page.
	void addEffect() {
		if (insert)
			insertSub = 1 - insertSub;
		else {
			insert = true;
			insertSub = 0;
		}
	}
	/// Left / Right on BUSES: the bus before / after (no wrap).
	bool busStep(int dir) {
		if (insert || tab != T_BUSES)
			return false;
		int s = sub[T_BUSES] + (dir > 0 ? 1 : -1);
		if (s < 0 || s >= kTabSubs[T_BUSES])
			return false;
		sub[T_BUSES] = s;
		return true;
	}
	/// Line 1: "FORET > DUCK 1/2", "BUSES > A 1/4", "FORET > INSERT 2/2".
	/// (console) With the words of the buses: "BUSES > A REVERB 1/4".
	/// (corr2 console, A14) `slotB`: slot B shown, "FORET > INSERT B 1/2".
	void title(char* out, size_t size, const char* machine, const char* const* busWords = nullptr, bool slotB = false) const {
		if (insert) {
			std::snprintf(out, size, "%s > INSERT %s%d/2", machine, slotB ? "B " : "", insertSub + 1);
			return;
		}
		int s = subNow();
		if (tab == T_BUSES && busWords)
			std::snprintf(out, size, "BUSES > %c %s %d/%d", 'A' + s, busWords[s & 3], s + 1, kTabSubs[tab]);
		else if (tab == T_BUSES)
			std::snprintf(out, size, "BUSES > %c %d/%d", 'A' + s, s + 1, kTabSubs[tab]);
		else if (machineTab(tab))
			std::snprintf(out, size, "%s > %s %d/%d", machine, kTabNames[tab], s + 1, kTabSubs[tab]);
		else
			std::snprintf(out, size, "%s %d/%d", kTabNames[tab], s + 1, kTabSubs[tab]);
	}
};

/// What one encoder of a Device sub-page sets. `page` and `enc` name the
/// setting where the console keeps it (machines/clairiere/Console.hpp): a page
/// of one encoder a channel (the channel chosen) or a page of eight settings.
enum Kind : uint8_t {
	K_NONE,
	K_CH,        // clairiere per-channel page `page` of the channel chosen
	K_DETAIL,    // clairiere detail page `page`, its encoder `enc`
	K_KILL,      // the kill of band `enc` of the channel chosen
	K_SEND,      // the send of bus `enc` of the channel chosen
	K_BUS,       // encoder `enc` of the bus of the sub-page (0 = TYPE)
	K_RET,       // the level of return `enc`
	K_RETDUCK,   // how far return `enc` dips under the kick
	K_MASTER,    // the master level
	K_QUANT,     // MUTE QUANT
	K_GLIDE,     // GLIDE
	K_ORDER,     // the channels of the machines: by machine / by place
	K_LIVE,      // LIVE 1 of the machine of column `enc`
	K_RACKLFO,   // the rack LFO's knob `enc`
	K_RACKNRG,   // (lot 0812B) the rack's reach of its ENERGY: EACH / ALL / NONE (core/RackNrg.hpp)
	K_GROUP,     // (lot 1212 jointures) the VCA group of the channel chosen (core/VcaGroups.hpp)
	K_VCA,       // (lot 1212 jointures) the level of VCA group `enc` (A, B, C)
	// (corr console, A16) MIX 3/3 GROUP (core/GroupBus.hpp): the group shown,
	// its insert's effect A / B (`enc` 0 / 1) and their MIX, its COMP, its level
	// (= its VCA); encoder 8 = K_GROUP (the channel chosen's group).
	K_GRPSEL,
	K_GRPINS,
	K_GRPMIX,
	K_GRPCOMP,
	K_GRPLEVEL,
	K_AMP,  // (lot1512 sounddesign) RETURNS 3/3: Core's envelope followers AMP 1-4, encoder `enc` (ModPages::ampColumn)
	K_GROOVE,  // (lot2012 rack) SENDS 5-7: the GROOVE of the channel chosen, `enc` 0 GROOVE, 1 SWING, 2 NUDGE (core/Groove.hpp)
};
struct Slot {
	uint8_t kind = K_NONE;
	int8_t page = -1;
	int8_t enc = 0;
};
/// The pages of machines/clairiere/Console.hpp (their numbers, saved there).
namespace cp {
constexpr int8_t LEVEL = 1, PAN = 2, EQLO = 5, EQMID = 6, EQHI = 7, FILTER = 8, COMP = 9, DRIVE = 11, COMPD = 14,
                 DUCKD = 15, GATE = 16, MASTER = 17, CUE = 18, SCBUS = 19, MASTER2 = 20, WIDTH = 23, XONE = 24;
}
inline Slot slotOf(int tab, int sub, int enc) {
	Slot s;
	if (enc < 0 || enc > 7)
		return s;
	auto ch = [&](int8_t page) { s.kind = K_CH; s.page = page; };
	auto det = [&](int8_t page, int8_t e) { s.kind = K_DETAIL; s.page = page; s.enc = e; };
	auto k = [&](uint8_t kind, int8_t e) { s.kind = kind; s.enc = e; };
	switch (tab) {
		case T_EQ:
			if (sub == 0) {
				static const int8_t p[8] = {cp::EQLO, cp::EQMID, cp::EQHI, cp::FILTER, cp::DRIVE, cp::WIDTH, cp::PAN, cp::LEVEL};
				ch(p[enc]);
			}
			else if (enc < 3)
				k(K_KILL, static_cast<int8_t>(enc));
			break;
		case T_COMP:
			if (sub == 0) {
				static const int8_t e[8] = {-1, 0, 1, 2, 3, 4, 6, 7};
				if (enc == 0)
					ch(cp::COMP);
				else
					det(cp::COMPD, e[enc]);
			}
			else if (enc == 0)
				det(cp::COMPD, 5);
			break;
		case T_DUCK:
			if (sub == 0)
				det(cp::DUCKD, static_cast<int8_t>(enc));
			else if (enc < 5)
				det(cp::GATE, static_cast<int8_t>(enc));
			break;
		case T_SENDS:
			if (enc < 4)
				k(K_SEND, static_cast<int8_t>(enc));
			else if (enc < 7)
				k(K_GROOVE, static_cast<int8_t>(enc - 4));  // (lot2012 rack)
			break;
		case T_BUSES: k(K_BUS, static_cast<int8_t>(enc)); break;
		case T_RETURNS:
			if (sub == 2)  // (lot1512 sounddesign) the followers
				k(K_AMP, static_cast<int8_t>(enc));
			else if (sub == 0)
				k(enc < 4 ? K_RET : K_RETDUCK, static_cast<int8_t>(enc & 3));
			else {
				static const int8_t e[8] = {0, 1, 2, 3, -1, -1, -1, 7};
				if (e[enc] >= 0)
					det(cp::SCBUS, e[enc]);
			}
			break;
		case T_MASTER:
			if (sub == 0)
				det(cp::MASTER, static_cast<int8_t>(enc));
			else if (sub == 1) {
				if (enc < 5)
					det(cp::MASTER2, static_cast<int8_t>(enc));
				else
					k(K_RACKLFO, static_cast<int8_t>(enc - 5));
			}
			else if (sub == 3) {  // (lot 2412)
				if (enc < 5)
					det(cp::XONE, static_cast<int8_t>(enc));
			}
			else if (enc == 0)
				k(K_MASTER, 0);
			else if (enc < 4)
				det(cp::CUE, static_cast<int8_t>(enc - 1));
			break;
		case T_MIX:
			if (sub == 0) {
				if (enc == 0)
					k(K_QUANT, 0);
				else if (enc == 1)
					k(K_GLIDE, 0);
				else if (enc == 2)
					k(K_ORDER, 0);
				else if (enc == 3)
					k(K_RACKNRG, 0);  // (lot 0812B)
				else if (enc == 4)
					k(K_GROUP, 0);  // (lot 1212 jointures)
				else
					k(K_VCA, static_cast<int8_t>(enc - 5));
			}
			else if (sub == 1)
				k(K_LIVE, static_cast<int8_t>(enc));
			else {  // (corr console, A16) GROUP
				static const uint8_t g[8] = {K_GRPSEL, K_GRPINS, K_GRPMIX, K_GRPINS, K_GRPMIX, K_GRPCOMP, K_GRPLEVEL, K_GROUP};
				k(g[enc], static_cast<int8_t>(enc == 3 || enc == 4 ? 1 : 0));
			}
			break;
		default: break;
	}
	return s;
}
/// The name over a slot that the console's tables do not name.
inline const char* slotName(const Slot& s) {
	static const char* kRet[4] = {"RET A", "RET B", "RET C", "RET D"};
	static const char* kDuck[4] = {"DUCK A", "DUCK B", "DUCK C", "DUCK D"};
	static const char* kSend[4] = {"SEND A", "SEND B", "SEND C", "SEND D"};
	static const char* kKill[3] = {"KILL LO", "KILL MID", "KILL HI"};
	switch (s.kind) {
		case K_KILL: return kKill[s.enc % 3];
		case K_SEND: return kSend[s.enc & 3];
		case K_RET: return kRet[s.enc & 3];
		case K_RETDUCK: return kDuck[s.enc & 3];
		case K_MASTER: return "MASTER";
		case K_QUANT: return "MUTE Q";
		case K_GLIDE: return "GLIDE";
		case K_ORDER: return "ORDER";
		case K_RACKNRG: return "RACK NRG";  // (lot 0812B)
		case K_GROUP: return "GROUP";  // (lot 1212 jointures)
		case K_VCA: return s.enc == 0 ? "VCA A" : s.enc == 1 ? "VCA B" : "VCA C";
		case K_GRPSEL: return "GROUP";  // (corr console, A16)
		case K_GRPINS: return s.enc ? "INS B" : "INS A";
		case K_GRPMIX: return s.enc ? "B MIX" : "A MIX";
		case K_GRPCOMP: return "COMP";
		case K_GRPLEVEL: return "LEVEL";
		case K_GROOVE: return s.enc == 0 ? "GROOVE" : s.enc == 1 ? "SWING" : "NUDGE";  // (lot2012 rack)
		default: return "";
	}
}

/// Every setting of the console of before is somewhere in the tabs (the
/// test walks them): true when (page, enc) of the console is reached.
inline bool reaches(int page, int enc) {
	for (int t = 0; t < kTabs; t++)
		for (int sb = 0; sb < kTabSubs[t]; sb++)
			for (int e = 0; e < 8; e++) {
				Slot s = slotOf(t, sb, e);
				if (s.page == page && (s.kind == K_CH || s.enc == enc))
					return true;
			}
	return false;
}

// --- (corr2 console, A10, U11) PRE / POST and the mute of each send ------------------------------
// Each channel of Core: `pre` / `mute`, a bit per bus (Core's keys "sendPre", "sendMute";
// absent = POST, open: the path of before, to the bit). A muted send moves in 5 ms
// (`g`, one per bus). PRE = the channel before its fader, after its mute (the mute's
// own ramp, without the fader's level).
constexpr float kSendMuteSeconds = 0.005f;
/// One sample of a send's mute gain `g` (toward 0 muted, 1 open), 5 ms end to end.
inline float sendGainStep(float& g, bool muted, float dt) {
	const float want = muted ? 0.f : 1.f, st = dt / kSendMuteSeconds;
	g = g < want ? (g + st < want ? g + st : want) : (g - st > want ? g - st : want);
	return g;
}
/// Nothing PRE, nothing muted, no gain on its way: the sends of before (to the bit).
inline bool sendsPlain(uint8_t pre, uint8_t mute, const float* g) {
	return !(pre | mute) && g[0] >= 1.f && g[1] >= 1.f && g[2] >= 1.f && g[3] >= 1.f;
}
/// The channel's fader is down (its ramp silent) but it still feeds a PRE send: not
/// muted, or its mute's own ramp still on its way down.
inline bool sendKeepsOn(uint8_t pre, bool closed, bool preSilent) { return pre != 0 && (!closed || !preSilent); }
/// What bus `b` takes of the channel: PRE = `preL` / `preR` (before the fader) x its
/// pan (`pc`, `ps`) x the mute's ramp `pg`; POST = `l` / `r` (after the fader); x the
/// send's level `sv` and its mute gain `g`.
inline void sendAdd(bool pre, float sv, float g, float preL, float preR, float pc, float ps, float pg, float l, float r, float& outL,
                    float& outR) {
	if (sv <= 0.f || g <= 0.f)
		return;
	outL += (pre ? preL * pc * pg : l) * sv * g;
	outR += (pre ? preR * ps * pg : r) * sv * g;
}

}  // namespace volume
