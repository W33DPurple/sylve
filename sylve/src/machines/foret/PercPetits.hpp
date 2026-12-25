// FORÊT — the PERCUSSION block of the lot 0312 (petits), the sound.
// No include guard and no namespace: this file is read INSIDE perc::Voice
// (Perc.hpp), whose phases and oscillator envelope (oEnv) it uses.
// The names and the tables are in PercPetitsDefs.hpp.
//
//   BYTEBEAT  SPORE's source (spore/Bytebeat.hpp, the same sixteen formulas),
//             struck: the note's counter and the rhythm's start at the hit,
//             the rhythm at 120 bpm's beat (a voice of FORÊT has no clock in
//             it; est.: the hits fall on the grid, the formula's rhythm counts
//             from them). CTRL 2 FORMULA, CTRL 1 SHIFT (the pressure quickens
//             the pattern), OP, FLIP, RATE, BITS, SMOOTH; DECAY its length
//             (50 ms .. 2 s).
//   MORSING   RACINE's jaw harp (racine/Morsing.hpp), plucked at each hit in
//             Core's key (C3 .. B3 the root, TUNE in the scale's notes): CTRL 1
//             MOUTH (the pressure moves the formants over the harmonics, as the
//             tongue does), CTRL 2 TWANG (the boing after the pluck), SWEEP,
//             WAH, Q, REED, BREATH; DECAY the lamella's ring (0.3 .. 4 s).
// The velocity plucks harder (the morsing brighter), strikes louder; a soft
// bytebeat is smoother.
// Nothing allocated, nothing locked.

	// --- the state of the voices of this block -----------------------------------------
	spore::bytebeat::Source xpByte;
	racine::morsing::Source xpMor;

	static bool blockP(int k) { return k == BYTEBEAT || k == MORSING; }

	/// The setup of a voice of this block.
	bool setupP(const lib::Controls& c, float sr, float t12) {
		switch (kind) {
			case BYTEBEAT: {
				xpByte.setSampleRate(sr);
				xpByte.reset();
				baseHz = 220.f * t12;
				oEnv = 0.3f + 0.7f * vel;
				oK = std::exp(-6.9f / (lib::expo(0.05f, 2.f, c.decay) * sr));
				return true;
			}
			case MORSING: {
				xpMor.setSampleRate(sr);
				xpMor.reset();
				baseHz = acoustic::noteHz(acoustic::keyNoteTuned(key, 48, c.tune));
				xpMor.pluck(vel, true);
				oEnv = 1.f;
				return true;
			}
			default: return false;
		}
	}

	/// One sample of a voice of this block.
	float oscP(const lib::Controls& c, float sr) {
		(void)sr;
		float hz = baseHz * lib::pitchRatio(c);
		float y = 0.f;
		if (kind == BYTEBEAT) {
			int op = static_cast<int>(clamp01(c.x[0]) * 4.99f);
			int flip = c.x[1] >= 0.5f ? 1 : 0;
			int rate = static_cast<int>(clamp01(c.x[2]) * 4.99f);
			int bits = 1 + static_cast<int>(clamp01(c.x[3]) * 7.f + 0.5f);
			// A soft hit is smoother (SMOOTH up to 0.4 more), a hard one all its steps.
			float smooth = clamp01(clamp01(c.x[4]) + 0.4f * (1.f - vel));
			y = 0.25f * oEnv * xpByte.process(hz, clamp01(c.c2), clamp01(c.c1), op, flip, rate, bits, smooth, 120.f, -1.0);
			oEnv *= oK;
		}
		else {
			float decayS = lib::expo(0.3f, 4.f, c.decay);
			float sweepMs = lib::expo(20.f, 400.f, clamp01(c.x[0]));
			float m = 0.2f * xpMor.process(hz, clamp01(c.c1), clamp01(c.c2), sweepMs, 8.f * clamp01(c.x[1]), clamp01(c.x[2]), clamp01(c.x[3]),
			                               clamp01(c.x[4]), decayS);
			// Its pulses ring in the mouth's peaks (a crest of 16 dB): driven three
			// times into a rational tanh, so that it sits by the hang without its
			// peaks past the others'; then the velocity (a soft pluck quieter).
			float v = 3.f * m;
			v = v > 3.f ? 3.f : (v < -3.f ? -3.f : v);
			y = (0.3f + 0.7f * vel) * v * (27.f + v * v) / (27.f + 9.f * v * v);
			oEnv = xpMor.swing;  // the voice rests when the lamella has stopped
		}
		if (oEnv < 1e-4f)  // -80 dB: the voice rests
			oEnv = 0.f;
		return y;
	}
