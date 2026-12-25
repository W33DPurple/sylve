// FORÊT — PALMAS: hands, heels, a chest (lot 2512d). Read INSIDE boites::Voice (Boites.hpp).
// The drums of who has none: flamenco's palmas and heels, the hambone. Sources [PALMAS] (ref/moteurs/palmas/SOURCES.md): a clap is
// a burst of noise through ONE resonance, the air shut between the hands; its pitch, its width and its strength depend on
// how the hands meet, and a smaller hollow sounds higher (Repp, 1987; Peltola, Erkut, Cook and Valimaki, 2007); the buleria turns in
// twelve beats, accents on 3 6 8 10 12. (est.): every frequency and time, the floor of the tablao, the ribs, the snap.
//   CUP    from flat fingers to a hollow: the pitch and the length of the air;  HANDS  how many clap;
//   LOOSE  how far apart they are;                                              ROOM   the walls and the floor.
#define PAL_NOMS(corps) ("TUNE", "DECAY", "CUP", "HANDS", corps, "ROOM", "", "", "", "")
#define BOITE_PALMAS(X) \
	X(PAL_HEEL, "PL HEEL", V_KICK, 69.2957f, 18.f, 1.f, ("TUNE", "DECAY", "NAILS", "FEET", "BOARDS", "ROOM", "", "", "", ""), \
	  (0.5f, 0.5f, 0.4f, 0.f, 0.45f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f), "PALMAS HEEL (on the boards of the tablao; press = NAILS)") \
	X(PAL_CLAR, "PL CLARA", V_CLAP, 0.f, 0.f, 1.f, PAL_NOMS("LOOSE"), \
	  (0.5f, 0.5f, 0.15f, 0.35f, 0.5f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f), "PALMAS CLARAS (three fingers on the palm; press = CUP)") \
	X(PAL_SORD, "PL SORDA", V_HAND, 0.f, 0.f, 1.f, PAL_NOMS("LOOSE"), \
	  (0.5f, 0.5f, 0.8f, 0.2f, 0.65f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "PALMAS SORDAS (two hollow hands; press = CUP)") \
	X(PAL_TOE, "PL TOE", V_RIM, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "NAILS", "FEET", "BOARDS", "ROOM", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.35f, 0.6f, 0.25f, 0.5f, 0.5f, 0.5f, 0.5f), "PALMAS TOE (its nails; press = NAILS)") \
	X(PAL_PITO, "PL PITOS", V_CLAVE, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "CUP", "HANDS", "SKIN", "ROOM", "", "", "", ""), \
	  (0.5f, 0.5f, 0.6f, 0.2f, 0.35f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f), "PALMAS PITOS (fingers that snap; press = CUP)") \
	X(PAL_CHST, "PL CHEST", V_TOM, 110.f, 24.f, 1.f, ("TUNE", "DECAY", "SLAP", "HANDS", "BREATH", "ROOM", "", "", "", ""), \
	  (0.5f, 0.5f, 0.4f, 0.f, 0.4f, 0.1f, 0.5f, 0.5f, 0.5f, 0.5f), "PALMAS CHEST (the hambone; press = SLAP)") \
	X(PAL_THGH, "PL THIGH", V_SNARE, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "SLAP", "HANDS", "CLOTH", "ROOM", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.25f, 0.5f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f), "PALMAS THIGH (press = SLAP)") \
	X(PAL_RUB, "PL RUB", V_SHAKER, 0.f, 0.f, 1.f, ("TUNE", "LENGTH", "DRY", "STROKES", "CUP", "ROOM", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.25f, 0.4f, 0.1f, 0.5f, 0.5f, 0.5f, 0.5f), "PALMAS RUB (two palms that slide; press = DRY)")
