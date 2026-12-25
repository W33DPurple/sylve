// FORÊT — the Elektron Machinedrum (SPS-1, 2001), its TRX family. Read INSIDE
// boites::Voice (Boites.hpp).
// Source [MD]: Elektron's Machinedrum user manual, OS 1.63, appendix A "Machine reference": the
// machines of each family, every parameter and what it does. TRX "is inspired by classic analogue
// drum machine synthesis ... not ... any specific existing drum machine". The machine is digital and
// its code closed: every frequency, time and law below is (est.); the structure and the knobs are the
// manual's. Its TRX-RS, CB, MA, CL, XC are left out (3 controls, or voices FORÊT has many of).
//   MD BD   PTCH DEC RAMP RDEC STRT NOIS HARM CLIP      MD B2   PTCH DEC RAMP HOLD TICK NOIS DIRT DIST
//   MD SD   PTCH DEC BUMP BENV SNAP TONE TUNE CLIP      MD XT   PTCH DEC RAMP RDEC DAMP DIST DTYP
//   MD CP   CLPY TONE HARD RICH RATE ROOM RSIZ RTUN     MD CH/OH  GAP DEC HPF LPF MTAL
//   MD CY   RICH DEC TOP TTUN SIZE PEAK
#define BOITE_MD_TRX(X) \
	X(MD_BD, "MD BD", V_KICK, 48.f, 18.f, 1.f, ("TUNE", "DECAY", "CLIP", "RAMP", "RAMP DEC", "START", "NOISE", "HARM", "", ""), \
	  (0.5f, 0.45f, 0.25f, 0.6f, 0.35f, 0.4f, 0.15f, 0.2f, 0.5f, 0.5f), "MACHINEDRUM TRX-BD (Elektron; press = CLIP)") \
	X(MD_B2, "MD B2", V_KICK, 45.f, 18.f, 1.f, ("TUNE", "DECAY", "DIST", "RAMP", "HOLD", "TICK", "NOISE", "DIRT", "", ""), \
	  (0.5f, 0.42f, 0.45f, 0.65f, 0.3f, 0.5f, 0.1f, 0.25f, 0.5f, 0.5f), "MACHINEDRUM TRX-B2 (Elektron, hard; press = DIST)") \
	X(MD_SD, "MD SD", V_SNARE, 190.f, 18.f, 1.f, ("TUNE", "DECAY", "SNAP", "BUMP", "BUMP ENV", "TONE", "DETUNE", "CLIP", "", ""), \
	  (0.5f, 0.45f, 0.6f, 0.4f, 0.35f, 0.5f, 0.5f, 0.15f, 0.5f, 0.5f), "MACHINEDRUM TRX-SD (Elektron; press = SNAP)") \
	X(MD_XT, "MD XT", V_TOM, 105.f, 24.f, 1.f, ("TUNE", "DECAY", "DIST", "RAMP", "RAMP DEC", "DAMP", "HARDNESS", "", "", ""), \
	  (0.5f, 0.5f, 0.2f, 0.4f, 0.5f, 0.25f, 0.4f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM TRX-XT (Elektron, tom; press = DIST)") \
	X(MD_CP, "MD CP", V_CLAP, 0.f, 0.f, 1.f, ("TONE", "ROOM SIZ", "ROOM", "CLAPPY", "RATE", "HARD", "RICH", "ROOM TUN", "", ""), \
	  (0.5f, 0.45f, 0.45f, 0.45f, 0.5f, 0.3f, 0.35f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM TRX-CP (Elektron; press = ROOM)") \
	X(MD_CH, "MD CH", V_CH, 0.f, 0.f, 1.f, ("GAP", "DECAY", "METAL", "HPF", "LPF", "", "", "", "", ""), \
	  (0.5f, 0.45f, 0.4f, 0.6f, 0.8f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM TRX-CH (Elektron; press = METAL)") \
	X(MD_OH, "MD OH", V_OH, 0.f, 0.f, 1.f, ("GAP", "DECAY", "METAL", "HPF", "LPF", "", "", "", "", ""), \
	  (0.5f, 0.45f, 0.4f, 0.55f, 0.8f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM TRX-OH (Elektron; press = METAL)") \
	X(MD_CY, "MD CY", V_CYMBAL, 0.f, 0.f, 1.f, ("SIZE", "DECAY", "TOP", "RICH", "TOP TUNE", "PEAK", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM TRX-CY (Elektron; press = TOP)")
#ifdef BOITES_CORPS
	void startTrx() {
		e[0] = e[1] = e[2] = 1.f;
		if (kind == MD_CP) {
			hits = 2 + static_cast<int>(5.f * p[3] + 0.5f);
			next = 0;
			e[0] = e[1] = e[2] = 0.f;
		}
		if (kind == MD_BD)
			ph[0] = 0.12f * p[5];  // STRT: the wave starts nearer its top
	}
	void tickTrx() {
		switch (kind) {
			case MD_BD:
				k[0] = fall(expo(0.08f, 5.f, p[1]));
				k[1] = fall(expo(0.02f, 1.2f, p[4]));
				k[2] = fall(0.05f);
				f[0].set(5000.f, 0.7f, sr);
				break;
			case MD_B2:
				k[0] = fall(expo(0.08f, 5.f, p[1]));
				k[1] = fall(0.11f);
				k[2] = fall(0.07f);
				w[0] = 0.45f * p[4] * p[4];               // HOLD, seconds
				w[1] = std::exp2(11.f - 9.8f * p[7]);     // DIRT: the levels, 12 bits .. 2
				f[0].set(7000.f, 0.7f, sr);
				break;
			case MD_SD:
				k[0] = fall(expo(0.05f, 1.f, p[1]));
				k[1] = fall(expo(0.01f, 0.4f, p[4]));
				k[2] = fall(expo(0.06f, 1.4f, p[1]));
				w[0] = expo(1.15f, 2.6f, p[6]);           // DETUNE: the second oscillator (1.73 at the middle)
				f[0].set(expo(500.f, 6000.f, p[5]), 0.7f, sr);
				f[1].set(expo(3500.f, 16000.f, p[5]), 0.7f, sr);
				break;
			case MD_XT:
				k[0] = fall(expo(0.08f, 3.5f, p[1]));
				k[1] = fall(expo(0.02f, 1.2f, p[4]));
				k[2] = fall(0.05f);
				break;
			case MD_CP:
				k[0] = fall(0.022f);
				k[1] = fall(0.12f);
				k[2] = fall(expo(0.08f, 1.8f, p[1]));
				f[0].set(1250.f * tuneBy(24.f), 2.2f, sr);
				f[1].set(expo(500.f, 5000.f, p[7]), 1.1f, sr);
				f[2].set(3100.f * tuneBy(24.f), 3.f, sr);
				break;
			default: {  // the hats and the cymbal
				bool cy = kind == MD_CY;
				static const float r[6] = {1.f, 1.483f, 1.8f, 2.546f, 2.63f, 3.897f};
				// GAP: how far apart the plates are: their partials spread (est.); SIZE: all lower.
				float base = cy ? 290.f * std::exp2(1.f - 2.f * p[0] + pitch) : 330.f * std::exp2(pitch);
				float gap = cy ? 1.f : expo(0.62f, 1.6f, p[0]);
				for (int i = 0; i < 6; i++)
					w[i] = base * std::pow(r[i], gap) / sr;
				if (cy) {
					f[0].set(7200.f * std::exp2(1.6f * p[4] - 0.8f), 2.5f, sr);
					f[1].set(3400.f, 1.2f, sr);
					f[2].set(expo(2600.f, 1100.f, p[0]), 0.7f, sr);
					k[0] = fall(expo(0.2f, 5.f, p[1]));
					k[1] = fall(0.6f * expo(0.2f, 5.f, p[1]));
				}
				else {
					f[0].set(expo(1200.f, 12000.f, p[3]), 0.9f, sr);
					f[1].set(expo(2500.f, 18000.f, p[4]), 0.8f, sr);
					k[0] = fall(kind == MD_CH ? expo(0.02f, 0.3f, p[1]) : expo(0.12f, 3.f, p[1]));
					k[1] = 0.f;
				}
				k[2] = fall(0.05f);
			}
		}
	}
	float runTrx() {
		float amp = 0.25f + 0.75f * vel, y = 0.f;
		switch (kind) {
			case MD_BD: {
				turn(0, hz * fexp2(4.5f * p[3] * p[3] * e[1]));
				float h = p[7];
				float o = sine(ph[0] + 0.1f * h * sine(ph[0])) + 0.45f * h * h * sine(3.f * ph[0]);
				y = e[0] * o;
				f[0].run(white());
				y += 1.1f * p[6] * e[2] * f[0].lp + 0.9f * p[5] * vel * peak(0.0011f);
				float g = 1.f + 9.f * p[2] * p[2];
				y = mix(y, clipF(0.68f * g * y), sat01(3.f * p[2]));
				break;
			}
			case MD_B2: {
				turn(0, hz * fexp2(5.f * p[3] * p[3] * e[1]));
				y = e[0] * sine(ph[0]);
				f[0].run(white());
				y += 1.1f * p[6] * e[2] * f[0].lp;
				y = drive(y + 0.12f * p[2] * p[2] * y * y, p[2], 24.f);
				if (p[7] > 0.01f)
					y = std::floor(y * w[1] + 0.5f) / w[1];
				y += 1.4f * p[5] * vel * peak(0.001f);
				if (age * dt < w[0])
					e[0] = 1.f;
				break;
			}
			case MD_SD: {
				float fr = hz * fexp2(2.5f * p[3] * p[3] * e[1]);
				turn(0, fr);
				turn(1, fr * w[0]);
				y = 0.62f * e[0] * (sine(ph[0]) + 0.7f * sine(ph[1]));
				f[0].run(white());
				f[1].run(f[0].hp);
				y += 0.85f * p[2] * e[2] * f[1].lp + 0.5f * p[2] * vel * peak(0.0005f);
				y = mix(y, clipF(0.68f * (1.f + 7.f * p[7] * p[7]) * y), sat01(3.f * p[7]));
				break;
			}
			case MD_XT: {
				turn(0, hz * fexp2(3.f * p[3] * p[3] * e[1]));
				y = sine(ph[0]) * e[0] * mix(1.f, e[2] + 0.12f * (1.f - p[5]), p[5]) + 0.35f * vel * peak(0.0009f);
				float g = 1.f + 14.f * p[2] * p[2];
				y = mix(tanhF(g * y) * mix(1.313f, 1.f, sat01((g - 1.f) * 0.33f)), clipF(0.68f * g * y), p[6]);
				break;
			}
			case MD_CP: {
				if (hits > 0 && --next <= 0) {
					hits--;
					next = static_cast<int>(expo(0.024f, 0.0045f, p[4]) * sr);
					e[0] = 1.f;
					if (!hits)
						e[1] = e[2] = 1.f;
				}
				float n = white();
				f[0].run(n);
				f[1].run(n);
				f[2].run(n);
				float dry = 0.9f * f[0].bp + 1.2f * p[6] * f[2].bp;
				y = 1.3f * dry * (e[0] + 0.7f * e[1]);
				y = mix(y, clipF((1.f + 5.f * p[5]) * y), p[5]);
				y += 1.1f * p[2] * e[2] * f[1].bp;
				if (hits)
					e[2] = 0.f;
				break;
			}
			default: {
				float m = 0.f, q[6];
				for (int i = 0; i < 6; i++) {
					ph[i] += w[i];
					ph[i] -= ph[i] >= 1.f ? 1.f : 0.f;
					q[i] = square(ph[i], w[i]);
					m += q[i];
				}
				float ring = q[0] * q[3] + q[1] * q[4] + q[2] * q[5];  // the extra metal: pairs multiplied
				if (kind == MD_CY) {
					float x = 0.3f * m + 0.5f * p[3] * (ring + 0.8f * white());
					f[0].run(x);
					f[1].run(x);
					y = 0.5f * f[1].bp * e[0] + 1.6f * p[2] * f[0].bp * e[1] + 1.8f * p[5] * e[2] * f[0].hp;
					f[2].run(y);
					y = f[2].hp;
				}
				else {
					f[0].run(0.3f * mix(m, 1.7f * ring + 0.6f * m, p[2]) + 0.25f * white());
					f[1].run(f[0].hp);
					y = f[1].lp * (e[0] + 0.35f * e[2]);
				}
			}
		}
		for (int i = 0; i < 3; i++)
			e[i] *= k[i];
		return amp * y;
	}
#endif
