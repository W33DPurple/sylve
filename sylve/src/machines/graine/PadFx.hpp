#pragma once
// (lot 1212 graine3, point 8) The pad effects of the SP-404, held: row 6 of
// the pads (Note and Track views), one at a time, on GRAINE's main output.
// TAPE STOP (the tape slows to nothing), SPEED UP (the last beat looped, its
// pitch rising an octave), STUTTER 1/4, 1/8, 1/16 (the last piece looped),
// SCATTER (sixteenths of the last bar in disorder, some backwards), REVERSE
// (the last two beats backwards), HALF (the tape at half speed). Let go: the
// live sound again, crossfaded. The ring is allocated once (never on the audio
// thread); at rest it costs one write a sample, then nothing once silent
// (tests/test_lot1212_graine3_padfx.cpp). Pure C++17.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace graine {

struct PadFx {
	enum Fx { FX_STOP, FX_SPEEDUP, FX_STUT4, FX_STUT8, FX_STUT16, FX_SCATTER, FX_REVERSE, FX_HALF, FX_COUNT };
	static constexpr const char* name(int f) {
		return f == FX_STOP ? "TAPE STOP" : f == FX_SPEEDUP ? "SPEED UP" : f == FX_STUT4 ? "STUTTER 1/4" : f == FX_STUT8 ? "STUTTER 1/8"
		     : f == FX_STUT16 ? "STUTTER 1/16" : f == FX_SCATTER ? "SCATTER" : f == FX_REVERSE ? "REVERSE" : f == FX_HALF ? "HALF SPEED" : "-";
	}
	static constexpr int kRing = 1 << 19;  // frames: 10.9 s at 48 kHz
	std::vector<float> ring;
	int w = 0;            // where the next frame is written
	int quiet = kRing;    // frames written silent in a row (a whole ring: nothing more to write)
	int fx = -1;          // the effect held (-1: none)
	int cur = -1;         // the effect heard (held, or let go and fading out)
	float mix = 0.f;      // 0 = live, 1 = the effect
	float mixStep = 0.f;
	bool frozen = false;  // the ring kept (a loop of what was)
	double rp = 0.0, rate = 1.0, segA = 0.0, segLen = 1.0, beat = 24000.0, t = 0.0;
	uint32_t rng = 0x1234567u;
	int dir = 1;

