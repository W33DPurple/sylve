#pragma once
// BRUME (lot 2412, moteurs): BASCHET, a wet finger rubbing the glass rods of the
// Cristal Baschet (Bernard and Francois Baschet, 1952). Pure C++17, nothing
// allocated, nothing locked, no Rack header.
//
// What is published (ref/moteurs/baschet/SOURCES.md):
//   * a glass rod is rubbed by a wet finger, it is held by an assembly of
//     threaded shafts that gives the pitch; large metal panels or cones radiate;
//     thin metal rods, the whiskers, enrich the higher harmonics (FA2023, 1);
//   * the resonator alone is governed by a single mode, a maximum of mobility,
//     and sounds by friction: stick-slip of the finger (FA2023, 2.2; Acta
//     Acustica 2023: the two gestures are the finger's speed and its force);
//   * a whisker has a large collection of modes: when one of them falls on a
//     harmonic of the note, that harmonic stands out (FA2023, 2 and figure 4).
// So here, for each note held: one mode (trapezoidal state-variable resonator,
// tuned to the note), a finger that moves at a steady speed over it, a friction
// force that falls with the slip speed, solved with the mode at every sample
// (Newton, one solution only: see `cap`), and three modes of a whisker fed by
// that force. The players' pressure (the note's amp) is the finger's force: a
// light touch hardly speaks, a heavier one swells and brightens.
// (est.): the friction curve 2u/(1+u^2) (a common smooth curve; the paper's
// identified law was not available), the dampings, the whisker's ratios, the
// panel's modes, the range of every setting; a floor under the force (a rod
// always speaks, whatever the settings). The friction pulls the pitch down (up
// to a tone at the top of Force): what it does in phase with the rod's place is
// measured as it plays and the rod is tuned up by as much (est., 1 or 2 cents
// left; more at the very top of Force on a slow finger). The whisker is fed by the rod and
// does not push back on it (in the paper the two are coupled).
#include <cmath>
#include <cstdint>

