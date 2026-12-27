// FORÊT — FAUNA: who plays in a forest (lot 2512d). Read INSIDE boites::Voice (Boites.hpp).
// Sources [FAUNA] (ref/moteurs/fauna/SOURCES.md): a field cricket sings at 4.8 kHz, pulses of 15 to 20 ms with as much silence,
// three to five a chirp; a cicada buckles the four ribs of its tymbal one after the other, 234 pulses a second at
// 4.3 kHz, the tymbal and its air sac together a resonance of Q 12.5 (Young and Bennet-Clark, 1995); a great spotted
// woodpecker strikes up to 40 times a second, faster and softer to the end, under a second; a grey tree frog
// repeats 10 to 70 pulses a second; a bullfrog calls in notes with a pulsed envelope. (est.): the grouse (its wings beat the air, slow then
// fast), the coqui's two notes, the bird's two voices, the snake's rattle, the shrimp, the trunk, the trees.
//   FAR  from the ear to the other side of the clearing: the top is lost, the trunks answer.
#define BOITE_FAUNA(X) \
	X(FAU_GROU, "FA GROUS", V_KICK, 46.2493f, 18.f, 1.f, ("TUNE", "DECAY", "BEATS", "RUSH", "FEATHERS", "FAR", "", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.5f, 0.35f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "FAUNA GROUSE (its wings drum the air; press = BEATS)") \
	X(FAU_SHRM, "FA SHRMP", V_SNARE, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "SNAP", "COLONY", "BUBBLE", "FAR", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.6f, 0.6f, 0.25f, 0.5f, 0.5f, 0.5f, 0.5f), "FAUNA PISTOL SHRIMP (a claw that cracks the water; press = SNAP)") \
	X(FAU_CRKT, "FA CRICK", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "PULSES", "TEETH", "WINGS", "FAR", "", "", "", ""), \
	  (0.5f, 0.45f, 0.3f, 0.45f, 0.4f, 0.1f, 0.5f, 0.5f, 0.5f, 0.5f), "FAUNA CRICKET (press = PULSES)") \
	X(FAU_CICA, "FA CICAD", V_SHAKER, 0.f, 0.f, 1.f, ("TUNE", "LENGTH", "RATE", "RIBS", "SAC", "FAR", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.6f, 0.6f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f), "FAUNA CICADA (four ribs that buckle; press = RATE)") \
	X(FAU_SNAK, "FA SNAKE", V_OH, 0.f, 0.f, 1.f, ("TUNE", "LENGTH", "RATE", "RINGS", "HISS", "FAR", "", "", "", ""), \
	  (0.5f, 0.45f, 0.45f, 0.5f, 0.35f, 0.1f, 0.5f, 0.5f, 0.5f, 0.5f), "FAUNA RATTLESNAKE (press = RATE)") \
	X(FAU_PECK, "FA PECKR", V_WOOD, 440.f, 24.f, 1.f, ("TUNE", "DECAY", "BLOWS", "RUSH", "BARK", "FAR", "", "", "", ""), \
	  (0.5f, 0.5f, 0.3f, 0.5f, 0.45f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f), "FAUNA WOODPECKER (a dead trunk; press = BLOWS)") \
	X(FAU_FROG, "FA FROG", V_CONGA, 293.665f, 24.f, 1.f, ("TUNE", "LENGTH", "CROAK", "LEAP", "SAC", "FAR", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.35f, 0.5f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f), "FAUNA TREE FROG (press = CROAK)") \
	X(FAU_BULL, "FA BULLF", V_BASS, 87.3071f, 30.f, 1.f, ("TUNE", "LENGTH", "CROAK", "MOUTH", "SAC", "FAR", "", "", "", ""), \
	  (0.5f, 0.5f, 0.35f, 0.5f, 0.45f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "FAUNA BULLFROG (press = CROAK)") \
	X(FAU_BIRD, "FA BIRD", V_FX, 2093.005f, 24.f, 1.f, ("TUNE", "LENGTH", "SWEEP", "NOTES", "TWO", "FAR", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.4f, 0.35f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "FAUNA BIRD (two voices in one throat; press = SWEEP)")
#ifdef BOITES_CORPS
	void startFauna() {
		e[0] = e[1] = e[2] = 1.f;
		pos = 0;
		next = 1;
		s[0] = s[1] = s[2] = 0.f;
		w[5] = 1.f;
		w[6] = 0.f;
		hush();
		s[3] = 0.f;
		if (kind == FAU_SNAK)
			ph[0] = s[0] = 1.f;  // (relecture) the first ring claps at the hit
	}
	void tickFauna() {
		static const float len[9] = {0.3f, 0.26f, 0.1f, 0.13f, 0.34f, 0.09f, 0.22f, 0.4f, 0.24f};
		const float tl = len[kind - FAU_GROU] * expo(0.25f, 4.f, p[1]), t = age * dt;
		const float shift = kPitch[kind].semis > 0.f ? 1.f : tuneBy(24.f);
		w[1] = tl;
		k[0] = fall(tl);
		k[1] = fall(kind == FAU_SHRM ? 0.004f + 0.04f * p[2] * p[2] : kind == FAU_GROU ? 0.05f : 0.005f);
		k[2] = fall(0.05f);
		switch (kind) {
			case FAU_GROU:
				// The air that rushes back between the wings: one low swing, a little down.
				m[0].tune(hz * (1.f + 0.7f * std::exp(-w[6] * dt / 0.014f)), tl, sr);
				m[1].tune(2.1f * hz, 0.35f * tl, sr);
				f[0].set(700.f, 0.7f, sr);
				break;
			case FAU_SHRM:
				f[0].set(5200.f * shift, 0.7f, sr);
				f[1].set(1500.f * shift, 0.7f, sr);
				m[7].tune(260.f * shift * std::exp2(1.9f * (1.f - std::exp(-t / 0.03f))), 0.7f * tl, sr);  // the hole in the water shuts: its note climbs
				break;
			case FAU_CRKT:
				w[0] = 4800.f * shift * dt;
				g[0] = std::exp(-3.4f * p[4]);
				f[0].set(4800.f * shift, 3.f, sr);
				break;
			case FAU_CICA:
				w[0] = expo(60.f, 900.f, p[2]) * dt;  // 234 a second at the middle
				f[0].set(4300.f * shift, 1.f + 24.f * p[4] * p[4], sr);
				f[1].set(4300.f * shift * 1.9f, 5.f, sr);
				break;
			case FAU_SNAK:
				w[0] = expo(18.f, 160.f, p[2]) * shift * dt;
				f[0].set(6800.f * shift, 1.1f, sr);
				f[1].set(3000.f * shift, 0.7f, sr);
				break;
			case FAU_PECK: {
				// A trunk is not a bar: its partials are close, short, and depend on where it is rotten.
				static const float r[5] = {1.f, 1.62f, 2.31f, 3.37f, 4.6f};
				for (int i = 0; i < 5; i++)
					m[i].tune(hz * r[i], tl / (1.f + 0.45f * i), sr);
				f[0].set(2600.f, 0.8f, sr);
				break;
			}
			case FAU_FROG: {
				const float x = t / tl;
				// Two notes, the second a leap higher; each a train of pulses.
				w[0] = hz * (x > 0.42f ? std::exp2(1.2f * p[3]) : 1.f) * dt;
				w[2] = expo(8.f, 95.f, p[2]) * dt;
				w[3] = x < 0.38f ? 1.f : x < 0.42f ? 0.f : x < 1.f ? 1.f : 0.f;
				f[0].set(3.f * hz, 1.5f + 5.f * p[4], sr);
				break;
			}
			case FAU_BULL: {
				w[0] = hz * dt;
				w[2] = expo(6.f, 60.f, p[2]) * dt;
				const float x = t / tl;
				w[3] = x < 0.75f ? 1.f : 0.f;
				f[0].set(2.2f * hz * mix(0.8f, 1.6f, p[3]), 2.f + 5.f * p[4], sr);
				f[1].set(expo(700.f, 2300.f, p[3]), 4.f, sr);
				break;
			}
			default: {
				const int notes = 1 + static_cast<int>(4.99f * p[3]);
				const float x = t / tl * notes;
				const int at = static_cast<int>(x);
				const float in = x - at;
				w[3] = at < notes ? sine(0.5f * (in / 0.8f > 1.f ? 1.f : in / 0.8f)) : 0.f;
				// Every note its own way: up, down, a hook.
				const float way = at & 1 ? 1.f - in : in, hook = (2.f * in - 1.f) * (2.f * in - 1.f);
				w[0] = hz * std::exp2(1.6f * p[2] * (at % 3 == 2 ? hook : way) + 0.25f * p[2] * static_cast<float>(at % 3)) * dt;
				w[2] = hz * 0.667f * std::exp2(-1.1f * p[2] * way) * dt;
			}
		}
		f[2].set(expo(18000.f, 1300.f, p[5]) + (kind == FAU_CRKT || kind == FAU_CICA || kind == FAU_BIRD ? 3500.f : 0.f), 0.7f, sr);
	}
	float runFauna() {
		const float n = white(), amp = 0.3f + 0.7f * vel;
		float y = 0.f;
		switch (kind) {
			case FAU_GROU: {
				if (due()) {
					const int beats = 1 + static_cast<int>(8.99f * p[2]);
					const float x = pos == 0 ? 1.f : 0.55f + 0.4f * static_cast<float>(pos) / beats;
					m[0].re += x;
					m[1].re += 0.3f * x;
					e[1] = x;
					w[6] = 0.f;
					pos++;
					next = pos < beats ? secs(mix(0.09f, 0.22f * std::pow(0.72f, static_cast<float>(pos)) + 0.028f, p[3])) : 0;
				}
				w[6] += 1.f;
				f[0].run(n);
				// The feathers: air cut by the wing, before and after the stroke.
				y = m[0].run(0.f) + m[1].run(0.f) + (0.2f + 2.4f * p[4]) * e[1] * (0.6f * f[0].bp + 0.6f * f[0].lp);
				e[0] = 0.f;
				break;
			}
			case FAU_SHRM: {
				if (due()) {
					const float x = pos == 0 ? 1.f : (0.2f + 0.7f * u01() * u01()) * e[0];
					e[1] = x > e[1] ? x : e[1];
					e[2] = pos == 0 ? 1.f : e[2];
					if (pos == 0)
						m[7].re += 2.6f * p[4];
					ring(pos % 7, 2300.f * tuneBy(24.f) * std::exp2(1.4f * rnd.next()), 0.012f, 0.6f * p[4] * x);
					pos++;
					next = e[0] > 0.01f && p[3] > 0.02f ? secs(expo(0.03f, 0.0022f, p[3]) * 2.f * u01()) : 0;
				}
				f[0].run(n);
				f[1].run(n);
				y = 1.8f * e[1] * (0.8f * f[0].bp + 0.6f * f[0].hp) + (0.4f + 1.4f * p[2]) * e[2] * e[2] * f[1].bp + rings();
				e[0] *= k[0];
				break;
			}
			case FAU_CRKT: {
				if (due()) {
					const int pulses = 1 + static_cast<int>(4.99f * p[2]);
					s[1] = 0.017f * expo(0.4f, 2.5f, p[1]);  // this pulse's length
					s[2] = static_cast<float>(age);
					pos++;
					next = pos < pulses ? secs(2.f * s[1]) : 0;
				}
				const float x = (static_cast<float>(age) - s[2]) * dt / s[1], in = x < 1.f ? sine(0.5f * std::sqrt(x)) : 0.f;
				// One tooth of the file a cycle; the scraper slips, the wings ring on.
				ph[0] += w[0] * (1.f - 0.05f * x * (x < 1.f ? 1.f : 0.f)) * (1.f + 0.5f * p[3] * p[3] * n);
				ph[0] -= std::floor(ph[0]);
				const float to = in * (1.f - 0.5f * p[3] * (0.5f + 0.5f * rnd.next()));
				s[0] += (to > s[0] ? 1800.f : 1800.f * g[0]) * dt * (to - s[0]);  // WINGS: they ring on after the teeth
				const float a = sine(ph[0]);
				f[0].run(n);
				y = 0.9f * s[0] * (a + 1.5f * p[4] * (a * a - 0.5f) + 0.7f * p[4] * sine(3.f * ph[0])) + 1.6f * p[3] * p[3] * s[0] * f[0].bp;
				e[0] = next > 0 || s[0] > 1e-4f || x < 1.f ? 1.f : 0.f;
				break;
			}
			case FAU_CICA: {
				const bool on = age * dt < 0.75f * w[1];
				s[0] += 250.f * dt * ((on ? 1.f : 0.f) - s[0]);
				ph[0] += w[0];
				float tick1 = 0.f;
				if (ph[0] >= 1.f) {
					ph[0] -= std::floor(ph[0]);
					pos = 0;
				}
				// The ribs buckle in turn, a little weaker each.
				const float at = 0.16f * static_cast<float>(pos);
				if (pos < 1 + static_cast<int>(3.99f * p[3]) && ph[0] >= at) {
					tick1 = 1.f - 0.18f * pos;
					pos++;
					e[1] = s[0] > 1e-4f ? tick1 : 0.f;  // (the ribs of a cicada that has stopped are still)
				}
				f[0].run(s[0] * (6.f * tick1 + 1.3f * e[1] * n) * (0.6f + 1.8f * p[4]));
				f[1].run(s[0] * (2.f * tick1 + e[1] * n));
				y = 1.4f * f[0].bp + 0.5f * f[1].bp;
				e[0] = on || s[0] > 1e-4f ? 1.f : 0.f;
				next = 0;
				break;
			}
			case FAU_SNAK: {
				const bool on = age * dt < 0.75f * w[1];
				s[0] += 90.f * dt * ((on ? 1.f : 0.f) - s[0]);
				ph[0] += w[0] * (1.f + 0.2f * n);
				if (ph[0] >= 1.f) {
					ph[0] -= std::floor(ph[0]);
					e[1] = s[0] > 1e-4f ? 1.f : 0.f;
					pos = 1 + static_cast<int>(7.99f * p[3]);  // the rings that still have to clap in this shake
				}
				if (pos > 0 && rnd.next() > 1.f - 1800.f * dt) {
					pos--;
					e[1] = s[0] > 1e-4f ? 0.4f + 0.6f * u01() : 0.f;
				}
				f[0].run(e[1] * n);
				f[1].run(n);
				y = s[0] * (2.2f * f[0].bp + 0.6f * f[0].hp + 0.9f * p[4] * f[1].hp * (0.5f + 0.5f * p[4]));
				e[0] = on || s[0] > 1e-4f ? 1.f : 0.f;
				next = 0;
				break;
			}
			case FAU_PECK: {
				if (due()) {
					const int blows = 1 + static_cast<int>(17.99f * p[2]);
					const float x = static_cast<float>(pos) / blows, hard = 1.f - 0.75f * p[3] * x;
					float a = 0.7f * hard;
					for (int i = 0; i < 5; i++) {
						m[i].re += (i & 1 ? -a : a) * (0.85f + 0.3f * u01());
						a *= 0.4f + 0.5f * p[4];
					}
					e[1] = hard;
					pos++;
					next = pos < blows ? secs(mix(0.052f, 0.062f - 0.04f * std::sqrt(x), p[3])) : 0;
				}
				f[0].run(n);
				y = rings() + (0.2f + 1.5f * p[4]) * e[1] * f[0].bp;
				e[0] = 0.f;
				break;
			}
			case FAU_FROG: case FAU_BULL: {
				const bool bull = kind == FAU_BULL;
				ph[0] += w[0];
				ph[0] -= std::floor(ph[0]);
				ph[1] += w[2];
				ph[1] -= std::floor(ph[1]);
				s[0] += (bull ? 80.f : 350.f) * dt * (w[3] - s[0]);
				// The cords shut once a turn; the sac fills and empties at the pace of the croak.
				const float cord = ph[0] < 0.4f ? sine(0.5f * ph[0] / 0.4f) : 0.f, x = cord * cord - 0.2f;
				const float puls = bull ? 1.f - 0.85f * p[2] * (0.5f + 0.5f * sine(ph[1] + 0.25f)) : std::exp(-(3.5f * p[2]) * ph[1]) * (ph[1] < 0.06f ? ph[1] / 0.06f : 1.f);
				f[0].run(s[0] * puls * x);
				if (bull) {
					f[1].run(s[0] * puls * x);
					y = 0.9f * f[0].bp + 1.5f * p[3] * f[1].bp + 0.9f * p[4] * s[0] * puls * sine(ph[0]) + 0.25f * f[0].lp;
				}
				else
					y = 1.5f * f[0].bp + 0.8f * (1.f - 0.6f * p[4]) * s[0] * puls * sine(ph[0]) + 0.35f * f[0].lp;
				e[0] = age * dt < w[1] || s[0] > 1e-4f ? 1.f : 0.f;
				next = 0;
				break;
			}
			default: {
				s[0] += 500.f * dt * (w[3] - s[0]);
				ph[0] += w[0];
				ph[0] -= std::floor(ph[0]);
				ph[1] += w[2];
				ph[1] -= std::floor(ph[1]);
				const float a = sine(ph[0]), b = sine(ph[1]);
				// The two sides of the syrinx, and what they make together when both blow.
				y = s[0] * ((0.9f - 0.35f * p[4]) * a + 0.7f * p[4] * b + 0.8f * p[4] * p[4] * a * b + 0.1f * a * a * a);
				e[0] = age * dt < w[1] || s[0] > 1e-4f ? 1.f : 0.f;
				next = 0;
			}
		}
		e[1] *= k[1];
		e[2] *= k[2];
		hits = next > 0 ? 1 : 0;
		if (p[5] > 0.005f) {
			f[2].run(y);
			y = halo(mix(y, f[2].lp, sat01(4.f * p[5])), p[5]);
		}
		return amp * y;
	}
#endif
