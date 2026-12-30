#pragma once
// BRUME (lot 2412, moteurs): SCANNED, the scanned synthesis of Bill Verplank,
// Max Mathews and Rob Shaw (Interval Research, 1998-2000), with the hammers of
// the Qu-Bit Scanned. Pure C++17, nothing allocated, nothing locked.
//
// What is published (ref/moteurs/scanned/SOURCES.md):
//   * a slow object (its motions under some 15 Hz) read round and round at the
//     pitch: the pitch is the reading's, the timbre is the object's motion;
//   * the circular string of appendix A: masses, springs between neighbours (K),
//     springs to the earth (C), damping (D), forces f:
//       a = (K (x[i-1] - 2 x[i] + x[i+1]) - C x[i] - D v[i] + f[i]) / M
//   * the Qu-Bit module strikes it with a hammer whose shape is chosen (sine,
//     saw, noise, two pulses), STRENGTH keeps some of that shape, DAMPING goes
//     from short notes to motions that last for days.
// So here, for each note held: a ring of 64 masses, moved 600 times a second
// (its own clock: the same at any sample rate and block), read with a cubic
// between the masses and a line between two moves. The ring's shape is
// smoothed before it is read as the note goes up (nothing over the top).
// (est.): 64 masses, the 600 Hz, the ranges, the level held as the motion
// dies, the ring's place at rest: STRENGTH times the hammer's shape (a circle in the paper).
#include <cmath>
#include <cstdint>

