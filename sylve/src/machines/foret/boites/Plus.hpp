// FORÊT — what the Machinedrum and the Analog Rytm had left out (lot 2512). Read INSIDE boites::Voice
// (Boites.hpp). They stand with their boxes in the lists (boxOf); their numbers come after VB OH's.
// Sources [MD] (MdTrx.hpp), appendix A: E12-CP, CC, TA (PTCH DEC HP HPQ STRT RTRG RTIM BEND), E12-BR (REAL
// "enhances the effect of the brush"), E12-SH (SLEW "the effect of shaking back and forth"), PI-RS (PTCH
// DEC HARD RING RVOL RDEC); [AR] (Rytm.hpp), appendix D: BD ACOUSTIC (TUN SWT SWD DEC HLD IMP WAV, six
// waves), SD ACOUSTIC (TUN NOD NOL BDY HLD IMP SWD); IMP "the level of the digital transient ... a mix
// of PCM and noise". Not one of Elektron's samples is here: the E12 sounds are formulas (MdE12.hpp, e12At)
// and the Rytm's transient is a struck beater computed here. Every frequency, time and law is (est.).
#define BOITE_MD_PLUS(X) \
	X(E12_CP, "E12 CP", V_CLAP, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "HPQ", "BEND", "HPF", "START", "RETRIG", "RTRG TIM", "", ""), \
	  (0.5f, 0.5f, 0.15f, 0.5f, 0.35f, 0.f, 0.f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM E12-CP (Elektron, clap made here; press = HPQ)") \
	X(E12_CC, "E12 CC", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "HPQ", "BEND", "HPF", "START", "RETRIG", "RTRG TIM", "", ""), \
	  (0.5f, 0.6f, 0.15f, 0.5f, 0.3f, 0.f, 0.f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM E12-CC (Elektron, crash made here; press = HPQ)") \
	X(E12_BR, "E12 BR", V_SNARE, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "REAL", "BEND", "HPF", "START", "RETRIG", "RTRG TIM", "", ""), \
	  (0.5f, 0.6f, 0.4f, 0.5f, 0.2f, 0.f, 0.f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM E12-BR (Elektron, brushed snare made here; press = REAL)") \
	X(E12_TA, "E12 TA", V_TAMB, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "HPQ", "BEND", "HPF", "START", "RETRIG", "RTRG TIM", "", ""), \
	  (0.5f, 0.5f, 0.15f, 0.5f, 0.35f, 0.f, 0.f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM E12-TA (Elektron, tambourine made here; press = HPQ)") \
	X(E12_SH, "E12 SH", V_SHAKER, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "SLEW", "BEND", "HPF", "START", "RETRIG", "RTRG TIM", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.5f, 0.4f, 0.f, 0.f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM E12-SH (Elektron, shaker made here; press = SLEW)") \
	X(PI_RS, "PI RS", V_RIM, 392.f, 24.f, 1.f, ("TUNE", "DECAY", "HARD", "RING", "SNARE", "SNR DEC", "", "", "", ""), \
	  (0.5f, 0.45f, 0.6f, 0.45f, 0.3f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM P-I RS (Elektron, modelled rimshot; press = HARD)")
#define BOITE_AR_PLUS(X) \
	X(AR_BDAC, "AR BDAC", V_KICK, 55.f, 18.f, 1.f, ("TUNE", "DECAY", "IMPACT", "SWEEP D", "SWEEP T", "WAVE", "HOLD", "DRIVE", "", ""), \
	  (0.5f, 0.4f, 0.55f, 0.3f, 0.3f, 0.05f, 0.1f, 0.12f, 0.5f, 0.5f), "ANALOG RYTM BD ACOUSTIC (Elektron, beater computed; press = IMPACT)") \
	X(AR_SDAC, "AR SDAC", V_SNARE, 190.f, 18.f, 1.f, ("TUNE", "NOI DEC", "IMPACT", "SWEEP D", "NOISE", "BODY DEC", "HOLD", "DRIVE", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.25f, 0.5f, 0.4f, 0.05f, 0.12f, 0.5f, 0.5f), "ANALOG RYTM SD ACOUSTIC (Elektron, stick computed; press = IMPACT)")
