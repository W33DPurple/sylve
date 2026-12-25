// FORÊT — the Elektron Machinedrum, its E12 family. Read INSIDE boites::Voice (Boites.hpp).
// Source [MD] (MdTrx.hpp): "E12 is built on carefully processed sampled percussion sounds with
// individual control": PTCH, DEC, HP, HPQ, STRT ("moves the start point of the drum forward"), RTRG (the
// number of retrigs), RTIM (the time between them), BEND ("up or down into the basic pitch"), and
// one control of its own a machine (SNAP and SPLEN, RING, BC, BELL).
// NOT ONE of its samples is here: they are Elektron's. The "sample" is a formula read by the number of
// the sample (e12At): the program makes the sound, and what is the machine's is what it does with it: a
// start point, a speed, repeats, a bend, 12 bits. The formulas, the 32 kHz they are read at, the
// bits and RTIM in seconds (the manual's is relative to the tempo) are (est.).
#define BOITE_MD_E12(X) \
	X(E12_BD, "E12 BD", V_KICK, 52.f, 24.f, 1.f, ("TUNE", "DECAY", "SNAP", "BEND", "SNAP LEN", "START", "RETRIG", "RTRG TIM", "", ""), \
	  (0.5f, 0.55f, 0.35f, 0.5f, 0.35f, 0.f, 0.f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM E12-BD (Elektron, sound made here; press = SNAP)") \
	X(E12_SD, "E12 SD", V_SNARE, 185.f, 24.f, 1.f, ("TUNE", "DECAY", "RING", "BEND", "HPF", "START", "RETRIG", "RTRG TIM", "", ""), \
	  (0.5f, 0.55f, 0.3f, 0.5f, 0.2f, 0.f, 0.f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM E12-SD (Elektron, sound made here; press = RING)") \
	X(E12_BC, "E12 BC", V_CONGA, 200.f, 24.f, 1.f, ("TUNE", "DECAY", "BONG/CNG", "BEND", "HPF", "START", "RETRIG", "RTRG TIM", "", ""), \
	  (0.5f, 0.55f, 0.4f, 0.5f, 0.1f, 0.f, 0.f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM E12-BC (Elektron, bongo .. conga made here)") \
	X(E12_HH, "E12 HH", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "HPQ", "BEND", "HPF", "START", "RETRIG", "RTRG TIM", "", ""), \
	  (0.5f, 0.4f, 0.2f, 0.5f, 0.5f, 0.f, 0.f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM E12-CH/OH (Elektron, sound made here; press = HPQ)") \
	X(E12_RC, "E12 RC", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "BELL", "BEND", "HPF", "START", "RETRIG", "RTRG TIM", "", ""), \
	  (0.5f, 0.6f, 0.4f, 0.5f, 0.35f, 0.f, 0.f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM E12-RC (Elektron, ride made here; press = BELL)")
#ifdef BOITES_CORPS
	static constexpr float kE12Rate = 32000.f;
	/// Sample `n` of the sound, before the 12 bits. Same `n`, same value: a sample, made not recorded.
	float e12At(int n) const {
		float t = static_cast<float>(n) / kE12Rate;
		if (kind >= E12_CP)
			return e12Plus(n, t);  // (lot 2512) Plus.hpp
		auto die = [t](float t60) { return fexp2(-9.9657843f * t / t60); };
		switch (kind) {
			case E12_BD: {
				float glide = 1.f - die(0.11f);
				return die(1.6f) * sine(52.f * t + 1.9f * glide) + 0.35f * die(0.012f) * hashNoise(n);
			}
			case E12_SD: {
				float n1 = hashNoise(n), n0 = hashNoise(n - 1);
				float ring = die(0.9f) * (sine(622.f * t) + 0.6f * sine(1043.f * t));
				return 0.62f * die(0.22f) * (sine(185.f * t + 0.25f * (1.f - die(0.04f))) + 0.5f * sine(331.f * t)) + 0.4f * die(0.34f) * (n1 - 0.7f * n0)
				       + 0.45f * p[2] * ring;
			}
			case E12_BC: {  // the bongo: high, short, dry; the conga: an octave under, long, a slap
				float c = p[2];
				float b = die(0.13f) * (sine(400.f * t) + 0.5f * die(0.05f) * sine(1090.f * t));
				float g = die(0.5f) * sine(200.f * t + 0.12f * (1.f - die(0.03f))) + 0.3f * die(0.09f) * sine(441.f * t) + 0.3f * die(0.01f) * hashNoise(n);
				return mix(b, g, c);
			}
			case E12_HH: {
				static const float r[6] = {2351.f, 3377.f, 4211.f, 5419.f, 6883.f, 8117.f};
				float m = 0.f;
				for (float q : r)
					m += sine(q * t + 0.35f * sine(0.417f * q * t));
				return die(1.8f) * (0.16f * m + 0.45f * (hashNoise(n) - hashNoise(n - 1)) * (0.6f + 0.4f * die(0.05f)));
			}
			default: {
				static const float r[6] = {1187.f, 1723.f, 2531.f, 3643.f, 4817.f, 6271.f};
				float m = 0.f;
				for (float q : r)
					m += sine(q * t + 0.3f * sine(0.293f * q * t));
				float bell = die(2.2f) * (sine(562.f * t) + 0.7f * sine(845.f * t) + 0.5f * sine(1406.f * t));
				return die(3.5f) * (0.13f * m + 0.12f * hashNoise(n)) * (1.f - 0.5f * p[2]) + 0.4f * p[2] * bell + 0.25f * die(0.02f) * hashNoise(n);
			}
		}
	}
	float e12Bits(int n) const { return std::floor(e12At(n) * 2048.f + 0.5f) * (1.f / 2048.f); }
	void e12Go() {
		float at = 0.09f * p[5] * p[5] * kE12Rate;
		next = static_cast<int>(w[1]);
		pos = static_cast<int>(at);
		s[0] = 0.f;
		s[1] = e12Bits(pos);
		s[2] = e12Bits(pos + 1);
		e[1] = e[2] = 1.f;
	}
	void startE12() {
		hits = static_cast<int>(24.f * p[6] * p[6] + 0.5f);
		w[1] = expo(0.003f, 0.3f, p[7]) * sr;
		e[0] = 1.f;
		e12Go();
	}
	void tickE12() {
		w[0] = std::exp2((p[0] - 0.5f) * (kPitch[kind].semis > 0.f ? kPitch[kind].semis : 24.f) / 6.f + pitch) * kE12Rate / sr;
		w[1] = expo(0.003f, 0.3f, p[7]) * sr;  // from a buzz to an eighth
		k[0] = fall(expo(0.03f, 6.f, p[1]));
		k[1] = fall(0.12f);
		k[2] = fall(expo(0.008f, 0.25f, p[4]));
		f[0].set(kind == E12_BD ? 20.f : expo(kind == E12_HH || kind == E12_TA ? 1500.f : 30.f, 9000.f, p[4]), kind == E12_HH || kind == E12_CP || kind == E12_CC || kind == E12_TA ? expo(0.7f, 9.f, p[2]) : 0.75f, sr);
	}
	float runE12() {
		if (hits > 0 && --next <= 0) {
			hits--;
			e[0] = 1.f;
			e12Go();
			fresh = true;  // the cut of a pitched sound is let go, not heard as a click
		}
		float y = s[1] + (s[2] - s[1]) * s[0];
		float b = 2.f * p[3] - 1.f;
		s[0] += w[0] * (b == 0.f ? 1.f : fexp2(2.5f * b * std::fabs(b) * e[1]));
		if (s[0] >= 1.f) {
			int jump = static_cast<int>(s[0]);
			s[0] -= static_cast<float>(jump);
			pos += jump;
			s[1] = jump == 1 ? s[2] : e12Bits(pos);
			s[2] = e12Bits(pos + 1);
		}
		if (kind == E12_BD) {
			// SNAP: the first moments pushed and clipped, for SPLEN.
			float g = 1.f + 9.f * p[2] * e[2];
			y = mix(y, clipF(0.7f * g * y), sat01(4.f * p[2] * e[2])) + 0.5f * p[2] * e[2] * white() * (0.3f + 0.7f * p[2]);
		}
		else {
			f[0].run(y);
			y = f[0].hp;
		}
		y *= e[0];
		for (int i = 0; i < 3; i++)
			e[i] *= k[i];
		return (0.25f + 0.75f * vel) * y;
	}
#endif
