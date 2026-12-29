#pragma once
// CLAIRIÈRE — the pages of Push Core's console on the Push (Volume, the bank
// of Core's own eight channels): what the row above the pads, the encoders
// and the pads do on each page, the words of the display, and what Undo
// gives back. Push Core (a Rack module) copies its params into a Mix, lets
// these functions change it, and copies it back. Rack-free
// (tests/test_clairiere.cpp).
//
// The row above the pads = eight tabs, as the tabs of Device on the machines
// (a press on the tab shown = its next sub-page; the display always names the
// page: "MIXER  EQ MID 2/3"):
//   1 MIX       the encoders of the selected channel, as before: Level, Pan,
//               Send A, Send B, Return A, Return B, Master, Glide
//   2 LVL/PAN   LEVEL, then PAN: encoder n = channel n
//   3 SENDS     RV SEND, then EC SEND: encoder n = channel n (2026-11-18,
//               fix4: the tab was SEND A/B, its pages SEND A / SEND B; the
//               words of the machines are REVERB and ECHO, charter § 11)
//   4 EQ        EQ LO, EQ MID, EQ HI: encoder n = that band of channel n
//               (left = taken away, down to nothing; right = up to +12 dB)
//   5 FILTER    encoder n = the DJ filter of channel n (left LP, right HP)
//   6 COMP      encoder n = how much the 2A levels channel n
//   7 DUCK      encoder n = how deep channel n dips under FORÊT's kick
//   8 DRIVE     encoder n = how hard channel n is pushed into the 1A
// The pads are the faders on every page, as before (Mute / Solo + pad too),
// except on the EQ pages: rows 1-3 = the kills (LO, MID, HI) of each channel,
// a tap = in / out; rows 4-8 = the band of the page, from row 4 = taken away
// to row 6 = flat to row 8 = +12 dB, a tap = there.
//
// (2026-11-05, sound batch) More pages in four of the tabs, the details of
// the sound (core/Dyn.hpp, core/SharedFx.hpp); a press on the tab shown walks
// them, as before:
//   3 SENDS     RV SEND, EC SEND, REVERB (Core's shared reverb on Send A),
//               ECHO (Core's shared echo on Send B): encoders 1-8 = its settings
//   6 COMP      COMP, COMP+ (the selected channel's compressor in detail:
//               RATIO (its first position "2A" = the Leveler as before, then
//               a glue of 1.5:1 .. 20:1), THRESH, ATTACK, RELEASE (.. AUTO),
//               KNEE, SC HP, MAKEUP, MIX)
//   7 DUCK      DUCK, DUCK+ (SOURCE: FORET's kick or the audio of another
//               channel, DEPTH, ATTACK, HOLD, RELEASE, CURVE), GATE (THRESH,
//               ATTACK, HOLD, RELEASE, RANGE; THRESH at the bottom = off)
//   8 DRIVE     DRIVE, MASTER (Core's master bus: GLUE (its dry/wet: 0 = off),
//               THRESH, RATIO, ATTACK, RELEASE, SC HP, SAT (a soft
//               saturation of the sum: 0 = off), COLOR (every channel through
//               a light console saturation and the sum's crosstalk: OFF, SSL,
//               NEVE, TUBE))
// The pages of one channel's detail follow the selected channel (the last
// encoder turned on a page of one encoder a channel, or the MIX page's).
//
// (2026-11-12, final) One page more in two tabs, and the inserts:
//   7 DUCK      DUCK (its pads: the depths, red as far as the channel dips;
//               line 2: GR, SELF, +M), DUCK+ (+ 7 BAND FULL / LOW / SUB / MID, 8 SHAPE
//               USER / SOFT / HOUSE / PSY; SOURCE + HIT), GATE, SC BUS (the
//               side-chain bus of the whole rack: KEY, GHOST, LENGTH, VEL,
//               RET A, RET B, AMOUNT; core::ScBusSet)
//   8 DRIVE     ((lot 2412) and XONE, the DJ filter of the master)
//               DRIVE, MASTER, CUE, MASTER+ (CEILING, CEIL REL, RV LOCUT,
//               EL SENDS: OutSet)
//   INSERT, INSERT 2 (no tab): the selected channel's core::Insert, opened
//               by Add Effect on the console.
#include "../../core/FastMath.hpp"  // (r4 perf)
#include "Strip.hpp"
#include "../../core/SharedFx.hpp"
#include "../../core/Cue.hpp"  // (2026-11-05) wave 3: cue
#include "../../core/Sidechain.hpp"  // (2026-11-12) SC BUS
#include "../ecorce/Ceiling.hpp"     // (2026-11-12) MASTER+ CEILING: ECORCE's limiter, shared
#include "../../core/Insert.hpp"     // (2026-11-12) an insert on each channel
#include "../../core/ModuleBus.hpp"  // (2026-11-23, plateau) a bus's module in the Undo

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace clairiere {

enum Page {
	P_MIX, P_LEVEL, P_PAN, P_SENDA, P_SENDB, P_EQLO, P_EQMID, P_EQHI, P_FILTER, P_COMP, P_DUCK, P_DRIVE,
	// (2026-11-05) appended: a patch keeps the number of the page it was on
	P_REVERB, P_ECHO, P_COMPD, P_DUCKD, P_GATE, P_MASTER,
	P_CUE,  // (2026-11-05) wave 3: the headphones (core/Cue.hpp)
	P_SCBUS,    // (2026-11-12) DUCK 4/4: the side-chain bus of the whole rack (core/Sidechain.hpp)
	P_MASTER2,  // (2026-11-12) DRIVE 4/4: the ceiling, the reverb's low cut, the elements' sends
	// (2026-11-12) the selected channel's insert (core::Insert), in no tab: Add
	// Effect on the console opens INSERT, again INSERT 2, again INSERT.
	P_INSERT, P_INSERT2,
	P_WIDTH,  // (2026-11-19, REANALYSE4 console) LVL/PAN 3/3: the stereo width of each channel
	P_XONE,  // (lot 2412) DRIVE 5/5: a DJ table's filter on the master (machines/insert/x2412b/Xone.hpp)
	kPages
};
constexpr const char* kPageNames[kPages] = {"MIX",   "LEVEL",  "PAN",    "RV SEND", "EC SEND", "EQ LO",
                                            "EQ MID", "EQ HI", "FILTER", "COMP",   "DUCK",   "DRIVE",
                                            "REVERB", "ECHO",  "COMP+",  "DUCK+",  "GATE",   "MASTER",
                                            "CUE",    "SC BUS", "MASTER+", "INSERT", "INSERT 2", "WIDTH", "XONE"};
/// (2026-11-12) The pages of the selected channel's insert, and which sub-page (0, 1).
inline bool isInsertPage(int page) { return page == P_INSERT || page == P_INSERT2; }
inline int insertSub(int page) { return page == P_INSERT2 ? 1 : 0; }
/// Add Effect on the console: INSERT, then INSERT 2, then INSERT again.
inline int addEffectPage(int page) { return page == P_INSERT ? P_INSERT2 : P_INSERT; }

constexpr int kTabs = 8;
constexpr int kTabPagesMax = 5;
struct Tab {
	const char* name;  // on the display, 8 characters at most
	int count;         // its pages
	int pages[kTabPagesMax];
	int first() const { return pages[0]; }
};
constexpr Tab kTabList[kTabs] = {{"MIX", 1, {P_MIX}},
                                 {"LVL/PAN", 3, {P_LEVEL, P_PAN, P_WIDTH}},  // (REANALYSE4) + WIDTH
                                 {"SENDS", 4, {P_SENDA, P_SENDB, P_REVERB, P_ECHO}},  // (2026-11-18, fix4) was SEND A/B
                                 {"EQ", 3, {P_EQLO, P_EQMID, P_EQHI}},
                                 {"FILTER", 1, {P_FILTER}},
                                 {"COMP", 2, {P_COMP, P_COMPD}},
                                 {"DUCK", 4, {P_DUCK, P_DUCKD, P_GATE, P_SCBUS}},          // (2026-11-12) + SC BUS
                                 {"DRIVE", 5, {P_DRIVE, P_MASTER, P_CUE, P_MASTER2, P_XONE}}};  // (2026-11-05) wave 3: + CUE; (2026-11-12) + MASTER+

/// The place of `page` in its tab (0 for a page that is in none).
inline int subOf(int page) {
	for (const Tab& t : kTabList)
		for (int i = 0; i < t.count; i++)
			if (t.pages[i] == page)
				return i;
	return 0;
}
inline int tabOf(int page) {
	for (int t = 0; t < kTabs; t++)
		for (int i = 0; i < kTabList[t].count; i++)
			if (kTabList[t].pages[i] == page)
				return t;
	return 0;
}
inline bool isEqPage(int page) { return page >= P_EQLO && page <= P_EQHI; }
inline int bandOf(int page) { return page - P_EQLO; }
/// (2026-11-05) The pages of eight settings: Core's shared effects, the
/// master bus, the selected channel's dynamics.
inline bool isDetail(int page) { return page >= P_REVERB && page < kPages && page != P_WIDTH; }
/// (2026-11-13, r1) MASTER+ encoders 6-8 (free until then): Core's RACK LFO,
/// the MOD source of every machine (RATE, SHAPE, SYNC; core::ModLfo). The
/// knob of the LFO (ModLfo::K_RATE..K_SYNC), -1 = another setting.
inline int rackLfoKnob(int page, int enc) { return page == P_MASTER2 && enc >= 5 && enc <= 7 ? enc - 5 : -1; }
constexpr const char* kRackLfoNames[3] = {"LFO RATE", "LFO WAVE", "LFO SYNC"};
/// ... of them, those of the selected channel.
inline bool isChannelDetail(int page) { return page == P_COMPD || page == P_DUCKD || page == P_GATE; }
/// One encoder a channel (every page but MIX and the details).
inline bool perChannel(int page) { return page != P_MIX && !isDetail(page) && page >= 0 && page < kPages; }

/// Where the console is: the page shown, the sub-page each tab was left on.
struct Nav {
	int page = P_MIX;
	int sub[kTabs] = {};

	/// The button `tab` of the row: that tab where it was left; the tab shown:
	/// its next sub-page.
	void press(int tab) {
		if (tab < 0 || tab >= kTabs)
			return;
		const Tab& t = kTabList[tab];
		if (tabOf(page) == tab)
			sub[tab] = (sub[tab] + 1) % t.count;
		page = t.pages[sub[tab] % t.count];
	}
	void show(int p) {
		if (p < 0 || p >= kPages)
			p = P_MIX;
		page = p;
		sub[tabOf(p)] = subOf(p);
	}
	/// "EQ MID 2/3", "FILTER".
	void title(char* out, size_t size) const {
		const Tab& t = kTabList[tabOf(page)];
		if (t.count > 1)
			std::snprintf(out, size, "%s %d/%d", kPageNames[page], subOf(page) + 1, t.count);
		else
			std::snprintf(out, size, "%s", kPageNames[page]);
	}
};

/// (2026-11-12) MASTER+ (DRIVE 4/4): what keeps the master safe and clean.
///   CEILING   a true-peak limiter looking ahead (ECORCE's own,
///             machines/ecorce/Ceiling.hpp) at the very end of the master:
///             OFF, -0.1, -0.3, -1, -2, -3 dBTP of 10 V.
///   CEIL REL  its release: 10, 30, 100, 300 ms, AUTO.
///   RV LOCUT  a low cut on what goes into the shared reverb (its lows ring
///             3.9 s against 2.8 s in the mids): OFF, 80 .. 300 Hz.
///   EL SENDS  the sends of the elements (FORET's tracks...): FADER (the
///             channel's fader only, as before) or STRIP (also its cuts, its
///             DJ filter and its duck: SendShaper).
/// The defaults are a new Core's (ceiling at -1 dBTP, AUTO, 150 Hz, STRIP);
/// a patch without the key loads OFF, AUTO, OFF, FADER: as it sounded.
constexpr int kCeilings = 6;
constexpr float kCeilingDb[kCeilings] = {0.f, -0.1f, -0.3f, -1.f, -2.f, -3.f};  // [0] = OFF
constexpr int kCeilRels = 5;  // ecorce::kCeilReleaseSeconds, then AUTO
constexpr int kRevCuts = 6;
constexpr float kRevCutHz[kRevCuts] = {0.f, 80.f, 120.f, 150.f, 200.f, 300.f};
enum ElSends : uint8_t { ELSEND_FADER, ELSEND_STRIP, kElSends };
constexpr const char* kElSendNames[kElSends] = {"FADER", "STRIP"};
struct OutSet {
	float ceiling = 3.f;    // index kCeilingDb (-1 dBTP)
	float ceilRel = 4.f;    // AUTO
	float revLowCut = 3.f;  // index kRevCutHz (150 Hz)
	float elSends = 1.f;    // STRIP
	// (2026-11-13, ultime) EC LOCUT (encoder 5): the same low cut before every
	// engine of Send B. A new Core: 80 Hz; a patch without it (slot 5 saved at
	// 0 since 2026-11-12, or no key): OFF, the echo as it sounded.
	float echoLowCut = 1.f;  // index kRevCutHz (80 Hz)
	static int at(float v, int n) {
		int i = static_cast<int>(core::fast::lroundExact(v));  // (r4 perf) to the bit, no library call
		return i < 0 ? 0 : (i >= n ? n - 1 : i);
	}
	bool ceilingOn() const { return at(ceiling, kCeilings) > 0; }
	/// The ceiling in volts (10 V = 0 dBFS).
	float ceilingVolts() const {
		// (r4 perf) the volts of each ceiling worked out once (a pow at every sample before; the same numbers)
		static const struct Table {
			float v[kCeilings];
			Table() {
				for (int i = 0; i < kCeilings; i++)
					v[i] = 10.f * std::pow(10.f, kCeilingDb[i] / 20.f);
			}
		} table;
		return table.v[at(ceiling, kCeilings)];
	}
	int release() const { return at(ceilRel, kCeilRels); }
	float revLowCutHz() const { return kRevCutHz[at(revLowCut, kRevCuts)]; }
	bool sendsThroughStrip() const { return at(elSends, kElSends) == ELSEND_STRIP; }
	float echoLowCutHz() const { return kRevCutHz[at(echoLowCut, kRevCuts)]; }
	/// What a patch saved before 2026-11-12 had.
	static OutSet old() {
		OutSet o;
		o.ceiling = 0.f;
		o.revLowCut = 0.f;
		o.elSends = 0.f;
		o.echoLowCut = 0.f;
		return o;
	}
};

/// (lot 2412) XONE: the settings of the master's DJ filter, as numbers. The defaults
/// (LPF fully open, no LFO) are not in the path at all: the master to the bit.
struct XoneBus {
	float freq = 1.f, reso = 0.5f, type = 0.f, lfo = 0.f, rate = 4.f;
	ins25::XoneSet set() const {
		ins25::XoneSet s;
		s.freq = freq;
		s.reso = reso;
		s.type = static_cast<int>(type + 0.5f);
		s.lfo = lfo;
		s.rate = static_cast<int>(rate + 0.5f);
		return s;
	}
};

/// (2026-11-05) Core's master bus and its shared effects: one for the whole
/// console (in the Mix: Undo gives them back).
struct Bus {
	core::sfx::ReverbSet reverb;  // bus A's reverb (as before)
	core::sfx::EchoSet echo;      // bus B's echo (as before)
	MasterSet master;
	core::ScBusSet sc;  // (2026-11-12) DUCK 4/4 SC BUS
	OutSet out;         // (2026-11-12) DRIVE 4/4 MASTER+
	XoneBus xone;       // (lot 2412) DRIVE 5/5 XONE
	// (2026-11-20, volume2) The four buses: each one's TYPE family and the sets
	// it has beyond the two above (core/SharedFx.hpp BusMore); how far returns
	// C and D dip under the kick (A and B: sc.retA, sc.retB). A new Core:
	// A 224, B ECHO, C GRAINS, D SHIMMER; a patch of before: C, D off (old()).
	core::sfx::BusMore more[core::sfx::kBusCount];
	float retDuck[2] = {0.f, 0.f};
	Bus() {
		more[0].family = core::sfx::FAM_REVERB;
		more[1].family = core::sfx::FAM_ECHO;
		more[2].family = core::sfx::FAM_GRAINS;
		more[3].family = core::sfx::FAM_REVERB;
		more[3].reverb.engine = core::sfx::RV_SHIMMER;
	}
	core::sfx::BusRef ref(int b) {
		b = b < 0 ? 0 : (b >= core::sfx::kBusCount ? core::sfx::kBusCount - 1 : b);
		return core::sfx::BusRef{b == 0 ? &reverb : &more[b].reverb, b == 1 ? &echo : &more[b].echo, &more[b]};
	}
	/// What a patch saved before the four buses had: C and D off.
	void oldBuses() {
		for (int b = 2; b < core::sfx::kBusCount; b++) {
			core::sfx::BusRef r = ref(b);
			core::sfx::setBusType(r, 0);
		}
	}
	/// (2026-11-22, console) The four buses read back from a patch (Push Core's
	/// "buses" key; `saved` false = a patch of before volume2: A and B as their
	/// own keys left them, C and D off). `v[b]` / `n[b]`: the numbers of bus b.
	/// A and B are the global reverb and echo: a patch saved by volume2 whose A
	/// is not a reverb any more, or B not an echo, keeps what it chose; one whose
	/// family number is missing or broken comes back REVERB / ECHO.
	void restoreBuses(bool saved, const float (*v)[core::sfx::kBusMoreMax], const int* n) {
		for (int b = 0; b < core::sfx::kBusCount; b++)
			more[b] = core::sfx::BusMore();
		more[0].family = core::sfx::FAM_REVERB;
		more[1].family = core::sfx::FAM_ECHO;
		more[2].family = core::sfx::FAM_GRAINS;
		more[3].family = core::sfx::FAM_REVERB;
		more[3].reverb.engine = core::sfx::RV_SHIMMER;
		if (!saved) {
			oldBuses();
			return;
		}
		for (int b = 0; b < core::sfx::kBusCount; b++)
			if (v && n && n[b] > 0)
				core::sfx::unpackBusMore(more[b], b, v[b], n[b]);
	}
};

/// Everything the gestures of the console change, and what Undo gives back.
struct Mix {
	float level[kChannels] = {}, pan[kChannels] = {}, sendA[kChannels] = {}, sendB[kChannels] = {};
	float sendC[kChannels] = {}, sendD[kChannels] = {};  // (2026-11-20, volume2)
	uint8_t mute[kChannels] = {}, solo[kChannels] = {};
	float retA = 0.f, retB = 0.f, master = 0.f;
	float retC = 0.f, retD = 0.f;  // (volume2)
	Settings ch[kChannels];
	Bus bus;  // (2026-11-05)
	core::CueSet cue;  // (2026-11-05) wave 3: the headphones
	core::InsertState ins[kChannels];  // (2026-11-12) each channel's insert (none: the channel as before)
	core::modbus::ExtMix ext;  // (2026-11-23, plateau) the settings of a bus's module (Plateau, Chronoblob 2)
	uint32_t groove[kChannels] = {};  // (lot2012 rack) Push Core: each channel's GROOVE (core/Groove.hpp), 0 = none
	uint64_t cut = 0;  // (voies) Push Core: the machines cut alone out of a channel they share (core/ChannelOrder.hpp)
};

// --- the encoders ----------------------------------------------------------------
constexpr float kStep = 0.02f;      // one detent (Shift: a tenth)
constexpr float kSnap = 1e-4f;      // a bipolar value this close to the middle is the middle

inline float* valueOf(Mix& m, int page, int c) {
	Settings& s = m.ch[c];
	switch (page) {
		case P_LEVEL: return &m.level[c];
		case P_PAN: return &m.pan[c];
		case P_SENDA: return &m.sendA[c];
		case P_SENDB: return &m.sendB[c];
		case P_EQLO: case P_EQMID: case P_EQHI: return &s.eq[bandOf(page)];
		case P_FILTER: return &s.filter;
		case P_COMP: return &s.comp;
		case P_DUCK: return &s.duck;
		case P_DRIVE: return &s.drive;
		case P_WIDTH: return &s.width;  // (2026-11-19, REANALYSE4 console)
		default: return nullptr;
	}
}
inline bool bipolar(int page) { return page == P_PAN || isEqPage(page) || page == P_FILTER || page == P_WIDTH; }

/// (2026-11-19, REANALYSE4 console) WIDTH on a stereo sample: mid / side, the
/// side times 1 + width (-1 = mono, 0 = untouched, +1 = twice the side).
inline void widen(float width, float& l, float& r) {
	if (width == 0.f)
		return;
	float mid = 0.5f * (l + r), side = 0.5f * (l - r) * (1.f + width);
	l = mid + side;
	r = mid - side;
}

/// Encoder `enc` (0-7) turned by `delta` detents on a page of one encoder a
/// channel. False: nothing there (MIX is Core's own).
inline bool turn(Mix& m, int page, int enc, int delta, bool fine) {
	if (!perChannel(page) || enc < 0 || enc >= kChannels)
		return false;
	float* v = valueOf(m, page, enc);
	if (!v)
		return false;
	float step = kStep * (fine ? 0.1f : 1.f) * delta * (page == P_PAN ? 2.f : 1.f);
	float lo = bipolar(page) ? -1.f : 0.f;
	float x = clampf(*v + step, lo, 1.f);
	if (bipolar(page) && std::fabs(x) < kSnap)
		x = 0.f;
	if (!bipolar(page) && x < kSnap)
		x = 0.f;
	*v = x;
	// (2026-11-05) COMP in GLUE: the encoder is the macro of its detail.
	if (page == P_COMP && m.ch[enc].glue())
		glueMacro(m.ch[enc]);
	return true;
}

// --- (2026-11-05) the pages of eight settings ------------------------------------------
/// How a setting of a detail page moves and reads.
enum Law : uint8_t { LAW_LIN, LAW_LOG, LAW_LIST };
struct Knob {
	const char* name;  // <= 8 characters
	float lo, hi;      // its range (a list: 0 .. count - 1)
	uint8_t law;
	float step;        // LAW_LIN: per detent; LAW_LOG: the fraction of the range (in octaves) a detent
};
constexpr Knob kCompKnobs[8] = {{"RATIO", 0.f, kRatios - 1.f, LAW_LIST, 1.f},   {"THRESH", -40.f, 0.f, LAW_LIN, 0.5f},
                                {"ATTACK", 0.1f, 100.f, LAW_LOG, 0.02f},        {"RELEASE", 20.f, kAutoRelease, LAW_LOG, 0.02f},
                                {"KNEE", 0.f, 18.f, LAW_LIN, 0.5f},             {"SC HP", 0.f, kScHps - 1.f, LAW_LIST, 1.f},
                                {"MAKEUP", 0.f, 24.f, LAW_LIN, 0.25f},          {"MIX", 0.f, 1.f, LAW_LIN, 0.02f}};
constexpr Knob kDuckKnobs[8] = {{"SOURCE", 0.f, kDuckSources - 1.f, LAW_LIST, 1.f}, {"DEPTH", 0.f, 1.f, LAW_LIN, 0.02f},
                                {"ATTACK", 0.1f, 50.f, LAW_LOG, 0.02f},             {"HOLD", 0.f, 500.f, LAW_LIN, 5.f},
                                {"RELEASE", 10.f, 2000.f, LAW_LOG, 0.02f},          {"CURVE", 0.f, 1.f, LAW_LIN, 0.02f},
                                {"BAND", 0.f, kDuckBands - 1.f, LAW_LIST, 1.f},     {"SHAPE", 0.f, kDuckShapes - 1.f, LAW_LIST, 1.f}};  // (2026-11-12) 7-8
constexpr Knob kGateKnobs[8] = {{"THRESH", -80.f, 0.f, LAW_LIN, 0.5f}, {"ATTACK", 0.05f, 50.f, LAW_LOG, 0.02f},
                                {"HOLD", 0.f, 500.f, LAW_LIN, 5.f},     {"RELEASE", 5.f, 2000.f, LAW_LOG, 0.02f},
                                {"RANGE", -80.f, 0.f, LAW_LIN, 1.f},    {"", 0.f, 0.f, LAW_LIN, 0.f},
                                {"", 0.f, 0.f, LAW_LIN, 0.f},           {"", 0.f, 0.f, LAW_LIN, 0.f}};
constexpr Knob kMasterKnobs[8] = {{"GLUE", 0.f, 1.f, LAW_LIN, 0.02f},
                                  {"THRESH", -30.f, 0.f, LAW_LIN, 0.5f},
                                  {"RATIO", 0.f, kBusRatios - 1.f, LAW_LIST, 1.f},
                                  {"ATTACK", 0.f, kBusAttacks - 1.f, LAW_LIST, 1.f},
                                  {"RELEASE", 0.f, kBusReleases - 1.f, LAW_LIST, 1.f},
                                  {"SC HP", 0.f, kBusScHps - 1.f, LAW_LIST, 1.f},
                                  {"SAT", 0.f, 1.f, LAW_LIN, 0.02f},
                                  {"COLOR", 0.f, kColors - 1.f, LAW_LIST, 1.f}};
// (2026-11-05) wave 3: CUE (core/Cue.hpp).
constexpr Knob kCueKnobs[8] = {{"CUE LVL", 0.f, 1.f, LAW_LIN, 0.02f}, {"CUE MIX", 0.f, 1.f, LAW_LIN, 0.05f},
                               {"METRO", 0.f, 1.f, LAW_LIST, 1.f},     {"", 0.f, 0.f, LAW_LIN, 0.f},
                               {"", 0.f, 0.f, LAW_LIN, 0.f},           {"", 0.f, 0.f, LAW_LIN, 0.f},
                               {"", 0.f, 0.f, LAW_LIN, 0.f},           {"", 0.f, 0.f, LAW_LIN, 0.f}};
// (2026-11-12) DUCK 4/4 SC BUS (core::ScBusSet, core::ScConductor).
constexpr Knob kScBusKnobs[8] = {{"KEY", 0.f, core::kScKeys - 1.f, LAW_LIST, 1.f},       {"GHOST", 0.f, 1.f, LAW_LIST, 1.f},
                                 {"LENGTH", 0.f, core::kScLengths - 1.f, LAW_LIST, 1.f}, {"VEL", 0.f, 1.f, LAW_LIN, 0.02f},
                                 {"RV RET", 0.f, 1.f, LAW_LIN, 0.02f},                   {"EC RET", 0.f, 1.f, LAW_LIN, 0.02f},  // (fix4) were RET A / B
                                 {"", 0.f, 0.f, LAW_LIN, 0.f},                           {"AMOUNT", 0.f, 1.f, LAW_LIN, 0.02f}};
// (2026-11-12) DRIVE 4/4 MASTER+ (OutSet).
constexpr Knob kMaster2Knobs[8] = {{"CEILING", 0.f, kCeilings - 1.f, LAW_LIST, 1.f}, {"CEIL REL", 0.f, kCeilRels - 1.f, LAW_LIST, 1.f},
                                   {"RV LOCUT", 0.f, kRevCuts - 1.f, LAW_LIST, 1.f}, {"EL SENDS", 0.f, kElSends - 1.f, LAW_LIST, 1.f},
                                   {"EC LOCUT", 0.f, kRevCuts - 1.f, LAW_LIST, 1.f}, {"", 0.f, 0.f, LAW_LIN, 0.f},  // (2026-11-13) 5
                                   {"", 0.f, 0.f, LAW_LIN, 0.f},                     {"", 0.f, 0.f, LAW_LIN, 0.f}};

// (lot 2412) DRIVE 5/5 XONE (XoneBus).
constexpr Knob kXoneKnobs[8] = {{"FREQ", 0.f, 1.f, LAW_LIN, 0.02f}, {"RESO", 0.f, 1.f, LAW_LIN, 0.02f},
                                {"TYPE", 0.f, ins25::XT_COUNT - 1.f, LAW_LIST, 1.f}, {"LFO", 0.f, 1.f, LAW_LIN, 0.02f},
                                {"RATE", 0.f, ins25::kXoneRates - 1.f, LAW_LIST, 1.f}, {"", 0.f, 0.f, LAW_LIN, 0.f},
                                {"", 0.f, 0.f, LAW_LIN, 0.f}, {"", 0.f, 0.f, LAW_LIN, 0.f}};

/// The setting under encoder `enc` of a detail page (`sel` = the selected
/// channel), and how it moves; nullptr: nothing there.
inline float* detailValue(Mix& m, int page, int sel, int enc, const Knob** knob) {
	if (enc < 0 || enc >= 8 || sel < 0 || sel >= kChannels)
		return nullptr;
	Settings& s = m.ch[sel];
	MasterSet& b = m.bus.master;
	float* v = nullptr;
	const Knob* k = nullptr;
	switch (page) {
		case P_COMPD: {
			float* t[8] = {&s.cRatio, &s.cThresh, &s.cAttack, &s.cRelease, &s.cKnee, &s.cScHp, &s.cMakeup, &s.cMix};
			v = t[enc];
			k = &kCompKnobs[enc];
			break;
		}
		case P_DUCKD: {
			float* t[8] = {&s.dSource, &s.duck, &s.dAttack, &s.dHold, &s.dRelease, &s.dCurve, &s.dBand, &s.dShape};
			v = t[enc];
			k = &kDuckKnobs[enc];
			break;
		}
		case P_GATE: {
			float* t[8] = {&s.gThresh, &s.gAttack, &s.gHold, &s.gRelease, &s.gRange, nullptr, nullptr, nullptr};
			v = t[enc];
			k = &kGateKnobs[enc];
			break;
		}
		case P_MASTER: {
			float* t[8] = {&b.glue, &b.thresh, &b.ratio, &b.attack, &b.release, &b.scHp, &b.sat, &b.color};
			v = t[enc];
			k = &kMasterKnobs[enc];
			break;
		}
		case P_CUE: {  // (2026-11-05) wave 3
			float* t[8] = {&m.cue.level, &m.cue.blend, &m.cue.metro, nullptr, nullptr, nullptr, nullptr, nullptr};
			v = t[enc];
			k = &kCueKnobs[enc];
			break;
		}
		case P_SCBUS: {  // (2026-11-12)
			core::ScBusSet& b2 = m.bus.sc;
			float* t[8] = {&b2.key, &b2.ghost, &b2.length, &b2.vel, &b2.retA, &b2.retB, nullptr, &b2.amount};
			v = t[enc];
			k = &kScBusKnobs[enc];
			break;
		}
		case P_MASTER2: {  // (2026-11-12)
			OutSet& o = m.bus.out;
			float* t[8] = {&o.ceiling, &o.ceilRel, &o.revLowCut, &o.elSends, &o.echoLowCut, nullptr, nullptr, nullptr};
			v = t[enc];
			k = &kMaster2Knobs[enc];
			break;
		}
		case P_XONE: {  // (lot 2412)
			XoneBus& x = m.bus.xone;
			float* t[8] = {&x.freq, &x.reso, &x.type, &x.lfo, &x.rate, nullptr, nullptr, nullptr};
			v = t[enc];
			k = &kXoneKnobs[enc];
			break;
		}
		default: break;
	}
	if (knob)
		*knob = k;
	return v;
}

/// (2026-11-12) DUCK+ SHAPE: a shape writes ATTACK, HOLD, RELEASE, CURVE.
inline void applyDuckShape(Settings& s) {
	int i = static_cast<int>(std::lround(s.dShape));
	if (i <= DSHAPE_USER || i >= kDuckShapes)
		return;
	const DuckShapeSet& d = kDuckShapeList[i];
	s.dAttack = d.attack;
	s.dHold = d.hold;
	s.dRelease = d.release;
	s.dCurve = d.curve;
}

/// Encoder `enc` of a detail page turned. False: nothing there, or nothing moved.
inline bool detailTurn(Mix& m, int page, int sel, int enc, int delta, bool fine) {
	if (delta == 0)
		return false;
	if (page == P_REVERB)
		return core::sfx::reverbTurn(m.bus.reverb, enc, delta, fine);
	if (page == P_ECHO)
		return core::sfx::echoTurn(m.bus.echo, enc, delta, fine);
	const Knob* k = nullptr;
	float* v = detailValue(m, page, sel, enc, &k);
	if (!v || !k)
		return false;
	float was = *v;
	float f = fine ? 0.1f : 1.f;
	if (k->law == LAW_LIST)
		*v = clampf(static_cast<float>(std::lround(*v)) + (delta > 0 ? 1.f : -1.f), k->lo, k->hi);
	else if (k->law == LAW_LOG) {
		float lo = k->lo > 1e-3f ? k->lo : 1e-3f;
		float x = (*v > lo ? *v : lo) * std::pow(k->hi / lo, k->step * f * delta);
		*v = clampf(x, k->lo, k->hi);
	}
	else
		*v = clampf(*v + k->step * f * delta, k->lo, k->hi);
	if (page == P_DUCKD && enc == 1 && *v < kSnap)
		*v = 0.f;
	// (2026-11-12) SHAPE writes its four settings; one of them turned by hand = USER.
	if (page == P_DUCKD && *v != was) {
		if (enc == 7)
			applyDuckShape(m.ch[sel]);
		else if (enc >= 2 && enc <= 5)
			m.ch[sel].dShape = 0.f;
	}
	if (page == P_SCBUS && enc == 3 && *v > 1.f - kSnap)
		*v = 1.f;  // VEL at its top is all of it (the bus as before)
	if (page == P_SCBUS && enc == 7 && *v > 1.f - kSnap)
		*v = 1.f;
	return *v != was;
}

/// The name and the value over encoder `enc` of a detail page, 8 characters each.
inline void detailText(const Mix& mc, int page, int sel, int enc, char* name, size_t ns, char* out, size_t size) {
	Mix& m = const_cast<Mix&>(mc);
	if (ns)
		name[0] = 0;
	if (size)
		out[0] = 0;
	if (page == P_REVERB) {
		if (enc >= 0 && enc < core::sfx::kReverbSlots) {
			std::snprintf(name, ns, "%s", core::sfx::reverbName(m.bus.reverb, enc));  // (2026-11-13) it follows the engine
			core::sfx::reverbText(m.bus.reverb, enc, out, size);
		}
		return;
	}
	if (page == P_ECHO) {
		if (enc >= 0 && enc < core::sfx::kEchoSlots) {
			std::snprintf(name, ns, "%s", core::sfx::echoName(m.bus.echo, enc));  // (2026-11-13)
			core::sfx::echoText(m.bus.echo, enc, out, size);
		}
		return;
	}
	const Knob* k = nullptr;
	float* vp = detailValue(m, page, sel, enc, &k);
	if (!vp || !k)
		return;
	std::snprintf(name, ns, "%s", k->name);
	float v = *vp;
	const Settings& s = m.ch[sel];
	int i = static_cast<int>(std::lround(v));
	auto ms = [&](float x) {
		if (x < 10.f)
			std::snprintf(out, size, "%.1fms", static_cast<double>(x));
		else if (x < 1000.f)
			std::snprintf(out, size, "%dms", static_cast<int>(std::lround(x)));
		else
			std::snprintf(out, size, "%.2fs", static_cast<double>(x / 1000.f));
	};
	auto pct = [&](float x) { std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(x * 100.f))); };
	switch (page) {
		case P_COMPD:
			if (enc == 0) {
				if (i <= 0)
					std::snprintf(out, size, "2A");
				else
					std::snprintf(out, size, "%g:1", static_cast<double>(kRatioList[i < kRatios ? i : kRatios - 1]));
				return;
			}
			if (!s.glue()) {
				std::snprintf(out, size, "--");  // the 2A has its one knob only
				return;
			}
			if (enc == 1 || enc == 4 || enc == 6)
				std::snprintf(out, size, "%.1fdB", static_cast<double>(v));
			else if (enc == 2)
				ms(v);
			else if (enc == 3) {
				if (v >= kAutoRelease - 0.5f)
					std::snprintf(out, size, "AUTO");
				else
					ms(v);
			}
			else if (enc == 5) {
				float hz = kScHpList[i < 0 ? 0 : (i >= kScHps ? kScHps - 1 : i)];
				if (hz <= 0.f)
					std::snprintf(out, size, "OFF");
				else
					std::snprintf(out, size, "%dHz", static_cast<int>(hz));
			}
			else
				pct(v);
			return;
		case P_DUCKD:
			if (enc == 0) {
				if (i <= 0)
					std::snprintf(out, size, "KICK");
				else if (i == kDuckHit)
					std::snprintf(out, size, "HIT");  // (2026-11-12)
				else
					std::snprintf(out, size, "CH %d", duckSourceChannel(i) + 1);  // (volume2) 10..17 = CH 9-16
			}
			else if (enc == 6)  // (2026-11-12)
				std::snprintf(out, size, "%s", kDuckBandNames[s.duckBand()]);
			else if (enc == 7)
				std::snprintf(out, size, "%s", kDuckShapeNames[i < 0 ? 0 : (i >= kDuckShapes ? kDuckShapes - 1 : i)]);
			else if (enc == 1)
				std::snprintf(out, size, v <= 0.f ? "off" : "%d%%", static_cast<int>(std::lround(v * 100.f)));
			else if (enc == 5)
				pct(v);
			else
				ms(v);
			return;
		case P_GATE:
			if (enc == 0) {
				if (v <= core::dyn::kGateOffDb + 0.01f)
					std::snprintf(out, size, "OFF");
				else
					std::snprintf(out, size, "%.1fdB", static_cast<double>(v));
			}
			else if (enc == 4)
				std::snprintf(out, size, v <= -79.9f ? "SHUT" : "%.0fdB", static_cast<double>(v));
			else
				ms(v);
			return;
		case P_MASTER:
			switch (enc) {
				case 0: std::snprintf(out, size, v <= 0.f ? "OFF" : "%d%%", static_cast<int>(std::lround(v * 100.f))); return;
				case 1: std::snprintf(out, size, "%.1fdB", static_cast<double>(v)); return;
				case 2: std::snprintf(out, size, "%g:1", static_cast<double>(kBusRatioList[i < 0 ? 0 : (i >= kBusRatios ? kBusRatios - 1 : i)])); return;
				case 3: ms(kBusAttackList[i < 0 ? 0 : (i >= kBusAttacks ? kBusAttacks - 1 : i)]); return;
				case 4: {
					float r = kBusReleaseList[i < 0 ? 0 : (i >= kBusReleases ? kBusReleases - 1 : i)];
					if (r >= kAutoRelease)
						std::snprintf(out, size, "AUTO");
					else
						ms(r);
					return;
				}
				case 5: {
					float hz = kBusScHpList[i < 0 ? 0 : (i >= kBusScHps ? kBusScHps - 1 : i)];
					if (hz <= 0.f)
						std::snprintf(out, size, "OFF");
					else
						std::snprintf(out, size, "%dHz", static_cast<int>(hz));
					return;
				}
				case 6: std::snprintf(out, size, v <= 0.f ? "OFF" : "%d%%", static_cast<int>(std::lround(v * 100.f))); return;
				case 7: std::snprintf(out, size, "%s", kColorNames[m.bus.master.colorIndex()]); return;
				default: return;
			}
		case P_CUE:  // (2026-11-05) wave 3
			if (enc == 0)
				core::cueLevelText(v, out, size);
			else if (enc == 1)
				core::cueBlendText(v, out, size);
			else
				std::snprintf(out, size, v > 0.5f ? "ON" : "OFF");
			return;
		case P_SCBUS:  // (2026-11-12)
			switch (enc) {
				case 0:
					if (i <= core::SCKEY_FORET)
						std::snprintf(out, size, "FORET");
					else if (i == core::SCKEY_CLOCK)
						std::snprintf(out, size, "CLOCK");
					else
						std::snprintf(out, size, "CH %d", m.bus.sc.keyChannel() + 1);
					return;
				case 1: std::snprintf(out, size, v > 0.5f ? "ON" : "OFF"); return;
				case 2: std::snprintf(out, size, "%s", core::kScLengthNames[m.bus.sc.lengthIndex()]); return;
				case 4: case 5: std::snprintf(out, size, v <= 0.f ? "off" : "%d%%", static_cast<int>(std::lround(v * 100.f))); return;
				default: pct(v); return;
			}
		case P_XONE:  // (lot 2412)
			switch (enc) {
				case 0: ins25::valueText(ins25::P_XONE, 0, v, out, size); return;
				case 2: std::snprintf(out, size, "%s", ins25::kLabelsXone[OutSet::at(v, ins25::XT_COUNT)]); return;
				case 3: std::snprintf(out, size, v <= 0.f ? "OFF" : "%d%%", static_cast<int>(std::lround(v * 100.f))); return;
				case 4: std::snprintf(out, size, "%s", ins25::kLabelsXoneRate[OutSet::at(v, ins25::kXoneRates)]); return;
				default: pct(v); return;
			}
		case P_MASTER2:  // (2026-11-12)
			switch (enc) {
				case 0: {
					int c = OutSet::at(v, kCeilings);
					if (c <= 0)
						std::snprintf(out, size, "OFF");
					else
						std::snprintf(out, size, "%.1fdB", static_cast<double>(kCeilingDb[c]));
					return;
				}
				case 1: {
					int c = OutSet::at(v, kCeilRels);
					if (c >= kCeilRels - 1)
						std::snprintf(out, size, "AUTO");
					else
						ms(1000.f * ecorce::kCeilReleaseSeconds[c]);
					return;
				}
				case 2:
				case 4: {  // (2026-11-13) EC LOCUT reads as RV LOCUT
					float hz = kRevCutHz[OutSet::at(v, kRevCuts)];
					if (hz <= 0.f)
						std::snprintf(out, size, "OFF");
					else
						std::snprintf(out, size, "%dHz", static_cast<int>(hz));
					return;
				}
				case 3: std::snprintf(out, size, "%s", kElSendNames[OutSet::at(v, kElSends)]); return;
				default: return;
			}
		default: return;
	}
}

