#pragma once
// The assignable jacks of the seven machines (the lot "prises assignables",
// 25/10/2026): four MOD inputs whose target the player chooses, and two CV
// OUT whose source he chooses. Pure C++17, no Rack header, nothing allocated
// after construction (tests/test_modin.cpp; RACINE, the pilot, in
// tests/test_racine.cpp). The Rack side (the right-click menus, the labels
// under the jacks) is facades/ModMenu.hpp.
//
//   ModTable  the settings a MOD jack can aim at, built ONCE from the machine's
//             own Device tabs (TabSet + what each encoder of each page turns):
//             the machine does not describe its settings a second time. Each
//             has a key (saved in the patch: a later version whose ids moved
//             still finds it), the element it belongs to ("A", "3", "" for the
//             whole machine), its name, the tab it is on, and the machine's
//             own index (`ref`, RACINE: the Rack param id). Key -> index is
//             looked up when assigning and loading, never on the audio thread.
//             It also lists the CV OUT sources: OFF, LFO, ENERGY, MORPH, the
//             machine's natural ones (envelope, pitch, gate...), then every
//             setting.
//   ModAssign what the player assigned (targets, amounts, CV OUT sources):
//             plain data, saved with the patch ("modIn" / "cvOut"), kept by the
//             machine's Undo, NOT in its scenes nor in its own bank (it is the
//             player's cabling, like the duck).
//   ModIn     the jacks as they are now (volts, cabled or not), the learn
//             gesture, the asks of the right-click menus (UI thread -> audio
//             thread, one atomic), the per-sample offset, the CV OUT volts, and
//             the two Push sub-pages of MOD: CV IN and CV OUT.
//
// The function, the same on the seven machines:
//   * a MOD jack adds cv / 5 V x amount x (the whole travel of the setting) to
//     the setting, without moving its knob (like an LFO); the result is kept in
//     the setting's range; a jack with no cable or no target does nothing;
//     amount -100 % ... +100 %, +50 % by default (a cable is heard at once);
//   * a CV OUT gives its source: 0..10 V for what is unipolar, +/-5 V for what
//     is bipolar (an LFO, a setting whose range crosses zero), 1 V/oct for a
//     pitch, 0 / 10 V for a gate;
//   * at the Push, Device > MOD: sub-page CV IN (encoders 1-4 = the target of
//     MOD 1-4, through the settings in the order of the tabs, the display
//     "A:FILTRE / Cutoff"; encoders 5-8 = the amounts), sub-page CV OUT
//     (encoders 1-2 = the source of CV OUT 1-2; 3-4 = what they give, in
//     volts). On both, the pads of row 8 under the encoders are LEARN (lit =
//     cabled, blinking = learning): tap = "MOD 1: TURN A CONTROL", then the
//     first encoder turned in any tab is the target (its value does not move);
//     tap again = learn off; Delete + pad = the target / source cleared;
//   * a setting a cabled jack modulates shows its value as it plays, with '~';
//     the header gets the badge MOD (modBadge) while a cabled jack has a target.
//
// How a machine plugs it (RACINE: machines/racine/PushRacine.hpp, the guide in
// core/README_charte.md):
//   1. a static ModTable built by build(kTabs, elements, describe) (+ naturals);
//   2. a ModIn in the surface, its `a` (ModAssign) in the Undo state;
//   3. per sample: setJacks(), then apply() on the values the engine reads,
//      then cvVolts() for the two CV OUT;
//   4. Device: two more sub-pages of MOD; their encoders -> turnTarget /
//      turnAmount / turnSource, their row 8 -> padSlot + learn / clear,
//      drawInPage / drawOutPage / drawPads; any encoder of a tab ->
//      learnWants + learnTurn first;
//   5. the module: amounts = Rack params added at the end, the jacks added at
//      the end, "modIn" / "cvOut" in the JSON by key (targetKey,
//      setTargetKey, sourceKey, setSourceKey), takeAsk() in process().
#include "Families.hpp"  // (2026-12-24, familles) the long lists by families
#include "Shared.hpp"
#include "Tabs.hpp"
#include "RackMod.hpp"  // (2026-11-12, final) the rack's sources of the routes
#include "GuestFeed.hpp"  // (réanalyse 4) a guest machine feeds the jacks with no cable
#include "AmpFollow.hpp"  // (lot1512 sounddesign) the envelope followers AMP 1-4
#include "SoundStage.hpp"  // (lot1512 sounddesign) the mid / side and the audio-rate AM / RING / FILT

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

constexpr int kModIns = 4;
constexpr int kCvOuts = 2;
/// The LEARN gestures: 0..3 = MOD 1-4, 4..5 = CV OUT 1-2.
constexpr int kModSlots = kModIns + kCvOuts;
// The longest table: CANOPEE lists the params of every engine it hosts on
// each layer (about 1900); BRUME 9 elements x (30 + the natives of 9 engines);
// FORET 8 tracks + "the track chosen" x 48, and the machine's.
// (2026-11-13, ultime v2_b) 4096: the insert's table (core/InsertMod.hpp, ~140
// a insert) after CANOPEE's 1924 (two layers) and FORET's nine inserts.
constexpr int kModTargetsMax = 10240;  // BRUME: room for the eight matrices and both insert slots after all effect targets
// (corr flux F15, analyse finale D11) 8192: BRUME was at 5828 / 6144 (95 %), the next engine
// (ONDE in CANOPEE) adds more; a target is 56 bytes, a table 460 kB (a static per machine kind).
constexpr int kCvNaturalsMax = 16;  // BRUME: the level of each of its 8 layers, and more
constexpr float kModAmountDefault = 0.5f;  // +50 %: a cable is heard at once
constexpr float kModVolts = 5.f;           // +/-5 V x amount = the whole travel

/// What a CV OUT source is, for its range.
enum CvKind : uint8_t {
	CV_UNI,    // 0..1 -> 0..10 V
	CV_BI,     // -1..1 -> +/-5 V
	CV_PITCH,  // volts, 1 V/oct, as they are
	CV_GATE,   // > 0.5 -> 10 V, else 0 V
};
/// The sources every machine has, before its natural ones and its settings.
enum CvCommon { CVS_OFF, CVS_LFO, CVS_ENERGY, CVS_MORPH, CVS_COMMON };
constexpr const char* kCvCommonKeys[CVS_COMMON] = {"", "@LFO", "@ENERGY", "@MORPH"};
constexpr const char* kCvCommonNames[CVS_COMMON] = {"--", "LFO", "ENERGY", "MORPH"};

/// A source of CV OUT the machine has by nature: the envelope of the voice,
/// the pitch of the last note, the gate... Its key starts with '@'.
struct CvNatural {
	const char* key;   // "@PITCH", saved
	const char* name;  // "PITCH", <= 8 characters
	uint8_t kind;      // CvKind
};

/// A setting a MOD jack can aim at (and a CV OUT can give).
struct ModTarget {
	char key[24] = {};    // saved in the patch: "A_CUTOFF", "3_DECAY"
	char prefix[4] = {};  // the element: "A", "3"; "" = the whole machine
	char name[12] = {};   // as on the display: "Cutoff"
	int ref = -1;         // the machine's own index (RACINE: the Rack param id)
	float min = 0.f, max = 1.f;
	bool stepped = false;  // a switch or a number: the machine rounds it
	int8_t tab = -1;       // the Tab of the first page that shows it
	int16_t page = 0;      // that flat page
	/// (lot2012 restes) A switch grown past `max` (FILTER+'s MODEL: HP 12, BP 12):
	/// a value already past `max` (set by hand) is kept up to this top; one at
	/// `max` or under is held under `max` as before (the offsets keep their scale).
	float wideMax = -1e30f;
	float wideMin = 1e30f;  // lower extension with the old modulation depth
	/// (corrmod) What the rack macros, the XL and the lanes call it (modAutoId): kept in the patch.
	int autoId = -1;

	void set(const char* k, const char* pre, const char* n, int r, float lo, float hi, bool step) {
		std::snprintf(key, sizeof(key), "%s", k ? k : "");
		std::snprintf(prefix, sizeof(prefix), "%s", pre ? pre : "");
		std::snprintf(name, sizeof(name), "%s", n ? n : "");
		ref = r;
		min = lo;
		max = hi;
		stepped = step;
	}
};

/// "A:CUTOFF", "VOLUME": `text` in capitals, after the element.
inline void modUpper(const char* prefix, const char* text, char* out, size_t size) {
	if (!size)
		return;
	std::snprintf(out, size, "%s%s%s", prefix && prefix[0] ? prefix : "", prefix && prefix[0] ? ":" : "", text ? text : "");
	for (char* c = out; *c; c++)
		if (*c >= 'a' && *c <= 'z')
			*c = static_cast<char>(*c - 'a' + 'A');
}

/// (corrmod) A setting of a ModTable as a target of the rack's macros, of the XL, of
/// the automation: a number from its key (saved in the patch: the key never
/// changes), over every id the machines give.
constexpr int kAutoRefBit = 0x40000000;
inline int modAutoId(const char* key) {
	uint32_t h = 2166136261u;
	for (const char* c = key; *c; c++)
		h = (h ^ static_cast<uint8_t>(*c)) * 16777619u;
	return kAutoRefBit | static_cast<int>((h ^ (h >> 30)) & 0x3FFFFFFFu);
}

struct ModTable {
	ModTarget t[kModTargetsMax];
	int count = 0;
	/// (2026-11-13, r1) Settings that did not fit (build() or add() on a full
	/// table): never silent any more, every machine's test checks it is 0.
	int dropped = 0;
	const TabSet* tabs = nullptr;
	// The CV OUT sources besides the settings.
	bool lfo = true;  // false: the machine has no LFO (the source is skipped)
	CvNatural naturals[kCvNaturalsMax] = {};
	int naturalCount = 0;

	/// The settings of the machine, from its tabs: for each flat page of
	/// `tabSet`, each element (0..elements-1: RACINE's sounds A and B, FORET's
	/// tracks; 1 for a machine without), each encoder, `describe(page, encoder,
	/// element, ModTarget&)` fills what it turns (ModTarget::set) and returns
	/// true, or false for nothing. The first page that shows a key keeps it (a
	/// setting repeated on "+" is listed once). Call it once, at construction.
	/// `byElement`: the list goes element by element (every page of element 0,
	/// then of element 1...) instead of page by page: FORET, whose "track
	/// chosen" comes first, so that its settings are near at the Push.
	template <class Describe>
	void build(const TabSet& tabSet, int elements, Describe describe, bool byElement = false) {
		tabs = &tabSet;
		count = 0;
		dropped = 0;
		int pages = tabSet.total();
		int els = elements < 1 ? 1 : elements;
		for (int a = 0; a < (byElement ? els : pages); a++)
			for (int b = 0; b < (byElement ? pages : els); b++)
				for (int e = 0; e < push::kEncoders; e++) {
					int p = 1 + (byElement ? b : a), el = byElement ? a : b;
					ModTarget m;
					if (!describe(p, e, el, m) || !m.key[0] || find(m.key) >= 0)
						continue;
					if (count >= kModTargetsMax) {
						dropped++;  // (2026-11-13, r1) counted, no longer silent
						continue;
					}
					m.tab = static_cast<int8_t>(tabSet.tabOf(p));
					m.page = static_cast<int16_t>(p);
					m.autoId = modAutoId(m.key);
					t[count++] = m;
				}
	}
	/// One setting more, after build() (a machine whose tabs show more than
	/// eight a page, or settings that depend on what an element holds: ROSEE's
	/// four brains, BRUME's engines): on tab `tab`, flat page `page`. False when
	/// full or already listed.
	bool add(const ModTarget& m, int tab, int page) {
		if (!m.key[0] || find(m.key) >= 0)
			return false;
		if (count >= kModTargetsMax) {
			dropped++;  // (2026-11-13, r1) counted, no longer silent
			return false;
		}
		t[count] = m;
		t[count].tab = static_cast<int8_t>(tab);
		t[count].page = static_cast<int16_t>(page);
		t[count].autoId = modAutoId(t[count].key);
		count++;
		return true;
	}
	/// The CV OUT sources of the machine's own (up to kCvNaturalsMax).
	void setNaturals(const CvNatural* n, int count_, bool hasLfo) {
		naturalCount = count_ < 0 ? 0 : (count_ > kCvNaturalsMax ? kCvNaturalsMax : count_);
		for (int i = 0; i < naturalCount; i++)
			naturals[i] = n[i];
		lfo = hasLfo;
	}

	/// The index of `key`, -1 = none (assigning, loading: not the audio thread).
	int find(const char* key) const {
		if (!key || !key[0])
			return -1;
		for (int i = 0; i < count; i++)
			if (!std::strcmp(t[i].key, key))
				return i;
		return -1;
	}
	/// The index of the setting the machine calls `ref`, -1 = none.
	int findRef(int ref) const {
		if (ref < 0)
			return -1;
		for (int i = 0; i < count; i++)
			if (t[i].ref == ref)
				return i;
		return -1;
	}
	bool valid(int i) const { return i >= 0 && i < count; }
	/// (corrmod) The index of the setting of autoId `id`, -1 = none (a scan: the caller remembers it).
	int findAuto(int id) const {
		for (int i = 0; i < count; i++)
			if (t[i].autoId == id)
				return i;
		return -1;
	}

	/// "A:CUTOFF" (the label under a jack), "--" for none.
	void label(int i, char* out, size_t size) const {
		if (!valid(i))
			std::snprintf(out, size, "--");
		else
			modUpper(t[i].prefix, t[i].name, out, size);
	}
	/// The name of a tab: "FILTRE", "+SOUND".
	void tabName(int tab, char* out, size_t size) const {
		if (tabs)  // (2026-11-05) the machine's own names when it has them
			tabs->tabName(tab, out, size);
		else if (tab == TAB_PLUS)
			std::snprintf(out, size, "+");
		else
			std::snprintf(out, size, "%s", tab >= 0 && tab < TAB_COUNT ? kTabNames[tab] : "");
	}
	/// Where it is, for the display line 2: "A:FILTRE", "MACHINE".
	void tabText(int i, char* out, size_t size) const {
		if (!valid(i)) {
			std::snprintf(out, size, "%s", "");
			return;
		}
		char tn[12];
		tabName(t[i].tab, tn, sizeof(tn));
		modUpper(t[i].prefix, tn, out, size);
	}
	/// "FILTRE:A:CUTOFF": the tab, then the label (the messages of learning).
	void where(int i, char* out, size_t size) const {
		if (!valid(i)) {
			std::snprintf(out, size, "--");
			return;
		}
		char tn[12], lb[24];
		tabName(t[i].tab, tn, sizeof(tn));
		label(i, lb, sizeof(lb));
		std::snprintf(out, size, "%s:%s", tn, lb);
	}

	/// (2026-12-24, familles) Two settings of one group: the same page and element.
	static bool sameGroup(const ModTarget& a, const ModTarget& b) { return a.page == b.page && a.tab == b.tab && !std::strcmp(a.prefix, b.prefix); }
	/// Shift + a turn on a list of settings: the first `ok` one of the next (d > 0) or
	/// previous group; -1 = none, before the first group. The last group: it stays.
	template <class Ok>
	int groupStep(int i, int d, Ok ok) const {
		if (d > 0) {
			int k = i < 0 ? 0 : i + 1;
			while (k < count && ((i >= 0 && sameGroup(t[k], t[i])) || !ok(k)))
				k++;
			return k < count ? k : i;
		}
		if (!valid(i))
			return -1;
		int k = i - 1;
		while (k >= 0 && (sameGroup(t[k], t[i]) || !ok(k)))
			k--;
		int first = k;
		for (int j = k - 1; j >= 0 && sameGroup(t[j], t[k]); j--)
			if (ok(j))
				first = j;
		return first;
	}

