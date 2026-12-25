#pragma once
// Hardware machines played from the Push.
//
// Each machine of the series is a replica that already exists as its own
// plugin, with an engine free of <rack.hpp>. Here it becomes a Push
// instrument in three layers:
//
//   src/machines/<name>/*.hpp        the replica's engine, copied unchanged
//                                    from its plugin (never edited here);
//   src/machines/<name>/Push<X>.hpp  the Push surface: pads, encoders, ticks,
//                                    canvas and audio, pure C++17, so that
//                                    tests/ builds it with the host compiler;
//   src/instruments/<X>.cpp          the Rack module: params, jacks, JSON,
//                                    panel. No musical decision in it.
//
// This file is what the surfaces share: what the module tells them about the
// rack at each call, the clock law, the encoder law, the two-row step bands
// and the stack of held keys.
#include "../core/Shared.hpp"
#include "../push/Push1.hpp"
#include "../theory/Theory.hpp"

namespace machine {

/// What a surface needs to know from Push Core, read by the module from the
/// shared transport and handed over at every call.
struct Context {
	const theory::Scale* scale = &theory::mood(0);
	int root = 0;          // 0 = C
	bool running = false;  // transport
	bool shift = false;
	float swing = 0.f;     // 0..1
};

// --- clock --------------------------------------------------------------------
constexpr int kTicksPerStep = core::kPPQN / 4;  // a sixteenth at 24 ppqn
constexpr int kHalfStep = kTicksPerStep / 2;

/// True on the tick where a sixteenth starts: every sixth tick, the off-beat
/// ones delayed by the global swing (up to half a step), as in the other
/// instruments. `sixteenth` is then its index since the transport started.
/// (corr genres) In eighths (Core's Shift + SWING): core::swingTicks.
inline bool stepStarts(int64_t tick, float swing, int64_t& sixteenth) {
	sixteenth = tick / kTicksPerStep;
	int phase = static_cast<int>(tick % kTicksPerStep);
	int delay = core::swingTicks(sixteenth, swing);
	return phase == delay;
}

// --- pads ---------------------------------------------------------------------
/// Sixteen steps on a band of two pad rows starting on an even row: the upper
/// row is steps 1-8, the lower one 9-16, so a column is the same step in
/// every band of the view.
constexpr int bandStep(int row, int col) { return (1 - (row & 1)) * 8 + col; }
constexpr int bandRow(int band, int step) { return band + 1 - step / 8; }

/// Keys held on a monophonic keyboard, oldest first: the last one sounds, and
/// releasing it gives the voice back to the one still held.
struct KeyStack {
	static constexpr int kMax = 8;
	int key[kMax] = {};
	float value[kMax] = {};
	int count = 0;

	bool any() const { return count > 0; }
	int top() const { return count > 0 ? key[count - 1] : -1; }
	float topValue() const { return count > 0 ? value[count - 1] : 0.f; }
	void clear() { count = 0; }
	/// Returns false when the stack is full.
	bool press(int k, float v) {
		release(k);
		if (count >= kMax)
			return false;
		key[count] = k;
		value[count] = v;
		count++;
		return true;
	}
	/// Returns true when the released key was the sounding one.
	bool release(int k) {
		for (int i = 0; i < count; i++) {
			if (key[i] != k)
				continue;
			bool wasTop = i == count - 1;
			for (int j = i; j < count - 1; j++) {
				key[j] = key[j + 1];
				value[j] = value[j + 1];
			}
			count--;
			return wasTop;
		}
		return false;
	}
};

// --- encoders -----------------------------------------------------------------
/// One knob of a machine on a Push encoder.
struct KnobDef {
	const char* label;  // <= 8 chars, shown above the value
	float min, max, def;
	bool toggle;        // two positions: the direction of the turn picks one
};

/// The encoder law of every instrument: 2 % of the travel per (accelerated)
/// step, a tenth of that with Shift.
inline float nudge(const KnobDef& k, float value, int delta, bool fine) {
	if (k.toggle)
		return delta > 0 ? k.max : k.min;
	float v = value + (k.max - k.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
	return v < k.min ? k.min : (v > k.max ? k.max : v);
}

/// A stepped value (a count, a choice): one position per turn event.
inline int nudgeStepped(int value, int delta, int min, int max) {
	int v = value + (delta > 0 ? 1 : delta < 0 ? -1 : 0);
	return v < min ? min : (v > max ? max : v);
}

/// The lit state of the buttons every surface dims and lights the same way.
inline void drawHeld(core::Canvas& cv, push::Button b, bool held) {
	cv.setButton(b, held ? push::Led::Full : push::Led::Dim);
}

}  // namespace machine