// --- the pads of the EQ pages --------------------------------------------------
constexpr int kKillRows = 3;  // rows 1-3 (0-2 from the bottom): LO, MID, HI
/// Rows 4-8 (3-7 from the bottom): the band of the page.
constexpr float kEqRowValue[5] = {-1.f, -0.5f, 0.f, 0.6f, 1.f};

/// The row (3-7) that shows a band value: the nearest of kEqRowValue.
inline int eqRowOf(float v) {
	int best = 0;
	for (int i = 1; i < 5; i++)
		if (std::fabs(v - kEqRowValue[i]) < std::fabs(v - kEqRowValue[best]))
			best = i;
	return kKillRows + best;
}
/// A pad of an EQ page (Mute and Solo held are Core's, before this).
inline void eqPad(Mix& m, int page, int row, int col) {
	if (!isEqPage(page) || col < 0 || col >= kChannels || row < 0 || row > 7)
		return;
	Settings& s = m.ch[col];
	if (row < kKillRows)
		s.kill[row] = !s.kill[row];
	else
		s.eq[bandOf(page)] = kEqRowValue[row - kKillRows];
}

// --- (2026-11-12) the pads of DUCK 1/4 -----------------------------------------------
/// The pads lit in a column for a depth: 0 (off) .. 8 (100 %).
inline int duckRowOf(float depth) {
	int n = static_cast<int>(std::lround(clampf(depth, 0.f, 1.f) * 8.f));
	return depth > 0.f && n < 1 ? 1 : n;
}
/// A pad of DUCK 1/4: row `row` (0 = the bottom) = a depth of (row + 1) / 8;
/// the top lit pad again = off. Mute and Solo held are Core's, before this.
inline void duckPad(Mix& m, int row, int col) {
	if (col < 0 || col >= kChannels || row < 0 || row > 7)
		return;
	Settings& s = m.ch[col];
	if (duckRowOf(s.duck) == row + 1)
		s.duck = 0.f;
	else
		s.duck = (row + 1) / 8.f;
}