	PadFx() : ring(static_cast<size_t>(kRing) * 2u, 0.f) {}
	bool on() const { return fx >= 0 || mix > 0.f; }
	/// Pad `f` pressed (a beat = `beatFrames`); `sr` for the fades.
	void press(int f, double beatFrames, float sr) {
		if (f < 0 || f >= FX_COUNT)
			return;
		beat = beatFrames > 64.0 ? beatFrames : 24000.0;
		fx = cur = f;
		t = 0.0;
		rate = f == FX_HALF ? 0.5 : 1.0;
		dir = f == FX_REVERSE ? -1 : 1;
		frozen = f != FX_STOP && f != FX_HALF;
		const double now = static_cast<double>(w);
		segLen = f == FX_STUT8 ? beat * 0.5 : f == FX_STUT16 ? beat * 0.25 : f == FX_SCATTER ? beat * 4.0 : f == FX_REVERSE ? beat * 2.0 : beat;
		if (segLen > kRing / 2)
			segLen = kRing / 2;
		segA = now - segLen;
		rp = frozen ? (f == FX_REVERSE ? now - 1.0 : segA) : now;
		mixStep = 1.f / (0.005f * sr);
	}
	void release(int f) {
		if (f != fx)
			return;
		fx = -1;
	}
	/// The audio thread, nothing to play: the ring filled with silence until it is all silent.
	void idle() {
		if (quiet >= kRing || fx >= 0 || mix > 0.f)
			return;
		ring[static_cast<size_t>(w) * 2u] = ring[static_cast<size_t>(w) * 2u + 1u] = 0.f;
		w = (w + 1) & (kRing - 1);
		quiet++;
	}
	void read(double p, float& l, float& r) const {
		double f = std::floor(p);
		const float u = static_cast<float>(p - f);
		const int i = static_cast<int>(static_cast<int64_t>(f) & (kRing - 1)), j = (i + 1) & (kRing - 1);
		l = ring[static_cast<size_t>(i) * 2u] * (1.f - u) + ring[static_cast<size_t>(j) * 2u] * u;
		r = ring[static_cast<size_t>(i) * 2u + 1u] * (1.f - u) + ring[static_cast<size_t>(j) * 2u + 1u] * u;
	}
	/// One frame through: (l, r) live in, out what is heard.
	void process(float& l, float& r) {
		if (!frozen || fx < 0) {  // written: the live sound (frozen only while a loop is held)
			ring[static_cast<size_t>(w) * 2u] = l;
			ring[static_cast<size_t>(w) * 2u + 1u] = r;
			w = (w + 1) & (kRing - 1);
			quiet = l == 0.f && r == 0.f ? (quiet < kRing ? quiet + 1 : quiet) : 0;
		}
		if (fx < 0 && mix <= 0.f)
			return;
		mix += fx >= 0 ? mixStep : -mixStep;
		mix = mix < 0.f ? 0.f : (mix > 1.f ? 1.f : mix);
		if (mix <= 0.f) {
			frozen = false;
			return;
		}
		float a, b;
		effect(a, b);
		l += (a - l) * mix;
		r += (b - r) * mix;
	}

private:
	/// The effect's frame, the head moved on.
	void effect(float& l, float& r) {
		t += 1.0;
		const double seam = 96.0;  // a 2 ms fade at a loop's seam (at 48 kHz)
		float g = 1.f;
		switch (cur) {
			case FX_STOP: {
				const double T = beat * 2.0;  // two beats to a stop
				rate = t < T ? (1.0 - t / T) * (1.0 - t / T) : 0.0;
				read(rp, l, r);
				rp += rate;
				g = static_cast<float>(std::min(1.0, rate / 0.04));  // the last of it fades: no DC left
				l *= g;
				r *= g;
				return;
			}
			case FX_HALF:
				if (static_cast<double>(w) - rp > kRing - 4096)  // too far behind: back to now
					rp = w;
				read(rp, l, r);
				rp += 0.5;
				return;
			case FX_SPEEDUP: {
				const double T = beat * 4.0;
				rate = 1.0 + (t < T ? t / T : 1.0);  // up an octave over a bar
				break;
			}
			case FX_SCATTER: {
				const double piece = beat * 0.25;
				if (std::fmod(t, piece) < 1.0) {  // a new sixteenth: somewhere in the bar
					rng ^= rng << 13;
					rng ^= rng >> 17;
					rng ^= rng << 5;
					const int k = static_cast<int>(rng % 16u);
					dir = (rng >> 8) % 4u == 0u ? -1 : 1;
					rp = segA + k * piece + (dir < 0 ? piece - 1.0 : 0.0);
				}
				const double in = std::fmod(t, piece);
				g = static_cast<float>(std::min(1.0, std::min(in, piece - in) / seam));
				read(rp, l, r);
				rp += dir;
				l *= g;
				r *= g;
				return;
			}
			default: break;
		}
		// A loop of [segA, segA + segLen), forward (or backward: REVERSE).
		double rel = rp - segA;
		if (rel >= segLen)
			rel -= segLen * std::floor(rel / segLen);
		if (rel < 0.0)
			rel += segLen * std::ceil(-rel / segLen);
		rp = segA + rel;
		g = static_cast<float>(std::min(1.0, std::min(rel, segLen - rel) / seam));
		read(rp, l, r);
		l *= g;
		r *= g;
		rp += dir * rate;
	}
};

}  // namespace graine
