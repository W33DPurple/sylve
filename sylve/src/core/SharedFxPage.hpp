#pragma once
// (dekel vue, 2026-11-17) Core's REVERB and ECHO seen and set from every
// machine. Pure C++17, no Rack (tests/test_dekel_vue*.cpp).
//
// The machines send to Push Core's shared reverb (the bus once called Send A)
// and shared echo (Send B, core/SharedFx.hpp), but their settings lived only on
// Core's console (Volume > SENDS > REVERB, ECHO). This page brings the main
// ones to the FX tab of each machine, right after its REVERB/ECHO/DUCK page
// (once SEND/DUCK): Device there = CORE FX, Device again = what Device did
// before (FX 1), Shift + Device = back to REVERB/ECHO/DUCK. The tab held +
// the scene button past the last sub-page reaches it too. Instrument shows it
// and takes its encoders (as core/ModPages.hpp): no page of a machine moves.
//
//   enc  1 REVERB   OFF, then the engine (224, ROOM, WASH, SHIMMER, FREEZE, SPRING)
//        2 DECAY    its size / decay (224 DECAY, ROOM and WASH SIZE, ...)
//        3 PRE-DLY  its pre-delay
//        4 ECHO     OFF, then the engine (ECHO, SPACE EC, MIMEO, MEM MAN, DM-2, RAIN)
//        5 TIME     its time on Core's tempo (ECHO TIME, the pedals' SYNC, MIMEO RATE)
//        6 FEEDBACK its repeats (FEEDBACK, INTENS, REPEATS)
//        7 PINGPONG the ECHO's ping-pong (the others have none: "--")
//        8 HI CUT   the treble of the repeats (HI CUT, TREBLE, COLOR, TONE)
//
// The names over the encoders follow the engine (Core's own words), the place
// of each role does not. These are the REAL settings of Core, not a copy:
// they move the effect of the whole rack, and the page says so ("for all
// machines"). No Push Core in the rack: the page says it and turns nothing.
//
// The path (SharedFxLink, one table for the plugin, as core/SendBus.hpp):
//   Core (the primary, its process)  every 64 samples publishes the engines and
//            the values of the eight roles, and the state of each bus; at every
//            sample takes the turns the machines left and applies them to its
//            settings (with its Undo), as its own encoders do.
//   machine  reads what Core published (atomics: no lock, no allocation) and
//            leaves its turns (one counter a role, any thread, any machine).
#include "Quantum.hpp"
#include "SharedFx.hpp"
#include "Shared.hpp"
#include "Tabs.hpp"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

enum SharedFxRole { SR_REVERB, SR_DECAY, SR_PREDLY, SR_ECHO, SR_TIME, SR_FEEDBACK, SR_PINGPONG, SR_HICUT, kSharedFxRoles };
/// The role's word when the engine has no such setting.
constexpr const char* kSharedFxRoleNames[kSharedFxRoles] = {"REVERB", "DECAY", "PRE-DLY", "ECHO", "TIME", "FEEDBACK", "PINGPONG", "HI CUT"};
constexpr const char* kSharedFxPageName = "CORE FX";
/// The page before it on every machine (once SEND/DUCK, the charter § 4): the
/// sends to Core's REVERB (once Send A) and ECHO (once Send B), and the duck.
constexpr const char* kSendDuckPageName = "REVERB/ECHO/DUCK";
constexpr const char* kSendPageName = "REVERB/ECHO";  // RECOLTE: no duck of its own
/// (v1 coherence, 2026-11-23) The page of an element's four sends to Core's
/// buses (A B C D; volume2), just before REVERB/ECHO/DUCK: BRUME, CANOPEE, ROSEE.
/// (RECOLTE: on its REVERB/ECHO page, encoders 3-4; FORET, RACINE: DYN > SENDS.)
constexpr const char* kSendsPageName = "SENDS A-D";
constexpr const char* kSendDuckShort = "RV/EC/DK";    // line 4, a tab held (8 characters)
/// The two sends over their encoders (the machines' own reverb / echo are
/// named OWN ... where a machine has them).
constexpr const char* kSendReverbLabel = "REVERB";
constexpr const char* kSendEchoLabel = "ECHO";
constexpr const char* kSharedFxShared = "for all machines";
constexpr const char* kSharedFxNoCore = "no Push Core in the rack";

