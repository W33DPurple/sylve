#pragma once
// (2026-11-17, lot SONS3 acoustique) The pieces the two played acoustic
// engines of CANOPEE share (Bowed.hpp: bowed strings, Winds.hpp: reeds, flute,
// lips): a delay line read between its samples, the filters of a string or a
// bore, the resonances of a wooden body, the expressive vibrato, and the keys
// (POLY, MONO, LEGATO with its glide), so that a melody of CHANT or a hand on
// the pads is slurred as a player slurs.
//
// Pure C++17, no Rack header, nothing allocated after construction: every
// line is a fixed array (tests/test_sons3_acoustique.cpp holds them to that).
// The plucked strings of the house (instruments/Voice.hpp voice::Pluck, the
// combs of Rainmaker) are one-shot Karplus-Strong loops: what is new here is a
// loop that is driven all the time (a bow, a breath) through a nonlinear
// junction, and that keeps its energy from a note to the next when slurred.
#include <cmath>
#include <cstdint>
#include <cstring>

namespace phys {

constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 2.f * kPi;

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
/// A guard on a state that must stay finite (a NaN or an infinity becomes 0).
inline float finite(float x) { return (x == x && x < 1e6f && x > -1e6f) ? x : 0.f; }
/// Soft ceiling, odd, linear near 0 (the output stage: a few volts below `ceiling`).
inline float softLimit(float x, float ceiling) { return ceiling * std::tanh(x / ceiling); }
/// MIDI note (fractional) to Hz.
inline float noteHz(float note) { return 440.f * std::exp2((note - 69.f) / 12.f); }

/// White noise, -1..1 (xorshift: no allocation, no lock).
struct Noise {
	uint32_t s = 0x2545F491u;
	float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(static_cast<int32_t>(s)) * (1.f / 2147483648.f);
	}
	/// 0..1
	float uni() { return 0.5f + 0.5f * next(); }
};

/// A delay line of N samples (a power of two), read between its samples with
/// a 4-point Hermite curve (flat in phase at the low notes, so that a loop
/// stays in tune when its length is not whole). `read(d)`: the sample written
/// `d` samples ago (2 <= d <= N - 4); a line read then written each sample
/// delays by exactly `d`.
template <int N>
struct Line {
	static_assert((N & (N - 1)) == 0, "a power of two");
	float buf[N] = {};
	int w = 0;
	static constexpr float kMin = 2.f;
	static constexpr float kMax = static_cast<float>(N - 4);
	void clear() {
		std::memset(buf, 0, sizeof(buf));
		w = 0;
	}
	void write(float x) {
		buf[w] = x;
		w = (w + 1) & (N - 1);
	}
	float at(int i) const { return buf[(w - i) & (N - 1)]; }
	float read(float d) const {
		d = d < kMin ? kMin : (d > kMax ? kMax : d);
		int i = static_cast<int>(d);
		float f = d - static_cast<float>(i);
		float xm1 = at(i - 1), x0 = at(i), x1 = at(i + 1), x2 = at(i + 2);
		float c1 = 0.5f * (x1 - xm1);
		float c2 = xm1 - 2.5f * x0 + 2.f * x1 - 0.5f * x2;
		float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
		return ((c3 * f + c2) * f + c1) * f + x0;
	}
};

/// One-pole lowpass y += a (x - y): the losses of a string end, of a bell.
struct LowPass {
	float a = 1.f, y = 0.f;
	/// Corner at `hz`.
	void set(float hz, float sr) { a = 1.f - std::exp(-kTwoPi * clampf(hz, 10.f, 0.49f * sr) / sr); }
	float process(float x) {
		y += a * (x - y);
		return y;
	}
	void reset() { y = 0.f; }
	/// Its delay at `hz`, in samples (what a loop takes away to stay in tune).
	float phaseDelay(float hz, float sr) const {
		float w = kTwoPi * hz / sr;
		float b = 1.f - a;
		float ph = std::atan2(b * std::sin(w), 1.f - b * std::cos(w));
		return w > 1e-6f ? ph / w : b / a;
	}
	/// Both at once from cos and sin of the angle `w` (radians a sample):
	/// delay (samples) and gain.
	void response(float w, float cw, float sw, float& delay, float& gain) const {
		float b = 1.f - a;
		float re = 1.f - b * cw;
		delay = w > 1e-6f ? std::atan2(b * sw, re) / w : b / a;
		gain = a / std::sqrt(re * re + b * b * sw * sw);
	}
	/// Its gain at `hz`.
	float gain(float hz, float sr) const {
		float w = kTwoPi * hz / sr;
		float b = 1.f - a;
		return a / std::sqrt(1.f + b * b - 2.f * b * std::cos(w));
	}
};

