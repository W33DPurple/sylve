// FORÊT — the hard box (lot 2512): the distorted kicks, snare and metals of hardcore, tribe and speedcore. No machine is
// copied: it is the studio recipe, played live. Read INSIDE boites::Voice (Boites.hpp).
// Sources: [HO] thehardcoreoverdogs, "Production tutorial: how to create 90s gabber kicks": a TR-909 kick pushed 40 dB
// and more over the limit, distortion again, then an EQ that cuts the mids and lifts the bass. [RN] the Renoise
// forum, "Perfect gabber kicks": distortion and EQ in turn, several times, a resonant filter for the tone, a very
// fast fall of the pitch, bit crushing, the kick and its buzz kept apart.
// So: a sine that falls, a first clipper, an EQ, a second clipper. The clipped tail lasts as long as the sine is
// over the clipper's corner: DRIVE lengthens it, as in the studio. (est.): every number.
//   GABBER K  the two clippers, MID the bell between them     PIEP K   a resonant peak that sings a harmonic
//   SAW K     a folded saw, a second one that rasps           TRIBE K  a dry punch, a knock, a held round tail
//   TERROR K  its octave, few bits, a slow clock              HC SNARE a snare clipped whole, cut by a gate
//   ANVIL     six bars of metal into the clipper
#define BOITE_HARD(X) \
	X(HC_GAB, "GABBER K", V_KICK, 51.9131f, 18.f, 1.f, ("TUNE", "DECAY", "DRIVE", "PUNCH", "MID", "MID FRQ", "CLIP", "TONE", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.5f, 0.45f, 0.45f, 0.4f, 0.6f, 0.5f, 0.5f), "GABBER KICK (two clippers and the EQ between; press = DRIVE)") \
	X(HC_PIEP, "PIEP K", V_KICK, 55.f, 18.f, 1.f, ("TUNE", "DECAY", "PIEP", "PUNCH", "HARMONIC", "DRIVE", "GLIDE", "TONE", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.45f, 0.45f, 0.5f, 0.45f, 0.65f, 0.5f, 0.5f), "PIEP KICK (uptempo: a harmonic screams in the tail; press = PIEP)") \
	X(HC_SAW, "SAW K", V_KICK, 51.9131f, 18.f, 1.f, ("TUNE", "DECAY", "TEETH", "PUNCH", "RASP", "DRIVE", "TONE", "", "", ""), \
	  (0.5f, 0.45f, 0.45f, 0.5f, 0.4f, 0.4f, 0.55f, 0.5f, 0.5f, 0.5f), "SAW KICK (zaag: a folded saw; press = TEETH)") \
	X(HC_TRIB, "TRIBE K", V_KICK, 48.9994f, 18.f, 1.f, ("TUNE", "TAIL", "DRIVE", "PUNCH", "KNOCK", "KNK FRQ", "GROWL", "TONE", "", ""), \
	  (0.5f, 0.6f, 0.4f, 0.55f, 0.4f, 0.4f, 0.35f, 0.5f, 0.5f, 0.5f), "TRIBE KICK (punch, knock and a held tail; press = DRIVE)") \
	X(HC_TERR, "TERROR K", V_KICK, 58.2705f, 18.f, 1.f, ("TUNE", "DECAY", "CRUSH", "PUNCH", "BITS", "OCTAVE", "DRIVE", "TONE", "", ""), \
	  (0.5f, 0.4f, 0.4f, 0.55f, 0.45f, 0.4f, 0.55f, 0.65f, 0.5f, 0.5f), "TERROR KICK (speedcore: octave, bits, clock; press = CRUSH)") \
	X(HC_SNR, "HC SNARE", V_SNARE, 208.f, 24.f, 1.f, ("TUNE", "DECAY", "DRIVE", "NOISE", "GATE", "SWEEP", "TONE", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.5f, 0.6f, 0.45f, 0.6f, 0.5f, 0.5f, 0.5f), "HARDCORE SNARE (clipped whole, gated; press = DRIVE)") \
	X(HC_ANV, "ANVIL", V_METAL, 311.127f, 30.f, 1.f, ("TUNE", "DECAY", "DRIVE", "SPREAD", "HARD", "THUMP", "TONE", "", "", ""), \
	  (0.5f, 0.45f, 0.4f, 0.4f, 0.6f, 0.35f, 0.6f, 0.5f, 0.5f, 0.5f), "ANVIL (industrial: struck bars, clipped; press = DRIVE)")