	// --- CV OUT sources: 0 OFF, 1 LFO, 2 ENERGY, 3 MORPH, the naturals, then
	// every setting of the table (the value it plays at). -------------------
	int sourceCount() const { return CVS_COMMON + naturalCount + count; }
	bool sourceValid(int s) const { return s >= 0 && s < sourceCount() && (s != CVS_LFO || lfo); }
	/// The setting a source gives, -1 when it is no setting.
	int sourceTarget(int s) const { return s >= CVS_COMMON + naturalCount && s < sourceCount() ? s - CVS_COMMON - naturalCount : -1; }
	int sourceOfTarget(int i) const { return valid(i) ? CVS_COMMON + naturalCount + i : CVS_OFF; }
	const char* sourceKey(int s) const {
		if (s < CVS_COMMON)
			return s >= 0 ? kCvCommonKeys[s] : "";
		if (s < CVS_COMMON + naturalCount)
			return naturals[s - CVS_COMMON].key;
		int i = sourceTarget(s);
		return valid(i) ? t[i].key : "";
	}
	/// The source saved as `key`, CVS_OFF when unknown.
	int findSource(const char* key) const {
		if (!key || !key[0])
			return CVS_OFF;
		for (int s = 1; s < CVS_COMMON; s++)
			if (!std::strcmp(kCvCommonKeys[s], key))
				return sourceValid(s) ? s : CVS_OFF;
		for (int n = 0; n < naturalCount; n++)
			if (naturals[n].key && !std::strcmp(naturals[n].key, key))
				return CVS_COMMON + n;
		return sourceOfTarget(find(key));
	}
	/// "LFO", "PITCH", "A:CUTOFF", "--".
	void sourceName(int s, char* out, size_t size) const {
		if (s >= 0 && s < CVS_COMMON)
			std::snprintf(out, size, "%s", kCvCommonNames[s]);
		else if (s >= CVS_COMMON && s < CVS_COMMON + naturalCount)
			std::snprintf(out, size, "%s", naturals[s - CVS_COMMON].name);
		else
			label(sourceTarget(s), out, size);
	}
	/// The source `delta` places further (the CV OUT encoders), LFO skipped
	/// when the machine has none; kept within the list. (familles) `group` (Shift): the
	/// machine's own sources (from OFF), then a group of settings at a time.
	int sourceStep(int s, int delta, bool group = false) const {
		int n = sourceCount();
		if (group) {
			for (int k = 0; k < (delta < 0 ? -delta : delta); k++) {
				const int i = groupStep(sourceTarget(s), delta, [](int) { return true; });
				if (i >= 0)
					s = sourceOfTarget(i);
				else if (delta < 0)
					s = CVS_OFF;
			}
			return s;
		}
		int d = delta > 0 ? 1 : -1;
		for (int k = 0; k < (delta < 0 ? -delta : delta); k++) {
			int next = s + d;
			if (next == CVS_LFO && !lfo)
				next += d;
			if (next < 0 || next >= n)
				break;
			s = next;
		}
		return s;
	}
	uint8_t sourceKind(int s) const {
		if (s == CVS_LFO)
			return CV_BI;
		if (s >= CVS_COMMON && s < CVS_COMMON + naturalCount)
			return naturals[s - CVS_COMMON].kind;
		int i = sourceTarget(s);
		if (valid(i) && t[i].min < 0.f && t[i].max > 0.f)
			return CV_BI;
		return CV_UNI;
	}
};

// --- modulation by gesture (2026-11-05, lot "MOD par le geste") -----------------------
// MOD (the Add Track button) held + an encoder turned = that setting modulated
// by the machine's LFO, the amount = how far it was turned (bipolar); a pad
// held as well = by the pad's pressure; Delete held as well = removed. Up to
// kModRoutes routes a machine, each with its own amount, saved by key
// ("modRoutes"), in the Undo with the jacks (ModAssign), not in the scenes.
// The machine's own LFO Dest / Depth stays as it was (its first destination):
// the routes are more destinations of the same LFO.
// (lot1512 sounddesign) 32: the macros are routes too (MAC n > a setting); a patch of
// before has 8 at most, saved without the free ones: it loads the same, in the same order.
constexpr int kModRoutes = 32;
constexpr int kModRoutesV1 = 8;  // the routes of the ROUTES / CURVE pages before 15/12 (the first view)
enum ModSource : uint8_t { MSRC_LFO, MSRC_PRESS, kModSources };
constexpr const char* kModSourceNames[kModSources] = {"LFO", "PRESS"};
constexpr const char* kModSourceKeys[kModSources] = {"LFO", "PRESS"};
/// (2026-11-12, final) Two more sources, the rack's (core/RackMod.hpp): its LFO
/// (set in Push Core) and the kick follower. Kept outside kModSources (the
/// machine's own sources, the panel's menu lists those): a route of these
/// reads its value in routeOffset() itself, so every machine has them with
/// no change of its own.
enum : uint8_t { MSRC_RACK_LFO = kModSources, MSRC_KICK, kModSourcesAll };
constexpr const char* kModSourceNamesAll[kModSourcesAll] = {"LFO", "PRESS", "RACK LFO", "KICK"};
constexpr const char* kModSourceKeysAll[kModSourcesAll] = {"LFO", "PRESS", "RACKLFO", "KICK"};
inline bool rackSource(int source) { return source == MSRC_RACK_LFO || source == MSRC_KICK; }
/// (2026-11-14, r2) THE COMMON SOURCES OF THE ROUTES, the same on every machine
/// (core::ModSources, kept in each ModIn and run by Instrument::process()):
/// LFO 2 and LFO 3 (Rate, Shape, Sync each; the machine's own LFO stays LFO 1),
/// the velocity of the last note, a modulation envelope (attack, decay) started
/// again at each note, a random value drawn at each note or at each step (a
/// 1/16 of Core's clock), each rack macro (as it plays, its RACK LFO with it),
/// and what another machine publishes (its envelope, its LFO 2). Added after the
/// four of before: a route saved with them keeps its key, a patch of before has
/// none. A route of these reads its value in routeOffset() itself (as RACK LFO
/// and KICK): every machine has them with nothing of its own but the note
/// (Instrument::modNoteNow, at the end of its class). They are smoothed (3 ms):
/// a velocity, a drawn value or a macro that jumps does not click.
enum : uint8_t {
	MSRC_LFO2 = kModSourcesAll,
	MSRC_LFO3,
	MSRC_ENV,
	MSRC_VEL,
	MSRC_RNDNOTE,
	MSRC_RNDSTEP,
	MSRC_MACRO1,                               // .. MSRC_MACRO1 + 7
	MSRC_OTHER1 = MSRC_MACRO1 + kRackMacroValues,  // machine k: + 2k = its ENV, + 2k + 1 = its LFO 2
	MSRC_SEVE1 = MSRC_OTHER1 + 2 * kRackMachinesV3,  // (v3 SEVE) SEVE's source n: + n
	// (v6 console) the machines after SPORE (FRICHE, POLLEN, SOURCE, LIANE), after SEVE's:
	// the link of MOD + pad 6 is saved as a number from MACRO 1, nothing moves.
	// (corr flux F13) then EPINE and GRAINE (core/RackMod.hpp): 52 -> 56 sources.
	MSRC_OTHER2 = MSRC_SEVE1 + kSeveSourcesV3,
	// (corr flux F17, T51) NOTE (the pitch of the machine's last note, a keytrack:
	// 0 at C4, +1 five octaves up) and STRIP (the touch strip on the machine
	// that has the Push, 0..1), after the machines'.
	MSRC_NOTE = MSRC_OTHER2 + 2 * (kRackMachinesV6 - kRackMachinesV3),
	MSRC_STRIP,
	MSRC_LUC1,  // (corr flux F18, T54) LUCIOLE's ten values (core::LucioleValue)
	// (lot1512 sounddesign) after LUCIOLE's: the four envelope followers of the machine
	// (core/AmpFollow.hpp), its eight macros (0..1, MOD:MACRO), its pitch envelope
	// (1 at each note, down over its DECAY: MOD:PITCH). Saved by key, as all.
	MSRC_AMP1 = MSRC_LUC1 + kLucioleValues,
	MSRC_MAC1 = MSRC_AMP1 + kAmpFollowers,
	MSRC_PENV = MSRC_MAC1 + 8,
	MSRC_OTHER3,  // (corrmod) ATELIER and LISIERE: their ENV, their LFO 2, after all the others
	MSRC_SEVE9 = MSRC_OTHER3 + 2 * (kRackMachines - kRackMachinesV6),  // (app_seve) SEVE 9-16, after all the others
	// (parnote) PER NOTE: each note its own envelope, LFO, velocity, pitch, pressure and
	// draw (core/NoteMod.hpp). Read voice by voice by the engines that can (ModIn::noteOf):
	// they never have one value for the machine. After all the others.
	MSRC_FLOW = MSRC_SEVE9 + kSeveSources - kSeveSourcesV3,  // (chant2) CHANT's FLOW: the draw of its last note, its gate
	MSRC_FLOWGATE,
	MSRC_NENV,
	MSRC_NLFO,
	MSRC_NVEL,
	MSRC_NKEY,
	MSRC_NPRESS,
	MSRC_NRND,
	MSRC_SLOW1,  // BRUME and FRICHE: a fixed layer, independent of the destination
	kModSourcesEvery = MSRC_SLOW1 + 8
};
/// (app_seve) The number of SEVE's source `n` (0..15); and the other way, -1 = none of SEVE's.
constexpr int seveSource(int n) { return n < kSeveSourcesV3 ? MSRC_SEVE1 + n : MSRC_SEVE9 + n - kSeveSourcesV3; }
constexpr int seveOf(int source) {
	return source >= MSRC_SEVE1 && source < MSRC_SEVE1 + kSeveSourcesV3 ? source - MSRC_SEVE1
	       : source >= MSRC_SEVE9 && source < MSRC_SEVE9 + kSeveSources - kSeveSourcesV3 ? source - MSRC_SEVE9 + kSeveSourcesV3 : -1;
}
constexpr int kModSourcesWhole = MSRC_NENV;  // original contiguous range for shared controls, excluding machine-specific slow LFOs
constexpr int kNoteSources = MSRC_SLOW1 - MSRC_NENV;
inline bool noteSource(int source) { return source >= MSRC_NENV && source < MSRC_SLOW1; }
constexpr bool slowSource(int source) { return source >= MSRC_SLOW1 && source < kModSourcesEvery; }
constexpr int kChantPlace = 3;  // (chant2) CHANT among the rack's machines (rackMachineSlot)
constexpr int kMachineMacros = 8;
static_assert(MSRC_PENV == MSRC_MAC1 + kMachineMacros, "lot1512: eight macros");
/// (v6) The ENV source of rack machine `k` (its LFO 2: + 1).
constexpr int otherSource(int k) { return k < kRackMachinesV3 ? MSRC_OTHER1 + 2 * k : (k < kRackMachinesV6 ? MSRC_OTHER2 + 2 * (k - kRackMachinesV3) : MSRC_OTHER3 + 2 * (k - kRackMachinesV6)); }
constexpr const char* kModSourceNamesEvery[kModSourcesEvery] = {
    "LFO", "PRESS", "RACK LFO", "KICK", "LFO 2", "LFO 3", "ENV", "VEL", "RND NOTE", "RND STEP",
    "MACRO 1", "MACRO 2", "MACRO 3", "MACRO 4", "MACRO 5", "MACRO 6", "MACRO 7", "MACRO 8",
    "FOR ENV", "FOR LFO", "RAC ENV", "RAC LFO", "CAN ENV", "CAN LFO", "CHA ENV", "CHA LFO",
    "ROS ENV", "ROS LFO", "BRU ENV", "BRU LFO", "ORA ENV", "ORA LFO", "REC ENV", "REC LFO", "SPO ENV", "SPO LFO",  // (v2-spore)
    "SEVE 1", "SEVE 2", "SEVE 3", "SEVE 4", "SEVE 5", "SEVE 6", "SEVE 7", "SEVE 8",  // (v3 SEVE)
    "FRI ENV", "FRI LFO", "POL ENV", "POL LFO", "SRC ENV", "SRC LFO", "LIA ENV", "LIA LFO",  // (v6)
    "EPI ENV", "EPI LFO", "GRA ENV", "GRA LFO",  // (corr flux F13)
    "NOTE", "STRIP",  // (corr flux F17)
    "LU KICK", "LU SNAR", "LU HAT", "LU SUB", "LU LOW", "LU MID", "LU HIGH", "LU BRIL", "LU RISE", "LU DROP",  // (corr flux F18)
    "AMP 1", "AMP 2", "AMP 3", "AMP 4", "MAC 1", "MAC 2", "MAC 3", "MAC 4", "MAC 5", "MAC 6", "MAC 7", "MAC 8", "P ENV",  // (lot1512 sounddesign)
    "ATE ENV", "ATE LFO", "LIS ENV", "LIS LFO",  // (corrmod)
    "SEVE 9", "SEVE 10", "SEVE 11", "SEVE 12", "SEVE 13", "SEVE 14", "SEVE 15", "SEVE 16",  // (app_seve)
    "CHA FLOW", "CHA FL.G",  // (chant2)
    "ENV/N", "LFO/N", "VEL/N", "KEY/N", "PRES/N", "RND/N",
    "SLOW LFO 1", "SLOW LFO 2", "SLOW LFO 3", "SLOW LFO 4", "SLOW LFO 5", "SLOW LFO 6", "SLOW LFO 7", "SLOW LFO 8"};
constexpr const char* kModSourceKeysEvery[kModSourcesEvery] = {
    "LFO", "PRESS", "RACKLFO", "KICK", "LFO2", "LFO3", "ENV", "VEL", "RNDNOTE", "RNDSTEP",
    "MACRO1", "MACRO2", "MACRO3", "MACRO4", "MACRO5", "MACRO6", "MACRO7", "MACRO8",
    "FORET.ENV", "FORET.LFO", "RACINE.ENV", "RACINE.LFO", "CANOPEE.ENV", "CANOPEE.LFO", "CHANT.ENV", "CHANT.LFO",
    "ROSEE.ENV", "ROSEE.LFO", "BRUME.ENV", "BRUME.LFO", "ORAGE.ENV", "ORAGE.LFO", "RECOLTE.ENV", "RECOLTE.LFO", "SPORE.ENV", "SPORE.LFO",
    "SEVE1", "SEVE2", "SEVE3", "SEVE4", "SEVE5", "SEVE6", "SEVE7", "SEVE8",  // (v3 SEVE)
    "FRICHE.ENV", "FRICHE.LFO", "POLLEN.ENV", "POLLEN.LFO", "SOURCE.ENV", "SOURCE.LFO", "LIANE.ENV", "LIANE.LFO",  // (v6)
    "EPINE.ENV", "EPINE.LFO", "GRAINE.ENV", "GRAINE.LFO",  // (corr flux F13)
    "NOTE", "STRIP",  // (corr flux F17)
    "LUCIOLE.KICK", "LUCIOLE.CAISSE", "LUCIOLE.CHARLEY", "LUCIOLE.SUB", "LUCIOLE.GRAVE", "LUCIOLE.MEDIUM", "LUCIOLE.AIGU",
    "LUCIOLE.BRILL", "LUCIOLE.MONTEE", "LUCIOLE.DROP",  // (corr flux F18)
    "AMP1", "AMP2", "AMP3", "AMP4", "MAC1", "MAC2", "MAC3", "MAC4", "MAC5", "MAC6", "MAC7", "MAC8", "PENV",  // (lot1512 sounddesign)
    "ATELIER.ENV", "ATELIER.LFO", "LISIERE.ENV", "LISIERE.LFO",  // (corrmod)
    "SEVE9", "SEVE10", "SEVE11", "SEVE12", "SEVE13", "SEVE14", "SEVE15", "SEVE16",  // (app_seve)
    "CHANT.FLOW", "CHANT.FLOWGATE",  // (chant2)
    "NENV", "NLFO", "NVEL", "NKEY", "NPRESS", "NRND",
    "SLOW1", "SLOW2", "SLOW3", "SLOW4", "SLOW5", "SLOW6", "SLOW7", "SLOW8"};
/// (2026-12-24, familles) The families of the routes' sources: a turn walks one, Shift =
/// the next (MOD:ROUTES, MOD:ENV's LNK, MOD:FIND). A source added at the end takes one here.
enum RouteGroup : uint8_t { RG_LFO, RG_PLAY, RG_NOTE, RG_MACROS, RG_RACKMAC, RG_AUDIO, RG_LUCIOLE, RG_SEVE, RG_ENVOF, RG_LFOOF, RG_COUNT };
constexpr const char* kRouteGroups[RG_COUNT] = {"LFO", "PLAY", "PER NOTE", "MACROS", "RACK MAC", "AUDIO", "LUCIOLE", "SEVE", "ENV OF", "LFO OF"};
constexpr uint8_t routeGroupOf(int s) {
	if (slowSource(s)) return RG_LFO;
	switch (s) {
		case MSRC_LFO:
		case MSRC_LFO2:
		case MSRC_LFO3:
		case MSRC_RACK_LFO: return RG_LFO;
		case MSRC_PRESS:
		case MSRC_ENV:
		case MSRC_VEL:
		case MSRC_RNDNOTE:
		case MSRC_RNDSTEP:
		case MSRC_NOTE:
		case MSRC_STRIP:
		case MSRC_PENV: return RG_PLAY;
		case MSRC_KICK: return RG_AUDIO;
		case MSRC_FLOW: return RG_LFOOF;  // (chant2) beside CHANT's ENV and LFO
		case MSRC_FLOWGATE: return RG_ENVOF;
		default: break;
	}
	if (s >= MSRC_NENV && s < MSRC_NENV + kNoteSources)  // (parnote)
		return RG_NOTE;
	if (s >= MSRC_AMP1 && s < MSRC_AMP1 + kAmpFollowers)
		return RG_AUDIO;
	if (s >= MSRC_MAC1 && s < MSRC_MAC1 + kMachineMacros)
		return RG_MACROS;
	if (s >= MSRC_MACRO1 && s < MSRC_MACRO1 + kRackMacroValues)
		return RG_RACKMAC;
	if (s >= MSRC_LUC1 && s < MSRC_LUC1 + kLucioleValues)
		return RG_LUCIOLE;
	if ((s >= MSRC_SEVE1 && s < MSRC_SEVE1 + kSeveSourcesV3) || (s >= MSRC_SEVE9 && s < MSRC_SEVE9 + kSeveSources - kSeveSourcesV3))
		return RG_SEVE;
	for (int k = 0; k < kRackMachines; k++)
		if (s == otherSource(k) || s == otherSource(k) + 1)
			return s == otherSource(k) ? RG_ENVOF : RG_LFOOF;
	return families::NO_FAMILY;
}
constexpr auto kRouteGroupTable = families::tableOf<kModSourcesEvery>(routeGroupOf, kRouteGroups);
static_assert(kRouteGroupTable.complete(), "a source of the routes without a family (routeGroupOf)");
/// (r2) A source of the common piece (its value is the ModIn's own).
inline bool commonSource(int source) { return source >= MSRC_LFO2 && source < kModSourcesEvery; }
/// (r2) The source a key names, -1 = unknown.
inline int modSourceOfKey(const char* key) {
	for (int s = 0; key && s < kModSourcesEvery; s++)
		if (!std::strcmp(key, kModSourceKeysEvery[s]))
			return s;
	return -1;
}
/// The value of a rack source now (RACK LFO -1..1, KICK 0..1).
inline float rackSourceValue(int source) {
	const RackMod& m = RackMod::get();
	return source == MSRC_KICK ? m.kick.load(std::memory_order_relaxed) : m.lfo.load(std::memory_order_relaxed);
}
/// ModIn::learning while MOD is held (the gesture): the LFO, or a pad held.
constexpr int kGestureLfo = kModSlots;
constexpr int kGesturePress = kModSlots + 1;
/// (2026-11-12, final) MOD + pad 7 / pad 8 of the top row: the rack's LFO / the kick.
constexpr int kGestureRackLfo = kModSlots + 2;
constexpr int kGestureKick = kModSlots + 3;
/// (2026-11-14, r2) Every source has its gesture slot: kGestureLfo + source.
constexpr int kGestureLast = kGestureLfo + kModSourcesEvery - 1;
inline bool gestureSlot(int slot) { return slot >= kGestureLfo && slot <= kGestureLast; }
constexpr int kGestureRackLfoCol = 6;  // pad 7 of row 8
constexpr int kGestureKickCol = 7;     // pad 8 of row 8