// --- the display -----------------------------------------------------------------
/// The value of channel `c` on a page, 8 characters at most.
inline void valueText(const Mix& m, int page, int c, char* out, size_t size) {
	const Settings& s = m.ch[c];
	auto db = [&](float level) {
		float g = level <= 0.f ? 0.f : level * level;  // Core's fader law
		if (g <= 0.0001f)
			std::snprintf(out, size, "-inf");
		else
			std::snprintf(out, size, "%+.1fdB", 20.f * std::log10(g));
	};
	switch (page) {
		case P_LEVEL: db(m.level[c]); return;
		case P_PAN: {
			float p = m.pan[c];
			if (std::fabs(p) < 0.02f)
				std::snprintf(out, size, "C");
			else
				std::snprintf(out, size, "%d%c", static_cast<int>(std::fabs(p) * 100.f + 0.5f), p < 0 ? 'L' : 'R');
			return;
		}
		case P_SENDA: std::snprintf(out, size, "%d%%", static_cast<int>(m.sendA[c] * 100.f + 0.5f)); return;
		case P_SENDB: std::snprintf(out, size, "%d%%", static_cast<int>(m.sendB[c] * 100.f + 0.5f)); return;
		case P_WIDTH:  // (2026-11-19, REANALYSE4 console)
			if (s.width <= -1.f)
				std::snprintf(out, size, "MONO");
			else
				std::snprintf(out, size, "%d%%", static_cast<int>((1.f + s.width) * 100.f + 0.5f));
			return;
		case P_EQLO: case P_EQMID: case P_EQHI: {
			int b = bandOf(page);
			float v = s.eq[b];
			if (s.kill[b])
				std::snprintf(out, size, "KILL");
			else if (v == 0.f)
				std::snprintf(out, size, "0dB");
			else if (v < 0.f) {
				float g = cutGain(v, false);
				if (g <= 0.f)
					std::snprintf(out, size, "-inf");
				else
					std::snprintf(out, size, "%.1fdB", 20.f * std::log10(g));
			}
			else
				std::snprintf(out, size, "+%.1fdB", static_cast<double>(sweep::boostDb(v)));
			return;
		}
		case P_FILTER: {
			float v = s.filter;
			auto hz = [&](const char* kind, float f) {
				if (f >= 1000.f)
					std::snprintf(out, size, f < 9950.f ? "%s %.1fk" : "%s %.0fk", kind, static_cast<double>(f / 1000.f));
				else
					std::snprintf(out, size, "%s %.0f", kind, static_cast<double>(f));
			};
			if (v == 0.f)
				std::snprintf(out, size, "OFF");
			else if (v < 0.f)
				hz("LP", sweep::filterHz(v));
			else
				hz("HP", sweep::filterHz(v));
			return;
		}
		case P_COMP: case P_DUCK: case P_DRIVE: {
			float v = page == P_COMP ? s.comp : page == P_DUCK ? s.duck : s.drive;
			if (v == 0.f)
				std::snprintf(out, size, "off");
			else
				std::snprintf(out, size, "%d%%", static_cast<int>(v * 100.f + 0.5f));
			return;
		}
		default: std::snprintf(out, size, "%s", ""); return;
	}
}

