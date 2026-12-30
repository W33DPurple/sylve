#pragma once
// The grammar of the steps, the same on the seven machines (the unified
// charter, § 1 Clip and § 3). Each machine keeps its own sequencer: these are
// the pieces it calls for the gestures and the look. Pure C++17, no Rack
// dependency, nothing allocated (tests/test_charter.cpp).
//
//   PADS     rows 8 to 5 = 32 steps of a page (row 8 = steps 1-8, read like a
//            text): stepAt(), stepPad(). Rows 4 to 1 are the machine's (a
//            keyboard in the mood, the tracks of FORET).
//   ROW      (2026-11-04) on the Push, the eight tabs of Device, a step held or
//            not (core/Tabs.hpp drawTabs / tabsLine with page 0): a press opens
//            that tab. The old rows below stay for the panels that draw them:
//            no step held: PAGE <, PAGE >, LEN -, LEN +, then four tools of the
//            machine (melodic: REST, TIE, OCT -, OCT +): kRowFree, kRowMelodic.
//            A step held: COND <, COND >, PROB <, PROB >, RATCH <, RATCH >,
//            EARLY, LATE: kRowHeld, heldTool().
//   ARROWS   (2026-11-04) Left / Right = the pages of the steps (PAGE < >),
//            Shift = the first / the last: pageArrows(), arrowPage().
//   ENCODERS a step held = its attributes, NOTE VEL LENGTH PROB COND MICRO
//            RATCH SLIDE (kAttrNames; an attribute a machine has not = "--").
//   LOOK     stepColor(): off = empty, the machine's hue with its brightness
//            from the velocity, the hue turned by kLockHueShift = locked,
//            lighter = accent, pulsing = a condition or a probability, white =
//            the playhead, half bright = entered legato (tie / slide).
//   LOCKS    LockList<N>: at least eight locks a step, a sparse list (id +
//            value 0..1); saved by key as text ("cutoff=0.5 reso=0.25"),
//            writeLocks() / readLocks(), which also read FORET's "L key=v".
#include "Shared.hpp"
#include "StepOffset.hpp"
#include "StepExtras.hpp"  // (lot 0812D, verrous) lock slide, roll shapes, conditions, freeze

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace core {

// --- the pads ------------------------------------------------------------------
constexpr int kStepRows = 4;                          // rows 8-5
constexpr int kStepsPerPage = kStepRows * push::kPadCols;  // 32
/// The step under pad (row, col) (row 0 = the bottom row) on page `page`, -1
/// when the pad is not one of the steps (rows 4-1).
constexpr int stepAt(int row, int col, int page = 0) {
	return row < push::kPadRows - kStepRows || row >= push::kPadRows || col < 0 || col >= push::kPadCols
	           ? -1
	           : page * kStepsPerPage + (push::kPadRows - 1 - row) * push::kPadCols + col;
}
/// The pad of step `step` (whatever its page): its row and column.
constexpr int stepRow(int step) { return push::kPadRows - 1 - (step % kStepsPerPage) / push::kPadCols; }
constexpr int stepCol(int step) { return step % push::kPadCols; }
constexpr int stepPage(int step) { return step / kStepsPerPage; }
constexpr int pagesOf(int length) { return length <= 0 ? 1 : (length + kStepsPerPage - 1) / kStepsPerPage; }

// --- the row above the pads in Clip ------------------------------------------------
enum RowFree { ROW_PAGE_BACK, ROW_PAGE_NEXT, ROW_LEN_DOWN, ROW_LEN_UP, ROW_TOOL1, ROW_TOOL2, ROW_TOOL3, ROW_TOOL4 };
enum RowMelodic { ROW_REST = ROW_TOOL1, ROW_TIE, ROW_OCT_DOWN, ROW_OCT_UP };
enum RowHeld { ROW_COND_BACK, ROW_COND_NEXT, ROW_PROB_DOWN, ROW_PROB_UP, ROW_RATCH_DOWN, ROW_RATCH_UP, ROW_EARLY, ROW_LATE };
constexpr const char* kRowFree[4] = {"PAGE <", "PAGE >", "LEN -", "LEN +"};
constexpr const char* kRowMelodic[4] = {"REST", "TIE", "OCT -", "OCT +"};
constexpr const char* kRowHeld[push::kRowButtons] = {"COND <", "COND >", "PROB <", "PROB >", "RATCH <", "RATCH >", "EARLY", "LATE"};
constexpr int kProbStep = 10;  // PROB < / > : ten percent a press

// --- the arrows in Clip (2026-11-04) ----------------------------------------------------
/// The owner: "sur toutes les machines enlève les param page len etc qui
/// prennent la place des boutons de pages devices". The row above the pads is
/// the eight tabs in Clip too; PAGE < > went to the arrows. With more than one
/// page, the machine takes Left / Right for this frame (Canvas::arrows: Push
/// Core forwards them): lit = there is a page that way, dim = the end.
inline void pageArrows(Canvas& cv, int page, int pages) {
	if (pages <= 1)
		return;
	cv.arrows = true;
	cv.setButton(push::Button::Left, page > 0 ? push::Led::Full : push::Led::Dim);
	cv.setButton(push::Button::Right, page < pages - 1 ? push::Led::Full : push::Led::Dim);
}
/// Left / Right pressed in Clip: the page they lead to (Shift: the first / the
/// last), clamped to 0..pages-1. -1: `b` is no arrow, or there is one page.
inline int arrowPage(push::Button b, bool shift, int page, int pages) {
	if ((b != push::Button::Left && b != push::Button::Right) || pages <= 1)
		return -1;
	bool next = b == push::Button::Right;
	int p = shift ? (next ? pages - 1 : 0) : page + (next ? 1 : -1);
	return p < 0 ? 0 : (p > pages - 1 ? pages - 1 : p);
}

/// REST and TIE left the row (2026-11-04): in step record, Delete pressed and
/// let go with nothing else between = a rest, Duplicate alone = a tie. The
/// machine shows it every event; the release of a tap returns ROW_REST or
/// ROW_TIE (the tool of the old row, the machine writes it), else -1.
struct RecTaps {
	uint8_t armed = 0;  // bit 0 Delete, bit 1 Duplicate: down, nothing else since
	int onEvent(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		bool del = e.type == T::Button && e.button == push::Button::Delete;
		bool dup = e.type == T::Button && e.button == push::Button::Duplicate;
		if (del || dup) {
			uint8_t bit = del ? 1u : 2u;
			if (e.down) {
				armed = bit;
				return -1;
			}
			bool tap = (armed & bit) != 0;
			armed = 0;
			return tap ? (del ? ROW_REST : ROW_TIE) : -1;
		}
		if (e.type == T::PadDown || e.type == T::Encoder || ((e.type == T::Button || e.type == T::LowerButton || e.type == T::SceneButton || e.type == T::Pedal) && e.down))
			armed = 0;
		return -1;
	}
};

// --- the tools of Clip in Device (2026-11-04) -------------------------------------------
/// The owner: "c'est les param de clip que je voulais que tu enlèves sur toutes
/// les machines, que ces mêmes params soient retrouvables dans Device
/// facilement". What left the row of Clip is in the tab PAS, under the same
/// names, on two sub-pages put after the machine's own PAS pages:
///   PAS · CLIP  the old row with no step held, an encoder each: PAGE, LEN,
///               then the machine's tools (melodic: REST, TIE, OCT).
///   PAS · STEP  (the machines whose steps have attributes) a step held: its
///               attributes on the eight encoders, as in Clip (kAttrNames:
///               NOTE VEL LENGTH PROB COND MICRO RATCH SLIDE; MICRO = EARLY /
///               LATE); no step held: "--", "hold a step".
constexpr const char* kClipPageName = "CLIP";
constexpr const char* kStepPageName = "STEP";
/// An encoder that is an action (REST, TIE, CLEAR...): it fires once a touch,
/// when it has turned kSteps detents one way (+1 right, -1 left), then waits
/// for the finger to leave (or a turn the other way): one CLEAR, one LEN x2
/// per gesture. (REST / TIE in step record write one step a detent instead:
/// turning them three detents = three rests.)
struct EncFire {
	static constexpr int kSteps = 2;
	int acc = 0;
	bool fired = false;
	/// The delta of a turn: +1 / -1 when it fires, else 0.
	int turn(int delta) {
		if ((acc > 0 && delta < 0) || (acc < 0 && delta > 0)) {
			acc = 0;
			fired = false;
		}
		if (fired)
			return 0;
		acc += delta;
		if (acc >= kSteps || acc <= -kSteps) {
			fired = true;
			return acc > 0 ? 1 : -1;
		}
		return 0;
	}
	void release() {
		acc = 0;
		fired = false;
	}
};

/// What a step holds for the row and the attributes (the machine copies its
/// own step in and out: plain ints).
struct StepAttrs {
	int note = 0;       // the machine's own unit (a degree, a semitone)
	int vel = 100;      // 1..127
	int length = 0;     // percent of the step, 0 = the machine's gate
	int prob = 100;     // percent
	int cond = 0;       // the machine's list of conditions, 0 = always
	int micro = 0;      // 1/24 of a step, - early, + late
	int ratch = 1;      // notes in the step
	int slide = 0;      // 0 / 1
	int glide = 0;      // (lot 0812D, verrous) 0 / 1: the step's locks slide to the next step's
	int roll = 0;       // (lot 0812D, verrous) the ratchet's shape (core::RollShape)
};
/// The limits of the attributes a machine has (`has` bit n = attribute n).
struct StepLimits {
	int condCount = 1;   // its conditions (kCondNames...)
	int microMax = 12;   // +- 1/24 of a step
	int ratchMax = 4;
	uint8_t has = 0xFF;  // bit SA_*: the attribute exists on this machine
	// (lot 0812D, verrous) SLIDE: the pitch slides (a 303's), the locks slide
	// (G2); RATCH: Shift turns the ratchet's shape (G6). Default: as before.
	bool pitchSlide = true;
	bool lockSlide = false;
	bool rollShapes = false;
	/// (lot2012 foret2) The last shape Shift + RATCH reaches: RS_DRAG, the list of before
	/// (a machine that does not play RS_FLAM, or packs a shape in 3 bits); FORET: RS_FLAM.
	int rollMax = RS_DRAG;
};

/// A button of the row with a step held: the step changed. False: it is not
/// one of the eight (nothing done).
inline bool heldTool(int button, StepAttrs& a, const StepLimits& lim) {
	switch (button) {
		case ROW_COND_BACK: a.cond = a.cond <= 0 ? lim.condCount - 1 : a.cond - 1; return true;
		case ROW_COND_NEXT: a.cond = a.cond >= lim.condCount - 1 ? 0 : a.cond + 1; return true;
		case ROW_PROB_DOWN: a.prob = a.prob - kProbStep < 0 ? 0 : a.prob - kProbStep; return true;
		case ROW_PROB_UP: a.prob = a.prob + kProbStep > 100 ? 100 : a.prob + kProbStep; return true;
		case ROW_RATCH_DOWN: a.ratch = a.ratch <= 1 ? 1 : a.ratch - 1; return true;
		case ROW_RATCH_UP: a.ratch = a.ratch >= lim.ratchMax ? lim.ratchMax : a.ratch + 1; return true;
		case ROW_EARLY: a.micro = a.micro <= -lim.microMax ? -lim.microMax : a.micro - 1; return true;
		case ROW_LATE: a.micro = a.micro >= lim.microMax ? lim.microMax : a.micro + 1; return true;
		default: return false;
	}
}

/// (lot 0812F, insertb) The Shift legend of Clip on the machines with ratchet
/// shapes and FREEZE (FORET, RACINE, SPORE; lot 0812D verrous G6, G7).
constexpr const char* kStepShiftHint = "SHIFT + RATCH (step held) = shape   Fixed Length + New = BAKE";
/// (lot 0812F) The STEP page's second line: SLIDE's positions, Shift + RATCH.
constexpr const char* kStepSlideHint = "SLIDE off/ON/LOCK/ON+LOCK   Shift + RATCH = the ratchet's shape";
constexpr const char* kStepSlideLockHint = "SLIDE off/LOCK (locks glide)   Shift + RATCH = the ratchet's shape";

// --- the attributes on the encoders ---------------------------------------------
enum StepAttr { SA_NOTE, SA_VEL, SA_LENGTH, SA_PROB, SA_COND, SA_MICRO, SA_RATCH, SA_SLIDE, SA_COUNT };
constexpr const char* kAttrNames[SA_COUNT] = {"NOTE", "VEL", "LENGTH", "PROB", "COND", "MICRO", "RATCH", "SLIDE"};

/// Encoder `attr` turned with a step held (one position a turn event; VEL and
/// LENGTH by 5, Shift = by 1). NOTE is the machine's (it knows its mood):
/// false for it and for an attribute it has not.
inline bool attrTurn(int attr, int delta, bool fine, StepAttrs& a, const StepLimits& lim) {
	if (attr < 0 || attr >= SA_COUNT || !((lim.has >> attr) & 1u) || attr == SA_NOTE || delta == 0)
		return false;
	int d = delta > 0 ? 1 : -1;
	auto clampi = [](int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); };
	switch (attr) {
		case SA_VEL: a.vel = clampi(a.vel + d * (fine ? 1 : 5), 1, 127); break;
		case SA_LENGTH: a.length = a.length == 0 && d < 0 ? 0 : clampi((a.length == 0 ? 50 : a.length) + d * (fine ? 1 : 5), 5, 100); break;
		case SA_PROB: a.prob = clampi(a.prob + d * (fine ? 1 : 5), 0, 100); break;
		case SA_COND: a.cond = clampi(a.cond + d, 0, lim.condCount - 1); break;
		case SA_MICRO: a.micro = clampi(a.micro + d, -lim.microMax, lim.microMax); break;
		case SA_RATCH:
			if (fine && lim.rollShapes)  // (lot 0812D, verrous) Shift + RATCH = the roll's shape
				a.roll = clampi(a.roll + d, 0, lim.rollMax < kRollShapes ? lim.rollMax : kRollShapes - 1);
			else
				a.ratch = clampi(a.ratch + d, 1, lim.ratchMax);
			break;
		case SA_SLIDE:
			if (lim.lockSlide) {  // (lot 0812D, verrous) off / ON / LOCK / ON+LOCK
				int m = slideTurn((a.slide ? SLM_PITCH : SLM_OFF) | (a.glide ? SLM_LOCKS : SLM_OFF), d, lim.pitchSlide, true);
				a.slide = (m & SLM_PITCH) ? 1 : 0;
				a.glide = (m & SLM_LOCKS) ? 1 : 0;
			}
			else
				a.slide = d > 0 ? 1 : 0;
			break;
		default: return false;
	}
	return true;
}