namespace brume {
namespace baschet {

enum BaschetN { BA_FORCE, BA_SPEED, BA_GRIP, BA_RING, BA_WHISK, BA_TUNE, BA_PANEL, BA_HAND, BA_COUNT };

constexpr float kPi = 3.14159265f;
inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

/// Two integrators, band-pass out (its peak: 1 / damping).
struct Mode {
	float a1 = 0.f, a2 = 0.f, k = 1.f, s1 = 0.f, s2 = 0.f;
	void set(float hz, float damp, float sr) {
		float g = std::tan(kPi * std::fmin(hz, 0.45f * sr) / sr);
		k = damp;
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		gg = g;
	}
	float gg = 0.f;
	void clear() { s1 = s2 = 0.f; }
	/// Its speed under force `u`.
	float run(float u) {
		float v = a1 * s1 + a2 * (u - s2);
		push(v);
		return v;
	}
	/// Takes speed `v`; its place then.
	float push(float v) {
		const float x = s2 + gg * v;
		s1 = 2.f * v - s1;
		s2 += 2.f * gg * v;
		return x;
	}
};

struct Baschet {
	static constexpr int kV = 8, kW = 3, kP = 5;
	struct Voice {
		Mode rod, whisk[kW];
		float hp = 0.f, vf = 0.f, slow = 0.f, aim = 0.f, setHz = -1.f, whiskOn[kW] = {};
		float xm = 0.f, pm = 0.f, xx = 0.f, xp = 0.f, corr = 1.f, last = 0.f, q = 0.001f, loud = 0.f, even = 1.f, evenTo = 1.f;  // the pull of the friction, measured
		bool live = false;
	};
	Voice v[kV];
	Mode panel[2][kP];
	uint32_t seed = 0xBA5C4E7u;
	float sr = 48000.f, dampSet = -1.f, tuneSet = -1.f;
	int count = 0;
	bool panelSet = false;
	void setSampleRate(float rate) {
		sr = rate;
		reset();
	}
	void reset() {
		for (auto& x : v)
			x = Voice();
		for (auto& side : panel)
			for (auto& m : side)
				m.clear();
		dampSet = tuneSet = -1.f;
		count = 0;
		panelSet = false;
	}
	float bi() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return static_cast<float>(static_cast<int32_t>(seed)) * (1.f / 2147483648.f);
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		if (in.sampleRate != sr)
			setSampleRate(in.sampleRate);
		const float* n = in.native;
		l = r = 0.f;
		if (!panelSet) {  // (est.) five modes of a metal sheet a side, not the same left and right
			static const float hz[2][kP] = {{187.f, 331.f, 563.f, 947.f, 1610.f}, {203.f, 307.f, 611.f, 883.f, 1730.f}};
			for (int s = 0; s < 2; s++)
				for (int i = 0; i < kP; i++)
					panel[s][i].set(hz[s][i], 0.12f, sr);
			panelSet = true;
		}
		const bool tick = count == 0;
		count = (count + 1) & 15;
		const float bright = clamp01(in.timbre);
		const float force = 0.03f * std::exp2(2.9f * clamp01(n[BA_FORCE] + 0.8f * (in.position - 0.5f)));  // 0.03 .. 0.22
		const float speed = 0.2f + 0.6f * clamp01(n[BA_SPEED]);
		const float x0 = 0.12f - 0.075f * clamp01(n[BA_GRIP]);
		const float damp = 0.009f * std::exp2(-3.2f * clamp01(n[BA_RING]));
		// (est.) RING is the metal's too: its whiskers from dull and wide to long and narrow.
		const float metal = 0.1f * std::exp2(-4.64f * clamp01(n[BA_RING]));
		// Under this force the rod would not start: 2.5 times where the fall of the
		// friction at the finger's speed makes up for the damping.
		const float us = speed / x0, floorN = 2.5f * damp * x0 / std::fmax(2.f * (us * us - 1.f) / ((1.f + us * us) * (1.f + us * us)), 0.004f);
		const float whisk = 0.5f * std::sqrt(metal * 50.f) * clamp01(n[BA_WHISK]);
		const float hand = clamp01(n[BA_HAND]);
		const float pan = 0.5f * in.spread;
		float feed = 0.f;
		for (int i = 0; i < kV; i++) {
			const auto& vi = in.v[i];
			Voice& x = v[i];
			if (vi.amp <= 0.f) {
				if (x.live)
					x = Voice();
				continue;
			}
			x.live = true;
			if (tick) {
				float hz = vi.hz * std::exp2((in.pitchCents + in.rowSpread * ((i & 1) ? 3.f : -3.f) * static_cast<float>((i + 1) >> 1) * 0.5f) / 1200.f);
				hz = std::fmin(std::fmax(hz, 16.f), 0.4f * sr);
				if (x.xx > 1e-5f) {
					float t = 1.f - x.last * x.xp / x.xx;
					t = t < 0.6f ? 0.6f : (t > 1.3f ? 1.3f : t);
					x.corr += (std::pow(t, -0.585f) - x.corr) * 16.f * x.q;
				}
				x.rod.set(hz * x.corr, damp, sr);
				if (hz != x.setHz || damp != dampSet || n[BA_TUNE] != tuneSet) {
					x.setHz = hz;
					x.q = 1.f / (std::fmax(0.04f, 3.f / hz) * sr);
					static const float ratio[kW] = {1.f, 1.97f, 3.06f};  // (est.) a thin bar's crowded modes
					for (int w = 0; w < kW; w++) {
						float h = hz * n[BA_TUNE] * ratio[w];
						x.whiskOn[w] = h < 0.4f * sr ? 1.f / (1.f + 0.6f * static_cast<float>(w)) : 0.f;
						x.whisk[w].set(h, metal, sr);
					}
				}
				if (i == lastLive(in)) {
					dampSet = damp;
					tuneSet = n[BA_TUNE];
				}
				x.evenTo = std::pow(0.3f / (x.loud + 0.06f), 0.38f);
				// The hand: its speed wanders (a new aim now and then).
				if (bi() > 1.f - 2.f * 16.f * 2.5f / sr)
					x.aim = bi();
				x.slow += (x.aim - x.slow) * (16.f * 4.f / sr);
			}
			const float amp = vi.amp;
			float vf = speed * (1.f + hand * (0.35f * x.slow + 0.10f * bi()));
			// The force on the glass: the settings, the player's pressure.
			float N = std::fmax(force * (0.35f + 0.65f * amp), floorN);
			const float cap = 2.f * x0 / x.rod.a2;  // under this the equation below has one solution
			if (N > cap)
				N = cap;
			const float free = x.rod.a1 * x.rod.s1 - x.rod.a2 * x.rod.s2;
			const float c = x.rod.a2 * N, inv = 1.f / x0;
			float V = free, phi = 0.f;
			for (int k = 0; k < 3; k++) {
				const float u = (vf - V) * inv, d = 1.f / (1.f + u * u);
				phi = 2.f * u * d;
				const float dphi = 2.f * (1.f - u * u) * d * d;
				V -= (V - free - c * phi) / (1.f + c * dphi * inv);
			}
			{
				const float u = (vf - V) * inv;
				phi = 2.f * u / (1.f + u * u);
			}
			V = free + c * phi;
			{
				const float at = x.rod.push(V) - x.xm, ph = phi - x.pm;
				x.xm += x.q * at;
				x.pm += x.q * ph;
				x.xx += x.q * (at * at - x.xx);
				x.xp += x.q * (at * ph - x.xp);
				x.last = N;
			}
			// What is heard: the rod's motion, the edge of the friction, the whisker.
			x.hp += (phi - x.hp) * (1.5f * x.setHz / sr);
			const float edge = phi - x.hp;
			float w = 0.f;
			if (whisk > 0.f)
				for (int k = 0; k < kW; k++)
					if (x.whiskOn[k] > 0.f)
						w += x.whiskOn[k] * x.whisk[k].run(edge);
			// (est.) A finger that presses more bites more: the edge and the metal come up.
			const float press = clamp01(n[BA_FORCE] + 0.8f * (in.position - 0.5f)) * (0.3f + 0.7f * std::fmin(amp, 1.5f));
			float y = 0.75f * V / speed + (0.3f + 1.5f * press) * ((0.15f + 1.6f * bright * bright) * edge + whisk * w);
			// (est.) The rod's level held within a few dB as the settings move: the
			// metal's modes stand 20 dB out when a harmonic falls on them.
			x.loud += (y * y - x.loud) * (4.f / sr);
			x.even += (x.evenTo - x.even) * (1.f / 16.f);
			y *= amp * x.even;
			const float p = pan * ((i & 1) ? 1.f : -1.f);
			l += y * (1.f - p);
			r += y * (1.f + p);
			feed += y;
		}
		const float pa = clamp01(n[BA_PANEL]);
		float pl = 0.f, pr = 0.f;
		for (int i = 0; i < kP; i++) {
			pl += panel[0][i].run(feed) * ((i & 1) ? -1.f : 1.f);
			pr += panel[1][i].run(feed) * ((i & 1) ? -1.f : 1.f);
		}
		const float dry = 1.f - 0.45f * pa;
		l = kLevel * (dry * l + 0.28f * pa * pl);
		r = kLevel * (dry * r + 0.28f * pa * pr);
	}
	static constexpr float kLevel = 0.8f;
	template <class In>
	static int lastLive(const In& in) {
		int a = 0;
		for (int i = 0; i < kV; i++)
			if (in.v[i].amp > 0.f)
				a = i;
		return a;
	}
};

}  // namespace baschet
}  // namespace brume