/// The bus of a role: 0 the reverb, 1 the echo.
constexpr int sharedFxBus(int role) { return role >= SR_ECHO ? 1 : 0; }

/// The slot of Core's page REVERB (bus 0) or ECHO (bus 1) a role turns with
/// engine `e` (0 = encoder 1, the engine; 1..7 = encoders 2-8), -1 = none.
inline int sharedFxSlot(int role, int e) {
	using namespace sfx;
	switch (role) {
		case SR_REVERB:
		case SR_ECHO: return 0;
		case SR_DECAY: {
			//                     OFF  224  ROOM WASH SHIM FREEZE SPRING CONV GATED REVERSE PLATE
			static const int8_t k[kReverbEngines] = {-1, 2, 1, 1, 1, 2, -1, 2, 1, 2, 2, -1, -1, 1, 1, 1, 1, 3, 2, 2, 1, 1, 1};  // (lot2012) EASEL SP .. LO-FI, RAINMAKR (FEEDBACK); (lot 2412) SPACE ST, ERBE
			return e >= 0 && e < kReverbEngines ? k[e] : -1;
		}
		case SR_PREDLY: {
			static const int8_t k[kReverbEngines] = {-1, 3, 3, 4, 5, 4, -1, 4, 6, 5, 4, -1, -1, 4, 3, 5, -1, -1, 3, 3, 3, 5, 5};
			return e >= 0 && e < kReverbEngines ? k[e] : -1;
		}
		case SR_TIME: {
			//                     OFF  ECHO SPACE MIMEO MEM  DM-2 RAIN
			static const int8_t k[kEchoEngines] = {-1, 1, 2, 2, 1, 1, 2};
			return e >= 0 && e < kEchoEngines ? k[e] : -1;
		}
		case SR_FEEDBACK: {
			static const int8_t k[kEchoEngines] = {-1, 2, 4, 3, 3, 3, 3};
			return e >= 0 && e < kEchoEngines ? k[e] : -1;
		}
		case SR_PINGPONG: {
			static const int8_t k[kEchoEngines] = {-1, 6, -1, -1, -1, -1, -1};
			return e >= 0 && e < kEchoEngines ? k[e] : -1;
		}
		case SR_HICUT: {
			static const int8_t k[kEchoEngines] = {-1, 4, 6, 4, -1, -1, 4};
			return e >= 0 && e < kEchoEngines ? k[e] : -1;
		}
		default: return -1;
	}
}

/// What a bus is doing, for the page (Core's own words on its console).
enum SharedFxState : uint8_t { SFS_OFF, SFS_PLAYING, SFS_ORAGE, SFS_CABLE, SFS_LOADING, kSharedFxStates };
constexpr const char* kSharedFxStateNames[kSharedFxStates] = {"off", "on", "ORAGE", "cable", "loading"};

// --- the slot of a set, its value ---------------------------------------------------------
/// Slot `k` (1..7) of the reverb set for its engine.
inline float* sharedReverbValue(sfx::ReverbSet& s, int k) {
	int e = s.engineIndex();
	if (k < 1 || k >= sfx::kReverbSlots)
		return nullptr;
	return e == sfx::RV_224 ? sfx::reverbSlot(s, k) : &s.x[e][k - 1];
}
inline float* sharedEchoValue(sfx::EchoSet& s, int k) {
	int e = s.engineIndex();
	if (k < 1 || k >= sfx::kEchoSlots)
		return nullptr;
	return e == sfx::EC_ECHO ? sfx::echoSlot(s, k) : &s.x[e][k - 1];
}
/// The engine a set plays now, 0 = OFF.
inline int sharedReverbEngine(const sfx::ReverbSet& s) { return s.on > 0.5f ? s.engineIndex() : 0; }
inline int sharedEchoEngine(const sfx::EchoSet& s) { return s.on > 0.5f ? s.engineIndex() : 0; }