/// The value of attribute `attr` in the eight characters under its name. NOTE:
/// `noteText` (the machine names it); COND: `condNames` (nullptr = a number).
inline void attrText(int attr, const StepAttrs& a, const StepLimits& lim, const char* noteText, const char* const* condNames, char* out,
                     size_t size) {
	if (attr < 0 || attr >= SA_COUNT || !((lim.has >> attr) & 1u)) {
		std::snprintf(out, size, "--");
		return;
	}
	switch (attr) {
		case SA_NOTE: std::snprintf(out, size, "%s", noteText ? noteText : "--"); break;
		case SA_VEL: std::snprintf(out, size, "%d", a.vel); break;
		case SA_LENGTH:
			if (a.length)
				std::snprintf(out, size, "%d%%", a.length);
			else
				std::snprintf(out, size, "machine");
			break;
		case SA_PROB: std::snprintf(out, size, "%d%%", a.prob); break;
		case SA_COND:
			if (condNames)
				std::snprintf(out, size, "%s", condNames[a.cond < 0 ? 0 : (a.cond >= lim.condCount ? lim.condCount - 1 : a.cond)]);
			else
				std::snprintf(out, size, "%d", a.cond);
			break;
		case SA_MICRO: std::snprintf(out, size, "%+d/24", a.micro); break;
		case SA_RATCH:
			if (lim.rollShapes && a.roll > 0 && a.roll < kRollShapes)  // (lot 0812D) "x4 BUILD"
				std::snprintf(out, size, "x%d %s", a.ratch, kRollShapeNames[a.roll]);
			else
				std::snprintf(out, size, "x%d", a.ratch);
			break;
		default:
			if (lim.lockSlide)  // (lot 0812D, verrous)
				std::snprintf(out, size, "%s", kSlideModeNames[(a.slide ? SLM_PITCH : SLM_OFF) | (a.glide ? SLM_LOCKS : SLM_OFF)]);
			else
				std::snprintf(out, size, "%s", a.slide ? "ON" : "off");
			break;
	}
	if (size > static_cast<size_t>(push::kDisplayColumnWidth))
		out[push::kDisplayColumnWidth] = 0;
}

