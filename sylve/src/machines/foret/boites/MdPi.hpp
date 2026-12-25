// FORÊT — the Elektron Machinedrum, its P-I family. Read INSIDE boites::Voice (Boites.hpp).
// Source [MD] (MdTrx.hpp): "P-I is the physically informed MD-synth which simulates the behaviour of
// acoustic drums"; the parameters are the manual's:
//   PI BD  PTCH DEC HARD HAMR TENS DAMP                 PI SD  PTCH DEC HARD TENS RVOL RDEC RING
//   PI XT  PTCH DEC HARD HAMR TUNE DAMP SIZE POS        PI ML  PTCH DEC HARD TENS
//   PI MA  DEC GRNS GLEN SIZE HARD                      PI HH  PTCH DEC CLSN RING AG AU BR CLOS
//   PI RC, PI CC  PTCH DEC HARD RING AG AU BR GRAB
// How (est., the code is closed): eight modes struck by a mallet. The skins: the modes of an ideal round
// membrane, the zeros of the Bessel functions (1, 1.594, 2.136, 2.296, 2.653, 2.918, 3.156, 3.501: Fletcher
// and Rossing, The Physics of Musical Instruments, chapter 3); the pitch rises with the energy (TENS). The
// maraca: Perry Cook's PhISEM (Computer Music Journal 21:3, 1997), grains that collide at random. The
// cymbals: high modes that a noise falling with the energy keeps shaken. PI-RS: Plus.hpp (lot 2512).
#define BOITE_MD_PI(X) \
	X(PI_BD, "PI BD", V_KICK, 55.f, 18.f, 1.f, ("TUNE", "DECAY", "HARD", "TENSION", "HAMMER", "DAMP", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.4f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM PI-BD (Elektron, modelled; press = HARD)") \
	X(PI_SD, "PI SD", V_SNARE, 195.f, 18.f, 1.f, ("TUNE", "DECAY", "RATTLE", "TENSION", "HARD", "RTL DEC", "RING", "", "", ""), \
	  (0.5f, 0.4f, 0.6f, 0.3f, 0.6f, 0.45f, 0.35f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM PI-SD (Elektron, modelled; press = RATTLE)") \
	X(PI_XT, "PI XT", V_TOM, 115.f, 24.f, 1.f, ("TUNE", "DECAY", "HARD", "HAMMER", "SKINS", "DAMP", "SIZE", "POS", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.35f, 0.5f, 0.45f, 0.5f, 0.3f, 0.5f, 0.5f), "MACHINEDRUM PI-XT (Elektron, modelled tom; press = HARD)") \
	X(PI_ML, "PI ML", V_METAL, 310.f, 30.f, 1.f, ("TUNE", "DECAY", "HARD", "TENSION", "", "", "", "", "", ""), \
	  (0.5f, 0.55f, 0.5f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM PI-ML (Elektron, metallica; press = HARD)") \
	X(PI_MA, "PI MA", V_SHAKER, 0.f, 0.f, 1.f, ("SIZE", "DECAY", "HARD", "GRAINS", "GRN LEN", "", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.6f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM PI-MA (Elektron, modelled maraca; press = HARD)") \
	X(PI_HH, "PI HH", V_OH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "COLLIDE", "RING", "AG", "AU", "BR", "CLOSE", "", ""), \
	  (0.5f, 0.45f, 0.2f, 0.45f, 0.5f, 0.2f, 0.3f, 1.f, 0.5f, 0.5f), "MACHINEDRUM PI-HH (Elektron, modelled hat; press = COLLIDE)") \
	X(PI_RC, "PI RC", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "HARD", "RING", "AG", "AU", "BR", "GRAB", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.65f, 0.4f, 0.3f, 0.4f, 1.f, 0.5f, 0.5f), "MACHINEDRUM PI-RC (Elektron, modelled ride; press = HARD)") \
	X(PI_CC, "PI CC", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "HARD", "RING", "AG", "AU", "BR", "GRAB", "", ""), \
	  (0.5f, 0.55f, 0.55f, 0.3f, 0.6f, 0.15f, 0.5f, 1.f, 0.5f, 0.5f), "MACHINEDRUM PI-CC (Elektron, modelled crash; press = HARD)")
