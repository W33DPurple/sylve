// FORÊT — the Erica Synths Perkons HD-01 (lot 2512). Read INSIDE boites::Voice (Boites.hpp).
// Source [PK]: Sound On Sound's review of the HD-01: voices 1 and 2 have "wave folding, wavetable and FM"; the modes
// change the transient, the wavetable, "the FM waveforms"; voice 3 has noise, ratcheting, FM and Karplus-Strong;
// voice 4 kinds of noise and closed, open and ride models; every voice then goes through an analogue filter,
// low, band or high pass, WITHOUT resonance, and an analogue overdrive; at the end of DECAY the VCA stays
// open and the voice drones. Three modes an algorithm (MODE here). Erica's manual could not be read: which
// knob does what inside an algorithm is (est.), as every frequency, time and law.
// [KS] K. Karplus, A. Strong, "Digital Synthesis of Plucked-String and Drum Timbres", Computer Music Journal
// 7:2, 1983: a delay fed back through the mean of two samples; its sign drawn at random makes a drum.
// The drone lasts 8 s here (as the PULSAR-23's HOLD), then falls: a track always comes to rest.
#define PK_BAS "MODE", "CUTOFF", "FILTER", "DRIVE", "", ""
#define BOITE_PERKONS(X) \
	X(PK_FOLD, "PK FOLD", V_KICK, 46.2493f, 24.f, 1.f, ("TUNE", "DECAY", "FOLD", "SWEEP", PK_BAS), \
	  (0.5f, 0.5f, 0.35f, 0.5f, 0.5f, 0.75f, 0.f, 0.3f, 0.5f, 0.5f), "PERKONS FOLD (Erica Synths, folded kick; press = FOLD)") \
	X(PK_WAVE, "PK WAVE", V_TOM, 110.f, 30.f, 1.f, ("TUNE", "DECAY", "SCAN", "SCAN ENV", PK_BAS), \
	  (0.5f, 0.45f, 0.35f, 0.7f, 0.5f, 0.7f, 0.f, 0.25f, 0.5f, 0.5f), "PERKONS WAVE (Erica Synths, wavetable; press = SCAN)") \
	X(PK_FM, "PK FM", V_FX, 130.8128f, 36.f, 1.f, ("TUNE", "DECAY", "FM AMT", "RATIO", PK_BAS), \
	  (0.5f, 0.45f, 0.45f, 0.4f, 0.2f, 0.8f, 0.f, 0.25f, 0.5f, 0.5f), "PERKONS FM (Erica Synths, DECAY at the end = a drone; press = FM)") \
	X(PK_RTCH, "PK RATCH", V_CLAP, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "RATE", "COUNT", PK_BAS), \
	  (0.5f, 0.35f, 0.4f, 0.45f, 0.2f, 0.62f, 0.55f, 0.3f, 0.5f, 0.5f), "PERKONS RATCHET (Erica Synths, noise in bursts; press = RATE)") \
	X(PK_STR, "PK PLUCK", V_TONAL, 220.f, 24.f, 1.f, ("TUNE", "DECAY", "BRIGHT", "HARD", PK_BAS), \
	  (0.5f, 0.5f, 0.6f, 0.6f, 0.2f, 0.85f, 0.f, 0.15f, 0.5f, 0.5f), "PERKONS PLUCK (Erica Synths, Karplus-Strong; press = BRIGHT)") \
	X(PK_HAT, "PK HAT", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "GRIT", "SNAP", PK_BAS), \
	  (0.5f, 0.35f, 0.3f, 0.4f, 0.5f, 0.7f, 0.9f, 0.2f, 0.5f, 0.5f), "PERKONS HAT (Erica Synths, three noises; press = GRIT)") \
	X(PK_RIDE, "PK RIDE", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "PING", "SPREAD", PK_BAS), \
	  (0.5f, 0.5f, 0.5f, 0.45f, 0.2f, 0.55f, 0.85f, 0.2f, 0.5f, 0.5f), "PERKONS RIDE (Erica Synths; press = PING)")
