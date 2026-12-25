#pragma once
// (2026-11-23, lot v2 moteurs) LARSEN: the feedback of a microphone in front
// of its speaker, on any sound. What comes in feeds a loop tuned to a note (a
// line as long as the note's period, a band-pass on it, a valve-like drive):
//   FEED    the loop's gain; past about 60 % the loop rings on its own (a
//           larsen) while sound keeps coming in, and dies out slowly when it
//           stops (the "microphone" no longer hears the room: no endless howl)
//   PITCH   the note: in KEY, -12..+12 degrees of Core's scale around its key
//           (the third octave); in FREE 40 Hz .. 4 kHz
//   MODE    KEY, FREE, HOWL (the note hops between the harmonics of PITCH, as a
//           real larsen does when the microphone moves: never twice the same)
//   TONE    the band: wide and dark .. narrow and bright
//   DRIVE   the valve in the loop: clean .. screaming
//   SPREAD  the right side a little higher (beats), up to 30 cents
// The FEED is what a pad's pressure wants on the MOD (InsertMod: a main
// setting). Volts in and out; the loop held under 6 V. Nothing allocated in
// process() (the lines are made by setSampleRate()).
#include "Common.hpp"

namespace insv2 {

constexpr const char* kLabelsLarsenMode[] = {"KEY", "FREE", "HOWL"};

struct Larsen {
	Line line[2];
	Svf band[2];
	housefx::OnePole dc[2];
	housefx::Follower env;
	housefx::Noise rng;
	float sr = 48000.f;
	float gNow = 0.f, quiet = 0.f;
	float hzNow = 0.f, harm = 1.f, harmTo = 1.f, hopLeft = 0.f;
	int bandTick = 0;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		for (auto& x : line)
			x.alloc(static_cast<int>(sr / 30.f) + 8);
		env.set(0.005f, 0.08f, sr);
		dc[0].set(25.f, sr);
		dc[1].set(25.f, sr);
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			line[c].clear();
			band[c].reset();
			dc[c].reset();
		}
		env.reset();
		gNow = quiet = 0.f;
		hzNow = 0.f;
		harm = harmTo = 1.f;
		hopLeft = 0.f;
		bandTick = 0;
	}
	int latency() const { return 0; }
	/// The note asked, Hz.
	static float noteHz(const float* q, const sons4::Ctx& c) {
		int mode = pos(q[2], 3);
		if (mode == 1)
			return expMap(q[1], 40.f, 4000.f);
		// KEY / HOWL: a degree of Core's scale, -12..+12 around its key's third octave.
		float semis = static_cast<float>(c.root) - 12.f + 24.f * bipolar(q[1]);  // from C4 = 0
		float s = sons4::nearestInScale(semis, c.root, c.mood);
		return 261.63f * std::exp2(s / 12.f);
	}
	/// q: FEED, PITCH, MODE, TONE, DRIVE, SPREAD.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		float in = env.process(0.5f * (std::fabs(l) + std::fabs(r)));
		// The microphone hears the room while something comes in (over -50 dBFS).
		if (in > 0.016f)
			quiet = 0.f;
		else
			quiet += 1.f / sr;
		float feed = clampf(q[0], 0.f, 1.f);
		// (the line, the band and the valve lose a little: the loop rings from about 60 %)
		float want = 0.5f + 1.f * feed;
		if (quiet > 0.15f)
			want = std::min(want, 0.85f);           // nothing comes: it dies out
		gNow += (want - gNow) * (want > gNow ? 10.f : 12.f) / sr;  // it blooms, it falls back faster
		// The room's hiss the microphone hears while sound comes in: what the howl grows from.
		float seed = quiet > 0.15f ? 0.f : 0.05f * rng.next();
		int mode = pos(q[2], 3);
		float hz = noteHz(q, c);
		if (mode == 2) {  // HOWL: hops between the harmonics, gliding
			hopLeft -= 1.f / sr;
			if (hopLeft <= 0.f) {
				hopLeft = 0.25f + 1.2f * rng.uniform();
				static const float kHarm[6] = {1.f, 2.f, 3.f, 1.5f, 4.f, 5.f};
				harmTo = kHarm[static_cast<int>(rng.uniform() * 5.99f)];
			}
			harm += (harmTo - harm) * 12.f / sr;
			hz *= harm;
		}
		hz = clampf(hz, 30.f, 0.3f * sr);
		hzNow = hzNow <= 0.f ? hz : hzNow + (hz - hzNow) * 40.f / sr;  // no zip on a change
		float tone = clampf(q[3], 0.f, 1.f);
		float drive = 1.f + 6.f * clampf(q[4], 0.f, 1.f);
		float spread = std::exp2(0.3f * clampf(q[5], 0.f, 1.f) / 12.f);
		if (--bandTick <= 0) {
			bandTick = 16;
			float qq = 1.2f + 10.f * tone;
			band[0].set(hzNow, qq, sr);
			band[1].set(hzNow * spread, qq, sr);
		}
		for (int ch = 0; ch < (mono ? 1 : 2); ch++) {
			float x = ch ? r : l;
			float period = sr / (ch ? hzNow * spread : hzNow);
			float back = line[ch].tap(period);
			band[ch].process(back);
			float fb = band[ch].bpn;
			// The valve: what comes in, the loop over it, driven, held under 6 V.
			float y = 0.35f * x + seed + gNow * fb;
			// (the small-signal gain of the loop stays FEED's whatever the drive)
			y = sat(y * drive, 5.f) / drive;
			y = dc[ch].hp(y);
			line[ch].push(y);
			(ch ? r : l) = std::sqrt(drive) * y;
		}
		if (mono)
			r = l;
	}
};

}  // namespace insv2
