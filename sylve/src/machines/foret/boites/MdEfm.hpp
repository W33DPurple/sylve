// FORÊT — the Elektron Machinedrum, its EFM family. Read INSIDE boites::Voice (Boites.hpp).
// Source [MD] (MdTrx.hpp): "Elektron's 'Enhanced Feedback Modulation' algorithms ... from realistic
// acoustic drums to wild, chaotic effects"; the parameters below are the manual's, machine by machine:
//   EFM BD  PTCH DEC RAMP RDEC MOD MFRQ MDEC MFB        EFM SD  PTCH DEC NOISE NDEC MOD MFRQ MDEC HPF
//   EFM XT  PTCH DEC RAMP RDEC MOD MFRQ MDEC CLIC       EFM CP  PTCH DEC CLPS CDEC MOD MFRQ MDEC HPF
//   EFM RS  PTCH DEC MOD HPF SNAR SPTC SDEC SMOD        EFM CB  PTCH DEC SNAP FB MOD MFRQ MDEC
//   EFM HH  PTCH DEC TREM TFRQ MOD MFRQ MDEC FB         EFM CY  PTCH DEC FB HPF MOD MFRQ MDEC
// (est.): the algorithm (a sine that modulates the phase of another, the feedback on the modulator, or on the
// carrier where the manual writes FB alone), the reach of MOD (1.8 turns), MFRQ as a ratio (1/4 .. 16) so
// that TUNE carries the timbre, every time.
#define BOITE_MD_EFM(X) \
	X(EFM_BD, "EFM BD", V_KICK, 50.f, 18.f, 1.f, ("TUNE", "DECAY", "MOD", "RAMP", "RAMP DEC", "MOD FREQ", "MOD DEC", "MOD FB", "", ""), \
	  (0.5f, 0.45f, 0.45f, 0.55f, 0.35f, 0.42f, 0.3f, 0.2f, 0.5f, 0.5f), "MACHINEDRUM EFM-BD (Elektron, FM; press = MOD)") \
	X(EFM_SD, "EFM SD", V_SNARE, 200.f, 18.f, 1.f, ("TUNE", "DECAY", "MOD", "NOISE", "NOI DEC", "MOD FREQ", "MOD DEC", "HPF", "", ""), \
	  (0.5f, 0.4f, 0.4f, 0.6f, 0.45f, 0.58f, 0.35f, 0.25f, 0.5f, 0.5f), "MACHINEDRUM EFM-SD (Elektron, FM; press = MOD)") \
	X(EFM_XT, "EFM XT", V_TOM, 115.f, 24.f, 1.f, ("TUNE", "DECAY", "MOD", "RAMP", "RAMP DEC", "MOD FREQ", "MOD DEC", "CLICK", "", ""), \
	  (0.5f, 0.5f, 0.35f, 0.4f, 0.45f, 0.5f, 0.4f, 0.4f, 0.5f, 0.5f), "MACHINEDRUM EFM-XT (Elektron, FM tom; press = MOD)") \
	X(EFM_CP, "EFM CP", V_CLAP, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "MOD", "CLAPS", "CLAP DEC", "MOD FREQ", "MOD DEC", "HPF", "", ""), \
	  (0.5f, 0.45f, 0.65f, 0.4f, 0.4f, 0.42f, 0.7f, 0.3f, 0.5f, 0.5f), "MACHINEDRUM EFM-CP (Elektron, FM clap; press = MOD)") \
	X(EFM_RS, "EFM RS", V_RIM, 480.f, 24.f, 1.f, ("TUNE", "DECAY", "MOD", "HPF", "SNARE", "SNR TUNE", "SNR DEC", "SNR MOD", "", ""), \
	  (0.5f, 0.35f, 0.4f, 0.3f, 0.3f, 0.5f, 0.35f, 0.6f, 0.5f, 0.5f), "MACHINEDRUM EFM-RS (Elektron, FM rim shot; press = MOD)") \
	X(EFM_CB, "EFM CB", V_COWBELL, 560.f, 24.f, 1.f, ("TUNE", "DECAY", "MOD", "SNAP", "FEEDBACK", "MOD FREQ", "MOD DEC", "", "", ""), \
	  (0.5f, 0.45f, 0.4f, 0.4f, 0.45f, 0.45f, 0.6f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM EFM-CB (Elektron, FM cowbell; press = MOD)") \
	X(EFM_HH, "EFM HH", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "MOD", "TREMOLO", "TREM FRQ", "MOD FREQ", "MOD DEC", "FEEDBACK", "", ""), \
	  (0.5f, 0.4f, 0.6f, 0.f, 0.5f, 0.55f, 0.7f, 0.6f, 0.5f, 0.5f), "MACHINEDRUM EFM-HH (Elektron, FM hat; press = MOD)") \
	X(EFM_CY, "EFM CY", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "MOD", "HPF", "FEEDBACK", "MOD FREQ", "MOD DEC", "", "", ""), \
	  (0.5f, 0.5f, 0.55f, 0.45f, 0.5f, 0.58f, 0.7f, 0.5f, 0.5f, 0.5f), "MACHINEDRUM EFM-CY (Elektron, FM cymbal; press = MOD)")
#ifdef BOITES_CORPS
	void startEfm() {
		e[0] = e[1] = e[2] = 1.f;
		s[1] = s[2] = s[3] = 0.f;
		if (kind == EFM_CP) {
			hits = 1 + static_cast<int>(6.f * p[3] + 0.5f);
			next = 0;
			e[0] = 0.f;
		}
	}
	void tickEfm() {
		float d = p[1];
		w[1] = 1.8f * p[2] * p[2] * (0.4f + 0.6f * vel);  // the depth, in turns
		w[0] = expo(0.25f, 16.f, p[5]);
		k[1] = fall(expo(0.02f, 4.f, p[6]));
		switch (kind) {
			case EFM_BD: case EFM_XT:
				k[0] = fall(kind == EFM_BD ? expo(0.08f, 5.f, d) : expo(0.08f, 3.5f, d));
				k[2] = fall(expo(0.02f, 1.2f, p[4]));
				w[2] = kind == EFM_BD ? 0.45f * p[7] : 0.f;
				break;
			case EFM_SD:
				k[0] = fall(expo(0.04f, 1.f, d));
				k[2] = fall(expo(0.03f, 1.5f, p[4]));
				w[2] = 0.f;
				f[0].set(expo(20.f, 4000.f, p[7]), 0.7f, sr);
				f[1].set(1500.f, 0.7f, sr);
				break;
			case EFM_CP:
				w[3] = 900.f * tuneBy(24.f);
				k[0] = fall(hits ? expo(0.008f, 0.08f, p[4]) : expo(0.05f, 1.4f, d));
				k[2] = 0.f;
				f[0].set(expo(150.f, 5000.f, p[7]), 0.8f, sr);
				break;
			case EFM_RS:
				w[0] = 2.417f;
				w[2] = 0.f;
				k[0] = fall(expo(0.015f, 0.6f, d));
				k[1] = fall(0.7f * expo(0.015f, 0.6f, d));
				k[2] = fall(expo(0.03f, 1.2f, p[6]));
				w[3] = expo(90.f, 900.f, p[5]);
				f[0].set(expo(60.f, 5000.f, p[3]), 0.7f, sr);
				break;
			case EFM_CB:
				k[0] = fall(expo(0.05f, 2.f, d));
				k[2] = fall(0.03f);
				break;
			default:  // the hat and the cymbal: a carrier in the treble that feeds back until it is noise
				w[3] = (kind == EFM_HH ? 3400.f : 2100.f) * tuneBy(24.f);
				k[0] = fall(kind == EFM_HH ? expo(0.02f, 1.2f, d) : expo(0.2f, 6.f, d));
				k[2] = fall(0.04f);
				w[4] = expo(3.f, 400.f, p[4]);
				f[0].set(kind == EFM_HH ? 4200.f : expo(500.f, 9000.f, p[3]), 0.8f, sr);
		}
	}
	/// One pair: a modulator (its feedback `fb`) on a carrier that may hear itself (`self`).
	float efm(float car, float ratio, float depth, float fb, float self) {
		turn(1, car * ratio);
		float m = sine(ph[1] + 0.5f * fb * (s[1] + s[2]));
		s[2] = s[1];
		s[1] = m;
		turn(0, car);
		s[3] = sine(ph[0] + depth * m + self * s[3]);
		return s[3];
	}
	float runEfm() {
		float amp = 0.25f + 0.75f * vel, y = 0.f;
		switch (kind) {
			case EFM_BD: case EFM_XT: {
				bool bd = kind == EFM_BD;
				float r = p[3] * p[3];
				y = e[0] * efm(hz * fexp2((bd ? 4.5f : 3.f) * r * e[2]), w[0], w[1] * e[1], w[2], 0.f);
				y += (bd ? 0.4f : 1.2f * p[7]) * vel * peak(0.0008f);
				break;
			}
			case EFM_SD: {
				y = 0.8f * e[0] * efm(hz, w[0], w[1] * e[1], 0.f, 0.f);
				f[1].run(white());
				y += 1.1f * p[3] * e[2] * f[1].hp;
				f[0].run(y);
				y = f[0].hp;
				break;
			}
			case EFM_CP: {
				if (hits > 0 && --next <= 0) {
					hits--;
					next = static_cast<int>(0.0105f * sr);
					e[0] = 1.f;
					e[1] = 1.f;
					tick = 1;  // the last clap falls at its own speed at once
				}
				f[0].run(e[0] * efm(w[3] * (1.f + 0.3f * rnd.next()), w[0], 1.1f * w[1] * e[1], 0.5f, 0.15f));
				y = 1.2f * f[0].hp;
				break;
			}
			case EFM_RS: {
				y = e[0] * efm(hz, w[0], w[1] * e[1], 0.f, 0.f);
				turn(3, 7.13f * w[3]);
				turn(2, w[3] * (1.f + 5.f * p[7] * p[7] * sine(ph[3])));
				y += 0.9f * p[4] * e[2] * mix(sine(ph[2]), white(), 0.45f + 0.4f * p[7]);
				y += 0.5f * vel * peak(0.0005f);
				f[0].run(y);
				y = f[0].hp;
				break;
			}
			case EFM_CB:
				y = e[0] * efm(hz, w[0], w[1] * e[1] + 0.8f * p[3] * e[2], 0.f, 0.3f * p[4]);
				break;
			default: {
				float fb = kind == EFM_HH ? p[7] : p[4];
				float x = efm(w[3], w[0], w[1] * e[1], 0.9f * fb, 0.5f * fb * fb);
				y = x * (e[0] + 0.4f * e[2]);
				if (kind == EFM_HH) {
					ph[2] += w[4] * dt;
					ph[2] -= std::floor(ph[2]);
					y *= 1.f - p[3] * (0.5f - 0.5f * sine(ph[2] + 0.25f));
				}
				f[0].run(y);
				y = f[0].hp;
			}
		}
		for (int i = 0; i < 3; i++)
			e[i] *= k[i];
		return amp * y;
	}
#endif
