// FORÊT — the Korg Mini Pops 7 (1966). Read INSIDE boites::Voice (Boites.hpp).
// Source [MP7]: "MP-7 OVER-ALL CIRCUIT DIAGRAM". The diagram itself prints the pitch of
// each tuned circuit (fo), used as they are here:
//   BD 65 Hz (4 H, 1.5 uF); conga 195 Hz; low bongo 400 Hz; small (high) bongo 600 Hz; clave
//   2200 Hz; rim shot 860 Hz; cowbell 860 and 4600 Hz (two tanks); snares 5500 Hz (250 mH);
//   hat and cymbals 5600 Hz (100 mH); tambourine 4600 Hz; guiro 4100 Hz rung by a relaxation
//   oscillator of 65 Hz; quijada 2700 Hz (300 mH) opened by a multivibrator of 25 Hz.
// Every drum is a coil and a capacitor struck by a pulse; the noises are one white noise
// opened by a transistor into a coil. The snare has no drum in it: noise alone.
// The holding times of the noises are of the order of their capacitor through 820 k or 2.2 M (10 to
// 60 ms). (est.): the coils' damping, how far a coil saturates (CORE: a loud hit starts
// higher, its core full, and sinks to its pitch), the strokes of the guiro.
#define BOITE_MINIPOPS(X) \
	X(MP_KICK, "MP KICK", V_KICK, 65.f, 12.f, 1.f, ("TUNE", "DECAY", "CORE", "HIT", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.3f, 0.4f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 BASS DRUM (a 65 Hz coil; press = CORE)") \
	X(MP_SNR, "MP SNR", V_SNARE, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "RESO", "BITE", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.35f, 0.4f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 SNARE (noise in a 5500 Hz coil)") \
	X(MP_HAT, "MP HAT", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "RESO", "BITE", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.45f, 0.4f, 0.4f, 0.7f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 HI-HAT") \
	X(MP_CYM, "MP CYM", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "RESO", "BITE", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.35f, 0.35f, 0.7f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 CYMBAL") \
	X(MP_TAMB, "MP TAMB", V_TAMB, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "RESO", "JINGLE", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.6f, 0.5f, 0.7f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 TAMBOURINE") \
	X(MP_GUIRO, "MP GUIRO", V_SHAKER, 0.f, 0.f, 1.f, ("TUNE", "LENGTH", "SPEED", "STROKES", "RESO", "TONE", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.4f, 0.4f, 0.7f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 GUIRO (65 Hz scraping a 4100 Hz coil; press = SPEED)") \
	X(MP_QUIJ, "MP QUIJ", V_WOOD, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "SPEED", "RATTLE", "RESO", "TONE", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.75f, 0.5f, 0.7f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 QUIJADA (the jawbone: 25 Hz on a 2700 Hz coil)") \
	X(MP_CONGA, "MP CONGA", V_CONGA, 195.f, 12.f, 1.f, ("TUNE", "DECAY", "CORE", "HIT", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.25f, 0.35f, 0.7f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 CONGA") \
	X(MP_LBNG, "MP LBNG", V_CONGA, 400.f, 12.f, 1.f, ("TUNE", "DECAY", "CORE", "HIT", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.2f, 0.35f, 0.75f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 LOW BONGO") \
	X(MP_HBNG, "MP HBNG", V_CONGA, 600.f, 12.f, 1.f, ("TUNE", "DECAY", "CORE", "HIT", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.2f, 0.35f, 0.75f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 HIGH BONGO") \
	X(MP_CLAVE, "MP CLAVE", V_CLAVE, 2200.f, 12.f, 1.f, ("TUNE", "DECAY", "CORE", "HIT", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.1f, 0.3f, 0.8f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 CLAVES") \
	X(MP_RIM, "MP RIM", V_RIM, 860.f, 12.f, 1.f, ("TUNE", "DECAY", "CORE", "HIT", "TONE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.15f, 0.6f, 0.8f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 RIM SHOT") \
	X(MP_COWB, "MP COWB", V_COWBELL, 860.f, 12.f, 1.f, ("TUNE", "DECAY", "CORE", "HIT", "TONE", "BELL", "", "", "", ""), \
	  (0.5f, 0.5f, 0.1f, 0.35f, 0.8f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MINI POPS 7 COWBELL (860 and 4600 Hz coils)")
#ifdef BOITES_CORPS
	static bool mpCoil(int q) { return q == MP_KICK || (q >= MP_CONGA && q <= MP_COWB); }
	float mpT60() const {  // at the middle of DECAY (est.)
		switch (kind) {
			case MP_KICK: return 0.34f;
			case MP_CONGA: return 0.24f;
			case MP_LBNG: return 0.13f;
			case MP_HBNG: return 0.1f;
			case MP_CLAVE: return 0.045f;
			case MP_RIM: return 0.022f;
			case MP_COWB: return 0.12f;
			case MP_SNR: return 0.13f;
			case MP_HAT: return 0.055f;
			case MP_CYM: return 0.42f;
			case MP_TAMB: return 0.12f;
			case MP_GUIRO: return 0.22f;
			default: return 0.28f;
		}
	}
	void startMinipops() {
		e[0] = e[1] = 1.f;
		if (mpCoil(kind)) {
			tank[0].clear();
			tank[1].clear();
			tank[0].re = 1.f;
			tank[1].re = 1.f;
		}
		ph[0] = 0.f;
	}
	void tickMinipops() {
		float t = mpT60() * expo(0.25f, 4.f, p[1]);
		// The preamplifier's top, 700 Hz (the wooden cabinet) .. 14 kHz.
		float toneAt = kind == MP_GUIRO || kind == MP_QUIJ ? p[5] : p[4];
		f[1].set(expo(mpCoil(kind) ? 300.f : 2500.f, 14000.f, toneAt), 0.7f, sr);
		if (mpCoil(kind)) {
			// A full core: the coil's inductance falls while the current is strong.
			float a = tank[0].power();
			float up = 1.f + 0.7f * p[2] * vel * a / (0.35f + a);
			tank[0].set(hz * up, t, sr);
			if (kind == MP_COWB)
				tank[1].set(hz * (4600.f / 860.f), 0.6f * t, sr);
			k[1] = fall(0.006f);
			return;
		}
		float hzc = kind == MP_SNR ? 5500.f : kind == MP_TAMB ? 4600.f : kind == MP_GUIRO ? 4100.f : kind == MP_QUIJ ? 2700.f : 5600.f;
		float q = kind == MP_GUIRO || kind == MP_QUIJ ? p[4] : p[2];
		f[0].set(hzc * tuneBy(18.f), expo(0.7f, 26.f, q), sr);
		k[0] = fall(t);
		k[1] = fall(kind == MP_TAMB ? 0.03f : 0.012f);
		if (kind == MP_GUIRO) {
			w[0] = 65.f * expo(0.25f, 4.f, p[2]) / sr;
			w[1] = mpT60() * expo(0.35f, 4.f, p[1]);
		}
		if (kind == MP_QUIJ)
			w[0] = 25.f * expo(0.25f, 4.f, p[2]) / sr;
	}
	float runMinipops() {
		float amp = 0.25f + 0.75f * vel, y = 0.f;
		if (mpCoil(kind)) {
			y = tank[0].run(0.f);
			if (kind == MP_COWB)
				y = 0.75f * y + 0.9f * p[5] * tank[1].run(0.f);
			y += 0.5f * p[3] * vel * peak(0.0012f);
			e[0] = tank[0].power() > 1e-8f ? 1.f : 0.f;
		}
		else if (kind == MP_GUIRO) {
			// A gate of one stroke, of two (long, short), of three: the diagram's drawing (est.).
			float len = w[1], t = age * dt;
			int n = 1 + static_cast<int>(2.99f * p[3]);
			float at = 0.f;
			bool on = false;
			for (int i = 0; i < n; i++) {
				float l = i == 0 ? len : 0.4f * len;
				on |= t >= at && t < at + l;
				at += l + 0.3f * len;
			}
			ph[0] += w[0];
			float x = 0.f;
			if (ph[0] >= 1.f) {
				ph[0] -= 1.f;
				x = on ? 9.f * whiteK * whiteK : 0.f;  // the capacitor drops into the coil
			}
			f[0].run(x);
			y = 0.9f * f[0].bp;
			e[0] = t < at + 0.05f ? 1.f : 0.f;
		}
		else {
			float n = white(), gate = e[0];
			if (kind == MP_QUIJ) {
				ph[0] += w[0];
				ph[0] -= ph[0] >= 1.f ? 1.f : 0.f;
				// The multivibrator shuts the transistor half of its turn; its edges knock the coil.
				float open = ph[0] < 0.45f ? 1.f : 1.f - p[3];
				float edge = ph[0] < w[0] ? 14.f * whiteK * whiteK * p[3] : 0.f;
				f[0].run(gate * (0.5f * n * open * (1.f - 0.6f * p[3]) + edge));
				y = 0.8f * f[0].bp;
			}
			else {
				if (kind == MP_TAMB) {
					// The jingles come back twice (est.).
					float t = age * dt, a = 0.018f;
					if ((t >= a && t < a + dt) || (t >= 2.4f * a && t < 2.4f * a + dt))
						e[1] = 1.f;
					gate *= 1.f + 2.5f * p[3] * e[1];
				}
				else
					gate *= 1.f + 2.f * p[3] * e[1];
				if (kind == MP_CYM)
					gate = 0.7f * gate + 0.12f * std::sqrt(e[0]);  // CY1 and CY2: a short and a long one
				f[0].run(n * gate);
				y = 1.3f * f[0].bp * (0.5f + 0.5f * f[0].k) + 0.25f * f[0].hp;
				y *= 1.f + 1.2f * p[2];
			}
			e[0] *= k[0];
		}
		e[1] *= k[1];
		f[1].run(y);
		return amp * f[1].lp;
	}
#endif
