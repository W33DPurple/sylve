#pragma once
// RACINE and SPORE (2026-12-24, lot 2412 moteurs): SID, the MOS 6581 of the
// Commodore 64: three oscillators, the third syncing and ringing the first, then
// ONE filter that saturates. A whole voice: its filter is its own.
// Pure C++17, nothing allocated.
//
// Written from the data sheet, not from an emulator: reSID is under the GPL
// (daglem/reSID; its licence file was not reachable the day of the lot), not a
// line nor a table of it is here.
// Sources (ref/moteurs/sid/SOURCES.md):
//   [D] the MOS 6581 data sheet (waitingforfriday.com/?p=661): triangle, sawtooth,
//       pulse of 12-bit width, noise "that changes at the oscillator's frequency";
//       two waves at once = a logical AND; SYNC resets oscillator 1 at oscillator
//       3's rate; RING puts, for the triangle of oscillator 1, its ring with
//       oscillator 3 (so RING plays a triangle here too); voice 3 can be left out of
//       the sum and still modulate; low-pass and high-pass 12 dB/oct, band-pass
//       6 dB each side, the modes add up (low + high = a notch).
//   [N] the noise: a register of 23 bits, taps 22 and 17, stepped sixteen times
//       a cycle, eight of its bits out (the common reading of the chip).
// (est.): the saturation of the filter and its lopsidedness, the range of the
// resonance (mild on the chip: Q about 0.7 to 1.7; it goes to 6 here so that the
// control is heard to its end), voice 2's detune, the arpeggio (a habit of the
// players, a step each screen, 50 Hz, not of the chip).
#include "../../core/MoteurParts.hpp"