/// A role turned by `delta` on Core's settings, as Core's own encoders turn
/// them (sfx::reverbTurn / echoTurn: a switch one position a step, a value
/// 2 % a step, Shift a tenth). True: something moved.
inline bool sharedFxTurn(sfx::ReverbSet& rv, sfx::EchoSet& ec, int role, int delta, bool fine) {
	if (role < 0 || role >= kSharedFxRoles || delta == 0)
		return false;
	int bus = sharedFxBus(role);
	int e = bus == 0 ? rv.engineIndex() : ec.engineIndex();
	int k = sharedFxSlot(role, e);
	if (k < 0)
		return false;
	bool list = k == 0 || (bus == 0 ? (e == sfx::RV_224 ? sfx::reverbSteps(k) : sfx::kReverbKnobs[e][k - 1].steps)
	                                : (e == sfx::EC_ECHO ? sfx::echoSteps(k) : sfx::kEchoKnobs[e][k - 1].steps)) > 0;
	if (!list)
		return bus == 0 ? sfx::reverbTurn(rv, k, delta, fine) : sfx::echoTurn(ec, k, delta, fine);
	// a switch: one position a step (a fast turn moves a few, as many as its steps)
	// (fx2) up to 64: the panel's editor picks a position of a list in one go
	// (ECHO's TIME: 13, SYNC: 14), a turn of the Push stays a few.
	int n = delta > 0 ? delta : -delta;
	n = n > 64 ? 64 : n;
	bool moved = false;
	for (int i = 0; i < n; i++)
		moved |= bus == 0 ? sfx::reverbTurn(rv, k, delta > 0 ? 1 : -1, fine) : sfx::echoTurn(ec, k, delta > 0 ? 1 : -1, fine);
	return moved;
}
/// The name over a role's encoder (the engine's word; none: the role's) and its value ("--": none).
inline void sharedFxColumn(const sfx::ReverbSet& rv, const sfx::EchoSet& ec, int role, char* name, size_t ns, char* value, size_t vs) {
	int bus = sharedFxBus(role);
	int e = bus == 0 ? rv.engineIndex() : ec.engineIndex();
	int k = role >= 0 && role < kSharedFxRoles ? sharedFxSlot(role, e) : -1;
	bool off = (bus == 0 ? rv.on : ec.on) <= 0.5f;
	if (k < 0) {
		std::snprintf(name, ns, "%s", role >= 0 && role < kSharedFxRoles ? kSharedFxRoleNames[role] : "");
		std::snprintf(value, vs, "--");
		return;
	}
	if (k == 0) {
		std::snprintf(name, ns, "%s", kSharedFxRoleNames[role]);
		std::snprintf(value, vs, "%s", off ? "OFF" : (bus == 0 ? sfx::kReverbEngineNames[e] : sfx::kEchoEngineNames[e]));
		return;
	}
	std::snprintf(name, ns, "%s", bus == 0 ? sfx::reverbName(rv, k) : sfx::echoName(ec, k));
	if (bus == 0)
		sfx::reverbText(rv, k, value, vs);
	else
		sfx::echoText(ec, k, value, vs);
}

