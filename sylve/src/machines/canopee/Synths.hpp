#pragma once
// CANOPÉE — two synthesizers of its own (2026-11-17, lot SONS3, synthes):
// CHIPTUNE and HOOVER, the sound engines. Pure C++17, no Rack header, nothing
// allocated after construction. Their hosts (the params, the pages, the
// sounds) are in SynthsHosts.hpp.
//
// CHIPTUNE: the sound chip of a home video game console of the 1980s, as its
// channels make it (no console is named, nor imitated by its name):
//   - PULSE: a sequence of eight steps, 1, 2, 4 or 6 of them up (duty 12.5,
//     25, 50, 75 %); TRI: a staircase of 32 steps, four bits (15 .. 0 .. 15);
//     NOISE: a 15-bit shift register, its feedback from bit 1 (LONG: 32767
//     steps, a hiss) or bit 6 (SHORT: 93 steps, a metallic buzz), clocked
//     from sixteen periods;
//   - the pitch is a period register: a whole number of ticks of a 1.79 MHz
//     clock (16 a step of the pulse, 32 of the triangle), so the highest
//     notes come out a little out of tune, as on the chip;
//   - the volume is four bits (16 levels), stepped by the frame (50 or 60
//     times a second) as a game's sound driver steps it: ATTACK, DECAY to
//     SUSTAIN, RELEASE in frames;
//   - the driver's effects, by the frame too: the ARPEGGIO of the trackers
//     (CHORD: the notes held played one after the other on one channel, a
//     frame or more each; MAJ, MIN, OCT, 5TH, DIM, SUS: one note made a chord
//     the same way), the VIBRATO that waits before it starts, the SWEEP (the
//     pitch thrown up or down at the attack, back to the note: the jump, the
//     coin, the laser), the DUTY that cycles;
//   - a voice can stack the triangle an octave under the pulse (PLS+TRI: the
//     bass of two channels), MONO plays one note with a glide (the bass line);
//   - the converter: BITS (16 = clean, down to 2) and RATE (the sample-and-
//     hold of a cheap converter, 48 kHz down to 2 kHz: the aliasing is
//     wanted there, and only there), then TONE (the output filter of the
//     console, 1 to 20 kHz).
// What is not wanted is held off: the channels are made at twice the rate,
// each sample the exact mean of the steps over its length (a box filter on a
// signal that is steps only), and a half-band brings them down: the steps of
// a pulse at 1 kHz fold back 80 dB down. RATE and BITS make the grit.
//
// HOOVER: the rave "hoover": a stack of detuned sawtooths whose pulse width
// moves (the sawtooth chopped by a moving pulse, the "PWM saw" of the late
// 1980s), an octave under it, through a thick chorus, the pitch diving down
// to the note at the attack, a portamento between the notes. Its parts are
// the replicas', unchanged: juno::Dco (the Juno-106's DCO: sawtooth, pulse
// with its width, band-limited), juno::Ir3109 (its four-pole filter),
// juno::Chorus (its BBD chorus, I / II / I+II).
#include "../juno106/Chorus.hpp"
#include "../../core/Halfband.hpp"
#include "VoiceMod.hpp"  // (parnote)

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace synths {

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline int clampi(int x, int lo, int hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float noteHz(float note) { return 440.f * std::exp2((note - 69.f) / 12.f); }

// =================================================================================
// CHIPTUNE
// =================================================================================
namespace chip {

enum Param : int {
	CP_WAVE,      // PULSE | TRI | NOISE | PLS+TRI
	CP_DUTY,      // 12.5 | 25 | 50 | 75 %
	CP_DUTYMOD,   // the duty cycled by the frame: 0 = fixed
	CP_NOISE,     // LONG | SHORT
	CP_ARP,       // OFF | CHORD | MAJ | MIN | OCT | 5TH | DIM | SUS
	CP_ARPSPEED,  // frames a note of the arpeggio
	CP_FRAME,     // 50 HZ | 60 HZ
	CP_VIBDEPTH,  // 0 .. 1 semitone
	CP_VIBRATE,   // 3 .. 12 Hz
	CP_VIBDELAY,  // 0 .. 1 s
	CP_SWEEP,     // -24 .. +24 semitones at the attack (bipolar 0..1)
	CP_SWEEPTIME, // 10 ms .. 1 s
	CP_ATTACK,    // frames 0 .. 30
	CP_DECAY,     // frames a level 0 .. 12
	CP_SUSTAIN,   // 0 .. 15 levels
	CP_RELEASE,   // frames a level 0 .. 12
	CP_BITS,      // 16 .. 2
	CP_RATE,      // the converter's rate: 48 kHz .. 2 kHz
	CP_TONE,      // the output filter: 1 .. 20 kHz
	CP_MONO,      // POLY | MONO
	CP_GLIDE,     // MONO's glide 0 .. 1 s
	CP_TUNE,      // bipolar, +-1 semitone
	CP_VELOCITY,  // velocity -> volume
	CP_LEVEL,     // 0 .. 2
	CP_COUNT
};
enum Wave { W_PULSE, W_TRI, W_NOISE, W_PULSE_TRI };
enum Arp { A_OFF, A_CHORD, A_MAJ, A_MIN, A_OCT, A_FIFTH, A_DIM, A_SUS, A_COUNT };
constexpr int kArpSteps[A_COUNT][4] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 4, 7, -1}, {0, 3, 7, -1}, {0, 12, -1, -1}, {0, 7, -1, -1}, {0, 3, 6, -1}, {0, 5, 7, -1}};

constexpr int kVoices = 8;
constexpr double kClock = 1789773.0;  // the chip's clock, Hz
/// The noise's sixteen periods (ticks of the clock between two shifts).
constexpr int kNoisePeriod[16] = {4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068};
/// The steps of the pulse: 1, 2, 4, 6 of 8 up.
constexpr uint8_t kDutySeq[4][8] = {{0, 1, 0, 0, 0, 0, 0, 0}, {0, 1, 1, 0, 0, 0, 0, 0}, {0, 1, 1, 1, 1, 0, 0, 0}, {1, 0, 0, 1, 1, 1, 1, 1}};
/// The staircase of the triangle: 15 down to 0, 0 up to 15.
constexpr uint8_t triStep(int i) { return static_cast<uint8_t>(i < 16 ? 15 - i : i - 16); }

/// The frequency a period register gives for a note: the pulse's register
/// counts 16 ticks a step of its eight, the triangle's 32 (11 bits, as the chip).
inline double registerHz(double hz, double ticksPerCycle) {
	double t = std::round(kClock / (ticksPerCycle * std::max(hz, 1.0))) - 1.0;
	t = std::min(2047.0, std::max(ticksPerCycle == 16.0 ? 8.0 : 2.0, t));
	return kClock / (ticksPerCycle * (t + 1.0));
}

/// A channel that is steps only (eight or 32 of them a cycle), each output
/// sample the mean of the steps it covers (the integral, exactly).
struct Steps {
	double phase = 0.0;  // in steps, 0 .. n
	/// Advances by `inc` steps; `level(i)` the value of step i of `n`.
	template <class L>
	float process(double inc, int n, L&& level) {
		if (inc < 0.5) {
			// Under one step in two samples: the level of the step, each change
			// smoothed by a two-sample polynomial (polyBLEP, the Juno DCO's).
			int i = static_cast<int>(phase);
			float u = static_cast<float>(phase - i), dt = static_cast<float>(inc);
			float cur = level(i % n);
			float y = cur;
			if (u < dt)
				y += 0.5f * (cur - level((i + n - 1) % n)) * juno::Dco::blep(u, dt);
			else if (u > 1.f - dt)
				y += 0.5f * (level((i + 1) % n) - cur) * juno::Dco::blep(u, dt);
			phase += inc;
			if (phase >= n)
				phase -= n;
			return y;
		}
		// Faster (the triangle's 32 steps over 1.5 kHz): the exact mean of the
		// steps the sample covers (a box filter).
		double a = phase, b = phase + inc;
		double sum = 0.0;
		int i = static_cast<int>(a);
		double x = a;
		// Whole cycles in one sample cannot happen below 6 kHz: a few steps.
		int guard = 0;
		while (x < b && guard++ < 64) {
			double next = std::min(b, static_cast<double>(i + 1));
			sum += (next - x) * level(i % n);
			x = next;
			i++;
		}
		phase = b;
		if (phase >= n)
			phase -= n * std::floor(phase / n);
		return inc > 0.0 ? static_cast<float>(sum / inc) : static_cast<float>(level(static_cast<int>(a) % n));
	}
};

/// The noise: a 15-bit register, its output the mean over the sample.
struct Noise {
	uint16_t reg = 1;
	double phase = 0.0;  // shifts
	float process(double shifts, bool shortMode) {
		double left = shifts, sum = 0.0;
		int guard = 0;
		while (left > 0.0 && guard++ < 64) {
			double seg = std::min(left, 1.0 - phase);
			sum += seg * ((reg & 1) ? -1.0 : 1.0);
			phase += seg;
			left -= seg;
			if (phase >= 1.0) {
				phase -= 1.0;
				uint16_t fb = static_cast<uint16_t>((reg ^ (reg >> (shortMode ? 6 : 1))) & 1);
				reg = static_cast<uint16_t>((reg >> 1) | (fb << 14));
			}
		}
		return shifts > 0.0 ? static_cast<float>(sum / shifts) : 0.f;
	}
};

struct Voice {
	int note = -1;        // the note it plays (the arpeggio's root)
	bool gate = false;
	int level = 0;        // the volume, four bits
	float velGain = 1.f;
	int stage = 0;        // 0 idle, 1 attack, 2 decay / sustain, 3 release
	int frameCount = 0;   // frames in this stage, or since the last level step
	int framesOn = 0;     // frames since the note started (vibrato's wait)
	int arpPos = 0, arpFrames = 0;
	float sweep = 0.f;    // semitones still thrown off the note
	float pitch = 60.f;   // the note as it glides (MONO)
	int dutyStep = 0;
	Steps pulse, tri;
	Noise noise;
	uint32_t age = 0;
};

struct Engine {
	float p[CP_COUNT] = {};
	float sr = 48000.f;
	Voice v[kVoices];
	uint32_t clock = 0;
	// The notes held (CHORD arpeggio, MONO), in the order they came.
	int held[16] = {};
	float heldVel[16] = {};
	int heldCount = 0;
	double frameAcc = 0.0;
	int frameNo = 0;
	float bend = 0.f;     // semitones (Fine, a link)
	ownpoly::VoiceMod vm;  // (parnote) each voice its pitch, its loudness
	static int vel127(float vel) { return clampi(static_cast<int>(std::lround(vel * 127.f)), 1, 127); }
	float pressure = 0.f;
	halfband::Down2<halfband::Hb8> down;
	// The converter, then the output filter, then the DC.
	float holdOut = 0.f, holdPhase = 1.f;
	float voiceGain = 1.f;
	float lp1 = 0.f, lp2 = 0.f, dcX = 0.f, dcY = 0.f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		down.reset();
	}
	int pi(int id) const { return static_cast<int>(std::lround(p[id])); }

	// --- notes ---------------------------------------------------------------------
	bool mono() const { return pi(CP_MONO) == 1 || pi(CP_ARP) == A_CHORD; }
	void noteOn(int note, float vel) {
		note = clampi(note, 0, 127);
		if (heldCount < 16) {
			for (int i = 0; i < heldCount; i++)
				if (held[i] == note) {
					std::memmove(held + i, held + i + 1, sizeof(int) * static_cast<size_t>(heldCount - i - 1));
					std::memmove(heldVel + i, heldVel + i + 1, sizeof(float) * static_cast<size_t>(heldCount - i - 1));
					heldCount--;
					break;
				}
			held[heldCount] = note;
			heldVel[heldCount] = vel;
			heldCount++;
		}
		float g = 1.f - clampf(p[CP_VELOCITY], 0.f, 1.f) * (1.f - clampf(vel, 0.f, 1.f));
		if (mono()) {
			Voice& m = v[0];
			bool legato = m.gate && pi(CP_ARP) != A_CHORD;
			vm.start(0, vel127(vel), m.stage != 0);  // (parnote)
			bool chordGoesOn = m.gate && pi(CP_ARP) == A_CHORD;
			m.note = note;
			m.velGain = g;
			if (!m.gate || p[CP_GLIDE] <= 0.001f)
				m.pitch = static_cast<float>(note);
			if (!legato && !chordGoesOn)
				strike(m);
			m.gate = true;
			return;
		}
		// POLY: the same note again takes its voice, else an idle one, else the oldest.
		int pick = -1;
		for (int i = 0; i < kVoices && pick < 0; i++)
			if (v[i].note == note && (v[i].gate || v[i].stage))
				pick = i;
		for (int i = 0; i < kVoices && pick < 0; i++)
			if (v[i].stage == 0)
				pick = i;
		if (pick < 0) {
			uint32_t best = 0xFFFFFFFFu;
			for (int i = 0; i < kVoices; i++)
				if (v[i].age < best) {
					best = v[i].age;
					pick = i;
				}
		}
		Voice& x = v[pick];
		vm.start(pick, vel127(vel), x.stage != 0);  // (parnote)
		x.note = note;
		x.pitch = static_cast<float>(note);
		x.velGain = g;
		x.gate = true;
		strike(x);
	}
	void strike(Voice& x) {
		x.stage = 1;
		x.frameCount = 0;
		x.framesOn = 0;
		x.arpPos = 0;
		x.arpFrames = 0;
		x.dutyStep = 0;
		x.sweep = (clampf(p[CP_SWEEP], 0.f, 1.f) - 0.5f) * 48.f;
		x.age = ++clock;
		if (pi(CP_ATTACK) <= 0 && attackFrames() <= 0)
			x.level = 15;
	}
	void noteOff(int note) {
		for (int i = 0; i < heldCount; i++)
			if (held[i] == note) {
				std::memmove(held + i, held + i + 1, sizeof(int) * static_cast<size_t>(heldCount - i - 1));
				std::memmove(heldVel + i, heldVel + i + 1, sizeof(float) * static_cast<size_t>(heldCount - i - 1));
				heldCount--;
				break;
			}
		if (mono()) {
			Voice& m = v[0];
			if (heldCount > 0) {
				if (pi(CP_ARP) != A_CHORD) {
					m.note = held[heldCount - 1];
					vm.nv.rekey(0, m.note);  // (parnote)
					if (p[CP_GLIDE] <= 0.001f)
						m.pitch = static_cast<float>(m.note);
				}
			}
			else if (m.gate) {
				m.gate = false;
				m.stage = m.stage ? 3 : 0;
				m.frameCount = 0;
			}
			return;
		}
		for (Voice& x : v)
			if (x.note == note && x.gate) {
				x.gate = false;
				x.stage = 3;
				x.frameCount = 0;
			}
	}
	void allOff() {
		heldCount = 0;
		for (Voice& x : v) {
			x.gate = false;
			if (x.stage)
				x.stage = 3;
			x.frameCount = 0;
		}
	}
	int gated() const {
		int n = 0;
		for (const Voice& x : v)
			n += x.gate;
		return n;
	}

	// --- the frame --------------------------------------------------------------------
	int attackFrames() const { return static_cast<int>(std::lround(30.f * clampf(p[CP_ATTACK], 0.f, 1.f))); }
	int decayFrames() const { return static_cast<int>(std::lround(12.f * clampf(p[CP_DECAY], 0.f, 1.f))); }
	int releaseFrames() const { return static_cast<int>(std::lround(12.f * clampf(p[CP_RELEASE], 0.f, 1.f))); }
	float frameHz() const { return pi(CP_FRAME) == 1 ? 60.f : 50.f; }

	void frame(Voice& x) {
		const int sus = static_cast<int>(std::lround(15.f * clampf(p[CP_SUSTAIN], 0.f, 1.f)));
		x.framesOn++;
		x.frameCount++;
		switch (x.stage) {
			case 1: {
				int a = attackFrames();
				x.level = a <= 0 ? 15 : std::min(15, (15 * x.frameCount + a - 1) / a);
				if (x.level >= 15) {
					x.stage = 2;
					x.frameCount = 0;
				}
				break;
			}
			case 2: {
				int d = decayFrames();
				if (x.level > sus && (d <= 0 || x.frameCount >= d)) {
					x.level = d <= 0 ? sus : x.level - 1;
					x.frameCount = 0;
				}
				break;
			}
			case 3: {
				int r = releaseFrames();
				if (r <= 0 || x.frameCount >= r) {
					x.level = r <= 0 ? 0 : x.level - 1;
					x.frameCount = 0;
				}
				if (x.level <= 0) {
					x.level = 0;
					x.stage = 0;
					x.note = mono() ? x.note : -1;
				}
				break;
			}
			default: break;
		}
		// The arpeggio: a step every ARP SPEED frames.
		int speed = clampi(pi(CP_ARPSPEED), 1, 8);
		if (++x.arpFrames >= speed) {
			x.arpFrames = 0;
			x.arpPos++;
		}
		// The duty that cycles: a step every (9 - 8 x DUTY MOD) frames.
		float dm = clampf(p[CP_DUTYMOD], 0.f, 1.f);
		if (dm > 0.01f) {
			int every = 1 + static_cast<int>(std::lround(8.f * (1.f - dm)));
			if (x.framesOn % every == 0)
				x.dutyStep++;
		}
		// The sweep: back to the note in SWEEP TIME, by the frame (stepped, as a driver does).
		float st = 0.01f * std::pow(100.f, clampf(p[CP_SWEEPTIME], 0.f, 1.f));
		float frames = st * frameHz();
		float k = std::exp(-4.6f / std::max(frames, 0.5f));
		x.sweep *= k;
		if (std::fabs(x.sweep) < 0.05f)
			x.sweep = 0.f;
		// MONO's glide, by the frame.
		if (x.pitch != static_cast<float>(x.note) && x.note >= 0) {
			float gt = clampf(p[CP_GLIDE], 0.f, 1.f);
			if (gt <= 0.001f)
				x.pitch = static_cast<float>(x.note);
			else {
				float g = std::exp(-4.6f / std::max(1.f, gt * frameHz()));
				x.pitch = static_cast<float>(x.note) + (x.pitch - static_cast<float>(x.note)) * g;
				if (std::fabs(x.pitch - static_cast<float>(x.note)) < 0.02f)
					x.pitch = static_cast<float>(x.note);
			}
		}
	}

	/// The note a voice sounds this frame: its pitch, the arpeggio, the
	/// vibrato (it waits, then comes in over a quarter second), the sweep.
	float voiceNote(const Voice& x) const {
		float n = x.pitch;
		int arp = pi(CP_ARP);
		if (arp == A_CHORD && heldCount > 0)
			n = static_cast<float>(held[x.arpPos % heldCount]);
		else if (arp > A_CHORD && arp < A_COUNT) {
			int len = 0;
			while (len < 4 && kArpSteps[arp][len] >= 0)
				len++;
			n += static_cast<float>(kArpSteps[arp][x.arpPos % std::max(1, len)]);
		}
		float depth = clampf(p[CP_VIBDEPTH], 0.f, 1.f);
		if (depth > 0.f) {
			float t = static_cast<float>(x.framesOn) / frameHz();
			float wait = clampf(p[CP_VIBDELAY], 0.f, 1.f);
			float in = clampf((t - wait) / 0.25f, 0.f, 1.f);
			float rate = 3.f + 9.f * clampf(p[CP_VIBRATE], 0.f, 1.f);
			float ph = rate * t;
			ph -= std::floor(ph);
			float tri = ph < 0.5f ? 4.f * ph - 1.f : 3.f - 4.f * ph;
			n += depth * in * tri * (1.f + pressure);
		}
		return n + x.sweep + bend + (clampf(p[CP_TUNE], 0.f, 1.f) - 0.5f) * 2.f;
	}

	/// One voice, one sample at twice the rate.
	float voiceSample(Voice& x, double hz, int wave, int duty, bool shortNoise, float sr2) {
		float amp = static_cast<float>(x.level) / 15.f * x.velGain;
		switch (wave) {
			case W_TRI: {
				double f = registerHz(hz, 32.0);
				float y = x.tri.process(32.0 * f / sr2, 32, [](int i) { return static_cast<float>(triStep(i)) / 7.5f - 1.f; });
				return 1.5f * amp * y;  // (the triangle has no volume on the chip: its level here is the envelope's; 1.5: its RMS to a square's)
			}
			case W_NOISE: {
				int idx = clampi(15 - (x.note - 24) / 6, 0, 15);
				double shifts = kClock / kNoisePeriod[idx] / sr2;
				return amp * 0.8f * x.noise.process(shifts, shortNoise);
			}
			case W_PULSE_TRI: {
				double f = registerHz(hz, 16.0);
				const uint8_t* seq = kDutySeq[duty];
				float a = x.pulse.process(8.0 * f / sr2, 8, [seq](int i) { return seq[i] ? 1.f : -1.f; });
				double ft = registerHz(0.5 * hz, 32.0);
				float b = x.tri.process(32.0 * ft / sr2, 32, [](int i) { return static_cast<float>(triStep(i)) / 7.5f - 1.f; });
				return amp * 0.8f * (a + b);
			}
			default: {
				double f = registerHz(hz, 16.0);
				const uint8_t* seq = kDutySeq[duty];
				float d = duty == 0 ? 0.125f : duty == 1 ? 0.25f : duty == 2 ? 0.5f : 0.75f;
				float mean = 2.f * d - 1.f;
				// Each duty at the RMS of the square (a narrow pulse is quieter on the chip; here it keeps its place).
				float even = 0.5f / std::sqrt(d * (1.f - d));
				return amp * even * (x.pulse.process(8.0 * f / sr2, 8, [seq](int i) { return seq[i] ? 1.f : -1.f; }) - mean);
			}
		}
	}

	void process(float& l, float& r) {
		// The frame clock.
		frameAcc += frameHz() / sr;
		if (frameAcc >= 1.0) {
			frameAcc -= 1.0;
			frameNo++;
			for (Voice& x : v)
				if (x.stage)
					frame(x);
		}
		const int wave = clampi(pi(CP_WAVE), 0, 3);
		const bool shortNoise = pi(CP_NOISE) == 1;
		const float sr2 = 2.f * sr;
		float o2[2] = {0.f, 0.f};
		int sounding = 0;
		for (Voice& x : v) {
			if (!x.stage && x.level == 0)
				continue;
			sounding++;
			const int at = static_cast<int>(&x - v);
			const float amp = vm.ampOn ? vm.amp(at) : 1.f;
			double hz = 0.0;
			if (vm.noteMask)  // (parnote)
				hz = noteHz(voiceNote(x) + vm.semis(at));
			else  // the lines of before, to the bit
				hz = noteHz(voiceNote(x));
			int duty = (clampi(pi(CP_DUTY), 0, 3) + (p[CP_DUTYMOD] > 0.01f ? x.dutyStep : 0)) % 4;
			for (int k = 0; k < 2; k++)
				if (vm.ampOn)
					o2[k] += voiceSample(x, hz, wave, duty, shortNoise, sr2) * amp;
				else  // the line of before, to the bit
					o2[k] += voiceSample(x, hz, wave, duty, shortNoise, sr2);
		}
		// A chord does not stack its voices at full height (each voice is a
		// channel at its top): 1 voice x1, 3 x0.73, 8 x0.52, glided.
		float want = 2.f / (1.f + std::sqrt(static_cast<float>(std::max(1, sounding))));
		voiceGain += (want - voiceGain) * 0.002f;
		float y = down.process(o2[0], o2[1]) * voiceGain;
		// The converter: its rate (sample and hold), then its bits.
		float rate = clampf(p[CP_RATE], 0.f, 1.f);
		if (rate > 0.001f) {
			float hzc = sr * std::pow(2000.f / sr, rate);
			holdPhase += hzc / sr;
			if (holdPhase >= 1.f) {
				holdPhase -= std::floor(holdPhase);
				holdOut = y;
			}
			y = holdOut;
		}
		int bits = clampi(static_cast<int>(std::lround(16.f - 14.f * clampf(p[CP_BITS], 0.f, 1.f))), 2, 16);
		if (bits < 16) {
			float q = static_cast<float>(1 << (bits - 1)) / 2.5f;  // the full scale: about two channels at the top
			y = std::round(clampf(y, -2.5f, 2.5f) * q) / q;
		}
		// The console's output: TONE, two poles; then the DC out.
		float fc = 1000.f * std::pow(20.f, clampf(p[CP_TONE], 0.f, 1.f));
		float a = 1.f - std::exp(-6.2831853f * std::min(fc, 0.45f * sr) / sr);
		lp1 += (y - lp1) * a;
		lp2 += (lp1 - lp2) * a;
		float dc = lp2 - dcX + 0.9995f * dcY;
		dcX = lp2;
		dcY = dc;
		float out = 1.2f * dc * clampf(p[CP_LEVEL], 0.f, 2.f);
		if (!std::isfinite(out)) {
			lp1 = lp2 = dcX = dcY = holdOut = 0.f;
			down.reset();
			out = 0.f;
		}
		l = r = out;
	}
};

}  // namespace chip