/// One route of the gesture: a setting of the ModTable, its source, its amount.
struct ModRoute {
	int16_t target = -1;         // index in the ModTable, -1 = free
	uint8_t source = MSRC_LFO;   // ModSource
	float amount = 0.f;          // -1..1 of the setting's whole travel
	uint8_t curve = 0;           // (corr flux F17, T51) RC_LIN, RC_EXP, RC_LOG (saved "curve", absent = LIN)
	bool off = false;            // (app LIENS) cut for now, kept as it is (saved "off", absent = on)
};
/// (corr flux F17, T51) How a route bends its source: LIN as before; EXP slow
/// then fast (x^2), LOG fast then slow (1 - (1-x)^2); the sign kept (bipolar).
enum RouteCurve : uint8_t { RC_LIN, RC_EXP, RC_LOG, kRouteCurves };
constexpr const char* kRouteCurveNames[kRouteCurves] = {"LIN", "EXP", "LOG"};
inline float routeCurved(float x, int curve) {
	if (curve == RC_LIN)
		return x;
	const float m = x < 0.f ? -x : x, s = x < 0.f ? -1.f : 1.f;
	const float y = m > 1.f ? 1.f : m;
	return curve == RC_EXP ? s * y * y : s * (1.f - (1.f - y) * (1.f - y));
}

/// What the player assigned: saved with the patch, kept by the machine's
/// Undo (plain data, copied whole), not in its scenes nor in its own bank.
struct ModAssign {
	int16_t target[kModIns];  // index in the ModTable, -1 = none
	int16_t source[kCvOuts];  // CV OUT source, CVS_OFF = none
	float amount[kModIns];    // -1..1 (the Rack params of the amounts)
	ModRoute route[kModRoutes];  // (2026-11-05) the gesture's
	ModAssign() { clear(); }
	void clear() {
		for (int i = 0; i < kModIns; i++) {
			target[i] = -1;
			amount[i] = kModAmountDefault;
		}
		for (int o = 0; o < kCvOuts; o++)
			source[o] = CVS_OFF;
		clearRoutes();
	}
	void clearRoutes() {
		for (ModRoute& r : route)
			r = ModRoute();
	}
	bool same(const ModAssign& b) const {
		for (int i = 0; i < kModIns; i++)
			if (target[i] != b.target[i] || amount[i] != b.amount[i])
				return false;
		for (int o = 0; o < kCvOuts; o++)
			if (source[o] != b.source[o])
				return false;
		for (int r = 0; r < kModRoutes; r++)
			if (route[r].target != b.route[r].target || route[r].source != b.route[r].source || route[r].amount != b.route[r].amount
			    || route[r].curve != b.route[r].curve || route[r].off != b.route[r].off)
				return false;
		return true;
	}
};

/// What the machine hands to cvVolts() at each sample, besides the settings.
struct CvFrame {
	float lfo = 0.f;     // -1..1
	float energy = 0.f;  // 0..1
	float morph = 0.f;   // 0..1
	float natural[kCvNaturalsMax] = {};  // in the units of their CvKind (pitch in volts)
};

/// The row of pads under the encoders on the two sub-pages (row 8, the top).
constexpr int kModPadRow = push::kPadRows - 1;
/// The LEARN gesture of pad `col` of row 8 on the CV IN page (`outPage`
/// false: pads 1-4 = MOD 1-4) or the CV OUT page (pads 1-2 = CV OUT 1-2), -1 = none.
inline int modPadSlot(int col, bool outPage) {
	if (outPage)
		return col >= 0 && col < kCvOuts ? kModIns + col : -1;
	return col >= 0 && col < kModIns ? col : -1;
}

/// (2026-11-05) The LFO of the routes of MOD on a machine without one of its
/// own (ROSEE, ECORCE, RECOLTE): a sine of one bar at the tempo, free running.
//
// (2026-11-12, final) RATE, SHAPE and SYNC. RATE: divisions of the tempo
// (4 BAR ... 1/16, triplets, dotted) and free values in Hz; SHAPE: sine,
// triangle, ramp, square, random held; SYNC on: its phase is the position of
// Core's clock (a division starts on the bar; a free rate starts again at
// each Play). The defaults (1 BAR, SINE, SYNC off) are the LFO of before, to
// the sample. advance() keeps its signature: a machine that calls it gets the
// new settings by setting them, nothing else.
//
// A machine puts the three on its MOD 1 page with:
//   label:  lfo.knobLabel(k)            k = ModLfo::K_RATE / K_SHAPE / K_SYNC
//   value:  lfo.knobText(k, buf, size)  "1/8", "TRI", "ON"
//   turn:   lfo.turn(k, delta)          one position a detent
//   save:   json key of its own <- lfo.pack(); load: lfo.unpack(v) (absent = defaults)
struct ModLfo {
	enum Shape : uint8_t { SH_SINE, SH_TRI, SH_RAMP, SH_SQUARE, SH_RANDOM, SH_SMOOTH, kShapes };  // (corrmod) SMOOTH: a new value a cycle, slid to
	enum Knob { K_RATE, K_SHAPE, K_SYNC, kKnobs };
	/// The rates: the divisions first (length of a cycle in beats), then the
	/// free ones (Hz, given as a negative length).
	static constexpr int kRates = 20;
	static constexpr int kRateBar = 2;  // the default: one bar
	static constexpr int kFirstFree = 12;
	static constexpr double kRateBeats[kRates] = {16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 0.25, 4.0 / 3.0, 2.0 / 3.0, 1.0 / 3.0, 1.5, 0.75,
	                                              -0.05, -0.1, -0.2, -0.5, -1.0, -2.0, -4.0, -8.0};
	static constexpr const char* kRateNames[kRates] = {"4 BAR", "2 BAR", "1 BAR", "1/2", "1/4", "1/8", "1/16", "1/2T", "1/4T", "1/8T", "1/4D", "1/8D",
	                                                   "0.05Hz", "0.1Hz", "0.2Hz", "0.5Hz", "1Hz", "2Hz", "4Hz", "8Hz"};
	static constexpr const char* kShapeNames[kShapes] = {"SINE", "TRI", "RAMP", "SQUARE", "RANDOM", "SMOOTH"};
	static constexpr const char* kKnobLabels[kKnobs] = {"Rate", "Shape", "Sync"};

	double phase = 0.0;
	float value = 0.f;
	int rate = kRateBar;
	int shape = SH_SINE;
	bool sync = false;
	// (corr flux F17, T51) RETRIG: a note starts the cycle again; FADE: after a
	// note the LFO rises from 0 over 1, 2, 4 or 8 bars (0 = off). Encoders 4, 5
	// of MOD:LFO 2 / LFO 3 (not knobs of the machines' own LFO pages: kKnobs stays).
	static constexpr int kFades = 5;
	static constexpr int kFadeBars[kFades] = {0, 1, 2, 4, 8};
	static constexpr const char* kFadeNames[kFades] = {"OFF", "1 BAR", "2 BAR", "4 BAR", "8 BAR"};
	bool retrig = false;
	int fade = 0;
	float fadeGain = 1.f;
	/// A note: the cycle again (RETRIG), the fade from 0 (FADE).
	// (corr2 flux F1, E30) FADE starts again only on a note after a rest (no
	// note for kFadeRestBeats): under notes that keep coming (a bass in 1/16,
	// a kick on the beat) it rises over its bars instead of starting each note.
	static constexpr double kFadeRestBeats = 2.0;
	void noteOn() {
		if (retrig)
			restart_ = true;
		if (fade > 0 && sinceNoteBeats_ >= kFadeRestBeats)
			fadeGain = 0.f;
		sinceNoteBeats_ = 0.0;
	}

	/// `dt` seconds later at `bpm`: its value -1..1. With SYNC, the phase
	/// follows Core's clock (core::Registry's transport) while it runs.
	float advance(float dt, float bpm) {
		return advanceWith(dt, bpm, Registry::get().transport);
	}
	/// The same, on a given transport (the tests; Core's own rack LFO).
	float advanceWith(float dt, float bpm, const Transport& t) {
		const float v = advanceRaw(dt, bpm, t);
		if (sinceNoteBeats_ < kFadeRestBeats)  // (corr2 flux F1) the rest since the last note
			sinceNoteBeats_ += dt * (bpm > 1.f ? bpm : 120.f) / 60.0;
		if (fade <= 0 || fadeGain >= 1.f)
			return v;
		// (corr flux F17) FADE: the gain up over its bars at the tempo.
		const int f = fade >= kFades ? kFades - 1 : fade;
		fadeGain += static_cast<float>(dt * (bpm > 1.f ? bpm : 120.f) / 240.0 / kFadeBars[f]);
		fadeGain = fadeGain > 1.f ? 1.f : fadeGain;
		value = v * fadeGain;
		return value;
	}
	float advanceRaw(float dt, float bpm, const Transport& t) {
		if (restart_) {  // (corr flux F17) RETRIG: the cycle from its start
			restart_ = false;
			phase = 0.0;
			if (sync)
				retrigOff_ = syncPos_;
			cycles_++;
		}
		// (corrmod) No SYNC, a rate on the tempo: free as before while it plays, but
		// Play (or a patch loaded, or SYNC let go, while it runs) puts it on the bar
		// again: the same place after every Stop / Play. The rates in Hz stay free.
		const bool runNow = t.running.load(std::memory_order_relaxed) && t.owned.load(std::memory_order_relaxed);
		if (runNow != ranBefore_) {
			ranBefore_ = runNow;
			const double cycle = kRateBeats[rate < 0 ? 0 : (rate >= kRates ? kRates - 1 : rate)];
			if (runNow && !sync && cycle > 0.0) {
				phase = static_cast<double>(t.tick.load(std::memory_order_relaxed)) / kPPQN / cycle;
				phase -= std::floor(phase);
				cycles_++;
			}
		}
		if (rate == kRateBar && shape == SH_SINE && !sync) {
			// The LFO of before, to the sample.
			double hz = (bpm > 1.f ? bpm : 120.f) / 60.0 / 4.0;
			phase += hz * dt;
			phase -= std::floor(phase);
			value = static_cast<float>(std::sin(6.283185307179586 * phase));
			return value;
		}
		int r = rate < 0 ? 0 : (rate >= kRates ? kRates - 1 : rate);
		double beats = kRateBeats[r];
		double tempo = bpm > 1.f ? bpm : 120.f;
		double hz = beats > 0.0 ? tempo / 60.0 / beats : -beats;
		double was = phase;
		if (sync && runNow) {
			int64_t tick = t.tick.load(std::memory_order_relaxed);
			// The fraction of the tick: the time since it changed, at the tempo.
			if (tick != syncTick_) {
				syncTick_ = tick;
				subTick_ = 0.0;
			}
			else {
				subTick_ += dt * tempo / 60.0 * kPPQN;
				subTick_ = subTick_ > 0.999 ? 0.999 : subTick_;
			}
			double pos = (static_cast<double>(tick) + subTick_) / kPPQN;  // beats since Play
			if (beats > 0.0) {
				syncPos_ = pos / beats;
				phase = retrig ? syncPos_ - retrigOff_ : syncPos_;  // (corr flux F17) RETRIG: from the note
			}
			else {
				int64_t reset = t.resetCount.load(std::memory_order_relaxed);
				if (reset != syncReset_) {
					syncReset_ = reset;
					phase = 0.0;
					was = 0.0;
				}
				phase += hz * dt;
			}
		}
		else {
			syncTick_ = -1;
			phase += hz * dt;
		}
		phase -= std::floor(phase);
		if (phase < was || dt <= 0.f)
			cycles_++;
		value = shapeAt(phase);
		return value;
	}
	/// The shape at `p` (0..1), -1..1. RANDOM: a value held for a cycle.
	float shapeAt(double p) {
		switch (shape) {
			case SH_TRI: return static_cast<float>(p < 0.25 ? 4.0 * p : (p < 0.75 ? 2.0 - 4.0 * p : 4.0 * p - 4.0));
			case SH_RAMP: return static_cast<float>(2.0 * p - 1.0);
			case SH_SQUARE: return p < 0.5 ? 1.f : -1.f;
			case SH_RANDOM:
				if (cycles_ != heldCycle_) {
					heldCycle_ = cycles_;
					seed_ ^= seed_ << 13;
					seed_ ^= seed_ >> 17;
					seed_ ^= seed_ << 5;
					held_ = static_cast<float>(seed_ % 20001u) / 10000.f - 1.f;
				}
				return held_;
			case SH_SMOOTH: {  // (corrmod) from the value of the last cycle to this one's, eased
				if (cycles_ != heldCycle_) {
					heldCycle_ = cycles_;
					heldFrom_ = held_;
					seed_ ^= seed_ << 13;
					seed_ ^= seed_ >> 17;
					seed_ ^= seed_ << 5;
					held_ = static_cast<float>(seed_ % 20001u) / 10000.f - 1.f;
				}
				const float x = static_cast<float>(p < 0.0 ? 0.0 : (p > 1.0 ? 1.0 : p));
				return heldFrom_ + (held_ - heldFrom_) * x * x * (3.f - 2.f * x);
			}
			default: return static_cast<float>(std::sin(6.283185307179586 * p));
		}
	}

	// --- the page MOD 1 of a machine --------------------------------------------
	static const char* knobLabel(int k) { return k >= 0 && k < kKnobs ? kKnobLabels[k] : ""; }
	void knobText(int k, char* out, size_t size) const {
		if (!size)
			return;
		if (k == K_RATE)
			std::snprintf(out, size, "%s", kRateNames[rate < 0 ? 0 : (rate >= kRates ? kRates - 1 : rate)]);
		else if (k == K_SHAPE)
			std::snprintf(out, size, "%s", kShapeNames[shape < 0 ? 0 : (shape >= kShapes ? kShapes - 1 : shape)]);
		else if (k == K_SYNC)
			std::snprintf(out, size, "%s", sync ? "ON" : "OFF");
		else
			out[0] = 0;
	}
	/// One position a detent (SYNC: the direction picks).
	void turn(int k, int delta) {
		int d = delta > 0 ? 1 : (delta < 0 ? -1 : 0);
		if (k == K_RATE)
			rate = rate + d < 0 ? 0 : (rate + d >= kRates ? kRates - 1 : rate + d);
		else if (k == K_SHAPE)
			shape = shape + d < 0 ? 0 : (shape + d >= kShapes ? kShapes - 1 : shape + d);
		else if (k == K_SYNC && d)
			sync = d > 0;
	}
	/// The three in one integer for the patch, and back (out of range = default).
	// (corr flux F17) RETRIG bit 13, FADE bits 14-16 (a patch of before: 0, off).
	int pack() const { return (rate & 0xFF) | ((shape & 0xF) << 8) | ((sync ? 1 : 0) << 12) | ((retrig ? 1 : 0) << 13) | ((fade & 7) << 14); }
	void unpack(int v) {
		rate = v & 0xFF;
		shape = (v >> 8) & 0xF;
		sync = ((v >> 12) & 1) != 0;
		retrig = ((v >> 13) & 1) != 0;
		fade = (v >> 14) & 7;
		if (fade >= kFades)
			fade = 0;
		fadeGain = 1.f;
		if (rate >= kRates)
			rate = kRateBar;
		if (shape >= kShapes)
			shape = SH_SINE;
	}
	bool isDefault() const { return rate == kRateBar && shape == SH_SINE && !sync && !retrig && fade == 0; }
	/// (lot0212, FREEZE) Its cycle in Core's ticks (a division of the tempo:
	/// 4 BAR = 384 .. 1/16 = 6), 0 = a rate in Hz (no whole number of ticks).
	/// (corrmod, M13) Another sequence for RANDOM and SMOOTH (never 0).
	void reseed(uint32_t s) { seed_ = s ? s : 1u; }
	int periodTicks() const {
		double b = kRateBeats[rate < 0 ? 0 : (rate >= kRates ? kRates - 1 : rate)];
		return b > 0.0 ? static_cast<int>(std::lround(b * kPPQN)) : 0;
	}

private:
	bool restart_ = false;                    // (corr flux F17)
	double sinceNoteBeats_ = 1e9;             // (corr2 flux F1) beats since the last note (a rest at first)
	double syncPos_ = 0.0, retrigOff_ = 0.0;  // (corr flux F17) SYNC + RETRIG: the cycle from the note
	int64_t syncTick_ = -1;
	int64_t syncReset_ = -1;
	double subTick_ = 0.0;
	uint32_t cycles_ = 0, heldCycle_ = 0xFFFFFFFFu, seed_ = 0x9E3779B9u;
	float held_ = 0.f;
	float heldFrom_ = 0.f;    // (corrmod) SMOOTH
	bool ranBefore_ = false;  // (corrmod) Play seen
};

