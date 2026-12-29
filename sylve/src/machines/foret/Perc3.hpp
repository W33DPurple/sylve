// FORÊT — the third PERCUSSION block (lot v2 moteurs, 2026-11-23), the sound.
// No include guard and no namespace: this file is read INSIDE perc::Voice
// (Perc.hpp), whose noise, phases and oscillator envelope (oEnv) it uses.
// The names and the tables are in Perc3Defs.hpp.
//
//   DFAM      the Moog DFAM (Drummer From Another Mother): two VCOs (VCO 1 a
//             square, VCO 2 a triangle VCO 2's interval away, frequency-
//             modulated by VCO 1: FM, the pressure), the noise, the Moog
//             ladder (CUTOFF, RESO) opened by its decay envelope, the pitch
//             envelope of the VCOs (PITCH EG), the VCA's decay (DECAY). Its
//             8-step sequencer: SEQ is the depth of its pitch row (0: none,
//             1: an octave either way, in semitones), PATTERN one of sixteen
//             rows of pitches and velocities; each hit plays the next step,
//             so a track of plain hits is a DFAM sequence.
//   MBASE 11  the Jomox MBase 11 analog kick: a sine swept from PITCH EG
//             octaves above in P.DECAY ms (short and hard), the PULSE (its
//             attack click: a square pulse of 0.4 ms, high-passed) and the
//             NOISE of the attack, the DRIVE (the pressure) that squares it:
//             the tribe / hardtek kick, dry and short (DECAY low).
//   SDS-V     the Simmons SDS-V's tick: its VCO (a triangle into a shaper)
//             bent down from BEND, its noise through a band-pass (NOISE, the
//             pressure), its CLICK: the electronic snare / tom "pew".
//   SYNCUSS   the Pearl Syncussion SY-1: a triangle swept up or down over the
//             hit (SWEEP: 0 down fast, 0.5 flat, 1 up), its LFO on the pitch
//             (RATE; MOD, the pressure, its depth), a little noise: the laser
//             toms of the disco and of the psy.
//   BLIP      the shortest tone: a sine .. square (TONE, the pressure), a jump
//             of pitch in its first 4 ms (JUMP, -1 .. +1 octave), 10 .. 250 ms.
//   ZAP       a laser chirp: from far above down to TUNE's note, its speed
//             (SPEED), an FM of 1.41 that roughens it (FM, the pressure).
// The velocity changes the timbre of each (the filter, the click, the start
// of the chirp). Figures marked (est.) are judgement: none of these machines'
// circuits is copied, their panels are (DFAM: Moog's manual; MBase 11:
// Jomox's; SDS-V, Syncussion: their panels).
// Nothing allocated, nothing locked: the voice's own phases and filters.

	// --- the state of the voices of this block -----------------------------------------
	float x3T = 0.f, x3Bright = 0.f, x3Click = 0.f;
	float x3PEnv = 0.f, x3PK = 0.f, x3PDepth = 0.f;  // the pitch envelope
	float x3FEnv = 0.f, x3FK = 0.f, x3FAmt = 0.f;    // the DFAM's filter envelope
	float x3Hz2 = 1.f, x3Seq = 0.f;                  // the DFAM's VCO 2 ratio, the step's semitones
	float x3Lad[4] = {}, x3G = 0.f, x3Fb = 0.f, x3Cut = 1000.f;
	float x3Hp = 0.f, x3Lp = 0.f, x3NAmt = 0.f, x3NK = 0.f, x3NEnv = 0.f;
	float x3DAt = -1.f, x3DNorm = 1.f;
	int x3Step = -1, x3Count = 0;
	lib::Svf x3f1, x3f2;

	static bool block3(int k) { return k >= DFAM && k <= ZAP; }

	/// The pitch row and the velocities of the DFAM's PATTERN `p` (0..15), step `s`.
	static float dfamPitch(int p, int s) {
		// Sixteen rows of eight: the first plain (the root), then walks, fifths,
		// octaves, a few "random" ones (est.: written for this voice, -1..1).
		static const int8_t rows[16][8] = {
			{0, 0, 0, 0, 0, 0, 0, 0},       {0, 0, 12, 0, 0, 7, 0, 12},   {0, 3, 7, 10, 12, 10, 7, 3},  {0, -12, 0, 12, 0, -12, 7, 0},
			{0, 7, 0, 5, 0, 3, 0, -2},      {12, 0, 7, 0, 10, 0, 5, 3},   {0, 0, -5, 0, 0, 7, -5, 2},   {0, 5, 12, 5, 0, -7, 0, 3},
			{0, 1, 0, -1, 0, 6, 0, -6},     {-12, -5, 0, 7, 12, 7, 0, -5}, {0, 12, 0, 12, 0, 12, 3, 15}, {0, 2, 3, 5, 7, 8, 10, 12},
			{0, -2, 5, -7, 10, -12, 3, 7},  {7, 0, 0, 7, 0, 7, 0, 0},     {0, 11, 4, 9, 2, 7, 0, 5},    {0, 0, 0, 12, 0, 0, -12, 7}};
		return static_cast<float>(rows[p & 15][s & 7]) / 12.f;
	}
	static float dfamVel(int p, int s) {
		static const float accents[4][8] = {{1.f, 0.6f, 0.8f, 0.6f, 1.f, 0.6f, 0.8f, 0.6f},
		                                    {1.f, 0.7f, 0.7f, 1.f, 0.7f, 0.7f, 1.f, 0.7f},
		                                    {1.f, 1.f, 0.5f, 0.8f, 1.f, 0.5f, 0.8f, 0.5f},
		                                    {0.8f, 0.6f, 1.f, 0.6f, 0.8f, 0.6f, 1.f, 0.9f}};
		return accents[p & 3][s & 7];
	}

	/// The setup of a voice of this block: an oscillator voice, always.
	bool setup3(const lib::Controls& c, float sr, float t12) {
		float c2 = clamp01(c.c2);
		auto free12 = [&](float hz) { return hz * t12; };
		x3T = 0.f;
		x3Count = 0;
		x3Bright = vel;
		x3Click = 0.f;
		x3NEnv = 0.f;
		x3Hp = x3Lp = 0.f;
		for (float& l : x3Lad)
			l = 0.f;
		ph[0] = ph[1] = ph[2] = 0.f;
		switch (kind) {
			case DFAM: {
				// The sequencer: each hit the next step (the voice keeps it between hits).
				x3Step = (x3Step + 1) & 7;
				int pat = static_cast<int>(clamp01(c.x[5]) * 15.99f);
				float depth = clamp01(c.x[4]);
				x3Seq = depth > 0.f ? std::round(12.f * depth * dfamPitch(pat, x3Step)) / 12.f : 0.f;  // octaves, whole semitones
				float stepVel = depth > 0.f ? dfamVel(pat, x3Step) : 1.f;
				baseHz = free12(110.f) * std::exp2(x3Seq);
				x3Hz2 = std::exp2(std::round((clamp01(c.x[0]) - 0.5f) * 48.f) / 12.f);  // VCO 2: +-2 octaves, in semitones
				oEnv = (0.25f + 0.75f * vel) * (0.55f + 0.45f * stepVel);
				oK = std::exp(-1.f / (lib::expo(0.03f, 1.2f, c.decay) * sr));
				x3PDepth = 3.f * clamp01(c.x[3]);  // octaves
				x3PEnv = 1.f;
				x3PK = std::exp(-1.f / (lib::expo(0.006f, 0.12f, c.decay) * sr));
				x3FEnv = 1.f;
				x3FK = std::exp(-1.f / (lib::expo(0.02f, 0.9f, c.decay) * sr));
				x3FAmt = 4.5f * (0.35f + 0.65f * vel) * stepVel;  // octaves
				x3Cut = lib::expo(40.f, 9000.f, c2);
				x3Fb = 3.9f * clamp01(c.x[2]);
				x3NAmt = clamp01(c.x[1]);
				break;
			}
			case MBASE: {
				baseHz = free12(50.f);
				oEnv = 0.25f + 0.75f * vel;
				oK = std::exp(-1.f / (lib::expo(0.03f, 1.f, c.decay) * sr));
				x3PDepth = 1.f + 5.f * c2;  // octaves above the note at the strike
				x3PEnv = 1.f;
				x3PK = std::exp(-1.f / (lib::expo(0.002f, 0.06f, clamp01(c.x[0])) * sr));
				x3Click = clamp01(c.x[1]) * (0.4f + 0.6f * vel);  // PULSE
				x3NAmt = clamp01(c.x[2]) * (0.3f + 0.7f * vel);   // NOISE
				x3NEnv = 1.f;
				x3NK = std::exp(-1.f / (0.004f * sr));
				x3G = svfG(3500.f, sr);
				break;
			}
			case SDSV: {
				ph[0] = 0.25f;  // (28/12) from the triangle's zero: its top was a click of its own that hid CLICK
				baseHz = free12(180.f);
				oEnv = 0.25f + 0.75f * vel;
				oK = std::exp(-1.f / (lib::expo(0.04f, 0.9f, c.decay) * sr));
				x3PDepth = 2.f * c2;  // BEND: octaves above at the strike
				x3PEnv = 1.f;
				x3PK = std::exp(-1.f / (0.035f * sr));
				x3NEnv = 1.f;
				x3NK = std::exp(-1.f / (lib::expo(0.03f, 0.5f, c.decay) * sr));
				x3Click = clamp01(c.x[0]) * (0.3f + 0.7f * vel);
				x3G = svfG(1300.f + 2600.f * vel, sr);  // the noise's band, brighter when hit hard
				break;
			}
			case SYNCUSS: {
				baseHz = free12(220.f);
				oEnv = 0.25f + 0.75f * vel;
				float len = lib::expo(0.05f, 1.5f, c.decay);
				oK = std::exp(-1.f / (len * sr));
				x3PDepth = (c2 - 0.5f) * 6.f / len;  // SWEEP: octaves a second, +-3 octaves over the hit
				x3Hz2 = lib::expo(2.f, 40.f, clamp01(c.x[0]));  // RATE, Hz
				x3NAmt = 0.3f * vel;  // the noise of the attack only (20 ms)
				x3NEnv = 1.f;
				x3NK = std::exp(-1.f / (0.02f * sr));
				x3G = svfG(1500.f + 4500.f * vel, sr);
				break;
			}
			case BLIP: {
				baseHz = free12(1200.f);
				oEnv = 0.3f + 0.7f * vel;
				oK = std::exp(-1.f / (lib::expo(0.01f, 0.25f, c.decay) * sr));
				x3PDepth = 2.f * (c2 - 0.5f);  // JUMP, octaves for the first 4 ms
				break;
			}
			case ZAP: {
				baseHz = free12(140.f);
				oEnv = 0.3f + 0.7f * vel;
				oK = std::exp(-1.f / (lib::expo(0.02f, 0.4f, c.decay) * sr));
				x3PDepth = std::log2(lib::expo(1500.f, 9000.f, vel) / baseHz);  // the start, octaves above (the velocity: higher)
				x3PEnv = 1.f;
				x3PK = std::exp(-1.f / (lib::expo(0.04f, 0.003f, c2) * sr));
				break;
			}
			default: return false;
		}
		x3f1.clear();
		x3f2.clear();
		return true;
	}

	/// A square of phase `p` (0..1, step `dt`), its steps corrected (polyBLEP).
	static float blepSquare(float p, float dt) {
		auto blep = [](float t, float d) {
			if (t < d) {
				t /= d;
				return t + t - t * t - 1.f;
			}
			if (t > 1.f - d) {
				t = (t - 1.f) / d;
				return t * t + t + t + 1.f;
			}
			return 0.f;
		};
		float q = p < 0.5f ? 1.f : -1.f;
		q += blep(p, dt);
		float p2 = p + 0.5f;
		if (p2 >= 1.f)
			p2 -= 1.f;
		q -= blep(p2, dt);
		return q;
	}
	static float tri01(float p) { return 4.f * std::fabs(p - 0.5f) - 1.f; }

	/// One sample of a voice of this block.
	float osc3(const lib::Controls& c, float sr) {
		float pitchR = std::exp2(c.pitch);
		float c1 = clamp01(c.c1);
		float t = x3T;
		x3T += 1.f / sr;
		float y = 0.f;
		switch (kind) {
			case DFAM: {
				float hz1 = baseHz * pitchR * std::exp2(x3PDepth * x3PEnv);
				x3PEnv *= x3PK;
				float dt1 = std::min(hz1 / sr, 0.45f);
				ph[0] += dt1;
				if (ph[0] >= 1.f)
					ph[0] -= 1.f;
				float sq = blepSquare(ph[0], dt1);
				// VCO 2: VCO 2's interval away, frequency-modulated by VCO 1 (its triangle).
				float dt2 = std::min(dt1 * x3Hz2 * (1.f + 2.5f * c1 * tri01(ph[0])), 0.45f);
				ph[1] += std::max(dt2, 0.f);
				if (ph[1] >= 1.f)
					ph[1] -= 1.f;
				float x = 0.5f * sq + 0.6f * tri01(ph[1]) + x3NAmt * noise.next();
				// The ladder: its cutoff moved every 16 samples.
				if (--x3Count <= 0) {
					x3Count = 16;
					float fc = std::min(x3Cut * std::exp2(x3FAmt * x3FEnv), 0.42f * sr);
					x3G = 1.f - std::exp(-2.f * lib::kPi * fc / sr);
				}
				x3FEnv *= x3FK;
				float u = lib::fastTanh(x - x3Fb * x3Lad[3]);
				x3Lad[0] += x3G * (u - x3Lad[0]);
				x3Lad[1] += x3G * (x3Lad[0] - x3Lad[1]);
				x3Lad[2] += x3G * (x3Lad[1] - x3Lad[2]);
				x3Lad[3] += x3G * (x3Lad[2] - x3Lad[3]);
				float a = std::min(1.f, t / 0.0006f);
				y = oEnv * a * (1.f + 0.4f * x3Fb) * x3Lad[3];
				break;
			}
			case MBASE: {
				float hz = baseHz * pitchR * std::exp2(x3PDepth * x3PEnv);
				x3PEnv *= x3PK;
				ph[0] += std::min(hz / sr, 0.45f);
				if (ph[0] >= 1.f)
					ph[0] -= 1.f;
				float s = lib::fastSin(ph[0]);
				// The PULSE: 0.4 ms of a square pulse, high-passed (the click).
				float pulse = t < 0.0004f ? 1.f : 0.f;
				x3Lp += 0.2f * (pulse - x3Lp);
				s += 1.5f * x3Click * (pulse - x3Lp);
				if (x3NEnv > 1e-4f) {
					x3f1.step(noise.next(), x3G, 0.9f);
					s += x3NAmt * x3NEnv * x3f1.band;
					x3NEnv *= x3NK;
				}
				float d = 1.f + 9.f * c1 * (0.6f + 0.4f * x3Bright);
				if (d != x3DAt) {
					x3DAt = d;
					x3DNorm = 1.f / lib::fastTanh(d);
				}
				y = oEnv * lib::fastTanh(d * s) * x3DNorm + 0.8f * x3Click * (pulse - x3Lp);  // (28/12) beside the drive too: it flattened the PULSE
				break;
			}
			case SDSV: {
				float hz = baseHz * pitchR * std::exp2(x3PDepth * x3PEnv);
				x3PEnv *= x3PK;
				ph[0] += std::min(hz / sr, 0.45f);
				if (ph[0] >= 1.f)
					ph[0] -= 1.f;
				float tone = lib::fastTanh(1.6f * tri01(ph[0])) * 1.08f;  // the triangle through the shaper (est.)
				x3f1.step(noise.next(), x3G, 0.7f);
				float nz = x3f1.band * x3NEnv;
				x3NEnv *= x3NK;
				float pulse = t < 0.0005f ? 1.f : 0.f;
				x3Lp += 0.25f * (pulse - x3Lp);
				float mix = clamp01(c1);
				y = oEnv * ((1.f - 0.7f * mix) * tone + 1.3f * mix * nz) + 1.6f * x3Click * (pulse - x3Lp);
				break;
			}
			case SYNCUSS: {
				ph[2] += x3Hz2 / sr;
				if (ph[2] >= 1.f)
					ph[2] -= 1.f;
				float lfo = lib::fastSin(ph[2]);
				float oct = clamp01(std::fabs(x3PDepth) * t / 3.f) * 3.f * (x3PDepth < 0.f ? -1.f : 1.f) + c1 * lfo;
				float hz = baseHz * pitchR * std::exp2(oct);
				ph[0] += std::min(hz / sr, 0.45f);
				if (ph[0] >= 1.f)
					ph[0] -= 1.f;
				float x = tri01(ph[0]) + x3NAmt * x3NEnv * noise.next();
				x3NEnv *= x3NK;
				x3f1.step(x, x3G, 1.f);
				y = oEnv * (0.7f * x3f1.low + 0.4f * x3Bright * x);  // harder: the triangle's edges through
				break;
			}
			case BLIP: {
				float hz = baseHz * pitchR * (t < 0.004f ? std::exp2(x3PDepth) : 1.f);
				float dt = std::min(hz / sr, 0.45f);
				ph[0] += dt;
				if (ph[0] >= 1.f)
					ph[0] -= 1.f;
				float sq = blepSquare(ph[0], dt);
				float tone = c1 + (1.f - c1) * 0.35f * x3Bright;  // harder: squarer
				float a = std::min(1.f, t / 0.0004f);
				y = oEnv * a * ((1.f - tone) * lib::fastSin(ph[0]) + 0.7f * tone * sq);
				break;
			}
			case ZAP: {
				float hz = baseHz * pitchR * std::exp2(x3PDepth * x3PEnv);
				x3PEnv *= x3PK;
				float dt = std::min(hz / sr, 0.45f);
				ph[1] += std::min(dt * 1.41f, 0.45f);
				if (ph[1] >= 1.f)
					ph[1] -= 1.f;
				ph[0] += dt * (1.f + 3.f * c1 * lib::fastSin(ph[1]));
				ph[0] -= std::floor(ph[0]);
				y = oEnv * lib::fastSin(ph[0]);
				break;
			}
			default: return 0.f;
		}
		oEnv *= oK;
		if (oEnv < 1e-4f)  // -80 dB: the voice rests
			oEnv = 0.f;
		return y;
	}
