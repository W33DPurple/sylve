// FORÊT — the Boss DR-110 Dr. Rhythm Graphic (1983). Read INSIDE boites::Voice (Boites.hpp).
// Sources [DR110]: the machine's circuit diagram, and Electric Druid's analysis of it: the noise is an
// 18-stage register (taps 13 and 18) clocked at 80 kHz; the metal is four squares at 305, 444, 794
// and 1136 Hz with that noise, through two band passes, 3.45 and 7.12 kHz, Q 6; each sound is
// cut by a one-transistor "swing" VCA (the envelope chopped by the sound); open hat 700 ms, closed
// 80 ms; the cymbal: a ting of 60 ms and a body of 900 ms on the high band, 1.4 s on the low one; the clap:
// a bridged T at 910 Hz, three hits, a last of 140 ms, a tail of 700 ms; the snare's noise 100 ms.
// The two drums are phase-shift oscillators that die. Their pitch is printed nowhere: worked out from
// the diagram's parts (BD four 33 nF and 68 k; SD three 6.8 nF and 33 k) with the transistor's gain
// between 100 and 400: 67 .. 80 Hz and 287 .. 336 Hz; 72 and 305 Hz here.
// (est.): the drums' decays, the 10 ms between the claps, the level of the accent.
#define BOITE_DR110(X) \
	X(DR_BD, "110 BD", V_KICK, 72.f, 12.f, 1.f, ("TUNE", "DECAY", "ACCENT", "WHACK", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.2f, 0.45f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "DR-110 BASS DRUM (Boss; press = ACCENT, its distortion)") \
	X(DR_SD, "110 SD", V_SNARE, 305.f, 12.f, 1.f, ("TUNE", "DECAY", "SNAP", "BODY", "TONE", "ACCENT", "", "", "", ""), \
	  (0.5f, 0.5f, 0.6f, 0.5f, 0.6f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f), "DR-110 SNARE (Boss; press = SNAP)") \
	X(DR_CH, "110 CH", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "METAL", "SWING", "LOW", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.55f, 0.6f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "DR-110 CLOSED HAT (Boss)") \
	X(DR_OH, "110 OH", V_OH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "METAL", "SWING", "LOW", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.55f, 0.6f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "DR-110 OPEN HAT (Boss)") \
	X(DR_CY, "110 CY", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "METAL", "SWING", "LOW", "TING", "", "", "", ""), \
	  (0.5f, 0.5f, 0.55f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "DR-110 CYMBAL (Boss)") \
	X(DR_CP, "110 CP", V_CLAP, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "REVERB", "SPREAD", "RESO", "ACCENT", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.5f, 0.5f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f), "DR-110 HAND CLAP (Boss; press = REVERB)")