/// (parnote) The settings of the envelope and of the LFO each note has (page MOD:NOTE);
/// their state is a voice's (core/NoteMod.hpp).
struct NoteMod {
	static constexpr int kTimes = 12, kFades = 8, kPhases = 5;
	static constexpr float kFadeS[kFades] = {0.f, 0.05f, 0.1f, 0.2f, 0.5f, 1.f, 2.f, 4.f};
	static constexpr const char* kFadeNames[kFades] = {"OFF", "50ms", "100ms", "200ms", "500ms", "1s", "2s", "4s"};
	static constexpr const char* kPhaseNames[kPhases] = {"0", "90", "180", "270", "RANDOM"};
	int attack = 2, decay = 4, sustain = 0, release = 4;  // ModSources::kAttack, kDecay; sustain in %
	int rate = 18, shape = ModLfo::SH_SINE, fade = 0, phase = 0;  // 4Hz, from the note
	void clamp() {
		auto in = [](int& v, int n, int def) { v = v < 0 || v >= n ? def : v; };
		in(attack, kTimes, 2);
		in(decay, kTimes, 4);
		in(sustain, 101, 0);
		in(release, kTimes, 4);
		in(rate, ModLfo::kRates, 18);
		in(shape, ModLfo::kShapes, 0);
		in(fade, kFades, 0);
		in(phase, kPhases, 0);
	}
	int packEnv() const { return attack | (decay << 4) | (release << 8) | (sustain << 12); }
	int packLfo() const { return rate | (shape << 5) | (fade << 8) | (phase << 11); }
	void unpack(int env, int lfo) {
		attack = env & 15;
		decay = (env >> 4) & 15;
		release = (env >> 8) & 15;
		sustain = (env >> 12) & 127;
		rate = lfo & 31;
		shape = (lfo >> 5) & 7;
		fade = (lfo >> 8) & 7;
		phase = (lfo >> 11) & 7;
		clamp();
	}
	bool isDefault() const { return packEnv() == NoteMod().packEnv() && packLfo() == NoteMod().packLfo(); }
};

/// (2026-11-14, r2) The common sources of the routes of a machine: their
/// settings (saved with the module, Instrument "pushModSrc"; absent = the
/// defaults below) and their state. Plain data, audio thread (ModIn::tickSources).
struct ModSources {
	static constexpr int kTimes = 12;
	static constexpr float kAttack[kTimes] = {0.001f, 0.003f, 0.005f, 0.01f, 0.02f, 0.05f, 0.1f, 0.2f, 0.5f, 1.f, 2.f, 4.f};
	static constexpr float kDecay[kTimes] = {0.02f, 0.05f, 0.1f, 0.2f, 0.3f, 0.5f, 0.8f, 1.2f, 2.f, 4.f, 8.f, 16.f};
	static constexpr const char* kTimeNames[2][kTimes] = {
	    {"1ms", "3ms", "5ms", "10ms", "20ms", "50ms", "100ms", "200ms", "500ms", "1s", "2s", "4s"},
	    {"20ms", "50ms", "100ms", "200ms", "300ms", "500ms", "800ms", "1.2s", "2s", "4s", "8s", "16s"}};
	static constexpr int kAttackDefault = 2, kDecayDefault = 4;  // 5 ms, 300 ms
	static constexpr float kSmoothSeconds = 0.003f;
	static constexpr float kRackSmoothSeconds = 0.001f;  // (corr flux F11) KICK, RACK LFO
	ModLfo lfo2, lfo3;
	NoteMod note1;  // (parnote) each note's envelope and LFO
	int attack = kAttackDefault, decay = kDecayDefault;
	bool rndStepPad = false;  // MOD + pad 5 of the top row: RND NOTE (false) or RND STEP
	int link = 0;             // MOD + pad 6: MSRC_MACRO1 + link (0..7), then the other machines' (8..)
	// (corr flux F16, analyse finale G45, T52) What starts VEL, ENV, RND NOTE, said
	// on the page MOD:ENV: a machine with a choice (FORET: the track, `velChoices`
	// = 8) keeps it in `velFrom` (saved "velFrom", absent = 0: its first track,
	// the KICK); the others name theirs (`velText`: "ACCENT", "1"...).
	int velFrom = 0, velChoices = 0;
	const char* velText = nullptr;
	// --- state ---
	float env = 0.f;
	int envStage = 0;  // 0 rest, 1 attack, 2 decay
	// (2026-11-20, perf) exp() kept between samples (MinGW's is x87, slow);
	bool smoothSet_ = false, decaySet_ = false;
	uint32_t seveBeatSeen_ = 0;  // (v6, V3)
	int seveStill_ = 0;
	uint32_t lucBeatSeen_ = 0;  // (corr flux F18)
	// (corr2 flux F3, G30) Each machine of the rack bus: its beat seen, how long
	// it has stood still (s), the gain of its ENV / LFO 2 (1 = as published).
	static constexpr float kMachineStillSeconds = 0.005f;  // 5 ms without a publish = bypassed or gone
	static constexpr float kMachineRampSeconds = 0.020f;   // then down to 0 in 20 ms (a ramp, no jump)
	uint32_t machBeatSeen_[kRackMachines] = {};
	float machStill_[kRackMachines] = {};
	float machGain_[kRackMachines] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
	static_assert(kRackMachines == 17, "corr2 flux F3: one gain a machine");
	int lucStill_ = kSeveStill;
	static constexpr int kSeveStill = 24000;  // half a second at 48 kHz
	float smoothDt_ = 0.f, smoothC_ = 1.f;
	bool rackSmoothSet_ = false;  // (corr flux F11)
	float rackDt_ = 0.f, rackC_ = 1.f;
	static float rackSourceValueOf(const RackMod& m, int source) {
		return source == MSRC_KICK ? m.kick.load(std::memory_order_relaxed) : m.lfo.load(std::memory_order_relaxed);
	}
	float decayDt_ = 0.f, decayD_ = 0.f, decayK_ = 1.f;
	float vel = 0.f, rndNote = 0.f, rndStep = 0.f;
	float key = 0.f, strip = 0.f;  // (corr flux F17) NOTE (volts / 5), STRIP (0..1)
	int64_t stepSeen = -1;
	uint32_t seed = 0x2545F491u;
	float now[kModSourcesEvery] = {};  // smoothed, what the routes read
	bool primed = false;
	// --- (lot1512 sounddesign) the envelope followers, the macros, the pitch envelope ---
	AmpFollow amp[kAmpFollowers];
	AmpBands ampBands_;
	VoiceBus* ampBus = nullptr;  // nullptr = VoiceBus::get() (a test hands its own)
	/// What SELF and PART n hear, written by Instrument::shareAudio / the machine
	/// (volts, mono) at each sample; read at the next tick.
	float selfMono = 0.f;
	float part[kFollowParts] = {};
	int partCount = 0;                       // the machine's parts (0 = none)
	const char* const* partNames = nullptr;  // their names (<= 7 characters), partCount of them
	/// The machine's macros: 0..1 by the hand (MOD:MACRO), each moved by one source
	/// of the base too (macroSrc -1 = none; an LFO, a follower... turns it).
	float macro[kMachineMacros] = {};
	int8_t macroSrc[kMachineMacros] = {-1, -1, -1, -1, -1, -1, -1, -1};
	float macroAmt[kMachineMacros] = {};
	/// The pitch envelope: 1 at each note, down to 0 over penvDecay (-60 dB), its curve.
	static constexpr int kPenvDecays = 12;
	static constexpr float kPenvDecayS[kPenvDecays] = {0.01f, 0.02f, 0.03f, 0.05f, 0.08f, 0.12f, 0.2f, 0.3f, 0.5f, 0.8f, 1.2f, 2.f};
	static constexpr const char* kPenvDecayNames[kPenvDecays] = {"10ms", "20ms", "30ms", "50ms", "80ms", "120ms", "200ms", "300ms", "500ms", "800ms", "1.2s", "2s"};
	static constexpr int kPenvDecayDefault = 4;  // 80 ms: a kick's drop
	int penvDecay = kPenvDecayDefault;
	int penvCurve = RC_LIN;  // LIN, EXP (faster at first), LOG
	float penvSemis = 0.f;   // the Amount, -48..+48 semitones (0 = off)
	float penv = 0.f;
	float penvK_ = 1.f, penvDt_ = -1.f;
	int penvSeen_ = -1;
	int sdLook_ = 0;
	bool sdActive_ = false;  // a macro or a follower is set, or still gliding to rest
	bool macrosLive() const {
		for (int n = 0; n < kMachineMacros; n++)
			if (macro[n] != 0.f || macroSrc[n] >= 0 || now[MSRC_MAC1 + n] != 0.f)
				return true;
		if (macroMemAny())
			return true;
		for (int k = 0; k < kAmpFollowers; k++)
			if (now[MSRC_AMP1 + k] != 0.f)
				return true;
		return false;
	}
	bool ampAny() const {
		for (const AmpFollow& f : amp)
			if (f.on())
				return true;
		return false;
	}
	/// (lot1512) The macros, the followers and the pitch envelope at their defaults.
	// (lot1512 sounddesign, suite) The macros' memory: a value a scene of the
	// machine (Instrument: currentPattern(), recalled when the scene starts; the
	// hand moves it after) and a value a step (a step lock: while that step
	// plays, Instrument: macroStepNow()). Bit n of the masks = macro n set.
	static constexpr int kMacroScenes = 32;  // (corrlis) one per rack scene, A1-D8 (16: C1-D8 were not kept)
	static constexpr int kMacroSteps = 64;
	uint8_t macroSceneSet[kMacroScenes] = {};
	float macroScene[kMacroScenes][kMachineMacros] = {};
	uint8_t macroStepSet[kMacroSteps] = {};
	float macroStepVal[kMacroSteps][kMachineMacros] = {};
	int macroSceneNow = -1;  // the scene the machine plays (-1 none), set every sample by Instrument
	int macroStepNow = -1;   // the step it plays (-1 none)
	int macroSceneSeen_ = -2;
	bool macroMemAny() const {
		for (uint8_t b : macroSceneSet)
			if (b)
				return true;
		for (uint8_t b : macroStepSet)
			if (b)
				return true;
		return false;
	}
	void macroMemClear() {
		for (uint8_t& b : macroSceneSet)
			b = 0;
		for (uint8_t& b : macroStepSet)
			b = 0;
		macroSceneSeen_ = -2;
	}
	/// The scene's value of macro n written (the hand turned it while the scene plays).
	void macroSceneStore(int n) {
		if (macroSceneNow < 0 || macroSceneNow >= kMacroScenes || n < 0 || n >= kMachineMacros)
			return;
		macroScene[macroSceneNow][n] = macro[n];
		macroSceneSet[macroSceneNow] |= static_cast<uint8_t>(1u << n);
	}
	/// Step `st`'s lock of macro n: set to v (0..1), or removed (v < 0).
	void macroStepLock(int st, int n, float v) {
		if (st < 0 || st >= kMacroSteps || n < 0 || n >= kMachineMacros)
			return;
		if (v < 0.f)
			macroStepSet[st] &= static_cast<uint8_t>(~(1u << n));
		else {
			macroStepVal[st][n] = v > 1.f ? 1.f : v;
			macroStepSet[st] |= static_cast<uint8_t>(1u << n);
		}
	}
	bool macroStepLocked(int st, int n) const {
		return st >= 0 && st < kMacroSteps && n >= 0 && n < kMachineMacros && (macroStepSet[st] >> n & 1u);
	}
	bool soundDesignDefault() const {
		for (int n = 0; n < kMachineMacros; n++)
			if (macro[n] != 0.f || macroSrc[n] >= 0 || macroAmt[n] != 0.f)
				return false;
		if (macroMemAny())
			return false;
		for (const AmpFollow& f : amp)
			if (!f.isDefault())
				return false;
		return penvDecay == kPenvDecayDefault && penvCurve == RC_LIN && penvSemis == 0.f;
	}
	void soundDesignDefaults() {
		for (int n = 0; n < kMachineMacros; n++) {
			macro[n] = 0.f;
			macroSrc[n] = -1;
			macroAmt[n] = 0.f;
		}
		for (AmpFollow& f : amp) {
			f.settingsFrom(AmpFollow());
			f.reset();
		}
		penvDecay = kPenvDecayDefault;
		penvCurve = RC_LIN;
		penvSemis = 0.f;
		macroMemClear();
	}
	/// The source a macro may be moved by: any of the base but the macros.
	static bool macroSourceOk(int s) { return s >= 0 && s < kModSourcesWhole && !(s >= MSRC_MAC1 && s < MSRC_MAC1 + kMachineMacros); }
	/// The name of what follower `f` hears, <= 7 characters: "--", "SELF", "KICK", "RACINE", "BUS A".
	void ampFromName(int from, char* out, size_t size) const {
		if (from == AF_OFF)
			std::snprintf(out, size, "--");
		else if (from >= AF_PART1 && from < AF_PART1 + kFollowParts) {
			const int p = from - AF_PART1;
			if (partNames && p < partCount && partNames[p])
				std::snprintf(out, size, "%.7s", partNames[p]);
			else
				std::snprintf(out, size, "PART %d", p + 1);
		}
		else if (from == AF_VOX)
			std::snprintf(out, size, "VOX IN");
		else if (from >= AF_BUSA && from < kAmpFroms)
			std::snprintf(out, size, "BUS %c", 'A' + (from - AF_BUSA));
		else {
			ampFromKey(from, out, size);
			if (size > 7)
				out[7] = 0;
		}
	}
	/// The next FROM `delta` places on (the parts the machine has not are skipped).
	int ampFromStep(int from, int delta) const {
		const int d = delta > 0 ? 1 : -1;
		for (int k = 0; k < (delta < 0 ? -delta : delta); k++) {
			int next = from + d;
			while (next >= AF_PART1 && next < AF_PART1 + kFollowParts && next - AF_PART1 >= partCount)
				next += d;
			if (next < 0 || next >= kAmpFroms)
				break;
			from = next;
		}
		return from;
	}

