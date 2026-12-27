// FORÊT — the Ciat-Lonbarde Plumbutter (Peter Blasser; lot 2512). Read INSIDE boites::Voice (Boites.hpp).
// Source [PB]: Blasser's text, on Analogue Haven's page. GONGUE "takes a pulse input and responds rhythmically (at its
// own pace), by ringing an electronic resonance", a Q knob "controls the ringing time"; AVDOG "takes a pulse and
// undulates at human brain waves", a knob "how fast"; ULTRASOUND "attempts a nyquist resampling to bring out
// any unheard ultrasounds", against "a pure ultrasound square wave"; the SNARE is "noise/steam ... and quantum
// dust source"; DEERHORN "a radio instrument not unlike the theremin", "a built in, two oscillator
// synthesizer"; the rolls: "the 3-roll makes a sort of chaotic paradox sound", "the 4-roll is a stable,
// rhythmic oscillator". No schematic was read: every frequency, time and law is (est.), and the hit of the
// pad stands for the pulse and the hand.
#define BOITE_PLUMB(X) \
	X(PB_GONG, "PB GONG", V_METAL, 220.f, 30.f, 1.f, ("TUNE", "DECAY", "RING", "PACE", "PARADOX", "BEND", "COLOR", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.45f, 0.3f, 0.3f, 0.35f, 0.5f, 0.5f, 0.5f), "PLUMBUTTER GONGUE (Ciat-Lonbarde, answers at its own pace; press = RING)") \
	X(PB_DOG, "PB AVDOG", V_FX, 110.f, 30.f, 1.f, ("TUNE", "DECAY", "UNDULATE", "RATE", "FOLD", "SPREAD", "", "", "", ""), \
	  (0.5f, 0.6f, 0.45f, 0.45f, 0.35f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "PLUMBUTTER AVDOG (Ciat-Lonbarde, brain waves; press = UNDULATE)") \
	X(PB_SNR, "PB STEAM", V_SNARE, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "DUST", "STEAM", "THUD", "RESO", "", "", "", ""), \
	  (0.5f, 0.45f, 0.4f, 0.5f, 0.45f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "PLUMBUTTER SNARE (Ciat-Lonbarde, steam and dust; press = DUST)") \
	X(PB_ULTR, "PB ULTRA", V_FX, 261.6256f, 30.f, 1.f, ("TUNE", "DECAY", "ULTRA", "CLOCK", "SWEEP", "GLASS", "", "", "", ""), \
	  (0.5f, 0.4f, 0.4f, 0.6f, 0.6f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "PLUMBUTTER ULTRASOUND (Ciat-Lonbarde, resampled; press = ULTRA)") \
	X(PB_DEER, "PB DEER", V_FX, 196.f, 30.f, 1.f, ("TUNE", "DECAY", "HAND", "SPEED", "X-MOD", "DETUNE", "", "", "", ""), \
	  (0.5f, 0.5f, 0.55f, 0.45f, 0.4f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "PLUMBUTTER DEERHORN (Ciat-Lonbarde, two oscillators and a hand; press = HAND)")
#ifdef BOITES_CORPS
	void startPlumb() {
		e[0] = e[1] = e[2] = 1.f;
		next = 0;
		s[0] = s[1] = s[2] = 0.f;
		s[3] = 1.f;
		s[4] = 0.37f + 0.1f * rnd.next();
		if (kind == PB_GONG)
			w[5] = 0.f;
	}
	void tickPlumb() {
		const float d = p[1];
		k[0] = fall(expo(0.12f, kind == PB_SNR ? 2.f : 7.f, d) * (kind == PB_SNR ? 0.6f : 1.f));
		switch (kind) {
			case PB_GONG:
				k[1] = fall(0.05f);
				k[2] = 0.f;
				w[0] = expo(0.5f, 0.012f, p[3]) * sr;           // the pace: 2 a second .. 80
				w[1] = 1.3f * p[5] * p[5];
				w[2] = expo(0.05f, 4.f, p[2]);                  // the resonator's Q, as a time
				for (int i = 0; i < 3; i++) {
					static const float r[3] = {1.f, 2.76f, 5.4f};
					m[i].tune(hz * r[i] * fexp2(w[1] * e[1]), w[2] / (1.f + 0.8f * i), sr);
				}
				break;
			case PB_DOG:
				k[1] = k[2] = 0.f;
				w[0] = expo(0.5f, 40.f, p[3]);                  // delta .. gamma
				w[1] = 1.4f * p[2] * p[2];
				w[2] = 0.25f + 1.1f * p[4] * p[4];
				w[3] = 1.f + 0.06f * p[5] * p[5] + 0.0015f * p[5];
				break;
			case PB_SNR:
				k[1] = fall(0.09f);
				k[2] = fall(0.02f);
				f[0].set(1900.f * tuneBy(36.f), expo(0.7f, 14.f, p[5]), sr);
				f[1].set(400.f, 0.7f, sr);
				w[0] = expo(4000.f, 25.f, p[2]) * dt;           // the dust: from sand to grains
				w[1] = std::fmin(6.f, 0.55f / std::sqrt(w[0] * sr / 4000.f));
				break;
			case PB_ULTR:
				k[1] = fall(expo(0.05f, 2.f, d));
				k[2] = 0.f;
				w[0] = expo(1500.f, 30000.f, p[3]);             // the square that reads
				w[1] = expo(1.f, 60.f, p[2]);                   // the unheard: how high the partial climbs
				w[2] = 2.f * p[4] - 1.f;
				break;
			default:
				k[1] = fall(expo(1.6f, 0.05f, p[3]));           // the hand comes and goes
				k[2] = 0.f;
				w[0] = 3.f * p[2] * p[2];
				w[1] = 0.6f * p[4] * p[4];
				w[2] = std::exp2((p[5] - 0.4f) * 1.2f);
		}
	}
	float runPlumb() {
		float y = 0.f;
		switch (kind) {
			case PB_GONG: {
				float x = 0.f;
				if (--next <= 0 && e[0] > 0.02f) {
					// The 3-roll: a map that never comes back to the same place; PARADOX its share of the pace.
					s[4] = 3.86f * s[4] * (1.f - s[4]);
					next = static_cast<int>(w[0] * mix(1.f, 0.25f + 1.8f * s[4], p[4]));
					w[5] = e[0] * mix(1.f, 0.35f + 0.65f * s[4], p[4]);
					e[1] = 1.f;
					s[3] = 0.f;
				}
				if (s[3] < 1.f) {  // the pulse, 1.2 ms
					x = w[5] * sine(0.5f * s[3]);
					s[3] += dt / 0.0012f;
				}
				x *= 1.5707963f / (0.0012f * sr);
				float a = m[0].run(x);
				y = 0.85f * a + p[6] * (1.1f * m[1].run(2.f * x) + 0.8f * m[2].run(3.5f * x));
				y = drive(y, 0.25f + 0.3f * p[6], 6.f) * 0.9f;
				break;
			}
			case PB_DOG: {
				turn(2, w[0]);
				turn(3, 0.618f * w[0]);
				// Back and forth: the pitch and the loudness of the two sides lean against each other.
				float u = 0.7f * sine(ph[2] + 0.25f) + 0.3f * sine(ph[3] + 0.25f);
				u *= 1.f - (age * dt < 0.004f ? 1.f - 250.f * age * dt : 0.f);
				float a = 1.f - 0.45f * sat01(3.f * p[2]) * (1.f - u);
				float b = 1.f - 0.45f * sat01(3.f * p[2]) * (1.f + u);
				turn(0, hz * fexp2(w[1] * u));
				turn(1, hz * w[3] * fexp2(-w[1] * u * p[5]));
				y = 0.62f * (a * sine(w[2] * tri(ph[0])) + b * sine(w[2] * tri(ph[1]))) * e[0];
				break;
			}
			case PB_SNR: {
				float n = white();
				if (0.5f + 0.5f * rnd.next() < w[0])
					s[0] = rnd.next() > 0.f ? 1.f : -1.f;
				float dust = s[0] * w[1];
				s[0] *= 0.6f;
				f[0].run(e[0] * (0.75f * p[3] * n + 1.7f * p[2] * dust));
				turn(0, 165.f * (1.f + 1.1f * e[2]) * std::exp2(pitch));
				f[1].run((0.5f * f[0].lp + 0.7f * f[0].bp * (1.f - 0.55f * p[5])) );
				y = 1.3f * f[1].hp + 0.9f * p[4] * e[1] * sine(ph[0]);
				break;
			}
			case PB_ULTR: {
				float bend = fexp2(3.f * w[2] * std::fabs(w[2]) * e[1]);
				turn(0, hz);
				turn(1, hz * w[1] * bend);
				turn(2, w[0]);
				// What is over the clock's half folds back down: no filter, on purpose.
				if (ph[2] < w[0] * dt || w[0] * dt >= 0.45f)
					s[0] = 0.6f * tri(ph[0]) + 0.6f * sine(ph[1] + 0.3f * p[5] * sine(3.f * ph[1])) * (0.3f + 0.7f * e[1]) + 0.35f * p[5] * sine(ph[1] * 1.0f + 0.5f * tri(ph[0]));
				y = 0.8f * s[0] * e[0];
				break;
			}
			default: {
				// The hand: near at the hit, it leaves; its shake is the theta wave.
				turn(2, 5.6f);
				float hand = e[1] + 0.05f * sine(ph[2]) * p[2];
				float up = fexp2(w[0] * hand);
				turn(0, hz * up);
				turn(1, hz * w[2] * fexp2(-0.5f * w[0] * hand));
				float a = sine(ph[0] + w[1] * s[1] * 0.5f);
				s[1] = tri(ph[1] + 0.4f * w[1] * a);
				y = (0.65f * a + 0.35f * s[1] + 0.5f * p[4] * a * s[1]) * e[0];
			}
		}
		if (kind == PB_GONG && e[0] < 0.02f)
			e[0] = 0.f;
		for (int i = 0; i < 3; i++)
			e[i] *= k[i];
		return (0.25f + 0.75f * vel) * y;
	}
#endif
