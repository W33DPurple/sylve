// FORÊT — the Elektron Analog Rytm (2014). Read INSIDE boites::Voice (Boites.hpp).
// Source [AR]: Elektron's Analog Rytm MKII user manual, OS 1.71, appendix D "Machines": each machine
// and what each of its parameters does; appendix A: a voice's overdrive sits before its filter (DRIVE
// here). The circuits are closed: every frequency, time and law is (est.).
//   BDHD  one oscillator, sine / asymmetric sine / triangle, a sweep of FIXED depth, SNP, TIC, HLD
//   BDCL  the same, the sweep's depth on a knob, a tick or a noise at the start (TRA)
//   BDFM  a second oscillator modulates the first; it has its own fall (FMD) and its own sweep (FMS)
//   BDPL  two oscillators in linear FM (type A), FM and ring modulation (type B)
//   BDSI  DUS "subtle tape-like static", CLK the oscillator's own soft click
//   BDSH  six waves: sine, asymmetric, triangle, "sinetooth", saw, square
//   SDHD SDCL SDFM SDNA   two oscillators at a fixed interval / detuned / in FM / noise through HPF, LPF, RES
//   RSHD RSCL  SYM: "the nonlinearity in the special rimshot circuit"       CPCL  RAT NUM RND CPD TON NOD NOL
//   BTCL XTCL  the toms        HHBA  six oscillators, a transient       HLAB  the six tuned one by one
//   OHCL  COL "the hardness of the imaginary metal alloy"               CYMT  ring-modulated oscillators
//   CYRD  sets of frequencies (TYP), a hit and a tail, three components    CBMT  two pulses, their widths
//   DUAL  two oscillators mixed, ringed, in FM, both       CHIP  an arpeggio of up to four notes, home computer
//   NOIS  white noise, a low pass swept, a high pass
// The waves and types that are switches on the machine glide here from one to the next. Left out:
// (BD and SD ACOUSTIC: Plus.hpp, lot 2512) CHCL, CHMT, OHMT, CYCL, CBCL, SY RAW, IMPULSE
// (close to one that is here).
#define BOITE_RYTM(X) \
	X(AR_BDHD, "AR BDHD", V_KICK, 48.f, 18.f, 1.f, ("TUNE", "DECAY", "DRIVE", "SNAP", "SWEEP T", "WAVE", "HOLD", "TICK", "", ""), \
	  (0.5f, 0.45f, 0.35f, 0.5f, 0.35f, 0.15f, 0.25f, 0.45f, 0.5f, 0.5f), "ANALOG RYTM BD HARD (Elektron; press = DRIVE)") \
	X(AR_BDCL, "AR BDCL", V_KICK, 50.f, 18.f, 1.f, ("TUNE", "DECAY", "DRIVE", "SWEEP D", "SWEEP T", "WAVE", "HOLD", "TRANSNT", "", ""), \
	  (0.5f, 0.5f, 0.15f, 0.45f, 0.4f, 0.f, 0.15f, 0.35f, 0.5f, 0.5f), "ANALOG RYTM BD CLASSIC (Elektron; press = DRIVE)") \
	X(AR_BDFM, "AR BDFM", V_KICK, 48.f, 18.f, 1.f, ("TUNE", "DECAY", "FM AMT", "FM TUNE", "SWEEP T", "FM DEC", "FM SWP T", "DRIVE", "", ""), \
	  (0.5f, 0.45f, 0.45f, 0.45f, 0.35f, 0.35f, 0.4f, 0.2f, 0.5f, 0.5f), "ANALOG RYTM BD FM (Elektron; press = FM)") \
	X(AR_BDPL, "AR BDPL", V_KICK, 52.f, 18.f, 1.f, ("TUNE", "DECAY", "MOD", "SWEEP D", "SWEEP T", "TYPE", "TICK", "DRIVE", "", ""), \
	  (0.5f, 0.42f, 0.5f, 0.45f, 0.35f, 0.f, 0.4f, 0.2f, 0.5f, 0.5f), "ANALOG RYTM BD PLASTIC (Elektron; press = MOD)") \
	X(AR_BDSI, "AR BDSI", V_KICK, 45.f, 18.f, 1.f, ("TUNE", "DECAY", "DUST", "SWEEP D", "SWEEP T", "HOLD", "CLICK", "DRIVE", "", ""), \
	  (0.5f, 0.55f, 0.25f, 0.4f, 0.45f, 0.2f, 0.35f, 0.1f, 0.5f, 0.5f), "ANALOG RYTM BD SILKY (Elektron; press = DUST)") \
	X(AR_BDSH, "AR BDSH", V_KICK, 46.f, 18.f, 1.f, ("TUNE", "DECAY", "DRIVE", "SWEEP D", "SWEEP T", "WAVE", "HOLD", "TICK", "", ""), \
	  (0.5f, 0.42f, 0.3f, 0.5f, 0.35f, 0.6f, 0.2f, 0.4f, 0.5f, 0.5f), "ANALOG RYTM BD SHARP (Elektron; press = DRIVE)") \
	X(AR_SDHD, "AR SDHD", V_SNARE, 190.f, 18.f, 1.f, ("TUNE", "DECAY", "NOISE", "SWEEP D", "SWEEP T", "TICK", "NOI DEC", "DRIVE", "", ""), \
	  (0.5f, 0.4f, 0.55f, 0.45f, 0.35f, 0.45f, 0.45f, 0.3f, 0.5f, 0.5f), "ANALOG RYTM SD HARD (Elektron; press = NOISE)") \
	X(AR_SDCL, "AR SDCL", V_SNARE, 180.f, 18.f, 1.f, ("TUNE", "DECAY", "NOISE", "DETUNE", "BALANCE", "SNAP", "NOI DEC", "DRIVE", "", ""), \
	  (0.5f, 0.4f, 0.55f, 0.5f, 0.4f, 0.5f, 0.45f, 0.15f, 0.5f, 0.5f), "ANALOG RYTM SD CLASSIC (Elektron; press = NOISE)") \
	X(AR_SDFM, "AR SDFM", V_SNARE, 200.f, 18.f, 1.f, ("TUNE", "DECAY", "FM AMT", "FM TUNE", "FM DEC", "NOISE", "NOI DEC", "DRIVE", "", ""), \
	  (0.5f, 0.4f, 0.45f, 0.6f, 0.4f, 0.5f, 0.45f, 0.15f, 0.5f, 0.5f), "ANALOG RYTM SD FM (Elektron; press = FM)") \
	X(AR_SDNA, "AR SDNA", V_SNARE, 195.f, 18.f, 1.f, ("TUNE", "NOI DEC", "NOISE", "BODY DEC", "HPF", "LPF", "RESO", "DRIVE", "", ""), \
	  (0.5f, 0.45f, 0.6f, 0.4f, 0.4f, 0.65f, 0.25f, 0.15f, 0.5f, 0.5f), "ANALOG RYTM SD NATURAL (Elektron; press = NOISE)") \
	X(AR_RSHD, "AR RSHD", V_RIM, 420.f, 24.f, 1.f, ("TUNE", "DECAY", "SYMMETRY", "SWEEP D", "SWEEP T", "TICK", "NOISE", "DRIVE", "", ""), \
	  (0.5f, 0.4f, 0.5f, 0.55f, 0.3f, 0.5f, 0.15f, 0.3f, 0.5f, 0.5f), "ANALOG RYTM RS HARD (Elektron; press = SYMMETRY)") \
	X(AR_RSCL, "AR RSCL", V_RIM, 455.f, 24.f, 1.f, ("TUNE", "DECAY", "SYMMETRY", "OSC 2", "BALANCE", "TICK", "NOISE", "DRIVE", "", ""), \
	  (0.5f, 0.3f, 0.35f, 0.6f, 0.5f, 0.4f, 0.1f, 0.15f, 0.5f, 0.5f), "ANALOG RYTM RS CLASSIC (Elektron; press = SYMMETRY)") \
	X(AR_CPCL, "AR CPCL", V_CLAP, 0.f, 0.f, 1.f, ("TONE", "NOI DEC", "NOISE", "NUMBER", "RATE", "RANDOM", "CLAP DEC", "DRIVE", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.45f, 0.5f, 0.2f, 0.35f, 0.2f, 0.5f, 0.5f), "ANALOG RYTM CP CLASSIC (Elektron; press = NOISE)") \
	X(AR_BTCL, "AR BTCL", V_TOM, 72.f, 24.f, 1.f, ("TUNE", "DECAY", "NOISE", "SWEEP D", "SNAP", "DRIVE", "", "", "", ""), \
	  (0.5f, 0.5f, 0.25f, 0.4f, 0.4f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f), "ANALOG RYTM BT CLASSIC (Elektron, bass tom; press = NOISE)") \
	X(AR_XTCL, "AR XTCL", V_TOM, 125.f, 24.f, 1.f, ("TUNE", "DECAY", "NOISE", "SWEEP D", "SWEEP T", "NOI TONE", "NOI DEC", "DRIVE", "", ""), \
	  (0.5f, 0.5f, 0.3f, 0.35f, 0.45f, 0.45f, 0.4f, 0.15f, 0.5f, 0.5f), "ANALOG RYTM XT CLASSIC (Elektron, tom; press = NOISE)") \
	X(AR_HHBA, "AR HHBA", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "TONE", "TRANS D", "DRIVE", "", "", "", "", ""), \
	  (0.5f, 0.4f, 0.55f, 0.35f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "ANALOG RYTM HH BASIC (Elektron; press = TONE)") \
	X(AR_OHCL, "AR OHCL", V_OH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "COLOR", "DRIVE", "", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "ANALOG RYTM OH CLASSIC (Elektron; press = COLOR)") \
	X(AR_HLAB, "AR HHLAB", V_METAL, 0.f, 0.f, 1.f, ("OSC 1", "DECAY", "OSC 2", "OSC 3", "OSC 4", "OSC 5", "OSC 6", "DRIVE", "", ""), \
	  (0.3f, 0.45f, 0.42f, 0.5f, 0.58f, 0.67f, 0.8f, 0.15f, 0.5f, 0.5f), "ANALOG RYTM HH LAB (Elektron, six oscillators; press = OSC 2)") \
	X(AR_CYMT, "AR CYMT", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "TONE", "TRANS D", "DRIVE", "", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.45f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "ANALOG RYTM CY METALLIC (Elektron, ring modulated; press = TONE)") \
	X(AR_CYRD, "AR CYRD", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "TYPE", "HIT DEC", "C1", "C2", "C3", "DRIVE", "", ""), \
	  (0.5f, 0.55f, 0.2f, 0.4f, 0.5f, 0.6f, 0.5f, 0.1f, 0.5f, 0.5f), "ANALOG RYTM CY RIDE (Elektron; press = TYPE)") \
	X(AR_CBMT, "AR CBMT", V_COWBELL, 540.f, 24.f, 1.f, ("TUNE", "DECAY", "DETUNE", "WIDTH 1", "WIDTH 2", "DRIVE", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.4f, 0.6f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f), "ANALOG RYTM CB METALLIC (Elektron; press = DETUNE)") \
	X(AR_DUAL, "AR DUAL", V_FX, 130.8128f, 36.f, 1.f, ("TUNE", "DECAY", "CONFIG", "BEND", "DETUNE", "DECAY 2", "BALANCE", "DRIVE", "", ""), \
	  (0.5f, 0.45f, 0.4f, 0.6f, 0.62f, 0.4f, 0.5f, 0.15f, 0.5f, 0.5f), "ANALOG RYTM SY DUAL VCO (Elektron: mix, ring, FM; press = CONFIG)") \
	X(AR_CHIP, "AR CHIP", V_FX, 261.6256f, 36.f, 1.f, ("TUNE", "DECAY", "WAVE", "SPEED", "NOTE 2", "NOTE 3", "NOTE 4", "DRIVE", "", ""), \
	  (0.5f, 0.4f, 0.4f, 0.5f, 0.75f, 0.648f, 0.5f, 0.1f, 0.5f, 0.5f), "ANALOG RYTM SY CHIP (Elektron, an arpeggio; press = WAVE)") \
	X(AR_NOIS, "AR NOISE", V_FX, 0.f, 0.f, 1.f, ("LPF", "DECAY", "SWEEP D", "SWEEP T", "RESO", "HPF", "ATTACK", "DRIVE", "", ""), \
	  (0.5f, 0.45f, 0.75f, 0.45f, 0.5f, 0.2f, 0.f, 0.2f, 0.5f, 0.5f), "ANALOG RYTM UT NOISE (Elektron; press = SWEEP)")