/// Lines 2 and 3 with a step held in Clip: the eight attributes and their
/// values (`changed` bit n: marked '*', the attribute differs from a new step's).
inline void drawAttrs(Canvas& cv, const StepAttrs& a, const StepLimits& lim, const char* noteText, const char* const* condNames) {
	char buf[16];
	for (int i = 0; i < SA_COUNT; i++) {
		cv.setColumn(1, i, kAttrNames[i]);
		attrText(i, a, lim, noteText, condNames, buf, sizeof(buf));
		cv.setColumn(2, i, buf);
	}
}

// --- the colours of the steps ------------------------------------------------------
/// The turn of the hue that says "locked", the same on every machine: three
/// hue groups of the Push palette further (amber -> green, red -> lime,
/// yellow -> spring, green -> cyan...).
constexpr int kLockHueShift = 3;
inline push::PushColor lockHue(push::PushColor c) {
	int v = static_cast<int>(c);
	if (v < 4 || v > 59)
		return push::PushColor::Sky;  // a grey or an extra entry: one fixed hue
	int group = (v - 4) / 4, shade = (v - 4) % 4;
	return static_cast<push::PushColor>(4 + ((group + kLockHueShift) % 14) * 4 + shade);
}
/// What a step is, for its pad.
struct StepLook {
	bool inLength = true;   // inside the pattern's length
	bool note = false;      // something plays on it
	int vel = 100;          // 1..127
	bool accent = false;
	bool locked = false;
	bool unsure = false;    // a condition or a probability below 100 %
	bool legato = false;    // entered legato from the step before (a tie, the end of a slide)
	bool playhead = false;  // plays now (or is held)
	bool beat = false;      // empty, on a beat: a faint mark
};
/// Its pad, in the machine's hue.
inline push::PadState stepColor(const StepLook& s, push::PushColor hue) {
	using push::PushColor;
	push::PadState p;
	if (s.playhead) {
		p.color = PushColor::White;
		return p;
	}
	if (!s.inLength) {
		p.color = PushColor::Off;
		return p;
	}
	if (!s.note && !s.legato) {
		p.color = s.beat ? PushColor::DarkGrey : PushColor::Off;
		return p;
	}
	PushColor base = s.locked ? lockHue(hue) : hue;
	PushColor c = s.legato ? push::dim(base)
	              : s.accent ? push::light(base)
	              : s.vel >= 100 ? base
	              : s.vel >= 60 ? push::dim(base) : push::dark(base);
	p.color = c;
	if (s.unsure) {
		p.anim = push::PadAnim::PulseQuarter;
		p.color2 = push::dark(base);
	}
	return p;
}