	ModSources() {
		lfo3.reseed(0x51ED2705u);  // (corrmod, M13) RANDOM: not LFO 2's steps; the same ones at each opening
		lfo2.rate = 3;  // 1/2: a little faster than LFO 1 (one bar)
		lfo2.shape = ModLfo::SH_TRI;
		lfo3.rate = 0;  // 4 BAR, a slow sine
	}
	/// The settings back to a new machine's (the state goes on).
	void defaults() {
		ModSources d;
		lfo2.rate = d.lfo2.rate;
		lfo2.shape = d.lfo2.shape;
		lfo2.sync = d.lfo2.sync;
		lfo3.rate = d.lfo3.rate;
		lfo3.shape = d.lfo3.shape;
		lfo3.sync = d.lfo3.sync;
		lfo2.retrig = lfo3.retrig = false;  // (corr flux F17)
		lfo2.fade = lfo3.fade = 0;
		lfo2.fadeGain = lfo3.fadeGain = 1.f;
		attack = d.attack;
		decay = d.decay;
		rndStepPad = d.rndStepPad;
		link = d.link;
		velFrom = 0;  // (corr flux F16)
		note1 = NoteMod();
	}
	bool isDefault() const {
		ModSources d;
		return lfo2.pack() == d.lfo2.pack() && lfo3.pack() == d.lfo3.pack() && attack == d.attack && decay == d.decay
		    && rndStepPad == d.rndStepPad && link == d.link && velFrom == 0 && note1.isDefault();
	}
	/// (v3 SEVE) then SEVE's eight sources (MSRC_SEVE1 follows the machines').
	// (v6) then the four machines after SPORE: every source from MACRO 1 on.
	static int links() { return kModSourcesWhole - MSRC_MACRO1; }
	/// The source MOD + pad 6 makes.
	int linkSource() const { return MSRC_MACRO1 + (link < 0 ? 0 : (link >= links() ? links() - 1 : link)); }
	float rnd() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return static_cast<float>(seed % 20001u) / 10000.f - 1.f;
	}
	/// A note (or a hit) starts now, at velocity `v` (0..1): the envelope starts
	/// again from where it is (no click), the velocity and RND NOTE are taken.
	void note(float v) {
		vel = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		envStage = 1;
		rndNote = rnd();
		lfo2.noteOn();  // (corr flux F17) RETRIG, FADE
		lfo3.noteOn();
		penv = 1.f;  // (lot1512 sounddesign) the pitch envelope starts again
	}
	/// (corr flux F17) The pitch of the note (volts, 0 V = C4): NOTE = volts / 5.
	void notePitch(float volts) {
		const float k = std::isfinite(volts) ? volts / 5.f : 0.f;
		key = k < -1.f ? -1.f : (k > 1.f ? 1.f : k);
	}
	/// `dt` seconds later: every source, smoothed into now[].
	void tick(float dt, float bpm, const Transport& t, const RackMod& rack) {
		float a = kAttack[attack < 0 ? 0 : (attack >= kTimes ? kTimes - 1 : attack)];
		float d = kDecay[decay < 0 ? 0 : (decay >= kTimes ? kTimes - 1 : decay)];
		if (envStage == 1) {
			env += dt / a;
			if (env >= 1.f) {
				env = 1.f;
				envStage = 2;
			}
		}
		else if (envStage == 2) {
			// (2026-11-20, perf) The factor kept while dt and the decay stay (the same float).
			if (!decaySet_ || dt != decayDt_ || d != decayD_) {
				decaySet_ = true;
				decayDt_ = dt;
				decayD_ = d;
				decayK_ = std::exp(-dt * 6.9f / d);
			}
			env *= decayK_;  // -60 dB over the decay
			if (env < 1e-4f) {
				env = 0.f;
				envStage = 0;
			}
		}
		if (t.running.load(std::memory_order_relaxed)) {
			int64_t step = t.tick.load(std::memory_order_relaxed) / 6;  // a 1/16 at 24 ppqn
			if (step != stepSeen) {
				stepSeen = step;
				rndStep = rnd();
			}
		}
		else
			stepSeen = -1;
		float raw[kModSourcesEvery] = {};
		raw[MSRC_LFO2] = lfo2.advanceWith(dt, bpm, t);
		raw[MSRC_LFO3] = lfo3.advanceWith(dt, bpm, t);
		raw[MSRC_ENV] = env;
		raw[MSRC_VEL] = vel;
		raw[MSRC_RNDNOTE] = rndNote;
		raw[MSRC_RNDSTEP] = rndStep;
		raw[MSRC_NOTE] = key;  // (corr flux F17)
		raw[MSRC_STRIP] = strip;
		for (int n = 0; n < kRackMacroValues; n++)
			raw[MSRC_MACRO1 + n] = rack.macro[n].load(std::memory_order_relaxed);
		const float machStep = dt > 0.f ? dt / kMachineRampSeconds : 1.f;
		for (int k = 0; k < kRackMachines; k++) {
			// (corr2 flux F3) a machine that stopped publishing: its two sources ramp to 0
			const uint32_t mb = rack.machineBeat[k].load(std::memory_order_relaxed);
			float& g = machGain_[k];
			if (mb != machBeatSeen_[k]) {
				machBeatSeen_[k] = mb;
				machStill_[k] = 0.f;
				g = g + machStep > 1.f ? 1.f : g + machStep;
			}
			else if (machStill_[k] < kMachineStillSeconds)
				machStill_[k] += dt;
			else if (g > 0.f)
				g = g - machStep < 0.f ? 0.f : g - machStep;
			else
				continue;  // (corrlis, CPU) not in the rack: 0, as `raw` starts
			raw[otherSource(k)] = g * rack.env[k].load(std::memory_order_relaxed);
			raw[otherSource(k) + 1] = g * rack.mlfo[k].load(std::memory_order_relaxed);
		}
		{  // (chant2) CHANT's FLOW, with its other two sources
			const float g = machGain_[kChantPlace];
			raw[MSRC_FLOW] = g > 0.f ? g * rack.chantFlow.load(std::memory_order_relaxed) : 0.f;
			raw[MSRC_FLOWGATE] = g > 0.f ? g * rack.chantFlowGate.load(std::memory_order_relaxed) : 0.f;
		}
		// (v6, V3) SEVE standing still (bypassed) for half a second: its sources at rest.
		uint32_t beat = rack.seveBeat.load(std::memory_order_relaxed);
		if (beat != seveBeatSeen_) {
			seveBeatSeen_ = beat;
			seveStill_ = 0;
		}
		else if (seveStill_ < kSeveStill)
			seveStill_++;
		bool seveOn = seveStill_ < kSeveStill;
		// (corr flux F18) LUCIOLE the same way.
		uint32_t lb = rack.lucioleBeat.load(std::memory_order_relaxed);
		if (lb != lucBeatSeen_) {
			lucBeatSeen_ = lb;
			lucStill_ = 0;
		}
		else if (lucStill_ < kSeveStill)
			lucStill_++;
		const bool lucOn = lucStill_ < kSeveStill;
		for (int n = 0; n < kLucioleValues; n++)
			raw[MSRC_LUC1 + n] = lucOn ? rack.luciole[n].load(std::memory_order_relaxed) : 0.f;
		for (int n = 0; n < kSeveSources; n++)  // (v3 SEVE)
			raw[seveSource(n)] = seveOn ? rack.seve[n].load(std::memory_order_relaxed) : 0.f;
		// (lot1512 sounddesign) the macros: the hand, plus the source that moves each
		// (its value of the sample before), kept in 0..1; smoothed below as the others.
		// Looked at every 256 samples while nothing of it is set (no cost at rest).
		if (--sdLook_ <= 0) {
			sdLook_ = 256;
			sdActive_ = macrosLive() || ampAny();
		}
		if (sdActive_ && macroSceneNow != macroSceneSeen_) {  // (lot1512, suite) a scene starts: its macros
			macroSceneSeen_ = macroSceneNow;
			if (macroSceneNow >= 0 && macroSceneNow < kMacroScenes && macroSceneSet[macroSceneNow])
				for (int n = 0; n < kMachineMacros; n++)
					if (macroSceneSet[macroSceneNow] >> n & 1u)
						macro[n] = macroScene[macroSceneNow][n];
		}
		const bool stepLocks = sdActive_ && macroStepNow >= 0 && macroStepNow < kMacroSteps && macroStepSet[macroStepNow];
		for (int n = 0; sdActive_ && n < kMachineMacros; n++) {
			float v = stepLocks && (macroStepSet[macroStepNow] >> n & 1u) ? macroStepVal[macroStepNow][n] : macro[n];
			if (macroSrc[n] >= 0 && macroSourceOk(macroSrc[n]) && macroAmt[n] != 0.f)
				v += macroAmt[n] * now[macroSrc[n]];
			raw[MSRC_MAC1 + n] = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		}
		// (2026-11-20, perf) The smoothing's coefficient, kept while dt stays.
		if (!smoothSet_ || dt != smoothDt_) {
			smoothSet_ = true;
			smoothDt_ = dt;
			smoothC_ = dt > 0.f ? 1.f - std::exp(-dt / kSmoothSeconds) : 1.f;
		}
		float c = smoothC_;
		for (int s = MSRC_LFO2; s < MSRC_AMP1; s++) {  // (lot1512) the sources of before, as before
			float x = std::isfinite(raw[s]) ? raw[s] : 0.f;
			now[s] = primed ? now[s] + c * (x - now[s]) : x;
		}
		for (int s = MSRC_OTHER3; s < kModSourcesWhole; s++) {  // (corrmod) ATELIER's and LISIERE's, the same; (app_seve) SEVE 9-16
			float x = std::isfinite(raw[s]) ? raw[s] : 0.f;
			now[s] = primed ? now[s] + c * (x - now[s]) : x;
		}
		for (int s = MSRC_MAC1; sdActive_ && s < MSRC_MAC1 + kMachineMacros; s++) {  // (lot1512) the macros, smoothed (3 ms)
			float x = std::isfinite(raw[s]) ? raw[s] : 0.f;
			now[s] = primed ? now[s] + c * (x - now[s]) : x;
		}
		tickSoundDesign(dt);  // (lot1512) the followers and the pitch envelope: their own times
		// (corr flux F11, analyse finale E2, T33) KICK and RACK LFO through a
		// smoothing of their own, 1 ms (not 3: the pump stays dry): a route of
		// KICK no longer drops a level from 0.73 to 0 in half a millisecond.
		if (!rackSmoothSet_ || dt != rackDt_) {
			rackSmoothSet_ = true;
			rackDt_ = dt;
			rackC_ = dt > 0.f ? 1.f - std::exp(-dt / kRackSmoothSeconds) : 1.f;
		}
		for (int s = MSRC_RACK_LFO; s <= MSRC_KICK; s++) {
			float x = rackSourceValueOf(rack, s);
			x = std::isfinite(x) ? x : 0.f;
			now[s] = primed ? now[s] + rackC_ * (x - now[s]) : x;
		}
		primed = true;
	}
	/// (lot1512 sounddesign) The followers (each with its attack / release: no
	/// smoothing more) and the pitch envelope (it jumps to 1 at the note: the drop
	/// of a kick starts at once), into now[].
	void tickSoundDesign(float dt) {
		if (penv > 0.f) {
			if (dt != penvDt_ || penvDecay != penvSeen_) {
				penvDt_ = dt;
				penvSeen_ = penvDecay;
				const float d = kPenvDecayS[penvDecay < 0 ? 0 : (penvDecay >= kPenvDecays ? kPenvDecays - 1 : penvDecay)];
				penvK_ = dt > 0.f ? std::exp(-dt * 6.9f / d) : 0.f;
			}
			now[MSRC_PENV] = routeCurved(penv, penvCurve);
			penv *= penvK_;
			if (penv < 1e-4f)
				penv = 0.f;
		}
		else
			now[MSRC_PENV] = 0.f;
		if (!sdActive_)
			return;  // (nothing on: AMP stays 0)
		bool any = false;
		for (const AmpFollow& f : amp)
			any |= f.on();
		if (!any) {
			for (int k = 0; k < kAmpFollowers; k++)
				now[MSRC_AMP1 + k] = 0.f;
			return;
		}
		ampBands_.set(dt);
		VoiceBus& bus = ampBus ? *ampBus : VoiceBus::get();
		for (int k = 0; k < kAmpFollowers; k++) {
			AmpFollow& f = amp[k];
			if (!f.on()) {
				now[MSRC_AMP1 + k] = 0.f;
				continue;
			}
			float x = 0.f;
			if (f.from == AF_SELF)
				x = selfMono;
			else if (f.from >= AF_PART1 && f.from < AF_PART1 + kFollowParts)
				x = f.from - AF_PART1 < partCount ? part[f.from - AF_PART1] : 0.f;
			else {
				float l = 0.f, r = 0.f;
				if (bus.read(ampFromCell(f.from), l, r, f.seen, f.same))
					x = 0.5f * (l + r);
			}
			now[MSRC_AMP1 + k] = f.step(x, dt, ampBands_.cLow, ampBands_.cHigh);
		}
	}
	/// The settings as one integer each for the patch (Instrument "pushModSrc").
	int packTimes() const { return (attack & 0xFF) | ((decay & 0xFF) << 8) | ((rndStepPad ? 1 : 0) << 16); }
	void unpackTimes(int v) {
		attack = v & 0xFF;
		decay = (v >> 8) & 0xFF;
		rndStepPad = ((v >> 16) & 1) != 0;
		if (attack >= kTimes)
			attack = kAttackDefault;
		if (decay >= kTimes)
			decay = kDecayDefault;
	}
};

struct ModIn {
	ModAssign a;
	/// (2026-11-14, r2) The common sources of the routes (LFO 2, LFO 3, ENV, VEL,
	/// RND, the rack macros, the other machines), run by Instrument::process().
	ModSources src;
	/// (lot1512 sounddesign) The machine's sound stage (mid / side, AM / RING / FILT by
	/// another machine), page MOD:SOUND, played by Instrument::shareAudio.
	SoundStage stage;
	/// (lot1512 sounddesign) FOLLOW (core/LineBus.hpp, page MOD:FOLLOW): the
	/// machine this one plays the line of (index of kRackMachineKeys, -1 = off),
	/// moved by octaves and semitones. Instrument does the rest; `followVoices`
	/// (0 = this machine takes no notes) and `followState` are written by it.
	enum FollowState { FS_OFF, FS_PLAYING, FS_WAITING, FS_LOOP, FS_TAKEN, FS_SELF };
	/// (lot1512 sounddesign, suite) The step held for a lock (Instrument:
	/// macroStepHeld(), -1 none): page MACRO's encoders write that step's locks.
	int macroLockStep = -1;
	int followFrom = -1;
	int followOct = 0;   // -3..3
	int followSemi = 0;  // -12..12
	int followDelay = 0;  // (lot1512, suite) core::kFollowDelayNames: 0 .. 1/2
	int followCond = 0;   // core::FollowCond: ALL, 1:2 ... 50 %
	int followVoices = 0;
	int followState = FS_OFF;
	bool followDefault() const { return followFrom < 0 && followOct == 0 && followSemi == 0 && followDelay == 0 && followCond == 0; }
	void followClear() {
		followFrom = -1;
		followOct = 0;
		followSemi = 0;
		followDelay = 0;
		followCond = 0;
	}
	/// (lot1512 sounddesign) The machine plays the pitch envelope on its notes
	/// (Instrument::pitchEnvHas): page MOD:PITCH's Amount is heard there; false =
	/// the page says "none" (P ENV is still a source for any route).
	bool penvHas = false;
	bool slowLayers = false;
	/// What the pitch envelope adds to the pitch now, in semitones (0 at rest: the
	/// machine adds it to the pitch of its notes; Amount 0 = exactly 0).
	float penvSemisNow() const { return src.penvSemis != 0.f ? src.penvSemis * src.now[MSRC_PENV] : 0.f; }
	/// (r2) The table the machine reads its routes with (routeOffset, apply):
	/// Instrument's common MOD pages name the routes with it. nullptr until then.
	mutable const ModTable* seenTable = nullptr;
	/// (2026-11-14, r2, modulation.md D-N7) A target that does nothing now (the
	/// insert of an effect not chosen, a native of an engine not chosen): the
	/// machine says it through Instrument (modTargetIdle), the CV IN page and
	/// the ROUTES page show it ("idle", '-'). nullptr = never idle (as before).
	bool (*idleOf)(const void* ctx, const ModTable& table, int index) = nullptr;
	const void* idleCtx = nullptr;
	bool targetIdle(const ModTable& table, int index) const { return idleOf && table.valid(index) && idleOf(idleCtx, table, index); }
	/// (parnote) Setting `index` takes the sources PER NOTE now: the engine that plays reads it
	/// voice by voice. nullptr = this machine has none (no page NOTE, no pads, no such route).
	bool (*noteOf)(const void* ctx, const ModTable& table, int index, int source) = nullptr;
	const void* noteCtx = nullptr;
	/// A route of `source` does something on `index`.
	bool sourceFits(const ModTable& table, int index, int source) const {
		if (slowSource(source)) return slowLayers;
		return !noteSource(source) || (noteOf && table.valid(index) && noteOf(noteCtx, table, index, source));
	}
	/// (r2) Instrument::process(), every sample: the common sources `dt` later;
	/// `note` = a note started (the machine's modNoteNow) at velocity `vel`.
	void tickSources(float dt, float bpm, const Transport& t, bool note, float vel) {
		if (note)
			src.note(vel);
		src.tick(dt, bpm, t, RackMod::get());
		jackDt_ = dt;  // (corr flux F11) the jacks' ramp: the time since setJacks()
		jackTicks_++;
	}
	/// (ergo) INIT of a sound: the routes aimed at its element (`prefix`; they are in the
	/// machine's Undo) taken off when `clear`. Returns what still moves it, for the display:
	/// the MOD jacks wired to it (or to the element chosen, "*"), a route left, P ENV.
	int initMods(const ModTable& table, const char* prefix, bool clear) {
		int left = 0;
		auto own = [&](int i) { return table.valid(i) && !std::strcmp(table.t[i].prefix, prefix); };
		auto chosen = [&](int i) { return table.valid(i) && !std::strcmp(table.t[i].prefix, "*"); };
		for (int r = 0; r < kModRoutes; r++) {
			if (!routeActive(r))
				continue;
			if (own(a.route[r].target) && clear)
				a.route[r] = ModRoute();
			else if (own(a.route[r].target) || chosen(a.route[r].target))
				left++;
		}
		for (int i = 0; i < kModIns; i++)
			left += wired[i] && a.amount[i] != 0.f && (own(a.target[i]) || chosen(a.target[i])) ? 1 : 0;
		return left + (penvHas && src.penvSemis != 0.f ? 1 : 0);
	}
	/// (corrmod, M18) The same by setting: the routes aimed at those `mine(target)` says go.
	template <class Mine>
	int initModsOf(const ModTable& table, Mine mine) {
		int left = 0;
		auto chosen = [&](int i) { return table.valid(i) && !std::strcmp(table.t[i].prefix, "*"); };
		for (int r = 0; r < kModRoutes; r++) {
			if (!routeActive(r) || !table.valid(a.route[r].target))
				continue;
			if (mine(table.t[a.route[r].target]))
				a.route[r] = ModRoute();
			else if (chosen(a.route[r].target))
				left++;
		}
		for (int i = 0; i < kModIns; i++)
			left += wired[i] && a.amount[i] != 0.f && table.valid(a.target[i]) && (mine(table.t[a.target[i]]) || chosen(a.target[i])) ? 1 : 0;
		return left + (penvHas && src.penvSemis != 0.f ? 1 : 0);
	}
	/// What INIT says: "INIT A: SUB bare", or what still moves it.
	static void initText(char* out, size_t size, const char* what, int left) {
		if (left)
			std::snprintf(out, size, "INIT %s  %d MOD still on", what, left);
		else
			std::snprintf(out, size, "INIT %s: bare", what);
	}
	/// (r2) The value of a common source now (smoothed).
	float sourceNow(int source) const { return commonSource(source) ? src.now[source] : 0.f; }
	float cv[kModIns] = {};        // volts at the MOD jacks, this sample ((corr flux F11) ramped: 10 V in 3 ms)
	// (corr flux F11, T33) What jumps at the jacks no longer clicks: the volts
	// ramp (10 V in 3 ms: -5 V to +5 V, the setting's travel both ways at
	// 100 %; a slower CV passes as it is: a 5 V sine up to ~100 Hz), the amount
	// (the dose) is smoothed (3 ms).
	// A stepped target (a switch, a number) takes the volts and the amount as
	// they are: it does not pass through the steps between.
	float cvRaw[kModIns] = {};
	float amountNow[kModIns] = {};
	bool jacksPrimed_ = false;
	float jackDt_ = 0.f;
	int jackTicks_ = 0;
	float jackCDt_ = -1.f, jackC_ = 1.f;
	static constexpr float kJackRampSeconds = 0.003f;
	static constexpr float kJackRampVolts = 2.f * kModVolts;
	bool wired[kModIns] = {};      // a cable in
	bool outWired[kCvOuts] = {};   // a cable out
	int learning = -1;             // 0..3 MOD n, 4..5 CV OUT n, -1 none
	float modded[kModIns] = {};    // what each target plays at, after all the jacks
	float outVolts[kCvOuts] = {};  // the CV OUT, this sample (the display)
	// (2026-11-05) The sources of the gesture's routes, set by the machine
	// before apply(): its LFO (-1..1, the shape before its own Depth) and the
	// pressure of the pads (0..1). A machine with an LFO per element hands a
	// `source` to apply() instead.
	float lfoNow = 0.f;
	float pressNow = 0.f;
	int routeRef[kModRoutes] = {-1, -1, -1, -1, -1, -1, -1, -1};  // where each route went at the last apply()
	float routeModded[kModRoutes] = {};
	// The gesture, on the audio thread: the encoder's turn (Instrument sets it
	// before handing the encoder on), Shift (fine), Delete (remove).
	int gestureDelta = 0;
	bool gestureFine = false, gestureDelete = false;
	bool gestureKept = false;  // the Undo entry of this hold is kept
	int gestureRoute = -1;     // the route the last turn touched
	enum GestureResult { GR_SET, GR_REMOVED, GR_NONE, GR_FULL, GR_NOTNOTE };  // NOTNOTE: (parnote) not read voice by voice
	int gestureResult = GR_NONE;
	// The panel's menu "Modulate by LFO / pressure" (UI thread -> audio thread).
	std::atomic<int> routeAsk{-1};
	int routeAskAmount = 0;  // percent, taken with routeAsk
	std::atomic<int> shownRouteTarget[kModRoutes];
	std::atomic<int> shownRouteSource[kModRoutes];
	std::atomic<float> shownRouteAmount[kModRoutes];
	std::atomic<int> shownRouteFlags[kModRoutes] = {};  // curve, bit 8: muted
	std::atomic<float> shownNow[kModSourcesEvery] = {}, shownCv[kModIns] = {};
	std::atomic<int> shownRouteApplied[kModRoutes];
	std::atomic<float> shownRouteModded[kModRoutes];

