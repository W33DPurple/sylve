// FORÊT — the Korg Volca Beats (2013), its six analogue parts. Read INSIDE boites::Voice (Boites.hpp).
// Sources: [VB] a schematic traced from the board by a user (Dimitree; "it may contain errors") and Korg's page
// of the machine (KICK CLICK PITCH DECAY, SNARE SNAPPY PITCH DECAY, TOM HI / LO PITCH and one DECAY, HAT CLOSED / OPEN
// DECAY and a HAT GRAIN, STUTTER TIME and DEPTH). What the schematic settles:
//   KICK   a bridged T (470 k) with a second amplifier that feeds it back (DECAY: 10 k over 6.8 k), and two
//          DIODES over its 47 k: loud, they conduct, the pitch starts higher; CLICK is a 10 k pot into two
//          capacitors, a low pass after everything
//   SNARE  the same, no diodes; the noise's envelope is made from the oscillator's own output, through a
//          diode and 15 k + 15 k: it RIPPLES at the drum's pitch, which gives its fizz; then a
//          Sallen-Key high pass, two 1.8 nF, 22 k and 47 k: 2750 Hz, Q 0.73
//   TOMS   the same as the kick, with 10 k, a fixed feedback (4.7 k over 6.8 k), and pink noise
//   HAT    three pins of the processor and a white noise at half their level, a bridged T of 560 and 82 k (Q 6.05), a
//          one-transistor VCA, a high pass of 2.7 k and 68 k (Q 2.5)
// (est.): the capacitors (their values are not written), so every pitch but the snare's high pass; the three
// pins' frequencies; the reach of STUTTER. The clap, claves, agogo and crash are Korg's recordings: left out.
#define BOITE_VOLCA_B(X) \
	X(VB_KICK, "VB KICK", V_KICK, 52.f, 12.f, 1.f, ("TUNE", "DECAY", "CLICK", "BEND", "STUT TIM", "STUT DEP", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "VOLCA BEATS KICK (Korg; press = CLICK)") \
	X(VB_SNR, "VB SNR", V_SNARE, 185.f, 12.f, 1.f, ("TUNE", "DECAY", "SNAPPY", "RIPPLE", "STUT TIM", "STUT DEP", "TONE", "", "", ""), \
	  (0.5f, 0.5f, 0.55f, 0.7f, 0.5f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "VOLCA BEATS SNARE (Korg, its fizz; press = SNAPPY)") \
	X(VB_TL, "VB TOML", V_TOM, 92.f, 18.f, 1.f, ("TUNE", "DECAY", "NOISE", "BEND", "STUT TIM", "STUT DEP", "", "", "", ""), \
	  (0.5f, 0.5f, 0.3f, 0.5f, 0.5f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "VOLCA BEATS TOM LOW (Korg; press = NOISE)") \
	X(VB_TH, "VB TOMH", V_TOM, 155.f, 18.f, 1.f, ("TUNE", "DECAY", "NOISE", "BEND", "STUT TIM", "STUT DEP", "", "", "", ""), \
	  (0.5f, 0.5f, 0.3f, 0.5f, 0.5f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "VOLCA BEATS TOM HIGH (Korg; press = NOISE)") \
	X(VB_CH, "VB CH", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "GRAIN", "TONE", "STUT TIM", "STUT DEP", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.5f, 0.5f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "VOLCA BEATS CLOSED HAT (Korg; press = GRAIN)") \
	X(VB_OH, "VB OH", V_OH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "GRAIN", "TONE", "STUT TIM", "STUT DEP", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "VOLCA BEATS OPEN HAT (Korg; press = GRAIN)")
#ifdef BOITES_CORPS
	void startVolcaB() {
		e[0] = 1.f;
		s[4] = 1.f;  // the level of the hit, and of its repeats
		s[1] = 0.f;
		tank[0].re = 1.f;
		stutter();
	}
	/// STUTTER: the hit again after TIME, each one lower, until it is lost.
	void stutter() {
		s[4] *= 0.55f + 0.42f * p[5];
		hits = p[5] > 0.02f && s[4] > 0.04f ? 1 : 0;
		next = static_cast<int>(expo(0.02f, 0.5f, p[4]) * sr);
	}
	void tickVolcaB() {
		float d = expo(0.2f, 5.f, p[1]);
		if (kind == VB_CH || kind == VB_OH) {
			float t = tuneBy(18.f);
			static const float r[3] = {317.f, 465.f, 822.f};
			float q = expo(0.6f, 2.8f, p[2]);  // GRAIN: the pins' clock
			for (int i = 0; i < 3; i++)
				w[i] = r[i] * q * t / sr;
			f[0].set(7100.f * t, 6.05f, sr);
			f[1].set(expo(3500.f, 11000.f, p[3]), 2.5f, sr);
			k[0] = fall((kind == VB_CH ? 0.08f : 0.6f) * d);
			return;
		}
		// The diodes: while it rings loud the path to ground is shorter, the pitch higher.
		float a = tank[0].power(), up = 1.f;
		if (kind != VB_SNR)
			up += 1.7f * p[3] * p[3] * vel * a / (0.35f + a);
		tank[0].set(hz * up, (kind == VB_KICK ? 0.42f : kind == VB_SNR ? 0.2f : 0.36f) * d, sr);
		k[0] = fall(0.3f * d);
		if (kind == VB_SNR) {
			f[0].set(2750.f * expo(0.4f, 2.5f, p[6]), 0.73f, sr);
			k[1] = std::exp(-dt / expo(0.012f, 0.0006f, p[3]));  // the 30 k and its capacitor: how much ripple is left
		}
		else
			f[0].set(kind == VB_KICK ? expo(160.f, 16000.f, p[2]) : 900.f, 0.7f, sr);
		e[0] = kind == VB_SNR || kind == VB_KICK ? 0.f : e[0];
	}
	float runVolcaB() {
		if (hits > 0 && --next <= 0) {
			tank[0].re += s[4];  // the pulse again, into what still rings
			e[0] = e[0] > s[4] ? e[0] : s[4];
			stutter();
		}
		float amp = 0.25f + 0.75f * vel, y = 0.f;
		if (kind == VB_CH || kind == VB_OH) {
			float x = 0.f;
			for (int i = 0; i < 3; i++) {
				ph[i] += w[i];
				ph[i] -= ph[i] >= 1.f ? 1.f : 0.f;
				x += square(ph[i], w[i]);
			}
			f[0].run(0.45f * x + 0.65f * white());
			f[1].run(swing(0.7f * f[0].bp, e[0], 4.f));
			e[0] *= k[0];
			return amp * f[1].hp;
		}
		y = tank[0].run(0.f);
		if (kind == VB_KICK) {
			f[0].run(y + 0.9f * vel * peak(0.0012f));
			y = f[0].lp;
		}
		else if (kind == VB_SNR) {
			// The noise opened by the drum's own wave, one side of it, held by a small capacitor.
			float top = 1.6f * y;
			s[1] = top > s[1] ? top : s[1] * k[1];
			f[0].run(white() * s[1]);
			y = 0.75f * y + 1.2f * p[2] * f[0].hp;
		}
		else {
			float n = white();
			s[0] += 0.05f * (n - s[0]);
			f[0].run(0.3f * n + 3.f * s[0]);
			y += 0.55f * p[2] * p[2] * 2.f * e[0] * f[0].lp + 0.25f * vel * peak(0.0008f);
			e[0] *= k[0];
		}
		return amp * y;
	}
#endif