// --- the locks ---------------------------------------------------------------------
/// A sparse list of locks: N at most, each an id of the machine and a value
/// 0..1 over the range of that control.
template <int N = 8>
struct LockList {
	static_assert(N >= 8, "eight locks a step at least (the charter)");
	static constexpr int kMax = N;
	int16_t id[N];
	float value[N];
	// (lot 1512, verrous) The trig condition of each lock (its place), in the
	// list of the machine's COND; 0 = always, as every lock of before. The
	// step's condition says whether it plays, a lock's whether that lock takes
	// over on this pass. A new lock (set) and a lock removed: 0.
	uint8_t cond[N];

	LockList() { clear(); }
	void clear() {
		for (int i = 0; i < N; i++) {
			id[i] = -1;
			value[i] = 0.f;
			cond[i] = 0;
		}
	}
	int find(int which) const {
		for (int i = 0; i < N; i++)
			if (id[i] == which)
				return i;
		return -1;
	}
	bool has(int which) const { return find(which) >= 0; }
	int count() const {
		int n = 0;
		for (int i = 0; i < N; i++)
			n += id[i] >= 0;
		return n;
	}
	/// False: N locks already.
	bool set(int which, float v) {
		int i = find(which);
		for (int j = 0; j < N && i < 0; j++)
			if (id[j] < 0)
				i = j;
		if (i < 0)
			return false;
		if (id[i] != which)
			cond[i] = 0;  // (lot 1512, verrous) a new lock: always
		id[i] = static_cast<int16_t>(which);
		value[i] = hasOffset(v) ? v : stepUnit(v);
		return true;
	}
	void remove(int which) {
		int i = find(which);
		if (i >= 0) {
			id[i] = -1;
			cond[i] = 0;  // (lot 1512, verrous) its condition with it
		}
	}
	/// (lot 1512, verrous) A lock of the list has a condition.
	bool anyCond() const {
		for (int i = 0; i < N; i++)
			if (id[i] >= 0 && cond[i])
				return true;
		return false;
	}
	/// The condition of the lock of `which` (0: none, or always).
	int condOf(int which) const {
		int i = find(which);
		return i >= 0 ? cond[i] : 0;
	}
	float get(int which, float otherwise) const {
		int i = find(which);
		return i >= 0 ? value[i] : otherwise;
	}
};