// =================================================================================
// HOOVER
// =================================================================================
namespace hoover {

enum Param : int {
	HP_DETUNE,    // the spread of the stack, up to +-40 cents
	HP_STACK,     // 1 .. 7 sawtooths a voice
	HP_PWM,       // how far the pulse chops the sawtooth
	HP_PWMRATE,   // its LFO, 0.1 .. 8 Hz
	HP_OCTDOWN,   // the octave under it, its level
	HP_CHORUS,    // OFF | I | II | I+II
	HP_DIVE,      // the pitch at the attack: -24 .. +24 semitones (bipolar), diving to the note
	HP_DIVETIME,  // 10 ms .. 1.5 s
	HP_GLIDE,     // the portamento between notes, 0 .. 1.5 s
	HP_MONO,      // POLY | MONO
	HP_CUTOFF,
	HP_RESO,
	HP_ENVAMT,
	HP_ATTACK,
	HP_DECAY,
	HP_SUSTAIN,
	HP_RELEASE,
	HP_DRIVE,
	HP_TUNE,      // bipolar, +-1 semitone
	HP_VELOCITY,
	HP_LEVEL,     // 0 .. 2
	HP_COUNT
};

constexpr int kVoices = 6;
constexpr int kStackMax = 7;

/// An ADSR, linear attack, exponential decay and release (times in seconds).
struct Adsr {
	float v = 0.f;
	int stage = 0;  // 0 idle, 1 attack, 2 decay/sustain, 3 release
	void process(float a, float d, float s, float r, float dt) {
		switch (stage) {
			case 1:
				v += dt / std::max(a, 0.0005f);
				if (v >= 1.f) {
					v = 1.f;
					stage = 2;
				}
				break;
			case 2: v += (s - v) * (1.f - std::exp(-dt / std::max(d * 0.3f, 0.0005f))); break;
			case 3:
				v -= v * (1.f - std::exp(-dt / std::max(r * 0.3f, 0.0005f)));
				if (v < 1e-4f) {
					v = 0.f;
					stage = 0;
				}
				break;
			default: break;
		}
	}
};

struct Voice {
	int note = -1;
	bool gate = false;
	float pitch = 60.f;   // as it glides
	float dive = 0.f;     // semitones still off the note
	float vel = 1.f;
	juno::Dco osc[kStackMax];
	juno::Dco low;        // the octave under
	float pwmPh[kStackMax] = {};
	juno::Ir3109 filter;
	Adsr env;
	uint32_t age = 0;
	void reset() {
		for (int i = 0; i < kStackMax; i++) {
			osc[i].reset();
			osc[i].phase = 0.137f * static_cast<float>(i);  // the stack starts spread
			pwmPh[i] = 0.23f * static_cast<float>(i);
		}
		low.reset();
		filter.reset();
		env = Adsr();
	}
};

/// The detune of saw `i` of `n` (in -1..1): spread both ways, the middle one
/// on the note.
inline float spreadOf(int i, int n) { return n <= 1 ? 0.f : -1.f + 2.f * static_cast<float>(i) / static_cast<float>(n - 1); }

struct Engine {
	float p[HP_COUNT] = {};
	float sr = 48000.f;
	Voice v[kVoices];
	juno::Chorus chorus;
	int held[16] = {};
	int heldCount = 0;
	uint32_t clock = 0;
	float bend = 0.f, pressure = 0.f;
	ownpoly::VoiceMod vm;  // (parnote) each voice its pitch, its loudness, CUTOFF, RESO, ENV AMT
	static int vel127(float vel) { return clampi(static_cast<int>(std::lround(vel * 127.f)), 1, 127); }
	int chorusMode = -1;
	float voiceGain = 1.f;
	int ratioN = -1;
	float ratioCents = -1.f, ratio[kStackMax] = {}, pwmSpeed[kStackMax] = {};