	// The asks of the right-click menus (UI thread), taken by the audio thread
	// (takeAsk); what the panel shows (publish(), read by the UI thread).
	std::atomic<int> ask{-1};
	std::atomic<int> shownTarget[kModIns];
	std::atomic<int> shownSource[kCvOuts];
	std::atomic<bool> shownWired[kModIns];
	// The editor of the panel (core/Editor.hpp): where each jack went at the
	// last apply() (-1 = nowhere: no cable, no target), what it plays there,
	// and the volts of the CV OUT.
	std::atomic<int> shownApplied[kModIns];
	std::atomic<float> shownModded[kModIns];
	std::atomic<float> shownAmount[kModIns];
	std::atomic<float> shownVolts[kCvOuts];

	ModIn() {
		for (int i = 0; i < kModIns; i++) {
			shownTarget[i].store(-1, std::memory_order_relaxed);
			shownWired[i].store(false, std::memory_order_relaxed);
			shownApplied[i].store(-1, std::memory_order_relaxed);
			shownModded[i].store(0.f, std::memory_order_relaxed);
			shownAmount[i].store(kModAmountDefault, std::memory_order_relaxed);
		}
		for (int o = 0; o < kCvOuts; o++)
			shownVolts[o].store(0.f, std::memory_order_relaxed);
		for (int o = 0; o < kCvOuts; o++)
			shownSource[o].store(CVS_OFF, std::memory_order_relaxed);
		for (int r = 0; r < kModRoutes; r++) {
			shownRouteTarget[r].store(-1, std::memory_order_relaxed);
			shownRouteSource[r].store(MSRC_LFO, std::memory_order_relaxed);
			shownRouteAmount[r].store(0.f, std::memory_order_relaxed);
			shownRouteApplied[r].store(-1, std::memory_order_relaxed);
			shownRouteModded[r].store(0.f, std::memory_order_relaxed);
		}
	}

	// --- the jacks, each sample ------------------------------------------------
	/// (réanalyse 4) The machine's guest feed (core/GuestFeed.hpp), set once by
	/// the machine; nullptr = none. A jack with no cable takes the guest's volt.
	GuestFeed* feed = nullptr;
	/// Bit i: MOD i+1 takes its volts from the guest right now.
	uint8_t fedMask = 0;
	void setJacks(const float* volts, const bool* cabled, const bool* outCabled = nullptr) {
		float g[kModIns] = {};
		uint8_t live = feed ? feed->take(g) : 0;
		fedMask = 0;
		// (corr flux F11) the time since the last call (the sources tick every
		// sample; a machine that sets its jacks every N samples ramps N times as far).
		const float dt = (jackDt_ > 0.f ? jackDt_ : 1.f / 48000.f) * static_cast<float>(jackTicks_ > 1 ? jackTicks_ : 1);
		jackTicks_ = 0;
		const float step = kJackRampVolts * dt / kJackRampSeconds;
		if (dt != jackCDt_) {  // (MinGW's exp is slow: kept while dt stays)
			jackCDt_ = dt;
			jackC_ = 1.f - std::exp(-dt / kJackRampSeconds);
		}
		const float c = jackC_;
		for (int i = 0; i < kModIns; i++) {
			const bool was = wired[i];
			wired[i] = cabled && cabled[i];
			float v = volts && wired[i] ? volts[i] : 0.f;
			if (!wired[i] && i < GuestFeed::kVolts && ((live >> i) & 1u)) {
				wired[i] = true;
				v = g[i];
				fedMask |= static_cast<uint8_t>(1u << i);
			}
			cvRaw[i] = std::isfinite(v) ? (v < -12.f ? -12.f : (v > 12.f ? 12.f : v)) : 0.f;
			// A cable plugged in: its volts at once, as before; no sources running
			// (tickSources never called: no time to ramp over): as before too.
			if (!jacksPrimed_ || (wired[i] && !was) || jackDt_ <= 0.f) {
				cv[i] = cvRaw[i];
				amountNow[i] = a.amount[i];
				continue;
			}
			const float d = cvRaw[i] - cv[i];
			cv[i] += d > step ? step : (d < -step ? -step : d);
			amountNow[i] += c * (a.amount[i] - amountNow[i]);
		}
		jacksPrimed_ = true;
		for (int o = 0; o < kCvOuts; o++)
			outWired[o] = outCabled && outCabled[o];
	}
	/// MOD `s` is cabled and has a target.
	bool active(int s) const { return s >= 0 && s < kModIns && wired[s] && a.target[s] >= 0; }
	/// The badge MOD of the header: a cabled jack has a target, or (2026-11-05)
	/// a route of the gesture modulates something.
	bool any() const {
		for (int s = 0; s < kModIns; s++)
			if (active(s))
				return true;
		return anyRoute();
	}
	/// Route `r` has a setting and an amount.
	bool routeActive(int r) const { return r >= 0 && r < kModRoutes && a.route[r].target >= 0 && a.route[r].amount != 0.f && !a.route[r].off; }
	/// A route of `source` (-1 = any) modulates something.
	bool anyRoute(int source = -1) const {
		for (int r = 0; r < kModRoutes; r++)
			if (routeActive(r) && (source < 0 || a.route[r].source == source))
				return true;
		return false;
	}
	/// (lot0212, FREEZE) The LFOs on the tempo the routes read, LFO 2 and LFO 3:
	/// each one's cycle into `m` (core::FreezeMods), one in Hz: m.hz(). The
	/// machine's own LFO (MSRC_LFO) is the machine's to count.
	template <class Mods>
	void freezeLfos(Mods& m) const {
		for (int r = 0; r < kModRoutes; r++) {
			if (!routeActive(r))
				continue;
			int s = a.route[r].source;
			const ModLfo* l = s == MSRC_LFO2 ? &src.lfo2 : s == MSRC_LFO3 ? &src.lfo3 : nullptr;
			if (!l)
				continue;
			int p = l->periodTicks();
			if (p > 0)
				m.ticks(p);
			else
				m.hz();
		}
	}
	/// (lot0212, FREEZE) A machine whose routes' LFO 1 is a core::ModLfo of its
	/// own (CANOPEE, ROSEE, LIANE): its cycle into `m` when a route reads it.
	template <class Mods>
	void freezeRouteLfo(const ModLfo& lfo, Mods& m) const {
		if (!anyRoute(MSRC_LFO))
			return;
		int p = lfo.periodTicks();
		if (p > 0)
			m.ticks(p);
		else
			m.hz();
	}
	/// A route of `source` aims at a setting whose prefix is `prefix` ("" = the
	/// machine's; nullptr = any): the machine keeps that element's LFO running.
	bool routeWants(const ModTable& table, int source, const char* prefix) const {
		for (int r = 0; r < kModRoutes; r++)
			if (routeActive(r) && a.route[r].source == source && table.valid(a.route[r].target)
			    && (!prefix || !std::strcmp(table.t[a.route[r].target].prefix, prefix)))
				return true;
		return false;
	}
	/// What route `r` adds to its setting for a source at `x` (LFO -1..1,
	/// pressure 0..1), in the units of the setting.
	float routeOffset(int r, const ModTable& table, float x) const {
		seenTable = &table;  // (r2) the common MOD pages name the routes with it
		if (!routeActive(r) || !table.valid(a.route[r].target) || noteSource(a.route[r].source))  // (parnote) a voice's, not the machine's
			return 0.f;
		// (2026-11-12, final) A route of the rack's sources: their value, whatever
		// the machine handed (it only knows its own LFO and the pressure).
		if (rackSource(a.route[r].source))  // (corr flux F11) smoothed (1 ms) once the sources run
			x = src.primed ? src.now[a.route[r].source] : rackSourceValue(a.route[r].source);
		else if (commonSource(a.route[r].source))  // (2026-11-14, r2) the common sources
			x = src.now[a.route[r].source];
		if (!std::isfinite(x))
			return 0.f;
		const ModTarget& m = table.t[a.route[r].target];
		float amount = a.route[r].amount < -1.f ? -1.f : (a.route[r].amount > 1.f ? 1.f : a.route[r].amount);
		if (a.route[r].curve != RC_LIN)  // (corr flux F17) LIN: the line of before, to the bit
			x = routeCurved(x, a.route[r].curve);
		return x * amount * (m.max - m.min);
	}
	/// What MOD `s` adds to its target now, in the units of the setting.
	float offset(int s, const ModTable& table) const {
		if (!active(s) || !table.valid(a.target[s]))
			return 0.f;
		const ModTarget& m = table.t[a.target[s]];
		// (corr flux F11) ramped volts and smoothed dose; a stepped target as they are.
		float am = m.stepped || !jacksPrimed_ || jackDt_ <= 0.f ? a.amount[s] : amountNow[s];
		float amount = am < -1.f ? -1.f : (am > 1.f ? 1.f : am);
		return (m.stepped ? cvRaw[s] : cv[s]) / kModVolts * amount * (m.max - m.min);
	}
	/// The four jacks onto the settings as the engine reads them: `values[ref]`
	/// (RACINE: the controls as they play, after the locks), each kept in its
	/// range. No allocation, no string: the targets are indices.
	void apply(const ModTable& table, float* values) {
		apply(table, values, [](int ref) { return ref; });
	}
	/// The same, `resolve(ref)` giving the index in `values` (a target "the
	/// element chosen", prefix "*", follows the track selected: its ref is the
	/// machine's own code, resolved here at each call).
	template <class Resolve>
	void apply(const ModTable& table, float* values, Resolve resolve) {
		apply(table, values, resolve, [this](int source, int target) {
			(void) target;
			return source == MSRC_PRESS ? pressNow : lfoNow;
		});
	}
	/// The same, `source(src, target)` giving the value of a route's source
	/// for the setting `target` (index of the table): the LFO of its element.
	template <class Resolve, class Source>
	void apply(const ModTable& table, float* values, Resolve resolve, Source source) {
		seenTable = &table;  // (r2)
		// (corrmod, M11) Everything aimed at a setting is added up, then held in its
		// range once: +100 % and -100 % cancel whichever was made first.
		Reach at[kModIns + kModRoutes];
		int n = 0;
		for (int s = 0; s < kModIns; s++) {
			appliedRef[s] = -1;
			if (!active(s) || !table.valid(a.target[s]))
				continue;
			const ModTarget& m = table.t[a.target[s]];
			int r = resolve(m.ref);
			if (r < 0)
				continue;
			appliedRef[s] = r;
			reach(at, n, values, r, m);
			values[r] += offset(s, table);
		}
		// (2026-11-05) The routes of the gesture, after the jacks.
		for (int k = 0; k < kModRoutes; k++) {
			routeRef[k] = -1;
			if (!routeActive(k) || !table.valid(a.route[k].target))
				continue;
			const ModTarget& m = table.t[a.route[k].target];
			int r = resolve(m.ref);
			if (r < 0)
				continue;
			routeRef[k] = r;
			reach(at, n, values, r, m);
			values[r] += routeOffset(k, table, source(a.route[k].source, a.route[k].target));
		}
		// All references have been cleared. No destination to clamp or publish.
		if (!n)
			return;
		for (int i = 0; i < n; i++) {
			float& v = values[at[i].r];
			v = v < at[i].lo ? at[i].lo : (v > at[i].hi ? at[i].hi : v);
		}
		for (int s = 0; s < kModIns; s++)
			if (appliedRef[s] >= 0)
				modded[s] = values[appliedRef[s]];
		for (int k = 0; k < kModRoutes; k++)
			if (routeRef[k] >= 0)
				routeModded[k] = values[routeRef[k]];
	}
	/// (corrmod, M11) A value of apply() something moves, and the range it stays in.
	struct Reach {
		int r;
		float lo, hi;
	};
	static void reach(Reach* at, int& n, const float* values, int r, const ModTarget& m) {
		for (int i = 0; i < n; i++)
			if (at[i].r == r)
				return;
		at[n].r = r;
		at[n].lo = values[r] < m.min && m.wideMin < m.min ? m.wideMin : m.min;
		at[n++].hi = values[r] > m.max + 1e-3f && m.wideMax > m.max ? m.wideMax : m.max;  // (lot2012 restes)
	}
	int appliedRef[kModIns] = {-1, -1, -1, -1};  // where each jack went at the last apply()
	/// A cabled jack moves the value `ref` (an index of apply()'s `values`): its
	/// value as it plays into `v` (the display shows it with '~').
	bool modulated(const ModTable& table, int ref, float& v) const {
		(void) table;
		for (int k = kModRoutes - 1; k >= 0; k--)  // (2026-11-05) the routes come last
			if (routeActive(k) && routeRef[k] >= 0 && routeRef[k] == ref) {
				v = routeModded[k];
				return true;
			}
		for (int s = kModIns - 1; s >= 0; s--)
			if (active(s) && appliedRef[s] >= 0 && appliedRef[s] == ref) {
				v = modded[s];
				return true;
			}
		return false;
	}

	/// CV OUT `o` in volts. `valueOf(ref)`: the setting as it plays.
	template <class ValueOf>
	float cvVolts(int o, const ModTable& table, const CvFrame& f, ValueOf valueOf) const {
		int s = o >= 0 && o < kCvOuts ? static_cast<int>(a.source[o]) : static_cast<int>(CVS_OFF);
		float x = 0.f;
		uint8_t kind = table.sourceKind(s);
		if (s == CVS_OFF || !table.sourceValid(s))
			return 0.f;
		if (s == CVS_LFO)
			x = f.lfo;
		else if (s == CVS_ENERGY)
			x = f.energy;
		else if (s == CVS_MORPH)
			x = f.morph;
		else if (s < CVS_COMMON + table.naturalCount)
			x = f.natural[s - CVS_COMMON];
		else {
			const ModTarget& m = table.t[table.sourceTarget(s)];
			float n = m.max > m.min ? (valueOf(m.ref) - m.min) / (m.max - m.min) : 0.f;
			n = n < 0.f ? 0.f : (n > 1.f ? 1.f : n);
			return kind == CV_BI ? (2.f * n - 1.f) * 5.f : 10.f * n;
		}
		if (!std::isfinite(x))
			return 0.f;
		switch (kind) {
			case CV_BI: return 5.f * (x < -1.f ? -1.f : (x > 1.f ? 1.f : x));
			case CV_PITCH: return x < -10.f ? -10.f : (x > 10.f ? 10.f : x);
			case CV_GATE: return x > 0.5f ? 10.f : 0.f;
			default: return 10.f * (x < 0.f ? 0.f : (x > 1.f ? 1.f : x));
		}
	}

