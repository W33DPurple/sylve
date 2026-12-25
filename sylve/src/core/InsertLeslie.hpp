#pragma once
// (2026-11-17, lot SONS2, claviers) LESLIE: the rotating speaker of the
// organs, as an insert of every machine (core/Insert.hpp, IFX_LESLIE, the
// family "Rotary"). Pure C++17, no Rack header, nothing allocated after
// construction (about 40 kB of fixed rings, made with the insert).
//
// What a cabinet of the kind does, and how it is drawn here:
//   - its amplifier first (a tube amp driven by the organ's preamp): DRIVE, a
//     soft asymmetric curve at four times the rate (core/Halfband.hpp), even
//     harmonics, its DC taken out; 0 = clean;
//   - a crossover at 800 Hz (Linkwitz-Riley, 4th order: the two halves sum
//     flat) into the two rotors:
//     HORN (the treble): a horn turning on its axis. Seen from a microphone
//     its mouth comes nearer and goes away (Doppler: a delay swung by the
//     radius of the horn, 15 cm, i.e. +-0.44 ms), faces the microphone and
//     turns its back (loudness and brightness), and its sound also arrives
//     reflected by the cabinet's walls (a second, later and duller path);
//     DRUM (the bass): a rotating baffle in front of a fixed woofer: mostly
//     loudness, a little Doppler;
//   - two speeds, SLOW (chorale: horn 0.83 Hz, drum 0.67 Hz) and FAST
//     (tremolo: horn 6.7 Hz, drum 5.7 Hz), the horn light (it gets there in
//     about a second, slows in a second and a half), the drum heavy (five
//     seconds up, six down): the speeds glide with that inertia, scaled by
//     INERTIA (x0.4 .. x2.5). LOW MODE BRAKE: SLOW = the rotors stop (where
//     they are, as the brake of the later cabinets);
//   - two microphones on the horn, SPREAD apart (0 = one place, mono; 1 =
//     opposite sides, the widest), and the drum heard by the same two, closer
//     together; DISTANCE: near = the most movement and width, far = less
//     movement, less width, more of the room (two early reflections);
//   - BALANCE: horn against drum (0.5 = as the cabinet is); TONE: the horn's
//     brightness.
//
// The speed is the first main setting (encoder 4 of INSERT): a MOD jack, a
// route of MOD (the pressure of the pads, a rack macro, an LFO) or a step
// lock aimed at "INS_LESLIE_1" switches it, from 0.5 of its range up = FAST
// (core/InsertMod.hpp).
//
// Measured in tests/test_sons2_claviers.cpp: the inertia of each rotor, the
// stereo movement, the level against the dry sound, the aliasing of DRIVE,
// the processor.
#include "Halfband.hpp"

#include <cmath>
#include <cstring>