#ifdef BOITES_CORPS
	/// The swing VCA: the sound only opens and shuts a transistor, what comes out is the
	/// envelope chopped (hard) .. a plain product (soft): `hard` 1 .. 14.
	float swing(float x, float env, float hard) { return env * tanhF(hard * x); }
	void startDr110() {
		e[0] = 1.f;
		e[1] = kind == DR_BD ? 0.f : 1.f;
		e[2] = kind == DR_CY ? 1.f : 0.f;
		tank[0].clear();
		tank[0].re = 1.f;
		if (kind == DR_CP) {
			hits = 4;
			next = 0;
			e[0] = e[1] = 0.f;
		}
	}
	void tickDr110() {
		float d = expo(0.25f, 4.f, p[1]);
		if (kind == DR_BD || kind == DR_SD) {
			tank[0].set(hz, (kind == DR_BD ? 0.32f : 0.09f) * (kind == DR_BD ? d : std::sqrt(d)), sr);
			k[1] = fall(0.1f * d);
			f[0].set(kind == DR_BD ? expo(600.f, 14000.f, p[4]) : expo(1500.f, 14000.f, p[4]), 0.7f, sr);
			f[1].set(1500.f, 0.7f, sr);
			return;
		}
		float t = tuneBy(12.f);
		s[3] = expo(1.f, 14.f, p[3]);
		if (kind == DR_CP) {
			f[0].set(910.f * t, expo(1.2f, 9.f, p[4]), sr);
			w[5] = std::sqrt(f[0].k);
			k[0] = fall(0.012f);
			k[1] = fall(0.14f * std::sqrt(d));
			k[2] = fall(0.7f * d);
			return;
		}
		static const float cy[4] = {305.f, 444.f, 794.f, 1136.f};
		for (int i = 0; i < 4; i++)
			w[i] = cy[i] * t / sr;
		f[0].set(7120.f * t, 6.05f, sr);
		f[1].set(3450.f * t, 6.05f, sr);
		f[2].set(5200.f, 0.7f, sr);
		f[3].set(2400.f, 0.7f, sr);
		k[0] = fall((kind == DR_CH ? 0.08f : kind == DR_OH ? 0.7f : 0.9f) * d);
		k[1] = fall(kind == DR_CY ? 1.4f * d : (kind == DR_CH ? 0.08f : 0.7f) * d);
		k[2] = fall(0.06f);
	}
	float runDr110() {
		float amp = 0.25f + 0.75f * vel, y = 0.f;
		if (kind == DR_BD || kind == DR_SD) {
			bool bd = kind == DR_BD;
			y = tank[0].run(0.f);
			float acc = bd ? p[2] : p[5];
			if (bd)
				y += 0.6f * p[3] * vel * peak(0.0022f);  // the trigger, rounded by 68 k and 22 nF
			else {
				float n = reg.run(80000.f, sr);
				f[1].run(swing(1.2f * n, e[1], 3.7f));
				y = 1.3f * p[3] * y + 1.1f * p[2] * f[1].hp + 0.35f * vel * peak(0.0006f);
				e[1] *= k[1];
			}
			e[0] = tank[0].power() > 1e-8f || (!bd && e[1] > 1e-4f) ? 1.f : 0.f;
			// The accent is a pair of transistors that distort (Q20, Q21), unevenly.
			float g = 1.f + 7.f * acc * acc * (0.4f + 0.6f * vel);
			y = tanhF(g * y + 0.25f * acc) - tanhF(0.25f * acc);
			f[0].run(y);
			return amp * f[0].lp;
		}
		if (kind == DR_CP) {
			if (hits > 0 && --next <= 0) {
				hits--;
				next = static_cast<int>(mix(0.005f, 0.018f, p[3]) * sr);
				e[0] = 1.f;
				if (!hits)
					e[1] = e[2] = 1.f;
			}
			float n = 1.2f * reg.run(80000.f, sr);
			f[0].run(swing(n, e[0] + 0.8f * e[1] + 0.6f * p[2] * e[2], 4.f));
			for (int i = 0; i < 3; i++)
				e[i] *= k[i];
			float g = 1.f + 9.f * p[5] * p[5];
			return amp * tanhF(g * 1.9f * f[0].bp * w[5]) * (1.f - 0.45f * p[5]) * 1.2f;
		}
		float m = 0.f;
		for (int i = 0; i < 4; i++) {
			ph[i] += w[i];
			ph[i] -= ph[i] >= 1.f ? 1.f : 0.f;
			m += square(ph[i], w[i]);
		}
		float x = p[2] * 0.6f * m + (1.f - p[2]) * reg.run(80000.f, sr) * 1.3f;
		f[0].run(x);
		f[1].run(x);
		float hi = f[0].bp * 0.55f, lo = f[1].bp * 0.55f;
		if (kind == DR_CY)
			y = swing(hi, 0.65f * e[0] + 1.1f * p[5] * e[2], s[3]);
		else
			y = swing(hi, e[0], s[3]);
		f[2].run(y);  // the 470 pF after the VCA
		f[3].run(swing(lo, e[1] * p[4], s[3]));
		for (int i = 0; i < 3; i++)
			e[i] *= k[i];
		return amp * (f[2].hp + 0.8f * f[3].hp);
	}
#endif
