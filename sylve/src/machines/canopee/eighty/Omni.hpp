#pragma once
// (2026-12-25, moteurs 5) OMNI: the Suzuki Omnichord (1981). Documented
// (ref/moteurs/omnichord/SOURCES.md): a button = a chord (major, minor, seventh) held by a plain
// organ sound; a finger on the strum plate plays ONLY the notes of that chord, four octaves of
// them, each its own bell that dies away (Sustain); a vibrato. Here the plate lies along the
// PITCH: the finger goes over it from the start of the notes, and every key held answers at its
// octaves as it passes: a chord of the pads is its own strum, low to high, in order. CHORD MAJ,
// MIN, 7TH: one key is the button. Est.: the waves, the times, the speeds of the finger.
#include "Common.hpp"

namespace eighty {

struct Omni {
	enum { CHORD, ORGAN, HARP, FINGER, SWEEP, SUST, GLASS };
	static constexpr const char* kChords = "HELD|MAJ|MIN|7TH";
	static constexpr const char* kSweeps = "UP|DOWN|UP DOWN|AGAIN";
	static constexpr int kTones = 4, kOctaves = 4, kPlates = kTones * kOctaves;
	float ph[kTones] = {}, inc[kTones] = {}, organ = 0.5f, harp = 0.7f, glass = 0.3f, sr = 48000.f;
	float bell[kPlates] = {}, amp[kPlates] = {}, rise[kPlates] = {}, bInc[kPlates] = {}, fall[kPlates] = {}, finger = 0.f, was = -1.f;  // `finger`: where it is, 1 = the four octaves crossed
	int tones = 1;
	void reset() {
		for (int i = 0; i < kTones; i++)
			ph[i] = 0.23f * static_cast<float>(i);
		for (int i = 0; i < kPlates; i++)
			bell[i] = amp[i] = rise[i] = 0.f;
		strike();
	}
	void strike() {  // the finger from the start; the plates that ring go on
		finger = 0.f;
		was = -1.f;
	}
	void slow(const In& in) {
		static constexpr int8_t kChord[4][kTones] = {{0, 0, 0, 0}, {0, 4, 7, 0}, {0, 3, 7, 0}, {0, 4, 7, 10}};
		static constexpr int8_t kCount[4] = {1, 3, 3, 4};
		sr = in.sr;
		const float dt = 16.f / sr;
		int c = static_cast<int>(in.q[CHORD] + 0.5f);
		c = c < 0 ? 0 : (c > 3 ? 3 : c);
		tones = kCount[c];
		organ = in.q[ORGAN] * in.q[ORGAN];
		harp = in.q[HARP] * in.q[HARP];
		glass = clamp01(in.q[GLASS] + 0.5f * in.lfo);
		// the finger: seconds for the four octaves, there; then what SWEEP says
		const float cross = 0.08f * exp2(5.3f * in.q[FINGER]);
		const int sweep = static_cast<int>(in.q[SWEEP] + 0.5f);
		bool lap = false;
		if (sweep == 3 && finger >= 1.5f) {  // the hand comes back for another one, a rest of half its length
			finger -= 1.5f * std::floor(finger * (1.f / 1.5f));
			lap = true;
		}
		const float now = finger;
		const float decay = 0.12f * exp2(5.5f * in.q[SUST]);
		float fallOf[kOctaves];  // (corr3) one an octave, not one a plate
		for (int o = 0; o < kOctaves; o++)
			fallOf[o] = std::exp(-1.f / (decay * (1.3f - 0.2f * static_cast<float>(o)) * sr));
		for (int k = 0; k < tones; k++) {
			inc[k] = clamp(in.inc * exp2(static_cast<float>(kChord[c][k]) / 12.f), 0.f, 0.4f);
			const int pc = ((in.key + kChord[c][k]) % 12 + 12) % 12;
			for (int o = 0; o < kOctaves; o++) {
				const int p = k * kOctaves + o, midi = 48 + 12 * o + pc;
				bInc[p] = clamp(in.inc * exp2(static_cast<float>(midi - in.key) / 12.f), 0.f, 0.45f);
				fall[p] = fallOf[o];
				const float place = static_cast<float>(midi - 48) / 48.f;  // 0 the lowest plate, 1 the highest
				const float at = sweep == 1 ? 1.f - place : place;
				const bool hit = passes(at, now, lap) || (sweep == 2 && passes(2.05f - place, now, lap));
				if (hit) {
					amp[p] = 0.55f + 0.45f * in.vel;
					if (sweep == 3 || rise[p] < 1e-4f)
						rise[p] = 0.f;
				}
			}
		}
		for (int p = tones * kOctaves; p < kPlates; p++)
			fall[p] = 0.995f;
		was = now;
		finger += dt / cross;  // (its time over CROSS went back as FINGER slowed: every plate struck again)
		if (finger > 4.f && sweep != 3)  // it left the plate long ago
			finger = 4.f;
	}
	/// The finger went over `at` since the last look (or came round again).
	bool passes(float at, float now, bool lap) const { return lap ? at > was || at <= now : at > was && at <= now; }
	float next() {
		float y = 0.f;
		if (organ > 1e-4f)
			for (int k = 0; k < tones; k++) {
				ph[k] += inc[k], ph[k] -= ph[k] >= 1.f ? 1.f : 0.f;
				y += organ * (sine(ph[k]) + 0.34f * sine(2.f * ph[k]) + 0.2f * sine(3.f * ph[k]));
			}
		y *= tones > 1 ? 0.42f : 0.62f;
		float h = 0.f;
		for (int p = 0; p < kPlates; p++) {
			if (amp[p] < 1e-5f)
				continue;
			bell[p] += bInc[p], bell[p] -= bell[p] >= 1.f ? 1.f : 0.f;
			amp[p] *= fall[p];
			rise[p] += 0.02f * (amp[p] - rise[p]);
			float x = sine(bell[p]);
			if (bInc[p] < 0.14f)
				x += glass * amp[p] * (0.7f * sine(3.f * bell[p]) + (bInc[p] < 0.08f ? 0.35f * sine(5.f * bell[p]) : 0.f));
			h += rise[p] * x;
		}
		return y + 0.6f * harp * h;
	}
};

}  // namespace eighty
