#pragma once
// ROSÉE (2026-11-19, réanalyse 3, melodie): two more SOURCES of a voice, after
// NOISE (Params.hpp OscSource, saved by value: added at the end).
//
//   ADDITIVE  BRUME's partials (brume/Additive.hpp, the bank of SONS4 that was
//             waiting for ROSEE: "11th source of ROSEE", SONS4/MANQUES.md):
//             32 sine partials under a spectral envelope that lives (each
//             partial wanders a little). Timbre = the slope (dark .. bright),
//             Ratio = MORPH (toward every third partial: an organ's
//             drawbars), Mod Indx = STRETCH (the partials pulled apart: a
//             string's stiffness, then a bell's inharmonic ring), Symmetry =
//             EVEN (0: the odd partials alone, a clarinet; 1: both, a saw).
//   REED      the free reed of CANOPEE's DRONES engine (canopee/DronesDsp.hpp):
//             Ratio = the reed (HARMONIUM, MELODICA, ACCORDION, BAGPIPE, SHRUTI,
//             DIDGE, OVERTONE), Timbre = how hard it is blown, Mod Indx = the
//             MUSETTE (two more reeds out of tune), Symmetry = the DRONE under
//             it (1 = none, 0 = an octave and a fourth under: the shruti box).
//             With the gate OPEN (FILTRE > LPG Mode) a voice holds a drone.
// Nothing allocated: both are members of the voice's SourceBank.
//
// (v1-rosee, 2026-11-23) RING: written here (a small one, MANQUES_STYLES.md
// 3.4): a carrier on the note and a modulator at Ratio of it (1/4 .. 8, the
// 259's law) multiplied in a ring modulator, a Lorenz attractor (sigma 10,
// rho 28, beta 8/3) bending the modulator's pitch and the depth of the ring.
// Timbre = CHAOS (0: a plain ring, the bell of two sines; 1: the attractor
// throws the modulator an octave each way), Mod Indx = RING (the carrier
// alone .. the ring alone), Order = SPEED of the attractor (slow sways ..
// a rattle), Symmetry = the carrier's shape (1: a sine; 0: driven toward a
// square). Two sines: what aliases is only what the chaos throws past the
// top (the modulator is held under 0.45 of the rate).
//
// (lot 0312) CHAOS: the attractors of core/Chaos.hpp on the note: Ratio = the
// ATTRACTOR (ROSSLER, CHUA, LOGISTIC: thirds of the knob), Timbre = CHAOS (a
// plain cycle .. the full band), Mod Indx = LOCK (free, the pitch in the mean
// only .. the orbit put back on its anchor at every period: in tune),
// Symmetry = SMOOTH (raw .. two poles at the note). Twice the rate inside.
#include "../brume/Additive.hpp"
#include "../../core/Chaos.hpp"  // (lot 0312) CHAOS
#include "../moteurs/Resona.hpp"  // (lot 2412 moteurs 2) RESONA
#include "../canopee/DronesDsp.hpp"

#include <cmath>
#include <cstdint>

namespace rosee {

/// ADDITIVE: one note of BRUME's partial bank.
struct AdditiveSource {
	static constexpr int kPartialsHere = 32;
	brume::additive::Layer bank;  // its spectrum() and its random walk; voice 0 only
	float n[brume::additive::AD_COUNT] = {};
	float sr = 48000.f;
	int block = 0;
	float hz = 261.63f, timbre = 0.5f;

