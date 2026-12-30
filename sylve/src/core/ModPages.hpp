#pragma once
// (2026-11-14, r2, socle) The common pages of the sources of the routes, the
// same on every machine that has routes (core/ModIn.hpp ModSources). Pure
// C++17, no Rack (tests/test_r2_socle.cpp); Instrument shows them and takes
// their encoders, without the machine's own pages changing.
//
// Where: after the machine's last sub-page of MOD. Device on that page goes on
// to LFO 2, then LFO 3, ENV, ROUTES, then back to the first sub-page of MOD
// (Shift + Device: the other way). The MOD button held + scene button n reaches
// them too, after the machine's own sub-pages (line 4 names them while MOD is
// held). Any button of the row above the pads leaves them (that tab, as ever).
// On ROSEE they are behind EXPERT (Instrument::modPagesHidden).
//
//   LFO 2    enc 1 Rate, 2 Shape, 3 Sync (core::ModLfo, as the machines' LFO page); 8 = what it gives now
//   LFO 3    the same
//   ENV      enc 1 Attack, 2 Decay (the envelope a note starts again), 3 the RND of
//            pad 5 (NOTE: a value a note, STEP: a value a 1/16), 4 the LINK of pad 6
//            (MACRO 1-8, another machine's ENV or LFO); 5-8 = ENV, VEL, RND N, RND S now
//            ((corr flux F16) line 1 says what VEL follows; FORET: enc 6 = its track)
//   ROUTES   enc n = route n: its setting over its source; a turn = the next source of
//            its family, then the next family; (2026-12-24, familles) Shift + turn = the
//            next family (kRouteGroups), Delete + turn = removed
//   CURVE    (corr flux F17) enc n = the curve of route n: LIN, EXP, LOG; (familles)
//            Shift + turn = its amount (on ROUTES before)
//   ALL      (corr2 flux F5, U44) every route of the machine and every link of
//            its engine (ONDE's matrix, ModLinks), eight a view: line 2 what it
//            moves, line 3 by what; a turn says it, Delete + turn removes it;
//            Device shows the next eight, then goes on
//   (LFO 2 / LFO 3: enc 4 Retrig, enc 5 Fade, corr flux F17)
//   (lot1512 sounddesign, after ALL, the same place on every machine:)
//   MACRO    enc n = macro n (0..100 %); MOD held + a pad of row 6 + turning any
//            control = that control joins macro n (its range = the turn, bipolar);
//            MOD held + a top-row pad + turning enc n here = macro n moved by that
//            source; Delete + turn = macro n emptied (its controls, its source)
//   AMP      the envelope followers: enc 1 which (AMP 1-4), 2 From, 3 Attack,
//            4 Release, 5 Gain, 6 Thresh, 7 Band, 8 Curve (core/AmpFollow.hpp);
//            MOD + pads 1-4 of row 7 = their routes
//   PITCH    the pitch envelope: enc 1 Amount (semitones, on the pitch of the notes
//            of a machine that plays it), 2 Decay, 3 Curve; MOD + pad 5 of row 7 =
//            P ENV on any control
//   SOUND    enc 1 Width, 2 Mono<, 3 S Tone; 5 From, 6 Mode (AM RING FILT),
//            7 Depth, 8 Tone (core/SoundStage.hpp)
//   FOLLOW   enc 1 From (the machine whose line this one plays, live: notes,
//            rhythm, lengths, accents, slides; core/LineBus.hpp), 2 Oct, 3 Semi
//   FIND     (corrmod) every control the machine can modulate, page by page: enc 1 =
//            the next controls (Shift = the next tab), enc 2 = the source (Shift = the
//            next kind), enc 3-8 = six controls, a turn = how much that source moves
//            them (Delete + turn = off): a link made with one hand
//   NOTE     (parnote) what each note has for itself: enc 1-4 its envelope (Attack,
//            Decay, Sustain, Release), 5-8 its LFO (Rate, Shape, Fade, Phase). Only on a
//            machine that reads it voice by voice (ModIn::noteOf); MOD + pads 1-6 of
//            row 5 = its six sources on a control
//   ROUTES / CURVE show 8 routes; past 8 (the macros' make more), Device shows the next 8.
//
// The gesture is unchanged: MOD held + a pad of the top row chooses the source of
// the routes it makes (1 LFO 2, 2 LFO 3, 3 ENV, 4 VEL, 5 RND, 6 LINK, 7 RACK LFO,
// 8 KICK), any other pad = PRESS, no pad = the machine's LFO.
#include "ModIn.hpp"
#include "LineBus.hpp"  // (lot1512, suite) FOLLOW's Delay and Cond names

#include <cmath>
#include <cstdio>
#include <cstring>

