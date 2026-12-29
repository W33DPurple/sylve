// FORÊT — the Roland TR-707 (1985; 28/12). Read INSIDE boites::Voice (Boites.hpp).
// Sources [707]: hkadesign.org.uk/tr707expansion.html (what its ROMs hold: 8-bit words, linear; 4096 of them at 25 kHz a drum = 164 ms,
// 8192 at 12.5 kHz a tom, 8192 at 25 kHz the hat, ONE memory for the closed and the open one; 32768 of 6 bits a cymbal), and
// Roland's own article on the TR-707 (the words do not decay by themselves, an analog envelope and VCA come after the converter).
// So here: words by formula, held between two clocks with nothing to smooth them, a memory that STOPS, an envelope after it. NOT
// ONE of Roland's samples is here: the tones, the noises and the envelopes below were set until their third octaves in seven
// slices of time came to 3 to 6 dB of a real machine's (a recording measured, nothing taken from it).
//   TUNE  the clock (a known change to the machine: its images and its length move with it);   DECAY  every envelope, and past
//   the middle a memory longer than the machine's;   TONE  lows against highs. At the middle each is the machine as it is.
#define BOITE_TR707(X) \
	X(S7_BD, "707 BD", V_KICK, 62.f, 18.f, 1.f, ("TUNE", "DECAY", "BEATER", "TONE", "SWEEP", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "707 KICK (its converter and memory, sound made here; press = BEATER)") \
	X(S7_SD, "707 SD", V_SNARE, 153.f, 18.f, 1.f, ("TUNE", "DECAY", "WIRES", "TONE", "", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "707 SNARE (its converter and memory, sound made here; press = WIRES)") \
	X(S7_RM, "707 RIM", V_RIM, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "CRACK", "TONE", "", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "707 RIM (its converter and memory, sound made here; press = CRACK)") \
	X(S7_TM, "707 TOM", V_TOM, 121.f, 24.f, 1.f, ("TUNE", "DECAY", "STICK", "TONE", "SWEEP", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "707 TOM (its converter and memory, sound made here; press = STICK)") \
	X(S7_CB, "707 CB", V_COWBELL, 546.f, 12.f, 1.f, ("TUNE", "DECAY", "CLANG", "TONE", "", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "707 COWBELL (its converter and memory, sound made here; press = CLANG)") \
	X(S7_CP, "707 CP", V_CLAP, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "ROOM", "TONE", "SPREAD", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "707 CLAP (its converter and memory, sound made here; press = ROOM)") \
	X(S7_TB, "707 TAMB", V_TAMB, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "METAL", "TONE", "", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "707 TAMBOURINE (its converter and memory, sound made here; press = METAL)") \
	X(S7_CH, "707 CH", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "METAL", "TONE", "", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "707 CLOSED HAT (its converter and memory, sound made here; press = METAL)") \
	X(S7_OH, "707 OH", V_OH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "METAL", "TONE", "", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "707 OPEN HAT (its converter and memory, sound made here; press = closes it)") \
	X(S7_CR, "707 CRSH", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "METAL", "TONE", "", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "707 CRASH (its converter and memory, sound made here; press = stops it)") \
	X(S7_RD, "707 RIDE", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "METAL", "TONE", "", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "707 RIDE (its converter and memory, sound made here; press = stops it)")
#ifndef BOITES_CORPS
namespace foret {
namespace boites {
namespace tr707 {
struct Tone {
	float hz, gain, t60, bend;  // bend: its share of the word's fall in pitch
};
struct Air {
	float kind, hz, q, gain, t60, from;  // a noise: 0 low-passed, 1 a band, 2 high-passed; from: 0 at once, 1 the four hands, else seconds
};
struct Word {
	float clock;
	int words;
	float steps, level, hold, vca;  // the converter's steps a side; the envelope after it: held, then 60 dB in `vca`
	float bend[4];                  // how far and how long (two falls)
	float hands[3];                 // the clap: the gap, how each hand is to the one before, its t60
	Tone tone[9];
	Air air[3];
};
constexpr Word kWord[] = {
	// the bass drum 1
	{25000.f, 4096, 127.f, 0.8f, 0.05297f, 0.05531f, {2.987f, 0.00762f, 0.3887f, 0.01782f}, {0.011f, 1.f, 0.05f},
	 {{62.f, 1.f, 0.5304f, 1.f}},
	 {{1.f, 1504.f, 0.8f, 0.6916f, 0.03237f, 0.f}, {0.f, 900.f, 0.7f, 0.5619f, 0.04892f, 0.f}}},
	// the snare 1
	{25000.f, 4096, 127.f, 0.55f, 1000.f, 1.f, {5.967f, 0.001283f, 0.f, 1.f}, {0.011f, 1.f, 0.05f},
	 {{153.f, 1.f, 0.1588f, 1.f}, {272.4f, 0.1588f, 0.1859f, 0.3f}},
	 {{0.f, 2153.f, 0.7f, 0.549f, 0.235f, 0.f}, {1.f, 4015.f, 0.8f, 0.2751f, 0.35f, 0.f}}},
	// the rim shot
	{25000.f, 4096, 127.f, 0.3f, 0.01094f, 0.1125f, {0.f, 1.f, 0.f, 1.f}, {0.011f, 1.f, 0.05f},
	 {{879.f, 1.f, 0.5063f, 0.f}, {1553.f, 0.5043f, 0.5063f, 0.f}, {3930.f, 1.381f, 0.0639f, 0.f}, {1073.f, 0.4237f, 0.5063f, 0.f}, {250.f, 0.4985f, 0.05f, 0.f}},
	 {{1.f, 2009.f, 1.f, 3.023f, 0.4604f, 0.f}, {2.f, 6000.f, 0.7f, 0.08086f, 0.05195f, 0.f}}},
	// the toms: one, tuned
	{12500.f, 8192, 127.f, 0.4f, 1000.f, 1.f, {0.2777f, 0.1005f, 0.8564f, 0.012f}, {0.011f, 1.f, 0.05f},
	 {{121.f, 1.f, 1.258f, 1.f}, {237.2f, 0.3295f, 0.437f, 1.f}, {377.5f, 0.2971f, 0.2612f, 1.f}, {157.3f, 0.6046f, 0.2343f, 1.f}},
	 {{0.f, 4894.f, 0.7f, 0.9615f, 0.1046f, 0.f}, {1.f, 1128.f, 1.f, 0.9142f, 0.1996f, 0.f}}},
	// the cowbell
	{25000.f, 4096, 127.f, 0.35f, 0.02777f, 0.4134f, {0.f, 1.f, 0.f, 1.f}, {0.011f, 1.f, 0.05f},
	 {{546.f, 1.f, 0.5012f, 0.f}, {628.f, 0.7869f, 0.05797f, 0.f}, {1045.f, 0.476f, 0.2715f, 0.f}, {1805.f, 0.2499f, 0.2715f, 0.f}, {2337.f, 0.1985f, 0.2715f, 0.f}, {4000.f, 0.194f, 0.1339f, 0.f}, {5300.f, 0.194f, 0.1339f, 0.f}, {7600.f, 0.194f, 0.1339f, 0.f}},
	 {{2.f, 1610.f, 0.7f, 0.3154f, 0.1381f, 0.f}}},
	// the hand clap
	{25000.f, 4096, 127.f, 1.658f, 1000.f, 1.f, {0.f, 1.f, 0.f, 1.f}, {0.01114f, 1.286f, 0.05847f},
	 {},
	 {{1.f, 1221.f, 2.279f, 1.f, 0.1054f, 1.f}, {2.f, 1792.f, 0.7f, 0.06957f, 0.1054f, 1.f}, {1.f, 1282.f, 2.279f, 0.4328f, 0.3118f, 0.03342f}}},
	// the tambourine
	{25000.f, 4096, 127.f, 0.2f, 0.03f, 1.f, {0.f, 1.f, 0.f, 1.f}, {0.011f, 1.f, 0.05f},
	 {{4666.f, 1.f, 0.2167f, 0.f}, {6456.f, 0.3761f, 0.2357f, 0.f}, {5959.f, 0.2987f, 0.2357f, 0.f}, {8033.f, 0.2611f, 0.2357f, 0.f}, {7693.f, 0.2611f, 0.2357f, 0.f}, {11330.f, 0.07532f, 0.2357f, 0.f}, {9876.f, 0.07532f, 0.2357f, 0.f}, {5514.f, 0.07532f, 0.2357f, 0.f}},
	 {{2.f, 6507.f, 1.f, 1.332f, 0.3807f, 0.f}, {2.f, 6507.f, 1.f, 1.95f, 0.02f, 0.012f}}},
	// the hat: one memory, a short envelope
	{25000.f, 8192, 127.f, 0.3f, 0.008979f, 0.1745f, {0.f, 1.f, 0.f, 1.f}, {0.011f, 1.f, 0.05f},
	 {{6586.f, 0.1968f, 100.f, 0.f}, {7286.f, 0.1574f, 100.f, 0.f}, {4800.f, 0.1476f, 100.f, 0.f}, {3750.f, 0.1476f, 100.f, 0.f}, {9450.f, 0.1476f, 100.f, 0.f}, {5610.f, 0.1377f, 100.f, 0.f}, {8260.f, 0.1279f, 100.f, 0.f}, {4234.f, 0.09838f, 100.f, 0.f}, {9989.f, 0.09838f, 100.f, 0.f}},
	 {{2.f, 5540.f, 0.9188f, 1.192f, 100.f, 0.f}, {0.f, 2980.f, 0.7f, 0.6513f, 100.f, 0.f}, {1.f, 7000.f, 1.f, 0.3375f, 0.05f, 0.f}}},
	// and a long one
	{25000.f, 8192, 127.f, 0.3f, 0.f, 1.383f, {0.f, 1.f, 0.f, 1.f}, {0.011f, 1.f, 0.05f},
	 {{6586.f, 0.1968f, 100.f, 0.f}, {7286.f, 0.1574f, 100.f, 0.f}, {4800.f, 0.1476f, 100.f, 0.f}, {3750.f, 0.1476f, 100.f, 0.f}, {9450.f, 0.1476f, 100.f, 0.f}, {5610.f, 0.1377f, 100.f, 0.f}, {8260.f, 0.1279f, 100.f, 0.f}, {4234.f, 0.09838f, 100.f, 0.f}, {9989.f, 0.09838f, 100.f, 0.f}},
	 {{2.f, 5540.f, 0.9188f, 1.192f, 100.f, 0.f}, {0.f, 2980.f, 0.7f, 0.6513f, 100.f, 0.f}, {1.f, 7000.f, 1.f, 0.3375f, 0.05f, 0.f}}},
	// the crash (6 bits)
	{25000.f, 32768, 31.f, 0.25f, 0.1005f, 3.306f, {0.f, 1.f, 0.f, 1.f}, {0.011f, 1.f, 0.05f},
	 {{441.f, 0.1134f, 100.f, 0.f}, {3709.f, 0.1134f, 100.f, 0.f}, {508.f, 0.09071f, 100.f, 0.f}, {3232.f, 0.07937f, 100.f, 0.f}, {482.f, 0.06803f, 100.f, 0.f}, {4037.f, 0.06803f, 100.f, 0.f}, {604.f, 0.06803f, 100.f, 0.f}, {4202.f, 0.06803f, 100.f, 0.f}, {576.f, 0.06803f, 100.f, 0.f}},
	 {{2.f, 2065.f, 0.7127f, 0.1072f, 100.f, 0.f}, {1.f, 2560.f, 0.7f, 0.6545f, 100.f, 0.f}, {1.f, 2801.f, 0.7f, 0.1015f, 0.2319f, 0.f}}},
	// the ride (6 bits)
	{25000.f, 32768, 31.f, 0.25f, 0.0003139f, 2.127f, {0.f, 1.f, 0.f, 1.f}, {0.011f, 1.f, 0.05f},
	 {{6339.f, 0.5122f, 100.f, 0.f}, {10010.f, 0.3585f, 100.f, 0.f}, {8660.f, 0.3227f, 100.f, 0.f}, {6774.f, 0.3227f, 100.f, 0.f}, {9272.f, 0.2868f, 100.f, 0.f}, {8264.f, 0.2868f, 100.f, 0.f}, {3343.f, 0.2868f, 100.f, 0.f}, {11700.f, 0.2868f, 100.f, 0.f}, {1260.f, 0.0717f, 100.f, 0.f}},
	 {{2.f, 6017.f, 1.91f, 1.487f, 100.f, 0.f}, {1.f, 1263.f, 0.7f, 1.157f, 100.f, 0.f}, {1.f, 903.6f, 0.7f, 0.1729f, 0.2939f, 0.f}}},
};
}  // namespace tr707
}  // namespace boites
}  // namespace foret
#else
	/// Word `n` of the memory. w: 1 the length of all, 2 the tones, 3 the noise, 4 the clap's room, 5 the fall, 6 the clap's gap; g[2] the cowbell's other tones.
	float word707(const tr707::Word& m, int n) {
		const float t = static_cast<float>(n) / m.clock, len = w[1];
		auto die = [](float at, float t60) { return fexp2(-9.9657843f * at / t60); };
		auto last = [len](float t60) { return t60 > 0.06f ? t60 * len : t60; };  // what is only a knock stays one
		const float fall1 = m.bend[0] == 0.f ? 0.f : m.bend[0] * m.bend[1] * (1.f - fexp2(-1.442695f * t / m.bend[1]));
		const float fall2 = m.bend[2] == 0.f ? 0.f : m.bend[2] * m.bend[3] * (1.f - fexp2(-1.442695f * t / m.bend[3]));
		const float fallen = w[5] * (fall1 + fall2);
		float y = 0.f;
		for (int i = 0; i < 9 && m.tone[i].gain != 0.f; i++) {
			const tr707::Tone& q = m.tone[i];
			y += (i ? g[2] : 1.f) * q.gain * die(t, last(q.t60)) * sine(q.hz * (t + q.bend * fallen));
		}
		y *= w[2];
		for (int i = 0; i < 3 && m.air[i].gain != 0.f; i++) {
			const tr707::Air& q = m.air[i];
			Filt& z = f[i];
			z.run(hashNoise(n + 977 * i));
			float by = 0.f;
			if (q.from == 0.f)
				by = die(t, last(q.t60));
			else if (q.from == 1.f) {
				float hand = 1.f;
				for (int h = 0; h < 4; h++, hand *= m.hands[1])
					if (t >= h * w[6])
						by += hand * die(t - h * w[6], h < 3 ? m.hands[2] : last(q.t60));
			}
			else {
				const float at = kind == S7_CP ? 3.f * w[6] : q.from;
				by = t < at ? 0.f : (kind == S7_CP ? w[4] : 1.f) * die(t - at, last(q.t60));
			}
			y += w[3] * q.gain * by * (q.kind == 0.f ? z.lp : q.kind == 1.f ? z.k * z.bp : z.hp);
		}
		y *= m.level;
		y = y > 1.f ? 1.f : (y < -1.f ? -1.f : y);
		return std::floor(y * m.steps + 0.5f) / m.steps;
	}
	void start707() {
		pos = -1;
		s[0] = 1.f;  // the first clock is now
		s[1] = 0.f;
		e[0] = 1.f;
	}
	void tick707() {
		const tr707::Word& m = tr707::kWord[kind - S7_BD];
		auto lift = [](float x, float most) { return x < 0.5f ? 2.f * x : std::pow(most, 2.f * x - 1.f); };  // 0 none, 1 in the middle
		const bool shut = kind == S7_OH || kind == S7_CR || kind == S7_RD;  // the pressure is the hand, the knob METAL
		const float a = shut ? sat01(p[2] - press) : p[2];
		const bool metal = shut || kind == S7_CH || kind == S7_TB;
		w[0] = m.clock * std::exp2((p[0] - 0.5f) * (kPitch[kind].semis > 0.f ? kPitch[kind].semis : 12.f) / 6.f + pitch) / sr;
		w[1] = p[1] < 0.5f && shut ? expo(0.08f, 12.5f, p[1]) : expo(0.2f, 5.f, p[1]);  // the long ones come down to the closed hat's
		w[2] = metal ? lift(a, 2.f) : 1.f;
		w[3] = metal ? (a < 0.5f ? 1.f : 2.f - 2.f * a) : kind == S7_CP || kind == S7_CB ? 1.f : lift(a, 3.f);
		w[4] = lift(a, 4.f);                                    // ROOM
		w[5] = kind == S7_BD || kind == S7_TM ? lift(p[4], 2.5f) : 1.f;  // SWEEP
		w[6] = m.hands[0] * expo(0.35f, 2.857143f, p[4]);  // SPREAD
		g[2] = kind == S7_CB ? lift(a, 3.f) : 1.f;                 // CLANG
		for (int i = 0; i < 3; i++)
			f[i].set(m.air[i].hz, m.air[i].q > 0.f ? m.air[i].q : 1.f, m.clock);
		static const float split[] = {500.f, 1500.f, 2500.f, 500.f, 1500.f, 1500.f, 7000.f, 7000.f, 7000.f, 3000.f, 7000.f};
		f[3].set(split[kind - S7_BD], 0.5f, sr);
		auto side = [](float x) { return x < 0.5f ? expo(1.5f, 1.f, 2.f * x) : expo(1.f, 0.12f, 2.f * x - 1.f); };
		g[0] = side(p[3]);
		g[1] = side(1.f - p[3]);
		k[0] = fall(m.vca * w[1] * (shut ? expo(1.f, 0.04f, press) : 1.f));
	}
	float run707() {
		const tr707::Word& m = tr707::kWord[kind - S7_BD];
		for (s[0] += w[0]; s[0] >= 1.f; s[0] -= 1.f) {
			pos++;
			s[1] = static_cast<float>(pos) < m.words * (w[1] > 1.f ? w[1] : 1.f) ? word707(m, pos) : 0.f;  // the counter has ended: the sound stops there
		}
		f[3].run(s[1] * e[0]);
		if (age * dt > m.hold * w[1] || press > 0.f)
			e[0] *= k[0];
		return (0.25f + 0.75f * vel) * (g[0] * f[3].lp + f[3].k * f[3].bp + g[1] * f[3].hp);
	}
#endif