namespace insleslie {

constexpr const char* kLabelsSpeed[] = {"SLOW", "FAST"};
constexpr const char* kLabelsLowMode[] = {"CHORALE", "BRAKE"};

// The settings, in the order of kInsertSpecs (core/Insert.hpp).
enum Setting { S_SPEED, S_DRIVE, S_DISTANCE, S_BALANCE, S_INERTIA, S_SPREAD, S_TONE, S_LOWMODE, S_COUNT };

// The rotors (Hz) and their inertia (time constants, seconds, before INERTIA).
constexpr float kHornSlow = 0.83f, kHornFast = 6.70f;
constexpr float kDrumSlow = 0.67f, kDrumFast = 5.70f;
constexpr float kHornUp = 0.32f, kHornDown = 0.50f;
constexpr float kDrumUp = 1.70f, kDrumDown = 2.10f;
constexpr float kCrossover = 800.f;
constexpr float kHornRadius = 0.15f, kDrumRadius = 0.09f, kSound = 343.f;

/// A biquad (transposed direct form II), for the crossover.
struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float z1 = 0.f, z2 = 0.f;
	void reset() { z1 = z2 = 0.f; }
	float run(float x) {
		float y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
	/// Butterworth (Q = 1/sqrt 2) low or high pass at `fc`.
	void butter(float fc, float sr, bool high) {
		const float w = 6.2831853f * fc / sr;
		const float cw = std::cos(w), sw = std::sin(w);
		const float alpha = sw / (2.f * 0.70710678f);
		const float a0 = 1.f + alpha;
		if (high) {
			b0 = (1.f + cw) * 0.5f / a0;
			b1 = -(1.f + cw) / a0;
		}
		else {
			b0 = (1.f - cw) * 0.5f / a0;
			b1 = (1.f - cw) / a0;
		}
		b2 = b0;
		a1 = -2.f * cw / a0;
		a2 = (1.f - alpha) / a0;
	}
};

/// A ring read at a fractional delay (cubic, Catmull-Rom). N: a power of two.
template <int N>
struct Ring {
	float x[N] = {};
	int w = 0;
	void reset() {
		std::memset(x, 0, sizeof(x));
		w = 0;
	}
	void push(float v) {
		w = (w + 1) & (N - 1);
		x[w] = v;
	}
	/// `d` samples ago (1 <= d <= N - 3).
	float read(float d) const {
		int i = static_cast<int>(d);
		float f = d - static_cast<float>(i);
		float y0 = x[(w - i + 1) & (N - 1)], y1 = x[(w - i) & (N - 1)];
		float y2 = x[(w - i - 1) & (N - 1)], y3 = x[(w - i - 2) & (N - 1)];
		float c1 = 0.5f * (y2 - y0);
		float c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
		float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
		return ((c3 * f + c2) * f + c1) * f + y1;
	}
	float tap(int d) const { return x[(w - d) & (N - 1)]; }
};

/// The amplifier's curve: soft, a little asymmetric (a tube stage), 0 at 0.
inline float tube(float x, float bias) {
	auto sat = [](float v) {
		v = v < -3.f ? -3.f : (v > 3.f ? 3.f : v);
		return v * (27.f + v * v) / (27.f + 9.f * v * v);  // tanh, rational
	};
	return sat(x + bias) - sat(bias);
}

/// Cheap sine and cosine of a phase in turns (0..1): a parabola corrected.
inline float sinTurn(float t) {
	t -= std::floor(t);
	float x = t < 0.5f ? t : t - 1.f;  // -0.5 .. 0.5
	float y = 8.f * x - 16.f * x * std::fabs(x);  // sin(2 pi x), coarse
	return 0.225f * (y * std::fabs(y) - y) + y;
}
inline float cosTurn(float t) { return sinTurn(t + 0.25f); }

struct Leslie {
	float sr = 48000.f;
	// The amplifier.
	halfband::Oversampler os;
	float dcIn = 0.f, dcOut = 0.f, dcCoef = 0.999f;
	// The crossover (Linkwitz-Riley 4: two Butterworths each way).
	Biquad lo1, lo2, hi1, hi2;
	// The rotors: phases in turns, speeds in Hz.
	float hornPhase = 0.f, drumPhase = 0.25f;
	float hornHz = kHornSlow, drumHz = kDrumSlow;
	int ctl = 0;  // samples to the next speed step
	float hornCoef = 0.f, drumCoef = 0.f;
	// The paths.
	Ring<1024> horn, drum;
	Ring<8192> room;
	float hornLp[2] = {}, reflLp[2] = {};
	float dopplerHorn = 21.f, dopplerDrum = 12.6f, reflDelay = 62.f;
	float roomA = 432.f, roomB = 624.f;
	float shownHorn = 0.f, shownDrum = 0.f;  // what the rotors turn at (tests)
	// (FIX2, re-analysis: BALANCE at its end took 13 dB off a chord, all in the
	// drum) The two bands' powers (0.3 s): BALANCE moves the colour, the loudness
	// is given back (+9 dB at most: a sound with nothing up there stays softer).
	float eLo = 0.f, eHi = 0.f, balGain = 1.f, eCoef = 0.f;