#ifdef BOITES_CORPS
	/// The noise of sample `n` round `fc` Hz, about `bw` wide each side: slow noise times a sine.
	static float bandNoise(int n, float fc, float bw, int seed) {
		float at = static_cast<float>(n) * bw / kE12Rate;
		int i = static_cast<int>(at);
		float t = at - static_cast<float>(i), p = static_cast<float>(n) * fc / kE12Rate;
		auto slow = [&](int q) { return hashNoise(q + seed) + (hashNoise(q + seed + 1) - hashNoise(q + seed)) * t; };
		return 1.2f * (slow(i) * sine(p) + slow(i + 7919) * sine(p + 0.25f));
	}
	/// The sounds of the E12 machines of this file (`t` seconds, `die` = 60 dB in so many).
	float e12Plus(int n, float t) const {
		auto die = [](float at, float t60) { return at < 0.f ? 0.f : fexp2(-9.9657843f * at / t60); };
		switch (kind) {
			case E12_CP: {  // four hands, then the room
				float a = 0.f;
				static const float at[4] = {0.f, 0.0095f, 0.0205f, 0.031f};
				for (int i = 0; i < 4; i++)
					a += die(t - at[i], i == 3 ? 0.07f : 0.022f);
				float room = t < 0.031f ? 0.f : die(t - 0.031f, 0.7f);
				return 0.75f * a * (bandNoise(n, 1150.f, 900.f, 11) + 0.35f * hashNoise(n)) + 0.33f * room * bandNoise(n, 1500.f, 1300.f, 77);
			}
			case E12_CC: {
				static const float r[7] = {613.f, 1427.f, 2239.f, 3371.f, 4583.f, 6089.f, 7927.f};
				float y = 0.f;
				for (int i = 0; i < 7; i++)
					y += sine(r[i] * t + 0.6f * sine(0.383f * r[i] * t)) * die(t, i < 3 ? 2.6f : 4.f);
				float open = 1.f - die(t, 0.09f);  // the plate opens after the stick
				return 0.11f * y * (0.6f + 0.4f * open) + die(t, 3.2f) * (0.3f * open * hashNoise(n) + 0.16f * bandNoise(n, 5200.f, 2400.f, 5)) + 0.4f * die(t, 0.04f) * hashNoise(n);
			}
			case E12_BR: {  // the wires land, then sweep the head; REAL: the grain of the sweep and its circle
				float land = die(t, 0.09f), sweep = (1.f - die(t, 0.12f)) * die(t, 1.1f);
				float circle = 1.f + p[2] * sine(6.5f * t + 0.6f);
				float grain = mix(1.f, 2.2f * std::fabs(hashNoise(n / 24)), p[2]);
				float head = die(t, 0.13f) * sine(178.f * t + 0.1f * (1.f - die(t, 0.03f)));
				return 0.35f * head * (1.f - 0.4f * p[2]) + 0.5f * land * hashNoise(n) + (0.22f + 0.4f * p[2]) * sweep * circle * grain * (0.6f * bandNoise(n, 3300.f, 2300.f, 3) + 0.5f * hashNoise(n));
			}
			case E12_TA: {  // five pairs of jingles that do not land together
				static const float r[5] = {4310.f, 5270.f, 6430.f, 7690.f, 9170.f}, at[5] = {0.f, 0.006f, 0.017f, 0.029f, 0.046f};
				float y = 0.f;
				for (int i = 0; i < 5; i++) {
					float a = die(t - at[i], 0.3f + 0.05f * i) + 0.45f * die(t - at[i] - 0.071f, 0.22f);
					y += a * (0.55f * sine(r[i] * t) + 0.35f * sine(1.031f * r[i] * t) + 0.5f * (hashNoise(n + 401 * i) - hashNoise(n + 401 * i - 1)));
				}
				return 0.24f * y;
			}
			default: {  // SH: out and back, SLEW the hand's weight on the way back and how slow it is
				float back = 0.07f + 0.11f * p[2];
				auto swing = [&](float at, float rise, float t60) { return at < 0.f ? 0.f : (1.f - die(at, rise)) * die(at, t60); };
				float a = swing(t, 0.02f + 0.05f * p[2], 0.13f) + (0.25f + 0.95f * p[2]) * swing(t - back, 0.03f + 0.09f * p[2], 0.17f);
				return 1.3f * a * (0.6f * bandNoise(n, 6100.f, 2600.f, 21) + 0.5f * (hashNoise(n) - hashNoise(n - 1)));
			}
		}
	}
	void startPlus() {
		e[0] = e[1] = e[2] = 1.f;
		s[1] = 0.f;
		if (kind != PI_RS)
			e[2] = 0.f, w[3] = 1.f;
	}
	void tickPlus() {
		if (kind == PI_RS) {
			// The rim and the head struck at once: the head's modes, then the hoop's (est.).
			static const float r[8] = {1.f, 1.594f, 2.296f, 2.92f, 4.37f, 5.21f, 6.83f, 8.47f};
			float len = expo(0.03f, 0.9f, p[1]);
			for (int i = 0; i < 8; i++) {
				bool hoop = i >= 4;
				m[i].tune(hz * r[i], hoop ? len * mix(0.2f, 1.6f, p[3]) : len / (1.f + 0.35f * i), sr);
				g[i] = hoop ? 0.12f + 0.75f * p[3] : 0.75f / (1.f + 0.3f * i);
			}
			w[0] = expo(0.0022f, 0.00016f, p[2]);
			k[0] = 0.f;
			k[1] = fall(expo(0.03f, 1.2f, p[5]));
			k[2] = fall(0.012f);
			f[0].set(2600.f, 0.7f, sr);
			return;
		}
		bool bd = kind == AR_BDAC;
		k[0] = fall(bd ? expo(0.08f, 4.f, p[1]) : expo(0.05f, 1.2f, p[5]));
		k[1] = fall(bd ? expo(0.02f, 1.2f, p[4]) : 0.07f);
		k[2] = bd ? 0.f : fall(expo(0.05f, 2.f, p[1]));
		w[0] = 0.4f * p[6] * p[6];  // HLD, seconds
		w[1] = (bd ? 3.f : 2.6f) * p[3] * std::sqrt(p[3]);
		w[2] = fall(bd ? 0.03f : 0.022f);
		// The transient: a felt beater on a head (its slap, its wood), a stick on another.
		m[0].tune(bd ? 172.f : 410.f, bd ? 0.05f : 0.045f, sr);
		m[1].tune(bd ? 1130.f : 1720.f, bd ? 0.018f : 0.02f, sr);
		m[2].tune(bd ? 2870.f : 4150.f, 0.011f, sr);
		f[0].set(bd ? 3800.f : 9000.f, 0.7f, sr);
		f[1].set(1700.f, 0.6f, sr);
		f[2].set(9500.f, 0.7f, sr);
	}
	float runPlus() {
		float amp = 0.25f + 0.75f * vel, y = 0.f;
		if (kind == PI_RS) {
			float x = mallet(w[0]);
			for (int i = 0; i < 8; i++)
				y += m[i].run(g[i] * x);
			s[1] += (std::fabs(y) - s[1]) * 0.03f;
			f[0].run(white());
			y += f[0].hp * (1.5f * p[4] * (0.5f * e[1] + 0.7f * s[1]) + 0.5f * p[2] * e[2]);
			e[0] = 0.f;
			e[1] *= k[1];
			e[2] *= k[2];
			return amp * y;
		}
		bool bd = kind == AR_BDAC;
		float t = age * dt;
		if (age == 0 && !bd)
			e[2] = 1.f;
		turn(0, hz * fexp2(w[1] * e[1]));
		if (!bd)
			turn(1, 1.593f * hz);  // (relecture) its own phase: hz * age jumped each time TUNE moved
		float d = hz * dt;
		y = e[0] * (bd ? 1.05f * arBlend(p[5], 6, ph[0], d) : 0.75f * sine(ph[0]) + 0.2f * sine(ph[1]));
		// IMPACT: 0.8 ms of push into the beater's three modes, and its brush of noise.
		float x = mallet(0.0008f), n = white();
		f[0].run(n * w[3]);
		float hit = m[0].run(1.1f * x) + 0.8f * m[1].run(x) + 0.45f * m[2].run(x) + 0.7f * (bd ? f[0].lp : f[0].bp);
		y += (bd ? 1.25f : 3.f) * p[2] * hit * (0.5f + 0.5f * vel);
		if (!bd) {
			f[1].run(n * e[2]);
			f[2].run(f[1].hp);
			y += 1.2f * p[4] * f[2].lp;
		}
		if (p[7] > 0.f)
			y = drive(y, p[7], 18.f);
		if (t >= w[0])
			e[0] *= k[0];
		e[1] *= k[1];
		if (!bd)
			e[2] *= k[2];
		w[3] *= w[2];
		return amp * y;
	}
#endif