// --- (fx2) the panel's editor: a role as a cell ---------------------------------------------
/// What a cell of CORE FX shows in the panel's editor (core/Editor.hpp EP_COREFX).
struct SharedFxCell {
	char name[24] = {};
	char value[24] = {};
	bool present = false;  // a Push Core in the rack (else every cell "--")
	bool none = false;     // the engine has no such setting: "--", nothing turns
	bool list = false;     // positions (the engine, a switch), else a value
	int positions = 0;     // a list's
	float value01 = 0.f;   // the value now (a list: its position)
	float hi = 1.f;        // the top of a value (ECHO's FEEDBACK: 1.1)
	float def = 0.f;       // Core's default (a fresh set's)
};
/// The value a role reads now in the two sets (a list: its position) and its
/// kind; false = the engine has no such setting.
inline bool sharedFxValue(const sfx::ReverbSet& rv0, const sfx::EchoSet& ec0, int role, float& v, int& positions, float& hi) {
	sfx::ReverbSet rv = rv0;
	sfx::EchoSet ec = ec0;
	positions = 0;
	hi = 1.f;
	if (role < 0 || role >= kSharedFxRoles)
		return false;
	int bus = sharedFxBus(role);
	int e = bus == 0 ? rv.engineIndex() : ec.engineIndex();
	int k = sharedFxSlot(role, e);
	if (k < 0)
		return false;
	if (k == 0) {
		positions = bus == 0 ? static_cast<int>(sfx::kReverbEngines) : static_cast<int>(sfx::kEchoEngines);
		v = static_cast<float>(bus == 0 ? sharedReverbEngine(rv) : sharedEchoEngine(ec));
		return true;
	}
	if (bus == 0)
		positions = e == sfx::RV_224 ? sfx::reverbSteps(k) : sfx::kReverbKnobs[e][k - 1].steps;
	else {
		positions = e == sfx::EC_ECHO ? sfx::echoSteps(k) : sfx::kEchoKnobs[e][k - 1].steps;
		hi = e == sfx::EC_ECHO && k == 2 ? 1.1f : 1.f;
	}
	float* p = bus == 0 ? sharedReverbValue(rv, k) : sharedEchoValue(ec, k);
	if (!p)
		return false;
	v = positions > 0 ? static_cast<float>(std::lround(*p)) : *p;
	return true;
}
/// The words of value `v` of a role (a list: position `v`), as Core writes them.
inline void sharedFxTextAt(const sfx::ReverbSet& rv0, const sfx::EchoSet& ec0, int role, float v, char* out, size_t n) {
	sfx::ReverbSet rv = rv0;
	sfx::EchoSet ec = ec0;
	if (n)
		out[0] = 0;
	if (role < 0 || role >= kSharedFxRoles)
		return;
	int bus = sharedFxBus(role);
	int e = bus == 0 ? rv.engineIndex() : ec.engineIndex();
	int k = sharedFxSlot(role, e);
	char nm[24];
	if (k == 0) {
		int p = static_cast<int>(std::lround(v));
		int count = bus == 0 ? static_cast<int>(sfx::kReverbEngines) : static_cast<int>(sfx::kEchoEngines);
		p = p < 0 ? 0 : (p >= count ? count - 1 : p);
		std::snprintf(out, n, "%s", p == 0 ? "OFF" : (bus == 0 ? sfx::kReverbEngineNames[p] : sfx::kEchoEngineNames[p]));
		return;
	}
	if (k > 0) {
		if (float* p = bus == 0 ? sharedReverbValue(rv, k) : sharedEchoValue(ec, k))
			*p = v;
	}
	sharedFxColumn(rv, ec, role, nm, sizeof(nm), out, n);
}
/// What a cell shows (the sets as Core published them).
inline void sharedFxCellOf(const sfx::ReverbSet& rv, const sfx::EchoSet& ec, int role, bool present, SharedFxCell& out) {
	out = SharedFxCell();
	out.present = present;
	if (role < 0 || role >= kSharedFxRoles)
		return;
	if (!present) {
		std::snprintf(out.name, sizeof(out.name), "%s", kSharedFxRoleNames[role]);
		std::snprintf(out.value, sizeof(out.value), "--");
		out.none = true;
		return;
	}
	sharedFxColumn(rv, ec, role, out.name, sizeof(out.name), out.value, sizeof(out.value));
	out.none = !sharedFxValue(rv, ec, role, out.value01, out.positions, out.hi);
	out.list = !out.none && out.positions > 0;
	if (out.none)
		return;
	// Core's default: a fresh set on the same engine.
	sfx::ReverbSet r0;
	sfx::EchoSet e0;
	r0.engine = static_cast<float>(rv.engineIndex());
	e0.engine = static_cast<float>(ec.engineIndex());
	int pos;
	float hi;
	if (!sharedFxValue(r0, e0, role, out.def, pos, hi))
		out.def = 0.f;
}
/// The turns that bring a role to `target` (a list: a position), as Core
/// turns: `coarse` steps (one position, or 2 %), then `fine` (a tenth of it).
inline bool sharedFxTurnsTo(const sfx::ReverbSet& rv, const sfx::EchoSet& ec, int role, float target, int& coarse, int& fine) {
	coarse = fine = 0;
	float v, hi;
	int positions;
	if (!sharedFxValue(rv, ec, role, v, positions, hi) || !std::isfinite(target))
		return false;
	if (positions > 0) {
		long t = std::lround(target);
		t = t < 0 ? 0 : (t >= positions ? positions - 1 : t);
		coarse = static_cast<int>(t - std::lround(v));
		return coarse != 0;
	}
	target = target < 0.f ? 0.f : (target > hi ? hi : target);
	float d = target - v;
	coarse = static_cast<int>(d / 0.02f);  // toward zero: the rest by tenths
	fine = static_cast<int>(std::lround((d - coarse * 0.02f) / 0.002f));
	return coarse != 0 || fine != 0;
}