/// The loss filter of a loop that must stay in tune whatever its colour: a
/// linear-phase lowpass, (1 - m) of a 4-sample delay plus m of the binomial
/// of order 8 (cos^8 of half the angle), so its delay is 4 samples at every
/// frequency (no dispersion: the corner of a bowed string and its
/// fundamental come round together, a reed's harmonics stay harmonic) and
/// its gain is known in closed form. m = 0: no loss but the delay; 1: dark.
struct Smooth {
	static constexpr float kDelay = 4.f;
	float h[16] = {};
	int w = 0;
	float c[5] = {0.f, 0.f, 0.f, 0.f, 1.f};
	float m = 0.f;
	void set(float mix) {
		m = mix < 0.f ? 0.f : (mix > 1.f ? 1.f : mix);
		static const float kB[5] = {1.f / 256.f, 8.f / 256.f, 28.f / 256.f, 56.f / 256.f, 70.f / 256.f};
		for (int k = 0; k < 4; k++)
			c[k] = m * kB[k];
		c[4] = (1.f - m) + m * kB[4];
	}
	float process(float x) {
		h[w] = x;
		auto at = [&](int k) { return h[(w - k) & 15]; };
		float y = c[0] * (at(0) + at(8)) + c[1] * (at(1) + at(7)) + c[2] * (at(2) + at(6)) + c[3] * (at(3) + at(5)) + c[4] * at(4);
		w = (w + 1) & 15;
		return y;
	}
	void reset() {
		std::memset(h, 0, sizeof(h));
	}
	/// Its gain at the angle w (radians a sample).
	float gain(float w) const {
		float c2 = std::cos(0.5f * w);
		c2 *= c2;
		c2 *= c2;
		return (1.f - m) + m * c2 * c2;
	}
};

/// DC blocker, corner near 12 Hz.
struct DcBlock {
	float x1 = 0.f, y1 = 0.f, r = 0.9984f;
	void set(float sr) { r = 1.f - kTwoPi * 12.f / (sr > 8000.f ? sr : 8000.f); }
	float process(float x) {
		float y = x - x1 + r * y1;
		x1 = x;
		y1 = y;
		return y;
	}
	void reset() { x1 = y1 = 0.f; }
};

/// Biquad (direct form I) with the RBJ recipes the bodies and the lips need.
struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float x1 = 0.f, x2 = 0.f, y1 = 0.f, y2 = 0.f;
	/// Band pass, 0 dB at its centre.
	void bandPass(float hz, float q, float sr) {
		float w = kTwoPi * clampf(hz, 10.f, 0.45f * sr) / sr;
		float al = std::sin(w) / (2.f * (q > 0.1f ? q : 0.1f));
		float a0 = 1.f + al;
		b0 = al / a0;
		b1 = 0.f;
		b2 = -al / a0;
		a1 = -2.f * std::cos(w) / a0;
		a2 = (1.f - al) / a0;
	}
	/// A two-pole resonance of radius `radius` at `hz`, zeros at DC and Nyquist,
	/// its peak brought near 1 (the lips of STK's Brass).
	void resonance(float hz, float radius, float sr) {
		float w = kTwoPi * clampf(hz, 10.f, 0.45f * sr) / sr;
		a1 = -2.f * radius * std::cos(w);
		a2 = radius * radius;
		float g = 0.5f - 0.5f * a2;
		b0 = g;
		b1 = 0.f;
		b2 = -g;
	}
	float process(float x) {
		float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
		x2 = x1;
		x1 = x;
		y2 = y1;
		y1 = y;
		return y;
	}
	void reset() { x1 = x2 = y1 = y2 = 0.f; }
};

