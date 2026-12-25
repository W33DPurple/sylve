#pragma once
// (2026-11-19, réanalyse 4, perf) A machine's engine asleep in silence.
// Pure C++17, no Rack header (tested in tests/test_perf_r4.cpp).
//
// Measured (tools/perf_r4.cpp rack): the downtempo rack cost 80 % of a core
// with the transport stopped and every machine silent, nearly as much as
// playing (100 %): the reverbs, the filters, the oscillators of the replicas
// went on computing silence. Doze lets an engine skip its samples once its
// output has stayed under `floor` volts for `holdSeconds` while nothing asked
// it to play (`busy`: a gate, a note, something at its input). Asleep, it
// still computes `probeLen` samples every `probeSeconds` (and gives them out):
// a sound that starts on its own (a drone, an echo that rings, a noise turned
// on) wakes it at the next probe. The output it does not compute is under the
// floor anyway (2e-5 V = -114 dBFS for 10 V): the sound is the same.
#include <cmath>

namespace core {

struct Doze {
	float floor = 2e-5f;        // volts: quieter than this = silence
	float holdSeconds = 1.f;    // silent this long (and nothing busy): asleep
	float probeSeconds = 0.1f;  // asleep: a look every ...
	int probeLen = 64;          // ... of this many samples
	bool enabled = true;        // false: always awake (a test, a patch that wants it)

	float quietFor = 0.f, sinceProbe = 0.f;
	int probeLeft = 0;
	bool asleep = false;
	unsigned long long skipped = 0;  // samples not computed (for the measures)

	/// Before a sample: true = compute it (awake, or a probe). `busy`: something
	/// asks the engine to play now (wakes it at once, this sample computed).
	bool run(bool busy, float dt) {
		if (busy || !enabled) {
			asleep = false;
			quietFor = 0.f;
			probeLeft = 0;
			return true;
		}
		if (!asleep)
			return true;
		if (probeLeft > 0) {
			probeLeft--;
			return true;
		}
		sinceProbe += dt;
		if (sinceProbe >= probeSeconds) {
			sinceProbe = 0.f;
			probeLeft = probeLen - 1;
			return true;
		}
		skipped++;
		return false;
	}
	/// After a sample computed: the largest magnitude of what it gave out.
	void heard(float magnitude, float dt) {
		if (!(magnitude <= floor)) {  // NaN counts as sound
			quietFor = 0.f;
			asleep = false;
			probeLeft = 0;
			return;
		}
		quietFor += dt;
		if (!asleep && quietFor >= holdSeconds) {
			asleep = true;
			sinceProbe = 0.f;
			probeLeft = 0;
		}
	}
	void wake() {
		asleep = false;
		quietFor = 0.f;
		probeLeft = 0;
	}
};

/// (corr2 flux F8, G35/U48) Core running keeps a replica awake only when it
/// plays on Core's clock: its own sequencer (`onClock`), a loop or a lane of
/// the Push (`pushPlays`), a pattern of Session (`pattern`). Before: running
/// alone kept every replica awake (MS-20 9.5 % of a core, silent).
inline bool dozeClockWakes(bool running, bool onClock, bool pushPlays, bool pattern) {
	return running && (onClock || pushPlays || pattern);
}

}  // namespace core