#ifdef BOITES_CORPS
	int pkMode() const { return stepAt(3, p[4]); }
	void startPerkons() {
		e[0] = e[1] = e[2] = 1.f;
		s[0] = s[1] = s[3] = 0.f;
		w[5] = 1.7f;
		next = 0;
		hits = 0;
		if (kind == PK_RTCH) {
			hits = 1 + static_cast<int>(15.f * p[3] * p[3] + 0.5f);
			e[0] = 0.f;
		}
		if (kind == PK_STR) {
			for (float& x : line)
				x = 0.f;
			pos = 0;
		}
	}
	void tickPerkons() {
		const float d = p[1];
		const bool drone = d > 0.98f && age * dt < 8.f;
		switch (kind) {
			case PK_FOLD:
				k[0] = fall(expo(0.08f, 5.f, d));
				k[1] = fall(0.09f);
				k[2] = fall(0.03f);
				w[0] = 0.25f + 1.6f * p[2] * p[2];
				w[1] = 4.2f * p[3] * p[3];
				break;
			case PK_WAVE:
				k[0] = fall(expo(0.06f, 5.f, d));
				k[1] = fall(expo(0.06f, 1.5f, d));
				k[2] = fall(0.06f);
				w[0] = 2.f * p[3] - 1.f;
				break;
			case PK_FM: {
				// Whole and half ratios: the sound keeps its note.
				static const float r[9] = {0.5f, 1.f, 1.5f, 2.f, 3.f, 4.f, 5.f, 7.f, 11.f};
				k[0] = fall(expo(0.06f, 5.f, d));
				k[1] = fall(expo(0.04f, 2.f, d));
				k[2] = 0.f;
				w[0] = r[stepAt(9, p[3])];
				w[1] = 1.5f * p[2] * p[2];
				break;
			}
			case PK_RTCH:
				w[0] = expo(0.09f, 0.0035f, p[2]) * sr;  // from a roll to a buzz
				w[1] = fall(expo(0.02f, 1.4f, d));
				k[0] = hits > 0 ? fall(1.6f * w[0] * dt) : w[1];
				k[1] = k[2] = 0.f;
				f[1].set(1300.f * tuneBy(36.f), pkMode() == 2 ? 9.f : 1.1f, sr);
				break;
			case PK_STR: {
				k[0] = k[1] = 0.f;
				k[2] = fall(0.02f);
				float len = sr / hz;
				len = len > 2040.f ? 2040.f : (len < 4.f ? 4.f : len);
				// The mean of two samples weighs the high ones; its delay comes off the string.
				w[2] = 0.5f - 0.48f * p[2] * std::sqrt(p[2]);
				w[0] = len - std::atan2(w[2] * sine(1.f / len), 1.f - w[2] + w[2] * sine(1.f / len + 0.25f)) * len / kTau;
				float loop = std::exp(-6.9077553f * len / (expo(0.06f, 9.f, d) * sr));
				w[1] = drone ? 1.f : loop;
				f[1].set(expo(700.f, 14000.f, p[3]), 0.7f, sr);
				w[3] = 3.f * expo(700.f, 14000.f, p[3]) * dt < 1.f ? 1.f / std::sqrt(expo(700.f, 14000.f, p[3]) * dt * 3.f) : 1.f;
				break;
			}
			case PK_HAT:
				k[0] = fall(expo(0.02f, 2.f, d));
				k[1] = fall(expo(0.004f, 0.05f, p[3]));
				k[2] = 0.f;
				w[6] = tuneBy(30.f);
				break;
			default:
				k[0] = fall(expo(0.2f, 7.f, d));
				k[1] = fall(expo(0.1f, 2.5f, d));
				k[2] = fall(0.015f);
				w[6] = tuneBy(24.f);
		}
		if (drone && kind != PK_RTCH)
			k[0] = 1.f, k[1] = kind == PK_FM ? 1.f : k[1];
		f[0].set(expo(60.f, 16000.f, p[5]), 0.75f, sr);
	}
	/// The three wavetables, computed: 0 the plain waves, 1 a formant that climbs, 2 a sine in stairs.
	float pkTable(int mode, float at, float q, float d) const {
		if (mode == 0)
			return arBlend(at, 6, q, d);
		if (mode == 1) {
			float r = 1.f + 11.f * at * at, i = 1.f - q;
			return 1.25f * i * sine(q * r) * (q < 0.04f ? 25.f * q : 1.f) + 0.45f * (1.f - at) * sine(q);
		}
		float n = expo(40.f, 3.f, at), c = std::floor(q * n), t = q * n - c, edge = d * n;
		float a = sine((c + 0.5f) / n), b = sine((c + 1.5f) / n);
		return t > 1.f - edge ? a + (b - a) * (t - 1.f + edge) / edge : a;
	}
	float runPerkons() {
		float y = 0.f;
		const int mode = pkMode();
		switch (kind) {
			case PK_FOLD: {
				turn(0, hz * fexp2(w[1] * e[1]));
				float o = sine(ph[0]) * (0.35f + 0.65f * e[0]);
				y = sine(w[0] * o) * e[0];
				// MODE: the transient. A click, a brush of noise, a knock.
				float t = mode == 0 ? (age * dt < 0.001f ? 0.9f : 0.f) : mode == 1 ? 0.8f * white() * e[2] : 0.9f * sine(ph[1]) * e[2];
				if (mode == 2)
					turn(1, 900.f * (0.4f + 0.6f * e[2]));
				y += 1.1f * vel * t;
				break;
			}
			case PK_WAVE:
				turn(0, hz * fexp2(0.7f * e[2]));
				y = pkTable(mode, sat01(p[2] + w[0] * e[1]), ph[0], hz * dt) * e[0];
				break;
			case PK_FM: {
				turn(0, hz);
				turn(1, hz * w[0]);
				float q = mode == 0 ? sine(ph[1]) : mode == 1 ? 0.8f * square(ph[1], hz * w[0] * dt) : 0.0f;
				if (mode == 2) {  // the modulator bent by itself: nearly noise at the end
					q = sine(ph[1] + 0.32f * p[2] * s[0]);
					s[0] = q;
				}
				y = sine(ph[0] + w[1] * (0.2f + 0.8f * e[1]) * q) * e[0];
				break;
			}
			case PK_RTCH: {
				if (hits > 0 && --next <= 0) {
					hits--;
					next = static_cast<int>(w[0]);
					e[0] = 1.f;
					k[0] = hits > 0 ? fall(1.6f * w[0] * dt) : w[1];
				}
				// MODE: white, crackle, a noise that rings.
				float n = mode == 1 ? (rnd.next() > 1.f - 9000.f * dt ? 3.4f * rnd.next() * std::sqrt(sr / 48000.f) : 0.f) : white();
				f[1].run(n * e[0]);
				y = mode == 2 ? 0.55f * f[1].bp : 0.9f * (f[1].bp + 0.4f * f[1].hp);
				break;
			}
			case PK_STR: {
				f[1].run(white());
				float in = age * hz < sr ? 0.75f * w[3] * f[1].lp : 0.f;  // one turn of the string filled
				float at = static_cast<float>(pos) - w[0];
				at += at < 0.f ? 2048.f : 0.f;
				int i = static_cast<int>(at);
				float t = at - static_cast<float>(i);
				float a = line[i & 2047] + (line[(i + 1) & 2047] - line[i & 2047]) * t;
				float x = a + (s[0] - a) * w[2];
				s[0] = a;
				if (mode == 1 && rnd.next() > 0.f)  // [KS] the drum: the sign at random
					x = -x;
				if (mode == 2)  // a bar: the string bent by a second one a fifth and a comma up (est.)
					turn(0, 1.51f * hz), x *= 0.82f + 0.18f * sine(ph[0]);
				line[pos] = in + w[1] * x;
				pos = (pos + 1) & 2047;
				y = 1.1f * a + 0.5f * in;
				s[1] = std::fabs(a) > s[1] ? std::fabs(a) : s[1] * (1.f - 8.f * dt);
				e[0] = s[1] < 1e-4f && age * hz > 2.f * sr ? 0.f : 1.f;
				k[0] = 1.f;
				break;
			}
			case PK_HAT: {
				float n;
				if (mode == 0)
					n = 0.8f * white();
				else if (mode == 1) {
					static const float r[6] = {317.f, 465.f, 611.f, 823.f, 1091.f, 1447.f};
					n = 0.f;
					for (int i = 0; i < 6; i++) {
						turn(i, 1.9f * r[i] * w[6]);
						n += square(ph[i], 1.9f * r[i] * w[6] * dt);
					}
					n *= 0.3f;
				}
				else
					n = 0.8f * reg.run(9000.f * w[6], sr);
				if (mode == 0) {  // TUNE moves the white noise's clock
					s[0] += 15000.f * w[6] * dt;
					if (s[0] >= 1.f)
						s[0] -= std::floor(s[0]), s[1] = n;
					n = s[1];
				}
				if (p[2] > 0.f) {  // GRIT: the noise torn in grains, 1100 a second, more than half of them silent
					s[3] += 1100.f * w[6] * dt;
					if (s[3] >= 1.f)
						s[3] -= std::floor(s[3]), w[5] = rnd.next() > 0.1f ? 1.7f : 0.f;
					n *= mix(1.f, w[5], p[2]);
				}
				y = n * (e[0] + 1.6f * p[3] * e[1]);
				break;
			}
			default: {
				static const float r[3] = {547.f, 811.f, 1193.f};
				for (int i = 0; i < 3; i++) {
					float c = r[i] * w[6] * (1.f + 0.9f * p[3] * i);
					turn(i, c);
					turn(3 + i, c * (mode == 0 ? 1.414f : mode == 1 ? 2.76f : 0.717f));
					y += sine(ph[i] + (0.25f + 0.65f * e[1]) * sine(ph[3 + i] + 0.2f * y));
				}
				y = 0.3f * y * e[0] * (0.4f + 0.6f * (1.f - 0.6f * p[2])) + 0.16f * white() * e[0] + p[2] * (0.45f * sine(2.f * ph[0]) * e[1] + 0.9f * e[2] * white());
			}
		}
		// The analogue part: the filter, FILTER from low to band to high pass, then the overdrive.
		f[0].run(y);
		float m2 = 2.f * p[6];
		y = m2 < 1.f ? mix(f[0].lp, 1.4f * f[0].bp, m2) : mix(1.4f * f[0].bp, f[0].hp, m2 - 1.f);
		y = drive(1.15f * y, p[7], 22.f);
		for (int i = 0; i < 3; i++)
			e[i] *= k[i];
		return (0.25f + 0.75f * vel) * y;
	}
#endif