namespace racine {

struct SidSource {
	enum Wave { W_SAW, W_TRI, W_PULSE, W_NOISE, W_SAWPLS, W_TRISAW };
	struct Voice {
		float t = 0.f;
		float was = 0.f;
		uint32_t lfsr = 0x7FFFF8u;
		core::mot::Edge edge;
		bool wrapped = false;
		float wrapX = 0.f;
		void reset() {
			t = was = 0.f;
			lfsr = 0x7FFFF8u;
			edge.reset();
			wrapped = false;
		}
		static float noiseOf(uint32_t r) {  // [N] bits 20 18 14 11 9 5 2 0
			const uint32_t v = ((r >> 20) & 1u) << 7 | ((r >> 18) & 1u) << 6 | ((r >> 14) & 1u) << 5 | ((r >> 11) & 1u) << 4 | ((r >> 9) & 1u) << 3 |
			                   ((r >> 5) & 1u) << 2 | ((r >> 2) & 1u) << 1 | (r & 1u);
			return static_cast<float>(v) * (1.f / 127.5f) - 1.f;
		}
		float at(float p, int wave, float pw, float ring) const {
			switch (wave) {
				case W_TRI: return (4.f * std::fabs(p - 0.5f) - 1.f) * ring;
				case W_PULSE: return p < pw ? 1.f : -1.f;
				case W_NOISE: return noiseOf(lfsr);
				case W_SAWPLS: return p < pw ? 2.f * p - 1.f : -1.f;  // [D] AND: the ramp where the pulse is high, else 0
				case W_TRISAW: {                                       // [D] AND, on the converter's 12 bits
					const int s = static_cast<int>(p * 4095.f), tr = static_cast<int>((p < 0.5f ? 2.f * p : 2.f - 2.f * p) * 4095.f);
					return static_cast<float>(s & tr) * (1.f / 1023.5f) - 1.f;
				}
				default: return 2.f * p - 1.f;
			}
		}
		/// `sync` at syncX samples ago, `ring` the sign of the third oscillator now, flipped ringX ago when `flip`.
		float process(float inc, int wave, float pw, bool sync, float syncX, float ring, bool flip, float ringX) {
			wrapped = false;
			const float t0 = t;
			if (sync) {
				float before = t0 + inc * (1.f - syncX);
				before -= std::floor(before);
				t = syncX * inc;
				if (wave != W_NOISE)
					edge.step(at(0.f, wave, pw, ring) - at(before, wave, pw, ring), syncX);
				wrapped = true;
				wrapX = syncX;
			}
			else {
				t = t0 + inc;
				const bool pulse = wave == W_PULSE || wave == W_SAWPLS;
				if (pulse && t0 < pw && t >= pw)
					edge.step(wave == W_PULSE ? -2.f : -2.f * pw, (t - pw) / inc);
				if (t >= 1.f) {
					t -= 1.f;
					wrapped = true;
					wrapX = t / inc;
					if (wave == W_SAW)
						edge.step(-2.f, wrapX);
					else if (wave == W_PULSE)
						edge.step(2.f, wrapX);
				}
				if (flip && wave == W_TRI)
					edge.step(2.f * at(t, wave, pw, ring), ringX);
			}
			if (wave == W_NOISE) {
				const int k0 = static_cast<int>(t0 * 16.f);
				int n = (static_cast<int>(t * 16.f) + (t < t0 ? 16 : 0)) - k0;
				for (n = n < 0 ? 0 : (n > 16 ? 16 : n); n > 0; n--)
					lfsr = ((lfsr << 1) | (((lfsr >> 22) ^ (lfsr >> 17)) & 1u)) & 0x7FFFFFu;
			}
			return edge.out(at(t, wave, pw, ring));
		}
	};
	Voice v[3];
	core::mot::Dc dc;
	float sr = 48000.f, frame = 0.f;
	int step = 0;
	void setSampleRate(float rate) {
		sr = rate;
		dc.setSampleRate(rate);
	}
	void reset() {
		for (Voice& x : v)
			x.reset();
		dc.reset();
		frame = 0.f;
		step = 0;
	}
	/// A note: the arpeggio from its first step; `fixed`: the phases and the registers too.
	void start(bool fixed) {
		frame = 0.f;
		step = 0;
		if (fixed)
			for (Voice& x : v) {
				x.t = 0.f;
				x.lfsr = 0x7FFFF8u;
			}
	}
	/// Volts. `width` 0..1 = 50 % to 4 %, `voices` 0..1 the level of 2 and 3, `mod`
	/// OFF SYNC RING BOTH (of voice 1 by voice 3), `semi3` voice 3's interval, `arp` 0..6.
	float process(float hz, float width, float voices, int wave, int mod, float semi3, int arp) {
		static constexpr int kArp[7][4] = {{0, 0, 0, 0}, {0, 12, 0, 12}, {0, 7, 12, 7}, {0, 4, 7, 12}, {0, 3, 7, 12}, {0, 5, 10, 12}, {0, 12, 24, 12}};
		if (arp > 0) {
			frame += 50.f / sr;
			if (frame >= 1.f) {
				frame -= 1.f;
				step = (step + 1) & 3;
			}
			const int semi = kArp[arp > 6 ? 6 : arp][step];
			if (semi)
				hz *= core::mot::exp2(static_cast<float>(semi) / 12.f);
		}
		const float pw = 0.5f - 0.46f * core::mot::clamp(width, 0.f, 1.f);
		const float inc = core::mot::clamp(hz / sr, 1e-7f, 0.4f);
		const float inc3 = core::mot::clamp(inc * core::mot::exp2(semi3 / 12.f), 1e-7f, 0.4f);
		const float inc2 = core::mot::clamp(inc * 1.0046f, 1e-7f, 0.4f);  // (est.) 8 cents
		const bool high = v[2].t < 0.5f;
		const float c = v[2].process(inc3, wave, pw, false, 0.f, 1.f, false, 0.f);
		const bool highNow = v[2].t < 0.5f;
		const float ringX = highNow ? v[2].wrapX : (v[2].t - 0.5f) / inc3;
		const bool ring = mod >= 2;
		const float a = v[0].process(inc, ring ? static_cast<int>(W_TRI) : wave, pw, (mod == 1 || mod == 3) && v[2].wrapped, v[2].wrapX,
		                             ring && !highNow ? -1.f : 1.f, ring && high != highNow, ringX);
		const float b = v[1].process(inc2, wave, pw, false, 0.f, 1.f, false, 0.f);
		return dc.process(4.2f * (a + 0.7f * voices * (b + c)) / (1.f + 0.5f * voices));
	}
};

struct SidFilter {
	core::mot::Svf f;
	float sr = 48000.f, mLp = 1.f, mBp = 0.f, mHp = 0.f, glide = 0.005f;
	bool primed = false;
	void setSampleRate(float rate) {
		sr = rate;
		glide = 1.f - std::exp(-1.f / (0.004f * rate));
	}
	void reset() {
		f.reset();
		primed = false;
	}
	/// `mode` LP BP HP NOTCH (low + high, [D]); `grit` 0..1 how hard the filter is hit.
	float process(float x, float hz, float reso, int mode, float grit) {
		const float lp = mode == 0 || mode == 3 ? 1.f : 0.f, bp = mode == 1 ? 1.f : 0.f, hp = mode >= 2 ? 1.f : 0.f;
		const float gl = primed ? glide : 1.f;
		primed = true;
		mLp += gl * (lp - mLp);
		mBp += gl * (bp - mBp);
		mHp += gl * (hp - mHp);
		const float k = 1.4f - 1.24f * core::mot::clamp(reso, 0.f, 1.f);
		// the chip's NMOS stages: they bend early and more on one side (est.)
		const float pre = 1.f + 5.f * grit * grit, head = 9.f - 5.f * grit, lean = 0.22f * grit;
		const float in = head * (core::mot::sat(pre * x / head + lean) - lean * (1.f - 0.3f * lean * lean));
		f.step(in, core::mot::warp(hz, sr), k);
		f.bound(10.f - 4.f * grit);
		if (!std::isfinite(f.s1 + f.s2))
			reset();
		return (mLp * f.lp + mBp * f.bp + mHp * f.hp) / (1.f + 0.9f * grit);
	}
};

}  // namespace racine