	Engine() {
		for (Voice& x : v)
			x.reset();
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		chorus.setSampleRate(sr);
		chorusMode = -1;
		for (Voice& x : v)
			x.reset();
	}
	int pi(int id) const { return static_cast<int>(std::lround(p[id])); }
	bool mono() const { return pi(HP_MONO) == 1; }

	void start(Voice& x, int note, float vel, bool slide) {
		x.note = note;
		x.vel = 1.f - clampf(p[HP_VELOCITY], 0.f, 1.f) * (1.f - clampf(vel, 0.f, 1.f));
		if (!slide) {
			if (p[HP_GLIDE] <= 0.001f || x.env.stage == 0)
				x.pitch = static_cast<float>(note);
			x.dive = (clampf(p[HP_DIVE], 0.f, 1.f) - 0.5f) * 48.f;
			x.env.stage = 1;
		}
		x.gate = true;
		x.age = ++clock;
	}
	void noteOn(int note, float vel) {
		note = clampi(note, 0, 127);
		for (int i = 0; i < heldCount; i++)
			if (held[i] == note) {
				std::memmove(held + i, held + i + 1, sizeof(int) * static_cast<size_t>(heldCount - i - 1));
				heldCount--;
				break;
			}
		if (heldCount < 16)
			held[heldCount++] = note;
		if (mono()) {
			Voice& m = v[0];
			vm.start(0, vel127(vel), m.env.stage != 0);  // (parnote)
			start(m, note, vel, m.gate);
			return;
		}
		int pick = -1;
		for (int i = 0; i < kVoices && pick < 0; i++)
			if (v[i].note == note && v[i].env.stage)
				pick = i;
		for (int i = 0; i < kVoices && pick < 0; i++)
			if (v[i].env.stage == 0)
				pick = i;
		if (pick < 0) {
			uint32_t best = 0xFFFFFFFFu;
			for (int i = 0; i < kVoices; i++)
				if (v[i].age < best) {
					best = v[i].age;
					pick = i;
				}
		}
		// POLY: a voice glides from the last note played (the rave chord slides in).
		Voice& x = v[pick];
		vm.start(pick, vel127(vel), x.env.stage != 0);  // (parnote)
		int last = -1;
		uint32_t newest = 0;
		for (const Voice& o : v)
			if (o.age > newest && o.note >= 0) {
				newest = o.age;
				last = o.note;
			}
		if (p[HP_GLIDE] > 0.001f && last >= 0)
			x.pitch = static_cast<float>(last);
		else
			x.pitch = static_cast<float>(note);
		x.env.stage = 1;
		x.dive = (clampf(p[HP_DIVE], 0.f, 1.f) - 0.5f) * 48.f;
		x.note = note;
		x.vel = 1.f - clampf(p[HP_VELOCITY], 0.f, 1.f) * (1.f - clampf(vel, 0.f, 1.f));
		x.gate = true;
		x.age = ++clock;
	}
	void noteOff(int note) {
		for (int i = 0; i < heldCount; i++)
			if (held[i] == note) {
				std::memmove(held + i, held + i + 1, sizeof(int) * static_cast<size_t>(heldCount - i - 1));
				heldCount--;
				break;
			}
		if (mono()) {
			Voice& m = v[0];
			if (heldCount > 0) {
				m.note = held[heldCount - 1];  // back to the note still held, gliding
				vm.nv.rekey(0, m.note);  // (parnote)
			}
			else if (m.gate) {
				m.gate = false;
				m.env.stage = m.env.stage ? 3 : 0;
			}
			return;
		}
		for (Voice& x : v)
			if (x.note == note && x.gate) {
				x.gate = false;
				x.env.stage = 3;
			}
	}
	void allOff() {
		heldCount = 0;
		for (Voice& x : v) {
			x.gate = false;
			if (x.env.stage)
				x.env.stage = 3;
		}
	}
	int gated() const {
		int n = 0;
		for (const Voice& x : v)
			n += x.gate;
		return n;
	}