/// A level meter in 8 characters: '|' for every 6 dB above -42 dB of the
/// channel's peak (`peak`: 1 = 5 V, the nominal level), "CLIP" past +6 dB.
inline void meterText(float peak, char* out, size_t size) {
	if (size < 9)
		return;
	if (!(peak > 0.f)) {
		std::snprintf(out, size, ".");
		return;
	}
	float db = 20.f * std::log10(peak);
	if (db > 6.f) {
		std::snprintf(out, size, "||||CLIP");
		return;
	}
	int n = static_cast<int>(std::floor((db + 42.f) / 6.f));
	n = n < 0 ? 0 : (n > 8 ? 8 : n);
	if (n == 0) {
		std::snprintf(out, size, ".");
		return;
	}
	std::memset(out, '|', static_cast<size_t>(n));
	out[n] = 0;
}

// --- the patch -------------------------------------------------------------------
/// (2026-11-05) The detail of a channel's dynamics, under its own key
/// ("clairiere_dyn"): COMP+ (8), DUCK+ (5: the depth is DUCK's), GATE (5).
constexpr int kSavedDyn = 18;
inline void packDyn(const Settings& s, float* v) {
	const float t[kSavedDyn] = {s.cRatio,  s.cThresh, s.cAttack, s.cRelease, s.cKnee,   s.cScHp,
	                            s.cMakeup, s.cMix,    s.dSource, s.dAttack,  s.dHold,   s.dRelease,
	                            s.dCurve,  s.gThresh, s.gAttack, s.gHold,    s.gRelease, s.gRange};
	for (int i = 0; i < kSavedDyn; i++)
		v[i] = t[i];
}
/// Into `s` (its other settings kept): `n` numbers; missing or nonsense = the default.
inline void unpackDyn(Settings& s, const float* v, int n) {
	Settings d;
	float* t[kSavedDyn] = {&s.cRatio,  &s.cThresh, &s.cAttack, &s.cRelease, &s.cKnee,   &s.cScHp,
	                       &s.cMakeup, &s.cMix,    &s.dSource, &s.dAttack,  &s.dHold,   &s.dRelease,
	                       &s.dCurve,  &s.gThresh, &s.gAttack, &s.gHold,    &s.gRelease, &s.gRange};
	const Knob* k[kSavedDyn] = {&kCompKnobs[0], &kCompKnobs[1], &kCompKnobs[2], &kCompKnobs[3], &kCompKnobs[4],
	                            &kCompKnobs[5], &kCompKnobs[6], &kCompKnobs[7], &kDuckKnobs[0], &kDuckKnobs[2],
	                            &kDuckKnobs[3], &kDuckKnobs[4], &kDuckKnobs[5], &kGateKnobs[0], &kGateKnobs[1],
	                            &kGateKnobs[2], &kGateKnobs[3], &kGateKnobs[4]};
	const float def[kSavedDyn] = {d.cRatio,  d.cThresh, d.cAttack, d.cRelease, d.cKnee,   d.cScHp,
	                              d.cMakeup, d.cMix,    d.dSource, d.dAttack,  d.dHold,   d.dRelease,
	                              d.dCurve,  d.gThresh, d.gAttack, d.gHold,    d.gRelease, d.gRange};
	for (int i = 0; i < kSavedDyn; i++) {
		float x = i < n && v && std::isfinite(v[i]) ? v[i] : def[i];
		x = clampf(x, k[i]->lo, k[i]->hi);
		if (k[i]->law == LAW_LIST)
			x = static_cast<float>(std::lround(x));
		*t[i] = x;
	}
}
/// The master bus as numbers ("clairiere_master"): MasterSet in its order.
constexpr int kSavedMaster = 8;
inline void packMaster(const MasterSet& b, float* v) {
	MasterSet t = b;
	Mix m;
	m.bus.master = t;
	for (int i = 0; i < kSavedMaster; i++)
		v[i] = *detailValue(m, P_MASTER, 0, i, nullptr);
}
inline MasterSet unpackMaster(const float* v, int n) {
	Mix m;
	for (int i = 0; i < kSavedMaster && i < n; i++) {
		const Knob* k = nullptr;
		float* x = detailValue(m, P_MASTER, 0, i, &k);
		if (x && k && v && std::isfinite(v[i]))
			*x = k->law == LAW_LIST ? static_cast<float>(std::lround(clampf(v[i], k->lo, k->hi))) : clampf(v[i], k->lo, k->hi);
	}
	return m.bus.master;
}

