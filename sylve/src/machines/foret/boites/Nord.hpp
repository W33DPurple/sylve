// FORÊT — the Nord Drum 2 (Clavia, 2013; the first Nord Drum, 2012). Read INSIDE
// boites::Voice (Boites.hpp).
// Source [ND]: Nord Drum 2 user manual, OS 3.0x, chapter 3: a sound is "a blend of up to three
// components: Tone, Noise and Click". The TONE has a WAVE (analogue style, ring modulation, T-bridge, FM F1-F6, harmonic
// resonance H1-H7, tuned percussion P1-P4, drum heads d1-d9, cymbals C1-C3), SPECTRA (the second oscillator,
// the modulator's frequency, or the head tuned apart from the body), TIMBRE (moved by the velocity and a decay of
// its own), PUNCH (PUP: the first period an octave up), BEND (up or down, more with a strong hit). The NOISE is
// white, through a low, high or band pass moved by an envelope that can repeat (CLP: a saw, then a
// reverb phase: a clap). The CLICK is a noise or a pulse.
// Twelve voices, a wave each, the SAME eight controls everywhere. Which mode rings where, every
// frequency and every time is (est.): the models are closed. The skins' and the bars' ratios are those of
// Fletcher and Rossing (MdPi.hpp); the bar tuned as a marimba 1, 4, 9.2, a vibraphone 1, 4, 10.
#define BOITE_ND_L ("TUNE", "DECAY", "TIMBRE", "BEND", "SPECTRA", "NOISE", "NOI FREQ", "CLICK", "", "")
#define BOITE_NORD(X) \
	X(ND_KICK, "ND KICK", V_KICK, 49.f, 24.f, 1.f, BOITE_ND_L, \
	  (0.5f, 0.5f, 0.3f, 0.65f, 0.4f, 0.1f, 0.4f, 0.4f, 0.5f, 0.5f), "NORD DRUM KICK (Clavia, T-bridge and punch; press = TIMBRE)") \
	X(ND_SNR, "ND SNR", V_SNARE, 190.f, 24.f, 1.f, BOITE_ND_L, \
	  (0.5f, 0.42f, 0.5f, 0.58f, 0.5f, 0.55f, 0.55f, 0.35f, 0.5f, 0.5f), "NORD DRUM SNARE (Clavia, drum head; press = TIMBRE)") \
	X(ND_TOM, "ND TOM", V_TOM, 110.f, 24.f, 1.f, BOITE_ND_L, \
	  (0.5f, 0.5f, 0.4f, 0.6f, 0.45f, 0.1f, 0.45f, 0.35f, 0.5f, 0.5f), "NORD DRUM TOM (Clavia, drum head; press = TIMBRE)") \
	X(ND_HAND, "ND HAND", V_HAND, 165.f, 24.f, 1.f, BOITE_ND_L, \
	  (0.5f, 0.45f, 0.55f, 0.45f, 0.65f, 0.1f, 0.6f, 0.4f, 0.5f, 0.5f), "NORD DRUM HAND DRUM (Clavia, the head against the body; press = TIMBRE)") \
	X(ND_FM, "ND FM", V_FX, 220.f, 30.f, 1.f, BOITE_ND_L, \
	  (0.5f, 0.45f, 0.55f, 0.6f, 0.4f, 0.12f, 0.5f, 0.3f, 0.5f, 0.5f), "NORD DRUM FM (Clavia; press = TIMBRE, the FM)") \
	X(ND_RING, "ND RING", V_METAL, 300.f, 30.f, 1.f, BOITE_ND_L, \
	  (0.5f, 0.45f, 0.5f, 0.5f, 0.55f, 0.12f, 0.6f, 0.3f, 0.5f, 0.5f), "NORD DRUM RING (Clavia, ring modulated; press = TIMBRE)") \
	X(ND_WOOD, "ND WOOD", V_WOOD, 392.f, 24.f, 1.f, BOITE_ND_L, \
	  (0.5f, 0.4f, 0.45f, 0.5f, 0.35f, 0.12f, 0.5f, 0.35f, 0.5f, 0.5f), "NORD DRUM MARIMBA (Clavia, tuned bar; press = TIMBRE)") \
	X(ND_BELL, "ND BELL", V_TONAL, 261.6256f, 24.f, 1.f, BOITE_ND_L, \
	  (0.5f, 0.6f, 0.5f, 0.5f, 0.45f, 0.1f, 0.6f, 0.25f, 0.5f, 0.5f), "NORD DRUM HARMONIC (Clavia, resonant harmonics; press = TIMBRE)") \
	X(ND_SAW, "ND SAW", V_BASS, 65.4064f, 24.f, 1.f, BOITE_ND_L, \
	  (0.5f, 0.45f, 0.5f, 0.5f, 0.18f, 0.15f, 0.5f, 0.25f, 0.5f, 0.5f), "NORD DRUM ANALOG SAW (Clavia, two saws in a low pass; press = TIMBRE)") \
	X(ND_HAT, "ND HAT", V_CH, 0.f, 0.f, 1.f, BOITE_ND_L, \
	  (0.5f, 0.4f, 0.5f, 0.5f, 0.6f, 0.5f, 0.65f, 0.3f, 0.5f, 0.5f), "NORD DRUM HAT (Clavia, cymbal model; press = TIMBRE)") \
	X(ND_CYM, "ND CYM", V_CYMBAL, 0.f, 0.f, 1.f, BOITE_ND_L, \
	  (0.5f, 0.5f, 0.55f, 0.5f, 0.45f, 0.4f, 0.55f, 0.35f, 0.5f, 0.5f), "NORD DRUM CYMBAL (Clavia, cymbal model; press = TIMBRE)") \
	X(ND_CLAP, "ND CLAP", V_CLAP, 0.f, 0.f, 1.f, ("NOI FREQ", "DECAY", "RESO", "FILT ENV", "RATE", "CLAPS", "TAIL", "CLICK", "", ""), \
	  (0.5f, 0.42f, 0.45f, 0.6f, 0.5f, 0.4f, 0.5f, 0.2f, 0.5f, 0.5f), "NORD DRUM CLAP (Clavia, the noise's CLP envelope; press = RESO)")