// --- the link between Core and the machines ----------------------------------------------
struct SharedFxLink {
	static constexpr int kPublishEvery = 64;  // samples
	static constexpr int kSlots = 8;

	// --- Core ---
	/// Core (the primary), at every sample: publishes every kPublishEvery samples
	/// (or now when `force`), `frame` = Rack's frame (the machines compare theirs).
	void publish(int64_t frame, const sfx::ReverbSet& rv, const sfx::EchoSet& ec, int revState, int echoState, bool force = false) {
		if (!force && lastPublish_ != INT64_MIN && frame >= lastPublish_ && frame - lastPublish_ < kPublishEvery)
			return;
		lastPublish_ = frame;
		sfx::ReverbSet r = rv;
		sfx::EchoSet e = ec;
		revOn_.store(r.on, std::memory_order_relaxed);
		revEngine_.store(static_cast<float>(r.engineIndex()), std::memory_order_relaxed);
		echoOn_.store(e.on, std::memory_order_relaxed);
		echoEngine_.store(static_cast<float>(e.engineIndex()), std::memory_order_relaxed);
		for (int k = 1; k < kSlots; k++) {
			float* a = sharedReverbValue(r, k);
			float* b = sharedEchoValue(e, k);
			revVal_[k].store(a ? *a : 0.f, std::memory_order_relaxed);
			echoVal_[k].store(b ? *b : 0.f, std::memory_order_relaxed);
		}
		state_[0].store(static_cast<uint8_t>(revState), std::memory_order_relaxed);
		state_[1].store(static_cast<uint8_t>(echoState), std::memory_order_relaxed);
		stamp_.store(frame, std::memory_order_release);
	}
	/// Core: the turns left since the last call, one role at a time: `fn(role,
	/// delta, fine)`. Returns how many roles had one.
	template <class Fn>
	int drain(Fn fn) {
		int n = 0;
		for (int r = 0; r < kSharedFxRoles; r++) {
			int c = coarse_[r].exchange(0, std::memory_order_acq_rel);
			int f = fine_[r].exchange(0, std::memory_order_acq_rel);
			if (c != 0) {
				fn(r, c, false);
				n++;
			}
			if (f != 0) {
				fn(r, f, true);
				n++;
			}
		}
		return n;
	}
	/// True when some machine left a turn (Core: before its Undo).
	bool pending() const {
		for (int r = 0; r < kSharedFxRoles; r++)
			if (coarse_[r].load(std::memory_order_relaxed) != 0 || fine_[r].load(std::memory_order_relaxed) != 0)
				return true;
		return false;
	}
	/// Core leaves (its destructor, a second Core): nobody answers.
	void gone() { stamp_.store(INT64_MIN, std::memory_order_release); }

	// --- the machines ---
	/// A Push Core published within `window` frames of `frame`.
	bool present(int64_t frame, int64_t window = 24000) const {
		int64_t s = stamp_.load(std::memory_order_acquire);
		return s != INT64_MIN && frame - s <= window && frame - s >= -window;
	}
	/// What Core published, as two sets (the other settings at their defaults).
	void read(sfx::ReverbSet& rv, sfx::EchoSet& ec) const {
		rv = sfx::ReverbSet();
		ec = sfx::EchoSet();
		rv.on = revOn_.load(std::memory_order_relaxed);
		rv.engine = revEngine_.load(std::memory_order_relaxed);
		ec.on = echoOn_.load(std::memory_order_relaxed);
		ec.engine = echoEngine_.load(std::memory_order_relaxed);
		for (int k = 1; k < kSlots; k++) {
			if (float* a = sharedReverbValue(rv, k))
				*a = revVal_[k].load(std::memory_order_relaxed);
			if (float* b = sharedEchoValue(ec, k))
				*b = echoVal_[k].load(std::memory_order_relaxed);
		}
	}
	int state(int bus) const { return state_[bus <= 0 ? 0 : 1].load(std::memory_order_relaxed); }
	/// A machine turns a role (Core applies it at its next sample).
	void turn(int role, int delta, bool fine) {
		if (role < 0 || role >= kSharedFxRoles || delta == 0)
			return;
		(fine ? fine_ : coarse_)[role].fetch_add(delta, std::memory_order_acq_rel);
	}

private:
	qt::Stamp stamp_{INT64_MIN};
	int64_t lastPublish_ = INT64_MIN;  // Core's own
	std::atomic<float> revOn_{0.f}, revEngine_{1.f}, echoOn_{0.f}, echoEngine_{1.f};
	std::atomic<float> revVal_[kSlots] = {}, echoVal_[kSlots] = {};
	std::atomic<uint8_t> state_[2] = {{0}, {0}};
	std::atomic<int> coarse_[kSharedFxRoles] = {}, fine_[kSharedFxRoles] = {};
};

