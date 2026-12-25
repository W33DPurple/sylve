// FORÊT — PAPER: a carton, sheets, tape, scissors (lot 2512d). Read INSIDE boites::Voice (Boites.hpp).
// Sources [PAPER] (ref/moteurs/paper/SOURCES.md): crumpled paper sounds by facets that buckle at once; the energies of
// its clicks follow a power law, p(E) = E^-a with a between 1.3 and 1.6, the same for a small sheet and a big one,
// for the start and the end (Houle and Sethna, 1996); most are nothing, a few are everything. (est.): the resonances of
// the sheets and of the carton, the speed of a tear, the grip and slip of a tape, the times of the gestures.
//   STIFF   from tissue to card: where the sheet answers;  GRAIN   how few and how big the clicks (the law's a);
//   AIR     what the sheet blows;                          BOX     the carton under it.
#define PAP_NOMS ("TUNE", "DECAY", "STIFF", "GRAIN", "AIR", "BOX", "", "", "", "")
#define BOITE_PAPER(X) \
	X(PAP_BOX, "PP BOX", V_KICK, 65.4064f, 18.f, 1.f, PAP_NOMS, \
	  (0.5f, 0.5f, 0.4f, 0.4f, 0.4f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "PAPER CARTON (a big box and a fist; press = STIFF)") \
	X(PAP_TUBE, "PP TUBE", V_TOM, 146.832f, 24.f, 1.f, PAP_NOMS, \
	  (0.5f, 0.5f, 0.5f, 0.2f, 0.35f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "PAPER TUBE (the palm on a roll of cardboard; press = STIFF)") \
	X(PAP_SLAP, "PP SLAP", V_SNARE, 0.f, 0.f, 1.f, PAP_NOMS, \
	  (0.5f, 0.5f, 0.45f, 0.45f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "PAPER SLAP (a newspaper on the table; press = STIFF)") \
	X(PAP_CRUM, "PP CRUMP", V_SHAKER, 0.f, 0.f, 1.f, PAP_NOMS, \
	  (0.5f, 0.5f, 0.5f, 0.5f, 0.2f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f), "PAPER CRUMPLE (press = STIFF)") \
	X(PAP_TEAR, "PP TEAR", V_OH, 0.f, 0.f, 1.f, ("TUNE", "LENGTH", "STIFF", "GRAIN", "SPEED", "BOX", "", "", "", ""), \
	  (0.5f, 0.45f, 0.55f, 0.4f, 0.5f, 0.1f, 0.5f, 0.5f, 0.5f, 0.5f), "PAPER TEAR (it goes faster and faster; press = STIFF)") \
	X(PAP_CARD, "PP CARDS", V_CLAP, 0.f, 0.f, 1.f, ("TUNE", "LENGTH", "STIFF", "CARDS", "RUSH", "BOX", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.45f, 0.6f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f), "PAPER CARDS (the riffle of a pack; press = STIFF)") \
	X(PAP_TAPE, "PP TAPE", V_FX, 0.f, 0.f, 1.f, ("TUNE", "LENGTH", "GRIP", "GRAIN", "SPEED", "ROLL", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.4f, 0.45f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "PAPER TAPE (pulled off its roll, it squeals; press = GRIP)") \
	X(PAP_SNIP, "PP SNIP", V_CH, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "STEEL", "GRAIN", "BLADES", "PAPER", "", "", "", ""), \
	  (0.5f, 0.45f, 0.5f, 0.35f, 0.65f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f), "PAPER SCISSORS (they slide, they shut; press = STEEL)")
#ifdef BOITES_CORPS
	void startPaper() {
		e[0] = e[1] = e[2] = 1.f;
		pos = 0;
		next = 1;
		s[0] = 0.f;
	}
	/// The strength of a click: energy E^-a from u 0..1, so amplitude u^(-1 / (2 (a - 1))), 1 at most.
	float paperClick(float grain) {
		const float a = mix(2.9f, 1.25f, grain), least = 0.03f;
		// Between `least` and 1: the inverse of the law cut at both ends.
		const float p1 = 2.f * (a - 1.f), lo = std::pow(least, -p1), u = u01();
		return std::pow(lo + u * (1.f - lo), -1.f / p1);
	}
	float paperLen() const {
		static const float len[8] = {0.34f, 0.2f, 0.3f, 0.24f, 0.36f, 0.2f, 0.36f, 0.13f};
		return len[kind - PAP_BOX] * expo(0.25f, 4.f, p[1]);
	}
	/// The blades: the place where they cross runs to the tip, their note climbs with it (est.).
	float snipAt(float t, float len) const {
		const float x = t / (0.55f * len);
		return x < 1.f ? 0.35f + 1.15f * x * x : 1.25f;
	}
	void tickPaper() {
		const float len = paperLen(), t = age * dt;
		const bool deep = kind <= PAP_TUBE;
		w[1] = len;
		k[0] = fall(len);
		k[1] = fall(kind == PAP_SNIP ? 0.012f : 0.007f);
		k[2] = fall(kind == PAP_SLAP ? 0.22f * len : 0.35f * len);
		// The sheet: three resonances, wide in tissue, narrower and lower in card.
		static const float r[3] = {1.f, 1.83f, 3.17f};
		const float at = (kind == PAP_SNIP ? 3300.f : kind == PAP_TAPE ? 1300.f : 1750.f) * (deep ? 1.f : tuneBy(24.f)) * (kind == PAP_SNIP ? snipAt(t, len) : std::exp2(1.1f - 1.8f * p[2]));
		for (int i = 0; i < 3; i++)
			f[i].set(at * r[i], kind == PAP_SNIP ? 2.f + 16.f * p[2] : 0.9f + 3.2f * p[2], sr);
		f[3].set(kind == PAP_SLAP ? expo(2400.f, 800.f, p[2]) : 900.f, 0.7f, sr);
		if (deep) {
			// The carton: its air, then its walls, soft (every partial short); the tube is shut by the palm: odd partials.
			static const float walls[6] = {1.f, 2.3f, 3.1f, 4.4f, 6.2f, 8.1f};
			const float drop = kind == PAP_BOX ? 1.f + 1.3f * std::exp(-t / 0.012f) : 1.f + 0.25f * std::exp(-t / 0.01f);
			for (int i = 0; i < 6; i++)
				m[i].tune(hz * (i ? 1.f : drop) * (kind == PAP_BOX ? walls[i] : 2.f * i + 1.f), len / (1.f + (kind == PAP_BOX ? 1.8f : 1.1f) * i), sr);
		}
		else {
			const float box = kind == PAP_TAPE ? 520.f : kind == PAP_SNIP ? 2650.f : 175.f;
			for (int i = 0; i < 3; i++)
				m[i].tune(box * tuneBy(12.f) * (1.f + 0.71f * i), (kind == PAP_SNIP ? 0.02f + 0.16f * p[2] * p[2] : 0.09f) / (1.f + 0.4f * i), sr);
		}
		if (kind == PAP_TAPE) {
			// Pulled: the glue holds, gives, holds; the pitch of its squeal wanders with the hand.
			w[2] = 640.f * tuneBy(24.f) * expo(0.4f, 2.4f, p[4]) * (1.f + 0.3f * sine(1.7f * t / len)) * dt;
		}
	}
	float throughSheet(float x) {
		float y = 0.f;
		static const float a[3] = {1.f, 0.8f, 0.55f};
		for (int i = 0; i < 3; i++) {
			f[i].run(x);
			y += a[i] * f[i].bp;
		}
		return y;
	}
	float runPaper() {
		const float n = white(), amp = 0.3f + 0.7f * vel, t = age * dt, len = w[1];
		float y = 0.f, click = 0.f, blow = 0.f;
		if (due()) {
			switch (kind) {
				case PAP_BOX: case PAP_TUBE:
					if (pos == 0) {
						const bool box = kind == PAP_BOX;
						float x = 0.9f;
						for (int i = 0; i < 6; i++) {
							m[i].re += x;
							x *= i == 0 ? (box ? 1.2f * p[5] : 0.1f + 1.1f * p[5]) : 0.75f;
						}
					}
					else
						e[1] = 0.8f * paperClick(p[3]) * e[0];
					// The card cracks here and there after the blow.
					next = e[0] > 0.05f && p[3] > 0.02f ? secs(expo(0.02f, 0.004f, p[3]) * 2.f * u01()) : 0;
					break;
				case PAP_CARD: {
					const int cards = 3 + static_cast<int>(21.99f * p[3]);
					e[1] = pos + 1 == cards ? 1.f : 0.5f + 0.3f * u01();
					for (int i = 0; i < 3; i++)
						m[i].re += (pos + 1 == cards ? 1.1f : 0.25f) * p[5];
					// They let go of the thumb faster and faster: RUSH.
					const float x = static_cast<float>(pos) / cards, each = len / cards;
					next = pos + 1 < cards ? secs(each * mix(1.f, 2.2f * (1.f - x) * (1.f - x) + 0.15f, p[4]) * (0.85f + 0.3f * u01())) : 0;
					break;
				}
				case PAP_SNIP:
					e[1] = pos == 0 ? 0.25f : 1.f;
					for (int i = 0; pos == 1 && i < 3; i++)
						m[i].re += (i & 1 ? -0.7f : 0.7f) * p[2];  // the steel, once they meet
					next = pos == 0 ? secs(0.55f * len) : 0;
					break;
				default: {
					const float go = kind == PAP_TEAR ? t / len : 0.f;  // the tear runs
					e[1] = paperClick(p[3]) * (kind == PAP_TEAR ? 0.55f + 0.45f * go : e[0]);
					const float each = kind == PAP_TEAR ? expo(0.0045f, 0.0004f, p[4]) * (1.5f - go) : kind == PAP_TAPE ? 0.0015f : kind == PAP_SLAP ? 0.0045f : 0.0034f;
					const bool more = kind == PAP_TEAR || kind == PAP_TAPE ? t < len : e[0] > 0.004f;
					// Fine grain: many that are nothing; coarse: few, some of them big.
					next = more ? secs(each * expo(0.45f, 1.8f, p[3]) * 2.f * u01()) : 0;
				}
			}
			pos++;
		}
		click = e[1] * n;
		switch (kind) {
			case PAP_BOX: case PAP_TUBE:
				f[3].run(n);
				blow = (kind == PAP_TUBE ? 2.5f + 6.f * p[4] : 3.2f) * p[4] * e[2] * f[3].lp;
				y = rings() + 0.6f * throughSheet(click * (0.25f + p[3])) + blow;
				break;
			case PAP_SLAP: {
				if (age == 0)
					for (int i = 0; i < 3; i++)
						m[i].re += 1.7f * p[5];
				f[3].run(n);
				// Then the pages: they flap, slower and slower.
				const float hit = e[2] * e[2], fold = 0.5f + 0.5f * sine(34.f * t - 22.f * t * t), flap = fold * fold * fold * (1.f - e[2]) * e[0];
				y = throughSheet((1.1f * hit + 1.7f * p[4] * flap) * n + 1.6f * p[3] * click) + (0.3f + 2.4f * p[4]) * (e[0] * e[0] * e[0] + 0.6f * flap) * f[3].lp + rings();
				break;
			}
			case PAP_TEAR: {
				const float fade = t < len ? (t < 0.006f ? t / 0.006f : 1.f) : 0.f;
				s[0] += 700.f * dt * (fade - s[0]);
				y = throughSheet(1.5f * click + 0.22f * s[0] * (0.4f + 0.6f * t / len) * n);
				e[0] = s[0] > 1e-4f || t < len ? 1.f : 0.f;
				for (int i = 0; i < 3; i++)
					m[i].re += 420.f * dt * p[5] * y;
				y += rings();
				break;
			}
			case PAP_TAPE: {
				ph[0] += w[2] * (1.f + 0.35f * p[3] * n);
				const float x = ph[0] - std::floor(ph[0]);
				ph[0] = x;
				// Held for most of the turn, then all at once.
				const float hold = 0.55f + 0.4f * p[2], pull = x < hold ? x / hold : (1.f - x) / (1.f - hold);
				const float fade = t < len ? (t < 0.01f ? 100.f * t : 1.f) : 0.f;
				s[0] += 500.f * dt * (fade - s[0]);
				y = s[0] * (0.55f * throughSheet((0.5f + p[2]) * (pull - 0.5f) + (0.25f + 0.6f * p[3]) * (0.3f + 0.7f * pull) * n));
				for (int i = 0; i < 3; i++)
					m[i].re += 900.f * dt * p[5] * y;
				y += rings();
				e[0] = s[0] > 1e-4f || t < len ? 1.f : 0.f;
				break;
			}
			case PAP_SNIP: {
				// The blades slide on each other, faster as they shut, then meet.
				const float shut = 0.55f * len, x = t < shut ? t / shut : 0.f;
				s[0] += 1500.f * dt * (x - s[0]);
				f[3].run(n);
				y = throughSheet((0.55f * p[4] * s[0] + 1.2f * (pos > 1 ? e[1] : 0.f)) * n) + (rnd.next() > 0.995f - 0.25f * p[3] ? 3.5f : 0.7f) * p[5] * (s[0] + (pos > 1 ? e[2] : 0.f)) * (0.3f + p[3]) * f[3].hp + rings();
				e[0] = 0.f;
				break;
			}
			default:  // cards, crumple
				y = throughSheet((kind == PAP_CARD ? 1.3f : 1.7f) * click) + rings();
				if (kind == PAP_CRUM) {
					f[3].run(n);
					y += 0.5f * p[4] * e[0] * f[3].hp;
					for (int i = 0; i < 3; i++)
						m[i].re += 500.f * dt * p[5] * click;
				}
				else
					e[0] = 0.f;
		}
		if (kind != PAP_TEAR && kind != PAP_TAPE)
			e[0] *= k[0];
		e[1] *= k[1];
		e[2] *= k[2];
		hits = next > 0 ? 1 : 0;
		return amp * y;
	}
#endif
