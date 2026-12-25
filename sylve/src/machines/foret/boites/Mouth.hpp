// FORÊT — MOUTH: a box that is a mouth (lot 2512c). Read INSIDE boites::Voice (Boites.hpp).
// Beatboxing. Sources [MOUTH] (ref/moteurs/mouth/SOURCES.md): seen by MRI, the kicks are lips that let go of a held
// breath (bilabial ejectives), the hats a stop then an s (affricates), the rim and snares breath or tongue; the
// resonances of the vowels, average of men (Peterson and Barney, 1952). (est.): every time, every level, the
// place of the bursts, the laws of the lips.
//   VOWEL    the shape of the mouth, u o a e i: where its three resonances stand;
//   BREATH   the air that follows, or goes through;
//   VOICE    the throat hums under the drum;
//   MIC      the lips on the microphone: the bottom swells, the plosive overloads it.
#define MT_NOMS ("TUNE", "DECAY", "VOWEL", "BREATH", "VOICE", "MIC", "", "", "", "")
#define BOITE_MOUTH(X) \
	X(MT_KICK, "MT KICK", V_KICK, 68.f, 18.f, 1.f, MT_NOMS, \
	  (0.5f, 0.5f, 0.2f, 0.4f, 0.15f, 0.55f, 0.5f, 0.5f, 0.5f, 0.5f), "MOUTH KICK (lips that let go; press = VOWEL)") \
	X(MT_PF, "MT PF", V_SNARE, 0.f, 0.f, 1.f, MT_NOMS, \
	  (0.5f, 0.5f, 0.55f, 0.6f, 0.15f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f), "MOUTH SNARE (p then f; press = VOWEL)") \
	X(MT_K, "MT K", V_RIM, 0.f, 0.f, 1.f, MT_NOMS, \
	  (0.5f, 0.5f, 0.6f, 0.4f, 0.f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "MOUTH RIM (a k; press = VOWEL)") \
	X(MT_TS, "MT TS", V_CH, 0.f, 0.f, 1.f, MT_NOMS, \
	  (0.5f, 0.45f, 0.6f, 0.55f, 0.f, 0.1f, 0.5f, 0.5f, 0.5f, 0.5f), "MOUTH HAT (ts; press = VOWEL)") \
	X(MT_TSS, "MT TSS", V_OH, 0.f, 0.f, 1.f, MT_NOMS, \
	  (0.5f, 0.5f, 0.55f, 0.6f, 0.f, 0.1f, 0.5f, 0.5f, 0.5f, 0.5f), "MOUTH OPEN HAT (tss; press = VOWEL)") \
	X(MT_CLOP, "MT CLOP", V_WOOD, 880.f, 24.f, 1.f, MT_NOMS, \
	  (0.5f, 0.5f, 0.45f, 0.35f, 0.f, 0.25f, 0.5f, 0.5f, 0.5f, 0.5f), "MOUTH CLOP (the tongue off the palate; press = VOWEL)") \
	X(MT_LIPS, "MT LIPS", V_BASS, 55.f, 24.f, 1.f, MT_NOMS, \
	  (0.5f, 0.5f, 0.35f, 0.35f, 0.3f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "MOUTH LIPS (they buzz: a bass; press = VOWEL)") \
	X(MT_WIKI, "MT WIKI", V_FX, 0.f, 0.f, 1.f, MT_NOMS, \
	  (0.5f, 0.5f, 0.75f, 0.35f, 0.6f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "MOUTH SCRATCH (wi-ki; press = VOWEL)")
#ifdef BOITES_CORPS
	/// Resonance `i` of the mouth for VOWEL `v`: u o a e i.
	static float vowelHz(int i, float v) {
		static const float hz3[3][5] = {{300.f, 570.f, 730.f, 530.f, 270.f}, {870.f, 840.f, 1090.f, 1840.f, 2290.f}, {2240.f, 2410.f, 2440.f, 2480.f, 3010.f}};
		const float at = 3.9999f * sat01(v);
		const int j = static_cast<int>(at);
		return hz3[i][j] * std::pow(hz3[i][j + 1] / hz3[i][j], at - static_cast<float>(j));
	}
	float mouthLen() const {
		static const float t60[8] = {0.3f, 0.21f, 0.05f, 0.075f, 0.5f, 0.09f, 0.6f, 0.34f};
		return t60[kind - MT_KICK] * expo(0.3f, 4.f, p[1]);
	}
	void startMouth() {
		e[0] = e[1] = e[2] = 1.f;
		s[0] = 0.f;
		if (kind == MT_CLOP) {
			tank[0].clear();
			tank[1].clear();
			tank[0].re = 1.f;
			tank[1].re = 0.8f;
		}
	}
	void tickMouth() {
		const float len = mouthLen(), t = age * dt;
		k[0] = fall(len);
		k[1] = fall(kind == MT_K ? 0.012f * expo(0.5f, 2.5f, p[1]) : 0.02f);              // the burst
		k[2] = fall(kind == MT_KICK ? 0.45f * len : 0.8f * len);  // the breath, the voice
		w[5] = 1.f - std::exp(-kTau * 180.f * dt);
		float v = p[2], shift = kPitch[kind].semis > 0.f ? 1.f : tuneBy(18.f);
		if (kind == MT_WIKI) {
			// Two strokes: the hand forward, the hand back; the mouth goes u to VOWEL each time.
			const float turnAt = t / len * 2.f, x = turnAt - std::floor(turnAt);
			const bool on = turnAt < 2.f;
			e[0] = on ? sine(0.5f * x) : 0.f;
			w[0] = 210.f * tuneBy(24.f) * std::exp2(turnAt < 1.f ? 1.6f * x : 1.6f - 1.9f * x) * dt;
			v = p[2] * (turnAt < 1.f ? x : 1.f - x);
			shift = 1.f;
		}
		else if (kind == MT_KICK)
			w[0] = hz * (1.f + 2.4f * std::exp(-t / 0.011f)) * dt;
		else if (kind == MT_LIPS)
			w[0] = hz * dt;
		else
			w[0] = 118.f * shift * dt;  // the throat of the noises
		for (int i = 0; i < 3; i++) {
			float at = vowelHz(i, v) * shift;
			if (kind == MT_K)
				at = i == 0 ? 0.45f * vowelHz(1, v) * shift : (i == 1 ? 1.12f : 0.92f) * std::sqrt(vowelHz(1, v) * vowelHz(2, v)) * shift * (v < 0.45f ? std::exp2(2.5f * (v - 0.45f)) : 1.f);  // a velar pinches the two upper ones together; before u and o it is said lower
			f[i].set(at, kind == MT_PF ? 2.2f : 6.f + 2.f * i, sr);
		}
		if (kind == MT_TS || kind == MT_TSS)
			f[3].set((4200.f + 4600.f * v) * shift, 1.7f, sr);  // the s: the space before the teeth, wide or narrow with the lips
		else if (kind == MT_PF)
			f[3].set((1700.f + 2600.f * v) * shift, 0.7f, sr);
		else if (kind == MT_CLOP) {
			// The lips round or spread move the hole in front of the tongue; its pitch falls as it opens.
			const float bend = 1.f + 0.35f * std::exp(-t / 0.006f);
			tank[0].tune(hz * bend, len, sr);
			tank[1].tune(hz * mix(1.9f, 3.7f, p[2]) * bend, 0.6f * len, sr);
			f[3].set(3200.f, 0.8f, sr);
		}
		else
			f[3].set(kind == MT_KICK ? 1500.f : 3000.f, 0.8f, sr);
	}
	/// The three resonances of the mouth, each at one in its middle.
	float throughMouth(float x) {
		for (int i = 0; i < 3; i++)
			f[i].run(x);
		return f[0].k * f[0].bp + 0.8f * f[1].k * f[1].bp + 0.55f * f[2].k * f[2].bp;
	}
	float runMouth() {
		const float n = white(), t = age * dt, amp = 0.25f + 0.75f * vel;
		ph[0] += w[0] > 0.45f ? 0.45f : w[0];
		ph[0] -= std::floor(ph[0]);
		// The throat: a pulse that closes sharply.
		const float glot = ph[0] < 0.6f ? sine(0.5f * ph[0] / 0.6f) * (0.4f + ph[0]) - 0.32f : -0.32f;
		float y = 0.f;
		switch (kind) {
			case MT_KICK: {
				y = 0.95f * e[0] * sine(ph[0]);
				y += 2.2f * throughMouth(n * (0.9f * e[1] + 0.5f * p[3] * e[2] * (1.f - e[1])));
				y += 1.1f * p[4] * e[0] * f[0].k * f[0].bp + 0.5f * p[4] * e[0] * glot;
				break;
			}
			case MT_PF: {
				const float hiss = t < 0.007f ? 0.f : e[0] * (1.f - std::exp(-(t - 0.007f) / 0.006f));
				const float body = throughMouth(n * (1.6f * e[1] + 0.8f * (1.f - p[3]) * e[2]) + 1.8f * p[4] * e[2] * glot);
				f[3].run(n);
				y = 1.5f * body + (0.2f + 1.1f * p[3]) * hiss * (0.8f * f[3].k * f[3].bp + 0.35f * f[3].hp);
				break;
			}
			case MT_K: {  // the back of the tongue lets go twice
				const float two = t > 0.0085f && t < 0.0085f + 0.03f ? std::exp(-(t - 0.0085f) / 0.0028f) : 0.f;
				y = 3.f * throughMouth(n * (e[1] + 0.7f * two + 1.6f * p[3] * e[0])) + 1.2f * p[4] * e[0] * glot;
				break;
			}
			case MT_TS: case MT_TSS: {
				const float shut = t < 0.003f ? 1.f : t < 0.009f ? 0.12f : 1.f;  // t, held a moment, then s
				f[3].run(n);
				const float s1 = (1.4f - 0.8f * p[3]) * f[3].k * f[3].bp + (0.05f + 0.9f * p[3]) * f[3].hp;
				y = shut * e[0] * s1 + 0.9f * throughMouth(n * (e[1] + 1.3f * p[3] * p[3] * e[2]) + 1.6f * p[4] * e[0] * glot);
				break;
			}
			case MT_CLOP:
				y = 0.8f * tank[0].run(0.f) + 0.35f * tank[1].run(0.f);
				f[3].run(n);
				y += 0.4f * e[1] * f[3].bp + throughMouth(5.f * p[3] * e[2] * n + 4.5f * p[4] * e[0] * glot);
				break;
			case MT_LIPS: {
				// The lips open for a third of the turn, and the air goes with them.
				const float open = ph[0] < 0.36f ? sine(0.5f * ph[0] / 0.36f) : 0.f;
				y = 2.6f * throughMouth(e[0] * (open * open * (1.f + 1.2f * p[3] * n) - 0.18f)) + 0.6f * e[0] * p[4] * sine(ph[0]);
				break;
			}
			default:  // the scratch: the voice and the breath share the stroke
				y = 2.4f * throughMouth(e[0] * (1.7f * p[4] * glot + (0.15f + 0.9f * p[3]) * n));
		}
		if (kind != MT_WIKI)
			e[0] *= k[0];
		e[1] *= k[1];
		e[2] *= k[2];
		// Close to the microphone: the bottom comes up, what bursts bends its capsule.
		s[0] += w[5] * (y - s[0]);
		y += 1.6f * p[5] * s[0];
		return amp * mix(y, drive(0.75f * y, p[5], 5.f), p[5]);
	}
#endif
