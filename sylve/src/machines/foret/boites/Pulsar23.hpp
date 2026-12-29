// FORÊT — the SOMA Pulsar-23's four drum channels. Read INSIDE boites::Voice (Boites.hpp).
// (No relation with core/Pulsar.hpp, pulsar synthesis.)
// Source [P23]: SOMA's Pulsar-23 user manual: what each knob of BD, BASS, SD and HHT does, the
// LFO (0.1 .. 5000 Hz), SHAOS (shift registers). The circuit is closed: the laws are (est.).
//   P23 BD    a triangle, waveshaped triangle > sine > square (DRIVE); PITCH sets both the depth and
//             the speed of the fall; MOD moves the pitch in Hz, not in octaves.
//   P23 BASS  the percussion mode of the BASS channel: an oscillator without a table (here a sine that
//             feeds back on its own phase), SHAPE moving several things at once, then a
//             resonant low pass that saturates; MOD is on the phase.
//   P23 SD    a noise whose spectrum is tuned, mixed with a pink one, in a band pass "on the verge of
//             self-oscillation" that is the drum's body.
//   P23 CLAP  the same channel, CLAP splitting the attack.
//   P23 HHT, CYM  the tuned noise, waveshaped (WARP), through a resonant high pass.
// HOLD: the envelope can be held on this machine, which turns a drum into a drone. HOLD keeps
// the voice full up to 8 s before it falls; a pad pressed keeps it as long as it is pressed.
// The modulator is the LFO (a triangle); on the BD, SHAOS turns it into the shift register's steps.
#define BOITE_PULSAR(X) \
	X(P23_BD, "P23 BD", V_KICK, 46.f, 24.f, 1.f, ("TUNE", "RELEASE", "MOD", "PITCH", "DRIVE", "RATE", "HOLD", "SHAOS", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.5f, 0.6f, 0.6f, 0.f, 0.f, 0.5f, 0.5f), "PULSAR-23 BASS DRUM (Soma; press = MOD and the drone)") \
	X(P23_BASS, "P23 BASS", V_BASS, 65.4064f, 30.f, 1.f, ("TUNE", "RELEASE", "MOD", "CUTOFF", "SHAPE", "RATE", "HOLD", "RESO", "", ""), \
	  (0.5f, 0.45f, 0.f, 0.55f, 0.5f, 0.55f, 0.f, 0.5f, 0.5f, 0.5f), "PULSAR-23 BASS / PERC (Soma; press = MOD and the drone)") \
	X(P23_SD, "P23 SD", V_SNARE, 210.f, 24.f, 1.f, ("BPF", "RELEASE", "MOD", "MIX", "SPECTRUM", "RATE", "HOLD", "RESO", "", ""), \
	  (0.5f, 0.45f, 0.f, 0.65f, 0.6f, 0.6f, 0.f, 0.6f, 0.5f, 0.5f), "PULSAR-23 SNARE (Soma; press = MOD and the drone)") \
	X(P23_CLAP, "P23 CLAP", V_CLAP, 0.f, 0.f, 1.f, ("BPF", "RELEASE", "MOD", "CLAP", "SPECTRUM", "RATE", "HOLD", "RESO", "", ""), \
	  (0.5f, 0.45f, 0.f, 0.6f, 0.75f, 0.6f, 0.f, 0.4f, 0.5f, 0.5f), "PULSAR-23 CLAP (Soma)") \
	X(P23_HHT, "P23 HHT", V_CH, 0.f, 0.f, 1.f, ("TUNE", "RELEASE", "MOD", "HPF", "WARP", "RATE", "HOLD", "RESO", "", ""), \
	  (0.6f, 0.3f, 0.f, 0.6f, 0.4f, 0.7f, 0.f, 0.4f, 0.5f, 0.5f), "PULSAR-23 HI-HAT (Soma; press = MOD and the drone)") \
	X(P23_CYM, "P23 CYM", V_CYMBAL, 0.f, 0.f, 1.f, ("TUNE", "RELEASE", "MOD", "HPF", "WARP", "RATE", "HOLD", "RESO", "", ""), \
	  (0.45f, 0.7f, 0.25f, 0.5f, 0.6f, 0.75f, 0.f, 0.5f, 0.5f, 0.5f), "PULSAR-23 CYMBAL (Soma; press = MOD and the drone)")
