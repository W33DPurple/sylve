// FORÊT — the Jomox XBase 09 / AirBase 99 (lot 2512). Read INSIDE boites::Voice (Boites.hpp).
// Source [XB]: Jomox's XBase 09 operating manual, 4.2.1. Bass drum: TUNE "the pitch envelope amount" (SWEEP here),
// PITCH "from 25 Hz" (TUNE here), DECAY "a maximum of 2.5 seconds", HARMONICS "the original sine wave is
// gradually distorted by a diode limiter", PULSE "a square wave impulse", NOISE "a noisy clap-like sound",
// ATTACK how much of the two, EQ "a gently sloping filter". Snare: TUNE of the two oscillators over a wide range,
// XSNAPP, DECAY of the noise, DETUNE, NOISE TUNE (at 0 the noise is off: a rim, a cowbell, a tom). Hats:
// six-bit samples (CRUSH goes under; hat, crash, rim, clap) or noise, TUNE their speed, a decaying VCA; all but the ride play
// BACKWARDS. [SOS] Sound On Sound's reviews: the AirBase has the same circuits.
// The metals are formulas read as samples (none of Jomox's or Roland's). (est.): the times, the sweep's
// law, the diode's corner, the formulas and their 28 kHz.
// FORÊT's MBASE 11 is the later kick of the same maker: it has neither HARMONICS, nor ATTACK, nor EQ.
#define BOITE_XBASE(X) \
	X(XB_BD, "XB KICK", V_KICK, 48.9994f, 24.f, 1.f, ("TUNE", "DECAY", "HARMONIC", "SWEEP", "ATTACK", "PULSE", "NOISE", "EQ", "", ""), \
	  (0.5f, 0.5f, 0.35f, 0.5f, 0.6f, 0.6f, 0.35f, 0.75f, 0.5f, 0.5f), "XBASE 09 KICK (Jomox; press = HARMONICS)") \
	X(XB_SD, "XB SNARE", V_SNARE, 185.f, 36.f, 1.f, ("TUNE", "DECAY", "SNAP", "DETUNE", "NOI TUNE", "RATTLE", "", "", "", ""), \
	  (0.5f, 0.45f, 0.55f, 0.5f, 0.6f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "XBASE 09 SNARE (Jomox; press = SNAP)") \
	X(XB_HH, "XB HAT", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "SOURCE", "CRUSH", "HPF", "", "", "", "", ""), \
	  (0.5f, 0.4f, 0.15f, 0.1f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "XBASE 09 HAT (Jomox: hat, crash, noise; press = SOURCE)") \
	X(XB_RV, "XB REV", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "LENGTH", "SOURCE", "CRUSH", "HPF", "CURVE", "", "", "", ""), \
	  (0.5f, 0.5f, 0.4f, 0.15f, 0.25f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f), "XBASE 09 REVERSE (Jomox, the sample backwards; press = SOURCE)")
