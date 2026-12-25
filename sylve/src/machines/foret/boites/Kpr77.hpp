// FORÊT — the Korg KPR-77 (1982). Read INSIDE boites::Voice (Boites.hpp).
// Source [KPR]: Korg's service manual, boards KLM-415 and KLM-416 (values as printed or corrected
// by hand on the scan; some are hard to read). Worked out from them:
//   BD    a bridged T, two 0.1 uF, 1.5 k and 330 k: 71.5 Hz, Q 7.4 (it falls 60 dB in 0.23 s)
//   SD    a bridged T, two 33 nF, 560 and 1 M: 204 Hz, Q 21 (0.23 s), and white noise
//   TOMS  a bridged T, two 68 nF (low) or 56 nF (high), 3.9 M and a trimmer (100 .. 600 ohms: 48 to
//         118 Hz, 58 to 144 Hz), with pink noise; two diodes in the loop bend the start
//   HAT, CY  the "RING": two comparator oscillators, about 3.25 and 6.6 kHz, multiplied (an XOR), and
//         five slow squares; then two band passes, 3.45 and 7.8 kHz, Q about 6, a swing VCA each, high
//         passes of 3.2 and 4.7 kHz on the hat
//   CLAP  white noise in a bridged T near 1740 Hz
// (est.): where the tom trimmers sit (85 and 118 Hz), the pitch of the slow squares (the
// scan does not settle their capacitors), the clap's rhythm, the cymbal's balance.
#define BOITE_KPR(X) \
	X(KPR_BD, "KPR BD", V_KICK, 71.5f, 12.f, 1.f, ("TUNE", "DECAY", "DRIVE", "HIT", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.2f, 0.5f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "KPR-77 BASS DRUM (Korg; press = DRIVE)") \
	X(KPR_SD, "KPR SD", V_SNARE, 204.f, 12.f, 1.f, ("TUNE", "DECAY", "NOISE", "BODY", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.6f, 0.55f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "KPR-77 SNARE (Korg; press = NOISE)") \
	X(KPR_TL, "KPR TOML", V_TOM, 85.f, 12.f, 1.f, ("TUNE", "DECAY", "NOISE", "BEND", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.35f, 0.3f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "KPR-77 TOM LOW (Korg)") \
	X(KPR_TH, "KPR TOMH", V_TOM, 118.f, 12.f, 1.f, ("TUNE", "DECAY", "NOISE", "BEND", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.35f, 0.3f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "KPR-77 TOM HIGH (Korg)") \
	X(KPR_CH, "KPR CH", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "RING", "TONE", "SWING", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.6f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "KPR-77 CLOSED HAT (Korg; press = RING)") \
	X(KPR_OH, "KPR OH", V_OH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "RING", "TONE", "SWING", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.6f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "KPR-77 OPEN HAT (Korg; press = RING)") \
	X(KPR_CY, "KPR CY", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "RING", "TONE", "SWING", "TING", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "KPR-77 CYMBAL (Korg; press = RING)") \
	X(KPR_CP, "KPR CLAP", V_CLAP, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "ROOM", "SPREAD", "RESO", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.4f, 0.5f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "KPR-77 HAND CLAP (Korg; press = ROOM)")
#ifdef BOITES_CORPS
	static bool kprDrum(int q) { return q >= KPR_BD && q <= KPR_TH; }
	void startKpr() {
		e[0] = 1.f;
		e[1] = kprDrum(kind) ? 1.f : 0.f;
		e[2] = kind == KPR_CY ? 1.f : 0.f;
		tank[0].clear();
		tank[0].re = 1.f;
		if (kind == KPR_CP) {
			hits = 4;
			next = 0;
			e[0] = 0.f;
		}
	}
	void tickKpr() {
		float d = expo(0.25f, 4.f, p[1]);
		if (kprDrum(kind)) {
			bool tom = kind == KPR_TL || kind == KPR_TH;
			float up = 1.f;
			if (tom) {
				// The diodes: while the tone is loud the loop is stiffer, the pitch higher.
				float a = tank[0].power();
				up += 0.8f * p[3] * vel * a / (0.2f + a);
			}
			tank[0].set(hz * up, (tom ? 0.4f : 0.23f) * d, sr);
			k[1] = fall((tom ? 0.25f : 0.17f) * d);
			f[0].set(expo(kind == KPR_SD ? 1500.f : 400.f, 14000.f, p[4]), 0.7f, sr);
			f[1].set(tom ? 350.f : 900.f, 0.7f, sr);
			return;
		}
		float t = tuneBy(12.f);
		if (kind == KPR_CP) {
			f[0].set(1743.f * t, expo(1.f, 15.f, p[4]), sr);
			w[5] = std::sqrt(f[0].k);
			k[0] = fall(0.022f);
			k[1] = fall(0.22f * d);
			return;
		}
		s[3] = expo(1.f, 14.f, p[4]);
		static const float r[7] = {3250.f, 6560.f, 149.f, 171.f, 138.f, 210.f, 254.f};
		for (int i = 0; i < 6; i++)
			w[i] = r[i] * t / sr;
		w[6] = r[6] * t / sr;
		f[0].set(3454.f * t, 6.05f, sr);
		f[1].set(7815.f * t, 5.5f, sr);
		f[2].set(kind == KPR_CY ? 2500.f : 4719.f, 1.f, sr);
		k[0] = fall((kind == KPR_CH ? 0.075f : kind == KPR_OH ? 0.6f : 1.3f) * d);
		k[2] = fall(0.05f);
	}
	float runKpr() {
		float amp = 0.25f + 0.75f * vel, y = 0.f;
		if (kprDrum(kind)) {
			y = tank[0].run(0.f);
			float n = white();
			if (kind == KPR_BD) {
				y += 0.55f * p[3] * vel * peak(0.0015f);
				float g = 1.f + 6.f * p[2] * p[2];
				y = tanhF(g * y) * (1.f + 0.3f / g);
			}
			else if (kind == KPR_SD) {
				f[1].run(n * e[1]);
				y = 1.4f * p[3] * y + 1.1f * p[2] * f[1].hp;
			}
			else {
				s[0] += 0.05f * (n - s[0]);
				f[1].run((0.35f * n + 3.f * s[0]) * e[1]);
				y += 0.8f * p[2] * f[1].hp;
			}
			e[1] *= k[1];
			e[0] = tank[0].power() > 1e-8f || (kind != KPR_BD && e[1] > 1e-4f) ? 1.f : 0.f;
			f[0].run(y);
			return amp * f[0].lp;
		}
		if (kind == KPR_CP) {
			if (hits > 0 && --next <= 0) {
				hits--;
				next = static_cast<int>(mix(0.005f, 0.02f, p[3]) * sr);
				e[0] = 1.f;
				e[1] = hits ? 0.f : 1.f;
			}
			f[0].run(white() * (e[0] + 0.9f * p[2] * e[1]));
			e[0] *= k[0];
			e[1] *= k[1];
			return amp * 2.2f * f[0].bp * w[5];
		}
		// Seven squares: the two fast ones multiplied (the XOR), the slow ones added.
		for (int i = 0; i < 6; i++) {
			ph[i] += w[i];
			ph[i] -= ph[i] >= 1.f ? 1.f : 0.f;
		}
		s[4] += w[6];
		s[4] -= s[4] >= 1.f ? 1.f : 0.f;
		float ring = square(ph[0], w[0]) * square(ph[1], w[1]);
		float slow = square(s[4], w[6]);
		for (int i = 2; i < 6; i++)
			slow += square(ph[i], w[i]);
		float x = 1.1f * p[2] * ring + (1.f - 0.7f * p[2]) * 1.1f * slow;
		f[0].run(x);
		f[1].run(x);
		float env = e[0];
		if (kind == KPR_CY)
			env = 0.7f * e[0] + 1.1f * p[5] * e[2];
		y = swing(0.9f * f[0].bp, env, s[3]) * (1.f - p[3]) + swing(0.9f * f[1].bp, env, s[3]) * p[3];
		f[2].run(y);
		e[0] *= k[0];
		e[2] *= k[2];
		return amp * 1.4f * f[2].hp;
	}
#endif
