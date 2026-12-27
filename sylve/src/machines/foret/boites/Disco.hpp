// FORÊT — DISCO: the drum synthesizers of 1976 to 1980 (lot 2612). Read INSIDE boites::Voice (Boites.hpp).
// Sources [DISCO] (ref/moteurs/disco/SOURCES.md): the Space Drum sweeps an oscillator from a start to a stop frequency
// while a saw, up to 1.5 kHz, rising or falling, shakes it (FM); the Crash Pad sweeps a resonant filter over white noise from
// a start to a finish, either way; the Synare 3 sends two oscillators and a noise into a resonant low-pass whose
// corner falls; the Syndrum bends an oscillator down for as long as wanted, an LFO on top. (est.): the ranges, the
// curves of the sweeps, which are not published.
//   FM       how far the fast saw shakes the pitch;  SLOPE  that saw, falling .. a triangle .. rising;
//   START    where the sweep comes from (WARP: from under too, below the first third);
//   RESO     to where the filter sings alone.
#define BOITE_DISCO(X) \
	X(DSC_KICK, "DS KICK", V_KICK, 48.9994f, 18.f, 1.f, ("TUNE", "DECAY", "FM", "START", "FM RATE", "TIME", "SLOPE", "", "", ""), \
	  (0.5f, 0.5f, 0.35f, 0.5f, 0.3f, 0.4f, 0.2f, 0.5f, 0.5f, 0.5f), "DISCO KICK (a sweep that a fast saw shakes; press = FM)") \
	X(DSC_FALL, "DS FALL", V_TOM, 164.8138f, 24.f, 1.f, ("TUNE", "DECAY", "FALL", "WOBBLE", "WAVE", "RATE", "GLIDE", "", "", ""), \
	  (0.5f, 0.55f, 0.5f, 0.15f, 0.2f, 0.4f, 0.55f, 0.5f, 0.5f, 0.5f), "DISCO FALL (the long falling tom of 1978; press = FALL)") \
	X(DSC_WARP, "DS WARP", V_TONAL, 440.f, 30.f, 1.f, ("TUNE", "DECAY", "FM", "START", "FM RATE", "TIME", "SLOPE", "", "", ""), \
	  (0.5f, 0.5f, 0.6f, 0.55f, 0.6f, 0.5f, 0.85f, 0.5f, 0.5f, 0.5f), "DISCO WARP (a tone shaken by an audible saw; press = FM)") \
	X(DSC_UFO, "DS UFO", V_FX, 110.f, 24.f, 1.f, ("TUNE", "DECAY", "SWEEP", "RESO", "OSC 2", "NOISE", "TIME", "WOBBLE", "RATE", ""), \
	  (0.5f, 0.55f, 0.6f, 0.75f, 0.35f, 0.25f, 0.5f, 0.2f, 0.4f, 0.5f), "DISCO UFO (two tones in a filter that sings and falls; press = SWEEP)") \
	X(DSC_SNAR, "DS SNARE", V_SNARE, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "RESO", "START", "FINISH", "TIME", "", "", "", ""), \
	  (0.5f, 0.45f, 0.4f, 0.75f, 0.4f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f), "DISCO SNARE (a noise swept from START to FINISH; press = RESO)") \
	X(DSC_WASH, "DS WASH", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "SWEEP", "RESO", "RISE", "WOBBLE", "RATE", "", "", ""), \
	  (0.5f, 0.6f, 0.6f, 0.45f, 0.3f, 0.25f, 0.35f, 0.5f, 0.5f, 0.5f), "DISCO WASH (a noise whose filter climbs; press = SWEEP)") \
	X(DSC_SIRN, "DS SIREN", V_FX, 587.3295f, 24.f, 1.f, ("TUNE", "DECAY", "DEPTH", "RATE", "SHAPE", "TONE", "RUSH", "", "", ""), \
	  (0.5f, 0.6f, 0.45f, 0.4f, 0.3f, 0.55f, 0.5f, 0.5f, 0.5f, 0.5f), "DISCO SIREN (an LFO that hurries or slows; press = DEPTH)")