namespace core {

// (corr flux F17, T51) CURVE after ROUTES: enc n = the curve of route n (LIN, EXP, LOG).
// (corr2 flux F5) ALL after CURVE.
// (lot1512 sounddesign) MACRO, AMP, PITCH, SOUND after ALL.
enum ModPage { MP_LFO2, MP_LFO3, MP_ENV, MP_ROUTES, MP_CURVE, MP_ALL, MP_MACRO, MP_AMP, MP_PITCH, MP_SOUND, MP_FOLLOW, MP_FIND, MP_NOTE, kModPages };
constexpr const char* kModPageNames[kModPages] = {"LFO 2", "LFO 3", "ENV", "ROUTES", "CURVE", "ALL", "MACRO", "AMP", "PITCH", "SOUND", "FOLLOW", "FIND", "NOTE"};
/// (parnote) The pages machine `m` shows: NOTE is the last, where notes have their own sources.
inline int modPagesOf(const ModIn* m) { return m && m->noteOf ? kModPages : MP_NOTE; }

/// (corr2 flux F5, contract 6) The links a machine has besides its routes
/// (CANOPEE: ONDE's matrix, Instrument::modLinkCount / modLinkText /
/// modLinkDelete), for MOD:ALL. nullptr = none.
struct ModLinks {
	virtual ~ModLinks() = default;
	virtual int count() const = 0;
	virtual bool text(int i, char* src8, char* dst8, float& amount) const = 0;
	virtual bool remove(int i) = 0;
};
/// One line of MOD:ALL: what moves it, what it moves (<= 7 characters each), how much.
struct ModAllRow {
	char src[8] = {};
	char dst[8] = {};
	float amount = 0.f;
	int8_t kind = 0;   // 0 a route of the machine (index = its route), 1 a link (ModLinks index)
	int16_t index = 0;
};
enum { MA_ROUTE, MA_LINK };
constexpr int kModAllMax = kModRoutes + 48;
inline void modAllCopy(char* out, const char* in) {
	std::snprintf(out, 8, "%s", in ? in : "");
}
/// The lines of MOD:ALL for `m` (its routes, by table `t`) and `links`: how many.
inline int modAllRows(const ModIn& m, const ModTable* t, const ModLinks* links, ModAllRow* rows, int max) {
	int n = 0;
	char buf[32];
	for (int r = 0; r < kModRoutes && n < max; r++) {
		const ModRoute& ro = m.a.route[r];
		if (!m.routeActive(r) || !t || !t->valid(ro.target))
			continue;
		ModAllRow& w = rows[n++];
		t->label(ro.target, buf, sizeof(buf));
		modAllCopy(w.dst, buf);
		modAllCopy(w.src, ro.source < kModSourcesEvery ? kModSourceNamesEvery[ro.source] : "--");
		w.amount = ro.amount;
		w.kind = MA_ROUTE;
		w.index = static_cast<int16_t>(r);
	}
	const int lc = links ? links->count() : 0;
	for (int i = 0; i < lc && n < max; i++) {
		char s8[16] = {}, d8[16] = {};
		float a = 0.f;
		if (!links->text(i, s8, d8, a))
			continue;
		ModAllRow& w = rows[n++];
		modAllCopy(w.src, s8);
		modAllCopy(w.dst, d8);
		w.amount = a;
		w.kind = MA_LINK;
		w.index = static_cast<int16_t>(i);
	}
	return n;
}
/// Lines 2-3 of MOD:ALL from line `first` (eight columns), any writer with
/// setColumn(line, col, text) (core::Canvas, Push Core's surface).
template <class W>
void modAllColumns(W& w, const ModAllRow* rows, int n, int first) {
	for (int k = 0; k < push::kEncoders; k++) {
		const int i = first + k;
		w.setColumn(1, k, i < n ? rows[i].dst : "");
		w.setColumn(2, k, i < n ? rows[i].src : (i == n && k == 0 ? "none" : ""));
	}
}
/// "MOD:ALL 1-8/11", "MOD:ALL 0".
inline void modAllTitle(char* out, size_t size, int n, int first) {
	if (n <= push::kEncoders)
		std::snprintf(out, size, "MOD:ALL %d", n);
	else
		std::snprintf(out, size, "MOD:ALL %d-%d/%d", first + 1, first + push::kEncoders < n ? first + push::kEncoders : n, n);
}
constexpr const char* kModPagesHint = "Device = next   MOD + top row pad = this source";
// (corr2 flux F6, G26) The LFO 2 / LFO 3 encoders as the other machines name an
// LFO's (core/Words.hpp LFORate); ModLfo::kKnobLabels stays for the machines'
// own LFO pages (they prefix it: ROSEE "LFO%.4s", "RACK LFO Rate").
constexpr const char* kModLfoLabels[3] = {"LFORate", "LFOShap", "LFOSync"};

/// (corr2 flux F6, G26) The title of a machine's own MOD sub-page counts the
/// common pages after it: "MOD 4/4" becomes "MOD 4/9" (`own` = its own MOD
/// sub-pages, `n` chars of `line`, no terminator needed). The rest of the line
/// moves right when the number grows a digit. True when it rewrote one.
inline bool modTitleCountsCommon(char* line, int n, int own, int common = MP_NOTE) {
	if (own <= 0 || n <= 0)
		return false;
	char was[16], now[16];
	for (int s = own; s >= 1; s--) {
		const int wl = std::snprintf(was, sizeof(was), "MOD %d/%d", s, own);
		const int nl = std::snprintf(now, sizeof(now), "MOD %d/%d", s, own + common);
		for (int i = 0; i + wl <= n; i++) {
			if (std::memcmp(line + i, was, static_cast<size_t>(wl)) != 0)
				continue;
			const char after = i + wl < n ? line[i + wl] : ' ';
			if (after >= '0' && after <= '9')
				continue;  // "MOD 1/12" is not "MOD 1/1"
			const int grow = nl - wl;
			for (int k = n - 1; k >= i + nl; k--)  // the rest of the line moves right
				line[k] = line[k - grow];
			for (int k = 0; k < nl && i + k < n; k++)
				line[i + k] = now[k];
			return true;
		}
	}
	return false;
}

/// (corrmod) A setting of these pages as a target of the rack's macros, of the XL, of
/// the automation (saved in the patch): kAutoPageBit + page * 64 + follower * 8 + encoder.
constexpr int kAutoPageBit = 0x20000000;
/// Where such a setting is: one of the three pointers, its range, its default.
struct ModPageCell {
	int* i = nullptr;
	float* f = nullptr;
	bool* b = nullptr;
	float lo = 0.f, hi = 1.f, def = 0.f;
	const char* name = "";
	int macro = -1;  // MAC n: the scene keeps it
	float* gain = nullptr;  // Fade: its gain starts again at 1
	float get() const { return i ? static_cast<float>(*i) : f ? *f : b ? (*b ? 1.f : 0.f) : 0.f; }
};
inline bool modPageCell(ModIn& m, int page, int amp, int enc, ModPageCell& c) {
	ModSources& s = m.src;
	auto in = [&](int& x, int count, int def, const char* n) {
		c.i = &x;
		c.hi = static_cast<float>(count - 1);
		c.def = static_cast<float>(def);
		c.name = n;
		return true;
	};
	auto range = [&](int& x, int lo, int hi, int def, const char* n) {
		in(x, 1, def, n);
		c.lo = static_cast<float>(lo);
		c.hi = static_cast<float>(hi);
		return true;
	};
	static constexpr const char* kLfoNames[2][5] = {{"LFO2 Rate", "LFO2 Shape", "LFO2 Sync", "LFO2 Retrig", "LFO2 Fade"},
	                                                {"LFO3 Rate", "LFO3 Shape", "LFO3 Sync", "LFO3 Retrig", "LFO3 Fade"}};
	static constexpr const char* kMacNames[8] = {"MAC 1", "MAC 2", "MAC 3", "MAC 4", "MAC 5", "MAC 6", "MAC 7", "MAC 8"};
	static const SoundStage kStage;
	static const AmpFollow kAmp;
	if (page == MP_LFO2 || page == MP_LFO3) {
		ModLfo& l = page == MP_LFO2 ? s.lfo2 : s.lfo3;
		const char* const* n = kLfoNames[page == MP_LFO3];
		switch (enc) {
			case 0: return in(l.rate, ModLfo::kRates, ModLfo::kRateBar, n[0]);
			case 1: return in(l.shape, ModLfo::kShapes, ModLfo::SH_SINE, n[1]);
			case 2: c.b = &l.sync; c.name = n[2]; return true;
			case 3: c.b = &l.retrig; c.name = n[3]; return true;
			case 4: c.gain = &l.fadeGain; return in(l.fade, ModLfo::kFades, 0, n[4]);
			default: return false;
		}
	}
	if (page == MP_ENV)
		return enc == 0 ? in(s.attack, ModSources::kTimes, ModSources::kAttackDefault, "ENV Attack")
		     : enc == 1 && in(s.decay, ModSources::kTimes, ModSources::kDecayDefault, "ENV Decay");
	if (page == MP_MACRO && enc >= 0 && enc < kMachineMacros) {
		c.f = &s.macro[enc];
		c.name = kMacNames[enc];
		c.macro = enc;
		return true;
	}
	if (page == MP_AMP && amp >= 0 && amp < kAmpFollowers) {
		AmpFollow& f = s.amp[amp];
		switch (enc) {
			case 2: return in(f.attack, AmpFollow::kAttacks, kAmp.attack, "AMP Attack");
			case 3: return in(f.release, AmpFollow::kReleases, kAmp.release, "AMP Release");
			case 4: return range(f.gainDb, AmpFollow::kGainMin, AmpFollow::kGainMax, kAmp.gainDb, "AMP Gain");
			case 5: return in(f.thresh, AmpFollow::kThresholds, kAmp.thresh, "AMP Thresh");
			case 6: return in(f.band, AmpFollow::kBands, kAmp.band, "AMP Band");
			case 7: return in(f.curve, AmpFollow::kCurves, kAmp.curve, "AMP Curve");
			default: return false;
		}
	}
	if (page == MP_PITCH)
		switch (enc) {
			case 0:
				if (!m.penvHas)
					return false;
				c.f = &s.penvSemis;
				c.lo = -48.f;
				c.hi = 48.f;
				c.name = "PITCH Amount";
				return true;
			case 1: return in(s.penvDecay, ModSources::kPenvDecays, ModSources::kPenvDecayDefault, "PITCH Decay");
			case 2: return in(s.penvCurve, kRouteCurves, RC_LIN, "PITCH Curve");
			default: return false;
		}
	if (page == MP_SOUND)
		switch (enc) {
			case 0: return range(m.stage.width, 0, 200, kStage.width, "SOUND Width");
			case 1: return in(m.stage.mono, SoundStage::kMonos, kStage.mono, "SOUND Mono<");
			case 2: return in(m.stage.sTone, SoundStage::kTones, kStage.sTone, "SOUND S Tone");
			case 5: return in(m.stage.mode, SoundStage::kModes, kStage.mode, "SOUND Mode");
			case 6: return range(m.stage.depth, 0, 100, kStage.depth, "SOUND Depth");
			case 7: return in(m.stage.modTone, SoundStage::kModTones, kStage.modTone, "SOUND Tone");
			default: return false;
		}
	if (page == MP_NOTE && m.noteOf) {  // (parnote)
		NoteMod& t = s.note1;
		static const NoteMod kNote;
		switch (enc) {
			case 0: return in(t.attack, NoteMod::kTimes, kNote.attack, "NOTE Attack");
			case 1: return in(t.decay, NoteMod::kTimes, kNote.decay, "NOTE Decay");
			case 2: return in(t.sustain, 101, kNote.sustain, "NOTE Sustain");
			case 3: return in(t.release, NoteMod::kTimes, kNote.release, "NOTE Release");
			case 4: return in(t.rate, ModLfo::kRates, kNote.rate, "NOTE LFO Rate");
			case 5: return in(t.shape, ModLfo::kShapes, kNote.shape, "NOTE LFO Shape");
			case 6: return in(t.fade, NoteMod::kFades, kNote.fade, "NOTE LFO Fade");
			case 7: return in(t.phase, NoteMod::kPhases, kNote.phase, "NOTE LFO Phase");
			default: return false;
		}
	}
	if (page == MP_FOLLOW)
		return enc == 1 ? range(m.followOct, -3, 3, 0, "FOLLOW Oct") : enc == 2 && range(m.followSemi, -12, 12, 0, "FOLLOW Semi");
	return false;
}
inline bool modPageCellOf(ModIn& m, int id, ModPageCell& c) {
	const int x = id - kAutoPageBit;
	return x >= 0 && x < kModPages * 64 && modPageCell(m, x / 64, x / 8 % 8, x % 8, c);
}
inline float modPageRead(ModIn& m, int id) {
	ModPageCell c;
	return modPageCellOf(m, id, c) && c.hi > c.lo ? (c.get() - c.lo) / (c.hi - c.lo) : 0.f;
}
inline void modPageWrite(ModIn& m, int id, float v) {
	ModPageCell c;
	if (!std::isfinite(v) || !modPageCellOf(m, id, c))
		return;
	v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
	const float x = c.lo + (c.hi - c.lo) * v;
	if (c.b)
		*c.b = v >= 0.5f;
	else if (c.i) {
		const int n = static_cast<int>(std::lround(x));
		if (c.gain && n != *c.i)
			*c.gain = 1.f;
		*c.i = n;
	}
	else if (c.f) {
		*c.f = x;
		if (c.macro >= 0)
			m.src.macroSceneStore(c.macro);
	}
}

struct ModPages {
	int shown = -1;  // the page up, -1 = none
	int ownPages = 0;  // (corr2 flux F6) the machine's own MOD sub-pages (Instrument sets it; 0 = "MOD:LFO 2")
	ModLinks* links = nullptr;  // (corr2 flux F5) the machine's links (Instrument sets it), nullptr = none
	int allFirst = 0;           // (corr2 flux F5) the first line MOD:ALL shows
	int routeFirst = 0;         // (lot1512 sounddesign) the first route ROUTES / CURVE show (0, 8, 16, 24)
	int ampShown = 0;           // (lot1512 sounddesign) the follower MOD:AMP shows
	int findFirst = 0;          // (corrmod) FIND: the first setting shown (index of the ModTable)
	int findSource = MSRC_LFO;  // ... and the source its turns give
	static constexpr int kFindShown = 6, kFindScan = 600;
	/// (corrmod) What encoder `enc` turns here, as a target (kAutoPageBit), -1 = none.
	int target(ModIn& m, int enc) const {
		ModPageCell c;
		const int amp = shown == MP_AMP && ampShown >= 0 && ampShown < kAmpFollowers ? ampShown : 0;
		return open() && enc >= 0 && enc < push::kEncoders && modPageCell(m, shown, amp, enc, c) ? kAutoPageBit + shown * 64 + amp * 8 + enc : -1;
	}
	static bool findSame(const ModTarget& a, const ModTarget& b) { return ModTable::sameGroup(a, b); }
	/// FIND: up to six settings from `first` that do something now, of its page and element.
	static int findList(const ModIn& m, const ModTable& t, int first, int* at) {
		int n = 0;
		for (int i = first; t.valid(i) && n < kFindShown && i < first + kFindScan && findSame(t.t[i], t.t[first]); i++)
			if (!m.targetIdle(t, i))
				at[n++] = i;
		return n;
	}
	/// FIND: `dir` pages on (over the settings that do nothing now); `tab` = to the next tab.
	void findStep(const ModIn& m, const ModTable& t, int dir, bool tab) {
		if (!t.valid(findFirst))
			findFirst = 0;
		if (t.count <= 0)
			return;
		int at[kFindShown];
		const int n = findList(m, t, findFirst, at);
		const int tabNow = t.t[findFirst].tab;
		int i = dir > 0 ? (n ? at[n - 1] + 1 : findFirst + 1) : findFirst - 1, scan = 0;
		while (t.valid(i) && ((tab && t.t[i].tab == tabNow) || m.targetIdle(t, i)))
			if (i += dir, ++scan > kModTargetsMax || (!tab && scan > kFindScan))
				break;
		if (!t.valid(i))
			return;  // the ends
		if (dir < 0) {  // back: the first of its six, or of its tab
			const int last = i;
			for (int k = 1; t.valid(i - 1) && findSame(t.t[i - 1], t.t[last]) && k < kFindScan;) {
				i--;
				if (!m.targetIdle(t, i) && ++k == kFindShown && !tab)
					break;
			}
		}
		findFirst = i;
	}
	void drawFind(Canvas& c, const ModIn& m) const {
		const ModTable* t = m.seenTable;
		c.setBlock(0, 2, "Shift=next kind");
		c.setBlock(0, 3, "Delete+turn=off");
		c.setColumn(1, 0, "Page");
		c.setColumn(1, 1, "Source");
		char buf[32];
		sourceName(findSource, buf, sizeof(buf));
		c.setColumn(2, 1, buf);
		if (!t || t->count <= 0) {
			c.setColumn(2, 0, "none");
			return;
		}
		const int first = t->valid(findFirst) ? findFirst : 0;
		const ModTarget& f = t->t[first];
		char tab[16] = "";
		if (t->tabs)
			t->tabs->tabName(f.tab, tab, sizeof(tab));
		std::snprintf(buf, sizeof(buf), "%.*s%s%.3s", f.prefix[0] ? 5 : 8, tab, f.prefix[0] ? " " : "", f.prefix);
		c.setColumn(2, 0, buf);
		int at[kFindShown];
		const int n = findList(m, *t, first, at);
		for (int k = 0; k < n; k++) {
			c.setColumn(1, 2 + k, t->t[at[k]].name);
			const int r = m.routeOf(at[k], findSource);
			if (r >= 0 && m.routeActive(r))
				percent(m.a.route[r].amount, buf, sizeof(buf));
			else {
				bool other = false;
				for (int q = 0; q < kModRoutes && !other; q++)
					other = m.routeActive(q) && m.a.route[q].target == at[k];
				std::snprintf(buf, sizeof(buf), "%s", other ? "other" : "--");
			}
			c.setColumn(2, 2 + k, buf);
		}
	}
	bool turnFind(ModIn& m, int enc, int delta, bool fine, bool del, char* said, size_t n) {
		const ModTable* t = m.seenTable;
		const int d = delta > 0 ? 1 : -1;
		if (n)
			said[0] = 0;
		if (enc == 1) {
			findSource = families::turn(kRouteGroupTable.list(), findSource, d, fine, [&](int k) { return (m.slowLayers || !slowSource(k)) && (m.noteOf || !noteSource(k)); });
			std::snprintf(said, n, "FIND %s: %s", kRouteGroupTable.list().name(findSource), kModSourceNamesEvery[findSource]);
			return false;
		}
		if (!t || t->count <= 0)
			return false;
		if (enc == 0) {
			findStep(m, *t, d, fine);
			return false;
		}
		int at[kFindShown];
		const int cnt = findList(m, *t, t->valid(findFirst) ? findFirst : 0, at);
		if (enc - 2 >= cnt)
			return false;
		const int i = at[enc - 2], r = m.routeOf(i, findSource);
		const float was = r >= 0 ? m.a.route[r].amount : 0.f;
		char w[32], v[16];
		t->label(i, w, sizeof(w));
		sourceName(findSource, v, sizeof(v));
		if (r < 0 && !del && !m.sourceFits(*t, i, findSource)) {  // (parnote)
			std::snprintf(said, n, "%.16s: not per note", w);
			return false;
		}
		if (!m.setRoute(i, findSource, del ? 0.f : was + 0.01f * static_cast<float>(delta))) {
			std::snprintf(said, n, "MOD: %d ROUTES FULL", kModRoutes);
			return false;
		}
		const float a = m.routeAmount(i, findSource);
		if (a == 0.f)
			std::snprintf(said, n, "%.16s < %s off", w, v);
		else
			std::snprintf(said, n, "%.16s < %s %+d%%", w, v, static_cast<int>(std::lround(a * 100.f)));
		return true;
	}
	/// (lot1512) The last route in use + 1 (ROUTES / CURVE scroll only past 8).
	static int routesUsed(const ModIn& m) {
		int n = 0;
		for (int r = 0; r < kModRoutes; r++)
			if (m.routeActive(r))
				n = r + 1;
		return n;
	}
	/// (lot1512) Device on ROUTES / CURVE: the next eight routes when some are in use there.
	bool scrollRoutes(const ModIn& m) {
		if (shown != MP_ROUTES && shown != MP_CURVE)
			return false;
		if (routeFirst + push::kEncoders < routesUsed(m)) {
			routeFirst += push::kEncoders;
			return true;
		}
		routeFirst = 0;
		return false;
	}
	/// (lot1512) How many routes moved by macro `n`.
	static int macroRoutes(const ModIn& m, int n) {
		int c = 0;
		for (int r = 0; r < kModRoutes; r++)
			if (m.routeActive(r) && m.a.route[r].source == MSRC_MAC1 + n)
				c++;
		return c;
	}
	/// (corr2 flux F5) Device on MOD:ALL: the next eight lines (true), else back to the first.
	bool scrollAll(const ModIn& m) {
		if (shown != MP_ALL)
			return false;
		ModAllRow rows[kModAllMax];
		const int n = modAllRows(m, m.seenTable, links, rows, kModAllMax);
		if (allFirst + push::kEncoders < n) {
			allFirst += push::kEncoders;
			return true;
		}
		allFirst = 0;
		return false;
	}