/// A wooden body: a few modes (band passes) and the direct sound of the
/// bridge. `scale` moves every mode (a violin 1, a cello 0.4); `amount` mixes
/// the modes against the direct sound.
struct Body {
	static constexpr int kModes = 8;
	Biquad mode[kModes];
	float gain[kModes] = {};
	float direct = 1.f;
	struct Table {
		float hz[kModes], q[kModes], g[kModes];
	};
	/// The modes of a violin family body (est. from the published admittances:
	/// A0 the air near 280 Hz, the corpus modes B1- B1+ near 460 and 540 Hz, the
	/// cluster near 1 kHz, the bridge hill near 2.5 kHz, a little air above).
	static const Table& violin() {
		static const Table t = {{275.f, 405.f, 460.f, 540.f, 720.f, 1050.f, 2500.f, 4200.f},
		                        {18.f, 14.f, 16.f, 14.f, 9.f, 6.f, 1.6f, 2.f},
		                        {1.1f, 0.5f, 1.4f, 1.2f, 0.7f, 0.8f, 1.2f, 0.4f}};
		return t;
	}
	/// `bridgeScale`: the bridge hill moves less than the corpus with the size.
	void set(float scale, float bridgeScale, float amount, float sr) {
		const Table& t = violin();
		for (int i = 0; i < kModes; i++) {
			float s = i >= 6 ? bridgeScale : scale;
			mode[i].bandPass(t.hz[i] * s, t.q[i], sr);
			gain[i] = t.g[i] * clamp01(amount);
		}
		direct = 0.35f + 0.65f * (1.f - clamp01(amount));
	}
	float process(float x) {
		float y = direct * x;
		for (int i = 0; i < kModes; i++)
			y += gain[i] * mode[i].process(x);
		return y;
	}
	void reset() {
		for (Biquad& m : mode)
			m.reset();
	}
};

/// The expressive vibrato of a player: it waits (DELAY), comes in over 0.4 s,
/// its rate wanders a little (no two players alike), deeper when pressed.
struct Vibrato {
	float phase = 0.f, age = 0.f, wander = 0.f, wanderTo = 0.f, rateJitter = 1.f;
	void start(float jitter, float startPhase) {
		age = 0.f;
		rateJitter = jitter;
		phase = startPhase;
	}
	/// Advance `dt` seconds; returns the pitch offset in semitones.
	float step(float dt, float depthSemis, float rateHz, float delaySec, Noise& n) {
		age += dt;
		float in = clamp01((age - delaySec) / 0.4f);
		if (in <= 0.f)
			return 0.f;
		// The rate wanders: a new aim twice a second, followed slowly.
		if (n.uni() < dt * 2.f)
			wanderTo = 0.06f * n.next();
		wander += (wanderTo - wander) * clamp01(dt * 3.f);
		phase += dt * rateHz * rateJitter * (1.f + wander);
		phase -= std::floor(phase);
		return depthSemis * in * std::sin(kTwoPi * phase);
	}
};

/// A param of an engine: its name (8 characters at most), range, default,
/// whole positions, their names, and how a Device page shows it (KIND_*).
enum Kind { KIND_DIAL, KIND_BIPOLAR, KIND_PERCENT, KIND_SWITCH, KIND_NUMBER };
struct ParamDef {
	const char* name;
	float lo, hi, def;
	bool stepped;
	const char* steps;  // KIND_SWITCH: "A|B|C"
	int kind;
};

// --- the keys --------------------------------------------------------------------------------
enum PlayMode { PLAY_POLY, PLAY_MONO, PLAY_LEGATO, PLAY_COUNT };
constexpr const char* kPlaySteps = "POLY|MONO|LEGATO";

/// How a voice is asked to sound a note.
enum Articulation {
	ART_FRESH,  // a voice that was silent: its lines start empty
	ART_RETRIG, // a voice still ringing played again: a new bow stroke, a new tongue
	ART_SLUR,   // legato: the same stroke, the same breath, only the pitch moves
};

/// The keys of an engine of `N` voices: who plays which note, and how. POLY:
/// the same key again takes its own voice, else a silent one, else the
/// oldest let go, else the oldest. MONO / LEGATO: one voice, the last key
/// held wins and a key let go gives the note back to the one under it; MONO
/// strikes every note anew, LEGATO slurs a note played while another is held
/// (the glide of GLIDE); a note that follows a release while the voice still
/// rings (a melody played with no gap, CHANT's) is a new stroke on a string
/// or a bore that still sounds (ART_RETRIG: a bow change, a tongued legato,
/// never a fresh start). The engine counts `clock` in samples.
template <int N>
struct Keys {
	struct Slot {
		int key = -1;
		bool gate = false;
		uint32_t age = 0;
		uint32_t offAt = 0;
	};
	Slot slot[N];
	int stack[16] = {};
	int depth = 0;
	uint32_t clock = 0;
	int mode = PLAY_POLY;