	Leslie() {
		os.setFactor(4);
		setSampleRate(48000.f);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		lo1.butter(kCrossover, sr, false);
		lo2 = lo1;
		hi1.butter(kCrossover, sr, true);
		hi2 = hi1;
		dopplerHorn = kHornRadius / kSound * sr;
		dopplerDrum = kDrumRadius / kSound * sr;
		reflDelay = 0.0013f * sr;
		roomA = 0.009f * sr;
		roomB = 0.013f * sr;
		float maxRoom = 8192.f - 8.f;
		roomA = roomA > maxRoom ? maxRoom : roomA;
		roomB = roomB > maxRoom ? maxRoom : roomB;
		// The horn's ring holds its Doppler and its reflection at 192 kHz.
		float most = 1024.f - 8.f;
		if (2.f * dopplerHorn + reflDelay + 4.f > most) {
			float k = most / (2.f * dopplerHorn + reflDelay + 4.f);
			dopplerHorn *= k;
			reflDelay *= k;
		}
		dcCoef = 1.f - 6.2831853f * 12.f / sr;
		eCoef = 1.f - std::exp(-1.f / (0.3f * sr));
		reset();
	}
	void reset() {
		os.reset();
		lo1.reset();
		lo2.reset();
		hi1.reset();
		hi2.reset();
		horn.reset();
		drum.reset();
		room.reset();
		hornLp[0] = hornLp[1] = reflLp[0] = reflLp[1] = 0.f;
		dcIn = dcOut = 0.f;
		eLo = eHi = 0.f;
		balGain = 1.f;
		ctl = 0;
		// A cabinet switched on turns at the speed it is set to (no spin-up
		// from nothing each time the insert is chosen).
		hornHz = drumHz = -1.f;
	}

	/// The rotors one control step further (every 16 samples).
	void rotors(const float* q) {
		const bool fast = q[S_SPEED] >= 0.5f;
		const bool brake = q[S_LOWMODE] >= 0.5f;
		float hT = fast ? kHornFast : (brake ? 0.f : kHornSlow);
		float dT = fast ? kDrumFast : (brake ? 0.f : kDrumSlow);
		if (hornHz < 0.f) {
			hornHz = hT;
			drumHz = dT;
		}
		float inertia = std::exp2((q[S_INERTIA] - 0.5f) * 2.64f);  // x0.4 .. x2.5
		float dt = 16.f / sr;
		float hTau = (hT > hornHz ? kHornUp : kHornDown) * inertia;
		float dTau = (dT > drumHz ? kDrumUp : kDrumDown) * inertia;
		hornHz += (hT - hornHz) * (1.f - std::exp(-dt / hTau));
		drumHz += (dT - drumHz) * (1.f - std::exp(-dt / dTau));
		shownHorn = hornHz;
		shownDrum = drumHz;
	}

