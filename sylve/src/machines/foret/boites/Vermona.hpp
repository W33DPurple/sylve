// FORÊT — the Vermona DRM1 (analogue drum channels, 8 of them). Read INSIDE
// boites::Voice (Boites.hpp): no include guard, no namespace.
// Source [DRM1]: Vermona DRM1 MKIV user manual, pages 11 to 18: every knob of every
// channel and what it does. No schematic was found: the ranges, the filters' slopes and
// the times below are judgement (est.), the structure and the controls are the manual's.
//   DRM KICK  a sine .. square oscillator that ends overdriven (WAVE), a pitch envelope of
//             its own (BEND, TIME), a short noise of fixed level (NOISE), a peak whose
//             shape changes (ATTACK); DECAY short in its first half, then very long.
//   DRM DR1/2 the same oscillator, its pitch bent by the DECAY envelope, up or down (BEND,
//             nothing at its middle), and a sine that modulates its frequency, started at
//             its top by the trigger (FM INT, FM FREQ, LFO to audio rate). DR2 is higher.
//   DRM MULT  three oscillators: PITCH 2 and 3 follow PITCH and are off at 0; BEND; a high pass.
//   DRM SNR   a noise, a peak, a low pass that can sing, a false reverb.
//   DRM CLAP  a row of 1 to 8 peaks (CLAPS: their number and their rate), a noise pink ..
//             white, a resonant low pass, a false reverb.
//   DRM CH/OH a noise and detuned oscillators (MIX) through a resonant low pass bent by
//             the envelope. The machine's closed hat has a fixed short decay; here DECAY
//             moves it from 15 to 150 ms.
#define BOITE_VERMONA(X) \
	X(DRM_KICK, "DRM KICK", V_KICK, 48.f, 12.f, 1.f, ("TUNE", "DECAY", "WAVE", "BEND", "TIME", "NOISE", "ATTACK", "", "", ""), \
	  (0.5f, 0.45f, 0.2f, 0.55f, 0.35f, 0.25f, 0.5f, 0.5f, 0.5f, 0.5f), "DRM1 KICK (Vermona; press = WAVE, up to overdrive)") \
	X(DRM_DR1, "DRM DR1", V_TOM, 110.f, 24.f, 1.f, ("TUNE", "DECAY", "FM INT", "BEND", "FM FREQ", "WAVE", "ATTACK", "", "", ""), \
	  (0.5f, 0.45f, 0.f, 0.62f, 0.55f, 0.15f, 0.4f, 0.5f, 0.5f, 0.5f), "DRM1 DRUM 1 (Vermona; press = FM)") \
	X(DRM_DR2, "DRM DR2", V_METAL, 330.f, 24.f, 1.f, ("TUNE", "DECAY", "FM INT", "BEND", "FM FREQ", "WAVE", "ATTACK", "", "", ""), \
	  (0.5f, 0.4f, 0.45f, 0.55f, 0.72f, 0.1f, 0.3f, 0.5f, 0.5f, 0.5f), "DRM1 DRUM 2 (Vermona, higher, FM; press = FM)") \
	X(DRM_MULT, "DRM MULT", V_COWBELL, 540.f, 30.f, 1.f, ("TUNE", "DECAY", "PITCH 2", "BEND", "PITCH 3", "HIGHPASS", "ATTACK", "", "", ""), \
	  (0.5f, 0.42f, 0.64f, 0.5f, 0.f, 0.4f, 0.4f, 0.5f, 0.5f, 0.5f), "DRM1 MULTI (Vermona, three oscillators; press = PITCH 2)") \
	X(DRM_SNR, "DRM SNR", V_SNARE, 240.f, 36.f, 1.f, ("FILTER", "DECAY", "NOISE", "RESO", "REVERB", "REV DEC", "ATTACK", "", "", ""), \
	  (0.5f, 0.42f, 0.55f, 0.8f, 0.3f, 0.45f, 0.6f, 0.5f, 0.5f, 0.5f), "DRM1 SNARE (Vermona; press = NOISE)") \
	X(DRM_CLAP, "DRM CLAP", V_CLAP, 0.f, 0.f, 1.f, ("FILTER", "REV DEC", "NOISE", "CLAPS", "REVERB", "RESO", "COLOR", "", "", ""), \
	  (0.5f, 0.45f, 0.6f, 0.4f, 0.55f, 0.35f, 0.6f, 0.5f, 0.5f, 0.5f), "DRM1 CLAP (Vermona, 1 to 8 claps; press = NOISE)") \
	X(DRM_CH, "DRM CH", V_CH, 0.f, 0.f, 1.f, ("PITCH", "DECAY", "FILTER", "BEND", "RESO", "MIX", "ATTACK", "", "", ""), \
	  (0.5f, 0.4f, 0.75f, 0.6f, 0.3f, 0.55f, 0.4f, 0.5f, 0.5f, 0.5f), "DRM1 HI HAT CLOSED (Vermona; press = FILTER)") \
	X(DRM_OH, "DRM OH", V_OH, 0.f, 0.f, 1.f, ("PITCH", "DECAY", "FILTER", "BEND", "RESO", "MIX", "ATTACK", "", "", ""), \
	  (0.5f, 0.45f, 0.75f, 0.6f, 0.3f, 0.55f, 0.4f, 0.5f, 0.5f, 0.5f), "DRM1 HI HAT OPEN (Vermona; press = FILTER)")