#ifdef BOITES_CORPS
	/// Wave `i`: 0 sine, 1 asymmetric sine, 2 triangle, 3 sinetooth, 4 saw, 5 square. All start at 0.
	static float arWave(int i, float p, float d) {
		switch (i) {
			case 0: return sine(p);
			case 1: return 0.86f * (sine(p) + 0.32f * sine(2.f * p));
			case 2: return tri(p);
			case 3: return 0.62f * (sine(p) + 0.75f * saw(p, d));
			case 4: return 0.8f * saw(p, d);
			default: return 0.75f * square(p, d);
		}
	}
	/// Between two waves: `x` 0 .. 1 over the first `n`.
	static float arBlend(float x, int n, float p, float d) {
		x *= static_cast<float>(n - 1);
		int i = static_cast<int>(x);
		i = i > n - 2 ? n - 2 : i;
		float a = arWave(i, p, d), t = x - static_cast<float>(i);
		return t > 0.f ? a + (arWave(i + 1, p, d) - a) * t : a;
	}
	/// The rimshot's circuit: one half of the wave is held back (SYM).
	static float arLean(float x, float sym) { return x > 0.f ? x : (1.f - 0.85f * sym) * tanhF((1.f + 5.f * sym) * x); }
	void startRytm() {
		e[0] = e[1] = e[2] = 1.f;
		s[4] = 0.f;
		if (kind == AR_CPCL) {
			hits = 1 + static_cast<int>(7.f * p[3] + 0.5f);
			next = 0;
			e[0] = e[1] = e[2] = 0.f;
		}
		if (kind == AR_NOIS && p[6] > 0.01f)
			e[0] = 1e-3f;
	}
	void tickRytm() {
		float d = p[1];
		auto swept = [&](float t) { return fall(expo(0.02f, 1.4f, t)); };
		switch (kind) {
			case AR_BDHD: case AR_BDCL: case AR_BDSH: case AR_BDSI:
				k[0] = fall(expo(0.08f, 5.f, d));
				k[1] = swept(p[4]);
				k[2] = fall(0.045f);
				w[0] = kind == AR_BDSI ? p[5] : p[6];
				w[0] = 0.5f * w[0] * w[0];  // HLD, seconds
				f[0].set(6000.f, 0.7f, sr);
				break;
			case AR_BDFM: case AR_SDFM:
				k[0] = fall(kind == AR_BDFM ? expo(0.08f, 5.f, d) : expo(0.05f, 1.f, d));
				w[0] = expo(0.3f, 12.f, p[3]);
				w[1] = 1.6f * p[2] * p[2];
				if (kind == AR_BDFM) {
					k[1] = swept(p[4]);
					k[2] = fall(expo(0.02f, 3.f, p[5]));
					w[2] = swept(p[6]);
				}
				else {
					k[1] = fall(expo(0.05f, 1.6f, p[6]));
					k[2] = fall(expo(0.02f, 1.5f, p[4]));
					f[1].set(1600.f, 0.7f, sr);
				}
				break;
			case AR_BDPL:
				k[0] = fall(expo(0.08f, 4.f, d));
				k[1] = swept(p[4]);
				k[2] = 0.f;
				break;
			case AR_SDHD: case AR_SDCL:
				k[0] = fall(expo(0.05f, 1.f, d));
				k[1] = kind == AR_SDHD ? swept(p[4]) : 0.f;
				k[2] = fall(expo(0.05f, 1.6f, p[6]));
				w[0] = kind == AR_SDHD ? 1.78f : expo(1.05f, 2.9f, p[3]);
				f[1].set(1500.f, 0.7f, sr);
				break;
			case AR_SDNA:
				k[0] = fall(expo(0.05f, 1.2f, p[3]));
				k[1] = 0.f;
				k[2] = fall(expo(0.05f, 2.f, d));
				f[0].set(expo(100.f, 6000.f, p[4]), 0.7f, sr);
				f[1].set(expo(900.f, 18000.f, p[5]), expo(0.6f, 9.f, p[6]), sr);
				break;
			case AR_RSHD: case AR_RSCL:
				k[0] = fall(expo(0.012f, 0.5f, d));
				k[1] = kind == AR_RSHD ? fall(expo(0.006f, 0.3f, p[4])) : 0.f;
				k[2] = fall(0.05f);
				w[0] = expo(1.1f, 6.f, p[3]);
				f[0].set(130.f, 0.7f, sr);
				f[1].set(2500.f, 0.7f, sr);
				break;
			case AR_CPCL:
				k[0] = fall(expo(0.006f, 0.07f, p[6]));
				k[1] = 0.f;
				k[2] = fall(expo(0.06f, 1.8f, d));
				f[0].set(1200.f * tuneBy(24.f), 2.4f, sr);
				f[1].set(600.f, 0.7f, sr);
				break;
			case AR_BTCL: case AR_XTCL:
				k[0] = fall(expo(0.1f, 3.5f, d));
				k[1] = kind == AR_XTCL ? swept(p[4]) : fall(0.16f);
				k[2] = fall(kind == AR_XTCL ? expo(0.03f, 1.6f, p[6]) : 0.35f * expo(0.1f, 3.5f, d));
				f[0].set(kind == AR_XTCL ? expo(250.f, 9000.f, p[5]) : 700.f, 0.8f, sr);
				w[0] = expo(0.0004f, 0.012f, p[4]);  // SNP: the length of the snap
				break;
			case AR_HHBA: case AR_OHCL: case AR_HLAB: {
				static const float r[6] = {1.f, 1.342f, 1.795f, 2.317f, 2.644f, 3.483f};
				static const int knob[6] = {0, 2, 3, 4, 5, 6};
				for (int i = 0; i < 6; i++)
					w[i] = (kind == AR_HLAB ? expo(110.f, 7000.f, p[knob[i]]) * std::exp2(pitch) : 385.f * r[i] * tuneBy(24.f)) / sr;
				float tone = kind == AR_HLAB ? 0.35f : p[2];
				f[0].set(expo(3200.f, 13000.f, tone), kind == AR_OHCL ? 0.8f + 5.f * p[2] * p[2] : 1.1f, sr);
				f[1].set(kind == AR_HLAB ? 300.f : expo(2200.f, 8000.f, tone), 0.7f, sr);
				k[0] = fall(kind == AR_HHBA ? expo(0.02f, 0.7f, d) : kind == AR_OHCL ? expo(0.1f, 3.f, d) : expo(0.03f, 3.f, d));
				k[1] = 0.f;
				k[2] = fall(kind == AR_HHBA ? expo(0.004f, 0.12f, p[3]) : 0.02f);
				break;
			}
			case AR_CYMT: {
				static const float r[6] = {1.f, 1.447f, 1.617f, 1.927f, 2.503f, 2.664f};
				for (int i = 0; i < 6; i++)
					w[i] = 620.f * r[i] * tuneBy(24.f) / sr;
				k[0] = fall(expo(0.2f, 6.f, d));
				k[1] = 0.f;
				k[2] = fall(expo(0.02f, 0.9f, p[3]));
				f[0].set(1500.f, 0.7f, sr);
				f[1].set(expo(3000.f, 13000.f, p[2]), 1.6f, sr);
				break;
			}
			case AR_CYRD: {
				// Two sets of frequencies (est.); TYPE goes from the first to the second.
				static const float a[6] = {1.f, 1.498f, 2.113f, 2.741f, 3.627f, 4.871f};
				static const float b[6] = {1.f, 1.262f, 1.587f, 2.246f, 2.997f, 3.779f};
				for (int i = 0; i < 6; i++)
					w[i] = 430.f * mix(a[i], b[i], p[2]) * tuneBy(24.f) / sr;
				k[0] = fall(expo(0.3f, 7.f, d));
				k[1] = 0.f;
				k[2] = fall(expo(0.02f, 0.8f, p[3]));
				f[0].set(1900.f * tuneBy(12.f), 2.2f, sr);
				f[1].set(4700.f * tuneBy(12.f), 2.2f, sr);
				f[2].set(8200.f, 0.8f, sr);
				break;
			}
			case AR_CBMT:
				w[0] = expo(1.02f, 2.2f, p[2]);
				k[0] = fall(expo(0.05f, 2.f, d));
				k[1] = 0.f;
				k[2] = fall(0.025f);
				f[0].set(2.2f * hz, 1.f, sr);
				break;
			case AR_DUAL:
				k[0] = fall(expo(0.05f, 5.f, d));
				k[1] = fall(0.12f);
				k[2] = fall(expo(0.03f, 5.f, p[5]));
				w[0] = std::exp2((p[4] - 0.5f) * 4.f);
				break;
			case AR_CHIP: {
				k[0] = fall(expo(0.04f, 4.f, d));
				k[1] = k[2] = 0.f;
				w[0] = expo(3.f, 240.f, p[3]);
				// Three notes of -24 .. 24 semitones; a note at 0 sends the arpeggio back to the first.
				int n = 1;
				for (int i = 0; i < 3; i++) {
					int semi = static_cast<int>(std::floor(48.f * p[4 + i] - 24.f + 0.5f));
					if (!semi)
						break;
					g[n++] = std::exp2(static_cast<float>(semi) / 12.f);
				}
				g[0] = 1.f;
				w[1] = static_cast<float>(n);
				break;
			}
			default: {  // NOIS
				k[0] = fall(expo(0.03f, 5.f, d));
				k[1] = swept(p[3]);
				k[2] = 0.f;
				w[0] = 1.f / (0.001f + 0.5f * p[6] * p[6]) / sr;
				float sweep = 2.f * p[2] - 1.f;
				f[0].set(expo(120.f, 16000.f, p[0]) * std::exp2(pitch) * fexp2(5.f * sweep * std::fabs(sweep) * e[1]), expo(0.6f, 16.f, p[4]), sr);
				f[1].set(expo(20.f, 7000.f, p[5]), 0.7f, sr);
			}
		}
	}
	float runRytm() {
		float amp = 0.25f + 0.75f * vel, y = 0.f, dr = 0.f;
		float tk = 0.f;  // the tick and the snap: over the overdrive, which would swallow them (est.)
		switch (kind) {
			case AR_BDHD: case AR_BDCL: case AR_BDSH: case AR_BDSI: {
				bool hd = kind == AR_BDHD, si = kind == AR_BDSI;
				float depth = hd ? 3.2f : 5.f * p[3] * p[3];
				float fr = hz * fexp2(depth * e[1]);
				turn(0, fr);
				float x = si ? sine(ph[0]) : arBlend(p[5], kind == AR_BDSH ? 6 : 3, ph[0], fr * dt);
				y = x * e[0];
				if (age * dt < w[0])
					e[0] = 1.f;
				dr = si ? p[7] : p[2];
				if (si) {
					// The static of a tape: rare grains, and a breath under them.
					float r = 0.5f + 0.5f * rnd.next();
					s[4] += r < 260.f * p[2] * dt ? 1.6f * rnd.next() : 0.f;
					s[4] *= 1.f - 5000.f * dt;
					y += p[2] * (s[4] + 0.1f * white()) * (0.25f * e[0] + 0.75f * e[1]);
					tk = 0.8f * p[6] * vel * peak(0.0035f);  // the oscillator's own click: soft
				}
				else if (kind == AR_BDCL) {
					// TRA: a tick in its first half, a noise in its second.
					float t = 2.f * p[7];
					tk = 1.4f * (t < 1.f ? t : 2.f - t) * vel * peak(0.0009f);
					if (t > 1.f) {
						f[0].run(white());
						y += 0.9f * (t - 1.f) * e[2] * f[0].lp;
					}
				}
				else {
					tk = 1.4f * p[7] * vel * peak(0.0011f);
					if (hd && p[3] > 0.f) {
						f[0].run(white());
						tk += 0.8f * p[3] * vel * peak(0.0028f);
						y += p[3] * (0.8f * e[2] * e[2] * f[0].bp);
					}
				}
				break;
			}
			case AR_BDFM: {
				float fr = hz * fexp2(3.2f * e[1]);
				s[4] = age ? s[4] * w[2] : 1.f;
				turn(1, hz * w[0] * fexp2(3.f * s[4]));
				turn(0, fr);
				y = e[0] * sine(ph[0] + w[1] * e[2] * sine(ph[1]));
				dr = p[7];
				break;
			}
			case AR_BDPL: {
				float up = fexp2(4.f * p[3] * p[3] * e[1]);
				turn(1, 1.53f * hz * up);
				float o2 = sine(ph[1]), md = p[2] * p[2];
				turn(0, hz * up * (1.f + 7.f * md * e[0] * o2));
				y = sine(ph[0]);
				y = e[0] * mix(y, y * mix(1.f, 1.4f * o2, sat01(2.f * p[2])), p[5]);
				tk = p[6] * vel * peak(0.0006f);
				dr = p[7];
				break;
			}
			case AR_SDHD: case AR_SDCL: {
				bool hd = kind == AR_SDHD;
				float fr = hz * (hd ? fexp2(3.f * p[3] * p[3] * e[1]) : 1.f);
				turn(0, fr);
				turn(1, fr * w[0]);
				float b = hd ? 0.42f : p[4];
				y = 1.15f * e[0] * (hd ? (1.f - b) * tri(ph[0]) + b * tri(ph[1]) : (1.f - b) * sine(ph[0]) + b * sine(ph[1]));
				f[1].run(white());
				y += 1.1f * p[2] * e[2] * f[1].hp;
				tk = 1.3f * p[5] * vel * peak(hd ? 0.0009f : 0.0018f);
				dr = p[7];
				break;
			}
			case AR_SDFM: {
				turn(1, hz * w[0]);
				turn(0, hz);
				y = 0.8f * e[0] * sine(ph[0] + w[1] * e[2] * sine(ph[1]));
				f[1].run(white());
				y += 1.1f * p[5] * e[1] * f[1].hp;
				dr = p[7];
				break;
			}
			case AR_SDNA: {
				turn(0, hz);
				f[0].run(white());
				f[1].run(f[0].hp);
				y = 1.2f * (1.f - p[2]) * e[0] * sine(ph[0]) + 1.4f * p[2] * e[2] * f[1].lp * std::sqrt(f[1].k > 1.f ? 1.f : f[1].k) + 0.3f * vel * peak(0.0006f);
				dr = p[7];
				break;
			}
			case AR_RSHD: case AR_RSCL: {
				bool hd = kind == AR_RSHD;
				float fr = hz * (hd ? fexp2(3.f * p[3] * p[3] * e[1]) : 1.f);
				turn(0, fr);
				float x = tri(ph[0]);
				if (!hd) {
					turn(1, hz * w[0]);
					x = 1.2f * ((1.f - p[4]) * x + p[4] * tri(ph[1]));
				}
				f[1].run(white());
				x = x * e[0] + 1.1f * p[6] * e[2] * f[1].hp;
				f[0].run(arLean(1.3f * x, p[2]));
				y = f[0].hp;
				tk = p[5] * vel * peak(0.0004f);
				dr = p[7];
				break;
			}
			case AR_CPCL: {
				if (hits > 0 && --next <= 0) {
					hits--;
					next = static_cast<int>(expo(0.03f, 0.005f, p[4]) * (1.f + 0.7f * p[5] * rnd.next()) * sr);
					e[0] = 1.f;
					if (!hits)
						e[2] = 1.f;
				}
				f[0].run(white());
				f[1].run(f[0].bp);
				y = 1.7f * f[1].hp * (e[0] + 1.1f * p[2] * e[2]);
				dr = p[7];
				break;
			}
			case AR_BTCL: case AR_XTCL: {
				turn(0, hz * fexp2(3.f * p[3] * p[3] * e[1]));
				y = e[0] * sine(ph[0]);
				f[0].run(white());
				y += p[2] * e[2] * (kind == AR_XTCL ? 1.2f * f[0].bp : 1.6f * f[0].lp);
				y += (kind == AR_XTCL ? 0.35f : 0.9f) * vel * peak(kind == AR_XTCL ? 0.0008f : w[0]);
				dr = kind == AR_XTCL ? p[7] : p[5];
				break;
			}
			case AR_HHBA: case AR_OHCL: case AR_HLAB: {
				float x = 0.f;
				for (int i = 0; i < 6; i++) {
					ph[i] += w[i];
					ph[i] -= ph[i] >= 1.f ? 1.f : 0.f;
					x += square(ph[i], w[i]);
				}
				if (kind == AR_HLAB) {
					f[1].run(0.26f * x);
					y = f[1].hp * (e[0] + 0.5f * e[2]);
					dr = p[7];
					break;
				}
				f[0].run(0.3f * x + 0.12f * white());
				f[1].run(kind == AR_OHCL ? f[0].bp * (0.5f + 0.5f * f[0].k) * 1.6f + 0.35f * f[0].hp : f[0].bp + 0.5f * f[0].hp);
				y = f[1].hp * (e[0] + (kind == AR_HHBA ? 1.3f : 0.3f) * e[2]);
				dr = kind == AR_HHBA ? p[4] : p[3];
				break;
			}
			case AR_CYMT: {
				float q[6];
				for (int i = 0; i < 6; i++) {
					ph[i] += w[i];
					ph[i] -= ph[i] >= 1.f ? 1.f : 0.f;
					q[i] = square(ph[i], w[i]);
				}
				float x = 0.4f * (q[0] * q[1] + q[2] * q[3] + q[4] * q[5]);
				f[0].run(x);
				f[1].run(x + 0.7f * white());
				y = 0.6f * f[0].hp * e[0] + 1.5f * f[1].bp * e[2];
				dr = p[4];
				break;
			}
			case AR_CYRD: {
				float q[6];
				for (int i = 0; i < 6; i++) {
					ph[i] += w[i];
					ph[i] -= ph[i] >= 1.f ? 1.f : 0.f;
					q[i] = square(ph[i], w[i]);
				}
				// "Inter-oscillator logical interaction": an exclusive or .. an and.
				float t = p[2];
				float a = q[0] * q[3], b = q[1] * q[4], c = q[2] * q[5];
				float la = mix(a, q[0] > 0.f && q[3] > 0.f ? 1.f : -0.33f, t), lb = mix(b, q[1] > 0.f && q[4] > 0.f ? 1.f : -0.33f, t);
				f[0].run(0.7f * la + 0.3f * lb);
				f[1].run(0.7f * lb + 0.3f * c);
				f[2].run(0.6f * c + 0.5f * white());
				float env = 0.55f * e[0] + 1.1f * e[2];
				y = 0.8f * env * (p[4] * f[0].bp + p[5] * f[1].bp) + 0.8f * p[6] * f[2].hp * (0.3f * e[0] + 1.2f * e[2]);
				dr = p[7];
				break;
			}
			case AR_CBMT: {
				float d1 = hz * dt, d2 = d1 * w[0];
				turn(0, hz);
				turn(1, hz * w[0]);
				float w1 = 0.5f - 0.44f * p[3], w2 = 0.5f - 0.44f * p[4];
				// A pulse: two saws, one from its width further.
				float a = saw(ph[0] + 0.5f, d1) - saw(ph[0] + 0.5f + w1, d1), b = saw(ph[1] + 0.5f, d2) - saw(ph[1] + 0.5f + w2, d2);
				f[0].run(0.35f * (a + b) + 0.4f * a * b);
				y = (e[0] + 0.8f * e[2]) * (0.8f * f[0].bp + 0.35f * f[0].hp);
				dr = p[5];
				break;
			}
			case AR_DUAL: {
				float bend = 2.f * p[3] - 1.f, up = bend == 0.f ? 1.f : fexp2(3.f * bend * std::fabs(bend) * e[1]);
				float c = 4.f * p[2];  // + (sines), + (saws), R, F, FR
				turn(1, hz * w[0] * up);
				float d2 = hz * w[0] * up * dt;
				float o2 = mix(sine(ph[1]), 0.8f * saw(ph[1], d2 < 0.45f ? d2 : 0.45f), sat01(c));
				float fm = sat01(c - 2.f);
				turn(0, hz * up * (1.f + 3.5f * fm * e[2] * o2));
				float o1 = sine(ph[0]);
				float b1 = p[6] < 0.5f ? 1.f : 2.f - 2.f * p[6], b2 = p[6] > 0.5f ? 1.f : 2.f * p[6];
				float sum = 0.7f * (b1 * o1 * e[0] + b2 * o2 * e[2] * (1.f - fm));
				float ring = 1.1f * o1 * e[0] * mix(1.f, o2, b2);
				y = mix(sum, ring, c < 2.f ? sat01(c - 1.f) : c < 3.f ? 3.f - c : c - 3.f);
				dr = p[7];
				break;
			}
			case AR_CHIP: {
				ph[3] += w[0] * dt;
				if (ph[3] >= 1.f) {
					ph[3] -= 1.f;
					s[4] += 1.f;
				}
				if (s[4] >= w[1])
					s[4] = 0.f;
				float fr = hz * g[static_cast<int>(s[4])];
				fr = fr > 0.4f * sr ? 0.4f * sr : fr;
				turn(0, fr);
				float q = ph[0], d = fr * dt;
				int wave = stepAt(6, p[2]);
				switch (wave) {
					case 0: y = tri(q); break;
					case 1: y = 0.8f * saw(q, d); break;
					case 2: y = 0.75f * square(q, d); break;
					case 3: {  // PWM+: the pulse moves, at the notes' speed
						float pw = 0.5f - 0.4f * ph[3];
						y = 0.6f * (saw(q + 0.5f, d) - saw(q + 0.5f + pw, d));
						break;
					}
					case 4: {  // .TRI: a short noise, then a triangle
						bool n = age * dt < 0.03f;
						y = n ? 0.8f * reg.run(16.f * fr, sr) : tri(q);
						break;
					}
					default: y = 0.8f * reg.run(16.f * fr, sr);  // the home computer's noise, pitched
				}
				y *= e[0];
				dr = p[7];
				break;
			}
			default: {
				f[0].run(white());
				f[1].run(f[0].lp * std::sqrt(f[0].k > 1.f ? 1.f : f[0].k));
				if (s[4] < 1.f) {  // ATK
					s[4] += w[0];
					e[0] = 1.f;
				}
				y = 1.2f * f[1].hp * e[0] * (s[4] < 1.f ? s[4] : 1.f);
				dr = p[7];
			}
		}
		for (int i = 0; i < 3; i++)
			e[i] *= k[i];
		return amp * (drive(y, dr, 16.f) + tk);
	}
#endif
