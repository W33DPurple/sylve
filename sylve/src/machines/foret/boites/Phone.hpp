// FORÊT — PHONE: a telephone and its exchange (lot 2512d). Read INSIDE boites::Voice (Boites.hpp).
// Sources [PHONE] (ref/moteurs/phone/SOURCES.md): the keys are two tones, rows 697 770 852 941 Hz, columns 1209 1336 1477 1633
// (DTMF); the exchange speaks with 350 440 480 620 Hz two by two, dial 350 + 440, ring 440 + 480, busy 480 + 620, half a
// second on, half off, and three notes for an error, 914 1371 1777 Hz (the precise tone plan); the dial cuts the line 10
// times a second, 61 to 66 % open; the first modems said 1 and 0 with 1270 and 1070 Hz, 300 a second (Bell 103). (est.): the bell's
// two gongs and their partials, the clapper (two blows a cycle of 20 Hz), the handset's plastic, the frame of the
// selector, the coins, the carbon.
//   LINE    from the room to the wire: 300 to 3400 Hz and nothing else;  CARBON  the microphone's coal, that bends.
#define BOITE_PHONE(X) \
	X(PHO_STEP, "PH FRAME", V_KICK, 55.f, 18.f, 1.f, ("TUNE", "DECAY", "HARD", "STEPS", "FRAME", "LINE", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.f, 0.45f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "PHONE SELECTOR (a magnet lifts it, the rack booms; press = HARD)") \
	X(PHO_HOOK, "PH HOOK", V_SNARE, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "HARD", "BOUNCE", "BELL", "LINE", "", "", "", ""), \
	  (0.5f, 0.5f, 0.55f, 0.35f, 0.3f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f), "PHONE HUNG UP (the bell under it answers; press = HARD)") \
	X(PHO_DIAL, "PH DIAL", V_RIM, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "DIGIT", "GOVERNOR", "SPEED", "LINE", "", "", "", ""), \
	  (0.5f, 0.5f, 0.15f, 0.25f, 0.6f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "PHONE DIAL (it comes back, a click a unit; press = DIGIT)") \
	X(PHO_BELL, "PH BELL", V_COWBELL, 1108.731f, 24.f, 1.f, ("TUNE", "DECAY", "RATE", "GONGS", "CLAPPER", "LINE", "", "", "", ""), \
	  (0.5f, 0.45f, 0.45f, 0.4f, 0.5f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "PHONE BELL (two gongs, a clapper between; press = RATE)") \
	X(PHO_KEYS, "PH KEYS", V_TONAL, 697.f, 24.f, 1.f, ("TUNE", "LENGTH", "CARBON", "TWIST", "KEY", "LINE", "", "", "", ""), \
	  (0.5f, 0.4f, 0.25f, 0.5f, 0.f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "PHONE KEYS (two tones a key; press = CARBON)") \
	X(PHO_TONE, "PH BUSY", V_BASS, 110.f, 30.f, 1.f, ("TUNE", "LENGTH", "CARBON", "CADENCE", "CALL", "LINE", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.f, 0.6f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "PHONE TONES (dial, ring, busy, error, brought down to a bass; press = CARBON)") \
	X(PHO_MODM, "PH MODEM", V_FX, 1070.f, 24.f, 1.f, ("TUNE", "LENGTH", "BAUD", "SHIFT", "TRAINING", "LINE", "", "", "", ""), \
	  (0.5f, 0.45f, 0.45f, 0.4f, 0.25f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "PHONE MODEM (press = BAUD)") \
	X(PHO_COIN, "PH COINS", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "SPIN", "COINS", "BEEP", "LINE", "", "", "", ""), \
	  (0.5f, 0.45f, 0.45f, 0.35f, 0.f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "PHONE COINS (they fall in the box; press = SPIN)")
#ifdef BOITES_CORPS
	void startPhone() {
		e[0] = e[1] = e[2] = 1.f;
		pos = 0;
		next = 1;
		s[0] = s[1] = 0.f;
		w[5] = 1.f;
	}
	void tickPhone() {
		static const float len[8] = {0.4f, 0.16f, 0.035f, 0.5f, 0.16f, 0.32f, 0.3f, 0.13f};
		const float tl = len[kind - PHO_STEP] * expo(0.25f, 4.f, p[1]), t = age * dt;
		w[1] = tl;
		k[0] = fall(tl);
		k[1] = fall(kind == PHO_STEP ? 0.018f : 0.004f);
		k[2] = fall(0.05f);
		const float shift = kPitch[kind].semis > 0.f ? 1.f : tuneBy(24.f);
		switch (kind) {
			case PHO_STEP: {
				static const float r[7] = {1.f, 2.61f, 3.94f, 6.2f, 8.7f, 12.3f, 17.1f};  // a frame of steel, bolted to the floor
				for (int i = 0; i < 7; i++)
					m[i].tune(hz * r[i] * (i ? 1.f : 1.f + 0.8f * std::exp(-t / 0.01f)), tl * (i ? (0.25f + 1.1f * p[4]) / (1.f + 0.5f * i) : 1.f), sr);
				break;
			}
			case PHO_HOOK: case PHO_DIAL: {
				static const float r[5] = {1.f, 1.7f, 2.45f, 3.6f, 5.3f};
				for (int i = 0; i < 5; i++)
					m[i].tune((kind == PHO_HOOK ? 560.f : 1450.f) * shift * r[i], tl / (1.f + 0.3f * i), sr);
				// The bell in the same box.
				m[5].tune(1108.731f * shift, 0.8f * expo(0.5f, 2.f, p[1]), sr);
				m[6].tune(1318.51f * shift, 0.7f * expo(0.5f, 2.f, p[1]), sr);
				break;
			}
			case PHO_BELL: {
				static const float r[4] = {1.f, 2.7f, 5.13f, 8.1f};
				const float other = 1.f + 0.5f * p[3];
				for (int i = 0; i < 4; i++) {
					m[2 * i].tune(hz * r[i], 0.9f * tl / (1.f + 0.6f * i), sr);
					m[2 * i + 1].tune(hz * other * r[i], 0.9f * tl / (1.f + 0.6f * i), sr);
				}
				break;
			}
			case PHO_KEYS: {
				static const float row[4] = {697.f, 770.f, 852.f, 941.f}, col[4] = {1209.f, 1336.f, 1477.f, 1633.f};
				const int key = stepAt(16, p[4]);
				w[0] = hz * row[key >> 2] / 697.f * dt;
				w[2] = hz * col[key & 3] / 697.f * dt;
				break;
			}
			case PHO_TONE: {
				static const float two[4] = {440.f / 350.f, 480.f / 440.f, 620.f / 480.f, 1.f}, sit[3] = {1.f, 1.5f, 1.9444f};
				const int call = stepAt(4, p[4]);
				const float x = t / (0.75f * tl) * 3.f;
				const float note = call == 3 ? sit[x < 1.f ? 0 : x < 2.f ? 1 : 2] : 1.f;
				w[0] = hz * note * dt;
				w[2] = hz * note * two[call] * dt;
				break;
			}
			case PHO_MODM:
				w[0] = hz * dt;
				w[2] = hz * std::exp2(1.5f * p[3] * p[3]) * dt;  // 1270 / 1070 near 0.4
				w[3] = expo(18.f, 1100.f, p[2]) * dt;
				break;
			default: break;
		}
		f[0].set((kind == PHO_STEP ? 900.f : 3000.f) * shift, 0.7f, sr);
		f[2].set(300.f, 0.75f, sr);
		f[3].set(3400.f, 0.9f, sr);
	}
	/// The door of a tone: open for the length, 2 ms to open and to shut.
	float toneDoor(bool on) {
		s[0] += 900.f * dt * ((on ? 1.f : 0.f) - s[0]);
		e[0] = on || s[0] > 1e-4f ? 1.f : 0.f;
		return s[0];
	}
	float runPhone() {
		const float n = white(), amp = 0.3f + 0.7f * vel, t = age * dt, tl = w[1];
		float y = 0.f;
		f[0].run(n);
		switch (kind) {
			case PHO_STEP:
				if (due()) {
					const int steps = 1 + static_cast<int>(8.99f * p[3]);
					float x = pos ? 0.35f : 0.9f;
					for (int i = 0; i < 7; i++) {
						m[i].re += (i & 1 ? -1.f : 1.f) * x;
						x *= i == 0 ? 0.25f + 0.5f * p[2] : 0.55f + 0.4f * p[2];
					}
					e[1] = pos ? 0.5f : 1.f;
					pos++;
					next = pos < steps ? secs(0.05f) : 0;  // the pawl goes up the ratchet, twice the pace of a dial
				}
				y = rings() + (0.4f + 1.4f * p[2]) * e[1] * f[0].bp;
				e[0] = 0.f;
				break;
			case PHO_HOOK:
				if (due()) {
					const float x = 0.6f * w[5];
					for (int i = 0; i < 5; i++)
						m[i].re += (i & 1 ? -x : x) / (1.f + (1.3f - 1.2f * p[2]) * i);
					m[5].re += 0.5f * p[4] * w[5];
					m[6].re += 0.4f * p[4] * w[5];
					e[1] = w[5];
					e[2] = w[5];
					w[5] *= 0.8f * p[3];
					pos++;
					next = w[5] > 0.05f && pos < 6 ? secs(0.095f * w[5] / 0.8f) : 0;
				}
				y = rings() + (0.6f + 1.8f * p[2]) * e[1] * n + 0.7f * p[2] * e[2] * e[2] * f[0].bp;
				e[0] = 0.f;
				break;
			case PHO_DIAL: {
				if (due()) {
					// Each unit: the contact opens (66 %), then shuts.
					const int units = 2 * (1 + static_cast<int>(9.99f * p[2]));
					const float x = pos & 1 ? 0.35f : 0.5f;
					for (int i = 0; i < 5; i++)
						m[i].re += x / (1.f + 0.3f * i);
					e[1] = pos & 1 ? 0.5f : 1.f;
					pos++;
					const float unit = 1.f / expo(5.f, 45.f, p[4]);
					next = pos < units ? secs(unit * (pos & 1 ? 0.63f : 0.37f)) : 0;
				}
				ph[0] += 118.f * expo(0.5f, 2.f, p[4]) * tuneBy(12.f) * dt;
				ph[0] -= std::floor(ph[0]);
				s[1] += 400.f * dt * ((next > 0 ? 1.f : 0.f) - s[1]);
				y = rings() + 0.8f * e[1] * f[0].hp + p[3] * s[1] * (1.3f * tri(ph[0]) * tri(7.f * ph[0]) + 1.1f * (0.5f + 0.5f * sine(ph[0])) * f[0].bp);
				e[0] = 0.f;
				break;
			}
			case PHO_BELL: {
				if (due()) {
					float x = 0.4f * (pos ? 0.75f + 0.25f * u01() : 1.f);
					for (int i = 0; i < 4; i++) {
						m[2 * i + (pos & 1)].re += x;
						x *= 0.25f + 0.75f * p[4];
					}
					e[1] = p[4];
					pos++;
					next = t < 0.55f * tl ? secs(1.f / expo(9.f, 130.f, p[2])) : 0;
				}
				y = rings() + 0.5f * e[1] * f[0].hp;
				e[0] = 0.f;
				break;
			}
			case PHO_KEYS: case PHO_TONE: {
				turn(0, w[0] * sr);
				turn(1, w[2] * sr);
				bool on = t < 0.75f * tl;
				if (kind == PHO_TONE) {
					const float each = 0.03f * expo(4.f, 0.6f, p[3]);
					on = on && (p[3] < 0.03f || std::fmod(t, 2.f * each) < each);
					if (t < 0.75f * tl)
						next = 2;  // it is not over between two cadences
					else
						next = 0;
				}
				const float bias = kind == PHO_KEYS ? p[3] : 0.5f;
				const float a = 1.2f * (1.f - bias) * sine(ph[0]) + 1.2f * bias * sine(ph[1]);
				// Coal: it bends to one side, so the two tones give their sum and their difference.
				const float g1 = 1.f + 5.f * p[2] * p[2], lean = 0.8f * p[2];
				y = toneDoor(on) * 0.8f * (tanhF(g1 * a + lean) - tanhF(lean)) * mix(1.2f, 0.9f, p[2]);
				y += p[2] * p[2] * 0.12f * s[0] * (0.5f + 0.5f * a) * n;
				if (kind == PHO_KEYS)
					next = 0;
				break;
			}
			case PHO_MODM: {
				ph[1] += w[3];
				if (ph[1] >= 1.f) {
					ph[1] -= std::floor(ph[1]);
					s[1] = rnd.next() > 0.f ? 1.f : 0.f;
					ph[2] = 0.25f * static_cast<float>(static_cast<int>(3.999f * u01()));
				}
				turn(0, (s[1] > 0.5f ? w[2] : w[0]) * sr);
				// TRAINING: four phases at once, a noise with a pitch, as the later ones do.
				const float q = p[4];
				y = toneDoor(t < 0.75f * tl) * ((1.f - 0.5f * q) * sine(ph[0]) + 0.9f * q * sine(1.6822f * ph[0] * 1.f + ph[2]) * (0.6f + 0.4f * s[1]) + 0.5f * q * q * n);
				next = 0;
				break;
			}
			default: {
				if (due()) {
					const int coins = 1 + static_cast<int>(5.99f * p[3]);
					// A coin is a small free plate: three partials, no two coins the same.
					const float at = 4100.f * tuneBy(24.f) * std::exp2(0.8f * hashNoise(pos * 7 + 3) * (0.3f + p[2]));
					static const float r[3] = {1.f, 1.73f, 2.33f};
					for (int i = 0; i < 2; i++)
						ring((2 * pos + i) % 6, at * r[i + (pos & 1)], tl * (0.6f + 0.8f * u01()), 0.45f * w[5]);
					e[1] = w[5];
					// It spins down: each touch sooner than the last.
					w[5] *= 0.55f + 0.42f * p[2];
					pos++;
					const bool gone = w[5] < 0.12f;
					s[1] += gone ? 1.f : 0.f;
					if (gone)
						w[5] = 0.8f;
					next = s[1] < static_cast<float>(coins) ? (gone ? secs(0.02f + 0.03f * u01()) : secs(0.034f * w[5])) : 0;
				}
				y = rings() + 0.45f * e[1] * f[0].hp;
				// What the box tells the exchange: 1700 + 2200 Hz, in short bursts.
				const bool on = p[4] > 0.02f && t < 0.19f && std::fmod(t, 0.066f) < 0.033f;
				s[0] += 1500.f * dt * ((on ? 1.f : 0.f) - s[0]);
				turn(0, 1700.f * tuneBy(24.f));
				turn(1, 2200.f * tuneBy(24.f));
				y += 0.45f * p[4] * s[0] * (sine(ph[0]) + sine(ph[1]));
				e[0] = p[4] > 0.02f && t < 0.2f ? 1.f : 0.f;
			}
		}
		e[1] *= k[1];
		e[2] *= k[2];
		hits = next > 0 ? 1 : 0;
		if (p[5] > 0.005f) {
			f[2].run(y);
			f[3].run(f[2].hp);
			y = mix(y, 1.25f * tanhF(1.6f * f[3].lp), p[5]);
		}
		return amp * y;
	}
#endif