/// The locks of a step as text, by key: "Cutoff=0.50000 Reso=0.25000". `count`
/// pairs (id, value 0..1); `keyOf(id)`: the control's key (a stable name,
/// nullptr = not written). Keys have no space and no '='.
template <typename KeyOf>
void writeLocks(std::string& out, const int* ids, const float* values, int count, KeyOf&& keyOf) {
	char buf[64];
	for (int i = 0; i < count; i++) {
		if (ids[i] < 0)
			continue;
		const char* key = keyOf(ids[i]);
		if (!key || !key[0])
			continue;
		std::snprintf(buf, sizeof(buf), hasOffset(values[i]) ? "%s%s=%.9g" : "%s%s=%.5f", out.empty() || out.back() == ' ' || out.back() == ';' ? "" : " ", key, static_cast<double>(values[i]));
		out += buf;
	}
}
/// Reads "key=v key=v" (FORET's "L key=v" too) up to the end of `text` or a
/// ';'. `idOf(key)`: the id, -1 = unknown (skipped, so a patch from a later
/// version still loads). `set(id, value)` for each. Returns where it stopped
/// (after the ';' if there is one).
template <typename IdOf, typename Set>
const char* readLocks(const char* text, IdOf&& idOf, Set&& set) {
	const char* p = text;
	char key[48];
	while (p && *p && *p != ';') {
		while (*p == ' ' || *p == '\t' || *p == '\n')
			p++;
		if (!*p || *p == ';')
			break;
		size_t n = 0;
		while (*p && *p != '=' && *p != ' ' && *p != ';') {
			if (n + 1 < sizeof(key))
				key[n++] = *p;
			p++;
		}
		key[n] = 0;
		if (*p != '=')
			continue;  // a word alone ("L"): skipped
		p++;
		char* end = nullptr;
		double v = std::strtod(p, &end);
		if (end == p)
			continue;
		p = end;
		int id = idOf(key);
		if (id >= 0)
			set(id, static_cast<float>(v));
	}
	return p && *p == ';' ? p + 1 : p;
}

/// "STEP REC > step 5" (the first line while step recording).
inline void stepRecText(char* out, size_t size, int step) { std::snprintf(out, size, "STEP REC > step %d", step + 1); }

}  // namespace core