/// The link of the rack (one plugin, one table).
inline SharedFxLink& sharedFxLink() {
	static SharedFxLink l;
	return l;
}

// --- the page --------------------------------------------------------------------------
struct SharedFxPage {
	bool shown = false;
	// What a turn changed, until Core publishes it (the page shows it at once).
	sfx::ReverbSet rvSeen;
	sfx::EchoSet ecSeen;
	int64_t seenAt = INT64_MIN;  // the frame of the last turn

	bool open() const { return shown; }
	void show() { shown = true; }
	void close() { shown = false; }

	/// The two sets to show at `frame`: Core's, or the page's guess right after a turn.
	void sets(const SharedFxLink& link, int64_t frame, sfx::ReverbSet& rv, sfx::EchoSet& ec) const {
		if (seenAt != INT64_MIN && frame - seenAt >= 0 && frame - seenAt < 4 * SharedFxLink::kPublishEvery) {
			rv = rvSeen;
			ec = ecSeen;
			return;
		}
		link.read(rv, ec);
	}

	/// Blocks 3-4 of line 1 as one text.
	static void wide(Canvas& c, const char* text) {
		char b[2 * push::kDisplayBlockWidth + 1];
		std::snprintf(b, sizeof(b), "%s", text);
		c.setBlock(0, 2, b);
		c.setBlock(0, 3, std::strlen(b) > static_cast<size_t>(push::kDisplayBlockWidth) ? b + push::kDisplayBlockWidth : "");
	}
	/// Lines 1-3 (0-2): the header, the names, the values.
	void draw(Canvas& c, const SharedFxLink& link, int64_t frame, const char* machine) const {
		if (!shown)
			return;
		for (int l = 0; l < 3; l++)
			c.setLine(l, "");
		char where[24];
		std::snprintf(where, sizeof(where), "FX:%s", kSharedFxPageName);
		header(c, machine, "", where);
		if (!link.present(frame)) {
			wide(c, kSharedFxNoCore);
			for (int r = 0; r < kSharedFxRoles; r++) {
				c.setColumnAsIs(1, r, kSharedFxRoleNames[r]);  // (corr2 fusion) as named on Core
				c.setColumn(2, r, "--");
			}
			return;
		}
		char st[48];
		std::snprintf(st, sizeof(st), "%s RV:%s EC:%s", kSharedFxShared, kSharedFxStateNames[link.state(0) % kSharedFxStates],
		              kSharedFxStateNames[link.state(1) % kSharedFxStates]);
		wide(c, st);
		sfx::ReverbSet rv;
		sfx::EchoSet ec;
		sets(link, frame, rv, ec);
		char nm[24], val[24];
		for (int r = 0; r < kSharedFxRoles; r++) {
			sharedFxColumn(rv, ec, r, nm, sizeof(nm), val, sizeof(val));
			nm[push::kDisplayColumnWidth] = 0;
			val[push::kDisplayColumnWidth] = 0;
			c.setColumnAsIs(1, r, nm);  // (corr2 fusion) the bus's own settings, as named on Core
			c.setColumn(2, r, val);
		}
	}