#ifdef BOITES_CORPS
	static bool ndModal(int q) { return q == ND_SNR || q == ND_TOM || q == ND_HAND || q == ND_WOOD || q == ND_BELL; }
	void startNord() {
		e[0] = e[1] = e[2] = 1.f;
		s[4] = 0.f;
		if (kind == ND_CLAP) {
			hits = 1 + static_cast<int>(7.f * p[5] + 0.5f);
			next = 0;
			e[0] = e[1] = e[2] = 0.f;
		}
		if (!ndModal(kind))
			return;
		// TIMBRE: how much of what is over the first mode; a strong hit gives more.
		float open = expo(0.12f, 0.95f, p[2]) * (0.55f + 0.45f * vel);
		for (int i = 0; i < 8; i++) {
			float a = 1.f;
			if (kind == ND_WOOD || kind == ND_BELL) {
				// SPECTRA: the centre of the resonance, from the first partial to the seventh.
				float c = kind == ND_WOOD ? 4.f * p[4] : 7.f * p[4];
				float o = static_cast<float>(i) - c;
				a = i ? open * (0.12f + fexp2(-0.55f * o * o)) : 0.8f;
				if (kind == ND_WOOD && i > 4)
					a = 0.f;
			}
			else if (i) {
				float at = 1.f;
				for (int j = 0; j < i; j++)
					at *= open;
				a = (kind == ND_HAND ? 1.1f : 0.8f) * at;
			}
			m[i].re = 0.8f * a;
		}
	}
	void tickNord() {
		float d = p[1];
		bool cym = kind == ND_CYM;
		float len = kind == ND_KICK || kind == ND_BELL || kind == ND_FM || kind == ND_RING || kind == ND_SAW ? expo(0.06f, 5.f, d)
		            : kind == ND_HAT ? expo(0.025f, 2.f, d) : cym ? expo(0.2f, 6.f, d) : kind == ND_SNR ? expo(0.05f, 1.2f, d)
		                                                                                              : expo(0.05f, 3.5f, d);
		k[0] = fall(len);
		k[1] = fall(0.11f);
		k[2] = fall(0.35f * len);  // the timbre falls faster than the tone
		float bend = 2.f * p[3] - 1.f;
		w[5] = 3.6f * bend * std::fabs(bend) * (0.35f + 0.65f * vel);  // octaves at the hit
		if (kind == ND_CLAP) {
			k[0] = fall(expo(0.035f, 0.008f, p[4]));
			k[2] = fall(expo(0.05f, 2.f, d));
			f[0].set(expo(500.f, 4200.f, p[0]) * std::exp2(pitch) * fexp2(w[5] * 0.6f * (hits ? 1.f : e[2])), expo(0.7f, 9.f, p[2]), sr);
			return;
		}
		// The noise: a low pass on the kick and the bass, a band on the skins, a high pass on the snare and the metal.
		float n = expo(150.f, 13000.f, p[6]);
		f[0].set(n, 0.9f, sr);
		if (kind == ND_SAW)
			f[1].set(expo(120.f, 9000.f, p[2]) * (1.f + 5.f * p[2] * e[2]), 3.f, sr);
		if (kind == ND_HAT || cym) {
			static const float r[6] = {1.f, 1.413f, 1.931f, 2.537f, 3.203f, 4.071f};
			for (int i = 0; i < 6; i++)
				w[i == 5 ? 6 : i] = (cym ? 910.f : 1720.f) * r[i] * tuneBy(24.f) * fexp2(0.5f * w[5] * e[1]) / sr;
			f[1].set(expo(700.f, 9000.f, p[4]), 0.8f, sr);
			return;
		}
		if (!ndModal(kind)) {
			w[0] = kind == ND_KICK ? expo(1.02f, 4.2f, p[4]) : kind == ND_FM ? expo(0.25f, 9.f, p[4]) : kind == ND_RING ? expo(0.2f, 7.f, p[4])
			                                                                                             : fexp2(0.292f * p[4] * p[4]);
			return;
		}
		float base = hz * fexp2(w[5] * e[1]);
		for (int i = 0; i < 8; i++) {
			float r, t = len;
			if (kind == ND_WOOD) {
				static const float bar[8] = {1.f, 4.f, 9.2f, 16.4f, 24.2f, 24.2f, 24.2f, 24.2f};
				r = bar[i];
				t = len / (1.f + 1.3f * i);
			}
			else if (kind == ND_BELL) {
				r = static_cast<float>(i + 1) * (1.f + 0.0007f * i * i);
				t = len / (1.f + 0.18f * i);
			}
			else {
				// SPECTRA: the head stretched or slackened over the body (the first mode).
				r = 1.f + (skinRatio(i) - 1.f) * expo(0.35f, 2.8f, p[4]);
				t = len / (1.f + (kind == ND_HAND ? 0.35f : 0.6f) * i);
			}
			m[i].tune(base * r, t, sr);
		}
	}
	float runNord() {
		float amp = 0.25f + 0.75f * vel, y = 0.f;
		if (kind == ND_CLAP) {
			if (hits > 0 && --next <= 0) {
				hits--;
				next = static_cast<int>(expo(0.028f, 0.005f, p[4]) * sr);
				e[0] = 1.f;
				if (!hits)
					e[2] = 1.f;
			}
			f[0].run(white());
			y = 2.2f * f[0].bp * std::sqrt(f[0].k > 1.f ? 1.f : f[0].k) * (e[0] + 1.3f * p[6] * e[2]) + 1.1f * p[7] * vel * peak(0.0005f);
			e[0] *= k[0];
			e[2] *= k[2];
			return amp * y;
		}
		float up = kind == ND_HAT || kind == ND_CYM || ndModal(kind) ? 1.f : fexp2(w[5] * e[1]);
		float tim = p[2] * (0.55f + 0.45f * vel), env = e[0];
		switch (kind) {
			case ND_KICK: {
				// PUNCH, PUP: the first period an octave up.
				float fr = hz * up * (s[4] < 1.f ? 2.f : 1.f);
				s[4] += fr * dt;
				turn(0, fr);
				turn(1, fr * w[0]);
				float mixed = 0.75f * tim;
				y = (1.f - 0.6f * mixed) * sine(ph[0]) + mixed * e[2] * sine(ph[1]);
				break;
			}
			case ND_FM:
				turn(1, hz * up * w[0]);
				turn(0, hz * up);
				y = sine(ph[0] + 1.5f * tim * tim * (0.25f + 0.75f * e[2]) * sine(ph[1]));
				break;
			case ND_RING: {
				turn(1, hz * up * w[0]);
				turn(0, hz * up);
				float o = sine(ph[0]);
				y = mix(o, 1.3f * o * sine(ph[1] + 0.25f + 0.3f * tim * sine(ph[1])), sat01(1.6f * tim));
				break;
			}
			case ND_SAW:
				// The second saw goes up by half of SPECTRA, the first down by the other half: the pair stays in tune.
				turn(0, hz * up / w[0]);
				turn(1, hz * up * w[0]);
				f[1].run(0.55f * (saw(ph[0], hz * up / w[0] * dt) + saw(ph[1], hz * up * w[0] * dt)));
				y = tanhF(f[1].lp);
				break;
			case ND_HAT: case ND_CYM: {
				// Six sines in pairs, each bending the next: metal without a square.
				float x = 0.f;
				float md = 0.75f * p[2] * (0.4f + 0.6f * e[2]);
				for (int i = 0; i < 6; i += 2) {
					ph[i] += w[i];
					ph[i] -= ph[i] >= 1.f ? 1.f : 0.f;
					ph[i + 1] += w[i == 4 ? 6 : i + 1];
					ph[i + 1] -= ph[i + 1] >= 1.f ? 1.f : 0.f;
					float o = sine(ph[i + 1]);
					x += sine(ph[i] + md * o + 0.22f * x) + 0.6f * o;
				}
				f[1].run(0.4f * x);
				y = f[1].hp;
				break;
			}
			default:
				for (Tank& t : m)
					y += t.run(0.f);
				env = 1.f;
		}
		y *= env;
		if (p[5] > 0.f) {
			f[0].run(white());
			bool low = kind == ND_KICK || kind == ND_SAW, high = kind == ND_SNR || kind == ND_HAT || kind == ND_CYM;
			y += 1.3f * p[5] * (low ? f[0].lp : high ? f[0].hp : f[0].bp) * (kind == ND_SNR || high ? e[0] : e[2]);
		}
		y += (ndModal(kind) || kind == ND_SAW ? 1.8f : 1.2f) * p[7] * vel * peak(kind == ND_KICK ? 0.0009f : 0.0005f);
		for (int i = 0; i < 3; i++)
			e[i] *= k[i];
		return amp * y;
	}
#endif
