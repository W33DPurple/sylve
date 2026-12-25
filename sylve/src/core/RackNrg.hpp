#pragma once
// (2026-11-12, final, socle_jeu) What a machine needs to take the rack's
// ENERGY and FILL of the Session page, the same way on every machine (the
// charter, § live 5: "RACK NRG (MACHINE) decides what the rack ENERGY does,
// OFF by default"). Pure C++17 (tests/test_final_socle_jeu_fill.cpp).
//
// What the socle gives (core/Instrument.hpp), on the audio thread:
//   virtual void onRackEnergy(float offset)  the rack ENERGY moved: -1..+1, 0 = neutral
//   virtual void onRackFill(bool on)         the rack FILL (Session: Accent held), true while held
//   float rackEnergyNow() const               the last rack ENERGY (for a machine that reads it
//                                             in processAudio instead of overriding)
//   bool  rackFillNow() const                 the rack FILL now
// The rack FILL is let go by itself when the Push is unplugged with Accent
// held (core/PushIO.hpp: everything held is released).
//
// What a machine adds (BRUME, ORAGE, FORET, CHANT, ROSEE), with RackNrg below:
//   1. a member `core::RackNrg rackNrg;` in its state (in its Undo, not in its scenes);
//   2. on its MACHINE page an encoder "RackNrg": rackNrg.turn(delta), rackNrg.name();
//   3. in the patch: key "rackNrg" <- rackNrg.mode; on load, key absent =
//      rackNrg.loadOld(theModeItHadBefore) (FORET, CHANT, ROSEE, BRUME always added
//      the rack ENERGY: RN_ENERGY; a new module starts OFF, the charter's default);
//   4. its energy = rackNrg.energy(ownEnergy, rackEnergyNow()) (or its own use of
//      rackNrg.mode for a MORPH / DEPTH of its own).
//   5. onRackFill(on): its own FILL while `on` (as Shift + Accent does on it).
#include <atomic>
#include <cstdio>

namespace core {

/// (lot 0812B, D3) The rack's reach of its ENERGY, one gesture for the whole
/// rack (Push Core: Volume > MIX 1/3, encoder 4 "RACK NRG"; saved in Core's
/// patch, absent = EACH):
///   EACH  each machine as its own RackNrg says (as before);
///   ALL   every machine follows: one set to OFF takes it as its ENERGY;
///   NONE  the rack ENERGY reaches no machine (Instrument gives them 0).
/// Since this lot every new machine follows (CANOPEE and ROSEE were OFF;
/// FORET, CHANT, ORAGE always followed, RACINE / SPORE ENERGY, BRUME SOFT).
enum Reach { REACH_EACH, REACH_ALL, REACH_NONE, kReaches };
constexpr const char* kReachNames[kReaches] = {"EACH", "ALL", "NONE"};
inline std::atomic<int>& rackReach() {
	static std::atomic<int> r{REACH_EACH};
	return r;
}
/// A machine's RackNrg mode as it plays: `own`, or `follow` when it is `off`
/// and the rack says ALL.
inline int reachMode(int own, int off, int follow) {
	return own == off && rackReach().load(std::memory_order_relaxed) == REACH_ALL ? follow : own;
}
/// The rack ENERGY a machine is told (NONE: 0).
inline float reachEnergy(float e) { return rackReach().load(std::memory_order_relaxed) == REACH_NONE ? 0.f : e; }

struct RackNrg {
	/// OFF: the rack ENERGY does nothing here. ENERGY: it is added to the
	/// machine's own ENERGY. OWN: the machine's own use (MORPH, DEPTH...: it
	/// names it with ownName).
	enum Mode { RN_OFF, RN_ENERGY, RN_OWN, kModes };
	int mode = RN_OFF;            // a new module: OFF (the charter)
	int modes = 2;                // 3 when the machine has a use of its own
	const char* ownName = "OWN";  // "MORPH", "DEPTH", "A<>B"...

	static constexpr const char* kNames[kModes] = {"OFF", "ENERGY", "OWN"};
	const char* name() const { return mode == RN_OWN ? ownName : kNames[mode < 0 || mode >= kModes ? 0 : mode]; }
	/// One position a detent.
	void turn(int delta) {
		int d = delta > 0 ? 1 : (delta < 0 ? -1 : 0);
		int m = mode + d;
		mode = m < 0 ? 0 : (m >= modes ? modes - 1 : m);
	}
	/// A patch saved before RACK NRG: the mode it played with then.
	void loadOld(int before) { mode = before < 0 || before >= modes ? RN_OFF : before; }
	/// A value saved (out of range: OFF).
	void load(int saved) { mode = saved < 0 || saved >= modes ? RN_OFF : saved; }
	/// The machine's ENERGY with the rack's (-1..1 offset), 0..1.
	float energy(float own, float rack) const {
		float e = mode == RN_ENERGY ? own + rack : own;
		return e < 0.f ? 0.f : (e > 1.f ? 1.f : e);
	}
	/// The rack ENERGY as this machine's own use sees it (0 unless OWN).
	float ownAmount(float rack) const { return mode == RN_OWN ? rack : 0.f; }
};

}  // namespace core