	// --- learn -------------------------------------------------------------------
	/// A LEARN pad (slot 0..3 MOD, 4..5 CV OUT): learning; the same again = off.
	void learn(int slot) { learning = slot == learning || slot < 0 || slot >= kModSlots ? -1 : slot; }
	/// Learning, and the encoder turned turns a setting of the table: the turn
	/// is the target's (call the machine's Undo keep() first, then learnTurn()).
	bool learnWants(const ModTable& table, int ref) const {
		if (learning < 0)
			return false;
		const int i = table.findRef(ref);
		if (probing && i >= 0) {
			probeTable = &table;
			probeIndex = i;
		}
		return i >= 0;
	}
	/// (corrmod) A PROBE: Instrument asks which setting an encoder turns through the
	/// machine's own LEARN path (a gesture that makes no route, keeps no Undo and
	/// moves nothing), to say what moves it when a finger is put on it.
	bool probing = false;
	mutable const ModTable* probeTable = nullptr;
	mutable int probeIndex = -1;
	/// The gesture's turns taken by a machine (a turn that adds none was a refusal).
	uint32_t gestureTurns = 0;
	/// "Cutoff < LFO 2 +35% ENV -12%": what moves setting `i`; how many.
	int movedByText(const ModTable& table, int i, char* out, size_t size) const {
		int n = 0;
		if (!size)
			return 0;
		out[0] = 0;
		if (!table.valid(i))
			return 0;
		char w[96];
		int k = std::snprintf(w, sizeof(w), "%s%s%s <", table.t[i].prefix, table.t[i].prefix[0] ? ":" : "", table.t[i].name);
		auto put = [&](const char* s, float am) {
			if (k < static_cast<int>(sizeof(w)) - 20)
				k += std::snprintf(w + k, sizeof(w) - static_cast<size_t>(k), " %s %+d%%", s, static_cast<int>(std::lround(am * 100.f)));
			n++;
		};
		for (int r = 0; r < kModRoutes; r++)
			if (a.route[r].target == i && routeActive(r) && a.route[r].source < kModSourcesEvery)
				put(kModSourceNamesEvery[a.route[r].source], a.route[r].amount);
		static constexpr const char* kJack[4] = {"MOD1", "MOD2", "MOD3", "MOD4"};
		for (int s = 0; s < kModIns && s < 4; s++)
			if (a.target[s] == i && active(s))
				put(kJack[s], a.amount[s]);
		std::snprintf(out, size, "%s", w);
		return n;
	}
	/// The setting `ref` becomes the target of what is learning (its value does
	/// not move: the machine does not turn it); learning ends.
	bool learnTurn(const ModTable& table, int ref) {
		int i = table.findRef(ref);
		if (learning < 0 || i < 0)
			return false;
		if (probing) {
			lastLearned = learning;
			return true;
		}
		if (learning >= kModSlots) {  // (2026-11-05) MOD held: the gesture, learning goes on
			gestureTurn(i, sourceFits(table, i, gestureSource()));
			lastLearned = learning;
			return true;
		}
		if (learning < kModIns)
			a.target[learning] = static_cast<int16_t>(i);
		else
			a.source[learning - kModIns] = static_cast<int16_t>(table.sourceOfTarget(i));
		lastLearned = learning;
		learning = -1;
		return true;
	}
	int lastLearned = -1;
	/// The target / source of `slot` cleared (Delete + its pad).
	void clear(int slot) {
		if (slot >= 0 && slot < kModIns)
			a.target[slot] = -1;
		else if (slot >= kModIns && slot < kModSlots)
			a.source[slot - kModIns] = CVS_OFF;
		if (learning == slot)
			learning = -1;
	}
	// --- the gesture (2026-11-05): MOD held + an encoder ---------------------------------
	/// MOD (Add Track) pressed / let go. Held, the encoders that turn a setting
	/// of the table go to gestureTurn() through learnWants / learnTurn, the
	/// same path as LEARN (the value of the setting does not move).
	uint32_t gestureSerial = 0;  // (corrmod) a hold begun, a source tapped
	void gestureHold(bool on) {
		if (on) {
			gestureSerial++;
			learning = kGestureLfo;
			gestureKept = false;
			gestureRoute = -1;
			gestureResult = GR_NONE;
		}
		else if (learning >= kModSlots)
			learning = -1;
	}
	/// A pad held while MOD is: the routes made are the pressure's.
	void gesturePad(bool held) {
		if (learning >= kModSlots)
			learning = held ? kGesturePress : kGestureLfo;
	}
	/// (2026-11-12, final) A pad held while MOD is, by its place: pad 7 / 8 of
	/// the top row = the rack's LFO / the kick, any other = the pressure.
	void gesturePadAt(int row, int col, bool held) {
		if (learning < kModSlots)
			return;
		if (!held) {
			learning = kGestureLfo;
			return;
		}
		gestureSerial++;
		if (row == kModPadRow && col == kGestureRackLfoCol)
			learning = kGestureRackLfo;
		else if (row == kModPadRow && col == kGestureKickCol)
			learning = kGestureKick;
		else if (row == kModPadRow && col >= 0 && col < kGestureRackLfoCol)  // (2026-11-14, r2)
			learning = kGestureLfo + padSource(col);
		else if (noteOf && row == kModPadRow - 3 && col >= 0 && col < kNoteSources)  // (parnote) the row under MAC 1-8
			learning = kGestureLfo + MSRC_NENV + col;
		else if (padSourceBelow(row, col) >= 0)  // (lot1512 sounddesign) the two rows under it
			learning = kGestureLfo + padSourceBelow(row, col);
		else
			learning = kGesturePress;
		}
		/// (2026-11-14, r2) MOD + pad `col` (1-6) of the top row: LFO 2, LFO 3, ENV,
		/// VEL, RND (NOTE or STEP, the ENV page says), the LINK of the ENV page (a rack
		/// macro, another machine). Pads 7-8 stay RACK LFO and KICK, the other rows PRESS.
		int padSource(int col) const {
		switch (col) {
			case 0: return MSRC_LFO2;
			case 1: return MSRC_LFO3;
			case 2: return MSRC_ENV;
			case 3: return MSRC_VEL;
			case 4: return src.rndStepPad ? MSRC_RNDSTEP : MSRC_RNDNOTE;
			default: return src.linkSource();
		}
		}
		/// (lot1512 sounddesign) MOD + a pad of row 7 (under the top row): 1-4 AMP 1-4,
		/// 5 P ENV; of row 6: MAC 1-8. -1 = none (the pressure, as before).
		static int padSourceBelow(int row, int col) {
			if (row == kModPadRow - 1 && col >= 0 && col < kAmpFollowers)
				return MSRC_AMP1 + col;
			if (row == kModPadRow - 1 && col == kAmpFollowers)
				return MSRC_PENV;
			if (row == kModPadRow - 2 && col >= 0 && col < kMachineMacros)
				return MSRC_MAC1 + col;
			return -1;
		}
		bool gesture() const { return learning >= kModSlots; }
		int gestureSource() const {
		// (2026-11-14, r2) every source: its slot is kGestureLfo + source (PRESS,
		// RACK LFO, KICK were already so).
		return gestureSlot(learning) ? learning - kGestureLfo : static_cast<int>(MSRC_LFO);
		}
	/// The machine's keepModSlot() for a gesture slot: true once a hold (one
	/// Undo entry for all the turns of a hold), and once per menu ask.
	bool gestureKeep() {
		if (gestureKept || probing)
			return false;
		gestureKept = true;
		return true;
	}
	/// The route of `source` on setting `i`, -1 = none.
	int routeOf(int i, int source) const {
		for (int r = 0; r < kModRoutes; r++)
			if (a.route[r].target == i && a.route[r].source == source)
				return r;
		return -1;
	}
	/// The amount of `source` on setting `i` (0 = none).
	float routeAmount(int i, int source) const {
		int r = routeOf(i, source);
		return r >= 0 ? a.route[r].amount : 0.f;
	}
	/// Sets the route of `source` on `i` to `amount` (0 = removed). False when
	/// all the routes are taken.
	bool setRoute(int i, int source, float amount) {
		int r = routeOf(i, source);
		amount = amount < -1.f ? -1.f : (amount > 1.f ? 1.f : amount);
		if (std::fabs(amount) < 1e-4f) {
			if (r >= 0)
				a.route[r] = ModRoute();
			gestureRoute = -1;
			return true;
		}
		if (r < 0) {
			for (int k = 0; k < kModRoutes && r < 0; k++)
				if (a.route[k].target < 0 || a.route[k].amount == 0.f)
					r = k;
			if (r >= 0)
				a.route[r].curve = RC_LIN;  // (corr flux F17) a new route: straight
		}
		if (r < 0)
			return false;
		a.route[r].target = static_cast<int16_t>(i);
		a.route[r].source = static_cast<uint8_t>(source);
		a.route[r].amount = amount;
		a.route[r].off = false;
		gestureRoute = r;
		return true;
	}
	/// One turn of the gesture on setting `i`: the amount moves by the turn
	/// (1 % a detent, Shift 0.2 %), a new route starts at 0; Delete held = the
	/// route removed.
	void gestureTurn(int i, bool fits = true) {
		gestureTurns++;
		gestureTarget = i;
		int src = gestureSource();
		int r = routeOf(i, src);
		if (gestureDelete) {
			gestureResult = r >= 0 ? GR_REMOVED : GR_NONE;
			if (r >= 0)
				a.route[r] = ModRoute();
			gestureRoute = -1;
			return;
		}
		if (!fits && r < 0) {  // (parnote) refused, never a route that would do nothing
			gestureResult = GR_NOTNOTE;
			gestureRoute = -1;
			return;
		}
		float was = r >= 0 ? a.route[r].amount : 0.f;
		float v = was + static_cast<float>(gestureDelta) * (gestureFine ? 0.002f : 0.01f);
		if (r < 0 && std::fabs(v) < 1e-4f) {
			gestureResult = GR_NONE;
			return;
		}
		if (!setRoute(i, src, v)) {
			gestureResult = GR_FULL;
			return;
		}
		gestureResult = GR_SET;
		if (gestureRoute < 0)  // turned back to 0: gone
			gestureResult = GR_REMOVED;
	}
	int gestureTarget = -1;  // the setting of the last turn
	/// "MOD: TURN A CONTROL  pad=PRESS  Delete=off" (the display while MOD is held).
	void gestureText(char* out, size_t size) const {
		std::snprintf(out, size, "%s: TURN A CONTROL%s", kModSourceNamesEvery[gestureSource()], gestureDelete ? " = OFF" : "");
	}

	// --- the panel's menu "Modulate by LFO / pressure" (2026-11-05) ----------------------
	/// UI thread: setting `target` modulated by `source` at `percent` (0 = off).
	void askRoute(int target, int source, int percent) {
		if (target < 0 || target > 0x7FFF)
			return;
		percent = percent < -100 ? -100 : (percent > 100 ? 100 : percent);
		// (2026-11-12, final) bit 24: the rack's sources (2, 3), bit 15 as before.
		// (2026-11-14, r2) bits 24-28: source >> 1, every source (the same bits for 0-3).
		source = source < 0 || source >= kModSourcesEvery ? 0 : source;
		routeAsk.store(target | ((source & 1) << 15) | ((percent + 100) << 16) | (((source >> 1) & 0x3F) << 24),
		               std::memory_order_release);
	}
	/// Audio thread: an ask of the menu, applied (the machine keeps its Undo
	/// first through takeAsk(): slot kGestureLfo / kGesturePress).
	bool takeRouteAsk(int& target, int& source, int& percent) {
		// Polled at audio rate. Only exchange when the menu has published a request.
		const int v = routeAsk.load(std::memory_order_relaxed) == -1 ? -1 : routeAsk.exchange(-1, std::memory_order_acq_rel);
		if (v < 0)
			return false;
		target = v & 0x7FFF;
		source = ((v >> 15) & 1) | (((v >> 24) & 0x3F) << 1);  // (r2) every source; (corr flux F18) 6 bits, 128 sources
		percent = ((v >> 16) & 0xFF) - 100;
		return true;
	}
#ifdef PUSHRACK_APP
	/// (app LIENS) What the page of the links asks, UI thread -> audio, in order:
	/// a route as it must be (amount 0 = gone; `going` = the same drag goes on),
	/// and a setting of the common pages (id of kAutoPageBit, 0..1), of FOLLOW.
	struct AppRoute {
		int16_t target = -1;
		uint8_t source = 0;
		int8_t curve = -1;  // -1 = as it is
		float amount = 0.f;
		bool off = false, going = false;
		int16_t replace = -1;  // switch to/from per-note in one undoable request
	};
	enum AppSetOp : int { AS_PAGE, AS_FROM, AS_DELAY, AS_COND, AS_UNLINK, AS_AMPFROM, AS_STAGEFROM, AS_UNDO, AS_REDO, AS_SEVE_REMOVE };  // AMPFROM: follower << 8 | from
	struct AppSet {
		int op = AS_PAGE, id = 0;
		float v = 0.f;
	};
	SpscQueue<AppRoute, 64> appRoutes;
	SpscQueue<AppSet, 64> appSets;
	// NOTES must also check an edge queued since the last audio block.
	std::atomic<int> appFromPending{-2};  // -1 = own notes, -2 = no change pending
	int requestedFrom() const {
		const int v = appFromPending.load(std::memory_order_acquire);
		return v == -2 ? followFrom : v;
	}
	AppRoute appAsk_;
	bool appAsking_ = false;
	ModAssign askWas;         // before the link asked last, for the Undo of a machine that does not hold its links
	bool askDone = false;     // (Instrument, modKeptByBase)
	int askRun = 0;           // the turns of one drag: one entry
#endif
	/// UI thread: the amount of `source` on `target` as published (0 = none).
	float shownRoute(int target, int source) const {
		for (int r = 0; r < kModRoutes; r++)
			if (shownRouteTarget[r].load(std::memory_order_relaxed) == target && shownRouteSource[r].load(std::memory_order_relaxed) == source)
				return (shownRouteFlags[r].load(std::memory_order_relaxed) & 256) ? 0.f : shownRouteAmount[r].load(std::memory_order_relaxed);
		return 0.f;
	}

	/// "MOD 1", "OUT 2", "LFO", "PRESS".
	static void slotName(int slot, char* out, size_t size) {
		if (gestureSlot(slot))  // (2026-11-12, final) the rack's too; (2026-11-14, r2) every source
			std::snprintf(out, size, "%s", kModSourceNamesEvery[slot - kGestureLfo]);
		else if (slot >= kModIns)
			std::snprintf(out, size, "OUT %d", slot - kModIns + 1);
		else
			std::snprintf(out, size, "MOD %d", slot + 1);
	}
	/// "MOD 1: TURN A CONTROL" while learning, "" otherwise.
	void learnText(char* out, size_t size) const {
		if (learning < 0) {
			if (size)
				out[0] = 0;
			return;
		}
		char n[12];  // (2026-11-13) "RACK LFO" whole
		slotName(learning, n, sizeof(n));
		std::snprintf(out, size, "%s: TURN A CONTROL", n);
	}
	/// "MOD 1 > FILTRE:A:CUTOFF", "OUT 1 > PITCH", "MOD 2 > --".
	void assignedText(int slot, const ModTable& table, char* out, size_t size) const {
		char n[12], w[40];  // (2026-11-13) "RACK LFO" whole
		if (probing) {  // (corrmod) a finger on it
			movedByText(probeTable ? *probeTable : table, probeIndex, out, size);
			return;
		}
		slotName(slot, n, sizeof(n));
		if (slot >= kModSlots) {  // (2026-11-05) the gesture: "LFO > FILTRE:A:CUTOFF +12%"
			if (gestureResult == GR_FULL) {
				std::snprintf(out, size, "MOD: %d ROUTES FULL (Delete+turn frees one)", kModRoutes);
				return;
			}
			table.where(gestureTarget, w, sizeof(w));
			if (gestureResult == GR_NOTNOTE) {  // (parnote)
				std::snprintf(out, size, "%s: not per note here", lastWord(w));
				return;
			}
			char amt[8];
			amountText(gestureRoute >= 0 ? a.route[gestureRoute].amount : 0.f, amt, sizeof(amt));
			if (gestureResult == GR_SET && (targetIdle(table, gestureTarget) || !sourceFits(table, gestureTarget, gestureSource()))) {  // (corrmod, M15)
				std::snprintf(out, size, "%s %s: no effect now", lastWord(w), amt);
				return;
			}
			std::snprintf(out, size, "%s > %s %s", n, w, gestureResult == GR_SET ? amt : gestureResult == GR_REMOVED ? "OFF" : "--");
			return;
		}
		if (slot >= kModIns) {
			int s = a.source[slot - kModIns];
			int i = table.sourceTarget(s);
			if (i >= 0)
				table.where(i, w, sizeof(w));
			else
				table.sourceName(s, w, sizeof(w));
		}
		else
			table.where(slot >= 0 ? a.target[slot] : -1, w, sizeof(w));
		if (slot >= 0 && slot < kModIns && targetIdle(table, a.target[slot]))  // (corrmod, M15)
			std::snprintf(out, size, "%s > %s: no effect now", n, lastWord(w));
		else
			std::snprintf(out, size, "%s > %s", n, w);
	}
	/// "CUTOFF" of "1:FILTRE:CUTOFF".
	static const char* lastWord(const char* w) {
		const char* c = std::strrchr(w, ':');
		return c && c[1] ? c + 1 : w;
	}

