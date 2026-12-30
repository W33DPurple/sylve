#pragma once
// BRUME (lot 2512, circuits): WEIRD, two square oscillators that get in each
// other's way, one that shakes the first, a low-pass that sings; after the Weird
// Sound Generator of Ray Wilson (Music From Outer Space). Pure C++17, nothing
// allocated, nothing locked.
//
// Documented by its author (ref/moteurs/weird/SOURCES.md): two voices, one filter; in
// each, oscillators round one gate of a CD40106:
//   WEIRD   the voice; ZANY (slow) shorts its resistor: the pitch steps up while ZANY
//           is high and comes back; ZANINESS how much; UNUSUAL turns ZANY's square into
//           nearly a triangle: the pitch glides;
//   WACKY   the second voice; WACKINESS: while it is low it holds WEIRD still, "a
//           hollow, sync-like effect"; WACKY TOO: heard as well;
//   a quick and deep ZANY sounds like bells; the filter is a low-pass of high Q.
// (est.): the filter's range and Q, the levels.
// Ours: the notes held are the voices (left and right by turns, a filter a side);
// where WACKY holds WEIRD, WACKY is the note, since it is its turn that is heard;
// ZANY goes by the tempo, or by the note (the bells are in tune); JUMP in semitones.
#include "../../core/MoteurParts.hpp"