#ifdef BOITES_CORPS
	void startDisco() {
		e[0] = e[1] = 1.f;
		s[0] = 0.f;
	}
	void tickDisco() {
		switch (kind) {
			case DSC_KICK: case DSC_WARP: {
				const bool low = kind == DSC_KICK;
				k[0] = fall(low ? expo(0.12f, 2.2f, p[1]) : expo(0.05f, 3.f, p[1]));
				k[1] = fall(low ? expo(0.03f, 0.9f, p[5]) : expo(0.04f, 2.2f, p[5]));
				w[0] = low ? 6.5f * p[3] : 7.f * (p[3] - 0.33f);
				w[1] = 2.4f * p[2] * p[2];
				w[2] = low ? expo(12.f, 700.f, p[4]) : expo(10.f, 1500.f, p[4]);
				w[3] = 0.03f + 0.94f * p[6];
				// The mean of 2^x over a saw is over 1: taken away, FM shakes the pitch and does not raise it.
				const float a = 0.6931472f * w[1];
				w[4] = a > 0.02f ? 2.f * a / (std::exp(a) - std::exp(-a)) : 1.f;
				break;
			}
			case DSC_FALL:
				k[0] = fall(expo(0.12f, 5.f, p[1]));
				k[1] = fall(expo(0.06f, 5.f, p[6]));
				w[0] = 5.5f * p[2];
				w[1] = 1.3f * p[3] * p[3];
				w[2] = expo(1.5f, 45.f, p[5]);
				break;
			case DSC_UFO:
				k[0] = fall(expo(0.12f, 5.f, p[1]));
				k[1] = fall(expo(0.08f, 4.f, p[6]));
				w[0] = 6.5f * p[2];
				w[1] = 1.6f * p[7] * p[7];
				w[2] = expo(1.2f, 60.f, p[8]);
				w[3] = expo(1.5f, 0.012f, p[3]);
				w[4] = std::sqrt(w[3]);
				w[5] = expo(1.004f, 1.98f, p[4]);
				break;
			case DSC_SNAR: {
				k[0] = fall(expo(0.05f, 2.5f, p[1]));
				k[1] = fall(expo(0.03f, 2.f, p[5]));
				const float by = tuneBy(18.f);
				w[0] = expo(160.f, 9000.f, p[4]) * by;
				w[1] = std::log2(expo(160.f, 9000.f, p[3]) * by / w[0]);
				w[3] = expo(1.4f, 0.02f, p[2]);
				w[4] = 1.5f * std::sqrt(w[3]);
				break;
			}
			case DSC_WASH:
				k[0] = fall(expo(0.2f, 7.f, p[1]));
				k[1] = fall(expo(0.25f, 6.f, p[1]));
				w[0] = 900.f * tuneBy(24.f);
				w[1] = 1.5f * p[5];
				w[2] = expo(0.4f, 24.f, p[6]);
				w[3] = expo(1.4f, 0.03f, p[3]);
				w[4] = 1.8f * std::sqrt(w[3]);
				w[5] = 1.f - std::exp(-dt / expo(0.0008f, 0.35f, p[4]));
				w[6] = 4.5f * p[2];
				break;
			default:
				k[0] = fall(expo(0.15f, 7.f, p[1]));
				k[1] = fall(expo(0.3f, 8.f, p[1]));
				w[0] = 1.6f * p[2];
				w[2] = expo(0.7f, 36.f, p[3]);
				w[3] = 1.f + 24.f * p[4] * p[4];
				w[4] = 3.6f * (p[6] - 0.5f);
				f[0].set(expo(1.2f, 24.f, p[5]) * hz, 0.8f, sr);
		}
	}
	float runDisco() {
		const float amp = 0.35f + 0.65f * vel;
		float y = 0.f;
		switch (kind) {
			case DSC_KICK: case DSC_WARP: {
				turn(1, w[2]);
				const float q = ph[1], u = 2.f * (q < w[3] ? q / w[3] : (1.f - q) / (1.f - w[3])) - 1.f;
				turn(0, hz * w[4] * fexp2(w[0] * e[1] + w[1] * u));
				y = kind == DSC_KICK ? 1.15f * tanhF(1.35f * sine(ph[0])) : sine(ph[0]);
				break;
			}
			case DSC_FALL: {
				turn(1, w[2]);
				const float at = hz * fexp2(w[0] * e[1] + w[1] * sine(ph[1]));
				turn(0, at);
				const float d = at * dt;
				y = mix(sine(ph[0]), 0.6f * square(ph[0], d > 0.45f ? 0.45f : d), p[4]);
				break;
			}
			case DSC_UFO: {
				turn(0, hz);
				turn(1, hz * w[5]);
				turn(2, w[2]);
				const float x = 0.5f * square(ph[0], hz * dt) + 0.5f * (p[4] > 0.f ? square(ph[1], hz * w[5] * dt) : 0.f) + 0.9f * p[5] * white();
				glide(f[0], hz * fexp2(1.f + w[0] * e[1] + w[1] * sine(ph[2])), w[3]);
				f[0].run(x * w[4]);
				y = tanhF(1.5f * f[0].lp);
				break;
			}
			case DSC_SNAR:
				glide(f[0], w[0] * fexp2(w[1] * e[1]), w[3]);
				f[0].run(white() * w[4]);
				y = f[0].bp + 0.6f * f[0].lp;
				break;
			case DSC_WASH:
				turn(1, w[2]);
				s[0] += (1.f - s[0]) * w[5];
				glide(f[0], w[0] * fexp2(w[6] * (1.f - e[1]) + w[1] * sine(ph[1])), w[3]);
				f[0].run(white() * w[4]);
				y = f[0].bp * s[0];
				break;
			default: {
				turn(1, w[2] * fexp2(w[4] * (1.f - e[1])));
				float u = w[3] * tri(ph[1]);
				u = u > 1.f ? 1.f : (u < -1.f ? -1.f : u);
				const float at = hz * fexp2(w[0] * u);
				turn(0, at);
				const float d = at * dt;
				f[0].run(0.8f * square(ph[0], d > 0.45f ? 0.45f : d));
				y = f[0].lp;
			}
		}
		y *= amp * e[0];
		e[0] *= k[0];
		e[1] *= k[1];
		return y;
	}
#endif