#ifdef BOITES_CORPS
	void startPalmas() {
		e[0] = e[1] = 1.f;
		e[2] = 0.f;
		pos = 0;
		next = 1;
		w[5] = w[6] = 1.f;
		s[0] = 0.f;
		hush();
	}
	void tickPalmas() {
		static const float len[8] = {0.26f, 0.055f, 0.075f, 0.05f, 0.08f, 0.2f, 0.12f, 0.16f};
		const float tl = len[kind - PAL_HEEL] * expo(0.25f, 4.f, p[1]), t = age * dt;
		const float shift = (kPitch[kind].semis > 0.f ? 1.f : tuneBy(24.f)) * w[5];
		w[1] = tl;
		k[0] = fall(tl);
		k[1] = fall(kind == PAL_THGH ? 0.003f + 0.014f * p[2] : 0.006f);
		k[2] = fall(kind == PAL_THGH ? 0.07f : kind == PAL_CHST ? 0.05f : 0.025f);
		switch (kind) {
			case PAL_HEEL: case PAL_TOE: {
				// The hollow stage under the boards, then the boards (est.); the nails of the shoe over them.
				static const float r[6] = {1.f, 1.93f, 2.71f, 4.2f, 6.9f, 9.4f};
				const bool heel = kind == PAL_HEEL;
				for (int i = 0; i < 6; i++)
					m[i].tune((heel ? hz * (i ? 1.f : 1.f + 0.6f * std::exp(-t / 0.008f)) : 265.f * shift) * r[i], tl * (i ? (0.2f + 1.1f * p[4]) / (1.f + 0.35f * i) : 1.f) * (heel ? 1.f : 1.4f), sr);
				f[0].set((heel ? 2100.f : 3300.f) * shift, 1.4f, sr);
				break;
			}
			case PAL_CLAR: case PAL_SORD:
				// The hollow of the hands: small and leaky, or big and shut.
				f[0].set(expo(2500.f, 480.f, p[2]) * shift, 2.f + 5.f * p[2], sr);
				f[1].set(expo(5200.f, 1500.f, p[2]) * shift, 0.8f, sr);
				break;
			case PAL_PITO:
				// The finger lands in the hollow the others keep: a small pipe, shut at one end.
				f[0].set(expo(3300.f, 1050.f, p[2]) * shift * (1.f + 0.35f * (1.f - std::exp(-t / 0.008f))), 9.f, sr);  // it shuts under the finger: the note climbs
				f[1].set(3.f * expo(3300.f, 1050.f, p[2]) * shift, 3.f, sr);
				break;
			case PAL_CHST:
				m[0].tune(hz * (1.f + 0.35f * std::exp(-t / 0.012f)), tl, sr);
				m[1].tune(hz * 1.74f, 0.5f * tl, sr);
				f[0].set(900.f, 0.8f, sr);
				f[1].set(560.f, 3.f, sr);
				break;
			case PAL_THGH:
				m[0].tune(158.f * shift, 1.4f * tl, sr);
				f[0].set(expo(620.f, 2300.f, p[2]) * shift, 1.6f, sr);  // a loose hand, a flat one
				f[1].set(3400.f * shift, 0.8f, sr);
				break;
			default:
				f[0].set(expo(4200.f, 1500.f, p[4]) * shift, 0.8f + 1.5f * p[4], sr);
				f[1].set(7000.f * shift, 0.7f, sr);
		}
	}
	float runPalmas() {
		const float n = white(), amp = 0.3f + 0.7f * vel;
		float y = 0.f;
		if (due()) {
			if (kind == PAL_RUB) {
				pos++;
				const int strokes = 1 + static_cast<int>(3.99f * p[3]);
				s[1] = static_cast<float>(age);
				next = pos < strokes ? secs(w[1]) : 0;
				e[0] = 1.f;
			}
			else {
				const int hands = 1 + static_cast<int>((kind == PAL_HEEL || kind == PAL_TOE ? 3.99f : 6.99f) * p[3]);
				const float x = pos == 0 ? 1.f : 0.45f + 0.35f * u01();
				e[0] = e[0] > x && pos ? e[0] : x;
				e[1] = x;
				e[2] = x;
				w[5] = pos == 0 ? 1.f : std::exp2(0.3f * rnd.next());  // no two pairs of hands are the same
				if (kind == PAL_HEEL || kind == PAL_TOE) {
					float a = 0.8f * x;
					w[5] = 1.f;
					for (int i = 0; i < 6; i++) {
						m[i].re += (i & 1 ? -a : a);
						a *= (i ? 0.75f : kind == PAL_HEEL ? 0.55f : 0.8f) * (0.5f + 0.5f * p[4]);
					}
				}
				else if (kind == PAL_CHST)
					m[0].re += 0.95f * x, m[1].re += 0.35f * x;
				else if (kind == PAL_THGH)
					m[0].re += 0.9f * x;
				pos++;
				const float loose = kind == PAL_CLAR || kind == PAL_SORD ? expo(0.003f, 0.05f, p[4]) : kind == PAL_HEEL || kind == PAL_TOE ? 0.055f : kind == PAL_THGH ? 0.075f : 0.02f;
				next = pos < hands ? secs(loose * (0.4f + 1.2f * u01())) : 0;
			}
		}
		f[0].run(n);
		f[1].run(n);
		switch (kind) {
			case PAL_HEEL: case PAL_TOE:
				y = rings() + (0.1f + 0.9f * p[2] + 2.2f * p[2] * p[2]) * e[1] * f[0].bp + 0.5f * p[2] * p[2] * e[1] * f[0].hp;
				e[0] = 0.f;
				break;
			case PAL_CLAR: case PAL_SORD: {
				// The skins meet: the burst; the air between them rings on.
				const float air = e[0] * e[0];
				y = (1.4f + 1.2f * p[2]) * air * f[0].bp + (1.3f - 0.9f * p[2]) * e[1] * (f[1].bp + 0.4f * f[1].hp);
				break;
			}
			case PAL_PITO: {
				// The finger slides (SKIN), then lands.
				y = 1.8f * e[0] * f[0].bp + 0.6f * e[0] * f[1].bp + 2.6f * p[4] * p[4] * e[1] * n;
				break;
			}
			case PAL_CHST:
				y = rings() + (0.1f + 3.8f * p[2] * p[2]) * e[1] * f[0].bp + (0.4f + 2.6f * p[4]) * p[4] * e[2] * f[1].bp;
				e[0] = 0.f;
				break;
			case PAL_THGH:
				y = rings() + (0.2f + 3.f * p[2] * p[2]) * e[1] * (f[1].bp + 0.6f * f[1].hp) + 1.3f * e[0] * e[0] * f[0].bp + 2.2f * p[4] * p[4] * e[2] * f[1].hp;
				break;
			default: {
				const float x = (static_cast<float>(age) - s[1]) * dt / w[1];
				const float go = x < 0.85f ? sine(0.5f * x / 0.85f) : 0.f;
				s[0] += 500.f * dt * (go - s[0]);
				// Dry skin catches: the slide is cut in grains.
				s[2] += (rnd.next() > 1.f - 2600.f * dt ? 1.f : 0.f) * (u01() - s[2]);
				y = s[0] * (1.f - 0.9f * p[2] + 1.8f * p[2] * s[2]) * (1.3f * f[0].bp + (0.2f + 0.6f * p[2]) * f[1].hp);
				e[0] = next > 0 || x < 1.f || s[0] > 1e-4f ? 1.f : 0.f;
			}
		}
		if (kind != PAL_RUB)
			e[0] *= k[0];
		e[1] *= k[1];
		e[2] *= k[2];
		hits = next > 0 ? 1 : 0;
		if (p[5] > 0.005f)
			y = halo(y, p[5]);
		return amp * y;
	}
#endif
