// FORÊT — the Oberheim DMX (1981; lot 2512). Read INSIDE boites::Voice (Boites.hpp).
// Source [DMX]: Oberheim's service manual, theory of the voice cards: each voice is its own card, "a clock, a triggerable 12-bit
// counter, a 4096 x 8 EPROM ... and an 8-bit companding DAC" (AM6070), its output through "a six-pole
// elliptic response low-pass filter" whose cutoff "is set above the frequency band of the sound"; the pitch is the
// clock's; two trigger inputs make three variations of each drum.
// So here: a memory of 4096 words that STOPS when the counter ends, words of 8 bits companded (core/MuLaw.hpp),
// held between two clocks (nothing smooths them but the filter), tuned by the clock alone: a drum tuned
// down is longer and darker, its images come under the filter. NOT ONE of Oberheim's samples is here: the
// words are formulas. (est.): the formulas, the 24 kHz of the clock, the filter's slopes (three sections of two poles).
#define BOITE_DMX(X) \
	X(DMX_BD, "DMX BD", V_KICK, 58.f, 18.f, 1.f, ("TUNE", "DECAY", "BEATER", "THUD", "FILTER", "MEMORY", "GRAIN", "", "", ""), \
	  (0.5f, 0.6f, 0.5f, 0.5f, 0.55f, 0.97f, 0.f, 0.5f, 0.5f, 0.5f), "DMX KICK (Oberheim's converter, sound made here; press = BEATER)") \
	X(DMX_SD, "DMX SD", V_SNARE, 178.f, 18.f, 1.f, ("TUNE", "DECAY", "WIRES", "ROOM", "FILTER", "MEMORY", "GRAIN", "", "", ""), \
	  (0.5f, 0.65f, 0.55f, 0.45f, 0.75f, 1.f, 0.f, 0.5f, 0.5f, 0.5f), "DMX SNARE (Oberheim's converter, sound made here; press = WIRES)") \
	X(DMX_CP, "DMX CP", V_CLAP, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "HANDS", "ROOM", "FILTER", "MEMORY", "GRAIN", "", "", ""), \
	  (0.5f, 0.65f, 0.5f, 0.45f, 0.7f, 1.f, 0.f, 0.5f, 0.5f, 0.5f), "DMX CLAP (Oberheim's converter, sound made here; press = HANDS)") \
	X(DMX_HH, "DMX HH", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "OPEN", "METAL", "FILTER", "MEMORY", "GRAIN", "", "", ""), \
	  (0.5f, 0.6f, 0.15f, 0.5f, 0.85f, 1.f, 0.f, 0.5f, 0.5f, 0.5f), "DMX HAT (Oberheim's converter, sound made here; press = OPEN)") \
	X(DMX_TM, "DMX TOM", V_TOM, 110.f, 24.f, 1.f, ("TUNE", "DECAY", "STICK", "SKIN", "FILTER", "MEMORY", "GRAIN", "", "", ""), \
	  (0.5f, 0.65f, 0.5f, 0.5f, 0.6f, 1.f, 0.f, 0.5f, 0.5f, 0.5f), "DMX TOM (Oberheim's converter, sound made here; press = STICK)") \
	X(DMX_RM, "DMX RIM", V_RIM, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "SHELL", "CRACK", "FILTER", "MEMORY", "GRAIN", "", "", ""), \
	  (0.5f, 0.6f, 0.5f, 0.5f, 0.8f, 1.f, 0.f, 0.5f, 0.5f, 0.5f), "DMX RIM (Oberheim's converter, sound made here; press = SHELL)")
