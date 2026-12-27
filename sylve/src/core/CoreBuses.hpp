#pragma once
// (2026-11-22, console) CORE BUSES: the page right after a machine's
// REVERB/ECHO/DUCK (its sends), in place of CORE FX. Pure C++17, no Rack
// (tests/test_console_buses.cpp).
//
// The FX tab of a machine showed three reverbs and three echoes: the machine's
// own (FORET, CANOPEE, ROSEE: OWN ECHO, OWN VERB), its sends to Core's buses
// (REVERB/ECHO/DUCK) and CORE FX, a copy of the settings of Core's reverb and
// echo. CORE FX is gone: this page is the shortcut to the buses themselves,
// the same four on every machine, what each one is and how loud it comes back.
//
//   enc  1-4  A B C D   the TYPE of each bus (A REVERB = the 224 by default, B
//                       ECHO, C GRAINS, D SHIMMER; OFF, every engine)
//        5-8  RET A-D   the level of its return (Core's RETURN knobs)
//
// These are Core's real settings, for the whole rack (the page says so); the
// settings of a type (DECAY, TIME ...) are Core's: Volume > Device > BUSES.
//
// The path (BusesLink, one table for the plugin, as core/SharedFxPage.hpp):
//   Core (the primary)  every 64 samples publishes each bus's TYPE, its return
//                       and its state; at every sample takes the turns the
//                       machines left and applies them (with its Undo).
//   machine             reads what Core published (atomics: no lock, no
//                       allocation) and leaves its turns.
#include "Quantum.hpp"
#include "SharedFx.hpp"
#include "SharedFxPage.hpp"
#include "Shared.hpp"
#include "Tabs.hpp"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

constexpr const char* kCoreBusesPageName = "CORE BUSES";
constexpr int kCoreBusRoles = 8;  // TYPE A-D, RET A-D
/// The bus of a role (0 = A) and whether it is a TYPE (else a return).
constexpr int coreBusOf(int role) { return role & 3; }
constexpr bool coreBusIsType(int role) { return role >= 0 && role < 4; }

/// A return knob (0..1) in dB, as Core's console writes it (gain = knob²).
inline void coreReturnText(float knob, char* out, size_t n) {
	float g = knob <= 0.f ? 0.f : knob * knob;
	if (g <= 0.0001f)
		std::snprintf(out, n, "-inf");
	else
		std::snprintf(out, n, "%+.1fdB", 20.f * std::log10(g));
}

/// What a cell of CORE BUSES shows (the panel's editor, core/Editor.hpp EP_COREFX).
using CoreBusCell = SharedFxCell;

struct BusesLink {
	static constexpr int kPublishEvery = 64;  // samples

