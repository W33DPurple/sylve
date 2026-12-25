#pragma once
// (v3-live, 2026-11-23) SYNC: Push Core and the outside world on one clock,
// by MIDI clock (24 pulses a quarter note: Core's own ticks, core/Shared.hpp
// kPPQN). Pure C++17, no Rack header (tests/test_live_sync.cpp); the ports and
// the menu are Core's (core/PushCore.cpp).
//
//   LEAD    Core is the clock: a pulse (0xF8) at each of its ticks, Start
//           (0xFA) with its Play from bar 1, Stop (0xFC) with its Stop; while
//           the clock is stopped the pulses go on at the tempo (the DAW or the
//           drum machine reads the tempo before Play, as from any hardware
//           master).
//   FOLLOW  Core follows: Start = Play from bar 1, Continue = Play from where
//           the Song Position said (else from where it stopped), Stop = Stop;
//           each pulse is one tick. Between two pulses Core runs at the tempo
//           the pulses give (smoothed) but never past the next pulse: it waits
//           for it, as with the CLOCK jack (no drift, whatever the other's
//           jitter). The tempo shown is the pulses' own.
//   No pulse for two seconds: FOLLOW lets go (Core keeps the last tempo and
//   goes on by itself, as when a CLOCK cable is pulled).
#include <cmath>
#include <cstdint>

namespace midisync {

/// LINK is no MIDI: Ableton Link (core/LinkClock.hpp), the fourth way Core keeps time.
enum Mode { OFF = 0, LEAD, FOLLOW, LINK, MODE_COUNT };
inline const char* modeName(int m) {
	static const char* k[MODE_COUNT] = {"OFF", "LEAD", "FOLLOW", "LINK"};
	return m >= 0 && m < MODE_COUNT ? k[m] : "?";
}
constexpr int kPPQN = 24;
constexpr double kLostSeconds = 2.0;

enum : uint8_t { CLOCK = 0xF8, START = 0xFA, CONTINUE = 0xFB, STOP = 0xFC, SPP = 0xF2 };

/// FOLLOW: what the pulses say. Fed with each MIDI message as it arrives
/// (`t` in seconds, Core's clock); Core reads the result after each one.
struct Follow {
	enum Event { NONE = 0, EV_START, EV_CONTINUE, EV_STOP, EV_PULSE, EV_SPP };
	bool locked = false;         // pulses are coming
	bool running = false;        // between Start / Continue and Stop
	double lastPulse = -10.0;
	double interval = 60.0 / (120.0 * kPPQN);  // seconds a pulse, smoothed
	int pulsesSeen = 0;          // since the lock (the first ones only set the interval)
	int64_t tick = 0;            // the tick the last pulse put us on (24 ppqn)
	bool startPending = false;   // Start or Continue said: the next pulse is `tick`, not tick + 1
	double pendingSince = 0.0;   // timeout even if the first CLOCK never arrives
	int64_t sppTick = -1;        // a Song Position heard (in ticks), for the next Continue

	double bpm() const { return 60.0 / (interval * kPPQN); }
	/// One message. Returns what it was for Core.
	Event onMessage(const uint8_t* b, int n, double t) {
		if (n < 1)
			return NONE;
		switch (b[0]) {
			case CLOCK: {
				double dt = t - lastPulse;
				lastPulse = t;
				if (!locked || dt > kLostSeconds) {
					locked = true;
					pulsesSeen = 0;
				}
				else if (dt > 1e-4) {
					// The first pulses settle the interval quickly, then a slow follow
					// (the jitter of a USB port is not the tempo).
					double a = pulsesSeen < 24 ? 0.3 : 0.05;
					interval += a * (dt - interval);
				}
				pulsesSeen++;
				if (running) {
					if (startPending)
						startPending = false;
					else
						tick++;
				}
				return EV_PULSE;
			}
			case START:
				pendingSince = t;
				running = true;
				startPending = true;
				tick = 0;
				sppTick = -1;
				return EV_START;
			case CONTINUE:
				pendingSince = t;
				running = true;
				startPending = true;
				if (sppTick >= 0)
					tick = sppTick;
				sppTick = -1;
				return EV_CONTINUE;
			case STOP:
				running = false;
				return EV_STOP;
			case SPP:
				if (n >= 3) {
					int sixteenths = (b[1] & 0x7F) | ((b[2] & 0x7F) << 7);
					sppTick = static_cast<int64_t>(sixteenths) * (kPPQN / 4);
					if (!running)
						tick = sppTick;
					return EV_SPP;
				}
				return NONE;
			default:
				return NONE;
		}
	}
	/// Each sample: no pulse for kLostSeconds = let go.
	bool lost(double t) {
		if (running && startPending ? t - pendingSince > kLostSeconds
		                            : locked && t - lastPulse > kLostSeconds) {
			locked = false;
			startPending = false;
			return true;
		}
		return false;
	}
	/// Core's position may run ahead of the last pulse by less than one tick.
	double beatLimit() const { return (static_cast<double>(tick) + (startPending ? 0.0 : 1.0)) / kPPQN - 1e-6; }
	double beatOfTick() const { return static_cast<double>(tick) / kPPQN; }
};

/// LEAD: the pulses while Core's clock is stopped (the ticks of Core make
/// them while it runs). Fed each sample with the tempo; true = a pulse now.
struct IdlePulse {
	double phase = 0.0;
	bool step(double bpm, double sampleTime) {
		phase += bpm / 60.0 * kPPQN * sampleTime;
		if (phase >= 1.0) {
			phase -= std::floor(phase);
			return true;
		}
		return false;
	}
};

/// (lot 1212 jointures, ANALYSE_1212 synthèse § 10) LEAD's OFFSET: the clock
/// sent LATER by 0 .. 50 ms (5 ms a step), for a machine that plays ahead of
/// the rack (its sound reaches the room before Core's). Every message is held
/// the same time (Start, Stop and the pulses keep their order); sample exact,
/// on the audio thread, no allocation. Earlier (a negative offset) is not
/// done: it would need the pulses before Core's ticks (a look ahead).
struct Delay {
	static constexpr int kMaxMs = 50, kStepMs = 5;
	static constexpr int kSize = 64;  // 50 ms holds at most 9 pulses at 300 BPM
	int64_t due[kSize] = {};
	uint8_t what[kSize] = {};
	int head = 0, count = 0;
	int ms = 0;  // saved by Core ("offsetMs")

	void step(int dir) {
		ms += dir > 0 ? kStepMs : -kStepMs;
		ms = ms < 0 ? 0 : (ms > kMaxMs ? kMaxMs : ms);
	}
	/// A message at `frame`: false = send it now (no offset), else it is held.
	bool hold(uint8_t b, int64_t frame, float sampleRate) {
		if (ms <= 0)
			return false;
		if (count >= kSize)
			return false;  // never: sent now rather than lost
		int at = (head + count) % kSize;
		due[at] = frame + static_cast<int64_t>(ms * 0.001f * sampleRate);
		what[at] = b;
		count++;
		return true;
	}
	/// Each sample: the next message due at `frame` (true), in its order.
	bool next(int64_t frame, uint8_t& b) {
		if (count == 0 || due[head] > frame)
			return false;
		b = what[head];
		head = (head + 1) % kSize;
		count--;
		return true;
	}
	void clear() { head = count = 0; }
};

}  // namespace midisync