	bool open() const { return shown >= 0 && shown < kModPages; }
	void close() { shown = -1; }
	void show(int p) { shown = p >= 0 && p < kModPages ? p : -1; }

	static void percent(float v, char* out, size_t size) { std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(v * 100.f))); }
	/// The name of a source, shortened to a column.
	static void sourceName(int s, char* out, size_t size) {
		std::snprintf(out, size, "%s", s >= 0 && s < kModSourcesEvery ? kModSourceNamesEvery[s] : "--");
	}

	/// (corr flux F16) "VEL = TRACK 1", "VEL = ACCENT", "" (the machine says nothing).
	static void velLine(const ModSources& s, char* out, size_t size) {
		if (s.velChoices > 0)
			std::snprintf(out, size, "VEL = TRACK %d", (s.velFrom < 0 ? 0 : (s.velFrom >= s.velChoices ? s.velChoices - 1 : s.velFrom)) + 1);
		else if (s.velText)
			std::snprintf(out, size, "VEL = %s", s.velText);
		else if (size)
			out[0] = 0;
	}
	/// Lines 1-3 (0-2) of the page up: the header, the names, the values.
	void draw(Canvas& c, const ModIn& m, const char* machine) const {
		if (!open())
			return;
		for (int l = 0; l < 3; l++)
			c.setLine(l, "");
		char where[24];
		if (ownPages > 0)  // (corr2 flux F6, G26) "MOD 5/9 LFO 2": counted after the machine's own
			std::snprintf(where, sizeof(where), "MOD %d/%d %s", ownPages + shown + 1, ownPages + modPagesOf(&m), kModPageNames[shown]);
		else
			std::snprintf(where, sizeof(where), "MOD:%s", kModPageNames[shown]);
		header(c, machine, "", where);
		// (lot1512 sounddesign) on MACRO / AMP / PITCH the pads of rows 6-7, and PRESS on rows 1-5
		c.setBlock(0, 2, shown >= MP_MACRO && shown <= MP_PITCH ? "MOD+rows1-5=PRESS" : kModPagesHint);
		char buf[24];
		const ModSources& s = m.src;
		if (shown == MP_LFO2 || shown == MP_LFO3) {
			const ModLfo& lfo = shown == MP_LFO2 ? s.lfo2 : s.lfo3;
			for (int k = 0; k < ModLfo::kKnobs; k++) {
				c.setColumn(1, k, kModLfoLabels[k]);  // (corr2 flux F6)
				lfo.knobText(k, buf, sizeof(buf));
				c.setColumn(2, k, buf);
			}
			c.setColumn(1, 3, "Retrig");  // (corr flux F17)
			c.setColumn(2, 3, lfo.retrig ? "ON" : "OFF");
			c.setColumn(1, 4, "Fade");
			c.setColumn(2, 4, ModLfo::kFadeNames[lfo.fade < 0 || lfo.fade >= ModLfo::kFades ? 0 : lfo.fade]);
			c.setColumn(1, 7, "Now");
			percent(m.sourceNow(shown == MP_LFO2 ? MSRC_LFO2 : MSRC_LFO3), buf, sizeof(buf));
			c.setColumn(2, 7, buf);
		}
		else if (shown == MP_ENV) {
			velLine(s, buf, sizeof(buf));  // (corr flux F16) what VEL (and ENV, RND N) follows
			if (buf[0])
				c.setBlock(0, 3, buf);
			c.setColumn(1, 0, "Attack");
			c.setColumn(2, 0, ModSources::kTimeNames[0][s.attack]);
			c.setColumn(1, 1, "Decay");
			c.setColumn(2, 1, ModSources::kTimeNames[1][s.decay]);
			c.setColumn(1, 2, "Pad5 RND");
			c.setColumn(2, 2, s.rndStepPad ? "STEP" : "NOTE");
			c.setColumn(1, 3, "Pad6 LNK");
			sourceName(s.linkSource(), buf, sizeof(buf));
			c.setColumn(2, 3, buf);
			const int now[4] = {MSRC_ENV, MSRC_VEL, MSRC_RNDNOTE, MSRC_RNDSTEP};
			const char* names[4] = {"ENV", "VEL", "RND N", "RND S"};
			for (int k = 0; k < 4; k++) {
				c.setColumn(1, 4 + k, names[k]);
				percent(m.sourceNow(now[k]), buf, sizeof(buf));
				c.setColumn(2, 4 + k, buf);
			}
		}
		else if (shown == MP_ALL) {  // (corr2 flux F5) every route and link
			ModAllRow rows[kModAllMax];
			const int n = modAllRows(m, m.seenTable, links, rows, kModAllMax);
			const int first = allFirst < n ? allFirst : 0;
			char t[24];
			modAllTitle(t, sizeof(t), n, first);
			c.setBlock(0, 2, t);
			c.setBlock(0, 3, "Delete+turn=off");
			modAllColumns(c, rows, n, first);
		}
		else if (shown == MP_CURVE) {  // (corr flux F17) the curve of each route
			c.setBlock(0, 2, "Shift=amount");  // (familles)
			const ModTable* t = m.seenTable;
			const int r0 = routeFirst + push::kEncoders <= kModRoutes ? routeFirst : 0;  // (lot1512) the view
			for (int k = 0; k < push::kEncoders; k++) {
				const int r = r0 + k;
				const ModRoute& ro = m.a.route[r];
				bool on = m.routeActive(r) && t && t->valid(ro.target);
				if (on) {
					t->label(ro.target, buf, sizeof(buf));
					buf[push::kDisplayColumnWidth] = 0;
				}
				else
					std::snprintf(buf, sizeof(buf), "R%d", r + 1);
				c.setColumn(1, k, buf);
				c.setColumn(2, k, on ? kRouteCurveNames[ro.curve < kRouteCurves ? ro.curve : 0] : "--");
			}
		}
		else if (shown == MP_MACRO)  // (lot1512 sounddesign)
			drawMacro(c, m);
		else if (shown == MP_AMP)
			drawAmp(c, m);
		else if (shown == MP_PITCH)
			drawPitch(c, m);
		else if (shown == MP_SOUND)
			drawSound(c, m);
		else if (shown == MP_FOLLOW)
			drawFollow(c, m);
		else if (shown == MP_FIND)
			drawFind(c, m);
		else if (shown == MP_NOTE)
			drawNote(c, m);
		else {
			c.setBlock(0, 2, "Shift=next kind");  // (familles)
			c.setBlock(0, 3, "Delete+turn=off");
			const ModTable* t = m.seenTable;
			const int r0 = routeFirst + push::kEncoders <= kModRoutes ? routeFirst : 0;  // (lot1512) the view
			for (int k = 0; k < push::kEncoders; k++) {
				const int r = r0 + k;
				const ModRoute& ro = m.a.route[r];
				bool on = m.routeActive(r) && t && t->valid(ro.target);
				if (on) {
					char lb[24];
					t->label(ro.target, lb, sizeof(lb));
					// a '-' before a setting that does nothing now (ModIn::targetIdle)
					std::snprintf(buf, sizeof(buf), "%s%s", m.targetIdle(*t, ro.target) || !m.sourceFits(*t, ro.target, ro.source) ? "-" : "", lb);
					buf[push::kDisplayColumnWidth] = 0;
				}
				else
					std::snprintf(buf, sizeof(buf), "R%d", r + 1);
				c.setColumn(1, k, buf);
				if (on)
					sourceName(ro.source, buf, sizeof(buf));
				else
					std::snprintf(buf, sizeof(buf), "--");
				buf[push::kDisplayColumnWidth] = 0;
				c.setColumn(2, k, buf);
			}
		}
	}

	/// Encoder `enc` turned by `delta` (Shift: `fine`, Delete held: `del`).
	/// True when something moved; `said` = the two-second message.
	bool turn(ModIn& m, int enc, int delta, bool fine, bool del, char* said, size_t n) {
		if (!open() || delta == 0 || enc < 0 || enc >= push::kEncoders) {
			if (n)
				said[0] = 0;
			return false;
		}
		ModSources& s = m.src;
		char v[24];
		int d = delta > 0 ? 1 : -1;
		auto step = [d](int x, int count) { return x + d < 0 ? 0 : (x + d >= count ? count - 1 : x + d); };
		if (shown == MP_LFO2 || shown == MP_LFO3) {
			ModLfo& lfo = shown == MP_LFO2 ? s.lfo2 : s.lfo3;
			if (enc == 3) {  // (corr flux F17) RETRIG: a note starts the cycle again
				lfo.retrig = d > 0;
				std::snprintf(said, n, "%s Retrig: %s", kModPageNames[shown], lfo.retrig ? "ON (each note)" : "OFF");
				return true;
			}
			if (enc == 4) {  // (corr flux F17) FADE: rises over N bars after a note
				lfo.fade = step(lfo.fade, ModLfo::kFades);
				lfo.fadeGain = 1.f;
				std::snprintf(said, n, "%s Fade: %s", kModPageNames[shown], ModLfo::kFadeNames[lfo.fade]);
				return true;
			}
			if (enc >= ModLfo::kKnobs) {
				std::snprintf(said, n, "%s: Rate, Shape, Sync, Retrig, Fade", kModPageNames[shown]);
				return false;
			}
			lfo.turn(enc, delta);
			lfo.knobText(enc, v, sizeof(v));
			std::snprintf(said, n, "%s %s: %s", kModPageNames[shown], ModLfo::knobLabel(enc), v);
			return true;
		}
		if (shown == MP_ENV) {
			switch (enc) {
				case 0: s.attack = step(s.attack, ModSources::kTimes); std::snprintf(said, n, "ENV Attack: %s", ModSources::kTimeNames[0][s.attack]); return true;
				case 1: s.decay = step(s.decay, ModSources::kTimes); std::snprintf(said, n, "ENV Decay: %s", ModSources::kTimeNames[1][s.decay]); return true;
				case 2:
					s.rndStepPad = d > 0;
					std::snprintf(said, n, "MOD + pad 5 = %s", s.rndStepPad ? "RND STEP (a value a 1/16)" : "RND NOTE (a value a note)");
					return true;
				case 3:
					// (familles) by families, from MACRO 1 on; Shift = the next one
					s.link = families::turn(kRouteGroupTable.list(), s.linkSource(), d, fine, [](int k) { return k >= MSRC_MACRO1 && k < kModSourcesWhole; }) - MSRC_MACRO1;
					sourceName(s.linkSource(), v, sizeof(v));
					std::snprintf(said, n, "MOD + pad 6 = %s: %s", kRouteGroupTable.list().name(s.linkSource()), v);
					return true;
				case 5:
					if (s.velChoices > 0) {  // (corr flux F16) FORET: the track VEL follows
						s.velFrom = step(s.velFrom, s.velChoices);
						velLine(s, v, sizeof(v));
						std::snprintf(said, n, "%s (ENV too)", v);
						return true;
					}
					velLine(s, v, sizeof(v));
					std::snprintf(said, n, "%s", v[0] ? v : "ENV, VEL, RND: what they give now");
					return false;
				default: std::snprintf(said, n, "ENV, VEL, RND: what they give now"); return false;
			}
		}
		if (shown == MP_ALL) {  // (corr2 flux F5) a turn says the line, Delete + turn removes it
			ModAllRow rows[kModAllMax];
			const int cnt = modAllRows(m, m.seenTable, links, rows, kModAllMax);
			const int i = (allFirst < cnt ? allFirst : 0) + enc;
			if (i >= cnt) {
				std::snprintf(said, n, "%s", cnt ? "" : "No route, no link");
				return false;
			}
			const ModAllRow& w = rows[i];
			if (del) {
				bool gone = false;
				if (w.kind == MA_ROUTE && m.routeActive(w.index)) {
					m.a.route[w.index] = ModRoute();
					gone = true;
				}
				else if (w.kind == MA_LINK && links)
					gone = links->remove(w.index);
				std::snprintf(said, n, "%s %s < %s off", w.kind == MA_ROUTE ? "Route" : "Link", w.dst, w.src);
				return gone;
			}
			std::snprintf(said, n, "%s %s < %s %+d%%", w.kind == MA_ROUTE ? "Route" : "Link", w.dst, w.src, static_cast<int>(std::lround(w.amount * 100.f)));
			return false;
		}
		if (shown == MP_MACRO)  // (lot1512 sounddesign)
			return turnMacro(m, enc, delta, fine, del, said, n);
		if (shown == MP_AMP)
			return turnAmp(m, enc, delta, said, n);
		if (shown == MP_PITCH)
			return turnPitch(m, enc, delta, fine, said, n);
		if (shown == MP_SOUND)
			return turnSound(m, enc, delta, said, n);
		if (shown == MP_FOLLOW)
			return turnFollow(m, enc, delta, said, n);
		if (shown == MP_FIND)
			return turnFind(m, enc, delta, fine, del, said, n);
		if (shown == MP_NOTE)
			return turnNote(m, enc, delta, said, n);
		const int ri = (routeFirst + push::kEncoders <= kModRoutes ? routeFirst : 0) + enc;  // (lot1512) the view
		if (shown == MP_CURVE) {  // (corr flux F17)
			ModRoute& r = m.a.route[ri];
			if (!m.routeActive(ri)) {
				std::snprintf(said, n, "R%d free: no curve", ri + 1);
				return false;
			}
			if (fine) {  // (familles) Shift: the amount of the route (it was on ROUTES, where Shift = the next family)
				float a = r.amount + static_cast<float>(delta) * 0.01f;
				a = a < -1.f ? -1.f : (a > 1.f ? 1.f : a);
				if (std::fabs(a) < 1e-4f)
					a = r.amount > 0.f ? 0.01f : -0.01f;  // 0 would free it: Delete + turn on ROUTES does that
				r.amount = a;
				char w[32] = "", at[8];
				if (m.seenTable)
					m.seenTable->label(r.target, w, sizeof(w));
				ModIn::amountText(r.amount, at, sizeof(at));
				std::snprintf(said, n, "R%d %s amount: %s", ri + 1, w, at);
				return true;
			}
			r.curve = static_cast<uint8_t>(step(r.curve, kRouteCurves));
			std::snprintf(said, n, "R%d curve: %s", ri + 1, kRouteCurveNames[r.curve]);
			return true;
		}
		// ROUTES
		ModRoute& r = m.a.route[ri];
		if (!m.routeActive(ri)) {
			std::snprintf(said, n, "R%d free: MOD held + turn a control makes a route", ri + 1);
			return false;
		}
		if (del) {
			r = ModRoute();
			std::snprintf(said, n, "R%d removed", ri + 1);
			return true;
		}
		// (familles) the sources by families, Shift = the next one; one route a source on a
		// setting (ModIn::routeOf): the walk skips a source it already has ((parnote) and one per note where the setting has none).
		const int src = families::turn(kRouteGroupTable.list(), r.source, d, fine, [&](int k) { return (m.slowLayers || !slowSource(k)) && m.routeOf(r.target, k) < 0 && (!noteSource(k) || (m.seenTable && m.sourceFits(*m.seenTable, r.target, k))); });
		if (src == r.source)
			return false;
		r.source = static_cast<uint8_t>(src);
		char w[32] = "", a[8];
		if (m.seenTable)
			m.seenTable->label(r.target, w, sizeof(w));
		sourceName(r.source, v, sizeof(v));
		ModIn::amountText(r.amount, a, sizeof(a));
		std::snprintf(said, n, "R%d %s < %s: %s %s   Shift = next kind", ri + 1, w, kRouteGroupTable.list().name(r.source), v, a);
		return true;
	}

	// --- (parnote) NOTE ---------------------------------------------------------------------------
	static void noteText(const NoteMod& t, int e, char* out, size_t size) {
		switch (e) {
			case 0: std::snprintf(out, size, "%s", ModSources::kTimeNames[0][t.attack]); break;
			case 1: std::snprintf(out, size, "%s", ModSources::kTimeNames[1][t.decay]); break;
			case 2: std::snprintf(out, size, "%d%%", t.sustain); break;
			case 3: std::snprintf(out, size, "%s", ModSources::kTimeNames[1][t.release]); break;
			case 4: std::snprintf(out, size, "%s", ModLfo::kRateNames[t.rate]); break;
			case 5: std::snprintf(out, size, "%s", ModLfo::kShapeNames[t.shape]); break;
			case 6: std::snprintf(out, size, "%s", NoteMod::kFadeNames[t.fade]); break;
			default: std::snprintf(out, size, "%s", NoteMod::kPhaseNames[t.phase]); break;
		}
	}
	static constexpr const char* kNoteLabels[8] = {"Attack", "Decay", "Sustain", "Release", "LFORate", "LFOShap", "LFOFade", "LFOPhas"};
	void drawNote(Canvas& c, const ModIn& m) const {
		char buf[24];
		c.setBlock(0, 2, "each note its own");
		c.setBlock(0, 3, "MOD+row5 pad 1-6");
		for (int e = 0; e < 8; e++) {
			c.setColumn(1, e, kNoteLabels[e]);
			noteText(m.src.note1, e, buf, sizeof(buf));
			c.setColumn(2, e, buf);
		}
	}
	bool turnNote(ModIn& m, int enc, int delta, char* said, size_t n) {
		ModPageCell c;
		if (!modPageCell(m, MP_NOTE, 0, enc, c) || !c.i)
			return false;
		const int hi = static_cast<int>(c.hi), v = *c.i + (enc == 2 ? delta : (delta > 0 ? 1 : -1));
		*c.i = v < 0 ? 0 : (v > hi ? hi : v);
		char t[24];
		noteText(m.src.note1, enc, t, sizeof(t));
		std::snprintf(said, n, "%s: %s", c.name, t);
		return true;
	}
	// --- (lot1512 sounddesign) MACRO, AMP, PITCH, SOUND ---------------------------------------
	void drawMacro(Canvas& c, const ModIn& m) const {
		char buf[24];
		const ModSources& s = m.src;
		for (int k = 0; k < kMachineMacros; k++) {
			const int nr = macroRoutes(m, k);
			std::snprintf(buf, sizeof(buf), "MAC %d%s", k + 1, nr ? "*" : "");
			c.setColumn(1, k, buf);
			const int st = m.macroLockStep;
			if (st >= 0)  // (lot1512, suite) a step held: its locks ("--" = none)
				std::snprintf(buf, sizeof(buf), s.macroStepLocked(st, k) ? "L%d%%" : "--", static_cast<int>(std::lround(s.macroStepVal[st < ModSources::kMacroSteps ? st : 0][k] * 100.f)));
			else
				std::snprintf(buf, sizeof(buf), "%d%%%s", static_cast<int>(std::lround(s.macro[k] * 100.f)), s.macroSrc[k] >= 0 && s.macroAmt[k] != 0.f ? "~" : "");
			c.setColumn(2, k, buf);
		}
		if (m.macroLockStep >= 0) {
			std::snprintf(buf, sizeof(buf), "STEP %d LOCKS", m.macroLockStep + 1);
			c.setBlock(0, 3, buf);
		}
		else
			c.setBlock(0, 3, "MOD+row6 pad=add");
	}
	bool turnMacro(ModIn& m, int enc, int delta, bool fine, bool del, char* said, size_t n) {
		ModSources& s = m.src;
		if (enc < 0 || enc >= kMachineMacros)
			return false;
		char v[24];
		if (m.gesture() && m.gestureSource() != MSRC_LFO && m.gestureSource() != MSRC_PRESS) {  // MOD + a source pad + this encoder
			const int src = m.gestureSource();
			if (!ModSources::macroSourceOk(src)) {
				std::snprintf(said, n, "MAC %d: a macro moves no macro", enc + 1);
				return false;
			}
			if (del) {
				s.macroSrc[enc] = -1;
				s.macroAmt[enc] = 0.f;
				std::snprintf(said, n, "MAC %d: source off", enc + 1);
				return true;
			}
			if (s.macroSrc[enc] != src) {
				s.macroSrc[enc] = static_cast<int8_t>(src);
				s.macroAmt[enc] = 0.f;
			}
			float a = s.macroAmt[enc] + static_cast<float>(delta) * (fine ? 0.002f : 0.01f);
			s.macroAmt[enc] = a < -1.f ? -1.f : (a > 1.f ? 1.f : a);
			if (std::fabs(s.macroAmt[enc]) < 1e-4f) {
				s.macroAmt[enc] = 0.f;
				s.macroSrc[enc] = -1;
			}
			sourceName(src, v, sizeof(v));
			std::snprintf(said, n, "MAC %d < %s %+d%%", enc + 1, v, static_cast<int>(std::lround(s.macroAmt[enc] * 100.f)));
			return true;
		}
		const int st = m.macroLockStep;
		if (st >= 0 && st < ModSources::kMacroSteps) {  // (lot1512, suite) a step held + this encoder: its lock
			if (del) {
				s.macroStepLock(st, enc, -1.f);
				std::snprintf(said, n, "MAC %d: step %d lock off", enc + 1, st + 1);
				return true;
			}
			const float from = s.macroStepLocked(st, enc) ? s.macroStepVal[st][enc] : s.macro[enc];
			float x = from + static_cast<float>(delta) * (fine ? 0.002f : 0.01f);
			x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
			s.macroStepLock(st, enc, x);
			std::snprintf(said, n, "MAC %d step %d: %d%%", enc + 1, st + 1, static_cast<int>(std::lround(x * 100.f)));
			return true;
		}
		if (del) {  // emptied: its controls and its source
			int gone = 0;
			for (int r = 0; r < kModRoutes; r++)
				if (m.routeActive(r) && m.a.route[r].source == MSRC_MAC1 + enc) {
					m.a.route[r] = ModRoute();
					gone++;
				}
			s.macroSrc[enc] = -1;
			s.macroAmt[enc] = 0.f;
			for (uint8_t& b : s.macroSceneSet)  // (lot1512, suite) its scene values and step locks too
				b &= static_cast<uint8_t>(~(1u << enc));
			for (uint8_t& b : s.macroStepSet)
				b &= static_cast<uint8_t>(~(1u << enc));
			std::snprintf(said, n, "MAC %d emptied (%d)", enc + 1, gone);
			return true;
		}
		float x = s.macro[enc] + static_cast<float>(delta) * (fine ? 0.002f : 0.01f);
		s.macro[enc] = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		s.macroSceneStore(enc);  // (lot1512, suite) kept with the scene that plays (recalled when it starts again)
		const int nr = macroRoutes(m, enc);
		if (nr)
			std::snprintf(said, n, "MAC %d: %d%% (%d set.)", enc + 1, static_cast<int>(std::lround(s.macro[enc] * 100.f)), nr);
		else
			std::snprintf(said, n, "MAC %d empty: MOD+pad", enc + 1);
		return true;
	}
	/// (lot1512 sounddesign, suite) Column `e` of AMP (Push Core's RETURNS 3/3 shows the same).
	void ampColumn(const ModIn& m, int e, char* name, size_t ns, char* value, size_t vs) const {
		const int k = ampShown < 0 || ampShown >= kAmpFollowers ? 0 : ampShown;
		const AmpFollow& f = m.src.amp[k];
		static const char* const kNames[8] = {"Foll", "From", "Attack", "Release", "Gain", "Thresh", "Band", "Curve"};
		std::snprintf(name, ns, "%s", e >= 0 && e < 8 ? kNames[e] : "");
		switch (e) {
			case 0: std::snprintf(value, vs, "AMP %d", k + 1); break;
			case 1: m.src.ampFromName(f.from, value, vs); break;
			case 2: std::snprintf(value, vs, "%s", AmpFollow::kAttackNames[f.attack]); break;
			case 3: std::snprintf(value, vs, "%s", AmpFollow::kReleaseNames[f.release]); break;
			case 4: std::snprintf(value, vs, "%+ddB", f.gainDb); break;
			case 5: std::snprintf(value, vs, "%s", AmpFollow::kThreshNames[f.thresh]); break;
			case 6: std::snprintf(value, vs, "%s", AmpFollow::kBandNames[f.band]); break;
			case 7: std::snprintf(value, vs, "%s", AmpFollow::kCurveNames[f.curve]); break;
			default: std::snprintf(value, vs, "%s", ""); break;
		}
	}
	void drawAmp(Canvas& c, const ModIn& m) const {
		char buf[24], nm[16];
		const int k = ampShown < 0 || ampShown >= kAmpFollowers ? 0 : ampShown;
		for (int e = 0; e < 8; e++) {
			ampColumn(m, e, nm, sizeof(nm), buf, sizeof(buf));
			c.setColumn(1, e, nm);
			c.setColumn(2, e, buf);
		}
		std::snprintf(buf, sizeof(buf), "AMP %d now %d%%", k + 1, static_cast<int>(std::lround(m.sourceNow(MSRC_AMP1 + k) * 100.f)));
		c.setBlock(0, 3, buf);
	}
	bool turnAmp(ModIn& m, int enc, int delta, char* said, size_t n) {
		const int d = delta > 0 ? 1 : -1;
		auto step = [d](int x, int count) { return x + d < 0 ? 0 : (x + d >= count ? count - 1 : x + d); };
		if (enc == 0) {
			ampShown = step(ampShown, kAmpFollowers);
			std::snprintf(said, n, "AMP %d: MOD+row7 pad %d", ampShown + 1, ampShown + 1);
			return false;
		}
		AmpFollow& f = m.src.amp[ampShown < 0 || ampShown >= kAmpFollowers ? 0 : ampShown];
		char v[24];
		switch (enc) {
			case 1:
				f.from = m.src.ampFromStep(f.from, d);
				f.reset();
				m.src.ampFromName(f.from, v, sizeof(v));
				std::snprintf(said, n, "AMP %d From: %s", ampShown + 1, v);
				return true;
			case 2: f.attack = step(f.attack, AmpFollow::kAttacks); std::snprintf(said, n, "AMP Attack: %s", AmpFollow::kAttackNames[f.attack]); return true;
			case 3: f.release = step(f.release, AmpFollow::kReleases); std::snprintf(said, n, "AMP Release: %s", AmpFollow::kReleaseNames[f.release]); return true;
			case 4: {
				int g = f.gainDb + d;
				f.gainDb = g < AmpFollow::kGainMin ? AmpFollow::kGainMin : (g > AmpFollow::kGainMax ? AmpFollow::kGainMax : g);
				std::snprintf(said, n, "AMP Gain: %+ddB", f.gainDb);
				return true;
			}
			case 5: f.thresh = step(f.thresh, AmpFollow::kThresholds); std::snprintf(said, n, "AMP Thresh: %s", AmpFollow::kThreshNames[f.thresh]); return true;
			case 6: f.band = step(f.band, AmpFollow::kBands); std::snprintf(said, n, "AMP Band: %s", AmpFollow::kBandNames[f.band]); return true;
			case 7: f.curve = step(f.curve, AmpFollow::kCurves); std::snprintf(said, n, "AMP Curve: %s", AmpFollow::kCurveNames[f.curve]); return true;
			default: return false;
		}
	}
	void drawPitch(Canvas& c, const ModIn& m) const {
		char buf[24];
		c.setColumn(1, 0, "Amount");
		if (m.penvHas)
			std::snprintf(buf, sizeof(buf), "%+.1fst", m.src.penvSemis);
		else
			std::snprintf(buf, sizeof(buf), "none");
		c.setColumn(2, 0, buf);
		c.setColumn(1, 1, "Decay");
		c.setColumn(2, 1, ModSources::kPenvDecayNames[m.src.penvDecay]);
		c.setColumn(1, 2, "Curve");
		c.setColumn(2, 2, kRouteCurveNames[m.src.penvCurve < kRouteCurves ? m.src.penvCurve : 0]);
		c.setColumn(1, 7, "Now");
		percent(m.sourceNow(MSRC_PENV), buf, sizeof(buf));
		c.setColumn(2, 7, buf);
		c.setBlock(0, 3, m.penvHas ? "on its notes" : "MOD+row7 pad 5");
	}
	bool turnPitch(ModIn& m, int enc, int delta, bool fine, char* said, size_t n) {
		const int d = delta > 0 ? 1 : -1;
		auto step = [d](int x, int count) { return x + d < 0 ? 0 : (x + d >= count ? count - 1 : x + d); };
		switch (enc) {
			case 0: {
				if (!m.penvHas) {
					std::snprintf(said, n, "PITCH: MOD+row7 pad 5+turn");
					return false;
				}
				float st = m.src.penvSemis + static_cast<float>(delta) * (fine ? 0.1f : 1.f);
				st = st < -48.f ? -48.f : (st > 48.f ? 48.f : st);
				if (std::fabs(st) < 0.05f)
					st = 0.f;
				m.src.penvSemis = st;
				std::snprintf(said, n, "PITCH Amount: %+.1f st", st);
				return true;
			}
			case 1:
				m.src.penvDecay = step(m.src.penvDecay, ModSources::kPenvDecays);
				std::snprintf(said, n, "PITCH Decay: %s", ModSources::kPenvDecayNames[m.src.penvDecay]);
				return true;
			case 2:
				m.src.penvCurve = step(m.src.penvCurve, kRouteCurves);
				std::snprintf(said, n, "PITCH Curve: %s", kRouteCurveNames[m.src.penvCurve]);
				return true;
			default: std::snprintf(said, n, "PITCH: Amount, Decay, Curve"); return false;
		}
	}
	void drawSound(Canvas& c, const ModIn& m) const {
		char buf[24];
		const SoundStage& st = m.stage;
		c.setColumn(1, 0, "Width");
		std::snprintf(buf, sizeof(buf), "%d%%", st.width);
		c.setColumn(2, 0, buf);
		c.setColumn(1, 1, "Mono<");
		c.setColumn(2, 1, SoundStage::kMonoNames[st.mono]);
		c.setColumn(1, 2, "S Tone");
		c.setColumn(2, 2, SoundStage::kToneNames[st.sTone]);
		c.setColumn(1, 3, "");
		c.setColumn(2, 3, "");
		c.setColumn(1, 4, "From");
		m.src.ampFromName(st.from, buf, sizeof(buf));
		c.setColumn(2, 4, buf);
		c.setColumn(1, 5, "Mode");
		c.setColumn(2, 5, SoundStage::kModeNames[st.mode]);
		c.setColumn(1, 6, "Depth");
		std::snprintf(buf, sizeof(buf), "%d%%", st.depth);
		c.setColumn(2, 6, buf);
		c.setColumn(1, 7, st.mode == SoundStage::MD_FILT ? "Cutoff" : "Tone");
		c.setColumn(2, 7, SoundStage::kModToneNames[st.modTone]);
		c.setBlock(0, 3, st.modOn() ? "AUDIO MOD on x2" : "");
	}
	bool turnSound(ModIn& m, int enc, int delta, char* said, size_t n) {
		SoundStage& st = m.stage;
		const int d = delta > 0 ? 1 : -1;
		auto step = [d](int x, int count) { return x + d < 0 ? 0 : (x + d >= count ? count - 1 : x + d); };
		char v[24];
		switch (enc) {
			case 0: {
				int w = st.width + 5 * d;
				st.width = w < 0 ? 0 : (w > 200 ? 200 : w);
				std::snprintf(said, n, "SOUND Width: %d%%", st.width);
				return true;
			}
			case 1: st.mono = step(st.mono, SoundStage::kMonos); std::snprintf(said, n, "SOUND Mono under: %s", SoundStage::kMonoNames[st.mono]); return true;
			case 2: st.sTone = step(st.sTone, SoundStage::kTones); std::snprintf(said, n, "SOUND Side tone: %s", SoundStage::kToneNames[st.sTone]); return true;
			case 4:
				st.from = st.fromStep(st.from, d);
				m.src.ampFromName(st.from, v, sizeof(v));
				std::snprintf(said, n, "SOUND From: %s", v);
				return true;
			case 5: st.mode = step(st.mode, SoundStage::kModes); std::snprintf(said, n, "SOUND Mode: %s", SoundStage::kModeNames[st.mode]); return true;
			case 6: {
				int x = st.depth + d;
				st.depth = x < 0 ? 0 : (x > 100 ? 100 : x);
				std::snprintf(said, n, "SOUND Depth: %d%%", st.depth);
				return true;
			}
			case 7: st.modTone = step(st.modTone, SoundStage::kModTones); std::snprintf(said, n, "SOUND %s: %s", st.mode == SoundStage::MD_FILT ? "Cutoff" : "Tone", SoundStage::kModToneNames[st.modTone]); return true;
			default: std::snprintf(said, n, "SOUND: 1-3 mid/side, 5-8 audio"); return false;
		}
	}
	static const char* followStateText(int s) {
		switch (s) {
			case ModIn::FS_PLAYING: return "playing its line";
			case ModIn::FS_WAITING: return "no line there now";
			case ModIn::FS_LOOP: return "LOOP: refused";
			case ModIn::FS_TAKEN: return "a driver has it";
			case ModIn::FS_SELF: return "itself: refused";
			default: return "";
		}
	}
	void drawFollow(Canvas& c, const ModIn& m) const {
		char buf[24];
		c.setColumn(1, 0, "From");
		c.setColumn(2, 0, m.followVoices <= 0 ? "none" : (m.followFrom >= 0 && m.followFrom < kRackMachines ? kRackMachineKeys[m.followFrom] : "OFF"));
		c.setColumn(1, 1, "Oct");
		std::snprintf(buf, sizeof(buf), "%+d", m.followOct);
		c.setColumn(2, 1, buf);
		c.setColumn(1, 2, "Semi");
		std::snprintf(buf, sizeof(buf), "%+d", m.followSemi);
		c.setColumn(2, 2, buf);
		c.setColumn(1, 3, "Delay");  // (lot1512, suite)
		c.setColumn(2, 3, kFollowDelayNames[m.followDelay >= 0 && m.followDelay < kFollowDelays ? m.followDelay : 0]);
		c.setColumn(1, 4, "Cond");
		c.setColumn(2, 4, kFollowCondNames[m.followCond >= 0 && m.followCond < kFollowConds ? m.followCond : 0]);
		for (int k = 5; k < 8; k++) {
			c.setColumn(1, k, "");
			c.setColumn(2, k, "");
		}
		c.setBlock(0, 3, m.followVoices <= 0 ? "takes no notes" : followStateText(m.followState));
	}
	bool turnFollow(ModIn& m, int enc, int delta, char* said, size_t n) {
		const int d = delta > 0 ? 1 : -1;
		if (m.followVoices <= 0) {
			std::snprintf(said, n, "FOLLOW: takes no notes");
			return false;
		}
		switch (enc) {
			case 0: {
				int f = m.followFrom + d;
				f = f < -1 ? -1 : (f >= kRackMachines ? kRackMachines - 1 : f);
				m.followFrom = f;
				std::snprintf(said, n, "FOLLOW From: %s", f < 0 ? "OFF" : kRackMachineKeys[f]);
				return true;
			}
			case 1: {
				int o = m.followOct + d;
				m.followOct = o < -3 ? -3 : (o > 3 ? 3 : o);
				std::snprintf(said, n, "FOLLOW Oct: %+d", m.followOct);
				return true;
			}
			case 2: {
				int s = m.followSemi + d;
				m.followSemi = s < -12 ? -12 : (s > 12 ? 12 : s);
				std::snprintf(said, n, "FOLLOW Semi: %+d", m.followSemi);
				return true;
			}
			case 3: {
				int x = m.followDelay + d;
				m.followDelay = x < 0 ? 0 : (x >= kFollowDelays ? kFollowDelays - 1 : x);
				std::snprintf(said, n, "FOLLOW Delay: %s", kFollowDelayNames[m.followDelay]);
				return true;
			}
			case 4: {
				int x = m.followCond + d;
				m.followCond = x < 0 ? 0 : (x >= kFollowConds ? kFollowConds - 1 : x);
				std::snprintf(said, n, "FOLLOW Cond: %s", kFollowCondNames[m.followCond]);
				return true;
			}
			default: std::snprintf(said, n, "FOLLOW: From Oct Semi Delay Cond"); return false;
		}
	}
};

}  // namespace core