/// (2026-11-12) A page of eight settings of the bus as numbers, in the order
/// of its encoders (an encoder with nothing on it: 0), under a key of its own
/// ("scbus", "out"); back from the patch, `n` numbers clamped to their range,
/// the others left as they are in `m` (the caller decides what a missing key
/// means: the defaults, or what a patch of before had).
constexpr int kSavedPage = 8;
inline void packPage(const Mix& mc, int page, float* v) {
	Mix m = mc;
	for (int i = 0; i < kSavedPage; i++) {
		float* x = detailValue(m, page, 0, i, nullptr);
		v[i] = x ? *x : 0.f;
	}
}
inline void unpackPage(Mix& m, int page, const float* v, int n) {
	for (int i = 0; i < kSavedPage && i < n; i++) {
		const Knob* k = nullptr;
		float* x = detailValue(m, page, 0, i, &k);
		if (x && k && v && std::isfinite(v[i]))
			*x = k->law == LAW_LIST ? static_cast<float>(std::lround(clampf(v[i], k->lo, k->hi))) : clampf(v[i], k->lo, k->hi);
	}
}
/// (2026-11-12) DUCK+ BAND and SHAPE of a channel ("dyn2": two numbers a
/// channel; missing = FULL, USER).
constexpr int kSavedDyn2 = 2;
inline void packDyn2(const Settings& s, float* v) {
	v[0] = s.dBand;
	v[1] = s.dShape;
}
inline void unpackDyn2(Settings& s, const float* v, int n) {
	s.dBand = n > 0 && v && std::isfinite(v[0]) ? static_cast<float>(std::lround(clampf(v[0], 0.f, kDuckBands - 1.f))) : 0.f;
	s.dShape = n > 1 && v && std::isfinite(v[1]) ? static_cast<float>(std::lround(clampf(v[1], 0.f, kDuckShapes - 1.f))) : 0.f;
}