	void process(float& l, float& r, const float* q, bool mono) {
		if (--ctl <= 0) {
			ctl = 16;
			rotors(q);
		}
		hornPhase += hornHz / sr;
		hornPhase -= std::floor(hornPhase);
		drumPhase -= drumHz / sr;  // the drum turns the other way
		drumPhase -= std::floor(drumPhase);

		// --- the amplifier ---
		float x = 0.5f * (l + r);
		const float drive = q[S_DRIVE] < 0.f ? 0.f : (q[S_DRIVE] > 1.f ? 1.f : q[S_DRIVE]);
		{
			const float g = 1.f + 11.f * drive * drive;
			const float bias = 0.25f * drive;
			const float in = x * 0.2f;  // 5 V = 1
			float up[4] = {}, dn[4] = {};
			os.up(in, up);
			for (int k = 0; k < os.factor; k++)
				dn[k] = tube(g * up[k], bias);
			float y = os.down(dn);
			// The DC of the asymmetry out, the loudness kept near the dry's.
			float hp = y - dcIn + dcCoef * dcOut;
			dcIn = y;
			dcOut = hp;
			x = hp * 5.f / (1.f + 0.55f * (g - 1.f) / (1.f + 0.12f * (g - 1.f)));
		}

		// --- the crossover ---
		float lo = lo2.run(lo1.run(x));
		float hi = hi2.run(hi1.run(x));
		horn.push(hi);  // LR4: the two halves sum to an all-pass, in phase
		drum.push(lo);

		const float dist = q[S_DISTANCE] < 0.f ? 0.f : (q[S_DISTANCE] > 1.f ? 1.f : q[S_DISTANCE]);
		const float spread = q[S_SPREAD] < 0.f ? 0.f : (q[S_SPREAD] > 1.f ? 1.f : q[S_SPREAD]);
		const float amHorn = 0.78f - 0.45f * dist;
		const float amDrum = 0.50f - 0.30f * dist;
		const float tone = q[S_TONE] < 0.f ? 0.f : (q[S_TONE] > 1.f ? 1.f : q[S_TONE]);
		const float bright = 3500.f + 14000.f * tone;
		const float dark = 1800.f + 4000.f * tone;
		float bal = 2.f * q[S_BALANCE] - 1.f;
		bal = bal < -1.f ? -1.f : (bal > 1.f ? 1.f : bal);
		const float hornG = bal < 0.f ? 1.f + bal : 1.f;
		const float drumG = bal > 0.f ? 1.f - bal : 1.f;
		eLo += eCoef * (lo * lo - eLo);
		eHi += eCoef * (hi * hi - eHi);
		{
			float all = eLo + eHi;
			float kept = drumG * drumG * eLo + hornG * hornG * eHi;
			float want = all > 1e-8f ? std::sqrt(all / std::max(kept, all * 0.0126f)) : 1.f;  // 0.0126: +19 dB, then capped
			want = want > 2.818f ? 2.818f : want;
			balGain += eCoef * 8.f * (want - balGain);
		}

		float out[2];
		for (int m = 0; m < 2; m++) {
			// The microphones: SPREAD apart on the horn (a quarter turn each
			// side at 1), half as far apart on the drum.
			const float side = m == 0 ? -1.f : 1.f;
			const float angH = side * 0.25f * spread, angD = side * 0.125f * spread;
			// HORN, direct: nearer as its mouth faces the microphone.
			float c = cosTurn(hornPhase - angH);
			float d = 2.f + dopplerHorn * (1.f - c);
			float h = horn.read(d);
			float face = 0.5f + 0.5f * c;
			float fc = dark + (bright - dark) * face * face;
			float a = 6.2831853f * fc / sr;
			a = a / (1.f + a);
			hornLp[m] += a * (h - hornLp[m]);
			float direct = hornLp[m] * (1.f - amHorn * (1.f - face));
			// HORN, off the walls: later, from the other side, duller.
			float d2 = 2.f + reflDelay + dopplerHorn * (1.f + c);
			float h2 = horn.read(d2);
			float a2 = 6.2831853f * dark / sr;
			a2 = a2 / (1.f + a2);
			reflLp[m] += a2 * (h2 - reflLp[m]);
			float refl = 0.35f * reflLp[m] * (1.f - 0.5f * amHorn * face);
			// DRUM: its baffle, mostly loudness.
			float cd = cosTurn(drumPhase - angD);
			float dd = 2.f + dopplerDrum * (1.f - cd);
			float b = drum.read(dd) * (1.f - amDrum * (0.5f - 0.5f * cd));
			out[m] = (hornG * (direct + refl) + drumG * b) * balGain;
		}
		// The loudness lost to the turning, given back (the average of the AM).
		const float makeUp = 1.f / (1.f - 0.45f * amHorn);
		float L = out[0] * makeUp, R = out[1] * makeUp;
		// DISTANCE: the room (two early reflections, crossed) and less width.
		room.push(0.5f * (L + R));
		float ra = room.read(roomA), rb = room.read(roomB);
		const float wet = 0.45f * dist;
		L += wet * (0.8f * ra - 0.35f * rb);
		R += wet * (0.8f * rb - 0.35f * ra);
		const float width = 1.f - 0.55f * dist;
		float mid = 0.5f * (L + R), sideS = 0.5f * (L - R) * width;
		L = mid + sideS;
		R = mid - sideS;
		if (mono)
			L = R = mid;
		l = std::isfinite(L) ? L : 0.f;
		r = std::isfinite(R) ? R : 0.f;
	}
};

}  // namespace insleslie
