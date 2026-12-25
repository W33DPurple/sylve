// FORÊT — the Korg Volca Kick (2016). Read INSIDE boites::Voice (Boites.hpp).
// Sources: [VK] Korg's owner's manual and MIDI chart: PULSE COLOUR ("the cutoff frequency and the tone of the pulse")
// and LEVEL; the MS-20 RESONATOR ("the MS-20 filter oscillates"), PITCH, BEND (depth), TIME (speed of the fall);
// AMP ATTACK, DECAY; DRIVE, TONE ("the high frequency"); BEND REVERSE; the specifications: "VCF (Rev1
// MS-20 filter without input as resonator), pulse generator, VCA, analog DRIVE, analog TONE". [SOS] Sound On
// Sound's review: a "dirtier, sine-like waveform", a very strong drive, a decay of about two seconds.
// (est.): how the resonator clips itself, the ranges, the drive's lean, the low pass of TONE.
//   VK KICK  the kick: no ATTACK (it is at 0)      VK BASS  ATTACK in the place of COLOUR, BEND both ways
#define BOITE_VOLCA_K(X) \
	X(VK_KICK, "VK KICK", V_KICK, 46.f, 24.f, 1.f, ("TUNE", "DECAY", "DRIVE", "BEND", "TIME", "TONE", "COLOUR", "PULSE", "", ""), \
	  (0.5f, 0.55f, 0.35f, 0.55f, 0.35f, 0.65f, 0.5f, 0.45f, 0.5f, 0.5f), "VOLCA KICK (Korg, the MS-20 filter sings; press = DRIVE)") \
	X(VK_BASS, "VK BASS", V_BASS, 65.4064f, 30.f, 1.f, ("TUNE", "DECAY", "DRIVE", "BEND", "TIME", "TONE", "ATTACK", "PULSE", "", ""), \
	  (0.5f, 0.5f, 0.55f, 0.58f, 0.35f, 0.6f, 0.05f, 0.2f, 0.5f, 0.5f), "VOLCA KICK BASS (Korg, BEND both ways; press = DRIVE)")
#ifdef BOITES_CORPS
	void startVolcaK() {
		e[0] = e[1] = 1.f;
		s[4] = kind == VK_BASS ? 0.f : 1.f;
	}
	void tickVolcaK() {
		k[0] = fall(expo(0.07f, 6.f, p[1]));  // 6 s for 60 dB: about two heard
		k[1] = fall(expo(0.015f, 1.6f, p[4]));
		float b = 2.f * p[3] - 1.f;
		w[0] = kind == VK_KICK ? 5.5f * p[3] * p[3] : 5.f * b * std::fabs(b);
		w[1] = 1.f / ((0.0006f + 0.35f * p[6] * p[6]) * sr);
		f[0].set(kind == VK_KICK ? expo(180.f, 14000.f, p[6]) : 4000.f, 0.8f, sr);
		f[1].set(expo(180.f, 15000.f, p[5]), 0.7f, sr);
	}
	float runVolcaK() {
		turn(0, hz * fexp2(w[0] * e[1]));
		// The filter sings against its diodes: a sine a little flat on top, the two sides not quite alike.
		float o = sine(ph[0]);
		o = 1.18f * tanhF(1.35f * o + 0.1f * o * o);
		if (s[4] < 1.f) {
			s[4] += w[1];
			e[0] = 1.f;
		}
		f[0].run(age * dt < 0.0022f ? 1.f - age * dt / 0.0022f : 0.f);
		float pulse = 1.3f * p[7] * vel * (0.55f * f[0].lp + 0.75f * f[0].bp);  // half of it over the drive, which would swallow it (est.)
		float y = o * e[0] * (s[4] < 1.f ? s[4] : 1.f) + 0.7f * pulse;
		float a = 0.16f * p[2];  // the drive leans
		y = drive(y + a, p[2], 32.f) - drive(a, p[2], 32.f) + 0.9f * pulse;
		f[1].run(y);
		e[0] *= k[0];
		e[1] *= k[1];
		return (0.25f + 0.75f * vel) * f[1].lp;
	}
#endif
