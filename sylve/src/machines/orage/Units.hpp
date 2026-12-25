#pragma once
// ORAGE — the units of the controls (2026-11-05, wave 3; rapport_orage #4: "LP
// Range 3.5" says nothing). The controls whose sound has a plain unit show it:
// hertz, seconds, milliseconds, bits, semitones, percent, read from the very
// formulas of the chain (Chain.hpp: expMap, lerpf of the same numbers). The
// others (a drive, a tone, a resonance: no unit a player hears) keep 0.0-10.0.
// Display only: no value, no param, no sound changes. Rack-free.
#include "Fx.hpp"
#include "Params.hpp"

#include <cstdio>

namespace orage {

/// "420Hz", "2.4kHz".
inline void unitHz(float hz, char* out, size_t size) {
	if (hz < 999.5f)
		std::snprintf(out, size, "%dHz", static_cast<int>(hz + 0.5f));
	else
		std::snprintf(out, size, "%.1fkHz", static_cast<double>(hz / 1000.f));
}
/// "1.8s", "12s".
inline void unitSeconds(float s, char* out, size_t size) {
	if (s < 9.95f)
		std::snprintf(out, size, "%.1fs", static_cast<double>(s));
	else
		std::snprintf(out, size, "%ds", static_cast<int>(s + 0.5f));
}
inline void unitMs(float ms, char* out, size_t size) {
	if (ms < 9.95f)
		std::snprintf(out, size, "%.1fms", static_cast<double>(ms));
	else
		std::snprintf(out, size, "%dms", static_cast<int>(ms + 0.5f));
}
inline void unitPercent(float x, char* out, size_t size) { std::snprintf(out, size, "%d%%", static_cast<int>(x * 100.f + 0.5f)); }

/// Control `k` of effect `e` at value `v` (its knob, 0..1) in its unit. False:
/// it has none (the caller writes 0.0-10.0 as before).
inline bool fxUnitText(int e, int k, float v, char* out, size_t size) {
	if (!size)
		return false;
	v = clampf(v, 0.f, 1.f);
	switch (e * kFxParams + k) {
		// FILTERS
		case E_COMB * kFxParams + 0: {  // the comb's note: +-12 semitones around the root of the mood
			int st = static_cast<int>(std::lround(24.f * (v - 0.5f)));
			std::snprintf(out, size, "%+dst", st);
			return true;
		}
		case E_COMB * kFxParams + 1: unitPercent(0.97f * v, out, size); return true;            // feedback
		case E_COMB * kFxParams + 2: unitHz(expMap(1.f - v, 1500.f, 16000.f), out, size); return true;  // the damping's cutoff
		// REPEATS
		case E_GATER * kFxParams + 1: unitPercent(lerpf(0.1f, 0.9f, v), out, size); return true;  // the duty
		// SPACE
		case E_REVERB * kFxParams + 0: unitSeconds(expMap(v, 1.f, 12.f), out, size); return true;
		case E_REVERB * kFxParams + 1: unitHz(expMap(v, 1500.f, 10000.f), out, size); return true;
		case E_DELAY * kFxParams + 1: unitPercent(0.9f * v, out, size); return true;
		case E_DELAY * kFxParams + 2: unitHz(expMap(v, 1500.f, 12000.f), out, size); return true;
		case E_FREEZE * kFxParams + 1: unitHz(expMap(v, 2000.f, 10000.f), out, size); return true;
		case E_FREEZE * kFxParams + 2: unitSeconds(lerpf(1.f, 8.f, v), out, size); return true;  // the release
		case E_SHIMMER * kFxParams + 0: unitSeconds(expMap(v, 2.f, 16.f), out, size); return true;
		case E_SPRING * kFxParams + 0: unitHz(expMap(v, 2000.f, 9000.f), out, size); return true;
		case E_WASH * kFxParams + 0: unitSeconds(expMap(v, 4.f, 35.f), out, size); return true;
		case E_WASH * kFxParams + 1: unitHz(expMap(v, 80.f, 1500.f), out, size); return true;  // its low cut
		case E_WASH * kFxParams + 2: unitHz(expMap(v, 1500.f, 9000.f), out, size); return true;
		case E_ROOM * kFxParams + 0: unitSeconds(expMap(v, 0.6f, 2.5f), out, size); return true;
		case E_ROOM * kFxParams + 1: unitHz(expMap(v, 2000.f, 10000.f), out, size); return true;
		// DESTROY (at full dose: the pad's depth goes there)
		case E_CRUSH * kFxParams + 0: std::snprintf(out, size, "%dbit", static_cast<int>(lerpf(10.f, 2.f, v) + 0.5f)); return true;
		case E_DOWNSMP * kFxParams + 0: unitHz(expMap(v, 12000.f, 500.f), out, size); return true;
		case E_RADIO * kFxParams + 0: unitHz(expMap(v, 500.f, 3000.f), out, size); return true;
		case E_RADIO * kFxParams + 2: std::snprintf(out, size, "%dbit", static_cast<int>(lerpf(12.f, 5.f, v) + 0.5f)); return true;
		// CUTS
		case E_KILLLO * kFxParams + 0: unitHz(expMap(v, 60.f, 600.f), out, size); return true;
		case E_KILLHI * kFxParams + 0: unitHz(expMap(v, 1500.f, 10000.f), out, size); return true;
		case E_SILENCE * kFxParams + 1: unitMs(1000.f * (0.001f + 0.03f * v), out, size); return true;  // its fade
		case E_CLOSE * kFxParams + 0: unitHz(expMap(v, 80.f, 2000.f), out, size); return true;        // the floor
		case E_MONO * kFxParams + 0:  // mono below that, or the whole side at the top
			if (v >= 0.99f)
				std::snprintf(out, size, "ALL");
			else
				unitHz(expMap(v, 80.f, 1500.f), out, size);
			return true;
		case E_GAP * kFxParams + 1: unitMs(1000.f * (0.0005f + 0.02f * v), out, size); return true;
		default: return false;
	}
}

}  // namespace orage