	/// Encoder `enc` turned by `delta` (Shift: `fine`) at `frame`. True: a turn
	/// was left for Core; `said` = the two-second message.
	bool turn(SharedFxLink& link, int64_t frame, int enc, int delta, bool fine, char* said, size_t n) {
		if (n)
			said[0] = 0;
		if (!shown || delta == 0 || enc < 0 || enc >= kSharedFxRoles)
			return false;
		if (!link.present(frame)) {
			std::snprintf(said, n, "CORE FX: %s", kSharedFxNoCore);
			return false;
		}
		sfx::ReverbSet rv;
		sfx::EchoSet ec;
		sets(link, frame, rv, ec);
		int bus = sharedFxBus(enc);
		int e = bus == 0 ? rv.engineIndex() : ec.engineIndex();
		if (sharedFxSlot(enc, e) < 0) {
			std::snprintf(said, n, "%s: %s has none", kSharedFxRoleNames[enc], bus == 0 ? sfx::kReverbEngineNames[e] : sfx::kEchoEngineNames[e]);
			return false;
		}
		link.turn(enc, delta, fine);
		sharedFxTurn(rv, ec, enc, delta, fine);  // the guess, until Core publishes
		rvSeen = rv;
		ecSeen = ec;
		seenAt = frame;
		char nm[24], val[24];
		sharedFxColumn(rv, ec, enc, nm, sizeof(nm), val, sizeof(val));
		std::snprintf(said, n, "CORE %s %s: %s  (%s)", bus == 0 ? "REVERB" : "ECHO", nm, val, kSharedFxShared);
		return true;
	}

	// --- (fx2) the panel's editor (facades/Editor.hpp: a page kept shown) ---
	/// Role `role` as a cell at `frame` (Core's values, or the guess just after a turn).
	void cell(const SharedFxLink& link, int64_t frame, int role, SharedFxCell& out) const {
		sfx::ReverbSet rv;
		sfx::EchoSet ec;
		bool present = link.present(frame);
		if (present)
			sets(link, frame, rv, ec);
		sharedFxCellOf(rv, ec, role, present, out);
	}
	/// The words of value `v` of a role (the list of a cell).
	void textAt(const SharedFxLink& link, int64_t frame, int role, float v, char* out, size_t n) const {
		sfx::ReverbSet rv;
		sfx::EchoSet ec;
		sets(link, frame, rv, ec);
		sharedFxTextAt(rv, ec, role, v, out, n);
	}
	/// Role `role` set to `target` (a list: a position): the turns that bring
	/// it there, left for Core. True: something was asked.
	bool setTo(SharedFxLink& link, int64_t frame, int role, float target) {
		if (!link.present(frame) || role < 0 || role >= kSharedFxRoles)
			return false;
		sfx::ReverbSet rv;
		sfx::EchoSet ec;
		sets(link, frame, rv, ec);
		int coarse, fine;
		if (!sharedFxTurnsTo(rv, ec, role, target, coarse, fine))
			return false;
		if (coarse) {
			link.turn(role, coarse, false);
			sharedFxTurn(rv, ec, role, coarse, false);
		}
		if (fine) {
			link.turn(role, fine, true);
			sharedFxTurn(rv, ec, role, fine, true);
		}
		rvSeen = rv;
		ecSeen = ec;
		seenAt = frame;
		return true;
	}
	/// A drag or the wheel: `delta` steps as Core's encoder (Shift: `fine`).
	bool nudge(SharedFxLink& link, int64_t frame, int role, int delta, bool fine) {
		char said[64];
		bool was = shown;
		shown = true;
		bool r = turn(link, frame, role, delta, fine, said, sizeof(said));
		shown = was;
		return r;
	}
};

/// Core's side in one call (PushCore.cpp, the primary, at every sample): the
/// turns of the machines applied to its settings, then published. True: its
/// settings moved (Core keeps an Undo entry before, `before()` once).
template <class Before>
inline bool sharedFxService(SharedFxLink& link, int64_t frame, sfx::ReverbSet& rv, sfx::EchoSet& ec, int revState, int echoState, Before before) {
	bool moved = false;
	if (link.pending()) {
		before();
		link.drain([&](int role, int delta, bool fine) { moved |= sharedFxTurn(rv, ec, role, delta, fine); });
	}
	link.publish(frame, rv, ec, revState, echoState, moved);
	return moved;
}

}  // namespace core