	// --- the encoders of the two sub-pages ------------------------------------------
	/// CV IN, encoders 1-4: the target of MOD `s`, `delta` settings further in
	/// the order of the tabs (-1 = none, before the first); (familles) `group` (Shift):
	/// the first of the next group of settings (its page and element).
	void turnTarget(int s, int delta, const ModTable& table, bool group = false) {
		if (s < 0 || s >= kModIns)
			return;
		if (group) {
			turnTarget(s, delta, table, true, [](int) { return true; });
			return;
		}
		int d = delta < -4 ? -4 : (delta > 4 ? 4 : delta);
		int v = a.target[s] + d;
		a.target[s] = static_cast<int16_t>(v < -1 ? -1 : (v >= table.count ? table.count - 1 : v));
	}
	/// (v10) The same, over the targets `ok(index)` refuses (a setting of an
	/// insert not chosen, of a brain that does not play...): the lists of SPORE,
	/// SOURCE and ROSEE ran past 300 clicks. A target already there stays.
	template <class Ok>
	void turnTarget(int s, int delta, const ModTable& table, bool group, Ok ok) {
		if (s < 0 || s >= kModIns)
			return;
		int d = delta < -4 ? -4 : (delta > 4 ? 4 : delta), dir = d > 0 ? 1 : -1, v = a.target[s];
		for (int k = 0; k < (d < 0 ? -d : d); k++) {
			if (group) {
				v = table.groupStep(v, dir, ok);
				continue;
			}
			int next = v + dir;
			while (next >= 0 && next < table.count && !ok(next))
				next += dir;
			if (next >= table.count)
				break;
			v = next < 0 ? -1 : next;
		}
		a.target[s] = static_cast<int16_t>(v);
	}
	/// CV IN, encoders 5-8: the amount of MOD `s`, 1 % a step (Shift: 0.2 %).
	void turnAmount(int s, int delta, bool fine) {
		if (s < 0 || s >= kModIns)
			return;
		float v = a.amount[s] + static_cast<float>(delta) * (fine ? 0.002f : 0.01f);
		a.amount[s] = v < -1.f ? -1.f : (v > 1.f ? 1.f : v);
		if (std::fabs(a.amount[s]) < 1e-4f)
			a.amount[s] = 0.f;
	}
	/// CV OUT, encoders 1-2: the source of CV OUT `o`; (familles) `group` (Shift): the next group.
	void turnSource(int o, int delta, const ModTable& table, bool group = false) {
		if (o < 0 || o >= kCvOuts)
			return;
		int d = delta < -4 ? -4 : (delta > 4 ? 4 : delta);
		a.source[o] = static_cast<int16_t>(table.sourceStep(a.source[o], d, group));
	}

	// --- the display and the pads of the two sub-pages -----------------------------------
	/// "+50%".
	static void amountText(float v, char* out, size_t size) {
		std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(v * 100.f)));
	}
	/// CV IN: lines 2-3. Encoders 1-4 = "A:FILTRE" over "Cutoff" (MOD n over
	/// "--" when none, "learn.." while learning); 5-8 = "AMT 1" (a '*' when
	/// cabled) over the amount.
	void drawInPage(Canvas& c, const ModTable& table) const {
		char buf[24];
		for (int s = 0; s < kModIns; s++) {
			int i = a.target[s];
			if (table.valid(i)) {
				table.tabText(i, buf, sizeof(buf));
				if (targetIdle(table, i))  // (2026-11-14, r2) it does nothing now
					std::snprintf(buf, sizeof(buf), "idle");
				buf[push::kDisplayColumnWidth] = 0;
				c.setColumn(1, s, buf);
				std::snprintf(buf, sizeof(buf), "%s", table.t[i].name);
			}
			else {
				std::snprintf(buf, sizeof(buf), "MOD %d", s + 1);
				c.setColumn(1, s, buf);
				std::snprintf(buf, sizeof(buf), "--");
			}
			if (learning == s)
				std::snprintf(buf, sizeof(buf), "learn..");
			buf[push::kDisplayColumnWidth] = 0;
			c.setColumn(2, s, buf);
			std::snprintf(buf, sizeof(buf), "AMT %d%s", s + 1, wired[s] ? "*" : "");  // (corrjeu) the amount, not the target twice
			c.setColumn(1, kModIns + s, buf);
			amountText(a.amount[s], buf, sizeof(buf));
			c.setColumn(2, kModIns + s, buf);
		}
	}
	/// CV OUT: encoders 1-2 = "OUT 1" (a '*' when cabled) over the source;
	/// 3-4 = what they give now, in volts; 5-8 empty.
	void drawOutPage(Canvas& c, const ModTable& table) const {
		char buf[24];
		for (int o = 0; o < kCvOuts; o++) {
			std::snprintf(buf, sizeof(buf), "OUT %d%s", o + 1, outWired[o] ? "*" : "");
			c.setColumn(1, o, buf);
			if (learning == kModIns + o)
				std::snprintf(buf, sizeof(buf), "learn..");
			else
				table.sourceName(a.source[o], buf, sizeof(buf));
			buf[push::kDisplayColumnWidth] = 0;
			c.setColumn(2, o, buf);
			std::snprintf(buf, sizeof(buf), "VOLTS %d", o + 1);
			c.setColumn(1, kCvOuts + o, buf);
			std::snprintf(buf, sizeof(buf), "%+.2fV", outVolts[o]);
			buf[push::kDisplayColumnWidth] = 0;
			c.setColumn(2, kCvOuts + o, a.source[o] == CVS_OFF ? "" : buf);
		}
		for (int e = 2 * kCvOuts; e < push::kEncoders; e++) {
			c.setColumn(1, e, "");
			c.setColumn(2, e, "");
		}
	}
	/// Row 8 on the sub-page: the LEARN pads under their encoders, in `hue`
	/// when cabled (dim when not), white blinking while learning; the other
	/// pads of the row dark.
	void drawPads(Canvas& c, bool outPage, push::PushColor hue) const {
		for (int col = 0; col < push::kPadCols; col++) {
			int slot = modPadSlot(col, outPage);
			if (slot < 0) {
				c.setPad(kModPadRow, col, push::PushColor::Off);
				continue;
			}
			bool cabled = slot < kModIns ? wired[slot] : outWired[slot - kModIns];
			if (learning == slot)
				c.setPad(kModPadRow, col, push::PushColor::White, push::PadAnim::BlinkQuarter);
			else
				c.setPad(kModPadRow, col, cabled ? hue : push::dim(hue));
		}
	}

	// --- the right-click menus (UI thread) and the panel ---------------------------------
	/// UI thread: MOD `slot` (0..3) to target `index` (-1 none), or CV OUT
	/// `slot - 4` to source `index`. The audio thread takes it (takeAsk).
	void askSet(int slot, int index) {
		if (slot < 0 || slot >= kModSlots)
			return;
		ask.store((slot << 16) | ((index + 1) & 0xFFFF), std::memory_order_release);
	}
	/// Audio thread: a menu's ask, if any (the machine keeps its Undo, then
	/// applyAsk()).
	bool takeAsk(int& slot, int& index) {
		// Polled at audio rate. Only exchange when the menu has published a request.
		const int v = ask.load(std::memory_order_relaxed) == -1 ? -1 : ask.exchange(-1, std::memory_order_acq_rel);
		if (v < 0) {
			// (2026-11-05) The menu "Modulate by LFO / pressure": slot
			// kGestureLfo / kGesturePress, its own entry of Undo.
			int target, source, percent;
			if (!takeRouteAsk(target, source, percent)) {
#ifdef PUSHRACK_APP
				if (appRoutes.pop(appAsk_)) {
					appAsking_ = true;
					slot = kGestureLfo + appAsk_.source;
					index = appAsk_.target;
					gestureKept = appAsk_.going;  // a drag: one entry of Undo
					return true;
				}
#endif
				return false;
			}
			slot = kGestureLfo + (source >= 0 && source < kModSourcesEvery ? source : 0);  // (2026-11-12, final) the rack's too; (r2) every source
			index = target;
			routeAskAmount = percent;
			gestureKept = false;
			return true;
		}
		slot = v >> 16;
		index = (v & 0xFFFF) - 1;
		return slot >= 0 && slot < kModSlots;
	}
	void applyAsk(int slot, int index, const ModTable& table) {
#ifdef PUSHRACK_APP
		if (!appAsking_ || !appAsk_.going)
			askRun++;
		askWas = a;
		askDone = true;
		if (appAsking_) {
			appAsking_ = false;
			gestureKept = learning >= kModSlots;
			if (!table.valid(index))
				return;
			if (appAsk_.amount != 0.f && !sourceFits(table, index, appAsk_.source) && routeOf(index, appAsk_.source) < 0)
				return;  // (parnote) not read voice by voice: no such route
			if (appAsk_.replace >= 0) {
				const int old = routeOf(index, appAsk_.replace);
				if (old < 0 || routeOf(index, appAsk_.source) >= 0) return;
				a.route[old].source = appAsk_.source;  // keep its place, curve, amount and off state
				return;
			}
			setRoute(index, appAsk_.source, appAsk_.amount);
			const int r = routeOf(index, appAsk_.source);
			if (r >= 0) {
				a.route[r].off = appAsk_.off;
				if (appAsk_.curve >= 0 && appAsk_.curve < kRouteCurves)
					a.route[r].curve = static_cast<uint8_t>(appAsk_.curve);
			}
			return;
		}
#endif
		if (gestureSlot(slot)) {  // (2026-11-12, final) the rack's too; (r2) every source
			if (table.valid(index) && (routeAskAmount == 0 || sourceFits(table, index, slot - kGestureLfo)))
				setRoute(index, slot - kGestureLfo, static_cast<float>(routeAskAmount) / 100.f);
			gestureKept = learning >= kModSlots;  // a hold going on keeps its own entry
		}
		else if (slot < kModIns)
			a.target[slot] = static_cast<int16_t>(table.valid(index) ? index : -1);
		else if (slot < kModSlots)
			a.source[slot - kModIns] = static_cast<int16_t>(table.sourceValid(index) ? index : CVS_OFF);
	}
	/// UI thread (the editor of the panel): the value `ref` plays at while a
	/// cabled jack moves it (the arc of modulation), false when none does.
	bool shownModulated(int ref, float& v) const {
		for (int k = kModRoutes - 1; k >= 0; k--)  // (2026-11-05) the routes of the gesture
			if (ref >= 0 && shownRouteApplied[k].load(std::memory_order_relaxed) == ref) {
				v = shownRouteModded[k].load(std::memory_order_relaxed);
				return true;
			}
		for (int s = kModIns - 1; s >= 0; s--)
			if (ref >= 0 && shownApplied[s].load(std::memory_order_relaxed) == ref) {
				v = shownModded[s].load(std::memory_order_relaxed);
				return true;
			}
		return false;
	}
	/// What the panel draws: called at each redraw (as the machine's publish()).
	void publish() {
		for (int s = 0; s < kModIns; s++) {
			shownCv[s].store(cv[s], std::memory_order_relaxed);
			shownTarget[s].store(a.target[s], std::memory_order_relaxed);
			shownWired[s].store(wired[s], std::memory_order_relaxed);
			shownApplied[s].store(active(s) ? appliedRef[s] : -1, std::memory_order_relaxed);
			shownModded[s].store(modded[s], std::memory_order_relaxed);
			shownAmount[s].store(a.amount[s], std::memory_order_relaxed);
		}
		for (int o = 0; o < kCvOuts; o++) {
			shownSource[o].store(a.source[o], std::memory_order_relaxed);
			shownVolts[o].store(outVolts[o], std::memory_order_relaxed);
		}
		for (int r = 0; r < kModRoutes; r++) {
			bool on = routeActive(r);
			shownRouteTarget[r].store(a.route[r].target, std::memory_order_relaxed);
			shownRouteFlags[r].store(a.route[r].curve | (a.route[r].off ? 256 : 0), std::memory_order_relaxed);
			shownRouteSource[r].store(a.route[r].source, std::memory_order_relaxed);
			shownRouteAmount[r].store(a.route[r].amount, std::memory_order_relaxed);
			shownRouteApplied[r].store(on ? routeRef[r] : -1, std::memory_order_relaxed);
			shownRouteModded[r].store(routeModded[r], std::memory_order_relaxed);
		}
		for (int s = 0; s < kModSourcesEvery; s++)
			shownNow[s].store(s == MSRC_LFO ? lfoNow : s == MSRC_PRESS ? pressNow : src.now[s], std::memory_order_relaxed);
	}

	// --- the patch, by key ---------------------------------------------------------------
	const char* targetKey(int s, const ModTable& table) const {
		return s >= 0 && s < kModIns && table.valid(a.target[s]) ? table.t[a.target[s]].key : "";
	}
	/// A key saved (unknown or empty = none).
	void setTargetKey(int s, const ModTable& table, const char* key) {
		if (s >= 0 && s < kModIns)
			a.target[s] = static_cast<int16_t>(table.find(key));
	}
	const char* sourceKey(int o, const ModTable& table) const { return o >= 0 && o < kCvOuts ? table.sourceKey(a.source[o]) : ""; }
	void setSourceKey(int o, const ModTable& table, const char* key) {
		if (o >= 0 && o < kCvOuts)
			a.source[o] = static_cast<int16_t>(table.findSource(key));
	}
	/// (2026-11-05) Route `r` for the patch: its setting's key ("" = free),
	/// its source's key, its amount.
	const char* routeKey(int r, const ModTable& table) const {
		return r >= 0 && r < kModRoutes && a.route[r].amount != 0.f && table.valid(a.route[r].target) ? table.t[a.route[r].target].key : "";
	}
	static const char* routeSourceKey(int source) {
		return source >= 0 && source < kModSourcesEvery ? kModSourceKeysEvery[source] : kModSourceKeys[MSRC_LFO];  // (2026-11-12, final; r2 every source)
	}
	/// A route saved: unknown setting = left free.
	void setRouteKey(int r, const ModTable& table, const char* key, const char* sourceKey, float amount) {
		if (r < 0 || r >= kModRoutes)
			return;
		a.route[r] = ModRoute();
		int i = table.find(key);
		if (i < 0 || !std::isfinite(amount))
			return;
		a.route[r].target = static_cast<int16_t>(i);
		a.route[r].source = MSRC_LFO;
		for (int s = 0; sourceKey && s < kModSourcesEvery; s++)  // (2026-11-12, final) the rack's too; (r2) every source
			if (!std::strcmp(sourceKey, kModSourceKeysEvery[s]))
				a.route[r].source = static_cast<uint8_t>(s);
		a.route[r].amount = amount < -1.f ? -1.f : (amount > 1.f ? 1.f : amount);
	}
	/// (corr flux F17) The curve of route `r` by its key ("EXP", "LOG"; else LIN).
	void setRouteCurveKey(int r, const char* key) {
		if (r < 0 || r >= kModRoutes)
			return;
		a.route[r].curve = RC_LIN;
		for (int c = 0; key && c < kRouteCurves; c++)
			if (!std::strcmp(key, kRouteCurveNames[c]))
				a.route[r].curve = static_cast<uint8_t>(c);
	}
};


/// Appends " MOD" to the badges of core::header() when a cabled jack has a target.
inline void modBadge(const ModIn& m, char* badges, size_t size) {
	if (!m.any() || !size)
		return;
	size_t n = std::strlen(badges);
	std::snprintf(badges + n, size - n, "%sMOD", n ? " " : "");
}

/// The hints of the two sub-pages (Select held).
constexpr const char* kModInHint = "enc 1-4 target 5-8 amount  pads 1-4 LEARN  Delete+pad clear";
/// (2026-11-05) The gesture, while MOD (Add Track) is held.
constexpr const char* kModGestureHint = "MOD held: turn = LFO amount  +pad = PRESS  +Delete = off  Shift+MOD = LFO page";
/// (2026-11-14, r2) The top row while MOD is held.
constexpr const char* kModGesturePadsHint = "MOD + top row: 1 LFO2 2 LFO3 3 ENV 4 VEL 5 RND 6 LINK 7 RACK LFO 8 KICK";
/// (lot1512 sounddesign) The two rows under it.
constexpr const char* kModGesturePadsHint2 = "row 7: 1-4 AMP 5 P ENV  row 6: MAC 1-8  rows 1-5: PRESS";
constexpr const char* kCvOutHint = "enc 1-2 source of CV OUT 1-2  pads 1-2 LEARN  Delete+pad clear";

}  // namespace core
