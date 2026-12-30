#pragma once
// BRUME (lot 2412, moteurs): ANS, the photoelectric synthesizer of Evgeny
// Murzin (Moscow, 1937-1957). Pure C++17, nothing allocated, nothing locked.
//
// What is published (ref/moteurs/ans/SOURCES.md):
//   * five glass discs of 144 tracks give 720 pure tones at once, ten octaves,
//     72 to the octave (steps of 16.67 cents);
//   * a glass plate covered with black mastic is the score: what is scratched
//     lets the light of the tones there through; time runs along it, the pitch
//     up it, on a logarithmic scale;
//   * the plate moves past the reading slit at any speed, down to a standstill
//     (a chord held for ever), and the speed does not change the pitch;
//   * twenty amplifiers, one for each half octave, have their own gain.
// Here the plate is drawn by a throw of dice (IMAGE, its number) that the other
// encoders bend: how many strokes, their slope, their length, their height. A
// note held is the height the plate is hung at: the strokes are read over it.
// Each stroke is read as the machine reads it: a line between two tracks lights
// both, so a slope is a run of steady tones that melt into one another. The
// grid stands on C (est.: the machine's own anchor is not given), so that every
// note of the twelve is one of its tones: 0 cent off. The first stroke is the
// note itself, along the whole plate.
// (est.): twelve strokes a note, the shape of the drawing, the soft ends, the
// colour that stands for the twenty gains (TIMBRE), all the ranges.
#include <cmath>
#include <cstdint>