#ifdef BOITES_CORPS
	static constexpr float kXbRate = 28000.f;
	/// Sample `n` of the metals: SOURCE 0 the hat, 1/2 the crash, 1 the noise. In `bits`.
	float xbAt(int n, float levels) const {
		static const float hat[6] = {3251.f, 4177.f, 5413.f, 6329.f, 7451.f, 9067.f}, crash[6] = {877.f, 1789.f, 2683.f, 3947.f, 5501.f, 7717.f};
		float t = static_cast<float>(n) / kXbRate, src = 2.f * p[2], noise = hashNoise(n), a = 0.f, b = 0.f;
		if (src < 1.f)
			for (float r : hat)
				a += sine(r * t + 0.45f * sine(0.331f * r * t));
		if (src > 0.f && src < 2.f)
			for (float r : crash)
				b += sine(r * t + 0.7f * sine(0.271f * r * t));
		a = 0.24f * a + 0.35f * noise;
		b = 0.22f * b + 0.4f * noise;
		float y = src < 1.f ? mix(a, b, src) : mix(b, 0.75f * noise, src - 1.f);
		return std::floor(y * levels + 0.5f) / levels;
	}
	void startXBase() {
		e[0] = e[1] = e[2] = 1.f;
		pos = 0;
		s[0] = 1.f;
		s[1] = 0.f;
		next = -1;  // the metals: the word read last
		if (kind == XB_RV)
			e[0] = e[1] = 0.f, e[2] = 1.f;
	}
	void tickXBase() {
		if (kind == XB_BD) {
			k[0] = fall(expo(0.1f, 3.8f, p[1]));  // heard for 2.5 s at the end of the knob
			k[1] = fall(0.13f);
			k[2] = fall(0.05f);
			w[0] = 1.f + 14.f * p[2] * p[2];
			w[1] = 4.f * p[3] * std::sqrt(p[3]);
			f[0].set(3200.f, 0.7f, sr);
			f[1].set(expo(160.f, 12000.f, p[7]), 0.6f, sr);
		}
		else if (kind == XB_SD) {
			k[0] = fall(0.2f);
			k[1] = fall(0.06f);
			k[2] = fall(expo(0.05f, 2.2f, p[1]));
			w[0] = expo(1.12f, 2.8f, p[3]);
			f[0].set(expo(500.f, 11000.f, p[4]), 1.1f, sr);
			f[1].set(500.f, 0.7f, sr);
			w[1] = p[4] < 0.02f ? 0.f : 1.7f * p[2];
		}
		else {
			w[0] = expo(0.35f, 2.2f, p[0]) * std::exp2(pitch) * kXbRate / sr * 1.14f;
			w[1] = std::exp2(5.f - 4.6f * p[3]);   // CRUSH: from the six bits of the machine to one and a half,
			w[4] = 1.f + std::floor(5.f * p[3] + 0.5f);  // and a word in so many
			k[0] = fall(expo(0.03f, 1.6f, p[1]));
			f[0].set(expo(200.f, 9000.f, p[4]), 0.8f, sr);
			w[2] = 1.f / (expo(0.08f, 3.f, p[1]) * sr);
			w[3] = expo(1.f, 6.f, p[5]);
		}
	}
	float runXBase() {
		float amp = 0.25f + 0.75f * vel, y;
		if (kind == XB_BD) {
			turn(0, hz * fexp2(w[1] * e[1]));
			float d = w[0];
			// The diodes: straight under their corner, flat over it, one side a little earlier.
			float o = d * sine(ph[0]);
			o = o > 0.f ? o / (1.f + 0.92f * o * (d - 1.f) / d) : o / (1.f - 1.05f * o * (d - 1.f) / d);
			y = o * (1.f + 0.05f * d) * e[0];
			float t = age * dt;
			float clap = t < 0.004f ? 1.f - 250.f * t : t < 0.008f ? 0.f : t < 0.013f ? 1.f - 200.f * (t - 0.008f) : 0.f;
			f[0].run(p[4] * (3.2f * p[5] * (t < 0.0011f ? 1.f : 0.f) + 2.f * p[6] * white() * (0.8f * clap + 0.35f * e[2])));
			y += 1.3f * vel * (f[0].lp + 0.5f * f[0].bp);
			f[1].run(y);
			y = f[1].lp;
		}
		else if (kind == XB_SD) {
			float up = fexp2(0.55f * e[1]);
			turn(0, hz * up);
			turn(1, hz * w[0] * up);
			y = e[0] * (0.55f * tri(ph[0]) + 0.45f * tri(ph[1]));
			f[0].run(white() * w[1]);
			float n = 0.75f * f[0].lp + 0.35f * f[0].bp;
			// RATTLE: the wires held by the drum (est.).
			n *= mix(1.f, 0.35f + 1.3f * std::fabs(sine(0.5f * ph[0])), p[5]) * (1.f + 0.4f * p[5]);
			f[1].run(n * e[2]);
			y = 0.8f * y + 0.8f * f[1].hp;
		}
		else {
			s[0] += w[0];
			if (s[0] >= 1.f) {
				int jump = static_cast<int>(s[0]);
				s[0] -= static_cast<float>(jump);
				pos += jump;
				// Backwards the sample is read from its end; its numbers only have to run down.
				const int word = pos - pos % static_cast<int>(w[4]);
				const int at = kind == XB_RV ? 400000 - (word % 400000) : word;
				if (at != next || p[2] != w[5] || w[1] != w[6]) {  // (relecture) CRUSH: the same word w[4] times
					next = at;
					w[5] = p[2];
					w[6] = w[1];
					s[1] = xbAt(at, w[1]);
				}
			}
			f[0].run(s[1]);
			y = 0.9f * f[0].hp;
			if (kind == XB_RV) {
				s[2] = age == 0 ? 0.f : s[2] + w[2];
				if (s[2] < 1.f)
					y *= fexp2(w[3] * 1.4f * (s[2] - 1.f)) * (s[2] < 0.02f ? 50.f * s[2] : 1.f);
				else {
					y *= e[2];
					e[2] *= fall(0.006f);
				}
				return amp * y;
			}
			y *= e[0];
			e[1] = e[2] = 0.f;
		}
		for (int i = 0; i < 3; i++)
			e[i] *= k[i];
		return amp * y;
	}
#endif