#ifdef BOITES_CORPS
	void startHard() {
		e[0] = e[1] = e[2] = 1.f;
		s[0] = s[1] = s[2] = s[3] = 0.f;
	}
	void tickHard() {
		const float d = p[1];
		k[1] = fall(kind == HC_TERR ? 0.06f : 0.1f);
		k[2] = fall(0.02f);
		w[1] = 4.2f * p[3] * p[3] + 0.4f;  // PUNCH: how far the pitch falls, octaves
		auto push = [](float x) { return expo(1.6f, 160.f, x); };  // 4 .. 44 dB
		switch (kind) {
			case HC_GAB:
				k[0] = fall(expo(0.12f, 2.4f, d));
				w[0] = push(p[2]);
				w[2] = expo(1.f, 7.f, p[6]);
				f[0].set(expo(220.f, 2600.f, p[5]), 1.8f, sr);
				f[1].set(110.f, 0.7f, sr);
				f[2].set(expo(700.f, 14000.f, p[7]), 0.7f, sr);
				break;
			case HC_PIEP: {
				k[0] = fall(expo(0.12f, 2.4f, d));
				w[0] = push(p[5]);
				k[2] = fall(expo(0.03f, 0.9f, p[6]));
				float n = std::floor(expo(5.f, 40.f, p[4]) + 0.5f);  // a harmonic of the kick: always in its key
				w[2] = n;
				float at = hz * n * fexp2(2.6f * p[6] * e[2]);
				f[0].set(at, 14.f, sr);
				f[1].set(260.f, 0.7f, sr);
				f[2].set(expo(900.f, 15000.f, p[7]), 0.7f, sr);
				break;
			}
			case HC_SAW:
				k[0] = fall(expo(0.12f, 2.4f, d));
				w[0] = push(0.75f * p[5]);
				w[2] = 0.25f + 2.2f * p[2] * p[2];
				w[3] = 1.f + 0.5f * p[4] * p[4];
				f[0].set(190.f, 0.7f, sr);
				f[2].set(expo(500.f, 13000.f, p[6]), 0.7f, sr);
				break;
			case HC_TRIB:
				// TAIL: held, then cut in 40 ms (the hand on the sampler's gate).
				w[3] = expo(0.05f, 0.8f, d);
				k[0] = age * dt < w[3] ? 1.f : fall(0.04f);
				k[1] = fall(0.075f);
				k[2] = fall(0.055f);
				w[0] = expo(1.05f, 30.f, p[2]);
				w[2] = expo(140.f, 1100.f, p[5]);
				f[0].set(w[2], 5.f, sr);
				f[2].set(expo(260.f, 9000.f, p[7]), 0.8f, sr);
				break;
			case HC_TERR:
				k[0] = fall(expo(0.08f, 1.6f, d));
				w[0] = push(p[6]);
				w[2] = expo(24000.f, 1100.f, p[2]) * dt;
				w[3] = std::exp2(5.f - 4.5f * p[4]);
				f[2].set(expo(900.f, 15000.f, p[7]), 0.7f, sr);
				break;
			case HC_SNR:
				k[0] = fall(expo(0.08f, 0.8f, d));
				k[2] = fall(expo(0.12f, 2.f, d));
				w[0] = expo(1.2f, 60.f, p[2]);
				w[1] = 1.8f * p[5] * p[5];
				w[2] = expo(0.04f, 0.6f, p[4]);
				f[0].set(1100.f, 0.7f, sr);
				f[2].set(expo(1200.f, 15000.f, p[6]), 0.7f, sr);
				if (age * dt > w[2])
					k[0] = k[2] = fall(0.02f);
				break;
			default: {
				static const float a[6] = {1.f, 1.483f, 1.932f, 2.546f, 2.63f, 3.897f}, b[6] = {1.f, 2.756f, 5.404f, 8.933f, 6.27f, 11.34f};
				for (int i = 0; i < 6; i++)
					m[i].tune(hz * mix(a[i], b[i], p[3]), expo(0.06f, 3.5f, d) / (1.f + 0.25f * i), sr);
				k[0] = k[1] = fall(0.09f);
				w[0] = expo(1.2f, 40.f, p[2]);
				w[2] = expo(0.0025f, 0.00012f, p[4]);
				f[2].set(expo(900.f, 15000.f, p[6]), 0.7f, sr);
			}
		}
		f[3].set(28.f, 0.7f, sr);
	}
	float runHard() {
		float y = 0.f;
		if (kind <= HC_TERR)
			turn(0, hz * fexp2(w[1] * e[1]));
		switch (kind) {
			case HC_GAB: {
				float a = tanhF(w[0] * (sine(ph[0]) * e[0] + 0.02f * e[0]));
				f[0].run(a);
				f[1].run(a);
				a += 1.6f * p[4] * f[0].bp + 0.5f * f[1].lp - 0.35f * p[4] * a;
				y = clipF(0.45f * w[2] * a);
				break;
			}
			case HC_PIEP: {
				float a = tanhF(w[0] * sine(ph[0]) * e[0]);
				f[0].run(a);
				f[1].run(a);
				y = clipF(0.62f * mix(a, f[1].lp, 0.8f * p[2]) + 0.1f * p[2] * w[2] * f[0].bp * (1.f - 0.5f * e[1]) / 1.6f);
				break;
			}
			case HC_SAW: {
				turn(1, hz * w[3] * fexp2(w[1] * e[1]));
				float d = hz * dt;
				float a = 0.8f * saw(ph[0], d) + (p[4] > 0.f ? 0.8f * sat01(4.f * p[4]) * saw(ph[1], d) * sine(ph[0]) : 0.f);
				a = sine(w[2] * a * (0.4f + 0.6f * e[0]));
				f[0].run(a);
				y = tanhF(w[0] * e[0] * (0.75f * f[0].hp + 0.35f * f[0].lp + 0.45f * sine(ph[0])));
				break;
			}
			case HC_TRIB: {
				float o = sine(ph[0]);
				// GROWL: the tail's third and fifth harmonics, moving with it.
				float a = o + p[6] * (0.4f * sine(3.f * ph[0]) + 0.28f * sine(5.f * ph[0]) * (1.f - e[1]));
				y = tanhF(w[0] * a) / tanhF(w[0]);
				f[0].run(e[2] * sine(ph[1]) * 0.5f + (age * dt < 0.0008f ? 1.f : 0.f));
				turn(1, w[2] * (1.f + 0.8f * e[2]));
				y = clipF(0.72f * y * e[0] * (0.78f + 0.22f * e[1]) + 1.8f * p[4] * f[0].bp);
				break;
			}
			case HC_TERR: {
				float o = sine(ph[0]) * e[0];
				o = mix(o, 1.25f * (std::fabs(o) - 0.35f * e[0]) + 0.35f * o, p[5]);
				s[0] += w[2];
				if (s[0] >= 1.f) {
					s[0] -= std::floor(s[0]);
					s[1] = std::floor(tanhF(w[0] * o) * w[3] + 0.5f) / w[3];
				}
				y = clipF(s[1]);
				break;
			}
			case HC_SNR: {
				float up = fexp2(w[1] * e[1]);
				turn(0, hz * up);
				turn(1, 1.62f * hz * up);
				f[0].run(white());
				y = tanhF(w[0] * (e[0] * (0.6f * sine(ph[0]) + 0.35f * sine(ph[1])) + 1.1f * p[3] * e[2] * f[0].hp));
				break;
			}
			default: {
				float x = mallet(w[2]), a = 0.f;
				for (int i = 0; i < 6; i++)
					a += m[i].run(x * (i ? 0.5f + 0.2f * p[4] : 0.7f));
				turn(0, 0.25f * hz * (1.f + 1.5f * e[0]));
				a += 2.2f * p[5] * p[5] * e[0] * sine(ph[0]);
				y = tanhF(w[0] * a) / tanhF(w[0]) * 0.9f;
				e[2] = 0.f;
			}
		}
		f[2].run(y);
		f[3].run(f[2].lp);
		for (int i = 0; i < 3; i++)
			e[i] *= k[i];
		return (0.25f + 0.75f * vel) * f[3].hp;
	}
#endif