	void setSampleRate(float rate) {
		sr = rate;
		bank.setSampleRate(rate);
	}
	void reset() {
		bank.reset();
		block = 0;
	}
	/// A strike: the spectrum of the controls, the phases scattered (no click of
	/// sines in phase), the levels at once (the gate shapes the attack).
	void start(float noteHz, float slope, float morph, float stretch, float even) {
		using namespace brume::additive;
		hz = noteHz;
		n[AD_PARTIALS] = static_cast<float>(kPartialsHere);
		n[AD_SLOPE] = 1.f - clamp01(slope);
		n[AD_EVEN] = 0.5f * clamp01(even);
		n[AD_STRETCH] = clamp01(stretch);
		n[AD_FORMANT] = 0.55f;
		n[AD_WIDTH] = 0.7f;
		n[AD_MORPH] = clamp01(morph);
		n[AD_SHIMMER] = 0.25f;
		n[AD_DRIFT] = 0.3f;
		Voice& x = bank.v[0];
		bank.spectrum(x, hz, n, 0.5f, 0.5f, kPartialsHere);
		for (int k = 0; k < kPartials; k++) {
			x.amp[k] = x.ampTo[k];
			x.ph[k] = bank.uni();
		}
		x.active = true;
		block = 32;
	}
	float process() {
		using namespace brume::additive;
		Voice& x = bank.v[0];
		if (!x.active)
			return 0.f;
		if (--block <= 0) {
			block = 32;
			bank.spectrum(x, hz, n, 0.5f, 0.5f, kPartialsHere);
		}
		float s = 0.f;
		const float glideA = 1.f / 32.f;
		for (int k = 0; k < x.count; k++) {
			x.amp[k] += (x.ampTo[k] - x.amp[k]) * glideA;
			x.ph[k] += x.inc[k];
			if (x.ph[k] >= 1.f)
				x.ph[k] -= 1.f;
			s += x.amp[k] * fastSin01(x.ph[k]);
		}
		return s;
	}
};

/// REED: one note of the DRONES engine's reeds.
struct ReedSource {
	drones::Pipe pipe;
	drones::Voicing voicing;
	float sr = 48000.f;
	uint32_t seed = 0x51ED2701u;
	int slow = 0;
	float hz = 261.63f;
	/// Ratio's seven places, in an order where its default (0.6) is the shruti.
	static int modelOf(float ratio) {
		static const int kOrder[drones::M_COUNT] = {drones::M_HARMONIUM, drones::M_MELODICA, drones::M_ACCORDION, drones::M_BAGPIPE,
		                                            drones::M_SHRUTI, drones::M_DIDGE, drones::M_OVERTONE};
		int i = static_cast<int>(drones::clampf(ratio, 0.f, 1.f) * static_cast<float>(drones::M_COUNT));
		return kOrder[i < 0 ? 0 : (i >= drones::M_COUNT ? drones::M_COUNT - 1 : i)];
	}
	void setSampleRate(float rate) { sr = rate; }
	void reset() { pipe.reset(); }
	void start(float noteHz, float ratio, float bright, float musette, float symmetry, float vel) {
		hz = noteHz;
		voicing.model = modelOf(ratio);
		// Timbre 0..1 = blown 0.1..0.7: the strike's level match hears the lows
		// (1.5 kHz), a reed blown hard has more above them than the 259 (+4.3 dB on
		// voice 5 with the full range).
		voicing.bright = 0.1f + 0.6f * drones::clampf(bright, 0.f, 1.f);
		voicing.musette = drones::clampf(musette, 0.f, 1.f);
		voicing.drone = drones::clampf(1.f - symmetry, 0.f, 1.f);
		voicing.reeds = 0.f;
		voicing.whistle = voicing.model == drones::M_OVERTONE ? 0.7f : 0.f;
		voicing.harmonic = 0.4f;
		voicing.press = drones::clampf(vel, 0.f, 1.f) * 0.5f;
		pipe.tune(hz, sr, voicing);
		seed = seed * 1664525u + 1013904223u;
		pipe.start(seed);
		slow = 0;
		chiff = 0.6f;
		chiffK = std::exp(-1.f / (0.12f * sr));
	}
	/// The push of air at the strike (the reed speaks a little louder, then
	/// settles over ~120 ms): the strike's level match hears its first 150 ms,
	/// and a reed that holds on would otherwise come out up to 4 dB over the
	/// 259 on a long voice (tests/test_r1: voice 5).
	float chiff = 0.f, chiffK = 0.f;
	float process() {
		float l = 0.f, r = 0.f;
		pipe.next(voicing, l, r);
		float a = 1.f + chiff;
		chiff *= chiffK;
		return 0.5f * a * (l + r);
	}
};

/// (lot 0312) CHAOS: an attractor on the note (core/Chaos.hpp).
struct ChaosSource {
	core::chaos::Osc osc;
	int type = core::chaos::CH_ROSSLER;
	float chaos = 0.5f, lock = 0.5f, smooth = 0.5f;
	void setSampleRate(float rate) { osc.setSampleRate(rate); }
	void reset() { osc.reset(); }
	void start(float ratioKnob, float chaosKnob, float lockKnob, float smoothKnob) {
		type = core::chaos::typeOfKnob(ratioKnob);
		chaos = core::chaos::clampf(chaosKnob, 0.f, 1.f);
		lock = core::chaos::clampf(lockKnob, 0.f, 1.f);
		smooth = core::chaos::clampf(smoothKnob, 0.f, 1.f);
		osc.start(type, chaos);  // a fresh point of the attractor: the lock's anchor
	}
	float process(float hz) { return osc.process(hz, type, chaos, lock, smooth); }
};

/// (v1-rosee) RING: two oscillators in a ring modulator, a Lorenz attractor bending them.
struct RingSource {
	float sr = 48000.f;
	double pc = 0.0, pm = 0.0;           // the phases of the carrier and the modulator
	float lx = 1.f, ly = 1.f, lz = 20.f;  // the attractor, running across the strikes
	float hz = 261.63f, ratio = 2.f, chaos = 0.f, ring = 0.5f, speed = 0.5f, shape = 0.f, drive = 1.f, driveNorm = 1.f;
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		pc = pm = 0.0;
		lx = ly = 1.f;
		lz = 20.f;
	}
	void start(float noteHz, float ratioKnob, float chaosKnob, float ringKnob, float speedKnob, float symmetry) {
		hz = noteHz;
		ratio = std::exp2(drones::clampf(ratioKnob, 0.f, 1.f) * 5.f - 2.f);
		chaos = drones::clampf(chaosKnob, 0.f, 1.f);
		ring = drones::clampf(ringKnob, 0.f, 1.f);
		speed = drones::clampf(speedKnob, 0.f, 1.f);
		shape = 1.f - drones::clampf(symmetry, 0.f, 1.f);
		drive = 1.f + 5.f * shape * shape;
		driveNorm = 1.f / std::tanh(drive);
		pc = 0.0;  // the carrier from its zero at each strike (no click: the gate opens on it)
	}
	float process() {
		// The attractor: Euler steps at 0.3 .. 40 of its time units a second.
		float dt = 0.3f * std::exp2(7.f * speed) / sr;
		float dx = 10.f * (ly - lx), dy = lx * (28.f - lz) - ly, dz = lx * ly - 2.6666667f * lz;
		lx += dt * dx;
		ly += dt * dy;
		lz += dt * dz;
		if (!std::isfinite(lx) || !std::isfinite(ly) || !std::isfinite(lz) || std::fabs(lx) > 200.f)
			reset();
		float ax = lx * (1.f / 20.f);  // about -1..1
		float fm = hz * ratio * std::exp2(chaos * ax);
		fm = fm > 0.45f * sr ? 0.45f * sr : fm;
		pc += static_cast<double>(hz / sr);
		pm += static_cast<double>(fm / sr);
		if (pc >= 1.0)
			pc -= 1.0;
		if (pm >= 1.0)
			pm -= 1.0;
		float c = std::sin(6.2831853f * static_cast<float>(pc));
		if (shape > 0.f)
			c = driveNorm * std::tanh(drive * c);
		float m = std::sin(6.2831853f * static_cast<float>(pm));
		float depth = ring * (1.f - 0.5f * chaos * std::fabs(lz * (1.f / 25.f) - 1.f));
		depth = depth < 0.f ? 0.f : depth;
		return c * (1.f - depth + depth * m);
	}
};

