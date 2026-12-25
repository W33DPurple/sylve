#pragma once
// (lot 1212 jointures, ANALYSE_1212 synthèse § 4, chaine M1 / M2, sources M6)
// The set recorder told WHEN: a file that starts and ends on bar lines.
// Pure C++17, no Rack dependency, nothing allocated
// (tests/test_lot1212_jointures_rec.cpp).
//
//   REC SONG  (SENTIER: Shift + REC, or Shift + Record): the song from its top
//             to its end. Core opens the file at once, its gate shut; the song
//             starts from section 1 on the next bar line and the gate opens on
//             that bar; at the end of a STOP song the clock stops and the tail
//             is written until the master stays under -60 dBFS for a second
//             (20 s at most); a LOOP song ends after one round, a NEXT song at
//             the next song, without a tail (the music goes on).
//   BOUNCE    (SETS page, the pad after the formats: FREE, 1, 2, 4, 8, 16
//             bars): REC (Shift + Record) waits for the next bar line, writes
//             N bars exactly, and stops; the stems with it, from the same frame.
//   (corr flux F8, analyse finale E28) The tail's end: the dry (the channels,
//             without the bus returns) heard apart: a machine that sounds on
//             without the clock (a drone of BRUME: the dry above -60 dBFS half
//             a second after the stop) ends the tail at 8 s (20 s before); any
//             tail cut by its cap fades over its last 2 s (no click). The quiet
//             is still heard on the master (an ORAGE / ECORCE echo on it: its
//             tail kept), so a reverb tail ends where it ended.
//   The name  "<song or scene> <tempo> <key> [<N>b]" ("FOREST 148 F# Phrygian.wav"),
//             never over a file that is there (SetRecorder's " (2)").
#include <cstdint>
#include <cstdio>

namespace songrec {

constexpr int kBounces = 6;
constexpr int kBounceBars[kBounces] = {0, 1, 2, 4, 8, 16};  // 0 = FREE: as before
constexpr const char* kBounceNames[kBounces] = {"FREE", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS"};
constexpr float kTailQuietVolts = 0.01f;  // -60 dBFS (10 V = 0 dBFS)
constexpr float kTailQuietSeconds = 1.f;
constexpr float kTailMaxSeconds = 20.f;
constexpr float kTailDroneSeconds = 8.f;  // (corr flux F8) the cap when the dry goes on without the clock
constexpr float kTailFadeSeconds = 2.f;   // (corr flux F8) the fade before a cap
constexpr float kDryGraceSeconds = 0.5f;  // (corr flux F8) the dry's own release, before it counts as a drone

/// The gate in front of the recorder, at every sample of Core's audio thread.
struct Gate {
	enum State : uint8_t { OFF, ARMED, REC, TAIL };
	int state = OFF;
	int64_t goTick = -1;   // the frames are written from this tick (-1: not known yet)
	int64_t endTick = -1;  // and up to it (-1: not known yet)
	bool tail = false;     // after the end: on until the master is quiet
	float quiet = 0.f, tailed = 0.f;
	bool drone = false;  // (corr flux F8) the dry sounded on after the stop: the short cap
	float fade = 1.f;    // (corr flux F8) the fade's gain, only ever down

	bool active() const { return state != OFF; }
	/// Armed: the file opens, nothing written until `go` (may be -1: told later).
	void arm(int64_t go, int64_t end, bool withTail) {
		state = ARMED;
		goTick = go;
		endTick = end;
		tail = withTail;
		quiet = tailed = 0.f;
		drone = false;
		fade = 1.f;
	}
	void off() { *this = Gate(); }
	/// The end, told while it runs (REC SONG): at `end`, with a tail or not.
	void endAt(int64_t end, bool withTail) {
		endTick = end;
		tail = withTail;
	}
	struct Step {
		bool write = false;      // this frame goes into the file
		bool stop = false;       // the file is done: askStop()
		bool stopClock = false;  // the end of a song with a tail: the clock stops here
		bool started = false;    // the first frame written
		float gain = 1.f;        // (corr flux F8) the frame's gain in the file (the fade before a cap)
	};
	/// The cap of the tail now (seconds).
	float cap() const { return drone ? kTailDroneSeconds : kTailMaxSeconds; }
	/// `tick` = Core's tick now, `running`, `peak` = the master's peak (volts), `dt` seconds.
	Step step(int64_t tick, bool running, float peak, float dt) { return stepBus(tick, running, peak, 0.f, dt); }
	/// (corr flux F8) `dryPeak` = the peak of the channels without the bus
	/// returns, in the master's volts (0: not known, as before).
	Step stepBus(int64_t tick, bool running, float peak, float dryPeak, float dt) {
		Step s;
		switch (state) {
			case ARMED:
				if (goTick >= 0 && running && tick >= goTick) {
					state = REC;
					s.started = true;
				}
				else
					return s;
				// fall through: this frame is the first
			case REC:
				if (endTick >= 0 && tick >= endTick) {
					if (tail) {
						state = TAIL;
						s.stopClock = running;
						s.write = true;
						return s;
					}
					s.stop = true;
					off();
					return s;
				}
				s.write = true;
				return s;
			case TAIL: {
				s.write = true;
				tailed += dt;
				quiet = peak < kTailQuietVolts ? quiet + dt : 0.f;
				if (tailed >= kDryGraceSeconds && dryPeak >= kTailQuietVolts)
					drone = true;
				const float c = cap();
				const float left = c - tailed;
				const float g = left >= kTailFadeSeconds ? 1.f : (left > 0.f ? left / kTailFadeSeconds : 0.f);
				fade = g < fade ? g : fade;
				s.gain = fade;
				if (quiet >= kTailQuietSeconds || tailed >= c) {
					s.stop = true;
					off();
				}
				return s;
			}
			default: return s;
		}
	}
};

/// The next bar line after `tick` (the bar a BOUNCE starts on): never the one
/// under way, a bar line less than a beat away is too close (the next one).
inline int64_t nextBar(int64_t tick, int64_t ticksPerBar, int64_t ticksPerBeat) {
	if (tick < 0)
		return 0;
	int64_t at = (tick / ticksPerBar + 1) * ticksPerBar;
	return at - tick < ticksPerBeat ? at + ticksPerBar : at;
}

/// "<name> <bpm> <key>[ <N>b]" as a file wants it: letters, digits, space, #,
/// -, _ kept, the rest "_"; 0 bars = no length.
inline void fileBase(const char* name, float bpm, const char* key, int bars, char* out, size_t size) {
	char raw[96];
	const int b = static_cast<int>(bpm + 0.5f);
	if (bars > 0)
		std::snprintf(raw, sizeof(raw), "%s %d %s %db", name && name[0] ? name : "PushRack", b, key ? key : "", bars);
	else
		std::snprintf(raw, sizeof(raw), "%s %d %s", name && name[0] ? name : "PushRack", b, key ? key : "");
	size_t n = 0;
	for (const char* p = raw; *p && n + 1 < size; p++) {
		char c = *p;
		bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_' || c == '#';
		out[n++] = ok ? c : '_';
	}
	while (n > 0 && out[n - 1] == ' ')
		n--;
	if (size)
		out[n] = 0;
}

}  // namespace songrec