#ifdef BOITES_CORPS
	static constexpr float kDmxRate = 24000.f;
	/// Word `n` of the memory, `t` its time at the clock's middle.
	float dmxAt(int n) const {
		float t = static_cast<float>(n) / kDmxRate, a = p[2], b = p[3];
		auto die = [](float at, float t60) { return at < 0.f ? 0.f : fexp2(-9.9657843f * at / t60); };
		auto dull = [&](int q) { return 0.5f * (hashNoise(q) + hashNoise(q - 1)); };
		switch (kind) {
			case DMX_BD:  // a damped acoustic drum, close to the skin
				return die(t, 0.42f) * sine(58.f * t + 0.32f * (1.f - die(t, 0.05f))) + 0.75f * b * die(t, 0.12f) * sine(121.f * t + 0.2f * (1.f - die(t, 0.03f)))
				       + a * (0.55f * die(t, 0.022f) * sine(1850.f * t) + 0.8f * die(t, 0.03f) * dull(n));
			case DMX_SD: {
				float body = 0.75f * die(t, 0.2f) * (sine(178.f * t + 0.12f * (1.f - die(t, 0.03f))) + 0.55f * sine(327.f * t));
				float room = (0.15f + 0.85f * b) * (1.f - die(t, 0.02f)) * die(t, 0.5f);
				return body + 0.95f * a * die(t, 0.19f) * dull(n) + 0.55f * room * bandNoise(n, 2100.f, 1900.f, 31);
			}
			case DMX_CP: {
				float y = 0.f, gap = 0.006f + 0.011f * a;
				for (int i = 0; i < 4; i++)
					y += die(t - gap * i * (1.f + 0.13f * i), i == 3 ? 0.06f : 0.018f) * bandNoise(n, 1050.f + 210.f * i, 900.f, 97 * i);
				return 0.8f * y + 0.55f * b * die(t - 3.f * gap, 0.42f) * bandNoise(n, 1400.f, 1100.f, 513);
			}
			case DMX_HH: {
				static const float r[5] = {3911.f, 5237.f, 6673.f, 8219.f, 9871.f};
				float m2 = 0.f;
				for (float q : r)
					m2 += sine(q * t + 0.4f * sine(0.37f * q * t));
				return die(t, expo(0.045f, 0.9f, a)) * (0.26f * b * m2 + (1.f - 0.6f * b) * 0.7f * (hashNoise(n) - hashNoise(n - 1)));
			}
			case DMX_TM:
				return die(t, 0.6f) * sine(110.f * t + 0.35f * (1.f - die(t, 0.09f))) + 0.7f * b * die(t, 0.26f) * (sine(175.f * t + 0.3f * (1.f - die(t, 0.07f))) + 0.5f * sine(238.f * t))
				       + a * (0.7f * die(t, 0.02f) * dull(n) + 0.35f * die(t, 0.03f) * sine(940.f * t));
			default:
				return die(t, 0.07f) * (0.55f * sine(1710.f * t) + a * (0.75f * sine(488.f * t) + 0.5f * sine(823.f * t))) + b * die(t, 0.011f) * dull(n);
		}
	}
	void startDmx() {
		e[0] = 1.f;
		e[1] = e[2] = 0.f;
		pos = 0;
		s[0] = 0.f;
		s[1] = mulaw::code(sat1(0.8f * dmxAt(0)));
	}
	static float sat1(float x) { return x > 1.f ? 1.f : (x < -1.f ? -1.f : x); }
	void tickDmx() {
		w[0] = std::exp2((p[0] - 0.5f) * (kPitch[kind].semis > 0.f ? kPitch[kind].semis : 24.f) / 6.f + pitch) * kDmxRate / sr;
		w[1] = kind == DMX_RM ? expo(80.f, 1500.f, p[5]) : expo(150.f, 4096.f, p[5]);  // MEMORY: the words read
		w[2] = 1.f + std::floor(11.f * p[6] * std::sqrt(p[6]) + 0.5f);              // GRAIN: a word in so many read
		k[0] = fall(kind == DMX_RM ? expo(0.01f, 0.25f, p[1]) : kind == DMX_HH ? expo(0.025f, 1.5f, p[1]) : expo(0.04f, 2.5f, p[1]));
		float at = expo(700.f, 14000.f, p[4]);
		f[0].set(at, 0.52f, sr);
		f[1].set(at, 0.71f, sr);
		f[2].set(at, 1.93f, sr);  // six poles in all
	}
	float runDmx() {
		s[0] += w[0];
		if (s[0] >= 1.f) {
			int jump = static_cast<int>(s[0]);
			s[0] -= static_cast<float>(jump);
			int was2 = pos / static_cast<int>(w[2]);
			pos += jump;
			if (static_cast<float>(pos) >= w[1])
				s[1] = 0.f, e[0] = 0.f;  // the counter has ended: the sound stops there
			else if (pos / static_cast<int>(w[2]) != was2)
				s[1] = mulaw::code(sat1(0.8f * dmxAt(pos / static_cast<int>(w[2]) * static_cast<int>(w[2]))));
		}
		f[0].run(s[1] * e[0]);
		f[1].run(f[0].lp);
		f[2].run(f[1].lp);
		e[0] *= k[0];
		return (0.25f + 0.75f * vel) * 1.2f * f[2].lp;
	}
#endif