/// One channel as numbers, for the patch: eq LO, MID, HI, kill LO, MID, HI,
/// filter, comp, duck, drive.
constexpr int kSaved = 10;
inline void pack(const Settings& s, float* v) {
	for (int b = 0; b < kBands; b++) {
		v[b] = s.eq[b];
		v[kBands + b] = s.kill[b] ? 1.f : 0.f;
	}
	v[6] = s.filter;
	v[7] = s.comp;
	v[8] = s.duck;
	v[9] = s.drive;
}
/// Back from the patch: `n` numbers (fewer, or none, in an older patch: the
/// rest stays neutral), each one clamped; nonsense is neutral.
inline Settings unpack(const float* v, int n) {
	Settings s;
	auto at = [&](int i, float lo) {
		if (i >= n || !std::isfinite(v[i]))
			return 0.f;
		float x = clampf(v[i], lo, 1.f);
		return std::fabs(x) < kSnap ? 0.f : x;
	};
	for (int b = 0; b < kBands; b++) {
		s.eq[b] = at(b, -1.f);
		s.kill[b] = at(kBands + b, 0.f) > 0.5f;
	}
	s.filter = at(6, -1.f);
	s.comp = at(7, 0.f);
	s.duck = at(8, 0.f);
	s.drive = at(9, 0.f);
	return s;
}

}  // namespace clairiere
