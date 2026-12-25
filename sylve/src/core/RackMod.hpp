#pragma once
// (2026-11-12, final, socle_jeu) The modulation sources of the whole rack,
// read by the routes of MOD of every machine with no cable: the rack's LFO
// (set in Push Core: its rate, shape, sync) and the kick follower (the
// envelope of the side-chain bus, core/Sidechain.hpp, read only: Core copies
// it here at every sample). Pure C++17, atomics only.
//
//   Core, every sample:   core::RackMod::get().publish(lfo, kick);
//   a route, any time:    core::RackMod::get().lfo.load(...)  (ModIn::routeOffset does it)
//
// Nothing changes for a machine until one of its routes chooses one of them
// (MOD held + pad 7 / 8 of the top row, or the panel's menu): see
// core/ModIn.hpp, MSRC_RACK_LFO and MSRC_KICK.
//
// (2026-11-14, r2) More, for the common sources of the routes (core/ModIn.hpp
// ModSources): the value of each rack macro (Core, with its RACK LFO when one
// animates it), and what each of the eight machines publishes of itself (its
// modulation envelope and its LFO 2, Instrument::process()), for the routes
// of the others ("another machine").
#include "Quantum.hpp"
#include "SpscQueue.hpp"

#include <atomic>
#include <cctype>
#include <cstdint>
#include <cstring>

namespace core {

/// (2026-11-14, r2) The machines that publish on the rack bus, by their place.
// (v2-spore) SPORE the ninth, after RECOLTE (its place = its cell on the voice bus).
// (v6 console) FRICHE, POLLEN, SOURCE and LIANE after SPORE (nothing saves a
// place: the routes keep their sources by key, core/ModIn.hpp puts theirs
// after SEVE's; Push Core's channels home only the first eight).
// (corr flux F13, analyse finale G42) EPINE and GRAINE after LIANE: their ENV,
// their LFO 2 and their sound on the rack bus and the voice bus, for the routes
// (LINK) and SEVE's FOLLOW of the others (the sources after LIANE's).
// (corrmod) ATELIER and LISIERE after GRAINE (their sources at the end of the list, core/ModIn.hpp).
constexpr int kRackMachines = 17;
constexpr int kRackMachinesV6 = 15;  // the fifteen of before (SEVE's FOLLOW list: a Rack param, its places stay)
constexpr int kRackMachinesV3 = 9;  // the nine of before (their sources come before SEVE's)
constexpr const char* kRackMachineKeys[kRackMachines] = {"FORET",   "RACINE", "CANOPEE", "CHANT",  "ROSEE", "BRUME", "ORAGE", "RECOLTE",
                                                         "SPORE",   "FRICHE", "POLLEN",  "SOURCE", "LIANE", "EPINE", "GRAINE", "ATELIER", "LISIERE"};
constexpr const char* kRackMachineTags[kRackMachines] = {"FOR", "RAC", "CAN", "CHA", "ROS", "BRU", "ORA", "REC",
                                                         "SPO", "FRI", "POL", "SRC", "LIA", "EPI", "GRA", "ATE", "LIS"};
/// The place of a machine by its Push name ("Racine", "CHANT JUNO"...), -1 = none.
inline int rackMachineSlot(const char* pushName) {
	if (!pushName)
		return -1;
	for (int k = 0; k < kRackMachines; k++) {
		const char* key = kRackMachineKeys[k];
		size_t n = std::strlen(key), i = 0;
		while (i < n && pushName[i] && std::toupper(static_cast<unsigned char>(pushName[i])) == key[i])
			i++;
		if (i == n)
			return k;
	}
	return -1;
}
constexpr int kRackMacroValues = 8;  // = core::kRackMacros (RackMacro.hpp)
/// (v3 SEVE) The eight sources of SEVE, the global modulation (machines/seve/):
/// what each gives now, for the routes of every machine (MSRC_SEVE1..8).
/// (app_seve) sixteen: 9-16 are sources of their own at the end of the list
/// (core/ModIn.hpp seveSource / seveOf).
constexpr int kSeveSourcesV3 = 8;  // the eight of before: their numbers stay
constexpr int kSeveSources = 16;
/// (corr flux F18, T54) What LUCIOLE hears, for the routes and SEVE's FOLLOW
/// (0..1, the CV outputs' values without their thresholds).
enum LucioleValue { LU_KICK, LU_CAISSE, LU_CHARLEY, LU_SUB, LU_GRAVE, LU_MEDIUM, LU_AIGU, LU_BRILL, LU_MONTEE, LU_DROP, kLucioleValues };

struct RackMod {
	qt::Timed<float> lfo{0.f};   // -1..1, the rack's LFO
	qt::Timed<float> kick{0.f};  // 0..1, the kick follower (1 = the hit)
	// (2026-11-14, r2)
	qt::Timed<float> macro[kRackMacroValues] = {};  // 0..1, each rack macro as it plays
	qt::Timed<float> env[kRackMachines] = {};       // 0..1, each machine's modulation envelope
	qt::Timed<float> mlfo[kRackMachines] = {};      // -1..1, each machine's LFO 2
	// (corr2 flux F3, G30) One more at each sample a machine publishes: a machine
	// bypassed (its process not called) leaves its last values; the routes of
	// the others ramp them to 0 once it stands still (ModSources, as SEVE's).
	qt::Timed<uint32_t> machineBeat[kRackMachines] = {};
	// (v3 SEVE) Each source of SEVE as it plays (-1..1; 0 when no SEVE is in the
	// rack). And its LEARN: the source learning (-1 none) and the SEVE that
	// arms it (module id): the encoder turns of the machine on the Push become
	// routes of that source (Instrument::seveLearnEvent).
	qt::Timed<float> seve[kSeveSources] = {};
	std::atomic<int> seveLearn{-1};
	std::atomic<int64_t> seveLearnOwner{-1};
	qt::Timed<uint32_t> seveTurns{0};  // (corrmod, M12) the turns its LEARN took: SEVE closes it 30 s after the last one
	std::atomic<int64_t> seveOwner{-1};  // the SEVE whose sources are published (the first one)
	// (v6, V3) One more at each sample SEVE publishes: a SEVE bypassed (its
	// process not called) leaves its last values; the routes read 0 once it
	// stands still (ModSources).
	qt::Timed<uint32_t> seveBeat{0};
	// (corr flux F18) LUCIOLE's values, and one more at each sample it publishes
	// (a LUCIOLE bypassed or taken away: its values read 0 half a second later).
	qt::Timed<float> luciole[kLucioleValues] = {};
	qt::Timed<uint32_t> lucioleBeat{0};
	// (chant2) CHANT's FLOW: the draw of its last note, its gate (0..1; at rest with CHANT's own values).
	qt::Timed<float> chantFlow{0.f}, chantFlowGate{0.f};
	void publishLuciole(const float* v) {
		for (int n = 0; n < kLucioleValues; n++)
			luciole[n].store(v[n] < 0.f ? 0.f : (v[n] > 1.f ? 1.f : v[n]), std::memory_order_relaxed);
		lucioleBeat.fetch_add(1, std::memory_order_relaxed);
	}