namespace brume {
namespace ans {

enum AnsN { AN_IMAGE, AN_STROKES, AN_SLOPE, AN_LENGTH, AN_HEIGHT, AN_CHORD, AN_SPEED, AN_COUNT };
constexpr int kImages = 100;
constexpr float kPi = 3.14159265f;
inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

struct Ans {
	static constexpr int kV = 8, kS = 12, kTick = 32;
	/// A stroke scratched on the plate, before the encoders bend it (all 0..1).
	struct Stroke {
		float at, len, up, slope, light, tie;
	};
	/// A tone of the discs: a rotating vector, its light moving to `to` in a tick.
	struct Tone {
		float c = 1.f, s = 0.f, dc = 1.f, ds = 0.f, g = 0.f, dg = 0.f;
		int track = -100000;
	};
	Stroke st[kS];
	Tone tone[kV][kS][2];
	bool live[kV] = {};
	int drawn = -1, count = 0;
	double head = 0.0;  // where the slit stands on the plate, 0..1
	uint32_t rng = 1u;
	float sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		reset();
	}
	void reset() {
		for (auto& a : tone)
			for (auto& b : a)
				for (auto& t : b)
					t = Tone();
		for (bool& b : live)
			b = false;
		count = 0;
		drawn = -1;
		head = 0.0;
	}
	float uni() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(rng >> 8) * (1.f / 16777216.f);
	}
	void draw(int image) {
		rng = 0x9E3779B9u * static_cast<uint32_t>(image + 1) ^ 0x414E53u;
		uni();
		uni();
		for (Stroke& k : st) {
			k.at = uni();
			k.len = 0.35f + 0.65f * uni();
			k.up = uni();
			k.slope = 2.f * uni() - 1.f;
			k.light = 0.45f + 0.55f * uni();
			k.tie = uni();
		}
		drawn = image;
	}
	template <class In>
	void tick(const In& in) {
		const float* n = in.native;
		int image = static_cast<int>(std::lround(n[AN_IMAGE]));
		image = image < 0 ? 0 : (image >= kImages ? kImages - 1 : image);
		if (image != drawn)
			draw(image);
		// The plate: a pass in 90 s .. 2 s; at the bottom of the encoder it stands still.
		const float sp = clamp01(n[AN_SPEED]);
		if (sp > 0.01f)
			head += static_cast<double>(kTick / sr * std::exp2(5.5f * sp) / 90.f);
		head -= std::floor(head);
		const float many = 1.f + 11.f * clamp01(n[AN_STROKES] + (in.position - 0.5f));
		const float slope = clamp01(n[AN_SLOPE]), height = 0.5f + 4.f * clamp01(n[AN_HEIGHT]);
		const float len = 0.06f + 0.94f * clamp01(n[AN_LENGTH]);
		const float chord = clamp01(n[AN_CHORD]);
		const float tilt = 2.f * (0.5f - clamp01(in.timbre));  // the twenty gains, as a slope
		// The harmonics the CHORD setting ties the strokes to, in tracks (72 an octave).
		static const float kTie[8] = {72.f, 114.f, 144.f, 167.f, 186.f, 202.f, 216.f, 228.f};
		float power = 1.f;
		float light[kS], pitch[kS];
		for (int k = 0; k < kS; k++) {
			if (k == 0) {
				light[0] = 1.f;
				pitch[0] = 0.f;
				continue;
			}
			const Stroke& s = st[k];
			float d = static_cast<float>(head) - s.at;  // along the plate, round
			d -= std::floor(d + 0.5f);
			const float half = 0.5f * std::fmin(s.len * len * 1.6f, 1.f);
			float e = half >= 0.499f ? 1.f : clamp01((half - std::fabs(d)) / (0.3f * half + 0.002f));
			e = e * e * (3.f - 2.f * e);
			float free = 72.f * height * s.up;
			int tie = static_cast<int>(s.up * 8.f);
			tie = tie > 7 ? 7 : tie;
			float p = free + (std::fmin(kTie[tie], 72.f * height) - free) * chord;
			// The slope, round the plate without a break (a triangle on a stroke that has no end).
			const float run = half >= 0.499f ? std::fabs(2.f * d) - 0.5f : 2.f * d;
			p += s.slope * slope * slope * 150.f * run;
			const float oct = p / 72.f;
			float g = s.light * e * clamp01(many - static_cast<float>(k)) * std::exp2(-0.5f * std::fabs(oct) - 1.4f * tilt * oct);
			light[k] = g;
			pitch[k] = p;
			power += g * g;
		}
		const float even = 1.f / std::sqrt(power);
		for (int i = 0; i < kV; i++) {
			const auto& vi = in.v[i];
			if (vi.amp <= 0.f) {
				if (live[i]) {
					for (auto& b : tone[i])
						for (auto& t : b)
							t = Tone();
					live[i] = false;
				}
				continue;
			}
			const bool fresh = !live[i];
			live[i] = true;
			// The note's track on the grid that stands on C (and what a glide or a bend leaves over).
			const float cents = in.pitchCents + in.rowSpread * ((i & 1) ? 2.f : -2.f);
			const float base = 72.f * (std::log2(vi.hz / 261.6256f) + cents / 1200.f);
			const float root = std::floor(base + 0.5f);
			// A note within 4 cents of a track is on it by its own tuning; nothing is moved otherwise:
			// the plate is hung there (the 72 steps are kept between its strokes).
			const float off = base - root;
			for (int k = 0; k < kS; k++) {
				const float p = root + pitch[k];
				const float lo = std::floor(p);
				const float f = p - lo;
				for (int side = 0; side < 2; side++) {
					const int track = static_cast<int>(lo) + side;
					Tone& t = tone[i][k][track & 1];
					const float hz = 261.6256f * std::exp2((static_cast<float>(track) + off) / 72.f);
					float g = light[k] * even * (side ? std::sin(0.5f * kPi * f) : std::cos(0.5f * kPi * f));
					if (hz > 0.42f * sr || hz > 18000.f || hz < 16.f)
						g = 0.f;
					if (track != t.track) {
						// Another tone: the vector goes on from where it is once dark.
						if (std::fabs(t.g) > 1e-4f && !fresh && std::abs(track - t.track) != 2) {
							t.dg = -t.g / kTick;  // dark first, the new one at the next tick
							continue;
						}
						if (t.track == -100000) {
							const float ph = 2.f * kPi * uni();
							t.c = std::cos(ph);
							t.s = std::sin(ph);
						}
						t.track = track;
					}
					const float w = 2.f * kPi * hz / sr;
					t.dc = std::cos(w);
					t.ds = std::sin(w);
					const float m = 1.5f - 0.5f * (t.c * t.c + t.s * t.s);
					t.c *= m;
					t.s *= m;
					t.dg = (g - t.g) / kTick;
				}
			}
		}
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		if (in.sampleRate != sr)
			setSampleRate(in.sampleRate);
		if (count == 0)
			tick(in);
		count = count + 1 >= kTick ? 0 : count + 1;
		l = r = 0.f;
		const float wide = 0.35f + 0.5f * in.spread;
		for (int i = 0; i < kV; i++) {
			if (in.v[i].amp <= 0.f || !live[i])
				continue;
			float a = 0.f, b = 0.f, m = 0.f;
			for (int k = 0; k < kS; k++)
				for (int side = 0; side < 2; side++) {
					Tone& t = tone[i][k][side];
					if (t.g == 0.f && t.dg == 0.f)
						continue;
					const float c = t.c * t.dc - t.s * t.ds;
					t.s = t.c * t.ds + t.s * t.dc;
					t.c = c;
					t.g += t.dg;
					const float y = t.g * t.s;
					(k == 0 ? m : (k & 1) ? a : b) += y;
				}
			l += in.v[i].amp * (m + (1.f + wide) * a + (1.f - wide) * b);
			r += in.v[i].amp * (m + (1.f - wide) * a + (1.f + wide) * b);
		}
		l *= kLevel;
		r *= kLevel;
	}
	static constexpr float kLevel = 0.62f;
};

}  // namespace ans
}  // namespace brume