	void process(float& l, float& r) {
		const float dt = 1.f / sr;
		int mode = clampi(pi(HP_CHORUS), 0, 3);
		if (mode != chorusMode) {
			chorus.setMode(mode);
			chorusMode = mode;
		}
		const int n = clampi(pi(HP_STACK), 1, kStackMax);
		const float cents = 40.f * clampf(p[HP_DETUNE], 0.f, 1.f);
		const float pwm = clampf(p[HP_PWM], 0.f, 1.f);
		const float pwmHz = 0.1f * std::pow(80.f, clampf(p[HP_PWMRATE], 0.f, 1.f));
		const float oct = clampf(p[HP_OCTDOWN], 0.f, 1.f);
		const float diveT = 0.01f * std::pow(150.f, clampf(p[HP_DIVETIME], 0.f, 1.f));
		const float glideT = clampf(p[HP_GLIDE], 0.f, 1.f) * 1.5f;
		const float diveK = std::exp(-4.6f * dt / diveT);
		const float glideK = glideT > 0.001f ? std::exp(-4.6f * dt / glideT) : 0.f;
		const float a = 0.001f + 3.f * std::pow(clampf(p[HP_ATTACK], 0.f, 1.f), 2.f);
		const float d = 0.02f + 4.f * std::pow(clampf(p[HP_DECAY], 0.f, 1.f), 2.f);
		const float s = clampf(p[HP_SUSTAIN], 0.f, 1.f);
		const float rel = 0.01f + 5.f * std::pow(clampf(p[HP_RELEASE], 0.f, 1.f), 2.f);
		const float tune = (clampf(p[HP_TUNE], 0.f, 1.f) - 0.5f) * 2.f + bend;
		const float k = 3.8f * clampf(p[HP_RESO], 0.f, 1.f);
		const float drive = 1.f + 6.f * clampf(p[HP_DRIVE], 0.f, 1.f);
		const float norm = 1.f / std::sqrt(static_cast<float>(n));
		if (n != ratioN || cents != ratioCents) {  // the stack's ratios, when they move
			ratioN = n;
			ratioCents = cents;
			for (int i = 0; i < n; i++) {
				float sp = spreadOf(i, n);
				ratio[i] = std::exp2(sp * cents / 1200.f);
				pwmSpeed[i] = 1.f + 0.13f * sp;
			}
		}
		const float g0 = 2.f * 3.14159265f * dt;
		float mix = 0.f;
		int sounding = 0;
		for (Voice& x : v) {
			if (x.env.stage == 0)
				continue;
			sounding++;
			x.env.process(a, d, s, rel, dt);
			x.dive *= diveK;
			x.pitch = static_cast<float>(x.note) + (x.pitch - static_cast<float>(x.note)) * glideK;
			float note = x.pitch + x.dive + tune;
			const int at = static_cast<int>(&x - v);
			float base;
			if (vm.noteMask)  // (parnote) here and below: the else is the line of before, to the bit
				base = noteHz(note + vm.semis(at)) * dt;
			else
				base = noteHz(note) * dt;
			float y = 0.f;
			for (int i = 0; i < n; i++) {
				float inc = base * ratio[i];
				// Each saw's width on its own LFO (a little apart: the stack moves),
				// a parabolic sine.
				x.pwmPh[i] += pwmHz * pwmSpeed[i] * dt;
				if (x.pwmPh[i] >= 1.f)
					x.pwmPh[i] -= 1.f;
				float t = x.pwmPh[i] * 2.f - 1.f;
				float lfo = 0.5f + 2.f * t * (1.f - std::fabs(t));
				juno::Dco::Out o;
				x.osc[i].process(inc, pwm * lfo, o);
				// The PWM saw: the sawtooth where the pulse is up, a gap where it is
				// down (at width 0 the plain sawtooth).
				float gateUp = 0.5f + 0.5f * o.pulse;
				y += o.saw * (1.f - pwm + pwm * gateUp);
			}
			y *= norm;
			if (oct > 0.001f) {
				juno::Dco::Out o;
				x.low.process(0.5f * base, pwm * 0.5f, o);
				y += oct * 0.8f * o.saw;
			}
			// The filter: the cutoff, the envelope, the key; its drive.
			float oct2;
			if (vm.noteMask)
				oct2 = 9.f * clampf(p[HP_CUTOFF] + vm.offset(at, HP_CUTOFF) + 0.3f * pressure, 0.f, 1.f) + 6.f * clampf(p[HP_ENVAMT] + vm.offset(at, HP_ENVAMT), 0.f, 1.f) * x.env.v + 0.5f * (note + vm.semis(at) - 60.f) / 12.f;
			else
				oct2 = 9.f * clampf(p[HP_CUTOFF] + 0.3f * pressure, 0.f, 1.f) + 6.f * clampf(p[HP_ENVAMT], 0.f, 1.f) * x.env.v + 0.5f * (note - 60.f) / 12.f;
			float fc = clampf(40.f * std::exp2(oct2), 20.f, 0.45f * sr);
			float w = 0.5f * g0 * fc;  // tan(pi fc / sr), its series (fc under 0.45 sr: within 1 % to 0.3 sr)
			float g = w < 0.6f ? w * (1.f + w * w * (1.f / 3.f + w * w * (2.f / 15.f))) : std::tan(w);
			float f;
			if (vm.noteMask && vm.on(HP_RESO))
				f = x.filter.process(y * 0.5f, g, 3.8f * clampf(p[HP_RESO] + vm.offset(at, HP_RESO), 0.f, 1.f));
			else
				f = x.filter.process(y * 0.5f, g, k);
			f = std::tanh(f * drive) / std::tanh(drive) * 2.f;
			if (vm.ampOn)
				mix += f * x.env.v * x.vel * vm.amp(at);
			else  // the line of before, to the bit
				mix += f * x.env.v * x.vel;
		}
		float want = 2.f / (1.f + std::sqrt(static_cast<float>(std::max(1, sounding))));
		voiceGain += (want - voiceGain) * 0.002f;
		float cl = 0.f, cr = 0.f;
		chorus.process(0.55f * mix * voiceGain, cl, cr);
		float lvl = clampf(p[HP_LEVEL], 0.f, 2.f);
		l = cl * lvl;
		r = cr * lvl;
		if (!std::isfinite(l) || !std::isfinite(r)) {
			chorus.reset();
			for (Voice& x : v)
				x.reset();
			l = r = 0.f;
		}
	}
};

}  // namespace hoover
}  // namespace synths