	/// (r2) Core: macro `n` plays at `v`.
	void publishMacro(int n, float v) {
		if (n >= 0 && n < kRackMacroValues)
			macro[n].store(v < 0.f ? 0.f : (v > 1.f ? 1.f : v), std::memory_order_relaxed);
	}
	/// (r2) A machine (its place, rackMachineSlot): its envelope and its LFO 2.
	void publishMachine(int slot, float e, float l) {
		if (slot < 0 || slot >= kRackMachines)
			return;
		env[slot].store(e < 0.f ? 0.f : (e > 1.f ? 1.f : e), std::memory_order_relaxed);
		mlfo[slot].store(l < -1.f ? -1.f : (l > 1.f ? 1.f : l), std::memory_order_relaxed);
		machineBeat[slot].fetch_add(1, std::memory_order_relaxed);  // (corr2 flux F3)
	}

	/// (v3 SEVE) The SEVE `who` (module id): source `n` at `v`. The first SEVE
	/// of the rack owns the cells (a second one is ignored), as on the voice bus.
	bool publishSeve(int64_t who, int n, float v) {
		int64_t o = seveOwner.load(std::memory_order_relaxed);
		if (o != who) {
			if (o != -1 || !seveOwner.compare_exchange_strong(o, who))
				return false;
		}
		if (n >= 0 && n < kSeveSources)
			seve[n].store(v < -1.f ? -1.f : (v > 1.f ? 1.f : v), std::memory_order_relaxed);
		if (n == 0)
			seveBeat.fetch_add(1, std::memory_order_relaxed);
		return true;
	}
	/// (v3 SEVE) SEVE `who` leaves the rack: its sources at rest, its LEARN off.
	void releaseSeve(int64_t who) {
		int64_t o = who;
		if (seveOwner.compare_exchange_strong(o, -1))
			for (auto& c : seve)
				c.store(0.f, std::memory_order_relaxed);
		o = who;
		if (seveLearnOwner.compare_exchange_strong(o, -1))
			seveLearn.store(-1, std::memory_order_relaxed);
	}
	/// (v3 SEVE) The source that learns now (-1 none).
	int seveLearning() const { return seveLearn.load(std::memory_order_relaxed); }

	void publish(float l, float k) {
		lfo.store(l < -1.f ? -1.f : (l > 1.f ? 1.f : l), std::memory_order_relaxed);
		kick.store(k < 0.f ? 0.f : (k > 1.f ? 1.f : k), std::memory_order_relaxed);
	}
	/// Core removed: both at rest (a route on them then adds nothing).
	void rest() { publish(0.f, 0.f); }

	static RackMod& get() {
		static RackMod m;
		return m;
	}
};

/// (v3 SEVE) A turn of a replica's Device page while SEVE learns: that Rack
/// param becomes a target of SEVE's own (a ParamHandle), its depth the turn.
/// The focused machine posts it (its audio thread), SEVE's panel takes it
/// (the UI thread: a ParamHandle is bound there).
struct SeveLearnTurn {
	int64_t module = -1;
	int param = -1;
	int source = 0;
	int delta = 0;
	bool fine = false;
	bool remove = false;
};
struct SeveLearnBus {
	SpscQueue<SeveLearnTurn, 64> q;
	void post(const SeveLearnTurn& t) { q.push(t); }
	bool take(SeveLearnTurn& t) { return q.pop(t); }
	static SeveLearnBus& get() {
		static SeveLearnBus b;
		return b;
	}
};

}  // namespace core