/// (lot 2412 moteurs 2) RESONA: a resonator struck at each strike, breathed on
/// between them (moteurs/Resona.hpp). Ratio = the MODEL by quarters (MODAL,
/// SYMPA, STRING, FM; its rest is STRING), Timbre = the brightness, Mod Indx = the
/// breath, Symmetry = the structure (at its rest 1: 0.25, nearly harmonic; down: the
/// partials, the strings part), Order = how long it rings.
struct ResonaSource {
	moteurs::rings::Voice v;
	moteurs::rings::Setting s;
	void setSampleRate(float rate) { v.setSampleRate(rate); }
	void reset() { v.reset(); }
	void start(float vel) { v.hit(0.4f + 0.6f * drones::clampf(vel, 0.f, 1.f)); }
	float process(float hz, float ratio, float timbre, float index, float symmetry, float order) {
		const int m = static_cast<int>(drones::clampf(ratio, 0.f, 1.f) * 4.f);
		s.model = m > 3 ? 3 : m;
		s.brightness = 0.15f + 0.85f * timbre;
		s.breath = index;
		s.structure = 1.f - 0.75f * symmetry;
		s.damping = 0.2f + 0.75f * order;
		s.position = 0.3f;
		s.tonicHz = hz * 0.5f;
		float a = 0.f, b = 0.f;
		v.process(hz, s, 0.f, a, b);
		return a - b;
	}
};

}  // namespace rosee