namespace brume {
namespace weird {

enum WeirdN { WE_WACKY, WE_MEET, WE_ZANY, WE_JUMP, WE_GLIDE, WE_ODD, WE_DRIFT, WE_COUNT };
/// WACKINESS and WACKY TOO: OFF, both heard, the one held by the other, that and both heard.
constexpr const char* kMeetSteps = "OFF|TOO|HELD|HELD+TOO";
constexpr int kZanys = 11;
constexpr const char* kZanySteps = "4 BARS|2 BARS|BAR|HALF|BEAT|8TH|16TH|32ND|NOTE/2|NOTE|NOTE x2";
constexpr float kZanyBeats[8] = {16.f, 8.f, 4.f, 2.f, 1.f, 0.5f, 0.25f, 0.125f};
constexpr int kV = 8, kTick = 16;

struct Weird {
	struct Voice {
		float p = 0.f, q = 0.f, z = 0.f, sq = 1.f, high = 1.f, slow = 0.f, inc = 0.f, wInc = 0.f, zInc = 0.f, drift = 0.f, even = 1.f;
		core::mot::Edge e;
		bool live = false;
	};
	Voice v[kV];
	core::mot::Svf f[2];
	core::mot::Dc dc[2];
	float sr = 48000.f, too = 0.f, toTo = 0.f, k = 1.f, g = 0.1f, dg = 0.f, jump = 1.f, glide = 0.f, kGlide = 0.01f;
	int count = 0;
	bool first = true;
	uint32_t rng = 0x3E1Du;
	void setSampleRate(float rate) {
		sr = rate;
		dc[0].setSampleRate(rate);
		dc[1].setSampleRate(rate);
		reset();
	}
	void reset() {
		for (Voice& x : v)
			x = Voice();
		for (int s = 0; s < 2; s++) {
			f[s].reset();
			dc[s].reset();
		}
		count = 0;
		first = true;
	}
	float bi() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(static_cast<int32_t>(rng)) * (1.f / 2147483648.f);
	}
	static int step(float x, int n) {
		const int i = static_cast<int>(std::lround(x));
		return i < 0 ? 0 : (i >= n ? n - 1 : i);
	}
	template <class In>
	void tick(const In& in, int meet, int zany) {
		using core::mot::clamp;
		const float* n = in.native;
		const float ease = first ? 1.f : std::fmin(1.f, kTick / (0.012f * sr));
		toTo = meet & 1 ? 0.8f : 0.f;
		jump = std::round(clamp(n[WE_JUMP], 0.f, 24.f)) / 12.f;
		glide += (clamp(n[WE_GLIDE], 0.f, 1.f) - glide) * ease;
		const float odd = clamp(n[WE_ODD], 0.f, 1.f);
		k += (1.4f * (1.f - odd) * (1.f - odd) + 0.07f - k) * ease;
		// The filter follows the notes held by a third, so that a low chord keeps its body (est.).
		float sum = 0.f;
		int held = 0;
		for (int i = 0; i < kV; i++)
			if (in.v[i].amp > 0.f) {
				sum += std::log2(std::fmax(in.v[i].hz, 8.f) / 261.6256f);
				held++;
			}
		const float oct = 7.2f * clamp(in.timbre, 0.f, 1.f) + (held ? 0.33f * sum / static_cast<float>(held) : 0.f);
		const float to = core::mot::warp(70.f * core::mot::exp2(oct), sr);
		dg = first ? 0.f : (to - g) * 0.15f / kTick;
		if (first)
			g = to;
		const float ratio = core::mot::exp2(std::round(clamp(n[WE_WACKY], -24.f, 24.f)) / 12.f), drift = clamp(n[WE_DRIFT], 0.f, 1.f);
		const float beat = std::fmax(in.bpm, 20.f) / 60.f;
		const float apart = 1.5f * (clamp(in.position, 0.f, 1.f) - 0.5f);  // POSITION: WACKY beats with it, Hz
		wide = meet >= 2 ? 0.5f + 0.7f * (clamp(in.position, 0.f, 1.f) - 0.5f) : 0.5f;  // held, it cannot beat: how long WACKY holds
		for (int i = 0; i < kV; i++) {
			Voice& x = v[i];
			if (in.v[i].amp <= 0.f) {
				if (x.live)
					x = Voice();
				continue;
			}
			x.drift += (bi() - x.drift) * 0.004f;
			const float hz = in.v[i].hz * core::mot::exp2(in.pitchCents / 1200.f + 0.6f * drift * x.drift / 12.f);
			x.live = true;
			x.even = core::mot::exp2(-0.12f * clamp(std::log2(std::fmax(hz, 8.f) / 261.6256f), -4.f, 4.f));
			const bool heldBy = meet >= 2;
			// HELD: WACKY is the note, WEIRD the interval away; else WEIRD is.
			x.inc = clamp((heldBy ? hz * std::fmax(ratio, 0.25f) : hz) / sr, 1e-6f, 0.4f);
			x.wInc = clamp((heldBy ? hz : std::fmax(1.f, hz * ratio + 4.f * apart)) / sr, 1e-6f, 0.4f);
			x.zInc = zany < 8 ? beat / kZanyBeats[zany] / sr : hz * (zany == 8 ? 0.5f : (zany == 9 ? 1.f : 2.f)) / sr;
			if (zany < 8 && i == 0)
				kGlide = 1.f - std::exp(-1.f / (0.35f * std::fmin(2.f, kZanyBeats[zany] / beat) * sr));
		}
		first = false;
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		if (in.sampleRate != sr)
			setSampleRate(in.sampleRate);
		const int meet = step(in.native[WE_MEET], 4), zany = step(in.native[WE_ZANY], kZanys);
		if (count == 0)
			tick(in, meet, zany);
		count = count + 1 >= kTick ? 0 : count + 1;
		g += dg;
		too += (toTo - too) * 0.002f;
		float bus[2] = {0.f, 0.f}, all = 0.f;
		// ZANY by the tempo: one for all, on the beat
		float shared = 0.f;
		if (zany < 8) {
			const float t = in.beat / kZanyBeats[zany];
			shared = t - std::floor(t);
		}
		for (int i = 0; i < kV; i++) {
			Voice& x = v[i];
			if (!x.live)
				continue;
			// ZANY
			float when = 0.5f;
			bool again = false;
			if (zany < 8)
				x.z = shared;
			else if ((x.z += x.zInc) >= 1.f) {
				x.z -= 1.f;
				again = true;  // by the note: WEIRD starts again with it, the bell is in tune
				when = core::mot::clamp(x.z / x.zInc, 0.f, 1.f);
			}
			const float up = x.z < 0.5f ? 1.f : 0.f, round = x.z < 0.5f ? 2.f * x.z : 2.f - 2.f * x.z;
			x.slow += 0.02f * (up - x.slow);  // the transistor takes a moment (est.)
			const float shake = jump * (zany < 8 ? x.slow + glide * (round - x.slow) : up + glide * (round - up));
			// WACKY
			const float hadHigh = x.high;
			if ((x.q += x.wInc) >= 1.f)
				x.q -= 1.f;
			x.high = x.q < wide ? 1.f : -1.f;
			float moved = 0.f;
			if (x.high != hadHigh) {
				when = core::mot::clamp((x.high > 0.f ? x.q : x.q - wide) / x.wInc, 0.f, 1.f);
				moved += too * (x.high - hadHigh);
			}
			// WEIRD
			const float inc = shake > 0.0005f ? std::fmin(0.4f, x.inc * core::mot::exp2(shake)) : x.inc, had = x.sq;
			if (meet >= 2 && x.high < 0.f) {
				x.p = 0.f;
				x.sq = -1.f;
			}
			else {
				if (again || (meet >= 2 && hadHigh < 0.f))
					x.p = when * inc;
				else if ((x.p += inc) >= 1.f)
					x.p -= 1.f;
				x.sq = x.p < 0.5f ? 1.f : -1.f;
				if (x.sq != had && !again && x.high == hadHigh)
					when = core::mot::clamp((x.sq > 0.f ? x.p : x.p - 0.5f) / inc, 0.f, 1.f);
			}
			moved += x.sq - had;
			if (moved != 0.f)
				x.e.step(moved, when);
			const float y = x.e.out(x.sq + too * x.high) * in.v[i].amp * x.even;
			const float side = 0.5f * in.rowSpread * (i & 1 ? 1.f : -1.f);
			bus[0] += y * (1.f - side);
			bus[1] += y * (1.f + side);
			all += in.v[i].amp;
		}
		float out[2];
		const float lift = 1.f / (1.f + 0.45f / (k + 0.12f));  // it sings, it is not louder
		for (int s = 0; s < 2; s++) {
			const float x = dc[s].process(bus[s]);
			f[s].step(2.4f * core::mot::sat(x * (1.f / 2.4f)), g, k);
			f[s].bound(6.f);
			if (!std::isfinite(f[s].s1 + f[s].s2))
				f[s].reset();
			if (all <= 0.f && std::fabs(f[s].s1) + std::fabs(f[s].s2) < 1e-5f)
				f[s].reset();
			out[s] = 3.f * core::mot::sat(f[s].lp * lift);
		}
		l = kLevel * out[0];
		r = kLevel * out[1];
	}
	float wide = 0.5f;
	static constexpr float kLevel = 0.21f;
};

}  // namespace weird
}  // namespace brume