namespace brume {
namespace scanned {

enum ScannedN { SC_HAMMER, SC_STRENGTH, SC_DAMP, SC_TENSION, SC_CENTRE, SC_STRIKE, SC_STIR, SC_COUNT };
constexpr const char* kHammerSteps = "SINE|SAW|NOISE|PULSES";
constexpr const char* kStrikeSteps = "NOTE|4 BARS|2 BARS|BAR|1/2|1/4|1/8";
/// The hammer's period in beats (0: when the note begins only).
constexpr float kStrikeBeats[7] = {0.f, 16.f, 8.f, 4.f, 2.f, 1.f, 0.5f};

constexpr float kPi = 3.14159265f;
inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

struct Scanned {
	static constexpr int kV = 8, kN = 64;
	static constexpr float kStep = 1.f / 600.f;
	struct Voice {
		float hand = 0.f;  // the push of the hand, its place, the steps it lasts
		int handAt = 0, handFor = 0;
		float x[kN], s[kN];                   // the ring: its place, its speed
		float a[kN + 3], b[kN + 3];           // what is read: the move before, this one
		double ph = 0.0;
		float hit = 0.f;                      // the hammer, still pushing (seconds)
		bool live = false;
	};
	Voice v[kV];
	float shape[kN] = {};
	int shapeOf = -1;
	float shapeAt = -1.f;
	double clock = 0.0;
	float lastBeat = 0.f;
	uint32_t seed = 0x5CA22EDu;
	float sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		reset();
	}
	void reset() {
		for (auto& x : v)
			x.live = false;
		clock = 0.0;
		shapeOf = -1;
	}
	float bi() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return static_cast<float>(static_cast<int32_t>(seed)) * (1.f / 2147483648.f);
	}
	/// The hammer's shape, no mean, RMS 1; `at` (0..1) squeezes it on one side.
	void makeShape(int kind, float at) {
		uint32_t h = 0x1D872B41u;
		float mean = 0.f, run = 0.f;
		const float knee = 0.08f + 0.84f * at;
		for (int i = 0; i < kN; i++) {
			float p = static_cast<float>(i) / kN;
			p = p < knee ? 0.5f * p / knee : 0.5f + 0.5f * (p - knee) / (1.f - knee);
			float y;
			switch (kind) {
				case 0: y = std::sin(2.f * kPi * p); break;
				case 1: y = 1.f - 2.f * p; break;
				case 2:
					h ^= h << 13;
					h ^= h >> 17;
					h ^= h << 5;
					run += 0.7f * (static_cast<float>(static_cast<int32_t>(h)) * (1.f / 2147483648.f) - run);
					y = run;
					break;
				default: y = (p > 0.08f && p < 0.2f ? 1.f : 0.f) - (p > 0.58f && p < 0.7f ? 1.f : 0.f); break;
			}
			shape[i] = y;
			mean += y / kN;
		}
		float e = 0.f;
		for (float& y : shape) {
			y -= mean;
			e += y * y / kN;
		}
		e = 1.f / std::sqrt(std::fmax(e, 1e-6f));
		for (float& y : shape)
			y *= e;
	}
	/// What is read of the ring: smoothed for the note, its level held.
	void view(Voice& o, float* to, float hz, float dark) {
		float t[kN + 2];
		float mean = 0.f;
		for (int i = 0; i < kN; i++)
			mean += o.x[i] / kN;
		for (int i = 0; i < kN; i++)
			t[i + 1] = o.x[i] - mean;
		// [w 1-2w w], n times: the harmonics over 0.4 sr under -40 dB.
		const float top = std::fmin(0.4f * sr / hz, 32.f) * (1.f - 0.93f * dark);
		const float q = static_cast<float>(kN) / (kPi * std::fmax(top, 1.f));
		float passes = 4.5f * q * q - 1.f;
		for (int k = 0; k < 60 && passes > 0.f; k++, passes -= 1.f) {
			const float w = 0.25f * std::fmin(passes, 1.f);
			t[0] = t[kN];
			t[kN + 1] = t[1];
			float before = t[0];
			for (int i = 1; i <= kN; i++) {
				const float here = t[i];
				t[i] = here + w * (before - 2.f * here + t[i + 1]);
				before = here;
			}
		}
		float e = 0.f;
		for (int i = 1; i <= kN; i++)
			e += t[i] * t[i] / kN;
		// Loud as 1 while it moves, down with it once under a tenth.
		const float g = 1.f / std::sqrt(e + 0.01f);
		for (int i = 0; i < kN; i++)
			to[i + 1] = g * t[i + 1];
		to[0] = to[kN];
		to[kN + 1] = to[1];
		to[kN + 2] = to[2];
	}
	void strike(Voice& o) { o.hit = 0.02f; }
	template <class In>
	void process(const In& in, float& l, float& r) {
		if (in.sampleRate != sr)
			setSampleRate(in.sampleRate);
		const float* n = in.native;
		l = r = 0.f;
		clock += 1.0 / (sr * kStep);
		const bool step = clock >= 1.0;
		if (step)
			clock -= 1.0;
		float K = 0.f, C = 0.f, D = 0.f, keep = 0.f, stir = 0.f, dark = 0.f;
		bool hitAll = false;
		bool starts = false;
		for (int i = 0; i < kV; i++)
			starts = starts || (in.v[i].amp > 0.f && !v[i].live);
		if (step || starts) {  // a note that begins takes the hammer's shape of now
			int ham = static_cast<int>(std::lround(n[SC_HAMMER]));
			ham = ham < 0 ? 0 : (ham > 3 ? 3 : ham);
			const float at = clamp01(in.position);
			if (ham != shapeOf || std::fabs(at - shapeAt) > 0.004f) {
				makeShape(ham, at);
				shapeOf = ham;
				shapeAt = at;
			}
		}
		if (step) {
			// The slowest wave of the ring: 0.1 .. 6 Hz; the earth springs: 0 .. 5 Hz.
			const float w1 = 2.f * kPi * 0.1f * std::exp2(5.9f * clamp01(n[SC_TENSION]));
			const float s1 = 2.f * std::sin(kPi / kN);
			K = std::fmin((w1 / s1) * (w1 / s1), 0.8f / (kStep * kStep));
			const float wc = 2.f * kPi * 5.f * clamp01(n[SC_CENTRE]) * clamp01(n[SC_CENTRE]);
			C = wc * wc + 0.4f;
			D = 0.02f * std::exp2(9.f * clamp01(n[SC_DAMP]));  // a minute .. a tenth of a second
			keep = clamp01(n[SC_STRENGTH]);
			stir = clamp01(n[SC_STIR]);
			dark = in.timbre < 0.5f ? 1.f - 2.f * clamp01(in.timbre) : 0.f;
			int st = static_cast<int>(std::lround(n[SC_STRIKE]));
			st = st < 0 ? 0 : (st > 6 ? 6 : st);
			if (st > 0) {
				const float per = kStrikeBeats[st];
				hitAll = std::floor(in.beat / per) != std::floor(lastBeat / per);
			}
			lastBeat = in.beat;
		}
		const float t = static_cast<float>(clock);
		const float sharp = in.timbre > 0.5f ? 2.f * clamp01(in.timbre) - 1.f : 0.f;
		for (int i = 0; i < kV; i++) {
			const auto& vi = in.v[i];
			Voice& o = v[i];
			if (vi.amp <= 0.f) {
				o.live = false;
				continue;
			}
			const float hz = std::fmin(vi.hz * std::exp2((in.pitchCents + in.rowSpread * ((i & 1) ? 2.5f : -2.5f)) / 1200.f), 0.4f * sr);
			if (!o.live) {
				o = Voice();
				for (int k = 0; k < kN; k++) {
					o.x[k] = shape[k];
					o.s[k] = 0.f;
				}
				view(o, o.b, hz, 0.f);
				for (int k = 0; k < kN + 3; k++)
					o.a[k] = o.b[k];
				o.live = true;
			}
			if (step) {
				if (hitAll)
					strike(o);
				const float push = o.hit > 0.f ? 25.f / 0.02f : 0.f;  // the hammer: a speed, over 20 ms
				o.hit -= kStep;
				// The hand that stirs: a slow force on one place of the ring, moving round.
				if (--o.handFor <= 0) {  // 0.1 .. 0.3 s a push (est.)
					o.hand = bi();
					o.handAt = static_cast<int>(seed >> 8) & (kN - 1);
					o.handFor = static_cast<int>((0.2f + 0.1f * bi()) / kStep);
				}
				const int where = o.handAt;
				const float poke = stir * (0.3f + 0.7f * stir) * 150.f * o.hand;
				const float slow = 1.f / (1.f + kStep * D);
				float acc[kN], off[kN];  // off: how far each mass is from where it rests
				for (int k = 0; k < kN; k++)
					off[k] = o.x[k] - keep * shape[k];
				for (int k = 0; k < kN; k++) {
					const float a = off[(k + kN - 1) & (kN - 1)], b = off[(k + 1) & (kN - 1)];
					acc[k] = K * (a - 2.f * off[k] + b) - C * off[k] + push * shape[k];
				}
				for (int d = -4; d <= 4; d++)
					acc[(where + d) & (kN - 1)] += poke * (1.f - 0.2f * std::fabs(static_cast<float>(d)));
				for (int k = 0; k < kN; k++) {
					o.s[k] = (o.s[k] + kStep * acc[k]) * slow;
					o.x[k] += kStep * o.s[k];
					o.x[k] = o.x[k] > 20.f ? 20.f : (o.x[k] < -20.f ? -20.f : o.x[k]);
				}
				for (int k = 0; k < kN + 3; k++)
					o.a[k] = o.b[k];
				view(o, o.b, hz, dark);
			}
			o.ph += static_cast<double>(hz / sr);
			o.ph -= std::floor(o.ph);
			const float at = static_cast<float>(o.ph) * kN;
			int i0 = static_cast<int>(at);
			i0 = i0 >= kN ? kN - 1 : i0;
			const float f = at - static_cast<float>(i0);
			// A cubic through four masses, the two moves mixed first.
			float p[4];
			for (int k = 0; k < 4; k++)
				p[k] = o.a[i0 + k] + (o.b[i0 + k] - o.a[i0 + k]) * t;
			const float c1 = 0.5f * (p[2] - p[0]), c2 = p[0] - 2.5f * p[1] + 2.f * p[2] - 0.5f * p[3], c3 = 0.5f * (p[3] - p[0]) + 1.5f * (p[1] - p[2]);
			float y = ((c3 * f + c2) * f + c1) * f + p[1];
			// TIMBRE's upper half: the slope of the shape (its edges) mixed in.
			if (sharp > 0.f)
				y = (1.f - 0.5f * sharp) * y + 3.f * sharp * ((3.f * c3 * f + 2.f * c2) * f + c1);
			y *= vi.amp;
			const float pan = 0.6f * in.rowSpread * ((i & 1) ? 1.f : -1.f);
			l += y * (1.f - pan);
			r += y * (1.f + pan);
		}
		l *= kLevel;
		r *= kLevel;
	}
	static constexpr float kLevel = 0.42f;
};

}  // namespace scanned
}  // namespace brume