	template <typename Sounding, typename Start>
	void on(int key, int vel, Sounding sounding, Start start) {
		if (mode == PLAY_POLY) {
			int at = -1;
			for (int i = 0; i < N && at < 0; i++)
				if (slot[i].key == key)
					at = i;
			for (int i = 0; i < N && at < 0; i++)
				if (!sounding(i))
					at = i;
			if (at < 0) {
				uint32_t best = 0;
				for (int pass = 0; pass < 2 && at < 0; pass++)
					for (int i = 0; i < N; i++)
						if ((pass == 1 || !slot[i].gate) && (at < 0 || clock - slot[i].age > best)) {
							best = clock - slot[i].age;
							at = i;
						}
			}
			bool ringing = sounding(at);
			slot[at].key = key;
			slot[at].gate = true;
			slot[at].age = clock;
			start(at, key, vel, ringing ? ART_RETRIG : ART_FRESH);
			return;
		}
		// MONO / LEGATO: voice 0.
		bool held = depth > 0;
		remove(key);
		if (depth < 16)
			stack[depth++] = key;
		Slot& s = slot[0];
		bool ringing = sounding(0);
		int art = !ringing ? ART_FRESH : ((mode == PLAY_LEGATO && held) ? ART_SLUR : ART_RETRIG);
		s.key = key;
		s.gate = true;
		s.age = clock;
		start(0, key, vel, art);
	}
	template <typename Start, typename Release>
	void off(int key, Start start, Release release) {
		if (mode == PLAY_POLY) {
			for (int i = 0; i < N; i++)
				if (slot[i].key == key && slot[i].gate) {
					slot[i].gate = false;
					slot[i].offAt = clock;
					release(i);
				}
			return;
		}
		bool wasTop = depth > 0 && stack[depth - 1] == key;
		remove(key);
		Slot& s = slot[0];
		if (!s.gate || s.key != key || !wasTop)
			return;
		if (depth > 0) {
			s.key = stack[depth - 1];
			start(0, s.key, -1, mode == PLAY_LEGATO ? ART_SLUR : ART_RETRIG);  // -1: the velocity it had
			return;
		}
		s.gate = false;
		s.offAt = clock;
		release(0);
	}
	template <typename Release>
	void allOff(Release release) {
		depth = 0;
		for (int i = 0; i < N; i++)
			if (slot[i].gate) {
				slot[i].gate = false;
				slot[i].offAt = clock;
				release(i);
			}
	}
	int gated() const {
		int c = 0;
		for (const Slot& s : slot)
			c += s.gate;
		return c;
	}
	void setMode(int m) {
		m = m < 0 ? 0 : (m >= PLAY_COUNT ? PLAY_COUNT - 1 : m);
		if (m != mode) {
			mode = m;
			depth = 0;
		}
	}

private:
	void remove(int key) {
		int k = 0;
		for (int i = 0; i < depth; i++)
			if (stack[i] != key)
				stack[k++] = stack[i];
		depth = k;
	}
};

/// The pitch of a voice: where it is, where it goes (semitones, MIDI), the
/// glide of a slur (exponential, as a finger slides or a lip slurs: fast at
/// first) and a 3 ms step otherwise (no click when a delay jumps).
struct Glide {
	float now = 60.f, to = 60.f, coef = 1.f;
	void jump(float note, float sr) {
		to = note;
		coef = 1.f - std::exp(-1.f / (0.003f * sr));
	}
	void slide(float note, float seconds, float sr) {
		to = note;
		coef = 1.f - std::exp(-1.f / (clampf(seconds, 0.003f, 2.f) * sr));
	}
	void set(float note) { now = to = note; }
	float step(int samples) {
		float c = 1.f - std::pow(1.f - coef, static_cast<float>(samples));
		now += (to - now) * c;
		return now;
	}
};

/// Pressure as an engine reads it: per key when the pads send it, else the
/// hardest; smoothed (5 ms) so that a pad's steps are no zipper.
struct PressureIn {
	float v = 0.f;
	float step(float target, float coef) {
		v += (target - v) * coef;
		return v;
	}
};

}  // namespace phys