	// --- Core ---
	void publish(int64_t frame, const int* type, const float* ret, const int* state, bool force = false) {
		if (!force && lastPublish_ != INT64_MIN && frame >= lastPublish_ && frame - lastPublish_ < kPublishEvery)
			return;
		lastPublish_ = frame;
		for (int b = 0; b < 4; b++) {
			type_[b].store(sfx::clampBusType(type[b]), std::memory_order_relaxed);
			ret_[b].store(ret[b], std::memory_order_relaxed);
			state_[b].store(static_cast<uint8_t>(state[b]), std::memory_order_relaxed);
		}
		stamp_.store(frame, std::memory_order_release);
	}
	/// Does publish() write at `frame`?
	bool due(int64_t frame) const {
		return lastPublish_ == INT64_MIN || frame < lastPublish_ || frame - lastPublish_ >= kPublishEvery;
	}
	bool pending() const {
		for (int r = 0; r < kCoreBusRoles; r++)
			if (coarse_[r].load(std::memory_order_relaxed) != 0 || fine_[r].load(std::memory_order_relaxed) != 0)
				return true;
		return false;
	}
	/// Core: the turns left since the last call, `fn(role, delta, fine)`.
	template <class Fn>
	int drain(Fn fn) {
		int n = 0;
		for (int r = 0; r < kCoreBusRoles; r++) {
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
	void gone() { stamp_.store(INT64_MIN, std::memory_order_release); }
	/// Core: a value put back by a machine (its Undo), `fn(role, value)`.
	template <class Fn>
	bool drainSets(Fn fn) {
		bool any = false;
		for (int r = 0; r < kCoreBusRoles; r++) {
			if (set_[r].load(std::memory_order_relaxed) < 0.f)
				continue;
			const float v = set_[r].exchange(-1.f, std::memory_order_acq_rel);
			if (v >= 0.f)
				fn(r, v), any = true;
		}
		return any;
	}

	// --- the machines ---
	bool present(int64_t frame, int64_t window = 24000) const {
		int64_t s = stamp_.load(std::memory_order_acquire);
		return s != INT64_MIN && frame - s <= window && frame - s >= -window;
	}
	int type(int bus) const { return type_[bus & 3].load(std::memory_order_relaxed); }
	float ret(int bus) const { return ret_[bus & 3].load(std::memory_order_relaxed); }
	int state(int bus) const { return state_[bus & 3].load(std::memory_order_relaxed); }
	void turn(int role, int delta, bool fine) {
		if (role < 0 || role >= kCoreBusRoles || delta == 0)
			return;
		(fine ? fine_ : coarse_)[role].fetch_add(delta, std::memory_order_acq_rel);
	}
	/// `role` at a value: a type (its number) or a return (0..1).
	void set(int role, float v) {
		if (role >= 0 && role < kCoreBusRoles)
			set_[role].store(v < 0.f ? 0.f : v, std::memory_order_release);
	}

private:
	qt::Stamp stamp_{INT64_MIN};
	int64_t lastPublish_ = INT64_MIN;  // Core's own
	std::atomic<int> type_[4] = {{1}, {11}, {17}, {4}};
	std::atomic<float> ret_[4] = {{0.875f}, {0.875f}, {0.875f}, {0.875f}};
	std::atomic<uint8_t> state_[4] = {{0}, {0}, {0}, {0}};
	std::atomic<int> coarse_[kCoreBusRoles] = {}, fine_[kCoreBusRoles] = {};
	std::atomic<float> set_[kCoreBusRoles] = {{-1.f}, {-1.f}, {-1.f}, {-1.f}, {-1.f}, {-1.f}, {-1.f}, {-1.f}};
};

inline BusesLink& busesLink() {
	static BusesLink l;
	return l;
}

/// What the page knows of the four buses (Core's, or its guess just after a turn).
struct CoreBusView {
	int type[4] = {1, 11, 17, 4};
	float ret[4] = {0.875f, 0.875f, 0.875f, 0.875f};
	/// A turn of `role` as Core applies it: TYPE one position a step, a return 2 % (Shift a tenth).
	bool apply(int role, int delta, bool fine) {
		if (role < 0 || role >= kCoreBusRoles || delta == 0)
			return false;
		int b = coreBusOf(role);
		if (coreBusIsType(role)) {
			int t = sfx::busTypeStep(type[b], delta, fine);  // (lot2012 reverbes) as Core walks them
			if (t == type[b])
				return false;
			type[b] = t;
			return true;
		}
		float v = ret[b] + 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		if (v == ret[b])
			return false;
		ret[b] = v;
		return true;
	}
	void column(int role, char* name, size_t ns, char* value, size_t vs) const {
		int b = coreBusOf(role);
		if (coreBusIsType(role)) {
			sfx::busLabel(name, ns, b, type[b]);
			std::snprintf(value, vs, "%s", sfx::kBusTypeList[sfx::clampBusType(type[b])].name);
		}
		else {
			std::snprintf(name, ns, "RET %c", 'A' + b);
			coreReturnText(ret[b], value, vs);
		}
	}
};

struct BusesPage {
	bool shown = false;
	CoreBusView seen;
	int64_t seenAt = INT64_MIN;
	// (jeu, 25/12) One gesture back, on this page: Undo there took the machine's last one and the bus stayed.
	CoreBusView was;
	bool kept = false, undone = false;
	double keptAt = 0.0;

	bool open() const { return shown; }
	void show() { shown = true; }
	void close() { shown = kept = false; }
	/// Undo (Shift: again) of the turns made here; false = none, the machine's.
	bool undo(BusesLink& link, int64_t frame, bool again, char* said, size_t n) {
		if (!shown || !kept || again != undone || !link.present(frame))
			return false;
		const CoreBusView now = view(link, frame);
		int moved = 0, last = 0;
		for (int b = 0; b < 4; b++) {
			if (now.type[b] != was.type[b])
				link.set(b, static_cast<float>(was.type[b])), moved++, last = b;
			if (now.ret[b] != was.ret[b])
				link.set(4 + b, was.ret[b]), moved++, last = 4 + b;
		}
		char nm[24], val[24];
		was.column(last, nm, sizeof(nm), val, sizeof(val));
		if (moved == 1)
			std::snprintf(said, n, "%s: %s %c = %s", again ? "REDO" : "UNDO", coreBusIsType(last) ? "BUS" : "RET", 'A' + coreBusOf(last), val);
		else
			std::snprintf(said, n, "%s: %d settings of the buses", again ? "REDO" : "UNDO", moved);
		seen = was;
		seenAt = frame;
		was = now;
		undone = !undone;
		keptAt = -1e9;  // a turn right after is a gesture of its own
		return true;
	}

	CoreBusView view(const BusesLink& link, int64_t frame) const {
		if (seenAt != INT64_MIN && frame - seenAt >= 0 && frame - seenAt < 4 * BusesLink::kPublishEvery)
			return seen;
		CoreBusView v;
		for (int b = 0; b < 4; b++) {
			v.type[b] = link.type(b);
			v.ret[b] = link.ret(b);
		}
		return v;
	}
	/// Lines 1-3 (0-2).
	void draw(Canvas& c, const BusesLink& link, int64_t frame, const char* machine) const {
		if (!shown)
			return;
		for (int l = 0; l < 3; l++)
			c.setLine(l, "");
		char where[24];
		std::snprintf(where, sizeof(where), "FX:%s", kCoreBusesPageName);
		header(c, machine, "", where);
		if (!link.present(frame)) {
			SharedFxPage::wide(c, kSharedFxNoCore);
			for (int r = 0; r < kCoreBusRoles; r++) {
				char nm[16];
				if (coreBusIsType(r))
					std::snprintf(nm, sizeof(nm), "BUS %c", 'A' + r);
				else
					std::snprintf(nm, sizeof(nm), "RET %c", 'A' + coreBusOf(r));
				c.setColumn(1, r, nm);
				c.setColumn(2, r, "--");
			}
			return;
		}
		SharedFxPage::wide(c, "all machines  set: Volume>Dev");
		CoreBusView v = view(link, frame);
		char nm[24], val[24];
		for (int r = 0; r < kCoreBusRoles; r++) {
			v.column(r, nm, sizeof(nm), val, sizeof(val));
			nm[push::kDisplayColumnWidth] = 0;
			val[push::kDisplayColumnWidth] = 0;
			c.setColumn(1, r, nm);
			c.setColumn(2, r, val);
		}
	}
	/// Encoder `enc` turned (Shift: `fine`). True: a turn was left for Core.
	bool turn(BusesLink& link, int64_t frame, double clock, int enc, int delta, bool fine, char* said, size_t n) {
		if (n)
			said[0] = 0;
		if (!shown || delta == 0 || enc < 0 || enc >= kCoreBusRoles)
			return false;
		if (!link.present(frame)) {
			std::snprintf(said, n, "%s: %s", kCoreBusesPageName, kSharedFxNoCore);
			return false;
		}
		CoreBusView v = view(link, frame);
		// TYPE: one position a detent (a fast turn moves a few).
		int d = coreBusIsType(enc) ? (delta > 0 ? 1 : -1) * (std::abs(delta) > 3 ? 3 : std::abs(delta)) : delta;
		const CoreBusView before = v;
		if (!v.apply(enc, d, fine))
			return false;
		if (!kept || undone || clock - keptAt > 1.2)
			was = before, kept = true, undone = false;
		keptAt = clock;
		link.turn(enc, d, fine);
		seen = v;
		seenAt = frame;
		char nm[24], val[24];
		v.column(enc, nm, sizeof(nm), val, sizeof(val));
		int b = coreBusOf(enc);
		if (coreBusIsType(enc))
			std::snprintf(said, n, "CORE BUS %c: %s  (all machines; its settings: Volume > Device > BUSES)", 'A' + b, val);
		else
			std::snprintf(said, n, "CORE RETURN %c (%s): %s  (all machines)", 'A' + b, sfx::busWordOf(v.type[b]), val);
		return true;
	}

	// --- the panel's editor (facades/Editor.hpp) ---
	void cell(const BusesLink& link, int64_t frame, int role, CoreBusCell& out) const {
		out = CoreBusCell();
		out.present = link.present(frame);
		if (role < 0 || role >= kCoreBusRoles)
			return;
		CoreBusView v = view(link, frame);
		v.column(role, out.name, sizeof(out.name), out.value, sizeof(out.value));
		if (!out.present) {
			std::snprintf(out.value, sizeof(out.value), "--");
			out.none = true;
			return;
		}
		int b = coreBusOf(role);
		if (coreBusIsType(role)) {
			out.list = true;
			out.positions = sfx::kBusTypes;  // (lot2012 reverbes) places of kBusTypeOrder
			out.value01 = static_cast<float>(sfx::busTypeRank(v.type[b]));
			static const int kDef[4] = {1, 11, 17, 4};
			out.def = static_cast<float>(sfx::busTypeRank(kDef[b]));
		}
		else {
			out.value01 = v.ret[b];
			out.def = 0.875f;
		}
	}
	void textAt(const BusesLink& link, int64_t frame, int role, float v, char* out, size_t n) const {
		if (n)
			out[0] = 0;
		if (role < 0 || role >= kCoreBusRoles)
			return;
		CoreBusView w = view(link, frame);
		int b = coreBusOf(role);
		if (coreBusIsType(role))
			w.type[b] = sfx::busTypeAtRank(static_cast<int>(std::lround(v)));
		else
			w.ret[b] = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		char nm[24];
		w.column(role, nm, sizeof(nm), out, n);
	}
	bool setTo(BusesLink& link, int64_t frame, int role, float target) {
		if (!link.present(frame) || role < 0 || role >= kCoreBusRoles || !std::isfinite(target))
			return false;
		CoreBusView v = view(link, frame);
		int b = coreBusOf(role);
		int coarse = 0, fine = 0;
		if (coreBusIsType(role))
			coarse = sfx::busTypeRank(sfx::busTypeAtRank(static_cast<int>(std::lround(target)))) - sfx::busTypeRank(v.type[b]);
		else {
			float t = target < 0.f ? 0.f : (target > 1.f ? 1.f : target);
			float d = t - v.ret[b];
			coarse = static_cast<int>(d / 0.02f);
			fine = static_cast<int>(std::lround((d - coarse * 0.02f) / 0.002f));
		}
		if (!coarse && !fine)
			return false;
		if (coarse) {
			link.turn(role, coarse, false);
			v.apply(role, coarse, false);
		}
		if (fine) {
			link.turn(role, fine, true);
			v.apply(role, fine, true);
		}
		seen = v;
		seenAt = frame;
		return true;
	}
	bool nudge(BusesLink& link, int64_t frame, int role, int delta, bool fine) {
		char said[128];
		bool was = shown;
		shown = true;
		bool r = turn(link, frame, 0.0, role, delta, fine, said, sizeof(said));
		shown = was;
		return r;
	}
};

/// Core's side in one call (the primary, every sample): the machines' turns
/// applied by `apply(role, delta, fine)` (Core keeps one Undo entry before,
/// `before()`), then the four buses published.
template <class Before, class Apply>
inline bool busesService(BusesLink& link, int64_t frame, const int* type, const float* ret, const int* state, Before before, Apply apply) {
	bool moved = false;
	if (link.pending()) {
		before();
		link.drain([&](int role, int delta, bool fine) { moved |= apply(role, delta, fine); });
	}
	if (!moved)
		link.publish(frame, type, ret, state, false);
	return moved;
}

}  // namespace core
