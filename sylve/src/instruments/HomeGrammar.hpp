#pragma once
// The common surface grammar on the instruments written here (step 2c): what
// each of them keeps Rack-free so that tests/test_home.cpp drives it. Names of
// the buttons (core::Legend: Select and Shift held), what Record writes on
// Drums, what Undo keeps. Pure C++17, nothing allocated.
#include "../core/Guide.hpp"
#include "../core/Undo.hpp"

#include <cstdint>
#include <cstring>

// --- Drums ---------------------------------------------------------------------------
namespace homedrums {

constexpr int kSounds = 16;
constexpr int kSteps = 32;
constexpr int kTicksPerStep = core::kPPQN / 4;  // 1/16
constexpr int kLengths[8] = {4, 8, 12, 16, 20, 24, 28, 32};

/// Sequencer data of one pattern.
struct Pattern {
	uint8_t vel[kSounds][kSteps];   // 0 = off
	uint8_t prob[kSounds][kSteps];  // 0..100, 100 = always
	int length = 16;
	Pattern() { clear(); }
	void clear() {
		std::memset(vel, 0, sizeof(vel));
		std::memset(prob, 100, sizeof(prob));
		length = 16;
	}
	/// Double: the steps once more after themselves. False when they do not fit.
	bool makeDouble() {
		if (length < 1 || 2 * length > kSteps)
			return false;
		for (int s = 0; s < kSounds; s++)
			for (int i = 0; i < length; i++) {
				vel[s][length + i] = vel[s][i];
				prob[s][length + i] = prob[s][i];
			}
		length *= 2;
		return true;
	}
};

/// What Undo keeps: the pattern being played, and the slot a gesture touched.
struct Kept {
	Pattern live;
	Pattern slot;
	bool slotUsed = false;
	int current = -1;  // the slot the live pattern came from
};

/// Record, like the TR-1000: a hit on a sound pad while the clock runs is
/// written on the nearest step of the pattern that plays, with its velocity.
/// A hit in the second half of a step belongs to the next one and is written
/// once that step has played, so it is heard once.
struct Rec {
	static constexpr int kLate = 16;
	bool on = false;
	bool kept = false;  // this pass has given Undo the pattern it started from
	struct Late {
		int8_t sound = -1;
		uint8_t step = 0, vel = 0;
	} late[kLate];
	int8_t fresh[kSounds];  // a step written before the sequencer reached it: not played twice

	Rec() { clear(); }
	void clear() {
		for (Late& l : late)
			l.sound = -1;
		std::memset(fresh, -1, sizeof(fresh));
	}
	static void write(Pattern& p, int sound, int step, int vel) {
		p.vel[sound][step] = static_cast<uint8_t>(vel < 1 ? 1 : (vel > 127 ? 127 : vel));
		p.prob[sound][step] = 100;
	}
	/// A hit at `tick`. `delay`: ticks the swing holds an odd step back.
	/// Returns the step it goes to.
	int hit(Pattern& p, int sound, int vel, int64_t tick, int delay) {
		int phase = static_cast<int>(tick % kTicksPerStep);
		int step = static_cast<int>((tick / kTicksPerStep) % p.length);
		if (phase >= kTicksPerStep / 2) {
			step = (step + 1) % p.length;
			for (Late& l : late)
				if (l.sound < 0) {
					l.sound = static_cast<int8_t>(sound);
					l.step = static_cast<uint8_t>(step);
					l.vel = static_cast<uint8_t>(vel);
					break;
				}
			return step;
		}
		write(p, sound, step, vel);
		if (step % 2 == 1 && phase < delay)
			fresh[sound] = static_cast<int8_t>(step);  // the sequencer has not played it yet
		return step;
	}
	/// The sequencer is about to play `step`: false for a sound the hand just
	/// played there itself.
	bool plays(int sound, int step) {
		if (fresh[sound] != step)
			return true;
		fresh[sound] = -1;
		return false;
	}
	/// The sequencer played `step`: the hits that waited for it are written.
	void played(Pattern& p, int step) {
		for (Late& l : late)
			if (l.sound >= 0 && l.step == step) {
				if (step < p.length)
					write(p, l.sound, step, l.vel);
				l.sound = -1;
			}
	}
};

inline void legend(core::Legend& l, bool shiftLayer, int length, int repeatRate, bool recording) {
	if (shiftLayer) {
		l.setHint("SHIFT + step = ghost step (plays half of the time)");
		l.setHint2("SHIFT + Undo = back to the saved pattern");
		return;
	}
	char name[9];
	for (int i = 0; i < 8; i++) {
		std::snprintf(name, sizeof(name), "%d STEPS", kLengths[i]);
		l.setLower(i, name, kLengths[i] == length ? "on" : "");
	}
	for (int i = 0; i < 8; i++) {
		std::snprintf(name, sizeof(name), "RPT %s", core::kRepeatRateNames[i]);
		l.setScene(i, name, i == repeatRate ? "on" : "");
	}
	l.setHint(recording ? "RECORD on: hits are written" : "row = length   scene = Repeat rate   Fixed Length + step = last step");
}

}  // namespace homedrums