#ifdef BOITES_CORPS
	void startPulsar() {
		e[0] = 1.f;
		e[1] = kind == P23_BD || kind == P23_BASS ? 1.f : 0.f;
		s[4] = 0.f;
		if (kind == P23_BASS)  // (lot 25) its feedback starts from rest: struck again, the last cycle threw it 5 V the wrong way
			s[2] = s[3] = 0.f;
		ph[0] = 0.f;
		hits = kind == P23_CLAP ? static_cast<int>(4.99f * p[3]) : 0;
		next = static_cast<int>(0.011f * sr);
	}
	void tickPulsar() {
		k[0] = fall(expo(0.03f, 9.f, p[1]));
		w[0] = 0.1f * std::pow(50000.f, p[5]);
		switch (kind) {
			case P23_BD:
				k[1] = fall(expo(0.35f, 0.05f, p[3]) + 0.25f * p[3]);
				break;
			case P23_BASS:
				k[1] = fall(expo(0.15f, 0.04f, p[4]));
				f[0].set(expo(50.f, 12000.f, p[3]) * (1.f + 2.f * p[4] * e[1]), expo(0.7f, 14.f, p[7]), sr);
				break;
			case P23_SD: case P23_CLAP:
				w[1] = expo(300.f, 30000.f, p[4]);
				f[0].set(kind == P23_SD ? hz : 1150.f * tuneBy(24.f), expo(0.6f, kind == P23_SD ? 60.f : 14.f, p[7]), sr);
				f[1].set(1800.f, 0.7f, sr);
				w[2] = std::sqrt(f[0].k);
				break;
			default:
				w[1] = 1500.f * std::pow(28.f, p[0]) * std::exp2(pitch);
				f[0].set(expo(1200.f, 14000.f, p[3]), expo(0.7f, 10.f, p[7]), sr);
		}
	}
	float runPulsar() {
		// The modulator: a triangle, or the register's steps.
		ph[3] += w[0] * dt;
		if (ph[3] >= 1.f) {
			ph[3] -= std::floor(ph[3]);
			int b = 0;
			for (int i = 0; i < 4; i++)
				b = b * 2 + chaos.bit();
			s[1] = static_cast<float>(b) / 7.5f - 1.f;
		}
		float m = tri(ph[3] + 0.25f), y = 0.f, mod = p[2] * p[2];
		switch (kind) {
			case P23_BD: {
				m = p[7] > 0.f ? mix(m, s[1], p[7]) : m;
				float fr = hz * (1.f + 7.f * p[3] * p[3] * e[1]);
				turn(0, fr * (1.f + 4.f * mod * m));
				float t = tri(ph[0]), d = p[4];
				if (d < 0.5f)
					y = mix(t, sine(ph[0]), 2.f * d);
				else {
					float g = 1.f + 24.f * (2.f * d - 1.f) * (2.f * d - 1.f);
					y = mix(sine(ph[0]), tanhF(g * sine(ph[0])), sat01(8.f * d - 4.f));
				}
				y *= e[0];
				break;
			}
			case P23_BASS: {
				float sh = p[4];
				turn(0, hz * fexp2(1.5f * sh * sh * e[1]));
				// The feedback on its own phase: a sine that leans to a saw, never past noise.
				float o = sine(ph[0] + 0.22f * sh * (s[2] + s[3]) * 0.5f + 0.9f * mod * m);
				s[3] = s[2];
				s[2] = o;
				float g = 1.f + 3.f * sh;
				f[0].run(tanhF(g * o) - 0.12f * tanhF(f[0].bp));
				y = 1.15f * tanhF(0.95f * f[0].lp) * e[0];
				break;
			}
			case P23_SD: case P23_CLAP: {
				float n = white();
				s[0] += 0.08f * (n - s[0]);
				float pink = 0.45f * n + 2.4f * s[0];
				float clock = w[1] * fexp2(3.f * mod * m);
				float spec = reg.run(clock, sr);
				float x = kind == P23_SD ? mix(pink, spec, p[3]) : 0.3f * pink + 0.8f * spec;
				if (hits > 0 && --next <= 0) {
					hits--;
					next = static_cast<int>(0.011f * sr);
					s[4] = 0.f;
				}
				float env = e[0];
				if (kind == P23_CLAP) {
					s[4] += dt;
					if (hits > 0)
						env *= std::exp(-s[4] * 220.f);  // the attack cut in slices
				}
				if (kind == P23_SD) {
					f[0].run(0.35f * x * env + 14.f * peak(0.0008f) * p[7]);
					f[1].run(x * env);
					y = 0.95f * tanhF(1.1f * f[0].bp * w[2] * 2.2f) + 0.45f * f[1].hp;
				}
				else {
					f[0].run(x * env);
					y = 1.8f * f[0].bp * w[2];
				}
				break;
			}
			default: {
				float clock = w[1] * fexp2(3.f * mod * m);
				float x = reg.run(clock, sr);
				// WARP folds the noise on a tone of its own clock: from hiss to a metal grain (est.).
				turn(0, 0.37f * clock);
				x = mix(x, sine(0.25f * x + ph[0]) * (x > 0.f ? 1.f : -0.6f), p[4]);
				f[0].run(x * e[0]);
				y = 0.9f * f[0].hp * (0.45f + 0.55f * f[0].k);
			}
		}
		float hold = 8.f * p[6] * p[6] * p[6];
		bool held = press > 0.02f || age * dt < hold;
		if (!held)
			e[0] *= k[0];
		e[1] *= k[1];
		return (0.25f + 0.75f * vel) * y;
	}
#endif
