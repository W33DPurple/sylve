// FORÊT — the synthesis parts of the Korg Electribe ER-1 (1999). Read INSIDE
// boites::Voice (Boites.hpp).
// Sources [ER1]: Korg's ER-1 owner's manual (PITCH 20 Hz .. 12 kHz; MOD SPEED 0.1 .. 5000 Hz;
// six MOD TYPES: saw down, square, triangle, sample & hold, noise "cyclically added to the pitch ...
// effective for snares", envelope; MOD DEPTH both ways; LOW BOOST "at its maximum works as a
// distortion"; RING MOD between two parts) and Sound On Sound's review (sine or triangle).
// (est.): how many octaves MOD DEPTH moves (4), the law of DECAY (15 ms .. 4 s), the shelf of
// LOW BOOST (90 Hz). Its four samples (hats, crash, clap) are not here: they are Korg's recordings.
// The six voices are ONE engine at six settings: every one reaches the five others.
#define BOITE_ER1_L ("TUNE", "DECAY", "DEPTH", "SPEED", "TYPE", "WAVE", "LOW BST", "RING", "", "")
#define BOITE_ER1(X) \
	X(ER_KICK, "ER KICK", V_KICK, 50.f, 24.f, 1.f, BOITE_ER1_L, \
	  (0.5f, 0.55f, 0.78f, 0.62f, 1.f, 0.f, 0.35f, 0.f, 0.5f, 0.5f), "ER-1 KICK (Korg: an envelope on the pitch; press = DEPTH)") \
	X(ER_SNR, "ER SNR", V_SNARE, 220.f, 24.f, 1.f, BOITE_ER1_L, \
	  (0.5f, 0.42f, 0.8f, 0.85f, 0.8f, 0.f, 0.2f, 0.f, 0.5f, 0.5f), "ER-1 SNARE (Korg: noise on the pitch)") \
	X(ER_TOM, "ER TOM", V_TOM, 130.f, 24.f, 1.f, BOITE_ER1_L, \
	  (0.5f, 0.52f, 0.68f, 0.52f, 1.f, 1.f, 0.2f, 0.f, 0.5f, 0.5f), "ER-1 TOM (Korg)") \
	X(ER_BLIP, "ER BLIP", V_FX, 660.f, 30.f, 1.f, BOITE_ER1_L, \
	  (0.5f, 0.45f, 0.72f, 0.48f, 0.6f, 0.f, 0.f, 0.f, 0.5f, 0.5f), "ER-1 BLIP (Korg: sample & hold on the pitch)") \
	X(ER_ZAP, "ER ZAP", V_FX, 440.f, 30.f, 1.f, BOITE_ER1_L, \
	  (0.5f, 0.45f, 0.85f, 0.46f, 0.f, 1.f, 0.1f, 0.f, 0.5f, 0.5f), "ER-1 ZAP (Korg: a saw falling on the pitch)") \
	X(ER_RING, "ER RING", V_METAL, 520.f, 30.f, 1.f, BOITE_ER1_L, \
	  (0.5f, 0.48f, 0.5f, 0.6f, 1.f, 1.f, 0.f, 0.62f, 0.5f, 0.5f), "ER-1 RING (Korg: two parts in the ring modulator)")
#ifdef BOITES_CORPS
	void startEr1() {
		e[0] = e[1] = 1.f;
		ph[0] = ph[1] = ph[2] = 0.f;
		s[0] = rnd.next();
	}
	void tickEr1() {
		k[0] = fall(expo(0.015f, 4.f, p[1]));
		w[0] = 0.1f * std::pow(50000.f, p[3]);  // 0.1 .. 5000 Hz
		k[1] = std::exp(-w[0] / sr);  // the envelope type: SPEED is how fast it falls
		// RING: the other part's pitch, a quarter to four times this one's; 0 = no ring.
		w[1] = p[7] < 0.02f ? 0.f : expo(0.25f, 4.f, p[7]);
		f[0].set(90.f, 0.7f, sr);
	}
	float runEr1() {
		int type = stepAt(6, p[4]);
		float m = 0.f;
		ph[2] += w[0] * dt;
		if (ph[2] >= 1.f) {
			ph[2] -= std::floor(ph[2]);
			s[0] = rnd.next();
		}
		switch (type) {
			case 0: m = 1.f - 2.f * ph[2]; break;
			case 1: m = ph[2] < 0.5f ? 1.f : -1.f; break;
			case 2: m = tri(ph[2] + 0.25f); break;
			case 3: m = s[0]; break;
			case 4: m = rnd.next() * (1.f - ph[2]); break;  // a noise added at each turn
			default: m = e[1];
		}
		e[1] *= k[1];
		float d = 2.f * p[2] - 1.f;
		float fr = hz * fexp2(4.f * d * std::fabs(d) * m);
		fr = fr > 12000.f ? 12000.f : fr;  // the machine's highest pitch
		turn(0, fr);
		float y = mix(sine(ph[0]), tri(ph[0]), p[5] >= 0.5f ? 1.f : 0.f);
		if (w[1] > 0.f) {
			float o = hz * w[1];
			turn(1, o > 12000.f ? 12000.f : o);
			y *= 1.25f * (p[5] >= 0.5f ? tri(ph[1] + 0.25f) : sine(ph[1] + 0.25f));
		}
		y *= e[0];
		e[0] *= k[0];
		f[0].run(y);
		float b = p[6];
		y += 5.f * b * f[0].lp;
		float g = 1.f + 2.f * b * b;
		if (b > 0.f)
			y = mix(y, 1.25f * tanhF(g * y), sat01(3.f * b));
		return (0.25f + 0.75f * vel) * y;
	}
#endif
