// FORÊT — GLASS: goblets, bottles, a pane, what is left of them (lot 2512d). Read INSIDE boites::Voice (Boites.hpp).
// Sources [GLASS] (ref/moteurs/glass/SOURCES.md): the wall of a goblet bends with 2, 3, 4.. waves round the rim; for a
// ring their pitches go as n (n2 - 1) / sqrt(n2 + 1) (Rayleigh), a real goblet stays nearer to n2 (French, 1983:
// SHAPE goes from one to the other); two of each when it is not round, and they beat; a wet finger wakes the
// first alone, by stick and slip, and the sound turns with it, 4 to 8 beats a second (Rossing); wine lowers the
// pitch (French; Jundt and others, 2006). (est.): the ringing times, the shards, the putty of the pane, the breath.
//   HARD    what strikes, from a finger to a stone;  SHAPE  flared .. straight;
//   BEAT    how far from round;                      FILL   what is poured into it, and swings.
#define GLS_NOMS ("TUNE", "DECAY", "HARD", "SHAPE", "BEAT", "FILL", "", "", "", "")
#define GLS_BRIS ("TUNE", "DECAY", "PIECES", "SIZES", "CRACK", "FLOOR", "", "", "", "")
#define BOITE_GLASS(X) \
	X(GLS_JAR, "GL JAR", V_KICK, 58.2705f, 18.f, 1.f, GLS_NOMS, \
	  (0.5f, 0.5f, 0.35f, 0.4f, 0.4f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "GLASS DEMIJOHN (the palm on its neck; press = HARD)") \
	X(GLS_CLNK, "GL CLINK", V_TONAL, 1318.51f, 24.f, 1.f, GLS_NOMS, \
	  (0.5f, 0.5f, 0.5f, 0.35f, 0.4f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "GLASS TOAST (two goblets meet; press = HARD)") \
	X(GLS_BOTL, "GL BOTTL", V_COWBELL, 830.609f, 24.f, 1.f, GLS_NOMS, \
	  (0.5f, 0.5f, 0.6f, 0.6f, 0.2f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "GLASS BOTTLE (a stick on it; press = HARD)") \
	X(GLS_BLOW, "GL BLOW", V_TOM, 196.f, 24.f, 1.f, ("TUNE", "DECAY", "BREATH", "HISS", "OVERBLOW", "FILL", "", "", "", ""), \
	  (0.5f, 0.5f, 0.45f, 0.4f, 0.2f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "GLASS JUG (a puff across the neck; press = BREATH)") \
	X(GLS_RUB, "GL RUB", V_FX, 440.f, 24.f, 1.f, ("TUNE", "LENGTH", "FINGER", "SPEED", "BEAT", "FILL", "", "", "", ""), \
	  (0.5f, 0.5f, 0.35f, 0.4f, 0.4f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f), "GLASS RIM (a wet finger goes round; press = FINGER)") \
	X(GLS_PANE, "GL PANE", V_SNARE, 0.f, 0.f, 1.f, ("TUNE", "DECAY", "HARD", "PUTTY", "SIZE", "CRACK", "", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.55f, 0.45f, 0.3f, 0.5f, 0.5f, 0.5f, 0.5f), "GLASS PANE (loose in its frame, it buzzes; press = HARD)") \
	X(GLS_BRK, "GL BREAK", V_CYMBAL, 0.f, 0.f, 1.f, GLS_BRIS, \
	  (0.5f, 0.5f, 0.6f, 0.5f, 0.6f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "GLASS BREAK (the crack, then the rain; press = PIECES)") \
	X(GLS_SHRD, "GL SHARD", V_SHAKER, 0.f, 0.f, 1.f, GLS_BRIS, \
	  (0.5f, 0.4f, 0.45f, 0.35f, 0.1f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f), "GLASS SHARDS (in a bag; press = PIECES)")
#ifdef BOITES_CORPS
	/// Pitch of the wall with n = 2 + i waves against the first.
	static float glassMode(int i, float shape) {
		static const float flared[4] = {1.f, 2.12f, 3.61f, 5.44f}, ringed[4] = {1.f, 2.828f, 5.423f, 8.771f};
		return flared[i] * std::pow(ringed[i] / flared[i], shape);
	}
	void startGlass() {
		e[0] = e[1] = e[2] = 1.f;
		pos = 0;
		next = 1;
		s[0] = 0.f;
		s[1] = 0.f;
		if (!again_)
			w[5] = 0.f;  // the finger's level: it held what another sound left there
	}
	float glassLen() const {
		static const float len[8] = {0.5f, 1.5f, 0.3f, 0.26f, 1.f, 0.2f, 0.9f, 0.16f};
		return len[kind - GLS_JAR] * expo(0.2f, 4.f, p[1]);
	}
	void tickGlass() {
		const float len = glassLen(), t = age * dt;
		w[1] = len;
		k[0] = fall(len);
		k[1] = fall(kind == GLS_JAR ? 0.02f : 0.006f);
		k[2] = fall(0.05f);
		switch (kind) {
			case GLS_JAR: case GLS_CLNK: case GLS_BOTL: {
				// FILL: the more there is the lower it sounds, and it swings after the blow.
				const float pour = std::exp2(-0.55f * p[5] * p[5] - 0.09f * p[5] * std::exp(-t / 0.5f) * (1.f - sine(4.6f * t + 0.25f)));
				w[0] = hz * pour * (kind == GLS_JAR ? 1.f + 0.9f * std::exp(-t / 0.009f) : 1.f);
				const float die = 1.f + 3.f * p[5];
				for (int i = 0; i < 4; i++) {
					const float split = 1.f + 0.03f * p[4] * p[4] / (1.f + i);
					if (kind == GLS_JAR) {
						m[i].tune(i == 0 ? w[0] : 640.f * tuneBy(6.f) * pour * glassMode(i - 1, std::sqrt(p[3])), i == 0 ? len : (0.12f + 0.4f * p[4]) / (die * (1.f + i)), sr);
						continue;
					}
					const float at = w[0] * glassMode(i, p[3]), ringing = len / ((1.f + (kind == GLS_BOTL ? 0.9f : 0.55f) * i) * die);
					m[2 * i].tune(at, ringing, sr);
					m[2 * i + 1].tune(at * (kind == GLS_CLNK ? 1.1892f * split : split), ringing, sr);
				}
				f[0].set(kind == GLS_JAR ? 500.f : 6500.f, 0.8f, sr);
				break;
			}
			case GLS_BLOW: {
				// The jet finds its note late and sharp; blown harder it jumps to the third partial of the neck.
				const float up = 1.f - std::exp(-t / 0.018f);
				w[0] = hz * std::exp2(-0.8f * p[5] * p[5]) * (1.f + 0.05f * p[2] * e[0] - 0.12f * (1.f - up)) * dt;
				w[2] = up;
				f[0].set(hz * 1.02f, 9.f, sr);
				f[1].set(hz * 5.f + 900.f, 0.8f, sr);
				break;
			}
			case GLS_RUB: {
				const float x = t / len;
				w[2] = x < 0.35f ? sine(0.25f * x / 0.35f) : x < 0.75f ? 1.f : 0.f;
				if (x >= 0.75f && e[0] > 0.9995f)
					e[0] = 0.999f;  // the finger lifts
				w[0] = hz * std::exp2(-0.55f * p[5] * p[5] - 0.02f * p[2]) * dt;
				w[3] = w[0] * (1.f + 0.012f * p[4] * p[4]);
				w[4] = expo(2.f, 14.f, p[3]) * dt;
				k[0] = e[0] < 0.9995f ? fall(0.35f + 0.25f * len) : 1.f;
				f[0].set(4200.f, 0.7f, sr);
				break;
			}
			case GLS_PANE: {
				static const float r[8] = {1.f, 1.59f, 2.14f, 2.92f, 3.65f, 4.87f, 6.3f, 8.1f};
				const float at = expo(520.f, 130.f, p[4]) * tuneBy(24.f);
				for (int i = 0; i < 8; i++)
					m[i].tune(at * r[i], len / (1.f + 0.22f * i), sr);
				f[0].set(3400.f * tuneBy(12.f), 0.8f, sr);
				break;
			}
			default:
				f[0].set(5200.f * tuneBy(12.f), 0.7f, sr);
				f[1].set(420.f * tuneBy(12.f), 1.2f, sr);  // what it falls on
		}
	}
	float runGlass() {
		const float n = white(), amp = 0.3f + 0.7f * vel, t = age * dt;
		float y = 0.f;
		switch (kind) {
			case GLS_JAR:
				if (due()) {
					m[0].re += 1.f;
					for (int i = 1; i < 4; i++)
						m[i].re += 0.8f * (0.25f + p[2]) / (1.f + (1.f - p[2]) * 1.5f * (i - 1));
				}
				f[0].run(n);
				y = rings() + 0.8f * (0.3f + p[2]) * e[1] * f[0].lp;
				e[0] = 0.f;
				break;
			case GLS_CLNK: case GLS_BOTL:
				if (due()) {
					// The one, and a hair later the other (the two goblets of a toast touch more than once).
					const bool toast = kind == GLS_CLNK;
					const float hard = pos == 0 ? 1.f : 0.7f / pos;
					float x = 0.5f * hard;
					for (int i = 0; i < 4; i++) {
						m[2 * i].re += x * (toast && (pos & 1) ? 0.4f : 1.f);
						m[2 * i + 1].re += x * (toast ? (pos & 1 ? 1.f : 0.45f) : 0.5f);
						x *= 0.25f + 0.85f * p[2];
					}
					e[1] = hard;
					pos++;
					next = toast && pos < 1 + static_cast<int>(1.5f + 2.f * p[2]) ? secs(0.016f / pos) : 0;
				}
				f[0].run(n);
				y = rings() + 0.5f * p[2] * p[2] * e[1] * f[0].bp;
				e[0] = 0.f;
				break;
			case GLS_BLOW: {
				ph[0] += w[0];
				ph[0] -= std::floor(ph[0]);
				const float over = p[4] * p[4] * w[2];
				const float tone = sine(ph[0]) * (1.f - 0.6f * over) + 0.8f * p[2] * p[2] * sine(2.f * ph[0]) + 0.3f * p[2] * sine(5.f * ph[0]) + 1.1f * over * sine(3.f * ph[0]);
				f[0].run(n);
				f[1].run(n);
				const float puff = e[0] * w[2];
				y = 1.4f * puff * tone + (0.25f + 1.5f * p[3]) * (0.4f * puff * f[0].k * f[0].bp * 3.f + 0.3f * e[0] * (0.3f + 0.7f * e[2]) * f[1].bp);
				e[0] *= k[0];
				next = 0;
				break;
			}
			case GLS_RUB: {
				ph[0] += w[0];
				ph[0] -= std::floor(ph[0]);
				ph[1] += w[3];
				ph[1] -= std::floor(ph[1]);
				ph[2] += w[4];
				ph[2] -= std::floor(ph[2]);
				const float turnAt = 1.f - 0.75f * p[4] * (0.5f + 0.5f * sine(ph[2] + 0.25f));
				const float a = sine(ph[0]) + 0.5f * sine(ph[1]);
				// Stick and slip: the harder the finger the more partials, and the skin that squeaks.
				const float grip = 0.3f + 3.2f * p[2];
				f[0].run(n);
				w[5] += 60.f * dt * (w[2] - w[5]);
				y = (e[0] < 0.9995f ? e[0] * s[0] : (s[0] = w[5])) * turnAt * (0.62f * tanhF(grip * a) / tanhF(grip) + 0.35f * p[2] * p[2] * (0.5f + 0.5f * sine(ph[0])) * f[0].bp);
				e[0] *= k[0];
				next = 0;
				break;
			}
			case GLS_PANE: {
				if (due()) {
					float x = 0.55f;
					for (int i = 0; i < 8; i++) {
						m[i].re += (i & 1 ? -1.f : 1.f) * x;
						x *= 0.45f + 0.5f * p[2];
					}
				}
				const float r = rings();
				f[0].run(n);
				// The putty is gone: the pane knocks on its frame at each swing past a gap.
				const float gap = 0.06f, past1 = r > gap ? r - gap : r < -gap ? -gap - r : 0.f;
				s[0] += (past1 > s[0] ? 1.f : 900.f * dt) * (past1 - s[0]);
				y = 0.75f * r + 2.6f * p[3] * s[0] * (0.7f * f[0].bp + 0.5f * f[0].hp) + (2.2f * e[1] + 1.8f * e[2] * e[2]) * (0.5f + 3.5f * p[5]) * p[5] * f[0].hp;
				e[0] = 0.f;
				break;
			}
			default: {
				const bool whole = kind == GLS_BRK;
				if (due()) {
					// A piece falls: small ones are high, short, and many.
					const float small = u01(), at = (whole ? 1500.f : 2600.f) * tuneBy(24.f) * std::exp2((0.4f + 2.6f * p[3]) * small);
					const float hard = e[0] * (0.25f + 0.75f * u01() * u01());
					ring(pos % 8, at, (whole ? 0.16f : 0.07f) * expo(0.5f, 2.f, p[1]) / (0.5f + small), 0.55f * hard);
					e[2] = hard;
					pos++;
					const float each = expo(0.03f, 0.0016f, p[2]) * (whole ? 0.6f + 2.4f * (1.f - e[0]) : 1.f);
					next = e[0] > 3e-3f ? secs(each * 2.f * u01()) : 0;
				}
				f[0].run(n);
				const float crack = t < 0.0006f ? t / 0.0006f : 1.f;
				f[1].run(n);
				y = rings() + (3.f + 6.f * p[5]) * p[5] * e[2] * e[2] * f[1].bp + (whole ? 1.9f : 0.9f) * p[4] * crack * (e[1] * f[0].hp + 0.35f * e[0] * e[0] * e[0] * n);
				e[0] *= k[0];
			}
		}
		e[1] *= kind == GLS_BRK ? k[2] : k[1];
		e[2] *= k[2];
		hits = next > 0 ? 1 : 0;
		return amp * y;
	}
#endif