#ifdef BOITES_CORPS
	/// Sine .. square, then overdriven. The drive falls at high pitches (no folding back).
	float drmWave(float x, float w, float hz) {
		float d = 1.f + 29.f * w * w;
		float most = 0.06f * sr / (hz + 1.f);
		d = d > most ? (most < 1.f ? 1.f : most) : d;
		return tanhF(d * x) * mix(1.313f, 0.95f, d > 4.f ? 1.f : (d - 1.f) / 3.f);
	}
	void startVermona() {
		e[0] = 1.f;
		if (kind == DRM_KICK)
			e[1] = e[2] = 1.f;
		if (kind == DRM_CH || kind == DRM_OH)
			e[1] = 1.f;
		if (kind == DRM_CLAP) {
			hits = 1 + static_cast<int>(7.f * p[3] + 0.5f);
			next = 0;
			e[0] = 0.f;
		}
	}
	void tickVermona() {
		float d = p[1];
		switch (kind) {
			case DRM_KICK:
				k[0] = fall(d < 0.5f ? expo(0.12f, 0.6f, 2.f * d) : expo(0.6f, 6.f, 2.f * d - 1.f));
				k[1] = fall(expo(0.02f, 1.6f, p[4]));
				k[2] = fall(0.045f);
				w[1] = expo(0.0003f, 0.004f, p[6]);
				f[0].set(4500.f, 0.7f, sr);
				break;
			case DRM_DR1: case DRM_DR2: case DRM_MULT:
				k[0] = fall(expo(0.012f, 4.f, d));  // "a little wider ... very short clicks"
				w[0] = expo(0.5f, 4000.f, p[4]) / sr;
				if (kind == DRM_MULT) {
					f[0].set(expo(20.f, 3000.f, p[5]), 0.7f, sr);
					w[1] = p[2] < 0.02f ? 0.f : expo(0.25f, 4.f, p[2]);
					w[2] = p[4] < 0.02f ? 0.f : expo(0.25f, 4.f, p[4]);
				}
				break;
			case DRM_SNR:
				k[0] = fall(expo(0.03f, 1.2f, d));
				k[1] = fall(0.02f);
				k[2] = fall(expo(0.15f, 3.f, p[5]));
				f[0].set(hz, expo(0.6f, 90.f, p[3]), sr);
				f[1].set(1400.f, 0.7f, sr);
				f[2].set(3500.f, 0.7f, sr);
				break;
			case DRM_CLAP:
				k[0] = fall(0.03f);
				k[1] = fall(0.13f);
				k[2] = fall(expo(0.12f, 2.5f, d));
				f[0].set(1250.f * tuneBy(24.f), expo(0.7f, 12.f, p[5]), sr);
				f[1].set(500.f, 0.7f, sr);
				break;
			default: {  // the hats
				k[0] = fall(kind == DRM_CH ? expo(0.015f, 0.15f, d) : expo(0.08f, 3.f, d));
				k[1] = fall(0.012f);  // ATTACK: a burst at the hit
				float bend = (p[3] - 0.5f) * 2.f;
				float o = 5.f * p[2] + 3.f * bend * e[0];
				f[0].set(700.f * fexp2(o), expo(0.7f, 9.f, p[4]), sr);
				f[1].set(3200.f, 0.7f, sr);  // a hat has no body (est.)
				static const float r[6] = {1.f, 1.342f, 1.231f, 1.652f, 1.952f, 2.153f};
				for (int i = 0; i < 6; i++)
					w[i] = 420.f * r[i] * tuneBy(36.f) / sr;
			}
		}
	}
	float runVermona() {
		float amp = 0.25f + 0.75f * vel, y = 0.f;
		switch (kind) {
			case DRM_KICK: {
				float fr = hz * fexp2(4.f * p[3] * p[3] * e[1]);
				turn(0, fr);
				y = e[0] * drmWave(sine(ph[0]), p[2], fr);
				f[0].run(white());
				y += 0.9f * p[5] * e[2] * f[0].lp;
				// The peak: its shape goes from a tick of 0.3 ms to a push of 4 ms.
				y += 0.9f * p[6] * vel * peak(w[1]);
				e[1] *= k[1];
				e[2] *= k[2];
				break;
			}
			case DRM_DR1: case DRM_DR2: {
				float fr = hz * fexp2(6.f * (p[3] - 0.5f) * e[0]);
				float m = p[2] * p[2];
				float fm = 5.f * m * sine(ph[1] + 0.25f);  // starts at its top
				ph[1] += w[0];
				ph[1] -= ph[1] >= 1.f ? 1.f : 0.f;
				turn(0, fr * (1.f + fm));
				y = e[0] * drmWave(sine(ph[0]), p[5], fr * (1.f + 3.f * m)) + 1.5f * p[6] * vel * peak(0.0007f);
				break;
			}
			case DRM_MULT: {
				float fr = hz * fexp2(6.f * (p[3] - 0.5f) * e[0]);
				float s = 0.f;
				turn(0, fr);
				s = drmWave(sine(ph[0]), 0.35f, fr);
				for (int i = 1; i < 3; i++)
					if (w[i] > 0.f) {
						turn(i, fr * w[i]);
						s += drmWave(sine(ph[i]), 0.35f, fr * w[i]);
					}
				f[0].run(0.6f * s * e[0]);
				y = f[0].hp + 1.5f * p[6] * vel * peak(0.0007f);
				break;
			}
			case DRM_SNR: {
				float n = white();
				f[1].run(n);
				f[2].run(n);
				// The peak and a little of the noise ring the low pass.
				float ring = 18.f * p[6] * peak(0.0005f) * (0.2f + p[3]) + 0.25f * n * p[2] * e[0];
				f[0].run(ring);
				y = 0.9f * tanhF(0.9f * f[0].lp) + 0.85f * p[2] * e[0] * f[1].hp;
				if (age * dt < 0.012f)
					e[2] = age * dt / 0.012f;  // the reverb comes after the hit (est.)
				else
					e[2] *= k[2];
				y += 0.55f * p[4] * e[2] * f[2].lp;
				break;
			}
			case DRM_CLAP: {
				if (hits > 0 && --next <= 0) {
					hits--;
					next = static_cast<int>(mix(0.021f, 0.007f, p[3]) * sr);
					e[0] = 1.f;
					e[1] = hits ? 0.35f : 1.f;
					if (!hits)
						e[2] = 1.f;
				}
				float n = white();
				s[0] += (n - s[0]) * (2200.f * kTau / sr > 1.f ? 1.f : 2200.f * kTau / sr);
				n = mix(2.f * s[0], n, p[6]);
				float x = n * (0.25f + p[2]) * (e[0] + 0.5f * e[1]) + 0.7f * (1.f - p[2]) * e[0] * n * n + 0.55f * p[4] * e[2] * n;
				f[0].run(x);
				f[1].run(f[0].lp);
				y = 1.6f * f[1].hp;
				e[1] *= k[1];
				if (!hits)
					e[2] *= k[2];
				break;
			}
			default: {
				float m = 0.f;
				for (int i = 0; i < 6; i++) {
					ph[i] += w[i];
					ph[i] -= ph[i] >= 1.f ? 1.f : 0.f;
					m += square(ph[i], w[i]);
				}
				float x = (mix(white(), 0.42f * m, p[5])) * (e[0] + 4.f * p[6] * e[1]);
				f[0].run(x);
				f[1].run(f[0].lp);
				y = 1.5f * f[1].hp;
				e[1] *= k[1];
			}
		}
		e[0] *= k[0];
		return amp * y;
	}
#endif