// --- the names of the buttons of the other instruments ----------------------------------
namespace homelegend {

inline const char* onOff(bool on) { return on ? "on" : "off"; }

/// Keys: `arp` 0 = off, 1..4 = up, down, up-down, random. `rows`: the row offset (1..8).
inline void keys(core::Legend& l, bool shiftLayer, bool latch, bool mono, bool chord, int arp, int rows, bool repeatHeld, int repeatRate) {
	if (shiftLayer)
		return;  // Shift is the fine adjustment only
	static const char* const kArp[5] = {"off", "up", "down", "up-down", "random"};
	l.setLower(0, "LATCH", onOff(latch));
	l.setLower(1, "MONO", onOff(mono));
	l.setLower(2, "CHORD", onOff(chord));
	l.setLower(3, "ARP", kArp[arp < 0 || arp > 4 ? 0 : arp]);
	char name[9];
	for (int i = 0; i < 8; i++) {
		if (repeatHeld) {
			std::snprintf(name, sizeof(name), "RPT %s", core::kRepeatRateNames[i]);
			l.setScene(i, name, i == repeatRate ? "on" : "");
		}
		else {
			std::snprintf(name, sizeof(name), "ROWS +%d", i + 1);
			l.setScene(i, name, i + 1 == rows ? "on" : "");
		}
	}
}

/// Keybed: the eight slots of sampled instruments, the row offset.
inline void keybed(core::Legend& l, bool shiftLayer, int selected, uint32_t loaded, int rows) {
	if (shiftLayer)
		return;
	char name[9];
	for (int i = 0; i < 8; i++) {
		std::snprintf(name, sizeof(name), "SLOT %d", i + 1);
		l.setLower(i, name, i == selected ? "plays" : ((loaded >> i) & 1u) ? "loaded" : "empty");
		std::snprintf(name, sizeof(name), "ROWS +%d", i + 1);
		l.setScene(i, name, i + 1 == rows ? "on" : "");
	}
}

/// Loop: a row of pads is a loop; the lower row selects one, the scene
/// buttons are its length in bars.
inline void loop(core::Legend& l, bool shiftLayer, int selected, uint32_t holds, uint32_t playing, int recording, const int* barPresets, int bars) {
	if (shiftLayer)
		return;
	char name[9];
	for (int i = 0; i < 8; i++) {
		std::snprintf(name, sizeof(name), "LOOP %d", i + 1);
		l.setLower(i, name, i == recording ? "REC" : ((playing >> i) & 1u) ? "play" : ((holds >> i) & 1u) ? "stop" : i == selected ? "here" : "empty");
		std::snprintf(name, sizeof(name), "%d BAR%s", barPresets[i], barPresets[i] > 1 ? "S" : "");
		l.setScene(i, name, barPresets[i] == bars ? "on" : "");
	}
	l.setHint("New or Record = record the selected loop   pad row = start / stop");
}

/// Grain: slots on the lower row; latch, quantize and the stutter rate on the scene buttons.
inline void grain(core::Legend& l, bool shiftLayer, int selected, uint32_t holds, int recording, bool latch, bool quant, int stutter) {
	if (shiftLayer) {
		l.setHint("SHIFT + slice = the end of the region");
		return;
	}
	char name[9];
	for (int i = 0; i < 8; i++) {
		std::snprintf(name, sizeof(name), "SLOT %d", i + 1);
		l.setLower(i, name, i == recording ? "REC" : i == selected ? "plays" : ((holds >> i) & 1u) ? "sound" : "empty");
	}
	l.setScene(0, "LATCH", onOff(latch));
	l.setScene(1, "QUANT", quant ? "1/16" : "off");
	for (int i = 2; i < 8; i++) {
		std::snprintf(name, sizeof(name), "STUT %d", i - 1);
		l.setScene(i, name, i == stutter ? "on" : "");
	}
}

/// Euclid and Steps: tracks (lanes) on the lower row, Shift = mute; lengths on the scene buttons.
inline void tracks(core::Legend& l, bool shiftLayer, const char* what, int selected, uint32_t muted, const int* lengths, int length) {
	char name[9];
	for (int i = 0; i < 8; i++) {
		if (shiftLayer) {
			std::snprintf(name, sizeof(name), "MUTE %d", i + 1);
			l.setLower(i, name, onOff((muted >> i) & 1u));
			continue;
		}
		std::snprintf(name, sizeof(name), "%s %d", what, i + 1);
		l.setLower(i, name, ((muted >> i) & 1u) ? "muted" : i == selected ? "sel" : "");
		std::snprintf(name, sizeof(name), "%d STEPS", lengths[i]);
		l.setScene(i, name, lengths[i] == length ? "on" : "");
	}
}

/// Turing and Life: eight memories on the lower row (hold = save, tap = recall).
inline void memories(core::Legend& l, const char* what, uint32_t used, int last) {
	char name[9];
	for (int i = 0; i < 8; i++) {
		std::snprintf(name, sizeof(name), "%s %d", what, i + 1);
		l.setLower(i, name, !((used >> i) & 1u) ? "empty" : i == last ? "here" : "saved");
	}
}

inline void turing(core::Legend& l, bool shiftLayer, uint32_t used, int last, const int* lengths, int lengthIndex) {
	if (shiftLayer)
		return;
	memories(l, "LOOP", used, last);
	char name[9];
	for (int i = 0; i < 8; i++) {
		std::snprintf(name, sizeof(name), "%d STEPS", lengths[i]);
		l.setScene(i, name, i == lengthIndex ? "on" : "");
	}
}

/// (lot1512 liste) Turing with every loop length: the scene buttons `lengths`
/// (Shift: `shiftLengths`, 0 = none), the one lit = the length `length` playing.
inline void turingLoops(core::Legend& l, bool shiftLayer, uint32_t used, int last, const int* lengths, const int* shiftLengths, int length) {
	char name[9];
	if (shiftLayer) {
		for (int i = 0; i < 8; i++) {
			if (shiftLengths[i] <= 0)
				continue;
			std::snprintf(name, sizeof(name), "%d STEPS", shiftLengths[i]);
			l.setScene(i, name, shiftLengths[i] == length ? "on" : "");
		}
		l.setHint("SHIFT + scene = loops 7..15   SHIFT + enc 5/8 = MOD Hold/Slew");
		return;
	}
	memories(l, "LOOP", used, last);
	for (int i = 0; i < 8; i++) {
		std::snprintf(name, sizeof(name), "%d STEPS", lengths[i]);
		l.setScene(i, name, lengths[i] == length ? "on" : "");
	}
}

inline void life(core::Legend& l, bool shiftLayer, uint32_t used, int last, const char* const* rules, int rule) {
	if (shiftLayer)
		return;
	memories(l, "SEED", used, last);
	for (int i = 0; i < 8; i++)
		l.setScene(i, rules[i], i == rule ? "on" : "");
}

inline void chance(core::Legend& l, bool shiftLayer, uint32_t muted, const float* presets, int preset) {
	if (shiftLayer) {
		l.setHint("SHIFT + pad = ratchets 1-4");
		l.setHint2("SHIFT + enc 1-6 = Dens Delay Gate Jitter DejaVu Loop");  // (lot2012 console2) 4-6
		return;
	}
	char name[9];
	for (int i = 0; i < 8; i++) {
		std::snprintf(name, sizeof(name), "MUTE %d", i + 1);
		l.setLower(i, name, onOff((muted >> i) & 1u));
		std::snprintf(name, sizeof(name), "DENS %d", static_cast<int>(presets[i] * 100.f + 0.5f));
		l.setScene(i, name, i == preset ? "on" : "");
	}
	// (lot1512 liste) the gesture of the own gates (2026-12-10), named here too
	l.setHint("REPEAT + pad / encoder = the own gates' division");
}

inline void generative(core::Legend& l, bool shiftLayer, bool melody, bool bass, bool pulse, int chapter, bool silent) {
	if (shiftLayer)
		return;
	l.setLower(0, "MELODY", onOff(melody));
	l.setLower(1, "BASS", onOff(bass));
	l.setLower(2, "PULSE", onOff(pulse));
	char name[9];
	for (int i = 0; i < 8; i++) {
		std::snprintf(name, sizeof(name), "CHAPT %d", i + 1);
		l.setScene(i, name, i == chapter ? (silent ? "silent" : "on") : "");
	}
}

}  // namespace homelegend

// --- Loop and Steps: Double ---------------------------------------------------------------
namespace homeloop {

/// The events of a loop once more after themselves (events sorted by `tick`),
/// in twice the bars. False when it does not fit.
template <typename E>
bool makeDouble(E* events, int& count, int maxEvents, int& bars, int maxBars) {
	if (bars < 1 || 2 * bars > maxBars || 2 * count > maxEvents)
		return false;
	int length = bars * core::meter::ticksPerBar();
	for (int i = 0; i < count; i++) {
		events[count + i] = events[i];
		events[count + i].tick += length;
	}
	count *= 2;
	bars *= 2;
	return true;
}

/// The steps of a lane once more after themselves. False when they do not fit.
template <typename S>
bool doubleSteps(S* steps, int& length, int maxSteps) {
	if (length < 1 || 2 * length > maxSteps)
		return false;
	for (int i = 0; i < length; i++)
		steps[length + i] = steps[i];
	length *= 2;
	return true;
}

}  // namespace homeloop