#ifdef BOITES_CORPS
	/// The skin's modes, and how much a blow at `pos` (0 the middle .. 1 the edge) gives each:
	/// the middle moves the round ones (1, 2.296), the edge the others.
	static float skinRatio(int i) {
		static const float r[8] = {1.f, 1.594f, 2.136f, 2.296f, 2.653f, 2.918f, 3.156f, 3.501f};
		return r[i];
	}
	static float skinGain(int i, float pos) {
		static const float mid[8] = {1.f, 0.06f, 0.04f, 0.45f, 0.03f, 0.05f, 0.03f, 0.05f};
		static const float edge[8] = {0.45f, 0.75f, 0.6f, 0.35f, 0.5f, 0.42f, 0.36f, 0.3f};
		return mix(mid[i], edge[i], pos);
	}
	/// The energy of the modes, about 1 after a full blow.
	float modesPower() const {
		float a = 0.f;
		for (const Tank& t : m)
			a += t.power();
		return a;
	}
	/// The mallet: a push of `seconds` that gives a low mode the same whatever its length.
	float mallet(float seconds) const { return peak(seconds) * 1.5707963f / (seconds * sr > 1.6f ? seconds * sr : 1.6f); }
	void startPi() {
		e[0] = e[1] = e[2] = 1.f;
		s[1] = 0.f;
		for (int i = 0; i < 8; i++)
			g[i] = kind == PI_BD ? skinGain(i, 0.12f) : kind == PI_SD ? skinGain(i, 0.35f) : kind == PI_XT ? skinGain(i, p[7]) : 0.6f / (1.f + 0.25f * i);
		if (kind == PI_MA)
			e[1] = e[2] = 0.f;
	}
	void tickPi() {
		float d = p[1];
		switch (kind) {
			case PI_BD: case PI_SD: case PI_XT: {
				float len = kind == PI_BD ? expo(0.12f, 3.5f, d) : kind == PI_SD ? expo(0.06f, 1.2f, d) : expo(0.12f, 3.5f, d);
				float damp = kind == PI_SD ? 0.75f - 0.65f * p[6] : p[5];
				float tens = kind == PI_XT ? 0.04f : (kind == PI_SD ? 1.6f : 0.8f) * p[3] * p[3];
				float up = 1.f + tens * vel * modesPower();
				for (int i = 0; i < 8; i++) {
					float r = skinRatio(i);
					// SKINS: the head below, tuned with the one above or against it: the round modes split.
					if (kind == PI_XT && (i == 3 || i == 6))
						r = skinRatio(i == 3 ? 0 : 1) * expo(0.72f, 1.5f, p[4]);
					m[i].tune(hz * r * up, len / (1.f + 3.5f * damp * damp * (r - 1.f) * (r - 1.f) + 0.4f * (r > 1.f ? r - 1.f : 0.f)), sr);
				}
				// HARD: a short contact; HAMR: a soft mallet, a long one.
				float soft = kind == PI_SD ? 0.f : p[4];
				if (kind == PI_XT)
					soft = p[3];
				w[0] = expo(0.004f, 0.0005f, kind == PI_SD ? p[4] : p[2]) * (1.f + 2.f * soft * soft);
				k[1] = fall(expo(0.05f, 1.6f, p[5]));
				k[2] = fall(0.02f);
				f[0].set(kind == PI_SD ? 2300.f : expo(6000.f, 900.f, soft), 0.7f, sr);
				if (kind == PI_XT)
					f[1].set(expo(320.f, 55.f, p[6]), 2.2f, sr);  // the shell: its air
				if (kind == PI_SD)
					f[1].set(820.f, 9.f, sr);
				e[0] = 0.f;  // the modes ring alone: `quiet` says when they are done
				if (kind != PI_SD)
					e[1] = 0.f;
				break;
			}
			case PI_ML: {
				// A struck plate (est.): stretched partials; the harder, the higher it starts.
				static const float r[8] = {1.f, 1.506f, 2.417f, 2.893f, 3.744f, 4.523f, 5.91f, 7.38f};
				float up = 1.f + 0.6f * p[3] * p[3] * vel * modesPower();
				for (int i = 0; i < 8; i++)
					m[i].tune(hz * r[i] * (i ? 1.f + (up - 1.f) * (1.f + 0.5f * i) : up), expo(0.15f, 6.f, d) / (1.f + 0.22f * i), sr);
				w[0] = expo(0.003f, 0.00012f, p[2]);
				e[0] = e[1] = e[2] = 0.f;
				break;
			}
			case PI_MA:
				k[0] = fall(expo(0.05f, 2.5f, d));
				k[1] = fall(expo(0.002f, 0.06f, p[4]));
				w[1] = expo(25.f, 4000.f, p[3]) * dt;  // the collisions a second at the start
				w[2] = 1.f / std::sqrt(1.f + 12.f * w[1] * sr * expo(0.002f, 0.06f, p[4]) / 6.9f);
				f[0].set(expo(7500.f, 1500.f, p[0]) * std::exp2(pitch), 2.8f, sr);
				f[1].set(expo(900.f, 5500.f, p[2]), 0.7f, sr);
				k[2] = 0.f;
				break;
			default: {  // the cymbals
				static const float r[8] = {1.f, 1.31f, 1.732f, 2.19f, 2.83f, 3.46f, 4.27f, 5.13f};
				bool hh = kind == PI_HH;
				float base = (hh ? 1650.f : kind == PI_RC ? 640.f : 430.f) * tuneBy(24.f);
				float len = hh ? expo(0.05f, 2.5f, d) : kind == PI_RC ? expo(0.3f, 7.f, d) : expo(0.3f, 6.f, d);
				float at = p[7] > 0.98f ? 1e9f : expo(0.03f, 3.f, p[7]);  // CLOS, GRAB: when a hand stops it
				if (age * dt > at)
					len = len < 0.06f ? len : 0.06f;
				if (hh)
					len *= 1.f - 0.55f * p[2];  // the two plates rub
				for (int i = 0; i < 8; i++) {
					m[i].tune(base * r[i], len * (0.35f + 0.65f * p[3]) / (1.f + 0.1f * i), sr);
					g[i] = 0.35f / std::sqrt(len * 3360.f) * 48000.f * dt;
				}
				k[0] = fall(len);
				k[1] = fall(0.45f * len);
				k[2] = fall(0.05f);
				f[0].set(hh ? 6000.f : 5200.f, 0.7f, sr);                      // AG: over it
				f[1].set(expo(16000.f, 2500.f, p[5]), 0.7f, sr);               // AU: nothing over it
				f[2].set((hh ? 2300.f : 1100.f) * tuneBy(12.f), 1.1f, sr);     // BR: around it
				f[3].set(hh ? 1300.f : 300.f, 0.7f, sr);
			}
		}
	}
	float runPi() {
		float amp = 0.25f + 0.75f * vel, y = 0.f;
		switch (kind) {
			case PI_BD: case PI_SD: case PI_XT: {
				float x = mallet(w[0]);
				for (int i = 0; i < 8; i++)
					y += m[i].run(g[i] * x);
				if (kind == PI_SD) {
					// The snares follow the head: they rattle on its movement, then by themselves.
					f[0].run(white());
					float mv = std::fabs(y);
					s[1] += (mv - s[1]) * 0.02f;
					float n = 1.25f * p[2] * f[0].hp * (0.75f * e[1] + 0.8f * s[1]);
					f[1].run(0.5f * n + 6.f * x);
					y += n + 2.f * p[6] * f[1].bp;
					e[1] *= k[1];
				}
				else {
					f[0].run(e[2] * white());
					y += 0.5f * p[2] * f[0].lp;  // the stick itself
					if (kind == PI_XT) {
						f[1].run(y);
						y = 0.8f * y + 0.55f * f[1].bp;
					}
				}
				e[2] *= k[2];
				break;
			}
			case PI_ML: {
				float x = mallet(w[0]);
				for (int i = 0; i < 8; i++)
					y += m[i].run(g[i] * x);
				break;
			}
			case PI_MA: {
				if (0.5f + 0.5f * rnd.next() < w[1] * (0.15f + 0.85f * e[0]))
					e[1] += e[0];
				float n = white() * e[1] * w[2] * 2.f;
				e[0] *= k[0];
				e[1] *= k[1];
				f[1].run(n);
				f[0].run(n * (1.f - 0.6f * p[2]) + 1.4f * p[2] * f[1].hp);
				y = 1.4f * f[0].bp + 0.4f * p[2] * f[0].hp;
				break;
			}
			default: {
				float n = white();
				float x = n * (e[0] + 1.5f * e[2]);
				for (int i = 0; i < 8; i++)
					y += m[i].run(g[i] * x);
				y *= 0.3f + 1.2f * p[3];
				if (kind == PI_HH && p[2] > 0.f)
					y = mix(y, 0.8f * tanhF(5.f * y) * (0.6f + 0.4f * n), p[2]);  // the plates touch
				else if (kind != PI_HH)
					y += 2.4f * p[2] * p[2] * e[2] * n;
				f[0].run(n * e[1]);
				f[2].run(n * e[0]);
				y += 1.8f * p[4] * f[0].hp + 1.1f * p[6] * f[2].bp;
				f[1].run(y);
				f[3].run(f[1].lp);
				y = f[3].hp;
				for (int i = 0; i < 3; i++)
					e[i] *= k[i];
			}
		}
		return amp * y;
	}
#endif
